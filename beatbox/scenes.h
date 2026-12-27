// Scenes: how a music's engineers mix, as data. The compressors (compressors.h) are the same for all; a scene answers for them who is
// in front, who gives way and in which bands, when it is back, how much is squeezed in all, and how hard the drums are hit.
// The numbers: COMPRESSION.md. Punch and Glue say how much of a scene is heard: at 0 it is not there.
#pragma once

#include <algorithm>

namespace beatbox {

struct Scene {
  float bass[5], synth[5];                // dB given to the layers in front, by band: under 130, 500, 2000, 6000 Hz, over
  float back, backFrom, backTo;           // how soon it is back: in beats, held between two times (s)
  float whole = 0, wholeBack = 0;         // dB all but the kick, the snare and the clap dips at each kick, and how soon it is back (beats)
  float squeeze = 0;                      // the whole mix's compressor, dB more (its thresholds so much lower)
  float crushed = 1.5f, clip = 1.35f;     // the crushed copy under the drums; where their soft clip bends to
  float room = 1.9f;                      // how far the room swells up between the strokes
};

enum SceneName { kAutomatic, kHipHop, kHouse, kTrance, kDrumAndBass, kDub, kFrenchTouch, kScenes };  // (page.html's SCENES)

constexpr Scene kSceneOf[kScenes] = {
    {},                                                                                            // (automatic: sceneFor)
    {{4.5f, 1, 0, 0, 0}, {3, 2, 1.5f, 1.5f, 1}, 0, 0.022f, 0.022f},                                 // the bass's lows step aside, at once back
    {{7, 4, 3, 3, 3}, {5, 4, 3.5f, 3.5f, 3}, 0.2f, 0.06f, 0.12f},                                   // all swells up in time with the beat
    {{9, 6, 5, 4, 4}, {6, 6, 5, 5, 4}, 0.16f, 0.04f, 0.09f, 0, 0, 1, 1.2f},                         // deep and tight: the off-beat bass gallops
    {{7, 4, 4, 3, 3}, {4, 3, 3, 3, 2}, 0, 0.030f, 0.030f},                                          // out of the way for a moment
    {{2, 1, 0, 0, 0}, {4, 4, 4, 3, 2}, 0.3f, 0.15f, 0.30f, 0, 0, -1.5f, 0.7f, 1.6f, 2.6f},          // the bass is in front; the room blooms
    {{3, 2, 2, 2, 2}, {2, 2, 2, 2, 2}, 0.2f, 0.06f, 0.12f, 7.7f, 0.22f, 1.5f, 1.8f, 1.2f},             // the whole record gasps under the kick (owner, 2026-12-27: 7, then 0.5 dB more)
};

// The soloist is the last in the stack: over all the others, after the mix's compressor, held down by nothing. But where everything pumps, it
// too dips so many dB at each kick, less than the rest.
constexpr float kSoloUnder[kScenes] = {0, 0, 2, 3, 0, 0, 5};

// The scene a pattern asks for by itself; `beat` s long, `floor`: a kick on each beat. 155 a minute and over is fast.
inline int sceneFor(double beat, bool floor) { return beat < 60 / 155.0 ? kDrumAndBass : floor ? kHouse : kHipHop; }

// A stack: a scene written out as the numbers the chain runs on, one by one. The page's flow chart (audio engineering) edits them; a
// beat with a stack of its own follows it in the scene's place. dB, beats and s as in Scene; an amount is 0 (the stage is not
// there), 1 (as it was made), 2 (twice as deep).
enum StackAt {
  kDrumsOnBass = 0, kDrumsOnSynth = 5, kBassOnSynth = 10,  // dB given, by band
  kBack = 15, kBackFrom, kBackTo,
  kKickOn = 18, kSnareOn = 22,  // dB that a kick, and a snare or a clap, dips: the hats and the percussion, the bass, the synth, the echo and the room
  kDipBack = 26, kSqueeze, kCrushed, kClip, kSwell,
  kAmounts = 31  // the kick, the snare and the clap, the hats and the percussion, the drums' bus, the bass, the synth, the mix, its five bands, the clip, the room
};
enum AmountOf { kOfKick, kOfSnare, kOfHats, kOfBus, kOfBass, kOfSynth, kOfMix, kOfBand, kOfClip = kOfBand + 5, kOfRoom, kAmountCount };
constexpr int kStack = kAmounts + kAmountCount;

inline void stackOf(const Scene& s, float* to) {
  for (int k = 0; k < 5; ++k) to[kDrumsOnBass + k] = s.bass[k], to[kDrumsOnSynth + k] = to[kBassOnSynth + k] = s.synth[k];
  to[kBack] = s.back, to[kBackFrom] = s.backFrom, to[kBackTo] = s.backTo;
  for (int k = 0; k < 4; ++k) to[kKickOn + k] = s.whole, to[kSnareOn + k] = 0;
  to[kDipBack] = s.wholeBack > 0 ? s.wholeBack : 0.22f, to[kSqueeze] = s.squeeze, to[kCrushed] = s.crushed, to[kClip] = s.clip, to[kSwell] = s.room;
  std::fill(to + kAmounts, to + kStack, 1.0f);
}

// The knobs over a whole stack, each 0 (the stack as it is) .. 1.
enum Over { kBreathing, kCarve, kCrush, kDensity, kBloom, kOvers };
inline void shape(float* s, const float* by) {
  if (const float b = by[kBreathing]; b > 0) {  // all but the kick, the snare and the clap goes under at each kick, in the end nearly away, and is longer in coming back
    for (int t = 0; t < 4; ++t) s[kKickOn + t] = std::min(48.0f, s[kKickOn + t] + 40 * b * std::sqrt(b));
    s[kDipBack] = std::max(s[kDipBack], s[kDipBack] + b * (0.45f - s[kDipBack]));
  }
  if (const float c = by[kCarve]; c > 0) for (int k = 0; k < 15; ++k) s[k] = std::max(s[k], std::min(15.0f, s[k] * (1 + c) + 3 * c));  // the layers cut deeper holes for each other
  if (const float c = by[kCrush]; c > 0) s[kCrushed] = std::min(4.0f, s[kCrushed] + 2 * c), s[kClip] = std::max(0.5f, s[kClip] * (1 - 0.45f * c));  // the drums dirtier
  s[kSqueeze] = std::min(9.0f, s[kSqueeze] + 8 * by[kDensity]);  // the whole mix flatter and fuller
  if (const float b = by[kBloom]; b > 0) s[kSwell] = std::max(s[kSwell], std::min(4.0f, s[kSwell] * (1 + 0.9f * b))), s[kAmounts + kOfRoom] = std::min(2.0f, s[kAmounts + kOfRoom] + 0.6f * b);  // the room swells further between the strokes
}

}  // namespace beatbox
