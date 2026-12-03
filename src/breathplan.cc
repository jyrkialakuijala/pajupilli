#include "breathplan.h"

#include <algorithm>
#include <cmath>

namespace pajupilli {

namespace {
constexpr double kLitres = 4.5;   // a vital capacity
constexpr double kInRate = 5.0;   // l/s through the mouth's corners, the throat open
constexpr int kBins = 400;        // of the lungs
constexpr double kGap = 0.12;     // s, the shortest breath in a subdivision
constexpr double kSip = 0.07;     // ... the shortest at all: a sip snatched from a quick note

// The air a tone takes, l/s: ~0.16 at mezzo-forte in the middle, 25 dB of level for ten times; higher
// a little less (a narrower opening at a higher pressure).
double flow(int key, int vel) {
  const double db = 33.3 * std::log10(std::max(1, vel) / 80.0);
  return 0.16 * std::pow(10.0, db / 25) * std::exp2(-0.25 * (key - 67) / 12.0);
}
}  // namespace

double chestPressure(double fill) {
  return fill >= 0.38 ? 3.0 * (fill - 0.38) / 0.62 : -2.0 * (0.38 - fill) / 0.38;
}

AirPlan planTrumpetAir(const std::vector<AirNote>& line, bool played, double flowScale) {
  AirPlan p;
  const int m = int(line.size());
  p.before.resize(m);
  p.fill.assign(m, 0);
  for (const AirNote& x : line) p.off.push_back(x.off);
  if (m == 0) return p;
  std::vector<double> ioi;
  for (int k = 1; k < m; ++k) ioi.push_back(std::max(0.02, line[k].on - line[k - 1].on));
  double md = 0.5;
  if (!ioi.empty()) { std::nth_element(ioi.begin(), ioi.begin() + ioi.size() / 2, ioi.end()); md = ioi[ioi.size() / 2]; }

  std::vector<int> use(m);
  {
    double cum = 0;
    long done = 0;
    for (int k = 0; k < m; ++k) {  // (rounded together: short notes would lose their air)
      const double until = k + 1 < m ? std::min(line[k].off, line[k + 1].on) : line[k].off;
      cum += flowScale * flow(line[k].key, line[k].vel) * std::max(0.0, until - line[k].on) / kLitres * kBins;
      const long now = std::lround(cum);
      use[k] = int(std::min<long>(kBins, now - done));
      done = now;
    }
  }
  // The ways to breathe before note k: how long, what it costs.
  struct Way { double secs, cost; bool nose; };
  std::vector<std::vector<Way>> ways(m);
  for (int k = 0; k < m; ++k) {
    if (k == 0) {
      ways[0].push_back({std::clamp(line[0].quarter, 0.35, 0.8), 0, line[0].vel <= 60});
      continue;
    }
    const AirNote &a = line[k - 1], &b = line[k];
    const double rest = b.on - a.off, dur = std::max(0.02, a.off - a.on), held = b.on - a.on;
    if (a.bound && rest < 0.1) continue;
    if (rest >= 1.5 && b.vel <= 60) ways[k].push_back({std::clamp(0.6 * rest, 0.9, 1.5), -0.2, true});
    double place = 1.1 - 0.8 * a.last - 0.35 * std::clamp(std::log2(held / md), -1.0, 2.0) - 0.04 * std::clamp(std::abs(b.key - a.key) - 2, 0, 7);
    // (a climb goes on through its top on one breath; a step up by a semitone wants its note)
    if (k >= 2 && b.key > a.key && a.key > line[k - 2].key && !a.last) place += 0.4;
    if (b.key - a.key == 1 && !a.last) place += 0.25;
    if (b.key == a.key) place -= 0.15;  // (the tongue parts them anyway)
    for (double sub : {0.25, 1.0 / 3, 0.5, 1.0}) {
      const double secs = sub * b.quarter;
      if (secs < kGap || secs > 0.8) continue;
      const double taken = std::max(0.0, secs - std::max(0.0, rest));  // (from the note before)
      if (taken > std::min(0.55 * dur, dur - 0.09)) continue;
      const double free = std::clamp((rest - 0.05) / 0.25, 0.0, 1.0);  // (a rest is there to breathe in)
      // (thirds are for a line in triplets: a note that begins on one)
      const double odd = sub > 0.3 && sub < 0.4 ? 0.15 : 0.0;
      ways[k].push_back({secs, (1 - free) * std::max(0.1, place) + (played ? 1.8 : 1.2) * taken / dur + odd * (1 - free) - 0.05 * free, false});
    }
    if (rest < 0.1) {  // (quick notes: what can be had of one)
      const double sip = std::min({0.62 * dur, dur - 0.06, 0.2});
      if (sip >= kSip) ways[k].push_back({rest > 0 ? sip + rest : sip, std::max(0.1, place) + 1.2 * sip / dur + 0.35, false});
    }
  }
  // The cheapest way through.
  const double kBig = 1e18;
  std::vector<double> best(kBins + 1, kBig), next(kBins + 1);
  struct From { short fill = -1; short way = -1; };
  std::vector<std::vector<From>> from(m, std::vector<From>(kBins + 1));
  best[int(0.3 * kBins)] = 0;
  auto low = [&](int f, double secs) {  // (the lungs under a quarter: felt, then short)
    const double x = double(f) / kBins;
    return secs * (x < 0.25 ? 0.25 * (0.25 - x) / 0.05 * (0.25 - x) / 0.05 : 0.0) + (x <= 0.02 ? 6 * secs + 1 : 0.0);
  };
  auto high = [&](int f) {
    const double x = double(f) / kBins;
    return 0.15 * std::max(0.0, x - 0.6) + (x > 0.8 ? 60 * (x - 0.8) * (x - 0.8) : 0.0);
  };
  std::vector<std::vector<From>> entry(m, std::vector<From>(kBins + 1));  // (how the fill at note k was come by)
  for (int k = 0; k < m; ++k) {
    std::fill(next.begin(), next.end(), kBig);
    for (int f = 0; f <= kBins; ++f) {
      if (best[f] >= kBig) continue;
      if (k > 0 || ways[0].empty()) {
        if (best[f] < next[f]) { next[f] = best[f]; entry[k][f] = {short(f), -1}; }
      }
      for (size_t w = 0; w < ways[k].size(); ++w) {
        const Way& y = ways[k][w];
        const int reach = std::min(int(0.95 * kBins), f + int(kInRate * y.secs / kLitres * kBins));
        for (int t = 5; t <= 19; ++t) {
          const int g = std::min(reach, t * kBins / 20);
          if (g <= f + kBins / 50) continue;
          const double c = best[f] + y.cost + high(g) + 0.3 * std::max(0.0, double(f) / kBins - 0.35);
          if (c < next[g]) { next[g] = c; entry[k][g] = {short(f), short(w)}; }
          if (g == reach) break;
        }
      }
    }
    std::fill(best.begin(), best.end(), kBig);
    const double secs = std::max(0.02, line[k].off - line[k].on);
    for (int f = 0; f <= kBins; ++f) {
      if (next[f] >= kBig) continue;
      const int g = std::max(0, f - use[k]);
      const double c = next[f] + low(g, secs);
      if (c < best[g]) { best[g] = c; from[k][g] = {short(f), 0}; }
    }
  }
  int f = int(std::min_element(best.begin(), best.end()) - best.begin());
  for (int k = m - 1; k >= 0; --k) {
    p.least = std::min(p.least, double(f) / kBins);
    f = from[k][f].fill;
    p.fill[k] = double(f) / kBins;
    const From e = entry[k][f];
    if (e.way >= 0) {
      const Way& y = ways[k][e.way];
      AirBreath& b = p.before[k];
      b.secs = y.secs;
      b.depth = double(f) / kBins;
      b.litres = kLitres * double(f - e.fill) / kBins;
      b.nose = y.nose;
      ++p.taken;
      p.noses += y.nose;
      p.most = std::max(p.most, b.depth);
      if (k > 0 && line[k].on - y.secs < line[k - 1].off) {
        p.off[k - 1] = line[k].on - y.secs;
        ++p.cut;
      }
    }
    f = e.fill;
  }
  return p;
}

}  // namespace pajupilli
