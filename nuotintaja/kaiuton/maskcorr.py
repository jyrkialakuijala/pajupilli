"""How a method's gain over the heard spectrogram follows the ideal one: the correlation over cells of the output's
level change (out/wet, dB) with the truth's (dry/wet, dB), in the sixth-octave bands, cells within 50 dB of the top."""
import sys, numpy as np, score, methods, oracle, ast
def corr(d, w, y):
    D, W, Y = score.bands(d), score.bands(w), score.bands(y)
    n = min(D.shape[1], W.shape[1], Y.shape[1]); D, W, Y = D[:, :n], W[:, :n], Y[:, :n]
    Lw = 10 * np.log10(W + 1e-20); m = Lw > Lw.max() - 50
    gi = np.clip(10 * np.log10(D + 1e-20) - Lw, -30, 0)[m]; gy = np.clip(10 * np.log10(Y + 1e-20) - Lw, -30, 0)[m]
    return np.corrcoef(gi, gy)[0, 1], gi.mean(), gy.mean()
if __name__ == '__main__':
    piece, room, meth = sys.argv[1:4]; kw = {k: ast.literal_eval(v) for k, v in (a.split('=') for a in sys.argv[4:])}
    import inspect, os
    if 'rt' in inspect.signature(methods.METHODS[meth]).parameters and kw.get('rt', 'oracle') == 'oracle': kw['rt'] = oracle.rt(room)
    d = score.load('work/corpus/%s_%s_%s.wav' % (piece, room, os.environ.get('TRUTH', 'early'))); w = score.load('work/corpus/%s_%s_wet.wav' % (piece, room))
    y = methods.METHODS[meth](w, **kw)
    print('%s %s %s %s  corr %.3f  ideal mean gain %.1f dB  method %.1f dB' % (piece, room, meth, kw if len(str(kw)) < 60 else '', *corr(d, w, y)))
