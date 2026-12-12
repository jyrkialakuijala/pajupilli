"""tahti: the beats of a recording.

  onsets(x) -> strength per frame (100 a second)
  beats(x) -> beat times (s)

1. Onset strength: SuperFlux (Boeck & Widmer 2013) on a log-frequency (24 bands an octave, 30 Hz .. 16 kHz),
   log-magnitude spectrogram: each band's rise over the frame two back, max-filtered over 3 bands (a vibrato's
   or a glide's moving partial is not a new note), summed over the bands; the local mean taken off and scaled by
   the local spread (1 s), so soft and loud passages count alike.
2. Beats: a Viterbi path through the bar-pointer states (Whiteley et al. 2006; Krebs et al. 2015): the period p
   (frames, 40..220 bpm) and the position in it; the position steps on, at the period's end a beat, and only there
   the period may change (by a factor near 1: TEMPO_CHANGE); a beat falls where the strength is high (its first
   1/16 of the period are 'beat' states). A prior on the tempo (log-normal about PRIOR_BPM) leans the ambiguity of
   a level (the quarter or the eighth) to the usual.
"""
import numpy as np
from scipy.signal import stft
from scipy.ndimage import maximum_filter1d, uniform_filter1d

FS = 48000
FPS = 100
HOP = FS // FPS
NFFT = 2048
BPM_MIN, BPM_MAX = 40.0, 220.0
TEMPO_CHANGE = 1000.0     # (lambda: the transition's weight exp(-lambda |p'/p - 1|))
OBS_LAMBDA = 16           # (the beat states: the first 1/16 of a period)
PRIOR_BPM, PRIOR_OCT = 110.0, 0.8   # (the tempo prior: its centre, and its spread in octaves)
PRIOR_W = 3.0
MAXF = 3                  # (SuperFlux: bands of the max filter)
LAG = 2                   # (frames back)


def _logspec(x):
    m = x.mean(1) if x.ndim == 2 else x
    f, _, X = stft(m, FS, nperseg=NFFT, noverlap=NFFT - HOP, boundary=None)
    P = np.abs(X)
    edges = 30 * 2 ** (np.arange(0, 24 * np.log2(16000 / 30) + 1) / 24)
    idx = np.searchsorted(edges, f) - 1
    nb = len(edges) - 1
    B = np.zeros((nb, P.shape[1]))
    ok = (idx >= 0) & (idx < nb)
    np.add.at(B, idx[ok], P[ok])
    B = B[np.bincount(idx[ok], minlength=nb) > 0]          # (bands with bins)
    return np.log10(1 + 100 * B)


NOVW = 0.0      # (the weight of the spectrum's change of shape: a legato note's change of pitch, no rise in level)
NOVLAG = 5      # (frames: 50 ms)


def _norm(s):
    mu = uniform_filter1d(s, FPS, mode='nearest')
    sd = np.sqrt(np.maximum(uniform_filter1d((s - mu) ** 2, FPS, mode='nearest'), 1e-12))
    return np.maximum(0, (s - mu) / (sd + 0.1 * sd.mean()))


def onsets(x):
    L = _logspec(x)
    ref = maximum_filter1d(L, MAXF, axis=0)
    d = L[:, LAG:] - ref[:, :-LAG]
    s = np.maximum(d, 0).sum(0)
    s = np.concatenate([np.zeros(LAG), s])
    if NOVW > 0:
        # (the spectrum's change of shape over NOVLAG: 1 - the cosine of the band vectors, the level taken out)
        V = L - L.mean(0, keepdims=True)
        V = V / (np.linalg.norm(V, axis=0, keepdims=True) + 1e-9)
        c = 1 - (V[:, NOVLAG:] * V[:, :-NOVLAG]).sum(0)
        nov = np.concatenate([np.zeros(NOVLAG // 2), c, np.zeros(NOVLAG - NOVLAG // 2)])
        # (its peaks: the change's middle; their rise only)
        nov = np.maximum(0, np.diff(np.concatenate([[0], uniform_filter1d(nov, 3)])))
        return _norm(s) + NOVW * _norm(nov)
    # (the local level and spread over 1 s: soft passages' onsets count as the loud ones')
    mu = uniform_filter1d(s, FPS, mode='nearest')
    sd = np.sqrt(np.maximum(uniform_filter1d((s - mu) ** 2, FPS, mode='nearest'), 1e-12))
    return np.maximum(0, (s - mu) / (sd + 0.1 * sd.mean()))


ACTMAX = 0.99    # (the likelihood's ceiling: lower, an onset off the beat costs the path less)
GLOBAL = 0       # (1: the tempo first read over the whole piece, the path's periods within GLOBAL_SPAN of it)
GLOBAL_SPAN = 0.25


def _activation(o):
    """The strength as a beat's likelihood in (0, ACTMAX)."""
    a = ACTMAX * o / (np.percentile(o, 99) + 1e-9)
    return np.clip(a, 0.01, ACTMAX)


def global_period(o):
    """The piece's beat period (frames): the onset strength's autocorrelation, each lag scored with its double and
    half (a beat's metrical levels support each other) and the tempo prior."""
    x = o - o.mean()
    ac = np.correlate(x, x, 'full')[len(x) - 1:]
    ac = ac / (ac[0] + 1e-9)
    lags = np.arange(int(60 * FPS / BPM_MAX), int(60 * FPS / BPM_MIN) + 1)
    def v(l): return np.interp(l, np.arange(len(ac)), ac)
    sc = np.array([v(l) + 0.5 * v(2 * l) + 0.5 * v(l / 2) for l in lags])
    bpm = 60.0 * FPS / lags
    sc = sc + 0.1 * (-0.5 * (np.log2(bpm / PRIOR_BPM) / PRIOR_OCT) ** 2)
    return int(lags[int(np.argmax(sc))])


def beats(x, strength=None):
    o = onsets(x) if strength is None else strength
    act = _activation(o)
    T = len(act)
    pmin, pmax = int(np.floor(60 * FPS / BPM_MAX)), int(np.ceil(60 * FPS / BPM_MIN))
    if GLOBAL:
        g = global_period(o)
        pmin, pmax = max(pmin, int(g * (1 - GLOBAL_SPAN))), min(pmax, int(np.ceil(g * (1 + GLOBAL_SPAN))))
    P = np.arange(pmin, pmax + 1)
    nP = len(P)
    first = np.concatenate([[0], np.cumsum(P)[:-1]])       # (each period's first state in the flat array)
    S = P.sum()
    pos = np.concatenate([np.arange(p) for p in P])
    per = np.concatenate([np.full(p, i) for i, p in enumerate(P)])
    beat_state = pos < np.maximum(1, P[per] // OBS_LAMBDA)
    # transitions at a period's end: from period i to j
    ratio = P[None, :] / P[:, None]
    lt = -TEMPO_CHANGE * np.abs(ratio - 1)
    lt -= np.log(np.exp(lt).sum(1, keepdims=True))
    bpm = 60.0 * FPS / P
    prior = -0.5 * (np.log2(bpm / PRIOR_BPM) / PRIOR_OCT) ** 2
    # (each beat's step leans to the usual tempo, weighted by the beat's length: charged once a beat, a prior would
    # favour the slow paths, which take fewer steps)
    lt = lt + PRIOR_W * prior[None, :] * (P[None, :] / (60.0 * FPS / PRIOR_BPM))
    last = first + P - 1
    lo_b, lo_n = np.log(act), np.log((1 - act) / (OBS_LAMBDA - 1))
    delta = np.full(S, -np.log(S))
    bp = np.zeros((T, nP), np.int32)
    shift = np.arange(S) - 1                                # (the state before: one position back)
    for t in range(T):
        new = np.empty(S)
        inner = pos > 0
        new[inner] = delta[shift[inner]]
        cand = delta[last][:, None] + lt                    # (i -> j)
        j = np.argmax(cand, 0)
        new[first] = cand[j, np.arange(nP)]
        bp[t] = j
        new += np.where(beat_state, lo_b[t], lo_n[t])
        delta = new - new.max()
    # back: the path's states
    s = int(np.argmax(delta))
    out = []
    for t in range(T - 1, -1, -1):
        i = per[s]; k = pos[s]
        if k == 0:
            out.append(t)
            s = last[bp[t, i]] if t > 0 else s
        else:
            s = s - 1
    bt = np.array(out[::-1], float)
    # (each beat moved to the strongest onset within 30 ms: the path's grid is whole frames and its beat states wide)
    o2 = o.copy()
    ref = []
    for b in bt.astype(int):
        lo, hi = max(0, b - 3), min(T, b + 4)
        ref.append(lo + int(np.argmax(o2[lo:hi])) if o2[lo:hi].max() > 0.5 else b)
    return np.array(ref) / FPS
