#!/usr/bin/env python3
"""Every reed's notes in the first bars, against what the arranger wrote: wrong notes, tuning (cents), how soon each speaks.
  notes.py RENDER WORKDIR [SECONDS]   (RENDER: build/render; each reed alone, dry of the record, no vibrato, a tight section)"""
import subprocess, sys
import numpy as np
render, work, secs = sys.argv[1], sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else 21
NAMES = {"C": 0, "Db": 1, "D": 2, "Eb": 3, "E": 4, "F": 5, "Gb": 6, "G": 7, "Ab": 8, "A": 9, "Bb": 10, "B": 11}
key = lambda t: NAMES[t[:-1]] + 12 * (int(t[-1]) + 1)
test = str(__import__("pathlib").Path(render).parent / "reeds_test")
beat, share = 60 / 92, 0.64
def swung(b):
    w, p = int(b), b - int(b)
    return w + (p * 2 * share if p < .5 else share + (p - .5) * 2 * (1 - share))
notes = []
for line in subprocess.run([test, "show"], capture_output=True, text=True).stdout.splitlines():
    f = line.split()
    if len(f) < 7 or "." not in f[0]: continue
    if len(f[1]) < 3 and f[2].isdigit() and len(f[2]) == 1: f = [f[0], f[1] + f[2]] + f[3:]   # (a chord printed in two)
    bar, b, h = f[0].split(".")
    notes.append(((int(bar) - 1) * 4 + int(b) - 1 + int(h) / 10, [key(k) for k in f[2:7]]))
bad = 0
for seat, name in enumerate(["clarinet", "alto 1", "alto 2", "tenor 1", "tenor 2"]):
    path = f"{work}/note{seat}.wav"
    subprocess.run([render, path, str(secs), "record=0", "room=0", "loose=0", "vibrato=0", "swell=0", "late=0", "front=0", "intro=0", "phrasing=0", "bounce=0", "move=0", f"solo={seat}"], check=True, capture_output=True)
    x = np.frombuffer(open(path, "rb").read()[44:], "<f4").reshape(-1, 2)[:, 0].astype(float)
    errs, slow = [], []
    for i, (at, keys) in enumerate(notes):
        on = 0.15 + 0.08 + swung(at) * beat
        nxt = 0.23 + swung(notes[i + 1][0]) * beat if i + 1 < len(notes) else on + beat
        end = min(nxt, on + 2 * beat)
        if end > secs - .1: break
        a, b = int((on + 0.45 * (end - on)) * 48000), int((end - 0.03) * 48000)
        want = 440 * 2 ** ((keys[seat] - 69) / 12)
        seg = x[a:b] * np.hanning(b - a)
        spec = np.abs(np.fft.rfft(seg, 1 << 18)); hz = 48000 / (1 << 18)
        # The pitch by harmonics together, over -14 .. +14 semitones from the note wanted.
        cand = want * 2 ** (np.arange(-1400, 1401, 2) / 1200)
        # (what lies half way between a candidate's partials speaks against it: it is then an octave too high)
        at_ = lambda h: np.log(1e-4 * spec.max() + spec[(cand * h / hz).round().astype(int)])
        score = sum(at_(h) - 0.5 * at_(h - 0.5) for h in range(1, 7))
        c = 1200 * np.log2(cand[score.argmax()] / want)
        errs.append(c)
        if abs(c) > 25: bad += 1; print(f"  {name}: note {i} at beat {at}, key {keys[seat]}: {c:+.0f} c")
    e = np.array(errs); near = e[abs(e) <= 25]
    print(f"{name}: {len(e)} notes, {len(e) - len(near)} off by over 25 c; the others {near.mean():+.1f} c, sd {near.std():.1f}")
sys.exit(bad > 0)
