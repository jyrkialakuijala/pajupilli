#!/usr/bin/env python3
"""The recorders' rows of the level tables (a General MIDI program -play shares between four instruments, so
the tables' own tools, by program, cannot measure them): each measured alone, -reinstrument recorder=NAME.

    tools/recorderlevels.py trim    src/levels_data.h: BS.1770, as tools/levels.py (to the median's -28.2 LUFS)
    tools/recorderlevels.py vel     src/velgain_data.h: as tools/velcurve.py -emit-winds
    tools/recorderlevels.py keys    src/gmkeys_data.h and src/gmlevels_data.h: every key equally loud, A-weighted (dry, the
                                    held note's 0.35 .. 1.1 s, velocities 64 and 100, the scale up and down; and what the
                                    aimed instrument's openings add in a room, over rooms and seats), what is off
                                    its recorder's mean taken from the tables in force, key by key, unsmoothed; each
                                    recorder's mean level stays. A loud velocity's gain adds to a key's and the sum is
                                    limited to +6 dB, so the highest key gain is KEY_TOP. Run twice (build between).
    tools/recorderlevels.py check   the same measured, nothing written
(-bin FILE, -src DIR: another program and its sources.) Build between the three. "recorder" (the alto by its
General MIDI name) has the alto's rows."""
import os, re, stat, struct, subprocess, sys, tempfile
import numpy as np
from concurrent.futures import ThreadPoolExecutor
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
import levels, velcurve
ARGS = sys.argv[1:]


def opt(name, default):
    return ARGS[ARGS.index(name) + 1] if name in ARGS else default


BIN, SRC = os.path.abspath(opt('-bin', os.path.join(ROOT, 'pajupilli'))), opt('-src', os.path.join(ROOT, 'src'))
LO = {'soprano-recorder': 72, 'alto-recorder': 65, 'tenor-recorder': 60, 'bass-recorder': 53}


def rows(fname, new):
    """Writes rows (name -> its line) into a table, the others kept; a new one after the last recorder's."""
    path = os.path.join(SRC, fname)
    lines = open(path).read().split('\n')
    new = dict(new, recorder=new['alto-recorder'].replace('"alto-recorder"', '"recorder"'))
    for name in ['recorder'] + list(LO):
        k = [i for i, l in enumerate(lines) if l.strip().startswith('{"%s",' % name)]
        if k:
            lines[k[0]] = new[name]
        else:
            at = max(i for i, l in enumerate(lines) if re.match(r'\s*\{"(\w+-)?recorder",', l))
            lines.insert(at + 1, new[name])
    open(path, 'w').write('\n'.join(lines))
    print('wrote', path)


def wrapper(d, name):
    path = os.path.join(d, name)
    open(path, 'w').write('#!/bin/sh\nexec %s -reinstrument recorder=%s "$@"\n' % (BIN, name))
    os.chmod(path, os.stat(path).st_mode | stat.S_IXUSR)
    return path


def trim():
    levels.FLUTE = BIN
    env = dict(os.environ, PJ_NOLEVELS='1')
    out = {}
    for n in LO:
        v = levels.measure(n, env)[1]
        out[n] = '    {"%s", %.1ff},  // (tools/recorderlevels.py)' % (n, np.clip(-28.2 - v, -18, 18))
        print(n, '%.1f LUFS' % v)
    rows('levels_data.h', out)


def vel(d):
    out = {}
    for n, lo in LO.items():
        velcurve.PAJUPILLI = wrapper(d, n)
        with ThreadPoolExecutor(8) as ex:
            res = list(ex.map(lambda v: velcurve.part_level(d, 74, (lo + 5, lo + 12, lo + 17), v, True), velcurve.VELS))
        own = [r[0] for r in res]
        assert res[0][1] == n and None not in own, res[0]
        g = velcurve.wind_gain_curve(own)
        print('%-17s own' % n, ' '.join('%5.1f' % (o - np.interp(90, velcurve.VELS, own)) for o in own))
        out[n] = '    {"%s", {%s}},  // (tools/recorderlevels.py)' % (n, ', '.join('%.1f' % x for x in g))
    rows('velgain_data.h', out)


def table(fname, rx):
    return {m[0]: m[1:] for m in re.findall(rx, open(os.path.join(SRC, fname)).read())}


SLOT, HOLD, KEY_TOP = 2.0, 1.2, 1.0


ROOMS, PANS = ('booth', 'studio', 'smallhall', 'hall', 'church'), (10, 34, 52, 64, 76, 94, 118)


def scale(name, vel, order, room='dry', pan=64, aim='1'):
    """key -> LAeq (dB, to one file's own reference) of the recorder's compass played as separate held notes."""
    ks = list(range(LO[name], LO[name] + 27))[::order]
    at = {k: 0.5 + i * SLOT for i, k in enumerate(ks)}
    tk = lambda s: int(round(s * 960))
    ev = [(0, 0, b'\xff\x51\x03' + (500000).to_bytes(3, 'big')), (0, 0, bytes([0xc0, 74])), (0, 0, bytes([0xb0, 10, pan]))]
    for k, t in at.items():
        ev += [(tk(t), 2, bytes([0x90, k, vel])), (tk(t + HOLD), 1, bytes([0x80, k, 0]))]
    body, last = b'', 0
    for t, _, e in sorted(ev, key=lambda e: e[:2]):
        body += velcurve.var(t - last) + e
        last = t
    body += velcurve.var(960) + b'\xff\x2f\x00'
    with tempfile.TemporaryDirectory() as d:
        mid, wav = os.path.join(d, 's.mid'), os.path.join(d, 's.wav')
        open(mid, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, 480) + b'MTrk' + struct.pack('>I', len(body)) + body)
        r = subprocess.run([BIN, '-director', 'off', '-reinstrument', 'recorder=' + name, '-play', mid, '-room', room, '-o', wav],
                           env=dict(os.environ, PJ_PLAY_VELMEDIAN='1000', PJ_THREADS='2', PJ_HELD_AIM=aim), capture_output=True, text=True)
        assert name in r.stderr + r.stdout, r.stderr
        fs, x = velcurve.wavfile.read(wav)
    xa = velcurve.a_weight(x.astype(float).T, fs)
    return {k: 10 * np.log10(np.mean(xa[:, int((t + 0.35) * fs):int((t + 1.1) * fs)] ** 2) + 1e-20) for k, t in at.items()}


def off():
    """name -> its keys' levels less their mean (dB), the mean over both velocities and directions."""
    jobs = [(n, v, o) for n in LO for v in (64, 100) for o in (1, -1)]
    with ThreadPoolExecutor(6) as ex:
        res = list(ex.map(lambda j: scale(*j), jobs))
    rel = lambda L: (lambda y: y - y.mean())(np.array([L[k] for k in sorted(L)]))
    out = {n: np.mean([rel(L) for L, j in zip(res, jobs) if j[0] == n], 0) for n in LO}
    for n, y in out.items():
        print('%-17s dry: sd %.2f dB, %+.1f .. %+.1f, largest step %.1f' % (n, y.std(), y.min(), y.max(), abs(np.diff(y)).max()))
    # (In a room the player's aiming (Tube::aimOn) sounds each opening from its own place, where dry they add
    # up at a point: an alto's or a tenor's top octave 6-10 dB louder in every room. Only a model running at
    # 48 kHz has such places, so the soprano's and the bass's difference is 0. Each key's difference, aimed less
    # not, in the same room and seat: the mean over the rooms and seats.)
    jobs = [(n, 80, 1, r, p, a) for n in LO for r in ROOMS for p in PANS for a in ('1', '0')]
    with ThreadPoolExecutor(8) as ex:
        res = list(ex.map(lambda j: scale(*j), jobs))
    for n in LO:
        d = np.array([rel(a) - rel(b) for a, b, j in zip(res[::2], res[1::2], jobs[::2]) if j[0] == n])
        y = out[n] = out[n] + d.mean(0)
        print('%-17s in rooms: sd %.2f dB, %+.1f .. %+.1f, largest step %.1f (standard error %.1f)' % (
            n, y.std(), y.min(), y.max(), abs(np.diff(y)).max(), d.reshape(len(ROOMS), -1, 27).mean(1).std(0).mean() / len(ROOMS) ** 0.5))
    return out


def keys():
    lv = {k: float(v[0]) for k, v in table('gmlevels_data.h', r'\{"([^"]+)", (-?[\d.]+)f\}').items()}
    old = {n: dict(zip(map(int, a.split(',')), (float(x.strip().rstrip('f')) for x in b.split(','))))
           for n, (a, b) in table('gmkeys_data.h', r'\{"([^"]+)", \d+, \{([^}]*)\}, \{([^}]*)\}\}').items()}
    KL, LL = {}, {}
    for n, miss in off().items():
        k = list(range(LO[n], LO[n] + 27))
        tot = np.array([lv.get(n, 0) + old.get(n, {}).get(x, 0) for x in k]) - miss
        level = round(tot.max() - KEY_TOP, 1)
        KL[n] = '    {"%s", 27, {%s}, {%s}},  // GM 75 Recorder (tools/recorderlevels.py: equally loud, A-weighted)' % (
            n, ', '.join(map(str, k)), ', '.join('%.1ff' % x for x in tot - level))
        LL[n] = '    {"%s", %.1ff},  // GM 75 Recorder (tools/recorderlevels.py)' % (n, level)
    rows('gmkeys_data.h', KL)
    rows('gmlevels_data.h', LL)


if __name__ == '__main__':
    with tempfile.TemporaryDirectory() as tmp:
        if 'trim' in ARGS: trim()
        if 'vel' in ARGS: vel(tmp)
        if 'keys' in ARGS: keys()
        if 'check' in ARGS: off()
