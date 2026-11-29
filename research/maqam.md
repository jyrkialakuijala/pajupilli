# The maqam, the iqa' and the zahfa

What the director does with Arabic and Middle Eastern music (`src/maqam.*`, `src/iqa.*`,
`src/zahfa.*`; 2026-11-29). Where a number comes from: [T] theory (interval books, notations),
[E] chosen by ear or judgement, to be corrected by listening, [M] measured in our output.

## The tuning

A table of cents for the twelve keys, the tonic at its equal-tempered pitch, the frame Pythagorean
(fifths 702, fourths 498 c) [T]. The maqam's own degrees, cents over the tonic:

| maqam | degrees | source |
|---|---|---|
| hijaz | 2nd 120, 3rd 380 | Arel-Ezgi has 113 and 385 [T]; the narrower step is [E] |
| hijazkar | and 6th 822, 7th 1082 | the same tetrachord on the fifth [E] |
| nikriz | 3rd 324, 4th 584 | a hijaz on the second degree [E] |
| saba | 2nd 148, 3rd 294, low 4th 405 | [E] |
| bayati | 2nd 148 | a little under the neutral 150 [E] |
| rast | 3rd 355, 7th 1057 | [E] |
| kurd, nahawand | the frame; nahawand's 6th 815, 7th 1085 | [E] |

No source read gave measured cents for these degrees in recordings: a web search found only theory
and two papers without the figures; three PDFs (Bozkurt's histogram paper, Abu Shumays 2009, the Yarman file, a proceedings volume) do not state them. Abu Shumays's point is that a maqam's
intonation is learned as a whole scale in its tradition, not as fixed numbers.

A file typed on a keyboard has no neutral degrees. Bayati or rast is read only where the typist
wavered between the two keys about a degree; otherwise kurd or nahawand. [E]

[M] `hijaz:9` against `off`, each key's pitch (c): the target A 0, Bb +20, C# -20, D -2, E +2, F -8,
G -4. The grand, electric piano, music box, dulcimer, nylon guitar, harp, sitar, organ, tonewheel,
square lead, pad, harmonium, shakuhachi, clarinet, oboe, flute, tenor sax, double bass and trumpet
within about 3 c (the trumpet's F and G 4 c beyond). Not settled by this measure: the violin, choir, strings, pizzicato and bandoneon (vibrato, several
reeds or players; the error in the measure is 5-20 c).

## The iqa'

Cycles: maqsum D T - T D - T -, baladi D D - T D - T -, saidi D T - D D - T -, malfuf D - - T - - T -,
ayyub D - - T D - T -, masmudi kabir, chiftetelli, samai thaqil (10/8), karsilama and aqsaq (9/8), dawr
hindi (7/8). The first three were confirmed in notations found on the web [T]; the rest from general
knowledge, not checked against a source. Malfuf's 3-3-2 is also half the world's, so it is no evidence
of where a piece comes from.

[M] Maqsum typed flat on congas: dums 0 dB at 220 Hz (spectral centroid), teks -4 dB at ~440 Hz, between
them -10 to -12 dB; with `PJ_DIRECTOR_IQA=0` every stroke within 5 dB at 250-320 Hz.

## The zahfa

The owner's notes (2026-11-29): slides within the jins, downward more than up, into the tonic at
cadences; delayed arrival going up; the ta'wir (20-50 c and back); the hazzah on arrival. How often each
comes (`src/zahfa.cc`) is [E]. Measured reach of the pitch wheel (c each way at full turn): violin
(stopped notes), cello, fretless, choir, leads and pads ±200; fiddle and koto ±100; sitar up 500 only;
steel guitar up 200; winds 2-40, so they slide by half-holing (the glide articulation) instead.
