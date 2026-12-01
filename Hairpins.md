# Hairpins

What a hairpin is, what pajupilli does with one today, and a plan for the part it does not do.
Section 1 is from the owner's notes of 2026-11-30. Section 2 is read from the sources
(`src/director.cc`, `src/velline.h`, `src/longnote.h`, `src/midifile.cc`) and `Director.md`.
Sections 3 to 7 are proposed. Nothing here was measured or listened to for this document; the
decibels are computed from the code's numbers at 20 dB a unit of level.

## 1. What a hairpin is

- **Crescendo (`<`):** opens outward: gradually louder.
- **Decrescendo or diminuendo (`>`):** closes inward: gradually softer.
- **Phrase shaping:** over a few beats or several bars, to shape tension, release and direction;
  not a sudden change of dynamic.

**Related:**

- *cresc.*, *decresc.*, *dim.* written as words, with or without a dashed line.
- *Wedge:* another name for the hairpin.
- *Messa di voce:* a voice's or a wind's swell from soft to loud and back (`<>`) on one held note.

**Beyond volume.** In Romantic and early modern scores (Chopin, Brahms, Schubert) performers and
analysts often read a hairpin as a wider cue: intensity, tone colour, agogic stress, rubato.
Opinions are mixed on how far that goes:

- **The strong claim.** Some composers did not mean `<` as crescendo nor `>` as diminuendo at
  all, but a change in timing, rhythm or intensity. The argument: if the sign and the word were
  the same thing, nobody would write *cresc.* and `<` at the same place, and Chopin and Brahms
  do (Beethoven perhaps too).
- **The answer to it.** Volume and intensity are a false dichotomy: musicians combine them
  without thinking.

Both can be true at once, and section 4 builds on that: the word is the long line, the sign is
a local gesture on top of it, and a gesture is never one thing.

## 2. What the code does today

### 2.1 Where a hairpin comes from

A MIDI file has no hairpins. They reach a part in five ways:

| Source | What | Code |
|---|---|---|
| The director invents them | one rise and fall for each phrase, to its climax | `src/director.cc`, "The arc" |
| The director, on one note | a long note's swell and fade | `kCueSwell`, `kCueSwellPeak` |
| The file's velocities | a run of rising or falling keys read as a line | `src/velline.h`, `PJ_VELLINE` |
| The file's own rides | expression (CC 11), CC 1, CC 2, pressure | `ridden`: the director leaves that part alone |
| The player itself | a long note shaped by what it hears | `src/longnote.h` |

### 2.2 The phrase's hairpin (the arc)

Level is 0 (pp) to 1 (ff), 0.5 as written; a unit is about 20 dB.

| Reading | Start | Climax | End | Up, down |
|---|---|---|---|---|
| Classical | 0.46 | 0.62 | 0.42 | 3.2 dB, 4 dB |
| Romantic | 0.46 | 0.70 | 0.42 | 4.8 dB, 5.6 dB |
| Baroque | terraces by texture, an echo 0.10 softer | | +0.03 in the last half bar | no hairpin |

- The piece's top phrase: its climax 0.06 higher.
- The climax is the phrase's climax note, kept between a quarter of the way in and an eighth
  before the end; with none, two thirds in.
- Straight lines between the three points.
- The melody 0.05 over, the other parts 0.02 under.
- `PJ_DIRECTOR_DYN` scales all of it.

### 2.3 On top of the arc

| What | Size | Where |
|---|---|---|
| A wind line's own arc | -0.03 at the phrase's start, +0.06 at its highest note, -0.05 at its end | `PJ_WIND_ARC`; Baroque x 0.5, Classical x 0.8; an accompanying flute a third |
| The drama | up to +-0.07 by how busy the whole band is against the piece's median | `PJ_WIND_DRAMA` |
| Messa di voce | Baroque 0.06, Classical 0.10, Romantic 0.16; a spoken Baroque wind 0.12 | notes of 1.5 beats and 0.8 s; not chords, not the bass |
| A long trill | about +-0.05: growing into a higher note, or dying at a phrase's end | `PJ_TRILL_SHAPE` |
| The sigh | the leaning note +0.05, its resolution -0.05 | Baroque winds, `PJ_DIRECTOR_SPEECH` |

- **The swell's shape:** up to its peak at 55 % of the note (35 % on a phrase's last note), then
  down past where it began, ending 0.3 of its depth under.
- **The file's velocities as a line:** three or more bound notes rising (or falling): the level
  glides through each note to the next one's, with plain attacks. One step that then stays is a
  terrace. What a note has over the line is its accent.
- **The player's own long note** (from 0.6 s, where the director gave no shape): over a busy
  band it grows to a hold by 60 % of its length (`PJ_OWN_EXPAND` 0.08); over a quiet one it
  sinks (`PJ_OWN_DECR` 0.06); leading into a higher, harder note it grows from 40 % on
  (`PJ_OWN_CRESC` 0.12).

### 2.4 What "louder" is made of, by instrument

| Instrument | The level becomes | Inside one note? |
|---|---|---|
| Winds | breath (each wind's share so that breath gives about 4 dB a unit) and gain; the horn turns its bell | yes |
| Brass section | each player's breath; an expression ride moves it too | yes |
| Singer | the breath's pressure, 14 dB from pp to ff (`PJ_SINGER_DRAMA_DB`), and a line of its own (up, down, swell, dip) | yes |
| Bowed strings, other held parts | the part's level line | yes |
| Piano, harp, guitar, mallets | key velocity x (1 + 1.1 x (level - 0.5)), at the note's start | no |
| Harpsichord | under 0.46 the hands go to the upper manual, between phrases | no |
| Organs | none: they take the shared time only; their own plans open the swell box | by the plan |
| Timpani | a held roll follows the expression | yes |

Colour follows only as the instrument's physics gives it: more breath is brighter, a harder
hammer is brighter.

### 2.5 Vibrato and time

- **Vibrato:** x 1.3 at a phrase's climax, x 0.7 on its last note.
- **Time is separate.** The director stretches time for fermatas, the final ritardando, and one
  place tied to a climax: 8 % slower over the half beat before the whole piece's top note
  (`PJ_DIRECTOR_RIT`). No other hairpin moves time.

## 3. What today's hairpin is not

- **It is level only.** The reading in section 1 (intensity, colour, agogic stress, rubato) is
  absent, except what level drags along.
- **It is always long.** One for each phrase. The short hairpin over a beat or two, aimed at one
  note, exists only as the messa di voce and the Baroque sigh.
- **It cannot be played on a note that cannot swell.** A piano's part gets a ramp of key
  velocities and nothing else. The pianists the debate is about had only time and touch for a
  `<>` on one note.
- **It is straight.** Linear in level between three points.
- **It is alone.** Where a line and a local gesture meet, there is no second layer to put the
  gesture in; adding it to the level would only double the line.

## 4. The plan: two layers, and a gesture of several strands

### 4.1 Two layers

This is the strong claim of section 1 taken as engineering: the word and the sign are
different objects.

| | The line (*cresc.*, *dim.*) | The hairpin (`<`, `>`, `<>`) |
|---|---|---|
| Length | bars | one note to about two bars |
| Aims at | a region: the phrase's climax | one note or beat: its apex |
| Mostly | level | intensity: time and colour first, level last |
| Today | the arc (2.2) | missing, but for the swell and the sigh |

Written together they do not double: the line carries the level, the hairpin adds its own
strands on top.

### 4.2 The strands of a gesture

One amount h, 0 at the hairpin's ends and 1 at its apex, drives all of them. That is the answer
of section 1 taken as engineering: not level or timing, but one intensity shown several ways.

| Strand | Towards the apex (`<`) | Away from it (`>`) |
|---|---|---|
| Level | louder | softer |
| Colour | brighter, more edge | rounder |
| Time | broadening; the apex a little late and a little long | caught up; the tempo back |
| Weight | notes longer, more bound | lighter, shorter, lifted |
| Vibrato | wider, sooner | narrower, later |

How much of each is a share, by style and by instrument. The shares are the thing to tune by
ear; none is fixed here.

### 4.3 Each instrument with the means it has

| Instrument | Level | Colour | Time and weight |
|---|---|---|---|
| Winds | breath | lips and breath: brighter | shared; notes more bound |
| Bowed strings | bow speed and weight | the bow nearer the bridge | shared; more bow to a note |
| Singer | pressure | the vowel more open | its own, over the band |
| Piano | velocity, note by note | the top voice brought out; more pedal at the apex | its main means: the apex placed late and given time, a chord spread |
| Harp, guitar | stroke | plucked nearer the bridge | as the piano |
| Harpsichord | none | none | all of it: over-legato into the apex, the apex late and long |
| Organ | the swell box, where there is one | stops, by its plan | as the harpsichord |
| Brushes, cymbals | weight on the head; a roll | where on the head or plate | the sweep's length |
| Synths | level | the filter (the knob rider turns it already) | shared |

`<>` on one note: a swell where the instrument can swell; where it cannot, a note placed a
little late and held, with what is under it softer.

### 4.4 Whose time

`Director.md` section 8 holds: no part changes its own time while the band plays together.

- **A hairpin of the whole band:** through the shared tempo map: a few per cent broader into the
  apex, caught up in the beat or two after, the average tempo unchanged.
- **A hairpin of one line over an accompaniment:** the line's own lean against a steady bass
  (the melody's rubato in `Baroque.md`, the pocket's equation in `Microtiming.md`), back on the
  beat by the hairpin's end.

### 4.5 Where short hairpins go, with no marks to read

The director already finds every place a composer would mark:

- an appoggiatura or a suspension and its resolution (`<` into the dissonance, `>` off it);
- a phrase's local peak that is not its climax;
- a syncopation held over the beat;
- a wide leap up to a long note;
- a long note alone (`<>`);
- a rising run of key velocities in the file (the file's own `<`).

By style:

| Reading | The line | The hairpin |
|---|---|---|
| Baroque | terraces | time and weight: the dissonance leaned on, no level to speak of |
| Classical | level | small; level and weight |
| Romantic | level, deeper | large; time and colour before level |
| Jazz, pop | the file's | the player's own, in the pocket's terms |

### 4.6 The shape

Straight lines are a first form. To try by ear:

- `<` growing late: little in its first half, most near the apex.
- `>` falling early, then lingering.
- The apex itself a moment, not a point: the level and the time arrive together and stay for
  the note.

## 5. Limits

1. **The file's own rides win.** A part with its own expression is not given another.
2. **One hairpin at a time in a part**, and not one on every note: most notes are plain.
3. **Small.** A few per cent of time, a decibel or two, a shade of colour. Success lives in
   subtlety: each strand chosen and refined on its own merit.
4. **The time strand never breaks the band's time** (4.4), and never moves a drummer's beat.
5. **Not in the final ritardando,** which has the time already.

## 6. Steps

1. **A second layer in the director:** short hairpins as objects (start, apex, end, depth),
   printed in its summary beside the phrases.
2. **Level only at first,** on the winds and strings, in the places of 4.5. Listen against
   today.
3. **The time strand** for a solo line over an accompaniment; then for the whole band through
   the tempo map.
4. **The piano's `<>`:** placement and voicing, no swell. This is the test of the idea: the
   hairpin heard on an instrument that cannot get louder.
5. **Colour and weight**, instrument by instrument, by the table in 4.3.
6. **The shapes** of 4.6.
7. **The harpsichord and the organ,** by time and weight alone.

## 7. Open, for the ear

- The shares: how much time against how much level, by style. The debate in section 1 is this
  question, and it has no answer on paper.
- Whether a late, long apex on the piano is heard as a hairpin or as hesitation.
- How short a hairpin may be before it is only an accent.
- Whether the line's level should thin where a hairpin's time is doing the work.
