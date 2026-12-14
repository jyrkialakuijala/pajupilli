"""A gain per twelfth of an octave and 10 ms learned from the pairs, the instrument known (nuotintaja names it). The
ideal such gain takes the judged pieces to zr 0.04 .. 0.37 (README), the boards too; a fixed filter cannot follow
a board whose response depends on the key. Features of each cell of the body sound: its level (against the top,
its band's top, the frame), its spectral neighbours' levels (1, 2, 4, 7, 12, 19, 24 bands up and down: the
partials around it, the octave), its slopes 10 .. 640 ms back and forward, its band's frequency, the instrument.
Target: the strings' level over the body's there (both at one loudness), clipped to +-30 dB. Gradient-boosted
trees, one model for all instruments.

  python3 learned.py train          fits on every instrument's learning pieces: work/learned.pkl
  (bench: method 'learned', knobs model=, tsmooth=)
"""
import os, sys, pickle
import numpy as np
from scipy.signal import stft, istft
from scipy.ndimage import maximum_filter1d, uniform_filter1d
import corpus, judge
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'progress')); import progress   # (progress as it goes)

HERE = os.path.dirname(os.path.abspath(__file__))
FS, NFFT, HOP = 48000, 2048, 480
PER_OCT = 12
EDGES = 40 * 2 ** (np.arange(10 * PER_OCT + 1) / PER_OCT)
NB = len(EDGES) - 1
INSTS = list(corpus.INST)
CASCADE = os.environ.get('CASCADE', '0') == '1'
CLOCK = os.environ.get('CLOCK', '0') == '1'      # (train with the onset clocks: work/learned_clock.pkl)


def _since(ev, cap=64):
    """Frames since the last True along the last axis (capped)."""
    out = np.full(ev.shape, float(cap)); last = np.full(ev.shape[:-1], -10 ** 6)
    for t in range(ev.shape[-1]):
        last = np.where(ev[..., t], t, last); out[..., t] = np.minimum(t - last, cap)
    return out


def clocks(L):
    """The body's resonances ring up after a note's start and ring on after the strings fall: per cell, frames since
    the last broadband onset, since the band's own last rise, until the next onset, and since the band's last fall."""
    nb, T = L.shape
    E = 10 * np.log10(np.sum(10 ** (L / 10), 0) + 1e-20)
    fl = np.diff(E, prepend=E[0]); on = (fl > 3) & (fl == maximum_filter1d(fl, 9))
    d = np.diff(L, axis=1, prepend=L[:, :1]); bon = (d > 6) & (d == maximum_filter1d(d, 9, axis=1)); boff = d < -6
    s_on = np.repeat(_since(on)[None], nb, 0); n_on = np.repeat(_since(on[::-1])[::-1][None], nb, 0)
    return [s_on, _since(bon), n_on, _since(boff)]   # (train on the fixed inverse's output: work/learned_cascade.pkl)


def bandpow(x):
    f, _, X = stft(x.T, FS, nperseg=NFFT, noverlap=NFFT - HOP)
    P = (np.abs(X) ** 2).sum(0)
    idx = np.clip(np.searchsorted(EDGES, f) - 1, 0, NB - 1)
    B = np.zeros((NB, P.shape[1]))
    np.add.at(B, idx, P)
    ok = np.bincount(idx, minlength=NB) > 0
    if not ok.all():     # (bands narrower than a bin: their neighbours' level)
        cb = np.arange(NB)
        for t in range(B.shape[1]): B[~ok, t] = np.interp(cb[~ok], cb[ok], B[ok, t])
    return f, X, idx, B


def features(x, inst, clock=False):
    f, X, idx, B = bandpow(x)
    L = 10 * np.log10(B + 1e-20)
    nb, T = L.shape
    F = []
    F.append(L - L.max()); F.append(L - L.max(1, keepdims=True)); F.append(L - 10 * np.log10(B.sum(0, keepdims=True) + 1e-20))
    for d in (1, 2, 4, 7, 12, 19, 24):
        up = np.concatenate([L[d:], np.full((d, T), L.min())], 0); dn = np.concatenate([np.full((d, T), L.min()), L[:-d]], 0)
        F.append(up - L); F.append(dn - L)
    for k in (1, 2, 4, 8, 16, 32, 64):
        back = np.concatenate([np.repeat(L[:, :1], k, 1), L[:, :-k]], 1); fwd = np.concatenate([L[:, k:], np.repeat(L[:, -1:], k, 1)], 1)
        F.append(L - back); F.append(fwd - L)
    for w in (10, 50):
        F.append(L - maximum_filter1d(L, w, axis=1)); F.append(L - uniform_filter1d(L, w, axis=1))
    cb = np.log2(np.sqrt(EDGES[:-1] * EDGES[1:]))
    F.append(np.repeat(cb[:, None], T, 1))
    if clock: F.extend(clocks(L))
    F.append(np.full((nb, T), float(INSTS.index(inst))))
    return np.stack(F, -1).astype(np.float32), (f, X, idx)


def target(body, strings):
    _, _, _, Bb = bandpow(body)
    _, _, _, Bs = bandpow(strings * np.sqrt((body ** 2).mean() / max((strings ** 2).mean(), 1e-20)))   # (at the body's loudness)
    return np.clip(10 * np.log10((Bs + 1e-20) / (Bb + 1e-20)), -30, 30)


def first_stage(inst):
    """The fixed inverse (methods.auto) fitted on the instrument's learning pieces, for the cascade."""
    import bench, methods
    learn = [p for p, s in corpus.pieces(inst).items() if s == 'learn' and bench.have(inst, p)]
    return methods.fit_auto([bench.pair(inst, p) for p in learn])


def _pair(a):
    inst, p = a
    import bench, methods
    b, s = bench.pair(inst, p)
    if CASCADE: b = methods.apply_auto(first_stage(inst), b)   # (the gain learned on what the fixed inverse leaves)
    Fe, _ = features(b, inst, CLOCK); y = target(b, s)
    n = min(Fe.shape[1], y.shape[1]); Fe, y = Fe[:, :n], y[:, :n]
    m = Fe[..., 0] > -60
    return Fe[m], y[m].astype(np.float32), np.full(m.sum(), 1.0 / m.sum())


def train(out=None, sub=int(os.environ.get('SUB', '2')), iters=400):
    from sklearn.ensemble import HistGradientBoostingRegressor
    import bench
    jobs = [(i, p) for i in INSTS for p, s in corpus.pieces(i).items() if s == 'learn' and bench.have(i, p)]
    res = progress.pmap(_pair, jobs, label='kaikukoppa-learned-features')
    X = np.concatenate([r[0][::sub] for r in res]); y = np.concatenate([r[1][::sub] for r in res]); w = np.concatenate([r[2][::sub] for r in res])
    print('training on %d cells, %d features, %d pieces' % (len(y), X.shape[1], len(jobs)), flush=True)
    mdl = HistGradientBoostingRegressor(max_iter=iters, learning_rate=0.1, max_leaf_nodes=63, min_samples_leaf=200,
                                        l2_regularization=1.0, categorical_features=[X.shape[1] - 1], random_state=0)
    mdl.fit(X, y, sample_weight=w)
    out = out or HERE + ('/work/learned_cascade.pkl' if CASCADE else '/work/learned_clock.pkl' if CLOCK else '/work/learned.pkl')
    pickle.dump(dict(model=mdl, clock=CLOCK), open(out, 'wb')); print('saved', out)


_M = {}


def apply(x, inst, model=None, tsmooth=1, scale=1.0, cascade=False):
    if cascade:   # (the fixed inverse first, then its gain: model work/learned_cascade.pkl)
        import methods
        x = methods.apply_auto(first_stage(inst), x)
        model = model or HERE + '/work/learned_cascade.pkl'
    model = model or HERE + '/work/learned.pkl'
    if model not in _M: _M[model] = pickle.load(open(model, 'rb'))
    Fe, (f, X, idx) = features(x, inst, _M[model].get('clock', False))
    nb, T, k = Fe.shape
    G = _M[model]['model'].predict(Fe.reshape(-1, k)).reshape(nb, T) * scale
    if tsmooth > 1: G = uniform_filter1d(G, tsmooth, axis=1)
    cb = np.log2(np.sqrt(EDGES[:-1] * EDGES[1:])); lf = np.log2(np.maximum(f, 20))
    Gbin = np.array([np.interp(lf, cb, G[:, t]) for t in range(T)]).T
    _, y = istft(X * (10 ** (Gbin / 20))[None], FS, nperseg=NFFT, noverlap=NFFT - HOP)
    y = y.T[:len(x)]
    return np.concatenate([y, np.zeros((len(x) - len(y), 2))]) if len(y) < len(x) else y


if __name__ == '__main__':
    if sys.argv[1] == 'train': train()
