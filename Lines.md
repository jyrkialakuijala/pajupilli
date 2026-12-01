# Lines: something is always going on

A rule for the instruments that hold a tone, and a plan for who is to keep it. The owner,
2026-11-30:

> thinking about the 'lines' in the music, especially if the instrument is like a trumpet,
> trombone, flute, singing voice or similar, there needs to be something always on-going, it
> cannot be just a flat line in all expression curves (unless it is on purpose a minimalistic
> expression piece, or some contrasting verse to more expression)

> midi files rarely have data about this, it would be the director's responsibility to
> understand if that is the case and build a coherent plan for the orchestra

> even if there are dynamic velocities it is not good enough, the velocities only describe the
> average or initial strength of the note, whereas cellos, violins, trumpets, flutes,
> accordion, etc. can modulate the volume/intensity during the note -- this during the note
> info is essential for performance and not available

> it may relate to when and if the vibrato begins

> having a decrescendo sound and a starting vibrato clashes somehow to my ear, ideally the
> volume would be stable if it is waiting for the vibrato and then only decrescendo after the
> vibrato has been on for a few cycles, or only in the end

Section 2 is read from the sources (`src/director.cc`, `src/director.h`, `src/midifile.cc`,
`src/performer.h`, `src/hornplayer.cc`, `src/longnote.h`, `src/jazzsinger.h`) on 2026-11-30.
Sections 3 to 8 are proposed. Nothing was rendered, measured or listened to for this document;
the decibels in 2.3 and the seconds in 5.2 are computed from the code's numbers. Marked **[built]** where the program
does it and **[plan]** where it does not.

## 1. The rule

**In a line, at every moment, at least one thing is on its way somewhere.**

- **Why.** A held tone is made new every instant: breath, lips, bow. Holding it is a decision
  at each moment, so there is no "nothing" for a player to do. And the ear stops hearing what
  does not change: a tone that stays the same for a second is furniture.
- **A line is longer than its notes.** It runs through short notes, through long ones and
  through the rests between them. Each note is going to something or coming from something.
- **Three things that are not the same:**

| | What | Does it count? |
|---|---|---|
| Unsteadiness | the body's own wander: breath, lips, the vibrato's speed | no: it is what is left when nothing is meant |
| A note's shape | what happens inside one note: a swell, a late vibrato | yes, if it differs from the last note's |
| The line's direction | where the phrase is going, over several notes | yes: this is the thing itself |

- **The same shape on every note is also a flat line**, one floor up. A vibrato that begins
  0.3 s into every note at the same depth is flat in the vibrato's own curve. A swell of the
  same size on every long note is flat in the swell's. The rule holds at each level: the note,
  the phrase, the verse.
- **Stillness is allowed when it is chosen** (section 6): a piece whose manner it is, a verse
  set against a fuller one, one note held straight before it opens. Then it is an expression
  too, and it needs something moving before or after it to be heard as one.

**Who has lines.** Fully: the winds and brass, the voice, the bowed strings, the harmonica, the
accordion's bellows, the pan flute, the synth leads. In part: a guitar or a sitar after the
pluck (bend and vibrato only). Not inside a note, but across notes: the piano, the harp, the
mallets, the harpsichord, the organ (their line lives in touch, length and time: `Hairpins.md`
4.3).

## 2. What moves today

### 2.1 The curves a line has

| Curve | Made of | Moved today by | Inside a note? |
|---|---|---|---|
| Level | breath, bow, the part's level | the phrase's arc, a wind line's own arc, the drama, the swell, the sigh, the file's velocities as a line, the player's own long note | yes |
| Colour | the lips, the air in the tone, the vowel, the bow's place, a mute | only what the level drags along; a mute for a whole phrase; a syllable's vowel fixed through its note | no |
| Pitch | the note's centre, a lean, a scoop, a fall | the tuning ear; slides and glides where a style has them | by the ear only |
| Vibrato | depth, speed, when it begins | x 1.3 at a climax, x 0.7 on a phrase's last note; speed +3 % with the accent | begins and stays |
| Air and noise | breath noise, how focused | set once for the instrument | no |
| Attack | the tongue's hardness, the syllable | the accent; a fast run's tonguing | at the start only |
| Length and binding | the note's end, the slur | the director's cue | |
| Time | where the note is placed | the shared tempo; the pocket; a solo line's lean | |

**The body's wander** (`PJ_WANDER`): the breath by a few per cent at about 1 Hz, the lips by a
few tenths of a per cent at about 2 Hz, the vibrato's speed by about 15 % and its depth by
about 20 %. **[built]** It keeps a tone from sounding like a machine. It has no direction.

### 2.2 What the director knows of the file

| The test | What follows | Code |
|---|---|---|
| The file is on the grid (90 % of its notes), its velocities flat (three values cover 90 % of each part), few tempo changes | **the director acts:** arcs, swells, accents, lengths, time | `d.acts` |
| Otherwise: "the file has its own performance" | **the director stays out:** a cue of the vibrato and the phrase ends only; the player's own long notes | `kCueOnly` |
| A part has any event of expression (CC 11), CC 1, CC 2 or pressure | **that part is left alone** altogether | `ridden` |

Three things about this:

- **It is all or nothing.** One verdict for the whole file, one for each part. No curve is
  asked about by itself.
- **A played file is taken to be complete.** Its keys have their own velocities and times, so
  the director stays out. But a velocity is one number for a whole note (section 3.1): the
  file says nothing about what happens inside a trumpet's note, about its colour or its
  vibrato. Those curves are then nobody's.
- **One event is enough.** A single expression message anywhere in a part marks it as having
  its own expression, and many files set expression once at the start and never touch it
  again. Read from the code; how often it happens in the files here is not counted (step 1).

### 2.3 Where a line is flat today

1. **A note between about 0.2 and 0.6 s with no swell.** The swell needs 1.5 beats and 0.8 s;
   the player's own shape needs 0.6 s. Under that a note has only the arc's slope: on a four
   bar phrase at 120 beats a minute about 0.6 dB a second, so 0.3 dB across a half-second note
   (computed). The phrase moves; the note does not.
2. **Any line where the director stays out.** No arc. The level is the key's velocity, held.
3. **A part with one stray expression event.** Nothing at all: no arc, no swell, and the ride
   it was left alone for is not there.
4. **Colour, everywhere.** No curve of its own. A note that does not change in level does not
   change in colour.
5. **Vibrato, once it is on.** The same beginning and the same course on each note (the first
   finding of `Vibrato.md`: the director's delay does not reach the winds and brass).
6. **Through a rest.** The level after a rest starts from the arc again, which is right where
   the director acts and is nothing where it does not.

**The one player where the rule is built: the jazz singer.** "No long note stands still"
(2026-11-26): a note of 0.6 s or more develops, the breath, the mouth's opening, the folds'
closure and the vowel's clarity moving together, growing if the level is on its way up,
receding if on its way down, else out and back, rarely in and out again
(`PJ_SINGER_DEVELOP`). This document is that rule for everyone, with a director over it.

## 3. The director's first job: what does the file say?

### 3.1 A velocity is not a note's dynamics

A velocity is one number, given when the note begins. On a piano that is all there is to say:
one hammer blow. On a cello, a violin, a trumpet, a flute or an accordion the player goes on
deciding the level for as long as the note sounds, and for that the file has nothing.

| What a note has | In the file |
|---|---|
| How strongly it begins | the velocity, perhaps |
| Its level over its whole length | the velocity, perhaps: the same number |
| How the level goes from its beginning to its end | **nothing** |
| When the vibrato begins, and whether | **nothing** |
| How its colour goes | **nothing** |

- **Even the one number is two things.** A higher velocity may mean a note stronger from its
  very beginning (an accent) or a note that belongs to a growing line. `src/velline.h` reads
  which, for the winds. **[built]**
- **So living velocities do not make a part complete.** They give the line from note to note.
  The inside of every note is still empty.
- **The rule:** for an instrument that holds its tone, the inside of a note is the director's
  always, whatever the velocities are. The one exception is a controller that really moves
  while notes sound.

### 3.2 Curve by curve

For each line and each curve by itself, before any planning:

| Curve | The file can say it with | It usually | The test |
|---|---|---|---|
| Level, note to note | velocities | does in a played file; not in a written one | their spread and whether they follow the melody's shape, or sit on a few values |
| Level inside a note | expression, breath, pressure, volume moved | does not, and a velocity never does (3.1) | does the controller move while notes sound? one value at the start is a setting, not a ride |
| Vibrato: whether, and from when | the wheel (CC 1), a wobbling pitch bend | does not | does it change within notes, and on which notes |
| Pitch gestures | pitch bend | sometimes, on a lead | bends at note starts and ends |
| Colour | brightness or filter controllers | almost never | the same |
| Length and binding | note lengths, overlaps | does in a played file | the spread of length against the grid |
| Time | note placement, the tempo map | does in a played file | the grid test, as today |

**The verdict is a table, not a word:** for each line, each curve is *the file's*, *partly the
file's* or *empty*. Printed in the director's summary with the reasons, as its other readings
are.

**Then:**

- **The file's curves are kept.** A real ride wins, as today.
- **Empty curves are the director's.** This is the common case and the reason for this plan.
  For the inside of a held note it is nearly every file.
- **Partly:** the file's is the line, the director adds only inside it: a file with living
  velocities and nothing within the notes keeps its velocities, read as a line (`src/velline.h`
  does this for the winds), and gets the inside of its notes from the plan.
- **A file that says a thing badly** (every velocity 127, a wheel pushed to the top and left)
  is treated as not saying it.

## 4. A coherent plan for the orchestra

A line kept alive by itself is restless. Sixteen lines each doing their own thing is noise.
The plan is made once, for all, from the top down.

### 4.1 From the piece to the note

| Scale | What is decided | From |
|---|---|---|
| The piece | how much life at all: its manner (section 6) | the style, the whole picture (`Director.md`, B) |
| The section | this verse against the last: more or less moving, and by which curve | the form (`Director.md`, C and D) |
| The phrase | where it goes: its goal, the way there, the way off | the climax, the harmony's tension, the words (`Director.md`, G and H) |
| The gesture | a short lean on one note or beat | `Hairpins.md`, 4.5 |
| The note | what its inside does, by its length (section 5) | its place in the above |

Every note then has a **direction**, one of four: *going to* a goal, *arriving*, *coming away*,
*waiting*. That one reading drives all its curves, the way one amount drives the strands of a
hairpin.

### 4.2 Who moves, across the orchestra

1. **One foreground.** The melody's line moves most. Where the melody passes from one player
   to another, the life passes with it.
2. **An answer moves when the melody rests** (the same reading as an ornament's free area in
   `Ornaments.md`, here for a line's inside).
3. **An accompaniment's held notes move least**, and as one: a section's chord swells as a
   chord, not player by player. A pad's note may stand still; that is its job.
4. **Players who share a line share its direction.** Two flutes in thirds grow together; a
   trumpet and a trombone in octaves arrive together. Each keeps its own body's wander.
5. **A doubled line has one shape and two colours:** the direction is common, each instrument
   shows it by its own means.
6. **Not all at once.** If every part swells into every bar line, the swell is the new flat.
   Lines that are not the foreground take turns.

### 4.3 Which curve carries it

- **One or two curves at a time,** and they take turns: a phrase that grew by level may next
  grow by colour, or by the vibrato coming sooner. This is the rule of `Director.md` D ("one
  or two axes for each return") one scale down.
- **By instrument:** each shows a direction with the means it has (`Hairpins.md`, 4.3). The
  flute's level hardly moves with its breath, so its life is colour and vibrato; the trumpet's
  is level and colour together; the trombone has the slide's lean as well; the voice has the
  vowel.
- **By style:**

| Reading | A line's life is mostly |
|---|---|
| Baroque | the long note's swell, the leaned dissonance, vibrato as an ornament; short notes by weight and length |
| Classical | level and binding; small |
| Romantic | level, colour and vibrato together; large |
| Jazz | a straight tone that opens late; the scoop and the fall; the place in the beat |
| Pop | little inside the note; the line between notes, and the verse against the chorus |

## 5. What a note's inside does, by its length

| The note | Its life | State |
|---|---|---|
| Under about 0.2 s | none inside. The line is the differences between such notes: level, length, the tongue, the place in time | **[built]** in part (the bar's weights, the tonguing, the accents) |
| 0.2 to 0.6 s | a tilt: leaning to the next note, or falling from the last; the colour with it; no vibrato, or a touch at the end | **[plan]** |
| 0.6 to about 3 s | a development by its direction (below) | **[built]** for the singer and, in level only, for the winds' own long notes |
| Longer | a small phrase: two or three parts, and a change of means on the way (first level, then the vibrato, then the colour) | **[plan]** |
| A rest | the line goes on. What follows continues from where the direction was heading; the breath is taken in the tempo and in the mood | **[plan]** |

### 5.1 A long note by its direction

| Direction | Level | Colour | Vibrato | End |
|---|---|---|---|---|
| Going to | grows from the middle on | brighter | late, widening | into the next note, no dip |
| Arriving | full at once, then eases | open | soon, full | held |
| Coming away | steady first, sinking only once the vibrato is on, or only at the end (5.2) | rounder, more air | in before the level goes, then narrowing | let go |
| Waiting | out and back, or still | hardly | late and little | plain |

**Never the same twice.** Of two notes alike in place and length, the second differs: by the
curve that carries it, by its size, by where its turn falls. Chance may choose among what the
direction allows; it never chooses the direction.

### 5.2 The level and the vibrato are one decision

When a vibrato begins, and whether it does, belongs to the same plan as the level inside the
note. A player does not start a clock for one and draw a curve for the other: the tone is
brought somewhere, and the vibrato is one of the ways it gets there.

**Today they are set apart:**

| | Set as | By |
|---|---|---|
| A long note's swell | a share of the note: its peak at 55 % (35 % on a phrase's last note) | the director |
| The player's own long note | shares too: grown by 60 %, a crescendo from 40 % | `src/longnote.h` |
| The vibrato's beginning | seconds: 0.3 s in, full 0.4 s later, each within 30 % by chance, on every note of a wind or a brass | the oscillator (`src/performer.cc`) |
| The director's own delay for it | seconds: 0.12 (Romantic), 0.2, 0.35 (Baroque) | the cue; only the bowed strings and the singer take it |

So on a note of one second the level peaks at 0.55 s and the vibrato is full at 0.7 s, after
the peak. On a note of four seconds the vibrato is full at 0.7 s and the level peaks at 2.2 s:
the vibrato has been running for a second and a half before the note gets anywhere
(computed). Neither knows of the other.

**One link exists.** A long note that sinks over a quiet band sinks less in its later part
once the vibrato is on: the vibrato holds it up (`longShapeAt`, up to three quarters of the
sinking taken away). **[built]** And a man scatting holds a long note straight and lets the
vibrato come about half-way through it. **[built]** Both are this section's idea in one case.

**The owner's ear (2026-11-30): a sinking level and a beginning vibrato clash.** The rule:

1. **While the note waits for its vibrato, its level is steady.**
2. **While the vibrato comes in, the level is steady** (or growing: the swell is not the
   complaint).
3. **A decrescendo begins only after the vibrato has been on for a few cycles,** or only at
   the note's end.

A reading of why, not the owner's: a vibrato coming in says the note is opening; a level going
down says it is closing. Said at once they cancel, and the vibrato sounds like a tone giving
way instead of one being given more.

**Today's code breaks this in three places** (read, not heard):

| Where | What happens |
|---|---|
| The player's own long note over a quiet band (`src/longnote.h`) | it sinks evenly from its very beginning: through the wait and through the vibrato's coming in. The vibrato only slows the sinking, later |
| A phrase's last note with a swell | the peak is at 35 %: on a note of 1.5 s at 0.53 s, and the level falls from there while the vibrato is still coming in (0.3 to 0.7 s) (computed) |
| A phrase's falling arc | the level slopes down across every note after the climax, whatever the vibrato does. Small: about 0.6 dB a second |

**What the rule costs in time** (computed with today's beginning and a vibrato of 5.5 Hz):
0.3 s of waiting, 0.4 s coming in, three cycles at 0.55 s: the earliest decrescendo begins
about 1.25 s into the note. So:

| The note | It can have |
|---|---|
| Under about 1.5 s | one of the two: a vibrato over a steady level, or a decrescendo with no vibrato, or a steady note let go only at its very end |
| 1.5 to 3 s | steady, the vibrato in, a few cycles, then the decrescendo over the rest |
| Longer | the same, or the decrescendo only at the end |

**Proposed: the vibrato's beginning is placed on the level's course, not on a clock.** Four
ways the two can stand to each other, chosen by the note's direction and the style; none of
them lets the level sink while the vibrato begins:

| | The level | The vibrato | Where |
|---|---|---|---|
| Together | grows to its peak | comes in with the growth, widest at the peak, narrowing after | the swell (messa di voce); an arriving note; the Romantic habit |
| Taking over | grows, then holds | begins where the growth stops, and keeps the held part alive | the straight tone that opens late (jazz); a note going to the next |
| Instead | steady | the only thing that moves: it comes in late and keeps the note alive | a quiet long note |
| Before | steady until the vibrato has been on a few cycles, then sinking; or sinking only at the end | in first, narrowing as the level goes | a note coming away; a phrase's last note |
| Neither | still | none | stillness on purpose (section 6); a short or a passing note |

**Whether at all:**

- Not on a note under about 0.3 s, nor on a passing note of a run: as the director has it
  today.
- Not on every long note. A line whose every long note opens the same way is flat one floor
  up (section 1). Some long notes grow by level alone, some by colour, some stay straight.
- More readily on the phrase's goal and on the note after a leap; less on the way there.

**What it needs:** the vibrato's beginning given as a place on the note's own course (at the
level's turn, a share of the note) and not only in seconds. `Vibrato.md` 10.3 has the field
for it (`from`: seconds into the note, or a share of it); the director fills the level's
course and the vibrato's plan for a note in one go.

## 6. Stillness on purpose

One amount, from still to moving, set at each scale:

| Scale | When still | What is left |
|---|---|---|
| The piece | a minimal manner: the style says so, or the piece's picture is unchanging by design | the body's wander; the line between notes |
| A verse | set against a fuller one: the plain first verse, the quiet one after the top | the phrase's direction, small; nothing inside the notes |
| A note | the straight tone before a late vibrato; a pedal under a moving line; a Baroque held note | its start and its end |
| A player | one of a section, one of a chord | the section's shape |

- **Stillness is planned like anything else:** the director says where, and what it is set
  against. It is an axis for saying a thing again (`Director.md`, D): still against moving.
- **It is never the default.** A line is still because the plan says so, not because nobody
  filled a curve in.
- **It is framed.** The verse before or after moves, or another line moves over it.

## 7. Limits

1. **Small.** A decibel, a shade, a vibrato a little sooner. Just over what the ear takes as
   change, chosen and refined: success lives in subtlety. Alive is not busy.
2. **Direction, not wobble.** Movement that goes nowhere is the body's wander and does not
   count.
3. **The file's own curves win,** curve by curve (section 3).
4. **The physics is not bypassed.** Every movement is a player's gesture: breath, lips, tongue,
   bow. A growing long note costs air; the breaths are placed with that in mind.
5. **A section is one line.** Its players do not each develop their notes.
6. **No part changes its own time while the band plays together** (`Director.md`, 8).
7. **What exists stays:** the arcs, the swells, the sigh, the long notes, the singer's
   development are this rule's first pieces, not things to replace.

## 8. Steps

1. **Count, before any sound.** For every line of a file, as the cues stand today: second by
   second, does any curve move with a direction? Print the share of each line's time where
   none does, and the per-curve verdict of section 3. On a written file, a played file and one
   with a stray expression event. This says how large the hole is and where.
2. **The verdict by curve** in place of "acts" and "ridden": a setting told from a ride; empty
   curves found.
3. **The director's phrase direction where it stays out today:** the four directions for each
   note, from the phrase and the file's own velocities, with the file's level kept.
4. **No sinking under a beginning vibrato** (5.2, the owner's ear): the player's own long
   note holds its level until the vibrato has been on a few cycles; a last note's swell does
   not fall while the vibrato comes in. A small change in `src/longnote.h` and the swell's
   peak; to be heard before and after on a quiet ballad's long notes.
5. **The singer's development for the winds and brass:** the long note by its direction, with
   colour and vibrato beside the level that `src/longnote.h` has. The level's course and the
   vibrato's beginning planned as one (5.2). Needs the vibrato's plan (`Vibrato.md`, 10: its
   beginning, rise and end for each note).
6. **The tilt** of the notes between 0.2 and 0.6 s.
7. **The orchestra:** foreground and turns (4.2), shared directions for doubled and parallel
   lines, a section's chord as one.
8. **Stillness as a choice:** the amount by piece and by verse, with the form.
9. **The check kept as a test:** the count of step 1 run on every reading, so a new flat place
   is seen when a later change makes one.
10. **Listen** to one line alone and then in the band, each step against the last: a trumpet
   ballad, a flute's Baroque slow movement, a pop verse and chorus.

## 9. Open, for the ear

- How little is enough, and where alive turns into restless.
- How long a tone may stand before it is heard as standing: a second is a guess.
- Whether a change of colour at a steady level is heard as life, or only together with level.
- Whether a still verse keeps its vibrato (still in level and colour only) or loses that too.
- Which of the four ways of 5.2 suits which instrument: whether a flute, whose level hardly
  moves, lives by "instead" most of the time.
- How often a long note should have no vibrato at all, by style.
- How many cycles "a few" is before the level may go: three is the guess used in 5.2.
- Whether a growing level under a beginning vibrato is always right, or only the sinking one
  is wrong.
- How much chance: whether a listener hears the pattern when the director always chooses the
  same curve for the same place.
- Whether the players of a section should each show a little of the direction by themselves,
  or none.
