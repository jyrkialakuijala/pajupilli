# The singer's resonance aims: where the first resonance sits against the partials (2026-12-08)

State: built behind `PJ_SINGER_FTUNE` (off by default; with it off the render is bit-identical), **not yet heard**.
Everything below is measured, not listened to. It continues research/singer_head_resonance.md (the classical throat,
candidate A), whose open point it takes up: held notes loud and dull where a partial sits just under the first
resonance, and vowels close together.

The "after" line, on top of candidate A:

    PJ_SINGER_THROAT=1 PJ_SINGER_AH=0.1 PJ_SINGER_CLASSICAL_OPEN=0.15 PJ_SINGER_HEAD_OPEN=0.05 PJ_SINGER_FTUNE=1

## 1. What trained singers do

- **A strong partial is not left just under or on the first resonance (R1).** Under the resonance the tract's load on
  the folds is inertive: the folds swing wider, the partial is boosted by the resonance as well, and the note comes out
  loud and dull (Titze 2008: harmonics are placed in the favourable reactance regions rather than on the resonances,
  and instabilities appear where a harmonic crosses a formant). The singer's answer is a small change of the mouth.
- **Women above the staff: R1 on the fundamental.** From about C5 a soprano opens the jaw so that R1 follows f0
  (Sundberg; Joliveau, Smith & Wolfe 2004); most also bring R2 to 2 f0. Altos and mezzos do it for the vowels with a
  low R1, and in the lower range put R1 near 2 f0 (Henrich, Smith & Wolfe 2011).
- **Men in the passaggio cover.** Where 2 f0 comes up to the vowel's R1 (baritones about B3 to E4, tenors D4 to G4),
  the untrained voice lets R1 chase the second partial (the yell); the trained one lets R1 fall under it: lips
  rounded and forward, larynx low, the vowel darkened (Miller & Schutte 1990; Bozeman 2013: "turning over").
  Tenors and baritones use R1:2 f0 and R1:3 f0 over part of the range (Henrich et al. 2011); a tenor's top brings R2
  onto 3 f0 or 4 f0.
- **Elsewhere: evenness.** Small changes of the opening so that level and brightness run evenly over neighbouring
  semitones, the vowel kept recognisable.

Read for this work: the abstract of Henrich, Smith & Wolfe 2011 and Titze 2008. The others are from memory of the
literature, not read again.

## 2. What the model did (candidate A, before)

Held notes at one breath pressure, each vowel on every semitone (`PJ_SINGER_FORMANT_CHECK=1`):

- The boom is one-sided, as in the books: the baritone's "la" rises 10 dB from C#3 to F3 as the 4th partial climbs to
  just under R1 (554 Hz), and the ring falls to -27.6 dB there; again at C4 (2nd partial).
- The mezzo's R1 on "li" and "lu" (604 to 745 Hz) falls under her pitch from D#5 and E5; the note is pulled flat (33 and
  23 cents at D#5 in the check, 67 to 89 cents on a scale's D5/C#5) and the fundamental carries it.
- The singer's opening in a long note's middle is 0.55 on every vowel, so the first resonances lie together: the
  baritone's a e i o u at 554, 566, 552, 598, 539 Hz.

## 3. What was built

- **The tract's resonances for a shape** (`tractResonances`, src/sing_formant.cc): chain matrices over the area
  function as it is sung (taken through puhuja's `Synth::setShapeProbe`), with wall yield, viscous loss and the lips'
  radiation; peaks from 150 Hz.
- **A cover** (`Expr::cover` in puhuja's expression line): lips rounded and forward, the larynx lower, the mouth a
  little narrower. With `Expr::open` it makes one axis, the mouth's shape s from -1 (covered) to +1 (open).
- **The practice** `./pajupilli -singer-formants` (about 2.5 minutes for the mezzo and the baritone on 30 threads),
  run with the singer's knobs as they will be sung, writes src/singerformant_data.h: for a voice, a throat, a vowel
  sound (each language's, through the lyric readers) and a key, at twelve shapes: R1, R2, the level, the ring (2-4 kHz
  against under 2 kHz), how far off the key the note came out, and the opening the singer gives the note by itself.
- **The plan** (once per voice, `makePlan`): a best path through the keys of each vowel over the twelve shapes. A
  shape costs by: R1 off the vowel's own (keep), the level off the vowel's median (so that a booming key steps off
  its partial), the ring, R1 under the pitch (R1:f0), the pitch just under R1 up to 15 % (the flat zone), a man's R1
  on or just over 2 f0 from his passaggio up when 2 f0 has reached the vowel (cover: only the shapes that leave R1
  under 2 f0 are free), the note having come out off its key in the practice; a step costs by the change of level and
  of shape between neighbouring keys (evenness).
- **Singing** (`formantFrame`, called per expression frame; classical schools only): where the plan lies well off the
  singer's own opening, or where the singer's own way through the note would pass a shape that pulls the pitch, the
  planned shape is sung outright; elsewhere the plan's small step is added to the singer's own opening. From the
  previous note's shape the mouth eases over 90 ms (`PJ_SINGER_FTUNE_EASE_MS`). Nothing moves per cycle; the period
  and the folds are untouched.

Knobs (all read by src/sing_formant.cc): `PJ_SINGER_FTUNE` (0..1, the amount), `_KEEP` (the vowel), `_LEVEL`, `_RING`,
`_RULE` (R1:f0 and cover), `_OVER` (1.03), `_ZONE`, `_PITCH`, `_EVEN`, `_SMOOTH`, `_MOVE`, `_VOWEL` (1: the vowel's R1
as sung; under 1: towards the vowel without the fixed opening, the vowels further apart), `_EASE_MS`, `_LOG`.

## 4. Measured

Candidate A -> A with `PJ_SINGER_FTUNE=1`.

**Held notes at one breath pressure** (the check; baritone D2-G4, mezzo A3-A5): level range / mean step between
neighbouring semitones / worst step, dB; ring median (lowest).

| | before | after |
|---|---|---|
| baritone a | 16.8 / 2.30 / 6.3; -18.9 (-27.6) | 11.1 / 1.15 / 2.8; -18.7 (-23.0) |
| baritone e | 15.7 / 2.34 / 5.0; -17.8 (-25.4) | 10.4 / 0.91 / 2.3; -15.4 (-22.9) |
| baritone i | 12.5 / 1.31 / 4.3; -14.3 (-19.5) | 7.9 / 0.69 / 1.7; -13.5 (-17.4) |
| baritone o | 15.0 / 1.83 / 5.4; -19.1 (-26.8) | 11.5 / 1.06 / 2.3; -19.2 (-27.1) |
| baritone u | 11.2 / 1.20 / 4.8; -17.6 (-25.0) | 9.9 / 0.65 / 3.2; -17.9 (-24.4) |
| mezzo a | 9.5 / 1.68 / 4.7; -13.0 (-19.5) | 4.4 / 0.78 / 2.4; -13.2 (-18.5) |
| mezzo e | 10.0 / 1.98 / 5.8; -13.0 (-19.5) | 4.1 / 0.69 / 2.0; -8.8 (-20.7) |
| mezzo i | 10.5 / 1.50 / 4.4; -6.8 (-18.0) | 8.8 / 1.23 / 3.5; -7.2 (-12.2) |
| mezzo o | 5.9 / 0.95 / 2.7; -15.3 (-22.8) | 5.2 / 0.54 / 1.5; -15.2 (-23.8) |
| mezzo u | 10.7 / 1.92 / 5.3; -11.9 (-25.6) | 9.9 / 1.47 / 5.0; -11.7 (-18.2) |

Pitch in the check: the mezzo's worst miss on "i" 33 -> 2 cents, on "u" 23 -> 3; the baritone's "i" 7 -> 13 on one
key; the medians under 2 cents before and after.

**Sung scales** (dry, 1.5 s a note, baritone A2-F4, mezzo A3-A5), the same four numbers and the singing power ratio's
median (worst):

| | before | after |
|---|---|---|
| baritone a | 14.2 / 2.14 / 7.7; -24.6 (-32.4) | 9.7 / 1.32 / 6.1; -21.7 (-28.9) |
| baritone e | 14.7 / 2.12 / 7.3; -20.5 (-30.2) | 11.1 / 1.69 / 5.1; -18.4 (-28.0) |
| baritone i | 11.5 / 1.78 / 3.2; -16.3 (-24.0) | 9.0 / 1.28 / 5.0; -15.7 (-23.8) |
| baritone o | 13.1 / 2.22 / 5.1; -21.3 (-33.6) | 11.6 / 1.51 / 3.6; -20.4 (-30.7) |
| baritone u | 15.9 / 2.73 / 8.7; -21.8 (-28.2) | 14.1 / 2.49 / 8.6; -20.9 (-29.1) |
| mezzo a | 16.8 / 2.30 / 6.3; -14.7 (-23.0) | 14.8 / 1.50 / 4.1; -13.3 (-19.7) |
| mezzo e | 14.4 / 2.28 / 5.1; -13.7 (-20.9) | 16.5 / 2.34 / 7.4; -9.9 (-22.0) |
| mezzo i | 17.8 / 2.78 / 8.5; -9.3 (-22.0) | 18.6 / 2.40 / 8.5; -8.9 (-26.3) |
| mezzo o | 10.4 / 1.31 / 5.4; -14.6 (-24.3) | 10.5 / 1.59 / 6.0; -15.6 (-23.8) |
| mezzo u | 16.9 / 2.79 / 5.9; -11.8 (-29.9) | 19.0 / 3.21 / 11.5; -11.6 (-19.5) |

The scales' level pattern is mostly not the tract's: the practised level tables (src/singerdyn_data.h) were made on
the old throat and now correct booms that are no longer there. With them off (`PJ_SINGER_DYN=0`) the same scales run
8.6 / 1.50 -> 6.3 / 0.88 (baritone a), 7.6 / 1.60 -> 6.4 / 0.80 (e), 7.3 / 1.31 -> 5.0 / 0.87 (o), 8.5 / 1.16 ->
6.7 / 0.72 (mezzo a), 6.4 / 0.97 -> 5.9 / 0.60 (e); the mezzo's "u" 8.3 / 1.26 -> 10.1 / 1.37 is the exception (her
top keys opened to hold the pitch are louder). The mezzo's worst pitch on the "i" scale: 71 -> 11 cents.

The baritone's E3 on "a" (the coach's example), sung scale: level +2.8 -> -1.2 dB against the scale's others, singing
power ratio -32.4 -> -25.3 dB.

**The vowels' map.** As sung in a long note's middle, R1 / R2 at the middle key, and R1's reach over the keys:

| | before | after |
|---|---|---|
| baritone a | 554 / 1368 (554..574) | 558 / 1359 (496..592) |
| baritone e | 566 / 1403 (566..604) | 576 / 1431 (511..676) |
| baritone i | 552 / 1788 (552..608) | 535 / 1855 (476..620) |
| baritone o | 598 / 1118 (580..598) | 595 / 1104 (495..603) |
| baritone u | 539 / 1200 (532..544) | 527 / 1212 (501..551) |
| mezzo a | 824 / 1560 (794..836) | 830 / 1553 (749..862) |
| mezzo e | 800 / 1638 (794..828) | 764 / 1977 (752..830) |
| mezzo i | 655 / 2010 (604..743) | 609 / 2081 (609..800) |
| mezzo o | 812 / 1306 (780..816) | 802 / 1305 (771..821) |
| mezzo u | 648 / 1418 (584..714) | 684 / 1421 (574..766) |

The aims as built keep each vowel where the singer has it and move it by the key; they do not pull the vowels apart.
`PJ_SINGER_FTUNE_VOWEL=0.5` does (the baritone's i 424 / 2074, u 415, e 570 / 1833; the mezzo's i 475 / 2279, u 549,
e 726 / 2014): measured in the songs below, not chosen, a variant to hear.

**The songs,** the voice alone and dry, A -> tuned (-> with `_VOWEL=0.5`):

| | Gute Nacht, baritone (309 notes) | Après un rêve, mezzo (157 notes) |
|---|---|---|
| singing power ratio, median | -19.4 -> -20.0 (-19.7) | -11.5 -> -11.0 (-11.0) |
| ring centre | 2692 -> 2646 Hz | 2938 -> 2937 Hz |
| pitch, median miss | 5.6 -> 6.2 (5.5) c | 8.8 -> 8.5 (8.8) c |
| notes over 30 c off | 0 -> 0 | 1 -> 0 |
| the notes' level spread | 2.30 -> 2.48 (2.56) dB | 2.61 -> 2.49 (2.50) dB |
| the spectrum's strongest place under 2 kHz | 580 -> 574 Hz | 1529 -> 656 Hz |

In the songs the medians hardly move: the gain is on single held notes (the booming keys and the mezzo's flat top
ones), and the songs' note levels still carry the stale tables.

## 5. Open

- The table holds the baritone and the mezzo with the throat on (candidate A's knobs). Another voice, the plain
  throat, or other knob values: no aims (the log says so) until `-singer-formants` is run for them.
- The practice sings notes of 0.95 s and reads their middle. A short note's mouth is less open; the small steps
  follow the singer's own opening, the outright shapes do not.
- R2 is measured and written but no rule uses it (the tenor's top, the soprano's R2:2 f0): no tenor is practised.
- After a candidate is kept: `-singer-formants`, then `-singer-dynamics`, `-singer-vowels`, `-singer-intonation`
  again, in that order, with the aims on; the level tables are the larger part of the scales' unevenness now.
- The mezzo's "u" above D5 and the baritone's "u" are the least improved.
