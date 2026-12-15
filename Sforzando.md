# Sforzando: how each instrument plays it

The owner's notes (2026-12-14, given in English and in Chinese) on how a sforzando is played: a sudden, explosive
accent and an immediate drop back to the prevailing dynamic. The mechanism moves from the air column's pressure
transient (the winds) to the bow's friction (the strings). Below, each instrument's mechanics, then what pajupilli
does now and what it lacks, then the order of work. Who decides what (the conductor reads, the player realises):
`src/sforzando.h`, MANUAL.md "Sforzandi".

## 1. The instruments

| Instrument | Excitation | The attack (the spike) | The release (the drop) | Pitch and colour at risk |
| --- | --- | --- | --- | --- |
| Flute | air jet on an edge (open pipe) | a sudden kick of the abdomen; the aperture widened a little to pass much air without overblowing; a crisp tongue (tu, du) | the support pulled back at once; the flute rolled in or the jaw dropped to catch the falling pitch | sharp on the attack (a faster jet); flat on the drop if the air slows too abruptly |
| Clarinet | single reed (closed cylinder) | a fast breath impulse, the tongue off the reed cleanly; the embouchure firm so the reed does not close against the lay | the pressure down at once, the embouchure and the mouth's voicing unchanged | flat on the attack (more pressure bends the reed in and lowers it); squeaks or a choked reed if the jaw bites |
| Oboe | double reed (cone, tiny aperture) | a high-pressure burst from the abdomen released by the tongue; the jaw still, so the narrow reed does not pinch shut | the compression eased at once, the cushion round the cane steady | sharp, or choking and crowing, if the embouchure tenses with the surge; sagging if the support collapses at the release |
| Bassoon | double reed (long cone) | a deep, fast pulse from the diaphragm, the throat relaxed, the mouth open ("oh"); the tongue softer or firmer by register | the push relaxed quickly, the vocal tract kept open and warm | flat low and middle if the throat tightens; cracking to an upper partial in the tenor register if the air speeds up unvoiced |
| Violin | bowed string (tense, short) | a whip of bow speed and a moment's pronation of the index finger (a bite) at the stroke's start, nearer the bridge | the finger's weight released at once, the bow slowed, moved a little toward the fingerboard | scratch or crunch if weight outruns speed; sharp if the force stretches the string |
| Cello | bowed string (thick, heavy) | the arm's and back's weight in the string before moving (a catch), then a fast pull to overcome the string's inertia | the weight unloaded quickly, the hair kept in the string so the C or G string rings on, not stopped dead | a wolf or a slow start if the bow moves before the string grips; grinding if the weight stays |

The contrasts:

- **Impedance and inertia.** The oboe fights high back pressure through a tiny aperture: its sforzando is compression,
  not volume. The flute has almost none: its sforzando moves much air at once while the embouchure keeps the note from
  jumping an octave. The cello's thick strings need an earlier, heavier catch than the violin's light ones, which answer
  a fast whip of bow speed.
- **Pitch.** On the flute, the oboe and the strings the extra energy pushes the pitch sharp, and the player corrects
  down as it happens. On the clarinet (and often the bassoon's middle register) the extra pressure lowers it, and the
  player voices up.
- **After the attack.** A wind player shapes the drop by throttling the air, the embouchure fixed, the column sounding
  on. A string player gives the impulse and gets out of the way: the weight off at once, the body ringing freely, a
  bell-like decay instead of a choked string.

### The rest of the orchestra

(The owner's second note, 2026-12-14.)

| Instrument | Excitation | The attack (the spike) | The release (the drop) | Pitch and colour at risk |
| --- | --- | --- | --- | --- |
| Piccolo | small air jet on an edge (high open pipe) | a very compact, very fast pulse from the abdomen with a clear tongue; the aperture kept small and focused, never forced with volume | the pressure eased at once, the lower lip and the angle to the hole adjusted | far sharp, or a shriek, at the top: its spike is the jet's peak speed and its upper partials, not more air |
| Bass clarinet | large single reed (low closed cylinder) | a broad, fast pulse from the diaphragm, a wide tongue off the reed; mouth and throat deep and open, the lips elastic, not biting | the pressure down quickly, the chest's and abdomen's resonance kept | flat on the low notes' surge, or the fundamental unstable and breaking to the twelfth |
| Contrabassoon | very long double reed (contrabass cone) | the lungs filled ahead; a deep, strong push with a wide tongue, the tract fully open | the push stopped quickly, the throat relaxed | the column's great inertia: a start not decisive enough speaks late; a tight throat or lips unsettle the fundamental |
| Horn | lips (long narrow cone, deep funnel mouthpiece, high in the partials) | a quick contraction of the abdomen, fast air, the tongue off cleanly (tu, da), the lips elastic and together; in the loudest (cuivré) the right hand in the bell adjusts resistance and brightness | the push withdrawn at once, the lips' buzz supported | the partials close together: lips and air mismatched at the start crack to a neighbour, or go sharp |
| Trumpet | lips (cylinder and cone, shallow cup) | a very fast burst of air and a crisp tongue (ta); the lips' centre takes the pulse and keeps buzzing freely | the high pressure off at once, the lips' core holding the piano | pushed sharp by the pulse; lips pressed dead by the mouthpiece: pinched, white, or cut off |
| Trombone | lips (wide cylindrical slide) | a broad, sudden push from the diaphragm with the tongue, a large, low-resistance column exciting the metal at once | the air gathered in quickly, the mouth open (oh, aw) for a full piano core | slightly sharp as the air speeds up (corrected by the slide or the lips); a blat if pushed too far |
| Tuba | large lips (very wide cone, deep mouthpiece) | a deep, very large pulse of air; the tongue broad and soft (da, doh) so the wide bore is not blocked | the air slowed quickly, the broad support kept | too little air: dull and late; lips too tight: the low weight lost and the pitch sharp |
| Viola | bowed string (thicker, longer than the violin's; a body small for its range) | the violin's agility with the cello's weight: index and arm weight into the string first, then a fast pull; its C and G answer slower than a violin's, so a clearer bite is prepared | the arm's and finger's weight off at once, the bow slowed, the body ringing on | the low strings' inertia: speed without the first weight is breathy and slow; pressed too hard, hoarse |
| Double bass | bowed string (thickest, longest, most inertia) | the hair (stickier rosin) deep in the string; the whole arm's and back's weight gives a strong catch as the bow moves (French bow: the index and wrist; German: the frog's lever), then a fast pull | the big muscles' weight off at once, the bow kept on the string slowly, the large box ringing out its lows | a late start (nothing, or the rosin first); the thick string's pitch offset under the strong start (sharp loud, falling as it decays): the left hand pre-corrects a little |
| Timpani | tensioned membrane (a tuned cavity) | the wrist's snap and the fingers' spring: the stick straight and crisp into the best spot (a quarter to a third in from the rim), leaving at once on the rebound, never damping the head | none: the head rings out (unless a stop is written) | struck hard the head's tension rises: sharp at the start, falling as it decays; a hard head hit too hard: a knock, not a round fundamental |
| Bass drum, snare, cymbals | unpitched membrane or metal plate | a single stroke: the peak from the stick's speed at contact, then ringing out, or a hand or arm stops it a moment later to fall back; in a roll: one strong stroke or a quick surge, then the roll back at once to its pianissimo | as the attack says | hit too hard: the head or the plate's nonlinear highs (a crash, a splatter) |
| Harp | plucked strings (tense, long, no dampers) | the finger's side (not the nail) deep on the string, pulled fast and hard toward the palm: a large displacement | no drop within a note: the string's own quick early fall, or the other hand's palm damping it to shorten the ring | a buzz against the neighbour strings or the neck when pulled too hard; sharp for a moment from the large amplitude |
| Piano | hammer on string (escapement) | the arm's weight through a firm fingertip: a high hammer speed; once the hammer has escaped, the note's decay is no longer the player's | by illusion and texture: a single note's own fast first fall; in a chord or held notes the inner, unessential keys let go quickly after the sforzando (or the pedal half-changed) so the level seems to drop | a stiff wrist and too fast a hammer crush the felt: harsh, inharmonic highs |

What these add for pajupilli:

- **Struck and plucked parts** (timpani, drums, cymbals, harp, piano, and the rest of the keyboards and mallets):
  their sforzando is the stroke's speed alone, the instrument's own fall the drop. Today a key-only part's lift past
  its velocity becomes a gain on the attack, let go over the conductor's 80 ms (Ensemble::sforzandoNext): on a struck
  or plucked note that reshapes its decay with a fader, which no player can do. They should take their sforzando as
  the stroke alone; the drop comes from what a player can do: a roll's surge falling back to its pianissimo, a cymbal or
  a drum stopped by the hand a moment later, the harp damped by the palm, the piano's inner keys of a chord let go or
  the pedal half-changed.
- **The pitch under the spike**: the timpani's and the double bass's start sharp and falling (the models' own tension
  nonlinearity, PJ_CYM_NL / the membranes' and strings': measure whether ours do it), the brass's sharp, the bass
  clarinet's flat, the horn's crack to a neighbour partial when lips and air disagree.
- **The low winds' and the double bass's late start**: the contrabassoon, the tuba, the bass speak late unless the
  start is decisive (the lungs filled ahead, the catch before the pull): one more reason for the attack to be on time
  (section 3, step 2), and with the lead of `noteAhead` (Auftakt.md) for the lowest.
- **The piccolo** is the flute's opposite in air: its sforzando is jet speed, not volume. Its support share (section
  2, item 5) at least as small as the flute's.

## 2. In pajupilli now

The conductor reads each sforzando from the file's expression (CC 11) and redraws it in its character (Classical:
the peak held 30 ms, then falling with a time constant of 80 ms). A part whose level is played through the note plays
that line: a wind's breath (with support at piano, `PJ_LINE_SUPPORT` 0.6), a bow's level (`PJ_BOW_RIDE`). Its key is
played as written.

What that leaves out, by the table:

1. **The attack is late.** The file's ride reaches the breath and the bow through a critically damped lag
   (`PJ_LINE_BODY`, 0.05 s) with no lead: at the note's start the breath and the bow still stand at the piano before
   it, and rise to the peak over ~50 ms. A swell into the note, not a spike.
   Now (step 2): the rise goes through a quicker lag of its own (`PJ_LINE_RISE`, 0.01 s), the fall through the
   body's as before; awaiting the ear.
2. **The strings do not bite.** The bow takes its start from the key's velocity (a hard key, from 100, bites:
   martelé; a soft one eases in), and under the ride the key is played at its velocity x the ride's level at that
   moment, the lagging one: the string section's sfp keys (velocity ~68) land eased in at about 40. The table asks
   for the whip and the finger's bite, nearer the bridge, then the weight off and the bow toward the fingerboard; the
   cello's catch earlier and heavier than the violin's.
3. **The release is the level alone.** After the peak the line falls, but nothing else of the release is played:
   the strings' bow neither leaves the bridge nor lightens apart from the level; the winds' embouchure does not catch
   the falling pitch.
4. **Pitch.** Measured (2026-12-15, `tools/sfzpitch.py`: six held notes each, the file's sforzando shape against
   the expression flat at its piano; cents, the means over the notes, sforzando minus flat):

   | | spike (20-80 ms) | drop (120-400 ms) | settled (0.8-1.4 s) |
   |---|---|---|---|
   | flute | +2.7 | +0.7 | 0.0 |
   | oboe | -0.1 | -0.2 | 0.0 |
   | clarinet | +1.5 | +0.2 | +0.6 |
   | bassoon | -15.2 | +2.9 | +3.5 |
   | horn | +3.1 | -1.4 | +0.3 |
   | trumpet | -0.6 | +0.7 | -0.1 |
   | violin | +13.9 | -1.2 | -0.9 |
   | cello | +6.8 | -2.9 | -2.5 |

   From 120 ms on, every instrument stays within 3.5 cents of its flat line: the players' ears already hold the
   pitch through the drop, and no correction is needed. The spike window is the attack itself, its scatter from
   note to note as large with the expression flat (the bassoon's F2 starts 113-130 cents low either way); the
   strings' spike is nearer the pitch with the sforzando (the bite) than without. Seen on the way, not the
   sforzando's: the bassoon's D3 at piano (expression 47) settles 21.5 cents flat.
5. **Balance.** With support, the flute seems to gain more level than the others (the owner, 2026-12-14: "it feels
   like flute is getting a lot more volume ... it could be less for flute, perhaps also piccolo / recorder / ocarina,
   but it could also be needed for strings to have more support"). Measured: the flute alone with support 0.6 was
   1.2 LUFS louder than without (-29.4 against -30.6), the breath's level not all given back by the gain. Now the
   flute family takes 0.85 (`PJ_LINE_SUPPORT_FLUTE`), the reeds (clarinets, saxophones, oboes, bassoons) 0.5 (`PJ_LINE_SUPPORT_REED`,
   the owner's choice) and the bow 0.85 (`PJ_BOW_SUPPORT`); awaiting the ear.

## 3. Order of work

1. The flute's level with support (measure; if the compensation is wrong, fix it; else a smaller share for the
   flute family), and support for the bow (`PJ_BOW_RIDE`'s share under the middle), as one pair.
2. The attack on time: a sforzando's peak reaches the breath and the bow at the note's start (the line led by its
   lag over a sforzando, or the peak set at once and only the fall smoothed).
3. The strings' bite: a bowed sforzando's key struck as a bite (martelé) whatever the ride, the cello's catch longer
   than the violin's (by the wave's length, as the times are), then the weight off and the bow toward the fingerboard.
4. Pitch: measured (section 2, item 4): within 3.5 cents after 120 ms for all eight, nothing to correct. Open:
   the bassoon's D3 at piano 21.5 cents flat, its F2's start.
5. Struck and plucked parts: the sforzando as the stroke alone. Checked (2026-12-15): the piano, the harp and the
   timpani already play it so, their key at the lift (127 here), the attack-gain envelope only acting on parts whose
   velocity is a gain; renders with and without the guard now in place (`PJ_SFZ_STROKE`: a part whose note rings away
   takes no gain over its attack and no body) are identical. Left: the drop by the player's own means (a roll falling back, a hand stopping a drum or a cymbal, the harp damped, the piano's inner
   keys let go or the pedal half-changed).
