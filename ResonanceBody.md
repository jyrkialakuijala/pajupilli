# The resonance body: who has one, what they ask of it, ideas for one abstraction

Which instruments in pajupilli have a resonance body, what each of them needs from it, and
ideas for building all of them from one description. The owner, 2026-12-02:

> let's abstract the resonance body of an instrument very carefully, first identify which
> instruments have a resonance body, then collect requirements they give to their resonance
> bodies and write into the ResonanceBody.md or similar there ideas

This document is the sorting (section 1), the requirements (section 2), what is missing today
(section 3), the ideas (section 4), what is to be decided (section 5), and, after the owner's
second word the same day, what the abstraction must leave room for (section 7):

> think carefully about the resonance bodies with future extension and possible non-linearities

Nothing is built.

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

1. **It is passive:** it only answers, and never gives more than it was given. (A string, a
   reed, a membrane that is struck are sounders, not bodies.) Every body in the program today
   is also linear and fixed while it sounds; section 7 says why that is the simplest case and
   not the rule.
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
| Harpsichord | its own two boards (2026-12-03): a thin spruce main board, unbarred under the 8' and 4' bridges, and the 16''s strip by the bentside behind the 8' hitch-pin rail | 244 strings, each on its own bridge (8', 4', 16') where its length puts it | 448 modes (main board 256 to 2.5 kHz + 64 broad, 16' strip 96 to 1.6 kHz + 32 broad, a string's share of the other board nought), 32 patches; `PJ_HPSI_GRANDBOARD=1` the grand's as before | `src/harpsichord.cc`, `tools/harpsichordboard.py` |
| Dulcimer | a trapezoidal box: a 6 mm spruce top, two bridges on braces into a birch-ply back, three chambers of air, two roses (2026-12-03) | 51 courses on two bridges | 352 modes (256 of top, back and air from 79 Hz to 3.6 kHz, 96 broad ones to 10 kHz), 31 patches and the roses | `src/dulcimer.cc`, `tools/dulcimerboard.py` |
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
| Kick, snare, toms, surdo | the air between two heads: one spring on the heads' swept volume, with a vent | both ways, into every mode of both heads | the room's pressure comes in | `src/membrane.h` |
| Melodic tom (roto-toms) | none: one head on a frame, the air riding on both faces (a mass on its m = 0 modes), its back face sounding against the front | no | no (on both faces the room's pressure nearly cancels) | `src/tom.cc` |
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
| M8 | The body is linear | all, today | met everywhere. What is not linear lives in the sounder or at the door (2.6). Whether it must stay so: section 7 |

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
| D9 | A gain of its own for a door | piano (long strings louder by their length), harpsichord (x 2 on the grand's board, `PJ_HPSI_GRANDBOARD`; x 1 on its own) | both, undone on the way back |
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
| ~~The harpsichord has no board of its own~~ (fixed 2026-12-03: `tools/harpsichordboard.py`, its main board and the 16''s own strip). Still: no lengths behind the bridges, no air in the case | `src/harpsichord.h`, `research/harpsichord.md` |
| (2026-12-03: the dulcimer has its own box now, research/chromatic_percussion.md 7.) With no dampers nothing loads its board: the bare board the piano's code calls "a wolf no grand has". Not listened to for this | `src/dulcimer.cc`, `src/piano.cc` |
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

- The sounders. What is not linear enters only in the four declared ways of 7.3.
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
- **The dulcimer's bare board** (its own box since 2026-12-03): whether wolf notes are heard on it. For the ear.
- **A bridge for the guitars and the piano** (4.4): wanted, or do their tables already carry
  it.
- **Noises through the body** (4.7): the piano's action, the pick.
- **Seats for guitars, harps and pianos** (4.8).
- **The air resonators:** inside this abstraction later, or a form of their own (4.10).
- **Passivity as the rule** (7.1), with an energy account in every body, in place of
  "linear, always".
- **The piano's reduced way back said as a small body** (7.3), before anything is hung on its
  doors.
- **Keeping the shapes in the tools' files** (F2): cheap now, and nothing can be put at a new
  place on a body without it.
- **The doors' immediate answer** (7.3, 7.4): whether the string and the body are to be solved
  together in the sample. It decides the engine's form more than anything else here.

## 6. Corrected in `Resonances.md`

- **The archtop's row** said "23 from 455 Hz to 3.2 kHz, Q 30 to 55". Those are the nylon
  guitar's upper resonances. The archtop has 15 from 500 Hz, Q 25 to 45 (x 0.8 when
  laminated), beside six low ones of which three are the neck's.
- **"Their bridges give as a piano's does"** (the harpsichord and the dulcimer) does not hold:
  neither takes the grand's halved way back or its treble bridge's rise, the harpsichord's
  strings have twice the share, and nothing loads the dulcimer's board.

## 7. Room for what is not fixed and not linear

Sections 2 and 4 describe the body as every one of them is today: linear, and fixed once made.
That is the simplest body, not the only one. This section is about what the abstraction must
not close off. Nothing here is built or measured; where something is from the literature it is
from memory and marked so.

### 7.1 The rule is passivity, not linearity

What makes a thing a body is that it gives back no more than it was given. A linear, fixed
body does that trivially. So does a skin that stiffens when it is stretched, a loose part that
rattles, a hole that hisses when the air goes through fast, a hand laid on a plate. They are
all still bodies. What a body never is: a source.

So the rule to build on is: **the body keeps an account of its energy, and the account never
rises without a push.** Linearity is then a property a body may have, which makes it cheap.

### 7.2 Where real bodies leave the simplest case

| What | Heard as | Which instruments | In the code today |
|---|---|---|---|
| **A thin skin or shell stretches** when it swings far: its tension rises with the swing | the pitch starts sharp and glides down; a hard stroke is brighter than a soft one made louder | drum heads; a banjo's head, a shamisen's skin; a steel pan; later an erhu's skin, a tabla, frame drums, a resonator guitar's cone | the drum heads have it (`src/membrane.h`: the tension rises with the stretch energy, "and every mode with it"); the pan's note has its octave fed by its fundamental (`src/modal.h`, quadratic coupling). The banjo's and shamisen's skins, as bodies, are linear |
| **Thick wood does it too, weakly** | hardly at all | soundboards, plates | none. From memory, measurements on piano soundboards put the part that is not linear some 30 to 50 dB under the rest at fortissimo (Ege, Boutillon and Rébillat, 2013): to be checked before it is leaned on |
| **Things that touch and part** | a buzz, a rattle, a sizzle; it comes in above a level and has its own colour | snare wires on a head; a sitar's and a shamisen's buzzing bridge; later a cajón's wires on its front plate, a kalimba's buzzers, the membranes on a balafon's gourds, a hurdy-gurdy's buzzing bridge; also every fault: a loose brace, a snare that buzzes when the bass plays | the wires (`src/snare.cc`: contact points with loss) and the buzzing bridges (`src/modal.h`: a one-sided spring, force as the 1.5th power of the pressing) exist, each written for its own instrument |
| **Parts held only by pressure** | nothing, until a loud note lifts one | a bridge's feet on the top, a sound post between the plates, a koto's movable bridges | all are fixed joints today |
| **Air that hisses at a hole:** the loss at a hole grows with the flow | the air resonance is held back at loud notes; a breath of noise | a kick drum's port; a guitar's soundhole and the f-holes at strong low notes; a goblet drum's mouth | none; the holes are linear |
| **Losses that depend on the level** (joints, glue, pads) | nothing clear | | none. Leave until something measured asks for it |
| **The body's standing load** changes its resonances | the same instrument a little different after retuning or on a damp day | the strings' pull on a board (the harp has it written in, the piano leaves it out); a banjo head's tension; a drum's tuning for the piece | fixed numbers |
| **Things that move, with no non-linearity at all** | | a hand or an arm on the body, a lid, a mute, a pedal, a fan, a movable bridge, the floor or a podium under an endpin | the piano's dampers, the bowed mute, the vibraphone's fan, the timpani's pedal, each its own way (2.5, 1.4) |

Two things follow. The loud, characteristic cases are the ones that touch and part, and the
thin skins. And most of what a body will be asked for later is not non-linear at all: it is
a number of the body that moves while it sounds.

### 7.3 Four declared ways in

The linear core stays what it is: resonances, each stepped exactly. Anything else enters in
one of four ways, and says which. A body with none of them costs what it costs today.

| Way | What it is | Examples | What the engine must offer for it |
|---|---|---|---|
| **W1. At a door** | an element between a door and the ground, between two doors, or between a door and a sounder: a one-sided contact with loss, a spring that stiffens, a rub | rattles, buzzers, wires on a plate, a buzzing bridge, feet that can lift | the door's place and speed readable inside the sample; a push on it inside the same sample; and **the doors' immediate answer**: a small table saying how far door i moves in this sample for a push at door j, so that a stiff contact can be solved inside the sample and not one sample late |
| **W2. On the whole body, or a named part of it** | one number that moves many resonances together | the stretch (pitch and brightness with level), a loss that grows with level; and the plain moving ones: pedal, hand, fan, damp air, a seat's own build | resonances whose pitch and loss can be moved by a common factor cheaply, each block, and for the stretch each sample; groups (the skin's resonances apart from the box's) |
| **W3. Between named resonances** | a short list: these two feed that one | the pan's octave; anything gong-like | read a few resonances' states and push others; a list, not a full table |
| **W4. At an air way out** | a hole whose loss grows with its flow | ports and sound holes | the hole as a door: its flow readable, a force back on it |

- **Each such element says what energy it holds.** Then the whole body's account (7.1) can be
  summed and tested: struck once and left alone, it must only fall.
- **What must not happen:** a non-linearity written into the engine's step where no account
  sees it.
- **The piano's "less back than in"** (B6) is the one thing in today's bodies outside this
  rule: a door that gives the strings half of what a passive bridge would. Its comment says
  what it stands for: "a stiffer, heavier bridge and board, the strings handing their energy
  over more slowly and singing longer". Said that way it is a small body under the strings
  (4.4), which is passive. It should be said that way before anything non-linear is hung on
  a piano's door.

### 7.4 Stepping it

- **The core:** each resonance turned exactly once a sample, as now. That is right whatever
  pushes it.
- **Soft things** (the stretch, a hole's loss, a moving number): the push or the factor taken
  from the last sample. This is what the drum heads do. It is safe because the thing changes
  slowly against a sample.
- **Stiff things** (contacts): one sample late is where they fail: a stiff spring with a
  sample's delay rings by itself or bursts. Three known ways, in rising order of work:
  running the body twice a sample while a contact is closed; solving the few closed contacts
  inside the sample with the doors' immediate answer (a small iteration over as many unknowns
  as there are closed contacts); or a scheme that carries the contact's energy as a variable
  of its own and needs one small solve a step, proved not to gain energy (from memory: the
  work of Bilbao, Ducceschi and others from about 2019 on energy-stable schemes for
  collisions; to be read before building).
- **A gift to the linear case:** the string, the door and the body are joined with one
  sample's delay today (R7), which is what makes the piano's rear lengths unsteady from a
  share of 0.07. The doors' immediate answer is exactly what would let the string's end and
  the body be solved together in the sample. So the table asked for by W1 would pay even if
  no contact were ever built.

### 7.5 What to leave room for

Each is cheap to allow for now and dear to add later.

| # | Leave room for | Why | Today |
|---|---|---|---|
| F1 | **The description is data with optional tables.** A body with no element of 7.3 has none of their cost | most bodies will stay plain | |
| F2 | **Doors anywhere: keep the shapes, not only the rows.** The tools know each resonance's shape over the whole surface; the program keeps only its values at the doors that were built. Kept on a coarse grid in the file, a row can be made later for any point | a bridge that moves (the koto's), a knock at any place, a hand lying somewhere, a pickup or a contact microphone, a string added | the piano keeps a row a key and its patches; the grid stays in the tool |
| F3 | **Doors of two kinds:** a force at a point, and a pressure over an area | holes, a skin's face, and the room's own sound coming in | force only, in the bodies of 1.2 |
| F4 | **A way out is a way in.** By reciprocity the rows that radiate are the rows by which sound in the room drives the body | an unplayed piano with its pedal down humming when the band plays; a guitar's strings ringing along; a snare buzzing at the bass's note; a hollow guitar howling at its amplifier | the kick, the toms and the winds take the room's pressure; no string instrument's body does |
| F5 | **Bodies on bodies, to any depth** (4.4): string, bridge, top, instrument, floor or podium, room; each joint either solved together or one sample apart, and saying which | the floor under an endpin or under a piano's legs is a body with doors | the stage floor is a one-way colouring |
| F6 | **The body's numbers as inputs:** a few slow ones (the wood's stiffness, the air's, the losses, the load) that can be set for a seat, for a piece, for a block or for a sample | 7.2's last three rows, and the seats of 4.8, are one mechanism | fixed at making, except the piano's dampers |
| F7 | **Any sample rate from one description:** the turning made from pitch and loss when the body is made; resonances above half the rate left out | 96 kHz renders; strings that run faster than their body | each body its own; the fiddle's strings have 48000 written in |
| F8 | **Detail by need:** fewer resonances for a seat far back in a section or low in the mix; parts that sleep by themselves | 24 string players are 24 bodies | whole instruments sleep; nothing is thinned |
| F9 | **Where each number came from,** in the data: computed, measured, drawn, by hand | so that a tool can list what is guessed (section 3 was collected by reading comments) | in comments only |
| F10 | **A pattern for each way out,** not only "all round" and three directions | a lid, a cello's top at 2 kHz | three directions at most |
| F11 | **A body made from a measurement:** a bridge's give or a tap, fitted into the same description | the bodies marked "no measurement" (section 3) | fits are each tool's own |
| F12 | **Tests that hold for any body:** door i to door j answers as j to i; the energy account only falls; the meter of 4.9; and, when a body is moved to the new form, the old and the new sounding the same | this is how a moved body is known to be the same body | none are common |
| F13 | **State apart from tables.** What is shared by seats alike is the fixed tables; what an element of 7.3 remembers (is this contact closed, how stretched is the skin) is each instrument's own | sections; sleeping and waking must include the elements | the bowed bodies share their modes already |

### 7.6 If one were built, which first

By how much it would be heard. A judgement, not a measurement:

1. **A contact at a door** (W1), with the doors' immediate answer. It gives the buzzers and
   wires that some instruments are known by, it is the most demanding of the four on the
   engine, and its table mends the delay of R7.
2. **The room's sound in at the ways out** (F4). Linear, and with a contact it gives the
   snare that buzzes with the bass: two small things making a familiar one.
3. **A skin's stretch as a body's number** (W2), for the banjo and the shamisen, taken from
   the drum heads' way.
4. **A hole's loss with its flow** (W4), for the kick's port.
5. **The wood's own non-linearity:** last, and only if a measurement asks for it.
