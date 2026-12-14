#!/usr/bin/env python3
"""How far above its key a bowed note sounds, by velocity (src/bass.cc: the stretch, PJ_BASS_TMOD, PJ_TMOD_SPREAD,
PJ_TMOD_BRIDGE; the hair's grip).

    tools/bowsharp.py [-bin PAJUPILLI] [-j N] [-save FILE] [-env NAME=VALUE ...] [violin viola cello contrabass]

What the bow and the string play, not what the player's ear makes of it: each instrument's open strings, two and five
semitones above each, and three keys up the top string, bowed 2 s at v40, v80 and v120, dry, vibrato off, the open
strings' sympathy off, the ear listening but its finger held (PJ_BOW_PITCH_EAR=1, PJ_BOW_PITCH_EAR_GAIN=0). The heard
pitch (partials 1-6 by their instantaneous frequency, power-weighted) from 0.7 to 1.9 s, its median in cents against
the key (an open string: against its own tuning, the pure fifths), and in brackets its 10-90 % spread. -env sets
knobs for both the run and the comparison (PJ_BASS_TMOD=0: the stretch off, the grip alone).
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
INSTS = {'violin': (55, 62, 69, 76), 'viola': (48, 55, 62, 69), 'cello': (36, 43, 50, 57), 'contrabass': (28, 33, 38, 43)}
OPENHZ = {'violin': (195.556, 293.333, 440.0, 660.0), 'viola': (130.370, 195.556, 293.333, 440.0),
          'cello': (65.185, 97.778, 146.667, 220.0), 'contrabass': (41.203, 55.0, 73.416, 97.999)}
VELS = (40, 80, 120)


def arg(name, default):
    return sys.argv[sys.argv.index(name) + 1] if name in sys.argv else default


def heard(x, fs, f0):
    X = np.fft.rfft(x)
    fr = np.fft.rfftfreq(len(x), 1 / fs)
    num, den = 0, 0
    for k in range(1, 7):
        if k * f0 > 0.45 * fs:
            break
        a = hilbert(np.fft.irfft(X * np.exp(-0.5 * ((fr - k * f0) / (0.1 * f0)) ** 2), len(x)))
        inst = np.diff(np.unwrap(np.angle(a))) * fs / (2 * np.pi) / k
        p = np.abs(a[1:]) ** 2
        num, den = num + inst * p, den + p
    return num / (den + 1e-30)


def measure(binary, inst, key, vel, extra):
    env = dict(os.environ, PJ_ARCO_VIB='0', PJ_BASS_SYMP='0', PJ_BOW_PITCH_EAR='1', PJ_BOW_PITCH_EAR_GAIN='0',
               PJ_THREADS='1', **extra)
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, 'n.wav')
        subprocess.run([binary, '-inst', inst, '-room', 'dry', '-seq', f'on {key} {vel} wait 2.0 off {key} wait 0.1',
                        '-o', path], capture_output=True, env=env)
        fs, x = wavfile.read(path)
    x = x.astype(float)
    if x.ndim > 1:
        x = x.mean(1)
    opens = INSTS[inst]
    ref = OPENHZ[inst][opens.index(key)] if key in opens else 440 * 2 ** ((key - 69) / 12)
    c = 1200 * np.log2(np.maximum(heard(x, fs, ref), 1) / ref)[int(0.7 * fs):int(1.9 * fs)]
    return float(np.median(c)), float(np.percentile(c, 90) - np.percentile(c, 10))


def keys(inst):
    o = INSTS[inst]
    ks = sorted({k for s in o for k in (s, s + 2, s + 5)} | {o[3] + 7, o[3] + 12, o[3] + 19})
    return ks


def main():
    binary = arg('-bin', os.path.join(ROOT, 'pajupilli'))
    jobs = int(arg('-j', '2'))
    extra = dict(sys.argv[i + 1].split('=', 1) for i, a in enumerate(sys.argv) if a == '-env')
    insts = [a for a in sys.argv[1:] if a in INSTS] or list(INSTS)
    out = {}
    for inst in insts:
        runs = [(k, v) for k in keys(inst) for v in VELS]
        with ThreadPoolExecutor(jobs) as ex:
            res = list(ex.map(lambda r: measure(binary, inst, *r, extra), runs))
        out[inst] = [[k, v, m, s] for (k, v), (m, s) in zip(runs, res)]
        print(f'{inst}: bowed pitch over the key, cents (10-90 % spread), v40 v80 v120' + (f' ({extra})' if extra else ''))
        for k in keys(inst):
            print(f'  {k:3d} ' + ''.join(f'  {m:+6.1f} ({s:4.1f})' for kk, v, m, s in out[inst] if kk == k))
        low = [m for k, v, m, s in out[inst] if v == 120 and k < INSTS[inst][2]]
        print(f'  v120 on the two lowest strings: mean {np.mean(low):+.1f} c, most {max(low):+.1f} c', flush=True)
    if '-save' in sys.argv:
        with open(arg('-save', ''), 'w') as f:
            json.dump(out, f)


if __name__ == '__main__':
    main()
