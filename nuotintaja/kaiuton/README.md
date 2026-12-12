# kaiuton: the hall taken off, the held notes kept

nuotintaja's first separate subproblem (2026-12-11, on the owner's ask): remove a recording's hall as well as
possible without spoiling the sustained notes. Earlier, nuotintaja's reverberation removal "removed the strings
and then there was nothing left for real strings to play". kaiuton is the test bench, the methods, and the
judge for them. The 100 proposals are in `PROPOSALS.md`.

## The truth: one performance rendered three ways

pajupilli has a new knob, `PJ_ROOM_OUT` (src/room.cc). The room still runs and the players still hear it in
their bores; the knob only chooses what reaches the output:
- 0: the whole room (as before);
- 1: the direct paths alone;
- 2: all but the direct paths;
- 3: all but the late reverberation (the direct paths, the walls' first and second reflections, their
  scattered clusters and the room microphones' early sound).

All three renders are one performance: direct + the rest = whole, to −126 dB (float rounding). `corpus.py`
renders the test set: 12 s of each piece in smallhall, hall, concert and church, as `wet`, `dry` (mode 1)
and `early` (mode 3).

The truth kaiuton aims at is **early**: the hall's tail gone, and the reflections that fuse with the note kept.
Against the direct paths alone, the hall's walls stand 5–10 dB over the direct sound in the middle bands even
under held notes. That is a colouring which no removal of the tail can or should undo. The late reverberation
is 0.8 dB of the flute and piano's level in the hall, and 3.4 dB of the cello sarabande's.

The pieces:

| set | pieces |
|---|---|
| tune (knobs and training) | Mozart 40 (nuotintaja's transcription), Bach's sarabande (cello), a held-note test (`held.mid`: a string chord under oboe staccato, a swelling horn, a kept viola note across a change, a cut-off), Beethoven op. 18/1 Adagio, Mozart K. 458 Adagio, Corelli's Pastorale (op. 6/8), Bach's first cello prelude, the Christmas Oratorio's opening |
| check (never tuned on) | Corelli op. 3/1 Grave, Haydn op. 74/1 Andantino, the flute and piano piece, Mozart K. 458 first movement, the Art of Fugue's first contrapunctus, Haydn op. 74/1 first movement |

Whole movements take an hour to render, so `cut_xml` and `cut_midi` keep the first bars.

## The judge (`score.py`, `bench.py`)

Against the truth, in a spectrogram of 52 sixth-octave bands at 10 ms:
- **zr**: Zimtohrli to the truth over the untouched recording's: 1 untouched, 0 perfect.
- **tail**: dB of the room's energy left in the cells where the room dominates the truth by 10 dB: 0
  untouched.
- **sus**: the held notes' level against the truth's (cells steady for 300 ms): over 0 the room left
  under them, under 0 the strings removed.
- **susA**: the same against the attacks, i.e. the held notes' balance with the short notes.
- **lsd**: the log-spectral distance.

`python3 bench.py NAME METHOD knob=value ... [--set tune|check]` prints every pair and the means. It appends
to `work/bench_early.tsv` and keeps each pair's truth and blind readings in `work/rows_early.jsonl`.

Without truth (a real recording), `blind.py` reads four things from the recording and the output alone:
- **bfall**: the fastest falls' speed-up;
- **bsteady**: the recording's steady cells against its attacks;
- **bdecay**: the falling cells against the attacks;
- **bcons**: the room put back, against the recording.

`guess.py` checks the blind readings against the truth over every method benched, leaving each method out in
turn. It then guesses a recording's outputs (proposal 94).

## Results (2026-12-11)

The ceiling (`ideal.py`, `ideal2.py`) is the truth's own gain on the heard spectrum (the ideal ratio mask):

| ideal gain | zr | tail | sus |
|---|---|---|---|
| per bin, 5 ms | 0.48 | −10.2 | −1.8 |
| per band, smoothed 30 ms | 0.56 | −10.0 | −2.0 |
| per band, 100 ms | 0.74 | −9.3 | −2.0 |
| per band, 300 ms | 0.85 | −8.0 | −2.0 |
| per band, 1 s | 0.94 | −6.8 | −1.9 |
| 100 ms, only on held (steady) cells | 1.05 | −3.3 | −1.1 |
| 100 ms, only on moving cells | 1.00 | −2.2 | +2.1 |

Zimtohrli wants fine time detail, and it wants the room off everywhere alike. Even the ideal gain gains
nothing when it is applied only at the notes' ends, or only under held notes.

The blind methods, on the first seven pieces (28 pairs), where `rt=oracle` means the room's true decay
was given:

| method | zr | tail | sus | susA | lsd |
|---|---|---|---|---|---|
| untouched | 1.000 | 0.00 | +2.58 | +0.64 | 10.15 |
| spectral subtraction (Lebart/Habets, `specsub`) | 1.394 | −4.28 | −2.61 | −1.42 | 9.20 |
| WPE (`wpe`) | 1.257 | −8.93 | **−10.16** | −8.78 | 10.72 |
| WPE, delay 8, 30 taps | 1.183 | −5.20 | −7.83 | −8.14 | 10.33 |
| one-pole inverse fed by the dry estimate (`onepole`, rt=oracle) | 1.091 | −2.35 | +0.20 | +0.08 | 8.55 |
| decay sharpening (`expander`) | 1.177 | −2.16 | −0.02 | +1.86 | 8.79 |
| stereo coherence (`coherence`) | 1.019 | −1.83 | +1.11 | +2.32 | 8.76 |
| learned gain (`learned`), the tuning pieces | 0.941 | −8.44 | −2.67 | +0.87 | 6.57 |
| learned gain, **the check pieces (unseen)** | **0.875** | −8.63 | −5.77 | −2.39 | 8.51 |
| learned gain × 0.5 (all 28) | 0.923 | −4.37 | −0.60 | +0.05 | 8.08 |
| learned gain × 0.7 (all 28) | 0.906 | −6.05 | −1.96 | −0.18 | 7.62 |

- **WPE and spectral subtraction are the owner's "strings removed"** in numbers. WPE takes 8.9 dB of the
  tail and 10 dB of the held notes: a held note predicts itself as well as its tail does. Spectral
  subtraction takes the tail from what is heard, so a held note's build-up is taken again and again.
- **The one-pole inverse fed by the dry estimate** (nuotintaja's proposal 176) keeps the held notes
  (+0.2 dB), but takes little.
- **No per-cell model of time works.** Every hand-made method's gain correlates 0.0–0.15 with the
  ideal one, cell by cell (`maskcorr.py`). In the hall, at pajupilli's microphones, the room stands
  6–13 dB over the direct sound even inside notes, and a rise of the heard level is mostly the room
  building up.
- **The learned gain is the first under 1.** Gradient-boosted trees (`learned.py`, 45 features per cell:
  the level against the band's past and coming top, the slopes 10 ms … 640 ms back and forward, the
  neighbours' slopes, the stereo coherence, the room's decay read from the recording) learn the truth's gain
  from the exact pairs. On pieces they never saw: zr 0.875, with 8.6 dB of the tail off. The held notes
  pay: −5.8 dB against the truth. Scaled by 0.5, the held notes keep the truth's balance against the
  attacks (susA +0.05), at zr 0.92 with 4.4 dB of the tail off.
- **Weighting the held cells 6× in training** changed nothing much (check zr 0.872, held notes −5.0 dB).
- **The blind readings guess the held notes' fate well.** Over 13 methods, each left out in turn, the
  guessed susA ranks the methods as the truth does (rank correlation 0.98; rms error 0.8 dB against 3.5
  with no guess), and sus at 0.88. zr is guessed more loosely (0.63; rms error 0.15 against 0.19).

### The learned gain on 56 pairs, judged on pieces it never saw

The second round used all 14 pieces in four rooms (56 pairs). The model got four more features: a reach of
1.28 s back and forward, and each band's peakiness (its top bin over its mean). It is trained twice, on the
tuning pieces and on the check pieces, and each model is judged on the other half. Every second cell is
used, with 6 threads per fit (under a machine load of 500+, the default threads spun for hours).

| learned gain | judged on the check pieces | judged on the tuning pieces | mean zr |
|---|---|---|---|
| as learned | zr 0.921, tail −7.95, susA −0.61 | zr 0.964, tail −7.70, susA +0.30 | 0.942 |
| × 0.7 | 0.916, −5.66, −0.18 | 0.956, −5.49, +0.54 | 0.936 |
| held guard (× 0.5 where the recording is steady) | 0.940, −7.26, +1.13 | 0.974, −7.00, +1.48 | 0.957 |
| gain smoothed 30 ms | 0.906, −7.99, −0.58 | 0.949, −7.76, +0.34 | 0.928 |
| smoothed 50 ms | 0.895, −8.02, −0.54 | 0.937, −7.80, +0.37 | 0.916 |
| **smoothed 80 ms** | **0.894, −8.00, −0.51** | **0.932, −7.77, +0.40** | **0.913** |
| smoothed 120 ms | 0.897, −7.94, −0.40 | 0.936, −7.70, +0.45 | 0.916 |
| smoothed 200 ms | 0.902, −7.83, −0.13 | 0.945, −7.59, +0.61 | 0.923 |
| smoothed 50 ms, × 0.85 | 0.897, −6.87, −0.33 | 0.938, −6.67, +0.48 | 0.918 |

On music it never saw, the learned gain smoothed over 80 ms takes **8 dB of the hall's tail** off, at
**zr 0.89–0.93**. The ceiling is 0.48, the ideal gain at 30 ms is 0.56, and untouched is 1. The held
notes keep their balance against the attacks (susA −0.5 … +0.4 dB; the truth 0, untouched +0.8 … +1.1).
Their absolute level falls 4–5 dB with everything else: it is the room's share coming off the whole sound,
not the strings singled out. The held guard over-protects them (susA +1.1 … +1.5) and costs Zimtohrli.

On the Mozart 40 recording, the final model (`learned_early_all_6rooms.pkl`: all 84 pairs, smoothed 80 ms)
gives these blind readings:
- the tails fall 1.21× faster;
- the held cells are kept against the attacks (bsteady +0.03 dB);
- the falling cells are 2.2 dB lower.

For comparison, WPE and spectral subtraction took 3.3 and 2.3 dB more from the held cells than from the
attacks (bsteady −3.3 and −2.3).

`guess.py` over all 31 methods and variants: the held notes' balance stays well guessed blindly (susA rank
correlation 0.89, rms error 0.6 dB against 2.4 with no guess), and sus at 0.69. Zimtohrli is guessed only
loosely (0.39): many of the variants differ by less than the guess can tell.

Listening (2 s of silence before the held-note test; the outputs at the input's loudness):

    mpv /home/jyrki/pajupilli/listen/1211-kaiuton-mozart40-recording.wav /home/jyrki/pajupilli/listen/1211-kaiuton-mozart40-hall-removed.wav
    mpv /home/jyrki/pajupilli/listen/1211-kaiuton-heldtest-wet.wav /home/jyrki/pajupilli/listen/1211-kaiuton-heldtest-hall-removed.wav /home/jyrki/pajupilli/listen/1211-kaiuton-heldtest-truth.wav

**A second stage** (`learned2.py`, proposal 73) adds 12 features: the first stage's gain smoothed over 30, 80
and 200 ms, in the bands above and below, and its slopes. The first-stage gain on its training pairs comes from
the fold that never saw them. It does not help: zr 0.910 on the check pieces and 0.942 on the tuning pieces
(mean 0.926, against 0.913 for the first stage alone).

### Rooms never heard (proposal 71)

Two more rooms, made from the hall with pajupilli's knobs: `hall13` (`PJ_ROOM_RT60` 1.3) and `hall25` (2.5 s,
`PJ_ROOM_RTHIGH` 2: darker at the top). The 4-room models, judged on these rooms with pieces they never saw
either: zr **0.904** (the tune model on the check pieces) and **0.925** (the check model on the tuning pieces),
tail −8.0 and −7.7 dB, susA −0.1 and +0.1. That is as good as on the rooms they were trained in, so the gain
is not tied to one room's decay.

Trained on all six rooms, the models judged on the base rooms give zr 0.884 and 0.932 (mean 0.908, against
0.913). The final model, `work/learned_early_all_6rooms.pkl`, is trained on all 14 pieces in all 6 rooms.

## Next

- Proposal 95: nuotintaja's transcription from kaiuton's output, rendered dry against the output, instead of
  from the recording in the church against the recording.
- Rooms of other kinds than pajupilli's (measured impulse responses, the concert hall's listener distance,
  `PJ_CONCERT_LISTENER`) and more instruments in the training (72, 83).
- The ceiling's gap (0.91 against 0.56 at 30 ms) is in the time detail: features of the onset within the
  10 ms frame, and the bins inside a band.

## Files

- `corpus.py`: the test set; `oracle.py`: the test rooms' true decay by frequency.
- `score.py`: the truth readings; `blind.py`: the blind ones; `bench.py`: methods over the test set;
  `guess.py`: the blind guess.
- `methods.py`: `ident`, `specsub`, `onepole`, `wpe` (nuotintaja's `trials/wpe.py`), `expander`,
  `coherence`, `learned`.
- `room.py`: the room's decay from the fastest falls.
- `learned.py`: the learned gain (train / apply); `work/learned_early_{tune,check,all}.pkl` the models.
- `ideal.py`, `ideal2.py`: the ceilings; `maskcorr.py`: a method's gain against the ideal; `kernel.py`: the
  room's power kernel fitted on the pairs (ill-posed: the held notes make the lags collinear).

## Not one space: reverb added per source (the owner, 2026-12-12)

Music is not always made in one room. A singer, pads or a piano often get more reverb than the rest of
the band, from the PA or in the studio: a plate or a hall on a send, on top of the room everyone shares.
kaiuton so far assumes one room, one decay and one direct-to-reverberant balance for the whole signal.

What this means:
- **The room is per source.** The added reverb has its own decay (often 1.5–3 s, a plate's dense, bright
  onset with no early reflections). It is fed by one source, so its tail follows that source's notes and
  spectrum, not the band's. A single learned gain averages the two: it under-removes the singer's tail and
  over-removes the band's.
- **The cue for which is which** is in the tail itself. A tail with the voice's formants or the pad's
  partials belongs to that source's send. A tail whose spectrum is the room's response to everything
  belongs to the room. The plate's onset has no early reflections: its dense tail starts a few ms after
  the direct sound and is broadband from the start.
- **For the learned gain:** features per source, i.e. the cell's share of each source's recent energy
  (from nuotintaja's notes or a separation), and a target per source.
- **The test set:** pajupilli can render it. Per-part sends to an added reverb (as the guitar's 12% at
  0.8 s) with a plate model, and the truth per source by the `PJ_ROOM_OUT` passes and the send muted.
  Mixed sends: the singer at 25% to a 2.2 s plate, the piano at 10% to a 1.6 s hall, the band dry in
  the room.
- **Order in the chain:** the added reverb comes after the room in the recording's making (the room
  first, then the send's reverb on the mic signal). Removal goes the other way: the sends' reverbs
  first, per source, then the shared room.

