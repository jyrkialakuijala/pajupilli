#!/usr/bin/env python3
"""The guitars' tuning and capo choice (src/gtrtune.h) over a collection: what each rule chooses, part by part, and how often
the spectral and the heuristic rules disagree. Only the choice is run (PJ_GTR_CHOOSEONLY=1: nothing rendered).
Usage: python3 -I tools/gtrtune_survey.py [-n N] [--seed S] DIR_OR_FILES..."""
import argparse, collections, os, random, re, struct, subprocess, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def guitar_programs(path):
    """True if the file has a note on a guitar program (GM 24-31) on a melodic channel."""
    try:
        d = open(path, 'rb').read()
    except OSError:
        return False
    if d[:4] != b'MThd':
        return False
    ntr = struct.unpack('>H', d[10:12])[0]
    p, prg, hit = 14, [0] * 16, False
    for _ in range(ntr):
        if d[p:p + 4] != b'MTrk':
            break
        ln = struct.unpack('>I', d[p + 4:p + 8])[0]
        q, end, rs = p + 8, p + 8 + ln, 0
        try:
            while q < end:
                while d[q] & 0x80:
                    q += 1
                q += 1
                b = d[q]
                if b == 0xff:
                    q += 2
                    l = 0
                    while True:
                        c = d[q]; q += 1; l = (l << 7) | (c & 0x7f)
                        if c < 0x80: break
                    q += l
                    continue
                if b in (0xf0, 0xf7):
                    q += 1
                    l = 0
                    while True:
                        c = d[q]; q += 1; l = (l << 7) | (c & 0x7f)
                        if c < 0x80: break
                    q += l
                    continue
                if b & 0x80:
                    rs = b; q += 1
                kind, ch = rs & 0xf0, rs & 15
                n = 1 if kind in (0xc0, 0xd0) else 2
                a = d[q]; bb = d[q + 1] if n == 2 else 0
                q += n
                if kind == 0xc0: prg[ch] = a
                if kind == 0x90 and bb > 0 and ch != 9 and 24 <= prg[ch] <= 31 and prg[ch] != 31 + 1:
                    hit = True
        except IndexError:
            pass
        p = end
    return hit

def main():
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument('paths', nargs='+')
    ap.add_argument('-n', type=int, default=60)
    ap.add_argument('--seed', type=int, default=1)
    a = ap.parse_args()
    files = []
    for x in a.paths:
        if os.path.isdir(x):
            files += [os.path.join(x, f) for f in sorted(os.listdir(x)) if f.lower().endswith('.mid')]
        else:
            files.append(x)
    random.Random(a.seed).shuffle(files)
    picked = []
    for f in files:
        if len(picked) >= a.n:
            break
        if guitar_programs(f):
            picked.append(f)
    rows = []
    for f in picked:
        env = dict(os.environ, PJ_GTR_CHOOSEONLY='1')
        try:
            r = subprocess.run([os.path.join(ROOT, 'pajupilli'), '-play', f, '-o', '/dev/null'], capture_output=True, text=True, errors='replace', env=env, timeout=120)
        except subprocess.TimeoutExpired:
            continue
        for m in re.finditer(r'guitar +(\d+): (\S+) tuned: .*?\[\S+: (.*?) \| spectral: (.*?) \| heuristic: (.*?)\]', r.stderr):
            rows.append((os.path.basename(f),) + m.groups())
    for r in rows:
        print('%-46s ch %2s %-18s both: %-34s spectral: %-22s heuristic: %s' % (r[0][:46], r[1], r[2], r[3][:34], r[4], r[5]))
    n = len(rows)
    dis = sum(1 for r in rows if r[4] != r[5])
    nonstd = {k: sum(1 for r in rows if r[i] != 'standard') for k, i in (('spectral', 4), ('heuristic', 5))}
    print(f'\n{n} guitar parts in {len(picked)} files: the rules disagree on {dis} ({100 * dis / max(1, n):.0f} %); '
          f'not standard: spectral {nonstd["spectral"]}, heuristic {nonstd["heuristic"]}')

if __name__ == '__main__':
    sys.exit(main())
