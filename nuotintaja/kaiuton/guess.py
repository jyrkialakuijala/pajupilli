"""Proposal 94: what the blind readings (blind.py) are worth. Over every method and pair the bench has judged
(work/rows_TRUTH.jsonl), each truth reading (zr, tail, sus) against the blind ones: their rank correlations, and a
linear guess from all blind readings together, its error judged leaving each method out in turn (the guess must
hold for a method it has not seen). Then the guess for a recording's outputs.

  python3 guess.py                         the table
  python3 guess.py WET OUT...              the guessed zr, tail and sus of each output of the recording WET
"""
import os, sys, json
import numpy as np
from scipy.stats import spearmanr

HERE = os.path.dirname(os.path.abspath(__file__))
B = ['bfall', 'bsteady', 'bdecay', 'bcons']
T = ['zr', 'tail', 'sus', 'susA']


def rows(truth=None):
    truth = truth or os.environ.get('TRUTH', 'early')
    seen = {}
    for l in open('%s/work/rows_%s.jsonl' % (HERE, truth)):
        r = json.loads(l)
        seen[(r['name'], r['kw'], r['piece'], r['room'])] = r          # (the latest run of each)
    return list(seen.values())


def design(R):
    return np.column_stack([np.ones(len(R))] + [[r[b] for r in R] for b in B])


def fit(R, t):
    X = design(R); y = np.array([r[t] for r in R])
    return np.linalg.lstsq(X, y, rcond=None)[0]


def table():
    R = rows()
    meths = sorted({r['name'] for r in R})
    print('%d rows, %d methods' % (len(R), len(meths)))
    for t in T:
        y = np.array([r[t] for r in R])
        cs = ['%s %+.2f' % (b, spearmanr([r[b] for r in R], y)[0]) for b in B]
        # leave one method out
        err = []; err0 = []
        for m in meths:
            tr = [r for r in R if r['name'] != m]; te = [r for r in R if r['name'] == m]
            w = fit(tr, t); p = design(te) @ w
            yt = np.array([r[t] for r in te])
            err.append((p.mean() - yt.mean()) ** 2); err0.append((np.mean([r[t] for r in tr]) - yt.mean()) ** 2)
        # the methods' means: guessed against true
        mp, mt = [], []
        for m in meths:
            tr = [r for r in R if r['name'] != m]; te = [r for r in R if r['name'] == m]
            mp.append((design(te) @ fit(tr, t)).mean()); mt.append(np.mean([r[t] for r in te]))
        print('%-5s rank corr. per pair: %s | per method, left out: rms error %.3f (no guess %.3f), rank corr. %+.2f'
              % (t, '  '.join(cs), np.sqrt(np.mean(err)), np.sqrt(np.mean(err0)), spearmanr(mp, mt)[0]))


if __name__ == '__main__':
    if len(sys.argv) == 1:
        table()
    else:
        import score, blind
        R = rows(); W = {t: fit(R, t) for t in T}
        w = score.load(sys.argv[1])
        for p in sys.argv[2:]:
            b = blind.read(w, score.load(p))
            x = np.array([1] + [b[k] for k in B])
            print('%-40s ' % os.path.basename(p) + '  '.join('%s %.3f' % kv for kv in b.items()) + '   guessed: ' +
                  '  '.join('%s %.3f' % (t, x @ W[t]) for t in T))
