"""Where mankeli's vibrato reading breaks in the chain: its curve's error (verr) read from each signal."""
import sys, os, numpy as np, multiprocessing as mp
sys.path.insert(0, '../mankeli')
os.chdir('../mankeli')
import mankeli as M, bench
import importlib.util
spec = importlib.util.spec_from_file_location('chain', '../ketju/chain.py'); ch = importlib.util.module_from_spec(spec); spec.loader.exec_module(ch)


def one(job):
    inst, piece, room = job
    p = '%s/%s_%s_%s_' % (ch.OUT, inst, piece, room); q = '%s/work/out/%s_%s_%s_' % (ch.HERE, inst, piece, room)
    T2, T3 = ch.load(p + 'T2.wav'), ch.load(p + 'T3.wav')
    out = {}
    for nm, path in [('in', p + 'in.wav'), ('T1', p + 'T1.wav'), ('y1', q + 'y1.wav'), ('y2', q + 'y2.wav'), ('T2', p + 'T2.wav')]:
        M.INST = inst
        x = ch.load(path)
        s, v = M.split(x)
        j = bench.judge(T2, T3, s, v, s)
        out[nm] = j['verr']
    return inst, piece, room, out


if __name__ == '__main__':
    jobs = [(i, p, 'hall') for i in ['violin', 'viola', 'cello'] for p in ['lineB', 'lineC', 'fastB']]
    with mp.Pool(9) as pool: res = pool.map(one, jobs)
    for i, p, r, o in res: print('  %-7s %-6s ' % (i, p) + '  '.join('%s %.2f' % kv for kv in o.items()))
    print('mean     ' + '  '.join('%s %.2f' % (k, np.nanmean([o[k] for *_, o in res])) for k in res[0][3]))
