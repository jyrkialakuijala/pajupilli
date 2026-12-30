#!/usr/bin/env python3
"""Reads all of BMdataset once: corpus.py BMDATASET_FOLDER OUT.pickle [SHARD/SHARDS]. One row for each movement: work, composer, period, forms, movement's heading and
its parts (each once, though a score's file and its part's file both hold it), checked against each other's lengths."""
import json, pickle, re, sys, time
from collections import Counter
from lilypond import parts
root, out = sys.argv[1:3]
shard, shards = (int(x) for x in sys.argv[3].split("/")) if len(sys.argv) > 3 else (0, 1)  # (every shards-th work from shard on)
meta = json.load(open(root + "/metadata.json")); rows, start, last = [], time.time(), time.time(); dropped = Counter()
for i, (name, m) in list(enumerate(sorted(meta.items())))[shard::shards]:
    files = sorted(m["paths"]["preprocessed"], key=lambda f: not f.endswith("_score.ly")); seen, byMove = set(), {}
    for f in files:
        for p in parts(open(root + "/" + f, encoding="utf-8", errors="replace").read()):
            sig = (p["name"], len(p["notes"]), tuple(n.get("key", 0) for n in p["notes"][:40]))
            if sig in seen: continue
            seen.add(sig); byMove.setdefault((p["movement"], round(float(p["length"]))), []).append(p)
    # (movements by their Roman number; where a file has none, by their length)
    groups = {}
    for (mv, length), ps in byMove.items(): groups.setdefault(mv, []).append((length, ps))
    heads = list(m["movements"].items())
    for mv, g in groups.items():
        g.sort(key=lambda x: -len(x[1]))
        for length, ps in (g if mv == "" else g[:1]):
            rows.append(dict(work=name, composer=m["composer"], period=m["period"], forms=m["musical_form"], instruments=m["midi_instruments"], movement=mv, parts=ps, movements=heads))
        if mv: dropped["other length"] += sum(len(ps) for _, ps in g[1:])
    if time.time() - last > 60: last = time.time(); print(f"{i + 1} of {len(meta)} works, {last - start:.0f} s, about {(last - start) / (i + 1) * (len(meta) - i - 1):.0f} s left", flush=True)
pickle.dump(rows, open(out, "wb"))
c = Counter(re.sub(r"(?<=[a-z])[IVX]+[abc]?$", "", p["part"]) for r in rows for p in r["parts"]); n = [n for r in rows for p in r["parts"] for n in p["notes"] if "key" in n]
print(len({r["work"] for r in rows}), "works", len(rows), "movements", sum(len(r["parts"]) for r in rows), "parts", len(n), "notes; dropped", dict(dropped))
print("signs", Counter(x["orn"] for x in n if "orn" in x), "graces", Counter(x["graceKind"] for x in n if "graceKind" in x), "slurs", sum("(" in x.get("slur", "") for x in n), "dyn", Counter(x["dyn"] for x in n if "dyn" in x).most_common(8), "fermatas", sum("fermata" in x for x in n), "cadenza notes", sum("cadenza" in x for x in n))
print(c.most_common(150))
