"""The room's power kernel per band, fitted on the exact pairs: W_b(t) = sum_k h_b(k) D_b(t - k) (k = 0 .. 300 frames
of 10 ms), non-negative least squares over the tuning pieces of one room. What a power-domain model of the room can be
at best; its steady share sum(h) - h(0) and its decay."""
import sys, numpy as np
from scipy.optimize import nnls
import score, bench

K = 200
def design(d, k=K):
    n = len(d); A = np.zeros((n, k))
    for j in range(k): A[j:, j] = d[:n - j]
    return A

def fit(room, sel='tune', step=4):
    ps = [q for q in bench.pairs(sel, [room])]
    Ds = [score.bands(score.load(q[2])) for q in ps]; Ws = [score.bands(score.load(q[3])) for q in ps]
    H = []
    for b in range(0, 60, step):
        A = np.vstack([design(D[b]) for D in Ds]); y = np.concatenate([W[b][:len(D[b])] for D, W in zip(Ds, Ws)])
        s = y.max(); h, _ = nnls(A / s, y / s, maxiter=2000); H.append(h)
    return np.array(H)

if __name__ == '__main__':
    room = sys.argv[1]
    H = fit(room); np.save('work/kernel_%s.npy' % room, H)
    cb = np.sqrt(score.EDGES[:-1] * score.EDGES[1:])[::4]
    for c, h in zip(cb, H):
        tail = h[1:]; e = np.cumsum(tail[::-1])[::-1]; L = 10 * np.log10(e / e[0] + 1e-12)
        t20 = np.argmax(L < -20) * 0.01 if (L < -20).any() else np.nan
        print('%6.0f Hz  h0 %.2f  steady share %5.2f (%+.1f dB)  first 50 ms %.2f  RT from -20 dB %.2f s' % (c, h[0], tail.sum() / max(h[0], 1e-9), 10 * np.log10(1 + tail.sum() / max(h[0], 1e-9)), tail[:5].sum() / max(tail.sum(), 1e-9), 3 * t20))
