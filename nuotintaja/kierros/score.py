"""kierros' scores: notes as dicts {t, dur (s), key, vel, part}, parts as {name: program}.

  midi_notes(path)            a MIDI file's notes, in seconds by its tempo map, with each note's channel's program
  write_xml(notes, progs, p)  MusicXML that pajupilli plays: a part a name, time as played on a 1/96 s grid
                              (tempo 60, 96 divisions), up to 8 voices a part, ties over bar lines, dynamics as
                              <sound dynamics>
  read_xml(path)              MusicXML back to notes and programs (what write_xml writes, and plain scores:
                              divisions, backup/forward, chords, ties, tempo marks)
"""
import struct, re, collections
import numpy as np


def _rvl(b, i):
    v = 0
    while True:
        c = b[i]; i += 1; v = (v << 7) | (c & 127)
        if c < 128: return v, i


def midi_notes(path):
    b = open(path, 'rb').read()
    assert b[:4] == b'MThd'
    fmt, ntr, div = struct.unpack('>HHH', b[8:14])
    i = 8 + struct.unpack('>I', b[4:8])[0]
    evs = []
    for tr in range(ntr):
        if b[i:i + 4] != b'MTrk': break
        ln = struct.unpack('>I', b[i + 4:i + 8])[0]; d = b[i + 8:i + 8 + ln]; i += 8 + ln
        t = 0; j = 0; run = None
        while j < len(d):
            dt, j = _rvl(d, j); t += dt
            c = d[j]
            if c == 0xFF:
                ty = d[j + 1]; l, k = _rvl(d, j + 2)
                if ty == 0x51: evs.append((t, 0, tr, 'tempo', int.from_bytes(d[k:k + 3], 'big'), 0))
                j = k + l
            elif c in (0xF0, 0xF7):
                l, k = _rvl(d, j + 1); j = k + l
            else:
                if c & 0x80: run = c; j += 1
                st, ch = run & 0xF0, run & 15
                n = 1 if st in (0xC0, 0xD0) else 2
                p = d[j:j + n]; j += n
                if st == 0xC0: evs.append((t, 1, tr, 'prog', ch, p[0]))
                elif st == 0x90 and p[1] > 0: evs.append((t, 3, tr, 'on', ch, (p[0], p[1])))
                elif st == 0x80 or st == 0x90: evs.append((t, 2, tr, 'off', ch, p[0]))
    evs.sort(key=lambda e: (e[0], e[1]))
    # ticks to seconds
    tempos = [(0, 500000)] + [(e[0], e[4]) for e in evs if e[3] == 'tempo']
    tt = np.array([q[0] for q in tempos], float); us = np.array([q[1] for q in tempos], float)
    order = np.argsort(tt, kind='stable'); tt, us = tt[order], us[order]
    base = np.concatenate([[0], np.cumsum(np.diff(tt) * us[:-1] / 1e6 / div)])

    def sec(t):
        k = np.searchsorted(tt, t, 'right') - 1
        return base[k] + (t - tt[k]) * us[k] / 1e6 / div
    prog = collections.defaultdict(int); on = {}; out = []
    for t, _, tr, kind, ch, v in evs:
        if kind == 'prog': prog[ch] = v
        elif kind == 'on':
            key, vel = v
            if (ch, key) in on: out.append(_close(on.pop((ch, key)), sec(t)))
            on[(ch, key)] = dict(t=sec(t), key=key, vel=vel, ch=ch, track=tr, prog=128 if ch == 9 else prog[ch])
        elif kind == 'off' and (ch, v) in on:
            out.append(_close(on.pop((ch, v)), sec(t)))
    return sorted(out, key=lambda n: (n['t'], n['key']))


def _close(n, t1):
    n['dur'] = max(0.02, t1 - n['t']); return n


STEP = [('C', 0), ('C', 1), ('D', 0), ('E', -1), ('E', 0), ('F', 0), ('F', 1), ('G', 0), ('A', -1), ('A', 0), ('B', -1), ('B', 0)]
MARKS = [('pp', 36), ('p', 49), ('mp', 64), ('mf', 80), ('f', 96), ('ff', 112)]


def write_xml(notes, progs, path, div=96, maxv=8):
    """notes: {t, dur, key, vel, part}; progs: {part: GM program (0-127), 128 a drum kit}."""
    bar = 4 * div
    parts = collections.defaultdict(list)
    for n in notes:
        a = int(round(n['t'] * div)); d = max(2, int(round(n['dur'] * div)))
        parts[n['part']].append((a, d, int(n['key']), int(round(n.get('vel', 80)))))
    names = [p for p in progs if parts.get(p)]
    x = ['<?xml version="1.0" encoding="UTF-8"?>', '<score-partwise version="4.0">', '<part-list>']
    ch = 0
    for i, nm in enumerate(names):
        pg = progs[nm]
        if pg == 128: c = 10
        else:
            ch += 1; c = ch + (ch >= 10)
        x.append('<score-part id="P%d"><part-name>%s</part-name><score-instrument id="P%d-I1"><instrument-name>%s'
                 '</instrument-name></score-instrument><midi-instrument id="P%d-I1"><midi-channel>%d</midi-channel>'
                 '<midi-program>%d</midi-program></midi-instrument></score-part>' % (i + 1, nm, i + 1, nm, i + 1, c, min(pg, 127) + 1 if pg < 128 else 1))
    x.append('</part-list>')
    nbar = max(q[0] + q[1] for nm in names for q in parts[nm]) // bar + 1
    dropped = 0
    for i, nm in enumerate(names):
        voices = []
        for q in sorted(parts[nm]):
            for v in voices:
                if v[-1][0] + v[-1][1] <= q[0]: v.append(q); break
            else:
                if len(voices) < maxv: voices.append([q])
                else: dropped += 1
        x.append('<part id="P%d">' % (i + 1))
        cur = [None] * len(voices)
        for b in range(nbar):
            x.append('<measure number="%d">' % (b + 1))
            if b == 0:
                x.append('<attributes><divisions>%d</divisions><time><beats>4</beats><beat-type>4</beat-type></time></attributes>'
                         '<direction><sound tempo="60"/></direction>' % div)
            for vi, v in enumerate(voices):
                if vi: x.append('<backup><duration>%d</duration></backup>' % bar)
                pos = b * bar
                for a, d, k, vel in v:
                    s, e = max(a, b * bar), min(a + d, (b + 1) * bar)
                    if e <= s: continue
                    if s > pos: x.append('<note><rest/><duration>%d</duration><voice>%d</voice></note>' % (s - pos, vi + 1))
                    if a >= s and vel != cur[vi]:
                        mk = min(MARKS, key=lambda m: abs(m[1] - vel))[0]
                        x.append('<direction placement="below"><direction-type><dynamics><%s/></dynamics></direction-type>'
                                 '<voice>%d</voice><sound dynamics="%.2f"/></direction>' % (mk, vi + 1, vel / 0.9))
                        cur[vi] = vel
                    st, al = STEP[k % 12]
                    ties = ('<tie type="stop"/>' if a < s else '') + ('<tie type="start"/>' if a + d > e else '')
                    tn = ('<tied type="stop"/>' if a < s else '') + ('<tied type="start"/>' if a + d > e else '')
                    x.append('<note><pitch><step>%s</step>%s<octave>%d</octave></pitch><duration>%d</duration>%s<voice>%d</voice>%s</note>'
                             % (st, '<alter>%d</alter>' % al if al else '', k // 12 - 1, e - s, ties, vi + 1,
                                '<notations>%s</notations>' % tn if tn else ''))
                    pos = e
                if pos < (b + 1) * bar: x.append('<note><rest/><duration>%d</duration><voice>%d</voice></note>' % ((b + 1) * bar - pos, vi + 1))
            x.append('</measure>')
        x.append('</part>')
    x.append('</score-partwise>')
    open(path, 'w').write('\n'.join(x) + '\n')
    return dropped


SEMI = dict(C=0, D=2, E=4, F=5, G=7, A=9, B=11)


def read_xml(path):
    """Notes {t, dur, key, vel, part} and {part: program} from a partwise MusicXML (one tempo map for all parts,
    taken from the first part's <sound tempo>)."""
    s = open(path).read()
    progs = {}
    names = {}
    for m in re.finditer(r'<score-part id="([^"]+)">(.*?)</score-part>', s, re.S):
        pid, body = m.group(1), m.group(2)
        nm = re.search(r'<part-name>(.*?)</part-name>', body, re.S)
        names[pid] = nm.group(1).strip() if nm else pid
        pg = re.search(r'<midi-program>(\d+)</midi-program>', body); chn = re.search(r'<midi-channel>(\d+)</midi-channel>', body)
        progs[names[pid]] = 128 if chn and int(chn.group(1)) == 10 else (int(pg.group(1)) - 1 if pg else 0)
    notes = []
    tempo_map = None
    for m in re.finditer(r'<part id="([^"]+)">(.*?)</part>', s, re.S):
        pid, body = m.group(1), m.group(2)
        div = 1; pos = 0.0; vel = 80.0; tempo = 120.0
        tm = []                        # (position in quarters, tempo)
        last_start = 0.0; open_ties = {}
        for tok in re.finditer(r'<divisions>(\d+)</divisions>|<sound[^>]*?tempo="([\d.]+)"|<sound[^>]*?dynamics="([\d.]+)"|'
                               r'<backup>\s*<duration>(\d+)</duration>|<forward>\s*<duration>(\d+)</duration>|<note\b[^>]*>(.*?)</note>', body, re.S):
            if tok.group(1): div = int(tok.group(1))
            elif tok.group(2): tm.append((pos, float(tok.group(2))))
            elif tok.group(3): vel = float(tok.group(3)) * 0.9
            elif tok.group(4): pos -= int(tok.group(4)) / div
            elif tok.group(5): pos += int(tok.group(5)) / div
            else:
                n = tok.group(6)
                if '<grace' in n: continue
                dm = re.search(r'<duration>(\d+)</duration>', n)
                d = int(dm.group(1)) / div if dm else 0.0
                chord = '<chord/>' in n
                start = last_start if chord else pos
                if not chord: pos += d
                last_start = start
                if '<rest' in n: continue
                st = re.search(r'<step>(\w)</step>', n).group(1); oc = int(re.search(r'<octave>(-?\d+)</octave>', n).group(1))
                al = re.search(r'<alter>(-?[\d.]+)</alter>', n)
                key = 12 * (oc + 1) + SEMI[st] + (int(round(float(al.group(1)))) if al else 0)
                vo = re.search(r'<voice>(\d+)</voice>', n); vo = vo.group(1) if vo else '1'
                stop = '<tie type="stop"/>' in n; startt = '<tie type="start"/>' in n
                if stop and (key, vo) in open_ties:
                    q = open_ties[(key, vo)]; q['durq'] = start + d - q['tq']
                    if not startt: del open_ties[(key, vo)]
                    continue
                q = dict(tq=start, durq=d, key=key, vel=vel, part=names.get(pid, pid))
                notes.append(q)
                if startt: open_ties[(key, vo)] = q
        if tempo_map is None: tempo_map = sorted(tm) or [(0.0, 120.0)]
    # quarters to seconds by the first part's tempo map
    tq = np.array([p for p, _ in tempo_map]); bpm = np.array([b for _, b in tempo_map])
    if tq[0] > 0: tq = np.concatenate([[0.0], tq]); bpm = np.concatenate([[120.0], bpm])
    base = np.concatenate([[0.0], np.cumsum(np.diff(tq) * 60 / bpm[:-1])])

    def sec(q):
        k = max(0, np.searchsorted(tq, q, 'right') - 1)
        return base[k] + (q - tq[k]) * 60 / bpm[k]
    out = []
    for q in notes:
        t0 = sec(q['tq']); t1 = sec(q['tq'] + q['durq'])
        out.append(dict(t=float(t0), dur=float(max(0.01, t1 - t0)), key=q['key'], vel=q['vel'], part=q['part']))
    return sorted(out, key=lambda n: (n['t'], n['key'])), progs
