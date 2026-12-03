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

Open: `tools/test.py upright` "notes clear" fails at C1, clarity 0.52 (0.61 before; 0.6 asked): the
hereditary felt brightens C1 (+2.7 dB over 1.5 kHz at velocity 80) and the tracker reads its period less
surely; by its partials C1 is -12 c (-21 before). Not heard yet.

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
