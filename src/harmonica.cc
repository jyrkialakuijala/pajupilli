#include "harmonica.h"
#include "heard.h"
#include "songclock.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "knob.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

bool HarmonicaModel::revFix() { static const bool v = knob("PJ_HARP_REVFIX", 1) > 0; return v; }

bool bluesHarmonicaInstrument(const Instrument& inst) { return std::strcmp(inst.name, "blues-harmonica") == 0; }
bool harmonicaInstrument(const Instrument& inst) {
  return std::strcmp(inst.name, "harmonica") == 0 || bluesHarmonicaInstrument(inst);
}

namespace {

constexpr double kRho = 1.2, kC = 343;
constexpr double kHole = 2e5;  // an open hole and its chamber's way in (Pa s/m^3; ~60 Pa at 0.3 L/s)

// A harmonica reed (research/harmonica.md §2.3): the accordion's scaling (22 mm at C3, 6.5 at
// D7), on a 1.05 mm brass plate, no wider than 2.8 mm, in a 0.3-0.4 cm^3 chamber. Stiffer than
// the accordion's reed: MB07's 12.95 x 2.1 x 0.11 mm brass tongue (E ~110 GPa, K = 3EI/L^3 ~35-55
// N/m) needs ~1.8-2.8 kPa to hold its 0.53 mm set at the plate, and the short high tongues are
// stiffer still. 2.6 kPa at C4, rising as f^0.17 (2.3 kPa at C3, 3.7 at D7), lets every reed
// speak from ~0.28 kPa and sound up to ~3.1 kPa; the accordion's 1.5 kPa choked them (the tongue
// held in the slot: silence) from ~1.6-2.7 kPa, the top reeds first.
FreeReedBuild harmonicaReed(double hz) {
  FreeReedBuild b = accordionReed(hz);
  b.plate = 1.05e-3;
  b.width = std::min(b.width, 2.8e-3);
  b.cell = 0.35e-6 * b.len / 13e-3;
  // (PJ_HARP_BRIGHT_P: stiffer top reeds, f^0.28 vs f^0.17, keep C6 from choking at v127 (2.7 kPa)
  // while leaving C4 at 2.6 kPa; PJ_HARP_FF_BARK=1 adds extra top-octave stiffness margin above C5
  // (f^0.31) so C6 v127 >= v100; 0: f^0.17 as before.)
  static const bool kBrightP = knob("PJ_HARP_BRIGHT_P", 1) > 0;
  static const bool kFfBark = knob("PJ_HARP_FF_BARK", 1) > 0;
  const double stiffExp = knob("PJ_HARP_STIFF_EXP", kBrightP ? (kFfBark && hz > 523.0 ? 0.31 : 0.28) : 0.17);
  b.closeP = 2600 * fastPow(hz / 262, stiffExp);
  return b;
}

// The tract at rest: open, its resonance low and broad (it couples to the reeds only when the
// player tunes it: a bend). Validated through knobFrom() so non-positive values warn once and fall back.
double positiveKnob(const char* name, double def) { return knobFrom(name, def, 0, true, "a positive number"); }
double restHz() { static const double v = positiveKnob("PJ_HARP_TRACTHZ", 500); return v; }
double restQ() { static const double v = positiveKnob("PJ_HARP_TRACTQ", 1.2); return v; }
double cuppedRadius() { static const double v = knob("PJ_HARP_CUPPED", 0.012); return v; }
double openRadius() { static const double v = knob("PJ_HARP_OPEN", 0.035); return v; }
int unvalvedHoles() {
  static const int n = std::clamp(int(knob("PJ_HARP_UNVALVED", 4)), 0, HarmonicaModel::kHoles);
  return n;
}
// Fold a pitch-class offset into the standard Richter harp range G3 (-5) .. F#4 (+6).
int foldHarpKey(long n) {
  const int s = int(((n % 12) + 12) % 12);
  return s > 6 ? s - 12 : s;
}

double smooth01(double x) {
  x = std::clamp(x, 0.0, 1.0);
  return x * x * (3 - 2 * x);
}

// Parse PJ_HARP_KEY (e.g. "C", "A", "Bb", "G", "D", "F#" or a semitone offset from the C harp) into -6..+6: the
// Richter harps as they are sold, G3 (-5) the lowest .. F#4 (+6) the highest, so "F#" and "Gb" are the high harp, a
// tritone over the C one (they were read as -6, a harp an octave lower than asked); -6 as a number is the low F#. A
// number outside -6..+6 is folded by octaves into -5..+6. "H" is B, as in German and Finnish. A value not understood is
// said once, and the fallback (the song's harp, or C) used.
int parseHarpKey(const char* e, int fallback) {
  if (!e || !*e) return fallback;
  if ((e[0] == '-' || e[0] == '+' || (e[0] >= '0' && e[0] <= '9'))) {
    char* end = nullptr;
    const long n = std::strtol(e, &end, 10);
    if (end && *end == 0) {
      if (n >= -6 && n <= 6) return int(n);
      return foldHarpKey(n);
    }
  }
  static const struct { const char* name; int pc; } kKeys[] = {
      {"C", 0}, {"C#", 1}, {"Db", 1}, {"D", 2}, {"D#", 3}, {"Eb", 3}, {"E", 4}, {"F", 5},
      {"F#", 6}, {"Gb", 6}, {"G", 7}, {"G#", 8}, {"Ab", 8}, {"A", 9}, {"A#", 10}, {"Bb", 10}, {"B", 11}, {"H", 11}};
  for (const auto& k : kKeys) {
    if (std::strlen(e) == std::strlen(k.name)) {
      bool eq = true;
      for (size_t i = 0; k.name[i]; ++i) {
        const char a = e[i] >= 'A' && e[i] <= 'Z' ? char(e[i] + 32) : e[i];
        const char b = k.name[i] >= 'A' && k.name[i] <= 'Z' ? char(k.name[i] + 32) : k.name[i];
        if (a != b) eq = false;
      }
      if (eq) return foldHarpKey(k.pc);
    }
  }
  static bool said = false;
  if (!said) {
    said = true;
    std::fprintf(stderr, "PJ_HARP_KEY=%s not understood (a key's name, C .. B, with # or b, or semitones from C, -6 .. 6): harp key %+d used\n", e, fallback);
  }
  return fallback;
}

// Bend limit mode (PJ_HARP_BEND_LIMIT): "auto" (default, 1: enforced on 10-hole diatonic, chromatic untouched),
// "1", "2" or "on" (2: enforced on both diatonic and valved chromatic), "0" or "off" (0: unlimited). Any other value: a
// warning, and auto.
int bendLimitMode() {
  static const int mode = [] {
    const char* e = std::getenv("PJ_HARP_BEND_LIMIT");
    if (!e || !*e || std::strcmp(e, "auto") == 0) return 1;
    if (std::strcmp(e, "0") == 0 || std::strcmp(e, "off") == 0) return 0;
    if (std::strcmp(e, "1") == 0 || std::strcmp(e, "2") == 0 || std::strcmp(e, "on") == 0) return 2;
    std::fprintf(stderr, "PJ_HARP_BEND_LIMIT=%s not understood (auto, 0/off, 1/2/on): auto\n", e);
    return 1;
  }();
  return mode;
}

// (PJ_HARP_BULLET: "auto" or unset: the diatonic harp's; "1" or "on": every harmonica's; "0" or "off": none. Any other
// value: a warning, and auto.)
bool bulletMicFor(bool diatonic) {
  static const int mode = [] {
    const char* e = std::getenv("PJ_HARP_BULLET");
    if (!e || !*e || std::strcmp(e, "auto") == 0) return -1;
    if (std::strcmp(e, "0") == 0 || std::strcmp(e, "off") == 0) return 0;
    if (std::strcmp(e, "1") == 0 || std::strcmp(e, "on") == 0) return 1;
    std::fprintf(stderr, "PJ_HARP_BULLET=%s not understood (auto, 0/off, 1/on): auto\n", e);
    return -1;
  }();
  return mode < 0 ? diatonic : mode > 0;
}

}  // namespace

// Solo tuning, the middle octave of a Richter harp in every octave: per four holes blow C E G C,
// draw D F A B; the slide a semitone up; the top hole's draw with the slide D7 (§2.1).
int HarmonicaModel::noteOf(int h, int row, int dir) {
  static const int kBlow[4] = {0, 4, 7, 12}, kDraw[4] = {2, 5, 9, 11};
  if (h == 15 && row == 1 && dir == 1) return 98;
  return 48 + 12 * (h / 4) + (dir == 0 ? kBlow[h % 4] : kDraw[h % 4]) + row;
}

// 10-hole Richter diatonic layout (Marine Band / Chicago blues harp, OrchestraReview Keyboards #11):
// blow C4 E4 G4 C5 E5 G5 C6 E6 G6 C7, draw D4 G4 B4 D5 F5 A5 B5 D6 F6 A6, shifted by keyShift semitones.
int HarmonicaModel::diatonicNoteOf(int h, int dir, int keyShift) {
  static const int kBlow[kDiatonicHoles] = {0, 4, 7, 12, 16, 19, 24, 28, 31, 36};
  static const int kDraw[kDiatonicHoles] = {2, 7, 11, 14, 17, 21, 23, 26, 29, 33};
  h = std::clamp(h, 0, kDiatonicHoles - 1);
  return 60 + keyShift + (dir == 0 ? kBlow[h] : kDraw[h]);
}

double HarmonicaModel::maxBendSt(int h, int dir) const {
  if (diatonic_) {
    // Authentic Richter bend limits (semitones down): draw holes 1..6 (1, 2, 3, 1, 0.25, 1),
    // blow holes 8..10 (1, 1, 2); other reeds only deflect slightly (~0.15 st).
    static const double kDrawMax[kDiatonicHoles] = {1.0, 2.0, 3.0, 1.0, 0.25, 1.0, 0.15, 0.15, 0.15, 0.15};
    static const double kBlowMax[kDiatonicHoles] = {0.15, 0.15, 0.15, 0.15, 0.15, 0.15, 0.15, 1.0, 1.0, 2.0};
    h = std::clamp(h, 0, kDiatonicHoles - 1);
    return dir == 1 ? kDrawMax[h] : kBlowMax[h];
  }
  // Valved chromatic: draw reeds bend about a semitone in the low/mid register, less up top; blow reeds hardly bend.
  return dir == 1 ? (h < 8 ? 1.0 : h < 12 ? 0.6 : 0.25) : 0.25;
}

HarmonicaModel::HarmonicaModel(const Instrument& inst) : Tube(inst), fs2_(2 * inst.fs), dt_(1 / (2 * inst.fs)) {
  ct_ = 40e-6 / (kRho * kC * kC);  // the mouth, ~40 cm^3
  ch_ = 75e-6 / (kRho * kC * kC);  // the cupped hands, ~75 cm^3 of air
  check_ = knob("PJ_HARP_CHECK", 0) > 0;
  diatonic_ = bluesHarmonicaInstrument(inst);
  if (diatonic_) {
    const SongClock& sc = SongClock::get();
    // C harp default; second position (cross harp) folded into -5..+6 (G3..F#4) when a song key is known.
    const int defShift = sc.tonic >= 0 ? foldHarpKey(sc.tonic + 5) : 0;
    keyShift_ = parseHarpKey(std::getenv("PJ_HARP_KEY"), defShift);
  }
  bullet_ = bulletMicFor(diatonic_);
  // Cupped Green Bullet mic + small tweed amp filter coefficients (at output rate fs).
  {
    const double fs = inst.fs;
    // 2nd-order Butterworth HPF at 220 Hz.
    const double w0 = 2 * M_PI * 220.0 / fs, cw0 = std::cos(w0), al0 = std::sin(w0) / (2 * 0.7071);
    const double a0 = 1 + al0;
    bHpB0_ = (1 + cw0) / (2 * a0); bHpB1_ = -(1 + cw0) / a0; bHpB2_ = bHpB0_;
    bHpA1_ = -2 * cw0 / a0; bHpA2_ = (1 - al0) / a0;
    // Resonant crystal-element mid-hump: +6 dB at 1350 Hz, Q 1.4.
    const double wp = 2 * M_PI * 1350.0 / fs, cwp = std::cos(wp), alp = std::sin(wp) / (2 * 1.4);
    const double A = std::pow(10.0, 6.0 / 40.0), ap0 = 1 + alp / A;
    bPkB0_ = (1 + alp * A) / ap0; bPkB1_ = -2 * cwp / ap0; bPkB2_ = (1 - alp * A) / ap0;
    bPkA1_ = -2 * cwp / ap0; bPkA2_ = (1 - alp / A) / ap0;
    bLpA_ = 1 - std::exp(-2 * M_PI * 3400.0 / fs);
    bDcA_ = std::exp(-2 * M_PI * 20.0 / fs);
  }
  buildReeds();
}

void HarmonicaModel::setDiatonic(bool on, int keyShift) {
  const int ks = on ? parseHarpKey(std::getenv("PJ_HARP_KEY"), keyShift) : 0;
  if (on == diatonic_ && ks == keyShift_) return;
  diatonic_ = on;
  keyShift_ = ks;
  bullet_ = bulletMicFor(diatonic_);
  buildReeds();
}

void HarmonicaModel::buildReeds() {
  earReed_ = -1;
  throat_ = 0;
  tremDepth_ = 0;
  reeds_.clear();
  const Rng savedRng = rng_, savedNoise = noise_;
  static const bool kStreamSeed = knob("PJ_HARP_STREAMSEED", 1) > 0;
  Rng rng(kStreamSeed ? streamSeed(Stream::kHarmonicaGap) : 0xa5a5f00du);
  auto urand = [&rng] { return rng.sym(); };  // -1 .. 1
  if (diatonic_) {
    for (int h = 0; h < kDiatonicHoles; ++h)
      for (int dir = 0; dir < 2; ++dir) {
        const double hz = tunedHz(diatonicNoteOf(h, dir, keyShift_));
        FreeReedBuild b = harmonicaReed(hz);
        b.set *= 1 + 0.05 * urand();  // each reed gapped by hand
        Reed r;
        r.r.setup(fs2_, b);
        r.hole = h;
        r.row = 0;
        r.dir = dir;
        reeds_.push_back(r);
      }
  } else {
    for (int h = 0; h < kHoles; ++h)
      for (int row = 0; row < 2; ++row)
        for (int dir = 0; dir < 2; ++dir) {
          const double hz = tunedHz(noteOf(h, row, dir));
          FreeReedBuild b = harmonicaReed(hz);
          b.set *= 1 + 0.05 * urand();  // each reed gapped by hand
          Reed r;
          r.r.setup(fs2_, b);
          r.hole = h;
          r.row = row;
          r.dir = dir;
          reeds_.push_back(r);
        }
  }
  // Tuned in place (the reed in its chamber, the mouth and the cupped hands round it), at
  // mezzo-forte, twice; within the tuner's ~1 c.
  // (Not kept in src/plate.h's build cache as the accordion's tuner's work is, tried 2026-12-17: the tuner's blowing
  // leaves the model's other state where its last reed left it (the noise generators' places, the tremolo's phase, the
  // hands, the slide), so a build from kept ratios played other samples than a fresh one, and a render must not depend
  // on whether the cache was warm. ~0.65 s a start. LensFixes.md.)
  for (size_t i = 0; i < reeds_.size(); ++i) {
    const double want = reeds_[i].r.hz() * std::exp2(1.0 * urand() / 1200);
    bool tuned = false;
    for (int it = 0; it < 2; ++it) {
      const double got = calibrate(int(i));
      if (got > 0) {
        reeds_[i].r.tune(reeds_[i].r.ratio() * want / got);
        tuned = true;
      } else if (it == 1) {
        if (diatonic_) {
          std::fprintf(stderr, "harmonica (diatonic key %+d): the %s reed of hole %d (%.1f Hz) did not speak for the tuner, %s\n",
                       keyShift_, reeds_[i].dir == 0 ? "blow" : "draw", reeds_[i].hole + 1, reeds_[i].r.hz(),
                       tuned ? "left at pass-1 tuning" : "left untuned");
        } else {
          std::fprintf(stderr, "harmonica: the %s reed of hole %d (slide %s, %.1f Hz) did not speak for the tuner, %s\n",
                       reeds_[i].dir == 0 ? "blow" : "draw", reeds_[i].hole + 1, reeds_[i].row ? "in" : "out",
                       reeds_[i].r.hz(), tuned ? "left at pass-1 tuning" : "left untuned");
        }
      }
    }
  }
  // Restore clean initial playback state so calibration never leaks mutated control/RNG state into live playback.
  rng_ = savedRng;
  noise_ = savedNoise;
  dir_ = 0;
  slide_ = 0;
  slideIn_ = false;
  breathTau_ = 0.03;
  tractHz_ = restHz();
  tractQ_ = restQ();
  handA_ = handTarget_ = 0.01;
  cupBase_ = 0.012;
  handTau_ = 0.1;
  tremDepth_ = 0;
  tremPh_ = 0;
  tremWander_ = 0;
  resetAir();
}

// The cup: 12 mm (the hands' resonance ~1.1 kHz) up to ~B5, then wider as the square of the pitch
// (the resonance goes as the opening's square root), open (35 mm) from ~F#6. Cupped at 12 mm the
// sound over the resonance falls 12 dB an octave: A5 -23 dB, D7 -44 (held, v90, the hands still).
// PJ_HARP_CUPREF: where it starts (Hz); 0: 12 mm for every note, as before 2026-12-04.
double HarmonicaModel::cupFor(double hz) {
  const double kCup = cuppedRadius(), kOpen = openRadius();
  static const double kRef = knob("PJ_HARP_CUPREF", 1000);
  if (kRef <= 0) return kCup;
  return std::clamp(kCup * (hz / kRef) * (hz / kRef), kCup, std::max(kCup, kOpen));
}

HarmonicaModel::~HarmonicaModel() {
  if (check_) std::fprintf(stderr, "harmonica: %ld samples with blow and draw reeds driven at once\n", violations_);
}

double HarmonicaModel::calibrate(int i) {
  resetAir();
  Reed& e = reeds_[i];
  for (int h = 0; h < kHoles; ++h) lip_[h] = lipTarget_[h] = h == e.hole ? 1 : 0;
  slideIn_ = e.row == 1;
  slide_ = e.row;
  dir_ = e.dir;
  breathP_ = e.dir == 0 ? 800 : -800;
  breathTau_ = 0.01;
  tractHz_ = restHz();
  tractQ_ = restQ();
  handA_ = handTarget_ = cupFor(e.r.hz());
  cupBase_ = handA_;
  active_ = {i};
  // Unvalved chambers share one slot with their partner reed: include the partner during calibration so the chamber
  // load matches playback (PJ_HARP_CAL_PARTNER=0: single reed as before).
  static const bool kCalPartner = knob("PJ_HARP_CAL_PARTNER", 1) > 0;
  if (kCalPartner && (diatonic_ || e.hole >= kHoles - unvalvedHoles()) && (i ^ 1) < int(reeds_.size()))
    active_.push_back(i ^ 1);
  const double hz = e.r.hz();
  const int warm = int(std::max(0.15, 30 / hz) * fs2_), len = int(std::max(0.1, 20 / hz) * fs2_);
  const int per = int(fs2_ / hz) * 4;
  double mean = 0;
  for (int n = 0; n < warm; ++n) {
    step();
    if (n >= warm - per) mean += e.r.tip();
  }
  mean /= per;
  double prev = e.r.tip() - mean, first = -1, last = 0;
  int count = 0;
  for (int n = 1; n < len; ++n) {
    step();
    const double y = e.r.tip() - mean;
    if (prev < 0 && y >= 0) {
      const double t = n - 1 + prev / (prev - y);
      if (first < 0) first = t;
      last = t;
      ++count;
    }
    prev = y;
  }
  return count > 2 ? (count - 1) * fs2_ / (last - first) : 0;
}

void HarmonicaModel::setLips(int h, double open, double tau) {
  if (h < 0 || h >= kHoles) return;
  lipTarget_[h] = open;
  lipTau_[h] = tau;
  refreshActive();
}

void HarmonicaModel::refreshActive() {
  active_.clear();
  for (size_t i = 0; i < reeds_.size(); ++i) {
    const int h = reeds_[i].hole;
    if (lip_[h] > 1e-4 || lipTarget_[h] > 0 || !reeds_[i].r.quiet()) active_.push_back(int(i));
  }
}

bool HarmonicaModel::asleep() const {
  if (std::fabs(pL_) > 1 || std::fabs(breathP_) > 0) return false;
  for (int i : active_)
    if (!reeds_[i].r.quiet()) return false;
  return true;
}

void HarmonicaModel::resetAir() {
  Tube::resetAir();
  for (Reed& e : reeds_) e.r.reset();
  pL_ = ut_ = pm_ = ph_ = uo_ = prevUo_ = prevUm_ = pressLp_ = holdGap_ = 0;
  uMean_ = nHp_ = nLp1_ = nLp2_ = prevUn_ = 0;
  bHpX1_ = bHpX2_ = bHpY1_ = bHpY2_ = bPkX1_ = bPkX2_ = bPkY1_ = bPkY2_ = bLp_ = bDcX_ = bDcY_ = 0;
  breathP_ = 0;
  turning_ = false;
  lung_ = 0.5;
  earReed_ = -1;
  earMean_ = earPrev_ = 0;
  earPeriod_ = 0;
  earAge_ = 1e9;
  swingMax_[0] = swingMax_[1] = 0;
  swingN_ = 0;
  if (!std::isfinite(handA_)) handA_ = 0.01;
  if (!std::isfinite(handTarget_)) handTarget_ = 0.01;
  if (!std::isfinite(cupBase_)) cupBase_ = 0.012;
  if (!std::isfinite(slide_)) slide_ = 0;
  if (!std::isfinite(tremPh_)) tremPh_ = 0;
  if (!std::isfinite(tremWander_)) tremWander_ = 0;
  if (!std::isfinite(tractHz_) || tractHz_ <= 0) tractHz_ = 500;
  if (!std::isfinite(tractQ_) || tractQ_ <= 0) tractQ_ = 3;
  for (int h = 0; h < kHoles; ++h) lip_[h] = lipTarget_[h] = 0;
  active_.clear();
  last_ = 0;
  down_.reset();
}

float HarmonicaModel::step() {
  const double dt = dt_;
  // The breath: towards its target; turned round, it first dies away, the chest pauses
  // (~35-60 ms), then the other way (the recordings' 60-120 ms dip, §7).
  const int want = breathP_ > 0 ? 0 : breathP_ < 0 ? 1 : dir_;
  if (want != dir_) {
    pL_ += (0 - pL_) * std::min(1.0, dt / revDecay_);
    // (The pause from when the breath is under what any reed speaks on, ~280 Pa: PJ_HARP_REVEND, 250
    // Pa; from 5 Pa, the old threshold, a slow line's gap was 163 ms against the recordings' 60-120.)
    static const double kRevEnd = revFix() ? positiveKnob("PJ_HARP_REVEND", 250) : 5;
    if (std::fabs(pL_) < kRevEnd) {
      holdGap_ += dt;
      if (holdGap_ > revPause_) {
        dir_ = want;
        holdGap_ = 0;
        turning_ = false;
      }
    }
  } else {
    turning_ = false;
    holdGap_ = 0;
    pL_ += (breathP_ - pL_) * std::min(1.0, dt / std::max(breathTau_, 1e-3));
  }
  // The tract (one Helmholtz mode: the throat's inertance, the mouth's volume).
  const double wt = 2 * M_PI * tractHz_;
  // A trial, off (PJ_HARP_MOUTHV 1): the mouth's volume shrinking as the tract is tuned above 500 Hz for a bend
  // (research/harmonica.md 3, BAB98: "the anterior oral volume falls as the bent pitch rises"), V ~ (500 / f)^e
  // (PJ_HARP_MOUTHVEXP, 1), so the tract's peak impedance holds. Measured 2026-12-05 (-play, a bend file): with e 1
  // E5 bends -200 c (0: +3 c), but F5 and F#5 lose their -50 c (-50 -> -4, -2 c) and G5-A6, which bend with neither,
  // sound 2-5 dB softer while the ear tries; e 1.5-3 choke the high reeds (-58 dB). Not better as a whole: off.
  static const bool kMouthV = knob("PJ_HARP_MOUTHV", 0) > 0;
  static const double kMouthExp = knob("PJ_HARP_MOUTHVEXP", 1);
  const double ct = kMouthV ? ct_ * std::pow(std::min(1.0, 500 / tractHz_), kMouthExp) : ct_;
  ctNow_ = ct;
  const double mt = 1 / (wt * wt * ct), rt = std::sqrt(mt / ct) / tractQ_;
  // (PJ_HARP_SPEND=1: spent lungs, or full ones drawing, cannot push, the chest's last 5 %. Off:
  // a C major line, all blow notes, ran them empty in 6 s and faded 8 dB, which no player lets
  // happen; the breaths the player takes, below, keep them in range)
  static const bool kSpend = knob("PJ_HARP_SPEND", 0) > 0;
  const double left = !kSpend ? 1.0 : pL_ > 0 ? smooth01(lung_ / 0.05) : pL_ < 0 ? smooth01((1 - lung_) / 0.05) : 1.0;
  ut_ = (ut_ + dt / mt * (pL_ * (1 + throat_) * left - pm_)) / (1 + dt * rt / mt);
  // The slide (pushed in over ~30 ms, back on its spring in ~15: the owner's recording dips 1.5-2 dB
  // going in, 5-6 dB coming out, in 43 ms windows; these give 1.7 and 5.1. PJ_HARP_SLIDEMS,
  // PJ_HARP_SLIDEOUTMS; 20 and 20 before 2026-12-04: 2.9 and 4.7 dB) and the lips.
  static const double kSlideIn = positiveKnob("PJ_HARP_SLIDEMS", 30) * 1e-3, kSlideOut = positiveKnob("PJ_HARP_SLIDEOUTMS", 15) * 1e-3;
  slide_ = std::clamp(slide_ + (slideIn_ ? dt / kSlideIn : -dt / kSlideOut), 0.0, 1.0);
  const double xs = smooth01(slide_);
  // Each row's opening along the travel; both partly open over the middle (the recordings' 1.5-6
  // dB dip, both pitches sounding at once. The overlap 1.2, not 1.0: at 1.0 the cross-fade's
  // deepest point fell to -6.4 dB in a 2 ms envelope, under the recording's dip; at 1.2 the
  // 43 ms dips stay the recording's (in ~1.7, out ~5.0 dB) and the short dip is ~-5.8.)
  static const double kOverlap = positiveKnob("PJ_HARP_SLIDEOVERLAP", 1.2);
  const double row[2] = {std::clamp((0.5 + 0.5 * kOverlap - xs) / kOverlap, 0.0, 1.0),
                         std::clamp((xs - 0.5 + 0.5 * kOverlap) / kOverlap, 0.0, 1.0)};
  for (int h = 0; h < kHoles; ++h) lip_[h] += (lipTarget_[h] - lip_[h]) * std::min(1.0, dt / std::max(lipTau_[h], 1e-3));
  // The reeds of the breath's direction, driven by the mouth against the hands.
  // The windsavers: every reed's slot shut by its valve against the other breath, but on the top holes, whose
  // short reeds would not lift one (research/harmonica.md 2.3: "the top ~4 holes are unvalved"; 10.1 item 4). There
  // the other reed of the chamber is blown open by the same breath (an opening reed: its tongue pushed out of its
  // slot), leaks air past it and swings a little with the note (~1/20 of the speaking reed's swing, BAB98, C11).
  // PJ_HARP_UNVALVED: how many top holes (4; 0: every reed valved, as before 2026-12-05).
  const int kUnvalved = unvalvedHoles();
  double g = 0, k = 0;
  bool blow = false, draw = false;
  bool badDir = dir_ != 0 && dir_ != 1;
  for (int i : active_) {
    Reed& e = reeds_[i];
    const double open = lip_[e.hole] * (diatonic_ ? 1.0 : row[e.row]);
    const double r = kHole / std::max(open * open, 1e-6);
    const double s = e.dir == 0 ? 1 : -1;
    // On a 10-hole diatonic harp every chamber is unvalved: blow and draw reeds share one slot.
    const bool leaks = e.dir != dir_ && (diatonic_ || e.hole >= kHoles - kUnvalved);
    const double sup = e.dir == dir_ ? std::max(s * (pm_ - ph_), 0.0) : leaks ? std::min(s * (pm_ - ph_), 0.0) : 0.0;
    if (sup == 0 && e.r.quiet()) continue;
    e.r.sample(sup, r);
    if (sup > 0) {
      g += 1 / r;
      (e.dir == 0 ? blow : draw) = true;
    } else if (sup < 0) {
      g += 1 / r;  // (the leak: the chamber's way out past the opened partner)
    }
    k += s * e.r.cellPressure() / r;
  }
  if (badDir || (blow && draw)) ++violations_;
  // (PJ_HARP_PARTNER: the ear's reed's swing and its chamber partner's, every 0.1 s)
  static const bool kPartnerDbg = knob("PJ_HARP_PARTNER", 0) > 0;
  if (kPartnerDbg && earReed_ >= 0 && earReed_ < int(reeds_.size()) && (earReed_ ^ 1) < int(reeds_.size())) {
    swingMax_[0] = std::max(swingMax_[0], std::fabs(reeds_[earReed_].r.tip()));
    swingMax_[1] = std::max(swingMax_[1], std::fabs(reeds_[earReed_ ^ 1].r.tip()));
    if (++swingN_ >= int(0.1 * fs2_)) {
      const Reed& er = reeds_[earReed_];
      std::fprintf(stderr, "harmonica: reed %d (hole %d row %d %s) swings %.1f um, its partner %.1f um (%.1f dB)\n",
                   earReed_, er.hole + 1, er.row, er.dir == 0 ? "blow" : "draw", swingMax_[0] * 1e6,
                   swingMax_[1] * 1e6, 20 * std::log10(std::max(swingMax_[1], 1e-12) / std::max(swingMax_[0], 1e-12)));
      swingMax_[0] = swingMax_[1] = 0;
      swingN_ = 0;
    }
  }
  // The ear: the lead reed's swing, its period from upward crossings.
  if (earReed_ >= 0 && earReed_ < int(reeds_.size())) {
    const double z = reeds_[earReed_].r.tip();
    earMean_ += (z - earMean_) * 0.002;
    const double y = z - earMean_;
    earAge_ += 1;
    if (earPrev_ < 0 && y >= 0) {
      const double frac = earPrev_ / (earPrev_ - y);
      const double since = earAge_ - 1 + frac;
      if (since > 8 && since < 2000) earPeriod_ = since;
      earAge_ = 1 - frac;
    }
    earPrev_ = y;
  }
  // The breath's noise (research/harmonica.md 7: about -25 to -35 dB under the tone, -12 to -30 in
  // transitions and chords): the turbulence of the air through the slots and the lips, a flow
  // following the mean flow (5 ms) to the 1.5th power (turbulent sound rising faster than the
  // flow), white noise in a band of ~0.6-5 kHz; radiated as the rest, through the hands
  // (PJ_HARP_NOISE x; 0: none; PJ_HARP_NOISE_HANDS=0: legacy bypass directly differentiated).
  static const double kNoise = knob("PJ_HARP_NOISE", 1.0);
  static const bool kNoiseHands = knob("PJ_HARP_NOISE_HANDS", 1) > 0;
  double un = 0;
  if (kNoise > 0) {
    const double w = noise_.uniform();
    nHp_ += (w - nHp_) * (1 - std::exp(-2 * M_PI * 600 * dt));
    const double hp = w - nHp_;
    const double gn = 1 - std::exp(-2 * M_PI * 5000 * dt);
    nLp1_ += (hp - nLp1_) * gn;
    nLp2_ += (nLp1_ - nLp2_) * gn;
    static const double kRef = 2e-4;  // m^3/s: a mezzo-forte note's mean flow
    un = kNoise * 0.04 * uMean_ * std::sqrt(uMean_ / kRef) * nLp2_;
  }
  // The mouth and the hands (implicit in the holes' conductance: a chord's many open holes).
  pm_ = (pm_ + dt / ctNow_ * (ut_ + g * ph_ + k)) / (1 + dt * g / ctNow_);
  const double a = std::clamp(handA_ * (1 + tremDepth_ * std::sin(tremPh_)), 0.003, 0.045);
  const double mo = kRho * 1.7 / (M_PI * a);                 // the opening's air (a flanged hole)
  static const double kHandQ = positiveKnob("PJ_HARP_HANDQ", 3);
  const double ro = std::sqrt(mo / ch_) / kHandQ;  // radiation and the soft hands' losses
  uo_ = (uo_ + dt / mo * ph_) / (1 + dt * ro / mo);
  ph_ = (ph_ + dt / ch_ * (g * pm_ - k + (kNoiseHands ? un : 0.0) - uo_)) / (1 + dt * g / ch_);
  const double um = g * (pm_ - ph_) - k;
  if (kNoise > 0) uMean_ += (std::fabs(um) - uMean_) * dt / 0.005;
  lung_ = std::clamp(lung_ - um * dt / 3e-3, 0.0, 1.0);  // ~3 L to spend
  // The hand tremolo's flutter: ~6.5 Hz, its period wandering ~12 %.
  tremWander_ += (rng_.sym() - tremWander_) * 2e-4;
  tremPh_ += 2 * M_PI * tremHz_ * (1 + 3 * tremWander_) * dt;
  if (tremPh_ > 2 * M_PI) tremPh_ -= 2 * M_PI;
  handA_ += (handTarget_ - handA_) * std::min(1.0, dt / std::max(handTau_, 1e-3));
  // Radiated at 1 m: the hands' opening, and a little straight through the fingers. Open, the
  // harmonica faces the listener (its covers' backs forward): projected, ~+3.5 dB.
  const double kCup = cuppedRadius(), kOpenA = openRadius();
  // (from the note's own cup: a cup wider for a high note is still the hands round it)
  const double proj = 1 + 0.5 * std::clamp((a - std::max(kCup, cupBase_)) / std::max(kOpenA - kCup, 1e-3), 0.0, 1.0);
  const double unRad = kNoiseHands ? 0.0 : (un - prevUn_);
  double out = proj * kRho / (4 * M_PI) * ((uo_ - prevUo_) + 0.1 * (um - prevUm_) + unRad) * fs2_;
  // (PJ_HARP_BRIGHT_P: soft breath rounds off through the narrow lip/slot gap (~1.5 kHz), hard breath
  // opens wide (~16 kHz) so energy above 2.5 kHz rises monotonically from pp to ff; 0: bypass.)
  static const bool kBrightP = knob("PJ_HARP_BRIGHT_P", 1) > 0;
  if (kBrightP) {
    const double uP = std::clamp((std::fabs(pL_) - 300.0) / 2300.0, 0.0, 1.0);
    const double aP = 1 - std::exp(-2 * M_PI * (1500.0 * fastPow(16000.0 / 1500.0, fastPow(uP, 0.85))) * dt);
    pressLp_ += aP * (out - pressLp_);
    out = pressLp_;
  }
  prevUo_ = uo_;
  prevUm_ = um;
  prevUn_ = un;
  return float(out);
}

float HarmonicaModel::sample() {
  static const double kOut = knob("PJ_HARP_OUT", 1.0);
  if (++refreshCount_ >= 256) {  // (each voice its own count: voices render side by side)
    refreshCount_ = 0;
    refreshActive();
  }
  const float a = step(), b = step();
  double y = kOut * down_.process(a, b);
  // (PJ_HARP_FF_BARK=1, OrchestraReview Keyboards #4: at ff (v >= 90) an acoustic harmonica's reed
  // slot barks with crisp odd-symmetric upper harmonics instead of rounding off; zero DC, 0 below v90.)
  if (!bullet_ && barkDrive_ > 1e-4) {
    const double u = 5.0 * y;
    y += (0.16 * barkDrive_ / 5.0) * fastTanh(u) * std::fabs(u);
  }
  if (bullet_) {
    // Cupped Green Bullet microphone + small tweed tube amp overdrive (OrchestraReview Keyboards #11):
    // 220 Hz HPF -> +6 dB @ 1.35 kHz crystal peak -> 3.4 kHz rolloff -> asymmetric tube soft-clip -> 20 Hz DC blocker.
    static const double kDrive = knob("PJ_HARP_BULLET_DRIVE", 3.2);
    const double hp = bHpB0_ * y + bHpB1_ * bHpX1_ + bHpB2_ * bHpX2_ - bHpA1_ * bHpY1_ - bHpA2_ * bHpY2_;
    bHpX2_ = bHpX1_; bHpX1_ = y; bHpY2_ = bHpY1_; bHpY1_ = hp;
    const double pk = bPkB0_ * hp + bPkB1_ * bPkX1_ + bPkB2_ * bPkX2_ - bPkA1_ * bPkY1_ - bPkA2_ * bPkY2_;
    bPkX2_ = bPkX1_; bPkX1_ = hp; bPkY2_ = bPkY1_; bPkY1_ = pk;
    bLp_ += bLpA_ * (pk - bLp_);
    const double x = kDrive * bLp_;
    // Strictly monotonic asymmetric tube soft-clip (DC-biased tanh, followed by the 20 Hz DC blocker);
    // PJ_HARP_BULLET_MONO=0 restores the legacy non-monotonic tanh(x + 0.14*x*x) for A/B comparison.
    static const bool kMonoClip = knob("PJ_HARP_BULLET_MONO", 1) > 0;
    const double shaped = kMonoClip ? (fastTanh(x - 0.14) + fastTanh(0.14)) : fastTanh(x + 0.14 * x * x);
    const double sat = shaped / std::max(0.5, 0.55 * kDrive);
    bDcY_ = sat - bDcX_ + bDcA_ * bDcY_;
    bDcX_ = sat;
    y = bDcY_;
  }
  last_ = float(y);
  return finish(last_);
}

// --- The player.

HarmonicaPlayer::HarmonicaPlayer(HarmonicaModel& m) : Performer(m), m_(m) {}

// The breath for a velocity (Pa): ~300 at the softest to ~2.7 kPa (research/harmonica.md §8,
// §10.3), ~+3.5 dB from v96 to v127. The breath controller adds no more: past ~3 kPa a reed
// chokes, and the player feels it and holds back.
double HarmonicaPlayer::pressure(int vel) const {
  if (breathLevel_ >= 0) return 300 * fastPow(9.0, 1.08 * breathLevel_);  // (CC 2 at 127: 3.2 kPa asked, ~2.94 given)
  const double v = std::clamp(vel / 127.0 + breathCtl_, 0.0, 1.0);
  return 300 * fastPow(9.0, v);
}

bool HarmonicaPlayer::breathController(double x) {
  static const bool kOn = knob("PJ_HARP_CC2", 1) > 0;
  if (!kOn) return false;
  breathLevel_ = std::clamp(x, 0.0, 1.0);
  return true;
}

void HarmonicaModel::seed(unsigned s) {
  Tube::seed(s);
  static const bool kOwn = knob("PJ_HARP_NOISESEED", 1) > 0;
  if (kOwn) noise_.reseed(streamSeed(Stream::kHarmonicaNoise, s));
}

void HarmonicaPlayer::setBlues(bool on, int keyShift) {
  m_.setDiatonic(on, keyShift);
  hole_ = std::min(hole_, m_.holesCount() - 1);
  row_ = 0;
  sounding_.clear();
  if (!held_.empty()) {
    decide(true);
  } else {
    breathing_ = false;
    blowing_ = false;
  }
}

void HarmonicaPlayer::decide(bool attack) {
  sounding_.clear();
  if (held_.empty()) return;
  const double fill = m_.lungFill();
  // The lungs: full, blowing is easier; empty, drawing (+: favours blow).
  const double lungs = 2 * (fill - 0.5);
  const bool dia = m_.diatonic();
  const int nHoles = m_.holesCount();
  const int lo = dia ? 60 + m_.keyShift() : HarmonicaModel::kLo;
  const int hi = dia ? 96 + m_.keyShift() : HarmonicaModel::kHi;
  auto fold = [lo, hi](int m) {
    while (m < lo) m += 12;
    while (m > hi) m -= 12;
    return m;
  };
  auto pickSingle = [&](int midi) -> Place {
    const int m = fold(midi);
    double best = 1e9;
    Place p{0, 0, 0, 0};
    if (dia) {
      // First look for an unbent Richter blow/draw reed, or a hole-reachable draw/blow bend (e.g. 2D/3D/4D/6D blue notes).
      for (int h = 0; h < nHoles; ++h)
        for (int d = 0; d < 2; ++d) {
          const int rn = m_.noteFor(h, 0, d);
          const double maxB = m_.maxBendSt(h, d);
          const int diff = m - rn;  // 0: straight reed; -1..-3: hole bend
          if (diff > 0 || -diff > maxB + 0.05) continue;
          // Prefer unbent notes when available, else bend within hole limit (second position favours 2D/3D/4D bends).
          const double bendPen = diff == 0 ? 0.0 : 2.5 + 1.2 * (-diff);
          const double c = bendPen + (d != dir_ ? (attack ? 1.5 : 10) : 0) - 6 * lungs * (d == 0 ? 1 : -1) +
                           0.3 * std::abs(h - hole_);
          if (c < best) { best = c; p = {h, 0, d, double(diff)}; }
        }
      // Fallback for the 3 overblow-only notes (Eb4, F#5, C#6 in C): under PJ_HARP_OVERBLOW=1
      // (OrchestraReview Keyboards #11), prefer the authentic blow reed 1 semitone below the target
      // (holes 4/5/6 blow overblow) over an arbitrary nearest draw reed; 0 restores prior.
      // (Not yet an overblow, lens review 2026-12-17: the Place carries no bend, so the reed chosen sounds its own
      // pitch, a semitone under the key; and of the three only C#6 meets the test, its C6 blow reed on hole 7 (h 6),
      // where a player overdraws. Eb4 and F#5 are a semitone over a *draw* reed (holes 1 and 5 overblown: the draw
      // reed sounding as an opening reed), which the test's d == 0 leaves to the nearest reed. Needs the opening-reed
      // regime in the model: LensFixes.md, postponed.)
      if (best >= 1e8) {
        static const bool kOverblow = knob("PJ_HARP_OVERBLOW", 1) > 0;
        for (int h = 0; h < nHoles; ++h)
          for (int d = 0; d < 2; ++d) {
            const int rn = m_.noteFor(h, 0, d);
            const bool isOb = kOverblow && d == 0 && m - rn == 1 && h >= 3 && h <= 6;
            const double c = (isOb ? 0.5 : 10.0 * std::abs(m - rn)) + 0.3 * std::abs(h - hole_);
            if (c < best) { best = c; p = {h, 0, d, 0.0}; }
          }
      }
    } else {
      for (int h = 0; h < HarmonicaModel::kHoles; ++h)
        for (int row = 0; row < 2; ++row)
          for (int d = 0; d < 2; ++d) {
            if (HarmonicaModel::noteOf(h, row, d) != m) continue;
            double c = (d != dir_ ? (attack ? 1.5 : 10) : 0) - 8 * lungs * (d == 0 ? 1 : -1) +
                       (row != row_ ? 3 : 0) + 0.3 * std::abs(h - hole_);
            if (c < best) { best = c; p = {h, row, d, 0.0}; }
          }
    }
    return p;
  };
  if (held_.size() == 1) {
    // One line: the place that keeps the breath, then the slide, then the mouth where it is.
    sounding_.push_back({held_[0].midi, pickSingle(held_[0].midi)});
  } else {
    // A chord: one breath. The direction whose notes are louder on average (a bonus for more
    // notes, the lungs' leaning, a little for staying), then the slide most of them want, then
    // the holes: the narrowest span, at most four under the lips.
    struct Opt { int midi, vel; std::vector<Place> at; };
    const int nRows = dia ? 1 : 2;
    double score[2];
    for (int d = 0; d < 2; ++d) {
      int n = 0;
      double sum = 0;
      for (const Held& hn : held_) {
        const int m = fold(hn.midi);
        bool ok = false;
        for (int h = 0; h < nHoles && !ok; ++h)
          for (int row = 0; row < nRows; ++row) ok |= m_.noteFor(h, row, d) == m;
        if (ok) { ++n; sum += hn.vel; }
      }
      score[d] = n ? sum / n + 6 * n + 15 * lungs * (d == 0 ? 1 : -1) + (d == dir_ && !attack ? 5 : 0) : -1e9;
    }
    const int d = score[1] > score[0] ? 1 : 0;
    int bestRow = dia ? 0 : row_, bestN = -1, bestV = -1;
    for (int row = 0; row < nRows; ++row) {
      int n = 0, v = 0;
      for (const Held& hn : held_)
        for (int h = 0; h < nHoles; ++h)
          if (m_.noteFor(h, row, d) == fold(hn.midi)) { ++n; v += hn.vel; break; }
      if (n > bestN || (n == bestN && (v > bestV || (v == bestV && row == row_)))) { bestN = n; bestV = v; bestRow = row; }
    }
    std::vector<Opt> opts;
    for (const Held& hn : held_) {
      Opt o{hn.midi, hn.vel, {}};
      for (int h = 0; h < nHoles; ++h)
        if (m_.noteFor(h, bestRow, d) == fold(hn.midi)) o.at.push_back({h, bestRow, d, 0.0});
      if (!o.at.empty()) opts.push_back(o);
    }
    // The lips' window: four holes; the one that holds the most (by velocity), nearest the mouth.
    // Skip windows holding zero matching notes so soft distant chords are never beaten by an empty nearby window.
    double best = -1e9;
    int bestW = -1;
    for (int w = 0; w + 4 <= nHoles; ++w) {
      double v = 0;
      int hits = 0;
      for (const Opt& o : opts)
        for (const Place& p : o.at)
          if (p.hole >= w && p.hole < w + 4) { v += o.vel; ++hits; break; }
      if (hits == 0) continue;
      v -= 0.5 * std::abs(w + 1.5 - hole_);
      if (v > best) { best = v; bestW = w; }
    }
    if (bestW >= 0) {
      std::vector<bool> used(size_t(nHoles), false);
      for (const Opt& o : opts)
        for (const Place& p : o.at)
          if (p.hole >= bestW && p.hole < bestW + 4 && !used[size_t(p.hole)]) {
            used[size_t(p.hole)] = true;
            sounding_.push_back({o.midi, p});
            break;
          }
    }
    // When no unbent chord note matches (e.g. overlapping diatonic bent/blue notes), play the latest held note
    // via single-note selection rather than leaving player and model desynchronized.
    if (sounding_.empty()) sounding_.push_back({held_.back().midi, pickSingle(held_.back().midi)});
  }
  if (sounding_.empty()) {
    for (int h = 0; h < HarmonicaModel::kHoles; ++h) m_.setLips(h, 0, 0.006);
    m_.setBreath(0);
    return;
  }
  // Verify player's single-breath-direction invariant across all sounding notes.
  for (size_t i = 1; i < sounding_.size(); ++i)
    if (sounding_[i].second.dir != sounding_[0].second.dir) m_.noteViolation();
  dir_ = sounding_[0].second.dir;
  row_ = sounding_[0].second.row;
  hole_ = sounding_[0].second.hole;
  m_.setEar(sounding_.back().second.hole, sounding_.back().second.row, sounding_.back().second.dir);
  // The mouth: the notes' holes open, the tongue on the rest.
  bool open[HarmonicaModel::kHoles] = {};
  for (auto& s : sounding_) open[s.second.hole] = true;
  const bool tongued = attack && tongued_;
  for (int h = 0; h < HarmonicaModel::kHoles; ++h) m_.setLips(h, open[h] ? 1 : 0, tongued ? 0.002 : attack ? 0.004 : 0.006);
  m_.setSlide(row_ == 1);
  applyBreath();
}

// The cup for the highest note sounding (its pitch as played: folded into the compass).
double HarmonicaPlayer::cupNow() const {
  int top = -1;
  for (auto& s : sounding_) top = std::max(top, m_.noteFor(s.second.hole, s.second.row, s.second.dir));
  if (top < 0) return HarmonicaModel::cupFor(0);
  static const bool kCupPitch = knob("PJ_HARP_CUPPITCH", 1) > 0;
  return HarmonicaModel::cupFor(kCupPitch ? tunedHz(top) : 440 * std::exp2((top - 69) / 12.0));
}

// Effective downward bend (<= 0, semitones) combining the hole's auto-bend (diatonic blue notes),
// pitch wheel, and attack scoop, clamped to the hole's physical bend limit when enabled.
double HarmonicaPlayer::bendDownNow() const {
  const double autoB = sounding_.empty() ? 0.0 : sounding_.back().second.bendSt;
  double down = autoB + std::min(2 * roll_, 0.0) + scoop_;
  const int lim = bendLimitMode();
  if ((lim >= 2 || (lim == 1 && m_.diatonic())) && !sounding_.empty()) {
    const Place& p = sounding_.back().second;
    const double cap = m_.maxBendSt(p.hole, p.dir);
    if (down < -cap) down = -cap;
  }
  return down;
}

void HarmonicaPlayer::applyBreath() {
  if (sounding_.empty()) return;
  double v = 0;
  for (auto& s : sounding_)
    for (const Held& h : held_)
      if (h.midi == s.first) {
        // (a held part's accent the attack's: the key's breath for PJ_VELBODY_HOLD, then let go to the body's)
        static const double kHold = knob("PJ_VELBODY_HOLD", 0.04), kTau = knob("PJ_VELBODY_TAU", 0.1);
        const double age = now_ - h.at - kHold;
        v += h.body > 0 ? h.body + (h.vel - h.body) * (age < 0 ? 1.0 : std::exp(-age / kTau)) : h.vel;
        break;
      }
  v /= sounding_.size();
  const double bendSt = 2 * roll_;
  const double down = bendDownNow();
  // Bending, the breath is pushed harder; an upward bend is only a softer breath (a few cents).
  // (the throat's vibrato: a pulse of the breath's pressure at the throat, the larger part of it on a plain note)
  static const double kVibP = knob("PJ_HARP_VIBP", 0.25);  // (at the director's usual depth: ~1.5-2 dB, 5-8 c on a plain note)
  double p = pressure(int(v)) * (1 + 0.3 * std::min(1.0, -down)) * (1 - 0.4 * std::clamp(bendSt / 2, 0.0, 1.0));
  // (... but not past what the reeds stand: a bend's push on a loud note went over 3.1 kPa and B4 at
  // velocity 124, bent, choked to -84 dB. Over the map's top, 2.7 kPa, the player holds back, the breath
  // bending softly to 2.95 kPa at most; the plain notes never reach it. PJ_HARP_PCAP 0: as before.)
  // A soft note from silence speaks at once (OrchestraReview, keyboards 13: A4 at v30 reached -3 dB of its held level
  // only in 355 ms, the reed growing slowly near its threshold): the player sets the reed going with the breath of
  // velocity PJ_HARP_ONSET_VEL (80; 64 reached -3 dB in 166 ms, 95 bloomed 6 dB over the held level) for PJ_HARP_ONSET_MS (40) ms and lets it down to the soft one over
  // PJ_HARP_ONSET_EASE_MS (80) with a raised cosine; louder notes as before. PJ_HARP_ONSET_VEL=0: not.
  {
    static const double kOnVel = knob("PJ_HARP_ONSET_VEL", 80), kOnMs = knob("PJ_HARP_ONSET_MS", 40) * 1e-3, kOnEase = knob("PJ_HARP_ONSET_EASE_MS", 80) * 1e-3;
    const double u = now_ - startAt_;
    const double w = u < kOnMs ? 1.0 : u < kOnMs + kOnEase ? 0.5 + 0.5 * std::cos(M_PI * (u - kOnMs) / kOnEase) : 0.0;
    if (kOnVel > 0 && w > 0) {
      const double floor = pressure(int(kOnVel)) * p / pressure(int(v));  // (the bend's and the scoop's push kept)
      if (floor > p) p += w * (floor - p);
    }
  }
  static const double kCap = knob("PJ_HARP_PCAP", 1);
  if (kCap > 0 && p > 2700) p = 2700 + 250 * std::tanh((p - 2700) / 250);
  static const bool kFfBarkDrive = knob("PJ_HARP_FF_BARK", 1) > 0;
  m_.setBark(kFfBarkDrive ? std::clamp((v - 90.0) / 37.0, 0.0, 1.0) : 0.0);
  m_.setThroat(kVibP * vib_);
  m_.setBreath(dir_ == 0 ? p : -p);
}

void HarmonicaPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, !held_.empty());
  const bool attack = !breathing_;
  // How fast the notes come: a quick passage turns the breath quickly (the recordings' 60-120 ms
  // gaps are a slow line's) and has no time to scoop.
  const double ioi = now_ - noteOnAt_;
  // The chest's pause at a turn: a slow line's 30 ms, hardly any in a quick one (60 ms notes: ~2 ms;
  // 0.2 s: 15 ms; from 0.4 s the full 30). (Before 2026-12-04, PJ_HARP_REVFIX 0: 0.25 x the time
  // between notes, 5-30 ms, never reached: the pause was skipped.)
  // (the breath dies over 0.05 x the time between notes, 3-12 ms, and rises again over 0.1 x, 4-20 ms: a
  // quick line's turn quicker than before 2026-12-04's 0.08 and 0.15, which PJ_HARP_REVFIX 0 keeps; a
  // slow line's the same)
  const bool fix = HarmonicaModel::revFix();
  m_.setReversal(std::clamp((fix ? 0.05 : 0.08) * ioi, 0.003, 0.012),
                 fix ? 0.03 * smooth01(ioi / 0.4) : std::clamp(0.25 * ioi, 0.005, 0.03));
  held_.erase(std::remove_if(held_.begin(), held_.end(), [&](const Held& h) { return h.midi == midi; }), held_.end());
  held_.push_back({midi, velocity, now_, nextBody_ > 0 && nextBody_ != velocity ? nextBody_ : 0});
  nextBody_ = 0;
  note_ = midi;
  vel_ = velocity;
  blowing_ = true;
  noteOnAt_ = now_;
  if (attack) startAt_ = now_;
  endBreath_ = false;
  // The tongue: a hard key builds the breath behind it and lets go; a soft one is a breath attack.
  const double v = velocity / 127.0;
  tongued_ = velocity > 70 || ioi < 0.4;
  const int wasHole = hole_, wasDir = dir_, wasRow = row_;
  m_.setBreathTau(attack ? (tongued_ ? 0.008 : 0.07 - 0.05 * v) : std::clamp((fix ? 0.1 : 0.15) * ioi, 0.004, 0.02));
  decide(attack);
  breathing_ = true;
  // A scoop into the note (the tract starting low): the recordings' most notes, 50-185 c.
  // (Not into a note the slide alone makes, in one breath on one hole: the slide is the move; a
  // scoop's tuned tract fought the new row's reed as it started, an 11 dB dip. PJ_HARP_SLIDESCOOP 1: as before.)
  static const bool kSlideScoop = knob("PJ_HARP_SLIDESCOOP", 0) > 0;
  const bool slideOnly = !attack && hole_ == wasHole && dir_ == wasDir && row_ != wasRow;
  scoop_ = urand() < (attack ? 0.6 : 0.35) * smooth01((ioi - 0.15) / 0.3) ? -(0.5 + 1.3 * urand()) : 0;
  if (slideOnly && !kSlideScoop) scoop_ = 0;
  // The hands close round it; on a long note they may open part-way through. More drama when
  // the others leave the register free.
  static const double kAuto = knob("PJ_HARP_HANDS", 1);  // the player's own hand moves (0: none)
  const double drama = kAuto / (1 + 2 * busy_);
  m_.setHands(cupNow(), 0.05);
  m_.setCupBase(cupNow());
  handsOpen_ = false;
  handOpenAt_ = urand() < 0.45 * drama ? 0.5 + 0.4 * urand() : -1;
  habitTrem_ = urand() < 0.6 * drama ? (0.25 + 0.25 * urand()) * (0.5 + 0.5 * drama) : 0;
  // The throat's vibrato: the director's delay (or ~0.35 s), the wheel's law of coming in; this
  // note's rate a little its own (+-6 %).
  if (attack || ioi > 0.15) {
    bloom_.draw(rng_, vibFrom_ > 0 ? vibFrom_ : 0.35, 0.4, vibFrom_ > 0);
    vibRateK_ = 1 + 0.06 * rng_.sym();
  }
}

void HarmonicaPlayer::noteOff(int midi) {
  held_.erase(std::remove_if(held_.begin(), held_.end(), [&](const Held& h) { return h.midi == midi; }), held_.end());
  // Its hole closes (the others keep theirs: a release never turns the breath).
  for (size_t i = 0; i < sounding_.size(); ++i)
    if (sounding_[i].first == midi) {
      const int h = sounding_[i].second.hole;
      sounding_.erase(sounding_.begin() + i);
      bool still = false;
      for (auto& s : sounding_) still |= s.second.hole == h;
      if (!still && !held_.empty()) m_.setLips(h, 0, 0.006);
      break;
    }
  if (!held_.empty()) {
    if (sounding_.empty()) {  // (only silent notes were left: play them now)
      const int wasHole = hole_, wasDir = dir_, wasRow = row_;
      decide(false);
      // (a legato line's next note, its key pressed before this one let go: the move happens here)
      static const bool kSlideScoop = knob("PJ_HARP_SLIDESCOOP", 0) > 0;
      if (!kSlideScoop && hole_ == wasHole && dir_ == wasDir && row_ != wasRow) scoop_ = 0;
    }
    else applyBreath();
    return;
  }
  offAt_ = now_;
  endBreath_ = true;
  // A short note ends with the tongue (the breath held for the next); a long one with the breath.
  if (now_ - noteOnAt_ < 0.12) {
    for (int h = 0; h < HarmonicaModel::kHoles; ++h) m_.setLips(h, 0, 0.003);
  } else {
    m_.setBreathTau(0.05);
    m_.setBreath(0);
  }
  // The phrase's end: the hands open ("doo-wah"), more with less around. A phrase's last note as the
  // director marks it (research/harmonica.md 10.1 item 7); without a director, a note long enough to end
  // one (none under 0.2 s, the full chance from 0.5 s): a detached line's short notes began with the
  // hands still closing from the last release. PJ_HARP_HANDEND 0: at every release, as before 2026-12-03.
  static const double kAuto = knob("PJ_HARP_HANDS", 1);
  static const bool kEnd = knob("PJ_HARP_HANDEND", 1) > 0;
  const double drama = kAuto / (1 + 2 * busy_);
  const double ends = !kEnd ? 1 : cued_ ? (cue_.v[kCuePhraseEnd] >= 1 ? 1 : 0) : smooth01((now_ - noteOnAt_ - 0.2) / 0.3);
  handOpenAt_ = kAuto > 0 && urand() < (0.35 + 0.65 * drama) * ends ? (now_ - noteOnAt_) + 0.15 * urand() : -1;
}

void HarmonicaModel::nose(double dt, double to, double rate) {
  static const double kOn = knob("PJ_HARP_NOSE", 1);
  if (kOn <= 0) return;
  const double step = kOn * rate * dt / 3.0;  // (L/s of ~3 L)
  lung_ += std::clamp(to - lung_, -step, step);
}

void HarmonicaPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  const double kOpen = openRadius(), kCupped = cuppedRadius();
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double dt = m / fs_;
    tick(dt);
    scoop_ *= std::exp(-dt / 0.025);
    const double drama = 1 / (1 + 2 * busy_);
    // The throat's vibrato (research/harmonica.md 9: the owner's recording 6.0-7.4 Hz, 12-36 c):
    // the director's cue (depth 1 its usual; none without one, the mod wheel being the hands'),
    // 6.7 Hz x its rate. It pulses the breath, and on a bent note the tongue's tuning of the
    // tract with it, which is where the pitch swings most (PJ_HARP_VIBC: cents at depth 1, 22).
    {
      static const double kOn = knob("PJ_HARP_THROATVIB", 1);
      const double depth = kOn * vibDepth_ / 0.05;
      if (depth > 0 && !held_.empty()) {
        vibPh_ += 2 * M_PI * 6.7 * (vibRate_ / 5.0) * vibRateK_ * bloom_.quickAt(now_ - noteOnAt_) * dt;
        if (vibPh_ > 2 * M_PI) vibPh_ -= 2 * M_PI;
        vib_ = std::min(depth, 2.0) * bloom_.envAt(now_ - noteOnAt_) * std::sin(vibPh_);
      } else {
        vib_ = 0;
      }
    }
    if (!held_.empty()) {
      applyBreath();
      // The tract: neutral (~500 Hz, Q 1.2), or tuned ~4 % above the bent pitch of the lead note.
      int lead = held_.back().midi;
      for (auto& s : sounding_) lead = s.first;
      const double down = bendDownNow();
      // (the lead note as its reed plays it: one outside the compass folded by octaves as `decide`
      // folds it, in the piece's tuning, tunedHz. PJ_HARP_BENDAIM 0: the key clamped to 48..98 at equal
      // temperament, as before 2026-12-04: a bent E7 aimed at D7 while E6's reed sounded, and in a
      // maqam every bend off by its note's cents)
      static const bool kAim = knob("PJ_HARP_BENDAIM", 1) > 0;
      double fN = 440 * std::exp2((std::clamp(lead, 48, 98) - 69) / 12.0);
      if (kAim && !sounding_.empty()) {
        const Place& p = sounding_.back().second;
        fN = tunedHz(m_.noteFor(p.hole, p.row, p.dir));
      }
      // Bending, the player tunes the tract above the wanted pitch and listens: too low, the
      // tongue moves the resonance up (the reed pulled less), too high, down (~30 ms).
      static const double kVibC = knob("PJ_HARP_VIBC", 22);
      const double want = fN * std::exp2(down / 12 + kVibC / 1200 * vib_ * smooth01(-down / 0.1));
      if (down < -0.02) {
        const double heard = m_.heardHz();
        if (heard > 0) tractCorr_ = std::clamp(tractCorr_ - std::log(heard / want) * dt / 0.03, -0.1, 0.6);
      } else {
        tractCorr_ = 0.04;
      }
      const double w = smooth01(-down / 0.1);
      const double fT = std::exp(std::log(restHz()) * (1 - w) + (std::log(want) + tractCorr_) * w);
      m_.setTract(fT, restQ() + (10 - restQ()) * std::min(1.0, -down));
    } else if (endBreath_ && now_ - offAt_ > 0.08) {
      m_.setBreathTau(0.05);
      m_.setBreath(0);
      endBreath_ = false;
      breathing_ = false;
      blowing_ = !m_.asleep();
    }
    if (held_.empty() && !endBreath_) breathing_ = false;
    // In a rest, the player breathes through the nose back towards half full (a short rest: a
    // little, a long one: there).
    // In any gap between notes, however short, lungs nearly spent (or nearly full on a run of
    // draws) take a quick sniff (2 L/s: ~0.1 L in a 50 ms gap); in a rest (over 80 ms) the nose
    // brings them back towards half full at ~1 L/s.
    if (held_.empty()) {
      const double fill = m_.lungFill();
      if (fill < 0.35 || fill > 0.8) m_.nose(dt, fill < 0.35 ? 0.6 : 0.5, 2.0);
      else if (now_ - offAt_ > 0.08) m_.nose(dt, 0.55, 1.0);
    }
    // The hands: open on cue (a long note's middle, a phrase's end), over 0.1-0.25 s.
    if (!handsOpen_ && handOpenAt_ >= 0 && now_ - noteOnAt_ > handOpenAt_) {
      handsOpen_ = true;
      m_.setHands(std::max(cupNow(), kCupped + (kOpen - kCupped) * (0.4 + 0.6 * drama)), 0.1 + 0.15 * urand());
    }
    // The tremolo: CC1 (-seq wheel or modwheel, PJ_HARP_MODWHEEL=1), or the player's habit on a long note (after ~0.35 s).
    static const bool kMod = knob("PJ_HARP_MODWHEEL", 1) > 0;
    const double held = now_ - noteOnAt_;
    const double habit = !held_.empty() && held > 0.35 ? habitTrem_ * smooth01((held - 0.35) / 0.4) : 0;
    m_.setTremolo(std::max(std::max(flutter_, kMod ? modWheel_ : 0.0), habit), 6.5);
    static const bool kDebug = knob("PJ_HARP_DEBUG", 0) > 0;
    if (kDebug && int(now_ * 1000) % 10 == 0)
      say(stderr, "%.3f hole %d row %d held %zu snd %zu dir %d pL %.0f bdir %d scoop %.2f corr %.2f heard %.0f lung %.2f\n", now_, hole_, row_, held_.size(),
                   sounding_.size(), dir_, m_.breath(), m_.breathDir(), scoop_, tractCorr_, m_.heardHz(), m_.lungFill());
    m_.process(out + i, m);
  }
  if (held_.empty() && !endBreath_) blowing_ = !m_.asleep();
}

}  // namespace pajupilli
