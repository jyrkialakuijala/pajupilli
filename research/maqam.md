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

**A file that bends its own quarter tones.** A key held three quarters of its time by one steady bend of 35-65 c is
that key's pitch: it goes into the table, for every instrument, and the wheel lets go of it. The tonic and
the name (bayati, rast) from where the neutral tones fall and what the bass rests and ends on; the other keys
pure fifths from the tonic. [M] Khallina: bayati on G, the A -54 c (the
file's); five such files in the Arabic folders. Keys bent only part of the time stay on the wheel.

**Any other Arabic piece** (the owner, 2026-11-29: this tuning for all Arabic music): pure fifths alone, where no
maqam was made out, chords move or quarter tones stay on the wheel; the chain broken at the fifth the piece uses least, its
middle by use at 0 (no slides there). All 28 recognised files are tuned now; `-maqam off`: equal temperament.

**The blown instruments are not learned anew**: calibration, slurs and ear stay equal temperament's and the tube's
length does the whole tuning (`Voice`: the model run up to 3.5 % slower or faster, 8 ms between notes); the bagpipes (drones) are
calibrated to the table as before. [M] hijaz on A against off: clarinet, oboe, flute, trumpet, trombone, tenor sax, horn
within 1-2 c of the table (the shakuhachi's and recorder's own wander aside). Khallina's clarinet A -54 c (-3 on the
wheel before); its guitar within 4 c of the table. 
**A reed's note in tune from its start** (2026-11-29; `Calibration::off`, `ReedPlayer::pitchTrim`, `PJ_REED_LENGTH` 1, 0 off; in a maqam
only). Where the ear's trim could not be taken into the lips (the attack would not hold), the note began off
and was pulled in over 0.2 s. Each reed note's error by itself is measured at five dynamics when it is calibrated, and what the
ear's trim is worth; the tube's length takes it off at once, then (0.15 s, slower than a vibrato) what the ear
still hears. The reed itself is untouched. [M] Khallina, cents, before -> now (target; guitar): clarinet D -13 -> +4 (+2;
+4), G +1 -> +2 (0; 0), C +4 -> -1 (-2; 0), Bb -6 -> -6 (-6; -4), Eb -6 -> -7 (-8; -6), A -54 -> -53 (-54); oboe Eb +22 -> -4
(-8; -6), D +1 -> +2, G +2 -> +1.

**The small hall** (the owner, 2026-11-30; `PJ_MAQAM_ROOM` 1, 0: the hall, or pop's studio): a piece tuned to a maqam
plays in `smallhall`, 600 m3, RT60 0.95 s, the microphones 2 m away: the geometric middle of the studio and the hall.
12.4 x 10.2 x 4.8 m, about a Cairo house's reception hall, a takht's place [judgement, not measured there]. A bazaar's
own sound (a street, open or vaulted) is not modelled. A timpani's or an organ's room goes before it. [M] The room against the direct sound, the player in the middle: +2.7 dB, the hall
+1.6; the same at 2 m to the side: +3.0 in both.

**The vibrato an ornament** (the owner's notes, 2026-11-29; `PJ_MAQAM_VIB` 1, 0 as everywhere else): in a Middle
Eastern piece a wind, a bowed string or a choir has it at a phrase's end, on a peak, on the longest note of three seconds
and where a slide settles; a quarter wider and 12 % slower, from a third of the note on, half as wide on a neutral
degree; the other notes plain (a very long one a trace). [E]

## The iqa'

Cycles: maqsum D T - T D - T -, baladi D D - T D - T -, saidi D T - D D - T -, malfuf D - - T - - T -,
ayyub D - - T D - T -, masmudi kabir, chiftetelli, samai thaqil (10/8), karsilama and aqsaq (9/8), dawr
hindi D - - T - D - (and filled, D T T D - T -) and nawakht D - T D - T - (7/8). The first three were confirmed in notations found on the web [T]; the rest from general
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

## The two closing dums (the owner's notes, 2026-11-29)

A cycle is circular: its end launches the next first beat. Where it ends with two dums:

| | The first | The second |
|---|---|---|
| loudness | 85-100 %: the anchor, heavy and relaxed | 65-80 %: the pickup; both full would be blocky, militaristic |
| time | on the beat or a few ms behind | 5-15 ms early, by the tempo |
| tone | open, ringing | tighter: the fingers stay on the skin, the pitch bends up a little, room for the first beat |
| at a stop (the end, a *waqfa*) | 100 % | 100 %, choked |

[B] `src/midifile.cc` (`PJ_IQA_PICKUP` 0.78, `PJ_IQA_PUSH` 1): two low strokes a quarter or less apart, no third beside them, the next low stroke the cycle's first. The second x 0.78, 2 % of a quarter
early (5 .. 15 ms), the first 3 ms behind; a hand drum's second held tighter (`HandDrumPlayer::tightNext`), choked at a stop (nothing for a bar). A part with velocities of its own has 40 % of the loudness, one off the grid its
own times. Double dums inside a cycle (baladi's opening, saidi's middle) are left as they were. The riqq has it in its rows ('d').
The kick, the surdo and the toms get the loudness and the time, not the tone. No measured source: the numbers are the notes'.

## The riqq

The owner's notes (2026-11-29, three texts): the strokes, the cycles' riqq parts, the three ways of holding
it, ghosts, rolls, micro-timing; 7/8 and 9/8; the tak-ka mechanics. Built from them (`src/iqa.*` the rows,
`src/tambplan.cc` the player, `src/shaker.cc` the instrument, `TambGesture::kDum` ...); the numbers are [E].

- **The instrument**, in a Middle Eastern piece only (`PJ_RIQQ` 1; 2 always, 0 never: the tambourine): five
  double rows of brass, ten pairs (shop pages: five pairs or five double rows, 8.5 in; heavier than a
  tambourine's), the modes at 0.78 of the tambourine's, ringing 1.3 times as long; the skin's first mode 240 Hz,
  T60 0.28 s (`PJ_RIQQ_HZ`, `_T60`; no measured riqq found). `PJ_RIQQ_TRIM` -2 dB.
- **Strokes:** dum (D; d lighter), tek (T; X opened, t light), ka (k), a shake (s; S a snap of the wrist), the rash
  (r). Each cycle has a row of them on its half slots (`kCycles`). The strong ones 86-100 % of the strong velocity,
  ka 42 %, shake 45 %; a file's own velocities are kept, its ghosts at most 55 %.
- **Weaving:** the file's notes take the row's stroke at their place; the row's ghosts and shakes the file did not
  write are added where the riqq plays (`PJ_RIQQ_FILL` 1, 0 none), never a dum or tek. Left out: the
  shakes under a busy tune; what the hi-hat and shakers already fill. Without a cycle: the file's velocities and the other
  drums decide, nothing is added. A piece without a tambourine part gets no riqq.
- **Held** open; soft (fingers on the jingles, their ring 0.12 s, `PJ_RIQQ_SOFT`) where more than 5.8 strokes
  a second, until under 5.0, in nawakht always; the jingles alone in phrases where the band has under
  half its usual notes and is no louder. Chosen per phrase of about four bars.
- **The rash:** four fingers in turn, 16-20 a second, swelling into every other phrase's downbeat (aqsaq: its 8 and
  9), out of a long held note, and samai thaqil's 9 and 10, whispered. No stroke ends it: the next downbeat does.
- **Timing:** a ka or shake into a tek 5 % of a slot early, into a dum 3.5 %, a light dum 4 %; aqsaq's 8 and 9
  6 % late; the dums and teks on the grid. The hand drums' too (by the same knob as the lean, `PJ_IQA_LEAN`).
- **Speed:** strokes under 0.14 s apart alternate hands and lose speed (60 % at 0.07 s: the fingers within a
  centimetre). 9/8 with an eighth under 0.26 s: every sixteenth played.

Where the texts differ from the standard notations: samai thaqil was given with twelve signs for ten eighths: kept as
D - - T - D D T - -; maqsum, baladi and saidi were written with nine or ten signs for eight: kept as above; both
dawr hindi rows are recognised.

[M] Maqsum alone, dry: the dum -1 dB (its low band -2, above 2.5 kHz -12), the tek 0 (its low band -18), the ghosts
and shakes -9 to -14 dB. Songs not Middle Eastern: the drums of three, two with tambourines bit-identical to before. 5655 files: the same 28
called Middle Eastern.
