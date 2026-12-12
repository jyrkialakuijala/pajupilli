"""kaikukoppa's ways of taking an instrument's body off. A body is a fixed linear system between what the strings
give it and what it radiates (the bowed top's weak nonlinear spring aside): each instrument's inverse is learned
from its pairs (corpus.py's learning pieces) and kept in work/model_METHOD_INST.npz.

  fit(method, inst, pairs, **knobs) -> model;  apply(method, model, x) -> y   (x, y: (n, 2) at 48 kHz)

eq      the long-term spectra's ratio, strings over body, per bin (smoothed over a twelfth of an octave),
        applied as a zero-phase gain: the body's peaks and dips, not its ringing
wiener  a complex filter per STFT bin over the frames around (taps from -back .. +ahead frames, i.e. the body's
        delay and its ring), least squares over the learning pairs with a ridge: it can undo the ringing too
"""
import numpy as np
from scipy.signal import stft, istft

FS = 48000


def _stft(x, nfft, hop):
    f, t, X = stft(x.T, FS, nperseg=nfft, noverlap=nfft - hop)
    return f, X                                                       # C, F, T


def _istft(X, nfft, hop, n):
    _, y = istft(X, FS, nperseg=nfft, noverlap=nfft - hop)
    y = y.T[:n]
    return np.concatenate([y, np.zeros((n - len(y), y.shape[1]))]) if len(y) < n else y


def fit_eq(pairs, nfft=8192, hop=2048, smooth=1 / 12):
    Sb = Ss = 0
    for body, strings in pairs:
        f, B = _stft(body, nfft, hop); _, S = _stft(strings, nfft, hop)
        Sb = Sb + (np.abs(B) ** 2).sum((0, 2)); Ss = Ss + (np.abs(S) ** 2).sum((0, 2))
    lf = np.log2(np.maximum(f, 10))
    cs_b = np.concatenate([[0], np.cumsum(Sb)]); cs_s = np.concatenate([[0], np.cumsum(Ss)])
    lo = np.searchsorted(lf, lf - smooth / 2); hi = np.maximum(np.searchsorted(lf, lf + smooth / 2, 'right'), lo + 1)
    g = np.sqrt((cs_s[hi] - cs_s[lo]) / np.maximum(cs_b[hi] - cs_b[lo], 1e-30))
    gmed = float(np.median(g))
    g = np.clip(g / gmed, 10 ** (-30 / 20), 10 ** (30 / 20))
    return dict(kind='eq', nfft=nfft, hop=hop, g=g, gmed=gmed)   # (gmed: the level taken out, for keyeq)


def apply_eq(m, x):
    f, X = _stft(x, m['nfft'], m['hop'])
    return _istft(X * m['g'][None, :, None], m['nfft'], m['hop'], len(x))


def _taps(X, back, ahead):
    """X: F x T -> F x T x K, the frames t - back .. t + ahead."""
    F, T = X.shape
    K = back + ahead + 1
    Z = np.zeros((F, T, K), X.dtype)
    for j, d in enumerate(range(-ahead, back + 1)):   # (d > 0: the past)
        if d >= 0: Z[:, d:, j] = X[:, :T - d]
        else: Z[:, :T + d, j] = X[:, -d:]
    return Z


def fit_wiener(pairs, nfft=2048, hop=512, back=12, ahead=2, ridge=1e-3):
    """Per bin: h = argmin sum |S - Z h|^2 + ridge tr(R)/K |h|^2, over both channels and all pairs."""
    R = P = None
    for body, strings in pairs:
        f, B = _stft(body, nfft, hop); _, S = _stft(strings, nfft, hop)
        for c in range(B.shape[0]):
            Z = _taps(B[c], back, ahead)                                 # F, T, K
            r = np.einsum('ftk,ftl->fkl', Z.conj(), Z); p = np.einsum('ftk,ft->fk', Z.conj(), S[c])
            R = r if R is None else R + r; P = p if P is None else P + p
    K = R.shape[1]
    tr = np.real(np.trace(R, axis1=1, axis2=2)) / K
    H = np.linalg.solve(R + (ridge * tr + 1e-30)[:, None, None] * np.eye(K)[None], P[..., None])[..., 0]
    return dict(kind='wiener', nfft=nfft, hop=hop, back=back, ahead=ahead, H=H)


def apply_wiener(m, x):
    f, X = _stft(x, m['nfft'], m['hop'])
    Y = np.stack([np.einsum('ftk,fk->ft', _taps(X[c], m['back'], m['ahead']), m['H']) for c in range(X.shape[0])])
    return _istft(Y, m['nfft'], m['hop'], len(x))


def fit_auto(pairs, cands=(('eq', {}), ('wiener', dict(back=4, ridge=0.01)))):
    """Each candidate fitted on all learning pairs but the last, judged by Zimtohrli on the last (never on the
    judged pieces); the best refitted on all."""
    import judge
    if len(pairs) < 2: return FIT[cands[0][0]](pairs, **cands[0][1])
    best = None
    for k, kw in cands:
        m = FIT[k](pairs[:-1], **kw)
        b, s = pairs[-1]
        z = judge.zdist(judge.mono(s), judge.level_to(judge.mono(s), judge.mono(APPLY[k](m, b))))
        if best is None or z < best[0]: best = (z, k, kw)
    m = FIT[best[1]](pairs, **best[2]); m['chosen'] = best[1]
    return m


def apply_auto(m, x): return APPLY[m['kind']](m, x)


FIT = dict(eq=fit_eq, wiener=fit_wiener, auto=fit_auto)
APPLY = dict(eq=apply_eq, wiener=apply_wiener, auto=apply_auto, ident=lambda m, x: x.copy())
