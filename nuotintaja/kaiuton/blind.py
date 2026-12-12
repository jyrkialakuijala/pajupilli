"""kaiuton's blind readings: how well the room was taken off, from the recording and the output alone (no truth).
On the test set they are set against the truth's readings (guess.py) to tell what they are worth.

  bfall   the output's fastest falls over the recording's (octave bands, 0.2 s windows, the median of the ratios):
          1 nothing taken; higher, the tails shortened
  bsteady the held cells of the recording (steady for 300 ms, loud) against its attacks (rising 6 dB in 50 ms):
          the output's change there less its change at the attacks (dB); 0 the held notes spared, under 0 taken
  bdecay  the cells where the recording falls at least at half the room's rate for 100 ms (the tails): the output's
          change there less its change at the attacks (dB); 0 nothing taken, the lower the more
  bcons   the room put back: the output with a one-pole tail at the recording's own decay (room.py) and the level
          fitted per band, against the recording (log-spectral distance over the cells within 50 dB of the top);
          a method that took the held notes cannot put them back

  python3 blind.py WET OUT...
"""
import sys
import numpy as np
import score, room


def _cells(Lw):
    top = Lw.max()
    loud = (Lw > Lw.max(1, keepdims=True) - 30) & (Lw > top - 55)
    held = score.steady(10 ** (Lw / 10))
    held &= loud
    att = np.zeros_like(loud); att[:, 5:] = Lw[:, 5:] - Lw[:, :-5] > 6; att &= loud
    return loud, held, att


def _band_rates(x):
    cf, r = room.fastest_falls(x)
    cb = np.sqrt(score.EDGES[:-1] * score.EDGES[1:])
    return np.interp(np.log(cb), np.log(cf), r)


def read(wet, out, rates=None):
    W, Y = score.bands(wet), score.bands(out)
    n = min(W.shape[1], Y.shape[1]); W, Y = W[:, :n], Y[:, :n]
    Lw, Ly = 10 * np.log10(W + 1e-20), 10 * np.log10(Y + 1e-20)
    loud, held, att = _cells(Lw)
    r = {}
    _, a = room.fastest_falls(wet, win=0.2); _, b = room.fastest_falls(out, win=0.2)
    r['bfall'] = float(np.median(b / a))
    gA = (Ly - Lw)[att].mean() if att.any() else 0.0
    r['bsteady'] = float((Ly - Lw)[held].mean() - gA) if held.any() else 0.0
    rate = _band_rates(wet) if rates is None else rates          # dB/s per band
    fall = np.zeros_like(loud); k = 10
    fall[:, k:] = (Lw[:, :-k] - Lw[:, k:]) > 0.5 * rate[:, None] * 0.1
    fall &= Lw > Lw.max() - 55
    r['bdecay'] = float(10 * np.log10(Y[fall].sum() / max(W[fall].sum(), 1e-20)) - gA) if fall.any() else 0.0
    # the room put back
    aa = 10 ** (-rate * 0.01 / 10)
    R = np.zeros_like(Y); acc = np.zeros(Y.shape[0])
    for t in range(n):
        R[:, t] = acc; acc = aa * (acc + Y[:, t])
    m = Lw > Lw.max() - 50
    best = None
    for c in np.geomspace(0.01, 3, 25):                            # (one level for every band: k and the gain)
        E = Y + c * R
        gl = np.median((Lw - 10 * np.log10(E + 1e-20))[m])
        e = np.sqrt((((Lw - 10 * np.log10(E + 1e-20) - gl))[m] ** 2).mean())
        if best is None or e < best: best = e
    r['bcons'] = float(best)
    return r


if __name__ == '__main__':
    w = score.load(sys.argv[1])
    for p in [sys.argv[1]] + sys.argv[2:]:
        print('%-36s ' % p.split('/')[-1][:36] + '  '.join('%s %.3f' % kv for kv in read(w, score.load(p)).items()))
