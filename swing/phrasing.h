// How a swing band's reeds say a line: no two notes weigh the same, and a note is not held like an organ's: it speaks, then it gets lighter and
// makes room for the next one. For every note of the tune, for the whole section together:
//   weight  how heavy it is (dB over the usual). On-beat eighths are swallowed and the off-beats said ("doo-DAH"); a long note off the beat, tied
//           over the next one, is the line's push and the heaviest; the top of a phrase a little heavier too.
//   taper   how much lighter it has become at its end (dB). Most in the long notes and at a phrase's end.
//   keep    how much of its written length it sounds. Quarters are short and bounce; a dotted quarter lets go early, and the silence before the
//           off-beat after it is part of the rhythm.
// But not every note is a bell of its own. Notes near each other in pitch and about as long belong together, as the syllables of a word do
// (bondOf): they are joined on one breath, the word has one stress and a level that moves in small steps about it, and only its last note dies away.
// The bridge sings more and bounces less, and the second A bounces more than the first: what comes back is said another way.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "tune.h"

namespace swing {

struct Touch { double weight = 0, taper = 0, keep = 1; };

// How much note i and the next one belong together, 0 .. 1: whole for a step between notes of like length, nothing over a fourth, across a breath,
// or for the same key again (it has to be tongued). A long note and a short one after it, half as much.
inline double bondOf(const std::vector<Note>& tune, size_t i) {
  if (i + 1 >= tune.size() || tune[i + 1].first) return 0;
  const Note &a = tune[i], &b = tune[i + 1];
  const int step = std::abs(a.key - b.key);
  if (step == 0 || b.at > a.at + a.len + 1e-6) return 0;
  const double near = std::clamp((6.0 - step) / 3.0, 0.0, 1.0), ratio = std::max(a.len, b.len) / std::min(a.len, b.len);
  return near * std::clamp(1 - 0.75 * std::log2(ratio / 1.5), 0.0, 1.0);
}
constexpr double kJoined = 0.6;  // (from this bond on, one breath)

// The note as if it were alone.
inline Touch aloneOf(const std::vector<Note>& tune, size_t i, double bounce) {
  const Note& n = tune[i];
  const Note* next = i + 1 < tune.size() ? &tune[i + 1] : nullptr;
  const bool off = n.at - std::floor(n.at) > 0.25, ends = !next || next->first;
  static constexpr double kEight[4] = {0.9, 1.25, 0.6, 1.1};  // (A, A, the bridge, A)
  const double b = bounce * kEight[(int(n.at) / 32) & 3];
  Touch t;
  if (n.len <= 0.5) {
    if (off) t = {next && next->at == n.at + n.len && next->len > 0.5 ? 0.5 : 1.5, 2, 1 - 0.20 * b};  // (into a long note: a pickup, the long one has the weight)
    else t = {next && next->len > 0.5 ? -7.0 : -5.0, 2, 1};                                           // (swallowed)
  } else if (n.len <= 1) {
    t = {(int(n.at) & 1) ? 1.5 : 0.0, 6, 1 - 0.42 * b};  // (two and four lean)
  } else {
    t = {off ? 4.0 : 2.0, 10, 1 - (n.len < 2 ? 0.20 : 0.12) * b};
  }
  if (n.first) t.weight += 1;
  if (ends) t.taper += 4;
  // The top of its phrase.
  size_t a = i, z = i;
  while (a > 0 && !tune[a].first) --a;
  while (z + 1 < tune.size() && !tune[z + 1].first) ++z;
  bool top = true;
  for (size_t k = a; k <= z; ++k) top &= tune[k].key < n.key || (tune[k].key == n.key && k >= i);
  if (top) t.weight += 1.5;
  t.keep = std::clamp(t.keep, 0.35, 1.0);
  return t;
}

// The note in its word. connect: 0 every note alone .. 1.
inline Touch touchOf(const std::vector<Note>& tune, size_t i, double bounce, double connect) {
  Touch t = aloneOf(tune, i, bounce);
  const auto bond = [&](size_t k) { return connect * bondOf(tune, k); };
  size_t a = i, z = i;
  while (a > 0 && bond(a - 1) >= kJoined) --a;
  while (bond(z) >= kJoined) ++z;
  if (a == z) return t;
  // The stress: the word's heaviest note (a long one before a short, the later of two alike: it leads there).
  size_t peak = a;
  double most = -100, mean = 0;
  for (size_t k = a; k <= z; ++k) {
    const double w = aloneOf(tune, k, bounce).weight;
    mean += w / double(z - a + 1);
    if (w + 0.5 * tune[k].len >= most) most = w + 0.5 * tune[k].len, peak = k;
  }
  const double stress = 0.5 * (mean + aloneOf(tune, peak, bounce).weight), away = i < peak ? 0.9 * double(peak - i) : 1.2 * double(i - peak);
  t.weight += connect * (0.8 * (stress - std::min(away, 4.0) - t.weight));  // (a little of the swing's own light and heavy stays)
  if (i < z) t.taper += connect * (1.0 - t.taper), t.keep = 1;
  return t;
}

// How far a note has become lighter at x (0 .. 1) of its length: soon at first, then slower, as a struck thing dies away.
inline double lighter(double x) { return (1 - std::exp(-2.5 * std::clamp(x, 0.0, 1.0))) / (1 - std::exp(-2.5)); }

}  // namespace swing
