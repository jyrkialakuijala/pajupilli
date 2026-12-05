# The charrasca and the triangle

When a Latin piece types a steady triangle, pajupilli plays it on a charrasca, a metal scraper, tuned to the key. This
note says why, when, how, and what the owner said of it; the numbers behind the sound are in
`research/scrapers_friction.md` 6, the triangle as an instrument in `research/triangle_cowbell.md` 1.

State: 2026-12-01. Built and on by default; its tests (2026-12-05) are in `tools/test.py scrapers`: the strokes' energies and lengths against the recordings, the ring's 3.1 kHz pair, louder with velocity, fuzz and cost (its touch, ~17 dB from 16 to 127, is narrower than the other scrapers' ~30: weaknesses.md 2.10).
Marks: **[owner]** the owner's words or ear, **[M]** measured here, **[design]** our choice.

## 1. Why a triangle becomes a scraper

- **[owner, 2026-11-30]** "I'm thinking we need the Charrasca-Porro, in a Mexican music it would replace a 'triangle'";
  "I consider someone used triangle in midi, because there is no scraper". First "perhaps we will use both in parallel to
  be safe", then "the triangle could be removed when charrasca is playing".
- General MIDI has a scraper, the gourd guiro (73, 74), but no metal one. So the reading is a guess about the file's
  author, not a fact: *The Peanut Vendor*, the test piece, has a guiro of its own (from beat 344, long after its triangle
  ends at 238), and still typed a triangle.
- The piece is Cuban, so the rule says Latin, not Mexican. "Porro" is the Colombian rhythm; we found no instrument called
  "Charrasca-Porro".

## 2. When (src/midifile.cc)

All of these, else the triangle plays as written:

1. **A Latin piece:** a word in the file's name or texts beginning cumbia, porro, vallenato, manisero, peanut vendor,
   mariachi, ranchera, sonidera, tejano, norteno, merengue, mexican or mexico; or all six of bongo/conga, timbale, clave,
   guiro, cowbell and maracas/cabasa, 16 notes or more each.
2. **A triangle that keeps a pattern:** 32 strokes or more, and two or more in 70 % of the bars it plays in.
3. **Not in a bar with the file's own guiro:** there the triangle stays and the charrasca is silent.

By the six kinds alone, of 5992 files: *The Peanut Vendor*, a drum demo and two Black MIDIs **[M]**; matches by name were
not counted.

## 3. How it plays

- **The cycle [owner]:** "one time longer up, two times down, 3rd down is with winding down energy, but still short, then
  repeat". Nothing in the sound says up or down; which recorded stroke is which is our reading of its length and place.
- **From the triangle's notes:** *The Peanut Vendor*'s triangle already runs in threes, open-mute-mute and then mostly
  open-open-mute, at 181 ms a stroke (the recordings: 176). Dynamic programming finds the cycle's place at each stroke:
  an open stroke most likely the up, a muted one the winding down, a missing stroke allowed for, a slip costing 1.2.
- **The long stroke:** a stroke followed by a wait of 1.5 to 3.5 usual strokes (0.26 to 0.8 s). Gaps are counted in the
  score's quarters, so a ritardando does not make strokes long.
- **Loudness [design]:** a muted triangle stroke is a soft note, a scrape is not: each is raised half way to the loudest
  within three strokes.
- In *The Peanut Vendor*: 453 scrapes, 147 winding down, 23 long; the drums 0.1 dB louder than with the triangle **[M]**.

## 4. The sound (src/scrapers.cc, src/charrasca_modes.inc)

Fitted to the owner's two recordings (`~/Music/charrasca.wav`, `~/Music/charrasca2.wav`, "how it should sound"), one
instrument; the voice after the strokes is left out.

- **52 modes** of the sheet, 0.7 to 17 kHz, their pitch, decay (about 0.25 to 0.4 s, up to 0.9 s at the bottom) and gain
  measured, driven by the change of the force on the notches.
- **The notches** 1.5 mm apart and 0.3 mm deep, a fork of three wires, each climbing and dropping by itself **[design]**.
- **A stroke begins with a blow** and then falls off. The blow's strength is fitted: the landing speed it implies is far
  beyond a bare wire's and stands in for the fork and the hand behind it.

| Key (`-inst charrasca`) | Stroke | Energy to the up, recorded / model | 90 % of it in, recorded / model |
|---|---|---|---|
| 76 | long | +6.1 / +6.7 dB | 204 / 211 ms |
| 74 | up | 0 | 64 / 66 ms |
| 73 | down | -1.9 / -1.6 dB | 45 / 55 ms |
| 75 | down, winding down | -0.4 / -0.4 dB | 60 / 62 ms |

Bands within about 1 dB of the recordings, but 2 to 2.8 kHz (2.7 low) and over 14 kHz (1.3 low) **[M]**. The winding down
is in time, not energy: the wires land one after another and the stroke slows.

**Against the triangle [M, an earlier charrasca, before the fit]:** the drums' 8 to 16 kHz fell 8 dB when the triangle
went. The triangle rings for seconds, the charrasca a third of a second.

## 5. The ring, tuned to the key

**[owner]** "would it make sense to move it up or down a few semitones to match ... the key"; "I'm thinking about the
ring, let's try tuning it"; "I like tuned".

### 5.1 What there is to tune [M]

- In a stroke's first 60 ms no mode has over 7 % of the energy. At 60 to 160 ms the pair at 3094 and 3124 Hz (a G7 16
  cents flat in their middle, 3108 Hz) has 47 %.
- With it: 4490 Hz, 637 cents above (a wide tritone), and 874 and 1789 Hz, 204 and 244 cents above.
- The pair is 17 cents apart: no tuning is finer than that. 17/12 and the tempered tritone (3 cents) sound the same; 7/5
  is one whole pair lower.

### 5.2 What the owner heard

In C major and C minor, piano chords with the charrasca alone, and *The Peanut Vendor* (C major).

| Degree | Cents | Major | Minor |
|---|---|---|---|
| sixth | 900 | "the best", "more jazzy neutral" | rendered; "good" (key not named) |
| major 7 | 1100 | second | not rendered |
| minor 7 | 1000 | "all were good", ranked last; later "earlier was good" (key not named) | rendered; see left |
| fourth | 500 | third; later "also ok" (key not named) | rendered; see left |
| ninth | 200 | fourth | not rendered |
| tritone | 600 | "a bit of funky sound of anticipation", among the good ones | rendered, not ranked |
| 17/12 | 603 | guessed right for major; not ranked | rendered, not ranked |
| 7/5 | 583 | "sadder in an interesting way" | "great!", "more locked in ... planned and clean, leaves more room for other nuances" |
| 9/5 | 1018 | "sadder in an interesting way" | among "the most interesting" |
| 11/5 | 165 | not | "we can use 11/5, too in minor"; "ok" (F minor) |
| 13/5, 17/5 | 454, 919 | not | heard, not picked |
| 6/5, 8/5 | 316, 814 | heard, not picked | heard, not picked |
| fifth, root | 702, 0 | rendered, not ranked | not rendered |

12/5 and 14/5 are octaves of 6/5 and 7/5: a true octave would be a tube half the size. Not tried: the major third.

Our own prediction, that the degrees whose tones lie in the key would win (the fourth first), was wrong in major: the ear
put the sixth and the major seventh over it. For 7/5 in minor we have an explanation after the fact: its wide tritone falls
20 cents from the root and its other tones round the minor sixth.

### 5.3 The rule (src/midifile.cc)

- **The key** is the one the notes fit, not the file's signature (correlation 0.75 or more, 0.08 before the next key; else
  not tuned). *The Peanut Vendor* is signed F and its notes are C (0.94).
- **One shift a piece,** all modes together, as a tube of another size, with the degree of the least change of size, each
  degree's handicap in semitones added:

| | Degrees (handicap in semitones) |
|---|---|
| major | sixth (0), major 7 and minor 7 (0.5), fourth (1), 17/12 (1.5), ninth (2) |
| minor | 7/5 (0), 9/5 (0.75), sixth and 11/5 (1.5) |

  The order is the owner's; the sizes of the handicaps, the tritone's place and the sixth in minor are ours **[design]**.

| Key | C | C# | D | Eb | E | F | F# | G | Ab | A | Bb | B |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| major | 6 | 17/12 | 4 | 4 | 9 | 9 | maj7 | maj7 | maj7 | min7 | 6 | 6 |
| semitones | +2.16 | +0.19 | +0.16 | +1.16 | -0.84 | +0.16 | -1.84 | -0.84 | +0.16 | +0.16 | +0.16 | +1.16 |
| minor | 7/5 | 7/5 | 7/5 | 7/5 | 11/5 | 11/5 | 11/5 | 9/5 | 9/5 | 9/5 | 6 | 7/5 |
| semitones | -1.02 | -0.02 | +0.98 | +1.98 | -1.19 | -0.19 | +0.81 | -1.67 | -0.67 | +0.33 | +0.16 | -2.02 |

  (Checked by running the test pieces in all 24 keys.) Before 11/5, minor had a gap of 765 cents, from 9/5 up to the next
  octave's 7/5, and F minor a shift of +3.98; now the widest is 417 and the largest shift 2.02.

## 6. Knobs

| Knob | Default | |
|---|---|---|
| `PJ_CHARRASCA` | 1 | 0: the triangle as written; 2: both in parallel |
| `PJ_CHARRASCA_TUNE` | 1 | 0: the ring as recorded |
| `PJ_CHARRASCA_DEGREE` | off | semitones over the tonic, fractions too (7/5: 5.825, 9/5: 10.176), any distance |
| `PJ_CHARRASCA_SEMIS` | off | the shift by hand, in semitones, over the rule |
| `PJ_CHARRASCA_OUT`, `_SHEET`, `_Q` | 0.0021, 4, 1 | level, how the force's change drives the modes, their Q |

The tuning acts when a MIDI file plays; `-inst charrasca` alone sounds as recorded.

## 7. Open

- **A sad major piece:** 7/5 or 9/5 there, as a mood; offered, not answered. By nearness alone a cheerful cumbia would
  turn sad for its key, so it needs a rule (the tempo, the borrowed b3, b6, b7).
- **Not heard:** 9/5 and the sixth in the minor keys that use them by default; a real minor piece; the minor seventh, the
  fourth, 17/12 and the ninth in the other major keys that use them.
- **No tests** for the charrasca, its cycle or its tuning.
- The triangle itself is as it was (`research/triangle_cowbell.md`): not retuned, and it still plays wherever section 2
  says no.
