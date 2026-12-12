"""vertaa ("compare"): a transcribed score against the true one, as notes (score.read_xml of each).

The correctness measure (each in 0..1, higher better):
  F        a note right: the same key, its onset within 50 ms (after one constant shift for the whole piece, the
           instruments' speaking time; the shift is reported). Precision, recall, F, one-to-one matching.
  Foff     as F, and its end within 20 % of its length or 50 ms.
  inst     of the right notes, the share given to the right instrument (fam: the right family).
  vel      of the right notes, 1 - mean |velocity difference less its median| / 40 (floored at 0): the
           dynamics' shape, a recording's gain being unknown (vel_abs: as is).
  octave, semitone, extra, missed: what the errors are (shares of the true / transcribed notes).
  K        one number: 0.5 F + 0.2 Foff + 0.2 F inst + 0.1 F vel.
"""
import numpy as np
import common

TOL = 0.05


def _shift(ref, est):
    d = [e['t'] - r['t'] for r in ref for e in est if e['key'] == r['key'] and abs(e['t'] - r['t']) < 0.3]
    if not d: return 0.0
    h, edges = np.histogram(d, bins=np.arange(-0.3, 0.3001, 0.01))
    h = np.convolve(h, [1, 2, 3, 2, 1], 'same')
    c = (edges[np.argmax(h)] + 0.005)
    near = [q for q in d if abs(q - c) < 0.03]
    return float(np.median(near)) if near else float(c)


def _match(ref, est, sh, keyf=lambda r, e: r['key'] == e['key']):
    pairs = []
    for i, r in enumerate(ref):
        for j, e in enumerate(est):
            dt = abs(e['t'] - sh - r['t'])
            if dt <= TOL and keyf(r, e): pairs.append((dt, i, j))
    pairs.sort()
    ui, uj, m = set(), set(), []
    for dt, i, j in pairs:
        if i in ui or j in uj: continue
        ui.add(i); uj.add(j); m.append((i, j))
    return m


def prf(m, nr, ne):
    p = len(m) / ne if ne else 0.0; r = len(m) / nr if nr else 0.0
    return p, r, (2 * p * r / (p + r) if p + r else 0.0)


def compare(ref, ref_progs, est, est_progs):
    sh = _shift(ref, est)
    m = _match(ref, est, sh)
    P, R, F = prf(m, len(ref), len(est))
    off = [(i, j) for i, j in m if abs((est[j]['t'] + est[j]['dur'] - sh) - (ref[i]['t'] + ref[i]['dur'])) <= max(TOL, 0.2 * ref[i]['dur'])]
    _, _, Foff = prf(off, len(ref), len(est))
    name = lambda progs, part: common.PROG2NAME.get(progs.get(part, -1), part)
    ri = [name(ref_progs, ref[i]['part']) == name(est_progs, est[j]['part']) for i, j in m]
    rf = [common.FAMILY.get(name(ref_progs, ref[i]['part']), '?') == common.FAMILY.get(name(est_progs, est[j]['part']), '!') for i, j in m]
    inst = float(np.mean(ri)) if m else 0.0; fam = float(np.mean(rf)) if m else 0.0
    # (velocity offset-free: a recording's gain is unknown, so only the dynamics' shape can be read; vel_abs as is)
    dv = np.array([est[j]['vel'] - ref[i]['vel'] for i, j in m])
    vel = max(0.0, 1 - float(np.mean(np.abs(dv - np.median(dv)))) / 40) if m else 0.0
    vel_abs = max(0.0, 1 - float(np.mean(np.abs(dv))) / 40) if m else 0.0
    mi = {i for i, _ in m}; mj = {j for _, j in m}
    uref = [ref[i] for i in range(len(ref)) if i not in mi]; uest = [est[j] for j in range(len(est)) if j not in mj]
    octv = len(_match(uref, uest, sh, lambda r, e: abs(r['key'] - e['key']) in (12, 24, 19)))
    semi = len(_match(uref, uest, sh, lambda r, e: abs(r['key'] - e['key']) in (1, 2)))
    K = 0.5 * F + 0.2 * Foff + 0.2 * F * inst + 0.1 * F * vel
    return dict(K=K, F=F, P=P, R=R, Foff=Foff, inst=inst, fam=fam, vel=vel, vel_abs=vel_abs, shift=sh, nref=len(ref), nest=len(est),
                octave=octv / max(1, len(ref)), semitone=semi / max(1, len(ref)),
                missed=(len(ref) - len(m)) / max(1, len(ref)), extra=(len(est) - len(m)) / max(1, len(est)))


_Z = None


def zdist(a, b):
    """Zimtohrli between two wavs (mono, b's level matched to a's)."""
    global _Z
    if _Z is None:
        import sys
        sys.path.insert(0, '/home/jyrki/zimtohrli/build/lib.linux-x86_64-cpython-314')
        import pyohrli
        _Z = pyohrli.Pyohrli()
    a = a.mean(1) if a.ndim == 2 else a; b = b.mean(1) if b.ndim == 2 else b
    n = min(len(a), len(b)); a, b = a[:n], b[:n]
    b = b * np.sqrt((a ** 2).mean() / max((b ** 2).mean(), 1e-20))
    return float(_Z.distance(np.clip(a, -1, 1).astype(np.float32), np.clip(b, -1, 1).astype(np.float32)))
