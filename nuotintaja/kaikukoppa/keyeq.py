"""The boards' inverse that knows the keys (README: next). A piano's, a harpsichord's, a dulcimer's, a harp's board
is driven by each key at its own place, so its gain at a frequency depends on which key sounds there. Learned:
for each key and each of its partials (up to 40, found as the strongest bin within 3 % of n f0, which follows
the strings' stretch), the strings' power over the body's, in the learning pieces' frames where that key sounds
alone; smoothed across keys (a key not played takes its neighbours'). Applied: each bin near a partial of a
sounding key (the notes known: nuotintaja's, here the scores') takes that partial's gain, the others the plain
eq's; a key sounds from its start to 0.6 s after its end.

  fit(pairs, notes) -> model;  apply(model, x, notes) -> y      notes: [(start s, dur s, key, vel)]
"""
import numpy as np
from scipy.signal import stft, istft
from scipy.ndimage import uniform_filter1d
import methods

FS, NFFT, HOP = 48000, 8192, 1024
NP = 40
TAIL = 0.6


def _active(notes, T):
    t = np.arange(T) * HOP / FS
    A = {}
    for s, d, k, v in notes:
        m = (t >= s) & (t < s + d + TAIL)
        A.setdefault(k, np.zeros(T, bool)); A[k] |= m
    return A


def _partial_bins(f, k, P):
    """The bins of key k's partials in the frame's power P (F,), each the strongest within 3 % of n f0."""
    f0 = 440 * 2 ** ((k - 69) / 12)
    out = []
    for n in range(1, NP + 1):
        fn = n * f0
        if fn > 16000: break
        lo, hi = np.searchsorted(f, fn * 0.97), np.searchsorted(f, fn * 1.03)
        if hi <= lo: continue
        out.append((n, lo + int(np.argmax(P[lo:hi]))))
    return out


def fit(pairs, notes_list):
    eq = methods.fit_eq([(b, s) for b, s in pairs])
    num = np.zeros((128, NP + 1)); den = np.zeros((128, NP + 1))
    for (b, s), notes in zip(pairs, notes_list):
        f, _, B = stft(b.T, FS, nperseg=NFFT, noverlap=NFFT - HOP); _, _, S = stft(s.T, FS, nperseg=NFFT, noverlap=NFFT - HOP)
        PB = (np.abs(B) ** 2).sum(0); PS = (np.abs(S) ** 2).sum(0)
        A = _active(notes, PB.shape[1])
        cnt = sum(a.astype(int) for a in A.values())
        for k, a in A.items():
            for t in np.flatnonzero(a & (cnt == 1)):
                for n, i in _partial_bins(f, k, PS[:, t]):
                    num[k, n] += PS[i, t]; den[k, n] += PB[i, t]
    G = np.full((128, NP + 1), np.nan)
    ok = den > 0
    G[ok] = 10 * np.log10(num[ok] / den[ok])
    # (across keys: each partial's gain filled in from the keys that have it, and smoothed over 5 keys)
    for n in range(1, NP + 1):
        col = G[:, n]; good = np.isfinite(col)
        if good.sum() == 0: continue
        col = np.interp(np.arange(128), np.flatnonzero(good), col[good])
        G[:, n] = uniform_filter1d(col, 5)
    G = np.nan_to_num(G, nan=20 * np.log10(eq['gmed']))
    # (on the plain eq's footing: its level, the median gain, taken out the same way)
    return dict(kind='keyeq', eq=eq, G=G, norm=1 / eq['gmed'] ** 2)


def apply(m, x, notes):
    f, _, X = stft(x.T, FS, nperseg=NFFT, noverlap=NFFT - HOP)
    T = X.shape[2]
    # the plain eq, at this resolution
    fe = np.fft.rfftfreq(m['eq']['nfft'], 1 / FS)
    g0 = np.interp(f, fe, m['eq']['g'])
    Gdb = np.repeat(20 * np.log10(g0)[:, None], T, 1)
    P = (np.abs(X) ** 2).sum(0)
    A = _active(notes, T)
    for k, a in A.items():
        for t in np.flatnonzero(a):
            for n, i in _partial_bins(f, k, P[:, t]):
                lo, hi = max(0, i - 2), i + 3                      # (the partial's main lobe)
                Gdb[lo:hi, t] = 10 * np.log10(10 ** (m['G'][k, n] / 10) * m['norm'])
    Y = X * (10 ** (Gdb / 20))[None]
    _, y = istft(Y, FS, nperseg=NFFT, noverlap=NFFT - HOP)
    y = y.T[:len(x)]
    return np.concatenate([y, np.zeros((len(x) - len(y), 2))]) if len(y) < len(x) else y
