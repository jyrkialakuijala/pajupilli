#include "volumeline.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "linemap_data.h"
#include "rng.h"
#include "knob.h"
#include "lipcontact.h"

namespace pajupilli {

namespace {
const double kPi = 3.14159265358979323846;
double smoothStep(double a, double b, double x) {
  const double t = std::clamp((x - a) / std::max(1e-9, b - a), 0.0, 1.0);
  return t * t * (3 - 2 * t);
}
double lineAt(const std::vector<std::pair<long, double>>& c, long t) {
  if (c.empty()) return 0;
  if (t <= c.front().first) return c.front().second;
  if (t >= c.back().first) return c.back().second;
  auto hi = std::upper_bound(c.begin(), c.end(), std::make_pair(t, 1e9));
  auto lo = hi - 1;
  return lo->second + (hi->second - lo->second) * double(t - lo->first) / std::max(1.0, double(hi->first - lo->first));
}
}  // namespace

std::vector<double> smoothLine(const std::vector<double>& y, const std::vector<double>& w, double T) {
  const size_t n = y.size();
  std::vector<double> x(y);
  if (n < 4) return x;
  const double lam = std::pow(std::max(1.0, T) / (2 * kPi), 4);
  // A = W + lam D'D (D the second difference): symmetric, five diagonals; LDL'.
  std::vector<double> a0(n), a1(n, 0), a2(n, 0);
  for (size_t i = 0; i < n; ++i) a0[i] = std::max(1e-4, w[i]);
  for (size_t i = 0; i + 2 < n; ++i) {
    a0[i] += lam; a0[i + 1] += 4 * lam; a0[i + 2] += lam;
    a1[i] -= 2 * lam; a1[i + 1] -= 2 * lam;  // (a1[i]: between i and i + 1)
    a2[i] += lam;
  }
  std::vector<double> d(n), l1(n, 0), l2(n, 0);
  for (size_t i = 0; i < n; ++i) {
    double v = a0[i];
    if (i >= 1) v -= l1[i - 1] * l1[i - 1] * d[i - 1];
    if (i >= 2) v -= l2[i - 2] * l2[i - 2] * d[i - 2];
    d[i] = v;
    if (i + 1 < n) l1[i] = (a1[i] - (i >= 1 ? l2[i - 1] * d[i - 1] * l1[i - 1] : 0.0)) / v;
    if (i + 2 < n) l2[i] = a2[i] / v;
  }
  for (size_t i = 0; i < n; ++i) {
    x[i] = std::max(1e-4, w[i]) * y[i];
    if (i >= 1) x[i] -= l1[i - 1] * x[i - 1];
    if (i >= 2) x[i] -= l2[i - 2] * x[i - 2];
  }
  for (size_t i = 0; i < n; ++i) x[i] /= d[i];
  for (size_t k = n; k-- > 0;) {
    if (k + 1 < n) x[k] -= l1[k] * x[k + 1];
    if (k + 2 < n) x[k] -= l2[k] * x[k + 2];
  }
  return x;
}

LinePlan planVolumeLines(const std::vector<LinePart>& parts, const LineSetting& s) {
  LinePlan out;
  if (parts.empty() || s.end <= 0) return out;
  // Per style: the phrase's rise and its close, the contour (dB an octave), a long note's own, the
  // leaned dissonance, the band's fullness.
  struct Size { double up, down, contour, note, lean, busy; };
  static const Size kSize[] = {{1.2, 1.0, 1.5, 1.6, 1.0, 1.0},    // Baroque
                               {2.6, 2.2, 2.5, 1.6, 1.0, 2.0},    // Classical
                               {4.2, 3.4, 3.5, 2.4, 1.2, 3.0},    // Romantic
                               {2.2, 1.8, 2.5, 2.0, 0.6, 2.0},    // jazz
                               {2.0, 1.6, 2.0, 1.4, 0.5, 2.5},    // pop
                               {2.2, 1.8, 2.2, 1.6, 1.2, 1.0}};   // a Baroque solo on a bow (PJ_BAROQUE_BOW)
  const Size z = kSize[std::clamp(s.style, 0, 5)];
  static const double kArc = knob("PJ_LINE_ARC", 1), kContour = knob("PJ_LINE_CONTOUR", 1), kNote = knob("PJ_LINE_NOTE", 1),
                      kLean = knob("PJ_LINE_LEAN", 1), kBase = knob("PJ_LINE_BASE", 1), kFollow = knob("PJ_LINE_FOLLOW", 0.65),
                      kUnder = knob("PJ_LINE_UNDER", 1.0), kFore = knob("PJ_LINE_FORE", 1.25), kSlowT = knob("PJ_LINE_SLOW", 3.0), kFastT = knob("PJ_LINE_FAST", 1.4);
  const long g = std::max(1L, long(s.div) / 8);
  const size_t N = size_t(s.end / g) + 2;
  const double h = s.quarter * double(g) / s.div;  // (s a step)
  const double slowT = std::clamp(kSlowT * s.quarter, 1.2, 4.0) / h, fastT = std::clamp(kFastT * s.quarter, 0.4, 1.2) / h;
  const size_t nbars = size_t(s.end / s.bar) + 1;

  // --- Who is in the foreground, bar by bar: the highest line that moves.
  const size_t P = parts.size();
  std::vector<std::vector<double>> score(P, std::vector<double>(nbars, -1e9));
  for (size_t p = 0; p < P; ++p) {
    std::vector<double> dur(nbars, 0), key(nbars, 0), on(nbars, 0), chords(nbars, 0);
    int lastKey = -1;
    for (const LineWish& x : parts[p].notes) {
      const size_t b0 = size_t(x.on / s.bar), b1 = std::min(nbars - 1, size_t(std::max(x.on, x.off - 1) / s.bar));
      on[b0] += x.key != lastKey;
      chords[b0] += x.chord;
      lastKey = x.key;
      for (size_t b = b0; b <= b1; ++b) {
        const double d = double(std::min(x.off, long(b + 1) * s.bar) - std::max(x.on, long(b) * s.bar));
        dur[b] += d;
        key[b] += d * x.key;
      }
    }
    for (size_t b = 0; b < nbars; ++b)
      if (dur[b] > 0.1 * double(s.bar))
        score[p][b] = (key[b] / dur[b] - 60) / 12 + 0.7 * std::log2(1 + on[b]) - 1.2 * std::min(1.0, chords[b] / std::max(1.0, on[b]));
  }
  out.foreground.assign(nbars, -1);
  {
    int cur = -1;
    for (size_t b = 0; b < nbars; ++b) {
      auto sc = [&](int p) {
        double v = 0, n = 0;
        for (size_t q = b; q < std::min(nbars, b + 2); ++q) if (score[size_t(p)][q] > -1e8) v += score[size_t(p)][q], ++n;
        return score[size_t(p)][b] < -1e8 ? -1e9 : v / std::max(1.0, n);
      };
      int best = -1;
      for (int p = 0; p < int(P); ++p) if (sc(p) > -1e8 && (best < 0 || sc(p) > sc(best))) best = p;
      if (best >= 0 && (cur < 0 || sc(cur) < -1e8 || sc(best) > sc(cur) + 0.6)) {
        out.handovers += cur >= 0 && cur != best;
        cur = best;
      }
      out.foreground[b] = cur;
    }
  }
  auto fore = [&](size_t p, long t) { return out.foreground[std::min(nbars - 1, size_t(std::max(0L, t) / s.bar))] == int(p); };

  // --- The conductor's goals (an orchestra's): in each phrase, the goal of the line in the foreground for
  // most of it (the tune that moves, not a held descant above it), chosen as a part's own goal is: high,
  // long, on a strong beat, a dissonance, past the middle. Where none moves, the director's (s.goals).
  std::vector<long> condGoal = s.goals;
  condGoal.resize(s.phrases.size(), -1);
  if (s.conductor > 0)
    for (size_t q = 0; q < s.phrases.size(); ++q) {
      const long ps0 = s.phrases[q].first, pe0 = s.phrases[q].second;
      std::vector<int> votes(P, 0);
      for (long t = ps0; t < pe0; t += s.bar) { const int f = out.foreground[std::min(nbars - 1, size_t(t / s.bar))]; if (f >= 0) ++votes[size_t(f)]; }
      const size_t f = size_t(std::max_element(votes.begin(), votes.end()) - votes.begin());
      if (votes[f] == 0) continue;
      const std::vector<LineWish>& nt = parts[f].notes;
      double top = -1e9, lo = 1e9;
      for (const LineWish& x : nt) if (x.on >= ps0 && x.on < pe0) top = std::max(top, double(x.key)), lo = std::min(lo, double(x.key));
      if (top < lo) continue;
      const double len = double(std::max(1L, pe0 - ps0));
      double best = -1e9;
      for (const LineWish& x : nt) {
        if (x.on < ps0 || x.on >= pe0) continue;
        const double u = double(x.on - ps0) / len;
        const double sc = 1.6 * (x.key - lo) / std::max(5.0, top - lo) + 0.35 * std::log2(std::max(0.25, double(x.off - x.on) / s.div)) +
                          0.4 * x.weight + 0.4 * x.diss - 2.2 * (u - 0.62) * (u - 0.62) - (u < 0.15 ? 0.6 : 0.0);
        if (sc > best) best = sc, condGoal[q] = x.on;
      }
    }
  // (the conductor's arc, where it has one inside a phrase, peaks at that goal: within the phrase's middle)
  std::vector<std::pair<long, double>> base = s.base;
  if (s.conductor > 0 && s.style != 0) {
    for (size_t q = 0; q < s.phrases.size(); ++q) {
      const long ps0 = s.phrases[q].first, pe0 = s.phrases[q].second;
      if (condGoal[q] < 0 || pe0 - ps0 < 8) continue;
      const long at = std::clamp(condGoal[q], ps0 + (pe0 - ps0) / 4, pe0 - (pe0 - ps0) / 8);
      for (auto& b : base) if (b.first > ps0 && b.first < pe0 - 1) b.first = at;
    }
    std::stable_sort(base.begin(), base.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  }

  // --- Each part's wishes.
  std::vector<std::vector<double>> slow(P), fast(P);
  std::vector<int> goals(P, 0), shaped(P, 0);
  for (size_t p = 0; p < P; ++p) {
    const LinePart& part = parts[p];
    const std::vector<LineWish>& nt = part.notes;
    std::vector<double> ys(N, 0), ws(N, 0.01), yf(N, 0), wf(N, 0.01);  // (a rest: hardly any wish, the line going on)
    Rng rng(streamSeed(Stream::kVolumeLine, uint32_t(part.ch)));
    double keyMean = 0, keyW = 0;
    for (const LineWish& x : nt) { keyMean += double(x.off - x.on) * x.key; keyW += double(x.off - x.on); }
    keyMean /= std::max(1.0, keyW);
    // Its phrases: the piece's, and its own between its rests of a beat or more.
    auto phraseOf = [&](long t) {
      int a = -1;
      for (size_t q = 0; q < s.phrases.size() && s.phrases[q].first <= t; ++q) a = int(q);
      return a;
    };
    // The phrases gathered into periods of about eight bars (or to a rest of a bar): each has a phrase it
    // goes to (the highest, the later of two alike), the others on the way there or back.
    struct Phr { size_t a, b; long s, e; double top; int period = 0; double at = 0; bool closes = false; int said = 0; };
    std::vector<Phr> ps;
    for (size_t a = 0; a < nt.size();) {
      size_t b = a + 1;
      const int ph = phraseOf(nt[a].on);
      long sounding = nt[a].off;
      while (b < nt.size() && nt[b].on - sounding < s.div && phraseOf(nt[b].on) == ph) { sounding = std::max(sounding, nt[b].off); ++b; }
      double top = -1e9;
      for (size_t i = a; i < b; ++i) top = std::max(top, double(nt[i].key));
      ps.push_back({a, b, nt[a].on, sounding, top});
      a = b;
    }
    for (size_t f = 0, per = 0; f < ps.size(); ++per) {
      size_t l = f + 1;
      while (l < ps.size() && ps[l].s - ps[l - 1].e < s.bar && ps[l].e - ps[f].s <= 8 * s.bar + s.bar / 2) ++l;
      size_t pk = f;
      for (size_t q = f; q < l; ++q)
        if (ps[q].top - (double(q - f) / double(l - f) < 0.3 && l - f > 2 ? 2 : 0) >= ps[pk].top - (double(pk - f) / double(l - f) < 0.3 && l - f > 2 ? 2 : 0)) pk = q;
      for (size_t q = f; q < l; ++q) {
        ps[q].period = int(per);
        ps[q].at = q <= pk ? (pk > f ? double(q - f) / double(pk - f) : 1.0) : 1 - 0.8 * double(q - pk) / double(std::max<size_t>(1, l - 1 - pk));
        ps[q].closes = q + 1 == l;
      }
      f = l;
    }
    // (a phrase said again, its keys and rhythm the same: never the same line twice. Again at once or later:
    // the second smaller and softer (Baroque, Classical), or larger (Romantic, pop: it insists); the third back.)
    static const double kAgain = knob("PJ_LINE_AGAIN", 1);
    for (size_t q = 1; q < ps.size(); ++q)
      for (size_t r = q; r-- > 0 && q - r <= 16;) {
        if (ps[q].b - ps[q].a != ps[r].b - ps[r].a || ps[q].b - ps[q].a < 4) continue;
        bool same = true;
        for (size_t i = 0; i < ps[q].b - ps[q].a && same; ++i) {
          const LineWish &x = nt[ps[q].a + i], &y = nt[ps[r].a + i];
          same = x.key == y.key && std::labs((x.on - ps[q].s) - (y.on - ps[r].s)) < s.div / 8;
        }
        if (same) { ps[q].said = ps[r].said + 1; break; }
      }
    for (const Phr& phr : ps) {
      const double again = phr.said % 2 == 0 ? 0.0 : kAgain * (s.style == 2 || s.style == 4 ? 1.0 : -1.0);
      const size_t a = phr.a, b = phr.b;
      const long sounding = phr.e;
      const long s0 = nt[a].on, e0 = sounding;
      const double len = double(std::max(1L, e0 - s0));
      // The goal: high, long, on a strong beat, a dissonance, past the middle.
      double top = -1e9, lo = 1e9;
      for (size_t i = a; i < b; ++i) top = std::max(top, double(nt[i].key)), lo = std::min(lo, double(nt[i].key));
      size_t goal = a;
      double best = -1e9;
      for (size_t i = a; i < b; ++i) {
        const double u = double(nt[i].on - s0) / len;
        const double sc = 1.6 * (nt[i].key - lo) / std::max(5.0, top - lo) + 0.35 * std::log2(std::max(0.25, double(nt[i].off - nt[i].on) / s.div)) +
                          0.4 * nt[i].weight + 0.4 * nt[i].diss - 2.2 * (u - 0.62) * (u - 0.62) - (u < 0.15 && b - a > 3 ? 0.6 : 0.0);
        if (sc > best) best = sc, goal = i;
      }
      // (an orchestra's: drawn to the conductor's goal, the note sounding there or the nearest, PJ_LINE_CONDGOAL)
      static const double kCondGoal = knob("PJ_LINE_CONDGOAL", 4);
      const int cp = phraseOf(s0);
      const long cg = s.conductor > 0 && cp >= 0 && size_t(cp) < condGoal.size() ? condGoal[size_t(cp)] : -1;
      if (cg >= s0 && cg < e0) {
        best = -1e9;
        for (size_t i = a; i < b; ++i) {
          const double u = double(nt[i].on - s0) / len;
          const double sc = 1.6 * (nt[i].key - lo) / std::max(5.0, top - lo) + 0.35 * std::log2(std::max(0.25, double(nt[i].off - nt[i].on) / s.div)) +
                            0.4 * nt[i].weight + 0.4 * nt[i].diss - 2.2 * (u - 0.62) * (u - 0.62) - (u < 0.15 && b - a > 3 ? 0.6 : 0.0);
          const double dist = nt[i].on <= cg && cg < nt[i].off ? 0.0 : double(std::min(std::labs(nt[i].on - cg), std::labs(nt[i].off - cg))) / s.div;
          const double v = sc + s.conductor * kCondGoal * std::exp(-dist * dist);
          if (v > best) best = v, goal = i;
        }
      }
      goals[p] += b - a >= 3;
      const double size = (1 + 0.22 * again) * kArc * part.size * std::sqrt(std::clamp(len / (4.0 * double(s.bar)), 0.1, 1.2)) * (0.55 + 0.45 * phr.at) *
                          std::clamp(1 + (top - keyMean) / 24, 0.75, 1.3);
      const double up = z.up * size, down = z.down * size * (phr.closes ? 1.0 : 0.35);
      const long gt = nt[goal].on, ge = std::min(e0, std::max(gt + 1, long(gt + 0.5 * double(nt[goal].off - gt))));
      for (size_t k = size_t(s0 / g); k < N && long(k) * g < e0; ++k) {
        const long t = long(k) * g;
        double v;
        // (growing late: little at first; after the goal a held moment, then eased away)
        if (t < gt) { const double u = std::max(0.0, double(t - s0) / double(std::max(1L, gt - s0))); v = -0.35 * up + 1.35 * up * std::pow(u, 1.4); }
        else if (t <= ge) v = up;
        else { const double u = std::clamp(double(t - ge) / double(std::max(1L, e0 - ge)), 0.0, 1.0); v = up - (up + down) * std::pow(u, 1.25); }
        // (the period's own rise and fall, phrase by phrase)
        v += kArc * part.size * 0.55 * z.up * (phr.at - 0.5) + 0.8 * again;
        ys[k] += v + kBase * 1.5 * std::clamp((top - keyMean - 7) / 7, -1.0, 1.0) * 0.5;
        ws[k] = 1;
      }
      // The gestures. (what a long note has grown to is let go over the next beat and a half, not at once)
      double carry = 0;
      long carryFrom = -1;
      for (size_t i = a; i < b; ++i) {
        const LineWish& x = nt[i];
        const double dur = double(x.off - x.on), beats = dur / s.div, sec = beats * s.quarter;
        // (the contour: against the line's own last two bars or so)
        double near = 0, nw = 0;
        for (size_t q = a; q < b; ++q) {
          const double d = std::exp(-std::abs(double(nt[q].on - x.on)) / (1.2 * double(s.bar))) * double(nt[q].off - nt[q].on);
          near += d * nt[q].key;
          nw += d;
        }
        double v = kContour * part.size * std::clamp(z.contour - 0.8 * part.slope, -1.5, z.contour) * std::clamp((x.key - near / std::max(1e-9, nw)) / 12, -0.8, 0.8);
        v += kLean * (z.lean * x.diss - (x.resolves ? 0.9 * z.lean : 0.0));
        // Repeated notes go to what they are repeated for.
        size_t r0 = i;
        while (r0 > a && nt[r0 - 1].key == x.key) --r0;
        size_t r1 = i;
        while (r1 + 1 < b && nt[r1 + 1].key == x.key) ++r1;
        if (r1 - r0 >= 2 && !x.chord) v += 0.5 * z.contour * part.size * (double(i - r0) / double(r1 - r0) - 0.5);
        // A long note's own course.
        const bool bound = i + 1 < b && nt[i + 1].on - x.off < s.div / 4;
        const bool lng = beats >= 1.0 && sec >= 0.6 && !x.chord && part.melodic;
        const double depth = lng ? kNote * z.note * std::clamp((sec - 0.4) / 1.0, 0.3, 1.2) * (fore(p, x.on) ? 1.0 : 0.4) * (1 + 0.25 * rng.sym()) : 0.0;
        const double peak = 0.5 + 0.12 * rng.sym();
        int kind = 3;  // out and back
        if (i == goal) kind = 1;                                         // arriving
        else if (i + 1 == b || x.last) kind = 2;                         // coming away
        else if (bound && (nt[i + 1].key > x.key || i < goal)) kind = 0;  // going to
        shaped[p] += lng;
        for (size_t k = size_t((x.on + g - 1) / g); k < N && long(k) * g < x.off; ++k) {
          const double u = double(long(k) * g - x.on) / dur;
          double q = 0;
          if (lng) {
            if (kind == 0) q = smoothStep(0.3, 1, u) - 0.25;
            else if (kind == 1) q = 0.8 * smoothStep(0, 0.45, u) - 0.5 * smoothStep(0.8, 1, u);
            else if (kind == 2) q = -1.1 * smoothStep(0.55, 1, u);
            else q = (u < peak ? smoothStep(0, peak, u) : 1 - 1.1 * smoothStep(peak, 1, u)) - 0.3;
          }
          const double file = x.fileDb + (x.fileEndDb - x.fileDb) * u, own = x.ownDb + (x.ownEndDb - x.ownDb) * u;
          const double c = carryFrom >= 0 ? carry * (1 - smoothStep(0, 1, double(long(k) * g - carryFrom) / (1.5 * s.div))) : 0.0;
          const double wish = v + depth * q + c + file + own, wt = x.chord ? 0.5 : 1.0;
          yf[k] = wf[k] > 0.1 ? (yf[k] * wf[k] + wish * wt) / (wf[k] + wt) : wish;
          wf[k] = (wf[k] > 0.1 ? wf[k] : 0.0) + wt;
        }
        if (lng) { carry = depth * (kind == 0 ? 0.75 : kind == 1 ? 0.3 : kind == 2 ? 0.0 : -0.4); carryFrom = x.off; }
        else if (carryFrom >= 0 && x.off - carryFrom > 1.5 * s.div) carryFrom = -1;
      }
    }
    for (double& w : wf) w = std::min(1.0, w);
    slow[p] = smoothLine(ys, ws, slowT);
    fast[p] = smoothLine(yf, wf, fastT);
  }

  // --- Together: the foreground's slow line, handed on; the others mostly with it, a little under.
  std::vector<double> yc(N, 0), wc(N, 0);
  for (size_t k = 0; k < N; ++k) {
    const int f = out.foreground[std::min(nbars - 1, size_t(long(k) * g / s.bar))];
    if (f >= 0) yc[k] = slow[size_t(f)][k], wc[k] = 1;
  }
  const std::vector<double> common = smoothLine(yc, wc, slowT);
  // Unison & octave-doubled line equal balance (PJ_DIRECTOR_UNISON_EVEN=1, OrchestraReview Together #5):
  // when a part doubles the foreground part in unison or exact octave (same pitch class, co-onset within
  // a quarter beat, e.g. Beethoven op. 18/1 opening), give it equal foreground status so Violin II / Viola /
  // Cello are not artificially ducked by s.under (-2.5 dB) under Violin I; 0 restores prior foreground share.
  static const bool kUnisonEven = knob("PJ_DIRECTOR_UNISON_EVEN", 1) > 0;
  auto noteAt = [&](size_t pi, long t) -> const LineWish* {
    const auto& v = parts[pi].notes;
    auto it = std::upper_bound(v.begin(), v.end(), t, [](long tk, const LineWish& w) { return tk < w.on; });
    if (it != v.begin()) {
      const LineWish& w = *std::prev(it);
      if (w.on <= t && t < w.off) return &w;
    }
    return nullptr;
  };
  const long coWin = std::max(1L, long(s.div / 4));
  for (size_t p = 0; p < P; ++p) {
    // (how far it is in the foreground: a smooth share, a bar to change)
    std::vector<double> yh(N, 0), wh(N, 1);
    for (size_t k = 0; k < N; ++k) {
      const long t = long(k) * g;
      bool isFore = fore(p, t);
      if (!isFore && kUnisonEven) {
        const int fg = out.foreground[std::min(nbars - 1, size_t(t / s.bar))];
        if (fg >= 0 && fg != int(p)) {
          const LineWish* wp = noteAt(p, t);
          const LineWish* wf = noteAt(size_t(fg), t);
          if (wp && wf && (wp->key % 12) == (wf->key % 12) && std::labs(wp->on - wf->on) <= coWin) isFore = true;
        }
      }
      yh[k] = isFore ? 1 : 0;
    }
    const std::vector<double> share = smoothLine(yh, wh, 1.0 * double(s.bar) / g);
    PlannedLine pl;
    pl.ch = parts[p].ch;
    pl.goals = goals[p];
    pl.shaped = shaped[p];
    for (size_t k = 0; k < N; ++k) {
      const long t = long(k) * g;
      const double f = std::clamp(share[k], 0.0, 1.0);
      // (the tune's line the larger, PJ_LINE_FORE; those who go with it as before, not one big swell of all)
      const double big = 1 + f * (kFore - 1);
      // (an orchestra's accompaniment follows the tune's line the more: PJ_LINE_CONDFOLLOW)
      static const double kCondFollow = knob("PJ_LINE_CONDFOLLOW", 0.9);
      const double follow = kFollow + (std::max(kFollow, kCondFollow) - kFollow) * std::clamp(s.conductor, 0.0, 1.0);
      const double own = slow[p][k], acc = follow * common[k] + (1 - follow) * own - (s.under >= 0 ? s.under : kUnder);
      const double v = f * (big * own + 0.5) + (1 - f) * acc + (0.6 + 0.4 * f) * big * fast[p][k] + lineAt(base, t) +
                       kBase * z.busy * std::clamp(lineAt(s.busy, t), -1.5, 1.5) / 1.5;
      pl.db.push_back({t, float(std::clamp(v, -9.0, 8.0))});
    }
    out.parts.push_back(std::move(pl));
  }
  return out;
}

int holdUnderVibrato(std::vector<std::pair<double, float>>& line, const std::vector<VibHold>& notes, double dt) {
  if (line.size() < 2) return 0;
  // (sampled evenly, held where it would sink, then smoothed again)
  const double t0 = line.front().first, t1 = line.back().first;
  const size_t n = size_t((t1 - t0) / dt) + 2;
  std::vector<double> y(n), w(n, 1.0);
  size_t k = 0;
  for (size_t i = 0; i < n; ++i) {
    const double t = t0 + double(i) * dt;
    while (k + 1 < line.size() && line[k + 1].first <= t) ++k;
    y[i] = line[k].second;
    if (k + 1 < line.size() && t > line[k].first)
      y[i] += (line[k + 1].second - line[k].second) * (t - line[k].first) / std::max(1e-9, line[k + 1].first - line[k].first);
  }
  int held = 0;
  for (const VibHold& v : notes) {
    const double len = v.off - v.on;
    if (v.delay < 0 || len < v.delay + 0.5) continue;  // (no vibrato to speak of)
    const double until = std::min(v.off - 0.12 * len, v.on + v.delay + 0.4 + 3 / std::max(3.0, v.rate));
    const long a = std::max(0L, long(std::ceil((v.on + 0.05 - t0) / dt))), b = std::min(long(n) - 1, long((until - t0) / dt));
    double mx = -1e9, lost = 0, gap = 0;
    for (long i = a; i <= b; ++i) {
      mx = std::max(mx, y[size_t(i)]);
      gap = mx - y[size_t(i)];
      lost = std::max(lost, gap);
      y[size_t(i)] = mx;
      w[size_t(i)] = 4;
    }
    if (lost <= 0) continue;
    held += lost > 0.005;
    // (what it was held above its course is given back over the rest of the note and 0.3 s after)
    const double back = std::max(0.4, v.off + 0.3 - until);
    for (long i = b + 1; i < long(n) && double(i - b) * dt < back; ++i) y[size_t(i)] += gap * (1 - smoothStep(0, 1, double(i - b) * dt / back));
  }
  const std::vector<double> x = smoothLine(y, w, 0.30 / dt);
  line.clear();
  for (size_t i = 0; i < n; ++i) line.push_back({t0 + double(i) * dt, float(x[i])});
  return held;
}

bool windLoudness(const char* inst, int key, double breath, double& db, double& midDb) {
  // (a brass ff form on, lipcontact.h brassFF: its own map, "NAME+ff", measured with it, where there is one)
  char ff[48] = "";
  if (const FFForm* ffForm = brassFFByName(inst)) {
    const char* const base = ffForm->inst;
    if (std::strlen(base) < sizeof ff - 4) {
      std::strcpy(ff, base);
      std::strcat(ff, "+ff");
      for (const LineMap& m : kLineMaps)
        if (std::strcmp(m.inst, ff) == 0) { inst = ff; break; }
    }
  }
  for (const LineMap& m : kLineMaps) {
    if (std::strcmp(m.inst, inst) != 0) continue;
    const double x = std::clamp((breath - kLineMapBreathLo) / kLineMapBreathStep, 0.0, double(kLineMapBreaths - 1));
    const int a = std::min(kLineMapBreaths - 2, int(x));
    const float* r = m.row(key);
    db = r[a] + (r[a + 1] - r[a]) * (x - a);
    midDb = r[kLineMapBreaths / 2];
    return true;
  }
  return false;
}

}  // namespace pajupilli
