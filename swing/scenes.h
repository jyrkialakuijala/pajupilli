// The places songs happen in, as music: what the band and the drummer's traps make of a train, of waiting at a station, of a telephone, of a morning
// at home. A scene is written as
//   an opening        the song's intro (compose with starts true): the place is there before the tune is
//   its returns       four bars between choruses, the same music further on in its story (stage 1, 2, 3)
//   its glimpses      half a bar in the tune's own holes, the ends of the A parts, where another group of the band answers
// All are Passages: chords, lines for groups of players, sounds, and what the rhythm section does in each bar. The engine plays any Passage and
// knows no scene. A new scene is a riff, a call, a ballad line and its sounds: one case in each of the four functions below.
//
// Every passage ends on the tune's dominant with a hole of half a beat or more, and leaves its last two beats to the tune's own pickup, played by
// whoever has the tune next. Written in E flat as the tune is, and moved by kKey here.
//
// An American engine driver's signals of the time: two long, "brakes off, we go"; long long short long, a road crossing; one long, a station ahead.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "bassfigures.h"
#include "dances.h"
#include "song.h"
#include "traps.h"
#include "tune.h"

namespace swing {

// Who plays a line: the reeds in octaves; a call: the reeds voiced as the page has it, or the quartet; the clarinet alone; one tenor alone, late;
// the section split in two, a tenor with the baritone an octave under it, and the altos with the other tenor in a chord.
enum Who { kRiff, kCall, kFloat, kLatecomer, kLows, kHighs, kSolo, kHorn };  // (kSolo: the one reed `seat`; kHorn: the trumpet)
struct Line { Who who; std::vector<Note> notes; double weight; int seat = 0; };  // (weight: dB over the usual)

enum Rhythm { kNoOne = 0, kBassPlays = 1, kGuitarPlays = 2, kHatPlays = 4, kKickPlays = 8, kAllPlay = 15 };
struct Groove { int who; double until; };                          // (until: beats into the bar)

struct Passage {
  int bars = 0;
  int even = 0;                 // (so many bars from the first go straight, without swing)
  bool opens = false;           // (the song's opening, not a return)
  bool closes = false;          // (the song's ending: endings.h)
  int down = 0;                 // (how much less the rhythm section plays at its end, in steps of the velocity)
  std::vector<Chord> chords;    // two to a bar
  std::vector<double> stretch;  // each bar's length over the tempo's
  std::vector<Groove> groove;
  std::vector<BassBar> bass;    // (none: it walks)
  Figure figure;                // (what it plays where it does not)
  std::vector<Line> lines;
  std::vector<Sound> sounds;
  std::vector<int> stacks;      // bars in which a chord is built up a voice at a time and held
  Chord at(double beat) const {
    Chord c = chords[size_t(std::clamp(int(beat / 2), 0, int(chords.size()) - 1))];
    c.root = (c.root + kKey + 12) % 12;
    return c;
  }
};

namespace scene {
using written::N;
inline Line line(Who who, std::vector<N> notes, double from = 0, double weight = 0) {
  Line l{who, {}, weight, 0};
  double end = -1;
  for (const N& n : notes) l.notes.push_back({from + n.at, n.len, n.key + kKey, n.at > end + 0.1}), end = n.at + n.len;
  return l;
}

// How much of the real thing is heard, and how near: a serious song only hints.
struct Real { double level, near; };
inline Real realOf(double humour) { return {0.45 + 0.65 * humour, std::clamp(0.35 + 0.75 * humour, 0.0, 1.0)}; }

// A bell's trill for the reeds: two notes in turn, as fast as fingers go.
inline std::vector<N> trill(double at, double len, int low, int high, double tempo) {
  std::vector<N> out;
  const double step = tempo > 125 ? 0.5 : 0.25;
  for (double t = 0; t < len - 1e-6; t += step) out.push_back({at + t, step, int(std::lround(t / step)) & 1 ? low : high});
  return out;
}

// Everyone for himself: the reeds come in one after another and run about in semitones, wider, louder and twice as fast, until one by one they
// find their note of the tune's first chord and stay on it. The runs' lengths have no common measure, so nothing repeats. out: beats until the first arrives.
inline void chaos(Passage& p, double out, double all, double tempo) {
  static constexpr int kStart[kReeds] = {75, 70, 67, 63, 58, 46}, kEnd[kReeds] = {82, 79, 75, 72, 67, 55}, kLeast[kReeds] = {58, 56, 55, 50, 50, 40}, kMost[kReeds] = {90, 82, 80, 76, 74, 64};
  static constexpr int kRun[kReeds] = {7, 5, 11, 6, 9, 4}, kOrder[kReeds] = {4, 0, 3, 1, 5, 2};
  for (int s = 0; s < kReeds; ++s) {
    const double in = out * 0.11 * kOrder[s], home = out + 0.5 * kOrder[s];
    std::vector<N> n;
    int key = kStart[s], way = s & 1 ? 1 : -1, left = kRun[s];
    for (double t = std::round(in * 2) / 2; t < home - 1e-6;) {
      const double len = std::min((t < 0.45 * out ? 0.5 : 0.25) * (tempo > 125 ? 2 : 1), home - t);
      n.push_back({t, len, key});
      t += len, key += way;
      if (--left <= 0 || key <= kLeast[s] || key >= kMost[s]) way = key <= kLeast[s] ? 1 : key >= kMost[s] ? -1 : -way, left = 2 + (kRun[s] * int(n.size()) + 3) % 9;
    }
    n.push_back({home, all - 4.25 - home, kEnd[s]});
    p.lines.push_back(line(kSolo, std::move(n), 0, 1)), p.lines.back().seat = s;
  }
}

// Everyone in a tempo and on a note of their own. The tempos glide to the band's so that all of them, wherever they began, arrive at `meet` on one
// beat: counted back from there, a player has had u + (r - 1) u^2 / 2 meet beats u beats before it. There they strike the tune's first chord; silence; and the
// same stroke again, on the dominant, starts the song.
inline double strokesBefore(double r, double u, double meet) { return u + (r - 1) * u * u / (2 * meet); }
inline std::vector<double> ownTempo(double r, double meet) {
  std::vector<double> at;
  for (double u = meet - 1 / 64.0; u > 1e-6; u -= 1 / 64.0) if (std::floor(strokesBefore(r, u + 1 / 64.0, meet)) > std::floor(strokesBefore(r, u, meet)) && strokesBefore(r, u, meet) > 0.2) at.push_back(meet - u);
  return at;
}
inline void ownTempos(Passage& p, double meet, double again, int stage) {
  static constexpr double kRate[kReeds] = {1.62, 0.71, 2.23, 1.27, 0.55, 0.89};
  static constexpr int kOwn[kReeds] = {87, 73, 69, 66, 56, 47}, kChord[kReeds] = {82, 79, 75, 72, 67, 55}, kLast[kReeds] = {82, 80, 77, 74, 68, 58};
  for (int s = 0; s < kReeds; ++s) {
    const std::vector<double> at = ownTempo(kRate[(s + stage) % kReeds], meet);
    std::vector<N> n;
    for (size_t i = 0; i < at.size(); ++i) n.push_back({at[i], std::min(0.45, 0.6 * ((i + 1 < at.size() ? at[i + 1] : meet) - at[i])), kOwn[s]});
    n.push_back({meet, 0.5, kChord[s]}), n.push_back({again, 0.5, kLast[s]});
    p.lines.push_back(line(kSolo, std::move(n), 0, 2)), p.lines.back().seat = s;
  }
}

// Four bars that swing: E flat 6, C 7, F minor 7, B flat 7. The riff is the place's rhythm, the call its voice.
inline void riffs(Passage& p, Scene s, double from, double tempo, int stage, Dance dance) {
  const auto add = [&](Who w, std::vector<N> n, double weight = 0) { p.lines.push_back(line(w, std::move(n), from, weight)); };
  switch (s) {
    case kTrainRide:  // the wheels over the joints, da-da-dum, and the whistle leaning up into its chord
      add(kRiff, {{0, .5, 67}, {.5, .5, 67}, {1, 1, 70}, {2, .5, 67}, {2.5, .5, 67}, {3, 1, 70}, {4, .5, 67}, {4.5, .5, 67}, {5, .75, 70}});
      add(kCall, {{5.75, .25, 75}, {6, 1.75, 76}}, 1);
      add(kRiff, {{8, .5, 68}, {8.5, .5, 68}, {9, 1, 72}, {10, .5, 68}, {10.5, .5, 68}, {11, .75, 72}});
      add(kCall, {{11.75, .25, 76}, {12, 1.25, 77}}, 1);
      break;
    case kStation:  // tick, tock; a sigh; tick, tock; a question
      add(kRiff, {{0, 1, 70}, {1, 1, 67}, {2, 1, 70}, {3, 1, 67}, {4, 1, 70}, {5, 1, 67}});
      add(kCall, {{6, .5, 79}, {6.5, 1.25, 76}});
      add(kRiff, {{8, 1, 72}, {9, 1, 68}, {10, 1, 72}, {11, .75, 68}});
      add(kCall, {{12, .5, 74}, {12.5, .75, 80}});
      break;
    case kTelephone:  // it rings; "hel-lo?"; it rings; "hel-LO?"
      add(kCall, trill(0, 1.5, 79, 82, tempo), -1), add(kCall, trill(2, 1.5, 79, 82, tempo), -1);
      add(kRiff, {{4.5, .5, 64}, {5, 1.75, 70}});
      add(kCall, trill(8, 1.5, 77, 80, tempo), -1), add(kCall, trill(10, 1.5, 77, 80, tempo), -1);
      add(kRiff, {{12, .5, 65}, {12.5, .75, 74}}, 1);
      break;
    case kMorning:  // a yawn, another, then up and about, and the water boils
      add(kRiff, {{0, 1.5, 75}, {1.5, .5, 74}, {2, 1.5, 72}, {4, 1.5, 76}, {5.5, .5, 74}, {6, 1.5, 70}});
      add(kRiff, {{8, .5, 68}, {8.5, .5, 72}, {9, 1, 75}, {10, .5, 68}, {10.5, .5, 72}});
      add(kCall, tempo > 125 ? std::vector<N>{{11, .5, 75}, {11.5, .5, 77}, {12, .5, 79}, {12.5, .75, 80}} : std::vector<N>{{11, .25, 74}, {11.25, .25, 75}, {11.5, .25, 76}, {11.75, .25, 77}, {12, .25, 78}, {12.25, .25, 79}, {12.5, .75, 80}});
      break;
    case kOffice: {  // typing, the bell; typing, the bell, and the carriage goes back
      std::vector<N> n;
      const auto type = [&](double at, int key) { if (tempo > 125) n.push_back({at, .5, key}); else n.push_back({at, .25, key}), n.push_back({at + .25, .25, key}); };
      type(0, 70), n.push_back({.5, .5, 70}), n.push_back({1, .5, 72}), type(1.5, 70), n.push_back({2, .5, 67}), type(2.5, 67), n.push_back({3, .5, 70}), type(3.5, 67);
      n.push_back({4, .5, 67}), type(4.5, 67), n.push_back({5, .5, 70});
      type(8, 68), n.push_back({8.5, .5, 68}), n.push_back({9, .5, 72}), type(9.5, 68), n.push_back({10, .5, 68}), type(10.5, 72), n.push_back({11, .5, 75});
      add(kRiff, std::move(n));
      add(kCall, {{6, 1, 82}}, 2), add(kCall, {{12, .5, 82}, {12.5, .75, 77}}, 2);
      break;
    }
    case kOldCar:  // chugging along, and ah-OO-ga
      if (stage == 2) {  // (it does not go any more; nor do they)
        add(kHighs, {{0, .5, 75}, {.5, .5, 79}, {1, .5, 75}, {2, .5, 75}, {2.5, .5, 79}, {3, .5, 75}, {4.5, .5, 76}, {6, .5, 74}});
        add(kLows, {{0, .5, 51}, {1, .5, 55}, {2, .5, 51}, {3, .5, 55}, {4, .5, 52}, {5.5, .5, 55}, {7, 1, 54}, {8, 1.5, 53}});
        add(kCall, {{11.5, .5, 75}, {12, .75, 80}, {12.75, .5, 74}}, 2);
        break;
      }
      add(kLows, {{0, .5, 51}, {1, .5, 55}, {2, .5, 51}, {3, .5, 55}, {4, .5, 52}, {5, .5, 55}, {8, .5, 53}, {9, .5, 56}, {10, .5, 53}, {11, .5, 56}});
      add(kHighs, {{.5, .5, 75}, {1.5, .5, 79}, {2, .5, 75}, {2.5, .5, 75}, {3.5, .5, 79}, {4.5, .5, 76}, {8.5, .5, 77}, {9.5, .5, 80}, {10, .5, 77}, {10.5, .5, 77}});
      add(kCall, {{5.5, .5, 72}, {6, 1, 79}, {7, .75, 74}}, 2), add(kCall, {{11.5, .5, 75}, {12, .75, 80}, {12.75, .5, 74}}, 2);
      break;
    case kRainyDay:  // drops, one here, one there; then it runs down the gutter; the third time up again, the sun is out
      add(kHighs, {{0, .5, 79}, {1.5, .5, 75}, {2.5, .5, 72}, {3, .5, 75}, {4, .5, 76}, {5.5, .5, 79}, {6, .5, 74}, {7, .5, 76}});
      if (stage == 3) add(kRiff, {{8, .5, 65}, {8.5, .5, 68}, {9, .5, 70}, {9.5, .5, 72}, {10, .5, 75}, {10.5, .5, 72}, {11, .5, 75}, {11.5, .5, 77}});
      else add(kRiff, {{8, .5, 77}, {8.5, .5, 75}, {9, .5, 72}, {9.5, .5, 75}, {10, .5, 72}, {10.5, .5, 68}, {11, .5, 72}, {11.5, .5, 68}});
      add(kCall, {{12, 1.25, stage == 3 ? 82 : 77}});
      break;
    case kLaundry:  // the drum goes round: up one side, over, down; at the end three beeps. The third time it spins
      if (stage == 3) {
        std::vector<N> n;
        for (int k = 0; k < 23; ++k) n.push_back({.5 * k, .5, 60 + (2 * k + 1) / 3 + (k & 1 ? 3 : 0)});
        add(kRiff, std::move(n));
      } else {
        add(kRiff, {{0, .5, 63}, {.5, .5, 67}, {1, .5, 70}, {1.5, .5, 67}, {2, .5, 63}, {2.5, .5, 67}, {3, .5, 70}, {3.5, .5, 67}, {4, .5, 64}, {4.5, .5, 67}, {5, .5, 70}, {5.5, .5, 67}});
        add(kCall, {{6, .5, 79}, {6.5, 1, 76}}, 1);
        add(kRiff, {{8, .5, 65}, {8.5, .5, 68}, {9, .5, 72}, {9.5, .5, 68}, {10, .5, 65}, {10.5, .5, 68}, {11, .5, 72}});
      }
      add(kCall, {{12, .5, 82}, {12.5, .5, 82}, {13, .5, 82}});
      break;
    case kCrossing:  // ump, tsi, ump, tsi (straight, at the car's own speed), and as it goes, a long breath out
      for (double b = 0; b < 12; ++b) p.lines.push_back(line(kLows, {{b, .5, b < 4 ? 51 : b < 8 ? 52 : 53}}, from, 2));
      add(kHighs, {{.5, .5, 79}, {1.5, .5, 79}, {2.5, .5, 79}, {3.5, .5, 79}, {4.5, .5, 79}, {5.5, .5, 79}, {6.5, .5, 79}, {7, .5, 76}, {7.5, .5, 79}, {8, .5, 80}, {9.5, .5, 80}, {10.5, .5, 77}, {11, .5, 80}});
      add(kCall, {{12, 1.25, 77}}, -2);
      break;
    case kBirdsong:  // cuckoo, on its own third; two tits; cuckoo; and the clarinet is a blackbird
      add(kCall, {{0, .75, 79}, {1, 1, 75}}), add(kHighs, {{2, .5, 82}, {2.5, .5, 79}, {3, .5, 82}, {3.5, .5, 79}}, -2);
      add(kCall, {{4, .75, 79}, {5, 1, 76}}), add(kHighs, {{6, .5, 82}, {6.5, .5, 79}, {7, .5, 82}, {7.5, .5, 79}}, -2);
      add(kFloat, {{8, .5, 80}, {8.5, .5, 84}, {9, 1, 87}, {10, .5, 84}, {10.5, .5, 80}, {11, .75, 84}}, 2);
      add(kCall, {{12, .5, 80}, {12.5, .75, 77}});
      break;
    case kFireplace:  // a warm low note, and sparks
      add(kLows, {{0, 3.5, 51}, {4, 3.5, 52}, {8, 3.5, 53}, {12, 1.25, 53}}, -2);
      add(kHighs, {{1.5, .5, 79}, {3, .5, 75}, {3.5, .5, 79}, {5.5, .5, 76}, {6.5, .5, 79}, {7, .5, 82}, {9.5, .5, 80}, {11, .5, 77}, {11.5, .5, 80}, {12.5, .5, 80}}, -2);
      break;
    case kFarm: {  // the cock, the cow, the lambs, the pigs
      add(kHighs, {{0, .5, 75}, {.5, .5, 79}, {1, .5, 75}, {1.5, 2, 82}}, 2);
      add(kLows, {{4, .5, 51}, {4.5, 2.75, 52}}, 3);
      std::vector<N> n;
      for (double t = 8; t < 9.9; t += tempo > 125 ? .5 : .25) n.push_back({t, tempo > 125 ? .5 : .25, 80});
      add(kHighs, std::move(n), 1);
      add(kLows, {{10, .5, 53}, {10.5, .5, 56}, {11, .5, 53}, {11.5, .5, 56}}, 3);
      add(kCall, {{12, .5, 77}, {12.5, .75, 80}}, 1);
      break;
    }
    case kWolves:  // on tiptoe through the wood; one howls, others answer
      add(kLows, {{0, .5, 51}, {1, .5, 55}, {2, .5, 54}, {3, .5, 55}, {4, .5, 52}, {5, .5, 55}, {6, .5, 54}, {7, .5, 55}, {8, .5, 53}, {9, .5, 56}, {10, .5, 55}, {11, .5, 56}});
      add(kFloat, {{0, .5, 75}, {.5, 3, 82}, {8, .5, 77}, {8.5, 2.75, 84}}, 3);
      add(kHighs, {{4, .5, 74}, {4.5, 3, 79}}, 1);
      add(kCall, {{12, 1.25, 77}});
      break;
    case kFootsteps:  // someone walks; someone else, in high heels, twice as fast; they fall in step
      add(kLows, {{0, .5, 51}, {1, .5, 55}, {2, .5, 56}, {3, .5, 57}, {4, .5, 58}, {5, .5, 57}, {6, .5, 55}, {7, .5, 52}, {8, .5, 53}, {9, .5, 55}, {10, .5, 56}, {11, .5, 57}});
      add(kHighs, {{4, .25, 79}, {4.5, .25, 76}, {5, .25, 79}, {5.5, .25, 76}, {6, .25, 82}, {6.5, .25, 79}, {7, .25, 82}, {7.5, .25, 79}, {8, .25, 80}, {9, .25, 77}, {10, .25, 80}, {11, .25, 82}});
      add(kCall, {{12, .5, 80}, {13, .4, 80}}, 1);
      break;
    case kSkating:  // long strokes, a run-up, the air, the landing; and a spin
      add(kRiff, {{0, 2, 67}, {2, 2, 70}, {4, 1.5, 72}, {5.5, .5, 67}, {6, .5, 70}, {6.5, .5, 72}, {7, .5, 76}});
      add(kCall, {{8.5, 1.25, 80}}, 2);
      add(kRiff, {{10, 1.75, 72}});
      add(kCall, trill(12, 1.25, 77, 80, tempo));
      break;
    case kDanceFloor: {  // the reeds dance the steps, up and down the chord
      static constexpr int kTones[3][4] = {{67, 70, 72, 70}, {67, 70, 72, 76}, {68, 72, 75, 72}};
      std::vector<N> n;
      int k = 0;
      for (int half = 0; half < 2; ++half)
        for (const Stroke& x : patternOf(dance).steps) {
          const double at = 8 * half + x.at;
          if (at < 11.6) n.push_back({at, x.len < .25 ? .25 : .5, kTones[int(at / 4)][k++ & 3]});
        }
      add(kRiff, std::move(n), 1);
      add(kCall, {{12, .5, 80}, {13, .4, 77}}, 2);
      break;
    }
    case kAnnouncement:  // blong, blong, blong, blong; the announcer; blong, blong, blong, blong, and the train may go
      add(kHighs, {{0, .75, 75}, {1, .75, 75}, {2, .75, 75}, {3, .75, 75}}, 2);
      add(kLows, {{4, .5, 52}, {4.5, .5, 55}, {5, .5, 58}, {5.5, .5, 55}, {6, .5, 52}, {6.5, .5, 57}, {7, .75, 55}}, 2);
      add(kHighs, {{8, .75, 77}, {9, .75, 77}, {10, .75, 77}, {11, .75, 77}}, 2);
      add(kCall, {{12, 1.25, 80}}, 2);
      break;
    case kBigEngine:  // the starter, again, again .. and it runs
      add(kHighs, trill(0, 1.5, 74, 77, tempo)), add(kHighs, trill(2, 1.5, 75, 78, tempo), 1), add(kHighs, trill(4, 2, 76, 79, tempo), 2);
      add(kLows, {{6, 1.75, 52}, {8, .5, 53}, {8.5, .5, 53}, {9, .5, 56}, {9.5, .5, 53}, {10, .5, 53}, {10.5, .5, 56}, {11, .75, 53}}, 3);
      add(kCall, {{12, .5, 77}, {12.5, .75, 80}}, 2);
      break;
    case kChaos: case kOwnTempos: break;  // (compose has them)
    case kChurchBells: {  // ringing the changes: four notes from the top down, and every bar two of them change places
      static constexpr int kRounds[3][4] = {{82, 79, 75, 70}, {79, 82, 70, 76}, {80, 75, 77, 72}};
      for (int b = 0; b < 3; ++b) for (int k = 0; k < 4; ++k) add(kHighs, {{4.0 * b + k, .9, kRounds[b][k]}}, k ? 0 : 2);
      add(kLows, {{0, 3.75, 51}, {4, 3.75, 52}, {8, 3.75, 53}});
      add(kCall, {{12, 1.25, 77}}, 1);
      break;
    }
    case kHarbour:  // the swell comes in and runs out; a foghorn; gulls
      add(kRiff, {{0, 1.5, 63}, {1.5, .5, 67}, {2, 1, 72}, {3, 1, 70}, {4, 1.5, 64}, {5.5, .5, 67}, {6, 1, 72}, {7, .75, 70}});
      add(kHighs, {{8, .25, 77}, {8.25, 1.25, 82}, {9.75, .25, 77}, {10, .75, 80}, {11, .75, 77}}, 1), add(kLows, {{8, 3.5, 53}}, 3);
      add(kCall, {{12, 1.25, 77}});
      break;
    case kCafe:  // everyone talks at once; two clink; and the order: two coffees, please
      add(kLows, {{0, .5, 51}, {.5, .5, 55}, {1, .5, 53}, {1.5, .5, 58}, {2.5, .5, 55}, {3, .5, 51}, {4, .5, 52}, {4.5, .5, 58}, {5, .5, 55}, {6, .5, 57}, {6.5, .5, 55}, {7, .5, 52}});
      add(kHighs, {{0, .5, 75}, {1, .5, 79}, {1.5, .5, 76}, {2, .5, 79}, {3.5, .5, 82}, {4.5, .5, 76}, {5, .5, 79}, {5.5, .5, 74}, {6, .5, 76}, {7.5, .25, 82}});
      add(kCall, {{8, .5, 80}, {8.5, .5, 77}, {9, 1, 80}, {10.5, .5, 75}, {11, .75, 77}, {12, .5, 80}, {12.5, .75, 77}}, 2);
      break;
    case kSummerNight: {  // crickets high up, a frog, and a slow wind between them
      const double x = tempo > 125 ? .5 : .25;
      std::vector<N> n;
      for (double t : {0.0, 2.0, 4.0, 6.0}) for (int k = 0; k < 3; ++k) n.push_back({t + k * x, x, t < 4 ? 82 : 79});
      add(kHighs, std::move(n), -2);
      add(kLows, {{1.5, .5, 51}, {3, .5, 51}, {3.5, .5, 51}, {5.5, .5, 52}, {7, .5, 52}, {7.5, .5, 52}}, 2);
      add(kRiff, {{8, 1.5, 65}, {9.5, .5, 68}, {10, 1.75, 72}});
      add(kCall, {{12, 1.25, 77}});
      break;
    }
    case kOldRecord:  // the tune's first turn, and the needle is stuck: again, again; a push, and on it goes
      add(kCall, {{0, 1.5, 79}, {1.5, .5, 77}, {2, .5, 75}, {2.5, .5, 79}, {3, 1.5, 79}, {4.5, .5, 77}, {5, .5, 76}, {5.5, .5, 79}, {6, 1.5, 79}, {7.5, .5, 77}, {8, .5, 75}, {8.5, .5, 80}, {9, .5, 75}, {9.5, .5, 80}, {10, .5, 75}, {10.5, .5, 80}});
      add(kCall, {{12, .5, 80}, {12.5, .75, 77}}, 2);
      break;
    case kClock:  // tick, tock, and it begins to swing; and it strikes
      add(kHighs, {{0, .25, 79}, {2, .25, 79}, {4, .25, 79}, {5.5, .25, 79}, {6, .25, 79}, {7.5, .25, 79}});
      add(kLows, {{1, .25, 55}, {3, .25, 55}, {5, .25, 55}, {7, .25, 55}});
      add(kCall, {{8, 1, 80}, {9, 1, 77}, {10, 1, 79}, {11, .75, 75}, {12, 1.25, 77}}, 1);
      break;
    default:  // the tune's own opening turn, climbing, and three stabs
      add(kRiff, {{0, 1.5, 67}, {1.5, .5, 65}, {2, .5, 63}, {2.5, 1, 67}, {4, 1.5, 70}, {5.5, .5, 67}, {6, .5, 64}, {6.5, 1, 70}});
      add(kRiff, {{8, .5, 68}, {8.5, .5, 70}, {9, .5, 72}, {9.5, 1, 75}});
      add(kCall, {{11, .5, 77}, {11.5, .5, 77}, {12.5, .75, 80}}, 1);
      break;
  }
}

// Four bars of a ballad: A flat minor 6, E flat 6, F minor 7, B flat 7. The low voices build the chord, the clarinet has a line over it.
inline void floats(Passage& p, Scene s, double from, double tempo) {
  const auto add = [&](Who w, std::vector<N> n, double weight = 0) { p.lines.push_back(line(w, std::move(n), from, weight)); };
  p.stacks = {int(from / 4), int(from / 4) + 2};
  switch (s) {
    case kTrainRide:  // a whistle over the hills: the same long note leaned into twice, lower the second time
      add(kFloat, {{3.5, .5, 78}, {4, 3, 79}, {7.5, .5, 76}, {8, 3, 77}, {12, 1.25, 74}});
      break;
    case kStation:  // looking up the line, and looking down
      add(kFloat, {{4, 1.5, 75}, {5.5, .5, 79}, {6, 1.75, 82}, {8, 1.5, 80}, {9.5, .5, 77}, {10, 1.5, 75}, {12, 1.25, 74}});
      break;
    case kTelephone:  // it rings in an empty room
      add(kFloat, trill(4, 1.5, 79, 82, tempo), -4), add(kFloat, trill(8, 1.5, 77, 80, tempo), -6), add(kFloat, {{10.5, .5, 77}, {11, 1, 75}, {12, 1.25, 74}});
      break;
    case kMorning:  // the light comes: up the chord, unhurried
      add(kFloat, {{4, 1, 70}, {5, 1, 72}, {6, 1.75, 75}, {8, 1, 72}, {9, 1, 75}, {10, 1.5, 80}, {12, 1.25, 77}});
      break;
    case kOffice:  // a letter late at night, a few words at a time
      add(kFloat, {{4, .5, 75}, {4.5, .5, 75}, {5, 1.5, 79}, {8, .5, 77}, {8.5, .5, 77}, {9, .5, 80}, {9.5, 1.75, 79}, {12, 1.25, 77}});
      break;
    case kOldCar:  // the road home, over one hill and the next
      add(kFloat, {{4, 1, 72}, {5, 1, 75}, {6, 1.75, 79}, {8, 1, 74}, {9, 1, 77}, {10, 1.5, 80}, {12, 1.25, 77}});
      break;
    case kRainyDay:  // drops on the window, each on its way down
      add(kFloat, {{4, .5, 87}, {5.5, .5, 82}, {6.5, 1.25, 79}, {8, .5, 84}, {9, .5, 80}, {10, 1.75, 75}, {12, 1.25, 74}});
      break;
    case kLaundry:  // round and round, watching it
      add(kFloat, {{4, .5, 70}, {4.5, .5, 75}, {5, .5, 79}, {5.5, .5, 75}, {6, 1.75, 70}, {8, .5, 72}, {8.5, .5, 77}, {9, .5, 80}, {9.5, .5, 77}, {10, 1.75, 72}, {12, 1.25, 74}});
      break;
    case kCrossing:  // someone else's party goes by
      add(kFloat, {{4, 2.5, 82}, {6.5, 1.25, 79}, {8, 2.5, 80}, {10.5, 1, 77}, {12, 1.25, 74}});
      break;
    case kBirdsong:  // the cuckoo far away, and a blackbird after the rain
      add(kFloat, {{4, .75, 79}, {5, 1.5, 75}, {8, .5, 80}, {8.5, .5, 84}, {9, 1, 87}, {10, .5, 84}, {10.5, 1, 80}, {12, 1.25, 77}});
      break;
    case kFireplace:  // close together, hardly moving
      add(kFloat, {{4, 1.5, 70}, {5.5, .5, 72}, {6, 1.75, 70}, {8, 1.5, 72}, {9.5, .5, 74}, {10, 1.75, 72}, {12, 1.25, 70}});
      break;
    case kFarm:  // evening, the cows come home
      add(kFloat, {{4, .5, 74}, {4.5, 2, 75}, {8, .5, 71}, {8.5, 2, 72}, {12, 1.25, 74}});
      break;
    case kWolves:  // the long howl, and its answer from the other side
      add(kFloat, {{3.5, .5, 75}, {4, 2.75, 82}, {6.75, .75, 79}, {8, .5, 77}, {8.5, 2.25, 84}, {10.75, .75, 80}, {12, 1.25, 74}});
      break;
    case kFootsteps:  // walking home alone
      add(kFloat, {{4, 1, 75}, {5, 1, 74}, {6, 1.75, 72}, {8, 1, 72}, {9, 1, 71}, {10, 1.5, 70}, {12, 1.25, 74}});
      break;
    case kSkating:  // round the pond by moonlight
      add(kFloat, {{4, 1.5, 75}, {5.5, .5, 79}, {6, 2, 82}, {8, 1.5, 84}, {9.5, .5, 82}, {10, 1.75, 80}, {12, 1.25, 77}});
      break;
    case kDanceFloor:  // the last two on the floor
      add(kFloat, {{4, 1.5, 79}, {5.5, .5, 75}, {6, 1.75, 72}, {8, 1.5, 77}, {9.5, .5, 75}, {10, 1.75, 72}, {12, 1.25, 74}});
      break;
    case kAnnouncement:  // the last train
      add(kFloat, {{4, 1, 82}, {5, 1.5, 79}, {8, 1, 80}, {9, 1.5, 77}, {12, 1.25, 74}});
      break;
    case kBigEngine:  // it runs, and there is all night to drive
      add(kFloat, {{4, 1, 70}, {5, 1, 74}, {6, 1.75, 79}, {8, 1, 72}, {9, 1, 77}, {10, 1.5, 80}, {12, 1.25, 82}});
      break;
    case kChurchBells:  // over the fields on a Sunday
      add(kFloat, {{4, 1, 82}, {5, 1, 79}, {6, 1.75, 75}, {8, 1, 80}, {9, 1, 77}, {10, 1.75, 72}, {12, 1.25, 74}});
      break;
    case kHarbour:  // the boat has gone, the water goes on
      add(kFloat, {{4, 1.5, 70}, {5.5, .5, 75}, {6, 1.75, 79}, {8, 1.5, 72}, {9.5, .5, 77}, {10, 1.75, 80}, {12, 1.25, 74}});
      break;
    case kCafe:  // the last two at the corner table
      add(kFloat, {{4, .5, 75}, {4.5, 1, 77}, {5.5, 1.5, 75}, {8, .5, 72}, {8.5, 1, 75}, {9.5, 1.75, 72}, {12, 1.25, 74}});
      break;
    case kSummerNight:  // nothing happens, beautifully
      add(kFloat, {{4, 3.5, 79}, {8, 1.5, 77}, {9.5, .5, 75}, {10, 1.75, 72}, {12, 1.25, 74}});
      break;
    case kOldRecord:  // an old song, from the other room
      add(kFloat, {{4, 1.5, 79}, {5.5, .5, 77}, {6, .5, 75}, {6.5, 1.25, 79}, {8, 1.5, 80}, {9.5, .5, 79}, {10, .5, 77}, {10.5, 1.25, 80}, {12, 1.25, 77}});
      break;
    case kClock:  // it is late
      add(kFloat, {{4, 1, 79}, {5, 1, 75}, {6, 1.75, 77}, {8, 1, 77}, {9, 1, 72}, {10, 1.75, 75}, {12, 1.25, 74}});
      break;
    default:  // the bridge's falling line
      add(kFloat, {{4, 1.5, 79}, {5.5, .5, 77}, {6, 1.75, 75}, {8, 1.5, 80}, {9.5, .5, 79}, {10, .5, 77}, {10.5, 1, 75}, {12, 1.25, 74}});
      break;
  }
}

// So many seconds, as beats.
inline double tempoLen(const Character& c, double seconds) { return seconds * mannerOf(c).tempo / 60; }

// A car's stereo has its own speed, about 132 a minute, and no swing. The band's beats go into it once, one and a half times or twice.
inline double carsBeats(double tempo) {
  double best = 1;
  for (double x : {1.5, 2.0}) if (std::fabs(std::log(tempo * x / 132)) < std::fabs(std::log(tempo * best / 132))) best = x;
  return best;
}

// The place itself. lead: the beats before the reeds come in. The passage's last bar's third beat is where the tune's pickup begins.
inline void sounds(Passage& p, Scene s, const Character& c, int stage, bool starts, double lead) {
  const Real r = realOf(c.humour);
  const bool ballad = isBallad(c);
  const double all = 4.0 * p.bars, stop = all - 2.75;
  const auto add = [&](Trap t, double at, double len, double level, double near) { p.sounds.push_back({t, at, len, level * r.level, near}); };
  // The engine's exhausts, `first` a beat at the beginning, `last` at `there`, and from there on so many; one in four is heavier.
  const auto engine = [&](double first, double last, double there, double end, double level, double near) {
    const auto turned = [&](double t) { const double x = std::min(t, there); return first * x + (last - first) * std::pow(x, 2.2) / (2.2 * std::pow(there, 1.2)) + last * std::max(0.0, t - there); };
    const double whole = std::ceil(turned(there)) - turned(there);
    int k = 0;
    for (double t = 0, before = whole - 1; t < end; t += 1 / 64.0) {
      const double now = turned(t) + whole;
      if (std::floor(now + 1e-9) > std::floor(before + 1e-9)) add(kChuff, t, 0.1, level * (k++ & 3 ? 0.62 : 1), near);
      before = now;
    }
  };
  switch (s) {
    case kTrainRide:
      if (starts) {
        add(kSteam, 0, 1.5, 0.8, r.near);
        engine(ballad ? 0.34 : 0.6, ballad ? 1 : 2, 0.62 * all, stop, ballad ? 0.6 : 1, r.near);
        const double at = lead > 8 ? 4 : 1;
        add(kTrainWhistle, at, 1.5, 0.9, r.near), add(kTrainWhistle, at + 2, 2.5, 1, r.near);  // two long: we go
        if (p.bars > 4) add(kEngineBell, 0, .2, 0.7, r.near), add(kEngineBell, 1, .2, 0.6, r.near), add(kEngineBell, 2, .2, 0.6, r.near);
      } else {
        for (double t = 0; t < stop; t += 0.5) add(kChuff, t, 0.1, std::fmod(t, 2) == 0 ? 0.8 : 0.5, r.near);
        const double far = stage == 2 ? 0.55 : 1;  // (a road crossing; the second one from the back of the train)
        add(kTrainWhistle, 0, 1.4, 0.8, far * r.near), add(kTrainWhistle, 2, 1.4, 0.8, far * r.near), add(kTrainWhistle, 4, .4, 0.8, far * r.near), add(kTrainWhistle, 5, 2.2, 0.9, far * r.near);
      }
      for (double t = starts ? std::ceil(0.62 * all / 2) * 2 : 0; t < stop; t += 2) add(kRailJoint, t, .1, ballad ? 0.5 : 0.9, r.near), add(kRailJoint, t + 0.5, .1, ballad ? 0.35 : 0.65, r.near);
      break;
    case kStation: {
      for (int b = 0; b < (isJoking(c.humour) ? all : stop); ++b) add(b & 1 ? kTock : kTick, b, .1, 0.8, std::max(0.6, r.near));
      // One long: a station ahead. Nearer each time, and the third time it is here.
      static constexpr double kNear[4] = {0.05, 0.22, 0.45, 0.95};
      const double near = kNear[stage & 3];
      add(kTrainWhistle, lead > 0 ? lead - 4 : all - 12, 2.75, 0.9, near);
      if (stage == 3) {
        engine(1.9, 0.45, 0.8 * all, stop, 0.9, 0.9);  // (slowing down)
        for (int b = 6; b < stop; ++b) add(kEngineBell, b, .2, 0.55, 0.9);
        add(kSteam, all - 4, 1.2, 1, 0.95);
      }
      break;
    }
    case kTelephone:
      for (double t = 0; t < std::max(1.0, lead); t += 4) add(kPhoneRing, t, 2, 0.9, r.near);
      add(kPhoneRing, all - 8, 1.6, 0.9, r.near);
      if (isJoking(c.humour)) add(kPhoneRing, stop, .3, 0.8, r.near);  // (and once more as they lift it)
      break;
    case kMorning:
      for (int b = 0; b < stop; ++b) if (!starts || b >= 4) add(b & 1 ? kTock : kTick, b, .1, 0.4, r.near);
      if (starts) add(kAlarmRing, 0, ballad ? 1.2 : 2.6, ballad ? 0.35 : 0.85, r.near);
      for (double t = starts ? 5.5 : 1.5; t < stop - 4; t += 2) add(kDrop, t, .1, 0.9, r.near), add(kDrop, t + 1.25, .1, 0.55, r.near);
      add(kKettle, all - 8, 5.1, 0.8, r.near);
      break;
    case kOffice: {
      // Bells where the reeds have theirs, six and twelve beats into their four bars, and as often before. Typing between them, in words.
      const bool fast = mannerOf(c).tempo > 125, joking = isJoking(c.humour);
      double from = 0;
      for (double bell = all - 4 - 8 * std::ceil(all / 8); bell <= all - 4; bell += bell == all - 10 ? 6 : bell + 8 > all - 10 && bell < all - 10 ? all - 10 - bell : 8) {
        if (bell < 1) continue;
        static constexpr unsigned kWords[4] = {0x7bdb, 0x7edf, 0xffbf, 0xffff};  // (a letter every sixteenth, but between words; the later, the faster)
        const double step = ballad || fast ? .5 : .25;
        int k = 0;
        for (double t = from; t < bell - .4; t += step, ++k) if (kWords[ballad ? 0 : stage & 3] >> (k & 15) & 1) add(kTypeKey, t, .1, (k & 3 ? 0.65 : 1) * (ballad ? 0.7 : 1), r.near);
        add(kMarginBell, bell, .1, 0.9, r.near), add(kCarriage, bell + .75, fast ? 1 : .6, 0.9, r.near);
        from = bell + 2;
      }
      if (stage == 3) add(kFactoryWhistle, all - 13, 5, 1, 0.45);  // (five o'clock!)
      if (joking) add(kMarginBell, stop + .25, .1, 1, 1);
      break;
    }
    case kOldCar: {
      const double step = mannerOf(c).tempo > 125 ? .5 : .25;
      const auto drive = [&](double a, double b, double level) { int k = 0; for (double t = a; t < b - 1e-6; t += step, ++k) add(kPutt, t, .1, level * (k & 1 ? 0.55 : k & 2 ? 0.8 : 1), r.near); };
      const auto horn = [&](double at, double level) { add(kKlaxon, at, 1.8, level, r.near); };
      if (ballad) { drive(0, stop, 0.55), horn(1.5, 0.6); break; }
      if (starts) {  // (crank; it coughs; crank; it catches, with a bang)
        const double x = lead / 8;
        add(kCrank, 0, 1.4 * x, 0.9, r.near), add(kPutt, 1.75 * x, .1, 0.9, r.near), add(kPutt, 2.25 * x, .1, 0.6, r.near);
        add(kCrank, 2.75 * x, 1.4 * x, 1, r.near), add(kPutt, 4.25 * x, .1, 1, r.near), add(kPutt, 4.75 * x, .1, 0.8, r.near), add(kBang, 5 * x, .1, 1, r.near);
        drive(std::ceil(5.5 * x), stop, 0.9), horn(6 * x, 0.9);
      } else if (stage == 2) {
        drive(0, 4, 0.9);
        for (double t : {4.0, 4.75, 5.5, 6.5, 7.25}) add(kPutt, t, .1, 0.9, r.near);
        add(kBang, 8, .1, 1.1, r.near), add(kSteam, 8.25, 1.5, 1, r.near), add(kCrank, 9.75, 1, 1, r.near), add(kPutt, 11, .1, 1, r.near), horn(11.5, 1), drive(12.5, stop + .1, 1);
      } else drive(0, stop, 0.9), horn(0, 0.9);
      if (isJoking(c.humour)) add(kBang, stop + .25, .1, 0.9, 1);
      break;
    }
    case kRainyDay: {
      // It begins, comes down in earnest, thunders; the third time only the gutter still drips.
      const double near = std::max(0.55, r.near);
      const auto rain = [&](double a, double b, double hard) { p.sounds.push_back({kRain, a, b - a, hard * (0.75 + 0.3 * c.humour), near}); };
      if (starts) rain(0, all / 4, 0.35), rain(all / 4, all / 2, 0.62), rain(all / 2, stop, ballad ? 0.72 : 0.95), add(kThunder, all / 2 - 1, 5, 1, 0.35);
      else if (stage == 3) rain(0, 3, 0.45), rain(3, 7, 0.2);
      else rain(0, stop, 0.7 + 0.15 * stage), add(kThunder, 1, 5, 1.1, stage == 2 ? 0.8 : 0.5);
      for (double t = stage == 3 ? 4 : .5; t < stop + .1; t += 2) add(kDrop, t, .1, 0.8, r.near), add(kDrop, t + 1.25, .1, 0.5, r.near);
      break;
    }
    case kLaundry: {
      const bool spin = stage == 3;
      if (starts) add(kCoin, 0, .1, 1, r.near);
      if (spin) add(kSpin, 0, all - 5, 1, r.near);
      for (double t = 0; t < (spin ? 4 : stop); t += 2) add(kSlosh, t + .5, 1.1, 0.9, r.near), add(kThump, t + 1.5, .1, 0.8, r.near), add(kThump, t + 2, .1, 0.45, r.near);
      for (double t = starts ? 2.5 : .75; t < (spin ? 6 : stop); t += 4) add(kCoin, t, .1, 0.8, r.near), add(kCoin, t + .5, .1, 0.4, r.near);  // (the coin someone forgot in a pocket)
      if (!ballad) for (double t : {0.0, .5, 1.0}) add(kBeep, stop + .25 + t, .22, 0.9, r.near);
      break;
    }
    case kCrossing: {
      // The lights tick slowly: red. A car comes up behind, first only its bass; its window is open. Green: quick ticks, and off it goes.
      const double green = all - 7, half = ballad ? .5 : 1, comes = starts ? (ballad ? 6 : 12) : 3;
      for (double t = 0; t < green; t += 2) add(kTick, t, .1, 0.7, r.near);
      for (double t = green; t < stop; t += .5) add(kTick, t, .1, 0.7, r.near);
      const double gone = isJoking(c.humour) ? all - 2 : stop;
      for (double t = 0; t < gone; t += half / 2) {
        const double near = std::clamp(std::min(0.12 + 0.88 * t / comes, 1 - 0.8 * (t - green - 1) / 4), 0.1, 1.0) * (0.4 + 0.6 * r.near);
        const bool ump = std::fmod(t, half) < 1e-6;
        if (ump) p.sounds.push_back({kUmp, t, .1, 0.55 + 0.5 * c.humour, near});
        else if (near > 0.3) add(kTsi, t, .1, 1, near);
      }
      add(kRev, green, 3, 1, r.near);
      break;
    }
    case kBirdsong: {
      add(kCuckoo, 0, 1.6, 0.9, 0.6 * r.near), add(kBlackbird, 2, ballad ? 2 : 3, 0.8, r.near);
      const Trap others[3] = {kTit, kFinch, kBlackbird};
      int k = stage;
      for (double t = starts && lead > 0 ? 5 : 4; t < stop - 2; t += 4, ++k) add(others[k % 3], t, 2.5, 0.7, std::min(1.0, r.near * (k & 1 ? 1 : 0.7)));
      for (double t = 8; t < all - 10; t += 8) add(kCuckoo, t, 1.6, 0.9, 0.6 * r.near);
      if (isJoking(c.humour)) add(kCuckoo, stop, 1.1, 1, 1);
      break;
    }
    case kFireplace: {
      if (starts) add(kMatch, 0, 1.5, 0.9, r.near);
      const double near = std::max(0.7, r.near);
      p.sounds.push_back({kFire, starts ? 1.5 : 0, all - (starts ? 2.5 : 1), stage == 3 ? 0.55 : 1, near});
      add(kBang, all - 10, .1, stage == 2 ? 0.55 : 0.3, r.near);  // (a log bursts)
      if (ballad || isSerious(c.humour)) for (int b = 2; b < stop; ++b) add(b & 1 ? kTock : kTick, b, .1, 0.35, r.near);
      if (stage == 3) add(kOwl, 4, 3, 0.9, 0.3);
      break;
    }
    case kFarm:
      add(kRooster, 0, tempoLen(c, 1.9), stage == 0 ? 1 : 0.6, r.near);
      if (starts && lead > 0) add(kMoo, 4, 3, 1, r.near), add(kOink, 7.25, .5, 0.9, r.near);
      if (starts && lead > 8) add(kBaa, 8, 2, 0.9, r.near), add(kBaa, 10.5, 2, 0.7, 0.6 * r.near), add(kOink, 13, .7, 0.9, r.near), add(kOink, 14, .7, 1, r.near);
      add(kMoo, all - 12 + 3, 3, 0.9, r.near), add(kBaa, all - 6, 1.75, 0.9, r.near);
      if (!ballad) add(kOink, all - 4.5, .5, 0.8, r.near), add(kOink, all - 3.75, .5, 0.9, r.near);
      if (isJoking(c.humour)) add(kMoo, stop, 1.9, 1, 1);
      break;
    case kWolves: {
      static constexpr double kNear[4] = {0.15, 0.35, 0.6, 0.95};  // (they come nearer)
      const double near = std::max(kNear[stage & 3], isJoking(c.humour) ? 0.4 : 0.0);
      add(kOwl, 0, 2.5, 0.8, 0.5);
      const double first = lead > 0 ? 3 : 1;
      add(kHowl, first, tempoLen(c, 3), 1.1, near), add(kHowlBack, first + 2.5, tempoLen(c, 3), 0.9, 0.6 * near);
      add(kHowl, all - 9, tempoLen(c, 2.2), 1, near), add(kHowlBack, all - 7, tempoLen(c, 1.6), 1, near);
      if (isJoking(c.humour)) add(kBaa, stop, 1.4, 1, 1);  // (not everyone in the wood is a wolf)
      break;
    }
    case kFootsteps: {
      // One, then the high heels as well, then the street is full of people; a return begins where the last one ended.
      const double heels = starts ? (lead > 0 ? 4 : 6) : stage == 1 ? 0 : 2, many = starts ? all - 8 : stage == 1 ? 6 : 0;
      for (int b = 0; b < stop; ++b) add(kShoe, b, .1, b & 1 ? 0.85 : 1, r.near);
      if (!ballad) for (double t = heels; t < stop; t += t < all - 8 ? .5 : 1) add(kHeel, t, .1, std::fmod(t, 1) == 0 ? 0.9 : 0.7, r.near);
      if (!ballad) add(kCrowd, many, stop - many, stage == 2 ? 1.1 : 0.8, 0.8 * r.near);
      if (isJoking(c.humour)) for (double t : {.25, .75, 1.25}) add(kHeel, stop + t, .1, 1, 1);  // (running after the tram)
      break;
    }
    case kSkating: {
      const auto stroke = [&](double at, double len, double level) { add(kGlide, at, len, level, r.near); };
      for (double t = 0; t < all - 16; t += 2) stroke(t, 1.9, t == 0 ? 0.8 : 1);
      const double four = all - 16;
      stroke(four, 1.9, 1), stroke(four + 2, 1.9, 0.9), stroke(four + 4, 1.4, 1), stroke(four + 5.5, 1.3, 1);
      add(kToePick, four + 7.25, .1, 1, r.near), add(kToePick, four + 8.5, .1, 0.7, r.near), add(kThump, four + 8.5, .1, 0.7, r.near), stroke(four + 8.6, 1.3, 1.1);
      stroke(four + 10, 1.8, 0.9);
      if (isJoking(c.humour)) add(kThump, stop, .1, 1.1, 1), add(kGlide, stop + .1, 1.6, 1, 1);  // (and sits down)
      else for (double t = 12; t < 13.2; t += .5) stroke(four + t, .45, 0.7);
      break;
    }
    case kDanceFloor:
      for (double from = 0; from < all; from += 8)
        for (const Stroke& x : patternOf(c.dance).steps) if (from + x.at < stop) add(Trap(x.what), from + x.at, .1, std::min(1.1, 1.1 * x.level), r.near);
      if (stage == 2 || (starts && lead > 0)) add(kCrowd, all - 10, 7, 0.4, 0.5 * r.near);
      if (isJoking(c.humour)) add(kShoe, stop + .5, .1, 1.1, 1);  // (one step too many)
      break;
    case kAnnouncement: {
      const double x = starts && lead > 0 ? lead / 8 : ballad ? 1.25 : 1, blongs = starts && lead > 0 ? 6.75 * x : all - 4.75;
      add(kBling, 0, .1, 1, r.near), add(kBlong, .75 * x, .1, 1, r.near);
      add(kAnnouncer, 1.9 * x, blongs - 2.4 * x, 0.95, 0.75 * r.near);
      add(kBlong, blongs, .1, 1, r.near), add(kBlong, blongs + .75 * x, .1, 1, r.near);
      if (starts && lead > 0) for (int b = 0; b < 4; ++b) add(kBlong, lead + b, .1, 0.9, r.near);  // (and the reeds are the chime)
      if (starts || stage == 3) add(kTrainWhistle, all - 8, 1.2, 0.7, 0.35 * r.near), add(kSteam, all - 5, 2, 1.1, r.near);
      if (isJoking(c.humour)) add(kBling, stop, .1, 1, 1), add(kAnnouncer, stop + .4, 1.4, 1, 1);  // (a correction)
      break;
    }
    case kBigEngine: {
      const double x = starts && lead > 0 ? lead / 8 : 1;
      if (starts || stage == 2) {  // (the third try)
        add(kStarter, 0, 1.4 * x, 0.9, r.near), add(kStarter, 2 * x, 1.2 * x, 0.9, r.near), add(kStarter, 3.9 * x, 1.9 * x, 1, r.near);
        add(kBang, 5.6 * x, .1, 0.5, r.near), add(kBigIdle, 5.7 * x, stop - 5.7 * x, ballad ? 0.6 : 1, r.near);
      } else add(kBigIdle, 0, 4, 0.9, r.near), add(kBigIdle, 4, 4, 1, r.near), add(kBigIdle, 8, stop - 8, 1.05, r.near);  // (he steps on it)
      if (isJoking(c.humour)) add(kStarter, stop + .25, 1.3, 1, 1);  // (it has stalled)
      break;
    }
    case kChaos: break;
    case kOwnTempos: {  // (the drummer has three hands, each with its own idea too)
      const double meet = all - 8;
      static constexpr double kRate[3] = {1.41, 0.63, 1.91};
      const Trap what[3] = {kTick, kTock, kShoe};
      for (int k = 0; k < 3; ++k) {
        for (double t : ownTempo(kRate[(k + stage) % 3], meet)) add(what[k], t, .1, 0.8, r.near);
        add(what[k], meet, .1, 1, r.near), add(what[k], all - 4, .1, 1, r.near);
      }
      if (isJoking(c.humour)) add(kTick, all - 5.5, .1, 0.9, 1);  // (one could not wait)
      break;
    }
    case kChurchBells: {
      // Each bell swings as long as its weight makes it, whatever the band does; at the end only the great one.
      const double b = tempoLen(c, 1), level = ballad ? 0.6 : 1;
      static constexpr double kSwing[3] = {1.62, 1.21, 0.93};
      static constexpr Trap kBells[3] = {kGreatBell, kMiddleBell, kSmallBell};
      for (int k = 0; k < 3; ++k) for (double t = starts ? 1.1 * k * b : 0.3 * k * b; t < stop - 2.5 * k; t += kSwing[k] * b) add(kBells[k], t, .3, level * (1 - 0.12 * k), 0.75 * r.near);
      if (isJoking(c.humour)) add(kBling, stop + .5, .1, 1, 1);  // (and a very small one)
      break;
    }
    case kHarbour: {
      const double b = tempoLen(c, 1);
      for (double t = 0; t < stop - 2 * b; t += 3.3 * b) add(kWave, t, 3.9 * b, 0.9, std::max(0.6, r.near));
      add(kFoghorn, lead > 0 ? lead - 4 : all - 12, 2.5, 1, stage == 3 ? 0.8 : 0.3);
      add(kGull, starts ? 1.5 * b : .5, 1.6 * b, 0.8, 0.7 * r.near), add(kGull, all - 8, 1.5 * b, 0.8, r.near);
      if (starts && lead > 0) add(kEngineBell, 0, .2, 0.6, 0.5), add(kEngineBell, lead - 1.25, .2, 0.35, 0.3);  // (a buoy)
      if (isJoking(c.humour)) add(kGull, stop, 1.1 * b, 1, 1);
      break;
    }
    case kCafe:
      add(kTalk, 0, stop - (isJoking(c.humour) ? 0 : 3), ballad ? 0.45 : 1, 0.8 * r.near);
      for (double t = .75; t < stop; t += 3) add(kCup, t, .1, 0.8, r.near), add(kCup, t + 1.25, .1, 0.5, r.near);
      if (starts) add(kSteam, 1.5, 3, 1.1, r.near);  // (the machine)
      add(kGlass, all - 12 + 3.5, .1, 0.9, r.near), add(kGlass, all - 4.5, .1, 0.9, r.near);
      if (isJoking(c.humour)) add(kGlass, stop, .1, 1.1, 1), add(kCup, stop + .25, .1, 1.1, 1), add(kCoin, stop + .5, .1, 1.1, 1);  // (there goes the tray)
      break;
    case kSummerNight:
      add(kCricket, 0, stop - 1, 0.9, 0.9 * r.near), add(kWind, 0, all - 4, 0.7, 0.6);
      for (double t = 2.5; t < stop - 1; t += 5) add(kFrog, t, .35, 0.9, r.near), add(kFrog, t + .75, .35, 0.7, 0.8 * r.near);
      add(kOwl, all - 9, 2.5, 0.8, 0.4);
      if (isJoking(c.humour)) add(kFrog, stop + .25, .5, 1.1, 1);
      break;
    case kOldRecord:
      p.sounds.push_back({kNeedle, 0, stop + .5, ballad ? 0.6 : 1, std::max(0.8, r.near)});
      if (!ballad) add(kThump, all - 5, .1, 0.7, r.near);  // (someone's fist on the table)
      break;
    case kClock: {
      // It goes evenly; then it cannot help it and swings. It strikes where the reeds do; whoever jokes has a cuckoo in it.
      const double swings = starts && lead > 0 ? lead - 2 : ballad ? 1e9 : 0;
      for (int b = 0; b < (isJoking(c.humour) ? all : stop); ++b) {
        add(b & 1 ? kTock : kTick, b, .1, 1, std::max(0.7, r.near));
        if (b >= swings && (b & 1) && b + .5 < stop + .3) add(kTick, b + .5, .1, 0.6, std::max(0.7, r.near));
      }
      for (int b = 0; b < (stage == 0 ? 4 : stage); ++b) add(kBlong, all - 8 + b, .1, 0.8, 0.7 * r.near);
      if (isJoking(c.humour)) add(kCuckoo, starts && lead > 0 ? lead - 2 : 6, 1.3, 0.9, r.near), add(kCuckoo, stop, 1.1, 1, 1);
      break;
    }
    default:
      if (isJoking(c.humour)) add(kTick, stop, .1, 0.9, 1), add(kTock, stop + .5, .1, 1, 1);
      break;
  }
}
}  // namespace scene

// The song's opening, or its return between two choruses. The place is there first: an opening has two bars more in front, a fast one four, in which only it
// and the rhythm section are heard, before the reeds make music of it (a ballad's reeds come in one by one, so there it is heard as it is). So an
// opening lasts 8 to 19 s at any tempo.
inline Passage compose(const Character& c, double tempo, int stage, bool starts) {
  Passage p;
  const bool ballad = isBallad(c);
  const int lead = !starts || ballad ? 0 : tempo >= 125 || c.scene == kCrossing ? 4 : c.scene == kBandOnly ? 0 : 2;  // (bars)
  const double from = 4 * lead;
  p.bars = lead + 4, p.opens = starts;
  static constexpr Chord kSix_{3, kSix}, kTwo{5, kMinorSeven}, kFive{10, kSeven};
  if (lead == 4) p.chords = {kSix_, kSix_, kSix_, kSix_, kTwo, kTwo, kFive, kFive};
  if (lead == 2) p.chords = {kSix_, kSix_, kTwo, kFive};
  const Chord one = ballad ? Chord{8, kMinorSix} : kSix_, two = ballad ? kSix_ : Chord{0, kSeven};
  for (const Chord& x : {one, one, two, two, kTwo, kTwo, kFive, kFive}) p.chords.push_back(x);
  p.stretch.assign(size_t(p.bars), 1);
  if (ballad && starts) p.stretch = {1.18, 1.12, 1.06, 1};
  // At the crossing the car's music takes the band with it: straight, at its speed; in the last bar the band has its own back.
  if (c.scene == kCrossing) p.even = p.bars - 1;
  if (c.scene == kCrossing && !ballad) std::fill(p.stretch.begin(), p.stretch.end() - 1, 1 / scene::carsBeats(tempo));
  const bool breaksDown = c.scene == kOldCar && stage == 2 && !ballad;
  if (breaksDown) p.stretch = {1, 1.15, 1.3, 1};
  if (c.scene == kChaos) {
    // It ends in the tune's first chord, held for the third bar; the last bar turns it to the dominant.
    std::fill(p.chords.begin(), p.chords.end() - 2, kSix_);
    scene::chaos(p, from + 7.5, 4 * p.bars, tempo);
    p.lines.push_back(scene::line(kCall, {{from + 12, 1.25, 77}}, 0));
    for (int b = 0; b < p.bars; ++b) p.groove.push_back({b < p.bars - 2 ? kNoOne : b == p.bars - 2 ? kHatPlays | kBassPlays : kAllPlay, b == p.bars - 1 ? 1.4 : 4});
  } else if (c.scene == kOwnTempos) {
    std::fill(p.chords.begin(), p.chords.end() - 2, kSix_);
    p.even = p.bars - 1;
    scene::ownTempos(p, from + 8, from + 12, stage);
    p.groove.assign(size_t(p.bars), {kNoOne, 0});
    p.groove[size_t(p.bars) - 2] = p.groove[size_t(p.bars) - 1] = {kAllPlay, 0.5};  // (one stroke each)
  } else if (ballad) {
    scene::floats(p, c.scene, from, tempo);
    p.groove = {{kNoOne, 0}, {starts ? kNoOne : kBassPlays, 4}, {kBassPlays, 4}, {kBassPlays | kHatPlays, 1.5}};
  } else {
    scene::riffs(p, c.scene, from, tempo, stage, c.dance);
    if (lead == 4) p.groove = {{kHatPlays, 4}, {kHatPlays | kKickPlays, 4}, {kHatPlays | kKickPlays | kBassPlays, 4}, {kAllPlay, 4}};
    if (lead == 2) p.groove = {{kNoOne, 0}, {kHatPlays | kBassPlays, 4}};
    if (starts && !lead) p.groove = {{kHatPlays, 4}, {kHatPlays | kBassPlays, 4}};
    while (int(p.groove.size()) < p.bars) p.groove.push_back({kAllPlay, int(p.groove.size()) == p.bars - 1 ? 1.4 : 4});
    if (c.scene == kCrossing) for (int b = 0; b < p.bars - 1; ++b) p.groove[size_t(b)] = {b < lead - 1 ? kNoOne : kBassPlays | kGuitarPlays, 4};
    if (c.scene == kSkating) p.groove[size_t(lead) + 1].until = 3;  // (nobody touches the ground)
    if (breaksDown) p.groove = {{kAllPlay, 4}, {kBassPlays, 2}, {kNoOne, 0}, {kAllPlay, 1.4}};
    // The joke: the band has stopped, and someone had not noticed.
    if (isJoking(c.humour)) {
      double end = 0;
      for (const Line& l : p.lines) if (!l.notes.empty()) end = std::max(end, l.notes.back().at + l.notes.back().len);
      p.lines.push_back(scene::line(kLatecomer, {{std::max(from + 13.25, end), .4, 74}}, 0, 2));
    }
  }
  // The bass's own bar (bassfigures.h), over one chord until the reeds come in.
  if (p.figure = figureOf(c); !p.figure.bar.empty() && !breaksDown) {
    if (starts) std::fill(p.chords.begin(), p.chords.begin() + 2 * lead, kSix_);
    p.bass = bassBars(p.figure, p.bars, starts);
    if (c.scene == kCrossing) p.bass.back() = kWalking;
    for (int b = starts ? std::min(p.figure.first, p.bars - 3) : 0; b < p.bars; ++b) {
      Groove& g = p.groove[size_t(b)];
      if (p.bass[size_t(b)] == kSilent) g.who &= ~kBassPlays;
      else g.who |= kBassPlays, g.until = g.until > 0 ? g.until : 4;
    }
  }
  scene::sounds(p, c.scene, c, stage, starts, 4 * lead);
  return p;
}

// Does the tune's hole at the end of this eight (0 .. 3) have a glimpse of the place? A serious song looks back once a chorus, a joking one whenever it can.
inline bool glimpsed(const Character& c, int eight) { return eight == 1 || (eight == 3 && !isSerious(c.humour)) || (eight == 0 && isJoking(c.humour)); }

// Two beats, over F minor 7: one bar, of which the second half is the pickup's.
inline Passage glimpse(const Character& c, double tempo, int stage) {
  Passage p;
  p.bars = 1, p.chords = {{5, kMinorSeven}, {10, kSeven}};
  const scene::Real r = scene::realOf(c.humour);
  const auto call = [&](std::vector<written::N> n) { p.lines.push_back(scene::line(kCall, std::move(n), 0, isBallad(c) ? -3 : 0)); };
  const auto add = [&](Trap t, double at, double len, double level, double near) { p.sounds.push_back({t, at, len, level * r.level, near}); };
  switch (c.scene) {
    case kTrainRide:
      call({{0, .25, 76}, {.25, 1.4, 77}});
      for (double t : {0.0, 0.5, 1.0, 1.5}) add(kChuff, t, .1, t == 0 ? 0.7 : 0.45, r.near);
      add(kRailJoint, 0, .1, 0.7, r.near), add(kRailJoint, .5, .1, 0.5, r.near);
      break;
    case kStation: {
      call({{0, 1, 72}, {1, .75, 68}});
      static constexpr double kNear[3] = {0.08, 0.25, 0.5};
      add(kTick, 0, .1, 0.8, 0.8), add(kTock, 1, .1, 0.8, 0.8), add(kTrainWhistle, 0.25, 1.4, 0.7, kNear[std::clamp(stage, 0, 2)]);
      break;
    }
    case kTelephone:
      call(scene::trill(0, 1.5, 75, 79, tempo));
      add(kPhoneRing, 0, 1.4, 0.7, r.near);
      break;
    case kMorning:
      call({{0, .5, 77}, {.5, 1.2, 72}});
      add(kDrop, 0.5, .1, 0.9, r.near), add(kDrop, 1.5, .1, 0.6, r.near), add(kKettle, 0, 1.6, 0.5, r.near);
      break;
    case kOffice:
      call({{1, .75, 82}});
      for (double t : {0.0, .25, .5, .75}) add(kTypeKey, t, .1, t == 0 ? 1 : 0.7, r.near);
      add(kMarginBell, 1, .1, 0.9, r.near), add(kCarriage, 1.4, .4, 0.8, r.near);
      break;
    case kOldCar:
      call({{0, .5, 72}, {.5, .75, 77}, {1.25, .5, 72}});
      add(kKlaxon, 0, 1.7, 0.8, r.near);
      break;
    case kRainyDay:
      p.lines.push_back(scene::line(kCall, {{0, .5, 80}, {.5, .5, 77}, {1.25, .5, 72}}, 0, -2));
      add(kDrop, 0, .1, 1, r.near), add(kDrop, .5, .1, 0.8, r.near), add(kDrop, 1.25, .1, 0.9, r.near), add(kRain, 0, 1.8, stage < 2 ? 0.8 : 0.4, r.near);
      break;
    case kLaundry:
      call({{0, .5, 75}, {.5, .5, 77}, {1, .75, 72}});
      add(kSlosh, 0, 1, 0.9, r.near), add(kThump, 1, .1, 0.8, r.near), add(kCoin, 1.25, .1, 0.8, r.near);
      break;
    case kCrossing:
      call({{.5, .5, 80}, {1.5, .3, 80}});
      for (double t : {0.0, 1.0}) p.sounds.push_back({kUmp, t, .1, 0.5 + 0.5 * c.humour, 0.8 * r.near}), add(kTsi, t + .5, .1, 1, 0.8 * r.near);
      break;
    case kBirdsong:
      call({{0, .75, 80}, {.75, 1, 77}});
      add(stage == 1 ? kFinch : stage == 2 ? kTit : kBlackbird, 0, 1.8, 0.9, r.near);
      break;
    case kFireplace:
      call({{0, .25, 80}, {.5, .25, 77}, {.75, 1, 80}});
      p.sounds.push_back({kFire, 0, 1.9, 1, std::max(0.7, r.near)}), add(kBang, 0, .1, 0.3, r.near);
      break;
    case kFarm:
      if (stage == 1) call({{0, .5, 80}, {.5, .5, 80}, {1, .5, 80}}), add(kBaa, 0, 1.7, 1, r.near);
      else if (stage == 2) call({{0, .5, 75}, {.75, .75, 77}}), add(kOink, 0, .6, 1, r.near), add(kOink, .75, .7, 1, r.near);
      else call({{0, .25, 76}, {.25, 1.5, 77}}), add(kMoo, 0, 1.9, 1, r.near);
      break;
    case kWolves:
      call({{0, .5, 75}, {.5, 1.25, 80}});
      add(stage == 1 ? kHowlBack : kHowl, 0, 2, 1, std::max(0.35, 0.8 * r.near));
      break;
    case kFootsteps:
      call({{0, .25, 80}, {.5, .25, 77}, {1, .25, 80}, {1.5, .25, 77}});
      for (double t : {0.0, .5, 1.0, 1.5}) add(stage == 0 ? kShoe : kHeel, t, .1, 0.9, r.near);
      if (stage == 2) add(kCrowd, 0, 1.8, 0.8, 0.8 * r.near);
      break;
    case kSkating:
      call({{0, .25, 75}, {.25, 1.5, 80}});
      add(kGlide, 0, 1.6, 1, r.near);
      break;
    case kDanceFloor: {
      std::vector<written::N> n;
      for (const Stroke& x : patternOf(c.dance).steps) if (x.at < 1.6) n.push_back({x.at, std::min(.5, 1.8 - x.at) > .25 && x.len >= .25 ? .5 : .2, 77 + 3 * int(n.size() & 1)}), add(Trap(x.what), x.at, .1, 1, r.near);
      for (size_t i = 0; i < n.size(); ++i) n[i].len = std::min(n[i].len, (i + 1 < n.size() ? n[i + 1].at : 1.8) - n[i].at);
      call(std::move(n));
      break;
    }
    case kAnnouncement:
      call({{0, .5, 80}, {.75, .75, 77}});
      add(kBling, 0, .1, 1, r.near), add(kBlong, .75, .1, 1, r.near);
      break;
    case kBigEngine:
      p.lines.push_back(scene::line(kCall, scene::trill(0, 1.5, 74, 77, tempo), 0));
      add(stage == 1 ? kStarter : kBigIdle, 0, 1.7, 0.9, r.near);
      break;
    case kOwnTempos:
      p.lines.push_back(scene::line(kHighs, {{0, .3, 80}, {.75, .3, 80}, {1.25, .3, 80}})), p.lines.push_back(scene::line(kLows, {{0, .3, 53}, {1, .3, 53}}));
      add(kTick, 0, .1, 0.9, r.near), add(kTock, .6, .1, 0.9, r.near), add(kTick, 1.2, .1, 0.9, r.near);
      break;
    case kChurchBells:
      call({{0, .5, 80}, {.5, .5, 77}, {1, .75, 72}});
      add(stage == 1 ? kMiddleBell : stage == 2 ? kSmallBell : kGreatBell, 0, .3, 0.9, 0.75 * r.near);
      break;
    case kHarbour:
      call({{0, .25, 77}, {.25, .75, 80}, {1, .75, 77}});
      add(stage == 1 ? kFoghorn : kGull, 0, 1.7, 0.9, stage == 1 ? 0.4 : r.near), add(kWave, 0, 2.5, 0.6, r.near);
      break;
    case kCafe:
      call({{0, .5, 80}, {.5, .5, 77}, {1, .75, 80}});
      add(kGlass, 0, .1, 0.9, r.near), add(kCup, 1, .1, 0.8, r.near), add(kTalk, 0, 1.8, 0.8, 0.8 * r.near);
      break;
    case kSummerNight:
      p.lines.push_back(scene::line(kHighs, scene::trill(0, 1.5, 80, 80, tempo), 0, -2));
      add(kCricket, 0, 1.8, 0.9, r.near), add(kFrog, 1, .4, 0.9, r.near);
      break;
    case kOldRecord:
      call({{0, .5, 80}, {.5, .5, 75}, {1, .25, 80}, {1.25, .5, 75}});
      p.sounds.push_back({kNeedle, 0, 1.9, 1, std::max(0.8, r.near)});
      break;
    case kClock:
      call({{0, .5, 80}, {1, .5, 77}});
      add(kTick, 0, .1, 1, r.near), add(kTock, 1, .1, 1, r.near), add(kTick, 1.5, .1, 0.6, r.near);
      break;
    case kChaos:
      call({{0, .25, 72}, {.25, .25, 73}, {.5, .25, 74}, {.75, .25, 75}, {1, .25, 76}, {1.25, .5, 77}});
      break;
    default:
      call({{0, .5, 72}, {.5, .5, 75}, {1, .75, 77}});
      break;
  }
  return p;
}

}  // namespace swing
