#!/usr/bin/env python3
"""Is each of a scene's sounds heard over the band? For every sound of the opening and of the first glimpse: how far it is over the band in the third of an octave where it
is best heard, at its best moment (dB; under -4: masked).  traps_heard.py build/render FOLDER [SCENE [ENERGY HUMOUR]]"""
import subprocess, sys
import numpy as np
render, folder = sys.argv[1:3]
scene, energy, humour = (sys.argv[3:] + ["1", ".34", ".5"][len(sys.argv) - 3:])[:3]
NAMES = ["tick", "tock", "engine bell", "telephone", "alarm", "rail joint", "drop", "train whistle", "kettle", "chuff", "steam",
         "type key", "margin bell", "coin", "putt", "thump", "carriage", "crank", "klaxon", "rev", "spin", "bang", "slosh", "tsi", "thunder", "rain", "ump", "beep", "factory whistle",
         "cuckoo", "tit", "blackbird", "finch", "owl", "moo", "baa", "oink", "howl", "howl back", "rooster", "fire", "match",
         "shoe", "heel", "crowd", "glide", "toe pick", "bling", "blong", "announcer", "starter", "big idle", "great bell", "middle bell", "small bell", "wave", "wind", "gull", "foghorn", "cup", "glass", "talk", "cricket", "frog", "needle", "clave", "castanet", "cowbell", "conga low", "conga high", "guiro", "maraca", "snare"]
SECS = "26"
def play(what, *more):
    f = f"{folder}/heard{scene}{energy}{humour}{what}"
    subprocess.run([render, f + ".wav", SECS, "front=0", f"energy={energy}", f"humour={humour}", f"scene={scene}", f"keys={f}.keys", *more], check=True, capture_output=True)
    x = np.frombuffer(open(f + ".wav", "rb").read()[44:], "<f4").reshape(-1, 2).mean(1)
    n, h = 2048, 512
    p = np.abs(np.fft.rfft(np.stack([x[i:i + n] * np.hanning(n) for i in range(0, len(x) - n, h)]), axis=1)) ** 2
    hz = np.arange(n // 2 + 1) * 48000 / n
    bands = [(hz >= c / 2 ** (1 / 6)) & (hz < c * 2 ** (1 / 6)) for c in 1000 * 2 ** (np.arange(-9, 8) / 3)]
    return np.stack([p[:, b].sum(1) for b in bands], 1) + 1e-9, f + ".keys"
band, _ = play("band", "mute=16")
traps, keys = play("traps", "solo=16")
events = [(float(a), int(k)) for a, s, k in (l.split() for l in open(keys)) if int(s) == 16 and int(k) >= 0]
best = {}
for t, k in events:
    i = int(t * 48000 / 512)
    if i + 24 < len(band): best.setdefault(k, []).append(10 * np.log10((traps[i:i + 24] / band[i:i + 24]).max()))
bad = 0
for k, v in sorted(best.items()):
    bad += np.median(v) < -4
    print(f"scene {scene} energy {energy} humour {humour}: {NAMES[k]:14s} {len(v):3d} times, over the band by {np.median(v):+.0f} dB (least {min(v):+.0f}, most {max(v):+.0f})", flush=True)
sys.exit(int(bad > 0))
