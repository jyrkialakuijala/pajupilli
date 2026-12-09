# The bow's landing (`PJ_BOW_LAND`, on: 0.6)

The owner, 2026-12-06: "the violin teacher shows that the bow should 'land' on the string like an airplane when a new
note is started, I hear our string instruments having a bit more brutal start".

## What the start was

A new stroke: the weight first (riseForce 0.25 x the rise), the speed easing in exponentially (its acceleration
greatest at the touch). Traced on the cello's open G at v70 (PJ_SLIP_PROBE): the hair holds the string for 57-63 ms
(5.6 periods) while the bow drags it, and the first slip lets it all go: a smooth thump of ~2 ms at half the note's
steady peak, then the note at full size (-30 -> -10 dB in 1-2 ms). On the cello's and the double bass's notes the
first 3 ms peak up to 0.57 (cello) and 0.28 (bass) of the steady peak; the violin and the viola not (0.01).

## Tried

- Weight in two stages (S-curve), the bow already drawn at half speed: the hair held as long (the thump stays);
  the clean motion (Guettler: 5 periods in a row) 100-300 ms later.
- Weight lagging the speed (lead 1.5): first slip after one period (9 ms on the G), no thump, but the string slides
  on its surface 100-400 ms before locking.
- Weight tied to the speed (F = F_to (v/v_to)^p, p 0.5-1): the thump back on the cello (0.16-0.41).
- **Mode 1 (now)**, Guettler's: the speed at a constant acceleration to its own over the landing (0.6 x the stroke's
  ease-in, 15-80 ms; v < 100 only, an accent bites as before), the weight settling at the touch in two stages of
  0.41 x 3 ms to PJ_BOW_LAND_WEIGHT (0.5) of the stroke's and growing with the speed to all of it. Thump median
  0.00-0.05 (max 0.21 cello, 0.19 bass); the note grows through -10 dB at ~40 ms on the cello instead of jumping at
  ~60; the violin and viola 2-3 dB more surface sound in the first 60 ms, a little later to full level.
  Weight 0.3 / 0.7 scanned: 0.3 softer and brighter at the start, 0.7 nearer the old.

## The owner's correction (2026-12-06)

"the bow speed should be the same, the pressure is the thing that the landing controls -- the bow is like a landing
airplane touching ground gently (ground being the string)". **Mode 2 (now the default mode)**: the bow at the stroke's
speed from the touch; the weight from nothing to the stroke's over the landing (0.6 x the ease-in, 15-80 ms), a
sine-in curve (PJ_BOW_LAND_SHAPE 2; linear 0 and smoothstep 1 alike). Thump gone everywhere (median 0.00-0.01, max
0.01-0.02). The clean motion (5 periods in a row) at ~90 ms violin, ~145 viola, ~170 cello, ~270 bass, against
23/38/68/163 ms before: the light weight at full speed slips twice a period first (the airy start of a light landing).
Fixed short landings (PJ_BOW_LAND_MS): 2-4 ms thump again (0.2-0.47 on the violin: a fast string caught hard),
from 10 ms gone.

## Open

- Heard: "land2 is good" (2026-12-06): mode 2 at 0.6 on by default; PJ_BOW_LAND=0 the old start. The edge notes with the ear's wait (cello D2, bass A3, A1): "the landings are all ok for me" (2026-12-07).
- The old start's long first stick on the cello and the bass is a defect by itself, landing or not.

## The bites: martelé, collé, fouetté (`PJ_BOW_BITE`, 0 until heard)

The owner's paste (2026-12-06): martelé, a pinch at rest (pronation) then a fast pull, the weight let go at the break;
collé, a small sharp pinch and flick, the bow off; fouetté, thrown, the weight and a fast pull at the touch. Our old
start's long first stick and its one big release is the bite's own mechanism, left on without the release.

`Bass::biteNext(press, pinch, kick, acc, rel, decay)`: the weight to press x the stroke's in 2 ms at rest for pinch s
(no sound), the speed to kick x the stroke's in acc s, the weight held until the string first slips (at most 40 ms),
then let go to the stroke's in rel s, the speed back over decay s. The player (BowPlayer::start) bites an accented
(v >= 100) new stroke by its note's length (the director's cue; a key alone 0.3 s): under 0.15 s collé (1.5-1.9 x, 6
ms, kick 1.9-2.2 in 1.5 ms, release 3 ms, decay 30 ms), under 0.6 s martelé (1.7-2.2 x, 10 ms, 1.5-1.8 in 2 ms, 4 ms,
70 ms), longer fouetté (1.8-2.4 x at the touch, no pinch, 1.5-1.7 at once, 8 ms, 80 ms). PJ_BOW_BITE_KIND forces one
(tests).

- **[M]** Single notes at v115 (violin D4/A4/E5, cello G2/D3/A3; medians), the start's peak over the body, 70 % of the
  body reached, 3-8 kHz in the first 20 ms against the body's:
  violin old 1.04 / 26 ms / +0.2 dB; collé 1.69 / 3 / +3.1; martelé 1.36 / 11 / +0.5; fouetté 1.97 / 5 / -0.4.
  cello old 0.96 / 25 / -14.0; collé 1.96 / 6 / +10.2; martelé 1.76 / 13 / +8.0; fouetté 2.19 / 6 / +9.7.
  The pinch delays the sound 6 (collé) / 10 ms (martelé).
- To hear: violin_accents_{old,colle,martele,fouette}, cello_accents_*, quartet_land2 / quartet_bite (listen/1206).

## The strokes (the owner's list, 2026-12-07)

Had: détaché, legato and slurs, portato (director), unmeasured tremolo, the sounding point (sul tasto .. ponticello),
the landing, the bites (martelé, collé, fouetté), stage 2's thrown spiccato (off: stage 2 not trusted). Missing:
détaché lancé / porté, son filé as a stroke, slurred and flying staccato, Viotti bowing, brushed spiccato, sautillé,
ricochet / jeté, arpeggio ricochet, saltato, col legno (battuto, tratto), gettato, coup de talon, fingered tremolo,
bariolage played (the director only names it).

**Drawn bounce (`PJ_SPICCATO_DRAWN`, 0 until heard; `Bass::bounce`)**: on the rigid bow, the contact force drawn as
one half sine per note, peak 1.5 x the stroke's weight over half the bow's bounce period at the spiccato point
(bounceHz from the stick's spring and mass: the violin ~11.5 Hz at 0.45 of the hair), then off (the string rings);
the bow at the stroke's speed throughout. Notes faster than 0.8 x the bounce rate: sautillé, contact 0.6 of each
note's time, 1.3 x, the hair never quite off (0.1 x). Chosen for a short (< 0.16 s) detached note within 0.25 s of
the last. The first note of a passage is not bounced in -seq (no cue: the last key's length unknown).
- **[M]** violin D major at 8 notes a second: the level's dip within each note 9.2 -> 11.8 dB; at 13 a second
  (spiccato still: 75 ms > 0.8 / 11.5 Hz) 9.0 -> 7.9.
- To hear: listen/1207 violin_8ps_*, violin_15ps_*, cello_8ps_* (plain / spiccato).

## The seven (the owner: "build these seven styles", 2026-12-07; heard: "these sound ok, hopefully some of them can be used by the director or the musician for expression": on by default, chosen by the cues below)

Each its own switch, 0 until heard; with all off every render is bit-identical to before (the violin demo, the
Sarabande). Test pieces: one violin part each (scratch tools/mid, listen/1207 violin_<stroke>_off/on).

1. **Détaché lancé / porté** (`PJ_BOW_LANCE`): a separate, unaccented stroke by the director's cue: a melody's note of
   0.4 s or more porté (the weight +0.25 leaned in at a fifth of the note, the speed +10 %, eased 15 % at the end), a
   detached one of 0.12-0.4 s lancé (the speed +30 % at 15 % of the note, eased 35 % over its last quarter: a breath
   of separation, the bow not stopped). 16 lancé, 5 porté of 24 in the test.
2. **Slurred staccato, hooked stroke** (`PJ_BOW_STACCATO`): a short note (< 0.3 s) within 0.12 s of the last key's
   release, the planned bowing the same way again or the note after one 1.8 x its length (a dotted rhythm): the bow kept
   in its way and place, stopped on the string and pinched anew (1.3-1.6 x the weight, 4 ms, kick 1.3, let go in 3 ms;
   Bass::biteNext now bites at once on a string the bow is on). 8 of 16 short notes in the dotted test (the others the
   director joined).
   **Viotti** (`PJ_BOW_VIOTTI`): a note in a slur 15 velocity over the one before, or the director's accent 0.6: an
   impulse inside the stroke (the weight x 1.5 let go in 6 ms, the speed x 1.35 back over 50 ms). 7 of 16.
3. **Ricochet / jeté** (`PJ_BOW_RICOCHET`): the director's fast-run groups now for the bowed parts too (the flutes'
   tonguing groups, kCueTongue); a group's first note thrown (the drawn bounce, 1.8 x), its second and third rebounding
   lower (1.5 x 0.8, 0.8^2) in the same bow direction, slurred or not; across strings the same (an arpeggio's). 11
   throws, 21 rebounds in the triplet test; the level -4.9 dB (light bounces).
4. **Col legno** (CC 81: under 43 off, under 86 tratto, else battuto; `PJ_COL_LEGNO` forces it in tests): battuto, the
   hair kept off (no bow drawn), the wood's blow a short hard pull aside where the bow plays, let go (0.5 x a mm,
   PJ_LEGNO_BATTUTO): peaks ~1/3 of an arco note's, 15-20 dB under it; tratto, the wood's grip 0.12 x the hair's force
   (PJ_LEGNO_TRATTO_F), drawn 1.3 x faster: 6-15 dB under arco, a whisper of the pitch. (Found: under the bow the
   friction's drive replaces the finger's, and a bow held at zero force ran non-finite: so no hair at all.)
5. **Coup de talon, gettato** (`PJ_BOW_TALON`): a hard key (96 and over as the director leaves it, a piece's ff ~100;
   with a chord or an accent of 0.15), the bow retaken to the frog: a short note after 0.4 s of rest dropped there with
   the bow's own rebound (gettato: the drawn bounce at 8 % of the hair, 2.4 x), a longer one or a chord at 4 % pinched
   hard (2.6 x, 12 ms) and pulled (1.3 x back over 120 ms). 12 of 14 in the test.
6. **Fingered tremolo** (`PJ_BOW_FTREM`): two keys a major third or less apart alternating within 0.1 s: one bow (the bow
   not taken off between detached keys), the fingers alone: coming down a soft hammer at the new stop (0.15 mm), lifting
   a small pluck at the old (0.25 mm). 123 of 125.
7. **Bariolage** (`PJ_BOW_BARIOLAGE`): an alternation within 0.15 s of two notes 3 semitones or more apart, one an open
   string's: that one on its open string, the other on the string beside it; in a slur the bow rocks over and the string
   left rings on undamped. 44 crossings of 49.

Found on the way: in -play the director's dynamics leave a piece's loudest keys at ~100 (an all-ff test at level 0.5,
v99), so the bites' 100 rarely fires there: the bites now also take the director's accent 0.5.
- On by default (2026-12-07). Counted on real pieces at first (all on): the quartet's 351 strokes 98 coup de talon,
  the Sarabande 10, the Prelude's running 16ths 64 hooked: the talon now asks the director's accent 0.5 at level 0.65
  (a key alone 112), the staccato only a dotted rhythm's short note after a 20 ms gap (not the planned same way: the
  plan's slurs over keys that do not overlap are slurs), the ricochet notes within 0.11 s.

## The landing and the slip ear (2026-12-07)

The full tests found the landing tipping single long low notes: the contrabass's A3 (57) pressed to its most and read an
octave high (the string caught once a period at 220 Hz, but its 2nd partial +19.6 dB over the 1st and the 3rd -0.2: the
odd partials gone, the reader's octave), its E1 -10 c. Cause: the slip ear (BowPlayer, slipEar) hears the landing's
light start slipping twice a period, by design, as a whistle, leans in and holds the lean through the note. Now the ear
may ease a crushed string but not lean in until PJ_SLIP_EAR_LAND (0.1 s) past the landing. The ear is a held
correction: what it hears first decides where a long note settles, and the low notes tip either way with small changes
(waits 0.15: the cello's D2 at 2 s slipping once in two periods, clarity 0.58; 0.2-0.3: the bass's A1 settling 16-19 c
flat and staying so; 0.1-0.12: every note in tune, the cello's D2 at 2 s clarity 0.67). At 0.1: the strings' tests in
tune, the cello's D2 clarity the one failure. Heard pairs: listen/1207 cello_38_*, contrabass_57_*, contrabass_33_*.

## The hand keeps shaking (2026-12-07)

The owner: "the string players often vibrate a note even if it is very short, they vibrate even after the note has died
to be sure they don't stop the vibration too early". Built in BowPlayer (on by default):

- A note the director leaves without vibrato only for being short (kCueVibNear) is shaken all the same, a share of
  the depth it would have had (kCueVibWould) by the era (a new cue, kCueEra: Baroque 0.25, its passagework near plain;
  Classical 0.6; Romantic 0.8; jazz or a band 0.6), from 40 ms (the hand already moving). PJ_STRING_SHORT_VIB x (0:
  as the director says). A long note's own delay and bloom as before; the deeper of the two.
- After the bow leaves, the stopped string ringing under the finger keeps its vibrato at its depth, fading over
  PJ_STRING_VIB_AFTER (0.35 s; 0: the pitch frozen where the vibrato left it, as before).
- Heard pairs: listen/1207 quartet_vib_old/new, cello_prelude_vib_old/new.
- (A build race: another session's make compiled against director.h without kCueEra and the render threw bad_alloc;
  touching the header and building again cured it.)

## Attacks, 2026-12-08 (the owner: "there are oddities in the attacks")

- The landing was taken on every new stroke whose string was not bowed, 115 of the Prelude's 118 within 60 ms of the
  last note's end: bow changes and crossings with the bow on the strings, each softened as a bow from the air. Now
  only after PJ_BOW_LAND_GAP (0.1 s) without a note: the Prelude's landings 118 -> 3.
- A bow maker's review: the bites (martele, talon) pinched over the window's top and held the string stuck until a
  40 ms timeout, 35-50 ms near silence at v120; the pull 0.7 -> 1.1 m/s in 2 ms (~500 m/s^2). Now the pinch at most
  1.3 x the stroke's force (PJ_BITE_PINCH_MAX), held at most 8 ms (PJ_BITE_HOLD), the pull over 8 ms at least
  (PJ_BITE_ACC_MIN): the dead window ~10 ms. Pairs: listen/1208 *_attack_old/new.
- The players' evening tables (tools/bowlevels.py, src/*bowlevels_data.h) were measured on the bodies before
  2026-12-07's tuning (the felt bank, A0 by the holes, the snap, the split): the player still pushed the notes the
  old body left weak, now loud (the cello's G#2 table -5.4 dB, the new body +6). Re-measured for the violin, viola and
  cello (the contrabass's kept: pushed by its new table, E1 broke, -32 c, wobble 258 c); an open string's key played
  stopped (a bend, a vibrato) evened as its neighbours, the table measuring it open. Measured: a
  chromatic scale (0.45 s notes, v80) against its neighbours (K-weighted, +-3 notes) 2.9-3.3 dB -> 2.3-3.0 dB, the
  median step 2.8-3.5 -> 2.2-2.3 dB, the worst note 8.4-11 -> 5.5-8.3 dB. Pairs: listen/1208 *_even_old/new.
  (Body damping x2-4, PJ_BODY_STIFF_X, a luthier's suggestion: no evening; kept at 1.)
- The violin's F5 read as its octave at PJ_BANK_FEEL 0.7 and 0.35 (the string slips once a period: the radiated second
  partial at 1397 Hz over the fundamental, in the felt bank's 1-1.5 kHz hump, the luthier's review), fine with the bank
  or the beam off; the open E5 ~7 dB under its neighbours with the bank, 2.5 dB without. Pieces at 0.7 / 0.35 / 0:
  listen/1208 *_feel*.wav (the bank also lowers the level 1-2 dB). For the owner's ear.
- The hand's vibrato carried through a slur (PJ_STRING_VIB_CARRY, timed from the stroke): the teacher's review, the
  wheel's bloom drawn anew at every slurred note. A violin slur B4-C#5-D5 (0.8 s notes): the swing after the change
  2-13 c for 0.2 s -> 22-32 c. Pairs: listen/1208 *_vibcarry_old/new.
- The owner, on the felt bank in pieces: "0.1 is better than 0, but it could be lower, perhaps 0.05 would also be
  ok" (2026-12-08). 0.05 itself broke the contrabass A1 (-19 c) and the fiddle E5 (read as its octave), not
  monotonic; 0.1 clean: PJ_BANK_FEEL 0.1 the default, the four evening tables re-measured at it, the evening at most
  4 dB (PJ_ARCO_EVEN_MAX; 6 pushed open strings over: the fiddle's E5, the cello's open C and G at v120).

## Playing together, and the lighter Baroque (2026-12-09; the owner: "make the strings, including quartet more like they played a lot together, and play more lightly for baroque")

The ensemble (a quartet's four parts, the first violin leading):
- The time was already everyone's (one tempo map); what was not was the speaking. The bowed players had no early start:
  measured by tools/bowahead.py (a key after silence to its sound within 10 dB of its held level, -play), the violin and
  the viola speak in 10-25 ms, the cello in 15-25 ms loud but 45-60 ms soft. So the quartet's cello entered 30-40 ms after
  the violins. Now `bowSpeakAhead` (src/instruments.cc) starts each note that much early after a rest, half of it on a
  new stroke straight out of the last note (PJ_BOW_AHEAD_LINE 0.5), none on a slur; the earlier note let go before it.
  The quartet's entries after a rest, each part alone, dry: lag median 15/15/15/22 ms -> 0/-2/-2/-2 ms.
  PJ_BOW_AHEAD 0: as before.
- The bowings agreed (PJ_ENSEMBLE_BOWING): where two bowed parts move in the same rhythm, the follower takes the
  leader's join (slur or change) and the note lengths (the melody's part leads, else the lower channel). The quartet: 14
  notes changed. Their up- and down-bows then follow (one plan, the same strokes).
- The vibratos blend (PJ_STRINGS_BLEND_VIB 0.8, _TOP 0.95): the singers' quartet rule on long notes every bowed part
  holds together (61 in the quartet); and each note carries how much the others hold with it (kCueTogether), which
  halves the player's own rate lean and the rate's wander there (PJ_STRINGS_LISTEN 0.5): the teacher's 15 % jitter.
- Tuning: the open strings were already pure fifths and each stopped note tuned by ear to the others (src/windear.cc).
  New: the melody's expressive intonation (PJ_STRING_LEAN; kCueIntone): a semitone rising into the next note 8 c high,
  one falling 4 c low; the Baroque half of that, the Romantic x1.25. The inner parts stay with the chord.
- Balance: a string ensemble alone sets the accompaniment 2.5 dB under the foreground's line (PJ_LINE_UNDER_STRINGS;
  was PJ_LINE_UNDER's 1 dB for all).

The lighter Baroque (the director's Baroque reading, kCueEra 1):
- The metre: a written 6/8 is now compound (the time signature passed in; running eighths fooled the onset count, the
  critic's "Gigue in 3/4"), and a dotted beat under 0.8 s dances as a gigue (was 0.6 s). BWV 1007's Gigue: "compound
  metre, a gigue's weights".
- The Baroque bow (PJ_BAROQUE_BOW_STROKE): lighter towards the tip, its weight on the string falling as the contact
  moves out (PJ_BAROQUE_BOW_TIP 0.3 at the tip, as share^1.5), not pressed back as with a modern bow (the bow maker's
  "frog and tip identical"); and every separate stroke speaks and falls away, its speed 30 % lower by its end (-2.8 dB;
  PJ_BAROQUE_FALL), fully for strokes of 0.8 s or shorter, none from 2 s (Leopold Mozart 1756: each stroke dies away).
- Vibrato on passagework: none (a note under half of the shortest that gets one; PJ_BAROQUE_RUN_VIB 1: as before).
- Gut strings (PJ_GUT_STRINGS -1 by the era, 0, 1; src/bass.cc baroqueGutStrings): plain gut on the upper strings,
  silver on gut below, from gauges at A 440. The bending modulus decided it: at 3 GPa the cello's G3 (the body's wolf)
  flipped to B3 and the Prelude had 58 notes more than 50 c off against the synthetic set's 34; 1 GPa (a twisted
  string's strands) 31. The cello's D 1.90 mm (1.70 and 1.80 flipped its G3 at some bows). Levels within ~1 dB of the
  synthetic set on every key (-note).
- Not done: A = 415. A concert pitch is not one place here (the bowed strings tune from their strings, the winds and
  keyboards each their own way, keyTuning() is the maqam's and turns the ears off), so the strings alone at 415 would
  sit a semitone from a harpsichord or an organ in the same piece.
Pairs: listen/1209 quartet_before/after, cello_prelude_before/after (and _after_nogut: all but the gut), cello_gigue_before/after.

## The bell (2026-12-09; the owner on quartet_after: "many notes should be 'bell like', shortened, lightened", with notes on period practice)

The quartet is read Classical, so the Baroque stroke's fall had not reached it.
- The director (PJ_STRINGS_BELL 1; Baroque x1, Classical x PJ_STRINGS_BELL_CLASSICAL 0.8): a bowed ensemble part's
  separate strokes let go before the next, the string ringing on out of the lifted bow. Slower notes (an eighth, 0.2 s
  or more) detached, strong beats 0.16 of the note, weak 0.26; a leap +0.07, a step -0.06; accompaniment +0.05; two
  beats or longer x0.6. Running notes connected (a leap over a third 0.12). A two-note slur leaned in (+0.06), its
  second let go at 0.3 and softer (-0.08). A phrase's last note 0.25. Gap at most 0.22 s (phrase end 0.3). Inside a
  slur nothing. Not a chord's, nor a Baroque solo's (bowSolo keeps its own). PJ_BELL_LOG=1 lists the notes.
  The quartet: 131 detached, 4 running leaps lifted, 22 two-note slurs tapered, 12 phrase ends.
- The player (BowPlayer bell_: Baroque 1, Classical PJ_BELL_CLASSICAL 0.8): the stroke's fall deeper (PJ_BAROQUE_FALL
  0.3 -> 0.45, -4.6 dB of speed by a short stroke's end), a bloom (PJ_BELL_BLOOM 0.08 at a fifth of the stroke), the
  pressure eased with the fall (PJ_BELL_PRESS 0.25), a hard key's bite halved (PJ_BELL_BITE 0.5).
- Quartet: -0.8 dB overall, the in-second level range 4.8 -> 5.2 dB. Tests: only the old failures.
Pairs: listen/1209 quartet_after / quartet_bell / quartet_bell_strong (Classical at full bell, fall 0.6, bloom 0.1);
cello_prelude_after / cello_prelude_bell (the solo's deeper fall, bloom, eased pressure; its lengths its own).
- Slurs (the owner: "the bell should only be if it is not a slur, slur should be much less of a bell otherwise the next
  note will be not very loud"): a stroke carrying more notes (kCueBowLeft over 1.05, or kCueLegato) gets PJ_BELL_SLUR
  (0.2) of the bell (strokeBell_). Prelude (mostly slurred) -23.0 -> -21.1 dB (the old Baroque fall had faded its slurs
  too: before -22.2). Pairs: quartet_bell2 / _strong, cello_prelude_bell2.
- The owner: "bell2_strong sounds rather good", then "there are other classical pieces with different kinds of bowing,
  this is more for baroque". So the strong bell (PJ_BAROQUE_FALL 0.6, PJ_BELL_BLOOM 0.1, the director's lengths x1) is
  the Baroque's; the Classical gets 0.3 of it (PJ_STRINGS_BELL_CLASSICAL, PJ_BELL_CLASSICAL). The quartet, read
  Classical, gets its full bell with -style baroque.
- cello_prelude_bell2 "sounds strange ... chopped of weirdly ... perhaps the problem is in the midi file itself": the
  file is not BWV 1007's Prelude as written (a pickup, a chord, then stepwise eighths). But each 0.2 s separate stroke
  also fell 6 dB. Now a quick stroke falls PJ_BELL_QUICK (0.25) of the bell at 0.2 s, fully from 0.5 s.
- From the owner's paste on Baroque bowing (2026-12-09): the down-bow falls x1.15, the up-bow x0.5 (PJ_BELL_DOWN/UP);
  over-dotting (PJ_OVERDOT 0.4 of the short note's value later, every part alike unless another part runs against it;
  Classical x0.25); the walking bass's bell-tone (beat-long bass notes 0.34 let go); a resolution let go 0.3; a bowed
  suspension's swell into the clash (PJ_BELL_SUSPEND 0.08 at 0.6; none found in the quartet).
Files: listen/1209 quartet_classical (the Classical 0.3), quartet_baroque (-style baroque, the full bell),
cello_prelude_bell3.
