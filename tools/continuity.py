#!/usr/bin/env python3
"""Continuity protocol for pajupilli instruments using Zimtohrli.

Checks two kinds of continuity across an instrument's compass and dynamics:

1. Velocity continuity (e.g. v=67, 77, 87 on key k):
   - Level monotonicity: L(v0) <= L(v1) <= L(v2)
   - Level smoothness: |L(v1) - 0.5*(L(v0) + L(v2))|
   - Zimtohrli timbre distance d(v0, v1), d(v1, v2), d(v0, v2) (raw and RMS-normalized)
     to flag sudden switches (register jumps, threshold snaps, flat spots).

2. Key-to-key (pitch-transposition) continuity (key k vs key k+1 played 2**(1/12)x slower):
   - Resamples note k+1 down by 2**(1/12) so its f0 matches note k.
   - Measures Zimtohrli distance (raw and RMS-normalized) and level step dL = L(k+1) - L(k)
     to flag register breaks, string/bridge breaks, and uneven key voicings.

Usage:
  python3 tools/continuity.py -inst clarinet --keys 64..71
  python3 tools/continuity.py -inst grand-piano --keys 36..84:4 --vel-triples 35,45,55 67,77,87
  python3 tools/continuity.py -inst slap-bass-1 --keys 28,33,38,43 --vel-triples 30,40,50 67,77,87
"""

import argparse
import concurrent.futures
import math
import os
import subprocess
import sys
import tempfile
import numpy as np
from scipy.io import wavfile
from scipy.signal import resample_poly

ZIMT_PY = os.path.expanduser('~/zimtohrli/build/lib.linux-x86_64-cpython-314')
if os.path.isdir(ZIMT_PY) and ZIMT_PY not in sys.path:
    sys.path.insert(0, ZIMT_PY)
import pyohrli  # noqa: E402


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(ROOT, 'pajupilli')
SR = 48000


def render_note(inst, key, vel, secs=0.8, mode='seq', prog=None, room='dry'):
    with tempfile.NamedTemporaryFile(suffix='.wav', delete=False) as tf:
        wav_path = tf.name
    try:
        if mode == 'seq':
            seq = f'on {key} {vel}, wait {secs:.3f}, off {key}, wait 0.1'
            cmd = [BIN, '-inst', inst, '-seq', seq, '-o', wav_path]
        else:
            # -play via a tiny temporary MIDI file
            import struct
            mid_path = wav_path + '.mid'
            tpqn = 480
            ticks = int(round(secs * 2 * tpqn))  # 120 bpm => 2 beats/sec
            ev = bytearray()
            ev += bytes([0x00, 0xFF, 0x51, 0x03, 0x07, 0xA1, 0x20])
            if prog is not None:
                ev += bytes([0x00, 0xC0, prog])
            ev += bytes([0x00, 0x90, key, vel])
            b = [ticks & 0x7F]
            t = ticks >> 7
            while t:
                b.append((t & 0x7F) | 0x80)
                t >>= 7
            ev += bytes(reversed(b)) + bytes([0x80, key, 0x00, 0x00, 0xFF, 0x2F, 0x00])
            hdr = b'MThd' + struct.pack('>IHHH', 6, 0, 1, tpqn)
            trk = b'MTrk' + struct.pack('>I', len(ev)) + ev
            with open(mid_path, 'wb') as f:
                f.write(hdr + trk)
            cmd = [BIN, '-play', mid_path, '-room', room, '-o', wav_path]
        subprocess.run(cmd, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)
        sr, x = wavfile.read(wav_path)
        if x.dtype != np.float32 and x.dtype != np.float64:
            x = x.astype(np.float64) / np.iinfo(x.dtype).max
        else:
            x = x.astype(np.float64)
        if x.ndim > 1:
            x = x.mean(axis=1)
        if sr != SR:
            raise RuntimeError(f'Expected 48000 Hz, got {sr}')
        return x
    finally:
        for p in (wav_path, wav_path + '.mid'):
            if os.path.exists(p):
                os.remove(p)


def slow_by_semitone(x):
    """Resample x so it plays 2**(1/12) times slower (1 semitone lower)."""
    ratio = 2.0 ** (1.0 / 12.0)
    # Use high-precision cubic/linear? Actually exact rational 105946 / 100000 or FFT/sinc:
    # For 48 kHz, rational 105946 / 100000 -> up=52973, down=50000 is huge;
    # instead use windowed-sinc (Kaiser) interpolation at exact fractional indices.
    n_out = int(len(x) * ratio)
    idx = np.arange(n_out, dtype=np.float64) / ratio
    # Cubic Catmull-Rom / 8-tap Lanczos sinc interpolation
    a = 4
    i0 = np.floor(idx).astype(np.int64)
    frac = idx - i0
    out = np.zeros(n_out, dtype=np.float64)
    for k in range(-a + 1, a + 1):
        d = frac - k
        # Lanczos kernel
        w = np.where(np.abs(d) < 1e-12, 1.0,
                     np.sin(np.pi * d) * np.sin(np.pi * d / a) / (np.pi * np.pi * d * d / a + 1e-30))
        w = np.where(np.abs(d) < a, w, 0.0)
        ii = np.clip(i0 + k, 0, len(x) - 1)
        out += x[ii] * w
    return out


def rms_db(x):
    return 20.0 * math.log10(float(np.sqrt(np.mean(x ** 2))) + 1e-12)


def norm_rms(x, target_rms=0.05):
    r = float(np.sqrt(np.mean(x ** 2)))
    if r < 1e-9:
        return x
    return np.clip(x * (target_rms / r), -1.0, 1.0)


def parse_keys(spec):
    keys = []
    for part in spec.split(','):
        part = part.strip()
        if '..' in part:
            rng, *step_s = part.split(':')
            a, b = [int(v) for v in rng.split('..')]
            step = int(step_s[0]) if step_s else 1
            keys.extend(range(a, b + 1, step))
        else:
            keys.append(int(part))
    return keys


def main():
    ap = argparse.ArgumentParser(description='Zimtohrli continuity protocol for pajupilli.')
    ap.add_argument('-inst', required=True, help='Instrument name (e.g. clarinet, flute, grand-piano)')
    ap.add_argument('--keys', default='48..72:4', help='Keys to check, e.g. 64..71 or 36..84:4')
    ap.add_argument('--vel-triples', nargs='+', default=['67,77,87'],
                    help='Velocity triples v0,v1,v2 to test (default: 67,77,87)')
    ap.add_argument('--key-vel', type=int, default=80, help='Velocity for key-to-key transposition test (default: 80)')
    ap.add_argument('--secs', type=float, default=0.7, help='Note duration in seconds (default: 0.7)')
    ap.add_argument('--win', default='0.05,0.55', help='Analysis window t0,t1 in seconds (default: 0.05,0.55)')
    ap.add_argument('--mode', choices=['seq', 'play'], default='seq', help='Render mode (default: seq)')
    ap.add_argument('--prog', type=int, default=None, help='GM program (0-127) for --mode play')
    ap.add_argument('--no-keys', action='store_true', help='Skip key-to-key transposition check')
    ap.add_argument('--no-vel', action='store_true', help='Skip velocity continuity check')
    ap.add_argument('--thresh', type=float, default=0.010, help='Zimtohrli normalized distance threshold for TIMBRE flags (default: 0.010)')
    ap.add_argument('-j', '--jobs', type=int, default=8, help='Parallel render jobs (default: 8)')
    args = ap.parse_args()

    keys = parse_keys(args.keys)
    t0, t1 = [float(v) for v in args.win.split(',')]
    i0, i1 = int(t0 * SR), int(t1 * SR)
    z = pyohrli.Pyohrli()

    if not args.no_vel:
        print(f'=== Velocity Continuity: {args.inst} ({args.mode}, win={t0:.2f}..{t1:.2f}s) ===')
        print(f'{"key":>4s} {"v0..v1..v2":>12s} | {"L0":>6s} {"L1":>6s} {"L2":>6s} {"curv":>6s} | '
              f'{"d01":>6s} {"d12":>6s} {"d02":>6s} | {"dn01":>6s} {"dn12":>6s} {"dn02":>6s} | flag')
        vel_tasks = []
        for k in keys:
            for vt in args.vel_triples:
                v0, v1, v2 = [int(v) for v in vt.split(',')]
                vel_tasks.extend([(k, v0), (k, v1), (k, v2)])
        vel_tasks = list(dict.fromkeys(vel_tasks))
        vel_cache = {}
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
            futs = {ex.submit(render_note, args.inst, k, v, args.secs, args.mode, args.prog): (k, v)
                    for k, v in vel_tasks}
            for fut in concurrent.futures.as_completed(futs):
                vel_cache[futs[fut]] = fut.result()[i0:i1]
        for k in keys:
            for vt in args.vel_triples:
                v0, v1, v2 = [int(v) for v in vt.split(',')]
                s0, s1, s2 = vel_cache[(k, v0)], vel_cache[(k, v1)], vel_cache[(k, v2)]
                l0, l1, l2 = rms_db(s0), rms_db(s1), rms_db(s2)
                curv = abs(l1 - 0.5 * (l0 + l2))
                d01 = z.distance(s0, s1)
                d12 = z.distance(s1, s2)
                d02 = z.distance(s0, s2)
                n0, n1, n2 = norm_rms(s0), norm_rms(s1), norm_rms(s2)
                dn01 = z.distance(n0, n1)
                dn12 = z.distance(n1, n2)
                dn02 = z.distance(n0, n2)
                flags = []
                if not (l0 <= l1 + 0.2 and l1 <= l2 + 0.2):
                    flags.append('NON-MONO')
                if curv > 3.0:
                    flags.append('CURV>3dB')
                if l2 - l0 < 0.3 and d02 < 0.002:
                    flags.append('FLAT')
                if max(dn01, dn12) > args.thresh:
                    flags.append('TIMBRE-JUMP')
                print(f'{k:4d} {v0:3d}/{v1:3d}/{v2:3d} | {l0:6.1f} {l1:6.1f} {l2:6.1f} {curv:6.2f} | '
                      f'{d01:6.4f} {d12:6.4f} {d02:6.4f} | {dn01:6.4f} {dn12:6.4f} {dn02:6.4f} | {" ".join(flags)}')

    if not args.no_keys:
        print(f'\n=== Key-to-Key Transposition Continuity (k vs k+1 * 2^(-1/12)): {args.inst} v={args.key_vel} ===')
        print(f'{"k->k+1":>8s} | {"L(k)":>6s} {"L(k+1)":>6s} {"dL":>6s} | {"z_raw":>7s} {"z_norm":>7s} | flag')
        # Render consecutive pairs k, k+1 in parallel
        need_keys = sorted({kk for k in keys for kk in (k, k + 1)})
        cache = {}
        with concurrent.futures.ThreadPoolExecutor(max_workers=args.jobs) as ex:
            futs = {ex.submit(render_note, args.inst, kk, args.key_vel, args.secs, args.mode, args.prog): kk
                    for kk in need_keys}
            for fut in concurrent.futures.as_completed(futs):
                cache[futs[fut]] = fut.result()
        for k in keys:
            sk = cache[k][i0:i1]
            sk1_raw = cache[k + 1]
            sk1_slow = slow_by_semitone(sk1_raw)[i0:i1]
            lk, lk1 = rms_db(sk), rms_db(sk1_raw[i0:i1])
            dl = lk1 - lk
            z_raw = z.distance(sk, sk1_slow)
            z_norm = z.distance(norm_rms(sk), norm_rms(sk1_slow))
            flags = []
            if abs(dl) > 5.0:
                flags.append('LEVEL-STEP')
            if z_norm > args.thresh:
                flags.append('TIMBRE-BREAK')
            print(f'{k:3d}->{k+1:3d} | {lk:6.1f} {lk1:6.1f} {dl:+6.1f} | {z_raw:7.4f} {z_norm:7.4f} | {" ".join(flags)}')


if __name__ == '__main__':
    main()
