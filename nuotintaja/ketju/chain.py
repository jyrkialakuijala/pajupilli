"""ketju ("the chain"): kaiuton (the room), then kaikukoppa (the instrument's body), then mankeli (the vibrato), on one
recording, each stage judged against its own truth from the same performance:

  in    the room, the body, the vibrato           (PJ_ROOM_OUT 0)
  T1    the room's early part only                (PJ_ROOM_OUT 3: kaiuton's truth)
  T2    and the strings' signal, not the body's   (+ PJ_BODY_OUT 1: kaikukoppa's)
  T3    and no vibrato                            (+ PJ_VIB_OUT 0: mankeli's)

  python3 chain.py render      the renders: work/corpus/INST_PIECE_ROOM_{in,T1,T2,T3}.wav
  python3 chain.py run         the chain and the stages alone (each fed its own truth input), the table

Bowed strings (a body and a vibrato): violin, viola, cello, double bass; mankeli's drawn lines lineB, lineC, fastB
(none of the three stages trained on them); rooms hall and hall13 (RT60 1.3 s).
"""
import os, sys, subprocess, json, multiprocessing as mp, importlib.util
import numpy as np
from scipy.io import wavfile
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'progress')); import progress   # (progress as it goes)

HERE = os.path.dirname(os.path.abspath(__file__))
NU = os.path.abspath(HERE + '/..')
PJ = os.path.abspath(NU + '/..')
OUT = HERE + '/work/corpus'
INSTS = ['violin', 'viola', 'cello', 'contrabass']
PIECES = ['lineB', 'lineC', 'fastB']
ROOMS = {'hall': ('hall', {}), 'hall13': ('hall', {'PJ_ROOM_RT60': '1.3'})}
MODES = {'in': {}, 'T1': {'PJ_ROOM_OUT': '3'}, 'T2': {'PJ_ROOM_OUT': '3', 'PJ_BODY_OUT': '1'},
         'T3': {'PJ_ROOM_OUT': '3', 'PJ_BODY_OUT': '1', 'PJ_VIB_OUT': '0'}}
SECS = 12.0
ENV = {'PJ_RUBATO': '0', 'PJ_NOTE_SEEDS': '1', 'PJ_AUTO_VOLUME': '0'}


def _load_module(name, path):
    spec = importlib.util.spec_from_file_location(name, path)
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    return m


def render(job):
    inst, piece, room, mode = job
    o = '%s/%s_%s_%s_%s.wav' % (OUT, inst, piece, room, mode)
    if os.path.exists(o): return o
    mid = '%s/mankeli/work/corpus/%s_%s.mid' % (NU, inst, piece)
    rname, renv = ROOMS[room]
    r = subprocess.run([HERE + '/work/pajupilli.snapshot', '-play', mid, '-room', rname, '-o', o + '.full.wav'],
                       env={**os.environ, **ENV, **renv, **MODES[mode]}, capture_output=True, cwd=PJ)
    fs, x = wavfile.read(o + '.full.wav')
    x = x.astype(np.float32) / (32768 if x.dtype == np.int16 else 1)
    n = int(SECS * fs); x = np.concatenate([x, np.zeros((max(0, n - len(x)), x.shape[1]), np.float32)])[:n]
    wavfile.write(o, fs, x); os.remove(o + '.full.wav')
    return o


def load(p):
    fs, x = wavfile.read(p)
    x = x.astype(np.float64) / (32768 if x.dtype == np.int16 else 1)
    return x if x.ndim == 2 else np.stack([x, x], 1)


RUNNERS = {
    'room': ('kaiuton', "import learned; y = learned.apply(x, model='work/learned_early_all_6rooms.pkl', tsmooth=8)"),
    # (the learned gain alone: the cascade's fixed inverse divides out resonances that have not built up yet at a
    # note's start, which left the low attacks 3-5 dB too strong; README "The attack")
    # (KETJU_BODYMODAL F: F of the body's resonances measured from pajupilli's click undone first, modal.py; then the
    # learned gain, README "The resonances measured from the click, undone")
    'body': ('kaikukoppa', "import learned, modal; f = float(os.environ.get('KETJU_BODYMODAL', '0.5')); "
                           "x = modal.undo(x, INST, f, guided=False) if f > 0 else x; "
                           "y = learned.apply(x, INST, cascade=os.environ.get('KETJU_BODYCASCADE', '0') == '1')"),
    'vib': ('mankeli', "import mankeli, numpy; mankeli.INST = INST; y, v = mankeli.split(x); "
                       "numpy.savez(OUT + '.npz', cents=v['cents'], notes=numpy.array(v['notes']))"),
    # (the pitch read from a WPE-dereverberated copy of the chain's input, ANALYSIS; the warp on the chain's signal)
    'viba': ('mankeli', "import mankeli, numpy; mankeli.INST = INST; fs2, a = wavfile.read(ANALYSIS); "
                        "y, v = mankeli.split(x, analysis=a.astype(numpy.float64)); "
                        "numpy.savez(OUT + '.npz', cents=v['cents'], notes=numpy.array(v['notes']))"),
    'wpe': ('kaiuton', "import methods; y = methods.wpe(x, **WPE)"),
    # (the notes known, as nuotintaja knows them by then: each note's bounds and written pitch)
    'vibk': ('mankeli', "import mankeli, numpy, corpus; mankeli.INST = INST; "
                        "ns = corpus.notes(INST, PIECE); y, v = mankeli.split(x, notes=[(a, a + d) for a, d, k, _ in ns], keys=[k for _, _, k, _ in ns]); "
                        "numpy.savez(OUT + '.npz', cents=v['cents'], notes=numpy.array(v['notes']))"),
}


REUSE = os.environ.get('REUSE', '1') == '1'   # (a stage's output kept from an earlier run, if newer than its input)


def stage(name, src, dst, inst, piece='', analysis='', wpe=None):
    """One stage in its own process, in its own subproject's directory (each has its own corpus, learned, ...)."""
    d, code = RUNNERS[name]
    if os.path.exists(dst) and os.path.getmtime(dst) > os.path.getmtime(src) and REUSE: return load(dst)
    prog = ("import os, sys, numpy as np\nfrom scipy.io import wavfile\nINST = %r; OUT = %r; PIECE = %r; ANALYSIS = %r; WPE = %r\n"
            "fs, x = wavfile.read(%r); x = x.astype(np.float64)\n%s\n"
            "wavfile.write(OUT, 48000, y.astype(np.float32))\n") % (inst, dst, piece, analysis, wpe or {}, src, code)
    r = subprocess.run([sys.executable, '-c', prog], cwd=NU + '/' + d, capture_output=True, text=True,
                       env={**os.environ, 'OMP_NUM_THREADS': '1'})
    if r.returncode: raise RuntimeError(name + ': ' + r.stderr[-2000:])
    return load(dst)


BODY_KNOBS = (('m', 'KETJU_BODYMODAL'), ('c', 'KETJU_BODYCASCADE'))   # (every knob the body runner reads)
DEFAULTS = {'KETJU_BODYMODAL': '0.5'}                                 # (as the body runner defaults them)


def body_tag(env):
    """The body stage's configuration as a file-name tag: '_body', then each knob set (not '' or '0')."""
    return '_body' + ''.join('_%s%s' % (k, env.get(e, DEFAULTS.get(e, '0'))) for k, e in BODY_KNOBS
                             if env.get(e, DEFAULTS.get(e, '0')) not in ('', '0'))


def one(job):
    inst, piece, room_name = job
    sys.path.insert(0, NU + '/mankeli')   # (mankeli's judge, with its own corpus and mankeli)
    bench = _load_module('mankeli_bench', NU + '/mankeli/bench.py')
    p = '%s/%s_%s_%s_' % (OUT, inst, piece, room_name)
    X = {m: load(p + m + '.wav') for m in MODES}
    d = HERE + '/work/out'; os.makedirs(d, exist_ok=True)
    q = '%s/%s_%s_%s_' % (d, inst, piece, room_name)
    # (the body stage's configuration in the names of its outputs and of everything after it, the default's too
    # ('_body'): a reused file is never one made under another configuration. Before 2026-12-13 the default's names
    # were bare, and the cascade's outputs of 12-12 were judged as the learned gain alone's for a day.)
    bt = body_tag(os.environ)
    # the chain
    y1 = stage('room', p + 'in.wav', q + 'y1.wav', inst)
    y2 = stage('body', q + 'y1.wav', q + 'y2%s.wav' % bt, inst)
    y3 = stage('vib', q + 'y2%s.wav' % bt, q + 'y3%s.wav' % bt, inst)
    # each stage alone, fed its own truth input
    a2 = stage('body', p + 'T1.wav', q + 'a2%s.wav' % bt, inst)
    a3 = stage('vib', p + 'T2.wav', q + 'a3.wav', inst)
    yk = stage('vibk', q + 'y2%s.wav' % bt, q + 'y3k%s.wav' % bt, inst, piece)     # (the chain's vibrato stage with the notes)
    z = bench.zdist
    r = {}
    for nm, truth, inp, out in [('room', 'T1', X['in'], y1), ('body', 'T2', y1, y2), ('vib', 'T3', y2, y3),
                                ('body_alone', 'T2', X['T1'], a2), ('vib_alone', 'T3', X['T2'], a3),
                                ('chain', 'T3', X['in'], y3), ('vibk', 'T3', y2, yk), ('chaink', 'T3', X['in'], yk)]:
        z0 = z(X[truth], inp)
        r[nm] = z(X[truth], out) / z0 if z0 > 0 else np.nan
    # mankeli's pitch reading in the chain and alone: the pitch vibrato left, the curve's error
    for tag, out in (('chain', 'y3' + bt), ('alone', 'a3'), ('chaink', 'y3k' + bt)):
        f = np.load(q + out + '.wav.npz')
        v = dict(cents=f['cents'], notes=[tuple(n) for n in f['notes']])
        j = bench.judge(X['T2'], X['T3'], load(q + out + '.wav'), v, load(q + out + '.wav'))
        r['left_' + tag], r['verr_' + tag] = j['left'], j['verr']
    return inst, piece, room_name, r


if __name__ == '__main__':
    os.makedirs(OUT, exist_ok=True)
    if sys.argv[1] == 'render':
        jobs = [(i, p, rm, m) for i in INSTS for p in PIECES for rm in ROOMS for m in MODES]
        progress.pmap(render, jobs, label='ketju-render')
    else:
        jobs = [(i, p, rm) for i in INSTS for p in PIECES for rm in ROOMS]
        res = progress.pmap(one, jobs, label='ketju-' + sys.argv[1],
                           partial=lambda d: 'chain %.4f' % np.mean([r['chain'] for *_, r in d.values()]))
        keys = ['room', 'body', 'vib', 'chain', 'body_alone', 'vib_alone', 'vibk', 'chaink', 'left_chain', 'left_alone', 'left_chaink', 'verr_chain', 'verr_alone', 'verr_chaink']
        rows = []
        for inst, piece, rm, r in res:
            rows.append(r)
            print('  %-10s %-6s %-6s ' % (inst, piece, rm) + '  '.join('%s %.3f' % (k, r[k]) for k in keys), flush=True)
        print('mean       ' + '  '.join('%s %.3f' % (k, np.nanmean([r[k] for r in rows])) for k in keys))
        for inst in INSTS:
            rr = [r for i, _, _, r in res if i == inst]
            print('  %-10s ' % inst + '  '.join('%s %.3f' % (k, np.nanmean([r[k] for r in rr])) for k in keys))
        json.dump([[i, p, rm, r] for i, p, rm, r in res], open(HERE + '/work/results.json', 'w'), indent=1)
