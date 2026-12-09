#!/usr/bin/env python3
"""How long the bowed strings take to speak, as a file plays them.

    tools/bowahead.py [-bin PATH] [violin viola cello contrabass ...]

A key after silence, played through -play (the director off, dry, the velocities as written): the
time from the key to its sound within 10 dB of its level 0.5 .. 0.9 s in (10 ms windows, 2.5 ms
apart), every third key of the instrument's range at velocities 50, 80 and 110, each the median
of the key and its four nearest neighbours (a player anticipates the instrument's way, not one note's), as
instruments.cc brassSpeakAhead measures the brass. Prints the rows for bowSpeakAhead (ms).
"""
import os
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from scipy.io import wavfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = sys.argv[sys.argv.index('-bin') + 1] if '-bin' in sys.argv else os.path.join(ROOT, 'pajupilli')
# name -> (GM program, lowest key, highest key)
INSTS = {'violin': (40, 55, 91), 'viola': (41, 48, 84), 'cello': (42, 36, 76), 'contrabass': (43, 28, 64)}
VELS, SLOT, HOLD = (50, 80, 110), 2.5, 1.0


def vlq(n):
    out = [n & 0x7F]
    n >>= 7
    while n:
        out.insert(0, 0x80 | (n & 0x7F))
        n >>= 7
    return bytes(out)


def write_mid(path, prog, keys):
    tpq = 480
    tick = lambda s: int(round(s * 2 * tpq))  # (120 a minute: a quarter 0.5 s)
    ev, lay = [(0, bytes([0xC0, prog]))], []
    for i, (k, v) in enumerate((k, v) for k in keys for v in VELS):
        t = i * SLOT + 0.5
        lay.append((k, v, t))
        ev.append((tick(t), bytes([0x90, k, v])))
        ev.append((tick(t + HOLD), bytes([0x80, k, 0])))
    ev.sort(key=lambda e: (e[0], e[1][0] & 0xF0 == 0x90))
    body, last = bytearray(), 0
    for t, e in ev:
        body += vlq(t - last) + e
        last = t
    body += vlq(tick(SLOT)) + b'\xff\x2f\x00'
    open(path, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, tpq) + b'MTrk' + struct.pack('>I', len(body)) + bytes(body))
    return lay


def onset(x, sr, t):
    """s from t to the sound within 10 dB of its level 0.5 .. 0.9 s in."""
    hop, win = int(sr * 0.0025), int(sr * 0.010)
    a, b = int((t - 0.1) * sr), int((t + 1.0) * sr)
    seg = x[a:b] ** 2
    n = (len(seg) - win) // hop
    e = np.array([seg[i * hop:i * hop + win].mean() for i in range(n)]) + 1e-20
    db = 10 * np.log10(e)
    tt = (t - 0.1) + (np.arange(n) * hop + win / 2) / sr - t
    ref = np.median(db[(tt >= 0.5) & (tt <= 0.9)])
    i = int(np.argmax(db >= ref - 10))
    return float(tt[i])


def run(a):
    name, keys = a
    prog = INSTS[name][0]
    with tempfile.TemporaryDirectory() as d:
        mid, wav = os.path.join(d, 'b.mid'), os.path.join(d, 'b.wav')
        lay = write_mid(mid, prog, keys)
        r = subprocess.run([BIN, '-director', 'off', '-room', 'dry', '-play', mid, '-o', wav],
                           env=dict(os.environ, PJ_PLAY_VELMEDIAN='1000', PJ_THREADS='1'), capture_output=True, text=True)
        if r.returncode != 0:
            raise RuntimeError((r.stdout + r.stderr)[-2000:])
        sr, x = wavfile.read(wav)
        x = x.astype(np.float64)
        if x.ndim > 1:
            x = x.mean(axis=1)
        return {(k, v): onset(x, sr, t) for k, v, t in lay}


def main():
    names = [a for a in sys.argv[1:] if a in INSTS] or list(INSTS)
    jobs = []
    for name in names:
        _, lo, hi = INSTS[name]
        keys = list(range(lo, hi + 1))
        jobs += [(name, keys[i:i + 6]) for i in range(0, len(keys), 6)]
    with ThreadPoolExecutor(12) as ex:
        res = list(ex.map(run, jobs))
    got = {}
    for (name, _), d in zip(jobs, res):
        got.setdefault(name, {}).update(d)
    for name in names:
        _, lo, hi = INSTS[name]
        keys = list(range(lo, hi + 1, 3))
        rows = []
        for v in VELS:
            rows.append([1e3 * float(np.median([got[name][(kk, v)] for kk in range(k - 2, k + 3) if (kk, v) in got[name]])) for k in keys])
        print(f'{name}: lo {lo}, {len(keys)} keys every 3')
        for v, row in zip(VELS, rows):
            print(f'  v{v}: ' + ', '.join(f'{m:.0f}' for m in row))


if __name__ == '__main__':
    main()
