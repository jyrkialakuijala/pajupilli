# The singer: design

(All the singing documents and how they fit together: [Singing.md](Singing.md).)

The owner, 2026-12-06: "read singing related documents and build a design for a singer that can perform all the
different style and genres -- my preference would be that it would be ODE-based, but you can choose other
models/architectures if you need -- I'm looking for elegance, flexibility and extentibility, I plan to keep extending
and tweaking the design for a very long time".

This is step 3 of the owner's process (requirements, then the design, then the architecture and the code). It is a
design: what the singer is made of and how the parts meet. It names no classes and changes no code.

**What it was drawn from.** SingerRequirements.md (round 1), SingingODE.md, SingingDesignIdeas.md and
PracticingSinging.md read whole; the eleven large documents (styles, techniques, ornaments, vibrato, breathing, voice
profiles, languages, the three reviews) through digests made for this design, each from a complete reading; the
singer's code, puhuja, the director, the breath planner and the pocket equation as they stand today.

**Marks.** **[O]** the owner's decision, kept. **[R: x]** answers requirement or review item x. **[D]** this design's
decision, for the owner to confirm. **[A]** an assumption or a first number, to be measured or heard. The per-style
documents are unverified drafts ("for round 2"); every number taken from them is a prior, not a measurement.

## 1. The design on one page

**One sentence.** The singer is one dynamical system: a state that moves with inertia, pulled by timed *gestures*,
between written *jumps*; what the gestures are is decided by a *reading* of the piece, what the pulls mean for the
body is a practised *technique*, and everything that differs between voices, languages and styles is *data*.

**Five ideas carry it.**

1. **One equation form on three clocks.** Every quantity the singer has is a *row*: a second-order follower with its
   own time constant. The rows live on three clocks: *the line* (what the singer means: about 25 rows, phrase and
   note scale), *the body* (lungs, larynx, mouth: about 20 rows, 10-300 ms) and *the physics* (puhuja's folds and
   tract, 48 kHz). The line is the owner's 25-dimensional phrasing equation. Nothing restarts at a note.
2. **Everything that happens is a gesture.** A consonant, a note's pitch, a hairpin, an accent, a scoop, a kobushi, a
   breath, a "sotto voce": each is a pull on some rows over a stretch of time, with a strength and a stiffness. They
   all go into one *gesture score*. Adding an ornament, a score word or a sound of a language adds gestures, not code.
3. **What is not smooth is still in the equation.** Three devices, no more: a *jump* (a written subito resets a row
   at once), a *two-well row* (the register is a ball in a landscape with two valleys: a trained singer flattens the
   ridge, a yodeller keeps it and kicks the ball over) and an *oscillator* (vibrato, trill, tahrir, andolan, the
   powwow pulse: one oscillator kind, the vibrato wheel that is built already, with different shapes and rates).
4. **Choices are made in the reading, not by couplings.** Where a phrase goes, which breath is taken, whether an
   ornament is allowed: discrete decisions of a *reading* layer above the equation. The equation does continuity,
   coupling and the body. The two meet in *rehearsal*: the equation is run silently, what it cannot do (air, reach,
   time) goes back to the reading, and only then is the piece sung.
5. **Styles are data on a cascade.** The human voice, then a voice (a body), a school (a technique), a language, a
   tradition, a style, a persona, the piece, a passage: each a sparse set of overrides of the one before. The code
   knows no style's name. A new style is a text file; a hybrid is two files blended.

```
 score, lyrics, MIDI                                           the other parts, the director
        |                                                               |
   [1 the score contract] ---- every mark, with its kind and extent ----+
        |                                                               |
   [2 the reading]  goals, focus, licence, ornaments, breaths, time, tuning, who leads     <---+
        |                                                                                      |
   [3 the gesture score]  one timeline: words, notes, marks, ornaments, breaths, events        | rehearsal:
        |                                                                                      | what cannot
   [4 the line]   ~25 rows, 5 ms   what the singer means   (the phrasing equation)             | be done
        |                                                                                      | goes back
   [5 the technique]  practised map: what "f, dark, ringing, on A4, on [o]" asks of the body   |
        |                                                                                      |
   [6 the body]   ~20 rows, 1 ms   lungs, folds' setting, larynx, mouth   ---------------------+
        |
   [7 the voice]  puhuja: folds and tract, 48 kHz        (the choir's lighter tract: the same rows above it)
        |
   [8 the capture]  radiation, directivity, the microphone's near field
        |
   [9 the channel]  per style: none, or clip gain, EQ, compressors, de-esser, tuner, sends
        |
   [10 the room]
```

**Why an equation, still.** The requirements' two worst hazards are flat expression and discontinuity (H1, H2). Both
are failures of memory: a note that does not know the last one. A state with inertia cannot have them. The
reviews' corrections (a reading layer, jumps, landing points, licence) do not weaken the equation; they say what it
must not be asked to do. The alternatives are at the end (section 16).

## 2. The layers

Each layer talks to its neighbours only. Each can be run and tested alone.

| # | layer | its one job | in | out | causal? |
|---|---|---|---|---|---|
| 1 | score contract | lose nothing the file says | MusicXML, MIDI, .kar | marks with kind, extent, source | - |
| 2 | reading | decide | marks, harmony, form, text, style data | the plan | no: reads the whole piece |
| 3 | gesture score | one timeline | the plan, the words | gestures and jumps | - |
| 4 | line | mean it, continuously | gestures on line rows | line rows over time | planned (section 3.3) |
| 5 | technique | know how | line rows, pitch, vowel | targets for body rows | a table |
| 6 | body | do it, at muscle speed | targets, word gestures | controls over time | yes |
| 7 | voice | sound | controls, segments with times | pressure, flow, noise | yes |
| 8 | capture | be heard from somewhere | the voice's outputs, distance, facing | dry stem | yes |
| 9 | channel | the engineer | dry stem, tags | channel output | yes |
| 10 | room | the space | channel output or the radiated voice | the mix | yes |

- **The reading decides; the line never does.** The composers' review asked for this by name [R: K6, P1-R29]: the
  equation "is not asked to make musical choices through its couplings".
- **The technique is the only way to the body** [R: idea 4]. No layer above sets a puhuja control. A style asks for
  "more ring"; the technique knows what ring is for this voice at this pitch.
- **The voice makes sound and nothing else.** No compressor, no level trim after the fact, no resonator bank laid
  over the tract. Today's post-puhuja corrections (the level gain toward a target, the 3f0 and 5f0 resonators, the
  12-TET resonators, the compressor) become what they stand for: practised technique (5), the tract's own shape (7),
  or the channel (9).
- **One singer class, many seats** [R: idea 6]. Lead, harmony singer, double, choir seat: the same layers 2-8 with a
  different voice, persona, role and seat. The lead sings through puhuja; a choir seat through the choir's light
  tract, in real time. The rows above the voice are the same, so what the lead learns the choir has.

## 3. The equation

### 3.1 A row

A row is one quantity of the singer, declared once, in one table, in musical or bodily words:

- its name, unit and range;
- its clock (line or body);
- its time constant tau and damping zeta (1 = no overshoot; under 1 = a small overshoot);
- its speed limits, up and down, where the body has them;
- its rest value (where it goes when nothing pulls);
- its noise (size and time scale), on its own random stream;
- whether it may jump.

Adding a row is adding a line to that table. The integrator, the trace, the knobs and the tests take every row from
it. **[D]**

### 3.2 How a row moves

Between jumps every row obeys the same equation:

    tau^2 x'' + 2 zeta tau x' + x = x*(t) + c(x, t) + n(t)

- **x\*** is the target, blended from the gestures active on the row (3.3).
- **c** is the couplings from other rows (3.7).
- **n** is the row's own small wander (3.8).

A hairpin is then a smooth S, never a ramp with corners. With zeta a little under 1 an arrival overshoots slightly
(the practised "aimed past the note" comes out of the pitch row's damping, not a rule).

### 3.3 Gestures

A gesture is: the rows it acts on, a target for each (a value, or a short path), a window in time, a strength
alpha and a stiffness (its own tau). While it is active its activation a(t) rises smoothly to 1 and falls again.
The row's target and stiffness are the blend of the rest value and the active gestures:

    k_g = 1 / tau_g^2,     r = max(0, 1 - sum_g a_g alpha_g)
    x* = (r k_N N + sum_g a_g alpha_g k_g T_g) / (r k_N + sum_g a_g alpha_g k_g)
    1/tau^2 = (r k_N + sum_g a_g alpha_g k_g) / (r + sum_g a_g alpha_g)

Each pull is a spring of its own stiffness toward its own target, and the row feels their sum. N is the rest value;
it takes the share r the gestures leave: all of the row when none is active, none under a gesture of strength 1 (so
a gesture's target and speed are its own), part under a weaker one. This is the task dynamics of articulatory
phonology (Saltzman and Munhall), taken from speech and used for everything. (As built, src/singline.cc. The first
draft blended the targets by strength alone, with a fixed weight for the rest value: a slow gesture then began at
the rest value's speed.)

- **Overlap is blending.** Two gestures on one row share it by strength: coarticulation for consonants, and the same
  for an accent inside a crescendo.
- **Speed is the gesture's own.** A meend and a snapped grace are the same kind of gesture with a different tau: one
  mechanism spans "measured over seconds" (dhrupad) to "well under 100 ms" (the rockabilly hiccup).
- **Preparation is not a second parameter.** A critically damped row arrives 2 zeta tau after its target moved. So a
  gesture's window opens 2 zeta tau early, times a *preparation* factor: 1 arrives on time, 0 starts on time and
  arrives late, above 1 arrives early. The singer "prepares the upper note's vowel on the lower one" [R: P7] because
  the jaw's tau is longer than the folds'. **[D]**
- **A hairpin's start is not moved earlier** [R: P1-R6]. A written hairpin's gesture spans exactly what is written;
  the lead only settles its arrival.
- **Every gesture carries its origin:** the score mark it came from, or the convention, or the licence that allowed
  it, or the improvisation. The trace (section 13) and the "never adds" tests read the origin. A singer that honoured
  a mark can show it; a singer that added a scoop can be asked who allowed it.

**Where gestures come from.** One score, five sources:
1. the words: consonants, vowels, glottal and velum gestures, lexical tones (section 8);
2. the notes: a pitch target per note, in the piece's tuning (4.4);
3. the marks: dynamics, hairpins, accents, articulation, expression words (section 6.1's dictionary);
4. the reading: phrase goals, the focus, emphasis, breaths, agogics, ornaments, vibrato placement (section 6);
5. the ensemble: shared cut-offs and breaths, a lead to follow (section 10).

### 3.4 Jumps

A jump sets a row (and its speed) at an instant, with no lead and no inertia. The composers' review found the old
notes smoothed what is written abrupt [R: K6, H27, P1-R30].

- **Subito p, fp, sfz:** the line L jumps by the difference of the marks; nothing falls in the 300 ms before; the
  change is within 80 ms (the body's own speed is the only rounding) [R: P1-R5]. An fp is a jump up and a gesture
  down (p within 150 ms).
- **Senza vibrato from a beat:** the vibrato's urge jumps under zero (3.6).
- **A caesura:** the singer's clock stops (3.9).
- **A change of character** (Erlkönig's four voices, a quotation): the colour rows jump to the character's palette
  [R: K11].
- **A style change at a section** (recitative to aria): the cascade's values switch, the rows move to the new rest
  values at their own speed unless marked sudden [R: K7].

Any row may be declared jumpable. What may *cause* a jump is a closed list in the reading: a written mark, a
character, a section, a register flip. Couplings never jump.

### 3.5 Two-well rows: the register

Some things have two states and a way between them. They stay in the equation as a row with a landscape:

    tau m' = (m* - m) - b dW/dm + kicks + n,       W(m) = m^2 (1 - m)^2

m is the mechanism coordinate: 0 the thick fold (chest, M1), 1 the thin (head and falsetto, M2). m\* is where the
pitch, the loudness and the wanted weight would put it.

- **b = 0: the mix.** The row follows m\* smoothly: a trained voice, no break across the passaggio [R: S6, T3].
- **b large: two valleys.** The row stays in one until m\* has gone far past the middle, then drops into the other:
  a break, and at a different note going up than coming down (the hysteresis of a real voice) [R: idea 42].
- **A flip is a kick.** A yodel, a country cry break, a pop flip, a hiccup: a gesture kicks m over the ridge at a
  chosen instant. The interval and the vowel change that go with it are gestures on the pitch and the tract at the
  same instant (the yodel's chest vowels a, o, u against falsetto i, y, e) [R: T8, T14].
- **A crack is noise near the ridge.** An untrained or tired voice has a ridge and a wandering m\*: it cracks where
  such a voice does. A style that keeps its cracks (emo, old-time) keeps b and the noise.

So "passaggio management as a skill" [R: idea 43] is the shape of one landscape: b by the school and the persona's
skill. The same form serves fry (M0) below and whistle (M3) above with their own wells. The physical folds may add
their own hysteresis; the row then leads the fold controls and the physics does the rest (section 12).

### 3.6 Oscillators

Vibrato is not a sine added to the pitch. It is an oscillator with a life, and pajupilli has it: the vibrato wheel
(src/vibwheel.h, VibratoWheel.md), built, heard and kept. The design keeps the wheel as it is and gives it its place
in the equation:

    phi' = 2 pi r                                 the phase: the wheel's rim and odometer; never jumps
    tau_r r' = r* - r + pulls                     the rate: the body's wander, and the pull of a partner or a beat
    tau_a a' = a* - a                             the extent: the wheel's bloom (from, rise, curve) and its tail
    out = a s(phi)                                s: the wheel's cam (centre, skew, dwell, squareness), zero mean

What the design adds to the wheel **[D]**:

- **The urge is a row** (mu, line row 17). The wheel has a "want" already (the suppression threshold falling 30 %
  with a half-time of 8 s: a vibrato held back wants out) [R: P3]. As a row it has one equation: it rises with the
  phrase's tension, with the time a note has been held, with having been held back; the reading pulls it down under
  shimmer, in an accompaniment, on notes saved for a higher one to come. The bloom begins when the urge crosses
  zero, and a* follows the urge. A jazz tail vibrato is an urge that turns positive late; "senza vibrato" is an urge
  held under zero; the approved placement (a long exposed note's vibrato starting at 42-58 % of the note) is the
  reading's gesture on the urge.
- **The output goes to several rows at once,** by the oscillation's *mode* (the wheel's lagged taps): pitch, the
  breathing muscles' pressure, the adduction, the register's kick, a tract row. A vibrato is mostly pitch with some
  pressure, so the level and the brightness move with it as a real one's do [R: idea 65]; the amplitude swing as the
  partials cross the formants comes from the physics.
- **Two ways to aim.** "Centre plus or minus cents" (vibrato), or "between pitch A and pitch B" in steps of the
  piece's tuning (a trill, a gamak, kampita, the Ethiopian wobble between mode tones). The second is the pitch row's
  target switching; the row's own inertia rounds it.
- **A tremor share.** Part of the oscillation can be band-limited noise (2-12 Hz) instead of the periodic wheel: the
  emotional tremble, the lament, the old voice, tsuyogin's uneven waver. The style documents: "modeling it as a
  steady oscillation would be wrong".
- **A count.** An oscillation may stop after N cycles (the counted yuri, "two or three cycles" on a blues word).
- **The shape has zero mean and a whole period,** so an oscillation never shifts the note or its length (the
  project's waveform rule). A one-sided oscillation (andolan reaching from below) is the cam's explicit centre.
- **Pulls, never jumps:** toward a duet partner (the approved meeting: 4 % wander, pull 0.5), toward a subdivision of
  the beat (gamak at the taan's subdivision, the beads against the clapper, the powwow pulse with or against the
  drum), toward the note's onset (a trill that starts on the beat). None of the 267 styles describes a sung
  vibrato whose own rate is locked to the beat; the default stays free.

**One kind, many oscillations.** What the composers called "oscillations that are not vibrato" [R: K15, L15] are
further wheels, each with its own mode, cam, rate and placement rule. Several can exist; they compete (an ornament's
activity pushes the vibrato's urge down), so a continuous vibrato never runs under an andolan. The kinds and their
numbers are in 4.6.

### 3.7 Couplings

A coupling is one entry of a sparse table: from a row, to a row, a gain, sometimes a curve. Three classes, kept
apart because they change for different reasons **[D]**:

- **Physical** (the voice's, fixed): pressure pulls the pitch up; low air raises the cost of pressure; a wide vibrato
  moves the level. Measured once per voice.
- **Technical** (the school's): how much the larynx rises with effort; whether the folds' closure follows loudness
  (classical) or is held high whatever the level (country, Bulgarian); how the mouth opens with pitch.
- **Manner** (the style's): louder means brighter and more forward (opera) or louder means further from the
  microphone (crooner); tension leans the time ahead or behind; emphasis takes the vibrato away for a moment.

The voice profiles show why the classes matter: "closure rises with loudness" holds in most styles and is false in
several. A coupling that is physics cannot be changed by a style; one that is manner cannot be measured on a voice.

The couplings of SingingODE.md section 4 all stay, each now in its class. Two from the brainstorm are added because
they come nearly free: **the Lombard push** (the band's level in 0.5-4 kHz at the singer's place raises effort and
ring; strong in rock and gospel, small in classical and with in-ears) [R: EN10], and **fatigue** (a slow row that
lowers the support's ceiling over a long piece and recovers in rests) [R: idea 38].

### 3.8 The singer's own variation

Each row has a slow, small wander (an Ornstein-Uhlenbeck term), from `Rng` on its own stream:
`streamSeed(Stream::kSinging..., singer, row)` with entries appended to src/streams.h. It is the smallest term
[R: F7]: two verses differ by their words and their place in the form first (section 6.5), by the wander last. Two
renders of one piece are identical.

### 3.9 The singer's clock

Time is a row too. The singer has a place in the score, psi, and a lean D against the reference (the band's time,
the conductor's, or nobody's):

    D'' + 2 zeta w D' + w^2 (D - D*) = 0,        w = w(t)

- **D\* is the manner's lean:** behind the beat (swing ballad, reggae +20 to +60 ms), ahead (bebop, bluegrass), with
  the tension (ahead into a goal, behind after it), from the style and the reading.
- **Landing points are stiffness, not a second mechanism.** Free between the structural points and exact on them
  [R: K8, L8]: toward a landing point (a phrase end, khayal's sam, the clave's stroke, the gong's seleh, a band hit)
  w rises and D\* goes to the point's own offset. A swing ballad floats 150-300 ms mid-phrase and lands within 30 ms.
- **Agogics are clock gestures.** A stressed note is lengthened by a few percent and the time is given back within
  the bar; a phrase end slows; a breath takes time from the note before it. Each is a short gesture on the clock's
  rate with a budget per bar, apart from the slow lean [R: P1-R18]. The written rhythm is protected: a rehearsal check
  keeps dotted ratios within 10 % and triplets apart from swung eighths [R: H27].
- **Who leads is the reference's direction** [R: K6, P1-R9]. Where the conductor or the band leads, the singer leans
  against their time (the pocket equation's P is this lean today). In recitative, colla voce, a piacere, a cadenza:
  the singer's clock is solved first and the accompaniment's time is derived from it, never ahead of the voice. In a
  Lied the two are coupled both ways, as the pocket equation couples bassist and drummer.
- **No reference at all:** chant, alap, sean-nós, the long song. The clock runs on the text's own rhythm (puhuja can
  speak the line: its durations, stretched by the style, are the notes' [R: idea 102]) and on the breath, which in
  these styles is "the unit of form".

### 3.10 Running it

- **Planned, not live** [O: SingingODE.md 6]. The whole part is integrated before it is sung; the singer has
  rehearsed.
- **The line steps at 5 ms, the body at 1 ms.** Each row takes the exact step of its own second-order equation for a
  target held over the step, with the couplings read from the step before. That is stable for any stiffness and any
  step, so a stiff gesture cannot blow up the integration. A six-minute song is 360 000 body steps of about 20 rows:
  nothing next to the voice. **[D]**
- **The body's controls reach the voice per sample,** interpolated (puhuja's expression line is read per sample
  already).
- **The choir's seats run the same rows causally** at their 16-sample control step, in real time: no rehearsal, the
  line from the section's shared plan.

## 4. The state

### 4.1 The line: what the singer means

About 25 rows, the owner's phrasing equation. Named in a musician's words, so a style file can be read by one
[R: idea 9]. The palette (rows 5-14) is the same for every voice: a bass and a soprano both have "ring".

| # | row | meaning | range | tau | notes |
|---|---|---|---|---|---|
| | **the line** | | | | |
| 1 | L, L' | the dynamic meant: the hairpins | pppp 0 .. ffff 1 | phrase scale; jumps | a manner, not a level (5.2) |
| 2 | T | tension toward the phrase's goal | 0 .. 1 | 0.5-2 s | driven by the part's focus |
| 3 | W | emphasis: a syllable's or an accent's push | 0 .. 1 | up at once, down 0.15-0.3 s | the whole voice leans |
| 4 | H | heat: the piece's own build | 0 .. 1 | 10 s - minutes | tarab, a gospel vamp, a last chorus |
| | **the palette** | | | | |
| 5 | weight | thick to thin fold: chest to head | 0 .. 1 | 80-150 ms | feeds the register's m\* |
| 6 | air | breath in the tone | 0 .. 1 | 50-100 ms | a pop pp; never in a classical one |
| 7 | press | flow to pressed | -1 .. 1 | 20-40 ms | not the same as loud |
| 8 | ring | the singer's formant; twang | 0 .. 1 | 100-200 ms | two flavours by the school |
| 9 | depth | covered and dark to bright and high | -1 .. 1 | 150-300 ms | the larynx and the pharynx |
| 10 | open | the mouth: megaphone to closed | 0 .. 1 | 60-100 ms | with the formant strategy |
| 11 | nasal | the nose as a colour | 0 .. 1 | 50-100 ms | on top of the language's own nasals |
| 12 | grit | roughness, the false folds | 0 .. 1 | 50-150 ms | none, on peaks, sustained, the whole sound |
| 13 | cry | the tilt: sob, cry, a weeping tone | 0 .. 1 | 60-120 ms | with gestures for the sob itself |
| 14 | speech | sung to spoken | 0 .. 1 | 100-300 ms | parlando, Sprechstimme, rap (4.4) |
| | **pitch and oscillation** | | | | |
| 15 | p, p' | the pitch against the tuned note | cents | 30-60 ms, by the gesture | 4.4 |
| 16 | join | how notes connect: detached, legato, carried | -1 .. 1 | 100 ms | portamento is a style's choice |
| 17 | mu | the vibrato's urge | -1 .. 1 | 0.2-0.5 s; jumps | 3.6 |
| 18 | a (phi, r) | the vibrato's extent, phase and rate | cents, rad, Hz | 3.6 | further oscillators as called |
| | **articulation** | | | | |
| 19 | K | consonant energy | 0 .. 1 | 0.1-0.2 s | tied to L: balanced end consonants |
| 20 | Z | ornament activity | 0 .. 1 | 50-100 ms | takes from the vibrato |
| | **time and breath** | | | | |
| 21 | D, D' | the lean against the reference | ms | 1-2 s; stiff at landings | 3.9 |
| 22 | B | the breath's urge | 0 .. 1 | integrates | from the lungs (4.3) |
| | **place** | | | | |
| 23 | near | closeness to the microphone | 2 cm .. 3 m | 0.3-1 s | working the microphone (11.2) |
| 24 | turn | facing | degrees | 0.5-2 s | off axis on a hard plosive; the phrase's turn |

Rows 1, 15 and 21 are pairs; the oscillator is three numbers: 29 numbers in 24 rows. The set will move as the work
shows what matters; the rule from SingingODE.md stands: every expressive quantity is a row with one equation.

What changed against SingingODE.md's table, and why:
- **The body left the line.** Lung volume, pressure, adduction, mass, the gap, the larynx, the epilarynx, the jaw:
  they are the body's rows (4.2). The 267 styles need a palette the old table did not have (grit, nasal, cry,
  speech), and a style must be able to ask for a colour without knowing a voice's muscles.
- **H, heat, is new.** In half the world's traditions the intensity is built through the piece and not the phrase
  (the vamp, the tarab repeat, the accelerating dhikr). It is the slow row that licence and ornament density read.
- **near and turn are new.** The engineers' review: styles "differ along distance more than along any other
  engineering axis", and working the microphone is the singer's technique, planned with the phrase.

### 4.2 The body

What the technique drives and the voice receives. The last column is puhuja today (from the code, 2026-12-06).

| row | meaning | tau | puhuja today |
|---|---|---|---|
| V | air in the lungs | integrates the flow | its own breath plan; the trumpet's planner is separate |
| Pm | the breathing muscles' pressure | 40-80 ms; at most ~6 pulses a second | `Expr::press` (the total) |
| S | support: how steadily the pressure is held | 0.3-1 s | none |
| F1, F2 | fatigue: seconds, and the whole piece | 5 s; minutes | none |
| Q | adduction | 20-40 ms | `Expr::adduct` |
| M | fold mass and thickness (from m, 3.5) | 80-150 ms | `foldMass` exists as a follower; not in `Expr` |
| G | the posterior gap | 50-100 ms | `Voice::glottalGap`, fixed |
| X | fold tension: the pitch's muscle | 20-40 ms | `setPitch`, `Expr::cents`, the pitch control |
| Hl | larynx height | 150-300 ms | `setLarynx`, static per render |
| Ep | epilarynx narrowing | 100-200 ms | `lHypo`, `aHypo` exist in the tract; not exposed |
| Vf | the false folds' approach | 50-150 ms | none |
| Ph | pharynx width, tongue root | 100-200 ms | part of `Expr::tall` |
| J | jaw and mouth opening | 60-100 ms | `Expr::open` |
| Tf | tongue forward (the second resonance) | 60-100 ms | `Expr::front` |
| Lp | lips: round, spread (the smile) | 60-100 ms | part of `tall`; no spread |
| Nv | the vowel's reduction | 40-80 ms | `Expr::neutral` |
| Ve | velum, as an offset on the language's | 50-100 ms | the port exists; only consonants drive it |
| R1, R2 | resonance aims: which harmonic a formant seeks | 100 ms | none (laid on from outside today) |
| the articulators | consonant and vowel shapes over time | by the segment | puhuja's own planner (section 8.1) |

### 4.3 The lungs

    V' = -U(t) + inhale                            U: the flow through the glottis and the consonants
    Ps = R(V) + Pm                                 R: the chest's recoil [A: +3 kPa full, 0 at fill 0.38, -2 empty]
    effort = |Pm| / Pm_max

- **Full lungs push, empty lungs must be pushed.** At a phrase's start the muscles hold the air back; at its end
  they drive it. A high-lung start and a low-lung end sound different without a rule [R: idea 31]. Breathing.md
  already proposes this recoil for the instruments (its numbers "from memory": to be looked up).
- **Pressure and flow are separate.** The flow is what the folds let through: U = f(Ps, Q, G, M, the consonant). That
  one relation spans bossa (low pressure, leak), belt (high pressure, little flow: the air lasts), the growl (high
  flow) and the oktavist. In rehearsal U comes from a practised table; the performance uses the same table for V, so
  the plan and the performance agree **[D]**.
- **The chest is slow, the throat is quick.** The chest pulses at most about six times a second (Breathing.md), so a
  fast accent's quick part goes to the adduction and the consonant, its slow part to the pressure.
- **Support S** falls with fatigue and low air. As it falls the untrained couplings come on: the larynx rises with
  pressure, the pitch sags at pp, the pressure wobbles. A trained school holds S high; a persona's skill sets how
  high.
- **The urge B** rises as V falls, with the time since the last breath, and with what the plan knows is coming.
- **Sound on the in-breath is a negative Pm with the folds together** (katajjaq, the inhaled gasp of a lament, the
  beatboxer's inward snare). The lungs need no new state for it; the voice must let the flow run backwards
  (section 12).
- **A voice with no lung** (Vocaloid): a switch that holds V full. It is a style's truth, not a fault.

### 4.4 The pitch

- **The target is a path, not a level.** The pitch row chases: the note's pitch in the tuning of the moment (6.8),
  plus the lexical tone's gesture, plus the ornaments' gestures, plus the oscillators. In Carnatic music "some notes
  are never sung at their nominal pitch and exist only as oscillations": there the svara's gesture *is* the target,
  chosen by the raga's grammar (9.3). A blue third is a target between two notes that may never settle.
- **The row's damping is the arrival.** A little under-damped: the small overshoot of a sung leap. Its stiffness by
  the gesture: a scoop is a soft gesture from below (a quarter tone to a whole tone, 50-200 ms), a classical leap a
  stiff one with no scoop [R: P2].
- **The voice cannot move faster than a voice** [A: about 90 ms + 9 ms a semitone up, 100 ms + 6 ms a semitone down,
  Xu and Sun 2002, to check]. A style that exceeds it (Vocaloid's "runs beyond human ability") lifts the limit.
- **The physical pulls are couplings:** pressure raises the pitch. A trained singer cancels it by feed-forward (the
  practised table knows the tension for the pressure); the persona's skill sets how completely, so an unskilled
  voice sags at pp and climbs at ff as real ones do [R: P1, idea 61].
- **Tuning by ear stays** (the singer's spectral tuning): it sets the tuned note the row chases, with a limit on the
  drift from the starting pitch in a cappella [R: P1, P2-R18: under 15-20 cents by the end].
- **The speech row** (line 14) blends the target from the note toward the text's spoken contour, and shortens how
  long the pitch dwells: at 0 a sung note; in Sprechstimme the pitch is touched and left within the syllable; in rap
  the rhythm is exact and the contour is speech's, in a chosen register; at 1 it is speech in rhythm [R: P2-R28,
  R30]. Speech, underscored speech and song are then one voice with no colour jump.
- **Transparent pitch correction is one more coupling:** a pull of the sung pitch toward the pitch *meant* (the just
  third, the maqam degree, the blue note; never the grid), with a retune time and a share of the vibrato kept
  (70-100 %). The hard tune is not here: it is an audio stage in the channel (11.3) [R: E9].

### 4.5 The register

3.5's two-well row m, fed by the palette's weight, the pitch against the voice's pivots, and the loudness (loud
keeps the thick fold longer; a high pp is the lighter mechanism [R: P2-R12]). Its outputs go to the body's M, Q and
G together. The requirements' passaggio drills (PG1-PG5) are checks on this row and the formant aims: no 2f0 drop,
no blackout of the upper partials, no snow, no stair step, unless the style keeps its breaks.

### 4.6 The oscillations

One oscillator kind (3.6), told apart by data. First numbers from the style documents (unverified priors):

| oscillation | acts on | cam and rate | extent | placed |
|---|---|---|---|---|
| vibrato | pitch, some pressure | near sine; mostly 5-6.5 Hz (4.5 gospel and ballad, 7.5 Piaf) | 10-20 c (cool jazz, bossa) .. 70-120 c (Wagner) .. 150 c (gospel) | by the urge: with the tone, tail, ornament |
| straight tone | - | urge under zero | residue under 10-15 c | the style's rest; "senza vibrato"; chords that must lock |
| bleat, wobble | pitch | fast and narrow; slow and wide | | a fault, or age, fatigue, comedy: by persona |
| vibrato burst | pitch | 6-8 Hz, a few cycles | 30-80 c | one word, by emphasis |
| trill | between two degrees | square; 6-8 a second; Trills.md's speed law | a step | written, or by licence |
| trillo, beads (nảy hạt), ʻiʻi, the powwow pulse, joik's throb, the gospel shake | adduction and pressure, one pitch | pulses; 3-7 a second; the trillo 3-4 quickening to 8-10 | pitch a few tens of cents | long notes; against the clapper or the drum |
| andolan | pitch, one-sided | 0.5-2 Hz | a few cents to a semitone | only on the degrees the raga names |
| kampita, gamak | between two pitches, uneven dwell | at the taan's subdivision | a semitone to a whole tone and more | by the raga's grammar |
| yuri, yoseong, nonghyeon | pitch, wide | 2-5 Hz, counted, uneven | a semitone to a third | on the mode's degrees |
| tahrir, zengule, gırtlak | the register's kick and a step | 6-10 a second | a second or a third above | held vowels, in a melisma |
| yodel's alternation | the register's kick, a leap | at the rhythm's rate; each note straight | a fifth to an octave | the style's melody itself |
| tremble | pitch and level | noise, 2-12 Hz | | emotion, lament, age: by the reading and the persona |
| ululation, tongue and lip trills | a tract row | the articulator's own rate | | calls; the audience's part |
| the run's pulse | pressure or adduction, on each note | at the run's rate (8-12 notes a second) | | articulated runs: not "h", not smeared |

What bounds an oscillation, as rules the reading holds: a note shorter than a cycle is straight (a cycle at 5-6 Hz
is 170-200 ms); in a tone language the width stays under the step to the next tone and begins after the tone's
contour; on a neutral degree (segah) narrower, with a straight onset to fix the degree; in a chord, a stack or a
unison straight unless the style says otherwise; near a close microphone narrow and late, in an unamplified hall
from the onset.

Known couplings (manner or technique, per style): the extent grows with loudness (but belts and shouts stay
straight); high notes faster and narrower, basses slower and broader; slower and wider with fatigue and age; the
rate slows as the extent widens (gospel).

A new oscillation is a row of this table in a style's data: a mode, a cam, a rate, an extent, an envelope, and its
placement rule.

## 5. The technique: from what is meant to what the body does

### 5.1 Words are synergies

Each palette word is a direction in the body's space, for a voice and a school: "ring" is the epilarynx narrowed and
the pharynx kept wide in the classical school, the aryepiglottic twang with a higher larynx in the belt school.
"Depth" is the larynx lowered, the lips forward, the tongue root down. The technique is:

    body* = B0(voice, pitch, vowel) + sum_w palette_w S_w(school, voice, pitch) + what the dynamic needs (5.2)

A new colour is a new word with its synergy. A school can redefine a word; a voice scales it to its own body.

### 5.2 The dynamic is a manner

L is the mark the singer means, from pppp to ffff. What it becomes is the school's *path through the controls*
[R: Y1, PracticingSinging.md 4]:

- **classical:** pressure up, closure firm but not pressed (flow phonation), the mass thicker, the jaw opening so F1
  meets a harmonic, the larynx low and steady, ring rising: louder is much brighter. The pp is closed and focused
  and carries [R: S3].
- **breathy pop:** the pp leaves the gap open on purpose; the ff is a mix or a belt; the larynx is free.
- **belt:** the thick fold carried high, a long closed phase, F1 on 2f0, the mouth wide, twang, high pressure and
  little flow [R: T13].
- **croon:** the level hardly moves; the manner moves the distance to the microphone and the closure.

So the marks stay distinct by colour even where a channel's compressor leaves only 3-8 dB of level [R: E2, EN1], and
"a soprano's f at C4 is weaker than her p at A5" is true by construction: the mark is a manner within what the voice
can do at that pitch.

### 5.3 The technique is practised, not written

For each voice and school a practice renders, measures and chooses, as the brass players' lip curves were made
[R: X1, PracticingSinging.md 4-5]. It searches the body's rows for each pitch, vowel and mark, with the school's
aims as weights **[O 2026-12-06: "Ok!"]**:

- the loudness of the mark (in phon at 1 m, on axis; and as radiated power) [R: E3, EN9];
- the brightness that belongs to it (the alpha ratio's slope: 10-20 dB of 2-5 kHz against 0.1-1 kHz from pp to ff);
- a clean source (harmonics over the noise between them), or the breath share the school wants;
- the pitch held (no sag, no climb);
- the least pressure for the level;
- the school's formant aim: none (speech), F1 under 2f0, F1 on 2f0 (belt), F1 on f0 (the soprano's top), a
  resonance locked on one harmonic (overtone singing).

A school is therefore a short list of aims and weights, not a table of numbers: **the same practice makes the
technique of every voice from them**. A new voice is practised; a new school is a new list. The result is a
generated table (as src/singer_data.h is), read at singing time, with a switch to bypass it.

The practice also records what cannot be done: **the voice range profile** (where a mark is out of reach at a
pitch). The reading uses it to choose the voice by tessitura (the comfortable range covering 80 % of the sung time)
and to know a high pp is the light mechanism [R: K12, P1-R26, P2-R12].

### 5.4 Skill

One number per persona, 0 to 1, read in three places: how fully the feed-forward cancels the physical pulls (4.4),
how high the support is held (4.3), how flat the register's ridge is (3.5). It makes the "truly untrained voice" of
the anthropologists' review, a choir's uneven seats, and the trained voice, from one design. "Trained by ear in the
tradition" is high skill in another school, not low skill.

### 5.5 Schools

A first list, from the documents' redundancy (the 267 profiles reduce to a handful of archetypes; the 113 technique
clusters to some twenty chains across families) **[A]**:

classical (low larynx, ring, cover); early and straight (light, bright, speech-like); speech-level (folk narrators,
singer-songwriters); croon and breath (close microphone); belt and twang; pressed high chest (the open-air voices:
Bulgarian, kulning, flamenco, the calling voice); rough (rasp to growl to shriek); stage falsetto (the dan, the
countertenor, the playback voice); the low throat (oktavist, kargyraa, the chordal chant); overtone.

A style names one or two schools and its own changes (a section program: a breathy verse, a belted chorus).

## 6. The reading

The reading is the singer who has studied the piece. It works on the whole piece before a note is sung, and it is
where every discrete decision lives. It extends the director: what is true for every part (phrases, the focus, the
harmony, the form) the director reads for every part; what is the singer's alone (words, breath, licence) is read
here.

### 6.1 The score contract

Everything the file says reaches the reading as a mark with its kind, its extent and its source [R: K3, idea 3].
Nothing is baked into note lengths or velocities on the way (today a breath mark arrives as a shortened note, and a
slur as a duration factor).

- **Marks:** dynamics and hairpins with their true spans; accents, tenuto, staccato, portato (dots under a slur);
  slurs as syllable groups (where the lyrics and the slur disagree, the lyrics win); breath marks; caesuras;
  fermatas by kind; glissando lines; notehead shapes (Sprechstimme, spoken); ossia; the lyric's extend line.
- **Words:** the expression words in Italian, German, French and English, through a dictionary that maps each to
  gestures and jumps: sotto voce (L and ring down, the closure kept), mezza voce, dolce, parlando (the speech row
  up), senza vibrato (the urge under zero from this beat), con portamento (join up), morendo (L falling, the clock a
  little slower), subito (a jump), ritenuto (at once) apart from ritardando (gradual), colla voce and a piacere (the
  singer leads), and the lead sheet's words (Swing, Freely, Rubato, Vamp and fade).
- **Harmony:** chord symbols where written, otherwise the chord from the other parts, at every sung note, known
  before it sounds [R: L3]. Each note gets its function: chord tone, passing, neighbour, appoggiatura, suspension,
  anticipation.
- **Form:** sections, repeats, which statement of a melody this is [R: L5]. Section kinds that change the style:
  recitative, arioso, aria, chorale, dialogue, the spoken verse and the sung refrain [R: K7].
- **Text:** syllables under notes with zero misassigned (a verse that does not fit is repaired: a note split, or a
  slur made [R: K16]); punctuation; quotation marks and named characters.
- **The log.** For every mark: honoured, and by which gestures; or not, and why. A mark the singer could not honour
  is reported, never dropped silently [R: H25].

### 6.2 What the reading decides

In this order, each from the ones before:

1. the style of each section, and the voice (by tessitura, with transposition allowed);
2. how performed the file already is (6.4);
3. the phrases, each one's goal, and the part's focus curve (6.3);
4. the tuning of the moment (6.8);
5. who leads the time, the landing points, the time feel (3.9);
6. emphasis: the setting's stress and the words' (6.3);
7. ornaments and inflections, within the licence (6.5);
8. the oscillations' placement (4.6);
9. the breaths (6.6);
10. the microphone's distance and the turn, with the phrase (11.2).

Every decision is deterministic: seeded lots only where the style has a real choice, each on its own stream.

### 6.3 Goals, focus and emphasis

- **One focus curve per part** [O]. It says where this part's music points and how much of the foreground it holds.
  The tension T follows it; L, the urge, the emphasis and the lean follow T (SingingODE.md 5).
- **A phrase's goal is found, not assumed** [R: P1-R17]. The evidence: the harmonic arrival or the dissonance before
  it (often the goal, more than the highest note); a written peak or hairpin; the word that carries the line; the
  longest note; the melodic peak. Each adds to the focus where it lies: at the start, the middle or the end.
- **A phrase with no evidence stays level.** The generic rise-to-the-middle is never the default. The focus's gain is
  a style value: plainness is a setting.
- **The harmony leans the line** [R: K5, P1-R14]. A harmonic tension curve per beat feeds the focus and the
  emphasis: the dissonance leaned on (2-5 dB over its resolution in Baroque and Classical styles, less in mélodie),
  the resolution released and never the louder, no release at a deceptive cadence, a dominant pedal holding T up.
- **The setting's stress outranks the dictionary's in composed music;** the reverse in pop and jazz, where the singer
  re-phrases toward speech [R: K5, P1-R13]. The emphasis W takes its push from: the setting (metre, length, the
  pitch peak), the word's own stress, the director's accent, each weighted by the style. Stressed syllables come
  out 1-3 dB over unstressed ones of the same value; light words are light.
- **The words' meaning, lightly** [R: P1-R15]. A coarse affect per phrase (tender, dark, bright, agitated, ironic,
  plain) moves the palette's rest values. From a small lexicon at first; the owner can set it per piece. Two verses
  with different affect then differ more than two seeds of one verse.
- **Characters:** a palette, a register and a pace per character, switched as jumps [R: K11].
- **The form drives the heat H.** The second chorus is freer than the first, the da capo's return is ornamented, the
  vamp builds, the last verse knows it is the last. Variation is *directed*: it grows through the piece and returns
  to the theme at the end [R: F7, L6].

### 6.4 Licence, and how performed the file is

- **The licence is a small matrix per style** [R: K1, idea 11]: six layers (time, pitch inflection, ornament,
  paraphrase, additions to the form, additions to the text) by four levels (0 as written, 1 conventions only, 2
  expected variation, 3 improvised), with a density for each open layer (events per phrase). A passage can change it
  (a fermata opens a cadenza; a da capo's return goes from 0 to 2). Examples from the reviews: a Lied opens time and
  inflection lightly and nothing else; bossa nova opens time fully and almost nothing else; khayal opens all six
  under a strict grammar.
- **The order is fixed:** sing what is written; add what the convention expects; improvise only where the door
  opens.
- **A "never adds" list per style** [R: K2]: no portamento in Fauré, no vibrato in Pärt or a barbershop tag, no
  ornament in a chorale, no sob in a Lied. Each is a test on the gesture score's origins and on the rendered pitch
  (section 13).
- **Performed-ness** [R: K4, H26]. A MIDI file from a record already has its scoops (pitch bend), its lay-back
  (onsets off the grid), its runs (notes per syllable), its graces (notes under about 80 ms). The reading measures
  each and lowers the licence of the layers the file already holds. No added inflection within 150 ms of a bend or a
  written melisma. A quantized songbook file with a lyric is the opposite case: there the singer who adds nothing is
  "the machine the owner heard".
- **Traditions that override the score** (an interpolated high note, a traditional cut) are named options the
  director chooses and records. The default is the score.

### 6.5 Ornaments

- **An ornament is a small gesture program:** a few pitch gestures in steps of the tuning of the moment, with their
  timing in beats or in milliseconds, their stiffness, and what goes with each on other rows (a glottal touch, a
  breath pulse, a register kick, a swell). Scoop, fall, doit, slide, bend, turn, mordent, appoggiatura, grace, run,
  kobushi, murki, khatka, the sean-nós cut, the cry break, the sob: all data in this one form [R: idea 67]. Because
  the steps are the tuning's, a turn is right in a maqam without knowing it is in one.
- **Two families, as the documents show.** *Paths:* approaches, releases, glides, bends, slow oscillations: gestures
  on the pitch row; the row's inertia draws the curve. *Inserted notes:* runs, graces, trills, cadenzas: the reading
  writes the notes, each with how it is joined (legato, glottal, gamak, a breath pulse).
- **Placement is by condition, per style.** The conditions the 267 styles use, as weights: a phrase's or a line's
  end; a long note; the penultimate syllable of a cadence; a stressed or long syllable; a named word; the climax; a
  fermata; a gap the band leaves; the scale degree; the form's place (a repeat, the last chorus). Exclusions as
  hard rules: one voice at a time in polyphony; none in a unison or a chorus; not on function words; never across
  the clave; never against a lexical tone (8.4).
- **Density is the heat's.** Light in the first verse, heavier in the vamp; thinner as the tempo rises; a floor and
  a ceiling per style, because "too much is a fault and too little is a fault".
- **The same phrase, the same choice.** A motif's realisation is remembered; on its return the style says: the same
  (licence 0-1), varied and growing (2), or answered (3). In sean-nós, tarab and Carnatic sangati the varying is the
  art: a planned line of variation through the piece, not a lot drawn each time [R: F7].
- **The band leaves room or does not.** Ornaments.md's picture of the band (what is free in time and spectrum) thins
  the singer's ornaments; it never invents them, and the singer owns its band.
- **Line-level invention** (scat, soneo, taan, alap, a cadenza): a generator per tradition above the gesture
  programs, working only in the space the file leaves [R: L12]. The design gives it its place and its interface (it
  writes notes and gestures into the plan, within the licence); each generator is its own later work. The singer's
  scat today is the first.

### 6.6 The breath

A search over the whole part, as the trumpet's breath planner does (src/breathplan.cc: the cheapest way through,
over lung-fill bins). One planner for the winds and the singers.

- **Where a breath may go,** strongest first [R: P1-R7, B1]: a written breath mark (always taken; the composer's
  breath); a rest or a phrase end; the text's punctuation; a word-final t, k, p or d [O]; a catch after another
  consonant; anywhere, as the last resort.
- **Where it may not:** inside a word, between a consonant and its vowel, between an article and its noun, inside a
  slur or a melisma unless the plan proves the need; and each language's own unbreakable units (liaison, the izafet
  compound, a tone-melody unit, tajwid's stops, where a wrong stop changes the meaning): a list in the language's
  data. A style may lift a ban (sean-nós, flamenco and gagok break words).
- **Its kinds:** full; the plosive breath (the air out through the release, then a fast open-mouth fill with the
  belly dropped: about 0.15-0.3 s **[A]**) [O]; a sip; a nose breath in a long rest; an oversized one before a climax
  or a cadenza; and breaths that are not for air: the gasp, the sigh, the sob's intake, the thinking pause. Those
  last are ornaments (6.5) that happen to move V.
- **Its cost:** breaking the music where it does not want to break; the time it takes from the note before; its
  sound, where the style wants silence; set against the urge B and the air the next stretch needs, with a reserve
  for a phrase end's vibrato tail.
- **Form and partners:** the lead breathes while the chorus answers or the guitar fills; no audible intake over a
  quiet piano interlude; a cadenza is planned on one breath.
- **When the air is short,** the style says what gives [R: B2]: a note dropped or shortened; the time stretched (only
  where the singer leads); the phrase ended early and softly; the tone thinning; a partner covering; or nothing, and
  the exhaustion shows (punk, a lament).
- **Its sound** is the tract's: the in-breath through the shape the mouth is in, so it differs before an "ee" and an
  "ah" [R: idea 34]. Its level is physical, before any channel: at 10 cm some 15-30 dB under the sung peak, at 2 m
  nearly gone. Whether it is kept, lowered or cut is the channel's editor (11.3), not the singer. Whether it is
  *meant* (gospel, fado, soul's "snare-hit" intake) is the style: then it is a gesture with a place in the rhythm.
- **In a breath-shaped style** (mawwal, the long song, the holler) the line starts high and loud and comes down as
  the air goes: a manner coupling from V to L and the pitch plan, on in those styles.

### 6.7 Rehearsal

The reading and the equation meet before the performance **[D]**:

1. **Read:** the plan, as above.
2. **Sing silently:** the line and the body are integrated with no sound, the flow and the level from the practised
   tables. Cheap: milliseconds.
3. **Check:** the air never runs out; every landing point is met within its tolerance; the written rhythm is kept
   (dotted ratios, triplets); no mark is out of the voice's reach at its pitch; no gesture is asked faster than its
   row can move; the consonants fit before their beats.
4. **Revise the plan, never the equation:** a breath earlier, a softer mark where the profile ends, a shorter
   ornament, a gesture's window opened sooner. Back to 2, a few times.
5. **Sing:** once, with sound.

This is the oboist's and the brass players' practice moved to the piece. It also removes today's four sung passes
(the singer sings a phrase to learn where puhuja put the vowels): the time becomes the singer's (8.1).

A later step, of the same kind: listen to the sung result, measure where it missed (a level, a pitch), and correct
the practised tables, never the piece [R: idea 111].

### 6.8 Tuning

Each note's tuned pitch comes from the tuning of the moment [R: P1, P8]:

- **with a fixed-pitch instrument:** near its tuning, within a few cents, "never flat";
- **against sustained voices, a drone, a cappella:** just (the third 14 cents under, the minor third 16 over; the
  barbershop seventh toward 7:4 but, as measured on real quartets, not on it), with the drift limit;
- **a mode:** its own table, with degrees that differ going up and coming down, taken from practice and not from
  theory where the two differ (the reviews: Turkish practice is not the 24-tone theory; a maqam's neutral intervals
  differ by school). pajupilli's maqam tuning is the first table;
- **tunings taken from an instrument** (the gamelan's sléndro and pélog, an mbira): read from the accompaniment;
- **a temperament and a pitch standard** by era (A = 415, 392, 465);
- **equal temperament as a choice** (a cappella pop);
- **none:** the unpitched (haka, kecak, the growl).

Every oscillation, ornament and correction is written in steps of this table.

## 7. How the owner's words come out

SingingODE.md section 5, in this design:

- **Emphasis:** W, pushed by the setting's and the word's stress. It is the whole voice leaning: its slow part to
  the pressure, its quick part to the closure and the consonant, the vibrato away for a moment.
- **Continuity:** every row has inertia. Only a written jump or a breath breaks the line.
- **Hairpins:** gestures on L spanning what is written; the shape is L's own motion.
- **Vibrato:** the wheel, led by the urge (3.6).
- **Ornamentation:** gesture programs on the pitch and their partners (6.5), within the licence; Z takes from the
  vibrato.
- **Consistency:** deterministic rows, remembered motifs, directed variation, noise last.
- **Balanced end consonants:** K tied to L (no consonant louder than its vowels); the vowel holds the note and the
  coda lands on the cut-off (8.3).
- **Breathing:** the lungs (4.3) and the plan (6.6), with the plosive breath.
- **The director's focus:** one curve per part, driving T (6.3).

## 8. Words

### 8.1 Whose are the articulators?

puhuja plans a sentence's articulation itself: each consonant a constriction laid over the path between the vowels,
optimized, with some 3800 tuned knobs. That is where the words' intelligibility lives, and the design does not
replace it **[O 2026-12-06: depend on puhuja now, a possible split later]**. The line is drawn so:

- **The time is the singer's.** The singer gives every segment its landmarks (the vowel's onset on its beat, the
  coda's release on the cut-off). The voice no longer decides durations and the singer no longer learns them by
  singing the phrase first. This is the one change asked of puhuja's interface before anything else (section 12).
- **The strength is the singer's:** K scales the consonants' pressure and precision; W leans them.
- **The shapes are puhuja's,** with the body's rows laid over them (jaw, tongue forward, lips, larynx, the vowel's
  reduction), as the expression line does today.
- **New sounds are gesture bundles** (8.2), realised on puhuja's own primitives (a constriction's place, area and
  time; the glottis; the velum). So the articulation grows toward the same gesture form as everything else, one
  language's need at a time, without a rewrite.

### 8.2 A language is data

IPA is the interface [R: W6]. Each symbol resolves to a bundle of gestures:

- **in the mouth:** the articulator (lips, tongue tip, blade, body, root), the place along the tract, the stricture
  (closure, slit, approximant, trill, tap, lateral);
- **a second, weak shape** where the sound has one (palatalized, velarized, rounded, pharyngealized);
- **the velum** (oral, nasal, prenasal with its own timing);
- **the larynx** (voiced, voiceless, aspirated with its delay, breathy, creaky, a glottal closure);
- **the airstream** (the lungs; the larynx as a piston for ejectives and implosives; the tongue's suction for
  clicks);
- **length.**

A vowel is a tract shape with nasality, phonation and length. The affricates, [ɲ], [x] and [ç], nasal vowels,
aspirates, retroflexes then become rows of a table instead of code: the languages document's ranked needs, in its
order.

**A language pack** holds: its inventory (with its own shades: a dental t, an unrounded u); its rules of
neighbourhood (final devoicing, liaison, raddoppiamento, emphasis spreading, vowel harmony); what carries a note
(the syllable, the mora, a syllabic consonant); its timing (length ratios, where a geminate's time comes from); its
stress or its tones (each tone a target of relative pitch, phonation and length); its unbreakable units for the
breath (6.6); the dialects and traditions as parameters (Latin's four, Portuguese's two).

**The reader** for a language is a chain: an explicit transcription in the lyric (IPA, pinyin, Jyutping, furigana,
vocalized Arabic), else a dictionary, else rules. 48 of the 100 languages need the dictionary step.

**Accent is its own choice** [R: C1]: the language's variety is set per piece, never by the style.

### 8.3 Diction is the style's, on the language

A small layer where a style meets a language:

- **Where the syllable sits on the note.** An anchor from the consonant's onset to the vowel's: the vowel on the beat
  with the consonants before it, taking their time from the note before (classical, choral, theatre); the consonant
  on the beat (jazz's percussive consonants, patter, rap) [R: P1-R19]. Vowel onsets within 15 ms, final consonants
  within 20 ms of the release.
- **The coda** on the cut-off; voiced codas keep their voicing; nasals and liquids are pitched; English finals late,
  French ones light and joined to the next vowel, Mandarin's tail closed exactly at the note's end.
- **What speech reduces and song restores:** unreduced vowels, the mute e where the composer gave it a note, the
  sung r by tradition, softened glottal onsets.
- **Diphthongs:** the first element held, the glide late (the belly vowel 90 % in Mandarin).
- **Legato across words** and the consonants that link.
- **The vowel's freedom at the top:** how far it may migrate with pitch (the school's formant aim, 5.3) before the
  word is lost; a painted word stays recognisable.
- **The weight of the words** against the line [R: K13]: heaviest in art song, recitative, theatre, chanson, the
  folk ballad and rap.

### 8.4 Lexical tone

- **A tone is a gesture** on the pitch row (and on the phonation, where the tone has one: the creak of a Vietnamese
  ngã), on the syllable's head.
- **A policy per style** [R: W8, K14]: the melody overrides (Mandopop); the lyric was written to the melody and is
  checked (Cantopop: a clash is reported); the melody follows the tone's direction (Yoruba, Thai, Chinese opera);
  the melody is made from the tones (lam: a generator, 6.5).
- **Ornaments obey it:** an ornament may surround a syllable's target pitch but lands on it and never reverses the
  tone's direction; melisma is free only after the contour, on the held vowel, the nasal tail or a vocable; a
  vibrato's width stays under the step to the next tone.
- The reading computes how tone-following the setting is, and so knows which way the piece goes.

## 9. Styles, voices and the rest as data

### 9.1 The cascade

Everything that differs is a value on a cascade. Each level is a sparse set of overrides of the one before:

    the human voice > a voice (a body) > a school (a technique) > a language and its variety
        > a tradition > a style > a variant or an era > a persona > the piece > a section > a mark

- **A value** is a number, a range, or a curve against pitch, loudness or tempo. A range is what a style really is:
  "sean-nós is nasal" was one region's and one singer's colour. A persona draws its own values inside the ranges,
  once, from the seat's stream; so two singers of one style are two people, and a choir is not one voice copied.
- **What a level may hold:** rows' rest values and time constants; manner couplings; the school(s); the licence
  matrix and densities; the ornament and oscillation vocabulary with placement weights; the breath's manners; the
  time feel; the tuning; the diction layer; the "never adds" list; the ensemble form (10.3); the capture and the
  channel (section 11); the room's kind.
- **The role and the body are separate** [R: C2]. A role's sound (the jingju dan, the onnagata, the oktavist) is a
  style and a school; the body that sings it is a voice. Any voice may sing any role; the tradition's custom is the
  default, not a rule.
- **Tags, not a tree** [R: the anthropologists' shared finding 1]. A style carries tags on several axes (region,
  function, medium, its own institutions) and names its parents. The 12 families remain as one tag.
- **Mixins.** The 113 technique clusters are the natural shared pieces: a style is "these clusters, with these
  changes", which is literally how SingingStyles.md is written (five tagged techniques per style). The cross-family
  chains (the sob in verismo, ranchera, arabesk and enka; the yodel in the Alps, Georgia, Hawaii and the Aka's
  songs) become one mixin each, so an improvement to the sob reaches all four.
- **Variants** where one entry holds two voices (tsuyogin and yowagin, kroncong and dangdut), and **eras** as a
  second axis (the 1950s crooner and the 2020s pop voice differ mostly in capture and channel).
- **Hybrids** are a blend of two styles' values, by a weight: a jazz singer in a Lied [R: idea 78].
- **Style changes inside a piece** are the cascade switching at a section (3.4).
- **The code holds no style's name.** The director picks a style from the composer, the instrumentation, the
  language and the tempo, as it picks rooms and kicks; the owner can force one.

### 9.2 The files

One text file per level entry (a voice, a school, a language, a style, a persona), read by a generator into a table
in src/, as the project's other practised data. **[O 2026-12-06: compiled]** Each value can carry:

- **where it came from:** drafted (the unverified documents), sourced, measured, or *heard* with the date and the
  owner's words. A heard value is protected: a test guards it, and a refit never moves it silently [R: H15];
- **theory or practice,** where the two are known to differ;
- **the tradition's own term** [R: C5].

From the same files: a **style card** (a page a person can read: the palette, the vocabulary, the licence, what to
listen for) [R: idea 79], and a **probe** per style: a short score rendered on every change, with its checks
[R: idea 80].

The 267 styles' first files can be drafted from the five per-style documents nearly one to one. They are drafts
until heard.

### 9.3 Grammars

Some traditions need more than values: a raga's rule for which svara takes which gamaka in which context; a maqam's
path; tajwid's counted lengths; the recitative's appoggiatura on a feminine ending (a step above, or the preceding
note after a falling fourth; first on 75 % of them, to be iterated by ear: section 18, question 7). These are
*rule sets* a style names: small tables of condition and gesture, read by the reading. They are data too, and the
place where a tradition's depth can keep growing for years without touching the equation.

## 10. Singing together

### 10.1 Coupled singers

Every singer is the same system; an ensemble is singers with couplings between their rows [R: K9, P1-R31]:

- **Follow.** A harmony or backing singer's palette, vowel shapes, urge and extent are pulled toward the lead's by a
  follow weight; high harmony backs off; the backing sings straight under a free lead.
- **Time.** All lean against one reference; the section's spread of onsets is a seat value (a few ms), not a
  re-decision.
- **Pitch.** Tuning by ear to what sounds; just on held chords, with the drift limit shared.
- **Vibrato.** The wheels' pull (the approved duet meeting), or agreed straightness, or deliberately unaligned,
  by the style.
- **Balance.** The voice with the dissonance or an imitative entry comes forward (2-3 dB for its first notes), then
  yields.

### 10.2 Shared events

A section's breath, cut-off, final consonant, fall or swipe is decided once, by the section, and each seat takes
it with its small spread: "one consonant's worth of sound for the section" (within 20 ms). A staggered breath is the
section's plan too: each seat out in turn, re-entering softly, the summed level never dipping more than 3 dB (the
choir's stagger, built, extended to backing singers and drones).

### 10.3 Forms

How parts are made from a line is an *arrangement*, above the singers, as data a style names:

- unison and octaves; parts as written;
- thirds and sixths (the segunda voz); a drone or ison under a line (held with staggered breath);
- heterophony: each singer runs its own reading of the same line (its own ornaments, its own lean), which is all
  heterophony is;
- call and response, with turns: the response plain and on time, the call free and allowed to overlap the
  response's end, the lead breathing in the response;
- hocket and interlock: a line's notes dealt among the parts (katajjaq is two singers, in- and out-breath, in
  canon);
- doubles: second performances of the lead on their own streams (onsets 5-30 ms apart, a few cents, sibilants
  trimmed), never a copy [R: E10];
- the audience's part: the shouts, the ululation, the crowd's answer, as a group voice the lead's heat calls for
  [R: the anthropologists' "ensemble or audience layer"].

The singers need nothing new for any of these. That is the point of the separation.

## 11. Capture, channel and room

The engineers' review: the order "matters more than any setting" [R: E1, EN8].

### 11.1 What the singer gives out

- the voice's pressure, calibrated in absolute level [R: E3];
- its directivity by frequency (near omni under 500 Hz, forward above 2 kHz, the sibilants most), as several
  radiators each with its own shape (11.5) [R: E5];
- the mouth's airflow, apart from the sound: a "p" into a close microphone is a puff of air [R: E6];
- breath, frication and mouth noise as their own channel [R: E8];
- a tag timeline: segment, syllable, note, breath, voiced or not, the pitch meant, the mark;
- a dry mono 48 kHz stem per singer, and "what the singer hears" as a named signal going back in (the band's level
  for the Lombard push, the harmony for tuning).

### 11.2 The microphone, and working it

A near-field model: pattern, distance (2 cm to 3 m) and angle; the proximity effect as the spherical wave gives it
(a cardioid at 5 cm about +15 dB at 100 Hz, at 30 cm about +2.6); level by distance; the plosive's jet within some
15-30 cm on axis, and a pop filter [R: E4]. None in the unamplified styles: there the hall hears the radiated voice.

**Working the microphone is the singer's** (line rows 23 and 24): closer for a whisper, back on a belt (double the
distance is -6 dB, a compressor made of air), a little off axis on a hard plosive, planned with the phrase. It is a
manner coupling from L to *near*: strong for the crooner, gospel, enka and Umm Kulthum; zero for a theatre singer
with a microphone fixed at the hairline.

### 11.3 The channel

Per style and era, a preset, chosen by the director: none (classical, chant, field recordings); or clip gain,
high-pass, EQ, one to three compressors, a de-esser, the breath's editing, the tuner, saturation, and the sends, in
that order, with the reviews' ranges as first values. The singer's own 2 : 1 compressor moves here (and the breath
level approved through it is heard again). Era chains (the acoustic horn, the ribbon and the plate, slapback, ADT,
the hard tune) are presets. No preset touches the dry stem [R: E11].

**Pitch correction, three ways** [R: E9]: none; transparent, inside the singer's pitch row (4.4); the hard tune, a
real tracker on the dry stem, aimed at the piece's scale and never the 12-tone grid in a microtonal style. A
hard-tune style's singer sings *for* the tuner (little vibrato, slides through, breaks on purpose): that part is the
style's manner.

### 11.4 The room

In band styles the room is fed from the channel's output; in classical styles from the uncompressed voice. The
approved singer's room (up to twice the band's, by tempo) stays.

### 11.5 The voice's radiators and their shapes in the room

The owner, 2026-12-06: "Perhaps we could think of how different oscillators have a different connection to the room,
this can help to make a more beautiful and 'bigger' sound. Also, if some oscillators are monopoles or dipoles or
more, it can change their projection and the interaction with space. Typically the higher frequency oscillators can
be dipoles, quadropoles, or complex/beaming oscillations."

The bowed bodies have this already: each mode its own lobes, to the second order, taken by every early path along
its leaving direction (research/body_lobes.md; "with lobes sounds better"). The voice gets the same, from its own
anatomy. A singer is not one point: it is several radiators at different places, each with a shape that grows more
complex with frequency. **[D]** throughout; numbers **[A]**, from the literature as remembered, to be looked up.

**The radiators.** puhuja computes most of them and sums them into one output today.

| radiator | where | what it carries | its shape |
|---|---|---|---|
| the mouth | the lips | nearly everything | all round under ~500 Hz (the head is small against the wave: ka = 1 near 600 Hz); a forward lobe growing from there; second order and more above ~2 kHz; a beam above ~4 kHz, narrower the wider the mouth |
| the nose | the nostrils, ~4 cm over the mouth, aimed down and forward | nasal consonants and hums alone; nasal vowels with the mouth; a little of every vowel | all round to higher up than the mouth (a small opening), but aimed lower, and shadowed by the head otherwise |
| the throat and cheeks | the neck's front, the cheeks | the voice bar of a voiced closure; the lows of close vowels ([i], [u]), where the walls give most | all round; under ~500 Hz only; weak |
| the chest | the breastbone, 25-30 cm under the mouth | the lows, through the windpipe's resonances and the chest's wall; most in the thick-fold voice (the "chest voice" is named for it) | all round, a little forward and down; under ~300-500 Hz; heard from its own direction close by [O] |
| the teeth's and lips' noise | at the lips, as a jet on an edge | [s], [ʃ], [f], the plosive's burst | a dipole along the jet by its nature; through the lips a narrow beam at 4-10 kHz: the sibilants beam most |
| the torso | under the head | nothing of its own: it mirrors the mouth | a second, delayed image below: lobes up and down near 1 kHz, the voice's strongest direction a little under the horizon |

**What sets the shapes.**
- **The mouth's shape is computed, not drawn:** a piston in a sphere (the head, radius ~9 cm), the piston the lips'
  opening. The opening is a body row (the jaw, the lips), so **the shape moves with the vowel and the dynamic**: an
  open [a] at forte beams more than a closed [u] at piano, and a belt's megaphone mouth more than a covered tone.
- **The lobes carry their sign.** A dipole's two halves are opposite in phase. Kept as signed real spherical
  harmonics per band (the room's first and second order parts, as the bowed bodies use), so a radiator near a wall
  or the floor adds to or cancels its own reflection as a real one does, by its orientation.
- **The power is kept:** what the lobes send forward is taken from the sound all round, a third of an octave at a
  time, as the bodies' shelf does. The voice's spectrum on axis is the practised one; the room's answer changes.
- **Each singer's head and shoulders are a little their own:** small seeded differences in the lobes per persona
  (their own stream), so a choir's seats do not share one pattern.
- **The radiators turn with the singer:** the line's turn (row 24), and a nod (the head lifted on a high note, bowed
  into a soft one), by the style's manner. The room moves a source's parts already.

**What it gives the sound.** Each from the room's own simulation, with no added effect:
- **The lows fill the room, the highs go where the singer faces.** The room's answer is darker than the direct
  sound, more so the brighter the voice. Turning changes the colour of the room's answer, not only its level.
- **The ring is projected.** The singer's formant (2.5-3.5 kHz) sits where the mouth already beams (at 90 degrees
  2-8 kHz is some 5-10 dB down, behind 15-20 dB, to check): a classical singer carries to the back of a hall by
  facing it. Section 5's ring and the facing work together.
- **The words move the room.** Open vowels beam, closed ones spread; a hum leaves through the nose, downward, and
  the room answers it warmer and more evenly than the vowel beside it. Sibilants, beamed, raise little
  reverberation: dry consonants on wet vowels, as a real voice in a hall.
- **Width.** Radiators at different places with different shapes reach each wall with a different mixture. The two
  ears (or microphones) get less alike signals band by band: the source is heard wider and the room around it
  fuller. This is the "bigger".
- **Vibrato blooms.** Each harmonic sweeps across the edges of its lobes and of the torso's comb, and each
  reflection arrives from another moment of the vibrato's cycle (a cycle is 170-200 ms; the early reflections come
  20-100 ms late). Every wall returns its own changing spectrum: the shimmer of a voice in a hall, which a point
  source with one level per direction cannot give.
- **Close to a microphone** the radiators separate by distance instead: at 5 cm the mouth dominates and the nose and
  chest are off to the side; at a metre they have merged. The capture (11.2) reads the same radiators.

**The other way round.** A radiator hears the room as it drives it: an all-round one through the pressure at its
place, a dipole through the pressure's slope. So what returns into the mouth (section 12, row 10) is the room as the
mouth's own shape hears it; the place of "singing to the room" (design idea 109).

**In the design's terms:** the voice gives each radiator's flow apart (section 12, row 3); the body's rows give the
openings; a small table per voice gives places and sizes; the room takes the parts. Nothing in the line changes.

**The chest is heard.** The owner, 2026-12-06: "I can hear a person speaking close to me -- I can hear their chest
sound from a different direction than their 'mouth voice'". So the chest is not a detail to be argued from the
literature. What follows from it:
- **The radiators have real places, not only shapes.** At half a metre the chest is some 30 degrees under the mouth;
  the listener or the microphone near the singer gets each from its own direction and distance. Far away they merge
  into one source, and only their shapes are left. The room's parts have places already.
- **Its level is set by that observation:** at speaking distance the chest must be heard as a second, lower source
  under the mouth's voice, in a man's speaking range at least. That is the calibration's first target; the
  measurement comes after.
- **It follows the mechanism.** The chest's share rises with the thick fold (the register row m toward 0) and falls
  away in head voice and falsetto, so a register change also moves where the low part of the voice comes from.
- **A close microphone hears it or not by its aim:** at the mouth, little; lower or further back, more warmth from
  the chest. A choice of the capture (11.2).

**To hear:** a spoken and a sung low phrase near the listener (under a metre), the radiators as one point and
apart; then a Lied phrase in the hall, and with the turn. The throat's and cheeks' share is the small one left to
be tried alone and kept on its own merit.

## 12. What the voice must grow

The design asks things of puhuja it does not do today. In the order of what each opens (every change with its
entry in src/puhuja/CHANGES.md, speech unchanged by default):

| # | the voice gains | opens | today |
|---|---|---|---|
| 1 | segment times given by the singer | one sung pass instead of four; rehearsal; exact consonants | durations are puhuja's; learned by singing first |
| 2 | mass, gap, larynx height, epilarynx, velum offset, lip spread, period doubling as controls over time | the dynamics' colour (S1-S4), ring and twang, the breathy pp, cover, the smile | static per voice, or present but not exposed |
| 3 | outputs apart: the lips', the nostrils' and the walls' flows (computed today, summed), the windpipe's, the noise, the mouth's airflow, the glottal area | the radiators in the room (11.5), the capture, the breath channel, the closed quotient as a measure | one output |
| 4 | the registers as mechanisms: thin and thick fold, fry, whistle | falsetto, mix, yodel, flips, the passaggio drills | a mass law by pitch |
| 5 | resonance aims: a formant sought onto a harmonic by the tract's own shape | belt (F1 on 2f0), the soprano's top, overtone singing | resonators added outside the tract |
| 6 | segments as gesture bundles; first [ɲ], affricates, [x ç], length, aspiration, nasal vowels, the glottal stop | the languages, in the order of how many each opens | a closed set of 44, shaped for English and Finnish |
| 7 | the false folds as a second oscillator over the glottis, free or locked at half the rate; the aryepiglottic narrowing vibrating | grit, growl, kargyraa, the bassu, the chordal chant | none |
| 8 | flow in both directions | katajjaq, the inhaled gasp, inward percussion | none |
| 9 | two closures at once; the larynx as a piston | clicks, ejectives, implosives | none |
| 10 | the lips' end takes the room's sound in | the neighbour's pull on the pitch (design idea 113) | silence at the lips |

Where a style asks for a mechanism the voice lacks, the cascade degrades to the nearest it has and the trace says
so. The mechanisms whose physiology is unsettled (the Tibetan chant, kargyraa: the false folds at half rate, or the
true folds' own period doubling) are built as *both* where both are plausible, and heard.

The choir's light tract takes the same rows as far as it can (pressure, closure, the jaw, the larynx, vibrato), so
the choir gains the line at once and the mechanisms later.

## 13. Checks

Each requirement gets a measure where one exists; the ear judges the rest [R: E3, goal 4].

- **The trace** [R: idea 10]. Per note and per gesture: the mark, the reading's decision and its reason, the line's
  and the body's rows, as a file a small viewer draws. A wrong note is traced to the layer that chose it.
- **Continuity (H2):** the jump of level, colour and vibrato across each note boundary against a floor; jumps only
  where the gesture score has one.
- **Direction (H1):** the line against the focus curve; and against over-shaping: the correlation of every phrase's
  level shape with one template (high means a mannerism), vibrato coverage, glide count, rubato size, against the
  style's ceilings [R: P1-R32, H24].
- **Dynamics (H4):** the ladder pppp to ffff per voice, in level before any channel and in colour at matched
  loudness after it; a messa di voce with no step.
- **The score contract (H25):** one probe and one assertion per mark; the composers' probes (subito p after a
  crescendo, fp, a caesura, a breath mark in a slur, the hemiola's stress, a deceptive cadence).
- **Never adds (H12, H24):** per licence-0 style, zero glides over a minor third longer than 80 ms, zero scoops over
  50 cents, vibrato under 15 cents where forbidden, zero added pitches.
- **Words (H3):** intelligibility per word against a spoken reading of the same text, in the piece's own variety;
  vowel onsets and final consonants against their landmarks; no consonant louder than its vowels.
- **Breath (H7):** the air never out; breaths only where allowed; each written breath taken.
- **Time:** landing points within 30 ms; dotted ratios within 10 %; the lean by style.
- **Tuning:** the just third 12-16 cents under where it should be; a maqam's neutral second within 15 cents; drift
  under 15-20 cents.
- **The voice:** the passaggio drills (PG1-PG5) on scales; the rendered voice range profile inside published ones.
- **The channel:** the dry stem through a fixed reference chain behaves as a real vocal does (the engineers'
  "strongest single check").
- **Determinism:** two renders identical; `make seedaudit` clean.
- **Listening:** each step ends in pairs that name the voice, the change and the seconds, as mpv lines.

## 14. How the hard cases come out

The test of the design: each of these should need data and, at most, a mechanism of section 12; none a new idea.

| the case | how it comes out |
|---|---|
| messa di voce | one gesture on L, pp to f and back; the technique's path keeps the pitch and the mechanism; the urge crosses zero near the peak |
| subito p after a crescendo | a jump on L; no fall before it; the body's own speed the only rounding |
| the bel canto portamento, and none in Fauré | join up, a soft pitch gesture late in the first note; the style's "never adds" list |
| a Baroque da capo | licence 0 in A, 2 in A'; remembered motifs varied, more toward cadences; a cadential trill; a one-breath cadenza at the fermata |
| secco recitative | the singer leads the clock; speech rhythm under the written one; the speech row up; the appoggiatura grammar |
| Sprechstimme | the speech row high: the pitch touched and left; the rhythm exact |
| Sinatra | the level flat and the microphone worked; the lean behind and landing at phrase ends; sneak breaths at consonants; the urge positive only at a long ending |
| belt against cover at one pitch | two schools: F1 on 2f0 with the mouth wide and twang, or the larynx low and the vowel rounded |
| the pop flip, the country cry | a kick on the register row, timed; with the cry word's tilt |
| yodel | a ridge kept; kicks at the rhythm's rate with the leap and the vowel pair |
| tahrir | a wheel whose mode is the register's kick and a step, 6-10 a second, on a held vowel |
| gamaka | the pitch's target is the svara's gesture, by the raga's grammar; no vibrato; a drone's tuning |
| khayal's sam, the clave, the gong | landing points: the clock's stiffness rising toward them |
| a tarab repeat | the heat rising; a planned line of variation; the audience's part answering |
| kobushi, kkeokk-ki | a gesture program: a dip and return with a glottal knot or a register kick, 100-250 ms, on held notes |
| Cantonese pop | the tone policy "checked"; ornaments landing on the syllable's pitch; vibrato under the tone step |
| the plosive breath | a breath candidate at a final t, k, p, d; the release carries the air out; a fast fill; the time from the vowel |
| Erlkönig | four characters: palettes, registers and paces switched as jumps |
| a backing section | follow weights on the palette and the urge; shared cut-offs and falls; straight |
| barbershop | just tuning with the drift limit, the seventh low; straight on the tag; vowels matched by follow |
| heterophony | several readings of one line |
| katajjaq | two singers, a hocket form, in-breath phonation (section 12, row 8), the breath as the rhythm |
| kargyraa, the chordal chant | the false folds locked at half the rate (section 12, row 7); a resonance aim on the 5th or 10th harmonic |
| sygyt, khoomei | a second melody as a gesture stream on a resonance aim: which harmonic, over a drone |
| the death growl, the shriek | the rough school; the pitch plan "none"; grit as the whole sound (section 12, row 7) |
| the hard tune | the singer sings for the tuner; a tracker on the dry stem in the channel |
| Vocaloid | no lungs, the pitch's speed limit lifted, the formants not following the pitch: a style that switches couplings off |
| the untrained voice | low skill: a ridge, the physical pulls uncancelled, the support low |
| a live key played now | the body's rows run causally from defaults; no reading. The lead stays a planned voice; live keys keep the choir's lead |

What does not come out of this design, and is said so: melodies made from nothing (the generators of 6.5 are each
their own work); a named singer's voice (no personas of real people); what a tradition holds outside its sound.

## 15. The requirements, traced

| requirement | where |
|---|---|
| S1-S3 dynamics, brighter, the pp carries | 5.2, 5.3, 12 (row 2) |
| S4-S5 ring, vowel unity | palette: ring; 5.1; 12 (rows 2, 5) |
| S6, T1-T15, PG1-PG5 registers and techniques | 3.5, 4.5, 5.5, section 12 |
| S7, HT1-HT4 a clean source | 5.3's aims; 13 |
| S8, K12 the voice fits the part | 5.3 (the profile), 6.2 |
| P1, P5-P8 intonation, arrivals | 4.4, 6.8 |
| P3, P4, K15 vibrato and the other oscillations | 3.6, 4.6 |
| F1-F6 continuity, focus, hairpins, emphasis, long notes, messa di voce | 3.2-3.4, 6.3, 14 |
| F7 consistency and directed variation | 3.8, 6.3, 6.5 |
| F8, K1, K2, K4 ornaments and licence | 6.4, 6.5, 9.3 |
| F9, K6, K8 timing, who leads, landing points | 3.9 |
| W1-W9, K14 words, diction, tone | section 8 |
| B1-B3 breath | 4.3, 6.6 |
| Y1-Y18 styles | section 9 |
| K3, K5, K7, K10, K11, K16 the score and the setting | 6.1-6.3 |
| K9, Y14 ensembles | section 10 |
| E1-E12 (2.17) the microphone and the chain | section 11 |
| C1-C5 accent apart, any voice any role, living traditions, own terms | 8.2, 9.1, 9.2 |
| E1-E5 (2.7) determinism, puhuja's record, tests, cost, the old singer | 3.8, 12, 13, 6.7, 17 |
| X1-X3 practice, the spectrogram, listening | 5.3, 13 |

## 16. Why this shape, and what else was weighed

- **A learned model** (a neural singer): no. The project's voice is physics; there is no data for 267 styles; and
  nothing in it could be tweaked by hand for years.
- **Better rules per note:** what there is now. Each rule is good; together they have no memory.
- **One optimisation over the whole piece** (the singer as the minimum of effort and error): elegant, and it gives
  anticipation and planning for free. But it is opaque to tune by ear, and one cost function would have to hold
  every tradition's taste. The design takes its two gifts in plain form: a gesture's preparation (3.3) and the
  rehearsal (6.7).
- **Everything in the equation,** choices too: the composers' review is right that couplings must not stand in for
  decisions.
- **All articulation as gestures now:** it is where the design points (8.1), but puhuja's planner holds the
  intelligibility; it is grown into, not replaced.

**What makes it last.** Each of these can be added without touching the others:

| to add | is to write |
|---|---|
| a style, a variant, a hybrid | a file on the cascade |
| a language, a dialect | a pack: inventory, rules, reader |
| an ornament, an oscillation, a score word | a gesture program, a row of 4.6's table, a dictionary line |
| a colour | a palette row and its synergy per school |
| a voice, a school | a body's numbers, a list of aims; then the practice runs |
| an interaction | one coupling, in its class |
| a mechanism of the voice | a body row, the physics behind it, an entry in CHANGES.md |

## 17. An order of building

For the architecture phase to plan from; each step ends in a listening round. The old singer is not kept beside the
new [O]: a before and after renders the commit before.

0. **The readers:** the score contract (breath marks, caesuras, the words, ritenuto, `<harmony>`, .kar lyrics).
1. **The line on today's controls:** the rows, gestures and jumps; the reading's goals and focus; the wheel under
   the urge; the clock. The per-note rules go. Heard on Gute Nacht, Après un rêve and a standard. (H1, H2)
   - Built 2026-12-06, not yet heard: the core (src/singline.h: the rows' table, gestures, jumps, the wander, the
     exact step; 22 checks), and L and W of the lead singer read from it (`PJ_SINGER_LINE`; 0: the notes' own
     lines, for the listening pair). L follows the director's levels within 0.012 (0.17 dB) 100 ms into a note on
     Gute Nacht; a level changed at once between two joined notes by 0.15 or more is a jump (15 in the song), and
     the level is prepared in a silence. A second's level moves by 0.5 dB at most against before.
   - Built 2026-12-06, not yet heard: the vibrato's urge mu and extent a as rows (the bloom is the urge's own
     stiffness, crossing zero where the vibrato was placed), and the mouth's opening by pitch as a prepared
     gesture on the open row. A vibrato that is in at a note's end now sings through into a joined note that has
     one from its beginning (`PJ_SINGER_VIB_THROUGH`): on Gute Nacht through 295 of 379 note beginnings; before,
     every note's vibrato eased to nothing at its end and grew again.
   - Heard 2026-12-06 (level, emphasis, vibrato through joined notes, mouth): "proceed, sounds better".
   - Built 2026-12-06, not yet heard: couplings in the core (a row leans another, solved in order, no rings),
     and the tension T with a first reading of phrase goals (6.3): the evidence is a note's length, the melodic
     peak, its place in the bar, its syllable's weight and the director's level; a cadence's length counts less;
     a phrase of alike notes has no goal. T leans the level (0.08 at a sure goal, 1.1 dB) and the vibrato's
     extent (5 cents). On Gute Nacht the goals are "Mai", "Mut-ter", "trü-be", "Wan-dern", "gu-te Nacht", "Tor";
     how sure: 0.05 to 0.93, median 0.41. Not yet in the evidence: the harmony's arrival and dissonance.
   - Heard 2026-12-06 (the tension): "apres_un_reve_line3.wav is much more interesting to listen than
     apres_un_reve_line.wav"; Gute Nacht "not worse ... a little more interesting". Kept.
   - Built 2026-12-06, not yet heard: the harmony in the reading (a note's dissonance against the other parts:
     in the goal's evidence; a dissonance resolving by step is leaned on by up to 0.9 dB and its resolution
     released: 18 of 173 notes in Après un rêve, 15 of 379 in Gute Nacht).
   - Built 2026-12-06, not yet heard: the singer's clock for the Lied (3.9), after the owner's text on Lieder
     microtiming: the lean D as a row (ahead on the way to the goal, up to 20 ms; the goal held back, up to
     60 ms; repaid by the row's own return), a weak syllable after a weighted one begun later, a leaned
     dissonance held longer; no note over 80 ms from its place or a quarter of its neighbour's length; the piano
     keeps its pulse (`PJ_SINGER_CLOCK`). The notes move 14 ms on average in both songs. It is done before the
     phrases are sung, on the written times; step 4's one sung pass is not needed for it.
   - Built 2026-12-06 on the owner's word ("ideally vibrato singing would end up without always lips closing the
     sound, but with fading the sound to a breath"), not yet heard: the release. A note ending on its vowel
     before a silence is let go over its last 0.3 s: the support falls to a twentieth, the folds part (the air
     row), the vibrato sings on; the mouth closes on no flow. Through a voiced closing consonant half of that; a
     plosive keeps its breath (`PJ_SINGER_RELEASE`). 14 endings in Après un rêve. The support is the body's row,
     kept in the line's table until the body has its own.
   - The owner on the release, 2026-12-06: "many phrases still end in an accidental 'p'". Found: not the lips.
     The singer never told the voice a phrase had ended, so the voice's sound stopped at the last sound's last
     shape point, three quarters through it, at full voice: every phrase's last note was a quarter short (a 2 s
     note 1.39 s) and cut. Now a short silence is pushed after the last note (`PJ_SINGER_END_STOPS`), in every
     style; the last note sounds its length. The release is laid on the note as it really sounded (the voice
     sings about 7 % shorter than asked) and lengthened to 0.45 s with an even fall: a held vowel now falls
     25 dB over its last 0.25 s before the mouth closes. Not yet heard.
   - Still to do in this step: the fold and vowel rules as palette rows (the scat styles'), the pitch row (the
     practised ways). The tongue's and lips' pitch rules wait for the body's rows.
2. **The dynamics:** the body's new controls in puhuja (section 12, row 2), the practice of 5.3 for the mezzo and the
   baritone, the compressor moved to the channel. The ladder, then a messa di voce, then the songs. (H4, H6)
   - Step 1 heard 2026-12-06: "apres_un_reve_line7.wav is good enough, let's take the next step".
   - Built 2026-12-06/07, not yet heard: the dynamics' first part, the level. A practice (`-singer-dynamics`,
     src/singerdyn_data.h) sings a held "ah" on every key of the mezzo and the baritone at eleven breath
     pressures (0.105 .. 2.6 x the usual) through the singing's own path: the level rises with the pressure on
     every key, over 26 to 41 dB. In the classical schools a note's wanted level (the mark's step against mezzo
     forte, the line's L and W) is turned into the pressure that gives it on its key (`PJ_SINGER_DYN`); mezzo
     forte itself is a straight line over the keys (at one pressure neighbouring keys differed by up to 6 dB);
     the singer's own compressor is off for these voices. The ladder pppp .. ffff, voice alone: 15 and 11 dB
     before (mezzo A4, baritone A3; pppp = ppp = pp), 33 dB now at `PJ_SINGER_DYN_RANGE` 0.7 (pp 13-14 dB under
     mf, ff 7.5 over; at 1: pp 20 under, ff 10.5 over, 43-45 dB in all). In the songs the voice alone: Gute
     Nacht (a pp song) 7 dB softer at its median, Après un rêve 2 dB louder with a wider spread.
   - Corrected 2026-12-07, the owner: "there is nothing absolute about pppp and ffff, they relate to their musical
     context and they can be different decibel amounts, also -- all the musicians need to collaborate for the pppp
     and ffff feelings, director needs to balance things out there, but also musicians need themselves constantly
     listen and balanced themselves, a solist should not be below the accompaniment in a usual case". So: a mark
     is its step from the piece's own middle mark (the part's median velocity), and that middle sits only
     `PJ_SINGER_DYN_ANCHOR` 0.33 of its way from mezzo forte: a pp song is sung at a soloist's level, its marks
     steps round it. And the singer listens: at each note the others' loudness against their usual one in the
     piece (setScore, `heardDb_`); the singer's level against its own usual one does not fall more than
     `PJ_SINGER_BALANCE_DB` 6 under that. First values; the director's part of the balance (the ensemble's
     levels for a mark's feeling) is not built. Gute Nacht's voice alone is now at its old median (-11.8 for
     -12.3 dB) with a wider spread (quartiles -16.1 .. -7.3 for -16.1 .. -8.6).
   - Found on the ladder, 2026-12-07: soft notes were flat, the baritone's A3 71 to 85 cents from pp down, the
     mezzo's A4 26 to 72 (and the old singer's pp wandered +50 to +80). The folds' pitch control neither timed a
     small flow's cycles (mean flow under 5 cm^3/s) nor learned from a small swing (under 3). With
     `PJ_SINGER_EAR_FLOW` 0.5 (new in src/puhuja, CHANGES.md) and `PJ_SINGER_EAR_VIB` 0.5: every mark of both
     ladders within 1 cent. The practice measures the pitch too (the table's cents); a key's softest pressure is
     the lowest that stays within 15 cents (`PJ_SINGER_DYN_FLOOR_C`): only the lowest step on the top keys, and
     the mezzo's G#5 and A5 further up. The ladder now, voice alone: mezzo A4 pppp .. ffff -25.1 -22.9 -20.0
     -13.2 -10.4 -6.4 -1.1 0.8 4.7 5.9 dB, baritone A3 -20.6 -18.3 -15.9 -8.8 -5.7 -2.4 3.0 5.2 8.9 10.5.
   - The intended pitch offsets a tenth of what they were (the owner, 2026-12-07: "if there is an intentional
     'detuning' approach in pajupilli's voice, we may want to make it 10x less intensive"): the slow random
     drift `PJ_SINGER_DRIFT` 0.05 (0.5), the lean above the pitch `PJ_SINGER_BUOY_C` 0.5 cents (5).
   - Heard 2026-12-07 on Après un rêve (apres_un_reve_dyn3.wav: all of the above): "seems nicest", "approved!".
     Kept as the defaults.
   - Measured and still to do: the colour does not follow the level. Over 40 dB of level the sound over 1 kHz
     against under it moves 1 to 6 dB; a voice brightens faster than it grows. That is the body's other
     controls (closure, mass, the mouth by level, the larynx: section 12, row 2), next. At the softest marks
     the ratio rises again: breath noise.
   - Built 2026-12-07; heard on the mezzo: "colour feels better than plain for mezzo" (the baritone not judged yet): the colour by the level. Probed first (`PJ_SINGER_DYN_PROBE`): the folds'
     rest gap (Expr::adduct, 0.6 .. 1.6) moves neither level nor colour but at the softest breath, so the
     singer's old "folds more together as it grows" did nothing. New in src/puhuja: a shelf on the folds' flow
     (Expr::tilt, above `PJ_SINGER_COLOUR_HZ` 1200), `PJ_SINGER_COLOUR_DYN` 0.4 dB for each dB the level meant
     is from the voice's mezzo forte (at most 10): a soft note rounder, a loud one with more edge. The breath
     accounts for the shelf's own level (from the practised share over 1 kHz). The ladder: 2-4 kHz against
     under 1 kHz spans 14.6 dB on the mezzo's A4 (7.0 before), 12.7 on the baritone's A3 (8.5); levels within
     1 dB of before but the mezzo's fff and ffff (+1.5, +1.7). A stand-in: the fold model's closure should
     sharpen with the pressure by itself (section 12, row 2).
   - Seen in the probe, open: the mezzo's A5 sings about 100 cents flat at every pressure, G#5 less.
   - Heard 2026-12-07, Gute Nacht: "should be more of a continuous line in expression and dynamics, today it is
     (at least sometimes) just individual stronger notes in volume". Three causes found and built:
     a syllable's weight moved the level up to 2.4 dB from note to note (3 dB a full weight, which the
     compressor had halved): now 1 dB (`PJ_SINGER_DYN_WEIGHT_DB`), the weight left to the consonants, the
     length and the colour; the listening lifted single notes: now a mean over 2 s (`PJ_SINGER_BALANCE_S`); one
     note marked apart from its neighbours stood 10 dB over its line: now an accent, 0.35 of the step
     (`PJ_SINGER_DYN_ACCENT`). The level meant steps 0.4 dB between neighbours at the median (1.1 before).
     Heard: "this sounds good".
   - Built 2026-12-07, heard "vowels better": the vowels evened in the school's own singing. On one breath the vowels
     differ by 4 to 17 dB on a key ("oo" and "ee" 4 to 6 dB over "ah" at the median), and not as the notes'
     practice (src/singer_data.h, practised again today for these two voices) knows them: the classical
     schools open the mouth their own way. The dynamics practice now sings "uoie@" too on every key at the
     usual pressure (SingerDynRow::vowel) and the level after the voice takes each vowel's step off
     (`PJ_SINGER_DYN_VOWEL` 1). Probed: the five vowels within 0.1 dB on a key at the usual pressure (4.5 to
     14.3 before), within 2.3 dB at a quarter and at twice it, one key 4.1.
   - Built 2026-12-07, heard "wander seemed ok": the pitch and the vibrato alive. The owner: "sound before vibrato can be
     fluctuating a few cents, too, now it is surprising too stable, and in vibrato the frequency is not stable,
     nor the amplitude, both should fluctuate to some extent (but not excessive), perhaps like 6 % the vibrato
     amplitude should change and the mid frequency could fluctuate 3 cents"; "with blooming and resonances, the
     vibrato turning points (amplitude) and mid frequency fluctuations will have a complexifying effect". The
     line's pitch row p now sings (added to the aim): its wander 2 cents over 0.9 s (solved: sd 1.9 c, nine
     tenths within -3.2 .. +3.1). A row's wander can be a share of where it is pulled (LineRowDef::noiseRel):
     the vibrato's extent 6 % of itself over 0.35 s (solved: sd 4.6 %, nine tenths within -7 .. +9 %).
     `PJ_SINGER_PITCH_WANDER`, `PJ_SINGER_LINE_WANDER` scale them. The vibrato's rate does not wander yet.
   - Built 2026-12-07, heard "beautiful, exactly what I wanted" (the mezzo's held notes): a delayed vibrato grows by doublings (the owner: "it might be nice if it
     started slower from 0.5 to 1 cent, then from 1 to 2, then from 2 to 4, i.e., exponential slow growth of the
     vibrato", "until s-curving it to the target level"). The extent is a logistic curve of the urge's whole
     way from -1 to 1 (`vibGrown`, `PJ_SINGER_VIB_EXP`, from `PJ_SINGER_VIB_START_C` 0.5 cents); the urge
     rises with `PJ_SINGER_VIB_EXP_TAU` 0.3 s from 0.75 of the delay, quicker where the note has no room. On a
     3.5 s note: 1 cent at 0.92 s, 2 at 1.00, 4 at 1.10, 8 at 1.20, 16 at 1.34, 24 at 1.54, 30 of 33 at 1.98.
   - Built 2026-12-07, not yet heard: the mezzo's top in tune. Her A5 on "ah" sang 109 cents flat (G#5 30), her
     "ee" 82 to 183 cents flat from F#5, at every breath: the tract's sound on the folds, which the sopranos
     are shielded from throughout (setTractShield). A woman's voice that is not a soprano now gets the shield
     at her top only (Expr::shield, new in src/puhuja; `PJ_SINGER_TOP_SHIELD` 0.75, from 7 keys under her
     highest to all of it 3 under), so the voice below is as it was. Probed on keys 72 .. 81, five vowels,
     three pressures: all within 5 cents. The dynamics practised again with it: every key of the mezzo now in
     tune down to 23 dB and more under the usual breath (the top two keys had 4 to 6 dB).
   - Built 2026-12-07, not yet heard: the vibrato taken away again, once in a song (the owner: "once in a song a
     vibratoed high note can go back in vibrato to no vibrato, if harmony develops during that long note from
     dissonant to 'perfect harmonic' and the next noted is not vibrated much -- you can consider such a note
     double decorated"; "can be decided spectrally ... the longest under sharpest dissonance release ... dissonance
     goes away (through spectral decay, decay, reverbration, or the note ending) -- I am only interested in
     dissonance against the singers planned harmonics of the vowel being sang"). The roughness (Plomp and
     Levelt) between the singer's harmonics on that vowel (three formants) and the others' partials as they
     stand at each moment (struck and plucked notes dying, every note falling off after its end), against a
     semitone clash at full strength. The note: 1.6 s and more, in the part's upper third of keys, with a
     vibrato, rough at `PJ_SINGER_VIB_UNDO_ROUGH` 0.1 and more, then under a third of that to its end; the
     next note's vibrato under `PJ_SINGER_VIB_UNDO_NEXT_S` 1.2 s. One in a song: the longest x the roughest.
     The vibrato shrinks as it grew (`PJ_SINGER_VIB_UNDO_TAU` 0.3 s), 0.7 s of it sung first, 0.5 s left.
     `PJ_SINGER_VIB_UNDO=0`: not; `PJ_SINGER_LINE_LOG=1` prints each long high note's figures. Après un rêve,
     Gute Nacht and O Mistress Mine have no such note (roughness at most 0.18, never let go under a plain next
     note); a four-bar test (E5 over F-A-C-F, then C major): 28 cents at 6.6 s to 2 cents by 7.4 s.
   - 2026-12-07, the owner: "let's only consider the vibrato to be taken away if it is the same note to be held --
     it doesn't need to be perfect in the sense of dissonance, that is just one way to choose the note if more than
     one qualifies". So: any long high held note with a vibrato and a little-vibrated next note may be the one;
     a roughness let go is no longer required, it ranks (length x (0.2 + the roughness let go)) and times the
     removal; without one the vibrato goes `PJ_SINGER_VIB_UNDO_AT` 0.6 of the way through. Après un rêve: the
     F5 at 103.8 s (2.4 s long), from 105.1 s. Gute Nacht: no long high note. Not yet heard.
   - Found and gone round 2026-12-07: a burst at "pour m'enfuir" (Après un rêve, 1:06, the owner heard it), the
     voice 4000 times its size for 30 ms: the French uvular r straight into a nasal (src/puhuja/CHANGES.md).
     The singer makes such an r at the soft palate (`PJ_SINGER_UVULAR_NASAL_X` 0.60). `PJ_SINGER_BURST_LOG=1`
     prints each phrase's largest raw sample against its mean: now 9 to 19 in the three songs.
3. **The lungs and the breath plan,** with the plosive breath. (H7)
4. **The time is the singer's** (section 12, row 1): one sung pass, rehearsal, consonants on their landmarks; the five
   languages' missing sounds; the intelligibility check. (H3, H9, H10)
5. **The cascade:** today's styles (Baroque to pop) as files, the licence, the "never adds" tests. (H12, H24)
6. **The register row and the mechanisms** (section 12, row 4): the passaggio drills, falsetto, the flip, a yodel.
   (H18, H23)
7. **Capture and channel** (section 11), and the radiators in the room (11.5). (H22)
8. **Singing together:** harmony singers and duets on follow; then the choir's seats on the same rows. (H21)
9. **Outward, a tradition at a time:** its tuning, its oscillations and ornaments, its grammar, its language, the
   mechanism it needs. The order is the owner's pleasure.

## 18. Open questions for the owner

1. **Two states instead of one.** The line (about 25 rows, the phrasing equation) and the body (about 20) are kept
   apart, with the practised technique between them. SingingODE.md had them in one table. Answered 2026-12-06: "Yes,
   this is correct."
2. **The palette's words** (weight, air, press, ring, depth, open, nasal, grit, cry, speech). Answered 2026-12-06:
   "I like the palette words". Kept.
3. **puhuja's planner keeps the articulation** for now, with the time given by the singer (8.1). Answered 2026-12-06:
   "we can continue now to depend on puhuja and make a possible split later".
4. **Schools are lists of aims and the practice makes the tables** (5.3): heavier to compute than hand-set tables,
   but every voice gets every school. Answered 2026-12-06: "Ok!"
5. **Style files as text, compiled into a table** (9.2). Answered 2026-12-06: "style files can be compiled -- I am
   not afraid of code, I can always recompile". Compiled.
6. **The first voices and styles** for steps 1-5. Answered 2026-12-06: the Lieder's mezzo and baritone, "because I
   have music xml files for it".
7. **The recitative's appoggiaturas** (60-90 % of feminine endings) and **Bach's chorale fermatas** (breaths or
   holds). Answered 2026-12-06: "I don't have answers for these. Try something and let's iterate." First values
   **[A]**, to be heard as pairs when recitative and chorales are sung, and moved by the owner's ear:
   - **appoggiaturas on 75 % of feminine endings:** always at a sentence's end and on a stressed, loaded word; left
     out mostly in quick dialogue and where the same ending has just had one. Heard against 60 % and 90 %.
   - **a chorale's fermata is a line end with a breath:** the note about a quarter longer than written, a full breath
     together, the next line on in tempo; only the last fermata of the chorale is a true hold. Heard against plain
     holds (time stopped at every fermata) and against no lengthening at all.
8. **Round 2 of the requirements** was to come before the design. Answered 2026-12-06: "Decide yourself. I am not
   building new requirements now." Decided: no round 2 as a phase of its own. The design stands on round 1 and the
   reviews. A requirement is corrected where the work meets it: when a style, a language or a mechanism is built,
   its entries in the per-style documents are checked then (their "to check" marks, the reviews' corrections), and
   what is heard goes into the style's file with its date. Next is the architecture for steps 0-2 of section 17, on
   the Lieder's mezzo and baritone.

Added by the owner with that answer: the radiators' shapes and their connection to the room (11.5).
