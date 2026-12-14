# kierros: MusicXML → wav → MusicXML → wav

The owner, 2026-12-12: "try things (music xml->wav->music xml->wav -- and compare the wavs with zimtohrli as well as
compare the xml for a correctness metric that you develop) out now with individual instruments, try each instrument
and see what happens, then try to combine two (or 3-5) random instruments and see if that still works, try snippets
from the existing midi files, try piano".

nuotintaja had no program that turns a wav into a score: only trials (`trials/match/`) on the Mozart recording. kierros
is the first whole round, with its own transcriber (kuulija) and judge (vertaa).

## The round (`kierros.py`)

1. **A case.** A 10 s snippet from the MIDI files (`score.midi_notes`; `/home/jyrki/midi/`) is written as MusicXML
   (`score.write_xml`: one part per instrument, a 1/96 s grid at tempo 60, dynamics as `<sound dynamics>`).
   - **Single:** each of 28 instruments plays one line. The lines come from the quartet, the trio sonata, the Art of
     Fugue, the Rachmaninov concerto's winds, a symphony's winds and the cello suites. The line is made
     monophonic and moved by octaves into the instrument's range.
   - **Combinations:** 2, 3 or 5 random instruments on as many simultaneous lines of one piece.
   - **Piano:** snippets of the piano parts of the Rachmaninov concerto, "A Nightingale", benblues and walking,
     all their notes.
2. **Rendered** by pajupilli (one snapshot of the binary), playing literally (`PJ_DIRECTOR=0 PJ_LINES=0 PJ_RUBATO=0
   PJ_NOTE_SEEDS=1`) in the small hall. The written score is then the truth, apart from the instruments' own
   speaking times.
3. **Transcribed** by kuulija, blind: the instruments are chosen too. Then again with the true instruments
   given ("known"), to separate reading the notes from naming the instruments.
4. **Written** as MusicXML, **read back** (`score.read_xml`) and **judged** against the true MusicXML.
5. **Rendered again** and compared with the first render by Zimtohrli. The truth's notes a semitone up give
   the scale.

## kuulija, the transcriber

- **The library (`lib.py`).** Every key of the 28 instruments alone, at velocities 40, 80 and 115, rendered as
  the round renders. Per key and velocity, four templates of the spectrum from the note's rise: 0–50 ms
  (attack), 50–150, 150–450 and 450–900 ms. In all, 1,329 keys and 15,948 templates.
- **The spectrogram (`common.spec`).** 1/3 semitone bands from 27.5 Hz to 16.7 kHz, magnitudes, 10 ms frames.
  The STFT window grows from 2048 to 16384 samples towards the bass, so semitones part there too.
- **The activations.** KL-divergence NMF with the templates fixed.
- **The instruments.**
  - First, ranked by their share of one fit with the whole library at velocity 80 (attack and held stage
    only, for speed).
  - Then added greedily, while each lowers the misfit by 2%.
  - Then the notes are read with all of them. A note shadowing a stronger note of another instrument at the
    same time (the same key, an octave, a twelfth, two octaves) goes to the stronger one.
  - An instrument left with under 12% of the notes' mass is dropped, and the rest are fitted again.
- **The notes.**
  - A key sounds while its activation is over 3% of a loud frame's mass, and over a quarter of the loudest
    key's at that frame.
  - A run of such frames is a note, split where the activation dipped and an attack follows.
  - The onset is walked back to the foot of the rise.
  - The note ends when the activation falls under 60% of its peak.
  - The velocity is the library's, interpolated by the note's held level.
  - Ghosts dropped: a weaker note one or two semitones beside a note, either starting with it or lying within
    it; and a weak octave, twelfth or double octave inside a much stronger note.

## vertaa, the correctness measure

All in 0..1, higher better, as in `vertaa.py`:
- **F:** the right key with its onset within 50 ms, after one constant time shift for the whole case (the
  instruments' speaking time; reported). One-to-one matching; precision, recall and F.
- **Foff:** as F, and the end within 20% of the note's length or 50 ms.
- **inst:** of the right notes, the share given to the right instrument (fam: the right family).
- **vel:** of the right notes, 1 − mean |velocity difference less its median| / 40. A recording's gain is
  unknown, so only the dynamics' shape can be read.
- **Error kinds:** octave, semitone, missed, extra.
- **K:** one number, 0.5 F + 0.2 Foff + 0.2 F·inst + 0.1 F·vel.

## How it went (the steps, on the 28 single cases, instruments known)

| step | F | P | R |
|---|---|---|---|
| first: velocity 80, attack + held templates, onsets by attack peaks and rises | 0.31 | | |
| notes as runs of a key's dominant activation, split at re-attacks | 0.49 | 0.37 | 0.79 |
| ghosts beside a stronger note's onset dropped | 0.52 | 0.42 | 0.74 |
| library at 3 velocities x 4 stages | 0.63 | 0.52 | 0.83 |
| onsets walked back to the rise's foot; ghosts lying within a note; harmonics' ghosts | 0.69 | 0.63 | 0.78 |
| ends at 60% of the peak (Foff 0.27 → 0.31) | 0.70 | 0.62 | 0.83 |

Blind (the instruments chosen) at that point: F 0.61, inst 0.74. Ranking alone names the right instrument first in
19 of 28. The near-sine instruments (marimba, vibraphone) fill in any spectrum and are taken where the real one
fits worse: harp, horn, jazz guitar, nylon guitar, pizzicato, tuba, trumpet.

## The whole round (2026-12-12): 54 cases

Blind, with the known-instrument figures (Kkn, Fkn) beside them. z is Zimtohrli of the transcription's render against
the original's; zsemi is the original's notes a semitone up, for scale (lower is closer).

| | K | F | Foff | inst | vel | Kkn | Fkn | z | zsemi |
|---|---|---|---|---|---|---|---|---|---|
| single instruments (28) | 0.51 | 0.61 | 0.32 | 0.74 | 0.63 | 0.60 | 0.70 | 0.0168 | 0.0126 |
| two together (6) | 0.22 | 0.32 | 0.08 | 0.60 | 0.41 | 0.33 | 0.43 | 0.0264 | 0.0143 |
| three together (6) | 0.21 | 0.26 | 0.16 | 0.58 | 0.67 | 0.29 | 0.34 | 0.0265 | 0.0171 |
| five together (6) | 0.13 | 0.21 | 0.09 | 0.17 | 0.31 | 0.17 | 0.22 | 0.0264 | 0.0174 |
| piano (8) | 0.33 | 0.47 | 0.13 | 0.51 | 0.41 | 0.44 | 0.55 | 0.0251 | 0.0149 |

- **Alone, many instruments work.** The organ scores F 0.98; the acoustic bass, marimba, bassoon, flute and clarinet
  0.84–0.96; the recorder, trombone, oboe, violin and piano 0.72–0.83, all with the right instrument named. In 10 of 28
  the transcription's render is nearer the original than the semitone-shifted truth is.
- **Alone, the weak ones:** the double bass (0.23) and cello (0.37), the string section (0.31) and the tuba (0.13, named
  wrong). The jazz guitar, trumpet and pizzicato are read well with their instrument known (0.62–0.88) but are named
  wrong blind (marimba, vibraphone).
- **Together it breaks down.** Even with the instruments known, F falls to 0.43 / 0.34 / 0.22 for 2 / 3 / 5
  instruments. NMF with fixed templates gives one instrument's partials to another's keys and does not keep notes
  apart in the same register; the ghost rules made for one line cut real notes of other lines. The best combination
  (recorder, viola, clarinet) reaches 0.57.
- **Piano:** 0.47 blind, 0.55 known; the walking-bass left hand 0.92, the dense Rachmaninov 0.30–0.35. The marimba and
  vibraphone are again taken in beside the piano.
- **Zimtohrli agrees with the scores in rank** (the best-read singles have the lowest z), but the combinations' and
  piano's renders all stand farther from the original than a semitone shift.

## Next

1. **The fillers.** An instrument must be heard in its own attacks and decays, not only in the held spectrum: judge a
   candidate by the notes it would add that no stronger instrument explains (a code length: notes cost bits), and by
   its templates' fit at the note's start. The near-sine instruments then win only where they really play.
2. **Several lines.** A note-level fit instead of a frame-level one: each note a column with its own time course (the
   library's four stages strung in time) and onset, fitted by matching pursuit; the residual read again. Instruments in
   one register parted by their attacks and their time course, not by a held spectrum.
3. **The low strings and the tuba:** the 1/3-semitone bands are too coarse under 100 Hz even with 16384-sample windows;
   read the bass from its harmonics' spacing (a harmonic-sum pitch, as mankeli's tracker) and give the NMF that pitch.
4. **Piano:** templates at more velocities (the piano's brightness changes most with velocity), sustain-pedal
   templates, and the ghost rules relaxed for chords (octaves and seconds are real there).
5. **Rhythm:** the notes are written on a 1/96 s grid as played. tahti's beats are to come in, with quantising.

## Notes that must each be one key's own sound (2026-12-12)

The owner suspected kaikukoppa's sharpened attacks. kierros never runs kaikukoppa (nor kaiuton): kuulija hears the
raw render in the small hall, and its library is rendered in the same hall. The suspicion held in ketju instead
(`kaikukoppa/README.md`, "The attack"), and ketju now takes kaikukoppa's learned gain alone.

The owner's second point, that the instrument should be recognised by its body's colour and not only from the
filtered sound, holds here too. kuulija's misreadings are mostly notes pieced together from several keys of another
instrument. A marimba's near-pure keys can sum to a trumpet's note. Of the extra notes with the instrument known
(single rounds), 74 are a neighbour key, 67 a split of a true note, 61 a harmonic and 71 elsewhere.

- **explain:** only the notes read may sound. The activations are fitted again inside each note's instrument, key and
  time (±30 ms), so each note is one key's sound with its instrument's fixed colour. Each note's gain is the rise in
  misfit over its span without it, per unit of the span's mass.
- **prune (`K_PRUNE`, default 0.7):** notes gaining less are dropped (two rounds). Right notes' gains have a median of
  15, false ones a median of 4.6. With the instruments known (28 singles):

| K_PRUNE | K | F | P | R |
|---|---|---|---|---|
| 0 (before) | 0.60 | 0.70 | 0.62 | 0.83 |
| 0.3 | 0.62 | 0.73 | 0.67 | 0.81 |
| **0.7** | 0.63 | 0.74 | 0.69 | 0.81 |
| 1.5 | 0.63 | 0.73 | 0.70 | 0.80 |
| 3 | 0.62 | 0.72 | 0.69 | 0.76 |

- **Choosing instruments by their notes' misfit (`K_NOTESEL=1`, off):** blind singles fell, inst 0.74 → 0.59 and
  F 0.61 → 0.53. The misfit has no price per note, so an instrument that reads many notes (its harmonics among them)
  still wins. It needs a cost per note (a code length) before it can choose. kaikukoppa's body test (each body's
  inverse, the flattest result) named 7 of 9 string instruments right, and is the next feature to add to the choice.

## YourMT3 as a diagnostic, and a code length per note (2026-12-14)

A measurement, not the method (nuotintaja README, "The aim: one inverse of one forward model").

**YourMT3+ on the 54 cases** (`mt3score.py`; `~/midi_convert/batch_to_midi.py` on the GPU, 6 min). Its notes against
kuulija's blind result (the stored 12-12 run):

| F | singles | 2 inst. | 3 inst. | 5 inst. | piano | all |
|---|---|---|---|---|---|---|
| YourMT3 | 0.59 | 0.63 | 0.56 | 0.53 | 0.84 | 0.62 |
| kuulija | 0.61 | 0.32 | 0.26 | 0.21 | 0.47 | 0.47 |

Its instruments are GM classes only (inst 0.08 of matched notes).

**Its notes judged by our library** (`seeded.py`: each note given to the candidate instrument whose copy explains
most of it, the fit restricted to the notes' supports). With the true instruments it names them (inst 0.93), but
PRUNE 0.7 throws away true notes: R 0.63 → 0.46, piano F 0.84 → 0.22. On one piano case 87 of YourMT3's 91 notes
are right (no timing offset). The gain per mass does separate true from false (medians 0.24 and 0.03), but PRUNE's
threshold was tuned on kuulija's own noisier candidates.

**The code length (`K_MDL=1`, off).** A note is kept while the likelihood it brings is over what it costs to describe:
- **the likelihood:** c × the misfit's rise without it, in nats, with the KL misfit read as a Poisson model;
- **c:** counts per unit of V, from the Pearson residual's dispersion;
- **the cost:** its key, instrument, start, length class and velocity class (uniform codes), plus ½ log(bands)
  nats per frame of free activation (Rissanen's two-part code).

The parameter term was needed: in a synthetic test, a false note beside a loud one fitted noise worth 20 nats.
Instruments stay while any of their notes pays (each gain is conditional on all the others), which replaces DROP.
Tests: `test_mdl.py`.

**Judges on YourMT3's notes, instruments known, the same fits** (F):

| judge | piano (8) | mixtures (18) |
|---|---|---|
| keep all | 0.84 | 0.57 |
| PRUNE 0.7 / 0.3 / 0.1 / 0.05 / 0.02 | 0.22 / 0.40 / 0.65 / 0.75 / 0.81 | 0.46 / 0.53 / 0.57 / 0.58 / 0.58 |
| code length, c from the restricted fit | 0.83 | 0.58 |
| code length, c from the free NMF fit | 0.84 | 0.57 |
| either, c divided by the correlation inflation | 0.14 / 0.71 | 0.22 / 0.58 |

The residual is mostly the templates' systematic mismatch: correlated over a whole note (ρ 0.97 in time, 0.74 in
frequency), and 84 % of it energy the fit falls short of. Dividing c by its AR(1) inflation (about 400) priced every
note out, so the inflation is off (`K_MDLINFL`). Without it, the code length loses nothing of YourMT3's good notes,
with no threshold to tune.

**On kuulija's own candidates it is too lenient** (kierros, `work/cases_mdl` against `work/cases_b0`, both body
weight 0): notes per case 25 → 47, P 0.53 → 0.37, R 0.51 → 0.54, F 0.481 → 0.408, Zimtohrli 0.0192 → 0.0233 (worse
in every group). kuulija's false candidates are not noise: they are neighbour keys and harmonics that do explain real
energy the true notes' templates miss, so a count of evidence lets them pay. With the inflation, it was too harsh.
Neither setting of a Poisson count model prices them right, so **`K_MDL` stays off** and PRUNE stays.

The code length needs a noise model in which a template's mismatch is expected. Two ways:
- relative per band (Itakura–Saito / Gamma), so that a note is paid only for the share of a band it explains beyond
  the mismatch's spread;
- the mismatch measured from the library itself: render a note, fit it with its own key's templates, and keep the
  residual's spread per instrument, key and band as the variance in the likelihood.

The second keeps the forward model as the judge of its own error.

## The body's print in the instrument choice (2026-12-13/14)

The owner's point that an instrument is known by its body's colour (above, "Notes that must each be one key's own
sound"), built as `bodyprint.py`:
- **the print:** the long-term spectrum (1/48 octave, 100 Hz–8 kHz) minus its 0.5-octave running mean, i.e. the
  body's fine resonance pattern, weighted 1 within 40 dB of the loudest band and falling to 0 at 60 dB down;
- **the score:** its weighted correlation with each library instrument's print (from the library renders,
  `work/bodyprint.npz`), as a z-score over the 28 instruments.

In kuulija.choose, the NMF shares are weighted by exp(BODY1·z) before ordering, and the misfit gain a candidate
needs to be added is scaled by clip(exp(−BODY2·z), 0.25, 4) (`K_BODY1`, `K_BODY2`). Tests:
`test_bodyprint.py`, `test_kuulija_body.py`.

**The choice alone** (46 cases, the subsets' misfits memoized), how often the chosen set is exactly the truth:

| K_BODY1 | exact | Jaccard | extra | missed |
|---|---|---|---|---|
| 0 | 1 | 0.23 | 184 | 34 |
| 1 | 3 | 0.36 | 128 | 28 |
| 1.5 | 8 | 0.45 | 102 | 26 |
| **2** | **13** | **0.52** | **82** | **29** |
| 3 | 16 | 0.52 | 67 | 38 |

K_BODY2 changed little at any weight (it is left at 0). From 3 up, true instruments start to be missed.

**Full kierros, fresh runs of both** (`work/cases_b0`, `work/cases_b2`, the same truth renders; the stored
`work/cases` results were made before later changes and are not compared):

| | F | inst | K | z |
|---|---|---|---|---|
| singles (28) | 0.675 → 0.714 | 0.75 → 0.90 | 0.561 → 0.605 | 0.0144 → 0.0122 |
| 2 instruments | 0.348 → 0.410 | 0.57 → 0.73 | 0.254 → 0.315 | 0.0229 → 0.0190 |
| 3 instruments | 0.223 → 0.279 | 0.50 → 0.08 | 0.178 → 0.188 | 0.0262 → 0.0258 |
| 5 instruments | 0.188 → 0.207 | 0.23 → 0.29 | 0.130 → 0.145 | 0.0259 → 0.0243 |
| piano (8) | 0.317 → 0.302 | 0.69 → 0.73 | 0.232 → 0.228 | 0.0232 → 0.0217 |
| all (54) | 0.481 → 0.515 | 0.63 → 0.70 | 0.388 → 0.419 | 0.0192 → 0.0172 |

Singles named exactly right: 14 → 19 of 28. Zimtohrli is better in every group, so **K_BODY1 = 2 is the default**.
The 3-instrument cases stay poor either way (a mix's print is the sum of its bodies), and their inst is noisy over
six cases.

kierros.py takes `K_CASES` (a variant's own case directory; the truth and semitone renders copied from `work/cases`)
and `K_KNOWN_FROM` (the known-instrument transcription reused, since it does not depend on the choice).
