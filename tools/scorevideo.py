#!/home/jyrki/.venvs/score/bin/python
"""An orchestral piece's video as a score: the parts in notation, a system a screen, and a blue line that goes along
with what is heard (the owner, 2026-12-12: "mp4 visualizations of orchestral works could be something like [a full
score page] where the music is drawn as usual notes").

  tools/scorevideo.py FILE.mid OUT.mp4 [--wav OUT.wav --ticks OUT.ticks] [--fps 30]

Without --wav it renders the piece first (./pajupilli -play FILE.mid -o OUT.wav, PJ_TICKMAP=OUT.ticks). The playhead
follows the render, the director's rubato included: pajupilli writes each note-on's file tick and the second it was
played (PJ_TICKMAP, src/midifile.cc), and Verovio's time map puts each tick on the page.

The score is the MIDI file's notes read as a sequencer wrote them: onsets snapped to 16ths, 32nds and triplets,
a note held to the next one unless the file leaves a clear rest (a sequencer's short notes are not staccato), one
voice a staff, concert pitch (the double bass written an octave up), clefs and score order by instrument, brackets
for the families, dynamics from the velocities at each entry.

Needs the venv /home/jyrki/.venvs/score (verovio, music21, mido, cairosvg, numpy, pillow) and ffmpeg.
"""
import argparse, bisect, collections, io, os, re, statistics, subprocess, sys

import mido
import numpy as np
import music21 as m21
import verovio
import cairosvg
from PIL import Image

# (a broken key signature, "10 sharps": read as no key rather than no file)
import mido.midifiles.meta as _meta
_kdecode = _meta.MetaSpec_key_signature.decode
def _safe_key(self, msg, data):
    try: _kdecode(self, msg, data)
    except Exception: msg.key = 'C'
_meta.MetaSpec_key_signature.decode = _safe_key

W, H = 1920, 1080
HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

# --- instruments: abbreviation, family rank (score order), clef ------------------------------------------------
# (keyword in the track name, lower case) -> (abbreviation, order, clef); order: woodwinds 10.., brass 30..,
# timpani 50, percussion 55, keyboards and harp 60.., solo 70, strings 80..
NAMES = [
    ('piccol', 'Picc.', 10, 'treble'), ('ottavino', 'Picc.', 10, 'treble'),
    ('flaut', 'Fl.', 11, 'treble'), ('flute', 'Fl.', 11, 'treble'), ('flöte', 'Fl.', 11, 'treble'), ('flote', 'Fl.', 11, 'treble'),
    ('english horn', 'E.H.', 13, 'treble'), ('cor anglais', 'E.H.', 13, 'treble'), ('englischhorn', 'E.H.', 13, 'treble'),
    ('oboe', 'Ob.', 12, 'treble'), ('oboi', 'Ob.', 12, 'treble'), ('hautbois', 'Ob.', 12, 'treble'),
    ('bass clar', 'B.Cl.', 15, 'treble'), ('bassklar', 'B.Cl.', 15, 'treble'),
    ('clarinet', 'Cl.', 14, 'treble'), ('klarinet', 'Cl.', 14, 'treble'), ('clarinett', 'Cl.', 14, 'treble'),
    ('contrabassoon', 'Cbsn.', 17, 'bass'), ('kontrafagott', 'Cbsn.', 17, 'bass'), ('contrafagott', 'Cbsn.', 17, 'bass'),
    ('bassoon', 'Bsn.', 16, 'bass'), ('fagott', 'Bsn.', 16, 'bass'), ('basson', 'Bsn.', 16, 'bass'),
    ('sax', 'Sax.', 18, 'treble'),
    ('corn', 'Hn.', 30, 'treble'), ('horn', 'Hn.', 30, 'treble'), ('cor ', 'Hn.', 30, 'treble'),
    ('tromb', None, 0, None),  # (resolved below: trombe/tromba trumpets, trombone trombones)
    ('trumpet', 'Tpt.', 31, 'treble'), ('trompet', 'Tpt.', 31, 'treble'), ('clarin', 'Tpt.', 31, 'treble'),
    ('posaun', 'Tbn.', 32, 'bass'), ('tuba', 'Tba.', 33, 'bass'),
    ('timpan', 'Timp.', 50, 'bass'), ('pauk', 'Timp.', 50, 'bass'), ('timbal', 'Timp.', 50, 'bass'),
    ('harp', 'Hp.', 60, 'treble'), ('arpa', 'Hp.', 60, 'treble'), ('harfe', 'Hp.', 60, 'treble'),
    ('celest', 'Cel.', 61, 'treble'), ('piano', 'Pno.', 62, 'treble'), ('klavier', 'Pno.', 62, 'treble'),
    ('organ', 'Org.', 63, 'treble'), ('orgel', 'Org.', 63, 'treble'), ('cembalo', 'Cemb.', 64, 'treble'),
    ('harpsichord', 'Hpsd.', 64, 'treble'), ('continuo', 'B.c.', 65, 'bass'),
    ('viola', 'Vla.', 82, 'alto'), ('bratsch', 'Vla.', 82, 'alto'), ('alto', 'Vla.', 82, 'alto'),
    ('violoncell', 'Vc.', 83, 'bass'), ('cello', 'Vc.', 83, 'bass'),
    ('contrabass', 'Cb.', 84, 'bass'), ('kontrabass', 'Cb.', 84, 'bass'), ('double bass', 'Cb.', 84, 'bass'),
    ('basses', 'Cb.', 84, 'bass'), ('basso', 'Cb.', 84, 'bass'), ('contrebasse', 'Cb.', 84, 'bass'),
    ('violin', 'Vln.', 80, 'treble'), ('violine', 'Vln.', 80, 'treble'), ('violon', 'Vln.', 80, 'treble'),
    ('geige', 'Vln.', 80, 'treble'),
]
# GM program -> the same, when the name says nothing
def by_program(p):
    if p in (72,): return 'Picc.', 10, 'treble'
    if p in (73, 75): return 'Fl.', 11, 'treble'
    if p == 68: return 'Ob.', 12, 'treble'
    if p == 69: return 'E.H.', 13, 'treble'
    if p == 71: return 'Cl.', 14, 'treble'
    if p == 70: return 'Bsn.', 16, 'bass'
    if 64 <= p <= 67: return 'Sax.', 18, 'treble'
    if p == 60: return 'Hn.', 30, 'treble'
    if p in (56, 59): return 'Tpt.', 31, 'treble'
    if p == 57: return 'Tbn.', 32, 'bass'
    if p == 58: return 'Tba.', 33, 'bass'
    if 61 <= p <= 63: return 'Br.', 34, 'treble'
    if p == 47: return 'Timp.', 50, 'bass'
    if p == 46: return 'Hp.', 60, 'treble'
    if p == 8: return 'Cel.', 61, 'treble'
    if p <= 7: return 'Pno.', 62, 'treble'
    if 16 <= p <= 23: return 'Org.', 63, 'treble'
    if p == 40: return 'Vln.', 80, 'treble'
    if p == 41: return 'Vla.', 82, 'alto'
    if p == 42: return 'Vc.', 83, 'bass'
    if p == 43: return 'Cb.', 84, 'bass'
    if 48 <= p <= 51 or p in (44, 45): return 'Str.', 81, None
    if 52 <= p <= 54: return 'Ch.', 70, None
    return None, 75, None

ROMAN = {'1': 'I', '2': 'II', '3': 'III', '4': 'IV', 'i': 'I', 'ii': 'II', 'iii': 'III', 'iv': 'IV'}

def instrument(name, prog):
    """(abbreviation, order, clef) for a track: by its name, else by its program."""
    low = ' ' + name.lower() + ' '
    abbr = None
    for key, a, o, c in NAMES:
        if key in low:
            if key == 'tromb':
                if 'trombone' in low or 'tromboni' in low: a, o, c = 'Tbn.', 32, 'bass'
                else: a, o, c = 'Tpt.', 31, 'treble'
            abbr, order, clef = a, o, c
            break
    if abbr is None: abbr, order, clef = by_program(prog)
    if abbr is None: abbr = name.strip()[:12] or 'Part'
    if 'solo' in low and order >= 80: abbr += ' solo'; order = 70
    # a number: "Corno I", "Violine II", "Violin 2" (not "2 Oboi": a count of players)
    words = low.split()
    num = None
    for i, wd in enumerate(words):
        wd2 = wd.strip('.,()')
        if wd2 in ROMAN and i > 0: num = ROMAN[wd2]; break
    if num and abbr in ('Vln.', 'Hn.', 'Tpt.', 'Tbn.', 'Fl.', 'Ob.', 'Cl.', 'Bsn.'):
        abbr = abbr + ' ' + num
        if abbr.startswith('Vln.') and num == 'II': order += 0.5
    return abbr, order, clef

# --- the file's notes --------------------------------------------------------------------------------------------
def read_midi(path):
    mf = mido.MidiFile(path)
    div = mf.ticks_per_beat
    parts = collections.OrderedDict()   # (track, channel) -> dict
    tsigs, ksigs, title = [], [], ''
    expr = collections.defaultdict(list)   # channel -> [(tick, CC11)]: the file's dynamics, where it has them
    for ti, tr in enumerate(mf.tracks):
        t = 0; name = ''; prog = {}; held = {}
        for e in tr:
            t += e.time
            if e.type == 'track_name' and not name: name = e.name
            elif e.type == 'time_signature': tsigs.append((t, e.numerator, e.denominator))
            elif e.type == 'key_signature': ksigs.append((t, e.key))
            elif e.type == 'program_change': prog.setdefault(e.channel, e.program)
            elif e.type == 'control_change' and e.control == 11: expr[e.channel].append((t, e.value))
            elif e.type == 'note_on' and e.velocity > 0:
                held.setdefault((e.channel, e.note), []).append((t, e.velocity))
            elif e.type == 'note_off' or (e.type == 'note_on' and e.velocity == 0):
                q = held.get((e.channel, e.note))
                if q:
                    on, vel = q.pop(0)
                    p = parts.setdefault((ti, e.channel), dict(name=name, notes=[], prog=None, ch=e.channel))
                    p['notes'].append((on, max(t, on + 1), e.note, vel))
        for (ti2, ch), p in parts.items():
            if ti2 == ti:
                p['name'] = name or p['name']
                p['prog'] = prog.get(ch, 0)
        if ti == 0 and name and not title: title = name
    tsigs = sorted(set(tsigs)) or [(0, 4, 4)]
    at = collections.OrderedDict()   # (a tick: one key; another track's default C gives way to a real key)
    for t, k in sorted(set(ksigs), key=lambda x: (x[0], x[1] != 'C')):
        at[t] = k
    ksigs = [(t, k) for t, k in at.items()]
    ksigs = [x for i, x in enumerate(ksigs) if i == 0 or x[1] != ksigs[i - 1][1]]
    # no key, or only C major (a sequencer's default as often as the piece's key): the notes' key when it fits
    # clearly better
    if not ksigs or (len(ksigs) == 1 and ksigs[0][1] == 'C'):
        g, r, rc = guess_key(parts)
        if not ksigs or (key_of(g).sharps != 0 and r - rc > 0.08): ksigs = [(0, g)]
    # each note's level in dB (0: the loudest): the expression controller at its start, its velocity against its own
    # part's middle (a sequencer's velocities also balance the parts for one sound card: the timpani's median 30
    # in a Lucarelli file), and the piece's velocities as a whole
    allv = [n[3] for p in parts.values() for n in p['notes']]
    vall = statistics.median(allv) if allv else 100
    for p in parts.values():
        if not p['notes']: continue
        vmed = statistics.median(n[3] for n in p['notes'])
        ex = sorted(expr.get(p['ch'], []))
        et = [t for t, _ in ex]
        out = []
        for on, off, key, vel in p['notes']:
            i = bisect.bisect_right(et, on) - 1
            cc = ex[i][1] if i >= 0 else 127
            db = 40 * np.log10(max(cc, 1) / 127) + min(8.0, max(-12.0, 40 * np.log10(vel / vmed))) + 40 * np.log10(vall / 127)
            out.append((on, off, key, db))
        p['notes'] = out
    return div, parts, tsigs, ksigs, title

# Krumhansl-Kessler profiles: a file that names no key gets the best match to its notes' pitch classes, by duration
MAJOR = np.array([6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88])
MINOR = np.array([6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17])
NAMES12 = ['C', 'Db', 'D', 'Eb', 'E', 'F', 'F#', 'G', 'Ab', 'A', 'Bb', 'B']
MINOR12 = ['C', 'C#', 'D', 'Eb', 'E', 'F', 'F#', 'G', 'G#', 'A', 'Bb', 'B']

def guess_key(parts):
    h = np.zeros(12)
    for (ti, ch), p in parts.items():
        if ch == 9: continue
        for on, off, key, _ in p['notes']: h[key % 12] += off - on
    if not h.any(): return 'C', 0, 0
    best = max(((np.corrcoef(h, np.roll(prof, t))[0, 1], t, mode) for t in range(12)
                for prof, mode in ((MAJOR, ''), (MINOR, 'm'))))
    r, t, mode = best
    return (MINOR12[t] if mode else NAMES12[t]) + mode, r, np.corrcoef(h, MAJOR)[0, 1]

# --- quantizing ---------------------------------------------------------------------------------------------------
from fractions import Fraction as F

def snap(q):
    """A position in quarters onto the nearest 16th, 16th triplet or 32nd (16ths first)."""
    c16 = F(round(q * 4), 4); c6 = F(round(q * 6), 6); c32 = F(round(q * 8), 8)
    d16, d6, d32 = abs(q - c16), abs(q - c6), abs(q - c32)
    if d16 <= 0.04: return c16
    if d6 <= 0.04: return c6
    if d32 <= 0.03: return c32
    return min((d16, c16), (d6, c6), (d32, c32))[1]

def quantize(notes, div):
    """A part's notes -> [(onset, dur, [keys], vel)] in quarters (Fractions), one voice: chords by onset, each held to
    the next unless the file leaves a clear rest, an overlap cut at the next onset."""
    groups = collections.OrderedDict()
    for on, off, key, vel in sorted(notes):
        o = snap(on / div)
        g = groups.setdefault(o, [[], [], o])
        g[0].append((key, vel)); g[1].append(off / div)
    onsets = list(groups)
    out = []
    for i, o in enumerate(onsets):
        keys, offs, _ = groups[o]
        raw = max(offs) - float(o)
        unit = F(1, 6) if (o * 6).denominator == 1 and (o * 4).denominator != 1 else F(1, 8)
        if i + 1 < len(onsets):
            ioi = onsets[i + 1] - o
            if raw >= 0.45 * float(ioi) or (ioi <= 1 and raw >= 0.3 * float(ioi)) or raw > float(ioi): dur = ioi
            else: dur = max(snap(float(o) + raw) - o, unit)
            dur = min(dur, ioi)
        else:
            dur = max(snap(float(o) + raw) - o, unit)
        ks = sorted(set(k for k, _ in keys))
        vel = max(v for _, v in keys)
        out.append((o, dur, ks, vel))
    return out

# --- spelling -----------------------------------------------------------------------------------------------------
def key_of(name):
    """mido's key name ('F', 'Bbm', 'F#') -> a music21 Key."""
    minor = name.endswith('m')
    t = name[:-1] if minor else name
    t = t.replace('b', '-') if len(t) > 1 else t
    return m21.key.Key(t, 'minor' if minor else 'major')

def spelling(k):
    """pc -> (step, alter) in key k: its major (a minor key: the relative major's) scale, and the five others by what
    they usually are there: the raised 1st, 4th and 5th (the 5th raised: the relative minor's leading tone, B natural
    in Eb), the lowered 3rd and 7th."""
    major = k if k.mode == 'major' else k.relative
    sp = {}
    for p in major.getScale('major').getPitches('C4', 'B4'):
        sp[p.pitchClass] = (p.step, int(p.alter))
    T = major.tonic.pitchClass
    for d, raised in ((1, True), (3, False), (6, True), (8, True), (10, False)):
        pc = (T + d) % 12
        if raised: st, al = sp[(pc - 1) % 12]; sp[pc] = (st, al + 1)
        else: st, al = sp[(pc + 1) % 12]; sp[pc] = (st, al - 1)
        if abs(sp[pc][1]) > 1:   # (no double accidentals: the plain name, a white key or the key's own direction)
            white = {0: 'C', 2: 'D', 4: 'E', 5: 'F', 7: 'G', 9: 'A', 11: 'B'}
            sp[pc] = (white[pc], 0) if pc in white else ((white[pc - 1], 1) if major.sharps >= 0 else (white[(pc + 1) % 12], -1))
    return sp

def make_pitch(key, sp):
    step, alter = sp[key % 12]
    p = m21.pitch.Pitch(step)
    p.accidental = m21.pitch.Accidental(alter) if alter else None
    # the octave: the step's own (B# belongs to the octave below its sound, Cb above)
    base = {'C': 0, 'D': 2, 'E': 4, 'F': 5, 'G': 7, 'A': 9, 'B': 11}[step]
    p.octave = (key - base - alter) // 12 - 1
    return p

# a level in dB -> its mark (the upper bounds)
MARKS = [('pp', -30), ('p', -21), ('mp', -16), ('mf', -11), ('f', -6), ('ff', 99)]
def mark_index(db): return next(i for i, (_, hi) in enumerate(MARKS) if db < hi)

# --- the score ----------------------------------------------------------------------------------------------------
def build_score(path, xml_out):
    div, parts, tsigs, ksigs, title = read_midi(path)
    staves = []
    for (ti, ch), p in parts.items():
        if not p['notes']: continue
        if ch == 9: continue   # (the drum channel: not drawn yet)
        abbr, order, clef = instrument(p['name'], p['prog'] or 0)
        q = quantize(p['notes'], div)
        keys = [k for _, _, ks, _ in q for k in ks]
        if clef is None:
            med = statistics.median(keys)
            clef = 'treble' if med >= 60 else 'bass'
        shift = 12 if abbr == 'Cb.' else 0   # (the double bass sounds an octave under its notes)
        staves.append(dict(abbr=abbr, order=order, clef=clef, q=q, shift=shift, ti=ti))
    staves.sort(key=lambda s: (s['order'], s['ti']))
    # one name a staff: "Hn. I", "Hn. II"; two staves with one name: numbered
    count = collections.Counter(s['abbr'] for s in staves)
    seen = collections.Counter()
    for s in staves:
        if count[s['abbr']] > 1 and not re.search(r' (I|II|III|IV)$', s['abbr']):
            seen[s['abbr']] += 1; s['abbr'] += ' ' + ['I', 'II', 'III', 'IV', 'V', 'VI'][min(seen[s['abbr']] - 1, 5)]
    end = max(o + d for s in staves for o, d, _, _ in s['q'])
    score = m21.stream.Score()
    md = m21.metadata.Metadata(); md.title = ''; score.insert(0, md)
    m21parts = []
    for s in staves:
        part = m21.stream.Part()
        ins = m21.instrument.Instrument(); ins.partName = s['abbr']; ins.partAbbreviation = s['abbr']
        part.insert(0, ins)
        part.insert(0, {'treble': m21.clef.TrebleClef, 'bass': m21.clef.BassClef, 'alto': m21.clef.AltoClef,
                        'tenor': m21.clef.TenorClef}[s['clef']]())
        for t, n, d in tsigs:
            part.insert(F(t, div), m21.meter.TimeSignature('%d/%d' % (n, d)))
        kspans = []
        for t, kn in ksigs:
            k = key_of(kn); part.insert(F(t, div), m21.key.KeySignature(k.sharps)); kspans.append((F(t, div), spelling(k)))
        last_mark, last_end, last_mark_at = None, F(-100), F(-100)
        q = s['q']
        for i, (o, d, ks, vel) in enumerate(q):
            sp = kspans[0][1]
            for t0, spx in kspans:
                if t0 <= o: sp = spx
            pitches = [make_pitch(k + s['shift'], sp) for k in ks]
            el = m21.chord.Chord(pitches) if len(pitches) > 1 else m21.note.Note(pitches[0])
            el.duration = m21.duration.Duration(d)
            part.insert(o, el)
            # dynamics: at an entry (after a rest of a quarter or more) the entry's level, when it differs from the
            # last mark or after two bars' silence; within a phrase only a move of two marks that holds a bar
            lv = statistics.median(v for _, _, _, v in q[i:i + 6])
            mk = mark_index(lv)
            entry = o - last_end >= 1
            if (entry and (mk != last_mark or o - last_end >= 6)) or (
                    last_mark is not None and abs(mk - last_mark) >= 2 and o - last_mark_at >= 3 and
                    all(abs(mark_index(statistics.median(v for _, _, _, v in q[j:j + 6])) - mk) <= 1
                        for j in range(i, min(len(q), i + 6)))):
                part.insert(o, m21.dynamics.Dynamic(MARKS[mk][0])); last_mark = mk; last_mark_at = o
            if o > max(last_end, 0):
                part.insert(max(last_end, 0), m21.note.Rest(quarterLength=o - max(last_end, 0)))
            last_end = o + d
        if last_end < end: part.insert(last_end, m21.note.Rest(quarterLength=end - last_end))
        m21parts.append(part)
        score.insert(0, part)
    # brackets: the families
    fam = lambda s: 0 if s['order'] < 30 else 1 if s['order'] < 50 else 3 if s['order'] >= 80 else 2
    i = 0
    while i < len(staves):
        j = i
        while j + 1 < len(staves) and fam(staves[j + 1]) == fam(staves[i]): j += 1
        if j > i and fam(staves[i]) != 2:
            score.insert(0, m21.layout.StaffGroup(m21parts[i:j + 1], symbol='bracket', barTogether=True))
        i = j + 1
    score.makeNotation(inPlace=True)
    for part in score.parts:   # (a bar's silence: the whole-bar rest)
        for meas in part.getElementsByClass(m21.stream.Measure):
            notes = list(meas.recurse().notesAndRests)
            if len(notes) == 1 and notes[0].isRest:
                notes[0].fullMeasure = True
    score.write('musicxml', xml_out)
    return div, title, len(staves)

# --- the pages ----------------------------------------------------------------------------------------------------
def engrave(xml, scale):
    tk = verovio.toolkit()
    tk.setOptions({'pageWidth': int(W * 100 / scale), 'pageHeight': 60000, 'scale': scale,
                   'adjustPageHeight': True, 'breaks': 'auto', 'systemMaxPerPage': 1,
                   'pageMarginTop': 60, 'pageMarginBottom': 60, 'pageMarginLeft': 60, 'pageMarginRight': 80,
                   'header': 'none', 'footer': 'none', 'spacingStaff': 7, 'spacingSystem': 4,
                   'mmOutput': False, 'svgViewBox': False})
    tk.loadFile(xml)
    return tk

def page_geometry(svg):
    """The page's px scale, margin, the notes' and rests' x, the staves' top and bottom, the system's right end."""
    wpx = float(re.search(r'<svg width="([\d.]+)px"', svg).group(1))
    hpx = float(re.search(r'<svg width="[\d.]+px" height="([\d.]+)px"', svg).group(1))
    vb = re.search(r'class="definition-scale"[^>]*viewBox="0 0 ([\d.]+) ([\d.]+)"', svg)
    sx = wpx / float(vb.group(1))
    mx, my = map(float, re.search(r'class="page-margin" transform="translate\(([-\d.]+), ([-\d.]+)\)"', svg).groups())
    xs = {}
    for m in re.finditer(r'<g id="([^"]+)" class="(note|rest)[^"]*">\s*(?:<g class="notehead">\s*)?<use [^>]*translate\(([-\d.]+), ([-\d.]+)\)', svg):
        xs[m.group(1)] = (float(m.group(3)) + mx) * sx
    vbw = float(vb.group(1))
    lines = [(float(a), float(b), float(c)) for a, b, c in re.findall(r'<path d="M([-\d.]+) ([-\d.]+) L([-\d.]+) \2"', svg)
             if float(c) - float(a) > 0.03 * vbw]   # (the staves' lines, a bar each; ledger lines are shorter)
    if lines:
        top = (min(l[1] for l in lines) + my) * sx; bot = (max(l[1] for l in lines) + my) * sx
        right = (max(l[2] for l in lines) + mx) * sx
        gap = sorted(set(l[1] for l in lines))
        space = min(b - a for a, b in zip(gap, gap[1:]) if b > a) * sx if len(gap) > 1 else 10
    else:
        top, bot, right, space = 0, hpx, wpx, 10
    return dict(w=wpx, h=hpx, xs=xs, top=top, bot=bot, right=right, space=space)

def raster(svg):
    """The page drawn, cropped to what is on it: (image, its first row in the page)."""
    png = cairosvg.svg2png(bytestring=svg.encode(), output_width=W, background_color='white')
    a = np.asarray(Image.open(io.BytesIO(png)).convert('RGB'))
    rows = np.where((a < 200).any(axis=2).any(axis=1))[0]
    r0, r1 = (rows[0], rows[-1] + 1) if len(rows) else (0, a.shape[0])
    return a[r0:r1], r0

def place(crop, r0):
    """The cropped page on the screen, in the middle: (frame, the page's row 0 on the screen)."""
    canvas = np.full((H, W, 3), 255, np.uint8)
    h = min(crop.shape[0], H)
    top = max(0, (H - crop.shape[0]) // 2)
    canvas[top:top + h] = crop[:h]
    return canvas, top - r0

def read_ticks(path):
    div, start = None, 0.0
    per = collections.defaultdict(list)
    for line in open(path):
        if line.startswith('#'):
            m = re.search(r'division (\d+) start ([\d.]+)', line)
            if m: div, start = int(m.group(1)), float(m.group(2))
            continue
        t, s = line.split(); per[int(t)].append(float(s))
    ticks = sorted(per)
    secs = [statistics.median(per[t]) for t in ticks]
    for i in range(1, len(secs)): secs[i] = max(secs[i], secs[i - 1])   # (never back)
    return div, np.array(ticks, float), np.array(secs)

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('mid'); ap.add_argument('mp4')
    ap.add_argument('--wav'); ap.add_argument('--ticks'); ap.add_argument('--fps', type=int, default=30)
    ap.add_argument('--seconds', type=float, help='only so long (a test)')
    ap.add_argument('--keep', action='store_true', help='keep the MusicXML and the pages (OUT.musicxml, OUT-pNN.png)')
    a = ap.parse_args()
    stem = os.path.splitext(a.mp4)[0]
    wav, ticks = a.wav or stem + '.wav', a.ticks or stem + '.ticks'
    if not a.wav:
        env = dict(os.environ, PJ_TICKMAP=ticks)
        subprocess.run([os.path.join(HERE, 'pajupilli'), '-play', a.mid, '-o', wav], env=env, check=True)
    xml = stem + '.musicxml'
    div, title, nstaves = build_score(a.mid, xml)
    print('score: %d staves -> %s' % (nstaves, xml), file=sys.stderr)
    # the scale: a system fills the screen's height
    # (the tallest system's drawn height, ledger lines and marks included, fits the screen less a margin)
    target = H - 40
    def tallest(tk): return max(raster(tk.renderToSVG(p))[0].shape[0] for p in range(1, tk.getPageCount() + 1))
    scale, best = 45.0, None
    for _ in range(5):
        tk = engrave(xml, scale); hmax = tallest(tk)
        if hmax <= target and (best is None or scale > best): best = scale
        if target - 25 <= hmax <= target: break
        scale *= (target - 12) / hmax
    if best is None: best = scale * 0.92
    if best != scale: scale = best; tk = engrave(xml, scale); hmax = tallest(tk)
    print('scale %.1f: %d systems, the tallest %d px' % (scale, tk.getPageCount(), hmax), file=sys.stderr)
    pages = []
    for p in range(1, tk.getPageCount() + 1):
        svg = tk.renderToSVG(p)
        g = page_geometry(svg)
        img, off = place(*raster(svg))
        if a.keep: Image.fromarray(img).save('%s-p%02d.png' % (stem, p))
        pages.append(dict(g=g, img=img, off=off))
    # the time map: each onset's quarter -> the page and x of its notes and rests
    tm = tk.renderToTimemap({'includeRests': True, 'includeMeasures': False})
    tdiv, tt, ts = read_ticks(ticks)
    def sec(q): return float(np.interp(q * tdiv, tt, ts, left=ts[0] - (tt[0] - q * tdiv) / tdiv * 0.5, right=None)) if q * tdiv <= tt[-1] else float(ts[-1] + (q * tdiv - tt[-1]) / tdiv * 0.6)
    anchors = []   # (seconds, page, x)
    for e in tm:
        ids = list(e.get('on', [])) + list(e.get('restsOn', []))
        if not ids: continue
        pg = tk.getPageWithElement(ids[0])
        if pg < 1: continue
        xs = [pages[pg - 1]['g']['xs'][i] for i in ids if i in pages[pg - 1]['g']['xs']]
        if not xs: continue
        x = min(xs) + 0.55 * pages[pg - 1]['g']['space']
        anchors.append((sec(float(e['qstamp'])), pg - 1, x))
    anchors.sort()
    # each page ends at its system's right end when the next begins
    seq = []
    for i, (t, pg, x) in enumerate(anchors):
        seq.append((t, pg, x))
        nxt = anchors[i + 1] if i + 1 < len(anchors) else None
        if nxt is None or nxt[1] != pg:
            tend = nxt[0] if nxt else t + 2.0
            seq.append((tend - 1e-3, pg, pages[pg]['g']['right']))
    seq_t = [s[0] for s in seq]
    dur = float(subprocess.run(['ffprobe', '-v', 'error', '-show_entries', 'format=duration', '-of', 'csv=p=0', wav],
                               capture_output=True, text=True).stdout.strip())
    if a.seconds: dur = min(dur, a.seconds)
    nfr = int(dur * a.fps) + 1
    ff = subprocess.Popen(['ffmpeg', '-y', '-nostdin', '-hide_banner', '-loglevel', 'error',
                           '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', '%dx%d' % (W, H), '-r', str(a.fps), '-i', '-',
                           '-i', wav, '-c:v', 'libx264', '-preset', 'medium', '-crf', '18', '-pix_fmt', 'yuv420p',
                           '-c:a', 'aac', '-b:a', '320k', '-ar', '48000', '-shortest', '-movflags', '+faststart', a.mp4],
                          stdin=subprocess.PIPE)
    blue = np.array([66, 135, 205], float)
    for f in range(nfr):
        t = f / a.fps
        i = bisect.bisect_right(seq_t, t) - 1
        if i < 0: pg, x = seq[0][1], seq[0][2]
        else:
            t0, pg, x0 = seq[i]
            if i + 1 < len(seq) and seq[i + 1][1] == pg:
                t1, _, x1 = seq[i + 1]
                x = x0 + (x1 - x0) * min(1.0, (t - t0) / max(t1 - t0, 1e-6))
            else: x = x0
        P = pages[pg]; img = P['img'].copy()
        y0 = max(0, int(P['g']['top'] + P['off'] - 1.5 * P['g']['space'])); y1 = min(H, int(P['g']['bot'] + P['off'] + 1.5 * P['g']['space']))
        # the line, 3 px with soft edges (sub-pixel placed)
        for dx, wgt in ((-2, None), (-1, None), (0, None), (1, None), (2, None)):
            c = int(np.floor(x)) + dx
            if not 0 <= c < W: continue
            cov = max(0.0, min(1.0, 1.75 - abs(c + 0.5 - x)))
            if cov <= 0: continue
            col = img[y0:y1, c].astype(float)
            img[y0:y1, c] = (col * (1 - 0.85 * cov) + blue * 0.85 * cov).astype(np.uint8)
        ff.stdin.write(img.tobytes())
    ff.stdin.close(); ff.wait()
    print('%s: %d frames, %d systems' % (a.mp4, nfr, len(pages)), file=sys.stderr)

if __name__ == '__main__':
    main()
