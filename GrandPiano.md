# The grand piano: voicing the hammers

The owner, 2026-12-02: "read about how to manipulate the hammers (what parts to soften/harden and
how) in a way that the piano sounds more interesting".

Read 2026-12-02 from two lecture series on piano acoustics, a technician's textbook chapter on
voicing, a physics page on the felt as a spring, a technicians' forum thread and a voicing patent
(section 7), and compared with the grand's hammer in `src/piano.cc`. **Nothing was changed, rendered
or heard.** What is said of the model is read from the code. The proposals in section 5 are mine,
for the ear.

Related: `research/piano.md` (5: the hammer; 13: the wound strings' hammers softer),
`research/una_corda.md`, `Resonances.md` 3.3 (unisons and the bridge), `weaknesses.md` (the grand's
entry).

## 1. What a voicer aims for

- The textbook chapter names the goal the **tonal gradient**: how much the colour changes from soft
  to loud. A voicing must keep it and preferably widen it. "The alternative is a piano that is dull
  and lifeless, or piercingly bright, but monotonous."
- So "interesting" is a wide and even change of colour with touch, with sustain and bloom. How
  bright the piano is overall comes second.
- The lecture on hammers: the hardness "should have a gradient such that the string-contacting
  surface is softer than the inner material. If there is no gradient, the result can be poor tone or
  undesirable noise components."

## 2. Measured anchors

| What | Figure | Source |
|---|---|---|
| The felt as a spring, force = K x compression^p | players prefer p between 2 and 3 | Russell |
| p = 1 | "loud notes are simply amplified soft notes" | Russell |
| p over 3 | "fortissimos are too harsh and pianissimos are too bland" | Russell |
| p from slow pressing, used hammers | 2.2 to 3.5 | Russell |
| p from slow pressing, unused hammers | 1.5 to 2.8 | Russell |
| p from blows, one maker's set | about 2 in the bass rising to about 4 in the treble | Russell (from a plot) |
| hard, unvoiced hammers against voiced ones | a lower p: they change stiffness less with the blow | Russell |
| contact time | shorter for a harder blow; the force pulse is lopsided, not a half sine | Russell |
| an over-hard C4 hammer needled to normal, mezzo-forte | the top of the spectrum from about 8 kHz down to about 4 kHz | Askenfelt and Jansson |
| piano to forte on one hammer | "much larger than the changes reached in the experiments with exchanged hammers or voicing" | Askenfelt and Jansson |
| what voicing reaches | "little measurable effect on the lower partials of bass tones. In the treble, all of the partials are affected" | Conklin |
| hammer masses | about 11 g in the lowest bass, about 3.5 g at the top | Conklin |
| the critical region | G4 to G6: the contact lasts as long as the first pulse's round trip on the string; below it the hammer leaves first, above it the hammer is still there and takes energy | Conklin |
| a heavier hammer | longer contact; in the bass somewhat more fundamental, in the treble less loud | Conklin |
| striking place | bass a little under 1/8 of the length, falling quickly above A4, the top key 1/12 to 1/17 | Conklin |
| the shank | two resonances while the hammer flies, about 50 Hz and about 250 Hz; the upper one audible as a knock from about A4 up | Askenfelt and Jansson, Conklin |

No source read gave contact times in milliseconds, hardness readings in numbers, or how many
decibels each operation moves the spectrum at soft and at loud playing. The Shore readings of
Conklin's three hammers are in a figure only.

## 3. Which part of the hammer does what

Clock positions are as seen from the side, the strike point at 12.

| Part | What is done | What it changes | Source |
|---|---|---|---|
| Crown surface, 1 to 2 mm | shallow needling ("sugar coating"); a single needle between the string grooves, under one string | the pianissimo and mezzo-piano tone only; the soft pedal's tone, string by string | textbook, patent |
| Under the crown | medium needling, often from the sides, precisely under the string that is too loud | harshness and level at forte | textbook |
| Low shoulders (about 9 to 10:30 and 1:30 to 3), deep, towards the wood | a three-needle tool, about five stabs a shoulder, starting low, shallower towards the crown | "sound projection and sustain, and, in some cases, to minimize impact noise". "Counterintuitively, needling the shoulders increases the brightness of sound" | textbook, forum |
| The whole felt after needling | struck a few times from 11 to 1 o'clock ("resetting") | packs the loosened felt as playing would; without it the hammer sounds "deceptively dull" and opens up within days | textbook |
| Outer layer | sanded or filed to a round crown; the cupped outer layers of new felt removed | "may actually reduce the harshness"; less mass, so a shorter contact; a flat, grooved face over about 1 cm gives "a loud sound or none at all" | textbook, practice guide |
| Surface | a warm iron (at most 65 C), small circles from shoulder to shoulder, light over the crown | "cleaner, more focused, and somewhat brighter"; the surface fibres interlock again | textbook |
| Shoulders, sometimes the crown | a hardening solution | power; on the crown a "ting" at every dynamic and less gradient; too much "destroy[s] the felt's natural resilience" | textbook, forum |
| Upper shoulders and crown of over-pressed felt | struck with a small round hammer | "limbers" the fibres, some resilience back | textbook |
| Very dense hammers | steam | softens broadly; quick, risky, not fine work | textbook |

Three things in this that are not "softer" or "harder":

1. **Springiness.** Deep shoulder needling pulls the fibres apart into a "springy cushion" (forum)
   and gives projection, sustain and bloom. The technician's test: "Compare the decay of a note
   when you play it normally, and when you pluck its string(s). If the decay is much longer and has
   more bloom when plucked, you may need to voice the shoulders more." So a hammer can cost a note
   its sustain, apart from how bright it makes it.
2. **A soft surface over a firm core.** The wanted profile. A hard crust over a soft body, a dense
   crown that was only needled on top, or lacquer on the crown are the usual faults.
3. **The three strings of a note are never struck alike.**
   - Strings out of level: "the hammer will be in contact with the lower string(s) longer than with
     the high one(s)"; the low ones are partly damped, the high ones struck with less force, and the
     head twists. "The note will sound weak, unfocused, and nasal, with a characteristic sizzle
     during attack."
   - What is left after levelling and fitting matters too. Weinreich: "a real hammer must have some
     geometrical imperfection so that the impact on the two strings would not be absolutely
     identical", and below about 0.3 Hz of mistuning (middle of the keyboard) the strings lock and
     "the effect of the 'mistuning' is to control the level of the aftersound". He supposed that
     the tuner sets each unison by ear so that the aftersound comes out even despite the hammer's
     accidents.
   - His figures: the first sound of one string of Eb4 falls about 8 dB a second, the aftersound at
     less than a quarter of that; two strings moving together lose twice as fast as one, two moving
     against each other leave the bridge still and decay very slowly.

By register (textbook, Conklin): the bass usually needs less needling, the treble more; the extreme
treble must be much harder than the middle; treble hammers are often hardened at the factory.
Notes about an octave under middle C, where the wound strings give way to plain ones, differ from
their neighbours "no matter how skillfully the technician voiced the piano" (technicians' guild).

The soft pedal (practice guide): the action shifts by half the distance between strings, so the two
struck strings meet "the less used portions of the hammer between string grooves". The textbook
voices that felt separately, string by string, at pianissimo and mezzo-piano, and adds "Never
compromise regular voicing for the soft pedal."

## 4. The grand's hammer here, against this

Read in `src/piano.h` and `src/piano.cc`.

| Voicer's layer | In the model | State |
|---|---|---|
| Crown surface | the nap: a loose outer layer, 1.4 mm at the middle and thinner upward (`PJ_PIANO_NAP`, `NAPTHIN`), its own stiffness (`NAPK`), packing down by the blow's speed (`NAPPACKP`, `NAPPACKF`, `NAPMID`, `BRILL`) | built, voiced by the owner's ear (2026-11-24) |
| Felt under the crown | `K` and `p` for each key, from a table, with later factors over the top octaves | built |
| Firm core | the fibres jamming: from a force `pivot` (2 N a string) the exponent is `p + colour` (2.0 at the middle, 0.8 higher up) | built; softened on the wound strings at the owner's request (2026-11-28) |
| Springiness | one loss figure for every key and every depth (`PJ_PIANO_HYST` 0.25 s/m: more force pressing than releasing) | never voiced |
| Crown shape | one width for every key, 10 mm (`PJ_PIANO_HAMW`), fixed during the blow | never voiced |
| Unequal blow on a note's strings | each string has a felt hardness and a face height of its own only on the tack piano (`src/piano.cc` 545 to 546); the grand's strings differ only by the hammer's small tilt | not on the grand, as far as read |
| Fresh felt between the grooves | the soft pedal: felt x 0.6 (`PJ_UNA_FELT`), nap x 1.8 (`PJ_UNA_NAP`), less in the treble | built, heard "ok" |
| Mass | per key, with extra on the wound strings | built |
| Striking place | per key | built |

So the three layers a voicer works on exist under other names, and each already has its knob.
What voicers work on and the model holds fixed: springiness, the crown's shape, and the three
strings' differences.

One more thing from the code, not from the reading: over the felt's computed force lies a drawn
shaping of the blow by vowel formants (`blowVowel`, up to 12 dB), with no listening comparison on
record (`weaknesses.md`, the grand). Whatever is tried below is heard through it.

## 5. What could be tried, in order

Each is a small physical change. None is built. Each needs a before and after for the ear.

1. **Per-string differences in the blow.** Give each string of a unison its own small difference in
   face height and felt hardness, far under the "sizzle". By Weinreich's account each note's
   aftersound then gets a level of its own. Today that level comes only from the unison's mistuning,
   which is 0.03 to 0.08 cents, well inside the bridge's locking range (`Resonances.md` 3.3:
   "Exactly together and struck alike: almost none"). The code for it exists on the tack piano.
   Sizes to try are not in any source read: start from tens of micrometres and a few per cent.
2. **Springiness as a voiced quantity.** Let the felt's loss differ by register and by depth (a
   lossy surface, a springy core), and run the technician's test on the model: the struck note
   against the same string set swinging without a hammer. Where the struck one loses sustain or
   bloom, the hammer is costing it.
3. **The effective exponent, key by key.** Work out from `K`, `p`, `pivot`, `colour` and the nap
   what exponent a blow meets at piano, mezzo-forte and fortissimo, and compare with 2 to 3. Where
   it passes 3 the reading predicts harsh fortes and bland pianos; where it stays near 2, a flat
   gradient. A measurement only; it shows where the gradient could be widened.
4. **The crown's width.** Narrower in the treble (the hammers are smaller and more pointed), and a
   contact patch that widens as the felt is pressed in. The second softens the very top of a
   fortissimo's spectrum in a way hardness does not.
5. **A small seeded scatter from key to key** in the nap's depth and the felt's hardness. Voicers
   aim at evenness and never quite reach it; the model's voicing is smooth curves. (`Rng` from
   `src/rng.h`, seeded per key.)
6. **The soft pedal's felt string by string**, as the textbook voices it: follows from 1.

Not proposed: hardening the crown (the readings agree it costs the gradient), and anything that
makes the piano only brighter or only darker.

## 6. Open

- No figures were found for how unequal a well-fitted hammer's three contacts are, or for the felt's
  loss by depth. Both would have to be set by ear or found in papers not read here (Hall and
  Askenfelt 1988; Stulov 1995; Yanagisawa and Nakamura; Weinreich 1977 itself).
- Russell's formula for the effective contact time came through garbled and is not used here.
- The una corda's place in Weinreich's account (one string not struck, so a strong aftersound) is
  from the practice guide and from memory of his paper, not from the lecture pages read.
- Whether the grand's unison strings are struck exactly alike was read, not measured.

## 8. The grand's later work on the upright and the honky-tonk

(2026-12-03; `src/pianoinst.cc` `uprightGrandWork`, `src/uprighttrim_data.h`, `tools/pianotrim.py`.
`PJ_UP_GRANDWORK=0`: both as before, byte-identical. The grand and the bright piano unchanged, byte-identical.)

The upright is built on `grandDesign()`, so the felt's voicing written there (the wound strings' softer
hammers, the top two octaves' and top 20 keys' felt) it had already, and the half pedal, the mild high lift,
the NaN reset and the pearls are the model's, shared. What `designFor` adds for the concert grand alone it
lacked. Taken over, for both:

| The grand's | On the upright | On the honky-tonk |
|---|---|---|
| The bass's bloom (`PJ_PIANO_BLOOM` 1), the upper partials' shorter sustain from the mid-bass up (`_HIDECAY` 0.5), the pitch's rise at a loud blow (`_GLIDE` 1), a hammer on a ringing string (`_RESTRIKE` 0.6) | the same (the strings' physics) | the same |
| The long strings louder by their length (`PJ_PIANO_BASSLEN` 1) | `PJ_UP_BASSLEN` 1: its own knob, the most heard change (the bass +2-4 dB against the middle, as the grand's) | the same, its keyboard's shape put back by its GM key row |
| The nap packing down under a blow (`_NAPPACK` 1) | the same: a wider dynamic range (C4 at velocity 24 7.8 dB further under velocity 90) | none (its nap is pressed flat) |
| The hereditary felt (`PJ_PIANO_RELAXMIX` 1) | `PJ_UP_RELAXMIX` 1 | the same |
| The owner's voicing of 2026-12-02: plain hammers x 0.98, the wound keys' felt x 0.9506, the plain keys' x 1.01 | on its own break: its wound strings are A0 .. B2 (27 keys, the grand's 20) | the same, under its worn felt |
| The wound strings' softer hammers (`grandDesign`, keys 1-20 back by 25) | carried to its own wound keys, 1-27 back by 32 | the same |
| Top hammer speed 7 m/s | `PJ_UP_TOPSPEED` 6.8: the upright's blow 44 mm against 47, the speed as the square root of the throw | the same |
| Treble hammers x 0.5, felt +3 from F#4, level-matched rows | `PJ_UP_TREBLEMH` 0.5, `PJ_UP_TREBLECOL` 3, its own rows (`PJ_UP_TREBLETRIM`) | the lighter hammers, not the steeper felt (`PJ_HONKY_TREBLECOL` 0: a worn, grooved felt is the point), its own rows |
| The action's knock and pearls (the upright had them) | as before | now too (a worn action knocks as any) |
| The strings' seats (2026-12-04, research/piano.md 14: a thick wire's turning at its agraffe, capo and bridge pins lossy, `PJ_PIANO_SEAT` 1.8e-3, `_SEATHZ`, `_SEATCAPO`, `_SEATCAPOX`) | the same (its agraffes and pressure bar; a wire's ends, not the board's) | the same |
| A string ringing only in sympathy takes the bridge's motion in full (2026-12-04, research/piano.md 6, `PJ_PIANO_SYMBACK` 1; the bright piano too) | nothing to take: its exchange was never cut (no `BRIDGEIN`), its sympathy always reciprocal; byte-identical | the same |

Not taken: the concert grand's treble bridge (`TOPBRIDGE`, `TOPUP`, `TOPF0`), its bridge and board's
sustain (`BRIDGEIN`, `BRIDGEBASS`): the upright has its own board; its strings behind the bridge (an
upright's are muted with cloth); its scale, stretch and striking place; the blow's vowels (never heard
against none); the last chord held longer (a pianist's choice on the grand, left to it).

Kept as they were heard: the honky-tonk's tacks over the brighter blow at x 1 fell from +1.2 to +0.5 dB
of 2-6 kHz at the attack; their knock x 1.15 (`PJ_HONKY_TACKWORK`) gives +1.2 again. The levels kept:
`levels_data.h` upright 6.2 -> 4.1, honky-tonk 5.4 -> 4.0 (the work added 2.1 and 1.4 dB, LUFS at its
three notes); the honky-tonk's GM key row less what its keyboard's shape moved (the bass +2.5, the treble
-1.6 dB); the upright's velocity row at velocities 8-88 less what the nap moved (ff left louder, as the
grand's top speed). The treble rows (`tools/pianotrim.py`) as the grand's: the upright's keys 72-90 at
velocity 8-24 still play too loud with the lightest strokes (the grand's misses, the same place).

Open: `tools/test.py upright` "notes clear" fails at C1, clarity 0.52 (0.61 before; 0.6 asked; with the seats 0.51): the
hereditary felt brightens C1 (+2.7 dB over 1.5 kHz at velocity 80) and the tracker reads its period less
surely; by its partials C1 is -12 c (-21 before). Not heard yet.

## 9. The middle hammers harder, D3 to A4 (2026-12-04)

The owner, having listened: "the grand-piano hammers somewhere around D3 to A4 are likely too soft, the sound is a
bit 'plastic' like, leaky, and not enough substance, can also be the hammer head or positioning of the hammers at
1/8 of the string -- let's try a bit harder hammers first". (`src/pianoinst.cc` designFor, `src/pianomidtrim_data.h`,
`tools/pianotrim.py --mid`; research/piano.md 15.) The strike place and the head's shape are left for later.

**What the hammers were there.** The felt's law per key as built (after the colour, the wound and treble voicing):
the compression a 10 N push takes, a measure of hardness that does not depend on the exponent's units, was 0.33 mm
at C3, 0.32 at D3 (the hardest point of the middle), 0.36 at G3, 0.40 at C4, 0.48 at E4, **0.58 at A4** (the softest
plain-string hammer on the piano), then 0.50 at E5 and 0.41 at C6. A voiced set hardens all the way up: Stulov's
measured Abel set (Q0 = 183 e^(0.045 n) N/mm^p, p = 3.7 + 0.015 n) takes 0.36 mm at D3, 0.32 at A4, 0.29 at C6;
Chaigne and Askenfelt's C2/C4/C7 likewise. The cause is in `grandDesign`'s table: K runs 1.3e9 at D3 to only 1.7e9
at A4 (fitted on 2026-11-15 to two recordings' upper partials) while p rises, so the force at a given compression
falls. On top of the felt lies the nap, 1.4 mm deep up to C4 and thinning above: under a soft blow the
hammer sinks through it before the felt answers. Measured (dry, -seq): partials 2-4 against the fundamental at
velocity 40 fall from -3 dB at C3 to -22 at A3, -26 at C4, -22 at A4 (the bass above +4); at velocity 80 from +5
(C3-G3) to -5 (A3), -9 (C4), -7 (A4); partials 5-15 likewise -10 -> -19 -> -30 dB. The edge is at G#3/A3, not at a
knot of the felt's table; the hereditary felt's relaxation (`PJ_PIANO_RELAX` 0.9 -> 0.5, `_RELAXT` x4) moved
nothing by more than 1 dB, so "leaky" is not the relaxation. Hardness can be the cause: the felt and the nap are
what the blow's spectrum answers to here.

**What was tried.** The felt alone harder (K x2, x4): at velocity 80 partials 2-4 +0.3..+0.8 dB, the contact 2-4 %
shorter: the contact in the middle is set by the strings (three strings' impedance against a 9 g hammer, ~0.7 ms)
and the nap, not by K. The whole hammer harder at every depth (K and the nap's stiffness x2, x4): pp brighter, but
mezzo-forte duller (partials 5-15 -3..-9 dB at velocity 80): the nap packing over a wider force rounds the blow. The
felt harder and its loose nap thinner, as a denser, harder head has less loose surface: brighter at every dynamic,
most at a soft blow, as voicing is.

**Built** (`PJ_PIANO_MIDHARD` s, default 1): the felt x `PJ_PIANO_MIDHARDK`^s (2^s) and the nap's depth x
2^(-s `PJ_PIANO_MIDHARDNAP`) (0.5): s = 1 "a bit harder" (felt x2, nap x0.71), s = 2 clearly harder (x4, x0.5); fully
from G3 (MIDI 55) to A4 (69), in smoothly from A#2 (46), out by F5 (77). Not a gain anywhere: the felt's law. Each key
B2-E5 played by the stroke that gives it the A-weighted level it had (`PJ_PIANO_MIDTRIM`, rows for s = 1 and 2 by
`tools/pianotrim.py --mid`; between, linear; with the treble's rows after them from F#4 up), so the velocity-to-level
curve is kept. `PJ_PIANO_MIDHARD=0`: byte-identical to before (cmp: notes, chords with the pedal, both listening
files; the upright, the honky-tonk and the bright piano as it plays unchanged at any setting).

| key | felt, mm at 10 N: before / s1 / s2 | nap, mm | contact at v80, ms | partials 2-4 vs 1 at v40 / v64 / v80; change v40-120, s1; s2 | 5-15 at v64 / v80; change v64-120, s1; s2 | level change |
|---|---|---|---|---|---|---|
| C3 | 0.33 / 0.32 / 0.32 | 1.40 / 1.34 / 1.28 | 4.04 / 4.02 / 3.98 | -3 / +4 / +5 dB; +0.0..+0.3; +0.0..+0.6 | -11 / -10; +0.0..+0.1; +0.1..+0.2 | 0.0..+0.1 |
| D3 | 0.32 / 0.30 / 0.28 | 1.40 / 1.21 / 1.05 | 3.83 / 3.75 / 3.62 | -5 / +3 / +4; +0.0..+1.2; +0.0..+2.4 | -15 / -10; +0.1..+1.7; +0.2..+3.1 | 0.0..+0.5 |
| G3 | 0.36 / 0.31 / 0.27 | 1.40 / 0.99 / 0.70 | 3.25 / 3.02 / 2.79 | -9 / +5 / +6; +0.1..+3.3; +0.2..+4.1 | -13 / -11; +0.1..+1.6; +0.3..+2.4 | 0.0..+0.3 |
| C4 | 0.40 / 0.34 / 0.30 | 1.40 / 0.99 / 0.70 | 2.85 / 2.62 / 2.42 | -26 / -11 / -9; +0.1..+3.0; +0.1..+4.2 | -21 / -19; +0.1..+1.0; +0.2..+2.0 | 0.0..+0.2 |
| E4 | 0.48 / 0.41 / 0.35 | 1.06 / 0.75 / 0.53 | 2.29 / 2.15 / 2.00 | -21 / -6 / -4; +0.3..+1.7; +0.4..+2.9 | -27 / -21; +0.2..+4.3; +0.2..+7.3 | -0.0..+0.1 |
| A4 | 0.58 / 0.51 / 0.44 | 0.75 / 0.53 / 0.38 | 1.58 / 1.48 / 1.37 | -22 / -7 / -7; +0.2..+0.8; +0.4..+1.3 | -35 / -30; +0.9..+3.8; +1.6..+6.4 | 0.0..+0.1 |
| C5 | 0.54 / 0.50 / 0.46 | 0.61 / 0.48 / 0.38 | 1.33 / 1.25 / 1.21 | -20 / -6 / -5; -0.4..+0.5; -0.7..+0.9 | -30 / -28; +0.6..+2.2; +1.2..+3.7 | 0.0..+0.1 |
| E5 | 0.50 / 0.50 / 0.49 | 0.46 / 0.45 / 0.45 | 0.94 / 0.94 / 0.94 | -35 / -17 / -17; -0.2..+0.1; -0.3..+0.1 | -31 / -29; +0.0..+0.2; +0.1..+0.5 | 0.0..+0.1 |

(Partials 2-4 and 5-15: their power against the fundamental's, 0.02-0.52 s, dry, `-seq`. Over A3-A4 (MIDI 57-69),
the means at s1 / s2: velocity 64, partials 2-4 +1.2 / +1.8 dB, 5-15 +2.7 / +5.0, the contact x0.92-0.94 / x0.85-0.88;
velocity 80 +0.7 / +1.1 and +2.0 / +3.2; 100 +0.3 / +0.5 and +0.8 / +1.3; 120 under +0.4. At velocity 40 most, and
unevenly (+1.6 / +2.7 and +3.3 / +3.8 on the means, -6..+10 key by key: the pp floor and the hammer's node). D3-F#3
less (velocity 64: +0.9 / +1.5 and +1.9 / +3.4). As voicing does: the soft blows change most, ff hardly.) Levels within
0.8 dB of before at every key B2-F5 and velocity 40-120, A-weighted (the worst at velocity 40, F#4 -0.6, -0.8: the
stroke's floor, 0.35 m/s, under which the trim cannot go; A4-C5 at velocity 16 a little louder for it).
Pitch within 0.1 c (the felt's glide unchanged); the double decay kept (the fundamental's early 0.2-1 s and
late 2-3.5 s rates within 0.1 dB/s, C3-C5); the cost unchanged (the same solve).

**The other pianos.** The upright and the honky-tonk: not taken (`PJ_UP_GRANDWORK` carries the grand's later
work, but this is a voicing the owner asked for on the concert grand, by ear). The upright, built on `grandDesign`,
has the same sag (0.36 mm at G3, 0.40 at C4, 0.58 at A4; its D3 0.42 and C3 0.58 softer still, over its own wound
break): a question for its own listening, its own rows if taken; the honky-tonk's worn felt (K x8) is the point. The bright
piano as it plays: unchanged. The bright piano's candidate with the grand's later voicing (`PJ_BRIGHT_GRANDWORK=1`,
off until heard) takes it, with the grand's rows: its felt sags the same way (0.30 mm at D3 to 0.52 at A4), and
without it the candidate fell to +1.0 / +0.9 / +1.5 dB over the harder grand, under the test's +1; with it +2.5 /
+1.5 / +1.8 (its levels within 0.4 dB at velocity 64-115, -1.9..+0.8 at 40).

Listening (`listen/grand_midhammers_{notes,phrase}_{before,moderate,clearly_harder}.wav`): single notes D3 G3 C4
E4 A4 at velocity 64 (0.5-10 s) then 96 (10.5-20 s); a phrase around middle C, chords under a melody. Not heard yet.

## 10. The middle's strike place and its "plastic" attack (2026-12-04)

The owner, through the hammer work of section 9: the soft and medium blows of the middle still "plastic", with little
body or cohesion; he likes the strike at 1/10 ("it fits the minor chords"), asked whether minor and major pieces could get
different places, then several places (1/7, 1/8, 1/10, 1/12) chosen per note. Measured before (section 9's base,
`PJ_PIANO_MIDHARD` 1): at C4 partials 2-4 are 23 dB under the fundamental at velocity 40, 9 at 64; the soft blow's force
a smooth hump 4.1 ms long, longer than C4's period (3.8 ms), its first ~0.5 ms the nap giving at almost no force.
(`src/pianoinst.cc` designFor and noteOn, `src/piano.cc` setStrike and the graded nap, `src/pianostrike.cc/.h`,
`src/pianostriketrim_data.h`, `tools/pianotrim.py --attack`, `src/midifile.cc`; research/piano.md 16.) Every knob off:
byte-identical (cmp: notes, phrase and a -seq on the grand; the upright, the honky-tonk and the bright piano).

**The strike place, A (`PJ_PIANO_MIDSTRIKE` n: the hammers at 1/n; 0 the common 1/8).** Over D3-A4 fully, in from A2
(smoothly over five keys), out by F5 (eight keys), the denominator blended (1/n at full share; `pianoMidStrikeShare`).
The damper stays where it is. The model's hammer reaches each mode by sin(n pi x) times its felt's footprint, so at
1/n partial n (and 2n) is gone entirely: the grand at 1/8 has no 8th or 16th partial in the middle (-100 dB). Each key
B2-E5 at 1/7, 1/9, 1/10 and 1/12 is played by the stroke that keeps its level (`PJ_PIANO_ATTACKTRIM`, rows by
`tools/pianotrim.py --attack`; a fractional place between the rows). Partials against the fundamental (dB, 0.02-0.52 s,
dry), each place minus 1/8 (untrimmed: the same velocity):

| | 1/7: p2-4, p5-15 | 1/9 | 1/10 | 1/12 | level at the same velocity, 1/7 .. 1/12 |
|---|---|---|---|---|---|
| D3 v40 / v64 | -1.1 -4.1 / -1.1 -1.0 | +0.9 +3.1 / +1.0 -0.3 | +1.6 +5.2 / +1.8 +0.4 | +2.7 +7.9 / +2.9 +3.4 | 0.0..-0.5 / -0.4..+0.8 |
| G3 v40 / v64 | -1.3 -5.0 / -1.0 +0.5 | +1.2 +2.9 / +0.9 -0.5 | +2.2 +4.5 / +1.6 +1.1 | +3.7 +5.9 / +2.7 +2.3 | within 0.3 |
| C4 v40 / v64 | -1.5 -9.0 / -1.2 +1.5 | +1.2 +4.1 / +1.2 -0.1 | +2.0 +6.2 / +2.4 +2.2 | +3.4 +7.7 / +4.2 +2.7 | +0.5..-2.1 / +0.4..-0.2 |
| E4 v40 / v64 | +0.6 -8.7 / -1.6 -1.7 | -0.2 +3.1 / +1.4 +1.5 | +0.0 +4.5 / +2.5 +2.2 | +1.2 +5.0 / +4.1 +3.9 | +0.4..-1.9 / -0.3..+0.7 |
| A4 v40 / v64 | +0.7 -3.8 / -1.4 -1.7 | -0.3 +1.1 / +1.2 +1.2 | -0.0 +0.8 / +2.2 +1.9 | +1.3 +3.7 / +3.9 +2.8 | +0.4..-2.0 / +0.1..-0.4 |

Nearer the end, the comb's first lobe reaches higher: partials 2-6 rise ~1 dB per step from 1/8 to 1/12 (velocity 80
alike), the removed partial falls 45-85 dB, and the one the old place removed (8) returns, 17-44 dB under the
fundamental at velocity 64 (at 1/10 +46..+88 dB on itself). 1/7 is the darker: partials 2-4 -1..-1.5 dB, 5-15 at a soft blow 4-9 dB
down. The contact shortens a little nearer the end (C4 v64 2.92 ms at 1/8, 3.04 at 1/7, 2.73 at 1/10, 2.58 at 1/12):
the string's reflection from the near end comes back sooner. Pitch within 0.1 c (C4 -2.57 c at 1/8, -2.58 at 1/10;
A4 v80 +0.70 / +0.65 / +0.62 at 1/8 / 1/10 / 1/12: the felt's glide). So 1/10 gives the middle's soft blow more of
partials 2-6, which is the body section 9 was after; whether the owner's "fits the minor chords" is this or the 10th
partial is for the ear (the roughness below says it is not the 10th).

**The place by the piece's key and mode, B (`PJ_PIANO_STRIKEMODE` 1; off until heard).** Before the piece, from all its
pitched notes: the pitch classes by how long they sound (to 2 s a note), Krumhansl's major and minor profiles at every
tonic, and the thirds over the best tonic. Minor: 1/10 (`PJ_PIANO_STRIKEMINOR`); major: 1/8 (`PJ_PIANO_STRIKEMAJOR`; 7
the other candidate, to hear); unclear (the modes within 0.03 of each other, `PJ_PIANO_STRIKEMARGIN`; the thirds against
the mode; a fit under 0.5): 1/8. Printed: "grand piano's strike place (by the key): A minor (major r 0.62 at A, minor
0.84 at A; the minor third 94 % of the thirds): 1/10 in the middle". The struck key's hammer place set at its note-on
(`Piano::setStrike`: the hammer's coupling to each mode and what a restrike stops, for its strings; at the place as built
the build's own numbers: the minor phrase at 1/10 by its key is bit-identical to `PJ_PIANO_MIDSTRIKE=10`). On the Yamaha
"50 Greats" files: minor and 1/10 Mondschein (C# minor), Für Elise (A), Valse 64-2 (C#), Revolutionary (C); major and
1/8 Träumerei (F), the C major Prelude, Nocturne 9-2 (Eb), Clair de lune (Db), Liebestraum 3 (Ab), the Turkish March (A
major), The Entertainer (C), the Raindrop prelude (Db major read as Ab major: 1/8 either way), the Pathétique's Adagio
(Ab, read as Eb major: 1/8). Wrong: the Fantaisie-Impromptu (C# minor, its long Db major middle) read as Ab major, 1/8.

**The place per note, C (`PJ_PIANO_STRIKENOTE` 1; off until heard).** Each note of a grand part in the middle: its
partials at each candidate place (1/7, 1/8, 1/10, 1/12 and the piece's own; sin(n pi x) over a struck string's n^-1.5,
rolled off over 4 kHz, stiff, the same power at each place since they are played level-matched) against every partial of
the notes sounding at its start in every part (weighted by velocity and by how long they have sounded, e^(-t/1.5 s)) and of
those starting within the next beat (half, less the later): Sethares' fit of Plomp and Levelt's curve, summed. The least
rough place, if more than 2 % under the key's present one (`PJ_PIANO_STRIKEHYST`), and only where the harmony at the key
(its sounding pitch classes) changed since its last note: a repeated note keeps its colour (`PJ_PIANO_STRIKESTEP` 1: one
step a change). Not where the setting is dissonant (a second, seventh or tritone among its pitch classes: the key keeps its
place), nor in a piece the director reads as jazz, blues or rock: there the roughness is the music's. Planned once before
the piece (2-170 ms for a whole Chopin piece), the excitation recomputed only for a struck key whose place changes; the
per-sample loop untouched.

The roughness itself (one note against a triad's other notes at 1/8, the sum at each place over its sum at 1/8):

| note in its chord | 1/7 | 1/8 | 1/9 | 1/10 | 1/12 |
|---|---|---|---|---|---|
| C4 in A minor (A3 C4 E4) | 0.994 | 1 | 1.004 | 1.007 | 1.008 |
| A3 in A minor | 0.985 | 1 | 1.015 | 1.025 | 1.036 |
| C4 in C minor (C4 Eb4 G4) | 0.983 | 1 | 1.016 | 1.027 | 1.041 |
| C4 in C major (C4 E4 G4) | 0.968 | 1 | 1.029 | 1.052 | 1.082 |
| G3 in G major (G3 B3 D4) | 0.976 | 1 | 1.023 | 1.039 | 1.059 |
| D3 in D minor (D3 F3 A3) | 0.986 | 1 | 1.014 | 1.022 | 1.030 |

The differences are small (1-8 %), always the same way (1/7 the smoothest, 1/12 the roughest), and larger in major than
in minor. Two things give it: the brighter places put more into partials 2-6, where most of the rubbing is (a major
third's 5th against 4th partial, ~10 Hz apart at C4); and 1/7 takes out the 7th partial, the one furthest from equal
temperament (31 c flat of a minor seventh), Helmholtz's own reason for a strike near 1/7-1/9. Scored by the notches alone
(the comb's shape between them flattened: `PJ_PIANO_STRIKESCORE` 1) the places differ by under 0.6 %, 1/7 again the least
rough. The 10th partial is ~35 dB under the fundamental; its rub on a minor third is not what the sum hears. So the per-note
choice leans to 1/7 (in a minor piece from the piece's 1/10): Für Elise's first part 317 notes at 1/7, 206 at 1/10 (201 in
a dissonant setting left), the left hand 254 / 34; Träumerei 107 / 68 1/7 / 1/8; Nocturne 9-2 563 / 143; Mondschein none
(the director reads its triplets as swung jazz: the style limit); 5-38 changes of place a part. What the ear calls fitting
may be the body (B's 1/10), not the roughness (C's 1/7): the pair is for the owner.

**Sixteen places, 1/5 .. 1/20 (2026-12-07).** The owner: "try 1/N where N is [5..20] for spectral matching", then
"some bias in spectral selection should favor the more rich spectra, because those are going to be less favorable from
the information point of view, but can still sound more interesting". The per-note choice (C) now weighs every 1/n, n 5
.. 20 (`PJ_PIANO_STRIKESET=old`: the first four), each level-matched by its rows (`tools/pianotrim.py --attack -j N`; at
C3-A4 and velocities 24-104 within 0.5 dB, rms 0.1-0.2). At the same velocity, against 1/8: 1/5 partials 2-4 -4 dB,
partial 5 -40..-70 dB, the centroid at A4 v80 491 Hz against 552; 1/20 partials 2-4 +5..+9 dB, 5-15 +5..+13, the centroid
844 Hz, a soft blow 5 dB quieter (its row plays C4 v8 at v23). Pitch within 0.1 c, the decay unchanged, no instability
at either end (the model has no contact-time readout; a far place's longer contact is not checked). The roughness alone
is almost straight in the spectrum's richness: over eight Yamaha pieces 1/5 took 80 % of the notes. So the score is
r - w q + p log2(n / base)^2: r the roughness over the piece's place's, q ln(the effective number of partials, e^ their
powers' entropy, over the piece's place's), w `PJ_PIANO_STRIKERICH` 0.5, p `PJ_PIANO_STRIKEPRIOR` 0.1 (a bowl: with w
alone the straight score jumps to 1/20). The distribution: 1/5 5 %, 1/6-1/7 7 %, 1/8 32 % (most in dissonant settings,
kept), 1/9-1/10 6 %, 1/11-1/13 40 %, 1/14-1/15 9 %, 1/16 and over none; 1/5 now taken only where it removes 23-30 % of the
roughness (a tempered third's rubbing 5th partial). `PJ_PIANO_STRIKESTEP` with the sixteen: a reach in x
(`PJ_PIANO_STRIKESTEPRATIO` 1.25), not a step in n. `PJ_PIANO_STRIKESTATS` 1: the means and the places taken.
`PJ_PIANO_STRIKELOG` (on live, off in renders, 1 everywhere): each key down, its place and why ("grand C4 v55 strike 1/12
chosen, moved", "kept: dissonant setting", "kept: harmony unchanged", "kept: jazz, blues or rock, no choice"). Off by
default as before; not heard yet.

**The range 1/8 .. 1/24 (2026-12-07).** The owner: "hammer can be 1/8..1/24 spectral choise (let's make denominator range
as PJ_ parameters)". `PJ_PIANO_STRIKEMIN` 8, `PJ_PIANO_STRIKEMAX` 24: every whole n between. Rows for 1/5 .. 1/32
(21-32 made the same way); a knob past them plays the end row. With 1/8 the lower end the roughness alone takes it
(97 % of the notes), and the bowl round 1/8 would pull to the edge: the bowl's centre is now `PJ_PIANO_STRIKECENTRE`, the
piece's place if the key chose one (`PJ_PIANO_STRIKEMODE`), else 1/12; w 0.4, p 0.1. Over the eight pieces: 1/8 19 %
(with the dissonant settings' kept notes), 1/9-1/10 3 %, 1/11-1/13 22 %, 1/14-1/17 50 %, 1/18-1/19 7 %, 1/20-1/24 under
1 %. The far end is stable and in tune (C4, A4: within 0.13 c of 1/8, the decay unchanged); the contact shortens as the
place nears the end (C4: 4.21 / 3.00 / 2.29 ms at v40 / 64 / 100 at 1/8, 3.96 / 2.65 / 1.94 at 1/12, 3.73 / 2.19 / 1.46
at 1/24: the reflection from the near end comes back sooner); a soft blow at 1/24 is 6 dB quieter at the same velocity,
partials 2-4 +6..+11 dB, 5-15 +7..+19 (the rows play it louder).

**The middle hammers heavier, by default (2026-12-07).** The owner: "we need to get the C4 domain plastic hammers to sound
more realistic, perhaps with a bit more weight on them, let's add 10 % weight in that area, and 2 % harder hammers".
`PJ_PIANO_MIDMH` 1.1 and `PJ_PIANO_MIDMHFELT` 0.2078 (the felt x 1.1^0.2078 = 1.02) by default, over the middle's span
(pianoMidStrikeShare: fully D3-A4, in from A2, out by F5; C4 near its centre); `PJ_PIANO_MIDMH=1`: as before. The keys
played by their refitted row (kPianoMidMhVel, against the light hammers): levels within 0.25 dB at D3-A4, velocities
24-100 (the same velocity untrimmed +0.25..+0.41 dB at C4). At C4, level-matched: contact 4.08 -> 4.23 ms at v40, 2.92
-> 3.02 at v64, 2.21 -> 2.33 at v100 (peak force +6 %, +4 %, +1 %; `PJ_PIANO_CONTACTLOG` 1 prints each blow); partials
2-4 -0.9 dB at every velocity; partials 5-15 -15 dB at v40 (p5 -44 -> -57, p6 -42 -> -65 dB under the fundamental),
-1.4 at v64, -0.6 at v100: a soft blow much rounder above the 4th partial, louder ones a little darker. The strike-place
rows compose with it (1/5, 1/12, 1/20 against 1/8 with the heavier hammers within 0.6 dB but D3 v24, -1.4..-1.6).
Listening: `listen/1207/strike/midhammer-{before,after}.wav` (Für Elise 0-45 s), `midhammer-traumerei-*.wav`.

**The "plastic" attack, D.** Each a knob, off; each level-matched by its own rows (the same tool).

1. *A graded nap* (`PJ_PIANO_NAPGRADE` g, `PJ_PIANO_NAPLAYERS` 6, `PJ_PIANO_NAPCENTRE` c): the nap not one loose layer
   that is suddenly flat, but six equal layers, each deeper one stiffer, geometrically over g (the felt hardening smoothly
   from the surface down: no corner where the nap is fully pressed), with the one layer's stiffness at the share c of
   the way (0.5: the middle layer's, the surface 1/sqrt(g) as soft, the deepest sqrt(g) as stiff; 1: the deepest's, every
   layer as soft or softer). In the grand's composite felt (the hereditary one, relaxMix 1). Fully over the same middle.
   g 8, c 0.5: velocity 40 partials 2-4 +1.5..+4.5 dB (D3-A4), 5-15 -3..+3, 1-4 dB louder at the same velocity, the force
   peak +5-9 %; velocity 64 and 80 within 1 dB (partials 5-15 at D3 -2.4). g 8, c 1: velocity 40 partials 2-4 +5.5..+10
   (C4 -23 -> -13 dB), 5-15 +8..+21, 2.5-8 dB louder, peak +12-48 %; 64 +0.7..+1.5 and +1.4..+4; 80 under +1. With the
   surface at the old stiffness and the deeper layers harder (c 0, tried): the soft blow shorter (contact x0.8) but the
   mezzo-forte duller (partials 5-15 -5..-12 dB at velocity 64: the stiffer layers, never flat, round the string's
   reflections out of the force), not kept. Contact unchanged within 3 % (c 0.5).
2. *Heavier middle hammers* (`PJ_PIANO_MIDMH` m, the felt with them x m^`PJ_PIANO_MIDMHFELT` (5), fully over the middle):
   at 1.10 (felt x1.6) the same velocity 0.4-0.9 dB louder, the force peak +7-11 %, contact +1-3 %, partials 2-4 -0.2..
   -0.8 dB at 64-80, +0..+1.3 at 40, partials 5-15 at a soft blow -2..-6 (C4, E4), else within 1.3. Without the harder
   felt (1.05, 1.10, 1.15 alone): the same but partials 5-15 at velocity 40 down to -12..-14 dB at C4 (1.10, 1.15). In
   this model a heavier hammer is a longer, rounder blow: more fundamental, not more body.
3. *The three strings met unevenly* (`PJ_PIANO_UNEVEN` u, the whole grand): each string of a key its own distance from
   the hammer's face, 0 .. u x 0.1 mm (`PJ_PIANO_UNEVENGAP`), the nearest at none, and its own felt, x 1 +- u x 8 %
   (`_UNEVENHARD`), drawn by an Rng seeded by the key: ~50-100 us between the strings' blows at a mezzo-forte. Small:
   levels within 0.1 dB, contact +0-4 %, partials 5-15 at A4 -0.6..-2.3 dB, elsewhere within 0.3.

**Levels, cost, tests.** The rows (`src/pianostriketrim_data.h`, `tools/pianotrim.py --attack`: each change against the
grand as it plays, keys A#2-E5, 16 velocities, the strokes every 6th, the softer graded nap's every 3rd) keep each key's
A-weighted level (0-2.5 s, dry) at C3-D5 and velocities 16-120 within: 1/7 0.3 dB (rms 0.08), 1/9 0.4, 1/10 0.9 (A4 at 16;
else 0.5, rms 0.18), 1/12 0.6, the graded nap 1.0 (D3 at 40; rms 0.19), the softer graded nap 1.0 (rms 0.24: its soft end
steep), heavier hammers 0.7, uneven strings 0.7 (rms 0.12). The phrases below within 0.5 dBA of 1/8 (the minor at 1/12
-0.46), their share above 1 kHz +1.5 dB at 1/10 and +2.8 at 1/12 (minor), -0.5 at 1/7. Cost: none per sample (the same
solve; the graded nap's six exponentials only while the felt touches); a place changed at a note-on recomputes its strings'
couplings (three strings, ~100 modes); the plan before the piece 1-170 ms; 45 s of Für Elise with the per-note choice
74.6-77.1 s of CPU against 75.9-76.0 without (the machine's noise). Tests (`tools/test.py piano`): the place set at a note
bit-identical to the place built (a minor phrase by its key at 1/10), a major phrase at 1/8 bit-identical, the keys' levels
at 1/10 within 1 dB (0.8, unweighted).

Listening (`listen/`, all off by default): A: `grand_strike_{minor,major}_1-{7,8,9,10,12}.wav`, an A minor and a C major
phrase around middle C (chords mp under a melody mf, 0-32 s), level-matched. B and C: the first 45 s of Für Elise
(`grand_strike_elise_{off,bykey,bynote}.wav`: by its key 1/10; per note on top of it, 52 of the right hand's 131 middle
notes and 47 of the left hand's 54 to 1/7) and of Träumerei (`grand_strike_traumerei_{off,bykey_major7,bynote}.wav`: F major at 1/8 is the default,
so its pair is the other major candidate, 1/7; per note, 54 of its 124 middle notes in these 45 s at 1/7, the rest 1/8). D:
`grand_attack_{attack_notes,phrase}_{base,napgrade,napgrade_soft,heavier,uneven}.wav`: C3 E3 G3 C4 E4 G4 C5 at velocity
40 (0.5-14 s) and 64 (15.5-29 s); the middle-C phrase of section 9. Not heard yet.

## 11. The Steinway D's strike places, the A3-C5 felt, sub-hammers (2026-12-07)

The owner, after the per-note chooser: "let's copy the striking positions from a real steinway D -- the optimization is
not working out that well". Then: "hammer felt could be 2 % harder from A3 upwards until C5 or so". Heard on MIDI files
with both: "this made the piano to sound better on midi files". Both are defaults.

**The places (`PJ_PIANO_STRIKETABLE`=steinwayd, the default; =flat, or `PJ_PIANO_STRIKE` set: the old 1/8 everywhere;
`src/pianostriketable.h`).** No per-key measurement of a Steinway D's strike line is published that we found (Steinway's
own data, PTG archives, Conklin, Askenfelt, Chabassier). Measured or stated:
- The D's speaking lengths: the model's own (`concertScale`) are Chabassier and Duruflé's Steinway D table (INRIA RT-0425,
  2012, appendix A: fitted to six strings measured on a D, D#1 C2 F3 C#5 G6 C7; C1 2007 mm, C4 657, C8 by the model 49).
  Their model strikes at xH / L = 0.120 on every note (a model parameter, not a measurement).
- Conklin ("Where should the hammer strike?", KTH Five lectures on the acoustics of the piano): a little under 1/8 in the
  bass, decreasing gradually to about A4 (key 49), then quickly; C8 in the best modern grands 1/12 .. 1/17, set note by
  note for the most loudness; his patent (US 4,674,386): conventional 1/7 .. 1/9, the extreme treble "as small as 1/20".
- Wessell, Nickel and Gross (key and action scale stick from the strings at the strike line): grands 1/7 .. 1/9 in the
  lower half, 1/8 the commonest; note 88 ~2.4 mm from the V-bar (~1/21 of a 51 mm string).
- Pianotech list (2008, "Unstringable C8"): Steinway C8 speaking lengths ~51 mm (M 50.8, S 57, A 46).
The table: A0 .. A4 0.120 (Chabassier's D; Conklin's "a little under 1/8"); C8 1/17 (Conklin's range at its small end,
between McMorrow's 0.064 and WNG's ~1/21; 2.9 mm on 49 mm); A4 .. C8 interpolated in log x by key: C5 1/8.8, C6 1/11.0,
C7 1/13.7, C8 1/17.0. Each key's damper moved with its hammer. Every key level-matched against the flat 1/8 by its row
(`kPianoTableVel`, `tools/pianotrim.py --table`, `PJ_PIANO_TABLETRIM`): at A0 .. C8, velocities 40 and 80, within 0.13 dB.
Against flat, the same level: A0 .. A4 partials 5-15 +0.3 .. +0.8 dB (0.120 for 0.125), else alike; C5 v40 partials 2-4
-2.2; C6 v80 partials 2-4 +5.7, 5-15 +2.3; C7 v40 -3.6 / -1.0; G7 and C8 partials 2-4 -3 .. -12 dB (8-16 kHz); the
centroid in the top octave +30 Hz. The treble's forte needs a softer stroke (C8 v127 played at 91: the place nearer the
end gives more), its soft end a harder one (C8 v8 at 18). Pitch within 0.11 c, the decay unchanged. Contact shorter in the
treble: C6 0.75 against 0.85 ms (v80), C7 0.69 / 0.75, C8 0.40 / 0.40 at v80, 0.29 / 0.33 at v120. The felt's footprint
(the model's raised cosine, 7 mm across at C8) reaches past the capo bar beyond 1/14 at C8 (half its width at 2.9 mm:
1.75 mm from the end at half height): the model projects it on the modes, no geometry breaks; noted, not limited. The
chooser (PJ_PIANO_STRIKENOTE), when on, takes each key's table place as its base; 1/8 by the key (STRIKEMODE) leaves them.

**The A3-C5 felt (`PJ_PIANO_A3C5FELT` 1.02; 1: off).** The felt x 1.02 fully A3 .. C5, in smoothly from E3, out by E5, on
top of the middle hammers' work (MIDHARD, MIDMH). At C4, E4, A4, C5 (24-104) the level moves under 0.05 dB and partials
5-15 under 0.1 dB: no row is needed (the fitted ones were the grid's noise at the soft end, not kept). In this model 2 %
is a very small change.

**Sub-hammers, an experiment (`PJ_PIANO_SUBHAMMERS` "2,4,10", off).** The owner: "we could try steinway + a subhammers at
1/2, 1/4 and 1/10 -- to see how more excited string would behave". Each a felt hammer of its own (`Piano::subHammers`:
Hunt and Crossley's felt, the main one's K and p, mass x `PJ_PIANO_SUBHAMMER_MASS` 0.25, thrown at the main speed x
`_SPEED` 1, `_MS` 0 later), on the key's strings' modes at its place (couplings as `Piano::setStrike`'s), solved a string
at a time each sample. Against the Steinway D alone: C2 +1.8 / +0.8 dB (v64 / v100), partials 2-8 -2 .. -13 dB against
the fundamental (the 1/2 hammer feeds the odd ones, the fundamental most); C4 +1.0 / +1.7 dB, partials 3-16 +5 .. +18 dB
(the knock +4.9 dB at v64); C6 -2.7 / -0.6 dB, partials 2-16 +2 .. +17 (v64), up to +39 at v100. Pitch and decay unchanged;
the main hammer's contact +0-7 %. Not level-matched.
Listening (`listen/1207/strike/`): `{elise,traumerei,fantaisie}-{steinwayd,flat,steinwayd-sub}.wav`,
`notes-steinwayd{,-sub}.wav` (C2, C4, C6 at 64 and 100, 3.5 s each).

## 12. The middle's firm core under a soft crown, and the board at C4 (2026-12-07/08)

The owner, still on the "plastic" C4, with a technician's account of a Steinway D's voicing: a plasticky middle is a hard
crust over soft shoulders; soften the crown, firm up the felt under it, and do not voice C4 alone (F3-F4 together). Of
the trial notes (C4 at velocity 30-90, unmatched), "E_core3_grade and D_core3 seemed to have more of the kind of sound
that I'm looking for, but unsure": both the felt x3 with the nap left as it was before section 9 thinned it.

**What C4 is (velocity 70, dry).** Contact 5.1 ms at velocity 20, 3.5 at 50, 2.7 at 80, 2.0 at 127 (the
`PJ_PIANO_CONTACTLOG` blows): not short. Partials against the fundamental: the 2nd -40 dB at velocity 30, -11 at 70;
partials 8-14 -35 at 70. The strings' force on the bridge (`PJ_PIANO_FORCEDUMP`) has the 2nd at -2 and 8-14 at -22:
the board and microphones take the rest. Through the keys the force darkens steadily from F3 to A4 (partials 8-14 -15
to -38 dB at velocity 70: the middle's felt work, sections 9-11), and the board adds a dark tilt at B3-E4 only (-7 to -14
dB for 8-14 against the force, where G4 and A4 get none).

**The board (`tools/pianoboard.py`).** Alone, the bridge points C4-F#4 pass their fundamental 5-8 dB over the 1.5-5 kHz
band, the keys around ~2 dB: the resonances at 269, 320, 352 and 410 Hz move strongly under them, where the bridge
crosses the board's middle (as a D's C4 does: "near the central belly ... low-order, high-compliance board modes").
Unmoved by sugar-pine ribs (8.2 GPa, 360-400 kg/m^3, against 10 GPa / 400), by broadening the plate's resonances from 120
or 170 Hz (`EVEN_FROM`, 250), and little by half of the radiation's make-up below ~1 kHz (`RAD_POWER` 0.5: C4's partials
8-14 +3 dB, the keys' levels down 3.5-7 dB unevenly; the make-up of section 4's "too much odd partials" fix). Kept as
it is. Tools for trying a board: `tools/pianoboard.py -set NAME=VALUE -binary FILE` and `PJ_PIANO_BOARDFILE=FILE`
(`src/piano.cc` grandDesign; a file of today's board renders as the built-in one).

**Built (`PJ_PIANO_MIDCORE` s, off by default; `src/pianoinst.cc` midCoreOf).** Over the hardened middle
(pianoMidHardShare: fully G3-A4, in from A#2, out by F5), on top of section 9: the felt x `PJ_PIANO_MIDCOREK`^e (1.5)
and the nap x `PJ_PIANO_MIDCORENAP`^e (sqrt 2), e = s x the share. s = 1 is the "core3" heard (felt x3, the nap as
before section 9; bit-identical to `PJ_PIANO_MIDHARDK=3 PJ_PIANO_MIDHARDNAP=0`); s = 2 the felt x4.5, the nap 1.41 x
as deep as before. Each key played by the stroke that keeps its level: `kPianoMidCoreVel`, `kPianoMidCore2Vel`
(`src/pianostriketrim_data.h`, `tools/pianotrim.py --attack --only kPianoMidCoreVel,kPianoMidCore2Vel --step 3`):
D3-A4 at 24-100 within 0.65 dB, but G3 at 24-40 with s = 2 1.0-1.3 dB under (the rows, fitted against the lighter
hammers, compose loosely there). Level-matched, the core is rounder, not brighter: C4 at velocity 64 partials 2-4
-8.8 / -9.7 / -11.4 dB (s 0 / 1 / 2), 8-14 -37 / -40 / -47; at 100 alike within 2 dB; G3 at 64 8-14 -23 / -26 / -31.
The section-9 crown, thinned, was the glassy part.

Listening (`listen/1208/midcore/`, each set within 0.05 dBA): `notes-core{0,1,2}.wav` (C3 E3 G3 C4 E4 G4 C5 at velocity
40, 0-10.5 s, then 70), `elise-core{0,1,2}.wav`, `traumerei-core{0,1,2}.wav` (45 s each). Not heard yet.

**By the key (2026-12-08).** The owner, after the core's physics: "core1.5 at c4 and core0.8 at c5 -- or something like
this". `PJ_PIANO_MIDCORETOP` t: s at C4 and below is `PJ_PIANO_MIDCORE`, at C5 and above t, linearly by key between
(unset: s everywhere, bit-identical); the key's rows by its own s (1.5 halfway between the two rows). With 1.5 -> 0.8 the
keys C4-D5 at velocity 40 and 70 are within 0.3 dB of the default, the pieces within 0.12 dBA. Listening: core 1.5
(flat) and 1.5 -> 0.8, `notes-core{1.5,1.5to0.8}.wav`, `elise-`, `traumerei-`; `scale-core{0,1.5,1.5to0.8}.wav` (C4 D4
E4 F4 G4 A4 B4 C5 D5, 1 s each, velocity 40, then 70).

**On up the treble (2026-12-08).** The owner: "the higher notes could go to lower core number, let's try to 0.3 for G5".
`PJ_PIANO_MIDCOREHIGH` h: s from C5's to h at G5, held above (unset: C5's); the core no longer fades out with the
hardening by F5 but runs by its curve to C8 (in from A#2 as before), so 1.5 -> 0.8 now holds 0.8 above C5. Its rows reach
C8 (`kPianoMidCoreLo` 45 .. `kPianoMidCoreHi` 108, `tools/pianotrim.py --attack --only kPianoMidCoreVel,kPianoMidCore2Vel
--step 3`): C4 .. C7 at 40 and 70 within 0.5 dB, the pieces +0.11 / +0.01 dBA. Above C5 the felt is already hard and its
nap thin: G5's partials move by under 1.5 dB between s 0, 0.8 and 0.3. Listening: `treble-core{0,1.5to0.8,1.5to0.3}.wav`
(C4 E4 G4 C5 E5 G5 C6 G6 C7, 1 s each, 40 then 70), `elise-core1.5to0.3.wav`, `traumerei-core1.5to0.3.wav` (the
`-core1.5to0.8` pieces rendered again with 0.8 held).
Then "try from core1.8 (C4) to core0.55 (G5+)": one straight line, `PJ_PIANO_MIDCORE=1.8 PJ_PIANO_MIDCORETOP=1.0105
PJ_PIANO_MIDCOREHIGH=0.55` (C5 on the line); levels as above (keys within 0.4 dB, pieces +0.13 / +0.02 dBA).
Listening: `{notes,scale,treble,elise,traumerei}-core1.8to0.55.wav`.

**The default (2026-12-08).** The owner: "let's make this default for now". 1.8 at C4, 1.0105 at C5, 0.55 at G5 and above
(`kPianoMidCoreDefault`, `_TopDefault`, `_HighDefault`, `src/pianostriketrim_data.h`); bit-identical to the trial render.
`PJ_PIANO_MIDCORE=0`: none (TOP and HIGH follow it unless set), bit-identical to before. The trim tool fits every attack
row against the grand without it (`light`: PJ_PIANO_MIDCORE 0). Tests (`piano`, `bright_piano`, `half_pedal_grand`,
`doubled_piano`, `electric_grand`): all pass but two that fail without the core too: the bright piano "a shade brighter"
(its C5-D6 -0.4 dB against the grand at 60, needing >= 0; -1.1 without the core) and its real-time margin under load.

## 13. The middle's harder core reached sooner, D3 to G#4 (2026-12-11)

The owner: "the piano sounds still a bit plasticy roughly from D3 to Ab4, we might want to have more overtones in this area
-- perhaps harder core in the hammers". In the model the felt under the nap is already far stiffer than the strings let it
matter: the felt x 2-63 at C4 (`PJ_PIANO_MIDCOREK` 2 .. 10) moved the bridge force's partials 8-14 by 1-4 dB and the
contact by 0.1 ms (3.19 -> 3.08 ms at velocity 70); its hardening (`PJ_PIANO_COLOUR` 3), its pivot (1 N) and the felt's
relaxation (`PJ_PIANO_RELAX` 0.5) under 1 dB. Without any nap the contact is 1.7 ms at 40-100. As on 2026-11-24 (the
brilliance, `PJ_PIANO_BRILL`): it is the nap that holds the middle's overtones back, so a harder core is heard as the nap
packing onto it sooner. (The heads' shape, the footprint's raised cosine 24 mm at A0, 18 at C4, 12 at C6, 7 at C8, filters
first near partial 70 at C4: not this.)

**Built (`PJ_PIANO_MIDREACH` r, 1: none; `src/piano.cc`).** From the brilliance's moderate blow (0.9 m/s, fully from 1.8)
the nap's depth x r more, by the key's share (fully D3 .. G#4, in from C3, out by C5); the soft blows' round core
(section 12) as it was. Each key played by the stroke that keeps its level: `kPianoMidReachVel` (r 0.5), `kPianoMidReach2Vel`
(r 0.25), by s = log r / log 0.5 (`src/pianostriketrim_data.h`, `tools/pianotrim.py --reach`, fitted against the grand with
every other row on and applied before them; `PJ_PIANO_REACHTRIM` 0: none). Keys within 0.4 dB but F3 (-0.9 at 40, +0.7
at 55 with r 0.25).

Level-matched, partials 8-14 against the fundamental (radiated, dry; r 1 -> 0.5 -> 0.25):

| key | velocity 55 | velocity 70 |
|---|---|---|
| D3 | -25 -> -17 -> -14 | -13 -> -8 -> -5 |
| F3 | -38 -> -28 -> -23 | -22 -> -16 -> -13 |
| A3 | -54 -> -40 -> -35 | -34 -> -27 -> -26 |
| C4 | -63 -> -50 -> -43 | -44 -> -38 -> -34 |
| E4 | -55 -> -47 -> -44 | -43 -> -38 -> -36 |
| G#4 | -45 -> -42 -> -40 | -38 -> -35 -> -34 |

Velocity 40 (played softer by the rows) 1-5 dB rounder; 100 within 2 dB. Listening (`listen/1211/midreach/`, each set
within 0.001 dBA): `notes-reach{1,0.5,0.25}.wav` (D3 F3 A3 C4 E4 G#4 and a chord at velocity 55 from 2 s, then 70),
`elise-`, `traumerei-` (45 s).

**The default (2026-12-11).** The owner: "reach0.5.wav is ok". `PJ_PIANO_MIDREACH` 0.5 by default (`kPianoMidReachDefault`,
`src/piano.h`); 1: as before.

## 14. The physics review (2026-12-18)

**The hammers round C4 heavier by grams (2026-12-24).** The owner: "the piano could have heavier hammers around the middle
C, perhaps 1 g heavier, make the impact fade out towards the bass, something like E2 is very good, and A5 and above doesn't
need adjustment in weight"; heard at 1 g (the prelude BWV 846, bars 1-6, level-matched): "it is great, but make it 0.8
grams, and make another 0.6 grams one octave below but don't touch the weights below E2", then "roughly 0.03 grams at E5,
and smooth otherwise"; that curve against the grand without it: "B much better" (2026-12-24). `PJ_PIANO_MIDADD` (kg at C4, 0.8e-3; 0: as before, byte-identical), on top of `PJ_PIANO_MIDMH`:
+0.8 g at C4 (9.2 -> 10.0 g), 0.6 g at C3, 0.03 g at E5, none at E2 and below nor at A5 and above, a monotone cubic
between (pianoMidAddShare), added after the treble's scaling (PianoKey::mhAdd). Each key keeps its level by its row
(kPianoMidAddVel, `PJ_PIANO_MIDADDTRIM`; `tools/pianotrim.py --midadd`), applied before the others: within 0.3 dB of before
from velocity 56 up. At 8-40 the level is weighed against the stroke's move (5 steps as 1 dB): the grand's level is nearly
flat over 16-32 on C#3-F#3 and F4-F#4, and the level alone sent two velocities to one stroke; error 0.19 dB rms, at most
1.3 dB (D#3 at 32). At C4 with 1 g, level-matched: at 64 and 100 the fundamental +0.4 dB, most partials over it 0-2 dB
weaker; at 40 partials 2-4 +2..+6 dB, 6-7 -6 dB.

A review of the model as wave physics: the string-board exchange (`in_` / `out_`) checked exact against the bridge loss
(T / L) Re Y to 1-10 % at C4-C7, converging with the sample rate. Six corrections, each heard as an A/B pair by the
owner, B better every time (`listen/piano-review/`), then carried to the bright piano and the upright:

- **The board's lowest resonances damped as computed.** `tools/pianoboard.py` made the patches' air up to full radiation
  for the microphones and then counted that made-up air as loss: the 77 Hz resonance's loss factor 0.72, as computed
  0.051 (the fine grid agrees). `RAD_LOSS_MAKEUP` 0; the bright board's 0.76 and the upright's 1.07 likewise to 0.05.
- **Reciprocal sympathy** (`PJ_PIANO_LEVELOUT`): the keys' levels (`lenGain`, up to +9.7 dB at A0) had scaled a key's
  push on the board and, inverted, its intake: key i drove key j by lenGain_i / lenGain_j. Now a second board driven by
  the levelled pushes is the one heard; the strings meet the first.
- **The glide spares stiffness** (`PJ_PIANO_GLIDESTIFF`): df_n / f_n = (dT / 2T) / (1 + B n^2).
- **The damper's grip off the bridge** (`PJ_PIANO_GRIPOFF`): the felt's force is the damper's, not the bridge's.
- **Unisons and polarisation:** the tilt 0.4 had made an aftersound the locked unisons (0.08-0.03 c) did not; now the
  blow 0.1 off the vertical, the unisons 12 x wider (~1 c bass, 0.36 c top), each string met unevenly (`PJ_PIANO_UNEVEN`).
  The 1-4 kHz partials still fall at 14-20 dB/s (recorded 17-30); at 6 x they fell at 23-38.
- **No blow vowels** (`PJ_PIANO_VOWEL` 0).

The levels kept: the grand's strings x `PJ_PIANO_REVIEW_DB` (-1.9), the upright's `PJ_UP_REVIEW_DB` (-3.9); the bright
piano came out as loud. `PJ_UP_REVIEW=0`, `PJ_BRIGHT_REVIEW=0`: those two as before (their boards stay the new ones).

**Open: the felt is a wall.** `PJ_PIANO_FELTLOG=1` prints each key's effective exponent dln F / dln d, nap and felt in a
row: 20-33 at C3-C4 for 10-40 N a string (measured felts: about 2-4). The nap saturates within a few newtons and the core
under it gives ~0.2 mm more up to 40 N; the middle's hardening layers are not the cause (14-19 without them). Likely
under the "plastic" middle (sections 9-13); re-voicing it as one smooth power law waits for the owner.

## 7. Sources

- Russell, The piano hammer as a nonlinear spring: https://www.acs.psu.edu/drussell/piano/nonlinearhammer.html
- Conklin, The hammers (Five lectures on the acoustics of the piano): https://www.speech.kth.se/music/5_lectures/conklin/thehammers.html
- Conklin, Where should the hammer hit the string: https://www.speech.kth.se/music/5_lectures/conklin/whereshould.html
- Askenfelt and Jansson, Voicing: https://www.speech.kth.se/music/5_lectures/askenflt/voicing.html
- Askenfelt and Jansson, The nonlinear hammer: https://www.speech.kth.se/music/5_lectures/askenflt/nonlinea.html
- Askenfelt and Jansson, Hammer resonances: https://www.speech.kth.se/music/5_lectures/askenflt/hammres.html
- Weinreich, The coupled motion of piano strings: https://www.speech.kth.se/music/5_lectures/weinreic/strings.html , https://www.speech.kth.se/music/5_lectures/weinreic/mistuned.html , https://www.speech.kth.se/music/5_lectures/weinreic/motion.html
- Igrec, Voicing (sample chapter of a technician's textbook): https://www.pianosinsideout.com/voicing.pdf
- Technicians' forum thread, Chasing the tonal gradient (2025): https://my.ptg.org/discussion/chasing-the-tonal-gradient
- Piano technicians' guild, Voicing: https://www.ptg.org/teacher-resources/caring-for-a-piano/voicing
- Chang, Fundamentals of Piano Practice, voicing and the soft pedal: https://fundamentals-of-piano-practice.readthedocs.io/chapter2/CH2.7.html , https://fundamentals-of-piano-practice.readthedocs.io/chapter1/ch1_procedures/II.24.html
- Patent, a method for judging the state of hammer felt: https://image-ppubs.uspto.gov/dirsearch-public/print/downloadPdf/5423241
- Kartofelev and Stulov (VITA 2010), with Stulov's fit to a whole set of unvoiced Abel hammers (Q0, p, alpha and the mass per key; section 9): https://www.tud.ttu.ee/web/dmitri.kartofelev/publications/VITA2010.pdf
