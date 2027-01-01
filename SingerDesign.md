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
   - Built 2026-12-10, heard and approved 2026-12-10: the scat styles' fold and vowel rules as palette rows. The folds' closure by
     the syllable's weight (an accent pressed, an unweighted syllable let apart, a hummed ghost note further) is on
     the press row as the adduction - 1, and an unweighted syllable's vowel reduced towards the neutral one is on
     the speech row; both are gestures on the notes, prepared, the folds' arriving in 20 ms and the tongue's in 50
     (`PJ_SINGER_PALETTE_ROWS`; 0: note by note as before). What needs the vowel's sung length (a quick note's
     reduction) and the accent's onset (its pulse and opening over the first 40 to 60 ms) stay on the note. On the
     blues an octave down, the adduction asked goes 0.93 -> 1.17 -> 1.25 into an unweighted syllable where it
     stepped, and the reduction leaves over 0.1 s.
   - Left, 2026-12-10: the pitch row for the practised ways (the leave, the arrival, the overshoot between notes).
     The pitch is the voice's own line through knots at the singer's anchors (CHANGES.md 2026-12-10: monotone, no
     sinking after a note is reached), practised against the ear (the intonation table) and heard approved; the
     pitch row carries the wander and what the manners add. Moving the ways onto the row would replace that
     machinery and its practice; it waits for a reason heard in the singing. The tongue's and lips' pitch rules
     wait for the body's rows.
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
   - Measured 2026-12-10, the director's part of the balance (not built): the voice against the piano, both by the
     ear's weighting in 0.4 s, the voice as the whole render less one with the singer's fader at 0, where the voice
     sings (within 6 dB of its median): Gute Nacht +7.4 dB (median), under the piano in 30 of 595 windows, at worst
     -4.9; Après un rêve +12.7, 5 of 345, -4.2. Where it is under, the piano plays at its usual velocities (33 to 42,
     median 33): the voice's own soft moments over the steady chords, not an accompaniment pushing up. Nothing given
     until a song where the ear asks for it.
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
   - Built and heard 2026-12-25 (the owner: after is better): the soprano's shield 0.55, from 0.75 (`PJ_SINGER_SHIELD_SOP`), and on
     "ah" and "oh" up again from G5 to 0.95 at A#5, by the square of the way (`PJ_SINGER_SHIELD_SOP_AH`; 0.65 on G#5, 0.78 on A5).
     At 0.75 her loud G5 and G#5 swung in a cycle twice as long (the half pitch -8 to -20 dB) and F#5 sang 20 to 40 cents
     sharp; at 0.55 throughout, G#5 broke on "oh" (140 cents flat), at 0.6 on "ah" (74). C4 to C6, five vowels and a mixed line, three
     orders, p, mf, f: 1350 notes, none over 15 c off, none with a half pitch (at 0.75, p and f, two orders: 4 and 6 of 500).
     Her high notes after a rest, from a semitone below, a third above, a fourth below: 165 clean (3 bad before). A line of high
     notes only is sung too softly to show the fault: test it in lines that climb. Left: A5 "ah" joined to G#5 "ah" 16 cents
     sharp (22 before). Her intonation table is a semitone off on most keys with the ear off (tuned for older folds), but
     sung without it she is the same: the ear has the pitch within 0.1 s.
   - Built and heard 2026-12-25: no steps in the singers' lines. The owner, of a baritone's crescendo with `PJ_REG_SQ=2`: better,
     but "the volume come in 'steps'", as of a control running at 20 ms, "sometimes in the pitch of the singers, too", and
     in the vowel's colour. After: "now the stepping is gone, never put such steppings back into my synths". Found and mended:
     the breath stood still at the voice's soft limit and set off at a corner (`PJ_SINGER_DYN_FLOOR_ROUND`, 1.5 dB); the breath
     paid for the closure went along straight lines between the practised figures (`PJ_REG_SQ_SMOOTH`, a monotone cubic and
     rounded ends); both now pass a leaky integrator forwards and back (`PJ_SINGER_BREATH_TAU`, 0.1 s): the crescendo's steepest
     rise 5.0 -> 2.9 dB in 0.1 s. The point 60 ms before a syllable had the mouth, the colour, the ring and the folds'
     closeness at nothing (`PJ_SINGER_JOIN`, 3: from where the note before ended); by measure the sound at the joins is the same.
     The mouth, the colour, the ring, the nose and the folds' closeness pass an integrator too (`PJ_SINGER_COLOUR_TAU`, 0.03 s):
     a mezzo's mouth had gone from 0 to 0.48 in 12 ms between two close notes.
     The men's cycle jitter, 9 cents rms at 9 to 58 Hz on a held D3, is a quarter (`PJ_SINGER_JITTER_X` 0.25): 3.9 cents.
     With these the baritone's closure follows the level twice as far (`PJ_REG_SQ` 2; the others 1, not heard with 2).
     Test: singer_steps.
   - Built and heard 2026-12-25 (the owner: after is better): the soprano's subharmonic at the -45 dB asked for on 2026-11-27
     (`PJ_SINGER_SUB` 0.0014, from 0.0135; 0: none). The old amount had come to sound at -28 dB (the middle of C4 to C6 at forte,
     two vowels; the loudest tenth over -21), on F#4 to C#5 the most: 22 of 125 notes with the half pitch clearly there, none
     with 0. Now -46 and -39. Not the fold coupling: 2.5 for 4.375 gave the same. The sharp F#5 at
     forte: the shield, above.
   - Built and heard 2026-12-24 (the owner: after is better): the same shield at the countertenor's top (`PJ_SINGER_TOP_SHIELD_CT` 0.75, none on A4,
     all of it from C#5; 0: as before). On D5, D#5 and E5 the tract's first resonance ("ah", "eh", "oh") held the folds 30 to
     100 cents flat or in a cycle twice as long. Notes with no pitch, over 15 c off or with the half pitch over -25 dB, five
     vowels at p, mf, f: joined C5 to E5 18 of 60 -> 0, begun from silence C5 to E5 31 of 75 -> 2 (D5 "eh" +21 c, E5 "ee"
     half pitch -20 dB, both at f). 0.5 left D#5 "ah" 20 c flat; 0.9, and a fold coupling of 2, were worse from silence. The
     spike in his tension by pitch (src/singer_data.h, keys 76 to 80) is not the cause: smoothed, the same.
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
   - Built 2026-12-07, heard 2026-12-08 "intone versions are better": the intonation practised with the ear off (the owner: "intonation
     improvements, I feel there is a 'listening-to-oneself' intonation control system, but having an intonation
     table for all pressures, could help to get it approximately correct without having to go too deep and then
     recover etc. Practicing with the intonation hearing control off could build a 'muscle memory' for this").
     The size of it: with the ear off (`PJ_SINGER_EAR=0`) a held note comes out 60 cents off for the mezzo and 43
     for the baritone at the middle, a tenth of the cells over 128 and 103, the worst 290 and 210 (the mezzo's
     F#4 on "ah" +23 at a tenth of the usual breath to +271 at 2.6 times it; her A4 -90 to +151; the baritone's
     D4 +5 to +197, his D3 -71 to +69): some 150 to 250 cents over the pressures on one key, 20 to 60 between the vowels on one
     breath, and the colour's shelf on the flow (`PJ_SINGER_COLOUR_DYN`, by the level) moves it as much again
     (her A4 +50 cents at +4 dB of it, +135 at +8, -51 at -8). The ear took all of that up at every note.
     **The process** (repeatable; src/jazzsinger.cc `practiseIntonation`): `./pajupilli -singer-intonation
     [voice ...]` (none named: the mezzo and the baritone; `all`: every voice), then build again. Each voice
     sings a held note on every key of its range, on "ah oo oh ee eh uh", at the dynamics practice's eleven
     pressures and at five shelves (-8 .. +8 dB), the ear off and the breath held at the pressure outright; a
     round takes the miss off the folds' tension and sings again (4 rounds at most, the further shelves begun from
     their neighbour's), from nothing each time: it never reads its own table. Written to the generated
     src/singerintone_data.h (cents by voice, key, shelf, vowel, pressure; the other voices' rows there are kept,
     read from the binary, so build before practising a further voice; a voice with no rows sings as before). It
     prints the miss before, after each round, and the cells left outside 3 cents (`PJ_SINGER_INTONE_TOL`):
     mezzo median 60.2 -> 4.2 -> 0.2 -> 0.1 -> 0.1 cents, 14 of 8250 cells outside; baritone 43.3 -> 2.2 -> 0.6 ->
     0.4 -> 0.4, 12 of 9900; none silent. 27 minutes on 32 threads for the two (9 CPU hours;
     `PJ_SINGER_INTONE_JOBS`). **To be run again** after any change to the voice model (src/puhuja, kVoices), the
     shields, the pitch controller's timing of cycles, the tension by pitch (src/singer_data.h) or the dynamics
     table (only whether a voice has one counts: a voice without has no shelf and its plain cells are repeated).
     **The check**, writing nothing: `PJ_SINGER_INTONE_PROBE=1 ./pajupilli -singer-intonation [voice ...]` sings
     with the table built in and prints what is left (`PJ_SINGER_INTONE_PROBE_STEP=3`: every third key, 3 minutes;
     `_HALF=1` and `_TILT=dB`: between the table's cells; with `PJ_SINGER_INTONE=0`: without the table). Now: on
     the cells median 0.1 (mezzo) and 0.7 (baritone) cents (the baritone sung again is not quite as practised: 101 of
     3300 cells checked over 3 cents, the worst 7; why is not looked into); half way between pressures and shelves median 1.0,
     nine in ten within 3.8, the worst 20, where without the table it is 50 / 113 / 256.
     **In a song** (`PJ_SINGER_INTONE`, 1; 0: off; `PJ_SINGER_INTONE_X`: x it) the table's cents are the folds'
     tension known beforehand at each point of the expression line, by the key, the vowel, the pressure blown and
     the shelf of that moment (puhuja's new `Expr::prior`: unlike `Expr::cents` it does not move the pitch meant,
     so the ear does not steer towards it); the ear stays on for the rest. Who owns what: the tension by pitch
     (`PJ_SINGER_KNOWN`) keeps what it has and this table was practised on top of it; a note with its own
     practised trim (`PJ_SINGER_TABLE=2`) is left to that; the jazz schools are not practised and get none.
     **Measured.** The ear off, table off -> on, the middle of the notes' second halves against the note:
     the ladders pppp .. ffff 76 -> 2.9 cents (mezzo A4) and 39 -> 2.4 (baritone A3); Après un rêve 78 -> 22,
     Gute Nacht 32 -> 13 (in a song the mouth, the folds' opening and the consonants move the pitch too, which the
     held practice does not know). The ear on (0.2 a cycle, the default): what the ear has to correct falls
     (its correction's mean size, puhuja's own trace: Après un rêve 76 -> 23 cents, Gute Nacht 35 -> 16), but the
     pitch heard hardly changes: the miss against the pitch meant 50 to 150 ms after the voice starts 5.7 -> 5.9
     and 7.1 -> 7.1 cents, in the 30 ms after a change of note 13.9 -> 13.9 and 14.3 -> 14.8, the furthest cycle
     past the note 53 -> 59 and 63 -> 56; on a test line changing between pp and ff every two notes the same
     (2.5 -> 2.7, 3.6 -> 3.1). The ear at 0.2 settles in a few cycles, so there was little going "too deep" left
     to take away; no less overshoot was measured. Where the table shows is a slower ear: at `PJ_SINGER_EAR=0.05`
     the baritone's miss 50 to 150 ms in is 20 cents without the table and 7.5 with (the mezzo 12 and 10.5). So
     the table makes a gentler ear possible; the ear itself is left as it was heard and approved.
   - Built 2026-12-08 on the owner's word ("perhaps there are more possibilities for 'head resonances' than the
     nasal resonances, since the singing sounds still like it is throaty and not full classical singing --
     perhaps let a voice coaching expert look into this"), not yet heard, off by default: the trained singer's
     throat (section 12, row 2: the epilarynx, the larynx's height, the velum's offset; the whole account in
     research/singer_head_resonance.md).
     **Found.** Throaty by the book: every vowel was sung half way to a pharyngeal "ah" (the fixed openings
     `PJ_SINGER_CLASSICAL_OPEN`, `PJ_SINGER_HEAD_OPEN` and `PJ_SINGER_AH` together), so the first resonance sat
     near 800 Hz on all five vowels (the baritone's "ee" at D3: 785 and 1490 Hz), with the tongue root 0.64 cm^2
     from the back wall. The space over the larynx tube was 3 to 4.6 times the tube's opening, the baritone's
     upper resonances at 3.0, 3.5 and 4.2 kHz: no cluster. His ring in Gute Nacht (the strongest partial of
     2-4 kHz against the strongest below, the singing power ratio): -27.4 dB; the mezzo's in Après un rêve
     -16.8, much of it from the six resonances laid on after the voice (`PJ_SINGER_HEAD`). The folds swing small:
     a mean flow of 30 to 60 cm^3/s, a closed quotient of 0.33 that never moves.
     **Built.** `PJ_SINGER_THROAT=1` (puhuja's `Synth::setSingTract`): the larynx tube one width on every vowel
     (0.45 cm^2 over 3.2 cm), the space over it wide (6 cm^2 for a man, 3 for a woman), the tongue root off the
     back wall (1.2 cm^2), the larynx 1 cm lower still; a woman's by her voice's size. The fixed openings can
     then be halved (`PJ_SINGER_AH=0.1 PJ_SINGER_CLASSICAL_OPEN=0.15 PJ_SINGER_HEAD_OPEN=0.05`): candidate A.
     Candidate B adds the men's folds moved by the whole of the air's pressure (`PJ_SINGER_DRIVE=1.0
     PJ_SINGER_DRIVE_WOMAN=0.42`, puhuja's `Synth::setFoldDrive`; the speech fit's share is 0.42) and takes the
     outside resonances off (`PJ_SINGER_HEAD=0`), so that the ring is the tract's alone. The piriform recesses
     (`PJ_SINGER_PIRI_HZ`) and the velum left a little open (`PJ_SINGER_VELUM`) are built and were tried: no gain
     measured, off.
     **Measured,** the voice alone, before -> A -> B. The baritone's ring -27.4 -> -19.5 -> -17.9 dB, its centre
     3.06 -> 2.70 -> 2.66 kHz, his spectrum's strongest place 785 -> 580 Hz; the mezzo's ring -16.8 -> -11.5 ->
     -15.9 dB, its centre 3.16 -> 2.94 kHz, and in B her spectrum's strongest place 1.5 kHz -> 660 Hz. The
     pitch is held as before (the baritone's median miss 5.7 cents, the mezzo's 8.8). The notes' level spread
     2.37 -> 2.28 -> 2.79 dB (baritone), 2.04 -> 2.62 -> 2.44 (mezzo): the level and intonation tables are the
     old voice's, not practised again. The singer's tests: 0 failed at the defaults, with A and with B.
     **Open.** A held note with a partial just under the first resonance goes loud and dull (the baritone's
     held E3 on "ah"), more so with the folds' drive: the resonance aims (section 12, row 5) are the cure. The
     closed quotient does not follow the level or the register (step 6). If a candidate is kept:
     `-singer-practice`, `-singer-dynamics`, `-singer-vowels` and `-singer-intonation` again.
   - Built 2026-12-08, not yet heard, off by default (`PJ_SINGER_FTUNE=1`; off: bit-identical): the resonance aims
     (section 12, row 5; sections 4.2, 5.2, 5.5; the whole account in research/singer_formant_tuning.md), on the
     classical throat's open point above.
     **Built.** The tract's resonances computed from the shape as sung (src/sing_formant.cc `tractResonances`;
     puhuja's `Synth::setShapeProbe`); a cover in puhuja's expression line (`Expr::cover`: lips rounded and
     forward, larynx lower), which with the opening makes one axis of the mouth's shape; the practice
     `./pajupilli -singer-formants` (src/singerformant_data.h: a voice, a throat, a vowel sound and a key at
     twelve shapes: both resonances, the level, the ring, the pitch's miss); a plan per voice, a best path over
     the keys: the vowel kept, a booming key stepped off its partial, a woman's first resonance not under her
     pitch nor her pitch just under it, a man's left under the second partial from his passaggio up (cover, not
     the yell), neighbouring keys even; sung per note, eased over 90 ms from the note before. Classical schools
     only. The table holds the baritone and the mezzo with candidate A's throat; other voices sing as before.
     **Measured,** candidate A -> with the aims. Held notes at one breath pressure, the level's mean step between
     neighbouring semitones: baritone a 2.30 -> 1.15 dB, e 2.34 -> 0.91, i 1.31 -> 0.69, o 1.83 -> 1.06, u 1.20
     -> 0.65; mezzo a 1.68 -> 0.78, e 1.98 -> 0.69, i 1.50 -> 1.23, o 0.95 -> 0.54, u 1.92 -> 1.47; the range on
     "a" 16.8 -> 11.1 dB (baritone), 9.5 -> 4.4 (mezzo). The baritone's E3 on "a" in a sung scale: 4 dB less
     loud, its singing power ratio -32.4 -> -25.3 dB. The mezzo's "i" and "u" above D5, pulled flat with the
     pitch just under the first resonance (71 cents on a scale): within 11 cents. The songs' medians hardly
     move (the baritone's ring -19.4 -> -20.0 dB, the mezzo's -11.5 -> -11.0; the notes' level spread 2.30 ->
     2.48 and 2.61 -> 2.49 dB; the pitch as before, the mezzo's one note over 30 cents off gone).
     **Open.** Sung scales stay uneven (the mean step on "a" 2.1 -> 1.3 dB for the baritone, 2.3 -> 1.5 for the
     mezzo; the mezzo's "u" worse): the level tables are the old throat's and correct booms that are gone
     (with `PJ_SINGER_DYN=0` the same steps are 1.5 -> 0.9 and 1.2 -> 0.7). The vowels are kept where the
     singer has them, not pulled apart (`PJ_SINGER_FTUNE_VOWEL=0.5` does it: a variant to hear). The second
     resonance is practised but no rule uses it (a tenor's top). If kept: `-singer-formants` first, then the
     other practices again with the aims on.
3. **The lungs and the breath plan,** with the plosive breath. (H7)
   - Built 2026-12-08, not yet heard: the singer's lungs, a first part (`JazzSinger::planAir`, `PJ_SINGER_LUNGS`).
     Found: the voice model's lungs never run low (a ten-second phrase takes 0.2 l of it), every breath in was
     the same 0.47 s, and a phrase that followed its last note at once had its breath cut away whole: in Après
     un rêve 17 of 19 breaths were never heard. Now: each note's air from the practised flow (the dynamics
     table's new column; 50 cm^3/s + 0.6 x the model's, assumed), a vital capacity by the voice (assumed),
     each breath as deep as the phrase to come needs (looking ahead where a later breath has no time), its
     length the air at 3.5 l/s and 0.1 s, its time the silence and else taken from the note before (0.3 of it
     at most, 0.7 s). The voice is told the length and the air (puhuja's setFirstBreath). Après un rêve: 19
     breaths of 0.12 to 0.72 s, all heard (mean 0.33 s); Gute Nacht: 30, 0.12 to 0.44 s. `PJ_SINGER_AIR_LOG=1`
     prints the plan. Open: breaths added where the air runs out (4 of Après un rêve's phrases end under 0.2
     of the lungs), a word-final t, k, p or d as a place, the plosive breath, the lungs heard in the tone.
   - Built 2026-12-08, not yet heard: no breath inside a word, and breaths where the text allows. The words on
     the screen (-out_mp4's karaoke) showed phrases broken inside words ("ter-re", "lumiè-re": a phrase end by
     the notes alone after a long syllable), and with the lungs the singer breathed there. A phrase beginning
     inside a word with under 0.35 s of rest before it is sung on with the one before (`PJ_SINGER_WORD_WHOLE`);
     a phrase past `PJ_SINGER_PHRASE_MOST` 11 s takes a breath at a word's beginning: after a comma or stop in
     the text, after a long note, after a rest, near its middle. Après un rêve: 22 phrases, the longest 12.6 s,
     2 ending under 0.2 of the lungs; Gute Nacht 30, none.
   - Found 2026-12-08 (the owner: "in 'inconnues' the female singer has a hickup"), in Après un rêve's voice
     alone: "in-con" silent for 1.2 s inside its phrase, "l'au" of "l'aurore" for 0.25 s (a pause of two or
     three of the voice's 15 ms stops after a closing consonant, and the next syllable had no voice: rests under
     `PJ_SINGER_REST_LEAST_MS` 60 are now sung through, was 20; why the voice does not start again is open in
     src/puhuja); a 0.34 s note at 2:02 25 dB down (let go into a 0.06 s gap: `PJ_SINGER_RELEASE_GAP` 0.12, was
     0.05); a 0.07 l gasp after "inconnues" (`PJ_SINGER_AIR_LEAST` 0.2 l). The check: each note's level against
     its four neighbours' (PJ_SINGER_LABELS + PJ_SINGER_DUMP); two notes are still 10 dB under (0:44 key 63,
     1:12 "lu-" key 68): French vowels the vowel evening has no row for, open. `PJ_SINGER_RAW_AT=T` prints the
     phrase at T: the raw voice's level, its sounds and what was asked of it.
   - 2026-12-08, the words (not yet heard): a phrase does not break, nor a breath come, after a word that leans
     on the next (an article, a preposition, a pronoun, "et", "comme": the owner, "'la terre' should be continued
     phrasing without a break between"); a karaoke row is one sung phrase. A translation printed under the first
     verse is not sung (Après un rêve sang the Italian's "mor" and "vo" where the French has no syllable), and a
     tied note with a syllable of its own is sung anew ("tris-te" was lost in a tie).
   - 2026-12-08, the words' vowels evened by their own practised rows (not yet heard): `./pajupilli
     -singer-vowels` (6 min) holds each vowel the readers make (20: French u, eu, the four nasal vowels, German and
     English ones) on every key of the mezzo and the baritone and writes its level against "ah" to
     src/singervowel_data.h; before, a vowel borrowed the nearest of the six of the dynamics practice (the nasal
     "un" was evened as a schwa, 9 dB wrong on E-flat 4). Après un rêve: the notes' spread against their
     neighbours 3.6 -> 2.9 dB. `PJ_SINGER_VOWEL_OWN=0`: the six. Open: two short notes on G-sharp 4 still 8 dB
     under ("lu-" 1:12, 1:22), "vers" on C5 8 dB over: not the vowel, the short note in its context.
   - 2026-12-08, later (the owner on the words and vowels: "much better, fix still open topics"; these not yet
     heard):
     - The silent syllables' cause, in src/puhuja: a pause's event waits 40-60 ms after a voiceless fricative or
       plosive and then stops the breath; in a rest shorter than the wait it came after the next sound had begun
       and the breath stayed off. Mended there (CHANGES.md); the burst at the uvular r before a nasal no longer
       comes either, and its way round is off (`PJ_SINGER_UVULAR_NASAL_X` 0). Rests under 60 ms are still sung
       through, as heard.
     - A vowel before m, n, ng keeps the velum shut to the last 60 ms (`PJ_SINGER_NASAL_LEAD_MS`; puhuja's
       `setSungNasalLead`): speech's nasalization through a share of the vowel took 7-10 dB off a held vowel.
     - The level heard (`PJ_SINGER_HEAR_LEVEL` 0.7, at most 8 dB; `PJ_SINGER_HEAR_LOG`): each note's vowel as it
       sounded against the level meant, what it is off by against the phrase's middle taken back. The spread of
       the notes against their neighbours: Après un rêve 2.7 -> 1.9 dB, Gute Nacht 3.4 -> 2.4, none over 8 dB (were
       1 and 10: "das" 11 dB over, "lu-" 8 under).
     - The vibrato by the dynamic (the owner: "in piano or pianissimo, I'd expect less vibrato, perhaps 60 % of
       the amplitude of vibrato in forte"): `PJ_SINGER_VIB_SOFT` 0.6 of the extent at piano and under, whole
       from forte, mezzo forte 0.9; by the written mark with the line's L on it (Gute Nacht, all pp: 0.6).
     - The check: tools none yet; scratch notecheck.py on PJ_SINGER_DUMP (now one singer's only) + PJ_SINGER_LABELS.
   - 2026-12-08, a choir's score (the owner: "Karaoke-style visualizations for SATB music (even with further SATB
     divisi)"; not yet heard). src/musicxml.cc: a sung part with two voices on its staff, or chords in a voice, is
     a singer a line (its own track and channel; `PJ_MXL_LINES=0`: one singer a part, the lower notes harmony
     singers as before); a line under 8 notes and 15 % of its part stays with the line above. A voice with neither
     note nor rest where the voice above has a note sings that note (a unison written once). A line without words
     is lent them from the nearest line with words, by the notes begun together (`PJ_MXL_LEND_WORDS=0`); a word it
     reaches up to two quarters late is taken then. The voices by the part (women, men) and the line's place:
     soprano or mezzo, contralto; tenor, baritone or bass. src/main.cc writeKaraoke: the singers from the top;
     those singing the same words together share a row, the others have rows under it, each filling by its own
     time, named S A T B (S1 S2 in a divisi) when there is more than one row.
   - 2026-12-08, the other voices practised (a choir needs them; not yet heard): the dynamics and the words'
     vowels of soprano, contralto, tenor, bass, countertenor and profondo, each practised apart
     (`PJ_SINGER_PRACTICE_VOICE=tenor PJ_SINGER_PRACTICE_OUT=FILE ./pajupilli -singer-dynamics`, the same with
     `-singer-vowels`; six at once in 4 minutes) and joined into the tables by `tools/singertables.py TABLE FILE...`
     (the mezzo's and the baritone's rows untouched); the intonation of soprano, contralto, tenor and bass by
     `-singer-intonation`. Found on the way: a syllable beginning with the consonant that closed the note before
     ("ter-ra", "Deus Sabaoth") lost its vowel's place, and with it its level, its line and its karaoke syllable
     (the voice joins the two consonants into one; `PJ_SINGER_JOINED_CONS`).
     With their own dynamics the contralto sang 7 dB and the tenor 5 dB under the mezzo and the baritone: the
     level heard now also brings a phrase's middle to the level meant (`PJ_SINGER_HEAR_LEVEL_WHOLE` 1); the four
     of the hymn alone, dry: -16.2, -17.1, -16.4, -15.9 dB (were -17.6, -15.9, -15.3, -16.1 on the old mapping).
     A second voice on a staff is a singer only with 40 % of the fullest voice's notes (Après un rêve's bars of
     another rhythm for the Italian had made a second singer of it).
   - 2026-12-08, the choir's three faults (the owner: "fix the three things"; not yet heard). A chord's word
     stands at one of its notes (the lowest in the Te Deum's file) and is every line's that has a note in the
     chord: the upper half of a divisi had lost its words to the lower. A divisi's second half sings with the
     first where the section is not divided (`PJ_MXL_DIVISI_UNISON`), both 3 dB under (channel volume 84): it had
     sung the divided bars alone, in and out inside words. The karaoke: a word is not cut between two lines (a
     voice entering up to 8 s ahead keeps its word's beginning in its row), a row whose every syllable another row
     sings at the same time is shown with it, windows on the screen together stand under one another, a section
     whole is named by its letter alone. A bass with words is a singer of words, not the plucked bass
     (`PJ_SINGER_BASS_WORDS`).
   - 2026-12-08, Latin in two ways (the owner: "add singing in latin (both italian and german latin, and rules
     which one to use)"; not yet heard). Before, Latin went through the Romance spelling rules syllable by
     syllable (src/lyrics.cc `romance`): c and g soft, gn as n+j, ae and oe as e, h dropped, the stress always on
     the last syllable but one, no sound's articulation, nothing seen across a division ("gra-ti-a" kept its t,
     "ex-cel-sis" was eks-tʃel-sis). Now `latin` reads the word whole with its written division and sings it one
     of two ways (`PJ_LYRICS_LATIN=0`: the old rules):
     - The Italian (Roman) way, by the Liber Usualis' rules: c before e ae oe i y tʃ, cc there t-tʃ, sc ʃ, xc
       k-ʃ ("ex-cel-sis" ek-ʃel-sis); g there dʒ; gn ɲ; ch k; h silent, k in mihi and nihil; ti before a vowel
       tsi, not after s t x; x ks, gz in ex- before a vowel; z dz; qu and ngu with w; ae, oe = e; y = i; e and o
       open ("as in red", "as in for"; `PJ_LATIN_ROMAN_OPEN=0`: the closer ones); the s "slightly softened"
       between vowels is sung z (`PJ_LATIN_ROMAN_S=0`: s; a half-voiced s is not among puhuja's sounds).
     - The German way: c before e i y ae oe ts ("coeli" tsøːli, by oe = ö; "caeli" tsɛːli), cc k-ts, sc s-ts,
       xc ks-ts; g hard, gn g-n (not ŋn), ng ŋg; ch ç, x after a o u, k in "Christe", "chorus"; h sounded;
       qu kv; s voiced before a vowel at a word's start, after a vowel and after l m n r ("Sanctus", "Jesu",
       "excelsis" -lz-); sp, st as written; ti + vowel tsi; z ts; y ü; ae ɛː, oe øː; a closing b d g unvoiced
       ("sub", "ad"); the vowels closed in an open syllable and open where a consonant closes it or two follow
       (Do-mi-nus oː i ʊ, san-ctus a ʊ; a mute with l or r does not close: Patrem), -es and -os long, an
       unstressed final e open, not speech's neutral vowel. `PJ_SINGER_LATIN=at`: the same with the s never
       voiced, as in Austria and the south (by the knob alone).
     - The score's division decides what a pair of vowels is: in one syllable a diphthong ("lau-", "eu-ge" ɔʏ in
       German, "e-lei-son" aɪ in German), in two two vowels ("De-us", "e-le-i-son"). Kyrie eleison is read by the
       same rules (y, ch in Christe, the s of eleison). The stress: a written acute, a heavy last-but-one, the one
       before it when a vowel follows a vowel (not Ma-ri-a) or the word is in the list of short ones (Do-mi-nus,
       spi-ri-tus, ho-mi-ni-bus).
     - The sounds are written in IPA and given their articulation by a synth with the Italian or the German
       reader's settings (the voice takes the same settings); nothing changed in src/puhuja.
     - Which one (`latinDictionFor`, set from the score's composer by src/musicxml.cc): a composer of the
       German-speaking lands' choirs (Schütz, Bach, Haydn, Mozart, Schubert, Bruckner, Brahms, Rheinberger,
       Faist ...: a list of names) the German way; everyone else, and a piece with no composer (a MIDI file), the
       Italian; Handel, Hasse and J. C. Bach the Italian (their Latin was written for Italian choirs).
       `PJ_SINGER_LATIN=it` or `de` forces one. The log says which and why: "(Latin sung the German way: its
       composer (Anton Faist op. 36) wrote for the choirs of the German-speaking lands; ...)".
     - The language guess knows the liturgy's words and Latin's endings (Ave Maria, Kyrie, Sanctus, Agnus Dei,
       Panis angelicus are Latin; "Ave Maria, piena di grazia" Italian); "in", "a", "o" count for the languages
       that share them.
     - Check: tools/test.py `latin_diction` (20 words in both ways, the rule, the knob).
     - Open: French Latin (French composers before about 1900) is not built and falls to the Italian way, said
       in the log; the Austrian s is not chosen by rule; composers outside the list who wrote for German choirs
       (Caldara and Salieri in Vienna, Liszt) are sung the Italian way; the German long vowels by nature (dīxit,
       rēx) follow the syllable instead; the English and the Slavic traditions are not built.
   - 2026-12-08, Spanish and Portuguese (the owner: "sing in Spanish and Portuguese"; not yet heard). Both are
     read by rule (src/lyrics_iberian.cc; no dictionary but short lists of words): the word whole with its
     written division, each sound written in IPA and given its articulation by puhuja's IPA reader, as the other
     languages' sounds are; the voice takes the French reader's settings (p t k without a breath puff, a clear
     l). `PJ_LYRICS_TRACE=1` prints a song's sounds in IPA, a note a syllable.
     - Spanish: five pure vowels; b v, d, g as stops after a pause or a nasal (d after l too), else the
       approximants β ð̞ ɣ̞, also across words ("la boca" la βoka, "un beso" um beso); j and g before e i x; ch
       tʃ; ñ ɲ; y and hi- before a vowel ʝ; r one tap, rr and the r that begins a word or follows n l s the trill
       (two contacts, `PJ_LYRICS_TRILL_MS` 80); h silent; qu, gu, gü; x ks (x in México, Oaxaca; s at a word's
       start); n before b p m as m, before k g x as ŋ; s before a voiced consonant z. The stress by the written
       accent, else the last syllable but one after a vowel, n or s, else the last. A weak vowel (i u) beside a
       strong one is its glide (bien bjen, hoy oi̯, muy mwi), an accented one a syllable (pa-ís).
     - Its two varieties: Latin America's (c before e i and z as s; ll as ʝ), the default, and Spain's (θ; ll as
       ʎ, the sung diction's: `PJ_LYRICS_ES_LL` 0 ʝ, 1 ʎ). Spain's when the score says so: xml:lang es-ES, the
       words have vosotros or its verbs (sois, -áis, -éis, vuestro), or the title, composer or poet point there
       (Falla, Granados, Albéniz, Turina, Rodrigo, Obradors, Mompou, Lorca ...; zarzuela, flamenco, copla, jota,
       seguidilla; España, Sevilla, Granada ...).
     - Portuguese: the nasal vowels and diphthongs (ã õ, -ão -ãe -õe, a vowel before an m or n that closes its
       syllable, -am ɐ̃w̃, -em ẽj̃, muito); lh ʎ, nh ɲ, ch ʃ, ç s, j and g before e i ʒ; s between vowels z; x by
       its place (ʃ at a word's start and after a diphthong, z in ex- before a vowel, s or ʃ before a consonant)
       and by lists (táxi, sexo ks; próximo, trouxe s); qu, gu (tranquilo, aguentar with w); an i or u after a
       vowel its glide, not before nh or a closing nasal, l, r, z (ra-i-nha, a-in-da, sa-ir, ju-iz). The stress
       by the accent, the tilde, else the last syllable but one after a, e, o, -am, -em, -ens (and their s),
       else the last. The open and closed e and o: the accents (é ɛ, ê e, ó ɔ, ô o); closed before m n nh and in
       ei eu ou oi; else by lists of some 400 common words, the endings (-or -er -ez -oso -eza -elho closed;
       -el -ol -osa -ela -erra -eve, e before r or l and a consonant open) and the masculine -o's closing (novo
       o, nova ɔ, novos ɔ by the list); a word that is a noun with the closed vowel and a verb with the open one
       (gosto, choro, olho, jogo, começo) is the verb after eu, não, me, te, se, já, que ...
     - Its two varieties: Brazil's, the default (the one of most sung Portuguese: bossa nova, samba, MPB), by
       the 2007 norms for sung Brazilian Portuguese: final -e i, -o u, -a ɐ, the unstressed es- at a word's start
       is-; t d before i tʃ dʒ (noite, cidade, de); an l that closes a syllable w (Brasil, sol, alma); rr and the
       r that begins a word h (`PJ_LYRICS_PT_RR=1`: x), an r that closes a syllable the tap
       (`PJ_LYRICS_PT_CODA_R=1`: as rr, Rio's); an s that closes a syllable s, z before a voiced consonant
       (`PJ_LYRICS_PT_CODA_S=1`: ʃ ʒ, Rio's); a stressed a before m n nh raised and half nasal (cama, banho).
       Portugal's: the unstressed e ɨ (i at a word's start and before a vowel), a ɐ, o u; ei ɐj and a closed e
       before nh lh ɐ (Lisbon's); ou o; -em ɐ̃j̃; an s that closes a syllable ʃ, ʒ before a voiced consonant;
       rr ʁ; l kept and dark in every place (`PJ_LYRICS_PT_DARK_L`); t d plain. In both a final s or z before
       the next word's vowel is z (os olhos uz ɔʎus) and a final r there the tap. Portugal's when the score says
       so: xml:lang pt-PT, or its title, names or words point there (fado, Lisboa, Coimbra, Alfama, Mouraria,
       Tejo, Amália ...).
     - Sinalefa: two words on one note (the score's elision; an undertie or a space in a syllable too) whose
       vowels meet are one syllable: equal vowels one; the stressed vowel, else the more open, else the later is
       the note's; an i or u before it is the glide j or w (mi_al-ma mjal, de_a-mor dʒja); another vowel before
       it is sung short on the beat at the note's pitch (se_a- se̯a: `LyricSyl::lead`, 70 ms or a quarter of the
       vowel, `PJ_SINGER_LEAD_MS`); one after it is the diphthong's second part; Portuguese drops an unstressed
       final ɐ before a vowel (mi-nha_al-ma miɲawmɐ). The same choice inside a word the score writes as one
       syllable (his-tó-ria ɾjɐ; rio on one note hiw). Two words on a note with a consonant between: one after
       the other, as before.
     - New in src/puhuja (CHANGES.md 2026-12-08, `Synth::setIpaIberian`, off for speech): β (the approximant at
       the lips), ʝ (ç voiced), ɾ as one contact of the tongue tip (44 ms of the trill), ɨ (i half way to the
       neutral vowel). Already there and used: θ, ð and ɣ with the lowered mark (ð̞ ɣ̞: open, a weak hiss), x, ʁ,
       ɲ, ʎ, ŋ, the nasal vowels, ɐ.
     - The guess (`guessLyricLanguage` asks `iberianGuess` last): words Spanish or Portuguese alone have
       (el, los, y, muy, pero, corazón; não, com, meu, você, uma, coração) count two or three, letters and
       endings too (ñ, ¿ ¡, -ción, -idad, ll- / ã õ, lh nh, -dade), shared words one; the words are Spanish or
       Portuguese with two of the sure marks and more weight than the best other language's count. `xml:lang` on
       a lyric's text (or lyric-language) decides outright. `PJ_SINGER_LANG=es`, `pt` (the variety by the rules),
       `es-es`, `es-419` (or es-mx ...), `pt-br`, `pt-pt`; `PJ_LYRICS_ES_VARIETY`, `PJ_LYRICS_PT_VARIETY` (1 the
       default one, 2 Spain's, Portugal's). With `PJ_SINGER_LYR_LOG=1` the log says which and why: "singer lyric
       language: Spanish (Castilian) (marks of Spanish 27, of Portuguese 3; the variety: the score's title or
       names point to Spain ("falla"))".
     - The phrase's leaning words (6.6) have the two languages' articles, prepositions, pronouns and
       conjunctions.
     - Check: tools/test.py `iberian_lyrics` (31 Spanish words in both varieties, 58 Portuguese ones in both,
       the rules for the variety, xml:lang, the knob, ten sinalefas).
     - Approximate or missing, plainly: ʝ is one sound everywhere (no ɟʝ after a nasal or a pause); the
       approximants are the fricatives opened, not true approximants; a rest in the music is not seen by the
       reader, so b d g after one are soft where a pause would harden them (only punctuation and the song's
       start count as a pause); Spanish s stays s (no aspiration, no Andalusian or Caribbean ways, no River
       Plate ʃ for ll); Spanish x before a consonant is ks. Portuguese: the open or closed e and o of a word
       outside the lists and endings is a guess (default: open before -a -e, closed before -o); Portugal's
       homem, fome, telefone with ɔ and você with ɔ are sung closed; Portugal's b d g stay stops; no ɐj before
       j, ch, x (vejo, fecho); Brazil's i after a stop that closes a syllable (advogado) is not added; trans-,
       obs- before a vowel keep s; ɨ and ɐ are near shapes, not measured against speakers; a nasal vowel before
       a stop has no short nasal consonant after it; the new nasal vowels have no rows of their own in the
       practised vowel levels (src/singervowel_data.h: the nearest row). Galician, Catalan, Rioplatense,
       Caribbean, African Portuguese: not built.
   - Built 2026-12-10, heard 2026-12-10 ("got a little better but not perfect"; approved, refined below): **the plosive breath** (6.6). A phrase ending on a word's final t, k, p or d
     lets its air go out through the release; the breath after it is a quick fill with the mouth open, the belly
     dropped: in at 1.6 x the usual rate (5.6 l/s) and with no 0.1 s to set out (`PJ_SINGER_PLOSIVE_FILL`, 1.6;
     1: an ordinary breath). Gute Nacht: 14 of its 30 breaths (after "Nacht", "fort", "Mut" ...), 1.0 to 1.15 l in
     0.17 to 0.21 s (before, the same air in about 0.4 s); O Mistress Mine and Après un rêve end no phrase so.
     And the air check's breath inside a phrase counts a place after a word's final t, k, p or d
     (`PJ_SINGER_AIR_PLOSIVE_PLACE`, 0.8, under the punctuation's 2): in Gute Nacht with the check forced (lungs
     under 0.5) "fremd | zieh" is such a place, though the middle of the phrase still wins there; at the defaults
     the three songs need no added breath.
   - Built 2026-12-10, heard and approved 2026-12-10: **the lungs heard in the tone.** At a high lung volume the trachea pulls the
     larynx down and the folds lie looser; at a low one they press (measured on singers as the closed quotient
     against the lung volume). The folds' adduction x 1 + `PJ_SINGER_LUNG_TONE` (0.08) x 2 (fill - 0.5), the fill
     going down along the phrase from its breath's to what it leaves: in Gute Nacht's ten-second phrase at 114 s
     (the lungs 0.56 -> 0.33) the folds go from x 1.01 to x 0.97 of their rest, a small pressing towards the
     phrase's end. 0: not.
   - Fixed 2026-12-10: **the air plan's flows were every note's most.** The plan asked the dynamics table for a
     note's level against mezzo forte as if on the table's own scale, where 0 dB is over every key's loudest: every
     note's flow came out the voice's most (the level log showed the plan's asks, 0.0 and -6.5 dB, out of reach on
     every key). Now the level is the key's mezzo forte and the step (`mfDb`, as sing() asks it); the base flow,
     an assumption made with the error in place, 50 -> 100 cm^3/s: the mean flows 105 (Gute Nacht) and 114 cm^3/s
     (Après un rêve), a trained singer's at mezzo forte, and the loud phrases now take more than the soft (Après
     un rêve's largest need 2.30 -> 1.53 l, its mean breath 0.36 -> 0.32 s; Gute Nacht's 0.25 -> 0.24 s).
     `PJ_SINGER_AIR_FLOW_MF=0`: as before.
   - Built 2026-12-10, heard 2026-12-12 ("after is ok"): **the plosive breath taken at the release** (the owner on the plosive breath,
     2026-12-10: "got a little better but not perfect"). Found: the quick breath came at the next phrase's door: in
     Gute Nacht's gaps of 0.64 s the t's release, then up to 0.2 s of silence (in a small probe 0.3 s, and the breath
     itself not heard), then the breath. Now it begins 0.06 s after the note before ends (`PJ_SINGER_PLOSIVE_AT_S`;
     0: at the door) and is held until the phrase's first consonant (in the probe: its noise 0.24 s from 40 ms after
     the release, then 0.1 s quiet): puhuja's first breath takes a hold after it (`Synth::setFirstBreath`'s third argument, src/puhuja/CHANGES.md 2026-12-10).
4. **The time is the singer's** (section 12, row 1): one sung pass, rehearsal, consonants on their landmarks; the five
   languages' missing sounds; the intelligibility check. (H3, H9, H10)
   - Built 2026-12-08, not yet heard: **the rehearsal is silent, and the phrase is sung once**
     (`PJ_SINGER_REHEARSE`, 0: the four sung passes). puhuja plans every sound's time when it is told the sounds,
     before any sound is made, and the plan is exact (`PJ_SINGER_REHEARSE_CHECK=1`: the sung times against the
     planned, 0.000 ms in every phrase of Après un rêve): so JazzSinger::sing learns the consonants' lengths from
     the plan alone (take() with `dry_`: one sample pulled), up to `PJ_SINGER_REHEARSE_MOST` 8 times, and sings
     the best plan once, the expression at each vowel's known place (it was at the pass before's beat). No change
     in src/puhuja. Après un rêve's voice: 315 -> 203 s of computing, the notes' spread against their neighbours
     1.94 -> 1.95 dB.
   - Found by it, 2026-12-08 (`PJ_SINGER_EARLY_FIX`, 0: as before; not yet heard): the correction could make a
     note later (a consonant longer than taken) and never earlier. A vowel that runs into the next syllable's
     vowel sounds 60 ms short of what was asked, one before a comma 130 ms, and each such place put the rest of
     the phrase that much ahead of the beat: in Après un rêve 17 of 22 phrases ended 50 to 560 ms early (the four
     sung passes had the same, unseen: the trace printed it, nothing checked it). A sound that came short is now
     asked that much longer, past its written end; and a rest, sung as whole 15 ms stops, gives what its
     rounding leaves to the note before it (the correction circled 14 ms either side of a beat after a rest).
     Après un rêve: the worst beat 560 -> 7.5 ms, 2.7 silent passes a phrase; Gute Nacht (few vowel-to-vowel
     joins in German) 7.7 -> 4.3 ms.
   - Built 2026-12-08, heard (the owner: "breathing is ok with air check"): **the rehearsal's check of the air** (6.7; `PJ_SINGER_AIR_LOW` 0.15, 0: none).
     In plan(), before the weights: the air plan is run on the phrases as they stand (planAir with an end-fill
     list changes nothing), and a phrase that would end with the lungs under 0.15 of them takes a breath inside
     it at the best place the text allows (a word's beginning that does not lean, after a comma, a long note or
     a rest; 1.2 s on either side; a 0.3 s note or a rest before it to take the time from), then the plan is
     checked again, 6 breaths at most. Après un rêve: one breath added, before the first "Hélas!" at 1:42 (the
     phrase "lueurs divines entrevues, Hélas!" would have ended at 0.07 of the lungs; now 0.16 and 0.29); the
     12.6 s phrase at 2:30 ends at 0.19 and stays whole. Gute Nacht: none needed. `PJ_SINGER_AIR_LOG=1` prints it.
   - Built 2026-12-08, heard 2026-12-09 on Gute Nacht with the next two ("gute_step4_after.wav is ok") and on the
     hymn's quartet ("saints_step4_after.wav is ok"): **the phrase's last sound on the written cut-off** (8.1; `PJ_SINGER_CUTOFF` 1,
     0: as before). The last note was asked its written length and never checked: its word ended up to 130 ms short
     (Après un rêve: 124 ms on average, up to 316), so four singers on one chord stopped 72 ms apart on average
     (the hymn, worst 127). The silent rehearsal now corrects the last note's length as it corrects the beats: phrase
     ends within 8 ms of the cut-off in the hymn and both Lieder, the quartet's ends 11 ms apart on average (worst 19),
     for 1 to 1.6 silent passes more a phrase. `PJ_SINGER_LANDMARKS=1` prints each note's landmarks (first consonant,
     vowel onset against the beat, vowel end and last sound against the written end) and the syllables' texts.
     Measured with it: vowels on their beats within 4.3 ms everywhere; a quartet's first consonants begin within
     7 ms of each other (they are the same sounds of one speaker, and the clock is shared).
   - Built 2026-12-08, heard 2026-12-09 on Gute Nacht ("is ok"): **no consonant louder than its vowel** (13; `PJ_SINGER_CONS_CAP_DB` 0, 99:
     none). An s or z before a soft vowel stood up to 13 dB over that vowel in its loudest 10 ms ("soll", "selbst"
     in Gute Nacht; "l'au-" in Après un rêve 11 dB): 35 of 265 syllables in Gute Nacht, 16 of 108 in Après un rêve.
     Where a consonant's 10 ms level is over its own syllable's vowel (the median), it is eased to it, the gain
     moving over 3 ms each way; the others are untouched. After: 11 and 9 syllables over, by 1.8 dB at most.
     (Tried and removed: the breath at the consonants' beginning held to the following vowel's. It changed nothing
     measurable: the loud ones are hisses, not the breath's.)
   - Built 2026-12-08: **the words' check**, `tools/singerwords.py SCORE` (13, "Words (H3)"; run with a Python
     that has faster-whisper, puhuja's `stt/venv/bin/python`). It renders the singer dry and alone, then reports the
     landmarks; the consonants against their vowels; the consonants' room in the note before (over half: crowded);
     the reach (levels asked outside what the voice has on the key: `reach` line, 3.5 to 4.3 % over, none under,
     in the Lieder); and the words: a recogniser (whisper large-v3) hears each phrase, and the same words spoken by
     puhuja, set against the sung text. First numbers: the hymn's mezzo (English) 60 % of the words heard sung,
     81 % spoken; Gute Nacht (baritone) 25 % sung, 59 % spoken; Après un rêve (mezzo) 4 % sung, 14 % spoken. The
     recogniser makes up text on singing it does not follow (subtitle credits), so low numbers say little about
     which sounds fail; the French speaker itself is heard poorly, which is puhuja's reader's to look at first.
     Crowded consonants: 7 in Gute Nacht (at 37.3 s 89 % of the note before), 1 in Après un rêve.
   - Built 2026-12-08, heard 2026-12-09 on Gute Nacht ("is ok"): **the consonants fit before their beats** (6.7; `PJ_SINGER_CONS_ROOM` 0.5,
     `PJ_SINGER_CONS_QUICK` 0.6; 0: never). Consonants that take over half of the time from the note before's beat
     are asked quicker in the rehearsal, down to 0.6 of their length, and the phrase is rehearsed again: "men-(a)
     Strauss" in Gute Nacht 89 % -> 62 % of the note before; the others (7 in Gute Nacht, 1 in Après un rêve, 2
     in the hymn) to the half.
   - Built 2026-12-08, heard 2026-12-09 ("italian doubles is ok"): **Italian's doubled consonants, and Latin's the Italian way**
     (src/lyrics.cc; `PJ_LYRICS_IT_GEM_STOP_MS` 150, `PJ_LYRICS_IT_GEM_MS` 110; 0: a single consonant's 70 ms), held
     through `LyricSyl::codaMs` as Finnish's are. Measured (the silence before the next vowel): "no-te" 55 ms,
     "not-te" 50 -> 130 ms.
   - Looked at, 2026-12-08, nothing changed: **"ts"**. German z before a vowel ("zu", "Zahn" against "du", "dann",
     "tu", "Tann" on one pitch): the vowel after it comes at its level at once, "zu" 2 dB under "du" and "tu" over
     the whole vowel, "Zahn" level with "dann". A closing n-t-s ("saints") takes 210 ms of its note, the next
     vowel at its level within 20 ms. No note left quiet was found.
   - The words' check, more (2026-12-08): the recogniser hears each phrase three times (0.25, 0.4, 0.6 s around
     it) at temperature 0, a word counted by its share: one hearing moved the hymn's count by a quarter, a whole
     phrase taken or lost. The gesture's speed (6.7): notes on a new pitch under 65 ms (the folds' 65 to 80 ms for
     a step of pitch, Sundberg 1979); none in the Lieder, none in the hymn (its ornaments' notes are 67 to 70 ms).
     The pass marks: vowels and phrase ends within 30 ms, no consonant over its vowel by more than 2 dB, none
     taking over 55 % of the note before, none faster than its row, and the sung words heard at least 0.7 as often
     as the same words spoken (`--pass-words`); the tool ends with the marks missed, its exit status 1 with any.
     Now: the hymn's mezzo 43 % sung against 93 % spoken (0.46), Gute Nacht 28 % against 63 % (0.44), Après un rêve
     4 % against 18 %: the words' mark is missed in all three, the others kept but one crowded cluster. The hymn's
     count was 59 % with the cut-off, the cap and the quicker consonants all off; with four phrases that is one or
     two phrases' difference and not yet told apart from the recogniser's chance. Open after step 4: why the sung
     words are heard half as often as the spoken ones, and French's reader.
   - Built 2026-12-08, the French nose heard 2026-12-09 (shut, 0.02, 0.05 on Après un rêve: "fr_0.02.wav sounds the
     best of three"; the default stays 0.02), the rest not yet heard, on the owner's question ("could it be that female french singing is slightly
     more nasal than italian or germanic") and notes: **the nose by the tradition** (`JazzSinger::noseOpen`,
     puhuja's `SingTract::velum`): the port to the nose left a little open through the vowels in French, classical
     `PJ_SINGER_FR_NOSE` 0.02 cm^2 (the nasal consonants' port is 0.25), chanson, pop and jazz
     `PJ_SINGER_FR_NOSE_POP` 0.08 (heard 2026-12-09 with the plain throat on Après un rêve, shut, 0.04, 0.08: "0.08
     seems ok"; it was 0.04); blues, gospel and soul `PJ_SINGER_SOUL_NOSE` 0.03; the others shut. Every voice
     of the tradition, a woman's port smaller with her head. Measured on Après un rêve's mezzo: 300-700 Hz -0.4 dB
     at 0.02, -0.7 dB at 0.05, the bands over 700 Hz +0.2 to +0.9. The nasal vowels still have the velum down
     through the whole vowel; the classical way (late in the vowel) is not built.
     **Twang** for blues, gospel and soul, heard 2026-12-09 (plain, twang, twang and nose on the hymn's mezzo in
     the gospel manner: "with twang and nose is good for gospel"; both stay on) (`JazzSinger::twang`, `PJ_SINGER_TWANG` 0.3 cm^2; 0: none): the larynx
     tube narrowed with the larynx where speech has it (`SingTract::epiArea`). Measured (the hymn's mezzo in the
     gospel manner): 1.5-2.5 kHz +2.1 dB, 2.5-4 kHz +3.8, 4-8 kHz +6.1, 300-700 Hz -1.0, the level +0.9 dB.
   - 2026-12-08, not yet heard: **a choir's vibrato** (`PJ_SINGER_CHOIR_VIB` 0.55 of a soloist's extent for one of
     three lead singers or more, `PJ_SINGER_DUET_VIB` 0.85 for one of two; JazzSinger::setEnsemble from
     src/midifile.cc). Measured on a three-voice round, the soprano: 15.2 -> 7.9 cents either way.
   - 2026-12-08, not yet heard: **a melisma's step** (`PJ_SINGER_STEP` 1; `PJ_SINGER_STEP_MS` 90,
     `PJ_SINGER_STEP_ST_MS` 8 a semitone, 170 at most, `PJ_SINGER_STEP_BEFORE` 0.4 of it before the beat). Four of
     the traditions' builders met it apart (the Arabic ornaments, the raga's joined notes, the soul runs' ends,
     the cante's melisma): a step inside a syllable took 300 ms between two notes of 0.6 s whatever its size, half
     of it before the beat, a slide where a singer steps. The cause: a sung vowel's keyframes stand at a quarter of
     the note from each end, and the pitch line runs between the last of one note and the first of the next. They
     now stand the step's length apart (Shape::heldFrom, heldTo, made for the registers' flip). Measured, a mezzo's
     C5-E5-C5 on one "la": 10 to 90 % of the way in 100 ms for 200, the note reached 70 ms after its beat, no more
     past it than before (417 for 412 c).
   - 2026-12-08, not yet heard: **the thud before a phrase** (`PJ_SINGER_BREATH_CLEAR` 0.06 s, 0: as before). The
     breath's raise (18 dB for a woman, 12 for a man) ran up to the first sound and raised with it the swing of
     the air that leads the voice's first sound in, 40 ms before it: after a deep breath in a rest a thud as loud
     as the vowels (a Portuguese test song, before the phrases at 5.2 and 13.0 s: 2 dB over its vowels in the
     rendered file; now 13 dB under). The swing itself, 16 dB over the breath, is the voice's: open in src/puhuja.
   - 2026-12-08, heard: **the trained throat by the school.** The owner on the coach's files (Après un rêve
     before, A, B): "A is better for me for mezzo", then "all are good, A, B and without head resonances (for some
     folk singing etc. where classical 'bel canto' is not needed)" and "blues singing is also throaty instead of
     head resonance located -- rock and pop can have both". So candidate A (the throat, with the three openings
     towards "ah" halved) is the classical schools' default, every voice's; jazz, folk and the traditions' own
     manners (cante, fado, the Latin American ones, min'yō and enka, the jeli's and Yoruba song, khayal, the
     African choirs, tarab, blues, gospel and soul, the Chinese folk and national manners, runo song and the
     Finnish tango) keep the plain throat (`JazzSinger::throat`). `PJ_SINGER_THROAT=1`: every school, `0`: none.
     B stays behind its knobs (research/singer_head_resonance.md). Checked: a classical mezzo at the defaults is
     bit for bit candidate A as heard; with `PJ_SINGER_THROAT=0` bit for bit the old voice. The notes' own
     practice (`-singer-practice`, sung in the jazz school) is the plain throat's and is shared.
     **The classical tables practised again on the trained throat,** 2026-12-08, not yet heard: the dynamics and
     the vowels (eight voices), the intonation (six), the resonances (mezzo, baritone), in that order, each built
     on the one before (about two hours on a shared machine). The notes' level spread, the voice alone and dry,
     old tables against new: Après un rêve's mezzo 2.62 -> 2.28 dB (the plain throat's was 2.04), Gute Nacht's
     baritone 2.34 -> 2.54 (not better); the songs' levels within 0.5 dB. The singer's and the choir's tests: 0
     failed. The pitch's miss was not measured again.
     **Open:** rock and pop are not told apart yet (they sing by their style's school); the baritone and the
     other voices were not heard one by one; the baritone's evenness.
   - 2026-12-08, heard (12 and 30 degrees: "let's put it in between at 20 degrees up"): **the ring a little upwards** (the owner: "could the head resonance be projected
     slightly more upwards into the space than the rest of the sound"). The lead singer was a source alike in all
     directions, heard from the choir's middle seats. Now the band where the ring is (a two-pole band round
     `PJ_SINGER_RING_HZ` 2800 of quality `PJ_SINGER_RING_Q` 1.4, about 1.9 to 3.9 kHz) leaves as a beam of order
     `PJ_SINGER_RING_ORDER` 2 whose axis is `PJ_SINGER_RING_UP` 20 degrees over the horizontal (0: as before, bit
     for bit); the rest of the voice, the sound less that band, all round as it was (src/tube.cc `Tube::ringOn`,
     `feedRing`; src/choir.cc `setLeadFeed`; src/ensemble.cc). Level ahead the ring is as loud as before, and its
     share of the reverberant field is unchanged; every early path takes it by its own angle: against a level
     beam, a path 40 degrees up gains 2.2 dB and one 40 degrees down loses 2.3 (at 20 degrees). At the hall's microphones (a
     mezzo's vowels alone): the beam itself moves 2-3 kHz by -0.7 dB and 3-4 kHz by +0.8 against the voice all
     round; a lift of 12 degrees adds +0.13 dB at 3-4 kHz (30 degrees: +0.3; 12 degrees down: -0.16). **Open:** one band for
     every voice (a baritone's ring is centred lower than a soprano's); the harmony singers share the lead's seat
     and its ring; the choir's own singers are not touched.
   - 2026-12-08, heard ("at 10 seconds there is a weird sound ... otherwise excellent"; the sound: the entry
     below): **a quartet's vibrato on the notes it holds together** (the owner: "if singing in
     harmony with the same note in SATB quartet, everyone else can ramp down vibrato amplitude by 20 % but soprano
     only 5 %"). For three or four singers (`JazzSinger::blend`, src/midifile.cc beside `meet`): a note of 0.4 s or
     more through which every other singer sings too (0.7 of it or more) has its vibrato eased over its first
     `PJ_SINGER_HARMONY_RAMP` 0.5 s to `PJ_SINGER_HARMONY_VIB` 0.8 of its extent, the highest voice's (by where
     its notes lie) to `PJ_SINGER_HARMONY_VIB_TOP` 0.95; a note sung alone or against moving parts keeps the whole
     of it. It takes the place of the choir's general share (`PJ_SINGER_CHOIR_VIB` 0.55 on every note), which
     stays for five singers or more; `PJ_SINGER_HARMONY_VIB=0`: that share as before. On the four-part hymn
     (mezzo, contralto, tenor, baritone): 212 of its 270 notes eased. The extents themselves were not measured in
     the sound.
   - 2026-12-08, heard (own clocks against the shared one: "better!"): **singers of several parts keep one clock** (`JazzSinger::shareClock`,
     src/midifile.cc; `PJ_SINGER_SHARED_CLOCK=0`: each its own). Each part's singer leaned by its own phrase's
     goals (leanClock: up to 60 ms held back at a goal), so a chord's entries came apart: in the four-part hymn
     the mezzo's "earth's" at 10.0 s came 50 ms after the other three and the piano (the owner's "weird sound"),
     the four "s" after it spread over 0.1 s. Now the singers after the first part's take its lean: the same on a
     note begun with it, what lies between its notes otherwise, let go over a rest. On the hymn's beats begun by
     three singers or more: the entries 24 ms apart on average and 60 at worst before, together now. A lead's
     harmony singers already took their lead's clock. **Open:** the first part in the file leads, whichever
     voice it is; the accompaniment does not follow the singers' lean.
   - 2026-12-08: **the head's resonances through puhuja's own interface** (the owner: "could you interface the
     head resonances use with puhuja's interface for it -- if there is one there already"). puhuja has
     `Synth::setHeadResonance(amount, db)` (written there the same day after the singer's six resonances; in its
     working tree, not yet committed there). It is brought into src/puhuja as it stands (CHANGES.md) and the
     singer calls it for a sung phrase (take(): `PJ_SINGER_HEAD` x, `PJ_SINGER_HEAD_DB`) instead of filtering its
     own output in render() (`PJ_SINGER_HEAD_OWN=1`, or a width of our own, `PJ_SINGER_HEAD_Q`: that bank as
     before). A practice's take is without them, as it was. The singer's hearing of its notes' levels
     (`PJ_SINGER_HEAR_LEVEL`) judges the voice without them, as before (they are taken out again for the
     measuring, exactly): left in, it turned ringing notes down, the voice 0.5 to 2 dB quieter. Checked: the
     hymn's mezzo alone and dry, the old bank against the interface, differs by -57 dB of the signal; a mezzo's
     vowels in the hall by -69 dB; the four-part hymn's bands within 0.13 dB (its waveform not alike: four
     singers who hear each other). **Open:** the amount is 1 for every school; puhuja's note has the owner's
     "sometimes we don't want to use so much head resonance in singing (e.g. blues or folk)", so the amount by
     the school is the next use of it.
   - 2026-12-08, not yet heard, found while the traditions' work was joined:
     - **The director's ornaments stay out of the traditions' songs** (src/midifile.cc; `PJ_ORNAMENTS_TRADITIONS=1`:
       written in as before): where the words are Mandarin, Zulu, Xhosa, Sotho, Swahili, Bambara, Yoruba or Wolof,
       or the score is a cante, a fado, a bossa, samba, tango, bolero, ranchera, huayno, yaraví, blues, gospel or
       spiritual. The director read the jeli's song as Baroque and trilled it (5 ornaments, now none).
     - **Each choir its own entry scatter** (src/choir.cc, `Stream::kChoirDeal` by a count of the render's choirs):
       every choir drew from one bare seed. The seats keep their voices; the scatter is drawn anew.
     - **One knob, two manners:** `PJ_SINGER_MANNER` names a Latin American manner or blues, gospel, soul; the
       soul manner stands back when the knob asks for another.
     - **The choir's smaller vibrato is not laid on an African choir manner's own** (it has its share already).
       It still is on the Russian choir's.
   - Built 2026-12-10, heard and approved 2026-12-10: two of the rehearsal's checks (6.7). **The reach:** a level asked beyond
     the key's profile is sung at its end (dynPress, as before) and now said (`PJ_SINGER_REACH_LOG`); with the air
     plan's error fixed (step 3) Après un rêve sung whole asks none out of reach. **The written rhythm:** where two
     inter-onset intervals in a row stand 1.8 : 1 or more apart as written (dotted, double-dotted, a triplet's
     long-short), the singer's clock keeps their ratio within 15 % (`PJ_SINGER_CLOCK_RATIO`, 1.15; 0: no check):
     the middle note's move is drawn back towards the one that keeps it exactly. The worst figures were 16, 18 and
     22 % off (Gute Nacht, Après un rêve, O Mistress Mine); 3, 2 and 1 moves drawn back.
   - Built 2026-12-10, not yet heard: **the consonants' lengths are the singer's** (8.1, 8.3): a style's
     `cons_sung_x` (the voiced consonants that carry the pitch, m n ng l, sung on) and `cons_hiss_x` (s sh f th, kept
     short), x the speaker's length before the vowel, words sung only; the landmarks stay where the rehearsal puts
     them (the vowel on its beat, the cut-off). The art song's diction manuals ask "sing on the voiced consonants;
     the s short", 1.3 and 0.75; measured with the words' check on Gute Nacht the recogniser hears fewer words with
     them (46 % -> 41 %; the voiced ones alone 42 %, the hisses alone 41 %), the hymn's lead too (50 -> 46 %). The
     recogniser learnt speech's lengths, so a sung length is foreign to it whether or not a listener follows it
     better. Heard 2026-12-12, "after is ok": the classical, baroque and romantic files take 1.3 and 0.75 (the ear
     over the recogniser); the other styles keep the speaker's (`PJ_SINGER_CONS_SUNG_X`, `PJ_SINGER_CONS_HISS_X`). The vowel-on-the-beat anchor stays for every style, jazz's consonant on the beat
     (8.3) left out by the owner's word of 2026-11-26.
   - The words' check, 2026-12-10, all of today's on: Gute Nacht 46 % sung against 61 % spoken, 0.75: the mark
     (0.7) kept, the first time; the hymn's lead 50 % against 93 %, 0.54, missed ("saints" heard "sense": the
     diphthong's glide late, as 8.3 asks; "Sing" heard "they"). New in the tool: the words by their place, a
     phrase's first word after the breath against the others: no loss at the phrase's door (Gute Nacht 58 % against
     44 %, the hymn 50 % and 50 %).
   - Open of this step: the hymn's words (the diphthongs, the first consonant of a high soprano's syllable), and
     whether the recogniser can stand for a listener on sung lengths at all.
   - Measured 2026-12-12 (the words' check, tools/singerwords.py, which had stopped finding the language of a part
     sung by a section, "choir section (4 mezzos) in its words": mended): Gute Nacht's baritone 32 % of the words
     heard, against 46 % on 2026-12-10 (spoken 62 %, 0.52, missed). Taken apart: the resonance aims
     (`PJ_SINGER_FTUNE`, on by default since this morning, src/sing_formant.cc) cost 8 points (=0: 40 %); the
     diction the owner heard and kept (1.3 / 0.75) 2 points (the speaker's lengths: 34 %); some 6 more from the
     day's other changes. The hymn's section 44 %; its spoken reading fell from 93 % to 41 % with the reader's new
     build (puhuja, 2026-12-11), so its "sung against spoken" (1.07) says nothing until the reader is mended. The
     consonants louder than their vowel there (+10 .. +13 dB) are the section's four voices summed: after a
     shared closure ("ry | to", "last- | ing") the first singer's vowel begins and the other three's t bursts land
     60 .. 80 ms later on it, 11 .. 15 dB over the soft vowel's body; the check measures one voice's windows on the
     sum. The baritone alone has none (median -7.7 dB).
5. **The cascade:** today's styles (Baroque to pop) as files, the licence, the "never adds" tests. (H12, H24)
   - Built 2026-12-09, not yet heard: **the seven styles as files** (9.2), `singer/styles/NAME.style` (jazz, ballad,
     bebop, baroque, classical, romantic, folk): the school, the licence's six layers with their levels and
     densities (6.4), what the style never adds, and the first values taken out of the code: the heavy syllables'
     lay-back (jazz 18 ms; it was `style == kJazz` in the code), the stress scoop (0.3 semitones x the weight), the
     turn at a long note's beginning (the speech-level school's 18 % + 25 % x mischief; it was the scat school's
     in the code). Each value says where it came from (drafted, sourced, measured, heard). `tools/singerstyles.py`
     compiles them into src/singerstyle_data.h (`kSingerStyles`, `JazzSinger::styleRow`) and **checks the licence
     before any sound**: a value that adds on a layer the style has not opened that far (a lay-back with the time
     under 2, a turn with the ornaments under 3 or with "no added pitch"), or a scoop over the style's own limit,
     stops the build of the table; `--check` (a test) says when the header is not what the files give, `--card`
     prints each style's card. The singer reads the row and asks the licence again where it adds.
     With the files as they are the sound is the same (the hymn's mezzo bit for bit), but for:
   - **Never adds** (13): in the classical school's three styles a step over a minor third inside a syllable takes
     no longer than `never.step_most_ms`, 80 (it was 90 ms + 8 a semitone: 122 for a major third, 146 for a fifth;
     `PJ_SINGER_STEP_CAP=0`: so); no note begun over `never.scoop_most_c`, 50 cents, under its pitch (the stress
     scoop is 21 to 30); no pitch that is not written (no turn). In the songs at hand only Gute Nacht has such
     steps, ten major thirds. The smaller steps (the owner, 2026-12-09, on the minor third left slower than
     the major one: "let's make the minor third the to go in 76 ms so that it is a little faster than 80 ms"):
     `never.step_third_ms` 76, and each semitone under it `never.step_less_ms`, 4, less again, a whole tone 72, a
     semitone 68 (they were 114, 106, 98; the two smaller ones are this session's continuation of the owner's
     rule, not yet heard; `PJ_SINGER_STEP_SMALL=0`: the three as before). Every step inside a syllable in the
     classical school's styles is now quicker: 33 in Après un rêve, 70 in Gute Nacht, 31 in the hymn's mezzo.
   - `PJ_SINGER_ADDS=1` prints what the singer adds to the written notes, a line each: the layer, what (layback,
     stress-scoop, turn, step-N), its size, and its origin (convention, licence, improvised). The tests
     (tools/test.py singer_styles): the files and the header; a probe in the Lied's style (a syllable over a fifth,
     a sixth, a major and a minor third): the steps asked 80, 80, 80, 76 ms, 114 to 162 without the limit; nothing
     added but stress scoops, none over 50 cents, and in the sound no syllable begun over 50 cents low (9); jazz
     lays back by its file's 18 ms x 1.3 (a man). Measured in the sound once, by hand: the fifth 148 -> 72 ms.
   - Built 2026-12-09 (no sound changed: five styles' probes, the hymn's mezzo and its gospel manner bit for bit):
     **the school from the files.** The ten places that wrote the scat school out by hand ask
     `JazzSinger::speechSchool()`, the style file's `school`.
   - Built 2026-12-09, not yet heard: **performed-ness** (6.4; `PJ_SINGER_PERFORMED` 1, 0: not looked at). A file
     whose notes begin off the grid (the median distance from the nearest sixteenth or triplet eighth over
     `PJ_SINGER_PERF_GRID_MS`, 12) has its own lay-back: the style's is not added. One with its own graces
     (`PJ_SINGER_PERF_GRACE`, 0.03 of its notes under 80 ms): no turn added. No stress scoop within 150 ms of the
     file's own pitch bend of 20 cents or more. `PJ_SINGER_ADDS` prints the measure ("performed ..."). The test: a
     jazz line on the grid, 19 notes laid back; the same played 17 to 44 ms off it, none. A score (MusicXML) is on
     the grid by its nature and sounds as before.
   - Built 2026-12-09, heard ("after variations sound better again"), on the owner's note ("classical singers raise the soft palate as much as
     possible, using minimal, brief nasal coupling only at the very end of nasal vowels"): **French's nasal vowels
     opened late in the classical school** (`PJ_SINGER_FR_NASAL_HOLD` 0.3 of the vowel's port through the note,
     `PJ_SINGER_FR_NASAL_LATE_MS` 180, a third of the note at most, on the syllable's last note; 1: the velum down
     through the vowel, as chanson, pop and jazz keep it; puhuja's `Shape::nasalHold`, `nasalLateMs`,
     src/puhuja/CHANGES.md). **Found on the way, and fixed: a nasal vowel after a plosive was not nasal at all.**
     The port's area traced on "dans ton chant": 0, 0 and 0.25 cm^2. After p t k b d g the vowel's own event is
     not sent (the release's stand in for it) and the release shuts the port; now the vowel opens it again 25 ms
     in (`LINE_NASAL_VOWEL_AFTER_PLOSIVE_MS`). So until today "dans", "ton", "temps", "content" were sung, in every
     school, with oral vowels: the chanson's 0.08 and the classical 0.02 heard on 2026-12-09 were heard without
     them. The levels do not move (the note's practised level); the colour does.
   - Built 2026-12-09, heard ("after variations sound better again"): **the vowels' opening towards "ah" by the pitch, where words are sung**
     (`JazzSinger::openShare`; `PJ_SINGER_OPEN_BY_PITCH` 1, 0: on every note as before). The words' check on Gute
     Nacht's baritone, the recogniser's count of 232 words, the same text spoken 63 %:

     | sung | heard | of spoken |
     |---|---|---|
     | as it was | 28 % | 0.44 |
     | step 4 off (cut-off, cap, crowded consonants), each | 28 % | 0.44 |
     | the head's resonances off; the head's opening off | 28 % | 0.44 |
     | vibrato off | 27 % | |
     | consonants +4 dB | 29 % | |
     | the trained throat off | 11 % (then, with the openings) / 32 % (now) | 0.51 |
     | the mix towards "ah" off (`PJ_SINGER_AH=0`) | 36 % | 0.57 |
     | the classical open mouth off (`PJ_SINGER_CLASSICAL_OPEN=0`) | 37 % | 0.59 |
     | both off | 45 % | 0.71 |
     | both by the pitch, from the register change to the upper one | 40 % | 0.64 |
     | **both by the pitch, a fourth higher (the default)** | 45 % | 0.71 |

     The two openings, laid on every note alike, were what the words paid for; nothing else measured moved them.
     Singers open their vowels where the pitch asks, towards the top of the voice: with words the two now come in
     between a fourth over the voice's register change and a fourth over its upper one (`PJ_SINGER_OPEN_LO_X`,
     `_HI_X`, 1.335), none below, and without words (scat, "la") they are on every note as before. The owner's
     "20 % more aah" (2026-11-28) was asked on wordless singing and stays there; whether the words' vowels now
     sound too plain low in the voice is for the ear. The throat's ring helps the words (32 % without it).
   - Built 2026-12-09, heard ("after variations sound better again"): **legato between words in the classical school.** An unweighted syllable
     at its word's end gave a tenth of its note to a silence before the next word: 150 ms on a note of 1.5 s. The
     share and its most are the style's (`word_gap_share`, `word_gap_most_ms`: 30 ms in the baroque, classical and
     romantic files, no limit in the others; `PJ_SINGER_WORD_GAP_MOST_MS`). Gute Nacht: words ending over 100 ms
     before their written end inside a phrase 54 -> 28 of 349. The words heard: unchanged (40 % with and without).
     Heard 2027-01-01 ("all B are better"): **jazz and ballad join their words too** (30 ms; soul sings by one of
     the two). Over 60 ms the gap was a true stop, and the voice started again 150 to 350 cents low for about 50 ms:
     at falling leaps the pitch went back on itself 174 cents (tenor) and 199 (mezzo), now 74 and 72. Bebop and folk
     have no limit, as before.
   - Built 2026-12-09 (no sound changed): **the phrase's clock by the style file** (`phrase_clock`: 1 in the
     classical and romantic files; the code named the two styles).
   - Built 2026-12-09 (no sound changed: a probe bit for bit): **the vibrato's school values by the style file**
     (`vib_least_s`, `vib_delay_most_s`, `vib_rate_x`: 0.3 s, 0.06 s and 1.08 in the classical school's files; a
     voice without a style, a choir's seat, sings by the romantic file's). The man's scat placement (half-way, from
     the beginning, a trace at the end) is still the code's.
   - The words' check with all of 2026-12-09's on (the recogniser's share against the same words spoken): Gute
     Nacht 0.44 -> 0.71, the hymn's soprano 0.44 -> 0.62; Après un rêve 3 to 6 of 76 words in every state, too few
     to tell one state from another: French sung is not yet heard as words, with oral or nasal vowels, and its
     spoken reading is itself poorly heard. Open.
   - Built 2026-12-10 (no sound changed: the singer's output bit for bit on a scat blues, a man's wordless scat and a
     Lied): **the code's last values by style into the files.** The man's scat vibrato placement (`vib_man_halfway`
     0.8, `vib_man_start` 0.15: the shares of his long notes whose vibrato comes about half-way or from the start,
     the rest a trace at the end; 0 in the classical files), the release's length (`release_s`, 0.45 s in the
     classical files, 0 in the speech-level school's: no release), and the scat lexicon, its 75 words with their
     class and whose they are, out of `kLex` into `singer/styles/scat.lexicon`; tools/singerstyles.py compiles all
     into src/singerstyle_data.h and checks them.
   - Built 2026-12-10, heard 2026-12-12 ("after is ok"): **the director's ornaments asked of the singer's licence** (6.4, 6.5;
     src/midifile.cc, `PJ_SINGER_ORN_LICENCE`, 1; 0: every one written in, as before). Found: the director
     ornaments a Classical-era song's voice far past the classical file's licence (conventions only, 0.3 a phrase):
     Haydn's "O tuneful voice" 24 ornaments in 26 phrases (17 appoggiaturas, 7 cadential trills), "A Pastoral Song"
     11 cadential trills in 24, Arne's "Blow, blow, thou winter wind" 36 in 19. Now the sung part's ornaments are the
     singer's style's to take: as written (0, the romantic file) none; conventions only (1) the appoggiatura, the
     port de voix and the cadential trill (no mordent nor turn); expected variation (2, the baroque file) every
     kind; at 1 and 2 no more than the layer's density a phrase over the part (one a phrase first, the
     appoggiaturas before the trills, then in time); improvised (3: jazz, ballad, bebop, folk) all. "O tuneful
     voice" 8 (its appoggiaturas), "A Pastoral Song" 7, the Arne 6 (19 as baroque). The piano's are untouched.
   - Built 2026-12-10 (no style forbids one yet, so no sound changed): **no vibrato where forbidden** (13): a
     style's `never.vibrato_c`, the cents a vibrato keeps under, laid after every manner has had its say
     (`PJ_SINGER_NEVER_VIB_C` for the check: at 10 a held A4's swing is 10.6 cents at its 95th percentile, 31.4
     free). The style files' compiler refuses a limit beside a vibrato on every note.
   - Built 2026-12-10 (no sound changed by default): **the origin on the line's gestures** (3.3). The play's level
     moves (0.02 of the level or more) are the singer's licence, a man's scat vibrato placement too, the straight
     start and the scat palette rows the school's convention; `JazzSinger::licensed` says whether a style opens a
     layer to an origin (a convention needs level 1, the licence 2, the improvised 3), and `PJ_SINGER_ORIGINS=1`
     prints the line's gestures by origin and those outside the licence. **Found:** the play (the scat singer's
     level swing, phrase against phrase, about 4 dB either way at its most) runs in every style; in the Lied it
     moves the drama row's level by up to some 2.5 dB, outside the romantic file's licence (inflection, conventions
     only): 16 gestures in a short blues sung as a Lied. It was heard so in every Lied approved since, so it stays
     (`PJ_SINGER_PLAY_LICENCE`, 0); =1 plays only where the style opens the layer. Heard 2026-12-12, "after is
     ok": the licence is on by default (1), the Lied sings without the play; =0 brings it back.
   - Built 2026-12-10 (no sound changed): **the manners as files, begun**: the seven Latin American manners'
     whole-song numbers (level, range, breath, folds, larynx, release, microphone) and the names PJ_SINGER_MANNER
     calls them by, out of src/sing_latam.cc into `singer/manners/*.manner`, compiled into src/singermanner_data.h
     by the same tool. The other traditions (blues/gospel/soul, flamenco and fado, maqam, raga, kobushi, the Chinese,
     Finnic, Russian, West and South African manners) hold their numbers inside their per-note rules, a manner a
     source file.
   - Built 2026-12-12 (no sound changed): **the other traditions' numbers as files**: 102 whole-song numbers of nine
     traditions (South African choral, Finnic, Hindustani, flamenco and fado, Japanese, Russian, blues/gospel/soul,
     tarab, West African) out of their src/sing_*.cc into `singer/manners/<tradition>.numbers`, one line a number
     under the name of the knob that still overrides it, its comment from the code carried along; tools/singerstyles.py
     compiles them into src/singernumbers_data.h (`mannerv::`) and checks that each is used where its file says. Left
     in the code: the switches, the logs, the amounts that only scale a rule (x 1), the sentinels that mean "the
     manner's own", and the numbers written into the rules themselves (the per-note shapes); the Chinese manners have
     no whole-song number. The South African manners' per-kind amounts (vibrato, level, the bass) are three numbers
     each.
6. **The register row and the mechanisms** (section 12, row 4): the passaggio drills, falsetto, the flip, a yodel.
   (H18, H23)
   - Built 2026-12-08, not yet heard: the folds' two mechanisms, the closed phase by the level, the flip, and the
     Alpine yodel (`src/sing_registers.cc`, `.h`; the folds' side in `src/puhuja`, its CHANGES.md;
     research/singing_registers_yodel.md).
     **Found.** The folds' closed quotient stood at 0.33 whatever was asked because it is set by two things
     nothing moved: the contact's stiffness against the fold's own, and the phase lag of the two layers. The
     rest gap (the "adduct" control) is a few micrometres and scaling it does nothing.
     **The folds' controls** (puhuja's `Synth::Expr`): `thin`, the mechanism m of 3.5 (0 the thick fold, M1; 1
     the thin, M2: less mass, the lips parallel and 0.07 mm apart, a stiffer and briefer contact), and
     `squeeze`, the vocalis' work (the layers coupled more loosely, the upper lips parting later than the lower
     meet: a longer closed phase and a steeper closing; on the thin fold it closes the lips' distance, so
     thin 1 with squeeze 1 is a head voice that closes and thin 1 with squeeze 0 a falsetto).
     **How a tradition asks for the thin mechanism on a note** (krimanchuli, a ranchera's falsete, a soul
     falsetto, leo ki'eki'e): fill a `RegisterPlan` (src/sing_registers.h: per note `m` 0 or 1, `from` the
     note before's, `flip` and `flipMs` 20 where the change is to be heard) and hand it to the singer as
     `reg_`, or in the tradition's own shaping of a point of the expression line set `e->thin = 1`,
     `e->squeeze` (0 a falsetto that lets air through, 0.35 a yodeller's clear one, 0.5 a woman's, 1 a head
     voice), `e->prior -= 220 * thin` (the thin fold sings sharp of the thick at one tension; the singer knows
     it) and, for a leap with no glide, the vowel's `Shape::heldFrom`/`heldTo` and `Synth::setPitchSpeed` as
     `registerFlip` does. For a whole piece: `PJ_SINGER_REGISTERS=falsetto` (or head, chest, break, mix).
     **The singer's row** (`registerPlan`, read at the notes): the school by the style, or
     `PJ_SINGER_REGISTERS` (0, the default: nothing changes unless a yodel is recognised; 1: by the style; mix,
     break, yodel, chest, falsetto, head). *Mix* (Baroque, Classical, Romantic): no flip; a woman's voice thins
     through her crossover zone to a head voice that closes, a man's keeps the thick fold with 0.4 of thinning
     at his top, a countertenor is thin from the bottom; louder keeps the thick fold a key and a half longer
     for a dynamic's step. *Break* (folk, jazz, popular): two wells, up past the zone's top and down only under
     its middle (the hysteresis, about a fourth), the change a flip at the note's beginning, the falsetto
     letting air through. In every school the thick fold's squeeze follows the level meant (0.35 at mezzo
     forte, 0.085 a dB, -0.12 to 1; a woman's 0.6 of it), with the breath eased for the level the squeeze adds
     (`PJ_REG_SQ`, `PJ_REG_SQ_MF`, `PJ_REG_SQ_MIN`, `PJ_REG_SQ_MAX`, `PJ_REG_SQ_LEVEL_DB`).
     **The flip:** m goes from one well to the other in 20 ms at the note's beginning (`PJ_REG_FLIP_MS`), the
     vowels either side stand to 12 ms from it and the pitch line's speed limit is lifted for the part
     (`PJ_REG_PITCH_SPEED`), so the leap has no glide; the pitch's overshoot is the folds' own.
     **The yodel** is on where it is recognised: by the syllables (three quarters of them a yodel's, with two
     kinds of the core ones: hol, jo, di, ri, ho, djo, lü ...; both open and closed vowels), by the piece's
     name (Jodel, Jodler, yodel, Juchzer, Juuz, Zäuerli; its title, names and file, not the folders it is in), or `PJ_SINGER_YODEL=1` (0: never). The syllables are
     then read the German way. Each note's mechanism: its key against the voice's flip place (a key under the
     zone's middle for a man, three for a woman), the vowel (i, ü, u: 2.5 keys towards falsetto; a, o: 2.5
     towards chest), a leap of a fourth or more (2 keys its way), a step keeping the mechanism it is in (1.5).
     The log: `(registers: tenor, a yodel, by its syllables, 22 of 22 a yodel's: hol di ri a ho hol ...: 11 of
     22 notes in the thin mechanism, 8 flips, none glided; ...)`; `PJ_REG_LOG=1`: every note.
     `PJ_YODEL_NATURAL=1`: the notes on the alphorn's natural scale over the part's last note
     (`PJ_YODEL_TONIC`), the fourth the alphorn-fa, 51 cents high.
     **Measured,** the glottal flow and the dry voice. A baritone's D3 at pp, p, mf, f, ff: closed quotient
     0.31, 0.31, 0.38, 0.41, 0.44 (as it was: 0.33 to 0.35), the flow's first harmonic over its second 15.4 ->
     10.6 dB (14.9 -> 14.7), over its fourth 33.0 -> 18.5 (31.2 -> 25.0), NAQ 0.18 -> 0.08; his A2 0.32 -> 0.45
     with the voice's 2-4 kHz against the rest at ff -3.5 dB for -9.5; his A3 0.23 -> 0.44; a mezzo's E4 0.32
     -> 0.42. The levels within 2 to 3 dB of the practised ones (D3: -18.5, -14.0, -2.0, 2.2, 7.7 dB for
     -18.0, -13.4, -3.9, -0.5, 5.5). A tenor's scale G3 to A4 and back: as it was 0.35 to 0.38 throughout; in
     chest 0.38 to 0.43; in falsetto 0.00 (0.2 at its ends), a leak of 1 to 15 cm^3/s, the first harmonic 16 to
     27 dB over the second (12 to 16), 6 to 10 dB softer from C4 down and on F4; with the break kept, up at
     E4 and down at B3. Thin with full squeeze (head): a mezzo's D5 and G5 0.29 and 0.20, a tenor's 0.35. A
     yodel's flip down (a tenor's G4 to C4 on "ri-a"): the pitch at G4 to 10 ms before the note and at C4 40 ms
     into it (before: a glide still 1.8 semitones off 120 ms in), the closed quotient 0.00 to 0.43 in 16 ms,
     the flow's peak 80 -> 98 -> 35 cm^3/s over 30 ms; flips up arrive through the consonant with 50 to 100
     cents of overshoot for 20 ms. The four yodel phrases' notes miss by 5 to 8 cents in the mean (5 to 15
     with the mechanism off), the worst 52. The singer's tests pass; `registers_yodel` in tools/test.py.
     **Open.** The fortissimo's closed quotient ends at 0.45, where a loud classical man reaches 0.5 to 0.65:
     more needs a softer contact, which costs the ring (measured), or lower lips that can be pressed (a shut
     lower layer feels no lung pressure in the string folds). The dynamics', vowels' and intonation tables are
     the old folds': with the registers on by default, practise again. A falsetto's level is uneven from key
     to key. The mix is a blend of the two mechanisms' settings, not a third way of vibrating. Fry (M0) and
     whistle (M3) are not built (both since, below); a crack (noise on the ridge) is not; the blue yodel was not tried (all since, below). A hairpin
     inside one held vowel did not come from the test score's marks (the level stayed flat with and without).
   - Built 2026-12-10, heard and approved 2026-12-10: **a hairpin through one held note** (the score contract, H25). The score reader
     gave a note its velocity at its beginning only, and a crescendo over one held vowel came out as the director's
     swell, up and down again; a diminuendo the same. Now a sung note whose written level moves 3 steps or more under
     it carries the level it reaches by its end ("pajupilli hairpin: VEL" in the converted file, `SungNote::velEnd`;
     `PJ_MXL_HAIRPIN_IN`), and the singer's mark moves on through the note to it (`PJ_SINGER_HAIRPIN`); the director's
     level, swell and the note's own development are held off it. A held A4 under p < f, K-weighted: before -14 dB a
     second in, -24 by its end; now -15 rising to -10. Under f > p: before flat at -3 to the release, now -7 falling to
     -15. The voice grows less in a crescendo's upper half than its practised table says (the pressure 0.55 to 0.80,
     8 dB by the table, 4 sung): the crescendo ends 3 dB under the next f note's beginning. Après un rêve has 27 such
     notes, O Mistress Mine 20, Gute Nacht 3.
   - Built 2026-12-10, heard and approved 2026-12-10: **the vocal fry (M0)**. The voice has a fry field on its expression line (puhuja's
     `Expr::fry`, CHANGES.md 2026-12-10: irregular cycles, alternate cycles strong and weak, the breath low, the
     fold pressed). The singer plans it (`planFry`): a fry onset on a phrase begun on a vowel or a sonorant in the
     lower 55 % of the voice and not loud, in creak for 70 to 140 ms (by lot, `PJ_SINGER_FRY_ON` 0.3 for blues and
     soul, x 0.6 gospel, x 0.5 the other popular styles in English or wordless; never classical or another
     tradition's manner); a creaky release over the last 0.15 to 0.3 s of a phrase's low last note
     (`PJ_SINGER_FRY_END` 0.25, so scaled); and a creak through a note at the voice's lowest two keys in any style
     (`PJ_SINGER_FRY_LOW` 0.3 at the lowest: the oktavist's Strohbass). `PJ_SINGER_FRY=0`: none. A bass's held A2 in
     full fry: the subharmonic -21 dB, the half-pitch alternation -7 dB, jitter 5.6 % (modal 0.9). The
     twelve-bar blues an octave down: by lot 1 onset in 3 phrases.
   - Built 2026-12-10, heard and approved 2026-12-10: **the whistle mechanism (M3)** on a coloratura's top: her notes from D6
     (none) through E6 and F6 (all) (`PJ_SINGER_WHISTLE`, 1: x the amount; 0: none). Only a small part of the
     folds swings and they do not close: the flow nearly a sine. Asked of the fold model itself, the thin
     mechanism let a little apart left D6 two semitones flat, and a filter on the flow into the tract (puhuja's
     shelf, its corner at the pitch) pulled the pitch as far, -50 to +235 cents; so the voice sings the note as before and
     `whistleShape` lets down what it has over the fundamental: a four-pole low-pass at 1.25 x the pitch, one
     filter running through a run of whistled notes, its corner gliding, in and out over 25 ms. E6's second and
     third partials -5 / -13 -> -20 / -44 dB against the fundamental, F6's -14 / -11 -> -29 / -42; the pitch as
     before. Open: the whistle's own air, and notes over F6 (the singer moves them down an octave).
   - Built 2026-12-10, heard and approved 2026-12-10: **the crack** (3.5, "noise near the ridge"), in the break school (the registers
     on, a folk, jazz or popular style): a note sung near where the voice would flip (in the thick mechanism within
     two keys under the flip up, in the thin within a key and a half over the flip down), 0.25 s or longer and not
     a phrase's first, may break into the other mechanism for 40 to 90 ms and come back, 15 to 50 % into the note,
     the tension the meant mechanism's (`PJ_REG_CRACK`, 0.15 x the nearness; by lot, its own stream). A tenor's E4
     cracking: the level 9 to 17 dB down and the pitch a semitone off for the crack's length. The trained school and
     the yodel's chosen flips do not crack. Found with it: a baritone's falsetto D4 (half a key over his zone's
     middle) sang at 239 Hz, 357 cents flat and 15 dB weak: the thin fold's added closure for low notes now begins
     four keys over the middle (`PJ_REG_CLOSE_FROM`, 4): 9 cents, 8 dB stronger; the Ländler's misses as before
     (7.1 -> 7.0 cents in the mean). And a man's flip up in the break school is three keys over the model's zone
     (`PJ_REG_BREAK_UP_MAN`, 3): the zone is the fold model's, its knees set low for smoothness, and a popular tenor
     carries his chest to G4 or A4.
   - Tried 2026-12-10, heard and approved 2026-12-10: **the blue yodel**. A twelve-bar blues named "Blue Yodel" with "o-de-lay-ee-o-
     hoo" in its free bars: both manners recognised (the blues by its form, the yodel by the name), but the singer took
     a countertenor for its A3 to A4 and sang all of it in the thin mechanism, no flip. Now a yodel's singer is not a
     countertenor unless asked; a word among the yodel's syllables is sung as the break school sings (a syllable
     the yodel shares with words, "i", "o", counts as the yodel's only beside another of its own): the tenor sings
     the verses in chest and flips up on "de-lay-ee", down on "o-hoo" (6 flips; before 0, or 15 with the verse's
     words flipping too).
   - Built 2026-12-12, not yet heard, from the owner's notes on the passaggio: **the mix school's crossfade, low dips
     and messa di voce** (3.5; `src/sing_registers.cc`; the registers still off unless asked, `PJ_SINGER_REGISTERS=1`).
     *The zone* is now the pedagogy's, from the first passaggio through the second: a bass A3-D4, a baritone B3-F4,
     a tenor D4-G#4, a contralto F4-C5, a mezzo G4-D5, a soprano A4-E5, a coloratura B4-F#5 (a profondo two keys
     under the bass; `PJ_REG_ZONE`, 0: the fold model's knees as before, which sit a third higher for the women and
     lower for the tenor for the mass law's sake). A woman thins across it to the head voice; a man to 0.4 of it.
     *Brief low dips:* a line that goes down for one to three notes under the mechanism it is in and comes up again
     is sung on in the head-dominant mix, not shifted twice (`PJ_REG_DIP`). The chest comes in only by (a) depth:
     the head mix carries three keys under the zone's bottom, none from five; (b) clock time, not beats: a note held
     0.8 s (a soprano's; a bass's 1.0) begins to lean in, fully from 0.5 s more, easing in over 270 ms (a bass's 350)
     and out as slowly into the next note; a rest after it leaves the release to the rest, 0.35 s sooner; an adagio's
     quarter, a moderato's half, never an allegro's passing half; (c) a forte arrival: a loud note on a strong beat or
     the phrase's end, the dip's longest, 0.6 of the way. A choir's singer (three or more lead singers) keeps the head
     mix for the blend, depth alone limiting. *Messa di voce* (`PJ_REG_MESSA`): within a held note the mechanism
     follows its level's course (the director's level line and swell, a written hairpin) at 1.5 keys a dynamic's step,
     so a swell in the zone thickens and gives it back. On Après un rêve's first 46 s (mezzo): 66 of 173 notes mainly
     thin (7 by the knees), 20 dips held, "rê-" F4 out of D-flat 5 for 0.6 s kept at 0.93; pitch as before note for
     note, levels within 1 dB. Not built from the notes: the vowel narrowing in the zone (aggiustamento: the formant
     aims' cover, step 6), and the practice drills themselves (SOVT, descending slides: how a singer learns this,
     not what is heard). `registers_mix` in tools/test.py.
     **Adopted 2026-12-12** ("let's go for the correct pedagogy ... the last file"): on by default where the style
     says `registers: mix` (singer/styles; `PJ_SINGER_REGISTERS_MIX`, 1; 0: off). The owner: "many jazz singers have
     quite a bit of cross-fading of the registers, perhaps a bit less of use of resonances", and his notes: a jazz
     singer's speech-level crossfade spans three to five keys with light compression, close to the microphone. So jazz,
     ballad and bebop sing the mix too, narrower (`reg_zone_keys` 4 round the zone's middle), lighter (`reg_head_sq`
     0.6) and with a man's top lighter than the covered classical one (`reg_man_top` 0.7 for 0.4): drafted, not heard.
     Folk stays without a plan (`registers: none`; traditional folk carries the chest high or flips, contemporary folk
     a breathy mix: both open). Open: a jazz singer's gentle flips and breathy falsetto releases on phrase ends as
     ornaments; the vowels kept speech-like through the zone (the formant aims' side); the head mix's brightness
     against measured head voice (the thin fold sings brighter than the thick in the model, the wrong way).
   - Built 2026-12-12, not yet heard, from the owner's notes (the fifty delivery words; their power, source and filter
     table; Estill's and CVT's levers; word-level delivery): **the director's delivery** (`singer/deliveries.table`,
     compiled by tools/singerstyles.py into src/singerdelivery_data.h; applied in src/sing_registers.cc). Fifty
     deliveries and a neutral one, each a row of drafted numbers: *the passaggio* (the zone moved, its span, the thin
     share at the top, the head mix's squeeze and air, how long a dip's low note is held, how deep the head mix goes);
     *the power and source* (x the lung pressure, with the voice's gain x press^-1.5 so the colour changes and not the
     balance, point by point; + the thick fold's squeeze; x the folds' opening); *the larynx* (cm lower or higher), *twang* (the
     epilarynx narrowed to an area, cm^2, the narrower of it and a manner's), *nose* (cm^2), *grit* (the folds'
     alternation: a growl at half the pitch); and *the words* by their role in the phrase: an aspirate or a hard
     onset on its first syllable, ring on a stressed word, a flash of grit on its peak note's vowel, a breath tail on
     its last note. puhuja's expression line has ring, nasal and grit per moment for it (src/puhuja/CHANGES.md
     2026-12-12). *Chosen:* `PJ_SINGER_DELIVERY=NAME` (any style; it turns the mix on), or the director for a jazz
     style (`PJ_SINGER_DELIVERY_AUTO`): a ballad, or 76 a minute or slower and not written forte, intimate; the others
     laid-back. *Limits kept* (a pianissimo G4 sang 220-400 cents flat under intimate and hushed): the breath lowered
     only to 1.15 x Titze's threshold pressure for the pitch, x the delivery's opening of the folds; the head mix's
     closure not under 0.65 of its own; the level taken back by each point's own breath, so a written pp stays 5.4 to
     7.6 dB under the ff in all 51 deliveries (neutral 6.3) and every one holds that G4 within 15 cents. The classical styles stay neutral (the adopted mix, the same sample for sample). *Measured* on Après un
     rêve in the jazz style, dry: the director chose intimate (52 a minute); belting +9 dB at 2-4 kHz against neutral
     and no note in the thin fold, breathy -4.6 dB there, the levels within 2 dB of neutral; guttural's half-pitch
     partial -10 to -23 dB under the fundamental (-56 to -70 neutral); gritty's flash: the phrases' peaks 4.6 dB more
     growl than its other notes. *Open:* the model's twang is weak (ring at 1 on every point: +1.7 dB at 2.5-4 kHz, where
     the literature has 6-12; the resonances' work); rattle and the broadband rasp are not in the model; belting's first
     resonance on 2f0, Edge above Overdrive's ceiling, the jaw and tongue columns: the resonances; the deliveries' time,
     vibrato, scoops and consonant lengths; a composer's delivery for the classical styles (Fauré's mélodies tender, his
     Requiem hymnal), offered as a listening pair, not on.
   - 2026-12-13: heard: "I like them all"; Après un rêve "classical_tender is the right one for this", the jazz style's
     neutral "equally good or can be even better", intimate and wistful good. The classical director now sings a solo
     voice's slow piece not written forte (76 a minute or slower, median velocity under 88) tender.
   - 2026-12-13, the mix and the practised tables (the owner heard "some relatively low resonance popping out, making
     some notes louder"; OrchestraReview's "long notes should land on pitch"): the vowel levels and the intonation were
     practised in the thick fold alone (a forced breath skips the register plan), and the mix's thin fold was
     foreknown 220 cents lower. Measured with the ear off: the soprano's held E5 and A5 150 cents flat, the best
     foreknowledge about 50 (soprano) and 20 (mezzo); "on-" on B4 (the nasal o, its first resonance on the
     fundamental) 4 dB over its neighbours. Both practices now sing each key in the song's mix (PJ_SINGER_VOWELS_MIX,
     PJ_SINGER_INTONE_MIX), PJ_REG_M2_PRIOR_C 40 for what moves from it; tables re-practised (six voices' intonation,
     the mezzo's and baritone's vowels). The sag in every note's first 0.8 s (-57 cents at 0.3 s, the ear on) was the
     onset correction (+95 cents) fading in 350 ms while the voice stays under for about 0.8 s: PJ_SINGER_START_MS
     700, -10 to -17 cents. "B better in both pairs": the resonance aims (PJ_SINGER_FTUNE) and the 3x/5x partial
     resonances (PJ_SINGER_PARTIAL_DB) off by default.
   - Built 2026-12-13, not yet heard: the deliveries' time, vibrato, scoops and consonants (the owner's notes on
     word-level delivery), five more columns on the style's own levers: lag (ms on the style's lay-back of the heavy
     syllables; negative ahead, never onto the note before), vib and vlate (x the vibrato's depth and delay), scoop
     (+ semitones a weighted syllable begins under), cons (x the sung and hissed consonants' lengths). The director's
     choice now comes as soon as the style is fixed (JazzSinger::chooseDelivery), before the timing is planned.
     Tender keeps them neutral (its render heard and approved): the Fauré default the same, byte for byte. Measured
     on the Fauré in the jazz style, a mezzo: the heavy syllables 10.8 ms behind (neutral), 34.8 (laid-back), 4.2
     ahead (urgent); bluesy's stress scoop 80 cents (30); crooning's long notes' vibrato about 15-20 % wider.
7. **Capture and channel** (section 11), and the radiators in the room (11.5). (H22)
   - Tried 2026-12-09, built and left off (`PJ_SINGER_AIR_HZ` 0; `Tube::ringOn`'s third part): **the mouth's highs
     as a beam ahead** (over 3.5 kHz, order 1.5, beside the ring's beam). Measured on a probe and two songs: the
     levels by band within 0.3 dB, the room's tail after a word against the word the same to 0.3 dB in every band.
     The room holds a beamed part's early energy and its reverberant share to the all-round sound's at its first
     pose, so that an instrument at rest is its calibrated self; only a part that turns changes the room's answer.
     11.5's "the lows fill the room, the highs go where the singer faces" therefore needs one of two things first:
     the singer's turn and nod moving the parts (row 24), or the voice's own reference taken as its power all
     round and not its sound on the axis (a darker room for every singer: the owner's to hear before it is done).
   - Built 2026-12-12, not yet heard: **the singer's turn and nod** (11.5, line row 24; `JazzSinger::turn`,
     `Tube::setRingPose`): the lead's ring and air beams turn with it in the room, as the synth leads and the choir's
     women already turn (Performer::project, approved with them): a phrase faces a new way 4 to 14 degrees to one
     side, three times in four the other side from the last; the head lifts with the drama's level (12 degrees over
     its range), on the phrase's highest note (4) and an accent (3), bows out of the phrase's last note (12, half way
     back to the middle) and rests a little low between phrases; a slow drift (+-2 degrees across, +-1 up and down).
     The classical school turns 0.6 as far (`PJ_SINGER_TURN_CLASSICAL`; facing the hall, the piano beside);
     `PJ_SINGER_TURN` (1) scales it, 0 standing still as before (byte for byte). Its own stream (kSingerTurn).
     **Measured** on Après un rêve in the hall (20-80 s, 1 s windows, against standing still): with the ring's beam
     alone the bands move +-0.2 dB at most, the two ears' likeness by 0.01; with the air's beam too
     (`PJ_SINGER_AIR_HZ` 3500) the 4-8 kHz band by up to 0.8 dB (sd 0.2), and every band 0.1-0.4 dB lower. The beams
     are broad (orders 1.5 and 2): a 10-degree turn moves the direct sound under 0.1 dB, the side walls' paths about a
     dB. The turn is on; the air's beam stays off until heard (its steady 0.2 dB under the lows is the room's
     normalisation of a part, not the beam).
   - Built 2026-12-12, not yet heard: **the chest a radiator of its own** (11.5, "the chest is heard"). puhuja's
     trachea, its walls moved by the pressure under the folds, now gives its radiation apart (`Synth::setChestApart`,
     src/puhuja/CHANGES.md 2026-12-12): through the tissue's low-pass (`PJ_SINGER_CHEST_LP`, 500 Hz), under 80 Hz cut
     (the lungs' slow pressure). The singer lays it out beside the voice through every gain the voice takes, and the
     room takes it as a part of the ring's source, all round, `PJ_SINGER_CHEST_BELOW` 0.28 m under the mouth (the
     breastbone); the whole voice, chest and all, is what the others and the reverberation hear. Its share follows
     the voice by itself: at the fundamental's band against the mouth's, -25 dB on a baritone's C3-G3, -37 on his
     C4-G4, -28 on a mezzo's C4-G4 (gain 1); `PJ_SINGER_CHEST` 4.5 (+13 dB, drafted) puts the baritone's low notes'
     chest 12 dB under his mouth there, his high ones 24, the mezzo's 15; the bands above fall some 20 dB an octave.
     PJ_SINGER_CHEST=0: none, the voice as before. Open: the nose's and the torso's radiators, the microphone and its
     working (11.2), the channel (11.3).
8. **Singing together:** harmony singers and duets on follow; then the choir's seats on the same rows. (H21)
   - Found 2026-12-09: **the singers of a piece did not hear each other.** Each was given the instruments' notes
     when its score was set and no other singer's: an a cappella quartet sang in equal temperament (no "singer
     tune" line in its log), each part balanced against nothing, with no harmony under its long notes. What was
     built for singing together (the shared clock, the quartet's vibrato, the duet's meeting wheels) worked from
     the notes' times alone. Measured on the hymn before anything was changed: notes begun by all four, the
     vowels' beginnings 13 ms apart at most 14 (the seats' spread), phrase ends 16 ms: time was already together.
   - Built 2026-12-09, heard on Abide with me ("otherwise ok"): **singers hear each other** (`JazzSinger::together`, once every singer's
     score is set; `PJ_SINGER_TOGETHER` 1, 0: not). Each hears the others' notes: its level against theirs (the
     balance of 2026-12-07, which had nothing to hear in a quartet), the harmony under its notes, and its tuning:
     the lowest voice first, each next one to the instruments and to the voices under it as they are tuned by
     then (the choir's practice, from the bass up; two voices each tuning to the other's written pitch would both
     move). What a note had over its tuning (the buoy, a manner's cents) it keeps. A soprano's E over an alto's C:
     12 cents down; her G: 2 up.
   - Built 2026-12-09, not yet heard: **forward by the part's role** (10.1 "the voice with the dissonance or an
     imitative entry comes forward (2-3 dB for its first notes), then yields"; `PJ_SINGER_FORWARD` 1). An entry
     alone (a phrase begun after a beat's rest or more while another voice is in the middle of a note and none
     begins with it): `PJ_SINGER_FORWARD_ENTRY_DB` 2.5 on its first note, two thirds and a third on the next two.
     The dissonance (a second, seventh or tritone against another voice for 0.15 s and 40 % of the note, held into
     it, left by a step down: the suspension): `PJ_SINGER_FORWARD_DISS_DB` 2, the resolution 1 dB under its own.
     `PJ_SINGER_ADDS` names each ("balance entry", "balance dissonance").
   - Built 2026-12-09, not yet heard, on the owner's note of Abide with me ("the background voices should likely
     sing less loud than solist voices with words -- now it is the opposite"): **backing under the line with the
     words.** A hymn's words stand once, under the soprano; the lower lines sing them lent (the score reader now
     marks a lent syllable, a byte 1 before it in the converted file, taken off by the MIDI reader into
     `SungNote::lent`), or hum, or carry a few stray words of their own. A line whose own words cover under half
     the share of the most worded line's is backing where such a line sings with it: `PJ_SINGER_BACKING_DB` 6 on a
     wordless note, `PJ_SINGER_BACKING_WORDS_DB` 3 on a lent word (a hymn's chorus, the melody a little ahead),
     and `PJ_SINGER_BACKING_MANY` 0.5 x 10 log10 of the number of backing lines more; the balance's lift does not
     undo it. Measured on Abide (`PJ_SINGER_HEAR_ONLY=N`: all planned, one singer sounding): the soprano -19.3 dB,
     the four backing voices together -14.3 before (+5.0 over her), -22.1 after (-2.8 under her). A part song with
     its own words in every line: no backing.
   - Built 2026-12-09: **a part named for a voice is sung** where another part of the score is. A separate "Alto"
     staff without words was played on the piano under the singers; a part whose name holds a voice's word
     (soprano, alto, tenor, baritone, bass, choir, voice, S A T B ...) and no instrument's (guitar, viol, double,
     electric ...) is now sung and given the words (`PJ_MXL_VOICE_NAMES=0`: not).
   - Built 2026-12-09: **a part naming several voices gives them to its lines**, high to low (the men's staff
     "TENOR BASS", the women's "SOPRANO ALTO"; `PJ_MXL_PART_VOICES=0`: not). Before, every line of such a part was
     the first voice named: Abide with me's bass lines sung by a tenor an octave up, its alto line by a soprano.
     Now a contralto, and basses at their own pitch.
   - Heard 2026-12-09, "listening is good": **the section's breaths** (10.2: "a section's breath ... is decided once, by the
     section"; `JazzSinger::breatheTogether`, `PJ_SINGER_BREATHE_TOGETHER` 1, 0: each its own). Each part's plan
     breathed where its own line asked: Abide with me's women at 18.7 s where the men sang on, the men at 39.0 s
     where the women sang on, the alto alone at 41.2 s and in every verse after. A breath a singer chooses (the
     director's phrase end, a long line's short gap, the air check's; not a written rest of its line over 0.35 s,
     and not the last resort of a line past 10 s with no better place) is now the section's: each singer who sings on
     through it in the same rhythm (a note of its own begun within 60 ms, its note before ending within 0.35 s, a
     word of its own beginning there, half or more of the two lines' beginnings together 4 s each way) and has no
     breath of its own within `PJ_SINGER_BREATHE_NEAR_S` 1.5 s breathes there too, and the parts are planned
     again, each in its first order with the shared clock as it had it, in rounds (`PJ_SINGER_BREATHE_ROUNDS` 3) as
     the lungs then choose their own anew. Where its text leans the word on the next one (the merge of step 4), the
     part keeps singing through. A singer who then needs no air ends its note with the others, silent in the breath.
     `PJ_SINGER_ADDS` names each ("breath section"). Abide: breath places all five take, 30 of 60 before, 33 of 59
     after; those left are where the men's and the women's lines move apart (a held note across it, or a word
     leaning onward in one text). The hymn's quartet already breathed as one: nothing given. Abide plans 50 s
     longer (each round plans the seven parts again, about 17 s).
   - Built 2026-12-09, not yet heard: **a note's pitch reached where the singer says** (the owner: "sometimes it
     sounds a bit sluggish or too slow in portamento-intonation"). The singer anchors a note's pitch 8 ms into its
     vowel and leaves it 8 ms before its end, but the synthesizer's pitch line passes only through keyframes, and a
     vowel's first and last stand a quarter of it from its ends: the pitch went from three quarters of one note's
     vowel to a quarter of the next, the same for a tone as for a fifth. Abide's soprano: leaps of a fourth to a
     sixth 138 ms (10-90 %, median; 208 at the 75th), "O a-bide" 240 ms. Now a pitch-only knot stands at each anchor
     (src/puhuja/CHANGES.md; `SUNG_PITCH_KNOTS` 0: none), and a vowel straight after a vowel across a syllable, with
     no consonant to carry the move, is timed as a melisma's step (`PJ_SINGER_HIATUS_STEP` 0: as before; "hiatus-step"
     in `PJ_SINGER_ADDS`). Abide's soprano after: those leaps 71 ms (78), the tenor's 72 -> 59 ms; a test of leaps
     on vowels 130-160 -> 44-88 ms. The pitch speed limit was not what held it (3.3 to 20 octaves a second the
     same).
   - Built 2026-12-09, not yet heard: **a line in volume, not single louder notes** (the owner: "the singer should
     maintain more of a 'line' in volume instead of singing single notes louder", "the same for pianist in this
     material"). Gute Nacht, the baritone's K-weighted level against its neighbours: 3.5 dB (sd) where the line asked
     1.0; 153 of 379 notes over 3 dB off. In the singer's hearing of the level: the loudness by the ear's weighting
     (BS.1770's K; `PJ_SINGER_HEAR_LOUD`), with the head's ring in (`PJ_SINGER_HEAR_LOUD_HEAD`); the resonances that
     follow the 3rd and 5th partials laid on before the hearing, not after it (they lifted an "ah" 1.5 dB over an
     "ee", unheard); the voice's 4 dB an octave by the phrase's mean pitch, not each note's (`PJ_SINGER_RISE_LINE`
     1: a leap is not louder for being a leap; 0.43 dB a semitone before); and a note's miss taken back 0.85, not
     0.7 (`PJ_SINGER_HEAR_LEVEL`). After: 1.9 dB, 25 notes over 3 dB; "ah" against "ee" +0.8 / -0.8 (+1.7 / -1.5).
     The piano: the score's fp was velocity 96 wherever written, five chords at 103 to 107 among 45 to 50 in that
     pianissimo song; an fp, sfp, sf and accent now add their push in proportion to the level they stand in
     (src/musicxml.cc, `PJ_MXL_MARKS_RELATIVE`, `PJ_MXL_FP_PUSH` 20 at mezzo forte): those chords 57 to 67, the
     largest step from chord to chord +16 -> +7 dB.
   - Built 2026-12-10, heard and approved 2026-12-10 (Abide with all the together changes "was the best"): **the section's cut-off** (10.2; `JazzSinger::cutTogether`, `PJ_SINGER_CUT_TOGETHER` 1,
     0: each its own; "cut section" in `PJ_SINGER_ADDS`). Each part rehearsed its word's last sound onto its own
     written end (`PJ_SINGER_CUTOFF_MID`, 2026-12-09, for the ends inside a phrase), and those ends were not one: the
     melody a little ahead, each part's lean and its breath its own, so on one chord of Abide with me the five ends
     lay 72.311 to 72.499 s. Now the notes that end before a silence (a phrase's last, or 0.15 s or more before the
     next) in two or more parts whose next notes begin together (each within 0.06 s of the one before; the parts'
     last notes by their ends) end at one time, the middle of their ends; the most of them within 0.25 s, so a part
     that rested long before the same beginning is not of it. The beginnings stay each part's. Abide, the 68 places
     where two to five voices stop before a silence, their last sounds apart: 37 ms (median; 56 at the 75th, 88 at
     most) -> 1 ms (6, 35). The joins under 0.12 s, sung through by the hums while the words' consonant stops the
     melody, are not cut-offs and were left (24 ms median). A seat's small spread is its rehearsal's own miss (the
     rehearsal stops within 8 ms); none is drawn.
   - Built 2026-12-10, heard and approved 2026-12-10: **the staggered breath in a held note** (10.2, "each seat out in turn,
     re-entering softly, the summed level never dipping more than 3 dB ... extended to backing singers and drones").
     A drone tied over eight bars at 60 bpm was one note of 33 s, sung on one breath to its end. Now a note longer
     than `PJ_SINGER_HOLD_MOST_S`, 10 s, is breathed in, as few times as keep each piece under that: out
     `PJ_SINGER_HOLD_GAP_S` 0.5 s, the piece before let go as any note before a silence, the piece after its
     syllable's vowel on (`SungNote::reentry`), faded in over `PJ_SINGER_HOLD_IN_S` 0.4 s, its breath
     `PJ_SINGER_HOLD_BREATH_DB` 6 dB under a usual one (it was the quick breath's +3). The parts holding long notes
     at once (sharing 0.7 of the shorter's time) breathe in turn (`JazzSinger::staggerHolds`): each as often as it
     needs, moved by its place among them 1/k of a breath's spacing, so one is out at a time. A piece is a part of
     the held note's shape and does not develop as a note of its own (with its own swell each 8 s piece rose 6 dB
     and fell). Two altos on a 33 s drone: out at 5.8, 14.1, 22.4 s and 9.9, 18.3, 26.6 s; their sum's worst dip
     4.9 dB, 1.0 s of the 28 s over 3 dB (two seats: one out is 3 dB by itself). Found on the way: a phrase's last
     note was brought to its end by at most 0.4 s, and the voice sings a held vowel some 7 % short: every phrase-end
     note over about 6 s ended early (7.8 s: 0.19 s). Now at most 0.12 of the note where that is more.
   - Built 2026-12-10, heard and approved 2026-12-10: **the choir's seats on the lead's vibrato rows** (src/choir.cc; GM 53 and its
     variants). A seat's vibrato came in as a ramp from nothing over 0.35 s after its delay, the same at every level.
     Now it grows as the lead's does (approved 2026-12-07, "beautiful, exactly what I wanted"): from 0.5 cents by
     doublings, then bending into its extent (`vibGrown`, now in src/singline.h for both), on an urge rising as a
     critically damped row from 0.75 of the delay with `PJ_CHOIR_VIB_TAU` 0.3 s; and narrower when soft, as the
     owner asked of the lead (`PJ_CHOIR_VIB_SOFT` 0.6 of the extent at velocity 61.5 and under, whole from 89.6,
     the expression's and the director's dynamics in it). One alto seat on a held G4: before full (63 cents peak to
     peak) by 0.7 s at p and f alike; now 9 cents at 0.5 s, 49 at 0.9, 61 at 1.5 at f, and 38 at p. The level rows
     (L and W) the seats had already from the director's volume lines and body courses. `PJ_CHOIR_VIB_GROW=0`:
     as before.
   - Built 2026-12-10, heard and approved 2026-12-10: **the backing follows the line with the words** (10.1, "Follow ... pulled toward
     the lead's by a follow weight; high harmony backs off; the backing sings straight under a free lead"). Each
     part found its own phrase goals (6.3) on its own notes, a hum's melodic peak as much as the tune's: on Abide
     with me the four backing lines' tension T against the soprano's correlated 0.05 to 0.13. Now a backing line's
     T (and what follows it, the level and the vibrato's extent) is the worded line's by `PJ_SINGER_FOLLOW` 0.7, its
     own goals by the rest (`SingLine::scaleRow`): correlation 0.99. A backing note adds no scoop of its own
     (`PJ_SINGER_BACKING_STRAIGHT`; the hums took 38 each, the soprano keeps her 90), and one above the worded line
     sits `PJ_SINGER_BACKING_HIGH_DB` 2 dB further under. Kept as they were: the shared clock, the forward of an
     entry or a dissonance, the melisma steps (the notes' own), the vibrato's easing on notes held together.
   - Found and fixed 2026-12-09: **a quartet did not render the same twice** (one thread did; each part alone
     did). The synthesizer's copy kept the voice at hand in process-wide switches (`vqFemale`, "the voice of this
     process", the single word's vowel rows, the per-token scales): with four singers on four threads a bass
     planned his vowels with the soprano's whenever her thread had set them last. Now each thread's own; the
     hiss's fall limit on every voice and not the first made alone; two lazily filled tables filled once
     (src/puhuja/CHANGES.md, three entries). A four-part probe: the same on every run, and the same as on one
     thread. The hymn: in a few runs of many a phrase still differed. Found and fixed the same day: a table
     made the first time it is asked for (a practice table, a resonance plan) is made on the asking singer's
     thread with voices of its own, which set the thread's switches in the middle of that singer's phrase; now
     each voice keeps its own switches and puts them on its thread only while it works. And six knobs with a
     woman's value were the first voice's for every voice of the process; now each voice's. The hymn six times,
     each singer written alone (`PJ_SINGER_DUMP_EACH=PREFIX`, a dev knob): the same every time (src/puhuja/CHANGES.md,
     two entries). The practice tables were made on several threads too: whether a voice's rows were
     practised with another's switches is not yet looked into. Looked into 2026-12-10: the intonation practice
     (`-singer-intonation`, the mezzo's and the others' 8250 cells each) made on all cores, on seven threads and on
     one thread gives one table, byte for byte (one thread: 191 minutes). The practice does not depend on its threads.
9. **Outward, a tradition at a time:** its tuning, its oscillations and ornaments, its grammar, its language, the
   mechanism it needs. The order is the owner's pleasure.
   - 2026-12-08, Arabic: the words, and the tarab manner over the maqam (not yet heard;
     research/singing_arabic.md). **Words** (src/lyrics_arabic.cc; `ar`, `ar-eg`, `ar-fus`, `ar-lev`): Arabic
     script with its vowel marks is read as written (the article's l given to a sun letter, its a dropped after a
     vowel, ta marbuta, tanwin, shadda's doubled consonants, the long vowels); without the marks by a lexicon of
     about 150 song words and then by pattern rules, each such word named in the log ("read without vowel marks,
     by the pattern rules"). Romanised texts by their digraphs (kh gh sh th dh), the chat digits (3 ayn, 7 the
     pharyngeal h, 2 hamza, 5 kh), apostrophes and a lexicon (habibi, leil, 'ein). The sounds: the emphatics as
     their plain consonants with the tongue drawn back toward a (`PJ_LYRICS_AR_EMPH` 0.5), their neighbours'
     a dark; the pharyngeal h and the ayn as a fricative and its voiced, widened, quiet twin made far back
     (`PJ_LYRICS_AR_PHAR_X` 0.30: approximate, the model has no epiglottis); q at the uvula
     (`PJ_LYRICS_AR_Q_X`); the glottal stop a short silence; kh gh; the tapped and (doubled) trilled r; a fronted
     beside plain consonants and backed beside emphatics, q, kh, gh, r. The dialect: Egyptian by default (j as g,
     q as the glottal stop, th dh as s z, ay aw as long e o), the classical language for a text with its vowel
     marks or a score that says muwashshah, qasida or Andalus (j as the affricate, q kept), Levantine by its
     signs; `PJ_LYRICS_AR_DIALECT=eg|fus|lev`, `PJ_SINGER_LANG=ar...`. A word with fewer syllables than notes
     sings its vowel on and closes at the last note. The language is guessed by the script, or by romanised
     words of the lexicon and the chat digits. No change in src/puhuja. **The manner** (src/sing_tarab.cc; with
     Arabic words or a piece tuned to a maqam; `PJ_SINGER_TARAB=1` forces, `0` off): ornaments on the longer
     notes of a melisma, more of them on a layali's words (ya leil, ya 'ein): mordents with the upper or lower
     neighbour, doubled mordents, turns, a note begun from above, the neighbours the maqam's own steps as tuned
     (Stream::kTarab; `PJ_TARAB_ORNAMENTS`); inside a vowel the ornament waits for the singer's arrival on the
     note (`PJ_TARAB_ORN_AFTER_CS`). The director's own graces are not written into such a part
     (`PJ_TARAB_DIRECTOR_ORNAMENTS=1`: they are). The zahfa slides and bent notes of src/zahfa.cc given to the
     singer, the arrival shaken narrowly (22 cents at 5.6 Hz). Vibrato otherwise narrow, quick and late
     (`PJ_TARAB_VIB_C` 14, `PJ_TARAB_VIB_HZ` 6.4, from 0.55 of notes of 0.9 s and longer), none on shorter notes.
     The qafla: a phrase's descent by step onto the tonic before a rest has its last two notes a little late
     (`PJ_TARAB_QAFLA_RIT`), a slide into the tonic, and the tonic plain to its stop (`PJ_TARAB_QAFLA`). A
     leading tone under the note it rises to is raised (`PJ_TARAB_LEADING_C` 10). `PJ_TARAB_LOG=1` lists every
     gesture with its cents. A title that names a maqam ("Maqam rast") tunes the piece to it (src/maqam.cc,
     `PJ_MAQAM_TITLE=0`). Measured (mezzo, dry): Lamma bada in nahawand on A, the same sounds from the romanised
     text, the script with its marks and the script without; ornament neighbours within 7 cents of the maqam's
     steps (mean 3.6), the qafla's slide -207 for -204 with the tonic in tune 35 ms after its written time; a
     layali in bayati on D: neighbours 13 cents off on average (29 at worst), the slides to the neutral second
     -148 for -148 and +147 for +146; a rast line on C: 19 on average (33 at worst). Not built: the free rhythm
     of a mawwal (the written note values are kept), the sayr (a maqam's path), added layali notes, a qafla on a
     note other than the tonic. Test group arabic_lyrics.
   - 2026-12-08, West Africa: the Mande jeli and Yoruba song, with their words (not yet heard;
     research/singing_west_african.md). **Words** (src/lyrics_westafrican.cc): Bambara / Mandinka (`bm`: a e ɛ i o ɔ
     u, ɲ ŋ c j, a vowel before a closing n nasal with the nasal at the next stop's place, the syllabic n, the
     older spellings ou dj tch gn ny è ò, Mandinka's final ŋ), Yoruba (`yo`: ẹ ọ ṣ, the nasal vowels, the syllabic
     nasals, the three tones from the marks; p and gb, the doubly articulated k͡p ɡ͡b, are sung as p and b under
     the tongue's body raised toward the velum in u's shape, `PJ_LYRICS_LABIOVELAR_MIX` 0.7: approximate, the
     velar seal is not made; j as dʒ) and Wolof (`wo`, by its code or xml:lang only). A Yoruba text without marks
     gets the dots and tones of about ninety common words. The language is guessed by the letters ɛ ɔ ɲ ŋ / ẹ ọ
     (two, or one with a word of the language) or by two of its own words with two fifths of all words its; a
     score's xml:lang for another language, or another language's letters (ñ ã õ ç ¿ ¡, Vietnamese's, the Indian
     transliteration's), stand against it. `PJ_SINGER_LANG=bm|yo|wo`; `PJ_LYRICS_TRACE=1` shows the sounds with
     tone letters. **The jeli's manner** (src/sing_westafrican.cc, on Bambara words; `PJ_SINGER_WAF=jeli`, `0`
     off): each phrase is donkili (the song) or sataro (declaimed: five notes or more, quick, a syllable a note,
     a third of the steps repeated notes). Along a sataro line the breath-shaped descent (3.9, 6.6): the level
     from +`PJ_JELI_START_DB` (3) to -`PJ_JELI_END_DB` (5) against the line's own, the folds from pressed to
     easy and the mouth from open to less (`PJ_JELI_DESCENT`); the level meant is given to the hearing of the
     level too, which had taken two thirds of it back. The voice tense and bright throughout (`PJ_JELI_TENSE`:
     folds x 0.82, mouth + 0.18, the breath 2 dB up for the air the pressed folds do not pass); straight tone with
     a quick narrow shake over a long note's last third (`PJ_JELI_SHAKE_CENTS` 9, `PJ_JELI_SHAKE_HZ` 6.8;
     `PJ_JELI_STRAIGHT=0`); a mordent to the scale's next note on a quarter of the longer donkili notes on a beat
     (`PJ_JELI_MORDENT`, Stream::kJeliOrnament); a fall off a sataro line's last note (`PJ_JELI_FALL_CENTS` 150);
     a phrase's held highest opening note 1.5 dB up. Further singers of the piece are the chorus: straight, half
     the tenseness, no ornaments. **Yoruba song** (on Yoruba words; `PJ_SINGER_WAF=yoruba`): the first singer is
     the lead, each phrase 0.6 to 1.4 of `PJ_YORUBA_LAG_MS` (30) behind the beat (Stream::kYorubaLeadLag), half
     the vibrato and late; the others the chorus, on the beat and straight (its thirds are the score's).
     **Lexical tone** (8.4), both languages: a syllable's tone against the one before is an onset gesture, from
     below after a lower tone and from above after a higher one (`PJ_WAF_TONE_CENTS` 90 a tone step asked, 0.6 of
     it where the tune already goes that way, 0.7 for the falls; `PJ_WAF_TONE_RISE_MS` 140, `_FALL_MS` 100;
     `PJ_WAF_TONE` scales, 0 none; Mande words half: `PJ_WAF_TONE_BM`), a contour tone on its own syllable, a
     phrase's last low tone sinking; the written notes are not moved. The log counts the tune's steps that go the
     tones' way, against them, and on a repeated note. The log line: "(singer 0, mezzo: the jeli's manner, by the
     Bambara words: 2 of 6 phrases declaimed ...)".
     Measured (the voice alone, a self-made Sunjata-style score, mezzo; tools/test.py `west_african`): along the
     two declaimed lines (24 syllables at 6.4 a second and a held last note; 5.4 a second over the whole breath)
     the level against the same line with `PJ_JELI_DESCENT=0` is +1.7 and +2.4 dB at the beginning, -2.5 and -2.8
     dB on the last quick notes, -4.1 and -4.2 dB on the last note; the line's own fall from its first to its last
     quick notes is 9.3 and 9.0 dB (5.1 and 3.8 without). The brightness moves less: the 2-5 kHz band against
     0.1-1 kHz is 0.4 to 1.1 dB up at the beginning and 1.2 to 1.3 dB down at the end; the spectral centroid does
     not show it (1449 to 1509 Hz and 1682 to 1182 Hz with, 1476 to 1510 and 1690 to 1211 without: the words
     decide it). The tense voice on the held opening note: that band ratio +1.8 dB, the level within 0.2 dB. The
     shake: +-3 cents straight, then +-8 cents at 6.7 Hz. The fall: 130 cents in the last 80 ms. Yoruba tones on
     the tenor lead ("Iṣẹ́ Olúwa kò lè bàjẹ́ o"): jẹ́ after the low bà begins 106 to 119 cents under and is on
     the note after 120 ms (without: within 33 cents); lú after a mid tone 68 to 74 cents under, there in 90 ms
     (without: within 24); gbọ́n after ẹ̀ 48 under where it overshot 87 over; kò after a mid tone from 56 cents
     over (39 without). The lead's onsets 26 and 41 ms behind the plain ones.
     Open: only the ear can say whether the descent, the tenseness and the tone gestures are the right size;
     the brightness along the breath is small against the level's fall; k͡p ɡ͡b need a second closure on the
     tract; the kora's and balafon's tunings (tomora, hardino, sauta, the bala's seven near-equal steps) are not
     built: the instruments are in twelve-tone equal temperament and the singer keeps theirs (6.8: a table per
     piece on the plucked instrument first, read by the singer); sataro's free rhythm is the score's (the singer
     does not loosen it against the ostinato, 3.9); the director reads such a score as Baroque and writes its own
     trills and appoggiaturas in; oriki, the Bambara tones from a lexicon, downdrift, Wolof's guess: not built.
   - 2026-12-08, **the Latin American manners** (the owner: South and Latin American singing on the Spanish and
     Portuguese words; not yet heard). src/sing_latam.cc/.h; research/singing_latin_america.md has the practice
     and every number. A manner is chosen for a part with American Spanish or Brazilian words by the piece's
     title, names and file name (bossa, Jobim, Ipanema ...; samba; tango, Gardel, Volver ...; bolero, Bésame mucho
     ...; ranchera, mariachi, Cielito lindo ...; huayno, Valicha, Ojos azules ...; yaraví), and for Brazilian
     words also by the accompaniment (a fifth or more of its chords begun off the beat and held over the next:
     bossa nova). `PJ_SINGER_MANNER=bossa|samba|bolero|ranchera|tango|huayno|yaravi` forces one on any words, `=0`
     turns them off; the log says "(channel 1: the singer's manner: bossa nova, by Brazilian Portuguese words,
     and "bossa" in the piece's title ...; -9.0 dB and 0.30 of the dynamics' range, the microphone +8 dB nearer; 4
     phrases: 2 begun late, 1 ahead, 1 behind ...)". With a manner the Romantic clock toward the phrase's goal is
     not used; the manner has its own (`PJ_LATAM_CLOCK` x it), drawn by the phrase.
     - **Bossa nova:** 9 dB under the default manner, 0.3 of its dynamics; breath in the tone (the air row 0.35,
       `PJ_LATAM_AIR`); the close microphone 8 dB nearer (`PJ_LATAM_NEAR`: the direct voice keeps its place, the
       room is 8 to 9 dB less); the larynx at speech height (`PJ_LATAM_LARYNX`); no vibrato but a trace late in
       about half of the phrases' long last notes (`PJ_LATAM_VIB=0`: the default's); the time floating: a phrase
       begun 0.22 to 0.38 of a beat late and caught up, or carried 0.14 to 0.28 of a beat ahead at its end, or
       behind throughout; a long last note not held (what it has over a beat and a half halved), let go in
       0.22 s.
     - **Tango canción:** the fraseo against a strict accompaniment: between two strong beats the syllables late
       and hurried onto the next (a note at x of the way sung at x^0.62..0.8) or hurried and waiting (x^1.25..1.45),
       a phrase begun up to 0.28 of a beat late, the strong beats' notes in place; 1.45 of the dynamics' range
       and each phrase 1.5 to 4 dB over or under the last by turns, strong weighted syllables +2 dB; portamento
       over a note's last 100 ms; the arrastre from 120 cents under; a quick vibrato (x 1.15 the rate) on the
       phrases' last notes from a fifth of the note, a smaller one late on other held notes, none between.
     - **Bolero** (behind the beat, soft scooped beginnings, portamento, vibrato from a third of the long notes),
       **ranchera** (the full voice, +2.5 dB, wide vibrato and a swell on long notes, the cry from 180 cents under,
       the break upward at a long note's end), **samba** (the sixteenths as the shaker has them, off-beat
       syllables pushed), **huayno** (pressed and bright, straight or a narrow fast vibrato, the break upward
       before a lower note, the grace from the step above, the fall at a line's end, all on the melody's own
       steps), **yaraví** (soft, behind, sinking phrases, falls). The pitch gestures (`PJ_LATAM_GESTURES` x how
       often) are added to the note's aim as the file's pitch wheel is.
     - Measured on the dry voice (`PJ_SINGER_DUMP`), self-made phrases over a simple accompaniment, manner
       against default: bossa -9.4 dB, vibrato 3 cents for 23, the notes' beginnings as heard following the plan
       (correlation 0.94, 17 ms apart on average; a phrase's first notes +66 ms on the written time, its last
       -22 ms), the long last note sung 1.2 s for the 1.67 written and silent 0.9 s earlier; tango +1.1 dB with the notes' levels spread 10.9 dB for
       8.4, the moves as planned (correlation 0.90, up to +162 ms), last notes' vibrato at 6.8 to 7.0 Hz for
       6.2, coming in at 0.45 to 0.7 s for 0.2; bolero -3.7 dB, +65 ms behind; ranchera +4.4 dB, 45 to 55
       cents; huayno +1.1 dB, 12 cents at 7.3 to 7.7 Hz for 27 at 6; yaraví -3.9 dB; the breaks, scoops and
       falls sung at about their planned size (a 200 cent break 150 to 250).
     - Check: tools/test.py `latin_manners`.
     - Open, plainly: the falsete's flip (one register in the voice: the break is its pitch gesture alone);
       bossa's gentle consonants (nothing softens them; only the level does); the samba's brightness beyond a
       little pressed folds; Rioplatense Spanish; Quechua words (not built: no ejectives, no q); recognition
       by rhythm for the Spanish manners (by name only); a harmony singer under a lead keeps the default
       vibrato; the manners' numbers are first values from the literature, none measured from recordings.
   - 2026-12-08, flamenco cante and Portuguese fado (not yet heard; research/singing_flamenco_fado.md). Two manners
     of the lead singer on the Spanish and Portuguese words, in src/sing_iberia.cc/.h, and the cante's Andalusian
     diction in src/lyrics_andaluz.cc/.h. A manner is a reading of the part made before the singer plans it
     (`iberiaRead`, in setScore: notes added, moved, given levels), and a few things asked of the voice as it
     sings (`iberiaTune`, `iberiaVibrato` in vibOf, `iberiaVoice` in take, `iberiaLarynx`). Ornament and clock
     choices by `Rng` (streams kCanteClock, kCanteMelisma, kFadoClock, kFadoVoltinha, by the singer). The log says
     what was chosen: "(the singer's manner: flamenco cante, soleá, over the compás (Spanish words, and the
     score's title or names say "soleá"): the mode Andalusian (Phrygian) on E; 1 quejío, 5 syllables spun, 2
     terraced runs, 38 melisma notes; 6 phrases floating and landing on their last note ...)".
     `PJ_SINGER_IBERIA=cante|fado` forces one, `0` neither; `PJ_SINGER_IBERIA_LOG=1` prints every note as read.
     - **Recognised:** cante: Spanish words and a palo in the score's title or names (soleá, seguiriya, bulerías,
       alegrías, tientos, tangos, fandango, malagueña, saeta, granaína, taranta, toná, martinete; cante,
       flamenco, jondo; `PJ_CANTE_PALO` names one). Fado: Portuguese words and "fado" there, or Portugal's
       Portuguese over plucked strings alone in a minor key. A MIDI file has no title: the knob. German words
       under the title Fandango: no manner. The Latin American manners (src/sing_latam.h) stand back when one of
       these is chosen.
     - **Cante, the melisma:** the quejío (an "ay" of a second or more: 0.42 of it held strong and straight, then
       turns by the mode's steps round the note, `PJ_CANTE_ORN_MS` 125 ms a note, a last hold); a long stressed
       syllable spun the same way after its first half (`PJ_CANTE_SPIN` 0.6 of them); a fall of a third or more
       into a phrase's last note or a long one as a terraced run down the mode's steps, a step touched again
       from the one above while there is time (`PJ_CANTE_RUN`). Each melisma note begun from the glottis: the
       breath dips `PJ_CANTE_PULSE_DB` (5) over the 25 ms either side of its beginning and the folds press, then
       a small push. The ornament's scale is the Andalusian mode's descending form (no major third: that is the
       guitar's) when the part's tonic (the bass of the others' last chord) has its half step above in use.
     - **Cante, the degrees:** on the way down the second degree `PJ_CANTE_SECOND_C` (+25 cents) and sinking
       `PJ_CANTE_UNSTABLE_C` (20) through the note, the minor third `PJ_CANTE_THIRD_C` (+35), a sung major third
       `PJ_CANTE_THIRD_MAJ_C` (-20); held notes only (a melisma's quick notes came out 50 to 80 cents high with
       them); the guitar tempered.
     - **Cante, the tone and the time:** the folds together (`PJ_CANTE_ADDUCT` 0.82 of their opening), the breath
       `PJ_CANTE_PRESS_DB` (2) over the school's, the larynx at speech height (`PJ_CANTE_LARYNX` -0.5 cm); no
       vibrato, a wobble of `PJ_CANTE_WOBBLE_C` (40 cents either way) at `PJ_CANTE_WOBBLE_HZ` (4.3) from 0.4 of a
       held note (0.9 s or longer). Bound palos: a phrase floats (its first note up to `PJ_CANTE_FLOAT_MS` 70 ms
       late, one in four early, less and less towards its last note, which lands as written: the soleá's 10 when
       the score puts it there). Free palos (fandango, malagueña, saeta ...): within a run of joined notes the
       long ones longer and the short shorter (`PJ_CANTE_LIBRE` 0.3, at most a quarter either way), the run's
       ends kept.
     - **Andalusian diction** (on with the cante; `PJ_LYRICS_ANDALUZ=1`/`0`): a closing s breathed before a
       consonant or a vowel and dropped before a pause, the vowel before it opened (los niños lɔh niɲɔ;
       `PJ_ANDALUZ_S` 2: always dropped); a last d and the d of -ado -ada -ido -odo dropped (`PJ_ANDALUZ_D`); seseo
       (`PJ_ANDALUZ_CECEO=1`: ceceo); l before a consonant r, a word's last r and l dropped before a pause or a
       consonant with the vowel opened (`PJ_ANDALUZ_LR`); ch ʃ (`PJ_ANDALUZ_CH`); j h (`PJ_ANDALUZ_J`); ll ʝ; a last
       n ŋ. What the text writes itself (pa', na', cantao) is read as written. `PJ_LYRICS_TRACE=1` prints each
       word changed ("andaluz: mucho: mˈuʧo -> mˈuʃo").
     - **Fado:** the rubato inside the bar (a bar's longest stressed syllable held `PJ_FADO_ESTILAR` 0.3 of its
       length longer, `PJ_FADO_ESTILAR_MS` 160 at most, the notes after it late by less and less to the bar's
       last, four bars in five); voltinhas (`PJ_FADO_VOLTA` 0.35 of the stressed syllables, `PJ_FADO_VOLTA_APART`
       2.5 s apart at least: an upper or lower mordent, or four quick notes and home on a long one; and a turn
       at the end of the note before a phrase's last; `PJ_FADO_VOLTA_MS` 85 a note); a long note
       (`PJ_FADO_LONG_S` 1.2) straight for `PJ_FADO_VIB_AT` 0.4 of it, then a vibrato of `PJ_FADO_VIB` 1.6 x the
       singer's own extent at `PJ_FADO_VIB_HZ` 6.4, with a swell (`PJ_FADO_SWELL`); stressed syllables slid into
       from `PJ_FADO_SCOOP_C` 110 cents below over `PJ_FADO_SCOOP_MS` 130 (`PJ_FADO_SCOOP` 0.45 of them); each
       phrase from `PJ_FADO_WHISPER` (0.22 of the drama's range, the breath `PJ_FADO_WHISPER_DB` 4 lower still
       and the folds apart) to `PJ_FADO_PEAK` 0.85 on its highest note; the last phrase's last notes late by up
       to `PJ_FADO_RIT_MS` 140, the last note `PJ_FADO_FERMATA` a quarter longer and cut off (the folds closed
       over its last 40 ms).
     - **Measured** (the dry voice, scores and tools in the scratch directory of the session; a soleá on a
       traditional letra over a twelve-count E Phrygian compás, a malagueña's tercio, a fado menor on a popular
       quadra; tenor sounding E4 to C5, mezzo):
       - soleá, the quejío (A4 for 6 counts): straight 1.31 s, then A-B-A-G-A-B-A-B-A-G-A-B-A in 1.43 s
         (8.4 notes a second, each within 21 cents of its pitch), a last hold; the breath's dips at the notes'
         beginnings 6.6 dB (4.7 with `PJ_CANTE_PULSE_DB=0`: the steps themselves; 1 dip in the Romantic reading);
       - malagueña, the quejío (C5): straight 0.97 s, C-D-C-B-C-D-C-D-C-B-C-D-C in 1.5 s (8 a second), dips 6.6 dB;
       - the terraced run A4 to E4 ("centro"): A, G, F, G, F, E in 0.12 s steps;
       - the cadence A-G-F-E after the quejío: G4 +30 cents, F4 +25, E4 +2 (the Romantic reading: -13, 0, +3);
         the second cadence: +40, +26, +4;
       - the wobble on the held E4: 39 to 45 cents either way at 4.2 to 4.3 Hz from 0.55 s into the note (the
         Romantic reading: 25 cents at 6.2 Hz from its beginning);
       - fado, the long B4 (2.28 s): straight for 1.0 s, then 41 to 43 cents either way at 6.2 to 6.5 Hz, the
         level 2.9 dB up through it (the Classical reading: 20 to 28 cents at 5.9 Hz from 0.3 s, 1.9 dB);
       - fado, the rubato: the note after the stressed syllable 145, 165 and 165 ms late in three bars
         (measured at the pitch's change against the plain reading), the bars' first notes within 15 ms;
       - fado, a phrase's first note 7 dB under its peak (1.9 dB plain).
     - Check: tools/test.py `iberia_manner` (the recognition both ways and the knob, the Andalusian sounds of
       eleven words, the quejío's notes, the cadence's cents, the fado's counts).
     - **Open:** roughness (the rajo, the voz afillá: subharmonics, jitter, shimmer of pressed folds) is a
       missing mechanism of the voice; the pressed tone is only adduction and breath. The pulse at a melisma's
       notes adds about 2 dB to the dip the pitch step makes by itself: perhaps too little to be heard as
       articulation. The director still reads the score in its own school: its rubato and final ritardando
       move the guitar with the voice (a compás should be strict: `PJ_RUBATO=0 PJ_DIRECTOR_RIT=0`), and its
       Classical ornaments are written into a fado's tune before the manner reads it (`PJ_ORNAMENTS=0`). The
       voice leaves a long note for the next some 0.2 to 0.35 s early in a melisma (a slow glide: the voice's
       own way between slurred notes, also outside these manners). The manner's notes above the written ones
       can leave the voice's range (two of the soleá's on D5 for the tenor). The inflections are fixed numbers
       by degree, not learnt from recordings; the palos' own melodic models, the seguiriya's uneven beats as
       landing points, the jaleo, the guitarra portuguesa's part and Coimbra's own manner are not built.
   - 2026-12-08, **Japanese: the words, and the min'yō and enka manners with kobushi** (not yet heard).
     src/lyrics_ja.cc/.h, src/sing_japan.cc/.h; research/singing_japanese.md has the practice and its sources.
     - *The words.* Kana (hiragana and katakana, the small ゃゅょ and small vowels) and rōmaji (Hepburn's and the
       kunrei spelling: shi/si, chi/ti, tsu/tu, fu/hu, ji/zi, sha/sya, the macron's long vowel) are read mora by
       mora into the same sounds; Sakura's kana and rōmaji scores give the same dry voice sample for sample. ん on
       its own note is sung on the nasal, its place by what follows (m, n, ŋ; a nasalised vowel before a vowel, y,
       w, s, h); っ is the next consonant's closure held on the note before; ー sings on. u is unrounded (puhuja's
       u 0.35 of the way to the neutral vowel, `PJ_LYRICS_JA_U`), r one tap, fu at the lips, shi at the hard
       palate, hi as ç, を o; は and へ as wa and e where the score divides its words. i and u are never devoiced.
       g inside a word and the particle が as ŋ in the two manners (`PJ_LYRICS_JA_NASAL_G`). Kanji: a table of
       about fifty characters of the test songs' words, an unknown one named in the log and sung on "a". The
       language is known by any kana, and in rōmaji by every syllable being of the Japanese shapes with its
       function words among them (`PJ_SINGER_LANG=ja` forces it). Nothing new in src/puhuja: the sounds are made
       from its phonemes and a place on the line.
     - *The manner* is chosen for a part with Japanese words: by the title or file name (節 bushi, 民謡, 音頭 ondo,
       追分, 甚句: min'yō; 演歌 enka), else five notes and no band: min'yō; five notes, a band and a slow song: enka;
       else plainly. `PJ_JA_MANNER=minyo|enka|off`. The log: "(the singer's manner: min'yō (the score names it:
       "節"); its kobushi on the yō scale: D E G A B, ending on A; g inside a word as ng)". The director's European
       ornaments (trills, appoggiaturas) are not written into a piece sung in Japanese (`PJ_JA_ORNAMENTS=1`: are).
     - *Kobushi* (6.5's gesture program): 2 to 5 notes of 60 to 100 ms (enka 2 to 4 of 80 to 120) on the piece's
       own five notes around the held one, at the end of a syllable's last note; in min'yō on most held notes
       before a descent and some others, never two notes running nor within 1.5 s; in enka once a phrase (twice in
       a long one), on the longest note before a descent. The far side of a wide gap of the scale gives way to the
       near one. Each of its notes begins with a small catch of the breath (`PJ_JA_KNOT_DB` -2.5). Drawn by
       `Rng` on `Stream::kSingerKobushi` (the note or phrase, the singer, `PJ_JA_SEED`). `PJ_JA_KOBUSHI` x how
       often (0: none), `PJ_JA_KOBUSHI_MS`, `PJ_JA_KOBUSHI_DEPTH`, `PJ_JA_KOBUSHI_GLIDE_MS` 24, `PJ_JA_LEAD_MS` 10.
     - *Min'yō:* the vibrato at 0.15 of the singer's own (`PJ_JA_MINYO_VIB`); yuri on long notes (3.6 Hz, 70
       cents either way, two to four counted waves growing: `PJ_JA_YURI`, `_HZ`, `_C`); a phrase's last note cut
       off with a flick up of 120 to 200 cents over 80 ms, a few let fall (`PJ_JA_FALL`).
     - *Enka:* the phrase's last long note straight for 0.4 of it, then 70 cents either way at 5.0 Hz blooming
       over 0.35 s (`PJ_JA_ENKA_VIB_C`, `_HZ`, `_DELAY`), the other notes' vibrato x0.6; shakuri into a note
       reached by a leap up (`PJ_JA_SHAKURI`); the sob at the start of a phrase that holds the song's high notes
       (the pitch dipped 120 cents and back in 110 ms, the breath caught and pressed: `PJ_JA_SOB`, `_C`, `_DB`);
       the fall at a phrase's end. `PJ_JA_LOG=1` prints every gesture.
     - Measured on the dry voice (the scores of scratchpad agents/japanese/mk_ja.py; mezzo). Sakura's first long
       B4: the yuri's two waves at 3.3 Hz reach +28/-58 and +63/-68 cents (asked growing to 70), then the note
       lies within 8 cents for 0.4 s (sung plainly it swings -36 to +12 in the singer's vibrato), then the
       kobushi +100 0 +100 0 (asked 64, 88, 71, 89 ms) is sung +85, -15, +87 cents, its upper notes about 70 ms
       each. Sōran Bushi's E4 with +300 0 +300 0 (82, 100, 82, 108 ms): +277, -27..+10, +280, back within 7 cents;
       the upper notes 60 to 70 ms. The enka phrase's last A4 (2.74 s): straight within 18 cents for 1.1 s, then
       4.9 Hz at 65 growing to 68 cents either way (asked 4.89 Hz, 70). Its shakuri came out 84 cents deep over
       150 ms (asked 200: the consonant hides the start), the fall -132 cents.
     - Tests: `japanese_lyrics` in tools/test.py (the reading of kana and both rōmaji spellings, the guess, the
       manner by title, the kobushi's notes on the scale, the enka vibrato's plan, `PJ_JA_MANNER=off`).
     - Open: the alveolo-palatal sounds are the nearest of puhuja's (ɕ a ʃ at the palate, tɕ dʑ its ʧ ʤ); the
       uvular nasal is ŋ (moved back to the uvula the voice's air blew up); the min'yō voice's own colour (bright,
       tense, high) is not built (the tract and the source are the voice coach's); free rhythm (oiwake) is not
       handled; the hayashi calls are sung by the same voice where the score writes them; the sob has no creak;
       kanji need a dictionary. The pitch tracker reads an octave low for some 50 ms at the end of two enka
       phrase-end notes (under the release, with and without the fall): to be heard whether that is a creak.
   - 2026-12-08, **blues, gospel and soul: the manner of the African American vocal traditions** (not yet heard;
     research/singing_blues_gospel_soul.md). A manner of the lead singer on English words, in src/sing_soul.cc/.h,
     planned once for the part before it is sung and laid on the jazz school's voice (the score's Romantic school
     is left: the style goes back to the part's pace, a ballad or jazz).
     - Recognised by: the title's words ("blues", "gospel", "spiritual", "soul", a few titles); else the twelve-bar
       form in the others' chords (I I I I, IV IV I I, V IV I I: ten bars of twelve from one of the first four
       bars); else two blues words over dominant seventh chords; else two gospel words on a pentatonic tune. Soul
       only by the title or the knob. The log: "(singer 0, baritone: sung in the blues manner (the twelve-bar form
       in A): the key A; 3 blue thirds (+40 c, bent into), 7 low sevenths (-31 c), 1 flat fifth slid, 1 run ...)".
       `PJ_SINGER_MANNER=blues|gospel|soul` forces one, `=none` turns it off; `PJ_SINGER_MANNER_LOG=1` prints
       every note's plan.
     - Blue notes as sung pitch, by the chord heard under the note (the others' notes in its first 0.6 s: root,
       third, seventh), not by the key: the minor third over a major or dominant chord 40 cents up
       (`PJ_SINGER_BLUE_THIRD_C`), begun 15 cents under the tempered third and pushed up over 0.1 to 0.3 s; the
       minor seventh over a dominant chord 31 cents down (`PJ_SINGER_BLUE_SEVENTH_C`; half over a plain triad
       outside the blues); the flat fifth (the chord's or the key's) a slide of 45 cents through the note towards
       the note it goes to (`PJ_SINGER_BLUE_FIFTH_C`). `PJ_SINGER_BLUE` x all (0: tempered by the spectra as
       before). Measured on the blues (baritone) and the soul phrase (tenor), the later half of each note against
       its tempered key: thirds +40, +32, +37 (asked +40; a 0.27 s one still on its way, -24); sevenths
       -32, -35, -47, -31, -35, -47, -30, -37, -31, -33 (asked -31); the long third begins at +1 and is at +37 by
       0.27 s. (A struck chord's ringing counts a quarter against the chord sounding: at a chord change the new
       chord is the one heard.)
     - Runs, as steps of the pitch line inside the written note (the syllable sings on; the vibrato off from 60 ms
       before to the landing, a 1 dB breath pulse on each tone, `PJ_SINGER_RUN_PULSE_DB`): on a note of 1.1 s and
       a beat and a half or more on a chord tone, never on or beside three written notes quicker than 0.2 s. A
       figure in the chord's major pentatonic (gospel) or the key's minor one (blues), the third and seventh
       inflected as above, landing on the written note on a beat as the band plays it (the others' nearest note
       beginning), with 0.45 s or 30 % of the note left to hold at a phrase's end; or, where three scale tones or
       more lie on the way, into the next note. Figures "2 1 6 | 1" to "1 2 3 2 1 6 5 6 | 1"; 10 to 14 tones a
       second in gospel, 10 to 12 in soul, 7 to 8 in the blues (`PJ_SINGER_RUN_RATE`); a first tone that leaps
       is 0.6 longer. How often: `PJ_SINGER_RUNS` (1; 0: none) x 0.45 gospel, 0.35 soul, 0.2 blues, x 0.6 at the
       song's beginning to 1.4 at its end, x 1.25 for each earlier time the phrase's words were sung; the song's
       last long note always in gospel and soul. A flip (the upper neighbour for 85 ms) on middle-length notes.
       The voice rises slower than it falls: a rise is asked 18 % more (`PJ_SINGER_RUN_UP`), a rise on a rise in
       a tone under 0.13 s up to 70 % more (`PJ_SINGER_RUN_PEAK`), a fall 6 % less. Measured (Amazing Grace,
       mezzo, six runs; the soul phrase; the blues): tones at 9.3 to 12.0 a second in gospel (8.6 soul, 6.6
       blues, with the longer first tone), each within 26 cents of its meant pitch but the tone after a
       six-tone figure's peak (31 and 58 flat) and the blues run's inflected third (33 flat), the pitch within 35 cents of each tone 0 to 35 ms after its time, the landing
       reached 15 to 30 ms after the beat at -8 to +8 cents.
     - Delivery: scoops into accented notes (70 to 150 cents over 90 to 160 ms; the blues' major third over a
       dominant chord always from 90 under; `PJ_SINGER_SCOOPS`); the fall-off on a phrase's last note of up to
       1 s (150 to 350 cents over its last 140 to 220 ms with the breath eased; `PJ_SINGER_FALLS`; one asked
       -300 measured -296); the vibrato (`PJ_SINGER_MANNER_VIB` x): the blues straight with 32 cents on a phrase's
       last note from its middle (measured 26 to 28), soul 55 cents at 5 Hz coming in slowly late in a held note
       (after the run's landing on the 7.5 s note: 59 cents at 4.9 Hz), gospel a shimmer of 20 cents at 6.8 Hz
       from a quarter of the note (measured 15 to 25 cents at 5.9 to 7.5 Hz); phrases behind the beat
       (`PJ_SINGER_MANNER_LAYBACK` x 90 ms blues, 50 soul, 35 gospel, each phrase's own by lot, the following
       notes catching up; the voice's onset measured 85 to 100 ms later than with the manner off on three blues
       phrases, 75 and 90 on the soul phrase's two); the meant breath (a phrase of 2 s or more: its breath's last
       quarter second raised 6 dB, the blues 3; `PJ_SINGER_BREATH_HIT_DB`); a squall on the highest held note of
       the last 45 % (gospel, soul): level and brightness +2.5 dB, the folds a little pressed
       (`PJ_SINGER_SQUALL_DB`); low quick off-beat notes half spoken (the pitch sinking 70 cents through them);
       a repeated phrase's words a little louder each time.
     - A gospel choir (three singers or more): the first sung part is the lead (`PJ_SOUL_LEAD`), the others the
       response: no lay-back, no ornaments, no vibrato but a trace on the last chord, the backbeat accented
       (velocity +14 on beats 2 and 4, `PJ_SOUL_CHOIR_BACKBEAT`), each repeat of a phrase's words +5
       (`PJ_SOUL_CHOIR_RISE`). The file player tells the singers how many they are (soulSingers()).
     - Unchanged elsewhere: without the manner no plan is made and every hook is skipped; a German line on the
       blues' own accompaniment renders to the same samples with `PJ_SINGER_MANNER=none` and without. Test:
       `soul_manner` in tools/test.py. Streams: kSoulDelivery, kSoulRuns.
     - Open: grit, growl and rasp (the false folds, section 12 row 7: not faked with noise; the squall is level
       and colour only); hums and moans on m and n (a score's "mm" is read as a word); the gospel climax's wide
       slow vibrato (4.5 Hz, 150 cents); the blue third's own slow movement through a long note; runs of written
       notes (the tones are steps of one note's pitch line, so each tone has no consonant or vowel change of its
       own, and the practised intonation goes by the written key); a 12/8 or 6/4 bar is taken as compound, a
       6/8 bar as three quarters; the choir's response has no shared-onset machinery beyond each singer on the
       beat; the pitch leaves a note some 0.3 s before a following slurred note, with the manner and without.
   - 2026-12-08, China: Mandarin words, the folk song (民歌), the national style (民族唱法) and the art song (not
     yet heard; research/singing_chinese.md). **Words** (src/lyrics_zh.cc, the table src/lyrics_zh_table.h
     generated by tools/zhtable.py from the Unicode Han Database's kMandarin readings, Unicode License v3: 8836
     characters of GB 2312 and Big5's frequent level, the commonest reading, the particles as lyrics have them):
     Chinese characters, or pinyin with tone marks, tone numbers or none; one syllable a note, sung as head, belly
     and tail (8.3): the initial and the medial i u ü as a short vowel on the beat (`LyricSyl::lead`), the main
     vowel taking the note and a melisma's notes, the closing i or u after 0.88 of the vowel
     (`PJ_LYRICS_ZH_BELLY`; `LyricSyl::turnAt`), the n or ng as the late coda. The apical vowels of zi ci si and
     zhi chi shi ri, ü after j q x y, ian and üan with ɛ, er and erhua. No change in src/puhuja: the sounds are
     puhuja's with other places and tongue shapes, and approximate: j q x as dʒ tʃ ʃ in front of ʃ's place (0.80
     of the tract) under i's tongue, zh ch sh behind it (0.73) under a tongue half-way to ɚ's, r as ɹ, h a
     lightened velar fricative, e as ʌ half-way to the neutral vowel. The aspiration contrast by the voice's own
     aspirated p t k against its b d g, dz, dʒ (`PJ_LYRICS_ZH_STOPS` 1; 0: unaspirated p t k against the same
     with an h after them, which measured as a silent lag of 45 ms with no breath noise). A syllable's tone goes
     with it (`LyricSyl::tone`); a neutral-tone one is sung lightly. Recognised by Chinese characters (without
     kana), by tone marks or numbers on half the syllables, by the score's xml:lang zh, or by plain pinyin
     throughout with a quarter of the syllables in pinyin's own spellings; `PJ_SINGER_LANG=zh`;
     `PJ_LYRICS_ZH=0`: not recognised, as before. **The manner** (src/sing_zh.cc; `PJ_SINGER_ZH_MANNER=folk|
     north|minzu|art|0`, else by the score's title and names: 民歌 / folk / traditional, a northern form or land,
     an art song's composer, else the national style; one log line "(Mandarin: ... manner (why): ...)"). The tones
     as inflections where a syllable begins (8.4): a second tone from 60 cents under over 90 ms, a third from 95
     under over 130 ms, a fourth from 70 above over 80 ms, a first none; half when the melody already moves that
     way into the note, 0.7 against it; x 1 in folk song, 0.7 in the national style, 0.2 in art song
     (`PJ_SINGER_ZH_TONE` x that, 0: none). Ornaments from the singer's own stream (`Stream::kSingerZhOrnament`;
     `PJ_SINGER_ZH_ORNAMENTS` x how often, 0: none): the slide (滑音) into a note a third or a fourth above the one
     before, from 0.75 to 0.95 of the way under it over about 100 to 160 ms (folk 0.7 of such notes, national
     0.5, art 0.12; downward 0.3 / 0.2 / 0), the grace note (倚音) from the part's next scale note above, 55 to
     80 ms (0.15 / 0.1 / 0 of the longer notes that begin a phrase or sit on a beat), the thrown, falling release
     (甩腔) of a phrase's last note, 160 or 260 cents over its last 130 or 170 ms (northern 0.7, folk 0.2,
     national 0.1; `PJ_SINGER_ZH_FALL`). The vibrato (`PJ_SINGER_ZH_VIB=0`: the singer's own): folk none under
     0.9 s, then 0.45 of the depth from the note's middle; national none under 0.55 s, then 0.6 of the depth,
     1.1 of the rate, late; art song the classical one. The placement by the larynx's height
     (`PJ_SINGER_ZH_LARYNX` cm: folk -0.5, national -0.3, art 0); the tract's resonances are not touched. The
     tuning is unchanged. **Measured** (a soprano, 茉莉花's first four lines and 康定情歌's first phrases, the
     dry voice): the pitch with the gestures against the same without, 20 ms steps: 好 (third tone) begins 85
     cents under and is on the note in 100 ms, 美 86 under, 茉 (fourth) 66 above, 莉 51 above; a slide over the
     minor third up measures 112 cents under where the voice comes back in; the northern release falls 306
     cents over its last 160 ms; everywhere else the two tracks agree within 2 cents. The vibrato on a held 花
     and on the last note: the plain singer +-17 and +-19 cents at 6 to 6.7 Hz, folk +-2 and +-8, national +-10
     and +-13 at 7 to 7.8 Hz, art +-19 and +-21. One syllable a phrase on A3 (a mezzo): the noise before the
     voice for b / p 15 / 105 ms, d / t 0 / 95, g / k 0 / 110, z / c 45 / 100, zh / ch 0 / 85, j / q 0 / 85;
     the hiss's centroid s 5.6 to 5.7 kHz, x 4.3 kHz, sh 3.3 kHz (the three rows apart, in the order of the
     real ones); the second resonance of si's vowel 1.5 kHz against i's 1.75, the third of shi's 2.65 against
     2.95 to 3.0; ai's and ang's tails and er's r in the vowel's last tenth. A German line renders the same
     with and without the recognition. **Open:** all of it for the ear: whether b d g may be voiced (Mandarin's
     are not), the three sibilant rows' colour, the gestures' sizes and how often; tone sandhi and a character's
     reading by its word (the commonest reading only); two syllables on one note (the first is sung, logged);
     the 波音 and 颤音; dialect readings; Cantonese. Test: `mandarin_lyrics` in tools/test.py.
   - 2026-12-08, **Finnish and Estonian, and the runo song** (the owner: "singing in Finnish and Estonian, with the
     Finnish folk manners"; not yet heard; research/singing_finnic.md). Two things: the words, and three manners.
     - The words (src/lyrics_finnic.cc/.h; `PJ_SINGER_LANG=fi`, `et`; a score's xml:lang; else guessed). puhuja is
       a Finnish voice by birth, so the reader writes its phonemes directly, written syllable by written syllable,
       and the voice keeps its default settings. Finnish: a doubled vowel is one long vowel on its note; a doubled
       consonant is divided as the score divides it and held (below); ng a long ŋ, nk ŋk, n before p as m; h in
       every place (before a consonant the plain h in the vowel's mouth shape; `PJ_LYRICS_FI_H_FRIC=1`: narrowed
       to ç or x); the trilled r (`PJ_LYRICS_FI_TRILL`); the closing diphthongs on their first vowel, the opening
       ie uo yö (a word's first syllable) through a short first vowel onto the second (`LyricSyl::lead`;
       `PJ_LYRICS_FI_RISING=0`: as the others); stress on the first syllable only, small words light; the final
       gemination where the form is certain (the allative -lle, -sti adverbs of three syllables, tänne sinne
       minne, lists of imperatives and of nouns in -e; never over a written stop; `PJ_LYRICS_FI_RAJA=0`).
       Estonian: õ as [ɤ] (o's shape half-way to the neutral vowel's, `PJ_LYRICS_ET_OT_MIX` 0.5), ü, the stops'
       three lengths as written (b d g short and voiceless, `PJ_LYRICS_ET_LENIS_MS` 35; single p t k between
       voiced sounds `PJ_LYRICS_ET_FORTIS_MS` 105; pp tt kk divided and held), palatalised l n s t d before i, j
       and in a list of words (õnn, kass, palk ...; `PJ_LYRICS_ET_PALATAL` 0.4), ng as ŋ + g, a weak initial h.
     - **A long consonant was no longer than a short one.** The singer joins a syllable's closing consonant with
       an equal one that begins the next note into one long sound, but that sound had the 70 ms every closing
       consonant gets, and a single stop's closure before a note measures 95 to 115 ms: kuk-ka's k came out at
       95 ms, as ku-ka's. New: `LyricSyl::codaMs`, the closing consonants' time when the syllable asks for its
       own (one small change in JazzSinger::take; 0, every other language: as before): a long stop's first half
       170 ms (`PJ_LYRICS_FI_GEM_STOP_MS`), another long consonant's 110 (`PJ_LYRICS_FI_GEM_MS`), out of its own
       note's vowel (0.45 of it at most), so the next vowel stays on its beat. Measured (the dry voice, the
       silence before the note): Finlandia's koit-taa 188 ms and tet-tu 215 against uh-ka 110 and kar-ko 115;
       tule tänne (the final gemination's t) 145; Estonian kabi 58, kapi 135, kappi 190 ms. The Italian doubled
       consonants and Latin's ("ter-ra") still have the 70 ms: the same field would hold them; not changed here.
     - The language guess (`lyricFinnicGuess`, before the other late guesses): nine words in ten shaped as the
       language's (its letters, no cluster at a word's beginning, Finnish endings and vowel harmony) and its own
       marks. On the 1457 songs of the Lieder corpus with words: none taken for Finnish or Estonian (German 770,
       English 331, French 319 ... as before). Ten Finnish and four Estonian first lines: all but one short
       line without marks ("Sua lähde kaunis katselen": taken for German; `PJ_SINGER_LANG=fi`).
     - The manners (src/sing_finnic.cc/.h; `PJ_SINGER_FINNIC=runo`, `tango`, `lied`, `0`), said in the log
       ("(singer 0: Finnish words sung as runolaulu, 4 of its 4 lines have eight syllables, a note each, within 5
       semitones, begun on the beat: ...)"). **Runolaulu** (and Estonian regilaul): by the title (runo, Kalevala,
       Kanteletar, regilaul) or by the lines (three in four of eight syllables, a note a syllable, within a major
       sixth, begun on the beat). No vibrato at all; the weights by the line's feet (1 3 5 7; `PJ_SINGER_RUNO_RISE`
       0.55, `_FALL` 0.3, `_FIRST` 0.62) and not by the words' stress, so a broken line is sung through as the
       metre goes; the level evened (`PJ_SINGER_RUNO_EVEN` 0.3); the speech school (the folk style's larynx;
       `PJ_SINGER_RUNO_SCHOOL=0`: the score's school); none of the director's ornaments written in (the director
       read the bare tune as Baroque and put a mordent in it; `finnicOrnamentsOut` beside the Japanese rule in
       src/midifile.cc). A lead and a second singer who joins the line's end and repeats it are two parts of the
       score (a joined line end's feet are counted from the line's end). **Tango and iskelmä** (the title): no
       vibrato under 0.7 s, on longer notes from 0.45 of the note at 0.75 of the depth. **Lied and hymn**
       (everything else): the classical manner as it is, with the diction.
     - Measured (the dry voice, the pitch's standard deviation inside a note with a line taken out): Finlandia's
       long notes 17.0 cents as a hymn, 2.9 forced to the runo manner (tools/test.py finnic_singing); the tango
       line's notes of 0.5 s or more 22 cents with the default manner, 13 with the tango's. The Kalevala tune
       itself (5/4, eighths of 0.33 s) had little vibrato before either (11 cents; the director gave it "an
       ornament, long notes only"): what changes there is the diction, the mordent gone, the accents and the
       school. The broken line "ai-vo-ni a-jat-te-le-vi": the word-stressed a- on the foot's fall was 2.4 dB over
       the syllable before it with the default manner, and is 1.0 dB under it in the runo's. The feet's pulse
       itself is slight (the rises 0.2 to 0.4 dB over the falls on average, less than the vowels' own levels
       differ). Estonian õ on a
       profondo's A2 in the speech school: F1 556, F2 1158 Hz, between its o (555, 976) and its e (601, 1396).
     - Open, and for the ear: the speech school against the classical one for the runo (two listening files);
       whether the opening diphthongs' first vowel (70 ms) is too quick in a slow hymn; the h before a consonant;
       õ's colour; the feet's pulse (perhaps more). Not built: the runo's line-end lengthening beyond what the
       score writes (the 5/4 form writes it), the variation of the tune from line to line, the eastern dialects'
       sounds; the tango's portamento, dark colour and microphone voice; compound words' second stress, the
       glottal stop, sandhi between words; Estonian's second and third quantity of vowels (not in the spelling),
       palatalisation beyond the list. The director's mordent in a part sung by two singers moved the words to
       the wrong notes ("ai-" onto "jat-"'s note) before the runo rule kept ornaments out: that fault of
       ornaments under lyrics is still there for other two-part songs.
   - 2026-12-08, Southern and East African choral singing (the owner: "Zulu, Xhosa, Sotho and Swahili words, and
     the isicathamiya / mbube / makwaya choir manner with call and response"; not yet heard).
     research/singing_african_choral.md has the tradition's notes.
     - *Words* (src/lyrics_bantu.cc/.h; `LyricLang::kZulu, kXhosa, kSotho, kSwahili`; `PJ_SINGER_LANG=zu|xh|st|sw`):
       the regular spellings read into sounds, written syllable by written syllable. The Bantu open syllable: a
       consonant a hyphenation left at a syllable's end begins the next one ("u-phon-do" is sung u-pʰɔ-ndɔ,
       "kwen-kos'" kwɛ-ŋkɔs), a prenasalised stop is one onset, a consonant after the word's last vowel closes it
       (an elided vowel: "sikelel'", "Siyahamb'"; Sesotho's -ng). An apostrophe inside a text ("le-l'i-A-fri-ka")
       parts two words on one note. The weight on the last syllable but one (an elided word: on its last vowel).
       Five vowels a ɛ i ɔ u, Zulu's and Xhosa's e o closer before a syllable with i or u; Sesotho's seven by its
       prefixes (mo- bo- lo- ho-, se- le- ke- re-: the near-close ones), raising before i u, and a list of common
       words (Morena mo̝-rɛ-na, heso hɛ-so̝). ph th kh: the stop and a breath of 45 ms (`PJ_LYRICS_ASPIRATE_MS`);
       p t k plain (no ejectives); b and bh one plain b (no implosive, no breathy stop); hl ɬ and dl ɮ made here
       from sh's and zh's hiss at the ridge under l's tongue (`PJ_LYRICS_LATERAL_X` 0.86, `_LEVEL` 0.65: no change
       in src/puhuja); sh tsh j ny ty dy rh kr gr; ng ŋg, Sesotho's and Swahili's ng' ŋ; Swahili's th dh gh kh;
       Sesotho's kg tl tlh tj tjh ts tsh, li lu as di du, oa ea as wa ya, r rolled.
     - *Clicks*: the voice has none (12, row 9). Stand-ins: c a short sharp t at the teeth (closure 40 ms, burst
       x1.35, place 0.90), q the same drawn back to 0.78, x a t with a short ɬ after it; ch qh xh with the breath,
       gc gq gx on d, nc nq nx with n sounding into them (`PJ_LYRICS_CLICK_MS`, `_LEVEL`, `_DENTAL_X`, `_BACK_X`).
       True clicks stay open.
     - *A nasal with its own note* ("N-ko-si", "u-m-ntwa-na", "m-tu", "m-me"): the voice's vowels are what hold a
       pitch and a level and none is made with the mouth shut; the note is sung on the nasal and then a nasal u
       (`PJ_LYRICS_SYLLABIC_NASAL` 3; 2, the nasal consonant held, came out 22 dB under the vowels and 90 cents
       off). In tune (393.4 Hz for G4's 392.0) and at the vowels' level, but not a closed-mouth hum: open.
     - *The language*: by words of the languages alone (two, or one with a small word beside it and no other
       language's marks), ahead of the other guesses; Zulu unless Xhosa's words are there ("Nkosi sikelel'
       iAfrika" is isiXhosa). `-bantu-ipa zu|xh|st|sw|guess WORD...` prints a word's sounds or the guess;
       `PJ_LYRICS_TRACE=1` a song's.
     - *The choir's manner* (src/sing_african.cc/.h; `SingManner`, `JazzSinger::setManner`): decided for the piece
       from its sung lines together (three or more with words, most of them guessed one of the four languages)
       and said in the log, "(the choir's manner: isicathamiya, by the rules: isiZulu words, 4 sung lines, men's,
       middle velocity 55; the leader channel 1 (alone on 10 of its 31 notes ...), answered by 3 lines; the bass
       channel 4 +7.8 dB, vibrato x0.12 ...)". Men's lines only (the second line's middle at D4 or under, the
       lowest at D3 or under): isicathamiya when soft, mbube when the middle velocity is 90 or over
       (`PJ_CHOIR_MANNER_LOUD`); a mixed choir: makwaya. `PJ_CHOIR_MANNER=0|isicathamiya|mbube|makwaya`.
       All the choir's singers take the choir's language. Every line sings on the written times (no singer's own
       clock). The vibrato x0.12 / 0.25 / 0.35 (`PJ_CHOIR_MANNER_VIB`). The bass line +7.8 dB in the men's
       manners (six basses to one voice on each upper part) and +1.5 dB in makwaya (`PJ_CHOIR_MANNER_BASS_DB`).
       The level -0.35 / +0.15 / +0.08 of the director's scale (`PJ_CHOIR_MANNER_LEVEL`), isicathamiya's long
       chords swelling (0.15). A line that sings alone on a fifth of its notes or more (three at least, twice any
       other's share) is the leader: its entries 25 ms ahead (`PJ_CHOIR_MANNER_AHEAD_MS`), its own slides up
       into some notes (1.5 to 2.5 semitones over 130 to 200 ms), the group's vibrato share + 0.4, +2 dB
       (`PJ_CHOIR_MANNER_LEAD_DB`). The group's shared events (10.2) are decided once at a time of the score and
       taken by every answering line: a slide up into an entry after a shared rest (isicathamiya 0.7 of the
       entries, 2.5 semitones over 220 ms; mbube 0.4, 1.5, 150; makwaya 0.5, 0.8, 100: `PJ_CHOIR_MANNER_SLIDE`)
       and a fall off a phrase's end (isicathamiya 0.6 of the ends, 4.5 semitones over the note's last 0.4; mbube
       0.35, 3: `PJ_CHOIR_MANNER_FALL`), drawn by `Rng` on `Stream::kChoirManner`. `PJ_CHOIR_MANNER_LOG=1` prints
       them; `PJ_CHOIR_MANNER_ONLY=N` lets channel N's singer alone be heard (for measuring: `-only` takes the
       other lines, and with them the manner, out of the piece).
     - Measured (the scores of scratchpad agents/african_choral/mkscores.py; each line alone, dry, the manner off
       and on). "Shosholoza" soft, isicathamiya: the lines' levels lead / tenor 2 / baritone / bass -17.6 -19.2
       -18.9 -23.7 dB off, -18.4 -21.6 -21.5 -18.3 dB on (the bass was 4.5 dB under the inner parts, is 3.2 dB
       over them); vibrato on the long notes, median, 8.8 11.9 8.8 9.4 cents off, 5.2 4.4 1.7 2.7 on. Loud, mbube:
       -13.1 -15.0 -14.7 -19.5 dB off, -9.8 -13.5 -13.3 -10.3 on; vibrato 13.7 17.5 15.2 14.5 cents off, 9.8 5.0
       3.2 4.4 on. "Nkosi Sikelel' iAfrika", makwaya (S A T B): -19.0 -16.8 -15.6 -19.3 dB off, -18.2 -15.9 -14.7
       -16.9 on; vibrato 11.2 10.3 13.2 14.2 cents off, 4.6 4.4 5.2 6.2 on. The answering lines' vowels at the
       two answers of "Shosholoza" begin within 35 ms and 5 to 10 ms of each other, off and on alike, and within
       50 to 75 ms at the tutti entry: the lines' own clocks had moved nothing in these scores, and what is left
       is each voice's own consonant and onset, which the manner does not align. A group slide asked 2.66
       semitones over 230 ms is heard from 211 and 165 cents under, reaching the note within 100 ms of the
       vowel's beginning (the consonant hides the rest; without the manner the same entry comes from 130 cents
       above); a fall asked 3.8 semitones over 249 ms reaches -115 to -180 cents before the voice ends; the
       leader's slide into "sho" from 97 cents under. Makwaya's 0.8-semitone scoop is not told from the voice's
       own 50-cent scoop in the track.
     - Tests: `african_choral` in tools/test.py (42 words' sounds in the four languages, the guess and the other
       languages left theirs, the three manners recognised, the leader found, `PJ_CHOIR_MANNER=0`, a German part
       song without a manner).
     - Open: true clicks, ejectives, implosives, breathy stops and the hummed nasal (the voice); ɬ ɮ are hisses
       under l's tongue, not yet compared with a recording; Sesotho's vowel heights outside the prefixes and the
       word list; tone; penultimate lengthening in free rhythm; the leader's brighter colour and the choir's
       open-throated tone (the tract and source are the voice coach's: only the level and vibrato are set here);
       the many basses are a gain on one bass, not six singers; the answering voices' onsets are not aligned
       beyond the written times; the leader's freedom is slides and vibrato only (no improvised entries or
       ornaments); the amounts are first values from descriptions, not from recordings; the test scores'
       melodies are from memory and their harmonies self-made.
   - 2026-12-08, **Russian and Church Slavonic, with the Orthodox choir's and the romance's manners** (not yet
     heard; research/singing_russian.md). **Words** (src/lyrics_russian.cc/.h): Cyrillic lyrics are read at all
     (before, a Cyrillic part was scatted: `PJ_LYRICS_CYRILLIC=0` gives that back), and the transliterations
     scores print (zh kh ts ch sh shch ya yu yo y ', č š ž j c ʹ) are turned to Cyrillic first: the transliterated
     Tchaikovsky phrase comes out bit-identical to the Cyrillic one. Russian (`ru`): soft consonants (the
     tongue's body in j's shape, `PJ_LYRICS_RU_SOFT` 0.7, and a 45 ms j into a o u,
     `PJ_LYRICS_RU_SOFT_GLIDE_MS`: the shape alone was not heard on stops and nasals), the dark л, ы, ж ш ц hard,
     щ a long ʃ under i's tongue, ц as t and s, the final consonants unvoiced and runs assimilated, -ого -его
     with v, Бог with x, что конечно with ʃ, the silent letters, the sung reduction (о as a before the stress, ʌ
     elsewhere; е я as ɪ; `PJ_LYRICS_RU_REDUCE=0` as written, 2 the spoken ə). Stress: a mark in the text, ё, a
     list of about 500 word forms, one syllable, then the music (a syllable on a heavier beat or a longer note,
     `PJ_LYRICS_RU_STRESS_MUSIC=0` off), then endings; `PJ_LYRICS_TRACE=1` prints the sounds and what decided
     each word's stress. Church Slavonic (`cu`): no reduction, е never ё, -аго as written, г a stop (the choral
     norm; `PJ_LYRICS_CU_G=gh` the clerical fricative), Бог with x. Cyrillic letters make a text Russian; two
     liturgical words (or one and a title or composer that says a liturgy) make it Church Slavonic; a
     transliteration is found by the same words and letter groups against the other languages' scores
     (`PJ_SINGER_LANG=ru|cu` forces). **Manners** (src/sing_russian.cc/.h, `PJ_SINGER_RUSSIAN=choral|romance|off`):
     the choir's for Church Slavonic or for Russian words in three or more sung parts: vibrato x 0.35
     (`PJ_RU_CHOIR_VIB`; basses 0.5, the profondo 0.3), the larynx 0.4 cm lower (0.6 the profondo), a swell on
     every note of 1.5 s or more (`PJ_RU_SWELL` 0.3, about 2 dB), no director's ornaments on a chant, and a part
     named basso profondo or oktavist, or a bass part under D2, sung by the profondo voice; the romance's for a
     soloist: the default manner, the larynx 0.3 cm lower. Each singer's line on stderr: "(singer 0, soprano:
     the Russian Orthodox choir's manner (Church Slavonic words): ...)". No change in src/puhuja.
     - Measured (the test hymn, one part alone, dry): the soprano's vibrato at 4.5-7 Hz 11.0 -> 3.6 c either
       way, the profondo's 13.9 -> 5.4 c and its spectrum's centre 759 -> 716 Hz, its A1 at 55.0 Hz and B flat 1
       at 58.2 Hz; the romance baritone's centre 879 -> 853 Hz, vibrato unchanged; ня тя дя пя begin 8-9 dB more
       palatal than на та да (the share over 1.5 kHz) at the same vowel level. A German, a French and an English
       phrase render bit-identically with and without the hooks. Tests: tools/test.py russian_lyrics.
     - Open: whether the 45 ms j reads as softness or as "ny" (the ear); щ is longer and palatal but its noise
       no brighter than ш's; ж ш without the retroflex colour; the velars' softness is the tongue's body only;
       stress of words outside the list rests on the music and a few endings and can be wrong; the choir's late,
       short consonants, the text's own rhythm in an unmetred chant, staggered breathing and the boys' sound are
       not built; G1 and below are under the profondo's range; the amounts are first values from descriptions,
       not from recordings; a score's xml:lang is not read for these two (the code by `PJ_SINGER_LANG`); the
       test hymn's harmony is self-made, the Tchaikovsky, "Вечерний звон" and "Калинка" lines are outlines from
       memory.
   - 2026-12-08, **North India: khayal, with the bhajan as the simpler case** (not yet heard;
     research/singing_hindustani.md).
     - *Words* (src/lyrics_hindi.cc, .h; `LyricLang::kHindi`, `PJ_SINGER_LANG=hi`): Hindi and Braj from Devanagari,
       IAST and the songbooks' loose romanisation (a word list of about 110 song words gives the long vowels the
       loose spelling does not show), the sargam syllables, aakaar and the tarana's syllables. The inherent a is
       dropped at a word's end and in the middle (VCəCV) but sung where it is the note's only vowel. The four-way
       stops: aspirates are the stop with a short breath after it (`PJ_LYRICS_HI_ASP_MS` 55), also on the voiced
       ones (the breathy voice itself is not modelled); dentals a little forward (`PJ_LYRICS_HI_DENTAL_X`),
       retroflexes back with an r-like shape mixed in (`PJ_LYRICS_HI_RETRO_X`, `PJ_LYRICS_HI_RETRO_MIX`): an
       approximation, there is no curled tongue in the tract. Nasal vowels (`PJ_LYRICS_HI_NASAL`), anusvara before a
       stop its own nasal, r a tap, v as ʋ, ṣ sung as ś. Guessed by the script, by IAST's marks (a macron vowel with
       two of its marks; ṣ, ṅ or ś alone decide nothing, and words with Yoruba's or Vietnamese's letters are never
       taken), by sargam, or by the songs' words. `PJ_LYRICS_TRACE=1` prints the reading.
     - *Tuning* (src/sing_hindustani.cc `readRaga`, its table `kRagas`): the raga from the title or part names, or
       `PJ_SINGER_RAGA=name[:tonic]` (`off`: nothing of this; `plain`: the manner without the tuning), else guessed
       from the scale when there is a drone and exactly one of the table's ragas fits; Sa from the drone part (a
       part on one or two pitch classes; the most struck), else by the scale. The raga's just places against Sa go
       into the piece's key tuning, so the drone and the singer agree: Yaman, Bhairav, Bhairavi, Kafi, Bhimpalasi,
       Darbari (ga 32/27, dha 128/81 and the andolan under them), Todi, Malkauns, Bilawal, Khamaj, Asavari, Bhupali.
       `PJ_SINGER_RAGA_TUNING=0` leaves the tuning. The log: "(the singer's raga: Darbari (named), Sa on D (the
       drone's (channel 2)); its notes against equal temperament: ...)".
     - *Gestures* (`hindustaniPlan`, one plan a singer, `Stream::kSingerHindustani`): no vibrato; meend (the
       glide into a note, longer in vilambit and downward, the raga's own glides always, some through a note
       touched on the way), kan (a short grace from the raga's neighbour), andolan (the slow swing under a long
       note of the raga's own, begun from the note above, whole swings fitted to the note), gamak (in an aakaar
       taan each note thrown up from below; a sargam taan mostly plain), khatka and murki on some middle-length
       notes, a shake on a few held ones. A note on the sam of a tala of six beats or more is reached exactly at
       its written time, without a grace. The pitch through a run of joined notes is the plan's own curve (the
       voice holds one asked pitch through the run: its own slur took 0.5 to 1 s). Knobs `PJ_SINGER_MEEND`, `_KAN`,
       `_ANDOLAN`, `_GAMAK`, `_MURKI` (amounts), `PJ_SINGER_KAN_MS`, `PJ_SINGER_GAMAK_C`, `PJ_SINGER_HIND_JOIN_MS`,
       `PJ_SINGER_HIND_LAG_MS`, `PJ_SINGER_HINDUSTANI`=0|khayal|bhajan, `PJ_SINGER_HIND_LOG=1` (each note's
       gesture). A bhajan (by its title or words) takes the plain manner: fewer and smaller gestures. The log:
       "(the singer: khayal, vilambit: 15 meend, 4 kan, ... ; no vibrato)". The director's Western ornaments, the
       jazz singer's lean against the beat and the Arabic manner stay out of a raga piece.
     - *Measured* (self-made scores, the singer's dry voice, an autocorrelation tracker): Yaman over a drone on C,
       mezzo: Sa +1, Re 206 (204), Ga 387.5 (386), Ma# 593 (590), Pa 701.7 (702), Dha 909 (906), Ni 1089 (1088)
       cents, held notes moving 4 c (median) where the same score with `PJ_SINGER_RAGA=off` moves 19 c with a 6 Hz
       vibrato and stands at Ma# 602, Dha 892. Darbari, baritone on D: Re 203, ga 293.4, Ma 498, Pa 704, ni 996;
       the andolan on the 4.7 s komal ga 1.40 Hz, 254 to 295 c over Sa (its top 1 c from 32/27, its mean 276),
       on the upper komal dha 1.58 Hz, 748 to 794 c (792). Meend: Re to Sa (-204 c) 10 to 90 % in 0.29 s, ended
       20 ms before the note; Pa to Re through Ga 0.55 s, resting on Ga (384 c) about 0.2 s. A gamak taan in aakaar
       at 5.95 notes a second: each note rises about 210 c (median) from the dip before it, its top 8 c under its
       place (median; -19 .. +5).
     - *Open*: the breathy-voiced stops and the retroflex tongue; a tabla's theka and a clock free between sams
       (the notes keep their written times); the table's shruti choices (Yaman's Dha 27/16, Bhairavi's and Todi's
       komal notes) want the owner's ear; a raga piece takes the small hall with the maqam pieces (the key tuning
       is the sign); the low baritone's long komal dha starts about 100 c flat for 0.4 s (the voice's own start
       down there); the drone is the sitar patch, not a tanpura's jawari; test group `hindustani` in tools/test.py.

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

### Velocity as a line, large steps as colour (2026-12-13, heard: "the after are better")

The owner, after the deliveries: "singing could be still more about continuous lines of velocity and a huge midi key
velocity difference or otherwise could be more of a color change than a similar velocity change like with a piano or
vibraphone". Found and built:

- The sung part (voice-lead) was lined by the director's volume lines (src/midifile.cc, di.cont): its keys flattened to
  their accents (the Fauré's 73..116 sung as 79..86; a written crescendo 50..105 sung all at 45), and the line, given
  as a breath the singer does not take and a gain its pre-rendered voice does not pass, lost. The singer now draws its
  own line from the written velocities (PJ_LINE_SINGER=1: lined as before).
- The marks as a line (PJ_SINGER_DYN_LINE, 1): the middles of the notes' marks joined, straight from one note's middle
  to the next within the phrase; a note's own difference to that line is an accent: level PJ_SINGER_DYN_ACCENT 0.15
  (was 0.35), colour PJ_SINGER_ACCENT_COLOUR 0.6 dB of the shelf a dB, on top of the breath (paid for with less breath
  the shelf measured darker). A 110 among 50s: +0.5 dB, +1.9 dB brighter (was +3.4 dB, no brighter).
- Large steps: past PJ_SINGER_DYN_KNEE 6 dB from the piece's middle the level takes PJ_SINGER_DYN_OVER 0.5 of the rest,
  the shelf PJ_SINGER_DYN_OVER_COLOUR 0.6 dB a dB of what is left out: 40 -> 100 rises 10 dB (was 12.7), as bright.

### The loudness within notes, reviewed (2026-12-14)

The owner: "singing perhaps, when trying to make lines of loudness, is interpolating the loudness within notes wrongly,
ending in loudness ramping up wildly and then the next note is off from the line". Measured on test phrases (a mezzo's
"la" line with a crescendo from p to f through a held G4; the level meant, PJ_SINGER_DYN_TRACE=2, against the level
sounded every 0.1 s; what is sent to the voice, PJ_SINGER_EXPR_TRACE=1). Found and built:

- A long vowel's edges (src/puhuja, setSungVowelEdges; PJ_SINGER_VOWEL_EDGE_MS 200): the voice opened into a vowel
  and leaned toward the next consonant over shares of the vowel's length: a 2.4 s vowel 0.6 s opening, its last 0.8 s
  6 dB down. Now the edges of a 200 ms vowel, in ms.
- The score's wedges (src/musicxml.cc): the note at a wedge's target mark had the step twice (p < f: 127 for 96); an
  unmarked < > pair went +12, -12, back (80 80 86 92 74 68; now 80 80 86 92 86 80).
- A written hairpin on the marks' line (PJ_SINGER_DYN_ANCHORS): two points, the note's beginning and end, instead of
  its step added on top of the line from middle to middle (the level meant rose 16 dB, the next note 11 dB lower).
- A long note's own development (PJ_SINGER_DEVELOP_LINE): its level is a part of the line's L where the style opens
  the inflection layer (not in the Lied), from the line where the note is joined; its colour goes with the level the
  line means through the note (drawn alone it closed the mouth through a written crescendo).
- The registers' squeeze by the level (src/sing_registers.cc, PJ_REG_SQ_LOSS): the breath was eased for a gain the
  squeeze no longer has (measured again: it takes 6 dB at D3, 3.5 at A3, 1.8 from E4 up at a squeeze of 0.5), and a
  forte sang softer than a piano. The breath is now raised for the loss. A p to f step, the hearing off, before ->
  now (with no mix): the baritone's D3 -3.0 -> +9.7 (10.1), A3 -2.8 -> +6.1 (8.4), E4 +6.8 (8.8); the mezzo's A3
  +10.2 (9.9), G4 +1.5 -> +8.0 (9.0). The held crescendo, 7.7 dB asked: before level to its last tenth, then 4 dB
  down into the next note; now +7.8 dB through the note, the next note within 1 dB of its end.
- Left: the loss is three figures by the pitch, not a practised table (the dynamics practised with the mix on would
  hold it by the key); the baritone's A3 and E4 are 2 dB short; the pitch under the raised breath not measured.
- The dynamics practised in the registers' mix (PJ_SINGER_DYN_MIX=1 with -singer-dynamics; off): each key at a mezzo
  forte's squeeze, and the same breath at five other squeezes, for the breath to pay the squeeze's part as practised
  instead of by the three figures (src/sing_registers.h SqueezeLoss; the table's new fields mixed, mix, squeeze).
  Tried on the baritone and the mezzo and not taken up, the rows stay as they were: the 8.7 dB step sang, before ->
  with these rows, the baritone's D3 +9.7 -> +8.1, A3 +6.1 -> +5.3, E4 +6.8 -> +10.9, the mezzo's A3 +10.7 -> +7.3, G4
  +8.6 -> +8.4; the pitch within 5 c. Found: a sung note's level goes with the breath by another slope than the
  practice's plain held note's (the baritone's A3 1.5 dB a dB for 1.9; with no squeeze at all his step is 6.7), which is
  what is left to find; and 37 of the baritone's 150 squeezed notes begun from silence did not sound (the mezzo's 1 of
  125), where the same squeeze inside a phrase sings.
  A part of the practised correction (PJ_REG_SQ_LOSS 1 / 0.75 / 0.5 with those rows) is no better: the baritone's D3
  +8.1 / +6.5 / +5.3, A3 +5.3 / +4.6 / +3.7, E4 +10.9 / +9.9 / +9.0, the mezzo's A3 +7.3 / +7.3 / +7.6, G4 +8.4 / +8.2 /
  +8.0; the mean miss 1.6 / 1.9 / 2.1 dB. The low baritone needs all of it, his E4 about half.

### Gute Nacht's "ich" and "wieder" jumping out (2026-12-14)

The owner: "still the I and wIeder are bouncing off the scale in winterreise / gute nacht (at around 25 seconds)".
Measured on the voice alone, dry: three bursts of 60 ms, every band from 60 Hz to 12 kHz up together, at 22.33,
25.00 and 25.66 s, 6.5, 12.3 and 13.8 dB over the note they end: the end of "zo-", of "zieh" and of "wie-"'s
first note, each followed by a short note on F3. Two things:

- The hearing of the level on phrases of one and two notes as well (PJ_SINGER_HEAR_SHORT, 1; 0: from three notes up, as
  before 2026-12-24): they were left as the voice gave them. Eight voices, six such phrases each among longer ones, the
  level against the meant one: rms 4.9 -> 2.2 dB, worst 9.8 -> 3.9 (part of it PJ_SINGER_RISE_DB's rise with the key). The
  tenor's dynamics practised again did not cure it (his rows were up to 7 dB from the voice, the hearing takes that up), so
  his rows stay. The coloratura has no dynamics rows, so no hearing of the level: 2.0 dB off an even line, the soprano 3.1.
  The owner on the tenor's pair (tenor-short-phrases-after): "ok".
- The hearing of the level (PJ_SINGER_HEAR_LEVEL) moves a note's gain from 50 ms before its vowel, in the consonant
  that leads it in. A vowel joined to the vowel before it has none, and the move fell on the old vowel's end ("zieh"
  -4.3 dB, "ich" +3.5; "wie-" -3.0, its second note +4.6). Such a vowel's gain now moves from its beginning
  (PJ_SINGER_HEAR_JOIN_MS, 0; 50: as before): the bursts 0.6, 4.6 and 6.6 dB. With the hearing off they are 0.6, 4.6
  and 7.4: what is left is in the voice at the step from A3 down to F3, not looked into yet.
- Why the two notes' gains are 8 dB apart: the baritone's practised dynamics have "ah" 12 dB louder on F3 than on A3
  (-12.98 against -25.10 dB at the usual breath), and the voice as it is today has 5 (-25.2 against -30.5, practised
  this morning in the mix). The F3 notes are sung on a third of the A3 notes' breath and come 8 to 10 dB soft. The
  table is from before the voice's changes of 2026-12-13/14 and has to be practised again; with this morning's
  baritone rows the hearing gives "zieh", "ich", "wie-" and its second note -1.3, -0.8, +0.7 and -0.3 dB.
- Heard, the passage with the piano in the hall, before / the gain's move / the move and this morning's baritone rows:
  the owner, "you got it right, now it works !!! B2 is best (newrows)". Taken up: the baritone's and the mezzo's rows
  practised in the mix are the table's (the mezzo's by measurement only), the practice is in the mix by default
  (PJ_SINGER_DYN_MIX 1), and the other six voices are being practised so.
- The other six voices practised in the mix the same day (tenor, soprano, bass, contralto, countertenor, profondo; 90
  minutes on one core) and joined. Two faults the first two voices' rows already had, found on singing each voice
  and mended:
  - Keys not sung in the practice. A held note begun from silence did not set the folds going at the usual breath
    on the soprano's C#5 and D5 and the countertenor's E3 to F#3; one outlying pitch at the usual breath (the
    baritone's and the bass's F2, the profondo's E2 and A2) put a whole row's pitches 15 to 25 c off. Either way the
    key's soft limit (PJ_SINGER_DYN_FLOOR_C) came at the top of the ladder: the baritone's F2 sung at a breath of 2.2
    whatever was asked (piano -15.0, forte -16.8 dB), the soprano's D5 at 3.0. tools/singerdynfix.py, run after a
    practice: a row's pitches against the median of its sounding steps, a row with no sound at the usual breath
    drawn between its neighbours. The baritone's F2 now +8.4 dB from piano to forte, the soprano's D5 +8.3.
  - The soft limit was looked for from the ladder's top down, so a key whose pitch moves only at the loudest steps
    (the countertenor's D#5) had it at the top too; now from the usual breath down (PJ_SINGER_DYN_FLOOR_TOP=1: as
    before). The countertenor's G4 from piano to forte +3.7 -> +6.3 dB.
  - The 8.7 dB step with the new rows: tenor A3 +6.5, bass D3 +7.4, soprano G4 +9.1, contralto A3 +8.6,
    countertenor G4 +6.3, profondo D3 +5.2 (the rows before: +7.8, +11.1, +10.8, +11.9, +9.5, +11.6), the pitch
    within 9 c; the baritone, the mezzo and Gute Nacht's passage as they were.
  - Left: the countertenor's F3 does not sound in a phrase either, with these rows or the ones before (-88 dB): the
    voice itself, low in his thin mechanism.
