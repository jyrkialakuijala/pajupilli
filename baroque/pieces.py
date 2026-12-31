#!/usr/bin/env python3
"""Collects the page's pieces: python3 pieces.py FOLDER_OF_MIDI_FILES writes scores/pieces.json. The folder holds the files of the Mutopia Project
(mutopiaproject.org; each piece's typesetter and licence are kept with it and shown on the page) in sub-folders named by their place there. Only the
notes are taken: the instruments and the tempos are given here (the files' tempos are mostly their typesetting program's default; these are my own
choices within what is usual on period instruments, in quarters a minute; None: the file's own tempo map).
A part: [name, instrument, channel, semitones to transpose]. bass: the part the continuo reads (none: no continuo is wanted)."""
import json, pathlib, struct, sys

root = pathlib.Path(sys.argv[1])
SA, BY, PD = "CC BY-SA 3.0", "CC BY 3.0", "public domain"
H = lambda n: [["Recorder", "recorder", 2, 0], ["Cello", "cello", 3, 0]]
D = [["Solo violin 1", "violin", 1, 0], ["Solo violin 2", "violin", 2, 0], ["Violin 1", "violin", 3, 0], ["Violin 2", "violin", 4, 0], ["Viola", "viola", 5, 0], ["Cello", "cello", 6, 0]]
BB = [["Horn (or trumpet)", "horn", 2, 0], ["Recorder", "recorder", 3, 0], ["Oboe", "oboe", 4, 0], ["Solo violin", "violin", 5, 0], ["Violin 1", "violin", 6, 0], ["Violin 2", "violin", 7, 0],
      ["Viola", "viola", 8, 0], ["Violone", "violone", 9, 0], ["Cello", "cello", 11, 0]]
FL = [["Flute", "flute", 0, 0], ["Harpsichord", "harpsichord", 1, 0], ["Harpsichord", "harpsichord", 2, 0]]  # (channels by their order: they differ by movement)
PIECES = [
    dict(by="George Frideric Handel", title="Recorder sonata in F", number="HWV 369", for_="Recorder and continuo", folder="HandelGF_HWV369", typeset="Björn Sothmann", licence=SA,
         keyboard="harpsichord", bass="Cello", movements=[["Larghetto", "Sonata.mid", 66, H(0)], ["Allegro", "Sonata-1.mid", 104, H(0)], ["Siciliana", "Sonata-2.mid", 57, H(0)], ["Allegro", "Sonata-3.mid", 168, H(0)]]),
    dict(by="George Frideric Handel", title="Recorder sonata in G minor", number="HWV 360", for_="Recorder and continuo", folder="HandelGF_HWV360", typeset="Björn Sothmann", licence=SA,
         keyboard="organ", bass="Cello", movements=[["Larghetto", "Sonata.mid", 56, H(0)], ["Andante", "Sonata-1.mid", 104, H(0)], ["Adagio", "Sonata-2.mid", 92, H(0)], ["Presto", "Sonata-3.mid", 138, H(0)]]),
    dict(by="Johann Sebastian Bach", title="Brandenburg Concerto no. 2", number="BWV 1047", for_="Horn or trumpet, recorder, oboe, violin and strings", folder="BachJS_BWV1047", typeset="Andy Vaught", licence=PD,
         keyboard="harpsichord", bass="Cello", movements=[["Allegro", "score.mid", 96, BB], ["Andante", "score-1.mid", 54, [["Recorder", "recorder", 2, 0], ["Oboe", "oboe", 3, 0], ["Solo violin", "violin", 4, 0], ["Cello", "cello", 5, 0]]],
                                                          ["Allegro assai", "score-2.mid", 104, BB]]),
    dict(by="Johann Sebastian Bach", title="Brandenburg Concerto no. 5", number="BWV 1050", for_="Flute, violin, harpsichord and strings", folder="BachJS_BWV1050", typeset="Joshua Koo", licence=PD,
         keyboard="none", bass=None, movements=[["Allegro", "score.mid", 114, [["Flute", "flute", 1, 0], ["Solo violin", "violin", 2, 0], ["Violin", "violin", 3, 0], ["Viola", "viola", 4, 0], ["Cello", "cello", 5, 0],
                                                                  ["Violone", "violone", 6, 0], ["Harpsichord", "harpsichord", 7, 0], ["Harpsichord", "harpsichord", 8, 0]]]]),
    dict(by="Johann Sebastian Bach", title="Brandenburg Concerto no. 1", number="BWV 1046", for_="Three oboes, bassoon and strings", folder="BachJS_BWV1046_Brandenburg1-2", typeset="Ben Stewart", licence=BY,
         keyboard="harpsichord", bass="Violone", movements=[["Adagio", "score.mid", 33, [["Oboe 1", "oboe", 4, 0], ["Oboe 2", "oboe", 5, 0], ["Oboe 3", "oboe", 6, 0], ["Bassoon", "bassoon", 7, 0], ["Violino piccolo", "violin", 8, 0],
                                                            ["Violin 1", "violin", 9, 0], ["Violin 2", "violin", 11, 0], ["Viola", "viola", 12, 0], ["Cello", "cello", 13, 0], ["Violone", "violone", 14, 0]]]]),
    dict(by="Johann Sebastian Bach", title="Flute sonata in B minor", number="BWV 1030", for_="Flute and harpsichord", folder="BachJS_BWV1030", typeset="Urs Metzger", licence=PD,
         keyboard="none", bass=None, movements=[["Andante", "score.mid", 64, FL], ["Largo e dolce", "score-1.mid", 36, FL], ["Presto", "score-2.mid", None, FL]]),
    dict(by="Johann Sebastian Bach", title="Concerto for two violins", number="BWV 1043", for_="Two violins and strings", folder="BachJS_BWV1043", typeset="David Chan", licence=PD,
         keyboard="harpsichord", bass="Cello", movements=[["Vivace", "score.mid", 96, D], ["Largo ma non tanto", "score-1.mid", 50, D], ["Allegro", "score-2.mid", 104, D]]),
    dict(by="Johann Sebastian Bach", title="Violin sonata in C minor", number="BWV 1017", for_="Violin and harpsichord", folder="BachJS_BWV1017", typeset="Ryan Prince", licence=PD,
         keyboard="none", bass=None, movements=[["Siciliano", "bwv1017.mid", 45, [["Violin", "violin", 2, 0], ["Harpsichord", "harpsichord", 3, 0], ["Harpsichord", "harpsichord", 4, 0]]]]),
    dict(by="Johann Sebastian Bach", title="Aria “Geliebter Jesu”", number="BWV 16", for_="Oboe da caccia, clarinet (for the tenor) and continuo", folder="BachJS_BWV16", typeset="Ben Stewart", licence=BY,
         keyboard="organ", bass="Cello", movements=[["Aria", "score.mid", 66, [["Oboe da caccia", "caccia", 2, 0], ["Clarinet", "clarinet", 3, 0], ["Cello", "cello", 5, 0]]]]),
    dict(by="Antonio Vivaldi", title="Summer, from The Four Seasons", number="RV 315", for_="Violin and strings", folder="VivaldiA_O8_summer", typeset="Mutopia", licence=SA,
         keyboard="harpsichord", bass="Cello", movements=[["Presto, the storm", "summer-score-2.mid", 146, [["Solo violin", "violin", 2, 0], ["Violin 1", "violin", 3, 0], ["Violin 2", "violin", 4, 0], ["Viola", "viola", 5, 0], ["Cello", "cello", 6, 0]]]]),
    dict(by="Georg Philipp Telemann", title="Duet for two recorders", number="TWV 40:107", for_="Two recorders", folder="TelemannGP_TWV40", typeset="Juanma Perez", licence=PD,
         keyboard="none", bass=None, movements=[[n, f, q, [["Recorder 1", "recorder", 2, 0], ["Recorder 2", "recorder", 3, 0]]] for n, f, q in
                                                [["Affettuoso", "Duett-Telemann.mid", 52], ["Allegro", "Duett-Telemann-1.mid", 126], ["Andante", "Duett-Telemann-2.mid", 104], ["Presto", "Duett-Telemann-3.mid", 208]]]),
    dict(by="Arcangelo Corelli", title="Christmas Concerto, opening", number="op. 6 no. 8", for_="String quartet and organ", folder="Corelli", typeset="I. Bailey-Mortimer", licence=PD,
         keyboard="organ", bass="Cello", movements=[["Vivace, Grave", "quartet_corelli_op6no8_pastorale.mid", None, [["Violin 1", "violin", 1, 0], ["Violin 2", "violin", 2, 0], ["Viola", "viola", 3, 0], ["Cello", "cello", 4, 0]]]]),
    dict(by="Johann Sebastian Bach", title="The Art of Fugue, Contrapunctus 1", number="BWV 1080", for_="Four strings", folder="Fugue", typeset="Mutopia", licence=PD,
         keyboard="none", bass=None, movements=[["Contrapunctus 1", "quartet_bach_art_of_fugue_1.mid", 104, [["Violin", "violin", 1, 0], ["Viola", "viola", 2, 0], ["Cello 1", "cello", 3, 0], ["Cello 2", "cello", 4, 0]]]]),
    dict(by="Benedetto Marcello", title="Ciaccona", number="op. 2", for_="Recorder and continuo", folder="MarcelloB_O2", typeset="Björn Sothmann", licence=SA,
         keyboard="harpsichord", bass="Bassoon", movements=[["Ciaccona", "Ciaccona.mid", 116, [["Recorder", "recorder", 2, 0], ["Bassoon", "bassoon", 3, 0]]]]),
    dict(by="Joseph Bodin de Boismortier", title="Sonata for two bassoons", number="op. 40 no. 1", for_="Two bassoons", folder="BoismortierJBd_O40", typeset="G. Treutwein", licence=SA, style="french",
         keyboard="none", bass=None, movements=[[n, f, q, [["Bassoon 1", "bassoon", 1, 0], ["Bassoon 2", "bassoon", 2, 0]]] for n, f, q in
                                                [["Allegro", "Sonate1.mid", 96], ["Vivace", "Sonate1-1.mid", 120], ["Adagio", "Sonate1-2.mid", 60], ["Allegro", "Sonate1-3.mid", 84]]]),
]


def read(path):
    d = path.read_bytes()
    n, div = struct.unpack(">HH", d[10:14])
    i, notes, tempo, meters = 14, {}, [], []
    for _ in range(n):
        size = struct.unpack(">I", d[i + 4:i + 8])[0]
        j, end, t, status, down = i + 8, i + 8 + size, 0, 0, {}
        i = end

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
                if kind == 0x51:
                    tempo.append([t / div, round(6e7 / int.from_bytes(data, "big"), 2)])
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
                        notes.setdefault(key[0] + 1, []).append([on, t - on, key[1]])
                if kind == 0x90 and d[j + 1]:
                    down[key] = t
                j += 2
    return div, notes, sorted(tempo), sorted(meters)


def unique(rows):
    out = []
    for r in rows:
        if out and out[-1][0] == r[0]:
            out[-1] = r
        elif not out or out[-1][1:] != r[1:]:
            out.append(r)
    return out


store = pathlib.Path(__file__).resolve().parent / "scores/pieces.json"
had = {(p["by"], p["number"]): p for p in json.loads(store.read_text())} if store.exists() else {}
pieces = []
for p in PIECES:
    found = [f for f in root.iterdir() if f.is_dir() and f.name.startswith(p["folder"])]
    if not found and (p["by"], p["number"]) in had:  # (its files are not in the folder: kept as it was)
        pieces.append(had[p["by"], p["number"]])
        continue
    if len(found) != 1:
        sys.exit(f"{p['folder']}: {len(found)} folders")
    q = {k: p[k] for k in ("by", "title", "number", "typeset", "licence", "keyboard", "bass")}
    q.update({"for": p["for_"], "style": p.get("style", "baroque"), "movements": []})
    for name, file, bpm, parts in p["movements"]:
        div, notes, tempo, meters = read(found[0] / file)
        channels = sorted(notes)
        out, hands = [], {}  # (a harpsichord's two staves: one player)
        for part, instrument, channel, up in parts:
            if parts is FL:
                channel = channels[channel]
            if channel not in notes:
                sys.exit(f"{p['title']}, {name}: nothing on channel {channel} ({channels})")
            # (ticks of 1/480 quarter; each note as: ticks since the one before it, length, key)
            new = part not in hands
            hands.setdefault(part, []).extend([round(on * 480 / div), max(1, round(length * 480 / div)), key + up] for on, length, key in notes[channel])
            if new:
                out.append({"name": part, "instrument": instrument})
        for o in out:
            rows, at = [], 0
            for on, length, key in sorted(hands[o["name"]]):
                rows += [on - at, length, key]
                at = on
            o["notes"] = rows
        q["movements"].append({"name": name, "tempo": [[0, bpm]] if bpm else unique(tempo), "meters": unique(meters), "parts": out})
        last = max(m[0] for m in (max(notes[c]) for c in notes)) / div
        beats, seconds = q["movements"][-1]["tempo"], 0
        for k, (b, v) in enumerate(beats):
            seconds += (min(last, beats[k + 1][0]) - b if k + 1 < len(beats) else max(0, last - b)) * 60 / v
        print(f"{p['title']}, {name}: {len(out)} parts, {sum(len(o['notes']) // 3 for o in out)} notes, {int(seconds // 60)}:{int(seconds % 60):02d}, {beats[:3]}, {q['movements'][-1]['meters'][:3]}")
    pieces.append(q)
store.write_text("[\n" + ",\n".join(json.dumps(p, ensure_ascii=False, separators=(",", ":")) for p in pieces) + "\n]\n")
print(store, store.stat().st_size)
