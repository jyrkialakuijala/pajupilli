# Trills

What a trill is, what pajupilli does with one today, the exponential speed-up and slow-down the
owner asks for, and where a phrase's end finds the time for it. Section 1 is from the owner's
note of 2026-11-30. Section 2 is read from the sources (`src/director.cc`, `src/midifile.cc`,
`src/slurs.h`, `src/jazzplan.cc`, `src/jazzsinger.h`). Sections 3 to 7 are the plan. Nothing was
rendered or listened to for this document; the milliseconds are computed.

## 1. What a trill is

Two notes a step apart, alternating quickly. The form asked about:

| Part | What happens |
|---|---|
| The attack | on the upper neighbour, a semitone or a tone above the goal: a dissonance, leaned on |
| The oscillation | quick alternation between the neighbour and the goal |
| The resolution | slowing, or a crisp stop, and landing on the goal |

**Its names:**

- **Upper-note trill** (the Baroque trill, the *tremblement*): the standard way of the 17th and
  18th centuries. It begins on the upper note, not on the written one.
- **Appoggiatura-trill:** the first upper note held clearly longer than the rest: a suspension
  that then flutters down.
- **In pop, R&B and jazz:** a descending trill, an upper-neighbour run, a fall into a trill; a
  **shake** when the alternation is wider or looser.
- **From below instead:** a scoop up from a semitone under, then the trill: a slide into a
  trill, in blues and gospel, not Baroque.

## 2. What the code does today

### 2.1 Who trills

| Who | What | Code |
|---|---|---|
| A wind, a plucked part: a trill written out in the file | found and played alive | `src/director.cc` |
| The church organ: the same | its own rule | `src/midifile.cc`, `PJ_ORGAN_TRILL` |
| The tone-wheel organ | the registration thinned for a trill, the keys' clicks rising through it | `src/tonewheelplan.h` |
| The jazz guitarist | adds one of its own on a phrase's last note, one time in ten: the upper neighbour by the harmony, over at most half a second | `src/jazzplan.cc` |
| The singer, scatting | adds a turn at the start of a note of 1.3 s or more: up, up, the note, up, home, 85 ms a step | `src/jazzsinger.h`, `PJ_SINGER_TURN` |
| The wind players | know they are in a trill and slur it their own way: the embouchure held between the two notes, the fingers alone moving | `TrillSense`, `src/slurs.h` |

Nobody else: a written-out trill on a bowed string, a piano or a singer is played as written.
Adding cadential trills where the file has none is in `Baroque.md` as a plan; there is no code
for it.

### 2.2 How a written trill is found

Two keys one or two semitones apart, alternating; four notes or more (eight for the organ);
each under 0.18 s; each beginning within a 64th of the last one's end. A longer last note is the
landing, not part of the trill.

### 2.3 What is done to it

- **Level** (`PJ_TRILL_SHAPE`), on a trill of eight notes or more, about 0.05 of the dynamics:
  growing into a higher note; an emphasis three quarters in at a cadence; dying away at a
  phrase's end; an emphasis half-way otherwise.
- **The first note, when it is the upper one:** an accent (the leaned start).
- **A flute's:** tongued ta-ka, the ta firmer, the ka softer and shorter.
- **Time** (`PJ_TRILL_QUICKEN` 0.2; half that outside the Baroque), only where the file is on
  the grid or the director acts: begun slower, ending quicker.

**The time law today:**

- Each note is shorter than the one before by the same number of milliseconds: a straight line
  in note length.
- From 20 % longer than written to 20 % shorter: the end 1.5 times as fast as the start. A long
  trill is even for its first 40 %, then quickens, to 1.53 times. The organ's: 25 % either way,
  1.67 times.
- **The trill's start and end are kept.** It quickens inside its written span. Nothing around
  it moves.
- It only quickens. There is no slowing into the landing.

## 3. The exponential character

**The rule asked for:** a trill's speed changes by ratio, not by difference. In equal times the
speed is multiplied by equal factors. Speeding up, it starts almost imperceptibly and gathers;
slowing down is the same curve run backwards.

Why this and not the straight line:

- **The ear hears speed by ratio.** From 6 to 8 notes a second sounds like the same step as
  from 9 to 12. A straight line in note length puts most of the heard change at the fast end.
- **It has no edge.** A straight line reaches a note of no length if pushed far; that is why
  today's cannot go beyond about 1.5 times. The exponential can go to 3 or 4 times and every
  note keeps a length.
- **Both ends are one law.** Speed-up and slow-down mirror each other.
- **It is how things let go.** A ball left to bounce, a hand relaxing: each step a share of
  the last.

**The law.** A trill of N notes over a time T, its speed at the end R times its speed at the
start. Note i (from 0) begins at

    t(i) = T x ln(1 + (R - 1) x i / N) / ln(R)

For a slow-down, the same with the notes counted from the end. R = 1 is even.

**Worked: twelve notes in one second** (note lengths in ms):

| Law | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| Today (straight, 1.5 x) | 99 | 96 | 93 | 90 | 88 | 85 | 82 | 79 | 76 | 74 | 71 | 68 |
| Exponential, 1.5 x | 101 | 97 | 93 | 90 | 87 | 84 | 81 | 78 | 76 | 74 | 71 | 69 |
| Exponential, 3 x | 140 | 122 | 107 | 96 | 87 | 79 | 73 | 67 | 63 | 59 | 55 | 52 |

**What the table shows:** at today's depth the two laws are within 2 ms of each other. No one
would hear the difference. The exponential character is only there to be heard when the range
is wide: 2, 3, 4 times. So the change is two things at once: the law, and a wider range that
only the law allows.

**The appoggiatura-trill falls out of it.** At 3 or 4 times the first note is by far the
longest and each next one shorter by a share: the held upper note that "then flutters down"
of section 1. One law, turned up, gives both the plain upper-note trill and the leaned one.

## 4. The whole shape

A trill's speed over its length, each piece exponential:

| Piece | Speed | Size |
|---|---|---|
| The start | from slow up to the trill's own speed | 1 (none) to 4 times; a third to a half of the trill |
| The body | even, or a slight drift | |
| The landing | from the trill's speed down, or a crisp stop | 1 (the stop) to about 2 times; the last two to four notes |

Which shape, by where the trill stands (the same reading that chooses its level today):

| Where | Start | Landing |
|---|---|---|
| A cadence, the phrase's end | leaned, wide | slowing into the goal |
| Leading on into a higher note | moderate | none: it runs into the next note |
| Short, in passing | little | a crisp stop |
| A jazz shake | none: fast at once | a crisp stop, or a fall |
| From below (blues, gospel) | the scoop first, then quick | slowing |

**Limits a player has:**

- A fastest speed: fingers, a tongue, a throat each have one. The top speed is the instrument's,
  not the law's.
- A slowest that is still a trill: under about four notes a second it is a melody.
- The pair stays whole: the count is changed two notes at a time, so the trill still ends on
  the note it would have.

## 5. Making room

Today a trill quickens inside its written span. That works because what it gives at the slow
end it takes at the fast end. A shaped trill does not balance: a slow start and a slowing
landing both cost time, and the fast body cannot repay it without racing.

**What an end costs.** For a piece of n notes that would each last d at the trill's own speed,
slowed by R at its far end:

| R | The piece lasts | Or, in the same time, this share of the notes fits |
|---|---|---|
| 1.25 | 12 % longer | 0.90 |
| 1.5 | 22 % longer | 0.82 |
| 2 | 39 % longer | 0.72 |
| 3 | 65 % longer | 0.61 |
| 4 | 85 % longer | 0.54 |

Example: a landing of four notes at 80 ms each, slowing to half speed, lasts 444 ms, not 320:
an eighth of a second must come from somewhere.

**Where the room comes from, in the order to try:**

1. **Fewer alternations.** Drop a pair from the body. Nobody counts a trill's notes; the span
   stays, the neighbours do not move. This is the first and usually the whole answer.
2. **The landing note begins later.** The goal note is long at a cadence; the trill takes
   from its front, and its end stays. Not more than a share of it, and never so that the
   goal misses the harmony it resolves into.
3. **The note before gives.** The leaned upper note begins on the beat (the Baroque way), so
   room at the front comes from the trill's own body, not from stealing the beat before. A jazz
   or gospel trill from below may begin early.
4. **The breath after the phrase.** Where a rest follows and the line is alone, the landing
   and its release move later into the rest; the next phrase's start stays.
5. **The band's time.** At a cadence everyone plays, the room is a broadening of the shared
   tempo, caught up after: the director's map, never one part's own clock (`Director.md`,
   section 8; `Hairpins.md`, 4.4).

**What must not give:** the goal's arrival against the bass at a cadence the band plays
together; the next phrase's first note; a drummer's beat.

**The phrase's end has to know in advance.** The director already knows a trill's place, its
phrase and what follows it. It must choose the shape and the source of room together, before
the notes are moved: a slowing landing is only chosen where one of the five sources has the
time.

## 6. Steps

1. **The law.** Replace the straight line with the exponential one at today's range. By the
   table this changes nothing audible: a safe first step, and a check that the plumbing is
   right.
2. **The range.** A cadence's trill started 2 to 3 times slow, the room taken by dropping
   pairs. Listen on the Baroque wind pieces and the organ.
3. **The landing.** Slowing into the goal, the room from the goal note's front.
4. **The shapes by place** (section 4), from the same reading that sets the level.
5. **The other players:** bowed strings, the piano, the singer, whose written trills are plain
   today.
6. **Room from the breath and from the band's time.**
7. **Added trills** (`Baroque.md`): cadences where the file has none; the singer's and the
   guitarist's own, given the same law.

## 7. Open, for the ear

- **Which exponential.** Here: the speed multiplied by equal factors in equal times. Two
  relatives exist. Each note a fixed share shorter than the last (the bouncing ball) falls
  between this law and today's straight line. The speed easing towards its target and settling
  there (as the director's swing course does) changes most at first and least at the end, the
  opposite gathering. All three keep every note's length above zero; they differ in where the
  change is felt.
- How wide: 2, 3 or 4 times at a cadence, by style and tempo.
- Whether dropped pairs are ever heard as a thinner trill.
- How late a goal note may begin before the cadence sounds missed.
- Whether the level's shape should follow the same curve as the speed.
