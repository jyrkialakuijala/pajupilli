#include "lead.h"
#include "director.h"
#include "popmode.h"
#include "vmath.h"
#include "detune.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <numeric>
#include <string>
#include <vector>

#include "glass_data.h"
#include "knob.h"
#include "songclock.h"
#include "maqam.h"

namespace pajupilli {

// The scat's vowels, a (open), u, i, e: formants (adult, between a man's and a woman's) and levels.
static const double kScatV[4][4] = {{800, 1250, 2650, 3500}, {330, 780, 2300, 3300},
                                    {290, 2250, 2950, 3600}, {460, 1900, 2600, 3500}};
static const double kScatG[4][4] = {{1.0, 0.9, 0.45, 0.25}, {1.0, 0.35, 0.12, 0.08},
                                    {0.8, 0.5, 0.45, 0.3}, {1.0, 0.65, 0.4, 0.25}};

namespace {

constexpr double kBoltzmannQ = 8.617333e-5;  // k / q (V/K)
double thermalVoltage(double tempC) { return kBoltzmannQ * (tempC + 273.15); }
const double kVT25 = thermalVoltage(25.0);

// (the table of the ladder's tanh, 2^(k/64): kExp2Tab of src/vmath.h)
const double kInvTanh16 = 1 / std::tanh(1.6);  // (the bell's rounded ramps: bellSine)
// tanh for the ladder's pairs and the OTA (eleven a sample, each waiting for the one before:
// the sample's time is their chain), inline and without a branch: tanh(x) = (e - 1) / (e + 1),
// e = exp(2 x) as 2^(k/64) from the table times a short polynomial of the rest (|r| < ln 2 /
// 128). Within ~2e-16 of tanh in absolute terms (the library's exp gave the same); a NaN stays
// a NaN. The argument comes unscaled, x = a s2 / 2, with |a| held under lim (x under 19) and
// sk = s2 64 / ln 2: the table's index is then ready one multiplication sooner.
inline double ladderTanh(double a, double lim, double s2, double sk) {
  if (__builtin_expect(!std::isfinite(a), 0)) return a;
  a = std::min(std::max(a, -lim), lim);
  const double z = a * s2;
  const double kd = std::nearbyint(a * sk);
  if (__builtin_expect(!std::isfinite(kd), 0)) return a;
  const double r = z - kd * (M_LN2 / 64);
  const int64_t ki = int64_t(kd);
  const uint64_t bits = kExp2Tab[ki & 63] + (uint64_t(ki >> 6) << 52);
  double s;
  std::memcpy(&s, &bits, sizeof s);
  const double r2 = r * r;
  const double q = r + r2 * ((0.5 + r * (1.0 / 6)) + r2 * (1.0 / 24 + r * (1.0 / 120)));
  const double em1 = (s - 1) + s * q;
  return em1 / (em1 + 2);
}
// sin(2 pi p) for a phase p in 0..1 (the chorus's slow LFOs, two a sample): folded to a quarter
// turn, its series to x^15 (within 1e-11).
inline double sinTurn(double p) {
  const double t = p - 0.5, a = std::fabs(t);
  const double x = 2 * M_PI * std::min(a, 0.5 - a), x2 = x * x;
  const double y = x * (1 + x2 * (-1.0 / 6 + x2 * (1.0 / 120 + x2 * (-1.0 / 5040 + x2 * (1.0 / 362880 + x2 * (-1.0 / 39916800 +
                   x2 * (1.0 / 6227020800.0 + x2 * (-1.0 / 1307674368000.0))))))));
  return std::copysign(y, -t);
}

// Every note is just a control voltage: no fingerings.
// (128: as many as any compass here can index, written lo..hi; the plain circuits span 85 keys.)
const NoteInfo kLeadNotes[128] = {
#define N {"", 1}
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
    N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N, N,
#undef N
};
const Design kLeadSawDesign = {nullptr, 0, nullptr, 0, kLeadNotes, 0, 0, false, nullptr, 0, {}, {}};

}  // namespace

// The board a synthesizer's voices share: one per patch (a part's voices, and every part on that
// patch: one instrument), or an isolated local board for LeadPlayer::setRide() probes.
struct LeadBoard {
  struct V {
    bool on = false;
    double level = 0, iout = 0, slope = 0, inbox = 0, inboxBase = 0;
  };
  std::vector<V> v;
  int firstActive = -1;
  double rail = 15, sumIout = 0, sumSlope = 0, broadcastQ = 0, rise = 0, t = 0, hum = 0;
  void recomputeFirst() {
    firstActive = -1;
    for (size_t i = 0; i < v.size(); ++i)
      if (v[i].on) { firstActive = int(i); return; }
  }
  int join() {
    for (size_t i = 0; i < v.size(); ++i)
      if (!v[i].on) {
        v[i] = V();
        v[i].on = true;
        v[i].inboxBase = broadcastQ;
        if (firstActive < 0 || int(i) < firstActive) firstActive = int(i);
        return int(i);
      }
    v.push_back(V());
    v.back().on = true;
    v.back().inboxBase = broadcastQ;
    const int idx = int(v.size()) - 1;
    if (firstActive < 0) firstActive = idx;
    return idx;
  }
  void leave(int i) {
    if (i < 0 || size_t(i) >= v.size()) return;
    sumIout -= v[i].iout;
    sumSlope -= v[i].slope;
    v[i] = V();
    while (!v.empty() && !v.back().on) v.pop_back();
    if (v.empty()) { sumIout = sumSlope = 0; firstActive = -1; return; }
    if (!std::isfinite(sumIout) || !std::isfinite(sumSlope)) {
      sumIout = sumSlope = 0;
      for (const V& x : v)
        if (x.on) { sumIout += x.iout; sumSlope += x.slope; }
    }
    if (i == firstActive) recomputeFirst();
  }
  // A reset: voice i's output jumps by dv; every other summing node gets Cx dv in O(1)
  // (0.1 pF to all voices via broadcastQ minus self, plus extra 0.4 pF to adjacent neighbours).
  void reset(int i, double dv, double scale) {
    if (!std::isfinite(dv) || !std::isfinite(scale) || i < 0 || size_t(i) >= v.size()) return;
    dv = std::clamp(dv, -30.0, 30.0);  // physical +-15 V rail swing ceiling
    const double far = scale * 0.1e-12 * dv;
    const double extra = scale * 0.4e-12 * dv;
    broadcastQ += far;
    v[size_t(i)].inbox -= far;
    if (i > 0 && v[size_t(i - 1)].on) v[size_t(i - 1)].inbox += extra;
    if (size_t(i + 1) < v.size() && v[size_t(i + 1)].on) v[size_t(i + 1)].inbox += extra;
  }
  double take(int i) {
    if (i < 0 || size_t(i) >= v.size()) return 0.0;
    V& x = v[size_t(i)];
    const double q = x.inbox + (broadcastQ - x.inboxBase);
    x.inbox = 0;
    x.inboxBase = broadcastQ;
    return std::isfinite(q) ? q : 0.0;
  }
  void setSlope(int i, double s) {
    if (i < 0 || size_t(i) >= v.size()) return;
    s = std::isfinite(s) ? std::clamp(s, -1e9, 1e9) : 0.0;
    sumSlope += s - v[size_t(i)].slope;
    v[size_t(i)].slope = s;
    if (!std::isfinite(sumSlope)) {
      sumSlope = 0;
      for (const V& x : v)
        if (x.on && std::isfinite(x.slope)) sumSlope += x.slope;
    }
  }
  double slopeCurrent(int i, double scale) const {
    if (!std::isfinite(scale) || i < 0 || size_t(i) >= v.size()) return 0.0;
    double a = 0.1e-12 * (sumSlope - v[size_t(i)].slope);
    if (i > 0 && v[size_t(i - 1)].on) a += 0.4e-12 * v[size_t(i - 1)].slope;
    if (size_t(i + 1) < v.size() && v[size_t(i + 1)].on) a += 0.4e-12 * v[size_t(i + 1)].slope;
    const double r = scale * a;
    return std::isfinite(r) ? r : 0.0;
  }
  void output(int i, double iout) {
    if (i < 0 || size_t(i) >= v.size()) return;
    // Clamp to physical +-15 V rail into 1 kohm load so pre-overflow spikes cannot poison sumIout (T3c23534d).
    iout = std::isfinite(iout) ? std::clamp(iout, -15.0e-3, 15.0e-3) : 0.0;
    sumIout += iout - v[size_t(i)].iout;
    v[size_t(i)].iout = iout;
    if (!std::isfinite(sumIout)) {
      sumIout = 0;
      for (const V& x : v)
        if (x.on && std::isfinite(x.iout)) sumIout += x.iout;
    }
  }
  // The hum, once in the mix: the board's one output stage picks it up, so only its first active voice carries it.
  double humOf(int i) const { return i >= 0 && i == firstActive ? hum : 0.0; }
  // Once per control block, by the first active voice: the rail, heat, hum.
  void update(int i, double dt, double scale) {
    if (i != firstActive || !std::isfinite(dt) || dt < 0) return;
    const double sc = std::isfinite(scale) ? std::max(0.0, scale) : 0.0;
    t = std::fmod(t + dt, 0.02);
    double load = 0;
    for (const V& x : v)
      if (x.on && std::isfinite(x.level)) load += std::clamp(x.level, 0.0, 2.0);
    load = std::min(load, 16.0);  // physical PCB supply ceiling
    // The rectifier's ripple (50 Hz mains, full wave), what the regulator leaves of it.
    const double ripple = 0.5e-3 * (std::fabs(std::sin(2 * M_PI * 50 * t)) - 2 / M_PI);
    rail = std::max(12.0, 15.0 - sc * (0.3 * 5e-3 * load + ripple));
    if (!std::isfinite(rise)) rise = 0.0;
    rise = std::clamp(rise + (sc * 0.6 * load - rise) * std::min(dt / 40.0, 1.0), 0.0, 25.0);
    const double w = 2 * M_PI * 50 * t;
    hum = sc * 6e-5 * (std::sin(w) + 0.5 * std::sin(3 * w) + 0.25 * std::sin(5 * w));
  }
};

namespace {
struct BoardEntry {
  std::string name;
  LeadBoard board;
};
std::deque<BoardEntry>& boardEntries() {
  static std::deque<BoardEntry> b;  // (a deque: each BoardEntry stays where it is as others are added)
  return b;
}
LeadBoard* boardFor(const char* name, int& ixOut) {
  static std::mutex m;
  std::lock_guard<std::mutex> lock(m);
  auto& entries = boardEntries();
  for (size_t i = 0; i < entries.size(); ++i)
    if (entries[i].name == name) {
      ixOut = int(i);
      return &entries[i].board;
    }
  entries.emplace_back();
  entries.back().name = name;
  ixOut = int(entries.size()) - 1;
  return &entries.back().board;
}

double pipeShape(int mode, double h) {
  static constexpr double kBeta[3] = {4.7300, 7.8532, 10.9956};
  static constexpr double kSig[3] = {0.98250, 1.00078, 0.99997};
  const double b = kBeta[mode] * h;
  return 0.5 * (std::cosh(b) + std::cos(b) - kSig[mode] * (std::sinh(b) + std::sin(b)));
}

void leadKnobWarnOnce(const char* name, const char* val, const char* what) {
  static std::mutex mu;
  static std::set<std::string> said;
  std::lock_guard<std::mutex> lock(mu);
  if (said.insert(name).second)
    std::fprintf(stderr, "%s=%s: not %s: the default used\n", name, val ? val : "", what);
}

}  // namespace

LeadBoard& Lead::board() { return *board_; }
const LeadBoard& Lead::board() const { return *board_; }

// pad-metallic's highest pipe: its tuning on each key, fixed per key (a hash
// of it), between 1 and 3: over 16 mostly (60 %), else over 12 or 10; the
// numerator a prime mostly (80 %), else an odd composite: 17/16, 19/16,
// 29/16, 37/16, 17/12, 23/10 ...
static double pipeTopRatio(int key) {
  static const auto table = [] {
    std::array<double, 128> t{};
    auto isPrime = [](int n) {
      if (n < 2) return false;
      for (int d = 2; d * d <= n; ++d)
        if (n % d == 0) return false;
      return true;
    };
    for (int k = 0; k < 128; ++k) {
      Rng r((uint64_t(1) << 32) | uint64_t(k));  // (kept: src/rng.h)  // (a stream per key)
      auto u01 = [&r] { return r.unit(); };
      const double ud = u01();
      const int den = ud < 0.6 ? 16 : ud < 0.8 ? 12 : 10;
      const bool prime = u01() < 0.8;
      std::vector<int> nums;  // numerators n with 1 < n / den < 3
      for (int n = den + 1; n < 3 * den; ++n)
        if (n % 2 == 1 && isPrime(n) == prime && std::gcd(n, den) == 1) nums.push_back(n);
      t[k] = double(nums[std::min(nums.size() - 1, size_t(u01() * nums.size()))]) / den;
    }
    return t;
  }();
  return table[std::clamp(key, 0, 127)];
}

// The GM synth leads (81-88): one core and one ladder each, and between
// them each its own sound circuit (research/synth_leads.md section 4).
const LeadPatch kPatches[] = {
    // 82 Sawtooth: the ramp alone.
    [] { LeadPatch p{"lead-saw"}; p.velCut = 22; p.velBal = true; return p; }(),
    // 81 Square: a comparator on the ramp; its threshold swept slowly by its
    // own triangle: hollow, odd harmonics, moving. Under PJ_LEAD_SQ_SYM=1
    // (OrchestraReview Electric #10), centred tightly about 50 % (49.3..50.7 %)
    // so even harmonic h2 stays well below -25 dB at C4 (0: prior +-1.5 %).
    [] { LeadPatch p{"lead-square"}; p.saw = 0; p.pulse = 1; p.pwm = knob("PJ_LEAD_SQ_SYM", 1) > 0 ? 0.007 : 0.015;
         p.cutoff = 6; p.fltEnv = 0.7; p.velCut = 22; p.velBal = true; p.ampD = 0.4; p.ampS = 0.8; return p; }(),
    // 83 Calliope: the ramp rectified into a triangle, a differential pair
    // rounds it into a near-sine; breath from a junction's noise, its band
    // through a delay-line comb at the note's period (pitched breath, as a
    // pipe's); a slow wobble of the pitch (a steam pipe's pressure).
    // (A harder key blows it harder: velShape, PJ_CALLIOPE_VEL.)
    [] { LeadPatch p{"lead-calliope"}; p.saw = 0; p.sine = 1; p.breath = 0.35; p.comb = 0.9; p.wobble = 4; p.velShape = 2.0; p.velCut = 14;
         p.ampA = 0.025; p.ampD = 0.5; p.ampS = 0.9; p.cutoff = 0; p.fltEnv = 0.2; p.resScale = 0.3; return p; }(),
    // 84 Chiff: a mellow tone (the sine and a little pulse), and at each
    // attack a resonant filter a few octaves up pinged by a noise burst.
    [] { LeadPatch p{"lead-chiff"}; p.saw = 0.15; p.sine = 0.8; p.pulse = 0.25; p.pw = 0.3; p.chiff = 1;
         p.breath = 0.08; p.comb = 0.6; p.ampA = 0.006; p.ampD = 0.3; p.ampS = 0.8; p.cutoff = -3;
         p.fltEnv = 0.3; p.resScale = 0.5; return p; }(),
    // 85 Charang: two cores 7 c apart (they beat), an asymmetric diode
    // overdrive (compressed, sustaining), a mid scoop after it.
    [] { LeadPatch p{"lead-charang"}; p.second = 1; p.detune = 0.07; p.drive = 1; p.notch = 1;
         p.ampA = 0.003; p.ampD = 0.8; p.ampS = 0.85; p.cutoff = 3; p.fltEnv = 0.6; p.resScale = 0.6;
         if (knob("PJ_SYNTH_CUTBAL", 1) > 0) { p.velCut = 10; p.velBal = true; } return p; }(),
    // 86 Voice: a narrow (glottal) pulse and the ramp into four formant
    // band-passes, "oo" for a soft key to "ah" for a hard one; breath through
    // them too; a bucket-brigade chorus after the amplifier.
    [] { LeadPatch p{"lead-voice"}; p.saw = 0.6; p.pulse = 0.7; p.pw = 0.18; p.formants = 1; p.breath = 0.12;
         p.chorus = 1; p.chorusHz = 0.85; p.ampA = 0.035; p.ampD = 0.5; p.ampS = 0.9; p.cutoff = 18; p.fltEnv = 0.15;
         p.resScale = 0.2; return p; }(),
    // 87 Fifths: a second core pre-set 3 c under a just fifth, pulled onto 3:2
    // by soft sync from the first core's reset (every second reset finds it
    // near its top); a sine wavefolder on the pair.
    [] { LeadPatch p{"lead-fifths"}; p.second = 0.8; p.secondSemis = 12 * std::log2(1.5) - 0.03; p.syncWin = 0.04;
         p.fold = 1; if (knob("PJ_SYNTH_CUTBAL", 1) > 0) { p.velCut = 14; p.velBal = true; } return p; }(),
    // 88 Bass + Lead: the 1985 Italian DCO synth's way (research/bass_lead.md 5, 6): two staircase
    // oscillators on two clocks the voices share, 4 c apart; the lead, 8', a saw and a pulse switched
    // together (35 % under a soft key, 15 % under a hard one); the bass, 16', a saw and the folded triangle,
    // loud; at 20 mV (all four) into the ladder, clean, and so to the amplifier. The key's speed opens the filter.
    [] { LeadPatch p{"lead-bass+lead"}; p.saw = 0; p.fusion = 0.25; p.makeup = 4;
         p.osc[0] = {0, -2, 1.0, 0, -1.2, true, 0.35, 0.15}; p.osc[1] = {-12, 2, 1.0, 1.24, 0, true};
         p.osc[1].twin = true;
         p.osc[1].triWarp = 0.5;  // (the triangle's 62 steps each wandering in length: the owner, "organic, analog")
         p.ampA = 0.002; p.ampD = 0.4; p.ampS = 0.85; p.cutoff = 10; p.fltEnv = 1.3; p.fltA = 0.002; p.fltD = 0.35;
         p.fltS = 0.3; p.resScale = 0.6; p.relMul = 0.4;
         if (knob("PJ_SYNTH_CUTBAL", 1) > 0) { p.velCut = 22; p.velBal = true; } return p; }(),
    // ... the same, its triangle still (the owner, 2026-11-29: "like I remember crumar bit 01 sound").
    [] { LeadPatch p{"lead-bass+lead-nolfo"}; p.saw = 0; p.fusion = 0.25; p.makeup = 4;
         p.osc[0] = {0, -2, 1.0, 0, -1.2, true, 0.35, 0.15}; p.osc[1] = {-12, 2, 1.0, 1.24, 0, true};
         p.osc[1].twin = true;
         p.ampA = 0.002; p.ampD = 0.4; p.ampS = 0.85; p.cutoff = 10; p.fltEnv = 1.3; p.fltA = 0.002; p.fltD = 0.35;
         p.fltS = 0.3; p.resScale = 0.6; p.relMul = 0.4; return p; }(),
    // The synth versions of the acoustic families (GM 39, 40, 51, 52, 55, 63, 64).
    // 39 Synth Bass 1, the plain, round one (research/synth_bass.md 7): one counter's saw and its folded triangle (the 62
    // LFOs, left and right), begun with the key; a second saw on a clock of its own 4 c up, quiet, for the
    // movement; a short filter pluck. No octave under: the keys go down to 20.
    [] { LeadPatch p{"synth-bass-1"}; p.saw = 0; p.fusion = 0.5; p.makeup = 7.2;
         p.osc[0] = {0, 4, 0.14, 0, 0}; p.osc[1] = {0, 0, 0.6, 1.0, 0, true};
         p.osc[1].twin = true; p.osc[1].triWarp = 0.5; p.osc[1].atKey = 0;
         p.ampA = 0.001; p.ampD = 0.7; p.ampS = 0.15; p.cutoff = -13; p.velCut = 22; p.velBal = true; p.fltEnv = 1.9; p.fltA = 0.0015; p.fltD = 0.18;
         p.fltS = 0.08; p.resScale = 0.8; p.relMul = 0.4; return p; }(),
    // 40 Synth Bass 2, the rubbery one: a pulse, narrower under a harder key, its edge wandering (32 LFOs), and the folded
    // triangle (62, left and right) on one clock, begun with the key; a resonant filter that opens a little later than the
    // amplifier; a short glide on a slur.
    [] { LeadPatch p{"synth-bass-2"}; p.saw = 0; p.fusion = 0.5; p.makeup = 3.54; p.glide = 0.025; p.accent = 1;
         p.osc[0] = {0, 0, 0, 0, -0.8, true, 0.42, 0.2}; p.osc[1] = {0, 0, 0, 0.8, 0, true};
         p.osc[0].warp = 0.06; p.osc[0].atKey = 0.5;
         p.osc[1].twin = true; p.osc[1].triWarp = 0.5; p.osc[1].atKey = 0.5;
         p.ampA = 0.001; p.ampD = 0.5; p.ampS = 0.35; p.cutoff = -13; p.velCut = 22; p.velBal = true; p.fltEnv = 1.6; p.fltA = 0.003; p.fltD = 0.22;
         p.fltS = 0.08; p.resScale = 1.25; p.relMul = 0.4; return p; }(),
    // The clean ones, as both were until 2026-11-30: steady, no LFOs, the same from note to note, for a line that is busy itself
    // (the director's choice, bassLine; research/synth_bass.md 8). 1: the ramp and its octave below (/2), a low
    // cutoff that a fast filter envelope snaps open, resonant. 2: a narrow pulse ring-modulated by its octave square, a sine.
    [] { LeadPatch p{"synth-bass-1-clean"}; p.sub = 0.7; p.ampA = 0.002; p.ampD = 0.6; p.ampS = 0.7; p.cutoff = -12;
         p.velCut = 22; p.velBal = true; p.fltEnv = 1.6; p.fltA = 0.002; p.fltD = 0.12; p.fltS = 0.05; p.resScale = 1.2; p.relMul = 0.4; return p; }(),
    [] { LeadPatch p{"synth-bass-2-clean"}; p.saw = 0; p.pulse = 0.8; p.pw = 0.3; p.sine = 0.6; p.ring = 0.5;
         p.drive = 0.25; p.ampA = 0.002; p.ampD = 0.4; p.ampS = 0.6; p.cutoff = -6; p.velCut = 22; p.velBal = true; p.fltEnv = 1.2; p.fltA = 0.003;
         p.fltD = 0.2; p.fltS = 0.1; p.relMul = 0.4; return p; }(),
    // 51 Synth Strings 1: two cores 12 c apart and a swept pulse, a slow bow
    // (attack), a long release, the bucket-brigade ensemble (chorus).
    [] { LeadPatch p{"synth-strings-1"}; p.second = 1; p.detune = 0.12; p.pulse = 0.5; p.pwm = 0.2; p.chorus = 1;
         p.ampA = 0.28; p.ampD = 1.0; p.ampS = 0.95; p.cutoff = 0; p.fltEnv = 0.3; p.fltA = 0.3; p.fltD = 1;
         p.fltS = 0.6; p.resScale = 0.3; p.relMul = 3; return p; }(),
    // 52 Synth Strings 2: brighter, quicker: the cores 20 c apart, no pulse.
    [] { LeadPatch p{"synth-strings-2"}; p.second = 1; p.detune = 0.2; p.chorus = 1; p.ampA = 0.12; p.ampD = 1.0;
         p.ampS = 0.95; p.cutoff = 8; p.tap = 0.5; p.fltEnv = 0.4; p.fltA = 0.12; p.fltD = 1; p.fltS = 0.5; p.resScale = 0.4;
         p.relMul = 2; return p; }(),
    // 55 Synth Voice: a scat singer. The formant bank sings a syllable on each
    // attack (da, du, bi, dei, ba, bu, bei ...: the vowel from the key's speed),
    // breathy, through the ensemble.
    [] { LeadPatch p{"synth-voice"}; p.saw = 0.5; p.pulse = 0.8; p.pw = 0.15; p.formants = 1; p.scat = 1;
         p.breath = 0.5; p.chorus = 0.8; p.chorusHz = 0.85; p.ampA = 0.01; p.ampD = 0.7; p.ampS = 0.85; p.cutoff = 18; p.velCut = 12; p.fltEnv = 0.1;
         p.resScale = 0.2; p.relMul = 1.2; return p; }(),
    // 63 Synth Brass 1: two cores 6 c apart; the filter opens slower than the
    // amplifier speaks, overshoots and settles (the "bwah").
    [] { LeadPatch p{"synth-brass-1"}; p.second = 1; p.detune = 0.06; p.ampA = 0.012; p.ampD = 0.5; p.ampS = 0.85;
         p.cutoff = -8; p.tap = 1; p.tapDb = -0.9; p.fltEnv = 1.6; p.fltA = 0.06; p.fltD = 0.35; p.fltS = 0.45; p.resScale = 0.5;
         if (knob("PJ_SYNTH_CUTBAL", 1) > 0) { p.velCut = 20; p.velBal = true; } return p; }(),
    // 64 Synth Brass 2: the ramp and a wide pulse, softer and slower.
    [] { LeadPatch p{"synth-brass-2"}; p.pulse = 0.6; p.pw = 0.4; p.ampA = 0.025; p.ampD = 0.6; p.ampS = 0.85;
         p.cutoff = -10; p.fltEnv = 1.3; p.fltA = 0.11; p.fltD = 0.5; p.fltS = 0.5; p.resScale = 0.4;
         if (knob("PJ_SYNTH_CUTBAL", 1) > 0) { p.velCut = 16; p.velBal = true; } return p; }(),
    // 118 Melodic Tom, as it was until 2026-12-04 (-inst melodic-tom-circuit; now a set of
    // concert toms, src/tom.cc): the sine, its pitch falling from a few semitones above; the
    // stick's noise; it dies away held.
    [] { LeadPatch p{"melodic-tom-circuit"}; p.saw = 0; p.sine = 1; p.chiff = 0.6; p.ampA = 0.001; p.ampD = 0.35;
         p.ampS = 0; p.cutoff = 12; p.fltEnv = 0.5; p.fltA = 0.001; p.fltD = 0.1; p.fltS = 0; p.resScale = 0.2;
         p.pitchEnv = 4; p.pitchTau = 0.12; p.relMul = 0.5; return p; }(),
    // 119 Synth Drum: the analog drum: a triangle-sine swept down an octave in
    // ~50 ms through a resonant filter, a noise burst on top.
    [] { LeadPatch p{"synth-drum"}; p.saw = 0.1; p.sine = 1; p.chiff = 1; p.ampA = 0.0007; p.ampD = 0.22; p.ampS = 0;
         p.cutoff = 6; p.fltEnv = 1.2; p.fltA = 0.001; p.fltD = 0.06; p.fltS = 0; p.resScale = 0.8; p.pitchEnv = 12;
         p.pitchTau = 0.045; p.relMul = 0.4; return p; }(),
    // The pads (GM 89-96): slow to speak, slow to let go; the same core and
    // ladder, each its own circuit.
    // 89 New Age: a warm sine-and-ramp pad, and on each attack a bell: the
    // core's sine ring-modulated by a second core 2.76 x above (its partials
    // at 3.76 and 1.76 x the note: a struck metal bar's), dying in ~1.6 s.
    [] { LeadPatch p{"pad-new-age"}; p.saw = 0.25; p.sine = 0.8; p.bell = 0.9; p.secondSemis = 12 * std::log2(2.76);
         p.bellTau = 1.6; p.chorus = 0.8; p.ampA = 0.18; p.ampD = 1.5; p.ampS = 0.85; p.cutoff = 0; p.fltEnv = 0.3;
         p.fltA = 0.2; p.fltD = 1.5; p.fltS = 0.5; p.resScale = 0.3; p.relMul = 2.5; return p; }(),
    // 90 Warm: two cores 8 c apart, ramp, sine and the octave below, a low
    // cutoff, through a saturating output transformer, and the chorus.
    [] { LeadPatch p{"pad-warm"}; p.second = 0.9; p.detune = 0.08; p.saw = 0.7; p.sine = 0.6; p.sub = 0.3; p.xfmr = 1;
         p.chorus = 0.9; p.ampA = 0.35; p.ampD = 2; p.ampS = 0.9; p.cutoff = -6; p.fltEnv = 0.4; p.fltA = 0.5;
         p.fltD = 2; p.fltS = 0.6; p.resScale = 0.35; p.relMul = 3; return p; }(),
    // 91 Polysynth: a swept pulse, the ramp and the octave below, an RC high-
    // pass taking the mud out before the ladder, an envelope that opens it,
    // the chorus (the 1980s poly's single-chip voice).
    [] { LeadPatch p{"pad-polysynth"}; p.pulse = 0.6; p.pwm = 0.18; p.sub = 0.4; p.hpf = 140; p.chorus = 1; p.chorusHz = 0.85;
         p.ampA = 0.015; p.ampD = 0.9; p.ampS = 0.75; p.cutoff = 2; p.tap = 1; p.tapDb = -0.8; p.fltEnv = 1.0; p.fltA = 0.01; p.fltD = 0.6;
         p.fltS = 0.35; p.resScale = 0.5; p.relMul = 1.6;
         if (knob("PJ_SYNTH_CUTBAL", 1) > 0) { p.velCut = 8; p.velBal = true; } return p; }(),
    // 92 Choir: not a circuit: three singers per key, each a vocal tract as
    // puhuja's (src/singer.h) on a glottis at the note's pitch, singing aah,
    // eeh, iih, ooh or uuh (the brightness knob: dark u .. bright i); the air
    // knob their breath. Slow to swell, slow to let go.
    [] { LeadPatch p{"pad-choir"}; p.singers = 3; p.ampA = 0.25; p.ampD = 1.5; p.ampS = 0.9; p.relMul = 2.5;
         return p; }(),
    // 93 Bowed: the ramp (a bowed string's motion is a ramp) and a sine, a slip
    // noise where the bow lets go each period, the formant bank at a wooden
    // body's fixed resonances; a slow bow.
    [] { LeadPatch p{"pad-bowed"}; p.saw = 0.7; p.sine = 0.4; p.bow = 0.6; p.formants = 1; p.body = 1;
         p.ampA = 0.45; p.ampD = 2; p.ampS = 0.95; p.cutoff = 4; p.fltEnv = 0.3; p.fltA = 0.6; p.fltD = 2; p.fltS = 0.7;
         p.resScale = 0.3; p.relMul = 2; return p; }(),
    // 94 Metallic: four metal pipes hanging from their tops, joined there,
    // tuned to 1, 1.2, 2.5 x the note and the key's own top ratio (1 .. 3,
    // pipeTopRatio), the upper three -9, -12, -12 dB under the note's, each in
    // its bending modes (1, 2.76, 5.40 x); on each attack two struck by felt
    // hammers, the other two bowed (stick-slip); the ramp through the ladder a
    // quiet layer under them; the chorus after.
    [] { LeadPatch p{"pad-metallic"}; p.saw = 0.6; p.pipes = 1; p.chorus = 0.5; p.ampA = 0.15; p.ampD = 2.5;
         p.ampS = 0.85; p.cutoff = 6; p.fltEnv = 0.5; p.fltA = 0.05; p.fltD = 1.5; p.fltS = 0.4; p.resScale = 0.6;
         p.relMul = 3; return p; }(),
    // 95 Halo: a sine and a narrow pulse, pitched breath, through a cascade
    // of five formant resonators (each feeding the next, each heard from its
    // own place, the room reaching back into them), the chorus, and a
    // regenerating bucket-brigade echo after the amplifier (340 ms, darker
    // each time round). The amplifier opens in ~60 ms (was 0.75 s: GM's
    // Halo speaks within ~20-100 ms). (The echo building up was to give a
    // swell after, ~0.5 s to full; measured 2026-12-04 there is none: C4
    // within +-2 dB of its held level from 50 ms on, the cascade's
    // compressor and leveller holding it.)
    [] { LeadPatch p{"pad-halo"}; p.vibKnob = 17 / 127.0; p.sine = 0.7; p.saw = 0.2; p.pulse = 0.4; p.pw = 0.25; p.cascade = 1; p.breath = 0.25;
         p.comb = 0.7; p.chorus = 0.6; p.echo = 0.45; p.echoMs = 340; p.echoFb = 0.55; p.ampA = 0.04; p.ampD = 2;
         p.ampS = 0.9; p.cutoff = 14; p.fltEnv = 0.2; p.resScale = 0.2; p.relMul = 3; return p; }(),
    // 99 FX 3 (crystal): a glass plate, 16 x 16, its edges joined into a
    // torus, its mass varying along x, struck by two felt hammers at random
    // places each attack, and bowed (the bow swells with the envelope: a pad);
    // held keys ring, released ones are damped slowly.
    [] { LeadPatch p{"fx-crystal"}; p.plate = 1; p.ampA = 0.3; p.ampD = 2; p.ampS = 0.9; p.relMul = 2; return p; }(),
    // The clock fusion (no GM program; research/clock_fusion.md): three staircase oscillators, each on its
    // own analog clock, mixed as the three-oscillator monosynth's: a saw and a pulse at 8', a second saw
    // at 8' set a few cents up by ear, the folded triangle at 16' (loud, as the DCO's wiring has it); each
    // some 22 mV peak into the ladder, the three past its 2 VT. A loudness contour and a filter contour, a
    // short glide on a slur.
    [] { LeadPatch p{"lead-fusion"}; p.saw = 0; p.fusion = 1; p.glide = 0.035;
         p.osc[0] = {0, -1.5, 0.75, 0, 0.45}; p.osc[1] = {0, 4.0, 0.95, 0, 0}; p.osc[2] = {-12, 0, 0, 1.0, 0};
         p.ampA = 0.004; p.ampD = 0.6; p.ampS = 0.8; p.cutoff = 2; p.fltEnv = 1.0; p.fltA = 0.004; p.fltD = 0.4;
         p.fltS = 0.3; p.resScale = 0.8; p.relMul = 0.7; return p; }(),
    // ... the same, its mixer twice as hot (the owner, 2026-11-29: both sound good).
    [] { LeadPatch p{"lead-fusion-hot"}; p.saw = 0; p.fusion = 2; p.glide = 0.035;
         p.osc[0] = {0, -1.5, 0.75, 0, 0.45}; p.osc[1] = {0, 4.0, 0.95, 0, 0}; p.osc[2] = {-12, 0, 0, 1.0, 0};
         p.ampA = 0.004; p.ampD = 0.6; p.ampS = 0.8; p.cutoff = 2; p.fltEnv = 1.0; p.fltA = 0.004; p.fltD = 0.4;
         p.fltS = 0.3; p.resScale = 0.8; p.relMul = 0.7; return p; }(),
    // 96 Sweep: two ramps 10 c apart, a resonant ladder opened over seconds by
    // a slow filter envelope, and a six-stage phaser swept at 0.12 Hz.
    [] { LeadPatch p{"pad-sweep"}; p.saw = 0.8; p.second = 0.8; p.detune = 0.1; p.phaser = 1; p.phaserRate = 0.12;
         p.ampA = 0.3; p.ampD = 2; p.ampS = 0.9; p.cutoff = -10; p.fltEnv = 1.4; p.fltA = 2.5; p.fltD = 3; p.fltS = 0.6;
         p.resScale = 0.85; p.relMul = 2.5; return p; }(),
    // 303-style acid synth bass (OrchestraReview Electric/Electronic #6, PJ_SYNTH_303=1): single saw (or
    // square via PJ_303_WAVE=square) through a squelchy diode-ladder filter (high-pass feedback preserves
    // bass while resonating hard), accent (vel >= 100) boosting cutoff + VCA + snapping decay, slide strictly
    // on overlapping/tied notes (~55 ms RC glide without retriggering envelopes).
    [] { LeadPatch p{"acid-bass"};
         const char* w = std::getenv("PJ_303_WAVE");
         const bool sq = w && (std::strcmp(w, "square") == 0 || std::strcmp(w, "pulse") == 0);
         if (w && *w && !sq && std::strcmp(w, "saw") != 0 && std::strcmp(w, "sawtooth") != 0)
           std::fprintf(stderr, "PJ_303_WAVE=%s: not a wave (saw, square): the saw\n", w);
         p.saw = sq ? 0.0 : 1.0; p.pulse = sq ? 1.0 : 0.0; p.pw = 0.5;
         p.drive = 0.35; p.diode = knob("PJ_SYNTH_303", 1) > 0 ? 1.0 : 0.0;
         p.glide = 0.055; p.accent = 2.0; p.velBal = true;
         p.ampA = 0.001; p.ampD = 0.45; p.ampS = 0.30; p.relMul = 0.22;
         p.cutoff = -15; p.velCut = 22; p.fltEnv = 2.2; p.fltA = 0.0015; p.fltD = 0.22; p.fltS = 0.04;
         p.resScale = 1.55; return p; }(),
    // The swept hard sync of the late 1970s' two-oscillator polysynths (-inst lead-sync, or a track named for it): the
    // second core restarted by the first, its pitch thrown up by the key and falling back.
    [] { LeadPatch p{"lead-sync"}; p.saw = 0.25; p.second = 1; p.syncWin = 1; p.secondSemis = 7; p.syncEnv = 24; p.syncBend = 12;
         p.ampA = 0.002; p.ampD = 0.8; p.ampS = 0.8; p.cutoff = 12; p.fltEnv = 0.3; p.fltA = 0.004; p.fltD = 0.5; p.fltS = 0.25;
         p.resScale = 0.4; return p; }(),
};
constexpr int kNumPatches = int(sizeof(kPatches) / sizeof(kPatches[0]));

// (The plain circuits over C1..C8 (24..108): the converter and its autotune reach keys 0..120; at
// 36..96 a lead played as a bass sounded an octave up. The fifths' lock, the singers, the clocked
// oscillators, the glass and the drums keep theirs.)
extern const Instrument kLeads[] = {
    {"lead-saw", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-square", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-calliope", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-chiff", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-charang", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-voice", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-fifths", 0, 36, 89, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-bass+lead", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-bass+lead-nolfo", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-fusion", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"lead-fusion-hot", 0, 36, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
    {"synth-bass-1", 0, 20, 67, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "bass"},
    {"synth-bass-2", 0, 20, 67, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "bass"},
    // (The clean ones from key 20 as the full ones, 2026-12-04: their oscillators, filters and levels carry on below 28 as above
    // it, within 1 dB a key; until then they stopped at 28 and a lower key jumped an octave up. PJ_SYNTHBASS_CLEANLOW=0: 28, as before.)
    {"synth-bass-1-clean", 0, 20, 67, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "bass"},
    {"synth-bass-2-clean", 0, 20, 67, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "bass"},
    {"synth-strings-1", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "strings"},
    {"synth-strings-2", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "strings"},
    {"synth-voice", 0, 41, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "voice"},
    {"synth-brass-1", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "brass"},
    {"synth-brass-2", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "brass"},
    {"melodic-tom-circuit", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "tom"},
    {"synth-drum", 0, 36, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "drum"},
    {"pad-new-age", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "pad"},
    {"pad-warm", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "pad"},
    {"pad-polysynth", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "pad"},
    {"pad-choir", 0, 41, 84, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "pad"},
    {"pad-bowed", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "pad"},
    {"pad-metallic", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "pad"},
    {"pad-halo", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "pad"},
    {"pad-sweep", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "pad"},
    {"fx-crystal", 0, 48, 96, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "fx"},
    {"acid-bass", 0, 20, 72, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "bass"},
    {"lead-sync", 0, 24, 108, 1, 1, 1, 48000, 0, false, false, 0, 1.0, Kind::kCircuit, &kLeadSawDesign, "lead"},
};
extern const int kNumLeads = int(sizeof(kLeads) / sizeof(kLeads[0]));

double leadDefaultVibrato(const Instrument& inst) {
  for (const LeadPatch& p : kPatches)
    if (std::strcmp(p.name, inst.name) == 0) return p.vibKnob >= 0 ? 0.15 * p.vibKnob : -1;  // (K6: 0.15 x its travel)
  return -1;
}

double leadClarity(const Instrument& inst) {
  for (const LeadPatch& p : kPatches)
    if (std::strcmp(p.name, inst.name) == 0) {
      double h = 1;
      if (p.fusion > 0) h *= 0.8;  // three oscillators beating
      if (p.detune > 0 || (p.second > 0 && p.syncWin == 0)) h *= 0.8;  // two cores beating
      if (p.chorus > 0) h *= 0.9;
      if (p.ensemble > 0) h *= 0.8;
      if (p.phaser > 0) h *= 0.9;
      if (p.cascade > 0) h *= 0.75;  // the halo's wandering, turn-taking formants
      if (p.singers > 0) h *= 0.7;   // three singers, a few cents apart
      if (p.breath > 0.3) h *= 0.9;
      if (p.bell > 0) h *= 0.6;
      if (p.xring > 0) h *= 0.4;
      if (p.pipes > 0) h *= 0.35;
      if (p.plate > 0) h *= 0.3;
      if (p.pitchEnv > 0) h *= 0.4;
      return h;
    }
  return 1;
}

static void checkLeadTablesOnce() {
  static const bool checked = [] {
    for (const LeadPatch& p : kPatches) {
      if (p.ensemble > 0 && p.chorus > 0) {
        std::fprintf(stderr, "lead: patch %s enables both ensemble and chorus (shared BBD line)\n", p.name);
        std::abort();
      }
    }
    for (const Instrument& in : kLeads) {
      bool found = false;
      for (const LeadPatch& p : kPatches)
        if (std::strcmp(p.name, in.name) == 0) { found = true; break; }
      if (!found) {
        std::fprintf(stderr, "lead: instrument %s in kLeads has no matching entry in kPatches\n", in.name);
        std::abort();
      }
    }
    return true;
  }();
  (void)checked;
}

Lead::Lead(const Instrument& inst, bool isolated) : Tube(inst) {
  checkLeadTablesOnce();
  patch_ = nullptr;
  for (const LeadPatch& p : kPatches)
    if (std::strcmp(p.name, inst.name) == 0) { patch_ = &p; break; }
  if (!patch_) {
    std::fprintf(stderr, "lead: unknown circuit instrument %s (no matching entry in kPatches)\n", inst.name);
    std::abort();
  }
  // The string machine's ensemble on the synth strings (PJ_STRINGS_ENSEMBLE, its mix: 0 the chorus as
  // before, 1 full; heard better than the chorus 2026-12-03): three bucket-brigade lines 120 degrees
  // apart in place of the two-tap chorus
  // (the two share one line).
  const double kEns = std::clamp(knob("PJ_STRINGS_ENSEMBLE", 1), 0.0, 1.0);
  if (kEns > 0 && std::strncmp(inst.name, "synth-strings-", 14) == 0) {
    ownPatch_ = *patch_;
    ownPatch_.ensemble = kEns;
    ownPatch_.chorus = 0;
    patch_ = &ownPatch_;
  }
  // Synth Strings 1's bow (its amplifier's attack): 0.12 s (PJ_SYNSTR1_ATTACK; 0.28 as before 2026-12-05).
  if (std::strcmp(inst.name, "synth-strings-1") == 0) {
    const double kA = knobFrom("PJ_SYNSTR1_ATTACK", 0.12, 0, true, "an attack time (s)");
    if (patch_ != &ownPatch_) ownPatch_ = *patch_, patch_ = &ownPatch_;
    ownPatch_.ampA = kA;
  }
  simple_ = patch_ == &kPatches[0];
  dt_ = 1 / fs_;
  shaped_ = patch_->scat > 0 || patch_->breath > 0 || patch_->formants > 0 || patch_->drive > 0 || patch_->fold > 0 ||
            patch_->hpf > 0;
  flipflops_ = patch_->sub > 0 || patch_->sub2 > 0 || patch_->ring > 0;
  {
    const int kOs = std::clamp(int(std::lround(knobFrom("PJ_LEAD_OS", 4.0, 1.0, false, "an oversampling factor"))), 1, 16);
    const LeadPatch& P = *patch_;
    const bool own = P.fusion > 0 || P.singers > 0 || P.plate > 0;
    const double kOsDrive = std::clamp(knobFrom("PJ_LEAD_OSDRIVE", 1.5, 1.0, false, "a drive oversampling multiplier"), 1.0, 4.0);
    const double kOsFold = std::clamp(knobFrom("PJ_LEAD_OSFOLD", 2.0, 1.0, false, "a fold oversampling multiplier"), 1.0, 4.0);
    const double more = inst.hi <= 72 ? 1.0 : P.fold > 0 ? kOsFold : P.drive > 0 ? kOsDrive : 1.0;
    os_ = own || kOs <= 1 ? 1 : std::clamp(int(std::lround(kOs * more)), 1, 16);
    fsC_ = os_ * fs_;
    dtC_ = 1 / fsC_;
    noiseOs_ = std::sqrt(double(os_));  // (white noise at os_ x the rate: as much of it in the band)
    brA1_ = 1 - std::pow(0.55, 1.0 / os_);
    brA2_ = 1 - std::pow(0.94, 1.0 / os_);
    stepRate_ = fs_ * (os_ == 1 ? 2 : os_);  // (alone: two ladder steps a sample; else one a fast sample)
    diodeHpA_ = 1 - std::exp(-2 * M_PI * 120.0 / stepRate_);
    dec_.init(os_, fs_);
    decB_.init(os_, fs_);
    const double rawBlep = knob("PJ_LEAD_BLEP", 0);  // (2 or 4; 0: four when oversampled)
    int kBlep = 0;
    if (rawBlep == 0.0 || rawBlep == 2.0 || rawBlep == 4.0) {
      kBlep = int(rawBlep);
    } else {
      leadKnobWarnOnce("PJ_LEAD_BLEP", std::getenv("PJ_LEAD_BLEP"), "0, 2, or 4 (BLEP order)");
    }
    const bool four = kBlep == 4 || (kBlep != 2 && os_ > 1);
    for (Blep* b : {&bR_, &bP_, &bF1_, &bF2_, &b2_}) b->four = four;
    otaOs_ = os_ > 1 && knob("PJ_LEAD_OTAOS", 1) > 0;
    if (otaOs_) {
      up_.init(fs_);
      otaDec_.init(2, fs_);
      otaLag_ = up_.delay() / 2;
      lagY_.assign(otaLag_, 0.0);
      lagS_.assign(otaLag_, 0.0);
      lagC_.assign(otaLag_, 0.0);
    }
    ladderComp_ = knob("PJ_LADDER_COMP", 1) > 0;
    bellPost_ = knob("PJ_BELL_POST", 1) > 0;
  }
  // Per-instance validated knobs (avoids process-global static latching and validates adversarial env values).
  kProbeFc_ = knobFrom("PJ_LADDER_FC", 0.0, 0.0, false, "a probe cutoff (Hz)");
  {
    const char* er = std::getenv("PJ_LADDER_R");
    if (!er || !*er || offWord(er)) {
      kProbeR_ = -1.0;
    } else {
      std::string tr = er;
      while (!tr.empty() && (tr.front() == ' ' || tr.front() == '\t')) tr.erase(tr.begin());
      while (!tr.empty() && (tr.back() == ' ' || tr.back() == '\t')) tr.pop_back();
      for (char& ch : tr)
        if (ch >= 'A' && ch <= 'Z') ch = char(ch - 'A' + 'a');
      if (tr.empty() || tr == "auto") kProbeR_ = -1.0;
      else {
        const double r = knob("PJ_LADDER_R", -1.0);
        if (r == -1.0) kProbeR_ = -1.0;
        else kProbeR_ = knobFrom("PJ_LADDER_R", -1.0, 0.0, false, "a probe resonance (at least 0)");
      }
    }
  }
  kProbeIn_ = knob("PJ_LADDER_IN", 1.0);
  kPulseDc_ = knob("PJ_PULSE_DC", 0) > 0;
  kPhaserEnv_ = knob("PJ_PHASER_ENV", 1) > 0;
  kPhaserFloor_ = std::clamp(knob("PJ_PHASER_FLOOR", 0.15), 0.0, 1.0);
  kFusionDrive_ = knob("PJ_FUSION_DRIVE", 1.0);
  kBowedBeta_ = std::clamp(knob("PJ_BOWED_BETA", 0.127), 0.03, 0.5);
  kBowedSpeed_ = knob("PJ_BOWED_SPEED", 0.22);
  kBowedStrLevel_ = knob("PJ_BOWED_STRLEVEL", 2.2);
  kBowedPhK_ = knobFrom("PJ_BOWED_PHK", 3.0, 0.0, true, "a bowed-string phase harmonic");
  kBowForce_ = knobFrom("PJ_BOWFORCE", 50.0, 0.0, false, "a bow force");
  kPipeJoint_ = std::min(knobFrom("PJ_PIPEJOINT", 0.15, 0.0, false, "a pipe joint coupling"), 0.5);
  kPipeUpper_ = knobFrom("PJ_PIPEUPPER", 0.5, 0.0, false, "an upper pipe gain");
  kFeltDamp_ = std::min(knobFrom("PJ_FELTDAMP", 0.4, 0.0, false, "a felt damping share"), 1.0);
  kRoomCouple_ = knobFrom("PJ_ROOMCOUPLE", 3e-5, 0.0, false, "a room coupling scale");
  kRoomDamp_ = knobFrom("PJ_ROOMDAMP", 1.0, 0.0, false, "a room radiation damping scale");
  kHaloRoom_ = knobFrom("PJ_HALOROOM", 0.025, 0.0, false, "a halo room scale");
  kHaloComp_ = knobFrom("PJ_HALOCOMP", 1.0, 0.0, false, "a halo compressor mix");
  kHaloWhole_ = knobFrom("PJ_HALOWHOLE", 2.0, 0.0, false, "a halo whole-sound feedback scale");
  kHaloLevel_ = knobFrom("PJ_HALOLEVEL", 0.75, 0.0, false, "a halo level power");
  kChorusMid_ = std::clamp(knob("PJ_CHORUS_MID", 0.0), 0.0, 1.0);
  kChorusSide_ = knob("PJ_CHORUS_SIDE", 0.5);
  kGlassPitch_ = knobFrom("PJ_GLASSPITCH", 1.0, 0.0, true, "a glass pitch ratio");
  kGlassPairT60_ = knobFrom("PJ_GLASS_PAIRT60", 0.35, 0.0, true, "a glass pair T60 multiplier");
  kGlassBow_ = knobFrom("PJ_GLASSBOW", 50.0, 0.0, false, "a glass bow force");
  kGlassWidth_ = float(knob("PJ_GLASSWIDTH", 0.8));
  kPipeWidth_ = float(knob("PJ_PIPEWIDTH", 0.8));
  kBellLv_ = knob("PJ_BELL_LV", 0.67);
  if (!simple_) {
    const LeadPatch& P = *patch_;
    // Allocate delay lines lazily only for patches that use them, sized dynamically for fs_ (T56dc145c, T57ceeb95).
    if (P.breath > 0 && P.comb > 0)
      comb_.assign(std::max<size_t>(size_t(4096) * size_t(os_), size_t(std::ceil(fsC_ / 12.0)) + 4), 0.0f);
    // The chorus as the 1980s polys wired it (PJ_CHORUS_STEREO, 0 the old: dry and the taps summed in one
    // line): the dry in the middle, the bucket brigade's wet added to one side and taken from the other.
    // Summed in one line its two taps comb the note (each partial's level by where the taps' delays stand
    // against its period): a held pad's 100 ms levels swung 7-14 dB at C4/C5 (new-age, warm, polysynth),
    // a single partial most. Apart, the ears get the movement and the middle stays: mono the dry alone.
    chorusStereo_ = P.chorus > 0 && knob("PJ_CHORUS_STEREO", 2) > 0;
    // 2: the 1982 six-voice polysynth's wiring: two lines swept against each other by one triangle, one to each side.
    chorusPair_ = P.chorus > 0 && knob("PJ_CHORUS_STEREO", 2) >= 2;
    ensStereo_ = P.ensemble > 0 && knob("PJ_ENS_STEREO", 1) > 0;
    chEa_ = 1 - std::exp(-1 / (0.005 * fs_));
    cAttA_ = 1 - std::exp(-1 / (1.5 * fs_));
    cGainA_ = 1 - std::exp(-1 / (0.1 * fs_));
    cLevA_ = 1 - std::exp(-1 / (0.05 * fs_));
    xfmrPost_ = P.xfmr > 0 && knob("PJ_XFMR_POST", 1) > 0;
    xfDcA_ = 1 - std::exp(-2 * M_PI * 3 / fs_);
    bowString_ = P.bow > 0 && knob("PJ_BOWED_STRING", 1) > 0;
    if (bowString_) {  // (down to 16 Hz at the core's rate)
      bsNeck_.assign(size_t(fsC_ / 16) + 4, 0.0f);
      bsBridge_.assign(size_t(fsC_ / 16) + 4, 0.0f);
    }
    if (P.chorus > 0 || P.ensemble > 0)
      bbd_.assign(std::max<size_t>(2048, size_t(std::ceil(0.016 * fs_)) + 4), 0.0f);
    // The mid scoop: a notch at 650 Hz, Q 0.6 (RBJ), half deep.
    const double w = 2 * M_PI * 650 / fsC_, al = std::sin(w) / (2 * 0.6), a0 = 1 + al;
    nb_[0] = 1 / a0; nb_[1] = -2 * std::cos(w) / a0; nb_[2] = 1 / a0;
    nb_[3] = -2 * std::cos(w) / a0; nb_[4] = (1 - al) / a0;
    core2_ = P.second > 0 || P.bell > 0 || P.xring > 0;
    inharm_ = knob("PJ_INHARM", 1);  // (tests: 0 takes out the bell, the pipes, the halo's cascade, to read the core's pitch)
    if (P.echo > 0)
      echo_.assign(std::max<size_t>(size_t(std::ceil(0.6 * fs_)), size_t(std::ceil(P.echoMs * 1.01e-3 * fs_)) + 4), 0.0f);
    echoLpA_ = 1 - std::exp(-2 * M_PI * 3500 / fs_);  // the BBD's clock filter
    xfA_ = 1 - std::exp(-2 * M_PI * 25 / fs_);         // the transformer's magnetizing corner
    hpA_ = 1 - std::exp(-2 * M_PI * std::max(P.hpf, 1.0) / fsC_);
    underA_ = 1 - std::exp(-2 * M_PI * 180 / fsC_);
    // Precompute invariant wooden-body formants (pad-bowed) once instead of every 16-sample block.
    if (P.formants > 0 && P.body > 0 && P.scat == 0) {
      static constexpr double F[4] = {280, 460, 1150, 2700}, q[4] = {5, 7, 6, 4}, G[4] = {1.0, 0.8, 0.6, 0.45};
      for (int k = 0; k < 4; ++k) {
        fmG_[k] = std::tan(M_PI * F[k] / fsC_);
        fmK_[k] = 1 / q[k];
        fmGain_[k] = G[k];
      }
    }
    // Precompute invariant metal-pipe decays and microphone projections once (T98a93f59).
    if (P.pipes > 0) {
      static constexpr double kMode[3] = {1, 2.756, 5.404}, kWeight[3] = {1, 0.55, 0.3};
      static constexpr double kMore[4] = {1, 0.7079, 0.5012, 0.5012};
      double shL[3], shR[3];
      for (int m = 0; m < 3; ++m) {
        const double t60 = 4.0 / fastPow(kMode[m], 0.6);
        pipeR_[m] = std::exp(-6.9078 / (t60 * fs_));
        pipeG_[m] = 1 - pipeR_[m];
        shL[m] = pipeShape(m, 0.33);
        shR[m] = pipeShape(m, 0.62);
      }
      for (int k = 0; k < 4; ++k) {
        const double loud = k == 0 ? 1.0 : kPipeUpper_ * kMore[k];
        for (int m = 0; m < 3; ++m) {
          const int n = 3 * k + m;
          pipeL_[n] = loud * kWeight[m] * (1 - 0.5 * k / 3.0) * shL[m];
          pipeRt_[n] = loud * kWeight[m] * (0.5 + 0.5 * k / 3.0) * shR[m];
          pipeHW_[n] = pipeShape(m, hPos_[k]);
        }
      }
    }
  }
  if (patch_->singers > 0) {
    singers_.resize(patch_->singers);
    for (int k = 0; k < patch_->singers; ++k) singers_[k].init(fs_, streamSeed(Stream::kLeadSinger, 0, uint32_t(k)), k);
  }
  roomLeak_ = std::exp(-1 / fs_);  // the room's credit fades over ~1 s
  kAnalog_ = knob("PJ_ANALOG", 1);
  // The output jacks' coupling capacitors (4.7 uF into the mixer's 10 kohm: 3.4 Hz; the lowest key's
  // 26 Hz 0.07 dB down).
  jackA_ = 1 - std::exp(-2 * M_PI * 3.4 / fs_);
  kWander_ = knob("PJ_FILTERWANDER", 1);
  if (isolated) {
    ownBoard_.reset(new LeadBoard);
    board_ = ownBoard_.get();
    boardIx_ = -1;
  } else {
    board_ = boardFor(inst.name, boardIx_);
  }
  id_ = board().join();
  seed(0);
}

Lead::~Lead() {
  board().leave(id_);
  if (knob("PJ_ROOMSTATS", 0) > 0) {
    if (std::isfinite(roomOut_) && roomOut_ > 0)
      std::fprintf(stderr, "room energy (%s #%d): gave %.3g, took back %.3g (%.0f %%; the room offered %.0f %% of it)\n",
                   inst_.name, id_, roomOut_, roomIn_, 100 * roomIn_ / roomOut_, 100 * roomWanted_ / roomOut_);
    else
      std::fprintf(stderr, "room energy (%s #%d): gave %.3g, took back %.3g (no positive radiated energy)\n",
                   inst_.name, id_, roomOut_, roomIn_);
  }
}

void Lead::seed(unsigned s) {
  Tube::seed(s);
  rng_.reseed((uint64_t(99991) << 32) | s);  // (kept: src/rng.h)
  // The parts (seed 0: nominal, at 25 C): C within 5 %, the divider within 1 %,
  // the voice's own temperature.
  const bool nominal = s == 0;
  auto tol = [&](double v, double t) { return nominal ? v : v * (1 + t * urand()); };
  C_ = tol(1e-9, 0.05);
  invC_ = 1 / C_;
  r3_ = tol(100e3, 0.01);
  r4_ = tol(574.5e3, 0.01);
  vref_ = tol(2.257, 0.005);
  slew_ = tol(13e6, 0.2);
  tempC_ = nominal ? 25.0 : 25.0 + 0.4 * urand();
  re_ = nominal ? 1.5 : 1.0 + 1.0 * (0.5 + 0.5 * urand());  // emitter resistance (ohm)
  leak_ = nominal ? 1e-9 : (0.5 + 1.5 * (0.5 + 0.5 * urand())) * 1e-9;  // summing-node leakage (A)
  tempDrift_ = 0;
  // The imperfections that are not tolerances: the same for every voice at
  // seed 0 (but present), random per voice otherwise.
  auto r = [&](double v) { return nominal ? v : v * urand(); };
  tcErr_ = nominal ? 0.05 : 0.1 * urand();
  for (double& o : vos_) o = r(1e-3);
  if (nominal) { vos_[0] = 0.8e-3; vos_[1] = -0.5e-3; vos_[2] = 0.3e-3; vos_[3] = -0.9e-3; vos_[4] = 0.4e-3; }
  ft_ = nominal ? 0.02 : 0.03 * urand();
  bleed_ = fastPow(10, -75 / 20.0) * (nominal ? 1 : 1 + 0.5 * urand());
  cvNoise_ = 0;
  {
    static const double kDrift = knob("PJ_LEAD_DRIFT", 1);
    const char* fam = instrument().family;
    const bool steady = std::strcmp(fam, "bass") == 0 || std::strcmp(fam, "drum") == 0 || std::strcmp(fam, "tom") == 0;
    driftAmt_ = nominal || steady ? 0 : std::max(0.0, kDrift) * kAnalog_;
    if (driftAmt_ > 0) {
      driftRng_.reseed(streamSeed(Stream::kLeadDrift, s));
      for (int c = 0; c < 2; ++c) {
        driftRest_[c] = driftRng_.sym();
        for (double& x : drift_[c]) x = driftRng_.sym();
      }
    }
  }
  fcWander_ = resWander_ = Wander();
  // The LFO: where it is at power-on. (Its rate is set per note, by the
  // player: uniform within 15 % of the setting.)
  lfo_ = VibWheel();
  lfo_.body = WheelBody::circuit();
  lfo_.setAngleRad(nominal ? 0 : M_PI * urand());
  lfoDepthMul_ = nominal ? 1 : 1 + 0.25 * urand();
  // Comparator thresholds from its divider: th = (v R4 + out R3) / (R3 + R4) = vref.
  vhi_ = (vref_ * (r3_ + r4_) + vsw_ * r3_) / r4_;
  vlo_ = (vref_ * (r3_ + r4_) - vsw_ * r3_) / r4_;
  vhiNow_ = vhi_;
  vloNow_ = vlo_;
  // The expo converter's reference current: designed for A4 over a 5 V ramp on
  // a nominal 1 nF (as the SPICE netlist).
  iref_ = 1e-9 * 5.0 * 440.0;
  if (!simple_) {  // the second core's capacitor; the pulse's sweep starts anywhere
    C2_ = nominal ? 1e-9 : 1e-9 * (1 + 0.05 * urand());
    static const bool kSqSym = knob("PJ_LEAD_SQ_SYM", 1) > 0;
    pwmPh_ = nominal ? (kSqSym && std::strcmp(patch_->name, "lead-square") == 0 ? 0.5 * M_PI : 0.0) : M_PI * urand();
    // (a pulse under the ensemble: its width off the ensemble's own 0.62 Hz sweep, each voice's a little its own, by its phase)
    if (static const double kEnsPwm = knob("PJ_ENS_PWM_HZ", 0.37); patch_->ensemble > 0 && kEnsPwm > 0) pwmHz_ = kEnsPwm * (1 + 0.1 * pwmPh_ / M_PI);
  }
  // Reset persistent per-voice modulation/hammer/bow/strike state so re-seeding matches a fresh voice.
  gHomeX_[0] = gHomeX_[1] = gHomeY_[0] = gHomeY_[1] = -1;
  for (int k = 0; k < 4; ++k) { bowDir_[k] = bowNow_[k] = 1; bowTurn_[k] = 7; }
  lastStrike_ = bankStrike_ = 0;
  chPh1_ = 0; chPh2_ = 0.37;
  ensS_ = 0; ensF_ = 0.21;
  phPh_ = 0; echoPh_ = 0;
  for (size_t k = 0; k < singers_.size(); ++k) singers_[k].init(fs_, streamSeed(Stream::kLeadSinger, s, uint32_t(k)), int(k));
  if (!simple_ && patch_->cascade > 0) {  // each resonator's delay on the whole sound, its own (0.2-0.6 s)
    static constexpr double kNominalCDelay[kCasc] = {0.23, 0.37, 0.51, 0.29, 0.44};
    for (int k = 0; k < kCasc; ++k) cDelay_[k] = s == 0 ? kNominalCDelay[k] : 0.2 + 0.4 * (0.5 + 0.5 * urand());
  }
  if (!simple_ && patch_->plate > 0) {
    // The pickups: left the difference of two pixels of the plate, right of
    // two others, chosen at random for each voice: a difference cancels what
    // moves both points alike, so each side hears its own blend of the modes
    // (a mode's sound: its velocity there, a little more for the higher: a
    // plate radiates them better).
    int px[4][2];
    // A pair hears the first mode (the note, which the bow holds) as the
    // difference of its shape at the two pixels: draw again until that is
    // at least a third of the largest possible, so no side is boosted from
    // near-silence below.
    double maxDiff = 0;
    {
      float lo = 1e9f, hi = -1e9f;
      for (int x = 0; x < kGlassN; ++x)
        for (int y = 0; y < kGlassN; ++y) {
          lo = std::min(lo, kGlassShape[0][x][y]);
          hi = std::max(hi, kGlassShape[0][x][y]);
        }
      maxDiff = hi - lo;
    }
    // Of those, the one where the 1.022 pair (37 c over the note) cancels best: the builder puts
    // the pickups where the glass gives its note, as the player bows there (below). (The first
    // draw that was loud enough heard the pair 0-4 dB over the note in a strike's first half
    // second; PJ_GLASS_PICKPAIR=0 as before.)
    static const bool kPickPair = knob("PJ_GLASS_PICKPAIR", 1) > 0;
    auto diff = [&](int k, int i) { return double(kGlassShape[k][px[i][0]][px[i][1]] - kGlassShape[k][px[i + 1][0]][px[i + 1][1]]); };
    for (int pair = 0; pair < 2; ++pair) {
      int keep[2][2] = {};
      double bestScore = -1;
      for (int tries = 0; tries < 64; ++tries) {
        for (int i = 2 * pair; i < 2 * pair + 2; ++i) {
          px[i][0] = std::min(kGlassN - 1, int(kGlassN * (0.5 + 0.5 * urand())));
          px[i][1] = std::min(kGlassN - 1, int(kGlassN * (0.5 + 0.5 * urand())));
        }
        const double d = diff(0, 2 * pair);
        if (std::fabs(d) < maxDiff / 3) continue;
        if (!kPickPair) { bestScore = 0; break; }
        const double p1 = diff(1, 2 * pair), p2 = diff(2, 2 * pair);
        const double score = d * d / (p1 * p1 + p2 * p2 + 0.01 * maxDiff * maxDiff);
        if (score > bestScore) {
          bestScore = score;
          std::copy(&px[2 * pair][0], &px[2 * pair][0] + 4, &keep[0][0]);
        }
      }
      if (kPickPair && bestScore >= 0) std::copy(&keep[0][0], &keep[0][0] + 4, &px[2 * pair][0]);
    }
    for (int k = 0; k < kGlassModes && k < kGlassMax; ++k) {
      const double w = std::pow(double(kGlassRatio[k]), 0.5);
      auto g = [&](int i) { return double(kGlassShape[k][px[i][0]][px[i][1]]); };
      gL_[k] = w * (g(0) - g(1));
      gRt_[k] = w * (g(2) - g(3));
    }
    // The first mode in the same sign on both sides (a pair's two pixels
    // swapped otherwise): the note sits in the middle, the other modes
    // differ between the sides. (Opposite, the middle cancelled the note.)
    if (gL_[0] * gRt_[0] < 0)
      for (int k = 0; k < kGlassModes && k < kGlassMax; ++k) gRt_[k] = -gRt_[k];
    // The two sides equally loud where it counts: on the first mode (the
    // bow holds it; a strike's energy is mostly there too), both sides'
    // pickups brought to their mean. (Unequal, one side was ~2 dB louder.)
    const double em = std::sqrt(std::fabs(gL_[0] * gRt_[0]));
    const double sl = em / std::max(std::fabs(gL_[0]), 1e-9), sr = em / std::max(std::fabs(gRt_[0]), 1e-9);
    for (int k = 0; k < kGlassModes && k < kGlassMax; ++k) {
      gL_[k] *= sl;
      gRt_[k] *= sr;
    }
  }
  if (patch_->fusion > 0) {
    if (!bank_) bank_.reset(new ClockOscBank);
    bank_->init(fs_, patch_->osc, s, kAnalog_);
  }
  resetAir();
  if (patch_->singers == 0 && patch_->plate == 0 && patch_->fusion == 0 && !bowString_) autotune();
}

void Lead::resetAir() {
  Tube::resetAir();
  if (bank_) bank_->reset();
  if (id_ >= 0) {  // this voice's share of the board, cleared
    LeadBoard& b = board();
    b.output(id_, 0);
    b.setSlope(id_, 0);
    if (size_t(id_) < b.v.size()) {
      b.v[size_t(id_)].inbox = 0;
      b.v[size_t(id_)].inboxBase = b.broadcastQ;
      b.v[size_t(id_)].level = 0;
    }
  }
  for (Singer& g : singers_) g.reset();
  v_ = vLate_ = vBack_[0] = vBack_[1] = vlo_;
  dead_ = 0;
  bR_.reset(v_);
  bP_.reset(0);
  bF1_.reset(0);
  bF2_.reset(0);
  b2_.reset(vlo_);
  dec_.reset();
  decB_.reset();
  up_.reset();
  otaDec_.reset();
  std::fill(lagY_.begin(), lagY_.end(), 0.0);
  std::fill(lagS_.begin(), lagS_.end(), 0.0);
  std::fill(lagC_.begin(), lagC_.end(), 0.0);
  lagPos_ = 0;
  chSide_ = chEc_ = chEy_ = xfDc_ = 0;
  pair_.reset();
  sendPair_.reset();
  bellRaw_ = bellGain_ = lvOff_ = 0;
  gateWas_ = false;
  level_ = xR_ = bankLast_ = 0;
  tempDrift_ = xtalk_ = cvNoise_ = wob1_ = wob2_ = 0;
  sineK_ = sineKT_ = 1.6;
  sineTanhK_ = std::tanh(1.6);
  fcWander_ = resWander_ = Wander();
  std::fill(y_, y_ + 4, 0.0);
  std::fill(w_, w_ + 4, 0.0);
  y4Prev_ = fbLp_ = 0;
  std::fill(yR_, yR_ + 4, 0.0);
  std::fill(wR_, wR_ + 4, 0.0);
  y4PrevR_ = fbLpR_ = 0;
  g_ = 0.1;
  res_ = 0.3;
  dG_ = dRes_ = 0;
  vt2_ = 2 * kVT25;
  jack_ = jackS_ = 0;
  side_.clear();
  if (!simple_) {
    pulseHi_ = -1; pulseOut_ = 0;
    ff1_ = ff2_ = 1; ff1Out_ = ff2Out_ = 0;
    v2_ = vlo_; dead2_ = out2_ = 0;
    brLp_ = brHp_ = chiffEnv_ = chiffA_ = chiffB_ = 0;
    std::fill(comb_.begin(), comb_.end(), 0.0f);
    combPos_ = 0;
    std::fill(bsNeck_.begin(), bsNeck_.end(), 0.0f);
    std::fill(bsBridge_.begin(), bsBridge_.end(), 0.0f);
    bsPos_ = 0;
    bsLp_ = bsOut_ = 0;
    std::fill(bbd_.begin(), bbd_.end(), 0.0f);
    bbdPos_ = 0;
    bbdLp_ = 0;
    for (int k = 0; k < 4; ++k) fmA_[k] = fmB_[k] = 0;
    scT_ = 1; srcGain_ = 1; burst_ = 0;
    nz_[0] = nz_[1] = 0;
    bellEnv_ = flux_ = hpLp_ = phY_ = 0;
    std::fill(pRe_, pRe_ + kPipeModes, 0.0);
    std::fill(pIm_, pIm_ + kPipeModes, 0.0);
    pipeJoint_ = pipeSide_ = pipeMid_ = 0;
    for (int k = 0; k < 4; ++k) { hit_[k] = false; hamT_[k] = 1; }
    std::fill(gRe_, gRe_ + kGlassMax, 0.0);
    std::fill(gIm_, gIm_ + kGlassMax, 0.0);
    gHamT_[0] = gHamT_[1] = 1;
    roomCredit_ = 0;
    std::fill(cY1_, cY1_ + kCasc, 0.0);
    std::fill(cY2_, cY2_ + kCasc, 0.0);
    std::fill(cWander_, cWander_ + kCasc, 0.0);
    std::fill(cEnv_, cEnv_ + kCasc, 0.0);
    std::fill(cGain_, cGain_ + kCasc, 1.0);
    std::fill(cGainT_, cGainT_ + kCasc, 1.0);
    cEnvSrc_ = cEnvTot_ = 0;
    cLev_ = cLevT_ = 1;
    cAge_ = 0;
    std::fill(cTotRing_, cTotRing_ + kTotRing, 0.0f);
    cTotPos_ = cTotSub_ = 0;
    cascSide_ = 0;
    glassSide_ = 0;
    // A struck plate is silent until struck again: after a reset (a NaN) with
    // a key held, the player strikes it again (never at power-on: no key).
    if (patch_->plate > 0 && ctl_.gate) lastStrike_ = ctl_.strike - 1;
    std::fill(echo_.begin(), echo_.end(), 0.0f);
    echoPos_ = 0;
    echoLp1_ = echoLp2_ = 0;
    std::fill(apZ_, apZ_ + 6, 0.0);
  }
}

// The expo converter: a matched pair (its saturation currents cancel), the CV
// scaled for 25 C (VT ln 2 per octave) by a tempco resistor that follows VT
// with the absolute temperature; `tcErr` is the share of VT's drift it leaves
// (0: perfect; -1: none).
static double expoCurrent(double iref, double note, double tempC, double tcErr) {
  const double x = (note - 69) / 12 * std::log(2.0);
  return iref * std::exp(x * (1 - tcErr * (tempC - 25) / 298.15));
}

// The current charging C, with the parasitics that move the pitch
// (tools/circuit.py parasitics; the rest only shift it, which the autotune
// takes out): the expo transistor's emitter resistance takes I RE off its
// base-emitter voltage (the top goes flat: -2.4 c at A7 for 2 ohm), and
// junction leakage at the summing node adds a few nA, doubling every 10 C
// (the bottom goes sharp: +13 c at A1 for 2 nA).
double Lead::coreCurrent(double note, double tempC) const {
  const double i = expoCurrent(iref_, note, tempC, tcErr_);
  const double vt = thermalVoltage(tempC);
  const double ie = i * std::exp(-i * re_ / vt);  // (one fixed-point step: I RE << VT)
  return ie + leak_ * std::exp2((tempC - 25) / 10);
}

double Lead::wanderKick(double rate, double dt) {
  const double hit = 0.5 + 0.5 * urand(), u = urand();
  if (hit >= rate * dt) return 0;
  // Laplace, unit variance (b = 1/sqrt 2), scaled so the kicks sum to unit
  // variance per second whatever their rate.
  const double l = -(u < 0 ? -1 : 1) * std::log(std::max(1e-7, 1 - std::fabs(u))) / std::sqrt(2.0);
  return l / std::sqrt(rate);
}

double Lead::lfoStep(double rate, double dt) {
  // A breathing, not a machine: the rotation's speed and the depth wander,
  // each a noise through two low-passes (smooth, nothing faster than about
  // 0.3 Hz: it changes over several cycles, never within one). The speed
  // ~10 % (the phase strays by about a cycle over a few seconds), the depth
  // ~20 %. PJ_VIBNOISE scales both. The vibrato wheel with a circuit's body
  // (src/vibwheel.h), its noise drawn from the voice's one source, in its turn.
  lfo_.steer(dt, rate, kAnalog_, 0, &rng_);
  lfo_.roll(dt);
  return lfo_.re() * lfo_.depth();
}

double Lead::measureC(double note, double C) {
  // Exact closed-form period of the core ramp + slew dead-time matching the sub-sample
  // crossing simulation whenever at least two crossings occur within 1 s and T > dt (T82eae7af).
  const double dt = 1 / fs_, slope = coreCurrent(note, tempC_) / C, dv = vhi_ - vlo_, td = dv / slew_;
  if (!(slope > 0) || !(dv > 0) || !std::isfinite(slope) || !std::isfinite(td)) return 0;
  const double T = dv / slope + std::max(0.0, td);
  if (T > dt && 2.0 * T < 1.0) return 1.0 / T;
  double v = vlo_, dead = 0, t = 0, first = -1, last = -1;
  int n = 0;
  for (long k = 0; k < long(fs_) && n < 6; ++k) {
    double avail = dt;
    if (dead > 0) {
      const double u = std::min(dead, avail);
      dead -= u;
      avail -= u;
    }
    v += slope * avail;
    t += dt;
    if (v >= vhi_) {
      const double over = (v - vhi_) / slope;
      const double te = t - over;
      if (first < 0) first = te;
      last = te;
      ++n;
      const double rem = over - td;
      if (rem >= 0) v = vlo_ + slope * rem;
      else { v = vlo_; dead = -rem; }
    }
  }
  return n > 1 ? (n - 1) / (last - first) : 0;
}

double Lead::coreDrift(int core, double dt) {
  if (driftAmt_ <= 0) return 0;
  static constexpr double kTau[3] = {0.3, 3, 30};
  double sum = driftRest_[core];
  for (int k = 0; k < 3; ++k) {
    double& x = drift_[core][k];
    x += -dt / kTau[k] * x + std::sqrt(2 * dt / kTau[k]) * driftRng_.sym();  // (rms 0.58: the three together 1)
    sum += x;
  }
  return driftAmt_ * sum / 100;
}

void Lead::autotune() {
  for (int k = 0; k <= 10; ++k) {
    const double note = 12.0 * k;
    const double f = measure(note);
    tune_[k] = f > 0 ? 1200 * std::log2(noteFrequency(int(note)) / f) : 0;
    if (simple_ || !core2_) continue;
    const double f2 = measureC(note, C2_);  // the second core, its own trim
    tune2_[k] = f2 > 0 ? 1200 * std::log2(noteFrequency(int(note)) / f2) : 0;
  }
}

double Lead::trim(double note) const {
  if (!std::isfinite(note)) return 0.0;
  const double u = std::clamp(note / 12, 0.0, 10.0);
  const int k = std::clamp(int(u), 0, 9);
  return tune_[k] + (tune_[k + 1] - tune_[k]) * (u - k);
}

void Lead::controlStep() {
  const double blockDt = 16 / fs_;
  LeadBoard& b = board();
  b.update(id_, blockDt, kAnalog_);
  if (!simple_ && patch_->plate > 0) {
    glassControl(blockDt);
    return;
  }
  if (!singers_.empty()) {
    // The singers: the lungs' pressure from the envelope and the dynamics
    // (~0 .. 1.1 kPa; pad-choir under PJ_PAD_CHOIR_OPEN=1 uses firmer glottal drive
    // 1.45 kPa so its choral [a] separates cleanly from Voice Oohs; OrchestraReview Voices #7).
    static const bool kPadOpen = knob("PJ_PAD_CHOIR_OPEN", 1) > 0;
    const double f0 = noteFrequency(69) * std::exp2((ctl_.note - 69) / 12);
    const double lung = (kPadOpen ? 1450.0 : 1100.0) * std::max(ctl_.level, 0.0);
    for (Singer& g : singers_)
      g.control(f0, ctl_.vowel, lung, ctl_.breath, ctl_.vibDepth, ctl_.vibRate, ctl_.note, blockDt);
    return;
  }
  // The voice's temperature wanders a little (tenths of a degree over minutes),
  // and the board warms with what is played.
  tempDrift_ += std::sqrt(blockDt) * 0.004 * urand() - blockDt / 60 * tempDrift_;
  const double temp = tempC_ + tempDrift_ + b.rise;
  // The expo transistor's 1/f noise: a slow wander of the CV (~0.03 c).
  cvNoise_ += kAnalog_ * std::sqrt(blockDt) * 3e-4 * urand() - blockDt / 2 * cvNoise_;
  const double lfo = lfoStep(ctl_.vibRate, blockDt);  // (runs always, as the board's LFOs do)
  const double note = ctl_.note + trim(ctl_.note) / 100 + cvNoise_ + lfoDepthMul_ * ctl_.vibDepth * lfo;
  double noteW = note;
  if (!simple_ && patch_->wobble > 0) {  // a pipe's slow wobble (~2 Hz, cents)
    wob1_ += std::sqrt(blockDt) * 6 * urand() - blockDt * 12 * wob1_;
    wob2_ += (wob1_ - wob2_) * blockDt * 12;
    noteW += patch_->wobble / 100 * wob2_;
  }
  // (the two cores' detuning, semitones, scaled by every unison's PJ_DETUNE: src/detune.h, Detuning.md 9.2)
  // (and by the width: half an octave of it a unit, about the note; the wet's share of the chorus or the ensemble with it,
  // the dry giving way so that the level stands)
  width_ += (1 - std::exp(-blockDt / 0.05)) * (ctl_.width - width_);
  const double det = simple_ ? 0.0 : patch_->detune * detuneAll() * (std::fabs(width_) > 1e-6 ? std::exp2(0.5 * width_) : 1.0);
  wetMul_ = 1 + 0.35 * width_;
  ensDepth_ += (1 - std::exp(-blockDt / 0.5)) * (ctl_.ensDepth - ensDepth_);
  dryMul_ = std::sqrt(std::max(0.1, 1 - (patch_->ensemble > 0 ? 0.6 : 0.35) * (wetMul_ * wetMul_ - 1)));
  if (!simple_) noteW -= det / 2;
  const double drift1 = coreDrift(0, blockDt);
  noteW += drift1;
  slope_ = coreCurrent(noteW, temp) / C_;
  if (!simple_) {
    const LeadPatch& P = *patch_;
    if (bank_) bank_->setAttack(ctl_.attack);
    if (bank_ && ctl_.shaped) bank_->setShape(ctl_.shape);
    if (bank_ && ctl_.strike != bankStrike_) { bankStrike_ = ctl_.strike; bank_->strike(); }
    if (bank_) bank_->control(ctl_.note + lfoDepthMul_ * ctl_.vibDepth * lfo, ctl_.vel, blockDt, ctl_.detune);
    if (core2_) {
      // (a second core locked to the first drifts with it)
      const double n2 = noteW + P.secondSemis + ctl_.sync + det + (P.syncWin > 0 ? 0.0 : coreDrift(1, blockDt) - drift1);
      const double u = std::isfinite(n2) ? std::clamp(n2 / 12, 0.0, 10.0) : 0.0;
      const int k = std::clamp(int(u), 0, 9);
      slope2_ = coreCurrent(n2 + (tune2_[k] + (tune2_[k + 1] - tune2_[k]) * (u - k)) / 100 - trim(ctl_.note) / 100,
                            temp) / C2_;
      if (P.syncWin >= 1 && slope_ > 0) {
        // (r ramps of the second core in one of the first, the last cut at f of its height: their mean, taken out in the
        // mixer, so that the sweep moves no DC)
        const double r = std::max(slope2_ / slope_, 1e-3), whole = std::floor(r), f = r - whole;
        syncMean_ = 0.5 * (whole + f * f) / r - 0.5;
      }
    }
    const double f0 = noteFrequency(69) * std::exp2((ctl_.note - 69) / 12);
    // (The comb at the pitch sounding: the vibrato and the wobble too, the pair's middle; it stood
    // at the key's while the tone moved.)
    const double fNowC = noteFrequency(69) * std::exp2((noteW + det / 2 - trim(ctl_.note) / 100 - 69) / 12);
    if (!comb_.empty()) {
      const double rawLen = std::isfinite(fNowC) && fNowC > 0 ? fsC_ / fNowC : 100.0;
      combLen_ = std::isfinite(rawLen) ? std::clamp(rawLen, 2.0, double(comb_.size() - 2)) : 100.0;
    }
    if (bowString_) {
      // The bowed string's loop at the pitch sounding: the bridge's low-pass at ~6 x the note (4-12 kHz),
      // its phase delay at the note taken off the loop, and a loss a round trip for a ~2 s free ring (the
      // fundamental's); the bow turns now and then (as the metallic pad's), its weight from the key.
      const double fc = std::clamp(6 * fNowC, 4000.0, 12000.0);
      bsA_ = 1 - std::exp(-2 * M_PI * fc / fsC_);
      // (The lag taken at kPhK x the note: the overtones, less delayed by the low-pass than the fundamental, pull
      // the locked Helmholtz period short; at the note alone (1) the string sounded +4..+6 c sharp from C5, +14 c at
      // C8; at 3 x it is within 3 c to C7 (+2 through the middle), C8 -8 c; 4 x overshoots at the top, -7 c at G7.)
      const double w = 2 * M_PI * kBowedPhK_ * fNowC / fsC_, pole = 1 - bsA_;
      const double ph = std::atan2(pole * std::sin(w), 1 - pole * std::cos(w));  // (the low-pass's lag)
      const double rawBs = std::isfinite(fNowC) && fNowC > 0 && w > 0 ? fsC_ / fNowC - ph / w : 100.0;
      bsLen_ = std::isfinite(rawBs) ? std::clamp(rawBs, 4.0, double(bsNeck_.size() - 2)) : 100.0;
      bsG_ = std::pow(10.0, -3.0 / (2.0 * fNowC));
      bowStep(0, blockDt);
    }
    if (P.pwm > 0) {  // the width's own triangle, ~0.6 Hz (pwmHz_)
      pwmPh_ += 2 * M_PI * pwmHz_ * blockDt;
      if (pwmPh_ > M_PI) pwmPh_ -= 2 * M_PI;
      pw_ = P.pw + P.pwm * (2 * std::fabs(pwmPh_) / M_PI - 1);
    } else {
      pw_ = P.pw;
    }
    // The line on the exciters: steam and wave (velShape), overdrive. (Its level moves under 0.6 dB with it. Not the fifths'
    // folder: deeper, it rounds the ramp, duller by 1.5 semitones of centroid, the wrong way for a crescendo.)
    blow_ += (1 - std::exp(-blockDt / 0.03)) * (ctl_.blow - blow_);
    {
      if (P.drive > 0) grit_ = std::exp2(1.2 * std::clamp(blow_, -1.4, 0.6));
      static const double kVelShape = knob("PJ_CALLIOPE_VEL", 1);
      // (The pair rounds the triangle nearest a sine at a drive of 1.6, its third -32 dB; harder it squares
      // it: 2.2 -21, 2.8 -17 dB. So a key over 0.4 drives it past the sine, a soft one stays there.)
      const double v = std::clamp(strikeVel_ + 0.4 * blow_, 0.0, 1.0);
      sineKT_ = 1.6 + P.velShape * kVelShape * std::max(0.0, v - 0.4);
      breathVel_ = std::max(0.2, 1 + P.velShape * kVelShape * (v - 0.6));
    }
    // (the pair's drive slides to the new key's in ~20 ms: no step in a running wave on a slur)
    sineK_ += (1 - std::exp(-blockDt / 0.02)) * (sineKT_ - sineK_);
    sineTanhK_ = std::tanh(sineK_);
    if (ctl_.strike != lastStrike_) {  // an attack: the chiff's burst; a new syllable
      lastStrike_ = ctl_.strike;
      {
        // The key's speed into the sine's pair and the breath (velShape; PJ_CALLIOPE_VEL x it, 0 the old:
        // velocity moved the calliope's level only, its spectrum's centre within 5 % at C3, C4, C5).
        strikeVel_ = std::clamp(ctl_.vel, 0.0, 1.0);  // (used above, with the line)
      }
      if (bowString_) {
        bowStart(0);
        static const double kPress = knob("PJ_BOWED_PRESS", 0.6);
        bsPress_ = std::clamp(kPress + 0.3 * std::clamp(ctl_.vel, 0.0, 1.0), 0.0, 1.0);
      }
      chiffEnv_ = 0.3 + 0.7 * ctl_.vel;
      bellEnv_ = 0.4 + 0.6 * ctl_.vel;
      if (P.cascade > 0) {
        // The resonators' widths for this attack: the key's own (a stream
        // seeded by it: 0.8..1.25, the same key always alike), each resonator a little
        // chance (+-15 %), and the velocity: a hard key narrower (0.6), a
        // soft one wider (1.4).
        const int key = int(std::lround(ctl_.note));
        Rng keyRng((uint64_t(2) << 32) | uint64_t(uint32_t(key)));  // (kept: src/rng.h)
        const double keyMul = std::exp2(0.32 * keyRng.sym());
        const double velMul = 1.4 - 0.8 * std::clamp(ctl_.vel, 0.0, 1.0);
        for (int k = 0; k < kCasc; ++k) cBwMul_[k] = keyMul * velMul * (1 + 0.15 * urand());
        cAge_ = 0;
        // Each key its own formants: over the keys, each spread evenly over
        // its range in human speech (F1 250-850, F2 800-2300, F3 2000-3200,
        // F4 3000-4200, F5 3800-5000 Hz): a Halton sequence over the key
        // (the radical inverse in base 2, 3, 5, 7, 11), so neighbours lie
        // far apart and any run of keys fills each range; F2 at least 1.25 x
        // F1 (they never cross).
        {
          static const double lo[kCasc] = {250, 800, 2000, 3000, 3800}, hi[kCasc] = {850, 2300, 3200, 4200, 5000};
          static const int base[kCasc] = {2, 3, 5, 7, 11};
          for (int k = 0; k < kCasc; ++k) {
            double u = 0, f = 1;
            for (int n = key + 1; n > 0; n /= base[k]) {
              f /= base[k];
              u += f * (n % base[k]);
            }
            cF_[k] = lo[k] + u * (hi[k] - lo[k]);
          }
          cF_[1] = std::max(cF_[1], 1.25 * cF_[0]);
        }
        // Each key its own placement (the same key always alike): F1, the
        // strongest, near the middle (+-0.2); F2..F5 anywhere in +-0.9.
        for (int k = 0; k < kCasc; ++k) {
          cPan_[k] = (k == 0 ? 0.2 : 0.9) * keyRng.sym();
        }
      }
      if (P.pipes > 0) {
        // Two pipes struck by soft felt hammers, anywhere along them (a node
        // of a mode there leaves it out), the second a moment after the first;
        // the other two bowed. The felt stays on under half a period
        // (0.6-4 ms, shorter for a hard key): faster modes it barely moves.
        // (PJ_METAL_SPOT, 0 the old: any two pipes, anywhere. Then one key's strikes were a lottery: over
        // ten strikes of C4 at 96 the note's own partial ran 15 dB apart, the 1.2x 29 dB, the whole 5.5 dB:
        // the note's pipe bowed only, or struck at its fundamental's node (0.224, 0.776). Now the player
        // strikes the key's own pipe each time and one other of the three, each where a mallet player
        // would, by the free end or the middle, never on the fundamental's nodes: the companion pipe and
        // the places still vary every attack, the note does not.)
        static const bool kSpot = knob("PJ_METAL_SPOT", 1) > 0;
        int a, b;
        if (kSpot) {
          a = 0;
          b = 1 + std::min(2, int(3 * (0.5 + 0.5 * urand())));
        } else {
          a = std::min(3, int(4 * (0.5 + 0.5 * urand())));                     // any pipe ..
          b = (a + 1 + std::min(2, int(3 * (0.5 + 0.5 * urand())))) % 4;  // .. and another
        }
        pipeTop_ = pipeTopRatio(int(std::lround(ctl_.note)));
        for (int k = 0; k < 4; ++k) {
          bowStart(k);
          hit_[k] = k == a || k == b;
          if (!hit_[k]) continue;
          if (kSpot) {
            // by an end (0.02-0.07 of the pipe, either; the fundamental there 0.91-0.68 of its end's) two
            // times in three, else about the middle (0.44-0.56: the fundamental -4.4 dB, the 2.76x left out)
            const double u = 0.5 + 0.5 * urand(), e = 0.02 + 0.05 * (0.5 + 0.5 * urand());
            hPos_[k] = u < 1 / 3.0 ? 0.44 + 0.12 * (0.5 + 0.5 * urand()) : u < 2 / 3.0 ? e : 1 - e;
          } else {
            hPos_[k] = 0.05 + 0.9 * (0.5 + 0.5 * urand());
          }
          hamT_[k] = k == a ? 0 : -(0.005 + 0.035 * (0.5 + 0.5 * urand()));
          {  // the felt's contact: under half the pipe's period (a stiffer, higher pipe throws it off sooner)
            const double kTuneH[4] = {1, 1.2, 2.5, pipeTop_};
            const double fp = noteFrequency(69) * std::exp2((ctl_.note - 69) / 12) * kTuneH[k];
            hamDur_[k] = std::clamp(0.4 / fp, 0.0006, 0.004) * (1.3 - 0.6 * ctl_.vel) * (1 + 0.2 * urand());
          }
          hamAmp_[k] = 0.7 * (0.3 + 0.7 * ctl_.vel) * (1 + 0.15 * urand());
          for (int m = 0; m < 3; ++m) pipeHW_[3 * k + m] = pipeShape(m, hPos_[k]);
        }
      }
      if (P.scat > 0) {
        // Hold one vowel per phrase (from brightness_/knob, default [a]), instead of re-rolling it
        // per key speed (PJ_SCAT_VEL=1 restores the velocity-driven vowel).
        static const bool kVelVowel = knob("PJ_SCAT_VEL", 0) > 0;
        const double nb = urand();
        if (kVelVowel) {
          static const bool kSmooth = knob("PJ_SCAT_SMOOTH", 1) > 0;
          const double v = std::clamp(ctl_.vel + (kSmooth ? 0.0 : 0.08 * nb), 0.0, 1.0);
          scV_ = v < 0.32 ? 1 : v < 0.6 ? 0 : v < 0.78 ? 2 : 3;
          scV2_ = scV_ == 3 ? 2 : scV_;
          if (kSmooth) {
            const double p = v < 0.16 ? 0 : v < 0.46 ? (v - 0.16) / 0.30 : v < 0.85 ? 1 + (v - 0.46) / 0.39 : 2;
            const double g = std::clamp((v - 0.7) / 0.2, 0.0, 1.0), from = p - 0.5 * g * g * (3 - 2 * g);
            scatVowel(p, scF_[1], scG_[1]);
            scatVowel(from, scF_[0], scG_[0]);
            scV2_ = from < p ? -1 : scV_;
          } else {
            for (int k = 0; k < 4; ++k) {
              scF_[0][k] = kScatV[scV_][k], scG_[0][k] = kScatG[scV_][k];
              scF_[1][k] = kScatV[scV2_][k], scG_[1][k] = kScatG[scV2_][k];
            }
          }
        } else {
          const double p = std::clamp(ctl_.vowel * 0.5, 0.0, 2.0);  // (default brightness 1.0 -> vowel 2.0 -> p=1.0 [a])
          scatVowel(p, scF_[1], scG_[1]);
          scatVowel(p, scF_[0], scG_[0]);
          scV_ = 1;
          scV2_ = 1;
        }
        scC_ = urand() < 0.4 ? scC_ : 1 - scC_;
        scT_ = 0;
        scClose_ = 0.010 + 0.015 * (1 - ctl_.vel);  // a soft syllable lingers in the closure
      }
    }
    if (P.bell > 0) bellEnv_ *= std::exp(-blockDt / P.bellTau);
    if (P.pipes > 0) {
      // The pipes' modes at the present pitch (vibrato included): uses precomputed decays, mic projections,
      // and strike-only hammer shapes (T98a93f59) so controlStep computes only mode rotations.
      const double kTune[4] = {1, 1.2, 2.5, pipeTop_};
      static constexpr double kMode[3] = {1, 2.756, 5.404}, kWeight[3] = {1, 0.55, 0.3};
      const double fNow = noteFrequency(69) * std::exp2((note - trim(ctl_.note) / 100 - 69) / 12);
      int n = 0;
      for (int k = 0; k < 4; ++k)
        for (int m = 0; m < 3; ++m, ++n) {
          const double f = fNow * kTune[k] * kMode[m];
          if (!(f > 0) || f > 0.45 * fs_) {
            pR_[n] = pG_[n] = pW_[n] = hW_[n] = pL_[n] = pRt_[n] = 0;
            pC_[n] = 1;
            pS_[n] = 0;
            pK_[n] = k;
            pRe_[n] = pIm_[n] = 0;
            continue;
          }
          const double th = 2 * M_PI * f / fs_;
          pR_[n] = pipeR_[m];
          pC_[n] = std::cos(th);
          pS_[n] = std::sin(th);
          pG_[n] = pipeG_[m];
          pW_[n] = kWeight[m];
          pK_[n] = k;
          hW_[n] = pipeHW_[n];
          pL_[n] = pipeL_[n];
          pRt_[n] = pipeRt_[n];
        }
      for (int i = n; i < nPipe_; ++i) pRe_[i] = pIm_[i] = 0;
      nPipe_ = n;
      for (int k = 0; k < 4; ++k) bowStep(k, blockDt);  // each bow turns now and then
    }
    if (P.cascade > 0) {
      // The cascade's resonators (Klatt's: y = A x + B y1 + C y2, unity gain
      // at DC): the key's own formants (cF_, set at the attack), a little
      // higher for a hard key and a higher note; each wandering slowly
      // (a few % over seconds: the halo's shimmer); their widths this
      // attack's (cBwMul_).
      static const double bw[kCasc] = {80, 100, 140, 200, 260};
      const double a = std::clamp(ctl_.vel, 0.0, 1.0), sc = fastPow(f0 / 220, 0.12), T = 1 / fs_;
      for (int k = 0; k < kCasc; ++k) {
        cWander_[k] += std::sqrt(blockDt) * 0.05 * urand() - blockDt / 2.5 * cWander_[k];
        // The key's own formant (cF_), a hard key ~8 % higher, a soft one lower.
        const double f = std::min(sc * cF_[k] * (1 + 0.16 * (a - 0.5)) * (1 + cWander_[k]), 0.45 * fs_);
        const double b = bw[k] * cBwMul_[k];
        cC_[k] = -std::exp(-2 * M_PI * b * T);
        cB_[k] = 2 * std::exp(-M_PI * b * T) * std::cos(2 * M_PI * f * T);
        cA_[k] = 1 - cB_[k] - cC_[k];
      }
    }
    if (P.phaser > 0) {
      // The phaser's JFETs: their resistance (and the stages' corner) swept
      // exponentially by a slow triangle-ish LFO, 180 Hz .. 4.5 kHz.
      phPh_ += P.phaserRate * blockDt;
      if (phPh_ > 1) phPh_ -= 1;
      const double u = 0.5 - 0.5 * std::cos(2 * M_PI * phPh_);
      const double t = std::tan(M_PI * 180 * std::exp2(4.64 * u) / fs_);
      apA_ = (t - 1) / (t + 1);
    }
    if (P.chiff > 0) {  // the chiff's resonator: ~4 x the note, Q 6
      const double fc = std::clamp(4 * f0, 900.0, 0.4 * fs_);
      chiffG_ = std::tan(M_PI * fc / fs_);
    }
    if (P.formants > 0 && P.scat > 0) {
      double F[4], G[4];
      scatFormants(blockDt, f0, F, G);
      static const double q[4] = {9, 13, 18, 20};
      for (int k = 0; k < 4; ++k) {
        fmG_[k] = std::tan(M_PI * std::min(F[k], 0.45 * fs_) / fsC_);
        fmK_[k] = 1 / q[k];
        fmGain_[k] = G[k];
      }
    } else if (P.formants > 0 && P.body > 0) {
      // Wooden body resonances are fixed and precomputed once in Lead::Lead().
    } else if (P.formants > 0) {
      // "oo" (soft) .. "ah" (hard); the formants follow the note a little.
      static const double oo[4] = {320, 800, 2300, 3300}, ah[4] = {750, 1150, 2600, 3500};
      static const double q[4] = {7, 9, 11, 13};
      const double a = std::clamp(ctl_.vel, 0.0, 1.0), sc = fastPow(f0 / 220, 0.12);
      for (int k = 0; k < 4; ++k) {
        const double f = std::min(sc * (oo[k] + a * (ah[k] - oo[k])), 0.45 * fs_);
        fmG_[k] = std::tan(M_PI * f / fsC_);
        fmK_[k] = 1 / q[k];
      }
    }
  }
  // The comparator on the present rail: its swing and its reference (a divider
  // from +15 V) follow it.
  {
    const double vsw = vsw_ + (b.rail - 15), vref = vref_ * b.rail / 15;
    vhiNow_ = (vref * (r3_ + r4_) + vsw * r3_) / r4_;
    vloNow_ = (vref * (r3_ + r4_) - vsw * r3_) / r4_;
  }
  // The others' ramps through the parallel wires: a current into the summing node (bounded to keep slope > 0 at high voice counts).
  xtalk_ = std::clamp(-b.slopeCurrent(id_, kAnalog_) / C_, -0.25 * slope_, 0.25 * slope_);
  b.setSlope(id_, bank_ || bowString_ ? 0.0 : slope_);
  if (id_ >= 0 && size_t(id_) < b.v.size()) b.v[size_t(id_)].level = std::isfinite(level_) ? level_ : 0.0;
  // The filter's wander (std ~0.15 semitone in the cutoff, ~0.02 in the
  // resonance; tools: PJ_FILTERWANDER scales it).
  const double kw = kAnalog_ * kWander_;
  fcWander_.step(0.53 * kw * wanderKick(8, blockDt), blockDt);
  resWander_.step(0.07 * kw * wanderKick(5, blockDt), blockDt);
  // The ladder's cutoff: an expo current too.
  const double rawFc = kProbeFc_ > 0 ? kProbeFc_ : noteFrequency(69) *
      std::exp2((ctl_.cutoff + fcWander_.x - 69) / 12 * kVT25 / thermalVoltage(temp));
  const double fc = std::isfinite(rawFc) ? std::clamp(rawFc, 0.0, 0.4 * fs_) : 0.0;
  // Each stage a one-pole stepped at stepRate_, the feedback the mean of the last two outputs: late,
  // so its resonance stood sharp of the cutoff and weak (+28 c at 1 kHz, +99 at 4, +180 at 12;
  // r 1.03, 1.12, 1.21 to sing: review/pads.md). Made up (PJ_LADDER_COMP): the stages' g where the
  // loop's phase is -180 degrees at the cutoff (theta the stages' share of it, the feedback's 1.5
  // samples taken out), the resonance scaled by what the loop lacks there of an ideal ladder's
  // 1/4: an ideal one's peak and its edge of oscillation at r = 1, at every cutoff.
  const double wc = 2 * M_PI * fc / stepRate_;
  double gT = 1 - std::exp(-wc), rMul = 1;
  if (ladderComp_ && wc > 1e-6) {
    const double th = (M_PI - 1.5 * wc) / 4, a = std::sin(th) / std::sin(wc + th);
    gT = 1 - a;
    // Cancellation-free identity: 1 - 2 a cos(wc) + a^2 == (1 - a)^2 + 4 a sin^2(wc / 2) (T6fa5f452).
    const double sHalf = std::sin(0.5 * wc);
    const double denom = gT * gT + 4 * a * sHalf * sHalf;
    const double h2 = denom > 0 ? (gT * gT) / denom : 1.0;
    rMul = 1 / (4 * std::cos(0.5 * wc) * h2 * h2);
  }
  dG_ = (gT - g_) / 16;
  dRes_ = (rMul * (kProbeR_ >= 0 ? kProbeR_ : std::clamp(ctl_.res + resWander_.x, 0.0, 1.1)) - res_) / 16;
  vt2_ = 2 * thermalVoltage(temp);
}

double Lead::coreStep(double& out) {
  const double dt = dtC_;
  vBack_[1] = vBack_[0];
  vBack_[0] = v_;
  vLate_ = vBack_[bR_.four ? 1 : 0];
  LeadBoard& b = board();
  double avail = dt;
  if (dead_ > 0) {
    const double u = std::min(dead_, avail);
    dead_ -= u;
    avail -= u;
  }
  // The others' resets through the wires: a charge into the summing node (the
  // integrator's output steps by -Q / C).
  v_ -= b.take(id_) * invC_;
  // The ground under the expo transistor's base, lifted by the outputs'
  // currents: its collector current follows exp(dV / VT).
  const double slope = std::max(1e-6, slope_ * (1 + kAnalog_ * 0.5e-3 * b.sumIout / kVT25) + xtalk_);
  const double vStart = v_;
  v_ += slope * avail;
  const double vPre = v_;
  double resetD = -1;
  // The comparator's threshold, with a little noise (its input, ~0.5 mV), scaled by PJ_ANALOG (T453c0d6b).
  const double hi = vhiNow_ + (kAnalog_ != 0 ? kAnalog_ * 5e-4 * urand() : 0.0);
  if (v_ >= hi) {
    const double over = std::min((v_ - hi) / slope, dt);
    const double d = over / dt;  // the share of this sample after the crossing
    const double td = (vhiNow_ - vloNow_) / slew_;
    const double rem = over - td;
    const double before = v_;
    if (rem >= 0) v_ = vloNow_ + slope * rem;
    else { v_ = vloNow_; dead_ = -rem; }
    b.reset(id_, vloNow_ - hi, kAnalog_);
    // The drop h band-limited (bR_).
    const double h = (v_ - before) + slope * over;  // the step alone (the ramp goes on)
    bR_.step(h, d);
    resetD = d;
  }
  bR_.push(v_);
  out = bR_.out();
  if (!simple_) events(slope, vStart, vPre, resetD, resetD >= 0);
  return out;
}

// The comparator (a pulse) and the flip-flops on the core's events, band-
// limited like the ramp's reset (2-sample polyBLEP or 4-sample cubic BLEP, one or two samples late, as the ramp).
void Lead::events(double slope, double vStart, double vPre, double d, bool reset) {
  const double dt = dtC_;
  // (The comparator and the flip-flops only where the patch listens to them: sound() reads
  // pulseOut_ with pulse > 0, ff1Out_ and ff2Out_ with sub, sub2 or ring > 0.)
  if (patch_->pulse > 0) {
    // A window comparator: up while the ramp is within the width's part of the period, that part
    // centred where the patch's own width puts it (the end of the ramp, its middle at 1 - pw / 2 of
    // the period: still, the same pulse as one comparator and the reset). The width moves both edges
    // about that middle, so the fundamental's phase stands still: a moving width colours the
    // overtones, never the pitch (one edge moved alone swept the phase: 0.36 Hz, +-5 c at C2 on
    // lead-square). Past the period's end the part wraps to the next ramp's beginning; there the
    // falling edge comes earlier by the reset's dead time, so the up part is exactly its width of
    // the period in time too.
    const double R = vhiNow_ - vloNow_, w = 1 - pw_;
    double a = 0.5 * (1 + patch_->pw) - 0.5 * w;
    a -= std::floor(a);
    const double e = a + w, thUp = vloNow_ + a * R;
    bool wraps = e > 1;
    double thDn = wraps ? vloNow_ + (e - 1) * R - slope * R / slew_ : vloNow_ + e * R;
    if (wraps && thDn <= vloNow_) wraps = false, thDn = 1e30;  // (within the dead time: at the reset)
    if (!wraps && e >= 1) thDn = 1e30;                           // (the reset ends it)
    auto up = [&](double v) { return (wraps ? (v >= thUp || v < thDn) : (v >= thUp && v < thDn)) ? 1.0 : -1.0; };
    double s = pulseHi_;
    auto edge = [&](double to, double dd) {
      const double h = to - s;
      s = to;
      bP_.step(h, dd);
    };
    // The ramp's crossings from v0 up to v1 (v1: the naive end of this sample, for the share after each),
    // in order along the ramp.
    auto cross = [&](double v0, double v1) {
      const double lo = std::min(thUp, thDn), hi = std::max(thUp, thDn);
      for (double th : {lo, hi})
        if (v0 < th && v1 >= th) edge(th == thUp ? 1.0 : -1.0, (v1 - th) / (slope * dt));
    };
    cross(vStart, vPre);
    if (reset) {
      edge(up(vloNow_), d);  // the reset: the window's state at the ramp's foot
      if (v_ > vloNow_) cross(vloNow_, v_);
    }
    pulseHi_ = up(v_);
    // The moving width's share of its average taken out (the average 1 - 2 pw: the up part's share
    // less the down part's), so the moving width is no slow offset either: the swept patches (all
    // about 0.5) average zero. A fixed width's standing offset is kept (it sets the ladder's
    // saturation: taken out, lead-voice's and synth-voice's harmonics move 1-2 dB, their
    // fundamental the weaker); PJ_PULSE_DC=1 takes it out too.
    const double mean = kPulseDc_ ? 1 - 2 * pw_ : 2 * (patch_->pw - pw_);
    bP_.push(pulseHi_);  // (a state reached without a crossing, a moved threshold: a plain step)
    pulseOut_ = bP_.out() - mean;
  }
  // The flip-flops: the first toggles on every reset, the second on the first's rising edge (when used).
  if (flipflops_) {
    if (reset) {
      bF1_.step(-2 * ff1_, d);
      ff1_ = -ff1_;
      if (patch_->sub2 > 0 && ff1_ > 0) {
        bF2_.step(-2 * ff2_, d);
        ff2_ = -ff2_;
      }
    }
    bF1_.push(ff1_);
    ff1Out_ = bF1_.out();
    if (patch_->sub2 > 0) {
      bF2_.push(ff2_);
      ff2Out_ = bF2_.out();
    }
  }
  // The second core: its own ramp, reset at its top; soft sync: at the first
  // core's reset, if it is within the window of its top, it fires then.
  if (core2_ && patch_->syncWin >= 1) {
    // Hard sync: the second core runs to the first's reset, starts anew there, and runs on; its own resets on
    // either side of it, also in the same sample.
    auto go = [&](double span, double after) {  // (seconds; `after`: from its end to the sample's)
      const double u = std::min(dead2_, span);
      dead2_ -= u;
      v2_ += slope2_ * (span - u);
      if (v2_ < vhiNow_) return;
      const double over = std::min((v2_ - vhiNow_) / slope2_, span), rem = over - (vhiNow_ - vloNow_) / slew_;
      const double before = v2_;
      v2_ = vloNow_ + slope2_ * std::max(rem, 0.0);
      dead2_ = std::max(-rem, 0.0);
      b2_.step((v2_ - before) + slope2_ * over, (over + after) / dt);
    };
    const double left = reset ? std::clamp(d, 0.0, 1.0) * dt : dt;
    if (reset) {
      go(dt - left, left);
      b2_.step(vloNow_ - v2_, left / dt);
      v2_ = vloNow_;
      dead2_ = 0;
    }
    go(left, 0);
    b2_.push(v2_);
    out2_ = b2_.out();
  } else if (core2_) {
    double avail = dt;
    if (dead2_ > 0) {
      const double u = std::min(dead2_, avail);
      dead2_ -= u;
      avail -= u;
    }
    v2_ += slope2_ * avail;
    bool fired = false;
    if (v2_ >= vhiNow_) {
      const double td = (vhiNow_ - vloNow_) / slew_;
      const double over = std::min((v2_ - vhiNow_) / slope2_, dt), dd = over / dt, rem = over - td;
      const double before = v2_;
      if (rem >= 0) v2_ = vloNow_ + slope2_ * rem;
      else { v2_ = vloNow_; dead2_ = -rem; }
      b2_.step((v2_ - before) + slope2_ * over, dd);
      fired = true;
    }
    if (!fired && reset && patch_->syncWin > 0) {
      const double dd = std::clamp(d, 0.0, 1.0);
      const double vAt = v2_ - slope2_ * dd * dt;
      if (vhiNow_ - vAt <= patch_->syncWin * (vhiNow_ - vloNow_)) {
        const double before = v2_;
        v2_ = vloNow_ + slope2_ * dd * dt;
        b2_.step(v2_ - before, dd);
      }
    }
    b2_.push(v2_);
    out2_ = b2_.out();
  }
}

// Scat: the syllable's formants this block (Hz, F1..F4) and their levels.
//   - The closure (10..25 ms): the lips or the tongue shut; only the voice
//     bar (a murmur under 300 Hz) sounds; then a burst of noise.
//   - The release: the formants glide from the stop's locus to the vowel
//     (F1 from 250 Hz; F2 from ~900 Hz for b, ~1700 Hz for d), ~30 ms.
//   - ei: e gliding to i from 120 ms over ~150 ms.
// The scat vowel at p on the line u (0) - a (1) - i (2): the formants blended in log frequency, the
// levels as they are.
void Lead::scatVowel(double p, double* F, double* G) {
  static const int kLine[3] = {1, 0, 2};  // u, a, i
  p = std::isfinite(p) ? std::clamp(p, 0.0, 2.0) : 1.0;
  const int i = std::clamp(int(p), 0, 1);
  const double u = p - i;
  const int a = kLine[i], b = kLine[i + 1];
  for (int k = 0; k < 4; ++k) {
    F[k] = kScatV[a][k] * std::pow(kScatV[b][k] / kScatV[a][k], u);
    G[k] = kScatG[a][k] + u * (kScatG[b][k] - kScatG[a][k]);
  }
}

void Lead::scatFormants(double dt, double f0, double* F, double* G) {
  static const double locus[2][3] = {{250, 1700, 2700}, {250, 900, 2200}};  // d, b
  scT_ += dt;
  const double t = scT_ - scClose_;
  // The vowel now (a diphthong glides to its second vowel).
  double tgt[4], gain[4];
  const double dg = scV2_ != scV_ ? std::clamp((scT_ - 0.12) / 0.15, 0.0, 1.0) : 0;
  const double sm = dg * dg * (3 - 2 * dg);
  for (int k = 0; k < 4; ++k) {
    tgt[k] = scF_[0][k] + sm * (scF_[1][k] - scF_[0][k]);
    gain[k] = scG_[0][k] + sm * (scG_[1][k] - scG_[0][k]);
  }
  const double sc = fastPow(std::max(f0, 80.0) / 220, 0.1);  // a higher voice, higher formants
  if (t < 0) {  // the closure: the voice bar
    srcGain_ = 0.12;
    F[0] = 250; F[1] = locus[scC_][1]; F[2] = locus[scC_][2]; F[3] = 3400;
    G[0] = 1; G[1] = 0.05; G[2] = 0.03; G[3] = 0.02;
    return;
  }
  if (t < dt) burst_ = 1;  // the release
  srcGain_ = std::min(1.0, 0.12 + t / 0.012);
  const double a = 1 - std::exp(-t / 0.030);
  for (int k = 0; k < 4; ++k) {
    const double from = k < 3 ? locus[scC_][k] : tgt[3];
    F[k] = sc * (from + a * (tgt[k] - from));
    G[k] = gain[k];
  }
}

// The patch's sound circuit: from the core's outputs to the ladder's input
// (volts around the ramp's middle).
double Lead::sound(double saw) {
  const LeadPatch& P = *patch_;
  if (bank_) {
    // (kIn 0.035 V a volt: 0.63 V here is the 22 mV an oscillator at full has at the ladder.)
    const double l = 0.63 * kFusionDrive_ * ctl_.drive * P.fusion;
    const double m = bank_->sample();
    bankLast_ = m;
    xR_ = l * bank_->right();
    return l * m;
  }
  const double mid = 0.5 * (vhi_ + vlo_), half = std::max(0.5 * (vhiNow_ - vloNow_), 1e-6);
  double m = 0;
  if (bowString_) {
    // The bowed string in place of the ramp, the sine and the rosin's bursts (PJ_BOWED_STRING): the bow at
    // 0.127 of the length from the bridge, its speed with the envelope's root (it turns every 5-9 s), a
    // little rosin grain in it; friction as the bow table (STK's: (|dv s + 0.75|)^-4, its slope from the
    // weight), the string's velocity at the bow the two waves' sum. Heard at the bridge (its velocity
    // wave: the force on the body), then the body's resonances below as before.
    const double kBeta = kBowedBeta_;
    const int n = int(bsNeck_.size());
    auto rd = [&](const std::vector<float>& b, double d) {
      const double rp = bsPos_ - d;
      const int i0 = int(std::floor(rp));
      const double fr = rp - i0;
      const double y0 = b[size_t((i0 % n + n) % n)], y1 = b[size_t(((i0 + 1) % n + n) % n)];
      return y0 + fr * (y1 - y0);
    };
    const double nut = -rd(bsNeck_, bsLen_ * (1 - kBeta));
    const double br = rd(bsBridge_, bsLen_ * kBeta);
    bsLp_ += bsA_ * (br - bsLp_);
    const double bridge = -bsG_ * bsLp_;
    const double lv = std::max(level_, 0.0);
    const double vb = (0.03 + kBowedSpeed_ * std::sqrt(lv)) * bowNow_[0] * (1 + 0.01 * whiteNoise());
    const double dv = vb - (nut + bridge);
    const double slope = 5 - 4 * bsPress_;
    const double u = std::fabs(dv * slope) + 0.75, u2 = u * u;
    const double f = dv * std::min(1.0, 1.0 / (u2 * u2));
    bsNeck_[size_t(bsPos_)] = float(bridge + f);
    bsBridge_[size_t(bsPos_)] = float(nut + f);
    bsPos_ = (bsPos_ + 1) % n;
    bsOut_ = br;
    m = kBowedStrLevel_ * half * bsOut_;
  } else {
    const double r = saw - mid;
    m = P.saw * r;
    if (P.pulse > 0) m += P.pulse * half * pulseOut_;
    if (P.sine > 0) {
      // Full-wave rectified ramp: a triangle (its corners only bend), then a
      // differential pair (tanh) rounds it.
      const double tri = 2 * std::fabs(vLate_ - mid) / half - 1;
      m += P.sine * half * tableTanh(sineK_ * tri) / sineTanhK_;
    }
    if (P.sub > 0) m += P.sub * (1 - 0.67 * bassUnder_) * half * ff1Out_;
    if (P.sub2 > 0) m += P.sub2 * half * ff2Out_;
    if (P.ring > 0) m += P.ring * r * ff1Out_;
    if (P.second > 0) m += P.second * (out2_ - mid - (P.syncWin >= 1 ? syncMean_ * (vhiNow_ - vloNow_) : 0.0));
    if (P.xring > 0)  // a Gilbert cell: both inputs through their differential pairs, multiplied
      m += inharm_ * P.xring * half * tableTanh(1.5 * r / half) * tableTanh(1.5 * (out2_ - mid) / half);
    if (P.bow > 0) {
      // The bow lets go near the end of each ramp (the string's slip): a burst
      // of rosin noise once a period.
      const double ph = std::clamp((vLate_ - vloNow_) / (2 * half), 0.0, 1.0);
      const double w = std::max(0.0, (ph - 0.8) / 0.2);
      m += P.bow * half * 0.6 * w * w * noiseOs_ * whiteNoise();
    }
  }
  if (P.hpf <= 0) {  // (a bass under it: one pole at 180 Hz let in, by its share; a patch with a high-pass has that one raised)
    underLp_ += underA_ * (m - underLp_);
    m -= bassUnder_ * underLp_;
  }
  if (!shaped_) return m;  // (none of the shapers below: the strings, most pads)
  if (P.scat > 0) {
    m *= srcGain_;
    if (burst_ > 1e-3) {  // the stop's release: a few ms of noise
      m += half * 0.8 * burst_ * noiseOs_ * whiteNoise();
      burst_ *= std::exp(-1 / (0.004 * fsC_));
    }
  }
  if (P.breath > 0) {
    // A reverse-biased junction's noise, band-passed (~0.5 .. 5 kHz), into a
    // delay-line comb at the note's period: the pipe's resonances.
    const double wn = noiseOs_ * whiteNoise();
    brLp_ += brA1_ * (wn - brLp_);
    brHp_ += brA2_ * (brLp_ - brHp_);
    double b = brLp_ - brHp_;
    if (P.comb > 0 && !comb_.empty()) {
      const int n = int(comb_.size());
      const double rp = combPos_ - combLen_;
      const int fl = int(std::floor(rp));
      const double fr = rp - fl;
      const int i0 = ((fl % n) + n) % n, i1 = i0 + 1 == n ? 0 : i0 + 1;
      const double y0 = comb_[size_t(i0)], y1 = comb_[size_t(i1)];
      const double fbv = y0 + fr * (y1 - y0);
      const double c = b + P.comb * fbv;
      comb_[size_t(combPos_)] = float(c);
      combPos_ = combPos_ + 1 == n ? 0 : combPos_ + 1;
      b = (1 - P.comb) * c * 2.5;
    }
    m += P.breath * breathVel_ * half * 0.5 * b * std::max(level_, 0.0) / std::max(ctl_.level, 0.05);
  }
  if (P.formants > 0) {
    // Four band-passes in parallel (trapezoidal state-variable), levels
    // falling with the formant; a little of the source through.
    const double* gain = fmGain_;
    double f = 0.4 * m;
    for (int k = 0; k < 4; ++k) {
      const double g = fmG_[k], kk = fmK_[k];
      const double a1 = 1 / (1 + g * (g + kk)), a2 = g * a1;
      const double v1 = a1 * fmA_[k] + a2 * (m - fmB_[k]);
      const double v2 = fmB_[k] + g * v1;
      fmA_[k] = 2 * v1 - fmA_[k];
      fmB_[k] = 2 * v2 - fmB_[k];
      f += gain[k] * kk * 2.5 * v1;
    }
    m = f;
  }
  if (P.drive > 0) {
    // The overdrive: a preamp's gain into an asymmetric diode pair (a soft
    // knee one way, harder the other), then the mid scoop.
    const double x = (1 + 7 * P.drive) * grit_ * m / half;
    const double y = x > 0 ? tableTanh(x + 0.2) - tableTanh(0.2)
                           : x / fastPow(1 + (-x) * (-x) * std::sqrt(-x), 0.4);
    m = 0.8 * half * y;
    if (P.notch > 0) {
      const double in = m;
      const double o = nb_[0] * in + nz_[0];
      nz_[0] = nb_[1] * in - nb_[3] * o + nz_[1];
      nz_[1] = nb_[2] * in - nb_[4] * o;
      m = in + P.notch * 0.6 * (o - in);
    }
  }
  if (P.fold > 0) m = half * std::sin(P.fold * 1.4 * m / half);
  if (P.hpf > 0) {  // the RC high-pass before the ladder
    hpLp_ += (hpA_ + bassUnder_ * std::max(0.0, underA_ - hpA_)) * (m - hpLp_);
    m -= hpLp_;
  }
  return m;
}

// After the ladder, volts: the chiff's pinged resonator, the chorus.
double Lead::post(double y) {
  const LeadPatch& P = *patch_;
  if (P.chiff > 0 && chiffEnv_ > 1e-4) {
    const double g = chiffG_, k = 1 / 6.0;
    const double a1 = 1 / (1 + g * (g + k)), a2 = g * a1;
    const double in = chiffEnv_ * whiteNoise();
    const double v1 = a1 * chiffA_ + a2 * (in - chiffB_);
    const double v2 = chiffB_ + g * v1;
    chiffA_ = 2 * v1 - chiffA_;
    chiffB_ = 2 * v2 - chiffB_;
    y += P.chiff * 1.2 * v1;
    chiffEnv_ *= std::exp(-1 / (0.025 * fs_));
  }
  if (!bellPost_ && P.bell > 0 && bellEnv_ > 1e-4) {  // (PJ_BELL_POST=0: as before, through the amplifier)
    // The bell: the two cores' sines (each ramp rectified and rounded) into a
    // ring modulator; past the ladder, so it rings bright over the pad.
    const double mid = 0.5 * (vhi_ + vlo_), half = std::max(0.5 * (vhiNow_ - vloNow_), 1e-6);
    auto sine = [&](double v) { return tableTanh(1.6 * (2 * std::fabs(v - mid) / half - 1)) * kInvTanh16; };
    y += inharm_ * P.bell * 3.0 * bellEnv_ * sine(v_) * sine(v2_);
  }
  if (P.pipes > 0) {
    const double kFb = kBowForce_, kJoint = kPipeJoint_;
    const double lv = std::max(level_, 0.0), on = std::min(1.0, lv / 0.05), vb0 = (0.04 + 0.22 * lv) * on, fb = kFb * on;
    double v[4] = {}, f[4];
    for (int i = 0; i < nPipe_; ++i) v[pK_[i]] += pW_[i] * pRe_[i];
    for (int k = 0; k < 4; ++k) {
      if (hit_[k]) {  // struck, not bowed: it rings free
        f[k] = 0;
        continue;
      }
      const double dv = vb0 * bowNow_[k] - v[k];  // (the bow either way; it turns every 5-9 s)
      const double u = std::fabs(dv) * 5 + 0.75, u2 = u * u;
      f[k] = fb * (dv * std::min(1.0, 1.0 / (u2 * u2)) + 0.01 * lv * whiteNoise());
    }
    const double kFelt = kFeltDamp_;
    double ham[4] = {};
    for (int k = 0; k < 4; ++k) {
      if (!hit_[k]) continue;
      if (hamT_[k] >= 0 && hamT_[k] < hamDur_[k] && kFelt > 0) {  // (over the blow, as the glass's in glassSample)
        const double push = std::sin(M_PI * hamT_[k] / hamDur_[k]);
        const double take = 1 - std::pow(std::max(1 - kFelt, 1e-6), 2 * push * push / (hamDur_[k] * fs_));
        double vh = 0, w2 = 0;
        for (int i = 0; i < nPipe_; ++i)
          if (pK_[i] == k) {
            vh += hW_[i] * pRe_[i];
            w2 += hW_[i] * hW_[i];
          }
        if (w2 > 1e-12)
          for (int i = 0; i < nPipe_; ++i)
            if (pK_[i] == k) pRe_[i] -= take * vh * hW_[i] / w2;
      }
      const double t = hamT_[k], d = hamDur_[k];
      if (t >= 0 && t < d) {
        const double s = std::sin(M_PI * t / d);
        ham[k] = hamAmp_[k] * 2 / (d * fs_) * s * s;
      }
      if (t < d) hamT_[k] += 1 / fs_;
    }
    const double kRoom = kRoomCouple_, kRoomDamp = kRoomDamp_;
    const double pr = kRoom * 0.3 * 2.5 * roomP();
    double eOut = 0, eLin = 0, eQuad = 0;
    for (int i = 0; i < nPipe_; ++i) {
      const double in = pW_[i] * f[pK_[i]] + kJoint * pipeJoint_;
      const double a = 0.3 * 2.5 * (pL_[i] + pRt_[i]), d = std::min(kRoomDamp * kRoom * a * a, 1.0), rr = pR_[i] * (1 - d);
      const double re = rr * (pC_[i] * pRe_[i] - pS_[i] * pIm_[i]) + pG_[i] * in + hW_[i] * ham[pK_[i]];
      const double im = rr * (pS_[i] * pRe_[i] + pC_[i] * pIm_[i]);
      eOut += (1 - (1 - d) * (1 - d)) * (pRe_[i] * pRe_[i] + pIm_[i] * pIm_[i]);
      const double push = pr * (pL_[i] + pRt_[i]);
      eLin += 2 * re * push;
      eQuad += push * push;
      pRe_[i] = re;
      pIm_[i] = im;
    }
    const double sc = roomScale(eOut, eLin, eQuad);
    double l = 0, r = 0, joint = 0;
    for (int i = 0; i < nPipe_; ++i) {
      pRe_[i] += sc * pr * (pL_[i] + pRt_[i]);
      l += pL_[i] * pRe_[i];
      r += pRt_[i] * pRe_[i];
      joint += pRe_[i];
    }
    pipeJoint_ = joint;
    // The microphones' middle and their difference (the two sides): heard
    // past the amplifier (the pipes ring on their own: the bow's speed
    // follows the envelope, a struck pipe rings out after the key); the ramp
    // through the ladder a quiet layer, through the amplifier.
    pipeMid_ = inharm_ * P.pipes * 5.0 * 0.5 * (l + r);
    pipeSide_ = inharm_ * P.pipes * 5.0 * 0.5 * (l - r);
    y = 0.4 * y;
  }
  if (P.xfmr > 0 && !xfmrPost_) {
    // The output transformer: its flux follows the voltage's integral (above
    // the magnetizing corner); as the core saturates the inductance falls
    // and the low notes lose their peaks (compressed, thickened).
    flux_ += xfA_ * (y - flux_);
    const double s = tableTanh(flux_ / 0.5);
    y *= 1 - 0.4 * P.xfmr * s * s;
  }
  if (P.phaser > 0) {
    // Six all-pass stages (first order, each at the JFETs' corner), the
    // output fed back into the first; half the dry beside: notches move.
    double a = y + 0.55 * phY_;
    for (double& z : apZ_) {
      const double o = apA_ * a + z;
      z = a - apA_ * o;
      a = o;
    }
    phY_ = a;
    // Its depth on the filter envelope (PJ_PHASER_ENV, 0 the old: always full). While the ladder is
    // still closed a pad is nearly its fundamental alone, and a notch passing it is no timbre but a
    // level: the same key came 6-10 dB apart from strike to strike by where the sweep happened to be.
    // So the wet share comes in as the filter opens (from PJ_PHASER_FLOOR at a closed filter; as far as
    // it has opened in this note, so the sweep stays whole when the envelope settles to sustain), the dry
    // made up so the level stays (dry 0.6 + wet 0.6 through the loop's mean gain 1/(1-0.55^2): x0.93).
    const double d = kPhaserEnv_ ? kPhaserFloor_ + (1 - kPhaserFloor_) * std::clamp(ctl_.fltOpen, 0.0, 1.0) : 1.0;
    y = (0.6 + 0.33 * (1 - d)) * y + P.phaser * 0.6 * d * a;
  }
  if (P.cascade > 0 && inharm_ > 0) {  // (tests: PJ_INHARM=0 leaves it out, to read the core's pitch)
    // The cascade runs pre-VCA (the downstream VCA silences idle resonators when the key is released;
    // cGain_ itself is clamped to [0.5, 2.0]). What each resonator adds is heard from cPan_[k].
    const double pr = kHaloRoom_ * tableTanh(roomP() / 0.5) * 0.5;
    const double kComp = kHaloComp_;
    const double aAtt = cAttA_, aG = cGainA_;
    const double aNow = cAge_ < 1.5 * fs_ ? std::max(aAtt, 1 / (cAge_ + 0.02 * fs_)) : aAtt;
    if (cAge_ < 2.0 * fs_) cAge_ += 1;
    auto follow = [&](double& e, double v) { e += aNow * (v - e); };
    follow(cEnvSrc_, std::fabs(y));
    double x = y, side = 0;
    for (int k = 0; k < kCasc; ++k) {
      const double in = x + pr;
      const double out = cA_[k] * in + cB_[k] * cY1_[k] + cC_[k] * cY2_[k];
      cY2_[k] = cY1_[k];
      cY1_[k] = out;
      const double d = out - x;
      follow(cEnv_[k], std::fabs(d));
      if (kComp > 0) cGain_[k] += aG * (cGainT_[k] - cGain_[k]);
      side -= cPan_[k] * cGain_[k] * d;  // (the side adds to the left: a left place, negative, adds there)
      x += cGain_[k] * d;
    }
    cascSide_ = 0.5 * side;
    // The whole sound's envelope, into the ring the resonators read late; update 100 ms gain targets on the
    // same 16-sample block cadence (T14212418).
    follow(cEnvTot_, std::fabs(x));
    if (++cTotSub_ >= 16) {
      cTotSub_ = 0;
      cTotPos_ = (cTotPos_ + 1) % kTotRing;
      cTotRing_[cTotPos_] = float(cEnvTot_);
      if (kComp > 0) {
        // Delayed whole-sound feedback exponent is 0.75 * kHaloWhole_ (1.5 at default PJ_HALOWHOLE=2).
        for (int k = 0; k < kCasc; ++k) {
          const int back = std::clamp(int(std::min(cDelay_[k] * fs_ / 16.0, cAge_ / 32.0)), 0, kTotRing - 1);
          const int idx = ((cTotPos_ - back) % kTotRing + kTotRing) % kTotRing;
          const double tot = std::max(double(cTotRing_[idx]), 0.7 * cEnvSrc_);
          const double own = fastPow((0.7 * cEnvSrc_ + 1e-6) / (cEnv_[k] + 1e-6), 1.0 / 3.0);
          const double whole = fastPow((cEnvSrc_ + 1e-6) / (tot + 1e-6), 0.75 * kHaloWhole_);
          const double cap = std::max(0.5, 1.5 * (cEnvSrc_ + 1e-6) / (cEnv_[k] + 1e-6));
          const double g = std::clamp(own * whole, 0.5, std::min(2.0, cap));
          cGainT_[k] = 1 + kComp * (g - 1);
        }
      }
      cLevT_ = kHaloLevel_ > 0 ? std::clamp(fastPow((1.8 * cEnvSrc_ + 1e-6) / (cEnvTot_ + 1e-6), kHaloLevel_), 0.5, 2.0) : 1.0;
    }
    cLev_ += cLevA_ * (cLevT_ - cLev_);
    cascSide_ *= cLev_;
    y = x * cLev_;
  }
  if (P.ensemble > 0 && !bbd_.empty()) {
    // Three bucket-brigade lines from one input (the string machine's): each
    // delay ~5 ms swept by a slow (0.6 Hz) and a fast (6 Hz) LFO, the three
    // 120 degrees apart (evaluated via sinTurn + 120-degree identity, T9e4b29ca).
    const int n = int(bbd_.size());
    bbdLp_ += 0.5 * (y - bbdLp_);
    bbd_[size_t(bbdPos_)] = float(bbdLp_);
    ensS_ += 0.62 * dt_;
    ensF_ += 6.1 * dt_;
    if (ensS_ >= 1) ensS_ -= 1;
    if (ensF_ >= 1) ensF_ -= 1;
    constexpr double kSqrt3Over2 = 0.86602540378443864676;
    const double sS = sinTurn(ensS_), cS = sinTurn(ensS_ >= 0.75 ? ensS_ - 0.75 : ensS_ + 0.25);
    const double sF = sinTurn(ensF_), cF = sinTurn(ensF_ >= 0.75 ? ensF_ - 0.75 : ensF_ + 0.25);
    const double fast = 0.22 * ensDepth_;
    const double msTab[3] = {
        5.0 + 1.6 * sS + fast * sF,
        5.0 + 1.6 * (-0.5 * sS + kSqrt3Over2 * cS) + fast * (-0.5 * sF + kSqrt3Over2 * cF),
        5.0 + 1.6 * (-0.5 * sS - kSqrt3Over2 * cS) + fast * (-0.5 * sF - kSqrt3Over2 * cF),
    };
    const float* line = bbd_.data();
    const double msToSamples = 1e-3 * fs_;
    double tap[3] = {};
    for (int k = 0; k < 3; ++k) {
      const double rp = bbdPos_ - msTab[k] * msToSamples;
      const double fl = std::floor(rp);
      const double fr = rp - fl;
      const int i0 = ((int(fl) % n) + n) % n, i1 = i0 + 1 == n ? 0 : i0 + 1;
      tap[k] = line[i0] + fr * (line[i1] - line[i0]);
    }
    bbdPos_ = bbdPos_ + 1 == n ? 0 : bbdPos_ + 1;
    const double w = tap[0] + tap[1] + tap[2];
    // (x1.24: as loud as the chorus it replaces on the strings, C3..C5 within 1 dB;
    // PJ_ENS_STEREO=1 puts the 120-degree quadrature difference (tap[1] - tap[2]) into the sides
    // with the mono sum unchanged.)
    if (ensStereo_) chSide_ = 0.5 * 1.24 * P.ensemble * wetMul_ * 0.35 * (tap[1] - tap[2]);
    y = 1.24 * (0.5 * dryMul_ * y + P.ensemble * wetMul_ * 0.35 * w);
  } else if (chorusPair_) {
    static const double kPairHz = knob("PJ_CHORUS_HZ", 0), kPairMono = knob("PJ_CHORUS_MONO", 0.5), kPairWet = knob("PJ_CHORUS_WET", 0.6);
    double wetSide = 0;
    const double mid = pair_.step(y, fs_, kPairHz > 0 ? kPairHz : P.chorusHz, &wetSide), g = kPairWet * P.chorus * wetMul_;
    chSide_ = g * wetSide;
    y = 0.7 * dryMul_ * y + kPairMono * g * mid;
  } else if (P.chorus > 0 && !bbd_.empty()) {
    // A bucket-brigade line, two taps swept by their own LFOs (0.6, 0.83 Hz)
    // around 7 and 11 ms, its clock's low-pass; mixed with the dry.
    const int n = int(bbd_.size());
    bbdLp_ += 0.5 * (y - bbdLp_);
    bbd_[size_t(bbdPos_)] = float(bbdLp_);
    chPh1_ += 0.6 * dt_;
    chPh2_ += 0.83 * dt_;
    if (chPh1_ >= 1) chPh1_ -= 1;
    if (chPh2_ >= 1) chPh2_ -= 1;
    const float* line = bbd_.data();
    const double msToSamples = 1e-3 * fs_;
    auto tap = [&](double ms) {
      const double rp = bbdPos_ - ms * msToSamples;
      const double fl = std::floor(rp);
      const double fr = rp - fl;
      const int i0 = ((int(fl) % n) + n) % n, i1 = i0 + 1 == n ? 0 : i0 + 1;
      return line[i0] + fr * (line[i1] - line[i0]);
    };
    const double w = tap(7 + 1.5 * sinTurn(chPh1_)) + tap(11 + 1.8 * sinTurn(chPh2_));
    bbdPos_ = bbdPos_ + 1 == n ? 0 : bbdPos_ + 1;
    if (chorusStereo_) {
      chSide_ = kChorusSide_ * P.chorus * 0.45 * w * std::sqrt(1 - kChorusMid_ * kChorusMid_);
      y = 0.7 * y + kChorusMid_ * P.chorus * 0.45 * w;
    } else {
      y = 0.7 * y + P.chorus * 0.45 * w;
    }
  }
  return y;
}

// Two bucket-brigade lines swept against each other, one to each side: the wet's middle returned, its side in *side.
double Lead::PairChorus::step(double x, double fs, double hz, double* side) {
  if (line.empty()) line.assign(size_t(std::ceil(0.006 * fs)) + 4, 0.0f), hpA = 1 - std::exp(-2 * M_PI * 150 / fs);
  const int n = int(line.size());
  lp += 0.5 * (x - lp);  // (the clock's low-pass)
  line[size_t(pos)] = float(lp);
  auto tap = [&](double ms) {
    const double rp = pos - ms * 1e-3 * fs, fl = std::floor(rp), fr = rp - fl;
    const int i0 = ((int(fl) % n) + n) % n, i1 = i0 + 1 == n ? 0 : i0 + 1;
    return line[size_t(i0)] + fr * (line[size_t(i1)] - line[size_t(i0)]);
  };
  // A triangle: a steady detuning that only changes its side; its corners rounded (8 % of the turn), no step of pitch.
  ph += hz / fs;
  if (ph >= 1) ph -= 1;
  const double t = 4 * std::fabs(ph - 0.5) - 1, a = std::fabs(t), c = std::max(a - (1 - 0.16), 0.0);
  const double tri = std::copysign(a - c * c / (2 * 0.16), t) / (1 - 0.08);
  const double wl = tap(3.5 + 1.85 * tri), wr = tap(3.5 - 1.85 * tri), mid = 0.5 * (wl + wr);
  pos = pos + 1 == n ? 0 : pos + 1;
  *side = 0.5 * (wl - wr);
  hp += hpA * (mid - hp);  // (the middle's wet without the bass, whose root would swell and sink with the sweep)
  return mid - hp;
}

void Lead::process(float* out, int n) {
  if (n > 0) sideCap_ = std::max(sideCap_, size_t(n) + 64);
  processLoop(out, n, [this] { return Lead::sample(); }, [this] { Lead::controlStep(); }, [this] { Tube::settle(); });
}

float Lead::sample() {
  if (!simple_ && patch_->plate > 0) {
    if (testDp_ != 0) gRe_[0] += testDp_;  // (tests: a NaN, or a kick)
    testDp_ = 0;
    const double y = glassSample();
    const double g = 0.3 * outScale() * inst_.gain * levelTrim(inst_);
    if (side_.size() > sideCap_) side_.erase(side_.begin(), side_.begin() + (side_.size() - sideCap_ / 2));
    side_.push_back(std::isfinite(glassSide_) ? float(kGlassWidth_ * g * glassSide_) : 0.0f);
    return finish(float(0.3 * y));
  }
  if (!singers_.empty()) {
    static const double kGain = knob("PJ_CHOIRGAIN", 0.2);
    if (testDp_ != 0) singers_[0].kick(testDp_);  // (tests: a NaN, or a kick)
    testDp_ = 0;
    double y = 0;
    for (Singer& g : singers_) y += g.sample();
    return finish(float(kGain * y));
  }
  // Into the ladder: the ramp around its middle, attenuated to tens of mV (a
  // transistor ladder's input range: its tanh at 2 VT).
  const double mid = 0.5 * (vhi_ + vlo_), kIn = 0.035, kInX = kIn * kProbeIn_;
  const double* vo = vos_;
  const double ka = kAnalog_;
  g_ += dG_;
  res_ += dRes_;
  const bool twins = bank_ && bank_->twins();
  if (twins && !stereo_) {  // (the right's ladder starts as the left's)
    std::copy(y_, y_ + 4, yR_);
    std::copy(w_, w_ + 4, wR_);
    y4PrevR_ = y4Prev_;
    fbLpR_ = fbLp_;
    stereo_ = true;
  }
  const bool diode = patch_->diode > 0;
  const double hpA = diodeHpA_;
  const double ivt = 2 / vt2_, isk = ivt * (64 / M_LN2), lim = 19 * vt2_, vg = vt2_ * g_;
  const double o0 = ka * vo[0], o1 = ka * vo[1], o2 = ka * vo[2], o3 = ka * vo[3], o4 = ka * vo[4];
  const double vg0 = diode ? vt2_ * std::min(0.85, 1.8 * g_) : vg;
  const double r4 = diode ? std::min(4.6, 4.4 * res_) : 4 * res_;
  auto ladder = [&](const double x, double* yy, double* ww, double& y4p, double& flp, const int steps) {
    double y0 = yy[0], y1 = yy[1], y2 = yy[2], y3 = yy[3], w0 = ww[0], w1 = ww[1], w2 = ww[2], w3 = ww[3];
    double yp = y4p;
    if (!diode) {
      for (int k = 0; k < steps; ++k) {
        const double fb = 0.5 * (y3 + yp);
        yp = y3;
        const double in = ladderTanh(x - r4 * fb + o0, lim, ivt, isk);
        y0 += vg * (in - w0);
        w0 = ladderTanh(y0 + o1, lim, ivt, isk);
        y1 += vg * (w0 - w1);
        w1 = ladderTanh(y1 + o2, lim, ivt, isk);
        y2 += vg * (w1 - w2);
        w2 = ladderTanh(y2 + o3, lim, ivt, isk);
        y3 += vg * (w2 - w3);
        w3 = ladderTanh(y3 + o4, lim, ivt, isk);
      }
    } else {
      double lp = flp;
      for (int k = 0; k < steps; ++k) {
        const double fbRaw = 0.5 * (y3 + yp);
        yp = y3;
        lp += hpA * (fbRaw - lp);
        const double fb = fbRaw - lp;  // (303 high-pass coupling in feedback preserves low end while squelching)
        const double in = ladderTanh(x - r4 * fb + o0, lim, ivt, isk);
        y0 += vg0 * (in - w0);
        w0 = ladderTanh(y0 + o1, lim, ivt, isk);
        y1 += vg * (w0 - w1);
        w1 = ladderTanh(y1 + o2, lim, ivt, isk);
        y2 += vg * (w1 - w2);
        w2 = ladderTanh(y2 + o3, lim, ivt, isk);
        y3 += vg * (w2 - w3);
        w3 = ladderTanh(y3 + o4, lim, ivt, isk);
      }
      flp = lp;
    }
    yy[0] = y0; yy[1] = y1; yy[2] = y2; yy[3] = y3;
    ww[0] = w0; ww[1] = w1; ww[2] = w2; ww[3] = w3;
    y4p = yp;
  };
  // The bell's ring modulator: the two cores' sines (each ramp rectified and rounded), multiplied.
  const bool bellOn = bellPost_ && !simple_ && patch_->bell > 0;
  auto bellSine = [&]() {
    const double half = std::max(0.5 * (vhiNow_ - vloNow_), 1e-6);
    auto sine = [&](double v) { return tableTanh(1.6 * (2 * std::fabs(v - mid) / half - 1)) * kInvTanh16; };
    return sine(v_) * sine(v2_);
  };
  static const double kTap = std::clamp(knob("PJ_LADDER_TAP", 1), 0.0, 1.0);
  const double tapped = kTap * patch_->tap;
  const double dp = testDp_;
  testDp_ = 0;
  const bool skipCore = bank_ != nullptr || bowString_;
  double y3;
  if (os_ == 1) {
    double saw = mid;
    if (!skipCore) coreStep(saw);
    const double x = (simple_ ? (saw - mid) : sound(saw)) * kInX + dp;
    ladder(x, y_, w_, y4Prev_, fbLp_, 2);
    if (twins) ladder(xR_ * kInX + dp, yR_, wR_, y4PrevR_, fbLpR_, 2);
    y3 = y_[3] + tapped * (y_[1] - y_[3]);
    if (bellOn) bellRaw_ = bellSine();
  } else {
    // At the circuit's rate: one ladder step a fast sample, each on its own input; hold dp across os_ sub-steps.
    for (int j = 0; j < os_; ++j) {
      double saw = mid;
      if (!skipCore) coreStep(saw);
      const double x = (simple_ ? (saw - mid) : sound(saw)) * kInX + dp;
      ladder(x, y_, w_, y4Prev_, fbLp_, 1);
      dec_.put(y_[3] + tapped * (y_[1] - y_[3]));
      if (bellOn) decB_.put(bellSine());
    }
    y3 = dec_.out();
    if (bellOn) bellRaw_ = decB_.out();
  }
  // The amplifier: an OTA, gain from its bias current (the envelope), a soft
  // limit on its input.
  level_ += 0.02 * (ctl_.level - level_);
  // Volts again, with the passband's loss made up in part: the ladder's
  // gain under the cutoff is 1 / (1 + 4r), -14 dB at r = 1; the output stage
  // gives back (1 + 2r) of it (as later ladder designs do).
  double y = y3 / kIn * (1 + 2 * res_);
  if (!simple_) y = post(y);
  // The OTA: its gain from the envelope's bias current; when closed it still
  // leaks the always-running oscillator; its control feedthrough steps with
  // the bias (the DC blocker makes it a thump); hum picked up on the way out.
  const double hum = board().humOf(id_);
  // (The curve at 2x on an oversampled voice: at the output's rate tanh(y / 2) of a C7 left its
  // folded harmonics ~45 dB down; the bleed beside it and the halo's side as late as it.)
  double curve, yb = y;
  if (otaOs_) {
    double a, b;
    up_.put(y, a, b);
    otaDec_.put(ladderTanh(a, 38, 1, 64 / M_LN2));
    otaDec_.put(ladderTanh(b, 38, 1, 64 / M_LN2));
    curve = otaDec_.out();
    yb = lagY_[lagPos_];
    lagY_[lagPos_] = y;
    const double cs = lagS_[lagPos_];
    lagS_[lagPos_] = cascSide_;
    cascSide_ = cs;
    const double ch = lagC_[lagPos_];
    lagC_[lagPos_] = chSide_;
    chSide_ = ch;
    if (++lagPos_ == otaLag_) lagPos_ = 0;
  } else {
    curve = ladderTanh(y, 38, 1, 64 / M_LN2);
  }
  static const double kTapOn = std::clamp(knob("PJ_LADDER_TAP", 1), 0.0, 1.0);
  if (tapGainFor_ != patch_) tapGainFor_ = patch_, tapGain_ = fastPow(10.0, kTapOn * patch_->tapDb / 20);
  double vca = tapGain_ * patch_->makeup * (level_ * 2.0 * curve + ka * bleed_ * yb) + ka * ft_ * level_ + hum;
  // The output transformer where it is, past the amplifier (PJ_XFMR_POST, 0 the old: before it, on the
  // ladder's volts, so a soft key and a hard one, -dyn 0.1 and 1.0, came with one harmonic profile within
  // 0.1 dB; review/pads.md). Its knee where the old one's stood for a mezzo key (the amplifier at 0.6:
  // -dyn 0.5, velocity ~96, the sustain), so a louder note's core saturates more, a soft one's less.
  double xg = 1;
  if (!simple_ && xfmrPost_) {
    static const double kRef = 0.6;
    // (no DC through it: the amplifier's standing offset and feedthrough held off by the coupling, ~3 Hz)
    xfDc_ += xfDcA_ * (vca - xfDc_);
    flux_ += xfA_ * (vca - xfDc_ - flux_);
    const double s = tableTanh(flux_ / (0.5 * kRef * patch_->makeup));
    xg = 1 - 0.4 * patch_->xfmr * s * s;
    vca *= xg;
  }
  // (one side a sample, whatever adds to it: the twin, the pipes, the halo's places, the chorus)
  bool sideOn = false;
  double sideAcc = 0;
  if (bank_ && sided()) {
    // The twin: the right through its own ladder and an amplifier alike; the middle out, the difference to the sides.
    double side = 0;
    if (twins) {
      const double yr = (yR_[3] + tapped * (yR_[1] - yR_[3])) / kIn * (1 + 2 * res_);
      const double r = patch_->makeup * (level_ * 2.0 * ladderTanh(yr, 38, 1, 64 / M_LN2) + ka * bleed_ * yr) + ka * ft_ * level_ + hum;
      side = 0.5 * (vca - r);
      vca = 0.5 * (vca + r);
    }
    const double g = 0.3 * outScale() * inst_.gain * levelTrim(inst_);
    if (std::isfinite(side)) {  // (the right jack's capacitor: the side's share of it)
      jackS_ += jackA_ * (side - jackS_);
      side -= jackS_;
    }
    sideOn = true;
    if (std::isfinite(side)) sideAcc += g * side;
  }
  if (!simple_ && patch_->pipes > 0) vca += pipeMid_;  // the pipes, past the amplifier
  if (bellOn) {
    // The bell past the amplifier, on its own (weaknesses.md 12.2, review/pads.md: through the
    // pad's 0.18 s attack it swelled in and had no strike): struck at the key's level (without the
    // envelope), its own decay (bellTau), let go with the pad (the amplifier's release as its share
    // of where it stood at the release); its gain glides over 0.5 ms (no step at a strike).
    if (ctl_.gate) lvOff_ = level_;
    const double rel = ctl_.gate ? 1.0 : lvOff_ > 1e-9 ? std::min(1.0, level_ / lvOff_) : 0.0;
    const double want = patch_->makeup * kBellLv_ * ctl_.peak * rel * inharm_ * patch_->bell * 3.0 * bellEnv_;
    bellGain_ += (1 - std::exp(-1 / (0.0005 * fs_))) * (want - bellGain_);
    vca += bellGain_ * bellRaw_;
  }
  // Into the mixer's 1 kohm: the ground's current. (A NaN stays in this voice:
  // it resets itself; the board must not keep it.)
  board().output(id_, std::isfinite(vca) ? vca * 1e-3 : 0.0);
  if (!simple_ && patch_->pipes > 0) {
    // The side: the pipes' difference (post-VCA, as pipeMid_ is added past the amplifier),
    // at the output's scale and the instrument's trim.
    const double g = 0.3 * outScale() * inst_.gain * levelTrim(inst_);
    sideOn = true;
    if (std::isfinite(pipeSide_)) sideAcc += kPipeWidth_ * g * pipeSide_;
  }
  if (!simple_ && patch_->cascade > 0) {
    // The side: what the resonators add at their places, through the same
    // amplifier (its gain now), at the output's scale and the trim.
    const double g = 0.3 * 2.0 * level_ * outScale() * inst_.gain * levelTrim(inst_);
    sideOn = true;
    if (std::isfinite(cascSide_)) sideAcc += g * cascSide_;
  }
  if (!simple_ && (chorusStereo_ || ensStereo_)) {
    // The chorus's / ensemble's side through the same amplifier: its gain where the middle's signal stands on the
    // curve (the curve's power over its input's, each over ~5 ms: the soft limit squeezes both alike;
    // tanh(y / 2): 0.5 while small), at the output's scale and the trim.
    chEc_ += chEa_ * (curve * curve - chEc_);
    chEy_ += chEa_ * (yb * yb - chEy_);
    const double gs = chEy_ > 1e-30 ? std::clamp(std::sqrt(chEc_ / chEy_), 0.0, 0.5) : 0.5;
    const double g = 0.3 * patch_->makeup * level_ * 2.0 * gs * xg * outScale() * inst_.gain * levelTrim(inst_);
    sideOn = true;
    if (std::isfinite(chSide_)) sideAcc += g * chSide_;
  }
  double out = simple_ || patch_->echo == 0 ? vca : echoStep(vca);
  // The output jack: a coupling capacitor into the mixer. The amplifier is DC-coupled, so what stands
  // in the ladder's output (a narrow pulse's mean, which the ladder's saturation is voiced on; the
  // pairs' offsets) and the control's feedthrough come out multiplied by the envelope: a step at each
  // key, its slow part a thump under the note. The capacitor (with the output's own ~5 Hz, Tube::finish)
  // passes the steps' audible edge and keeps the rest from the mixer and the room.
  if (std::isfinite(out)) {
    jack_ += jackA_ * (out - jack_);
    out -= jack_;
  }
  if (send_ > 0) {  // (the file's chorus send, CC 93, on the whole sound)
    double wetSide = 0;
    const double mid = sendPair_.step(std::isfinite(out) ? out : 0.0, fs_, 0.5, &wetSide), dry = 1 / std::sqrt(1 + 0.5 * send_ * send_);
    sideAcc += dry * send_ * wetSide * 0.3 * outScale() * inst_.gain * levelTrim(inst_);
    out = dry * (out + 0.5 * send_ * mid);
    sideOn = true;
  }
  if (sideOn) {
    if (side_.size() > sideCap_) side_.erase(side_.begin(), side_.begin() + (side_.size() - sideCap_ / 2));
    side_.push_back(std::isfinite(sideAcc) ? float(sideAcc) : 0.0f);
  }
  return finish(float(0.3 * out));
}

const float* Lead::takeSide(int n) {
  if (send_ <= 0 && (simple_ || (patch_->pipes == 0 && patch_->plate == 0 && patch_->cascade == 0 && !sided() && !chorusStereo_ && !ensStereo_)))
    return nullptr;
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

// The glass plate, per block: its modes at the note (no vibrato: a struck
// plate's pitch is its own), their decay (glass rings long: T60 ~6 s for the
// first mode, shorter up the spectrum; a released key's damper: 1.5 s), and
// at an attack two felt hammers, the second 5-40 ms after the first, each at
// a random place on the torus, each mode excited as its shape there; under
// half the first mode's period on the glass (0.5-4 ms, shorter for a harder
// key); and the bow moved to a random place.
void Lead::glassControl(double dt) {
  // (The pitch: the lowest modes, 1, 1.022 (a pair) and 1.164, beat within a
  // critical band. Heard through the pixel-difference pickups the first mode
  // carries most of a strike's energy (78 % over 8 random strikes; the pair,
  // moving alike at the paired pixels, mostly cancels: 6 %): it is put on
  // the note. A strike near its nodal lines lets the 1.164 mode lead, ~2.6
  // semitones up: the hammer's place is part of the sound. PJ_GLASSPITCH: the
  // ratio put on the note.)
  const double f1 = noteFrequency(69) * std::exp2((ctl_.note - 69) / 12) / kGlassPitch_;
  int n = 0;
  for (int k = 0; k < kGlassModes && k < kGlassMax; ++k) {
    const double f = f1 * kGlassRatio[k];
    if (f > 0.45 * fs_) break;  // (the ratios ascend)
    double t60 = std::max(0.25, 6.0 * fastPow(double(kGlassRatio[k]), -0.7));
    if (k == 1 || k == 2) t60 = std::max(1e-3, t60 * kGlassPairT60_);
    if (!ctl_.gate) t60 = std::min(t60, 1.5);
    gR_[k] = std::exp(-6.9078 / (t60 * fs_));
    gG_[k] = 1 - gR_[0];  // the bow's force into the mode: the same for all (the first mode's peak gain 1)
    gC_[k] = std::cos(2 * M_PI * f / fs_);
    gS_[k] = std::sin(2 * M_PI * f / fs_);
    ++n;
  }
  for (int k = n; k < nGlass_; ++k) gRe_[k] = gIm_[k] = 0;
  nGlass_ = n;
  // Do not consume urand() in bowStep before the first strike so pre-note silence cannot shift lazy hammer spots.
  if (lastStrike_ > 0) bowStep(0, dt);
  if (ctl_.strike != lastStrike_) {
    lastStrike_ = ctl_.strike;
    // Each mode's shape at a random place (bilinear between the cells).
    auto placeAt = [&](double* w, double x, double y) {
      x = std::fmod(x + kGlassN, double(kGlassN));
      y = std::fmod(y + kGlassN, double(kGlassN));
      const int x0 = int(std::floor(x)), y0 = int(std::floor(y));
      const double fx = x - x0, fy = y - y0;
      for (int k = 0; k < kGlassModes && k < kGlassMax; ++k) {
        auto g = [&](int i, int j) { return double(kGlassShape[k][i % kGlassN][j % kGlassN]); };
        w[k] = (1 - fx) * ((1 - fy) * g(x0, y0) + fy * g(x0, y0 + 1)) + fx * ((1 - fy) * g(x0 + 1, y0) + fy * g(x0 + 1, y0 + 1));
      }
    };
    auto place = [&](double* w) { placeAt(w, kGlassN * (0.5 + 0.5 * urand()), kGlassN * (0.5 + 0.5 * urand())); };
    // The hammers: each has its player's spot, where the note's mode is strong and leads the next
    // three (of 24 tried, once for the voice), and lands within about a cell of it (+-0.75). Struck
    // anywhere, a strike near a nodal line came 10 dB softer or let the 1.164 mode lead (2.6
    // semitones up): one key at one velocity -34 .. -24 dB. (PJ_GLASS_HAMSPOT=0: anywhere, as before.)
    static const bool kSpot = knob("PJ_GLASS_HAMSPOT", 1) > 0;
    if (kSpot && gHomeX_[0] < 0)
      for (int h = 0; h < 2; ++h) {
        double bestS = -1, w[kGlassMax];
        for (int t = 0; t < 24; ++t) {
          const double x = kGlassN * (0.5 + 0.5 * urand()), y = kGlassN * (0.5 + 0.5 * urand());
          placeAt(w, x, y);
          const double others = w[1] * w[1] + w[2] * w[2] + w[3] * w[3];
          const double sc = w[0] * w[0] * w[0] * w[0] / (others + 0.05);
          if (sc > bestS) { bestS = sc; gHomeX_[h] = x; gHomeY_[h] = y; }
        }
      }
    for (int h = 0; h < 2; ++h) {
      if (kSpot) placeAt(gHW_[h], gHomeX_[h] + 0.75 * urand(), gHomeY_[h] + 0.75 * urand());
      else place(gHW_[h]);
      gHamDur_[h] = std::clamp(0.4 / f1, 0.0005, 0.004) * (1.3 - 0.6 * ctl_.vel) * (1 + 0.2 * urand());
      gHamAmp_[h] = 0.5 * (0.2 + 0.8 * ctl_.vel) * (1 + 0.1 * urand());
      gHamT_[h] = h == 0 ? 0 : -(0.005 + 0.035 * (0.5 + 0.5 * urand()));
    }
    bowStart(0);
    // The bow: where the first mode (the note) leads the other low modes
    // most, of twelve random places (the player bows where the glass sings
    // its note: elsewhere the bow locks onto the 1.022 pair, which the
    // pickups' differences mostly cancel, or onto the 1.164 mode, 2.6
    // semitones up). The measure: the first mode's shape there against the
    // next three's.
    {
      double best[kGlassMax], bestA = -1;
      for (int t = 0; t < 12; ++t) {
        place(gBW_);
        const double others = gBW_[1] * gBW_[1] + gBW_[2] * gBW_[2] + gBW_[3] * gBW_[3];
        const double a = gBW_[0] * gBW_[0] / (others + 0.05);
        if (a > bestA) {
          bestA = a;
          std::copy(gBW_, gBW_ + kGlassMax, best);
        }
      }
      std::copy(best, best + kGlassMax, gBW_);
    }
    // The bow's hair is a few cells wide: it averages the short waves out
    // (the bow drives and feels the low modes, barely the high).
    for (int k = 0; k < kGlassModes && k < kGlassMax; ++k) {
      const double q = kGlassRatio[k] / 1.6;
      gBW_[k] /= 1 + q * q;
    }
  }
}

// One sample of the glass: the hammers' raised-cosine pushes into the modes,
// the bow (as the metal pipes': stick-slip against the plate's velocity at
// the bow, an STK bow table, a little rosin noise to start it; its speed
// follows the envelope, so the plate swells and holds like a pad), the modes
// turning and decaying; the two pickups (left and right); returns their
// middle, keeps their difference for the sides.
double Lead::glassSample() {
  const double kFelt = kFeltDamp_;
  double ham[2] = {};
  for (int h = 0; h < 2; ++h) {
    // (the felt takes its share of the motion over the blow, by its push; all in the first sample, until 2026-12-26, was a
    // step in a sounding plate)
    if (gHamT_[h] >= 0 && gHamT_[h] < gHamDur_[h] && kFelt > 0) {
      const double push = std::sin(M_PI * gHamT_[h] / gHamDur_[h]);
      const double take = 1 - std::pow(std::max(1 - kFelt, 1e-6), 2 * push * push / (gHamDur_[h] * fs_));
      double vh = 0, w2 = 0;
      for (int k = 0; k < nGlass_; ++k) {
        vh += gHW_[h][k] * gRe_[k];
        w2 += gHW_[h][k] * gHW_[h][k];
      }
      if (w2 > 1e-12)
        for (int k = 0; k < nGlass_; ++k) gRe_[k] -= take * vh * gHW_[h][k] / w2;
    }
    const double t = gHamT_[h], d = gHamDur_[h];
    if (t >= 0 && t < d) {
      const double s = std::sin(M_PI * t / d);
      ham[h] = gHamAmp_[h] * 2 / (d * fs_) * s * s;
    }
    if (t < d) gHamT_[h] += 1 / fs_;
  }
  level_ += 0.02 * (ctl_.level - level_);
  const double lv = std::max(level_, 0.0), vb = (0.05 + 0.3 * lv) * bowNow_[0];  // (it turns every 5-9 s)
  double v = 0;
  for (int k = 0; k < nGlass_; ++k) v += gBW_[k] * gRe_[k];
  const double dv = vb - v;
  const double u = std::fabs(dv) * 5 + 0.75, u2 = u * u;
  const double fb = lv > 1e-4 ? kGlassBow_ * (dv * std::min(1.0, 1.0 / (u2 * u2)) + 0.01 * lv * whiteNoise()) : 0;
  const double kRoom = kRoomCouple_, kRoomDamp = kRoomDamp_;
  const double pr = kRoom * 0.3 * 0.5 * roomP();
  double eOut = 0, eLin = 0, eQuad = 0;
  for (int k = 0; k < nGlass_; ++k) {
    const double a = 0.3 * 0.5 * (gL_[k] + gRt_[k]), d = std::min(kRoomDamp * kRoom * a * a, 1.0), rr = gR_[k] * (1 - d);
    const double re = rr * (gC_[k] * gRe_[k] - gS_[k] * gIm_[k]) + gHW_[0][k] * ham[0] + gHW_[1][k] * ham[1] +
                      gG_[k] * gBW_[k] * fb;
    const double im = rr * (gS_[k] * gRe_[k] + gC_[k] * gIm_[k]);
    eOut += (1 - (1 - d) * (1 - d)) * (gRe_[k] * gRe_[k] + gIm_[k] * gIm_[k]);
    const double push = pr * (gL_[k] + gRt_[k]);
    eLin += 2 * re * push;
    eQuad += push * push;
    gRe_[k] = re;
    gIm_[k] = im;
  }
  const double s = roomScale(eOut, eLin, eQuad);
  double l = 0, r = 0;
  for (int k = 0; k < nGlass_; ++k) {
    gRe_[k] += s * pr * (gL_[k] + gRt_[k]);
    l += gL_[k] * gRe_[k];
    r += gRt_[k] * gRe_[k];
  }
  glassSide_ = 0.5 * (l - r);
  return 0.5 * (l + r);
}

// The echo: a bucket-brigade line after the amplifier, its clock wavering a
// little (0.3 Hz), the line's low-pass (two poles at the clock filter's
// 3.5 kHz) and its compander's soft limit inside the loop: each repeat darker
// and rounder.
double Lead::echoStep(double x) {
  if (echo_.empty()) return x;
  const LeadPatch& P = *patch_;
  const int n = int(echo_.size());
  echoPh_ += 0.3 / fs_;
  if (echoPh_ >= 1) echoPh_ -= 1;
  const double d = std::clamp(P.echoMs * 1e-3 * fs_ * (1 + 0.004 * std::sin(2 * M_PI * echoPh_)), 0.0, n - 2.0);
  const double rp = echoPos_ - d;
  const int fl = int(std::floor(rp));
  const double fr = rp - fl;
  const int i0 = ((fl % n) + n) % n, i1 = i0 + 1 == n ? 0 : i0 + 1;
  const double wet = echo_[size_t(i0)] + fr * (echo_[size_t(i1)] - echo_[size_t(i0)]);
  echoLp1_ += echoLpA_ * (x + P.echoFb * wet - echoLp1_);
  echoLp2_ += echoLpA_ * (echoLp1_ - echoLp2_);
  echo_[size_t(echoPos_)] = float(2 * tableTanh(0.5 * echoLp2_));
  echoPos_ = echoPos_ + 1 == n ? 0 : echoPos_ + 1;
  return x + P.echo * wet;
}

// ---------------------------------------------------------------------------

// Each key's own formant offset, -1..1: random per key (a stream seeded by it), fixed,
// centred over the keyboard so the spread does not brighten or darken on
// average.
static double keyFormant(int key) {
  static const auto table = [] {
    std::array<double, 128> t{};
    double mean = 0;
    for (int k = 0; k < 128; ++k) {
      t[k] = Rng((uint64_t(3) << 32) | uint64_t(k)).uniform();  // (kept: src/rng.h)
      mean += t[k] / 128;
    }
    for (double& v : t) v = std::clamp(v - mean, -1.0, 1.0);
    return t;
  }();
  return table[std::clamp(key, 0, 127)];
}

LeadPlayer::LeadPlayer(Lead& l) : Performer(l), lead_(l) {
  // PJ_LEAD_KNOBS="k1,k4,k5,k6,k7[,k8,k3]" (0..1; below 0: untouched): locale-independent C-decimal parsing.
  double k[7] = {-1, -1, -1, -1, -1, -1, -1};
  if (const char* e = std::getenv("PJ_LEAD_KNOBS")) {
    const char* p = e;
    while (*p == ' ' || *p == '\t') ++p;
    if (*p) {
      int got = 0;
      bool bad = false;
      for (int i = 0; i < 7; ++i) {
        while (*p == ' ' || *p == '\t') ++p;
        const char* end = nullptr;
        double val = 0;
        if (!parseDoubleC(p, &end, &val) || !std::isfinite(val)) { bad = true; break; }
        k[i] = val;
        ++got;
        p = end;
        while (*p == ' ' || *p == '\t') ++p;
        if (*p == ',') ++p;
        else {
          if (*p != '\0') bad = true;
          break;
        }
      }
      if (!bad && *p != '\0') bad = true;
      if (bad || got < 5) {
        leadKnobWarnOnce("PJ_LEAD_KNOBS", e, "5 to 7 comma-separated numbers (k1,k4,k5,k6,k7[,k8,k3])");
      } else {
        static const int kAt[7] = {0, 3, 4, 5, 6, 7, 2};
        for (int i = 0; i < got; ++i)
          if (k[i] >= 0) setKnob(kAt[i], k[i]);
      }
    }
  }
}

bool LeadPlayer::setKnob(int k, double x) {
  if (!std::isfinite(x)) return false;
  if (std::strncmp(lead_.instrument().name, "lead-bass+lead", 14) != 0) return false;
  x = std::clamp(x, 0.0, 1.0);
  switch (k) {
    case 0: shape_.rise = ClockOscBank::riseOf(x); break;
    case 3: shape_.dwell = ClockOscBank::dwellOf(x); break;
    case 4: shape_.lfos = 0.5 * x; break;
    case 5: shape_.noise = x; break;
    case 6: shape_.ah = x; break;
    case 7: shape_.eh = x; break;
    case 2: shape_.oh = x; break;
    default: return false;
  }
  shaped_ = true;
  return true;
}

void LeadPlayer::seed(unsigned s) {
  rng_.reseed((uint64_t(4242) << 32) | s);  // (kept: src/rng.h)
  // The voice's own trims: a chord's filters open each to its own place at its own speed, as a polysynth's hand-trimmed voices
  // do. Whole in the brass, strings, voice and pads, 0.4 of it in the leads, none in the basses and drums; seed 0 nominal.
  static const double kSpread = knob("PJ_VOICE_SPREAD", 1) * knob("PJ_ANALOG", 1);
  const char* fam = lead_.instrument().family;
  const bool none = s == 0 || std::strcmp(fam, "bass") == 0 || std::strcmp(fam, "drum") == 0 || std::strcmp(fam, "tom") == 0;
  const double w = none ? 0 : std::max(0.0, kSpread) * (std::strcmp(fam, "lead") == 0 ? 0.4 : 1.0);
  Rng r(streamSeed(Stream::kLeadSpread, s));
  trimCut_ = w * 1.25 * (r.sym() + r.sym());  // (1 semitone rms, 2.5 at the most)
  trimEnv_ = 1 + w * 0.06 * r.sym();
  trimRes_ = w * 0.03 * r.sym();
  capFlt_ = std::exp2(w * 0.17 * r.sym());  // (within 12 %)
  capAmp_ = std::exp2(w * 0.17 * r.sym());
  fallRng_ = r;  // (the falls' chances go on in the same stream: nothing else of the voice moves with them)
}

void LeadPlayer::setRide(const KnobRide& r) {
  if (r.points.empty() || r.probe.empty()) {
    ride_ = r;
    return;
  }
  KnobRide calibrated = r;
  // BS.1770-4 K-weighting biquad coefficients (exact ITU-R BS.1770-4 at 48 kHz; bilinear-scaled for other fs_).
  double sb0 = 1.53512485958697, sb1 = -2.69169618940638, sb2 = 1.19839281085285;
  double sa1 = -1.69065929318241, sa2 = 0.73248077421585;
  double hb0 = 1.0, hb1 = -2.0, hb2 = 1.0;
  double ha1 = -1.99004745483398, ha2 = 0.99007225036621;
  if (std::fabs(fs_ - 48000.0) > 1.0 && fs_ > 1000.0) {
    // Stage 1: pre-filter high shelf (f0=1681.97445 Hz, G=+3.99984385 dB, Q=0.707175237)
    const double vh = std::pow(10.0, 3.999843853973347 / 20.0);
    const double vb = std::pow(vh, 0.4996667741545416);
    const double k1 = std::tan(M_PI * 1681.974450955533 / fs_);
    const double q1 = 0.7071752369554196;
    const double a0s = 1.0 + k1 / q1 + k1 * k1;
    sb0 = (vh + vb * k1 / q1 + k1 * k1) / a0s;
    sb1 = 2.0 * (k1 * k1 - vh) / a0s;
    sb2 = (vh - vb * k1 / q1 + k1 * k1) / a0s;
    sa1 = 2.0 * (k1 * k1 - 1.0) / a0s;
    sa2 = (1.0 - k1 / q1 + k1 * k1) / a0s;
    // Stage 2: RLB high-pass (f0=38.1354709 Hz, Q=0.500327037)
    const double k2 = std::tan(M_PI * 38.13547087602444 / fs_);
    const double q2 = 0.5003270373238773;
    const double a0h = 1.0 + k2 / q2 + k2 * k2;
    hb0 = 1.0 / a0h;
    hb1 = -2.0 / a0h;
    hb2 = 1.0 / a0h;
    ha1 = 2.0 * (k2 * k2 - 1.0) / a0h;
    ha2 = (1.0 - k2 / q2 + k2 * k2) / a0h;
  }
  const size_t nSamp = std::max<size_t>(1, fs_ > 0 ? size_t(0.6 * fs_) : 1);
  // A setting's loudness (K-weighted, dB): the part's keys, 0.6 s each, on an isolated nominal voice.
  auto loudness = [&](const RideKnobs& kIn) {
    RideKnobs k = kIn;
    k.gainDb = 0.0;  // idempotent: never feed prior gainDb back into probe
    double e = 0;
    for (int key : calibrated.probe) {
      Lead lead(lead_.instrument(), true);  // isolated local LeadBoard: never touches shared global board
      LeadPlayer p(lead);
      p.probing_ = true;
      p.ride_.points = {{0, k}};
      p.setDynamics(dyn_);
      p.brightness_ = brightness_;
      p.air_ = air_;
      p.ctlCut_ = ctlCut_;
      p.ctlRes_ = ctlRes_;
      p.ctlAtk_ = ctlAtk_;
      p.ctlRel_ = ctlRel_;
      p.mute_ = mute_;
      p.hardness_ = hardness_;
      p.release_ = release_;
      p.formantSpread_ = formantSpread_;
      p.shaped_ = shaped_;
      p.shape_ = shape_;
      const int note = std::clamp(key, lead_.instrument().lo, lead_.instrument().hi);
      p.noteOn(note, calibrated.probeVel);
      std::vector<float> buf(nSamp);
      p.render(buf.data(), int(buf.size()));
      double a1 = 0, a2 = 0, b1 = 0, b2 = 0, sum = 0;
      for (float x : buf) {
        if (!std::isfinite(x)) continue;
        const double v = sb0 * x + a1;
        a1 = sb1 * x - sa1 * v + a2;
        a2 = sb2 * x - sa2 * v;
        const double y = hb0 * v + b1;
        b1 = hb1 * v - ha1 * y + b2;
        b2 = hb2 * v - ha2 * y;
        if (std::isfinite(y)) sum += y * y;
      }
      e += 10 * std::log10(std::max(sum / buf.size(), 1e-12)) / calibrated.probe.size();
    }
    return e;
  };
  const double rest = loudness(RideKnobs{});
  for (KnobRide::Point& q : calibrated.points) {
    const double lvl = loudness(q.k);
    const double diff = rest - lvl;
    q.k.gainDb = std::isfinite(diff) ? std::clamp(diff, -12.0, 12.0) : 0.0;
  }
  ride_ = std::move(calibrated);
}

void LeadPlayer::setHold(bool h) {
  hold_ = h;
  if (!h && stackTop_ == 0 && gate_) {
    gate(false, false);
    released();
  }
}

// A phrase's end let fall, a step of dt.
// The synth brass plays the horn section's part, its falls too: where the wheel leaves a phrase's last note (kCueFall, its time
// read ahead: src/midifile.cc fallTime) every key goes on down to a fifth (PJ_SYNTHBRASS_FALL, 7 semitones; 0: the wheel's bend
// alone), or up as far as the section's doit, slow at first, there as the key goes up; darker and softer on the way down.
void LeadPlayer::stepFall(double dt) {
  static const double kTo = std::clamp(knob("PJ_SYNTHBRASS_FALL", 7), 0.0, 12.0);
  constexpr double kOff = 0.02;  // (fallTime's)
  if (std::fabs(roll_) > kOff) wheelSeen_ = true;
  if (kTo > 0 && gate_ && cued_ && cue_.v[kCueFall] > 0 && std::strcmp(lead_.instrument().family, "brass") == 0) {
    const double to = cue_.v[kCueDoit] > 0 ? cue_.v[kCueDoit] : -kTo, way = to > 0 ? 1 : -1;
    if (way * roll_ > kOff && way * fallRoll_ <= kOff) fallAt_ = 0, fallTo_ = to, fallSecs_ = std::max(0.1, cue_.v[kCueFall] * (way > 0 ? 0.9 : 1.0)), fallOwn_ = false;
    else if (way * roll_ <= kOff && !fallOwn_) fallAt_ = -1;  // (the wheel back while the key is down)
  }
  fallRoll_ = roll_;
  double bend = 0, cut = 0, db = 0;
  if (fallAt_ >= 0) {
    fallAt_ += dt;
    const double x = std::min(1.0, fallAt_ / fallSecs_), u = fastPow(x, 1.7), at = u * fallTo_, wheel = fallOwn_ ? 0 : 2 * tailRoll(gate_);
    bend = fallTo_ > 0 ? std::max(0.0, at - wheel) : std::min(0.0, at - wheel);  // (the file's own bend where it is the larger)
    cut = fallTo_ > 0 ? 0 : (fallOwn_ ? -6 : -20) * u;
    db = fallOwn_ ? 0 : (fallTo_ > 0 ? -6 : -10) * u;
    fallBend_ = bend;
  } else {
    fallBend_ *= std::exp(-dt / 0.01);
    if (std::fabs(fallBend_) < 1e-4) fallBend_ = 0;
  }
  const double k = 1 - std::exp(-dt / 0.005);
  fallCut_ = cut == 0 && std::fabs(fallCut_) < 1e-4 ? 0 : fallCut_ + k * (cut - fallCut_);
  fallDb_ = db == 0 && std::fabs(fallDb_) < 1e-4 ? 0 : fallDb_ + k * (db - fallDb_);
}

// A lead's phrase thrown away: now and then the pitch drops off its last note as the key goes up, 3 to 5 semitones, a harder key
// further, in 0.18 to 0.3 s. Not twice running by one voice (a line may take its voices in turn), not at the piece's end, and never where the file moves the wheel itself.
// PJ_LEAD_FALL: how often (0: never .. 1: at every such end but the next).
void LeadPlayer::fallAtRelease() {
  static const double kShare = std::clamp(knob("PJ_LEAD_FALL", 0.4), 0.0, 1.0);
  if (kShare <= 0 || wheelSeen_ || !cued_ || !SongClock::get().playing || std::strcmp(lead_.instrument().family, "lead") != 0) return;
  static const bool kShow = knob("PJ_FALL_LOG", 0) > 0;
  if (kShow && cue_.v[kCuePhraseEnd] > 0.5f)
    std::fprintf(stderr, "lead end at %.2f s: key %d, held %.2f s (own %.2f), velocity %.0f, end %.0f, era %d\n", SongClock::get().now, note_, sinceOnClock_,
                 cue_.v[kCueOwnLen], 127 * velAmt_, cue_.v[kCuePhraseEnd], pieceEra());
  if (pieceEra() == 1) return;  // (the Baroque on a synthesizer: as written; the later eras are read into many a synth song)
  const double end = cue_.v[kCuePhraseEnd];
  if (end < 0.5 || end > 1.5 || cue_.v[kCueOwnLen] < 0.25 || sinceOnClock_ < 0.25 || velAmt_ < 69.5 / 127) return;
  const bool falls = fallRng_.unit() < kShare && !fellLast_;
  fellLast_ = falls;
  if (!falls) return;
  const double hard = std::clamp((velAmt_ * 127 - 70) / 50, 0.0, 1.0);
  fallAt_ = 0, fallOwn_ = true, fallTo_ = -(3 + 2 * hard), fallSecs_ = 0.18 + 0.12 * fallRng_.unit();
  if (kShow) std::fprintf(stderr, "lead fall at %.2f s: key %d, %.1f semitones in %.2f s\n", SongClock::get().now, note_, fallTo_, fallSecs_);
}

void LeadPlayer::gate(bool on, bool retrigger) {
  if (on && (retrigger || !gate_)) {
    amp_.attack = flt_.attack = true;
    fltPeak_ = flt_.v;  // (the phaser's depth: from where the filter is, opening again)
    sinceOnClock_ = vibT_ = 0;
    bendSlow_ = 2 * roll_;
    ++strike_;
    // Each attacked note its own vibrato: deeper or shallower, and its own
    // rotation speed, uniform within 15 % of the setting (a slurred note
    // keeps its predecessor's). The LFO's slow phase noise comes on top.
    noteVibDepth_ = 1 + 0.35 * urand();
    // (A slow pad's or the synth strings' short stab speaks at once, as one with the slow attack turned down for it: by the
    // note's own length, 0.2 s wholly a stab, from 0.8 s as the patch is. PJ_PAD_STAB=0: always the patch's.)
    static const double kStab = knob("PJ_PAD_STAB", 1);
    const char* fam = lead_.instrument().family;
    held_ = 1;
    if (kStab > 0 && cued_ && cue_.v[kCueNoteLen] > 0 && SongClock::get().playing && (std::strcmp(fam, "pad") == 0 || std::strcmp(fam, "strings") == 0)) {
      const double u = std::clamp((cue_.v[kCueNoteLen] - 0.2) / 0.6, 0.0, 1.0);
      held_ = 1 - kStab * (1 - u * u * (3 - 2 * u));
    }
    static const double kSpread = knob("PJ_VIBSPREAD", 0.15);
    noteVibRate_ = 1 + kSpread * urand();
    // ... and its own onset, a random path: plain at first, the vibrato
    // coming in after ~0.35 s over ~0.6 s, its depth's curve steeper or
    // gentler each time. Most notes (~90 %) swing at their own rate from the
    // start; now and then (~10 %) one starts slower (55-80 % of it) and
    // speeds up.
    // (the wheel's law of coming in, src/vibwheel.h; the director's delay in place of the
    // 0.35 s where its cue gives one)
    noteBloom_.draw(rng_, vibFrom_ > 0 ? vibFrom_ : 0.35, 0.6, vibFrom_ > 0);
  }
  gate_ = on;
  blowing_ = on;
}

// The note's vibrato by what it is in the harmony (the file's onset of it nearest to now).
void LeadPlayer::settle(int midi) {
  if (settled_.empty() || !SongClock::get().playing) return;
  const double now = SongClock::get().now;
  auto it = std::lower_bound(settled_.begin(), settled_.end(), now - 0.1, [](const SettledNote& a, double v) { return a.t < v; });
  const SettledNote* best = nullptr;
  for (; it != settled_.end() && it->t < now + 0.1; ++it)
    if (it->key == midi && (!best || std::fabs(it->t - now) < std::fabs(best->t - now))) best = &*it;
  if (!best || best->vib == 0) return;
  if (best->vib == 2) noteVibDepth_ = 0;
  else noteBloom_.from += settledLater_;
}

void LeadPlayer::noteOn(int midi, int velocity) {
  if (!info(midi)) {
    portaFrom_ = -1;
    return;
  }
  // Deduplicate midi in stack_ before pushing so repeated note-ons never overflow the 128-key LIFO stack (PJ_SYNTH_STACK=1).
  static const bool kDedup = knob("PJ_SYNTH_STACK", 1) > 0;
  if (kDedup) {
    int w = 0;
    for (int r = 0; r < stackTop_; ++r)
      if (stack_[r] != midi) stack_[w++] = stack_[r];
    stackTop_ = w;
  } else if (stackTop_ >= 128) {
    std::copy(stack_ + 1, stack_ + 128, stack_);
    stackTop_ = 127;
  }
  stack_[stackTop_++] = midi;
  const bool legato = note_ >= 0 && gate_ && (stackTop_ > 1 || hold_);
  const Articulation art = articulate(midi, velocity, legato);
  takeHoleGlide();
  const int was = note_;
  note_ = midi;
  fallAt_ = -1, fallOwn_ = false, fallRoll_ = 0;
  // Legato: the envelopes go on (a slur), or start again from where they are
  // (tongued legato: a harder key re-triggers); a glide slides the CV.
  // (The pads have no portamento: a glide gesture is a plain slur there.)
  const bool pad = std::strcmp(lead_.instrument().family, "pad") == 0 || std::strcmp(lead_.instrument().family, "fx") == 0;
  const bool slide = lead_.patch().accent > 0 && legato;
  const bool acidOnlyOverlap = lead_.patch().accent >= 2.0;
  glideTau_ = acidOnlyOverlap          ? (slide ? lead_.patch().glide : 0)
              : art == kArtGlide && !pad ? std::max(0.02, glideDur_ / 2.5)
              : (art == kArtSlur || slide) ? lead_.patch().glide : 0;
  if (portaFrom_ >= 0 && !pad) {  // (the file's portamento: the CV from the last key, its lag by the interval)
    // (The voice that last played the source key glides on from where its pitch is, a glide not yet arrived too: the glide's
    // capacitor holds its voltage. PJ_PORTA_HOLD=0: always from the key itself, a jump, as before 2026-12-30.)
    static const bool kHold = knob("PJ_PORTA_HOLD", 1) > 0;
    double semis = std::abs(midi - portaFrom_);
    if (kHold && was == portaFrom_) semis = std::fabs(midi + 2 * roll_ - cv_);
    else cv_ = portaFrom_ + keyCents(portaFrom_) / 100 + 2 * roll_;
    const double dur = semis / 12.0 * portaRate_;
    glideTau_ = std::max(0.002, dur / 2.5);
  }
  portaFrom_ = -1;
  if (art == kArtSlur || art == kArtGlide || slide) {
    if (slide) velAmt_ = velocity / 127.0;
    gate(true, false);
  } else {
    velAmt_ = velocity / 127.0;
    gate(true, true);
    settle(midi);
  }
}

void LeadPlayer::noteOff(int midi) {
  if (midi < 0 || midi > 127) return;
  int w = 0;
  for (int r = 0; r < stackTop_; ++r)
    if (stack_[r] != midi) stack_[w++] = stack_[r];
  stackTop_ = w;
  if (midi != note_) return;
  if (stackTop_ > 0) {  // back to the last key held: legato
    note_ = stack_[stackTop_ - 1];
    glideTau_ = lead_.patch().glide;
  } else if (!hold_) {
    fallAtRelease();
    gate(false, false);
    released();
  }
}

void LeadPlayer::Env::step(bool g, double a, double d, double s, double r, double dt) {
  a = std::max(a, 1e-6);
  d = std::max(d, 1e-6);
  r = std::max(r, 1e-6);
  if (!g) {
    attack = false;
    v += (1 - std::exp(-dt / r)) * (0 - v);
    return;
  }
  if (attack) {
    v += (1 - std::exp(-dt / a)) * (1.3 - v);
    if (v >= 1) { v = 1; attack = false; }
  } else {
    v += (1 - std::exp(-dt / d)) * (s - v);
  }
}

void LeadPlayer::render(float* out, int n) {
  lead_.reserveSide(n);
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double bdt = m / fs_;
    tick(bdt);
    sinceOnClock_ += bdt;
    stepFall(bdt);
    if (note_ >= 0) {
      // The ensemble's tuning (just intonation): taken at once on a note's
      // first 5 ms (the ensemble sets it a block after the key), then slewed
      // over ~10 ms (a chord re-placed as notes join it), never a jump.
      const double tune = ear_ ? earCents_ : 0;
      if (sinceOnClock_ < 0.005) tuneNow_ = tune;
      else tuneNow_ += (1 - std::exp(-bdt / 0.010)) * (tune - tuneNow_);
      const double target = note_ + (keyCents(note_) + tuneNow_) / 100 + 2 * tailRoll(gate_) + fallBend_;
      if (glideTau_ > 0) cv_ += (1 - std::exp(-bdt / glideTau_)) * (target - cv_);
      else cv_ = target;
    }
    // A note bent up into its pitch arrives straight and only then opens into its vibrato: while the wheel travels (over ~1
    // semitone a second) before the vibrato has begun, the vibrato's clock waits, 0.18 s short of its beginning.
    static const bool kAfterBend = knob("PJ_VIB_AFTER_BEND", 1) > 0;
    vibT_ += bdt;
    bendSlow_ += (1 - std::exp(-bdt / 0.1)) * (2 * roll_ - bendSlow_);
    if (kAfterBend && vibT_ < noteBloom_.from && std::fabs(2 * roll_ - bendSlow_) > 0.1) vibT_ = std::min(vibT_, std::max(0.0, noteBloom_.from - 0.18));
    // Envelopes: hardness shortens the attack; the release knob sets the release.
    const double hard = std::max(0.3, hardness_);
    const LeadPatch& P = lead_.patch();
    const bool acidAcc = P.accent >= 2.0 && velAmt_ >= 99.5 / 127.0;
    // (PJ_303_ACCENT_SNAP=1, OrchestraReview Electric #6: on synth-bass-2, strong accents >= v105
    // shorten filter decay and nudge resonance up for acid-303 squelch snap; 0 restores flat decay/res.)
    static const bool kAccSnap = knob("PJ_303_ACCENT_SNAP", 1) > 0;
    const bool bassAcc = kAccSnap && P.accent >= 1.0 && P.accent < 2.0 && velAmt_ >= 104.5 / 127.0;
    // (a file's attack and release times, CC 73 and 72: x ctlAtk_, x ctlRel_)
    const double dec = ctlDec_ == 1 ? 1.0 : std::sqrt(ctlDec_);  // (CC 75)
    const auto speak = [this](double a, double fast) { return held_ < 1 && a > fast ? fast * std::pow(a / fast, std::max(held_, 0.0)) : a; };
    // (a lead's own fall is played, the note still sounding: 6 dB down by its end, then the patch's release. Let go at once, it was
    // 6 dB down after a semitone and the rest was lost in the room's ring of the held note)
    const double goes = fallOwn_ && fallAt_ >= 0 && fallAt_ < fallSecs_ ? 1.5 * fallSecs_ : 0.01;
    amp_.step(gate_, speak(P.ampA, 0.012) / hard * ctlAtk_ * capAmp_, P.ampD * dec * capAmp_, P.ampS, std::max(goes, 5 * release_ * P.relMul * ctlRel_ * capAmp_), bdt);
    flt_.step(gate_, speak(P.fltA, 0.02) / hard * ctlAtk_ * capFlt_, (acidAcc ? P.fltD * 0.5 : bassAcc ? P.fltD * 0.70 : P.fltD) * ctlDec_ * capFlt_, P.fltS, std::max(0.01, 5 * release_ * P.relMul * ctlRel_ * capFlt_), bdt);
    // Vibrato: the voice's own LFO on the CV (in the circuit). None at the
    // attack; after the note's delay it comes in along the note's own path:
    // the depth rising (a smoothstep to a random power), the rate usually
    // steady, sometimes rising from slower (over 1.5x the depth's fade).
    const double dyn = std::clamp(dyn_ + breathCtl_, 0.0, 1.0);
    Lead::Controls c;
    c.note = cv_;
    if (P.pitchEnv != 0)  // a drum: the skin's pitch falls from the strike
      c.note += P.pitchEnv * (0.4 + 0.6 * velAmt_) * std::exp(-sinceOnClock_ / P.pitchTau);
    {
      // Live mod wheel (CC 1) engages vibrato immediately without waiting for noteBloom_ or being
      // zeroed by settled_ root/fifth suppression (PJ_SYNTH_MODWHEEL=1; 0: wheel gated by noteBloom_).
      static const bool kModWheel = knob("PJ_SYNTH_MODWHEEL", 1) > 0;
      // (the vibrato grows with the volume line and calms with it, a hand's; not the wheel's own: PJ_LINE_VIB)
      static const double kLineVib = knob("PJ_LINE_VIB", 1);
      lineVib_ += (1 - std::exp(-bdt / 0.15)) * ((SongClock::get().playing ? kLineVib * std::clamp(breathCtl_, -0.6, 0.6) : 0.0) - lineVib_);
      // (through a string machine's ensemble no vibrato of each key's own, beating with the ensemble's 6 Hz: the player's wish for
      // it deepens the ensemble's fast sweep, to 1.3 times; the wheel stays the pitch's. PJ_ENS_VIB=0: each key's own, as before)
      static const bool kEnsVib = knob("PJ_ENS_VIB", 1) > 0;
      const bool ens = kEnsVib && lead_.patch().ensemble > 0;
      if (ens) c.ensDepth = 1 + 0.3 * std::clamp(20 * vibDepth_ * (1 + 1.5 * lineVib_), 0.0, 1.0);
      const double autoVib = ens ? 0.0 : vibDepth_ * noteVibDepth_ * noteBloom_.envAt(vibT_) * std::clamp(1 + 1.5 * lineVib_, 0.3, 1.8);
      c.vibDepth = kModWheel ? 2 * vibOut() * std::max(autoVib, wheelVib())
                             : 2 * vibOut() * vibOrWheel() * noteVibDepth_ * noteBloom_.envAt(vibT_);
      c.vibRate = vibRate_ * noteVibRate_ * noteBloom_.quickAt(vibT_) * (1 + 0.1 * lineVib_);
    }
    double lineGain = 1;
    // The filter, on two knobs of its own (the dynamics knob is the level
    // only):
    //   - cutoff (K2, CC71): from 2 octaves under the note to 5 over it (to
    //     ~19 kHz), an octave over at the knob's rest (brightness 1); half
    //     keyboard tracking; the envelope opens it up to two octaves more
    //     at a full-velocity key (~ velocity^2, rising over 6 ms: PJ_FLTENV);
    //   - resonance (K3, CC72): from none to the edge of self-oscillation
    //     (1.0; a little past it at the end: it sings), the knob's travel
    //     weighted towards the narrow end.
    {
      const double x = std::clamp((brightness_ - 0.3) / 2.2, 0.0, 1.0), x0 = (1 - 0.3) / 2.2;
      const double knobSemis = x < x0 ? -24 + 42 * x / x0 : 18 + 42 * (x - x0) / (1 - x0);
      // Each key its own formant: a fixed offset of the cutoff per key (a
      // hash of the key: the same key always the same, neighbours unlike),
      // within +-12 semitones x the spread knob; taken at the attack, slid
      // (~15 ms) on a slur or glide.
      if (note_ >= 0) {
        const double target = 12 * formantSpread_ * keyFormant(note_);
        if (sinceOnClock_ < 0.005) formantNow_ = target;
        else formantNow_ += (1 - std::exp(-bdt / 0.015)) * (target - formantNow_);
      }
      // (a file's volume line, as the breath: the filter opening with it, a swell not a fader's; PJ_LINE_SYNTHCUT
      // semitones a unit of the line, 10: +-4 over its usual +-0.4)
      static const double kLineCut = knob("PJ_LINE_SYNTHCUT", 10);
      // (the leads', a soloist's, further: PJ_LINE_LEADCUT; the loudness it adds past the 10 given back)
      static const double kLeadCut = knob("PJ_LINE_LEADCUT", 22);
      const bool lead = std::strcmp(lead_.instrument().family, "lead") == 0, playing = SongClock::get().playing;
      const double reach = lead ? kLeadCut : kLineCut;
      double lineCut = playing ? reach * breathCtl_ : 0.0, past = playing ? (reach - 10) * breathCtl_ : 0.0;
      // A file's own ride (CC 11): the breath's share of it stops 8 dB under the usual; the filter goes on down with the
      // whole of it, 0.45 semitones a dB to -14 (0.8 up), as a swell pedal's player would turn the cutoff (PJ_RIDE_CUT).
      static const double kRideCut = knob("PJ_RIDE_CUT", 1), kSupport = knob("PJ_LINE_SUPPORT", 0.6);
      if (rideOn_ && playing && kRideCut > 0) {
        if (!rideHas_) rideA_ = rideB_ = rideTo_, rideHas_ = true;
        const double k = 1 - std::exp(-2 * bdt / 0.05);
        rideA_ += k * (rideTo_ - rideA_);
        rideB_ += k * (rideA_ - rideB_);
        const double b = std::clamp(rideB_ / 20, -0.4, 0.3);
        const double had = reach * (b < 0 ? kSupport * b : b);  // (never less than the breath's own share)
        const double more = kRideCut * ((rideB_ < 0 ? std::min(had, std::max(-14.0, 0.45 * rideB_)) : std::max(had, 0.8 * rideB_)) - had);
        lineCut += more;
        past += 2 * more;  // (the pads and strings lose 0.3 dB a semitone down there, the brass and the saw 0.1)
      }
      // The filter closing over the later part of a phrase's long last note, the colour going before the level (PJ_LINE_ENDCUT
      // semitones, a smoothstep over its last 60 %); opened again by the next note in ~20 ms.
      static const double kEndCut = knob("PJ_LINE_ENDCUT", 6);
      double end = 0;
      if (lead && playing && cued_ && cue_.v[kCuePhraseEnd] > 0.5f && cue_.v[kCueOwnLen] > 0.5f) {
        const double u = std::clamp((sinceOnClock_ / cue_.v[kCueOwnLen] - 0.4) / 0.6, 0.0, 1.0);
        end = -kEndCut * u * u * (3 - 2 * u);
      }
      endCut_ += (1 - std::exp(-bdt / 0.02)) * (end - endCut_);
      lineCut += endCut_;
      lineGain = fastPow(10.0, -0.1 * past / 20);  // (0.1 dB a semitone: the leads then within 1 dB of the 10 a unit)
      // (the held synths wider with the line, as the filter opens: PJ_LINE_SYNTHWIDTH; not the leads, one voice in the middle)
      static const double kWidth = knob("PJ_LINE_SYNTHWIDTH", 1);
      c.width = playing && !lead ? kWidth * std::clamp(breathCtl_ / 0.4, -1.0, 1.0) : 0.0;
      static const double kLineDrive = knob("PJ_LINE_DRIVE", 1);
      c.blow = playing && lead ? kLineDrive * std::clamp(breathCtl_ / 0.4, -1.4, 1.4) : 0.0;
      static const double kVelCut = knob("PJ_CALLIOPE_VEL", 1);
      const double velCutScale = P.velShape > 0 ? kVelCut : 1.0;  // PJ_CALLIOPE_VEL applies only to calliope
      static const bool kVelBal = knob("PJ_SYNTH_VELBAL", 1) > 0;
      static const double kTap = std::clamp(knob("PJ_LADDER_TAP", 1), 0.0, 1.0);
      // (each patch's own slope; PJ_SYNTH_VELCUT=0: 22 semitones for all of them, as before 2026-12-31)
      static const bool kOwnCut = knob("PJ_SYNTH_VELCUT", 1) > 0;
      const double velCut = kVelBal && P.velBal && !kOwnCut ? 22.0 : P.velCut;
      static const bool kSynthMute = knob("PJ_SYNTH_MUTE", 1) > 0;
      const double muteCut = kSynthMute ? -8.0 * mute_ : 0.0;
      c.cutoff = 69 + 0.5 * (cv_ - 69) + knobSemis + formantNow_ + P.cutoff + velCutScale * velCut * (velAmt_ - 0.6) +
                 kFltEnv_ * P.fltEnv * trimEnv_ * flt_.v * velAmt_ * velAmt_ + trimCut_ - 7 * kTap * P.tap + ctlCut_ + lineCut + muteCut + fallCut_;
      if (P.syncEnv > 0) c.sync = P.syncEnv * (0.3 + 0.7 * velAmt_) * flt_.v + P.syncBend * (SongClock::get().playing ? breathCtl_ : 0.0);
      if (P.accent > 0 && velAmt_ >= 99.5 / 127.0) c.cutoff += (P.accent >= 2.0 ? 16.0 : 8.0) * flt_.v;
      // The resonance: the knob, and the key's speed: a fast key rings more
      // (the knob's reading moved by up to +-0.2 around a mezzo key).
      c.res = resonance(air_ + ctlRes_ + 0.4 * (velAmt_ - 0.5) + (acidAcc ? 0.10 : bassAcc ? 0.08 : 0.0)) * P.resScale + trimRes_;
      if (P.diode > 0 || P.accent >= 2.0) c.res = std::min(c.res, 0.96);
    }
    // (The drum synths (GM 118, 119; the MIDI player's toms and snares): the
    // key's speed sets the level as a struck drum's does, ~velocity^1.6, the
    // General MIDI curve's ~30 dB from 16 to 127 (tools/velcurve.py); GM 39/40/81/82
    // under PJ_SYNTH_VELBAL=1 keep ~10-12 dB of VCA span with wider velCut; the
    // other leads keep a synth's gentle velocity, +-20 %.)
    static const bool kVelBal = knob("PJ_SYNTH_VELBAL", 1) > 0;
    const bool drum = std::strcmp(lead_.instrument().family, "tom") == 0 || std::strcmp(lead_.instrument().family, "drum") == 0;
    const double vca = drum ? fastPow(std::max(velAmt_, 0.01), 1.6)
                     : (kVelBal && P.velBal) ? 0.28 + 0.72 * velAmt_
                                             : 0.6 + 0.4 * velAmt_;
    static const bool kSynthMute = knob("PJ_SYNTH_MUTE", 1) > 0;
    c.peak = lineGain * (0.4 + 0.6 * dyn) * vca * (kSynthMute ? 1.0 - 0.35 * mute_ : 1.0);
    if (P.accent > 0 && velAmt_ >= 99.5 / 127.0) c.peak *= P.accent >= 2.0 ? 1.55 : 1.45;
    if (fallDb_ != 0) c.peak *= fastPow(10.0, fallDb_ / 20);
    c.level = amp_.v * c.peak;
    fltPeak_ = std::max(fltPeak_, flt_.v);
    c.fltOpen = fltPeak_;  // (as far as this note's filter has opened: the phaser stays in as it settles)
    {
      // Singers: the brightness knob is the vowel, u (0.3) o a (rest, 1.0) e i
      // (2.5); PJ_VOWEL (0..4) fixes it; the air knob is their breath.
      // Under PJ_PAD_CHOIR_OPEN=1 (OrchestraReview Voices #7), pad-choir defaults to a
      // clearer open choral [a] (vowel 2.35, less breathy) distinct from Voice Oohs.
      static const double kVowel = knob("PJ_VOWEL", -1);
      static const bool kPadOpen = knob("PJ_PAD_CHOIR_OPEN", 1) > 0;
      const double b = std::clamp(brightness_, 0.3, 2.5);
      const double baseV = b <= 1 ? 2 * (b - 0.3) / 0.7 : 2 + 2 * (b - 1) / 1.5;
      c.vowel = kVowel >= 0 ? kVowel : (kPadOpen && P.singers > 0 ? std::clamp(baseV + 0.35, 0.0, 4.0) : baseV);
      c.breath = std::clamp(kPadOpen && P.singers > 0 ? 0.65 * air_ : air_, 0.0, 1.0);
    }
    if (!ride_.points.empty() && (probing_ || SongClock::get().playing)) {
      const RideKnobs k = probing_ ? ride_.points[0].k : ride_.at(SongClock::get().now);
      c.cutoff += k.cutoff;
      c.res = std::clamp(c.res + k.res, 0.0, 0.92);
      c.detune = k.detune;
      static const double kRideWidth = knob("PJ_LINE_SYNTHWIDTH", 1);
      if (std::strcmp(lead_.instrument().family, "lead") != 0) c.width = std::clamp(c.width + 2 * kRideWidth * (k.detune - 1), -1.0, 1.5);
      c.drive = k.drive;
      c.level *= fastPow(10.0, k.gainDb / 20);
      c.peak *= fastPow(10.0, k.gainDb / 20);
    }
    {
      // The LFOs' reach at the attack: the key's speed squared, gone in ~0.12 s (a hundredth: not at all).
      static const double kAttack = knob("PJ_OSC_ATTACK", 1.5);
      static const double kTau = knobFrom("PJ_OSC_ATTACKTAU", 0.12, 0.0, true, "an oscillator attack time constant (s)");
      const double a = kAttack * velAmt_ * velAmt_ * std::exp(-sinceOnClock_ / std::max(kTau, 1e-3));
      c.attack = a > 0.01 ? a : 0;
    }
    c.shaped = shaped_;
    c.shape = shape_;
    c.strike = strike_;
    c.gate = gate_;
    c.vel = velAmt_;
    lead_.setControls(c);
    lead_.process(out + i, m);
  }
}

}  // namespace pajupilli
