#!/usr/bin/env python3
"""Checks lilypond.py against the MIDI files LilyPond itself made of the same scores: the share of parts whose first notes are found, in order, in one MIDI track.
    check_lilypond.py BMDATASET_FOLDER [HOW_MANY]"""
import glob, json, os, struct, sys
from collections import Counter
from lilypond import parts
root = sys.argv[1]; many = int(sys.argv[2]) if len(sys.argv) > 2 else 40
def tracks(path):
    d = open(path, "rb").read(); n, i, out = struct.unpack(">H", d[10:12])[0], 14, []
    for _ in range(n):
        size = struct.unpack(">I", d[i + 4:i + 8])[0]; j, end, status, keys, t = i + 8, i + 8 + size, 0, [], 0; i = end
        def num():
            nonlocal j; v = 0
            while True:
                b = d[j]; j += 1; v = v << 7 | b & 127
                if b < 128: return v
        while j < end:
            t += num()
            if d[j] >= 128: status = d[j]; j += 1
            if status == 0xFF: j += 1; s = num(); j += s
            elif status in (0xF0, 0xF7): s = num(); j += s
            elif status & 0xF0 in (0xC0, 0xD0): j += 1
            else:
                if status & 0xF0 == 0x90 and d[j + 1]: keys.append(d[j])
                j += 2
        if keys: out.append(keys)
    return out
meta = json.load(open(root + "/metadata.json")); names = sorted(meta); names = names[::max(1, len(names) // many)][:many]; good = total = 0; lengths = Counter()
for name in names:
    m = meta[name]; midis = [t for f in glob.glob(root + "/" + m["paths"]["raw"] + "midi/*") for t in tracks(f)]; got = 0; ps = parts("".join(open(root + "/" + f, encoding="utf-8", errors="replace").read() for f in m["paths"]["preprocessed"]))
    grams = {tuple(t[i:i + 8]) for t in midis for i in range(len(t) - 7)}; score = []
    for p in ps:
        k = [n["key"] for a, n in zip([{}] + p["notes"], p["notes"]) if "key" in n and not n.get("chord") and not n.get("grace") and not a.get("tie") and not n.get("cadenza")]
        if len(k) >= 24: score.append(sum(tuple(k[i:i + 8]) in grams for i in range(0, len(k) - 7, 8)) / len(range(0, len(k) - 7, 8)))
    by = {}
    for p in ps: by.setdefault(p["movement"], []).append(p["length"])
    same = sum(Counter(v).most_common(1)[0][1] for v in by.values()); lengths["same"] += same; lengths["all"] += len(ps)
    total += len(score); good += sum(s > 0.6 for s in score)
    print(f"{name[:60]:60} parts {len(ps):3}  tracks {len(midis):3}  8-note runs found in MIDI: {sum(score) / max(1, len(score)):.2f}  as long as the others: {same}/{len(ps)}", flush=True)
print(f"{good} of {total} parts agree with the MIDI (over 0.6 of their runs); {lengths['same']} of {lengths['all']} parts are as long as their movement's others")
