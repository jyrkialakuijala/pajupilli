#include "bars.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>

#include "knob.h"
#include "vmath.h"
#include "maqam.h"
#include "barshape_data.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRho = 1.2, kC = 343.0;
// A bar free at both ends: its bending modes' beta L.
const double kBeta[5] = {4.730041, 7.853205, 10.995608, 14.137165, 17.278760};
// Mode n's shape at x / L (the mean of its square along the bar is 1: at a free end it is 2).
double beam(int n, double u) {
  // cosh b + cos b - sigma (sinh b + sin b), sigma = (cosh B - cos B) / (sinh B - sin B),
  // written so that the two huge terms never meet: cosh b sinh B - sinh b cosh B = sinh(B - b).
  const double B = kBeta[n], b = B * u, den = std::sinh(B) - std::sin(B);
  const double sigma = (std::cosh(B) - std::cos(B)) / den;
  const double hyp = (std::sinh(B - b) - std::cosh(b) * std::sin(B) + std::sinh(b) * std::cos(B)) / den;
  return hyp + std::cos(b) - sigma * std::sin(b);
}
double urand(Rng& s) { return s.unit(); }
// A free steel bar as a Timoshenko beam (shear and rotary inertia; nu 0.29, Mindlin's shear factor
// 10 (1 + nu) / (12 + 11 nu)), by its thickness over its length s = t / L: m 0 its fundamental over
// the thin (Euler-Bernoulli) bar's, m 1..3 its 2nd..4th bending modes over its fundamental. Finite
// elements, 80 of them (tools: the scratch script of 2026-12-04; the thin limit 2.7565, 5.4039, 8.933).
double timoshenko(double s, int m) {
  static const double tab[12][5] = {
      {0.00, 1.00002, 2.7565, 5.4039, 8.9330}, {0.01, 0.99966, 2.7547, 5.3949, 8.9063},
      {0.02, 0.99857, 2.7491, 5.3682, 8.8276}, {0.03, 0.99677, 2.7400, 5.3245, 8.7003},
      {0.04, 0.99427, 2.7273, 5.2649, 8.5296}, {0.05, 0.99107, 2.7114, 5.1909, 8.3220},
      {0.06, 0.98719, 2.6923, 5.1043, 8.0846}, {0.07, 0.98265, 2.6704, 5.0068, 7.8245},
      {0.08, 0.97746, 2.6459, 4.9003, 7.5485}, {0.09, 0.97167, 2.6190, 4.7868, 7.2627},
      {0.10, 0.96528, 2.5900, 4.6679, 6.9723}, {0.12, 0.95085, 2.5270, 4.4205, 6.3954}};
  s = std::clamp(s, 0.0, 0.12);
  int i = 0;
  while (i < 10 && tab[i + 1][0] < s) ++i;
  const double u = (s - tab[i][0]) / (tab[i + 1][0] - tab[i][0]);
  return tab[i][m + 1] + u * (tab[i + 1][m + 1] - tab[i][m + 1]);
}
double logLerp(double a, double b, double t) { return a * fastPow(b / a, std::clamp(t, 0.0, 1.0)); }
double pitch(int midi, double a4 = 440) { return a4 / 440 * tunedHz(midi); }

// A bar's bending modes into a key: its shapes under a mallet at `at` (a
// share of the length; `scatter`: how far the mallet strays, as a share),
// on a support at the first mode's nodes (supportLoss: 1/s for a mode moving
// there as at a free end), its own loss (a share of critical, growing by
// `lossRise` for each mode up), and its own sound: a strip much smaller than
// the wavelength whose two faces cancel but for k w, the modes whose halves
// move against each other but for k L / 2 as well. `sound`: x that.
void bendingModes(BarKey* k, int n, const double* ratio, double mass, double L, double w, double at, double scatter,
                  double zeta, double lossRise, double supportLoss, double sound, double rMic, bool lobes = true) {
  const double nrm = 1 / std::sqrt(mass);
  for (int m = 0; m < n; ++m) {
    const int i = k->modes++;
    const double f = k->f1 * ratio[m], wr = 2 * kPi * f;
    k->ratio[i] = ratio[m];
    k->hit[i] = beam(m, at) * nrm;
    k->hitVary[i] = 0.5 * (beam(m, at + scatter) - beam(m, at - scatter)) * nrm;
    const double sup = beam(m, 0.2242) / 2;
    k->loss[i] = zeta * (1 + lossRise * m) * wr + supportLoss * sup * sup;
    // (A free bar's modes move no air on the whole: what goes up in the
    // middle comes down at the ends. What is heard is the middle part,
    // between a quarter and three quarters of the length, less what the
    // ends take back while the bar is short against the wavelength; a mode
    // whose two halves move against each other: one half, likewise.)
    double mid = 0;
    for (int j = 0; j < 16; ++j) mid += beam(m, 0.25 + 0.5 * (j + 0.5) / 16) / 16;
    double area = L * w * mid * (lobes ? std::min(1.0, 2 * kPi * f / kC * L / 3) : 1.0);
    if (m % 2) {
      double half = 0;
      for (int j = 0; j < 16; ++j) half += beam(m, 0.5 * (j + 0.5) / 16) / 16;
      area = 0.5 * L * w * half * std::min(1.0, 2 * kPi * f / kC * L / 2);
    }
    k->rad[i] = sound * kRho / (4 * kPi * rMic) * area * nrm * std::min(1.0, 2 * kPi * f / kC * w);
  }
}

// A tuned air column or box under a bar: its one mode at (nearly) the
// bar's pitch, coupled to the bar's first mode so that the bar's loss
// becomes `ringLoss` (1/s) in all: bar's own + kappa^2 w / (4 x the air's).
void resonator(BarKey* k, double detune, double zetaAir, double ringLoss, double mouthArea, double airMass, double rMic, double tilt) {
  const double w1 = 2 * kPi * k->f1;
  const double zetaWant = ringLoss / w1, zetaOwn = k->loss[0] / w1;
  const double kappa = std::sqrt(std::max(4 * zetaAir * (zetaWant - zetaOwn), 0.0));
  k->resonator = true;
  k->resF = k->f1 * (1 + detune);
  k->resLoss = zetaAir * 2 * kPi * k->resF;
  k->couple[0] = kappa * w1 * w1;
  k->resRad = kRho / (4 * kPi * rMic) * mouthArea / std::sqrt(airMass) * tilt;
}

// A computed bar (tools/barshape.py, src/barshape_data.h; PJ_BARS_COMPUTED): its own arched Timoshenko beam's
// ratios, shapes at the stroke and as the mallet strays, motion at the cords, and sound (the Rayleigh integral
// over its face and the faces' short circuit, in place of the uniform bar's shapes and the formula above). The
// four bending modes, then the first torsion, driven by strokes off the centre line (offMax m at most).
void computedModes(BarKey* k, const barshape::Bar& b, double zeta, double lossRise, double supportLoss, double torsionLoss,
                   double offMax, double sound, double rMic) {
  for (int m = 0; m < 5; ++m) {
    const int i = k->modes++;
    const double f = k->f1 * b.r[m], wr = 2 * kPi * f;
    k->ratio[i] = b.r[m];
    k->rad[i] = sound * b.rad[m] / rMic;
    if (m < 4) {
      k->hit[i] = b.hit[m];
      k->hitVary[i] = b.vary[m];
      k->loss[i] = zeta * (1 + lossRise * m) * wr + supportLoss * b.sup[m] * b.sup[m];
    } else {
      k->hit[i] = 0;
      k->hitVary[i] = offMax * b.th;
      k->loss[i] = zeta * wr + torsionLoss;
    }
  }
}
// (The computed bars' sound against the formula's, so that the instrument's mean level stays where its level
// table has it: measured on every key alone, tools/keytrend.py's probe, PJ_NOGMKEYS.)
constexpr double kMarimbaComputedSound = 1.22, kXyloComputedSound = 1.19, kGlockComputedSound = 1.64;  // (+1.7, +1.5, +4.3 dB)
bool barsComputed() { return knob("PJ_BARS_COMPUTED", 1) > 0; }
}  // namespace

// --- The celesta (research/celesta.md; fitted to a recording, section 12).

BarDesign celestaDesign() {
  BarDesign d;
  d.name = "celesta";
  d.keys = 66;
  d.lowMidi = 48;
  d.dampers = true;
  d.speedLo = 0.4; d.speedHi = 3.0;
  const double a4 = knobFrom("PJ_CEL_A4", 440, 0, true, "a concert pitch (Hz)");
  const double feltLoss = knobFrom("PJ_CEL_FELTLOSS", 35, 0, false, "a felt loss (1/s)");
  const double steel = knobFrom("PJ_CEL_STEELLOSS", 1e-4, 0, false, "a steel loss");
  const double boxLoss = knobFrom("PJ_CEL_BOXLOSS", 0.02, 0, true, "a box air loss");
  const double boxDetune = knob("PJ_CEL_BOXDETUNE", 0.003);
  const double ringK = knobFrom("PJ_CEL_RING", 1.0, 0, true, "a ring time scale");
  const double hard = knobFrom("PJ_CEL_HARD", 1.0, 0, true, "a hammer hardness scale");
  const double off = knob("PJ_CEL_OFFCENTRE", 2e-3);
  const double plate = knobFrom("PJ_CEL_PLATE", 11.0, 0, true, "a plate radiation scale");
  const double restrikeLeft = std::clamp(knob("PJ_CEL_RESTRIKE", 0.5), 0.01, 1.0);
  const double restrikeTime = knobFrom("PJ_CEL_RESTRIKE_TIME", 1.5e-3, 0, false, "a restrike contact time (s)");
  const double damper = knobFrom("PJ_CEL_DAMPER", 46, 0, false, "a damper loss (1/s)");
  const double boxTilt = knob("PJ_CEL_BOXTILT", 0.5);
  const double flat = knobFrom("PJ_CEL_OVERTONEFLAT", 0.99, 0, true, "an overtone ratio scale");
  // (PJ_CEL_VOICING, 1: the box voiced to research/celesta.md's 8 / 5 / 3 / 1.5 s at C4..C7 by
  // stronger plate-to-box coupling kappa (kappa / zeta_r <= 0.39 across the compass), and the felt's
  // stiffness rising gently with velocity so the 5.35x plate overtone opens smoothly across pp..ff
  // instead of stepping between v100 and v127. 0: the old table and fixed felt stiffness.)
  const bool voicing = knob("PJ_CEL_VOICING", 1) > 0;
  if (voicing) { d.velStiffLo = 1.35; d.velStiffHi = 1.85; d.velStiffPow = 1.0; }
  const double ringOld[6] = {12, 11, 9, 6, 3, 1.0}, ringNew[6] = {10, 8, 5, 3, 1.5, 0.8};  // s to -60 dB at C3, C4 .. C8
  const double* ring = voicing ? ringNew : ringOld;
  const double E = 206e9, rho = 7850, nu = 0.29, cb = std::sqrt(E / rho), ct = std::sqrt(E / (2 * (1 + nu)) / rho);
  Rng rng(streamSeed(Stream::kCelestaBuild));  // (a bare 88 until 2026-12-05)
  for (int i = 0; i < d.keys; ++i) {
    BarKey& k = d.key[i];
    const int midi = d.lowMidi + i;
    k.f1 = pitch(midi, a4);
    const double t = midi < 84 ? 2.0e-3 : 2.5e-3, w = midi < 60 ? 0.03175 : 0.025;
    const double L = std::sqrt(1.0279 * t * cb / k.f1), mass = rho * L * w * t;
    const double offX = off * (2 * urand(rng) - 1), offY = off * (2 * urand(rng) - 1), uh = 0.5 + offX / L;
    // Five bending modes (the 2nd to 4th a little under the plain strip's:
    // the holes and the felt at the nodes; a recording's 2.73 and 5.35).
    double r[5];
    for (int m = 0; m < 5; ++m) r[m] = kBeta[m] * kBeta[m] / (kBeta[0] * kBeta[0]) * (m >= 1 && m <= 3 ? flat : 1.0);
    bendingModes(&k, 5, r, mass, L, w, uh, 0, steel, 0, feltLoss, plate, d.micDist, false);
    k.rad[0] /= plate;        // (the fundamental's sound is the box's)
    k.rad[1] *= 0.16; k.rad[3] *= 0.16;  // (fitted: the 2.73 partial 45 dB under)
    // Two twisting modes: the angle cos(n pi x / L), the edge's height y x that.
    for (int nt = 1; nt <= 2; ++nt) {
      const int m = k.modes++;
      const double f = nt * (2 * t / w) * ct / (2 * L);
      k.ratio[m] = f / k.f1;
      const double nrm = 1 / std::sqrt(rho * t * (w * w * w / 12) * L);
      k.hit[m] = offY * std::cos(nt * kPi * uh) * std::sqrt(2.0) * nrm;
      const double sup = 0.006 * std::cos(nt * kPi * 0.2242) * std::sqrt(2.0) / (w / 2);
      k.loss[m] = steel * 2 * kPi * f + feltLoss * sup * sup;
    }
    // The hammer landing on a plate still ringing (as the grand's, src/piano.cc): the energy left
    // = PJ_CEL_RESTRIKE (0.5) ^ how far the mode moves where it lands (its share of the largest, at
    // the plate's ends), the log for the amplitude; a mode that turns within the felt's contact
    // (PJ_CEL_RESTRIKE_TIME, 1.5 ms) is caught on its half-turns too, so taken up to twice as fast.
    // The bending modes at the centre: the 1st and the 3rd, 5th move (0.61, 0.71), the 2nd and 4th
    // have a node there and ring on; the twisting modes by the blow's distance off the axis.
    for (int m = 0; m < k.modes; ++m) {
      const double fm = k.f1 * k.ratio[m];
      const double shape = m < 5 ? std::fabs(beam(m, uh)) / 2 : std::fabs(std::cos((m - 4) * kPi * uh)) * std::fabs(offY) / (w / 2);
      k.restrikeLn[m] = 0.5 * std::log(restrikeLeft) * std::min(1.0, shape) * (1 + std::min(1.0, fm * restrikeTime));
      k.damp[m] = damper * (m < 5 ? 1.0 : 0.3);
      if (k.f1 * k.ratio[m] > 21000) { k.hit[m] = 0; k.rad[m] = 0; }
    }
    // The box: a bottle in the bass, a shallow tube at the top.
    const double oct = (midi - 48) / 12.0, ro = std::clamp(oct, 0.0, 5.0);
    const int ri = std::min(int(ro), 4);
    const double rg = ringK * ring[ri] * fastPow(ring[ri + 1] / ring[ri], ro - ri) * (oct > 5 ? std::exp2(-(oct - 5) * 1.3) : 1);
    const double mouthA = 6e-4 * std::exp2(-0.15 * oct), neck = 0.046 * std::exp2(-0.2 * oct);
    resonator(&k, boxDetune * (2 * urand(rng) - 1), boxLoss, 6.91 / rg, mouthA, kRho * mouthA * neck, d.micDist, std::exp2(-boxTilt * (oct - 1)));
    // (The other modes that move the air over the mouth one way push it too.)
    {
      double mean[5];
      for (int m = 0; m < 5; ++m) {
        mean[m] = 0;
        for (int j = 0; j < 16; ++j) mean[m] += beam(m, 0.25 + 0.5 * (j + 0.5) / 16) / 16;
      }
      for (int m = 2; m < 5; m += 2) k.couple[m] = k.couple[0] * mean[m] / mean[0];
    }
    // The hammer: felt, soft and heavy in the bass, hard and light at the top.
    const double hx = midi <= 72 ? (midi - 48) / 24.0 : 1 + (midi - 72) / 29.0;
    const double hm[3] = {8e-3, 5e-3, 1.5e-3}, hk[3] = {3e8, 1e9, 1e11};
    const int hi = hx < 1 ? 0 : 1;
    k.mallet = hm[hi] * fastPow(hm[hi + 1] / hm[hi], std::clamp(hx, 0.0, 2.0) - hi);
    k.K = hard * hk[hi] * fastPow(hk[hi + 1] / hk[hi], std::clamp(hx, 0.0, 2.0) - hi);
    k.p = 2.5;
    k.hyst = 0.25;
    k.x = 1.2 * ((i + 0.5) / d.keys - 0.5);
  }
  // The case: the blows go through the felt and the frame into the cabinet's
  // wood (a recording's knock near 70, 150, 370 and 560 Hz, 35 dB under the note).
  const double kn = knob("PJ_CEL_KNOCK", 1.25);
  const double f[4] = {72, 150, 370, 560}, t60[4] = {0.14, 0.11, 0.07, 0.05}, g[4] = {1.0, 0.8, 0.9, 0.7};
  for (int i = 0; i < 4; ++i) { d.knockF[i] = f[i]; d.knockT[i] = t60[i]; d.knockG[i] = kn * g[i]; }
  return d;
}

// --- The glockenspiel: G5 .. C8 as sounding (written two octaves lower).

BarDesign glockenspielDesign() {
  BarDesign d;
  d.name = "glockenspiel";
  d.keys = 30;
  d.lowMidi = 79;
  d.speedLo = 0.3; d.speedHi = 3.5;
  const double E = 206e9, rho = 7850, nu = 0.29, cb = std::sqrt(E / rho), ct = std::sqrt(E / (2 * (1 + nu)) / rho);
  const double zeta = knobFrom("PJ_GLOCK_LOSS", 2e-4, 0, false, "a bar loss");
  const double rail = knobFrom("PJ_GLOCK_RAIL", 3.0, 0, false, "a rail support loss");
  const double hard = knobFrom("PJ_GLOCK_HARD", 1.0, 0, true, "a mallet hardness scale");
  // (PJ_GLOCK_VELHARD, 1: a phenolic/hard-plastic head compressing onto its core so the contact time
  // tracks 1/f1 up to C8, taming the 5.28x strike partial (+20 dB at G5 with the rigid brass K) and
  // opening brightness across pp..ff; PJ_GLOCK_MALLET: 0 default, >0 brass x4 K, <0 rubber x0.25 K.
  // 0: the fixed 1.5e9..4e9 stiffness as before.)
  const bool velHard = knob("PJ_GLOCK_VELHARD", 1) > 0;
  const double mallet = knob("PJ_GLOCK_MALLET", 0);
  const double malletK = mallet > 0 ? 4.0 : mallet < 0 ? 0.25 : 1.0;
  if (velHard) { d.velStiffLo = 0.30; d.velStiffHi = 2.25; d.velStiffPow = 1.4; }
  // The bars as Timoshenko beams (PJ_GLOCK_TIMO 1; 0: the thin bar's, as before): at 9.5 mm on 108
  // .. 252 mm the overtones come lower, 1 : 2.73 : 5.28 : 8.57 at G5, 1 : 2.62 : 4.81 : 7.32 at C8
  // (Fletcher & Rossing ch. 19's glockenspiel bar: 1 : 2.71 : 5.15 : 8.43), each bar ~2 % longer.
  const bool timo = knob("PJ_GLOCK_TIMO", 1) > 0;
  Rng rng(streamSeed(Stream::kGlockBuild));  // (a bare 31 until 2026-12-05)
  for (int i = 0; i < d.keys; ++i) {
    BarKey& k = d.key[i];
    const int midi = d.lowMidi + i;
    k.f1 = pitch(midi);
    // Bars 9.5 mm thick, 32 mm wide (25 at the top), their lengths for their pitch.
    const double t = 9.5e-3, w = 0.032 - 0.007 * i / (d.keys - 1.0);
    double L = std::sqrt(1.0279 * t * cb / k.f1);
    double r[4];
    for (int m = 0; m < 4; ++m) r[m] = kBeta[m] * kBeta[m] / (kBeta[0] * kBeta[0]);
    if (timo) {  // (thick for their length: shear and the sections' turning lower the modes)
      for (int it = 0; it < 4; ++it) L = std::sqrt(1.0279 * t * cb * timoshenko(t / L, 0) / k.f1);
      for (int m = 1; m < 4; ++m) r[m] = timoshenko(t / L, m);
    }
    const double mass = rho * L * w * t;
    // Struck at the middle, give or take a few millimetres; lying on a felted rail at its nodes.
    // (PJ_BARS_COMPUTED: the bar's shapes and sound computed, tools/barshape.py: struck at the middle, the
    // build's few millimetres not drawn; the twisting mode the computed one's.)
    const double at = 0.5 + 0.01 * (2 * urand(rng) - 1);
    if (barsComputed()) {
      computedModes(&k, barshape::kGlockenspiel[i], zeta, 0.15, rail, rail * 0.2, 0.004 * std::sqrt(2.0) * 0.5, kGlockComputedSound, d.micDist);
    } else {
    bendingModes(&k, 4, r, mass, L, w, at, 0.004 / L, zeta, 0.15, rail, 1.0, d.micDist);
    // The first twisting mode, for the strokes that land off the bar's centre line.
    {
      const int m = k.modes++;
      // (PJ_GLOCK_TIMO: the rectangle's own torsion constant, Roark's w t^3 (1/3 - 0.21 t/w (1 -
      // (t/w)^4 / 12)), and the section's polar inertia with its thickness, (w t^3 + w^3 t) / 12:
      // ~0.86 x the thin strip's at G5, where t/w is 0.3. Before: the thin strip's 2 t / w.)
      const double tw = t / w, J = w * t * t * t * (1.0 / 3 - 0.21 * tw * (1 - tw * tw * tw * tw / 12));
      const double Ip = timo ? (w * t * t * t + w * w * w * t) / 12 : w * w * w * t / 12;
      const double f = timo ? std::sqrt(J / Ip) * ct / (2 * L) : (2 * t / w) * ct / (2 * L);
      k.ratio[m] = f / k.f1;
      const double nrm = 1 / std::sqrt(rho * Ip * L);
      k.hitVary[m] = 0.004 * std::sqrt(2.0) * nrm * 0.5;
      k.loss[m] = zeta * 2 * kPi * f + rail * 0.2;
      k.rad[m] = 0.2 * kRho / (4 * kPi * d.micDist) * L * w * (w / 4) * nrm * std::min(1.0, 2 * kPi * f / kC * w);
    }
    }
    for (int m = 0; m < k.modes; ++m)
      if (k.f1 * k.ratio[m] > 21000) { k.hit[m] = k.hitVary[m] = 0; k.rad[m] = 0; }
    // A hard mallet head (brass or hard plastic) on a thin shaft.
    k.mallet = 0.022;
    k.K = hard * malletK * logLerp(velHard ? 4.5e7 : 1.5e9, velHard ? 2.5e9 : 4e9, i / (d.keys - 1.0));
    k.p = 1.5;
    k.x = 0.7 * ((i + 0.5) / d.keys - 0.5);
  }
  return d;
}

// --- The marimba (C2 .. C7) and the xylophone (F4 .. C8 as sounding).


static BarDesign woodBars(const char* name, int lowMidi, int keys, const double* ratio, double lenLow, double lenHigh,
                          double widthLow, double widthHigh, double thick, double zeta, double ringShorter,
                          double malletMass, double kLow, double kHigh, double at, double scatter, double span, double tubeTilt, double overtone,
                          const double (*keyRatio)[4] = nullptr, const barshape::Bar* comp = nullptr, double compSound = 1) {
  BarDesign d;
  d.name = name;
  d.keys = keys;
  d.lowMidi = lowMidi;
  d.speedLo = 0.3; d.speedHi = 4.0;
  const double rho = 900;  // Honduras rosewood, kg/m^3
  Rng rng(streamSeed(Stream::kBarsLow, uint32_t(lowMidi)));
  for (int i = 0; i < keys; ++i) {
    BarKey& k = d.key[i];
    const double t = i / (keys - 1.0);
    k.f1 = pitch(lowMidi + i);
    const double L = logLerp(lenLow, lenHigh, t), w = lenLow > 0 ? widthLow + (widthHigh - widthLow) * t : widthLow;
    const double mass = 0.8 * rho * L * w * thick;  // (the arch carved out of its underside)
    // Struck off the middle (the second mode has a node there), a little
    // elsewhere each time; hung on a cord through its nodes.
    // (Computed, PJ_BARS_COMPUTED: the bar's own arched shapes and sound, tools/barshape.py; the torsion
    // for strokes up to 4 mm off the centre line, the cords through the holes taking little of it.)
    if (comp) computedModes(&k, comp[i], zeta, 0.5, 2.0, 0.1, 0.004, compSound, d.micDist);
    else bendingModes(&k, 4, keyRatio ? keyRatio[i] : ratio, mass, L, w, at, scatter, zeta, 0.5, 2.0, 1.0, d.micDist);
    for (int m = 0; m < k.modes; ++m)
      if (k.f1 * k.ratio[m] > 21000) { k.hit[m] = k.hitVary[m] = 0; k.rad[m] = 0; }
    // The tube: closed below, a quarter of the wavelength long, its mouth
    // under the bar's middle. It sounds the fundamental and shortens it.
    // (PJ_MARIMBA_TUBE_EVEN=1, OrchestraReview World p.2563: marimba tube air damping zetaAir 0.022
    // instead of 0.012 keeps bar-tube coupling kappa / (zetaAir - zetaOwn) = 0.64 < 1 while preserving
    // identical target ringLoss, eliminating the 4 Hz C4 doublet pitch swing; 0 restores 0.012.)
    const bool kMarimbaTubeEven = knob("PJ_MARIMBA_TUBE_EVEN", 1) > 0;
    const double zetaAir = kMarimbaTubeEven && std::strcmp(name, "marimba") == 0 ? 0.022 : 0.012;
    const double rad = 0.027 - 0.012 * t, area = kPi * rad * rad, tube = kC / (4 * k.f1);
    resonator(&k, 0.004 * (2 * urand(rng) - 1), zetaAir, k.loss[0] * ringShorter, area, kRho * area * tube / 2, d.micDist,
              std::exp2(-tubeTilt * (lowMidi + i - 60) / 12.0));
    // (The bar's own sound: the overtones, which no tube helps.)
    for (int m = 1; m < k.modes; ++m) k.rad[m] *= overtone;
    k.mallet = malletMass;
    k.K = logLerp(kLow, kHigh, t);
    k.p = 1.5;
    k.hyst = 0.1;
    k.x = span * ((i + 0.5) / keys - 0.5);
  }
  return d;
}

BarDesign marimbaDesign() {
  // Tuned 1 : 4 : 10 (as measured bars come out: 3.92, 9.24, 16.3); yarn mallets, softer in the bass.
  const double r[4] = {1, 3.92, 9.24, 16.27};
  // Tuned only where the bar is long enough to carve (Yoo et al. 2003, by La Favre's
  // tuning-marimba.htm): the second mode at two octaves from C2 to D5 (Malletech) or F5 (Yamaha),
  // falling above to about 2.5 (Malletech) or 2.6 (Yamaha) on the highest bars; the third at 10x
  // from C2 to C4 or C#4, falling to under 5 or under 7. Here: the second held to D#5, the third
  // to C#4, then each falls (in the logarithm) to 2.6 and 6.0 at C7; the fourth, never tuned,
  // keeps its place over the third (PJ_MARIMBA_UNTUNED=0: every bar as tuned, as before).
  double kr[61][4];
  const bool untuned = knob("PJ_MARIMBA_UNTUNED", 1) > 0;
  auto fall = [](int midi, double r0, int from, double top) {
    if (midi <= from) return r0;
    return std::exp(std::log(r0) + (std::log(top) - std::log(r0)) * (midi - from) / double(96 - from));
  };
  for (int i = 0; i < 61; ++i) {
    const int midi = 36 + i;
    kr[i][0] = 1;
    kr[i][1] = untuned ? fall(midi, r[1], 75, 2.6) : r[1];
    kr[i][2] = untuned ? fall(midi, r[2], 61, 6.0) : r[2];
    kr[i][3] = kr[i][2] * r[3] / r[2];
  }
  const double hard = knobFrom("PJ_MARIMBA_HARD", 1.0, 0, true, "a mallet hardness scale");
  BarDesign d = woodBars("marimba", 36, 61, r, 0.60, 0.19, 0.068, 0.040, 0.022,
                  knobFrom("PJ_MARIMBA_LOSS", 0.0025, 0, false, "a bar loss"),
                  knobFrom("PJ_MARIMBA_TUBE", 1.7, 0, true, "a tube shortening ratio"), 0.030, hard * 3e6, hard * 4e7, 0.38, 0.05, 2.4, 1.4, knob("PJ_MARIMBA_OVERTONE", 1.0), kr,
                  // (PJ_MARIMBA_COMPUTED, 0: the computed bars measured 2026-12-05 sound their top octave 7 dB
                  // under the drawn ones (C7 -27 -> -34 dB alone), the approved key row then at its +-10 limit and
                  // 2.6 dB off the fonts' trend (0.99 as it is); the partials against the fonts no better: kept off)
                  barsComputed() && knob("PJ_MARIMBA_COMPUTED", 0) > 0 ? barshape::kMarimba : nullptr, kMarimbaComputedSound);
  // (Yarn over a rubber core: the hard strokes go through to it; see BarsPlayer::noteOn.)
  d.velHard = knobFrom("PJ_MARIMBA_VELHARD", 1.0, 0, false, "a wound mallet hardness scale");
  return d;
}

BarDesign xylophoneDesign() {
  // Tuned 1 : 3 : 6; hard mallets; the notes short.
  const double r[4] = {1, 3.0, 6.1, 9.9};
  const double hard = knobFrom("PJ_XYLO_HARD", 1.0, 0, true, "a mallet hardness scale");
  // (PJ_XYLO_VELHARD, 1: hard-plastic/rubber mallet compression with velocity so pp stays woody and
  // ff cracks bright instead of holding a flat centroid across velocity. 0: fixed 3e8..8e8 K.)
  const bool velHard = knob("PJ_XYLO_VELHARD", 1) > 0;
  BarDesign d = woodBars("xylophone", 65, 44, r, 0.38, 0.13, 0.040, 0.036, 0.019,
                  knobFrom("PJ_XYLO_LOSS", 0.0045, 0, false, "a bar loss"),
                  knobFrom("PJ_XYLO_TUBE", 1.3, 0, true, "a tube shortening ratio"), 0.020, hard * 3e8, hard * (velHard ? 2.0e9 : 8e8), 0.36, 0.04, 1.4, 1.1, knob("PJ_XYLO_OVERTONE", 1.0), nullptr,
                  barsComputed() ? barshape::kXylophone : nullptr, kXyloComputedSound);
  if (velHard) { d.velStiffLo = 0.025; d.velStiffHi = 2.0; d.velStiffPow = 1.35; }
  return d;
}

// --- Tubular bells (research/tubular_bells.md): church bells C2 .. B3, tubes C4 .. G5,
// carillon bells G#5 .. C8; the change from one to the next sudden, as from one instrument to
// another (the tubes being a portable carillon, the low tubes a church bell's cheap stand-in).

namespace {
constexpr int kTubeLow = 60, kTubeHigh = 79;  // C4, G5

// A tube's bending modes (free at both ends, the plug at the top, where it is struck) by finite
// elements: Timoshenko beam elements (shear and rotary inertia), the plug a mass with its own
// rotary inertia (research/tubular_bells.md 3.2: within ~5 c of a fine mesh to the 9th mode with
// 40 elements). Writes the first `want` frequencies (Hz) and each mode's displacement at the
// top, mass-normalised (1/sqrt(kg)). The generalized problem K x = w^2 M x by Cholesky and cyclic
// Jacobi.
// (at, nAt: points down from the top (m), where each mode's displacement is written too, into
// phiAt[m * nAt + i], signed as the top's: the damper's felt.)
// (A template: the shapes' instance its own code, the plain one's rounding as it always was.)
template <bool kShapes, bool kVecs = true>
void tubeModesT(double L, double D, double wall, double plug, double plugLen, int want, double* f, double* top,
                const double* at, int nAt, double* phiAt) {
  constexpr int ne = 40, n = 2 * (ne + 1);
  auto zeroOut = [&]() {
    for (int m = 0; m < want; ++m) {
      f[m] = 0;
      if (top) top[m] = 0;
      if constexpr (kShapes)
        for (int i = 0; i < nAt; ++i) phiAt[m * nAt + i] = 0;
    }
  };
  const double E = 105e9, rho = 8500, nu = 0.34, G = E / (2 * (1 + nu)), kap = 0.53;
  const double Di = D - 2 * wall;
  if (!(L > 0) || !(D > 0) || !(wall > 0) || !(Di > 0) || !(plug >= 0) || !(plugLen >= 0) ||
      !std::isfinite(L) || !std::isfinite(D) || !std::isfinite(wall) || !std::isfinite(plug) || !std::isfinite(plugLen)) {
    zeroOut();
    return;
  }
  const double A = kPi / 4 * (D * D - Di * Di), I = kPi / 64 * (D * D * D * D - Di * Di * Di * Di);
  const double h = L / ne, ph = 12 * E * I / (kap * G * A * h * h), c = E * I / (h * h * h * (1 + ph));
  if (!(h > 0) || !std::isfinite(h) || !std::isfinite(ph) || !std::isfinite(c)) {
    zeroOut();
    return;
  }
  std::vector<double> K(n * n, 0.0), M(n * n, 0.0), V(kVecs ? n * n : 0, 0.0);
  auto Ka = [&](int r, int col) -> double& { return K[size_t(r) * n + size_t(col)]; };
  auto Ma = [&](int r, int col) -> double& { return M[size_t(r) * n + size_t(col)]; };
  auto Va = [&](int r, int col) -> double& { return V[size_t(r) * n + size_t(col)]; };
  const double ke[4][4] = {{12, 6 * h, -12, 6 * h}, {6 * h, (4 + ph) * h * h, -6 * h, (2 - ph) * h * h},
                           {-12, -6 * h, 12, -6 * h}, {6 * h, (2 - ph) * h * h, -6 * h, (4 + ph) * h * h}};
  const double mt[4][4] = {{156, 22 * h, 54, -13 * h}, {22 * h, 4 * h * h, 13 * h, -3 * h * h},
                           {54, 13 * h, 156, -22 * h}, {-13 * h, -3 * h * h, -22 * h, 4 * h * h}};
  const double mr[4][4] = {{36, 3 * h, -36, 3 * h}, {3 * h, 4 * h * h, -3 * h, -h * h},
                           {-36, -3 * h, 36, -3 * h}, {3 * h, -h * h, -3 * h, 4 * h * h}};
  const double ct = rho * A * h / 420, cr = rho * I / (30 * h);
  for (int e = 0; e < ne; ++e)
    for (int i = 0; i < 4; ++i)
      for (int j = 0; j < 4; ++j) {
        Ka(2 * e + i, 2 * e + j) += c * ke[i][j];
        Ma(2 * e + i, 2 * e + j) += ct * mt[i][j] + cr * mr[i][j];
      }
  Ma(0, 0) += plug;
  Ma(1, 1) += plug * (D * D / 16 + plugLen * plugLen / 12);
  // M = R R^T (R lower), C = R^-1 K R^-T, into K.
  for (int j = 0; j < n; ++j) {
    double d = Ma(j, j);
    for (int k = 0; k < j; ++k) d -= Ma(j, k) * Ma(j, k);
    if (!(d > 0) || !std::isfinite(d)) {
      zeroOut();
      return;
    }
    Ma(j, j) = std::sqrt(d);
    for (int i = j + 1; i < n; ++i) {
      double s = Ma(i, j);
      for (int k = 0; k < j; ++k) s -= Ma(i, k) * Ma(j, k);
      Ma(i, j) = s / Ma(j, j);
    }
  }
  for (int col = 0; col < n; ++col)  // K <- R^-1 K (columns)
    for (int i = 0; i < n; ++i) {
      double s = Ka(i, col);
      for (int k = 0; k < i; ++k) s -= Ma(i, k) * Ka(k, col);
      Ka(i, col) = s / Ma(i, i);
    }
  for (int row = 0; row < n; ++row)  // K <- K R^-T (rows)
    for (int i = 0; i < n; ++i) {
      double s = Ka(row, i);
      for (int k = 0; k < i; ++k) s -= Ma(i, k) * Ka(row, k);
      Ka(row, i) = s / Ma(i, i);
    }
  if constexpr (kVecs)
    for (int i = 0; i < n; ++i) Va(i, i) = 1.0;
  for (int sweep = 0; sweep < 30; ++sweep) {
    double off = 0, diag = 0;
    for (int i = 0; i < n; ++i) {
      diag += Ka(i, i) * Ka(i, i);
      for (int j = i + 1; j < n; ++j) off += Ka(i, j) * Ka(i, j);
    }
    if (off < 1e-26 * diag) break;
    for (int p = 0; p < n; ++p)
      for (int q = p + 1; q < n; ++q) {
        if (std::fabs(Ka(p, q)) < 1e-300) continue;
        const double th = (Ka(q, q) - Ka(p, p)) / (2 * Ka(p, q));
        const double t = (th >= 0 ? 1 : -1) / (std::fabs(th) + std::sqrt(th * th + 1));
        const double cs = 1 / std::sqrt(t * t + 1), sn = t * cs;
        for (int k = 0; k < n; ++k) {
          const double kp = Ka(k, p), kq = Ka(k, q);
          Ka(k, p) = cs * kp - sn * kq;
          Ka(k, q) = sn * kp + cs * kq;
        }
        for (int k = 0; k < n; ++k) {
          const double pk = Ka(p, k), qk = Ka(q, k);
          Ka(p, k) = cs * pk - sn * qk;
          Ka(q, k) = sn * pk + cs * qk;
        }
        if constexpr (kVecs) {
          for (int k = 0; k < n; ++k) {
            const double vp = Va(k, p), vq = Va(k, q);
            Va(k, p) = cs * vp - sn * vq;
            Va(k, q) = sn * vp + cs * vq;
          }
        }
      }
  }
  int idx[n];
  for (int i = 0; i < n; ++i) idx[i] = i;
  std::sort(idx, idx + n, [&](int a, int b) {
    const double ka = Ka(a, a), kb = Ka(b, b);
    const bool af = std::isfinite(ka), bf = std::isfinite(kb);
    if (af != bf) return af;
    return af && ka < kb;
  });
  // (The two rigid motions first.) The mode's shape x = R^-T y: its top displacement x[0].
  for (int m = 0; m < want; ++m) {
    const int e = idx[m + 2];
    const double lam = Ka(e, e);
    f[m] = std::isfinite(lam) ? std::sqrt(std::max(lam, 0.0)) / (2 * kPi) : 0.0;
    if constexpr (kVecs) {
      double x[n];
      for (int i = n - 1; i >= 0; --i) {
        double s = Va(i, e);
        for (int k = i + 1; k < n; ++k) s -= Ma(k, i) * x[k];
        x[i] = s / Ma(i, i);
      }
      top[m] = std::fabs(x[0]);
      // (Between two nodes, the element's own cubic: its ends' displacements and slopes.)
      if constexpr (kShapes)
        for (int i = 0; i < nAt; ++i) {
          const double s = std::isfinite(at[i]) ? std::clamp(at[i] / h, 0.0, ne - 1e-9) : 0.0;
          const int e0 = std::clamp(int(s), 0, ne - 1);
          const double u = s - e0, u2 = u * u, u3 = u2 * u;
          const double w = (1 - 3 * u2 + 2 * u3) * x[2 * e0] + h * (u - 2 * u2 + u3) * x[2 * e0 + 1] +
                           (3 * u2 - 2 * u3) * x[2 * e0 + 2] + h * (u3 - u2) * x[2 * e0 + 3];
          phiAt[m * nAt + i] = x[0] < 0 ? -w : w;
        }
    }
  }
}
void tubeModes(double L, double D, double wall, double plug, double plugLen, int want, double* f, double* top) {
  tubeModesT<false, true>(L, D, wall, plug, plugLen, want, f, top, nullptr, 0, nullptr);
}
void tubeModesFreqOnly(double L, double D, double wall, double plug, double plugLen, int want, double* f) {
  tubeModesT<false, false>(L, D, wall, plug, plugLen, want, f, nullptr, nullptr, 0, nullptr);
}

// A tube: brass, hung by a cord near its top, struck on the cap at its top. Its bending modes
// (tubeModes), the 4th tuned to twice the note; each a doublet (the tube not quite round); its
// longitudinal mode, which only the stroke's share along the tube drives. Each mode's sound is set
// by its level under a hard impulse (`lv`, dB; fitted to the recorded sets, section 3.1 / 10), the
// hammer's contact then shaping it by face and speed.
struct TubeBody { double L = 0, M = 0, zc = 0, Ic = 0, Iz = 0, r = 0; };
// The damper's felts on a tube: the upper board's, 25 to 45 mm down from its top (under the cord's
// hole), and the lower board's, 120 to 140 mm down, pressing alike [est]: where one strip lies on
// a mode's node the other does not.
constexpr int kFeltAt = 6;
constexpr double kFeltPos[kFeltAt] = {0.025, 0.035, 0.045, 0.12, 0.13, 0.14};
void tubeKey(BarKey& k, double fs, double D, Rng& rng, TubeBody* body) {
  const double lossA = knobFrom("PJ_BELLS_LOSS", 0.11, 0, false, "a tube loss (1/s)");
  const double lossC = knobFrom("PJ_BELLS_LOSSCUBE", 0.025, 0, false, "a cubic tube loss (1/s)");
  const double split = knob("PJ_BELLS_SPLIT", 1.0), axial = knob("PJ_BELLS_AXIAL", 0.1);
  const double rawK = knobFrom("PJ_BELLS_RAWHIDE", 2e8, 0, true, "a rawhide stiffness (N/m^p)");
  const double woodK = knobFrom("PJ_BELLS_WOOD", 1.2e9, 0, true, "a wood stiffness (N/m^p)");
  const double level = knob("PJ_BELLS_TUBELEVEL", 1.6);
  const double plugK = knobFrom("PJ_BELLS_PLUG", 1.0, 0, false, "a plug mass scale");
  const double E = 105e9, rho = 8500, nu = 0.34, G = E / (2 * (1 + nu)), kap = 0.53;
  const double wall = 0.05 * D, Di = D - 2 * wall, r2 = (D * D + Di * Di) / 16;
  const double A = kPi / 4 * (D * D - Di * Di), I = kPi / 64 * (D * D * D * D - Di * Di * Di * Di);
  const double cb = std::sqrt(E * I / (rho * A)), shear = r2 * (1 + E / (kap * G));
  // (20 g for a 3/4" tube, as the area of its end.)
  const double plug = plugK * 0.02 * (D / 0.01905) * (D / 0.01905), plugLen = 0.015 * D / 0.01905;
  // The length: Timoshenko's 4th mode without the plug (f_EB / sqrt(1 + (beta r / L)^2 (1 +
  // E / (kappa G)))), then the elements' with it.
  auto f4 = [&](double L) {
    const double b = kBeta[3] / L;
    return b * b * cb / (2 * kPi) / std::sqrt(1 + b * b * shear);
  };
  double L = std::sqrt(kBeta[3] * kBeta[3] * cb / (2 * kPi * 2 * fs));
  for (int it = 0; it < 8; ++it) L *= std::sqrt(f4(L) / (2 * fs));
  double f[12], top[12];
  for (int it = 0; it < 2; ++it) {
    tubeModesFreqOnly(L, D, wall, plug, plugLen, 12, f);
    if (f[3] > 0) L *= std::sqrt(f[3] / (2 * fs));
  }
  // (The felt's shapes under it from the same solution, when the felt is built: PJ_BELLS_FELT or
  // PJ_BELLS_FELT_TOUCH; the plain solution otherwise, its rounding as before.)
  const bool shapes = knob("PJ_BELLS_FELT", 1) > 0 || knob("PJ_BELLS_FELT_TOUCH", 1) > 0;
  double phi[12 * kFeltAt] = {};
  if (shapes) tubeModesT<true, true>(L, D, wall, plug, plugLen, 12, f, top, kFeltPos, kFeltAt, phi);
  else tubeModes(L, D, wall, plug, plugLen, 12, f, top);
  const double M = rho * A * L + plug, mh = 0.15, tune = 2 * fs / f[3];
  {  // (its body as a rigid thing, for the swing: the plug a disc at the top)
    const double mt = rho * A * L, ri = Di / 2;
    body->L = L;
    body->M = M;
    body->zc = (mt * L / 2 + plug * plugLen / 2) / M;
    body->Ic = mt * (L * L / 12 + (L / 2 - body->zc) * (L / 2 - body->zc)) + plug * body->zc * body->zc;
    body->Iz = mt * (D * D / 4 + ri * ri) / 2 + plug * ri * ri / 2;
    body->r = D / 2;
  }
  // (Evened over the compass, about as the recorded sets are: the short tubes would be ~4 dB an
  // octave quieter.)
  const double even = level * 0.75 * std::pow(fs / 261.6, 0.63);
  k.f1 = fs;
  // Under a hard impulse (dB re the 5th): the low modes hardly radiate (a thin tube's two sides
  // against each other), the strike note's group the most.
  static const double lv[12] = {-40, -26, -18, -3, 0, -2, -4, -12, -18, -24, -30, -36};
  for (int n = 0; n < 12; ++n) {
    const double fn = f[n] * tune;
    if (fn * 1.01 > 20000) break;
    // (The split: 0.15 % at the 4th, a slow wah of ~1.5 Hz at C5, widening upwards, Hibbert's
    // "very wide" in the high partials: ~1 % at the 8th.)
    const double d = split * 0.0015 * std::exp2(0.65 * (n - 3)) * (0.5 + urand(rng));
    for (int h = 0; h < 2; ++h) {
      const int m = k.modes++;
      const double fm = fn * (h ? 1 + d / 2 : 1 - d / 2), w = 2 * kPi * fm;
      k.ratio[m] = fm / fs;
      k.hit[m] = top[n];
      // P4 ~35 s, P5-P6 15-25 s, P7 and up 3-8 s (the user's listening, section 3.5); the
      // weaker direction of a doublet dies faster (the recordings: 2-4 x).
      k.loss[m] = (lossA + lossC * std::pow(fm / 1000, 3)) * (h ? 1.5 : 1.0);
      k.rad[m] = even * std::pow(10.0, lv[n] / 20) / (w * top[n] * mh);
      double p2 = 0;
      for (int i = 0; i < kFeltAt; ++i) p2 += phi[n * kFeltAt + i] * phi[n * kFeltAt + i] / kFeltAt;
      k.feltPhi2[m] = p2;
      k.feltPhi[m] = 0.5 * (phi[n * kFeltAt + 1] + phi[n * kFeltAt + 4]);  // (the two strips' middles)
      k.dir[m] = h;
    }
    k.pair[k.modes - 2] = k.modes - 1;
  }
  // The longitudinal mode, c / 2L: driven by the stroke's share along the tube.
  {
    const double fl = std::sqrt(E / rho) / (2 * L), nrm = 1 / std::sqrt(M);
    const int m = k.modes++;
    k.ratio[m] = fl / fs;
    k.hit[m] = axial * 2 * nrm;
    k.hitVary[m] = 0.5 * axial * 2 * nrm;
    k.loss[m] = 0.45;
    k.rad[m] = even * std::pow(10.0, -22 / 20.0) / (2 * kPi * fl * 2 * nrm * mh);
    // (along the tube the felt only drags: its end's motion, sqrt(2 / M), x the felt's grip across)
    k.feltPhi2[m] = 2 / M;
  }
  k.theta0 = 2 * kPi * urand(rng);
  k.thetaVary = 0.17;  // (+-10 degrees: a careful player's horizontal blow)
  // The hammer: rolled rawhide, and its wood face (research/tubular_bells.md 4).
  k.mallet = mh; k.K = rawK; k.p = 1.5; k.hyst = 0.3;
  k.mallet2 = mh; k.K2 = woodK; k.p2 = 1.5; k.hyst2 = 0.05;
  k.knock[0] = 0.2; k.knock[1] = 1.0;
}

// A cast bronze bell, true-harmonic (Simpson) tuned, hanging still and struck on its sound bow:
// hum, prime, tierce, quint, nominal, superquint, octave nominal and two above (Lehr 1986's F4
// bell; the carillon bells' tierce a little sharp of the minor third). Each a doublet (a cast
// bell is less round than a tube). The hum and the prime ring longest; a big bell longer than a
// small one. Its mass ~ 2 t at C4, x 2 every four semitones down (Chime Master), at least 12 kg
// (the small bells are thick). The hammer: a padded face and an iron one, heavier for a bigger
// bell. Old-style tuning (PJ_BELLS_OLDSTYLE): the hum a little sharp, the prime flat.
void castBellKey(BarKey& k, double fs, bool carillon, Rng& rng) {
  const double oldStyle = knob("PJ_BELLS_OLDSTYLE", 0), level = knob("PJ_BELLS_BELLLEVEL", 0.45);
  const double ring = knobFrom("PJ_BELLS_BELLRING", 1.0, 0, true, "a bell ring time scale");
  const double split = knob("PJ_BELLS_SPLIT", 1.0);
  const double padK = knobFrom("PJ_BELLS_PADDED", 4e8, 0, true, "a padded stiffness (N/m^p)");
  const double ironK = knobFrom("PJ_BELLS_IRON", 1e10, 0, true, "an iron stiffness (N/m^p)");
  double r[9] = {0.5, 1, 1.205, 1.5, 2, 3.008, 4.174, 5.472, 6.832};
  if (oldStyle > 0) { r[0] *= std::exp2(oldStyle * 150 / 1200.0); r[1] *= std::exp2(-oldStyle * 120 / 1200.0); }
  static const double lv[9] = {-10, -6, -6, -22, 0, -5, -8, -12, -16};
  static const double t60[9] = {90, 50, 45, 15, 22, 7, 4, 2.5, 1.8};  // (s, a C4 bell) [est]
  static const double dsp[9] = {0.0025, 0.004, 0.003, 0.002, 0.0015, 0.0012, 0.001, 0.001, 0.001};
  // (PJ_BELLS_CARILLON_CLAPPER, 1: above G5 a treble carillon clapper ball is 40-180 g of bare iron,
  // not 273 g; the old heavy clapper's 0.36 ms contact low-passed the nominal (2 f_s) and superquint
  // so small bells struck like a sine an octave low. 0: the old clapper mass and 3e9 stiffness.)
  const bool kCarClapper = knob("PJ_BELLS_CARILLON_CLAPPER", 1) > 0;
  const double M = std::max(12.0, 2000 * std::pow(fs / 261.6, -3.0)), nrm = 1.5 / std::sqrt(0.25 * M);
  const double mh = carillon && kCarClapper
                        ? std::clamp(0.18 * std::pow(830.6 / fs, 1.2), 0.035, 0.25)
                        : std::clamp(1.5 * std::cbrt(M / 2000), 0.25, 6.0);
  const double size = std::pow(261.6 / fs, 0.8);
  const bool orders = knob("PJ_BELLS_ORDERS", 1) > 0;
  static const int kOrder[9] = {2, 2, 3, 3, 4, 4, 5, 6, 7};
  Rng lr(streamSeed(Stream::kBellListenAngle, uint32_t(std::lround(12 * std::log2(fs / 8.1758)))));
  const double psi = 2 * kPi * lr.unit();
  k.f1 = fs;
  for (int n = 0; n < 9; ++n) {
    const double f = fs * r[n];
    if (f * 1.01 > 20000) break;
    const double d = split * dsp[n] * (0.5 + urand(rng));
    for (int h = 0; h < 2; ++h) {
      const int m = k.modes++;
      const double fm = f * (h ? 1 + d / 2 : 1 - d / 2), w = 2 * kPi * fm;
      k.ratio[m] = fm / fs;
      k.hit[m] = nrm;
      k.loss[m] = 6.91 / std::min(150.0, ring * t60[n] * size) * (h ? 1.3 : 1.0);
      k.rad[m] = level * (carillon ? 0.88 * std::pow(fs / 830.6, 0.7) : 0.85) * std::pow(10.0, lv[n] / 20) / (w * nrm * mh);
      if (orders) {
        k.order[m] = kOrder[n];
        k.rad[m] *= std::sqrt(2.0) * (h ? std::sin(kOrder[n] * psi) : std::cos(kOrder[n] * psi));
      }
    }
    k.pair[k.modes - 2] = k.modes - 1;
  }
  k.theta0 = 2 * kPi * urand(rng);
  // (+-0.2 rad: as a tube's, when every partial was heard alike; by their orders, the same hammer's spot give
  // or take 2 degrees (a hung bell's hammer or clapper meets it where it always does): +-0.035 rad.)
  k.thetaVary = orders ? 0.035 : 0.2;
  // (A carillon's clappers are bare iron: the soft face there a lighter touch of it.)
  const double carK = knobFrom("PJ_BELLS_CARILLON", kCarClapper ? 1.5e10 : 3e9, 0, true, "a carillon clapper stiffness (N/m^p)");
  k.mallet = mh; k.K = carillon ? carK : padK; k.p = 1.5; k.hyst = carillon ? (kCarClapper ? 0.02 : 0.05) : 0.3;
  k.mallet2 = mh; k.K2 = ironK; k.p2 = 1.5; k.hyst2 = 0.02;
  k.knock[0] = k.knock[1] = 0;
}
}  // namespace

BarDesign tubularBellsDesign() {
  BarDesign d;
  d.name = "tubular-bells";
  d.lowMidi = 36;
  d.keys = 73;  // C2 .. C8
  // (PJ_BELLS_DYN, 1: a wider velocity curve (0.09..3.8 m/s, power 1.80, keeping v80 within 0.5 dB
  // of the old 1.75 m/s) and rawhide stiffness rising with velocity (0.35..1.40) so tubular bells
  // span ~35 dB pp..ff with monotonic brightness instead of 11.8 dB. 0: the old 0.5..3.0 m/s curve.)
  if (knob("PJ_BELLS_DYN", 1) > 0) {
    d.speedLo = 0.09; d.speedHi = 3.8; d.speedPow = 1.80;
    d.velStiffLo = 0.35; d.velStiffHi = 1.40; d.velStiffPow = 1.0;
  } else {
    d.speedLo = 0.5; d.speedHi = 3.0;
  }
  d.micDist = 1.5;
  // Dampers: a key's note-off brings the felt down unless the pedal (CC 64) holds them all off
  // (BarsPlayer::noteOff, setHold).
  d.dampers = true;
  d.damperTime = knobFrom("PJ_BELLS_DAMPER_TIME", 0.04, 0, true, "a damper time (s)");
  const double damper = knobFrom("PJ_BELLS_DAMPER", 20, 0, true, "a damper loss (1/s)");
  // The tubes' diameter (mm): 19.05 (3/4", as the recorded sets and the user's video), 31.8 or 38.1.
  const double D = std::min(100.0, knobFrom("PJ_BELLS_DIAMETER", 19.05, 1.0, false, "a tube diameter (mm)")) * 1e-3;
  // The felt on a tube as it is (PJ_BELLS_FELT 1; 0: one law for every mode, as before): each mode
  // taken by how much it moves under the felt's strip (its mean square displacement there, from the
  // tube's own shapes), the felt's loss rising with frequency as before (sqrt(f / 500), 0.7 .. 2.5);
  // the felt presses across the row, so of a doublet the direction pushing into it is taken fully
  // and the one sliding along it by the felt's grip only (PJ_BELLS_FELT_MU 0.4) [est]; the
  // longitudinal mode by the grip alone. Scaled so that the strike-note group (the 4th to the 6th
  // modes) of all the tubes is taken on the mean (of the log) as the old law took it.
  const bool feltShape = knob("PJ_BELLS_FELT", 1) > 0;
  const double mu = knobFrom("PJ_BELLS_FELT_MU", 0.4, 0, true, "a felt friction share");
  // The felt's own sound as it meets a ringing tube (PJ_BELLS_FELT_TOUCH, 1; 0: silent): the bar
  // thrown onto the tubes by its spring (its share for one tube ~30 g at 0.4 m/s: 12 mN s, a soft
  // 5 ms half-sine through the felt) and the felt's fibres rubbing on the moving tube (a friction
  // force fluctuating by ~0.5 N rms at the full press: 2 N x 0.5 x 0.5) [est].
  const double touch = knobFrom("PJ_BELLS_FELT_TOUCH", 1.0, 0, false, "a felt touch scale");
  d.feltPush = 0.012 * touch;
  d.feltPulseT = 0.005;
  d.feltRub = 0.5 * touch;
  // The swing (PJ_BELLS_SWING, 1: as computed; 0: none).
  const double swing = knobFrom("PJ_BELLS_SWING", 1.0, 0, false, "a swing scale");
  d.feltHold = 4.0;  // (the felt pressed on holds the tube: its swing and twist gone in ~1.7 s) [est]
  Rng rng(streamSeed(Stream::kTubularBellsBuild));  // (a bare 1515 until 2026-12-05)
  TubeBody body[BarDesign::kMaxKeys];
  for (int i = 0; i < d.keys; ++i) {
    BarKey& k = d.key[i];
    const int midi = d.lowMidi + i;
    const double fs = pitch(midi);  // the strike note
    const bool tube = midi >= kTubeLow && midi <= kTubeHigh;
    if (tube) tubeKey(k, fs, D, rng, &body[i]);
    else castBellKey(k, fs, midi > kTubeHigh, rng);
    for (int m = 0; m < k.modes; ++m) {
      if (fs * k.ratio[m] > 20000) { k.hit[m] = k.hitVary[m] = 0; k.rad[m] = 0; }
      // The damper (research/tubular_bells.md 2, 6): the felt bar pressed against the tube's side,
      // the higher modes (shorter waves, more motion in the felt) taken sooner. PJ_BELLS_DAMPER
      // (1/s at 500 Hz: 20, ~0.35 s to -60 dB). The bells beyond the tubes have none on a real set;
      // a file's note-off asks for the stop all the same: a hand on the heavier bell, 0.6 of it.
      const double f = fs * k.ratio[m];
      k.damp[m] = damper * (tube ? 1.0 : 0.6) * std::clamp(std::sqrt(f / 500), 0.7, 2.5);
    }
    k.x = 1.6 * ((i + 0.5) / d.keys - 0.5);
  }
  if (feltShape) {
    double lnOld = 0, lnNew = 0;
    int n = 0;
    for (int pass = 0; pass < 2; ++pass) {
      if (pass && n == 0) break;
      const double scale = pass ? std::exp((lnOld - lnNew) / n) : 1.0;
      for (int i = kTubeLow - d.lowMidi; i <= kTubeHigh - d.lowMidi; ++i) {
        BarKey& k = d.key[i];
        const double c = std::cos(k.theta0), sn = std::sin(k.theta0);
        for (int m = 0; m < k.modes; ++m) {
          const double share = k.dir[m] == 0 ? c * c + mu * sn * sn : k.dir[m] == 1 ? sn * sn + mu * c * c : mu;
          const double law = std::clamp(std::sqrt(k.f1 * k.ratio[m] / 500), 0.7, 2.5), r = law * k.feltPhi2[m] * share;
          if (pass) k.damp[m] = std::isfinite(scale * r) ? scale * r : k.damp[m];
          else if (m >= 6 && m < 12 && r > 0 && std::isfinite(r)) {
            lnOld += std::log(damper * law);
            lnNew += std::log(r);
            ++n;
          }
        }
      }
    }
  }
  // The swing (research/tubular_bells.md 5, 11 item 7). A tube hangs by a cord looped through a
  // hole 20 mm under its top and over a peg 40 mm above it; the blow at its top swings it as a
  // double pendulum (the cord, the tube), whose slow mode is the tube rocking about its hole
  // (0.57 Hz at C4, 0.72 at G5): the quick one (the cord's, ~4.6 Hz) the felt-lined guide boards
  // stop at once. Its damping: ~20 s to -60 dB [est]. It moves the tube's middle a few mm towards
  // and away from the listener: the sound's way changing by tens of microseconds, its strength by
  // the distance. The twist: a blow missing the axis by e grips the cap's rim (the rawhide's
  // friction, at most 0.3 of the blow) and turns the tube on its cord, which turns it back as a
  // bifilar hanger (the cord's two legs 2r apart at the hole, a 6 mm peg above): ~1.4 Hz, ~4 s to
  // -60 dB [est]; the misses within +-0.5 mm (PJ_BELLS_TWIST, mm), each stroke anew. The modes
  // sound as dipoles across the tube, so the twist turns each doublet's two directions against the
  // listener. Each tube its own cord, peg and damping (an Rng seeded by its key).
  if (swing > 0)
    for (int i = kTubeLow - d.lowMidi; i <= kTubeHigh - d.lowMidi; ++i) {
      BarKey& k = d.key[i];
      const TubeBody& b = body[i];
      Rng tr(streamSeed(Stream::kBarsKey, uint32_t(d.lowMidi + i)));
      const double g = 9.81, ah = 0.02, l = 0.04 * (1 + 0.25 * tr.sym()), dd = b.zc - ah, M = b.M;
      // det(Km - lam Mm) = 0, Mm = [[M l^2, M l d], [M l d, M d^2 + Ic]], Km = diag(M g l, M g d).
      const double qa = M * l * l * b.Ic, qb = -M * g * l * (M * dd * dd + b.Ic + M * dd * l), qc = M * M * g * g * l * dd;
      const double lam = (-qb - std::sqrt(qb * qb - 4 * qa * qc)) / (2 * qa);
      double u0 = lam * dd / (g - lam * l), u1 = 1;
      const double nn = std::sqrt(M * l * l * u0 * u0 + 2 * M * l * dd * u0 * u1 + (M * dd * dd + b.Ic) * u1 * u1);
      u0 /= nn; u1 /= nn;
      k.swing = true;
      k.swW = std::sqrt(lam);
      k.swA = 6.91 / (20 * (1 + 0.2 * tr.sym()));
      k.swGamma = swing * (l * u0 - ah * u1);
      k.swCm = l * u0 + dd * u1;
      k.swToward = -(0.6 + 0.4 * tr.unit());  // (the blow pushes it away from the player, the listeners beyond him)
      const double peg = 0.006 * (1 + 0.25 * tr.sym()), kt = M * g * peg * 2 * b.r / (4 * l);
      k.twW = std::sqrt(kt / b.Iz);
      k.twA = 6.91 / (4 * (1 + 0.2 * tr.sym()));
      const double mh = k.mallet, mred = 1 / (1 / mh + b.r * b.r / b.Iz);
      k.twShare = mred / (1.5 * mh) / b.r;
      k.twCap = 0.3;
      k.twGain = swing * b.r / b.Iz;
    }
  d.swingMiss = knob("PJ_BELLS_TWIST", 0.5) * 1e-3;
  // The cap's rim under the blow: a short metallic tick (the wood face's more than the rawhide's).
  const double kn = knob("PJ_BELLS_CLICK", 1.0);
  const double f[3] = {3200, 5100, 7400}, t60[3] = {0.02, 0.015, 0.01}, g[3] = {0.5, 0.4, 0.3};
  for (int i = 0; i < 3; ++i) { d.knockF[i] = f[i]; d.knockT[i] = t60[i]; d.knockG[i] = kn * g[i]; }
  return d;
}

// --- The music box: C4 .. C8.

BarDesign musicBoxDesign() {
  BarDesign d;
  d.name = "music-box";
  d.keys = 49;
  d.lowMidi = 60;
  d.micDist = 0.5;
  d.micApart = 0.2;
  d.speedLo = 0.5; d.speedHi = 1.5;  // (a pin bends every tooth much alike)
  const double zeta = knobFrom("PJ_MUSICBOX_LOSS", 8e-4, 0, false, "a tooth loss");
  const double boxCorner = knobFrom("PJ_MUSICBOX_BOX", 300, 0, true, "a box corner frequency (Hz)");
  const double slip = knobFrom("PJ_MUSICBOX_SLIP", 0.5e-3, 0, false, "a pin slip time (s)");
  // A tooth clamped at its root: uniform 1 : 6.267 : 17.55 : 34.39; leaded bass teeth carry a tip
  // mass (mu ~ 0.25 at C4 tapering to 0 in the treble), lowering the fundamental more than the
  // overtones so their ratios rise to 1 : 7.208 : 21.41 : 43.42 (PJ_MUSICBOX_LEAD=1; 0: uniform).
  const bool kLead = knob("PJ_MUSICBOX_LEAD", 1) > 0;
  for (int i = 0; i < d.keys; ++i) {
    BarKey& k = d.key[i];
    const double t = i / (d.keys - 1.0);
    const double lead = kLead ? (1 - t) * (1 - t) : 0.0;
    const double r[4] = {1.0, 6.267 + 0.941 * lead, 17.55 + 3.86 * lead, 34.39 + 9.03 * lead};
    k.f1 = pitch(d.lowMidi + i);
    const double mass = logLerp(2.5e-3, 0.25e-3, t), nrm = 1 / std::sqrt(mass);  // (the bass teeth leaded)
    for (int m = 0; m < 4; ++m) {
      const int j = k.modes++;
      const double f = k.f1 * r[m];
      k.ratio[j] = r[m];
      // The tooth's tip; the pin does not let go all at once (it slides
      // off over `slip` s), which the high modes are too quick to feel fully.
      k.hit[j] = 2 * (m % 2 ? -1 : 1) * nrm / std::sqrt(1 + (kPi * f * slip) * (kPi * f * slip));
      k.loss[j] = zeta * (1 + 1.5 * m) * 2 * kPi * f;
      // The tooth itself is far too small to be heard: its root shakes the
      // comb (each mode by how much of the tooth it moves one way: 0.78,
      // 0.43, 0.25, 0.18), the comb the box's wood, which sounds what lies
      // in its range.
      const double share[4] = {0.783, 0.434, 0.254, 0.182};
      const double box = (f * f) / (f * f + boxCorner * boxCorner) / (1 + (f / 7000) * (f / 7000));
      k.rad[j] = 2.0e-4 * nrm * share[m] * box;
      if (f > 21000) { k.hit[j] = 0; k.rad[j] = 0; }
    }
    k.pluck = true;
    k.K = 0.6;  // N per m/s: how far the pin bends the tooth before it slips
    k.x = 0.15 * ((i + 0.5) / d.keys - 0.5);
  }
  // The pin slipping off and the comb's snap into the box.
  const double f[4] = {420, 900, 1700, 3100}, t60[4] = {0.05, 0.04, 0.03, 0.02}, g[4] = {0.6, 0.8, 0.6, 0.4};
  const double kn = knob("PJ_MUSICBOX_TICK", 1.0);
  for (int i = 0; i < 4; ++i) { d.knockF[i] = f[i]; d.knockT[i] = t60[i]; d.knockG[i] = kn * g[i]; }
  return d;
}

bool barDesignFor(const char* name, BarDesign* d) {
  if (!std::strcmp(name, "celesta")) *d = celestaDesign();
  else if (!std::strcmp(name, "glockenspiel")) *d = glockenspielDesign();
  else if (!std::strcmp(name, "marimba")) *d = marimbaDesign();
  else if (!std::strcmp(name, "xylophone")) *d = xylophoneDesign();
  else if (!std::strcmp(name, "tubular-bells")) *d = tubularBellsDesign();
  else if (!std::strcmp(name, "music-box")) *d = musicBoxDesign();
  else return false;
  return true;
}

namespace {
std::string barEnvFingerprint(const char* name) {
  static const char* const kCel[] = {"PJ_CEL_A4", "PJ_CEL_FELTLOSS", "PJ_CEL_STEELLOSS", "PJ_CEL_BOXLOSS",
                                     "PJ_CEL_BOXDETUNE", "PJ_CEL_RING", "PJ_CEL_HARD", "PJ_CEL_OFFCENTRE",
                                     "PJ_CEL_PLATE", "PJ_CEL_RESTRIKE", "PJ_CEL_RESTRIKE_TIME", "PJ_CEL_DAMPER",
                                     "PJ_CEL_BOXTILT", "PJ_CEL_OVERTONEFLAT", "PJ_CEL_VOICING", "PJ_CEL_KNOCK", nullptr};
  static const char* const kGlock[] = {"PJ_BARS_COMPUTED", "PJ_GLOCK_LOSS", "PJ_GLOCK_RAIL", "PJ_GLOCK_HARD",
                                       "PJ_GLOCK_VELHARD", "PJ_GLOCK_MALLET", "PJ_GLOCK_TIMO", nullptr};
  static const char* const kMar[] = {"PJ_BARS_COMPUTED", "PJ_MARIMBA_UNTUNED", "PJ_MARIMBA_HARD", "PJ_MARIMBA_LOSS",
                                     "PJ_MARIMBA_TUBE", "PJ_MARIMBA_OVERTONE", "PJ_MARIMBA_COMPUTED",
                                     "PJ_MARIMBA_VELHARD", "PJ_MARIMBA_TUBE_EVEN", nullptr};
  static const char* const kXylo[] = {"PJ_BARS_COMPUTED", "PJ_XYLO_HARD", "PJ_XYLO_VELHARD", "PJ_XYLO_LOSS",
                                      "PJ_XYLO_TUBE", "PJ_XYLO_OVERTONE", nullptr};
  static const char* const kBells[] = {"PJ_BELLS_DYN", "PJ_BELLS_DAMPER_TIME", "PJ_BELLS_DAMPER", "PJ_BELLS_DIAMETER",
                                       "PJ_BELLS_FELT", "PJ_BELLS_FELT_MU", "PJ_BELLS_FELT_TOUCH", "PJ_BELLS_SWING",
                                       "PJ_BELLS_TWIST", "PJ_BELLS_CLICK", "PJ_BELLS_LOSS", "PJ_BELLS_LOSSCUBE",
                                       "PJ_BELLS_SPLIT", "PJ_BELLS_AXIAL", "PJ_BELLS_RAWHIDE", "PJ_BELLS_WOOD",
                                       "PJ_BELLS_TUBELEVEL", "PJ_BELLS_PLUG", "PJ_BELLS_OLDSTYLE", "PJ_BELLS_BELLLEVEL",
                                       "PJ_BELLS_BELLRING", "PJ_BELLS_PADDED", "PJ_BELLS_IRON",
                                       "PJ_BELLS_CARILLON_CLAPPER", "PJ_BELLS_ORDERS", "PJ_BELLS_CARILLON", nullptr};
  static const char* const kMb[] = {"PJ_MUSICBOX_LOSS", "PJ_MUSICBOX_BOX", "PJ_MUSICBOX_SLIP", "PJ_MUSICBOX_LEAD",
                                    "PJ_MUSICBOX_TICK", nullptr};
  const char* const* vars = nullptr;
  if (!std::strcmp(name, "celesta")) vars = kCel;
  else if (!std::strcmp(name, "glockenspiel")) vars = kGlock;
  else if (!std::strcmp(name, "marimba")) vars = kMar;
  else if (!std::strcmp(name, "xylophone")) vars = kXylo;
  else if (!std::strcmp(name, "tubular-bells")) vars = kBells;
  else if (!std::strcmp(name, "music-box")) vars = kMb;
  char buf[96];
  std::snprintf(buf, sizeof buf, "%s|%.9g|%d|", name, concertPitchCents(), tunedToMaqam() ? 1 : 0);
  std::string key(buf);
  if (vars) {
    for (int i = 0; vars[i]; ++i) {
      const char* v = std::getenv(vars[i]);
      if (v) {
        key.append(vars[i]);
        key.push_back('=');
        key.append(v);
        key.push_back(';');
      }
    }
  }
  return key;
}
}  // namespace

std::shared_ptr<const BarDesign> barDesignShared(const char* name) {
  if (!name) return nullptr;
  if (std::strcmp(name, "celesta") != 0 && std::strcmp(name, "glockenspiel") != 0 &&
      std::strcmp(name, "marimba") != 0 && std::strcmp(name, "xylophone") != 0 &&
      std::strcmp(name, "tubular-bells") != 0 && std::strcmp(name, "music-box") != 0)
    return nullptr;
  const std::string key = barEnvFingerprint(name);
  static std::mutex mu;
  static std::map<std::string, std::shared_ptr<const BarDesign>> cache;
  {
    std::lock_guard<std::mutex> lock(mu);
    auto it = cache.find(key);
    if (it != cache.end()) return it->second;
  }
  auto built = std::make_shared<BarDesign>();
  if (!barDesignFor(name, built.get())) return nullptr;
  std::lock_guard<std::mutex> lock(mu);
  auto& slot = cache[key];
  if (!slot) slot = built;
  return slot;
}

// --- The engine.

namespace {
// A damped oscillator's step over t s (x'' + 2 a x' + w0^2 x = 0): (x, v) -> (a11 x + a12 v, a21 x + a22 v).
void oscStep(double a, double w0, double t, double* a11, double* a12, double* a21, double* a22) {
  const double w = std::sqrt(std::max(w0 * w0 - a * a, 1e-9));
  const double g = std::exp(-a * t), c = std::cos(w * t), s = std::sin(w * t);
  *a11 = g * (c + a / w * s);
  *a12 = g * s / w;
  *a21 = -g * (w0 * w0 / w) * s;
  *a22 = g * (c - a / w * s);
}
}  // namespace

bool& charleoPlays() {
  static bool on = false;
  return on;
}

Bars::Bars(double fs, const BarDesign& design) : Bars(fs, std::make_shared<BarDesign>(design)) {}

Bars::Bars(double fs, std::shared_ptr<const BarDesign> design)
    : dPtr_(std::move(design)), d_(*dPtr_), fs_(fs), dt_(1 / fs) {
  n_ = std::min(d_.keys, kMaxKeys);
  // The charleo (the marimba de tecomates' and the Guatemalan and Chiapas marimba's voice): a membrane (pig gut,
  // once a spider's egg-sac silk) over a small hole at the foot of each resonator, waxed round its rim. The air
  // in the tube pushes it; tuned over the tube (~1.35 x) it follows the pressure, hardening as it stretches (a
  // Duffing spring); a strong stroke swings it onto the hole's rim each period, and the slap is the buzz, at the
  // note's own pitch, gone from a soft stroke and as the note dies. PJ_CHARLEO: 1 always, 0 never, -1 by the
  // piece (charleoPlays); PJ_CHARLEO_RIM: the air mode's swing at the rim; PJ_CHARLEO_OUT: its share of the sound.
  if (std::strcmp(d_.name, "marimba") == 0) {
    const double kOn = knob("PJ_CHARLEO", -1);
    charleo_ = kOn > 0 || (kOn < 0 && charleoPlays());
    cRim_ = float(knobFrom("PJ_CHARLEO_RIM", 1.2e-5, 0, true, "a charleo rim amplitude"));
    cOut_ = float(knob("PJ_CHARLEO_OUT", 0.11));
    cHard_ = float(knobFrom("PJ_CHARLEO_HARD", 0.5, 0, false, "a charleo hardening"));
    cTune_ = float(knobFrom("PJ_CHARLEO_TUNE", 1.35, 0, true, "a charleo tuning ratio"));
    charleoPeak_ = charleo_ && knob("PJ_CHARLEO_PEAK", 0) > 0;
  }
  for (int i = 0; i < 4; ++i) {
    if (d_.knockF[i] <= 0) continue;
    const double w = 2 * kPi * d_.knockF[i], a = 6.91 / d_.knockT[i], gd = std::exp(-a * dt_), c = std::cos(w * dt_), sn = std::sin(w * dt_);
    Case k;
    k.a11 = float(gd * c); k.a12 = float(gd * sn / w); k.a21 = float(-gd * w * sn); k.a22 = float(gd * c);
    k.gain = float(d_.knockG[i]);
    case_.push_back(k);
  }
  for (int i = 0; i < n_; ++i) {
    Key& k = key_[i];
    const BarKey& b = d_.key[i];
    k.nm = std::min(b.modes, kModes);
    for (int m = 0; m < k.nm; ++m) {
      const double wr = 2 * kPi * b.f1 * b.ratio[m];
      k.w2[m] = float(wr * wr);
      k.hit[m] = float(b.hit[m]);
      k.damp[m] = float(b.damp[m]);
      k.couple[m] = float(b.couple[m]);
      k.rad[m] = float(b.rad[m]);
    }
    if (b.resonator) {
      const double wr = 2 * kPi * b.resF;
      k.w2[kModes] = float(wr * wr);
      k.rad[kModes] = float(b.resRad);
    }
    k.cRim = b.resonator ? float(cRim_ * std::pow(b.resF / 392.0, -0.8)) : 1.0f;
    k.damperWant = d_.dampers ? 1 : 0;
    k.engage = d_.dampers ? 1 : 0;
    const double dl = std::hypot(b.x + d_.micApart / 2, d_.micDist), dr = std::hypot(b.x - d_.micApart / 2, d_.micDist);
    k.gainL = float(d_.micDist / dl);
    k.gainR = float(d_.micDist / dr);
    k.nA = float(std::cos(b.theta0));
    k.nB = float(std::sin(b.theta0));
    for (int m = 0; m < k.nm; ++m) {
      k.felt |= b.feltPhi[m] != 0;
      k.radD[b.dir[m]][m] = float(b.rad[m]);
    }
    coefs(k, b);
  }
}

void Bars::swingCoefs(Key& k, const BarKey& b) {
  const double hold = k.engage * d_.feltHold;
  oscStep(b.swA + hold, b.swW, dt_, &k.s11, &k.s12, &k.s21, &k.s22);
  oscStep(b.twA + hold, b.twW, dt_, &k.t11, &k.t12, &k.t21, &k.t22);
}

// A tube asleep (silent) went on swinging: its swing and twist brought to now.
void Bars::catchUp(Key& k, const BarKey& b) {
  const double t = double(clk_ - k.at) * dt_, hold = k.engage * d_.feltHold;
  double a11, a12, a21, a22;
  oscStep(b.swA + hold, b.swW, t, &a11, &a12, &a21, &a22);
  const double x = k.sx, v = k.sv;
  k.sx = a11 * x + a12 * v;
  k.sv = a21 * x + a22 * v;
  oscStep(b.twA + hold, b.twW, t, &a11, &a12, &a21, &a22);
  const double q = k.tq, w = k.tv;
  k.tq = a11 * q + a12 * w;
  k.tv = a21 * q + a22 * w;
  k.at = clk_;
}

void Bars::coefs(Key& k, const BarKey& b) {
  for (int m = 0; m <= kModes; ++m) {
    if (m >= k.nm && m < kModes) continue;
    if (m == kModes && !b.resonator) continue;
    const double own = m < kModes ? b.loss[m] : b.resLoss;
    const double a = own + (m < kModes ? k.engage * k.damp[m] : 0), w0 = std::sqrt(double(k.w2[m]));
    const double w = std::sqrt(std::max(w0 * w0 - a * a, 1.0));
    const double g = std::exp(-a * dt_), c = std::cos(w * dt_), s = std::sin(w * dt_);
    k.a11[m] = float(g * (c + a / w * s));
    k.a12[m] = float(g * s / w);
    k.a21[m] = float(-g * (w0 * w0 / w) * s);
    k.a22[m] = float(g * (c - a / w * s));
  }
  if (b.swing) swingCoefs(k, b);
}

void Bars::seed(unsigned s) {
  seed_ = s;
  rng_.reseed(s == 0 ? 2024ull : streamSeed(Stream::kBarsStrike, s));
  feltRng_.reseed(s == 0 ? 2025ull : streamSeed(Stream::kBarsFelt, s));
}

void Bars::resetKey(int i) {
  Key& k = key_[i];
  const BarKey& b = d_.key[i];
  std::fill(k.q, k.q + kModes + 1, 0.0f);
  std::fill(k.v, k.v + kModes + 1, 0.0f);
  k.hammerOn = false;
  k.active = false;
  k.quiet = 0;
  k.tick = 0;
  k.touchT = -1;
  k.sx = k.sv = k.tq = k.tv = 0;
  k.mx = k.mv = 0;
  k.rub = k.dPrev = 0;
  k.gA = k.gB = 1;
  k.dgA = k.dgB = 0;
  std::fill(k.line, k.line + 8, 0.0f);
  k.linePos = 0;
  k.at = clk_;
  coefs(k, b);
}

void Bars::reset() {
  clk_ = 0;
  for (int i = 0; i < n_; ++i) {
    Key& k = key_[i];
    const BarKey& b = d_.key[i];
    k.cents = 0;
    for (int m = 0; m < k.nm; ++m) {
      const double wr = 2 * kPi * b.f1 * b.ratio[m];
      k.w2[m] = float(wr * wr);
    }
    k.damperWant = d_.dampers ? 1.0f : 0.0f;
    k.engage = k.damperWant;
    resetKey(i);
  }
  nActive_ = 0;
  prevL_ = prevR_ = side_ = 0;
  joinL_.reset();
  joinR_.reset();
  knockIn_ = 0;
  knockOn_ = false;
  for (Case& c : case_) c.x = c.v = 0;
  charleoPk_ = 0;
  charleoTk_ = 0;
  seed(seed_);
}

void Bars::retune(int key, double cents) {
  if (key < 0 || key >= n_) return;
  Key& k = key_[key];
  const BarKey& b = d_.key[key];
  k.cents = cents;
  const double f1 = b.f1 * std::exp2(cents / 1200);
  for (int m = 0; m < k.nm; ++m) {
    const double wr = 2 * kPi * f1 * b.ratio[m];
    k.w2[m] = float(wr * wr);
  }
  coefs(k, b);
}

// Part of a key's ring taken in one sample, its speed's change deltaY: that is no sound; and the wave (the acceleration) goes
// on from where it was, the difference dying over 2 ms (until 2026-12-26 it jumped: the celesta's repeated notes, 0.05 of the peak).
// (join false: a plucked tooth, let go in this very sample: the line would take part of the new note's start.)
void Bars::ringTaken(int key, float deltaY, bool join) {
  const Key& k = key_[key];
  prevL_ += k.gainL * deltaY;
  prevR_ += k.gainR * deltaY;
  if (seats_ && seatOf_[key] >= 0) seatPrev_[seatOf_[key]] += 0.5f * (k.gainL + k.gainR) * deltaY;
  if (!join) return;
  joinL_.mark(int(2e-3 * fs_));
  joinR_.mark(int(2e-3 * fs_));
}

void Bars::strike(int key, double speed, int face, double hardness) {
  if (key < 0 || key >= n_ || !(speed > 0) || !std::isfinite(speed)) return;
  Key& k = key_[key];
  const BarKey& b = d_.key[key];
  // The face that meets it.
  const bool second = face == 1 && b.mallet2 > 0;
  const double mMass = second ? b.mallet2 : b.mallet;
  const double mK = (second ? b.K2 : b.K) * hardness;
  if (!b.pluck && (!(mK > 0) || !std::isfinite(mK) || !(mMass > 0) || !std::isfinite(mMass))) return;
  k.mMass = float(mMass);
  k.mK = float(mK);
  k.mP = float(second ? b.p2 : b.p);
  k.mHyst = float(second ? b.hyst2 : b.hyst);
  k.knockGain = float(b.knock[second ? 1 : 0]);
  // Where the mallet lands this time, and from which side (a doublet's share).
  const double stray = 2 * urand(rng_) - 1;
  const double th = b.theta0 + b.thetaVary * (2 * urand(rng_) - 1), ct = std::cos(th), st = std::sin(th);
  double g = 0;
  for (int m = 0; m < k.nm; ++m) k.hit[m] = float(b.hit[m] + stray * b.hitVary[m]);
  for (int m = 0; m < k.nm; ++m)
    if (b.pair[m] > m && b.pair[m] < k.nm) {
      const float h = k.hit[m];
      const double cm = b.order[m] == 1 ? ct : std::cos(b.order[m] * th), sm = b.order[m] == 1 ? st : std::sin(b.order[m] * th);
      k.hit[m] = float(h * cm);
      k.hit[b.pair[m]] = float(h * sm);
    }
  for (int m = 0; m < k.nm; ++m) g += double(k.hit[m]) * k.hit[m];
  // (Still ringing: the mallet's felt, pressed into the moving piece, takes part of each mode's
  // swing where that mode moves, before its own blow goes in. Adjust prevL_/prevR_ by the instantaneous
  // velocity jump so the output backward-difference differentiator does not emit an fs-scaled click.)
  if (k.active && !b.pluck) {
    float deltaY = 0;
    for (int m = 0; m < k.nm; ++m)
      if (b.restrikeLn[m] < 0) {
        const float left = float(std::exp(b.restrikeLn[m]));
        const float oldV = k.v[m];
        k.q[m] *= left;
        k.v[m] *= left;
        deltaY += k.rad[m] * (k.v[m] - oldV);
      }
    if (!b.swing && deltaY != 0.0f) ringTaken(key, deltaY);
  }
  k.rub = 0;
  if (b.swing) {
    // (its swing and twist caught up if it slept; this blow's miss of the axis: the twist's grip)
    if (!k.active) catchUp(k, b);
    k.twNow = std::clamp(b.twShare * d_.swingMiss * feltRng_.sym(), -b.twCap, b.twCap);
    const double c = std::cos(k.tq), sn = std::sin(k.tq);
    k.gA = float(c + sn);
    k.gB = float(c - sn);
    k.dgA = k.dgB = 0;
  }
  const bool wasActive = k.active;
  if (!k.active) { k.active = true; k.quiet = 0; active_[nActive_++] = key; }
  if (b.pluck) {
    // Bent by the pin and let go: when a ringing tooth is caught again, the pin/damper absorbs
    // half its existing energy before snapping off (PJ_MUSICBOX_REPLUCK=1; 0: pure additive).
    static const bool kMbRepluck = knob("PJ_MUSICBOX_REPLUCK", 1) > 0;
    if (kMbRepluck && wasActive) {
      float deltaY = 0;
      for (int m = 0; m < k.nm; ++m) {
        const float oldV = k.v[m];
        k.q[m] *= 0.7f;
        k.v[m] *= 0.7f;
        deltaY += k.rad[m] * (k.v[m] - oldV);
      }
      if (!b.swing && deltaY != 0.0f) ringTaken(key, deltaY, false);
    }
    const double force = b.K * speed;
    for (int m = 0; m < k.nm; ++m) k.q[m] += float(k.hit[m] * force / k.w2[m]);
    knockIn_ += float(force * fs_ * 0.02);
    return;
  }
  k.G = float(dt_ * dt_ * (g + 1 / k.mMass));
  double h = 0;
  for (int m = 0; m < k.nm; ++m) h += double(k.hit[m]) * k.q[m];
  k.hz = h + 1e-5;  // from above, a hair over the piece as it is now
  k.hv = -speed;
  k.hammerOn = true;
  k.dPrev = 0;
}

void Bars::damper(int key, float depth) {
  if (key < 0 || key >= n_ || !d_.dampers) return;
  Key& k = key_[key];
  k.damperWant = std::clamp(depth, 0.0f, 1.0f);
  if (!k.active && k.engage != k.damperWant) {
    if (d_.key[key].swing) catchUp(k, d_.key[key]);  // (its sleep so far by the felt as it was)
    k.engage = k.damperWant; coefs(k, d_.key[key]); }
}

float Bars::sample() {
  float l = 0, r = 0;
  float maxCharleoAir = 0;
  const float dt = float(dt_);
  for (int a = 0; a < nActive_; ++a) {
    const int ki = active_[a];
    Key& k = key_[ki];
    const BarKey& b = d_.key[ki];
    // The damper coming down or going up.
    const float want = k.damperWant;
    if (k.engage != want) {
      // (the felt meeting the ringing tube: its push, harder the further it comes down)
      if (k.felt && want > k.engage && k.engage <= 0.0f && d_.feltPush > 0) { k.touchT = 0; k.touchJ = d_.feltPush * want; }
      const float step = float(dt_ / d_.damperTime);
      k.engage = want > k.engage ? std::min(want, k.engage + step) : std::max(want, k.engage - 4 * step);
      if ((++k.tick & 15) == 0 || k.engage == want) coefs(k, b);
    }
    float f[kModes + 1] = {};
    // The mallet: what is between it and the piece (felt, yarn, a hard
    // head), its force found for the end of the sample by safeguarded Newton-Raphson.
    if (k.hammerOn) {
      float h = 0, hv = 0;
      for (int m = 0; m < k.nm; ++m) { h += k.hit[m] * k.q[m]; hv += k.hit[m] * k.v[m]; }
      const double free = (h - k.hz) + dt_ * (hv - k.hv);
      double force = 0, d = 0;
      if (free > 0) {
        const double hyst = 1 + k.mHyst * std::clamp((free - k.dPrev) / dt_, -2.0, 6.0);
        const double K = k.mK, P = k.mP, c = k.G * K * hyst;
        if (c > 0 && std::isfinite(c)) {
          const bool p15 = P == 1.5, p25 = P == 2.5;
          auto powP = [&](double x) {
            if (p15) return x * std::sqrt(x);
            if (p25) return x * x * std::sqrt(x);
            return fastPow(x, P);
          };
          auto powPm1 = [&](double x) {
            if (p15) return std::sqrt(x);
            if (p25) return x * std::sqrt(x);
            return fastPow(x, P - 1.0);
          };
          double lo = 0.0, hi = free;
          d = (k.dPrev > 0.0f && double(k.dPrev) < free) ? double(k.dPrev) : 0.5 * free;
          const double tol = 1e-11 * free;
          for (int it = 0; it < 24; ++it) {
            const double dp = powP(d);
            const double fval = d + c * dp - free;
            if (fval > 0.0) hi = d;
            else lo = d;
            if (hi - lo <= tol || std::fabs(fval) <= tol) break;
            const double df = 1.0 + c * P * powPm1(d);
            const double next = df > 0.0 ? d - fval / df : 0.5 * (lo + hi);
            d = (next > lo && next < hi) ? next : 0.5 * (lo + hi);
          }
          force = std::max(0.0, K * powP(d) * hyst);
        }
      }
      k.dPrev = float(d);
      knockIn_ += float(force) * k.knockGain;
      k.hv += dt_ * force / k.mMass;
      k.hz += dt_ * k.hv;
      for (int m = 0; m < k.nm; ++m) f[m] -= k.hit[m] * float(force);
      if (b.swing) {  // (the blow's push on the tube's hanging, and its grip on the rim)
        k.sv += b.swGamma * force * dt_;
        k.tv += k.twNow * b.twGain * force * dt_;
      }
      if (force == 0 && k.hv > 0) k.hammerOn = false;  // thrown back: it is taken away
    }
    // The felt's own sound: its push as it meets the tube (a half-sine, across the row), and its
    // fibres rubbing on the moving tube (a fluctuating friction, along the row), as long as the
    // tube moves under it.
    if (k.felt && k.engage > 0) {
      if (k.touchT >= 0) {
        const double T = d_.feltPulseT, F = k.touchJ * kPi / (2 * T) * std::sin(kPi * k.touchT / T);
        for (int m = 0; m < k.nm; ++m)
          if (b.dir[m] < 2) f[m] += float(F * b.feltPhi[m] * (b.dir[m] == 0 ? k.nA : k.nB));
        k.touchT += dt_;
        if (k.touchT >= T) k.touchT = -1;
      }
      if (d_.feltRub > 0) {
        // (its strength by the tube's speed under the felt, rms over the modes, every 8 samples)
        if ((clk_ & 7) == 0) {
          float e = 0;
          for (int m = 0; m < k.nm; ++m) {
            const float p = float(b.feltPhi[m]);
            e += p * p * (k.v[m] * k.v[m] + k.w2[m] * k.q[m] * k.q[m]);
          }
          const float sp = std::sqrt(0.5f * e);
          k.rub = float(d_.feltRub) * k.engage * sp / (sp + 1e-3f) * 1.7320508f;
        }
        const float F = k.rub * feltRng_.uniform();
        for (int m = 0; m < k.nm; ++m)
          if (b.dir[m] < 2) f[m] += F * float(b.feltPhi[m]) * (b.dir[m] == 0 ? -k.nB : k.nA);
      }
    }
    // The piece and its resonator's air: each pushes the other.
    if (b.resonator) {
      const float qa = k.q[kModes];
      float push = 0;
      for (int m = 0; m < k.nm; ++m) {
        f[m] += k.couple[m] * qa;
        push += k.couple[m] * k.q[m];
      }
      f[kModes] += push;
    }
    float y = 0;
    if (!b.swing) {
      for (int m = 0; m < k.nm; ++m) {
        const float v = k.v[m] + dt * f[m], q = k.q[m];
        k.q[m] = k.a11[m] * q + k.a12[m] * v;
        k.v[m] = k.a21[m] * q + k.a22[m] * v;
        y += k.rad[m] * k.v[m];
      }
    } else {
      // A swinging tube: each doublet's two directions heard as the twist turns them against the
      // listener (a dipole's cos: the listener at 45 degrees to both at rest, as before), the sum
      // on its way to the microphones as the swing moves the tube nearer and away.
      float yd[3] = {};
      for (int m = 0; m < k.nm; ++m) {
        const float v = k.v[m] + dt * f[m], q = k.q[m];
        k.q[m] = k.a11[m] * q + k.a12[m] * v;
        k.v[m] = k.a21[m] * q + k.a22[m] * v;
        yd[0] += k.radD[0][m] * k.v[m];
        yd[1] += k.radD[1][m] * k.v[m];
        yd[2] += k.radD[2][m] * k.v[m];
      }
      double x = k.sx, v = k.sv;
      k.sx = std::clamp(k.s11 * x + k.s12 * v, -0.5, 0.5);
      k.sv = std::clamp(k.s21 * x + k.s22 * v, -10.0, 10.0);
      x = k.tq; v = k.tv;
      k.tq = k.t11 * x + k.t12 * v;
      k.tv = k.t21 * x + k.t22 * v;
      if ((clk_ & 7) == 0) {  // (exact every 8 samples, along the slope between)
        const double c = std::cos(k.tq), sn = std::sin(k.tq);
        k.gA = float(c + sn);
        k.gB = float(c - sn);
        k.dgA = float((c - sn) * k.tv * dt_);
        k.dgB = float(-(c + sn) * k.tv * dt_);
      } else {
        k.gA += k.dgA;
        k.gB += k.dgB;
      }
      const float ys = yd[2] + k.gA * yd[0] + k.gB * yd[1];
      // (the way: 2.5 samples and the swing's, read by a 6-point Lagrange; the strength by the distance, clamped away from pole)
      const double near = b.swToward * b.swCm * k.sx;  // (m towards the listener)
      const double D = 2.5 + std::clamp(-near / 343.0 * fs_, -1.5, 1.5);
      k.linePos = (k.linePos + 1) & 7;
      k.line[k.linePos] = ys;
      // (h_j = prod_{i != j} (D - i) / (j - i): the products before and after j, over the constant)
      static constexpr double kDen[6] = {-1.0 / 120, 1.0 / 24, -1.0 / 12, 1.0 / 12, -1.0 / 24, 1.0 / 120};
      double pre[6], post = 1, acc = 0;
      pre[0] = 1;
      for (int i = 1; i < 6; ++i) pre[i] = pre[i - 1] * (D - (i - 1));
      for (int j = 5; j >= 0; --j) {
        acc += pre[j] * post * kDen[j] * k.line[(k.linePos - j) & 7];
        post *= D - j;
      }
      const double nearRatio = std::clamp(near / d_.micDist, -0.5, 0.5);
      y = float(acc / (1.0 - nearRatio));
    }
    if (b.resonator) {
      const int m = kModes;
      const float v = k.v[m] + dt * f[m], q = k.q[m];
      k.q[m] = k.a11[m] * q + k.a12[m] * v;
      k.v[m] = k.a21[m] * q + k.a22[m] * v;
      y += k.rad[m] * k.v[m];
      if (charleo_) {
        // (two half steps a sample, semi-implicit; the rim a stiff one-sided spring, both cubic and rim
        // stiffnesses held under the semi-implicit Euler stability limit 0.8 / h^2)
        const float w = float(2 * kPi * b.resF) * cTune_, w2 = w * w, R = k.cRim, h = 0.5f * dt;
        const float kMax = 0.8f / (h * h);
        const float wc2 = std::min(25 * w2, kMax);
        for (int s2 = 0; s2 < 2; ++s2) {
          const float x = k.mx, xr = x / R;
          const float kEff = std::min(w2 * (1.0f + cHard_ * xr * xr), kMax);
          float acc = w2 * k.q[m] - kEff * x - 2 * cZeta_ * w * k.mv;
          if (x < -R) acc += wc2 * (-R - x) - 0.3f * std::sqrt(wc2) * std::min(0.0f, k.mv);
          k.mv += h * acc;
          k.mx += h * k.mv;
        }
        y += cOut_ * k.rad[m] * k.mv;
        if (charleoPeak_) maxCharleoAir = std::max(maxCharleoAir, std::fabs(k.q[m]) / k.cRim);
      }
    }
    if (!std::isfinite(y)) {
      resetKey(ki);
      active_[a--] = active_[--nActive_];
      continue;
    }
    l += k.gainL * y;
    r += k.gainR * y;
    if (seats_ && seatOf_[ki] >= 0) seatSum_[seatOf_[ki]] += 0.5f * (k.gainL + k.gainR) * y;
    // Asleep once nothing is left of it.
    if (std::fabs(y) < 1e-9f && !k.hammerOn && k.engage == want) ++k.quiet; else k.quiet = 0;
    if (k.quiet > int(0.25 * fs_)) {
      k.active = false;
      std::fill(k.q, k.q + kModes + 1, 0.0f);
      std::fill(k.v, k.v + kModes + 1, 0.0f);
      if (b.swing) {
        k.at = clk_ + 1;
        std::fill(k.line, k.line + 8, 0.0f);
      }
      active_[a--] = active_[--nActive_];
    }
  }
  if (charleoPeak_) {
    charleoPk_ = std::max(charleoPk_, maxCharleoAir);
    if (++charleoTk_ > (long long)(0.25 * fs_)) {
      std::fprintf(stderr, "charleo air peak/rim %.4g\n", charleoPk_);
      charleoPk_ = 0;
      charleoTk_ = 0;
    }
  }
  ++clk_;
  // The case or frame: its short answer to the blows.
  float knock = 0;
  if (knockIn_ != 0 || knockOn_) {
    knockOn_ = false;
    for (Case& c : case_) {
      const float v = c.v + c.gain * knockIn_ * dt, x = c.x;
      c.x = c.a11 * x + c.a12 * v;
      c.v = c.a21 * x + c.a22 * v;
      knock += c.v;
      knockOn_ |= std::fabs(c.v) > 1e-9f;
    }
    knockIn_ = 0;
  }
  // (The sources' strength is their acceleration: the sum's rate of change.)
  const float outL = joinL_((l - prevL_) * float(fs_)) + knock, outR = joinR_((r - prevR_) * float(fs_)) + knock;
  prevL_ = l; prevR_ = r;
  if (seats_)
    for (int j = 0; j < kSeats; ++j) {
      seatY_[j] = (seatSum_[j] - seatPrev_[j]) * float(fs_);
      seatPrev_[j] = seatSum_[j], seatSum_[j] = 0;
    }
  side_ = 0.5f * (outL - outR);
  const float mono = 0.5f * (outL + outR);
  if (!std::isfinite(mono)) {
    std::fprintf(stderr, "%s: Bars::sample() non-finite output: resetting voice\n", d_.name);
    reset();
    return 0;
  }
  return mono;
}

}  // namespace pajupilli
