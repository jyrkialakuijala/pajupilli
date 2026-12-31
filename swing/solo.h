// The clarinet's own sixteen bars, the first two A's of a chorus: another solo every time it comes, the same again from the same seed.
//
// It is planned as a player plans it: first the breaths, then the rhythm of each, then where each is going, and the notes last.
//   the first A    begins with the tune, its long notes where they were and something of his own between them; then an answer; then a longer line home
//   the second A   leaves the tune: higher, a figure said and said again over the next chords, its height about bar 11, and down to a long last note
// The holes at the ends of both A's (the last bar's first two beats) stay free, and the bridge's pickup is the reeds'.
//
// The notes of a breath are chosen together, as the cheapest way through all of its rhythm (dynamic programming), with a die thrown for every note and key:
// on the beat and in long notes the chord's own, its 9th or 13th; between them the key's scale; a chromatic note only a half step under or over the next one;
// steps and broken chords rather than leaps; and all of it near a line that rises and falls with the plan. Of several such ways the one with the best shape is played.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "../src/rng.h"
#include "tune.h"

namespace swing {

constexpr int kSoloLeast = 62, kSoloMost = 89;  // (as sounding: the clarinet's middle and lower high register, its throat notes passed through)

namespace improvised {

struct Beat { double at, len; };
using Cells = std::vector<Beat>;

// Rhythms of two bars that end before the last beat, and of three that end in a long note.
inline const std::vector<Cells>& answers() {
  static const std::vector<Cells> k = {
      {{0.5, .5}, {1, .5}, {1.5, .5}, {2, .5}, {2.5, .5}, {3, .5}, {3.5, .5}, {4, 1}, {5.5, 1.25}},
      {{0, .5}, {0.5, 1}, {2, .5}, {2.5, 1}, {4, .5}, {4.5, .5}, {5, .5}, {5.5, 1.5}},
      {{0, 2.5}, {2.5, .5}, {3, .5}, {3.5, .5}, {4, .5}, {4.5, .5}, {5, .5}, {5.5, 1.25}},
      {{1, .5}, {1.5, .5}, {2, .5}, {2.5, 1}, {3.5, 1.5}, {5, .5}, {5.5, 1.25}},
      {{0, 1}, {1, .5}, {1.5, 1.5}, {3, .5}, {3.5, .5}, {4, .5}, {4.5, .5}, {5, .5}, {5.5, 1.5}},
      {{0.5, .5}, {1, .5}, {1.5, 1.5}, {3.5, .5}, {4, .5}, {4.5, 2}}};
  return k;
}
inline const std::vector<Cells>& homes() {
  static const std::vector<Cells> k = {
      {{0, .5}, {0.5, .5}, {1, .5}, {1.5, .5}, {2, .5}, {2.5, .5}, {3, .5}, {3.5, 1}, {5, .5}, {5.5, .5}, {6, .5}, {6.5, .5}, {7, .5}, {7.5, .5}, {8, 2.5}},
      {{0.5, .5}, {1, .5}, {1.5, 1.5}, {3, .5}, {3.5, .5}, {4, .5}, {4.5, .5}, {5, .5}, {5.5, .5}, {6, .5}, {6.5, 1}, {7.5, 3}},
      {{0, 1.5}, {1.5, .5}, {2, .5}, {2.5, 1.5}, {4.5, .5}, {5, .5}, {5.5, .5}, {6, .5}, {6.5, .5}, {7, .5}, {7.5, .5}, {8, 3}},
      {{0, .5}, {0.5, 1}, {1.5, .5}, {2, .5}, {2.5, 1}, {4, .5}, {4.5, .5}, {5, .5}, {5.5, .5}, {6, 1}, {7, .5}, {7.5, 3}}};
  return k;
}

struct Slot { double at, len; int fixed; };  // (fixed: the key it must have, 0: free)

inline int over(int key, Chord c) { return ((key - c.root) % 12 + 12) % 12; }
inline bool inChord(int key, Chord c) { for (int t : tonesOf(c.quality)) if (t == over(key, c)) return true; return false; }
// The key's major scale (written E flat); over a diminished chord, a step above each of its notes as well.
inline bool inScale(int key, Chord c) {
  if (c.quality == kDim) return inChord(key, c) || inChord(key - 2, c);
  static constexpr bool kMajor[12] = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
  return inChord(key, c) || kMajor[((key - 3 - kKey) % 12 + 12) % 12];
}
// How badly a key sits on its chord. heavy: 0 a passing eighth .. 2 a long note.
inline double sits(int key, Chord c, double heavy) {
  if (inChord(key, c)) return over(key, c) == 0 ? 0.25 : 0;
  const int o = over(key, c);
  const bool minor = c.quality == kMinorSeven || c.quality == kMinorSix;
  if (c.quality != kDim && (o == 2 || (o == 9 && c.quality == kSeven) || (o == 5 && minor))) return 0.3 + 0.3 * heavy;
  if ((c.quality == kSix || c.quality == kSeven) && o == 3) return 1.0 + 0.8 * heavy;  // (the blue third)
  return inScale(key, c) ? 0.6 + 1.8 * heavy : 0.9 + 4 * heavy;
}
inline double moves(int from, int to, bool quick) {
  const int d = std::abs(to - from);
  if (d == 0) return quick ? 3 : 1;
  return d <= 2 ? 0 : d <= 4 ? 0.35 : d <= 7 ? 1.3 : d <= 9 ? 2.6 : d <= 12 ? 4 : 30;
}

// The keys of one breath: line(beat) is where it should lie, pull how closely it is held to it.
template <class Line> std::vector<int> through(const std::vector<Slot>& s, const Line& line, double pull, int before, pajupilli::Rng& die) {
  constexpr int kWide = kSoloMost - kSoloLeast + 1;
  const size_t n = s.size();
  std::vector<int> best;
  double least = 1e18;
  for (int go = 0; go < 8; ++go) {
    std::vector<std::array<double, kWide>> cost(n);
    std::vector<std::array<int, kWide>> came(n);
    for (size_t i = 0; i < n; ++i) {
      const Chord c = chordAt(s[i].at + 128);
      const bool on = s[i].at - std::floor(s[i].at) < 0.1, last = i + 1 == n;
      const double heavy = last || s[i].len >= 1.5 ? 2 : s[i].len >= 1 ? 1.3 : on ? 0.8 : 0;
      // (a note pushed over the barline or the half bar already belongs to the chord that comes)
      const Chord ahead = chordAt(s[i].at + (s[i].len > 0.5 && !on ? 0.5 : 0) + 128);
      for (int k = 0; k < kWide; ++k) {
        const int key = kSoloLeast + k;
        const double far = key - line(s[i].at);
        const double here = (s[i].fixed ? (key == s[i].fixed ? 0 : 1e6) : sits(key, heavy > 1 ? ahead : c, heavy) + pull * far * far) - 0.55 * std::log(-1 / std::log(0.5e-9 + (1 - 1e-9) * die.unit()));
        double low = 1e17;
        int from = 0;
        if (i == 0) low = before ? 0.5 * moves(before, key, false) : 0;
        else for (int j = std::max(0, k - 12); j <= std::min(kWide - 1, k + 12); ++j) {
          const int was = kSoloLeast + j;
          double step = moves(was, key, s[i - 1].len <= 0.5);
          if (!s[i - 1].fixed && !inScale(was, chordAt(s[i - 1].at + 128)) && std::abs(key - was) != 1) step += 5;  // (a chromatic note goes on by a half step)
          if (const double d = cost[i - 1][size_t(j)] + step; d < low) low = d, from = j;
        }
        cost[i][size_t(k)] = low + here, came[i][size_t(k)] = from;
      }
    }
    std::vector<int> keys(n);
    int k = int(std::min_element(cost[n - 1].begin(), cost[n - 1].end()) - cost[n - 1].begin());
    double total = cost[n - 1][size_t(k)] / double(n);
    for (size_t i = n; i-- > 0; k = came[i][size_t(k)]) keys[i] = kSoloLeast + k;
    // Its shape: a leap is filled in again; no turning on the spot (a b a b), no straight scale for too long; some room between its ends.
    double shape = 0;
    int run = 1;
    for (size_t i = 2; i < n; ++i) {
      const int a = keys[i - 1] - keys[i - 2], b = keys[i] - keys[i - 1];
      if (std::abs(a) > 4 && a * b > 0) shape += 1.5;
      if (i > 2 && keys[i] == keys[i - 2] && keys[i - 1] == keys[i - 3]) shape += 3;
      if (a * b < 0 && s[i].at - s[i - 2].at < 1.1 && s[i - 1].len <= 0.5) shape += 0.7;  // (a run has a direction)
      run = a * b > 0 ? run + 1 : 1;
      if (run > 5) shape += 1;
    }
    const int high = *std::max_element(keys.begin(), keys.end()), deep = *std::min_element(keys.begin(), keys.end());
    shape += std::max(0, 7 - (high - deep)) + 1.5 * double(std::count(keys.begin(), keys.end(), high) - 1);
    total += 0.45 * shape / std::sqrt(double(n) / 8);
    if (total < least) least = total, best = keys;
  }
  return best;
}

}  // namespace improvised

// The solo's notes, in the chorus's beats: from the pickup before it (-2) to its last bar but one.
inline std::vector<Note> soloOver(const std::vector<Note>& tune, pajupilli::Rng& die) {
  using namespace improvised;
  std::vector<Note> out;
  const auto say = [&](const std::vector<Slot>& s, const auto& line, double pull = 0.035) {
    const std::vector<int> keys = through(s, line, pull, out.empty() ? 0 : out.back().key, die);
    for (size_t i = 0; i < s.size(); ++i) out.push_back({s[i].at, s[i].len, keys[i], i == 0});
  };
  const auto pick = [&](size_t n) { return std::min(n - 1, size_t(die.unit() * double(n))); };
  const auto put = [](std::vector<Slot>& s, const Cells& r, double from) { for (const Beat& b : r) s.push_back({from + b.at, b.len, 0}); };
  // From low to high and down again: (beat, key).
  const double up = 1.5 * die.sym(), peak = 42 + 3 * die.unit();
  const auto line = [&](double at) {
    const double k[][2] = {{-2, 72}, {6, 77 + up}, {15, 73}, {20, 78 + up}, {27, 73}, {30, 73}, {36, 80 + up}, {peak, 84.5}, {50, 79}, {56, 75}, {64, 73}};
    size_t i = 1;
    while (i + 1 < sizeof k / sizeof *k && at > k[i][0]) ++i;
    const double x = std::clamp((at - k[i - 1][0]) / (k[i][0] - k[i - 1][0]), 0.0, 1.0);
    return k[i - 1][1] + (k[i][1] - k[i - 1][1]) * x * x * (3 - 2 * x);
  };

  // The tune, with its long notes filled in: each kept as long as it needs to be known by, then something on the way to the next.
  std::vector<Slot> s;
  for (const Note& n : tune)
    if (n.at >= 126) s.push_back({n.at - 128, n.len, n.key});
  for (const Note& n : tune) {
    if (n.at >= 7.5) break;
    const double fill = die.unit();
    if (n.len == 1.5 && std::floor(n.at) == n.at && fill < 0.65) s.push_back({n.at, 1, n.key}), s.push_back({n.at + 1, 0.5, 0});
    else if (n.len == 1.5 && fill < 0.5) s.push_back({n.at, 0.5, n.key}), s.push_back({n.at + 0.5, 0.5, 0}), s.push_back({n.at + 1, 0.5, 0});
    else s.push_back({n.at, n.len, n.len <= 0.5 && fill < 0.4 ? 0 : n.key});
  }
  say(s, line);

  const size_t one = pick(answers().size());
  s.clear(), put(s, answers()[one], 8), say(s, line);
  const size_t home = pick(homes().size());
  s.clear(), put(s, homes()[home], 16), say(s, line);

  // The second A: a figure, and the figure again.
  size_t two = pick(answers().size() - 1);
  two += two >= one;
  s.clear();
  if (answers()[two][0].at < 0.25) put(s, {{0, .5}, {0.5, .5}, {1, .5}, {1.5, .5}}, 30);
  else put(s, {{0.5, .5}, {1, .5}, {1.5, 0.5}}, 30);
  put(s, answers()[two], 32), say(s, line);
  // (as it was, two or three steps higher, bent to the new chords; now and then something else instead)
  s.clear();
  if (die.unit() < 0.7) {
    const std::vector<Note> said = out;
    const double higher = 3 + 2 * die.unit();
    put(s, answers()[two], 40);
    say(s, [&](double at) { for (const Note& n : said) if (std::abs(n.at - (at - 8)) < 0.01) return n.key + higher; return line(at); }, 0.3);
  } else put(s, answers()[pick(answers().size())], 40), say(s, line);
  size_t last = pick(homes().size() - 1);
  last += last >= home;
  s.clear(), put(s, homes()[last], 48), say(s, line);
  return out;
}

}  // namespace swing
