"""The transcriber's library: each instrument's every key alone (0.8 s at velocity 80, 1.5 s apart), rendered as the
round trip renders; per key an attack template (the first 50 ms from the note's rise) and a sustain one
(100-400 ms), unit sums, and the note's level.

  python3 lib.py          renders and writes work/lib.npz
"""
import os, sys, multiprocessing as mp
import numpy as np
import common, score

GAP, DUR, VEL, LEAD = 1.5, 0.8, 80, 1.0
ATT = (0, 5)
SUS = (10, 40)


STAGES = [(0, 5), (5, 15), (15, 45), (45, 90)]     # (frames from the rise: attack, early, held, late)
VELS = [40, 80, 115]


def build(job):
    name, vel = job
    prog, lo, hi = common.INST[name]
    keys = list(range(lo, hi + 1))
    notes = [dict(t=LEAD + GAP * i, dur=DUR, key=k, vel=vel, part=name) for i, k in enumerate(keys)]
    xml = '%s/lib_%s_v%d.musicxml' % (common.WORK, name, vel)
    score.write_xml(notes, {name: prog}, xml)
    wav = common.render(xml, '%s/lib_%s_v%d.wav' % (common.WORK, name, vel), secs=LEAD + GAP * len(keys) + 1)
    S = common.spec(common.load(wav))
    e = S.sum(0)
    T, lev, ok = [], [], []
    for i, k in enumerate(keys):
        t0 = int((LEAD + GAP * i) * 100)
        w = e[max(0, t0 - 30):t0 + 40]
        if w.max() <= 0: continue
        on = max(0, t0 - 30) + int(np.flatnonzero(w > 0.1 * w.max())[0])
        cols = []
        for a, b in STAGES:
            c = S[:, on + a:on + b].mean(1); cols.append(c / max(c.sum(), 1e-12))
        T.append(cols); lev.append(float(S[:, on + 15:on + 45].mean(1).sum())); ok.append(k)
    return name, vel, np.array(ok), np.array(T), np.array(lev)


def load():
    f = np.load(common.WORK + '/lib2.npz', allow_pickle=True)
    return f['lib'].item()


if __name__ == '__main__':
    names = sys.argv[1:] or list(common.INST)
    jobs = [(n, v) for n in names for v in VELS]
    with mp.Pool(min(16, len(jobs))) as pool:
        res = pool.map(build, jobs)
    lib = {}
    for name, vel, keys, T, lev in res:
        d = lib.setdefault(name, dict(keys=None, tpl={}, levs={}))
        d['tpl'][vel] = (keys, T); d['levs'][vel] = (keys, lev)
    for name, d in lib.items():
        # the keys every velocity has; tpl: (keys, vels, stages, bands); lev: (keys, vels)
        ks = sorted(set.intersection(*[set(d['tpl'][v][0].tolist()) for v in VELS]))
        tp = np.zeros((len(ks), len(VELS), len(STAGES), common.NB)); lv = np.zeros((len(ks), len(VELS)))
        for vi, v in enumerate(VELS):
            kk, T = d['tpl'][v]; _, L = d['levs'][v]; ix = {int(k): j for j, k in enumerate(kk)}
            for j, k in enumerate(ks): tp[j, vi] = T[ix[k]]; lv[j, vi] = L[ix[k]]
        lib[name] = dict(keys=np.array(ks), tpl=tp, lev=lv, vels=np.array(VELS))
        print('%-12s %d keys  level at 40/80/115: %.0f %.0f %.0f (median)' % ((name, len(ks)) + tuple(np.median(lv, 0))), flush=True)
    np.savez(common.WORK + '/lib2.npz', lib=np.array(lib, dtype=object))
