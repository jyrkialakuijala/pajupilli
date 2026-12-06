# Singing as a differential equation

The owner, 2026-12-06: "I'd like to 'solve' singing/phrasing as a differential equation of about 25 dimensional
feature space, with a lot of focus on emphasis, continuity, hair-pins, vibrato, ornamentation, consistency, balanced
end consonants, breathing -- this should relate to the director's interpretation of the musical focus in the piece".

Early design notes, parked: the owner's process (2026-12-06, SingerRequirements.md) puts the requirements first (round 1,
then round 2 by a team of experts on a better model), then the design, then the architecture and the implementation.
These notes go into the design phase as one input. A design, not built yet. It goes with `PracticingSinging.md` (what each control does to the sound, and how it is
practised) and `Microtiming.md` (the band's timing, also a coupled equation).

## 1. Why an equation

Today the singer (src/jazzsinger.cc `sing`) builds each note's expression from pieces, decided note by note:
- the director's level as a ramp;
- a swell bump;
- a weight that eases over 0.3 s;
- the breath pressed 60 ms before a weighted syllable;
- the vibrato growing over 0.2 s after its delay;
- a long note's development (up, down, swell, dip);
- the practised arrival's overshoot.

Each is a good rule. Together they have no memory and no inertia:
- **A note forgets the last one.** It begins where its own rule says, not where the voice was.
- **The same musical situation can come out differently**, depending on which rules happen to fire.
- **Nothing keeps account of the breath, the effort or the vibrato over a phrase.**

An equation gives three things.
- **Continuity.** Every control is a state that moves at a finite speed with its own inertia, from where it was.
  Nothing jumps unless it is meant to: a consonant, an accent's attack.
- **Consistency.** The same inputs give the same trajectory. Similar phrases come out similar, because the state
  carries the singer's manner from one phrase to the next.
- **One place for the interactions.** Loudness brightens the tone. Pressure pulls the pitch and the larynx. Low air
  raises the cost of pressure. An accent spends breath. Ornaments and vibrato share the voice. Each is a coupling
  term, measured or set once, instead of a rule repeated in several pieces of code.

## 2. The state: 25 dimensions

The physical part of x (rows 1-13) is what puhuja receives, the musical part (rows 14-25) is the singer's intention.

| # | name | meaning | unit, range | moves in | puhuja / now |
|---|---|---|---|---|---|
| 1 | V | air left in the lungs (above the residual) | litres, 0 .. 1 of the vital capacity | integrates the flow | breathplan.h (the trumpet's), not the singer's |
| 2 | P | subglottal pressure (effort) | x the voice's mf pressure | 40-80 ms | `Expr::press` |
| 3 | S | support (appoggio): how steadily P is held against V | 0 .. 1 | 0.3-1 s | none |
| 4 | Q | adduction: the folds' closure at rest | x the voice's | 20-40 ms | `Expr::adduct` |
| 5 | M | vibrating mass (the thyroarytenoid: thick for chest and ff, thin for pp and head voice) | 0 .. 1 | 80-150 ms | `setFoldMass` by pitch only: **new** |
| 6 | G | posterior glottal gap (breath in the tone) | cm^2 | 50-100 ms | `Voice::glottalGap`, fixed: **new** |
| 7 | H | larynx height | cm from the voice's own | 150-300 ms | `setLarynx`, `lineRaise` per token: **new** |
| 8 | E | epilaryngeal narrowing (the singer's formant, twang) | 0 .. 1 | 100-200 ms | none: **new** |
| 9 | O | jaw and mouth opening (F1) | 0 .. 1 | 60-100 ms | `Expr::open` |
| 10 | R | tall and round (lips forward, pharynx wide) | 0 .. 1 | 60-100 ms | `Expr::tall` |
| 11 | N | the vowel's clarity (0 pure .. 1 neutral) | 0 .. 0.6 | 40-80 ms | `Expr::neutral` |
| 12 | p, p' | the pitch's offset from the note, and its speed | cents, cents/s | second order, 30-60 ms | `Expr::cents` |
| 13 | A, phi | the vibrato's extent and its phase | cents, rad | A 0.2-0.5 s; phi by the rate | `Expr::vibCents`, `vibHz` |
| 14 | L, L' | the perceived dynamic (the line) and its speed: the hairpins | 0 pp .. 1 ff | second order, phrase-scale | the director's level, per note |
| 15 | T | the phrase's tension toward its focus (rises to the goal, released after it) | 0 .. 1 | 0.5-2 s | none: the swell and the development stand for it |
| 16 | W | emphasis energy (a stressed syllable's or an accent's push, decaying) | 0 .. 1 | jumps up, decays 0.15-0.3 s | the weight and the 60 ms push |
| 17 | K | consonant energy (how strongly the next consonants are articulated) | 0 .. 1 | 0.1-0.2 s | per-phoneme levels in puhuja |
| 18 | Z | ornament activity (a trill's or a turn's share of the voice) | 0 .. 1 | 50-100 ms | the turn and the trill in `sing` |
| 19 | B | the breath's urge (the need of air, felt) | 0 .. 1 | integrates as V falls | none: breaths at the director's phrase ends |
| 20 | D | the timing lean (ahead or behind the beat) and its speed | ms, ms/s | second order, 1-2 s | the singer's own lead; Microtiming.md |

Rows 12, 13, 14 and 20 are pairs. That makes 25 numbers: 11 single ones (rows 1-11), 4 pairs (8), and 6 more single
ones (rows 15-19 and the lean's partner). The exact set will move as the practice measures what matters. The rule is
that every expressive or physical quantity the singer uses is one of them, with one equation.

## 3. The inputs: the director's interpretation

The director (src/director.cc) already reads the piece and gives each note a cue (`kCue*`). The equation takes those
as targets. Where the director cannot give the focus yet, the equation needs more from it:

- **Already there:**
  - **the level line:** `Direction::level`, a channel's volume line, continuous through the phrase;
  - **the level at a note's start and end and its swell:** `kCueLevel`, `kCueLevelEnd`, `kCueSwell`, `kCueSwellPeak`;
  - **the accent:** `kCueAccent`, from -1 (passing) to +1 (a climax, a syncopation);
  - **the phrase's start, end and climax:** `kCuePhraseStart`, `kCuePhraseEnd`, `kCueClimax`;
  - **the melody's part:** `kCueMelody`;
  - **the legato:** `kCueLegato`;
  - **the vibrato asked** (`kCueVibDepth`, `kCueVibDelay`, `kCueVibRate`), placed by the exposure;
  - **what sounds above:** shimmer, metal;
  - **a colour asked for a repetition:** `kCueColour`;
  - **the ramp into a note:** `kCueOwnRamp`;
  - **the size the note may grow to:** `kCueOwnSize`;
  - **the band's busyness:** `kCueOwnBusy`;
  - **the tempo map and the style.**
- **From the words** (src/lyrics.cc): the stressed syllable, the light word, the coda's consonants, the language.
- **To add: the focus F_part(t), one curve per part** (the owner, 2026-12-06: "focus one curve by part"). Where
  this part's music points, from 0 to 1. It peaks at the part's goal (its climax, its most important word), and the
  dissonances the director leans on and the resolutions it eases add to it (the director finds them already). It is
  also the part's share of the attention: high where the part is the foreground, low where it accompanies (the volume
  lines' "foreground handed on"). T (row 15) is driven by F_part; L, A and W follow T. Built by the director for every
  part, not only the singer's.
- **To add: the breath points** where the music allows a breath (a rest, a phrase end, a comma in the text), with how
  long each is. The singer chooses among them by B (row 19).
- **The breath at a final plosive** (the owner, 2026-12-06: "singer can breath in at end consonants such as t k p d
  by breathing out all the air that was in the lungs using the consonant as an exhale system and then drop the belly
  with an open mouth to get a fast filling of the lungs"). A word ending in t, k, p or d (in German also a devoiced b,
  d, g: p, t, k) is a breath point even with no rest after it. The consonant's release carries the air out:
  - **The release is the exhale.** It is longer and breathier than an ordinary coda's, and V falls to the residual
    over it: the stale air goes, with no extra time taken.
  - **The fill is fast and open.** The belly drops with the mouth open, so the fill is passive and quick: V back up in
    about 0.15-0.3 s [A: to be measured]. It is a low open-mouth inhalation, softer than a full breath's at a phrase
    end.
  - **The time comes from the note.** The vowel before the plosive gives up that much of its length (as a coda's time
    does now), and the next word starts on time.

  Taking such a breath is cheap, so a long line with a final plosive inside it never needs to break where the
  music does not.

## 4. The equation

Each row is driven toward a target that the inputs set, with its own stiffness, and pulled by the others:

    dx/dt = K (x*(u(t + lead), x) - x) + C(x) + j(t) + s(t)

- **x\* is the target.** Examples: P\* from L and the pitch (the pressure for that level at that pitch: the table from
  PracticingSinging.md's practice); O\* from the vowel, the pitch and L (F1 on a harmonic); A\* from the cue's depth,
  L and T.
- **u(t + lead): the singer prepares.** The targets are read ahead by each row's preparation time, because the inputs
  are known in advance. The owner's notes: a missed high note starts "two beats earlier", and the vowel of an upper note
  is shaped on the lower one. The jaw and the larynx read further ahead than the folds.
- **K holds each row's stiffness:** the time constants in the table.
- **The second-order rows** (L, p, D) are critically damped or a little under:

      x'' + 2 zeta w0 x' + w0^2 (x - x*) = f

  A hairpin is then a smooth S, never a ramp with corners. Under-damping in p gives a sung arrival's small overshoot
  (now the practised "aimed past the note").
- **C(x) holds the couplings,** each a line, measured or set by ear once:
  - **P raises the pitch** (dp ~ +c P): the pitch control (`setPitchControl`) answers. The singer at pp sags if S is
    low, at ff it rises.
  - **P and Q set the level and the brightness;** M and E add the brightness. The loudness heard is a function of
    P, Q, M, O and E, not of P alone (PracticingSinging.md 2).
  - **V low:** P costs more support (S falls), B rises. Under S the larynx H climbs with P.
  - **A grows with L and T** and shrinks with Z (an ornament takes the vibrato's place) and with W's first moment (a
    straight attack).
  - **K follows L,** so the end consonants stay in proportion to the vowels. A consonant's burst is never louder than
    the vowel around it (the owner's notes: "if t, s, or p sounds noticeably louder than the surrounding vowels, reduce
    ... by half").
  - **D leans with T:** ahead into a goal, behind after it (Microtiming.md's lean).
- **j(t): the events, as jumps.**
  - **A note onset adds to W,** by the accent, the syllable's stress and the beat; light words and melisma notes add
    little.
  - **A consonant uses K.**
  - **A breath** resets V up over its time, its sound planned (Breathing.md).
  - **A slur keeps the state:** no jump. A detached note lets P and Q fall between the notes.
- **s(t): the singer's own variation.** Small noise (Ornstein-Uhlenbeck) on P, p, A and D, each from its own stream
  (`streamSeed(Stream::kSinging..., singer)` with entries in src/streams.h; src/rng.h). Small enough that the
  consistency holds, large enough that two verses are not identical copies.

## 5. What each of the owner's words becomes

- **Emphasis:** W, from the words' stress, the director's accent and the beat. Its effect is through the couplings:
  P and Q up, K up, A down for a moment. So an emphasis is the whole voice leaning, not a louder note.
- **Continuity:** every row has inertia. A hairpin is L's second-order motion, and nothing restarts at a note
  boundary. A breath is the only break, and it is planned.
- **Hairpins:** L's target is the director's line. The hairpin's shape is L's dynamics: a slow start and a settled
  arrival, the speed limited by w0, and a long hairpin's arrival prepared by the lead.
- **Vibrato:** A and phi. A's target comes from the cue (the placement already approved), L, T and Z. phi is integrated
  at the rate, so it never jumps, which also keeps the duet meeting's phase work (VibWheel) usable. The straight start
  of 2026-12-06 is A* = 0 until the planned moment, then A's own rise (the bloom).
- **Ornamentation:** Z. A trill, a turn or a mordent is a pitch figure added to p's target while Z is up. Z takes
  from A and from O's freedom (the vowel steadier under an ornament). The director plans ornaments already
  (planOrnaments).
- **Consistency:** deterministic dynamics with state carried between phrases. Small seeded noise only, so the same
  piece gives the same reading every time.
- **Balanced end consonants:** K, tied to L. The coda's timing is set by the cut-off: the vowel holds the whole note,
  and the consonant falls on the next beat or the rest. Its strength is the onset's in proportion, voiced codas keeping
  their voicing.
- **Breathing:** V, S and B. V falls with the flow, which P, Q, G and the level set. B rises as V falls and as the
  phrase's end nears. At the breath points the singer takes the breath whose cost (B, the music's wish not to break)
  is least. A breath comes in three kinds:
  - **full,** at a phrase end or a rest;
  - **the plosive breath** (section 3): at a final t, k, p or d, the air blown out through the release, then a fast
    open-mouth fill with the belly dropped;
  - **a catch breath** after another consonant, short and partial.

  The plosive breath costs the music almost nothing: no break, the vowel a little shorter, the consonant a little
  breathier. So a singer takes it often in a long line. Sinatra's long lines are a singer with a large V, a low wish
  to break, and such breaths.
- **The director's focus:** F drives T, and T leads L, A, W, D and E to the phrase's goal. The director decides where
  the focus is; the equation decides how the voice arrives there.

## 6. Running it

- **The control rate.** Integrated at 5 ms (the singer's steps are 20 ms now), with an exponential integrator per
  row and the couplings explicit (stable at these time constants). For the 25 numbers and a 6-minute song that is
  72 000 steps, so it costs nothing next to the voice.
- **Planned, not live.** The whole part is integrated before it is sung, as the singer plans now. The breath choice
  looks ahead: a breath is planned so that V never runs out before the next point it allows. That is a small
  search over the breath points, as src/breathplan.h does for the trumpet.
- **The output.** puhuja's `Expr` per step takes P, Q, O, R, N, p, A, phi, and the new M, G, H and E (puhuja:
  `Expr` gains four fields, with an entry in src/puhuja/CHANGES.md). The syllable timing takes D.
- **The old path is not kept.** The owner, 2026-12-06: "old singer is available from github version control". The
  equation replaces the piecewise envelopes outright; a before/after renders the commit before.

## 7. Building it in steps

1. **The musical rows on the current controls.** L, T, W, A and phi, the breath V, B and S, and D, driving `Expr`'s
   press, adduct, open, cents and vibrato. The singer's piecewise envelopes go. The director gives F_part (row 15's input);
   first from what it has (the climax, the phrase ends, the leaned dissonances), then refined. Heard against the old
   path on Gute Nacht, Après un rêve and a jazz standard.
2. **The dynamics' physics.** M, G, H and E added to puhuja, and the practice of PracticingSinging.md 4 giving the
   targets P*, Q*, M*, O*, E* for every voice, pitch and mark. This is where pp and ff come apart.
3. **The consonants (K) and the ornaments (Z).**
4. **The parameters measured:**
   - the time constants;
   - the couplings' gains;
   - the noise's size;
   - the leads (how far each row reads ahead).

   Set from recordings where a measure exists (the pitch's arrival, the vibrato's onset, the breath's length), by the
   owner's ear elsewhere.
5. **The same equation for the other melody players.** The winds have the breath; the strings have the bow instead
   of V. The director's F serves all of them.

## 8. Open questions for the owner

1. Answered 2026-12-06: the focus is one curve per part (section 3).
2. Answered 2026-12-06 with a technique: a singer breathes inside a phrase at a final t, k, p or d, exhaling through
   the consonant and filling fast with the belly dropped and the mouth open (sections 3 and 5). A break where no
   consonant offers this is still open.
3. Answered 2026-12-06: no; the old singer is in the history (section 6).
