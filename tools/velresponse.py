#!/usr/bin/env python3
"""How loud a held or sustained instrument plays each velocity, as a file plays it: src/velresponse_data.h,
for the chord voicing's dB (src/voicing.h; the struck and plucked ones are in src/decay_data.h).

    tools/velresponse.py            measure and print
    tools/velresponse.py -emit      measure and write src/velresponse_data.h
    tools/velresponse.py [-emit] NAME ...   these alone (after a change of their velocity gains: src/velgain_data.h)

Each instrument plays three keys of its range (at 0.3, 0.5 and 0.7 of it), as a file plays them (`-play`,
dry, `-reinstrument '*=NAME'`: its velocity gains in force), the director's reading of the velocities and
the volume lines set aside (PJ_DIRECTOR=0 PJ_LINES=0: the voicing's dB reach the velocity after them): at
velocity 100, then 40, 64 and 127 each between two 100s, 1.5 s on and 1.5 s off. Each note's loudest
400 ms, K-weighted (as tools/levels.py), against its two neighbours', averaged over the keys (each key printed: a
section's single keys scatter by its players, a few dB): what a velocity is worth on that instrument. (Without a file, `-seq`, the velocity gains are not applied: a flute
or a pad there hardly follows the velocity at all; through a file whose velocities are all one, the
director reads the file whole: 127 as 100.)
"""
import os
import re
import struct
import subprocess
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor

import numpy as np
from scipy.io import wavfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import levels  # noqa: E402

BIN = os.environ.get('PAJUPILLI', os.path.join(ROOT, 'pajupilli'))  # (a copy: the tree's is rebuilt under it)
VELS = (40, 64, 100, 127)
NOTE, GAP = 1.5, 1.5  # (s: a pad's release dies in the gap)


def synths():
    """The pads, leads and effects -inst lists (they are voiced by their names' start: src/voicing.cc)."""
    r = subprocess.run([BIN, '-inst'], capture_output=True, text=True)
    return re.findall(r'(?<![a-z-])((?:pad|lead|fx)-[a-z0-9+-]+?)(?=[, \n)])', r.stdout + r.stderr)


def rng(inst):
    out = subprocess.run([BIN, '-inst', inst, '-note', '0'], capture_output=True, text=True)
    m = re.search(r'plays MIDI (\d+)\.\.(\d+)', out.stdout + out.stderr)
    return int(m.group(1)), int(m.group(2))


def vl(n):
    o = [n & 127]
    n >>= 7
    while n:
        o.append(128 | n & 127)
        n >>= 7
    return bytes(reversed(o))


def midi(path, key):
    """Velocity 100, then each of VELS but 100, each between two 100s: one key, NOTE s on, GAP s off."""
    q = 480  # (a quarter at 120 a minute: 0.5 s)
    seq = [100]
    for v in VELS:
        if v != 100:
            seq += [v, 100]
    ev = [(0, 0, bytes([0xc0, 0]))]
    for i, v in enumerate(seq):
        t = int(i * (NOTE + GAP) * 2 * q)
        ev += [(t, 2, bytes([0x90, key, v])), (t + int(NOTE * 2 * q), 1, bytes([0x80, key, 0]))]
    ev.sort(key=lambda x: x[:2])
    last, o = 0, b'\x00\xff\x51\x03\x07\xa1\x20'
    for t, _, e in ev:
        o += vl(t - last) + e
        last = t
    o += b'\x00\xff\x2f\x00'
    open(path, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, q) + b'MTrk' + struct.pack('>I', len(o)) + o)
    return seq


def loudest(x, fs, a, b):
    y = levels.k_weight(x[int(a * fs):int(b * fs)], fs) ** 2
    w = int(0.4 * fs)
    c = np.convolve(y, np.ones(w) / w, 'valid')
    return 10 * np.log10(c.max() + 1e-20)


def measure(inst):
    lo, hi = rng(inst)
    keys = sorted({int(round(lo + f * (hi - lo))) for f in (0.3, 0.5, 0.7)})
    got = {(k, v): 0.0 for k in keys for v in VELS}
    env = dict(os.environ, PJ_LINES='0', PJ_DIRECTOR='0', PJ_VOICING='0')
    with tempfile.TemporaryDirectory() as d:
        m, w = os.path.join(d, 'v.mid'), os.path.join(d, 'v.wav')
        for k in keys:
            seq = midi(m, k)
            subprocess.run([BIN, '-room', 'dry', '-reinstrument', f'*={inst}', '-play', m, '-o', w], env=env, capture_output=True)
            fs, x = wavfile.read(w)
            x = x.astype(float)
            if x.ndim > 1:
                x = x.mean(1)
            lv = [loudest(x, fs, i * (NOTE + GAP), i * (NOTE + GAP) + NOTE + 0.3) for i in range(len(seq))]
            for i, v in enumerate(seq):
                if v != 100:
                    got[k, v] = float(lv[i] - (lv[i - 1] + lv[i + 1]) / 2)
    return inst, keys, [[got[k, v] for v in VELS] for k in keys]


def main():
    if any(a.startswith('-') and a != '-emit' for a in sys.argv[1:]):  # (-h too: not the whole measurement, hours of it)
        sys.exit(__doc__)
    emit = '-emit' in sys.argv
    names = [a for a in sys.argv[1:] if not a.startswith('-')]
    src = open(os.path.join(ROOT, 'src', 'voicing.cc')).read()
    held = src[src.index('// (a section'):src.index('return 3;')]
    ones = src[src.index('"clavi", "clavi-late"'):src.index('return 1;')]
    want = re.findall(r'"([a-z0-9+-]+)"', ones + held)
    want += synths()
    want = [n for n in dict.fromkeys(want) if not names or n in names]
    with ThreadPoolExecutor(4) as ex:  # (a few at a time: the machine is shared)
        res = list(ex.map(measure, want))
    for inst, keys, rows in res:
        print(f'{inst:20s} velocity 40/64/127 against 100: ' +
              ', '.join(f'{k}: ' + ' '.join(f'{x:+.1f}' for x in (vv[0], vv[1], vv[3])) for k, vv in zip(keys, rows)) + ' dB')
    if not emit:
        return
    if names:  # (those named alone: their rows replaced, the others as they stand)
        out = os.path.join(ROOT, 'src', 'velresponse_data.h')
        s = open(out).read()
        for inst, keys, rows in res:
            row = '    {"%s", {%s}},' % (inst, ', '.join('%.1ff' % float(np.mean([r[i] for r in rows])) for i in range(len(VELS))))
            s, n = re.subn(r'^    \{"%s", \{[^}]*\}\},' % re.escape(inst), row, s, flags=re.M)
            print(row if n else f'{inst}: no row to replace')
        open(out, 'w').write(s)
        return
    L = ['// Generated by tools/velresponse.py -emit: do not edit. A held or sustained instrument\'s loudness at',
         '// velocities 40, 64, 100, 127 (dB against 100: each note\'s loudest 400 ms, K-weighted, three keys averaged, -play, dry,',
         '// the director\'s reading set aside),',
         '// for the chord voicing (src/voicing.h).',
         '#pragma once', 'namespace pajupilli {',
         'struct VelResponse {',
         '  const char* name;',
         '  float vel[4];',
         '  // (four values: a row with fewer was filled up with 0 dB at velocity 127)',
         '  template <int D>',
         '  constexpr VelResponse(const char* name_, const double (&d)[D]) : name(name_), vel{} {',
         '    static_assert(D == 4, "velresponse_data.h: a row has not its four values");',
         '    for (int i = 0; i < 4; ++i) vel[i] = float(d[i]);',
         '  }',
         '};',
         'constexpr VelResponse kVelResponses[] = {']
    for inst, keys, rows in res:
        L.append('    {"%s", {%s}},' % (inst, ', '.join('%.1ff' % float(np.mean([r[i] for r in rows])) for i in range(len(VELS)))))
    L += ['};', '}  // namespace pajupilli', '']
    open(os.path.join(ROOT, 'src', 'velresponse_data.h'), 'w').write('\n'.join(L))
    print('wrote src/velresponse_data.h')


if __name__ == '__main__':
    main()
