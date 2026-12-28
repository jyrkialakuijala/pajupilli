# The violin and the fiddle: a proposal

The owner, 2026-12-02: "figure out how to improve the violin and fiddle, write a proposal, perhaps focus on the
bowing and the touch of the bow on the string, the qualities of the bow, possibly some on the resonance box, and
sound post".

This began as a proposal (2026-12-02). Built since: Steps 1 and 2, the bow's place and hair, and on 2026-12-03 the
rest of the viola's fixes (below: "Done (2026-12-03)"). It rests on reading the code (`src/bass.h/.cc`, `src/bassinst.cc`,
`src/bassbody.*`, `src/bodymodes.*`, `src/modalinst.cc`), the notes (`Viola.md`, `research/viola.md`,
`research/kalimba_fiddle.md`, `ResonanceBody.md`) and a few measurements made for it (marked *measured*). The
bowed family stays one parameterized family (string, bridge, body, bow player shared; per-instrument tables), as
planned since 2026-11-18. The fiddle joins it.

## 1. Where they are today

**The violin** (`-inst violin`, GM 40) is the viola's construction at its size: four strings of 64 modes in two
directions each, a friction law at the hair solved each sample with its hysteresis (Friedlander), a bridge that
rocks on two feet, a tailpiece, and a body grid with a real sound post and bass bar, run as about 200 modes. That
is a good base. But:

- **The viola's three fixes never reached it** (`Viola.md` findings 1, 2, 5-6; `kViolinSpec` keeps the defaults).
  *Built: Step 1 (2026-12-02) and the f-holes, the post and the bow-evening table (2026-12-03), below.*
  - The strings are stepped once a sample (`oversample` 1). The viola needed 2: at one step its notes were 6-9
    cents sharp and their overtones up to 10 dB off.
  - Louder is not brighter (`bowBright` 0). *Measured*, a bowed A4, velocity 40 against 110:

    | | Level | Centroid | Above 4 kHz |
    |---|---|---|---|
    | Violin | +15.9 dB | 1953 → 1522 Hz | −19.4 → −23.0 dB |
    | Viola (has the fix) | +13.4 dB | 748 → 626 Hz | −47.9 → −31.7 dB |
    | Fiddle | +11.0 dB | 2549 → 2403 Hz | −13.8 → −16.3 dB |

    The violin and the fiddle get *darker* as they get louder, the opposite of a real bow. A hard stroke sharpens
    the Helmholtz corner, and its upper partials grow.
  - A solo violin has no upper resonance bank (`bankGain` 0). Its body has too few masses above 1 kHz, so between
    1 and 10 kHz it is smooth where real violins are dense with peaks.
- **The body's B1− is 60-110 Hz low**: 369 Hz against 430-480 in the literature. Its "CBR" at 354 Hz is mostly
  air, while the real CBR is a weakly radiating wood mode. A0 is right (268 Hz). B1+ is right (549/553 Hz, rocking
  the bridge).
- **The sound post may pin the treble foot.** It stands 0.0135 of a node behind the foot, essentially under it.
  On the viola the same placement made the A string weak, and the post was moved back to 17 mm (finding 11). The
  violin has not had that check. *Checked and moved, 2026-12-03 (below): on the violin it matters less.*
- **The strings are too supple.** Their inharmonicity B is 3-10 times below measured violin strings (Percival
  2013: G 1.9-3.7e-4 against our 6e-5). Their `loss0` is 4.5 times the cello's, a stand-in for what the bridge
  should pass into the body between its modes.
- **The body's damping law** gives Q ~30 at 345 Hz, 13 at 2 kHz and 5 at 5 kHz. Real wood keeps roughly the same
  loss factor, so the upper body rings too little.
- **In tune** (*measured*, `-note`, 2 s): G3 −4, D4 −4, A4 −6, E5 −7, E6 +2 cents; clarity 0.95-1.00. The flat
  lean, against the viola's +1 to +4, fits the one-step stepping above.

**The fiddle** (`-inst fiddle`, GM 110) is a different, much older model: STK's bowed waveguide (two delay lines
and a fixed friction table), linear interpolation, no inharmonicity, a one-pole bridge, into 9 body modes. It
plays one string at a time (bowing one lifts the others), changes direction on every note, has no slurs, no
double stops, no drones and no slides between notes. Its vibrato is a fixed 5.5 Hz. Volume lines treat its level
as a gain. *Measured*: in tune within 6 cents from G3 to E5, but **E6 (MIDI 88) sounds +696 cents, a fifth
sharp**, in a range it claims to 96. `research/kalimba_fiddle.md` (B6) already proposed building it on the
violin's string instead. That was never done.

## Done (2026-12-02): Steps 1 and 2, not yet heard

- **Step 1** (`kViolinSpec`: `PJ_VIOLIN_OS` 2, `PJ_VIOLIN_BRIGHT` 0.75, `PJ_VIOLIN_BANK` 14; a solo violin's
  bank a violin's, 1.1 .. 10 kHz, 95 Hz apart). In tune: G3 .. E6 −4..−7 cents → 0..+1. A4 v40 against v110, the
  band 4.8 .. 9.6 kHz: 15 dB → 22.5 dB apart (louder is brighter); the pp darker above 4.8 kHz (−9 dB), its 2.4 ..
  4.8 kHz band +8.5 dB (the bank). 2.6 dB louder at default dynamics: its level trim −4.7 → −7.3 dB. Cost
  ~1.5 µs a sample.
- **Step 2** (`kFiddleSpec`, `-inst fiddle`): the violin with steel-core strings (54, 58, 64, 76 N), a bridge cut to
  a 48 mm curve (crown 0.23 rad, `PJ_FIDDLE_CROWN`), 8 cents of vibrato (`PJ_FIDDLE_VIB`), no pizzicato. E6 in
  tune (+696 → −1 cents). The violin's velocity, key, GM-level and slur rows (`calibName`) until its own are
  measured; its level trim its own (−8.2 dB: 0.9 dB louder than the violin). STK's waveguide is kept as
  `-inst fiddle-waveguide`, the orchestra hit's violins.
- **The body as heard, a filter on the output**: built and fitted to the recordings (10.0 → 4.2 dB rms), then
  **removed**: it books every difference to the body.
  The owner: "it is important to divide it correctly between bowing friction, string itself, and the resonance
  body". The split below says where each difference belongs.
- **Found**: the open E5 (and F5) read an octave up (`tools/test.py strings`, both instruments). Not from these
  steps: the body answers 17 dB less at 659 Hz than at 1318 Hz, so the second harmonic was already 14 dB over the
  fundamental; the old stepping's stronger 3rd .. 7th harmonics kept the period readable. A body fault, Step 8.

## Done (2026-12-03): the rest of the viola's fixes, heard and approved

The owner, on the listening pairs (scale G3 .. A6, a phrase at p and at f, before against after): "sound tests are
very good" (2026-12-03). Keep them.

Step 1 had brought the viola's first three (two steps a sample, the bow's reach with its force, the upper bank).
The viola had five (`Viola.md`, "Fixed on 2026-11-19"); the other two, and what follows from them, now on the
violin too, each at the violin's own size, as shared mechanisms of the family (`BassSpec`, `BodyData`):

- **The f-holes over three cells** (`BodyData::holeCells` 3, `PJ_VIOLIN_HOLES`): a violin's f-holes are ~72 mm
  long, its grid's cells 22 mm (the viola: 78 over 26). From one cell the slice of air at the bridge rang on the
  holes' plugs at 4.46 and 5.18 kHz, Q 205 and 295 (measured with the air's extra loss off), held down only by
  that loss at 2.2e-6 s. Over three cells both are gone (a Q 65 hump at 3.2 kHz, 30 dB down, is left), and the
  loss goes to the viola's at the violin's size: its Q 46 at 4.9 kHz moved to 5.6 kHz, 0.6e-6 s (`PJ_AIR_HF`).
  A0 269 -> 280 Hz, Q 29 (violins: ~275).
- **The post 0.65 of a node behind the treble foot**, 14.5 mm (`PJ_VIOLIN_POST`; the design's 0.0135, 0.3 mm,
  stood under the foot): the viola's place at the violin's size, the grid scaling with the body. Measured over
  G3 .. C7 without the bow-evening table, at 0.0135 / 0.25 / 0.45 / 0.65 / 0.8 of a node: the keys' spread
  4.4 / 4.2 / 4.0 / 3.9 / 3.9 dB; the open strings G, D, A, E +3.0, +1.2, -3.4, 0.0 at the design's place and
  +2.3, -1.1, -4.4, -1.7 at 0.65; G5 .. C#6 on the E string 2 .. 4 dB up. Unlike the viola's, the violin's
  top string was not weak, and the open A is weak wherever the post stands: 440 Hz lies between the body's
  370 and 534 Hz modes. That is B1- (370 Hz, against 430-480 on violins), not the post: Step 8.
- **The bank's band per instrument** (`BassSpec::bankLo/Hi/Step/Corner`; was an `f0 > 150` test in two places):
  the viola's 900 .. 9000 Hz, one per 80, falling faster from 4.5 kHz; the violin's 1.1 .. 10 kHz, one per 95,
  and its whole shape (its coming in, its 6 dB an octave, its corner) at 1.15 x the viola's frequencies (410 /
  356 mm): corner 5.2 kHz (`PJ_VIOLIN_BANK_CORNER`). Peaks of 3 dB in the body's answer (the top by the bridge
  off): 1-2 / 2-3 / 3-5 / 5-8 / 8-10 kHz: 3 / 1 / 1 / 0 / 0 before the viola's fixes, 3 / 3 / 6 / 4 / 1 now.
- **The bow-evening table measured again** (`tools/bowlevels.py -violin -emit`): each note against its
  neighbours 3.3 dB rms without it, 1.5 with it (largest 3.6 dB).
- **The velocity row its own** (`src/velgain_data.h`, `tools/velcurve.py`'s measure; was the viola's copy): up to
  2.7 dB apart (v 24 .. 40 louder, 120 .. 127 softer). A gain only: the bow's stroke is the file's velocity.
- **A test** (`tools/test.py strings`): louder is brighter, the open E5's 4 .. 8 kHz share at v110 against v40
  more than 8 dB up (now +21; the old violin +0.6, and fails it).
- `PJ_VIOLIN_OLD=1`: the violin as before all of the viola's fixes (one step, fixed reach, no bank, f-holes on one
  cell, the post as designed, its old bow-evening table), for listening side by side. The fiddle shares the
  violin's body, table and velocity row, so it has these too (its trim and velocity unchanged within 0.2 dB).

Measured, before (`PJ_VIOLIN_OLD=1`) and after:

| | Before | After |
|---|---|---|
| In tune, G3 .. A6 by whole steps (ring tuning off) | -9 .. +4 c, mean -3 c; F5 read an octave up | -3 .. +6 c (C#6 -8), mean +0.3 c |
| Open strings G3, D4, A4, E5; E6 | -5, -4, -8, -4; +0 | +0, +2, -1, -1; -1 |
| A4, the share above 4 kHz from v25 to v110 (dry `-seq`) | -21.5 -> -19.6 dB | -46.1 -> -20.3 dB |
| E5 / C6 the same | -5.8 -> -18.9 / -4.5 -> -7.8 dB (darker) | -52.2 -> -20.8 / -46.9 -> -12.8 dB |
| A phrase at p and f (`-play`, dry), the share above 8 kHz | -47.1 -> -47.5 dB | -67.9 -> -39.7 dB |
| Per key (`-note`, K-weighted) spread over G3 .. C7 | 3.4 dB | 2.8 dB |
| Level slope through `-play` (14 keys, v64 / v96) | +0.9 / +1.1 dB an octave | 0.0 / +0.3 dB an octave |
| Body: A0 and the two main wood modes (B1- low, B1+) | 269, 366, 533 Hz | 280, 370, 534 Hz |
| Cost (one note, one thread) | ~0.8 us a sample (4 % of a core) | ~1.2 us (6 %) |

The open E5 and F5, which read an octave up after Step 1 (the body answering 17 dB less at 659 Hz than at its
octave), read in tune now: the f-holes and the post moved that. `research/gm_compare.md`'s "loses 5.2 dB an
octave toward the top" (2026-11-20) no longer holds before or after. The centroid still falls from p to f (A4:
1926 -> 1382 Hz): the band under 2 kHz grows faster than the one above, as on the viola. The level trim stays
(`tools/levels.py`'s measure: 0.1 dB from the 12-02 violin). Viola, cello and double bass render bit for bit as
before.

**The 1.3 .. 1.4 kHz peak eased** (2026-12-28, heard: better after, violin and fiddle). The body answered -4 dB at 659 Hz
and +19 .. +20 dB at 1319 .. 1397 Hz (`-bodyclick` over its `PJ_BODY_OUT`), so the open E's fundamental lay 17 .. 20 dB under
its octave on the fiddle and the tuning check read it an octave up; the string itself slipped once a period (its odd partials
as strong as the even). The modes there (1315, 1331, 1389 Hz) now radiate 6 dB less, a Gaussian of 0.15 octave about 1350 Hz
(`PJ_VIOLIN_EASE`, 0: as designed); what the strings and the bow feel at the feet is the design's. The fiddle's E5 +1205 ->
+1 c. D#5 comes out ~3.5 dB and D#6 ~5.5 dB softer (they stood out), the median key 0.4 dB, made up in the level trims.
F5's octave is still ~16 dB over its fundamental: the hollow at 640 .. 700 Hz is the refit's (Step 8). (`PJ_VIOLIN_BANK=0`
is no test of the bank: it swaps in the cello's kind, 280 Hz .. 4 kHz; 0.0001 silences it.)

**Still open**: B1- at 370 Hz and the weak open A (Step 8, a body refit); the body's 1.3 ..
1.5 kHz peak (D#6 .. F6 still 5 .. 8 dB over the median with the table, which evens only against neighbours);
whether the pp is now too dark above 4 kHz (A4 v25: -46 dB; the recordings' louder frames are not brighter: the
split below) and `bowBright` 0.75 is right for a violin; brightness from f to ff (the reach stops at 0.5 rad a
step, as on the viola).

## The split of the recorded spectra (2026-12-02)

Each frame's harmonic levels (f0 from a harmonic sum; frames with a clear, harmonic spectrum) are explained by
least squares as **body B(f)** (by absolute frequency, sixth octaves) + **source S(n)** (by harmonic number: the
string and the bow at a mean dynamic) + **bow G(n)** (the source's change per 10 dB louder, within a semitone) +
a level per note and dynamic. Gauges: S1 = G1 = 0, B's mean 0 and no tilt in B over 300 Hz .. 5 kHz, so any
common tilt is booked to the source: a tilt between body and source cannot be told apart from playing alone.
The 17 recordings fit within 2.1 dB rms; violin10+17 within 3.3; the model only within 5.9 (its nulls below).

| | Recordings (17) | 10 + 17 | Model violin | Model fiddle |
|---|---|---|---|---|
| S(n) at n = 4 / 6 / 8 / 12 / 16 / 20 | −15 / −22 / −27 / −36 / −43 / −48 | −15 / −21 / −26 / −35 / −40 / −44 | −13 / −13 / −15 / −26 / −26 / −43 | −13 / −13 / −14 / −25 / −25 / −42 |
| B(f) at 720 / 1440 / 2290 Hz | 0 / +1 / +8 | 0 / +4 / +9 | +6 / +18 / +9 | +7 / +19 / +10 |
| B(f) at 7.3 / 9.1 / 11.5 kHz | −4 / −5 / −7 | −5 / −5 / −8 | −8 / −21 / −31 | −9 / −22 / −32 |
| G(n) at n = 4 / 10 / 20 | −3 / −5 / −6 | −2 / −1 / −1 | −1 / +5 / +2 | −1 / +4 / +6 |

- **Source (string and bow)**: the model's harmonics 5 .. 16 are 6 .. 15 dB too strong, and its S(n) falls in
  steps, plateaus at n 4 .. 8 and 12 .. 16 and drops at 10 and 20: the bow's fixed place (β ≈ 0.1: every
  10th harmonic has a node under the hair). Real players' β wanders and the hair is a ribbon (Step 3); their
  S(n) falls smoothly, ~6 dB an octave of n steeper than 1/n. The slope beyond the nulls is the string's
  losses and the corner's rounding (Step 5, string; Step 4, friction).
- **Body**: the model's peak at 1.3 .. 1.5 kHz is ~15 dB too strong (the open E's octave), 720 Hz 6 dB too
  strong, and above 7 kHz it falls away (−21 against −5 at 9 kHz): the upper bank ends at 10 kHz and the grid's
  modes thin out (Step 8).
- **Bow, louder**: within a recording, the louder frames are *not* brighter (−5 dB at n 10 for 10 dB louder
  over all 17; about flat for 10 + 17), while the model's are +4 .. 6 (`bowBright`, Step 1). Weakly identified:
  a recording's soft frames hold onsets and releases, and players get louder with bow speed as much as force.
  To be checked with notes held at known dynamics before `bowBright` is changed.

### The split checked against the model's own source (2026-12-02)

The model's source can be measured alone: the strings' sideways pull on the bridge (`PJ_BASS_SRC=1`). Split
the same way it comes back as measured (the method holds), and it matches the recordings' S(n) within 1 .. 2
dB to n = 6, 4 .. 5 dB bright at n 8 .. 10, close at 12 .. 20, 10 .. 20 dB dark from n 25 up. Split from the
model's *sound*, the same source reads 4 .. 9 dB brighter at n 4 .. 10: that is its body rising with
frequency, booked to the source by the gauge. So:

- **Body** (Step 8): too bright as a whole (it rises, where the recordings' bodies do not), its 1.3 .. 1.5 kHz
  peak and 720 Hz too strong, too little above 7 kHz.
- **String** (Step 5): the highest harmonics (n 25 and up) die too fast: the losses' k-dependent part.
- **Bow**: close. Its place and hair were the owner's rule (below), built; they move the spectrum little.

### The bow's place and hair (built, 2026-12-02)

The owner: "contact point should be close to bridge with flat hair for loud music, and far from bridge for
pianissimo or 'flute like' ballad emotions"; "the contact point is tilted when flute like, with varying pressure
(most pressure furthest from the bridge)". beta 0.16 at pp (the fingerboard's end), the knob's 0.11 at mf, 0.055
at ff, from the velocity and the line's level (`PJ_BOW_REACH`); the hair flat from mf up, tilted below: at pp
only its far 40 % touches, pressed from 0 at its bridge edge to 2 x at its far edge (`Bass::setBowTilt`,
`bowShape`). And the place wanders, ~15 % rms over ~0.3 s (`PJ_BOW_WANDER`): the source's step at the 10th
harmonic 6 dB shallower. The louder-is-brighter source went from +5 dB at n 10 a 10 dB to about 0.
Only on the violin and the fiddle (`BassSpec::bowReach`): on the double bass it cost clarity and its wander
made the viola's and the cello's bow turns dip (`tools/test.py strings`); those three render as before until
heard so. Levels: the violin and the fiddle 1.5 dB louder with it, their trims −8.8 and −9.7 dB.
Not yet: "ballad emotions" from the director (now only from how loud).

## 2. The proposal, in order

Each step ends with measurements against the step before and a listening pair (the instrument, the change, the
seconds to listen to), and is kept or dropped by ear. The cheap, sure steps come first.

### Step 1. The violin takes the viola's three fixes (small; sure)

`oversample` 2, `bowBright` (the viola's 0.75 to begin with), and the upper bank for a solo violin (the
section's 14, which is already tuned). Expected: a few cents sharper, so in tune; louder brighter, as the
viola's +16 dB above 4 kHz; the violin's shimmer above 1 kHz. Cost: the strings' share of a core doubles.
Measure the cost against the 8000 ns limit of `tools/test.py strings`.

### Step 2. The fiddle on the violin's string (medium; sure)

Retire the STK waveguide. The fiddle becomes a seat of the bowed family: the violin's body and string with a
fiddler's setup. A setup is data, not code:

- **Strings**: steel or steel-core, as many fiddlers use, a little brighter and less lossy than the violin's
  gut-core (to be checked against what fiddlers report, not assumed).
- **Bridge**: flatter (a smaller crown angle, so that double stops and drones come easily), the same height.
- **Bow**: held further up the stick (less of it used), shorter strokes, more bow changes.

This fixes E6 with no special work. It also gives the fiddle the violin's slurs, harmonics, pizzicato, mute and
volume lines through the bow, not a gain. Its style comes in Step 7.

### Step 3. The touch: the hair's width as a band of contact points (medium)

Today the hair is one point. Its width only filters each mode's shape (a sinc), and a taper (`bowWmax`) leaves
the modes above ~3.8 kHz undriven. A real ribbon of hair, 8-10 mm on a violin, holds the string at several points
at once. They do not all stick or slip together: the slip starts at the edge nearer the bridge and runs across
(Pitteroff & Woodhouse 1998). That is what rounds the Helmholtz corner. It sets the bow's own high-frequency
rolloff, and it lets the bow drive the upper partials honestly (`kalimba_fiddle.md`: the band limit must rise to
8-10 kHz for a violin).

- **Build**: the friction solve at 3 to 5 points across the hair. Each point has its own mode shapes, its own
  stick/slip state, and its share of the force. The points share the string's answer through the modes, so the
  solve is a small coupled one: Friedlander per point, iterated twice.
- **Tilt**: a player tilts the stick away (fewer hairs touch, a narrower, softer ribbon) for soft playing and
  flat for forte. The tilt becomes the ribbon's width and the force's spread across it.
- **Measure**: the spectrum's slope above 3 kHz against the 17 recorded violins (the body fit's references);
  the corner's width at the bridge; that `bowWmax` can go.

### Step 4. The rosin: friction by temperature, not by speed (medium-large; the biggest step in sound)

Today friction is a fixed curve of slipping speed (0.9 static, 0.35 at speed, half-way at 8 cm/s). Rosin is not
like that. It is a glassy layer that softens as it warms. Each slip heats the contact, and friction follows the
temperature (Smith & Woodhouse 2000; Woodhouse 2003, the thermal friction model). Three things only this gives:

- **Hysteresis in the right shape**: friction lower while slipping fast and slower to recover. Notes start more
  easily, and the flattening under a heavy bow is as measured.
- **Noise with structure**: the "rosin's flicker" now (`PJ_BOW_NOISE`, a low-passed random grip) becomes the
  natural irregularity of a warm contact, varying with force and speed as a real bow's does.
- **Attacks by the Guettler diagram**: which combinations of bow force and acceleration give clean Helmholtz
  motion within a few periods, and which give a crunch or a slipping start. Thermal friction moves the boundaries
  the way measurements do.

- **Build**: one contact temperature per hair point, heated by friction × slipping speed and cooling to the
  string and air in about a millisecond. Friction is a function of that temperature (two or three published
  constants). The solve stays per sample, the temperature one more state.
- **Measure**: Schelleng's limits on this model against Saitis, Giordano & Askenfelt's measurements on a violin
  D string (`kalimba_fiddle.md` B3); Guettler diagrams of the two models side by side; the noise's spectrum.
- **Knob**: `PJ_ROSIN` 0 keeps today's curve, so the step can be heard on and off.

### Step 5. The string's twist as waves (small-medium)

The string rolls under the hair. Today the twist is one damped spring (`PJ_BOW_TORS`, wound up to 4 f0). On a
real string the twist runs as waves with their own speed, several times the transverse one (the ratio to be taken
from measurements of violin strings), and its own modes. The torsional modes are what stop extra slips (they damp the "surface sound" and widen the minimum
force). Build: 8-12 torsional modes per string, driven by the friction × the string's radius, read back at the
hair points. Measure: the minimum bow force (Schelleng's lower limit) with and without them, against the data
above. The string's stiffness goes to the measured values in the same step (G 2-4e-4, E 5e-5). Then `loss0` is
re-fitted once the body carries the loss it stands for (Step 8).

### Step 6. The bow as an object (medium)

The bow is today a speed and a force. The real one has qualities a player and a listener know:

- **The stick's weight along its length**: heavy at the frog, light at the tip. The same arm weight gives more
  force at the frog. Players compensate, imperfectly. The bow's place along its length is tracked, it already
  exists for sections ("anywhere in the first 3/4 of its bow"), and the force follows it with a partial
  compensation. A long note heard getting lighter towards the tip, a down-bow's natural diminuendo.
- **The hair's give**: the hair is a ribbon under tension, itself a spring along the stroke and across it. It
  softens the very start of a stroke and the bow changes (a few ms). That is the difference between a crisp and a
  hard attack.
- **The stick's own resonances**: bow modes near 50-500 Hz pass a little of the string's vibration back to the
  contact force. Few, small, measured on violin bows. They are the "colour of a bow" players talk about, and part
  of how off-the-string strokes bounce.
- **Bounce**: spiccato and sautillé. The bow as a mass on the hair's spring and the arm, dropped and bouncing,
  touching the string for 10-30 ms a stroke. The force each sample comes from the bounce, not from a curve.
  Needed for fast detached passages, which today are on-string strokes.
- **Rosin and hair tension**: as knobs on the bow (more rosin: higher friction, more grip; tighter hair: less
  give), for a player's choice rather than every bow alike.

**Built 2026-12-04 (the elastic bow, `PJ_BOW_ELASTIC`, off by default; weaknesses.md 9.2 has the figures).** The
hair's give along the stroke (stage 1: the ribbon's own modes, 1.65 kHz first on a violin bow, giving most at its
middle, the contact's place along the hair tracked by BowPlayer) changes the violin's starts a little for the better
(median 10.3 -> 9.8-10.0 periods to steady Helmholtz motion; within 10 periods 34 -> 35-37 of 70) and nothing else
measurably: the hair's wave resistance is ~40 x the E string's. The give across the stroke with the stick's mass
(stage 2) bounces as Askenfelt & Guettler measured (13.5 Hz at 35 cm on the A string) and plays a fast detached passage
thrown (`PJ_SPICCATO=1`); on held notes its spring is not yet trusted (`PJ_BOW_ACROSS`). The stick's own modes
(stage 3) not built. Not heard yet.

### Step 7. The player: strokes, and the fiddler (medium)

The bow player (`BowPlayer`) chooses speed, force and place by velocity, the dynamics and the air knob, with an
eased rise. Proposed:

- **Navigate Schelleng's triangle**: louder is first more speed, then nearer the bridge, then more force, as
  players do. Softer: towards the fingerboard (sul tasto at pp). Each note's plan is checked against this
  model's own limits (`bowForce` already knows them) and the Guettler region for its attack.
- **Strokes by name**, chosen by the director from the file: détaché, legato, martelé (weight first, then a
  sudden release), spiccato and sautillé (Step 6), col legno, sul ponticello, flautando, tremolo. Each is a plan of
  speed, force and place over the note.
- **The fiddler's own**: double stops and drones on the open string beside the melody (the flatter bridge); the
  shuffle (long-short-short bow patterns across the beat), the chop (a percussive scrape at the frog near the
  bridge, as a backbeat); slides into notes from below (a semitone or a third); cuts and rolls (grace notes from
  the left hand); a wider, slower and later vibrato than a soloist's, often none. `kalimba_fiddle.md` B4 notes that
  no measured study of fiddle bowing was found. These need the owner's ear more than the literature.

### Step 8. The body, the bridge and the sound post (medium-large)

- **B1− into its range**: re-fit the grid with B1− at 430-480 Hz as a target beside A0 (`tools/bassbody.py
  -violin`), the CBR a wood mode. The 17 recordings stay the check (within 5 dB from 196 Hz to 1.4 kHz today).
- **The post's place**: as on the viola, measure the strings' balance (each string's level on its open notes)
  with the post at 0.0135, 0.3, 0.5 and 0.65 of a node behind the treble foot; place it where the four strings
  sound even and B1+ still rocks the bridge. Then the post becomes a luthier's knob for the owner's ear
  (`PJ_POST_BEHIND` exists): a real luthier moves it by a millimetre to change a violin's voice. Also the post
  across (towards the f-hole or the middle), which today is fixed.
- **Damping as wood**: a loss factor about constant with frequency (Q ~30-50 for wood modes), instead of the law
  that falls to Q 5 at 5 kHz. The air keeps its own. Expected: a livelier body above 2 kHz, `loss0` back towards
  the cello's.
- **The bridge hill**: today it is the bridge's own rocking at 2.8 kHz, Q ~3. Check the bridge's admittance
  against Woodhouse's published violin curves (`kalimba_fiddle.md` B2: the hill at 2-3 kHz, the 55 kg/s dashpot)
  and the mute's shift. Measure the hill's level against the 17 recordings' 2-4 kHz.
- **The upper bank loads the bridge**: today it hears the feet but takes nothing from the strings
  (`ResonanceBody.md` 4.5). Letting it load the bridge makes it a body, not a filter.
- **The player's hold**: the chin and shoulder damp the back and the lower bout (`research/viola.md`: not
  studied). A small loss on the back's edge modes.

## 3. How it is judged

- **Tests** (`tools/test.py strings`, `bowed_body_modes`), added: louder is brighter (above 4 kHz); B1− and B1+ in
  their ranges; the four open strings within 3 dB of each other; Schelleng's limits within a factor of 2 of the
  measured violin; every fiddle note in tune to its top (the E6 bug); a fiddle double stop; the cost.
- **References**: the 17 recorded violins (`~/Music/violin*.wav`), FluidR3's violin and fiddle (no comparison
  exists yet), `gmcompare`, and the owner's ear first.
- **Listening**: per step, a phrase on each string, soft to loud, with a slur and a bow change. For the fiddle, a
  reel with drones and a slow air.

## 4. Order and size

| Step | What | Size | Sure? |
|---|---|---|---|
| 1 | Violin: oversample, louder brighter, upper bank | an afternoon | yes |
| 2 | Fiddle on the violin's string, a fiddler's setup | a day | yes |
| 3 | The hair as a ribbon of contact points, tilt | a day or two | likely |
| 4 | Thermal rosin, Guettler attacks | two to three days | the largest gain, research |
| 5 | Torsional waves; measured stiffness | a day | likely |
| 6 | The bow: weight along it, hair's give, stick modes, bounce | two to three days | partly research |
| 7 | Strokes by name; the fiddler's style | two days, then ears | needs the owner |
| 8 | Body: B1−, the post, wood damping, bridge hill, the hold | two to three days | measured fits |

Steps 1 and 2 first: they are sure, small, and fix two measured faults. Of the rest, Step 4 (the rosin) is the one
to expect most from in the bow's touch, and Step 8's post is the one the owner can tune by ear afterwards.

## 5. Sources

Woodhouse & Galluzzo, *The bowed string as we know it today* (2004); Smith & Woodhouse, *The tribology of rosin*
(2000); Woodhouse, *Bowed string simulation using a thermal friction model* (2003); Pitteroff & Woodhouse,
*Mechanics of the contact area between a violin bow and a string* I-III (1998); Guettler, *On the creation of the
Helmholtz motion in bowed strings* (2002); Schelleng, *The bowed string and the player* (1973); Saitis, Giordano &
Askenfelt (2008); Woodhouse, *The acoustics of the violin: a review* (2014); Bissinger on violin modes; Percival
(2013) on violin string parameters. Most are already summarized in `research/kalimba_fiddle.md` part B and
`research/viola.md`; the thermal and contact-width papers are to be read for their constants before Steps 3-4.

## The file's expression ride played by the bow (2026-12-10, `PJ_BOW_RIDE`)

The owner on a sequenced Beethoven 1 (Lucarelli): "in pianissimo and piano place there is perhaps too much pressure on
the string and the bow of violins is too close to the bridge", "may sound a bit 'scratchy'". The file writes its
dynamics as expression (CC 11, 27 .. 122) at velocity ~110 throughout; a bowed part took expression as a fader (and a
small, clamped share as the bow's speed), so every pianissimo was bowed as a forte and turned down: near the bridge,
the martele bite of velocity >= 100 on every start, no soft landing or elegant start (both under 100).

Now a bowed part whose level the file rides (`rideLined`) plays it (`BowPlayer::setLevelRide`): each key at its
velocity x 10^(share x ride dB / 35) (clamped 0.1 .. 1.3), a held note's bow following the ride as it moves, and the
bow's own fall of level given back by the model's gain (`rideDrop`, measured per instrument over five keys: violin
8.8 / 13.9 / 17.4 dB at rides -10 / -20 / -30, viola 8.6 / 16.5 / 20.3, cello 10.4 / 17.4 / 21.0, contrabass 9.6 /
14.6 / 16.9; the keys scatter +-3 dB about it). On the Allegro's piano theme (66 .. 107 s) the level stays within
+-2 dB of before, the energy over 4 kHz falls 9 .. 20 dB in the soft bars (B2, share 0.6: 5 .. 11 dB), the forte
unchanged. `PJ_BOW_RIDE` 0: as before; `PJ_BOW_RIDE_COMP` 0: no level given back (tests); `PJ_BOW_RIDE_TEST` dB: a
fixed ride for -seq. Velocity 15 .. 20 on the viola's D4 and the bass's E1 is louder than 30 (the bow's least speed),
before and after.

Heard 2026-12-10: A, B and B2 all "sounded nice"; the choice was left to me. Default share 0.6 (B2): the scratch
halved and more (5 .. 11 dB over 4 kHz) while a pianissimo keeps some rosin and air; the level rests less on the
measured give-back (its +-3 dB key scatter shrinks with the share); and the softest ride (-40 dB) asks for velocity
~23 of 110, not ~11, staying above the bow's least-speed corner (15 .. 20) where the viola's D4 and the bass's E1 get
louder. `PJ_BOW_RIDE` 1: the bow plays the whole ride (B).

## One string for a phrase: sul G, sul D (2026-12-11, `PJ_SUL`)

The owner: "sul G and sul D are important for me, please get them right". Until now the bow chose a string note by
note (`BassPlayer::pickString`, the hand's position the cost), so a line went back to the first positions at once.

- The plan (`src/fingering.h`, `planOneString`, run with the director's bowed-part plans in `src/midifile.cc`): a
  phrase of notes alone (joined within 0.25 s) that is a melody (the median step a major third or less, four pitches
  or more, under 2 s a note) and sings (legato x not fast) is kept on the lowest string that holds it (its top within
  the era's reach, its mean within the 13th semitone), where a note would otherwise go higher. Romantic: any singing
  phrase, to the 19th semitone (violin; viola 17, cello 16); Classical: the most singing (legato 70 %, 0.45 s a note),
  to the 12th, not the lowest string; Baroque, jazz, bands, the fiddle: never. The score's words or CC 82 choose it in
  any era (`src/musicxml.cc stringWords`, matched by the score's ticks, not the director's moved times).
- The player (`BowPlayer::sulNext`, every player of the part, a section's too, by the key): the planned string for
  the slurred and the new strokes. Shifts of a minor third or more into a note that lasts slide: Romantic 0.13 s,
  Classical 0.08 (a fall 0.7 x, at most 30 % of the note left), half before the beat; the old note sounds into it (a
  bow change's gap of up to 0.2 s closed), the finger slides in the old bow, and the bow turns as it arrives unless
  the two are slurred (Flesch's B portamento; the new finger sliding in from below, the L, is what it was before this
  was found: a slide in the new bow, `Bass::slideFrom`, kept only where the old note cannot sound into it). The bow
  lightens by `PJ_SUL_LIGHT` (0.15 of the pressure's window) at the slide's middle.
- The sound: a key on a lower string drives the bridge harder (the violin's G string: its wave impedance ~1.7 x the D's,
  +5 dB; its octave +12 dB). Measured per instrument, string and position (`tools/sullevels.py -emit`, `-refine` twice;
  with the Romantic director's vibrato on: a steady note's peaks stand out more), and evened by the bow's speed,
  `PJ_SUL_EVEN` 0.7 of it (in a line the whole put a sul G phrase 1.9 dB under its plain playing, 0.65 level with it).
  Left: the cello's C string ~2.4 dB over (its bow near its slowest).
- The veil: the low strings high up (above the 7th semitone, not the top string, the violin family only) are bowed
  relatively further from the bridge (`PJ_HIGH_PLACE` 0.5: the distance as the root of the length) and lose their
  overtones by their own speed (`PJ_HIGH_LOSS` 1). The Romantic test line (`scratchpad sul/mk.py`): the sul G phrase's
  centroid 988 -> 893 Hz, the sul D phrase's 1281 -> 1139 Hz, the energy over 5 kHz 8 dB less, the levels as before.
- In the strings test set: Bach and Mozart's Adagio none; Beethoven op. 18/1's Adagio a few (the first violin sul A,
  the cello sul D, 4-5 notes each).

## Staggered bow changes (2026-12-11, `PJ_BOW_STAGGER`, `PJ_BOW_SAVE`)

The owner: "staggered playing is important for strings". A section's players began each stroke anywhere in their bow,
drawn anew: on held chords their changes fell together as often as chance has it (within 25 ms of another: 0.93 others,
chance 0.90; the violins' 21 % under 20 ms apart). Now each seat has its place in its section (`BowPlayer::stand`: two
to a stand, the second half a bow from the first, the stands by the golden ratio), and a section's board
(`TurnBoard`, filled before each block one player at a time, `Performer::blockStart`: the render stays the same
however its players are threaded) lets a player draw on (up to 12 % more of its bow) rather than change within 40 ms
of its section or 150 ms of its stand partner: 0.62 others within 25 ms, the violins 6 % under 20 ms, the cellos none.
The violins still change every ~1.1 s on a held mezzo-forte chord: bow economy (`PJ_BOW_SAVE=1`, off until heard; a
new cue, `kCueNoteLen`, every note's length) halves the changes, but the held notes come out 2.5-3 dB softer and
4-12 % brighter (the bow nearer the bridge does not keep the level as v / beta would; no arm weight added yet).
