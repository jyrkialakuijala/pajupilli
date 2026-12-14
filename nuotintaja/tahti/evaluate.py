"""tahti's judge: found beats against the truth's (quarters), the usual measures (Davies, Degara & Plumbley 2009):

  F      F-measure, a beat right within 70 ms
  CMLt   the share of beats right at the truth's level, each with its neighbour (17.5 % of the beat), anywhere
  AMLt   CMLt's best over the truth's other readings: twice as fast, half (on the odd or the even), off-beat
  tempo  the found median beat length over the truth's (1 right; 2 twice too slow, 0.5 twice too fast)

  python3 evaluate.py [--pieces tune|judge|all] [knob=value ...]
"""
import os, sys, ast, json, time, multiprocessing as mp
import numpy as np
import corpus, beats as B
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'progress')); import progress   # (progress as it goes)

HERE = os.path.dirname(os.path.abspath(__file__))


def fmeasure(est, ref, tol=0.07):
    if len(est) == 0 or len(ref) == 0: return 0.0
    used = np.zeros(len(est), bool); hit = 0
    for r in ref:
        d = np.abs(est - r); d[used] = np.inf
        k = int(np.argmin(d))
        if d[k] <= tol: used[k] = True; hit += 1
    p, q = hit / len(est), hit / len(ref)
    return 0.0 if hit == 0 else 2 * p * q / (p + q)


def cml(est, ref, tol=0.175):
    """The share of the truth's beats matched, each with its previous one too, within tol of the local beat."""
    if len(est) < 2 or len(ref) < 2: return 0.0
    ok = 0
    for i in range(1, len(ref)):
        ibi = ref[i] - ref[i - 1]
        j = int(np.argmin(np.abs(est - ref[i])))
        if abs(est[j] - ref[i]) > tol * ibi or j == 0: continue
        if abs((est[j] - est[j - 1]) - ibi) <= tol * ibi: ok += 1
    return ok / (len(ref) - 1)


def variants(ref, ternary=False):
    mid = (ref[1:] + ref[:-1]) / 2
    dbl = np.sort(np.concatenate([ref, mid]))
    out = [ref, dbl, ref[0::2], ref[1::2], mid]
    if ternary:   # (three to a beat, and a beat of three)
        th = np.sort(np.concatenate([ref, ref[:-1] + (ref[1:] - ref[:-1]) / 3, ref[:-1] + 2 * (ref[1:] - ref[:-1]) / 3]))
        out += [th, ref[0::3], ref[1::3], ref[2::3]]
        # (and the dotted level: a beat of 1.5 or two-thirds of one, on the grid of thirds)
        out += [th[0::2], th[1::2], dbl[0::3], dbl[1::3], dbl[2::3]]
    return out


def judge(est, ref):
    ref = ref[ref > 2.0]; est = est[est > 2.0]   # (the first 2 s: a detector's run-in, as usual)
    r = dict(F=fmeasure(est, ref), CMLt=cml(est, ref))
    r['AMLt'] = max(cml(est, v) for v in variants(ref))
    r['ALLt'] = max(cml(est, v) for v in variants(ref, True))   # (also the ternary levels)
    r['tempo'] = float(np.median(np.diff(est)) / np.median(np.diff(ref))) if len(est) > 2 else np.nan
    return r


FELT = os.environ.get('FELT', '1') == '1'   # (the truth at the time signature's felt beat; 0: the quarters)
VER = {}
if os.path.exists(HERE + '/work/verified.txt'):
    for ln in open(HERE + '/work/verified.txt'):
        if ln.strip(): n, d = ln.split(); VER[n] = float(d)


def one(job):
    name, kw = job
    for k, v in kw.items(): setattr(B, k.upper(), v)
    from scipy.io import wavfile
    fs, x = wavfile.read('%s/%s.wav' % (corpus.OUT, name))
    x = x.astype(np.float64)
    ref = (corpus.felt_beats(name)[0] if FELT else np.loadtxt('%s/%s.beats' % (corpus.OUT, name), ndmin=1)) + VER.get(name, 0.0)   # (the speaking time)
    est = B.beats(x)
    np.savetxt('%s/work/est_%s.txt' % (HERE, name), est, fmt='%.3f')
    return name, judge(est, ref)


if __name__ == '__main__':
    which = 'all'; kw = {}
    a = sys.argv[1:]
    i = 0
    while i < len(a):
        if a[i] == '--pieces': which = a[i + 1]; i += 2; continue
        k, v = a[i].split('=', 1); kw[k] = ast.literal_eval(v); i += 1
    names = [n for n, (_, s) in corpus.PIECES.items() if (which == 'all' or s == which) and n in VER]
    res = progress.pmap(one, [(n, kw) for n in names], label='tahti-' + which,
                       partial=lambda d: 'F %.3f' % np.nanmean([r['F'] for _, r in d.values()]))
    for n, r in res: print('  %-12s F %.3f  CMLt %.3f  AMLt %.3f  ALLt %.3f  tempo %.2f' % (n, r['F'], r['CMLt'], r['AMLt'], r['ALLt'], r['tempo']))
    m = {k: float(np.nanmean([r[k] for _, r in res])) for k in ('F', 'CMLt', 'AMLt', 'ALLt')}
    line = 'tahti %-6s F %.3f  CMLt %.3f  AMLt %.3f  ALLt %.3f  (%d pieces)  %s' % (which, m['F'], m['CMLt'], m['AMLt'], m['ALLt'], len(res), json.dumps(kw))
    print(line)
    with open(HERE + '/work/bench.tsv', 'a') as f: f.write(time.strftime('%m-%d %H:%M ') + line + '\n')
