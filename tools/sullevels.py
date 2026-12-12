#!/usr/bin/env python3
"""A bowed note on a lower string than its own (sul G, sul D ...: src/fingering.h), evened by ear.

    tools/sullevels.py          measure and print (with the table in force)
    tools/sullevels.py -emit    measure without it (PJ_SUL_EVEN=0) and write src/sullevels_data.h
    tools/sullevels.py -refine  measure with it and write it plus what is left (the bow's speed is not the level one
                                for one: a pass or two after -emit, rebuilding between)

The same key sounds otherwise high on a thicker string: the violin's G string drives the bridge harder than the D
string at the same bow (its wave impedance about 1.7 x: +5 dB), its octave most (+14 dB), and the A string high up
less than the E (-6 dB). A player keeping a line on one string hears it and draws the bow slower or faster. Here: for
the violin, viola and cello, each of the lowest three strings: its keys from the open string up to the director's
highest stop (violin 19 semitones, viola 17, cello 16) bowed 2 s each at velocity 80, as a Romantic piece's (-style
romantic: the vibrato on them as in a line, which takes the exactly tuned resonances' peaks away; a steady note at the
G string's octave measured 13 dB over, in a line 8), once on that string (CC 82) and once where the player puts them
(the same keys both times: the director shapes them alike), their loudness measured as in tools/levels.py
(BS.1770) over 0.8 .. 1.6 s of each: the table is the difference (dB), the player's answer in bow speed
(BowPlayer, PJ_SUL_EVEN x (0.7: in a line the peaks stand out less), at most PJ_SUL_EVEN_MAX dB).
"""
import math
import os
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from scipy.io import wavfile

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from levels import FLUTE, ROOT, k_weight  # noqa: E402

INSTS = [('violin', 40, [55, 62, 69, 76], 19), ('viola', 41, [48, 55, 62, 69], 17), ('cello', 42, [36, 43, 50, 57], 16)]
POS = 20  # positions in the table (semitones above the open string)
ON, GAP = 2.0, 0.6


def vlq(n):
    b = [n & 0x7f]
    n >>= 7
    while n:
        b.append(0x80 | (n & 0x7f))
        n >>= 7
    return bytes(reversed(b))


def midi(path, prog, keys, mark):
    div = 480
    ev = [(0, 0, [0xff, 0x51, 3, 0x0f, 0x42, 0x40]), (0, 0, [0xc0, prog]), (0, 1, [0xb0, 82, mark])]
    t = 1.0
    for k in keys:
        ev.append((int(t * div), 2, [0x90, k, 80]))
        ev.append((int((t + ON) * div), 1, [0x80, k, 0]))
        t += ON + GAP
    ev.sort(key=lambda e: (e[0], e[1]))
    out, prev = b'', 0
    for tick, _, d in ev:
        out += vlq(tick - prev) + bytes(d)
        prev = tick
    out += vlq(0) + b'\xff\x2f\x00'
    open(path, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, div) + b'MTrk' + struct.pack('>I', len(out)) + out)


def levels(prog, keys, mark, env):
    with tempfile.TemporaryDirectory() as d:
        m, w = os.path.join(d, 'n.mid'), os.path.join(d, 'n.wav')
        midi(m, prog, keys, mark)
        subprocess.run([FLUTE, '-play', m, '-style', 'romantic', '-o', w], capture_output=True, text=True, env=env)
        fs, x = wavfile.read(w)
    x = x.astype(float)
    if x.ndim > 1:
        x = x.mean(1)
    y = k_weight(x, fs) ** 2
    out = []
    t = 1.0
    for _ in keys:
        seg = y[int((t + 0.8) * fs):int((t + 1.6) * fs)]
        out.append(-0.691 + 10 * math.log10(max(seg.mean(), 1e-20)))
        t += ON + GAP
    return np.array(out)


def main():
    emit = '-emit' in sys.argv
    refine = '-refine' in sys.argv
    old = {}
    if refine:  # (the table in force, read back from the header)
        import re
        src = open(os.path.join(ROOT, 'src', 'sullevels_data.h')).read()
        rows = re.findall(r'\{([-0-9.f, ]+)\},', src)
        names = [i[0] for i in INSTS]
        for r, row in enumerate(rows[:9]):
            old[(names[r // 3], r % 3)] = np.array([float(v.strip().rstrip('f')) for v in row.split(',') if v.strip()])
    env = dict(os.environ)
    if emit:
        env['PJ_SUL_EVEN'] = '0'
    else:
        env['PJ_SUL_EVEN'] = '1'  # (the table measured whole; the player takes PJ_SUL_EVEN of it)
    jobs = []
    for name, prog, opens, top in INSTS:
        for s in range(3):
            keys = list(range(opens[s], opens[s] + top + 1))
            jobs.append((name, s, prog, keys, 4 - s))  # (CC 82 by number: IV the lowest)
    with ThreadPoolExecutor(6) as ex:  # (a few at a time: the machine is shared)
        on = list(ex.map(lambda j: levels(j[2], j[3], j[4], env), jobs))
        own = list(ex.map(lambda j: levels(j[2], j[3], 0, env), jobs))
    table = {}
    for j, a, b in zip(jobs, on, own):
        d = np.zeros(POS)
        d[:len(a)] = a - b
        d[:7] = 0  # (the first positions: the key's own string)
        if refine:
            d = old[(j[0], j[1])] + d
        table[(j[0], j[1])] = d
        print('%-6s string %d: ' % (j[0], j[1]) + ' '.join(f'{v:+.1f}' for v in d[7:len(a)]) +
              (' (without the table)' if emit else ' (the table refined)' if refine else ' (with the table in force)'))
    if emit or refine:
        lines = ['// Generated by tools/sullevels.py -emit, -refine: a bowed key on a lower string than its own (sul G, sul D ...,',
                 '// src/fingering.h) against the same key where the player puts it (dB), by instrument (violin, viola,',
                 '// cello), string (the lowest three, low to high) and position (semitones above the open string),',
                 '// for the player to even out with the bow.', '#pragma once', 'namespace pajupilli {',
                 'constexpr int kSulLevelPos = %d;' % POS, 'constexpr float kSulLevels[3][3][kSulLevelPos] = {']
        for name, _, _, _ in INSTS:
            lines.append('    {  // %s' % name)
            for s in range(3):
                d = table[(name, s)]
                lines.append('        {' + ' '.join(f'{v:.1f}f,' for v in d) + '},')
            lines.append('    },')
        lines += ['};', '}  // namespace pajupilli', '']
        open(os.path.join(ROOT, 'src', 'sullevels_data.h'), 'w').write('\n'.join(lines))
        print('wrote src/sullevels_data.h')


if __name__ == '__main__':
    main()
