# The vibrato wheel: requirements and a design

One subsystem for everything that wavers by a player's or a circuit's hand, built round the
wheel the program already has twice: a point turning on a rim. The owner, 2026-11-30:

> could you carefully think of an architectural change for vibrato, to collect all the
> requirements for vibrato and create a design for a vibrato subsystem based on the 'wheel'
> design where a rotator creates the vibrato, can sync to 1/8s etc. has all possibilities
> needed by our vibrato needs, later we will plug such a vibrato subsystem everywhere we can
> from guitar to singers to synths to violins

This document is the design, and from 2026-12-01 also the record of building it: steps 1 to
6 of section 5 are in the program (the wheel; the winds', brass's and bowed strings' shared
vibrato, the plain sines and the guitars moved onto it, section 5.1; the synth voice and the
lead echo, section 5.2; the director's delay heard by winds, brass and synths, and a long
note's vibrato placed by the owner's rules, section 5.3; two lead singers' vibratos meeting,
section 5.4). Steps 1 to 4 are meant to be inaudible and were checked by comparing renders.
Steps 5 and 6 change the sound: renders were made for the owner to hear; nothing was
listened to in the making.

- **Read for it,** on 2026-11-30: `src/performer.h` and `src/performer.cc` (the shared wheel),
  `src/leadecho.h` (the wheel on the beat), `src/lead.cc`, `src/guitarinst.cc`,
  `src/jazzguitar.cc`, `src/bassinst.cc`, `src/fretless.cc`, `src/singer.cc`,
  `src/jazzsinger.cc`, `src/modalinst.cc`, `src/songclock.h`, `src/band.h`, the voice's
  interface in `src/puhuja/puhuja.h`, and the catalogue `Vibrato.md`.
- **Checked on a prototype** outside the program: the wheel of section 2 written out and run.
  Figures marked *measured* are from it; figures marked *computed* are arithmetic. The
  prototype has since become `src/vibwheel.h` and `src/vibwheel.cc`, and its checks
  `tools/vibwheeltest.cc`, run by `tools/test.py vib_wheel`.
- **Added on 2026-12-01:** section 7, two singers in step, after the owner's "it can be fun
  when two singers lock their vibratos". Read for it: `src/jazzsinger.cc` (how the vibrato's
  line is written), the voice's use of that line in `src/puhuja/puhuja.cc`, `src/singer.cc`.
  Measured with a second test beside the first, `duet.cc`. It changed one line of the
  wheel's law (2.7) and the earlier checks were run again with it.
- **It builds on `Vibrato.md` section 10** (the four layers: intent, oscillator, gesture,
  report). That section said what the layers are. This one collects the requirements and
  designs the oscillator and its joints in full.

## 0. The idea on one page

    the plan           what is wanted for this note, in cents, dB, Hz, seconds
       |
    THE WHEEL          a point on a rim, turning; an odometer counting its turns
       |   its body    how steadily it is turned: a person, a circuit, a motor
       |   its bloom   when it comes in for this note, and how it goes
       |   its sync    what it is drawn to: nothing, the beat's eighths, another wheel
       |
    taps and cams      the wheel read at an angle, through a shape: one or several
       |
    the gesture        the player's body: breath, jaw, finger, push, a circuit's voltage
       |
    the report         angle, speed, width, centre: to the band's board

- **One wheel for one body.** A hand has one, a breath has one, a synth voice has one. What
  shakes together reads the same wheel.
- **The wheel has no units.** It gives a number between -1 and 1. Cents and decibels belong
  to the plan above it and the gesture below.
- **Nothing ever jumps:** not when the speed changes, not when it is drawn to a beat, not
  when a note begins.

## 1. The requirements, collected

Each with where it comes from and which part of the design answers it. **[has]**: some engine
does it today. **[new]**: none does.

### 1.1 The turning

| # | Requirement | From | Answered by |
|---|---|---|---|
| T1 | The speed may change at any moment without a jump in the wave | `src/performer.h` | the rim point is turned, never set (2.1) **[has]** |
| T2 | The speed wanders and the depth wanders, slowly, as a person's do | the shared wheel: 15 % and 20 %; the synth 10 % and 20 %; the echo 5 % | the body (2.2) **[has]** |
| T3 | A machine's wheel is steadier than a person's, and a motor has inertia | the echo (40 ms), the vibraphone's shaft (a 1 s glide) | the body's presets (2.2) **[has]** |
| T4 | Harder support turns it a little faster | the winds: up to 3 % | the body (2.2) **[has]** |
| T5 | A held note's wheel tires and slows; the key up, it runs down | the echo: 10 % slower after ten turns; down to 1/e in 0.6 s | the body (2.2) **[has]** |
| T6 | The same piece renders the same twice | the project's rule on random numbers | `Rng`, seeded by seat (2.1) **[has]** |
| T7 | It runs at any step: 16 samples, 64, one sample, or far ahead of the sound | the guitars' vibrato steps every 64 samples, the synth's every 16, the echo's every sample; the lead singer plans a phrase ahead | the step's length is an input; the wander does not depend on it (3, check 5) **[has]** in part |
| T8 | Cheap: a choir, a string section and a pad are hundreds of wheels | `src/choir.cc`, `src/stringsect.cc` | about a dozen numbers and one sine and cosine a step (2.9) |

### 1.2 Coming in and going out

| # | Requirement | From | Answered by |
|---|---|---|---|
| B1 | A beginning: nothing, then in over some time, along a curve | every engine | the bloom (2.3) **[has]** |
| B2 | The director's delay reaches every player | `Vibrato.md` 4: today only the bowed strings and the lead singer hear it | the bloom is given from outside (2.3) **[new]** for winds, brass, synths |
| B3 | The beginning as a place on the level's course, not only a clock | `Lines.md` 5.2 | the planner works out seconds; the wheel reports its cycles (2.3) **[new]** |
| B4 | "A decrescendo only after the vibrato has been on for a few cycles" | the owner, 2026-11-30 | the odometer: cycles since it came in (2.3) **[new]** |
| B5 | Two ways in: the rate rising from slower, or the rate steady and only the width growing | the owner, 2026-11-27 (`src/jazzsinger.cc`) | the bloom's two fields (2.3) **[has]** |
| B6 | No two beginnings alike, yet known to the planner | the wheel draws its own within 30 %; `Lines.md`: "the same shape on every note is a flat line" | drawn where the plan is made, or by the wheel when playing live (2.3) |
| B7 | A slurred note keeps the vibrato of the note before (the synth), or is set back part of the way and eases in again (the bow) | `src/lead.cc`, `src/bassinst.cc` | the bloom is not restarted, or restarted from a given point (2.3) **[has]** |
| B8 | Out at once when a new note comes; eased at a note's end; or widening into the end | guitars (0.05 s); the singer (60 ms); `Vibrato.md` 10.3 | the bloom's going (2.3) **[has]** in part |
| B9 | Straight is a decision | `Vibrato.md` 10.7 | a plan with no width and a reason (2.6) |

### 1.3 The wave's shape

| # | Requirement | From | Answered by |
|---|---|---|---|
| S1 | A smooth swing both ways | most engines | the plain cam (2.4) **[has]** |
| S2 | One way only: a pushed string only rises; a covered rim only falls | guitars; the pan flute's hand | the cam's centre (2.4) **[has]** |
| S3 | "A dip, not a swing": the centre a little under the note | `Vibrato.md` 8 | the centre, any value (2.4) **[new]** |
| S4 | The cycle's mean pitch is known and meant, so a vibrato does not detune a note by accident | the project's rule on waveforms; the tuning ear | every cam has a mean of exactly zero before its centre is added (2.4) **[new]** |
| S5 | Shaping the wave never changes the cycle's length | the same rule | the cam is read at the wheel's angle; only the wheel sets the time (2.4) |
| S6 | Two sides opposite; lamps in turn | the echo's left and right; the tine piano | taps half a turn apart; a square cam (2.5) **[has]** |
| S7 | One body, several movers, not quite together | breath and jaw; pressure and throat | taps on one wheel, each with its lag (2.5) **[new]** |

### 1.4 Time

| # | Requirement | From | Answered by |
|---|---|---|---|
| Y1 | Free is the default: every player their own rate and phase | `Vibrato.md` 7 | no sync (2.7) **[has]** |
| Y2 | On the song's subdivisions: eighths, triplets, sixteenths | the echo (two turns a quarter), the vibraphone, tremolos in pop | sync to the beat (2.7) **[has]** twice, each its own code |
| Y3 | The pitch true on the beat, or the level at its top on the beat | the echo; the vibraphone's opening | the sync's angle on the beat (2.7) **[has]** |
| Y4 | Drawn, never set: an error goes over a few turns | the echo: "never a jump" | the pull acts on the speed only (2.7) **[has]** |
| Y5 | It follows the tempo as it changes | a ritardando | the target is the song's beat itself (2.7; 3, check 3) |
| Y6 | A person's rate only leans to the beat, by a few per cent | `Vibrato.md` 7 | a light pull and a little learning (2.7) **[new]** |
| Y7 | Two soloists matched into a last note; a small group as one | `Vibrato.md` 7 | sync to another wheel, or to a group's middle (2.7) **[new]** |
| Y8 | A pad: free, from the key, or from the song's clock | `Vibrato.md` 7 | who owns the wheel, and its sync (2.8) **[new]** |
| Y9 | Machines that follow the mains or their motors stay out of musical time | the scanner, the rotary speaker | they keep their own physics (5) |

### 1.5 Who decides

| # | Requirement | From | Answered by |
|---|---|---|---|
| D1 | Asked for in the ear's units: cents, dB, Hz, seconds | `Vibrato.md` 10.1: one depth number means five things | the plan (2.6) **[new]** |
| D2 | One order of say: the file, the director, the instrument's habit, the seat, the hands live | `Vibrato.md` 10.3 | one function resolves the plan (2.6) |
| D3 | By style, by the note's place, by the harmony | the director's readings; climax x 1.3, last note x 0.7; Arabic ornament; roots and fifths none or later | writers of the plan (2.6) **[has]**, scattered |
| D4 | The instrument may refuse or ration | an open string, a harmonic; a brass section's lead only | the habit (2.6) **[has]**, scattered |
| D5 | The level's course and the vibrato are planned as one | `Lines.md` 5.2 | the plan carries the vibrato's place on the course (2.6) **[new]** |
| D6 | Rate by feel: slower when laid back; never slow and wide together | `Vibrato.md` 8 | the plan; and a guard where the wheel's own speed falls (2.5) **[new]** |
| D7 | Live playing has no planner | `src/live.cc`: two controllers | the wheel alone is a complete vibrato (2.3) **[has]** |
| D8 | Every amount has a knob and its reason | "too much vibrato", 2026-11-29 | `PJ_...` on the plan's writers, not inside the wheel |

### 1.6 What it moves, and what it tells

| # | Requirement | From | Answered by |
|---|---|---|---|
| G1 | The physics is never bypassed: a vibrato is a gesture on the instrument's controls | `Vibrato.md` 10.7 | the wheel ends at a number; the player uses it (2.5) **[has]** |
| G2 | A second kind for an instrument is a row, not a rewrite | lips and slide for brass, the head for the shakuhachi | channels (2.6; `Vibrato.md` 10.5) **[new]** |
| G3 | The same finger travel is wider up the neck; the player chooses the kind per note | bowed strings; the pan flute | the habit (2.6) **[has]** |
| G4 | A delay's swing is its radius times its speed | the echo | the tap's law of depth (2.5) **[has]** |
| R1 | The band knows a note is wavering: its centre, width, rate, angle | the tuning ear; the long note's shape; a partner | the board (2.8) **[new]** |
| R2 | A partner's wheel is read without the order of the threads mattering | parts render side by side, a block at a time | the board is written between blocks (2.8) |
| E1 | The speech synthesizer's copy stays its own, every change recorded | the project's rule | section 4, the lead singer |
| E2 | Moving onto the wheel changes no sound by itself | `Vibrato.md` 10.8 | the shared wheel's arithmetic is kept (3, check 1) |

## 2. The design

### 2.1 The wheel: a rim point and an odometer

Two things are kept, turned by the same angle every step:

- **The rim point,** a pair of numbers of length one. It is today's `Vibrato` exactly: turned
  each step, its length pulled back to one. It gives the wave.
- **The odometer,** the turns made since the wheel was set going, never wrapped. It gives
  everything today's wheel cannot say: how far it is from the beat, how many cycles a note's
  vibrato has run, where another wheel should be.

One step, in order:

    wander     two slow noises, the speed's and the depth's          (2.2)
    env        the bloom at this moment of the note                  (2.3)
    speed    = rate x own x quickening x (1 + speed wander) x support x tiring
    speed   *= 1 + lean + pull x sin(2 pi x err) / (2 pi)            (2.7; left out when free)
    speed    : followed with the body's inertia, if it has any
    rim      turned by 2 pi x speed x dt; its length back to one
    odometer += speed x dt

The rim and the odometer were 1.8e-12 of a turn apart after 3242 turns (*measured*); the
odometer is the one the sync trusts.

**Random numbers:** one `Rng` a wheel, seeded by the player's seat, as today.

### 2.2 The body: how steadily it is turned

| | Speed wanders | over | Depth wanders | over | Inertia | Support |
|---|---|---|---|---|---|---|
| A person (today's shared wheel) | 15 % | 0.15 s, two stages | 20 % | 0.6 s | none | up to 3 % faster |
| A person keeping to a beat | 5 % | 0.15 s | 20 % | 0.6 s | none | |
| A circuit (today's synth voice) | 10 % | 0.6 s | 20 % | 0.6 s | none | |
| A motor (today's echo) | 5 % | 0.4 s, one stage | none | | 40 ms | |
| A shaft (the vibraphone's) | none | | none | | a glide of 1 s | |

- **One scale over both wanders:** 0 a machine, 1 the body's own. `PJ_VIBNOISE` stays on it.
- **Tiring:** after so many turns the speed sinks by a share, over about three turns. The
  echo's ten turns and 10 %.
- **Running down:** the key up, the speed falls to 1/e in a given time and the wheel stops
  where it is.
- **As built (step 4):** tiring and running down are not the body's. They depend on the
  note (when it began, when its key came up), which the file player knows and the wheel
  does not, so the file player keeps working them out and gives the wheel a share of its
  speed (`rateMul`), as it gave the echo before.
- **A locked person is a steadier person.** With the full 15 % a light pull cannot hold the
  wheel (section 3, check 2). That is not a flaw: someone keeping a vibrato to the beat has
  given up some freedom to do it. So a plan that asks for sync also asks for the second row.

### 2.3 The bloom: one note's coming in and going

    from        s into the note: nothing before it
    rise        s to come in
    curve       the power of the rise: gentler or steeper
    startRate   the speed at the beginning, x its own (1: steady from the start)
    quickenS    s to reach its own speed
    out         s to go, when it is told to stop (a new note, the plan's end)
    tail        -1 dying over the note's end .. 0 held .. +1 widening into it

- **The owner's two ways in** are `startRate` under 1 (the rate rises) and `startRate` 1 (only
  the width grows).
- **The quickening is by ratio,** as `Trills.md` 3 asks of a trill. At today's range the two
  laws are within 3 ms a cycle (*measured*: 249, 208, 188 ms against 251, 211, 188), so one
  law serves. Today's is kept as a setting for the move.
- **Who draws it:**

  | Playing | Who sets the bloom |
  |---|---|
  | Live | the wheel draws its own at each attack, as today: 0.3 s and 0.4 s, each within 30 % |
  | From a file | the plan gives it, with its chance drawn where the plan is made, so the planner knows when the vibrato will be in |

- **A slurred note** does not restart it, or sets it back part of the way: the player says which.
- **Cycles in:** the wheel remembers its odometer where the bloom passed half. `cyclesIn()`
  is the turns since. A bloom from 0.8 s over 0.4 s at 5.5 Hz had three cycles in at 1.59 s;
  the planner's sum, the half-way point and three cycles, says 1.55 (*measured*). So the
  rule of `Lines.md` 5.2 can be planned ahead and also asked of the wheel while it plays.

### 2.4 The cam: the wave's shape

The wheel's angle is read through a cam. Three settings:

| | | |
|---|---|---|
| `centre` | -1 all below the note .. 0 round it .. +1 all above | the guitars' push is +1; a covered rim -1; a relaxed dip about -0.3 |
| `skew` | the rise quicker than the fall, or the other way | 0.3: rising 41 % of the turn; 0.6: 33 % (*measured*) |
| `dwell` | long above and a short, deeper visit below, or the other way | 0.3: above its mean 55 % of the turn (*measured*) |

And a square one for lamps and switches.

**Two rules, kept by construction:**

1. **The mean over a turn is zero before the centre is added.** So the heard pitch of a
   wavering note is the note, unless a centre is asked for; and then it is off by exactly
   the centre times the width, which the report says. The skew has a zero mean by its
   symmetry; the dwell's mean is taken out when the cam is set (0.148 at 0.3, *measured*).
2. **The cam never touches the time.** A turn of the wheel is a cycle whatever the shape.

A dwell with a zero mean cannot swing equally both ways: at 0.3 it goes 0.85 up and 1.15
down (*measured*). The mean is the rule; the report gives both ends. This is the shape of
"a gentle dip below the pitch" (`Vibrato.md` 8) with the heard pitch left where it was; the
centre is the other way to dip, and moves the heard pitch.

### 2.5 Taps: reading the wheel

    tap(cam, lag)       the cam at the wheel's angle less a lag, x the bloom x the depth's wander

- **Several movers of one body** are several taps: the breath at lag 0, the jaw a little
  after it. One rhythm, as a body has.
- **Two sides** are taps half a turn apart.
- **For what runs every sample** (a delay, a switch) the wheel gives its angle and its turns
  a sample; the consumer steps between control steps in a straight line, as the echo does.
- **The depth's law, per tap:**

  | Law | For |
  |---|---|
  | as asked | a finger, a breath |
  | x the speed | a delay: its swing is the radius times the speed, so a wheel that slows swings less and stops where it is |
  | held down under a slow speed | a person: never slow and wide together (`Vibrato.md` 8) |

### 2.6 Above the wheel: the plan and the habit

As `Vibrato.md` 10.3 and 10.5, with what this design adds:

    struct VibPlan {
      double cents, dB;             // the swing each way at its fullest
      double hz;                    // the rate at its fullest
      WheelBloom bloom;             // 2.3, in seconds, already placed on the level's course
      WheelCam cam;                 // 2.4
      WheelSync sync;               // 2.7
      double steady;                // 0 the body's full wander .. 1 a machine's
      double kind[kKinds];          // shares wished: breath, lips or jaw, throat, finger, push, slide, hand
      Reason why;                   // who decided, for the summary
    };

- **Written in a fixed order,** each narrowing the one before: the file, the director, the
  instrument's habit, the seat, the hands live.
- **The habit** holds what is scattered today: each instrument's own rate and width, how the
  width grows up the neck, its refusals (an open string, a harmonic, a chord's inner voice),
  a section's rationing, and for each channel how much pitch and level one unit of the
  gesture gives.
- **The knobs** (`PJ_GUITAR_VIBRATO`, `PJ_ARCO_VIB`, `PJ_SINGER_VIB` and the rest) stay where
  they are: on the writers of the plan.

### 2.7 Sync: what the wheel is drawn to

    err    = target + offset - odometer, wrapped to half a turn either way
    speed *= 1 + lean + pull x sin(2 pi x err) / (2 pi)
    lean  += learn x sin(2 pi x err) / (2 pi) x rate x dt         kept within a limit
    pull   : comes in over `ease` (0.3 s) when it is set; a machine's at once
    with nothing to be drawn to any more: what drew it eases to zero over `forget` (2 s)

| Target | It is |
|---|---|
| nothing | free: today's default |
| the song's beat x turns a beat | on the eighths (2), the triplets (3), the sixteenths (4), ... |
| another wheel's odometer | a partner followed |
| the middle of a group's rim points | a few players drawn to each other |

- **`offset`:** which part of the turn falls on the beat. A quarter turn apart are "the pitch
  true on the beat" and "the top on the beat".
- **`pull`:** how hard. For a small error it is the echo's law: at 0.6 a third of a turn's
  error is gone in about two turns.
- **`learn`:** the wheel's own speed leans to the target's, as a person's does after a few
  cycles. Without it a wheel 5 % off its target hangs behind it and slips.
- **The lean grows by the wheel's own rate,** not by its speed of the moment (changed on
  2026-12-01). With two wheels drawn to each other, what one then gains the other loses, and
  the pair's shared speed cannot walk away (7.3, *measured*).
- **`ease` and `forget`:** the pull comes in gradually, and when the plan lets go, what drew
  the wheel eases out, so the speed never jumps (7.3). After letting go the target need not
  be given any more.
- **The sine** makes the pull smooth at half a turn's error, where the wheel cannot know
  which way is nearer. The echo's own law, a clamped straight line, is kept as a setting so
  that moving the echo changes nothing.

**Which subdivision.** The one nearest the wheel's own rate. For a singer's 5.4 Hz
(*computed*):

| Beats a minute | Nearest | Its rate | Off by |
|---|---|---|---|
| 50 | sixteenth triplets | 5.00 Hz | -7 % |
| 60 | sixteenth triplets | 6.00 | +11 % |
| 72 | sixteenths | 4.80 | -11 % |
| 80 | sixteenths | 5.33 | -1 % |
| 100 | eighth triplets | 5.00 | -7 % |
| 108 | eighth triplets | 5.40 | 0 |
| 120 | eighth triplets | 6.00 | +11 % |
| 144 | eighths | 4.80 | -11 % |
| 160 | eighths | 5.33 | -1 % |
| 200 | quarter triplets | 5.00 | -7 % |

Of the tempos from 50 to 200 a minute, 28 % have a subdivision within 5 % of 5.4 Hz and 44 %
within 8 % (*computed*; much the same for 4.25, 5.0 and 6.5 Hz). So for a person:

- **Sync is offered only where a subdivision is near.** Elsewhere the wheel stays free. The
  planner decides this for the piece, once, and says so.
- **A circuit or a tremolo is simply set** to the subdivision: its rate is the song's.
- **Swing:** the wheel is drawn to the even beat. On a swung eighth it is wherever it is.

### 2.8 The board, and who owns a wheel

**The board** is where wheels are told to the band: for each sounding note its wheel's
odometer, speed, width in cents, centre and how far in its bloom is. It is written between
blocks, as the band's registry of notes is, so a partner reads the last block's value and
moves it on by the speed. The order of the threads cannot matter.

| Reader | What it takes |
|---|---|
| The tuning ear | the centre: it does not chase the wave |
| The long note's shape (`src/longnote.h`) | whether the vibrato is in, and for how many cycles |
| A partner or a group | the odometer, to be drawn to |
| The director's summary | how many notes wavered, how many were refused and why |

**Ownership** is the whole of the synth's three choices and of the section's warmth:

| | Wheels |
|---|---|
| A section, a choir | one a seat, free: today |
| A hand on a chord | one for the hand; each string a tap |
| A pad, free | one a voice: today |
| A pad from the key | one a voice, all set to the same angle when a chord is struck |
| A pad from the song | one a voice, each drawn to the beat; or one for the patch |
| A close group's last chord | one a singer, drawn to the group's middle |

### 2.9 The header

**As built on 2026-12-01:** `src/vibwheel.h` and `src/vibwheel.cc`.

    struct WheelBody  { double rateWander, rateTau, depthWander, depthTau, supportRate, inertia;
                        int stages;                              // the speed's noise: two low-passes, or a motor's one
                        static WheelBody keepingTime();          // the default is a person
                        static WheelBody circuit();              // the synth voice's oscillator
                        static WheelBody motor(double wander, double wanderSec, double inertia); };
    struct WheelBloom { double from, rise, curve, startRate, quickenS; bool byRatio; };
    struct WheelSync  { double offset, pull, learn, learnMax, ease, forget;
                        bool straight;                           // by the error itself, not its sine (the echo)
                        bool on() const; };
    struct WheelCam   { double centre, skew, dwell;
                        void prepare(); double at(double turns) const; bool plain() const; };

    class VibWheel {
     public:
      void seed(uint64_t s);
      void setAngle(double turns);
      void setBloom(const WheelBloom& b);            // not called: it draws its own, as before
      void ownBloom();
      WheelBody body;
      WheelSync sync;
      double rateMul = 1, depthMul = 1;              // this seat's own

      // One step. sinceOn going back is a new attack. target: the odometer it is drawn to.
      double step(double dt, double rate, double sinceOn, double support, double wander,
                  double target = 0);                // returns what Vibrato::step always did
      double turn(double dt, double hz, double target = 0);   // plain: no wander, no bloom
      // A machine, in two parts: the speed found at the control rate, the wheel turned by its user.
      void steer(double dt, double rate, double wander, double target = 0, Rng* from = nullptr);
      void roll(double dt);
      void setSpeed(double rate);                    // a body with inertia: the speed it has now
      double tap(const WheelCam& cam, double lag = 0) const;

      double env() const;                            // the bloom now
      double depth() const;                          // the depth's wander now
      double turns() const;                          // the odometer
      double speed() const;                          // Hz now
      double cyclesIn() const;                       // turns since the bloom passed half
      double err() const;                            // turns from its target
      double lean() const;
    };

    double beatTarget(const SongClock& c, double turnsPerBeat);       // c.beat x turns a beat
    double nearestSubdivision(double hz, double beatLen, double* offBy);

A wheel is about twenty numbers and its `Rng`. A step is two noise draws, a sine and a cosine.

- **Steering apart from rolling** is what lets one wheel serve every step length of T7: the
  echo finds its speed every 64 samples and turns every sample. The turn's sine and cosine
  are kept while the angle a step stays the same, so rolling a sample at a time costs four
  multiplications, less than the cosine a sample the echo took before.
- **`from`:** the synth voice has one noise source for everything in it. Its wheel draws
  from that source, in the place in the order where the oscillator always drew, so nothing
  else in the voice moves.
- **The wheel has no unit of time of its own.** `roll`'s step is in whatever the rate is
  turns of. The echo counts in the song's time: its rate 1 is two turns a quarter, rolled by
  a sample's share of a quarter. So at a tempo change its speed follows at once, as before.

**Against the outline of 2026-11-30:**

- **The turns a beat** are the target's business (`beatTarget`), not the sync's: a partner's
  odometer is a target too, and has no beat.
- **The cam is laid on the cosine,** so a plain cam is the rim point itself and a plain tap
  is the step's own value.

**Still to come, each with the engine that needs it and checked against that engine:**

| | With |
|---|---|
| The bloom's going out (`out`, `tail`), the square cam, the depth's laws by tap | the first user of each |
| The board (`WheelReport`, `WheelBoard`) | step 7 |

## 3. Checked on the prototype

All *measured*, at a step of 64 samples at 48 kHz unless said.

| # | Check | Result |
|---|---|---|
| 1 | The prototype against today's `Vibrato::step`, copied out of `src/performer.cc`: forty notes of 3 s, the same seed | 90040 steps, none differs: the same to the bit |
| 2 | Locking: see the table below | |
| 3 | A ritardando from 100 to 70 a minute over 4 s, the wheel on the triplets (pull 1.5, learn 0.5) | it slows from 5.0 to 3.5 Hz with the beat; never more than 0.07 of a turn off |
| 4 | Four wheels of 5.1 to 5.7 Hz, a third of the wander, drawn to their middle. Their agreement from 0 (anywhere) to 1 (as one), over 6 s | 0.52 with no pull; 0.92 at 0.3; 0.97 at 0.6; 0.99 at 1.5 |
| 5 | The speed's wander at steps of 0.33, 1.33, 5.33 and 21.3 ms | 15.0, 15.1, 15.0 and 15.3 %: the step's length does not matter |
| 6 | The cams' means over a turn | zero to five places; with a centre, the centre |
| 7 | Cycles in | section 2.3 |
| 8 | Two singers drawn to each other | section 7.3 |

Checks 2, 3 and 4 were run again on 2026-12-01 with the lean growing by the wheel's own rate
(2.7): the figures here are as they came out then. Only check 4's second figure moved, from
0.93 to 0.92.

**Check 2, locking.** Forty wheels started at every angle, drawn to a target of their own
rate, 20 s each. "Locked": within a twentieth of a turn for a second.

| The body's wander | Pull | Locked | In | Then off by (rms) |
|---|---|---|---|---|
| none: a machine | 0.6 | 40 of 40 | 4.5 turns | nothing |
| none | 1.5 | 40 | 1.8 turns | nothing |
| a third: keeping to a beat | 0.6 | 40 | 19 turns | 0.06 of a turn |
| a third | 1.5 | 40 | 2.7 turns | 0.03 |
| a third | 3.0 | 40 | under a turn | 0.016 |
| full: a person, free | 0.6 | 5 | | drifts in and out |
| full | 3.0 | 40 | 11 turns | 0.06 |

And with the target's rate off the wheel's own (a third of the wander, pull 0.6):

| Off by | Without learning | Learning 0.5 |
|---|---|---|
| 2 % | 39 of 40 | 40 |
| 5 % | 31, slipping | 40 |
| 8 % | 11 | 40 |
| 12 % | none | 40 |

**What the checks say for the design:**

- **Three strengths cover the cases.** Drifting in and out as people do: the full wander
  and a pull of 0.3 to 0.6. Leaning on the beat: a third of the wander, pull 1.5 with
  learning. On the beat as a machine: no wander, any pull.
- **"The pitch true on the beat" needs the strong setting.** At 0.06 of a turn off, the
  pitch on the beat is off by a third of the width; at 0.03 by a fifth; at 0.016 by a tenth
  (*computed*).
- **Learning is not optional** for a person's sync: without it a wheel 8 % off does not hold.
- **A group needs little:** a pull of 0.3 already brings four voices to 0.92 of "as one".
- **A machine's wheel is set at its start, then drawn.** With no wander at all, a wheel that
  begins exactly half a turn off has nothing to tell it which way to go and leaves only
  slowly (one of forty did not lock at a pull of 0.3). The echo already sets its angle to
  the song's when it starts; so does this design.

## 4. Plugging in

For each engine of `Vibrato.md`: what the wheel replaces, what stays the player's, and
whether the move can be without any change of sound.

| # | Engine | The wheel replaces | Stays the player's | The move |
|---|---|---|---|---|
| 1 to 4 | Flutes, reeds, brass (`Vibrato`) | the class itself | the pulse on the lung, the jaw's share, the throat, the pan flute's hand: these become taps and channels | the same to the bit (check 1) |
| 5 | The bow hand | the class; the second ramp of 0.15 s beside it becomes the bloom | the finger's travel, wider up the neck; the seats' spread | the same to the bit, until the two ramps are made one |
| 6 | Plucked upright bass | a phase and a sine | the bloom of a pair's second note | the same to rounding |
| 7 | Fretless bass | a phase and a sine a string | the hand on the wheel, the tuning ear's use of "is it in" (now from the board) | the same to rounding |
| 8, 9 | Guitars | a phase a string and `0.5 - 0.5 cos` | which notes, by string and fret; the mend of a major third | the same to rounding; one wheel for the hand in place of six phases |
| 10 | Fiddle | a phase and a sine | | the same to rounding |
| 11 | Choir singers | a phase and a sine a singer | each seat's rate, width and start | the same to rounding |
| 12 | Lead singer | at first nothing: the voice has its own oscillator and takes a width and a rate along a line | the phrase's plan | later: the wheel run ahead by the planner and written into the voice's pitch line; no change inside the speech synthesizer's copy. If one is ever needed there, it is recorded in its `CHANGES.md` |
| 13 | Synth voice | `Lead::lfoStep` **[built 2026-12-01, 5.2]**; the note's own onset in `LeadPlayer` comes with step 5 | the patch's knob; roots and fifths | the same law; to rounding unless its arithmetic is kept as a setting. Its noise comes from the voice's one generator, which the drift's kicks share (`Lead::urand`): the wheel must be lent that generator and draw in today's order, or every random thing in the voice moves with it (found 2026-12-01) |
| 14 | The echo's wheel | its phase, pull, wander and inertia **[built 2026-12-01, 5.2]** | the delay line; tiring and running down, which stay the file player's (2.2) | the same to rounding, with the straight line kept as a setting |

**The relatives** (`Vibrato.md` 3):

| | |
|---|---|
| Take the wheel | the tine piano's lamps and the electric grand's tremolo (a square or a sine cam, two taps, sync to the song where wanted); the harmonica's hands; an amplifier's tremolo when one is built |
| Could later | the vibraphone's shaft: it is a wheel on the beat already, with its own planned glide |
| Stay as they are | the organ's tremulant, the scanner, the rotary speaker, a tape's wobble: machines with their own physics. The chorus and ensemble sweeps: part of a circuit |
| Not a wheel | beating between two sounders; rolls and a shaken bow, which are strokes. A trill could take its clock from a wheel's crossings; not designed here |

## 5. The order of work

| Step | What | Changes the sound? |
|---|---|---|
| 1 | `src/vibwheel.h`: the wheel, body, bloom, cam, sync; its test (section 3 as a program) **[built 2026-12-01]** | no: nothing uses it |
| 2 | `Vibrato` becomes the wheel with a person's body; winds, brass, bowed strings **[built 2026-12-01]** | no: 5.1 |
| 3 | The plain sines and the guitars' push moved onto it **[built 2026-12-01]** | to rounding: 5.1 |
| 4 | The synth voice and the echo **[built 2026-12-01]** | to rounding: 5.2 |
| 5 | The bloom given from the director's cue **[built 2026-12-01]**; with it, where a long note's vibrato begins and how much of it an accompaniment has (the owner's rules of the same day) | yes: 5.3. The first step to listen to |
| 6 | Two lead singers in step on a held note (section 7) **[built 2026-12-01]**: each singer's wheel drawn to one shared wheel, its speed written into the voice's rate line | new, on a duet's shared long notes only: 5.4 |
| 7 | The board; the tuning ear and the long note read it; cycles in, for `Lines.md` 5.2 | slightly, on held notes |
| 8 | The plan in cents and dB; the habits as tables | where an instrument was far from what was meant |
| 9 | Sync: the tremolos on the song's clock; a pad's three choices | new, by the plan only |
| 10 | Sync for people: leaning to a near subdivision; a partner of any kind; a small group | new, special cases only |
| 11 | The cam's centre, skew and dwell; new channels by instrument (`Vibrato.md` 9) | new |

Steps 1 to 4 are the architectural change and are meant to be inaudible. Each of 5 to 11 is
a thing to hear by itself.

### 5.1 Steps 1 to 3 as built, and how they were checked (2026-12-01)

**What changed in the program:**

| | |
|---|---|
| New | `src/vibwheel.h`, `src/vibwheel.cc`; `tools/vibwheeltest.cc`, run as the group `vib_wheel` of `tools/test.py` (26 checks) |
| `src/performer.h`, `src/performer.cc` | `Vibrato` is the wheel with a person's body; its own step is gone. The flute, reed and horn players and the bow hand are untouched |
| `src/singer.cc`, `src/fretless.cc`, `src/modalinst.cc` (the fiddle), `src/bassinst.cc` (the plucked bass), `src/guitarinst.cc`, `src/jazzguitar.cc`, and their headers | a phase and a sine became a wheel and its plain turn (`turn`: no wander, no bloom; these engines keep their own onset and depth). The guitars keep a wheel a string |

**How it was checked.** Each change was built twice from one snapshot of the sources, without
and with it, in both builds (the fast one that is listened to, and the reference build), and
the renders compared sample for sample. A third build with the plain turn 3 % fast showed
which renders really use the moved vibrato. All *measured*.

| What was rendered | Reference build | Fast build |
|---|---|---|
| The wheel against the former law, 90040 steps (the test) | the same to the bit | |
| The demo phrase, with vibrato, on flute, oboe, clarinet, alto sax, bassoon, pan flute, shakuhachi, violin, viola, cello, contrabass | the same to the bit | the same to the bit; so also trumpet, horn and trombone |
| A symphony's slow movement, 9 minutes | | the same to the bit |
| A piano concerto's slow movement, 12 minutes | | 13 % of the samples differ, in bursts; the worst 120 dB under the piece's peak |
| Long notes through the director: four guitars, fretless bass, plucked bass | the same to the bit | the same to the bit |
| ... the choir, the voice oohs | 111 and 119 dB under the peak | 116 dB under |
| The fiddle's demo phrase | | parts within one long note: see below |

- **The fast build differs from the former law in the last places** (1e-12 of the wave),
  because its compiler folds the former law's written constants and cannot fold a body's.
  The single-precision output hides that except where a note sits on a rounding edge. So the
  proof to the bit is the reference build's; in the fast build "the same" means under about
  110 dB below the peak.
- **The fiddle is chaotic under vibrato.** Its two renders part within one long note, from
  the last place to full scale in two seconds, and are equal again at the next note. The
  former code does the same when its vibrato rate is changed by one part in 10^12
  (*measured*: the difference's rms 12 dB under the signal's; the move's own, 16 dB under).
  Level over that note: the same to 0.01 dB; by octave band within 0.15 dB. Two takes of one
  player, not a change of sound; no check to the bit can pass for it.
- **The project's own tests** for these instruments (choir, voice oohs, fretless bass,
  guitars, jazz guitar, strings, woodwinds, brass, flute family, modals) were run on the
  build before and the build after: 261 checks pass on both, and the same eight fail on
  both, none of them about vibrato (the choir's one note 11 cents off, silent notes on four
  winds, one flute slur, the piano's real-time margin on a busy machine, and a tool that
  does not link for want of `keyTuning`).
- **Found on the way, not part of this:** the file player stops with "buffer overflow
  detected" on one long oratorio movement, before and after alike: the director's summary
  line overruns its buffer (`src/director.cc`, where each `snprintf` adds its return value to
  the offset without a limit). Mended the same day at the owner's word: the summary is a
  string of any length now, and the piece renders to its end (*measured*: 1528 s).

**What the building changed in the design:** the pull's easing in and out (2.7), the plain
turn, the cam laid on the cosine, the turns a beat moved to the target (2.9).

### 5.2 Step 4 as built, and how it was checked (2026-12-01)

**What changed in the program:**

| | |
|---|---|
| `src/vibwheel.h`, `src/vibwheel.cc` | two more bodies (`circuit`, `motor`: the speed's noise through one low-pass, no depth noise drawn where the depth does not wander); the straight pull; `steer` and `roll`; a noise source lent for a step; a wheel with inertia starts at its speed, not from rest |
| `src/lead.cc`, `src/lead.h` | the synth voice's oscillator is the wheel with a circuit's body. `Lead::lfoStep` is three lines; seven numbers of its state are gone |
| `src/leadecho.h` | the echo's phase, speed, drift and generator are the wheel with a motor's body, drawn by the straight line at once (`ease` and `forget` 0). `src/midifile.cc`, which works out the tiring and the running down, is untouched |
| `tools/vibwheeltest.cc` | three more checks (29): each of the two against a copy of its former code, and rolling a sample at a time against a block at once |

**Against its former code, in the test** (*measured*, reference build): the synth's
oscillator over 5 minutes of 16-sample steps within 3e-14, with the lent source drawn in its
turn; the echo's wheel over 3 minutes of samples within 9e-9, through a tempo change, a
tiring note, two keys up and a ritardando.

**Renders, before against after** (*measured*; built twice from one snapshot, as in 5.1):

| Rendered | Reference build | Fast build |
|---|---|---|
| Demo phrase with vibrato on 25 synth instruments (9 leads, 8 pads, 2 basses, 2 brasses, 2 strings, voice, crystal) | 24 the same to the bit; `lead-fifths` 171 dB under its peak | 7 the same to the bit; the other 18 between 135 and 240 dB under their peaks |
| A pop piece of 67 s with a saw lead and its echo | 138 dB under the peak | 138 dB under the peak |
| Flute, oboe, violin, cello, choir, fretless bass demos; the 14 long-note pieces of 5.1 (winds, strings, guitars, basses, fiddle, choir, voice) | the same to the bit | the same to the bit |

- **The renders do exercise what moved.** A build with the synth's vibrato 3 % fast changes
  23 of the 25 demos (not the choir pad and the crystal, which do not use this oscillator),
  and one with the echo's wander off changes the pop piece (the difference 48 dB under the
  signal).
- **The pop piece is the least exact,** most likely because the echo now reads the rim point
  where it took the cosine of a phase: the two agree to about 1e-8 over minutes (the test's
  figure), which moves a delay of some 12 samples by under a millionth of a sample.
- **The project's own tests** `leads` and `polyphony` give the same result on the build
  before and after: 117 checks pass on both and the same one fails on both (the crystal's
  first mode, nothing to do with vibrato).
- **One knob reaches further:** `PJ_VIBNOISE`, which scales every wheel's wander, now scales
  the echo's too. At its default of 1 nothing changes.
- **Not moved:** the synth note's own onset (its delay, rise and quickening, drawn in
  `LeadPlayer`). That is the bloom, and it moves with step 5, when the director's delay is
  given to it.

### 5.3 Step 5 as built: the director's delay heard, and a long note's vibrato placed (2026-12-01)

Two things, the second asked for by the owner while the first was being built.

**The delay is heard.** The director's cue has always said when in the note the vibrato
begins. The flutes, the reeds, the solo brass and the synth leads now begin there. Before,
they began by their own clock (0.3 s, the synths 0.35 s) whatever the cue said.

- **How:** the wheel is given the delay alone (`cueFrom`); the rest of the coming in, the
  rise of about 0.4 s and its curve, is still its own draw.
- **Its chance** on a given delay is a hand's timing: 30 % of it, but 0.09 s at most either
  way, so a vibrato planned for half way into a four-second note does not come a second
  early.
- **The synth note's onset** is the same law now (`WheelBloom::draw`, `envAt`, `quickAt`),
  no longer a copy of it in `LeadPlayer`.
- **Unchanged:** playing live or a single note, where there is no cue (*measured*: 13
  instruments' demo phrases the same to the bit in both builds). The bowed strings and the
  lead singer, which heard the delay already. The brass section, the fiddle, the basses,
  the guitars and the choir, which keep their own rules.
- **When the vibrato is half in** (*measured*, the wheel's test, 400 notes each): by its own
  clock 0.50 s into the note; with the director's usual 0.2 s, 0.40 s; with a Romantic
  reading's 0.12 s, 0.32 s; with a delay of 1.2 s, between 1.25 and 1.57 s.
- **`PJ_VIB_CUEDELAY=0`:** each player's own onset, as before.

**A long note's vibrato is placed.** The owner, 2026-12-01:

> it can be a good idea to start the vibrato roughly half way to the note when the note is
> the highest melody line, fully exposed by not having higher metal energy or other shimmer --
> if there is a lot there already, then having an earlier vibrato or no vibrato at all can
> be an option

> I'm talking about longer notes here, like ones with 1.5 seconds or more, possibly the ones
> that end or 'turn' the phrase

> ends or climax points, phrase beginning longer notes may have vibrato later, no vibrato,
> or start already with vibrato

> accompanying music should have less amplitude in vibrato and a lesser likelyhood to use
> vibrato than the solo notes

And after hearing the first pair of renders ("pop-after is more interesting"):

> make rules that after the vibrato has been suppressed too long, it wants to surface more
> easily, the decisionmaking threshold should lower about 30 % over time, possibly with a
> half time of 8 seconds

It is the planner's work, after the director and before the players (`src/midifile.cc`,
beside the rule for a solo line's long last note). The director marks three more things in
its cue for it: a phrase's first note, its climax, and the part that carries the melody.

| The note | Its vibrato |
|---|---|
| It accompanies, by degrees from 0 to 1 | narrower, down to x0.65 (`PJ_VIB_ACC`); up to one note in three plain (`PJ_VIB_ACC_NONE`) |
| A line's note of 1.5 s or more that leads (under half accompanying), at a phrase's end, its climax, or a turn of the line (both neighbours lower, or both higher), **exposed** | begins about half way: 42 to 58 % of the note, at most 3 s in |
| The same, with **a lot above it already** | earlier, at the director's own delay; one in three plain |
| The same, between the two | between half way and the director's delay |
| Such a note beginning a phrase | four in ten late (55 to 75 % of the note), a third with vibrato from its start, a quarter plain |
| Every other note | as the director gave it |

**The want.** Each part keeps count of how long it has sounded without vibrato. As that
grows, everything that holds a vibrato back comes down by the same factor:

    factor = 1 - 0.3 x (1 - 2^(-seconds without / 8))        1 at first, 0.85 after 8 s, towards 0.7

| What holds it back | With the factor |
|---|---|
| The delay: the director's, "half way", "late" | x the factor: half way becomes 35 % of the note in the end |
| The chance of a plain note: an accompaniment's, a covered note's, a phrase's first | x the factor |
| The director's shortest note that gets a vibrato (0.3 s; in a Baroque reading 0.5 s and a quarter note) | x the factor: after a long plain stretch a note of 0.21 s (0.35 s) gets one |

- **A note whose vibrato comes in** (the note lasts 0.2 s past its beginning) sets the count
  back to zero. Rests do not count: only sounding time without it.
- **For the third row** the director now says of each note it left plain for its shortness
  how short it was and what depth it would have had.
- **`PJ_VIB_URGE`** (0.3) and **`PJ_VIB_URGE_HALF`** (8 s).

**Saved for the higher note.** The owner, 2026-12-01, a little later:

> perhaps save the vibrato amplitude or cut amplitude to half if there is a higher (equally
> long or longer) note in the same or next bar

A line's note of 1 s or more with such a note of its own part in its bar or the next has
its vibrato at half (`PJ_VIB_SAVE`, 0.5; the least length `PJ_VIB_SAVE_FROM`). "Equally long"
is within 5 %. In the note's own bar the higher note may come before it or after; in the
next bar it comes after. The 1 s is mine: on shorter notes there is nearly always a higher
one as long within two bars, and the rule would halve most of a melody. *Measured*: 136 notes
in the piano concerto's slow movement, 29 in the symphony's, 13 in the rock ballad, none in
the pop piece.

- **How far a note accompanies:** not at all in the melody's part or for the lead singer.
  Otherwise as far as other parts sound above it: 1 with a voice above it throughout, in a
  part that plays chords; six tenths of that in a part that plays a line, which may be a
  solo under someone's figures; and 0.4 more for a note of a chord that several parts hold
  together. (The first version called every note under another part an accompaniment. That
  would have narrowed a singer under a high piano, so it was changed before any listening.)
- **What counts as above it:** the other parts' voices sounding higher than the note, as an
  average over its length, plus the kit's and the hand percussion's metal (hi-hats,
  cymbals, tambourine, cowbell, cabasa, maracas, triangle, shaker, bells), three strokes a
  second counting as one voice. Under a quarter of a voice the note is exposed; from one
  voice on there is a lot above it.
- **The shares and the limits were first figures,** chosen before any listening: the x0.65 and the
  one in three for a full accompaniment, the six tenths for a line, the three ways a phrase's first long note goes, the
  three strokes a second. The owner heard them together in six more excerpts, before and
  after (a concerto's opening and its clarinet, two of a symphony, two of a ballad), and
  with the duet of 5.4, 2026-12-01: "otherwise vibrato was good". So they stand as they
  are. They were heard as a whole, not one by one.
- **Arabic pieces** keep their own rule after this one (vibrato as an ornament).
- **`PJ_VIB_PLACE=0`:** the cue as the director gave it. `PJ_VIB_PLACE_LOG=1` lists every
  long note placed.

**What it does in five pieces** (*measured*, the planner's own count):

| Piece | Long notes from half way | Earlier or plain under what sounds above | Beginning a phrase | Accompanying notes narrower (of them plain) |
|---|---|---|---|---|
| A piano concerto's slow movement, 12 min | 26 | 0 | 8 | 2825 (760) |
| A symphony's slow movement, 9 min | 10 | 0 | 1 | 4796 (1423) |
| A Christmas oratorio's second part, 29 min | 64 | 2 | 2 | 12675 (3430) |
| A rock ballad, 4 min | 6 | 4 | 0 | 1186 (355) |
| A pop piece, 67 s | 2 | 1 | 0 | 245 (57) |

- **Short notes given a vibrato by the want:** 55, 284, 2791, 18 and 29 in the same five. The
  oratorio's many are a Baroque reading's passage notes of 0.35 to 0.5 s after eight seconds
  and more of plain playing; on so short a note the vibrato is barely in before it ends.

- **On one synth lead, before the want was added** (*measured*, the pop piece's saw alone,
  its echo off, the pitch's swing from lowest to highest in each quarter second): a phrase's last note of 2.3 s swung
  7 cents from 0.75 s on before; now it stays within 1 to 3 cents until 1.5 s and swings 6
  cents after. A covered note of 2.7 s, 11 cents in its third quarter second before, has 15
  there now. With the want, that first note's vibrato is planned from 1.00 s, not 1.17 s:
  the part had gone some seconds without.

**Checked** (*measured*): the wheel's test has 30 checks, all passing. The project's tests
`woodwinds`, `brass`, `leads`, `slurs` and `played_notes` give the same result on the build
before and after the delay was heard: 203 pass on both and the same eight fail on both
(silent notes on four winds and the like, none about vibrato). With both knobs at 0 the
planner changes no cue (by construction: nothing else reads what was added). The seven test
groups that play whole files (shakuhachi, harmonica, brass section, fretless bass, bagpipes,
accordions), run on the final build with every rule of 5.3 and 5.4 off and then on: the
same eight checks fail both ways (two of the shakuhachi's, two of the harmonica's, three of
the brass section's, and a tool that does not build), so none fails for these rules; 47
pass with the rules on, 46 with them off, the one more being a real-time margin missed on a
busy machine. (Those eight were then looked into one by one, the same day: none is the
wheel's. Five were checks gone stale and are corrected in `tools/test.py`, each with its
cause beside it; three are open, for the ear: the harmonica's slide and quick line since its
reeds were stiffened, and the brass section's loud trumpets playing flat, with its level
against one trumpet.)

**Who hears the placed delay:** the winds, the solo brass and the synth leads by this step;
the bowed strings and the lead singer as before. So the strings' and the singer's long
notes change with this rule too.

### 5.4 Step 6 as built: two lead singers' vibratos meet (2026-12-01)

Section 7 is the design. Built in `src/jazzsinger.cc` (`JazzSinger::meet`, and a wheel in the
writing of the rate line), called once for every pair of lead singers by `src/midifile.cc`.
Nothing inside the speech synthesizer's copy changed.

**Never exactly.** The owner on hearing of it, 2026-12-01:

> probably interesting where they synchronize, but perhaps they don't need to synchronize
> perfectly but as part of their phase-noisy vibrato

The lead singers' vibrato had no noise at all: a sine at a fixed rate. A first version gave
every lead singer's rate a wander of 8 % and the meeting a pull of 1.0. The owner heard three
renders of the test piece (the steady vibratos of before; wandering and not meeting;
wandering and meeting):

> half way between after and before would be the best, 'apart' is not as good

> for duet singing

That half-way version, heard by the owner the same day:

> duet-half.wav is good vibrato sync

So, as it stands, **approved by ear for duet singing** (one piece: two sopranos, a third
apart):

- **A singer with a partner in the piece:** the vibrato's rate wanders 4 % within a few
  pulses (`PJ_SINGER_VIB_WANDER`), through the same wheel, on every note with a vibrato.
- **The meeting only keeps the two near each other,** with half the pull: 0.5 where they
  find each other in the hearing, 0.75 where they are drawn before the vibratos sound.
  *Measured* in the wheel's test: within a tenth of a turn of each other 87 % of the time,
  within a fifth always, where two not drawn are so 20 % and 40 %. *Measured* from the
  sound, the same piece as below: through the last note the two are between 0.01 and 0.22
  of a turn apart.
- **A singer alone is as before,** steady (`PJ_SINGER_VIB_WANDER_SOLO`, 0): the owner's
  words were about duets, and a singer alone was not heard with a wander. *Measured*: the
  same to the bit with the knobs at 0.

**One thing differs from 7.3 and 7.4:** there, each wheel is drawn to the other. A singer
writes a phrase's whole line before it sounds and the two sing on different threads, so
neither has the other's line in hand. As built, both are drawn to **one shared wheel**,
turning at the middle of their two rates (their geometric mean) from the moment the pull
begins. Neither leads; each knows the shared wheel from the plan alone. Near it, they are
near each other.

| | |
|---|---|
| Which notes | two notes held together, each with a vibrato, with 0.5 s or more of both wavering (a vibrato counts as in 0.1 s after it begins; one that quickens, when it has its rate) |
| How often | the piece's last such pair always, one where either note ends a phrase one time in two, others one in four (`PJ_SINGER_MEET` x those; 0: never) |
| 2 s or more of both wavering | they find each other in the hearing: drawn (0.5) from when both are in |
| Less | drawn more firmly (0.75) from the two notes' joint beginning, while neither vibrato sounds yet, so that they come in together |
| The rate | each keeps its own and leans to the shared one (learn 0.5); at the pull's end what drew it eases out over 2 s |
| The angle | never set. The wheel is put at the voice's own angle, which is the sum of its rate line, and only its speed is written back, at the line's points 20 ms apart |

**Checked** (*measured*):

- **The figures below are of the first version,** with steady vibratos and a pull of 0.6;
  they show that the mechanism works. The loose version's are above.
- **In the wheel's test** (three checks for this, 33 in all): from every pair of starting angles,
  rates of 5.4 and 5.83 Hz, drawn lightly, the two are within a twentieth of a turn of each
  other after 1.2 s on average and 2.1 s at the latest; firmly, 0.8 s and 1.4 s.
- **From the sound,** on a small piece written for it (two sopranos, a third apart, the last
  note held 7.6 s; each voice rendered alone with the other turned down, its pitch tracked,
  the vibrato's phase read from the 4 to 8 Hz band of the track): without the meeting the
  two vibratos stay 0.40 to 0.30 of a turn apart through the note. With it they are 0.40
  apart when the pull begins and within 0.08 from half a second later.
- **A shorter shared note** in the same piece (1.7 s) has too little vibrato in the upper
  voice to measure from the sound; by the wheels' own account both are within 0.04 of a
  turn of the shared wheel when the vibratos come in.
- **One singer alone** is the same to the bit as before, and so are two with
  `PJ_SINGER_VIB_WANDER=0` and `PJ_SINGER_MEET=0`.
- **Seen on the way:** in that piece the mix's highest sample is 1.4 dB higher with the two
  vibratos in step, so the whole piece comes out that much lower. One piece; not looked into.

**Not built from section 7:** the two widths brought together for the shared note (7.3), and
the leans kept from one meeting to the next (7.5). `PJ_SINGER_MEET_LOG=1` prints each
singer's distance from the shared wheel.

## 6. Limits

1. **Free stays the default.** Sync is a special case asked for by a plan with a reason.
2. **The wheel decides nothing.** Whether a note wavers, how wide, from when: the plan's.
3. **No units inside.** If cents appear in the wheel, something has been put in the wrong
   layer.
4. **One wheel a body.** Two wheels in one player want a reason: two things that really
   move apart.
5. **Machines keep their physics.**
6. **Every amount is chosen on its own merit:** the bodies' wanders, the pulls and the
   learning above are starting values from what is built and from the prototype, for the
   ear to refine.

## 7. Two singers in step

The owner, 2026-12-01:

> it can be fun when two singers lock their vibratos

So one question this document left open has an answer for one case: yes, for two singers,
and as an event, not a habit. This section says what the two do today, what the lock does
to the sound, how two wheels do it, and when. Figures marked *measured* are from the
prototype's second test, `duet.cc`: pairs of wheels at 5.4 and 5.7 Hz unless said, started
at any angle.

### 7.1 Today

- **A lead singer's vibrato** is a sine inside the voice: 5.4 Hz (`PJ_SINGER_VIB_HZ`), 1.08
  times that outside scat, times the director's rate cue; 30 cents (`PJ_SINGER_VIB`). It has
  no wander of its own. Four notes in ten with the time for it begin at 0.7 of the rate.
- **Its angle is the sum of its rate line.** The voice is given a width and a rate every
  20 ms and adds the rate up, also while the width is zero. A new voice is made for each
  phrase, so the angle starts from zero at the phrase's first sample.
- **So two lead singers** on a shared note stand at whatever angle their two phrases'
  beginnings and rate lines left between them. With equal rates they keep that accident for
  the whole note. With 5.4 against 5.83 Hz they pass each other once every 2.3 s
  (*computed*). Nothing draws one to the other: each knows the other's notes, for the tuning,
  and not the other's vibrato.
- **Choir singers** have each a rate within 8 % of the section's and start anywhere. Apart by
  design, and a full choir stays so (`Vibrato.md` 7).

### 7.2 What the lock does to the sound

The interval between two voices wavers by the difference of their two waves. With a width of
w each (*computed*, and the last line *measured*):

| The two vibratos | The interval swings by | At 30 cents each |
|---|---|---|
| in step, the same width | nothing: both move, the interval stands | 0 |
| in step, widths of 30 and 40 cents | the widths' difference | 10 cents either way |
| a quarter turn apart | 1.41 w | 42 |
| half a turn apart | 2 w | 60 |
| free, over all angles | 1.41 times one voice's, on average; *measured* 1.43 | |

- **What is heard:** a third or a sixth stops shimmering and stands still inside one shared
  wave. The two sound as a duo and no longer as two soloists.
- **In a unison or an octave** the two fuse into one larger voice.
- **The loudness** that wavers with each vibrato adds up when they are in step and evens out
  when they are not: the chord swells as one voice (`Vibrato.md` 7).
- **Singers do this.** A study of blended duets found moments of high agreement of the
  vibratos' angles between choral singers, and a study of a quartet some synchrony between
  the parts (7.6; only the search's summaries of them were read).

### 7.3 How: each wheel drawn to the other

Each singer's wheel takes the other's odometer as its target (2.7), with learning, so the two
meet near the middle of their own rates: 5.53 Hz for 5.4 and 5.7 (*measured*).

**How hard, and how steady** (*measured*, 200 pairs, learning 0.5). "In step": within a tenth
of a turn and staying so for three turns. The last column is the interval's swing against
one voice's.

| Their wander | Pull | In step by 1 s | By 2 s | Half of the pairs by | In step, of the time after | The interval |
|---|---|---|---|---|---|---|
| full | none | 6 %, by chance | 10 % | | 1 % | 1.44 |
| full | 0.3 | 22 % | 38 % | 2.8 s | 6 % | 1.10 |
| full | 0.6 | 42 % | 68 % | 1.3 s | 15 % | 0.85 |
| full | 1.5 | 91 % | 98 % | 0.23 s | 65 % | 0.47 |
| full | 3.0 | all | all | 0.13 s | 99 % | 0.34 |
| a third | 0.3 | 66 % | 92 % | 0.75 s | 66 % | 0.40 |
| a third | 0.6 | 94 % | all | 0.33 s | 96 % | 0.26 |
| a third | 1.5 | all | all | 0.15 s | all | 0.15 |
| none: today's lead singers | 0.6 | 99 % | all | 0.19 s | all | nothing |

- **Two free voices are not held by a light pull,** as with the beat (check 2).
- **A strong pull is a lurch.** A quarter turn apart, the pull bends each rate by
  pull / 2 pi: 5 % at 0.3, 10 % at 0.6, 16 % at 1.0, 24 % at 1.5 (*computed*). A voice's own
  wander is 15 %. So up to about 0.6 the catching up stays inside what a voice does anyway.
- **The pull comes in, it is not switched on.** Found when the wheel was built: a pull set
  at a stroke changed the rate by up to 10 % in one step, and so did letting go. The pull
  now eases in over 0.3 s (`ease`), and on letting go what drew the wheel eases out with the
  lean: the rate moves by 0.3 % at most at that step (*measured*). The tables here are with
  the easing; without it the pairs were in step about 0.2 s sooner.
- **So: a light pull, and two voices that grow steadier as they come into step.** That is
  listening.

**Finding each other** (*measured*, 400 pairs). The wander eases from full to a third by how
near the two have lately been:

    near   += dt / 0.5 s x (max(0, cos(2 pi x err)) - near)
    wander  = 1 - 2/3 x near x near

| Pull | In step by 1 s | By 2 s | By 3 s | Half by | Three in four by | In step, of the time after | The interval |
|---|---|---|---|---|---|---|---|
| 0.3 | 29 % | 53 % | 68 % | 1.9 s | 3.7 s | 32 % | 0.74 |
| 0.45 | 42 % | 72 % | 86 % | 1.3 s | 2.2 s | 59 % | 0.50 |
| 0.6 | 55 % | 82 % | 94 % | 0.9 s | 1.7 s | 81 % | 0.36 |
| 1.0 | 78 % | 98 % | all | 0.56 s | 0.9 s | 98 % | 0.22 |

- **Starting value: 0.6.** Half of the pairs are in step within 0.9 s, five turns; three in
  four within 1.7 s; then they are in step four fifths of the time, and the interval's
  swing is a quarter of the free one's.
- **0.3 on a very long note** is two voices drifting in and out.
- **The steadying is the plan's,** through the `wander` the step already takes. The wheel
  needs nothing new for it.

**Three ways through a shared note** **[new]**:

| | What happens | What is heard |
|---|---|---|
| Finding each other | both vibratos are in and apart; they are drawn together over a second | the interval's shimmer slows and stops: the event |
| In step from the start | the later singer's wheel is set to the other's angle while its own bloom is still at zero, where no setting can be heard; then the pull holds it | the note blooms as one |
| Free | nothing | most notes |

**Letting go** (*measured*): with the pull taken away after 4 s in step and the wander full
again, the two are a quarter turn apart after 0.5 s (half of the pairs). The lean eases out
over `forget`; six seconds later the rates are 5.42 and 5.67, their own. So a lock lasts as
long as it is held: it is held to the note's end.

**When one follows** (*measured*): the second drawn to the first only needs twice the pull
for the same hold. At the full wander a pull of 1.5 keeps them in step 22 % of the time where
each to the other gives 65 %; 3.0 gives 64 % against 99 %. For a tune and its harmony the
pull can be shared unequally, most of it the harmony's; that middle was not measured.

**The widths.** The interval stands only as far as the two widths agree in cents (7.2). The
wheel has no units, so this is the plan's: both widths brought towards each other for the
note. Each voice's own wander of width, 20 %, leaves a floor: a swing of 0.20 with it and
0.12 without, at a hold firm enough that the angle's share is small (*measured*). Today's
lead singers have none.

**How far apart their own rates may be** (*measured*, pull 1.5, wander 0.6): with learning,
in step 98 % of the time from equal rates up to 22 % apart; without it 86 % at 7 % apart and
47 % at 22 %.

**What this found in the wheel** (*measured*):

- **The lean's law.** Growing by the speed of the moment, the two leans' middle had walked to
  -2.3 % after 30 s, with a spread of 1.6 %: the pair slowed, by chance and a little by rule.
  Growing by the wheel's own rate: +0.2 %, spread 0.2 %. The law in 2.7 is the second.
- **In step the pair runs a little under the middle** of the two rates: 5.53 against 5.55 Hz
  at the settings above, 5.47 at a pull of 3 with the full wander. A voice running ahead is
  held back in proportion to its speed. Small, and left.

### 7.4 For the lead singers: nothing inside the voice

The voice's angle is the sum of its rate line (7.1). The wheel's sync draws the speed and
never the angle (2.7). So the two fit as they are:

1. Whoever writes the two singers' lines runs two wheels through the shared note.
2. Each wheel's speed is written into its singer's rate line, at the line's own points:
   nine a turn at 5.4 Hz (*computed*).
3. The wheel's odometer is added up as the voice will add it, from the phrase's first
   sample and along straight lines between the points, so it is the voice's own angle.

- **No change in the speech synthesizer's copy,** so nothing for its `CHANGES.md`.
- **What it needs:** the two lines written together, or the second with the first in hand.
  Today each singer writes its own. And each phrase's place in the song known to a few
  milliseconds: a tenth of a turn is 18 ms at 5.4 Hz (*computed*).
- **What stays:** the cue's rate and the quickening. The wheel's own rate is what the line
  would have said.
- **It would be exact.** With no wander the two are in step within a turn or two (half of
  the pairs by 0.2 s, nearly all by 1 s) and stay so to the last place (the table's last row; the same for 5.4 against 5.83 Hz). That may be
  two voices as one machine. Whether the lead singer's vibrato gets a body's wander is a
  separate thing to hear; it would come through the same rate line.

**Other pairs.** Two choir seats, once the choir's singers are on wheels (step 3 of
section 5). Two soloists of any kind, a flute and a voice, two violins, through the board
(2.8). The owner's sentence is about singers, so it begins there.

### 7.5 When: the plan's

| Condition | Starting value |
|---|---|
| Two singers hold notes together, both vibratos in | both blooms past half |
| Enough shared wavering left to find each other | 2 s: three pairs in four are in step by 1.7 s (7.3) |
| ... or to bloom in step | 0.5 s after the later bloom |
| A start that quickens | waited for: the pull begins when the rate is reached |
| Neither note is sung straight by its style or its cue | a vibrato is never brought in for the lock's sake |

**How often.** "It can be fun" is an event. Proposed, drawn with `Rng` from the piece's seed:

| Where | Tried |
|---|---|
| The piece's last shared held note | always |
| A phrase's last shared note | one time in two |
| Elsewhere | one in four |

- **Which way in:** finding each other where there are 2 s or more; in step from the start
  where the note is shorter.
- **The second time is easier** if the leans are kept between a phrase's notes: the two
  rates have already met.
- **The plan says so:** `sync` names the partner, `why` says "the phrase's last note, with
  the alto".
- **The long note's shape** (`Lines.md` 5.2) holds the level until a vibrato has been in for
  a few cycles. For a pair finding each other, whether the swell waits for the lock too is
  for the ear.

### 7.6 Sources

Found by one search on 2026-12-01. Only the search's summaries were read, none of the works
themselves.

- G. Acosta Martínez, a doctoral thesis on vibrato in blended duet singing, 2025:
  https://etheses.whiterose.ac.uk/id/eprint/38143/
- A study of vibrato in a student quartet singing for blend:
  https://eprints.whiterose.ac.uk/108367/1
- A dissertation on paired singers' vibrato widths, 2014:
  https://digital.lib.washington.edu/researchworks/bitstreams/6f97da25-1c1e-446c-988b-82c2f98b863c/download

## 8. To decide, and open for the ear

- **Step 5:** the owner on the first pair, a pop piece's excerpt, 2026-12-01: "pop-after is
  more interesting"; and on the same excerpt with the want in: "is nice". So the delay heard,
  the placing and the want stand, on a synth lead's long notes. And on six more excerpts
  (a concerto, a symphony, a ballad) with the duet, the same day: "otherwise vibrato was
  good". So the rest of 5.3 stands too, heard as a whole: the director's delay on winds and
  synth leads, "about half way" on an exposed long note, the accompaniment's share (down to
  x0.65, up to one note in three plain), the saving before a higher note, the three ways of
  a phrase's first long note, what counts as a lot above a note. None of these was judged
  on its own; each can still be refined.
- **"With vibrato from its start"** is a delay of 0.02 s and the wheel's usual rise, so it is
  half in at 0.2 s. A note that begins already swinging at full width would need the rise
  given too.
- **Step 6** (5.4): the half-way setting the owner asked for (4 %, a pull of 0.5) was heard
  2026-12-01: "duet-half.wav is good vibrato sync". Still open: how often the two meet in a
  real piece, and whether a singer alone should have a wander too (now none).
- **The saving rule's least length** of 1 s (5.3), and whether a higher note earlier in the
  same bar should count as it does now.
- **Whether a locked vibrato is wanted on people:** answered for one case on 2026-12-01, two
  singers, as an event (section 7). Leaning to the tempo, and other pairs, are still open.
- **How often two singers find each other.** Section 7.5 proposes: the piece's last shared
  note always, a phrase's last shared note one time in two, elsewhere one in four.
- **Whether today's lead singers, who have no wander, lock too exactly** to sound like two
  people (7.4), and so whether the lead singer's vibrato should get a body's wander first.
- **Finding each other, or in step from the note's start:** which is the fun (7.3).
- **How far the two widths are brought together** for the shared note (7.3): all the way
  makes the interval stand still; part of the way leaves a little life in it.
- **Half a turn apart on purpose:** the interval breathes at twice the width while its
  middle stands. Possible with `offset`; not proposed.
- **The pitch true on the beat, or the top on the beat,** for a singer leaning to the tempo.
- **How steady a person becomes when keeping to the beat:** a third of the wander is the
  prototype's figure for what holds, not a heard one.
- **Whether a hand's six strings should be one wheel.** Today each string has its phase and
  only a lone note wavers, so nothing is heard of the difference yet.
- **The synth voice:** decided by building it (5.2): the circuit's body is a setting of this
  wheel.
- **Where the vibraphone's shaft belongs:** it works, is planned, and has a law of its own.
- **Trills, rolls and the shaken bow on a wheel's clock:** a later thought, once the wheel
  is in.
