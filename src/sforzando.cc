#include "sforzando.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "knob.h"

namespace pajupilli {

namespace {

// The expression's value in effect at tick t (its events at t included); 127 before the first.
int exprAt(const std::vector<std::pair<long, int>>& e, long t) {
  auto it = std::upper_bound(e.begin(), e.end(), t, [](long x, const std::pair<long, int>& p) { return x < p.first; });
  return it == e.begin() ? 127 : std::prev(it)->second;
}

double secAt(const DirInput& in, long tick) {
  const double b = double(tick) / std::max(1, in.div);
  if (in.tempo.empty()) return b * 0.5;
  size_t k = 0;
  while (k + 1 < in.tempo.size() && in.tempo[k + 1].beat <= b) ++k;
  return in.tempo[k].t + (b - in.tempo[k].beat) * in.tempo[k].len;
}

double db(int a, int b) { return 40 * std::log10(double(std::max(1, a)) / std::max(1, b)); }  // (the expression's dB: GM, squared)

}  // namespace

void readSforzandi(const DirInput& in, Direction& d) {
  static const bool kOn = knob("PJ_SFZ", 1) > 0;
  static const double kMinDb = knob("PJ_SFZ_MIN_DB", 3), kTauX = knob("PJ_SFZ_TAU", 1), kTuttiFlute = knob("PJ_SFZ_TUTTI_FLUTE", 0.85);
  static const bool kLog = std::getenv("PJ_SFZ_LOG") != nullptr;
  if (!kOn) return;
  const int n = int(in.notes.size());
  const long div = std::max(1, in.div), pre = std::max(1L, div / 32), rise = std::max(2L, div / 8);
  // (the character by the era: a shock, a lean, between)
  double hold = 0.04, tau = 0.1;
  const char* kind = "plain";
  if (d.style == Direction::kClassical) hold = 0.03, tau = 0.08, kind = "a Classical shock";
  else if (d.style == Direction::kRomantic) hold = 0.05, tau = 0.2, kind = "a Romantic lean";
  else if (d.style == Direction::kBaroque) hold = 0.04, tau = 0.12, kind = "a Baroque accent";
  hold *= kTauX, tau *= kTauX;
  // (notes first..last in in.notes, those of ch at t0; a wind's: its peak's tick, its fall's end and level, dB fallen, its
  // times' scale)
  struct Found { int ch; long t0; size_t first, last; long tp = 0, te = 0; int ee = 0; double fall = 0, x = 1; };
  std::vector<Found> found;
  std::vector<Direction::Sforzando> out(n);
  for (int ch = 0; ch < 16; ++ch) {
    const auto& e = in.expr[ch];
    if (e.size() < 4) continue;
    std::vector<int> idx;
    for (int i = 0; i < n; ++i)
      if (in.notes[i].ch == ch) idx.push_back(i);
    for (size_t a = 0; a < idx.size();) {
      const long t0 = in.notes[idx[a]].tick;
      size_t b = a;
      while (b < idx.size() && in.notes[idx[b]].tick <= t0 + pre) ++b;
      const long next = b < idx.size() ? in.notes[idx[b]].tick : t0 + 64 * div;
      bool held = false;  // (a note of the part sounding over the start, begun before it: the swell is its too)
      for (size_t k = 0; k < a; ++k) held |= in.notes[idx[k]].tickOff > t0 + pre;  // (one let go as it begins: not held)
      const size_t a0 = a;
      a = b;
      if (held) continue;
      const int e0 = exprAt(e, t0 - pre - 1);
      int ep = exprAt(e, t0 - pre);
      long tp = t0;
      for (const auto& [t, v] : e)
        if (t >= t0 - pre && t <= t0 + rise && v > ep) ep = v, tp = t;
      // (the fall: from the peak on, never rising again, to where it stops falling, within about a beat and 0.8 s;
      // cut where the part's next note begins: the level it has fallen to there is the line's)
      const double s0 = secAt(in, t0);
      long te = tp;
      int ee = ep;
      bool rose = false;
      for (const auto& [t, v] : e) {
        if (t <= tp) continue;
        if (t >= next || t > t0 + 2 * div || secAt(in, t) - s0 > 0.8) break;
        if (v > ee + 1) { rose = true; break; }
        if (v < ee) ee = v, te = t;
      }
      if (rose && db(ep, ee) < kMinDb) continue;
      const double lift = db(ep, std::max(ee, e0)), fall = db(ep, ee);
      if (fall < kMinDb || lift < kMinDb || te <= tp) continue;
      // (the expression held at the level it falls to, from just before the start to the fall's end)
      for (size_t k = a0; k < b; ++k) out[idx[k]] = {float(fall), float(hold), float(tau), ee, t0 - pre, te + 1, in.cont[ch]};
      // (a breath's or a bow's times slower on a low note by its wave's length, (262 Hz / f)^0.25 within 0.8 .. 1.5, as a bow's)
      int low = 127;
      for (size_t k = a0; k < b; ++k) low = std::min(low, in.notes[idx[k]].key);
      const double x = std::clamp(std::pow(262 / (440 * std::pow(2.0, (low - 69) / 12.0)), 0.25), 0.8, 1.5);
      found.push_back({ch, t0, idx[a0], idx[b - 1], tp, te, ee, fall, x});
    }
  }
  if (found.empty()) return;
  // (the balance: a tutti sforzando's flutes a little under their own bite)
  int tutti = 0;
  for (const Found& f : found) {
    int with = 0;
    for (const Found& g : found) with += g.ch != f.ch && std::labs(g.t0 - f.t0) <= div / 8;
    if (with >= 3) {
      ++tutti;
      if (in.flute[f.ch])
        for (int i = 0; i < n; ++i)
          if (in.notes[i].ch == f.ch && out[i].liftDb > 0 && std::labs(in.notes[i].tick - f.t0) <= div / 32) out[i].liftDb *= float(kTuttiFlute);
    }
  }
  // (A wind's sforzando is its breath's, a bowed part's its bow's: the expression the file rides them with (a rideLined
  // part, src/midifile.cc; the bow: PJ_BOW_RIDE) drawn again in the conductor's character, from its peak held a moment, then falling to its level
  // in dB as a leaky integrator would, the peak the tutti's balance leaves. Flattened to the level it falls to and the
  // lift put in the key, a wind's attack was blown at its piano: the oboe's spoke 40-60 ms late, the flute's peak a
  // 20 ms blip, both 3-5 dB under the file's own ride (Beethoven's First, II, 3:33.5 and 3:34.9); the string section's
  // bow 2-4 dB under it, no bite at all.)
  for (const Found& f : found) {
    if (!in.cont[f.ch]) continue;
    const double fall = out[f.first].liftDb > 0 ? std::min<double>(f.fall, out[f.first].liftDb) : f.fall;
    const double sp = secAt(in, f.tp), h = hold * f.x, tc = tau * f.x;
    for (const auto& [t, v] : in.expr[f.ch]) {
      if (t < f.tp || t > f.te) continue;
      const double age = secAt(in, t) - sp, w = age < h ? 1.0 : std::exp(-(age - h) / tc);
      d.sfzExpr.push_back({f.ch, t, std::clamp(int(std::lround(f.ee * std::pow(10.0, fall * w / 40))), f.ee, 127)});
    }
  }
  double sum = 0;
  int parts = 0;
  bool seen[16] = {};
  for (const Found& f : found) parts += !seen[f.ch], seen[f.ch] = true;
  int notes = 0;
  for (int i = 0; i < n; ++i)
    if (out[i].liftDb > 0) {
      sum += out[i].liftDb, ++notes;
      if (kLog)
        std::fprintf(stderr, "  sfz %8.2f s ch %2d key %3d: +%.1f dB, its expression held at %d over ticks %ld..%ld\n", secAt(in, in.notes[i].tick), in.notes[i].ch + 1,
                     in.notes[i].key, out[i].liftDb, out[i].floor, out[i].from, out[i].to);
    }
  d.sfz = std::move(out);
  std::fprintf(stderr, "  the conductor's sforzandi: %zu in %d parts (%d of them tutti), %d notes, +%.1f dB on average, %s (hold %.0f ms, tau %.0f ms)\n",
               found.size(), parts, tutti, notes, sum / std::max(1, notes), kind, 1000 * hold, 1000 * tau);
}

}  // namespace pajupilli
