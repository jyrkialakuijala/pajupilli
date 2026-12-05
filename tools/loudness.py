#!/usr/bin/env python3
"""Time-varying loudness of short sounds, after Glasberg & Moore 2002 (simplified; 2026-12-05, tools/pianoloud.py).

STFT power (2048 at 48 kHz, Hann, 1 ms hop) -> excitation bands 1 ERB wide every 0.25 ERB (50 Hz..16 kHz)
-> each band's level to phon by the ISO 226:2003 contours at its centre -> sone -> summed over the bands
(x 0.25 x 0.78: a 1 kHz tone at 40 dB SPL is 1 sone) = instantaneous loudness, each ear -> short-term
loudness (attack 22 ms, release 50 ms) and long-term (100 ms / 2 s), the two ears summed. A note's
loudness: its largest short-term loudness, in phon (40 + 10 log2 sone). DBFS_SPL: the listening level
(a full-scale sine's dB SPL). No spread of masking: a broadband click sums over its bands as a
critical-band model does. Checks (python3 tools/loudness.py): 1 kHz 40/60 dB -> 39.6/60.2 phon,
2 kHz 60 -> 58.2, 4 kHz 60 -> 60.8, 250 Hz 60 -> 53.6 (ISO 226: 40, 60, ~59, ~64, ~54)."""
import numpy as np
F = np.array([20,25,31.5,40,50,63,80,100,125,160,200,250,315,400,500,630,800,1000,1250,1600,2000,2500,3150,4000,5000,6300,8000,10000,12500])
AF = np.array([0.532,0.506,0.480,0.455,0.432,0.409,0.387,0.367,0.349,0.330,0.315,0.301,0.288,0.276,0.267,0.259,0.253,0.250,0.246,0.244,0.243,0.243,0.243,0.242,0.242,0.245,0.254,0.271,0.301])
LU = np.array([-31.6,-27.2,-23.0,-19.1,-15.9,-13.0,-10.3,-8.1,-6.2,-4.5,-3.1,-2.0,-1.1,-0.4,0.0,0.3,0.5,0.0,-2.7,-4.1,-1.0,1.7,2.5,1.2,-2.1,-7.1,-11.2,-10.7,-3.1])
TF = np.array([78.5,68.7,59.5,51.1,44.0,37.5,31.5,26.5,22.1,17.9,14.4,11.4,8.6,6.2,4.4,3.0,2.2,2.4,3.5,1.7,-1.3,-4.2,-6.0,-5.4,-1.5,6.0,12.6,13.9,12.3])
SR = 48000
DBFS_SPL = 93.0  # a full-scale sine: dB SPL at the ear (the listening level)

def _contour_params(fc):
    lf = np.log(F)
    x = np.log(np.clip(fc, 20, 12500))
    return np.interp(x, lf, AF), np.interp(x, lf, LU), np.interp(x, lf, TF)

def phon_of_spl(spl, fc):
    """ISO 226 inverted: a pure tone's loudness level at fc (vectorised over bands)."""
    af, lu, tf = _contour_params(fc)
    Bf = (0.4 * 10 ** ((spl + lu) / 10 - 9)) ** af - (0.4 * 10 ** ((tf + lu) / 10 - 9)) ** af + 0.005135
    Bf = np.maximum(Bf, 1e-12)
    return 40 * np.log10(Bf) + 94

def sone_of_phon(p):
    p = np.asarray(p)
    return np.where(p >= 40, 2 ** ((p - 40) / 10), (np.maximum(p, 0) / 40) ** 2.642)

def erb_bands(n=2048):
    f = np.fft.rfftfreq(n, 1 / SR)
    erbn = lambda hz: 21.4 * np.log10(4.37e-3 * hz + 1)
    inv = lambda e: (10 ** (e / 21.4) - 1) / 4.37e-3
    es = np.arange(erbn(50), erbn(16000), 0.25)
    fc = inv(es)
    lo, hi = inv(es - 0.5), inv(es + 0.5)
    M = np.array([((f >= a) & (f < b)).astype(float) for a, b in zip(lo, hi)])
    # bands narrower than a bin: give each the nearest bin
    for i in range(len(fc)):
        if M[i].sum() == 0: M[i, np.argmin(abs(f - fc[i]))] = 1
    return fc, M

_cache = {}
def inst_loudness(x, hop=48, n=2048):
    """x mono float -> instantaneous loudness (sone) at hop steps."""
    if n not in _cache: _cache[n] = erb_bands(n)
    fc, M = _cache[n]
    w = np.hanning(n); wn = (w ** 2).sum()
    pad = np.concatenate([np.zeros(n // 2), x, np.zeros(n)])
    nf = (len(x)) // hop
    idx = np.arange(n)[None, :] + hop * np.arange(nf)[:, None]
    out = np.empty(nf)
    for s in range(0, nf, 4000):
        fr = pad[idx[s:s + 4000]] * w
        P = np.abs(np.fft.rfft(fr, axis=1)) ** 2 * 2 / (wn * n)  # a sine of amplitude A: A^2/2 over its bins
        B = P @ M.T  # band power
        spl = 10 * np.log10(B / 0.5 + 1e-20) + DBFS_SPL
        out[s:s + 4000] = 0.25 * 0.78 * sone_of_phon(phon_of_spl(spl, fc[None, :])).sum(1)
    return out

def smooth(N, hop_s, ta, tr):
    a, r = 1 - np.exp(-hop_s / ta), 1 - np.exp(-hop_s / tr)
    y = np.empty_like(N); s = 0.0
    for i, v in enumerate(N):
        s += (a if v > s else r) * (v - s); y[i] = s
    return y

def stl(x, hop=48):
    """x (n,) or (n,2) -> (times, short-term loudness sone, long-term) both ears summed."""
    if x.ndim == 1: x = x[:, None]
    tot = None
    for c in range(x.shape[1]):
        Ni = inst_loudness(x[:, c], hop)
        tot = Ni if tot is None else tot + Ni
    hs = hop / SR
    S = smooth(tot, hs, 0.022, 0.050)
    L = smooth(S, hs, 0.100, 2.0)
    return np.arange(len(tot)) * hs, S, L

def phon(s): return 40 + 10 * np.log2(np.maximum(s, 1e-9))

if __name__ == '__main__':
    # check: a 1 kHz sine at 40 dB SPL -> 1 sone a ear
    t = np.arange(SR) / SR
    for f, db in ((1000, 40), (1000, 60), (2000, 60), (4000, 60), (250, 60)):
        a = 10 ** ((db - DBFS_SPL) / 20)
        _, S, _ = stl(a * np.sin(2 * np.pi * f * t))
        print(f, db, 'phon %.1f' % phon(S[-100]))
