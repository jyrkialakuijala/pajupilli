"""kaikukoppa's bench: a method fitted per instrument on its learning pieces, judged on its other pieces.

  python3 bench.py NAME METHOD [knob=value ...] [--inst a,b] [--save]

Prints each instrument's judged pieces and the means; appends to work/bench.tsv.
"""
import os, sys, ast, json, time, multiprocessing as mp
import numpy as np
from scipy.io import wavfile
import judge, methods, corpus
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'progress')); import progress   # (progress as it goes)

HERE = os.path.dirname(os.path.abspath(__file__))
C = corpus.OUT


def have(inst, piece):
    return all(os.path.exists('%s/%s_%s_%s.wav' % (C, inst, piece, k)) for k in ('body', 'strings'))


def pair(inst, piece):
    return judge.load('%s/%s_%s_body.wav' % (C, inst, piece)), judge.load('%s/%s_%s_strings.wav' % (C, inst, piece))


def one(job):
    name, meth, kw, inst, save = job
    ps = corpus.pieces(inst)
    learn = [p for p, s in ps.items() if s == 'learn' and have(inst, p)]
    test = [p for p, s in ps.items() if s == 'judge' and have(inst, p)]
    if not learn or not test: return inst, []
    if meth == 'learned':   # (one model for all instruments, trained apart: learned.py; the instrument known)
        import learned
        out = []
        for p in test:
            b, s = pair(inst, p)
            y = learned.apply(b, inst, **kw)
            if save:
                os.makedirs('%s/work/out/%s' % (HERE, name), exist_ok=True)
                wavfile.write('%s/work/out/%s/%s_%s.wav' % (HERE, name, inst, p), 48000, (y / max(1, np.abs(y).max())).astype(np.float32))
            out.append((p, judge.read(s, b, y)))
        return inst, out
    if meth == 'keyeq':   # (the notes known: the scores', standing for nuotintaja's)
        import keyeq
        model = keyeq.fit([pair(inst, p) for p in learn], [corpus.notes(inst, p) for p in learn])
    else:
        model = methods.FIT[meth]([pair(inst, p) for p in learn], **kw) if meth in methods.FIT else None
    out = []
    for p in test:
        b, s = pair(inst, p)
        y = keyeq.apply(model, b, corpus.notes(inst, p)) if meth == 'keyeq' else methods.APPLY[meth](model, b)
        if save:
            os.makedirs('%s/work/out/%s' % (HERE, name), exist_ok=True)
            wavfile.write('%s/work/out/%s/%s_%s.wav' % (HERE, name, inst, p), 48000, (y / max(1, np.abs(y).max())).astype(np.float32))
        out.append((p, judge.read(s, b, y)))
    return inst, out


def run(name, meth, kw, insts=None, save=False):
    insts = insts or list(corpus.INST)
    res = progress.pmap(one, [(name, meth, kw, i, save) for i in insts], label='kaikukoppa-' + name,
                       partial=lambda d: 'zr %.4f' % np.mean([r['zr'] for _, out in d.values() for _, r in out] or [np.nan]))
    keys = ['zr', 'colour', 'lsd', 'ring']
    rows = []
    for inst, out in res:
        for p, r in out:
            rows.append(r)
            print('  %-12s %-8s ' % (inst, p) + '  '.join('%s %.3f' % (k, r[k]) for k in keys), flush=True)
    per = {inst: np.mean([r['zr'] for _, r in out]) for inst, out in res if out}
    m = {k: float(np.mean([r[k] for r in rows])) for k in keys}
    line = '%-18s zr %.4f  colour %.2f  lsd %.2f  ring %+.2f   %s  %s' % (name, m['zr'], m['colour'], m['lsd'], m['ring'],
                                                                     ' '.join('%s:%.3f' % kv for kv in per.items()), json.dumps(kw))
    print(line, flush=True)
    with open(HERE + '/work/bench.tsv', 'a') as f: f.write(time.strftime('%m-%d %H:%M ') + line + '\n')
    return m


if __name__ == '__main__':
    a = sys.argv[1:]; kw = {}; insts = None; save = False; pos = []
    i = 0
    while i < len(a):
        if a[i] == '--inst': insts = a[i + 1].split(','); i += 2; continue
        if a[i] == '--save': save = True; i += 1; continue
        if '=' in a[i]:
            k, v = a[i].split('=', 1)
            try: kw[k] = ast.literal_eval(v)
            except Exception: kw[k] = v
        else: pos.append(a[i])
        i += 1
    run(pos[0], pos[1], kw, insts, save)
