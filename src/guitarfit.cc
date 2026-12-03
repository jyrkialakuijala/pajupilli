#include "guitarfit.h"
#include "gtrtune.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"

namespace pajupilli {
namespace {

constexpr int kS = Guitar::kStrings;
constexpr OpenStrings kOpen{};  // (the part's tuning and capo, src/gtrtune.h planTuning(); standard unless one is in force)

struct Option { int string, fret, n, string2, fret2, midi; double cost; };  // (string -1: left out)
struct Held { int note = -1, fret = 0; bool hand = false; };                // what a string sounds, whether the left hand stops it
struct Way {
  double cost = 0;
  double hand = 4;
  Held str[kS];
  int back = -1;                      // the way before (in the pool)
  std::vector<std::pair<int, Option>> put;  // this group's notes
  std::vector<std::pair<int, double>> cuts; // notes let go early, when
};

// The strings for a glide from key a down to b, the fewest, the hand in the middle of the neck if it can be.
double cover(int a, int b, int last, int frets, std::vector<FitGliss::Part>* out) {
  double best = 1e9;
  std::vector<FitGliss::Part> got;
  for (int s = last - 1; s >= 0; --s) {
    const int f = a - kOpen[s];
    if (f < 2 || f > frets) continue;
    const int to = std::max(b, kOpen[s] + 1);
    double c = 1 + (last < kS ? 0.08 * (last - s) : 0.0) + 0.02 * std::fabs(0.5 * (f + to - kOpen[s]) - 9);
    std::vector<FitGliss::Part> rest;
    if (to > b) c += cover(to - 1, b, s, frets, &rest);
    if (c >= best) continue;
    best = c;
    got.assign(1, {s, a, to, 0, 0, 0});
    got.insert(got.end(), rest.begin(), rest.end());
  }
  *out = got;
  return best;
}

}  // namespace

std::vector<FitGliss> findGlissandi(const std::vector<FitNote>& notes, const GuitarSpec& spec) {
  static const int kMin = int(knob("PJ_FIT_GLISSMIN", 7));
  static const bool kOn = knob("PJ_FIT_GLISS", 1) > 0;
  std::vector<FitGliss> out;
  if (!kOn) return out;
  const auto under = [](int k) {  // (the white key below a white key; -1: a black one)
    static const int kDown[12] = {1, 0, 2, 0, 2, 1, 0, 2, 0, 2, 0, 2};
    const int d = kDown[k % 12];
    return d ? k - d : -1;
  };
  const int N = int(notes.size());
  std::vector<char> used(notes.size(), 0);
  for (int i = 0; i < N; ++i) {
    if (used[i] || under(notes[i].key) < 0) continue;
    std::vector<int> run{i};
    for (;;) {
      const FitNote& x = notes[run.back()];
      int next = -1;
      for (int j = run.back() + 1; j < N && notes[j].t - x.t <= 0.12; ++j)
        if (!used[j] && notes[j].t - x.t > 0.003 && notes[j].key == under(x.key)) { next = j; break; }
      if (next < 0 || under(notes[next].key) < 0) break;
      run.push_back(next);
    }
    const int n = int(run.size());
    if (n < kMin) continue;
    // (A glissando, not a scale: 75 ms a key at most, on the whole.)
    const double T = notes[run.back()].t - notes[i].t;
    if (T / (n - 1) > 0.075) continue;
    FitGliss g;
    g.notes = run;
    const int a = notes[i].key, b = notes[run.back()].key, top = kOpen[kS - 1] + spec.frets, low = kOpen[0] + 1;
    g.first = a <= top;
    g.last = b >= low;
    const int from = std::min(a, top), to = std::max(b, low);
    if (from - to < 5) continue;
    if (cover(from, to, kS, spec.frets, &g.parts) > 1e8 || g.parts.empty()) continue;
    const auto at = [&](double key) { return notes[i].t + T * (a - key) / (a - b); };
    double vel = 0;
    for (int j : run) vel = std::max(vel, double(notes[j].vel));
    for (FitGliss::Part& p : g.parts) {
      p.t = at(p.from);
      p.off = at(p.to > b && &p != &g.parts.back() ? p.to - 1 : p.to);
      p.vel = std::clamp(int(std::lround(0.5 * (vel + notes[i].vel))), 1, 127);
    }
    for (int j : run) used[j] = 1;
    out.push_back(std::move(g));
  }
  return out;
}

std::vector<FitPlace> fitGuitar(const std::vector<FitNote>& notes, const GuitarSpec& spec, std::string* say) {
  static const int kBeam = int(std::clamp(knob("PJ_FIT_BEAM", 64), 1.0, 400.0));
  static const double kDrop = knob("PJ_FIT_DROP", 1.0), kCut = knob("PJ_FIT_CUT", 0.6), kHarm = knob("PJ_FIT_HARM", 1.0);
  const int top = kOpen[kS - 1] + spec.frets, N = int(notes.size());
  std::vector<FitPlace> out(notes.size());
  for (int i = 0; i < N; ++i) { out[i].t = notes[i].t; out[i].key = out[i].midi = notes[i].key; }
  if (!N) return out;
  double vm = 0;
  for (const FitNote& n : notes) vm += n.vel / double(N);
  // The onsets.
  std::vector<std::vector<int>> groups;
  for (int i = 0; i < N; ++i) {
    if (groups.empty() || notes[i].t - notes[groups.back()[0]].t > 0.03) groups.push_back({});
    groups.back().push_back(i);
  }
  // How much each note is heard: the top of what sounds with it, the bottom, between.
  std::vector<double> weight(notes.size());
  for (size_t gi = 0; gi < groups.size(); ++gi) {
    std::vector<int>& g = groups[gi];
    std::sort(g.begin(), g.end(), [&](int a, int b) { return notes[a].key < notes[b].key; });
    // (the notes of 0.6 s before still held count too: a moving inner part under a held melody is inner)
    int hi = notes[g.back()].key, lo = notes[g.front()].key;
    for (size_t b = gi; b-- > 0 && notes[groups[b][0]].t > notes[g[0]].t - 4;)
      for (int j : groups[b])
        if (notes[j].off > notes[g[0]].t + 0.08) { hi = std::max(hi, notes[j].key); lo = std::min(lo, notes[j].key); }
    for (size_t k = 0; k < g.size(); ++k) {
      const FitNote& x = notes[g[k]];
      double w = k + 1 == g.size() ? (x.key >= hi ? 10.0 : 6.0) : k == 0 ? (x.key <= lo ? 6.0 : 4.0) : 3.0;
      if (g.size() == 1 && x.key < hi) w = x.key <= lo ? 6.0 : 5.0;
      for (size_t j = 0; j < g.size(); ++j)
        if (j != k && k + 1 < g.size() && (notes[g[j]].key - x.key) % 12 == 0) { w -= k == 0 ? 0.8 : 1.6; break; }
      if (k > 0 && k + 1 < g.size() && (x.key - notes[g[0]].key) % 12 == 7) w -= 0.8;
      w *= std::clamp(std::sqrt(x.vel / std::max(1.0, vm)), 0.6, 1.3);
      if (x.off - x.t < 0.09) w *= 0.85;
      weight[g[k]] = w;
    }
  }
  const auto inner = [&](const Way& w, int s) { return w.str[s].note >= 0 ? weight[w.str[s].note] : 0.0; };
  // What cutting a held note costs, at t.
  const auto cutCost = [&](const Way& w, int s, double t) {
    const int j = w.str[s].note;
    if (j < 0) return 0.0;
    const double left = notes[j].off - t;
    if (left < 0.06) return 0.0;
    return kCut * inner(w, s) * std::clamp(left / std::max(0.35, notes[j].off - notes[j].t), 0.15, 1.0) * 0.9;
  };
  std::vector<Way> pool(1);
  std::vector<int> beam{0};
  double tPrev = -10;
  for (const std::vector<int>& g : groups) {
    const double t = notes[g[0]].t, gap = t - tPrev;
    tPrev = t;
    // The notes' order: the top, the bottom, then down from the top.
    std::vector<int> order{g.back()};
    if (g.size() > 1) order.push_back(g.front());
    for (size_t k = g.size() - 1; k-- > 1;) order.push_back(g[k]);
    std::vector<Way> grown;
    for (int bi : beam) {
      std::vector<Way> part(1, pool[bi]);
      part[0].back = bi;
      part[0].put.clear();
      part[0].cuts.clear();
      const double hand0 = part[0].hand;
      for (int s = 0; s < kS; ++s)
        if (part[0].str[s].note >= 0 && notes[part[0].str[s].note].off <= t + 0.03) part[0].str[s] = Held{};
      int nth = 0;
      for (int i : order) {
        const FitNote& x = notes[i];
        std::vector<Option> opts;
        opts.push_back({-1, 0, 0, -1, 0, x.key, x.string >= 0 ? 60.0 : kDrop * weight[i]});
        const auto fretted = [&](int midi, double extra) {
          for (int s = 0; s < kS; ++s) {
            const int f = midi - kOpen[s];
            if (f < 0 || f > spec.frets) continue;
            opts.push_back({s, f, 0, -1, 0, midi, extra + (f > 14 ? 0.06 * (f - 14) : 0.0)});
          }
        };
        if (x.string >= 0) opts.push_back({x.string, x.key - kOpen[x.string], 0, -1, 0, x.key, 0});
        else if (x.key >= kOpen[0] && x.key <= top) {
          fretted(x.key, 0);
          if (i == g.front() && g.size() > 1 && x.key < 50) fretted(x.key + 12, 2.5);  // (a bass the hand cannot reach: an octave up)
        }
        else if (x.key < kOpen[0]) {
          int k = x.key;
          while (k < kGuitarReachLo) k += 12;
          if (k < kOpen[0])
            for (int s = 0; s + 1 < kS; ++s)
              for (int u = s + 1; u <= std::min(kS - 1, s + 2); ++u) {
                const int f = k + 12 - kOpen[s], h = k + 19 - kOpen[u];
                if (f < 0 || h < 0 || f > spec.frets || h > spec.frets || (f && h && std::abs(f - h) > 4)) continue;
                opts.push_back({s, f, 0, u, h, k, 0.8});
              }
          fretted(x.key + 12 * ((kOpen[0] - x.key + 11) / 12), 2.0);
        } else fretted(x.key - 12 * ((x.key - top + 11) / 12), 4.0);
        if (x.key >= 64 && x.string < 0)
          for (int s = 0; s < kS; ++s)
            for (int n : {2, 3, 4, 6, 8}) {
              HarmonicSpot h;
              double c = 0;
              if (!harmonicAt(spec, x.key, s, n, hand0, &h, &c)) continue;
              c = kHarm * (1.2 + 0.22 * std::max(0.0, c)) + (x.vel > 110 && x.key <= top ? 0.5 : 0.0);
              if (x.key > top) c *= 0.5;
              if (c < 6) opts.push_back({s, h.fret, n, -1, 0, x.key, c});
            }
        std::vector<Way> next;
        for (const Way& w : part)
          for (const Option& o : opts) {
            Way v;
            double c = o.cost;
            if (o.string < 0) {
              v = w;
              v.cost += c;
              v.put.push_back({i, o});
              next.push_back(std::move(v));
              continue;
            }
            const int use[2] = {o.string, o.string2}, fr[2] = {o.fret, o.fret2};
            bool bad = false;
            for (int j : use)
              if (j >= 0)
                for (const auto& p : w.put) bad = bad || (p.second.string >= 0 && (p.second.string == j || p.second.string2 == j));
            if (bad) continue;
            v = w;
            for (int j = 0; j < 2; ++j) {
              const int s = use[j];
              if (s < 0) continue;
              if (v.str[s].note >= 0) {
                // (The same key again on its string is no loss.)
                if (notes[v.str[s].note].key != x.key) { c += cutCost(v, s, t); }
                if (notes[v.str[s].note].off > t + 0.03) v.cuts.push_back({v.str[s].note, t});
                const int dead = v.str[s].note;
                for (int q = 0; q < kS; ++q) if (v.str[q].note == dead) v.str[q] = Held{};
              }
              v.str[s] = {i, fr[j], fr[j] > 0};
            }
            // The hand: every stopped fret within its reach; what is not, and is not new, is let go.
            int fl = 99, fh = 0;
            const auto span = [&] {
              fl = 99; fh = 0;
              for (int s = 0; s < kS; ++s) if (v.str[s].hand) { fl = std::min(fl, v.str[s].fret); fh = std::max(fh, v.str[s].fret); }
            };
            span();
            while (fh && fh - fl > (fl >= 7 ? 5 : 4)) {
              // (The held string furthest from this note's fret.)
              int out1 = -1, far = -1;
              const int mid = o.fret > 0 ? o.fret : o.fret2;
              for (int s = 0; s < kS; ++s) {
                if (!v.str[s].hand || v.str[s].note == i) continue;
                bool isNew = false;
                for (const auto& p : v.put) isNew = isNew || p.first == v.str[s].note;
                if (isNew) continue;
                const int d = std::abs(v.str[s].fret - mid);
                if (d > far) { far = d; out1 = s; }
              }
              if (out1 < 0) { bad = true; break; }
              c += cutCost(v, out1, t);
              v.cuts.push_back({v.str[out1].note, t});
              const int dead = v.str[out1].note;
              for (int q = 0; q < kS; ++q) if (v.str[q].note == dead) v.str[q] = Held{};
              span();
            }
            if (bad) continue;
            int fingers = 0, atLow = 0;
            for (int s = 0; s < kS; ++s)
              if (v.str[s].hand) { ++fingers; atLow += v.str[s].fret == fl; }
            if (fingers - std::max(0, atLow - 1) > 4) continue;
            if (atLow >= 2 && fingers > 4) c += 0.4;  // (a barre)
            // Where the hand is, how fast it must move.
            if (o.fret > 0 && o.n == 0) {
              const double mv = std::fabs(o.fret - 1.5 - hand0);
              c += 0.10 * mv + (mv > 4 ? 0.12 * (mv - 4) / std::clamp(gap, 0.08, 1.0) : 0.0);
            }
            if (o.n > 0 && o.fret > 0) c += 0.05 * std::fabs(o.fret - hand0);
            // The strings in the pitches' order, as far as they are stopped notes.
            for (int s = 0; s < kS; ++s) {
              if (s == o.string || v.str[s].note < 0 || v.str[s].note == i || o.n > 0) continue;
              if ((s > o.string) != (notes[v.str[s].note].key > x.key)) c += 0.15;
            }
            // (The fifth and sixth string at once, and a stream too quick for the hand.)
            int at = 1;
            for (const auto& p : v.put) at += p.second.string >= 0;
            if (at > 4) c += 1.2;
            if (gap < 0.07) c += 0.6 * nth;
            v.cost += c;
            v.put.push_back({i, o});
            next.push_back(std::move(v));
          }
        ++nth;
        const size_t keep = 14;
        if (next.size() > keep) {
          std::nth_element(next.begin(), next.begin() + keep, next.end(), [](const Way& a, const Way& b) { return a.cost < b.cost; });
          next.resize(keep);
        }
        part = std::move(next);
      }
      for (Way& w : part) {
        double sum = 0;
        int k = 0;
        for (int s = 0; s < kS; ++s) if (w.str[s].hand) { sum += w.str[s].fret; ++k; }
        if (k) w.hand += 0.7 * (sum / k - 1.5 - w.hand);
        w.hand = std::clamp(w.hand, 0.0, 16.0);
        grown.push_back(std::move(w));
      }
    }
    // The best ways kept; of those that leave the strings alike, one.
    std::sort(grown.begin(), grown.end(), [](const Way& a, const Way& b) { return a.cost < b.cost; });
    beam.clear();
    std::vector<size_t> kept;
    for (size_t i = 0; i < grown.size() && int(kept.size()) < kBeam; ++i) {
      bool same = false;
      for (size_t k : kept) {
        bool eq = std::fabs(grown[i].hand - grown[k].hand) < 0.6;
        for (int s = 0; s < kS && eq; ++s) eq = grown[i].str[s].note == grown[k].str[s].note && grown[i].str[s].fret == grown[k].str[s].fret;
        same = same || eq;
      }
      if (!same) kept.push_back(i);
    }
    for (size_t k : kept) { beam.push_back(int(pool.size())); pool.push_back(std::move(grown[k])); }
  }
  int best = beam[0];
  for (int b : beam) if (pool[b].cost < pool[best].cost) best = b;
  int dropped = 0, harm = 0, pinched = 0, cut = 0, folded = 0;
  for (int w = best; w > 0; w = pool[w].back) {
    for (const auto& [i, o] : pool[w].put) {
      FitPlace& p = out[i];
      p.string = o.string; p.fret = o.fret; p.n = o.n; p.midi = o.midi; p.string2 = o.string2; p.fret2 = o.fret2;
      dropped += o.string < 0;
      harm += o.string >= 0 && o.n > 0;
      pinched += o.string2 >= 0;
      folded += o.string >= 0 && o.string2 < 0 && o.midi != notes[i].key;
    }
    for (const auto& [i, t] : pool[w].cuts) { out[i].cut = t; ++cut; }
  }
  int tops = 0;
  for (const std::vector<int>& g : groups) tops += out[g.back()].string < 0;  // (g by key)
  static const bool kDebug = knob("PJ_FIT_DEBUG", 0) > 0;
  if (kDebug)
    for (const FitPlace& p : out)
      std::fprintf(stderr, "    fit %8.3f %3d %s", p.t, p.key, p.string < 0 ? "left out\n" : ""), p.string >= 0 ? std::fprintf(stderr, "s%d f%d%s%s cut %.2f\n", 6 - p.string, p.fret, p.n ? " harmonic" : "", p.string2 >= 0 ? " pinch" : "", p.cut) : 0;
  if (say) {
    char s[300];
    std::snprintf(s, sizeof s, "%d notes laid out on six strings: %d left out (%d of %zu tops), %d as harmonics, %d pinched, %d folded, %d let go early", N, dropped, tops, groups.size(), harm, pinched, folded, cut);
    *say = s;
  }
  return out;
}

}  // namespace pajupilli
