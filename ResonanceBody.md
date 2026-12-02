# The resonance body: who has one, what they ask of it, ideas for one abstraction

Which instruments in pajupilli have a resonance body, what each of them needs from it, and
ideas for building all of them from one description. The owner, 2026-12-02:

> let's abstract the resonance body of an instrument very carefully, first identify which
> instruments have a resonance body, then collect requirements they give to their resonance
> bodies and write into the ResonanceBody.md or similar there ideas

This document is the sorting (section 1), the requirements (section 2), what is missing today
(section 3), the ideas (section 4) and what is to be decided (section 5). Nothing is built.

- **Read for it,** on 2026-12-02: every source that holds a body or something like one:
  `src/piano.h`, `src/piano.cc`, `src/pianoinst.cc`, `src/harpsichord.cc`, `src/dulcimer.cc`,
  `src/electricgrand.cc`, `src/harp.h`, `src/harp.cc`, `src/bass.h`, `src/bass.cc`,
  `src/bassbody.h`, `src/bassbody.cc`, `src/bodymodes.h`, `src/bodybank.h`, `src/guitar.h`,
  `src/guitar.cc`, `src/modal.h`, `src/modal.cc`, `src/modalinst.cc`, `src/bars.cc`,
  `src/echoes.cc`, `src/membrane.h`, the drums, the small percussion, the reed instruments'
  cases, `src/organbox.h`, `src/bassspeaker.h`, `src/room.h`, and the tools that make the
  boards (`tools/pianoboard.py`, `tools/harpboard.py`, `tools/bassbody.py`). `src/cymbal.cc`
  was not read.
- **Nothing was rendered, measured or listened to.** Every figure is read from the code and is
  its default. Counts marked *computed* are worked from the code's loops, not from a run.
- **`Resonances.md`** says what a body does and what the bridge decides. This document does
  not repeat it. Two statements there were found wrong and are corrected there (section 6).

## 0. The idea on one page

A resonance body is the passive part of an instrument: it makes no sound by itself. Something
else pushes it, it rings in its own resonances, the air carries that away, and the push it
gives back shapes what pushed it.

    sounders        the bridge             the body              the air
    (strings) --->  a small body   --->    doors in  --->  its   ---> ways out --->  microphones,
       ^            of its own             (points,       modes       (plates,       the room
       |                                    directions)               holes)
       +------------- the door's own motion, back to every sounder on it ------------+

Four words carry all of it:

| Word | What it is | Today, for example |
|---|---|---|
| **Modes** | the body's resonances: each a pitch and a loss | 352 in a grand, about 200 in a violin, 3 in a kalimba |
| **Doors** | where and in which direction a sounder pushes, and feels the body move | 88 bridge points in a piano, 2 feet under a violin's bridge, 1 in a guitar |
| **Ways out** | what of the modes' motion is heard, and from where | 55 patches of a piano's board, a violin's six directional parts |
| **Loads** | what else hangs on a door or lies on the body and changes it | the piano's damped strings, a mute on a bridge |

Every body in the program is these four, written each time from the beginning in its own
form. The differences between them are real, and section 2 collects them one by one.

## 1. Which instruments have a body

### 1.1 The tests

A thing is a resonance body here when all three hold:

1. **It is passive and linear:** it only answers. (A string, a reed, a membrane that is struck
   are sounders, not bodies.)
2. **Another sounder drives it** through a point or a few points.
3. **It radiates the sound, or acts back on its sounder, or both.**

Things that pass only some of the tests are sorted in 1.3 to 1.5, because the abstraction has
to say plainly what it leaves out.

### 1.2 A body in the full sense

Strings on a board or a box: all three tests, and both radiating and acting back.

| Instruments | The body | Sounders on it | Built as | Code |
|---|---|---|---|---|
| Grand, bright piano | a ribbed spruce soundboard | about 240 strings on 88 bridge points | 352 modes (256 of the plate from 80 Hz to 2.3 kHz, 96 broad ones to 10 kHz), 48 to 55 radiating patches | `src/piano.h`, `tools/pianoboard.py`, `tools/brightboard.py` |
| Upright, honky-tonk | a rectangular board, 1.42 x 0.95 m | the same | the same form, 35 patches; the honky-tonk adds the case's air as three delays after the microphones | `tools/uprightboard.py`, `src/pianoinst.cc` |
| Harpsichord | the grand's board, borrowed | 244 strings, each on the piano key's point of its pitch | the grand's, the strings' share doubled | `src/harpsichord.cc` |
| Dulcimer | the grand's board, borrowed | 88 courses | the grand's, with no string loading it | `src/dulcimer.cc` |
| Harp | a tapered board over a box with five holes | 47 strings on 47 points of the string bar | 126 modes (44 of board and air under 2.4 kHz, 82 broad to 10 kHz), 58 patches and 5 holes | `src/harp.h`, `tools/harpboard.py` |
| Violin, viola, cello, contrabass; the plucked double bass; the string sections | top, back, sound post, the air, f-holes | 4 strings through a bridge with two feet | two grids of 16 x 8 masses and 16 air cells, run as about 200 modes; above 1 kHz a drawn bank of about 100 more | `src/bassbody.h`, `src/bodymodes.h`, `src/bodybank.h`, `tools/bassbody.py` |
| Nylon, steel, jazz guitar | box, top, back; the archtop's carved top and neck | 6 strings on one point | 28, about 48 (*computed*) and 21 modes: 5 or 6 by hand, the rest drawn | `src/guitar.h`, `src/guitar.cc` |
| Sitar, banjo, shamisen, koto | gourd, skin with its air, box | strings and sympathetic strings on one point | 8, 14, 12, 10 modes by hand | `src/modal.h`, `src/modalinst.cc` |
| Fiddle | a box | 4 strings | 9 modes; the strings only push it and do not feel it | `src/modalinst.cc` |
| Kalimba | a box with a hole | the tines' roots | 3 modes | `src/modalinst.cc` |
| Steel pan | the skirt | the notes' edges | 3 modes | `src/modalinst.cc` |
| The guitar's noises (fret noise) | a guitar body | a scraped string | 6 modes | `src/sfx.cc` |

### 1.3 A body that only loads, or only knocks

One of "radiates" and "acts back" is missing. These are the same kind of thing with a door
closed, and belong under the same abstraction.

| Instruments | What | Acts back | Radiates | Code |
|---|---|---|---|---|
| Electric guitars (clean, muted, overdriven, distortion, harmonics) | two resonances of the neck under the string's end: the dead spots | yes | no | `src/guitar.cc` |
| Electric basses (finger, pick, slap, fretless) | the same, at 147 and 290 Hz | yes | no | `src/bassspec.cc` |
| Electric grand | a support that does not move: a resistance with a corner at 150 Hz | it takes energy; passes nothing between strings | no: a pickup reads the force | `src/electricgrand.cc` |
| Clavinet | the frame's knock: 5 resonances, 180 to 1150 Hz | it shakes every string's end alike, one way | no | `src/clavi.cc` |
| Tine piano (electric-piano-1) | each key's tone bar: one resonance, 15 x the tine's mass | no | through the tine | `src/tinepiano.cc` |
| Celesta, tubular bells, music box | the case's knock: up to 4 resonances struck by the mallet's force | no | yes | `src/bars.cc` |
| Timbale | the steel shell: 4 resonances struck through the rim | no | yes | `src/handdrum.cc` |
| Snare (cross-stick) | stick and hoop: 8 resonances | no | yes | `src/snare.cc` |
| Tambourine, riqq | the frame: 3 resonances beside the head's | no | yes | `src/shaker.cc` |
| Guiro, vibraslap, maracas, cabasa | gourd, box, shell: 2 to 6 broad resonances | no | yes | `src/scrapers.cc`, `src/shaker.cc` |
| The band's taps on their instruments | a box: 9 resonances, each person's 3 % its own | no | yes | `src/bandlife.cc` |

### 1.4 Air beside one sounder

A tube, a box or a cavity tuned to a sounder. Passive and linear, but driven by a flow of air
over an area, not by a force at a point, and several change while they sound. Relatives:
section 4.9 says what they would need.

| Instruments | The air | Coupled | Changes while sounding | Code |
|---|---|---|---|---|
| Marimba, xylophone | a closed tube under each bar: one resonance | both ways; its strength solved so the bar rings as long as wanted | no | `src/bars.cc` |
| Celesta | a box under each bar | both ways | no | `src/bars.cc` |
| Vibraphone | a tube under each bar, 5 cents under it | both ways | yes: the fan's discs change the coupling every block | `src/modalinst.cc` |
| Tuning-fork keyboard (fx-echoes) | each fork's box: one band-pass, Q 25 | one way | no | `src/echoes.cc` |
| Kick, snare, toms, surdo, melodic tom | the air between two heads: one spring on the heads' swept volume, with a vent | both ways, into every mode of both heads | the room's pressure comes in | `src/membrane.h` |
| Conga | the shell as a pipe: up to 4 quarter-wave resonances; a second source at the foot | both ways | no | `src/handdrum.cc` |
| Darbuka | the goblet: one Helmholtz resonance | both ways | no | `src/handdrum.cc` |
| Timpani | the kettle's air, not a part of its own: written into each resonance of the head | (inside the head) | the pedal retunes all of it | `src/timpani.cc` |
| Harmonica | the cupped hands: a cavity with an opening | both ways, inside the reeds' loop | yes: the hands open and close | `src/harmonica.cc` |
| Hand clap, hi-hat | cupped palms; the air between the plates | | yes | `src/clap.h`, `src/hihat.cc` |

### 1.5 No body

| Instruments | Why not |
|---|---|
| Flutes, reeds, brass, bagpipe, shehnai, whistles, ocarina | the air column is the sounder. No wall, bell or body vibration is modelled; three small "key and wall" tick resonances only (`src/tube.h`) |
| Church organ | the pipes are sounders; the swell box and the case are rooms (delay networks, `src/organbox.h`) |
| Accordion, bandoneon, reed organ | the cassotto, the grille and the case are fixed filters the reeds do not feel |
| Tonewheel organs | electric; the rotary cabinet is a small room |
| Choir, lead singers, voice pads | the vocal tract is the sounder (a line of 44 sections); six "head" resonators after it are fixed filters |
| FM piano, synth leads, pads, basses, strings, brass | electric |
| Psaltery and aeolian harp (fx-atmosphere, fx-soundtrack) | strings read by a pickup or by the bridge's force; no body of modes found |
| Glockenspiel, tubular bells, bells, triangle, cowbell, agogo, wood blocks, claves, cymbals, taiko | the sounder radiates by itself. A cavity, where there is one (cowbell's mouth, a block's slot), is among the sounder's own partials |
| Loudspeakers (bass and guitar cabinets) | driven by a voltage, electric on the way back, and not linear (the motor and the suspension): a thing of its own (`src/bassspeaker.h`) |

## 2. The requirements, collected

Each requirement with who asks for it and how it is met today. The bodies of 1.2 unless said.

### 2.1 What it is made of

| # | Requirement | Who asks | Today |
|---|---|---|---|
| M1 | From 3 to a few hundred resonances, each a pitch and a loss | all | piano 352, bowed about 200 + 100, harp 126, steel guitar about 48, nylon 28, archtop 21, banjo 14, shamisen 12, koto 10, fiddle 9, sitar 8, kalimba and steel pan 3 |
| M2 | Two regions made differently: low down each resonance true and in its place; high up a crowd whose density, sharpness and slope are right and whose single places are not | every large body (`Resonances.md` 4: the ear hears single resonances below about 500 Hz and the crowd above) | piano 256 computed + 96 broad; harp 44 + 82; bowed: the grid, then a drawn bank from 0.9 or 1.1 kHz; guitars 5 or 6 by hand + 15 to 43 drawn |
| M3 | The crowd must still be single resonances, not a smooth slope | a moving pitch (vibrato) rides each overtone over the peaks and dips | met everywhere |
| M4 | The loss said in the maker's own measure | | three notations for one thing: a loss factor (piano, harp), Q (guitars, bank), the time to fall 60 dB (modal) |
| M5 | Losses of several kinds that do not fall on all resonances alike: the wood's (growing with pitch), the air's, the plugs', radiation | bowed; piano and harp (wood 0.02 + computed radiation, widened above 250 Hz) | bowed: four kinds, so its resonances are complex numbers found by an eigen-solve at start-up |
| M6 | Wood and air together: the box's air through its holes is among the resonances, and the holes are ways out | bowed (the air, the f-holes), harp (five holes), guitars (the air with the top near 100 Hz), banjo (the head with its air) | computed for bowed and harp; by hand for guitars and banjo |
| M7 | The strings' standing pull as part of the body | harp (written into the board as springs) | the piano leaves it out |
| M8 | The body is linear, always | all | met. What is not linear lives in the sounder or at the door (2.6) |

### 2.2 The door in

| # | Requirement | Who asks | Today |
|---|---|---|---|
| D1 | Any number of doors, each with its own share of every resonance | | 1 (guitars, modal), 2 (the feet), 47 (harp), 88 (piano), 244 (harpsichord) |
| D2 | Several sounders on one door | a piano key's 2 or 3 strings; a guitar's 6; a sitar's 13 sympathetic strings | met |
| D3 | A string's second direction through the same door, taken less readily | all strings (the two-stage decay) | four ways: one share for the whole board (piano 0.4, modal), a share for each resonance (guitar), a second shape for each door (harp), the bridge's own rocking (bowed) |
| D4 | The string's angle to the board | harp (35 degrees) | harp only |
| D5 | A third push: along the string | piano (0.15 of a normal force, rising with pitch), harp (the tension's rise, not linear) | piano, harp |
| D6 | The bridge as a small body between string and body: a mass, two resonances of its own (up and down, rocking: the hill), a lever to two feet, a moment from each string's notch | bowed | bowed in full; banjo and fiddle write the bridge into the body's list; the piano has a rise of the treble bridge's give (x 4.8 at the top key); guitars have none |
| D7 | Other things on a door that are neither sounder nor body: the strings' lengths behind the bridge, the tailpiece on its cord, the floor under an endpin | piano (3 partials a string), bowed | piano, bowed |
| D8 | A door at the string's other end | koto (signs alternating by resonance) | koto |
| D9 | A gain of its own for a door | piano (long strings louder by their length), harpsichord (x 2) | both, undone on the way back |
| D10 | Pushes that are not from sounders: a knock on the rim, on a key's point, on the bridge's foot; with a shape and a delay | piano (8 at once), bowed (the thump), shamisen (the plectrum on the skin), tests | each its own |

### 2.3 The way back

| # | Requirement | Who asks | Today |
|---|---|---|---|
| B1 | The door's own motion returned to every sounder on it, every sample | all of 1.2 but the fiddle | met, one sample late everywhere |
| B2 | Through that, sounders hear each other: strings not played ring along, unisons lock, a wolf, dead spots | piano, harpsichord, harp ("the halo"), sitar, bowed, electric guitars | met |
| B3 | A sleeping sounder is woken by its door moving | all | met |
| B4 | Parts that colour and take nothing: they are heard and the strings do not feel them | bowed (the upper bank, the floor); the fiddle's whole body | by construction |
| B5 | Parts that take and are not heard | electric guitars' and basses' necks; two of the archtop's three neck resonances | a resonance with no way out |
| B6 | Less back than in | piano (the door's motion into the strings x 0.5, x 0.25 from C3 down) | piano only: not what a passive body does. To decide (5) |
| B7 | No body at all: a support that only takes | electric grand | a resistance with a corner frequency |
| B8 | One shaking for every sounder alike, one way | clavinet's frame | its own |

### 2.4 The way out

| # | Requirement | Who asks | Today |
|---|---|---|---|
| O1 | The sum of the resonances, each in its share, and a second sum for left against right | guitars, modal | two rows of shares |
| O2 | Directional parts: what is heard alike all round, the flow through the holes, the two sides' difference, three directions with the instrument's own axes (standing, or under the chin) | bowed | 10 rows of shares a resonance |
| O3 | Patches: the board in pieces, each with a place, its sound arriving at each microphone after its own distance | piano (35 to 55), harp (58 and 5 holes) | a ring of 512 samples a patch |
| O4 | Microphones with a place, a direction and a pattern; a pair, or an array of 32 | piano, harp | piano, harp |
| O5 | A source in a wall (the piano's board) or in free air (the harp's) | | each its own factor |
| O6 | A near and a far hearing, and a mix of them | piano (close, hall), bowed (far, hole, pickup) | each its own |
| O7 | Pieces of the body handed to the room as sources of their own | piano (8 regions), vibraphone (each bar) | each its own |
| O8 | A pickup that rides the body; the body's sound mixed under an amplifier | archtop | archtop |
| O9 | The motion at a door heard directly | bowed (the foot, as a close microphone and a pickup) | bowed |
| O10 | No steady push: radiation follows acceleration | all | met |
| O11 | The room's own form: one sound at 1 m, with a side, three directional parts with axes, or parts with places (`src/room.h`) | every body ends here | each body maps itself |

### 2.5 What changes while it plays

| # | Requirement | Who asks | Today |
|---|---|---|---|
| C1 | Loads that come and go: every damped string damps and raises the board's resonances by what it moves at its point; a lifted damper takes its load away | piano, harpsichord (the jack's cloth) | all resonances retuned and redamped when a damper has moved |
| C2 | A mass put on the bridge | bowed (the mute) | bowed |
| C3 | Otherwise nothing: the body is fixed once made | all | met. No hand or arm on a body, no lid, no weather anywhere |
| C4 | Made again for a seat, kept, and shared by those alike | bowed sections | bowed only |

### 2.6 What is not the body's, at its door

| # | What | Where |
|---|---|---|
| X1 | A buzzing bridge: a string touching a curved surface on one side | sitar (jawari), shamisen (sawari): in the string |
| X2 | The tension's rise | harp, piano: in the string |
| X3 | Noises that go round the body today: the piano action's knock (resonators added at the output), the guitar's pick click (noise added at the output) | to decide (5) |

### 2.7 How the numbers are made

| # | Requirement | Who asks | Today |
|---|---|---|---|
| N1 | From the shape and the wood, by a tool, into a file | piano (a plate on a 2.5 cm grid, 17 ribs, two bridges), harp (a 1 cm grid, the box's air) | `tools/pianoboard.py`, `tools/brightboard.py`, `tools/uprightboard.py`, `tools/harpboard.py` |
| N2 | From a grid at start-up, kept for the next time | bowed | `src/bodymodes.cc`, the grids fitted by `tools/bassbody.py` |
| N3 | By hand, from the literature | guitars' low resonances, every modal body | tables in the code |
| N4 | Drawn from a seed: the crowd's places, shares and signs | piano (88), harp (47), bowed bank (7), guitars (1905, 1833, 175) | each its own draw |
| N5 | Fitted to what was measured: a few named resonances, a mean give at the bridge, how fast a string dies | harp (153.5 and 172 Hz), steel guitar, archtop, viola, violin | each its own |
| N6 | A family: the same kind of body in sizes | violin to bass; grand, bright, upright | each member its own data; no rule from one to the next |
| N7 | A seat's own instrument: plates +-12 %, air +-8 %, losses +-25 %, bridge mass +-8 %, its own crowd | string sections | bowed only. Pianos, harps, guitars: every one the same |

### 2.8 Running it

| # | Requirement | Today |
|---|---|---|
| R1 | Many doors times many resonances, each sample | piano: 88 keys x 352 x 2 when awake, about 62 000 multiply-adds, and 19 000 for the patches (*computed*); harp about 32 000; harpsichord up to 244 doors |
| R2 | Sixteen resonances at a time | bowed (16), piano (keys 4 at a time); harp and guitars one at a time; modal always runs 24, used or not |
| R3 | Sleep when quiet, wake at a push | every instrument as a whole; no body sleeps part by part |
| R4 | Fewer resonances for a string that only rings along | harpsichord (to 5 kHz) |
| R5 | Resonances that add nothing are left out when the body is made | bowed (under -70 dB) |
| R6 | The body at the plain rate while its strings run faster | viola (strings twice a sample) |
| R7 | The loop of string, door and body stays steady with one sample's delay | a known edge: the piano's rear lengths are unsteady from a share of 0.07 |
| R8 | Every part can be switched off, and its size scaled, to hear what it does | most have a knob for loss, for coupling, for output; not all |

## 3. What is missing today

Said in the code's own comments or in the research notes. An abstraction is worth having if it
makes these cheap.

| What | Where it is said |
|---|---|
| The harpsichord has no board of its own: "the largest known fault". Its 16' row has none either; no lengths behind the bridge, no air in the case | `src/harpsichord.h`, `research/harpsichord.md` |
| The dulcimer's board is "still the grand's", and with no dampers nothing loads it: it is the bare board the piano's code calls "a wolf no grand has". Not listened to for this | `src/dulcimer.cc`, `src/piano.cc` |
| The piano has no lid, no air under it, no frame; the strings' standing pull is left out | `research/piano.md` |
| The harp's three lowest resonances (61.5, 84.5, 124.5 Hz) are left out; nothing was measured above 2.4 kHz | `tools/harpboard.py` |
| A violin alone has no upper bank; a cello or bass in a section has none | `src/bass.cc` |
| The bowed grid has too few masses above about 1 kHz; the bank is "a stand-in, not physics" | `src/bodybank.h` |
| The steel guitar: "above 3.6 kHz nothing is measured" | `src/guitar.cc` |
| Sitar and koto bodies: "no measurement" | `src/modalinst.cc` |
| The fiddle's strings do not feel its body | `src/modalinst.cc` |
| Only bowed instruments differ by seat | |
| The open question: "How many body modes are needed before it stops sounding like a filter?" | `research/double_bass.md` |

## 4. Ideas

### 4.1 One description, four tables

A body, however it was made, is the same data:

    modes     for each: pitch, loss
    doors     for each door and direction: a row, the door's share of each mode
    outs      for each way out: a row, each mode's share; and what kind it is
              (all round, side, a direction, a patch at a place, a door's own motion)
    loads     for each: which door, and what hangs there

The piano's `phi` and patch volumes, the harp's two shapes, the bowed body's feet and ten
outputs, the guitar's `mass`, `rad`, `side`, `along` and the modal `setBody` are all this, each
in its own notation. A resonance's mass is the same thing as its share at a door (a share is
one over the root of the mass), so the two notations of 2.1 are one.

### 4.2 One way to run it

The bowed body's run form is the most general the program has: each resonance one complex
number a sample, any number of doors and ways out, sixteen at a time. A plain resonance with a
pitch and a Q is a special case of it. Idea: that engine, freed from the bowed body's two
feet and ten outputs, runs every body. The guitar's 28 and the kalimba's 3 would cost almost
nothing in it; the piano's 352 would get sixteen abreast where it has four.

To check before believing it: whether one sample's delay between door and string (R7) behaves
the same in the common form as in each body's own step, which differ today (an exact 2 x 2
step in guitars and modal; a turning pair in the piano and harp; complex poles in bowed).

### 4.3 The door carries its direction

A door is a point and a direction. A string's second direction is a second door at the same
point, with its own row. The four ways of D3 become one: a row that is a share of the first
(piano), a row of its own (harp), a row made from each resonance's `along` (guitar). A string
at an angle (D4) is two doors and a sine and cosine.

Reciprocity by rule: what a door hears back is its own row again. Where less is wanted back
than in (B6), it is a number on the door, written down as a departure.

### 4.4 A bridge is a small body

The bowed bridge (a mass, two resonances, a lever to two feet) is a body with doors on both
sides: strings on top, the big body under its feet. The same holds for a tailpiece on its
cord, a tone bar, the lengths behind a bridge. So one more idea: a body can stand on a door
of another body. Then:

- the guitar and the piano can have a bridge of their own without new machinery;
- the banjo's and the fiddle's bridge, now hidden in the body's list, can be said as what
  they are;
- a mute is a load on the bridge's top door.

### 4.5 Two regions from one rule

M2 and M3 are the same in every large body. Idea: the crowd is described, not listed: from
which pitch, how many to the kilohertz, how sharp, how its share falls, which seed. One
function draws it for any body. Two things to decide with it (5): whether the crowd loads the
strings (the piano's does, the bowed bank does not), and whether a single violin should have
one.

### 4.6 Loads as their own things

Two ways are in the program: the piano changes the body's resonances when a damper moves
(right when 200 loads change rarely); the bowed bridge runs beside the body as its own small
system (right when one thing moves often). Both fit the description: a load names its door
and says whether it is folded into the modes or run beside them.

### 4.7 The knock door

Every body can be knocked: a rim, a key bed, a top under a landing hand. Idea: each body
names a few doors for that, with their rows, so that the piano action's knock, the pick's
click and the band's taps on their instruments can go through the body that is hit, in
place of filters at the output (X3).

### 4.8 A seat's own instrument, for every family

N7 as one function of the description: scale the wood's stiffness, the air's, the losses,
redraw the crowd, by a seed. Then two guitars in a piece, two pianos, a harp in each of two
orchestras are not the same instrument twice.

### 4.9 A meter at every door

Any body in this form can answer one question without sounding: how readily does this door
move at this pitch (`Resonances.md` 3.1). From that, for every instrument alike:

- where a wolf or a dead spot will be;
- the coupling bandwidth of 3.3 there: whether two strings on that door will lock or beat;
- how long a string of a given pitch will live on that door;
- a check for the tests, the same for all bodies.

Today each of these is found by ear or by a tool of the one instrument.

### 4.10 The relatives: air beside a sounder

The tubes, boxes and cavities of 1.4 are one or a few resonances, so they could run in the
same engine. What they need beyond a body:

- a door for a flow over an area, not a force at a point (a head's swept volume, a bar's
  face);
- a coupling that can change every block (the vibraphone's fan, the harmonica's hands);
- a second place to sound from, with a delay (the conga's foot);
- the coupling solved for a wanted ring time (the bars), and the sounder's tuning set so
  that the pair lands on the note (the conga).

Idea: first the bodies of 1.2 and 1.3; the air as a second, small form afterwards, sharing
the engine. The drum's air between two heads may be better left where it is: it is one
spring, not a set of resonances.

### 4.11 What stays outside, on purpose

- The sounders, and anything not linear (the buzzing bridges, the tension's rise).
- Rooms: the organ's swell box and case, the rotary cabinet, the hall.
- Loudspeakers.
- The vocal tract and the wind instruments' air columns.
- Fixed filters that nothing feels (the accordion's cassotto, the harmonium's case).

## 5. To decide

- **Less back than in** (B6): the piano gives the strings half of the board's motion, a
  quarter in the bass. Keep it as a number on the door, or look for what it stands in for.
- **Does the crowd load the strings?** In the piano yes, in the bowed bank no (4.5).
- **One engine** (4.2), or each body keeps its own step and only the description is shared.
- **Where the abstraction is tried first.** A new body tests it better than a moved one: the
  harpsichord's own board and the dulcimer's are the two largest gaps of section 3. The
  guitars are the smallest full body to move (one door, 21 to 48 resonances).
- **The dulcimer's bare board:** whether wolf notes are heard on it today. For the ear.
- **A bridge for the guitars and the piano** (4.4): wanted, or do their tables already carry
  it.
- **Noises through the body** (4.7): the piano's action, the pick.
- **Seats for guitars, harps and pianos** (4.8).
- **The air resonators:** inside this abstraction later, or a form of their own (4.10).

## 6. Corrected in `Resonances.md`

- **The archtop's row** said "23 from 455 Hz to 3.2 kHz, Q 30 to 55". Those are the nylon
  guitar's upper resonances. The archtop has 15 from 500 Hz, Q 25 to 45 (x 0.8 when
  laminated), beside six low ones of which three are the neck's.
- **"Their bridges give as a piano's does"** (the harpsichord and the dulcimer) does not hold:
  neither takes the grand's halved way back or its treble bridge's rise, the harpsichord's
  strings have twice the share, and nothing loads the dulcimer's board.
