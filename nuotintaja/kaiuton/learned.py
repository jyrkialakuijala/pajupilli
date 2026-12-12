"""Proposals 66-69: a gain per sixth-octave band and 10 ms learned from the test set's exact pairs. Each cell of the
heard spectrogram is described by what is around it (its level against the band's recent and coming top, its
slopes over 10 ms .. 1 s backward and forward, the neighbouring bands' slopes, the stereo coherence, the room's
decay read from the recording), and gradient-boosted trees learn the truth's gain there, clip(truth / heard, -30,
0 dB). Trained on the tuning pieces, judged on the others (the check pieces, never seen).

  python3 learned.py train [TRUTH [HELDW [SET]]]   fits on the tuning set (or SET: check, all) (the truth's held cells weighing 1 + HELDW),
                                            saves work/learned_TRUTH_tune[_heldHELDW].pkl
  (as a method: methods.learned, model=path)
"""
import os, sys, pickle
import numpy as np
from scipy.signal import stft, istft
from scipy.ndimage import maximum_filter1d, uniform_filter1d
import score, room

HERE = os.path.dirname(os.path.abspath(__file__))
FS, HOP, NFFT = 48000, 480, 2048
LAGS = [1, 2, 4, 8, 16, 32, 64, 128]


def band_stft(x):
    f, _, X = stft(x.T, FS, nperseg=NFFT, noverlap=NFFT - HOP)        # C, F, T
    idx = np.clip(np.searchsorted(score.EDGES, f) - 1, 0, score.NB - 1)
    P = np.abs(X) ** 2
    B = np.zeros((2, score.NB, X.shape[2])); C = np.zeros((score.NB, X.shape[2]), complex)
    K = np.zeros((score.NB, X.shape[2]))                               # (peakiness: the top bin over the mean)
    cross = X[0] * np.conj(X[1]); Pm = P.sum(0)
    for b in range(score.NB):
        m = idx == b
        if not m.any():
            k = int(np.argmin(np.abs(f - np.sqrt(score.EDGES[b] * score.EDGES[b + 1])))); m = np.zeros(len(f), bool); m[k] = True
        B[:, b] = P[:, m].sum(1); C[b] = cross[m].sum(0)
        K[b] = 10 * np.log10(Pm[m].max(0) / (Pm[m].mean(0) + 1e-30) + 1e-30)
    band_stft.peaky = K
    return f, X, idx, B, C


def features(x):
    f, X, idx, B, C = band_stft(x)
    W = B.sum(0) + 1e-20
    L = 10 * np.log10(W)
    nb, T = L.shape
    F = []
    names = []
    def add(v, nm): F.append(v); names.append(nm)
    add(L - L.max(), 'level')
    add(L - L.max(1, keepdims=True), 'level_band')
    add(L - 10 * np.log10(W.sum(0, keepdims=True)), 'level_frame')
    for k in LAGS:
        back = np.concatenate([np.repeat(L[:, :1], k, 1), L[:, :-k]], 1)
        fwd = np.concatenate([L[:, k:], np.repeat(L[:, -1:], k, 1)], 1)
        add(L - back, 'back%d' % k); add(fwd - L, 'fwd%d' % k)
    for w in (10, 30, 100):
        add(L - maximum_filter1d(L, w, axis=1, origin=(w - 1) // 2), 'top_past%d' % w)     # against the past top
        add(L - maximum_filter1d(L, w, axis=1, origin=-((w - 1) // 2)), 'top_next%d' % w)  # against the coming top
        add(L - uniform_filter1d(L, w, axis=1), 'mean%d' % w)
    for d in (1, 3, 6):
        up = np.concatenate([L[d:], np.repeat(L[-1:], d, 0)], 0); dn = np.concatenate([np.repeat(L[:1], d, 0), L[:-d]], 0)
        add(L - up, 'up%d' % d); add(L - dn, 'dn%d' % d)
        sl = L - np.concatenate([np.repeat(L[:, :1], 8, 1), L[:, :-8]], 1)
        add(np.concatenate([sl[d:], np.repeat(sl[-1:], d, 0)], 0), 'upslope%d' % d)
        add(np.concatenate([np.repeat(sl[:1], d, 0), sl[:-d]], 0), 'dnslope%d' % d)
    for w in (5, 20):
        s11 = uniform_filter1d(B[0], w, axis=1); s22 = uniform_filter1d(B[1], w, axis=1)
        s12 = uniform_filter1d(C.real, w, axis=1) + 1j * uniform_filter1d(C.imag, w, axis=1)
        add(np.abs(s12) / np.sqrt(s11 * s22 + 1e-30), 'coh%d' % w)
    add(10 * np.log10((B[0] + 1e-20) / (B[1] + 1e-20)), 'lr')
    add(band_stft.peaky, 'peaky')
    add(uniform_filter1d(band_stft.peaky, 10, axis=1), 'peaky10')
    cb = np.sqrt(score.EDGES[:-1] * score.EDGES[1:])
    add(np.repeat(np.log2(cb)[:, None], T, 1), 'freq')
    cf, rate = room.fastest_falls(x)
    rb = np.interp(np.log(cb), np.log(cf), rate)
    add(np.repeat(rb[:, None], T, 1), 'rate')
    # the slopes in room-rate units: falls at the room's rate read 1
    for k in (8, 32):
        back = np.concatenate([np.repeat(L[:, :1], k, 1), L[:, :-k]], 1)
        add((back - L) / (rb[:, None] * k * 0.01), 'roomfall%d' % k)
    return np.stack(F, -1), names, (f, X, idx, B)


def target(dry, wet):
    D = score.bands(dry) + 1e-20; W = score.bands(wet) + 1e-20
    n = min(D.shape[1], W.shape[1])
    return np.clip(10 * np.log10(D[:, :n] / W[:, :n]), -30, 0)


def _pair(a):
    (p, r, d, w), heldw = a
    x = score.load(w); Fe, names, _ = features(x); y = target(score.load(d), x)
    n = min(Fe.shape[1], y.shape[1]); Fe, y = Fe[:, :n], y[:, :n]
    m = Fe[..., 0] > -60                                               # (cells within 60 dB of the top)
    D = score.bands(score.load(d))[:, :n]; loud, held, att, rm = score.cells(D, score.bands(x)[:, :n])
    wt = 1 + heldw * held                                              # (the held notes' cells weigh more)
    return Fe[m].astype(np.float32), y[m].astype(np.float32), wt[m] / wt[m].sum(), names


def train(truth='early', sel='tune', out=None, heldw=0.0, iters=300, sub=int(os.environ.get('SUB', '2'))):
    from sklearn.ensemble import HistGradientBoostingRegressor
    import bench, multiprocessing as mp
    os.environ['TRUTH'] = truth
    bench.TRUTH = truth
    with mp.Pool(16) as pool:
        res = pool.map(_pair, [(q, heldw) for q in bench.pairs(sel)])
    X = np.concatenate([r[0][::sub] for r in res]); y = np.concatenate([r[1][::sub] for r in res])
    wt = np.concatenate([r[2][::sub] for r in res])                       # (sub: every sub-th cell)
    names = res[0][3]
    print('training on %d cells, %d features' % (len(y), X.shape[1]), flush=True)
    mdl = HistGradientBoostingRegressor(max_iter=iters, learning_rate=0.1, max_leaf_nodes=63, min_samples_leaf=200,
                                        l2_regularization=1.0, random_state=0)
    mdl.fit(X, y, sample_weight=wt)
    out = out or '%s/work/learned_%s_%s%s%s.pkl' % (HERE, truth, sel, '_held%g' % heldw if heldw else '', os.environ.get('TAG', ''))
    pickle.dump(dict(model=mdl, names=names), open(out, 'wb'))
    print('saved', out)
    return out


_M = {}


def apply(x, model=None, scale=1.0, tsmooth=0, floor_db=-30, held_scale=None, held_secs=0.3, held_within=4.0):
    """scale: the learned gain (dB) times this; held_scale: in the cells where the recording itself is steady
    (score.steady: within held_within dB for held_secs, its level smoothed over 50 ms), times this instead (the
    held notes' guard, proposals 18, 25)."""
    model = model or '%s/work/learned_early_tune.pkl' % HERE
    if model not in _M: _M[model] = pickle.load(open(model, 'rb'))
    m = _M[model]
    Fe, names, (f, X, idx, B) = features(x)
    nb, T, k = Fe.shape
    G = m['model'].predict(Fe.reshape(-1, k)).reshape(nb, T)
    if held_scale is not None:
        st = score.steady(B.sum(0), secs=held_secs, within=held_within)
        G = np.where(st, G * held_scale, G * scale)
    else:
        G = G * scale
    G = np.clip(G, floor_db, 0)
    if tsmooth > 1: G = uniform_filter1d(G, tsmooth, axis=1)
    # (to the bins: each bin its band's gain, interpolated across band centres in log frequency)
    cb = np.log2(np.sqrt(score.EDGES[:-1] * score.EDGES[1:]))
    lf = np.log2(np.maximum(f, 20))
    Gbin = np.array([np.interp(lf, cb, G[:, t]) for t in range(T)]).T
    _, y = istft(X * (10 ** (Gbin / 20))[None], FS, nperseg=NFFT, noverlap=NFFT - HOP)
    y = y.T[:len(x)]
    return np.concatenate([y, np.zeros((len(x) - len(y), 2))]) if len(y) < len(x) else y


if __name__ == '__main__':
    if sys.argv[1] == 'train':
        train(sys.argv[2] if len(sys.argv) > 2 else 'early', heldw=float(sys.argv[3]) if len(sys.argv) > 3 else 0.0,
              sel=sys.argv[4] if len(sys.argv) > 4 else 'tune')
