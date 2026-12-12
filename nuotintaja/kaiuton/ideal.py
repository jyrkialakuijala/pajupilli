"""The ceiling of a mask method: each STFT bin's gain from the truth itself, sqrt(min(D / W, 1)) (the ideal ratio mask);
and the dry truth itself (zr 0). What any gain on the heard spectrum could at best do."""
import numpy as np, sys
from scipy.signal import stft, istft
import score, bench

def ideal(x, dry, nfft=2048, hop=256, smooth=1):
    _, _, X = stft(x.T, 48000, nperseg=nfft, noverlap=nfft - hop)
    _, _, Dd = stft(dry.T, 48000, nperseg=nfft, noverlap=nfft - hop)
    W = (np.abs(X) ** 2).sum(0); D = (np.abs(Dd) ** 2).sum(0)
    G = np.sqrt(np.minimum(D / (W + 1e-30), 1))
    _, y = istft(X * G[None], 48000, nperseg=nfft, noverlap=nfft - hop)
    return y.T[:len(x)]

if __name__ == '__main__':
    ps = bench.pairs(); z = bench.zwet(ps); out = []
    for p, r, d, w in ps:
        x, dd = score.load(w), score.load(d)
        out.append(score.truth(dd, x, ideal(x, dd), z['%s_%s' % (p, r)]))
        print(p, r, ' '.join('%s %.3f' % kv for kv in out[-1].items()), flush=True)
    print('ideal mask: ' + ' '.join('%s %.3f' % (k, np.mean([o[k] for o in out])) for k in out[0]))
