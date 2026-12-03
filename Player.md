# The player: one person under every instrument

What every player in pajupilli is before its instrument, what each of them keeps for itself
today, and an order of work for bringing it together. The owner, 2026-12-02, after the
vibrato engines had been brought under one wheel (`VibratoWheel.md`):

> let's attempt to unify the player ?

This document is the catalogue, the design and the record of building it. Step 1 of
section 5 is in the program (section 5.1). Steps 1 to 7 are meant to be inaudible and are
checked by comparing renders; step 8 changes the sound and is for the ear.

- **Read for it,** on 2026-12-02: `src/performer.h` and `src/performer.cc` (the shared base),
  the 55 player classes built on it and their sources, `src/ensemble.h`, `src/drumkit.h`,
  `src/jazzsinger.h`, the planning headers (`src/*plan.h`), and how `src/midifile.cc` drives
  a part. `src/cymbal.cc` was not read (its header was).
- **Nothing was listened to** for this document. Figures marked *measured* are counts from
  the sources or comparisons of renders.

## 0. The idea on one page

A player is a person first, a wind player or a drummer second, and a clarinettist or the one
at the hi-hat third.

    the person        a clock, a memory of its own line, its own noise and its seat's ways,
                      an ear for the band and the beat, the director's word, a breath
    the body          what a family of instruments asks of a body:
                        the one who blows    lungs, tongue, the support's wander, flutter
                        the one who strikes  two hands, a stroke's speed and place
                        the one who stops    a hand on the neck, fingers in turn
                        the one at the keys  hands and feet
    the hands         one instrument: this reed, this jet, this string, this head

Today the first two layers are one class, `Performer`, and it is a wind player: lips, a
tongue, breath, calibration tables for 128 notes. All 55 players are built on it, the
pianist and the drummers too. What is the person's has grown separately in each of them,
under different names.

## 1. What is there today

### 1.1 The base

`Performer` (`src/performer.h`) holds four things that are not the same kind:

| What | Used by |
|---|---|
| The interface: keys in, sound out, the pedal, a seed, a seat (`vary`), the band (`setBand`, `tuning`), the director's cue (`direct`), a knob | all |
| The controller's settings: dynamics, breath, vibrato depth and rate, bend, air, brightness, flutter, hardness, release | all, each giving them its own meaning (1.5) |
| A clock (`tick`, `now_`) and the last key's time and velocity (`articulate`) | nearly all call them; about a dozen keep clocks of their own beside it (1.4) |
| The wind player's: tables of lips, breath and fingering for 128 notes, the lips between soft and loud (`coverAt`), the ear that reads pitch from zero crossings (`listen`), the glide of fingers and lips, the tongue's stop | the flutist, the reed player and the horn player only (*measured*: no other source uses them; the synth lead uses the glide) |

### 1.2 The three wind players

`Player` (the flutist, `src/player.cc`), `ReedPlayer`, `HornPlayer`: the same skeleton
written three times (*measured*, by reading them side by side).

| | The same in all three | Each one's own |
|---|---|---|
| Keys | a stack of held keys; a key let go falls back to the one before, slurred; legato when a key is held or the pedal | the horn catches a key 40 ms after the last was let go |
| The attack | the base's choice of articulation, mapped to slur, breath, soft tongue, hard tongue, accent; each sets the tongue's seal, its opening and the lungs' push | the figures (seal 2 to 10 ms, push 5 to 40 ms); the flutist's syllables for a pan flute, trills, semi-slurs |
| The breath each block | dynamics from the controller, the breath and the key's velocity (followed in 60 ms); lungs with a fast push and a slower release; the support's wander at 1 and 2 Hz; the vibrato's wheel turned with the same arguments; flutter on the tongue | the pressure's law; the flutist's third wander and throat; the reed's jaw |
| The ear | the base's, reset at each note, faded through a glide | when it begins, how fast, its dead band; the flutist's second ear on a trill key; the horn's seat |
| The seat | the vibrato's rate +-8 %, depth +-15 %, flutter 23 to 31 Hz | the seed's word; the horn's `vary` for a section |
| The pose | lifted for loud and high, bowed for a phrase's end, a new side each phrase | two near copies on `HeldAim` (flutist, reed); the horn's own two lags |

About 40 members had the same name and meaning in all three.

### 1.3 The others, by family

| Family | Players | What the person does there today |
|---|---|---|
| Keyed synths | 8 (FM, atmosphere, echoes, the singing arc, the pyrophone, sci-fi, rain, the aeolian harp) | the same player copied eight times: keys, the pedal, bend; nothing of a person |
| The synth lead | 1 | the winds' key stack and legato; a vibrato per note |
| Voices | the choir's singer, the choir, the lead singer | lungs, staggered breaths, a seat's own pitch, vibrato and vowel; the lead singer is not built on the base at all and reads its part ahead |
| Keyboards | piano, electric grand, tine piano, clavinet, harpsichord, pipe organ, tonewheel organ, accordion, harmonium | feet (the piano's pedal speed, the organs' swell, the harmonium's treading), the bellows' travel; no memory of the line except the tonewheel's |
| Free reed in the mouth | harmonica | the lungs' fill choosing blow or draw, the hands, its own ear while bending |
| Plucked and bowed | 3 guitars, harp, the modal player (koto, banjo, fiddle, vibraphone), bars, 2 double bass players, 4 electric bass players, fretless | a hand on the neck, fingers or pick in turn, the note before (key, string, velocity), repeats varied, a note ringing into a join; each written out for itself |
| Solo bowed (violin, viola, cello, contrabass, fiddle) | 1, or 2-4, or a section of 3-12 | since 2026-12-03 the director decides once per part (research/solo_or_section.md): one player with a left hand that stops chords on adjacent strings within its reach and one bow arm for two strings (a shared speed and place, its tilt shifting the weight), or a few or a section of seated players, each its own build and habits; the same reading is planned for the winds and the choir |
| Percussion | 16 | which hand, time since the last stroke, a stroke's scatter of speed and place, a held key as a roll; no drummer: every drum has its own player and its own hands |

### 1.4 The person, kept many times

Counted from the reading of the sources, so each number is about right, not exact; names as in the code:

| Kind of state | Written separately in | Examples |
|---|---|---|
| A second clock beside the base's | about 12 players | `t_`, `clock_`, and five that reuse the base's own name `now_` |
| Time since the last note or stroke | about 18 | `sinceNote_` (6 players), `sinceAny_`, `lastOn_`, `lastStroke_`, `lastT_`, `sinceTap_` |
| The last key, string or velocity; the usual velocity | about 12 | `lastMidi_`, `lastVel_` (5 reuse the base's name), `velMean_`, `meanVel_`, `velSmooth_` |
| Which hand, finger or direction comes next | about 15 | `hand_`, `pickWay_`, `up_`, `finger_`, `dir_`, `bowDir_` |
| Its own noise and a stroke's scatter | about 30 | `rng_` with `ur()` or `urand()`, two definitions of each |
| Velocity to a stroke's speed | about 12 strikers | `top * v^ex * (0.75 + 0.5 * dynamics)`, and a 0.7 + 0.6 variant |
| A held key becomes a roll or a swirl | 5 | stick snare, timpani, shaker, brush snare, cymbal |
| Following the tuning asked | 4 ways | zero crossings (winds); the band's pull (fretless, koto, tubular bells); the song's last onsets (guitar); a glide to the asked cents (choir, lead, bow) |
| Breath or a reserve that runs out | 6 | the horn's inhaling, the choir's staggered breaths, the lead singer's phrases, the harmonica's lungs, the bellows, the bow |
| A seat's own ways | 4 | the horn's and the bowed string's `vary`, the choir's seat, three structures with a seat's lateness |
| "How is this key to be played": the plan's entry within 40 to 50 ms of now | 4 or more | the riff guitar, the jazz guitar, the electric bass, the banjo |

### 1.5 One name, many meanings

The controller's settings are named for a wind player and mean something else at most
instruments. That is by design (one controller for everything), and stays.

| Setting | Flute, reeds, brass | Elsewhere |
|---|---|---|
| dynamics | breath pressure, lip opening | hammer, stick or pluck speed; the organ's swell |
| breath | added to dynamics | the tonewheel's expression pedal, the clavinet's key pressure, bow speed, the roll's rate |
| lip roll | pitch bend with the lips | bend; the clavinet's wah; a finger's slide |
| air | focused to airy | the bass's pull angle, the bow's pressure, the clavinet's pickup |
| flutter | flutter tongue | the rotary speaker's fast speed, the vibraphone's motor, bow tremolo, the harmonica's hands, the bass's ghost notes |
| hardness | the tongue's attack | hammer or mallet hardness, nail or flesh, the synths' key velocity |

### 1.6 Around the players

- **The file player reaches past the interface 52 times** (*measured*: the casts to one kind
  of player in `src/midifile.cc`): the pianist's foot and breath, the bassist's slap, the
  organist's registration, the guitarist's plan.
- **Fifteen plans** (`src/*plan.h`) each hold one player's reading of the piece before it
  plays: the jazz guitarist's, the bassist's left hand, the trumpeter's breaths, the
  pianist's pedal, the drummer's ride. They share no form.
- **The dealing of keys** (`src/ensemble.h`) keeps a clock, each voice's last note and the
  band's pull on it: also the person's.

## 2. Found on the way

Not changed; each is a matter of its own.

| What | Where | Why it matters |
|---|---|---|
| A choir singer has a `vibRate_` of its own with the base's name | `src/choir.h` | the director's vibrato (rate, depth, delay) is written to the base's and never reaches a choir singer. 2026-12-03: it does now, on the seat's own (depth and rate as factors, the delay with the seat's spread; `PJ_CHOIR_DIRVIB` 0: as before); to be heard |
| The fretless bass has `vibDepth_` and `vibRate_` of its own with the base's names | `src/fretless.h` | the controller's vibrato setting does not reach it; it reads the director's cue itself |
| Players with a member named as the base's `now_`, `lastVel_`, `hold_`, `release_`, `wander_` | hand drum, timpani, slap bass, brush snare, harp, piano; guitar, jazz guitar, double bass; metal percussion, modal; jazz guitar; cymbal | two variables with one name in one object: a setting can go to the one that is not read. Step 3 renames them |
| The bass drum's seed is mixed by hand (`4241u + 7919u * s`) | `src/kick.h` | the project's rule: seeds go into the generator's own seeding |
| `blowing_` set at a stroke and never cleared | clap, wood and metal percussion, bell tree, the brass section's wrapper | "is it still sounding" is always yes; the dealing of keys reads it |
| The modal player never sets the note it sounds | `src/modalinst.cc` | `sounding()` is always -1 for koto, banjo, fiddle, vibraphone |

## 3. The design

### 3.1 Three layers

| Layer | Class | Holds |
|---|---|---|
| The person | `Performer` | the interface; the controller's settings; one clock; the memory of its own line; its own noise; its seat's ways; the ear's wish (cents) and the band; the beat; the director's cue; the breath as a phrase's measure |
| The body | `WindPlayer` (built), then the one who strikes, the one who stops strings, the keyed synth | what 1.2 and 1.3 show as written many times for a family |
| The hands | the 55 classes, smaller | one instrument's own |

### 3.2 Rules

1. **A step that moves code changes no sound.** It is checked by rendering before and after
   and comparing the files byte for byte. Where a compiler's rounding differs, the
   difference is measured and written down.
2. **A step that changes sound is its own step,** with listening files for the owner.
3. **The figures stay each instrument's.** What is shared is the mechanism; the flutist's
   tongue seals for 4 ms and the trumpeter's for 10.
4. **One name, one variable.** A layer does not declare a member the layer under it has.
5. **The person decides nothing about the instrument,** and the instrument keeps nothing
   that is the person's.
6. **The controller's wind names stay** (1.5): they are the instrument's panel, not the
   person.

## 4. The person's memory (for step 4)

What 1.4 shows every family keeping, as one small structure kept by one call at each key:

| Kept | Read today as |
|---|---|
| time now; time since the last key down, the last key up | `sinceNote_`, `sinceAny_`, `lastOn_`, `noteOnAt_`, `lastOffAt_` |
| the gap before this key (silence, or overlap) | `gapBefore_`, `gap_`, the articulation's overlap |
| the last key and its velocity | `lastMidi_`, `last_`, `lastVel_` |
| the usual velocity (a slow mean) | `velMean_`, `meanVel_`, `velSmooth_` |
| how many times the same key has come in a row | `repeats_` |
| the usual gap (the median of the last four) | the brush snare's `gap_` |

Each player's own figures differ (a mean over how long; what counts as a repeat), so each is
moved over by itself and compared.

## 5. The order of work

| Step | What | Sound |
|---|---|---|
| 1 | The one who blows: the shared body of the flutist, the reed player and the horn player in one class **[built 2026-12-02, 5.1]** | the same |
| 2 | The rest of the winds' skeleton: the legato rule, the velocity held inside the note's calibrated range, the director's join read once, the attack as a table of each instrument's figures, the ear's reset, the pose | the same |
| 3 | The base cleaned: the tables of lips and fingering, the lips between soft and loud and the zero-crossing ear move from the person to the one who blows; the members of 2 that share a name with the base renamed | the same |
| 4 | The person's memory (4), one family at a time | the same |
| 5 | The eight keyed synths: one player | the same |
| 6 | The one who strikes: the hands in turn, the stroke's speed from the velocity, its scatter, a held key as a roll | the same |
| 7 | The plan's entry for a key read in one way; the file player's 52 special cases as words to the person | the same |
| 8 | For the ear, each by itself: one ear for all who can tune; a breath for every player (`Breathing.md`); a drummer as one person with two hands over the whole kit; the choir hearing the director's vibrato | changes |

### 5.1 Step 1 as built: the one who blows (2026-12-02)

`src/windplayer.h`, a class `WindPlayer` between `Performer` and the three wind players.

| Moved into it | Was |
|---|---|
| The held keys and their order, `pressKey`, `liftKey` | three copies of the stack and of its two loops |
| The lungs, `fillLungs` | three copies |
| The clocks on the note, since the air stopped, since the last slur | three sets of members |
| The tongue's seal, opening and floor | three sets of members |
| The velocity as dynamics, `followVelocity` | three copies |
| The player's noise, the support's wander at 1 and 2 Hz, `wanderOn`, `wanderAt` | three copies of the generator and of the filter |
| The vibrato's wheel, `turnVibrato`, `vibratoDepth` | three copies of the same call |
| Flutter, `flutterTongue` | three copies; the flutist's drifting rate is its argument |
| A seeded player's own ways, `ownWays` | three copies of five lines |
| A slur's gesture and a practised slur's lead | three sets of members |

- **The figures that differ stay where they were:** the flutist's first tongue opening and
  push (5 ms against the others' 4 and 8) are set in its constructor.
- **Not moved yet:** `noteOn`'s rules, the attack tables, the pose, the ear's calls: step 2.

**Checked** (*measured*, 2026-12-02), the program built from the same sources before and
after the step:

| What was rendered | Result |
|---|---|
| The demo of 23 instruments: flute, piccolo, recorder, pan flute, shakuhachi, ocarina, whistle, bottle, oboe, English horn, clarinet, alto and tenor saxophone, bassoon, bagpipe, trumpet, horn, trombone, tuba, the brass section, and a synth lead, a grand piano and a violin beside them | every file the same to the byte |
| 25 s of random keys, velocities, flutter, vibrato, pedal and overlapping keys (the program's own fuzz run, one seed) on flute, pan flute, recorder, clarinet, alto saxophone, oboe, trumpet, horn, trombone | every sound the same to the byte |
| Two whole pieces with seated players (a symphony's movement, 9 min; a piano concerto's movement, 12 min) | each the same to the byte |
| The reference build twice on the symphony | the same file: a difference would have been the step's |

A third piece (a cantata's opening, 25 min) agrees to the byte through its first 19 min: the
reference render was cut off there while its file was being written, with the same peak
reported by both.

**Seen on the way:** in the fuzz run the trombone's highest sample is 10.8 and the trumpet's
2.2 (full scale 1), before and after alike. Not looked into.
