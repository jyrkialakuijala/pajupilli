# The snare and the toms gated

Status: 2026-11-28. Built, off by default (`PJ_SNARE_GATE`, `PJ_TOM_GATE`), not yet judged by ear.
Code: `src/snaregate.{h,cc}` (the rules, the settings), `src/room.{h,cc}` (`Room::setGate`), a few lines
in `src/ensemble.cc`, the piece read in `src/midifile.cc` after `planKit`.

## 1. Which of the owner's reasons apply here

Gates on recorded kits do four things. Each drum here is its own model in its own copy of the
room, so:

| Reason | Here |
|---|---|
| Hi-hat and kick bleed out of the snare's microphone | does not apply: nothing leaks |
| The bleed pumping the snare's compressor or boosted highs | does not apply |
| A long ringing snare shortened | hardly: dry, the stick snare is 25 dB down in 50–150 ms and 50 dB in 150–240 ms (against its first 50 ms) |
| The room: the snare's tail short, or a gated reverb | applies: nearly all of the tail (from 100 ms on) is the room's |
| Toms ringing on sympathetically between fills | does not apply: a tom struck by nothing is silent |
| Toms' own tails | a little: the two 16" drums; the racks are already short |
| Ghost notes, rolls, brushes chopped | the risk stays, but only in the room: a stroke that does not open it keeps its direct sound and loses some of its room |

So the gate is put where there is something to gate:

- **The snare:** the direct sound and the first reflections are left alone. An expander on the
  room's late field: the owner's "leave the direct snare, gate only what feeds the reverb" and "an
  expander with a 6–12 dB range" together.
- **The toms:** the close sound (the direct sound and the first reflections; the sides with them)
  is gated and the room's late field carries the natural decay, untouched.

## 2. The gate

- **Key:** the dry sound at 1 m, band-passed (12 dB an octave in all: 6 each side); snare 140–600 Hz; toms by the drum, 100–350 Hz (10")
  to 60–200 Hz (16"), the low 16" from 50 (it is tuned to A1 in the studio kit).
- **Lookahead:** none is added. The stroke reaches the microphones about 9 ms after the key (3 m, calculated), so the
  0.5 ms opening is over before the stick's click arrives (measured: the first 50 ms are unchanged).
- **Opens** on a stroke within 20 dB of the drum's loudest lately (6 s memory); the closing threshold is 4
  dB lower. Toms also count as over 10 dB under the stroke's own peak (hysteresis per stroke, so a soft
  fill after a loud one is not cut).
- **Snare:** hold 60 ms (`PJ_SNARE_GATE_HOLD`), release 180 ms exponential, hold + release under an eighth note
  of the tempo map (at 134 a minute 60 + 159); range 8 dB (`_RANGE`). A soft ghost that
  does not open it has its room tucked 8 dB back.
- **Toms:** hold / release 60/220 (10"), 70/260 (12"), 80/300 (13"), 90/400 (14"), 110/500 (16"), 130/600 ms (low 16");
  a third longer in a ballad or under 80 a minute, within the owner's 100/400 and 150/800. Range 25 dB.
- **A gated reverb proper** (a knob, not chosen by the rule): `PJ_SNARE_GATE_BODY=6 PJ_SNARE_GATE_RANGE=40
  PJ_SNARE_GATE_HOLD=0.12`: the late field 6 dB up while open, then gone. It makes the snare louder.

Why the drum-synth "gated" room (3000 m³, 4 s) is not used: it would move an acoustic snare out of the band's
room and out of balance (the room's own levels differ); the late field of the band's hall, cut, is
enough (1.8 s decays only 8 dB in 250 ms).

## 3. Measured (kit-only files, 110 velocity, the hall)

Mean level over strokes, dB (dry: no room; the two tables are separate files):

| Snare, ms after the stroke | 0–50 | 50–150 | 150–250 | 250–400 | 400–600 |
|---|---|---|---|---|---|
| open | −17.2 | −22.9 | −26.7 | −31.2 | −37.2 |
| gated, default (8 dB) | −17.2 | −23.4 | −31.9 | −38.7 | −45.2 |
| body 6, range 40, hold 150 ms | −16.0 | −17.5 | −22.6 | −48.7 | −76.6 |

| Tom, ms | | 0–50 | 50–150 | 150–250 | 250–400 | 400–600 | 600–1000 |
|---|---|---|---|---|---|---|---|
| low 16" | dry | −18.1 | −20.5 | −24.4 | −29.0 | −35.2 | −44.9 |
| | open | −20.5 | −23.7 | −21.9 | −28.3 | −27.2 | −36.3 |
| | gated 25 dB | −20.5 | −23.7 | −21.9 | −28.3 | −27.9 | −38.5 |
| 14" | open / gated | −24.2 / −24.2 | −27.9 / −27.9 | −26.8 / −26.8 | −35.2 / −35.5 | −39.0 / −39.3 | −48.4 / −48.3 |
| 12" | open / gated | −21.8 / −21.8 | −25.4 / −25.4 | −30.9 / −31.2 | −34.2 / −35.0 | −38.6 / −39.0 | −49.7 / −49.7 |

**The toms' gate does almost nothing** with the owner's settings: at most 2.2 dB on the low 16" and
under 1 dB on the racks, because the models are already short and the room (left alone on purpose)
carries the tail. A 12 dB range gives nearly the same. That is the honest answer to the caution:
it does not ruin a tail, but there is not much for it to do. A deeper effect would mean gating the
toms' room too, which the owner did not ask for.

CPU: no measurable difference (a 60 s kit-only file, 20.3–21.7 s of CPU both ways).

## 4. The rules

Snare (`planDrumGates`, `src/snaregate.cc`): not jazz, not an orchestra, sticks, no held rolls, few cross-sticks, 4/4
or 2/4; a rock or synth-pop band (overdriven or distorted guitars a tenth of the notes, or synths a
quarter at 105–170 a minute), no slap bass, clavinet, horns, electric-piano or acoustic-guitar band; a
backbeat found in 70 % of 16-quarter windows whatever the bar lines, half the strokes on it, median
velocity 90 or over (after the player's own scaling of hot files to a median of 96), even; few
quiet strokes, few drags. Toms: apart from the snare's, an amplified band, not jazz / classical / brushes
/ drums alone, at least 8 strokes, loud, not a groove on them.

Verdicts (`research/gm_compare/work/gsnare/scan179.txt`, `scanmore.txt`; 179 files: 110 at random, the rest picked by
jazz, rock and pop names; then 1157 random):

| | with a stick snare (verdict printed) | snare gated | toms gated |
|---|---|---|---|
| 179 | 136 | 10 | 30 |
| 1157 | 816 | 42 | 175 |

- Gated snares include *Money for Nothing*, *Beat It*, *A Kind of Magic*, *Big in Japan*, *Poison*, *Don't You Forget
  About Me*, *It's a Sin*, *Sweet Dreams*, *Eye of the Tiger*, a Europe file: where it fits.
- **False positives** by my reading of the titles, about 8 of the 42: the 1960s Beatles files that
  match as hard rock or as synth-pop (*The Word*, *I Want to Hold Your Hand*, *Sgt Pepper*), Garth Brooks, a Led
  Zeppelin (*When the Levee Breaks*: the open room is the point). Of the 10, *Doctor Robert* and *Everybody's Got Something
  to Hide* (Beatles). A file does not say its year.
- **False negatives:** the director calls rock or pop jazz in many files (*Can't Stop This Thing We Started*,
  *Billie Jean*, *Back in the USSR*); jazz always wins. Conservative, by design.
- No file the director calls jazz is gated.
- Toms gate often (30 of 104 files with toms and a verdict; some country, folk-rock and Beatles among them).

**Default 0** for both: the verdict finds the repertoire, with one in five of its gated files doubtful;
whether the sound is better needs an ear, and the toms' change is too small to matter.

Not matched: the same bytes as before (five files compared over 25 s with both rules on, and the
kit-only ones; one of those five, `BEATLES/LOVELY~1.MID`, differs between two runs of the *old* binary too, so
it cannot be compared).

## The owner's choice (2026-11-29)

"new2big is nice 1980s sound!": the gated reverb (`PJ_SNARE_GATE_BODY` 6, `_RANGE` 40, `_HOLD` 0.12) is the default by
the rule, with synths at least 13 % of the notes as the mark of the era (without it the rule took 1960s and 70s rock).
"Let's keep the other as an option for other eras of music": the 8 dB expander, `PJ_SNARE_GATE_OTHER=1` where the
rule holds without the synths, 2 everywhere it holds. The sections above call the expander the default: no longer. The
toms' gate stays off. Synths cannot tell a decade: an 80s-styled arrangement of an older song passes.

## The toms close-miked (2026-11-29)

The owner: "gated toms are too reverberant and possibly too dark spectrally". What was heard was not gated: the toms were open
in the hall (PJ_TOM_GATE 0). Measured on the six drums alone (velocity 110): the hall added 2 to 19 dB to the energy after 150 ms against dry, and
1-3 kHz was 12-22 dB under FluidR3's toms, 3-8 kHz 12-18 dB. Where the toms' rule holds: the microphones at 7 cm, the stick's
click x3, a 12 dB bell at 2.6 kHz (Q 0.55), the late field -9 dB and 14 dB further down after the stroke; each drum's
loudness kept within 0.7 dB. The toms without the rule (jazz, brushes, soft, a tom groove) are unchanged. `PJ_TOM_CLOSE`.
The owner, between that and a brighter one (click x5, 15 dB, gain 0.45): "70 % new and 30 % new2 would be ideal": click x3.7, 13 dB, gain 0.47 (the
amplitudes' mix), the default.
