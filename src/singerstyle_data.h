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
  double vibManHalfway, vibManStart;  // a man in the speech-level school: the shares of his long notes whose vibrato comes about half-way, from the start (the rest: a trace at the end); 0 0: not so placed
  double releaseS;               // a note let go to breath before a silence over its last so many s (0: not let go)
  float vibratoC;                // never: a vibrato wider than this, cents (0: no limit)
  float consSungX, consHissX;    // the diction: a syllable's m n ng l x consSungX (sung on), its s sh f th x consHissX
  int registers;                 // the passaggio: 0 no register plan, 1 the mix, 2 the break (src/sing_registers.h)
  float regManTop;               // a man's share of the thin mechanism at his zone's top in the mix
  float regZoneKeys, regHeadSq;  // the mix: its span in keys round the voice's zone (0: the zone's own), the head mix's squeeze
};

inline constexpr SingerStyleRow kSingerStyles[] = {
    {"jazz", false, {2, 2, 3, 3, 0, 3}, {1.0f, 1.0f, 0.3f, 0.5f, 0.0f, 1.0f}, 0.0f, 0.0f, 0.0f, 0.0f, true, 18.0f, 0.3f, 0.18f, 0.25f, 0.1f, 30.0f, 0.0f, 0.45, 0.0, 1.0, 0.8, 0.15, 0.0, 0.0f, 1.0f, 1.0f, 1, 0.7f, 4.0f, 0.6f},
    {"ballad", false, {1, 2, 3, 2, 0, 2}, {0.0f, 1.0f, 0.3f, 0.3f, 0.0f, 0.5f}, 0.0f, 0.0f, 0.0f, 0.0f, true, 0.0f, 0.3f, 0.18f, 0.25f, 0.1f, 30.0f, 0.0f, 0.45, 0.0, 1.0, 0.8, 0.15, 0.0, 0.0f, 1.0f, 1.0f, 1, 0.7f, 4.0f, 0.6f},
    {"bebop", false, {1, 2, 3, 3, 0, 3}, {0.0f, 1.0f, 0.3f, 1.0f, 0.0f, 2.0f}, 0.0f, 0.0f, 0.0f, 0.0f, true, 0.0f, 0.3f, 0.18f, 0.25f, 0.1f, 0.0f, 0.0f, 0.45, 0.0, 1.0, 0.8, 0.15, 0.0, 0.0f, 1.0f, 1.0f, 1, 0.7f, 4.0f, 0.6f},
    {"baroque", true, {1, 1, 2, 0, 0, 0}, {0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f}, 80.0f, 76.0f, 4.0f, 50.0f, false, 0.0f, 0.3f, 0.0f, 0.0f, 0.1f, 30.0f, 0.0f, 0.3, 0.06, 1.08, 0.0, 0.0, 0.45, 0.0f, 1.3f, 0.75f, 1, 0.4f, 0.0f, 1.0f},
    {"classical", true, {1, 1, 1, 0, 0, 0}, {0.0f, 0.0f, 0.3f, 0.0f, 0.0f, 0.0f}, 80.0f, 76.0f, 4.0f, 50.0f, false, 0.0f, 0.3f, 0.0f, 0.0f, 0.1f, 30.0f, 1.0f, 0.3, 0.06, 1.08, 0.0, 0.0, 0.45, 0.0f, 1.3f, 0.75f, 1, 0.4f, 0.0f, 1.0f},
    {"romantic", true, {1, 1, 0, 0, 0, 0}, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, 80.0f, 76.0f, 4.0f, 50.0f, false, 0.0f, 0.3f, 0.0f, 0.0f, 0.1f, 30.0f, 1.0f, 0.3, 0.06, 1.08, 0.0, 0.0, 0.45, 0.0f, 1.3f, 0.75f, 1, 0.4f, 0.0f, 1.0f},
    {"folk", false, {1, 2, 3, 1, 0, 1}, {0.0f, 0.5f, 0.3f, 0.0f, 0.0f, 0.0f}, 0.0f, 0.0f, 0.0f, 0.0f, true, 0.0f, 0.3f, 0.18f, 0.25f, 0.1f, 0.0f, 0.0f, 0.45, 0.0, 1.0, 0.8, 0.15, 0.0, 0.0f, 1.0f, 1.0f, 0, 0.4f, 0.0f, 1.0f},
    {"opera", true, {1, 1, 0, 0, 0, 0}, {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f}, 80.0f, 76.0f, 4.0f, 50.0f, false, 0.0f, 0.3f, 0.0f, 0.0f, 0.1f, 30.0f, 1.0f, 0.25, 0.04, 1.04, 0.0, 0.0, 0.45, 0.0f, 1.3f, 0.75f, 1, 0.4f, 0.0f, 1.0f},
};

// The scat singers' words (singer/styles/scat.lexicon): how rare (1 common .. 4 rare), whose (B everyone's,
// L the men's, Louis Armstrong's; E the women's, Ella Fitzgerald's), the word in the singer's spelling.
struct ScatLexWord { int cls; char who; const char* text; };
inline constexpr ScatLexWord kScatLex[] = {
    {1, 'B', "du"},
    {1, 'B', "ba"},
    {1, 'B', "da"},
    {1, 'B', "bi"},
    {1, 'B', "di"},
    {1, 'B', "bop"},
    {1, 'B', "d@p"},
    {1, 'B', "dot"},
    {1, 'B', "la"},
    {1, 'B', "ja"},
    {1, 'B', "bo"},
    {1, 'L', "So"},
    {1, 'B', "bu"},
    {1, 'B', "bap"},
    {1, 'B', "dIt"},
    {1, 'B', "du bi"},
    {1, 'B', "du da"},
    {1, 'B', "ba da"},
    {1, 'B', "di da"},
    {2, 'B', "Su bi"},
    {2, 'B', "du wa"},
    {2, 'B', "bIp"},
    {2, 'B', "dap"},
    {2, 'L', "skit"},
    {2, 'L', "skat"},
    {2, 'L', "zut"},
    {2, 'L', "vut"},
    {2, 'B', "bi bop"},
    {2, 'L', "ri bop"},
    {2, 'B', "up"},
    {2, 'L', "dwi"},
    {2, 'L', "bwi"},
    {2, 'E', "tu dl"},
    {2, 'B', "wa"},
    {2, 'L', "zup"},
    {2, 'L', "Su"},
    {2, 'L', "lo"},
    {2, 'L', "li"},
    {2, 'L', "lu"},
    {2, 'L', "jo"},
    {2, 'L', "ji"},
    {2, 'E', "du dl a"},
    {2, 'E', "bu bi"},
    {2, 'E', "di dI"},
    {3, 'E', "dm"},
    {3, 'E', "bdn"},
    {3, 'E', "dja"},
    {3, 'L', "bja"},
    {3, 'L', "bdW"},
    {3, 'B', "gdY"},
    {3, 'E', "sbop"},
    {3, 'L', "kbop"},
    {3, 'B', "fdu"},
    {3, 'L', "dW"},
    {3, 'L', "if"},
    {3, 'L', "gaf"},
    {3, 'L', "m bop"},
    {3, 'L', "bR"},
    {3, 'E', "zYt"},
    {4, 'E', "du dl ot"},
    {4, 'E', "skI bi"},
    {4, 'E', "zI bi"},
    {4, 'E', "bdu dl"},
    {4, 'L', "kdut"},
    {4, 'L', "tbop"},
    {4, 'E', "dl ot"},
    {4, 'L', "brIp"},
    {4, 'L', "brip"},
    {4, 'L', "skip"},
    {4, 'L', "skup"},
    {4, 'L', "skId dat di dat"},
    {4, 'L', "rIp bop di bop di du"},
    {4, 'L', "zup di dup di bop"},
    {4, 'L', "di di di di da ba"},
    {4, 'E', "bI bi bI bi du dap"},
};

}  // namespace pajupilli
