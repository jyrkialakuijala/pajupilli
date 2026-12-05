#!/usr/bin/env python3
"""The vibraphone's bars computed (research/vibraphone.md 1.1, 1.2, 6; weaknesses.md 5.2 "the bar is drawn, not
computed", 2026-12-05).

Each of the 37 bars F3..F6 (aluminium 2024-T4, 12.7 mm thick, its length and width geometric 381 -> 175 mm and
57 -> 38 mm, as src/modalinst.cc vibPlace) as Timoshenko beam elements (shear and the sections' turning; 80
elements), arched underneath: a parabola over the middle share c of the length, depth d (the makers' "parabolic
arch over the middle 50-60 %", research 1.1). The arch tuned as the makers tune (research 1.2):
  - F3..D4: the second bending mode 4.00 x, the third 10.0 x (d and c both);
  - D#4..G4: 4.00 and 9.6 x;
  - G#4..G5: 4.00 x (d; c 0.55);
  - G#5..F6: only the fundamental, the arch from the bar's length (d; c 0.55): f1 the note's.
What comes out, per bar, for the engine (src/vibbar_data.h, read under PJ_VIB_COMPUTED):
  - the frequency ratios of bending 2-4, of the first torsion (St Venant, the section's own torsion constant and
    polar inertia element by element) and the first lateral (in-plane) bending, and of eight higher modes
    (bending 5-8, torsion 2-3, lateral 2-3) in place of a made-up ladder;
  - each mode's shape at the stroke (exc: unit modal mass, the fundamental's 1): struck at STRIKE of the length
    from the end and OFFSET of the width off the centre line (the torsion's share);
  - each mode's radiation against the fundamental's: the bar's two faces as an unbaffled strip, each face a
    Rayleigh integral over the bar's moving area at the mode's frequency, the faces' short circuit round the
    edge (k w / sqrt(1 + (k w)^2)); averaged over the half space over the bar;
  - each bending mode's loss at the two cords through the fundamental's nodes, as a dashpot: its rate
    psi(x_cord)^2, scaled so that F3's second mode keeps the engine's design value (T60 x0.2 of the free bar).
    The torsion and lateral modes, whose motion at the cord (on the centre line) the dashpot does not see, keep it.
    tools/vibbar.py            print the table
    tools/vibbar.py -emit      and write src/vibbar_data.h
"""
import math, os, sys
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
E, RHO, NU = 73.1e9, 2780.0, 0.33
G = E / (2 * (1 + NU))
KAP = 5.0 / 6.0
T = 12.7e-3
LO, N = 53, 37
NE = 80
STRIKE = 0.38       # the stroke's place: share of the length from the bar's end (between the middle and the node)
OFFSET = 0.15       # its distance off the centre line, share of the width
C_AIR = 344.0
HMAX = 0.85        # the arch leaves at least 15 % of the bar's thickness under the middle
SUPPORT_REF = 0.2   # F3's second mode: T60 x this of the free bar (the engine's design value, kept as the scale)


def hz(m): return 442.0 * 2 ** ((m - 69) / 12)   # (research 1: A = 442)


def geom(b):
    L = 0.381 * (0.175 / 0.381) ** (b / 36.0)
    w = 0.057 * (0.038 / 0.057) ** (b / 36.0)
    return L, w


def profile(L, d, c, p=2.0, ne=NE):
    """The arch: depth d at the middle, over the middle share c of the length, 1 - |u|^p across it (p 2: a
    parabola; larger, flatter-bottomed)."""
    x = (np.arange(ne) + 0.5) * L / ne
    u = (x - L / 2) / (c * L / 2)
    return np.where(np.abs(u) < 1, T - d * (1 - np.abs(u) ** p), T)


def bending(L, w, h, want=8):
    """Timoshenko elements, element-wise constant section: frequencies (Hz) and mass-normalised shapes (nodes)."""
    ne = len(h); le = L / ne; n = 2 * (ne + 1)
    K = np.zeros((n, n)); M = np.zeros((n, n))
    for e in range(ne):
        A = w * h[e]; I = w * h[e] ** 3 / 12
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
    Lc = np.linalg.cholesky(M); Li = np.linalg.inv(Lc)
    lam, V = np.linalg.eigh(Li @ K @ Li.T)
    X = Li.T @ V
    keep = [i for i in np.argsort(lam) if lam[i] > (2 * math.pi * 20) ** 2][:want]  # (the two rigid motions out)
    f = np.sqrt(lam[keep]) / (2 * math.pi)
    return f, X[0::2, keep]   # displacement at the nodes, 1/sqrt(kg)


def torsion(L, w, h, want=3):
    """St Venant torsion, linear elements: frequencies and mass-normalised rotation shapes (rad/sqrt(kg m^2))."""
    ne = len(h); le = L / ne; n = ne + 1
    K = np.zeros((n, n)); M = np.zeros((n, n))
    for e in range(ne):
        tw = h[e] / w
        J = w * h[e] ** 3 * (1 / 3 - 0.21 * tw * (1 - tw ** 4 / 12))
        Ip = RHO * (w * h[e] ** 3 + w ** 3 * h[e]) / 12
        K[e:e + 2, e:e + 2] += G * J / le * np.array([[1, -1], [-1, 1]])
        M[e:e + 2, e:e + 2] += Ip * le / 6 * np.array([[2, 1], [1, 2]])
    Lc = np.linalg.cholesky(M); Li = np.linalg.inv(Lc)
    lam, V = np.linalg.eigh(Li @ K @ Li.T)
    X = Li.T @ V
    keep = [i for i in np.argsort(lam) if lam[i] > (2 * math.pi * 20) ** 2][:want]
    return np.sqrt(lam[keep]) / (2 * math.pi), X[:, keep]


def lateral(L, w, h, want=3):
    """In-plane bending: the width is the depth of the section (the arch thins its other side)."""
    ne = len(h); le = L / ne; n = 2 * (ne + 1)
    K = np.zeros((n, n)); M = np.zeros((n, n))
    for e in range(ne):
        A = w * h[e]; I = h[e] * w ** 3 / 12
        ph = 12 * E * I / (KAP * G * A * le * le)
        c = E * I / (le ** 3 * (1 + ph))
        ke = c * np.array([[12, 6 * le, -12, 6 * le], [6 * le, (4 + ph) * le * le, -6 * le, (2 - ph) * le * le],
                           [-12, -6 * le, 12, -6 * le], [6 * le, (2 - ph) * le * le, -6 * le, (4 + ph) * le * le]])
        mt = RHO * A * le / 420 * np.array([[156, 22 * le, 54, -13 * le], [22 * le, 4 * le * le, 13 * le, -3 * le * le],
                                            [54, 13 * le, 156, -22 * le], [-13 * le, -3 * le * le, -22 * le, 4 * le * le]])
        s = slice(2 * e, 2 * e + 4)
        K[s, s] += ke; M[s, s] += mt
    Lc = np.linalg.cholesky(M); Li = np.linalg.inv(Lc)
    lam, V = np.linalg.eigh(Li @ K @ Li.T)
    X = Li.T @ V
    keep = [i for i in np.argsort(lam) if lam[i] > (2 * math.pi * 20) ** 2][:want]
    return np.sqrt(lam[keep]) / (2 * math.pi), X[0::2, keep]


def tune(b):
    """The arch (d, c, p) for bar b: its fundamental the note's at the bar's length, and the overtones the
    register's (research 1.2) as far as the arch reaches them."""
    midi = LO + b; f0 = hz(midi); L, w = geom(b)

    def fr(x):
        d, c, p = x
        return bending(L, w, profile(L, d, c, p), 3)[0]

    def solve(fun, x0, lo, hi):  # (damped Newton, numerical Jacobian, clamped; least squares if it cannot reach)
        x = np.array(x0, float)
        for _ in range(60):
            r = fun(x)
            if np.max(np.abs(r)) < 1e-6: break
            J = np.zeros((len(r), len(x)))
            for j in range(len(x)):
                dx = np.zeros(len(x)); dx[j] = 1e-5 * max(abs(x[j]), 1e-2)
                J[:, j] = (fun(np.clip(x + dx, lo, hi)) - r) / dx[j]
            step = np.linalg.lstsq(J, -r, rcond=None)[0]
            x = np.clip(x + 0.6 * step, lo, hi)
        return x

    full = lambda x: x
    if midi <= 67:
        r3 = 10.0 if midi <= 62 else 9.6
        x = solve(lambda x: (lambda f: np.array([f[0] / f0 - 1, (f[1] / f[0] - 4.0) / 4, (f[2] / f[0] - r3) / r3]))(fr(x)),
                  [0.75 * T, 0.6, 2.0], [0.0, 0.3, 1.2], [HMAX * T, 0.95, 12.0])
    elif midi <= 79:
        x = solve(lambda x: (lambda f: np.array([f[0] / f0 - 1, (f[1] / f[0] - 4.0) / 4]))(fr([x[0], x[1], 2.0])),
                  [0.6 * T, 0.55], [0.0, 0.3], [HMAX * T, 0.95])
        x = [x[0], x[1], 2.0]
    else:
        x = solve(lambda x: np.array([fr([x[0], 0.55, 2.0])[0] / f0 - 1]), [0.4 * T], [0.0], [HMAX * T])
        x = [x[0], 0.55, 2.0]
    return L, w, x[0], x[1], x[2]


def radiation(L, w, shape_xy, f, face_h=None):
    """|p| (arbitrary units) per unit modal velocity, rms over the half space above: the moving face's Rayleigh
    integral times the two faces' short circuit round the edge."""
    k = 2 * math.pi * f / C_AIR
    nx, ny = shape_xy.shape
    x = (np.arange(nx) + 0.5) * L / nx - L / 2
    y = (np.arange(ny) + 0.5) * (face_h or w) / ny - (face_h or w) / 2
    dA = (L / nx) * ((face_h or w) / ny)
    th = np.linspace(0, math.pi / 2, 24, endpoint=False) + math.pi / 96
    ph = np.linspace(0, 2 * math.pi, 48, endpoint=False)
    P, Wt = 0.0, 0.0
    for t in th:
        for p in ph:
            ux, uy = math.sin(t) * math.cos(p), math.sin(t) * math.sin(p)
            ph_x = np.exp(-1j * k * x * ux); ph_y = np.exp(-1j * k * y * uy)
            I = ph_x @ shape_xy @ ph_y * dA
            P += abs(I) ** 2 * math.sin(t); Wt += math.sin(t)
    edge = (k * (face_h or w)) / math.sqrt(1 + (k * (face_h or w)) ** 2)
    return k * math.sqrt(P / Wt) * edge


def bar(b):
    midi = LO + b
    L, w, d, c, pp = tune(b)
    h = profile(L, d, c, pp)
    fb, Xb = bending(L, w, h, 8)
    ft, Xt = torsion(L, w, h, 3)
    fl, Xl = lateral(L, w, h, 3)
    xs = np.linspace(0, L, NE + 1)
    at = lambda X: np.array([np.interp(STRIKE * L, xs, X[:, m]) for m in range(X.shape[1])])
    # (the modal mass: the fundamental's at the stroke; every shape scaled to it)
    m0 = 1 / at(Xb)[0] ** 2
    sq = math.sqrt(m0)
    exc_b = at(Xb) * sq
    exc_t = at(Xt) * (OFFSET * w) * sq
    exc_l = np.zeros(3)  # (a vertical stroke does not drive the in-plane bending: the engine's small share kept)
    ny = 9
    yy = ((np.arange(ny) + 0.5) / ny - 0.5) * w
    xm = (xs[:-1] + xs[1:]) / 2
    shp = lambda X, m: np.interp(xm, xs, X[:, m]) * sq
    rad_b = [radiation(L, w, np.outer(shp(Xb, m), np.ones(ny)), fb[m]) for m in range(8)]
    rad_t = [radiation(L, w, np.outer(shp(Xt, m), yy), ft[m]) for m in range(3)]
    rad_l = [radiation(L, w, np.outer(shp(Xl, m), np.ones(3)), fl[m], face_h=T) for m in range(3)]
    # the cords: the fundamental's two nodes
    s0 = Xb[:, 0]
    nodes = [xs[i] - s0[i] * (xs[i + 1] - xs[i]) / (s0[i + 1] - s0[i]) for i in range(len(s0) - 1) if s0[i] * s0[i + 1] < 0]
    cord = np.array([sum(np.interp(xn, xs, Xb[:, m]) ** 2 for xn in nodes) * m0 for m in range(8)])
    return dict(midi=midi, L=L, w=w, d=d, c=c, p=pp, hmin=float(h.min()), f1=fb[0], arch=None, fb=fb, ft=ft, fl=fl,
                exc_b=exc_b, exc_t=exc_t, exc_l=exc_l, rad_b=np.array(rad_b), rad_t=np.array(rad_t), rad_l=np.array(rad_l),
                cord=cord, m0=m0, nodes=nodes)


def main():
    B = [bar(b) for b in range(N)]
    # the cords' dashpot: F3's second mode at SUPPORT_REF of the free bar's T60 (25 s x (175 / f)^0.75 for the bar)
    f_ref = B[0]['fb'][1]
    free_rate = 6.91 / (25 * (175 / f_ref) ** 0.75)
    Ccord = (free_rate / SUPPORT_REF - free_rate) / B[0]['cord'][1]
    print(' note   L mm  w mm  arch d mm  c  p  hmin  f1/note  r2    r3    r4   tors  lat  | exc 2 3 4 t | rad 1 2 3 4 t l (re 1) | T60 x 2 3 4')
    rows = []
    for x in B:
        f1 = x['fb'][0]
        r = [x['fb'][m] / f1 for m in range(4)] + [x['ft'][0] / f1, x['fl'][0] / f1]
        hi = sorted([(x['fb'][m] / f1, 'b', m) for m in range(4, 8)] + [(x['ft'][m] / f1, 't', m) for m in (1, 2)] +
                    [(x['fl'][m] / f1, 'l', m) for m in (1, 2)])[:8]
        exc = list(x['exc_b'][:4]) + [x['exc_t'][0], 0.0]
        rad = [x['rad_b'][m] / x['rad_b'][0] for m in range(4)] + [x['rad_t'][0] / x['rad_b'][0], x['rad_l'][0] / x['rad_b'][0]]
        sup = []
        for m in range(4):
            fr = 6.91 / (25 * (175 / x['fb'][m]) ** 0.75)
            sup.append(fr / (fr + Ccord * x['cord'][m]))
        sup += [SUPPORT_REF, SUPPORT_REF]
        hexc = [abs(x['exc_b'][m]) if k == 'b' else abs(x['exc_t'][m]) if k == 't' else 0.0 for _, k, m in hi]
        hrad = [(x['rad_b'][m] if k == 'b' else x['rad_t'][m] if k == 't' else x['rad_l'][m]) / x['rad_b'][0] for _, k, m in hi]
        rows.append(dict(r=r, exc=exc, rad=rad, sup=sup, hr=[h[0] for h in hi], hexc=hexc, hrad=hrad, f1=f1 / hz(x['midi']), m0=x['m0']))
        print('%4d %6.0f %5.1f %6.2f %5.2f %4.1f %5.2f %6.3f %5.2f %5.2f %5.2f %5.2f %5.2f | %s | %s | %s' % (
            x['midi'], x['L'] * 1e3, x['w'] * 1e3, x['d'] * 1e3, x['c'], x['p'], x['hmin'] * 1e3, f1 / hz(x['midi']), r[1], r[2], r[3], r[4], r[5],
            ' '.join('%.2f' % abs(e) for e in exc[1:5]), ' '.join('%.2f' % v for v in rad[1:]), ' '.join('%.2f' % v for v in sup[1:4])))
    if '-emit' in sys.argv:
        L = ['// Generated by tools/vibbar.py -emit: the vibraphone\'s 37 bars computed (arched Timoshenko beams,',
             '// research/vibraphone.md 1). Per bar: ratios (bending 1-4, torsion 1, lateral 1), the shapes at the stroke',
             '// (unit modal mass, the fundamental\'s 1), radiation against the bending fundamental\'s, the cords\' share of',
             '// each mode\'s T60, the eight next modes\' ratios, shapes and radiation; the modal mass (kg) at the stroke.',
             '#pragma once', 'namespace pajupilli {', 'namespace vibbar {', 'constexpr int kN = %d;' % N, 'struct Bar { float r[6], exc[6], rad[6], sup[6], hr[8], hexc[8], hrad[8], m0; };',
             'constexpr Bar kBars[%d] = {' % N]
        num = lambda v: (lambda t: t + ('' if ('.' in t or 'e' in t) else '.0') + 'f')('%.5g' % v)
        fl = lambda a: '{' + ', '.join(num(v) for v in a) + '}'
        for x in rows:
            L.append('    {%s, %s, %s, %s, %s, %s, %s, %s},' % (fl(x['r']), fl([abs(e) for e in x['exc']]), fl(x['rad']), fl(x['sup']),
                                                               fl(x['hr']), fl(x['hexc']), fl(x['hrad']), num(x['m0'])))
        L += ['};', '}  // namespace vibbar', '}  // namespace pajupilli', '']
        open(os.path.join(ROOT, 'src', 'vibbar_data.h'), 'w').write('\n'.join(L))
        print('wrote src/vibbar_data.h')


if __name__ == '__main__':
    main()
