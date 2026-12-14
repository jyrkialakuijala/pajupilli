"""kuulija ("the listener"): a wav to notes, by the library's templates.

1. The spectrogram (common.spec: 1/3 semitone bands, magnitudes, 10 ms).
2. The instruments: every instrument's attack and sustain templates together in one dictionary; the activations by
   KL-divergence NMF with the templates fixed and an L1 pull; each instrument's share of the activation. Those over
   SHARE (at most MAXI) are kept, and the activations fitted again with them alone.
3. The notes, per instrument and key: an onset at a peak of the attack activation, or where the key's whole
   activation rises from quiet; the note held while its activation stays over OFF of its peak; its velocity from
   its level against the library's at velocity 80.
"""
import os
import numpy as np
from scipy.ndimage import maximum_filter1d, uniform_filter1d
import common, lib as L

ITERS = 120
LAMBDA = float(os.environ.get('K_LAMBDA', '0.02'))   # (the L1 pull, per unit of the frame's mass)
SHARE = float(os.environ.get('K_SHARE', '0.08'))     # (an instrument kept with this share of the activation)
MAXI = int(os.environ.get('K_MAXI', '6'))
ON = float(os.environ.get('K_ON', '0.04'))          # (an attack peak over this share of the loudest frame's mass)
RISE = float(os.environ.get('K_RISE', '0.06'))      # (a key's activation rising over this share from under half of it)
OFF = float(os.environ.get('K_OFF', '0.6'))         # (a note ends when its activation falls under this of its peak)
ABS = float(os.environ.get('K_ABS', '0.03'))        # (a key active over this share of the loud frame's mass)
DOM = float(os.environ.get('K_DOM', '0.25'))        # (and over this share of the loudest key's at that frame)
DIP = float(os.environ.get('K_DIP', '0.7'))         # (a re-attack after the activation dipped under this)
GAP = 3
NEIGH = float(os.environ.get('K_NEIGH', '1.0'))     # (a note dropped beside one this much stronger: mass x NEIGH over it)
NEIGHK = 2
HARM = float(os.environ.get('K_HARM', '0.3'))
BACK = 15
NEIGHT = float(os.environ.get('K_NEIGHT', '0.12'))
MINDUR = 0.06
GAIN = float(os.environ.get('K_GAIN', '0.02'))      # (an instrument added when it lowers the misfit by this share)
CANDS = 8
DROP = float(os.environ.get('K_DROP', '0.12'))
CHOOSEFULL = os.environ.get('K_CHOOSEFULL', '0') == '1'
DBPV = 0.4                                          # (dB per velocity step)
PRUNE = float(os.environ.get('K_PRUNE', '0.7'))       # (a note kept when taking it out raises the notes-only misfit by this of its mass)
NOTESEL = os.environ.get('K_NOTESEL', '0') == '1'   # (instruments chosen by the notes-only misfit)
MDL = os.environ.get('K_MDL', '0') == '1'         # (notes and instruments kept by their code length, not PRUNE/DROP)
MDLSCALE = float(os.environ.get('K_MDLSCALE', '1'))  # (times the measured counts per unit of V: 1 = as measured)
MDLINFL = os.environ.get('K_MDLINFL', '0') == '1'   # (counts divided by the residual's correlation inflation: off, see counts)
NLEN, NVEL = 16, 16                                 # (a note's length and velocity, each one of this many classes)
PAD = 3                                             # (frames a note's support reaches before and after it)
# the body's print (bodyprint.py) in the choice: z, each instrument's print correlation as a z-score over the
# library; the shares weighted by exp(BODY1 z) before ordering, the misfit gain a candidate needs by exp(-BODY2 z)
BODY1 = float(os.environ.get('K_BODY1', '2'))   # (2: kierros 54 cases F 0.481 -> 0.515, z 0.0192 -> 0.0172, 2026-12-14)
BODY2 = float(os.environ.get('K_BODY2', '0'))


def _dict(lib, names, full=True):
    """Columns: every key's templates (full: 3 velocities x 4 stages; else velocity 80's attack and held stage).
    meta: (instrument, key, stage, velocity index)."""
    cols, meta = [], []
    for n in names:
        d = lib[n]
        vis = range(len(d['vels'])) if full else [list(d['vels']).index(80)]
        sts = range(d['tpl'].shape[2]) if full else [0, 2]
        for j, k in enumerate(d['keys']):
            for vi in vis:
                for st in sts:
                    cols.append(d['tpl'][j, vi, st]); meta.append((n, int(k), st, vi))
    return np.array(cols).T, meta


def velocity(lib, n, k, level):
    """The velocity whose library held level is this (log-interpolated over the library's velocities)."""
    d = lib[n]; j = int(np.flatnonzero(d['keys'] == k)[0]); lv = np.log(np.maximum(d['lev'][j], 1e-9)); v = d['vels']
    if lv[-1] - lv[0] < 0.1: return 80.0                       # (no velocity: the organ)
    o = np.argsort(lv)
    x = np.log(max(level, 1e-9))
    # (beyond the ends: extended by the nearest segment's slope)
    if x <= lv[o][0]: a, b = o[0], o[1]
    elif x >= lv[o][-1]: a, b = o[-2], o[-1]
    else:
        i = np.searchsorted(lv[o], x); a, b = o[i - 1], o[i]
    return float(np.clip(v[a] + (x - lv[a]) * (v[b] - v[a]) / max(lv[b] - lv[a], 1e-9), 10, 127))


def nmf(V, W, iters=ITERS, lam=LAMBDA):
    """H >= 0 for V ~ W H (KL), W fixed (unit column sums)."""
    T = V.shape[1]
    mass = V.sum(0) + 1e-9
    H = np.full((W.shape[1], T), 1.0 / W.shape[1]) * mass
    pen = lam * mass[None, :] / (mass.mean())          # (the pull scaled to each frame's loudness... evened)
    pen = lam
    for _ in range(iters):
        R = V / (W @ H + 1e-9)
        H *= (W.T @ R) / (1.0 + pen)
    return H


def kl(V, W, H):
    P = W @ H + 1e-9
    return float((V * np.log((V + 1e-9) / P) - V + P).sum())


def body_z(bs):
    """{name: z-score of its body print correlation over the instruments given}; all 0 when they do not differ."""
    if not bs: return {}
    v = np.array(list(bs.values()), float); sd = v.std()
    return {n: (b - v.mean()) / sd if sd > 1e-9 else 0.0 for n, b in bs.items()}


def rank(share, z, w1=None):
    """The candidates: the shares weighted by exp(w1 z) and renormalized, those over SHARE / 2, at most CANDS,
    strongest first."""
    w1 = BODY1 if w1 is None else w1
    adj = {n: v * np.exp(w1 * z.get(n, 0.0)) for n, v in share.items()}
    t = sum(adj.values()) or 1.0
    if w1 == 0: t = 1.0   # (the shares as they are: the old order exactly)
    return [n for n, v in sorted(adj.items(), key=lambda q: (-q[1], q[0])) if v / t >= SHARE / 2][:CANDS]


def needed(zc, w2=None):
    """The share of the misfit a candidate must take off to be kept: GAIN, less for a body that fits, more for one
    that does not (capped both ways at x4)."""
    w2 = BODY2 if w2 is None else w2
    return GAIN * float(np.clip(np.exp(-w2 * zc), 0.25, 4.0))


def choose(V, lib, names=None, x=None):
    """Rank the instruments by their share of one fit with the whole library (all velocities and stages), then add
    them greedily in that order: one is kept when it lowers the misfit (KL) by GAIN of the misfit so far. Given the
    sound x and BODY1 / BODY2, the body print weighs in (rank, needed)."""
    names = names or list(lib)
    Vs = V[:, ::3]
    W, meta = _dict(lib, names, full=CHOOSEFULL)
    H = nmf(Vs, W, iters=60)
    tot = H.sum(1)
    share = {}
    for (n, k, c, _v), v in zip(meta, tot): share[n] = share.get(n, 0) + v
    s = sum(share.values()) + 1e-12
    share = {n: v / s for n, v in share.items()}
    z = {}
    if x is not None and (BODY1 or BODY2):
        import bodyprint
        z = body_z(bodyprint.scores(x, names))
    order = rank(share, z)
    if NOTESEL: return choose_notes(V, lib, order), share
    keep = [order[0]]
    Wk, _ = _dict(lib, keep); err = kl(Vs, Wk, nmf(Vs, Wk, iters=60))
    for c in order[1:]:
        if len(keep) >= MAXI: break
        Wc, _ = _dict(lib, keep + [c]); e2 = kl(Vs, Wc, nmf(Vs, Wc, iters=60))
        if e2 < err * (1 - needed(z.get(c, 0.0))): keep.append(c); err = e2
    return keep, share


def _support(meta, notes, T):
    """The mask (columns x frames) a set of notes allows: each note's instrument and key, over its time (padded)."""
    col = {}
    for j, (n, k, st, vi) in enumerate(meta): col.setdefault((n, k), []).append(j)
    M = np.zeros((len(meta), T), bool)
    spans = []
    for q in notes:
        a = max(0, int(round(q['t'] * 100)) - PAD); b = min(T, int(round((q['t'] + q['dur']) * 100)) + PAD)
        cs = col.get((q['part'], q['key']), [])
        for c in cs: M[c, a:b] = True
        spans.append((cs, a, b))
    return M, spans


def explain(V, W, meta, notes, iters=60, full=False):
    """Only the notes may sound: the activations refitted inside their supports (each note one instrument's one
    key: its own colour, not pieced together from others). Returns the misfit and each note's gain: how much the
    misfit over its span rises without it, per unit of its span's mass."""
    T = V.shape[1]
    M, spans = _support(meta, notes, T)
    mass = V.sum(0) + 1e-9
    H = M * (mass / max(M.sum(0).max(), 1))[None, :] + 0.0
    for _ in range(iters):
        R = V / (W @ H + 1e-9)
        H *= (W.T @ R) / (1.0 + LAMBDA)
    P = W @ H + 1e-9
    err = float((V * np.log((V + 1e-9) / P) - V + P).sum())
    gains, raw = [], []
    for cs, a, b in spans:
        if not cs or b <= a: gains.append(0.0); raw.append(0.0); continue
        Va = V[:, a:b]; Pa = P[:, a:b]; Pb = Pa - W[:, cs] @ H[cs, a:b] + 1e-9
        e1 = (Va * np.log((Va + 1e-9) / Pa) - Va + Pa).sum(); e0 = (Va * np.log((Va + 1e-9) / Pb) - Va + Pb).sum()
        gains.append(float((e0 - e1) / (Va.sum() + 1e-9))); raw.append(float(e0 - e1))
    if full: return err, np.array(gains), np.array(raw), P
    return err, np.array(gains)


def counts(V, P, infl_=None):
    """Counts per unit of V: V taken as Poisson counts / c around the fit P, so that a misfit of KL is c KL nats.
    c from the Pearson residuals' dispersion (Var(V) = P / c), divided by their variance inflation from their
    correlation over neighbouring frames and bands (AR(1): (1 + rho) / (1 - rho) each way), since the overlapping
    windows and bands make fewer independent samples than bins. Only bins over 1e-6 of the loudest fitted.
    The inflation is off by default (K_MDLINFL): the residual is mostly the templates' systematic mismatch, correlated
    over a whole note (rho ~0.97 in time), which divided c by ~400 and kept 14 % of YourMT3's notes on the piano cases
    (F 0.14, against 0.83 without it and 0.84 keeping all; kierros README, 2026-12-14)."""
    m = P > 1e-6 * P.max()
    r = np.where(m, (V - P) / np.sqrt(P), 0.0)
    phi = float((r[m] ** 2).mean()) if m.any() else 1.0

    def rho(a, b, mm):
        if mm.sum() < 3: return 0.0
        x, y = a[mm], b[mm]
        return float(np.clip((x * y).sum() / np.sqrt((x * x).sum() * (y * y).sum() + 1e-30), 0, 0.95))
    infl = 1.0
    if MDLINFL if infl_ is None else infl_:
        rt = rho(r[:, :-1], r[:, 1:], m[:, :-1] & m[:, 1:]); rf = rho(r[:-1], r[1:], m[:-1] & m[1:])
        infl = (1 + rt) / (1 - rt) * (1 + rf) / (1 - rf)
    return MDLSCALE / max(phi * infl, 1e-12)


def note_cost(meta, T, ninsts, nb=None):
    """A note's description in nats, as (fixed per instrument, per frame): which of its instrument's keys, which
    instrument, its start frame, its length and velocity classes (uniform codes); and its activations, one free level
    per frame of its support (the mixture of its stages and velocities taken as given), each costing 1/2 log(bands)
    nats (Rissanen's two-part code: a parameter fitted from n samples, to its precision)."""
    nk = {}
    for n, k, _, _ in meta: nk.setdefault(n, set()).add(k)
    base = np.log(max(T, 1)) + np.log(NLEN) + np.log(NVEL) + np.log(max(ninsts, 1))
    return {n: base + np.log(len(ks)) for n, ks in nk.items()}, 0.5 * np.log(nb or common.NB)


def frames(q, T):
    a = max(0, int(round(q['t'] * 100)) - PAD); b = min(T, int(round((q['t'] + q['dur']) * 100)) + PAD)
    return max(b - a, 0)


def prune_mdl(V, W, meta, notes, rounds=3):
    """Notes kept while the likelihood they bring (c x the misfit's rise without them, nats) is over what they cost
    to describe; c measured again from each round's fit. Returns the notes and the last c."""
    c = None
    for _ in range(rounds):
        if not notes: break
        _, _, raw, P = explain(V, W, meta, notes, full=True)
        c = counts(V, P)
        fixed, per = note_cost(meta, V.shape[1], len({q['part'] for q in notes}), V.shape[0])
        T = V.shape[1]
        keep = [q for q, x in zip(notes, raw) if c * x > fixed[q['part']] + per * frames(q, T)]
        if len(keep) == len(notes): break
        notes = keep
    return notes, c


def prune(V, W, meta, notes, thr=None, rounds=2):
    thr = PRUNE if thr is None else thr
    for _ in range(rounds):
        if not notes: break
        _, g = explain(V, W, meta, notes)
        keep = [q for q, x in zip(notes, g) if x >= thr]
        if len(keep) == len(notes): break
        notes = keep
    return notes


def notes_err(V, lib, insts):
    """The misfit when only the notes read with these instruments may sound."""
    W, meta = _dict(lib, insts)
    notes = notes_from(nmf(V, W, iters=60), meta, V, lib)
    if MDL: notes, _ = prune_mdl(V, W, meta, notes)
    elif PRUNE > 0: notes = prune(V, W, meta, notes)
    if not notes: return float((V * np.log((V + 1e-9) / 1e-9)).sum()), notes
    return explain(V, W, meta, notes)[0], notes


def choose_notes(V, lib, order):
    """The instruments by their notes: the best one alone first, then one more while the notes-only misfit falls by
    GAIN of it. An instrument that pieces another's notes together from several of its own keys gains nothing
    here, since each note must be one key's own sound."""
    errs = {c: notes_err(V, lib, [c])[0] for c in order}
    keep = [min(errs, key=errs.get)]; err = errs[keep[0]]
    for c in sorted(order, key=errs.get):
        if c in keep: continue
        if len(keep) >= MAXI: break
        e2 = notes_err(V, lib, keep + [c])[0]
        if e2 < err * (1 - GAIN): keep.append(c); err = e2
    return keep


def notes_from(H, meta, V, lib):
    """Per key: frames active while its activation is over ABS of the piece's loud frame and over DOM of the loudest
    key's at that frame; a run of them (gaps of GAP frames bridged) is a note, split where the activation dips under
    DIP of its level and an attack follows; a note ends when it falls under OFF of its peak."""
    ref = np.percentile(V.sum(0), 99) + 1e-9
    by = {}
    for j, (n, k, st, vi) in enumerate(meta): by.setdefault((n, k), []).append((j, st))
    keys = list(by)
    TOT = np.array([uniform_filter1d(H[[j for j, _ in by[q]]].sum(0), 3) for q in keys])
    ATT = np.array([H[[j for j, st in by[q] if st == 0]].sum(0) for q in keys])
    M = TOT.max(0)
    out = []
    for i, (n, k) in enumerate(keys):
        tot, a = TOT[i], ATT[i]
        act = (tot > ABS * ref) & (tot >= DOM * M)
        if not act.any(): continue
        # bridge short gaps
        idx = np.flatnonzero(act)
        runs = []
        st = idx[0]; pr = idx[0]
        for t in idx[1:]:
            if t - pr > GAP + 1: runs.append((st, pr + 1)); st = t
            pr = t
        runs.append((st, pr + 1))
        for r0, r1 in runs:
            # split at re-attacks: an attack peak after a dip
            cuts = [r0]
            for t in range(r0 + 8, r1 - 3):
                if a[t] == a[max(0, t - 4):t + 5].max() and a[t] > ON * ref and tot[max(r0, t - 10):t].min() < DIP * tot[t:t + 5].max():
                    if t - cuts[-1] >= 8: cuts.append(t)
            cuts.append(r1)
            for t0, t1 in zip(cuts, cuts[1:]):
                seg = tot[t0:t1]
                peak = seg.max()
                e = t0 + int(np.flatnonzero(seg >= OFF * peak)[-1]) + 1
                dur = (e - t0) * common.HOP / common.FS
                if dur < MINDUR: continue
                # (the onset where the activation began rising: back through the rise, at most 150 ms, to its foot)
                tb = t0
                while tb > max(0, t0 - BACK) and tot[tb - 1] < tot[tb] and tot[tb - 1] > 0.1 * peak: tb -= 1
                if t0 == cuts[0]: t0 = tb
                L = e - t0
                held = tot[t0 + min(15, L // 2):t0 + max(min(45, L), min(15, L // 2) + 1)].mean()
                vel = velocity(lib, n, k, held)
                out.append(dict(t=t0 * common.HOP / common.FS, dur=dur, key=k, vel=vel, part=n,
                                peak=float(peak), mass=float(seg[:e - t0].sum())))
    # a ghost beside a note: one or two semitones off a stronger note of the same instrument starting with it
    def ov(q, r):   # (the share of q's time r sounds through)
        return max(0.0, min(q['t'] + q['dur'], r['t'] + r['dur']) - max(q['t'], r['t'])) / q['dur']
    keep = []
    for q in out:
        ghost = False
        for r in out:
            if r is q or r['part'] != q['part']: continue
            dk = q['key'] - r['key']
            if 1 <= abs(dk) <= NEIGHK and r['mass'] * NEIGH > q['mass'] and (abs(r['t'] - q['t']) <= NEIGHT or ov(q, r) > 0.5):
                ghost = True; break
            # (a harmonic's ghost: an octave, a twelfth or two octaves over a much stronger note it lies within)
            if dk in (12, 19, 24) and q['mass'] < HARM * r['mass'] and ov(q, r) > 0.6:
                ghost = True; break
        if not ghost: keep.append(q)
    # an instrument's note shadowing a stronger note of another (the same key, an octave, a twelfth, two octaves
    # over it, at the same time): the stronger instrument's
    keep2 = []
    for q in keep:
        sh = False
        for r in keep:
            if r is q or r['part'] == q['part']: continue
            if (q['key'] - r['key']) in (0, 12, 19, 24, -12) and r['mass'] > q['mass'] and \
                    (abs(r['t'] - q['t']) <= NEIGHT or ov(q, r) > 0.5):
                sh = True; break
        if not sh: keep2.append(q)
    return sorted(keep2, key=lambda q: (q['t'], q['key']))


def transcribe(x, insts=None, lib=None):
    """x: (n, 2) at 48 kHz. insts: the instruments if known, else chosen: candidates by choose, then those whose
    notes hold under DROP of the notes' mass (after the shadowing notes went to the stronger) dropped and the rest
    fitted again. Returns notes, {part: program}, info."""
    lib = lib or L.load()
    V = common.spec(x)
    share = None
    known = insts is not None
    if not known: insts, share = choose(V, lib, x=x)
    for _ in range(3):
        W, meta = _dict(lib, insts)
        H = nmf(V, W)
        notes = notes_from(H, meta, V, lib)
        if MDL: notes, _ = prune_mdl(V, W, meta, notes)
        elif PRUNE > 0: notes = prune(V, W, meta, notes)
        if known or len(insts) == 1: break
        m = {n: sum(q['mass'] for q in notes if q['part'] == n) for n in insts}
        tot = sum(m.values()) + 1e-12
        # (MDL: an instrument stays while any of its notes pays for itself; each note's gain is already conditional
        # on all the others, so a shadow of another instrument's note does not)
        keep = [n for n in insts if (m[n] > 0 if MDL else m[n] / tot >= DROP)]
        if not keep: keep = [max(m, key=m.get)]
        if keep == insts: break
        insts = keep
    for q in notes: q.pop('peak', None); q.pop('mass', None)
    progs = {n: common.INST[n][0] for n in insts}
    return notes, progs, dict(insts=insts, share=share)
