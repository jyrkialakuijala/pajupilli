"""A measurement, not the method (README, "The aim: one inverse of one forward model"): a learned transcriber's notes
as kuulija's proposals, pajupilli's library as the judge (README, "Learned front ends,
our forward model as the judge").

The seed (YourMT3+ here: work/mt3/mid/CASE.mid) gives each note's time, length and key; its instrument labels are
only GM classes. Every seed note is offered to each candidate instrument that has the key; the activations are refitted
inside those supports only (kuulija.explain's fit), and each seed note goes to the instrument whose copy explains most
of it (the misfit's rise without it, per unit of mass). Then kuulija.prune drops the notes that explain too little
(the seed's false notes), instruments holding under DROP of the notes' mass are dropped and the rest assigned again,
and velocities are read from the held level as in kuulija.notes_from.

  python3 seeded.py CANDS [CASES_DIR] [FILTER]   CANDS: known | chosen | mt3class | union
  K_MDL=1: the code length judges instead of K_SEEDPRUNE (0: no pruning); K_SEEDTAG names the result file
"""
import sys, os, glob, json, numpy as np
import common, score, vertaa, kuulija, lib as L
import mt3score

sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'progress')); import progress

PRUNE = float(os.environ.get('K_SEEDPRUNE', str(kuulija.PRUNE)))  # (the seed's notes kept with this gain)
PAD = kuulija.PAD
FR = common.FS / common.HOP                                       # (frames per second)


def gm_class_insts(progs):
    """Our instruments in the GM classes (program // 8) of these programs: a seed's class labels widened to every
    library instrument that may have played it."""
    cl = {p // 8 for p in progs}
    return sorted(n for n, (p, lo, hi) in common.INST.items() if p // 8 in cl)


def fit(V, W, meta, notes, iters=60):
    """kuulija.explain's refit, returning H as well: the activations allowed only inside the notes' supports."""
    T = V.shape[1]
    M, spans = kuulija._support(meta, notes, T)
    mass = V.sum(0) + 1e-9
    H = M * (mass / max(M.sum(0).max(), 1))[None, :] + 0.0
    for _ in range(iters):
        R = V / (W @ H + 1e-9)
        H *= (W.T @ R) / (1.0 + kuulija.LAMBDA)
    return H, spans


def gains(V, W, H, spans):
    P = W @ H + 1e-9
    g = []
    for cs, a, b in spans:
        if not cs or b <= a: g.append(-np.inf); continue
        Va = V[:, a:b]; Pa = P[:, a:b]; Pb = Pa - W[:, cs] @ H[cs, a:b] + 1e-9
        e1 = (Va * np.log((Va + 1e-9) / Pa) - Va + Pa).sum(); e0 = (Va * np.log((Va + 1e-9) / Pb) - Va + Pb).sum()
        g.append(float((e0 - e1) / (Va.sum() + 1e-9)))
    return np.array(g)


def assign(V, lib, seed, insts):
    """Each seed note to the instrument (of insts, having its key) that explains most of it; seed notes no candidate
    can play dropped. Returns the notes (with their gains) and the dictionary."""
    W, meta = kuulija._dict(lib, insts)
    have = {(n, k) for n, k, _, _ in meta}
    cand, owner = [], []
    for i, q in enumerate(seed):
        for n in insts:
            if (n, q['key']) in have: cand.append(dict(q, part=n)); owner.append(i)
    if not cand: return [], W, meta
    H, spans = fit(V, W, meta, cand)
    g = gains(V, W, H, spans)
    best = {}
    for j, i in enumerate(owner):
        if i not in best or g[j] > g[best[i]]: best[i] = j
    return [dict(cand[j], gain=float(g[j])) for i, j in sorted(best.items())], W, meta


def velocities(V, W, meta, lib, notes):
    """The held level of each note's activation (its columns summed, 150-450 ms into it) as velocity."""
    H, spans = fit(V, W, meta, notes)
    out = []
    for q, (cs, a, b) in zip(notes, spans):
        tot = H[cs].sum(0)
        t0 = min(a + PAD, b - 1); L_ = b - PAD - t0
        lo = t0 + min(15, max(L_, 1) // 2); hi = t0 + max(min(45, L_), min(15, max(L_, 1) // 2) + 1)
        held = float(tot[lo:max(hi, lo + 1)].mean()) if hi > lo else float(tot[t0:b].mean())
        out.append(dict(q, vel=kuulija.velocity(lib, q['part'], q['key'], held), mass=float(tot[t0:b].sum())))
    return out


def transcribe(x, seed, insts, lib=None, known=False):
    return transcribe_V(common.spec(x), seed, insts, lib, known)


def transcribe_V(V, seed, insts, lib=None, known=False):
    """(V: the spectrogram) -> (notes, {part: program}); programs of instruments outside common.INST as 0."""
    lib = lib or L.load()
    for _ in range(3):
        notes, W, meta = assign(V, lib, seed, insts)
        if kuulija.MDL and notes: notes, _ = kuulija.prune_mdl(V, W, meta, notes)
        elif PRUNE > 0 and notes: notes = kuulija.prune(V, W, meta, notes, thr=PRUNE)
        if not notes: break
        notes = velocities(V, W, meta, lib, notes)
        if known or len(insts) == 1: break
        m = {n: sum(q['mass'] for q in notes if q['part'] == n) for n in insts}
        tot = sum(m.values()) + 1e-12
        keep = [n for n in insts if m[n] / tot >= kuulija.DROP] or [max(m, key=m.get)]
        if keep == insts: break
        insts = keep
    for q in notes:
        for k in ('gain', 'mass', 'peak'): q.pop(k, None)
    return sorted(notes, key=lambda q: (q['t'], q['key'])), {n: common.INST.get(n, (0,))[0] for n in insts}


def one(job):
    d, how = job
    name = os.path.basename(d.rstrip('/'))
    mid = '%s/%s.mid' % (mt3score.MT3, name)
    r = json.load(open(d + '/result.json'))
    seed, sp = mt3score.notes_of(mid)
    if how == 'known': insts = sorted(r['truth'])
    elif how == 'chosen': insts = sorted(r['chosen'])
    elif how == 'mt3class': insts = gm_class_insts(sp.values()) or sorted(r['chosen'])
    else: insts = sorted(set(r['chosen']) | set(gm_class_insts(sp.values())))
    ref, rp = score.read_xml(d + '/truth.musicxml')
    est, ep = transcribe(common.load(d + '/truth.wav'), seed, insts, known=(how == 'known'))
    return dict(name=name, seeded=vertaa.compare(ref, rp, est, ep), mt3=vertaa.compare(ref, rp, seed, sp), blind=r['blind'],
                known=r['known'], cands=insts, chosen=sorted(ep), truth=r['truth'], est=est)


def partial(done):
    return 'F seeded %.3f, mt3 %.3f, kuulija %.3f' % tuple(np.mean([d[k]['F'] for d in done.values()]) for k in ('seeded', 'mt3', 'blind'))


if __name__ == '__main__':
    how = sys.argv[1]
    cases = sys.argv[2] if len(sys.argv) > 2 else common.WORK + '/cases'
    ds = [d for d in sorted(glob.glob(cases + '/*/')) if os.path.exists('%s/%s.mid' % (mt3score.MT3, os.path.basename(d.rstrip('/'))))]
    if len(sys.argv) > 3: ds = [d for d in ds if sys.argv[3] in d]
    rows = progress.pmap(one, [(d, how) for d in ds], int(os.environ.get('K_PROCS', '2')), label='seeded-' + how, partial=partial)
    tag = os.environ.get('K_SEEDTAG', '')                     # (a variant's name for its result file)
    json.dump(rows, open('%s/mt3/seeded_%s%s.json' % (common.WORK, how, tag), 'w'))
    keys = ('K', 'F', 'P', 'R', 'Foff', 'inst', 'fam', 'vel')
    print('%-18s %s' % ('', ' '.join('%5s' % k for k in keys)))
    for grp in ('single', 'combo2', 'combo3', 'combo5', 'piano', ''):
        g = [r for r in rows if r['name'].startswith(grp)]
        if not g: continue
        print('mean %s (%d)' % (grp or 'all', len(g)))
        for src in ('seeded', 'mt3', 'blind', 'known'):
            print('  %-16s %s' % (src, ' '.join('%5.2f' % np.mean([r[src].get(k, np.nan) for r in g]) for k in keys)))
