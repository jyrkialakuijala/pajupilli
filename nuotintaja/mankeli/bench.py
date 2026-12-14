"""mankeli's judge and bench. Against the flat truth (the same performance without its vibrato, corpus.py):

  zr      Zimtohrli of the sound to the flat truth over the untouched's (1 untouched, 0 perfect)
  left    the vibrato left in the sound: rms cents of (track(sound) - track(flat)) over the notes, against the
          untouched's (1 untouched, 0 all gone)
  verr    the vibrato curve's error: rms of (cents - truth) over rms truth, the truth track(vib) - track(flat)
  back    Zimtohrli of rebuild(split(x)) to x over the untouched's distance to the flat truth (small: nothing lost)

  python3 bench.py NAME [knob=value ...] [--inst a,b] [--pieces judge|tune|all] [--save]
"""
import os, sys, ast, json, time, multiprocessing as mp
import numpy as np
from scipy.io import wavfile
from scipy.ndimage import uniform_filter1d
import corpus, mankeli
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'progress')); import progress   # (progress as it goes)

sys.path.insert(0, '/home/jyrki/zimtohrli/build/lib.linux-x86_64-cpython-314')
HERE = os.path.dirname(os.path.abspath(__file__))
C = corpus.OUT
_Z = None


def load(p):
    fs, x = wavfile.read(p); assert fs == 48000
    x = x.astype(np.float64) / (32768 if x.dtype == np.int16 else 1)
    return x if x.ndim == 2 else np.stack([x, x], 1)


def zdist(a, b):
    global _Z
    if _Z is None:
        import pyohrli
        _Z = pyohrli.Pyohrli()
    a, b = mankeli.mono(a), mankeli.mono(b)
    b = b * np.sqrt((a ** 2).mean() / max((b ** 2).mean(), 1e-20))
    return float(_Z.distance(np.clip(a, -1, 1).astype(np.float32), np.clip(b, -1, 1).astype(np.float32)))


def cents(x):
    f0, v = mankeli.track(x)
    return np.where(v & np.isfinite(f0), 1200 * np.log2(np.where(np.isfinite(f0), f0, 440) / 440), np.nan)


def judge(vib, flat, sound, v, back):
    r = {}
    z0 = zdist(flat, vib)
    if z0 == 0:   # (no vibrato played: the split must leave it alone; harm: its distance, x1000)
        return dict(zr=np.nan, left=np.nan, leftS=np.nan, verr=np.nan, back=np.nan, harm=1000 * zdist(vib, sound))
    r['zr'] = zdist(flat, sound) / z0
    cf, cv, cs = cents(flat), cents(vib), cents(sound)
    n = min(len(cf), len(cv), len(cs), len(v['cents']))
    tru = (cv - cf)[:n]
    ok = np.isfinite(tru) & (np.abs(tru) < 100) & np.isfinite(cs[:n]) & (np.abs((cs - cf)[:n]) < 100)
    # (not where either performance's pitch is moving between notes: 40 cents off its own 0.2 s median)
    from scipy.ndimage import median_filter
    for cc in (cf, cv):
        q = np.where(np.isfinite(cc), cc, -9999.0)[:n]
        ok &= np.abs(q - median_filter(q, 41, mode='nearest')) < 40
    # (the notes' inner frames: their first and last 50 ms are glides, not vibrato)
    inner = np.zeros(n, bool)
    for a, b in v['notes']: inner[a + 10:max(a + 10, b - 10)] = True
    ok &= inner[:n]
    if ok.sum() < 20: r['left'] = r['verr'] = np.nan
    else:
        # (the vibrato's band only: each curve less its 0.4 s mean within the note; the flat performance's centre
        # sits a few cents off the vibrato's, an offset, not vibrato)
        def hp(d):
            out = np.full(n, np.nan)
            for a, b in v['notes']:
                a, b = a + 10, min(n, b - 10)
                if b - a < 20: continue
                m = ok[a:b]
                if m.sum() < 20: continue
                x = np.where(m, d[a:b], np.interp(np.arange(b - a), np.flatnonzero(m), d[a:b][m]))
                out[a:b] = np.where(m, x - uniform_filter1d(x, 80, mode='nearest'), np.nan)
            return out
        T, L, E = hp(tru), hp((cs - cf)[:n]), hp(v['cents'][:n] - tru)
        g = np.isfinite(T) & np.isfinite(L) & np.isfinite(E)
        rt = np.sqrt((T[g] ** 2).mean())
        r['left'] = float(np.sqrt((L[g] ** 2).mean()) / rt)
        # (short notes alone: under 0.6 s by the tracker's notes)
        sh = np.zeros(n, bool)
        for a, b in v['notes']:
            if b - a < 120: sh[a:min(b, n)] = True
        gs = g & sh
        r['leftS'] = float(np.sqrt((L[gs] ** 2).mean()) / np.sqrt((T[gs] ** 2).mean())) if gs.sum() > 20 else np.nan
        r['verr'] = float(np.sqrt((E[g] ** 2).mean()) / rt)
        r['depth'] = float(rt)
    r['back'] = zdist(vib, back) / z0
    return r


def one(job):
    name, kw, inst, p, save = job
    vib, flat = load('%s/%s_%s_vib.wav' % (C, inst, p)), load('%s/%s_%s_flat.wav' % (C, inst, p))
    mankeli.INST = inst
    sound, v = mankeli.split(vib, **kw)
    back = mankeli.rebuild(sound, v)
    if save:
        d = '%s/work/out/%s' % (HERE, name); os.makedirs(d, exist_ok=True)
        wavfile.write('%s/%s_%s_sound.wav' % (d, inst, p), 48000, sound.astype(np.float32))
        np.savez('%s/%s_%s_vibrato.npz' % (d, inst, p), cents=v['cents'], centre=v['centre'])
    return inst, p, judge(vib, flat, sound, v, back)


def run(name, kw, insts=None, which='judge', save=False):
    insts = insts or list(corpus.INST)
    jobs = [(name, kw, i, p, save) for i in insts for p, s in corpus.pieces(i).items() if which == 'all' or s == which]
    res = progress.pmap(one, jobs, label='mankeli-' + name, partial=lambda d: 'zr %.4f' % np.mean([r['zr'] for _, _, r in d.values()]))
    keys = ['zr', 'left', 'leftS', 'verr', 'back']
    harm = [r['harm'] for _, _, r in res if 'harm' in r]
    for inst, p, r in res:
        if 'harm' in r:
            print('  %-11s %-10s no vibrato played: harm %.3f' % (inst, p, r['harm'])); continue
        print('  %-11s %-10s depth %5.1f c  ' % (inst, p, r.get('depth', np.nan)) + '  '.join('%s %.3f' % (k, r[k]) for k in keys), flush=True)
    m = {k: float(np.nanmean([r[k] for _, _, r in res])) for k in keys}
    per = {}
    for inst, p, r in res:
        if 'harm' not in r: per.setdefault(inst, []).append(r['zr'])
    line = '%-14s zr %.4f  left %.3f  leftS %.3f  verr %.3f  back %.3f  harm %.3f   %s  %s' % (name, m['zr'], m['left'], m['leftS'], m['verr'], m['back'], np.mean(harm) if harm else 0,
                                                                   ' '.join('%s:%.2f' % (k, np.mean(v)) for k, v in per.items()), json.dumps(kw))
    print(line, flush=True)
    with open(HERE + '/work/bench.tsv', 'a') as f: f.write(time.strftime('%m-%d %H:%M ') + line + '\n')
    return m


if __name__ == '__main__':
    a = sys.argv[1:]; kw = {}; insts = None; which = 'judge'; save = False; pos = []
    i = 0
    while i < len(a):
        if a[i] == '--inst': insts = a[i + 1].split(','); i += 2; continue
        if a[i] == '--pieces': which = a[i + 1]; i += 2; continue
        if a[i] == '--save': save = True; i += 1; continue
        if '=' in a[i]:
            k, v = a[i].split('=', 1)
            kw[k] = ast.literal_eval(v)
        else: pos.append(a[i])
        i += 1
    run(pos[0], kw, insts, which, save)
