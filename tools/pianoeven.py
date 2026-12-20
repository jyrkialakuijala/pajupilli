#!/usr/bin/env python3
"""The pianos' key rows for evenness (src/gmkeys_data.h; weaknesses.md 4; 2026-12-05).

A piano's keys, each struck alone at the same velocity, came out uneven from key to key where a
note is little more than its fundamental: the grand G6 -> G#6 -6 dB and A6 -> A#6 -5 at velocities
64-120, the upright and the honky-tonk 7-10 dB under their neighbours at A6-B6, the bright piano
C6 -> C#6 -5. In the treble a note takes whatever the board and the pair do at its one frequency
(research/piano.md 11, "Evenness"): the bridge point's place among the board's modes, the patches'
paths to the pair. On a real piano the voicer and the pianist even that out by ear: the voicer by the
felt, the pianist by the touch (the struck instruments' rows say the same: the player evening the
scale, src/instruments.cc velocityRemap). So here a key's row asks of its stroke what its neighbours
give: the target is the instrument's own trend over the keys (its register balance, voiced by ear,
kept), not the fonts', and only the key-to-key scatter around it is taken out.

Per instrument:
  - every key A0..C8 struck alone at velocities 40, 64 and 100 (the first fit 64 and 100, then refined at all three) through -play (dry, the director off, the
    rows off: PJ_NOGMKEYS), its loudest 400 ms K-weighted (tools/gmcompare.py lv_levels), the
    velocities' mean;
  - the trend: a local quadratic over the keys, Gaussian weights (sigma 5 keys), twice, the second
    time with each key's weight lowered by how far it lay off the first (a hole of two or three keys
    does not pull the trend down with it);
  - the instrument's old row's own trend added (the honky-tonk's and the electric grand's rows, which
    copied the fonts' zones, keep only their broad shape);
  - the row: the trend less the model, then twice with the row in force (x0.8 of what is still
    missed), within +-8 dB, its mean over C3, C4, C5 0 (the instrument's level, src/levels_data.h,
    and the grand as every level's yardstick, unchanged).

    tools/pianoeven.py --bin BIN [--only grand-piano,...] [--emit]
    tools/pianoeven.py --bin BIN --refine [--emit]     # after a build: with the rows in force
"""
import argparse, os, re, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
_argv = list(sys.argv); sys.argv = sys.argv[:1]
import gmcompare as g  # noqa: E402
import synthcompare as sc  # noqa: E402
sys.argv = _argv

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HEADER = os.path.join(ROOT, 'src', 'gmkeys_data.h')
# name -> (GM program, extra arguments)
PIANOS = {'grand-piano': (0, []), 'bright-piano': (1, []), 'electric-grand': (2, []), 'honky-tonk': (3, []),
          'upright-piano': (0, ['-reinstrument', 'grand-piano=upright-piano'])}
VELS, SLOT, HOLD = (40, 64, 100), 2.0, 1.0
KEYS = list(range(21, 109))
ANCHOR = (48, 60, 72)
OLD_SUFFIX = '-row1205p'


def write_mid(path, prog, keys, vels):
    tpq = 480
    tick = lambda s: int(round(s * 2 * tpq))
    ev = [(0, bytes([0xC0, prog]))]
    lay = []
    for i, (k, v) in enumerate((k, v) for k in keys for v in vels):
        t = i * SLOT + 0.5
        lay.append((k, v, t))
        ev.append((tick(t), bytes([0x90, k, v]))); ev.append((tick(t + HOLD), bytes([0x80, k, 0])))
    ev.sort(key=lambda e: (e[0], e[1][0] & 0xF0 == 0x90))
    body = bytearray(); last = 0
    for t, e in ev: body += sc._enc_vlq(t - last) + e; last = t
    body += sc._enc_vlq(tick(SLOT)) + b'\xff\x2f\x00'
    open(path, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, tpq) + b'MTrk' + struct.pack('>I', len(body)) + bytes(body))
    return lay


def measure_part(a):
    """One render of a run of keys: {(key, vel): level dB}."""
    pjbin, name, keys, env = a
    prog, extra = PIANOS[name]
    work = tempfile.mkdtemp(dir=os.path.join(ROOT, 'build'))
    try:
        mid, wav = os.path.join(work, 'p.mid'), os.path.join(work, 'p.wav')
        lay = write_mid(mid, prog, keys, VELS)
        r = subprocess.run([pjbin, '-director', 'off', '-room', 'dry'] + extra + ['-play', mid, '-o', wav],
                           env=dict(os.environ, PJ_PLAY_VELMEDIAN='1000', PJ_THREADS='1', **env), capture_output=True, text=True)
        if r.returncode != 0: raise RuntimeError((r.stdout + r.stderr)[-2000:])
        x = sc.load_wav(wav)
        m = re.search(r'peak [\d.]+: the whole song (-?[\d.]+) dB down', r.stdout + r.stderr)
        if m: x = x * 10 ** (-float(m.group(1)) / 20)
        return {(k, v): g.lv_levels(x, t - 0.05, SLOT)[0] for k, v, t in lay}
    finally:
        for f in os.listdir(work): os.remove(os.path.join(work, f))
        os.rmdir(work)


def measure(pjbin, name, env, jobs=3):
    """key -> the mean over VELS of its level."""
    parts = [KEYS[i:i + 8] for i in range(0, len(KEYS), 8)]
    out = {}
    with ThreadPoolExecutor(jobs) as ex:
        for d in ex.map(measure_part, [(pjbin, name, p, env) for p in parts]):
            out.update(d)
    return {k: float(np.mean([out[(k, v)] for v in VELS])) for k in KEYS}


def trend(lv, sigma=5.0):
    """A robust local quadratic over the keys."""
    k = np.array(sorted(lv), float)
    y = np.array([lv[int(x)] for x in k])
    w0 = np.ones_like(y)
    t = y
    for it in range(3):
        t = np.empty_like(y)
        for i, x in enumerate(k):
            w = np.exp(-0.5 * ((k - x) / sigma) ** 2) * w0
            A = np.stack([np.ones_like(k), k - x, (k - x) ** 2], 1)
            c = np.linalg.lstsq(A * np.sqrt(w)[:, None], y * np.sqrt(w), rcond=None)[0]
            t[i] = c[0]
        r = y - t
        s = 1.4826 * np.median(np.abs(r)) + 1e-6
        w0 = 1 / (1 + (r / (2 * s)) ** 2)
    return {int(x): float(v) for x, v in zip(k, t)}


def steps(d):
    k = sorted(d)
    s = np.diff([d[x] for x in k])
    return float(np.sqrt(np.mean(s ** 2))), float(np.abs(s).max())


def read_rows():
    rows = {}
    for nm, ks, ds in re.findall(r'\{"([^"]+)", \d+, \{([^}]*)\}, \{([^}]*)\}\}', open(HEADER).read()):
        rows[nm] = dict(zip(map(int, ks.split(',')), (float(x.strip().rstrip('f')) for x in ds.split(','))))
    return rows


def row_at(row, k):
    if not row: return 0.0
    ks = sorted(row)
    return float(np.interp(k, ks, [row[x] for x in ks]))


def write_rows(new, comment):
    """Replace each named row in place (or add it after the first row); the old one kept as NAME-row1205p."""
    L = open(HEADER).read().split('\n')
    out = []
    for line in L:
        m = re.match(r'\s*\{"([^"]+)", \d+, \{([^}]*)\}, \{([^}]*)\}\},(.*)$', line)
        if m and m.group(1) in new:
            nm = m.group(1)
            if 'pianoeven.py' not in line and not any(('"%s%s"' % (nm, OLD_SUFFIX)) in l for l in L):
                old = line.replace('{"%s",' % nm, '{"%s%s",' % (nm, OLD_SUFFIX), 1)
                old = re.sub(r'//.*$', '', old).rstrip() + '  // %s as it was until 2026-12-05, kept by hand (PJ_PIANO_KEYROW=0)' % nm
                out.append(old)
            continue  # (the new row goes at the top)
        out.append(line)
        if re.match(r'\s*(?:const|constexpr) GmKeys kGmKeys\[\] = \{', line):
            for nm in new:
                ks = sorted(new[nm])
                out.append('    {"%s", %d, {%s}, {%s}},  // %s' % (nm, len(ks), ', '.join(map(str, ks)),
                                                             ', '.join('%.1ff' % new[nm][k] for k in ks), comment))
    open(HEADER, 'w').write('\n'.join(out))


def main():
    global VELS
    ap = argparse.ArgumentParser()
    ap.add_argument('--bin', required=True)
    ap.add_argument('--only', default=','.join(PIANOS))
    ap.add_argument('--emit', action='store_true')
    ap.add_argument('--refine', action='store_true')
    ap.add_argument('--sigma', type=float, default=5.0)
    ap.add_argument('--jobs', type=int, default=3, help='renders at once (the machine is shared: 2-3)')
    ap.add_argument('--vels', default='40,64,100', help='the velocities measured (their mean level a key)')
    a = ap.parse_args()
    VELS = tuple(int(v) for v in a.vels.split(','))
    pjbin = os.path.abspath(a.bin)
    rows = read_rows()
    new = {}
    for nm in a.only.split(','):
        cur = rows.get(nm, {})
        old = rows.get(nm + OLD_SUFFIX, cur if not a.refine else {})
        if a.refine:
            lv = measure(pjbin, nm, {}, a.jobs)
        else:
            lv = measure(pjbin, nm, {'PJ_NOGMKEYS': '1'}, a.jobs)
        # the target: the trend of what is heard with the old row (the model alone + the old row's trend)
        if a.refine:
            base = {k: lv[k] - row_at(cur, k) for k in KEYS}  # (the model alone, by the row in force)
        else:
            base = lv
        oldt = trend({k: row_at(old, k) for k in KEYS}, a.sigma) if old else {k: 0.0 for k in KEYS}
        tb = trend(base, a.sigma)
        target = {k: tb[k] + oldt[k] for k in KEYS}
        if a.refine:
            row = {k: row_at(cur, k) + 0.8 * (target[k] - lv[k]) for k in KEYS}
        else:
            row = {k: target[k] - base[k] for k in KEYS}
        off = -np.mean([row[k] for k in ANCHOR])
        new[nm] = {k: float(np.clip(row[k] + off, -8, 8)) for k in KEYS}
        res = {k: lv[k] - target[k] for k in KEYS}
        print('%s: %s steps rms %.2f max %.1f; off its trend rms %.2f max %.1f; row %+.1f .. %+.1f'
              % (nm, 'with the row' if a.refine else 'alone', *steps(lv), float(np.sqrt(np.mean([v * v for v in res.values()]))),
                 max(abs(v) for v in res.values()), min(new[nm].values()), max(new[nm].values())))
        worst = sorted(res, key=lambda k: -abs(res[k]))[:6]
        print('   most off: ' + ', '.join('%d %+.1f' % (k, res[k]) for k in sorted(worst)))
    if a.emit:
        write_rows(new, 'by hand 2026-12-05, tools/pianoeven.py: the piano\'s own trend less its keys (evenness), '
                   'refined with the row in force (PJ_PIANO_KEYROW)')
        print('wrote rows: ' + ', '.join(new))


if __name__ == '__main__':
    main()
