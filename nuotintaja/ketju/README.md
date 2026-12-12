# ketju: the chain, room → body → vibrato

On the owner's question (2026-12-12): do the separate stages work together, first the room removed (kaiuton),
then the instrument's resonance box (kaikukoppa), then the vibrato (mankeli)?

`chain.py` renders one performance four ways, so each stage has its exact truth:

| | room | body | vibrato | |
|---|---|---|---|---|
| in | the hall | as heard | yes | the recording |
| T1 | early part only (`PJ_ROOM_OUT 3`) | as heard | yes | kaiuton's truth |
| T2 | early part only | the strings' signal (`PJ_BODY_OUT 1`) | yes | kaikukoppa's truth |
| T3 | early part only | the strings' signal | none (`PJ_VIB_OUT 0`) | mankeli's truth |

The test material:
- **Instruments:** violin, viola, cello and double bass.
- **Pieces:** mankeli's drawn lines (lineB, lineC, fastB), which none of the stages trained on.
- **Rooms:** hall, and a 1.3 s hall.
- **Renders:** all by one snapshot of pajupilli (`work/pajupilli.snapshot`), since another session was
  rebuilding the binary meanwhile.

Each stage runs as its own final form:
- kaiuton: the 6-room learned gain, smoothed over 80 ms;
- kaikukoppa: the per-instrument cascade;
- mankeli: the tracker chosen by family, with the period-mean loudness step.

Each runs in its own process and directory.

## Results (Zimtohrli to each stage's truth over its input's; 1 untouched)

| | in the chain | the stage alone, fed its exact input |
|---|---|---|
| room (kaiuton) | 0.98 | (the same) |
| body (kaikukoppa) | 0.95 | 0.86 |
| vibrato (mankeli) | 0.96 | 0.82 |
| **the whole chain, to T3** | **0.88** (viola 0.67, double bass 0.89, cello 0.97, violin 0.99) | |

mankeli's vibrato curve's error (against the truths' curve T2 − T3) when reading from each signal:

| reading from | in | T1 (room ideal) | kaiuton's output | kaikukoppa's output | T2 (room and body ideal) |
|---|---|---|---|---|---|
| verr | 0.93 | 0.65 | 0.92 | 0.87 | 0.52 |

## What it says

- **The stages don't compose yet; each was made on clean inputs.**
  - **kaiuton** does little on solo string lines in a hall (0.98; the double bass is made worse). Its
    gain per sixth octave and 10 ms leaves the previous notes' tails, and the current note's own earlier
    vibrato phases, under the partials.
  - **kaikukoppa** was trained on dry pairs. Even fed the exact room-removed signal it reaches only 0.86,
    against 0.36–0.48 dry: the early reflections are new to it.
  - **mankeli** reads vibrato well from a clean signal (0.52), worse with early reflections (0.65), and
    poorly through the hall (0.93). kaiuton's output reads no better than the raw recording (0.92). The
    hall's late field smears each partial's instantaneous frequency over its recent vibrato.
- **Tried and not helping:**
  - **mankeli given the notes** (bounds and written pitch, as nuotintaja knows them by then): 0.89
    against 0.88.
  - **The vibrato read from a WPE-dereverberated copy** (an analysis path; the warp on the chain's
    signal): curve error 1.07, worse.
- **One measure to read with care:** the "pitch vibrato left" figure is itself read through the
  chain's leftover reverb, so it overstates the residue. The curve error, read against the clean
  truths, is the sound one.

## The vibrato's limit in the chain (2026-12-12)

The viola's vibrato is left largely in place by the chain. The short-note fixes in mankeli (its README)
help on clean signals but hardly here (0.845 → 0.839 left). The ceiling test is decisive: warping the chain's
body-removed signal by the **exact** vibrato curve leaves 0.80 (viola lineB), 0.89 (lineC) and 0.88 (violin)
of the vibrato. The same warp on the clean signal leaves 0.17–0.24.

The reverb the room removal leaves holds each partial's recent vibrato phases spread over the band the
vibrato sweeps. A time-warp moves them all by the current curve. **The vibrato in the chain cannot be removed
by warping after an incomplete room removal.**

What can work:
- **A per-partial flattening.** For each harmonic, the energy within the band its vibrato sweeps is gathered
  onto the centre line (a sinusoidal resynthesis at the note's centre pitch, with that band's envelope over
  time, the noise between the harmonics kept). This collapses the reverb's old phases too, and is what the
  duets need as well.
- **The vibrato removed first, in the room's model** (Next 3).

## Next

1. **Train each stage on the previous stage's output.** kaikukoppa's pairs: kaiuton's output of
   room renders → T2, so it learns what the room's removal leaves. mankeli's gates and tracker
   tuned on kaiuton's output.
2. **A room removal aware of pitch,** for the strings and the singer. A partial-level dereverberation:
   each partial's track, the direct part as its leading edge, the tail as its recent past at the room's
   decay. Or a learned gain at a finer resolution (1/24 octave, 5 ms) trained on solo lines.
3. **The vibrato read in the room's model:** fit the direct sound's frequency-modulation curve so that
   it, convolved with the room's estimated decay, explains each partial's observed spectrum. That is
   the vibrato read through the reverb, not after its removal.
4. **The order:** with a pitch-aware tracker, the vibrato could be read first (from the recording,
   with the room in the model) and the room and body removed from the flattened sound. Then the body's
   loudness wobble would not need its own step.

## Listening

Each line plays the recording, then the room removed, the room and body removed, all three removed, and the
truth (no room tail, the strings' signal, no vibrato). There are 2 s of silence first, all at the
recording's loudness:

    mpv /home/jyrki/pajupilli/listen/1212-ketju-viola-recording.wav /home/jyrki/pajupilli/listen/1212-ketju-viola-room-removed.wav /home/jyrki/pajupilli/listen/1212-ketju-viola-room-body-removed.wav /home/jyrki/pajupilli/listen/1212-ketju-viola-room-body-vibrato-removed.wav /home/jyrki/pajupilli/listen/1212-ketju-viola-truth.wav
    mpv /home/jyrki/pajupilli/listen/1212-ketju-violin-recording.wav /home/jyrki/pajupilli/listen/1212-ketju-violin-room-removed.wav /home/jyrki/pajupilli/listen/1212-ketju-violin-room-body-removed.wav /home/jyrki/pajupilli/listen/1212-ketju-violin-room-body-vibrato-removed.wav /home/jyrki/pajupilli/listen/1212-ketju-violin-truth.wav
