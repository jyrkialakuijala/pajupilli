# Phrases and their joins

What happens between two phrases, what pajupilli does there today, and one variation the owner
asks for: two phrases fused into one. The owner, 2026-11-30:

> sometimes (rarely) two phrases may be fused in one context, the note elongated right to the
> beginning of the next phrase, and played as a single, particularly if there is a 2-bar phrase
> concatenated with another 2-bar phrase, then making the 1st as long as possible with a quick
> transition to the second can be an interesting variation -- obeying the notes but having
> variation

And, the same day: "add breathing to Phrases.md as a method to control muscle tension"
(section 6; the breath itself is in `Breathing.md`).

Section 2 is read from `src/director.cc` on 2026-11-30. Sections 3 to 10 are proposed. Nothing
was rendered or listened to for this document; the seconds in 4.3 are computed.

## 1. A join

A join is the end of one phrase and the beginning of the next. Four things happen there: the
last note is let go, there is a silence (written, or made by the player), air or bow is taken,
and a new note begins. Each can be done in several ways, and the notes stay as written in all
of them.

| Join | The last note | The silence | The next note | Says |
|---|---|---|---|---|
| Breath | tapers, a little short | a breath | a new beginning | two sentences |
| Lift | short, no taper | a hair | lightly begun | a comma |
| Long breath | tapers early | longer than written | placed, perhaps late | a paragraph |
| **Fused** | held and kept alive, right to the next note | none | reached by a quick, bound transition | one sentence where two were expected |
| Elided | is the next phrase's first note | none | | in the notes: the file's doing |
| Overlapped | still sounding when another part begins | none in the whole | another player's | in the notes: the file's doing |

The first three differ in size. The fused join is a different kind: it takes the join away.

## 2. What the code does today

- **Phrases are found** where everyone rests together for half a beat or more, or where the
  melody rests on a long note; none shorter than a bar; none longer than eight bars (split in
  fours).
- **A phrase's last note** is marked (`kCuePhraseEnd`): it tapers; its vibrato is 0.7 of the
  usual; it is not bound to what follows; a swell on it peaks early, at 35 %.
- **Where the next phrase follows with no rest,** the last note gives up a breath: about
  0.12 s, at most 17 % of the note.
- **A wind line that runs on without a rest** looks for a breath after 5 s (`PJ_DIRECTOR_BREATHE`)
  at a good place, and takes one anywhere fitting after 9 s: 0.15 s, at most 40 % of a note.
- **Each phrase has its own arc:** up to its climax, down to its end (`Hairpins.md`, 2.2).
- **A phrase said again at once** is keyed a little differently each time: its short notes
  longer or shorter (`PJ_DIRECTOR_REPEAT`). Touch only; the join between the statements is the
  same each time.
- **The drummer's hand answers a phrase's end** in the gap after it (`PJ_SNARE_TAPS_LISTEN`),
  and other players add into that gap (`Ornaments.md`, section 2).

**What follows from this:**

- **Every join is a breath.** There is one kind, and its size hardly varies.
- **The director only ever shortens a note.** Its lengths are 1 or less. Apart from a fermata
  and a final chord, no note sounds past its written end, so nothing can be held through a
  rest.
- **A written rest is always silent** in the part that has it.

## 3. The fused join

### 3.1 What changes

Two phrases A and B, with a rest between A's last note and B's first.

| | With a breath (today) | Fused |
|---|---|---|
| A's last note ends | where written, tapered | at B's first note, less only the transition |
| The rest | silent | filled by the held note |
| The air | taken in the rest | none: one breath for both |
| B's first note | a new beginning: the tongue, a new bow | bound: a slur, the bow kept going, a voice's glide |
| The level | two arcs, each up and down | one arc over both |
| A's last note's inside | sinking | kept alive, going to B (`Lines.md`, 5.1) |
| A's climax | the phrase's top | a local peak on the way (`Hairpins.md`: a short hairpin) |

**Obeying the notes:** every note begins where the file has it, at its pitch. One note ends
later than written. Nothing is added and nothing is left out.

### 3.2 The held note

It is the longest note around and it is doing a job: it carries one phrase into the next. By
`Lines.md` it is a note *going to* something, not one *coming away*:

- Its level holds, then grows a little towards B. It does not taper.
- By the owner's rule (`Lines.md`, 5.2) its level does not sink while a vibrato begins. Here
  it does not sink at all.
- Its vibrato, where the style has one, comes in where the written note would have ended:
  the listener hears the note turn from an ending into a bridge at that moment.
- Its colour opens towards B.

### 3.3 The transition

"As long as possible with a quick transition": the held note runs to the last moment, and the
change to B's first note takes only what the instrument needs.

| Instrument | The transition |
|---|---|
| Winds, brass | a slur: fingers or lips alone, the breath kept on (`src/slurs.h`, practised) |
| Trombone | the slide, quick; or a soft tongue with the breath kept on |
| Bowed strings | in one bow, or a bow change with no gap |
| Voice | the vowel held to the last moment; the next syllable's consonant is the transition |
| Accordion, harmonica | the bellows or the breath kept in one direction |
| Piano, guitar, harp | cannot lengthen a note; the nearest thing: no lift, the pedal or the string left to ring over the join |
| Organ | the key held to the next; no gap |

Where B begins on the same note as A ended, a bound transition is no transition at all: a
light tongue or a new bow is needed there, with no gap.

### 3.4 Why it works

- **The listener expects the breath.** A pair of two-bar phrases has trained the ear to hear
  a gap at the half-way point. When the gap does not come, the tension that would have let go
  is carried on.
- **Four bars become one arch** instead of two small ones. The piece breathes more slowly for
  a moment.
- **It is rare.** Heard often, it is only a legato player.

## 4. When

### 4.1 Where it fits

1. **Two short phrases that belong together:** two bars and two bars, a call and its answer,
   a phrase and its repeat. The owner's case.
2. **On a return, not the first time.** The ear must have had the breath once to miss it.
   The first statement breathes; a later one may fuse. This is one more way of saying a
   thing again (`Director.md`, D).
3. **Where the phrases rise:** B begins at or above A's end, or the harmony pulls on from A
   to B. A held note that leads up is a bridge; one that leads to something lower and softer
   is only late.
4. **Where the rest is short:** up to about half a bar. A long rest is part of the music.

### 4.2 Where it does not

- At a section's border: a verse into a chorus should be heard as a border.
- Before the piece's top where the breath itself is the preparation.
- At the last phrase.
- Where the words end a sentence (a comma can be sung through; a full stop cannot).
- Twice in a row, or more than a few times in a piece.
- Where a style speaks in short breaths (a Baroque wind line, by `PJ_DIRECTOR_SPEECH`): hardly
  ever.

### 4.3 What has to hold

| Check | Why | |
|---|---|---|
| **The air** | one breath must last both phrases | four bars of four beats are 8 s at 120 beats a minute, 10.7 s at 90, 13.3 s at 72 (computed). The code's own limit for a wind without a breath is 9 s: so only above about 107 beats a minute, or for a pair shorter than four bars. Louder and lower take more air. A bow has no such limit |
| **The harmony under the rest** | the held note now sounds against whatever the band plays in the rest | it must belong to that harmony, or be a suspension that B's first note resolves by step; otherwise no fusion |
| **The band's answer** | the gap is where the drummer's taps and the others' ornaments go | a fused join is not a free area: no answer there, or a softer one under the held note. The measure they use today counts onsets, so it would still call the gap empty |
| **The other lines** | parts that move with the melody | those that share its line fuse with it; the rest keep their own joins |
| **The breath before and after** | the air is found elsewhere | a fuller breath before A; a longer one after B |

## 5. The same idea in the other direction

Fusing is one variation at a join. Its relatives, for the same purpose (the notes obeyed, the
reading varied):

| Variation | What | When |
|---|---|---|
| Fused | two phrases as one | rarely; section 4 |
| A comma added | one long phrase given a lift in the middle | a long phrase on its return, said more carefully |
| A longer breath | the next phrase placed late | before something that matters |
| The last note short | let go early, the silence longer | the lighter statement of a pair |
| The breath heard | the air taken audibly, in the tempo | an intimate verse |

A director that can fuse can also do these: each is a choice of the last note's length, its
inside, the silence and the next beginning.

## 6. The breath: how a phrase's muscle tension is controlled

### 6.1 Why tension, and why the breath

What a listener hears as a player's touch is mostly muscle tension: how tight the hand, the
arm, the lips, the throat are at that moment.

| Tense | Let go |
|---|---|
| harder, brighter, shorter | rounder, fuller, longer |
| a hair early, the time stiff | a hair late, the time easy |
| a narrow, quick vibrato | a wide, slow one |
| a guitarist's left hand pressing the pitch sharp | the pitch true |
| a drummer's grip choking the stroke | the stick rebounding, the drum ringing |
| a singer's or a wind's tone pressed | flowing |

A player cannot set this directly. Nobody can decide to have a looser forearm in the middle
of a run. The handle they have is the breath:

- **breathing in draws the body up:** tension gathers, ready for a beginning;
- **breathing out lets it go,** evenly, for as long as the breath lasts;
- **holding the breath holds the tension,** and it climbs.

**Why the breath does this** (the owner, 2026-11-30: "there is naturally a bit more muscle
tension when lungs are full", with a note on the physiology):

| | Breathing in, lungs full | Breathing out |
|---|---|---|
| The muscles | an active contraction: the diaphragm down, the ribs drawn up and out. Filled too deeply, the neck and shoulders join in: stiffness at the top of the arm | a passive release |
| The trunk | the chest wider, the pressure inside higher: a slight bracing, as for lifting, which stiffens arm and wrist | lets go |
| The nerves | alertness and readiness up a little | the pulse slows, the tone of shoulders and arms softens |

Two things follow for the model:

- **Tension follows the fill itself,** not only the act of breathing in: full lungs are
  braced lungs, for as long as they are full.
- **The depth of a breath is the size of the swing.** A shallow breath moves the tension a
  little. A deep one (past about half to six tenths full, by the note) stiffens the shoulders:
  right before a strong entry, wrong in a slow ballad.

So a phrase's course of tension is its breath, and choosing where to breathe is choosing
where the tension is high and where it is let down. This holds for the pianist, the
vibraphonist and the guitarist as for the flute (`Breathing.md`, 3.3).

### 6.2 The course through a phrase

    d(tension)/dt = (breath - tension) / t_body + effort - release

- **breath:** up while breathing in, falling while breathing out (the fill of `Breathing.md`,
  3.1);
- **effort:** what the notes ask: loud, fast, high, a wide leap, a hard passage raise it;
- **release:** what breathing out takes away, more the calmer the breath.

| Where in the phrase | The breath | The tension | Heard as |
|---|---|---|---|
| Before it | in, in the tempo | gathered | the beginning placed and clear |
| Its first notes | out begins | highest, falling | firm, forward |
| On the way | out, evenly | follows the effort up, the breath down | the line's shape |
| The climax | out, or held a moment | at its top | the firmest, brightest notes |
| The close | the last of the air | let go | the last note round, a little late, tapering |
| The join | in again | from low, gathered anew | a new sentence |

A good phrase ends with the tension gone and the air nearly so. A phrase that ends tense has
not been breathed.

**The pressure behind it:** `Breathing.md`, section 4. For whoever blows there is a second
tension at the far end of a long breath, the push when the chest no longer gives the
pressure by itself; and what both do to a note's level and time is worked out there.

### 6.3 Each join as an event of tension

| Join | The tension |
|---|---|
| Breath | let go at the end, gathered again: each phrase starts from the same place |
| Lift | let go only in part: the next phrase starts already leaning |
| Long breath | let go fully and gathered slowly: the next phrase starts from rest, and its first note has weight without force |
| **Fused** | **not let go.** It is carried over the join and climbs higher in the second phrase than one phrase could bring it. This is what the listener feels when the expected gap does not come |
| A comma added | let down once on the way: the second half is easier than the first |
| The breath heard | let go where everyone can hear it |

**What this says about the fused join:**

- **It is rare because the body cannot do it often.** Tension carried over two phrases must
  come down after: the breath that follows is longer and deeper, and the next phrase starts
  lower and softer than it otherwise would. A fused pair is paid for in the phrase after it.
- **It suits a rise.** Carried tension wants somewhere to go: the second phrase's climax.
  Fusing into a quiet, falling answer has the tension with nothing to do.
- **The held note is where it shows.** It stays firm and bright where a last note would have
  gone round and soft (3.2).

### 6.4 Breathing chosen to set the tension

The director can use the breath the way a player or a teacher does:

| Wanted | The breath |
|---|---|
| A calm, heavy, settled phrase | a slow breath in, long before it; out evenly through it |
| The most delicate, laid-back notes | placed on the way out, when the muscles are softening by themselves |
| A slow ballad throughout | never past about half full: the swing kept small |
| A light, quick one | a small, quick breath just before |
| A phrase that drives | a breath in, and little let out: the tension kept up |
| The top of the piece | the breath taken and held a moment (the band's breath before a top, built) |
| The letting go after a top | a long breath out: touch softer, time easier, for a bar or more ("the band breathes out", `Microtiming.md`) |
| A hard passage played easily | breathing out through it: the effort does not pile up |
| A still, plain verse | shallow and even: the tension hardly moves |
| The timekeepers | a sip by the bar, so the tension never builds at all (`Breathing.md`, 3.4) |

- **Too much tension is a fault that is sometimes wanted:** a player who forgets to breathe
  through a climb gets harder, brighter and pushes the time. Used once, before a top, it is
  excitement.
- **By instrument, what the tension touches:** the pianist's arm (touch and time: 0.8 dB and
  3 ms either way, built, off until heard); the guitarist's two hands (the stroke, and how
  hard the left hand presses); the bow arm (weight and speed); the lips and the throat of a
  wind or a voice (colour, and the vibrato's width and speed); the drummer's grip (how freely
  the stroke rings).

## 7. In the director's terms

- **A join becomes a thing with a kind** (breath, lift, long breath, fused), chosen for each
  phrase border, printed in the summary. Today's behaviour is the kind "breath" everywhere.
- **For a fused join:**
  - A's last note: not a phrase's end (`kCuePhraseEnd` 0), bound to the next (`kCueLegato` 1),
    a length over 1 (`kCueLength`), which is new: the key's release moves later, into the rest;
  - the two phrases share one arc and one climax; A's top becomes a local peak;
  - the wind's breath count runs through; the breath before A is marked fuller;
  - the join is told to the band (the song's clock), so the answering hands know the gap is
    taken.
- **Each join's kind sets the breath, and the breath sets the tension** (section 6): the
  players get the course of tension through the phrase, and show it each by their own means.
- **The choice** is made with the form: which returns there are and what each has had already
  (`Director.md`, C and D). One pair in a piece to begin with.

## 8. Limits

1. **Rare.** A variation is heard against the usual. A few in a piece at most.
2. **The notes are obeyed:** every beginning and every pitch as written.
3. **Playable:** the air and the bow must last (4.3).
4. **Never into a clash:** the harmony check decides, not the wish for variety.
5. **The melody first.** An accompanying part does not fuse by itself.
6. **Small where it can be:** where the written rest is very short, the fused join is hardly
   more than a missing breath, and that is enough.

## 9. Steps

1. **Print the joins** of a piece: for each phrase border the rest's length, the two phrases'
   lengths, whether they are a pair, the harmony under the rest, the seconds a single breath
   would have to last. This shows how many places could fuse at all.
2. **One fused join by hand:** a knob naming one border in one piece, on a flute or a trumpet
   line with two bars and two bars. Listen against the breath.
3. **The held note's inside** (3.2), with `Lines.md` 5.2.
4. **The checks** of 4.3; the band told.
5. **The choice by the form:** a return fused where the first statement breathed.
6. **The other kinds** of section 5.
7. **The tension's course** (section 6) on one player first: the pianist, whose breath is
   built; a breath, a long breath and a fused join told apart by touch and time alone.
8. **The singer,** with the words.

## 10. Open, for the ear

- How short "quick" is before the transition sounds like a hiccup, by instrument.
- Whether the held note should grow, or only hold, on its way to B.
- Whether a fused join wants B's first note a little firmer for having no beginning of its
  own, or softer for being arrived at.
- How long a rest may be bridged.
- Whether the listener hears it as a variation or as a missing breath: that may depend on
  having heard the breath first.
- How rare: once a piece, or once a chorus.
- Whether the phrase after a fused pair should be heard to pay for it (lower, softer, a longer
  breath before it), or whether that is too much story.
- Whether tension shown by touch and time alone, with no breath heard, reads as breathing.
