# Director: one musical reading of a piece for every part of `-play`

Status (2026-11-18): a first version is built (`src/director.{h,cc}`, glue in `src/midifile.cc`,
`-director on|off|auto`). The rest of this file is still the plan; "Built so far" below says what
of it exists and what does not.

The mutes' other answer, the pianist's soft pedal: `research/una_corda.md` 5.
Who leans ahead or behind, and why (energy, anticipation, response between the players): `Microtiming.md`.

## Built so far

- **Detection** (quantized share, flat velocities, few tempo events; per-channel "ridden" by CC 11,
  1, 2 or pressure) and the printed summary.
- **Style** from the rhythm only (motor rhythm → Baroque, long melodic notes → Romantic, else
  Classical). No harmony analysis, no cadence strengths, no ritornello detection.
- **Phrases** from general rests and the melody's long notes, split at eight bars. Melody = the
  channel with the highest mean pitch, bass = the lowest. One meter (the first time signature).
- **Dynamics:** terraces by texture and echo (Baroque) or hairpins to each phrase's climax;
  melody slightly over the others; swells on long notes. Sent as a level curve per channel,
  applied each block through `Performer::setBreath`; for velocity-only instruments folded into the
  key velocity.
- **Accents** (metric weight, syncopation, after a rest, climax), **articulation** (Baroque
  detaching, a breath at phrase ends, by moving the note-offs), **vibrato** depth, delay and rate.
- **Timing:** the tempo map is rewritten (final ritardando, last chord held, fermata = a long
  chord everyone begins together followed by a general rest, a breath before the piece's climax)
  and every event's time is recomputed from its tick.
- **Mutes** (not in the original plan): on for the thin or echoing phrases of a slow piece. The
  strings get it in the cue (a mass on the bridge, `Bass::setMute`); trumpet channels get program
  changes to the muted trumpet.
- **The cue:** `struct Cue`, 12 numbers per note (`director.h`), handed to the part's players
  just before the key through `Ensemble::direct` → `Performer::direct`. The base player turns it
  into attack hardness and vibrato; the bow player also scales its own vibrato, its delay, and
  sets the mute.
- **Organs:** `organ-plan` and tonewheel organ parts take only the shared time; their own plans still do
  their articulation and balance. The migration below is not started.

- **The last chord listened to** (2026-11-28; src/midifile.cc, `PJ_FINAL_LISTEN`, 0: as written). The owner:
  "the director may choose to listen to the last accord a bit longer then prescribed in the music --
  especially if it is a middle/low register chord on grand piano, or tubular bells". The last chord
  (the pitched notes begun within 60 ms of one another, the last such group): its notes on the grand
  piano and the tubular bells, if their median key is G4 or under, are held × 1.5 and 1.5 s more at
  G4, up to × 2 and 3.5 s more two octaves lower (at most 7 s more); the sustain pedal on their
  channel lifts with them. The other parts end as written. It holds whether the director acts or
  stays out. [M] A piano phrase ending on C2 C3 G3 E4: above −40 dB until 11.7 s against 9.2 s;
  on the bells (C4 E4 G4) 11.6 against 9.6 s; a high chord (C5–C6) unchanged.
  Listening: `listen/lastchord-*-{held,written}-listen.wav`.

- **The maqam** (2026-11-29; `src/maqam.*`, `research/maqam.md`). Before the piece starts the director
  decides whether it is Arabic or Middle Eastern, names its maqam and tonic, and sets one tuning for the
  whole band. Every instrument is built and calibrated to it; those who tune by ear leave it alone.
  Evidence, in points: the name 3 (or 2, a word of colour only), its own quarter tones 3, an augmented
  second 2 (1 if mixed), a drone 1, a cycle of the rhythms 1, hand drums 1, the instruments 1; against
  it, chords moving on other roots (1 or 2), jazz or rock guitars 2. Five are enough (four with an
  augmented second, or the strong name with a fitting scale or cycle). A file that bends its own quarter
  tones steadily has them taken into the whole band's table (`research/maqam.md`); with chords that move, or ajam, pure fifths alone.
  `-maqam auto|off|NAME[:TONIC]`, `PJ_DIRECTOR_MAQAM`. [M] 5655 files read: of the 35 in the two Arabic
  folders 23 are called Middle Eastern (the other 12 score too low: equal temperament), and
  of the 5620 others five, all game music in that style (Egypt, Arabian 2 and 3, Scarab, Bandit Camp).
  Missed there by the points: Arabian, Arabique, Oriental, Desert Voyage, Desert Heat, The Desert (chords
  that move, or a word of colour only).
- **The iqa'** (`src/iqa.*`). The cycle is read from the drums (low strokes against high). The hand
  drums play dum, tek and ka (no tumbao), the tambourine a riqq (`research/maqam.md`, "The riqq"), the cabasa and the director's accents
  follow the cycle, the other percussion is leaned on it (`PJ_IQA_LEAN`). `PJ_DIRECTOR_IQA=0`: off.
- **The zahfa** (`src/zahfa.*`): the maqam's slides, see `research/maqam.md`. `PJ_ZAHFA` (1; 0: none).

Not built: the meter map, anacrusis, harmony and cadences, sections, appoggiaturas, sforzando
from file velocities, the fermata written as a tempo drop, agogic catch-up, phrase shaping,
drums following the level, tests in `tools/test.py`, the README section. Checked by hand on
`~/midi/bwv530-1.mid` (summary only) and on a synthetic three-part piece (fermata found, 56.3 s
→ 60.0 s, climaxes 5–7 dB over the undirected render).

## The problem

`-play` renders a MIDI file through physical models. A file that a human played carries its own
performance in note timing, velocities and controller rides (CC11, CC1, CC64). Many classical
files, however, are typed into a notation program or a sequencer. They have these traits:

- every onset exactly on the grid;
- one or two velocity values (often 64, 80 or 100);
- no CC11 or CC1;
- a single tempo or a handful of tempo changes;
- fermatas written as plain long notes, or as a sudden drop in the tempo map.

Played literally, such a file sounds mechanical. Each instrument makes some of its own decisions
today, but each one guesses alone:

- `src/organplan.cc` finds the style (trio, cantus firmus, meditative, grand chœur, pleno), the
  strong beats and the phrase breaths. The articulation block in `src/midifile.cc` (around lines
  670–900) also handles the Baroque *toucher ordinaire* (the normal, slightly detached touch), the
  silence before a strong beat, live trills and the pedal played ahead.
- `src/tonewheelplan.cc` finds the style, climaxes, pauses, the final chord, the expression-pedal
  shape (`swell`), the rotary speaker arc and the glissandos.
- `noteLead()` (`src/instrument.h:216`, applied in `src/midifile.cc` around line 464) plays slow
  instruments ahead of the beat.
- The wind players' `Vibrato` (`src/performer.h`) gives every player its own rate and phase. Depth
  and onset are fixed per instrument; nothing makes them depend on style or phrase.
- No player does crescendos, diminuendos, emphasis or fermatas.

In a real orchestra the conductor (with the concertmaster and the continuo player) decides these
things once, and every section follows. The **Director** is that role. It analyses the whole song
once, before any part plays, and gives every part the same reading:

- the beat;
- the phrases;
- the dynamics arc;
- the accents;
- the vibrato style;
- the ritardandos and fermatas.

## When it acts

It acts only on a file that has no performance of its own. Detection, per song (with the knob
values to tune):

- **Quantized:** at least 90 % of note-ons fall within 3 ms (or 2 % of a beat) of a grid of
  1/16, 1/12 (triplets) or 1/32 in ticks. Use ticks, not seconds, so a tempo map doesn't fool it.
- **Flat touch:** at most 3 distinct velocities per channel cover at least 90 % of its notes, or
  the spread of velocities in each channel is small.
- **Few tempo events:** fewer than ~1 per 4 bars, not counting a final ritardando or a fermata.
- **No rides:** no CC11, CC1 or CC2 rides on a channel. Decide this **per channel**: a channel with
  its own CC11 or CC1 keeps it, and the Director leaves that channel's dynamics alone.
  It still gets the shared timing.
- **The vibrato is always planned** (2026-11-27). A file's own performance never blocks it: that
  includes its velocities, tempo, rides, and event times that don't match its ticks. Every note
  except the drums and organs gets the Director's vibrato depth, delay and rate, even where the
  Director otherwise stays out. Each player then chooses how to make it: a pan flutist mixes the
  hand (rocking the instrument), the diaphragm and the throat. `-director off` or
  `PJ_DIRECTOR_VIBALL=0` turns this off.
- **Where a long note's vibrato begins** (2026-12-01) is settled after the Director, from three
  marks it adds to the cue (a phrase's first note, its climax, the melody's part): about half way
  on an exposed long note that ends, crowns or turns a phrase, earlier or none with a lot sounding
  above it, and less vibrato in what accompanies. The rules and their knobs (`PJ_VIB_PLACE`,
  `PJ_VIB_ACC`, `PJ_VIB_ACC_NONE`, `PJ_VIB_CUEDELAY`) are in `VibratoWheel.md` 5.3.

Turn it on by hand with `-director on|off|auto` (default `auto`), and set its strength with
`PJ_DIRECTOR` (0..2, default 1, scaling every deviation it makes). Print one line saying whether it
took over and why, in the style of the organ and tonewheel organ plan summaries.

## What it decides, once per piece

The Director works on ticks. It converts to seconds through the tempo map, which it may warp
itself (see Timing). Its output is a `Direction`: data on a timeline plus a per-note table, with
no audio code.

### 1. Meter and beat weights

- Track every time signature event, not just the first. `readSong` keeps only the first (`Song::barTicks`,
  `src/midifile.cc:120`). Add a meter map.
- Give each beat a metric weight: the downbeat strongest, then the secondary strong beat (beat 3
  in 4/4, beat 4 in 6/8), then the weak beats, then the off-beat subdivisions.
- An anacrusis: if the first bar is incomplete, or the material clearly starts on an upbeat,
  shift the bar lines.

### 2. Phrases, cadences, sections

- **Phrase ends:**
  - all parts rest together, or at least the melody does;
  - a long note after short ones;
  - the bass falls a fifth or rises a fourth onto the tonic or the dominant, on a strong beat.
- **Cadences, by strength:** perfect authentic > half cadence > imperfect > deceptive. The tonic
  is `Song::tonic` (`SongClock::get().tonic`). Harmony per beat from the pitch classes sounding
  (a simple template match is enough).
- **Sections:** repetition (ritornello) detection from the melody's interval sequence; changes of
  texture (tutti vs. solo, density, register); key changes.
- **Climax per section:** the highest melody note, combined with the densest texture and the
  most parts sounding. Prefer one climax per section, at about two-thirds of its length when
  ambiguous.

### 3. Style (era)

This sets the defaults for everything below. Reuse and generalise the organ's and the the tonewheel organ's
detection:

- **Baroque:** a motor rhythm (an even sixteenth or eighth pulse throughout), a continuo-like
  bass line, sequences, terraced texture changes, few long notes. The Bach files in `~/midi`
  are the reference: the tonewheel organ plan currently calls them "jazz".
- **Classical:** an Alberti or repeated-note accompaniment, periodic 4- and 8-bar phrases, clear
  cadences.
- **Romantic:** wide range, long melodic notes, chromatic harmony, tempo changes in the file.
- **Unknown:** the mildest defaults.

### 4. Dynamics

There are two layers, both as a level per part on the timeline (0 pp .. 1 ff, centred on the
level the file's velocity suggests).

- **The arc (global):**
  - *Baroque:* terraced. The tutti ritornello is forte. Episodes and solo passages are piano. A
    repeated phrase is an echo, softer the second time. No long hairpins, except a small swell
    into a cadence.
  - *Classical and Romantic:* hairpins. Crescendo over the bars leading to each climax and
    diminuendo after it. A rising sequence grows; a falling one fades. A crescendo starts at a
    phrase start, never mid-note.
- **Within notes and phrases (per part):**
  - *Messa di voce* (a swell then a fade within one note) on long held notes: at least 1.5 beats
    and at least 0.8 s, in the winds and the strings. Small in the Baroque, larger in the
    Romantic.
  - The last note of a phrase diminishes, and a feminine ending (strong–weak) has its weak note
    softer.
  - An appoggiatura or a suspension: the dissonance on the strong beat is louder and longer, its
    resolution softer.
  - Melody over accompaniment: the melodic line ~3 dB above the inner parts, and the bass line
    steady. Detect the melody as the top, most active non-accompaniment line.
  - A held note that is accompaniment (a pedal point, a horn's long note under a melody) stays
    flat or decays gently. It does not swell.

### 5. Emphasis

Each note gets an accent value. Each instrument turns it into whatever it can do (see "How each
instrument carries it out").

- From the metric weight: small, about ±1 dB in the Baroque and less in the Classical.
- A syncopation (a note starting on a weak position, held across a strong one) is accented.
- A dissonance on a strong beat (appoggiatura) is accented.
- The first note after a rest, if it lands on a strong beat.
- A sforzando: a note whose velocity in the file jumps ≥ 20 above its neighbours, when the file
  does have some velocity variation.
- The climax note gets the largest accent of its section, plus an agogic stretch (see below).
- A repeated-note figure: the first of the group is stronger and the rest lighter.

### 6. Articulation

This is the common articulation that today lives only in the organ block of `src/midifile.cc`,
moved so that all instruments doubling a line agree.

- *Baroque (toucher ordinaire):* notes slightly detached, more before a strong beat. Quavers in a
  motor rhythm are separated and semiquavers legato in steps. Leaps are detached, and slurred
  pairs (an appoggiatura and its resolution) are joined.
- *Classical and Romantic:* legato within phrases, with a breath (a gap of 60–150 ms, scaled by
  the tempo) at each phrase end.
- Every part gets the same breath at the same phrase end.
- Keep the per-instrument physical constraints after this: the organ's pedal speech rule (a note
  sounds at least speech + 0.1 s), and the repeated-key halving.

### 7. Vibrato

For the instruments that have it: winds through `Performer::setVibrato` and `setVibratoRate`,
strings through their bow-arm or left-hand hooks when they exist, and the organ's tremulant.

- *Baroque:* off on short notes. On long notes (≥ 1 beat) and on peak or cadential notes, a late
  (≥ 0.3 s), shallow vibrato used as an ornament. Never on fast passagework.
- *Classical:* light. On long and expressive notes, starting after ~0.2 s.
- *Romantic:* continuous on all notes ≥ ~0.25 s. The depth grows with the dynamic level and the
  note's length, and is widest at the climax.
- Each part's depth follows its dynamic curve: in a crescendo the vibrato widens a little; in a
  diminuendo it narrows, and dies out on the last fading note.
- Keep each player's individual rate and phase. `Vibrato::seed` already makes a section not pulse
  together; the Director scales only the depth and the onset delay, and nudges the rate slightly.
- Organ: the tremulant only in a slow, quiet, meditative movement. The organ plan already knows
  "meditative" and the céleste; tie the tremulant to it.
- tonewheel organ: the vibrato tabs are its own (`src/tonewheelplan.cc`); the Director only informs the
  counterpoint vs. ballad decision.

### 8. Timing: ritardando, fermata, agogics

All timing changes are made by **warping the song's tempo map once** (or by moving whole events
between note-on and note-off times consistently for every part). No individual part changes its
own time, so the ensemble stays together. This also keeps `SongClock` (`src/songclock.h`) correct
for the drummer and the others who read it.

- **The final ritardando:** over the last 1–3 bars (scaled by the tempo), slowing ~10–25 % in a
  smooth curve, slowest into the last chord.
- **A fermata:**
  - *Detected:*
    - the final chord;
    - a chord that all parts begin together and hold longer than the surrounding pulse, followed
      by a general pause or a new phrase;
    - a sudden tempo drop in the file over one beat (a sequencer's way of writing a fermata).
  - *Performed:*
    - a short ritardando over the 1–2 beats before;
    - the chord held ~1.5–2× its written length (Baroque ~1.5, Romantic up to 2.5);
    - all parts released together;
    - a breath (~0.3–0.6 s) before the next phrase.
  - If the file already slows there, scale its slowing rather than adding to it.
- **Agogic accent:** at the climax note and at the strongest cadences, stretch the beat ~5–10 %
  (a "breath before the downbeat"), then catch up in the next beat or two so the average tempo
  holds.
- **Phrase shaping (Romantic only, mild):** a slight push forward in the middle of a phrase, and
  relax at its end.
- **Not in the Director:** each instrument's own play-ahead (`noteLead`, the pedal pipes' speech
  lead). Those stay physical and per-instrument, applied after the Director's warp.

## Output: what the parts receive

`struct Direction` (in `src/director.h`):

- `meter`: bar lines and metric weight per beat.
- `tempoWarp`: a new tempo map (replacing `Song::tempo`) for the ritardandos, the fermatas and the
  agogics.
- `phrases`: (start, end, cadence strength) and `sections`: (start, end, climax tick, kind:
  tutti, solo, echo).
- `style`: Baroque, Classical, Romantic or unknown.
- per part (channel × track): a `level` curve (piecewise linear, ticks → 0..1), and a `vibrato`
  curve (depth multiplier, onset-delay multiplier).
- per note (channel, key, on-tick): `accent` (−1..+1), `lengthScale` or an absolute release tick,
  and `swell` (the messa di voce depth, and where its peak falls).
- `fermatas`: (tick, hold factor) for printing and testing.
- `summary`: a short human-readable text, for example:

```
director: Baroque, terraced dynamics; 4/4, 64 bars; 11 phrases, 3 sections (ritornello, episode, ritornello)
  bars 1-16 forte (tutti), bars 17-40 piano (episode; echo at 25), bars 41-64 forte
  climax bar 52; fermata bar 40 (x1.6, rit. over 2 beats); final rit. bars 63-64 (-18 %)
  vibrato: ornamental, long notes only; articulation: toucher ordinaire
```

## How each instrument carries it out

The Director decides the *what*; each part's player decides the *how*, according to its physics.

| Instrument | Dynamics level | Accent | Vibrato | Articulation |
|---|---|---|---|---|
| Winds: reeds, flutes, horns (`Performer`) | `setDynamics` continuously, within notes too | `setHardness` and a small breath step at the attack | `setVibrato` and `setVibratoRate` | note lengths |
| Bowed strings | bow pressure and speed (needs a hook) | bow weight at the start | the left hand (needs a hook) | lengths, bow changes at the breaths |
| Piano, harpsichord, plucked | velocity per note | velocity; on the harpsichord, which has no dynamics, timing and length | — | lengths |
| Church organ (`organ-plan`) | registration terraces per section (already planned there); the swell box only on an enclosed division | the gap before the note and the note's length (already there) | the tremulant (meditative only) | the existing articulation block, reading the Director's phrases |
| tonewheel organ | the expression-pedal shape (`TonewheelPlan::swell`) | velocity and the percussion's detaches | its own tabs | its own |
| Drums | velocity follows the level | the metric weight | — | — |

The wind path is the cheapest and most audible first target: today `-play` drives
`setBreath` only from CC11 and CC2 (`src/midifile.cc` around lines 1151–1175).

## Where it sits in `-play`

In `playMidiFile` (`src/midifile.cc`):

1. `readSong`, transpose, the velocity normalisation for a file played hot.
2. **New: `Direction dir = direct(song, partsInfo)`.** It runs on the raw song, before the leads
   and the plans. Apply `dir.tempoWarp` to the events' `t` (and to `Song::tempo`) here.
3. `noteLead` and the other per-instrument leads (unchanged).
4. The organ plan and the tonewheel organ plan, now given `dir` to read the phrases, sections, climax,
   style and final chord instead of guessing their own.
5. During the render: at each block, for every part, look up its level and vibrato curves at
   `now` and set them on the players (the same clock loop that applies the the tonewheel organ's
   `swell`, around line 980). Per-note accent, length and swell are applied at the note-on and
   the note-off.

Live play (`src/live.cc`) does not use the Director.

## Migration of existing logic

After the Director exists and is tested, in this order:

1. The organ articulation block: its strong beats, phrase-end breaths and Baroque detach read
   `dir.meter` and `dir.phrases`. The physical rules (pedal speech, repeated keys, trills) stay.
2. `planOrgan`: its style detection is fed or replaced by `dir.style` and `dir.sections`.
3. `planTonewheel`: climaxes, the final chord (`endAt`), the pauses, and the counterpoint vs. ballad
   decision from `dir`. The tonewheel organ-idiomatic choices (rotary speaker, percussion, glissandos, drawbars)
   stay in its own plan.

Each step must keep the existing tests in `tools/test.py` passing, or update them deliberately.

## Build order

1. **Analysis only.** `src/director.{h,cc}`: detection (does it act), the meter map, phrases,
   cadences, sections, climaxes, style, fermatas, and the summary. Print it under `-play`. No
   audible change yet. Tests on synthetic MIDI files made in `tools/test.py` (the tonewheel organ tests
   show how to write small files):
   - a quantized 4/4 piece with a clear 8-bar phrase structure and a final cadence;
   - a fermata written as a long chord + general pause, and one written as a tempo drop;
   - a Baroque motor-rhythm trio (BWV 530-like) and a Romantic melody with long notes;
   - a humanly played file (jittered onsets, varied velocities, CC11): the Director must stay out.
2. **Timing.** The tempo warp: the final rit., the fermatas, the agogic accents. Test: the
   rendered duration and the onset times of the fermata chord and of the note after it; all parts
   released together.
3. **Dynamics and accents for the winds and for velocity-only instruments.** Test: an RMS
   envelope rises over a crescendo region and falls at phrase ends; a messa di voce shows a peak
   inside a long note; the terraced levels differ between tutti and episode.
4. **Vibrato.** Test: the depth is near zero on short Baroque notes and present on a long
   Romantic one; it starts later in the Baroque.
5. **Strings.** Hooks for bow pressure, speed and vibrato in the bowed models. **Coordinate with
   whoever owns the bowed-string and cello work** (`src/bass*`, `src/cellobody_data.h`,
   `research/cello.md`; uncommitted work exists there). Don't edit those files without that
   owner.
6. **The migration** of the organ and tonewheel organ logic (above).

## Knobs (environment, in the existing `PJ_` style)

- `PJ_DIRECTOR` (1): overall strength; 0 disables every deviation but keeps the summary.
- `PJ_DIRECTOR_DYN` (1), `PJ_DIRECTOR_ACCENT` (1), `PJ_DIRECTOR_VIB` (1), `PJ_DIRECTOR_RIT` (1),
  `PJ_DIRECTOR_FERMATA` (1.6, the hold factor): each feature's own scale.
- `PJ_DIRECTOR_QUANT` (0.9): the quantized share needed to act.

## Principles and constraints

- **Deterministic.** Like the tonewheel organ plan: any randomness comes from hashing the note's (tick,
  key, channel), never from a clock or a global RNG. The same file renders the same way.
- **Subtle by default.** A good conductor's reading is felt rather than noticed. The default
  deviations should sound natural at strength 1, and caricatured only at 2.
- **The file wins where it has information.** Its own CC11, CC1, velocities, tempo changes and
  fermatas are scaled or kept, never overwritten.
- **One timeline for everyone.** Timing is changed only through the shared tempo warp.
- **Physics stays in the players.** The Director never knows about pipes, reeds or bows. It
  gives musical intentions; each player realises them within what its instrument can do.
- **Explainable.** Every decision appears in the printed summary, so a listener can check it
  against the score.
- **Docs.** Each step updates `README.md` (the `-play` section) as the organ and tonewheel organ work did.
- **Repository rules.** Commits are made in the user's name only, and only when asked. Do not
  touch another session's in-progress files: `src/bore.*`, `src/horn.*`, `src/hornplayer.cc`,
  `tools/brass.py`, and the bowed-string and cello work above.

## Open questions for refinement

- **Harmony analysis:** how far to go. A pitch-class template per beat is probably enough for
  cadences and appoggiaturas; a real Roman-numeral analysis is likely overkill.
- **Melody detection** in files where all the strings are on one channel and one track (common
  for "Strings" GM programs): split by register or by voice leading?
- **Ritornello detection** robustness for concerto movements: test pieces are needed. Which
  files in `~/midi` are concertos, trio sonatas, chorales?
- **Should the Director also choose the instrumentation balance?** For example, the continuo:
  harpsichord vs. organ. Probably not at first.
- **Dynamics scale:** how should the level curve map onto each instrument's own dynamic range, so
  that "forte" is the same intention in the oboe and in the strings? Probably through the
  existing velocity-gain calibration (`src/velgain_data.h`, `src/levels_data.h`).
- **Fermata as a tempo drop:** distinguish a fermata from a real tempo change (a new movement, a
  *meno mosso*). Return to the original tempo after it, or stay at the new tempo?

## The whole piece: its picture, its form, and saying a thing again (plan, 2026-11-30)

The owner, 2026-11-30: the director "needs to see the spectrogram of the whole piece at least
roughly to plan properly", "needs to understand where is verse 1 and then verse 2, or if a
phrase is repeated, and plan for a meaningful new interpretation of the verse, for example less
intense vs. intense, simple / more decorated, rubato / in-time, less rhythm section / more".

Part A is read from the sources. Parts B to F are proposed; nothing in them is built, rendered
or listened to.

### A. What the director knows today

It reads notes, phrase by phrase:

| It knows | How |
|---|---|
| Phrases | general rests and the melody's long notes, split at eight bars |
| Texture of each phrase | how many of the parts play in it |
| A climax in each phrase, and the piece's | the highest melody note, the fuller texture winning a tie |
| A phrase said again **at once** | four, two or one bars of the melody repeated straight after, a sequence a step away counting; its keying varied (`PJ_DIRECTOR_REPEAT`) |
| An echo (Baroque) | a phrase with the same steps as the one before: softer |
| How busy the band is | onsets a second against the piece's median: the winds' drama |

Other planners know more, each for itself:

| Who | What it works out | From |
|---|---|---|
| The ride plan | the groove by phrases of eight bars; a chorus top every 32 bars | assumed lengths |
| The pocket | the band's level over the next four bars against the last four | velocities |
| The knob rider | a section that grows: two bars' onsets 1.5 times the two before | onsets |
| The brushes | where the melody is not busy; per eight bars, whether its sweep under the ride is the round or the eight (`PJ_SNARE_FIGURE_ROUND`) | onsets from middle C up |
| The singer | whether this phrase was sung before: mf, then p, then f, in another colour | its own part |
| The jazz guitarist | a restatement: said, said again inwardly, then firmer or in octaves | its own part |
| The pianist | the same voicing four times: placed differently each time | its own part |
| The kit, the room, the pop and jazz verdicts | the whole piece as one setup | counts over the file |

**What nobody knows:**

- **The sound.** How loud and how bright each stretch will be, which bands are full, who is
  heard. Notes are counted; their weight is not.
- **Form at a distance.** That bar 41 is bar 9 again. The repeat rule only looks at what
  follows at once.
- **What a stretch is:** a verse, a chorus, a bridge, a solo over the same chords, an intro.
- **A plan for the whole.** Each phrase is shaped to its own climax. Nothing says that the
  second verse should differ from the first, or how.

And the planners can disagree: the drummer assumes 32 bars, the director cuts at eight, the
singer and the guitarist each count repeats in their own part only.

### B. The picture: a rough spectrogram of the whole piece

**Rough is enough.** For form the director needs far less than a player choosing an ornament:

| | The director's picture | The players' (`Ornaments.md`, section 3) |
|---|---|---|
| Time | a bar, or a beat | a beat's partials |
| Pitch | about ten bands, an octave each | about 24, the ear's own |
| For | form, the arc, who carries what | where an ornament fits |

One picture at two grains, built once.

**Made from the notes, with real weights.** Each note inks its bands by its instrument's
spectrum, its level (the calibrated level tables, not the velocity alone) and its length; the
drums by a spectrum each. The band's registry of sounding notes (`src/band.h`) is the model of
it. Later checked against a quick render of the same file.

**What is read from it, bar by bar:**

| Curve | What it is |
|---|---|
| Loudness | all the ink |
| Brightness | where its middle lies |
| Fullness | how many bands are inked |
| The bottom | who has the lowest octave (`Groove.md`, section 3) |
| The lead | the part with the most ink in the melody's bands |
| Density | onsets |
| Change | how far this bar's picture is from the last one's |

Over the piece these are its shape: where it is full and where thin, where its weight lies,
how long since anything changed. The piece's climax becomes the top of this shape, not only the
highest note.

### C. The form

**Every stretch compared with every other**, by four things kept apart:

| Compared by | Already in the code as |
|---|---|
| The melody: its rhythm and steps | the repeat rule, for neighbours only |
| The harmony: the pitch classes by the beat | the guitarist's and the kit's reading |
| The bass line | |
| The picture: who plays, how full | the texture count |

Which of them agree says what kind of return it is:

| Melody | Harmony | Picture | It is |
|---|---|---|---|
| same | same | same | the same thing again |
| same | same | changed | a verse arranged anew by the file |
| new | same | any | a solo or a variation over the same chords |
| same | changed | any | a tune reharmonised, or moved to another key |
| none | same, short | same | a vamp |

**Sections.** Borders where the change curve peaks at a phrase's end. Stretches that match get
one letter. The first result is modest and printed: "A A B A, eight bars each; A at bars 1, 9,
25".

**Roles, as a second guess with a confidence:**

- **Pop:** the block that returns most and is fullest is the chorus; what leads into it the
  verse; what comes once, late, the bridge; no lead at the start, the intro.
- **Jazz:** the period at which the harmony returns is the chorus's length, found and not
  assumed (12, 16, 32 bars). The melody over it the first and last time is the head; between,
  the solos.
- **Baroque:** the full returning block the ritornello, the thin ones between the episodes.
- **Nothing found:** through-composed. Today's phrases stand.

**Every stretch then carries:** its letter, which time this is and of how many, and what the
file itself changed since the first time (a part added, an octave, more drums).

The same for phrases inside a section: today's rule, without the "at once".

### D. Saying it again

**The rule:** a return is never played the same, and the difference has a reason in the whole.
The whole comes first: where the piece's top is and how it gets there. Each return then takes
its place on that way.

**The axes** (the owner's four first), and who can carry each without changing the file's notes:

| Axis | From | To | Carried by |
|---|---|---|---|
| Intensity | less | more | the level line (`Hairpins.md`), breath and touch, the compressors' amounts |
| Decoration | plain | decorated | ornaments (`Ornaments.md`), trills (`Trills.md`), the brushes' decorations, vibrato |
| Time | in time | rubato | the shared tempo; a solo line's lean; the pocket's spread |
| Rhythm section | less | more | the drummer's own additions, the foot, the ride against the hi-hat, the pocket's drive, the kit's weight |
| Colour | dark | bright | a mute, the bow's place, the soft pedal, an organ's stops, a singer's vowel |
| Touch | bound | detached | the cue's length and legato |
| Doubling | single | octaves | the players who may (the guitarist's third statement) |

**How to choose:**

1. **Respect what the file already did.** If its second verse adds strings, the difference is
   there; the reading supports it and does not pile on.
2. **One or two axes for each return, not all.** The axes take turns, so the piece does not only
   get louder.
3. **Towards the top, more; after it, release.** A last verse after the top may be the quietest
   of all.
4. **By style.** Pop: small steps, the chorus a notch up each time. Jazz: large, and the
   players' own. Baroque: the echo, and the ritornello firm each time.
5. **Two scales that do not fight.** A phrase said again at once is varied inside its section;
   the section's own place is set from outside.

**Examples of a plan:**

| Form | A reading |
|---|---|
| Verse 1, verse 2 | 1: plain, in time, little rhythm section. 2: the same level, the rhythm section fuller, a few decorations |
| Verse, chorus, verse, chorus, bridge, chorus | each chorus a notch up; the bridge another colour, freer in time; the last chorus the top |
| A phrase three times | said; inwardly; firmer and otherwise (what the singer and the guitarist do alone today) |
| Head, solos, head | the head plain; each solo starting low and building; the last head as the first but looser, or after the top, quieter |
| Ritornello and episodes | the ritornello full and in time; each episode lighter, the solo line freer over a steady bass |

**One plan for all.** The singer's play, the guitarist's restatements, the drummer's eight-bar
grooves and the pianist's repeats keep their manner but ask the director which time this is.
Then the band varies a return together, not each alone.

### E. What it replaces

| Today | With the form |
|---|---|
| A chorus top every 32 bars | at the chorus's found length |
| Phrases cut at eight bars | at the sections' borders |
| "Was this sung before", counted in one part | the stretch's letter and number, for everyone |
| The piece's climax: the highest note | the top of the piece's shape |
| The pocket's and the knob rider's own readings of growth | the loudness curve |

### F. Steps

1. **The picture from the notes,** printed small in the summary: bars across, bands down.
2. **The letters.** Tried on forms that are known: a twelve-bar blues, a 32-bar standard, a
   verse and chorus song, a Baroque movement with a ritornello. The borders checked by hand.
3. **The number of each return to the players who already vary repeats** (the singer, the
   guitarist): the same behaviour from one source.
4. **The piece's shape and the intensity axis alone.** Listen: verse 2 against verse 1.
5. **The other axes, one at a time:** decoration, the rhythm section, time, colour.
6. **The picture checked against a render.**

**Open:**

- A file whose second verse is note for note the first: meant so, or only copied? Style
  decides how far the reading may go.
- Whether a rubato return is possible at all once a drummer keeps the time, or only in the
  passages where the drums rest.
- How sure a role must be before it is acted on. Letters and numbers are safe; "this is the
  bridge" is a guess.

### G. Hearing the harmony: virtual pitch and sensory dissonance (plan, 2026-11-30)

The owner, 2026-11-30: "it would be nice if the director would know about the virtual pitch
probability histogram or similar, or sensory dissonance values, eventually the meaning of words
sung in relation to the musical expression".

**Today the director reads harmony by note names:**

| Who | Its measure |
|---|---|
| The director's dissonance | a table by interval: a minor second or major seventh 1, a tritone 0.8, a major second or minor seventh 0.6, a fourth over the bass 0.4; on the beat, resolving down by a step |
| The kit's tuning | a table of how well an interval sits |
| The singer | how many pitch classes the others sound |

None of them knows the register, the instruments, the levels or the voicing. A minor second
between two flutes at the top and one between a trombone and a bassoon at the bottom count the
same.

**The tuners already hear.** The ensemble's tuning by ear (`src/ensemble.cc`) finds a virtual
pitch for each chord: the one low fundamental whose harmonics the notes are, with a cost that
prefers small harmonic numbers. It weighs each pair by the beating's depth, from the partials'
levels. Roughness from the partials was measured to check it (21 % less than equal temperament
over the test chords, `PLAN.md`). The band's registry has a spectrum for every family. So the
hearing exists one layer down; the director does not get it.

**Three rows to add to the picture of part B, by the beat:**

| Row | What it is | What it tells |
|---|---|---|
| **Virtual pitch histogram** | every sounding partial votes for the fundamentals it could be a harmonic of; the votes as a share for each pitch | the root as heard, which need not be the bass note; how clear it is (one tall peak, or a flat spread); summed over a phrase, the key as heard, and its moving |
| **Sensory dissonance** | every pair of partials within one of the ear's bands, by how far apart and how loud: most rough at about a quarter of the band | how harsh the moment is, in this register, with these instruments, at these levels; and each note's share of it |
| **Tension** | the two together, with how far the root now is from the phrase's | the harmony's own rise and fall; a resolution is a drop |

A plain histogram of pitch classes by sounding weight is the cheap cousin of the first, and a
fair start: it gives the key but not the root or the clarity.

**What the director does with them:**

- **Leans on a dissonance by its real size**, and on the note that causes it. The table goes.
- **Short hairpins** into a peak of roughness and off it (`Hairpins.md`, 4.5).
- **Cadences by what happens:** a drop in tension onto a clear root. Their strength is the size
  of the drop.
- **Form** (part C): two stretches have the same harmony when their histograms match, whatever
  the voicing or inversion. A key change is the histogram's peak moving.
- **The piece's shape** (part B) includes tension, not only loudness.
- **Straight or with vibrato.** Vibrato blurs roughness; a straight tone lets it bite. Which is
  wanted on a held dissonance is a choice the director can now make on purpose.
- **Balance.** How loud the clashing part is sets how hard it bites: brought out, or softened.
- **The bottom** (`Groove.md`, section 3): the low band's roughness is the bass drum and bass
  line problem, measured.

### H. Eventually: the words

**Today.** The lead singer scats: syllables chosen to fit the notes, from a lexicon of the scat
singers' words, with the stress rules of Latin and of English. No handling of a file's lyrics
was found in the file reader. Meaning plays no part.

**Three stages, each useful without the next:**

1. **The words known.** Read where the file carries them, set against the notes. Before any
   meaning they already give:
   - **form:** the same words on the same tune is a chorus; new words on the same tune is the
     next verse. The strongest evidence for part C there is;
   - **stress:** which syllable of a line carries it, which words are content and which are
     small;
   - **sentence ends, questions, rhymes.**
2. **A line's character,** coarse and few: dark or bright; calm or stirred; the one word the
   line is about; a turn ("but", "now", "never").
3. **Against the music:** does the tune agree with the words (rising on "rise", long on
   "wait"), or pull against them (a sad text on a bright tune)? Agreement is supported.
   Disagreement is left alone: irony is not an error.

**What it changes:**

- **The second verse's new reading comes from its words.** Part D asks for a reason; this is
  the best one. Verse 2 says something else, so it is sung otherwise.
- **The weight word gets the apex:** the hairpin's top, the time, the vibrato's bloom.
- **A harsh word:** a straighter tone, harder consonants, the roughness left to bite. **A tender
  one:** a softer start, more breath, the rhythm section thinner under it.
- **An instrumental of a known song:** the player still knows the words. A ballad on a
  saxophone is phrased by a text nobody sings.

**How the meaning gets in.** Not by the synthesizer reading poetry at play time. A small note
beside the file, line by line (character, weight word, turn), written by a person or a tool
beforehand; the director reads it as it reads the notes. A hand-made list of words by character
is a first form, as the scat lexicon was.

**Steps, after those of part F:**

7. The pitch-class histogram, then the virtual pitch and roughness rows, printed by the bar.
   Checked against the tuner's virtual pitch on the same chords.
8. The dissonance table replaced by the measured share. Listen on the Baroque pieces, where
   leaning on dissonances is already built.
9. The file's words read and printed against the notes; repeated lines given to part C.
10. The note beside the file, and one song read with it.

### I. Finding a classic structure: layers, self-similarity and a differential equation (plan, 2026-11-30)

The owner, 2026-11-30: "if there is a classic 'structure' in the piece, the director should be
able to find out the intro/outro, aaba, verses, choruses, bridges, etc. It feels that this
could be done using a differential equation and also look into the self similarity at
different bands of energy or instruments/instrument clusters."

This makes part C exact. Nothing here is built or tried.

#### I.1 Layers: one piece, several pictures

A piece does not repeat as a whole. Its parts repeat at different lengths, and a section's
kind shows in which of them repeat. So the picture of part B is split, and each layer is
compared with itself separately.

**By band of energy:**

| Band | Mostly | It repeats with |
|---|---|---|
| The bottom, under about 150 Hz | bass line and bass drum | the harmony's period: the form's length |
| Low middle | chords, the left hand, guitars | the harmony, and the comping pattern |
| The melody's band | the lead | the tune: a verse's or a head's length |
| The top | cymbals, air, brightness | the drum pattern (a bar or two), and how full the section is |

**By who plays:**

| Cluster | Found by | It tells |
|---|---|---|
| The rhythm section | the drum channel and the lowest part | the groove, and where it thins or stops |
| The harmony players | parts that sound several notes at once | the chords, as a histogram by the beat (part G) |
| The lead | the part with the most weight in the melody's band, phrase by phrase | the tune, and whether anyone has it |
| Colour | parts that come and go: strings, horns, pads, a choir | the arrangement: what was added the second time |

Parts that mostly sound together belong to one cluster, whatever their program.

#### I.2 The equations

All are of the kind the director already uses for the swing and the pocket: a quantity drawn
to a target with a time constant. Time is in bars. p(t) is one layer's picture at bar t.

**1. A memory, at several lengths.**

    dm/dt = (p - m) / tau          tau = 1, 2, 4, 8, 16 bars

m is what the last tau bars were like. The file is known to its end, so the same is run
backwards from the end: what the next tau bars will be like.

**2. A border is where the past and the future disagree.**

    n(t) = how far m_past(t) is from m_future(t)

A peak of n at tau = 8 is a section's border; at tau = 2, a phrase's. The lengths nest: this
is how one finds A A B A of eight bars inside a chorus of thirty-two.

**3. A follower for every return.** For a lag L (4, 8, 12, 16, 32 bars, and every earlier
border), a marker reads the piece L bars back, in step with now. Its confidence:

    dr/dt = (likeness of p(t) and p(t - L) - r) / tau_r

r grows while now keeps matching what the marker reads, and decays when it stops. A return is a
follower whose confidence stays high; it began where r rose and ends where r falls. A follower
compares bar with bar in order, so a section is known as a sequence, not as a sound.

**4. The form's period.** The lag whose follower stays confident longest, in the harmony
layer: 12 for a blues, 32 for a standard, the verse and chorus's length for a song.

**5. Letters, with inertia.** The followers compete; each holds the others down:

    da_k/dt = (r_k - a_k) / tau_a - c x (the sum of the other a's)

The winner names the stretch: the letter of what it follows. With no confident follower and a
border just passed, a new letter is made. tau_a of a bar or two keeps a section from
flickering: a stretch does not change its letter for one odd bar.

**6. Familiarity.** F(t) is the winner's confidence: how much of now has been heard before.

Why equations and not only a table of every bar against every other (the usual way, which
finds the same stripes):

- **It is a listener.** Expectation builds, breaks and fades with time constants. A border is a
  broken expectation.
- **Few numbers, in bars.**
- **The same code plays live,** forwards only, where no future is known; the file player runs
  it both ways and loses the lag.
- **It gives confidence as it goes,** which the roles need.

#### I.3 Reading the roles from the layers

| What the layers do | It is |
|---|---|
| The harmony returns every 12 bars; the lead changes | a twelve-bar blues: head, then solos |
| The harmony returns every 32; inside it, eight-bar stretches go same, same, new, same | AABA; the new one is the bridge of the tune |
| Two stretches alternate; one is fuller, brighter, its lead higher, and always the same | that one is the chorus; the other the verse |
| A stretch that comes once, after the second chorus, familiarity at its lowest | a bridge (or a solo, if the harmony is the verse's) |
| The lead returns, the colour layer has grown | the next verse, arranged fuller by the file |
| The harmony returns, the lead is new each time | solos over the form; or variations |
| Before the first lead entry: the rhythm section alone, or thin; often the form's last bars | the intro |
| After the last full return: a tail repeated two or three times, or a vamp, thinning; the last chord | the outro; the repeated tail is the tag |
| A full block returns between thinner new ones, sometimes in another key | ritornello and episodes; a rondo |
| The first part returns whole after a contrasting middle | da capo: A B A |

Each role carries its confidence. Low confidence leaves the letters and gives no role.

#### I.4 What can mislead

- **Another key.** A last chorus a step higher, a ritornello in the dominant: likeness is taken
  with the pitches turned to their best fit, and the turn is reported.
- **A pickup.** Sections begin before the bar line. Borders are moved to the phrase's start, not
  the bar's.
- **An odd length.** A two-bar extension, a dropped bar: the followers' lags may shift by a bar
  or two at a border.
- **A tempo change.** Time is in bars, not seconds, so it does not matter.
- **A file barred wrongly,** or with no drums and no clear bass: the layers that remain decide,
  with less confidence.
- **No structure.** Through-composed music: the followers never grow. That is a finding too.

#### I.5 Steps (in place of step 2 of part F)

1. The layers, and their likeness bar against bar, printed for one known piece each: a blues, a
   32-bar standard, a verse and chorus song, a ritornello movement.
2. The memories and the borders at several lengths. The borders checked by hand.
3. The followers, the period, the letters.
4. The roles, with confidence, printed in the summary: "intro 4, A 8, A 8, B 8, A 8, ...".
5. The drummer's 32 bars and the eight-bar phrases replaced by what was found (part E).
