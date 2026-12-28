#!/usr/bin/env python3
# The whistler's and each singer's tuning: near the key each was told, where are the note's first three partials, in the middle of it? (The men's
# are meant to be up to 25 cents off the piano's: barbershop.h.) voicenotes.py build/render FOLDER
import subprocess, sys
import numpy as np
render, folder = sys.argv[1:3]
bad = 0
# (keys=FILE: render writes "time seat key" there whenever a key changes)
for seat, front, bar, name in ((10, 1, 0, "whistler"), (11, 2, 4, "mezzo"), (12, 2, 0, "tenor"), (13, 2, 0, "lead"), (14, 2, 0, "baritone"), (15, 2, 0, "bass")):
    path, keys = f"{folder}/voice{seat}.wav", f"{folder}/voice{seat}.keys"
    subprocess.run([render, path, "10.4", "record=0", "room=0", "loose=0", "vibrato=0", "swell=0", f"front={front}", "intro=0", f"bar={bar}", f"solo={seat}", f"keys={keys}"], check=True, capture_output=True)
    x = np.frombuffer(open(path, "rb").read()[44:], "<f4").reshape(-1, 2).mean(1).astype(float)
    ev = [(float(a), int(s), int(k)) for a, s, k in (l.split() for l in open(keys)) if int(s) == seat]
    off = []
    for (a, _, k), (b, _, _) in zip(ev, ev[1:] + [(10.4, seat, -1)]):
        if k < 0 or b - a < 0.16: continue
        mid, half = a + 0.045 + 0.62 * (b - a), 0.05
        i, n = int((mid - half) * 48000), 4800
        y = x[i:i + n]
        if len(y) < n: continue
        f = 440 * 2 ** ((k - 69) / 12)
        # the comb of the first partials, over +-130 cents
        t, w = np.arange(n) / 48000, np.hanning(n)
        c = np.arange(-130, 131, 3)
        s = [sum(abs(np.sum(y * w * np.exp(-2j * np.pi * h * f * 2 ** (q / 1200) * t))) for h in (1, 2, 3)) for q in c]
        off.append(c[int(np.argmax(s))])
    off = np.array(off)
    wrong = int((abs(off) > 45).sum()); bad += wrong + (len(off) < 4)
    print(f"{name}: {len(off)} notes, {wrong} off by over 45 c; mean {off.mean():+.0f} c, sd {off.std():.0f}, {list(off)}", flush=True)
sys.exit(bad > 0)
