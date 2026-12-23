#!/usr/bin/env python3
"""meendscan.py BIN [ENV=VAL ...]: the shehnai's tongued close pairs (from, to within 5 semitones, 60 .. 79, velocity
90, a 70 ms gap): the second note's pitch 0.45 .. 0.85 s in against its target. Prints the pairs off by 50 c or more.
VEL=90 another velocity, GAP=0.07 another gap (s), SLUR=1 the pairs slurred: all as ENV=VAL."""
import sys, os, subprocess, struct, numpy as np, tempfile
sr = 48000; binp = sys.argv[1]; env = dict(os.environ, PJ_THREADS='1'); env.update(a.split('=') for a in sys.argv[2:]); V = env.get('VEL', '90'); GAP = float(env.get('GAP', '0.07'))
def f0(seg, tgt):
    seg = seg - seg.mean(); ac = np.correlate(seg, seg, 'full')[len(seg) - 1:]
    lo = int(sr / (tgt * 2.3)); hi = int(sr / (tgt / 2.3)); seg_ac = ac[lo:hi] / (ac[0] * (1 - np.arange(lo, hi) / len(seg)))
    k = np.nonzero(seg_ac >= 0.9 * seg_ac.max())[0]  # (the shortest lag about as good as the best: the period, not its double)
    k = k[0] + np.argmax(seg_ac[k[0]:k[0] + max(2, int(0.08 * (lo + k[0])))]); return sr / (lo + k)
bad = []; n = 0
for a in range(60, 80):
    seq = ''; tos = [b for b in range(max(60, a - 5), min(79, a + 5) + 1) if b != a]
    for b in tos: seq += f' on {a} {V} wait {0.5 - GAP:.3f} off {a} wait {GAP:.3f} on {b} {V} wait 0.9 off {b} wait 0.6'
    if env.get('SLUR'): seq = ''.join(f' on {a} {V} wait 0.5 on {b} {V} wait 0.03 off {a} wait 0.87 off {b} wait 0.6' for b in tos)
    w = tempfile.mktemp(suffix='.wav', dir=tempfile.gettempdir())
    subprocess.run([binp, '-inst', 'shehnai', '-seq', seq.strip(), '-o', w], env=env, capture_output=True)
    d = open(w, 'rb').read(); i = d.find(b'data'); x = np.frombuffer(d[i + 8:i + 8 + struct.unpack('<I', d[i + 4:i + 8])[0]], dtype='<f4').astype(float); os.remove(w)
    for j, b in enumerate(tos):
        t = j * 2.0 + 0.5; tgt = 440 * 2 ** ((b - 69) / 12); c = 1200 * np.log2(f0(x[int((t + 0.45) * sr):int((t + 0.85) * sr)][:4800], tgt) / tgt); n += 1
        if abs(c) >= 50: bad.append(f'{a}>{b}:{c:+.0f}')
    print(f'from {a} done, {len(bad)} of {n} off', flush=True)
print(len(bad), 'of', n, 'off by 50 c:', ' '.join(bad))
