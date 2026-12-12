# mankeli: a sound split into its vibrato and its 'sound'

nuotintaja's third separate subproblem (2026-12-12, on the owner's ask). The name means "the mangle": the
waves are pressed flat. It is apart from kaiuton (the room) and kaikukoppa (the instrument's body). In a
chain it comes after both and takes one voice: a solo line, or one line once nuotintaja has separated it.

    sound, vib = mankeli.split(x)        # x: (n, 2), 48 kHz
    x2 = mankeli.rebuild(sound, vib)     # the vibrato put back: x2 ~ x (Zimtohrli 0.001 of the vibrato's own)

`vib` holds what was taken out:
- **cents:** the pitch vibrato per 5 ms, about each note's centre;
- **centre:** the note's centre line, which the sound keeps;
- **am:** the vibrato's loudness and colour, in dB per sixth-octave band and 5 ms.

It can be edited before `rebuild`, for example `2 * cents` and `2 * am` to double the vibrato.

## The truth

pajupilli has a new knob, `PJ_VIB_OUT` (`src/knob.h`: `vibOut()`, default 1), which scales the vibrato's
reach into the sound:
- **Bowed strings:** the hand's cents (`bassinst.cc`).
- **Flutes, reeds, brass:** the breath's pressure (`windplayer.h`, `lead.cc`).
- **Modal fiddles, plucked bass:** (`modalinst.cc`, `bassinst.cc`).

The vibrato's oscillators still turn and draw their random numbers, so 0 plays the same performance
without vibrato. The renders are identical until the first vibrato.

## The test set (`corpus.py`)

10 instruments, played alone and dry:
- **Strings:** violin, viola, cello, double bass.
- **Winds:** flute, oboe, clarinet, alto sax, trumpet, horn.

Each has three drawn 12 s slow lines of long, mostly joined notes; the cello also has Bach's first suite
sarabande. Each piece is rendered `vib` and `flat`. Line A is for tuning; lines B, C and the sarabande are
judged.

pajupilli's director decides where vibrato goes. The clarinet plays none (as it should in classical
music), and some oboe, double bass and horn lines have none either. Those pieces test that mankeli leaves
a vibrato-free sound alone.

## How (`mankeli.py`)

1. **Pitch per 5 ms.** A coarse pitch from a harmonic sum on a 5-cent grid, with the octave below's
   shadow subtracted. It is refined by each harmonic's instantaneous frequency (the phase's advance over
   one sample), weighted by power. Slips over 80 cents from the note's median are read from their
   neighbours, and the curve is low-passed at 14 Hz.
2. **Centre and vibrato.** Notes are runs of voiced frames with no 50-cent step in a 0.2 s median. The
   centre is the median plus the remainder's mean over exactly one local vibrato period; the period comes
   from the remainder's autocorrelation, re-read every 50 ms. A whole period's mean removes a periodic
   vibrato exactly, whatever its shape.
   - The vibrato counts only where it is periodic (an autocorrelation of 0.4 or more at its period) and
     at least 2 cents rms. Elsewhere the pitch is left as it is, fading in and out over 25 ms.
3. **The pitch flattened by warping time.** The output at t reads the input at τ(t), with
   dτ/dt = 2^(−cents/1200). Each partial keeps its ratio to f0, and the noise and attacks go along.
   - Each note's warp is normalised to the note's length, so no time is gained or lost.
   - Reading is 8× upsampled with cubic interpolation.
   - `rebuild` warps back.
4. **The vibrato's loudness and colour.** In the flattened sound, each band's level is set to its mean
   over one vibrato period.
   - Where the pitch's vibrato is too shallow (winds), the period is read from the bands' level wobble.
   - Nothing is corrected within 0.1 s of a 4 dB rise of the whole level (a tongued or rebowed attack).

## The judge (`bench.py`)

- **zr:** the sound's Zimtohrli distance to the vibrato-free truth over the untouched distance (1 untouched,
  0 perfect).
- **left:** the vibrato left in the sound's pitch, 2–12 Hz, against untouched.
- **verr:** the vibrato curve's error against the truth's curve.
- **back:** the rebuild's distance to the input.
- **harm:** the change to a piece played without vibrato.

## Results (2026-12-12, judged pieces)

| zr | violin | viola | cello | double bass | flute | alto sax | trumpet | horn | mean |
|---|---|---|---|---|---|---|---|---|---|
| pitch flattened only | 0.92 | 0.91 | 0.98 | 1.00 | 0.98 | 0.95 | 1.00 | 0.98 | 0.96 |
| **pitch + loudness/colour** | 0.73 | 0.67 | 0.83 | 1.01 | 0.79 | 0.57 | **0.29** | 0.63 | **0.68** |

- **Most of what vibrato does to the sound is the wobble in loudness and colour**, not the pitch. The
  partials sweep through the body's resonances, and the breath pulses. Flattening the pitch alone removes
  about half of the pitch vibrato (left 0.57) but barely moves Zimtohrli. Removing the wobble as well
  brings the mean to 0.68 (trumpet 0.18–0.39, sax 0.34–0.80, viola 0.66–0.69).
- **The rebuild is exact** (back 0.001), and pieces without vibrato are left practically alone
  (harm 0.04, against vibrato distances of 0.5–5).
- **Weak spots:**
  - **The cello's sarabande** (0.89, with only 4% of its pitch vibrato removed): its chords and quick
    figures don't make one clean voice to track.
  - **The double bass** (4 cents deep at 41–100 Hz) is not helped.
  - **The pitch curve** is still about 50% off the truth's: at 2–13 cents depth, the tracker's own
    noise matters.

## Listening

Each line plays the recording, the vibrato removed, the truth without vibrato, and the vibrato doubled
(`rebuild` with twice the vibrato). There are 2 s of silence first, and all four are at one loudness.

    mpv /home/jyrki/pajupilli/listen/1212-mankeli-violin-recording.wav /home/jyrki/pajupilli/listen/1212-mankeli-violin-vibrato-removed.wav /home/jyrki/pajupilli/listen/1212-mankeli-violin-no-vibrato-truth.wav /home/jyrki/pajupilli/listen/1212-mankeli-violin-vibrato-doubled.wav
    mpv /home/jyrki/pajupilli/listen/1212-mankeli-cello-recording.wav /home/jyrki/pajupilli/listen/1212-mankeli-cello-vibrato-removed.wav /home/jyrki/pajupilli/listen/1212-mankeli-cello-no-vibrato-truth.wav /home/jyrki/pajupilli/listen/1212-mankeli-cello-vibrato-doubled.wav
    mpv /home/jyrki/pajupilli/listen/1212-mankeli-trumpet-recording.wav /home/jyrki/pajupilli/listen/1212-mankeli-trumpet-vibrato-removed.wav /home/jyrki/pajupilli/listen/1212-mankeli-trumpet-no-vibrato-truth.wav /home/jyrki/pajupilli/listen/1212-mankeli-trumpet-vibrato-doubled.wav
    mpv /home/jyrki/pajupilli/listen/1212-mankeli-horn-recording.wav /home/jyrki/pajupilli/listen/1212-mankeli-horn-vibrato-removed.wav /home/jyrki/pajupilli/listen/1212-mankeli-horn-no-vibrato-truth.wav /home/jyrki/pajupilli/listen/1212-mankeli-horn-vibrato-doubled.wav

## Second round (2026-12-12): short notes, a tracker across the notes, several voices, the notes' data, synchrony

### Short notes and carried vibrato

Short notes do carry vibrato in pajupilli's renders. The violin's notes under 0.5 s sway 8 cents, the
cello's 8 and the viola's 5.
- **Bowed strings:** the hand's vibrato is timed from the bow stroke, not the note
  (`PJ_STRING_VIB_CARRY`). The wheel keeps turning across a stroke's notes.
- **Flutes, reeds, brass:** the breath's vibrato wheel turns on across notes (`performer.h`).
- **Singers** carry it through joined notes.
- **No carry:** plucked and struck strings, whose vibrato is re-planted per note, if any.

So a short note's vibrato can be read with its neighbours'. The test set has two fast lines per instrument
(`fastA` to tune, `fastB` judged), with notes of 0.2–0.6 s. **leftS** is the pitch vibrato left on notes
under 0.6 s.

### The second tracker (`vibfit.py`, `TRACKER = 'wheel'`)

The rate and phase come from a sinusoid fitted over ±0.3 s across the notes, each note with its own
centre. Each note's depth and centre then come from its own frames, using that phase (sliding over one
period, so a growing vibrato is followed).
- **Notes** are cut by a 75 ms median, or come from known bounds (`split(x, notes=, keys=)`). The rough
  centre is a median inside each note only. With keys known, the pitch is searched within 150 cents of
  the written pitch.
- **Open strings:** on the violin, viola, cello and double bass, a note at an open string's pitch (the
  tuning's offset read from the notes) must have a plainer vibrato to count. Twice the depth and 0.6 of
  its wobble explained, against 0.5 elsewhere: an open string has no finger to shake. A stopped note at
  the same pitch can still vibrate, so it is a stricter test, not a ban.

| all pieces | zr | left | leftS | verr | harm |
|---|---|---|---|---|---|
| each note alone (`ac`) | 0.778 | 0.688 | 0.934 | 0.713 | 0.019 |
| across the notes (`wheel`) | 0.843 | 0.662 | 0.949 | 0.672 | 0.038 |
| **by family** (`ac` for flutes and reeds) | **0.778** | **0.649** | **0.892** | **0.664** | 0.039 |

The tracker across the notes reads the strings' and brass's pitch vibrato better. The flutes and reeds
vibrate 1–3 cents in pitch, mostly in loudness, and each note's own autocorrelation is safer there. With
the instrument known, the family picks the tracker (`BY_FAMILY`). That choice was read off these pieces,
so it is slightly optimistic. Short notes improve least (0.93 → 0.89).

### The loudness and colour predicted from the pitch wobble: lost to the period's mean

I tried two models, fitted per note and band:
- **The phase** (`AMMODE='wheel'`): the level fitted to e·cos φ, e·sin φ, e²·cos 2φ, e²·sin 2φ, where 2φ
  is an overtone crossing a resonance peak.
- **The deviation** (`'curve'`): the level as a cubic of the pitch deviation itself, an overtone sliding
  along a fixed response.

Both lose to plain averaging of each band's level over one vibrato period. On the tuning pieces: period
0.83, phase 0.93–1.29, curve 0.88–1.04 (violin 0.78 against 0.88). The period's mean takes off everything
moving at the vibrato's rate; the models explain only part of it. They are kept as knobs; the default is
the period.

### Several voices (`split_voices`, `duetbench.py`)

`split_voices(x, {voice: [(start, end, key)]}, insts=)` works as follows:
1. Each voice gets a mask of its harmonics' bins (±60 cents of the written pitch); a shared bin goes to
   the nearer harmonic.
2. Each voice is tracked on its mask, then cut again round its own tracked partials (±40 cents, at
   least ±4 bins: the window's main lobe).
3. Each voice is split as one voice, and the flattened voices are added back with the unclaimed rest.
   `rebuild_voices` puts the vibratos back (0.008).

| | synthetic two voices | pajupilli duets (violin+cello, flute+viola, trumpet+horn) |
|---|---|---|
| zr | (the notes' data right: below) | 1.02 (trumpet+horn 0.72–0.91; violin+cello 0.96–1.27) |

Real duets are not yet better than untouched. Each voice's partials are warped in its mask while the
rest of the same partial (leakage, noise, the other voice's share of a shared bin) stays put. Next:
correct each partial's frequency in place in the STFT (a phase vocoder per partial), rather than
time-warping masked pieces and adding them back.

### The notes' vibrato as performance data (`vibdata.py`)

For each note it gives:
- **rate:** Hz;
- **depth:** cents either way;
- **onset:** s to half depth;
- **reach:** s from half to 90% depth;
- **wobble_db:** the loudest band's swing;
- **sync:** `eighth`, `voices`, `both` or none, with the eighths' ratio and phase, and the other voice's
  note and phase lag.

These are written as JSON (`to_json`; the duets' in `work/out/duets/`) and as text for a MusicXML
`<technical><other-technical>` mark, for example `vib 5.9 Hz 15 c +0.23 s [both x2]`
(`to_musicxml_marks`). pajupilli does not yet read vibrato from MusicXML.

**Synchronised** means:
- **to the eighths:** for 4 s across notes, the vibrato turns at a ratio of the eighths (½, 1, 1½, 2, 2½,
  3 or 4 turns an eighth, within 4%) and keeps its phase to them (phase-locking value 0.8 or more);
- **to each other:** two voices for 2 s at rates within 4% with a steady phase difference;
- in both cases only frames whose own phase agrees within 50° count, and a note counts when most of
  its vibrato is locked.

A single note is too short: a near rate looks locked by chance, and the first version marked a third
of pajupilli's notes.

`synctest.py` uses synthetic voices with known plans:
- **0–4 s:** both locked to the eighths and to each other (both);
- **4–8 s:** in phase with each other, not with the beat (voices);
- **8–12 s:** one locked to the eighths, one free.

**Result: 22 of 24 notes right**, the voices alone and mixed. The two misses are the first notes after an
abrupt change of rate and phase: the tracker's ±0.3 s fit carries the old lock into the new note's start.
Rates come out within 0.1–0.2 Hz, depths at 13–15 of 15 cents, and onsets at 0.23 s against 0.225. On
pajupilli's duets almost nothing is marked: its players don't lock to the beat. The one exception is
violin with cello, where the string players lean their rates together on held notes
(`PJ_STRINGS_LISTEN`).

The eighths need the beat: here the score's tempo. nuotintaja has no beat detector yet (below).

## Short bowed notes (2026-12-12, on the owner's "the vibrato removal is not complete for viola")

The viola's short notes (0.3–0.4 s) kept nearly all their vibrato. There were three causes:
- **The finger's slide into the note** (and the attack's tracker spike) counted as part of the note, which
  threw the local fit off by up to ±170 cents.
- **The across-notes phase scored low round a short note,** so the gate closed, though the note's own
  vibrato was plain.
- **The running-median centre** followed the vibrato itself near a short note's ends.

The fixes:
- **GLIDE (40 c), GLIDEHOLD and GLIDEEND trim the slides out of the fit.** A slide lasts until the pitch
  stays within 40 cents of the note's median for 40 ms, and the slide out begins 40 ms before it leaves
  the band.
- **OWNSOLO (0.65) lets a note through whose own frames the wheel's phase explains well.** A bowed
  vibrato is restarted with the stroke.
- **For notes under 0.6 s (SHORTMED), a straight-line centre.** Plus the note's own sinusoid (SHORTFIT:
  the rate scanned within 25% of the wheel's, with a line under it). It is used where it explains the
  note better than the wheel and passes stricter gates (SHORTEV 0.6, 1.5× the least depth).

GLIDE and OWNSOLO apply to the violin, viola and cello; the short fit to the violin and viola only. On
the cello and double bass the low partials' pitch over 0.4 s is too rough, and the fit took the noise for
vibrato. The trumpet and double bass got false vibrato from GLIDE and OWNSOLO.

| bench, all instruments | zr | left | leftS | verr | harm |
|---|---|---|---|---|---|
| before | 0.768 | 0.620 | 0.859 | 0.650 | 0.043 |
| after | 0.769 | **0.604** | **0.829** | **0.636** | 0.043 |

The violin's and viola's fast pieces lose much more: leftS 0.67 → 0.47 and 0.65 → 0.44. One viola note of
0.41 s drops from 14 cents left to 6 of 15.

**In the chain (ketju) it barely shows:** the viola goes from 0.845 to 0.839 left. Warping the chain's signal
by the exact vibrato curve still leaves 0.80–0.89 of the vibrato, against 0.2 on the clean signal. The hall's
residue after kaiuton carries each note's vibrato from tens to hundreds of ms ago, and no time-warp by the
current curve flattens it. See ketju's README.

## Next

- **A beat detector for nuotintaja** (the eighths' grid for the synchrony, and the rhythm for the notation).
- **Several voices by a phase vocoder per partial** (above).
- **The pitch track.** A tracker that follows the vibrato's phase, fitting a sinusoid's rate, phase and
  depth over each period, rather than frame by frame.
- **Loudness and colour learned.** The level wobble predicted from the pitch wobble (the body's response at
  each partial's frequency), not only averaged away.
- **Polyphony.** Per voice, on nuotintaja's notes: the warp per partial (a phase vocoder) instead of one
  time warp.
- **For nuotintaja itself.** The vibrato's rate, depth and onset per note, read off `vib`, as
  performance data for the score and for pajupilli's renders.
