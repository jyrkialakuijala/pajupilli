# Microtiming: what the players tell each other, and the listener

Music is interesting when the players listen: one leans and another answers, a band gathers itself before
the top and lets go after it. Much of that is carried by a few milliseconds and a few decibels. The notes
say what is played; the microtiming says what it means. This is central to every style, not only to jazz,
and every part of `-play` that decides when a note sounds belongs to it.

Marked: **[built]** in the program; **[plan]** not yet; **[owner]** the author's notes of 2026-11-28 and -29, musicians'
knowledge, not measured here; **[measured]** here, on our own instruments; **[paper]** from the
literature (`research/jazz_kick_sound.md` 9.2, `Hihat.md` 6).

## 1. Two kinds of early

They are easily mixed up, and are kept apart in the program:

1. **Early to be heard on time.** A low string is heard late: the finger pulls, the tone grows, the ear's narrow low
   filters respond slowly. The player sounds it early so that the *listener* gets it on the beat. This carries no feeling. It
   is the clean floor the second kind stands on. `noteAhead` (`src/instruments.cc`). **[built]**
2. **Early, or late, to say something.** The player is *heard* ahead of the others or behind them. This is the
   pocket, the push, the laying back. `planPocket` (`src/rideplan.cc`). **[built]** for jazz

Without the first, the second cannot be trusted: 6 ms of laying back drowns in 25 ms of slow speech.

### 1.1 Heard on time

The lead depends on the key and on the velocity: a hard blow rings its overtones, which are heard sooner
(the owner: half at 64, a quarter at 127). Two measures of lateness were taken from our own sounds through
an ear's filter bank (`research/gm_compare/work/pianoahead`): when the note is heard (a given loudness
reached), and when it meets the harmony on the basilar membrane (the bands it shares with a chord over
it; there the ear's own delay is the same for both, so only the string's growth is left). The
brain compensates the ear's low-frequency delay partly, but sensory dissonance arises on the membrane already
**[owner]**; the equations lie between the two measures. They are in `MANUAL.md` (piano, basses). **[measured]**

| | error with no lead | with the equation |
|---|---|---|
| grand piano | 7.4 ms rms | 1.3 |
| double bass, plucked (15 ms of it the finger's pull) | 24.7 | 3.1 |
| fingered e-bass | 2.3 | 1.2 |
| picked e-bass | 6.0 | 1.3 |
| fretless | 5.1 | 1.6 |

(Fits to the sounds they were measured on, not a listening test.)

The point of it: keys in their rightful times make polyphony and complex harmony easier to follow.

**[measured]** The bass drum alone, dry, velocities 48 to 110: its sound starts within 0.5 ms of the stroke, is heard 3-4 ms
(16"), 4 (18"), 5 (20", 22"), 5-6 (studio) after it, its bands under 120 Hz 5-6, 6-7, 8-9, 9-10, 9-10, against a treble
piano note; velocity hardly matters. **[owner]** 6 ms ahead, every bass drum (`PJ_KICK_AHEAD_MS`, 6; 0: as written), and
the son's lane 6 later, so that its beat is heard as it was.

**[plan]** The same measurement for the toms, the low winds, the timpani.

## 2. The pocket: who leans which way

(The equations, numbers, weaknesses and the tests to write: `Pocket.md`.)

| The bassist | The drummer | What it feels like [owner] | In the plan |
|---|---|---|---|
| early | behind | wide, heavy, elastic: the harmony is anticipated, the beat a thick cushion; surges without rushing | `w` |
| behind | early | urgent, buoyant, tightly driven: the cymbals cut through first, the low notes land calm after | `d` |
| early | early | a climax: excitement, and a risk of rushing | `C` |
| behind | behind | dark, syrupy, a ballad or slow blues; may drag | `y` |
| float | float | interplay: the pulse implied (the Evans trio) | `i` |

The first two hold the tempo because each balances the other. That balance is the equation itself **[built]**:

    dB/dt = (T_B - B) / tau - kappa (B + D - 2 m)      B, D: the bassist's and the drummer's offsets, late positive
    dD/dt = (T_D - D) / tau - kappa (B + D - 2 m)      T_B = m - 0.35 s + F_B,  T_D = m + 0.65 s + F_D

`s` is the spread, `m` the common lean, `F` the free float of interplay. If one is early, the kappa
term pulls the other behind. A lean already played in the file stands as that player's offset, and the
other answers it. The same term is thus agreement, response and tempo-keeping.

### 2.1 What drives it

One number, the drive `u` (-1 relaxed .. 1 driving), and everything in it is planned elsewhere by the director:

- **Anticipation.** The tempo 0.35 s ahead, and the band's level over the *next* four bars against the last four. The players know
  what is coming and lean into it *before* it comes. A build that is only answered after it is heard sounds like a follower.
- **Energy.** The band's level against its own median; a shout chorus adds drive, a grounded phrase takes it away.
- **Release.** After the top the drive falls and the spread turns to wide: the band breathes out.
- **Togetherness.** Where the swing course straightens (breaks, runs, the end) the spread goes to
  nothing. Being exactly together is an expression too, and only tells if there was something to come together from.

The hands lag: tau is four beats, so feeling changes over a bar and never jumps.

### 2.2 Who may move how far

The bassist carries the harmony's root and the pulse, and has the least freedom; the drummer keeps the time on the
ride but comments on the rest; the pianist may stop, stretch and rub **[owner]**. At most 8, 12 and 18 ms, and no more
than 3 % of a beat (the pianist 4.5 %). **[built]**

- **The drummer's limbs:** the foot on 2 and 4 on the beat or a hair early; the ride is the drummer's lean; the
  comping snare 4 ms behind it, its accents on the beat or just ahead; the feathered bass drum with the bassist, the
  bombs 5 ms ahead; the toms' fills rush to their middle when the band drives and drag when not. **[built]**
- **The pianist** comping: early with the drive, late to leave a soloist air; soloing: behind at a
  phrase's start, up to the beat by its climax; locked on the band's hits. Only where the file's pianist lies on the
  grid. **[built]**
- **The pianist as the bassist [owner]:** in a phrase where no bassist plays and the left hand walks (or plays 1 and 3), that
  line is the bass, as restricted as a bassist's: the bassist's equation, the 8 ms, the feathered bass drum with it, no
  interplay. The right hand stays free over it. One played in is kept, and the drummer answers its lean. **[built]**
- **Interplay:** where the bass does not walk and the ride does not keep the time, each floats on its
  own, one in turn holds the reference, all meet on beat 1 of every four bars. The times only. LaFaro's answers, Motian's textures and
  Evans's gaps are *notes*, which the file either has or not. **[built]**, the notes **[plan]**

### 2.3 What the literature says against it

Measured offsets are of this size (swing duo: the bass -17.5 ms, the ride -14, the snare 0; trios: the ride
within 5 ms of the bass, the hi-hat 2-26 ms ahead) **[paper]**. But controlled studies found no gain
in groove from constant discrepancies, and listeners preferred them small **[paper]**. Hence: small, and *changing
with the music*, never a fixed offset. The ear decides.

## 3. Communication: call, response, anticipation

A few gestures with which players show that they hear each other. The same list holds for any style.

| Gesture | Timing | Level | State |
|---|---|---|---|
| Breath before a phrase's top, all late together | the downbeat 140 ms late, caught up over a beat | | **[built]** (the swing's Luftpause) |
| Swing widening with energy | the ratio follows the level and the groove | | **[built]** (`swingCourse`) |
| The drummer follows the band | | the ride +-4 dB with the band's last bar | **[built]** |
| A solo's gap answered | a tap or two, from half a beat after the phrase | under the soloist | **[built]** (the snare's taps) |
| The accompaniment steps back as the lead breathes in | late by some ms | -1..2 dB | **[plan]** |
| A setup before a hit: the fill leans ahead, the hit lands together | ahead, then 0 | rising | **[plan]** |
| The bassist hears the pianist lay back and holds the place | 0 while the other is late | | **[plan]** (the piano's own lean into the equation) |
| Echo: a phrase answered in another's timing | the first one's lean, copied smaller | -2 dB | **[plan]** |
| Trading: the energy handed over | the next one enters ahead | starts where the last one ended | **[plan]** |
| Not answering | a silence kept | | **[plan]** |

Anticipation needs the whole score: the director reads ahead, as players who know the tune do. Response needs only
what has sounded. A band that only responds is late, one that only anticipates does not listen; both
go into the drive (the rise ahead; the level now).

### 3.1 The decorative run [owner, built]

A pianist's quick scale (32nds, six notes or more by steps) is not even: compressed early, then slowing exponentially into its goal, about 45 %, most of
all going up. Built for every style but the Baroque: the last gap 1.82 x the first up, 1.29 x down, the start and the arrival kept in time
(`PJ_RUN_SLOW` 0.45, `PJ_RUN_DOWN` 0.5). That is the
least (the owner, on hearing it): where the place means more, about 1.15 times the exponent in an ordinary place and up to 1.75 times (`PJ_RUN_MORE` 0.75; the last gap 2.9 times the first), 5 % more in a true extreme:
as far as it should go (the owner, on hearing 1, 1.75 and 2.9 times); the first gap not under 18 ms.
What makes a place mean more: the level over the piece's, the rise into it, a goal that is the highest for four bars round, held or followed by air, on a bar's first beat, a slow
piece.  Many of them: each less (the exponent down to a half, `PJ_RUN_MANY`). Repeated, alike and within four bars: a
progression, the first bent least (0.35 of its own, `PJ_RUN_FIRST`), the last the most.
Only a part on the grid (a
human's performance is left: bending one "sounds stuttered", the owner), a true scale (six notes or more, 85 ms a note or quicker, hardly any thirds: not an arpeggio), which *arrives* (the next note waits
at least as long as the last gap: a line that runs on would lurch), and only where runs are decoration: under a third of the part's notes.

### 3.2 The arcs of a decoration [owner, built]

A run or a tremolo (octave, chord, shimmer, flutter) keeps its start and its goal; between them its notes follow an arc, and the arc is what it means. The director's reading chooses the intent, the intent the arc (`readIntent`, `arcGaps`
in `src/rideplan.h`; `PJ_RUN_ARCS`, `PJ_TREMOLO`):

| Intent | Arc | Where it is read |
|---|---|---|
| arrive | slowing: quick at first, exponentially slower | the default; a run's goal |
| drive | quickening into the landing; a tremolo's top note longer (60 : 40) | a short one landing louder on a beat; a shout, rising |
| bloom | the arch, slow, quick, slow; a tremolo's chord first, then a wait, and away | a ballad, held; a phrase's end |
| ask | hesitating in the middle | quiet, upward, not held (one in three) |
| sing | even, the last third broadening | upward into a held goal, the band rising |
| float | feathered: every gap its own | high, quiet, two beats or more |
| weigh | anchored, then rushing a little; the first note heavier | a tremolo in the bass |
| plain | even | over 200 a minute, not held |

Parts on the grid, a jazz piece's tremolos also played in (`PJ_TREMOLO_PLAYED`, the owner; runs not: `PJ_RUN_PLAYED`); tremolos that overlap (the hands) or go on at once on the same keys have one arc together, a ballad's tremolo at 0.7 of the arc, others at all of it (`PJ_TREMOLO_BALLAD`, `PJ_TREMOLO`; the owner's ear), not the Baroque, not where they are the texture. The owner's notes for tremolos: slow-fast-slow for a ballad, uneven for an impressionist wash, compressed and forward for gospel and blues, anchored and pushing in a dramatic bass.

**Hysteresis (the owner, 2026-11-29).** Six even notes are needed to call it a tremolo; once it is one, its own two keys are taken
before and after with far more margin (`PJ_TREMOLO_MORE` 1.7; 1: none): each gap up to 1.7 times the mean of the two beside it, not
of the whole, for the player may already slow a great deal (at most 0.24 s and 3.5 times the core's). One left out is passed over
if the tremolo goes on after it; a chord of both keys is where it lands. The chord's other keys, once of it, stay of it. The player's own slowing or quickening (a fit over the gaps two and two, less its uncertainty) is taken off the arc: what
the player already does is not done again, and an arc against a plain one of the player's own gives way.

(The pianist's left foot, solo: `Pocket.md` 1.5.)

## 4. The same in other music

- **Baroque:** a steady bass, the melody free over it (*rubato*); notes unequal, dissonances leaned on and
  released late (`Baroque.md`). The bass's pocket is zero; the upper part is the pianist of 2.2.
- **Romantic and solo piano:** the melody a little ahead of its chord, or the bass ahead of it; chords spread when they
  matter; time taken before the top and given back after.
- **Orchestra and strings:** the low voices speak slowly and their players start early (1.1); the sections
  lock on tuttis and loosen in lyrical passages.
- **Funk, rock, gated 80s:** the same table with other signs: funk's kick is early (-12.5 ms) **[paper]**; a laid-back
  snare is heavy. The spread is kept constant longer, being the style itself.
- **Arabic, a phrase's two closing dums** [built]: the first heavy and 3 ms behind, the second softer, 5-15 ms early and tighter: gravity, then the launch (`research/maqam.md`).
- **Latin, Arabic:** the cycle (clave, iqa') is the agreement; the offsets live inside it and are smaller (the jazz rule
  scaled by 0.3). The zahfa's pull and release is the anticipation.
- **Singers:** the consonant before the beat, the vowel on it; behind when confiding, on it when declaring.

Only the jazz rules are built. **[plan]** A `Direction` value "drive" for every style, from the same four sources (2.1),
so that each style maps it to its own timing, level, articulation and tone.

### 4.1 The Cuban son's lanes (`src/sonplan.cc`, built 2026-12-01)

**[owner]** of *The Peanut Vendor*: "currently it feels 'German', there is nothing laid back in the beat"; with a text on the
son's lanes (the 2-3 clave at the centre; the bass early on 4, the ponche, and the and of 2; the tres on the front edge;
bongos, maracas and guiro behind, the bongo's low tone on 4 with the bass; the voice behind, back on 4).

**[measured]** The file: kick, side-stick, hi-hat, cowbell, maracas and guiro within about 2 ms of the grid, the side-stick
velocity 95 +- 0.9 on every quarter; the piano 19 ms late (24 spread) and the bass 4 ms late on its anticipations, both
played in. The jazz pocket (section 2) leaves it alone.

- **When:** a Cuban word in the name (manisero, peanut vendor, guaracha, guajira, montuno, mambo, salsa, cha cha, rumba) or
  all six kinds of Latin percussion, 4/4, two drum roles on the grid. `PJ_SON` the depth, 1; 0 as written.
- **Who moves:** a drum role with 85 % of its strokes within 9 ms of a sixteenth; and the bass as a whole, its own spread
  kept. The rest, piano and congas here, keep their own timing (rule 4). ms at 166 a minute, longer at slower tempi:

| | beat 1 | off-beat eighths | 2 | 3 | 4 |
|---|---|---|---|---|---|
| claves | 0 | 0 | 0 | 0 | 0 |
| side-stick | +1 | +4 | +6 | +3 | -2 |
| cowbell | 0 | +5 | +6 | +1 | +3 |
| maracas | +10 | +14 | +10 | +10 | +8 |
| hi-hat | +5 | +11 | +5 | +5 | +2 |
| guiro | +4 (long) | +14 | +8 | +4 | +8 |
| bongos, congas | +8 | +9 (-3 from 4 on) | +8 | +8 | -3 |
| bass drum (struck 6 early besides) | +8 | 0 on the and of 2 and of 4, else +8 | +8 | +8 | 0 |
| bass | 0 | -6 on the and of 2, of 3 and of 4, else 0 | 0 | 0 | -6 |

- **Steady in a four-bar phrase, changing between phrases:** +-35 % by the band's level coming against the last four bars:
  into a rise the drums less late and the bass more early, after it the other way. Each hand wanders by 2 ms, slowly.
- **Weights:** the side-stick 0.9, 0.68, 0.82, 1 on 1 to 4; the maracas' and the guiro's off-beats lighter.
- **Not built:** the tres' front edge and the snapped sixteenth pickups (no tres on the grid here, the piano is played),
  the voice, the softened maracas attack, finding the clave's side.

The ms are a [design] from the text's words, which give no numbers but "a few". **[owner]** then: the bass 3 ms less early
(it was -9 and -3), since the bass has an advance of its own (`noteAhead`, by key and velocity) that others' few ms may
include. **[computed]** Here, 547 notes of the plucked double bass: 25 ms (23 to 28), 15 of them the finger's pull before the
string is let go, so the string speaks 10 ms early (8 to 13) and the lane comes on top: 16 on the anticipations. That
advance was fitted so that the note is heard on the beat. `PJ_SON_BASS` scales the lane (1; 0: the advance alone).
**[owner]** of the whole with these (bass -6 / 0, the bass drum's 6 ms in its own advance): "is good".
A bass already earlier than its lane is left alone (*Manteca*, its bass 11 ms early on the anticipations, had been moved 5 later).

## 5. Rules for building it

1. First heard on time, then expressive.
2. A lean is relative: move one and the other must answer, or the tempo moves.
3. Steady within a phrase, changing between phrases (`Pocket.md` 1.1). If it can be switched to one fixed delay for a piece without loss, it is not expression.
4. A human's own timing in a file is kept; the others answer it. What two parts share is the performance's drift, not a lean.
5. Feeling changes over a bar; only hits and breaks are sudden.
6. Release after tension, togetherness after freedom.
7. Note-offs stay as written, except that a key is let go before it is struck again (the owner).
8. Each of it has a knob, prints what it decided, and the ear outranks the numbers.

Knobs: `PJ_POCKET` (1; 0 off), `PJ_POCKET_SPREAD` (12 ms), `PJ_POCKET_COMMON` (6 ms), `PJ_POCKET_TAU` (4 beats),
`PJ_POCKET_KAPPA` (0.5 a beat); `PJ_PIANO_AHEAD_MS`, `PJ_PIANO_AHEAD_VEL`, `PJ_BASS_AHEAD`, `PJ_BASS_SLAP_AHEAD`.
