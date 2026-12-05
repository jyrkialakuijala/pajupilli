#!/usr/bin/env python3
"""The pianos' treble rows by perceived loudness (src/gmkeys_data.h; weaknesses.md 4; 2026-12-05).

tools/pianoeven.py evened each piano's keys about its own trend in a plain level (the loudest 400 ms,
K-weighted). Heard, the grand was better, "but perhaps around one octave below the highest note there is
a lower perceived volume of keys". In the treble a note is a short, nearly pure tone with the hammer's
knock on it: a 400 ms energy misjudges it. Measured by a loudness model for short sounds
(tools/loudness.py: each key's largest short-term loudness, phon, both ears), the grand's keys F6..C#7
lay 5-10 phon under a line from C6 to C8 (C7 the lowest), the top octave rising again by the ear's
4 kHz and the knock; the bright piano and the upright the same.

Here, from C6 up, a key's row is refitted toward a straight line in phon: through the piano's own level
at B5..C#6 (the joint), with the slope that least squares the measured keys C6..C8 (so the treble's
mean level stays: the dip raised, the top lowered as much). Below C6 the rows stay as pianoeven.py fitted
them. The rows are strokes (src/instruments.cc velocityRemap): what a key asks over the hardest stroke
is given up evenly over the dynamics, so a raised key gets its row at soft and middle velocities and
little at fortissimo. The fit emulates a row by the velocity sent (PJ_NOGMKEYS=1 and the remap done
here), so no build is needed between steps; the result is written back and checked with the build.

    tools/pianoloud.py --bin BIN [--only grand-piano,...] [--room dry] [--iters 4] [--emit]
"""
import argparse, json, math, os, re, struct, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor
import numpy as np

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
_argv = list(sys.argv); sys.argv = sys.argv[:1]
import synthcompare as sc  # noqa: E402
import pianoeven as pe  # noqa: E402
import loudness  # noqa: E402
sys.argv = _argv

ROOT = pe.ROOT
VELDATA = os.path.join(ROOT, 'src', 'velgain_data.h')
VG_VELS = (8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120, 127)
SLOT, HOLD = 2.0, 1.0
LO = 84          # C6: the row refitted from here up
JOINT = (83, 84, 85)
SUFFIX = '-row1205e'  # the rows as pianoeven.py left them (PJ_PIANO_LOUDROW=0)


def gm_db(v): return 33.3 * math.log10(v / 90)


def vel_table(name):
    m = re.search(r'\{"%s", \{([^}]*)\}\}' % re.escape(name), open(VELDATA).read())
    return [float(x) for x in m.group(1).split(',')] if m else None


def table_db(t, v):
    v = min(max(v, VG_VELS[0]), 127)
    i = 0
    while i + 2 < len(VG_VELS) and VG_VELS[i + 1] < v: i += 1
    a = (v - VG_VELS[i]) / (VG_VELS[i + 1] - VG_VELS[i])
    return t[i] + a * (t[i + 1] - t[i])


def remap(t, v, kdb):
    """src/instruments.cc velocityRemap."""
    if t is None and kdb == 0: return v
    td = (lambda u: table_db(t, u)) if t else (lambda u: 0.0)
    top = gm_db(127) - td(127); over = gm_db(127) + kdb - top; rng = gm_db(127) - gm_db(1)
    want = gm_db(v) + kdb
    if over > 0: want -= min(over, 0.9 * rng) * (gm_db(v) - gm_db(1)) / rng
    for u in range(1, 127):
        if gm_db(u) - td(u) >= want: return u
    return 127


def sent_velocity(t, v, kdb):
    """The velocity to send with the rows off (PJ_NOGMKEYS) for the stroke the row would ask."""
    u = remap(t, v, kdb)
    best = min(range(1, 128), key=lambda w: (abs(remap(t, w, 0) - u), w))
    return best


def write_mid(path, prog, notes):
    tpq = 480
    tick = lambda s: int(round(s * 2 * tpq))
    ev = [(0, bytes([0xC0, prog]))]
    for k, v, t in notes:
        ev.append((tick(t), bytes([0x90, k, v]))); ev.append((tick(t + HOLD), bytes([0x80, k, 0])))
    ev.sort(key=lambda e: (e[0], e[1][0] & 0xF0 == 0x90))
    body = bytearray(); last = 0
    for t, e in ev: body += sc._enc_vlq(t - last) + e; last = t
    body += sc._enc_vlq(tick(SLOT)) + b'\xff\x2f\x00'
    open(path, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, tpq) + b'MTrk' + struct.pack('>I', len(body)) + bytes(body))


def measure_part(a):
    pjbin, name, items, room, env = a  # items: (key, vel asked, vel sent)
    prog, extra = pe.PIANOS[name]
    work = tempfile.mkdtemp(dir=os.path.join(ROOT, 'build'))
    try:
        mid, wav = os.path.join(work, 'p.mid'), os.path.join(work, 'p.wav')
        notes = [(k, s, i * SLOT + 0.5) for i, (k, v, s) in enumerate(items)]
        write_mid(mid, prog, notes)
        r = subprocess.run([pjbin, '-director', 'off', '-room', room] + extra + ['-play', mid, '-o', wav],
                           env=dict(os.environ, PJ_PLAY_VELMEDIAN='1000', PJ_THREADS='1', **env), capture_output=True, text=True)
        if r.returncode != 0: raise RuntimeError((r.stdout + r.stderr)[-2000:])
        x = sc.load_wav(wav)
        m = re.search(r'peak [\d.]+: the whole song (-?[\d.]+) dB down', r.stdout + r.stderr)
        if m: x = x * 10 ** (-float(m.group(1)) / 20)
        _, S, _ = loudness.stl(x)
        out = {}
        for (k, v, s), (_, _, t) in zip(items, notes):
            out[(k, v)] = float(loudness.phon(S[int((t - 0.05) * 1000):int((t + SLOT - 0.1) * 1000)].max()))
        return out
    finally:
        for f in os.listdir(work): os.remove(os.path.join(work, f))
        os.rmdir(work)


def measure(pjbin, name, row, keys, vels, room, emulate=True, jobs=12):
    """(key, vel) -> phon, the row emulated by the velocity sent (or the build's own row)."""
    t = vel_table(name)
    items = [(k, v, sent_velocity(t, v, row.get(k, 0.0)) if emulate else v) for k in keys for v in vels]
    parts = [items[i:i + 6] for i in range(0, len(items), 6)]
    env = {'PJ_NOGMKEYS': '1'} if emulate else {}
    out = {}
    with ThreadPoolExecutor(jobs) as ex:
        for d in ex.map(measure_part, [(pjbin, name, p, room, env) for p in parts]): out.update(d)
    return out


def mean_by_key(d, keys, vels): return {k: float(np.mean([d[(k, v)] for v in vels])) for k in keys}


def target_line(P):
    a = float(np.mean([P[k] for k in JOINT]))
    ks = np.array([k for k in sorted(P) if k >= LO], float)
    y = np.array([P[int(k)] for k in ks])
    s = float(np.sum((y - a) * (ks - LO)) / np.sum((ks - LO) ** 2))
    return {int(k): a + s * (k - LO) for k in ks}, a, s


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--bin', required=True)
    ap.add_argument('--only', default='grand-piano,bright-piano,upright-piano')
    ap.add_argument('--room', default='dry')
    ap.add_argument('--vels', default='40,64,80,110')
    ap.add_argument('--iters', type=int, default=4)
    ap.add_argument('--cap', type=float, default=12.0)
    ap.add_argument('--emit', action='store_true')
    ap.add_argument('--log', default='')
    ap.add_argument('--fromlog', default='', help='write the rows of an earlier --log run (with --emit), no measuring')
    a = ap.parse_args()
    vels = tuple(int(v) for v in a.vels.split(','))
    pjbin = os.path.abspath(a.bin)
    rows = pe.read_rows()
    keys = list(range(JOINT[0], 109))
    new, log = {}, {}
    if a.fromlog:
        new = {nm: {int(k): v for k, v in d['row'].items()} for nm, d in json.load(open(a.fromlog)).items() if nm in a.only.split(',')}
    for nm in ([] if a.fromlog else a.only.split(',')):
        base = rows.get(nm + SUFFIX, rows[nm])  # (refit from the evenness row, not from an earlier refit)
        row = {k: pe.row_at(base, k) for k in pe.KEYS}
        d0 = measure(pjbin, nm, row, keys, vels, a.room)
        P0 = mean_by_key(d0, keys, vels)
        T, anchor, slope = target_line(P0)
        print('%s: joint %.1f phon, slope %+.3f phon a key' % (nm, anchor, slope))
        d, P = d0, P0
        for it in range(a.iters):
            for k in T:
                row[k] = float(np.clip(row[k] + 0.8 * (T[k] - P[k]), -a.cap, a.cap))
            d = measure(pjbin, nm, row, keys, vels, a.room)
            P = mean_by_key(d, keys, vels)
            res = [P[k] - T[k] for k in T]
            print('  iter %d: off the line rms %.2f max %.1f' % (it + 1, float(np.sqrt(np.mean(np.square(res)))), max(map(abs, res))))
        new[nm] = row
        log[nm] = {'anchor': anchor, 'slope': slope, 'before': {'%d,%d' % kv: x for kv, x in d0.items()},
                   'after': {'%d,%d' % kv: x for kv, x in d.items()}, 'row': row, 'target': T}
        for k in keys:
            print('   %3d %s  %s -> %s  target %.1f  row %+.1f -> %+.1f' % (
                k, ' ', ' '.join('%5.1f' % d0[(k, v)] for v in vels), ' '.join('%5.1f' % d[(k, v)] for v in vels),
                T.get(k, P0[k]), pe.row_at(base, k), row[k]))
    if a.log and not a.fromlog: json.dump(log, open(a.log, 'w'))
    if a.emit:
        L = open(pe.HEADER).read().split('\n')
        out = []
        for line in L:
            m = re.match(r'\s*\{"([^"]+)", \d+, \{([^}]*)\}, \{([^}]*)\}\},(.*)$', line)
            if m and m.group(1) in new:
                nm = m.group(1)
                if not any(('"%s%s"' % (nm, SUFFIX)) in l for l in L):
                    old = line.replace('{"%s",' % nm, '{"%s%s",' % (nm, SUFFIX), 1)
                    old = re.sub(r'//.*$', '', old).rstrip() + '  // %s by evenness alone (tools/pianoeven.py), kept by hand (PJ_PIANO_LOUDROW=0)' % nm
                    out.append(old)
                ks = sorted(new[nm])
                out.append('    {"%s", %d, {%s}, {%s}},  // by hand 2026-12-05, tools/pianoeven.py, the treble from C6 by tools/pianoloud.py: '
                           'toward a line in perceived loudness (PJ_PIANO_KEYROW, PJ_PIANO_LOUDROW)'
                           % (nm, len(ks), ', '.join(map(str, ks)), ', '.join('%.1ff' % new[nm][k] for k in ks)))
                continue
            out.append(line)
        open(pe.HEADER, 'w').write('\n'.join(out))
        print('wrote rows: ' + ', '.join(new))


if __name__ == '__main__':
    main()
