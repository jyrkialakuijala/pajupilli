"""kaikukoppa's judge, against the strings' truth (corpus.py), the output at the truth's level:

  zr      Zimtohrli to the truth over the untouched body sound's: 1 untouched, 0 perfect
  colour  the long-term spectrum's error (rms over sixth-octave bands 40 Hz .. 16 kHz, dB): the body's fixed
          peaks and dips
  lsd     the log-spectral distance over cells within 60 dB of the top (10 ms, sixth octaves)
  ring    dB of the output's energy where the truth is 30 dB under its band's top but the body sound is not
          (the body ringing on), against the untouched's there: 0 untouched, lower better

(Its own code: kaiuton's judge reads rooms, this one instruments.)
"""
import sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import stft

sys.path.insert(0, '/home/jyrki/zimtohrli/build/lib.linux-x86_64-cpython-314')
FS = 48000
NB = 52
EDGES = 40 * 2 ** (np.arange(NB + 1) / 6)
_Z = None


def load(p):
    fs, x = wavfile.read(p); assert fs == FS
    x = x.astype(np.float64) / (32768 if x.dtype == np.int16 else 1)
    return x if x.ndim == 2 else np.stack([x, x], 1)


def mono(x): return x.mean(1) if x.ndim == 2 else x


def bands(x):
    f, t, X = stft(mono(x), FS, nperseg=2048, noverlap=2048 - 480, boundary=None)
    P = np.abs(X) ** 2
    idx = np.searchsorted(EDGES, f) - 1
    B = np.zeros((NB, P.shape[1]))
    for b in range(NB):
        m = idx == b
        if m.any(): B[b] = P[m].sum(0)
        else:
            k = int(np.argmin(np.abs(f - np.sqrt(EDGES[b] * EDGES[b + 1]))))
            B[b] = P[k] * (EDGES[b + 1] - EDGES[b]) / (f[1] - f[0])
    return B


def zdist(a, b):
    global _Z
    if _Z is None:
        import pyohrli
        _Z = pyohrli.Pyohrli()
    return float(_Z.distance(np.clip(a, -1, 1).astype(np.float32), np.clip(b, -1, 1).astype(np.float32)))


def level_to(a, b): return b * np.sqrt((a ** 2).mean() / max((b ** 2).mean(), 1e-20))


def read(truth, body, out, zbody=None):
    a = mono(truth); y = level_to(a, mono(out)); w = level_to(a, mono(body))
    T, W, Y = bands(a), bands(w), bands(y)
    n = min(T.shape[1], W.shape[1], Y.shape[1]); T, W, Y = T[:, :n], W[:, :n], Y[:, :n]
    Lt, Lw, Ly = (10 * np.log10(M + 1e-20) for M in (T, W, Y))
    r = {}
    lt, ly = 10 * np.log10(T.sum(1) + 1e-20), 10 * np.log10(Y.sum(1) + 1e-20)
    ok = lt > lt.max() - 50
    e = (ly - lt)[ok]; r['colour'] = float(np.sqrt(((e - e.mean()) ** 2).mean()))
    m = Lt > Lt.max() - 60
    r['lsd'] = float(np.sqrt(((np.maximum(Ly, Lt.max() - 70) - np.maximum(Lt, Lt.max() - 70))[m] ** 2).mean()))
    ringc = (Lt < Lt.max(1, keepdims=True) - 30) & (Lw > Lw.max(1, keepdims=True) - 30)
    r['ring'] = float(10 * np.log10(Y[ringc].sum() / max(W[ringc].sum(), 1e-20))) if ringc.any() else 0.0
    r['z'] = zdist(a, y)
    r['zr'] = r['z'] / (zbody if zbody is not None else zdist(a, w))
    return r
