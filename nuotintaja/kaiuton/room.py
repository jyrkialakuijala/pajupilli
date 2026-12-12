"""The room read from a recording alone: each octave band's fastest falls (proposal 1 of nuotintaja): the
least-squares slope of the band level over every stretch of WIN s, the PCT-th percentile of the falls (dB/s).
No stretch falls faster than the room lets it, once the direct sound has gone; the fastest ones are the room.

  python3 room.py FILE...     prints the bands' RT60 read
"""
import sys
import numpy as np
import score

CF = np.array([125, 250, 500, 1000, 2000, 4000, 8000.0])
WIN = 0.4
PCT = 2.0
CAL = 1.0   # (the readings against the test set's known rooms: calibrate.py)


def octave_levels(x):
    B = score.bands(x)
    cb = np.sqrt(score.EDGES[:-1] * score.EDGES[1:])
    L = []
    for c in CF:
        m = (cb >= c / np.sqrt(2)) & (cb < c * np.sqrt(2))
        L.append(10 * np.log10(B[m].sum(0) + 1e-20))
    return np.array(L)


def fastest_falls(x, win=WIN, pct=PCT, cal=CAL):
    L = octave_levels(x)
    n = int(round(win * 100)); t = np.arange(n) * 0.01; t -= t.mean(); kern = t[::-1] / (t ** 2).sum()
    rates = []
    for l in L:
        sl = np.convolve(l, kern, 'valid')
        # (only stretches that start loud enough to fall far: within 45 dB of the band's top)
        st = l[:len(sl)] > l.max() - 45
        rates.append(max(-np.percentile(sl[st], pct), 5.0) if st.sum() > 20 else np.nan)
    rates = np.array(rates)
    ok = ~np.isnan(rates)
    rates[~ok] = np.interp(np.flatnonzero(~ok), np.flatnonzero(ok), rates[ok])
    return CF, rates * cal


if __name__ == '__main__':
    for p in sys.argv[1:]:
        cf, r = fastest_falls(score.load(p))
        print('%-36s ' % p.split('/')[-1][:36] + ' '.join('%d:%.2f' % (c, 60 / v) for c, v in zip(cf, r)))
