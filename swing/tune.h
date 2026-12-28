// The chorus: 32 bars, A A B A, written for this page in the manner of a dance band's slow foxtrot of about 1940. It is no one's tune.
// Written in E flat and played a whole tone lower (kKey), so that the lead alto reaches the bridge's top note.
// Times are in quarter notes; an eighth off the beat (x.5) is where the swing moves it.
#pragma once

#include <vector>

#include "reeds.h"

namespace swing {

constexpr int kKey = -2, kBars = 32;
struct Note { double at, len; int key; bool first; };  // (first: after a breath)

namespace written {
struct N { double at, len; int key; };
constexpr N kA[] = {
    {0, 1.5, 79}, {1.5, 0.5, 77}, {2, 0.5, 75}, {2.5, 1.5, 79},
    {4, 1.5, 76}, {5.5, 0.5, 79}, {6, 1.75, 82},
    {8, 1.5, 80}, {9.5, 0.5, 79}, {10, 0.5, 77}, {10.5, 1.5, 80},
    {12, 2.5, 77}, {14.5, 0.5, 74}, {15, 0.75, 72},
    {16, 1.5, 75}, {17.5, 0.5, 77}, {18, 1, 79}, {19, 1, 76},
    {20, 1.5, 77}, {21.5, 0.5, 80}, {22, 1, 79}, {23, 1, 74},
    {24, 3.5, 75}};
constexpr N kPickup[] = {{30, 0.5, 72}, {30.5, 0.5, 74}, {31, 0.5, 75}, {31.5, 0.5, 77}};
constexpr N kB[] = {
    {0, 3, 80}, {3, 0.5, 79}, {3.5, 0.5, 80},
    {4, 2.5, 83}, {6.5, 0.5, 80}, {7, 0.75, 77},
    {8, 1.5, 79}, {9.5, 0.5, 77}, {10, 1.75, 74},
    {12, 1.5, 76}, {13.5, 0.5, 79}, {14, 1.75, 82},
    {16, 1.5, 81}, {17.5, 0.5, 79}, {18, 0.5, 77}, {18.5, 1.5, 75},
    {20, 1.5, 72}, {21.5, 0.5, 75}, {22, 1.75, 77},
    {24, 1.5, 80}, {25.5, 0.5, 79}, {26, 0.5, 77}, {26.5, 1.5, 75},
    {28, 2, 74}, {30.5, 0.5, 74}, {31, 0.5, 77}, {31.5, 0.5, 78}};
constexpr Chord kChordsA[16] = {  // (two to a bar)
    {3, kSix}, {3, kSix}, {4, kDim}, {4, kDim}, {5, kMinorSeven}, {5, kMinorSeven}, {10, kSeven}, {10, kSeven},
    {3, kSix}, {0, kSeven}, {5, kMinorSeven}, {10, kSeven}, {3, kSix}, {0, kMinorSeven}, {5, kMinorSeven}, {10, kSeven}};
constexpr Chord kChordsB[16] = {
    {8, kSix}, {8, kSix}, {8, kMinorSix}, {8, kMinorSix}, {7, kMinorSeven}, {7, kMinorSeven}, {0, kSeven}, {0, kSeven},
    {5, kSeven}, {5, kSeven}, {5, kSeven}, {5, kSeven}, {5, kMinorSeven}, {5, kMinorSeven}, {10, kSeven}, {10, kSeven}};
}  // namespace written

inline Chord chordAt(double beat) {
  const int half = (int(beat / 2) % (2 * kBars) + 2 * kBars) % (2 * kBars), eight = half / 16;
  Chord c = (eight == 2 ? written::kChordsB : written::kChordsA)[half & 15];
  c.root = (c.root + kKey + 12) % 12;
  return c;
}

inline std::vector<Note> chorus() {
  std::vector<Note> out;
  double end = -1;
  const auto put = [&](const written::N& n, double from) {
    const double at = from + n.at;
    out.push_back({at, n.len, n.key + kKey, at > end + 0.1});
    end = at + n.len;
  };
  for (int e = 0; e < 4; ++e) {
    if (e == 2) for (const auto& n : written::kB) put(n, 32.0 * e);
    else for (const auto& n : written::kA) put(n, 32.0 * e);
    if (e != 2) for (const auto& n : written::kPickup) put(n, 32.0 * e);
  }
  return out;
}

}  // namespace swing
