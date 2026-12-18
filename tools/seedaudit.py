#!/usr/bin/env python3
"""Seed audit: find random streams that share a seed.

Renders a battery with ./pajupilli-seedaudit (make seedaudit: every Rng drawn from is known by its
seed and the source line that seeded it while it lives; src/seedaudit.cc) and lists the pairs of
lines whose streams were alive at once on one seed: two purposes on one stream (two lines), or two
voices, players or notes on one stream (one line twice). A stream made again after the last one
was gone (a key's fixed wear drawn anew at each strike, a calibration's trials) is no collision.

  tools/seedaudit.py [-j N] [--programs] [FILE.mid ...]

--programs plays every General MIDI program's instrument (three keys, then a four-note chord), dry.
A file is played whole with -play (-o to a scratch wav). Each render's records are kept apart:
a seed shared by two separate renders is no collision.

Before any render it reads src/streams.h and stops if an entry's number is used twice or the numbers do not
rise down the file.
"""
import argparse
import collections
import concurrent.futures
import os
import re
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(ROOT, 'pajupilli-seedaudit')


def render(label, args, d):
    """One render's collisions: [(seed, line, line, times)]."""
    out = os.path.join(d, f'{abs(hash(label))}.txt')
    env = dict(os.environ, PJ_SEED_AUDIT_OUT=out)
    wav = os.path.join(d, f'{abs(hash(label))}.wav')
    r = subprocess.run([BIN] + args + ['-o', wav], cwd=ROOT, env=env, capture_output=True, text=True, errors='replace')
    rows = []
    if os.path.exists(out):
        with open(out) as f:
            for line in f:
                seed, a, b, n = line.rstrip('\n').split('\t')
                rows.append((int(seed), a, b, int(n)))
        os.remove(out)
    if os.path.exists(wav): os.remove(wav)
    return label, r.returncode, rows


def programs():
    txt = subprocess.run([BIN, '-inst', 'nosuch'], cwd=ROOT, capture_output=True, text=True)
    gm = (txt.stdout + txt.stderr).split('General MIDI programs')[-1]
    progs = {}
    for n, name in re.findall(r'(?:^|[ ,])(\d{1,3}) ([a-z0-9][a-z0-9+\-]*)', gm):
        if 1 <= int(n) <= 128: progs.setdefault(int(n), name)
    jobs = []
    for n, name in sorted(progs.items()):
        lo, hi = 40, 84
        q = subprocess.run([BIN, '-inst', name, '-note', '0'], cwd=ROOT, capture_output=True, text=True)
        m = re.search(r'MIDI (\d+)\.\.(\d+)', q.stdout + q.stderr)
        if m: lo, hi = int(m.group(1)), int(m.group(2))
        k = [lo + 2, (lo + hi) // 2, hi - 2]
        c = [min(max(x, lo), hi) for x in (k[1] - 5, k[1], k[1] + 4, k[1] + 7)]
        seq = (f'on {k[0]} 90 wait 0.4 off {k[0]} on {k[1]} 50 wait 0.4 off {k[1]} on {k[2]} 120 wait 0.4 off {k[2]} '
               + ' '.join(f'on {x} 80' for x in dict.fromkeys(c)) + ' wait 0.8 '
               + ' '.join(f'off {x}' for x in dict.fromkeys(c)) + ' wait 0.4')
        jobs.append((f'program {n} {name}', ['-inst', name, '-room', 'dry', '-seq', seq]))
    return jobs


def streams_order():
    """src/streams.h's own rule, checked: every entry numbered, no number twice, the numbers rising down
    the file (a new entry is added at the end). Returns the faults as lines of text."""
    faults, seen, last = [], {}, None
    for n, line in enumerate(open(os.path.join(ROOT, 'src', 'streams.h')), 1):
        m = re.match(r'\s*(k\w+)\s*=\s*(\d+)\s*,', line)
        if not m: continue
        name, num = m.group(1), int(m.group(2))
        if num in seen: faults.append(f'src/streams.h:{n}: {name} = {num}, the number of {seen[num]}')
        elif not 0 < num < 32768: faults.append(f'src/streams.h:{n}: {name} = {num}: outside 1 .. 32767, the 15 bits a seed carries (src/rng.h streamSeed)')
        elif last is not None and num < last[1]: faults.append(f'src/streams.h:{n}: {name} = {num} after {last[0]} = {last[1]}: not at the end')
        seen.setdefault(num, name)
        last = (name, num)
    return faults


def main():
    faults = streams_order()
    for f in faults: print(f)
    if faults: sys.exit(1)
    ap = argparse.ArgumentParser()
    ap.add_argument('-j', type=int, default=8)
    ap.add_argument('--programs', action='store_true')
    ap.add_argument('--tmp', default=os.environ.get('TMPDIR'), help='where the renders go')
    ap.add_argument('files', nargs='*')
    a = ap.parse_args()
    jobs = programs() if a.programs else []
    jobs += [(f'play {os.path.basename(f)}', ['-play', f]) for f in a.files]
    collide = collections.defaultdict(lambda: [set(), 0, set()])  # (line, line) -> [renders, times, seeds]
    failed = []
    with tempfile.TemporaryDirectory(dir=a.tmp) as d, concurrent.futures.ThreadPoolExecutor(a.j) as ex:
        for label, rc, rows in ex.map(lambda j: render(j[0], j[1], d), jobs):
            if rc: failed.append(f'{label}: exit {rc}')
            for seed, x, y, n in rows:
                c = collide[(x, y)]
                c[0].add(label); c[1] += n; c[2].add(seed)
            print(f'{label}: {len(rows)} colliding seeds', file=sys.stderr, flush=True)
            for seed, x, y, n in rows: print(f'  {x}  +  {y}  ({n} times, seed {seed})', file=sys.stderr, flush=True)
    print(f'## Streams alive at once on one seed ({len(collide)} pairs of lines)')
    for (x, y), (labels, n, seeds) in sorted(collide.items()):
        what = f'{x}  +  {y}' if x != y else f'{x}  (twice)'
        eg = sorted(seeds)[0]
        print(f'  {what}   [{n} times, {len(seeds)} seeds e.g. {eg} = {eg >> 32}<<32 | {eg & 0xffffffff}; '
              f'{len(labels)} renders, e.g. {sorted(labels)[0]}]')
    if failed:
        print('\n## Renders that failed')
        for f in failed: print('  ' + f)


if __name__ == '__main__':
    main()
