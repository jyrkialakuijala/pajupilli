#include "sonplan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "drumkit.h"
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
  auto none = [&](const std::string& why) {
    if (said) *said = "the son's lanes: none, " + why;
    return std::vector<SonMove>();
  };
  if (!std::isfinite(barBeats) || std::fabs(barBeats - 4) > 1e-6) return none("not in four");
  if (!std::isfinite(depth) || depth < 0) return none("invalid depth");
  if (notes.size() < 64) return none("under 64 notes");
  double lastBeat = 0;  // (the last one's, in whatever order they come)
  for (const SonNote& x : notes) {
    if (!std::isfinite(x.beat) || !(x.beat > -kMaxPlanBeats && x.beat < kMaxPlanBeats)) {
      char b[160];
      std::snprintf(b, sizeof b, "key %d at %.0f s stands on beat %.0f: outside +-%.0f, a length no song has", x.key, x.t, x.beat, double(kMaxPlanBeats));
      return none(b);
    }
    if (!std::isfinite(x.len) || !(x.len > 0)) return none("non-positive or non-finite beat length");
    lastBeat = std::max(lastBeat, x.beat);
  }
  auto grid = [](double b) { return std::round(b * 2) / 2; };  // (the eighths)
  auto eighth = [&](double b) { return ((int(std::lround(grid(b) * 2)) % 8) + 8) % 8; };  // (a pickup lies before 0)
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
  if (moved < 2) {
    std::string why = "fewer than two of the hands stand on the grid:";
    bool any = false;
    for (int r = 1; r < kRoles; ++r)
      if (n[r] > 0) {
        char b[120];
        if (n[r] < 16) std::snprintf(b, sizeof b, " %s too few strokes (%d of 16),", kName[r], n[r]);
        else std::snprintf(b, sizeof b, " %s %s (%d %% of its strokes there),", kName[r], rigid[r] ? "does" : "played already", 100 * on[r] / n[r]);
        why += b;
        any = true;
      }
    if (any) why.pop_back();
    else why += " none plays";
    return none(why);
  }
  // The band's level, by the bar: driving into a rise (less behind, the bass further ahead), laid back after it.
  const int bars = int(lastBeat / 4) + 2;
  std::vector<double> sum(bars, 0.0), relax(bars, 0.0);
  for (const SonNote& x : notes) {
    const double v = std::clamp(double(x.velocity), 0.0, 127.0);
    sum[size_t(std::max(0.0, x.beat) / 4)] += v * v / 16129.0;
  }
  for (int b = 0; b < bars; ++b) {
    // (steady within a phrase of four bars, changing between phrases)
    const int p = b / 4 * 4;
    double past = 1e-9, next = 1e-9;
    for (int k = 1; k <= 4; ++k) past += p - k >= 0 ? sum[size_t(p - k)] : 0;
    // (a last phrase cut short: by the bars it has, not read as the band dropping)
    const int have = std::clamp(int(lastBeat / 4) + 1 - p, 1, 4);
    for (int k = 0; k < 4; ++k) next += p + k < bars ? sum[size_t(p + k)] * 4 / have : 0;
    relax[size_t(b)] = p == 0 ? 0 : std::clamp(-std::log2(next / past), -1.0, 1.0);
  }
  for (int b = bars - 1; b > 0; --b) relax[size_t(b)] = 0.5 * (relax[size_t(b)] + relax[size_t(b - 1)]);  // (over a bar, not a jump)
  // The bass: its own mean place on the anticipations (the and of 2, 4 and what follows) and on the rest, by the notes
  // within 35 ms of an eighth: a triplet's or a sixteenth's distance from it is its figure, not the player's time (until 2026-12-20
  // a bass in triplets was read as 80 ms late and pulled ahead by as much as the lane's bound let it).
  std::vector<double> ant, rest;
  auto anticipates = [](int e) { return e == 3 || e >= 5; };
  for (const SonNote& x : notes)
    if (const double ms = (x.beat - grid(x.beat)) * x.len * 1000; x.bass && std::fabs(ms) <= 35) (anticipates(eighth(x.beat)) ? ant : rest).push_back(ms);
  const double antMs = ant.size() < 4 ? 0 : median(ant), restMs = rest.size() < 4 ? 0 : median(rest);
  // Each hand wanders a little, slowly (an AR(1), 2 ms), by its own strokes alone.
  std::vector<Rng> rngs;
  for (int r = 0; r <= kRoles; ++r) rngs.emplace_back(streamSeed(Stream::kSonHand, unsigned(r)));
  double wander[kRoles + 1] = {}, heft[kRoles + 1] = {};
  auto step = [&](int r, double sd) {
    Rng& rng = rngs[size_t(r)];
    wander[r] = 0.85 * wander[r] + std::sqrt(1 - 0.85 * 0.85) * sd * 1.73 * rng.sym();
    heft[r] = 0.6 * heft[r] + 0.8 * 0.05 * 1.73 * rng.sym();
  };
  std::vector<SonMove> out(notes.size());
  double shown[2] = {};
  int count[2] = {};
  const double depthCap = std::min(depth, 4.0);
  for (size_t i = 0; i < notes.size(); ++i) {
    const SonNote& x = notes[i];
    const double most = 0.055 * x.len * 1000 * std::max(1.0, depthCap), re = relax[size_t(std::max(0.0, x.beat) / 4)];
    const double tempo = std::clamp(x.len / 0.36, 0.6, 1.6);  // (the lanes as shares of the beat, within reason)
    const int e = eighth(x.beat);
    if (x.bass) {
      step(kRoles, 1.5);
      // (the owner: 3 ms less than -9 and -3; noteAhead has the string let go some 10 ms early besides. PJ_SON_BASS scales it.)
      static const double kBass = knob("PJ_SON_BASS", 1);
      const double to = anticipates(e) ? -6.0 * kBass : 0.0;
      // (a bass already earlier than its lane keeps its player's time: the lane never holds it back)
      const double lane = depthCap * tempo * to * (1 - 0.35 * re) - std::min(1.0, depthCap) * (anticipates(e) ? antMs : restMs);
      const double ms = lane > 0 ? 0.0 : lane + depthCap * wander[kRoles];
      out[i].dt = std::clamp(ms, -1.6 * most, 1.6 * most) / 1000;
      shown[0] += out[i].dt * 1000;
      ++count[0];
    } else if (x.drum) {
      const Role r = roleOf(x.key);
      if (!rigid[r]) continue;
      step(r, r == kClaves ? 0.8 : 2.0);
      const Lane l = laneOf(r, e);
      const double ms = depthCap * (tempo * l.ms * (l.ms > 0 ? 1 + 0.35 * re : 1 - 0.35 * re) + wander[r]);
      out[i].dt = std::clamp(ms, -most, most) / 1000;
      const double d = std::min(1.0, depthCap);
      out[i].weight = r == kBell ? 1 : std::max(0.0, 1 + d * (l.weight * (1 + heft[r]) - 1));  // (the cowbell's player has its own)
      shown[1] += out[i].dt * 1000;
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
      if (n[r] > 0 && !rigid[r]) { *said += std::string(" ") + kName[r] + (n[r] < 16 ? " (" + std::to_string(n[r]) + " strokes: too few)," : ","); any = true; }
    if (n[kNone] > 0) *said += " the other drums (" + std::to_string(n[kNone]) + " strokes),", any = true;
    if (any) said->pop_back();
    else *said += " none";
  }
  return out;
}

double sambaPlace(int sixteenth) {
  static const double kPlace[4] = {0, 0.03, -0.025, -0.035};
  return kPlace[sixteenth & 3];
}

namespace {

// All but written alike: the three commonest velocities cover 80 % of the strokes.
bool writtenAlike(const std::map<int, int>& count) {
  std::vector<int> c;
  int all = 0, top = 0;
  for (const auto& [v, k] : count) { c.push_back(k); all += k; }
  std::sort(c.rbegin(), c.rend());
  for (size_t i = 0; i < c.size() && i < 3; ++i) top += c[i];
  return top >= 0.8 * all;
}

}  // namespace

std::vector<SonMove> planSamba(const std::vector<SonNote>& notes, double depth, std::string* said) {
  // (a part: a drum's key, the bass, a comping channel. How deep: 0 not moved)
  auto partOf = [](const SonNote& x) { return x.drum ? x.key : x.bass ? 128 : x.comp >= 0 ? 129 + x.comp : -1; };
  auto deep = [](int part) {
    if (part >= 128) return 0.6;
    const bool low = part == 35 || part == 36 || part == 41 || part == 43 || part == 86 || part == 87, crash = part == 49 || part == 52 || part == 55 || part == 57;
    return low || crash ? 0.0 : 1.0;
  };
  auto shaken = [](int part) { return part == 42 || part == 44 || part == 69 || part == 70 || part == 82; };
  struct Seen { int n = 0, on = 0, off = 0; std::map<int, int> vel; };
  std::map<int, Seen> parts;
  for (const SonNote& x : notes) {
    if (!std::isfinite(x.beat) || !(std::fabs(x.beat) < kMaxPlanBeats) || !std::isfinite(x.len) || !(x.len > 0)) return {};
    const int p = partOf(x);
    if (p < 0) continue;
    Seen& s = parts[p];
    const double q = std::round(x.beat * 4);
    ++s.n;
    ++s.vel[x.velocity];
    if (std::fabs(x.beat - q / 4) * x.len < 0.009) ++s.on, s.off += int(q - 4 * std::floor(q / 4)) & 1;
  }
  std::map<int, double> own;  // (a moving part: how much of the weights is wanted)
  int hands = 0;
  for (const auto& [p, s] : parts)
    if (s.n >= 16 && s.on >= 0.85 * s.n && deep(p) > 0) {
      own[p] = writtenAlike(s.vel) ? 1.0 : 0.4;
      hands += p < 128 && s.off >= 8;
    }
  if (hands == 0) return {};  // (nobody plays sixteenths)
  std::vector<SonMove> out(notes.size());
  int moved = 0;
  for (size_t i = 0; i < notes.size(); ++i) {
    const SonNote& x = notes[i];
    const int p = partOf(x);
    const auto o = own.find(p);
    if (o == own.end()) continue;
    const double q = std::round(x.beat * 4);
    if (std::fabs(x.beat - q / 4) * x.len >= 0.009) continue;
    const int six = int(q - 4 * std::floor(q / 4));
    if (p == 128 && !(six & 1)) continue;
    out[i].dt = depth * deep(p) * sambaPlace(six) * x.len;
    if (shaken(p) && (six == 1 || six == 2)) out[i].weight = 1 - 0.25 * o->second * std::min(1.0, 2 * depth);
    moved += out[i].dt != 0;
  }
  if (said) {
    char b[160];
    std::snprintf(b, sizeof b, "the samba's sixteenths, %.0f %%: %d notes of %d parts", 100 * depth, moved, int(own.size()));
    *said = b;
  }
  return out;
}

std::vector<CongaAccent> planHandAccents(const std::vector<CongaStroke>& strokes, double barBeats, double depth, std::string* said) {
  if (strokes.size() < 32 || std::fabs(barBeats - 4) > 1e-6) return {};
  std::map<int, int> vel;
  std::map<long, int> bars;  // (a bar with congas: 1; with the closed stroke on 2: 3)
  int on = 0;
  auto inBar = [](double b) { return b - 4 * std::floor(b / 4); };
  auto near = [](double b, double x) { return std::fabs(b - x) < 0.04; };
  for (const CongaStroke& s : strokes) {
    if (!std::isfinite(s.beat) || !(std::fabs(s.beat) < kMaxPlanBeats) || !(s.bpm > 0)) return {};
    ++vel[s.velocity];
    on += std::fabs(s.beat * 4 - std::round(s.beat * 4)) < 0.08;
    if (s.key >= 62) bars[long(std::floor(s.beat / 4 + 0.01))] |= s.key == 62 && near(inBar(s.beat), 1) ? 3 : 1;
  }
  if (on < 0.85 * strokes.size()) return {};
  const bool alike = writtenAlike(vel);
  const double own = depth * (alike ? 1.0 : 0.4);
  int with = 0;
  for (const auto& [b, w] : bars) with += w == 3;
  const bool tumbao = !bars.empty() && 2 * with >= int(bars.size());
  std::vector<CongaAccent> out;
  int slaps = 0;
  for (const CongaStroke& s : strokes) {
    const double b = inBar(s.beat), quiet = std::clamp((s.bpm - 60) / 40, 0.4, 1.0);  // (a ballad's slap: less over the rest)
    double by = 0;
    int slap = alike && s.key >= 62 ? -1 : 0;
    if (s.key == 62) {
      if (tumbao && near(b, 1)) by = 12 * quiet, slap = alike;
      else if (tumbao) by = -10;
    } else if (s.key == 63 || s.key == 64) {
      by = near(b, 3) ? 4 : near(b, 3.5) ? 6 : -2;
    } else {
      by = s.key == 60 && (near(b, 0) || near(b, 2)) ? 6 : s.key == 61 && near(b, 3) ? 4 : -4;
    }
    slaps += slap > 0;
    out.push_back({std::clamp(int(std::lround(s.velocity + own * by)), 1, 127), slap});
  }
  if (said) {
    char b[160];
    std::snprintf(b, sizeof b, "the congas and bongos, %s: %d strokes leaned by their place in the bar, %d slaps on 2", alike ? "all written alike" : "their own accents kept", int(out.size()), slaps);
    *said = b;
  }
  return out;
}

}  // namespace pajupilli
