#!/usr/bin/env python3
"""The marimba's, the xylophone's and the glockenspiel's bars computed, as tools/vibbar.py computes the vibraphone's
(weaknesses.md 5.2: "Never fitted ... the shapes used are still the uniform bar's", 2026-12-05).

Until now src/bars.cc gave every wooden bar the uniform beam's shapes (and the marimba's and xylophone's ratios as
numbers drawn beside them), its radiation a formula ("the middle half's motion x min(1, k L / 3) ... x min(1, k w)",
research/chromatic_percussion.md 1, [est]) and its mass 0.8 x the plain bar's. Here each bar is a Timoshenko beam
(shear and the sections' turning; finite elements) of its own section, arched underneath where the makers arch it,
the arch solved as the makers tune:

  marimba (C2..C7, Honduras rosewood): 1 : 4 : 10 to C#4 (Yoo et al. 2003, by La Favre; La Favre's C2 1 : 4.00 :
      10.08), 1 : 4 to D#5, above it only the fundamental (the top bars too short to carve: their second mode
      comes where it comes, Yoo's 2.5-2.6 at the top);
  xylophone (F4..C8, rosewood): 1 : 3 : 6 (the twelfth; the third near 6: Bork, Fletcher & Rossing 19.2) as far as
      the arch reaches, 1 : 3 to C7, above it the fundamental only;
  glockenspiel (G5..C8, steel): uniform, not tuned (Fletcher & Rossing 19.3: plain rectangular bars), the
      fundamental by the bar's length.

The frame gives each bar's length and width (as src/bars.cc woodBars did: logarithmic in the length, linear in the
width) and the thickness; where the frame's length is too long for the note even uncarved, or too short for it
carved to the limit, the length is solved instead (printed). Per bar, written to src/barshape_data.h:
  - the ratios of bending 2-4 and of the first torsion (St Venant, the section's own torsion constant);
  - each mode's shape at the stroke, mass-normalised (1/sqrt(kg)), and its change as the mallet strays by the
    design's scatter (the half-difference over +-scatter); the torsion's rotation at the stroke (1/sqrt(kg m^2)),
    for strokes off the centre line;
  - each mode's motion at the cords (the fundamental's two nodes), as src/bars.cc's support loss reads it: the shape
    with the bar's mean square 1, halved;
  - each mode's sound at 1 m (Pa per unit modal acceleration): the moving face's Rayleigh integral, rms over the
    half space over the bar, times the faces' short circuit round the edge, k w / sqrt(1 + (k w)^2) (as vibbar.py);
    a free bar's net volume flow is what its carving leaves (an arched bar's thin middle moves more than it weighs).

    tools/barshape.py            print the tables
    tools/barshape.py -emit      and write src/barshape_data.h
"""
import math, os, sys
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from scipy.linalg import eigh

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C_AIR, RHO_AIR = 343.0, 1.2
NE = 60
HMAX = 0.85   # (the arch leaves at least 15 % of the bar's thickness under the middle)


def hz(m): return 440.0 * 2 ** ((m - 69) / 12)


# name, low midi, keys, material (E, rho, G, shear factor), length lo/hi, width lo/hi, thickness, stroke, scatter (share)
ROSE = dict(E=22.0e9, rho=960.0, G=22.0e9 / 14, kap=5.0 / 6)    # Honduras rosewood along the grain; G_LT ~ E / 14
STEEL = dict(E=206e9, rho=7850.0, G=206e9 / (2 * 1.29), kap=10 * 1.29 / (12 + 11 * 0.29))
DESIGNS = {
    'marimba': dict(lo=36, n=61, mat=ROSE, L=(0.60, 0.19), w=(0.068, 0.040), t=0.022, at=0.38, scatter=0.05),
    'xylophone': dict(lo=65, n=44, mat=ROSE, L=(0.38, 0.13), w=(0.040, 0.036), t=0.019, at=0.36, scatter=0.04),
    'glockenspiel': dict(lo=79, n=30, mat=STEEL, L=None, w=(0.032, 0.025), t=0.0095, at=0.5, scatter=None),
}


def targets(name, midi):
    """(r2, r3) the makers tune to; None: left where the arch puts it."""
    if name == 'marimba':
        return (4.0, 10.0) if midi <= 61 else (4.0, None) if midi <= 75 else (None, None)
    if name == 'xylophone':
        return (3.0, 6.0) if midi <= 84 else (3.0, None) if midi <= 96 else (None, None)
    return (None, None)


def profile(L, t, d, c, p=2.0, ne=NE):
    x = (np.arange(ne) + 0.5) * L / ne
    u = (x - L / 2) / (c * L / 2)
    return np.where(np.abs(u) < 1, t - d * (1 - np.abs(u) ** p), t)


def assemble_bending(L, w, h, mat, inplane=False):
    E, RHO, G, KAP = mat['E'], mat['rho'], mat['G'], mat['kap']
    ne = len(h); le = L / ne; n = 2 * (ne + 1)
    K = np.zeros((n, n)); M = np.zeros((n, n))
    for e in range(ne):
        A = w * h[e]; I = (h[e] * w ** 3 if inplane else w * h[e] ** 3) / 12
        ph = 12 * E * I / (KAP * G * A * le * le)
        c = E * I / (le ** 3 * (1 + ph))
        ke = c * np.array([[12, 6 * le, -12, 6 * le], [6 * le, (4 + ph) * le * le, -6 * le, (2 - ph) * le * le],
                           [-12, -6 * le, 12, -6 * le], [6 * le, (2 - ph) * le * le, -6 * le, (4 + ph) * le * le]])
        mt = RHO * A * le / 420 * np.array([[156, 22 * le, 54, -13 * le], [22 * le, 4 * le * le, 13 * le, -3 * le * le],
                                            [54, 13 * le, 156, -22 * le], [-13 * le, -3 * le * le, -22 * le, 4 * le * le]])
        mr = RHO * I / (30 * le) * np.array([[36, 3 * le, -36, 3 * le], [3 * le, 4 * le * le, -3 * le, -le * le],
                                             [-36, -3 * le, 36, -3 * le], [3 * le, -le * le, -3 * le, 4 * le * le]])
        s = slice(2 * e, 2 * e + 4)
        K[s, s] += ke; M[s, s] += mt + mr
    return K, M


def bending(L, w, h, mat, want=4):
    """Frequencies (Hz) and mass-normalised displacement shapes at the nodes (1/sqrt(kg))."""
    K, M = assemble_bending(L, w, h, mat)
    lam, X = eigh(K, M, subset_by_index=[0, want + 1])
    keep = [i for i in range(len(lam)) if lam[i] > (2 * math.pi * 10) ** 2][:want]  # (the two rigid motions out)
    return np.sqrt(lam[keep]) / (2 * math.pi), X[0::2, keep]


def torsion(L, w, h, mat, want=1):
    G, RHO = mat['G'], mat['rho']
    ne = len(h); le = L / ne; n = ne + 1
    K = np.zeros((n, n)); M = np.zeros((n, n))
    for e in range(ne):
        tw = min(h[e], w) / max(h[e], w); a, b = max(h[e], w), min(h[e], w)
        J = a * b ** 3 * (1 / 3 - 0.21 * tw * (1 - tw ** 4 / 12))
        Ip = RHO * (w * h[e] ** 3 + w ** 3 * h[e]) / 12
        K[e:e + 2, e:e + 2] += G * J / le * np.array([[1, -1], [-1, 1]])
        M[e:e + 2, e:e + 2] += Ip * le / 6 * np.array([[2, 1], [1, 2]])
    lam, X = eigh(K, M, subset_by_index=[0, want])
    keep = [i for i in range(len(lam)) if lam[i] > (2 * math.pi * 10) ** 2][:want]
    return np.sqrt(lam[keep]) / (2 * math.pi), X[:, keep]


def solve(fun, x0, lo, hi):
    """Damped Newton (least squares when it cannot reach), numerical Jacobian, clamped."""
    x = np.array(x0, float); lo = np.array(lo, float); hi = np.array(hi, float)
    for _ in range(80):
        r = fun(x)
        if np.max(np.abs(r)) < 1e-7: break
        J = np.zeros((len(r), len(x)))
        for j in range(len(x)):
            dx = np.zeros(len(x)); dx[j] = 1e-5 * max(abs(x[j]), 1e-3)
            J[:, j] = (fun(np.clip(x + dx, lo, hi)) - r) / dx[j]
        step = np.linalg.lstsq(J, -r, rcond=None)[0]
        x = np.clip(x + 0.6 * step, lo, hi)
    return x, fun(x)


def tune(name, b):
    D = DESIGNS[name]; mat = D['mat']; midi = D['lo'] + b; f0 = hz(midi); t = D['t']
    u = b / (D['n'] - 1.0)
    w = D['w'][0] + (D['w'][1] - D['w'][0]) * u
    r2, r3 = targets(name, midi)
    f1 = lambda L, d, c, p: bending(L, w, profile(L, t, d, c, p), mat, 3)[0]
    if D['L'] is None:  # (uniform: the length for the note)
        L, _ = solve(lambda x: np.array([f1(x[0], 0.0, 0.5, 2.0)[0] / f0 - 1]),
                     [math.sqrt(1.0279 * t * math.sqrt(mat['E'] / mat['rho']) / f0)], [0.02], [1.0])
        return midi, w, L[0], 0.0, 0.5, 2.0, 'uniform'
    L = D['L'][0] * (D['L'][1] / D['L'][0]) ** u
    note = ''
    # (the frame's length too short for the note even uncarved: the bar made just long enough, a shallow arch left)
    if f1(L, 0.0, 0.5, 2.0)[0] < f0 * 1.02:
        Lx, _ = solve(lambda x: np.array([f1(x[0], 0.0, 0.5, 2.0)[0] / (f0 * 1.02) - 1]), [L], [0.03], [1.5])
        note = 'L %.0f -> %.0f mm' % (L * 1e3, Lx[0] * 1e3); L = Lx[0]
    # (too long for it carved to the limit: shortened)
    if f1(L, HMAX * t, 0.7, 2.0)[0] > f0:
        Lx, _ = solve(lambda x: np.array([f1(x[0], HMAX * t, 0.7, 2.0)[0] / (f0 * 0.98) - 1]), [L], [0.03], [1.5])
        note = 'L %.0f -> %.0f mm' % (L * 1e3, Lx[0] * 1e3); L = Lx[0]
    lo3, hi3 = [0.0, 0.3, 1.2], [HMAX * t, 0.95, 12.0]
    if r2 and r3:
        def res(x):
            f = f1(L, *x)
            return np.array([4 * (f[0] / f0 - 1), (f[1] / f[0] - r2) / r2, (f[2] / f[0] - r3) / r3])
        x, r = solve(res, [0.7 * t, 0.6, 2.0], lo3, hi3)
        if np.max(np.abs(r)) < 2e-3:
            return midi, w, L, x[0], x[1], x[2], note
        r3 = None   # (the arch cannot reach the third too: the second only)
        note += ' (3rd not reached)'
    if r2:
        def res(x):
            f = f1(L, x[0], x[1], 2.0)
            return np.array([f[0] / f0 - 1, (f[1] / f[0] - r2) / r2])
        x, r = solve(res, [0.6 * t, 0.55], lo3[:2], hi3[:2])
        if np.max(np.abs(r)) < 2e-3:
            return midi, w, L, x[0], x[1], 2.0, note
        note += ' (2nd not reached)'
    x, r = solve(lambda x: np.array([f1(L, x[0], 0.55, 2.0)[0] / f0 - 1]), [0.4 * t], [0.0], [HMAX * t])
    return midi, w, L, x[0], 0.55, 2.0, note


def radiation(L, w, shape_xy, f):
    """Pa at 1 m per unit modal acceleration, rms over the half space over the bar: the moving face's Rayleigh
    integral (free field, rho / (4 pi r)) times the faces' short circuit round the edge."""
    k = 2 * math.pi * f / C_AIR
    nx, ny = shape_xy.shape
    x = (np.arange(nx) + 0.5) * L / nx - L / 2
    y = (np.arange(ny) + 0.5) * w / ny - w / 2
    dA = (L / nx) * (w / ny)
    th = np.linspace(0, math.pi / 2, 24, endpoint=False) + math.pi / 96
    ph = np.linspace(0, 2 * math.pi, 48, endpoint=False)
    P, Wt = 0.0, 0.0
    for tt in th:
        ux, uy = math.sin(tt) * np.cos(ph), math.sin(tt) * np.sin(ph)
        ex = np.exp(-1j * k * np.outer(ux, x)); ey = np.exp(-1j * k * np.outer(uy, y))
        I = np.einsum('px,xy,py->p', ex, shape_xy, ey) * dA
        P += np.sum(np.abs(I) ** 2) * math.sin(tt); Wt += len(ph) * math.sin(tt)
    edge = (k * w) / math.sqrt(1 + (k * w) ** 2)
    return RHO_AIR / (4 * math.pi) * math.sqrt(P / Wt) * edge


def bar(args):
    name, b = args
    D = DESIGNS[name]; mat = D['mat']
    midi, w, L, d, c, p, note = tune(name, b)
    h = profile(L, D['t'], d, c, p)
    fb, Xb = bending(L, w, h, mat, 4)
    ft, Xt = torsion(L, w, h, mat, 1)
    xs = np.linspace(0, L, NE + 1)
    mass = mat['rho'] * w * float(np.sum(h)) * L / NE
    sgn = np.sign(Xb[0, :])   # (each shape as the free end's: positive there, as src/bars.cc beam())
    Xb = Xb * sgn
    at = D['at']
    sc = D['scatter'] if D['scatter'] is not None else 0.004 / L
    ev = lambda X, m, u: float(np.interp(u * L, xs, X[:, m]))
    hit = [ev(Xb, m, at) for m in range(4)]
    vary = [0.5 * (ev(Xb, m, at + sc) - ev(Xb, m, at - sc)) for m in range(4)]
    th_at = ev(Xt, 0, at)
    th_vary = 0.5 * (ev(Xt, 0, at + sc) - ev(Xt, 0, at - sc))
    th_at = math.hypot(th_at, th_vary)   # (its rotation where the mallet lands, give or take: the stroke's scatter)
    # the cords (or the felt rail) at the fundamental's nodes; each shape scaled to a mean square of 1 over the mass
    s0 = Xb[:, 0]
    nodes = [xs[i] - s0[i] * (xs[i + 1] - xs[i]) / (s0[i + 1] - s0[i]) for i in range(len(s0) - 1) if s0[i] * s0[i + 1] < 0]
    sup = [math.sqrt(mass) * float(np.mean([abs(np.interp(xn, xs, Xb[:, m])) for xn in nodes])) / 2 for m in range(4)]
    ny = 9
    yy = ((np.arange(ny) + 0.5) / ny - 0.5) * w
    xm = (xs[:-1] + xs[1:]) / 2
    rad = [radiation(L, w, np.outer(np.interp(xm, xs, Xb[:, m]), np.ones(ny)), fb[m]) for m in range(4)]
    rad_t = radiation(L, w, np.outer(np.interp(xm, xs, Xt[:, 0]), yy), ft[0])
    return dict(name=name, midi=midi, L=L, w=w, d=d, c=c, p=p, hmin=float(h.min()), note=note, f1=fb[0] / hz(midi),
                r=[fb[m] / fb[0] for m in range(4)] + [ft[0] / fb[0]], hit=hit, vary=vary, th=th_at, sup=sup,
                rad=rad + [rad_t], mass=mass, nodes=[n / L for n in nodes])


def main():
    jobs = [(nm, b) for nm in DESIGNS for b in range(DESIGNS[nm]['n'])]
    with ProcessPoolExecutor(min(32, os.cpu_count() or 4)) as ex:
        B = list(ex.map(bar, jobs))
    for nm in DESIGNS:
        print('%s:\n note   L mm  w mm  arch mm  c    p   hmin  f1/note  r2    r3    r4   tors | hit 1 2 3 4 | sup 1 2 3 4 | '
              'rad dB re 1st: 2 3 4 t | node | mass g' % nm)
        for x in B:
            if x['name'] != nm: continue
            r = x['r']
            print('%4d %6.0f %5.1f %6.2f %5.2f %4.1f %5.2f %7.4f %5.2f %5.2f %5.2f %5.2f | %s | %s | %s | %.3f | %.0f %s' % (
                x['midi'], x['L'] * 1e3, x['w'] * 1e3, x['d'] * 1e3, x['c'], x['p'], x['hmin'] * 1e3, x['f1'], r[1], r[2], r[3], r[4],
                ' '.join('%5.2f' % v for v in x['hit']), ' '.join('%.2f' % v for v in x['sup']),
                ' '.join('%5.1f' % (20 * math.log10(max(v, 1e-30) / x['rad'][0])) for v in x['rad'][1:]),
                x['nodes'][0], x['mass'] * 1e3, x['note']))
    if '-emit' in sys.argv:
        num = lambda v: (lambda s: s + ('' if ('.' in s or 'e' in s) else '.0') + 'f')('%.6g' % v)
        fl = lambda a: '{' + ', '.join(num(v) for v in a) + '}'
        L = ['// Generated by tools/barshape.py -emit: the marimba\'s, xylophone\'s and glockenspiel\'s bars computed (Timoshenko',
             '// beams, arched and tuned as the makers tune; weaknesses.md 5.2). Per bar: the ratios (bending 2-4 over the 1st,',
             '// then the 1st torsion), the shapes at the stroke (1/sqrt(kg)) and their change as the mallet strays, the',
             '// torsion\'s rotation there (1/sqrt(kg m^2)), each bending mode at the cords (mean square 1, halved), the sound at',
             '// 1 m per unit modal acceleration (Pa s^2 / m, bending 1-4, torsion), the bar\'s mass (kg). Read under PJ_BARS_COMPUTED.',
             '#pragma once', 'namespace pajupilli {', 'namespace barshape {',
             'struct Bar { float r[5], hit[4], vary[4], th, sup[4], rad[5], mass; };']
        for nm in DESIGNS:
            rows = [x for x in B if x['name'] == nm]
            L.append('constexpr int k%sLow = %d, k%sN = %d;' % (nm.capitalize(), DESIGNS[nm]['lo'], nm.capitalize(), len(rows)))
            L.append('constexpr Bar k%s[%d] = {' % (nm.capitalize(), len(rows)))
            for x in rows:
                L.append('    {%s, %s, %s, %s, %s, %s, %s},  // %d' % (fl(x['r']), fl(x['hit']), fl(x['vary']), num(x['th']),
                                                                 fl(x['sup']), fl(x['rad']), num(x['mass']), x['midi']))
            L.append('};')
        L += ['}  // namespace barshape', '}  // namespace pajupilli', '']
        open(os.path.join(ROOT, 'src', 'barshape_data.h'), 'w').write('\n'.join(L))
        print('wrote src/barshape_data.h')


if __name__ == '__main__':
    main()
