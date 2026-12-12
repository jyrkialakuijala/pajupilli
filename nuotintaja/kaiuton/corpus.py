"""kaiuton's test set: pieces with held notes played by pajupilli in its rooms, each render three times from one
performance: the whole room at the microphones (wet), the direct paths alone (dry, PJ_ROOM_OUT 1) and all but the
late reverberation (early: the direct paths with the walls' first and second reflections and their scattered
clusters, PJ_ROOM_OUT 3; the truth kaiuton aims at: the hall's tail gone, the reflections that fuse with the note
kept). The room runs in all, the players hear it alike: dry + the rest = wet to float rounding (-126 dB).

  python3 corpus.py [PIECE ...]      renders into work/corpus/PIECE_ROOM_{wet,dry,early}.wav (48 kHz, 2 channels)
"""
import os, sys, struct, subprocess, multiprocessing as mp
import numpy as np
from scipy.io import wavfile

HERE = os.path.dirname(os.path.abspath(__file__))
PJ = os.path.abspath(HERE + '/../..')
OUT = HERE + '/work/corpus'
MIDI = '/home/jyrki/midi/strings/'
SECS = 12.0
ROOMS = ['smallhall', 'hall', 'concert', 'church', 'hall13', 'hall25']
# (rooms made from pajupilli's with its knobs: a drier hall, and a longer one darker at the top)
ROOMVAR = {'hall13': ('hall', {'PJ_ROOM_RT60': '1.3'}), 'hall25': ('hall', {'PJ_ROOM_RT60': '2.5', 'PJ_ROOM_RTHIGH': '2'})}
# (file, start s, seconds, tuning set: the methods' knobs are chosen on 'tune', judged again on 'check')
PIECES = {
    'mozart40': (PJ + '/nuotintaja/trials/match/out/mozart40_22s_a459b.musicxml', 0, SECS, 'tune'),
    'sarabande': (MIDI + 'cello_bach_suite1_sarabande.mid', 0, SECS, 'tune'),
    'held': (OUT + '/held.mid', 0, SECS, 'tune'),
    'beethoven': (OUT + '/beethoven.musicxml', 0, SECS, 'tune'),     # (the first bars: cut_xml)
    'corelli': (MIDI + 'trio_corelli_op3no1_grave.xml', 0, SECS, 'check'),
    'haydn': (OUT + '/haydn.musicxml', 0, SECS, 'check'),
    'flutepiano': (OUT + '/flutepiano.mid', 0, 8.0, 'check'),
    # (more music, 2026-12-11: the learned gain generalised poorly from four pieces)
    'k458adagio': (OUT + '/k458adagio.musicxml', 0, SECS, 'tune'),
    'pastorale': (OUT + '/pastorale.mid', 0, SECS, 'tune'),
    'prelude': (OUT + '/prelude.mid', 0, SECS, 'tune'),
    'oratorio': (OUT + '/oratorio.mid', 0, SECS, 'tune'),
    'k458': (OUT + '/k458.musicxml', 0, SECS, 'check'),
    'fugue': (OUT + '/fugue.mid', 0, SECS, 'check'),
    'haydn1': (OUT + '/haydn1.musicxml', 0, SECS, 'check'),
}
ENV = {'PJ_RUBATO': '0', 'PJ_SOLO_STRINGS': 'section', 'PJ_NOTE_SEEDS': '1'}


def _vl(n):
    b = [n & 127]; n >>= 7
    while n: b.insert(0, (n & 127) | 128); n >>= 7
    return bytes(b)


def _track(ev):
    ev.sort(key=lambda e: e[0]); out = b''; t = 0
    for tt, d in ev: out += _vl(tt - t) + d; t = tt
    out += b'\x00\xff\x2f\x00'
    return b'MTrk' + struct.pack('>I', len(out)) + out


def write_midi(path, parts, tempo_us=500000, tpq=480):
    """parts: [(channel, program, [(beat, beats, key, velocity)])]"""
    tr = [_track([(0, b'\xff\x51\x03' + tempo_us.to_bytes(3, 'big'))])]
    for ch, prog, notes in parts:
        ev = [(0, bytes([0xC0 | ch, prog]))]
        for s, d, k, v in notes:
            ev.append((int(s * tpq), bytes([0x90 | ch, k, v]))); ev.append((int((s + d) * tpq), bytes([0x80 | ch, k, 0])))
        tr.append(_track(ev))
    open(path, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 1, len(tr), tpq) + b''.join(tr))


def make_scores():
    os.makedirs(OUT, exist_ok=True)
    # The flute and piano piece of nuotintaja's first trial (trials/mk.py).
    fl = [(0, .5, 72, 90), (1, .5, 76, 90), (2, .25, 79, 100), (2.5, 1, 84, 100), (4, .5, 77, 80), (4.5, .5, 74, 80), (5, 1.5, 72, 80)]
    pn = [(0, .3, 48, 90), (0, .3, 55, 80), (0, .3, 64, 80), (1, .3, 53, 90), (1, .3, 57, 80), (1, .3, 65, 80), (2, 1.5, 43, 95),
          (2, 1.5, 59, 80), (2, 1.5, 62, 80), (4, .3, 48, 90), (4.5, .3, 52, 80), (5, 1.5, 48, 90), (5, 1.5, 55, 80), (5, 1.5, 64, 80)]
    write_midi(OUT + '/flutepiano.mid', [(0, 73, fl), (1, 0, pn)])
    # Held notes against short ones, the case the room's removal spoils: a string chord held 4 beats under oboe
    # staccato, a horn swelling through, a pizzicato bass; then a cut-off into silence (the tail alone), and chords
    # held over a change of harmony (one note kept, the others moving: the kept note must stay level).
    vn1 = [(0, 4, 76, 70), (4, 4, 77, 70), (8, 3.5, 76, 80), (12, 6, 79, 60)]
    vn2 = [(0, 4, 67, 70), (4, 4, 69, 70), (8, 3.5, 67, 80), (12, 6, 72, 60)]
    va = [(0, 8, 60, 70), (8, 3.5, 60, 80), (12, 6, 64, 60)]          # (the viola's C kept over the change)
    vc = [(0, 4, 48, 75), (4, 4, 53, 75), (8, 3.5, 48, 85), (12, 6, 48, 65)]
    ob = [(b * 0.5, 0.2, k, 85) for b, k in zip(range(16), [72, 74, 76, 77, 79, 77, 76, 74, 72, 74, 76, 77, 79, 81, 83, 84])]
    hn = [(1, 6, 55, 60), (12.5, 5, 60, 55)]
    cb = [(b, 0.3, k, 90) for b, k in zip(range(0, 8), [36, 36, 41, 41, 36, 36, 41, 43])]
    cut_xml(MIDI + 'quartet_beethoven_op18no1_2.mxl', OUT + '/beethoven.musicxml', 8)
    cut_xml(MIDI + 'quartet_haydn_op74no1_2.xml', OUT + '/haydn.musicxml', 10)
    cut_xml(MIDI + 'quartet_mozart_k458_3.mxl', OUT + '/k458adagio.musicxml', 8)
    cut_xml(MIDI + 'quartet_mozart_k458_1.mxl', OUT + '/k458.musicxml', 12)
    cut_xml(MIDI + 'quartet_haydn_op74no1_1.xml', OUT + '/haydn1.musicxml', 10)
    cut_midi(MIDI + 'quartet_corelli_op6no8_pastorale.mid', OUT + '/pastorale.mid', SECS + 1)
    cut_midi(MIDI + 'cello_bach_suite1_prelude.mid', OUT + '/prelude.mid', SECS + 1)
    cut_midi('/home/jyrki/midi/bwv0248a.mid', OUT + '/oratorio.mid', SECS + 1)
    cut_midi(MIDI + 'quartet_bach_art_of_fugue_1.mid', OUT + '/fugue.mid', SECS + 1)
    write_midi(OUT + '/held.mid', [(0, 40, vn1), (1, 40, vn2), (2, 41, va), (3, 42, vc), (4, 68, ob), (5, 60, hn), (6, 45, cb)],
               tempo_us=600000)


def cut_xml(src, dst, measures):
    """A score's first bars (a whole movement takes an hour to render): each part's first measures kept."""
    import zipfile, xml.etree.ElementTree as ET
    if src.endswith('.mxl'):
        z = zipfile.ZipFile(src)
        name = [n for n in z.namelist() if n.endswith('.xml') and not n.startswith('META-INF')][0]
        data = z.read(name)
    else:
        data = open(src, 'rb').read()
    root = ET.fromstring(data)
    for part in root.findall('part'):
        for m in part.findall('measure')[measures:]: part.remove(m)
    ET.ElementTree(root).write(dst, encoding='utf-8', xml_declaration=True)


def _rvl(b, i):
    v = 0
    while True:
        c = b[i]; i += 1; v = (v << 7) | (c & 127)
        if c < 128: return v, i


def cut_midi(src, dst, secs):
    """A MIDI file's first secs seconds (by its tempo map): later events dropped, the notes still sounding ended
    there."""
    b = open(src, 'rb').read()
    assert b[:4] == b'MThd'
    fmt, ntr, div = struct.unpack('>HHH', b[8:14])
    i = 8 + struct.unpack('>I', b[4:8])[0]
    tracks = []
    for _ in range(ntr):
        ln = struct.unpack('>I', b[i + 4:i + 8])[0]; d = b[i + 8:i + 8 + ln]; i += 8 + ln
        ev = []; t = 0; j = 0; run = None
        while j < len(d):
            dt, j = _rvl(d, j); t += dt
            c = d[j]
            if c == 0xFF:
                ty = d[j + 1]; l, k = _rvl(d, j + 2); ev.append((t, d[j:k + l])); j = k + l
            elif c in (0xF0, 0xF7):
                l, k = _rvl(d, j + 1); ev.append((t, d[j:k + l])); j = k + l
            else:
                if c & 0x80: run = c; j += 1
                n = 1 if (run & 0xF0) in (0xC0, 0xD0) else 2
                ev.append((t, bytes([run]) + d[j:j + n])); j += n
        tracks.append(ev)
    # the tick where secs falls, by the tempo map
    tempos = sorted((t, int.from_bytes(e[3:6], 'big')) for ev in tracks for t, e in ev if e[0] == 0xFF and e[1] == 0x51)
    tempos = tempos or [(0, 500000)]
    if tempos[0][0] > 0: tempos.insert(0, (0, 500000))
    sec = 0.0; limit = None
    for k, (t0, us) in enumerate(tempos):
        t1 = tempos[k + 1][0] if k + 1 < len(tempos) else 1 << 40
        span = (t1 - t0) * us / 1e6 / div
        if sec + span >= secs: limit = int(t0 + (secs - sec) * 1e6 * div / us); break
        sec += span
    out = []
    for ev in tracks:
        keep = []; on = {}
        for t, e in ev:
            if e[0] == 0xFF and e[1] == 0x2F: continue
            if t >= limit: continue
            st = e[0] & 0xF0
            if st == 0x90 and e[2] > 0: on[(e[0] & 15, e[1])] = 1
            elif st == 0x80 or st == 0x90: on.pop((e[0] & 15, e[1]), None)
            keep.append((t, e))
        for ch, key in on: keep.append((limit, bytes([0x80 | ch, key, 0])))
        out.append(_track(keep))
    open(dst, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 1, len(out), div) + b''.join(out))


def render(job):
    piece, room, mode = job
    f, start, secs, _ = PIECES[piece]
    tag = {0: 'wet', 1: 'dry', 3: 'early'}[mode]
    o = '%s/%s_%s_%s.wav' % (OUT, piece, room, tag)
    if os.path.exists(o): return o
    tmp = o + '.full.wav'
    base, extra = ROOMVAR.get(room, (room, {}))
    cmd = [PJ + '/pajupilli', '-play', f, '-room', base, '-o', tmp] + (['-start_time', str(start)] if start else [])
    subprocess.run(cmd, env={**os.environ, **ENV, **extra, 'PJ_ROOM_OUT': str(mode)}, capture_output=True, cwd=PJ)
    fs, x = wavfile.read(tmp)
    assert fs == 48000, fs
    x = x.astype(np.float32) / (32768 if x.dtype == np.int16 else 1)
    n = int(secs * fs); x = np.concatenate([x, np.zeros((max(0, n - len(x)), x.shape[1]), np.float32)])[:n]
    wavfile.write(o, fs, x); os.remove(tmp)
    return o


if __name__ == '__main__':
    make_scores()
    rooms = os.environ.get('ROOMS', ','.join(ROOMS)).split(',')
    ps = sys.argv[1:] or list(PIECES)
    jobs = [(p, r, m) for p in ps for r in rooms for m in (0, 1, 3)]
    with mp.Pool(min(28, len(jobs))) as pool:
        for o in pool.imap_unordered(render, jobs): print(o, flush=True)
