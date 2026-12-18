#!/usr/bin/env python3
"""The harpsichord's soundboards as resonances (research/harpsichord.md, section 10).

The grand's board tool (tools/pianoboard.py: a spruce plate on a grid, here of 2 cm, its bars
bending as beams along their lines, its resonances, the patches that radiate, the broad
resonances above) run twice, on the two boards of a large North German double of the Hass kind
with a 16' (src/harpsichord.cc: 61 keys F1-F6, four choirs; each string a "key" of the piano's
engine, 244 in all, string c * 61 + n). Tags as research/harpsichord.md's: [web] read in a
source, [guess] chosen here, [fit] chosen against a target below.

  - the case: 2.74 x 1.00 m (J. A. Hass, Yale 4879.1960: 273.7 x 100 cm, c'' 34.0 cm) [web]; the
    board starts some 0.54 m from its front (two manuals, a wrestplank for four choirs, the gap
    for the jacks) and is 0.95 m wide inside the walls [guess]: with the 16' bass bridge where its
    scale puts it and its hitch pins 15 cm behind, the case comes out 2.7 m long. Coordinates as
    the grand's: x from the belly rail along the strings (the spine), y from the spine to the cheek;
  - the strings parallel to the spine, a key's four within its 13.75 mm (the octave 16.5 cm,
    Yale) [web]; each as long as src/harpsichord.cc makes it, plucked where its row plucks (an
    eighth to a third of it from the nut; the 16' a tenth to a quarter), the jacks' rows 1.5-4.5 cm
    before the board [guess]: the bridges follow from the scale. Their treble ends kept 7 cm (8')
    and 3 cm (4') from the belly rail, as on the instruments [guess];
  - the main board: the belly rail, the spine, the cheek, and the 8' hitch-pin rail as its back
    edge (Hass: the 16' bridge "has its own soundboard, attached to the right of the 8' hitchpin
    rail", Yale [web]; the rail on a frame, an inner bentside, held as the rim is [guess]); the
    rail 15 cm behind the 8' bridge, less in the treble (at most 45 % of the way to the 16'
    bridge) [fit: at 5 cm the c' bridge point was 12 times too stiff, 9.6e5 N/m, at 15 cm
    9.5e4]. On it the 8' bridge (both 8' choirs; beech, 13 x 16 mm) and the 4' bridge
    (10 x 12 mm); the 4' hitch-pin rail 3 cm behind the 4' bridge, a cut-off bar 15 cm before it,
    roughly parallel (the northern barring: "unbarred under the bridge ... a 'cutoff' soundbar
    that is roughly parallel to the bridge ... the hitch rail for the 4' strings", the 4' board
    "its own cutoff bar", beyond it "a few more soundbars to divide it up a bit irregularly",
    Sankey [web]); in that triangle by the spine and the belly rail two ribs across the grain and
    the rose (8 cm, a hole in the board) [guess]; bars 19 mm high, ribs 11 mm (a builder's 3/4"
    and 7/16", Sawmill Creek) [web]; the Dulcken's bridges 1.9-1.2 cm high, ribs and cross bar
    about 2 cm, the 4' rail 1 cm (arXiv 2511.09037) [web];
  - its thickness: 2.4 mm in the treble to 5-6 mm in the bass, about 4.3 mm behind the cut-off
    bar (the Dulcken 1755, measured at 497 points, arXiv 2511.09037) [web]: here 2.6 mm at the
    cheek to 5.0 mm at the spine's tail end, 4.3 mm in the triangle [guess];
  - spruce as there: E_L 11 GPa, E_L / E_R 8, 430 kg/m^3 [web]; the grain parallel to the
    spine (the Dulcken's about 80 degrees to the keyboard) [web];
  - the 16' board: the strip between the 8' hitch-pin rail and the bentside and tail, "a
    separate, slightly raised section" (Wikipedia on the 1734) [web], held all round; 3.0 mm, its
    own bridge of beech 14 x 18 mm, its hitch pins on the liner 15 cm behind it [guess];
  - the targets for the main board (research/harpsichord_clavi.md 2.6): at the 8' bridge's c'
    a static stiffness of 7.8e4 N/m and a first resonance near 110 Hz (Sankey) [web], one
    resonance per 17 Hz (Kottick: 36 modes from 0 to 600 Hz on a Flemish copy) [web]. Got:
    9.5e4 N/m, the strongest give under 400 Hz at 121 Hz, 35 under 600 Hz.

Each board's lowest resonances (the main board's 256, to 2.5 kHz; the 16' strip's 96, to 1.6
kHz), then broad ones above to 10 kHz (64, 32) as the grand's tail: each string's share random,
neighbours on a bridge alike, both 8' choirs as one; their size from the bridge's conductance
where the plate's own end, rising as a mass above; their sound the board's full radiation for
its area over its mass (a light board's: louder per unit of motion than the grand's strip
between ribs). A string's share of the other board's resonances is nought (the two meet only
through the air in the case, not built).

    tools/harpsichordboard.py          the resonances, the bridges' impedance
    tools/harpsichordboard.py -emit    and write src/harpsichordboard_data.h
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pianoboard as pb  # noqa: E402

CHOIRS, KEYS, LOW = 4, 61, 29          # 8' back, 8' front, 4', 16'; F1 .. F6
N = CHOIRS * KEYS
W = 0.95                               # the board's width at the belly rail (m)
KEY_W = 0.165 / 12                     # a key's width: the strings' spacing (m)
Y0 = 0.06                              # the lowest key's strings from the spine (m)
OFFSET = {0: -0.0015, 1: 0.0015, 2: 0.0045, 3: -0.0045}   # a choir's string within its key (m)
JACK = {0: -0.030, 1: -0.015, 2: -0.040, 3: -0.045}       # where its row plucks, before the board (m)
HITCH8, HITCH16 = 0.15, 0.15           # the 8' hitch-pin rail, the bentside: behind the bridge (m)
RAIL8_SHARE = 0.45                     # (the 8' rail no further than this share of the way to the 16' bridge)
MIN8, MIN4 = 0.07, 0.03                # the bridges' treble ends: no nearer the belly rail (m)
RAIL4, CUTOFF = 0.03, 0.15             # the 4' hitch-pin rail behind its bridge, the cut-off bar before it (m)
BEECH, SPRUCE = (12e9, 700.0), (11e9, 430.0)
GRID = 0.02                            # (finer than the grand's 2.5 cm: the boards are narrow by the rails)
MAIN_MODES, MAIN_TAIL, STRIP_MODES, STRIP_TAIL = 256, 64, 96, 32


def along(at, v, midi):
    """src/harpsichord.cc's along(): v given at keys, between them along the logarithm."""
    if midi <= at[0]:
        return v[0]
    for i in range(len(at) - 1):
        if midi <= at[i + 1]:
            return v[i] * (v[i + 1] / v[i]) ** ((midi - at[i]) / (at[i + 1] - at[i]))
    return v[-1]


def length(c, n):
    """The speaking length (m) of choir c's string on key n (src/harpsichord.cc)."""
    midi = LOW + n
    if c < 2:
        return 0.952 * along([29, 36, 48, 60, 72, 84, 89], [1.764, 1.617, 1.178, 0.711, 0.357, 0.179, 0.135], midi)
    if c == 2:
        return 0.952 * along([29, 48, 72, 89], [1.000, 0.605, 0.163, 0.058], midi)
    return along([29, 48, 60, 72, 89], [2.300, 1.900, 1.150, 0.620, 0.250], midi)


def beta(c, n):
    """Where its row plucks, a share of the string from the nut (src/harpsichord.cc, without its
    brilliance knob: the instrument's geometry)."""
    t = n / (KEYS - 1)
    return 0.15 + 0.20 * t if c == 2 else 0.10 + 0.15 * t if c == 3 else 0.125 + 0.20 * t


def raw_bridge(c, n):
    """The string's end on its bridge (x, y), m. Both 8' choirs end on the 8' bridge, the back
    row's nut and bridge theirs (the front row plucks 15 mm further from the same nut)."""
    cc = 0 if c == 1 else c
    L = length(cc, n)
    x = JACK[cc] + (1 - beta(cc, n)) * L
    x = max(x, MIN8 if cc == 0 else MIN4 if cc == 2 else 0.0)
    return x, Y0 + n * KEY_W + OFFSET[c]


def bridge_line(c):
    pts = [raw_bridge(c, n) for n in range(KEYS)]
    # (past its last strings 3 cm at both ends: the bar does not end at its last pin)
    (xa, ya), (xb, yb) = pts[0], pts[1]
    d = math.hypot(xb - xa, yb - ya)
    pts.insert(0, (xa - 0.03 * (xb - xa) / d, max(0.02, ya - 0.03 * (yb - ya) / d)))
    (xa, ya), (xb, yb) = pts[-2], pts[-1]
    d = math.hypot(xb - xa, yb - ya)
    pts.append((xb + 0.03 * (xb - xa) / d, min(W - 0.02, yb + 0.03 * (yb - ya) / d)))
    return pts


def rail8():
    return [(raw_bridge(0, n)[0] + min(HITCH8, RAIL8_SHARE * (raw_bridge(3, n)[0] - raw_bridge(0, n)[0])), Y0 + n * KEY_W)
            for n in range(KEYS)]


def bentside():
    return [(raw_bridge(3, n)[0] + HITCH16, Y0 + n * KEY_W) for n in range(KEYS)]


R8, BENT = rail8(), bentside()
MAIN_OUTLINE = [(0.0, 0.0), (0.0, W), (R8[-1][0], W)] + R8[::-1] + [(R8[0][0], 0.0)]
CHEEK = max(BENT[-1][0] - 0.02, R8[-1][0] + 0.06)  # (the cheek's end: the bentside starts)
STRIP_OUTLINE = [(R8[-1][0], W), (CHEEK, W)] + BENT[::-1] + [(BENT[0][0], 0.0), (R8[0][0], 0.0)] + R8


def cutoff_line():
    """The cut-off bar: CUTOFF before the 4' bridge, from the spine until it meets the belly rail."""
    pts = [(raw_bridge(2, 0)[0] - CUTOFF, 0.0)]
    for n in range(KEYS):
        x, y = raw_bridge(2, n)
        if x - CUTOFF <= 0.02:
            (xp, yp) = pts[-1]
            t = (xp - 0.02) / max(xp - (x - CUTOFF), 1e-9)
            pts.append((0.02, yp + t * (y - yp)))
            break
        pts.append((x - CUTOFF, y))
    return pts


def in_triangle(x, y):
    """Before the cut-off bar (by the spine and the belly rail)."""
    cl = cutoff_line()
    if y > cl[-1][1]:
        return False
    return x < float(np.interp(y, [p[1] for p in cl], [p[0] for p in cl]))


def rib_line(x0):
    """A rib across the grain at x0, from the spine to the cut-off bar."""
    cl = cutoff_line()
    xs, ys = [p[0] for p in cl], [p[1] for p in cl]
    # (where the bar is at x0: it runs from x = cl[0] at the spine down towards the belly rail)
    yend = float(np.interp(-x0, [-v for v in xs], ys))
    return [(x0, 0.02), (x0, yend - 0.02)]


CL = cutoff_line()
ROSE = (0.40 * CL[0][0], 0.40 * CL[-1][1], 0.04)
RIBS = [rib_line(0.30 * CL[0][0]), rib_line(0.62 * CL[0][0])]


def thickness_main(x, y, edge):
    if in_triangle(x, y):
        return 0.0043
    s = min(1.0, max(0.0, 0.6 * (1 - y / W) + 0.4 * x / R8[0][0]))
    return 0.0026 + (0.0050 - 0.0026) * s


def setup(which):
    """pianoboard's globals for one of the two boards; the keys on it."""
    pb.RHO, pb.E_L, pb.E_R = SPRUCE[1], SPRUCE[0], SPRUCE[0] / 8
    pb.D = GRID
    pb.GRAIN = 0.0
    pb.RIB_SPACING = None
    pb.BRIDGES = ()
    pb.N_KEYS = N
    if which == 'main':
        on = [k for k in range(1, N + 1) if (k - 1) // KEYS < 3]
        pb.OUTLINE = MAIN_OUTLINE
        pb.THICKNESS = thickness_main
        pb.N_MODES = MAIN_MODES
        bw, bh = 0.013, 0.016
        pb.BARS = [(bridge_line(0), bw, bh) + BEECH, (bridge_line(2), 0.010, 0.012) + BEECH,
                   ([(x + RAIL4, y) for x, y in bridge_line(2)], 0.012, 0.019) + SPRUCE,
                   (CL, 0.010, 0.019) + SPRUCE] + [(r, 0.008, 0.011) + SPRUCE for r in RIBS]
        pb.HOLES = [ROSE]
    else:
        on = [k for k in range(1, N + 1) if (k - 1) // KEYS == 3]
        pb.OUTLINE = STRIP_OUTLINE
        pb.THICKNESS = lambda x, y, e: 0.0030
        pb.N_MODES = STRIP_MODES
        pb.BARS = [(bridge_line(3), 0.014, 0.018) + BEECH]
        pb.HOLES = []
    first = raw_bridge((on[0] - 1) // KEYS, (on[0] - 1) % KEYS)
    pb.bridge_point = lambda k: raw_bridge((k - 1) // KEYS, (k - 1) % KEYS) if k in on else first
    return on


def tail(r, on, n_tail, z0, sm):
    """As pianoboard.tail(), on this board's keys: each bridge its own random shares, neighbours
    alike; both 8' choirs the same (one bridge, 3 mm apart). z0: the bridge's impedance where the
    plate's own resonances end; sm: the board's area over its mass (its full radiation)."""
    rng = np.random.default_rng(7)
    f0 = r['f'][-1]
    ratio = (pb.TAIL_TOP / f0) ** (1 / n_tail)
    f = f0 * ratio ** (np.arange(n_tail) + 0.75)
    phi = np.zeros((N, n_tail))
    vol = np.zeros((len(r['patch_pos']), n_tail))
    choirs = sorted({(k - 1) // KEYS for k in on} - {1})
    kern = np.exp(-0.5 * (np.arange(-20, 21) / 3.0) ** 2)
    for k in range(n_tail):
        spacing = f[k] * (ratio - 1)
        size = math.sqrt(4 * spacing / (z0 * f[k] / f0))
        for c in choirs:
            smooth = np.convolve(rng.standard_normal(KEYS + 40), kern, 'valid')[:KEYS]
            row = size * smooth / np.sqrt(np.mean(smooth ** 2))
            phi[c * KEYS:(c + 1) * KEYS, k] = row
            if c == 0:
                phi[KEYS:2 * KEYS, k] = row
        w = 2 * math.pi * f[k]
        for key in on:
            vol[r['key_patch'][key - 1], k] += phi[key - 1, k]
        vol[:, k] *= pb.C_AIR * math.sqrt(2 * math.pi * sm) / w / math.sqrt(np.sum(vol[:, k] ** 2))
    return f, phi, vol


def board(which):
    on = setup(which)
    r = pb.solve()
    off = [k - 1 for k in range(1, N + 1) if k not in on]
    r['phi'][off, :] = 0
    f, phi, vol = r['f'], r['phi'], r['patch_vol']
    # (the air the board loses to: its own motion's, not the made-up level's (pianoboard.py RAD_LOSS_MAKEUP, 0 since
    # 2026-12-18, the grand's pair heard B better))
    raw = vol if pb.RAD_LOSS_MAKEUP else r['patch_raw']
    eta = pb.loss_factors(f, r['patch_pos'], raw)
    widen = 1.0 + (pb.EVEN - 1.0) * np.clip(np.log(np.maximum(f, 1.0) / 250.0) / np.log(4.0), 0.0, 1.0)
    # (the bridge's impedance where the plate's own resonances end: 1 / its mean conductance over
    # the last half octave, the median over the board's keys)
    band = np.geomspace(f[-1] / 1.41, f[-1], 40)
    g = pb.conductance(f, phi[[k - 1 for k in on]].copy(), band, eta * widen)
    z0 = float(np.median(1 / np.mean(g, axis=0)))
    tf, tphi, tvol = tail(r, on, MAIN_TAIL if which == 'main' else STRIP_TAIL, z0, r['area'] / r['mass'])
    f = np.concatenate([f, tf])
    phi = np.concatenate([phi, tphi], axis=1)
    vol = np.concatenate([vol, tvol], axis=1)
    eta = pb.loss_factors(f, r['patch_pos'], np.concatenate([raw, tvol], axis=1))
    broad = np.arange(len(f)) >= pb.N_MODES
    widen = np.where(broad, np.maximum(pb.TAIL_ETA / eta, 1.0),
                     1.0 + (pb.EVEN - 1.0) * np.clip(np.log(np.maximum(f, 1.0) / 250.0) / np.log(4.0), 0.0, 1.0))
    vol = vol * np.sqrt(widen)[None, :]
    eta = eta * widen
    return dict(r=r, on=on, f=f, phi=phi, vol=vol, eta=eta, z0=z0)


def static_stiffness(r, key):
    """The force over the static give at a string's bridge point (N/m): over the plate's own
    resonances, 1 / sum phi^2 / w^2 (the higher ones add little)."""
    p = r['phi'][key - 1]
    return 1 / np.sum(p ** 2 / (2 * math.pi * r['f']) ** 2)


def key_of(c, name):
    names = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']
    midi = 12 * (int(name[-1]) + 1) + names.index(name[:-1])
    return c * KEYS + midi - LOW + 1


def report(b, which):
    r = b['r']
    nmodes = len(r['f'])
    print(f"{which} board: {r['area']:.2f} m^2, {r['mass']:.2f} kg with its bars, {r['n']} grid points, "
          f"{len(r['patch_pos'])} patches")
    print('  lowest resonances (Hz):', ' '.join(f'{x:.0f}' for x in r['f'][:14]))
    print('  their loss factors:    ', ' '.join(f'{x:.3f}' for x in b['eta'][:14]))
    f = r['f']
    print(f"  resonance {nmodes}: {f[-1]:.0f} Hz; under 600 Hz: {np.sum(f < 600)} (one per {600 / max(1, np.sum(f < 600)):.1f} Hz); "
          f"between the 30th and the {nmodes - 30}th one per {(f[-30] - f[29]) / (nmodes - 60):.1f} Hz; "
          f"tail from z0 = {b['z0']:.0f} kg/s")
    keys = [(0, 'F1'), (0, 'C2'), (0, 'C3'), (0, 'C4'), (0, 'C5'), (0, 'C6'), (0, 'F6'), (2, 'C3'), (2, 'C4'), (2, 'C5')] \
        if which == 'main' else [(3, 'F1'), (3, 'C2'), (3, 'C3'), (3, 'C4'), (3, 'C5'), (3, 'F6')]
    names = {0: "8'", 2: "4'", 3: "16'"}
    print('  at the bridge: static stiffness (N/m); |Z| median (kg/s) in 60-150, 150-400, 400-1000, 1000-3000, 3000-8000 Hz;'
          ' the strongest |Y| peak under 400 Hz')
    for c, nm in keys:
        k = key_of(c, nm)
        zs = []
        for lo, hi in [(60, 150), (150, 400), (400, 1000), (1000, 3000), (3000, 8000)]:
            zs.append(np.median(pb.impedance(b['f'], b['phi'][[k - 1]], np.geomspace(lo, hi, 80), b['eta'])))
        fr = np.geomspace(40, 400, 600)
        y = 1 / pb.impedance(b['f'], b['phi'][[k - 1]], fr, b['eta'])[:, 0]
        print(f"    {names[c]:3s} {nm:3s} at ({raw_bridge(c, k - 1 - c * KEYS)[0]:.2f}, {raw_bridge(c, k - 1 - c * KEYS)[1]:.2f}):"
              f" {static_stiffness(r, k):9.3g}  " + ' '.join(f'{z:6.0f}' for z in zs) + f"   {fr[np.argmax(y)]:.0f} Hz")


def main():
    main_b, strip_b = board('main'), board('strip')
    report(main_b, 'main')
    report(strip_b, "16'")
    if '-emit' not in sys.argv:
        return
    # The two boards' resonances one after the other; each string's share of the other's nought,
    # each board's patches moving no air for the other's resonances.
    f = np.concatenate([main_b['f'], strip_b['f']])
    eta = np.concatenate([main_b['eta'], strip_b['eta']])
    phi = np.concatenate([main_b['phi'], strip_b['phi']], axis=1)
    nm, ns = len(main_b['f']), len(strip_b['f'])
    pm, ps = main_b['r']['patch_pos'], strip_b['r']['patch_pos']
    pos = np.concatenate([pm, ps])
    vol = np.zeros((len(pos), nm + ns))
    vol[:len(pm), :nm] = main_b['vol']
    vol[len(pm):, nm:] = strip_b['vol']
    out = ['// Generated by tools/harpsichordboard.py -emit: the harpsichord\'s two soundboards as resonances',
           '// (the main board under the 8\' and 4\' bridges, then the 16\' board).',
           '#pragma once', 'namespace pajupilli {', 'namespace harpsichordboard {',
           f'constexpr int kModes = {len(f)};  // the main board\'s {nm}, then the 16\' board\'s {ns}',
           f'constexpr int kKeys = {N};  // string c * 61 + n: 8\' back, 8\' front, 4\', 16\'',
           f'constexpr int kPatches = {len(pos)};']

    def arr(name, a, per=8):
        a = np.asarray(a).ravel()
        out.append(f'alignas(64) constexpr float {name}[{len(a)}] = {{')
        for i in range(0, len(a), per):
            out.append('    ' + ' '.join(f'{x:.6e}f,' for x in a[i:i + per]))
        out.append('};')

    arr('kFreq', f)
    arr('kLoss', eta)
    arr('kPhi', phi)
    arr('kPatchPos', pos)  # [patch]: x from the belly rail, y from the spine (m)
    arr('kPatchVol', vol)
    out += ['}  // namespace harpsichordboard', '}  // namespace pajupilli', '']
    path = sys.argv[sys.argv.index('-o') + 1] if '-o' in sys.argv else os.path.join(pb.ROOT, 'src', 'harpsichordboard_data.h')
    open(path, 'w').write('\n'.join(out))
    print('wrote', path)


if __name__ == '__main__':
    main()
