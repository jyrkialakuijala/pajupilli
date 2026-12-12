"""kaikukoppa's test set: instruments with a body, each played alone and dry (no room: that is kaiuton's), rendered
twice from one performance: as heard (body) and as its strings give it to the body (strings, PJ_BODY_OUT 1).
The body still steps and stays coupled in both; only what leaves the instrument differs.

  python3 corpus.py [INSTRUMENT ...]    renders work/corpus/INST_PIECE_{body,strings}.wav (48 kHz, 2 channels)

Pieces per instrument: 'scale' (chromatic, soft and loud, short and long) and 'lineA' (a drawn melodic line, with
chords where the instrument has them) to learn from; 'lineB' (another draw) and the real music listed in REAL
to judge on. Draws: numpy's default_rng, a seed per instrument and piece.
(The MIDI tools are kaiuton's corpus.py's; nothing of the room's removal is used.)
"""
import os, sys, subprocess, multiprocessing as mp
import numpy as np
from scipy.io import wavfile

HERE = os.path.dirname(os.path.abspath(__file__))
import importlib.util
_spec = importlib.util.spec_from_file_location('kaiuton_corpus', HERE + '/../kaiuton/corpus.py')
kc = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(kc)   # (write_midi, cut_midi)

PJ = os.path.abspath(HERE + '/../..')
OUT = HERE + '/work/corpus'
SECS = 12.0
# name: (GM program, lowest, highest key, chords)
INST = {
    'violin': (40, 55, 100, False), 'viola': (41, 48, 88, False), 'cello': (42, 36, 76, False),
    'contrabass': (43, 28, 60, False), 'piano': (0, 28, 100, True), 'nylon': (24, 40, 81, True),
    'steel': (25, 40, 84, True), 'harp': (46, 30, 96, True), 'harpsichord': (6, 36, 86, True),
    'dulcimer': (15, 50, 86, True), 'koto': (107, 50, 86, False), 'banjo': (105, 48, 84, True),
}
REAL = {'cello': ('/home/jyrki/midi/strings/dl/bwv1007-mids/bwv1007-1.mid', 'prelude'),
        'viola': ('/home/jyrki/midi/strings/dl/bwv1007-mids/bwv1007-viola-1.mid', 'prelude')}
ENV = {'PJ_RUBATO': '0', 'PJ_NOTE_SEEDS': '1', 'PJ_AUTO_VOLUME': '0'}
SEEDS = {'lineA': 1, 'lineB': 2}


def pieces(inst):
    out = {'scale': 'learn', 'lineA': 'learn', 'lineB': 'judge'}
    if inst in REAL: out[REAL[inst][1]] = 'judge'
    return out


def scale(lo, hi):
    notes, t = [], 0.0
    keys = list(range(lo, hi + 1, 2)) + list(range(hi - 1, lo - 1, -2))
    for i, k in enumerate(keys):
        d = [0.25, 0.5, 1.0][i % 3]; v = [45, 100][(i // 3) % 2]
        notes.append((t, d * 0.9, k, v)); t += d
        if t > SECS - 1: break
    return notes


def line(lo, hi, chords, seed, inst_no):
    rng = np.random.default_rng([seed, inst_no])
    notes, t, k = [], 0.0, (lo + hi) // 2
    while t < SECS - 1:
        d = float(rng.choice([0.15, 0.3, 0.3, 0.6, 1.2, 2.0]))
        k = int(np.clip(k + rng.integers(-7, 8), lo, hi))
        v = int(rng.integers(40, 111))
        leg = float(rng.choice([0.5, 0.9, 1.0]))
        notes.append((t, d * leg, k, v))
        if chords and rng.random() < 0.35:
            for iv in rng.choice([3, 4, 5, 7, 8, 12], size=int(rng.integers(1, 3)), replace=False):
                if k - iv >= lo: notes.append((t, d * leg, k - int(iv), max(30, v - 15)))
        t += d
    return notes


def notes(inst, piece):
    """The drawn pieces' notes (s, s, key, velocity), as written."""
    prog, lo, hi, ch = INST[inst]
    if piece == 'scale': return scale(lo, hi)
    return line(lo, hi, ch, SEEDS[piece], list(INST).index(inst))


def make_scores(insts):
    os.makedirs(OUT, exist_ok=True)
    for n in insts:
        i = list(INST).index(n)   # (the draws by the instrument's place in INST, whichever are made now)
        prog, lo, hi, ch = INST[n]
        # (tempo 1 beat a second: beats are seconds)
        kc.write_midi('%s/%s_scale.mid' % (OUT, n), [(0, prog, scale(lo, hi))], tempo_us=1000000)
        for p, s in SEEDS.items():
            kc.write_midi('%s/%s_%s.mid' % (OUT, n, p), [(0, prog, line(lo, hi, ch, s, i))], tempo_us=1000000)
        if n in REAL:
            f = '%s/%s_%s.mid' % (OUT, n, REAL[n][1])
            kc.cut_midi(REAL[n][0], f, SECS + 1)
            # (played on this instrument: the file's program changes set to its program; the viola's suite file
            # asks for a cello)
            d = bytearray(open(f, 'rb').read())
            for j in range(len(d) - 1):
                if d[j] & 0xF0 == 0xC0 and d[j + 1] < 128: d[j + 1] = prog
            open(f, 'wb').write(bytes(d))


def render(job):
    inst, piece, mode = job
    o = '%s/%s_%s_%s.wav' % (OUT, inst, piece, 'strings' if mode else 'body')
    if os.path.exists(o): return o
    tmp = o + '.full.wav'
    subprocess.run([PJ + '/pajupilli', '-play', '%s/%s_%s.mid' % (OUT, inst, piece), '-room', 'dry', '-o', tmp],
                   env={**os.environ, **ENV, 'PJ_BODY_OUT': str(mode)}, capture_output=True, cwd=PJ)
    fs, x = wavfile.read(tmp); assert fs == 48000
    x = x.astype(np.float32) / (32768 if x.dtype == np.int16 else 1)
    n = int(SECS * fs); x = np.concatenate([x, np.zeros((max(0, n - len(x)), x.shape[1]), np.float32)])[:n]
    wavfile.write(o, fs, x); os.remove(tmp)
    return o


if __name__ == '__main__':
    insts = sys.argv[1:] or list(INST)
    make_scores(insts)
    jobs = [(i, p, m) for i in insts for p in pieces(i) for m in (0, 1)]
    with mp.Pool(min(24, len(jobs))) as pool:
        for o in pool.imap_unordered(render, jobs): print(o, flush=True)
