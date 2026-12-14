#!/usr/bin/env python3
"""Cleans a practised dynamics table (src/singerdyn_data.h, ./pajupilli -singer-dynamics) of keys the voice did not sing.

  tools/singerdynfix.py src/singerdyn_data.h

In the practice a held note begun from silence does not always set the folds going (a soprano's C#5 and D5 in the
mix, a countertenor's E3 to F#3), and one outlying pitch at the usual breath shifts a whole row's pitch column, which
is written against it. Left in, a dead row puts the voice's soft limit on that key at the top of the ladder.

- Each row's pitches are taken against the median of its sounding steps from the usual breath up, not against the one
  step at the usual breath.
- A row with no sound (under -60 dB) at the usual breath or the step over it, or with fewer than four sounding steps,
  was not measured: its columns are drawn between the nearest measured keys of the voice (the nearest one's at the
  range's ends). Its thin share (mix) stays its own.
Prints what it changed. Run it after a practice, before building.
"""
import re
import statistics
import sys

ROW = re.compile(r'(\s*\{"(\w+)", (\d+), )(.*)(\},\s*)$')
REF = 7


def parse(body):
    return [[float(x.replace('f', '')) for x in g.split(',')] if ',' in g or re.match(r'\s*-?[\d.]+f?\s*$', g) else g
            for g in re.findall(r'\{([^{}]*)\}', body)]


def main():
    path = sys.argv[1]
    lines = open(path).read().split('\n')
    rows = {}
    for i, l in enumerate(lines):
        m = ROW.match(l)
        if not m or not m.group(2):
            continue
        arrays = parse(m.group(4))
        tail = re.search(r'\}, (1\.0f), ([\d.]+)f, \{', m.group(4))
        if len(arrays) < 6 or not tail:
            continue  # (a row practised before the mix: left as it is)
        rows.setdefault(m.group(2), []).append({'i': i, 'key': int(m.group(3)), 'a': arrays, 'mix': tail.group(2), 'head': m.group(1), 'end': m.group(5)})
    for voice, rs in rows.items():
        dead = []
        for r in rs:
            press, db, bright, cents = r['a'][0], r['a'][1], r['a'][2], r['a'][3]
            sounding = [k for k in range(REF, len(db)) if db[k] > -60]
            if db[REF] <= -60 or db[REF + 1] <= -60 or len(sounding) < 4:
                dead.append(r['key'])
                r['dead'] = True
                continue
            med = statistics.median(cents[k] for k in sounding)
            if abs(med) > 0.05:
                r['a'][3] = [round(c - med, 1) for c in cents]
                print(f'{voice} key {r["key"]}: pitches taken {med:+.1f} c from the step at the usual breath')
        live = [r for r in rs if not r.get('dead')]
        for r in rs:
            if not r.get('dead'):
                continue
            lo = max((q for q in live if q['key'] < r['key']), key=lambda q: q['key'], default=None)
            hi = min((q for q in live if q['key'] > r['key']), key=lambda q: q['key'], default=None)
            lo, hi = lo or hi, hi or lo
            x = 0 if hi['key'] == lo['key'] else (r['key'] - lo['key']) / (hi['key'] - lo['key'])
            for n in range(1, len(r['a'])):
                r['a'][n] = [a + x * (b - a) for a, b in zip(lo['a'][n], hi['a'][n])]
        if dead:
            print(f'{voice}: keys not sung in the practice, drawn between their neighbours: {dead}')
        for r in rs:
            a = r['a']
            fmt = lambda v, d: ', '.join(f'{x:.{d}f}f' for x in v)
            body = '{' + fmt(a[0], 3) + '}, {' + fmt(a[1], 2) + '}, {' + fmt(a[2], 2) + '}, {' + fmt(a[3], 1) + '}, {' + fmt(a[4], 1) + '}, {' + fmt(a[5], 1) + '}, 1.0f, ' + r['mix'] + 'f, {' + fmt(a[6], 2) + '}'
            lines[r['i']] = r['head'] + body + r['end']
    open(path, 'w').write('\n'.join(lines))


if __name__ == '__main__':
    main()
