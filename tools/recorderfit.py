#!/usr/bin/env python3
"""The recorders (soprano, alto, tenor, bass): tools/design.py's model, every hole, the bore and its length
fitted at once to the whole Baroque fingering chart, two octaves and a tone (the F#6 of an alto apart), each fingering's resonance nearest its note.

    tools/recorderfit.py [soprano|alto|tenor|bass ...]   fit, save tools/designs/*.json, print the C++ (src/designs.cc, by hand)
    tools/recorderfit.py -print [...]                    the C++ of the saved fits

The fitted sizes keep a maker's: the bore's shape and hole diameters near their models', the double holes' pairs
apart, the thumb hole above the first. A few upper notes are then played on other fingerings (instruments.py
RECORDER_PLAYED). The second register's notes are aimed a little flat (OFF), so that the
breath that plays them in tune is well over the one where the first register holds on. Windows as short as the
second register asks (1.4 .. 2.9 mm: the model's jet, steadier there than at a maker's 3 .. 6 mm)."""
import json, math, os, sys
import numpy as np
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__))))
import design as D
from instruments import INSTRUMENTS, RECORDER_CHART, RECORDER_PLAYED, recorder_partial

OFF = {20: -6, 22: -14, 23: -14, 24: -12, 26: -8}  # cents, by the semitones over the lowest note
NAMES = {'soprano': 'soprano-recorder', 'alto': 'recorder', 'tenor': 'tenor-recorder', 'bass': 'bass-recorder'}


def model(spec, p):
    m = D.Model(spec)
    for h, x, d in zip(m.holes, p['x'], p['d']):
        h['x'], h['d'] = x, d
    m.extra = {'b%d' % i: v for i, v in enumerate(p['b'])}
    m.set_end(p['end'])
    return m


def near(m, pat, t, midi):
    """The fingering's resonance nearest t (Hz)."""
    pk = m.peaks(pat, t * 0.8, t * 1.25, midi, 4.0)
    if not pk:
        return None
    f = min(pk, key=lambda v: abs(math.log(v / t)))
    fine = m.peaks(pat, f * 2 ** (-20 / 1200), f * 2 ** (20 / 1200), midi, 0.5)
    return min(fine, key=lambda v: abs(math.log(v / f))) if fine else f


def aim(spec, q):
    return D.nfreq(spec['lo'] + q) * 2 ** (OFF.get(q, 0) / 1200)


def fit(spec, nfev=40):
    from scipy.optimize import least_squares
    k, dk, hd, shape = spec['end'] / 440, spec['dk'], spec['hd'], [v for _, v, _, _ in spec['extra']]
    start = model(spec, dict(x=[h['x'] for h in spec['holes']], d=hd, b=shape, end=spec['end']))
    v0 = np.array([h['x'] for h in start.holes] + list(hd) + shape + [spec['end'] * 1.03])
    scale = np.array([10 * k] * 10 + [0.8 * dk] * 10 + [0.03] * 8 + [10 * k])
    chart = sorted(RECORDER_CHART)

    def unpack(p):
        q = p * scale
        return dict(x=list(q[:10]), d=list(q[10:20]), b=list(q[20:28]), end=q[28])

    def res(p):
        par = unpack(p)
        m = model(spec, par)
        r = []
        for q in chart:
            t = aim(spec, q)
            f = near(m, RECORDER_CHART[q], t, spec['lo'] + q)
            r.append(D.cents(f, t) if f else 200)
        x, b = par['x'], par['b']
        for i, j in ((1, 2), (2, 3), (3, 4), (4, 5), (5, 7), (7, 6), (6, 9), (9, 8)):  # the holes' order and gaps
            r.append(max(0, (4.5 if (i, j) in ((7, 6), (9, 8)) else 16) * k - (x[j] - x[i])) * 4 / k)
        g = x[1] - x[0]  # the thumb above the first
        r += [max(0, 2 * k - g) * 4 / k, max(0, g - 28 * k) * 4 / k]
        r += [max(0, x[8] - x[9] - 9 * k) * 4 / k, max(0, x[6] - x[7] - 9 * k) * 4 / k]
        r += list(10 * (np.array(b) - np.array(shape)))
        r += [200 * max(0, b[i + 1] - b[i]) for i in range(1, 5)]
        r += list(1.5 * (np.array(par['d']) - np.array(hd)) / dk)
        return np.array(r)

    lb = np.array([20 * k] * 10 + [0.5 * d for d in hd] + [0.85 * d for d in shape] + [0.85 * spec['end']])
    ub = np.array([420 * k] * 10 + [1.6 * d for d in hd] + [1.15 * d for d in shape] + [1.15 * spec['end']])
    v0 = np.clip(v0, lb + 1e-6, ub - 1e-6)
    sol = least_squares(res, v0 / scale, bounds=(lb / scale, ub / scale), diff_step=3e-4, max_nfev=nfev,
                        loss='soft_l1', f_scale=8)
    return {k_: [float(v) for v in v_] if k_ != 'end' else float(v_) for k_, v_ in unpack(sol.x).items()}


def save(spec, par):
    m = model(spec, par)
    chart = {**RECORDER_CHART, **RECORDER_PLAYED[spec['name']]}
    notes = {str(spec['lo'] + q): [p, recorder_partial(q)] for q, p in chart.items()}
    errs = {}
    for n, (pat, _) in notes.items():
        t = D.nfreq(int(n))
        errs[n] = D.cents(near(m, pat, t, int(n)), t)
    json.dump(dict(x=par['x'], d=par['d'], end=par['end'], extra={'b%d' % i: v for i, v in enumerate(par['b'])},
                   notes=dict(sorted(notes.items())), errs=dict(sorted(errs.items())), pipes=None),
              open(os.path.join(D.CACHE, spec['name'] + '.json'), 'w'), indent=0)


def main():
    args = sys.argv[1:]
    for n in [a for a in args if a in NAMES] or list(NAMES):
        spec = INSTRUMENTS[NAMES[n]]
        if '-print' not in args:
            save(spec, fit(spec))
        sv = D.load_saved()[spec['name']]
        m = D.Model(spec)
        for h, x, d in zip(m.holes, sv['x'], sv['d']):
            h['x'], h['d'] = x, d
        m.extra.update(sv['extra'])
        m.set_end(sv['end'])
        text = D.emit([(spec, m, {int(a): tuple(b) for a, b in sv['notes'].items()}, {int(a): b for a, b in sv['errs'].items()})])
        a = text.index('// ' + spec['title'])
        print(text[a:text.index('}  // namespace\n')].rstrip() + '\n')
        print([l for l in text.split('\n') if l.startswith('    {"%s"' % spec['name'])][0], file=sys.stderr)


if __name__ == '__main__':
    main()
