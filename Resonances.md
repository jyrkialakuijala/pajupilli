# Resonance bodies and their bridges

What a resonance body does in an instrument, how pajupilli builds each one, and what the bridge
between string and body decides. Read from the sources and the research notes on 2026-11-30.
Nothing was rendered or measured for this document. The formulas in section 3.3 are the
textbook ones for two strings on one bridge (Weinreich 1977), written from memory; the numbers
worked from them are computed, not heard.

## 1. What a body is for

A string alone moves almost no air. The body does four things, all through one door:

1. **It makes the sound.** The string moves the bridge, the bridge moves a plate, the plate
   moves air.
2. **It colours it.** A body answers some pitches readily and others hardly: its resonances
   are peaks, the gaps between them dips. Each overtone of a note meets its own.
3. **It sets how long a note lives.** What the body takes from the string is the sound and is
   also the string's loss. Loud and soon over, or quiet and long: the same exchange.
4. **It joins the strings.** Every string on a bridge feels what the others do to it: strings
   not played ring along, and strings near each other in pitch pull together.

The door is the bridge. How readily it moves under a force (its give, the admittance) decides
all four.

## 2. The bodies in pajupilli

| Instrument | The body | How it is built | Code |
|---|---|---|---|
| Grand, bright, upright | a ribbed spruce soundboard | 256 resonances and 96 broad ones above; each has its share at every key's bridge point; heard through patches of the board | `src/piano.h`, `tools/pianoboard.py` |
| Harpsichord, dulcimer | the grand's board, for now | each string on the bridge point of the piano key of its pitch | `src/harpsichord.cc`, `src/dulcimer.cc` |
| Electric grand | none | a heavy, lossy support that does not move; a pickup for each key | `src/electricgrand.cc` |
| Double bass, cello, viola, violin | top and back plates, sound post, the air inside, f-holes | each plate a 16 x 8 grid of masses, the air 16 cells; run as its modes | `src/bassbody.h`, `src/bodymodes.cc` |
| The same, above 1 kHz | the upper resonances | drawn, not computed: one every 80 to 95 Hz, all of Q about 35 | `src/bodybank.h` |
| Nylon and steel guitars | the box, top, back | the air with the top near 100 Hz, the top near 200, the back, the next air mode, some twenty more to 3 kHz; each a mass under the bridge | `src/guitar.h` |
| Jazz guitar (archtop) | carved top | six low resonances (three of them the neck's) and 15 from 500 Hz, Q 25 to 45 (x 0.8 when laminated) | `src/guitar.cc` |
| Electric guitars, basses | none to speak of | two resonances of the neck under the string's end: the dead spots | `src/guitar.h` |
| Harp | a tapered board over a box with five holes | resonances computed on a grid, joined to the box's air (153.5 and 172 Hz), broad ones above 2.4 kHz; each string at its own point | `src/harp.h`, `tools/harpboard.py` |
| Sitar, banjo, shamisen, koto, fiddle | gourd, skin or box | a list of resonances at the bridge, each with its own mass | `src/modal.h`, `src/modalinst.cc` |

Relatives, not strings: the tubes and boxes under bars (`Detuning.md`, section 6), a drum's
shell and air, the vocal tract.

**A yardstick for sharpness.** A resonance is as wide as its pitch divided by its Q. A semitone
is Q 17. Above that a resonance favours single notes; below, a region.

| Body | Its main resonances | Q |
|---|---|---|
| Cello | the air, the main wood resonance | 15 and 37 |
| Viola | the air at 225 Hz, the wood at 370 Hz | about 23 |
| Bowed upper resonances | from about 1 kHz | about 35 |
| Nylon guitar | its 23 from 455 Hz to 3.2 kHz | 30 to 55 |
| Archtop | its 15 from 500 Hz | 25 to 45 |
| Banjo head with its air | 290 Hz | about 3 |

**No two alike.** In a section each player's body is its own: its plates' stiffness varied by
up to 12 %, its air's by 8 %, its losses by 25 % (`Bass::vary`).

## 3. The bridge

### 3.1 How much it gives

The more the bridge gives, the louder and shorter the note.

- **Two directions.** Towards the plate the bridge gives readily; along it, little. So every
  string has a loud short part and a quiet long one: the two-stage decay. On the piano the
  sideways swing gets 0.4 of the bridge (`PJ_PIANO_SIDE`); on the guitar each body resonance
  has its own share of the swing along the top; a harp's board takes the swing across the
  strings' plane 10 to 15 dB less.
- **By register.** The piano's treble bridge gives 4.8 times more above 1 kHz at the top key
  (`PJ_PIANO_TOPBRIDGE`): most of a top string's life goes into it.
- **By what stands on it.** Each damped piano string loads the board: the 200 of them damp and
  raise every resonance. Without them the lowest resonances are so sharp that a key whose
  fundamental meets one loses it at once, "a wolf no grand has". Lifting the dampers takes the
  load away.
- **Not at all.** The electric grand's support does not move: it takes energy but passes
  nothing between strings.

### 3.2 Its own resonances

A bridge is a small body. The bowed instruments' has two resonances of its top on its legs:

| Instrument | The top's mass | Up and down | Rocking on the waist | The rocking's width |
|---|---|---|---|---|
| Double bass | 60 g | 1500 Hz | 440 Hz | about 200 Hz |
| Cello | 9 g | 2100 Hz | 1000 Hz | about 350 Hz |
| Viola | 1.5 g | 4000 Hz | 2100 Hz | about 740 Hz |
| Violin | 1.1 g | 4500 Hz | 2800 Hz | about 980 Hz |

- Up and down: Q about 7. Rocking: Q about 3 (the bass about 2).
- The rocking one is the **bridge hill**: a broad rise that passes the upper overtones to the
  body. It is wide on purpose: a violin's covers 2.3 to 3.3 kHz. A narrow one would ring like a
  note of its own.
- Behind the bridge: the tailpiece on its cord (250 g near 48 Hz on the bass, 14 g near 170 Hz
  on the violin, Q 12) and the strings' after-lengths, each a resonance too.
- The banjo's 2.2 g bridge on the head's stiffness makes its 500 to 800 Hz colour, with hills
  at 3 and 5 kHz.
- `PJ_BASS_BRIDGE=0` switches the bowed bridge's own motion off.

### 3.3 Its coupling bandwidth (the critical bandwidth)

**Yes, it matters.** It decides whether two strings tuned a little apart beat or sound as one.

Two strings on one bridge are not independent. Take a bridge that only absorbs. Let one string
alone lose its sound to it at the rate g (its amplitude falling as e^(-g t)). Tune two such
strings apart by d hertz. Then:

| Apart by | What is heard |
|---|---|
| less than g / pi | **one pitch, no beat.** Two decays: a fast one (both strings moving the bridge together) and a slow one (against each other, the bridge still): attack and aftersound |
| more than g / pi | **a beat,** slower than the tuning says: sqrt(d^2 - (g / pi)^2) a second |
| far more | the plain beat, d a second |

- **The bandwidth is g / pi hertz.** With T the time the bridge alone takes to bring one string
  down 60 dB: 2.2 / T hertz. A string the bridge would silence in 10 s locks to a neighbour
  within 0.22 Hz.
- **A bridge that gives more has a wider bandwidth.** The loud, short notes lock most easily.
- **A springy or heavy bridge** does the opposite: it pushes the two pitches apart. Real
  bridges are part one, part the other.
- The code says the same of the grand's top: a key's strings, "drawn by one bridge, pull
  together within its bandwidth (a few cents at C8: one tone, no beats)".

**What it means for the instruments here:**

- **The grand's unisons are locked.** `research/piano.md` gives the board's hold on a string at
  C5 as about 0.5 a second. That is a bandwidth of 0.16 Hz, half a cent (a quarter if the figure
  is an energy rate). The unisons there are 0.04 to 0.07 cents apart: four to fifteen times
  inside it. So the beat periods in `Detuning.md` are what the strings are tuned to, not what is
  heard. The same notes found it by ear: "with unisons this pure a note falls in one straight
  line".
- **The aftersound is set here.** Inside the bandwidth, how far apart the strings are decides
  how much goes to the slow decay. Exactly together and struck alike: almost none. Near the
  edge: the most. A unison spread near the bandwidth (about half a cent at C5, by the figure
  above) is the place to listen; `PJ_PIANO_MISTUNE` moves it, `PJ_PIANO_UNIDET` sets it exactly.
- **The electric grand's pairs beat freely.** Its support passes nothing between strings: no
  bandwidth at all. Its 0.4 to 2 cents are heard as tuned.
- **The harpsichord's two 8' rows** are at one pitch on one bridge point: fully locked, by the
  same rule. Their difference is in length, stiffness and plucking place only.
- **Sympathetic strings** answer by the same measure: fully when an overtone lies within the
  bandwidth, and falling off as the square of bandwidth over mistuning (the piano notes
  measured 15 to 25 dB down at 0.3 to 1 Hz off).
- **The wolf** is the other end: a body resonance so strong and sharp at the string's pitch
  that the bridge gives too much and the string cannot hold its motion. The cello's sits near
  E3 to F#3 (`research/cello.md`).
- **The same rule elsewhere:** organ pipes pull each other through the air at their mouths
  (`PJ_ORGAN_COUPLE`), synth voices through their board.

## 4. Three bandwidths, not to be confused

| Bandwidth | Of what | Size | Decides |
|---|---|---|---|
| The coupling bandwidth | two strings through a bridge | tenths of a hertz | beat or one tone; the aftersound |
| A resonance's own | one resonance of body or bridge | its pitch / Q: a few hertz to a kilohertz | one note favoured, or a region |
| The ear's critical band | hearing | about 100 Hz below 500 Hz, about a fifth of the pitch above | what can be heard apart |

The third one decides how exact a body must be.

- **Low down the ear hears every resonance by itself.** Below about 500 Hz a body has few
  resonances and they are further apart than the ear's band. These must be right, one by one:
  the air, the main wood resonance, what lies between the open strings. The grids and the
  measured fits are for these.
- **High up it hears the crowd.** At 2 kHz a violin body has a resonance about every 95 Hz, each
  about 57 Hz wide, and the ear's band holds three or four of them. Which one sits exactly
  where no longer matters; their density, their Q and their overall slope do. That is why the
  upper resonances may be drawn (`src/bodybank.h`) and why the piano's top 96 may be broad.
- **Except under vibrato.** A moving pitch rides each overtone over the peaks and dips, and the
  ear hears that as shimmer. So the crowd must be there as separate resonances, not as a smooth
  slope, though no single one needs to be in its true place.

## 5. What this shows

- **The grand's unison spread is a question about the bridge, not about beats.** Tuned as they
  are, the strings are one. Widening them towards the bandwidth should bring the aftersound up
  before any beat is heard.
- **The bandwidth changes over the keyboard** with the bridge's give: widest at the top, where
  the treble bridge gives 4.8 times more. A spread that is right in the middle is too tight for
  the top and may be too wide for the bass. The code's spread runs the other way: widest in the
  bass.
- **The harpsichord's and the dulcimer's boards are still the grand's,** but their bridges do
  not give as the grand's does (corrected 2026-12-02, `ResonanceBody.md` 6): neither takes the
  grand's halved way back into the strings or its treble bridge's rise, the harpsichord's
  strings have twice the share of the board, and the dulcimer, having no dampers, has a board
  that no string loads.
- **The upper resonance bank does not load the strings** (`src/bodybank.h`: "the bridge does
  not feel them"). It colours the sound but takes nothing, so it adds no coupling and no loss
  above 1 kHz.
- **A violin alone has no upper bank;** one in a section has. The viola has it always
  (`PJ_VIOLA_BANK`).
