#!/usr/bin/env python3
"""The upright's and the honky-tonk's treble trim rows (src/uprighttrim_data.h); with --bright the bright
piano's (src/brighttrim_data.h: the grand's felt and treble hammers on it, PJ_BRIGHT_GRANDWORK=1, against it as it was).

    tools/pianotrim.py [--out src/uprighttrim_data.h]
    tools/pianotrim.py --bright [--out src/brighttrim_data.h]
    tools/pianotrim.py --mid [--out src/pianomidtrim_data.h]
    tools/pianotrim.py --mid --upright [--out src/uprightmidtrim_data.h]
    tools/pianotrim.py --cp [--out src/cptrim_data.h]
    tools/pianotrim.py --table [-j N] [--step 6] [--out src/pianostriketable.h]
    tools/pianotrim.py --attack [--only NAME,...] [--step 6] [-j N] [--out src/pianostriketrim_data.h]
    tools/pianotrim.py --reach [-j N] [--out src/pianostriketrim_data.h]
    tools/pianotrim.py --midadd [-j N] [--out src/pianostriketrim_data.h]

With --mid: the grand's rows for its harder middle hammers (PJ_PIANO_MIDHARD 1 and 2, src/pianoinst.cc), against
PJ_PIANO_MIDHARD 0, keys B2 .. E5 (the rest of src/pianomidtrim_data.h kept as it is). With --mid --upright: the
upright's (PJ_UP_MIDHARD 1 and 2 against 0, src/uprightmidtrim_data.h), its treble rows (PJ_UP_TREBLETRIM) on in both,
as it plays them after these.

With --cp: the electric grand's rows under the grand's later work (src/electricgrand.cc PJ_CP_GRANDWORK): its keys
played as loud as without the hereditary felt and the pitch's rise (PJ_CP_RELAXMIX 0, PJ_CP_GLIDE 0), the top speed in
both (src/cptrim_data.h, PJ_CP_GRANDTRIM).

With --attack: the grand's rows for its middle attack (src/pianoinst.cc, GrandPiano.md 10): the strike place at 1/5 .. 1/32
but 1/8 (PJ_PIANO_MIDSTRIKE), the graded nap (PJ_PIANO_NAPGRADE 8, PJ_PIANO_NAPCENTRE 0.5 and 1), the heavier middle hammers
(PJ_PIANO_MIDMH 1.1), the strings met unevenly (PJ_PIANO_UNEVEN 1), each against the grand as it plays, keys A2 .. F5 (the
rest of src/pianostriketrim_data.h kept as it is; --only: those tables alone).

With --reach: the grand's rows for its middle's harder core reached sooner (PJ_PIANO_MIDREACH 0.5 and 0.25, src/piano.cc;
GrandPiano.md 13), keys B2 .. C5, against the grand as it plays now (every other row on: these are applied before them).

With --midadd: the grand's row for its heavier hammers round C4 (PJ_PIANO_MIDADD 0.8e-3 kg at C4), F2 .. G#5, against the
grand as it plays without them. At 48 and up the change is small and smooth over the keys: every fourth key's level
difference over the level's slope (regularized: a flat stretch moves nothing), linearly between the keys. Under it the nap
makes each key its own: every key, by the new levels on a grid of strokes, the level weighed against the stroke's move.

With the grand's later work on them (src/pianoinst.cc uprightGrandWork) the treble hammers are half as heavy
and (the upright's) their felt steeper, from F#4 (MIDI 66) up. Each treble key is then played by the stroke that
gives it the A-weighted level (dry, 0-2.5 s) it had with the treble hammers as they were (PJ_UP_TREBLEMH 1,
PJ_UP_TREBLECOL 0), everything else as it is now (the top speed included): at each of the table's 16
velocities, the old level is read, and the velocity (fractional, by the new levels on a finer grid) that gives
it. As src/pianotrim_data.h for the grand.
"""
import argparse, os, subprocess, tempfile, time
from concurrent.futures import ThreadPoolExecutor, as_completed
import numpy as np
from scipy.io import wavfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VELS = [8, 16, 24, 32, 40, 48, 56, 64, 72, 80, 88, 96, 104, 112, 120, 127]
FINE = sorted(set(list(range(3, 128, 3)) + [127]))
KEYS = range(66, 109)


def aweight(f):
    f2 = f * f
    ra = (12194 ** 2 * f2 * f2) / ((f2 + 20.6 ** 2) * np.sqrt((f2 + 107.7 ** 2) * (f2 + 737.9 ** 2)) * (f2 + 12194 ** 2))
    return ra * 10 ** (2.0 / 20)


def level(inst, key, vel, env, tmp):
    wav = os.path.join(tmp, f'{inst}-{key}-{vel}-{abs(hash(tuple(sorted(env.items())))) % 10**8}.wav')
    subprocess.run([os.environ.get('PJ_TRIM_BIN', os.path.join(ROOT, 'pajupilli')), '-inst', inst, '-seq', f'on {key} {vel} wait 2.5 off {key}', '-o', wav],
                   env={**os.environ, 'PJ_UP_TREBLETRIM': '0', **env}, capture_output=True)
    fs, x = wavfile.read(wav)
    os.unlink(wav)
    x = x.astype(float)
    if x.ndim > 1:
        x = x.mean(1)
    x = x[:int(2.5 * fs)]
    X = np.fft.rfft(x)
    f = np.fft.rfftfreq(len(x), 1 / fs)
    p = np.sum(np.abs(X * aweight(np.maximum(f, 1))) ** 2) / len(x) ** 2
    return 10 * np.log10(p + 1e-30)


def rows(inst, tmp, pool, old=None, new=None, keys=KEYS, near=False, olds=None, fine=None):
    old = old if old is not None else {'PJ_UP_TREBLEMH': '1', 'PJ_UP_TREBLECOL': '0', 'PJ_HONKY_TREBLECOL': '0'}
    new = new if new is not None else {}
    FINE = fine or globals()['FINE']
    jobs = {}
    for k in keys:
        for v in VELS:
            jobs[('old', k, v)] = olds[(k, v)] if olds is not None else pool.submit(level, inst, k, v, old, tmp)
        for v in FINE:
            jobs[('new', k, v)] = pool.submit(level, inst, k, v, new, tmp)
    out = {}
    for k in keys:
        new = np.array([jobs[('new', k, v)].result() for v in FINE])
        new = np.maximum.accumulate(new)  # (monotone in the stroke)
        row = []
        for v in VELS:
            target = jobs[('old', k, v)].result()
            if near and new[0] < target < new[-1]:
                # (--mid: where the new levels are flat (the stroke's floor, a treble row's cap) any velocity on the flat
                # gives the level: the one nearest the played velocity, so a key the change hardly reaches keeps its row)
                fine = np.arange(FINE[0], 127.001, 0.05)
                lv = np.interp(fine, FINE, new)
                off = np.abs(lv - target)
                ok = off <= off.min() + 0.05
                row.append(float(fine[ok][np.argmin(np.abs(fine[ok] - v))]))
                continue
            if target >= new[-1]:
                row.append(127.0)
            elif target <= new[0]:
                row.append(FINE[0] * 10 ** ((target - new[0]) / 40))  # (under the grid: ~ v^2 in power)
            else:
                i = int(np.searchsorted(new, target))
                t = (target - new[i - 1]) / max(1e-9, new[i] - new[i - 1])
                row.append(FINE[i - 1] + t * (FINE[i] - FINE[i - 1]))
        # (the trim fades in as the hammers do: MIDI 66 1/12 of the way .. 77 fully: the rows are measured, so as they come)
        out[k] = row
        print(inst, k, ' '.join(f'{r:.1f}' for r in row), flush=True)
    return out


def table(name, t):
    lines = []
    for k in range(21, 109):
        r = t.get(k, VELS)
        lines.append('    {' + ', '.join(f'{v:.2f}' for v in r) + f'}},  // {k}')
    return f'constexpr float {name}[88][kPianoTrimN] = {{\n' + '\n'.join(lines) + '\n};\n'


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--out')
    ap.add_argument('--bright', action='store_true')
    ap.add_argument('--mid', action='store_true')
    ap.add_argument('--attack', action='store_true')
    ap.add_argument('--table', action='store_true')  # (the Steinway D's places against the flat 1/8: src/pianostriketable.h)
    ap.add_argument('--upright', action='store_true')  # (--mid: the upright's rows)
    ap.add_argument('--cp', action='store_true')
    ap.add_argument('--reach', action='store_true')
    ap.add_argument('--midadd', action='store_true')
    ap.add_argument('--only')
    ap.add_argument('-j', '--jobs', type=int, default=os.cpu_count())  # (renders at once)
    ap.add_argument('--step', type=int, default=6)  # (--attack: the strokes' grid; 3 for a steep table, the softer graded nap's)
    a = ap.parse_args()
    tmp = tempfile.mkdtemp()
    if a.midadd:
        out = a.out or os.path.join(ROOT, 'src', 'pianostriketrim_data.h')
        lo, hi = 41, 80
        add, soft, grid = '0.8e-3', [v for v in VELS if v < 48], list(range(4, 53, 4))
        new = {'PJ_PIANO_MIDADD': add, 'PJ_PIANO_MIDADDTRIM': '0'}
        fit = range(44, 81, 4)
        loud = [v for v in VELS if v >= 48]
        t0 = time.time()
        with ThreadPoolExecutor(a.jobs) as pool:
            want = [(k, v, m) for k in fit for v in loud for m in (0, 1)]
            want += [(k, v, 0) for k in range(lo, hi + 1) for v in soft] + [(k, v, 1) for k in range(lo, hi + 1) for v in grid]
            want = sorted(set(want))
            got, last = {}, t0
            futures = {pool.submit(level, 'grand-piano', k, v, new if m else {'PJ_PIANO_MIDADD': '0'}, tmp): (k, v, m) for k, v, m in want}
            for f in as_completed(futures):
                got[futures[f]] = f.result()
                if time.time() - last > 60:
                    last = time.time()
                    print(f'{len(got)} of {len(want)}, {last - t0:.0f} s, {(last - t0) * (len(want) / len(got) - 1):.0f} s left', flush=True)
        move = {40: np.zeros(len(loud)), 81: np.zeros(len(loud))}
        for k in fit:
            old = np.array([got[(k, v, 0)] for v in loud])
            d = np.array([got[(k, v, 1)] for v in loud]) - old
            slope = np.gradient(old, loud)  # (dB a velocity step, ~0.1 .. 0.6)
            move[k] = np.clip(-d * slope / (slope ** 2 + 0.05 ** 2), -6, 6)
            print(k, 'dB', ' '.join(f'{x:.2f}' for x in d), '| steps', ' '.join(f'{x:.1f}' for x in move[k]), flush=True)
        at = sorted(move)
        fine = np.arange(grid[0], grid[-1] + 0.001, 0.05)
        rowsOf = {}
        for k in range(lo, hi + 1):
            # (the level as it is, its dips kept: evened to rise only, a peak under the nap would take every stroke past it)
            lv = np.interp(fine, grid, [got[(k, v, 1)] for v in grid])
            row = []
            for v in soft:  # (regularized: 5 steps of the stroke weigh as much as 1 dB; the grand's level is flat, even
                #            falling, over 16 .. 32 on some keys, and the level alone would send the stroke anywhere there)
                cost = (lv - got[(k, v, 0)]) ** 2 + ((fine - v) / 5) ** 2
                row.append(float(fine[np.argmin(cost)]))
            row += [v + float(np.interp(k, at, [move[q][i] for q in at])) for i, v in enumerate(loud)]
            rowsOf[k] = np.maximum.accumulate(np.clip(row, 1, 127))
        src = open(out).read()
        head = 'constexpr float kPianoMidAddVel[kPianoMidAddHi - kPianoMidAddLo + 1][kPianoTrimN] = {\n'
        i = src.index(head) + len(head)
        j = src.index('};', i)
        open(out, 'w').write(src[:i] + ''.join('    {' + ', '.join(f'{v:.2f}' for v in rowsOf[k]) + f'}},  // {k}\n' for k in rowsOf) + src[j:])
        print('wrote', out)
        return
    if a.reach:
        out = a.out or os.path.join(ROOT, 'src', 'pianostriketrim_data.h')
        keys = range(47, 73)
        with ThreadPoolExecutor(a.jobs) as pool:
            # (against the grand without it, PJ_PIANO_MIDREACH 1: the default since 2026-12-11 is 0.5)
            olds = {(k, v): pool.submit(level, 'grand-piano', k, v, {'PJ_PIANO_MIDREACH': '1'}, tmp) for k in keys for v in VELS}
            t = {name: rows('grand-piano', tmp, pool, {}, {'PJ_PIANO_MIDREACH': r, 'PJ_PIANO_REACHTRIM': '0'}, keys, near=True,
                            olds=olds, fine=sorted(set(list(range(3, 128, 3)) + [127])))
                 for name, r in (('kPianoMidReachVel', '0.5'), ('kPianoMidReach2Vel', '0.25'))}
        # (the nap packs from a moderate blow, 0.9 m/s (~ velocity 35): the softer strokes are as they were, every key at 24
        # within 0.2; under it the treble's rows give a flat floor the fit would read as 3)
        for name in t:
            for k in keys:
                t[name][k] = [v if v <= 24 else r for v, r in zip(VELS, t[name][k])]
        src = open(out).read()
        for name in t:
            head = f'constexpr float {name}[kPianoMidReachHi - kPianoMidReachLo + 1][kPianoTrimN] = {{\n'
            i = src.index(head) + len(head)
            j = src.index('};', i)
            src = src[:i] + ''.join('    {' + ', '.join(f'{v:.2f}' for v in t[name][k]) + f'}},  // {k}\n' for k in keys) + src[j:]
        open(out, 'w').write(src)
        print('wrote', out)
        return
    if a.attack:
        out = a.out or os.path.join(ROOT, 'src', 'pianostriketrim_data.h')
        keys = range(46, 77)  # (A2 and F5 have no share: as they are)
        # (the strike places 1/5 .. 1/20 but the grand's own 1/8: the per-note chooser's candidates, PJ_PIANO_STRIKENOTE)
        changes = {f'kPianoStrikeVel{n}': {'PJ_PIANO_MIDSTRIKE': str(n)} for n in range(5, 33) if n != 8}
        changes.update({'kPianoNapGradeVel': {'PJ_PIANO_NAPGRADE': '8', 'PJ_PIANO_NAPCENTRE': '0.5'},
                   'kPianoNapGrade1Vel': {'PJ_PIANO_NAPGRADE': '8', 'PJ_PIANO_NAPCENTRE': '1'},
                   'kPianoMidMhVel': {'PJ_PIANO_MIDMH': '1.1', 'PJ_PIANO_MIDMHFELT': '0.2078'}, 'kPianoUnevenVel': {'PJ_PIANO_UNEVEN': '1'},
                   'kPianoMidCoreVel': {'PJ_PIANO_MIDCORE': '1', 'PJ_PIANO_MIDCORETOP': '1', 'PJ_PIANO_MIDCOREHIGH': '1'},
                   'kPianoMidCore2Vel': {'PJ_PIANO_MIDCORE': '2', 'PJ_PIANO_MIDCORETOP': '2', 'PJ_PIANO_MIDCOREHIGH': '2'}})
        if a.only:
            changes = {k: v for k, v in changes.items() if k in a.only.split(',')}
        # (the grand as it plays, rendered once for every table; a coarser grid of strokes, every --step'th: the rows' curves are smooth)
        fine = sorted(set(list(range(4 if a.step >= 4 else a.step, 128, a.step)) + [127]))
        with ThreadPoolExecutor(a.jobs) as pool:
            # (each against the middle hammers as they were, PJ_PIANO_MIDMH 1: the rows compose in the grand, the heavier
            # hammers' row on top of the others; the heavier hammers' own row with them, as they play by default)
            # (and without the firm core, PJ_PIANO_MIDCORE 0, the default since 2026-12-08: its rows are fitted against none)
            light = {'PJ_PIANO_MIDMH': '1', 'PJ_PIANO_A3C5FELT': '1', 'PJ_PIANO_MIDCORE': '0'}
            olds = {(k, v): pool.submit(level, 'grand-piano', k, v, light, tmp) for k in keys for v in VELS}
            # (the firm core's rows reach C8: its curve runs up the treble, PJ_PIANO_MIDCOREHIGH)
            core = [n for n in changes if n.startswith('kPianoMidCore')]
            if core:
                olds.update({(k, v): pool.submit(level, 'grand-piano', k, v, light, tmp) for k in range(77, 109) for v in VELS})
            t = {name: rows('grand-piano', tmp, pool, light, dict(light, **env, PJ_PIANO_ATTACKTRIM='0'),
                            range(46, 109) if name in core else keys, near=True, olds=olds, fine=fine)
                 for name, env in changes.items()}
        src = open(out).read()
        for name in changes:
            lo, hi = ('kPianoMidCoreLo', 'kPianoMidCoreHi') if name.startswith('kPianoMidCore') else ('kPianoStrikeLo', 'kPianoStrikeHi')
            head = f'constexpr float {name}[{hi} - {lo} + 1][kPianoTrimN] = {{\n'
            i = src.index(head) + len(head)
            j = src.index('};', i)
            span = range(45, 109) if name.startswith('kPianoMidCore') else range(45, 78)
            body = ''.join('    {' + ', '.join(f'{v:.2f}' for v in t[name].get(k, VELS)) + f'}},  // {k}\n' for k in span)
            src = src[:i] + body + src[j:]
        open(out, 'w').write(src)
        print('wrote', out)
        return
    if a.table:
        # (the Steinway D's strike places key by key against the flat 1/8, every key, as the grand plays otherwise)
        out = a.out or os.path.join(ROOT, 'src', 'pianostriketable.h')
        keys = range(21, 109)
        with ThreadPoolExecutor(a.jobs) as pool:
            t = rows('grand-piano', tmp, pool, {'PJ_PIANO_STRIKETABLE': 'flat'}, {'PJ_PIANO_TABLETRIM': '0'}, keys, near=True,
                     fine=sorted(set(list(range(4, 128, a.step)) + [127])))
        src = open(out).read()
        head = 'constexpr float kPianoTableVel[88][kPianoTrimN] = {\n'
        i = src.index(head) + len(head)
        j = src.index('};', i)
        body = ''.join('    {' + ', '.join(f'{v:.2f}' for v in t[k]) + f'}},  // {k}\n' for k in keys)
        open(out, 'w').write(src[:i] + body + src[j:])
        print('wrote', out)
        return
    if a.mid:
        up = a.upright
        out = a.out or os.path.join(ROOT, 'src', 'uprightmidtrim_data.h' if up else 'pianomidtrim_data.h')
        keys = range(47, 77)
        with ThreadPoolExecutor(a.jobs) as pool:
            if up:
                t = {s: rows('upright-piano', tmp, pool, {'PJ_UP_MIDHARD': '0', 'PJ_UP_TREBLETRIM': '1'},
                             {'PJ_UP_MIDHARD': str(s), 'PJ_UP_MIDTRIM': '0', 'PJ_UP_TREBLETRIM': '1'}, keys, near=True)
                     for s in (1, 2)}
            else:
                t = {s: rows('grand-piano', tmp, pool, {'PJ_PIANO_MIDHARD': '0'}, {'PJ_PIANO_MIDHARD': str(s), 'PJ_PIANO_MIDTRIM': '0'}, keys, near=True)
                     for s in (1, 2)}
        src = open(out).read()
        for s, name in (((1, 'kUprightMidVel1'), (2, 'kUprightMidVel2')) if up else ((1, 'kPianoMidVel1'), (2, 'kPianoMidVel2'))):
            head = f'constexpr float {name}[kPianoMidHi - kPianoMidLo + 1][kPianoTrimN] = {{\n'
            i = src.index(head) + len(head)
            j = src.index('};', i)
            body = ''.join('    {' + ', '.join(f'{v:.2f}' for v in t[s][k]) + f'}},  // {k}\n' for k in keys)
            src = src[:i] + body + src[j:]
        open(out, 'w').write(src)
        print('wrote', out)
        return
    if a.cp:
        with ThreadPoolExecutor(a.jobs) as pool:
            t = rows('electric-grand', tmp, pool, {'PJ_CP_RELAXMIX': '0', 'PJ_CP_GLIDE': '0', 'PJ_CP_GRANDTRIM': '0'},
                     {'PJ_CP_GRANDTRIM': '0'}, range(21, 109))
            # (a row rises with the velocity: where the old levels at a top key's soft blows are not in order, the
            # stroke kept from falling)
            t = {k: list(np.maximum.accumulate(r)) for k, r in t.items()}
        out = a.out or os.path.join(ROOT, 'src', 'cptrim_data.h')
        src = open(out).read()
        head = 'constexpr float kCpGrandVel[88][kPianoTrimN] = {\n'
        i = src.index(head)
        j = src.index('};\n', i) + 3
        open(out, 'w').write(src[:i] + table('kCpGrandVel', t) + src[j:])
        print('wrote', out)
        return
    if a.bright:
        with ThreadPoolExecutor(a.jobs) as pool:
            t = rows('bright-piano', tmp, pool, {'PJ_BRIGHT_GRANDWORK': '0'}, {'PJ_BRIGHT_GRANDWORK': '1', 'PJ_BRIGHT_GRANDTRIM': '0'}, range(21, 109))
        out = a.out or os.path.join(ROOT, 'src', 'brighttrim_data.h')
        with open(out, 'w') as o:
            o.write('''// Generated by tools/pianotrim.py --bright: the bright piano's velocity rows by key (A0 .. C8) under the grand's
// felt and treble hammers (PJ_BRIGHT_GRANDWORK=1: the hereditary felt, PJ_PIANO_TREBLEMH, PJ_PIANO_TREBLECOL): at each
// of the table's velocities, the velocity (fractional) whose stroke gives the key the A-weighted level (dry, 0-2.5 s) it
// had without them. Used with PJ_BRIGHT_GRANDWORK and PJ_BRIGHT_GRANDTRIM (pianotrim_data.h: kPianoTrimVels,
// pianoTrimVelocity).
#pragma once
#include "pianotrim_data.h"
namespace pajupilli {
''')
            o.write(table('kBrightTrebleVel', t))
            o.write('}  // namespace pajupilli\n')
        print('wrote', out)
        return
    a.out = a.out or os.path.join(ROOT, 'src', 'uprighttrim_data.h')
    with ThreadPoolExecutor(a.jobs) as pool:
        tabs = {inst: rows(inst, tmp, pool) for inst in ('upright-piano', 'honky-tonk')}

    with open(a.out, 'w') as o:
        o.write('''// Generated by tools/pianotrim.py: the upright's and the honky-tonk's velocity rows by key (A0 .. C8) under
// the grand's later work (src/pianoinst.cc uprightGrandWork: the treble hammers PJ_UP_TREBLEMH, the felt
// PJ_UP_TREBLECOL / PJ_HONKY_TREBLECOL, the top speed PJ_UP_TOPSPEED): at each of the table's velocities, the
// velocity (fractional) whose stroke gives the treble key the A-weighted level (dry, 0-2.5 s) it had with the
// treble hammers as they were. Used with PJ_UP_TREBLETRIM (pianotrim_data.h: kPianoTrimVels, pianoTrimVelocity).
#pragma once
#include "pianotrim_data.h"
namespace pajupilli {
''')
        o.write(table('kUprightTrebleVel', tabs['upright-piano']))
        o.write(table('kHonkyTrebleVel', tabs['honky-tonk']))
        o.write('}  // namespace pajupilli\n')
    print('wrote', a.out)


if __name__ == '__main__':
    main()
