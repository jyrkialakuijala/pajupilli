#include "implplan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"

namespace pajupilli {

ImplPlan planImplements(const std::vector<ImplBar>& bars, const ImplSetup& setup, std::string* summary) {
  ImplPlan plan;
  const int n = int(bars.size());
  if (n < 16) return plan;
  static const double kG = knob("PJ_DRUM_HANDS_G", 0.7), kH = knob("PJ_DRUM_HANDS_H", 0.35), kB = knob("PJ_DRUM_HANDS_B", 0.2), kKick = knob("PJ_DRUM_HANDS_KICK", 1.5),
                      kTau = knob("PJ_DRUM_HANDS_TAU", 1.0), kMem = knob("PJ_DRUM_HANDS_MEM", 4), kWall = knob("PJ_DRUM_HANDS_WALL", 0.8);
  const int kMin = int(knob("PJ_DRUM_HANDS_MIN", 8)), kOwn = int(knob("PJ_DRUM_HANDS_OWN", 2));
  auto mean = [&](auto f, int a, int b) {
    double s = 0;
    int c = 0;
    for (int i = std::max(0, a); i < std::min(n, b); ++i) s += f(bars[i]), ++c;
    return c ? s / c : 0.0;
  };
  // The evidence.
  std::vector<double> E(n, 0.0);
  double seen = 0, Em = 0;
  for (int i = 0; i < n; ++i) {
    const double r = mean([](const ImplBar& b) { return b.ride; }, i - 1, i + 3), s = mean([](const ImplBar& b) { return b.snare; }, i - 1, i + 3);
    E[i] = r >= 2.5 ? 1 : s >= 2.5 && r < 2 ? -1 : 0;
    Em += E[i];
    seen += E[i] != 0;
  }
  if (seen < 8) return plan;  // (no drummer who keeps a time on either)
  Em /= n;
  // (Where the strokes say nothing the hands stay: the side last said, not the middle.)
  // The drama.
  std::vector<double> D(n, 0.0);
  {
    std::vector<double> v;
    for (const ImplBar& b : bars) if (b.level >= 0) v.push_back(b.level);
    double med = 64;
    if (!v.empty()) { std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); med = v[v.size() / 2]; }
    auto lev = [&](int a, int b) {
      double s = 0; int c = 0;
      for (int i = std::max(0, a); i < std::min(n, b); ++i) if (bars[i].level >= 0) s += bars[i].level, ++c;
      return c ? s / c : med;
    };
    for (int i = 0; i < n; ++i) {
      const double level = 0.5 * std::clamp((lev(i - 1, i + 2) - med) / 12, -1.0, 1.0), rise = 0.5 * std::clamp((lev(i, i + 4) - lev(i - 4, i)) / 10, -1.0, 1.0);
      D[i] = setup.haveDrive ? std::clamp(bars[i].drive, -1.0, 1.0) : std::clamp(level + rise, -1.0, 1.0);
    }
    // (a drive that the tempo alone sets says nothing of this piece's drama: against its own median)
    std::vector<double> w = D;
    std::nth_element(w.begin(), w.begin() + n / 2, w.end());
    const double mid = w[n / 2];
    double x = 0;
    plan.drama.resize(n);
    for (int i = 0; i < n; ++i) {
      const double d = std::clamp(D[i] - mid, -1.0, 1.0);
      x += (d - x) * (1 - std::exp(-1 / (d > x ? 3.0 : 1.5)));
      plan.drama[i] = x;
    }
  }
  // The borders' sharpness: two memories, from the beginning and from the end.
  {
    constexpr int kF = 5;
    std::vector<std::vector<double>> p(n, std::vector<double>(kF));
    for (int i = 0; i < n; ++i) {
      const ImplBar& b = bars[i];
      p[i] = {std::min(b.ride / 4, 1.5), std::min(b.snare / 4, 1.5), b.level >= 0 ? b.level / 20 : 0, std::min(b.onsets / 8, 2.0), std::min(b.bass / 4, 1.5)};
    }
    const double a = 1 - std::exp(-1 / kMem);
    std::vector<std::vector<double>> past(n, std::vector<double>(kF)), fut(n, std::vector<double>(kF));
    std::vector<double> m = p[0];
    for (int i = 0; i < n; ++i) {  // (past[i]: what the bars before i were like)
      past[i] = m;
      for (int k = 0; k < kF; ++k) m[k] += a * (p[i][k] - m[k]);
    }
    m = p[n - 1];
    for (int i = n - 1; i >= 0; --i) {  // (fut[i]: i and after)
      for (int k = 0; k < kF; ++k) m[k] += a * (p[i][k] - m[k]);
      fut[i] = m;
    }
    std::vector<double> nv(n, 0.0);
    for (int i = 2; i < n - 2; ++i) {
      double s = 0;
      for (int k = 0; k < kF; ++k) s += (past[i][k] - fut[i][k]) * (past[i][k] - fut[i][k]);
      nv[i] = std::sqrt(s);
    }
    std::vector<double> w = nv;
    std::nth_element(w.begin(), w.begin() + int(0.95 * n), w.end());
    const double top = std::max(w[int(0.95 * n)], 0.4);  // (a piece with no borders has none)
    plan.novelty.resize(n);
    for (int i = 0; i < n; ++i) plan.novelty[i] = std::min(1.0, nv[i] / top);
  }
  // The hands.
  double s = 0;
  for (int i = 0; i < n && s == 0; ++i) s = E[i];
  if (seen > 0 && E[0] == 0 && E[std::min(n - 1, 8)] == 0) s = setup.brushKit ? -1 : s;
  plan.startSticks = s > 0;
  plan.state.resize(n);
  std::vector<double> kick(n, 0.0);
  for (int i = 0; i < n; ++i)
    if (bars[i].kit >= 0)
      for (int j = std::max(0, i - 1); j < std::min(n, i + 2); ++j) kick[j] += bars[i].kit == 1 ? -kKick : kKick;
  std::vector<int> cross;
  constexpr int kSub = 8;
  double base = Em;
  for (int i = 0; i < n; ++i) {
    const bool was = s > 0;
    const double wall = 1 - kWall * plan.novelty[i];
    const double force = kG * (E[i] - (std::fabs(Em) > 0.8 ? Em : 0)) + kB * base + (setup.ballad ? 0 : kH * plan.drama[i]) + std::clamp(kick[i], -kKick, kKick);
    for (int q = 0; q < kSub; ++q) s = std::clamp(s + (wall * (s - s * s * s) + force) / (kTau * kSub), -1.3, 1.3);
    plan.state[i] = s;
    if ((s > 0) != was) cross.push_back(i);
  }
  plan.evidence = E;
  // The borders: each crossing to the bar near it that marks it.
  bool sticks = plan.startSticks;
  int own = 0;
  for (int c : cross) {
    sticks = plan.state[c] > 0;
    int best = c;
    double bestScore = -1;
    for (int j = std::max(1, c - 3); j <= std::min(n - 1, c + 3); ++j) {
      double sc = plan.novelty[j] - 0.12 * std::abs(j - c) + std::min(0.4, 0.4 * bars[j].crash);
      if (kKick > 0 && bars[j].kit >= 0 && (bars[j].kit == 0) == sticks) sc += 2;
      if (sc > bestScore) bestScore = sc, best = j;
    }
    const bool kitHere = kKick > 0 && bars[best].kit >= 0 && (bars[best].kit == 0) == sticks;
    // (its cause: the strokes change across it, or not)
    const double before = mean([](const ImplBar& b) { return b.ride - b.snare; }, best - 6, best), after = mean([](const ImplBar& b) { return b.ride - b.snare; }, best, best + 6);
    const char why = kitHere ? 'k' : (sticks ? after - before : before - after) > 1.0 ? 's' : 'd';
    if (!plan.borders.empty() && plan.borders.back().bar + kMin > best) {  // (under eight bars: neither)
      plan.borders.pop_back();
      continue;
    }
    // (the director's own: at a strong border, with the drama going that way, not in the first sixteen bars nor the last eight)
    if (why == 'd' && (own >= kOwn || setup.ballad || best < 16 || best > n - 9 || plan.novelty[best] < 0.6 || plan.drama[best] * (sticks ? 1 : -1) < 0.15)) continue;
    if (best < 2 || (best > n - 9 && why != 'k') || best > n - 4) continue;  // (the last eight bars: an ending, the ride stopping)
    own += why == 'd';
    plan.borders.push_back({best, sticks, why, plan.drama[best], plan.novelty[best]});
  }
  // (in turn: the same thing taken up twice is once)
  std::vector<ImplBorder> kept;
  bool now = plan.startSticks;
  for (const ImplBorder& b : plan.borders)
    if (b.sticks != now) kept.push_back(b), now = b.sticks;
  plan.borders = kept;
  plan.any = true;
  if (summary) {
    char t[160];
    std::snprintf(t, sizeof t, "the drummer's hands: %s", plan.startSticks ? "sticks" : "brushes");
    *summary = t;
    for (const ImplBorder& b : plan.borders) {
      std::snprintf(t, sizeof t, "; bar %d %s (%s, drama %+.2f, border %.2f)", b.bar + 1, b.sticks ? "sticks" : "brushes",
                    b.why == 'k' ? "written" : b.why == 's' ? "played" : "the director's", b.drama, b.novelty);
      *summary += t;
    }
  }
  return plan;
}

}  // namespace pajupilli
