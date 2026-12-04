# Breathing

The breath as the measure of a phrase, for every player and not only those who blow. The
owner, 2026-11-30:

> it would be great if there is some linkage to breathing in and out in musical phrasing, even
> the vibraphonist, pianist or the guitar player should breathe along with the music, to gently
> breathe out during the musical notes and take breath in before the phrase -- if there is a
> breathing analogy

And, the same day, a note on the drummer's breath (given in full in 3.4): paced across a
bar of four beats, or across a two-bar phrase at the slowest tempos; in through beats 1 and
2, out through 3 and 4; shallow, the shoulders still.

There is, and a first piece of it is built already: the pianist's breath (`Pocket.md` 1.7, the
owner's of 2026-11-29, off until heard). This document gathers what breathes today and
proposes one breath for every player and one for the band.

Section 2 is read from the sources (`src/director.cc`, `src/rideplan.cc`, `src/midifile.cc`,
`src/choir.cc`, `src/harmonica.h`, `src/jazzsinger.h`, `src/jazzplan.h`) and from `Pocket.md`
and `Microtiming.md` on 2026-11-30. Sections 3 to 9 are proposed; the seconds in 3.4 are
computed, and the pressures of section 4 are from memory with what follows from them
computed. Nothing was rendered or listened to for this document.

## 1. The analogy

**A phrase is one breath out. The breath in comes before it.**

It is more than a picture. Players who do not blow breathe with their phrases all the same: a
pianist before a phrase, a string quartet's leader to bring the others in, a conductor whose
upbeat is a breath made visible. What the breath gives:

| | Breathing in | Breathing out |
|---|---|---|
| When | before the phrase, in its tempo: the upbeat | through its notes |
| The body | drawn up, taut, ready | letting go, gently and evenly |
| What it says | what is coming: quick and shallow before something light, slow and deep before something long or loud | the phrase itself |
| Its end | the first note waits for it | the air runs low: the phrase must close, or the next breath be taken |

Four things follow, and each is audible without any breath being heard:

1. **A phrase has a human length.** Longer than a breath and it sounds superhuman; much
   shorter and it pants.
2. **A phrase has a default direction.** With nothing else meant, it lets go gently towards
   its end, as a spoken sentence sinks. This is the "something always going on" of `Lines.md`
   at its simplest.
3. **A beginning is prepared.** The note after a breath is placed, not merely started.
4. **A band can breathe together,** and that is how it begins together.

## 2. What breathes today

| Who | What | State |
|---|---|---|
| The winds | a breath at a phrase's end: 0.12 s taken off the last note, at most 17 % of it; in a running line a breath after 5 s at a good place, anywhere fitting after 9 s (`PJ_DIRECTOR_BREATHE`) | **[built]**: a silence, nothing more |
| The harmonica | real lungs: blow and draw, and their fill, which favours drawing when they run empty and blowing when full | **[built]** |
| The choir | staggered breathing in a long note: each singer out for 0.45 to 0.85 s, every 8 to 15 s, never together | **[built]** |
| The jazz singer | each phrase begins with its breath in, heard, before its first beat | **[built]** |
| The jazz guitarist | a phrase run straight into the next ends a breath early | **[built]** |
| **The pianist** | in before a phrase, as long as the rest allows and deeper before a long one (0.3 to 1.1 s); out after it where a rest follows. Heard only in a silence (60 dB under a forte). Felt in the body: taut after the breath in, letting go over 3 s; the touch 0.8 dB firmer to 0.8 softer and the time 3 ms early to 3 late with it; the first note after a breath waits for it. Only in a part on the grid: who played the file in breathed already | **[built]**, off until heard (`PJ_PIANO_BREATH`) |
| The band | a breath before a phrase's top: all late together, the downbeat 140 ms late, caught up over a beat | **[built]** (`Microtiming.md`) |
| The accompaniment | steps back as the lead breathes in | **[plan]** (`Microtiming.md`) |

**What this shows:**

- **The winds' breath is a gap, not a cycle.** Their lungs are a pressure, with no fill: no
  phrase runs out of air, no breath is deeper before a longer phrase, and nothing inside the
  phrase knows how far through the breath it is.
- **The pianist has the fullest breath in the program,** and it is switched off.
- **Each breath is alone.** No player's breath knows of another's.
- **The vibraphonist, the guitarists, the bowed strings, the bassist and the drummer do not
  breathe.**

## 3. One breath for every player

### 3.1 The state

Each player carries two slow numbers:

- **the fill:** how much air there is, 0 to 1;
- **the tautness:** how drawn up the body is, following the fill. Full lungs brace the body
  for as long as they are full; the reasons are in `Phrases.md`, 6.1.

Their course, the pianist's law made general:

    breathing in:   d(fill)/dt = (depth - fill) / t_in      t_in a part of a beat to a beat
    playing:        d(fill)/dt = -use                       use: by level and by instrument
    the body:       d(taut)/dt = (fill - taut) / t_body     t_body about a third of a second

- **For those who blow, the use is real:** louder and lower take more air. A loud phrase
  empties sooner, so it is shorter or its breath deeper.
- **For the others it is gentle and even:** the fill is then a clock of the phrase's age, as
  the pianist's is today (letting go over 3 s).
- **Each player has their own:** capacity, speed, depth. No two alike.

### 3.2 What it moves

Small, and all in one direction: taut is firmer and a hair early, let go is softer and a hair
late.

| | From taut to let go | The pianist's values, built |
|---|---|---|
| Touch, level | firmer to softer | +0.8 to -0.8 dB |
| Time | a little ahead to a little behind | -3 to +3 ms |
| Colour | brighter to rounder | follows the touch |
| Length | fuller to lighter | |
| The first note after a breath in | placed: waits for the breath's end | **[built]** |
| The last note before one | let go; where the phrase closes, a little broader | |

**With the owner's rule of `Lines.md` 5.2:** the breath's letting go is slow and belongs to
the line from note to note. Inside a held note it gives way to that note's own plan: no
sinking while a vibrato begins.

### 3.3 Each player's way of breathing out

| Player | In | Out |
|---|---|---|
| Winds, brass, voice | real: its length in the tempo, its depth by the phrase to come; heard, softly | real: the air used; the phrase's end may be chosen by what is left |
| Pianist | before the phrase; heard only in silence | touch and time **[built, off]**; the pedal changed with the breath |
| Vibraphonist | with the pedal up: the bars damped for the length of the breath | mallet weight easing; the pedal held through the phrase and lifted at its end |
| Guitarist | the left hand lets go, the strings stop: a real gap | the stroke's weight easing; strings left to ring within the phrase (`Strumming.md`) |
| Bowed strings | on the upbeat, with the bow coming to the string | the bow shared out over the phrase; a bow is a small breath in itself |
| Bassist | lightly, every two or four bars, without leaving the beat | the walking line's push easing towards the turn |
| Drummer | with the bar, while playing: a sip over the first half (3.4). And the larger one: the setup before a section | over the second half of the bar; after a setup, the downbeat it leads to and the time settling after |
| Accordion, harmonica | real: the bellows' or the breath's turn belongs at the join | real |
| Organ | the hands lifted: the only breath an organ has | none: the wind is a machine's. Its breathing is all in the lifts |
| Synth pads | none, unless given one | none: a machine. A lead played by a person breathes as a wind |

**Where a part has no rest to breathe in** (a running piano line, a walking bass): the breath
is taken while playing, as people do: no gap, only the body's cycle. In is a slight lightening
over a beat; the line goes on.

### 3.4 The drummer: a breath in the metre

The drummer's breath is of another kind. The others breathe by the phrase, in the rests. The
drummer has no rests and keeps the time, so the breath is paced by the bar and taken while
playing. The owner's note, for slow tempos (50 to 70 beats a minute):

| Cycle | When | In | Out |
|---|---|---|---|
| One bar, about 4 s at 60 | 50 to 70 beats a minute | beats 1 and 2: slow, shallow, through the nose, passing smoothly through the slap on 2 | beats 3 and 4: slow and steady, the body relaxing into the slap on 4 |
| Two bars, about 8 s | under 55, or for deep focus | all of the first bar | all of the second, anchoring the phrase's resolution |

- **Shallow and natural:** a sip in and a relaxed release, never a full lungful each cycle;
  the shoulders completely still.
- **Why shallow** (the owner's second note): full lungs brace the trunk and stiffen arm and
  wrist; breathing in is an active contraction, breathing out a passive release that softens
  shoulders and arms. So: not past about half to six tenths full in a slow ballad, and **the
  most delicate, laid-back left-hand slaps placed on the way out.**

**What it gives the playing** (a reading of the note, for the ear to judge):

- **The two backbeats are not the same stroke.** The slap on 2 is played on the way in, with
  the body a little braced: passed through, a shade firmer and a hair sooner. The slap on 4
  is played on the way out, with the muscles softening: the delicate, laid-back one, the
  stroke free and a hair later, and the bar comes to rest there. This sits on top of the
  accent 2 and 4 already have (`Hihat.md`).
- **Delicate strokes wait for the way out.** Where the drummer may choose (a ghost note, a
  soft tap, an answer in a gap), the softest ones fall in the second half of the cycle.
- **With the two-bar cycle, the bars are not the same bar.** The first is drawn up, the
  second settles. A two-bar pattern then has a question and an answer without one stroke
  changed.
- **"The shoulders still" is a limit:** the breath never moves the beat. It moves weight and
  tone within the drummer's own spread of time, a millisecond or two, no more.

**At other tempos** (proposed, not in the note): the cycle is the number of bars, one, two or
four, that keeps a breath between about 4 and 8 seconds. Two bars are 4 s at 120 beats a
minute; four bars are 4.8 s at 200 (computed). So the breath slows the drummer's shaping
down to the phrase as the tempo rises, which is how fast playing is felt: in fours and
eights, not in beats.

**Who else breathes by the metre:** whoever keeps the time. The walking bassist, with the
drummer and in the same cycle; a strumming guitarist, whose hand is a pendulum already
(`Strumming.md`); a pianist while comping. When the same player takes the melody, the breath
goes back to the phrase.

**The two kinds together.** The melody breathes in before its phrase, most often over the
last beat or two of a bar: just where the drummer is breathing out. So the lead's in-breath
is carried by the rhythm section's release, and the lead's first note meets the drummer's
next breath in. That is the coupling "in turn" of section 5, between the two kinds.

### 3.5 Heard or felt

- **Heard:** the winds and the voices, softly, where the music is quiet enough; the pianist
  only in a silence. Nobody else.
- **Felt:** everyone. The breath's whole use for a vibraphonist, a guitarist or a drummer is
  what it does to the playing.
- **Never a feature.** A breath that draws the ear is a noise.

## 4. The lungs' pressure: what it does to level and time

The owner, 2026-11-30:

> we need to think how the lung pressure could affect velocity and microtiming, perhaps this
> will improve phrasing

Section 3 has the fill. The playing does not feel the fill; it feels the pressure. This
section puts the pressure between the two.

The pressures in 4.1 are from memory of the writing on breathing mechanics and on blowing
pressures, not looked up for this document; what is worked out from them is marked computed.
What the code does is read from `src/hornplayer.cc`, `src/harmonica.cc` and `src/midifile.cc`.

### 4.1 Two pressures, and the effort between them

**The chest's own.** A filled chest is a stretched spring: left alone it pushes its air out.
An emptied one pulls air in. Between the two is the place of rest, where it does neither.

| Fill | The chest's own pressure |
|---|---|
| full, 1.0 | about +3 kPa |
| 0.7 | +1.5 (computed, a straight line) |
| rest, about 0.38 | 0 |
| 0.2 | -0.9 (computed) |
| empty, 0 | about -2 |

About 0.5 kPa for each tenth of the fill above rest (computed).

**What the note wants.** By instrument, and within one by level and register:

| | Wants, mezzo-forte in the middle | The chest gives that by itself at fill (computed) |
|---|---|---|
| Recorder | 0.3 kPa | 0.44 |
| Soft voice | 0.5 | 0.48 |
| Flute | 0.6 | 0.50 |
| Voice | 1.0 | 0.59 |
| Tuba | 1.5 | 0.69 |
| Loud voice, trombone | 2.5 | 0.90 |
| Clarinet | 3.5 | never |
| Trumpet | 4, far more high and loud | never |
| Oboe | 4.5 | never |
| Whoever does not blow | 0 | 0.38: at rest |

**The effort is the difference:**

    effort = wanted - the chest's own (fill)

- **Under zero: holding back.** The muscles that breathed in stay on, to keep the chest from
  giving too much.
- **Zero: the note plays itself.**
- **Over zero: pushing,** with the belly.

**Whoever does not blow wants nothing.** Their effort is only the holding back, less and less
down to rest. So one law covers the flautist and the pianist, and section 3's "the tautness
follows the fill" is this law with nothing wanted.

### 4.2 Three kinds of blowing (computed from 4.1)

| | From a full breath |
|---|---|
| Low pressure: recorder, flute, soft voice | held back for half the breath and more; the hard thing is a soft start on full lungs |
| Middle: voice, tuba, trombone | held back briefly, then pushed |
| High: clarinet, oboe, trumpet | pushed from the first note, more and more |
| Not blowing | held back all the way, never pushed |

- **A flute phrase** of 8 s at 0.6 kPa, from fill 0.9 to 0.25: held back for the first 4.9 s,
  pushed for the last 3.1. The effort runs from -1.9 to +1.3 kPa.
- **A trumpet phrase** at 4 kPa, from 0.9 to 0.5: the push grows from 1.5 to 3.4 kPa, 2.3
  times, for the same sound. Down to 0.3 it is 3 times.
- **A sung phrase** at 1 kPa, from 0.9 to 0.2: the note plays itself 45 % of the way in.

So the same breath is a different thing to each: the flautist's easy moment is in the middle
of the phrase, the trumpeter's is its first note.

### 4.3 What the code does today

- **The horn player's pressure has no memory.** It is worked out from the note, the level and
  the accent, and reached with a time constant of 8 ms on a tongued note at velocity 64 (2.7
  ms at 127, 16 at 24; computed from the code's law) and 40 ms on a breath start. The
  thirtieth note of a breath gets what the first would.
- **The velocity goes to the pressure** within 60 ms, note by note, and to the tongue as well.
- **Its unsteadiness is fixed:** 3 % at about 1 Hz, wherever in the breath.
- **Pressure is worth tens of milliseconds:** the code's own note says a middle C takes about
  120 ms to speak without the start's push and about 55 with it.
- **Higher wants more:** for the brass by the frequency to the power 1.45, so 2.7 times for an
  octave (computed).
- **The harmonica has a fill** (about 3 litres to spend) and uses it only to choose between
  blowing and drawing.
- **The pianist's tautness is a clock:** 1 at the breath's end, falling with 3 s; the touch
  and the time cross zero 2.1 s after the breath (computed). The breath's depth is kept (0.5
  to 1.0, by the phrase's length) but sets only how loud the breath is heard, not the size of
  the swing.
- **The director's cues** have a level for a note and nothing for its time or its air.

### 4.4 What the pressure does to the level

1. **A course under the velocities.** The pressure reached leans the way the effort does:
   plenty while holding back, short while pushing. Over a breath the level sinks gently from
   first note to last. Speech does the same through a sentence, for the same reason.
2. **Steadiness follows the effort.** A muscle is less even the harder it works. So the
   wander is least where the note plays itself and grows to both sides, most at the end of a
   long breath. For the flute the steadiest notes are in the middle of the phrase; for the
   trumpet each is a little less steady than the one before.
3. **The ceiling falls.** The hardest push there is, is the chest's own and the muscles' most
   together, and both fall with the fill. The loudest notes are to be had only early in a
   breath. That is the reason under the breath before a top, which the band has (the
   Luftpause, built).
4. **Register rides on it.** A rising line wants more pressure while the chest gives less:
   the effort grows from both sides. A falling line wants less as the chest gives less: **a
   phrase that falls through its breath costs nothing.** It is a sigh, and that is why it
   rests.
5. **What a velocity then is.** The velocities are a wish for each note; the lungs are one
   slow body and make a line. The chest can pulse about six times a second at most (from
   memory, of fast sung runs). Sixteenths are 6 a second at 90 beats a minute and 8 at 120
   (computed). So in a fast run the level is one line, and the difference from note to note
   is the tongue's: a harder or softer start, not a louder or softer note. **Split the
   velocities: the slow part to the pressure, the quick part to the tongue.**

### 4.5 What the pressure does to the time

1. **When a note speaks.** Held back, the pressure is there at once: the muscles only let go.
   Pushed, it must be built: slower and less even. So early in a breath a note speaks
   promptly, a hair ahead; late in it, a hair behind. The same direction as the pianist's law
   (built). A player hears this and makes up most of it; what is left is small.
2. **Three kinds of entry,** where today there is one:

   | Entry | How it starts |
   |---|---|
   | After a full breath, taken in the tempo | placed: it waits for the breath (built, the pianist), then speaks at once |
   | After a snatched breath | a little late and a little hard (the jazz singer's quick breath is 3 dB louder, built) |
   | After a rest with no breath taken | on the air that is left: if that is under the easy point, a softer and slower start |

   The director chooses at each rest whether a breath is taken. The notes are obeyed and no
   two entries need be alike.
3. **Hurrying when the air is short.** At the end of too long a breath a player presses on.
   This is the opposite of 1, and a fault more than a manner. A planned phrase should not run
   short; whether a trace of it belongs anywhere is for the ear.
4. **Those who do not blow.** Their effort is the holding back alone: the trunk braced by the
   held chest, the stroke firmer and sooner; let go, freer and later. Two things to add to
   what is built:
   - **The swing by the breath's depth.** A sip from fill 0.40 to 0.55 raises the chest's own
     pressure from 0.1 to 0.8 kPa: a quarter of a full breath's (computed). So where the
     pianist's full breath moves the touch 0.8 dB and the time 3 ms either way, the
     drummer's sip moves them 0.2 dB and 0.7 ms. That agrees with "the shoulders still" (3.4).
   - **The held breath.** In a hard passage a player shuts the throat and holds: the pressure
     stays and is not let go, the tension climbs, the notes harden and hurry. The cure is in
     `Phrases.md` 6.4: out through the hard passage.

### 4.6 One law for all, with starting values

    R(fill)   the chest's own pressure: 0 at rest, +3 kPa full, -2 empty
    effort  = wanted - R(fill)                      wanted: 0 for whoever does not blow
    e       = (effort - its average over the phrase) / 2 kPa

    level   -= kL * e                               dB
    time    += kT * e                               ms
    start   *= exp(kA * e)                          how slowly the pressure rises
    wander  *= 1 + kW * |effort| / 2 kPa

| | Start with | Why |
|---|---|---|
| `kL` | 0.8 dB | the pianist's, built |
| `kT` | 3 ms | the pianist's, built |
| `kA` | 0.25 | a start a quarter slower at the end of a long breath |
| `kW` | 0.6 | the wander from 3 % to about 5 % at 2 kPa of effort |

- **About the phrase's own average:** the phrase's level stays the director's and its place
  stays the pocket's. The pressure moves only the course inside.
- **Slow:** it belongs to the line from note to note. Inside a held note the note's own plan
  holds, with no sinking while a vibrato begins (`Lines.md` 5.2).
- **Each player's own:** rest, capacity and what is wanted differ. The wanted pressure is
  known already to each wind's player in the code.

### 4.7 What it gives the phrasing

- **The default direction gets a reason and a size.** A phrase with nothing else meant sinks
  by what the effort says, more for a long loud one than for a short soft one.
- **Where the breath was taken is heard in every note after it,** not only as a gap.
- **The breath's depth is a choice with a price.** Deep: braced, a strong start, a long line.
  A sip: free, a soft start, a short line. A soft phrase wants a shallow breath. The owner's
  note on the drummer (3.4) says this for the kit; it holds for the flute.
- **A top wants a fresh breath; a falling close wants none.**
- **A check for the director:** the effort over each planned phrase. Where it passes what a
  player has, breathe earlier or play softer; where a line climbs to its end, breathe before
  the climb.

### 4.8 Limits

1. **The figures are from memory.** The order of the instruments matters more than the
   kilopascals; before any of it is built the figures are to be looked up.
2. **Not over a file that was played in:** its velocities and times hold this already.
3. **The player makes up most of it.** What is left is a trace, and the amounts are the ear's.
4. **The director's arc wins** (limit 6 of section 7).

## 5. The band's breath

Breaths are coupled, as the players' time is in `Microtiming.md` and vibratos may be in
`Vibrato.md` 10.4.

| Coupling | What | Where |
|---|---|---|
| Together | all breathe in at once: a shared upbeat. The leader's breath is one beat (or half) before the entry, in the new tempo | the piece's first note; after a fermata or a general rest; into a new section |
| Following | the accompaniment's breath leans to the melody's: lighter and a hair later while the lead breathes in | every phrase join of a led texture |
| In turn | one breathes in while the other plays: call and answer are two breaths half a cycle apart | the drummer's answer in a soloist's gap; a horn section against a singer |
| Staggered | never together, so the sound has no hole | a section's long note (the choir, built) |
| Free | each their own | a loose, many-voiced texture |

**Sizes of breath,** by what follows:

| | Length | Before |
|---|---|---|
| A sniff | a part of a beat | a comma inside a phrase |
| A breath | 0.3 to 1.1 s (the pianist's range) | a phrase |
| A deep breath | a beat or more; the band's time may wait for it | a section; the piece's top |
| The first breath | a full upbeat, in the tempo to come | the piece's first note |

- **The breath is the handle on muscle tension:** `Phrases.md`, section 6, has the course of
  tension through a phrase and what each kind of join does to it.
- **A fused join** (`Phrases.md`) is a breath skipped. The fill goes on falling through both
  phrases, the body stays taut longer, and the breath after is deeper. That is why it is felt.
- **A breath held:** before the top, the in-breath taken and not yet let go: the band's
  Luftpause, built.

## 6. What the director does with it

- **The breaths are the phrases.** Finding phrases and placing breaths are one job; today
  the director finds the phrases and only the winds get a breath out of it.
- **A breath plan for the piece:** for each player where it breathes in, how deeply, and
  which coupling holds there; printed with the phrases.
- **Depth says what comes:** the level, the length and the place of the phrase in the form
  (`Director.md`, C and D) set the breath before it. A verse that is to be still breathes
  shallowly.
- **For the winds the plan is checked against the air:** a phrase the fill cannot carry gets
  an earlier breath or a softer level; a fused join is allowed only where the air lasts
  (`Phrases.md`, 4.3).
- **A played file has breathed already** in its touch and time. There the plan adds only
  what the file cannot hold: the winds' and singers' own air, the heard breaths, the inside
  of held notes.

## 7. Limits

1. **Small.** The pianist's 0.8 dB and 3 ms are the size. Each amount chosen and refined on
   its own merit.
2. **A melody does not breathe at every bar.** Its breath belongs to the phrase. Only the
   timekeepers breathe by the bar (3.4), and theirs is a sip.
3. **Never against the band's time:** the breath moves a player inside the pocket's limits
   and never the beat. The drummer's own breath least of all: the shoulders still.
4. **Not heard except where it would be.**
5. **Not laid over a breath that is there:** a part someone played in is left its own.
6. **The breath is not the arc.** The director's hairpins and climaxes say where a phrase
   goes; the breath is the body under them. Where the two disagree, the arc wins and the
   breath is only the remainder.

## 8. Steps

1. **Hear the pianist's breath,** which is built and waiting: one piano piece with
   `PJ_PIANO_BREATH` off and on. Its size and its law are the model for the rest.
2. **The winds' lungs get a fill:** air used by level and register; the breath's depth by the
   phrase to come; printed. No change of sound yet, only a check that the phrases fit.
3. **The winds' breath in the tempo:** its length a part of the beat, the first note placed
   after it.
4. **The vibraphonist and the guitarist:** the felt breath of 3.2, and the pedal or the left
   hand at the join.
5. **The bowed strings, the bassist.**
6. **The band's breath:** together at entries; the accompaniment following the lead.
7. **The drummer's breath by the bar** (3.4): on a slow brushed ballad, the slap on 2 and
   the slap on 4 told apart by it; then the two-bar cycle. Listen against today.
8. **The drummer's setup as the larger breath in.**
9. **The breath as the check on phrases:** fused joins, long lines.
10. **The pressure, printed** (section 4): for each wind's phrase the fill, the effort at its
    first and last note and where the note plays itself. No change of sound; it shows
    whether the phrases the director finds are ones a player could blow.
11. **The pianist's swing by the breath's depth** (4.5): a small change to what is built, to
    be heard with step 1.
12. **The winds' course from the effort** (4.6): level and wander first, then the start and
    the time. One instrument, one slow piece, against today.
13. **The velocities split** (4.4): the slow part to the pressure, the quick part to the
    tongue, on a fast tongued run.

## 9. Open, for the ear

- Whether the felt breath is heard at all on a vibraphone or a guitar at these sizes, and
  whether it should be.
- How far the heard breath of a wind may come up before it is a feature.
- Whether everyone breathing together at each join sounds like one body or like a march.
- Three seconds for the body's letting go: right for a ballad; for a fast piece perhaps a
  number of beats instead.
- Whether a still, minimal verse breathes shallowly or not at all.
- For the drummer: the sizes. Firmer and sooner on 2, softer and later on 4 is what the notes
  say; how much, and whether the time moves at all or only the tone, is for the ear.
- Whether the bassist shares the drummer's cycle or keeps a phrase breath of their own.
- Whether the pressure's course is heard as phrasing or only as a weaker end. The sizes in
  4.6 are the pianist's, carried over; a wind may want more.
- Whether a note late in a breath should come later (it speaks slowly) or not at all later
  (the player makes it up).
- Whether the trace of hurrying on short air belongs anywhere.
- A vibrato from the breath is a pulse of this same pressure. What a long breath's end does
  to it is not thought through here (`Vibrato.md`).

## 10. The trumpet's breath

The owner's notes on trumpet breathing (2026-12-01), and what each became
(`src/breathplan.h`, `src/airnoise.h`; on with `PJ_LINES=1`, or alone with `PJ_TP_BREATH=1`; off
until heard). The open and the muted trumpet, one line at a time; not a brass section.

| The note says | Here |
|---|---|
| Through the corners, the lips' centre anchored; "oh" | The lips are not reset: the next note is begun as any tongued one. About 5 l/s; the sound of an open throat (350 Hz to 2.4 kHz) |
| Low and fast | Its length bounds what it takes: 0.12 s gives 0.6 l, 0.5 s 2.5 l |
| In tempo, on the subdivision before the entrance | The last quarter, third, half or whole of a beat before the next note; the note before stops there |
| Rebounding, never held | The breath ends at the next note, wherever swing or time has moved it |
| 60 to 80 % | The depth is what the phrase to come needs; past 60 % costs a little, past 80 % steeply |
| The nose, long and quiet | In a rest of 1.5 s or more before a soft note, or before a soft first one |

- **The breaths of a line are chosen together,** over the lungs' state: the cheapest way
  through, where a breath costs by its place (a phrase's end, a long note, a leap: little; a
  climb, a leading note: much; inside a sigh: never) and by what it takes of the note before.
- **Quick lines** have no subdivision to spare: a sip of 0.07 to 0.2 s out of one note.
- **Air used** (from memory, to be looked up): 0.16 l/s at mezzo-forte, ten times for 25 dB,
  a little less going up; 4.5 l in all.
  **Looked up 2026-12-04, the figures kept.** Kruger, McClean and Kruger (ICMPC9, Bologna 2006, "A Comparative
  Study of Air Support in the Trumpet, Horn, Trombone and Tuba"; flow measured in l/s at the bell) give only the
  directions: the mouth's pressure rises and the flow falls as the pitch rises, on all four, both moving with the
  dynamics; the larger bores take less pressure and more flow in their own ranges (the x1.5 and x2.1 below); the
  same pitch is not the same air on different instruments, against Jacobs. Their figures are in a plot with no
  numbers in the text. Fletcher and Tarnopolsky (JASA 105(2), 1999, 874-881): mouth pressures 4 to 13 kPa for high notes,
  25 kPa the most any player reached; twice the pressure about +3 dB; the lips' generator at most ~1 W at 25 kPa,
  at an efficiency of 0.1 % (soft) to 3 % (loud). The loudest flow is then ~1 W / 0.03 / 25 kPa = 1.3 l/s. The plan's
  rule gives ~1.0 l/s for fortissimo, 20 dB over mezzo-forte. The mezzo-forte 0.16 l/s itself stays unconfirmed by a
  number read from a page.
- **The level** leans by the effort (4.6) by 0.8 dB for 2 kPa, under the volume line.
- **The other brass** (2026-12-03): the horn, the trombone and the tuba breathe by the same plan,
  their tones taking x1.0, x1.5 and x2.1 the trumpet's air at a key (`PJ_BRASS_BREATHS`; from memory
  of Bouhuys 1964, to be looked up: mezzo-forte in the middle of each about 0.15-0.2, 0.3 and 0.5 l/s; its abstract
  gives only the range, under 0.05 to over 1.6 l/s over 15 instruments, J. Appl. Physiol. 19(5) 967-975).
  A trombone line of 64 notes in four phrases: 8 breaths. Not heard yet.
- **Not done:** the start's slowness and the steadiness by the effort; stale air let out in
  long rests; the reeds and flutes with their own air.
