"""Puts the parts of a PDMX score back in step. In that dataset every part has a clock of its own, and it goes wrong in two ways: a second voice in a bar is written after
the first one instead of beside it, and a whole bar's rest is always four crotchets long, in 3/4 (the part comes late) and in 3/2 (it comes early) too. What is right is the bar each
note says it stands in. straight(d) follows each part's clock through the bars and gives the score with everything at its true time. Whether it is better so is judged by
something that knows nothing of bars: how much the parts clash. Of the file as it is and two ways to mend it, the one that clashes the least is kept."""
import bisect, collections


def nominal(d, trust):  # trust: the file's own bars, where they can be right; or every bar's length in crotchets
    # (each bar in the order it is played: its measure's number, the length by the time signature, the time the file gives it)
    r, signs, out = d["resolution"], {}, []
    for s in d["time_signatures"]:
        signs[s["measure"]] = round(s["numerator"] * 4 * r / s["denominator"])
    marks = sorted(signs)
    for b in d["barlines"]:
        i = bisect.bisect_right(marks, b["measure"]) - 1
        out.append([b["measure"], signs[marks[i]] if i >= 0 else None, b["time"]])
    steps = [b[2] - a[2] for a, b in zip(out, out[1:])] + [None]
    usual = collections.Counter(s for s in steps if s).most_common(1)[0][0] if len(out) > 1 else 4 * r
    for b, s in zip(out, steps):
        # (the file's own bars are the first part's: right but where that one rests, four crotchets; the time signatures are sometimes missing)
        b[1] = round(trust * r) if trust is not True and trust else s if trust and s and s != 4 * r else b[1] or s or usual
    return out


def follow(notes, bars, r, width=300):
    """One part's clock: for each bar the time at which it begins, and what was hard to believe. notes: [time, end, measure], by time."""
    n, big = len(bars), 1 << 60
    # state: (cost, clock, index of the next note, trail); a beam of the cheapest
    beam = {(0, 0): (0, None)}
    trail = []
    for i, (measure, L, _) in enumerate(bars):
        new = {}
        for (c, k), (cost, _) in beam.items():
            options = []
            # it rests here: four crotchets (or, rarely, rests written out)
            options.append((c + 4 * r, k, 0 if k == len(notes) or notes[k][2] != measure else 6))
            if L != 4 * r:
                options.append((c + L, k, 0.05 if k == len(notes) or notes[k][2] != measure else 6))
            if k < len(notes) and notes[k][2] != measure:  # (or a rest of some other length: seldom, one crotchet the likeliest)
                options.append((c + r, k, 1.5))
                if i + 1 < n and notes[k][2] == bars[i + 1][0] and notes[k][0] > c:
                    options.append((notes[k][0], k, 3))
            if k < len(notes) and notes[k][2] == measure and notes[k][0] >= c:
                j = k
                while j < len(notes) and notes[j][2] == measure and (j == k or notes[j][0] < notes[k][0] + 6 * L):
                    j += 1
                stops = {j}
                # (the same bar twice in a row, a repeat of one bar)
                if i + 1 < n and bars[i + 1][0] == measure:
                    stops |= {m for m in range(k + 1, j)}
                for j in stops:
                    last, after = max(x[1] for x in notes[k:j]), notes[j][0] if j < len(notes) else big
                    on = notes[j - 1][0]
                    for voices in range(1, 5):
                        for e, dear in ((c + voices * L, 0), (c + (voices - 1) * L + 4 * r, 0.4 if L != 4 * r and voices > 1 else big)):
                            if dear < big and on < e <= after:
                                options.append((e, j, dear + (voices - 1) * 0.5 + (0.6 if last > e + r / 16 else 0) + (2 if voices > 1 and on < c + (voices - 1) * L else 0)))
                    # a voice that is not a whole bar: the next bar begins with its first note, or where this one's last ends
                    for e in {after if j < len(notes) and i + 1 < n and notes[j][2] == bars[i + 1][0] else last, last}:
                        if on < e <= after:
                            options.append((e, j, 2.5 + (0.5 if last > e + r / 16 else 0)))
            for e, j, dear in options:
                if j < len(notes) and notes[j][0] < e:
                    continue
                t = cost + dear
                if (e, j) not in new or new[(e, j)][0] > t:
                    new[(e, j)] = (t, (c, k))
        if not new:
            return None
        beam = dict(sorted(new.items(), key=lambda x: x[1][0])[:width])
        trail.append(beam)
    ends = [(v[0] + (0 if key[1] == len(notes) else 8 * (len(notes) - key[1])), key) for key, v in beam.items()]
    cost, key = min(ends)
    clocks = []
    for layer in reversed(trail):
        back = layer[key][1]
        clocks.append((back[0], key[0], back[1], key[1]))
        key = back
    return cost, clocks[::-1]


def follow_two(notes, bars, r, width=400):
    """A keyboard part: two staves, each with a clock of its own, their notes mixed. The pair of clocks that explains the most notes: a note is explained where its bar's window on
    either clock holds it. -> (notes left over, [(begin, end, begin, end) for each bar])"""
    by = {}
    for x in notes:
        by.setdefault(x[2], []).append(x[0])
    times = {m: sorted(v) for m, v in by.items()}
    count = lambda v, a, b: bisect.bisect_left(v, b) - bisect.bisect_left(v, a)
    beam, before, earlier = {(0, 0): (0.0, ())}, {}, []  # (before: a measure's earlier bars, when it is repeated)
    for i, (measure, _, _) in enumerate(bars):
        earlier.append(before.get(measure, []))
        before[measure] = earlier[-1] + [i]
    def shared(v, w, u):  # (the notes in either window of w and in either of u)
        a, ea, b, eb = w
        both = lambda p, q, x, y: count(v, max(p, x), min(q, y)) if max(p, x) < min(q, y) else 0
        one = lambda p, q: both(p, q, u[0], u[1]) + both(p, q, u[2], u[3]) - (both(max(p, u[0]), min(q, u[1]), u[2], u[3]) if max(p, u[0]) < min(q, u[1]) else 0)
        return one(a, ea) + one(b, eb) - (one(max(a, b), min(ea, eb)) if max(a, b) < min(ea, eb) else 0)
    for i, (measure, L, _) in enumerate(bars):
        v, new, seen = times.get(measure, []), {}, {}
        ahead = times.get(bars[i + 1][0], []) if i + 1 < len(bars) else []
        def ends(c):
            if c not in seen:
                have, out = count(v, c, c + L), {}
                if not have:
                    out = {c + 4 * r: 0, c + L: 0.05, c + r: 1.5, c: 2}  # (the last: the bar is not in this part at all, an ending that only others have)
                    k = bisect.bisect_right(ahead, c)  # (a rest of some other length)
                    if k < len(ahead) and ahead[k] < c + 3 * L and ahead[k] not in out:
                        out[ahead[k]] = 2.5
                else:
                    out = {c + L: 0}
                    for voices in (2, 3, 4):
                        if count(v, c + (voices - 1) * L, c + voices * L):
                            out[c + voices * L] = 0.3 * (voices - 1)
                        else:
                            break
                    # (a second voice that is not a whole bar long: up to where the next bar's notes begin)
                    k = bisect.bisect_right(ahead, c + L)
                    for e in ahead[k:k + 2]:
                        if e < c + 4 * L and e not in out:
                            out[e] = 1.5
                    # (or a voice whose rests are missing: the next bar's notes begin too early)
                    k = bisect.bisect_right(ahead, c + L // 4)
                    for e in sorted(set(ahead[k:k + 6]))[:3]:
                        if e < c + L and e not in out:
                            out[e] = 1.5
                seen[c] = list(out.items())
            return seen[c]
        for (a, b), (cost, path) in beam.items():
            for ea, da in ends(a):
                for eb, db in ends(b):
                    if a == b and eb < ea:
                        continue
                    both = max(0, count(v, max(a, b), min(ea, eb))) if max(a, b) < min(ea, eb) else 0
                    t = cost + da + db - (count(v, a, ea) + count(v, b, eb) - both)
                    if earlier[i] and v and ((ea, eb) not in new or new[(ea, eb)][0] > t):  # (no note is explained twice)
                        t += sum(shared(v, (a, ea, b, eb), path[h]) for h in earlier[i])
                    if (ea, eb) not in new or new[(ea, eb)][0] > t:
                        new[(ea, eb)] = (t, path, (a, ea, b, eb))
        beam = {k: (t, path + (w,)) for k, (t, path, w) in sorted(new.items(), key=lambda x: x[1][0])[:width]}
    key = min(beam, key=lambda x: beam[x][0])
    return beam[key][0] + len(notes), list(beam[key][1])


def straighten(d, trust=True):
    """-> (bars: [measure, length, time in the file, true time], for each track (cost, {(time in the file): true time}, notes left out))"""
    r, bars = d["resolution"], nominal(d, trust)
    tracks = [sorted([n["time"], n["time"] + n["duration"], n["measure"]] for n in t["notes"] if not n["is_grace"] and n["duration"] > 0) for t in d["tracks"]]
    found = None
    for _ in range(4):  # (bars shorter than their metre, upbeats and those divided by a repeat sign, are what the parts agree on)
        found = [follow(t, bars, r) if t else None for t in tracks]
        change = False
        for i in range(len(bars)):
            lengths = [f[1][i][1] - f[1][i][0] for f in found if f and f[1][i][3] > f[1][i][2]]
            if lengths:
                v, many = collections.Counter(lengths).most_common(1)[0]
                if v < bars[i][1] and many >= 0.6 * len(lengths) and (many > 1 or len(tracks) == 1 or bars[i][2] + v == (bars[i + 1][2] if i + 1 < len(bars) else -1)):
                    bars[i][1], change = v, True
        if not change:
            break
    at, out = 0, []
    for b in bars:
        out.append([*b, at])
        at += b[1]
    maps = []
    for t, f in zip(tracks, found):
        if not t:
            maps.append((0, {}, 0))
            continue
        left, windows = 0, None
        if not f or f[1][-1][3] < len(t) or f[0] > 0.05 * len(bars) + 1:
            left, windows = follow_two(t, bars, r)
        if f and f[1][-1][3] == len(t) and (windows is None or f[0] <= left + 1):
            left, windows = f[0], [(c, e, c, e) for c, e, _, _ in f[1]]
        # (time, measure) -> true time
        where, by = {}, {}
        for x in t:
            by.setdefault(x[2], set()).add(x[0])
        for i, w in enumerate(windows):
            for c, e in (w[:2], w[2:]):
                for x in by.get(bars[i][0], ()):
                    if c <= x < e and (x, bars[i][0]) not in where:
                        where[(x, bars[i][0])] = out[i][3] + (x - c) % bars[i][1]
        maps.append((left, where, sum((x[0], x[2]) not in where for x in t)))
    return out, maps, at


CLASH = {1: 1, 2: 0.5, 6: 0.3}  # (a semitone or a major seventh, a tone or a minor seventh, a tritone)


def clash(parts, r):
    """How much the parts clash, 0 to 1: the mean over every two of them and each half crotchet in which both sound. parts: [[on, end, pitch]]; of a chord its lowest note."""
    grids, total, count = [], 0, 0
    for p in parts:
        g = {}
        for on, end, pitch in p:
            for x in range(-(-on // (r // 2)), -(-end // (r // 2))):
                g[x] = min(pitch, g.get(x, 999))
        grids.append(g)
    for i, a in enumerate(grids):
        for b in grids[:i]:
            for x in a.keys() & b.keys():
                e = abs(a[x] - b[x]) % 12
                total += CLASH.get(min(e, 12 - e), 0)
                count += 1
    return total / count if count else 0


def straight(d, report=None, bar=None):
    """The score d with its parts in step (d itself, where nothing is better than the file). bar: the length of all bars in crotchets, where the file's are wrong."""
    if not d["barlines"]:
        return d
    r = d["resolution"]
    lines = lambda s: [[[n["time"], n["time"] + n["duration"], n["pitch"]] for n in t["notes"] if not n["is_grace"] and n["duration"] > 0] for t in s["tracks"]]
    late = lambda s, end: sum(n[0] >= end for p in lines(s) for n in p) / max(1, sum(len(p) for p in lines(s)))
    b = d["barlines"]
    was = clash(lines(d), r) + late(d, 2 * b[-1]["time"] - b[-2]["time"] if len(b) > 1 else 1 << 60)  # (and nobody plays on after the last bar)
    best, how, scores = was - 1e-6, "as it is", [was]
    out = d
    for trust in ((bar,) if bar else (True, False)):
        s, lost = apply(d, *straighten(d, trust))
        v = clash(lines(s), r) + lost
        scores.append(v)
        if v < best - (0 if trust else 0.015):  # (bars taken too short fold the music onto itself, which need not clash)
            best, out, how = v, s, "mended, by the file's bars" if trust else "mended, by the time signatures"
    if report is not None:
        report.append((how, scores))
    return out


def apply(d, bars, maps, end):
    """-> (the score at the times found, the share of notes that no clock explains: they are left out)"""
    s, at = {**d, "tracks": []}, [b[2] for b in bars]
    def by_bar(x):  # (what stands on the file's bars, not on a part's clock)
        i = max(0, bisect.bisect_right(at, x["time"]) - 1)
        return {**x, "time": bars[i][3] + min(x["time"] - bars[i][2], bars[i][1])}
    s["barlines"] = [{**b, "time": x[3]} for b, x in zip(d["barlines"], bars)]
    s["time_signatures"], s["tempos"] = [by_bar(x) for x in d["time_signatures"]], [by_bar(x) for x in d["tempos"]]
    lost = total = 0
    for t, (_, where, _) in zip(d["tracks"], maps):
        put = lambda x: where.get((x["time"], x["measure"]))
        real = [n for n in t["notes"] if not n["is_grace"] and n["duration"] > 0]
        notes = sorted(({**n, "time": put(n)} for n in real if put(n) is not None), key=lambda n: (n["time"], n["pitch"]))
        total, lost = total + len(real), lost + len(real) - len(notes)
        s["tracks"].append({**t, "notes": notes, "lyrics": sorted(({**w, "time": put(w)} for w in t["lyrics"] if put(w) is not None), key=lambda w: w["time"])})
    return s, lost / max(1, total)


def by_ear(d, said=None):
    """What the bars' numbers cannot tell, at changes of metre: a part that for a long stretch lies some whole crotchets beside the others is moved to where it fits them. The cheapest path
    of shifts through the bars, a change of shift costing as much as six half crotchets of semitones; and only where at least 12 bars together clash
    less than half as much for it (shorter ones, in a song of two parts above all, fit better elsewhere by chance)."""
    r, half = d["resolution"], d["resolution"] // 2
    at = [b["time"] for b in d["barlines"]]
    tracks = [dict(t) for t in d["tracks"]]
    def grid(t):
        g = {}
        for n in t["notes"]:
            for x in range(-(-n["time"] // half), -(-(n["time"] + n["duration"]) // half)):
                g[x] = min(n["pitch"], g.get(x, 999))
        return g
    grids, shifts = [grid(t) for t in tracks], [0] + [s * k for k in range(1, 9) for s in (1, -1)]
    for i, t in enumerate(tracks):
        others = [g for j, g in enumerate(grids) if j != i and g]
        if not others or not grids[i] or len(at) < 8:
            continue
        cost = [[0.0] * len(shifts) for _ in at]
        size = [[0] * len(shifts) for _ in at]
        for x, v in grids[i].items():
            b = max(0, bisect.bisect_right(at, x * half) - 1)
            for k, s in enumerate(shifts):
                for g in others:
                    if x + 2 * s in g:
                        e = abs(g[x + 2 * s] - v) % 12
                        cost[b][k] += CLASH.get(min(e, 12 - e), 0)
                        size[b][k] += 1
        # (a shift under which the others are silent tells nothing: as bad as usual)
        usual = sum(c[0] for c in cost) / max(1, sum(s[0] for s in size))
        full = [max(s) for s in size]
        price = [[c + usual * (f - s) + (0.02 * f if k else 0) for k, (c, s) in enumerate(zip(cs, ss))] for cs, ss, f in zip(cost, size, full)]
        turn = 6 * len(others)
        total, back = price[0][:], []
        for p in price[1:]:
            low = min(range(len(shifts)), key=lambda k: total[k])
            step = [k if total[k] <= total[low] + turn else low for k in range(len(shifts))]
            back.append(step)
            total = [total[step[k]] + p[k] for k in range(len(shifts))]
        k = min(range(len(shifts)), key=lambda k: total[k])
        path = [k]
        for step in reversed(back):
            k = step[k]
            path.append(k)
        path.reverse()
        a = 0
        while a < len(path):
            b = a
            while b < len(path) and path[b] == path[a]:
                b += 1
            k = path[a]
            was, now, much = sum(c[0] for c in cost[a:b]), sum(c[k] for c in cost[a:b]), sum(s[0] for s in size[a:b])
            here = sum(s[k] for s in size[a:b])
            if k and (b - a < 12 or here < 0.6 * much or now / max(1, here) > 0.5 * was / max(1, much) or was / max(1, much) < 0.08):
                for c in range(a, b):
                    path[c] = 0
            elif k and said is not None:
                said.append(f"{t['name']} bars {a + 1} to {b} by {shifts[k]}: {was / much:.3f} -> {now / here:.3f}")
            a = b
        if any(path):
            move = lambda x: {**x, "time": max(0, x["time"] + shifts[path[max(0, bisect.bisect_right(at, x["time"]) - 1)]] * r)}
            t["notes"] = sorted((move(n) for n in t["notes"]), key=lambda n: (n["time"], n["pitch"]))
            t["lyrics"] = sorted((move(w) for w in t["lyrics"]), key=lambda w: w["time"])
            grids[i] = grid(t)
    return {**d, "tracks": tracks}


def moved(d, moves):
    """Corrections found by hand, for what neither the numbers nor `by_ear` settles: [part, first bar, last bar, bars, crotchets], the bars by their numbers in the file; what the part has
    in them goes that many bars and crotchets later (negative: earlier). Part -1 is the barlines, where the file has them from the part that was wrong."""
    r, at = d["resolution"], [b["time"] for b in d["barlines"]]
    tracks, lines = [dict(t) for t in d["tracks"]], d["barlines"]
    for part, first, last, bars, crotchets in moves:
        def move(x):
            if not first <= x["measure"] <= last:
                return x
            b = max(0, bisect.bisect_right(at, x["time"]) - 1)
            return {**x, "time": max(0, x["time"] + at[min(max(0, b + bars), len(at) - 1)] - at[b] + round(crotchets * r))}
        if part < 0:
            lines = [move(x) for x in lines]
            continue
        for what in ("notes", "lyrics"):
            tracks[part][what] = sorted((move(x) for x in tracks[part][what]), key=lambda x: x["time"])
    return {**d, "tracks": tracks, "barlines": lines}


def in_order(d, bar, order):
    """The score made anew from its bars: each part plays the bars of `order`, for each part [[first, last], ...] by the numbers in the file, each `bar` crotchets long (longer when it
    is full to more). For parts numbered differently, where one begins with an empty bar that the others have lost and the repeats then cut off its last."""
    r, tracks = d["resolution"], []
    for t, runs in zip(d["tracks"], order):
        bars, at, notes = {}, 0, []
        for n in sorted((n for n in t["notes"] if not n["is_grace"] and n["duration"] > 0), key=lambda n: (n["time"], n["pitch"])):
            v = bars.setdefault(n["measure"], [])
            if not v or n["time"] < v[0]["time"] + 2 * bar * r:  # (the first time it is played)
                v.append(n)
        for first, last in runs:
            for m in range(first, last + 1):
                v = bars[m]
                notes += [{**n, "time": at + n["time"] - v[0]["time"]} for n in v]
                at += bar * r * -(-(v[-1]["time"] + v[-1]["duration"] - v[0]["time"]) // (bar * r))
        tracks.append({**t, "notes": notes, "lyrics": []})
    end = max(n["time"] + n["duration"] for t in tracks for n in t["notes"])
    return {**d, "tracks": tracks, "barlines": [{"time": x, "measure": i + 1} for i, x in enumerate(range(0, end, bar * r))], "tempos": d["tempos"][:1], "time_signatures": d["time_signatures"][:1]}


def example():
    """A score in 3/4 put out of step as the dataset does it, and what it was: a tune, a part that rests for four bars, and one with two voices in its second bar."""
    r, bars = 480, 12
    tune = [(b * 3 + q, 60 + [0, 2, 4, 5, 7, 9, 11][(b + 2 * q) % 7], 1, b + 1) for b in range(bars) for q in range(3)]
    rests = [(b * 3 + q, 48 + [0, 4, 7][(b + q) % 3], 1, b + 1) for b in range(4, bars) for q in range(3)]
    two = [(b * 3, 36 + b, 3, b + 1) for b in range(bars)]
    wrong = [two[0], two[1]] + [(6 + q, 52 + q, 1, 2) for q in range(3)] + [(a + 3, p, n, m) for a, p, n, m in two[2:]]
    right = [tune, rests, sorted(two + [(3 + q, 52 + q, 1, 2) for q in range(3)])]
    notes = lambda part: [{"time": round(a * r), "pitch": p, "duration": round(n * r), "measure": m, "is_grace": False} for a, p, n, m in part]
    d = {"resolution": r, "time_signatures": [{"time": 0, "numerator": 3, "denominator": 4, "measure": 1}], "tempos": [], "barlines": [{"time": b * 3 * r, "measure": b + 1} for b in range(bars)],
         "tracks": [{"name": str(i), "program": 0, "lyrics": [], "notes": notes(p)} for i, p in enumerate([tune, [(a + 4, *x) for a, *x in rests], wrong])]}
    return d, right


if __name__ == "__main__":  # python3 straighten.py: the example comes back as it was, and what is right already stays as it is
    d, right = example()
    s = apply(d, *straighten(d))[0]
    got = [sorted((n["time"] / 480, n["pitch"], n["duration"] / 480, n["measure"]) for n in t["notes"]) for t in s["tracks"]]
    assert got == [sorted(p) for p in right], got
    again = apply(s, *straighten(s))[0]
    assert [t["notes"] for t in again["tracks"][:1]] == [t["notes"] for t in s["tracks"][:1]]
    print("all well")
