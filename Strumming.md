# Strumming

What a strummed stroke is made of, what the guitarists in pajupilli do with a chord today, a
way to write a pattern down, the patterns worth having, and a plan. The owner, 2026-11-30:
"what kind of strumming patterns (down, Down, up, pause, 5 ms late up, down,
lighter-slower-up etc.)".

Section 2 is read from the sources (`src/guitarinst.cc`, `src/guitarinst.h`, `src/jazzplan.h`)
and `MANUAL.md`, `research/guitars.md`, `research/jazz_guitar.md` on 2026-11-30. The patterns
in section 5 are the commonly taught ones, written from memory: none is measured from a
recording. Sections 3, 4, 6 to 9 are proposed. Nothing was rendered or listened to for this
document; the milliseconds in 1.3 are computed.

## 1. A stroke

### 1.1 What it is made of

The owner's list names five of these already: the way (down, up), the weight (down, Down), the
pause, the time (5 ms late) and the speed (slower).

| | From | To | What is heard |
|---|---|---|---|
| Way | down: from the low string | up: from the high string | which note comes first; down is fuller, up thinner |
| Weight | a brush | an accent | level, and brightness with it |
| Strings | two or three | all six | an accent takes them all; a light stroke only the side the hand comes from |
| Speed | 2 ms a string | 30 ms and more | under about 5 ms a string one chord; over 15 a rolled chord; between, a strum |
| Time | early | late | against the beat, and against the stroke before |
| Place | by the bridge | over the fingerboard | bright and hard, or round |
| With | a pick, the nails' backs | the thumb's flesh, a fingertip | edge and click, or warmth |
| The strings' state | ringing | damped by the left hand, or under the palm | a chord, a pitched thud, or a dry "chk" |
| The end | left to ring | stopped by either hand | long, or a chop |

### 1.2 The hand is a pendulum

The strumming hand swings down and up in the pattern's smallest note value, whether it touches
the strings or not. Then:

- **The beat is down, the off-beat is up.** The way is not chosen stroke by stroke; it follows
  from where in the bar the stroke falls.
- **A pattern is which swings touch the strings.** A pause is a swing that passes over.
- **Between touching and passing there is a third thing:** the hand brushes strings the left
  hand has let go of. That is the ghost stroke, and it is what makes a pattern feel filled
  without being heard as more chords.
- **Leaving the pendulum is a statement:** all strokes down (drive), two ups in a row, a slow
  roll.

### 1.3 When is a stroke "on the beat"?

A stroke is not one moment. Six strings at 7.5 ms a string take 37.5 ms from first to last
(computed from the hand's speed in section 2).

| The beat lies at | Then | |
|---|---|---|
| the first string | a down stroke's bass note is on the beat, its top note 37 ms late | the top voice drags |
| the last string | the top note is on the beat, the bass 37 ms early | as a rolled chord before the beat |
| the middle | each end 19 ms off | |

And a down and an up stroke begin at opposite ends: timed alike by the hand, the low string is
early in one and late in the other. Part of an up stroke's lateness may be this and nothing
else. Which of the three a player does is not known here (step 2); for a slow stroke it is a
choice of style, as for a harp's or a harpsichord's rolled chord.

## 2. What the code does today

### 2.1 Who strums

| Player | A chord is | Code |
|---|---|---|
| Nylon guitar | strummed with the nails' backs (down) and a fingertip's pad (up), over the soundhole | `src/guitarinst.cc` |
| Steel guitar | strummed with a flatpick over the soundhole; the chord left ringing into the next | the same |
| Clean, muted, overdriven, distortion guitars | one sweep of the pick | the same |
| Jazz guitar | a quick rake of the pick, three or four notes, its own planner for the time and the letting go | `src/jazzplan.h` |
| Harp, harpsichord | rolled chords, their own rules | `PJ_HARP_ROLL`, `PJ_HPSI_ROLL` |
| Banjo, sitar, shamisen, koto | each note as the file has it | no strumming hand |

### 2.2 The strumming hand **[built]**

- **Found:** three or more strings within 60 ms one after another across the guitar, or five
  or six at once. The hand then stays in strumming for 1.5 s after each such chord.
- **The way,** for chords written all at once:
  - a pendulum: one swing after the last stroke the other way, two swings after the same way
    again; the swing's length is the shortest gap the chords have come at;
  - after 1.6 s of silence: down;
  - on a beat: down 85 times in 100; on the bar's first beat 97;
  - 5 times in 100 against the swing (`PJ_GUITAR_STRUMFREE`);
  - where the last bar had three strokes or more, a pull of 0.3 towards the same way at the
    same sixteenth (`PJ_GUITAR_STRUMBAR`). The bar is taken as four beats.
- **For chords the file already spreads:** the order of the strings is the way.
- **The speed:** the hand crosses the strings at a nearly constant speed however loud the
  chord: nylon 1.4 m/s, 7.5 ms a string (`PJ_GUITAR_STRUMSPEED`); a pick 1.75 m/s, 6 ms
  (`PJ_EGTR_STRUMSPEED`); the steel guitar 8.6 ms a string over three strings and 5.5 over six;
  each gap within 10 % by chance. The jazz guitarist's rake is quicker: 2 to 4 ms a string at
  a middle level by its research notes.
- **The weight:** the chord's mean velocity, much evened (a hand's loud and soft lie close
  together), with the part's dynamics. Going down the bass strings get up to 15 % more;
  coming up the middle strings do and the highest less. The pick's up strokes are 15 to 20 %
  shallower.
- **The touch:** down more nail, up nearly all flesh, rounder and darker. A down stroke hardly
  disturbs what the strings still sound; an up stroke's pad lies on them a moment and takes
  some of it.
- **It prints** `down` or `up` for each strum it finds.

### 2.3 What is not there

| | Today |
|---|---|
| The pattern as a thing | only "what the last bar did at this sixteenth" |
| Accents of the pattern's own | the file's velocities, evened |
| The strings taken | all the file's notes on every stroke, up or down ("not built: the up stroke leaving out the lowest strings") |
| The pause that is a swing | a rest in the file is a rest |
| Ghost strokes over damped strings | none (single dead notes exist in the fingers' playing) |
| The time of a stroke of its own | the file's; no lean of an up stroke |
| Speed as expression | one speed for the instrument |
| The stroke's end | the key's release; a backbeat's short chord chopped by the palm with `PJ_GUITAR_CHOP=1` (11) |
| A bass note apart from the chord | as the file has it |
| The fingers' roll (rasgueado), the tap on the top | none |
| Which string is on the beat (1.3) | the first: the delays run from the note's start; the stroke's centre with `PJ_GUITAR_STRUMANCHOR=1` in `-play` (11) |
| Bars that are not four beats | counted as four; by the file's meter since 2026-12-06 (11) |

## 3. Writing a pattern down

One letter for each swing of the hand, a bar in a row, the beats apart by a space:

| Sign | Meaning |
|---|---|
| `d` `u` | down, up |
| `D` `U` | the same with weight |
| `-` | the hand passes: a pause |
| `x` | the stroke over damped strings: a ghost |
| `B` | a bass note alone, by the thumb or the pick |
| `.` | the chord stopped here (after a letter: `D.` a chop) |
| `'` | lighter (after a letter) |
| `~` | slower: a wider stroke; `~~` a rolled one |
| `+5` `-5` | milliseconds late or early |
| `^` `_` | the high strings only, the low strings only |

The owner's example, "down, Down, up, pause, 5 ms late up, down, lighter-slower-up":

    d D u - u+5 d u'~

**What it stands for,** one for each swing:

    struct Stroke {
      int way;            // +1 down, -1 up, 0 the hand passes
      double weight;      // 0 a brush .. 1 an accent; with the part's dynamics on top
      double lateMs;      // against the pattern's own grid
      double msPerString; // 0: the hand's usual
      int from, to;       // the strings taken, of those the chord has
      int state;          // ringing, damped by the left hand, under the palm
      double stopAfter;   // s; 0: left to ring
      double where;       // along the string; 0: the hand's usual
    };

The letters are for reading and for the director's printout; the numbers are what a player
gets. A pattern is a bar or two of these, with the room it leaves for change (section 6).

## 4. How the fields hang together

They are not free of each other. A hand does these together:

| With more weight | With less |
|---|---|
| all the strings | the near side only: low strings going down, high strings coming up |
| a little faster across, so tighter and brighter | slower, softer-edged |
| deeper, nearer the bridge | shallower, nearer the neck |
| on its time or just ahead | often a little late |

- **An up stroke is not a mirrored down stroke.** It is lighter, takes the three or four high
  strings, sounds thinner, and comes from a softer part of finger or pick. This is why a
  pattern has a shape even with every swing sounding.
- **The owner's "lighter-slower-up"** is one such bundle named in full. A pattern rarely needs
  every field written: a few bundles and the exceptions.
- **A swung pattern** has its ups late by the piece's swing, which the director already steers
  (`swingCourse`), not by a number of the pattern's own.

## 5. Patterns

From memory, as commonly taught; the bar in eighths unless said. To be checked against
recordings before any is trusted (step 2).

| Name | The bar | What makes it |
|---|---|---|
| Straight downs | `d d d d d d d d` | all down, even, often under the palm: drive. The pendulum is left on purpose |
| Folk and pop | `D - d u - u d u` | the missing down on 3 is the whole character: the hand passes, the up after it is heard as a push |
| Ballad | `D~ - - - d' - - u'` | slow, wide strokes; the first of the bar rolled |
| Pop sixteenths | `D x u x D. x u x` twice | the hand in sixteenths; chords on a few, ghosts on the rest, the backbeat chopped |
| Funk scratch | `x x D. x x u x x` (sixteenths) | mostly ghosts on two or three high strings; the chord a short stab |
| Off-beat chop | `- D^. - D^.` (the beats) or `- u^. - u^.` (the eighths) | high strings, stopped at once; nothing on the beat |
| Four to the bar | `d. D. d. D.` (the beats) | all down, three or four notes on the middle strings, each cut short by the left hand, 2 and 4 firmer |
| The pump | `d_ D. d_ D.` (the beats) | 1 and 3 longer and on the low side, 2 and 4 all strings, sharp and stopped; a quick up before 1 and 3 |
| Bass and strum | `B d B d u` | the bass alternates root and fifth; the strum on the high strings |
| Waltz | `B d^ d^` | bass, strum, strum |
| Clawhammer (banjo) | `B d^ T` | a note, a brush down, the thumb on the short string: "bum-ditty" |
| The fingers' roll | four fingers out one after another, then the thumb up | a stroke made of strokes: 60 to 120 ms of rattle into the beat |
| Drone strokes (sitar) | strokes over the drone strings between the melody's notes | rhythm kept by the same hand that plays the line |

**Not strumming, though they sit beside it:** the thumb on the bass with fingers taking the
chord together (the bossa nova hand: a pinch, 0 to 10 ms across); arpeggios string by string.

## 6. What makes a pattern a person's

1. **The pendulum's time, not the stroke's.** The swing keeps the tempo; strokes inherit it.
   The whole pattern leans with the band (`Microtiming.md`): one lean for the hand, not one for
   each stroke.
2. **Ups a little late and light,** by the bundle of section 4. How late is for the ear and
   for measurement: the owner's 5 ms is the size to begin from.
3. **Ghosts fill the pendulum** where the pattern is sparse and the band leaves room
   (`Ornaments.md`: an ornament with a small, dry footprint).
4. **The chord change.** The left hand needs time to move. The last up stroke before a change
   often catches open strings or half-held ones; a change that comes an eighth early is a
   push. From memory; to be checked.
5. **No two bars alike, and still one pattern.** The ways stay; the weights, the strings taken
   and the ghosts change a little. A bar before a new section may break the pattern: a fill, a
   stop, one long stroke.
6. **The pattern follows the form.** A verse lighter and sparser, a chorus fuller, a return
   differently (`Director.md`, D): fewer or more swings touching, palm on or off, ghosts or
   none, bass and strum against full strokes.
7. **The stroke's end is half the rhythm.** A chop on 2 and 4 is a snare of the guitarist's
   own; where the drummer has the backbeat, the two should agree in length.
8. **Slow strokes are for places:** a phrase's first chord, a held chord, the last chord of
   the piece. Speed is a means of expression there and nowhere else.

## 7. Where the pattern comes from

| The file has | Then | |
|---|---|---|
| A guitar part with its chords in a rhythm | **the file's notes are played.** The pattern is read from them: which swings sound. The player adds what no file writes: the ways, the bundle of each stroke, the ends, ghosts in the empty swings | **[built]** for the ways; the rest **[plan]** |
| Chords already spread string by string | the same, the way and the speed taken from the file | **[built]** |
| Long held chords on a guitar | a choice of the director's: left as they are, or given a pattern by style, tempo and meter | **[plan]** |
| Another instrument's chords given to a guitar (`-reinstrument`) | the same choice | **[plan]** |

**The director's part:** the pattern for each section, chosen once with the rest of the
rhythm section (`Groove.md`): against the hi-hat's subdivision, the bass drum's beats and the
keyboard's comping, so that two players do not fill the same partial (`Pocket.md` 1.3). **The
player's part:** each stroke's bundle, and the small changes from bar to bar.

**A liberty to decide:** dropping the low strings on a light up stroke leaves out notes the
file has. It is what a hand does, and by this project's other rule the file's notes are always
played. Suggested: allowed inside a strum, where the same notes sound on the strokes around
it; never for a chord that stands alone.

## 8. Limits

1. **The file's rhythm is kept.** Ghosts and passes fill around it; no sounding chord is
   added to a part that has its own.
2. **The physics is not bypassed.** A stroke is the hand over the strings: its fields are
   where, how deep, how fast, with what. Level and brightness follow from those.
3. **One hand.** What a pattern asks must be playable by a pendulum at this tempo: at fast
   tempos the swing goes to eighths and the ghosts go.
4. **Small.** A few milliseconds, a string more or less, a shade of weight: each chosen and
   refined on its own merit.
5. **The jazz guitarist keeps its own planner;** this is for the strumming guitars first.

## 9. Steps

1. **Print the pattern.** For each bar the sixteen swings in the letters of section 3, as read
   today, beside the `down` and `up` it prints already. On a pop file with a strummed steel
   guitar. This shows what is read right before anything is added.
2. **Measure strokes from recordings** (the acoustic pop the owner has): the time across the
   strings going down and coming up; the level and brightness of ups against downs; the ups'
   time against the grid; which string lies on the beat (1.3); how many strings an up stroke
   takes. These replace the numbers from memory.
3. **The stroke as an object** with the fields of section 3, filled with today's values: no
   change of sound.
4. **The bundles:** an up stroke's strings, weight and touch together; an accent's.
5. **The time:** which string is on the beat; the ups' lean.
6. **The ends:** the chop by the palm or the left hand, from the pattern.
7. **Ghost strokes** in the pendulum's empty swings, by the room the band leaves.
8. **Bars of other lengths,** and the swing in eighths or sixteenths chosen by tempo.
9. **Patterns by section** from the director; a pattern for held chords and for parts given to
   a guitar.
10. **The others:** the banjo's brush and thumb, the sitar's drone strokes, the fingers' roll.

## 10. Open, for the ear

- How late an up stroke may be before it is heard as late and not as feel.
- Whether a faster hand on an accent is heard, against today's one speed.
- How many ghosts before a pattern turns from filled to busy.
- Whether dropped low strings on up strokes are heard as lighter or as missing.
- Whether held chords given a pattern still sound like the piece.

## 11. The beat in the stroke, the bar, the chop (2026-12-06, not heard)

**Which string lies on the beat** (`PJ_GUITAR_STRUMANCHOR`, 0 off by default; 1 on). A stroke's sound is heard where
its attack has grown, not where its first string begins. Danielsen et al. (2019, "Where is the beat in that
note?") and Câmara et al. (2020, guitar strokes played laid back, on and pushed) find a sound's perceived time later
the longer its attack; Vos and Rasch (1981) place the perceived onset at a level some dB under the attack's
maximum. A 25 ms strum is such a slow attack. In `-play` the hand plan (`src/handplan.h`) brings a strummed stroke's
keys (or a pick's sweep over a chord) early by `strumAhead` (the nominal half-span with room: 0.6 x the span x 1.1 + 1
ms); the player (`GuitarPlayer::anchor`, `src/guitarinst.cc`) then waits so that the stroke's centre, its strings'
onsets weighted by the stroke's own depth squared (the key's evening, `keyDepth`, left out: it only evens the keys as
heard), falls on the written time. The up stroke's lean (`HandStroke::late`, 4 ms) and each string's spread are kept;
a key of the part let go within the advance before it is let go just before the new stroke. Live it cannot be done:
nothing comes before its key.

Measured, dry, a steel, a nylon and a clean guitar, 16 down and 16 up strokes of 4-6 strings at 100 bpm, A-weighted
2 ms power envelope, the -6 dB crossing of the stroke's peak (the P-centre proxy), median, ms after the written time:

| | single note (reference) | strum, before | strum, `PJ_GUITAR_STRUMANCHOR=1` |
|---|---|---|---|
| steel, down / up | -0.6 / +0.4 | +11.8 / +17.2 | -1.8 / +4.3 |
| nylon, down / up | +9.5 / +10.9 | +21.5 / +22.4 | +2.8 / +6.8 |

Before, a strum was heard 12-17 ms behind a single note of the same guitar; with the centre on the beat, -7 to +4 ms
of it (the ups' 4 ms lean included). The stroke's centre lies at about half its span: 11-13 ms in a six-string
down stroke of 25 ms, 8-12 in an up stroke of 3-5 strings. The final rolled chord (speed 0.4) comes up to 46 ms early.

**The bar** (`PJ_GUITAR_BARMETER`, 1 on: a fix; 0 as before). Without a plan (and for the last bar's pull,
`PJ_GUITAR_STRUMBAR`) the bar was taken as four quarters whatever the meter: now the file's (`SongClock::
beatsPerBar`), up to eight quarters (32 sixteenths). 4/4 is unchanged bit for bit.

**The chop** (`PJ_GUITAR_CHOP`, 0 off; 1 on). In the folk strum and in sixteenths, a backbeat's down stroke whose keys
the file lets go early (sounding under half the way to the next stroke and under 0.6 of a quarter) is stopped by the
palm (5, 6.7): as its first key is let go, the heel lands on all six strings by the saddle, knocking them lightly
(a pad 3 cm from the saddle, ~0.1 mm x the stroke's strength, `PJ_GUITAR_CHOPKNOCK`) and lying there: every string
dies at `PJ_GUITAR_CHOPRATE` (150 /s) until struck again. Four to the bar and the skank keep the left hand's stop. The
debug rows (`PJ_GUITAR_HANDSDEBUG=1`) mark it `d.`. Measured on a steel folk strum with 70-tick backbeats at 96 bpm,
dry, median of 8 chops, 10 ms levels from the key's release: before -23 -24 -26 -29 -29 -32 -34 dB; chopped -25 -30
-34 -36 -40 -42 -44 dB. The knock at first 0.35 mm x strength rang 6 dB over the chord it ended; 0.1 leaves a small
bump (-21 against -24 dB without it) and the fall.

Still open: the pattern by the form (verse, chorus), measured stroke speeds from recordings (9, step 2), and the
five questions of 10.
