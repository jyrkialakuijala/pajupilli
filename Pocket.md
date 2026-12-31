# The pocket: who is ahead, who is behind, and how they agree

How `planPocket` (`src/rideplan.{h,cc}`, called from `src/midifile.cc`) places the bassist, the drummer and the pianist of a
jazz piece against each other. Why it matters, and the same in other music: `Microtiming.md`. The ride's accents
and swing: `Hihat.md`. The drummer's notes: `JazzDrumming.md`. State: 2026-11-29, built, on by default, no tests yet
(section 8 is the list for them).

## 1. The idea

A pocket is not a delay. It is an agreement: one leans, another answers, so that the beat becomes wide or tight without
the tempo moving. Five states (the letters are printed, one per phrase: 8 bars, a blues 12):

| | Bassist | Drummer | Feeling |
|---|---|---|---|
| `w` wide | early | behind | heavy, elastic, surging without rushing |
| `d` driven | behind | early | urgent, buoyant, the bass calm under it |
| `C` climax | early | early | excitement; could rush |
| `y` syrup | behind | behind | dark, very relaxed; could drag |
| `i` interplay | floats | floats | no one keeps the time, all know where it is |
| `=` | within 3 ms of each other | | together |

### 1.1 What makes a pocket good (the owner's notes, 2026-11-29), and where the program stands

A pocket is the shared place where everyone's microtiming locks: not a metronome's grid, but one elastic
feel agreed on, ahead, centred or behind, so that the band breathes as one. In the pocket the timing is off the sterile
grid, yet the tempo does not drift and every syncopation feels inevitable. Out of time, the shared
reference is lost: subdivisions clash, the tempo moves.

| Condition | In the program |
|---|---|
| **Consistent microtiming:** the same place against the beat every bar; a predictable gap (the snare 15 ms behind the bass, say) is the bounce | partly. The drum limbs' offsets are fixed against D and B. But the drive follows the level beat by beat and D, B with it over tau; how much they wander within a phrase is not measured. The ride's hand has its scatter (sd 3-6 ms on a grid) |
| **Subdivisions aligned:** all swing alike; one wide and one tight breaks it | partly, on purpose otherwise. Drums and bass share one ratio; the keyboards and horns swing straighter (the owner's friction, 2026-11-28, `Hihat.md`). The friction is kept for now; unexplored waters (1.2). The whole band follows one swing course |
| **Weight:** a warm, grounded low end (bass, feathered bass drum) under crisp, lighter ride, hi-hat and comping | the timing only: the feathered bass drum goes with the bass. The levels are not part of the pocket's plan |
| **Space and restraint:** silence lets the tension ring | the ride's skips (`Hihat.md`) and the bassist's quarters left out, comping chords cut short (1.3); no rule for the band as a whole |

Three flavours:

| Flavour | Feel | How | Here |
|---|---|---|---|
| deep, greasy (Wynton Kelly Trio, Cannonball Adderley, Gene Ammons) | heavy, wide | the bass *on* the beat, drums and horns slightly behind | near `w`, but there the bass is early; the horns lay back separately (8 ms). Not built as its own state: B = 0, D = +s |
| tight, buoyant (Miles Davis with Philly Joe Jones, the Jazz Messengers) | crisp, forward | ride and hi-hat on the front edge | `d` |
| elastic, floating (Bill Evans, the Standards Trio) | conversational | the pulse implied, stretched together over long arcs | `i`; its arcs are only four bars |

So the rule "never a constant" (`Microtiming.md` 5) is to be read by scale: **steady within a phrase, changing between phrases**.
A gap that changes every bar is not a pocket, one that never changes says nothing.

### 1.2 Unexplored waters: the friction of the swings

Decided for now (the owner, 2026-11-29): the friction between the parts' swing ratios stays. Drums and bass swing widest, a
keyboard's low hand near them, its high hand straighter, the horns straightest and laid back (at 130 a minute about 2.2, 2.0, 1.5
and 1.35 : 1).

It is unexplored. The notes in 1.1 say that a wide swing against a tight one breaks the pocket; the friction says that it gives
life. Neither has been tried against the other here by ear, nor measured. Open:

- how far apart the ratios may be before the friction turns into a clash, and whether that depends on the tempo;
- whether it helps that the friction changes (aligned in a tight groove or a hit, apart in a relaxed one), as the pocket's spread does;
- how it adds up with the pocket: a part both straighter and behind places its off-beats differently from one that is only
  behind, so the two may cancel or double on the skip note;
- whether the ear hears the ratio, or only where the off-beats land against each other, in ms.

Until then: no test asks the parts' ratios to be equal (test 18 is of the drums and the bass only), and a change here
is a listening matter first.

### 1.3 The silent triplet: one grid, each shows a part of it (the owner's notes, 2026-11-29)

Nobody plays the triplets out; everyone together would be clunky and dense. The band shares them silently, and each lets
some of them be heard, by accents, ghost notes and note lengths, mostly the first and the third partial, 1 - (2) - 3.

| Player | What is shown | In the program |
|---|---|---|
| drums | the ride's skip on 3 (of beats 2 and 4); very quiet snare ghosts on 2 or 3, felt rather than heard; the foot clean on 2 and 4 | the skip 6 dB under 1 and 3, swung by the tempo, and the foot: built (`Hihat.md`). Ghosts on the middle partial where the file has none: **built** (`planSnareGhosts`) |
| bass | quarters on 1; muted skip notes, hammer-ons or slurs on 3 before the next beat (Ray Brown, Paul Chambers) | dead notes, muted quarters, notes left out: **built** (`planBassChoices`). Slurs and hammer-ons: the file's |
| piano, guitar | short chords on 3, anticipating beat 1 or 3, cut off so that the room rings; solo lines in swung eighths, crisp | the chords on 3 cut short: **built** (`PJ_COMP_CUT`) |
| horns, voice | the off-beat accented, the downbeat lightly ghosted, slurred into 1: da-DAH, not DA-da; the air continuous | laid back and swung straighter. The off-beat accented, the downbeat ghosted: **built** (`planLineWeight`); the slur into 1: the file's |

**It joins the friction (1.2).** If what is shared is the silent grid, then a part need not swing at the drummer's ratio
to be in the pocket: it must be *felt* against the same triplets. That may be why a straighter horn line does not clash, and it
gives the friction a test: the third partial is where the parts meet, so the question is how far
from each other their third partials may land, in ms.

**By tempo** the notes say about 2 : 1 slow to medium, flattening to about 1.2 : 1 fast. Ours (`drummerSwing`):

| bpm | 60 | 100 | 130 | 175 | 200 | 250 | 300 |
|---|---|---|---|---|---|---|---|
| drums and bass | 2.5 | 2.4 | 2.2 | 1.8 | 1.6 | 1.2 | 1.0 |

Fast, the two agree. Slow, ours is over the triplet (the owner's curve), so at 100 the "third partial" lies at 70 % of the beat, not at 67.

**Built from it (2026-11-29, on by default):**

1. **The snare's ghosts** on the middle partial (half of the swung long note), where the file's drummer has fewer than two soft
   strokes there in the 8 bars: eight in the pocket, four in a grounded phrase or a shout; on 1 and 3 rather, velocity 14-30, about
   10 dB under the ride; not under a singer, not at another snare stroke, not in a Latin piece (so also not where 32 cross-sticks
   are counted as one), 70-220 bpm. `PJ_SNARE_GHOSTS`.
2. **The bassist's choices** (plucked double bass, walking phrases, 90-240 bpm): dead notes added on 3, on
   the string of the note before, whose pressure is let go for it: in how many bars is fixed before the piece (1.4), none in a grounded phrase or where the file
   has three off-beat notes. At the instant of the ride's skip (the drummer's offset D, not B). A loud one is a light thump of the hand on the body (measured: 110 Hz, its advance 0); the file's own softest skip notes, at most three, played dead; a quarter on 2 or 4 muted before a shift of seven semitones; a quarter on 2 or 4
   left out in every other phrase. `PJ_BASS_SKIPS`, `PJ_BASS_OWNDEAD`, `PJ_BASS_DEADS`, `PJ_BASS_OMIT`. Nothing is muted
   on the beat or left out in a part played in.
   A dead note is the fingers draped on the string (`PJ_BASS_DEAD_DAMP` 220 /s): measured, a thud with no pitch (periodicity 0.02
   against 0.84), about 35-40 % of the quarters' level: its pull is a share of the last note's (`PJ_BASS_DEAD_DEPTH` 0.8). Its advance is the finger's pull only.
3. **The comping chords** of a piano or guitar on 3, held into the next beat, cut to a quarter of a beat: nine in ten in a shout, three
   in four in the pocket, four in ten grounded; over 90 bpm, the pedal up, a part on the grid. `PJ_COMP_CUT` (2: a part played in too).
4. **The horns' and voices' weight** in swung eighths: the off-beat +1.5 dB, the downbeat -2.5; a phrase's first, last and highest
   note, long notes and even runs left; half of it for a line with its own accents, none where its off-beats are already the stronger.
   `PJ_LINE_WEIGHT`, `PJ_LINE_OFF_DB`, `PJ_LINE_ON_DB`.

   The model line (ii-V-I-VI in B flat, the owner's notes; X a dead note, on the string just played):

   | | 1 | 2 | + | 3 | 4 | + |
   |---|---|---|---|---|---|---|
   | Cm7 | C | Eb | X | G | F | |
   | F7 | F | A | | C | Eb | X |
   | Bbmaj7 | D | C | X | Bb | G | |
   | G7 | G | B | | D | Db | X |

   One a bar (the program: in about four bars in ten, 1.4), in turn into 3 (the lift in the middle) and over the bar line into 1: an intake of breath, not an accent. Never before every beat.

**Not built:**

- The palm mute (a short boom with a pitch, near the bridge: Latin, soul jazz, ballads) and the rake of a plucked string into a muted one
  (the live mute pad has a rake over three muted strings). One finger laid alone may ring a harmonic near the 5th, 7th and 12th
  position; two or three laid flat do not, which is how the model damps.
- A budget for all the triplets shown in a bar, so that no two players fill the same partial.
- The slur from 3 into 1 of a horn.

### 1.4 Whose dead-note rule? (evaluated 2026-11-29)

Two rules: **the owner's notes** (one or two a bar, only into 3 or 1, 30-40 % loud, with the ride) and **the first one here** (two or three in eight
bars, before any beat, rather before a leap). Tried against what bassists' parts do.

**Sources.** (a) FiloBass (Riley & Dixon, ISMIR 2023; 48 records, professional bassists): 62.8 % of the bars are four plain quarters, so about 37 %
have anything more, skip or other fill; ghost notes "prevalent". It cites Ron Carter: not to overdo. The share of ghosts, and where
they fall, is not given. (b) The 68 swung, walking files of the MIDI collection (`research/gm_compare/work/deadnotes`; all from the
bushgrafts folder, so hardly 68 bassists): 3313 *dead-like* notes (on the third partial, into a quarter, soft and short) and
21626 chances. MIDI has no dead notes; these are the nearest. (c) Lessons on the web: name the technique, no counts.

| Question | Owner's notes | First rule here | What the files do |
|---|---|---|---|
| how often | 1-2 a bar | 0.3 a bar | 0.6 a bar, 0.15 .. 1.0 by file; on records 37 % of the bars with any fill |
| into which beat | 3 or 1 | any, 1 and 3 a little | 1: 27 %, 2: 24 %, 3: 23 %, 4: 26 %: no preference |
| before a leap | - | yes | no (a full-pitched skip: yes, x1.26) |
| the harmony changing | - | - | no difference for dead-like ones (x1.02) |
| what the others play in that slot (band, drums, ride) | with the ride | - | no difference (x1.04, 1.02, 1.01) |
| just played one | never on every beat | spaced | **more likely** (x1.5 a beat later, 1.3 two, 1.2 four): clusters |
| by piece | - | - | more in a busier band (rho 0.32), fewer over 180 a minute |

Held out (bits a skip, against "anywhere at the file's own rate"): the owner's placement -0.39 softly and -1.4 strictly, the first rule's -0.35; everything
in the score fitted together (harmony, leaps, slots, activity, form) +0.005; what was just played +0.03. **Where a dead note falls cannot be
predicted from the piece, in these files; how many, partly.**

So: neither rule's placement is the files', and neither does it prove a musician's taste wrong (ghosts were counted as MIDI shows them, from one maker).
The amount: the owner's model line is denser than records allow, the first rule near FiloBass.

(The owner, on hearing it, 2026-11-29: the new rule "is ok".)

**Built: decided early, by the director, for the piece:** the share of the bars = 37 % x the tempo x the band's activity (15 .. 55 %). Then clustered (an
excitation that each dead note raises and that dies away over four beats, the same kind of equation as the pocket's), at most two a bar, and
the owner's into 3 and 1 kept as a lean, 1.25 : 1 (`PJ_BASS_SKIP_13`; costs 0.011 bits, the clusters gain 0.026). The harmony and the slots are left
out, since they tell nothing. `PJ_BASS_SKIPS` 2.5 with `PJ_BASS_SKIP_13` 20 is near the owner's notes.

### 1.5 The pianist's foot (the owner's notes, 2026-11-29; built, on: `PJ_FOOT` 0: none)

Jazz pianists tap the left foot, and it is accepted: Jarrett, Peterson, Garner, Monk are heard tapping, stomping, grunting. Solo it is a quiet acoustic hi-hat;
in a club in moderation; in a studio close microphones hear the shoe; a hollow, amplified stage booms. On **2 and 4** (1 and 3 march against the swing).

| | The stamp (Monk; energetic, quicker jazz) | The tap (gentle, intimate) |
|---|---|---|
| movement | the whole leg lifted, the flat sole dropped | the heel stays, the ball and then the toes |
| sound | a deep thump, 60-150 Hz, a slower attack; leather cracks on top, rubber only rumbles | a dry click, 1-4 kHz, gone at once |
| time | on the beat to a little behind: the leg's mass has to fall | on it or a hair early |
| pocket | an anchor, widening it, daring the band | a private hi-hat's chick |
| the hands | the shock goes up into them: more weight, sharper accents | the body stays still: legato, laid back |
| with a band | the thump sits on the bass and the bass drum: solo only | above them |

**Monk's own way** (the owner): the *right* foot rocks, the ball and tip on 1 and 3, the heel on 2 and 4. Built as the energetic foot: the ball soft and on the beat, the heel
2-6 ms behind with its weight; only while the damper pedal leaves that foot free, else the left foot's tap. The flat stamp of the left foot is `PJ_FOOT_STAMP=1`.

Four considerations, and what is done with each:

1. **The mass makes the time.** The stamp 3-8 ms behind, the stronger the later; the tap 3 ms early. **[built]**
2. **Masking.** Where nobody plays the low end the thump stands in for it: the thump only where there is no drummer. **[built]** Beside a trio the toes' tap. **[built]**
3. **Sole and floor.** The stamp: heel and ball 7 ms apart, 11 ms of contact, the stage floor's modes at 62, 88 and 128 Hz, a crack 16 dB under (`PJ_FOOT_SOLE` 1 leather, 0
   rubber). The tap: ball and toes 9 ms apart, 2 ms of contact, the boards at 0.2-1.2 kHz and the sole's click: the sound is on the model in
   `PianoModel::foot`, the modes chosen, not measured on a floor. The highs then 12 dB down (the owner, on hearing it; `PJ_FOOT_HIGHS`). **[built]**
4. **The shock into the hands.** Accents on the stamped beats. **Not built** (a pianist who played the file in has them already).

When (`planFoot`), **kept up or not at all** (the owner: too sporadic otherwise): sections of 16 bars or more, together at least 40 % of the piece's bars (`PJ_FOOT_SHARE`), else none. Not in rubato (four bars
whose notes do not lie on the file's beats: a foot off the beat is worse than none), not in the first and last eight bars, a ballad, under the soft pedal. The four-bar phrases with the most reason first (level, attacks, tempo), no
more than make the 40 %, begun and ended at 8 bars where they may; with a bass and no drummer wherever it may be; a piece that lacks them has none (`PJ_FOOT_REFRAIN` asks for more). One foot for a section, with the hands' (or the bass's) lean.

**With whom** (the owner): alone; with a **bass and no drummer** it is favoured, the foot in the drummer's place: far less reason needed, down to 75 a minute, the beat
and the lean the bass's, and Monk's rocking foot sometimes (six energetic sections in ten, from 110 a minute); in a **trio** best where the brushes' swoosh is on, which the tap blends into (the owner; +0.4 of reason, `PJ_FOOT_SWOOSH`; the hi-hat no hindrance then); without it only phrases whose hi-hat does not play 2 and 4 (three strokes or fewer), the toes only, more reason needed. With any other player none. `PJ_FOOT` 1: where the piece is jazz and swings; 2: any such band.

**Weights, tempo and the left hand** (the owner's notes; built):

| Tempo | Where | How |
|---|---|---|
| ballad, under 85 | none (the notes: all four quarters, soft and silent, the toes in the shoe) | the body only |
| 85-220 | 2 and 4 | the heel dropped from the ball (a warm, grounded thud), or the toes when gentle; Monk's rocking when energetic (130-220) |
| 220-270 | 2 and 4, felt in two | the tip of the toes, light |
| 270-300 | once a bar, on 4 | the same |
| over 300 | none: the body only | |

4 is a little stronger than 2, the push over the bar line: 20 % in the foot's strength under 100 a minute, 5 % over (a walking time wants them equal; 2 heavier than 4 is a rock backbeat and plods).
The left hand's chords bounce off it: the foot lands, the hand answers on the "and" of 2 (the Charleston: 1 and the "and" of 2) or of 4 (the anticipation ringing into 1);
the foot never hurries towards them, it keeps its place in the four bars, and is 12 % firmer under one. Listening: Wynton Kelly (Freddie Freeloader), Red Garland (Billy Boy), Erroll Garner (Concert by the
Sea), Bud Powell (Tempus Fugit).

The taps' highs are 8 dB further down than the heel's (`PJ_FOOT_TAPHIGHS`).

**Slap or tap** (the owner: it depends on whether the shoe meets the floor flat or on its side first). Each stroke of the ball or the toes has its roll: flat, all at once, a slap (broad, the boards driven, 5 ms); on its side first, a tap (the edge's
narrow tick, the sole ringing at 1.1-2.6 kHz, the rest rolled down 5-14 ms later, soft). The roll drifts, changes altogether one stroke in six, and is flatter when pressed (`PJ_FOOT_ROLL`). Measured
in *A Sleepin' Bee* after the highs went down: the spectral centres of the middle half 229-307 Hz (before: 545-1233): the less high, the less they differ.

**Its loudness** (the owner: related to the piano's, usually 15 dB under, not popping out; and even): each stroke is scaled to the piano's level over the last four seconds, 15 dB under (`PJ_FOOT_DB`), 1.5 dB either way by its strength, by the louder of its 30 ms and a third of its peak.
Scaled to the last 40 ms, as before, the strokes varied by 13-16 dB.

It is also a first pocket for the solo pianist, who has none (section 7, 7).

### 1.6 The soft pedal (the owner's notes, 2026-11-29; built; the samples "sounded ok": on, `PJ_UNACORDA` 0: none)

A colour, not a way to be soft: the una corda takes the attack's edge and the high partials off. Best in solo ballads and rubato intros, behind a quiet soloist or singer, for
another colour (the second A, a quiet bridge, a chorus's start), against a bright room, on high fills. Half a pedal: fresher felt, hardly less level. An upright only moves its hammers
nearer: softer, the same tone.

- **The pedal** (`Piano::setUnaCorda`, CC 67, which did nothing before; none of the 301 files uses it): from a third down fresher felt (the felt of the strings' place has
  hardened over the years, the one between is softer, gentler on the overtones: the owner), stiffness x 0.6 and nap x 1.8 (`PJ_UNA_FELT`, `PJ_UNA_NAP`), less up the treble; from two thirds
  the hammer, shifted right, misses the leftmost string of three or of two (`PJ_UNA_PAIRS`; the owner), which rings along. (The model's unisons: the middle string at 0, the outer two a
  few hundredths of a cent either side.) Measured at velocity 70: half -0.3 .. -3 dB with the overtones 2-6 dB softer in the middle;
  full -3 .. -5 dB and 4-8 dB. The single strings of the bass hardly change; with the pedal up nothing does. The upright: the blow 25 % slower.
- **The plan** (`planSoftPedal`): the director's mutes, which the pianist answers with the pedal; where the director is silent, in jazz, the pianist's own ear, by an equation. All of it, with the
  sources: `research/una_corda.md`.
- The left foot is then busy: no tap.

### 1.7 The breath (the owner, 2026-11-29; off until heard: `PJ_PIANO_BREATH`)

The pianist breathes with the phrases: in before one, deeper before a long one, out after it where there is a rest. Heard, 10-25 dB SPL against the piano's 60-100: -60 dB under a forte
(`PJ_BREATH_DB`; measured -58), so in truth only in a silence. Felt, it holds the body taut and lets it go: dw/dt = -w / 3 s from each breath, the touch +-0.8 dB
and the time -3 .. +3 ms with it (`PJ_BREATH_TOUCH`, `PJ_BREATH_TIME`), in a part on the grid; who played the file in breathed already. Other
players' breath, the winds', is in their own phrases.

### 1.8 The bassist's manner (the owner's notes on five bassists, 2026-11-29; built)

A walking bass is the forward-leaning engine: where the notes start, how long they are and what falls between them. The same line played by two bassists makes two bands.
The director chooses one manner for the piece (`chooseBassManner`, `PJ_BASS_MANNER`); its lean enters the pocket's equation (so the drummer answers), inside the bassist's 8 ms.

| Manner (after) | Where | Lengths | Chosen when | Not built of it |
|---|---|---|---|---|
| the front edge (Ray Brown) | 3 ms ahead (6 was too much: the bass is already early to be heard on time; the owner) | 98 % of the gap, all; 4 firmer | a medium walking swing | the hook's attack; crisper skip notes |
| springy (Paul Chambers) | 2 ms ahead, 4 another 3 | 1 and 3 97 %, 2 and 4 72 %; 4 firmer | over 200 a minute | pull-offs, eighth-note runs |
| floating (Scott LaFaro) | the interplay's wander | 80 % | no walk (under 55 % of the beats) | beat 1 left out, bursts |
| sculpting (Ron Carter) | 6 ms ahead with the drive to 5 behind without | 98 / 90 % | the grooves change much | slides into targets |
| deep (Charlie Haden) | 7 ms behind | 99 %, ringing | under 95 a minute | open strings sought |

The notes say 5-15 ms ahead for the first and 10-25 behind for the last, more than the bassist's 8 ms here: the limit stays (2.2 of `Microtiming.md`). The lengths only in a part on the grid, only quarters; the time in any part without a lean of its own.
Skip notes flatten with the tempo as the ride does (1.3). Friction (bass early, comping late, the 20 ms between them) is the wide state. Not measured: all from the notes. The owner, hearing them: all interesting, the deep one the most different.

### 1.9 The jazz guitarist [owner's notes 2026-11-29, built]

`src/jazzplan.cc` (`PJ_JAZZ_TIME`, 0: none). A part on the grid only; GM 27. The reference is the ride's offset, or the bass's without drums.
The bass is sounded early to be heard on time (Microtiming.md 1.1), so a guitar on the beat already lies behind its pluck.

| Role | Against the reference |
|---|---|
| four to the bar (two bars or more) | -4 ms, to -10 with the drive; on 2 and 4 with the hi-hat's foot, no more than 10 ahead; never over 7 ahead of the bass as heard |
| comping | 10 (driving) .. 25 ms (calm) behind, 4 more off the beat, 25 at most; off-beats at the drummer's swing |
| a short stab on 2 or 4 | with the foot's chick |
| a bass in two | 5 ms more on 2 and 4 |
| low chords over a bass | 0.35 of the lateness, cut to 0.65; a root the bass plays left out |
| no drums | on 1 and 3 0.3 of the lateness; dead strokes now and then on 2 and 4 |
| on a hard snare off the beat / after one | 6 ms later and softer / a little louder |
| the line | to 35 ms behind on the beat, up to the beat by its top; off-beats no later than the ride's skip; quick runs to 15 ms ahead with the drive; low notes 5 ms after the bass |

Measured on a test piece at 140: four to the bar -3.6 ms on average; comping off the beat +21; at 240 the line's runs -12. Not listened to yet.

### 1.10 Parallel movements, the cycle, the vamp (the owner's notes, 2026-11-29; built)

`planParallels` in `src/rideplan.h` (`PJ_PARALLEL` 1; 0: none of it). A piano part in jazz time, on the grid or played in (the owner, having
heard it: "I like the PARALLEL_PLAYED heuristics"; `PJ_PARALLEL_PLAYED` 0: on the grid only). All against the pocket's course: at most 22 ms behind.

| Where | Timing | Touch, decoration |
|---|---|---|
| planing (three chords or more, one shape sliding) | behind the later of the ride and the bass by 8 ms (`PJ_PARALLEL_FLOAT`), coming in over two chords | the top over, the inner voices softer and 0.3-0.8 ms after |
| out: the and of 4 or 2 | 6 ms ahead | firmer |
| out: a top note in common | on the beat | held over |
| out: a diminished chord | 5 ms late, its target 5 ms ahead | light, then firm |
| out: a line | late, gathering, its last note on 1 | |
| out, into a simple rhythm | dead centre; firm on 1 and 3, tapering elsewhere | a crush, a turn, an enclosure or a roll (`PJ_PARALLEL_ORNAMENT` 0.65); the pedal cleared |
| the decoration as the point | late and heavy, the landing soft | leant on, trilled, swept, smeared (`PJ_PARALLEL_EMPHASIS` 1); the left hand lighter for two beats |
| the Coltrane cycle, linear pianist | the off-beats 4 ms ahead, short | tonics firmer; enclosures only (`PJ_CYCLE` 1) |
| the cycle, modal pianist (3 chords in 10 in fourths) | 7 ms behind | the left's fifths and octaves heavier; crushes, sweeps |
| the same voicing four times or more | centre, 5 ms behind twice, 5 ms ahead, by bars of four (`PJ_REPEAT` 1) | plain, a crush, slid up a step and back, rolled (`PJ_REPEAT_ORNAMENT` 0.5) |

The cycle is not a parallel movement (functional, each key a deadline). Planing over it is taken as planing. Not built: a cycle's
ornaments inside a single-note line; the modal pianist's pedal across keys; a crush of the minor third in a vamp.

## 2. When it acts

- `PJ_POCKET` over 0, a jazz piece that swings or walks (`jazzTime`), 32 drum strokes and 32 bass notes or more.
- A file played in is not left out: its players' own leans are kept (section 5).
- Order: after the swing and the ride's plan, before the advance that makes a note heard on time
  (`noteAhead`). The pocket's times are thus what the listener is meant to *hear*.
- A Latin piece: scaled by 0.3.

## 3. What is decided, by the beat

**The drive** `u`, -1 (relaxed) .. 1 (driving), the sum, clamped, of:

| From | Value |
|---|---|
| the tempo 0.35 s ahead | 0.8 x clamp((bpm - 165) / 70) |
| the groove of the 8 bars (`planGrooves`) | grounded -0.6, shout +0.5 |
| the band's level (`bandLevel`), a bar each way, over its usual | 0.5 x clamp(difference / 6 dB) |
| its rise: the next 4 bars over the last 4 | 0.5 x clamp(difference / 5 dB) |

**The spread** `s = -12 u` ms (positive: wide), and **the common lean** `m`: +6 ms x ballad (85 down to 65 bpm), -6 ms x climax
(the level and the drive both over half). A climax or a ballad halves the spread. Both are scaled by
the swing course's depth (a straight passage: together) and are 0 in the last two bars.

## 4. The equations

Offsets in ms, late positive, time in beats:

    dB/dt = (T_B - B) / tau - kappa (B + D - 2 m),    T_B = m - 0.35 s + F_B
    dD/dt = (T_D - D) / tau - kappa (B + D - 2 m),    T_D = m + 0.65 s + F_D
    dP/dt = (T_P - P) / tau_P - kappa_P (P - (B + D) / 2)

tau = 4, kappa = 0.5. Kappa is the tempo kept: their mean is held near m.

- **At rest** (no F, no leans): B = m - 0.47 s, D = m + 0.53 s. At s = 12: 5.6 early and 6.4 behind.
- **A player forced** to a lean L: with the other's target 0 and m = 0, the other settles at -L x 2/3
  (kappa tau / (1 + kappa tau)).
- **Interplay:** F = i x 12 ms x freedom (bass 0.5, drums 0.8, piano 1.2) x a slow wander (`Rng`) x sin(pi x form), form 0 .. 1
  over four bars; one of the three, drawn anew every four bars, has F = 0. i is high when the bass is on under 75 % of the beats
  and off the beat, the ride on under 90 %, and nobody leads. The spread is scaled by 1 - i.
- **The pianist's target:** soloing +12 ms at the four bars' start, falling to -8 u (when u > 0) at their end; comping
  under a lead -8 u, otherwise -5 u; plus m. tau_P 2 and kappa_P 0.1 soloing, 4 and 0.4 comping. A hit with two other
  parts and a drum: 0. The left hand under a solo: half.

**Limits** on what is added: bassist 8 ms, drummer 12, pianist 18; and 3 % of a beat (pianist 4.5 %).

### The drummer's limbs, D the drummer's offset and B the bassist's

| Stroke | Offset |
|---|---|
| ride, its bell, a stick on the hi-hat, other cymbals alone | D |
| the foot's hi-hat | min(0.4 D, 0) (besides the 12 ms ahead on a grid: `Hihat.md`) |
| snare comping | D + 4 ms |
| snare accent (18 velocity over its median, or a hit with three of the band) | min(D, 0) - 2 |
| bass drum feathered | B (and the bassist's own lean) |
| bass drum bomb (12 velocity over its median, or off the beat at its median or more), and a crash with the bass drum or the band | min(D, 0) - 5 |
| tom fill (three toms, under 0.4 s apart) | D -+ 8 ms x sin along the fill: rushing when u >= 0, dragging under |
| the brushes' held swirl | not moved |

**The hits are met** (`PJ_POCKET_MEET` 1; 0: each by its own rule): where an accent, a bomb or such a crash falls with a chord of
three notes or more (the pianist's own counts), or a bomb on the beat with a bass note, the drums, the chord and the bass strike at
one offset: min(D, 0), at most 6 ms, - 2 ms; with two horns or more in it (not moved) - 2 ms. A comping snare with a comping chord is no hit.

## 5. A player who already leans

Per 8 bars, the median of the bass's notes (or the ride's strokes) on the beat, against the tempo map, from eight
notes on. What the bass and the ride share is the performance's drift and is taken off both. A rest of over 4 ms (cut at 12) is a lean:
that player's times are kept, and it stands as B or D in the equations, so that the other answers.

A pianist is moved only if nine of ten of the channel's notes lie on the beat's 8ths or 12ths.

## 6. The pianist as the bassist

In 8 bars where no bassist plays (under eight notes) and a piano's left hand has a single note, E3 or under and alone under C4, on
seven beats in ten (or on 1 and 3): that line is the bassist: B, its limit, the feathered bass drum, no interplay. The right hand
stays free. Played in: kept, and the drummer answers.

## 7. Known weaknesses

1. **The bassist's smaller share is nearly lost.** T_B has 0.35 of the spread and T_D 0.65, but kappa holds the mean, so they end at 0.47 and
   0.53. To give the bassist less, the coupled quantity must be weighted too: kappa (0.65 B + 0.35 D - m) holds at the targets.
2. **At a lean's start** the kept player's old added offset takes about four beats to die, on top of the lean: up to 8 ms over.
3. **Phrases follow the form found from the bass** (`findForm`); where no chorus comes round, only the cues say where the eights begin.
4. **Leans against the tempo map** fail where the map is not the performance's (one tempo for a rubato piece).
5. **The played-in pianist is not heard** except by loudness: the pianist's own lean does not enter the equations.
6. **Bombs are many** in some files (61 of 123 strokes in *Easy does it*): the off-beat rule is generous.
7. **A solo piano**, or a trio without drums, has no pocket.
8. **The constants are chosen**, from the owner's notes and the measured sizes in `research/jazz_kick_sound.md` 9.2, not fitted. No listening
   verdict yet.
9. **Interplay moves times only.** (The notes of 1.3 come after their own rules, not after the interplay.) The answers, textures and rests are notes.
10. **Within a phrase the drive is not held** (1.1): it would be steadier taken once per phrase, and let move only at a build or a hit.
11. **No deep pocket** (bass on the beat, the rest behind), no weight (the low end's level, the top's lightness) in the plan; of restraint only the bassist's notes left out (1.1).

## 8. For the tests, later

Synthetic files give exact answers; the note times are to be read from the program (a log of the moved events,
`PJ_POCKET_LOG`, is not built and would come first). Each with `PJ_PIANO_AHEAD_MS=0 PJ_BASS_AHEAD=0 PJ_RIDE_PLAN=0`, against `PJ_POCKET=0`.

| # | File | Expected |
|---|---|---|
| 1 | gridded quartet, 70 / 130 / 230 bpm, growing (made 2026-11-29) | `wwwyyy`, `www==d`, `wddddC` |
| 2 | the same, `PJ_POCKET=0` | the same times as without the code |
| 3 | quartet at rest, s = 12 | bass -5.6, ride +6.4 (+-0.3) after 16 beats |
| 4 | bass 8 ms early throughout, drums on the grid | the bass not moved; the drummer behind, more than without the lean |
| 5 | drums 8 ms early, the bass on the grid | the mirror of 4 |
| 6 | all 25 ms late together | no leans found; the pocket as in 1 |
| 7 | walking left hand, no bassist, gridded | left hand and bass drum 0 .. -5.6, right hand 0 .. +8.1 (seen: -2.5, +5.4 in the median) |
| 8 | the same played in | nothing of the piano moved, the ride behind (+6.2) |
| 9 | the same with a bassist | the bassist has B, the left hand not |
| 10 | trio, no ride, the bass in broken rhythm | `i`; every offset 0 (+-1 ms) at each fourth bar's beat 1; never over the limits |
| 11 | the last two bars, a straight passage | the offsets' decay towards 0 |
| 12 | the limits at 60 .. 320 bpm | 8, 12, 18 ms and 3 %, 4.5 % never passed by what is added |
| 13 | every file | no note ends before it begins; no note-off after its key's next note-on that was not so in the file; the same render twice |
| 14 | feathered and loud bass drum, comping and accented snare, a fill | the table in 4 |
| 15 | a file not jazz, a Latin one | nothing moved; 0.3 of it |
| 16 | consistency: within 8 bars of one groove at an even level | sd of (snare - bass), (ride - bass) over the bars under 2 ms (the target; not met or missed yet) |
| 17 | tempo: the mean of all offsets over the piece | no drift: each 8 bars' mean of 0.35 D + 0.65 B within 3 ms of m |
| 18 | subdivisions: the swing ratio of drums and bass, bar by bar | equal within 0.05 |
| 19 | the swing by tempo (1.3) | 2.4 at 100, 1.8 at 175, 1.2 at 250, 1.0 at 300 |

Then by ear: `listen/easy-pocket0-listen.wav` against `listen/easy-pocket1-listen.wav`, and `afteryou-pocket0/1`.

## 9. Knobs

`PJ_POCKET` (1: scales all; 0: off), `PJ_POCKET_SPREAD` (12 ms), `PJ_POCKET_COMMON` (6 ms; also scales the pianist's targets),
`PJ_POCKET_TAU` (4 beats), `PJ_POCKET_KAPPA` (0.5 a beat).
