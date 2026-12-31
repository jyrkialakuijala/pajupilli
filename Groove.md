# Groove

What makes the rhythm section sit: its rhythms, its microtiming, how the bass drum and the bass
line share the bottom of the spectrum, and a slight compression of the rhythm and of the bass,
each by itself. The owner asked for these four together on 2026-11-30.

Marked **[built]** where the program does it and **[plan]** where it does not. Read from the
sources and from `Microtiming.md`, `Pocket.md`, `PopDrums.md` and `JazzDrumming.md`, which hold
the detail. Nothing was rendered or listened to for this document; the phase and beat figures
in section 3 are computed.

## 0. The four, and why together

| | What it is | Where the detail is |
|---|---|---|
| Rhythm | the pattern, and who plays which part of it | `JazzDrumming.md`, `PopDrums.md`, `Hihat.md` |
| Microtiming | a few milliseconds early or late, on purpose | `Microtiming.md`, `Pocket.md` |
| Spectral respect | bass drum and bass line in one narrow band, without smearing each other | here, section 3 |
| Compression | each of the two evened in itself, slightly | here, section 4; `PopDrums.md` 6c |

They are one subject because each sets what the others can do. A timing lean of 5 ms changes
how the two low sounds add up. A compressor across both makes one pull the other down. A
pattern that puts them on different beats needs none of the care. Section 5 lists these links.

## 1. Rhythm

**The file has the notes.** A groove is what the players do with them: one grid, shown in parts
by each player, repeated with small deliberate changes.

| What | Who | State |
|---|---|---|
| The swing's depth through the piece: one course that all follow, flattening quickly and deepening slowly | the director | **[built]** `swingCourse` |
| The silent triplet: one grid, each player shows a part of it, no two the same partial | drummer, bassist, pianist | **[built]** in part; the budget **[plan]** (`Pocket.md` 1.3) |
| The ride's figure, and the brushes' swirl matched to it by tempo, where it sweeps under the ride (under 85, over 150 a minute); elsewhere the left hand lifts and taps 2 and 4 | the drummer | **[built]** (`JazzDrumming.md`) |
| The ride and hi-hat's emphasis: a slight accent on 2 and 4, never level strokes | the drummer | **[built]** (`Hihat.md`) |
| The feathered bass drum with the bassist; the bombs | the drummer | **[built]** |
| The pop backbeat, the kick with the bass, the subdivision on the hat, sections | the pop set | **[built]** in part (`PopDrums.md` 5) |
| The iqa': dum and tek, the riqq weaving | Arabic pieces | **[built]** (`src/iqa.h`) |
| The pianist's foot, the bassist's manner, ghost notes | the players | **[built]** |

**Two ideals, by style:**

- **Jazz:** variation. No two turns alike; the players comment on each other.
- **Pop:** evenness. The same stroke sounds the same; variation is small and deliberate; nothing
  extra.

## 2. Microtiming

**Two kinds of early**, kept apart:

1. **Early to be heard on time.** A low note speaks slowly, so it is sounded early and the
   listener gets it on the beat. The plucked double bass about 26 ms early at its lowest E,
   half that an octave up. Without this lead its notes were 24.7 ms off in the measure used;
   with it 3.1. **[built]**
2. **Early or late to say something.** The pocket. **[built]** for jazz.

**The pocket** is who leans which way:

| The bassist | The drummer | It feels |
|---|---|---|
| early | behind | wide, heavy, elastic |
| behind | early | urgent, buoyant |
| early | early | a climax; may rush |
| behind | behind | dark, a slow blues; may drag |
| float | float | interplay, the pulse implied |

- One pair of equations holds it: each player is drawn to a target, and a shared term pulls one
  behind when the other is early. That one term is agreement, answer and tempo-keeping.
- One number drives it, from relaxed to driving: the tempo and level about to come, the energy
  now, the release after a top, and how straight the swing is.
- **Limits:** the bassist 8 ms, the drummer 12, the pianist 18, and never more than 3 % of a
  beat (the pianist 4.5 %). The hands lag by four beats: feeling changes over a bar.
- **The drummer's limbs** each have their place: the ride is the lean; the comping snare 4 ms
  behind it; the feathered bass drum with the bassist; the bombs 5 ms ahead.

**In pop:**

- A machine-made file is loosened: each stroke 2 to 3 ms of its own chance, and a slow drift.
  **[built]**
- The loosening follows the activity: tightest where the band is full. **[built]**
- What is locked to the kick, the bass, must take the same drift. **[built]**
- The bass is not placed behind the kick. The research preferred the bass on the grid, and here
  the bass already starts early because it speaks late.

## 3. Spectral respect: the bass drum and the bass line

### 3.1 The problem

- Both live between 40 and 120 Hz. Down there the ear's band is about 100 Hz wide: **the two
  fundamentals are always in the same band.** The ear cannot hear them apart by pitch alone.
- A bass drum's note is short, about a tenth of a second. Too short for a beat against the bass
  to turn once. What happens instead: the two add or cancel by how their waves happen to meet.

**The numbers** (studio kick at G1, 49 Hz, one wave 20 ms):

| The bass against the kick | What the sum does |
|---|---|
| the same note, together | up to 6 dB more |
| the same note, 5 ms apart | a quarter wave apart: 3 dB more, not 6 |
| the same note, 10 ms apart | half a wave apart: they cancel, as far as their levels match |
| a semitone away | 3 Hz apart: a third of a beat fits in the stroke; louder or softer by chance |

So where the two share a note and a moment, **the low end's level changes from stroke to stroke
with a few milliseconds of timing.** That is the mud, and the uneven downbeat.

### 3.2 What the program has

| | | State |
|---|---|---|
| The drum for the piece | five bass drums, one chosen from the piece's setup | **[built]** `chooseKick` |
| Its note | the bop 18" high, F2 (87 Hz), with a towel, "so it does not muddy the acoustic bass"; the 16" G2; the 20" C2 (65 Hz), open; the big band's 22" A1 (55 Hz); the studio kick G1 (49 Hz) | **[built]** `planKit` |
| Tuned to the piece | the whole kit a semitone or two up or down, by how its notes sit against the piece's and the bass's: the same note and the fifth best, the semitone and the tritone worst | **[built]** |
| Its length | the towel (2.5 times the damping) on the bop kits; the studio kick's pillow, 0.11 s | **[built]** |
| The low note's lead | section 2, the first kind of early | **[built]** |
| No ducking | the band is not turned down under the bass drum: neither reference recording has it | decided |
| The bass's own low end | a real amplifier and speaker, which squash the loudest low notes softly | **[built]** `src/bassspeaker.h` |

What it does not have: any look at **where the bass line lies** (its octave, not its note
names), at **how long** the drum may ring before the bass's pitch must be clear, or at the two
**together in time**.

### 3.3 Four ways to give each other room

1. **By time.** The drum has the first tenth of a second; the bass has the rest. A drum that
   is over before the bass's tone has grown hides nothing. Its length should follow the tempo
   and how low the bass plays: shorter for a fast or a low line. **[plan]**
2. **By register.** One of them owns the bottom octave. Where the bass walks low, the drum sits
   above it and short (the bop kit's answer, already built). Where the bass plays an octave up,
   the drum may be deep. The piece's own bass line says which. **[plan]**: today the kit hears
   the bass's note names, not its octave.
3. **By interval.** Where they must sound together: the same note or a fifth, never a semitone
   or a tone apart. **[built]** as the kit's tuning.
4. **By the pattern.** Bass drum on the beats, bass between them: octave jumps, off-beats. Then
   nothing needs solving. This is the file's doing; the players can only honour it.

And the parts of each sound that do not compete need no care: the beater's click (a few
kilohertz) and the bass string's growl (several hundred hertz) are bands apart. Each instrument
is found by its upper part and felt by its lower.

### 3.4 What follows for the timing

From the table in 3.1:

- **Where kick and bass share a note, they must be tight.** Within a couple of milliseconds,
  and always the same way round, so the sum is the same every time. This is the physics under
  the pop rule "tightest where the band is full".
- **Where the pocket pulls them apart, they should not share a note.** A feathered jazz bass
  drum on a different note from the bass, short and soft, can lean as it likes.
- **The same drift for both.** A slow drift that moves the kick and not the bass moves the low
  end's level with it.

## 4. Compression: the rhythm and the bass, each by itself

### 4.1 Why separately

One compressor over both hears their sum. Each bass drum stroke then turns the bass down for a
moment, and a long bass note holds the drums down: pumping. That is a known effect, and it was
decided against for this set.

Each by itself:

- **The kit** is evened in itself: every stroke present, the soft ones and the tails brought up.
- **The bass** is evened in itself: no note louder than its neighbours for being on a
  resonance or an open string.
- Then they add with a steady balance, and what sections 2 and 3 set up stays as set.

### 4.2 Slight

| | State | Starting values |
|---|---|---|
| **Before any sound:** the notes are known in advance, so loud ones can be played a little softer and soft ones a little firmer | **[plan]** | to within 3 dB of the phrase |
| **The kit as one:** the stroke's start passes, the body is held; a compressed copy under the plain kit | **[plan]** (`PopDrums.md` 6c) | attack 10 to 20 ms; back within an eighth note; 3 to 6 dB at the loudest; the copy 6 to 10 dB under |
| **The electric basses:** each has its own after the amp and DI are blended: an optical one at 3:1 (fingered, fretless), a faster one (picked, slapped) | **[built]** `src/guitaramp.h` | its ear averages over two 10 ms steps, so it does not ride a 41 Hz wave |
| **The bass's amp and speaker** squash the loudest low notes by themselves | **[built]** | |
| **The upright bass** | none; **[plan]**: the first row is its compressor | |
| **The room's far microphones** are compressed already | **[built]** `src/room.h` | |

- **The director sets the amount from the activity** (decided): little in a sparse or soft
  passage, more in a full chorus, planned ahead from the file so nothing is heard to move.
- **By style:** a jazz kit little or none: its dynamics are the music. A pop kit the values
  above.
- **What it must not do:** pump; reduce more than 6 dB; follow the bass's wave instead of its
  level; flatten the difference between a ghost note and a backbeat.
- **Where we stand:** a pop piece with no compressor had its peaks 21 dB over its average; the
  reference recordings have 11. The gap is the strokes' peaks.

### 4.3 The order of things

    the notes evened -> the instrument -> its own compressor -> the room -> (later) the band's, the last 2 dB

## 5. How the four lean on each other

| | | |
|---|---|---|
| Timing and spectrum | 5 ms between a kick and a bass on one note is 3 dB of low end | lock them where they share a note; free them where they do not |
| Rhythm and spectrum | a pattern that alternates them needs no respect at all | read the pattern first |
| Compression and spectrum | together, the kick ducks the bass | separately |
| Compression and timing | a compressed kit's tails are louder, so a loose stroke is easier to hear | more compression wants tighter time; one reading of the activity sets both |
| Timing and rhythm | being exactly together only tells if there was something to come together from | the spread goes to nothing at breaks, runs and endings |

## 6. Steps

1. **Measure the low band stroke by stroke.** Under 150 Hz, the level at each downbeat, on a pop
   piece and a jazz piece. If section 3.1 is right it scatters where kick and bass share a note
   and is steady where they do not. This tells whether the rest is worth doing.
2. **The kit hears the bass's octave** and how often the two land together, not only the note
   names: register and length chosen from that.
3. **The drum's length by tempo and by the bass's register.**
4. **The lock:** kick and bass tight, and the same way round, on shared notes; the shared drift
   in pop.
5. **The kit's compressor** (`PopDrums.md` 6c, stage 1), set from the activity.
6. **The notes evened before sound**, for the upright and the electric basses.
7. **Listen to each alone and together:** rhythm section only, then with the band.

## 7. Open, for the ear

- Whether the kick and the bass on the same note is the best case (they fuse) or the worst
  (their sum is at the mercy of timing). Section 3 says it is both, by how tight they are.
- How short a bass drum may be before it stops being felt.
- Whether a jazz kit wants any compression at all.
- How much of the bass's evenness should be played and how much compressed. Played keeps the
  tone; compressed adds its own.
