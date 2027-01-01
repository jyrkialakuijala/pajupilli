#!/usr/bin/env python3
"""The bongos' and the open congas' level by the stroke's velocity (src/drumkit.cc, PJ_HD_ROWS).

    tools/handcal.py [--bin ./pajupilli] [--strokes 16] [--calibrated]

Each stroke's loudest 400 ms, K-weighted, against the piano as tools/gmcompare.py's kits have it, uncalibrated
(--calibrated: as a file's velocities are heard); the strokes off the beat, a second apart, averaged in power.
"""
import argparse, math, os, re, struct, subprocess, sys, tempfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
_argv = sys.argv; sys.argv = _argv[:1]
import gmcompare as g
sys.argv = _argv
import numpy as np

KEYS, VELS = (60, 61, 63, 64), (16, 32, 48, 64, 80, 96, 112, 127)


def level(binary, work, v, strokes, calibrated):
    mid, wav = os.path.join(work, 'h.mid'), os.path.join(work, 'h.wav')
    lay = [(k, 0.25 + i * len(KEYS) + j) for i in range(strokes) for j, k in enumerate(KEYS)]  # (key, s; 120 a minute)
    ev = [(0, bytes([0xC0, 0])), (0, bytes([0x90, 60, 1])), (48, bytes([0x80, 60, 0]))]
    ev += [(round((t + d) * 960), bytes([0x99, k, v if d == 0 else 0])) for k, t in lay for d in (0, 0.9)]
    ev.sort(key=lambda e: e[0])
    body, last = bytearray(), 0
    for t, e in ev: body += g.sc._enc_vlq(t - last) + e; last = t
    body += g.sc._enc_vlq(960) + b'\xff\x2f\x00'
    open(mid, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, 480) + b'MTrk' + struct.pack('>I', len(body)) + bytes(body))
    env = dict(os.environ, PJ_PLAY_VELMEDIAN='1000', PJ_HAND_ACCENTS='0', **({} if calibrated else dict(PJ_NODRUMCAL='1')))
    r = subprocess.run([binary, '-director', 'off', '-play', mid, '-o', wav], env=env, capture_output=True, text=True)
    if r.returncode: raise RuntimeError(r.stderr[-2000:])
    x = g.sc.load_wav(wav)
    m = re.search(r'peak [\d.]+: the whole song (-?[\d.]+) dB down', r.stdout + r.stderr)
    if m: x = x * 10 ** (-float(m.group(1)) / 20)  # (the mastering undone)
    c = np.concatenate([[0], np.cumsum((g.sc.kweight(x) ** 2).sum(axis=1))]); B = int(0.4 * g.FS)
    out = {}
    for k in KEYS:
        p = []
        for t in (t for kk, t in lay if kk == k):
            at = np.arange(int(t * g.FS), min(int((t + 0.95) * g.FS), len(c) - 1) - B, 960)
            p.append(((c[at + B] - c[at]) / B).max())
        out[k] = 10 * math.log10(np.mean(p) + 1e-12) - g.KIT_PIANO_AS_SET
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--bin', default=os.path.join(g.ROOT, 'pajupilli'))
    ap.add_argument('--strokes', type=int, default=16)
    ap.add_argument('--calibrated', action='store_true')
    a = ap.parse_args()
    R = {}
    with tempfile.TemporaryDirectory() as work:
        for v in VELS:
            R[v] = level(os.path.abspath(a.bin), work, v, a.strokes, a.calibrated)
            print('velocity %3d: ' % v + '  '.join('key %d %6.1f dB' % kv for kv in R[v].items()), flush=True)


if __name__ == '__main__':
    main()
