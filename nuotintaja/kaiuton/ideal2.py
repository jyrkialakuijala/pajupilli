"""The ideal mask made coarse: the truth's gain per sixth-octave band (or per bin), smoothed over T s, as a power
ratio clipped at 1; how much of the ceiling a smooth gain keeps. Also the ideal gain on a held note's cells
only (the tails untouched) and on the tails only."""
import numpy as np, sys, multiprocessing as mp
from scipy.signal import stft, istft
import score, bench

def coarse(x, dry, T=0.1, band=True, which='all', nfft=2048, hop=256):
    f, _, X = stft(x.T, 48000, nperseg=nfft, noverlap=nfft - hop)
    _, _, Dd = stft(dry.T, 48000, nperseg=nfft, noverlap=nfft - hop)
    W = (np.abs(X) ** 2).sum(0); D = (np.abs(Dd) ** 2).sum(0)
    if band:
        idx = np.clip(np.searchsorted(score.EDGES, f) - 1, 0, score.NB - 1)
        Wb = np.array([W[idx == b].sum(0) for b in range(score.NB)]); Db = np.array([D[idx == b].sum(0) for b in range(score.NB)])
        okb = (np.bincount(idx, minlength=score.NB) > 0)
    else:
        Wb, Db, idx, okb = W, D, np.arange(len(f)), np.ones(len(f), bool)
    k = max(1, int(round(T * 48000 / hop)))
    sm = lambda M: np.apply_along_axis(lambda v: np.convolve(v, np.ones(k) / k, 'same'), 1, M)
    G = np.minimum(sm(Db) / (sm(Wb) + 1e-30), 1)
    if which != 'all':
        st = np.zeros_like(G, bool)
        L = 10 * np.log10(sm(Wb) + 1e-30)
        st[:, 30:] = np.abs(L[:, 30:] - L[:, :-30]) < 3            # steady over 0.3 s (the heard sound)
        G = np.where(st, G, 1) if which == 'held' else np.where(st, 1, G)
    Gb = G[idx] if band else G
    _, y = istft(X * np.sqrt(Gb)[None], 48000, nperseg=nfft, noverlap=nfft - hop)
    return y.T[:len(x)]

def job(a):
    (p, r, d, w), kw, zw = a
    x, dd = score.load(w), score.load(d)
    return score.truth(dd, x, coarse(x, dd, **kw), zw)

if __name__ == '__main__':
    ps = bench.pairs(); z = bench.zwet(ps)
    for kw in [dict(T=0.01, band=False), dict(T=0.03), dict(T=0.1), dict(T=0.3), dict(T=1.0), dict(T=0.1, which='held'), dict(T=0.1, which='moving')]:
        with mp.Pool(28) as pool: out = pool.map(job, [(q, kw, z['%s_%s' % q[:2]]) for q in ps])
        print('%-40s ' % kw + ' '.join('%s %.3f' % (k, np.mean([o[k] for o in out])) for k in out[0]), flush=True)
