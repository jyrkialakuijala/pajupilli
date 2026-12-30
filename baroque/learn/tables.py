#!/usr/bin/env python3
"""The features a player sees at a note, and the training tables made of them. The same features are computed in players.js (check_same.cjs compares them).
    tables.py scores CORPUS.pickle OUT.npz [HOW_MANY_MOVEMENTS]      ornament signs and slurs of BMdataset
    tables.py performances ASAP_FOLDER OUT.npz                      timing, length and loudness of Bach performances ((n)ASAP, CC BY-NC-SA 4.0)
"""
import glob, os, pickle, re, sys, time
import numpy as np

NAMES = ["bias", "log2 length (quarters)", "log2 length / next length", "log2 length / length before", "on the bar", "on a strong beat", "on a beat", "on a half beat", "steps from the note before / 4", "steps to the next note / 4", "came by step down", "came by step up",
         "came by a leap", "same as before", "leaves by step down", "leaves by step up", "leaves by a leap", "next is the same", "after a rest or at the start", "before a rest or at the end", "height in the part (-1..1)", "highest of its neighbours", "lowest of its neighbours",
         "leading note", "tonic", "second degree", "third degree", "fourth degree", "fifth degree", "sixth degree", "chromatic", "minor", "next is the tonic", "next is on a strong beat", "bar is triple", "pattern: long short", "pattern: short long", "pattern: equal run", "next longer by 2 or more", "length 1 quarter or more", "length 2 quarters or more",
         "dotted", "how fast the notes go (log2 a quarter)", "cadence: second or leading note, then the tonic, on a stronger beat"]
MAJOR, MINOR = {0: 1, 2: 2, 4: 3, 5: 4, 7: 5, 9: 6, 11: 7}, {0: 1, 2: 2, 3: 3, 5: 4, 7: 5, 8: 6, 10: 7, 9: 6, 11: 7}


def tonic(keys, durs):
    """Tonic and mode by the Krumhansl profiles (as players.js finds them, since a song there has no key signature)."""
    K = np.array([[6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88], [6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17]])
    h = np.bincount(np.asarray(keys).astype(int) % 12, weights=np.minimum(np.asarray(durs, float), 2), minlength=12)
    if h.std() == 0:
        return 0, False
    best = max(((np.corrcoef(h, np.roll(K[m], t))[0, 1], t, m) for t in range(12) for m in (0, 1)))
    return best[1], bool(best[2])


def strength(on, bar0, beats, unit):
    """3 on the bar, 2 on a strong beat, 1 on a beat, 0.5 on a half beat, 0 elsewhere; on in quarters."""
    one = 4 / unit
    bar = beats * one
    x = (on - bar0) % bar
    if min(x, bar - x) < 0.02:
        return 3.0
    step = 3 * one if beats % 3 == 0 and beats > 3 else one
    b = x / step
    if abs(b - round(b)) * step < 0.02:
        n = round(bar / step)
        return 2.0 if n % 2 == 0 and round(b) == n // 2 else 1.0
    half = one if step > one else step / 2
    return 0.5 if abs(x / half - round(x / half)) * half < 0.02 else 0.0


def features(on, dur, key, meter, ton):
    """on, dur (quarters), key: one voice's notes in order; meter(on) -> (bar's start, beats, unit); ton: (tonic, minor)."""
    n = len(on)
    X = np.zeros((n, len(NAMES)), np.float32)
    mid, span = np.median(key), max(5.0, np.percentile(key, 95) - np.percentile(key, 5))
    st = [strength(on[i], *meter(on[i])) for i in range(n)]
    for i in range(n):
        gap0 = i == 0 or on[i] - (on[i - 1] + dur[i - 1]) > 0.2
        gap1 = i == n - 1 or on[i + 1] - (on[i] + dur[i]) > 0.2
        p = 0 if gap0 else key[i] - key[i - 1]
        q = 0 if gap1 else key[i + 1] - key[i]
        ld = np.log2(max(dur[i], 1 / 32))
        r1 = 0 if gap1 else np.clip(ld - np.log2(max(dur[i + 1], 1 / 32)), -4, 4)
        r0 = 0 if gap0 else np.clip(ld - np.log2(max(dur[i - 1], 1 / 32)), -4, 4)
        deg = (key[i] - ton[0]) % 12
        d = (MINOR if ton[1] else MAJOR).get(deg, 0)
        nt = not gap1 and (key[i + 1] - ton[0]) % 12 == 0
        near = key[max(0, i - 2):i + 3]
        beats, unit = meter(on[i])[1:]
        x = dur[i] * 4
        dotted = any(abs(dur[i] - v) < 0.01 for v in (0.375, 0.75, 1.5, 3))
        speed = np.log2(max(1 / 8, np.mean(dur[max(0, i - 3):i + 4])))
        X[i] = [1, ld, r1, r0, st[i] == 3, st[i] == 2, st[i] == 1, st[i] == 0.5, np.clip(p / 4, -3, 3), np.clip(q / 4, -3, 3), -2 <= p < 0, 0 < p <= 2, abs(p) > 2, not gap0 and p == 0, -2 <= q < 0, 0 < q <= 2, abs(q) > 2, not gap1 and q == 0, gap0, gap1,
                np.clip(2 * (key[i] - mid) / span, -1.5, 1.5), key[i] == max(near) and min(near) < key[i], key[i] == min(near) and max(near) > key[i], d == 7, d == 1, d == 2, d == 3, d == 4, d == 5, d == 6, d == 0, ton[1], nt, not gap1 and st[i + 1] >= 2, beats % 3 == 0,
                r1 > 0.4, r1 < -0.4, not gap0 and not gap1 and abs(r1) < 0.1 and abs(r0) < 0.1, r1 <= -1, dur[i] >= 1, dur[i] >= 2, dotted, speed, nt and d in (2, 7) and dur[i] >= 0.5 and st[i + 1] > st[i]]
    return X


PHRASE = ["boundary before", "boundary after", "place in the phrase", "arch of the phrase", "phrase's last note", "phrase's first note"]


def phrases(on, dur, key):
    """Where a line falls into phrases (Cambouropoulos' local boundaries: a change in the notes' distance, a rest, a change of interval), and each note's place."""
    n = len(on)
    out = np.zeros((n, len(PHRASE)), np.float32)
    if n < 4:
        return out
    b = np.zeros(n - 1)
    for x, w in ((np.diff(on), 0.5), (np.maximum(0, on[1:] - on[:-1] - dur[:-1]), 0.25), (np.abs(np.diff(key)) + 1.0, 0.25)):
        r = np.abs(np.diff(x)) / np.maximum(x[1:] + x[:-1], 1e-6)
        s = x * (np.append(0, r) + np.append(r, 0))
        b += w * s / max(s.max(), 1e-6)
    b /= max(b.max(), 1e-6)
    out[1:, 0], out[:-1, 1] = b, b
    # A phrase ends at a boundary that is the strongest within 2 quarters on both sides and well over the usual.
    least, cut = b.mean() + b.std(), [0]
    for i in range(n - 1):
        if b[i] >= least and on[i + 1] - on[cut[-1]] >= 3 and b[i] == b[(np.abs(on[1:] - on[i + 1]) <= 2)].max():
            cut.append(i + 1)
    for a, z in zip(cut, cut[1:] + [n]):
        x = (on[a:z] - on[a]) / max(on[z - 1] - on[a], 1e-6)
        out[a:z, 2], out[a:z, 3] = x, 4 * x * (1 - x)
        out[z - 1, 4], out[a, 5] = 1, 1
    return out


def meter_of(p):
    ms = [(float(a), b, u) for a, b, u in p["meters"]] or [(0.0, 4, 4)]
    up = float(p["partial"][1]) if p["partial"] else 0.0
    starts = [(m[0] + (up if k == 0 or p["partial"] and abs(float(p["partial"][0]) - m[0]) < 0.01 else 0), m[1], m[2]) for k, m in enumerate(ms)]
    def f(on):
        c = starts[0]
        for s in starts:
            if s[0] <= on + 0.01:
                c = s
        return c
    return f


def voice(p):
    """A part's sounding notes, ties joined; the indices of its notes' first heads."""
    out, tied = [], False
    for n in p["notes"]:
        if n.get("rest"):
            tied = False
            continue
        if tied and out and out[-1]["key"] == n["key"]:
            out[-1]["dur"] += float(n["dur"])
            if ")" in n.get("slur", ""):
                out[-1]["close"] = True
        else:
            out.append(dict(n, dur=float(n["dur"]), on=float(n["on"]), close=")" in n.get("slur", ""), open="(" in n.get("slur", "")))
        tied = n.get("tie", False)
    return out


KIND = [("soprano|alto|tenore|basso|voce|canto|baritono|clorinda|tancredi|testo", 3), ("bc|vc|cb|vlg|fg|basso|bs|org|vlc", 2), ("fl|ob|hb|tp|cr|cl|ch|rec|tb", 1), ("", 0)]  # voices, basses, winds, strings


def scores(path, out, many=0):
    rows = pickle.load(open(path, "rb"))
    from random import Random
    order = sorted(range(len(rows)), key=lambda i: (rows[i]["work"], rows[i]["movement"]))
    if many:
        order = order[::max(1, len(order) // many)]
    X, Y, M, start = [], [], [], time.time()
    works = {w: i for i, w in enumerate(sorted({r["work"] for r in rows}))}
    comp = {c: i for i, c in enumerate(sorted({r["composer"] or "?" for r in rows}))}
    for i in order:
        r = rows[i]
        for p in r["parts"]:
            v = voice(p)
            v = [n for n in v if not n.get("cadenza") and n["dur"] > 0]
            if len(v) < 16:
                continue
            on, dur, key = (np.array([n[k] for n in v], float) for k in ("on", "dur", "key"))
            ton = (p["keys"][0][1], p["keys"][0][2]) if p["keys"] else tonic(key, dur)
            x = features(on, dur, key.astype(int), meter_of(p), ton)
            y, inside = [], False
            for n in v:
                # sign: 0 none, 1 trill, 2 prall, 3 appoggiatura from above, 4 from below, 5 several graces (slide, turn)
                g = n.get("grace")
                sign = {"trill": 1, "prall": 2, "mordent": 2, "turn": 5}.get(n.get("orn"), 0)
                if not sign and g:
                    sign = 5 if len(g) > 1 else 3 if g[0] > n["key"] else 4
                if n["close"]:
                    inside = False
                if n["open"]:
                    inside = True
                y.append((sign, inside, bool(n.get("dot") or n.get("wedge")), bool(n.get("fermata")), len(n.get("after") or [])))
            kind = next(k for s, k in KIND if re.match(s, p["part"]))
            X.append(x), Y.append(np.array(y, np.int8)), M.append(np.tile([works[r["work"]], comp[r["composer"] or "?"], kind, any(a[0] for a in y), any(a[1] for a in y)], (len(v), 1)).astype(np.int16))
    np.savez(out, X=np.concatenate(X).astype(np.float16), Y=np.concatenate(Y), M=np.concatenate(M), composers=np.array(sorted(comp)), works=np.array(sorted(works)))
    X, Y, M = np.concatenate(X), np.concatenate(Y), np.concatenate(M)
    print(len(X), "notes; signs", np.bincount(Y[:, 0]), "in a slur to the next", Y[:, 1].mean().round(3), f"{time.time() - start:.0f} s")


SN = re.compile(r"snote\(([^,]+),\[([A-G]),([^\]]*)\],(-?\d+),(\d+):(\d+),([^,]*),([^,]*),([-\d.]+),([-\d.]+),\[([^\]]*)\]\)-note\([^,]+,(\d+),(\d+),(\d+),(\d+),")


def performances(root, out):
    X, Y, M, files = [], [], [], sorted(glob.glob(root + "/Bach/**/*.match", recursive=True))
    P = {"C": 0, "D": 2, "E": 4, "F": 5, "G": 7, "A": 9, "B": 11}
    pieces = {}
    for fi, f in enumerate(files):
        text = open(f, errors="replace").read()
        rate = [int(x) for x in re.findall(r"midiClock(?:Units|Rate),(\d+)", text)]
        tick = rate[1] / rate[0] / 1e6
        tm = re.search(r"scoreprop\(timeSignature,(\d+)/(\d+)", text)
        beats, unit = (int(tm.group(1)), int(tm.group(2))) if tm else (4, 4)
        q = 4 / unit  # (a match file counts in beats of the metre's unit)
        notes = []
        for m in SN.finditer(text):
            name, on, off, attr = m.group(1), float(m.group(9)) * q, float(m.group(10)) * q, m.group(11)
            if off <= on:
                continue
            v = re.search(r"v(\d+)", attr)
            notes.append((int(v.group(1)) if v else 1, on, off - on, int(m.group(12)), int(m.group(13)) * tick, int(m.group(14)) * tick, int(m.group(15)), "s" in attr.replace("staff", "")))
        if len(notes) < 100:
            continue
        # The tempo: every score onset's mean time, and the smooth line under it.
        a = np.array([n[1:7] for n in notes], float)
        voices = np.array([n[0] for n in notes])
        u, inv = np.unique(np.round(a[:, 0], 3), return_inverse=True)
        t = np.bincount(inv, a[:, 3]) / np.bincount(inv)
        ok = np.concatenate([[True], np.diff(t) > 0.005])
        u, t0 = u[ok], t[ok]
        ibi = np.diff(t0) / np.diff(u)  # seconds a quarter between onsets
        mid = (u[1:] + u[:-1]) / 2
        w = np.diff(u)
        def local(x, width):
            k = np.exp(-0.5 * ((x[:, None] - mid[None]) / width) ** 2) * w[None]
            return (k * np.log(np.clip(ibi, 0.05, 8))[None]).sum(1) / k.sum(1)
        total = u[-1]
        ton = tonic(a[:, 2].astype(int), a[:, 1])
        level = a[:, 5]
        lev = lambda x, width: (np.exp(-0.5 * ((x[:, None] - a[None, :, 0]) / width) ** 2) * level[None]).sum(1) / np.exp(-0.5 * ((x[:, None] - a[None, :, 0]) / width) ** 2).sum(1)
        piece = re.sub(r"/[^/]*$", "", f[len(root):])
        pi = pieces.setdefault(piece, len(pieces))
        for v in np.unique(voices):
            j = np.nonzero(voices == v)[0]
            j = j[np.lexsort((-a[j, 2], a[j, 0]))]
            j = j[np.concatenate([[True], np.diff(a[j, 0]) > 0.001])]  # (the top note of a voice's chord)
            if len(j) < 24:
                continue
            on, dur, key = a[j, 0], a[j, 1], a[j, 2].astype(int)
            x = features(on, dur, key, lambda _: (0.0, beats, unit), ton)
            left = np.minimum(np.log2(1 + total - on), 6) / 6
            # seconds a quarter just after the note against the bars around it; the onset against the others' at that place; sounding length over the time to the next; level against what is around
            near, far = local(on + dur / 2, 0.35), local(on, 6.0)
            iv = np.interp(on, u, t0)
            nxt = np.append(a[j[1:], 3], np.nan) - a[j, 3]
            joined = np.append(np.abs(on[1:] - on[:-1] - dur[:-1]) < 0.05, False)
            art = np.where(joined & (nxt > 0.02), (a[j, 4] - a[j, 3]) / np.maximum(nxt, 0.02), np.nan)
            top = np.array([key[k] >= a[(np.abs(a[:, 0] - on[k]) < 1e-3), 2].max() for k in range(len(j))])
            X.append(np.column_stack([x, left, total - on < 2, total - on < 5, top, phrases(on, dur, key.astype(float))]))
            Y.append(np.column_stack([near - far, a[j, 3] - iv, np.log(np.clip(art, 0.05, 4)), level[j] - lev(on, 4.0)]))
            M.append(np.tile([pi, fi], (len(j), 1)))
    X, Y, M = np.concatenate(X), np.concatenate(Y), np.concatenate(M)
    np.savez(out, X=X.astype(np.float32), Y=Y.astype(np.float32), M=M, pieces=np.array(list(pieces)))
    print(len(X), "notes,", len(files), "performances,", len(pieces), "pieces; spread of (log tempo, onset s, log articulation, level):", np.nanstd(Y, 0).round(3), "medians", np.nanmedian(Y, 0).round(3))


if __name__ == "__main__":
    {"scores": scores, "performances": performances}[sys.argv[1]](sys.argv[2], sys.argv[3], *map(int, sys.argv[4:]))
