#!/usr/bin/env python3
"""A bassoon solo, one file (demo/bassoon/bassoon_demo.mid).

    python3 -I tools/bassoon_demo.py [folder]

D minor, two movements, one bassoon:

  movement 1 (96 bpm, eight bars): the instrument's range and speech
    bar 1   Bb1 whole (the model's lowest note)
    bars 2-3  a slurred scale up, Bb1 to C4
    bar 4   a slurred run down, F4 to F3
    bar 5   a quiet phrase, D4 C4 Bb3 A3
    bar 6   four staccato G3, then an A3
    bar 7   a trill, E3 against D#3
    bar 8   D4 whole

  movement 2 (64 bpm, four bars): a gentle, ethereal ballad
    bars 9-11  soft, long slurred notes in the warm middle register,
               each note blooming into the next, the level kept low
    bar 12   D4 held and fading, the vibrato (the mod wheel) coming in
             late and deep, the breath easing off at the end

The slurred notes overlap into the next, the way the player hears a slur.
"""
import os
import struct
import sys

TPQ = 480
CH = 0  # MIDI channel 1 (0-based)
GM_BASSOON = 70


def vlq(n):
    out = [n & 127]
    while n > 127:
        n >>= 7
        out.append(128 | (n & 127))
    return bytes(reversed(out))


def tempo(bpm):
    return b'\xff\x51\x03' + struct.pack('>I', round(60e6 / bpm))[1:]


def note(msgs, t, key, vel, t_off):
    """A note, held from t to t_off. Slurring is done by choosing t_off past
    the next note's t."""
    msgs.append((t, 0, bytes([0x90 + CH, key, vel])))
    msgs.append((t_off, 1, bytes([0x80 + CH, key, 0])))


def cc(msgs, t, num, val):
    msgs.append((t, 2, bytes([0xB0 + CH, num, val])))


def tempo_ev(msgs, t, bpm):
    msgs.append((t, 0, tempo(bpm)))


def run(msgs, t0, keys, step, vel, slur=True):
    """A run of notes; slur=True holds each note into the next."""
    for i, k in enumerate(keys):
        t = t0 + i * step
        note(msgs, t, k, vel, t0 + (i + 1) * step if slur else t + step - TPQ // 16)


def trill(msgs, t0, a, b, steps, vel, hold):
    t = t0
    for i in range(steps):
        note(msgs, t, a if i % 2 == 0 else b, vel, t + hold)
        t += hold


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(root, 'demo', 'bassoon')
    os.makedirs(out, exist_ok=True)

    bar = 4 * TPQ
    e = bar // 8        # eighth
    q = bar // 4        # quarter
    msgs = []
    tempo_ev(msgs, 0, 96)

    # ---- movement 1 (bars 0-7) --------------------------------------------
    # bar 1: Bb1 whole
    note(msgs, 0, 34, 60, 2 * bar - TPQ // 8)   # it holds under the first scale step
    # bar 2-3: slurred scale up Bb1..C4
    run(msgs, bar, [34, 36, 38, 39, 40, 41, 43, 45], e, 64)
    run(msgs, 2 * bar, [46, 47, 48, 50, 51, 52, 53, 55], e, 72)
    # bar 4: slurred run down F4..F3
    run(msgs, 3 * bar, [65, 64, 62, 60, 58, 57, 55, 53], e, 80)
    # bar 5: a quiet phrase, D4 C4 Bb3 A3 (legato quarters)
    t = 4 * bar
    for k in (62, 60, 58, 57):
        note(msgs, t, k, 52, t + q - TPQ // 16)
        t += q
    # bar 6: four staccato G3, then an A3
    for i in range(4):
        note(msgs, 5 * bar + i * q, 55, 96, 5 * bar + i * q + q // 3)
    note(msgs, 6 * bar, 57, 100, 7 * bar - q // 2)
    # bar 7: a trill, E3 against D#3, sixteenths
    trill(msgs, 7 * bar, 52, 51, 8, 84, e // 2)
    # bar 8: D4 whole, the close of the first movement
    note(msgs, 8 * bar, 62, 96, 9 * bar - q)

    # ---- movement 2 (bars 8-11), 64 bpm, a gentle ethereal ballad ----------
    tempo_ev(msgs, 8 * bar, 64)
    # bar 9: D4 soft, slurred down to A3
    note(msgs, 8 * bar, 62, 42, 8 * bar + 2 * q)
    note(msgs, 8 * bar + 2 * q, 57, 38, 9 * bar - q // 4)
    # bar 10: Bb3 half, slurred up to C4 half
    note(msgs, 9 * bar, 58, 40, 9 * bar + 2 * q)
    note(msgs, 9 * bar + 2 * q, 60, 44, 10 * bar - q // 4)
    # bar 11: A3 whole, the soft centre of the ballad
    note(msgs, 10 * bar, 57, 46, 11 * bar - q // 4)
    # bar 12: D4 held and fading; the vibrato (mod wheel) comes in late and
    # deep, then eases off as the note ends
    d0 = 11 * bar
    d_end = d0 + 4 * q + 2 * q          # whole bar plus two beats
    note(msgs, d0, 62, 50, d_end)
    for frac, v in ((0.0, 0), (0.30, 20), (0.55, 52), (0.80, 58), (1.0, 30)):
        cc(msgs, d0 + round(frac * (d_end - d0)), 1, v)

    msgs.sort(key=lambda m: (m[0], m[1]))
    title = b'bassoon demo'
    trk = b'\x00\xff\x03' + vlq(len(title)) + title
    trk += b'\x00\xff\x58\x04\x04\x02\x18\x08'
    trk += b'\x00\xc0' + bytes([GM_BASSOON])
    last = 0
    for t, _, data in msgs:
        trk += vlq(t - last) + data
        last = t
    trk += vlq(d_end + 4 * q - last) + b'\xff\x2f\x00'
    mid = b'MThd' + struct.pack('>IHHH', 6, 0, 1, TPQ) + b'MTrk' + struct.pack('>I', len(trk)) + trk
    path = os.path.join(out, 'bassoon_demo.mid')
    with open(path, 'wb') as f:
        f.write(mid)
    print(path, '96+64 bpm, ~%d s' % (8 * 4 * 60 // 96 + 4 * 4 * 60 // 64 + 3))


if __name__ == '__main__':
    main()
