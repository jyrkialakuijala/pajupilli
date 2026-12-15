#!/usr/bin/env python3
"""Where a bowed stopped note's ring is heard against the note, with the vibrato on (src/bassinst.cc, the release).

    tools/ringcentre.py [-bin PAJUPILLI] [-j N] [-env NAME=VALUE ...] [-symp] [-room ROOM] [-keep DIR]
                        [-save FILE | -load FILE] [violin viola cello contrabass] [low mid high]

Once the bow leaves a stopped string it rings for ~0.15 .. 0.3 s under its finger, less than one or two turns of the
vibrato, so where the hand's swing is at the lift could move the short ring's heard centre. Each instrument and
register is played as one line (-play, a MIDI file: the player's director, ear and phrasing as in a piece): 16 notes
on four keys, v90, lengths 1.3 s + 0.0617 s x i (the lift falls at a new place of the vibrato's turn each time), 0.8 s
apart, vibrato on, lifted plainly. Per note: the bowed centre (the heard pitch's power-weighted mean over its last
four vibrato periods: partials 1 .. 4 by instantaneous frequency, power-weighted) and the ring's (30 ms after the lift
to where it is 30 dB under the bowed level, power-weighted); printed: the ring against the bowed centre, cents, its
mean, spread (sd) and mean |.| over the 16 lifts. The open strings' sympathy is off (PJ_BASS_SYMP=0; -symp: on).
-model: also the hand's own pitch under each ring as the player sets it (PJ_RELEASE_CENTRE_LOG: its vibrato and the
centre's shift, weighted by the ring's loudness, its first modes' energy ^ 0.3 to 30 dB under the lift's), what the
audio's centre holds besides the bowed string's chaos, the roll and the body. -v: each lift's value.
"""
import json
import re
import os
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from scipy.io import wavfile
from scipy.signal import hilbert

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROGRAM = {'violin': 40, 'viola': 41, 'cello': 42, 'contrabass': 43}
# (stopped keys only, none an open string's octave or twelfth)
KEYS = {
    'violin': {'low': (56, 58, 59, 61), 'mid': (71, 73, 75, 78), 'high': (85, 87, 90, 92)},
    'viola': {'low': (49, 51, 52, 54), 'mid': (64, 66, 68, 71), 'high': (78, 80, 83, 85)},
    'cello': {'low': (37, 39, 40, 42), 'mid': (52, 54, 56, 59), 'high': (71, 73, 75, 76)},
    'contrabass': {'low': (30, 32, 34, 35), 'mid': (39, 41, 42, 44), 'high': (51, 53, 54, 56)},
}
N = 16


def arg(name, default):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def vlq(n):
    b = [n & 0x7f]
    n >>= 7
    while n:
        b.append(0x80 | (n & 0x7f))
        n >>= 7
    return bytes(reversed(b))


def write_midi(path, program, notes):
    """one track, 120 bpm, 480 ticks a quarter (960 a second)"""
    ev = [(0.0, bytes([0xff, 0x51, 3, 0x07, 0xa1, 0x20])), (0.0, bytes([0xc0, program]))]
    for k, t0, t1, v in notes:
        ev += [(t0, bytes([0x90, k, v])), (t1, bytes([0x80, k, 0]))]
    ev.sort(key=lambda e: (e[0], e[1][0] & 0xf0 == 0x90))
    tr, last = b'', 0
    for t, b in ev:
        tick = int(round(t * 960))
        tr += vlq(tick - last) + b
        last = tick
    tr += vlq(0) + bytes([0xff, 0x2f, 0])
    with open(path, 'wb') as f:
        f.write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, 480) + b'MTrk' + struct.pack('>I', len(tr)) + tr)


def line(keys):
    notes, t = [], 0.5
    for i in range(N):
        L = 1.3 + 0.0617 * i
        notes.append((keys[i % len(keys)], t, t + L, 90))
        t += L + 0.8
    return notes


def track(x, fs, f0, smooth=0.015):
    X = np.fft.rfft(x)
    fr = np.fft.rfftfreq(len(x), 1 / fs)
    w = np.ones(max(1, int(smooth * fs)))
    num = np.zeros(len(x) - 1)
    den = np.zeros(len(x) - 1)
    for k in range(1, 5):
        if k * f0 > 0.45 * fs:
            break
        a = hilbert(np.fft.irfft(X * np.exp(-0.5 * ((fr - k * f0) / (0.1 * f0)) ** 2), len(x)))
        inst = np.diff(np.unwrap(np.angle(a))) * fs / (2 * np.pi) / k
        p = np.abs(a[1:]) ** 2
        num += np.convolve(inst * p, w, 'same')
        den += np.convolve(p, w, 'same')
    return num / (den + 1e-30), den


def analyse(path, notes):
    fs, x = wavfile.read(path)
    x = x.astype(float)
    if x.ndim > 1:
        x = x.mean(1)
    out = []
    for k, t0, t1, v in notes:
        f0 = 440 * 2 ** ((k - 69) / 12)
        a, b = max(0, int((t0 - 0.3) * fs)), min(len(x), int((t1 + 0.75) * fs))
        f, pw = track(x[a:b], fs, f0)
        c = 1200 * np.log2(np.maximum(f, 1e-9) / f0)
        t = (np.arange(len(c)) + a) / fs
        seg = c[(t >= t1 - 1.0) & (t < t1 - 0.05)][::48]
        seg = seg - seg.mean()
        ac = np.correlate(seg, seg, 'full')[len(seg) - 1:]
        lo, hi = int(1000 / 9), int(1000 / 3.5)
        P = (lo + np.argmax(ac[lo:hi])) / 1000 if np.std(seg) > 2 else 0.2
        i = (t >= t1 - 4 * P - 0.03) & (t < t1 - 0.03)
        ref = (c[i] * pw[i]).sum() / pw[i].sum()
        lv = 10 * np.log10(pw + 1e-30)
        l0 = np.median(lv[(t >= t1 - 0.3) & (t < t1)])
        jj = np.where((t >= t1 + 0.03) & (t < t1 + 0.7))[0]
        below = jj[lv[jj] < l0 - 30]
        end = below[0] if len(below) else jj[-1]
        kk = jj[jj < end]
        ring = (c[kk] * pw[kk]).sum() / pw[kk].sum()
        out.append([k, t1, ref, ring - ref, (end - jj[0]) / fs, P])
    return out


def render(binary, inst, reg, extra, keep):
    env = dict(os.environ, PJ_THREADS='1', **({} if '-symp' in sys.argv else {'PJ_BASS_SYMP': '0'}), **extra)
    notes = line(KEYS[inst][reg])
    with tempfile.TemporaryDirectory() as d:
        mid, wav = os.path.join(d, 'l.mid'), os.path.join(d, 'l.wav')
        if keep:
            wav = os.path.join(keep, f'{inst}_{reg}.wav')
        write_midi(mid, PROGRAM[inst], notes)
        if '-model' in sys.argv:
            env['PJ_RELEASE_CENTRE_LOG'] = '1'
        r = subprocess.run(['nice', '-n', '19', binary, '-play', mid, '-room', arg('-room', 'dry'), '-o', wav],
                           capture_output=True, text=True, env=env)
        rows = analyse(wav, notes)
        # (-model: the hand's own pitch under the ring, PJ_RELEASE_CENTRE_LOG: the vibrato and the centre's shift, weighted
        # by the ring's loudness, cents against the note; a binary without the log leaves it out)
        got = [float(m.group(1)) for m in re.finditer(r'centre ring: key \d+ plain \S+ with ([-+\d.]+)', r.stderr)]
        for i, row in enumerate(rows):
            row.append(got[i] if i < len(got) else None)
        return rows


def main():
    binary = arg('-bin', os.path.join(ROOT, 'pajupilli'))
    jobs = int(arg('-j', '2'))
    keep = arg('-keep', None)
    extra = dict(sys.argv[i + 1].split('=', 1) for i, a in enumerate(sys.argv) if a == '-env')
    insts = [a for a in sys.argv[1:] if a in PROGRAM] or ['violin', 'viola', 'cello']
    regs = [a for a in sys.argv[1:] if a in ('low', 'mid', 'high')] or ['low', 'mid', 'high']
    if '-load' in sys.argv:
        with open(arg('-load', '')) as f:
            raw = json.load(f)
    else:
        runs = [(i, r) for i in insts for r in regs]
        with ThreadPoolExecutor(jobs) as ex:
            res = list(ex.map(lambda ir: render(binary, *ir, extra, keep), runs))
        raw = {f'{i} {r}': m for (i, r), m in zip(runs, res)}
        if '-save' in sys.argv:
            with open(arg('-save', ''), 'w') as f:
                json.dump(raw, f)
    allv = []
    print('ring centre against the bowed centre (cents) over 16 lifts: mean, sd, mean |.|, worst; ring length s' +
          (f'  ({extra})' if extra else ''))
    for name, rows in raw.items():
        d = np.array([r[3] for r in rows])
        allv += list(d)
        print(f'  {name:18s} mean {d.mean():+5.1f}  sd {d.std():4.1f}  |.| {np.abs(d).mean():4.1f}  worst {d[np.argmax(np.abs(d))]:+6.1f}'
              f'  ring {np.mean([r[4] for r in rows]):.2f}  P {np.mean([r[5] for r in rows]):.3f}')
        if '-v' in sys.argv:
            print('    ' + ' '.join(f'{x:+.0f}' for x in d))
        hm = np.array([r[6] for r in rows if len(r) > 6 and r[6] is not None])
        if len(hm):
            print(f'    the hand under the ring (n {len(hm)}): mean {hm.mean():+5.2f}  sd {hm.std():4.2f}  worst {hm[np.argmax(np.abs(hm))]:+5.2f}')
    allv = np.array(allv)
    print(f'  {"all":18s} mean {allv.mean():+5.1f}  sd {allv.std():4.1f}  |.| {np.abs(allv).mean():4.1f}')


if __name__ == '__main__':
    main()
