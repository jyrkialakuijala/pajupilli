// The brass: a lip-reed in a cup mouthpiece on a long bore with a bell, the
// notes chosen by valves and the partial (src/horn.cc, src/hornplayer.cc).
// The bores are designed with tools/brass.py (transfer matrices): keep the
// two in step.
#include "instrument.h"
#include "knob.h"

#include <array>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <mutex>

namespace pajupilli {
namespace {

template <std::size_t N>
constexpr std::array<BorePoint, N> scaleBore(const BorePoint (&src)[N], double s) {
  std::array<BorePoint, N> out{};
  for (std::size_t i = 0; i < N; ++i) out[i] = {src[i].x * s, src[i].d * s};
  return out;
}

template <std::size_t N>
constexpr std::array<ValveDef, N> scaleValves(const ValveDef (&src)[N], double s) {
  std::array<ValveDef, N> out{};
  for (std::size_t i = 0; i < N; ++i) out[i] = {src[i].x * s, src[i].len * s, src[i].d * s, src[i].semis};
  return out;
}

// Single horn in F (research/horns.md section 9). From the lips: the cup (a
// volume), the throat (4.4 mm), the backbore to 8 mm, a conical leadpipe to
// the 11.6 mm cylindrical valve section, a long cone to the bell and a Bessel
// flare to 305 mm; the leadpipe and the cone meet the cylinder smoothly (a
// kink reflects: every other partial came out 2-3 dB weaker). The flare and
// the cone's start are fitted for the most even partials, the length to put
// them on F1 (43.65 Hz): partials 2..16 within 10 cents (tools/brass.py). The
// hand in the bell is put in by src/horn.cc (PJ_HORN_HAND), with the slide pushed in for it.
const BorePoint kHornBore[] = {
    {0.0, 4.40}, {11.6, 4.40}, {60.0, 8.00}, {300.0, 9.35}, {325.0, 9.49}, {350.0, 9.62},
    {375.0, 9.75}, {400.0, 9.88}, {425.0, 10.00}, {450.0, 10.11}, {475.0, 10.23}, {500.0, 10.33},
    {525.0, 10.44}, {550.0, 10.54}, {575.0, 10.63}, {600.0, 10.72}, {625.0, 10.81}, {650.0, 10.89},
    {675.0, 10.96}, {700.0, 11.04}, {725.0, 11.11}, {750.0, 11.17}, {775.0, 11.23}, {800.0, 11.28},
    {825.0, 11.33}, {850.0, 11.38}, {875.0, 11.42}, {900.0, 11.46}, {925.0, 11.49}, {950.0, 11.52},
    {975.0, 11.55}, {1000.0, 11.56}, {1025.0, 11.58}, {1050.0, 11.59}, {1075.0, 11.60}, {1100.0, 11.60},
    {1519.3, 11.60}, {1544.3, 11.62}, {1569.3, 11.66}, {1594.3, 11.74}, {1619.3, 11.84}, {1644.3, 11.98},
    {1669.3, 12.15}, {1694.3, 12.34}, {1719.3, 12.57}, {1744.3, 12.83}, {1769.3, 13.12}, {1794.3, 13.43},
    {1819.3, 13.78}, {1844.3, 14.16}, {1869.3, 14.57}, {1894.3, 15.01}, {1919.3, 15.48}, {1944.3, 15.98},
    {1969.3, 16.51}, {1994.3, 17.07}, {2019.3, 17.66}, {2044.3, 18.28}, {2069.3, 18.94}, {2094.3, 19.62},
    {2119.3, 20.33}, {2144.3, 21.07}, {2169.3, 21.85}, {2194.3, 22.65}, {2219.3, 23.48}, {2244.3, 24.35},
    {2269.3, 25.24}, {2294.3, 26.16}, {2319.3, 27.12}, {3391.0, 68.70}, {3432.1, 73.10}, {3469.9, 77.79},
    {3504.6, 82.77}, {3536.5, 88.07}, {3565.8, 93.72}, {3592.7, 99.72}, {3617.3, 106.11}, {3640.0, 112.91},
    {3660.9, 120.15}, {3680.0, 127.84}, {3697.6, 136.04}, {3713.7, 144.75}, {3728.6, 154.03}, {3742.2, 163.90},
    {3754.7, 174.40}, {3766.2, 185.57}, {3776.7, 197.47}, {3786.4, 210.12}, {3795.3, 223.58}, {3803.5, 237.91},
    {3811.0, 253.15}, {3817.9, 269.37}, {3824.3, 286.63}, {3830.1, 305.00}
};

// Valves 1, 2, 3 (whole tone, semitone, minor third): the loops fitted so
// partials 4..12 drop by their semitones (tools/brass.py -fit). Combinations
// are sharp, as on a real horn (1-2-3 by ~55 cents): the player's lips and the
// calibration take it up.
const ValveDef kHornValves[] = {
    {950.0, 477.8, 11.6, 2},
    {1000.0, 228.1, 11.6, 1},
    {1050.0, 741.0, 11.6, 3},
};

// The lips: mass and opening after Velut et al. 2017 and Harrison et al. 2015,
// Q 7.5 (heavier below 190 Hz, src/horn.cc; a sharper lip splits each slot in two regimes and a slur can leave the note in the sharp one); the outward mode at 0.85 of the note (a one-mass lip only meets the
// bore's resonance in phase well above its own), the inward one 1.3x higher.
// Mezzo-forte mouth pressure ~1.25x Fletcher & Tarnopolsky's threshold (6 Pa/Hz)
// at middle C, rising as f^1.45 (src/hornplayer.cc): harder, the lips pull the
// note sharp of the bore.
// Brassiness (since 2026-12-03; research/horns.md 6: the horn's B "not in what I read"): by the
// trumpet's own measure (the integral of D0 / D from the leadpipe, 0.86 m there against its 0.9),
// 1.7 m on this bore, read where the cylinder ends after the valves. (The lips pressed together
// when loud, as the trumpet's dynH 1.2, tried: 14 notes past mezzo-forte for 15 without; the loud
// slot still folds into a flat and a sharp branch from ~0.6 on most notes under G4.)
const LipParams kHornLips = {1.5e-6, 5.0, 7.5, 0.010, 0.074, 1.5e-5, 7.5, 300, 9000, 0.85,
                             1.3, 3.0, 0.7, kHornValves, 3, nullptr, 0, 0, 1.7, 1519};

// Written F#2..C6 (sounding B1..F5; OrchestraReview Brass #6: lower octave F#2..B2 on partial 2
// with valves 123..2 gives sounding B1..E2 at pitch without folding): standard single F horn fingerings,
// "123" = valves 1, 2, 3 ('x' pressed); the partial of the open or valved horn.
const NoteInfo kHornNotes[] = {
    {"xxx", 2},   // F#2 (sounding B1)
    {"xox", 2},   // G2  (sounding C2)
    {"oxx", 2},   // Ab2 (sounding C#2)
    {"xxo", 2},   // A2  (sounding D2)
    {"xoo", 2},   // Bb2 (sounding Eb2)
    {"oxo", 2},   // B2  (sounding E2)
    {"ooo", 2},   // C3  (sounding F2)
    {"xxx", 3},   // C#3
    {"xox", 3},   // D3
    {"oxx", 3},   // Eb3
    {"xxo", 3},   // E3
    {"xoo", 3},   // F3
    {"oxo", 3},   // F#3
    {"ooo", 3},   // G3
    {"oxx", 4},   // G#3
    {"xxo", 4},   // A3
    {"xoo", 4},   // Bb3
    {"oxo", 4},   // B3
    {"ooo", 4},   // C4
    {"xxo", 5},   // C#4
    {"xoo", 5},   // D4
    {"oxo", 5},   // Eb4
    {"ooo", 5},   // E4
    {"xoo", 6},   // F4
    {"oxo", 6},   // F#4
    {"ooo", 6},   // G4
    {"oxx+50", 8},  // G#4 (2026-12-11: 2+3 on the 8th, the 3rd slide pulled 50 mm as a player does for the sharp 2+3, -0..+2 c
                    // soft to loud. From 2026-12-03 valve 1 on the 7th partial (2+3 unshaded learned +21 c at mezzo-forte), but
                    // every slur out of it up to D4 and D#4 (the 8th) stayed on the 7th, -160 c the whole note: in a quick
                    // run whose 50 ms rests the speaking time closes to a slur too)
    {"oox", 8},   // A4 (2026-12-03: valve 3 alone, a player's remedy for a sharp 1+2; that learned +19 c at mezzo-forte only, this +5 c, soft to loud)
    {"xoo", 8},   // Bb4
    {"oxo", 8},   // B4
    {"ooo", 8},   // C5
    {"xxo", 10},  // C#5
    {"xoo", 10},  // D5
    {"oxo", 10},  // Eb5
    {"ooo", 10},  // E5
    {"xoo", 12},  // F5
    {"oxo", 12},  // F#5
    {"ooo", 12},  // G5
    {"oxx", 16},  // G#5
    {"xxo", 16},  // A5
    {"xoo", 16},  // Bb5
    {"oxo", 16},  // B5
    {"ooo", 16},  // C6
};

// Alternates (written): the same note on a neighbouring partial with other
// valves, as horn players use them when the standard one is out of tune or
// insecure (the calibration chooses per note). Up high the partials lie a
// semitone apart: partial 16 with valves is sharp, partial 15 the remedy.
const NoteInfo kHornAlt[] = {
    {"xxx+160", 2},  // F#2 (sounding B1: 3rd slide pulled for sharp 1+2+3)
    {"xox+80", 2},   // G2  (sounding C2: 3rd slide pulled for sharp 1+3)
    {"oxx+50", 2},   // Ab2 (sounding C#2: 3rd slide pulled for sharp 2+3)
    {"oox", 2},      // A2  (sounding D2: valve 3 alone for sharp 1+2)
    {nullptr, 0},    // Bb2
    {nullptr, 0},    // B2
    {nullptr, 0},    // C3
    {"xxx+160", 3},  // C#3 (sounding F#2: 3rd slide pulled for sharp 1+2+3)
    {"xox+80", 3},   // D3  (sounding G2: 3rd slide pulled for sharp 1+3)
    {"oxx+50", 3},   // Eb3 (sounding G#2: 3rd slide pulled for sharp 2+3)
    {"oox", 3},      // E3  (sounding A2: valve 3 alone for sharp 1+2)
    {nullptr, 0},    // F3
    {"xxx", 4},      // F#3
    {"xox", 4},      // G3
    {"oxx+50", 4},   // G#3 (sounding C#3: 3rd slide pulled for sharp 2+3)
    {"oox", 4},      // A3  (sounding D3: valve 3 alone for sharp 1+2)
    {"xxx", 5},   // Bb3
    {"xox", 5},   // B3
    {"oxx", 5},   // C4
    {"xxx", 6},   // C#4
    {"xox", 6},   // D4
    {"oxx", 6},   // Eb4
    {"xxo", 6},   // E4
    {nullptr, 0},  // F4
    {"xxx", 8},   // F#4
    {"xox", 8},   // G4
    {"xxx", 9},   // G#4
    {"xox", 9},   // A4
    {"oxx", 9},   // Bb4
    {"xxo", 9},   // B4
    {"xoo", 9},   // C5
    {"oxo", 9},   // C#5
    {"ooo", 9},   // D5
    {"oxx", 12},  // Eb5
    {"xxo", 12},  // E5
    {"xxx", 15},  // F5
    {"xox", 15},  // F#5
    {"oxx", 15},  // G5
    {"xxo", 15},  // G#5
    {"xoo", 15},  // A5
    {"oxo", 15},  // Bb5
    {"ooo", 15},  // B5
    {nullptr, 0},  // C6
};

const Design kHornDesign = {kHornBore, int(sizeof kHornBore / sizeof kHornBore[0]), nullptr, 0, kHornNotes,
                            0.0, 3830.1, false, nullptr, 0, {}, {}, &kHornLips, kHornAlt};


// B-flat trumpet (research/trumpet.md): the Smith-Watkins trumpet that Bilbao &
// Chick 2013 measured (their Fig. 7, digitised; its transfer matrices meet
// their measured peaks 1-7 within 1 %), the cup lumped (0.92 cm^3, a popping
// frequency ~815 Hz), x from the throat. The main tuning slide pulled 44.9 mm
// (at 400 mm): measured at 20 C, the bore is ~50 cents sharp with breathed air.
// Leadpipe 8.7 -> 11.75 mm, the cylinder to ~880 mm, a Bessel bell (eps ~0.6)
// to 126.8 mm.
constexpr BorePoint kTrumpetBore[] = {
    {0.0, 4.16}, {1.9, 4.07}, {6.0, 4.07}, {42.4, 5.79}, {47.4, 6.20}, {52.5, 6.49}, {57.2, 6.80}, {62.3, 7.10},
    {67.3, 7.49}, {77.4, 8.10}, {77.9, 9.69}, {78.4, 9.58}, {78.9, 8.70}, {81.2, 8.70}, {86.3, 8.80}, {88.2, 8.70},
    {150.5, 10.08}, {200.4, 10.78}, {250.4, 11.38}, {275.4, 11.71}, {308.3, 11.75}, {400.0, 11.75}, {761.4, 11.75},
    {776.2, 11.79}, {876.5, 11.79}, {976.4, 12.89}, {1016.2, 13.80}, {1066.2, 14.87}, {1076.3, 15.30}, {1116.5,
    16.49}, {1166.4, 18.29}, {1176.2, 18.76}, {1216.4, 20.51}, {1277.4, 24.52}, {1323.3, 29.94}, {1338.8, 33.09},
    {1352.4, 36.57}, {1362.5, 40.42}, {1378.3, 49.37}, {1383.3, 54.58}, {1389.3, 60.29}, {1393.8, 66.64}, {1398.8,
    73.67}, {1402.9, 81.41}, {1406.4, 89.98}, {1410.8, 99.44}, {1413.4, 109.90}, {1416.5, 126.77}
};

// Valves 1, 2, 3 (air meets 3, 2, 1): the loops fitted so partials 3..8 drop
// by their semitones (tools/brass.py -inst trumpet -fit). 1+3 and 1+2+3 are
// sharp (+27, +48 c): the ring finger kicks the 3rd slide out (ring13, ring123).
constexpr ValveDef kTrumpetValves[] = {
    {765.0, 182.8, 11.75, 2},
    {710.0, 89.1, 11.75, 1},
    {655.0, 281.6, 11.75, 3},
};

// The lips (research/trumpet.md 5.3): mass, width and swept area after Harrison
// et al. 2015 (Adachi & Sato's trumpet); the horn's Q and second mode;
// Fletcher & Tarnopolsky's professional's 7 Pa/Hz, up to 20 kPa. Brassiness:
// the outgoing wave read at the end of the cylinder, ~0.9 m of equivalent
// cylinder (B ~ 0.6 x 1.47 m).
const LipParams kTrumpetLips = {0.92e-6, 3.7, 7.5, 0.010, 0.074, 1.46e-5, 7.0, 600, 20000, 0.74,
                                1.3, 3.0, 1.05, kTrumpetValves, 3, nullptr, 0, 0, 0.9, 870, 30.9, 57.5, 1.2, 2.2};

// Written F#3..F6 (sounding E3..E-flat 6): the standard chart; partial 7 unused. Above C6 a lead player's
// (research/trumpet.md 7): C#6 1-2, D6 1, D#6 2, E6 open on the 10th partial, F6 1 on the 12th; the
// alternates on the 9th and 11th (2026-12-03: each calibrates within 1 c, softest dynamics 0.45-0.50).
// Played to written D#6: E6 and F6 come out 5-8 dB over C6 (their breath x1.20, x1.45) where the key
// table stands at its -10 dB floor from sounding A#5 up (src/gmkeys_data.h); C#6..D#6 within 2 dB. The
// muted trumpet to written D6 (its C#6 and F6 -8 and -10 c at one dynamics only).
const NoteInfo kTrumpetNotes[] = {
    {"xxx", 2}, {"xox", 2}, {"oxx", 2}, {"xxo", 2}, {"xoo", 2}, {"oxo", 2}, {"ooo", 2},  // F#3..C4
    {"xxx", 3}, {"xox", 3}, {"oxx", 3}, {"xxo", 3}, {"xoo", 3}, {"oxo", 3}, {"ooo", 3},  // C#4..G4
    {"oxx", 4}, {"xxo", 4}, {"xoo", 4}, {"oxo", 4}, {"ooo", 4},                          // G#4..C5
    {"xxo", 5}, {"xoo", 5}, {"oxo", 5}, {"ooo", 5},                                      // C#5..E5
    {"xoo", 6}, {"oxo", 6}, {"ooo", 6},                                                  // F5..G5
    {"oxx", 8}, {"xxo", 8}, {"xoo", 8}, {"oxo", 8}, {"ooo", 8},                          // G#5..C6
    {"xxo", 10}, {"xoo", 10}, {"oxo", 10}, {"ooo", 10}, {"xoo", 12},                     // C#6..F6
};

// Alternates (research/trumpet.md 4.2): 3 for 1+2, the next partial up.
const NoteInfo kTrumpetAlt[] = {
    {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {"oox", 2}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0},  // F#3..C4
    {nullptr, 0}, {nullptr, 0}, {nullptr, 0}, {"oox", 3}, {nullptr, 0}, {nullptr, 0}, {nullptr, 0},  // C#4..G4
    {nullptr, 0}, {"oox", 4}, {"xxx", 5}, {"xox", 5}, {"oxx", 5},                                    // G#4..C5
    {"xxx", 6}, {"xox", 6}, {"oxx", 6}, {"xxo", 6},                                                  // C#5..E5
    {nullptr, 0}, {"xxx", 8}, {"xox", 8},                                                            // F5..G5
    {"xxx", 9}, {"oox", 8}, {nullptr, 0}, {"xxo", 9}, {"xoo", 9},                                    // G#5..C6
    {"oxo", 9}, {"ooo", 9}, {"xxx", 10}, {"xxo", 10}, {"ooo", 11},                                   // C#6..F6
};

const Design kTrumpetDesign = {kTrumpetBore, int(sizeof kTrumpetBore / sizeof kTrumpetBore[0]), nullptr, 0,
                               kTrumpetNotes, 0.0, 1416.5, false, nullptr, 0, {}, {}, &kTrumpetLips, kTrumpetAlt};

// The trumpet with a Harmon mute, stem out (GM 60, "Muted Trumpet"; the Miles
// Davis sound; research/mutes.md). Its cork seals the bell at 48 mm (55 mm in
// from the rim): all the sound goes through the mute's neck (36 -> 44 mm,
// 45 mm), its chamber (88 x 85 mm, 0.5 l) and out of a 17 mm hole with a 31 mm
// sleeve. The chamber and the hole are the bore's last cells: a parasitic
// resonance at ~160 Hz below the trumpet's own, the low notes pulled sharp,
// the high ones flat (the lips take it up), the chamber's half-wave formant
// near 2 kHz, little below 1 kHz radiated.
const BorePoint kMutedTrumpetBore[] = {
    {0.0, 4.16}, {1.9, 4.07}, {6.0, 4.07}, {42.4, 5.79}, {47.4, 6.20}, {52.5, 6.49}, {57.2, 6.80}, {62.3, 7.10},
    {67.3, 7.49}, {77.4, 8.10}, {77.9, 9.69}, {78.4, 9.58}, {78.9, 8.70}, {81.2, 8.70}, {86.3, 8.80}, {88.2, 8.70},
    {150.5, 10.08}, {200.4, 10.78}, {250.4, 11.38}, {275.4, 11.71}, {308.3, 11.75}, {400.0, 11.75}, {761.4, 11.75},
    {776.2, 11.79}, {876.5, 11.79}, {976.4, 12.89}, {1016.2, 13.80}, {1066.2, 14.87}, {1076.3, 15.30}, {1166.4,
    18.29}, {1176.2, 18.76}, {1216.4, 20.51}, {1277.4, 24.52}, {1323.3, 29.94}, {1338.8, 33.09}, {1352.4, 36.57},
    {1362.5, 40.42}, {1376.0, 48.07}, {1376.5, 36.00}, {1421.0, 44.00}, {1421.5, 88.00}, {1506.0, 88.00}, {1506.5,
    17.00}, {1537.0, 17.00}
};

const Design kMutedTrumpetDesign = {kMutedTrumpetBore, int(sizeof kMutedTrumpetBore / sizeof kMutedTrumpetBore[0]),
                                    nullptr, 0, kTrumpetNotes, 0.0, 1537.0, false, nullptr, 0, {}, {},
                                    &kTrumpetLips, kTrumpetAlt};

// Tenor trombone with an F attachment: the large-bore tenor trombone that Bilbao & Chick 2013
// measured (their Fig. 7, read from the preprint's vector paths; its transfer
// matrices meet their measured peaks 1-16 within ~1 %; research/trombone.md),
// a Denis Wick 5AL mouthpiece (cup 9.6 cm^3, lumped 9.0: the lips take some;
// popping ~520 Hz), x from the throat. The slide's two legs (13.6 mm) and its
// crook 62.6..1567.4 mm; the tuning slide pulled 75 mm (at 1720 mm) for warm,
// breathed air; the bell section's cone and a Bessel-like flare to 213.7 mm.
const BorePoint kTromboneBore[] = {
    {0.0, 8.00}, {2.5, 7.23}, {17.5, 7.69}, {22.5, 8.08}, {27.5, 8.37}, {32.5, 8.89}, {42.5, 9.87}, {47.5, 10.63},
    {52.6, 12.72}, {57.6, 12.76}, {62.6, 13.60}, {662.5, 13.60}, {737.7, 14.79}, {892.3, 13.60}, {1567.4, 13.60},
    {1639.4, 13.84}, {1667.7, 14.23}, {1720.0, 14.33}, {1843.2, 14.43}, {1878.3, 14.48}, {1979.8, 15.16}, {2079.9,
    17.26}, {2180.2, 19.38}, {2187.0, 19.38}, {2289.1, 21.46}, {2376.8, 24.44}, {2389.3, 25.50}, {2476.3, 29.98},
    {2488.9, 31.04}, {2522.0, 33.07}, {2562.1, 36.62}, {2589.0, 39.00}, {2600.3, 40.40}, {2632.3, 44.75}, {2656.6,
    49.36}, {2676.1, 54.47}, {2689.2, 60.53}, {2705.5, 66.79}, {2716.8, 73.69}, {2726.2, 81.31}, {2734.3, 90.03},
    {2743.1, 99.34}, {2749.3, 109.61}, {2755.6, 121.36}, {2761.8, 133.91}, {2771.8, 164.17}, {2777.5, 181.15},
    {2781.8, 199.87}, {2783.7, 213.74}
};

// The F trigger: a rotor at the bell section's start, its loop fitted so
// partials 3..8 drop a fourth (tools/brass.py -inst trombone -fit).
const ValveDef kTromboneValves[] = {
    {1673.0, 966.7, 13.9, 5},
};

// The slide (mm of tube added, twice the travel): positions 1..7 fitted so
// partials 3..8 drop by their semitones (travel 86 .. 592 mm: "about 23 in"
// to 7th), then the F side's (the trigger down: wider apart; C2 in its 6th
// lies just past the B-flat 7th, its 7th out of reach).
const double kTromboneSlide[14] = {0, 171.9, 354.3, 546.8, 748.9, 960.8, 1183.9,
                                   0, 218.0, 456.1, 703.7, 965.6, 1242.5, 1500.0};

// The lips (research/trombone.md 5): width 13 mm (Boutin et al. 2020); mass
// 3.6 kg/m^2, the trumpet's (Mattéoli's 9.1 split the slots: a louder note
// jumped sharp, no dynamics left), its Q and second mode; mezzo-forte ~1.4 kPa
// at B-flat 2. Brassiness: the slide dominates (B = 0.71): the wave read at
// the end of the cylinder (~1.9 m), ~2 m of equivalent cylinder.
const LipParams kTromboneLips = {9.0e-6, 3.6, 7.5, 0.013, 0.074, 1.9e-5, 12.0, 500, 12000, 0.88,
                                 1.3, 3.0, 1.05, kTromboneValves, 1, kTromboneSlide, 62.6, 1567.4, 2.0, 1900,
                                 0, 0, 1.2, 2.2,
                                 // the low register's lips (instrument.h; weaknesses.md 10.1, heard and approved 2026-12-04):
                                 // under 250 Hz mass x (250/f), width x (250/f)^0.15 (C2 ~16 mm; Boutin et al. 2015:
                                 // 11-15 mm at B-flat 2), breath x (250/f): f^0.45 there; the F loop steepens too
                                 250, 1.0, 0.15, 1.0, true};

// C2..F5: the standard positions ("1".."7"; "A".."G" with the trigger) and
// partials. From A-flat 4 up the bore's partials 8..12 are 8..35 cents sharp:
// the player lowers the position ("+75": mm of tube more; the bore's error
// from tools/brass.py, then trimmed by the calibration's remaining error).
const NoteInfo kTromboneNotes[] = {
    {"Fx", 2},  // C2
    {"Ex", 2},  // C#2
    {"Dx", 2},  // D2
    {"Cx", 2},  // Eb2
    {"7o", 2},  // E2
    {"6o", 2},  // F2
    {"5o", 2},  // F#2
    {"4o", 2},  // G2
    {"3o", 2},  // Ab2
    {"2o", 2},  // A2
    {"1o", 2},  // Bb2
    {"7o", 3},  // B2
    {"6o", 3},  // C3
    {"5o", 3},  // C#3
    {"4o", 3},  // D3
    {"3o", 3},  // Eb3
    {"2o", 3},  // E3
    {"1o", 3},  // F3
    {"5o", 4},  // F#3
    {"4o", 4},  // G3
    {"3o", 4},  // Ab3
    {"2o", 4},  // A3
    {"1o", 4},  // Bb3
    {"4o", 5},  // B3
    {"3o", 5},  // C4
    {"2o", 5},  // C#4
    {"1o", 5},  // D4
    {"3o", 6},  // Eb4
    {"2o", 6},  // E4
    {"1o", 6},  // F4
    {"5o", 8},  // F#4
    {"4o", 8},  // G4
    {"3o+75", 8},  // Ab4
    {"2o+65", 8},  // A4
    {"1o+50", 8},  // Bb4
    {"4o+40", 10},  // B4
    {"3o+45", 10},  // C5
    {"2o+45", 10},  // C#5
    {"1o+40", 10},  // D5
    {"3o+85", 12},  // Eb5
    {"2o+90", 12},  // E5
    {"1o+60", 12},  // F5
};

// Alternates: the trigger for F2, E2, C3, B2; the long positions on the next
// partial up (players choose them to save slide travel).
const NoteInfo kTromboneAlt[] = {
    {nullptr, 0},  // C2
    {nullptr, 0},  // C#2
    {nullptr, 0},  // D2
    {nullptr, 0},  // Eb2
    {"Bx", 2},  // E2
    {"Ax", 2},  // F2
    {nullptr, 0},  // F#2
    {nullptr, 0},  // G2
    {nullptr, 0},  // Ab2
    {nullptr, 0},  // A2
    {nullptr, 0},  // Bb2
    {"Bx", 3},  // B2
    {"Ax", 3},  // C3
    {nullptr, 0},  // C#3
    {nullptr, 0},  // D3
    {nullptr, 0},  // Eb3
    {"7o", 4},  // E3
    {"6o", 4},  // F3
    {nullptr, 0},  // F#3
    {nullptr, 0},  // G3
    {"7o", 5},  // Ab3
    {"6o", 5},  // A3
    {"5o", 5},  // Bb3
    {"7o", 6},  // B3
    {"6o", 6},  // C4
    {"5o", 6},  // C#4
    {"4o", 6},  // D4
    {"6o", 7},  // Eb4
    {"5o", 7},  // E4
    {"4o", 7},  // F4
    {"3o", 7},  // F#4
    {"2o", 7},  // G4
    {nullptr, 0},  // Ab4
    {"4o", 9},  // A4
    {"3o", 9},  // Bb4
    {"2o", 9},  // B4
    {"1o", 9},  // C5
    {"5o", 12},  // C#5
    {"4o", 12},  // D5
    {nullptr, 0},  // Eb5
    {nullptr, 0},  // E5
    {nullptr, 0},  // F5
};

const Design kTromboneDesign = {kTromboneBore, int(sizeof kTromboneBore / sizeof kTromboneBore[0]), nullptr, 0,
                                kTromboneNotes, 0.0, 2783.7, false, nullptr, 0, {}, {}, &kTromboneLips,
                                kTromboneAlt};

// CC tuba, 4 valves (research/tuba.md 2.2): no published bore was found, so the shape is fitted on
// tools/brass.py's transfer matrices (tools/tubafit.py -spline -lsq -wbend 0.1, 2026-12-06) to two things at once:
// the open resonances measured on a one brass maker BE994 (Matteoli et al. 2022) transposed to C (10.6 c rms on
// peaks 2..12), and every valve combination's peaks 2..8 moving the open pattern down evenly (6.8 c rms about each
// combination's own move). The earlier fit (open peaks alone, 4.3 c) met its valve cylinder and long cone at a
// corner (~1.2-1.45 m) which, at partial 3's 3.5 m wavelength, made the open 3rd and 4th flat and let every valve
// lower partial 3 by half (valve 1: -106 c against -207..-245 for its neighbours), so C#2..F#2 sat 55-115 c sharp
// and the note table pulled 150-613 mm of slide. Now the bore from the shank is a smooth monotone curve (PCHIP
// through knots at 0.45, 0.9, 1.4, 2.0, 2.7, 3.4, 3.9 m, its bending penalised): an 8.3 mm throat, a leadpipe
// 13 -> 18 mm, the valves on a gently conical section 19.4 -> 21.5 mm (as the Miraphone 1291's 19.6 -> 21.2), a
// smooth cone to 47.8 mm at 3.96 m and a Bessel bell (eps 0.81) to 470 mm; 5.10 m as fitted. A main tuning slide of
// 130 mm of tube at 1.5 m (5.23 m open): the lips play above the resonance in the low register (~+30 c where they
// are steady), and on the bore as fitted the calibration found C#2 +46 c, C4 on its alternate -160 c, A2 not
// holding and 14 notes not reaching soft; with 40/70/100/130/160 mm the 130 is the first with every note holding,
// no breath past x1.45 and 7 notes short of soft (160 brought in two more alternates). The cup (9 cm^3) lumped.
constexpr BorePoint kTubaBore[] = {
    {0.0, 8.30}, {14.0, 8.30}, {90.0, 13.00}, {114.0, 13.11}, {138.0, 13.22}, {162.0, 13.34}, {186.0, 13.45},
    {210.0, 13.57}, {234.0, 13.70}, {258.0, 13.82}, {282.0, 13.95}, {306.0, 14.07}, {330.0, 14.21}, {354.0, 14.34},
    {378.0, 14.47}, {402.0, 14.61}, {426.0, 14.75}, {450.0, 14.89}, {474.0, 15.04}, {498.0, 15.19}, {522.0, 15.34},
    {546.0, 15.50}, {570.0, 15.66}, {594.0, 15.82}, {618.0, 15.99}, {642.0, 16.15}, {666.0, 16.32}, {690.0, 16.50},
    {714.0, 16.67}, {738.0, 16.84}, {762.0, 17.02}, {786.0, 17.19}, {810.0, 17.36}, {834.0, 17.54}, {858.0, 17.71},
    {882.0, 17.88}, {906.0, 18.05}, {930.0, 18.22}, {954.0, 18.41}, {978.0, 18.59}, {1002.0, 18.78}, {1026.0, 18.97},
    {1050.0, 19.17}, {1074.0, 19.36}, {1098.0, 19.56}, {1122.0, 19.75}, {1146.0, 19.95}, {1170.0, 20.13},
    {1194.0, 20.32}, {1218.0, 20.50}, {1242.0, 20.67}, {1266.0, 20.84}, {1290.0, 21.00}, {1314.0, 21.15},
    {1338.0, 21.29}, {1362.0, 21.42}, {1386.0, 21.53}, {1410.0, 21.64}, {1434.0, 21.73}, {1458.0, 21.82},
    {1482.0, 21.91}, {1500.0, 21.97}, {1630.0, 21.97}, {1636.0, 21.99}, {1660.0, 22.06}, {1684.0, 22.13},
    {1708.0, 22.20}, {1732.0, 22.26}, {1756.0, 22.32}, {1780.0, 22.38}, {1804.0, 22.44}, {1828.0, 22.50},
    {1852.0, 22.55}, {1876.0, 22.61}, {1900.0, 22.67}, {1924.0, 22.73}, {1948.0, 22.79}, {1972.0, 22.85},
    {1996.0, 22.92}, {2020.0, 22.99}, {2044.0, 23.06}, {2068.0, 23.14}, {2092.0, 23.23}, {2116.0, 23.32},
    {2140.0, 23.41}, {2164.0, 23.51}, {2188.0, 23.61}, {2212.0, 23.72}, {2236.0, 23.83}, {2260.0, 23.95},
    {2284.0, 24.07}, {2308.0, 24.20}, {2332.0, 24.32}, {2356.0, 24.46}, {2380.0, 24.59}, {2404.0, 24.73},
    {2428.0, 24.88}, {2452.0, 25.02}, {2476.0, 25.18}, {2500.0, 25.33}, {2524.0, 25.49}, {2548.0, 25.65},
    {2572.0, 25.82}, {2596.0, 25.99}, {2620.0, 26.17}, {2644.0, 26.34}, {2668.0, 26.52}, {2692.0, 26.71},
    {2716.0, 26.90}, {2740.0, 27.09}, {2764.0, 27.28}, {2788.0, 27.48}, {2812.0, 27.68}, {2836.0, 27.89},
    {2860.0, 28.10}, {2884.0, 28.33}, {2908.0, 28.56}, {2932.0, 28.81}, {2956.0, 29.06}, {2980.0, 29.32},
    {3004.0, 29.59}, {3028.0, 29.87}, {3052.0, 30.16}, {3076.0, 30.46}, {3100.0, 30.76}, {3124.0, 31.07},
    {3148.0, 31.38}, {3172.0, 31.71}, {3196.0, 32.03}, {3220.0, 32.37}, {3244.0, 32.71}, {3268.0, 33.05},
    {3292.0, 33.40}, {3316.0, 33.75}, {3340.0, 34.11}, {3364.0, 34.47}, {3388.0, 34.84}, {3412.0, 35.21},
    {3436.0, 35.58}, {3460.0, 35.95}, {3484.0, 36.32}, {3508.0, 36.70}, {3532.0, 37.08}, {3556.0, 37.46},
    {3580.0, 37.87}, {3604.0, 38.28}, {3628.0, 38.71}, {3652.0, 39.15}, {3676.0, 39.60}, {3700.0, 40.05},
    {3724.0, 40.52}, {3748.0, 40.99}, {3772.0, 41.47}, {3796.0, 41.95}, {3820.0, 42.43}, {3844.0, 42.92},
    {3868.0, 43.41}, {3892.0, 43.89}, {3916.0, 44.38}, {3940.0, 44.86}, {3964.0, 45.34}, {3988.0, 45.82},
    {4012.0, 46.29}, {4036.0, 46.75}, {4060.0, 47.21}, {4084.0, 47.67}, {4088.8, 47.76}, {4223.9, 52.53},
    {4343.9, 57.78}, {4450.6, 63.56}, {4545.6, 69.91}, {4630.0, 76.90}, {4705.0, 84.59}, {4771.7, 93.04},
    {4831.0, 102.34}, {4883.8, 112.57}, {4930.7, 123.83}, {4972.4, 136.21}, {5009.5, 149.82}, {5042.4, 164.80},
    {5071.8, 181.27}, {5097.8, 199.39}, {5121.0, 219.32}, {5141.6, 241.24}, {5159.9, 265.36}, {5176.2, 291.89},
    {5190.7, 321.06}, {5203.6, 353.16}, {5215.1, 388.46}, {5225.2, 427.29}, {5234.3, 470.00}
};

// Valves 2, 1, 3, 4 at 1.08..1.38 m (a non-compensating front-action CC tuba), each loop the bore's own diameter
// where it leaves it, the loops fitted to partials 2..10 of each alone (tools/brass.py fit_loops). The combinations
// come out sharp by length alone, evenly on every partial: 1+3 +31..35 c, 1+2+3 +52..60, 1+4 +35..62, 2+4 +14..46,
// 1+2+4 +72, 2+3+4 +93 (TMM), as on the real instrument: hence the 4th for 1+3, 2+4 for 1+2+3.
constexpr ValveDef kTubaValves[] = {
    {1180.5, 626.2, 20.22, 2},
    {1080.5, 293.7, 19.42, 1},
    {1280.5, 980.6, 20.94, 3},
    {1380.5, 1751.6, 21.51, 5},
};

// The lips: research/tuba.md 5 (w 16 mm in a 33 mm cup, H up to 2.5 mm);
// the trumpet's and trombone's mass, Q, second mode. Mezzo-forte ~6 Pa/Hz x
// 2 (the low notes a few hundred Pa) up to 8 kPa. Brassiness small (B ~0.36:
// a cone), read after the first three valves (the 4th is at 1380.5 mm).
// Under D2 (75 Hz) the breath x (75 / f)^1.3: E1 x2.2, C2 x1.2. Without, E1..Bb1 stayed under the lips' threshold at a soft key.
const LipParams kTubaLips = {9.0e-6, 3.6, 7.5, 0.016, 0.074, 3.2e-5, 12.0, 300, 8000, 0.88,
                             1.3, 3.0, 1.05, kTubaValves, 4, nullptr, 0, 0, 0.5, 1300,
                             0, 0, 1.2, 2.2, 75, 0, 0, 1.3};

// E1..F4 (Everett's CC chart, the 4-valve choices: 4 for 1-3, 2-4 for 1-2-3). On the 2026-12-06 bore every chart
// note's resonance lies within +-26 c of its pitch unpulled (TMM) but F#1 on 2-4 (+46 c): its 4th slide pulled
// 160 mm of tube (+9 c). With the main slide, E1 (2-3-4) and Ab1 (2-3) calibrated +20 and +16 c: Ab1 pulled 70 mm
// (-0 c); E1 120 mm, in tune at the breath x1.45 it needs to speak soft (at x1.2 silent under 0.35: the
// calibration's soft reach, src/calibrate.cc breathLine). The old bore's pulls (E1 613, F#1 584, F1 480, E2 409, Eb2 366, F2 334 mm ...) are gone.
const NoteInfo kTubaNotes[] = {
    {"oxxx+120", 2},  // E1
    {"xxox", 2},  // F1
    {"oxox+160", 2},  // F#1
    {"ooox", 2},  // G1
    {"oxxo+70", 2},  // Ab1
    {"xxoo", 2},  // A1
    {"xooo", 2},  // Bb1
    {"oxoo", 2},  // B1
    {"oooo", 2},  // C2
    {"oxox", 3},  // C#2
    {"ooox", 3},  // D2
    {"oxxo", 3},  // Eb2
    {"xxoo", 3},  // E2
    {"xooo", 3},  // F2
    {"oxoo", 3},  // F#2
    {"oooo", 3},  // G2
    {"oxxo", 4},  // Ab2
    {"xxoo", 4},  // A2
    {"xooo", 4},  // Bb2
    {"oxoo", 4},  // B2
    {"oooo", 4},  // C3
    {"xxoo", 5},  // C#3
    {"xooo", 5},  // D3
    {"oxoo", 5},  // Eb3
    {"oooo", 5},  // E3
    {"xooo", 6},  // F3
    {"oxoo", 6},  // F#3
    {"oooo", 6},  // G3
    {"oxxo", 8},  // Ab3
    {"xxoo", 8},  // A3
    {"xooo", 8},  // Bb3
    {"oxoo", 8},  // B3
    {"oooo", 8},  // C4
    {"oxoo", 9},  // C#4
    {"oooo", 9},  // D4
    {"oxoo", 10},  // Eb4
    {"oooo", 10},  // E4
    {"xooo", 12},  // F4
};

const NoteInfo kTubaAlt[] = {
    {nullptr, 0},  // E1
    {"xoox", 2},  // F1
    {nullptr, 0},  // F#1
    {"xoxo", 2},  // G1
    {nullptr, 0},  // Ab1
    {"ooxo", 2},  // A1
    {nullptr, 0},  // Bb1
    {nullptr, 0},  // B1
    {"xoox", 3},  // C2
    {"xxxo", 3},  // C#2
    {"xoxo", 3},  // D2
    {nullptr, 0},  // Eb2
    {"ooxo", 3},  // E2
    {nullptr, 0},  // F2
    {"oxox", 4},  // F#2
    {"ooox", 4},  // G2
    {nullptr, 0},  // Ab2
    {"ooxo", 4},  // A2
    {nullptr, 0},  // Bb2
    {nullptr, 0},  // B2
    {"oxxo", 5},  // C3
    {"xxxo", 6},  // C#3
    {"ooox", 6},  // D3
    {"oxxo", 6},  // Eb3
    {"xxoo", 6},  // E3
    {nullptr, 0},  // F3
    {nullptr, 0},  // F#3
    {nullptr, 0},  // G3
    {nullptr, 0},  // Ab3
    {nullptr, 0},  // A3
    {nullptr, 0},  // Bb3
    {nullptr, 0},  // B3
    {"xooo", 9},  // C4
    {"xxoo", 10},  // C#4
    {"xooo", 10},  // D4
    {"oxxo", 10},  // Eb4
    {"xxoo", 12},  // E4
    {"oooo", 11},  // F4
};

const Design kTubaDesign = {kTubaBore, int(sizeof kTubaBore / sizeof kTubaBore[0]), nullptr, 0, kTubaNotes, 0.0,
                            5234.3, false, nullptr, 0, {}, {}, &kTubaLips, kTubaAlt};

// German rotary-valve C trumpet (OrchestraReview Brass #11): exact 2^(-2/12) acoustic scale of the
// Bb trumpet (written/sounding F#3..F6 at concert pitch, transpose 0).
constexpr double kCTruScale = 0.8908987181403393;
constexpr auto kCTruBore = scaleBore(kTrumpetBore, kCTruScale);
constexpr auto kCTruValves = scaleValves(kTrumpetValves, kCTruScale);
const LipParams kCTruLips = {0.92e-6, 3.7, 7.5, 0.010, 0.074, 1.46e-5, 7.0, 600, 20000, 0.74,
                             1.3, 3.0, 1.05, kCTruValves.data(), 3, nullptr, 0, 0, 0.9 * kCTruScale, 870 * kCTruScale,
                             30.9 * kCTruScale, 57.5 * kCTruScale, 1.2, 2.2};
const Design kCTruDesign = {kCTruBore.data(), int(kCTruBore.size()), nullptr, 0, kTrumpetNotes, 0.0,
                            1416.5 * kCTruScale, false, nullptr, 0, {}, {}, &kCTruLips, kTrumpetAlt};

// Orchestral F tuba (OrchestraReview Brass #11): exact 2^(-5/12) acoustic scale of the CC tuba
// (pitched a perfect fourth higher: transpose +5 on the CC fingering chart -> sounding A1..Bb4).
constexpr double kFTubaScale = 0.7491535384383407;
constexpr auto kFTubaBore = scaleBore(kTubaBore, kFTubaScale);
constexpr auto kFTubaValves = scaleValves(kTubaValves, kFTubaScale);
const LipParams kFTubaLips = {8.2e-6, 3.6, 7.5, 0.015, 0.074, 2.9e-5, 11.5, 320, 8500, 0.86,
                              1.3, 3.0, 1.05, kFTubaValves.data(), 4, nullptr, 0, 0, 0.5 * kFTubaScale, 1300 * kFTubaScale,
                              0, 0, 1.2, 2.2};
const Design kFTubaDesign = {kFTubaBore.data(), int(kFTubaBore.size()), nullptr, 0, kTubaNotes, 0.0,
                             5234.3 * kFTubaScale, false, nullptr, 0, {}, {}, &kFTubaLips, kTubaAlt};

}  // namespace

// Tuba internal waveguide rate (PJ_TUBA_FS: 0 keeps the calibrated 20/24 kHz defaults matching
// cal_data.h; 24000, 32000 or 48000 opens the upper band for ff brassiness and tongue noise;
// applied lazily in findInstrument() so kBrass[] stays constant-initialized).
double tubaFs(double def) {
  const char* raw = std::getenv("PJ_TUBA_FS");
  const double f = knob("PJ_TUBA_FS", 0.0);
  if (!raw || !*raw || f == 0.0) return def;
  double chosen = def;
  if (f >= 44000.0) chosen = 48000.0;
  else if (f >= 30000.0) chosen = 32000.0;
  else if (f >= 22000.0) chosen = 24000.0;
  const bool exact = (f == def || f == 24000.0 || f == 32000.0 || f == 48000.0);
  if (!exact) {
    static std::mutex mu;
    static bool warned = false;
    std::lock_guard<std::mutex> lock(mu);
    if (!warned) {
      warned = true;
      std::fprintf(stderr, "PJ_TUBA_FS=%s: unsupported rate (supported: 0, 24000, 32000, 48000): using %.0f Hz\n", raw, chosen);
    }
  }
  return chosen;
}

// Horn in F: sounds a fifth below written; 32 kHz (dx 11.2 mm, 342 cells and
// the loops).
extern const Instrument kBrass[] = {
    {"horn", -7, 42, 84, 1, 1, 1, 32000, 0, false, false, 0, 0.3, Kind::kLip, &kHornDesign, "horn"},
    // B-flat trumpet: sounds a tone below written; 48 kHz (dx 7.5 mm, 190 cells and the loops).
    {"trumpet", -2, 54, 87, 1, 1, 1, 48000, 0, false, false, 0, 0.3, Kind::kLip, &kTrumpetDesign, "trumpet"},
    // Tenor trombone (F attachment), at pitch; 32 kHz (dx 11.2 mm, 249 cells, the
    // slide's 134 stretched up to 2x).
    {"trombone", 0, 36, 77, 1, 1, 1, 32000, 0, false, false, 0, 0.3, Kind::kLip, &kTromboneDesign, "trombone"},
    // CC tuba, at pitch; 20 kHz default (dx 17.9 mm, 282 cells and the loops; PJ_TUBA_FS=32000|48000).
    {"tuba", 0, 28, 65, 1, 1, 1, 20000, 0, false, false, 0, 0.3, Kind::kLip, &kTubaDesign, "tuba"},
    {"muted-trumpet", -2, 54, 86, 1, 1, 1, 48000, 0, false, false, 0, 0.3, Kind::kLip, &kMutedTrumpetDesign, "trumpet"},
    // German/orchestral brass variants (OrchestraReview Brass #11):
    {"rotary-trumpet", -2, 54, 87, 1, 1, 1, 48000, 0, false, false, 0, 0.3, Kind::kLip, &kTrumpetDesign, "trumpet"},
    {"rotary-trumpet-c", 0, 54, 87, 0.890899, 1, 1, 48000, 0, false, false, 0, 0.3, Kind::kLip, &kCTruDesign, "trumpet"},
    {"double-horn", -7, 42, 84, 1, 1, 1, 32000, 0, false, false, 0, 0.3, Kind::kLip, &kHornDesign, "horn"},
    {"wiener-horn", -7, 42, 84, 1, 1, 1, 32000, 0, false, false, 0, 0.3, Kind::kLip, &kHornDesign, "horn"},
    {"german-trombone", 0, 36, 77, 1, 1, 1, 32000, 0, false, false, 0, 0.3, Kind::kLip, &kTromboneDesign, "trombone"},
    {"f-tuba", 5, 28, 65, 0.749154, 1, 1, 24000, 0, false, false, 0, 0.3, Kind::kLip, &kFTubaDesign, "tuba"},
};
extern const int kNumBrass = int(sizeof kBrass / sizeof kBrass[0]);

}  // namespace pajupilli
