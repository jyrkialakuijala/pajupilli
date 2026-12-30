#!/usr/bin/env python3
"""Packs the learned models and figures into ../players_data.js, a classic script (const PLAYERS_DATA), so that a page needs no request for them."""
import json, os
H = os.path.dirname(os.path.abspath(__file__)); L = lambda n: json.load(open(f"{H}/{n}.json"))
d = dict(signs=L("model_signs"), slurs=L("model_slurs"), playing=L("model_playing"), figures=L("figures"), instruments={k: v for k, v in L("instruments").items() if k != "note"})
for k in ("signs", "slurs", "playing"): d[k] = {a: b for a, b in d[k].items() if a in ("inputs", "hidden", "outputs", "mean", "sd", "w1", "b1", "w2", "b2", "sdOut", "baseLog")}
open(H + "/../players_data.js", "w").write("// Made by learn/pack_models.py: what players.js has learned. Not to be edited.\nconst PLAYERS_DATA = " + json.dumps(d, ensure_ascii=False, separators=(",", ":")) + ";\nif (typeof module !== \"undefined\") module.exports = PLAYERS_DATA;\n")
print(os.path.getsize(H + "/../players_data.js"), "bytes")
