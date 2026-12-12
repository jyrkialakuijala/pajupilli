"""kaiuton's ways of taking the room off. Each: f(x (n, 2) float at 48 kHz, **knobs) -> y (n, 2).

The room is read from the recording itself (room.py); 'rt' may also be given (s, one number or per band) for the
test set's known rooms."""
import numpy as np
from scipy.signal import stft, istft
import numba
import room as roommod

FS = 48000


def _stft(x, nfft, hop):
    f, t, X = stft(x.T, FS, nperseg=nfft, noverlap=nfft - hop)   # C, F, T
    return f, X


def _istft(X, nfft, hop, n):
    _, y = istft(X, FS, nperseg=nfft, noverlap=nfft - hop)
    y = y.T[:n]
    return np.concatenate([y, np.zeros((n - len(y), y.shape[1]))]) if len(y) < n else y


def ident(x, **k): return x.copy()


def _rates(x, f, rt):
    """Each bin's decay in dB/s: from the given RT60 (a number, or (freqs, s)), else read from x."""
    if rt is None:
        cf, rate = roommod.fastest_falls(x)
    elif np.isscalar(rt):
        cf, rate = np.array([1000.0]), np.array([60.0 / rt])
    else:
        cf, rate = np.asarray(rt[0], float), 60.0 / np.asarray(rt[1], float)
    return np.interp(np.log(np.maximum(f, 20)), np.log(cf), rate)


@numba.njit(cache=True)
def _onepole(W, a, c, floor, delay):
    """W: F x T power. The room as a one-pole tail fed by the dry: R(t) = a R(t-1) + c D(t-delay);
    D = max(W - R, floor W). Fed by the estimated dry, not the heard: a held note's own tail is
    taken once (D = W / (1 + c / (1 - a)) when steady), not again and again."""
    F, T = W.shape
    D = np.zeros_like(W)
    R = np.zeros(F)
    for t in range(T):
        for i in range(F):
            if t >= delay:
                R[i] = a[i] * R[i] + c[i] * D[i, t - delay]
            d = W[i, t] - R[i]
            m = floor * W[i, t]
            D[i, t] = d if d > m else m
    return D


@numba.njit(cache=True)
def _neg_share(W, a, cs, delay):
    """For each bin and each tail level cs[j]: the share of the heard power the tail would exceed (the
    estimated dry going under zero)."""
    F, T = W.shape
    J = len(cs)
    out = np.zeros((F, J))
    tot = np.zeros(F)
    for i in range(F):
        for t in range(T): tot[i] += W[i, t]
    for j in range(J):
        R = np.zeros(F)
        D = np.zeros((F, delay + 1))
        for t in range(T):
            for i in range(F):
                R[i] = a[i] * R[i] + cs[j] * D[i, (t - delay) % (delay + 1)] if t >= delay else 0.0
                d = W[i, t] - R[i]
                if d < 0:
                    out[i, j] += -d
                    d = 0.0
                D[i, t % (delay + 1)] = d
    for i in range(F):
        for j in range(J): out[i, j] /= max(tot[i], 1e-30)
    return out


def onepole(x, rt=None, k=None, kscale=1.0, tol=0.01, floor_db=-25, nfft=2048, hop=256, delay=1, smooth=1,
            over=1.0, bandk=True):
    """Proposal 176: the inverse of a one-pole power tail in each bin, fed by the dry estimate.
    k: the steady reverberant/direct power ratio (one number); None: read per band as the largest tail
    the heard sound allows (the dry estimate going under zero on at most tol of the power)."""
    n = len(x)
    f, X = _stft(x, nfft, hop)
    W = (np.abs(X) ** 2).sum(0)
    if smooth > 1:
        ker = np.ones(smooth) / smooth
        W = np.apply_along_axis(lambda v: np.convolve(v, ker, 'same'), 1, W)
    rate = _rates(x, f, rt) * over
    a = 10 ** (-rate * hop / FS / 10)
    if k is None:
        # read per sixth-octave band from the summed band power
        e = 40 * 2 ** (np.arange(53) / 6); idx = np.clip(np.searchsorted(e, f) - 1, 0, 51)
        B = np.array([W[idx == b].sum(0) if (idx == b).any() else np.zeros(W.shape[1]) for b in range(52)]) + 1e-30
        ab = np.array([a[idx == b].mean() if (idx == b).any() else a[0] for b in range(52)])
        cs = np.geomspace(1e-4, 0.5, 48)
        neg = _neg_share(B, ab, cs, delay)
        cb = np.array([cs[max(0, np.searchsorted(neg[b], tol) - 1)] for b in range(52)])
        okb = np.array([(idx == b).any() for b in range(52)])
        cb = np.exp(np.interp(np.arange(52), np.flatnonzero(okb), np.log(cb[okb])))
        if not bandk:
            cb[:] = np.exp(np.median(np.log(cb[okb])))
        c = cb[idx] * kscale
    else:
        c = (1 - a) * k * kscale
    D = _onepole(W + 1e-30, a, c, 10 ** (floor_db / 10), delay)
    G = np.sqrt(D / (W + 1e-30))
    return _istft(X * G[None], nfft, hop, n)


def specsub(x, rt=None, td=0.05, over=1.0, floor_db=-25, nfft=2048, hop=256):
    """Lebart / Habets: the late tail taken as the heard power td ago, decayed by the room for td; subtracted
    (the classic way: fed by the heard sound, so a held note's tail is taken again and again)."""
    n = len(x)
    f, X = _stft(x, nfft, hop)
    W = (np.abs(X) ** 2).sum(0)
    rate = _rates(x, f, rt)
    d = max(1, int(round(td * FS / hop)))
    L = np.zeros_like(W); L[:, d:] = W[:, :-d] * (10 ** (-rate * td / 10))[:, None] * over
    G = np.sqrt(np.maximum(1 - L / (W + 1e-30), 10 ** (floor_db / 10)))
    return _istft(X * G[None], nfft, hop, n)


def wpe(x, taps=20, delay=3, nfft=1024, hop=256, iters=3):
    import importlib.util, os
    spec = importlib.util.spec_from_file_location('wpe_t', os.path.dirname(os.path.abspath(__file__)) + '/../trials/wpe.py')
    m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
    return m.wpe(x, nfft=nfft, hop=hop, delay=delay, taps=taps, iters=iters).astype(np.float64)


@numba.njit(cache=True)
def _expand(L, leak, beta, floor):
    """L: F x T log power (dB), smoothed. M: the band's reference, the running top leaking leak[i] dB a frame;
    the gain (beta - 1) (L - M), at most 0, at least floor. A held note stays at its top: gain 0. A tail falls
    away from it at the room's rate less the leak: pushed down beta times as fast."""
    F, T = L.shape
    G = np.zeros_like(L)
    M = np.full(F, -400.0)
    for t in range(T):
        for i in range(F):
            m = M[i] - leak[i]
            if L[i, t] > m: m = L[i, t]
            M[i] = m
            g = (beta - 1.0) * (L[i, t] - m)
            G[i, t] = g if g > floor else floor
    return G


def expander(x, rt=None, leak=0.3, beta=3.0, floor_db=-30, nfft=2048, hop=256, tsmooth=0.03, fsmooth=1.0 / 12,
             gsmooth=0.0):
    """Decay sharpening: each bin's falls made beta times as steep, its steady and rising stretches untouched
    (proposals 17, 24, 27). leak: the reference's fall as a share of the room's rate (0.3: a held note
    may fade at a third of the room's rate untouched). tsmooth s and fsmooth octaves: the level smoothed before
    (a held tone's flicker in one bin is not a fall); gsmooth s: the gain smoothed after."""
    n = len(x)
    f, X = _stft(x, nfft, hop)
    P = (np.abs(X) ** 2).sum(0) + 1e-20
    if tsmooth > 0:
        k = max(1, int(round(tsmooth * FS / hop)))
        P = np.apply_along_axis(lambda v: np.convolve(v, np.ones(k) / k, 'full')[:len(v)], 1, P)   # (causal: the past)
    if fsmooth > 0:
        lf = np.log2(np.maximum(f, 20)); Q = np.empty_like(P)
        cs = np.cumsum(np.vstack([np.zeros((1, P.shape[1])), P]), 0)
        lo = np.searchsorted(lf, lf - fsmooth / 2); hi = np.searchsorted(lf, lf + fsmooth / 2, 'right')
        hi = np.maximum(hi, lo + 1)
        Q = (cs[hi] - cs[lo]) / (hi - lo)[:, None]
        P = Q
    L = 10 * np.log10(P + 1e-20)
    rate = _rates(x, f, rt)                         # dB/s
    G = _expand(L, rate * leak * hop / FS, beta, float(floor_db))
    if gsmooth > 0:
        k = max(1, int(round(gsmooth * FS / hop)))
        G = np.apply_along_axis(lambda v: np.convolve(v, np.ones(k) / k, 'same'), 1, G)
    return _istft(X * (10 ** (G / 20))[None], nfft, hop, n)


@numba.njit(cache=True)
def _smooth_spectra(X1, X2, a):
    F, T = X1.shape
    S11 = np.zeros((F, T)); S22 = np.zeros((F, T)); S12 = np.zeros((F, T), np.complex128)
    s11 = np.zeros(F); s22 = np.zeros(F); s12 = np.zeros(F, np.complex128)
    for t in range(T):
        for i in range(F):
            s11[i] = a * s11[i] + (1 - a) * (X1[i, t].real ** 2 + X1[i, t].imag ** 2)
            s22[i] = a * s22[i] + (1 - a) * (X2[i, t].real ** 2 + X2[i, t].imag ** 2)
            s12[i] = a * s12[i] + (1 - a) * X1[i, t] * np.conj(X2[i, t])
            S11[i, t] = s11[i]; S22[i, t] = s22[i]; S12[i, t] = s12[i]
    return S11, S22, S12


def coherence(x, tau=0.05, mic=2.0, power=1.0, floor_db=-20, nfft=2048, hop=256, twoside=True, fsmooth=0.0):
    """Proposals 76, 80: the late field is diffuse, its coherence between microphones mic m apart is sinc(k mic);
    the direct sound and the walls' reflections are single paths, coherent. Per cell the coherent share of the
    power (Schwarz and Kellermann's direct-to-diffuse estimate, with the coherence's phase free) is the gain.
    tau s: the spectra's smoothing (forward and backward when twoside: no lag at onsets)."""
    n = len(x)
    f, X = _stft(x, nfft, hop)
    a = np.exp(-hop / FS / tau)
    S11, S22, S12 = _smooth_spectra(X[0], X[1], a)
    if twoside:
        B11, B22, B12 = _smooth_spectra(X[0][:, ::-1].copy(), X[1][:, ::-1].copy(), a)
        S11 = 0.5 * (S11 + B11[:, ::-1]); S22 = 0.5 * (S22 + B22[:, ::-1]); S12 = 0.5 * (S12 + B12[:, ::-1])
    if fsmooth > 0:
        k = max(1, int(fsmooth))
        ker = np.ones(k) / k
        sm = lambda M: np.apply_along_axis(lambda v: np.convolve(v, ker, 'same'), 0, M)
        S11, S22 = sm(S11), sm(S22); S12 = sm(S12.real) + 1j * sm(S12.imag)
    g = np.abs(S12) / np.sqrt(S11 * S22 + 1e-30)
    kd = 2 * np.pi * f / 343.0 * mic
    gd = np.abs(np.sinc(kd / np.pi))[:, None]                       # the diffuse field's coherence
    share = np.clip((g - gd) / np.maximum(1 - gd, 1e-3), 10 ** (floor_db / 10), 1) ** power
    return _istft(X * np.sqrt(share)[None], nfft, hop, n)


def learned(x, **k):
    import learned as L
    return L.apply(x, **k)


def learned2(x, **k):
    import learned2 as L
    return L.apply(x, **k)


METHODS = dict(ident=ident, onepole=onepole, specsub=specsub, wpe=wpe, expander=expander, coherence=coherence, learned=learned, learned2=learned2)
