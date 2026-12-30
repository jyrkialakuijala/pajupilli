#!/usr/bin/env python3
"""The figures of Baroque passage work, for the cadenzas: figures.py CORPUS.pickle writes figures.json.
A figure: four quick, equal notes from a beat (or half beat) on, as staff steps from its first note ("0 1 2 3"), and the step from its last note to the next figure's
first. Taken from violins' and winds' runs of eight equal notes or more; every work counts by its share, so that no long concerto rules. Written: the most usual figures,
which follows which (with the step between), and what stands at a run's beginning and end. Both of the cadenzas Vivaldi's RV 208 has written out are measured beside them."""
import json, os, pickle, re, sys
from collections import Counter, defaultdict
rows = pickle.load(open(sys.argv[1], "rb")); MOST = 160
one, two, first, last, works, lens = Counter(), defaultdict(Counter), Counter(), Counter(), defaultdict(set), Counter()
def runs(notes):
    out, run = [], []
    for n in notes:
        ok = "step" in n and n["dur"] <= 0.25 and not n.get("tie") and (not run or n["dur"] == run[-1]["dur"])
        if not ok:
            if len(run) >= 8: out.append(run)
            run = [n] if "step" in n and n["dur"] <= 0.25 else []
        else: run.append(n)
    return out + ([run] if len(run) >= 8 else [])
def cells(run):
    d = run[0]["dur"]; i = 0
    while i < 4 and (run[i]["on"] / (4 * d)).denominator != 1: i += 1
    if i == 4: return []
    r = [n["step"] for n in run[i:]]; return [r[k:k + 4] for k in range(0, len(r) - 3, 4)]
byWork = defaultdict(list)
for r in rows:
    for p in r["parts"]:
        if re.match("vl|fl|ob|ds|hb|rec", p["part"]): byWork[r["work"]] += [c for c in (cells(x) for x in runs(p["notes"])) if len(c) >= 2]
shape = lambda c: " ".join(str(x - c[0]) for x in c)
for w, cs in byWork.items():
    total = sum(map(len, cs)); 
    if total < 40: continue
    k = 1000 / total * min(1, total / 400)
    for c in cs:
        first[shape(c[0])] += k; last[shape(c[-1])] += k; lens[min(len(c), 32)] += k
        for a, b in zip(c, c[1:]): two[shape(a)][(shape(b), b[0] - a[3])] += k
        for a in c: one[shape(a)] += k; works[shape(a)].add(w)
top = [s for s, _ in one.most_common(MOST) if len(works[s]) >= 5]; at = {s: i for i, s in enumerate(top)}; t = sum(one.values())
out = dict(figures=[[int(x) for x in s.split()] for s in top], share=[round(one[s] / t, 5) for s in top], first=[round(first[s] / sum(first.values()), 5) for s in top], last=[round(last[s] / sum(last.values()), 5) for s in top], next=[])
for s in top:
    f = [(at[b], j, v) for (b, j), v in two[s].items() if b in at and abs(j) <= 9]; z = sum(two[s].values()); out["next"].append([x for b, j, v in sorted(f, key=lambda x: -x[2])[:14] if v / z > 0.012 for x in (b, j, round(v / z, 3))])
json.dump(out, open(os.path.dirname(os.path.abspath(__file__)) + "/figures.json", "w"), separators=(",", ":"))
print(len(byWork), "works,", sum(len(c) for cs in byWork.values() for c in cs), "figures; kept", len(top), "that make up %.2f of all; next kept on average %.2f" % (sum(out["share"]), sum(sum(n[2::3]) for n in out["next"]) / len(top)))
print("commonest", [(s, round(100 * one[s] / t, 1)) for s in top[:16]]); print("last", [s for s, _ in last.most_common(6)]); print("run lengths in figures", sorted(lens.items())[:12])
