#!/usr/bin/env python3
"""Collects Henry Purcell: python3 purcell.py FOLDER [-list] writes scores/purcell.json (pieces.json's format, and a sung part's words: a syllable for
each note, "-" after it when the word goes on, nothing where the last one is held; joined by "|"). FOLDER holds
  pdmx/     scores of the PDMX dataset (doi.org/10.5281/zenodo.15571083, its data/*/*/NAME.json, all in one directory): MuseScore users' public domain ones,
  mutopia/  MIDI files of the Mutopia Project,
  sonatas/  sNN_MM.midi: github.com/Zipheir/purcell-12-sonatas and purcell-10-sonatas (CC0), each \\score given a \\midi { } and run through LilyPond.
Only the notes and the words are taken. The works, voices, instruments and tempos are listed in purcell_works.py. A keyboard part that an editor has written out is left out: its
lowest line is the bass, and the page's own continuo player makes the chords; it stays where it is Dido's own transcription or has an anthem's symphonies."""
import importlib.util, json, pathlib, re, statistics, struct, sys

spec = importlib.util.spec_from_file_location("straighten", pathlib.Path(__file__).resolve().parent / "straighten.py")  # (so that python3 -I finds it)
straighten = importlib.util.module_from_spec(spec)
spec.loader.exec_module(straighten)
root = pathlib.Path(sys.argv[1])
CC0, PD, BY2 = "CC0", "public domain", "CC BY 2.0"
Q = 480
VOICES = {"soprano": (57, 84), "mezzo": (55, 81), "alto": (50, 77), "tenor": (45, 71), "bass": (36, 66)}
FULL, BASS = "as written", "its bass"  # (what is played of a keyboard part)


def voice_of(notes):  # (by where the part lies: Purcell's altos are high men's voices)
    m = statistics.median(n[2] for n in notes)
    lo, hi = min(n[2] for n in notes), max(n[2] for n in notes)
    v = "soprano" if m >= 67 else "alto" if m >= 61 else "tenor" if m >= 55.5 else "bass"
    if lo < VOICES[v][0] or hi > VOICES[v][1]:
        fits = [w for w, (a, b) in VOICES.items() if w != "mezzo" and a <= lo and hi <= b]
        v = min(fits, key=lambda w: abs(sum(VOICES[w]) / 2 - m)) if fits else v
    return v


def chords(notes):  # (the share of notes that sound together with one before them)
    s = sorted(notes)
    return sum(b[0] < a[0] + a[1] - 30 for a, b in zip(s, s[1:])) / max(1, len(s))


def lowest(notes):  # (a keyboard part's bass: what begins with nothing lower sounding; of an octave struck together the upper note)
    s, out = sorted(notes, key=lambda n: (n[0], n[2])), []
    for i, (on, length, key) in enumerate(s):
        if any(m[0] <= on < m[0] + m[1] - 30 and m[2] < key for m in s[max(0, i - 40):i]) or key > 64:
            continue
        if out and out[-1][0] == on:
            continue
        up = next((n for n in s[i + 1:i + 8] if n[0] == on and n[2] == key + 12), None)
        if up and key < 43:
            key += 12
        while key < 36:
            key += 12
        if out and out[-1][0] + out[-1][1] > on:
            out[-1][1] = on - out[-1][0]
        out.append([on, length, key])
    return [n for n in out if n[1] > 0]


def syllable(text):
    t = re.sub(r"<[^>]+>|[_\d]", "", text.replace("\u2019", "'").replace("`", "'").replace("\u00ad", "-").replace("\u00f4", "o").replace("|", " ")).strip()
    on, t = t.startswith("- "), re.sub(r"^-\s*", "", t)
    more = bool(re.search(r"-\s*$", t))
    t = re.sub(r"\s*-\s*$", "", t).strip()
    t = re.sub(r"\s*'\s*(?=\w)", "'", re.sub(r"(?<=\w)-(?=\w)", "", t))
    return "" if not re.search(r"\w", t) else t + "-" if more else t


def spoken(text, times, notes):
    """Words lost by the dataset (LOST in purcell_works.py), given back: a syllable for each of the syllable marks that are left, said again when the music is; or one for each note, "_" where one is held."""
    s = re.findall(r"[^\s-]+-?", text)
    ons = sorted({n[0] for n in notes})
    at = ons if len(s) == len(ons) else times
    if len(at) % len(s):
        raise SystemExit(f"{len(s)} syllables for {len(times)} marks and {len(ons)} notes: {text[:40]}")
    return {t: s[i % len(s)] for i, t in enumerate(at) if s[i % len(s)] != "_"}


def rows(notes):
    out, at = [], 0
    for on, length, key in notes:
        out += [on - at, length, key]
        at = on
    return out


def part(name, instrument, notes, words=None):
    notes = [[int(n[0]), max(1, int(n[1])), int(n[2])] for n in sorted(notes, key=lambda n: (n[0], n[2]))]
    seen, clean = set(), []
    for n in notes:
        if (n[0], n[2]) not in seen:
            seen.add((n[0], n[2]))
            clean.append(n)
    p = {"name": name, "instrument": instrument, "notes": rows(clean)}
    if words:
        given, said = dict(words), []
        for i, n in enumerate(clean):
            said.append(given.pop(n[0], "") if not i or clean[i - 1][0] != n[0] else "")
        p["words"] = "|".join(said)
    return p


def unique(points):
    out = []
    for r in points:
        if out and out[-1][0] == r[0]:
            out[-1] = r
        elif not out or out[-1][1:] != r[1:]:
            out.append(r)
    return out


STRINGS = {"violin": (55, 100), "viola": (48, 91), "cello": (36, 81), "violone": (28, 67)}


def score(file, tempo=None, last=None, names=None, players=None, sung=None, keys=None, ups=None, men=False, say=None, hand="harpsichord", opens=None, bar=None, order=None, moves=()):
    """One movement of a PDMX score. names, players, ups (semitones): by the tracks' order; sung: names of the sung ones in theirs; men: a catch, an octave down when it is written high; opens: the first metre [beats, unit] where the typesetter's is wrong; bar, order, moves: straighten.py's; say: the sung parts' lost words; hand: the keyboard."""
    d = json.loads((root / "pdmx" / (file + ".json")).read_text())
    d = straighten.in_order(d, bar, order) if order else straighten.by_ear(straighten.moved(straighten.straight(d, bar=bar), moves))  # (its parts put back in step)
    k = d["resolution"] / Q
    out, bass, seen = [], None, {}
    hands, voices = [], 0
    tracks = [t for t in d["tracks"] if t["notes"]]
    for i, t in enumerate(tracks):
        notes = [[round(n["time"] / k), round(n["duration"] / k), n["pitch"] + (ups[i] if ups else 0)] for n in t["notes"] if not n["is_grace"] and n["duration"] > 0]
        words = {}
        for w in t["lyrics"]:
            s = syllable(w["lyric"])
            if s:
                words.setdefault(round(w["time"] / k), s)
        if say and t["lyrics"]:
            words = spoken(say[voices], sorted({round(w["time"] / k) for w in t["lyrics"]}), notes)
        starts, said = {n[0] for n in notes}, len(words)
        title = (t["name"] or "").lower()
        player = players[i] if players else None
        if player == "":
            continue
        keyboard = player == "keys" or not player and (re.search(r"cemb|clavec|klavec|harpsi|piano|orgu|organ|\blute|acoustic gra|keyboard", title) or t["program"] in (0, 6, 16, 19) and said < 0.3 * len(starts) or chords(notes) > 0.25 and said < 0.3 * len(starts))
        if keyboard:
            hands += notes
            continue
        if player in VOICES or not player and said > 0.25 * len(starts):
            if not words:
                raise SystemExit(f"{file}: no words for {player}")
            who, _, asked = (sung[voices] if sung else "").partition(":")
            voices += 1
            v = asked or player or voice_of(notes)
            out.append([names[i] if names else who or v.capitalize(), v, notes, words])
            continue
        if not player:
            lo, m = min(n[2] for n in notes), statistics.median(n[2] for n in notes)
            player = "recorder" if re.search("recorder|fl.te", title) else "violone" if lo < 36 else "cello" if m < 56 and lo < 48 or lo < 48 else "viola" if lo < 55 else "violin" if m >= 60 else "viola"
        if player == "violin" and chords(notes) > 0.25:  # (two violins on one staff)
            by = {}
            for n in notes:
                by.setdefault(n[0], []).append(n)
            out += [["Violin", "violin", [max(v, key=lambda n: n[2]) for v in by.values()], None], ["Violin", "violin", [min(v, key=lambda n: n[2]) for v in by.values()], None]]
            continue
        if player == "cello" and max(n[2] for n in notes) > 67:  # (an organ's part of one line: its bass, and the melodies of its interludes)
            out.append(["Organ interludes", hand, [n for n in notes if n[2] > 62], None])
            notes = [n for n in notes if n[2] <= 62]
        out.append([names[i] if names else player.capitalize(), player, notes, None])
    if men and statistics.median(n[2] for p in out for n in p[2]) > 62:
        out = [["", "", [[a, b, c - 12] for a, b, c in p[2]], p[3]] for p in out]
    if men:
        out = [[v.capitalize(), v, *p[2:]] for p in out for v in [voice_of(p[2])]]
    if hands:
        if keys == FULL:
            out.append([hand.capitalize(), hand, [[a, b, c if c >= (36 if hand == "organ" else 29) else c + 12] for a, b, c in hands], None])
        elif not any(p[1] in ("cello", "violone", "bassoon") for p in out):
            out.append(["Continuo bass", "cello", lowest(hands), None])
    if any(p[1] in VOICES and p[0].startswith("Bass") for p in out):
        for p in out:
            if p[0] == "Bass" and p[1] not in VOICES:
                p[0] = "Continuo bass"
    for p in out:
        seen[p[0]] = seen.get(p[0], 0) + 1
    count = {}
    for p in out:
        if seen[p[0]] > 1:
            count[p[0]] = count.get(p[0], 0) + 1
            p[0] = f"{p[0]} {count[p[0]]}"
    meters = [[round(m["time"] / k) / Q, m["numerator"], m["denominator"]] for m in d["time_signatures"]]
    if not meters or meters[0][0] > 0:
        bars = [b["time"] / k for b in d["barlines"]]
        steps = [round(b - a) for a, b in zip(bars, bars[1:]) if b > a and (not meters or a < meters[0][0] * Q)]  # (the opening's bars, not the whole piece's)
        one = statistics.mode(steps) if steps else 4 * Q
        meters.insert(0, [0, round(one / Q / 2), 2] if one % (2 * Q) == 0 and one > 4 * Q else [0, max(1, round(one / Q)), 4])
    if opens:
        meters[0] = [0, *opens]
    if tempo is None:
        tempos = [[round(t["time"] / k) / Q, round(t["qpm"], 2)] for t in d["tempos"]] or [[0, 100]]
    else:
        tempos = [[0, tempo]] if not isinstance(tempo, list) else tempo
    if last:
        end, s = max(n[0] + n[1] for p in out for n in p[2]) / Q, 0
        for i, (a, v) in enumerate(tempos):
            s += max(0, (min(end, tempos[i + 1][0]) if i + 1 < len(tempos) else end) - a) * 60 / v
        tempos = [[a, round(v * s / last, 1)] for a, v in tempos]
    return finish(out, tempos, meters)


def finish(out, tempos, meters):
    parts = [part(n, i, notes, words) for n, i, notes, words in out]
    return {"tempo": unique(tempos), "meters": unique(meters), "parts": parts}


def midi(path):
    d = path.read_bytes()
    n, div = struct.unpack(">HH", d[10:14])
    at, tracks, marks, meters, sung, speeds = 14, [], [], [], [], []
    for _ in range(n):
        size = struct.unpack(">I", d[at + 4:at + 8])[0]
        j, end, t, status, down, notes, said = at + 8, at + 8 + size, 0, 0, {}, [], []
        at = end

        def number():
            nonlocal j
            v = 0
            while True:
                b = d[j]
                j += 1
                v = v << 7 | b & 127
                if b < 128:
                    return v
        while j < end:
            t += number()
            if d[j] >= 128:
                status = d[j]
                j += 1
            if status == 0xFF:
                kind = d[j]
                j += 1
                size = number()
                data = d[j:j + size]
                j += size
                if kind == 6:
                    marks.append([t / div, data.decode()])
                if kind == 5:
                    said.append(round(t * Q / div))
                if kind == 0x51:
                    speeds.append([t / div, round(6e7 / int.from_bytes(data, "big"), 1)])
                if kind == 0x58:
                    meters.append([t / div, data[0], 1 << data[1]])
            elif status in (0xF0, 0xF7):
                j += number()
            elif status & 0xF0 in (0xC0, 0xD0):
                j += 1
            else:
                kind, key = status & 0xF0, (status & 15, d[j])
                if kind in (0x80, 0x90) and key in down:
                    on = down.pop(key)
                    if t > on:
                        notes.append([round(on * Q / div), round((t - on) * Q / div), key[1]])
                if kind == 0x90 and d[j + 1]:
                    down[key] = t
                j += 2
        if notes:
            tracks.append(notes)
        if said:
            sung.append(said)
    return tracks, unique(sorted(marks)), unique(sorted(meters)), sung, unique(sorted(speeds))


def mutopia(file, names, players, words, tempo=None, verses=1):
    """A Mutopia file: names and players by its parts; words: for each sung one the text, or its file of LilyPond syllables; verses: how often it is sung, with the next texts."""
    tracks, _, meters, sung, speeds = midi(root / "mutopia" / file)
    end, out, voices = max(n[0] + n[1] for t in tracks for n in t), [], 0
    for name, player, notes in zip(names, players, tracks):
        said = {}
        for v in range(verses if player in VOICES else 0):
            text = words[voices]
            if text.endswith(".ily"):
                text = re.sub(r"%.*", "", (root / "mutopia" / text).read_text())
                text = text[text.index("{") + 1:text.rindex("}")].replace("__", " ")
                text = re.sub(r"\s+--\s+", "- ", text)
            said.update({t + v * end: x for t, x in spoken(text, sung[voices], notes).items()})
            voices += 1
        out.append([name, player, [[a + v * end, b, c] for v in range(verses) for a, b, c in notes], said or None])
    return finish(out, [[0, tempo]] if tempo else speeds, meters)


# Quarters a minute for the words over a movement (the preface of 1683: Adagio and Grave "a very slow movement", Presto Largo, Poco Largo or Largo by
# itself "a middle movement", Allegro and Vivace "a very brisk, swift or fast movement"; a Canzona is quick), by the metre: a duple bar, three minims, three crotchets, quavers.
SPEED = {"slow": (60, 84, 66, 60), "middle": (76, 126, 96, 84), "quick": (112, 200, 152, 132), "opening": (76, 126, 92, 84)}
WORDS = {"adagio": "slow", "grave": "slow", "largo": "middle", "poco largo": "middle", "vivace": "quick", "allegro": "quick", "presto": "quick", "canzona": "quick",
         "canzona. allegro.": "quick", "canzona. allegro": "quick", "allegro/vivace": "quick"}


def sonata(file):
    """A trio sonata, a movement for each of its tempo words (and each change of metre without one)."""
    tracks, marks, meters, *_ = midi(root / "sonatas" / (file + ".midi"))
    marks = [[a, w] for a, w in marks if w.lower() in WORDS]
    if not marks or marks[0][0] > 0:
        marks.insert(0, [0, ""])
    end = max(n[0] + n[1] for t in tracks for n in t) / Q
    out = []
    for i, (a, word) in enumerate(marks):
        b = marks[i + 1][0] if i + 1 < len(marks) else end
        inner = [m for m in meters if a < m[0] < b]
        base = [m for m in meters if m[0] <= a][-1]
        feel = WORDS.get(word.lower(), "opening")
        speed = lambda m: SPEED[feel][1 if m[1:] == [3, 2] else 2 if m[1:] == [3, 4] else 3 if m[2] == 8 or m[1:] == [6, 4] else 0] * (1.6 if m[1:] == [6, 4] else 1)
        rows4 = [["Violin 1", "violin"], ["Violin 2", "violin"], ["Bass viol", "cello"], ["Continuo bass", "harpsichord"]]
        ps = []
        for (name, inst), t in zip(rows4, tracks):
            ps.append([name, inst, [[n[0] - round(a * Q), n[1], n[2]] for n in t if a * Q <= n[0] < b * Q], None])
        # (the continuo's own bass is what the keyboard reads, up into the entries of the fugues; it has no player of its own: "reads")
        ps = [p for p in ps if p[2]]
        mv = finish(ps, [[m[0] - a if m[0] > a else 0, round(speed(m), 1)] for m in [base] + inner], [[max(0, m[0] - a), *m[1:]] for m in [base] + inner])
        for p in mv["parts"]:
            if p["name"] == "Continuo bass":
                p["reads"] = True
        mv["name"] = re.sub(r"\.$", "", word) or "Sonata" if i else re.sub(r"\.$", "", word) or "Opening"
        out.append(mv)
    return out


exec(compile((pathlib.Path(__file__).resolve().parent / "purcell_works.py").read_text(), "purcell_works.py", "exec"))

if __name__ == "__main__":
    pieces = []
    for w in WORKS:
        q = {"by": w.get("by", "Henry Purcell"), "title": w["title"], "number": w["number"], "typeset": w["typeset"], "licence": w["licence"], "keyboard": w.get("keyboard", "harpsichord"),
             "bass": None, "for": w["for_"], "style": "baroque" if "sonata" in w else "english", "group": w["group"], "movements": []}
        if "sonata" in w:
            q["movements"] = sonata(w["sonata"])
            q["bass"] = "Continuo bass"
        else:
            for name, file, *more in w["movements"]:
                m = mutopia(file, **more[0]) if file.endswith(".mid") else score(file, **{"keys": w.get("keys", BASS), "hand": "organ" if w.get("keyboard") == "organ" else "harpsichord", "say": LOST.get(file), **(more[0] if more else {})})
                q["movements"].append({"name": name, **m})
            for m in q["movements"]:  # (the continuo player's keyboard and bass, where a movement has them otherwise than the piece)
                names = [p["name"] for p in m["parts"]]
                m["bass"] = next((b for b in ("Continuo bass", "Bass", "Cello", "Violone", "Bass viol") if any(p["name"] == b and p["instrument"] in (*STRINGS, "bassoon") for p in m["parts"])), None)
                if any(p["instrument"] in ("harpsichord", "organ") and p["name"] != "Organ interludes" for p in m["parts"]):
                    m["bass"] = None
                m["keyboard"] = q["keyboard"] if m["bass"] else "none"
            q["bass"], q["keyboard"] = q["movements"][0]["bass"], q["movements"][0]["keyboard"]
            for m in q["movements"]:
                if (m["bass"], m["keyboard"]) == (q["bass"], q["keyboard"]):
                    del m["bass"], m["keyboard"]
        for m in q["movements"]:
            end, t, s = max(sum(p["notes"][0::3]) for p in m["parts"]) / Q, m["tempo"], 0
            for i, (a, v) in enumerate(t):
                s += max(0, (min(end, t[i + 1][0]) if i + 1 < len(t) else end) - a) * 60 / v
            m["seconds"] = s
            if "-list" in sys.argv:
                print(f"{q['title']}, {m['name']}: {int(s // 60)}:{int(s % 60):02d} {t[:3]} {m['meters'][:3]} " + "; ".join(f"{p['name']}={p['instrument']} {len(p['notes']) // 3} {min(p['notes'][2::3])}-{max(p['notes'][2::3])}" + (f" w{sum(bool(x) for x in p['words'].split('|'))}" if "words" in p else "") for p in m["parts"]))
        print(f"{q['title']}: {len(q['movements'])} movements, {sum(m['seconds'] for m in q['movements']) / 60:.1f} minutes, {q['keyboard']} on {q['bass']}")
        for m in q["movements"]:
            m["name"] = m.pop("name")
            del m["seconds"]
        pieces.append(q)
    store = pathlib.Path(__file__).resolve().parent / "scores/purcell.json"
    order = ("name", "keyboard", "bass", "tempo", "meters", "parts")
    for p in pieces:
        p["movements"] = [{k: m[k] for k in order if k in m} for m in p["movements"]]
    store.write_text("[\n" + ",\n".join(json.dumps(p, ensure_ascii=False, separators=(",", ":")) for p in pieces) + "\n]\n")
    print(len(pieces), "pieces,", sum(len(p["movements"]) for p in pieces), "movements,", store.stat().st_size, "bytes")
