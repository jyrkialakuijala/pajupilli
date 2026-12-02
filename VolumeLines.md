# Volume lines: one continuous line of level for whoever holds a tone

The plan for the winds, brass, bowed strings, voices, free reeds and synth leads to play
their volume as a line through the notes, not note by note, and for the director to say where
the line goes. The owner, 2026-12-01:

> develop a complete plan for managing instruments with breath or otherwise continuous volume
> control, and figure out how they can play continuous lines of volume in an expressive manner
> instead of note-by-note -- and how the director can help this to happen in a music way in the piece

It joins and builds on `Lines.md` (something is always going on; no sinking under a beginning
vibrato), `Hairpins.md` (the line and the gesture are two layers), `Phrases.md`, `Breathing.md`
(one breath, one phrase) and `VibratoWheel.md`. Marked **[proto]** where a prototype exists
(`PJ_LINES=1`: the default since 2026-12-02; 0: as before),
**[plan]** where not. Measured on 2026-12-01.

**Decided 2026-12-02.** The owner, of the second prototype (joins; joins with a line 1.6x): both "seemed good", but it was not clear what to listen
for, and the choice of the method was left to me. Chosen: lines, joins, accents and the trumpet's air on by default; the tune's line
a quarter larger (`PJ_LINE_FORE` 1.25), those who go with it as before, so a larger line is not a larger swell of the whole band.
Heard on two pieces the same night: "joy-2 much better than joy-1, manor-2 not worse than manor-1" (a carol with brass
and horn; a film-like piece with strings and brass). Before: the suite with the lines on and off on one build (only
the brass section's own balance check differs: it is now run with them off); 21 pieces rendered both ways (no NaN, lengths
the same); two faults found and mended: the brass section went 33 dB a unit on a loud key alone, and the horn 33 from C5 up,
whose climax in a carol set the song's peak and turned the whole song 4 dB down (now 2.4: the climax is still the
peak). Twelve pieces with winds, brass or strings (pop, film, carols, Beatles, Orff, a Bach chorale), on against off,
second by second: the mean -2.4 to +1.5 dB (the file is scaled to its peak), the spread 0.3 to 1.4, at most -5.5 and +4.8.

## 1. The idea

A held tone is made new every instant, so its player always has one thing going: the air, the
bow, the bellows. **The line belongs to the part, and the notes happen on it.** Four layers:

| Layer | Says | Who |
|---|---|---|
| Wishes | what the music wants here: the phrase's goal, a leaned dissonance, a long note's course | the director |
| The line | the smoothest curve near the wishes, one for the part, through notes, joins and rests | the director |
| The body | how fast a breath or a bow can follow: no jumps | the player |
| The means | breath, bow and loudness together, so that the line is what sounds | the player and the instrument |

Today the first is there in parts, the second is a set of straight pieces, the third is
missing, and the fourth is where most of the line is lost.

## 2. What was measured first (before any change)

### 2.1 Nearly every inside is empty, and much is silenced by mistake

Of 11 465 channels of tone-holding programs (20 notes or more) in 5 407 of the owner's files
(files of equal size counted once):

| | Channels | |
|---|---|---|
| Really ride their level (CC 11, CC 2 or pressure moved while notes sound, at least 4 times and once in ten notes) | 830 | 7 % |
| Have any event of CC 1, 2, 11 or pressure, and so are left alone today (`ridden`) | 4798 | 42 % |

So about a third of all such channels get nothing today because of a setting or a vibrato
wheel. This answers step 1 of `Lines.md`.

### 2.2 What an instrument did with a level

A held note at v80, the level from 0.1 to 0.9, dry:

| | dB, level 0.1 to 0.5 | 0.5 to 0.9 | |
|---|---|---|---|
| Violin, viola, cello, bass, string section | about 0 | +2 to +6 | **no diminuendo at all:** the bow followed the level upwards only |
| Fiddle | 0 | 0 | deaf to it |
| Brass section | -0.2 to -2.3 | -1 to +3 | hardly anything |
| Flutes, reeds, trumpet, trombone, tuba | -6 to -10 | +6 to +9 | but by a fader: the trumpet's and trombone's colour does not change (centroid 578, 575) |
| Horn, clarinet, choir | -8 to -11 | +6 to +10 | level and colour |
| Accordion, harmonica | -4 to -10 | +2 to +8 | by the wind |
| Synth leads | -3 | +2.5 | |

And twice over: where the director acts, a wind's key velocity is also scaled by the level at
the note's start (`1 + 1.1 x (level - 0.5)`), on top of the breath and the gain: each note's
beginning is stepped a second time.

### 2.3 The terrain

A chromatic scale at one level, K-weighted: what each note adds by itself.

| | Semitone to semitone, rms (max) | Upwards, dB an octave |
|---|---|---|
| Recorder, accordion, choir | 0.6 to 1.3 (1 to 3) | 0 to 1.6 |
| Strings | 1.5 to 3.3 (3 to 7) | about 0 |
| Trumpet, trombone, tuba, horn | 1.6 to 2.5 (3 to 6) | 2.8 to 5.8 |
| Soprano, alto, tenor sax, oboe, English horn, clarinet | 4.3 to 5.2 (8 to 12) | 1.5 to 3.6 |
| Whistle, shakuhachi | 6.1, 8.3 (13, 17) | 2.8, 3.2 |

It is the instruments' own: the same in the hall, the small hall and as a bare `-note`
(correlation 0.6 to 0.93; the trumpet's is too small to tell). A line of 4 dB over a terrain of
5 is not heard as a line. Some of the terrain is character (the shakuhachi's most of all).

### 2.4 Holes

- **"Phrases" that are not:** the director ended a phrase at each note of two beats or more.
  In a plain four-bar melody the winds breathed at beat 6 of 16 and were lifted to silence
  again at 8: twice in 1.4 s.
- A phrase's end always cuts a gap, for a bow as for a breath, and a "sigh" lifts a quarter
  off its resolution in every style.
- The plan itself had corners: the trumpet's steepest slope was 121 dB/s.

## 3. The director: from the music to the wishes

### 3.1 First, phrases that are phrases **[proto]**

All the ways to cut the melody are weighed together (dynamic programming). A cut is worth more
at a rest, after a note long for this line, before a leap, at a bar line or the upbeat to one,
at each fourth bar; phrases near four bars (then two, eight) cost least. The four-bar test
melody: four phrases of four bars, where there were eight of 1.5 and 2.5. Each part then has
its own phrases inside these, at its own rests of a beat.

Next **[plan]**: cadences (the harmony's own endings, `Director.md` G), the melody that moves
between channels, and phrase elisions (`Phrases.md`).

### 3.2 The scales of the line

| Scale | Wish | Size, Classical / Romantic / Baroque | State |
|---|---|---|---|
| Piece, section | how full the band is now; how high this phrase stands | 2 / 3 / 1 dB; the Baroque keeps its terraces | **[proto]**; the form (`Director.md` C, I) **[plan]** |
| Period (about 8 bars) | phrases on the way to one goal phrase, and back: the inner ones do not close all the way (35 %) | 0.55 of the phrase's rise | **[proto]** |
| Phrase | to its goal: growing late (u^1.4), a held moment, eased away | +2.6 -2.2 / +4.2 -3.4 / +1.2 -1.0 | **[proto]** |
| Contour | higher, fuller, against the line's own last bars, **less what the instrument does by itself** (the trumpet's 5 dB an octave) | 2.5 / 3.5 / 1.5 dB an octave | **[proto]** |
| Gesture | the dissonance and its resolution; repeated notes go to what they are repeated for | 1 to 1.2 dB | **[proto]** |
| A long note's inside | going to, arriving, coming away, out and back; never twice alike; what it grew to is let go over the next beat and a half | 1.6 / 2.4 / 1.6 | **[proto]** |
| Said again | the same phrase again: smaller and softer (Baroque, Classical), larger (Romantic, pop), then back | 22 %, 0.8 dB | **[proto]** |
| The file's own velocities | read as a line and accents (`src/velline.h`), now for strings too; the plan's own shape then 60 % | the file's | **[proto]** |
| Words, tension | what the text and the harmony want | | **[plan]** (`Director.md` G, H) |

**The goal** of a phrase is chosen by height, length, the place in the bar, dissonance, and
being past the middle (best at 62 %): not only by height.

**Why a period:** the first version swelled 7 dB on every two bars. That is the "flat line one
floor up" of `Lines.md`: if each phrase does the same, nothing is going anywhere.

### 3.3 The line through the wishes **[proto]**

    minimise   sum of w (x - y)^2  +  lambda sum of (x'')^2

the smoothest curve near the wishes: a small band system solved exactly, for each part, over
the whole piece at once (so it looks ahead, as a player who knows the piece does). Twice, with
two slownesses: the phrase and above (3 beats, 1.2 to 4 s), the gestures (1.4 beats, 0.4 to
1.2 s). **In a rest there is almost no wish** (w = 0.01), so the line goes on through it to
where it is heading: the note after a rest is the next point of a line and not a new start.

Result: the steepest slope 9 dB/s (it was 121), the sharpest bend a hundredth of before.

### 3.4 The orchestra: one line handed on

- **Foreground** bar by bar: the highest part that moves, with a margin to change hands. Its
  line is the common one, smoothed over the handover. **[proto]**
- **The others** take 65 % of the common line and 35 % of their own, 1 dB under, their inside
  gestures at 60 %, their long notes at 40 %: a section breathes with the tune. **[proto]**
- **[plan]** Players listen rather than obey: each part's line x_i pulled to the common and to
  its neighbours by a small coupled equation, as time is in `Microtiming.md`:

      dx_i/dt = (wish_i - x_i) / T_i  +  sum over j of k_ij (x_j - x_i)

  k large inside a section, middling from accompaniment to tune, small the other way, and
  negative between a call and its answer (one recedes as the other comes). Today's shares are
  its resting state. With it: an inner line may come forward where the tune holds a note.
- **[plan]** A bass line under it all leads the harmony's tension by half a beat.

### 3.5 The breath and the bow decide where the line may break

- **Breathe by need:** at a phrase's join with no rest, a wind whose last breath was under
  3.5 s ago goes on, and a bow always does; not in the Baroque. A sigh's lift is 4 %, not
  25 %, outside the Baroque. **[proto]** (the line's holes down by about a third)
- **The trumpet's air [proto]:** `Breathing.md` 10. The others **[plan]**: the air as a budget (`Breathing.md` 3 to 4): litres by level and register; the
  plan is checked against it and a breath is moved before a climb, never into it. A phrase
  that cannot be blown is made softer, or split where the phrase finder's second choice is.
- **[plan]** The bow as a budget: its length shared over the phrase, the change where the line
  is at its lowest wish, up-bow into a growth. A slur plan for the strings as `src/joins.h` is
  for the flutes; then one for the reeds and brass, whose slurs are practised already.

## 4. The player: from the line to the sound

### 4.1 A body **[proto]**

The line passes a critically damped lag (50 ms) and is read 50 ms ahead, so it arrives on time
and cannot jump. **[plan]** each body its own: a flute's breath fast, a tuba's slow, a string
section slower than one bow, an accordion's arm slowest; each a little late to a surprise and
early to what it can see.

### 4.2 The same law for all: 20 dB a unit, up and down **[proto]**

| | By its own physics | The rest as loudness |
|---|---|---|
| Bowed strings, sections | bow speed both ways (9 dB a unit), and nearer the bridge as it grows | 11 dB a unit |
| Winds | more breath than before (trumpet, trombone, clarinet 0.45 of it; the others all) | what is left, **from a practised map** of key x breath (`src/linemap_data.h`, 19 winds, 9 breaths, `tools/linemap.py`) |
| Horn | its bell and breath, as the other winds (alone they gave 33 dB a unit from C5 up: 2026-12-02) | what is left, from the map |
| Choir, free reeds | the lungs, the wind | nothing |
| Brass section | 0.2 of the breath (0.35 gave a loud key alone 33 dB a unit; now 27) | 15.5 dB a unit |
| Fiddle | nothing yet (a sample of modes) | all |

Measured after: -8 to -10 dB at 0.1 and +8 to +9 at 0.9 for nearly every string and wind; the
free reeds, the harmonica's top and the choir's remain their own (+2 to +10). The violin's highest
(C6) gives less at the bottom (-5), the bow too slow there to go softer.

### 4.3 The terrain evened by half, where it is a fault **[proto]**

A player who knows the instrument blows the weak note a little more. The map gives each note's
distance from the instrument's own smooth scale; half of it is made up, at most 4 dB
(`PJ_LINE_EVEN` 0.5). The shakuhachi a quarter: its unevenness is its voice, and the owner likes
it. The brass's and flutes' own growth going up stays; the plan counts on it instead.

### 4.4 Colour **[proto in part]**

A crescendo without a change of colour is a fader. The clarinet, horn and saxophones change;
the trumpet and trombone still hardly do at v80: their brassy regime begins just over the
middle of their breath, where the map of a line of +-3 dB never goes.
`PJ_LINE_COLOUR=2` blows nearly the whole level and takes the loudness back: to be heard.
**[plan]** the player's home dynamic higher for a Romantic or jazz brass part, so that a line
crosses into the brass and back; the strings' bow place as a wish of its own; the voice's
vowel; a synth lead's filter (the knob rider has it) from the same line.

### 4.5 The notes on the line

- **Velocity is not a level here.** The line has the level; the key keeps the accent, and it is
  smaller (0.12, was 0.22), without the second step of 2.2. **[proto]**
- **Accents are attacks:** the tongue, the bow's bite, with a level bump that dies inside the
  note (100 to 200 ms) back on the line. **[plan]**
- **Inside a run** (notes under 0.2 s) the level is one line and only the tongue differs
  (`Breathing.md` 4.4). The smoothing gives the first half. **[proto]**
- **The joins (second prototype, 2026-12-01, after the owner's "line is better, but perhaps 30 % of
  what I need for natural playing"):** `src/joins.h`, the flutes' plan, for the solo reeds, brass and
  bows (`PJ_LINE_JOINS`). Before, the bows took a new stroke and the reeds a tongue for every note,
  and the brass slurred every touching note. Now slurred, brushed or tongued by the style; a bow slurs
  or changes. An accent is a bump of up to 3 dB that dies in the note over 150 ms (`PJ_LINE_ACCENT`). A sigh
  no longer ends the slur outside the Baroque. **[proto]** Not the string sections.
  Median dip at a join (dB, today / first lines / joins): cello 3.7 / 2.3 / 1.5; violin 3.5 / 3.1 / 1.1;
  clarinet 3.9 / 2.1 / 0.3; oboe 2.7 / 2.3 / 0.4; trumpet 0.7 / 0.2 / 0.4, horn 2.9 / 0.6 / 1.4 (brushed now,
  a tenth of the joins over 4.5 and 7.6 dB).

### 4.6 The vibrato and the line **[proto]**

The owner's rule: no sinking while a vibrato waits or comes in. After the vibratos are placed,
each note's stretch from its start to three cycles after the vibrato is in is held where it
would sink, and what it was held above is given back over the rest of the note. 17 notes of a
49-note melody needed it. The older "never under the note's start", which made corners, is
not used where this is.

### 4.7 The file's own rides **[proto]**

A channel whose level the file really rides keeps it. Its ride was a fader only; its breath and
bow now move with it, the fader's loudness unchanged (Brahms, Symphony 1, II: all 11 channels).
There its effect is small (the centroid the same to 0.1 %, the level to 0.3 dB).

## 5. Results

A 16-bar melody (84 a minute, flat velocities), each instrument alone, dry. *Corr*: what sounds
(K-weighted, 0.12 s) against the line in force. *Jump*: rms change of level over 0.24 s. *Holes*:
time 12 dB or more under the usual.

| | Corr before | after | Jump before | after | Holes, % before | after |
|---|---|---|---|---|---|---|
| Violin | 0.50 | 0.84 | 2.4 | 2.2 | 3.1 | 3.2 |
| Cello | 0.50 | 0.78 | 3.4 | 2.8 | 2.3 | 2.9 |
| Strings | 0.44 | 0.74 | 3.4 | 2.9 | 2.7 | 2.7 |
| Trumpet | 0.69 | 0.86 | 3.0 | 1.5 | 4.1 | 3.4 |
| Horn | 0.66 | 0.86 | 3.3 | 1.9 | 5.7 | 4.0 |
| Clarinet | 0.67 | 0.81 | 3.3 | 2.1 | 6.6 | 4.6 |
| Oboe | 0.65 | 0.87 | 3.0 | 1.6 | 5.7 | 4.0 |
| Alto sax | 0.52 | 0.83 | 3.4 | 1.8 | 5.9 | 4.1 |
| Flute | 0.67 | 0.81 | 3.5 | 1.9 | 5.3 | 3.9 |
| Recorder | 0.70 | 0.84 | 2.9 | 1.6 | 5.3 | 3.8 |

- "Before" and "after" are each measured against their own line, so a part of the rise comes
  from lines that are larger (7.5 to 8.2 dB in all; they were 4 to 5.6).
- **The strings gain least:** every note is a new bow (a dip of 2 to 10 dB), which is why 3.5's
  slur plan for them comes first in what is left.
- In the BWV 248 II sinfonia the flute's jumps go from 2.5 to 1.9.
- On a played orchestral score (Rachmaninov, Concerto 2, I) the lines are 1.7 to 2.4 dB (rms),
  -5 to +8 at most.

## 6. Limits

1. Small: the sizes of 3.2 are first guesses, and `PJ_LINE_DB` scales all of it.
2. A file's real rides win; its velocities are kept as accents and as 60 % of the line.
3. The line never moves time. (`Hairpins.md` 4.4 has the time strand.)
4. The organs, the bagpipe and whatever is struck or plucked have no line of this kind;
   theirs lives in touch, length and time.
5. The synth leads and the jazz singer are not on it yet: the singer has its own drama and
   development, to be given the director's line as its wish.
6. The Baroque keeps terraces, breaths and speech; its line is small.

## 7. Knobs

`PJ_LINES` (1; 0: off). `PJ_LINE_DB` (1) all of it; `PJ_LINE_FORE` (1.25) the tune's; `_ARC`, `_CONTOUR`, `_NOTE`, `_LEAN`,
`_BASE`, `_AGAIN` (1 each); `_FOLLOW` (0.65), `_UNDER` (1 dB) the accompaniment; `_SLOW` (3),
`_FAST` (1.4) beats; `_BODY` (0.05 s); `_UNITDB` (20); `_EVEN` (0.5); `_COLOUR` (1); `_BOWDB` (9);
`_BOWPLACE` (0.14); `_RIDES` (1); `_PHRASES` (1).
To look: `PJ_LINE_LOG=1`, `PJ_LINE_PLANONLY=1` (prints and stops), `PJ_LINE_DUMP=f` (channel, beat,
dB), `PJ_LINE_SECS=f` (channel, second, level in force). To draw a line by hand:
`PJ_LINE_FILE=f` (channel, second, level).

Code: `src/volumeline.*` (the plan, the smoothing, the vibrato's hold), `src/director.cc` (the
phrases, the wishes), `src/midifile.cc` (`lineMeans`, the body, the rides), `src/bassinst.cc`
(the bow), `tools/linemap.py`; tests: `volume_lines`.

## 8. Steps

1. **Listen** (below): is it a line, is it too much, and which parts of it.
2. **On by default**: done 2026-12-02.
3. **The strings' slurs and bows** (3.5): the strings' holes are the largest left.
4. **The reeds' and brass's joins**, from the flutes' planner.
5. **Accents inside the note** (4.5).
6. **The air budget** (3.5), printed first, then used.
7. **Listening players** (3.4's equation) in place of the fixed shares.
8. **Colour** (4.4): brass home dynamic; bow place; leads' filter and the singer on the line.
9. **Form and harmony** into the wishes (`Director.md` C, G, I).
10. **Live:** the joystick's and pad's level through the same body and means.

## 9. Open, for the ear

- Whether 8 dB across a Classical phrase is too much for one tune.
- Whether evening half of the reeds' terrain takes away character.
- How much the accompaniment should follow: 65 % may be one big swell too many.
- Whether a line through a rest is felt.
- Trumpet: fader-smooth or coloured.
- A repeated phrase: smaller (as now, Classical) or larger.
