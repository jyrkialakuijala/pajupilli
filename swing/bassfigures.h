// What the bass has in an opening. In the tune it walks, so there it seldom does: it has one bar of its own, short, simple, often chromatic, and says it
// again and again; once it breaks out of it (the release). Then, for the opening's last bars, it walks, or it is silent until the tune, or it stays with
// its bar to the end. A return between two choruses remembers the bar twice and walks on. Every place has its own.
// Dances have patterns of their own (dances.h); ballads stay in two; chaos and the own tempos have next to no bass.
#pragma once

#include <algorithm>
#include <cstdlib>
#include <vector>

#include "phrasing.h"
#include "song.h"

namespace swing {

enum BassBar { kWalking, kFigure, kRelease, kSilent };
enum BassEnd { kThenWalks, kThenRests, kStays };

// at, len: quarter notes in the bar. step: semitones over the chord's root (3, 4: under and on its third, whichever third it has); if `ahead`, plainly over the next bar's root.
struct Pluck { double at, len; int step; double level = 1; bool ahead = false; };
struct Figure {
  std::vector<Pluck> bar, release;
  BassEnd end = kThenWalks;
  int first = 1;  // (an opening's bar in which it comes in: 1 leaves the place a bar to itself)
};

namespace figures {
// Four half steps, or eight, into the next bar's root.
inline std::vector<Pluck> climb(int from) {
  std::vector<Pluck> r;
  const double step = from < -4 || from > 4 ? 0.5 : 1;
  for (int k = 0; k < int(4 / step); ++k) r.push_back({k * step, 0.85 * step, from < 0 ? from + k : from - k, 0.85 + 0.25 * k * step / 4, true});
  return r;
}
}  // namespace figures

// No bar: the bass walks there as in the tune (it does on a walk home, and where they dance the lindy hop).
inline const Figure& figureOf(const Character& c) {
  using figures::climb;
  static const Figure kNone{}, kPlain{{{0, .9, 0}, {2, .9, 7, .9}}, {{0, .9, 0}, {1, .9, 7, .9}, {2, .9, -2, 1, true}, {3, .8, -1, 1, true}}, kThenWalks, 1};
  static const std::vector<Figure> kAll = [] {
    std::vector<Figure> f(kScenes);
    // Down a half step at a time and back up in a hurry.
    f[kBandOnly] = {{{0, .8, 0}, {1, .8, -1, .9}, {2, .8, -2, .9}, {3, .4, -2, .8}, {3.5, .4, -1, .9}}, climb(-4), kStays, 0};
    // The wheels: every tone twice.
    f[kTrainRide] = {{{0, .4, 0, 1.05}, {.5, .3, 0, .75}, {1, .4, 4, 1}, {1.5, .3, 4, .75}, {2, .4, 7, 1}, {2.5, .3, 7, .75}, {3, .4, 9, 1}, {3.5, .3, 7, .75}}, climb(-8), kThenWalks, 0};
    // Up and down the platform, looking at the watch; at last nobody moves.
    f[kStation] = {{{0, 1.3, 0}, {2, .8, 7, .9}, {3, .4, 6, .8}}, {{0, .8, 7}, {1, .8, 6, .9}, {2, .8, 5, .9}, {3, .8, 1, 1, true}}, kThenRests, 0};
    // It rings in octaves, and waits whether anybody answers.
    f[kTelephone] = {{{0, .4, 0}, {.5, .4, 12, .8}, {1, .4, 0}, {1.5, .4, 12, .8}}, {{0, .4, 0}, {.5, .4, 12, .8}, {1, .4, 1}, {1.5, .4, 13, .8}, {2, .4, 0}, {3, .5, 0, 1.1}}, kThenRests, 1};
    // A yawn; stretching; and off to work.
    f[kMorning] = {{{0, 1.8, 0, .9}, {2, .45, 1, .8}, {2.5, 1.2, 0, .85}}, climb(-4), kThenWalks, 0};
    // Three keys and a space; the release is the carriage going back.
    f[kOffice] = {{{0, .25, 0}, {.5, .25, 0, .8}, {1, .25, 1, .9}, {2, .25, 0}, {2.5, .25, 0, .8}, {3, .25, -1, .9}}, {{0, .3, 0}, {1, .4, 12, 1.1}, {1.5, .4, 11, .9}, {2, .4, 10, .9}, {2.5, .4, 9, .9}, {3, .4, 8, .9}, {3.5, .4, 7, .9}}, kStays, 1};
    // It misfires on three.
    f[kOldCar] = {{{0, .4, 0, 1.05}, {1, .4, -1, .9}, {1.5, .3, 0, .9}, {2.5, .25, 1, .8}, {3, .5, 0}}, {{0, .4, 0}, {.5, .3, 0, .7}, {2, .4, -2, 1.1, true}, {3, .6, -1, 1.1, true}}, kThenWalks, 1};
    // Drops: from the gutter down.
    f[kRainyDay] = {{{0, .25, 12, .9}, {1.5, .25, 7, .8}, {2.5, .25, 4, .8}, {3, .4, 0}}, {{0, .25, 12, .9}, {.5, .25, 11, .8}, {1, .25, 10, .8}, {1.5, .25, 9, .8}, {2, .25, 8, .8}, {2.5, .25, 7, .9}, {3, .8, 1, 1.1, true}}, kThenWalks, 0};
    // Round and round.
    f[kLaundry] = {{{0, .45, 0, 1.05}, {.5, .45, 1, .8}, {1, .45, 2, .9}, {1.5, .45, 1, .8}, {2, .45, 0}, {2.5, .45, -1, .8}, {3, .45, -2, .9}, {3.5, .45, -1, .8}}, climb(-8), kStays, 1};
    // The car's own music: between its thumps.
    f[kCrossing] = {{{.5, .3, 0}, {1.5, .3, 0}, {2.5, .3, 0}, {3.25, .2, 3, .9}, {3.5, .3, 2, .9}}, {{.5, .3, 0}, {1, .3, 12, .9}, {1.5, .3, 0}, {2.5, .3, 3}, {3, .3, 2, .9}, {3.5, .3, 1, .9}}, kStays, 3};
    // Hopping about on the lawn, head down for a worm.
    f[kBirdsong] = {{{0, .25, 0}, {.5, .25, 7, .8}, {2, .25, 3, .8}, {2.5, .25, 4, .9}}, {{0, .25, 0}, {.5, .25, 7, .8}, {1, .25, 8, .8}, {1.5, .25, 9, .9}, {2, .25, 10, .9}, {2.5, .25, 11, 1}, {3, .8, 12, 1.05}}, kThenWalks, 1};
    // In the rocking chair.
    f[kFireplace] = {{{0, 1.4, 0, .95}, {1.5, .45, 6, .7}, {2, 1.4, 7, .9}, {3.5, .45, 1, .7}}, climb(4), kThenWalks, 1};
    // Something heavy, waddling.
    f[kFarm] = {{{0, .5, 0, 1.1}, {1, .3, 1, .8}, {2, .5, 0, 1.05}, {3, .3, -1, .8}}, {{0, .45, 0, 1.1}, {.5, .3, 1, .8}, {1, .45, 0}, {1.5, .3, -1, .8}, {2, 1.6, -5, 1.15}}, kStays, 1};
    // Creeping, on the toes; then not a sound.
    f[kWolves] = {{{0, .25, 0, .85}, {1, .25, -1, .75}, {2, .25, -2, .8}, {3, .25, -1, .75}}, {{0, .25, 0, .85}, {1, .25, 1, .9}, {2, .25, 2, .95}, {2.5, 1.2, 3, 1.1}}, kThenRests, 0};
    // Long strokes, a small push before each.
    f[kSkating] = {{{0, 1.4, 0}, {1.5, .45, -1, .7}, {2, 1.4, 7, .95}, {3.5, .45, 1, .7}}, climb(-4), kThenWalks, 1};
    // Bling, blong, bling, blong, but the last one is flat.
    f[kAnnouncement] = {{{0, .9, 12, .9}, {1, .9, 7, .9}, {2, .9, 4, .9}, {3, .9, 1, .9}}, {{0, .9, 12, .9}, {1, .9, 11, .9}, {2, 1.8, 0, 1.1}}, kStays, 1};
    // It turns over, and turns over.
    f[kBigEngine] = {{{0, .4, 0, 1.1}, {1, .4, 0, .8}, {1.5, .4, 3, .8}, {2, .4, 4, 1}, {3, .4, 3, .8}, {3.5, .4, 1, .8}}, climb(-8), kThenWalks, 1};
    // Tick, tock, never louder nor later.
    f[kClock] = {{{0, .25, 0, .9}, {1, .25, 7, .8}, {2, .25, 0, .9}, {3, .25, 6, .8}}, {{0, .25, 0, .9}, {1, .25, 7, .8}, {2, .25, 8, .9}, {2.5, .25, 9, .8}, {3, .25, 10, 1}, {3.5, .25, 11, .9}}, kThenWalks, 0};
    // The ringers' rounds: from the top down.
    f[kChurchBells] = {{{0, .95, 12, .95}, {1, .95, 11, .85}, {2, .95, 9, .85}, {3, .95, 7, .9}}, {{0, .95, 7, .9}, {1, .95, 9, .9}, {2, 1.9, 0, 1.15}}, kStays, 1};
    // The swell under the boat.
    f[kHarbour] = {{{0, 1.9, 0}, {2, .9, 5, .8}, {3, .9, 6, .85}}, {{0, .9, 7}, {1, .9, 6, .9}, {2, .9, 5, .9}, {3, .9, 1, 1, true}}, kThenWalks, 1};
    // Someone tells a story with their hands.
    f[kCafe] = {{{0, .3, 0}, {1.5, .3, 3, .9}, {2, .4, 4}, {3, .3, 0, .9}}, {{0, .3, 0}, {.5, .3, 3, .9}, {1, .3, 4}, {1.5, .3, 5, .9}, {2, .3, 6}, {2.5, .3, 7}, {3, .4, 12, 1.1}}, kThenRests, 1};
    // The oldest frog in the pond.
    f[kSummerNight] = {{{0, .3, 0, 1.05}, {.5, .3, 1, .8}, {1, .6, 0}, {3, .3, 0, .9}}, {{0, .3, 0}, {.5, .3, 1, .8}, {1, .3, 2, .9}, {1.5, .3, 3, .9}, {2, 1.4, 4, 1.1}}, kStays, 1};
    // The groove that does not get on: the same three tones, and once more.
    f[kOldRecord] = {{{0, .4, 0}, {.5, .4, 1, .9}, {1, .35, 2, .9}, {1.5, .4, 0}, {2, .4, 1, .9}, {2.5, .35, 2, .9}, {3, .4, 0}, {3.5, .4, 1, .9}}, climb(-4), kThenWalks, 0};
    return f;
  }();
  if (c.dance != kSwingDance || isBallad(c)) return kNone;
  const Figure& f = kAll[size_t(c.scene)];
  return !f.bar.empty() && isSerious(c.humour) && c.scene != kCrossing ? kPlain : f;
}

// What the bass does in each bar of an opening, or of a return.
inline std::vector<BassBar> bassBars(const Figure& f, int bars, bool starts) {
  std::vector<BassBar> b(size_t(bars), kWalking);
  if (f.bar.empty()) return b;
  if (!starts) {
    for (int k = 0; k < bars; ++k) b[size_t(k)] = f.end == kStays || k < 2 ? kFigure : kWalking;
    return b;
  }
  const int last = bars >= 8 ? 4 : bars >= 6 ? 2 : 1, release = f.end == kStays ? bars - 3 : bars - last - 1;
  for (int k = 0; k < bars; ++k) b[size_t(k)] = k == release ? kRelease : k < release || f.end == kStays ? kFigure : f.end == kThenRests ? kSilent : kWalking;
  return b;
}

// The bar's keys under a chord: all from one root, the one nearest to the middle of the lowest strings from which every tone of it lies within the bass's range.
constexpr int kBassLow = 28, kBassHigh = 52;
inline std::vector<int> keysOf(const std::vector<Pluck>& bar, const Chord& now, const Chord& next) {
  const auto step = [&](const Pluck& p) {
    if (p.ahead) return p.step + ((next.root - now.root) % 12 + 18) % 12 - 6;
    const int third = tonesOf(now.quality)[1];
    return p.step == 3 ? third - 1 : p.step == 4 ? third : p.step;
  };
  int least = 99, most = -99, root = -1;
  for (const Pluck& p : bar) least = std::min(least, step(p)), most = std::max(most, step(p));
  for (int k = kBassLow - least; k <= kBassHigh - most; ++k)
    if (((k - now.root) % 12 + 12) % 12 == 0 && (root < 0 || std::abs(k - 36) < std::abs(root - 36))) root = k;
  std::vector<int> keys;
  for (const Pluck& p : bar) keys.push_back(root < 0 ? -1 : root + step(p));
  return keys;
}

}  // namespace swing
