#include "hatplan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "knob.h"

namespace pajupilli {

std::vector<double> planHats(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo, const HatSetup& s,
                             std::string* said) {
  std::vector<size_t> hats;  // (the 42s, 44s and 46s, by time)
  for (size_t i = 0; i < notes.size(); ++i)
    if (notes[i].drum && (notes[i].key == 42 || notes[i].key == 44 || notes[i].key == 46)) hats.push_back(i);
  std::sort(hats.begin(), hats.end(), [&](size_t a, size_t b) { return notes[a].t < notes[b].t; });
  std::vector<double> out;
  for (const DrumPlanNote& n : notes)
    if (n.drum && (n.key == 42 || n.key == 46)) out.push_back(-1);
  if (knob("PJ_HH_HALF", 1) <= 0 || hats.empty()) return out;
  const double kLift = std::max(knob("PJ_HH_HALF_LIFT", 0.25), 0.02), kWash = knob("PJ_HH_HALF_WASH", 0.6),
               kQuiet = knob("PJ_HH_HALF_QUIET", 0.5);
  auto beatAt = [&](double t) {
    const DrumTempo* m = nullptr;
    for (const DrumTempo& x : tempo)
      if (x.t <= t) m = &x;
    return m ? m->beat + (t - m->t) / m->len : t / 0.5;
  };
  const double bpb = s.bpb > 0 ? s.bpb : 4;
  auto barOf = [&](double t) { return long(std::floor(beatAt(t) / bpb + 1e-6)); };
  // The band's level by the bar: the pitched parts' velocities, as power, two bars smoothed, against the median bar's.
  std::map<long, double> pw;
  long last = 0;
  for (const DrumPlanNote& n : notes) {
    last = std::max(last, barOf(n.t));
    if (!n.drum) pw[barOf(n.t)] += (n.velocity / 127.0) * (n.velocity / 127.0);
  }
  std::vector<double> lv(size_t(last) + 2, -99);
  std::vector<double> some;
  for (long b = 0; b <= last; ++b) {
    const double p = 0.5 * (pw.count(b) ? pw[b] : 0) + 0.25 * ((pw.count(b - 1) ? pw[b - 1] : 0) + (pw.count(b + 1) ? pw[b + 1] : 0));
    if (p > 0) { lv[size_t(b)] = 10 * std::log10(p); some.push_back(lv[size_t(b)]); }
  }
  // (two references: the median bar's for the quiet, the 30th percentile's for the loud: a song half verse and
  // half chorus has its median at the chorus's foot)
  std::vector<double> lo(lv.size(), -99);
  if (!some.empty()) {
    std::sort(some.begin(), some.end());
    const double med = some[some.size() / 2], low = some[size_t(0.3 * (some.size() - 1))];
    for (size_t b = 0; b < lv.size(); ++b)
      if (lv[b] > -98) { lo[b] = lv[b] - low; lv[b] -= med; }
  }
  // Four on the floor (disco): the bass drum on every beat in half the bars it plays in.
  std::map<long, int> kickBeats;
  for (const DrumPlanNote& n : notes) {
    if (!n.drum || (n.key != 35 && n.key != 36)) continue;
    const double b = beatAt(n.t), f = b - std::floor(b + 0.5);
    if (std::fabs(f) < 0.06) kickBeats[barOf(n.t)] |= 1 << (int(std::floor(b + 0.5) - barOf(n.t) * bpb) & 7);
  }
  int four = 0;
  for (const auto& [b, m] : kickBeats) four += bpb >= 1 && bpb <= 8 && m == (1 << int(bpb)) - 1;
  const bool disco = !kickBeats.empty() && four >= 0.5 * kickBeats.size();
  // The hat keeping the time: the closed strokes in a bar.
  std::map<long, int> closedIn;
  for (size_t i : hats)
    if (notes[i].key == 42) ++closedIn[barOf(notes[i].t)];
  // The plan, note by note (`out` is in the notes' order: its index for each hat stroke).
  std::map<size_t, size_t> slot;
  for (size_t i = 0, k = 0; i < notes.size(); ++i)
    if (notes[i].drum && (notes[i].key == 42 || notes[i].key == 46)) slot[i] = k++;
  const double washBy = s.jazz || s.brushes || disco ? 0 : s.rock ? kWash : s.pop ? 0.5 * kWash : 0;
  int barks = 0, quiet = 0, washed = 0;
  double barkSum = 0;
  for (size_t j = 0; j < hats.size(); ++j) {
    const DrumPlanNote& n = notes[hats[j]];
    if (n.key == 44) continue;
    const size_t bar = size_t(std::clamp(barOf(n.t), 0L, long(lv.size()) - 1));
    const double l = lv[bar], loud = lo[bar];
    double& o = out[slot[hats[j]]];
    if (n.key == 46) {
      double h = 1;
      // (the next hat stroke a closing one, soon: the foot goes up only as far as it can come back from)
      size_t k = j + 1;
      while (k < hats.size() && notes[hats[k]].t - n.t < 0.005) ++k;
      if (k < hats.size() && notes[hats[k]].key != 46) {
        const double dt = notes[hats[k]].t - n.t;
        h = std::clamp((dt - 0.02) / kLift, 0.15, 1.0);
        if (h < 0.999) { ++barks; barkSum += h; }
      }
      if (!s.jazz && l < -3 && l > -98 && h > kQuiet) { h = kQuiet; ++quiet; }
      if (h < 0.999) o = h;
    } else if (washBy > 0 && loud >= 2 && loud < 98 && closedIn[barOf(n.t)] >= 4) {
      o = washBy * std::clamp((loud - 2) / 4, 0.3, 1.0);
      ++washed;
    }
  }
  if (said && (barks || quiet || washed)) {
    char b[320];
    std::snprintf(b, sizeof b, "the hi-hat's foot: %d open strokes closed soon opened %.2f of the way on average, %d held lower under a quiet band, "
                  "%d closed strokes loose in the loud bars (%s%s)",
                  barks, barks ? barkSum / barks : 0.0, quiet, washed, s.rock ? "rock" : s.pop ? "pop" : s.jazz ? "jazz" : "other",
                  disco ? ", four on the floor" : "");
    *said = b;
  }
  return out;
}

}  // namespace pajupilli
