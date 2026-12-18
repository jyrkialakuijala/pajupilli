// The koto's ji, set for the piece (kotoplan.h; research/koto_expressive.md 2, 6.1).
#include "kotoplan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>

#include "knob.h"

namespace pajupilli {
namespace {

// What a note costs on a set of open strings: open 0; pressed a semitone 1, a whole tone 2.5 (the
// harder press, the slower hand); out of reach 20 (a ji moved within the phrase).
constexpr double kOpenCost = 0, kPress1 = 1, kPress2 = 2.5, kAway = 20;
// A string kept as it was is worth this much of a note's cost (the player moves no ji it need not).
constexpr double kKeep = 0.6;
// A breath: the next onset this long after the last (s), or every key up this long before it.
constexpr double kGap = 0.25, kFree = 0.05;
// A move only for so much (cost over the window) per string moved; never sooner than kSettle after
// the last move, unless a note would be out of reach.
constexpr double kMoveCost = 3.0, kSettle = 6.0;
// The window a tuning is chosen for: the breaths from here this long (s). (Not only while the pitches
// fit on 13 strings: a line over three octaves of a major key, tuned phrase by phrase on open
// strings alone, moved five ji at every turn of the line; over the whole window the strings take a
// pentatonic through its range, the scale's other two notes pressed, as players tune for such a part.)
constexpr double kWindow = 30;

const int kHira[13] = {50, 55, 57, 58, 62, 63, 67, 69, 70, 74, 75, 79, 81};

double cost(int p, const std::vector<int>& set) {
  double c = kAway;
  for (int o : set) {
    if (o == p) return kOpenCost;
    if (o == p - 1) c = std::min(c, kPress1);
    else if (o == p - 2) c = std::min(c, kPress2);
  }
  return c;
}

using Hist = std::map<int, double>;  // a folded pitch's weight in a window

double histCost(const Hist& h, const std::vector<int>& set) {
  double c = 0;
  for (const auto& [p, w] : h) c += w * cost(p, set);
  return c;
}

// Thirteen open pitches for the window's notes: greedily the string that saves the most, a string
// the koto already has a little preferred; when every note is open, the rest kept where they were
// (or, fresh, the window's pitch classes in other octaves, then the hirajoshi's).
std::vector<int> solve(const Hist& h, const std::vector<int>* prev) {
  std::vector<int> set;
  std::vector<int> left = prev ? *prev : std::vector<int>();
  while (set.size() < 13) {
    int best = -1;
    double gain = 1e-9;
    const double before = histCost(h, set);
    for (int c = kKotoOpenLo; c <= kKotoOpenHi; ++c) {
      if (std::find(set.begin(), set.end(), c) != set.end()) continue;
      std::vector<int> s2 = set;
      s2.push_back(c);
      double g = before - histCost(h, s2);
      if (g <= 1e-9) continue;
      if (std::find(left.begin(), left.end(), c) != left.end()) g += kKeep;
      if (g > gain) { gain = g; best = c; }
    }
    if (best < 0) break;
    set.push_back(best);
    auto it = std::find(left.begin(), left.end(), best);
    if (it != left.end()) left.erase(it);
  }
  // (every note open: the rest of the strings as they were)
  for (int o : left) {
    if (set.size() >= 13) break;
    set.push_back(o);
  }
  // (fresh: the window's pitch classes an octave away, nearest its middle; then the hirajoshi)
  if (set.size() < 13 && !h.empty()) {
    double mid = 0, wsum = 0;
    for (const auto& [p, w] : h) mid += p * w, wsum += w;
    mid /= wsum;
    std::vector<std::pair<double, int>> cand;
    for (const auto& [p, w] : h)
      for (int o : {-24, -12, 12, 24}) {
        const int q = p + o;
        if (q < kKotoOpenLo || q > kKotoOpenHi || h.count(q)) continue;
        cand.push_back({std::fabs(q - mid) - 0.01 * w, q});
      }
    std::sort(cand.begin(), cand.end());
    for (const auto& [d, q] : cand) {
      if (set.size() >= 13) break;
      if (std::find(set.begin(), set.end(), q) == set.end()) set.push_back(q);
    }
  }
  for (int o : kHira) {
    if (set.size() >= 13) break;
    if (std::find(set.begin(), set.end(), o) == set.end()) set.push_back(o);
  }
  while (set.size() < 13) set.push_back(set.empty() ? 62 : set.back());  // (a unison pair, as strings 1 and 5)
  std::sort(set.begin(), set.end());
  return set;
}

// The traditional tunings (choshi, research/koto_expressive.md 2), each as its scale's steps over its root: the
// first string the root, the second the scale's first step a fourth or more above it, the rest up the scale (the
// hirajoshi on D: D3 G3 A3 Bb3 D4 Eb4 G4 ...). A choshi's own colour is in its presses: the notes between its
// strings pushed up behind the ji, slightly sliding, tighter in tone; a chromatic set of open strings has none.
struct Choshi { const char* name; int steps[5]; };
const Choshi kChoshi[] = {
    {"hirajoshi", {0, 1, 5, 7, 8}}, {"kumoijoshi", {0, 1, 5, 7, 10}}, {"iwatojoshi", {0, 1, 5, 6, 10}},
    {"akebonojoshi", {0, 2, 3, 7, 8}}, {"gakusojoshi", {0, 2, 5, 7, 9}}};
const char* const kRoot[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

std::vector<int> choshiSet(const Choshi& c, int root) {
  auto in = [&](int k) {
    for (int st : c.steps)
      if (((k - root) % 12 + 12) % 12 == st) return true;
    return false;
  };
  std::vector<int> s{root};
  int k = root + 5;
  while (!in(k)) ++k;
  for (; s.size() < 13; ++k)
    if (in(k)) s.push_back(k > kKotoOpenHi ? k - 12 : k);
  return s;
}

// The window's notes on a choshi (any root; with one or two ji moved for the piece, each move costed as a
// retuning's), when one reaches every note and leaves at most PJ_KOTO_CHOSHI of them (by weight) pressed: the
// cheapest such. A choshi player keeps the instrument's voice; a part too chromatic for any (over the share, or a
// note out of reach) gets the greedy set (solve). PJ_KOTO_CHOSHI 0.3 (0: the greedy set always, as before
// 2026-12-13: the review's hirajoshi phrase with five passing tones was tuned chromatically, 0 % pressed; now
// kumoijoshi on D, 28 % pressed).
bool choshi(const Hist& h, std::vector<int>* out, std::string* name) {
  // (PJ_KOTO_CHOSHI_PREF=1, OrchestraReview World #9: raise default foreign-tone press share to 0.38
  // so melodies with a handful of passing tones stay in traditional choshi with oshide; 0 restores 0.30.)
  static const bool kPref = knob("PJ_KOTO_CHOSHI_PREF", 1) > 0;
  static const double kShare = knob("PJ_KOTO_CHOSHI", kPref ? 0.38 : 0.30);
  if (kShare <= 0 || h.empty()) return false;
  double wsum = 0;
  for (const auto& [p, w] : h) wsum += w;
  auto judge = [&](const std::vector<int>& s, double* c, bool* ok) {
    double pw = 0;
    *c = 0;
    *ok = true;
    for (const auto& [p, w] : h) {
      const double k = cost(p, s);
      *c += w * k;
      if (k >= kAway) *ok = false;
      else if (k > 0) pw += w;
    }
    *ok = *ok && pw <= kShare * wsum;
  };
  double best = 1e18;
  bool found = false;
  for (const Choshi& ch : kChoshi)
    for (int r = 0; r < 12; ++r) {
      std::vector<int> s = choshiSet(ch, kKotoOpenLo + r);
      for (int mv = 0; mv <= 2; ++mv) {
        double c;
        bool ok;
        judge(s, &c, &ok);
        if (ok && c + kMoveCost * mv < best) {
          best = c + kMoveCost * mv;
          *out = s;
          *name = std::string(ch.name) + " on " + kRoot[r] + (mv ? (mv == 1 ? ", one ji moved" : ", two ji moved") : "");
          found = true;
        }
        if (mv == 2) break;
        // (the one move that saves the most: a string to a pitch it lacks)
        double bc = 1e18;
        std::vector<int> bs;
        for (int i = 0; i < 13; ++i)
          for (int q = kKotoOpenLo; q <= kKotoOpenHi; ++q) {
            if (std::find(s.begin(), s.end(), q) != s.end()) continue;
            std::vector<int> s2 = s;
            s2[i] = q;
            double c2;
            bool ok2;
            judge(s2, &c2, &ok2);
            if (c2 < bc) bc = c2, bs = s2;
          }
        if (bs.empty() || bc >= c) break;
        s = bs;
      }
    }
  if (found) std::sort(out->begin(), out->end());
  return found;
}

// A window's set: a choshi when one serves, else the greedy one.
std::vector<int> choose(const Hist& h, const std::vector<int>* prev, std::string* name) {
  std::vector<int> s;
  if (choshi(h, &s, name)) return s;
  name->clear();
  return solve(h, prev);
}

int moved(const std::vector<int>& a, const std::vector<int>& b) {
  std::vector<int> x = a, y = b, both;
  std::sort(x.begin(), x.end());
  std::sort(y.begin(), y.end());
  std::set_intersection(x.begin(), x.end(), y.begin(), y.end(), std::back_inserter(both));
  return 13 - int(both.size());
}

std::string names(const std::vector<int>& s) {
  static const char* kN[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
  std::string r;
  for (int p : s) r += std::string(r.empty() ? "" : " ") + kN[p % 12] + std::to_string(p / 12 - 1);
  return r;
}

// The fingering (kotoplan.h). press[i]: note i is pressed (the left hand busy with it).
std::vector<KotoStroke> finger(const std::vector<KotoNote>& notes, const std::vector<bool>& press) {
  constexpr double kChord = 0.03, kFast = 0.12, kRepeat = 0.3, kBroken = 0.25, kLeftFree = 0.15;
  constexpr int kBassTop = kKotoOpenLo + 9;  // (A3: the lowest strings, the left hand's reach)
  const size_t n = notes.size();
  std::vector<KotoStroke> st(n);
  for (size_t i = 0; i < n; ++i) st[i] = {notes[i].t, notes[i].key, kKotoThumb};
  // (the left hand free at t: no press within kLeftFree of it)
  auto leftFree = [&](double t) {
    for (size_t i = 0; i < n; ++i)
      if (press[i] && notes[i].t > t - kLeftFree && notes[i].t < t + kLeftFree) return false;
    return true;
  };
  // The groups: onsets within kChord.
  std::vector<std::pair<size_t, size_t>> g;
  for (size_t i = 0; i < n;) {
    size_t j = i + 1;
    while (j < n && notes[j].t - notes[i].t < kChord) ++j;
    g.push_back({i, j});
    i = j;
  }
  int run = 0, runDir = 0, lastFinger = -1;
  for (size_t gi = 0; gi < g.size(); ++gi) {
    const auto [a, b] = g[gi];
    if (b - a >= 2) {
      std::vector<size_t> idx;
      for (size_t i = a; i < b; ++i) idx.push_back(i);
      std::sort(idx.begin(), idx.end(), [&](size_t x, size_t y) { return notes[x].key > notes[y].key; });
      const size_t lo = idx.back();
      if (idx.size() >= 4 && kotoFold(notes[lo].key) <= kBassTop &&
          notes[idx[idx.size() - 2]].key - notes[lo].key >= 7 && leftFree(notes[lo].t)) {
        st[lo].finger = kKotoLeft;
        idx.pop_back();
      }
      for (size_t r = 0; r < idx.size(); ++r)
        st[idx[r]].finger = r == 0 ? kKotoThumb : r + 1 == idx.size() ? kKotoMiddle : kKotoIndex;
      run = 0;
      lastFinger = -1;
      continue;
    }
    // A single note.
    const KotoNote& me = notes[a];
    const KotoNote* pv = gi > 0 && g[gi - 1].second - g[gi - 1].first == 1 ? &notes[g[gi - 1].first] : nullptr;
    const KotoNote* nx = gi + 1 < g.size() && g[gi + 1].second - g[gi + 1].first == 1 ? &notes[g[gi + 1].first] : nullptr;
    const double ioiP = pv ? me.t - pv->t : 1e9, ioiN = nx ? nx->t - me.t : 1e9;
    // (a low note under the right hand's line: the left hand's, if free)
    if (kotoFold(me.key) <= kBassTop && leftFree(me.t)) {
      bool under = false;
      for (size_t i = 0; i < n && !under; ++i)
        under = i != a && std::fabs(notes[i].t - me.t) < kFast && notes[i].key - me.key >= 7;
      if (under) {
        st[a].finger = kKotoLeft;
        continue;
      }
    }
    int f = kKotoThumb;
    const int dir = nx && ioiN < kBroken ? (nx->key > me.key) - (nx->key < me.key)
                                         : pv && ioiP < kBroken ? (me.key > pv->key) - (me.key < pv->key) : 0;
    if (pv && pv->key == me.key && ioiP < kRepeat) {
      f = lastFinger == kKotoThumb ? kKotoIndex : kKotoThumb;  // (two fingers in turn)
      run = 0;
    } else if ((ioiP < kFast || ioiN < kFast) && dir != 0) {
      f = dir > 0 ? kKotoIndex : kKotoThumb;  // (one finger through the strings)
      run = 0;
    } else if (dir != 0 && ((pv && ioiP < kBroken && std::abs(me.key - pv->key) >= 3) ||
                            (nx && ioiN < kBroken && std::abs(nx->key - me.key) >= 3))) {
      run = dir == runDir ? run + 1 : 0;
      runDir = dir;
      static const int kUp[3] = {kKotoMiddle, kKotoIndex, kKotoThumb}, kDown[3] = {kKotoThumb, kKotoIndex, kKotoMiddle};
      f = (dir > 0 ? kUp : kDown)[run % 3];
    } else {
      run = 0;
    }
    st[a].finger = f;
    lastFinger = f;
  }
  return st;
}

}  // namespace

int kotoFold(int key) {
  while (key < kKotoOpenLo) key += 12;
  while (key > kKotoOpenHi + 2) key -= 12;
  return key;
}

KotoPlan planKoto(const std::vector<KotoNote>& notes) {
  KotoPlan plan;
  if (notes.empty() || knob("PJ_KOTO_PLAN", 1) == 0) return plan;
  static const bool kLog = std::getenv("PJ_KOTO_LOG") != nullptr;  // (each retuning, and why)
  // The breaths: where the hands are free a moment (a ji can be moved there).
  std::vector<size_t> start{0};
  double lastOff = notes[0].off;
  for (size_t i = 1; i < notes.size(); ++i) {
    if (notes[i].t - notes[i - 1].t >= kGap || notes[i].t - lastOff >= kFree) start.push_back(i);
    lastOff = std::max(lastOff, notes[i].off);
  }
  start.push_back(notes.size());
  const size_t nc = start.size() - 1;
  auto addChunk = [&](Hist& h, size_t c) {
    for (size_t i = start[c]; i < start[c + 1]; ++i) h[kotoFold(notes[i].key)] += 1 + 0.5 * std::min(notes[i].off - notes[i].t, 2.0);
  };
  // The window from chunk c.
  auto window = [&](size_t c) {
    Hist h;
    addChunk(h, c);
    for (size_t d = c + 1; d < nc && notes[start[d]].t - notes[start[c]].t < kWindow; ++d) addChunk(h, d);
    return h;
  };
  std::string choshiName, nwName;
  std::vector<int> cur = choose(window(0), nullptr, &choshiName);
  plan.steps.push_back({0.0, {}});
  std::copy(cur.begin(), cur.end(), plan.steps.back().open);
  double lastMove = notes[0].t;
  int moves = 0;
  for (size_t c = 1; c < nc; ++c) {
    Hist hc;
    addChunk(hc, c);
    double cc = 0;
    bool away = false;
    for (const auto& [p, w] : hc) {
      const double k = cost(p, cur);
      cc += w * k;
      away = away || k >= kAway;
    }
    if (cc <= 0) continue;
    const double t = notes[start[c]].t;
    if (!away && t - lastMove < kSettle) continue;
    const Hist hw = window(c);
    const std::vector<int> nw = choose(hw, &cur, &nwName);
    const int m = moved(cur, nw);
    if (m == 0 || histCost(hw, cur) - histCost(hw, nw) < kMoveCost * m) continue;
    // (between the chunk's first onset and the one before it: the hands free)
    const double at = 0.5 * (notes[start[c] - 1].t + t);
    if (kLog)
      std::fprintf(stderr, "koto plan %.2f s: %s -> %s (%d moved; the window %zu pitches, cost %.1f -> %.1f%s)\n", at,
                   names(cur).c_str(), names(nw).c_str(), m, hw.size(), histCost(hw, cur), histCost(hw, nw),
                   away ? ", a note out of reach" : "");
    plan.steps.push_back({at, {}});
    std::copy(nw.begin(), nw.end(), plan.steps.back().open);
    cur = nw;
    lastMove = t;
    moves += m;
  }
  // What it came to: the share of the notes pressed, and of those out of reach.
  size_t k = 0, pressed = 0, away = 0;
  std::vector<bool> press(notes.size());
  for (size_t i = 0; i < notes.size(); ++i) {
    const KotoNote& n = notes[i];
    while (k + 1 < plan.steps.size() && plan.steps[k + 1].t <= n.t) ++k;
    const std::vector<int> s(plan.steps[k].open, plan.steps[k].open + 13);
    const double c = cost(kotoFold(n.key), s);
    pressed += c > 0 && c < kAway;
    away += c >= kAway;
    press[i] = c > 0;
  }
  plan.strokes = finger(notes, press);
  // The left hand's inflections read from the music (research/koto_expressive.md 6.3): a single note 1-2
  // semitones from the single note before it, which is held into it (legato, within 20 ms), 0.12-0.6 s after
  // it (the hand's press takes ~0.1 s), softer (8 under its velocity or more) or a phrase's last (nothing for
  // 0.6 s after it, and itself held 0.25 s: the glide heard), on the string that note sounds (open, else a
  // semitone's press, else a whole tone's, as the player picks it): up, within its two semitones' reach, the
  // string pressed after the pluck (ato-oshi); down, no lower than its open pitch, the press let go
  // (oshi-hanashi). No pluck. PJ_KOTO_INFLECT 0: every note plucked, as before 2026-12-05.
  size_t ato = 0, hanashi = 0;
  if (knob("PJ_KOTO_INFLECT", 1) > 0) {
    size_t kk = 0;
    std::vector<int> onString(notes.size(), -1);
    for (size_t i = 1; i < notes.size(); ++i) {
      const KotoNote &pv = notes[i - 1], &me = notes[i];
      const bool single = (i < 2 || pv.t - notes[i - 2].t >= 0.03) && (i + 1 >= notes.size() || notes[i + 1].t - me.t >= 0.03);
      const double ioi = me.t - pv.t;
      const int d = me.key - pv.key;
      const bool last = (i + 1 >= notes.size() || notes[i + 1].t - me.t >= 0.6) && me.off - me.t >= 0.25;
      if (!single || ioi < 0.12 || ioi > 0.6 || pv.off < me.t - 0.02 || d == 0 || std::abs(d) > 2) continue;
      if (!(me.vel <= pv.vel - 8 || (last && me.vel <= pv.vel))) continue;
      while (kk + 1 < plan.steps.size() && plan.steps[kk + 1].t <= pv.t) ++kk;
      if (kk + 1 < plan.steps.size() && plan.steps[kk + 1].t <= me.t) continue;  // (a ji moved between them)
      const int* open = plan.steps[kk].open;
      const int kp = kotoFold(pv.key), km = kotoFold(me.key);
      if (km - kp != d) continue;
      // (the string the note before sounds: its own inflection's string, else as the player picks it)
      int s = plan.strokes[i - 1].how != kKotoPluck ? onString[i - 1] : -1;
      for (int press = 0; press <= 2 && s < 0; ++press)
        for (int j = 0; j < 13 && s < 0; ++j)
          if (kp - open[j] == press) s = j;
      if (s < 0) continue;
      if (d > 0 && km - open[s] <= 2) { plan.strokes[i].how = kKotoAtoOshi; ++ato; onString[i] = s; }
      if (d < 0 && km >= open[s]) { plan.strokes[i].how = kKotoHanashi; ++hanashi; onString[i] = s; }
    }
  }
  size_t by[4] = {};
  for (const KotoStroke& s : plan.strokes) ++by[s.finger];
  const double N = 100.0 / notes.size();
  char buf[720];
  std::snprintf(buf, sizeof buf, "the ji set for the part: %s%s%s%s; %zu retunings (%d ji moved at breaths); %.0f %% of the notes pressed, %zu out of reach; "
                "thumb %.0f %%, index %.0f %%, middle %.0f %%, the left hand %.0f %%; %zu pressed up after the pluck, %zu let down",
                names(std::vector<int>(plan.steps[0].open, plan.steps[0].open + 13)).c_str(), choshiName.empty() ? "" : " (",
                choshiName.c_str(), choshiName.empty() ? "" : ")", plan.steps.size() - 1, moves,
                100.0 * pressed / notes.size(), away, by[0] * N, by[1] * N, by[2] * N, by[3] * N, ato, hanashi);
  plan.summary = buf;
  return plan;
}

}  // namespace pajupilli
