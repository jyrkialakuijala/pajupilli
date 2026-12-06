#!/usr/bin/env python3
"""Refit the CC tuba's bore (src/brass.cc kTubaBore) on tools/brass.py's transfer matrices against the open
horn AND its valved series.

The bore of research/tuba.md 2.2 was fitted to the open resonances alone (one brass maker BE994, transposed to C,
4.3 c rms on peaks 2..12). Pressed valves then lowered partial 3 by about half what they lowered the others
(valve 1: partial 2 -226 c, 3 -106, 4 -207), so the valved notes on partial 3 (C#2..F#2) needed slide pulls of
150-613 mm (weaknesses.md, tuba). A valve adds cylinder to the air column; on a real tuba the valved series keep
the open series' shape, moved down evenly. This fit asks for both: the open peaks on the measured pattern, and
each valve combination's peaks 2..8 the open pattern moved by one amount (their spread about that move).

    tools/tubafit.py [-show] [-fit] [-w W] [-iter N]

-show prints the current bore's open and valved cents; -fit runs Nelder-Mead from the current parameters and
prints the new bore as BorePoints and the valve loops refitted (tools/brass.py's fit_loops).
"""
import math, sys, os
import numpy as np
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import brass

# BE994's peaks 2..12 in cents against the harmonic series (research/tuba.md 3.1).
BE994 = {2: 13, 3: -26, 4: -34, 5: 6, 6: 5, 7: -11, 8: 2, 9: 9, 10: -12, 11: 6, 12: 17}
# The valve combinations the note table and its alternates use (src/brass.cc kTubaNotes, kTubaAlt).
COMBOS = ['1', '2', '3', '4', '12', '23', '13', '24', '14', '123', '124', '234']
SEMIS = {'1': 2, '2': 1, '3': 3, '4': 5}
F0 = 32.703
D_VALVE, MOUTH, BLEND = 19.5, 470.0, 120.0

# The parameters (mm): the leadpipe's end (the cylinder's start), the cylinder's end, the cone's kink (x, d),
# the bell's start (x, d), the Bessel exponent, the length.
P0 = dict(xv=655.0, xc=1331.0, xb=3544.0, db=54.8, xbell=4260.0, dbell=127.8, eps=0.40, L=5053.2)
NAMES = list(P0)


def profile(p):
    base = [(0.0, 8.30), (14.0, 8.30), (90.0, 13.0), (p['xv'], D_VALVE), (p['xc'], p.get('dc', D_VALVE)), (p['xb'], p['db'])]
    if 'xb2' in p:  # (-kinks 2: a second kink in the long cone)
        base.append((p['xb2'], p['db2']))
    base.append((p['xbell'], p['dbell']))
    base += brass.bessel_bell(p['xbell'], p['L'], p['dbell'], MOUTH, p['eps'])[1:]
    f = lambda x: brass.diam(base, x)
    out, knots, i = [], [p['xv'], p['xc'], p['xb']] + ([p['xb2']] if 'xb2' in p else []), 0
    for x, d in base:
        while i < len(knots) and x > knots[i] - BLEND:
            out += brass.hermite_blend(f, knots[i], BLEND, step=24.0)
            i += 1
        if out and x <= out[-1][0]:
            continue
        out.append((x, d))
    return out


def valves_for(p, loops=None):
    """Valves 2, 1, 3, 4 spread over the cylinder's straight part, in that order, as now (800/900/1000/1100)."""
    a, b = p['xv'] + BLEND, p['xc'] - BLEND
    xs = {'2': a + 0.2 * (b - a), '1': a + 0.4 * (b - a), '3': a + 0.6 * (b - a), '4': a + 0.8 * (b - a)}
    base = loops or {'1': 638.6, '2': 300.8, '3': 999.1, '4': 1804.6}
    # (a loop's bore: the main bore's where it leaves it; a tapered valve section, -taper, gives each its own)
    prof = [(p['xv'], D_VALVE), (p['xc'], p.get('dc', D_VALVE))]
    return {v: (xs[v], base[v], round(brass.diam(prof, xs[v]), 2)) for v in '1234'}


def spec_for(p, loops=None, fixed_valves=None):
    return dict(name='tuba', transpose=0, f0=F0, profile=profile(p), cup=9.0e-6, throat=9.0,
                valves=fixed_valves or valves_for(p, loops), semis=SEMIS, fitPartials=(2, 10), fmax=450)


def peaks(spec, pressed, fmax=450.0):
    f = np.arange(12.0, fmax, 0.5)
    Y = np.log(np.abs(brass.Zin(spec, f, pressed, step=8.0)))
    i = np.where((Y[1:-1] > Y[:-2]) & (Y[1:-1] > Y[2:]))[0] + 1
    d = 0.5 * (Y[i - 1] - Y[i + 1]) / (Y[i - 1] - 2 * Y[i] + Y[i + 1])
    return f[i] + d * 0.5


def cents(spec, pressed, hi):
    """Peaks 2..hi, each by the partial nearest it, in cents against the combination's nominal series (the
    first peak, far from the pedal, not used)."""
    s = sum(SEMIS[v] for v in pressed)
    f0 = F0 * 2 ** (-s / 12)
    out = {}
    for f in peaks(spec, pressed):
        n = int(round(f / f0))
        if 2 <= n <= hi:
            c = 1200 * math.log2(f / (n * f0))
            if n not in out or abs(c) < abs(out[n]):
                out[n] = c
    return out


def cost(p, w=1.0, verbose=False):
    spec = spec_for(p)
    op = cents(spec, '', 12)
    eo = [op.get(n, 300) - BE994[n] for n in range(2, 13)]
    open_rms = math.sqrt(np.mean(np.square(eo)))
    spreads = {}
    for cmb in COMBOS:
        cv = cents(spec, cmb, 8)
        dev = [cv.get(n, 300) - op[n] for n in range(2, 9)]  # (a missing peak: 300 c, a bound, not a wall)
        dev = np.array(dev) - np.mean(dev)
        spreads[cmb] = math.sqrt(np.mean(np.square(dev)))
    v_rms = math.sqrt(np.mean(np.square(list(spreads.values()))))
    if verbose:
        print(f'open rms {open_rms:.1f} c (BE994 pattern), valved spread rms {v_rms:.1f} c')
        print('  open: ' + ' '.join(f'{n}:{op[n]:+.0f}' for n in range(2, 13)))
        for cmb in COMBOS:
            cv = cents(spec, cmb, 8)
            print(f'  {cmb:>4}: spread {spreads[cmb]:5.1f}  ' + ' '.join(f'{n}:{cv.get(n, 999) - op[n]:+.0f}' for n in range(2, 9)))
    return open_rms ** 2 + w * v_rms ** 2, open_rms, v_rms


def bounded(p):
    """Keep the shape physical: ordered knots, the cylinder within the valve block's reach, cones widening."""
    pen = 0.0
    lim = [('xv', 400, 900), ('xc', 1100, 2400), ('xb', 2000, 4100), ('db', 25, 110), ('xbell', 3600, 4700),
           ('dbell', 70, 250), ('eps', 0.3, 1.2), ('L', 4800, 5400)]
    for k, a, b in lim:
        if p[k] < a: pen += (a - p[k]) ** 2
        if p[k] > b: pen += (p[k] - b) ** 2
    if p['xc'] - p['xv'] < 600: pen += (600 - (p['xc'] - p['xv'])) ** 2
    if p['xb'] - p['xc'] < 400: pen += (400 - (p['xb'] - p['xc'])) ** 2
    if 'dc' in p:
        if p['dc'] < D_VALVE: pen += 1e3 * (D_VALVE - p['dc']) ** 2
        if p['dc'] > 26: pen += 1e3 * (p['dc'] - 26) ** 2
    if 'xb2' in p:
        if p['xb2'] - p['xb'] < 300: pen += (300 - (p['xb2'] - p['xb'])) ** 2
        if p['xbell'] - p['xb2'] < 300: pen += (300 - (p['xbell'] - p['xb2'])) ** 2
        s0 = (p['db'] - D_VALVE) / (p['xb'] - p['xc'])
        sm = (p['db2'] - p['db']) / (p['xb2'] - p['xb'])
        sb = (p['dbell'] - p['db2']) / (p['xbell'] - p['xb2'])
        if sm < s0: pen += 1e4 * (s0 - sm) ** 2
        if sb < sm: pen += 1e4 * (sm - sb) ** 2
        return pen
    if p['xbell'] - p['xb'] < 300: pen += (300 - (p['xbell'] - p['xb'])) ** 2
    if p['L'] - p['xbell'] < 500: pen += (500 - (p['L'] - p['xbell'])) ** 2
    # (the cones widen faster toward the bell: the kink's slope under the bell cone's)
    s1 = (p['db'] - D_VALVE) / (p['xb'] - p['xc'])
    s2 = (p['dbell'] - p['db']) / (p['xbell'] - p['xb'])
    if s2 < s1: pen += 1e4 * (s1 - s2) ** 2
    return pen


def fit(p0, w, iters):
    from scipy.optimize import minimize
    names = list(p0)
    sc = dict(dc=0.5, xv=50, xc=100, xb=200, db=5, xbell=100, dbell=10, eps=0.05, L=20.0, xb2=200, db2=5)
    scale = np.array([sc[k] for k in names])
    x0 = np.array([p0[k] for k in names])
    NAMES = names
    best = [1e18, None]
    def f(z):
        p = dict(zip(NAMES, x0 + z * scale))
        pen = bounded(p)
        if pen > 0:
            return 1e6 + pen
        c = cost(p, w)[0]
        if c < best[0]:
            best[0], best[1] = c, p
        return c
    minimize(f, np.zeros(len(NAMES)), method='Nelder-Mead',
             options=dict(maxiter=iters, xatol=1e-3, fatol=1e-3, initial_simplex=None, adaptive=True))
    return best[1]


def emit(p):
    pr = profile(p)
    pts = ', '.join(f'{{{x:.1f}, {d:.2f}}}' for x, d in pr)
    print(f'kTubaBore ({len(pr)} points, {pr[-1][0]:.1f} mm):')
    print(pts)


# ---- The smooth bore (-spline): the old fit's lumps were a change of taper where the valve cylinder met the long
# cone (~1.2-1.45 m): at partial 3's 3.5 m wavelength a corner even blended over 240 mm reflects, and it is what made
# the open partials 3, 4 flat and every valve lower partial 3 by half (a straight cone from 90 mm to the bell has
# neither). Here the bore from the shank to the bell is a monotone cubic (PCHIP) through knots at fixed places, its
# bending penalised, the valves where the leadpipe has widened to the valve bore, each loop the bore's own there.
KX = [90.0, 450.0, 900.0, 1400.0, 2000.0, 2700.0, 3400.0, 3900.0]


def sp_profile(p):
    from scipy.interpolate import PchipInterpolator
    xs = KX + [p['xbell']]
    ds = [13.0] + [p[f'd{i}'] for i in range(1, len(KX))] + [p['dbell']]
    # (the bell's own slope at its start, so the cone runs into it without a corner)
    pts = [(0.0, 8.30), (14.0, 8.30)]
    f = PchipInterpolator(xs, ds)
    x = 90.0
    while x < p['xbell'] - 1:
        pts.append((x, float(f(x))))
        x += 24.0
    pts += brass.bessel_bell(p['xbell'], p['L'], p['dbell'], MOUTH, p['eps'])
    return pts


def sp_valves(p, loops=None):
    prof = sp_profile(p)
    xs = {'2': p['xvalve'], '1': p['xvalve'] + 100, '3': p['xvalve'] + 200, '4': p['xvalve'] + 300}
    base = loops or {'1': 638.6, '2': 300.8, '3': 999.1, '4': 1804.6}
    return {v: (xs[v], base[v], round(brass.diam(prof, xs[v]), 2)) for v in '1234'}


def sp_spec(p, loops=None):
    return dict(name='tuba', transpose=0, f0=F0, profile=sp_profile(p), cup=9.0e-6, throat=9.0,
                valves=sp_valves(p, loops), semis=SEMIS, fitPartials=(2, 10), fmax=450)


def _combo(args):
    spec, cmb, hi = args
    return cmb, cents(spec, cmb, hi)


_POOL = None


def sp_cost(p, w=1.0, verbose=False, wbend=1.0):
    global _POOL
    import multiprocessing as mp
    if _POOL is None:
        _POOL = mp.get_context('fork').Pool(len(COMBOS) + 1)
    spec = sp_spec(p)
    res = dict(_POOL.map(_combo, [(spec, '', 12)] + [(spec, c, 8) for c in COMBOS]))
    op = res['']
    eo = [op.get(n, 300) - BE994[n] for n in range(2, 13)]
    open_rms = math.sqrt(np.mean(np.square(eo)))
    spreads = {}
    for cmb in COMBOS:
        dev = np.array([res[cmb].get(n, 300) - op.get(n, 300) for n in range(2, 9)])
        spreads[cmb] = math.sqrt(np.mean(np.square(dev - dev.mean())))
    v_rms = math.sqrt(np.mean(np.square(list(spreads.values()))))
    # (bending: the change of the diameter's slope between knots, per metre, against a cone's none)
    xs = KX + [p['xbell']]
    ds = [13.0] + [p[f'd{i}'] for i in range(1, len(KX))] + [p['dbell']]
    sl = [(ds[i + 1] - ds[i]) / (xs[i + 1] - xs[i]) * 1000 for i in range(len(xs) - 1)]
    bend = math.sqrt(np.mean(np.square(np.diff(sl))))
    if verbose:
        print(f'open rms {open_rms:.1f} c, valved spread rms {v_rms:.1f} c, bending {bend:.2f} mm/m per knot')
        print('  open: ' + ' '.join(f'{n}:{op.get(n, 300):+.0f}' for n in range(2, 13)))
        for cmb in COMBOS:
            print(f'  {cmb:>4}: spread {spreads[cmb]:5.1f}  ' + ' '.join(
                f'{n}:{res[cmb].get(n, 300) - op.get(n, 300):+.0f}' for n in range(2, 9)))
    return open_rms ** 2 + w * v_rms ** 2 + wbend * (10 * bend) ** 2, open_rms, v_rms


def sp_start():
    """The knots on the old bore (its cylinder included), so the fit starts where the old one ended."""
    old = profile(P0)
    p = {f'd{i}': round(brass.diam(old, KX[i]), 2) for i in range(1, len(KX))}
    p.update(xbell=P0['xbell'], dbell=P0['dbell'], eps=P0['eps'], L=P0['L'], xvalve=700.0)
    return p


def sp_bounded(p):
    pen = 0.0
    ds = [13.0] + [p[f'd{i}'] for i in range(1, len(KX))] + [p['dbell']]
    for a, b in zip(ds, ds[1:]):
        if b < a: pen += 1e3 * (a - b) ** 2  # (the bore never narrows)
    for k, a, b in [('xbell', 3950, 4700), ('eps', 0.3, 1.2), ('L', 4800, 5400), ('xvalve', 450, 1300)]:
        if p[k] < a: pen += (a - p[k]) ** 2
        if p[k] > b: pen += (p[k] - b) ** 2
    if p['L'] - p['xbell'] < 500: pen += (500 - (p['L'] - p['xbell'])) ** 2
    # (the valves' bore a CC tuba's: 19.5 (Yamaha YCB-822) .. 21.2 mm (Miraphone 1291's conical section))
    prof = sp_profile(p)
    for x in (p['xvalve'], p['xvalve'] + 300):
        d = brass.diam(prof, x)
        if d < 18.5: pen += 1e3 * (18.5 - d) ** 2
        if d > 21.5: pen += 1e3 * (d - 21.5) ** 2
    return pen


def sp_fit(p0, w, iters, wbend):
    from scipy.optimize import minimize
    names = list(p0)
    sc = {k: 1.0 for k in names}
    sc.update(xbell=60, dbell=6, eps=0.05, L=15, xvalve=60)
    scale = np.array([sc[k] for k in names])
    x0 = np.array([p0[k] for k in names])
    best = [1e18, None]
    def f(z):
        p = dict(zip(names, x0 + z * scale))
        pen = sp_bounded(p)
        if pen > 0:
            return 1e6 + pen
        c = sp_cost(p, w, wbend=wbend)[0]
        if c < best[0]:
            best[0], best[1] = c, p
            print(f'  {c:9.1f}', {k: round(v, 2) for k, v in p.items()}, flush=True)
        return c
    minimize(f, np.zeros(len(names)), method='Nelder-Mead', options=dict(maxiter=iters, adaptive=True, xatol=1e-3, fatol=1e-2))
    return best[1]


def sp_residuals(p, w=1.0, wbend=1.0):
    """The cost's terms as one vector for least squares: the open peaks against BE994's pattern, each valve
    combination's peaks 2..8 about their own mean move against the open's, the bending between knots."""
    global _POOL
    import multiprocessing as mp
    if _POOL is None:
        _POOL = mp.get_context('fork').Pool(len(COMBOS) + 1)
    spec = sp_spec(p)
    res = dict(_POOL.map(_combo, [(spec, '', 12)] + [(spec, c, 8) for c in COMBOS]))
    op = res['']
    r = [(op.get(n, 300) - BE994[n]) / math.sqrt(11) for n in range(2, 13)]
    sw = math.sqrt(w / (7 * len(COMBOS)))
    for cmb in COMBOS:
        dev = np.array([res[cmb].get(n, 300) - op.get(n, 300) for n in range(2, 9)])
        r += list(sw * (dev - dev.mean()))
    xs = KX + [p['xbell']]
    ds = [13.0] + [p[f'd{i}'] for i in range(1, len(KX))] + [p['dbell']]
    sl = [(ds[i + 1] - ds[i]) / (xs[i + 1] - xs[i]) * 1000 for i in range(len(xs) - 1)]
    r += list(10 * math.sqrt(wbend / (len(sl) - 1)) * np.diff(sl))
    return np.array(r)


def sp_lsq(p0, w, wbend, iters):
    """Least squares (trust region) on sp_residuals, the bounds of sp_bounded as one more residual."""
    from scipy.optimize import least_squares
    names = list(p0)
    sc = {k: 1.0 for k in names}
    sc.update(xbell=60, dbell=6, eps=0.05, L=15, xvalve=60)
    scale = np.array([sc[k] for k in names])
    x0 = np.array([p0[k] for k in names])
    def f(z):
        p = dict(zip(names, x0 + z * scale))
        r = sp_residuals(p, w, wbend)
        out = np.append(r, math.sqrt(sp_bounded(p)))
        print(f'  {float(np.sum(out ** 2)):9.1f}', {k: round(float(v), 2) for k, v in p.items()}, flush=True)
        return out
    out = least_squares(f, np.zeros(len(names)), diff_step=0.02, max_nfev=iters, method='trf')
    return dict(zip(names, x0 + out.x * scale))


if __name__ == '__main__':
    args = sys.argv[1:]
    w, iters, p = 1.0, 400, dict(P0)
    show = fitit = spline = False
    wbend = 1.0
    while args:
        a = args.pop(0)
        if a == '-w': w = float(args.pop(0))
        elif a == '-iter': iters = int(args.pop(0))
        elif a == '-show': show = True
        elif a == '-spline': spline = True
        elif a == '-wbend': wbend = float(args.pop(0))
        elif a == '-fit': fitit = True
        elif a == '-p': p.update(eval(args.pop(0)))  # (a dict literal of parameters to start from)
        elif a == '-taper': p['dc'] = float(args.pop(0))  # (the valve section widening to dc mm)
        elif a == '-kinks' and args.pop(0) == '2':  # (a second kink, starting on the line between the two)
            p['xb2'] = 0.5 * (p['xb'] + p['xbell']); p['db2'] = 0.5 * (p['db'] + p['dbell'])
    if spline:
        q = sp_start()
        for a in sys.argv:
            if a.startswith('{'): q.update(eval(a))
        sp_cost(q, w, verbose=True, wbend=wbend)
        if fitit:
            q = sp_lsq(q, w, wbend, iters) if '-lsq' in sys.argv else sp_fit(q, w, iters, wbend)
            print('params:', {k: round(v, 3) for k, v in q.items()})
            sp_cost(q, w, verbose=True, wbend=wbend)
            pr = sp_profile(q)
            print(f'kTubaBore ({len(pr)} points, {pr[-1][0]:.1f} mm):')
            print(', '.join(f'{{{x:.1f}, {d:.2f}}}' for x, d in pr))
            print('valves:', sp_valves(q))
        sys.exit(0)
    if show or not fitit:
        cost(p, w, verbose=True)
    if fitit:
        q = fit(p, w, iters)
        print('params:', {k: round(v, 3) for k, v in q.items()})
        cost(q, w, verbose=True)
        emit(q)
