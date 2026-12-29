// How a song ends. The openings and the returns are for fun; an ending is not: it takes the energy down, lets the last feeling arrive and be calm, and
// leaves a silence in which something new can begin. So every ending is short, softer than the tune and softer still as it goes, moves by steps or
// falls, and comes to rest on the tune's own first chord. Of the place only one sound is left, far away, after the last chord has come.
//
// The tune's last long note, in the seventh bar of an A part, is the arrival, played by whoever has the tune. An ending is a Passage (scenes.h) and
// takes the place of the bar after it, where the tune would turn back. Written in E flat as the tune is.
#pragma once

#include <algorithm>
#include <vector>

#include "../src/rng.h"
#include "scenes.h"

namespace swing {

enum Ending { kBySong, kOnceMore, kThreeTimes, kSlower, kBassHome, kOneByOne, kAmen, kEveningAmen, kClarinetsNight, kThreeChords, kTwoChords, kDownTheRoad,
              kDownTheStairs, kEveningBells, kLullaby, kAnswered, kLeansAndLands, kFirstTurn, kFullStop, kHighAndLow, kLongWayHome, kEndings };

// The energies an ending suits.
struct Suits { double least, most; };
inline Suits suitsOf(Ending e) {
  static constexpr Suits kAll[kEndings] = {{0, 1}, {0, 1}, {0.2, 1}, {0, 0.6}, {0.2, 1}, {0, 0.55}, {0, 0.7}, {0, 0.6}, {0, 0.45}, {0.3, 1}, {0.35, 1}, {0.3, 1},
                                           {0.2, 0.9}, {0, 0.6}, {0, 0.45}, {0.1, 0.8}, {0, 1}, {0, 0.7}, {0.5, 1}, {0.1, 0.8}, {0, 0.7}};
  return kAll[e];
}
// The song's own choice: of those that suit its energy, another one for every place, and after another chorus.
inline Ending endingOf(const Character& c, int chorus) {
  std::vector<Ending> fit;
  for (int e = kOnceMore; e < kEndings; ++e) if (const Suits s = suitsOf(Ending(e)); c.energy >= s.least - 1e-9 && c.energy <= s.most + 1e-9) fit.push_back(Ending(e));
  return fit[size_t(5 * int(c.scene) + 3 * chorus) % fit.size()];
}

namespace scene {
// What is left of the place, from the beat `at` on: a sound or two, far away.
inline void farewell(Passage& p, const Character& c, double at) {
  const Real r = realOf(c.humour);
  const double b = tempoLen(c, 1);  // (a second, in beats of the song's tempo)
  const auto add = [&](Trap t, double after, double secs, double level, double near) {
    if (at + after * b < 4 * p.bars) p.sounds.push_back({t, at + after * b, secs * b, 0.75 * level * r.level, near * r.near});
  };
  switch (c.scene) {
    case kTrainRide: add(kTrainWhistle, 0, 1.4, 0.8, 0.1); break;
    case kStation: add(kTick, 0, .1, 0.8, 0.8), add(kTock, 0.8, .1, 0.7, 0.8); break;
    case kTelephone: add(kPhoneRing, 0, 0.9, 0.5, 0.15); break;  // (in another house)
    case kMorning: add(kDrop, 0, .1, 0.8, 0.8), add(kDrop, 0.9, .1, 0.5, 0.8); break;
    case kOffice: add(kMarginBell, 0, .1, 0.6, 0.5); break;
    case kOldCar: add(kPutt, 0, .1, 0.7, 0.4), add(kPutt, 0.4, .1, 0.6, 0.35), add(kPutt, 1.0, .1, 0.5, 0.3); break;
    case kRainyDay: add(kDrop, 0, .1, 0.9, 0.9), add(kDrop, 0.7, .1, 0.6, 0.9); break;
    case kLaundry: add(kBeep, 0, 0.3, 0.5, 0.4); break;
    case kCrossing: add(kUmp, 0, .1, 0.6, 0.1), add(kUmp, 0.45, .1, 0.5, 0.08), add(kUmp, 0.9, .1, 0.4, 0.05); break;
    case kBirdsong: add(kCuckoo, 0, 1.2, 0.8, 0.25); break;
    case kFireplace: add(kFire, 0, 1.6, 0.5, 0.8); break;
    case kFarm: add(kMoo, 0, 1.6, 0.7, 0.15); break;
    case kWolves: add(kHowlBack, 0, 1.8, 0.8, 0.08); break;
    case kFootsteps: add(kShoe, 0, .1, 0.8, 0.5), add(kShoe, 0.6, .1, 0.65, 0.35), add(kShoe, 1.2, .1, 0.5, 0.2); break;
    case kSkating: add(kGlide, 0, 1.6, 0.7, 0.4); break;
    case kDanceFloor: add(kShoe, 0, .1, 0.8, 0.6), add(kHeel, 0.45, .1, 0.7, 0.6); break;
    case kAnnouncement: add(kBling, 0, .1, 0.8, 0.3), add(kBlong, 0.7, .1, 0.8, 0.3); break;
    case kBigEngine: add(kBigIdle, 0, 1.4, 0.4, 0.15); break;
    case kChaos: case kOwnTempos: add(kTick, 0, .1, 0.7, 0.8); break;
    case kClock: add(kTick, 0, .1, 0.9, 0.8), add(kTock, 0.8, .1, 0.8, 0.8); break;
    case kChurchBells: add(kGreatBell, 0, .3, 0.6, 0.3); break;
    case kHarbour: add(kFoghorn, 0, 1.6, 0.7, 0.1); break;
    case kCafe: add(kCup, 0, .1, 0.7, 0.6); break;
    case kSummerNight: add(kCricket, 0, 1.6, 0.6, 0.6); break;
    case kOldRecord: add(kNeedle, 0, 1.6, 0.6, 1); break;
    default: break;
  }
}
}  // namespace scene

// The trumpet's last word: a pickup, a phrase of four notes over the chord c (beats 8 to 12), and a long note it leans into from a step away: every
// time another one. Written, 65 .. 82. lands: that last note's pitch class, over the tune's first chord its 3rd, 4th, 6th, 7th or 9th.
inline std::vector<written::N> lastWord(Chord c, int lands, pajupilli::Rng& luck) {
  static constexpr double kRhythms[][4] = {{1.5, .5, 1, 1}, {.5, .5, 1, 2}, {1, .5, .5, 2}, {2, .5, .5, 1}, {1, 1, .5, 1.5}, {.5, 1, .5, 2}};
  static constexpr int kShapes[][4] = {{0, -1, -2, -1}, {0, 1, 0, -1}, {-2, -1, 0, 1}, {0, 1, 2, 0}, {0, -1, 0, 1}, {1, 0, -1, 0}, {0, -2, -1, 0}};
  const auto pick = [&](int n) { return int(luck.next() % uint64_t(n)); };
  const auto ladder = [](const auto& has) { std::vector<int> v; for (int key = 65; key <= 82; ++key) if (has(key % 12)) v.push_back(key); return v; };
  const std::vector<int> scale = ladder([](int d) { return d == 3 || d == 5 || d == 7 || d == 8 || d == 10 || d == 0 || d == 2; });
  const std::vector<int> chord = ladder([&](int d) { for (int t : tonesOf(c.quality)) if ((c.root + t) % 12 == d) return true; return false; });
  const auto nearest = [](const std::vector<int>& v, int key) { return int(std::min_element(v.begin(), v.end(), [&](int a, int b) { return std::abs(a - key) < std::abs(b - key); }) - v.begin()); };
  const auto on = [](const std::vector<int>& v, int k) { return v[size_t(std::clamp(k, 0, int(v.size()) - 1))]; };
  const double* const rhythm = kRhythms[pick(6)];
  const int* const shape = kShapes[pick(7)];
  const int middle = nearest(chord, 72 + pick(5)), first = on(chord, middle + shape[0]);
  std::vector<written::N> n;
  const int steps = 2 + pick(2), way = first > 74 || (first > 70 && pick(2)) ? -1 : 1, home = nearest(scale, first);
  for (int k = steps; k > 0; --k) n.push_back({8 - 0.5 * k, .5, on(scale, home + way * k)});
  double at = 8;
  for (int k = 0; k < 4; ++k) n.push_back({at, rhythm[k], on(chord, middle + shape[k])}), at += rhythm[k];
  int last = -1;
  for (int key = 67; key <= 80; ++key) if (key % 12 == lands && (last < 0 || std::abs(key - n.back().key) < std::abs(last - n.back().key))) last = key;
  const double wait = pick(2) ? 1 : .5;
  n.push_back({12, wait, on(scale, nearest(scale, last) + (n.back().key > last ? 1 : -1))}), n.push_back({12 + wait, 3.6 - wait, last});
  // (the same note twice in a row: one longer one)
  for (size_t k = 1; k < n.size();)
    if (n[k].key == n[k - 1].key) n[k - 1].len += n[k].len, n.erase(n.begin() + long(k));
    else ++k;
  return n;
}

// An ending as it is played. luck: what its trumpet thinks of. which kBySong: the song chooses.
inline Passage ending(const Character& c, double tempo, int chorus, Ending which, uint64_t luck = 0) {
  if (which == kBySong) which = endingOf(c, chorus);
  static constexpr Chord kHome{3, kSix}, kFour{8, kSix}, kFourMinor{8, kMinorSix}, kTwo{5, kMinorSeven}, kFive{10, kSeven}, kSixth{0, kSeven}, kThird{7, kMinorSeven};
  Passage p;
  p.closes = true, p.down = 30;
  const auto harmony = [&](std::vector<Chord> x) { p.chords = std::move(x), p.bars = int(p.chords.size()) / 2; };
  const auto add = [&](Who w, std::vector<written::N> n, double weight, double from = 0) { p.lines.push_back(scene::line(w, std::move(n), from, weight)); };
  const auto alone = [&](int seat, double at, double len, int key, double weight) { add(kSolo, {{at, len, key}}, weight), p.lines.back().seat = seat; };
  int softly = kBassPlays | kGuitarPlays;  // (who plays under the bars before the last)
  std::vector<double> slower;              // (each bar's length over the tempo's)
  switch (which) {
    case kThreeTimes:  // the tune's last turn three times, each from further away
      harmony({kTwo, kFive, kHome, kSixth, kTwo, kFive, kHome, kSixth, kTwo, kFive, kHome, kHome});
      for (int k = 0; k < 3; ++k) add(kCall, {{0, 1.5, 77}, {1.5, .5, 80}, {2, 1, 79}, {3, 1, 74}, {4, k == 2 ? 3.6 : 2.5, 75}}, -2 - 2.5 * k, 8 * k);
      slower = {1, 1, 1, 1.02, 1.12, 1.3};
      break;
    case kSlower:  // over the hill and down, slower and slower
      harmony({kFour, kFourMinor, kHome, kSixth, kTwo, kFive, kHome, kHome});
      add(kCall, {{0, 2, 80}, {2, 1.75, 77}, {4, 1.5, 79}, {5.5, .5, 77}, {6, 1.75, 76}}, -3), add(kCall, {{8, 1.5, 77}, {9.5, .5, 75}, {10, 1.9, 74}, {12, 3.6, 75}}, -5);
      slower = {1.04, 1.1, 1.24, 1.5};
      break;
    case kBassHome:  // the bass goes down the chord by itself, and everybody is home
      harmony({kHome, kHome, kHome, kHome});
      p.figure.bar = {{0, .85, 12, .85}, {1, .85, 9, .8}, {2, .85, 7, .8}, {3, .85, 4, .8}}, p.bass = {kFigure, kRelease};
      add(kCall, {{4, 3.6, 75}}, -5);
      softly = kBassPlays, slower = {1.08, 1.3};
      break;
    case kOneByOne: {  // one chord; one after another puts the instrument down, from the top, and the lowest turns out the light
      harmony({kHome, kHome, kHome, kHome, kHome, kHome, kHome, kHome});
      static constexpr int kKeys[kReeds] = {82, 79, 75, 72, 67, 55};
      static constexpr double kGoes[kReeds] = {3, 5, 7, 9, 11, 15.5};
      for (int s = 0; s < kReeds; ++s) alone(s, 0, kGoes[s], kKeys[s], -5);
      softly = kNoOne, slower = {1, 1, 1.05, 1.1};
      break;
    }
    case kAmen:
      harmony({kFour, kFour, kHome, kHome});
      add(kCall, {{0, 3.8, 80}}, -4), add(kCall, {{4, 3.6, 79}}, -6);
      softly = kBassPlays, slower = {1.1, 1.35};
      break;
    case kEveningAmen:  // the same with a shadow over it: one voice sinks by half steps
      harmony({kFour, kFourMinor, kHome, kHome});
      add(kCall, {{0, 2, 72}, {2, 1.9, 71}, {4, 3.6, 70}}, -4);
      softly = kBassPlays, slower = {1.12, 1.4};
      break;
    case kClarinetsNight: {  // the low voices build the chord, the clarinet comes down to it; and the trumpet, over two chords more, has the last word
      static constexpr int kLands[] = {7, 8, 0, 2, 5};
      static constexpr Chord kTurns[] = {kTwo, kFourMinor, kFive};
      pajupilli::Rng dice(luck);
      const int lands = kLands[dice.next() % 5];
      const Chord turn = kTurns[dice.next() % 3], last{3, lands == 8 ? kSuspended : kSix};  // (the 4th: the chord leaves its third out)
      harmony({kFourMinor, kFourMinor, kHome, kHome, turn, turn, last, last});
      p.stacks = {0, 2};
      add(kFloat, {{1, 1, 83}, {2, 1, 80}, {3, 1, 77}, {4, 1, 79}, {5, 1.4, 75}}, -4);
      add(kHorn, lastWord(turn, lands, dice), -4);
      softly = kBassPlays, slower = {1.08, 1.12, 1.15, 1.35};
      break;
    }
    case kThreeChords:  // the guitar alone, three times (it is the band's quietest: it plays out for once); and the bass
      harmony({kHome, kHome, kHome, kHome});
      softly = kGuitarPlays, p.down = -36, slower = {1, 1.2};
      break;
    case kTwoChords:
      harmony({kFive, kFive, kHome, kHome});
      add(kCall, {{0, .5, 80}, {2, .5, 77}, {4, 1.5, 75}}, -3);
      softly = kBassPlays, slower = {1.04, 1.15};
      break;
    case kDownTheRoad:  // a small riff that walks away
      harmony({kHome, kSixth, kTwo, kFive, kHome, kSixth, kTwo, kFive, kHome, kHome});
      for (int k = 0; k < 4; ++k) add(kRiff, {{0, .5, 70}, {.5, .5, 72}, {1, 1, 75}, {2.5, .5, 72}, {3, .75, 70}}, -2 - 2.5 * k, 4 * k);
      add(kLows, {{16, 3.6, 55}}, -13);
      slower = {1, 1, 1, 1.06, 1.2};
      break;
    case kDownTheStairs:  // all in one line, a step at a time, to the bottom
      harmony({kHome, kHome, kTwo, kFive, kHome, kHome});
      add(kRiff, {{0, 1, 75}, {1, 1, 74}, {2, 1, 72}, {3, 1, 70}, {4, 1, 68}, {5, 1, 67}, {6, 1, 65}, {7, 1, 62}, {8, 3.6, 63}}, -4);
      slower = {1, 1.08, 1.3};
      break;
    case kEveningBells: {  // the chord from the bottom, a voice every beat, all of them ringing on
      harmony({kHome, kHome, kHome, kHome, kHome, kHome});
      static constexpr int kKeys[kReeds] = {82, 79, 75, 72, 67, 55};
      for (int s = 0; s < kReeds; ++s) alone(s, kReeds - 1 - s, 11.4 - (kReeds - 1 - s), kKeys[s], -6);
      softly = kNoOne, slower = {1, 1.05, 1.15};
      break;
    }
    case kLullaby:  // rocking, less and less
      harmony({kHome, kTwo, kHome, kTwo, kHome, kHome});
      add(kCall, {{0, 2, 79}, {2, 1.8, 77}}, -4), add(kCall, {{4, 2, 75}, {6, 1.8, 72}}, -5), add(kCall, {{8, 3.6, 75}}, -7);
      softly = kBassPlays, slower = {1.05, 1.14, 1.35};
      break;
    case kAnswered:  // the clarinet asks, very quietly; yes, say the others
      harmony({kTwo, kFive, kHome, kHome});
      add(kFloat, {{0, .5, 74}, {.5, .5, 77}, {1, 2, 80}}, -4), add(kCall, {{4, 3.6, 75}}, -6);
      softly = kBassPlays, slower = {1.08, 1.3};
      break;
    case kLeansAndLands:  // the whole chord leans in from half a step above
      harmony({{4, kSix}, {4, kSix}, kHome, kHome});
      add(kCall, {{0, 3.8, 80}, {4, 3.6, 79}}, -4);
      softly = kBassPlays, slower = {1.08, 1.35};
      break;
    case kFirstTurn:  // how did it begin? The first turn once more, and it need not go on
      harmony({kHome, kHome, kHome, kHome});
      add(kCall, {{0, 1.5, 79}, {1.5, .5, 77}, {2, 1.75, 75}}, -4), add(kCall, {{4, 3.6, 70}}, -7);
      softly = kBassPlays, slower = {1.08, 1.35};
      break;
    case kFullStop:  // one chord more, short, soft, and that was it
      harmony({kHome, kHome});
      add(kCall, {{0, .75, 75}}, -3);
      break;
    case kHighAndLow:  // the high ones say good night to the low ones, and they to them
      harmony({kFour, kFour, kHome, kHome, kHome, kHome});
      add(kHighs, {{0, 1.75, 80}}, -3), add(kLows, {{2, 1.75, 56}}, -3), add(kHighs, {{4, 1.75, 79}}, -5), add(kLows, {{6, 1.75, 55}}, -5), add(kCall, {{8, 3.6, 75}}, -7);
      softly = kBassPlays, slower = {1.03, 1.08, 1.3};
      break;
    case kLongWayHome:  // round by the fifths, every voice moving as little as it can
      harmony({kThird, kSixth, kTwo, kFive, kHome, kHome});
      add(kCall, {{0, 2, 74}, {2, 1.9, 76}}, -3), add(kCall, {{4, 2, 75}, {6, 1.9, 74}, {8, 3.6, 75}}, -5);
      slower = {1.03, 1.12, 1.35};
      break;
    default:  // once more: the tune's last turn, softer
      harmony({kTwo, kFive, kHome, kHome});
      add(kCall, {{0, 1.5, 77}, {1.5, .5, 80}, {2, 1, 79}, {3, 1, 74}, {4, 3.6, 75}}, -4);
      slower = {1.06, 1.3};
      break;
  }
  p.stretch = slower.empty() ? std::vector<double>(size_t(p.bars), 1.0) : slower;
  // The last chord has 3 to 5 s, whatever the tempo.
  const double bar = 240 / tempo;
  p.stretch.back() = std::clamp(p.stretch.back(), 3 / bar, 5 / bar);
  // Under it the bass's one long note. (A dance's bass and guitar have their pattern's first stroke instead.)
  const bool dances = c.dance != kSwingDance;
  p.groove.assign(size_t(p.bars), {softly, 4});
  if (which == kThreeChords) p.groove[0].until = 3;
  if (which != kOneByOne) p.groove.back() = {kBassPlays, dances ? 1.0 : 4.0};
  if (p.bass.empty()) p.bass.assign(size_t(p.bars), kWalking), p.bass.back() = kRelease;
  p.figure.release = {{0, which == kFullStop ? .9 : 3.4, 0, which == kThreeChords ? 0.05 : 0.72}};
  // (once the last chord stands)
  scene::farewell(p, c, 4 * (p.bars - 1) + 0.35 * 4);
  return p;
}

}  // namespace swing
