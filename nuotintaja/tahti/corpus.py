"""tahti's test set: pieces of many kinds rendered by pajupilli as a recording would be (its own room, rubato on), with
the truth of their beats: the director's tempo map (PJ_TEMPO_DUMP: from each beat, seconds a quarter), read into each
quarter's time; and the bars' lengths from the score.

  python3 corpus.py            renders work/corpus/PIECE.wav (48 kHz, 2 channels) and PIECE.beats (quarter times, s)
"""
import os, sys, subprocess, multiprocessing as mp, importlib.util, glob
import numpy as np

HERE = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location('kaiuton_corpus', HERE + '/../kaiuton/corpus.py')
kc = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(kc)
PJ = os.path.abspath(HERE + '/../..')
OUT = HERE + '/work/corpus'
SECS = 30.0
M = '/home/jyrki/midi/'
KC = HERE + '/../kaiuton/work/corpus/'
# name: (source, kind); kinds: 'tune' (to develop on) or 'judge'
PIECES = {
    'symph_1': (M + 'symphony_1_1_(c)lucarelli.mid', 'tune'),
    'benblues': (M + 'benblues.mid', 'tune'),
    'walking': (M + 'walking.mid', 'judge'),
    'georgia': (M + 'georgia.mid', 'judge'),
    'rdmdngt': (M + 'rdmdngt.mid', 'tune'),
    'hammond': (M + 'hammond.mid', 'judge'),
    'anighting': (M + 'Anighting.mid', 'judge'),
    'bwv1007_2': (M + 'bwv1007-2.mid', 'tune'),
    'bwv1007_4': (M + 'bwv1007-4.mid', 'judge'),
    'bwv525_1': (M + 'bwv525-1.mid', 'judge'),
    'bwv530_3': (M + 'bwv530-3.mid', 'tune'),
    'bwv543': (M + 'jsbwv543.mid', 'judge'),
    'bwv0248a': (M + 'bwv0248a.mid', 'judge'),
    'symph_2': (M + 'symphony_1_2_(c)lucarelli.mid', 'judge'),
    'symph_4': (M + 'symphony_1_4_(c)lucarelli.mid', 'tune'),
    'rach2_1': (M + 'rachmaninov_concerto_2_1_(c)galimberti.mid', 'judge'),
    'rach1_3': (M + 'rachmaninoff_piano_concerto_1_3_(c)finley.mid', 'tune'),
    'quartet': (M + 'quartet.mid', 'judge'),
    'fugue': (KC + 'fugue.mid', 'judge'),
    'pastorale': (KC + 'pastorale.mid', 'tune'),
    'oratorio': (KC + 'oratorio.mid', 'judge'),
    'prelude': (KC + 'prelude.mid', 'judge'),
    'k458': (KC + 'k458.musicxml', 'judge'),
    'haydn': (KC + 'haydn.musicxml', 'tune'),
    'beethoven': (KC + 'beethoven.musicxml', 'judge'),
    'k458adagio': (KC + 'k458adagio.musicxml', 'judge'),
}
ENV = {'PJ_NOTE_SEEDS': '1'}


def beats_from_dump(path, until):
    """The quarters' times (s) from the director's map: rows (beat, seconds a quarter) from each beat on."""
    rows = np.loadtxt(path, ndmin=2)
    b0, ln = rows[:, 0], rows[:, 1]
    t0 = np.concatenate([[0], np.cumsum(np.diff(b0) * ln[:-1])]) + 0.0   # (the map starts at beat 0, 0 s)
    out, q = [], 0.0
    while True:
        i = max(0, np.searchsorted(b0, q, 'right') - 1)
        t = t0[i] + (q - b0[i]) * ln[i]
        if t > until: break
        out.append(t); q += 1
    return np.array(out)


def midi_beats(path, until):
    """The quarters' times (s) by a MIDI file's own tempo map (a band's pieces: the director plans no map of its
    own; the band plays to the file's grid)."""
    import struct
    d = open(path, 'rb').read()
    div = struct.unpack('>H', d[12:14])[0]
    pos, tempos = 14, []
    while pos < len(d) and d[pos:pos + 4] == b'MTrk':
        n = struct.unpack('>I', d[pos + 4:pos + 8])[0]; i, end, tick, run = pos + 8, pos + 8 + n, 0, 0
        while i < end:
            v = 0
            while True:
                c = d[i]; i += 1; v = (v << 7) | (c & 127)
                if c < 128: break
            tick += v
            st = d[i]
            if st == 0xFF:
                ty = d[i + 1]; i += 2; ln = 0
                while True:
                    c = d[i]; i += 1; ln = (ln << 7) | (c & 127)
                    if c < 128: break
                if ty == 0x51: tempos.append((tick, int.from_bytes(d[i:i + 3], 'big')))
                i += ln
            elif st in (0xF0, 0xF7):
                i += 1; ln = 0
                while True:
                    c = d[i]; i += 1; ln = (ln << 7) | (c & 127)
                    if c < 128: break
                i += ln
            else:
                if st & 0x80: run = st; i += 1
                i += 1 if (run & 0xF0) in (0xC0, 0xD0) else 2
        pos = end
    tempos = sorted(tempos) or [(0, 500000)]
    if tempos[0][0] > 0: tempos.insert(0, (0, 500000))
    out, q = [], 0
    while True:
        tk = q * div; t = 0.0
        for j, (tt, us) in enumerate(tempos):
            nxt = tempos[j + 1][0] if j + 1 < len(tempos) else None
            if nxt is not None and tk > nxt: t += (nxt - tt) / div * us / 1e6
            else: t += (tk - tt) / div * us / 1e6; break
        if t > until: break
        out.append(t); q += 1
    return np.array(out)


def time_signatures(path):
    """[(quarter, numerator, denominator)] from a MIDI file's time signature events (4/4 when none)."""
    import struct
    d = open(path, 'rb').read()
    div = struct.unpack('>H', d[12:14])[0]
    pos, out = 14, []
    while pos < len(d) and d[pos:pos + 4] == b'MTrk':
        n = struct.unpack('>I', d[pos + 4:pos + 8])[0]; i, end, tick, run = pos + 8, pos + 8 + n, 0, 0
        while i < end:
            v = 0
            while True:
                c = d[i]; i += 1; v = (v << 7) | (c & 127)
                if c < 128: break
            tick += v
            st = d[i]
            if st == 0xFF:
                ty = d[i + 1]; i += 2; ln = 0
                while True:
                    c = d[i]; i += 1; ln = (ln << 7) | (c & 127)
                    if c < 128: break
                if ty == 0x58: out.append((tick / div, d[i], 2 ** d[i + 1]))
                i += ln
            elif st in (0xF0, 0xF7):
                i += 1; ln = 0
                while True:
                    c = d[i]; i += 1; ln = (ln << 7) | (c & 127)
                    if c < 128: break
                i += ln
            else:
                if st & 0x80: run = st; i += 1
                i += 1 if (run & 0xF0) in (0xC0, 0xD0) else 2
        pos = end
    return sorted(set(out)) or [(0.0, 4, 4)]


def beat_quarters(num, den):
    """The felt beat in quarters by the time signature: compound meters (6, 9, 12 / 8) the dotted quarter; 3/8 the
    bar; 2/2 and 3/2 the half; else the denominator's note."""
    if den == 8 and num in (6, 9, 12): return 1.5
    if den == 8 and num == 3: return 0.5     # (3/8: the eighth; the bar is a slow beat at these tempos)
    return 4.0 / den


def felt_beats(name):
    """The felt beats' times (s): the quarters' times (PIECE.beats) read at the time signature's beat."""
    q = np.loadtxt('%s/%s.beats' % (OUT, name), ndmin=1)
    mid = '%s/%s.mid' % (OUT, name)
    src = PIECES[name][0]
    if os.path.exists(mid): ts = time_signatures(mid)
    elif src.endswith('.musicxml'):
        import re
        t = open(src).read()
        m = re.search(r'<beats>(\d+)</beats>\s*<beat-type>(\d+)</beat-type>', t)
        ts = [(0.0, int(m.group(1)), int(m.group(2)))] if m else [(0.0, 4, 4)]
    else: ts = [(0.0, 4, 4)]
    num, den = ts[0][1], ts[0][2]
    b = beat_quarters(num, den)
    # (a pickup: the first full bar's downbeat a beat; read from a MusicXML's implicit first measure)
    off = 0.0
    if src.endswith('.musicxml'):
        import re
        t = open(src).read()
        m1 = re.search(r'<measure[^>]*implicit="yes"[^>]*>(.*?)</measure>', t, re.S)
        dv = re.search(r'<divisions>(\d+)</divisions>', t)
        if m1 and dv:
            # (the pickup's length: the first part's notes' durations in it, chords counted once)
            notes = re.findall(r'<note>(.*?)</note>', m1.group(1), re.S)
            L = sum(int(re.search(r'<duration>(\d+)</duration>', n).group(1)) for n in notes
                    if '<chord/>' not in n and re.search(r'<duration>', n) and '<grace' not in n)
            backup = re.search(r'<backup>', m1.group(1))
            if backup:   # (several voices: the first one's)
                first = m1.group(1)[:backup.start()]
                L = sum(int(re.search(r'<duration>(\d+)</duration>', n).group(1)) for n in re.findall(r'<note>(.*?)</note>', first, re.S)
                        if '<chord/>' not in n and '<grace' not in n)
            off = (L / int(dv.group(1))) % b
    pos = np.arange(off, len(q) - 1, b)
    return np.interp(pos, np.arange(len(q)), q), (num, den)


def render(name):
  try:
    return _render(name)
  except Exception as e:
    return 'FAILED %s: %s' % (name, e)


def _render(name):
    src, _ = PIECES[name]
    o = '%s/%s.wav' % (OUT, name)
    if os.path.exists(o) and os.path.exists('%s/%s.beats' % (OUT, name)): return o
    if src.endswith('.mid'):
        cut = '%s/%s.mid' % (OUT, name)
        kc.cut_midi(src, cut, SECS + 2)
    else:
        cut = src
    dump = '%s/%s.tempo' % (OUT, name)
    r = subprocess.run([PJ + '/pajupilli', '-play', cut, '-o', o + '.full.wav'], env={**os.environ, **ENV, 'PJ_TEMPO_DUMP': dump},
                       capture_output=True, cwd=PJ, text=True, errors='replace')
    from scipy.io import wavfile
    fs, x = wavfile.read(o + '.full.wav')
    x = x.astype(np.float32) / (32768 if x.dtype == np.int16 else 1)
    n = min(len(x), int(SECS * fs))
    wavfile.write(o, fs, x[:n]); os.remove(o + '.full.wav')
    if os.path.exists(dump): bt = beats_from_dump(dump, n / fs)
    elif cut.endswith('.mid'): bt = midi_beats(cut, n / fs)
    else: raise RuntimeError('no tempo map')
    np.savetxt('%s/%s.beats' % (OUT, name), bt, fmt='%.4f')
    open('%s/%s.log' % (OUT, name), 'w').write(r.stderr[-4000:])
    return o


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    names = sys.argv[1:] or list(PIECES)
    with mp.Pool(min(14, len(names))) as pool:
        for o in pool.imap_unordered(render, names): print(o, flush=True)
