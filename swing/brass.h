// The brass, three trumpets and three trombones, and what the drummer does about it. The reeds have the tune; the brass talks back:
//   the first A    rests: the tune is said once alone
//   the second A   answers softly in the tune's long notes
//   the bridge     the trombones hold the harmony, the trumpets wait
//   the last A     everyone: on the tune's own pushes off the beat, and answers between them, louder and louder to its end
// Behind a whistler or singers it is the trombones alone, and soft: a soloist is not under the accompaniment. No brass in a ballad but the bridge's trombones,
// and none in the other dances. The last bar of every part is left to the places' own sounds (scenes.h's glimpses) and the pickup.
//
// The drummer hears it coming: a tap of the snare on the beat before an accent off the beat, the hi-hat open with it and the bass drum under it, and a small
// fill in the last two beats of a part. He follows the song's plan as everybody does (songAt). Bass and drums agree on who is ahead: in the first A and the bridge
// the bass early and the drummer behind, which is wide and easy; in the last A both early, which drives.
//
// Times are in quarter notes as in tune.h; keys sound as written here (the tune's keys have kKey in them already).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

#include "reeds.h"
#include "tune.h"

namespace swing {

enum BrassSeat { kTrumpetOne, kTrumpetTwo, kTrumpetThree, kTromboneOne, kTromboneTwo, kTromboneThree, kBrassMen };
using Six = std::array<int, kBrassMen>;  // each player's MIDI key, -1: silent

constexpr int kTrumpetLeast = 58, kTrumpetMost = 82, kTromboneLeast = 41, kTromboneMost = 70;  // (at ease)

// A lead key and a chord for all six: four-way close, the trumpets on the upper three, the trombones an octave under the lead, the second
// trumpet and the fourth note, which only they have.
inline Six tutti(int lead, Chord c) {
  const std::array<int, 4> v = closeUnder(lead, c);
  return {v[0], v[1], v[2], v[0] - 12, v[1] - 12, v[3] - 12};
}

// Three trombones on the chord's third, seventh (or sixth) and fifth, each as near as can be to where he was: guide tones, which move by step or stay.
inline Six held(Chord c, std::array<int, 3>& at) {
  static constexpr int kLowest[3] = {53, 49, 46}, kHighest[3] = {65, 61, 58};
  const std::array<int, 4> t = tonesOf(c.quality);
  std::array<int, 3> tone{t[1], t[3], t[2]}, best = at;
  int least = 1 << 20;
  std::sort(tone.begin(), tone.end());
  do {
    std::array<int, 3> k{};
    int far = 0;
    for (int p = 0; p < 3; ++p) {
      int mine = -1;
      for (int key = kLowest[p]; key <= kHighest[p]; ++key)
        if ((key - c.root - tone[size_t(p)] + 48) % 12 == 0 && (mine < 0 || std::abs(key - at[size_t(p)]) < std::abs(mine - at[size_t(p)]))) mine = key;
      k[size_t(p)] = mine;
      far += (mine - at[size_t(p)]) * (mine - at[size_t(p)]);
    }
    if (k[0] <= k[1] || k[1] <= k[2]) continue;  // (nobody crosses)
    if (far < least) least = far, best = k;
  } while (std::next_permutation(tone.begin(), tone.end()));
  at = best;
  return {-1, -1, -1, best[0], best[1], best[2]};
}

// What the brass says in one part: the lead's notes, from the part's first beat, and how loud each eight is.
//   weight  dB over a soft answer's level
struct Say { double at, len; int key; double weight; };
// Three arrangements, so that no chorus answers as the one before it: short words; one long breath at a time; one riff, said again over every chord.
constexpr int kCharts = 3;
// (never the same twice running, round and round; and when all take turns, everyone gets another one the next time)
inline int chartOf(int chorus) { static constexpr int k[6] = {0, 1, 2, 1, 2, 1}; return k[chorus % 6]; }
// behind: the trombones alone under a whistler or singers.
inline const std::vector<Say>& sayingOf(int eight, bool behind = false, int chart = 0) {
  // (written in E flat over the tune's chords; two notes, "du-dat", the first full, the second short (kDat) and heavier, are the band's word)
  static const std::vector<Say> kNone, kAnswers[kCharts] = {
      {{6.5, 0.5, 79, -1}, {7, 0.5, 82, 1},                          // E dim
       {13, 0.5, 80, -1}, {13.5, 0.75, 77, 1},                       // B flat 7
       {23, 0.5, 77, -1}, {23.5, 0.5, 80, 1},                        // B flat 7
       {25.5, 0.5, 75, -1}, {26, 0.5, 79, 0}, {26.5, 1.25, 77, 2}},  // E flat 6, C minor 7: home
      {{6.5, 1.25, 79, 0}, {12.5, 1.5, 80, 0}, {22.5, 1.25, 77, 0}, {25, 1, 79, 0}, {26.5, 1.25, 75, 1}},
      {{3, 0.5, 75, -1}, {3.5, 0.5, 79, 1}, {7, 0.5, 76, -1}, {7.5, 0.5, 79, 1}, {11, 0.5, 77, -1}, {11.5, 0.5, 80, 1},
       {25, 0.5, 75, -1}, {25.5, 0.5, 79, 1}, {26.5, 1.25, 82, 2}}};
  static const std::vector<Say> kShout[kCharts] = {
      {{2.5, 0.5, 79, 5},                                            // with the tune's push
       {6.5, 0.5, 79, 3}, {7, 0.5, 82, 5},
       {10.5, 0.5, 80, 5},
       {13, 0.5, 80, 3}, {13.5, 0.75, 82, 6},
       {17.5, 0.5, 79, 5}, {19.5, 0.5, 79, 5},
       {21.5, 0.5, 80, 6}, {23.5, 0.5, 82, 6},
       {25.5, 0.5, 79, 5}, {26, 0.5, 82, 6}, {26.5, 1.5, 84, 7}},
      {{2.5, 1.25, 82, 5}, {6.5, 0.5, 82, 3}, {7, 0.5, 79, 5}, {10.5, 1.25, 84, 5}, {13, 0.5, 80, 3}, {13.5, 0.75, 77, 5},
       {17.5, 0.5, 82, 5}, {19.5, 0.5, 79, 5}, {21.5, 0.5, 77, 6}, {22.5, 0.5, 77, 3}, {23, 0.5, 80, 4}, {23.5, 0.5, 82, 6},
       {25.5, 0.5, 79, 5}, {26.5, 1.5, 84, 7}},
      {{2.5, 0.5, 79, 5}, {3.5, 0.5, 75, 4}, {6.5, 0.5, 79, 5}, {7.5, 0.5, 76, 4}, {10.5, 0.5, 80, 5}, {11.5, 0.5, 77, 4}, {12.5, 1.5, 82, 6},
       {17.5, 0.5, 82, 5}, {19.5, 0.5, 79, 5}, {21.5, 0.5, 84, 6}, {23.5, 0.5, 80, 6}, {25.5, 0.5, 82, 6}, {26.5, 1.5, 84, 7}}};
  // (in the last A they stay under the singers' tune, an octave down, and begin where it holds)
  static const std::vector<Say> kUnder[kCharts] = {
      {{6.5, 1.25, 79, -2}, {12.5, 1.75, 74, -1}, {25, 2.5, 72, 0}},
      {{2.5, 1.25, 75, -2}, {10.5, 1.25, 77, -1}, {25, 2.5, 75, 0}},
      {{6, 1.75, 76, -2}, {12.5, 1.75, 77, -1}, {22.5, 1.25, 74, -1}, {25, 2.5, 72, 0}}};
  return eight == 1 ? kAnswers[chart] : eight == 3 ? (behind ? kUnder : kShout)[chart] : kNone;
}
constexpr double kDat = 0.36;  // (beats a short last note sounds)
inline bool isStab(const Say& s) { return s.len < 0.8; }

// The drummer's bar. at: beats into it; snare, hat, kick: 0 .. 1, how hard (0: not); a hat stroke here opens the hi-hat in place of what it would have had.
struct Hit { double at, snare, hat, kick; };
// The accents he plays with the brass in this bar of the chorus and what he does before them; heard: does the brass play its part (else only the fills);
// which: 0 .. 1, his choice of fill.
inline std::vector<Hit> hitsOf(int bar, bool heard, double which, int chart = 0) {
  std::vector<Hit> out;
  const int eight = (bar >> 3) & 3;
  const double from = 4 * (bar & 7);
  if (heard)
    for (const Say& s : sayingOf(eight, false, chart)) {
      if (s.at < from || s.at >= from + 4 || s.weight < (eight == 3 ? 5 : 1)) continue;
      const double b = s.at - from, hard = eight == 3 ? 0.70 + 0.04 * (s.weight - 5) : 0.35;
      const bool off = b - std::floor(b) > 0.25;
      if (off) out.push_back({std::floor(b), 0.45 * hard, 0, 0});  // (the set-up)
      out.push_back({b, eight == 3 ? 0.5 * hard : 0, hard, hard});
    }
  if ((bar & 7) == 7) {
    // Into the next part, under the pickup: one of three, each growing to its end; fuller before the last A and the next chorus.
    const double full = eight == 2 ? 0.8 : eight == 3 ? 0.65 : 0.45;
    if (which < 0.34) out.push_back({3, 0.6 * full, 0, 0}), out.push_back({3.5, full, 0, 0});
    else if (which < 0.67) out.push_back({2.5, 0.5 * full, 0, 0}), out.push_back({3, 0.7 * full, 0, 0}), out.push_back({3.5, full, 0, 0});
    else out.push_back({2, 0.4 * full, 0, 0}), out.push_back({3.5, full, 0, 0});
  }
  std::sort(out.begin(), out.end(), [](const Hit& a, const Hit& b) { return a.at < b.at; });
  // (two at one moment are one stroke, the harder)
  for (size_t i = 1; i < out.size();)
    if (Hit &a = out[i - 1], &b = out[i]; a.at == b.at) a = {a.at, std::max(a.snare, b.snare), std::max(a.hat, b.hat), std::max(a.kick, b.kick)}, out.erase(out.begin() + long(i));
    else ++i;
  return out;
}

// The song's one plan, which everybody follows (dB, by the beat of the chorus): the first A is told quietly, the second opens up and goes down again in its
// last bars, so that the bridge begins in a hush; the bridge climbs all its way into the last A, which is open from its first beat, has its height on
// the last push (its beat 26.5) and comes home. No turn is a step: each one is prepared by the bars before it.
inline double songAt(double beat) {
  static constexpr double kPlan[][2] = {{0, -1.5}, {24, 0}, {32, -0.2}, {56, 1.2}, {60, 0.8}, {64, -2.2}, {80, -0.8}, {90, 0.8}, {96, 2.8}, {112, 3.0}, {122.5, 4.2}, {125, 2.5}, {128, -1.5}};
  const double at = std::fmod(beat, 128);
  size_t k = 1;
  while (at > kPlan[k][0]) ++k;
  const double x = (at - kPlan[k - 1][0]) / (kPlan[k][0] - kPlan[k - 1][0]);
  return kPlan[k - 1][1] + (kPlan[k][1] - kPlan[k - 1][1]) * x * x * (3 - 2 * x);
}
// How much harder the rhythm section plays there (steps of the velocity).
inline double growth(double beat) { return 2.2 * songAt(beat); }

// Who is ahead (s; under 0 early), at the tempo's scale: the players hold to it through a leaky integrator, so nobody jumps.
struct Lean { double bass, drums; };
inline Lean leanOf(int eight, double energy) {
  const double wide = 1 - 0.6 * energy;  // (fast: less room between them)
  if (eight == 3) return {-0.007, -0.004};
  return eight == 1 ? Lean{-0.005 * wide, 0.003 * wide} : Lean{-0.006 * wide, 0.007 * wide};
}

}  // namespace swing
