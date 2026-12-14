# kaikukoppa: the instrument's own body taken off

nuotintaja's second separate subproblem (2026-12-12, on the owner's ask). A cello, a double bass, a piano or a
guitar puts its body's resonances under every note: the boom of the air mode, the body's peaks, the board's
ring. kaikukoppa ("the sound box") learns to take them off, leaving what the strings give the body.

It is separate from kaiuton (the room's removal). kaiuton knows rooms; kaikukoppa knows instruments. In a chain,
kaiuton comes first and kaikukoppa takes its output. Each has its own test set, judge and methods.
kaikukoppa borrows only kaiuton's MIDI tools (`write_midi`, `cut_midi`, loaded by path).

The instruments with a sound board or a resonator box, and the order of work, are in `INSTRUMENTS.md`.

## The truth: the strings' signal from one performance

pajupilli has a new knob, `PJ_BODY_OUT` (`src/knob.h`: `bodyOut()`). With it, an instrument sends out what its
strings give the body instead of what the body radiates. The body still steps and stays coupled to the strings,
so the performance is the same. Per family:

| family | the strings' signal | file |
|---|---|---|
| violin, viola, cello, double bass | the strings' sideways pull on the bridge (before the bridge), ×0.15; no dipoles, beam or felt-bank EQ | `bass.cc`, `bass.h`, `bassinst.cc` |
| pianos, harpsichords, dulcimer | the sum of the strings' forces on the board (the case's knocks left out); no voicing EQ, no honky-tonk case; the action's knocks kept | `piano.cc`, `pianoinst.cc` |
| harp | the strings' pull across the board, ×0.55 | `harp.cc` |
| nylon and steel guitars | the strings' pull towards the top, ×0.4; the pick's click kept (it is not through the body); the sleep test reads the body as it is | `guitar.cc` |
| koto, banjo, sitar, shamisen, kalimba, the fiddle (modal) | the force on the bridge, ×0.3 | `modal.cc` |

The scales put the strings' signal near the body's level: from −11 dB (violin) to +15 dB (kalimba) before.

One caveat. In a room, winds and drums hear the source signal through the room. So in a mixed band with a
room, they would hear the substituted signal and could play slightly differently. kaikukoppa's test set
plays each instrument alone and dry (`-room dry`), where the performance is exactly the same.

## The test set (`corpus.py`)

12 instruments, 12 s pieces, each rendered as `body` and `strings`:
- **Bowed:** violin, viola, cello, double bass.
- **Plucked and struck:** piano, nylon guitar, steel guitar, harp, harpsichord, dulcimer, koto, banjo.

The pieces:
- **To learn from:** a chromatic `scale` (soft and loud, short and long), and `lineA`, a drawn melodic
  line with chords where the instrument has them (numpy's default_rng, a seed per instrument and piece).
- **To judge on:** `lineB` (another draw), plus Bach's first cello suite prelude on the cello and on the
  viola (its viola file asks for a cello; the program is set to the instrument).

## The judge (`judge.py`, `bench.py`)

- **zr:** Zimtohrli to the strings' truth over the untouched body sound's: 1 untouched, 0 perfect.
- **colour:** the long-term spectrum's error in dB, i.e. the body's fixed peaks and dips.
- **lsd:** the log-spectral distance.
- **ring:** the energy where the truth has fallen silent but the body sound has not, against untouched.

`python3 bench.py NAME METHOD knob=value ... [--inst a,b] [--save]` fits each instrument on its learning
pieces and judges it on the others.

## Methods (`methods.py`) and results (2026-12-12)

- **eq:** each instrument's long-term spectra, strings over body, per bin (a twelfth of an octave), applied
  as a zero-phase gain. This takes the body's peaks and dips, not its ringing.
- **wiener:** a complex filter per STFT bin over the frames around each one (2048/512; 4 frames back, 2
  ahead; ridge 0.01), least squares over the learning pairs. It can undo the ringing.
- **auto:** each candidate fitted on the scale and judged on line A (never on the judged pieces); the
  better one refitted on both.

zr on the judged pieces:

| | violin | viola | cello | double bass | nylon | steel | banjo | koto | harp | piano | harpsichord | dulcimer | mean |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| eq | 0.44 | 0.42 | 0.58 | 0.60 | 0.42 | 0.55 | 0.17 | 0.49 | 0.77 | 0.91 | 1.06 | 1.10 | |
| wiener (4 back) | 0.47 | 0.67 | 0.56 | 0.61 | 0.36 | 0.93 | 0.11 | 0.72 | 0.87 | | | | |
| **auto** | 0.44 | 0.42 | 0.56 | 0.61 | 0.36 | 0.55 | 0.11 | 0.49 | 0.77 | 0.91 | 1.06 | 1.10 | **0.60** |

On real music, Bach's prelude: the cello 0.63 and the viola 0.53. The colour error falls from 9.1 dB
untouched to 2.7. The body's ring where the strings have stopped is 3.3 dB lower (the cello 4.6–5.6, the
guitar 8.4).

- **Where one bridge drives the body,** a fixed filter learned from one scale and one line takes most of
  the body off music it never saw. That covers the bowed family, the guitars, the banjo and the koto.
  The supervised filter's ringing removal wins on the cello, the nylon guitar and the banjo (0.11).
- **The steel guitar's pick click** goes to the output unchanged in both renders and breaks the filter
  (0.93); the EQ is safe there.
- **The pianos, harpsichord, dulcimer and harp do not yield to one filter.** Every key drives the board at
  its own place, so the board's response depends on the key. The piano's EQ fitted on the scale makes the
  judged line's colour worse (5.2 → 7.6 dB). These need an inverse that knows which keys sound.

### The boards: knowing the keys, and a learned gain

- **The ceiling.** The truth's own gain per bin, allowed to boost as well as cut, takes the judged line
  to zr 0.07 (piano), 0.11 (harpsichord), 0.08 (cello) and 0.03 (violin) at 2048/512. At 8192 it is
  0.24 (piano). Per band at 10 ms, a twelfth of an octave keeps 0.04–0.37 for every instrument, the boards
  included. The body's inverse must change in time, and it need not be finer than a twelfth of an octave.
- **`keyeq`** (`keyeq.py`): the gain at each key's partials, learned where that key sounds alone and used
  where it sounds (the notes known, from the scores). It does not help: zr 1.20 over the four boards,
  0.86 against the EQ's 0.89 even on its own learning piece. Two pieces disagree by up to 5 dB on one
  key's partial. A fixed gain per key is not the board's inverse.
- **`learned`** (`learned.py`): one gain model for all 12 instruments, the instrument known (nuotintaja
  names it). It works per twelfth of an octave and 10 ms, with 37 features of the body sound: the
  levels, 14 spectral neighbours up to two octaves away, the slopes 10–640 ms back and forward, the
  frequency and the instrument. It uses gradient-boosted trees, trained on every instrument's learning
  pieces. The target is the strings' level over the body's, at one loudness, ±30 dB.
- **`learned cascade=True`**: the fixed inverse (`auto`) first, then a gain learned on what it leaves
  (`work/learned_cascade.pkl`).

| zr | violin | viola | cello | double bass | nylon | steel | banjo | koto | harp | piano | harpsichord | dulcimer | mean |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| auto | 0.44 | 0.42 | 0.56 | 0.61 | 0.36 | 0.55 | 0.11 | 0.49 | 0.77 | 0.91 | 1.06 | 1.10 | 0.60 |
| learned | 0.41 | 0.42 | 0.64 | 0.67 | 0.42 | 0.63 | 0.42 | 0.54 | **0.66** | **0.67** | **0.85** | **0.82** | 0.59 |
| **cascade** | **0.36** | **0.33** | **0.48** | **0.44** | **0.21** | **0.41** | **0.06** | **0.24** | 0.75 | 0.82 | 0.87 | 0.85 | **0.47** |

- **Where one bridge drives the body, the cascade wins:** the fixed inverse takes the body's peaks and
  ring, and the learned gain the rest. The bowed family comes to 0.33–0.48 (Bach's prelude: the cello 0.63 with `auto`, 0.55 with the cascade; the viola 0.53 and 0.42), the guitars to 0.21 and 0.41, the koto to
  0.24, the banjo to 0.06. The colour error falls from 9.1 dB to 2.4, and the ring where the strings
  have stopped is 4.7 dB lower.
- **The boards are best with the learned gain alone:** piano 0.67, harp 0.66, dulcimer 0.82,
  harpsichord 0.85. Their fixed inverse is wrong for most keys, and the cascade inherits that.
- **By family** (single bridge: the cascade; boards: the learned gain), the mean is **0.46**. The
  family rule was read from the judged pieces, so it is slightly optimistic.

Listening (2 s of silence first; the outputs at the body sound's loudness; each as heard, with the body
removed, and the strings' truth). The cascade is used on the cello, viola, violin and nylon guitar, the
learned gain on the piano:

    mpv /home/jyrki/pajupilli/listen/1212-kaikukoppa-cello-body.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-cello-body-removed.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-cello-strings-truth.wav
    mpv /home/jyrki/pajupilli/listen/1212-kaikukoppa-viola-body.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-viola-body-removed.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-viola-strings-truth.wav
    mpv /home/jyrki/pajupilli/listen/1212-kaikukoppa-violin-body.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-violin-body-removed.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-violin-strings-truth.wav
    mpv /home/jyrki/pajupilli/listen/1212-kaikukoppa-nylon-body.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-nylon-body-removed.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-nylon-strings-truth.wav
    mpv /home/jyrki/pajupilli/listen/1212-kaikukoppa-piano-body.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-piano-body-removed.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-piano-strings-truth.wav

## Next

- **The boards.** Their learned gain at 0.66–0.85, against a ceiling of 0.07–0.34: more learning music
  (a scale and one line are all each instrument has), and the board's two-stage decay as a feature.
- **Mixes.** In an ensemble each instrument's body is under its own notes. Per bin, the inverse of the
  instrument whose partials dominate there, as nuotintaja names them.
- **The chain.** kaiuton's output into kaikukoppa: a body test set rendered in rooms, judged against the
  strings with the room gone.
- **The rest of the list:** sitar, shamisen, kalimba, the archtop, erhu-like skins.

## The attack: the fixed inverse sharpens it (2026-12-12)

The owner heard kaikukoppa as too active, sharpening the signal and above all a note's first transient. Measured on
ketju's room-removed bowed lines (`lineB`, `lineC`, `fastB` in the hall): a note's first 50 ms against its next 200 ms,
in dB, the output's minus the strings' truth's:

| | violin <1k / 1-4k / >4k | viola | cello | double bass | Zimtohrli to the truth, levels matched (mean) |
|---|---|---|---|---|---|
| untouched (kaiuton's output) | +0.7 / +1.1 / −0.6 | −3.1 / +0.8 / −3.6 | −0.5 / −0.3 / −1.2 | −1.0 / −0.4 / +3.8 | 0.0141 |
| the fixed inverse (eq or wiener) | +1.5 / +1.7 / −0.9 | **+5.5** / +1.1 / −3.6 | **+3.4** / −0.3 / −0.3 | −0.9 / −0.9 / +0.9 | |
| the cascade (fixed, then learned; was ketju's) | +2.7 / +1.5 / −0.9 | **+4.3** / +1.0 / −3.2 | **+3.3** / −0.7 / −0.9 | −0.8 / −0.6 / +1.4 | 0.0131 |
| **the learned gain alone** (now ketju's) | +2.0 / +1.7 / +0.3 | −0.5 / +0.7 / −2.2 | +1.6 / −0.2 / −0.2 | −0.8 / −0.8 / +3.8 | 0.0136 |

The ear was right. The fixed inverse divides out the body's long-term resonances, but at a note's start they have not
yet rung up: the start is boosted by what the sustain needed cut, 3-5 dB too strong under 1 kHz on viola and cello.
Smoothing the learned gain in time (1-12 frames) changes nothing; letting the fixed inverse in after each onset
(ramped over 50 or 120 ms) neither. The learned gain alone, whose features see the slopes around each cell, keeps the
attacks within about 2 dB, so ketju now takes it (`KETJU_BODYCASCADE=1` for the old cascade). The owner heard the
new one as better on viola and cello (2026-12-12).

Zimtohrli, levels matched, per instrument (untouched / cascade / learned alone): violin 0.0128 / 0.0138 / **0.0117**,
viola 0.0141 / 0.0115 / **0.0109**, cello 0.0144 / **0.0143** / 0.0163, double bass 0.0150 / **0.0127** / 0.0156.
On the listening files (line B in the hall, stereo): viola 0.0091 → 0.0082, cello 0.0079 → 0.0079. So Zimtohrli
agrees with the ear on violin and viola but not on cello and double bass, where the learned gain alone leaves more of
the body's colour on (the cascade's fixed inverse takes the long-term peaks off) and Zimtohrli weighs that over the
attacks. The way forward is to keep the fixed inverse's colour work without its attack boost.

Listening (viola and cello line B, the strings' truth, the old cascade, the learned gain alone; the line from 1.5 s):

    mpv /home/jyrki/pajupilli/listen/1212-kaikukoppa-viola-strings-truth.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-viola-body-removed-old.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-viola-body-removed-new.wav
    mpv /home/jyrki/pajupilli/listen/1212-kaikukoppa-cello-strings-truth.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-cello-body-removed-old.wav /home/jyrki/pajupilli/listen/1212-kaikukoppa-cello-body-removed-new.wav

### The body names the instrument

Each instrument's fixed inverse is also a fingerprint: its body's peaks and dips at fixed frequencies. On kierros'
single-instrument rounds (in the small hall, never seen by kaikukoppa), every one of the 12 instruments' `eq` inverses
was applied and the one leaving the flattest long-term spectrum (the deviation from its own octave-smoothed curve,
100 Hz-8 kHz) taken: right for cello, double bass, harp, nylon, steel, viola; second for harpsichord and piano; fourth
for violin (7 of 9 first, 8 in the top two). kierros' transcriber uses the same principle for all its instruments: an
instrument must explain each note with one key's own sound (`kierros/README.md`).

## The body rings up slower at low frequencies (2026-12-13)

The owner's question: does the low end start later and last longer, and can a few parameters model it? Measured on
the learning and judged pairs with time-domain third-octave filters (the same on body and strings, so their delay
cancels), the body over the strings in dB after clean onsets, fitted `D(t) = Dinf + A exp(-t / tau)` per band:

- In the lowest bands the body gives 5-20 dB less in the first 0-10 ms than over the long term. Median build-up times
  over the instruments: 52 ms at 100 Hz, 38 at 125, 21 at 160, 18 at 200, then 10-16 ms from 250 Hz up.
- Plucked instruments ring on after the strings fade: 60-250 Hz up 15-30 dB on guitars, harp, harpsichord, dulcimer.
- Below about 90 Hz the gap is not a build-up (20-47 dB, no time constant within 200 ms): the box does not resonate
  there, it just radiates little. A correction leaves it alone.

| model of tau (90 Hz-1.7 kHz, weighted by the gap) | parameters | error (factor) |
|---|---|---|
| `tau = 5.9 periods` (linear in the wave length) | 1 | x2.09 |
| `tau = 10.4 ms (1000 Hz / f)^0.57` | 2 | x1.88 |
| `tau = 10.5 ms + 3.4 periods` | 2 | x2.02 |

The power law is the conservative one: 39 ms at 100 Hz (the wave length's 59), 23 at 250, 12 at 800.

The correction tried (`tvinv`): each STFT bin (2048/240) as a direct part plus a resonant part of share m following
the strings' envelope with this tau, undone recursively, `s[n] = (b[n] - m rho r[n-1]) / (1 - m rho)`, never under a
quarter of b, nothing under 90 Hz. zr on the judged pieces (1 untouched):

| | learned alone | tvinv then learned | tvinv alone, m 0.5 | m 0.8 |
|---|---|---|---|---|
| mean of 12 | **0.594** | 0.631 | 1.009 | 1.026 |

and in ketju (bowed, in the hall) it changes nothing (0.0136-0.0138 against 0.0136). A single tau(f) for all
instruments is too coarse to undo; the learned gain, which sees each cell's slopes, already takes most of it. The
same idea as data: the learned model given onset clocks (`CLOCK=1`: frames since the last onset, since the band's own
rise and fall, until the next onset), below.

zr with the clocks (`work/learned_clock.pkl`; `CLOCK=1 python3 learned.py train`), against the learned gain without:

| | violin | viola | cello | double bass | piano | nylon | steel | harp | harpsichord | dulcimer | koto | banjo | mean |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| learned | 0.409 | 0.421 | 0.635 | 0.666 | 0.668 | 0.415 | 0.629 | 0.657 | 0.852 | 0.823 | 0.543 | 0.416 | 0.594 |
| with clocks | 0.397 | 0.420 | 0.624 | 0.627 | 0.706 | 0.398 | 0.611 | 0.797 | 0.872 | 0.824 | 0.521 | 0.432 | 0.602 |

Better on 7 of 12 (the double bass most, 6 %), worse on the harp (21 %) and piano; in ketju (bowed, in the hall)
the same, 0.0136, attacks within 0.3 dB of before. Not taken: too small and mixed to risk. The build-up is real and
measured, but the learned gain without clocks already follows it, and neither a shared tau(f) nor explicit clocks add
a safe gain.

### The resonance's strength per instrument (2026-12-13)

The owner asked whether kaikukoppa models the resonance's intensity, guessing the harp has almost none (the string
rings, the box hardly adds bass), so its C could be 0. A forward model per instrument, fitted on the learning pairs
(third-octave bands, 5 ms frames, 100 Hz-8 kHz): `body = g(f) [(1 - m) strings + m r]`, `r` the strings' envelope
smoothed with `tau(f) = tau250 (250 Hz / f)^C`:

| | C | tau at 250 Hz | m | error | without the resonance |
|---|---|---|---|---|---|
| violin | 0 | 10 ms | 0.35 | 0.338 | 0.349 (−3 %) |
| viola | 0.75 | 40 | 0.35 | 0.290 | 0.310 (−6 %) |
| cello | 0.25 | 20 | 0.85 | 0.506 | 0.558 (−9 %) |
| double bass | 0.5 | 80 | 0.35 | 0.508 | 0.542 (−6 %) |
| piano | 0.25 | 10 | 0.7 | 0.366 | 0.381 (−4 %) |
| nylon | 0.75 | 40 | 0.7 | 0.476 | 0.719 (−34 %) |
| steel | 1 | 40 | 0.7 | 0.261 | 0.490 (−47 %) |
| harp | 0.25 | 20 | 0.85 | 0.419 | 0.570 (−27 %) |
| harpsichord | 0.75 | 20 | 0.7 | 0.288 | 0.377 (−24 %) |
| dulcimer | 1 | 40 | 0.85 | 0.287 | 0.435 (−34 %) |
| koto | 1 | 40 | 0.85 | 0.403 | 0.682 (−41 %) |
| banjo | 0 | 5 | 0.2 | 0.174 | 0.176 (−1 %) |

The resonance explains plucked instruments' bodies well (24-47 %), the bowed ones little (the bow keeps feeding the
body). The banjo's head needs none. pajupilli's harp, against the guess, lags its strings strongly (m 0.85), but with
little frequency dependency (C 0.25).

Undone with each instrument's own values (zr on the judged pieces, 1 untouched):

| | violin | viola | cello | double bass | piano | nylon | steel | harp | harpsichord | dulcimer | koto | banjo | mean |
|---|---|---|---|---|---|---|---|---|---|---|---|---|---|
| learned (now) | 0.409 | 0.421 | 0.635 | 0.666 | 0.668 | 0.415 | 0.629 | 0.657 | 0.852 | 0.823 | 0.543 | 0.416 | **0.594** |
| resonance undone alone | 0.977 | 1.020 | 1.012 | 0.988 | 0.971 | 0.764 | 0.944 | 1.204 | 0.952 | 0.991 | 1.010 | 1.008 | 0.987 |
| undone, then learned | 0.404 | 0.430 | 0.650 | 0.723 | 0.654 | 0.492 | 0.581 | 1.147 | 0.905 | 0.826 | 0.782 | 0.422 | 0.668 |
| half undone, then learned | 0.398 | 0.420 | 0.636 | 0.687 | 0.649 | 0.435 | 0.576 | 0.835 | 0.876 | 0.823 | 0.567 | 0.418 | 0.610 |

The forward model fits, but its inverse does not carry over. Undoing a strong smoothing (m 0.85) sharpens every attack
by up to 1/(1 − m rho) (16 dB), the same overdoing the fixed inverse had. Only steel (0.629 → 0.576) and piano gain.
Not taken.

### pajupilli's own bodies measured as systems (2026-12-13)

The owner asked whether candidate parametrizations can be learned from pajupilli's own instruments. Their bodies are
built from parts (the bowed: body modes, low neck modes, an upper bank, f-hole plugs, a stage chain), too many paths
to read from the code. So each body was measured as a system on its learning pairs: `H(f) = <B S*> / <|S|^2>` (16384
points, both channels), its coherence (how much of the body sound is one linear path from the strings), its
resonances (peaks 6 dB proud, Q from the half-power width, 80 Hz-6 kHz), and a law `Q = Q250 (f/250)^g`, so that the
ring time `tau = Q / (pi f)` goes as `(250/f)^C` with `C = 1 - g` (scratch `bodyid2.py`):

| | coherence | resonances | Q at 250 Hz | C | tau at 250 Hz |
|---|---|---|---|---|---|
| violin | 0.80 | 43 | 10.0 | 0.36 | 12.8 ms |
| viola | 0.84 | 55 | 11.8 | 0.30 | 15.0 |
| cello | 0.79 | 72 | 15.1 | 0.38 | 19.2 |
| double bass | 0.55 | 107 | 19.0 | 0.56 | 24.2 |
| piano | 0.47 | 191 | 23.0 | 0.20 | 29.3 |
| steel | 0.94 | 140 | 14.4 | 0.11 | 18.3 |
| harp | 0.69 | 92 | 21.7 | 0.34 | 27.7 |
| harpsichord | 0.52 | 194 | 13.4 | −0.02 | 17.1 |
| dulcimer | 0.84 | 135 | 13.0 | 0.13 | 16.5 |
| nylon, koto, banjo | 0.94, 0.81, 0.95 | 58, 42, 23 | | (no clean law: 1.4, 2.4, 4.0) | |

- The bowed family agrees: C 0.3-0.4 (Q rising about as f^0.65), tau at 250 Hz 13-19 ms growing with the size.
  This matches the build-up measured from onsets (C 0.57 pooled, 22 ms at 250 Hz).
- Harp: C 0.34. The ring time hardly depends on frequency, as the owner guessed.
- Low coherence (piano 0.47, harpsichord 0.52, double bass 0.55): the body is not one linear path from the strings'
  summed signal (many strings at different points of the board). A single inverse is weakest there, as zr shows.
- Nylon, koto and banjo: too few clean peaks, or the peaks are the line's own harmonics. A designed sweep is needed.

What this gives kaikukoppa: per instrument a compact list of resonances (f, Q, gain) and its C. These are candidates:
- a prior for a conservative inverse that undoes only part of the high-Q modes;
- a fingerprint for naming the instrument (kierros' choice).

The existing `wiener` method is the full version of the same estimate. A designed excitation (an impulse or sweep
through PJ_BODY_OUT's path in pajupilli) would measure the bodies cleanly, without the lines' harmonics.

### The click: pajupilli's bodies measured directly (2026-12-13)

On the owner's ask, every resonance body in pajupilli now takes a test click (`Tube::testClick`, `src/tube.h`):
an impulse where the strings drive the body, at the bridge's centre where there is a choice.

| family | where | file |
|---|---|---|
| violin, viola, cello, double bass | sideways on the bridge's top (as PJ_BRIDGE_PROBE) | `bass.h`, `bass.cc`, `bassinst.h` |
| nylon, steel guitar | the bridge, towards the top (the strings' one input) | `guitar.h`, `guitar.cc`, `guitarinst.h` |
| harp | the board at the middle string's point | `harp.h`, `harp.cc`, `harpinst.h` |
| pianos, harpsichord, dulcimer | the board at middle C's bridge point (the existing test force) | `piano.cc`, `pianoinst.h` |
| koto, banjo, the modal plucked | the bridge force | `modalinst.h` |

`pajupilli -inst NAME -bodyclick -secs 3 -o OUT.wav`: 0.25 s of quiet, an impulse of 1e-3 N s, the body ringing,
mono, dry. With `PJ_BODY_OUT=1` the same run gives the click as the strings' signal (each family's click goes into the
very signal PJ_BODY_OUT reads), so `H = Y / X` is the body's response in kaikukoppa's units. Every path is guarded by
a click waiting, so renders are unchanged. Files: `work/click/NAME_b0.wav` (the body) and `_b1.wav` (the input);
`clickmodes.py` reads them into `work/click/modes.json` (resonances f, Q, gain; the ring time per third octave from the
response's energy decay; the laws).

| | resonances | Q law (peaks) | C (peaks) | tau at 250 Hz (decay) | C (decay) | tau at 100 / 250 / 1k / 4k Hz |
|---|---|---|---|---|---|---|
| violin | 11 | 27 (f/250)^−0.24 | 1.24 | 15 ms | 0.61 | 17 / 8 / 11 / 2 |
| viola | 25 | 240 (f/250)^−0.98 | 1.98 | 63 | 0.49 | 17 / 118 / 101 / 18 |
| cello | 26 | 83 (f/250)^−0.30 | 1.30 | 120 | 1.31 | 167 / 69 / 24 / 2 |
| double bass | 25 | 43 (f/250)^−0.08 | 1.08 | 79 | 1.35 | 421 / 45 / 22 / 2 |
| grand piano | 7 | 2.3 (f/250)^0.61 | 0.39 | 8 | 0.35 | 13 / 6 / 3 / 2 |
| nylon | 21 | 31 (f/250)^−0.01 | 1.01 | 12 | 0.81 | 12 / 8 / 8 / 0 |
| steel | 25 | 23 (f/250)^0.19 | 0.81 | 13 | 0.38 | 14 / 8 / 10 / 4 |
| harp | 25 | 64 (f/250)^0.07 | 0.93 | 197 | 1.54 | 499 / 570 / 15 / 1 |
| harpsichord | 8 | 9.8 (f/250)^−0.03 | 1.03 | 14 | 1.01 | 25 / 19 / 3 / 1 |
| dulcimer | 42 | 177 (f/250)^−0.35 | 1.35 | 255 | 1.79 | 107 / 368 / 147 / 2 |
| koto | 9 | 39 (f/250)^−0.06 | 1.06 | 8 | 1.02 | 14 / 7 / 3 / 0 |
| banjo | 9 | 31 (f/250)^0.45 | 0.55 | 10 | 0.86 | 17 / 7 / 12 / 0 |

- Measured cleanly, most bodies' resonances have a Q near constant with frequency (the peaks' C about 1): the ring
  time goes as the wave length, as the owner first proposed. The decay-based C is 0.35-1.8, scattered.
- The music-based estimates (from the lines, above) gave smaller C (0.1-0.6). There the strings feed the body all the
  time, and the line's harmonics stand in for resonances, so the clean click is the better reference.
- The click excites the open strings too (they stay coupled), so the long tails of harp (0.5 s under 250 Hz) and
  dulcimer (0.37 s) include strings ringing along. Their input file carries the same strings' pull, so H divides it
  out only as far as the body is linear and the strings are one input.
- The piano's peak picking finds only 7 resonances (its board's modes overlap). Its decay-based numbers are the useful
  ones (6 ms at 250 Hz: a heavily damped board).

## The resonances measured from the click, undone (2026-12-13)

`modal.py`: each body's resonances measured from pajupilli's test click (`clickmodes.py`'s renders): H = Y X* /
(|X|^2 + eps), its level smoothed at a constant Q of 600, against a baseline that is a straight line in log frequency
fitted over 2/3 octave without the points over 0.5 dB above it or 3 dB under (a running median is lifted by the
resonance's own skirt on a tilt; a notch pulls a plain fit down); peaks 4 dB over it, 3 dB proud of their own
surroundings, 90 Hz-6 kHz, Q 2-150 (a higher Q is a string's), a weaker one within f0/Q of a stronger and 6 dB under
it taken as its skirt. Each resonance is RBJ's peaking filter (Q from the width at half its gain in dB); its exact
inverse is the same filter cutting: minimum phase, causal, and it undoes the ring with the resonance's own time
Q/(pi f0). frac of each resonance's gain is cut (at most 12 dB), then the learned gain runs.

zr on the judged pieces (1 untouched; level-matched Zimtohrli):

| | learned alone | undo 0.5 alone | 0.25 then learned | **0.5 then learned** | 0.75 | 1 | guided 0.5 |
|---|---|---|---|---|---|---|---|
| mean of 12 | 0.594 | 0.863 | 0.556 | **0.542** | 0.549 | 0.558 | 1.090 |

0.5 is better than learned alone on 11 of 12 (violin 0.409 -> 0.345, viola 0.421 -> 0.381, cello 0.635 -> 0.592,
double bass 0.666 -> 0.612, nylon 0.415 -> 0.303; dulcimer 0.823 -> 0.841 the one worse). The two complement each
other: the undo alone is worse than the learned gain, the learned gain cannot model each resonance's exact ring.

**No regularization at the note's start.** The owner's worry: undoing a build-up divides by an envelope that is 0 when
a note starts. True for the envelope inverse tried before (`tvinv`) and for a ratio per cell; not for this one: the
cut filter's own correction starts at 0 and builds up with the resonance's time, and its direct path keeps gain 1.
The guided variant (the undo faded in after each note start found from the band over 2 kHz, over each resonance's
own Q/(pi f0)) counts the build-up twice: worse in the synthetic tests in every window even with the resonance 8 %
off and Q x2 (`test_linear_inverse_needs_no_buildup_weight`), and 1.090 on the pieces.

In ketju (bowed, in the hall; `KETJU_BODYMODAL`, default 0.5 since this): chain 0.895 -> 0.885, the body stage on its
own truth 0.923 -> 0.890 (cello 1.224 -> 1.179, double bass 1.036 -> 0.972; violin and viola within 0.006); the
attack's excess over the strings' truth under 1 kHz (first 25 ms over the next 100 ms): viola +4.1 -> +1.1 dB, cello
+3.3 -> +1.6, violin +2.5 -> +1.7, double bass -0.6 -> -0.3. Vibrato left after mankeli 1.088 -> 1.111 (viola 0.745 ->
0.903), its pitch error 0.931 -> 0.922.

(ketju's default outputs had bare names until now and were reused when newer than their input: the cascade's outputs
of 12-12 were judged as the learned gain alone's after 23:03 that day. Every body output's name now carries the body
stage's configuration; `ketju/test_chain.py`.)

Listening: `listen/1213-kaikukoppa-{viola,cello}-{learned,resonances-learned,strings-truth}.wav`.
Tests: `python3 -m pytest -q test_modal.py` (36, synthetic only, about a second).
