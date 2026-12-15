#!/usr/bin/env python3
"""Where a bowed stopped note held with vibrato is heard in the radiated sound, by register (src/bassinst.cc: the hand's
vibrato width up the neck, vibLenK, and the ear's centre, intone).

    tools/vibcentre.py [-bin PAJUPILLI] [-j N] [-env NAME=VALUE ...] [-room ROOM] [-ref] [-v]
                       [violin viola cello] [low mid high top]

Each instrument and register is played as one line (-play, a MIDI file: the director's vibrato, the player's ear as in
a piece): 8 held notes on four keys, v90, 2.4 s each, 0.6 s apart. Per note, over a whole number of vibrato periods
before the last 0.1 s of the bow (the period read from the pitch's own autocorrelation): the radiated pitch (partials
1 .. 4 by instantaneous frequency, power-weighted between them, the sound's mono sum) as cents against equal
temperament, its mean three ways: plain (the swing's middle, every moment alike), by loudness (power ^ 0.3) and by
power (as an autocorrelation reads it: tools/test.py's -note); the swing's half width (sqrt 2 x its sd) and the level's
swing through the vibrato (dB, sd x 2 sqrt 2: peak to peak for a sine). Printed per register: their means over the
notes and the worst. The loudness-weighted mean is taken as the heard centre (the pitch of a vibrato tone with its
level moving is pulled to its louder side: d'Alessandro & Castellengo 1994; Iwamiya et al.); the plain mean against it
is the share the body's resonances add through the level's swing. -ref: also each line with the vibrato off
(PJ_ARCO_VIB=0), its centre, and the vibrato's shift of the loudness centre against it. The open strings' sympathy is
off (PJ_BASS_SYMP=0).
"""
import os
import struct
import subprocess
import sys
import tempfile
import time
from concurrent.futures import ThreadPoolExecutor, as_completed

import numpy as np
from scipy.io import wavfile
from scipy.signal import hilbert

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
PROGRAM = {'violin': 40, 'viola': 41, 'cello': 42}
# (stopped keys only, none an open string's octave or twelfth)
KEYS = {
    'violin': {'low': (56, 58, 59, 61), 'mid': (71, 73, 75, 78), 'high': (85, 87, 90, 92), 'top': (94, 96, 97, 99)},
    'viola': {'low': (49, 51, 52, 54), 'mid': (64, 66, 68, 71), 'high': (78, 80, 83, 85), 'top': (86, 88, 89, 91)},
    'cello': {'low': (37, 39, 40, 42), 'mid': (52, 54, 56, 59), 'high': (71, 73, 75, 76), 'top': (78, 80, 82, 84)},
}
HELD, GAP, N = 2.4, 0.6, 8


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
    return [(keys[i % len(keys)], 0.5 + i * (HELD + GAP), 0.5 + i * (HELD + GAP) + HELD, 90) for i in range(N)]


def track(x, fs, f0, smooth=0.004):
    """the pitch (Hz) and power of partials 1 .. 4 a sample, smoothed over ~4 ms"""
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
        a, b = max(0, int((t0 - 0.2) * fs)), min(len(x), int((t1 + 0.2) * fs))
        f, pw = track(x[a:b], fs, f0)
        c = 1200 * np.log2(np.maximum(f, 1e-9) / f0)
        t = (np.arange(len(c)) + a) / fs
        end = t1 - 0.1
        seg = c[(t >= t0 + 1.0) & (t < end)][::48]
        seg = seg - seg.mean()
        ac = np.correlate(seg, seg, 'full')[len(seg) - 1:]
        lo, hi = int(1000 / 9), int(1000 / 3.5)
        P = (lo + np.argmax(ac[lo:hi])) / 1000 if np.std(seg) > 1 else 0.2
        n = max(1, int((end - t0 - 1.0) / P))
        i = (t >= end - n * P) & (t < end)
        ci, pi = c[i], pw[i]
        plain = ci.mean()
        loud = (ci * pi ** 0.3).sum() / (pi ** 0.3).sum()
        power = (ci * pi).sum() / pi.sum()
        width = np.sqrt(2) * ci.std()
        lv = 10 * np.log10(pi + 1e-30)
        out.append(dict(key=k, plain=plain, loud=loud, power=power, width=width, wob=2 * np.sqrt(2) * lv.std(), P=P))
    return out


def render(binary, inst, reg, extra, room):
    env = dict(os.environ, PJ_THREADS='1', PJ_BASS_SYMP='0', **extra)
    notes = line(KEYS[inst][reg])
    with tempfile.TemporaryDirectory() as d:
        mid, wav = os.path.join(d, 'l.mid'), os.path.join(d, 'l.wav')
        write_midi(mid, PROGRAM[inst], notes)
        subprocess.run(['nice', '-n', '19', binary, '-play', mid, '-room', room, '-o', wav], capture_output=True, text=True, env=env)
        return analyse(wav, notes)


def main():
    binary = arg('-bin', os.path.join(ROOT, 'pajupilli'))
    jobs = int(arg('-j', '2'))
    room = arg('-room', 'dry')
    extra = dict(sys.argv[i + 1].split('=', 1) for i, a in enumerate(sys.argv) if a == '-env')
    insts = [a for a in sys.argv[1:] if a in PROGRAM] or ['violin', 'viola']
    regs = [a for a in sys.argv[1:] if a in ('low', 'mid', 'high', 'top')] or ['low', 'mid', 'high', 'top']
    runs = [(i, r, False) for i in insts for r in regs]
    if '-ref' in sys.argv:
        runs += [(i, r, True) for i in insts for r in regs]
    res, t0 = {}, time.time()
    with ThreadPoolExecutor(jobs) as ex:
        fut = {ex.submit(render, binary, i, r, dict(extra, **({'PJ_ARCO_VIB': '0'} if ref else {})), room): (i, r, ref)
               for i, r, ref in runs}
        for done, f in enumerate(as_completed(fut), 1):
            res[fut[f]] = f.result()
            el = time.time() - t0
            print(f'[{done}/{len(runs)} lines, {el:.0f} s, ~{el / done * (len(runs) - done):.0f} s left]', file=sys.stderr, flush=True)
    print('radiated pitch of held notes with vibrato, cents against equal temperament (means over 8 notes; worst |.|)' +
          (f'  ({extra})' if extra else ''))
    print(f'  {"":13s} {"loudness":>15s} {"plain":>15s} {"power":>15s} {"loud-plain":>11s} {"half width":>11s} {"level swing":>12s}'
          + ('  {:>10s} {:>10s}'.format('vib off', 'vib shift') if '-ref' in sys.argv else ''))
    for i in insts:
        for r in regs:
            rows = res[(i, r, False)]
            col = lambda n: np.array([row[n] for row in rows])
            L, Pl, Pw = col('loud'), col('plain'), col('power')
            worst = lambda a: a[np.argmax(np.abs(a))]
            s = (f'  {i + " " + r:13s} {L.mean():+6.1f} ({worst(L):+6.1f}) {Pl.mean():+6.1f} ({worst(Pl):+6.1f}) {Pw.mean():+6.1f} ({worst(Pw):+6.1f})'
                 f' {(L - Pl).mean():+5.1f} ({worst(L - Pl):+5.1f}) {col("width").mean():5.1f} c     {col("wob").mean():5.1f} dB')
            if '-ref' in sys.argv:
                R = np.array([row['loud'] for row in res[(i, r, True)]])
                s += f'  {R.mean():+6.1f}     {(L - R).mean():+5.1f} ({worst(L - R):+5.1f})'
            print(s)
            if '-v' in sys.argv:
                print('      ' + '  '.join(f'{row["key"]}: {row["loud"]:+.1f}/{row["plain"]:+.1f} w{row["width"]:.0f}' for row in rows))


if __name__ == '__main__':
    main()
