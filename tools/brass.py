#!/usr/bin/env python3
"""Transfer-matrix (frequency-domain) model of the brass instruments in
src/brass.cc, to design their bores and check the waveguide (./pajupilli -imp):
the mouthpiece (the cup a volume, the throat and backbore resolved), the bore
from the throat to the bell, the valve loops added in the cylindrical
section, the bell's radiation load as in src/bore.cc and src/horn.cc (the
unflanged pipe: the end-correction mass, a resistance and a series R-C side by
side). Prints the input impedance peaks
seen by the lips, per valve combination, with the partial number and cents
against the harmonic series of the open horn's nominal fundamental.

    tools/brass.py [-inst horn] [-valves 0|2|1|12|23|13|123 ...] [-fit]

Mirrors src/brass.cc (kHornBore, the cup, the valve loops); keep the two in step.
"""
import math, sys
import numpy as np

rho, c, nu = 1.18, 349.5, 1.56e-5   # src/bore.h

def bessel_bell(x0, x1, d0, d1, eps):
    """Points (mm) of a Bessel horn r = B (xa - x)^-eps through (x0, d0), (x1, d1)."""
    # (xa - x0) / (xa - x1) = (d1 / d0)^(1 / eps)
    q = (d1 / d0) ** (1 / eps)
    xa = (q * x1 - x0) / (q - 1)
    pts = []
    for k in range(25):
        u = k / 24
        y = (xa - x1) * ((xa - x0) / (xa - x1)) ** (1 - u)  # denser near the mouth
        x = xa - y
        pts.append((x, d1 * ((xa - x1) / y) ** eps))
    return pts


def diam(profile, x):
    for (x0, d0), (x1, d1) in zip(profile, profile[1:]):
        if x <= x1:
            return d0 + (d1 - d0) * (x - x0) / max(1e-9, x1 - x0)
    return profile[-1][1]


def hermite_blend(f, xk, half, step=25.0):
    """Points (mm) of a smooth (C1) path replacing f around a kink at xk."""
    xa, xb = xk - half, xk + half
    da, db = f(xa), f(xb)
    sa, sb = f(xa) - f(xa - 1), f(xb + 1) - f(xb)
    n = max(2, int(round(2 * half / step)))
    pts = []
    for k in range(n + 1):
        t = k / n
        h00, h10 = 2 * t ** 3 - 3 * t ** 2 + 1, t ** 3 - 2 * t ** 2 + t
        h01, h11 = -2 * t ** 3 + 3 * t ** 2, t ** 3 - t ** 2
        pts.append((xa + t * (xb - xa), h00 * da + h10 * (xb - xa) * sa + h01 * db + h11 * (xb - xa) * sb))
    return pts


def horn_profile(L=3830.1, bell=439.1, eps=0.7306, dBellStart=68.7, dMouth=305.0, cone=(1919.3, 11.6),
                 blend=400.0):
    """The single F horn's bore, mm from the lips: throat, backbore, leadpipe,
    the cylindrical valve section, the long cone to the bell, a Bessel flare.
    The leadpipe and the cone meet the cylinder smoothly (Hermite blends over
    +-blend mm): a kink reflects, and every other partial came out 2-3 dB weaker.
    The flare (length, exponent, where it starts) and the cone's start are
    fitted for the most even partials 3..16, the length to put them on F1's
    series."""
    xb = L - bell
    base = [(0.0, 4.4), (11.6, 4.4), (60.0, 8.0), (700.0, 11.6), cone, (xb, dBellStart)]
    base += bessel_bell(xb, L, dBellStart, dMouth, eps)[1:]
    if not blend:
        return base
    f = lambda x: diam(base, x)
    out = []
    knots = [700.0, cone[0]]
    i = 0
    for x, d in base:
        while i < len(knots) and x > knots[i] - blend:
            out += hermite_blend(f, knots[i], blend)
            i += 1
        if out and x <= out[-1][0]:
            continue
        out.append((x, d))
    return out


def with_hand(profile, share=None, length=None):
    """The player's hand in the bell, as src/horn.cc has it (research/horns.md 4.3): the bell's last `length`
    mm narrowed, the hand's share of the area growing as the square of the way in to `share` at the mouth
    (PJ_HORN_HAND, PJ_HAND_SHARE, PJ_HAND_MM as there: 1, 0.45, 110)."""
    import os
    share = float(os.environ.get('PJ_HORN_HAND', 1)) * float(os.environ.get('PJ_HAND_SHARE', 0.45)) if share is None else share
    length = float(os.environ.get('PJ_HAND_MM', 110)) if length is None else length
    share = min(max(share, 0.0), 0.95)
    if share <= 0:
        return profile
    # (the main slide pushed in for it: PJ_HAND_CUT_MM (32) of the cylinder after the valves, from 1200 mm)
    cut = float(os.environ.get('PJ_HAND_CUT_MM', 32)) * share / 0.45
    profile = [(x, d) for x, d in profile if x <= 1200.0] + [(1200.0, diam(profile, 1200.0))] + \
              [(x - cut, d) for x, d in profile if x - cut > 1200.0]
    L = profile[-1][0]
    x0 = L - length
    out = [(x, d) for x, d in profile if x <= x0]
    for k in range(45):  # (every 2.5 mm through the hand)
        x = x0 + length * k / 44
        s = (x - x0) / length
        out.append((x, diam(profile, x) * math.sqrt(1 - share * s * s)))
    return out


HORN = dict(
    name='horn', transpose=-7, f0=43.654,  # F1: the open F horn's nominal fundamental
    profile=with_hand(horn_profile()),
    cup=1.5e-6,          # cup volume (m^3), lumped at the lips
    throat=5.6,          # the throat starts here (mm): the cup is above it
    # Valves: junction on the bore (mm from the lips), the loop's added length (mm), bore (mm).
    valves={'1': (950.0, 477.8, 11.6), '2': (1000.0, 228.1, 11.6), '3': (1050.0, 741.0, 11.6)},
    semis={'1': 2, '2': 1, '3': 3, '4': 5},
)


def tube_step(w, L, a, Z):
    S = np.pi * a * a
    kap = 2.94 * rho * np.sqrt(nu) / (S * a)
    Zs = 1j * w * rho / S + kap * np.sqrt(1j * w); Ys = 1j * w * S / (rho * c * c)
    g = np.sqrt(Zs * Ys); Zc = np.sqrt(Zs / Ys)
    ch, sh = np.cosh(g * L), np.sinh(g * L)
    return (ch * Z + Zc * sh) / (sh / Zc * Z + ch)


def bell_load(w, a):
    # The unflanged pipe (Silva et al. 2009: reflection -(1 + 0.167 s) / (1 + 1.393 s + 0.457 s^2),
    # s = j ka) as src/horn.cc has it: the end correction's mass 0.613 a, a resistance 1.505 rho c / S
    # (these two are src/bore.cc's low-ka load) and a resistance 2.979 rho c / S in series with the
    # compliance of 0.125 a of the opening's air, all three side by side.
    S = np.pi * a * a
    z0 = rho * c / S; s = 1j * w * a / c
    return z0 / (1 / (0.6130 * s) + 1 / 1.5052 + 1 / (2.9792 + 1 / (0.12512 * s)))


def Zin(spec, f, pressed='', step=2.0, loops=None, slide=0.0):
    """Input impedance at the lips (Pa s / m^3). pressed: the valves down
    ('13'); slide: the slide's extension (mm of added tube, in its cylinder)."""
    w = 2 * np.pi * np.asarray(f, float)
    prof = spec['profile']
    L = prof[-1][0]
    Z = bell_load(w, 0.5e-3 * prof[-1][1])
    # Insertions, bottom up: a pressed valve's loop (a cylinder) at its port;
    # the slide's extra tube in the middle of the slide.
    loops = loops or {}
    ins = [(spec['valves'][v][0], loops.get(v, spec['valves'][v][1]), spec['valves'][v][2]) for v in pressed]
    ins.sort(reverse=True)
    # The slide: every step between its ends stretched alike (as src/horn.cc
    # stretches its cells), adding `slide` mm of tube.
    st = 1.0
    if slide and 'slide' in spec:
        x0, x1 = spec['slide']
        st = 1 + slide / (x1 - x0)
    def run(xa, xb):  # the bore from xb down to xa (xa < xb)
        nonlocal Z
        cuts = [xa, xb]
        if st != 1:
            cuts += [x for x in spec['slide'] if xa < x < xb]
        cuts = sorted(cuts, reverse=True)
        for hi_, lo_ in zip(cuts, cuts[1:]):
            n = max(1, int(math.ceil((hi_ - lo_) / step)))
            k = st if st != 1 and spec['slide'][0] <= 0.5 * (hi_ + lo_) <= spec['slide'][1] else 1
            for j in range(n):
                xm = hi_ - (hi_ - lo_) * (j + 0.5) / n
                Z = tube_step(w, (hi_ - lo_) / n * k * 1e-3, 0.5e-3 * diam(prof, xm), Z)
    x = L
    for xs, add, dv in ins + [(spec['throat'], 0, 0)]:
        run(xs, x)
        x = xs
        if add:
            n = max(1, int(math.ceil(add / step)))
            for j in range(n):
                Z = tube_step(w, add / n * 1e-3, 0.5e-3 * dv, Z)
    # The cup in parallel at the lips.
    return 1 / (1 / Z + 1j * w * spec['cup'] / (rho * c * c))


def peaks(spec, pressed='', fmax=1400, **kw):
    f = np.arange(15, fmax, 0.25)
    Y = np.log(np.abs(Zin(spec, f, pressed, **kw)))
    i = np.where((Y[1:-1] > Y[:-2]) & (Y[1:-1] > Y[2:]))[0] + 1
    d = 0.5 * (Y[i - 1] - Y[i + 1]) / (Y[i - 1] - 2 * Y[i] + Y[i + 1])
    return f[i] + d * 0.25, Y[i]


def semis(spec, pressed):
    return sum(spec['semis'][v] for v in pressed)


def report(spec, pressed='', position=1, **kw):
    """Peaks: (partial, Hz, cents vs the nominal series, dB). position: the slide's."""
    s = semis(spec, pressed) + position - 1
    if position > 1:
        kw['slide'] = spec['slides'][position - 1]
    f0 = spec['f0'] * 2 ** (-s / 12)
    pk, lv = peaks(spec, pressed, fmax=spec.get('fmax', 1400), **kw)
    out = []
    for f, l in zip(pk, lv):
        n = max(1, round(f / f0))
        out.append((n, f, 1200 * math.log2(f / (n * f0)), 20 / math.log(10) * l))
    return out


def mean_err(r, lo, hi):
    return np.mean([cc for n, f, cc, l in r if lo <= n <= hi])


def fit_loops(spec):
    """Loop lengths that put partials lo..hi of each single valve on its semitones."""
    lo, hi = spec.get('fitPartials', (4, 12))
    res = {}
    for v in spec['valves']:
        th = spec['profile'][-1][0] * (2 ** (spec['semis'][v] / 12) - 1)  # a cylinder's share
        a, b = 0.6 * th, 1.5 * th
        for _ in range(40):
            mid = 0.5 * (a + b)
            if mean_err(report(spec, v, loops={v: mid}), lo, hi) > 0: a = mid
            else: b = mid
        res[v] = 0.5 * (a + b)
    return res


def fit_slide(spec):
    """The slide's extension (mm of tube) per position 1..7: partials lo..hi on its semitones."""
    lo, hi = spec.get('fitPartials', (2, 8))
    out = [0.0]
    for pos in range(2, 8):
        th = spec['profile'][-1][0] * (2 ** ((pos - 1) / 12) - 1)
        a, b = 0.6 * th, 1.6 * th
        for _ in range(40):
            mid = 0.5 * (a + b)
            spec['slides'][pos - 1] = mid
            if mean_err(report(spec, '', pos), lo, hi) > 0: a = mid
            else: b = mid
        out.append(0.5 * (a + b))
        spec['slides'][pos - 1] = out[-1]
    return out


# Smith-Watkins B-flat trumpet, Kelly Screamer mouthpiece (Bilbao & Chick 2013,
# Fig. 7, digitised: research/trumpet.md 1.3). x from the throat entry.
TRUMPET = dict(
    name='trumpet', transpose=-2, f0=116.54 / 2 ** (-0 / 12),  # B-flat 2's series (sounding)
    # (+44.9 mm at 400 mm: the main tuning slide pulled for warm, breathed air.)
    profile=[(0.0, 4.16), (1.9, 4.07), (6.0, 4.07), (42.4, 5.79), (47.4, 6.2), (52.5, 6.49), (57.2, 6.8), (62.3, 7.1), (67.3, 7.49), (77.4, 8.1), (77.9, 9.69), (78.4, 9.58), (78.9, 8.7), (81.2, 8.7), (86.3, 8.8), (88.2, 8.7), (150.5, 10.08), (200.4, 10.78), (250.4, 11.38), (275.4, 11.71), (308.3, 11.75), (400.0, 11.75), (761.4, 11.75), (776.2, 11.79), (876.5, 11.79), (976.4, 12.89), (1016.2, 13.8), (1066.2, 14.87), (1076.3, 15.3), (1116.5, 16.49), (1166.4, 18.29), (1176.2, 18.76), (1216.4, 20.51), (1277.4, 24.52), (1323.3, 29.94), (1338.8, 33.09), (1352.4, 36.57), (1362.5, 40.42), (1378.3, 49.37), (1383.3, 54.58), (1389.3, 60.29), (1393.8, 66.64), (1398.8, 73.67), (1402.9, 81.41), (1406.4, 89.98), (1410.8, 99.44), (1413.4, 109.9), (1416.5, 126.77)],
    cup=0.92e-6,
    throat=3.7,  # half a cell at 48 kHz
    valves={'1': (765.0, 182.8, 11.75), '2': (710.0, 89.1, 11.75), '3': (655.0, 281.6, 11.75)},
    ring={'13': 30.9, '123': 57.5},  # the 3rd slide out (mm of tube)
    semis={'1': 2, '2': 1, '3': 3},
    fitPartials=(3, 8), fmax=2000,
)

# CC tuba, 4 valves (research/tuba.md 2.2): the smooth bore fitted 2026-12-06 (tools/tubafit.py -spline -lsq
# -wbend 0.1) to the BE994's open resonances transposed to C and to every valve combination moving them evenly,
# with a main tuning slide of 130 mm of tube at 1.5 m; src/brass.cc kTubaBore, kTubaValves.
TUBA = dict(
    name='tuba', transpose=0, f0=32.703,
    profile=[(0.0, 8.30), (14.0, 8.30), (90.0, 13.00), (114.0, 13.11), (138.0, 13.22), (162.0, 13.34),
             (186.0, 13.45), (210.0, 13.57), (234.0, 13.70), (258.0, 13.82), (282.0, 13.95), (306.0, 14.07),
             (330.0, 14.21), (354.0, 14.34), (378.0, 14.47), (402.0, 14.61), (426.0, 14.75), (450.0, 14.89),
             (474.0, 15.04), (498.0, 15.19), (522.0, 15.34), (546.0, 15.50), (570.0, 15.66), (594.0, 15.82),
             (618.0, 15.99), (642.0, 16.15), (666.0, 16.32), (690.0, 16.50), (714.0, 16.67), (738.0, 16.84),
             (762.0, 17.02), (786.0, 17.19), (810.0, 17.36), (834.0, 17.54), (858.0, 17.71), (882.0, 17.88),
             (906.0, 18.05), (930.0, 18.22), (954.0, 18.41), (978.0, 18.59), (1002.0, 18.78), (1026.0, 18.97),
             (1050.0, 19.17), (1074.0, 19.36), (1098.0, 19.56), (1122.0, 19.75), (1146.0, 19.95), (1170.0, 20.13),
             (1194.0, 20.32), (1218.0, 20.50), (1242.0, 20.67), (1266.0, 20.84), (1290.0, 21.00), (1314.0, 21.15),
             (1338.0, 21.29), (1362.0, 21.42), (1386.0, 21.53), (1410.0, 21.64), (1434.0, 21.73), (1458.0, 21.82),
             (1482.0, 21.91), (1500.0, 21.97), (1630.0, 21.97), (1636.0, 21.99), (1660.0, 22.06), (1684.0, 22.13),
             (1708.0, 22.20), (1732.0, 22.26), (1756.0, 22.32), (1780.0, 22.38), (1804.0, 22.44), (1828.0, 22.50),
             (1852.0, 22.55), (1876.0, 22.61), (1900.0, 22.67), (1924.0, 22.73), (1948.0, 22.79), (1972.0, 22.85),
             (1996.0, 22.92), (2020.0, 22.99), (2044.0, 23.06), (2068.0, 23.14), (2092.0, 23.23), (2116.0, 23.32),
             (2140.0, 23.41), (2164.0, 23.51), (2188.0, 23.61), (2212.0, 23.72), (2236.0, 23.83), (2260.0, 23.95),
             (2284.0, 24.07), (2308.0, 24.20), (2332.0, 24.32), (2356.0, 24.46), (2380.0, 24.59), (2404.0, 24.73),
             (2428.0, 24.88), (2452.0, 25.02), (2476.0, 25.18), (2500.0, 25.33), (2524.0, 25.49), (2548.0, 25.65),
             (2572.0, 25.82), (2596.0, 25.99), (2620.0, 26.17), (2644.0, 26.34), (2668.0, 26.52), (2692.0, 26.71),
             (2716.0, 26.90), (2740.0, 27.09), (2764.0, 27.28), (2788.0, 27.48), (2812.0, 27.68), (2836.0, 27.89),
             (2860.0, 28.10), (2884.0, 28.33), (2908.0, 28.56), (2932.0, 28.81), (2956.0, 29.06), (2980.0, 29.32),
             (3004.0, 29.59), (3028.0, 29.87), (3052.0, 30.16), (3076.0, 30.46), (3100.0, 30.76), (3124.0, 31.07),
             (3148.0, 31.38), (3172.0, 31.71), (3196.0, 32.03), (3220.0, 32.37), (3244.0, 32.71), (3268.0, 33.05),
             (3292.0, 33.40), (3316.0, 33.75), (3340.0, 34.11), (3364.0, 34.47), (3388.0, 34.84), (3412.0, 35.21),
             (3436.0, 35.58), (3460.0, 35.95), (3484.0, 36.32), (3508.0, 36.70), (3532.0, 37.08), (3556.0, 37.46),
             (3580.0, 37.87), (3604.0, 38.28), (3628.0, 38.71), (3652.0, 39.15), (3676.0, 39.60), (3700.0, 40.05),
             (3724.0, 40.52), (3748.0, 40.99), (3772.0, 41.47), (3796.0, 41.95), (3820.0, 42.43), (3844.0, 42.92),
             (3868.0, 43.41), (3892.0, 43.89), (3916.0, 44.38), (3940.0, 44.86), (3964.0, 45.34), (3988.0, 45.82),
             (4012.0, 46.29), (4036.0, 46.75), (4060.0, 47.21), (4084.0, 47.67), (4088.8, 47.76), (4223.9, 52.53),
             (4343.9, 57.78), (4450.6, 63.56), (4545.6, 69.91), (4630.0, 76.90), (4705.0, 84.59), (4771.7, 93.04),
             (4831.0, 102.34), (4883.8, 112.57), (4930.7, 123.83), (4972.4, 136.21), (5009.5, 149.82),
             (5042.4, 164.80), (5071.8, 181.27), (5097.8, 199.39), (5121.0, 219.32), (5141.6, 241.24),
             (5159.9, 265.36), (5176.2, 291.89), (5190.7, 321.06), (5203.6, 353.16), (5215.1, 388.46),
             (5225.2, 427.29), (5234.3, 470.00)],
    cup=9.0e-6, throat=9.0,  # half a cell at 20 kHz
    valves={'1': (1180.5, 626.2, 20.22), '2': (1080.5, 293.7, 19.42), '3': (1280.5, 980.6, 20.94), '4': (1380.5, 1751.6, 21.51)},
    semis={'1': 2, '2': 1, '3': 3, '4': 5},
    fitPartials=(2, 10), fmax=600,
)

# Tenor trombone with F attachment: the large-bore tenor trombone (Bilbao & Chick 2013, Fig. 7;
# research/trombone.md), x from the throat, the tuning slide pulled 75 mm.
# The slide (62.6..1567.4 mm) stretches; 'slides': mm of tube per position.
TROMBONE = dict(
    name='trombone', transpose=0, f0=58.27,
    profile=[(0.0, 8.0), (2.5, 7.23), (17.5, 7.69), (22.5, 8.08), (27.5, 8.37), (32.5, 8.89), (42.5, 9.87), (47.5, 10.63), (52.6, 12.72), (57.6, 12.76), (62.6, 13.6), (662.5, 13.6), (737.7, 14.79), (892.3, 13.6), (1567.4, 13.6), (1639.4, 13.84), (1667.7, 14.23), (1720.0, 14.33), (1843.2, 14.43), (1878.3, 14.48), (1979.8, 15.16), (2180.2, 19.38), (2187.0, 19.38), (2289.1, 21.46), (2376.8, 24.44), (2389.3, 25.5), (2476.3, 29.98), (2488.9, 31.04), (2522.0, 33.07), (2562.1, 36.62), (2589.0, 39.0), (2600.3, 40.4), (2632.3, 44.75), (2676.1, 54.47), (2689.2, 60.53), (2705.5, 66.79), (2716.8, 73.69), (2726.2, 81.31), (2734.3, 90.03), (2743.1, 99.34), (2749.3, 109.61), (2755.6, 121.36), (2761.8, 133.91), (2771.8, 164.17), (2777.5, 181.15), (2781.8, 199.87), (2783.7, 213.74)],
    cup=9.0e-6, throat=5.6,
    valves={'F': (1673.0, 966.7, 13.9)}, semis={'F': 5},
    slide=(62.6, 1567.4), slides=[0, 171.9, 354.3, 546.8, 748.9, 960.8, 1183.9],
    fitPartials=(3, 8),
)

INSTS = {'horn': HORN, 'trumpet': TRUMPET, 'tuba': TUBA, 'trombone': TROMBONE}


if __name__ == '__main__':
    args = sys.argv[1:]
    combos, positions = [], []
    fit = False
    name = 'horn'
    while args:
        a = args.pop(0)
        if a == '-valves': combos.append(args.pop(0).replace('0', ''))
        elif a == '-pos': positions.append(int(args.pop(0)))
        elif a == '-inst': name = args.pop(0)
        elif a == '-fit': fit = True
    spec = INSTS[name]
    if fit:
        if spec['valves']:
            lp = fit_loops(spec)
            print('loops (mm):', {k: round(v, 1) for k, v in lp.items()})
            for v, add in lp.items():
                xv, _, dv = spec['valves'][v]
                spec['valves'][v] = (xv, add, dv)
        if 'slides' in spec:
            print('slide (mm):', [round(v, 1) for v in fit_slide(spec)])
    for pos in positions or [1]:
        for p in combos or ['']:
            r = report(spec, p, pos)
            print(f'pos {pos} valves {p or "0"}: ' + '  '.join(f'{n}:{f:.1f}({cc:+.0f}c,{l:.0f}dB)' for n, f, cc, l in r))
