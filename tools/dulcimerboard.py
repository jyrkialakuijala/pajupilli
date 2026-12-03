#!/usr/bin/env python3
"""The hammered dulcimer's box as resonances (research/chromatic_percussion.md 7).

The grand's board tool (tools/pianoboard.py: a plate and its bridges on a grid, its lowest 256
resonances and 96 broad ones above, the patches that radiate) run on the box of a large chromatic
concert hammered dulcimer: the body of the largest made now (Dusty Strings D650 / D670: rails of
50" and 18", 23" deep, a box 4 1/4" thick; their range A1..E6), its compass here G2..A6
(src/dulcimer.cc). Not a cimbalom: a Schunda concert cimbalom is larger (edges ~1.42 and 0.97 m,
0.75 m deep: the Metropolitan Museum's), on legs, with a damper pedal and cotton-wrapped hammers;
its compass (D2/E2 .. E6/A6) holds this one.

  - the top: spruce 6 mm thick (makers' 3/16-1/4 in, an estimate), inside the rails and the two
    pin blocks: a trapezoid 1.07 m at the front (the player's side), 0.38 m at the back, 0.49 m
    deep; its grain along the rails, the strings' way; held at its rim;
  - two bridges, each a maple bridge on a spruce brace, front rail to back rail: the treble
    bridge 2/5 of the way across from the left (its 25 courses sound on both sides of it, a
    fifth apart: right sides D4..D6, left sides A4..A6), the bass bridge 9 cm in from the right
    (19 courses, G2..C#4, sounding on its left). Each key stands on the bridge that carries its
    sounding side: D4..F5 on the treble bridge's right side, F#5..A6 on its left; the courses
    evenly spaced from front to back;
  - the braces glued to the back as well (a "fixed top"): the back a second plate (birch
    plywood, 6 mm), joined to the top along the braces (nearly rigid); its sound at the
    microphones over the top BACK_SEEN of its motion (it faces the stand);
  - the box's air: the braces part it into three chambers (left of the treble bridge, between
    the bridges, right of the bass bridge), 9 cm deep inside. Each is a spring on the top and the
    back over it; the left and the middle one each have a rose (7.6 cm, half of it open), its air
    a mass: Helmholtz resonators solved with the plates (one more degree of freedom each), and
    radiating where the roses are. Christensen, Gee, Anderson and Wall, "Modal response and sound
    radiation from a hammered dulcimer", POMA 14, 035001 (2012), a 16/15, 105.5 x 43 cm: its
    plate modes under 260 Hz radiate poorly (189 and 220 Hz the cleanest, top and back coupled),
    its sound holes take over from ~260 Hz to ~900 Hz (chamber Helmholtz estimates 218, 262,
    315 Hz), the plates again above. Canfield and Rossing (ASA 1994): nodal lines along the
    bridges in most modes;
  - radiation: the patches' own up to RAD_FROM (260 Hz), full from RAD_FULL (900 Hz), after
    Christensen's bands (a bare 6 mm spruce plate's coincidence is ~2 kHz along the grain).

    tools/dulcimerboard.py          the resonances, the bridge's impedance by register
    tools/dulcimerboard.py -emit    and write src/dulcimerboard_data.h
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pianoboard as pb  # noqa: E402

LO, HI = 43, 93                       # the compass (MIDI): G2 .. A6
H = 0.49                              # the top's depth, front rail to back rail (m)
W0, W1 = 1.067, 0.38                  # its width at the front and at the back (m)
SLOPE = (W0 - W1) / (2 * H)           # each side's inset per m of depth
X0, X1 = 0.045, 0.435                 # the lowest and the highest course (m from the front)
TREBLE_AT, BASS_IN = 0.4, 0.09        # the treble bridge: its share of the way across, from the left; the bass bridge: m in from the right
TREBLE_LO, TREBLE_N, BASS_N = 62, 25, 19   # the treble bridge's lowest right side (D4); its courses; the bass bridge's
LEFT_FROM = 78                        # from here up a key sounds on the treble bridge's left side
DEPTH = 0.09                          # the box inside (m)
ROSE_R, ROSE_OPEN = 0.038, 0.5        # the roses: radius (m), the share of it open
BACK_H, BACK_RHO, BACK_E, BACK_G = 0.006, 680.0, (9.5e9, 6e9), 0.6e9   # the back: birch plywood (m, kg/m^3, Pa along y and x, Pa)
BACK_SEEN = 0.5                       # the back's sound at the microphones over the top, x its motion (it faces the stand)
BRACE_K = 2e8                         # a brace between the top and the back, along its length (N/m per m: nearly rigid)
RHO_AIR, C_AIR = 1.18, 345.0


def left(x):
    return SLOPE * x


def width(x):
    return W0 - 2 * SLOPE * x


def treble_y(x):
    return left(x) + TREBLE_AT * width(x)


def bass_y(x):
    return left(x) + width(x) - BASS_IN


def course_x(i, n):
    return X0 + (X1 - X0) * i / (n - 1)


def place(midi):
    """A key's bridge point (x from the front, y from the left; m): on the bridge carrying its
    sounding side, at its course's height. Keys out of the compass: at its ends (never struck)."""
    midi = min(max(midi, LO), HI)
    if midi < TREBLE_LO:
        x = course_x(midi - LO, BASS_N)
        return x, bass_y(x)
    course = midi - TREBLE_LO if midi < LEFT_FROM else midi - 7 - TREBLE_LO
    x = course_x(course, TREBLE_N)
    return x, treble_y(x)


def bridge_point(key):  # (pianoboard's keys: 1 .. 88 = MIDI 21 .. 108)
    return place(key + 20)


def chamber(x, y):
    """0: left of the treble bridge, 1: between the bridges, 2: right of the bass bridge."""
    return 0 if y < treble_y(x) else 1 if y < bass_y(x) else 2


# The roses: (x, y) in the left and the middle chamber, halfway back.
ROSES = [(0.25, 0.5 * (left(0.25) + treble_y(0.25))), (0.25, 0.5 * (treble_y(0.25) + bass_y(0.25)))]

pb.OUTLINE = [(0, 0), (H, left(H)), (H, left(H) + width(H)), (0, W0)]
pb.D = 0.02
pb.H_MID = pb.H_EDGE = 0.006
pb.RIB_E = pb.RIB_RHO = 0.0           # (no ribs: a dulcimer's top has its braces under the bridges)
pb.RIB_SPACING = 10.0
# The bridge on its brace as one bar: a maple bridge 1.5 x 2 cm over the top, a spruce brace
# 2 x 2.5 cm under it: as stiff as a bar 1.8 cm wide and 4.2 cm tall (pianoboard doubles a
# glued bar's stiffness), its mass 0.75 kg/m in all.
pb.BRIDGE_W, pb.BRIDGE_H, pb.BRIDGE_E, pb.BRIDGE_RHO = 0.018, 0.042, 11e9, 0.75 / (0.018 * 0.042)
pb.PATCH = 0.12
pb.RAD_FROM, pb.RAD_FULL = float(os.environ.get("DULCIMER_RADFROM", 260.0)), float(os.environ.get("DULCIMER_RADFULL", 900.0))
pb.EVEN = float(os.environ.get("DULCIMER_EVEN", pb.EVEN))   # (the grand's 3; DULCIMER_* for trials)
pb.GRAIN = math.pi / 2                # (along y: the rails)
pb.bridge_point = bridge_point
# (the bridges' lines through their keys, low to high: the treble bridge's courses in order,
# right sides up to course 15, then left sides from course 16)
pb.BRIDGES = ([k - 20 for k in range(LO, TREBLE_LO)],
              [k - 20 for k in range(TREBLE_LO, LEFT_FROM)] + [k - 20 for k in range(TREBLE_LO + 7 + LEFT_FROM - TREBLE_LO, HI + 1)])
_build = pb.build


def build():
    """The top (pianoboard's plate with its bridges), the back (a second plate, no bridges), the
    braces joining them under the bridges, and the air in the chambers between them."""
    D = pb.D
    Kt, Mt, post, idx, origin = _build()
    keep = {k: getattr(pb, k) for k in ('BRIDGES', 'RHO', 'E_L', 'E_R', 'G_LR', 'H_MID', 'H_EDGE')}
    pb.BRIDGES = ()
    pb.RHO, pb.E_L, pb.E_R, pb.G_LR = BACK_RHO, BACK_E[0], BACK_E[1], BACK_G
    pb.H_MID = pb.H_EDGE = BACK_H
    Kb, Mb, posb, idxb, originb = _build()
    for k, v in keep.items():
        setattr(pb, k, v)
    nt, nb, nr = len(Mt), len(Mb), len(ROSES)
    n = nt + nb + nr
    # (the back's coordinate: its motion / BACK_SEEN, so that the patches hear it at that share)
    beta = 1 / BACK_SEEN
    K = np.zeros((n, n))
    K[:nt, :nt] = Kt
    K[nt:nt + nb, nt:nt + nb] = beta ** 2 * Kb
    M = np.concatenate([Mt, beta ** 2 * Mb, np.zeros(nr)])
    # The braces: along each bridge's whole line, front rail to back rail, the top's motion in
    # pushing the back out (both counted outward).
    for fy in (treble_y, bass_y):
        for t in np.arange(0, H, 0.5 * D):
            u, v = pb.to_grain(t, fy(t))
            i, j = int(round((u - origin[0]) / D + 0.5)) + 1, int(round((v - origin[1]) / D + 0.5)) + 1
            if idx[i, j] >= 0 and idxb[i, j] >= 0:
                e = np.zeros(n)
                e[idx[i, j]] = 1
                e[nt + idxb[i, j]] = beta
                nz = np.flatnonzero(e)
                K[np.ix_(nz, nz)] += BRACE_K * 0.5 * D * np.outer(e[nz], e[nz])
    # The air: each chamber a spring rho c^2 / V on the volume the top and the back sweep over it;
    # the roses' air one more coordinate each (moving as much air as a grid point of the top).
    ch = np.array([chamber(x, y) for x, y in post])
    chb = np.array([chamber(x, y) for x, y in posb])
    for c in range(3):
        cells = np.flatnonzero(ch == c)
        V = len(cells) * D * D * DEPTH
        a = np.zeros(n)
        a[cells] = D * D
        a[nt + np.flatnonzero(chb == c)] = beta * D * D
        for r, (rx, ry) in enumerate(ROSES):
            if chamber(rx, ry) == c:
                S = ROSE_OPEN * math.pi * ROSE_R ** 2
                Le = 0.006 + 1.7 * math.sqrt(S / math.pi)
                a[nt + nb + r] = D * D
                M[nt + nb + r] = RHO_AIR * Le * D ** 4 / S
                print(f'  rose {r}: open {S * 1e4:.0f} cm^2, neck {Le * 100:.1f} cm, chamber {V * 1000:.1f} l: '
                      f'alone {C_AIR / (2 * math.pi) * math.sqrt(S / (V * Le)):.0f} Hz')
        K += RHO_AIR * C_AIR ** 2 / V * np.outer(a, a)
    pos = np.concatenate([post, posb, np.array(ROSES)])
    TOP['area'], TOP['mass'], TOP['n'] = nt * D * D, Mt.sum(), nt
    return K, M, pos, idx, origin


TOP = {}
pb.build = build


def main():
    r = pb.solve()
    # The impedance where the plate's own resonances end: the broad ones above start from it.
    f0, phi0 = r['f'], r['phi']
    band = np.geomspace(0.6 * f0[-1], 0.9 * f0[-1], 30)
    keys = range(LO - 20, HI - 20 + 1)
    pb.Z_BRIDGE = float(np.median(pb.impedance(f0, phi0, band, pb.ETA)[:, [k - 1 for k in keys]]))
    tf, tphi, tvol = pb.tail(r)
    # (the broad ones' sound as a strip of this board, not of the grand's: its area per mass)
    tvol *= math.sqrt((TOP['area'] / TOP['mass']) / (0.075 / 0.6))
    f = np.concatenate([r['f'], tf])
    phi = np.concatenate([r['phi'], tphi], axis=1)
    vol = np.concatenate([r['patch_vol'], tvol], axis=1)
    eta = pb.loss_factors(f, r['patch_pos'], vol)
    broad = np.arange(len(f)) >= pb.N_MODES
    widen = np.where(broad, np.maximum(pb.TAIL_ETA / eta, 1.0),
                     1.0 + (pb.EVEN - 1.0) * np.clip(np.log(np.maximum(f, 1.0) / 250.0) / np.log(4.0), 0.0, 1.0))
    vol = vol * np.sqrt(widen)[None, :]
    eta = eta * widen
    print(f"top: {TOP['area']:.3f} m^2, {TOP['mass']:.2f} kg with bridges and braces, {TOP['n']} points (and the back's), "
          f"{len(r['patch_pos'])} patches; Z at the plate's end {pb.Z_BRIDGE:.0f} kg/s")
    print('lowest resonances (Hz):', ' '.join(f'{x:.0f}' for x in r['f'][:16]))
    print('their loss factors:    ', ' '.join(f'{x:.3f}' for x in eta[:16]))
    rv = np.sqrt(np.sum(vol[:, :16] ** 2, axis=0))
    print('their air (cm^2/unit): ', ' '.join(f'{x * 1e4:.1f}' for x in rv))
    print(f"resonance {pb.N_MODES}: {r['f'][pb.N_MODES - 1]:.0f} Hz")
    show = (LO, 55, 61, 62, 69, 77, 78, 86, HI)
    zz = pb.impedance(f, phi, np.geomspace(60, 600, 400), eta)
    print('the deepest dip of |Z| 60-600 Hz (kg/s): ' + ' '.join(f'{m}: {zz[:, m - 21].min():.0f}' for m in show))
    print('bridge impedance (kg/s): the median of |Z| over the band, by MIDI key')
    print('  band (Hz)   ' + ' '.join(f'{m:6d}' for m in show))
    for lo, hi in [(90, 200), (200, 400), (400, 1000), (1000, 2500), (2500, 5000), (5000, 9000)]:
        z = pb.impedance(f, phi, np.geomspace(lo, hi, 60), eta)
        print(f'  {lo:5d}-{hi:5d} ' + ' '.join(f'{np.median(z[:, m - 21]):6.0f}' for m in show))
    if '-emit' in sys.argv:
        lines = ['// Generated by tools/dulcimerboard.py -emit: the hammered dulcimer\'s top, braces and air as resonances.',
                 '#pragma once', 'namespace pajupilli {', 'namespace dulcimerboard {',
                 f'constexpr int kModes = {len(f)};', 'constexpr int kKeys = 88;',
                 f"constexpr int kPatches = {len(r['patch_pos'])};"]

        def arr(name, a, per=8):
            a = np.asarray(a).ravel()
            lines.append(f'alignas(64) constexpr float {name}[{len(a)}] = {{')
            for i in range(0, len(a), per):
                lines.append('    ' + ' '.join(f'{x:.6e}f,' for x in a[i:i + per]))
            lines.append('};')

        arr('kFreq', f)
        arr('kLoss', eta)
        arr('kPhi', phi)
        arr('kPatchPos', r['patch_pos'])  # [patch]: x from the front (the player's) rail, y from the left pin block (m)
        arr('kPatchVol', vol)
        lines += ['}  // namespace dulcimerboard', '}  // namespace pajupilli', '']
        open(os.path.join(pb.ROOT, 'src', 'dulcimerboard_data.h'), 'w').write('\n'.join(lines))
        print('wrote src/dulcimerboard_data.h')


if __name__ == '__main__':
    main()
