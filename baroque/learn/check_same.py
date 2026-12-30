#!/usr/bin/env python3
"""The features of tables.py for lines given as JSON on the standard input (../players_test.cjs asks, to compare its own)."""
import json, sys
import numpy as np
from tables import features, tonic
out = []
for r in json.load(sys.stdin):
    on, dur, key = (np.array([n[k] for n in r["notes"]], float) for k in ("on", "length", "key")); ms = r["meters"] or [[0, 4, 4]]
    ton = tonic(key.astype(int), dur / 480); f = lambda t: [m for m in ms if m[0] <= t + 0.01][-1]
    out.append(dict(key=[int(ton[0]), bool(ton[1])], X=features(on / 480, dur / 480, key.astype(int), f, ton).tolist()))
print(json.dumps(out))
