// How a swing band's reeds say a line: no two notes weigh the same, and a note is not held like an organ's: it speaks, then it gets lighter and
// makes room for the next one. For every note of the tune, for the whole section together:
//   weight  how heavy it is (dB over the usual). On-beat eighths are swallowed and the off-beats said ("doo-DAH"); a long note off the beat, tied
//           over the next one, is the line's push and the heaviest; the top of a phrase a little heavier too.
//   taper   how much lighter it has become at its end (dB). Most in the long notes and at a phrase's end.
//   keep    how much of its written length it sounds. Quarters are short and bounce; a dotted quarter lets go early, and the silence before the
//           off-beat after it is part of the rhythm.
// But not every note is a bell of its own. Notes near each other in pitch and about as long belong together, as the syllables of a word do
// (bondOf): they are joined on one breath, the word has one stress and a level that moves in small steps about it, and only its last note dies away.
// And nobody is surprised by a loud note: the line is planned from its end to its beginning (plannedOf). A phrase grows to its top and goes down from
// it, and a note before a heavier one leans into it: it grows over its second half (grow, dB), and where it is too short for that it is said heavier.
// The bridge sings more and bounces less, and the second A bounces more than the first: what comes back is said another way.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "tune.h"

namespace swing {

struct Touch { double weight = 0, taper = 0, keep = 1, grow = 0; };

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


// How much of its growing a note has done at x of its length: nothing at first, the most just before the next note.
inline double grown(double x) { const double u = std::clamp((x - 0.25) / 0.75, 0.0, 1.0); return u * u; }
// A note's level at x of its length (dB over the usual).
inline double levelAt(double weight, double taper, double grow, double x) { return weight - taper * lighter(x) + grow * grown(x); }

// Where the note is in its phrase's one arch: up to the top note, and down from it (dB).
inline double archOf(const std::vector<Note>& tune, size_t i) {
  size_t a = i, z = i;
  while (a > 0 && !tune[a].first) --a;
  while (z + 1 < tune.size() && !tune[z + 1].first) ++z;
  size_t top = a;
  for (size_t k = a; k <= z; ++k) if (tune[k].key >= tune[top].key) top = k;
  const double far = tune[i].at - tune[top].at;
  return 0.7 + (far < 0 ? 2.0 * far / (tune[top].at - tune[a].at) : far > 0 ? -1.5 * far / (tune[z].at - tune[top].at) : 0);
}

// The note in the whole line's plan. form(beat): dB, how loud the song is there. Its phrase is gone through backwards, from the next one's first note:
// a step up of more than kStep is prepared by the note before it, which may then need preparing itself.
constexpr double kStep = 1.5, kGrowABeat = 5, kGrowMost = 8, kLiftMost = 4;  // (dB)
template <class Form> Touch plannedOf(const std::vector<Note>& tune, size_t i, double bounce, double connect, const Form& form) {
  const auto plain = [&](size_t k) {
    Touch t = touchOf(tune, k, bounce, connect);
    t.weight += archOf(tune, k) + form(tune[k].at);
    return t;
  };
  size_t z = i;
  while (z + 1 < tune.size() && !tune[z + 1].first) ++z;
  double next = z + 1 < tune.size() ? plain(z + 1).weight : -100;
  for (size_t k = z;; --k) {
    Touch t = plain(k);
    // (a bell stays a bell before a note no heavier than what is left of it half way; a phrase's end before a rest grows only if a louder phrase follows)
    const bool soon = k < z || (z + 1 < tune.size() && tune[z + 1].at - tune[z].at - tune[z].len < 0.6);
    const double over = next - kStep - (t.weight - (soon ? 0.5 * t.taper : 0));
    if (over > 0) {
      // (what leads somewhere has not died away before it turns, and is held till it is there: only a breath or the tongue between them)
      const double leads = std::min(1.0, over / 3);
      t.taper *= 1 - 0.5 * leads;
      if (soon) t.keep = std::max(t.keep, t.keep + (0.96 - t.keep) * leads);
      const double most = std::min(kGrowABeat * tune[k].len * t.keep, kGrowMost), up = next - kStep - (t.weight - t.taper);
      t.grow = std::clamp(up, 0.0, most);
      t.weight += std::clamp(0.5 * (up - most), 0.0, kLiftMost);
    }
    if (k == i) return t;
    next = t.weight;
  }
}


// How much room the tune leaves for the others at this beat: 0 while it moves .. 1 where it rests, or has held a note for a while.
inline double roomIn(const std::vector<Note>& tune, double at) {
  double room = 1;
  for (const Note& n : tune) if (at >= n.at && at < n.at + n.len) room = n.len < 1.5 ? 0 : std::clamp((at - n.at - 0.25) / 0.75, 0.0, 1.0);
  return room;
}
inline double roomIn(const std::vector<Note>& tune, double from, double to) {
  double sum = 0;
  for (int k = 0; k < 8; ++k) sum += roomIn(tune, from + (to - from) * (k + 0.5) / 8) / 8;
  return sum;
}

}  // namespace swing
