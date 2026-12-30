#!/usr/bin/env python3
"""The probability distribution of the Baroque orchestra's instruments, from scorings: instruments.py SCRATCH writes instruments.json and ../Instruments.md
(with rosters.json: numbers of players that are documented).
SCRATCH holds scorings_raw.json (Wikipedia's lists of Bach's cantatas and of Vivaldi's works) and corpus.pickle (corpus.py). One work counts once.
Shares of a group of works are drawn towards the mean of all groups with the weight of A works (a Beta prior): a small group says little by itself.
"""
import json, os, pickle, re, sys
from collections import Counter, defaultdict
from math import sqrt
S = sys.argv[1]; HERE = os.path.dirname(os.path.abspath(__file__)); A = 5.0
WORD = [("violins? in tromba marina", "violin"), ("viola d'amore", "viola d'amore"), ("viole all'inglese", "viola da gamba"), ("harpsichord", "obbligato harpsichord"), ("violin", "violin"), ("viola", "viola"), ("cello", "solo cello"), ("double bass", "violone"), ("corni|horn", "horn"),
        ("trumpet", "trumpet"), ("timpani", "timpani"), ("flautino|recorder", "recorder"), ("flute", "traverso"), ("oboe", "oboe"), ("bassoon", "bassoon"), ("clarinet", "clarinet"), ("chalumeau", "chalumeau"),
        ("lute|theorb", "lute"), ("mandolin", "mandolin"), ("organ", "obbligato organ"), ("musette", "musette")]
CODE = {"vl": "violin", "vls": "violin", "vlrip": "violin", "vlrp": "violin", "vlir": "violin", "vliir": "violin", "vlirip": "violin", "vliirip": "violin", "vlsolo": "violin", "ds": "violin", "hc": "viola", "tl": "viola", "taille": "viola", "vla": "viola", "vlt": "viola", "vc": "cello part", "vlc": "cello part",
        "cb": "violone", "vlg": "violone", "vdg": "viola da gamba", "vlam": "viola d'amore", "ob": "oboe", "hb": "oboe", "fl": "flute (traverso or recorder)", "flt": "flute (traverso or recorder)", "rec": "flute (traverso or recorder)", "fg": "bassoon", "tp": "trumpet", "tb": "trumpet", "cl": "clarinet", "ch": "chalumeau",
        "cr": "horn", "tmp": "timpani", "tm": "timpani", "tmb": "trombone", "lt": "lute", "org": "obbligato organ", "og": "obbligato organ", "ogs": "obbligato organ", "cembalo": "obbligato harpsichord",
        **{v: "voices" for v in "soprano alto tenore basso voce canto baritono cantouno cantodue altouno tenoreuno tenoredue bassouno clorinda tancredi testo".split()}}
STRINGS = {"violin": 2, "viola": 1}
works = []  # {group, key, parts}
for r in json.load(open(S + "/scorings_raw.json")):
    if r["src"] == "Bach cantata":
        p = dict(r["parts"]); solo = p.pop("solo violin", 0)
        if solo: p["violin"] = p.get("violin", 0) + solo
        works.append(dict(id=r["id"], group="cantata, Bach", key=r["key"], parts=p))
    elif r["genre"] in ("Concerto", "Sinfonia") and "strings" in r["text"].lower() or r["text"] == "Strings":
        text = re.sub(r"\([^)]*\)", "", r["text"].lower()); p = Counter(STRINGS)
        for item in text.split(","):
            if "string" in item: continue
            n = int((re.search(r"\d+", item) or [1])[0])
            for w, name in WORD:
                if re.search(w, item): p[name] += n; break
        works.append(dict(id=r["id"], group="concerto, Vivaldi", key=r["key"], parts=dict(p)))
rows = defaultdict(list)
for r in pickle.load(open(S + "/corpus.pickle", "rb")): rows[r["work"]].append(r)
MANY = 4  # (upper parts, from which a piece without voices counts as an orchestra's and not as chamber music)
for w, rs in rows.items():
    if "vivaldi" in w and re.search("concerto|sinfonia", w): continue  # (in the list above)
    p = {}
    for r in rs:
        c = defaultdict(set)
        for q in r["parts"]:
            stem = re.sub(r"(?<=[a-z])[IVX]+[abc]?(?=(rip|r|s)?$)", "", q["part"]).lower(); name = CODE.get(stem)
            if name: c[name].add(q["part"])
        for k, v in c.items(): p[k] = max(p.get(k, 0), len(v))
    if not p: continue
    f = rs[0]["forms"]; upper = sum(v for k, v in p.items() if k not in ("voices", "cello part", "violone"))
    group = "vocal works, others" if p.get("voices") else "chamber music" if upper < 3 or ("sonata" in f and upper < MANY) else "concerto, others" if {"concerto", "concerto_grosso"} & set(f) else "suite and ouverture" if {"suite", "ouverture"} & set(f) else "sinfonia and others"
    k = next((q["keys"][0] for r in rs for q in r["parts"] if q["keys"]), None)  # (the data's own list of keys leaves out the flats)
    key = ["C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"][k[1]] + (" minor" if k[2] else " major") if k else ""
    p.pop("voices", None); works.append(dict(id=w, group=group, key=key.strip(), parts=p))
groups = sorted({w["group"] for w in works}, key=lambda g: -sum(w["group"] == g for w in works)); inst = Counter(k for w in works for k in w["parts"])
inst = [k for k, v in inst.most_common() if v >= 2]
def interval(k, n, prior, a=A):
    """Mean and 90 % interval of the Beta posterior (its quantiles by summing the density)."""
    x, y = k + a * prior, n - k + a * (1 - prior); N = 2000; from math import log, exp
    d = [(x - 1) * log((i + .5) / N) + (y - 1) * log(1 - (i + .5) / N) for i in range(N)]; top = max(d); d = [exp(v - top) for v in d]; t = sum(d); s, lo, hi = 0, None, None
    for i, v in enumerate(d):
        s += v / t
        if lo is None and s >= .05: lo = (i + .5) / N
        if hi is None and s >= .95: hi = (i + .5) / N
    return x / (x + y), lo, hi
orch = [g for g in groups if g != "chamber music"]; data = {"groups": {}, "note": "share: of works with the instrument; parts: how many of it where it plays"}
raw = {g: {k: sum(k in w["parts"] for w in works if w["group"] == g) / sum(w["group"] == g for w in works) for k in inst} for g in groups}
pool = {k: max(1e-3, sum(raw[g][k] for g in orch) / len(orch)) for k in inst}  # (every kind of orchestral music weighs alike: the lists' lengths are chance)
for g in groups:
    ws = [w for w in works if w["group"] == g]; row = {}
    for k in inst:
        has = [w["parts"][k] for w in ws if k in w["parts"]]; m, lo, hi = interval(len(has), len(ws), min(pool[k], 0.999))
        row[k] = dict(share=round(m, 3), low=round(lo, 3), high=round(hi, 3), works=len(has), parts={str(c): round(n / len(has), 2) for c, n in sorted(Counter(has).items())})
    pat = Counter(tuple(sorted(w["parts"].items())) for w in ws)
    data["groups"][g] = dict(works=len(ws), instruments=row, scorings=[[dict(p), n] for p, n in pat.most_common()])
data["all"] = {k: round(sum(data["groups"][g]["instruments"][k]["share"] for g in orch) / len(orch), 3) for k in inst}
# How the winds and timpani depend on each other and on the key, over the orchestral works.
o = [w for w in works if w["group"] in orch]; base = lambda k, ws: (sum(k in w["parts"] for w in ws) + 1e-9) / max(1, len(ws)); pairs = []
W = [k for k in ("trumpet", "timpani", "horn", "oboe", "oboe d'amore", "oboe da caccia", "bassoon", "recorder", "traverso", "trombone", "cornett") if k in inst]
b = [w for w in works if w["group"] == "cantata, Bach"]
data["given (Bach's cantatas)"] = {k: {j: [round((sum(j in w["parts"] and k in w["parts"] for w in b) + 2 * base(j, b)) / (sum(k in w["parts"] for w in b) + 2), 2), sum(k in w["parts"] for w in b)] for j in W if j != k} for k in W}
tonic = lambda w: (w["key"][:1].upper() + w["key"][1:]).replace("-sharp", "#").replace("-flat", "b").replace(" sharp", "#").replace(" flat", "b").replace("♯", "#").replace("♭", "b")
bykey = defaultdict(list); [bykey[tonic(w)].append(w) for w in o if re.match(r"^[A-G][#b]? (major|minor)$", tonic(w))]
data["by key"] = {key: dict(works=len(ws), **{k: round((sum(k in w["parts"] for w in ws) + A * base(k, o)) / (len(ws) + A), 3) for k in W}) for key, ws in sorted(bykey.items(), key=lambda x: -len(x[1])) if len(ws) >= 8}
json.dump(data, open(HERE + "/instruments.json", "w"), indent=0, ensure_ascii=False)
pc = lambda x: f"{100 * x:.0f}"; T = []; row = lambda *c: T.append("| " + " | ".join(str(x) for x in c) + " |"); NAME = {"cello part": "cello, a part of its own", "solo cello": "cello, solo"}
def table(head, rows): T.append(""); row(*head); T.append("|" + "---|" * len(head)); [row(*r) for r in rows]; T.append("")
common = [k for k in sorted(inst, key=lambda k: -data["all"][k]) if max(data["groups"][g]["instruments"][k]["low"] for g in groups) >= 0.01 or data["all"][k] >= 0.01]
n = {g: data["groups"][g]["works"] for g in groups}; roster = json.load(open(HERE + "/rosters.json")); CHAIR = ["violin", "viola", "cello", "violone", "oboe", "flute", "bassoon", "horn", "trumpet", "timpani", "lute"]
share = [{k: r.get(k, 0) / sum(r.get(j, 0) for j in CHAIR) for k in CHAIR} for r in roster]; data["chairs"] = {k: round(sum(s[k] for s in share) / len(share), 3) for k in CHAIR}; data["rosters"] = roster; json.dump(data, open(HERE + "/instruments.json", "w"), indent=0, ensure_ascii=False)
T.append(f"""# How likely each instrument is in a Baroque orchestra

Made by `learn/instruments.py` from {sum(n.values())} scorings. Two different questions, two answers: is the instrument in the piece at all (1), and what does a given chair in the band hold (3).

**In short:** two violin parts and continuo nearly always, a viola nearly always; oboes in a third of the orchestral works; flutes and bassoons with a part of their own in a quarter and a sixth;
trumpets in one of eleven, horns and timpani in one of seventeen. In a band of players, about four chairs in ten are violins.
The winds are **not independent**: trumpets bring timpani and oboes, horns shut trumpets out, and the key decides much. So a band is drawn whole (`Players.drawBand`), never instrument by instrument.

## 1. The chance that a work has the instrument (%)

With 90 % intervals, each group drawn towards the mean of the groups by the weight of {A:.0f} works. "All orchestral" weighs the kinds of orchestral music alike, because how long each list is, is chance.""")
table(["instrument", "all orchestral"] + [f"{g} ({n[g]})" for g in groups], [[NAME.get(k, k), "**" + pc(data["all"][k]) + "**"] + [f"{pc(d['share'])} ({pc(d['low'])}–{pc(d['high'])})" for d in (data["groups"][g]["instruments"][k] for g in groups)] for k in common])
T.append("""What the numbers do not say:

- **The continuo** (a bass and a keyboard, often a lute) is in practically every work. The lists name it so unevenly that it is left out of the table.
- **Bassoon, cello and violone** played the bass without being named. Their shares are those of parts of their own: a lower bound for their sound.
- **"Flute"** is not told apart in the third source: traverso and recorder are separate only for Bach and Vivaldi.
- Bach and Vivaldi are most of the sample (each counts as one kind). France, England, Spain and the time before 1690 are thin: read those columns by their intervals.
- An instrument in a cantata may play in one movement only.

## 2. What depends on what

**Given one instrument, the chance of another (Bach's cantatas, %; the number of works beside the name):**""")
W2 = [k for k in ("trumpet", "timpani", "horn", "oboe", "oboe d'amore", "traverso", "recorder", "bassoon", "trombone") if k in W]; G = data["given (Bach's cantatas)"]
table(["given"] + W2, [[f"{k} ({sum(k in w['parts'] for w in b)})"] + ["" if j == k else pc(G[k][j][0]) for j in W2] for k in W2])
T.append("**By key (all orchestral works, %):**")
table(["key (works)"] + W2, [[f"{k} ({v['works']})"] + [pc(v[j]) for j in W2] for k, v in data["by key"].items()])
T.append("""D major (and C) for trumpets and timpani, F and G for horns, the sharp keys (B minor, A, E, D) for the oboe d'amore, the flat ones and G minor for the ordinary oboe: the instruments' own tunings, seen from the scores.

**The scorings used most:**""")
for g in groups: T.append(f"- {g}: " + "; ".join(", ".join((f"{v} " if v > 1 else "") + k + ("s" if v > 1 and not k.endswith(")") else "") for k, v in d.items()) + f" ({c})" for d, c in data["groups"][g]["scorings"][:4] if d))
T.append("""
## 3. The chance that a chair holds the instrument (%)

From numbers of players that are documented. "Mean" weighs the seven rows alike. Keyboards are not counted.""")
table(["band"] + CHAIR + ["players"], [["**mean**"] + ["**" + pc(data["chairs"][k]) + "**" for k in CHAIR] + [""]] + [[f"[{r['name']}]({r['source']})"] + [pc(s[k]) if s[k] else "" for k in CHAIR] + [f"{sum(r.get(k, 0) for k in CHAIR):g}"] for r, s in zip(roster, share)])
T.append("Read from: " + "; ".join(f"{r['name'].split(' (')[0]}: {r['read']}" for r in roster) + """.

What Bach had in 1730, by the same document, was eight town musicians: the posts he names as filled are two trumpets, two violins, two oboes and a bassoon; pupils and students filled the rest. Corelli's Roman bands kept a steady
proportion whatever their size: about half violins, a third basses, a sixth violas ([payment lists as studied by Piperno](https://researchcatalogue.net/view/2064153/2064254)).
Not found with a source I could open: the Paris Opéra, Dresden, Berlin, Köthen and the Pietà in numbers by part.

## Sources

[Bach's cantatas](https://en.wikipedia.org/wiki/List_of_Bach_cantatas) and [Vivaldi's works](https://en.wikipedia.org/wiki/List_of_compositions_by_Antonio_Vivaldi) (Wikipedia; lost and doubtful works left out as marked there);
[BMdataset](https://zenodo.org/records/18723290) (71 composers, scores by baroquemusic.it; CC BY-NC-ND 4.0: only these counts are kept here).""")
open(HERE + "/../Instruments.md", "w").write("\n".join(T) + "\n"); print("wrote Instruments.md;", n, "chairs", data["chairs"])
