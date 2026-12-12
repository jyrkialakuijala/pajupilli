"""kaiuton's judge. Two kinds of reading:

truth(dry, wet, out)  on the test set, where the direct sound is known (corpus.py):
  z        Zimtohrli distance of the output to the dry truth (both mono, the output's level set to the truth's)
  zr       z over the untouched wet's z: 1 untouched, 0 perfect, over 1 worse than doing nothing
  tail     dB of the room's energy left where the truth is far under what is heard (cells where the room dominates
           by 10 dB): untouched 0, the truth's own there is the floor (about -15)
  sus      the held notes' level against the truth (dB): cells where the truth is steady for 300 ms (within 4 dB,
           smoothed over 50 ms); untouched over 0 (the late reverberation builds up under a held note), the
           removal's fault under 0 (the strings removed)
  susrms   the held cells' rms error in dB
  susA     sus less the same over the attacks' cells (rising 6 dB in 50 ms): the held notes against the attacks
  lsd      log-spectral distance over all cells that sound or ring (dB), the output as it is
The truth is the early render (corpus.py: all but the late reverberation) unless TRUTH=dry: against the direct
paths alone the hall's walls are 5..10 dB over the direct sound in the middle bands even under held notes, a
colouring no removal of the tail can or should undo.

blind(wet, out)  on a recording, no truth: see blind.py.

Spectrogram: mono, 2048-point Hann, 10 ms hop, 52 bands of a sixth of an octave 40 Hz .. 16 kHz.
"""
import os, sys
import numpy as np
from scipy.io import wavfile
from scipy.signal import stft

sys.path.insert(0, '/home/jyrki/zimtohrli/build/lib.linux-x86_64-cpython-314')
FS = 48000
HOP = 480
NB = 52
EDGES = 40 * 2 ** (np.arange(NB + 1) / 6)
_Z = None


def load(p):
    fs, x = wavfile.read(p)
    x = x.astype(np.float64) / (32768 if x.dtype == np.int16 else 1)
    assert fs == FS, (p, fs)
    return x if x.ndim == 2 else np.stack([x, x], 1)


def mono(x): return x.mean(1) if x.ndim == 2 else x


def bands(x):
    """52 x frames power, frames every 10 ms."""
    f, t, X = stft(mono(x), FS, nperseg=2048, noverlap=2048 - HOP, boundary=None)
    P = np.abs(X) ** 2
    idx = np.searchsorted(EDGES, f) - 1
    B = np.zeros((NB, P.shape[1]))
    for b in range(NB):
        m = idx == b
        if m.any(): B[b] = P[m].sum(0)
        else:  # (the lowest bands narrower than a bin: the nearest bin's share)
            k = int(np.argmin(np.abs(f - np.sqrt(EDGES[b] * EDGES[b + 1]))))
            B[b] = P[k] * (EDGES[b + 1] - EDGES[b]) / (f[1] - f[0])
    return B


def zdist(a, b):
    global _Z
    if _Z is None:
        import pyohrli
        _Z = pyohrli.Pyohrli()
    return float(_Z.distance(np.clip(a, -1, 1).astype(np.float32), np.clip(b, -1, 1).astype(np.float32)))


def level_to(a, b):
    """b at a's level (rms)."""
    return b * np.sqrt((a ** 2).mean() / max((b ** 2).mean(), 1e-20))


def steady(P, secs=0.3, smooth=5, within=4.0):
    """Cells where the band's level, smoothed over 50 ms (vibrato, bow noise), stays within 4 dB for the 300 ms
    before."""
    k = np.ones(smooth) / smooth
    L = 10 * np.log10(np.apply_along_axis(lambda v: np.convolve(v, k, 'same'), 1, P) + 1e-20)
    n = int(round(secs * 100)); out = np.zeros(P.shape, bool)
    from numpy.lib.stride_tricks import sliding_window_view as sw
    win = sw(L, n + 1, axis=1)                                      # bands x (T - n) x (n + 1)
    out[:, n:] = win.max(2) - win.min(2) < within
    return out


def cells(D, W):
    """The truth's cells: loud (sounding), held (steady 300 ms), attack, room (the room dominates by 10 dB)."""
    L = 10 * np.log10(D + 1e-20); Lw = 10 * np.log10(W + 1e-20)
    top = L.max()
    loud = (L > L.max(1, keepdims=True) - 30) & (L > top - 55)
    held = steady(D)
    held &= loud
    att = np.zeros_like(loud)
    att[:, 5:] = (L[:, 5:] - L[:, :-5] > 6)
    att &= loud
    room = (Lw - L > 10) & (Lw > top - 55)
    return loud, held, att, room


def truth(dry, wet, out, zwet=None):
    """The spectral readings on the output as it is (a method keeps the recording's scale: it only takes away);
    Zimtohrli on the output at the truth's level."""
    a = mono(dry); w = mono(wet); o = mono(out)
    D, W, Y = bands(a), bands(w), bands(o)
    n = min(D.shape[1], W.shape[1], Y.shape[1]); D, W, Y = D[:, :n], W[:, :n], Y[:, :n]
    loud, held, att, room = cells(D, W)
    Ld, Ly = 10 * np.log10(D + 1e-20), 10 * np.log10(Y + 1e-20)
    r = {}
    r['tail'] = 10 * np.log10(Y[room].sum() / max(W[room].sum(), 1e-20)) if room.any() else 0.0
    r['sus'] = float((Ly - Ld)[held].mean()) if held.any() else 0.0
    r['susrms'] = float(np.sqrt(((Ly - Ld)[held] ** 2).mean())) if held.any() else 0.0
    r['susA'] = float((Ly - Ld)[held].mean() - (Ly - Ld)[att].mean()) if held.any() and att.any() else 0.0
    fl = 10 * np.log10(D.max()) - 70
    m = loud | room
    r['lsd'] = float(np.sqrt(((np.maximum(Ly, fl) - np.maximum(Ld, fl))[m] ** 2).mean()))
    r['z'] = zdist(a, level_to(a, o))
    r['zr'] = r['z'] / (zwet if zwet is not None else zdist(a, level_to(a, w)))
    return r


if __name__ == '__main__':
    # score.py DRY WET OUT...
    d, w = load(sys.argv[1]), load(sys.argv[2])
    zw = zdist(mono(d), level_to(mono(d), mono(w)))
    for p in [sys.argv[2]] + sys.argv[3:]:
        r = truth(d, w, load(p), zw)
        print('%-40s ' % os.path.basename(p) + '  '.join('%s %.4f' % (k, v) if k[0] == 'z' else '%s %+.2f' % (k, v) for k, v in r.items()))
