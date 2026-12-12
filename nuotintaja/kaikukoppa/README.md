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

| | violin <1k / 1-4k / >4k | viola | cello | double bass | Zimtohrli to the truth (mean) |
|---|---|---|---|---|---|
| untouched (kaiuton's output) | +0.7 / +1.1 / −0.6 | −3.1 / +0.8 / −3.6 | −0.5 / −0.3 / −1.2 | −1.0 / −0.4 / +3.8 | 0.0108 |
| the fixed inverse (eq or wiener) | +1.5 / +1.7 / −0.9 | **+5.5** / +1.1 / −3.6 | **+3.4** / −0.3 / −0.3 | −0.9 / −0.9 / +0.9 | 0.0107 |
| the cascade (fixed, then learned; was ketju's) | +2.7 / +1.5 / −0.9 | **+4.3** / +1.0 / −3.2 | **+3.3** / −0.7 / −0.9 | −0.8 / −0.6 / +1.4 | 0.0100 |
| **the learned gain alone** (now ketju's) | +2.0 / +1.7 / +0.3 | −0.5 / +0.7 / −2.2 | +1.6 / −0.2 / −0.2 | −0.8 / −0.8 / +3.8 | 0.0101 |

The ear was right. The fixed inverse divides out the body's long-term resonances, but at a note's start they have not
yet rung up: the start is boosted by what the sustain needed cut, 3-5 dB too strong under 1 kHz on viola and cello.
Smoothing the learned gain in time (1-12 frames) changes nothing; letting the fixed inverse in after each onset
(ramped over 50 or 120 ms) neither. The learned gain alone, whose features see the slopes around each cell, keeps the
attacks within about 2 dB at the same Zimtohrli, so ketju now takes it (`KETJU_BODYCASCADE=1` for the old cascade).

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
