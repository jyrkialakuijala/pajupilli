"""The test set's rooms as pajupilli builds them (src/room.cc): the reverberation time by frequency of its feedback
lines, each a one-pole filter per pass, gain gl at DC and gh at Nyquist (rt and rt / 3 by default), taken for a
line of the middle length. The truth of the room for the bench's rt=oracle; a recording has only room.py."""
import numpy as np
SPEC = {'smallhall': (600, 0.95), 'hall': (2500, 1.8), 'concert': (18000, 2.0), 'church': (15000, 4.0)}
FS = 48000


VAR = {'hall13': ('hall', 1.3, 3.0), 'hall25': ('hall', 2.5, 2.0)}   # (corpus.ROOMVAR: PJ_ROOM_RT60, PJ_ROOM_RTHIGH)


def rt(room, rthigh=3.0):
    if room in VAR:
        base, t, rthigh = VAR[room]; v = SPEC[base][0]
    else:
        v, t = SPEC[room]
    rl, rw, rh = 2.1340 * 1.22, 2.1340, 1.0
    a = np.cbrt(v / (rl * rw * rh)); L, Wd, H = rl * a, rw * a, rh * a
    mfp = 4 * v / (2 * (L * Wd + L * H + Wd * H))
    n = mfp / 343 * FS * 1.05
    gl, gh = 10 ** (-3 * n / (FS * t)), 10 ** (-3 * n / (FS * t / rthigh))
    a1 = (gl - gh) / (gl + gh); b0 = gl * (1 - a1)
    f = np.geomspace(30, 20000, 40); w = 2 * np.pi * f / FS
    g = b0 / np.abs(1 - a1 * np.exp(-1j * w))
    rate = -20 * np.log10(g) * FS / n          # dB/s
    return f, 60 / rate


if __name__ == '__main__':
    for r in SPEC:
        f, t = rt(r); print(r, ' '.join('%d:%.2f' % (a, b) for a, b in zip(f[::5], t[::5])))
