"""mankeli's vibrato read from a WPE copy of the chain's input (the analysis path), warped on the chain's signal."""
import sys, os, numpy as np, multiprocessing as mp, importlib.util
spec = importlib.util.spec_from_file_location('chain', os.path.dirname(os.path.abspath(__file__)) + '/chain.py'); ch = importlib.util.module_from_spec(spec); spec.loader.exec_module(ch)
WPES = {'w1': dict(taps=20, delay=3, nfft=1024, hop=256), 'w2': dict(taps=30, delay=2, nfft=2048, hop=512)}


def one(job):
    inst, piece, room = job
    sys.path.insert(0, ch.NU + '/mankeli')
    bench = ch._load_module('mankeli_bench', ch.NU + '/mankeli/bench.py')
    p = '%s/%s_%s_%s_' % (ch.OUT, inst, piece, room); q = '%s/work/out/%s_%s_%s_' % (ch.HERE, inst, piece, room)
    T2, T3, IN = ch.load(p + 'T2.wav'), ch.load(p + 'T3.wav'), ch.load(p + 'in.wav')
    r = {}
    for w, kw in WPES.items():
        ch.stage('wpe', p + 'in.wav', q + w + '.wav', inst, wpe=kw)
        y = ch.stage('viba', q + 'y2.wav', q + 'y3' + w + '.wav', inst, analysis=q + w + '.wav')
        f = np.load(q + 'y3' + w + '.wav.npz')
        v = dict(cents=f['cents'], notes=[tuple(n) for n in f['notes']])
        j = bench.judge(T2, T3, y, v, y)
        y2 = ch.load(q + 'y2.wav')
        r[w] = dict(verr=j['verr'], left=j['left'], vib=bench.zdist(T3, y) / bench.zdist(T3, y2), chain=bench.zdist(T3, y) / bench.zdist(T3, IN))
    return inst, piece, room, r


if __name__ == '__main__':
    jobs = [(i, p, rm) for i in ['violin', 'viola', 'cello'] for p in ['lineB', 'lineC', 'fastB'] for rm in ['hall']]
    with mp.Pool(9) as pool: res = pool.map(one, jobs)
    for i, p, rm, r in res: print('  %-7s %-6s ' % (i, p) + '   '.join('%s: verr %.2f left %.2f vib %.3f chain %.3f' % (w, *[x[k] for k in ('verr', 'left', 'vib', 'chain')]) for w, x in r.items()))
    for w in WPES: print('mean %s: ' % w + '  '.join('%s %.3f' % (k, np.nanmean([r[w][k] for *_, r in res])) for k in ('verr', 'left', 'vib', 'chain')))
