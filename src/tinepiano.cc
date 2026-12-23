#include "tinepiano.h"
#include "heard.h"
#include "director.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <mutex>
#include <string>

#include "knob.h"
#include "rng.h"
#include "vmath.h"
#include "maqam.h"
#include "plate.h"  // (loadBuildCache)

namespace pajupilli {

bool tinepiano(const Instrument& inst) { return std::strcmp(inst.name, "electric-piano-1") == 0; }

int& tinePianoOut() {
  static int out = -1;
  return out;
}

int tinePianoOutNamed(const std::string& w) {
  static const char* const kNames[] = {"preamp", "suitcase", "di", "combo", "leslie"};
  for (int i = 0; i < 5; ++i)
    if (w == kNames[i]) return i;
  return -1;
}

namespace {

// Piecewise linear through (midi, value) points.
double through(const double (*pts)[2], int n, double key) {
  if (key <= pts[0][0]) return pts[0][1];
  for (int i = 1; i < n; ++i)
    if (key <= pts[i][0]) return pts[i - 1][1] + (key - pts[i - 1][0]) / (pts[i][0] - pts[i - 1][0]) * (pts[i][1] - pts[i - 1][1]);
  return pts[n - 1][1];
}

// The tine lengths (mm): the factory's cutting sheet for the 73's keys E1 .. E7 (research/tinepiano.md
// 3.2; its two misprints, keys 33 and 48-50, smoothed), the 88's A0 .. D#1 on E1's tine, F7 .. C8
// from the manual's chart less its 1 mm offset.
const double kLen73[73] = {156.4, 152.4, 148.4, 143.7, 140.5, 135.7, 131.4, 128.6, 125.8, 121.4, 117.9, 113.1,
                           110.7, 108.3, 105.2, 103.2, 100.8, 98.4,  95.2,  92.9,  89.7,  87.3,  84.9,  81.8,
                           79.8,  77.8,  76.2,  74.6,  71.4,  70.2,  67.9,  66.3,  64.9,  63.5,  61.9,  59.9,
                           57.9,  56.4,  54.0,  53.2,  52.0,  50.8,  50.0,  48.4,  46.4,  45.2,  44.1,  43.0,
                           42.0,  41.2,  40.5,  39.7,  38.1,  37.3,  36.1,  34.9,  34.1,  34.1,  32.9,  32.1,
                           31.0,  29.8,  29.4,  28.6,  27.8,  27.0,  27.0,  25.8,  25.0,  24.6,  24.2,  23.8,
                           23.0};
const double kLenTop[8] = {21.3, 20.6, 20.1, 19.3, 18.6, 18.3, 17.6, 17.0};  // F7 .. C8

double tineLength(int midi) {
  if (midi < 28) return 156.4;
  if (midi <= 100) return kLen73[midi - 28];
  return kLenTop[std::min(midi, 108) - 101];
}

// The swaged tine's mode ratios with its spring (3.3), the spring's mass (g).
const double kF2[][2] = {{21, 9.2}, {24, 7.9}, {28, 6.74}, {36, 6.79}, {40, 7.05}, {48, 7.01}, {60, 7.01}, {64, 7.40},
                         {72, 7.69}, {76, 7.92}, {84, 7.02}, {88, 6.94}, {96, 6.17}, {100, 5.81}};
const double kF3[][2] = {{21, 28}, {24, 24}, {28, 19.5}, {36, 19.6}, {40, 20.5}, {48, 20.1}, {60, 19.1}, {64, 19.6},
                         {72, 18.8}, {76, 19.0}, {84, 17.6}, {88, 19.4}, {96, 20.2}, {100, 19.2}};
const double kSpring[][2] = {{21, 1.3}, {24, 0.75}, {28, 0.27}, {36, 0.24}, {40, 0.30}, {48, 0.24}, {60, 0.18}, {64, 0.23},
                             {72, 0.26}, {76, 0.33}, {84, 0.28}, {88, 0.35}, {96, 0.38}, {100, 0.31}};
// The fundamental's Q (Shear; log-frequency interpolation; 4.2), and its T60 at most 30 s.
const double kQ[][2] = {{39, 949}, {51, 731}, {61, 1300}, {75, 2175}, {87, 1761}, {100, 1500}};
// The strike point as a share of the tine's length (3.6).
const double kStrike[][2] = {{21, 0.375}, {28, 0.375}, {40, 0.45}, {48, 0.49}, {60, 0.54}, {72, 0.565}, {84, 0.495},
                             {96, 0.33}, {100, 0.23}, {108, 0.2}};
// The factory's stretch (cents, 3.4).
const double kStretch[][2] = {{21, -20}, {34, -7}, {35, -6}, {36, -6}, {37, -5}, {39, -5}, {40, -4}, {44, -4}, {45, -3},
                              {53, -3}, {54, -2.5}, {55, -2.5}, {56, -2}, {62, -2}, {63, -1.5}, {64, -1}, {68, -1},
                              {69, 0}, {74, 0}, {75, 1}, {80, 1}, {81, 2}, {84, 2}, {85, 3}, {87, 3}, {88, 4}, {89, 4},
                              {90, 5}, {91, 5}, {92, 6}, {93, 6}, {100, 13}, {101, 15}, {108, 30}};
// The tonebar's own frequency (Muenster & Pfeifle's Mark I, 3.5).
const double kBar[][2] = {{39, 51}, {46, 69}, {53, 79}, {60, 105}, {67, 138}, {74, 183}, {81, 140}, {88, 145}, {95, 222}};
// The damper's release (T60 of a damped note, s): the bass's long tine rings through the felt.
const double kRelease[][2] = {{21, 0.4}, {40, 0.3}, {60, 0.15}, {84, 0.08}, {108, 0.06}};

// The uniform cantilever's modes, normalised to 1 at the tip.
const double kBeta[3] = {1.87510, 4.69409, 7.85476}, kSigma[3] = {0.734096, 1.018467, 0.999224};
double shape(int n, double xi) {
  const double b = kBeta[n] * xi, s = kSigma[n];
  const double v = std::cosh(b) - std::cos(b) - s * (std::sinh(b) - std::sin(b));
  const double bt = kBeta[n];
  const double tip = std::cosh(bt) - std::cos(bt) - s * (std::sinh(bt) - std::sin(bt));
  return v / tip;
}

// The hammer's tip by zone (3.7): Young's modulus (MPa) of its neoprene, or the wrapped maple core.
double tipE(int midi) {
  if (midi <= 50) return 1.1;   // Shore 30, A0 .. D3
  if (midi <= 60) return 2.5;   // Shore 50
  if (midi <= 70) return 5.5;   // Shore 70
  if (midi <= 82) return 21;    // Shore 90
  if (midi == 83) return 55;    // transition to wood core
  return 120;                   // maple under shrink tubing (C6 .. C8)
}

double urand(Rng& h) { return h.sym(); }  // -1 .. 1

// The key's speed law: velocity -> the hammer's speed, PJ_TINEPIANO_VMAX x (velocity / 127)^1.3
// (PJ_TINEPIANO_VELEXP); not under tineFloor(), which the player and the strike line's regulation hold it to. Under velocity 64 (PJ_TINEPIANO_KNEE) steeper,
// (velocity / 64)^1.85 (PJ_TINEPIANO_SOFTEXP), with the neoprene's contact (alpha 1.5): its soft
// blows no longer cancel themselves, and the soft end keeps the General MIDI curve it had (velocity
// 16 30 dB under 127). PJ_TINEPIANO_SOFTEVEN=0: the felt's alpha 2.8, one law, the strike line not
// regulated for the soft end (as before 2026-12-05).
bool tineSoftEven() {
  static const bool on = knob("PJ_TINEPIANO_SOFTEVEN", 1) > 0;
  return on;
}

// The slowest blow (m/s): 0.03 as before; 0.02 with the soft law (velocities 1 .. 9: about where
// velocity 8 played before, 41 dB under 127; the hammer's flight up to the tine is the key's, src/tinepiano.cc strike).
double tineFloor() {
  static const double f = knob("PJ_TINEPIANO_FLOOR", tineSoftEven() ? 0.02 : 0.03);
  return f;
}

double tineSpeed(int velocity) {
  static const double kVmax = knob("PJ_TINEPIANO_VMAX", 1.6), kExp = knob("PJ_TINEPIANO_VELEXP", 1.3);
  static const double kKnee = knob("PJ_TINEPIANO_KNEE", 64);
  static const double kSoft = knob("PJ_TINEPIANO_SOFTEXP", tineSoftEven() ? 1.85 : kExp);
  const double v = std::clamp(velocity, 1, 127);
  double s = kVmax * fastPow(std::max(v, kKnee) / 127.0, kExp);
  if (v < kKnee) s *= fastPow(v / kKnee, kSoft);
  return s;
}

// The tonebar's frequency in the bottom octaves and the way it is driven (PJ_TINEPIANO_BAR, 0: as first built, the owner's
// choice of 2026-12-20: "the bass notes were more interesting"; 1: a bar under its tine and against it, as measured bars move, 1 .. 3 dB
// less in the lowest octave: the key row is the choice's).
bool barNew() {
  static const bool on = knob("PJ_TINEPIANO_BAR", 0) > 0;
  return on;
}

void setRot(double w, double sigma, double dt, double& c, double& s, double& d) {
  c = std::cos(w * dt), s = std::sin(w * dt), d = std::exp(-sigma * dt);
}

// RBJ biquads.
void rbj(double* b, double* a, int type, double f, double q, double gainDb, double fs) {
  const double w = 2 * M_PI * f / fs, cw = std::cos(w), sw = std::sin(w), al = sw / (2 * q);
  const double A = fastPow(10, gainDb / 40);
  double b0, b1, b2, a0, a1, a2;
  if (type == 0) {  // low-pass
    b0 = (1 - cw) / 2, b1 = 1 - cw, b2 = (1 - cw) / 2, a0 = 1 + al, a1 = -2 * cw, a2 = 1 - al;
  } else if (type == 1) {  // high-pass
    b0 = (1 + cw) / 2, b1 = -(1 + cw), b2 = (1 + cw) / 2, a0 = 1 + al, a1 = -2 * cw, a2 = 1 - al;
  } else {  // peak
    b0 = 1 + al * A, b1 = -2 * cw, b2 = 1 - al * A, a0 = 1 + al / A, a1 = -2 * cw, a2 = 1 - al / A;
  }
  b[0] = b0 / a0, b[1] = b1 / a0, b[2] = b2 / a0, a[0] = a1 / a0, a[1] = a2 / a0;
}

constexpr int kSub = 8;              // contact substeps per sample
constexpr double kRhoA = 7850 * M_PI * 0.762e-3 * 0.762e-3;  // the swaged tine's 1.524 mm: kg/m

}  // namespace

TinePianoModel::TinePianoModel(const Instrument& inst) : Tube(inst), dt_(1.0 / inst.fs) {
  static const double kWear = knob("PJ_TINEPIANO_WEAR", 1.0);     // the keys' scatter (0: all as the tables)
  static const double kGap = knob("PJ_TINEPIANO_GAP", 1.0);       // x every gap (smaller: more bark, louder)
  static const double kDelta = knob("PJ_TINEPIANO_VOICING", 1.0); // x the offset over the pole's edge (smaller: bell / overtones)
  static const double kP = knob("PJ_TINEPIANO_P", 1.25);          // the bell's exponent
  static const double kBarQ = knob("PJ_TINEPIANO_BAR_Q", 40);
  static const double kSideDb = knob("PJ_TINEPIANO_SIDE_DB", -20);  // the sideways polarisation's share
  // What is recorded: the style's (see tinepiano.h), or the command line's (electric-piano-1:leslie);
  // PJ_TINEPIANO_OUT sets it over both; the older
  // PJ_TINEPIANO_SUITCASE=0 is the Stage straight in, =1 the Suitcase whole.
  {
    // (Jazz: the Suitcase's preamp direct; a small band or a ballad: the Leslies; rock, funk, blues:
    // the combo; else the preamp direct.)
    const int byStyle = tinePianoOut() >= 0 ? tinePianoOut() : jazzPiece() ? 0 : rotaryRoom() ? 4 : ampedPiece() ? 3 : 0;
    const double old = knob("PJ_TINEPIANO_SUITCASE", -1);
    const double said = knob("PJ_TINEPIANO_OUT", -1);  // (under 0: not set)
    if (said > 4) say(stderr, "PJ_TINEPIANO_OUT=%g: not an output (0 .. 4): the style's\n", said);
    const bool env = said >= 0 && said <= 4;
    out_ = env ? int(said) : old < 0 ? byStyle : old > 0 ? 1 : 2;
    static const char* const kNames[] = {"preamp", "suitcase", "di", "combo", "leslie"};
    if (knob("PJ_TINEPIANO_DEBUG", 0) > 0)
      say(stderr, "tinepiano: recorded as %s (%s)\n", kNames[out_], env ? "PJ_TINEPIANO_OUT" : old >= 0 ? "PJ_TINEPIANO_SUITCASE" : tinePianoOut() >= 0 ? "the command line" : "the style");
  }
  suitcase_ = out_ <= 1;
  if (out_ == 4) {
    // The two Leslies (src/rotary.h LesliePair), fed the Stage x8 (PJ_TINEPIANO_LESIN: the
    // Suitcase preamp's gain, a ff chord into the amps' knees), the two together as loud as one
    // (0.54).
    les_.setup(inst.fs, Stream::kRotaryTineFlaws, Stream::kRotaryTineParts);  // (the voice's own pair: seed)
    lesIn_ = knob("PJ_TINEPIANO_LESIN", 8.0);
  }
  {
    // (Refitted 2026-12-16 in -play, the part alone, BS.1770 integrated, the mean of Recordame (median velocity 46)
    // and Caravan2 (64): preamp 1.6/1.7, DI 2.9/3.1, combo 4.7/1.4, Leslies 3.1/6.2 dB under the Suitcase with the
    // old trims {-1.5, 0, 12.5, 13.0, -2.4}; the combo's and the Leslies' knees make theirs depend on the touch.)
    // Then +1.4 dB on every output, by ear (Recordame's Rhodes 6 dB over before in all, the owner's choice): after
    // the electronics, as src/levels_data.h's trim goes into the Leslies' and the combo's knees (+1.4 there: +0.5).
    static const double kTrimDb[5] = {1.6, 1.4, 16.9, 17.4, 3.6};
    trim_ = fastPow(10.0, kTrimDb[out_] / 20);
  }
  if (out_ == 3) {
    // The Stage's harp (0.65 H, 1.4 kOhm) through its 10 kOhm volume pot and a cable into the
    // combo's 1 MOhm; the DI blended 30 % (PJ_TINEPIANO_BLEND), lined up with the mic. The harp's
    // EMF scaled into the combo's volts (PJ_TINEPIANO_AMPIN: a fortissimo bass chord near its
    // stages' knees, a mezzo-forte line clean).
    GuitarAmp::Preset p = GuitarAmp::cleanCombo();
    p.name = "tine-combo";
    p.blend = knob("PJ_TINEPIANO_BLEND", 0.3);
    p.diAlign = true;
    p.hpOut = 10;
    amp_.reset(new GuitarAmp(inst.fs, p));
    amp_->connect({0.65, 1400, 100e-12, 10e3}, 400e-12);
    ampIn_ = knob("PJ_TINEPIANO_AMPIN", 2.0);
    ampOut_ = knob("PJ_TINEPIANO_AMPOUT", 1.0) / ampIn_;
  }
  const double fs = inst.fs;
  keys_.resize(kKeys);
  std::vector<double> xsOf(kKeys);  // (each key's strike point as built: the regulation's start)
  for (int k = 0; k < kKeys; ++k) {
    Key& K = keys_[k];
    const int midi = kLowest + k;
    Rng h(streamSeed(Stream::kTineWear, uint32_t(midi)));  // (each key its own wear, the same every time)
    const double wear = kWear;
    const double cents = through(kStretch, int(sizeof kStretch / sizeof kStretch[0]), midi) + wear * 2.0 * urand(h);
    const double f0 = tunedHz(midi) * std::exp2(cents / 1200);
    const double L = tineLength(midi) * 1e-3;
    const double ms = through(kSpring, 14, midi) * 1e-3;
    double xs = through(kStrike, 10, midi) + wear * 0.0015 / L * urand(h);
    xs = std::clamp(xs, 0.12, 0.8);
    xsOf[k] = xs;
    double Q;
    {  // (interpolated in log Q over the keys)
      double lq[6][2];
      for (int i = 0; i < 6; ++i) lq[i][0] = kQ[i][0], lq[i][1] = std::log(kQ[i][1]);
      Q = std::exp(through(lq, 6, midi));
    }
    Q *= 1 + 0.15 * wear * urand(h);
    Q = std::min(Q, 30 * M_PI * f0 / 6.91);  // (T60 at most 30 s)
    const double ratios[3] = {1, through(kF2, 14, midi), through(kF3, 14, midi)};
    // Modes 2 and 3: T60 30 .. 150 ms and 10 .. 50 ms, shortest in the bass.
    const double t = std::clamp((midi - 21) / 87.0, 0.0, 1.0);
    const double t60[3] = {6.91 * Q / (M_PI * f0), 0.03 + 0.12 * t, 0.01 + 0.04 * t};
    // (PJ_TINE_TOPBELL: the tuning spring sits near mode 2's node (~0.78 L), not at its tip
    // antinode; giving upper modes the full spring mass ms crushed C6-C7's 5.8-9x bell partial by
    // 8-11 dB. 0.15 ms for n >= 1 restores the top-octave bell ping while leaving mode 0 untouched;
    // 0: full ms on all modes, as before.)
    static const bool kTopBell = knob("PJ_TINE_TOPBELL", 1) > 0;
    K.nm = 0;
    for (int n = 0; n < 3; ++n) {
      const double f = f0 * ratios[n];
      if (f > 0.42 * fs || f > 19000) break;
      Mode& m = K.m[n];
      m.w = m.w0 = 2 * M_PI * f;
      m.sigma = 6.91 / t60[n];
      m.phiS = shape(n, xs);
      m.mass = kRhoA * L / 4 + (n == 0 || !kTopBell ? ms : 0.15 * ms);  // (tip-normalised: beam quarter + spring share)
      setRot(m.w, 6.91 / t60[n], dt_, m.c, m.s, m.d);
      setRot(m.w, 6.91 / t60[n], dt_ / kSub, m.cs, m.ss, m.ds);
      ++K.nm;
    }
    // The sideways polarisation: mode 1 a fraction of a Hz apart (0.02 .. 0.3 Hz).
    {
      Mode& s = K.side;
      const double split = 0.02 + 0.28 * (0.5 + 0.5 * urand(h));
      s.w = s.w0 = 2 * M_PI * (f0 + split);
      s.sigma = 6.91 / t60[0];
      s.phiS = K.m[0].phiS;
      s.mass = K.m[0].mass;
      setRot(s.w, 6.91 / t60[0], dt_, s.c, s.s, s.d);
      setRot(s.w, 6.91 / t60[0], dt_ / kSub, s.cs, s.ss, s.ds);
      K.sideShare = fastPow(10, kSideDb / 20) * (urand(h) > 0 ? 1 : -1) * (0.6 + 0.4 * std::fabs(urand(h)));
    }
    // The tonebar: its own mode, 10 .. 25 x the tine's mass, driven by the tine's root (the
    // inertial shear of mode 1: w^2 rhoA L sigma/beta per m of tip displacement). The force on the bar is toward where the
    // tine is (what holds a swinging tine pulls it back, and is pulled the other way), so that a bar under the note's
    // frequency goes against the tine, as a fork's other prong; so with PJ_TINEPIANO_BAR=1; by default it goes along with it, as heard and preferred.
    {
      Mode& b = K.bar;
      // (below the measured bars, Eb2's 51 Hz, the same share of the note, 0.66, with PJ_TINEPIANO_BAR=1; by default half an octave an octave,
      // which meets the tine's own fundamental at C1 and C#1 and leaves the bar of A0 over its note)
      const double fb = midi >= 39 ? through(kBar, 9, midi) : barNew() ? f0 * 51 / tunedHz(39) : 51 * std::exp2((midi - 39) / 24.0);
      b.w = b.w0 = 2 * M_PI * fb;
      b.sigma = M_PI * fb / kBarQ;
      b.mass = 15 * (kRhoA * L + ms);
      setRot(b.w, M_PI * fb / kBarQ, dt_, b.c, b.s, b.d);
      K.barDrive = K.m[0].w * K.m[0].w * kRhoA * L * kSigma[0] / kBeta[0];
    }
    // The pickup: the gap (horizontal, 1.6 mm bass and wood-tip zone, 0.8 mm middle), the bell's
    // width the gap + 1 mm, the tine's rest over the pole's edge (delta / w 0.8 where the factory
    // set "mostly fundamental", 0.45 elsewhere), each +- 0.15 mm (wear 1).
    const bool fund = midi < 43 || midi >= 85;
    K.gap = std::max(0.3e-3, (fund ? 1.6e-3 : 0.8e-3) * kGap + wear * 0.15e-3 * urand(h));
    K.w = K.gap + 1e-3;
    K.delta = std::max(0.0, (fund ? 0.8 : 0.45) * K.w * kDelta + wear * 0.15e-3 * urand(h));
    K.p = kP;
    K.sens = fastPow(10, wear * 1.5 * urand(h) / 20);  // the magnet's strength
    K.damp = 6.91 / through(kRelease, 5, midi);
    // The felt's push at rest: its leaf spring's force (PJ_TINEPIANO_FELT_N at the bass's full-width
    // arms, the stiffest, to a fifth of it at the treble's short narrow felts: research/tinepiano.md 3.8;
    // 0.03 N: Sonderbo's felt, 100 N/m, pressed some 0.3 mm)
    // against the tine's stiffness at its tip (mode 1's modal mass x w^2): ~0.2 mm at E1, microns at
    // the top. (The felt bears where the hammer does: its share at the tip by mode 1's shape there.)
    {
      static const double kFeltN = knob("PJ_TINEPIANO_FELT_N", 0.03);
      const double F = kFeltN * (0.2 + 0.8 * (1 - t));
      const Mode& m1 = K.m[0];
      K.felt = F * m1.phiS / (m1.mass * m1.w0 * m1.w0);
    }
    // The hammer: Hunt-Crossley, mass 11 g (research/tinepiano.md 3; 8 g also took away E3's hole, but
    // halved the 6.4 ms contact measured). Alpha 1.5 (since 2026-12-05, PJ_TINEPIANO_SOFTEVEN): a solid
    // neoprene edge on a round tine, Hertz's crossed cylinders; Sonderbo's piano-felt 2.8 before. Its
    // stiffness Sonderbo's k scaled by the tip's modulus, the same force at a mezzo-forte's 0.3 mm.
    static const double kAlpha = knob("PJ_TINEPIANO_ALPHA", tineSoftEven() ? 1.5 : 2.8), kC0 = knob("PJ_TINEPIANO_C0", 0.3e-3);
    K.alpha = kAlpha;
    K.k = 1.5e11 * tipE(midi) / 5.5 * std::pow(kC0, 2.8 - kAlpha);  // (the same force at a mezzo-forte's 0.3 mm)
    K.mu = 0.6;
    const double treble = std::clamp((midi - 72) / 12.0, 0.0, 1.0);
    K.M = knob("PJ_TINEPIANO_HAMMER_G", 11) * (1 - 0.82 * treble) * 1e-3;
  }
  // The action: each key's hammer speed scaled so that a blow at 1 m/s leaves its tine's tip
  // moving at PJ_TINEPIANO_TIP m/s (the TinePiano is built for an even touch: the same tip speed, so
  // an amplitude ~ 1 / f, the bass barking first; research/tinepiano.md 4.1): a test blow on each
  // key at rest.
  {
    static const double kTip = knob("PJ_TINEPIANO_TIP", 3.0);
    // A test blow at rest: the tine's mode-1 swing at its tip (m) after a hammer at v (m/s). With
    // `play` the hammer as in play after it: falling away (PJ_TINEPIANO_RETREAT), met again by a
    // tine that swings back faster, until it is past the escapement (6 mm) or 0.1 s.
    static const double kRetreat = knob("PJ_TINEPIANO_RETREAT", 1.0);
    auto blow = [this](const Key& K, double v, bool play = false) {
      Key T = K;
      T.awake = true;
      T.hammer = true, T.xh = -1e-4, T.vh = v;
      const double dts = dt_ / kSub;
      for (int i = 0; i < int((play ? 0.1 : 0.03) / dts) && T.hammer; ++i) {
        double ys = 0, vs = 0;
        for (int n = 0; n < T.nm; ++n) ys += T.m[n].phiS * T.m[n].re, vs -= T.m[n].phiS * T.m[n].w * T.m[n].im;
        const double c = T.xh - ys;
        if (c > 0) {
          const double F = std::max(0.0, T.k * fastPow(c, T.alpha) * (1 + T.mu * (T.vh - vs)));
          for (int n = 0; n < T.nm; ++n) T.m[n].im -= F * T.m[n].phiS / T.m[n].mass * dts / T.m[n].w;
          T.vh -= F / T.M * dts;
        } else if (T.vh < 0) {
          if (!play) T.hammer = false;
          T.vh = std::min(T.vh, -kRetreat);
          if (T.xh < -6e-3) T.hammer = false;
        }
        T.xh += T.vh * dts;
        for (int n = 0; n < T.nm; ++n) rotate(T.m[n], true);
      }
      return std::hypot(T.m[0].re, T.m[0].im);
    };
    // The strike line regulated, key by key, as a technician does (PJ_TINEPIANO_REGULATE; 0: as built,
    // before 2026-12-03). The hammer's contact lasts about the tine's period in the middle (6.4 ms
    // measured, research/tinepiano.md 2); where it outlasts it the returning tine gives back to the
    // hammer what it took, and a key went dead over half its dynamics (E3 at velocity 40 .. 80: the
    // tip 0.5 mm, its neighbours 1 .. 3.5; +15 dB at 90). Test blows at velocities 8 .. 127 and an
    // accent's 1.5 x (the player's speed law, the action calibrated at each try; the hammer as in play,
    // a second contact too): the tip must grow at each step by at least 0.4 of the speed's step in dB. The strike point moves by 0.005 of the tine's
    // length at a time, nearest first, at most 0.04 (the hammer line's play); none passing: the best.
    //
    // The soft end evened too (PJ_TINEPIANO_EVEN; 0: as before 2026-12-04). Where the contact outlasts
    // the period a soft blow's yield hangs on its phase: neighbours 10 .. 20 dB apart at velocity 8 .. 32
    // (C4's contact 5 .. 7 ms against its 3.8 ms period). The tine piano's hammer speed maps linearly to
    // the tine's swing (research/tinepiano.md 12.1, 4.6), the 1 m/s blow's swing the anchor: each key's
    // soft blows (velocity 8 .. 70) kept nearest that line, its worst one in dB, among the strike points
    // that still grow at every step (none: the best grower, as before). Every key tries every point
    // (0.005 apart, at most 0.04 off); the points kept for the process (one search per sample rate).
    static const double kRegulate = knob("PJ_TINEPIANO_REGULATE", 1.0);
    // PJ_TINEPIANO_ACTPLAY 1: the action's calibration blow with the hammer as in play (its fall, the returning tine's
    // second contact), not the bare first contact (0, the default: tried 2026-12-04 and heard as no change, 0.1 dB, the
    // strike line's regulation, which does score with the blow as in play, having moved those keys already). Its reason:
    // where the contact outlasts the period (from ~C6 up) the bare blow overstated what a key keeps,
    // and keys whose returning tine meets the hammer again came out up to 8 dB under their neighbours.
    static const bool kActPlay = knob("PJ_TINEPIANO_ACTPLAY", 0) > 0;
    static const int kActIter = std::clamp(int(knob("PJ_TINEPIANO_ACTITER", 6)), 0, 6);
    static const double kEven = knob("PJ_TINEPIANO_EVEN", tineSoftEven() ? 1.0 : 0.0);
    static const double kVmax = knob("PJ_TINEPIANO_VMAX", 1.6);
    static const int kVels[] = {8, 16, 30, 50, 70, 90, 110, 127};
    constexpr int nV = int(sizeof kVels / sizeof kVels[0]);
    static const int kSoft[] = {8, 12, 16, 24, 32, 40, 50, 60, 70};
    static const bool kDebug = knob("PJ_TINEPIANO_DEBUG", 0) > 0;
    static std::mutex cacheMu;
    static std::vector<double> cacheOff;
    static std::string cacheKey;  // (every input to the search, as on disk: a second tuning is not given the first's)
    std::vector<double> offs;
    const char* from = "searched";
    // (and on disk, ~/.cache/pajupilli/tinepiano-*.bin, keyed on this binary and every input to the
    // search: the soft end's search tries every point, ~1 s)
    std::string diskKey;
    if (kRegulate > 0) {
      BlobOut k;
      k.put(fs), k.put(kTip), k.put(kRetreat), k.put(int(kActPlay)), k.put(kActIter), k.put(kEven), k.put(kVmax), k.put(tineFloor());
      for (int v = 1; v <= 127; ++v) k.put(tineSpeed(v));
      for (int i = 0; i < kKeys; ++i) {
        const Key& K = keys_[i];
        k.put(K.nm), k.put(xsOf[i]), k.put(K.k), k.put(K.alpha), k.put(K.mu), k.put(K.M);
        for (int n = 0; n < K.nm; ++n) k.put(K.m[n].w), k.put(K.m[n].mass), k.put(K.m[n].cs), k.put(K.m[n].ss), k.put(K.m[n].ds);
      }
      diskKey = k.s;
      {
        std::lock_guard<std::mutex> lock(cacheMu);
        if (cacheKey == diskKey) offs = cacheOff, from = "this process's";
      }
      std::string blob;
      if (offs.empty() && loadBuildCache("tinepiano", diskKey, &blob)) {
        BlobIn in{blob};
        std::vector<double> got;
        in.get(got);
        if (in.ok && int(got.size()) == kKeys) offs = got, from = "the disk's";
      }
    }
    const bool search = offs.empty();
    if (kDebug && kRegulate > 0) say(stderr, "tinepiano: the strike line's regulation: %s\n", from);
    if (search) offs.assign(kKeys, 0.0);
    for (int k = 0; k < kKeys; ++k) {
      Key& K = keys_[k];
      const double f0 = K.m[0].w / (2 * M_PI);
      // (below C3 the tip's speed falls with the pitch: the bass's swing stays ~3 mm at mezzo-forte,
      // its A / w ~1 there, 2 .. 3 at fortissimo: research/tinepiano.md 12.1)
      const double target = kTip * std::min(1.0, f0 / 131.0);
      auto setStrike = [&](double xs) {
        for (int n = 0; n < K.nm; ++n) K.m[n].phiS = shape(n, xs);
        K.side.phiS = K.m[0].phiS;
        const double tipV = K.m[0].w * blow(K, 1.0, kActPlay);
        K.action = tipV > 0 ? std::clamp(target / tipV, 0.05, 5.0) : 1.0;
        // (PJ_TINEPIANO_ACTITER: the blow solved at the hammer's own speed, 1 m/s x the action, not
        // scaled from a 1 m/s hammer: the tip's contact is not linear in the speed (alpha over 1), so a
        // key of action 0.5 or 2 did not land on the target. Fixed-point steps, at most 6.)
        for (int it = 0; it < kActIter; ++it) {
          const double tv = K.m[0].w * blow(K, K.action, kActPlay);
          if (tv <= 0) break;
          const double next = std::clamp(K.action * target / tv, 0.05, 5.0);
          if (std::fabs(next / K.action - 1) < 1e-3) { K.action = next; break; }
          K.action = next;
        }
        if (kDebug && knob("PJ_TINEPIANO_DEBUG", 0) > 2) say(stderr, "tinepiano key %d: action %.3f\n", int(&K - &keys_[0]) + kLowest, K.action);
      };
      if (kRegulate <= 0 || !search) {
        setStrike(std::clamp(xsOf[k] + offs[k], 0.12, 0.8));
        if (kDebug && kRegulate > 0 && (offs[k] != 0 || knob("PJ_TINEPIANO_DEBUG", 0) > 1))
          say(stderr, "tinepiano key %d: strike %.3f -> %.3f\n", kLowest + k, xsOf[k], xsOf[k] + offs[k]);
        continue;
      }
      // (the worst step's share of the speed's step; the soft blows' worst distance from the line, dB)
      auto speed = [&](int vel) { return std::max(tineFloor(), tineSpeed(vel)); };
      auto score = [&](double& dev) {
        double worst = 1e9, prev = 0, prevSp = 0;
        for (int i = 0; i <= nV; ++i) {
          const double sp = (i < nV ? speed(kVels[i]) : 1.5 * kVmax) * K.action;
          const double a = 20 * std::log10(std::max(1e-9, blow(K, sp, true)));
          if (i > 0) worst = std::min(worst, (a - prev) / (20 * std::log10(sp / prevSp)));
          prev = a, prevSp = sp;
        }
        dev = 0;
        if (kEven > 0)
          for (int vel : kSoft) {
            const double v = speed(vel);
            const double a = 20 * std::log10(std::max(1e-9, blow(K, v * K.action, true)));
            dev = std::max(dev, std::fabs(a - 20 * std::log10(target * v / K.m[0].w)));
          }
        return worst;
      };
      setStrike(xsOf[k]);
      double dev0 = 0;
      const double s0 = score(dev0);
      double best = s0, bestDev = dev0, bestOff = 0;
      if (kEven <= 0) {  // (as before 2026-12-04: nearest first, the first that grows at every step)
        for (int j = 1; j <= 8 && best < 0.4; ++j)
          for (int sgn = 1; sgn >= -1 && best < 0.4; sgn -= 2) {
            const double off = sgn * 0.005 * j;
            setStrike(std::clamp(xsOf[k] + off, 0.12, 0.8));
            double dev = 0;
            const double s = score(dev);
            if (s > best) best = s, bestOff = off;
          }
      } else {
        // Every point tried; of those that grow at every step, the nearest within 2 dB of the evenest
        // (or under 3 dB off the line): the strike line moved no further than it must be.
        struct Try { double off, step, dev; };
        std::vector<Try> tries{{0.0, s0, dev0}};
        for (int j = 1; j <= 8; ++j)
          for (int sgn = 1; sgn >= -1; sgn -= 2) {
            const double off = sgn * 0.005 * j;
            setStrike(std::clamp(xsOf[k] + off, 0.12, 0.8));
            double dev = 0;
            const double s = score(dev);
            tries.push_back({off, s, dev});
          }
        double minDev = 1e9;
        for (const Try& t : tries)
          if (t.step >= 0.4) minDev = std::min(minDev, t.dev);
        bool found = false;
        for (const Try& t : tries)  // (nearest first)
          if (t.step >= 0.4 && t.dev <= std::max(minDev + 2.0, 3.0)) {
            best = t.step, bestDev = t.dev, bestOff = t.off, found = true;
            break;
          }
        if (!found)
          for (const Try& t : tries)
            if (t.step > best) best = t.step, bestDev = t.dev, bestOff = t.off;
      }
      offs[k] = bestOff;
      setStrike(std::clamp(xsOf[k] + bestOff, 0.12, 0.8));
      if (kDebug && (bestOff != 0 || knob("PJ_TINEPIANO_DEBUG", 0) > 1))
        say(stderr, "tinepiano key %d: strike %.3f -> %.3f (worst step %.2f -> %.2f, soft end off the line %.1f -> %.1f dB)%s\n",
            kLowest + k, xsOf[k], xsOf[k] + bestOff, s0, best, dev0, bestDev, best < 0.4 ? ": no place grows at every step" : "");
    }
    if (search && kRegulate > 0) {
      BlobOut b;
      b.put(offs);
      storeBuildCache("tinepiano", diskKey, b.s);
    }
    if (kRegulate > 0) {
      std::lock_guard<std::mutex> lock(cacheMu);
      cacheOff = offs, cacheKey = diskKey;
    }
  }
  // The harp into its load (6.3): V/e = R_L / ((R_h + sL)(1 + s R_L C) + R_L), bilinear.
  {
    const double Rh = 1400, Lh = 0.65;
    const double RL = suitcase_ ? 27e3 : 10e3, C = suitcase_ ? 1.0e-9 : 0.5e-9;
    const double a2 = Lh * C * RL, a1 = Lh + Rh * RL * C, a0 = Rh + RL;
    const double K2 = 2 * fs;
    const double A0 = a2 * K2 * K2 + a1 * K2 + a0, A1 = 2 * a0 - 2 * a2 * K2 * K2, A2 = a2 * K2 * K2 - a1 * K2 + a0;
    // (normalised so that the low frequencies pass at 1: the source's divider is folded into the gain)
    const double g = (Rh + RL) / RL;
    harpB_[0] = g * RL / A0, harpB_[1] = 2 * g * RL / A0, harpB_[2] = g * RL / A0;
    harpA_[1] = A1 / A0, harpA_[2] = A2 / A0;
  }
  // The cabinet (4 x 12 in, closed): -3 dB near 85 Hz, the cones' breakup 2.2 kHz, rolling off
  // over 5 kHz.
  for (int c = 0; c < 2; ++c) {
    double b[3], a[2];
    rbj(b, a, 1, 85, 0.75, 0, fs);
    cab_[c][0] = {b[0], b[1], b[2], a[0], a[1]};
    rbj(b, a, 2, 2200, 1.2, 3, fs);
    cab_[c][1] = {b[0], b[1], b[2], a[0], a[1]};
    rbj(b, a, 0, 5000, 0.7, 0, fs);
    cab_[c][2] = {b[0], b[1], b[2], a[0], a[1]};
  }
  Rng h(streamSeed(Stream::kTineHum));  // (a literal 99 until 2026-12-05)
  for (double& e : humEps_) e = 0.05 * urand(h);
  for (Key& K : keys_) K.dampOn = 1, K.feltX = K.felt;  // (at rest the felts are on the tines)
  dampStep_ = 1 - std::exp(-dt_ / 0.004);
  tickDecay_ = std::exp(-dt_ / 0.0003);
}

// (called by the room each block: from then on the Leslies radiate into it, as the organ's)
void TinePianoModel::takeEarly(int n, float* l, float* r, float g) { les_.takeEarly(n, l, r, g); }

void TinePianoModel::resetAir() {
  Tube::resetAir();
  les_.reset();
  if (amp_) amp_->reset();
  for (Key& K : keys_) {
    for (Mode& m : K.m) m.re = m.im = 0;
    K.side.re = K.side.im = K.bar.re = K.bar.im = 0;
    K.hammer = K.awake = false;
    K.quiet = 0;
    K.dampOn = K.dampTarget = 1;
    K.feltX = K.felt;
  }
  awake_ = 0;
  hx_[0] = hx_[1] = hy_[0] = hy_[1] = 0;
  preHp_ = preHpX_ = treb_ = ripple_ = tick_ = 0;
  rail_ = 1;
  lampT_[0] = lampT_[1] = cell_[0] = cell_[1] = 0;
  vibPh_ = humPh_ = 0;
  vibLit_ = false;
  for (int c = 0; c < 2; ++c)
    for (int i = 0; i < 3; ++i) cab_[c][i].z1 = cab_[c][i].z2 = 0;
  last_ = 0;
  side_.clear();
}

const float* TinePianoModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

void TinePianoModel::strike(int key, double speed) {
  if (key < 0 || key >= kKeys) return;
  Key& K = keys_[key];
  // The hammer leaves its rest under the tine's swing: it meets the tine where the tine is.
  double amp = 0;
  for (int n = 0; n < K.nm; ++n) amp += std::fabs(K.m[n].phiS) * std::hypot(K.m[n].re, K.m[n].im);
  K.hammer = true;
  K.vh = speed * K.action;
  // The gap: 1 mm, or what the blow covers in 15 ms if less (at least 0.1 mm; PJ_TINEPIANO_FLIGHT, s;
  // 0: 1 mm always). A soft blow on a key of small action (E1's: 3 mm/s at velocity 1) took over
  // the 0.1 s the hammer is given and never met the tine, and at velocity 10 met it 25 ms late; the
  // key's own travel brings the hammer up, the blow's speed (the stroke) unchanged.
  static const double kFlight = knob("PJ_TINEPIANO_FLIGHT", 0.015);
  const double gap = kFlight > 0 ? std::clamp(K.vh * kFlight, 1.0e-4, 1.0e-3) : 1.0e-3;
  K.xh = -(amp + gap);
  K.hammerT = 0;
  K.contact = 0;
  // The damper left the tine as the key went down, before the blow (the bridle strap: its loss gone
  // at once; only its push, feltX, lets the tine back over its 4 ms).
  K.dampTarget = 0;
  K.dampOn = 0;
  if (!K.awake) {
    K.awake = true;
    ++awake_;
  }
  K.quiet = 0;
}

void TinePianoModel::damp(int key, bool on, double press) {
  if (key < 0 || key >= kKeys) return;
  keys_[key].dampTarget = on ? std::clamp(press, 0.0, 1.0) : 0;
}

// The key's modes turned at the bend: each frequency x bend, its displacement and velocity kept
// (im x w / w'), its decay per second kept.
void TinePianoModel::retune(Key& K, double bend) {
  auto one = [&](Mode& m) {
    const double w = m.w0 * bend;
    if (m.w > 0) m.im *= m.w / w;
    m.w = w;
    setRot(w, m.sigma, dt_, m.c, m.s, m.d);
    setRot(w, m.sigma, dt_ / kSub, m.cs, m.ss, m.ds);
  };
  for (int n = 0; n < K.nm; ++n) one(K.m[n]);
  one(K.side);
  one(K.bar);
  K.bent = bend;
}

inline void TinePianoModel::rotate(Mode& m, bool sub) {
  const double c = sub ? m.cs : m.c, s = sub ? m.ss : m.s, d = sub ? m.ds : m.d;
  const double re = m.re, im = m.im;
  m.re = d * (c * re - s * im);
  m.im = d * (s * re + c * im);
}

float TinePianoModel::sample() {
  static const double kRetreat = knob("PJ_TINEPIANO_RETREAT", 1.0);  // the hammer's fall after a blow (m/s)
  static const double kEmf = knob("PJ_TINEPIANO_GAIN", 2.0e-4);
  static const double kHum = knob("PJ_TINEPIANO_HUM", 1.0), kMains = knob("PJ_MAINS_HZ", 50);
  static const double kRipple = knob("PJ_TINEPIANO_RIPPLE", 1.0), kTick = knob("PJ_TINEPIANO_TICK", 1.0);
  static const double kBarWay = barNew() ? 1.0 : -1.0;
  const double dts = dt_ / kSub;
  double emf = 0;
  for (Key& K : keys_) {
    if (!K.awake) continue;
    if (K.bent != bend_) retune(K, bend_);
    // The hammer: substeps while it flies or touches.
    if (K.hammer) {
      for (int s = 0; s < kSub; ++s) {
        double ys = 0, vs = 0;
        for (int n = 0; n < K.nm; ++n) {
          ys += K.m[n].phiS * K.m[n].re;
          vs -= K.m[n].phiS * K.m[n].w * K.m[n].im;
        }
        const double c = K.xh - ys;
        if (c > 0) {
          double F = K.k * fastPow(c, K.alpha) * (1 + K.mu * (K.vh - vs));
          F = std::max(F, 0.0);
          for (int n = 0; n < K.nm; ++n) {
            Mode& m = K.m[n];
            m.im -= F * m.phiS / m.mass * dts / m.w;
          }
          K.side.im -= K.sideShare * F * K.side.phiS / K.side.mass * dts / K.side.w;
          K.vh -= F / K.M * dts;
          K.contact += dts;
        } else if (K.vh < 0) {
          K.vh = std::min(K.vh, -kRetreat);  // (off the tine, the key falls away: escapement)
        }
        K.xh += K.vh * dts;
        for (int n = 0; n < K.nm; ++n) rotate(K.m[n], true);
        rotate(K.side, true);
      }
      if (++K.hammerT > int(0.1 / dt_) || (K.vh < 0 && K.xh < -6e-3)) {
        K.hammer = false;
        static const bool kDebug = knob("PJ_TINEPIANO_DEBUG", 0) > 0;
        if (kDebug) {
          double a = 0;
          for (int n = 0; n < K.nm; ++n) a += std::hypot(K.m[n].re, K.m[n].im);
          say(stderr, "tinepiano key %d: contact %.2f ms, tip %.2f mm (A/w %.2f)\n", int(&K - &keys_[0]) + kLowest,
                       K.contact * 1e3, a * 1e3, a / K.w);
        }
      }
    } else {
      for (int n = 0; n < K.nm; ++n) rotate(K.m[n], false);
      rotate(K.side, false);
    }
    // The damper (engaging and lifting over ~4 ms).
    K.dampOn += (K.dampTarget - K.dampOn) * dampStep_;
    const double fx0 = K.feltX;
    K.feltX += (K.felt * K.dampTarget - K.feltX) * dampStep_;
    if (K.dampOn > 1e-3) {
      const double g = std::exp(-K.damp * K.dampOn * dt_);
      for (int n = 0; n < K.nm; ++n) K.m[n].re *= g, K.m[n].im *= g;
      K.side.re *= g, K.side.im *= g;
    }
    // The tine at its tip; the tonebar driven by its root, moving it.
    // The felt's push: the tine held off its rest by what the felt bears now (quasi-static: its own
    // ringing taken by the felt).
    double x = K.feltX, v = (K.feltX - fx0) / dt_;
    for (int n = 0; n < K.nm; ++n) {
      x += K.m[n].re;
      v -= K.m[n].w * K.m[n].im;
    }
    {
      Mode& b = K.bar;
      b.im -= kBarWay * K.barDrive * K.m[0].re / b.mass * dt_ / b.w;
      rotate(b, false);
      x += b.re;
      v -= b.w * b.im;
    }
    const double y = K.side.re, vy = -K.side.w * K.side.im;
    // The pickup: Phi = (1 + u^2)^-p, u = (x + delta) / w, w = the gap's bell less the sideways
    // motion toward the pole.
    const double w = std::max(0.25e-3, K.w - y);
    const double u = (x + K.delta) / w;
    const double q = 1 + u * u;
    const double dPdu = -2 * K.p * u * fastPow(q, -K.p - 1);
    const double dPdt = dPdu * (v / w + u / w * vy);  // (du/dt = v / w - (x + delta) / w^2 * dw/dt, dw/dt = -vy)
    emf -= K.sens * dPdt;
    // asleep?
    const double e = std::fabs(K.m[0].re) + std::fabs(K.m[0].im);
    if (!K.hammer && e < 1e-8) {
      if (++K.quiet > 4800) {
        K.awake = false;
        --awake_;
        for (Mode& m : K.m) m.re = m.im = 0;
        K.side.re = K.side.im = K.bar.re = K.bar.im = 0;
      }
    } else {
      K.quiet = 0;
    }
  }
  // The harp: one coil a key in groups of three (its EMF a third at the output), the groups in
  // series; mains hum through the groups' imperfect cancelling (odd harmonics).
  double e = kEmf * emf / 3;
  humPh_ += 2 * M_PI * kMains * dt_;
  if (humPh_ > 2 * M_PI) humPh_ -= 2 * M_PI;
  if (kHum > 0) {
    e += kHum * 2.5e-5 * (humEps_[0] * std::sin(humPh_) + humEps_[1] * std::sin(3 * humPh_) + humEps_[2] * std::sin(5 * humPh_));
  }
  const double hv = harpB_[0] * e + harpB_[1] * hx_[0] + harpB_[2] * hx_[1] - harpA_[1] * hy_[0] - harpA_[2] * hy_[1];
  hx_[1] = hx_[0], hx_[0] = e, hy_[1] = hy_[0], hy_[0] = hv;
  double l, r;
  if (out_ == 4) {
    double sum;
    if (les_.process(float(0.54 * lesIn_ * hv), l, r, sum)) {
      // Into the room: the pair's early sound from the two cabinets' paths; the room's late field
      // fed the rays' mean (all round).
      static const double kRoomDb = knob("PJ_TINEPIANO_LESROOM_DB", 1.7);
      const double g = trim_ * fastPow(10.0, kRoomDb / 20);
      les_.queueEarly(float(g * l * outScale()), float(g * r * outScale()));
      last_ = float(g * sum / Rotary::kRays);
      side_.push_back(0);
      return finish(last_);
    }
    l *= trim_, r *= trim_;
  } else if (out_ == 3) {
    l = r = trim_ * ampOut_ * amp_->process(float(ampIn_ * e));  // the Stage into the combo, its DI under it
  } else if (!suitcase_) {
    l = r = trim_ * hv;  // the Stage: straight out (a DI)
  } else {
    // The Peterson preamp: 0.22 uF in (~24 Hz), gain ~8, its tone at the centre (a gentle treble
    // roll-off).
    const double aHp = std::exp(-2 * M_PI * 24 * dt_);
    const double hp = aHp * (preHp_ + hv - preHpX_);
    preHpX_ = hv, preHp_ = hp;
    treb_ += (1 - std::exp(-2 * M_PI * 7000 * dt_)) * (8 * hp - treb_);
    // The unregulated supply's ripple at twice the mains (the reservoir capacitors' sawtooth: down as
    // they feed the load, up at each charging peak), its size the current drawn: the amplifier's idle,
    // more as the rails sag. The preamp's own supply is filtered (a tenth of it there).
    double rip = 0;
    if (kRipple > 0) {
      const double load = 0.3 + 0.7 * std::clamp((1 - rail_) / 0.25, 0.0, 1.0);
      ripple_ += (load - ripple_) * (1 - std::exp(-dt_ / 0.02));
      double saw = 0;  // (its first six harmonics: 2 .. 12 x the mains)
      for (int n = 1; n <= 6; ++n) saw += std::sin(2 * n * humPh_) / n;
      rip = kRipple * 1e-4 * ripple_ * saw;
    }
    // The vibrato's lamp driver: each edge of its square wave switches the lamps' current, a tick
    // through the shared ground (~0.3 ms), its size the intensity's.
    const bool lit = vibDepth_ > 1e-3 && vibPh_ < 0.5;
    if (vibDepth_ > 1e-3 && lit != vibLit_) tick_ += (lit ? 1 : -1) * kTick * 1e-4 * std::min(1.0, vibDepth_);
    vibLit_ = lit;
    tick_ *= tickDecay_;
    const double pre = treb_ + 0.1 * rip + tick_;
    // The vibrato: a square wave lights the lamps in antiphase; each filament heats (30 ms) and
    // cools (70 ms), its light steep in its heat; each CdS cell follows the light fast (10 ms) and
    // lets go in tens of ms (25 ms); the cell shunts its channel.
    double gch[2] = {1, 1};
    if (vibDepth_ > 1e-3) {
      vibPh_ += vibRate_ * dt_;
      if (vibPh_ >= 1) vibPh_ -= 1;
      for (int c = 0; c < 2; ++c) {
        const bool lit = (vibPh_ < 0.5) == (c == 0);
        const double drive = lit ? std::min(1.0, vibDepth_) : 0;
        const double tau = drive > lampT_[c] ? 0.03 : 0.07;
        lampT_[c] += (drive - lampT_[c]) * (1 - std::exp(-dt_ / tau));
        const double light = lampT_[c] * lampT_[c] * lampT_[c];
        const double tc = light > cell_[c] ? 0.01 : 0.025;
        cell_[c] += (light - cell_[c]) * (1 - std::exp(-dt_ / tc));
        gch[c] = 1 / (1 + 9 * cell_[c]);
      }
    }
    if (out_ == 0) {
      // The preamp's outputs taken direct: the vibrato, no power amplifier, no speakers.
      l = pre * gch[0];
      r = pre * gch[1];
      l *= trim_, r *= trim_;
      side_.push_back(float(outScale() * 0.5 * (l - r)));
      last_ = float(0.5 * (l + r));
      return finish(last_);
    }
    // The power amplifier: its unregulated rails sag under a heavy signal (~50 ms) and recover
    // (~300 ms); it clips softly against them.
    const double drive = std::fabs(pre);
    const double target = 1 - 0.25 * std::min(1.0, drive);
    rail_ += (target - rail_) * (1 - std::exp(-dt_ / (target < rail_ ? 0.05 : 0.3)));
    l = rail_ * fastTanh(pre * gch[0] / rail_) + rip;
    r = rail_ * fastTanh(pre * gch[1] / rail_) + rip;
    for (int i = 0; i < 3; ++i) l = cab_[0][i].run(l), r = cab_[1][i].run(r);
    l *= trim_, r *= trim_;  // (the Suitcase's own trim, after its speakers: kTrimDb[1])
  }
  side_.push_back(float(outScale() * 0.5 * (l - r)));
  last_ = float(0.5 * (l + r));
  return finish(last_);
}

// --- The player.

TinePianoPlayer::TinePianoPlayer(TinePianoModel& m) : Performer(m), m_(m) {}

void TinePianoPlayer::noteOn(int midi, int velocity) {
  if (midi < TinePianoModel::kLowest || midi >= TinePianoModel::kLowest + TinePianoModel::kKeys) return;
  articulate(midi, velocity, false);
  keyDown_[midi] = true;
  note_ = midi;
  blowing_ = true;
  // The hammer's speed: tineFloor() .. 1.6 m/s (the mezzo-forte C3's tine swinging ~3 mm at its tip).
  const double v = tineSpeed(velocity) * hardness_;
  m_.strike(midi - TinePianoModel::kLowest, std::max(tineFloor(), v));
}

void TinePianoPlayer::noteOff(int midi) {
  if (midi < 0 || midi > 127) return;
  keyDown_[midi] = false;
  if (!hold_) m_.damp(midi - TinePianoModel::kLowest, true, press_);
}

void TinePianoPlayer::setHold(bool h) {
  hold_ = h;
  for (int k = TinePianoModel::kLowest; k < TinePianoModel::kLowest + TinePianoModel::kKeys; ++k)
    if (!keyDown_[k]) m_.damp(k - TinePianoModel::kLowest, !h, press_);
}

// Half pedal (PJ_TINEPIANO_HALFPEDAL, as the grand's: CC 64 from 38 to 76, PJ_PIANO_HALFLO / HI): the
// pedal rod lifts the damper rail part way, the felts still on the tines but bearing less, their
// loss and their push with it; all off from 76. 0: a switch at 64, as before.
void TinePianoPlayer::sustainPedal(int cc) {
  static const bool kHalf = knob("PJ_TINEPIANO_HALFPEDAL", 1) != 0;
  static const double kLo = knob("PJ_PIANO_HALFLO", 38), kHi = knob("PJ_PIANO_HALFHI", 76);
  cc = std::clamp(cc, 0, 127);
  if (!kHalf) {
    setHold(cc >= 64);
    return;
  }
  press_ = cc >= kHi ? 1.0 : 1 - std::clamp((cc - kLo) / (kHi - kLo), 0.0, 1.0);
  setHold(cc >= kHi);
}

bool TinePianoPlayer::setKnob(int k, double x) {
  if (k == 2) {  // K3: the vibrato's speed (2.0 .. 6.6 Hz, the Peterson's range)
    rate_ = 2.0 * fastPow(3.3, x);
    return true;
  }
  if (k == 3) {  // K4: its intensity
    depth_ = x;
    return true;
  }
  return false;
}

void TinePianoPlayer::render(float* out, int n) {
  static const double kRate = knob("PJ_TINEPIANO_VIB_HZ", 4.5), kDepth = knob("PJ_TINEPIANO_VIB", 0.5);
  constexpr int kBlock = 32;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    // The vibrato's intensity: the player's, the mod wheel turning it up to full (in a Suitcase; with
    // the Leslies the wheel is their speed), the channel pressure adding. (PJ_EP_MODWHEEL=1: also
    // honour modWheel_ from -seq modwheel; 0: flutter_ only.)
    static const bool kMod = knob("PJ_EP_MODWHEEL", 1) > 0;
    const double wheel = std::max(flutter_, kMod ? modWheel_ : 0.0);
    double depth = depth_ >= 0 ? depth_ : kDepth;
    if (!m_.rotary()) depth += (1 - depth) * std::clamp(wheel, 0.0, 1.0);
    depth += 0.5 * std::clamp(breathCtl_, 0.0, 1.0);
    m_.setVibrato(rate_ > 0 ? rate_ : kRate, std::min(1.0, depth));
    m_.setRotaryFast(wheel >= 0.5);  // (the mod wheel: fast from 64, as the organ's)
    m_.setBend(std::clamp(bendCents() * roll_, -2400.0, 2400.0));  // (a file's range read: up to two octaves)
    m_.process(out + i, m);
  }
  blowing_ = !m_.asleep();
}

}  // namespace pajupilli
