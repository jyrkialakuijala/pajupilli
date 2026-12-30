#include "knobride.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"

namespace pajupilli {

RideKnobs KnobRide::at(double t) const {
  if (points.empty()) return {};
  auto hi = std::upper_bound(points.begin(), points.end(), t, [](double v, const Point& p) { return v < p.t; });
  if (hi == points.begin()) return points.front().k;
  if (hi == points.end()) return points.back().k;
  const Point &a = *(hi - 1), &b = *hi;
  double u = b.t > a.t ? (t - a.t) / (b.t - a.t) : 1;
  u = u * u * (3 - 2 * u);
  auto mix = [u](double x, double y) { return x + u * (y - x); };
  return {mix(a.k.cutoff, b.k.cutoff), mix(a.k.res, b.k.res), mix(a.k.detune, b.k.detune), mix(a.k.drive, b.k.drive), mix(a.k.gainDb, b.k.gainDb)};
}

KnobRide planKnobRide(const std::vector<RideNote>& part, const std::vector<double>& full, const std::vector<double>& barTime, double barBeats) {
  KnobRide ride;
  static const double kScale = knob("PJ_KNOBRIDE", 1.0);
  const int bars = int(full.size());
  if (kScale <= 0 || part.empty() || bars < 8 || int(barTime.size()) <= bars) return ride;
  const int lastBar = std::min(bars - 1, int(part.back().beat / barBeats));
  // The sections.
  struct Change { int bar, way; };
  std::vector<Change> ch;
  for (int b = 2; b + 1 < bars; ++b) {
    if (!ch.empty() && b - ch.back().bar < 4) continue;
    const double before = full[b - 2] + full[b - 1], after = full[b] + full[b + 1];
    const int way = after > 1.5 * before + 4 ? 1 : before > 1.5 * after + 4 ? -1 : 0;
    if (!way) continue;
    // (The first bar that passes the test can be one early, the full bar after it already counted: of it and the next two
    // the one of the greatest contrast. PJ_KNOBRIDE_EDGE=0: the first, as before 2026-12-30.)
    static const bool kEdge = knob("PJ_KNOBRIDE_EDGE", 1) > 0;
    auto contrast = [&](int c) { return way * std::log((full[c] + full[c + 1] + 4) / (full[c - 2] + full[c - 1] + 4)); };
    int at = b;
    for (int c = b + 1; kEdge && c <= b + 2 && c + 1 < bars; ++c)
      if (contrast(c) > contrast(at) + 1e-9) at = c;
    ch.push_back({at, way});
  }
  // The part, bar by bar: how many notes, their mean pitch.
  std::vector<double> n(bars, 0.0), p(bars, 0.0);
  for (const RideNote& x : part) {
    const int b = std::clamp(int((x.beat + 0.06) / barBeats), 0, bars - 1);
    ++n[b];
    p[b] += x.key;
  }
  auto four = [&](int b, double* pitch) {
    double c = 0, s = 0;
    for (int i = std::max(0, b); i < std::min(bars, b + 4); ++i) { c += n[i]; s += p[i]; }
    *pitch = c > 0 ? s / c : 0;
    return c;
  };
  const double beat = barTime[1] > barTime[0] ? (barTime[1] - barTime[0]) / barBeats : 0.5;
  auto put = [&](double t, double cut, double res, double det, double drv) {
    if (!ride.points.empty() && t <= ride.points.back().t + 0.02) return;
    ride.points.push_back({t, {kScale * cut, kScale * res, 1 + kScale * (det - 1), 1 + kScale * (drv - 1)}});
  };
  int builds = 0, closes = 0, leans = 0, at = 0;
  double rest = 0;  // (where the cutoff was left)
  put(0, 0, 0, 1, 1);
  auto lean = [&](int from, int to) {  // the stretch between sections
    for (int b = from; b + 4 <= to; b += 4) {
      double p0, p1;
      const double c0 = four(b - 4, &p0), c1 = four(b, &p1);
      double want = rest * 0.6;
      if (b >= 4 && c0 > 2 && c1 > 2) {
        const double v = std::clamp(0.4 * (p1 - p0) + 3.0 * std::log2(c1 / c0), -2.5, 2.5);
        if (std::fabs(v) > 0.5) { want = std::clamp(want + v, -3.0, 3.0); ++leans; }
      }
      put(barTime[b] - 0.5 * beat, rest, 0, 1, 1);
      put(barTime[std::min(b + 2, bars)], want, 0, 1, 1);
      rest = want;
    }
  };
  for (const Change& c : ch) {
    if (c.way > 0) {
      const int s = std::max(at, c.bar - 8), len = c.bar - s;
      if (len >= 2) {
        lean(at, s);
        const double h = len >= 6 ? 1.0 : 0.4 + 0.1 * len;  // (a longer way up goes higher)
        put(barTime[s], rest, 0, 1, 1);
        put(barTime[s + len / 2], rest + 3.5 * h, 0.01, 1.05, 1.03);
        put(barTime[c.bar] - 0.02, rest + 10 * h, 0.12 * h, 1 + 0.5 * h, 1 + 0.35 * h);
        put(barTime[c.bar] + beat, 3.5, 0, 1, 1.05);
        put(barTime[std::min(bars, c.bar + 8)] - 0.02, 1, 0, 1, 1);
        rest = 1;
        at = std::min(bars, c.bar + 8);
        ++builds;
      }
    } else if (c.bar >= at + 2) {
      lean(at, c.bar - 2);
      put(barTime[c.bar - 2], rest, 0, 1, 1);
      put(barTime[c.bar], -5, 0, 1, 1);
      put(barTime[std::min(bars, c.bar + 4)], 0, 0, 1, 1);
      rest = 0;
      at = std::min(bars, c.bar + 4);
      ++closes;
    }
  }
  lean(at, std::max(at, lastBar - 4));
  if (lastBar - 4 > at) {
    put(barTime[lastBar - 3], rest, 0, 1, 1);
    put(barTime[lastBar + 1], -4, 0, 1, 1);
  }
  // (A build's fall must not be overtaken by the next section's: points are in time order, later ones dropped.)
  double lo = 0, hi = 0;
  for (const KnobRide::Point& q : ride.points) { lo = std::min(lo, q.k.cutoff); hi = std::max(hi, q.k.cutoff); }
  // (Between two far settings the level bends: a point half-way, so its make-up follows.)
  std::vector<KnobRide::Point> fine;
  for (size_t i = 0; i < ride.points.size(); ++i) {
    if (i && std::fabs(ride.points[i].k.cutoff - ride.points[i - 1].k.cutoff) > 2.5) {
      // (Two, at thirds of the way along the same smooth move.)
      const KnobRide::Point &q = ride.points[i - 1], &r = ride.points[i];
      for (double u : {1.0 / 3, 2.0 / 3}) {
        auto mix = [u](double x, double y) { return x + u * (y - x); };
        const double s = u < 0.5 ? 0.387 : 0.613;  // (where smoothstep is at u)
        fine.push_back({q.t + s * (r.t - q.t), {mix(q.k.cutoff, r.k.cutoff), mix(q.k.res, r.k.res), mix(q.k.detune, r.k.detune), mix(q.k.drive, r.k.drive)}});
      }
    }
    fine.push_back(ride.points[i]);
  }
  ride.points.swap(fine);
  {
    std::vector<int> keys;
    for (const RideNote& x : part) keys.push_back(x.key);
    std::sort(keys.begin(), keys.end());
    ride.probe = {keys[keys.size() / 10], keys[keys.size() / 2], keys[keys.size() * 9 / 10]};
  }
  char b[200];
  std::snprintf(b, sizeof b, "the knobs: %d builds, %d closings, %d leanings with the part; the cutoff %.1f .. %+.1f semitones", builds, closes, leans, lo, hi);
  ride.summary = b;
  return ride;
}

}  // namespace pajupilli
