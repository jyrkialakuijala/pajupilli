#include "sonplan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "knob.h"
#include "rng.h"

namespace pajupilli {
namespace {

// What a drum key does in the band.
enum Role { kNone, kClaves, kStick, kBell, kMaracas, kHat, kGuiro, kHand, kKick, kScraper, kRoles };
const char* const kName[kRoles] = {"", "claves", "side-stick", "cowbell", "maracas", "hi-hat", "guiro", "bongos and congas", "bass drum", "charrasca"};

Role roleOf(int k) {
  if (k == 75) return kClaves;
  if (k == 37) return kStick;
  if (k == 56 || (k >= 88 && k < 120)) return kBell;
  if (k == 69 || k == 70 || k == 82) return kMaracas;
  if (k == 42 || k == 44 || k == 46) return kHat;
  if (k == 73 || k == 74) return kGuiro;
  if (k >= 60 && k <= 64) return kHand;
  if (k == 35 || k == 36) return kKick;
  if (k >= 120 && k < 124) return kScraper;
  return kNone;
}

struct Lane { double ms, weight; };

// Where a role's stroke stands, ms late, and how heavy, by the eighth of the bar (0 .. 7; 6: the ponche).
Lane laneOf(Role r, int e) {
  const bool off = e % 2 == 1;
  switch (r) {
    case kClaves: return {0, 1};
    case kStick: {  // (the quarters: 1, 2, 3, the ponche: no march)
      static const Lane l[4] = {{1, 0.9}, {6, 0.68}, {3, 0.82}, {-2, 1.0}};
      return off ? Lane{4, 0.7} : l[e / 2];
    }
    case kBell: {
      static const Lane l[4] = {{0, 1}, {6, 0.93}, {1, 1}, {3, 0.95}};
      return off ? Lane{5, 0.9} : l[e / 2];
    }
    case kMaracas: return off ? Lane{14, 0.8} : e == 6 ? Lane{8, 0.92} : Lane{10, 0.88};
    case kHat: return off ? Lane{11, 1} : e == 6 ? Lane{2, 1.03} : Lane{5, 0.92};
    case kGuiro: {  // (the long scrape nearer the beat, the two short ones dragging after it)
      if (e % 4 == 0) return {4, 1};
      return off ? Lane{14, 0.86} : Lane{8, 0.92};
    }
    case kHand: return e >= 6 ? Lane{-3, 1.06} : off ? Lane{9, 0.85} : Lane{8, 0.95};
    case kKick: return e == 3 || e >= 6 ? Lane{0, 1} : Lane{8, 0.96};  // (noteAhead has it struck 6 ms early besides)
    case kScraper: return off ? Lane{11, 0.95} : Lane{8, 1};
    default: return {0, 1};
  }
}

double median(std::vector<double> v) {
  if (v.empty()) return 0;
  std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
  return v[v.size() / 2];
}

}  // namespace

std::vector<SonMove> planSon(const std::vector<SonNote>& notes, double barBeats, double depth, std::string* said) {
  if (std::fabs(barBeats - 4) > 1e-6 || notes.size() < 64) return {};
  const double lastBeat = notes.back().beat;
  auto grid = [](double b) { return std::round(b * 2) / 2; };  // (the eighths)
  auto eighth = [&](double b) { return int(std::lround(grid(b) * 2)) % 8; };
  // Who stands on the grid: 85 % of the role's strokes within 9 ms of a sixteenth.
  int n[kRoles] = {}, on[kRoles] = {};
  for (const SonNote& x : notes)
    if (x.drum) {
      const Role r = roleOf(x.key);
      ++n[r];
      on[r] += std::fabs(x.beat - std::round(x.beat * 4) / 4) * x.len < 0.009;
    }
  bool rigid[kRoles] = {};
  int moved = 0;
  for (int r = 1; r < kRoles; ++r) moved += rigid[r] = n[r] >= 16 && on[r] >= 0.85 * n[r];
  if (moved < 2) return {};
  // The band's level, by the bar: driving into a rise (less behind, the bass further ahead), laid back after it.
  const int bars = int(lastBeat / 4) + 2;
  std::vector<double> sum(bars, 0.0), relax(bars, 0.0);
  for (const SonNote& x : notes) sum[size_t(std::max(0.0, x.beat) / 4)] += x.velocity * x.velocity / 16129.0;
  for (int b = 0; b < bars; ++b) {
    // (steady within a phrase of four bars, changing between phrases)
    const int p = b / 4 * 4;
    double past = 1e-9, next = 1e-9;
    for (int k = 1; k <= 4; ++k) past += p - k >= 0 ? sum[size_t(p - k)] : 0;
    for (int k = 0; k < 4; ++k) next += p + k < bars ? sum[size_t(p + k)] : 0;
    relax[size_t(b)] = p == 0 ? 0 : std::clamp(-std::log2(next / past), -1.0, 1.0);
  }
  for (int b = bars - 1; b > 0; --b) relax[size_t(b)] = 0.5 * (relax[size_t(b)] + relax[size_t(b - 1)]);  // (over a bar, not a jump)
  // The bass: its own mean place on the anticipations (the and of 2, 4 and what follows) and on the rest.
  std::vector<double> ant, rest;
  auto anticipates = [](int e) { return e == 3 || e >= 5; };
  for (const SonNote& x : notes)
    if (x.bass) (anticipates(eighth(x.beat)) ? ant : rest).push_back((x.beat - grid(x.beat)) * x.len * 1000);
  const double antMs = median(ant), restMs = median(rest);
  // Each hand wanders a little, slowly (an AR(1), 2 ms).
  Rng rng(20251201u);
  double wander[kRoles + 1] = {}, heft[kRoles + 1] = {};
  auto step = [&](int r, double sd) {
    wander[r] = 0.85 * wander[r] + std::sqrt(1 - 0.85 * 0.85) * sd * 1.73 * rng.sym();
    heft[r] = 0.6 * heft[r] + 0.8 * 0.05 * 1.73 * rng.sym();
  };
  std::vector<SonMove> out(notes.size());
  double shown[2] = {};
  int count[2] = {};
  for (size_t i = 0; i < notes.size(); ++i) {
    const SonNote& x = notes[i];
    const double most = 0.055 * x.len * 1000 * std::max(1.0, depth), re = relax[size_t(std::max(0.0, x.beat) / 4)];
    const double tempo = std::clamp(x.len / 0.36, 0.6, 1.6);  // (the lanes as shares of the beat, within reason)
    const int e = eighth(x.beat);
    if (x.bass) {
      step(kRoles, 1.5);
      // (the owner: 3 ms less than -9 and -3; noteAhead has the string let go some 10 ms early besides. PJ_SON_BASS scales it.)
      static const double kBass = knob("PJ_SON_BASS", 1);
      const double to = anticipates(e) ? -6.0 * kBass : 0.0;
      // (a bass already earlier than its lane keeps its player's time: the lane never holds it back)
      const double lane = depth * tempo * to * (1 - 0.35 * re) - std::min(1.0, depth) * (anticipates(e) ? antMs : restMs);
      const double ms = lane > 0 ? 0.0 : lane + depth * wander[kRoles];
      out[i].dt = std::clamp(ms, -1.6 * most, 1.6 * most) / 1000;
      shown[0] += ms;
      ++count[0];
    } else if (x.drum) {
      const Role r = roleOf(x.key);
      if (!rigid[r]) continue;
      step(r, r == kClaves ? 0.8 : 2.0);
      const Lane l = laneOf(r, e);
      const double ms = depth * (tempo * l.ms * (l.ms > 0 ? 1 + 0.35 * re : 1 - 0.35 * re) + wander[r]);
      out[i].dt = std::clamp(ms, -most, most) / 1000;
      const double d = std::min(1.0, depth);
      out[i].weight = r == kBell ? 1 : 1 + d * (l.weight * (1 + heft[r]) - 1);  // (the cowbell's player has its own)
      shown[1] += ms;
      ++count[1];
    }
  }
  if (said) {
    char b[400];
    std::snprintf(b, sizeof b, "the son's lanes: the bass %+.0f ms (its own %+.0f on the anticipations), %d drum strokes %+.0f ms on average; on the grid and moved:",
                  count[0] ? shown[0] / count[0] : 0.0, antMs, count[1], count[1] ? shown[1] / count[1] : 0.0);
    *said = b;
    for (int r = 1; r < kRoles; ++r)
      if (rigid[r]) *said += std::string(" ") + kName[r] + ",";
    said->back() = ';';
    *said += " kept:";
    bool any = false;
    for (int r = 1; r < kRoles; ++r)
      if (n[r] >= 16 && !rigid[r]) { *said += std::string(" ") + kName[r] + ","; any = true; }
    if (any) said->pop_back();
    else *said += " none";
  }
  return out;
}

}  // namespace pajupilli
