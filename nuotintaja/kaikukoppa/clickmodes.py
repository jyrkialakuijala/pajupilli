# pajupilli's bodies from the click (pajupilli -inst NAME -bodyclick; PJ_BODY_OUT=1 gives the input): H = Y / X
# (regularized), the resonances (peaks 6 dB proud, Q from the half-power width, 70 Hz-6 kHz), Q = Q250 (f/250)^g and
# C = 1 - g (the ring time tau = Q / (pi f) ~ (250/f)^C); also the ring time per third octave from the response's
# envelope (the energy decay, Schroeder), the same law fitted
import os, sys, json, numpy as np
from scipy.io import wavfile
from scipy.signal import find_peaks, butter, sosfiltfilt
D = os.path.dirname(os.path.abspath(__file__)) + '/work/click/'
INSTS = ['violin', 'viola', 'cello', 'contrabass', 'grand-piano', 'nylon-guitar', 'steel-guitar', 'harp', 'harpsichord', 'dulcimer', 'koto', 'banjo']
FC = 1000 * 2 ** (np.arange(-12, 9) / 3)
out = {}
for inst in INSTS:
    _, y = wavfile.read(D + inst + '_b0.wav'); _, x = wavfile.read(D + inst + '_b1.wav')
    y = y.astype(float); x = x.astype(float); n = len(y)
    X = np.fft.rfft(x); Y = np.fft.rfft(y); f = np.fft.rfftfreq(n, 1 / 48000)
    H = Y * X.conj() / (np.abs(X) ** 2 + 1e-6 * np.max(np.abs(X) ** 2))
    A = 20 * np.log10(np.abs(H) + 1e-20)
    # (smoothed over 1 Hz bins: the 3.25 s record gives 0.31 Hz)
    band = (f >= 70) & (f <= 6000)
    pk, _ = find_peaks(np.where(band, A, -400), prominence=6, distance=3)
    modes = []
    for k in pk:
        half = A[k] - 3; l = k; r = k
        while l > 0 and A[l] > half: l -= 1
        while r < len(A) - 1 and A[r] > half: r += 1
        fl = np.interp(half, [A[l], A[l + 1]], [f[l], f[l + 1]]); fr = np.interp(half, [A[r], A[r - 1]], [f[r], f[r - 1]])
        if fr > fl: modes.append((float(f[k]), float(f[k] / (fr - fl)), float(A[k])))
    mf = np.array([m[0] for m in modes]); mq = np.array([m[1] for m in modes]); ma = np.array([m[2] for m in modes])
    w = 10 ** ((ma - ma.max()) / 20)       # (the strong resonances count)
    g, lq = np.polyfit(np.log(mf / 250), np.log(mq), 1, w=np.sqrt(w))
    # the ring time per third octave from the body's response itself (its energy decay, -5 .. -25 dB)
    h = np.fft.irfft(H, n)
    T = []
    for c in FC:
        sos = butter(2, [c * 2 ** (-1 / 6), c * 2 ** (1 / 6)], 'bandpass', fs=48000, output='sos')
        e = sosfiltfilt(sos, h) ** 2
        sch = np.cumsum(e[::-1])[::-1]; L = 10 * np.log10(sch / sch[0] + 1e-30)
        i5, i25 = np.argmax(L < -5), np.argmax(L < -25)
        T.append(np.nan if i25 <= i5 else (i25 - i5) / 48000 / (20 / 8.686))   # (tau of the energy's e-fold x... in s)
    T = np.array(T); ok = np.isfinite(T) & (FC >= 90)
    Cc, lt = np.polyfit(np.log(250 / FC[ok]), np.log(T[ok]), 1)
    out[inst] = dict(modes=modes, Q250=float(np.exp(lq)), C_modes=float(1 - g), tau_band=dict(zip([round(c) for c in FC], [None if not np.isfinite(t) else float(t) for t in T])),
                     C_env=float(Cc), tau250_env=float(np.exp(lt)))
    print('%-13s %3d resonances  Q = %5.1f (f/250)^%+.2f -> C %.2f | from the decay: tau = %5.1f ms (250/f)^%.2f   tau 100/250/1k/4k Hz: %s' % (
        inst, len(modes), np.exp(lq), g, 1 - g, 1000 * np.exp(lt), Cc,
        ' '.join('%.0f' % (1000 * T[list(np.round(FC)).index(c)]) if c in list(np.round(FC)) and np.isfinite(T[list(np.round(FC)).index(c)]) else '-' for c in (99, 250, 1000, 4000))))
json.dump(out, open(D + 'modes.json', 'w'))
