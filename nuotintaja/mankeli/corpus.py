"""mankeli's test set: instruments that play with vibrato, each alone and dry, rendered twice from one performance:
with its vibrato (vib) and without (flat, PJ_VIB_OUT 0: the vibrato's wheels still turn, only their reach to the
sound is gone).

  python3 corpus.py [INSTRUMENT ...]    renders work/corpus/INST_PIECE_{vib,flat}.wav (48 kHz, 2 channels)

Pieces: lineA (to tune on), lineB, lineC (to judge on): drawn slow lines of long notes, mostly joined, the draws
numpy's default_rng by piece and instrument; and on the cello Bach's first suite's sarabande (judged).
"""
import os, sys, subprocess, multiprocessing as mp, importlib.util
import numpy as np
from scipy.io import wavfile

HERE = os.path.dirname(os.path.abspath(__file__))
_spec = importlib.util.spec_from_file_location('kaiuton_corpus', HERE + '/../kaiuton/corpus.py')
kc = importlib.util.module_from_spec(_spec); _spec.loader.exec_module(kc)   # (write_midi, cut_midi)

PJ = os.path.abspath(HERE + '/../..')
OUT = HERE + '/work/corpus'
SECS = 12.0
# name: (GM program, lowest, highest key)
INST = {
    'violin': (40, 55, 93), 'viola': (41, 48, 81), 'cello': (42, 36, 69), 'contrabass': (43, 28, 55),
    'flute': (73, 60, 91), 'oboe': (68, 58, 86), 'clarinet': (71, 50, 84), 'altosax': (65, 49, 78),
    'trumpet': (56, 55, 79), 'horn': (60, 41, 72),
}
REAL = {'cello': ('/home/jyrki/midi/strings/cello_bach_suite1_sarabande.mid', 'sarabande')}
ENV = {'PJ_RUBATO': '0', 'PJ_NOTE_SEEDS': '1', 'PJ_AUTO_VOLUME': '0'}
SEEDS = {'lineA': 1, 'lineB': 2, 'lineC': 3, 'fastA': 4, 'fastB': 5}


def pieces(inst):
    out = {'lineA': 'tune', 'lineB': 'judge', 'lineC': 'judge', 'fastA': 'tune', 'fastB': 'judge'}
    if inst in REAL: out[REAL[inst][1]] = 'judge'
    return out


def line(lo, hi, seed, inst_no, fast=False):
    """A slow line of long notes; fast: notes of 0.2 .. 0.6 s, a long one now and then (the vibrato carried
    through short notes)."""
    rng = np.random.default_rng([seed, inst_no, 7])
    notes, t, k = [], 0.0, (lo + hi) // 2
    while t < SECS - 1:
        d = float(rng.choice([0.2, 0.3, 0.3, 0.4, 0.4, 0.6, 1.2] if fast else [0.4, 0.8, 1.2, 1.6, 2.4, 3.0]))
        k = int(np.clip(k + rng.integers(-5, 6), lo, hi))
        v = int(rng.integers(50, 111))
        leg = float(rng.choice([0.85, 1.0, 1.0]))
        notes.append((t, min(d * leg, SECS - 0.5 - t), k, v)); t += d
    return notes


def notes(inst, piece):
    prog, lo, hi = INST[inst]
    return line(lo, hi, SEEDS[piece], list(INST).index(inst), piece.startswith('fast'))


# several voices: two instruments together, each its own drawn line (seeds 11/12: tune, 21/22: judge)
DUETS = [('violin', 'cello'), ('flute', 'viola'), ('trumpet', 'horn')]
DUET_SEEDS = {'duetA': (11, 12), 'duetB': (21, 22)}


def duet_name(pair): return '%s+%s' % pair


def duet_notes(pair, piece):
    """Each voice's notes (s, s, key, vel)."""
    out = []
    for inst, sd in zip(pair, DUET_SEEDS[piece]):
        prog, lo, hi = INST[inst]
        out.append(line(lo, hi, sd, list(INST).index(inst), False))
    return out


def make_duets():
    os.makedirs(OUT, exist_ok=True)
    for pair in DUETS:
        for p in DUET_SEEDS:
            ns = duet_notes(pair, p)
            kc.write_midi('%s/%s_%s.mid' % (OUT, duet_name(pair), p),
                          [(ch, INST[i][0], n) for ch, (i, n) in enumerate(zip(pair, ns))], tempo_us=1000000)


def make_scores(insts):
    os.makedirs(OUT, exist_ok=True)
    for n in insts:
        prog = INST[n][0]
        for p in SEEDS:
            kc.write_midi('%s/%s_%s.mid' % (OUT, n, p), [(0, prog, notes(n, p))], tempo_us=1000000)
        if n in REAL:
            f = '%s/%s_%s.mid' % (OUT, n, REAL[n][1])
            kc.cut_midi(REAL[n][0], f, SECS + 1)


def render(job):
    inst, piece, mode = job
    o = '%s/%s_%s_%s.wav' % (OUT, inst, piece, 'vib' if mode else 'flat')
    if os.path.exists(o): return o
    tmp = o + '.full.wav'
    subprocess.run([PJ + '/pajupilli', '-play', '%s/%s_%s.mid' % (OUT, inst, piece), '-room', 'dry', '-o', tmp],
                   env={**os.environ, **ENV, 'PJ_VIB_OUT': str(mode)}, capture_output=True, cwd=PJ)
    fs, x = wavfile.read(tmp); assert fs == 48000
    x = x.astype(np.float32) / (32768 if x.dtype == np.int16 else 1)
    n = int(SECS * fs); x = np.concatenate([x, np.zeros((max(0, n - len(x)), x.shape[1]), np.float32)])[:n]
    wavfile.write(o, fs, x); os.remove(tmp)
    return o


if __name__ == '__main__':
    if sys.argv[1:] == ['duets']:
        make_duets()
        jobs = [(duet_name(d), p, m) for d in DUETS for p in DUET_SEEDS for m in (0, 1)]
        with mp.Pool(len(jobs)) as pool:
            for o in pool.imap_unordered(render, jobs): print(o, flush=True)
        sys.exit()
    insts = sys.argv[1:] or list(INST)
    make_scores(insts)
    jobs = [(i, p, m) for i in insts for p in pieces(i) for m in (0, 1)]
    with mp.Pool(min(24, len(jobs))) as pool:
        for o in pool.imap_unordered(render, jobs): print(o, flush=True)
