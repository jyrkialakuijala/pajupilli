#!/usr/bin/env python3
"""Place the grand piano's close microphone pair so that it hears the board as evenly as the room does.

usage: tools/micflat.py [--show X,Y,Z,SPACE,ANGLE,PATTERN] [--fix NAME=V ...] [--stereo W] [--width R]
                        [--margin M] [--bound NAME=LO:HI ...] [--seed N]

The pair (src/piano.cc, pianoDesign: PJ_PIANO_MICX, _MICY, _MICZ, _MICSPACE, _MICANGLE,
_MICPATTERN) hears the soundboard as 55 patches, each a small source in a wall, its sound after its
distance, by 1 / (2 pi r), and by the microphone's pattern at its angle (piano.cc, the taps). The
same is computed here from the board's data (src/pianoboard_data.h, from tools/pianoboard.py): every
other key drives its bridge point with a unit force over 480 frequencies from the first resonance to
10 kHz, its resonances answer with their own losses and phases together (as in a render), the
patches' volume accelerations reach each microphone.

Flat is measured against the board's own radiation, not a flat spectrum: a microphone cannot (and
should not) take out the piano's tone, only the colour its place adds: a node under it, the combs of
far and near patches, the lobes of its pattern. At each frequency and key the power the board
radiates into the half space over it (the patches as baffled point sources: their mutual radiation
sin(kr) / kr, Rayleigh) is what a listener around the room hears of it; the ratio of what the pair
hears to that, summed in third-octave bands (a key from its fundamental up, its partials as 1 / n),
is the pair's colour. The search (scipy's differential
evolution, bounded) makes the bands' spread in dB as small as it can: the mid (the pair's mean,
what Piano::sample() gives) and, by --stereo's weight (0.5), each microphone alone (the left and
right channels). A pair must stay a stereo pair: unbound, the flattest is one omni (two in one
place), mono; so the side's share of the power (the side, half the difference, over the mid,
weighted as the bands) must be at least --width (1.0) times the default pair's. And each microphone
stands over the board (inside its outline, the patches' hull, and --margin (0.1 m) past it): the
board here is a wall with no case, rim or lid, so a microphone out past the rim would hear it
unshadowed, as no real one does.

Prints the bands for the default and the best placement, the change of level (the piano's key
levels were fitted with the default: a placement nearer the board is louder), and the knobs to
render it. Check by ear: `./pajupilli -inst grand-piano ...` with the knobs printed."""
import argparse, math, os, re, sys
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
C = 345.0  # (piano.cc's speed of sound)
NAMES = ['x', 'y', 'z', 'space', 'angle', 'pattern']
DEFAULT = [0.5, 0.70, 0.65, 0.17, 60.0, 1.0]  # (piano.cc's knobs' defaults)
BOUNDS = [(0.1, 2.0),    # x: from the belly rail (the keyboard's side) along the board (m)
          (0.15, 1.25),  # y: the pair's middle, from the spine (bass side) across (m)
          (0.2, 1.5),    # z: over the board (m; under the open lid)
          (0.0, 0.8),    # the two microphones apart, across (m)
          (0.0, 90.0),   # each turned from straight down, one to the bass side, one to the treble (deg)
          (0.0, 1.0)]    # pattern: 0 all round, 0.5 cardioid, 1 figure-of-eight


def board():
    s = open(os.path.join(ROOT, 'src', 'pianoboard_data.h')).read()

    def arr(name):
        m = re.search(r'k%s\[\d+\] = \{(.*?)\};' % name, s, re.S)
        return np.array([float(x.rstrip('f')) for x in re.findall(r'[-+0-9.e]+f', m.group(1))])
    n = int(re.search(r'kModes = (\d+)', s).group(1))
    p = int(re.search(r'kPatches = (\d+)', s).group(1))
    return (arr('Freq'), arr('Loss'), arr('Phi').reshape(-1, n), arr('PatchPos').reshape(p, 2),
            arr('PatchVol').reshape(p, n))


class Model:
    """The board driven at the keys' bridge points over a frequency grid; what the pair hears of it."""

    def __init__(self, nf=480, keystep=2):
        fm, loss, phi, self.pos, vol = board()
        self.f = np.geomspace(fm.min(), fm.max(), nf)
        self.kw = 2 * np.pi * self.f / C
        keys = np.arange(0, phi.shape[0], keystep)
        f1 = 27.5 * 2 ** (keys / 12)
        w, wm = 2 * np.pi * self.f, 2 * np.pi * fm
        # Each resonance's acceleration under a unit force at the key's bridge point (unit modal mass,
        # its own loss: piano.cc's boardNow, the dampers' load left out), summed into the patches' volume
        # accelerations: q[f][key][patch].
        den = wm[None, :] ** 2 - w[:, None] ** 2 + 1j * loss[None, :] * wm[None, :] * w[:, None]  # [f][m]
        resp = -(w[:, None] ** 2) / den  # (j w)^2 / den: acceleration over force
        self.q = np.einsum('fm,km,pm->fkp', resp, phi[keys], vol, optimize=True).astype(np.complex64)
        # Which (frequency, key) a key sounds: from its fundamental up, its partials falling as 1 / n
        # (a hammered string's force, roughly): weight (f1 / f)^2.
        self.wt = np.where(self.f[:, None] >= 0.97 * f1[None, :], (f1[None, :] / self.f[:, None]) ** 2, 0.0)  # [f][key]
        # The board's radiated power at each (frequency, key): q^H R q, R_pq = sin(k r_pq) / (k r_pq)
        # (the common rho / 2 pi c left out: the microphones' pressure has it too), as a 1 / (2 pi r)
        # pressure's square at 1 m.
        d = np.linalg.norm(self.pos[:, None, :] - self.pos[None, :, :], axis=2)
        self.rad = np.empty(self.wt.shape)
        for i, k in enumerate(self.kw):
            R = np.sinc(k * d / math.pi)
            qi = self.q[i].astype(complex)  # [key][p]
            self.rad[i] = np.real(np.einsum('kp,pq,kq->k', qi.conj(), R, qi)) / (2 * math.pi) ** 2
        # Third-octave bands from the first resonance up (to 10 kHz).
        edges = [self.f[0] * 0.999]
        while edges[-1] < self.f[-1]:
            edges.append(edges[-1] * 2 ** (1 / 3))
        b = np.searchsorted(edges, self.f) - 1
        self.groups = [np.nonzero(b == i)[0] for i in range(len(edges) - 1) if (b == i).any()]
        self.centre = [math.exp(np.mean(np.log(self.f[g]))) for g in self.groups]
        self.radBand = np.array([(self.wt[g] * self.rad[g]).sum() for g in self.groups])
        from scipy.spatial import ConvexHull
        self.hull = ConvexHull(self.pos).equations  # (n.x + d <= 0 inside; n unit)
        self.margin = 0.1

    def mics(self, x, y, z, space, angle, pattern):
        """Each microphone's pressure, [f][key] complex."""
        out = []
        for sgn in (-1, 1):
            my, ang = y + sgn * space / 2, math.radians(sgn * angle)
            ay, az = math.sin(ang), -math.cos(ang)
            dx, dy = self.pos[:, 0] - x, self.pos[:, 1] - my
            r = np.sqrt(dx * dx + dy * dy + z * z)
            cosine = (dy * ay - z * az) / r
            g = 1.18 / (2 * math.pi * r) * ((1 - pattern) + pattern * cosine)  # [p]
            G = (g[None, :] * np.exp(-1j * np.outer(self.kw, r))).astype(np.complex64)  # [f][p]
            out.append(np.einsum('fkp,fp->fk', self.q, G))
        return out

    def power(self, h):
        e = self.wt * np.abs(h) ** 2
        return np.array([e[g].sum() for g in self.groups])

    def bands(self, h):
        """The pair's colour, dB a band: what it hears of the board over what the board radiates."""
        return 10 * np.log10(self.power(h) / self.radBand)

    def width(self, a, b):
        """The side's share of the power, over the mid's (as the bands weigh them)."""
        return max(self.power(0.5 * (a - b)).sum() / self.power(0.5 * (a + b)).sum(), 1e-12)  # (two in one place: none)

    def outside(self, v):
        """How far (m) the further microphone stands out past the board's outline and the margin."""
        x, y, space = v[0], v[1], v[3]
        out = 0.0
        for my in (y - space / 2, y + space / 2):
            out = max(out, (self.hull[:, :2] @ np.array([x, my]) + self.hull[:, 2]).max() - self.margin)
        return max(0.0, out)

    def judge(self, v, stereo, wmin=0.0):
        a, b = self.mics(*v)
        mid, left, right = self.bands(0.5 * (a + b)), self.bands(a), self.bands(b)
        wd = self.width(a, b)
        cost = mid.std() + stereo * 0.5 * (left.std() + right.std()) + 20 * max(0.0, math.log(wmin / wd) if wmin > 0 else 0.0) + 50 * self.outside(v)
        return cost, mid, left, right, wd


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--show', help='only judge this placement: X,Y,Z,SPACE,ANGLE,PATTERN')
    ap.add_argument('--fix', action='append', default=[], help='hold one knob: NAME=VALUE (x y z space angle pattern)')
    ap.add_argument('--stereo', type=float, default=0.5, help="each microphone's own flatness, weighted (0: the mid alone)")
    ap.add_argument('--width', type=float, default=1.0, help="the side's share at least this times the default's")
    ap.add_argument('--margin', type=float, default=0.1, help='how far past the board (m) a microphone may stand')
    ap.add_argument('--bound', action='append', default=[], help='a knob\'s range: NAME=LO:HI (z=0.3:1.0: under the lid)')
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--restarts', type=int, default=3, help='searches from seeds seed, seed + 1, ...: the best kept (one alone misses)')
    a = ap.parse_args()
    M = Model()
    M.margin = a.margin
    wmin = a.width * M.width(*M.mics(*DEFAULT))

    def report(title, v):
        cost, mid, left, right, wd = M.judge(v, a.stereo, wmin)
        print(f'{title}: ' + ' '.join(f'{n} {x:.3g}' for n, x in zip(NAMES, v)))
        print(f'  spread (std dB): mid {mid.std():.2f}, left {left.std():.2f}, right {right.std():.2f}; '
              f'worst band of the mid {mid.max() - mid.min():.1f} dB peak to peak; side/mid {10 * math.log10(wd):+.1f} dB; cost {cost:.2f}')
        return mid, left, right

    if a.show:
        v = [float(t) for t in a.show.split(',')]
        mid, _, _ = report('placement', v)
        for c, d in zip(M.centre, mid - mid.mean()):
            print(f'  {c:7.0f} Hz {d:+6.1f} dB')
        return 0
    fixed = {}
    for f in a.fix:
        n, x = f.split('=')
        fixed[NAMES.index(n)] = float(x)
    free = [i for i in range(6) if i not in fixed]
    for b in a.bound:
        n, r = b.split('=')
        lo, hi = map(float, r.split(':'))
        BOUNDS[NAMES.index(n)] = (lo, hi)

    def full(u):
        v = list(DEFAULT)
        for i, x in fixed.items():
            v[i] = x
        for i, x in zip(free, u):
            v[i] = x
        return v
    from scipy.optimize import differential_evolution
    res = min((differential_evolution(lambda u: M.judge(full(u), a.stereo, wmin)[0], [BOUNDS[i] for i in free], seed=a.seed + r,
                                      tol=1e-6, maxiter=200, popsize=15, polish=True) for r in range(a.restarts)), key=lambda r: r.fun)
    best = full(res.x)
    m0, _, _ = report('default', DEFAULT)
    m1, _, _ = report('best   ', best)
    print('  band     default   best   (dB re each one\'s mean)')
    for c, d0, d1 in zip(M.centre, m0 - m0.mean(), m1 - m1.mean()):
        print(f'  {c:7.0f} Hz {d0:+6.1f} {d1:+6.1f}')
    lv = lambda v: 10 * math.log10(M.power(0.5 * sum(M.mics(*v))).sum() / M.power(0.5 * sum(M.mics(*DEFAULT))).sum())
    print(f'  level against the default: {lv(best):+.1f} dB (the key levels were fitted with the default)')
    knobs = ['PJ_PIANO_MICX', 'PJ_PIANO_MICY', 'PJ_PIANO_MICZ', 'PJ_PIANO_MICSPACE', 'PJ_PIANO_MICANGLE', 'PJ_PIANO_MICPATTERN']
    print('  ' + ' '.join(f'{k}={x:.3f}' for k, x in zip(knobs, best)))
    if best[5] < 0.02:
        print('  (all round: the turn does nothing)')
    return 0


if __name__ == '__main__':
    sys.exit(main())
