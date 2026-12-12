# tahti: the beats of a recording

nuotintaja's beat detector (2026-12-12, on the owner's question: "do you have a high quality beat detector for the
music, I'd assume you would need one to be able to navigate musical notation and rhythm"). Until now nuotintaja had
none: rhythm was not read, and mankeli's vibrato synchrony and the brush's circles both need the beat.

    import beats
    t = beats.beats(x)          # x: (n, 2) at 48 kHz -> beat times (s)
    o = beats.onsets(x)         # the onset strength, 100 a second

## The truth

pajupilli renders each piece as a recording would sound: its own room, rubato on. Its director writes the tempo
map it planned (`PJ_TEMPO_DUMP`: from each beat, seconds a quarter), and `corpus.py` reads each quarter's time
from it. A band's pieces (with drums) get no planned map; for them, the MIDI file's own tempo map is used, since
the band plays to it. The felt beat comes from the score's time signature:
- 4/4 and 3/4: the quarter;
- 6/8, 9/8, 12/8: the dotted quarter;
- 3/8: the eighth, at these tempos;
- 2/2: the half.

A MusicXML's pickup bar sets the phase.

`verify.py` checks every piece's truth against its own recording: the true beats must sit on strong onsets.
- **A constant shift up to 0.25 s is allowed and kept.** It is the instruments' speaking time: a bowed
  string or an organ pipe sounds some tens of ms after the director's beat. The beat one hears is that
  later one, and human annotations of real recordings mark it too (quartet +0.15 s, organ +0.10 s).
- **A truth that fits only at another tempo is set aside** (georgia, prelude, rach1_3, haydn: 1–5% off). I
  don't yet know why; possibly the band's or soloist's own timing layers on top of the director's map.

**18 of 24 pieces pass:** jazz and blues with drums, Bach (cello suites, trio sonata, organ, oratorio), a
Mozart quartet, Rachmaninov, Corelli, a fugue, and two symphony movements. 5 are for tuning, 13 for judging.
A third symphony movement fits only at another tempo (5%).

## How (`beats.py`)

1. **Onset strength.** SuperFlux (Böck & Widmer 2013) on a log-frequency (24 bands an octave, 30 Hz–16 kHz),
   log-magnitude spectrogram: each band's rise over the frame two back, max-filtered over 3 bands, so a
   vibrato's moving partial is not a new note. The local mean is taken off and scaled by the local
   spread over 1 s, so soft passages count like loud ones.
2. **Beats.** A Viterbi path through the bar-pointer states (Whiteley et al. 2006; Krebs et al. 2015): the
   period (40–220 bpm) and the position in it. A beat falls at the period's end, where the onset strength
   is high (the first sixteenth of the period are beat states). Only there may the period change, by
   exp(−λ |p′/p − 1|). A tempo prior (log-normal about 110 bpm), weighted by each beat's length, leans the
   choice of metrical level.
3. Each beat is moved to the strongest onset within 30 ms.

## The judge (`evaluate.py`)

These are the usual measures (Davies, Degara & Plumbley 2009):
- **F:** within 70 ms.
- **CMLt:** right at the truth's level, continuously.
- **AMLt:** right allowing double, half or off-beat.
- **ALLt:** also allowing the ternary levels: three to a beat, a beat of three, and the dotted level.
  This is my addition, for compound and swung meters.

## Results (2026-12-12)

| | F | CMLt | AMLt | ALLt |
|---|---|---|---|---|
| first version (λ 100, prior per beat), 17 pieces, quarters | 0.44 | 0.23 | 0.49 | |
| prior weighted by the beat's length | 0.54 | 0.39 | 0.60 | |
| **tempo changes dearer (λ 1000)** | 0.71 | 0.54 | 0.70 | |
| at the felt beat, with ternary levels: **judged pieces (13)** | **0.71** | **0.66** | **0.74** | **0.82** |
| tuning pieces (5) | 0.59 | 0.34 | 0.71 | 0.78 |

The step that mattered was the tempo change's cost. With λ = 100 (madmom's value, made for a trained beat
activation) the path slid between metrical levels in 1% steps. In the cello Allemande it glided from 0.75 to
0.48 s and back, though the piece's global period read 0.75 and the true beats had the strongest onsets.
With λ = 1000 that piece is 0.96.

Per piece, at the felt beat:
- **Near perfect** (F 0.93–0.99): walking (jazz with drums), the hammond piece, the cello Allemande and
  Bourrée, the trio sonata, the organ prelude, the 3/8 oratorio chorus.
- **Right at another level** (AMLt 0.83–1.0): benblues at half tempo, the Rachmaninov concerto and the
  2/2 fugue at the quarter, and "A Nightingale" at the dotted level (ALLt 1.0).
- **Wrong:**
  - rdmdngt (a slow ballad, F 0.25);
  - bwv530_3 (tempo 0.75 of the truth's: a level the ternary variants half explain);
  - k458: its phase is still uncertain (the 6/8 pickup), though its tempo is right.

Things that did not help:
- the spectrum's change of shape as a second onset cue (for legato pitch changes);
- a softer likelihood;
- a global tempo read first that bounds the path to ±25%.

## Next

- **The metrical level and the downbeat.** A bar-pointer over bars, not beats (the meter's accents,
  harmony changes at bar lines), for the notation's bars. The level chosen by the notes' durations
  (nuotintaja's notes): the beat that makes the simplest rhythm.
- **A learned beat activation** in place of the onset strength: trained on pajupilli renders with their
  truth, as madmom's network is on annotated recordings. Thousands of pieces can be rendered, with the
  truth exact.
- **The truth's timing layers:** why four pieces' truths sit at another tempo, and the speaking time per
  instrument measured, not fitted.
- **Rubato:** a solo with `-rubato` (the free time) as a test of the path's tempo flexibility; λ trades
  following rubato against staying on one level.
- **For nuotintaja:** beats → quantised note lengths; the eighths' grid for mankeli's vibrato synchrony;
  the brush's circle rate against the tempo.
