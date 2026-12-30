#include "plate.h"
#include "learningbare.h"
#include "calibrate.h"
#include "saxwall.h"
#include "lipcontact.h"
#include "flute.h"

#include <algorithm>
#include <atomic>
#include <mutex>
#include <thread>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include <sys/stat.h>
#include <unistd.h>

extern char** environ;

#include "analysis.h"
#include "knob.h"
#include "slurs.h"
#include "voice.h"
#include "reed.h"
#include "maqam.h"

namespace pajupilli {
namespace {

constexpr int kFs = 48000;  // Voice output
// The lips' damping on a reed for the note this thread is learning (Calibration::damp): every
// trial plays with it; calibrateNote tries more of it when a note will not hold its register.
thread_local double tDamp = 1;
// (A reed's lips past their usual force, for a note that holds nowhere within it: the firm lips
// below, PJ_CALREEDFIRM; reset per note.)
thread_local double tReedLipMax = 2.0;
thread_local double tContact = 1;  // (and its inward lip mode falling when loud, on trial: Calibration::lip2)
thread_local double tLip2 = 1;  // (a brass note's lips meeting when loud, on trial: Calibration::contact)
thread_local double tJetSoft = 0;  // (a flute's soft jet on trial: Calibration::jetSoft)
// The breath line (PJ_CAL_BREATHLINE, learn): a brass note's settings in tune at mezzo-forte, each breath with its
// cost (the candidate's score and its slurs' miss), kept for the pass over the register; and a breath and fingering
// that pass hands back to a note learned again (0 / -1: free).
struct BreathCand { double press; int fing; double cost; };
thread_local std::vector<BreathCand>* tBreathOut = nullptr;
thread_local double tForcePress = 0;
thread_local int tForceFing = -1;

// Plays the note from silence; returns the error in cents (NAN if it sounds in
// the wrong register or not at all). wobble: level peak-to-peak / mean over the
// settled part (a pulsing, two-frequency state is not a usable note).
// tol: how far off (cents) still counts as the note (a reed has states a
// semitone flat of the note that are not it). keyed: the dynamics from the
// key's velocity, as a keyboard or a MIDI file plays it (a harder key is also
// a harder attack: the tongue, the accent, the fingers), not from the breath
// control alone.
double tryNote(const Instrument& inst, int midi, double cover, double press, double a4, double dyn = 0.5,
               double jet = 1, double* wobble = nullptr, double tol = 150, bool keyed = false, int restruck = 0,
               unsigned seed = 0, int from = -1) {
  Voice v(inst);
  if (seed) v.seed(seed);  // (another player of the pool: its own breath noise)
  Performer& pl = v.player();
  pl.coverTrim[midi] = pl.coverLoTrim[midi] = pl.coverHiTrim[midi] = cover;
  pl.pressTrim[midi] = press;
  pl.dampTrim[midi] = tDamp;
  pl.contactTrim[midi] = float(tContact); pl.lip2Trim[midi] = float(tLip2);
  pl.jetTrim[midi] = jet;
  pl.jetSoftTrim[midi] = tJetSoft;
  int vel = 64;
  if (keyed) {
    static const double kVelDyn = knob("PJ_VELDYN", 0.35);
    vel = std::clamp(int(std::lround(64 + 63 * (dyn - 0.5) / kVelDyn)), 1, 127);
    dyn -= kVelDyn * (vel - 64) / 63.0;
  }
  pl.setDynamics(dyn);
  pl.setWander(0);  // learn on a steady player
  // Brass: learn the lips' own setting, not one the ear keeps correcting (the
  // ear only trims a held note, slowly).
  if (inst.lip()) pl.setEar(false);
  // Low notes build up over a number of periods: listen longer (bass C3: 2x).
  const double f0 = (a4 / 440 * tunedHz(midi));
  // A brass note builds up over more periods still (the long bore).
  const double slow = std::max(1.0, 261.6 / f0) * (inst.lip() ? 1.6 : 1.0);
  const int n = int((wobble ? 0.5 : 0.35) * slow * kFs);
  std::vector<float> x(n);
  // (restruck: the note played short that many times first, an eighth of a second each and as
  // long between them, as a passage's repeated notes come: the air and the reed not at rest)
  for (int k = 0; k < restruck; ++k) {
    const int e = int(0.125 * kFs);
    pl.noteOn(midi, vel);
    v.render(x.data(), std::min(n, e));
    pl.noteOff(midi);
    v.render(x.data(), std::min(n, e));
  }
  // (from: the note slurred into out of that one, held 0.4 s at its design's settings, as a piece
  // reaches it: the player's own way of the slur, the tongue's touch with it where it takes one)
  if (from >= 0) {
    std::vector<float> y(int(0.4 * kFs));
    pl.noteOn(from, vel);
    v.render(y.data(), int(y.size()));
  }
  pl.noteOn(midi, vel);
  if (from >= 0) pl.noteOff(from);
  v.render(x.data(), n);
  if (const char* dir = std::getenv("PJ_TRYDUMP")) {  // (a trial's sound: DIR/try-NAME-M-COVER-PRESS-JET.f32, mono float at kFs)
    char path[512];
    std::snprintf(path, sizeof path, "%s/try-%s-%d-%.3f-%.2f-%.2f.f32", dir, inst.name, midi, cover, press, jet);
    if (FILE* f = std::fopen(path, "wb")) { std::fwrite(x.data(), sizeof(float), x.size(), f); std::fclose(f); }
  }
  const int a = wobble ? int(0.2 * slow * kFs) : n / 2;
  if (rms(x.data() + a, n - a) < 1e-3) return NAN;
  double clarity = 0;
  const double f = estimatePitch(x.data() + a, n - a, kFs, f0 / 2.2, f0 * 2.2, &clarity);
  // (A Boehm flute between two of its states sounds both, and YIN reads a pitch between them
  // where neither is: the bisection of the lips found the flute's C7 "in tune" there (between
  // +50 c and a fourth down), and the note, played, fell to +38. Its clarity does not tell
  // (that mixture 0.62-0.82, the piccolo's clean A7 0.80-0.87): the spectrum does. Its peak
  // within 100 c of YIN's pitch (Hann, every 2 c) more than PJ_CAL_MIXC (15) cents from it: a
  // mixture, not the note. Every flute, duct and end-blown pipe (PJ_CAL_MIXALL=0: the Boehm flutes
  // only; with it the baroque flute's A6 +10 -> +8 c, the whistle's 89 loud no longer a mixture);
  // the reeds and the brass have their own judges. 2026-12-03.)
  static const double kMixC = knob("PJ_CAL_MIXC", 15);
  static const bool kMixAll = knob("PJ_CAL_MIXALL", 1) > 0;
  if ((kMixAll ? !inst.reed() && !inst.lip() : inst.kind == Kind::kFlute && !inst.design) && kMixC > 0 && f > 0) {
    const int m = n - a;
    std::vector<double> xs(m);
    for (int i = 0; i < m; ++i) xs[i] = (0.5 - 0.5 * std::cos(2 * M_PI * i / m)) * x[a + i];
    double best = -1, bestC = 0;
    for (int k = -50; k <= 50; ++k) {
      const double w = 2 * M_PI * f * std::exp2(2.0 * k / 1200) / kFs, cw = std::cos(w), sw = std::sin(w);
      double re = 0, im = 0, pr = 1, pi = 0;  // (the phasor e^{-iwt}, turned a step at a time)
      for (int i = 0; i < m; ++i) {
        re += xs[i] * pr;
        im += xs[i] * pi;
        const double t = pr * cw + pi * sw;
        pi = pi * cw - pr * sw;
        pr = t;
      }
      const double p = re * re + im * im;
      if (p > best) { best = p; bestC = 2.0 * k; }
    }
    if (std::fabs(bestC) > kMixC) return NAN;
  }
  const double c = 1200 * std::log2(f / f0);
  if (wobble) {
    double lmin = 1e9, lmax = 0, lm = 0;
    int k = 0;
    const int fr = int(std::max(0.02, 4 / f0) * kFs);  // >= 4 periods (bass)
    for (int i = a; i + fr <= n; i += fr, ++k) {
      const double r = rms(x.data() + i, fr);
      lmin = std::min(lmin, r);
      lmax = std::max(lmax, r);
      lm += r;
    }
    *wobble = k ? (lmax - lmin) / (lm / k) : 1;
  }
  return std::fabs(c) < tol && clarity > 0.6 ? c : NAN;
}

constexpr double kSteady = 0.2;  // level wobble above this: not a usable state
const double kCoverMm = std::atof(std::getenv("PJ_CALCOVER") ? std::getenv("PJ_CALCOVER") : "1.5");

// A held note judged frame by frame (each >= 40 ms and 5 periods) from t0 (s) to the end, by
// how periodic each frame is at the note's period T and at the periods of its other registers:
// T / 2 (its octave), T / 3 (its twelfth) and 2 T (the octave below, a period-doubled state).
// (A frame periodic at T / 2 is periodic at T too: YIN within f0 / 1.3 .. 1.3 f0 reads a note an
// octave up as the note; tryNote listens to 0.175 .. 0.35 s only; the oboe's D4, settled an octave
// up after 0.4 s, passed as "-32 c". And a frame periodic at T is at 2 T: YIN's pick alone reads
// a building attack, or a bassoon's C2, an octave down.) The difference function normalised as
// YIN's (by its mean over the shorter lags), its least within 150 c of each period (300 c of T:
// the note's own pitch, refined between lags). Another register: the frame periodic at T / 2 or
// T / 3 (< 0.15), or not at T (> 0.35) and at 2 T (under 0.25 and half of T's); frames still
// building up (under half the held level) and unclear ones (> 0.5 at T) say nothing. Failing:
// another register in the second half, or before it in two frames running once the note has
// sounded in its own or its attack is over; another state (over 70 c off: the reeds' one a
// semitone flat, a flute's neighbouring resonance) in the second half; silent late in the note;
// mostly unclear. (At the edges of the dynamics only another register or state counts.)
// cents, at: the failing frame.
struct HeldTrial {
  unsigned char kind = Calibration::kHeldOk;
  double cents = 0, at = 0;
  double level = 0;  // (the second half's median rms)
  double mid = 0;    // (the second half's median pitch, cents, over its clear frames in register)
};
HeldTrial judgeHeld(const float* x, int n, double f0, double t0) {
  const double T = kFs / f0;
  const int fr = int(std::max(0.04, 5 / f0) * kFs), a = int(t0 * kFs), half = a + (n - a) / 2;
  const int tmax = int(2 * T * std::exp2(150 / 1200.0)) + 2;
  HeldTrial r;
  if (fr <= tmax + 8 || a + fr > n) return r;
  double held = 0;  // (the level of the second half)
  {
    std::vector<double> lv;
    for (int i = half; i + fr <= n; i += fr) lv.push_back(rms(x + i, fr));
    if (!lv.empty()) { std::sort(lv.begin(), lv.end()); held = lv[lv.size() / 2]; }
  }
  r.level = held;
  int frames = 0, clear = 0;
  bool prevReg = false, settled = false;
  std::vector<double> lateC;
  const int attack = a + int(std::max(0.15, 10 / f0) * kFs);
  double worst = 0;
  std::vector<double> d(tmax + 2), dn(tmax + 2);
  for (int i = a; i + fr <= n; i += fr) {
    const bool late = i >= half;
    const double lv = rms(x + i, fr);
    if (lv < 3e-4) {
      ++frames;
      if (late && r.kind != Calibration::kHeldRegister) { r.kind = Calibration::kHeldSilent; r.cents = 0; r.at = double(i) / kFs; }
      continue;
    }
    if (lv < 0.5 * held) continue;  // (building up)
    ++frames;
    const int w = fr - tmax - 1;
    double run = 0;
    for (int t = 1; t <= tmax + 1; ++t) {
      double s = 0;
      for (int k = 0; k < w; ++k) { const double e = x[i + k] - x[i + k + t]; s += e * e; }
      d[t] = s;
      run += s;
      dn[t] = run > 0 ? s * t / run : 1;
    }
    // (the least of dn within c cents of the period p; at: where)
    auto least = [&](double p, double c, int* at) {
      const int lo = std::max(2, int(p * std::exp2(-c / 1200))), hi = std::min(tmax, int(std::ceil(p * std::exp2(c / 1200))));
      int b = lo;
      for (int t = lo; t <= hi; ++t) if (dn[t] < dn[b]) b = t;
      if (at) *at = b;
      return dn[b];
    };
    int bt = 0;
    const double one = least(T, 300, &bt), up2 = least(T / 2, 150, nullptr), up3 = least(T / 3, 150, nullptr),
                 down = least(2 * T, 150, nullptr);
    double c = 0;
    bool reg = false;
    if (up2 < 0.15 || up3 < 0.15) {
      reg = true;
      c = up2 <= up3 ? 1200 : 1902;
    } else if (one > 0.35 && down < std::min(0.25, 0.5 * one)) {
      reg = true;
      c = -1200;
    } else if (one < 0.5) {
      ++clear;
      settled = true;
      // (between lags on the difference itself, not its normalised form: at a high note's few
      // lags a period's 12 samples, the normalised one's slope moved the whistle's C#7 by 70 c)
      const double p0 = d[bt - 1], p1 = d[bt], p2 = d[bt + 1], den = p0 - 2 * p1 + p2;
      const double lag = bt + (den > 0 ? std::clamp(0.5 * (p0 - p2) / den, -0.5, 0.5) : 0.0);
      c = 1200 * std::log2(T / lag);
    } else {
      continue;  // (unclear)
    }
    if (reg) ++clear;
    // (before the second half: another register for two frames running, once the note has first
    // sounded in its own or the attack's 0.15 s (10 periods) are over; before that, the attack's
    // own business: the shakuhachi's G6 starting a tritone up for 0.15 s, the alto saxophone's F5
    // period-doubled for 0.1 s. Not the baritone's B2, its octave for a second.)
    const bool regNow = reg && (late || ((settled || i >= attack) && prevReg));
    prevReg = reg;
    if (!reg && late) lateC.push_back(c);
    const bool off = !reg && late && std::fabs(c) > 70;
    if ((regNow || off) && std::fabs(c) > worst && (regNow || r.kind != Calibration::kHeldRegister)) {
      worst = std::fabs(c);
      r.kind = regNow ? Calibration::kHeldRegister : Calibration::kHeldOff;
      r.cents = c;
      r.at = double(i) / kFs;
    }
  }
  if (r.kind == Calibration::kHeldOk && 2 * clear < frames) { r.kind = Calibration::kHeldUnclear; r.at = t0; }
  if (!lateC.empty()) {
    std::nth_element(lateC.begin(), lateC.begin() + lateC.size() / 2, lateC.end());
    r.mid = lateC[lateC.size() / 2];
  }
  return r;
}

// The note m played the way the player will play it with the calibration's settings for it
// (the lips' line over the dynamics, the breath, the jet, the fingering, the starts' offsets;
// the ear as the player has it), struck from the key at dynamics d (the key's velocity and its
// accent with it) and held for a second (low notes longer: they build up slower), from silence.
HeldTrial holdNote(const Instrument& inst, int m, double a4, const Calibration& cal, double d, unsigned seed = 0, double wander = 0,
                   double longer = 0, double rest = 0) {
  Voice v(inst);
  if (seed) v.seed(seed);
  Performer& pl = v.player();
  pl.coverTrim[m] = cal.cover[m];
  pl.coverLoTrim[m] = cal.coverLo[m];
  pl.coverHiTrim[m] = cal.coverHi[m];
  pl.dynLo[m] = cal.dynLo[m];
  pl.dynHi[m] = cal.dynHi[m];
  pl.pressTrim[m] = cal.press[m];
  pl.jetTrim[m] = cal.jet[m];
  pl.jetSoftTrim[m] = cal.jetSoft[m];
  pl.dampTrim[m] = cal.damp[m];
  pl.contactTrim[m] = cal.contact[m]; pl.lip2Trim[m] = cal.lip2[m];
  pl.fingering[m] = cal.fingering[m];
  for (int k = 0; k < Calibration::kOffs; ++k) { pl.startOff[m][k] = cal.off[m][k]; pl.earSlope[m][k] = cal.earSlope[m][k]; }
  for (int k = 0; k < Calibration::kCurve; ++k) pl.coverCurve[m][k] = cal.curve[m][k];
  // (an instrument's own note: judged at its own pitch, as the player plays it)
  const NoteInfo* ni = inst.design ? noteInfo(inst, m, cal.fingering[m]) : nullptr;
  const double own = ni && ni->natural ? cal.cents[m] : 0;
  pl.ownCents[m] = own;
  static const double kVelDyn = knob("PJ_VELDYN", 0.35);
  const int vel = std::clamp(int(std::lround(64 + 63 * (d - 0.5) / kVelDyn)), 1, 127);
  pl.setDynamics(d - kVelDyn * (vel - 64) / 63.0);
  pl.setWander(wander);
  const double f0 = a4 / 440 * tunedHz(m) * std::exp2(own / 1200);
  // (brass: as tryLip listens, the long bore building up; the rest: a second, a low note longer)
  const double slow = std::max(1.0, 261.6 / f0);
  const double secs = (inst.lip() ? (f0 < 150 ? 1.6 : 1.2) : std::min(2.0, slow)) + longer;
  const double t0 = inst.lip() ? (f0 < 150 ? 0.45 : 0.3) : std::min(0.4, 0.1 * slow);
  const int n = int(secs * kFs);
  std::vector<float> x(n);
  // (rest: that long silent first, as a piece's note comes after a rest: the instrument already
  // rendering, the fingers moving from the rest's fingering as the tongue leaves the reed)
  if (rest > 0) v.render(x.data(), std::min(n, int(rest * kFs)));
  pl.noteOn(m, vel);
  v.render(x.data(), n);
  if (const char* dir = std::getenv("PJ_HELDDUMP")) {  // (the trial's sound: DIR/held-NAME-M-D-SEED.f32, mono float at kFs)
    char path[512];
    std::snprintf(path, sizeof path, "%s/held-%s-%d-%.2f-%u.f32", dir, inst.name, m, d, seed);
    if (FILE* f = std::fopen(path, "wb")) { std::fwrite(x.data(), sizeof(float), x.size(), f); std::fclose(f); }
  }
  return judgeHeld(x.data(), n, f0, t0);
}

}  // namespace

// One note: for each breath pressure that sounds the right register, bisect
// the coverage (more coverage = flatter); keep the best. Gentler breath also
// flattens, so pressure is the second tuning control.
// Bisect the coverage (log scale, more coverage = flatter) for one pressure and
// dynamics, starting from x0. Returns the best |cents| found (NAN: never sounded)
// and its coverage.
// The range of the pitch control ("cover") a player has, as multipliers.
static void coverRange(const Instrument& inst, int m, double* cmin, double* cmax) {
  switch (inst.kind) {
    case Kind::kDuct:  // the breath: a player's range for one note (an ocarina's is wide)
      *cmin = 0.5;
      *cmax = 2.5;
      return;
    case Kind::kReed:
    case Kind::kDoubleReed:  // the lips' force on the reed
      // (the baritone's low notes from x0.25 (PJ_BARI_LIPMIN; 0.5 before 2026-12-11): at x0.5 C#2..F#2 learned their
      // lips at the floor and played sharp (-note: C#2 +23, D2 +8..+22, E2 +23, F#2 +12 c); from x0.25 +10, +11, +3, +1)
      *cmin = std::strcmp(inst.name, "baritone-sax") == 0 ? knob("PJ_BARI_LIPMIN", 0.25) : 0.5;
      *cmax = tReedLipMax;
      return;
    case Kind::kLip:  // brass: the lips' resonance, within the note's slot
      *cmin = 0.82;
      *cmax = 1.18;
      return;
    default: break;
  }
  const double f = noteFrequency(m - inst.transpose);  // the lips go by the written note
  const double t = std::clamp(std::log(f / 261.6) / std::log(1760 / 261.6), 0.0, 1.2);
  const double base = 6.0 - 2.5 * t;  // Coltman's uncovered width (concert-flute mm)
  // A player's lips: Coltman's schedule +-1.5 mm (wider than that is not a
  // flute embouchure; the rest of the error is the model's, and is logged).
  // An end-blown flute's lips cover the rim much further (meri): half a hole.
  const double mm = inst.kind == Kind::kEndBlown ? 3.5 : kCoverMm;
  *cmin = std::max(inst.kind == Kind::kEndBlown ? 0.8 : 1.5, base - mm) / base;
  *cmax = (base + mm) / base;
}

static double bisectCover(const Instrument& inst, int m, double p, double dyn, double jet, double a4, double x0, double* cover,
                          double tol = 150) {
  // (An instrument's own note: the lips stay at rest; its pitch is the bore's.)
  if (const NoteInfo* ni = inst.design ? noteInfo(inst, m) : nullptr; ni && ni->natural) {
    *cover = 1;
    return tryNote(inst, m, 1, p, a4, dyn, jet, nullptr, tol);
  }
  double cmin, cmax;
  coverRange(inst, m, &cmin, &cmax);
  double xg = x0, c = tryNote(inst, m, std::exp(x0), p, a4, dyn, jet, nullptr, tol);
  // Not in its register from there: try the rest of the player's range
  // (a duct's pitch climbs steeply with the breath; a reed's lips).
  // (The flute family keeps its calibration: they start in their register.)
  for (int k = 0; k < 6 && std::isnan(c) && inst.design; ++k) {
    const double u = (k + 0.5) / 6;
    xg = std::log(cmin) + u * (std::log(cmax) - std::log(cmin));
    c = tryNote(inst, m, std::exp(xg), p, a4, dyn, jet, nullptr, tol);
  }
  if (std::isnan(c)) return NAN;
  x0 = xg;
  double a = std::log(cmin), b = std::log(cmax), bx = x0, bc = c;
  for (int it = 0; it < 10 && std::fabs(bc) > 2; ++it) {
    if (c > 0) b = xg; else a = xg;
    const double x = 0.5 * (a + b);
    const double cx = tryNote(inst, m, std::exp(x), p, a4, dyn, jet, nullptr, tol);
    if (std::isnan(cx)) {  // lost the register: x is a limit
      if (x < xg) a = x; else b = x;
      continue;
    }
    xg = x;
    c = cx;
    if (std::fabs(c) < std::fabs(bc)) { bx = x; bc = c; }
  }
  *cover = std::exp(bx);
  return bc;
}

// Brass: one note at a lip setting, breath and dynamics, played from silence:
// the pitch's error (median over 50 ms frames, cents) and how unsteady it is:
// the pitch's spread (cents) plus the level's wobble (x30). NAN: not in its
// partial (or silent, or not periodic). Measured late (the long bore builds up
// slowly) and long (a quasi-periodic note beats over ~0.1..0.5 s).
// A brass note in a period-doubled (subharmonic) regime: its period twice the note's, the
// note's own a strong second harmonic. YIN between f0 / 1.5 and 1.5 f0 cannot see the longer
// period and reports the note in tune (the tuba's G#1: 52.2 Hz at clarity 0.63, where it
// sounded 26.1 Hz at 1.00). Looked for down to f0 / 2.2: a longer period clearly clearer.
// (PJ_CAL_SUBOCT=0: not looked for, as before.)
static bool subOctave(const float* x, int n, double f0, double clarity) {
  static const bool kOn = knob("PJ_CAL_SUBOCT", 1) > 0;
  if (!kOn) return false;
  double cw = 0;
  const double fw = estimatePitch(x, n, kFs, f0 / 2.2, f0 * 1.5, &cw);
  // (clearly so: a noisy note at f0 is about as clear at twice its period, the normalised
  // difference falling with the lag; the subharmonic regime's long period is near perfect)
  return fw > 0 && fw < f0 / 1.5 && cw >= 0.9 && cw > clarity + 0.15;
}

struct LipTrial {
  double cents = NAN, spread = 1e9;
  bool steady() const { return !std::isnan(cents) && spread < kLipSpread; }
  static constexpr double kLipSpread = 8;
};

static LipTrial tryLip(const Instrument& inst, int midi, double cover, double press, double a4, double dyn,
                       int fing) {
  Voice v(inst);
  Performer& pl = v.player();
  pl.fingering[midi] = fing;
  pl.coverTrim[midi] = pl.coverLoTrim[midi] = pl.coverHiTrim[midi] = cover;
  pl.pressTrim[midi] = press;
  pl.dampTrim[midi] = tDamp;
  pl.contactTrim[midi] = float(tContact); pl.lip2Trim[midi] = float(tLip2);
  // (With the lips' soft contact, lipcontact.h: softer than mezzo-forte the note is started as a
  // key that soft starts it, the dynamics from the key on mezzo-forte's breath: a soft key is
  // breathed in, not tongued (hornplayer.cc), and the contact's lips that speak tongued at the
  // softest dynamics did not speak breathed: the horn's F2 at a key of 30.)
  int vel = 64;
  if (dyn < 0.5 && lipContactOn(inst)) {
    static const double kVelDyn = knob("PJ_VELDYN", 0.35);
    vel = int(std::clamp(std::lround(64 + 63 * (dyn - 0.5) / kVelDyn), 1L, 64L));
    pl.setDynamics(0.5);
  } else {
    pl.setDynamics(dyn);
  }
  pl.setWander(0);
  pl.setEar(false);
  const double f0 = (a4 / 440 * tunedHz(midi));
  const double t0 = f0 < 150 ? 0.7 : 0.5, t1 = f0 < 150 ? 1.6 : 1.2;
  const int n = int(t1 * kFs);
  std::vector<float> x(n);
  pl.noteOn(midi, vel);
  v.render(x.data(), n);
  const int fr = int(std::max(0.05, 6 / f0) * kFs);
  std::vector<double> cs, lv;
  for (int i = int(t0 * kFs); i + fr <= n; i += fr) {
    const double r = rms(x.data() + i, fr);
    double clarity = 0;
    const double f = estimatePitch(x.data() + i, fr, kFs, f0 / 1.5, f0 * 1.5, &clarity);
    if (r < 3e-4 || clarity < 0.5 || f <= 0) return LipTrial();
    if (subOctave(x.data() + i, fr, f0, clarity)) return LipTrial();
    const double c = 1200 * std::log2(f / f0);
    if (std::fabs(c) > 100) return LipTrial();
    cs.push_back(c);
    lv.push_back(r);
  }
  LipTrial t;
  if (cs.size() < 3) return t;
  std::vector<double> sorted = cs;
  std::sort(sorted.begin(), sorted.end());
  t.cents = sorted[sorted.size() / 2];
  double sd = 0, lmin = 1e9, lmax = 0, lm = 0;
  for (double c : cs) sd += (c - t.cents) * (c - t.cents);
  for (double l : lv) { lmin = std::min(lmin, l); lmax = std::max(lmax, l); lm += l; }
  t.spread = std::sqrt(sd / cs.size()) + 30 * (lmax - lmin) / (lm / lv.size());
  return t;
}

// Brass: the note reached by a slur from `from` (its standard fingering, the
// lips and breath at their design values), the median error over 0.4..1.2 s
// after the slur (NAN: another partial, or unsteady). A slot can hold two
// states, and a running oscillation can carry the note into the sharp one.
static double tryLipSlur(const Instrument& inst, int from, int midi, int fing, double cover, double press,
                         double a4) {
  Voice v(inst);
  Performer& pl = v.player();
  pl.coverTrim[midi] = pl.coverLoTrim[midi] = pl.coverHiTrim[midi] = cover;
  pl.pressTrim[midi] = press;
  pl.dampTrim[midi] = tDamp;
  pl.contactTrim[midi] = float(tContact); pl.lip2Trim[midi] = float(tLip2);
  pl.fingering[midi] = fing;
  pl.setDynamics(0.5);
  pl.setWander(0);
  pl.setEar(false);
  std::vector<float> a(int(0.5 * kFs)), x(int(1.2 * kFs));
  pl.noteOn(from, 64);
  v.render(a.data(), int(a.size()));
  pl.noteOn(midi, 64);
  pl.noteOff(from);
  v.render(x.data(), int(x.size()));
  const double f0 = (a4 / 440 * tunedHz(midi));
  const int fr = int(std::max(0.05, 6 / f0) * kFs);
  std::vector<double> cs;
  for (int i = int(0.4 * kFs); i + fr <= int(x.size()); i += fr) {
    double clarity = 0;
    const double f = estimatePitch(x.data() + i, fr, kFs, f0 / 1.5, f0 * 1.5, &clarity);
    if (rms(x.data() + i, fr) < 3e-4 || clarity < 0.5 || f <= 0) return NAN;
    if (subOctave(x.data() + i, fr, f0, clarity)) return NAN;
    cs.push_back(1200 * std::log2(f / f0));
  }
  std::sort(cs.begin(), cs.end());
  if (cs.empty() || cs.back() - cs.front() > 30) return NAN;
  return cs[cs.size() / 2];
}

// A note in the register of a deep brass whose lips take more breath (LipParams::lowHz; the tuba's E1..D#2): there the pitch
// follows the lips by 26..30 cents a step of the coarse scan, no crack, and the ear brings a note 40 cents off home. Judged as the
// notes above, E1..F#1 were refused, and G#1..Bb1 kept at mezzo-forte's strength.
static bool deepLip(const Instrument& inst, int m) {
  return inst.design->lip->lowHz > 0 && tunedHz(m) < 1.07 * inst.design->lip->lowHz;
}

// Brass: the lips' setting for one breath and dynamics, the way a player
// finds the middle of the note's slot. Scan the lips' resonance over [lo, hi]
// (log, k steps). Inside a slot the pitch rises smoothly with the lips but
// can also jump (by 40..100 cents: the oscillation changes how it sits on the
// bore's resonances); there, and at the slot's edges, the note beats, cracks
// or flips between the two. So the usable settings are runs of steady steps
// without a jump; the chosen setting keeps >= 2 % of the lips' tension from a
// run's ends (the ear and the player's wander stay inside that), as near in
// tune as that allows (the pitch interpolated between steps). Returns false
// if there is no such setting.
static bool centreLips(const Instrument& inst, int m, int fing, double press, double a4, double dyn, double lo,
                       double hi, int k, double* cover, LipTrial* out) {
  constexpr double kMargin = 0.02;
  const double kJump = deepLip(inst, m) ? 34 : 25;
  std::vector<double> xs(k);
  std::vector<LipTrial> tr(k);
  for (int i = 0; i < k; ++i) {
    xs[i] = std::log(lo) + (std::log(hi) - std::log(lo)) * i / (k - 1);
    tr[i] = tryLip(inst, m, std::exp(xs[i]), press, a4, dyn, fing);
  }
  if (std::getenv("PJ_CALDEBUG")) {
    std::fprintf(stderr, "  %d/%d press %.2f dyn %.2f:", m, fing, press, dyn);
    for (int i = 0; i < k; ++i)
      std::fprintf(stderr, " %.2f:%+.0f/%.0f", std::exp(xs[i]), tr[i].cents, std::min(99.0, tr[i].spread));
    std::fprintf(stderr, "\n");
  }
  const double step = (std::log(hi) - std::log(lo)) / (k - 1);
  double bestScore = 1e9;
  bool found = false;
  for (int i = 0; i < k;) {
    if (!tr[i].steady()) { ++i; continue; }
    int j = i;
    while (j + 1 < k && tr[j + 1].steady() && std::fabs(tr[j + 1].cents - tr[j].cents) < kJump) ++j;
    // The run xs[i]..xs[j]; usable: kMargin inside both ends (a run of one
    // step stands for at most a step either side of it).
    const double a = xs[i] - 0.5 * step + kMargin, b = xs[j] + 0.5 * step - kMargin;
    if (b >= a) {
      // The pitch along the run (linear between steps), clamped to [a, b]:
      // the setting where it crosses zero, or the end nearer to it.
      auto pitchAt = [&](double x) {
        if (x <= xs[i]) return tr[i].cents;
        for (int q = i; q < j; ++q)
          if (x <= xs[q + 1]) return tr[q].cents + (tr[q + 1].cents - tr[q].cents) * (x - xs[q]) / step;
        return tr[j].cents;
      };
      double x = std::fabs(pitchAt(a)) < std::fabs(pitchAt(b)) ? a : b;
      for (int q = i; q < j; ++q)
        if ((tr[q].cents <= 0) != (tr[q + 1].cents <= 0)) {
          const double u = tr[q].cents / (tr[q].cents - tr[q + 1].cents);
          x = std::clamp(xs[q] + u * step, a, b);
        }
      LipTrial t;
      t.cents = pitchAt(x);
      t.spread = 0;
      for (int q = i; q <= j; ++q) t.spread = std::max(t.spread, tr[q].spread);
      // Prefer in tune, then a wide run, then steady.
      const double score = std::fabs(t.cents) + 0.02 / (b - a + 0.005) + 0.3 * t.spread;
      if (score < bestScore) { bestScore = score; *cover = std::exp(x); *out = t; found = true; }
    }
    i = j + 1;
  }
  return found;
}

static void verifyNote(const Instrument& inst, int m, double a4, Calibration* cal);

// Brass, one note: for each breath (a player's range first), centre the lips
// in the slot at mezzo-forte; then walk the dynamics down and up from there in
// steps of 0.1, re-centring the lips near the last setting at each (louder
// pulls the note sharp), as far as the note stays steady within 15 cents.
static void calibrateLipNote(const Instrument& inst, int m, double a4, Calibration* cal) {
  double cmin, cmax;
  coverRange(inst, m, &cmin, &cmax);
  static const double kPress[] = {1.0, 0.85, 1.2, 0.7, 1.45};
  struct Cand { int fing; double press, cover, score; LipTrial t; };
  std::vector<Cand> cands;
  // The standard fingering, and the alternate if it has one (a player takes
  // the alternate when it is steadier or better in tune: a small penalty).
  auto tryPress = [&](double press) {
    for (int fing = 0; fing < 2; ++fing) {
      if (!noteInfo(inst, m, fing)) continue;
      if (tForceFing >= 0 && fing != tForceFing) continue;  // (the breath line's pick: learn)
      double cv;
      LipTrial t;
      if (!centreLips(inst, m, fing, press, a4, 0.5, cmin, cmax, 17, &cv, &t)) continue;
      // Refine around it at a finer step.
      double cv2;
      LipTrial t2;
      if (centreLips(inst, m, fing, press, a4, 0.5, cv * 0.96, cv * 1.04, 9, &cv2, &t2)) { cv = cv2; t = t2; }
      // (PJ_CAL_PRESSW, per instrument as PJ_CAL_PRESSW_TUBA: what a breath away from x1 costs against cents; a
      // player tunes with the lips and keeps the breath on the register's line, and neighbours a rung apart on the
      // ladder (x0.7 against x1.45) play ~9 dB apart: the tuba's A2 -> Bb2, before its refit F#2 -> G2)
      const double pressW = lipContactKnob(inst.name, "PJ_CAL_PRESSW", 10, false);
      cands.push_back({fing, press, cv, std::fabs(t.cents) + 0.3 * t.spread + pressW * std::fabs(std::log(press)) + 3 * fing, t});
    }
  };
  // (PJ_CAL_PRESSONLY: one breath alone, for measuring what each gives; 0: the list)
  if (const double only = knob("PJ_CAL_PRESSONLY", 0); only > 0) tryPress(only);
  else if (tForcePress > 0) tryPress(tForcePress);  // (the breath line's pick: learn)
  else
    for (double press : kPress) tryPress(press);
  // A low note that speaks only at the strongest breath, or not in tune (the horn's F#2 and G2: its
  // long valve combinations' third partial), is blown harder still, as players blow their low
  // register: x1.7, x2 (PJ_CALHARDER=0: not).
  static const bool kHarder = knob("PJ_CALHARDER", 1) > 0;
  auto inTune = [&] {
    for (const Cand& c : cands)
      if (std::fabs(c.t.cents) <= 15) return true;
    return false;
  };
  if (kHarder && tForcePress <= 0 && !inTune()) {
    // (Kept in tune only, if the note spoke before: F#2's x2 was 50 c sharp, its slurs better.)
    const size_t before = cands.size();
    for (double press : {1.7, 2.0}) tryPress(press);
    if (before > 0)
      cands.erase(std::remove_if(cands.begin() + before, cands.end(),
                                 [](const Cand& c) { return !(std::fabs(c.t.cents) <= 15); }),
                  cands.end());
  }
  if (tBreathOut) tBreathOut->clear();
  if (cands.empty()) return;
  std::sort(cands.begin(), cands.end(), [](const Cand& a, const Cand& b) { return a.score < b.score; });
  if (std::getenv("PJ_CALDEBUG"))
    for (const Cand& c : cands)
      std::fprintf(stderr, "  %d candidate fingering %d press %.2f lips %.3f: %+.0f c spread %.1f score %.1f\n", m, c.fing,
                   c.press, c.cover, c.t.cents, c.t.spread, c.score);
  // The best that a slur from a fourth below and from a fourth above also
  // brings in tune (within 15 cents); if none does, the one that misses least.
  const int first = inst.lo + inst.transpose, last = inst.hi + inst.transpose;
  double bestScore = 1e9;
  const Cand* pick = &cands[0];
  for (const Cand& c : cands) {
    double miss = 0;
    for (int from : {m - 5, m + 5}) {
      if (from < first || from > last) continue;
      const double e = tryLipSlur(inst, from, m, c.fing, c.cover, c.press, a4);
      miss += std::isnan(e) ? 60 : std::max(0.0, std::fabs(e) - 15);
    }
    if (std::getenv("PJ_CALDEBUG"))
      std::fprintf(stderr, "  %d fingering %d press %.2f lips %.3f: %+.0f c, slurs miss %.0f\n", m, c.fing, c.press,
                   c.cover, c.t.cents, miss);
    if (c.score + miss < bestScore) { bestScore = c.score + miss; pick = &c; }
    if (tBreathOut && std::fabs(c.t.cents) <= (deepLip(inst, m) ? 40 : 15)) tBreathOut->push_back({c.press, c.fing, c.score + miss});
    if (miss == 0 && !tBreathOut) break;  // (the breath line weighs every candidate: all their slurs tried)
  }
  const double bestCover = pick->cover, bestPress = pick->press;
  const int bestFing = pick->fing;
  const LipTrial best = pick->t;
  if (std::isnan(best.cents)) return;
  cal->fingering[m] = bestFing;
  cal->cover[m] = cal->coverLo[m] = cal->coverHi[m] = bestCover;
  cal->press[m] = bestPress;
  cal->cents[m] = float(best.cents);
  cal->ok[m] = true;
  auto walk = [&](double step, double* edge, double* cvEdge) {
    double cv = bestCover;
    *edge = 0.5;
    *cvEdge = cv;
    for (int k = 1; k <= 5; ++k) {
      const double d = 0.5 + k * step;
      double c2;
      LipTrial t;
      // (The lips tried across +-7 % in 9 steps, 1.75 % apart; where no slot in tune is found so, in
      // PJ_CALWALKSTEPS (15: 1 % apart; 0, the default: not): with 9 a slot must span three
      // steps to clear centreLips' 2 % margins, and the horn's F2-G2 had slots at 0.4 and 0.6 two
      // steps wide, none taken, their dynamics 0.50 only. The fine grid alone narrowed a few notes
      // (it sees breaks the coarse one steps over): the coarse first.)
      // (A brass ff form, lipcontact.h brassFF: the walk's lips to PJ_CAL_LIPMAX_FF, the trumpet's 1.35, where
      // mezzo-forte's search keeps 1.18. E3's loud slot lies past 1.18: at 0.8 the pitch still rising there,
      // -11 c, the walk stopped at 0.65 and left E3 and F3 3-4 dB of soft to loud. Now E3..A3 reach
      // 0.75-1.0 (E3, F3 flat past 0.85: kept at 0.75), A3..C6 softer, all within 12 c in play. Widened for
      // the mezzo-forte search too, A4 and G5 found other slots and lost their soft reach.)
      const FFForm* ff = step > 0 || (brassFF(inst) && brassFF(inst)->soft) ? brassFF(inst) : nullptr;  // (FFForm::soft)
      const double cmaxW = ff ? std::max(cmax, lipContactKnob(inst.name, "PJ_CAL_LIPMAX_FF", ff->lipMax, false)) : cmax;
      const double lo = std::max(cmin, cv * 0.93), hi = std::min(cmaxW, cv * 1.07);
      bool found = centreLips(inst, m, bestFing, bestPress, a4, d, lo, hi, 9, &c2, &t);
      // (Off by default: in play the horn's 41 then spoke in the wrong partial at a key of 30 and its
      // 57 wobbled 9 c at 0.6-0.9; slots the walk sees are not all ones a player holds.)
      // (A brass ff form, lipcontact.h brassFF, takes its own, the trumpet 25: its soft slots' zero crossing often lies
      // in one coarse step of 40 c, -26 to +14 c on F#4 at 0.3; with it 64, 65, 67, 71, 75, 79 hold to the
      // softest, followed in play by the lip curve within -12..+7 c.)
      static const int kSteps0 = int(knob("PJ_CALWALKSTEPS", 0));
      int kSteps = ff && !std::getenv("PJ_CALWALKSTEPS") ? ff->steps : kSteps0;
      // (the soft walk of a form without `soft`: its own fine grid, FFForm::softSteps, the horn's 15)
      if (const FFForm* form = brassFF(inst); step < 0 && !ff && form && !std::getenv("PJ_CALWALKSTEPS"))
        kSteps = int(lipContactKnob(inst.name, "PJ_CAL_SOFTSTEPS", form->softSteps, false));
      if (kSteps > 9 && (!found || std::fabs(t.cents) > 15)) found = centreLips(inst, m, bestFing, bestPress, a4, d, lo, hi, kSteps, &c2, &t);
      if (std::getenv("PJ_CALDEBUG"))
        std::fprintf(stderr, "  %d walk to %.2f: %s %+.0f c (lips %.3f)\n", m, d, found ? "centred" : "no slot", found ? t.cents : 0.0, found ? c2 : cv);
      if (!found || std::fabs(t.cents) > (deepLip(inst, m) ? 40 : 15)) break;
      cv = c2;
      *edge = d;
      *cvEdge = cv;
      if (const int i = int(std::lround(d * 10)); i >= 0 && i < Calibration::kCurve) cal->curve[m][i] = float(cv);
    }
  };
  double lo, hi, cvLo, cvHi;
  for (int k = 0; k < Calibration::kCurve; ++k) cal->curve[m][k] = 0;
  cal->curve[m][5] = float(bestCover);
  walk(-0.1, &lo, &cvLo);
  // (a form's inward lip falling when loud, FFForm::lip2Dyn: only where the walk stops short without it, below)
  const bool lip2Form = brassFF(inst) && lipContactKnob(inst.name, "PJ_LIP2_DYN", brassFF(inst)->lip2Dyn, false) > 0;
  tContact = 1;
  tLip2 = lip2Form ? 0 : 1;
  cal->contact[m] = 1;
  cal->lip2[m] = float(tLip2);
  walk(0.1, &hi, &cvHi);
  // (A brass ff form, lipcontact.h brassFF: where the walk with the lips meeting stops short of the loudest,
  // it walks again without them and keeps the further (PJ_FF_PERNOTE, 1): the tuba's A#2..E3 held louder
  // without, its others and the horn's with.)
  static const bool kPerNote = knob("PJ_FF_PERNOTE", 1) > 0;
  if (kPerNote && brassFF(inst) && hi < 1 - 1e-9) {
    float keep[Calibration::kCurve];
    for (int k = 0; k < Calibration::kCurve; ++k) keep[k] = cal->curve[m][k];
    const double hi1 = hi, cvHi1 = cvHi;
    for (int k = 6; k < Calibration::kCurve; ++k) cal->curve[m][k] = 0;
    tContact = 0;
    walk(0.1, &hi, &cvHi);
    const double hi0 = hi;
    if (hi > hi1 + 1e-9) {
      cal->contact[m] = 0;
    } else {
      tContact = 1;
      hi = hi1;
      cvHi = cvHi1;
      for (int k = 0; k < Calibration::kCurve; ++k) cal->curve[m][k] = keep[k];
    }
    if (std::getenv("PJ_CALDEBUG"))
      std::fprintf(stderr, "  %d loud: with the lips meeting to %.2f, without to %.2f: %s\n", m, hi1, hi0,
                   cal->contact[m] ? "with" : "without");
  }
  // (A form whose inward lip mode falls when loud, FFForm::lip2Dyn: where the walk still stops short, it walks again with
  // that fall, the lips meeting and not, and keeps the furthest. Only there: on every note the fall dulled the loud notes
  // that held without it (the trumpet's D5 at velocity 127 2177 -> 1428 Hz, the tuba's E2 273 -> 201), and the tuba's
  // G1..Bb1 ran sharp with it, +17 c at 0.6.)
  if (kPerNote && lip2Form && hi < 1 - 1e-9) {
    float keep[Calibration::kCurve];
    for (int k = 0; k < Calibration::kCurve; ++k) keep[k] = cal->curve[m][k];
    const double hiK = hi, cvK = cvHi, cK = cal->contact[m];
    double best = hi, cvBest = cvHi, cBest = -1;
    float bestCurve[Calibration::kCurve];
    tLip2 = 1;
    for (const double c : {1.0, 0.0}) {
      for (int k = 6; k < Calibration::kCurve; ++k) cal->curve[m][k] = 0;
      tContact = c;
      walk(0.1, &hi, &cvHi);
      if (hi > best + 1e-9) {
        best = hi;
        cvBest = cvHi;
        cBest = c;
        for (int k = 0; k < Calibration::kCurve; ++k) bestCurve[k] = cal->curve[m][k];
      }
      if (hi >= 1 - 1e-9) break;
    }
    if (cBest >= 0) {
      cal->lip2[m] = 1;
      cal->contact[m] = float(cBest);
      tContact = cBest;
      hi = best;
      cvHi = cvBest;
      for (int k = 0; k < Calibration::kCurve; ++k) cal->curve[m][k] = bestCurve[k];
    } else {
      tLip2 = 0;
      tContact = cK;
      hi = hiK;
      cvHi = cvK;
      for (int k = 0; k < Calibration::kCurve; ++k) cal->curve[m][k] = keep[k];
    }
    if (std::getenv("PJ_CALDEBUG"))
      std::fprintf(stderr, "  %d loud: the inward lip steady to %.2f, falling to %.2f: %s\n", m, hiK, cBest >= 0 ? best : hiK,
                   cal->lip2[m] ? "falling" : "steady");
  }
  cal->dynLo[m] = lo > 1e-9 ? std::min(0.5, lo + 0.05) : 0.0;
  cal->dynHi[m] = hi >= 1 - 1e-9 ? 1.0 : std::max(0.5, hi - 0.05);
  // coverAt: log-linear from coverLo at max(dynLo, 0.15) to cover at 0.5 to
  // coverHi at kCalDynHi; put the edges' settings on that line.
  const double cm = std::log(bestCover);
  const double l0 = std::max(cal->dynLo[m], 0.15);
  cal->coverLo[m] = lo < 0.5 ? std::exp(cm + (std::log(cvLo) - cm) * (0.5 - l0) / (0.5 - lo)) : bestCover;
  cal->coverHi[m] = hi > 0.5 ? std::exp(cm + (std::log(cvHi) - cm) * (kCalDynHi - 0.5) / (hi - 0.5)) : bestCover;
  verifyNote(inst, m, a4, cal);
}


// A reed's dynamics, soft and loud of mezzo-forte: how far the note holds, and
// how the lips go with the breath. Beside its note a reed has other states
// the same fingering and breath can fall into: its octave, and one about a
// semitone flat (seen on the oboe and the English horn between mezzo-forte
// and forte); neither is the note (kTol). The lips follow a line in the
// dynamics (Performer::coverAt): the walk outwards, re-tuning the lips where
// the note is lost or out of tune, proposes slopes for that line; each is then
// played at every step the way the player will play it, and the one that
// reaches furthest (then: best in tune) is kept.
// One setting of the lips and the breath at dynamics d, as the player will
// play it: from the breath control and from the key (the attack decides which
// state a reed falls into), the lips a little tighter and a little looser
// than meant (the player wanders by +-4 %; a setting at the edge of the
// note's state is not a usable one: the oboe's C4 fell into its octave on
// every third attack). The largest error, NAN if any of them is not the note
// or unsteady.
constexpr double kReedTol = 25, kReedLips = 1.05;
static double playReed(const Instrument& inst, int m, double a4, double cv, double press, double d) {
  double worst = 0;
  for (int k = 0; k < 4; ++k) {
    double wob = 1;
    const double c = tryNote(inst, m, k & 1 ? cv * kReedLips : cv / kReedLips, press, a4, d, 1, &wob, kReedTol + 10, k >= 2);
    if (std::isnan(c) || wob > kSteady) return NAN;
    if (std::fabs(c) > std::fabs(worst)) worst = c;
  }
  // ... and struck again and again from the key, as repeated notes are (the oboe's F4 at the top
  // of its dynamics spoke from rest every time and fell into its octave on the third of three
  // quick ones).
  static const bool kRestruck = knob("PJ_CALRESTRUCK", 0) > 0;
  // Each time by another player of the pool (-play gives a line to any of them): the breath's
  // noise is each one's own, and an attack that hangs on it speaks for one and not for the next.
  static const int kSeeds = int(knob("PJ_CALRESTRUCK_SEEDS", 4));
  if (kRestruck && inst.droneLo < 0)
    for (int s = 1; s <= kSeeds; ++s) {
      double wob = 1;
      const double c = tryNote(inst, m, cv, press, a4, d, 1, &wob, kReedTol + 10, true, 2, unsigned(s));
      if (std::isnan(c) || wob > kSteady) return NAN;
    }
  // ... and slurred into from the note above (PJ_CAL_TOUCHED, 1; 0: not, as before 2026-12-13), on the
  // clarinet's clarion and over: a setting that speaks from every attack can still fall to the
  // fingering's first mode when the note is reached out of a sounding one. Its Bb5 learned at the
  // breath x1.15 (lips x0.56) spoke from the key, but slurred into from any note above it, the
  // tongue's touch out of the altissimo with it (leapRing), it fell to the twelfth below in 18 of
  // 408 (tools: -seq, four players); learned on x1.30, as every other start ring had it, in none.
  static const bool kTouched = knob("PJ_CAL_TOUCHED", 1) > 0;
  if (kTouched && std::strcmp(inst.family, "clarinet") == 0 && m + 1 <= inst.hi + inst.transpose)
    if (const NoteInfo* ni = inst.design ? noteInfo(inst, m) : nullptr; ni && ni->harmonic >= 2) {
      double wob = 1;
      const double c = tryNote(inst, m, cv, press, a4, d, 1, &wob, kReedTol + 10, false, 0, 0, m + 1);
      if (std::isnan(c) || wob > kSteady) return NAN;
    }
  return worst;
}

// A reed's note held at lips cv, breath press, dynamics d, with or without the ear: its pitch
// late in the note (cents) and what the ear has trimmed the lips by; false: silent.
static bool reedHeld(const Instrument& inst, int m, double a4, double cv, double press, double d, bool ear, double* cents,
                     double* corr) {
  Voice v(inst);
  Performer& pl = v.player();
  pl.coverTrim[m] = pl.coverLoTrim[m] = pl.coverHiTrim[m] = cv;
  pl.pressTrim[m] = press;
  pl.dampTrim[m] = tDamp;
  pl.contactTrim[m] = float(tContact); pl.lip2Trim[m] = float(tLip2);
  pl.setDynamics(d);
  pl.setWander(0);
  pl.setEar(ear);
  const double f0 = (a4 / 440 * tunedHz(m));
  const int n = int(0.9 * std::max(1.0, 261.6 / f0) * kFs), a = int(0.6 * n);
  std::vector<float> x(n);
  pl.noteOn(m, 64);
  v.render(x.data(), n);
  if (rms(x.data() + a, n - a) < 1e-3) return false;
  *cents = 1200 * std::log2(estimatePitch(x.data() + a, n - a, kFs, f0 / 2.2, f0 * 2.2) / f0);
  *corr = pl.earCorr();
  return true;
}

// The ear's trim taken into the lips. The notes above are learned as they are played, the ear
// trimming the lips once the note has spoken: a setting 20 cents off still ends in tune, but
// every note began those 20 cents off and came right only 0.2 s later (the oboe's B-flat 4 flat,
// its C5 and A5 sharp: each quick note of a passage out of tune). So: where the ear ends, the
// lips begin. Taken only if the note then stands by itself as it did with the ear: nearer in
// tune with the ear off, and still the note from every attack (playReed). Returns the lips.
static double earIntoLips(const Instrument& inst, int m, double a4, double cv, double press, double d) {
  double c0 = 0, k = 0;
  if (!reedHeld(inst, m, a4, cv, press, d, false, &c0, &k)) return cv;
  double x = cv;
  for (int it = 0; it < 3; ++it) {
    double c = 0;
    if (!reedHeld(inst, m, a4, x, press, d, true, &c, &k) || std::fabs(c) > 12) {
      if (std::getenv("PJ_CALDEBUG")) std::fprintf(stderr, "  %d at %.2f: with the ear %+.0f c (trim %+.3f): left\n", m, d, c, k);
      return cv;
    }
    if (std::fabs(k) < 0.002) break;
    x *= std::exp(k);
  }
  if (x == cv) return cv;
  // (how far the ear's trim may move the lips; past it the note is left to the ear. The duduk's Bb4 at
  // mezzo-forte wants x1.447 (alone -120 c): at the old 0.35 (x1.42) left, and every start of it 80-120 ms
  // that flat before the ear came in. PJ_CALEARFAR, 0.35: as before 2026-12-05. On the duduk only by
  // default: on every reed it moves ~60 notes' lips, under the other reeds' practised starts and slurs)
  static const double kFar = knob("PJ_CALEARFAR", -1);
  const double far = kFar >= 0 ? kFar : std::strcmp(inst.name, "duduk") == 0 ? 0.45 : std::strcmp(inst.name, "soprano-sax") == 0 ? 0.50 : 0.35;
  if (std::fabs(std::log(x / cv)) > far) {
    if (std::getenv("PJ_CALDEBUG")) std::fprintf(stderr, "  %d at %.2f: the ear's trim x%.3f: too far, left\n", m, d, x / cv);
    return cv;
  }
  double c1 = 0;
  const bool ok = reedHeld(inst, m, a4, x, press, d, false, &c1, &k) && std::fabs(c1) < std::max(4.0, 0.7 * std::fabs(c0)) &&
                  !std::isnan(playReed(inst, m, a4, x, press, d));
  if (std::getenv("PJ_CALDEBUG"))
    std::fprintf(stderr, "  %d at %.2f: the ear's trim x%.4f, alone %+.0f -> %+.0f c%s\n", m, d, x / cv, c0, c1, ok ? "" : " (not taken)");
  return ok ? x : cv;
}

static void reedEar(const Instrument& inst, int m, double a4, double press, Calibration* cal) {
  static const bool kOn = knob("PJ_CALEARLIPS", 1) > 0;
  if (!kOn || inst.droneLo >= 0) return;  // (a bag has no lips)
  const double lo = std::max(double(cal->dynLo[m]), 0.15), hi = std::min(kCalDynHi, double(cal->dynHi[m]));
  // (the lips between the three: coverAt's lines, in the logarithm)
  // Each of the three by itself: the soft and the loud lips stay where they were learned unless
  // their own trim holds (the duduk's B3: its mezzo-forte lips x0.79, its loud ones not to be
  // trimmed; moved along with the others they broke the loud attack).
  const double mid0 = cal->cover[m], mid = earIntoLips(inst, m, a4, mid0, press, 0.5);
  cal->cover[m] = mid;
  // (a softest of 0.45 fell between the two: its soft lips kept untrimmed, the duduk's C5 starting -97 c
  // for 0.1 s at any soft key. PJ_CALEARSOFT=0: as before 2026-12-05; by default the duduk's only, as
  // PJ_CALEARFAR above)
  static const double kSoftGapK = knob("PJ_CALEARSOFT", -1);
  const bool softGap = kSoftGapK >= 0 ? kSoftGapK > 0 : std::strcmp(inst.name, "duduk") == 0;
  if (lo < (softGap ? 0.4999 : 0.45)) cal->coverLo[m] = earIntoLips(inst, m, a4, cal->coverLo[m], press, lo);
  else if (lo >= 0.5) cal->coverLo[m] = mid;  // (the softest is mezzo-forte itself)
  if (hi > 0.55) {
    const double f = (hi - 0.5) / (kCalDynHi - 0.5);
    const double at0 = mid0 * std::exp(std::log(cal->coverHi[m] / mid0) * f), at = earIntoLips(inst, m, a4, at0, press, hi);
    if (at != at0) cal->coverHi[m] = mid * std::exp(std::log(at / mid) / f);
  } else if (hi <= 0.5) {
    cal->coverHi[m] = mid;
  }
}

// How the note starts by itself, over its dynamics, as the player will play it (its lips' line),
// and what the ear's trim is worth. Where the ear's trim could not be taken into the lips (the
// attack would not hold), the tube's length can have it instead (Voice, in a maqam).
static void reedOffsets(const Instrument& inst, int m, double a4, Calibration* cal) {
  if (inst.droneLo >= 0) return;
  auto play = [&](double d, bool ear, double* early, double* late, double* corr) {
    Voice v(inst);
    Performer& pl = v.player();
    pl.coverTrim[m] = cal->cover[m];
    pl.coverLoTrim[m] = cal->coverLo[m];
    pl.coverHiTrim[m] = cal->coverHi[m];
    pl.pressTrim[m] = cal->press[m];
    pl.dampTrim[m] = cal->damp[m];
    pl.contactTrim[m] = cal->contact[m]; pl.lip2Trim[m] = cal->lip2[m];
    pl.dynLo[m] = cal->dynLo[m];
    pl.dynHi[m] = cal->dynHi[m];
    static const double kVelDyn = knob("PJ_VELDYN", 0.35);
    const int vel = std::clamp(int(std::lround(64 + 63 * (d - 0.5) / kVelDyn)), 1, 127);  // (from the key, its accent with it)
    pl.setDynamics(d - kVelDyn * (vel - 64) / 63.0);
    pl.setWander(0);
    pl.setEar(ear);
    const double f0 = a4 / 440 * tunedHz(m), slow = std::max(1.0, 261.6 / f0);
    const int n = int(0.8 * slow * kFs), a = int(0.10 * slow * kFs), b = int(0.35 * slow * kFs), c = int(0.5 * slow * kFs);
    std::vector<float> x(n);
    pl.noteOn(m, vel);
    v.render(x.data(), n);
    if (rms(x.data() + a, b - a) < 1e-3) return false;
    double clear = 0;
    *early = 1200 * std::log2(estimatePitch(x.data() + a, b - a, kFs, f0 / 1.3, f0 * 1.3, &clear) / f0);
    if (clear < 0.6 || std::fabs(*early) > 60) return false;
    // (late: looked for up to its twelfth, so that a note gone up an octave is not read as the note
    // a little flat, the oboe's D4 "-32 c"; such a start is not this note's: not taken)
    *late = 1200 * std::log2(estimatePitch(x.data() + c, n - c, kFs, f0 / 2.2, f0 * 3.3) / f0);
    if (std::fabs(*late) > 100) return false;
    *corr = pl.earCorr();
    return true;
  };
  const double lo = cal->dynLo[m], hi = std::max(lo, double(cal->dynHi[m]));
  double last = 0, sx = 0, sy = 0, own[Calibration::kOffs] = {};
  for (int k = 0; k < Calibration::kOffs; ++k) {
    const double d = lo + (hi - lo) * k / (Calibration::kOffs - 1);
    double e = 0, l = 0, c = 0, e2 = 0, l2 = 0, c2 = 0;
    if (play(d, false, &e, &l, &c)) {
      if (std::getenv("PJ_CALDEBUG")) std::fprintf(stderr, "  %d at %.2f early %+.0f late %+.0f\n", m, d, e, l);
      last = l;
      if (play(d, true, &e2, &l2, &c2) && std::fabs(c2) > 0.01) {
        sx += c2 * c2;
        sy += c2 * (l2 - l);
        own[k] = (l2 - l) / c2;
      }
    }
    cal->off[m][k] = float(std::clamp(last, -40.0, 40.0));
  }
  const double all = sx > 0 ? std::clamp(sy / sx, 0.0, 400.0) : 0.0;
  for (int k = 0; k < Calibration::kOffs; ++k) cal->earSlope[m][k] = float(own[k] > 0 ? std::min(own[k], 400.0) : all);
  if (std::getenv("PJ_CALDEBUG"))
    std::fprintf(stderr, "  %d starts %+.0f %+.0f %+.0f %+.0f %+.0f c, the ear %.0f c\n", m, cal->off[m][0], cal->off[m][1], cal->off[m][2],
                 cal->off[m][3], cal->off[m][4], all);
}

static void reedRange(const Instrument& inst, int m, double a4, double best, double press, Calibration* cal) {
  constexpr double kTol = kReedTol;
  auto limit = [best](double cv) { return std::clamp(cv, 0.75 * best, 1.35 * best); };
  for (int side = 0; side < 2; ++side) {
    const double sg = side ? 1 : -1;
    // The lips at dynamics d on a line of slope s (as coverAt has them: no
    // further beyond kCalDynHi, or below 0.15).
    auto coverOn = [&](double s, double d) {
      return limit(best * std::exp(s * (std::clamp(d, 0.15, kCalDynHi) - 0.5)));
    };
    auto play = [&](double cv, double d) {
      return playReed(inst, m, a4, cv, press, d);
    };
    std::vector<double> slopes{0};
    double cv = best;
    for (int k = 1; k <= 5; ++k) {
      const double d = std::clamp(0.5 + sg * 0.1 * k, 0.0, 1.0);
      double c = play(cv, d);
      if (std::isnan(c) || std::fabs(c) > 10) {
        double x = cv;
        c = bisectCover(inst, m, press, d, 1, a4, std::log(cv), &x, kTol);
        if (std::isnan(c) || std::fabs(c) > 15) break;
        cv = limit(x);
      }
      // (No steeper than the lips move for the dynamics: x1.4 over the range.)
      const double s = std::clamp((std::log(cv) - std::log(best)) / (std::clamp(d, 0.15, kCalDynHi) - 0.5), -1.0, 1.0);
      bool seen = false;
      for (double q : slopes) seen |= std::fabs(q - s) < 0.05;
      if (!seen) slopes.push_back(s);
    }
    double bestReach = 0.5, bestWorst = 1e9, bestSlope = 0;
    for (double s : slopes) {
      double reach = 0.5, worst = 0;
      // (In steps of 0.05: the oboe's F4 held at 0.6 and at 0.7 and fell
      // into the flat state's octave between them.)
      for (int k = 1; k <= 10; ++k) {
        const double d = std::clamp(0.5 + sg * 0.05 * k, 0.0, 1.0);
        const double c = play(coverOn(s, d), d);
        if (std::isnan(c)) break;
        reach = d;
        worst = std::max(worst, std::fabs(c));
      }
      const bool further = side ? reach > bestReach + 1e-9 : reach < bestReach - 1e-9;
      if (further || (std::fabs(reach - bestReach) < 1e-9 && worst < bestWorst)) {
        bestReach = reach;
        bestWorst = worst;
        bestSlope = s;
      }
    }
    if (std::getenv("PJ_CALDEBUG"))
      std::fprintf(stderr, "  %d %s: %zu slopes, slope %+.2f reaches %.1f (worst %.0f c)\n", m, side ? "loud" : "soft",
                   slopes.size(), bestSlope, bestReach, bestWorst);
    if (side) {
      cal->dynHi[m] = bestReach >= 1 ? 1.0 : std::max(0.5, bestReach - 0.05);
      cal->coverHi[m] = coverOn(bestSlope, kCalDynHi);
    } else {
      cal->dynLo[m] = bestReach > 0 ? std::min(0.5, bestReach + 0.05) : 0.0;
      cal->coverLo[m] = coverOn(bestSlope, std::max(cal->dynLo[m], 0.15));
    }
  }
}

// The calibration's last word on a note: played as the player will play it (holdNote), at
// mezzo-forte by two players of the pool, it must hold its register and its pitch; if not, it
// is not ok, and -cal says why (the settings stay: the nearest that were found). Then its
// softest and loudest dynamics the same way: one that does not hold is moved towards
// mezzo-forte in steps of 0.05 until it does (the lips' line kept: coverLo moves along it).
static void verifyNote(const Instrument& inst, int m, double a4, Calibration* cal) {
  static const bool kOn = knob("PJ_CALHOLD", 1) > 0;
  if (!kOn || !cal->ok[m]) return;
  const bool dbg = std::getenv("PJ_CALDEBUG") != nullptr;
  auto record = [&](const HeldTrial& t, double d) {
    cal->held[m] = t.kind;
    cal->heldCents[m] = float(t.cents);
    cal->heldAt[m] = float(t.at);
    cal->heldDyn[m] = float(d);
  };
  const double lo0 = cal->dynLo[m], hi0 = std::max(lo0, double(cal->dynHi[m]));
  const double mid = std::clamp(0.5, lo0, hi0);
  HeldTrial firstFail;
  double lipsLo = cal->coverLo[m], lipsHi = cal->coverHi[m];
  // (one that breaks with the lips following the dynamics, as a long note's swell takes them
  // (the shakuhachi's F#6: its loud lips x0.48 against x0.55, and it slid 316 c up), played
  // again with the lips kept where they are at mezzo-forte: the edges below then narrow its
  // dynamics as far as that needs)
  // (and if it breaks still, a third time with its softest dynamics at mezzo-forte, as the held
  // search (holdsHeld) tried it: the alto flute's A4 held there for both players and here, with
  // a long note's shaping free to go below, slid a minor third down for one; PJ_CALMFHOLD=0: not)
  static const bool kMfHold = knob("PJ_CALMFHOLD", 1) > 0;
  for (int pass = 0; pass < 3; ++pass) {
    bool fails = false;
    for (unsigned seed : {0u, 1u}) {
      const HeldTrial t = holdNote(inst, m, a4, *cal, mid, seed);
      if (dbg) std::fprintf(stderr, "  %d held at %.2f (player %u%s): %s %+.0f c at %.2f s (lips %.2f soft %.2f loud %.2f, dynamics %.2f..%.2f, breath %.2f, jet %.2f)\n", m, mid, seed,
                            pass ? ", the lips kept" : "", t.kind == Calibration::kHeldOk ? "holds" : "FAILS", t.cents, t.at, cal->cover[m],
                            cal->coverLo[m], cal->coverHi[m], cal->dynLo[m], cal->dynHi[m], cal->press[m], cal->jet[m]);
      if (t.kind != Calibration::kHeldOk) {
        record(t, mid);
        fails = true;
        break;
      }
    }
    if (!fails) break;
    if (pass == 0) {
      firstFail = HeldTrial{cal->held[m], cal->heldCents[m], cal->heldAt[m]};
      if (cal->coverLo[m] == cal->cover[m] && cal->coverHi[m] == cal->cover[m]) pass = 1;  // (kept already)
    }
    if (pass == 2 || (pass == 1 && (!kMfHold || lo0 >= mid))) {
      cal->coverLo[m] = lipsLo;
      cal->coverHi[m] = lipsHi;
      cal->dynLo[m] = float(lo0);
      record(firstFail, mid);
      cal->ok[m] = false;
      return;
    }
    if (pass == 1) {
      cal->dynLo[m] = float(mid);
      continue;
    }
    lipsLo = cal->coverLo[m];
    lipsHi = cal->coverHi[m];
    cal->coverLo[m] = cal->coverHi[m] = cal->cover[m];
  }
  record(HeldTrial(), mid);
  // The edges, towards mezzo-forte until they hold.
  double lo = cal->dynLo[m], hi = hi0, mfLevel = -1;
  while (lo < mid - 1e-9) {
    const HeldTrial t = holdNote(inst, m, a4, *cal, lo);
    // (only another register or state moves an edge: breathy, or a soft key's breath slow to
    // speak, is still the note; the trombone's soft E2 speaks after a second and a half)
    // (... and a note that does not speak: silent, or its second half 24 dB or more under the
    // note held at mezzo-forte, only breath. Before 2026-12-03 both were taken as slow to speak:
    // the tuba's G1 and B1 kept a softest dynamics of 0.25 and 0.15 where no key under ~46 spoke,
    // 3 s held, the trial itself at -69 dB against the note's -39. PJ_CALSILENT=0: as before.)
    static const bool kSilent = knob("PJ_CALSILENT", 1) > 0;
    if (kSilent && mfLevel < 0) mfLevel = holdNote(inst, m, a4, *cal, mid).level;
    const bool silent = kSilent && (t.kind == Calibration::kHeldSilent || t.level < mfLevel * 0.063);
    if (dbg && silent) std::fprintf(stderr, "  %d held at %.2f: does not speak (%.0f dB under mezzo-forte)\n", m, lo,
                                    20 * std::log10(mfLevel / std::max(t.level, 1e-12)));
    if (t.kind != Calibration::kHeldRegister && t.kind != Calibration::kHeldOff && !silent) break;
    if (dbg) std::fprintf(stderr, "  %d held at %.2f: fails %+.0f c at %.2f s: softest dynamics up\n", m, lo, t.cents, t.at);
    lo = std::min(mid, lo + 0.05);
  }
  while (hi > mid + 1e-9) {
    const HeldTrial t = holdNote(inst, m, a4, *cal, hi);
    if (t.kind != Calibration::kHeldRegister && t.kind != Calibration::kHeldOff) break;
    if (dbg) std::fprintf(stderr, "  %d held at %.2f: fails %+.0f c at %.2f s: loudest dynamics down\n", m, hi, t.cents, t.at);
    hi = std::max(mid, hi - 0.05);
  }
  if (lo != lo0) {
    // (coverAt: log-linear from coverLo at max(dynLo, 0.15) to cover at 0.5: the same line)
    const double a0 = std::max(lo0, 0.15), a1 = std::max(lo, 0.15);
    if (a0 < 0.5 - 1e-9)
      cal->coverLo[m] = cal->cover[m] * std::exp(std::log(cal->coverLo[m] / cal->cover[m]) * (a1 - 0.5) / (a0 - 0.5));
    cal->dynLo[m] = lo;
  }
  if (hi != hi0) cal->dynHi[m] = hi;
  if ((lo != lo0 || hi != hi0) && inst.reed()) reedOffsets(inst, m, a4, cal);  // (its starts over the new range)
}

// A setting found by the search, held: from the key at mezzo-forte, the lips as one (as
// tryNote has them), held for a second (holdNote) by the two players verifyNote has.
static bool holdsHeld(const Instrument& inst, int m, double a4, double cover, double press, double jet) {
  Calibration c;
  c.cover[m] = c.coverLo[m] = c.coverHi[m] = cover;
  c.press[m] = press;
  c.jet[m] = jet;
  c.damp[m] = tDamp;
  // (its softest dynamics as high as they will be learned, mezzo-forte: a long note's shaping
  // not let below it, as verifyNote plays a note whose softer dynamics do not hold; with them free
  // the shakuhachi's F#6 held here and slid 316 c there)
  c.dynLo[m] = 0.5;
  // (by both players, as verifyNote: one alone took the alto saxophone's F3 that the other broke)
  for (unsigned seed : {0u, 1u}) {
    const HeldTrial t = holdNote(inst, m, a4, c, 0.5, seed);
    if (t.kind == Calibration::kHeldOk) {
      if (std::getenv("PJ_CALDEBUG")) std::fprintf(stderr, "  %d press %.2f lips %.2f jet %.2f: held (player %u): holds\n", m, press, cover, jet, seed);
      continue;
    }
    if (std::getenv("PJ_CALDEBUG"))
      std::fprintf(stderr, "  %d press %.2f lips %.2f: held (player %u), %+.0f c at %.2f s: not taken\n", m, press, cover, seed, t.cents, t.at);
    return false;
  }
  return true;
}

// One note: for each breath pressure that sounds the right register, bisect
// the coverage; keep the best. Gentler breath also flattens, so pressure is the
// second tuning control. Then: the softest dynamics that still holds the
// register, and the coverage at soft and loud. held: a reed's search takes only settings that
// hold when held (holdsHeld), and gives up rather than take one that does not.
static void calibrateNoteOnce(const Instrument& inst, int m, double a4, Calibration* cal, bool held) {
  tJetSoft = 0;  // (the last note's, on this thread)
  if (inst.lip()) {
    calibrateLipNote(inst, m, a4, cal);
    return;
  }
  // Jet length: the player moves the lips closer to or further from the edge
  // until the note is steady (a note can sit where its harmonics beat against
  // a nearby resonance, e.g. D6 at Fletcher's length).
  double bestAbs = 1e9, bestCover = 1, bestPress = 1, bestJet = 1, bestC = NAN, bestWob = 1e9;
  // Fletcher's jet length +-20 % (shorter as a last resort: players shorten it
  // in the third octave), breath x0.85 .. 1.25: a player tunes with the lips,
  // not by blowing harder. Only if that finds no steady note within 10 cents,
  // harder breath (logged as outside a player's range: the model's error).
  static const double kJets[] = {1.0, 0.9, 1.1, 0.8, 1.2, 0.7, 0.85, 0.75};
  static const double kPress[] = {1.0, 1.15, 0.9, 1.25, 0.85}, kHard[] = {1.45, 1.7, 2.0};
  // Reeds: the breath within a player's range (more closes the reed); a duct's
  // breath is its pitch control already; only the flutes move the lips to the edge.
  // (failing those, the breath between them, then outside them: the alto saxophone's F3 sounds
  // only from x0.8 to x0.9, and held by both players only at x0.8)
  static const double kReedPress[] = {1.0, 0.85, 1.15, 0.7, 1.3}, kReedHard[] = {0.8, 0.9, 0.6, 1.45};
  const bool lips = inst.kind == Kind::kFlute || inst.kind == Kind::kEndBlown;
  const int nJets = lips ? 8 : 1;
  // (An instrument's own note: the plain breath, the first jet length that
  // holds it steady, whatever its pitch: not tuned by the breath or the jet.)
  const NoteInfo* ni = inst.design ? noteInfo(inst, m) : nullptr;
  const bool natural = ni && ni->natural;
  // (gate: 1 the setting holds against the player's wander and from the key, playReed; 2 it
  // holds held for a second, holdsHeld; 0 any that sounds)
  auto search = [&](const double* ps, int np, int gate = 0) {
    for (int ij = 0; ij < nJets; ++ij) {
      const double jet = kJets[ij];
      double jAbs = 1e9, jCover = 1, jPress = 1, jC = NAN;
      for (int k = 0; k < np; ++k) {
        const double p = ps[k];
        double cv = 1;
        const double bc = bisectCover(inst, m, p, 0.5, jet, a4, 0, &cv);
        if (std::getenv("PJ_CALDEBUG")) std::fprintf(stderr, "  %d jet %.2f press %.2f: %+.0f c cover %.2f\n", m, jet, p, bc, cv);
        if (std::isnan(bc)) continue;
        if ((gate & 1) && std::isnan(playReed(inst, m, a4, cv, p, 0.5))) continue;
        if ((gate & 2) && !holdsHeld(inst, m, a4, cv, p, jet)) continue;
        if (std::fabs(bc) < jAbs) { jAbs = std::fabs(bc); jCover = cv; jPress = p; jC = bc; }
        if (jAbs < 3) break;
      }
      if (std::isnan(jC)) continue;
      double wob = 1;
      const double cc = tryNote(inst, m, jCover, jPress, a4, 0.5, jet, &wob);
      if (std::isnan(cc)) continue;
      // Prefer steady, then in tune.
      const bool better = (wob < kSteady) != (bestWob < kSteady) ? wob < kSteady
                          : wob < kSteady ? jAbs < bestAbs : wob < bestWob;
      if (better) { bestAbs = jAbs; bestCover = jCover; bestPress = jPress; bestJet = jet; bestC = jC; bestWob = wob; }
      if (bestWob < kSteady && bestAbs < 3) break;
    }
  };
  // (an instrument's own note: the breath nearest the plain one and the jet
  // length nearest Fletcher's that hold it steady, whatever its pitch, with the
  // breath 10 % under and over too: a player settles where a note does not
  // break when the breath wavers; failing that, the one that holds best)
  // (an overblown one from a jet a little shorter, x0.9, as players shorten it going up a
  // register: at Fletcher's, kan F5 learnt steady but wavered in a piece)
  static const double kJetsUp[] = {0.85, 0.9, 0.8, 1.0, 0.75, 1.1, 0.7, 1.2};
  const double* jets = natural && ni->harmonic > 1 ? kJetsUp : kJets;
  auto searchNatural = [&](const double* ps, int np) {
    for (int k = 0; k < np && !(bestWob < kSteady); ++k) {
      double bestScore = 1e9;
      for (int ij = 0; ij < nJets; ++ij) {
        double wob = 1;
        const double cc = tryNote(inst, m, 1, ps[k], a4, 0.5, jets[ij], &wob);
        if (std::isnan(cc) || wob >= kSteady) continue;
        if (held && !holdsHeld(inst, m, a4, 1, ps[k], jets[ij])) continue;
        double score = wob;
        for (auto [f, dy] : {std::pair{0.9, 0.5}, {1.1, 0.5}, {1.0, 0.25}, {1.0, 0.8}}) {
          double w2 = 1;
          if (std::isnan(tryNote(inst, m, 1, ps[k] * f, a4, dy, jets[ij], &w2))) w2 = 1e3;
          score = std::max(score, w2);
        }
        if (std::getenv("PJ_CALDEBUG")) std::fprintf(stderr, "  %d natural jet %.2f: %+.0f c wob %.4f score %.4f\n", m, jets[ij], cc, wob, score);
        // (Two jets about as steady (scores within 10 %): the one nearer in tune, as a player settles where
        // the note is both. The shakuhachi's Tsu, F4: x1.1 -13 c score 0.54, x1.2 -25 c 0.53, the second
        // taken on 2 % before 2026-12-05. PJ_CALNATTIE=0: the steadier alone, as before)
        static const double kTie = knob("PJ_CALNATTIE", 0.1);
        const bool tie = kTie > 0 && bestScore < 1e8 && score < bestScore * (1 + kTie) && score > bestScore / (1 + kTie);
        if (tie ? std::fabs(cc) < bestAbs : score < bestScore) {
          bestScore = score; bestAbs = std::fabs(cc); bestPress = ps[k]; bestJet = jets[ij]; bestC = cc; bestWob = wob;
        }
        if (score < kSteady) break;  // (jets: the nearest the player's first)
      }
      if (std::getenv("PJ_CALDEBUG")) std::fprintf(stderr, "  %d natural: press %.2f jet %.2f score %.3f\n", m, bestPress, bestJet, bestScore);
    }
    if (!(bestWob < kSteady))  // (none steady: the steadiest that sounds)
      for (int k = 0; k < np; ++k)
        for (int ij = 0; ij < nJets; ++ij) {
          double wob = 1;
          const double cc = tryNote(inst, m, 1, ps[k], a4, 0.5, jets[ij], &wob);
          if (!std::isnan(cc) && wob < bestWob && !(held && !holdsHeld(inst, m, a4, 1, ps[k], jets[ij]))) {
            bestAbs = std::fabs(cc); bestPress = ps[k]; bestJet = jets[ij]; bestC = cc; bestWob = wob;
          }
        }
  };
  const int h = held ? 2 : 0;
  if (inst.kind == Kind::kDuct) {
    search(kPress, 1, h);
    if (held && !(bestWob < kSteady && bestAbs <= 10)) search(kPress + 1, 4, h);  // (held: the breath's other weights too)
  } else if (inst.reed() || inst.lip()) {
    // (A reed: first a setting that holds against the player's wander and
    // from the key, at each breath; failing that, any that sounds. Held: each of them held too.)
    const bool reed = inst.reed() && !std::getenv("PJ_CALOLDREED");
    if (reed) search(kReedPress, 5, 1 | h);
    if (!(bestWob < kSteady && bestAbs <= 10)) search(kReedPress, 5, h);
    if (!(bestWob < kSteady && bestAbs <= 10)) search(kReedHard, 4, h);
    // (Failing all those, in the top octave of the compass, firmer lips and harder breath: a
    // player's top register, pinched and supported: the lips to x2.8, the breath x1.7 and x2.0
    // (PJ_CALREEDFIRM, 1; 0 as before), 2026-12-04. Kept only if it does better than what was
    // found. The bassoon's D#4 -42 -> -1 c (its dynamics 0.5 alone -> 0.2..1.0) and its
    // octave-vented F4, silent before, 0; no other reed note of the twelve moved. Their practised
    // starts were learned again on these settings (tools/slurs.py attacks: the old ones shut the
    // reed). F#4 on them held alone but broke in a piece: the compass ends at F4. Over the whole
    // compass the baritone saxophone's low C#2..E2 took x1.7 too for a few cents: not wanted.)
    static const bool kFirm = knob("PJ_CALREEDFIRM", 1) > 0;
    static const double kReedFirm[] = {1.7, 2.0};
    if (reed && kFirm && m > (inst.design && inst.design->reed.pressTop > 0 ? inst.design->reed.pressTop : inst.hi) - 12 && !(bestWob < kSteady && bestAbs <= 10)) {
      tReedLipMax = 2.8;
      search(kReedFirm, 2, h);
      if (!(bestPress >= kReedFirm[0])) tReedLipMax = 2.0;  // (the earlier one stays)
    }
  } else if (natural) {
    searchNatural(kPress, 5);
    if (!(bestWob < kSteady)) searchNatural(kHard, 3);
  } else {
    search(kPress, 5, h);
    if (!(bestWob < kSteady && bestAbs <= 10)) search(kHard, 3, h);
  }
  if (std::isnan(bestC)) return;
  cal->cover[m] = cal->coverLo[m] = cal->coverHi[m] = bestCover;
  cal->press[m] = bestPress;
  cal->jet[m] = bestJet;
  cal->damp[m] = tDamp;
  cal->cents[m] = float(bestC);
  cal->ok[m] = true;
  if (inst.reed() && !std::getenv("PJ_CALOLDREED")) {
    reedRange(inst, m, a4, bestCover, bestPress, cal);
    reedEar(inst, m, a4, bestPress, cal);
    reedOffsets(inst, m, a4, cal);
    verifyNote(inst, m, a4, cal);
    return;
  }
  // Softest dynamics: every step from there up to mezzo-forte must hold the
  // register and be steady; a little margin for slurs.
  // (A flute: where the note is lost with the lips as at mezzo-forte, they are moved, as a
  // flutist covers more of the hole for a soft high note, within the player's reach below, and
  // the walk goes on from there; the line the player follows, coverLo, is found again below.
  // PJ_CALSOFTLIPS=0: the lips kept, as before.)
  static const bool kSoftLips = knob("PJ_CALSOFTLIPS", 1) > 0;
  const bool moveLips = kSoftLips && inst.kind != Kind::kDuct && !natural;
  auto walk = [&](double* coverAtFloor) {
    double fl = 0.5, walkCover = bestCover;
    for (double d = 0.4; d >= -1e-9; d -= 0.1) {
      double wob = 1;
      bool lost = std::isnan(tryNote(inst, m, walkCover, bestPress, a4, std::max(0.0, d), bestJet, &wob)) || wob > kSteady;
      if (lost && moveLips) {
        double cv = walkCover;
        const double c = bisectCover(inst, m, bestPress, std::max(0.0, d), bestJet, a4, std::log(walkCover), &cv);
        if (std::getenv("PJ_CALDEBUG"))
          std::fprintf(stderr, "  %d soft walk %.1f (jet soft %.1f): lips %.3f -> %.3f (%+.0f c; at mf %.3f)\n", m, d, tJetSoft, walkCover, cv, c, bestCover);
        if (!std::isnan(c) && std::fabs(c) <= 15 && cv >= 0.75 * bestCover && cv <= 1.35 * bestCover) {
          wob = 1;
          lost = std::isnan(tryNote(inst, m, cv, bestPress, a4, std::max(0.0, d), bestJet, &wob)) || wob > kSteady;
          if (!lost) walkCover = cv;
        }
      }
      if (lost) break;
      fl = std::max(0.0, d);
    }
    *coverAtFloor = walkCover;
    return fl;
  };
  // (A flute's soft high note that will not hold with the jet as at mezzo-forte: the lips come
  // forward with the falling breath, the jet's length x (breath / mezzo-forte's)^(s / 2), s 0.5
  // or 1 (its travel time kept), the least that reaches softest (PJ_CALSOFTJET=0: not).)
  static const bool kSoftJet = knob("PJ_CALSOFTJET", 1) > 0;
  tJetSoft = 0;
  double floorCover = bestCover;
  const double plainFloor = walk(&floorCover);
  double floor = plainFloor, jetSoft = 0;
  if (kSoftJet && moveLips && inst.kind == Kind::kFlute && floor > 0.05)
    for (double sj : {0.5, 1.0}) {
      tJetSoft = sj;
      double fc = bestCover;
      const double fl = walk(&fc);
      if (fl < floor - 0.05) { floor = fl; jetSoft = sj; floorCover = fc; }
    }
  (void)floorCover;
  // Loudest: likewise up from mezzo-forte (a soft reed, a vessel can only take
  // so much breath before the note breaks). The flutes keep their whole range.
  tJetSoft = 0;
  if (inst.design) {
    double ceil = 0.5;
    for (double d = 0.6; d <= 1.0 + 1e-9; d += 0.1) {
      double wob = 1;
      if (std::isnan(tryNote(inst, m, bestCover, bestPress, a4, d, bestJet, &wob)) || wob > kSteady) break;
      ceil = d;
    }
    cal->dynHi[m] = ceil >= 1 ? 1.0 : std::max(0.5, ceil - 0.05);
  }
  // Lips move only so far (Coltman: about +-1.5 mm); the rest of the pitch
  // change with breath stays, as on a real flute (loud a little sharp).
  auto limit = [bestCover](double cv) { return std::clamp(cv, 0.75 * bestCover, 1.35 * bestCover); };
  // (the soft end with the jet found; if the note so learned does not hold when held, the
  // plain jet's, as before)
  auto finish = [&](double fl, double sj) {
    tJetSoft = sj;
    cal->jetSoft[m] = sj;
    cal->dynLo[m] = fl > 0 ? std::min(0.5, fl + 0.05) : 0.0;
    const double lo = std::max(cal->dynLo[m], 0.15);
    if (inst.kind != Kind::kDuct) {  // (a duct: the breath is the pitch: louder stays sharper)
      double cv = bestCover;
      cal->coverLo[m] = bestCover;
      if (!std::isnan(bisectCover(inst, m, bestPress, lo, bestJet, a4, std::log(bestCover), &cv))) cal->coverLo[m] = limit(cv);
      cv = bestCover;
      tJetSoft = 0;
      cal->coverHi[m] = bestCover;
      if (!std::isnan(bisectCover(inst, m, bestPress, std::min(kCalDynHi, cal->dynHi[m]), bestJet, a4, std::log(bestCover), &cv)))
        cal->coverHi[m] = limit(cv);
    }
    tJetSoft = sj;
    verifyNote(inst, m, a4, cal);
  };
  finish(floor, jetSoft);
  if (jetSoft > 0 && !cal->ok[m]) {
    if (std::getenv("PJ_CALDEBUG")) std::fprintf(stderr, "  %d the soft jet %.1f does not hold: the plain one\n", m, jetSoft);
    cal->ok[m] = true;
    finish(plainFloor, 0);
  }
  tJetSoft = 0;
}

// One note's entries, copied (the other notes are being learned by other threads meanwhile).
static void copyNote(const Calibration& from, Calibration* to, int m) {
  to->cover[m] = from.cover[m];
  to->coverLo[m] = from.coverLo[m];
  to->coverHi[m] = from.coverHi[m];
  to->dynLo[m] = from.dynLo[m];
  to->dynHi[m] = from.dynHi[m];
  to->press[m] = from.press[m];
  to->jet[m] = from.jet[m];
  to->jetSoft[m] = from.jetSoft[m];
  to->damp[m] = from.damp[m];
  to->contact[m] = from.contact[m];
  to->lip2[m] = from.lip2[m];
  to->cents[m] = from.cents[m];
  to->fingering[m] = from.fingering[m];
  to->ok[m] = from.ok[m];
  to->held[m] = from.held[m];
  to->heldCents[m] = from.heldCents[m];
  to->heldAt[m] = from.heldAt[m];
  to->heldDyn[m] = from.heldDyn[m];
  for (int k = 0; k < Calibration::kOffs; ++k) { to->off[m][k] = from.off[m][k]; to->earSlope[m][k] = from.earSlope[m][k]; }
  for (int k = 0; k < Calibration::kCurve; ++k) to->curve[m][k] = from.curve[m][k];
}

// One note. A reed's, a flute's or a duct's note that does not hold when held (verifyNote) is
// learned again from only the settings that do (the saxophones' octave-up notes, the bagpipe's
// B-flat 4; the alto flute's A4, whose first setting slid a minor third down after half a second
// while others it has hold). A reed then, if none does, with the lips damping it more (x1.25,
// x1.5: more lip on the blades, as a player holds down a low note that wants its octave) or less
// (x0.8): the first that holds within 10 c, else the one nearest in tune. If none holds, the
// first, marked as failing. A note that holds is learned once, as before.
// (PJ_CALHOLD=0: neither held nor verified, as before; 2: verified, not learned again.)
// A bagpipe's chanter tuned just against its drones (A), as pipers set it, not in equal
// temperament: each scale note's offset in cents from equal temperament with A at 440 (low G
// 8:9 under A, B 9:8, C# 5:4, D 4:3, E 3:2, F# 5:3, high G 16:9, high A a little flat). The cross-fingered and
// half-holed notes between keep equal temperament. The bag's player has no ear (the steady
// bag): the calibration learns each note at it, and the player's ear aims there
// (src/reedplayer.cc). PJ_BAGPIPE_JUST=0: equal, as before 2026-12-04.
double chanterJustCents(const Instrument& inst, int m) {
  static const bool kOn = knob("PJ_BAGPIPE_JUST", 1) > 0;
  if (!kOn || std::strcmp(inst.family, "bagpipe") != 0) return 0;
  switch (((m - inst.transpose) % 12 + 12) % 12) {
    case 7: return 1200 * std::log2(16.0 / 9) - 1000;  // G  -3.9
    case 11: return 1200 * std::log2(9.0 / 8) - 200;   // B  +3.9
    case 1: return 1200 * std::log2(5.0 / 4) - 400;    // C# -13.7
    case 2: return 1200 * std::log2(4.0 / 3) - 500;    // D  -2.0
    case 4: return 1200 * std::log2(3.0 / 2) - 700;    // E  +2.0
    case 6: return 1200 * std::log2(5.0 / 3) - 900;    // F# -15.6
    case 9: {
      // High A flat of the drones' octave, as pipers tune it ("typically by 10-30 cents", Macpherson's measured
      // chanters): the true octave was reached only by pinching the reed (the lips x1.45 against E5's 1.00), and
      // that pinched reed sounded 8 dB under the scale. PJ_BAGPIPE_HIGHA cents (-15; 0: the true octave, as before
      // 2026-12-13).
      static const double kHighA = knob("PJ_BAGPIPE_HIGHA", -15);
      return m - inst.transpose >= 81 ? kHighA : 0;
    }
    default: return 0;                                  // low A, and the notes between
  }
}

// A reed's note struck after a rest (PJ_CALRESTSTART=1; 0, the default: as before 2026-12-04). Every trial of
// the calibration starts at the render's first sample, the model settled at once on the note; a
// piece's note comes after silence, the fingers still moving from the rest's fingering as the tongue
// leaves the reed, and a start there is a different one: the tenor saxophone's C#5 held from the
// first sample on every trial and broke into its low register after 0.01 s or 0.1 s of silence; the
// shehnai's E5 at dynamics 0.5 broke after any rest from 0.01 s and held from 0.53 up. Once the note
// is learned (its settings as they are: checked inside the search, the narrower range moved which
// lip damping won, the shawm's C5 to -15 c), it is struck after 0.01, 0.04 and 0.1 s of silence at
// its softest and loudest dynamics, and an edge that breaks (another register or state, or silent)
// moves inwards, the softest past mezzo-forte if need be, the key's velocity then brought up to it
// (ReedPlayer::noteOn); if none holds, the range stays as it was. Measured over the eleven reeds
// (10 notes' edges move, nothing else): from silence at v40/64/100, ten silences each, the
// shehnai's F4 6 -> 2 of 10 broken at v64 and v100, its E5 6 -> 1 at v40 and v64; no other note
// breaks less, and the baritone's F#2, whose practised start holds it, would be played from 0.85
// up for its plain start's sake. Off until heard; the practised starts (tools/slurs.py attacks)
// are the other way to the same notes.
static void restEdges(const Instrument& inst, int m, double a4, Calibration* cal) {
  static const bool kRestStart = knob("PJ_CALRESTSTART", 0) > 0;
  if (!kRestStart || !inst.reed() || inst.droneLo >= 0 || !cal->ok[m]) return;  // (not the bagpipe: its bag never rests, nor tongues)
  const bool dbg = std::getenv("PJ_CALDEBUG") != nullptr;
  const double lo0 = cal->dynLo[m], hi0 = std::max(lo0, double(cal->dynHi[m]));
  const double mid = std::clamp(0.5, lo0, hi0);
  const double mfLevel = holdNote(inst, m, a4, *cal, mid).level;
  auto restHolds = [&](double d) {
    for (double r : {0.01, 0.04, 0.1}) {
      const HeldTrial t = holdNote(inst, m, a4, *cal, d, 0, 0, 0, r);
      const bool silent = t.kind == Calibration::kHeldSilent || t.level < mfLevel * 0.063;
      if (t.kind == Calibration::kHeldRegister || t.kind == Calibration::kHeldOff || silent) {
        if (dbg) std::fprintf(stderr, "  %d at %.2f after %.2f s of rest: fails %+.0f c at %.2f s\n", m, d, r, t.cents, t.at);
        return false;
      }
    }
    return true;
  };
  double lo = lo0, hi = hi0;
  while (lo <= hi + 1e-9 && !restHolds(lo)) lo += 0.05;
  if (lo > hi + 1e-9) {
    if (dbg) std::fprintf(stderr, "  %d after a rest: breaks at every dynamics, left\n", m);
    return;
  }
  while (hi > lo + 1e-9 && !restHolds(hi)) hi -= 0.05;
  if (lo == lo0 && hi == hi0) return;
  if (dbg) std::fprintf(stderr, "  %d after a rest: dynamics %.2f..%.2f (were %.2f..%.2f)\n", m, lo, hi, lo0, hi0);
  if (lo != lo0) {
    // (coverAt: log-linear from coverLo at max(dynLo, 0.15) to cover at 0.5: the same line; a
    // softest dynamics over mezzo-forte has no soft line, its lips cover's)
    const double a0 = std::max(lo0, 0.15), a1 = std::clamp(lo, 0.15, 0.5);
    if (a0 < 0.5 - 1e-9)
      cal->coverLo[m] = cal->cover[m] * std::exp(std::log(cal->coverLo[m] / cal->cover[m]) * (a1 - 0.5) / (a0 - 0.5));
    cal->dynLo[m] = float(lo);
  }
  if (hi != hi0) cal->dynHi[m] = float(hi);
  reedOffsets(inst, m, a4, cal);  // (its starts over the new range)
}

static void calibrateNoteCore(const Instrument& inst, int m, double a4, Calibration* cal);

static void calibrateNote(const Instrument& inst, int m, double a4, Calibration* cal) {
  a4 *= std::exp2(chanterJustCents(inst, m) / 1200);
  // (and at the pipes' own A, PJ_BAGPIPE_PITCH or PJ_BAGPIPE_A: learned at 440, the lips held a 475 Hz chanter down to
  // about 450 against drones at 475)
  if (inst.droneLo >= 0) a4 *= bagpipeSoundingHz() / 440.0;
  calibrateNoteCore(inst, m, a4, cal);
  restEdges(inst, m, a4, cal);
}

static void calibrateNoteCore(const Instrument& inst, int m, double a4, Calibration* cal) {
  tDamp = 1;
  tReedLipMax = 2.0;
  tContact = 1;
  tLip2 = 1;
  calibrateNoteOnce(inst, m, a4, cal, false);
  static const bool kRetry = knob("PJ_CALHOLD", 1) == 1;
  // (A reed's note that does not sound at all with the lips' plain damping goes on to the other
  // dampings too: the clarinet's written C6 spoke only at x0.8, +24 c, held; before, it was
  // given up and played an octave down. PJ_CALSILENTDAMP=0: not. 2026-12-03.)
  static const bool kSilentDamp = knob("PJ_CALSILENTDAMP", 1) > 0;
  const bool silentReed = kSilentDamp && inst.reed() && !cal->ok[m];
  if (!kRetry || inst.lip() || (inst.reed() && std::getenv("PJ_CALOLDREED")) ||
      (cal->held[m] == Calibration::kHeldNone && !silentReed))
    return;
  // (A reed's note that holds is tried by the wandering players too (PJ_CALWANDERALL): the oboe's
  // D4 held for the steady two and went to its octave from most attacks in a piece.)
  static const bool kWanderAll = knob("PJ_CALWANDERALL", 1) > 0;
  if (cal->ok[m] && !(kWanderAll && inst.reed())) return;
  Calibration first;
  copyNote(*cal, &first, m);
  // (the steady player's trial is not the whole of it: a setting that holds only when the note
  // is begun exactly so is no setting. Each is also played by players who wander as they will in
  // a piece (PJ_CALWANDER trials): the oboe's C4, damped x0.8, held for the steady two and went
  // to its octave in half the notes of a piece, where the first settings, failing the trial, did
  // in one of ten. The steadiest wins, then one that holds, then the nearest in tune.)
  static const int kWanderTrials = int(knob("PJ_CALWANDER", 6));
  const bool dbg = std::getenv("PJ_CALDEBUG") != nullptr;
  // (A player who cannot hear the note, the bag's, keeps whatever pitch the reed takes: a player
  // whose note holds more than PJ_CAL_DEAFC cents (15) off breaks too. The chanter's B4 held at
  // -31 c for half the players, its G4 +21 from rest, its G#4 -45, where the steady two were in
  // tune. 0: as before 2026-12-04.)
  static const double kDeafC = knob("PJ_CAL_DEAFC", 15);
  const bool deaf = kDeafC > 0 && std::strcmp(inst.family, "bagpipe") == 0;
  auto wanders = [&](const Calibration& c) {
    int broke = 0;
    const double mid = std::clamp(0.5, double(c.dynLo[m]), std::max(double(c.dynLo[m]), double(c.dynHi[m])));
    for (int k = 0; k < kWanderTrials; ++k) {
      // (struck softer and harder too: a piece's keys come at every velocity)
      const HeldTrial t = holdNote(inst, m, a4, c, std::clamp(mid + 0.15 * (k % 3 - 1), 0.05, 1.0), 2 + k, 1.0);
      broke += t.kind == Calibration::kHeldRegister || t.kind == Calibration::kHeldOff ||
               (deaf && t.kind == Calibration::kHeldOk && std::fabs(t.mid) > kDeafC);
    }
    return broke;
  };
  tDamp = first.damp[m];
  int bestBroke = kWanderTrials > 0 ? wanders(first) : 0;
  if (dbg) std::fprintf(stderr, "  %d the first settings: %d of %d wandering players break\n", m, bestBroke, kWanderTrials);
  if (first.ok[m] && bestBroke == 0) {  // (holds for them all: as learned)
    tDamp = 1;
    return;
  }
  Calibration best;
  copyNote(first, &best, m);
  // (Where the four leave a note broken by a wandering player, x2.0 and x0.65 too (PJ_CALDAMPMORE,
  // 1; 0 as before), 2026-12-03: in -play among their neighbours the tenor's C5 -37 -> +2 c (x2.0,
  // its low octave gone), the oboe's B5 +25 -> -1 at v64, the shehnai's F#4 +31/-107 -> 0, the
  // shawm's D#4 -26/-33 -> +1 (at v110 -2 -> -16), the soprano's C6 from an octave's state (-98)
  // to +30; no other reed note moves.)
  static const bool kMore = knob("PJ_CALDAMPMORE", 1) > 0;
  for (double damp : {1.0, 1.25, 1.5, 0.8, 2.0, 0.65}) {
    if ((damp == 2.0 || damp == 0.65) && !(kMore && bestBroke > 0)) break;
    if (damp != 1 && !inst.reed()) break;  // (a flute, a duct: learned again once)
    tDamp = damp;
    copyNote(Calibration(), cal, m);
    calibrateNoteOnce(inst, m, a4, cal, true);
    const int broke = cal->ok[m] && kWanderTrials > 0 ? wanders(*cal) : kWanderTrials;
    if (dbg)
      std::fprintf(stderr, "  %d learned again from held settings, the lips' damping x%.2f: %s (%+.0f c), %d of %d wandering players break\n", m, damp,
                   cal->ok[m] ? "holds" : "none holds", cal->cents[m], broke, kWanderTrials);
    if (!cal->ok[m]) continue;
    const bool better = broke < bestBroke || (broke == bestBroke && (!best.ok[m] || std::fabs(cal->cents[m]) < std::fabs(best.cents[m])));
    if (better) {
      copyNote(*cal, &best, m);
      bestBroke = broke;
    }
    if (bestBroke == 0 && best.ok[m] && std::fabs(best.cents[m]) <= 10) break;
  }
  tDamp = 1;
  copyNote(best, cal, m);
}

// (PJ_CALSCAN=M: a debugging map of note M held by both players over the lips, the breath and,
// on a reed, the lips' damping: where it holds, and how far off; printed, then learned as ever)
static void scanHeld(const Instrument& inst, int m, double a4) {
  double cmin, cmax;
  coverRange(inst, m, &cmin, &cmax);
  const bool reed = inst.reed();
  const bool lips = inst.kind == Kind::kFlute || inst.kind == Kind::kEndBlown;
  for (double damp : reed ? std::vector<double>{0.8, 1.0, 1.25, 1.5, 2.0} : lips ? std::vector<double>{0.7, 0.8, 0.9, 1.0, 1.1, 1.2, 1.35} : std::vector<double>{1.0}) {
    // (a flute: the jet's length instead)
    const double jet = lips ? damp : 1.0;
    if (lips) damp = 1;
    tDamp = damp;
    for (double press : {0.6, 0.7, 0.8, 0.85, 0.9, 1.0, 1.1, 1.15, 1.25, 1.35, 1.45, 1.7}) {
      std::fprintf(stderr, "  scan %d damp %.2f jet %.2f press %.2f:", m, damp, jet, press);
      for (int k = 0; k < 9; ++k) {
        const double cv = std::exp(std::log(cmin) + (k + 0.5) / 9 * (std::log(cmax) - std::log(cmin)));
        const double c = tryNote(inst, m, cv, press, a4, 0.5, jet, nullptr, 150);
        if (std::isnan(c)) { std::fprintf(stderr, "  %4.2f: -   ", cv); continue; }
        Calibration t;
        t.cover[m] = t.coverLo[m] = t.coverHi[m] = cv;
        t.press[m] = press;
        t.damp[m] = damp;
        t.jet[m] = jet;
        t.dynLo[m] = 0.5;
        int holds = 0;
        for (unsigned seed : {0u, 1u}) holds += holdNote(inst, m, a4, t, 0.5, seed).kind == Calibration::kHeldOk;
        std::fprintf(stderr, "  %4.2f:%+4.0f%s", cv, c, holds == 2 ? "H" : holds ? "h" : "x");
      }
      std::fprintf(stderr, "\n");
    }
  }
  tDamp = 1;
}

// The breath line (PJ_CAL_BREATHLINE, per instrument as PJ_CAL_BREATHLINE_TUBA: on for the tuba, 2026-12-06; 0
// elsewhere, as before). Each brass note alone takes the breath that tunes it best, and neighbours land a rung or two
// apart on the ladder (x0.7 against x1.45: ~9 dB at one key, the tuba's A2 -> Bb2, before its bore's refit F#2 ->
// G2), where a player's breath follows the register and the lips tune. So over the register, among each note's
// settings in tune (within 15 c) with their costs (score and slurs' miss, calibrateLipNote), the path is taken that
// costs least with a step of breath between neighbours costing the knob's value x |ln ratio| (cents' worth), and a
// note whose pick changes is learned again on it (its walk and held check as ever; kept as it was if it then fails).
static double breathLineWeight(const Instrument& inst) {
  // (20 for the tuba: 10 left Bb2 x0.7 against C3 x1.2, 40 moved E4 and F4 off theirs, -14 c)
  return inst.lip() ? lipContactKnob(inst.name, "PJ_CAL_BREATHLINE", std::strcmp(inst.name, "tuba") == 0 ? 20 : 0, false) : 0;
}

static void breathLine(const Instrument& inst, double a4, int lo, int hi, Calibration* cal,
                       std::vector<BreathCand> (*breath)[128]) {
  const double w = breathLineWeight(inst);
  if (w <= 0) return;
  const bool dbg = std::getenv("PJ_CALDEBUG") != nullptr;
  std::vector<std::pair<int, BreathCand>> redo;
  for (int a = lo; a <= hi;) {
    if ((*breath)[a].empty()) { ++a; continue; }
    int b = a;
    while (b + 1 <= hi && !(*breath)[b + 1].empty()) ++b;
    // (a run of notes with candidates: a..b)
    std::vector<std::vector<double>> cost(b - a + 1);
    std::vector<std::vector<int>> from(b - a + 1);
    for (int m = a; m <= b; ++m) {
      const auto& cs = (*breath)[m];
      cost[m - a].assign(cs.size(), 1e18);
      from[m - a].assign(cs.size(), -1);
      for (size_t i = 0; i < cs.size(); ++i) {
        if (m == a) { cost[0][i] = cs[i].cost; continue; }
        const auto& ps = (*breath)[m - 1];
        for (size_t j = 0; j < ps.size(); ++j) {
          const double c = cost[m - a - 1][j] + cs[i].cost + w * std::fabs(std::log(cs[i].press / ps[j].press));
          if (c < cost[m - a][i]) { cost[m - a][i] = c; from[m - a][i] = int(j); }
        }
      }
    }
    int k = int(std::min_element(cost[b - a].begin(), cost[b - a].end()) - cost[b - a].begin());
    for (int m = b; m >= a; --m) {
      const BreathCand& c = (*breath)[m][k];
      if (cal->ok[m] && (c.press != cal->press[m] || c.fing != cal->fingering[m])) redo.push_back({m, c});
      if (dbg) std::fprintf(stderr, "  %d breath line: x%.2f fingering %d (was x%.2f, %d)\n", m, c.press, c.fing, cal->press[m], cal->fingering[m]);
      k = from[m - a][k];
    }
    a = b + 1;
  }
  // Each note of a list learned again on its breath and fingering; `keep` says whether the new settings stay.
  auto relearn = [&](const std::vector<std::pair<int, BreathCand>>& list, const char* what,
                     bool (*keep)(const Calibration& was, const Calibration& now, int m)) {
    std::atomic<size_t> next{0};
    const int nThreads = std::max(1, std::min(int(std::thread::hardware_concurrency()), int(list.size())));
    std::vector<std::thread> pool;
    for (int t = 0; t < nThreads; ++t)
      pool.emplace_back([&] {
        Flute::glassSilent = true;
        learningBare() = true;  // (the calibration learns the bare instrument: src/learningbare.h)
        for (size_t i; (i = next.fetch_add(1)) < list.size();) {
          [[maybe_unused]] SeedAuditScope trial;
          const int m = list[i].first;
          Calibration was;
          copyNote(*cal, &was, m);
          tForcePress = list[i].second.press;
          tForceFing = list[i].second.fing;
          copyNote(Calibration(), cal, m);
          calibrateNote(inst, m, a4, cal);
          tForcePress = 0;
          tForceFing = -1;
          const bool kept = cal->ok[m] && keep(was, *cal, m);
          if (!kept) copyNote(was, cal, m);
          if (dbg) std::fprintf(stderr, "  %d %s: learned again at x%.2f: %s\n", m, what, list[i].second.press, kept ? "kept" : "as it was");
        }
      });
    for (std::thread& th : pool) th.join();
  };
  relearn(redo, "breath line", [](const Calibration&, const Calibration&, int) { return true; });
  // (The soft reach, after the line: a note whose softest dynamics is still 0.3 or more, where it has a setting in
  // tune at a stronger breath, is learned again on the best such (the strongest took C2's alternate valves) and kept if it reaches 0.15 softer: a player
  // blows a low note harder for it to speak soft. The tuba's E1 on 2-3-4: at x1.2 silent under 0.35, at x1.45 to
  // 0, +1 c with its 4th slide pulled 120 mm. PJ_CAL_SOFTREACH=0: not.)
  std::vector<std::pair<int, BreathCand>> soft;
  if (knob("PJ_CAL_SOFTREACH", 1) > 0)
    for (int m = lo; m <= hi; ++m) {
      if (!cal->ok[m] || cal->dynLo[m] < 0.3) continue;
      const BreathCand* best = nullptr;
      for (const BreathCand& c : (*breath)[m])
        if (c.press > cal->press[m] * 1.05 && (!best || c.cost < best->cost)) best = &c;
      if (best) soft.push_back({m, *best});
    }
  relearn(soft, "soft reach", [](const Calibration& was, const Calibration& now, int m) { return now.dynLo[m] <= was.dynLo[m] - 0.15; });
}

static Calibration learn(const Instrument& inst, double a4, int lo, int hi) {
  if (const char* e = std::getenv("PJ_CALSCAN")) scanHeld(inst, std::atoi(e), a4);
  Calibration cal;
  std::vector<BreathCand> breath[128];  // (each note's settings in tune, for the breath line)
  const bool line = breathLineWeight(inst) > 0;
  // Notes are independent: learn them in parallel.
  std::atomic<int> next{lo};
  // (PJ_THREADS: no more workers than that, as -play's pool)
  int cores = int(std::thread::hardware_concurrency());
  if (const char* e = std::getenv("PJ_THREADS"))
    if (std::atoi(e) > 0) cores = std::min(cores, std::atoi(e));
  const int nThreads = std::max(1, std::min(cores, hi - lo + 1));
  std::vector<std::thread> pool;
  for (int t = 0; t < nThreads; ++t)
    pool.emplace_back([&] {
      Flute::glassSilent = true;
      learningBare() = true;  // (the calibration learns the bare instrument: src/learningbare.h)
      for (int m; (m = next.fetch_add(1)) <= hi;) {
        [[maybe_unused]] SeedAuditScope trial;  // (the seed audit: each note's trials apart from the rest; nothing otherwise)
        tBreathOut = line ? &breath[m] : nullptr;
        calibrateNote(inst, m, a4, &cal);
        tBreathOut = nullptr;
      }
    });
  for (std::thread& th : pool) th.join();
  breathLine(inst, a4, lo, hi, &cal, &breath);
  return cal;
}

static void logCalibration(const Instrument& inst, const Calibration& cal, FILE* log, int lo, int hi) {
  for (int m = lo; m <= hi; ++m) {
    if (!cal.ok[m] && cal.held[m] != Calibration::kHeldNone && cal.held[m] != Calibration::kHeldOk) {
      // (found, but not holding when played: never listed as in tune; the settings it keeps)
      const int h = cal.held[m];
      std::fprintf(log, "calibrate: MIDI %d does not sound %s when held: %s", m,
                   h == Calibration::kHeldOff ? "in tune" : "in its register",
                   h == Calibration::kHeldSilent ? "silent" : h == Calibration::kHeldUnclear ? "unclear (no steady period)"
                   : h == Calibration::kHeldRegister ? "another register" : "another state");
      if (h == Calibration::kHeldRegister || h == Calibration::kHeldOff) std::fprintf(log, " (%+.0f c)", cal.heldCents[m]);
      std::fprintf(log, " at %.2f s, dynamics %.2f; played with %s x%.2f, pressure x%.2f (learned %+.0f c)\n", cal.heldAt[m],
                   cal.heldDyn[m], inst.reed() || inst.lip() ? "lips" : inst.kind == Kind::kDuct ? "breath" : "uncovered width",
                   cal.cover[m], cal.press[m], cal.cents[m]);
      continue;
    }
    if (!cal.ok[m]) {
      std::fprintf(log, "calibrate: MIDI %d does not sound in its register\n", m);
      continue;
    }
    if (inst.kind != Kind::kFlute && inst.kind != Kind::kEndBlown) {
      char fing[64] = "";
      if (inst.lip())
        if (const NoteInfo* ni = noteInfo(inst, m, cal.fingering[m]))
          std::snprintf(fing, sizeof fing, "; valves %s partial %d%s", ni->holes, ni->harmonic,
                        cal.fingering[m] ? " (alternate)" : "");
      std::fprintf(log, "calibrate: MIDI %d %s x%.2f, pressure x%.2f, %+.0f cents; softest dynamics %.2f; "
                   "%s soft x%.2f, loud x%.2f; loudest dynamics %.2f%s", m, inst.reed() || inst.lip() ? "lips" : "breath", cal.cover[m],
                   cal.press[m], cal.cents[m], cal.dynLo[m], inst.reed() || inst.lip() ? "lips" : "breath",
                   cal.coverLo[m], cal.coverHi[m], cal.dynHi[m], fing);
      if (cal.damp[m] != 1) std::fprintf(log, "; the lips damping the reed x%.2f", cal.damp[m]);
      std::fprintf(log, "\n");
      continue;
    }
    const double f = noteFrequency(m - inst.transpose);
    const double t = std::clamp(std::log(f / 261.6) / std::log(1760 / 261.6), 0.0, 1.2);
    const double mm = (6.0 - 2.5 * t) * inst.emb;
    std::fprintf(log, "calibrate: MIDI %d uncovered %.1f mm, pressure x%.2f, %+.0f cents; "
                 "jet x%.2f; softest dynamics %.2f; uncovered soft %.1f, loud %.1f mm%s\n", m,
                 mm * cal.cover[m], cal.press[m], cal.cents[m], cal.jet[m], cal.dynLo[m],
                 mm * cal.coverLo[m], mm * cal.coverHi[m],
                 cal.press[m] > 1.3 ? " (breath outside a player's range)" : "");
  }
}

// A calibration depends only on this binary and the PJ_* knobs: keep it in
// ~/.cache/pajupilli keyed on both, so live startup and make test skip the ~1 s
// of learning. PJ_NOCALCACHE=1 bypasses it.
static std::string cachePath(const Instrument& inst, double a4, int lo, int hi) {
  const char* home = std::getenv("HOME");
  struct stat st;
  if (knob("PJ_NOCALCACHE", 0) != 0 || !home || stat("/proc/self/exe", &st) != 0) return "";
  uint64_t h = 1469598103934665603ull;  // FNV-1a
  auto mix = [&h](const void* d, size_t n) {
    for (size_t i = 0; i < n; ++i) h = (h ^ static_cast<const unsigned char*>(d)[i]) * 1099511628211ull;
  };
  mix(binaryIdentity().data(), binaryIdentity().size());
  std::vector<std::string> env;
  for (char** e = environ; *e; ++e)
    if (std::strncmp(*e, "PJ_", 3) == 0) {
      // (not the settings that do not touch a calibration: the threads, how much of a file plays)
      bool skip = false;
      // (nor a slur's trial gesture, tools/slurs.py: the practice plays the calibrated instrument)
      // (nor an attack's, nor what else the practice sets: the calibration plays plain starts on
      // a steady player whatever these say; nor a tongued interval's: the calibration plays its
      // notes alone)
      for (const char* k : {"PJ_THREADS=", "PJ_VOICE_THREADS=", "PJ_PLAY_UNTIL=", "PJ_PLAY_TICK=", "PJ_PLAY_LEAD=", "PJ_SLURTRY",
                            "PJ_ATTACKTRY", "PJ_ATTACKS=", "PJ_SLURS=", "PJ_SLURSPEED=", "PJ_WANDER=", "PJ_PRACTICE_BIN=",
                            "PJ_TONETRY", "PJ_TONES=", "PJ_RETONGUE=", "PJ_SEQ_SEED=", "PJ_CALSCAN=", "PJ_REEDPROBE=", "PJ_SAX_WALL",
                            // (nor a reed's tonguing in a line: its "du", the double tongue's "ku", the director's runs)
                            "PJ_REED_DU", "PJ_REED_KU_", "PJ_REED_GU_", "PJ_BSN_KU_", "PJ_BSN_TURU=", "PJ_REED_DOUBLE", "PJ_REED_LINE_TU=",
                            "PJ_REED_TONGUE_TRACE=", "PJ_REED_KIN=",
                            // (nor how the orchestra hit is scored: its players are calibrated one by one)
                            "PJ_HIT_",
                            // (nor how an orchestra tunes: src/tuneup.cc)
                            "PJ_TUNEUP_",
                            // (nor how a file ends, nor what the brass section's seats are given to play: src/brasssect.cc; each
                            // such setting learned the trumpet and the trombone anew, the same to the byte, 14 min a time on one core)
                            "PJ_PLAY_TAIL=", "PJ_PLAY_RINGOUT=", "PJ_BRASS_ONLY=", "PJ_BRASS_SHOW=", "PJ_BRASS_OCTAVE=", "PJ_BRASS_MODE=",
                            "PJ_BRASS_FALL", "PJ_BRASS_RIP=", "PJ_BRASS_UNDER_", "PJ_SHOUT_DRUMS_",
                            // (nor how the seats are levelled and how hard they blow a key, nor the file player's volume lines)
                            "PJ_BRASS_GAIN=", "PJ_BRASS_KEYROWS=", "PJ_BRASS_SEATVEL=", "PJ_BRASS_VELDYN=", "PJ_LINES="})
        skip |= std::strncmp(*e, k, std::strlen(k)) == 0;
      if (!skip) env.emplace_back(*e);
    }
  std::sort(env.begin(), env.end());
  for (const std::string& e : env) mix(e.data(), e.size() + 1);
  mix(inst.name, std::strlen(inst.name) + 1);
  if (inst.plainLips && brassSteady()) mix("plain", 6);  // (a section's seat: HEAD's lips, lipcontact.h)
  // (and while a brass ff form is on: the seat plays without it, lipcontact.h brassFF, and learns its own; on the
  // solo trumpet's, the pop section had its key against a lone trumpet +0.7 dB and its velocity 40 -> 127 18.5 dB)
  if (inst.plainLips && brassFFByName(inst.name)) mix("plain-ff", 9);
  mix(&a4, sizeof a4);
  if (tunedToMaqam()) mix(keyTuning().cents, sizeof keyTuning().cents);
  mix(&lo, sizeof lo);
  mix(&hi, sizeof hi);
  const std::string cache = std::string(home) + "/.cache", dir = cache + "/pajupilli";
  mkdir(cache.c_str(), 0755);
  mkdir(dir.c_str(), 0755);
  char name[40];
  std::snprintf(name, sizeof name, "/cal-%016llx.bin", static_cast<unsigned long long>(h));
  return dir + name;
}

Calibration calibrate(const Instrument& inst, double a4, FILE* log, int lo, int hi) {
  if (lo < 0) lo = inst.lo + inst.transpose;
  if (hi < 0) hi = inst.hi + inst.transpose;
  if (inst.oneVoice()) {  // strings (tines, bars) are tuned by their lengths: nothing to find
    Calibration cal;
    for (int m = lo; m <= hi; ++m) cal.ok[m] = true;
    return cal;
  }
  if (inst.circuit()) {  // a circuit tunes itself (its autotune, src/lead.cc)
    Calibration cal;
    for (int m = lo; m <= hi; ++m) cal.ok[m] = true;
    if (log) std::fprintf(log, "calibrate: the %s tunes itself at power-on (autotune)\n", inst.name);
    return cal;
  }
  // (a blown one in a maqam: learned in equal temperament, its length tunes it: src/maqam.h, Voice)
  struct Plain {
    const bool was = keyTuning().on;
    explicit Plain(bool off) { if (off) keyTuning().on = false; }
    ~Plain() { keyTuning().on = was; }
  } plain(inst.droneLo < 0);
  const std::string path = cachePath(inst, a4, lo, hi);
  Calibration cal;
  bool cached = false;
  if (!path.empty())
    if (FILE* f = std::fopen(path.c_str(), "rb")) {
      cached = std::fread(&cal, sizeof cal, 1, f) == 1;
      std::fclose(f);
    }
  if (!cached) {
    practisedAttacks(false);  // (src/slurs.h: plain starts)
    cal = learn(inst, a4, lo, hi);
    practisedAttacks(true);
    if (!path.empty()) {
      const std::string tmp = path + ".tmp" + std::to_string(getpid());
      if (FILE* f = std::fopen(tmp.c_str(), "wb")) {
        const bool ok = std::fwrite(&cal, sizeof cal, 1, f) == 1;
        std::fclose(f);
        if (ok) std::rename(tmp.c_str(), path.c_str());
        else std::remove(tmp.c_str());
      }
    }
  }
  if (log) {
    logCalibration(inst, cal, log, lo, hi);
  } else {
    // (played without -cal: the notes that are not ok said once, on stderr, not played without a word)
    std::string bad;
    for (int m = lo; m <= hi; ++m)
      if (!cal.ok[m]) bad += " " + std::to_string(m) + (cal.held[m] == Calibration::kHeldNone ? "" : "*");
    static std::mutex mu;
    static std::vector<std::string> said;
    std::lock_guard<std::mutex> g(mu);
    const std::string key = std::string(inst.name) + ":" + bad;
    if (!bad.empty() && std::find(said.begin(), said.end(), key) == said.end()) {
      said.push_back(key);
      std::fprintf(stderr, "calibrate: %s: MIDI%s not in tune or register (*: found, but does not hold; -inst %s -cal says why)\n",
                   inst.name, bad.c_str(), inst.name);
    }
  }
  return cal;
}

}  // namespace pajupilli
