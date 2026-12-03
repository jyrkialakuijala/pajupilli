# Detuning: a catalogue

Where pajupilli tunes two or more sounders of one note a little apart, so that they beat or
shimmer: the strings of a key first, then everything else built the same way. For each: where the
code is, what is apart, how the amount is defined, and its knobs. Read from the sources on
2026-11-30; the numbers are the defaults in the code. Nothing here was measured or listened to
for this catalogue; the beat rates given as examples are computed from those numbers.

From 2026-12-02 section 9 is also the record of bringing these under one system
(`src/detune.h`); its first step is in the program.

Left out, because they move a whole instrument or a whole note, not two sounders against each
other: the pianos' stretched tuning, temperaments, the tuning by ear among players, the maqam
tunings, vibrato (`Vibrato.md`).

## 0. How a detuning is defined

The code uses four units. They are not interchangeable: they decide how the beat changes over
the keyboard.

| Unit | Formula | The beat over the keyboard | Used by |
|---|---|---|---|
| Cents | f x 2^(c / 1200) | doubles each octave up | piano unisons, courses, synth oscillators, the organ's céleste, players' seats |
| Hertz | f + b | the same everywhere; wider in cents in the bass | honky-tonk, organ pipes and ranks, the FM piano's generators |
| Beats at A4 | f + b x sqrt(f / 440) | rises slowly with pitch | the accordion's musette, the harmonium's céleste |
| A share | f x (1 + s) | as cents (0.1 % is 1.73 cents) | a string's two directions, resonators, doublets |

One cent at a pitch f beats at 0.000578 x f a second: 0.25 Hz at A4, 0.064 Hz at A2.

Three more things define a detuning besides its size:

- **The layout.** Either side of the note (one flat, one sharp, the note between them), or one
  sounder on the note and the others off it.
- **When it is drawn.** Once for the instrument (a fixed seed: the same piano every time), once
  for a seat, or anew at every key press.
- **Whether the sounders hear each other.** Piano strings on one bridge, organ pipes on one
  chest and synth voices on one board pull towards each other: there the number in the code is
  what the sounders are tuned to, not what is heard.

## 1. At a glance

| # | What is apart | Code | Plays | Amount | Layout |
|---|---|---|---|---|---|
| 1 | A key's 2 or 3 strings | `src/piano.cc` | grand, bright, upright | 0.08 cents (bass) to 0.03 (top) | middle string true, outer ones either side |
| 2 | The same, neglected | `src/pianoinst.cc` | honky-tonk | about 1 Hz a string; 15 % of strings 3 Hz flat | outer either side, middle a little |
| 3 | A key's 2 strings | `src/electricgrand.cc` | electric grand | 2 cents (bass) to 0.4 (top) | either side |
| 4 | A course of 2 or 3 | `src/dulcimer.cc` | dulcimer | 1.2 cents (bass) to 0.8 (top) | as 1 |
| 5 | A course of 3 | `src/atmosphere.cc` | fx-atmosphere | 0.5 to 1.5 cents | outer either side, middle near the note |
| 6 | A course of 3, and a fifth | `src/soundtrack.cc` | fx-soundtrack | 1.5 to 4 cents | as 5 |
| 7 | One string's two directions | pianos, guitars, basses, harp, bowed, plucked | (section 3) | 0.02 % to 1.2 % | one direction off the other |
| 8 | 2 or 3 whole FM voices | `src/fmsynth.cc` | electric-piano-2 | 1/7 Hz | either side |
| 9 | Two arcs | `src/brightness.cc` | fx-brightness | 3.6 to 6 cents | the large on the note, the small off |
| 10 | Two oscillator cores | `src/lead.cc` | six synth patches | 6 to 20 cents | either side |
| 11 | Three clocked oscillators | `src/clockosc.h` | lead-fusion, lead-bass+lead | -1.5 / +4 / 0; -2 / +2 cents | by ear, uneven |
| 12 | Three singers a key | `src/singer.cc` | pad-choir | up to 6 cents | the first on the note |
| 13 | Three reed sets | `src/accordion.cc` | accordion | 3.5 beats a second at A4 | one flat, one true, one sharp |
| 14 | A second reed row | `src/harmonium.cc` | harmonium | 1.5 beats a second at A4 | sharp |
| 15 | A sharp rank; every pipe | `src/organ.cc` | church organ | 6 cents; 0.22 Hz a pipe, 0.22 Hz a rank | sharp; random |
| 16 | Players of a section | `src/bassinst.cc`, `src/hornplayer.cc`, `src/choir.cc` | strings, brass, choir | 6 / 4 / 6 cents | each seat its own |
| 17 | A resonator and its bar or fork | `src/bars.cc`, `src/echoes.cc`, `src/modalinst.cc` | celesta, marimba, xylophone, vibraphone, fx-echoes | 0.3 % to 0.8 % | either way, per key |

## 2. Several strings for one key

### 2.1 The pianos' unisons (`src/piano.cc`, `PianoDesign::unisonCents`)

- **Strings a key:** the grand 1 (keys 1 to 8), 2 (9 to 13), 3 (from 14). The upright 1 (1 to 8),
  2 (9 to 27, the wound ones), 3 (from 28).
- **Definition:** a spread in cents, 0.08 at the lowest key falling evenly to 0.03 at the
  highest, each string x 0.7 to 1.3 of its own. Two strings: half the spread flat, half sharp.
  Three: the middle one true, the outer ones a spread flat and a spread sharp, never quite
  evenly because each draws its own factor.
- **Drawn:** once, from the design's seed; the same every run.
- **Size:** at A4 an outer string is 0.04 to 0.07 cents from the middle one: a beat every one
  to two minutes, as tuned. That beat is not heard: strings this close on one bridge lock into
  one tone with two decays (`Resonances.md`, section 3.3).
- **Knobs:** `PJ_PIANO_MISTUNE` (x the spread, 1). `PJ_PIANO_UNIDET` (every unison exactly this
  many cents apart, for studying the coupling; off).
- The bright piano and the upright take the grand's spread unchanged.

### 2.2 The honky-tonk (`src/pianoinst.cc`, applied in `src/piano.cc`)

Defined in hertz, so the beats are about as fast all over the keyboard.

- **Every string its own:** the outer strings of three, and both of two, about 1 Hz either side
  (x 0.6 to 1.4); the middle one of three within 0.2 Hz. Capped at 20 cents, which matters under
  about 100 Hz. `PJ_HONKY_HZ` (1), `PJ_HONKY_CAP` (20).
- **The treble sags:** every string above middle C flat by up to 1 Hz, above C5 by up to 2 Hz.
  `PJ_HONKY_TREBLEFLAT` (1).
- **Strings gone flat:** 15 % of all strings, each about 3 Hz flat (x 0.7 to 1.3), capped at
  40 cents. `PJ_HONKY_FLAT` (0.15), `PJ_HONKY_FLATHZ` (3).
- **The older recipe in cents** (off): a trichord's outer strings either side by
  `PJ_HONKY_CENTS`, x 0.67 in the bass to x 1.33 in the treble, each key x 0.6 to 1.4, the wound
  pairs clean; flat strings by up to `PJ_HONKY_FLATMAX` (25) cents.

### 2.3 The electric grand (`src/electricgrand.cc`)

- One wound string to F#2, two from G2 up.
- The same definition as 2.1 with a spread of 2 cents (bass) to 0.4 (top): 25 and 13 times a
  grand's. The reason in the code: its stiff bridge does not pull the pair together, so they beat.
- At A4 the pair is 0.8 to 1.5 cents apart: a beat every 3 to 5 seconds. No knob of its own.

### 2.4 The hammered dulcimer (`src/dulcimer.cc`)

- Courses of two strings below G3, three above.
- The same definition with a spread of 1.2 cents (bass) to 0.8 (top): "the shimmer".
- At A4 an outer string is 0.7 to 1.3 cents from the middle: a beat every 3 to 6 seconds.
- `PJ_DULCIMER_MISTUNE` (x the spread, 1).

### 2.5 The harpsichord (`src/harpsichord.cc`): no detuning between its choirs

Four choirs (two 8', a 4', a 16'), each string a key of its own with one string. The two 8'
choirs are tuned to exactly the same pitch; the 4' and 16' exactly an octave off. What differs
between the 8' rows is the string's length and stiffness and where it is plucked. Its only
tuning apart is the bridge pin's (section 3).

### 2.6 The keyed psaltery (`src/atmosphere.cc`, fx-atmosphere)

- A course of three steel strings, each kept singing by its own magnet: three tones that beat.
- **Definition:** d = 0.5 to 1.5 cents x 2 x the chorus knob (0.5): the outer strings d flat and
  d sharp, the middle within 0.15 d of the note.
- **Drawn:** anew at every key press.
- `PJ_ATMO_CHORUS` (0.5; 0 none, 1 twice as wide), the fourth knob live.

### 2.7 The keyed aeolian harp (`src/soundtrack.cc`, fx-soundtrack)

- Four nylon strings: three on the note, one on its fifth.
- **Definition:** d = 1.5 to 4 cents: two strings d flat and d sharp, the third within 0.2 d of
  the note; the fifth at 3 : 2, within half a cent.
- **Drawn:** anew at every key press. No knob.

## 3. One string, two tunings

A string swings in two directions, and its ends give differently in each, so every string is
already two tunings a little apart. Heard through one bridge or one pickup they beat slowly: the
tone blooms and breathes, and the decay has two stages.

| Instrument | Code | Defined as | Amount | Each overtone |
|---|---|---|---|---|
| Pianos | `src/piano.cc` `sideTuneCents` | sideways against up-and-down, cents, either way | 0.5 to 1.5 cents | the string's one draw |
| Harpsichord | `src/harpsichord.cc` | the same (the bridge pin) | 7 to 21 cents (0.4 % to 1.2 %) | the string's one draw |
| Electric clavichord (`clavi`) | `src/clavi.cc` | a beat rate in Hz | 0.5 to 2 Hz x sqrt(1 - depth) | all alike |
| Nylon guitar | `src/guitar.cc` `alongDetune` | along the top sharper, a share | 0.15 % (2.6 cents) | all alike |
| Steel, electric, jazz guitars | `src/guitar.cc` | the same | 0.07 % (1.2 cents) | each its own, +-50 % |
| Electric bass | `src/bassspec.cc` | the same | 0.06 % (1.0 cent) | each its own, +-50 % |
| Harp | `src/harp.cc` | half the split flat, half sharp | 0.05 % to 0.3 % | each its own |
| Double bass, cello, viola, violin | `src/bass.cc` | along the top against towards it | 0.02 % to 0.12 % at the fundamental, up to 0.32 % from the 6th overtone | each its own |
| Sitar, banjo, koto | `src/modalinst.cc`, `src/modal.cc` | a share, its sign drawn per overtone | 0.2 % | sign only |
| Shamisen | the same | the same | 0.3 % | sign only |

- **Pianos:** `PJ_PIANO_SIDETUNE` (1 cent). The code's reason: without it the two swings settle
  at once into one mix, with no aftersound.
- **Harpsichord:** `PJ_HPSI_SIDETUNE` (14 cents).
- **Electric clavichord:** only keys below E4, and of those 60 % (`PJ_CLAV_SIDE`). Each beating
  key has a rate R (0.5 to 2 Hz) and a depth D (0.3 to 0.95, up to about 15 dB); the two swings
  are R sqrt(1 - D) apart and coupled by R sqrt(D) / 2. Drawn once.
- **Guitars:** `PJ_GUITAR_ALONGDETUNE` (nylon), `PJ_STEEL_SPLIT`, `PJ_EGTR_SPLIT`. Fixed for
  the instrument ("its saddle and nut").
- **Bowed strings:** an open string has a third of a stopped one's split (most of it is the
  soft fingertip's). `PJ_BASS_ALIVE` scales it.

## 4. Other sounders in unison

### 4.1 The FM electric piano's generators (`src/fmsynth.cc`, electric-piano-2)

- Each key is played "like a piano's unison": one whole six-operator voice below C2, two from C2,
  three from C3 up.
- **Between generators:** 1/7 Hz apart, in hertz: a beat every 7 seconds at any pitch. Either
  side of the note. `PJ_DX_SPREAD` (x, 1); `PJ_DX_ONE` (36), `PJ_DX_TWO` (48) move the borders.
- **Inside a generator:** the factory voice's own operator detune: operator 1 +3 steps,
  operator 5 -7, operator 6 +7, the rest 0. A step is about 1.2 cents at middle C (1.7 at A2,
  0.7 at C6), by the measured law in the code.

### 4.2 The singing arcs (`src/brightness.cc`, fx-brightness)

- Two arcs a key, a large one on the note and a small one (0.35 of its sound) off it.
- **Definition:** 12 cents x the chorus knob (0.5) x 0.6 to 1.0: 3.6 to 6 cents. Sharp on odd
  keys, flat on even ones. Drawn at every key press.
- `PJ_ARC_CHORUS` (0.5; 0 to 12 cents), the second knob live.

### 4.3 The synth voice's two cores (`src/lead.cc`, `LeadPatch::detune`)

- **Definition:** semitones, split around the note: the first core half of it flat, the second
  half of it sharp.

| Patch | Apart | Beat at A4 |
|---|---|---|
| synth-brass-1 | 6 cents | 1.5 Hz |
| lead-charang | 7 cents | 1.8 Hz |
| pad-warm | 8 cents | 2.0 Hz |
| pad-sweep | 10 cents | 2.5 Hz |
| synth-strings-1 | 12 cents | 3.1 Hz |
| synth-strings-2 | 20 cents | 5.1 Hz |

- A patch with a second core and no sync beats even with no detune set: the second core tunes
  itself at power-on with its own error.
- The voices on one board pull together near unison (the wiring model in `src/lead.h`;
  `PJ_ANALOG` scales it). `-leadpair CENTS VOICES` prints how far apart two voices end up.

### 4.4 The three clocked oscillators (`src/clockosc.h`)

- **Definition:** each oscillator's detune in cents, "set by ear", uneven on purpose.

| Patch | Oscillators | Clock |
|---|---|---|
| lead-fusion, lead-fusion-hot | -1.5 and +4.0 cents on the note, 0 an octave below | each its own |
| lead-bass+lead | -2 on the note, +2 an octave below | shared: exactly apart |

- **On top, with clocks of their own:** a tuning error of up to 1 cent drawn at power-on, a
  warmth wander of 1.5 cents rms over about 20 s, a flicker of 0.4 cents rms over about 0.3 s.
  Nothing locks: the beats never repeat.
- **Knobs:** `PJ_FUSION_DETUNE` (x, 1); `PJ_FUSION_GRID=1` (whole divisors of a 2 MHz clock: a
  tuning grid's sound).
- **The hand on the knobs** (`src/knobride.cc`, `PJ_KNOBRIDE`): into a section that grows, the
  detune is turned up to x 1.5 at the arrival and let go within a beat.

### 4.5 The pad's three singers (`src/singer.cc`, pad-choir)

- The first singer on the note; the other two each up to 6 cents either side, fixed.
- Each drifts slowly by about 1.5 cents (over 1.5 s) and has its own vibrato rate (+-8 %).

### 4.6 The accordion's musette (`src/accordion.cc`)

- From C3 up: three 8' sets, one in tune, one flat, one sharp.
- **Definition:** in beats: 3.5 a second at A4 x sqrt(f / 440), turned into cents and capped at
  25. At A4: 13.7 cents either side, the outer sets 7 beats a second against each other. The cap
  is reached just at the bottom key.
- Below C3: a 16' and an 8', no musette.
- **Every reed:** the tuner's last scrape, within 1 cent. The bandoneon's 4' is tuned to its 8'
  as a pure octave, within 0.2 cents.
- `PJ_ACC_BEAT` (3.5; 0: one set).

### 4.7 The harmonium's Voix céleste (`src/harmonium.cc`)

- A second 8' row in the treble (from F4), sharp.
- **Definition:** 1.5 beats a second at A4 x sqrt(f / 440): 5.9 cents at A4.
- Only with `PJ_HARM_REG=celeste`; the default registration has none.
- Every reed within 1 cent of its pitch.

### 4.8 The church organ (`src/organ.cc`)

- **The Voix céleste 8':** a string rank 6 cents sharp of the Gamba, from tenor C up. In cents:
  0.45 beats a second at tenor C, 1.5 at A4, 3.6 at C6.
- **Every pipe:** up to 0.22 Hz (1/4.5) off its stop. **Every stop:** up to 0.22 Hz off the
  others. In hertz, so two pipes beat at most about 0.44 Hz whatever their pitch: "a slow swell;
  pure intervals alone sound clinical". `PJ_ORGAN_DETUNE_HZ`, `PJ_ORGAN_RANK_HZ`.
- **The two stopped flutes** are set by hand: the Rohrgedackt at 0, the Gedackt +0.15 Hz.
  `PJ_ORGAN_ROHR_HZ`, `PJ_ORGAN_GEDACKT_HZ`.
- **The swell** is 0.3 degrees warmer than the church: 0.9 cents sharp. `PJ_SWELL_WARM`.
- `PJ_ORGAN_DETUNE` (0): a further random offset in cents.
- **The pipes pull each other** through the air at their mouths (`PJ_ORGAN_COUPLE`, 0.3). At
  full strength they pulled unisons 10 cents apart together and made slow warbles on held keys.

## 5. Players in unison

Nothing is chorused in a section: each player is a whole instrument, a little off.

| Section | Code | Each seat | Drawn |
|---|---|---|---|
| Strings (24 players) | `src/bassinst.cc` `BowPlayer::vary` | up to 6 cents either way, stopped notes only | per seat, fixed |
| Brass | `src/hornplayer.cc` `HornPlayer::vary` | +-4 cents, from a table of ten so that no two land together | per seat, fixed |
| Choir | `src/choir.cc` `SingerPlayer::vary` | 6 cents (standard deviation), at most 15 | per seat, fixed |

- **Strings:** open strings stay true. Each seat also has its own vibrato and bow.
- **Brass:** `PJ_BRASS_CENTS` (4). The seats come out between -3.8 and +3.8 cents.
- **Choir, further:** every note 4 cents off (standard deviation, at most 10), drawn anew; every
  entry starts from below (15 cents under on average) and closes in 0.06 s; each singer drifts
  as in 4.5.
- **Flutes and reeds** have no offset of their own for a seat: two flutes on one note are apart
  only by their instruments and their ears.

## 6. A resonator beside its sounder

Not two sounders but a sounder and the air it is tuned to. A little off changes how fast the
bar gives its sound away, and can beat.

| Instrument | Code | The resonator | Off by |
|---|---|---|---|
| Celesta | `src/bars.cc` | the box under each bar | up to 0.3 % either way, per key (`PJ_CEL_BOXDETUNE`) |
| Marimba, xylophone | `src/bars.cc` | the tube under each bar | up to 0.4 % either way, per key |
| Vibraphone | `src/modalinst.cc` | the tube under each bar | 5 cents flat, every key |
| Tuning-fork keyboard (fx-echoes) | `src/echoes.cc` | each fork's box | up to 0.8 % either way, per key |

## 7. Relatives

**One body, two tunings** (as section 3, in things that are struck):

| Instrument | Code | The split |
|---|---|---|
| Tubular bells | `src/bars.cc` | 0.15 % at the 4th partial (about 1.5 Hz at C5), wider upwards, about 1 % at the 8th |
| Church and carillon bells | `src/bars.cc` | 0.1 % to 0.4 % by partial, x 0.5 to 1.5 (`PJ_BELLS_SPLIT`) |
| Steel pan | `src/modalinst.cc` | 0.2 % |
| Kalimba | `src/modalinst.cc` | 0.05 % |
| Agogo | `src/modalinst.cc` | 3 %: a roughness more than a beat |
| Taiko | `src/modalinst.cc` | the lowest mode at 0.975 and 1.059 (the two heads through the air) |

**Each key a little off the next** (one sounder a key, so nothing beats within a note):

- The tine piano (`src/tinepiano.cc`): each key up to 2 cents off the factory's stretch
  (`PJ_TINEPIANO_WEAR`).
- The harmonica (`src/harmonica.cc`): each reed within the tuner's 1 cent.
- A gut string's overtones (`src/harp.cc`, `src/bass.h`): each a few cents off its place (harp:
  gut 3, nylon 1.5, wire 0.7 cents).

**Detuning made afterwards:** the chorus, ensemble and phaser units, the rotary speaker, the
tape echo's wobble: in `Vibrato.md`, section 3.

## 8. What the catalogue shows

- **The acoustic pianos' unisons are extremely tight.** 0.03 to 0.08 cents is a beat every
  minute or two at A4, and well inside what the bridge locks together (`Resonances.md`, 3.3). The dulcimer (about 1 cent) and the electric grand (0.4 to 2) are thirteen
  to twenty-seven times wider. Whether
  the grand should have more is a question for the ear; `PJ_PIANO_MISTUNE` tries it.
- **The harpsichord's two 8' choirs are in perfect tune with each other.** Two rows tuned
  apart by a fraction of a cent, as the pianos' unisons are, do not exist there.
- **The units differ by family, on purpose:** cents where the builder tunes by interval
  (strings, synths), hertz where the fault is a fixed beat (a neglected piano, pipes), beats
  rising with pitch where a reed tuner counts them. The organ's céleste is the exception: in
  cents, so it beats eight times faster at C6 than at tenor C, where the harmonium's rises only
  with the square root.
- **Drawn once or drawn every time.** Pianos, guitars, organ, reeds and seats are fixed
  instruments. The psaltery, the aeolian harp and the arcs draw a new spread at every key press,
  so a repeated note does not beat the same way twice.
- **Flutes and reeds have no seat offset,** unlike strings, brass and choir.
- **Many of the amounts have no knob:** the electric grand's unisons, the aeolian harp's course,
  the string seats' 6 cents, the choir's 6 cents, the marimba's tube.

## 9. One system (2026-12-02)

The owner, 2026-12-02:

> let's unify the detuning system -- like the one detuning the piano's strings and the one
> used in electric piano -- where else?

Where else: sections 1 to 7. What section 0 shows every one of them to need is now said once,
in `src/detune.h`:

| | In `src/detune.h` | Was |
|---|---|---|
| The unit | `Apart`: cents, hertz, beats at A4, a share; `apartCents`, `apartHz`, `apartRatio`, `centsRatio` turn an amount at a pitch into what the instrument needs | each place its own formula |
| The layout | `eitherSide(j, n)`: two sounders half a spread flat and sharp, three one flat, one true, one sharp | written out in the piano and in the FM piano, each its own way |
| One scale | `detuneAll()`, the knob `PJ_DETUNE` (1): x every unison's spread; 0 is every unison exactly in tune, 2 twice as wide | no common knob; three of the places in 9.1 had none at all |

How wide, each sounder's own share of the spread and when it is drawn (once for the
instrument, for a seat, at every key press) stay with each instrument: they are its character.

### 9.1 Step 1 as built: several sounders of one note

| # (section 1) | Place | On `src/detune.h` | Its own knob, still there |
|---|---|---|---|
| 1 | The pianos' unisons (grand, bright, upright) | layout, scale | `PJ_PIANO_MISTUNE` |
| 2 | The honky-tonk | hertz to cents, scale (the strings' hertz, the treble's sag, the strings gone flat) | `PJ_HONKY_HZ`, `PJ_HONKY_TREBLEFLAT`, `PJ_HONKY_FLATHZ` |
| 3 | The electric grand's pairs | layout, scale | none before: now `PJ_DETUNE` |
| 4 | The dulcimer's courses | layout, scale | `PJ_DULCIMER_MISTUNE` |
| 5 | The psaltery's course of three | cents to ratio, scale | `PJ_ATMO_CHORUS` |
| 6 | The aeolian harp's three strings | cents to ratio, scale (the fifth's own half cent is not a unison and is not scaled) | none before |
| 8 | The FM piano's generators | layout (in hertz), scale | `PJ_DX_SPREAD` |
| 9 | The two arcs | cents to ratio, scale | `PJ_ARC_CHORUS` |
| 13 | The accordion's musette | beats to cents, scale | `PJ_ACC_BEAT` |
| 14 | The harmonium's céleste | beats to hertz, scale | none before |

The pianos, the electric grand, the dulcimer and the harpsichord were already one piece of
code (the piano's strings, `src/piano.cc`), so the unison there is one place, not four.

**Checked** (*measured*, 2026-12-02): with `PJ_DETUNE` unset, the demo of each of 20
instruments rendered by the program before and after is the same file to the byte: grand,
bright and upright piano, honky-tonk, electric grand, dulcimer, harpsichord, both electric
pianos, the clavinet, the three effects (atmosphere, soundtrack, brightness), accordion,
bandoneon, reed organ with and without its céleste, a synth string patch, the pad choir and
the church organ. With `PJ_DETUNE` at 0 and at 3 the grand, the electric grand, the FM
piano, the psaltery and the honky-tonk change. On the accordion's A4, `PJ_DETUNE=2` gives
the same file as `PJ_ACC_BEAT=7`. (The accordion's demo lies where its 25 cent cap holds, so
there a wider musette changes nothing: one A4 was rendered for it.) Nothing was listened to.

### 9.2 The order of work

| Step | What | Sound |
|---|---|---|
| 1 | Several sounders of one note on the shared units, layout and scale **[built, 9.1]** | the same |
| 2 | The rest of sections 4 and 5: the synth voice's two cores, the three clocked oscillators, the pad's three singers, the church organ's céleste and pipes, the seats of brass and choir **[built 2026-12-03]**, the seats of strings | the same |
| 3 | One string's two directions and a resonator beside its bar (sections 3, 6, 7): the same units; whether they belong under the same scale is open (they are not a tuner's choice) | the same |
| 4 | A unison as one description (unit, spread from bass to top, each sounder's own share, when drawn), so a new instrument states it in one line and gets its knob | the same |
| 5 | For the ear, each by itself, from section 8: the grand's unisons wider than a twentieth of a cent; the harpsichord's two 8' rows a little apart; a seat's own pitch for flutes and reeds | changes |

### 9.3 Open, for the ear

- **`PJ_DETUNE` itself:** what the instruments are like with every unison exactly in tune, and
  at twice the spread. Not heard yet.
- **With `PJ_DETUNE=0` the honky-tonk** loses its strings' spread, the treble's sag and the
  flat strings' depth, and is a piano with tacks.

