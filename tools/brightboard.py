#!/usr/bin/env python3
"""The semi-concert grand's soundboard as resonances (research/bright_grand.md).

The grand's board tool (tools/pianoboard.py: the plate, its ribs and bridges on a 2.5 cm grid,
the lowest 256 resonances and 96 broad ones above, the patches that radiate) run on the board of
a 229 cm grand (the semi-concert grand: 7'6", 157 cm wide, as wide as a concert grand but 45 cm shorter):

  - the concert grand's outline as it is for the first 1.5 m from the belly rail (the treble
    end of every grand is alike), its tail drawn in to end at 1.70 m instead of 2.12 m: 1.77 m^2,
    11.4 kg (the model grand's 1.98 m^2, 12.8 kg). (Shortened evenly to 0.80 instead, or from
    0.9 m on, the treble bridge came near the bent side and single keys of the top two octaves
    fell 10-15 dB into dead spots: 4-5 dB rms off their neighbours where the grand has 2.3.
    BRIGHTGRAND_KEEP sets where the drawing-in starts, BRIGHTGRAND_EVEN the grand's EVEN, for such trials);
  - the same spruce, 9 mm thinning to 6 mm at the rim (its maker's tapered solid spruce board), the
    ribs 12.5 cm apart, the bridges as tall;
  - the semi-concert grand's strings (src/brightgrand.cc): wound 1.66 m at A0 to 1.16 m at E2 (keys 1-20, on the bass
    bridge); plain from 1.44 m at F2 (key 21), 0.76 of the model grand's length there, growing
    to the grand's own lengths from C5 (key 52) up.

    tools/brightboard.py          the resonances, the bridge's impedance by register
    tools/brightboard.py -emit    and write src/brightboard_data.h (that file only; -o PATH: elsewhere)
"""
import math
import os
import sys

import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import pianoboard as pb  # noqa: E402

KEEP = float(os.environ.get('BRIGHTGRAND_KEEP', 1.5))  # the outline as the grand's up to here from the belly rail (m)
LENGTH = 1.70  # the board's length (m): the grand's 2.12 less what the shorter case takes from the tail
grand_length = pb.speaking_length


# The Yamaha C7 (the owner, 2026-12-18: "particularly the bridge design should be changed from Steinway's"): its bass
# bridge carries A0 .. G2, 23 wound keys (the break G2 / G#2), the long bridge G#2 .. C8; neither bridge on a cantilever,
# both of laminated maple capped (a bass bridge as tall as its strings need to clear the long bridge's, not the
# Steinway's 57-66 mm cantilevered one). BRIGHT_C7=0: as before (the Steinway's break at E2 / F2, one section).
C7 = os.environ.get('BRIGHT_C7', '1') != '0'
WOUND = 23 if C7 else 20
GS2 = float(os.environ.get('BRIGHT_C7_GS2', 1.40))   # the lowest plain string, G#2 (m): as src/brightgrand.cc


def speaking_length(key):
    """The semi-concert grand's strings (m): as src/brightgrand.cc builds them."""
    if key <= WOUND:
        return 1.66 * (1.16 / 1.66) ** ((key - 1) / 19)
    if key >= 52:
        return grand_length(key)
    r = GS2 / grand_length(WOUND + 1) if C7 else 0.76
    return grand_length(key) * r * (1 / r) ** ((key - WOUND - 1) / (51 - WOUND))


def bridge_point(key):
    """Where key 1..88's strings cross their bridge (m): pianoboard.bridge_point's layout with the C7's break."""
    L = speaking_length(key)
    if key <= WOUND:
        return 0.30 + 0.72 * L, 0.26 + (key - 1) * 0.019
    return max(pb.BRIDGE_MIN, L - min(0.07, 0.45 * L)), 0.22 + (key - WOUND - 1) / (88 - WOUND - 1) * 1.08


pb.OUTLINE = [(x if x <= KEEP else KEEP + (x - KEEP) * (LENGTH - KEEP) / (2.12 - KEEP), y) for x, y in pb.OUTLINE]
pb.speaking_length = speaking_length
pb.EVEN = float(os.environ.get('BRIGHTGRAND_EVEN', pb.EVEN))
if C7:
    pb.bridge_point = bridge_point
    pb.BRIDGES = (range(1, WOUND + 1), range(WOUND + 1, 89))
    if os.environ.get('BRIGHT_C7_SECTION', '1') != '0':  # (0: one section, 36 x 42 mm, as before the C7)
        pb.BRIDGE_SECTION = ((1, 0.034, 0.050), (WOUND, 0.032, 0.046), (WOUND + 1, 0.034, 0.036), (52, 0.030, 0.032),
                             (88, 0.025, 0.027))
pb.GRAIN = math.atan2(pb.bridge_point(88)[1] - pb.bridge_point(WOUND + 1)[1],
                      pb.bridge_point(88)[0] - pb.bridge_point(WOUND + 1)[0])


def main():
    r = pb.solve()
    tf, tphi, tvol = pb.tail(r)
    f = np.concatenate([r['f'], tf])
    phi = np.concatenate([r['phi'], tphi], axis=1)
    vol = np.concatenate([r['patch_vol'], tvol], axis=1)
    # (the air the board loses to: its own motion's, not the made-up level's (pianoboard.py RAD_LOSS_MAKEUP, 0 since
    # 2026-12-18, the grand's pair heard B better; the owner then asked the same here))
    lossVol = vol if pb.RAD_LOSS_MAKEUP else np.concatenate([r['patch_raw'], tvol], axis=1)
    eta = pb.loss_factors(f, r['patch_pos'], lossVol)
    # (as the grand's: the broad ones as broad as the real ones they stand for, the plate's own
    # from 250 Hz up made up to EVEN times broader)
    broad = np.arange(len(f)) >= pb.N_MODES
    widen = np.where(broad, np.maximum(pb.TAIL_ETA / eta, 1.0),
                     1.0 + (pb.EVEN - 1.0) * np.clip(np.log(np.maximum(f, 1.0) / 250.0) / np.log(4.0), 0.0, 1.0))
    vol = vol * np.sqrt(widen)[None, :]
    eta = eta * widen
    print(f"board: {r['area']:.2f} m^2, {r['mass']:.1f} kg with ribs and bridges, {r['n']} grid points, "
          f"grain {math.degrees(pb.GRAIN):.0f} deg, {len(r['patch_pos'])} patches")
    print('lowest resonances (Hz):', ' '.join(f'{x:.0f}' for x in r['f'][:12]))
    print(f"resonance 256: {r['f'][pb.N_MODES - 1]:.0f} Hz; one per {(r['f'][200] - r['f'][50]) / 150:.1f} Hz between 51 and 201")
    print('bridge impedance (kg/s): the median of |Z| over the band')
    print('  band (Hz)      A0     C2     C4     C6     C8')
    for lo, hi in [(50, 100), (100, 300), (300, 1000), (1000, 2500), (2500, 5000), (5000, 9000)]:
        z = pb.impedance(f, phi, np.geomspace(lo, hi, 60), eta)
        print(f'  {lo:5d}-{hi:5d} ' + ' '.join(f'{np.median(z[:, k - 1]):6.0f}' for k in (1, 16, 40, 64, 88)))
    if '-binary' in sys.argv:  # (for PJ_BRIGHT_BOARDFILE: a board to try before it is emitted)
        path = sys.argv[sys.argv.index('-binary') + 1]
        with open(path, 'wb') as o:
            np.array([len(f), len(r['patch_pos'])], dtype=np.int32).tofile(o)
            for a in (f, eta, phi, r['patch_pos'], vol):
                np.asarray(a, dtype=np.float32).ravel().tofile(o)
        print('wrote', path)
    if '-emit' in sys.argv:
        out = ['// Generated by tools/brightboard.py -emit: the semi-concert grand\'s soundboard as resonances.',
               '#pragma once', 'namespace pajupilli {', 'namespace brightboard {',
               f'constexpr int kModes = {len(f)};', 'constexpr int kKeys = 88;',
               f"constexpr int kPatches = {len(r['patch_pos'])};"]

        def arr(name, a, per=8):
            a = np.asarray(a).ravel()
            out.append(f'alignas(64) constexpr float {name}[{len(a)}] = {{')
            for i in range(0, len(a), per):
                out.append('    ' + ' '.join(f'{x:.6e}f,' for x in a[i:i + per]))
            out.append('};')

        arr('kFreq', f)
        arr('kLoss', eta)
        arr('kPhi', phi)
        arr('kPatchPos', r['patch_pos'])  # [patch]: x from the belly rail, y from the spine (m)
        arr('kPatchVol', vol)
        out += ['}  // namespace brightboard', '}  // namespace pajupilli', '']
        path = sys.argv[sys.argv.index('-o') + 1] if '-o' in sys.argv else os.path.join(pb.ROOT, 'src', 'brightboard_data.h')
        open(path, 'w').write('\n'.join(out))
        print('wrote', path)


if __name__ == '__main__':
    main()
