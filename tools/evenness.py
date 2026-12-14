#!/usr/bin/env python3
"""The resonance evenness metric (VocalResonance.md, "The metric").

Reads the output of `PJ_SINGER_FORMANT_CHECK=1 ./pajupilli -singer-formants` (every key of a voice held on each
vowel at one breath: its level, ring and pitch miss) and scores each vowel row and the whole:
  bloom   the ring's worst rise over its trend (a median of 5 keys, then a mean of 3), dB    target <= 3
  ringsd  the ring's spread round its trend, dB                                              target <= 2
  levsd   the level's spread round its trend, dB                                             target <= 1.5
  step    the level's worst step between neighbouring keys, dB                               target <= 3
  pitch   the worst miss, cents                                                              target <= 10
The score (lower is better) is the mean over the rows of
  max(0, bloom - 3) + max(0, ringsd - 2) + max(0, levsd - 1.5) + max(0, step - 3) + max(0, pitch - 10) / 5,
0 when every row meets its targets.

usage: tools/evenness.py CHECK.log [...]   (several logs: one table each)
"""
import re
import statistics
import sys

T_BLOOM, T_RINGSD, T_LEVSD, T_STEP, T_PITCH = 3.0, 2.0, 1.5, 3.0, 10.0


def trend(v):
    n = len(v)
    med = [statistics.median(v[max(0, k - 2):k + 3]) for k in range(n)]
    return [statistics.mean(med[max(0, k - 1):k + 2]) for k in range(n)]


def rows(path):
    cur = None
    for line in open(path, errors='replace'):
        m = re.match(r'^(\S+) (\S+) \((\d+)\), keys (\d+) \.\. (\d+)', line)
        if m:
            cur = {'name': m.group(1) + ' ' + m.group(2)}
            continue
        if cur is None:
            continue
        m = re.match(r'^\s+(key|level|ring|cents):\s+(.*)$', line)
        if m:
            cur[m.group(1)] = [float(x) for x in m.group(2).split()]
            if m.group(1) == 'cents':
                yield cur
                cur = None


def score(r):
    lev, ring = r['level'], r['ring']
    ok = [i for i in range(len(lev)) if lev[i] > -150]
    lev, ring = [lev[i] for i in ok], [ring[i] for i in ok]
    keys = [int(r['key'][i]) for i in ok]
    tr, tl = trend(ring), trend(lev)
    dr = [a - b for a, b in zip(ring, tr)]
    dl = [a - b for a, b in zip(lev, tl)]
    bloom = max(dr)
    at = keys[dr.index(bloom)]
    ringsd = statistics.pstdev(dr)
    levsd = statistics.pstdev(dl)
    step = max(abs(a - b) for a, b in zip(lev, lev[1:]))
    pitch = max(abs(c) for c in r['cents'] if abs(c) < 999)
    s = max(0, bloom - T_BLOOM) + max(0, ringsd - T_RINGSD) + max(0, levsd - T_LEVSD) + max(0, step - T_STEP) + max(0, pitch - T_PITCH) / 5
    return dict(bloom=bloom, at=at, ringsd=ringsd, levsd=levsd, step=step, pitch=pitch, score=s)


def name(k):
    n = ['C', 'C#', 'D', 'Eb', 'E', 'F', 'F#', 'G', 'G#', 'A', 'Bb', 'B'][k % 12]
    return '%s%d' % (n, k // 12 - 1)


for path in sys.argv[1:]:
    print(path)
    print('  %-16s %6s %5s %6s %6s %5s %6s %6s' % ('row', 'bloom', 'at', 'ringsd', 'levsd', 'step', 'pitch', 'score'))
    all_ = []
    for r in rows(path):
        s = score(r)
        all_.append(s)
        print('  %-16s %6.1f %5s %6.1f %6.1f %5.1f %6.0f %6.2f' % (r['name'], s['bloom'], name(s['at']), s['ringsd'], s['levsd'], s['step'], s['pitch'], s['score']))
    if all_:
        print('  rows meeting every target: %d of %d; score %.2f (0: all met)' % (sum(s['score'] == 0 for s in all_), len(all_), statistics.mean(s['score'] for s in all_)))
    # (the check's own word on the table: rows whose sung notes have moved off the practised table; a score
    # taken over a stale table says little about the plan)
    stale = [l.split(':')[0].strip() for l in open(path, errors='replace') if 'STALE' in l]
    if stale:
        print('  the table is STALE on %d rows (%s): practise it again on this build before judging the plan' % (len(stale), ', '.join(stale[:6]) + (' ...' if len(stale) > 6 else '')))
