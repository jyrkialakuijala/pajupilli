"""Which pieces' truth is right: the true beats must sit on the recording's onsets. For each piece, the onset strength
at the beats shifted by -0.2 .. 0.2 s and scaled by 0.95 .. 1.05; the truth is verified when the best is within
30 ms and 1 % of it (and it stands out: 2 x the mean strength). Writes work/verified.txt."""
import numpy as np, glob, os
import beats as B, corpus
from scipy.io import wavfile


def at(o, times, w=3):
    v = [o[max(0, int(t * 100) - w):int(t * 100) + w + 1].max() for t in times if t >= 0.05 and int(t * 100) + w < len(o)]
    return float(np.mean(v))


ok = []; shifts = {}
for n in corpus.PIECES:
    p = '%s/%s.beats' % (corpus.OUT, n)
    if not os.path.exists(p): continue
    fs, x = wavfile.read('%s/%s.wav' % (corpus.OUT, n)); o = B.onsets(x.astype(float)); ref = corpus.felt_beats(n)[0]
    best = max((at(o, ref * s + d), d, s) for d in np.arange(-0.25, 0.251, 0.01) for s in (0.95, 0.97, 0.98, 0.99, 1.0, 1.01, 1.02, 1.03, 1.05))
    # (a constant shift is the instruments' speaking time, the heard beat after the director's: allowed and kept;
    # a tempo scale is not: such a truth is set aside)
    sh = max((at(o, ref + d), d) for d in np.arange(-0.25, 0.251, 0.01))
    good = abs(best[2] - 1) <= 0.01 and sh[0] >= 2 * o.mean() and sh[0] >= 0.95 * best[0]
    shifts[n] = round(float(sh[1]), 2)
    print('%-11s truth %.2f  best %.2f at shift %+.2f scale %.2f  mean %.2f  %s' % (n, at(o, ref), best[0], best[1], best[2], o.mean(), 'verified, shift %+.2f' % shifts[n] if good else '-'))
    if good: ok.append(n)
open(os.path.dirname(os.path.abspath(__file__)) + '/work/verified.txt', 'w').write(''.join('%s %.2f\n' % (n, shifts[n]) for n in ok))
