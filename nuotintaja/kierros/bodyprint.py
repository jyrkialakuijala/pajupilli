"""The body's print: an instrument's fixed peaks and dips (its body, its bore, its resonator tubes) in the long-term
spectrum, against the spectrum's own broad shape. Notes move with the music; the body's resonances do not, so over
many notes they stand out (kaikukoppa: the right body's inverse leaves the flattest spectrum, 7 of 9 named first).

  fine(x)          the print of a sound: its long-term spectrum (dB, 1/48 octave, 100 Hz-8 kHz) less its broad shape
                   (the mean over SMOOTH octaves), weighted toward the loud bands
  library()        every library instrument's print, from kierros' own library renders (each key once, in the hall
                   the round trip renders in): cached in work/bodyprint.npz
  scores(x, names) the correlation of x's print with each instrument's

kuulija uses it in choosing the instruments (BODYW): see kuulija.choose.
"""
import os
import numpy as np
from scipy.signal import stft
import common

LO, HI, STEP = 100.0, 8000.0, 1 / 48
GRID = np.arange(np.log2(LO), np.log2(HI), STEP)
SMOOTH = 0.5          # (octaves: the broad shape the print is taken against)
FLOOR = 40.0          # (dB under the loudest band: quieter bands are noise's, given no say)
CACHE = common.WORK + '/bodyprint.npz'


def ltas(x, fs=common.FS, nfft=8192, hop=2048):
    """The long-term power spectrum in dB on GRID (each point the mean power over 1/48 octave around it)."""
    m = x.mean(1) if x.ndim == 2 else x
    if len(m) < nfft: m = np.concatenate([m, np.zeros(nfft - len(m))])
    f, _, X = stft(m, fs, nperseg=nfft, noverlap=nfft - hop)
    P = (np.abs(X) ** 2).mean(1)
    lf = np.log2(np.maximum(f, 1e-3))
    cs = np.concatenate([[0.0], np.cumsum(P)])
    lo = np.searchsorted(lf, GRID - STEP / 2); hi = np.maximum(np.searchsorted(lf, GRID + STEP / 2), lo + 1)
    return 10 * np.log10((cs[hi] - cs[lo]) / (hi - lo) + 1e-30)


def broad(L, smooth=SMOOTH):
    """L's broad shape: the running mean over smooth octaves (the ends: the mean over what there is)."""
    h = max(1, int(round(smooth / STEP / 2)))
    c = np.concatenate([[0.0], np.cumsum(L)])
    i = np.arange(len(L)); a = np.maximum(i - h, 0); b = np.minimum(i + h + 1, len(L))
    return (c[b] - c[a]) / (b - a)


def fine(x=None, L=None):
    """(print, weight): L less its broad shape, and each point's weight (1 within FLOOR dB of the loudest broad
    level, falling to 0 at 1.5 FLOOR dB under it)."""
    if L is None: L = ltas(x)
    B = broad(L)
    w = np.clip(1 - (B.max() - FLOOR - B) / (FLOOR / 2), 0, 1)
    return L - B, w


def corr(a, b, w):
    """The weighted correlation of two prints."""
    sw = w.sum()
    if sw <= 0: return 0.0
    ma = (w * a).sum() / sw; mb = (w * b).sum() / sw
    da, db = a - ma, b - mb
    den = np.sqrt((w * da * da).sum() * (w * db * db).sum())
    return float((w * da * db).sum() / den) if den > 0 else 0.0


def library(names=None, vels=(40, 80, 115), rebuild=False):
    """{name: print} from work/lib_NAME_vV.wav (the velocities' long-term spectra averaged in power)."""
    names = names or list(common.INST)
    have = {}
    if os.path.exists(CACHE) and not rebuild:
        z = np.load(CACHE); have = {k: z[k] for k in z.files}
    out, new = {}, False
    for n in names:
        if n in have: out[n] = have[n]; continue
        fs = ['%s/lib_%s_v%d.wav' % (common.WORK, n, v) for v in vels]
        fs = [f for f in fs if os.path.exists(f)]
        if not fs: continue
        P = np.mean([10 ** (ltas(common.load(f)) / 10) for f in fs], 0)
        out[n] = fine(L=10 * np.log10(P + 1e-30))[0]; new = True
    if new: np.savez(CACHE, **{**have, **out})
    return out


def scores(x, names=None, prints=None):
    """{name: correlation of x's print with the instrument's}."""
    prints = prints if prints is not None else library(names)
    a, w = fine(x)
    return {n: corr(a, p, w) for n, p in prints.items() if names is None or n in names}
