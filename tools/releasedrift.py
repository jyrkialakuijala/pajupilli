#!/usr/bin/env python3
"""How far a bowed stopped note's pitch moves as the bow leaves it (the release: src/bassinst.cc, BowPlayer::lift).

    tools/releasedrift.py [-bin PAJUPILLI] [-j N] [-env NAME=VALUE ...] [-symp] [-save FILE | -load FILE] [violin viola cello contrabass]

Bowed, a string sounds at the bow's pitch: the stick-slip holds its overtones in one series. Let go, it rings at its
own, each overtone at its mode's pitch as the bridge and the body pull it, less the stretch of the bowed swing as it
goes. Every stopped key of the instrument (open strings have no finger to roll) is bowed at v40, v80 and v120, 0.9 s
and 1.4 s (two draws: the bowed string is chaotic), dry, vibrato off, and let go; its heard pitch (the first six
partials, each by its instantaneous frequency, weighted by its power) over the last 0.35 s of the bow against the
ring's 30 .. 250 ms after it: the fall, cents (positive: the ring flat). Printed per key and velocity (the two draws'
mean), and the mean fall and mean |fall| by octave. -env sets the player's knobs (PJ_RELEASE_ROLL=0: the ring as it
falls; by default as the binary plays it). Keys whose bowed note was not heard steadily (its pitch spread over 12 c)
are left out. The open strings' sympathetic ringing is off (PJ_BASS_SYMP=0; -symp: on): they ring at their own pitch,
which no finger moves, and on a ringing tone (an open string's harmonic: the cello's C3, G3, D4, A4, D5 ...) they beat
with the note and would be heard as its pitch.
"""
import json
import os
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from scipy.io import wavfile
from scipy.signal import hilbert

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
INSTS = {'violin': (55, 100, (55, 62, 69, 76)), 'viola': (48, 93, (48, 55, 62, 69)),
         'cello': (36, 84, (36, 43, 50, 57)), 'contrabass': (28, 67, (28, 33, 38, 43))}
VELS = (40, 80, 120)
LENS = (0.9, 1.4)


def arg(name, default):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def heard(x, fs, f0, smooth=0.02):
    """the heard pitch (Hz) and power at each sample: partials 1..6 by instantaneous frequency, power-weighted"""
    X = np.fft.rfft(x)
    fr = np.fft.rfftfreq(len(x), 1 / fs)
    w = np.ones(max(1, int(smooth * fs)))
    num = np.zeros(len(x) - 1)
    den = np.zeros(len(x) - 1)
    for k in range(1, 7):
        if k * f0 > 0.45 * fs:
            break
        a = hilbert(np.fft.irfft(X * np.exp(-0.5 * ((fr - k * f0) / (0.1 * f0)) ** 2), len(x)))
        inst = np.diff(np.unwrap(np.angle(a))) * fs / (2 * np.pi) / k
        p = np.abs(a[1:]) ** 2
        num += np.convolve(inst * p, w, 'same')
        den += np.convolve(p, w, 'same')
    return num / (den + 1e-30), den


def measure(binary, inst, key, vel, length, extra):
    env = dict(os.environ, PJ_ARCO_VIB='0', **({} if '-symp' in sys.argv else {'PJ_BASS_SYMP': '0'}), **extra)
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, 'n.wav')
        subprocess.run([binary, '-inst', inst, '-room', 'dry', '-seq', f'on {key} {vel} wait {length} off {key} wait 0.6',
                        '-o', path], capture_output=True, text=True, env=env)
        fs, x = wavfile.read(path)
    x = x.astype(float)
    if x.ndim > 1:
        x = x.mean(1)
    f0 = 440 * 2 ** ((key - 69) / 12)
    f, p = heard(x, fs, f0)
    c = 1200 * np.log2(np.maximum(f, 1e-9) / f0)

    def mean(a, b):
        i, j = int(a * fs), int(b * fs)
        return (c[i:j] * p[i:j]).sum() / p[i:j].sum()

    i, j = int((length - 0.4) * fs), int((length - 0.05) * fs)
    if np.std(c[i:j]) > 12:
        return None
    return mean(length - 0.4, length - 0.05) - mean(length + 0.03, length + 0.25)


def main():
    binary = arg('-bin', os.path.join(ROOT, 'pajupilli'))
    jobs = int(arg('-j', '2'))
    extra = dict(sys.argv[i + 1].split('=', 1) for i, a in enumerate(sys.argv) if a == '-env')
    insts = [a for a in sys.argv[1:] if a in INSTS] or list(INSTS)
    if '-load' in sys.argv:
        with open(arg('-load', '')) as f:
            raw = json.load(f)
    else:
        raw = {}
        for inst in insts:
            lo, hi, opens = INSTS[inst]
            runs = [(k, v, L) for k in range(lo, hi + 1) if k not in opens for v in VELS for L in LENS]
            with ThreadPoolExecutor(jobs) as ex:
                res = list(ex.map(lambda r: measure(binary, inst, *r, extra), runs))
            raw[inst] = [[k, v, L, m] for (k, v, L), m in zip(runs, res)]
        if '-save' in sys.argv:
            with open(arg('-save', ''), 'w') as f:
                json.dump(raw, f)
    for inst in insts:
        rows = {}
        for k, v, L, m in raw[inst]:
            if m is not None and abs(m) < 40:
                rows.setdefault((k, v), []).append(m)
        print(f'{inst}: the fall as the bow leaves (cents; + the ring flat), v40 v80 v120' + (f' ({extra})' if extra else ''))
        keys = sorted({k for k, v in rows})
        for k in keys:
            print(f'  {k:3d} ' + ' '.join(f'{np.mean(rows[(k, v)]):+6.1f}' if (k, v) in rows else '     .' for v in VELS))
        for o in range(keys[0] // 12, keys[-1] // 12 + 1):
            ms = [np.mean(rows[(k, v)]) for k in keys if k // 12 == o for v in VELS if (k, v) in rows]
            if ms:
                print(f'  octave {o - 1}: mean {np.mean(ms):+5.1f} c, mean |fall| {np.mean(np.abs(ms)):4.1f} c, n {len(ms)}')


if __name__ == '__main__':
    main()
