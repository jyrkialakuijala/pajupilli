"""kaiuton's bench: a method with its knobs over the test set, judged against the truth (score.truth).

  python3 bench.py NAME METHOD [knob=value ...] [--set tune|check|all] [--rooms a,b] [--save]

Knob values are Python literals; rt=oracle gives each room its known RT60 (oracle.py's reading of the room part).
Prints each pair, then the means; appends one line to work/bench_TRUTH.tsv and each pair's truth and blind readings
to work/rows_TRUTH.jsonl. TRUTH=early (default: all but the late reverberation) or dry (the direct paths alone). --save keeps the outputs in work/out/NAME/.
"""
import os, sys, ast, json, time, multiprocessing as mp
import numpy as np
from scipy.io import wavfile
import score, methods, corpus, blind
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'progress')); import progress   # (progress as it goes)

HERE = os.path.dirname(os.path.abspath(__file__))
C = corpus.OUT
TRUTH = os.environ.get('TRUTH', 'early')   # early: the late reverberation's absence; dry: the direct paths alone
ZW = HERE + '/work/zwet_%s.json' % TRUTH
ROWS = HERE + '/work/rows_%s.jsonl' % TRUTH  # every pair's truth and blind readings, for guess.py


def pairs(sel='all', rooms=None):
    out = []
    for p, (_, _, _, s) in corpus.PIECES.items():
        if sel != 'all' and s != sel: continue
        for r in rooms or corpus.ROOMS:
            d, w = '%s/%s_%s_%s.wav' % (C, p, r, TRUTH), '%s/%s_%s_wet.wav' % (C, p, r)
            if os.path.exists(d) and os.path.exists(w): out.append((p, r, d, w))
    return out


def oracle_rt(room):
    import oracle
    return oracle.rt(room)


def one(job):
    name, meth, kw, (p, r, d, w), save, zw = job
    kw = dict(kw)
    if kw.get('rt') == 'oracle': kw['rt'] = oracle_rt(r)
    x = score.load(w)
    t0 = time.time()
    y = methods.METHODS[meth](x, **kw)
    dt = time.time() - t0
    if save:
        os.makedirs('%s/work/out/%s' % (HERE, name), exist_ok=True)
        wavfile.write('%s/work/out/%s/%s_%s.wav' % (HERE, name, p, r), 48000, (y * 0.999 / max(1, np.abs(y).max())).astype(np.float32))
    res = score.truth(score.load(d), x, y, zw)
    res['secs'] = dt
    res.update(blind.read(x, y))
    return p, r, res


def zwet(ps):
    z = json.load(open(ZW)) if os.path.exists(ZW) else {}
    miss = [q for q in ps if '%s_%s' % q[:2] not in z]
    if miss:
        for (p, r, *_), v in zip(miss, progress.pmap(_zw, miss, label='kaiuton-zwet')): z['%s_%s' % (p, r)] = v
        json.dump(z, open(ZW, 'w'), indent=0)
    return z


def _zw(q):
    d, w = score.mono(score.load(q[2])), score.mono(score.load(q[3]))
    return score.zdist(d, score.level_to(d, w))


def run(name, meth, kw, sel='all', rooms=None, save=False, quiet=False, procs=None):
    ps = pairs(sel, rooms)
    z = zwet(ps)
    jobs = [(name, meth, kw, q, save, z['%s_%s' % q[:2]]) for q in ps]
    res = progress.pmap(one, jobs, procs, label='kaiuton-' + name,
                       partial=lambda d: 'zr %.4f' % np.mean([v['zr'] for _, _, v in d.values()]))
    keys = ['zr', 'tail', 'sus', 'susrms', 'susA', 'lsd', 'z']
    if not quiet:
        for p, r, v in sorted(res):
            print('  %-11s %-9s ' % (p, r) + '  '.join('%s %.3f' % (k, v[k]) for k in keys), flush=True)
    m = {k: float(np.mean([v[k] for *_, v in res])) for k in keys + ['secs']}
    byroom = {r: float(np.mean([v['zr'] for p, rr, v in res if rr == r])) for r in sorted({r for _, r, _ in res})}
    line = '%-22s %-8s zr %.4f  tail %+6.2f  sus %+5.2f  susrms %.2f  susA %+5.2f  lsd %.2f   rooms %s  %s' % (
        name, sel, m['zr'], m['tail'], m['sus'], m['susrms'], m['susA'], m['lsd'], ' '.join('%s:%.3f' % kv for kv in byroom.items()), json.dumps(kw))
    print(line, flush=True)
    with open(HERE + '/work/bench_%s.tsv' % TRUTH, 'a') as f: f.write(time.strftime('%m-%d %H:%M ') + line + '\n')
    with open(ROWS, 'a') as f:
        for p, r, v in res: f.write(json.dumps(dict(name=name, method=meth, kw=str(kw), piece=p, room=r, **v)) + '\n')
    return m, res


if __name__ == '__main__':
    a = sys.argv[1:]
    sel = 'all'; rooms = None; save = False; kw = {}
    pos = []
    i = 0
    while i < len(a):
        if a[i] == '--set': sel = a[i + 1]; i += 2; continue
        if a[i] == '--rooms': rooms = a[i + 1].split(','); i += 2; continue
        if a[i] == '--save': save = True; i += 1; continue
        if '=' in a[i]:
            k, v = a[i].split('=', 1)
            try: kw[k] = ast.literal_eval(v)
            except Exception: kw[k] = v
        else: pos.append(a[i])
        i += 1
    run(pos[0], pos[1], kw, sel, rooms, save)
