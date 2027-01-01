#include "kicklength.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "kick.h"
#include "knob.h"
#include "membrane.h"
#include "songclock.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
struct Plan {
  const char* inst = nullptr;
  double beats = 0, bpm = 120;
};
Plan& plan() {
  static Plan p;
  return p;
}
// The slowest low mode's loss of an acoustic kick as the piece has it (its kind, its towel), nepers a second.
double kickAlpha(const char* name) {
  const KickSpec s = kickSpec(name);
  double a = 1e9;
  for (const HeadSpec* h : {&s.batter, &s.reso}) {
    HeadSpec hs = *h;
    hs.top = 300;
    Membrane m(48000, hs);
    for (int k = 0; k < m.modes(); ++k)
      if (m.frequency(k) < 150) a = std::min(a, m.loss(k));
  }
  return a < 1e8 ? a : 10;
}
}  // namespace

// The drum's ring: the time its slowest low mode takes to fall 30 dB (3.45 nepers).
static double ringOf(const char* inst, int key) {
  if (std::strcmp(inst, "analog-kit") == 0) return (key == 35 ? 1.6 : 0.75) / 2;  // (the bridged-T's T60s: src/drummachine.cc)
  if (std::strcmp(inst, "PJ909") == 0) return (key == 35 ? 0.65 : 0.35) / 2;     // (TR-909 punchier kick T60s)
  if (std::strcmp(inst, "electronic-kit") == 0) return 0.11 * 3.45;               // (its VCA's 0.11 s)
  return 3.45 / kickAlpha(inst);
}

std::string planKickLength(const KickLengthInput& in) {
  Plan& p = plan();
  p = Plan();
  p.bpm = in.bpm;
  static const int kMode = int(knob("PJ_KICK_LEN", 1));
  char b[400];
  if (!in.inst || in.beats.empty()) return "";
  const bool machine = std::strcmp(in.inst, "analog-kit") == 0 || std::strcmp(in.inst, "PJ909") == 0 ||
                       std::strcmp(in.inst, "electronic-kit") == 0;
  const bool open = !machine && std::strncmp(in.inst, "jazz-kick", 9) == 0;
  auto no = [&](const char* why) {
    std::snprintf(b, sizeof b, "  (the kick let ring, %s: %s)\n", in.inst, why);
    return std::string(b);
  };
  if (kMode <= 0) return no("PJ_KICK_LEN 0");
  if (std::strcmp(in.inst, "concert-bass-drum") == 0) return no("the orchestra's bass drum");
  if (in.classical || in.brushes || in.ballad) return no(in.classical ? "an orchestra" : in.brushes ? "brushes" : "a ballad");
  if (open && (in.jazz || kMode < 2)) return no(in.jazz ? "a jazz piece's kick, open whatever PJ_KICK_LEN says" : "an open kick, not the studio's");
  if (in.played && kMode < 2) return no(in.played);
  if (in.keys.size() != in.beats.size()) return no("the strokes' keys and beats differ in number");
  // The strokes, a doubled one (35 with 36, a flam) once.
  std::vector<double> on;
  int k35 = 0;
  for (size_t i = 0; i < in.beats.size(); ++i) {
    k35 += in.keys[i] == 35;
    if (on.empty() || in.beats[i] - on.back() > 0.06) on.push_back(in.beats[i]);
  }
  const double span = on.size() > 1 ? on.back() - on.front() : 1;
  if (on.size() < 16 || on.size() / std::max(1.0, span) < 0.4) return no("no groove");
  // The grid: triplets where the strokes off the beat lie on thirds of it and not on quarters.
  int on16 = 0, on3 = 0;
  for (double x : on) {
    const double f = x - std::floor(x);
    if (f < 0.04 || f > 0.96) continue;
    on16 += std::fabs(f * 4 - std::round(f * 4)) < 0.16;
    on3 += std::fabs(f * 3 - std::round(f * 3)) < 0.12;
  }
  const bool triplet = on3 > 2 * on16 && on3 >= 4;
  // The shortest common distance (one in ten of them or more), in beats.
  std::vector<double> gaps;
  for (size_t i = 1; i < on.size(); ++i)
    if (on[i] - on[i - 1] < 4) gaps.push_back(on[i] - on[i - 1]);
  if (gaps.empty()) return no("no groove");
  std::sort(gaps.begin(), gaps.end());
  double g = gaps.back();
  for (size_t i = 0; i < gaps.size(); ++i) {
    size_t n = 0;
    for (size_t j = i; j < gaps.size() && gaps[j] < gaps[i] + 0.05; ++j) ++n;
    if (n >= std::max<size_t>(3, gaps.size() / 10)) { g = gaps[i]; break; }
  }
  const double beat = 60 / std::max(20.0, in.bpm);
  const double ring = ringOf(in.inst, 2 * k35 > int(in.keys.size()) ? 35 : 36);
  // (The hand holding the body: the drum as long as the value, whatever its own ring. Without the hold,
  // only where its ring runs into the next stroke, and only shorter than it.)
  static const bool kHolds = knob("PJ_KICK_LEN_HOLD", 1) > 0;
  if (kMode < 2 && !kHolds && ring <= 0.8 * g * beat) {
    std::snprintf(b, sizeof b, "  (the kick let ring, %s: it dies away (%.0f ms to -30 dB) before the next (%.2f beats, %.0f ms))\n",
                  in.inst, 1e3 * ring, g, 1e3 * g * beat);
    return b;
  }
  static const double kForce = knob("PJ_KICK_LEN_BEATS", 0), kMs = knobFrom("PJ_KICK_LEN_MS", 150, 0, true, "a length (ms)") * 1e-3;
  double v = 0;
  const char* name = "";
  if (kForce > 0) {
    v = kForce;
    name = "PJ_KICK_LEN_BEATS";
  } else {
    static const double kStraight[] = {0.25, 0.5, 0.75, 1.0}, kTriplet[] = {1.0 / 3, 2.0 / 3, 1.0};
    static const char* const nStraight[] = {"a sixteenth", "an eighth", "a dotted eighth", "a quarter"};
    static const char* const nTriplet[] = {"a triplet eighth", "a triplet quarter", "a quarter"};
    const double* vs = triplet ? kTriplet : kStraight;
    const int n = triplet ? 3 : 4;
    // The value within the strokes' common distance (and, not held, the ring) nearest PJ_KICK_LEN_MS.
    double best = 1e9;
    for (int i = 0; i < n; ++i) {
      const double sec = vs[i] * beat;
      if (vs[i] > g + 0.02 || sec < 0.06 || (!kHolds && sec >= ring)) continue;
      const double d = std::fabs(std::log(sec / kMs));
      if (d < best) { best = d; v = vs[i]; name = triplet ? nTriplet[i] : nStraight[i]; }
    }
  }
  if (v <= 0) {
    std::snprintf(b, sizeof b, "  (the kick let ring, %s: no note value of 60 ms or more fits %sbefore the next (%.2f beats, %.0f ms))\n",
                  in.inst, kHolds ? "" : "within its ring and ", g, 1e3 * g * beat);
    return b;
  }
  p.inst = in.inst;
  p.beats = v;
  std::snprintf(b, sizeof b, "  the kick damped at %s (%s, %.0f ms at %.0f a minute; its ring %.0f ms to -30 dB, the strokes %.2f beats apart%s)\n",
                name, in.inst, 1e3 * v * beat, in.bpm, 1e3 * ring, g, triplet ? ", a triplet grid" : "");
  return b;
}

double kickLengthNow(const char* inst) {
  const Plan& p = plan();
  if (!p.inst || !inst || std::strcmp(p.inst, inst) != 0) return 0;
  const SongClock& c = SongClock::get();
  const double beat = c.valid && c.beatLen > 0 ? c.beatLen : 60 / std::max(20.0, p.bpm);
  return p.beats * beat;
}

void KickHand::plan(double len, double loss, double rate) {
  alpha = loss, fs = rate, relaxFrom = relax;
  if (len <= 0) { t = -1; relax = 1; return; }
  static const double kFade = knob("PJ_KICK_LEN_FADE", 12) * 1e-3, kDepth = knob("PJ_KICK_LEN_DEPTH", 43);
  static const double kHold = std::clamp(knob("PJ_KICK_LEN_HOLD", 1), 0.0, 1.0), kHz = knob("PJ_KICK_LEN_HOLDHZ", 150);
  hold = kHold;
  holdHz = kHz;
  const double fade = std::clamp(kFade, std::min(0.004, len), std::max(0.004, len / 3));
  to = std::max(1L, long(std::lround(len * fs)));
  from = std::max(0L, to - long(std::lround(fade * fs)));
  t = 0;
  // The top: over the drop the body loses kDepth dB more than its own loss would take,
  // alpha * fade * integral of (x(u) - 1) du = depth in nepers, x(u) = (1 - hold) + (top - (1 - hold)) s(u),
  // s the half cosine (its integral 1/2).
  const double want = kDepth / 8.685889638 / (std::max(1e-3, alpha) * std::max(1.0 / fs, double(to - from) / fs));
  top = std::max(1.0, 2 * (want + hold) + 1 - hold);
}

void KickHand::step(double* x, double* xLow, int n) {
  if (t < 0) { *x = *xLow = 1; return; }
  t += n;
  static const bool kGlide = knob("PJ_KICK_LEN_GLIDE", 1) > 0;
  if (kGlide && hold > 0) {
    const double ease = 0.002 * fs;
    relax = t < ease ? relaxFrom + (1 - relaxFrom) * double(t) / ease : std::exp(-2 * hold * alpha * (double(t) - ease) / fs);
  }
  const double s = t <= from ? 0 : t >= to ? 1 : 0.5 * (1 - std::cos(kPi * double(t - from) / double(to - from)));
  *x = 1 + (top - 1) * s;
  *xLow = (1 - hold) + (top - (1 - hold)) * s;
}

}  // namespace pajupilli
