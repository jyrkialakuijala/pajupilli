"""Proposal 73: a second stage over the learned gain. Its features: the first stage's (learned.py) and the first
stage's gain around the cell (smoothed 30/80/200 ms, the bands above and below, its slopes). For a pair it is
trained on, the first-stage gain comes from the fold's model that never saw the pair (tune pairs from the check
model, check pairs from the tune model), so the second stage learns from gains as wrong as they will be.

  python3 learned2.py train SET        trains on SET (tune, check or all), saves work/learned2_SET.pkl
  (as a method: methods.learned2, model=path, first=path of the first stage to use)
"""
import os, sys, pickle
import numpy as np
from scipy.ndimage import uniform_filter1d
from scipy.signal import istft
import score, learned

HERE = os.path.dirname(os.path.abspath(__file__))
BASE = ['smallhall', 'hall', 'concert', 'church']   # (the rooms the first stage's folds were trained on)
FIRST = {'tune': HERE + '/work/learned_early_check.pkl', 'check': HERE + '/work/learned_early_tune.pkl'}


def stage1(Fe, model):
    if model not in learned._M: learned._M[model] = pickle.load(open(model, 'rb'))
    nb, T, k = Fe.shape
    return learned._M[model]['model'].predict(Fe.reshape(-1, k)).reshape(nb, T)


def features2(x, first):
    Fe, names, rest = learned.features(x)
    G = stage1(Fe, first)
    add = [G]
    for w in (3, 8, 20):
        add.append(uniform_filter1d(G, w, axis=1))
    for d in (1, 2):
        add.append(np.concatenate([G[d:], np.repeat(G[-1:], d, 0)], 0))
        add.append(np.concatenate([np.repeat(G[:1], d, 0), G[:-d]], 0))
    for k in (2, 8):
        add.append(G - np.concatenate([np.repeat(G[:, :1], k, 1), G[:, :-k]], 1))
        add.append(np.concatenate([G[:, k:], np.repeat(G[:, -1:], k, 1)], 1) - G)
    return np.concatenate([Fe, np.stack(add, -1)], -1), rest


def _pair(a):
    (p, r, d, w), first = a
    x = score.load(w); Fe, _ = features2(x, first); y = learned.target(score.load(d), x)
    n = min(Fe.shape[1], y.shape[1]); Fe, y = Fe[:, :n], y[:, :n]
    m = Fe[..., 0] > -60
    return Fe[m].astype(np.float32), y[m].astype(np.float32), np.ones(m.sum()) / m.sum()


def train(sel, sub=2, iters=300):
    from sklearn.ensemble import HistGradientBoostingRegressor
    import bench, multiprocessing as mp
    jobs = []
    for s in (['tune', 'check'] if sel == 'all' else [sel]):
        jobs += [(q, FIRST[s]) for q in bench.pairs(s, BASE)]
    with mp.Pool(12) as pool: res = pool.map(_pair, jobs)
    X = np.concatenate([r[0][::sub] for r in res]); y = np.concatenate([r[1][::sub] for r in res]); wt = np.concatenate([r[2][::sub] for r in res])
    print('training on %d cells, %d features' % (len(y), X.shape[1]), flush=True)
    mdl = HistGradientBoostingRegressor(max_iter=iters, learning_rate=0.1, max_leaf_nodes=63, min_samples_leaf=200,
                                        l2_regularization=1.0, random_state=0)
    mdl.fit(X, y, sample_weight=wt)
    out = '%s/work/learned2_%s.pkl' % (HERE, sel)
    pickle.dump(dict(model=mdl), open(out, 'wb')); print('saved', out)


_M = {}


def apply(x, model, first, tsmooth=8, scale=1.0, floor_db=-30):
    if model not in _M: _M[model] = pickle.load(open(model, 'rb'))
    Fe, (f, X, idx, B) = features2(x, first)
    nb, T, k = Fe.shape
    G = _M[model]['model'].predict(Fe.reshape(-1, k)).reshape(nb, T)
    G = np.clip(G * scale, floor_db, 0)
    if tsmooth > 1: G = uniform_filter1d(G, tsmooth, axis=1)
    cb = np.log2(np.sqrt(score.EDGES[:-1] * score.EDGES[1:])); lf = np.log2(np.maximum(f, 20))
    Gbin = np.array([np.interp(lf, cb, G[:, t]) for t in range(T)]).T
    _, y = istft(X * (10 ** (Gbin / 20))[None], learned.FS, nperseg=learned.NFFT, noverlap=learned.NFFT - learned.HOP)
    y = y.T[:len(x)]
    return np.concatenate([y, np.zeros((len(x) - len(y), 2))]) if len(y) < len(x) else y


if __name__ == '__main__':
    if sys.argv[1] == 'train': train(sys.argv[2])
