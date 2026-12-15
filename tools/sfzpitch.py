#!/usr/bin/env python3
"""The pitch through a sforzando, by instrument (Sforzando.md, step 4).

    tools/sfzpitch.py [-bin PAJUPILLI] [-env NAME=VALUE ...] [-v] [INSTRUMENT ...]

Each instrument plays one line (-play, a MIDI file, so the conductor reads the sforzandi as in a piece): 6 held notes
over its middle, 1.6 s each, 0.6 s apart, velocity 100, each under the expression (CC 11) the way Lucarelli's
Beethoven draws a sforzando: 47 before, 77 at the note's start, falling straight back to 47 over 0.37 s. The same line
is played again with the expression held at 47 (the piano the sforzando falls to). Per note, the pitch (the
autocorrelation's peak near the written key, parabolic, 25 ms frames every 5 ms, the mono sum) in cents against the
written key, in three windows: the spike (20-80 ms after the start), the drop (120-400 ms) and the settled note
(0.8-1.4 s); printed per instrument as the means over the notes, sforzando against flat, and their difference. The
table (Sforzando.md): the flute and the oboe go sharp on the spike, the clarinet flat; each player corrects it.
One render at a time (the machine is shared), PJ_THREADS=2, nice 19; progress as each render ends.
"""
import os
import subprocess
import sys
import tempfile
import time

import numpy as np
from scipy.io import wavfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
# name: (GM program 0-based, keys)
INSTRUMENTS = {
    "flute": (73, [67, 72, 74, 79, 81, 84]),
    "oboe": (68, [62, 65, 69, 72, 74, 77]),
    "clarinet": (71, [53, 58, 62, 67, 72, 77]),
    "bassoon": (70, [41, 46, 50, 53, 57, 60]),
    "horn": (60, [48, 53, 57, 60, 64, 67]),
    "trumpet": (56, [60, 64, 67, 70, 72, 76]),
    "violin": (40, [62, 67, 69, 74, 79, 84]),
    "cello": (42, [43, 48, 50, 55, 57, 62]),
}
DIV, BPM = 480, 60  # (a beat a second: ticks are seconds x 480)
NOTE, GAP = 1.6, 0.6
WINDOWS = {"spike": (0.020, 0.080), "drop": (0.120, 0.400), "settled": (0.8, 1.4)}


def vlq(n):
    out = [n & 0x7f]
    n >>= 7
    while n:
        out.append(0x80 | (n & 0x7f))
        n >>= 7
    return bytes(reversed(out))


def write_mid(path, program, keys, sfz):
    ev = []  # (tick, bytes)
    t0 = 0.5
    ev.append((0, bytes([0xc0, program])))
    ev.append((0, bytes([0xb0, 11, 47])))
    for i, k in enumerate(keys):
        on = t0 + i * (NOTE + GAP)
        if sfz:
            ev.append((round(on * DIV), bytes([0xb0, 11, 77])))
            for j in range(1, 10):
                ev.append((round((on + 0.37 * j / 9) * DIV), bytes([0xb0, 11, round(77 - 30 * j / 9)])))
        ev.append((round(on * DIV), bytes([0x90, k, 100])))
        ev.append((round((on + NOTE) * DIV), bytes([0x80, k, 0])))
    ev.sort(key=lambda e: (e[0], 0 if e[1][0] & 0xf0 == 0xb0 else 1))
    trk = bytearray(b"\x00\xff\x51\x03" + (60000000 // BPM).to_bytes(3, "big"))
    last = 0
    for t, b in ev:
        trk += vlq(t - last) + b
        last = t
    trk += b"\x00\xff\x2f\x00"
    with open(path, "wb") as f:
        f.write(b"MThd" + (6).to_bytes(4, "big") + (0).to_bytes(2, "big") + (1).to_bytes(2, "big") + DIV.to_bytes(2, "big"))
        f.write(b"MTrk" + len(trk).to_bytes(4, "big") + bytes(trk))
    return [t0 + i * (NOTE + GAP) for i in range(len(keys))]


def pitch_track(x, sr, f_exp, t_from, t_to):
    """Cents against f_exp, frame by frame (25 ms, 5 ms hop) within [t_from, t_to)."""
    n = int(0.025 * sr)
    lo, hi = int(sr / (f_exp * 1.12)), int(sr / (f_exp / 1.12)) + 1
    out = []
    t = t_from
    while t + 0.025 <= t_to:
        a = int((t - 0.0125) * sr)
        seg = x[max(0, a):a + n + hi + 1]
        if len(seg) < n + hi + 1:
            break
        f = seg[:n]
        e0 = float(np.dot(f, f))
        if e0 > 1e-10:
            r = np.array([np.dot(f, seg[l:l + n]) / np.sqrt(e0 * np.dot(seg[l:l + n], seg[l:l + n]) + 1e-20) for l in range(lo, hi + 1)])
            i = int(np.argmax(r))
            if 0 < i < len(r) - 1 and r[i] > 0.6:
                d = 0.5 * (r[i - 1] - r[i + 1]) / (r[i - 1] - 2 * r[i] + r[i + 1])
                out.append(1200 * np.log2(sr / (lo + i + d) / f_exp))
        t += 0.005
    return out


def main(argv):
    binp = os.path.join(ROOT, "pajupilli")
    env = dict(os.environ, PJ_THREADS="2")
    names, verbose = [], False
    i = 0
    while i < len(argv):
        if argv[i] == "-bin":
            binp = argv[i + 1]; i += 2
        elif argv[i] == "-env":
            k, v = argv[i + 1].split("=", 1); env[k] = v; i += 2
        elif argv[i] == "-v":
            verbose = True; i += 1
        else:
            names.append(argv[i]); i += 1
    names = names or list(INSTRUMENTS)
    tmp = tempfile.mkdtemp(prefix="sfzpitch-", dir=os.environ.get("TMPDIR"))
    jobs = [(n, s) for n in names for s in (True, False)]
    start = time.time()
    res = {}
    for j, (name, sfz) in enumerate(jobs):
        prog, keys = INSTRUMENTS[name]
        mid = os.path.join(tmp, f"{name}_{int(sfz)}.mid")
        wav = mid[:-4] + ".wav"
        ons = write_mid(mid, prog, keys, sfz)
        subprocess.run(["nice", "-n", "19", binp, "-play", mid, "-o", wav], env=env, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL, check=True)
        sr, x = wavfile.read(wav)
        x = (x.astype(np.float64).mean(axis=1) if x.ndim > 1 else x.astype(np.float64))
        per = {w: [] for w in WINDOWS}
        for on, k in zip(ons, keys):
            f = 440 * 2 ** ((k - 69) / 12)
            for w, (a, b) in WINDOWS.items():
                c = pitch_track(x, sr, f, on + a, on + b)
                per[w].append(float(np.median(c)) if c else float("nan"))
        res[(name, sfz)] = per
        el = time.time() - start
        print(f"[{j + 1}/{len(jobs)}] {name} {'sfz' if sfz else 'flat'}  {el:.0f} s, ~{el / (j + 1) * (len(jobs) - j - 1):.0f} s left", flush=True)
        if verbose:
            for w in WINDOWS:
                print(f"    {w:8s} " + " ".join(f"{v:+6.1f}" for v in per[w]), flush=True)
    print("\ncents against the written key (means over the notes): sforzando / flat / difference")
    print(f"{'':10s}" + "".join(f"{w:>24s}" for w in WINDOWS))
    for name in names:
        row = f"{name:10s}"
        for w in WINDOWS:
            a = np.nanmean(res[(name, True)][w]); b = np.nanmean(res[(name, False)][w])
            row += f"{a:+8.1f}{b:+8.1f}{a - b:+8.1f}"
        print(row, flush=True)


if __name__ == "__main__":
    main(sys.argv[1:])
