// The beat of a file that has none written (Phrasing.md 2.5a). A file whose notes keep their
// own time (a score played with its rubato baked into the ticks, under one tempo marking that
// is not its beat) lies off its own grid: its beats are found from where its notes begin, and the
// file is written again on them, every event at its own second, the tempo map following the
// beat. Then the director reads bars, strong and weak beats, as in a quantized file.
//
// The beats: a dynamic programme over 10 ms frames (Ellis 2007's beat tracking, with the period
// a state of its own so that it may drift as a player's does): each beat is rewarded by the notes
// it begins with, each beat's length set against the last one's (a slow change costs little, a
// jump a lot) and against the piece's (a weak pull), and the notes between two beats by how well
// they divide it (a half, thirds, quarters; less simple fractions cost more, none the most).
// The metre and its downbeat: the beats on which the long notes, the many notes and the low notes
// begin, every third or every fourth.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

struct GridNote {
  double t, dur;  // its start and length, s
  int key;
};

struct BeatGrid {
  bool ok = false;
  std::vector<double> beats;  // each beat's second, from at or after 0 (the first under one period)
  int meter = 4;              // beats a bar
  int first = 0;              // the first downbeat's index in beats
  double period = 0;          // the piece's beat, s
  double fit = 0;             // the share of the note starts on a beat or a simple division of it
};

namespace beatgrid {

// The cost of a note starting at fraction f of its beat: 0 on a half, a little more on thirds and
// quarters, more on sixths and eighths, the most on none of them.
inline double divisionCost(double f, double* snapped = nullptr, int* grid = nullptr, double tol = 0.035) {
  struct G { int n; double c; };
  static const G kG[] = {{1, 0.0}, {2, 0.0}, {4, 0.1}, {3, 0.15}, {8, 0.35}, {6, 0.4}, {12, 0.6}, {16, 0.6}};
  double best = 1.6;
  if (snapped) *snapped = -1;
  if (grid) *grid = 0;
  for (const G& g : kG) {
    const double j = std::round(f * g.n), e = std::fabs(f - j / g.n);
    const double c = g.c + std::min(1.0, (e / tol) * (e / tol));
    if (e <= tol && c < best) {
      best = c;
      if (snapped) *snapped = j / g.n;
      if (grid) *grid = g.n;
    }
  }
  return best;
}

}  // namespace beatgrid

// Finds the beats of the notes. meterGiven > 0: a bar's beats as the file says (only the downbeat found).
inline BeatGrid findBeats(const std::vector<GridNote>& notes, double endTime, int meterGiven = 0) {
  BeatGrid g;
  if (notes.size() < 16) return g;
  // The note starts, merged within 15 ms, each weighed by its notes and their lengths.
  struct On { double t, w; };
  std::vector<GridNote> ns = notes;
  std::sort(ns.begin(), ns.end(), [](const GridNote& a, const GridNote& b) { return a.t < b.t; });
  std::vector<On> on;
  for (const GridNote& x : ns) {
    const double w = 1 + std::min(1.0, x.dur / 0.6);
    if (!on.empty() && x.t - on.back().t < 0.015) on.back().w += w;
    else on.push_back({x.t, w});
  }
  if (on.size() < 12) return g;
  double mw = 0;
  for (const On& o : on) mw += o.w;
  mw /= double(on.size());
  for (On& o : on) o.w /= mw;

  const double dt = 0.01;
  const int N = int(std::ceil((on.back().t + 0.5) / dt)) + 1;
  std::vector<double> o(N, 0.0);
  for (const On& x : on) o[std::min(N - 1, int(std::lround(x.t / dt)))] += x.w;

  // The piece's beat: the autocorrelation of the starts (smoothed by 20 ms), under a broad prior
  // round 0.6 s (100 a minute; an octave either way costs half).
  double P = 0;
  {
    std::vector<double> s(N, 0.0);
    for (int n = 0; n < N; ++n)
      if (o[n] > 0)
        for (int k = -4; k <= 4; ++k)
          if (n + k >= 0 && n + k < N) s[n + k] += o[n] * std::exp(-0.5 * (k * dt / 0.02) * (k * dt / 0.02));
    double best = -1;
    for (int lag = int(0.3 / dt); lag <= int(1.5 / dt) && lag < N; ++lag) {
      double a = 0;
      for (int n = lag; n < N; ++n) a += s[n] * s[n - lag];
      const double z = std::log2(lag * dt / 0.6);
      a *= std::exp(-0.5 * z * z);
      if (a > best) { best = a; P = lag * dt; }
    }
  }
  if (P <= 0) return g;
  g.period = P;

  // The beats.
  const int dmin = std::max(2, int(std::floor(0.62 * P / dt))), dmax = int(std::ceil(1.6 * P / dt));
  const int D = dmax - dmin + 1;
  const double kChange = 60, kPull = 3, kFit = 1, kMiss = 1;
  // (the onsets from each frame on: which lie between two beats)
  std::vector<int> firstAt(N + 1, int(on.size()));
  {
    size_t i = on.size();
    for (int n = N; n >= 0; --n) {
      while (i > 0 && on[i - 1].t >= (n - 0.5) * dt) --i;
      firstAt[n] = int(i);
    }
  }
  auto between = [&](int a, int b) {  // (the notes strictly between beats at frames a and b: their cost)
    double c = 0;
    const double ta = a * dt, tb = b * dt, len = tb - ta;
    for (int i = firstAt[a + 1 <= N ? a + 1 : N]; i < int(on.size()) && on[i].t < (b - 0.5) * dt; ++i)
      c += on[i].w * beatgrid::divisionCost((on[i].t - ta) / len);
    return c;
  };
  std::vector<double> missBefore(N + 1, 0.0);  // (the onsets before a frame: unexplained when no beat came before)
  {
    std::vector<double> cum(on.size() + 1, 0.0);
    for (size_t i = 0; i < on.size(); ++i) cum[i + 1] = cum[i] + on[i].w;
    for (int n = 0; n <= N; ++n) missBefore[n] = cum[size_t(firstAt[n])];
  }
  const double kNone = -1e18;
  std::vector<double> S(size_t(N) * D, kNone);
  std::vector<int16_t> from(size_t(N) * D, -1);  // (the last beat's period index; -1: the first beat)
  for (int n = 0; n < N; ++n) {
    // (a first beat: the notes before it unexplained; only near the music's start)
    const bool canStart = n * dt <= on.front().t + 1.6 * P;
    for (int di = 0; di < D; ++di) {
      const int d = dmin + di;
      const double pull = kPull * std::pow(std::log(double(d) * dt / P), 2);
      double best = canStart ? o[n] - kMiss * missBefore[n] - pull : kNone;
      int arg = -1;
      const int m = n - d;
      if (m >= 0) {
        const double fit = kFit * between(m, n);
        for (int dj = 0; dj < D; ++dj) {
          const double sv = S[size_t(m) * D + dj];
          if (sv <= kNone / 2) continue;
          const double r = std::log(double(d) / double(dmin + dj));
          const double v = sv + o[n] - kChange * r * r - pull - fit;
          if (v > best) { best = v; arg = dj; }
        }
      }
      S[size_t(n) * D + di] = best;
      from[size_t(n) * D + di] = int16_t(arg);
    }
  }
  // (the last beat: the notes after it unexplained)
  double best = kNone;
  int bn = -1, bd = -1;
  for (int n = 0; n < N; ++n)
    for (int di = 0; di < D; ++di) {
      const double sv = S[size_t(n) * D + di];
      if (sv <= kNone / 2) continue;
      const double v = sv - kMiss * (missBefore[N] - missBefore[std::min(N, n + 1)]);
      if (v > best) { best = v; bn = n; bd = di; }
    }
  if (bn < 0) return g;
  std::vector<double> b;
  for (int n = bn, di = bd; n >= 0;) {
    b.push_back(n * dt);
    const int pj = from[size_t(n) * D + di];
    if (pj < 0) break;
    n -= dmin + di;
    di = pj;
  }
  std::reverse(b.begin(), b.end());
  if (b.size() < 4) return g;
  // (each beat that falls with a note start: at that start exactly)
  for (double& x : b) {
    const auto it = std::lower_bound(on.begin(), on.end(), x, [](const On& a, double t) { return a.t < t; });
    double near = 1e9;
    for (auto j = it == on.begin() ? it : it - 1; j != on.end() && j <= it; ++j)
      if (std::fabs(j->t - x) < std::fabs(near - x)) near = j->t;
    if (std::fabs(near - x) <= 0.03) x = near;
  }
  // (on before the first and after the last, by the edge beats' own lengths: from 0 to the end)
  {
    const double d0 = b[1] - b[0];
    while (b.front() - d0 >= 0) b.insert(b.begin(), b.front() - d0);
    const double d1 = b[b.size() - 1] - b[b.size() - 2];
    while (b.back() < endTime + d1) b.push_back(b.back() + d1);
  }
  // How well it fits: the starts on a beat, a half, a third or a quarter of one (within 6 % of the beat: a
  // player's chord spread, a note a little early or late).
  {
    static const double kFitTol = std::getenv("PJ_REGRID_TOL") ? std::atof(std::getenv("PJ_REGRID_TOL")) : 0.06;
    int good = 0;
    size_t k = 0;
    for (const On& x : on) {
      while (k + 1 < b.size() && b[k + 1] <= x.t + 1e-9) ++k;
      const double f = (x.t - b[k]) / (b[k + 1] - b[k]);
      int grid = 0;
      beatgrid::divisionCost(f, nullptr, &grid, kFitTol);
      good += grid > 0 && grid <= 4;
    }
    g.fit = double(good) / double(on.size());
  }
  // The metre and its downbeat: what begins on each beat (its long notes, the low ones, how many).
  {
    std::vector<double> e(b.size(), 0.0);
    std::vector<int> keys;
    for (const GridNote& x : ns) keys.push_back(x.key);
    std::nth_element(keys.begin(), keys.begin() + keys.size() / 4, keys.end());
    const int low = keys[keys.size() / 4];
    size_t k = 0;
    for (const GridNote& x : ns) {
      while (k + 1 < b.size() && b[k + 1] <= x.t + 0.03) ++k;
      if (std::fabs(x.t - b[k]) > 0.03) continue;
      const double len = b[std::min(b.size() - 1, k + 1)] - b[k];
      e[k] += 0.5 + std::min(4.0, x.dur / std::max(0.05, len)) * (x.key <= low ? 1.5 : 1.0);
    }
    double mean = 0;
    for (double v : e) mean += v;
    mean /= double(e.size());
    auto score = [&](int m, int ph) {
      double s = 0, s2 = 0;
      int c = 0, c2 = 0;
      for (size_t i = 0; i < e.size(); ++i) {
        const int r = int((i + m - ph % m) % m);
        if (r == 0) { s += e[i]; ++c; }
        else if (m == 4 && r == 2) { s2 += e[i]; ++c2; }
      }
      return (c ? s / c : 0) + (c2 ? 0.3 * s2 / c2 : 0);
    };
    double best3 = -1, best4 = -1;
    int ph3 = 0, ph4 = 0;
    for (int p = 0; p < 4; ++p) if (const double v = score(4, p) / 1.3; v > best4) { best4 = v; ph4 = p; }
    for (int p = 0; p < 3; ++p) if (const double v = score(3, p); v > best3) { best3 = v; ph3 = p; }
    if (meterGiven > 0) {
      g.meter = meterGiven;
      double bb = -1;
      for (int p = 0; p < meterGiven; ++p) if (const double v = score(meterGiven, p); v > bb) { bb = v; g.first = p; }
    } else if (best3 > 1.1 * best4) {
      g.meter = 3, g.first = ph3;
    } else {
      g.meter = 4, g.first = ph4;
    }
  }
  g.beats = std::move(b);
  g.ok = true;
  return g;
}
