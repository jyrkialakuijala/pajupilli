#!/usr/bin/env python3
"""Key rows (src/gmkeys_data.h) for the struck instruments, fitted against the model as it now plays
and the reference SoundFonts' trend, not their sample zones (weaknesses.md 2.1, 5.1; 2026-12-05).

A row is the level a key asks of its stroke (src/instruments.cc velocityRemap: the player evening the
scale). tools/gmcompare.py keys --emit refits a row a little at a time (x0.8 of what is still missed, on
top of the row in force), so a row fitted to an earlier build of an instrument keeps that build's
corrections after the model changed: the celesta's, kalimba's and marimba's rows of 2026-12-04 made
their keys less even than the models alone. And the fonts' own key-to-key steps are their sample
zones (each font's level runs smooth inside a zone and jumps 2-7 dB at its edges, the four fonts'
edges at different keys): a row copying them makes a step a real instrument does not have.

Here, per program:
  - the model alone (PJ_NOGMKEYS), every key of the GM range, single strokes (0.5 s: no roll) at
    velocities 64 and 100, dry, its loudest 400 ms K-weighted (tools/gmcompare.py lv_levels);
  - the fonts' shape from research/gm_compare/keys.json (gmcompare's own reading of them), each font
    less its mean, their mean per key, then its trend: a cubic over the keys (no zone survives it);
  - the row: the trend less the model's shape, then refined with the row in force (x0.8 of what is
    still missed, two rounds), within +-10 dB, its mean where the old row's was (the instrument's
    level, src/levels_data.h, is unchanged).

    tools/keytrend.py --bin BIN --programs 8-15,108,114 [--emit]            # from the model alone
    tools/keytrend.py --bin BIN --programs 8-15,108,114 --refine [--emit]   # after a build: what the rows still miss
"""
import argparse, json, os, re, shutil, sys
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
_argv = list(sys.argv); sys.argv = sys.argv[:1]
import gmcompare as g  # noqa: E402
sys.argv = _argv
from concurrent.futures import ProcessPoolExecutor  # noqa: E402

VELS, SLOT, HOLD = (64, 100), 2.2, 0.5
# (The glockenspiel and the xylophone sound G5..C8 and F4..C8, and fold any other key into that by octaves:
# their rows are by the key that sounds (src/instruments.cc gmKeyDb, PJ_BARS_ROWFOLD), probed there, and the
# fonts' shape, read over GM's 48..96 at whatever octave each font plays it, taken as its straight trend
# (dB per key) only. Until 2026-12-05 they were probed over 48..96, which -play moved up an octave as one
# part: each key's level was written an octave below the bar that made it.)
SOUNDING = {9: (79, 108), 13: (65, 108)}
OLD_SUFFIX = '-row1204'  # (the rows as they were, PJ_TUNEDPERC_KEYROW=0: src/instruments.cc gmKeyDb)


def measure_one(a):
    p, pjbin, work, env = a
    keys = list(range(SOUNDING[p][0], SOUNDING[p][1] + 1)) if p in SOUNDING else g.ky_keys(p)
    _, _, res = g.lv_one(p, 'pajupilli', 'pj', None, pjbin, work, env, (keys, list(VELS), SLOT, HOLD), True)
    by = {}
    for s, v in res['notes'].items():
        k, _ = map(int, s.split('/'))
        by.setdefault(k, []).append(v[0])
    return p, {k: float(np.mean(v)) for k, v in by.items() if len(v) == len(VELS)}


def measure(pjbin, progs, work, env, jobs):
    with ProcessPoolExecutor(jobs) as ex:
        return dict(ex.map(measure_one, [(p, pjbin, work, env) for p in progs]))


def fonts_trend(p):
    """key -> the fonts' mean shape's cubic trend (dB, mean 0 over the keys)."""
    R = json.load(open(g.KY_DATA))
    rel = g.ky_rel(R[str(p)], g.REFS)
    keys = sorted(k for k in g.ky_keys(p) if sum(k in rel.get(n, {}) for n in g.REFS) >= 2)
    sh = {n: {k: v - np.mean(list(r.values())) for k, v in r.items()} for n, r in rel.items() if r}
    m = np.array([np.mean([sh[n][k] for n in sh if k in sh[n]]) for k in keys])
    if p in SOUNDING:
        slope = np.polyfit(keys, m, 1)[0]
        ks = np.arange(SOUNDING[p][0], SOUNDING[p][1] + 1)
        t = slope * (ks - ks.mean())
        return dict(zip(map(int, ks), t)), dict(zip(map(int, ks), t))
    c = np.polyfit(keys, m, 3)
    t = np.polyval(c, keys)
    return dict(zip(keys, t - t.mean())), dict(zip(keys, m - m.mean()))


def read_rows(path):
    rows = {}
    for nm, ks, ds in re.findall(r'\{"([^"]+)", \d+, \{([^}]*)\}, \{([^}]*)\}\}', open(path).read()):
        rows[nm] = dict(zip(map(int, ks.split(',')), (float(x.strip().rstrip('f')) for x in ds.split(','))))
    return rows


def write_rows(path, new, comments, suffix=OLD_SUFFIX, knob='PJ_TUNEDPERC_KEYROW=0'):
    """Replace each named row in place; keep the old one beside it as NAME + suffix (once)."""
    L = open(path).read().split('\n')
    out = []
    for line in L:
        m = re.match(r'\s*\{"([^"]+)", \d+, \{([^}]*)\}, \{([^}]*)\}\},(.*)$', line)
        if m and m.group(1) in new:
            nm = m.group(1)
            if not any(('"%s%s"' % (nm, suffix)) in l for l in L):
                old = line.replace('{"%s",' % nm, '{"%s%s",' % (nm, suffix), 1)
                old = re.sub(r'//.*$', '// %s as it was until 2026-12-05, kept by hand (%s)' % (nm, knob), old)
                out.append(old)
            ks = sorted(new[nm])
            out.append('    {"%s", %d, {%s}, {%s}},  // %s' % (nm, len(ks), ', '.join(map(str, ks)),
                                                         ', '.join('%.1ff' % new[nm][k] for k in ks), comments[nm]))
            continue
        out.append(line)
    open(path, 'w').write('\n'.join(out))


def steps(d):
    k = sorted(d)
    s = np.diff([d[x] for x in k])
    return float(np.sqrt(np.mean(s ** 2))), float(np.abs(s).max())


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--bin', required=True)
    ap.add_argument('--programs', default='8-15,108,114')
    ap.add_argument('--work', default=os.path.join(g.ROOT, 'build', 'keytrend'))
    ap.add_argument('--jobs', type=int, default=10)
    ap.add_argument('--emit', action='store_true')
    ap.add_argument('--refine', action='store_true', help='measure with the rows in force and correct them')
    ap.add_argument('--smooth', default='', help='programs (e.g. 5) whose own key-to-key scatter is not the key\'s but '
                    'the stroke\'s (electric piano 2: free-running operators, each note its own phases): the model\'s '
                    'shape taken as its cubic trend, so the row is smooth')
    ap.add_argument('--suffix', default=OLD_SUFFIX, help='the old row kept as NAME + this (-row1205k: PJ_KEYROW_TREND=0)')
    a = ap.parse_args()
    knobs = {'-row1204': 'PJ_TUNEDPERC_KEYROW=0', '-row1205s': 'PJ_SYNTH_KEYROW=0', '-row1205k': 'PJ_KEYROW_TREND=0'}
    progs = []
    for part in a.programs.split(','):
        lo, _, hi = part.partition('-')
        progs += list(range(int(lo), int(hi or lo) + 1))
    names, _ = g.pj_names(os.path.abspath(a.bin))
    header = g.KY_HEADER
    rows = read_rows(header)
    pjbin = os.path.abspath(a.bin)
    os.makedirs(a.work, exist_ok=True)
    # (The binary reads the rows compiled in: --refine measures with the rows in force, after a build.)
    meas = measure(pjbin, progs, a.work, {} if a.refine else {'PJ_NOGMKEYS': '1'}, a.jobs)
    smooth = {int(x) for x in a.smooth.split(',') if x}
    for p in smooth & set(meas):
        ks = sorted(meas[p])
        c = np.polyfit(ks, [meas[p][k] for k in ks], 3)
        meas[p] = {k: float(np.polyval(c, k)) for k in ks}
    new, comments, report = {}, {}, []
    for p in progs:
        nm = names.get(p)
        if nm not in rows: continue
        tr, fm = fonts_trend(p)
        keys = sorted(k for k in tr if k in meas[p])
        mp = np.mean([meas[p][k] for k in keys])
        old = rows.get(nm + a.suffix, rows[nm])
        cur = rows[nm]
        if a.refine:  # (what the row in force still misses, x0.8)
            row = {k: cur.get(k, 0) - 0.8 * ((meas[p][k] - mp) - tr[k]) for k in keys}
        else:
            row = {k: tr[k] - (meas[p][k] - mp) for k in keys}
        off = (np.mean(list(old.values())) if p in SOUNDING and old is not cur or (p in SOUNDING and min(old) < SOUNDING[p][0])
               else np.mean([old.get(k, 0) for k in keys])) - np.mean(list(row.values()))
        new[nm] = {k: float(np.clip(row[k] + off, -10, 10)) for k in keys}
        res = {k: (meas[p][k] - mp) - tr[k] for k in keys}
        report.append((p, nm, steps({k: meas[p][k] for k in keys}), steps({k: fm[k] for k in keys}),
                       float(np.sqrt(np.mean([v * v for v in res.values()])))))
    json.dump({'meas': meas, 'rows': new}, open(os.path.join(a.work, 'keytrend%s.json' % ('_refine' if a.refine else '')), 'w'))
    for p, nm, sr, sf, rr in report:
        print('GM %d %s: %s steps rms %.2f max %.1f, off the fonts\' trend rms %.2f; the fonts\' mean steps rms %.2f max %.1f'
              % (p + 1, nm, 'with the row' if a.refine else 'the model alone', sr[0], sr[1], rr, sf[0], sf[1]))
    if a.emit:
        for nm in new:
            comments[nm] = ('by hand 2026-12-05, tools/keytrend.py: the fonts\' trend (a cubic, not their sample zones) '
                            'less the model\'s own keys, refined with the row in force')
        write_rows(header, new, comments, a.suffix, knobs.get(a.suffix, 'the old rows'))
        print('wrote rows: ' + ', '.join(new))


if __name__ == '__main__':
    main()
