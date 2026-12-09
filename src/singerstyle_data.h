// The singer's styles as a table: written by tools/singerstyles.py from singer/styles/*.style. Not edited by hand.
// (SingerDesign.md 9.2; the rows in JazzSinger::Style's order.)
#pragma once

namespace pajupilli {

// The licence's layers (SingerDesign.md 6.4) and levels: 0 as written, 1 conventions only, 2 expected variation,
// 3 improvised.
enum SingerLayer { kLayerTime, kLayerInflection, kLayerOrnament, kLayerParaphrase, kLayerForm, kLayerText, kSingerLayers };

struct SingerStyleRow {
  const char* name;
  bool classicalSchool;          // the school: the classical one, or the speech-level (scat) one
  int licence[kSingerLayers];    // each layer's level
  float density[kSingerLayers];  // events a phrase where the layer is open
  float stepMostMs;              // never: a step over a minor third inside a syllable longer than this (0: no limit)
  float stepThirdMs, stepLessMs; // never: a minor third longer than stepThirdMs, each semitone under it stepLessMs less (0: no limit)
  float scoopMostC;              // never: a note begun further under its pitch than this (0: no limit)
  bool addedPitch;               // false: never a pitch that is not written
  float laybackMs;               // the heavy syllables behind the beat
  float stressScoopSt;           // a weighted syllable begun this far under its note, x its weight
  float turnChance, turnMischief;  // a turn at a long note's beginning: its chance, and what the mischief adds
  float wordGapShare, wordGapMostMs;  // an unweighted last syllable's silence before the next word: its share of the note, and its most (0: no limit)
  float phraseClock;             // 1: the phrase's own clock (held back before a goal note, given back after)
  double vibLeastS, vibDelayMostS, vibRateX;  // the vibrato: on every note over vibLeastS no later than vibDelayMostS in (0: placed), its rate x
};

inline constexpr SingerStyleRow kSingerStyles[] = {
    {"jazz", false, {2, 2, 3, 3, 0, 3}, {1.0f, 1.0f, 0.3f, 0.5f, 0.0f, 1.0f}, 0.0f, 0.0f, 0.0f, 0.0f, true, 18.0f, 0.3f, 0.18f, 0.25f, 0.1f, 0.0f, 0.0f, 0.45, 0.0, 1.0},
    {"ballad", false, {1, 2, 3, 2, 0, 2}, {0.0f, 1.0f, 0.3f, 0.3f, 0.0f, 0.5f}, 0.0f, 0.0f, 0.0f, 0.0f, true, 0.0f, 0.3f, 0.18f, 0.25f, 0.1f, 0.0f, 0.0f, 0.45, 0.0, 1.0},
    {"bebop", false, {1, 2, 3, 3, 0, 3}, {0.0f, 1.0f, 0.3f, 1.0f, 0.0f, 2.0f}, 0.0f, 0.0f, 0.0f, 0.0f, true, 0.0f, 0.3f, 0.18f, 0.25f, 0.1f, 0.0f, 0.0f, 0.45, 0.0, 1.0},
    {"baroque", true, {1, 1, 2, 0, 0, 0}, {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f}, 80.0f, 76.0f, 4.0f, 50.0f, false, 0.0f, 0.3f, 0.0f, 0.0f, 0.1f, 30.0f, 0.0f, 0.3, 0.06, 1.08},
    {"classical", true, {1, 1, 1, 0, 0, 0}, {0.0f, 0.0f, 0.3f, 0.0f, 0.0f, 0.0f}, 80.0f, 76.0f, 4.0f, 50.0f, false, 0.0f, 0.3f, 0.0f, 0.0f, 0.1f, 30.0f, 1.0f, 0.3, 0.06, 1.08},
    {"romantic", true, {1, 1, 0, 0, 0, 0}, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, 80.0f, 76.0f, 4.0f, 50.0f, false, 0.0f, 0.3f, 0.0f, 0.0f, 0.1f, 30.0f, 1.0f, 0.3, 0.06, 1.08},
    {"folk", false, {1, 2, 3, 1, 0, 1}, {0.0f, 0.5f, 0.3f, 0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f, 0.0f, true, 0.0f, 0.3f, 0.18f, 0.25f, 0.1f, 0.0f, 0.0f, 0.45, 0.0, 1.0},
};

}  // namespace pajupilli
