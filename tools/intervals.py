#!/usr/bin/env python3
"""The practice round for intervals: every instrument plays every interval, and hears how its new note
arrives, in pitch and in level, against the same note begun alone (research/intervals.md).

The owner (2026-12-10): "make all instruments to do a practice round for intonation and volume for all
intervals". A note reached from another can arrive flat or sharp and come home slowly (the singer's sag,
src/puhuja/CHANGES.md 2026-12-09), or louder or softer than the same note played alone. The singer
practises its own (-singer-practice); this is the same round for the General MIDI programs, as -play
plays them (-director off: the instrument and its player, not the music's shaping), in a dry room.

Each program: from keys a few semitones apart over its range, every interval 1..12 up and down, slurred
(the note before held 30 ms into the new one) and detached (the note before let go 100 ms before it),
velocity 80; and each key alone, after silence. For the new note, against the same key alone, at the same
time after its start:
  - pitch (cents, McLeod's tracker, tools/slurs.py track): its median 30-150 ms (early), 150-400 ms
    (arriving), 450-750 ms (settled), the worst 50 ms between 30 and 400 ms (the sag), and the time it
    takes to come within 10 c of where the note alone is then and stay (recovery);
  - level (dB, K-weighted): 50-450 ms (its first sound) and 450-750 ms (settled).

    tools/intervals.py survey [--programs 0-127] [--jobs 16] [--bin ./pajupilli]   # writes research/intervals/<p>.json
    tools/intervals.py report                                                     # research/intervals.md from those
    tools/intervals.py emit                                                       # src/intervaltrim_data.h: the level by interval
"""
import argparse, json, math, os, re, shutil, struct, subprocess, sys, time, traceback
from concurrent.futures import ProcessPoolExecutor, as_completed

import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
sys.path.insert(0, os.path.join(ROOT, 'tools'))
for v in ('OPENBLAS_NUM_THREADS', 'OMP_NUM_THREADS', 'MKL_NUM_THREADS'): os.environ.setdefault(v, '1')
_argv = list(sys.argv); sys.argv = sys.argv[:1]
import synthcompare as sc  # noqa: E402
import slurs  # noqa: E402  (its pitch tracker)
sys.argv = _argv
from scipy.signal import medfilt  # noqa: E402

FS = 48000
DATA = os.path.join(ROOT, 'research', 'intervals')
# (a second round in another order of the cells, PJ_INTERVALS_SEED: its own folder; a level asked by an interval
# must be heard in both)
SEED = int(os.environ.get('PJ_INTERVALS_SEED', 20261210))
SEED_DATA = DATA if SEED == 20261210 else os.path.join(DATA, 'seed%d' % SEED)
REPORT = os.path.join(ROOT, 'research', 'intervals.md')
WORK = os.environ.get('PJ_INTERVALS_WORK') or os.path.join(ROOT, 'research', 'gm_compare', 'work', 'intervals')

VEL = 80
PRE, HOLD, GAP = 0.6, 0.8, 0.7      # s: the note before, the new note, silence after
SLOT = PRE + HOLD + GAP
LEGATO_OVER, DETACH_GAP = 0.03, 0.10
IVS = list(range(1, 13))
ALONE_SLOT = HOLD + GAP + 0.3


def freq(m):
    return 440.0 * 2 ** ((m - 69) / 12)


def from_keys(p):
    lo, hi = sc.gm_range(p)
    step = 3 if hi - lo <= 40 else 4
    return list(range(lo, hi + 1, step)), lo, hi


def layout(p):
    """The cells: ('alone', None, b, t_b) and (art, a, b, t_b) with the new note b at t_b."""
    keys, lo, hi = from_keys(p)
    kinds = [('alone', None, b) for b in range(lo, hi + 1)]
    for art in ('legato', 'detached'):
        for a in keys:
            for iv in IVS:
                for s in (1, -1):
                    b = a + s * iv
                    if lo <= b <= hi:
                        kinds.append((art, a, b))
    # (in an order drawn once, the same every run: a drift over the file, the player warming or a level rider,
    # falls on every kind of cell alike, not on the notes alone, which would all come first)
    np.random.default_rng(SEED + p).shuffle(kinds)
    cells, t = [], 0.5
    for art, a, b in kinds:
        if a is None:
            cells.append((art, a, b, t)); t += ALONE_SLOT
        else:
            cells.append((art, a, b, t + PRE)); t += SLOT
    return cells, t + 1.0


def write_mid(path, p, cells, end):
    tpq = 480
    tick = lambda s: int(round(s * 2 * tpq))  # (120 bpm: a beat 0.5 s)
    ev = [(0, bytes([0xC0, p]))]
    for art, a, b, tb in cells:
        if a is not None:
            ta = tb - PRE
            aoff = tb + LEGATO_OVER if art == 'legato' else tb - DETACH_GAP
            ev.append((tick(ta), bytes([0x90, a, VEL]))); ev.append((tick(aoff), bytes([0x80, a, 0])))
        ev.append((tick(tb), bytes([0x90, b, VEL]))); ev.append((tick(tb + HOLD), bytes([0x80, b, 0])))
    ev.sort(key=lambda e: (e[0], e[1][0] & 0xF0 == 0x90))
    body = bytearray(); last = 0
    for t, e in ev:
        body += sc._enc_vlq(t - last) + e; last = t
    body += sc._enc_vlq(tick(end) - last) + b'\xff\x2f\x00'
    open(path, 'wb').write(b'MThd' + struct.pack('>IHHH', 6, 0, 1, tpq) + b'MTrk' + struct.pack('>I', len(body)) + bytes(body))


def kenv(x):
    """K-weighted power per 10 ms frame (dB), mono."""
    k = sc.kweight(x)
    pw = (k ** 2).sum(axis=1)
    n = len(pw) // 480
    return sc.db(pw[:n * 480].reshape(n, 480).mean(axis=1))


def lev(env, tb, t0, t1):
    i0, i1 = int((tb + t0) * 100), int((tb + t1) * 100)
    seg = env[i0:i1]
    if len(seg) == 0: return None
    return float(10 * np.log10(np.mean(10 ** (seg / 10)) + 1e-14))


def pitch_curve(m, tb, b):
    """Cents re equal temperament of key b, per 2 ms frame from tb - 0.05 to tb + HOLD (nan: no clear pitch)."""
    fb = freq(b)
    i0, i1 = max(0, int((tb - 0.05) * FS)), min(len(m), int((tb + HOLD) * FS))
    seg = m[i0:i1]
    if len(seg) < FS // 10: return None, None, 0.0
    t, f, cl, lv = slurs.track(seg, FS, fb / 2 ** (14 / 12), min(fb * 2 ** (14 / 12) * 2.5, 0.45 * FS))
    t = t + i0 / FS - tb
    c = 1200 * np.log2(np.maximum(f, 1e-9) / fb)
    c = np.where((cl > 0.75) & (f > 0) & (lv > lv.max() - 35), c, np.nan)
    # (an octave slip of the tracker, not of the note: folded back; how much of the note was an octave off is kept,
    # for a key outside the compass, which -play folds by octaves)
    octv = (np.abs(np.abs(c) - 1200) < 150) & np.isfinite(c)
    c = np.where(np.abs(c - 1200) < 150, c - 1200, c)
    c = np.where(np.abs(c + 1200) < 150, c + 1200, c)
    c = np.where(np.abs(c) > 700, np.nan, c)
    late = t > 0.3
    oct_share = float(octv[late].sum()) / max(1, int((np.isfinite(c) & late).sum()))
    return t, c, oct_share


def med(t, c, t0, t1):
    w = (t >= t0) & (t < t1) & np.isfinite(c)
    win = (t >= t0) & (t < t1)
    if win.sum() == 0 or w.sum() < 0.5 * win.sum(): return None
    return float(np.median(c[w]))


def analyse(x, log, cells):
    m = x.mean(axis=1)
    env = kenv(x)
    alone, out = {}, []
    for art, a, b, tb in cells:
        t, c, octs = pitch_curve(m, tb, b)
        r = dict(art=art, a=a, b=b, oct=octs)
        r['l1'] = lev(env, tb, 0.05, 0.45); r['l2'] = lev(env, tb, 0.45, 0.75)
        if t is not None:
            r['p_early'] = med(t, c, 0.03, 0.15); r['p_arr'] = med(t, c, 0.15, 0.4); r['p_set'] = med(t, c, 0.45, 0.75)
            r['_t'], r['_c'] = t, c
        if art == 'alone': alone[b] = r
        else: out.append(r)
    # (the compass: the keys that sound alone, steadily, at the octave most of the program's keys sound at: a key
    # outside it folds by octaves and stands apart from its neighbours; a timbre whose octave reads ambiguously, the
    # drawbar organ's 16' and 4', is the same over every key)
    most = float(np.median([r['oct'] for r in alone.values()])) >= 0.5 if alone else False
    inside = {b for b, r in alone.items() if (r['oct'] >= 0.5) == most and r.get('p_set') is not None and abs(r['p_set']) < 60
              and r.get('l2') is not None}
    res = []
    for r in out:
        al = alone.get(r['b'])
        if al is None: continue
        d = dict(art=r['art'], a=r['a'], b=r['b'], iv=r['b'] - r['a'], inside=r['a'] in inside and r['b'] in inside)
        for k in ('l1', 'l2'):
            if r.get(k) is not None and al.get(k) is not None: d['d' + k] = round(r[k] - al[k], 2)
        for k in ('p_early', 'p_arr', 'p_set'):
            if r.get(k) is not None and al.get(k) is not None: d['d' + k] = round(r[k] - al[k], 1)
        if '_t' in r and '_t' in al:
            # (against the note alone at the same time after its start: its own attack's shape is not the interval's)
            t = r['_t']
            ok_a = np.isfinite(al['_c'])
            ca = np.interp(t, al['_t'][ok_a], al['_c'][ok_a]) if ok_a.sum() > 10 else np.full_like(t, np.nan)
            dev = r['_c'] - ca
            ok = np.isfinite(dev)
            # (the two vibratos, the note's and the note alone's, in their own phases: a mean over 100 ms for the
            # sag, over 200 ms, about a vibrato's period, for the recovery; each over the frames with a pitch)
            def smooth(n):
                k = np.ones(n)
                num = np.convolve(np.where(ok, dev, 0.0), k, 'same'); den = np.convolve(ok.astype(float), k, 'same')
                return np.where(den >= 0.5 * n, num / np.maximum(den, 1), np.nan)
            s1, s2 = smooth(50), smooth(100)
            # (the slur's own passage out of the note before, a few tens of ms, is the glide; the arrival after it)
            near = np.nonzero((np.abs(s1) < 50) & (t >= 0.0))[0]
            d['glide_ms'] = round(1e3 * float(t[near[0]]), 0) if len(near) else None
            g0 = max(0.06, (t[near[0]] + 0.03) if len(near) else 0.06)
            w = (t >= g0) & (t < 0.4) & np.isfinite(s1)
            if w.sum() > 20:
                d['sag'] = round(float(s1[w].min()), 1); d['peak'] = round(float(s1[w].max()), 1)
                d['dev_mean'] = round(float(np.mean(dev[(t >= g0) & (t < 0.4) & ok])), 1)
                far = np.nonzero((np.abs(s2) > 10) & (t >= 0.0) & (t < 0.7))[0]
                d['rec_ms'] = round(1e3 * float(t[far[-1]] if len(far) else 0.0), 0)
        res.append(d)
    # (the level against the mean of every interval into the same key, same articulation: what the interval
    # itself does, the note within a phrase against a note out of silence aside)
    for art in ('legato', 'detached'):
        for b in {d['b'] for d in res if d['art'] == art and d['inside']}:
            D = [d for d in res if d['art'] == art and d['b'] == b and d['inside']]
            for k in ('dl1', 'dl2'):
                v = [d[k] for d in D if k in d]
                if len(v) >= 3:
                    mu = float(np.mean(v))
                    for d in D:
                        if k in d: d['r' + k[1:]] = round(d[k] - mu, 2)
    al = {str(b): {k: (round(v, 2) if isinstance(v, float) else v) for k, v in r.items() if not k.startswith('_') and k != 'art'}
          for b, r in alone.items()}
    for b in al: al[b]['inside'] = int(b) in inside
    return res, al


def one(p, pjbin, extra_env=None):
    work = os.path.join(WORK, 'p%03d' % p)
    os.makedirs(work, exist_ok=True)
    try:
        cells, end = layout(p)
        mid = os.path.join(work, 'iv.mid'); wav = os.path.join(work, 'iv.wav')
        write_mid(mid, p, cells, end)
        # (each key where it is written: no part moved whole by octaves for the range it lies in, which the practice's
        # file, over the General MIDI program's whole range, would bring about; a key outside the compass folds alone
        # and is left out, analyse)
        env = dict(os.environ, PJ_PLAY_VELMEDIAN='1000', PJ_THREADS='2', PJ_WIND_PARTSHIFT='0', PJ_REED_PARTSHIFT='0',
                   PJ_BARS_PARTSHIFT='0', PJ_MUSICBOX_PARTSHIFT='0', PJ_GUITAR_PARTSHIFT='0', **(extra_env or {}))
        t0 = time.time()
        r = subprocess.run([pjbin, '-director', 'off', '-room', 'dry', '-play', mid, '-o', wav], env=env,
                           capture_output=True, text=True)
        log = r.stdout + r.stderr
        if r.returncode != 0: raise RuntimeError(log[-2000:])
        secs = time.time() - t0
        x = sc.load_wav(wav)
        mm = re.search(r'peak [\d.]+: the whole song (-?[\d.]+) dB down', log)
        if mm: x = x * 10 ** (-float(mm.group(1)) / 20)
        res, al = analyse(x, log, cells)
        return p, dict(program=p, render_s=round(secs, 1), audio_s=round(end, 1), cells=res, alone=al)
    finally:
        if not os.environ.get('PJ_INTERVALS_KEEP'): shutil.rmtree(work, ignore_errors=True)


def parse_programs(s):
    out = []
    for part in s.split(','):
        if '-' in part:
            a, b = part.split('-'); out += list(range(int(a), int(b) + 1))
        else:
            out.append(int(part))
    return out


def cmd_survey(a):
    os.makedirs(SEED_DATA, exist_ok=True)
    pjbin = os.path.abspath(a.bin)
    snap = os.path.join(WORK, 'pajupilli-intervals-%d' % os.getpid())
    os.makedirs(WORK, exist_ok=True)
    shutil.copy2(pjbin, snap)  # (a peer's build must not swap the binary mid-round)
    progs = parse_programs(a.programs)
    try:
        with ProcessPoolExecutor(a.jobs) as ex:
            fut = {ex.submit(one, p, snap): p for p in progs if a.force or not os.path.exists(os.path.join(SEED_DATA, '%03d.json' % p))}
            for i, f in enumerate(as_completed(fut)):
                try:
                    p, res = f.result()
                except Exception:
                    print('FAILED %d\n%s' % (fut[f], traceback.format_exc()), file=sys.stderr, flush=True); continue
                json.dump(res, open(os.path.join(SEED_DATA, '%03d.json' % p), 'w'))
                print('%d/%d program %d: %.0f s for %.0f s' % (i + 1, len(fut), p, res['render_s'], res['audio_s']), file=sys.stderr, flush=True)
    finally:
        os.remove(snap)


def q(v, f):
    v = [x for x in v if x is not None]
    return float(np.percentile(v, f)) if v else float('nan')


def summary(R):
    """Per program and articulation: how the new note arrives, against the same note alone."""
    S = {}
    for art in ('legato', 'detached'):
        C = [c for c in R['cells'] if c['art'] == art and c.get('inside', True)]
        if not C: continue
        S[art] = dict(
            n=len(C), dies=sum(1 for c in C if c.get('dl2', 0) < -15),
            sag10=q([c.get('sag') for c in C], 10), peak90=q([c.get('peak') for c in C], 90),
            early=q([c.get('dp_early') for c in C], 50), early_abs90=q([abs(c['dp_early']) for c in C if c.get('dp_early') is not None], 90),
            arr_abs90=q([abs(c['dp_arr']) for c in C if c.get('dp_arr') is not None], 90),
            set_abs90=q([abs(c['dp_set']) for c in C if c.get('dp_set') is not None], 90),
            rec50=q([c.get('rec_ms') for c in C], 50), rec90=q([c.get('rec_ms') for c in C], 90),
            glide50=q([c.get('glide_ms') for c in C], 50), glide90=q([c.get('glide_ms') for c in C], 90),
            l1=q([c.get('dl1') for c in C], 50), l1_lo=q([c.get('dl1') for c in C], 10), l1_hi=q([c.get('dl1') for c in C], 90),
            l2=q([c.get('dl2') for c in C], 50), l2_lo=q([c.get('dl2') for c in C], 10), l2_hi=q([c.get('dl2') for c in C], 90),
            r1_lo=q([c.get('rl1') for c in C], 10), r1_hi=q([c.get('rl1') for c in C], 90),
            r2_lo=q([c.get('rl2') for c in C], 10), r2_hi=q([c.get('rl2') for c in C], 90))
        # (by interval: the signed interval's medians)
        by = {}
        for iv in sorted({c['iv'] for c in C}):
            D = [c for c in C if c['iv'] == iv]
            by[iv] = dict(dev=q([c.get('dev_mean') for c in D], 50), sag=q([c.get('sag') for c in D], 50),
                          l1=q([c.get('dl1') for c in D], 50), l2=q([c.get('dl2') for c in D], 50),
                          r1=q([c.get('rl1') for c in D], 50), r2=q([c.get('rl2') for c in D], 50),
                          rec=q([c.get('rec_ms') for c in D], 50))
        S[art]['by'] = by
    return S


PITCH_MIN = 5.0  # c
# (instruments whose trims the owner heard and kept as they are, emitted again unchanged: the choir's v2 table,
# "much better", 2026-12-11)
HELD = {'choir'}
EMITTED = os.path.join(ROOT, 'research', 'intervals-emitted.json')  # (the table emit last wrote: a trimmed round keeps it as trims.json)
KEY_MIN = 10.0  # c


def agreed(Rs, key, art, iv, least):
    """The rounds' medians of a cell measure for one interval when every round hears it (|median| >= least and twice
    its standard error, one sign); else None."""
    meds = []
    for R in Rs:
        v = [c[key] for c in R['cells'] if c['art'] == art and c['iv'] == iv and c.get(key) is not None and c.get('inside', True)]
        if len(v) < 4: return None
        med = float(np.median(v)); se = float(np.std(v)) / math.sqrt(len(v))
        if abs(med) < least or abs(med) < 2 * se: return None
        meds.append(med)
    if len({m > 0 for m in meds}) > 1: return None
    return meds


def rounds(f):
    """Every round of one program's json (the first, then research/intervals/seed*/)."""
    Rs = [json.load(open(os.path.join(DATA, f)))]
    Rs += [json.load(open(os.path.join(DATA, d, f))) for d in sorted(os.listdir(DATA))
           if d.startswith('seed') and os.path.exists(os.path.join(DATA, d, f))]
    return Rs


def cmd_report(a):
    names = {}
    r = subprocess.run([os.path.join(ROOT, 'pajupilli'), '-inst'], capture_output=True, text=True)
    for n, nm in re.findall(r'(\d+) ([a-z0-9+\-]+)', (r.stdout + r.stderr).split('Not a General MIDI')[0]):
        names[int(n) - 1] = nm
    L = ['# The practice round for intervals', '',
         'Written by tools/intervals.py report from research/intervals/*.json. Each program plays every interval 1..12 up',
         'and down from keys over its range, slurred and detached, velocity 80, -director off, dry; the new note against',
         'the same key begun alone, at the same time after its start. Pitch in cents, level in dB.', '',
         '- n: the intervals measured (both keys inside the compass: each sounds alone at its own octave); dies: the new note',
         '  settled over 15 dB under the same note alone;',
         '- glide: ms until the new note is within 50 c of the note alone (the slur\'s passage), median / 90th;',
         '- sag: the lowest 100 ms mean of the new note\'s pitch against the note alone, from 30 ms after the glide to 400 ms,',
         '  10th percentile over the cells; peak: the highest, 90th; set: |settled pitch, 450-750 ms|, 90th;',
         '- rec: ms until the 200 ms mean stays within 10 c of the note alone, median / 90th;',
         '- after: the level 50-450 ms against the note alone, median (a note in a phrase against one out of silence);',
         '- by iv: the level 50-450 ms / 450-750 ms against the mean of every interval into the same key, 10th .. 90th.', '',
         '| program | art | n | dies | glide | sag | peak | set | rec | after | by iv 50-450 | by iv 450-750 |',
         '|---|---|---|---|---|---|---|---|---|---|---|---|']
    for f in sorted(os.listdir(DATA)):
        if not f.endswith('.json'): continue
        R = json.load(open(os.path.join(DATA, f))); p = R['program']; S = summary(R)
        for art, s in S.items():
            L.append('| %d %s | %s | %d | %d | %.0f / %.0f | %.0f | %.0f | %.0f | %.0f / %.0f | %+.1f | %+.1f .. %+.1f | %+.1f .. %+.1f |' % (
                p + 1, names.get(p, ''), art, s['n'], s['dies'], s['glide50'], s['glide90'], s['sag10'], s['peak90'], s['set_abs90'],
                s['rec50'], s['rec90'], s['l1'], s['r1_lo'], s['r1_hi'], s['r2_lo'], s['r2_hi']))
    L += ['', '## What every round heard', '',
          'Per sustained program, the intervals whose effect every round (in its own order of the cells) heard: the level',
          '(dB, (50-450 + 450-750) / 2 against the mean of every interval into the same key, from %.1f dB) and the mean pitch' % (TRIM_MIN / TRIM_SHARE),
          'of the arrival (c, against the note alone, from %g c), each with its rounds\' medians.' % PITCH_MIN, '']
    for f in sorted(os.listdir(DATA)):
        if not f.endswith('.json'): continue
        Rs = rounds(f); p = Rs[0]['program']
        if p in STRUCK or len(Rs) < 2: continue
        items = []
        for art in ('legato', 'detached'):
            for iv in [i for i in range(-12, 13) if i]:
                for c in Rs[0]['cells']: c.setdefault('rl', (c['rl1'] + c['rl2']) / 2 if 'rl1' in c and 'rl2' in c else None)
                for R in Rs[1:]:
                    for c in R['cells']: c.setdefault('rl', (c['rl1'] + c['rl2']) / 2 if 'rl1' in c and 'rl2' in c else None)
                lv = agreed(Rs, 'rl', art, iv, TRIM_MIN / TRIM_SHARE)
                pc = agreed(Rs, 'dev_mean', art, iv, PITCH_MIN)
                if lv: items.append('%s %+d %s dB' % (art[:3], iv, '/'.join('%+.1f' % m for m in lv)))
                if pc: items.append('%s %+d %s c' % (art[:3], iv, '/'.join('%+.0f' % m for m in pc)))
        L.append('- %d %s (%d rounds): %s' % (p + 1, names.get(p, ''), len(Rs), '; '.join(items) if items else 'nothing'))
    L += ['', '## Keys that arrive out of tune', '',
          'Per sustained program, the keys a new note arrives at %g c or more from equal temperament in every round (its' % KEY_MIN,
          'pitch 150-400 ms, the median over every interval into the key), slurred (leg) or detached (det); in brackets the',
          'same key begun alone, arriving (150-400 ms) and settled (450-750 ms). Then the keys out of tune alone: arriving or',
          'settled %g c or more off in every round.' % KEY_MIN, '']
    for f in sorted(os.listdir(DATA)):
        if not f.endswith('.json'): continue
        Rs = rounds(f); p = Rs[0]['program']
        if p in STRUCK or len(Rs) < 2: continue
        items, lone = [], []
        keys = sorted(int(b) for b, v in Rs[0]['alone'].items() if v.get('inside'))
        for b in keys:
            als = [R['alone'].get(str(b), {}) for R in Rs]
            for art in ('legato', 'detached'):
                meds = []
                for R, al in zip(Rs, als):
                    v = [c['dp_arr'] + al['p_arr'] for c in R['cells'] if c['art'] == art and c['b'] == b
                         and c.get('dp_arr') is not None and al.get('p_arr') is not None and c.get('inside', True)]
                    meds.append(float(np.median(v)) if len(v) >= 3 else 0.0)
                if all(abs(m) >= KEY_MIN for m in meds) and len({m > 0 for m in meds}) == 1:
                    items.append('%s %s %s (alone %+.0f / %+.0f)' % (art[:3], slurs.name(b), '/'.join('%+.0f' % m for m in meds),
                                                                   als[0].get('p_arr') or 0, als[0].get('p_set') or 0))
            arr = [al.get('p_arr') for al in als]; st = [al.get('p_set') for al in als]
            for what, v in (('arriving', arr), ('settled', st)):
                if all(x is not None and abs(x) >= KEY_MIN for x in v) and len({x > 0 for x in v}) == 1:
                    lone.append('%s %s %s' % (slurs.name(b), what, '/'.join('%+.0f' % x for x in v)))
        if items or lone:
            L.append('- %d %s: %s%s' % (p + 1, names.get(p, ''), '; '.join(items) if items else 'arrivals in tune',
                                         ('. Alone: ' + '; '.join(lone)) if lone else ''))
    # (the rounds played with the trims on, research/intervals/trimmed*/: what is left of each trimmed effect)
    tdirs = sorted(d for d in os.listdir(DATA) if d.startswith('trimmed'))
    if tdirs:
        L += ['', '## With the trims', '',
              'Rounds played with src/intervaltrim_data.h on (%s), against the rounds without: per trimmed program the' % ', '.join(tdirs),
              'interval, its level against the mean of every interval into the same key, without (mean of the rounds) ->',
              'with; and the spread over the intervals (mean |level|) without -> with.', '']
        for f in sorted(os.listdir(DATA)):
            if not f.endswith('.json'): continue
            Ts = [json.load(open(os.path.join(DATA, d, f))) for d in tdirs if os.path.exists(os.path.join(DATA, d, f))]
            if not Ts: continue
            Rs = rounds(f); p = Rs[0]['program']; tr = trims(Rs); items = []; spread = []
            for art in ('legato', 'detached'):
                row = tr.get(art)
                lv = lambda RR, iv: float(np.mean([float(np.median(v)) for v in (iv_levels(R, art, iv) for R in RR) if len(v) >= 4] or [0]))
                b = [abs(lv(Rs, iv)) for iv in range(-12, 13) if iv]; a_ = [abs(lv(Ts, iv)) for iv in range(-12, 13) if iv]
                spread.append('%s %.2f -> %.2f dB' % (art[:3], float(np.mean(b)), float(np.mean(a_))))
                if not row: continue
                for iv in range(-12, 13):
                    if row[iv + 12]: items.append('%s %+d %+.1f -> %+.1f' % (art[:3], iv, lv(Rs, iv), lv(Ts, iv)))
            L.append('- %d %s: %s. Spread %s' % (p + 1, names.get(p, ''), '; '.join(items) or 'no trims', ', '.join(spread)))
    open(REPORT, 'w').write('\n'.join(L) + '\n')
    print(REPORT)


HEADER = os.path.join(ROOT, 'src', 'intervaltrim_data.h')
TRIM_SHARE, TRIM_MIN, TRIM_MAX = 0.8, 0.5, 4.0


def pj_names():
    r = subprocess.run([os.path.join(ROOT, 'pajupilli'), '-inst'], capture_output=True, text=True)
    return {int(n) - 1: nm for n, nm in re.findall(r'(\d+) ([a-z0-9+\-]+)', (r.stdout + r.stderr).split('Not a General MIDI')[0])}


# (the struck and plucked, by General MIDI's families: pianos, chromatic percussion, guitars, basses, the plucked
# and struck strings, the plucked ethnic instruments, percussive, sound effects. Their new note is a new stroke,
# the old one ringing on; the guitar's and the bass's left-hand slurs are their own, heard and kept a little
# weaker than a picked note.)
STRUCK = set(range(0, 16)) | set(range(24, 40)) | {45, 46, 47, 55} | set(range(104, 109)) | set(range(112, 128))


def decays(R):
    """A struck or plucked note: its level 450-750 ms well under its first 50-450 ms (the keys alone, median)."""
    d = [v['l2'] - v['l1'] for v in R['alone'].values() if v.get('inside') and v.get('l1') is not None and v.get('l2') is not None]
    return not d or float(np.median(d)) < -2.5


def iv_levels(R, art, iv):
    return [(c['rl1'] + c['rl2']) / 2 for c in R['cells'] if c['art'] == art and c['iv'] == iv and 'rl1' in c and 'rl2' in c
            and c.get('inside', True)]


def response(f, Rs):
    """{art: how far the level moves per dB of trim}, measured on the rounds played with the trims on
    (research/intervals/trimmed*/, each with the table it was played with, trims.json): a wind's harder stroke speaks
    louder than its gain asked (the reeds and brass ~2), a flute's less (~0.5). Shrunk towards 1 by the cells it rests
    on (n / (n + 1)), held to 0.5 .. 2.5; 1 where none was measured."""
    out = {}
    for d in sorted(x for x in os.listdir(DATA) if x.startswith('trimmed')):
        tf = os.path.join(DATA, d, 'trims.json')
        if not os.path.exists(tf) or not os.path.exists(os.path.join(DATA, d, f)): continue
        used = json.load(open(tf)).get(f, {}); T = json.load(open(os.path.join(DATA, d, f)))
        for art, row in used.items():
            for iv in range(-12, 13):
                if not iv or not row[iv + 12]: continue
                b = [float(np.median(v)) for v in (iv_levels(R, art, iv) for R in Rs) if len(v) >= 4]
                a = iv_levels(T, art, iv)
                if b and len(a) >= 4: out.setdefault(art, []).append((row[iv + 12], float(np.median(a)) - float(np.mean(b))))
    res = {}
    for art, xy in out.items():
        x = np.array([p[0] for p in xy]); y = np.array([p[1] for p in xy]); g = float(x @ y / (x @ x)); n = len(xy)
        res[art] = min(2.5, max(0.5, (n * g + 1) / (n + 1)))
    return res


def trims(Rs, resp=None):
    """{art: [dB for iv -12..12]}: what the player asks more of a note by the interval it comes by, from one round
    or more (in other orders): each round's median at least TRIM_MIN and twice its standard error, all of one
    sign; the level asked TRIM_SHARE of their mean (0 where too little, too few cells or the rounds disagree)."""
    out = {}
    for art in ('legato', 'detached'):
        row = [0.0] * 25
        for iv in range(-12, 13):
            if iv == 0: continue
            meds = []
            for R in Rs:
                v = iv_levels(R, art, iv)
                if len(v) < 4: break
                med = float(np.median(v)); se = float(np.std(v)) / math.sqrt(len(v))
                if abs(med) < TRIM_MIN / TRIM_SHARE or abs(med) < 2 * se: break
                meds.append(med)
            if len(meds) < len(Rs) or len({m > 0 for m in meds}) > 1: continue
            g = (resp or {}).get(art, 1.0)
            row[iv + 12] = round(max(-TRIM_MAX, min(TRIM_MAX, -TRIM_SHARE * float(np.mean(meds)) / g)), 1)
        if any(row): out[art] = row
    return out


def cmd_emit(a):
    names = pj_names()
    L = ['// Written by tools/intervals.py emit from research/intervals/*.json: do not edit (src/intervaltrim.h).',
         '// {instrument, slurred (1) or detached (0), dB for the interval -12 .. +12 (index interval + 12)}: the level a',
         '// player asks more of a note by the interval it comes by, %g of what the practice heard against the mean of every' % TRIM_SHARE,
         '// interval into the same key (from %g dB, at most %g, then divided by how far the instrument answers a trim); none for the struck and plucked (their old note rings on).' % (TRIM_MIN, TRIM_MAX),
         '#pragma once', 'namespace pajupilli {', 'struct IntervalTrimRow { const char* name; int slur; float db[25]; };',
         'static const IntervalTrimRow kIntervalTrims[] = {']
    seen = set(); used = {}
    for f in sorted(os.listdir(DATA)):
        if not f.endswith('.json'): continue
        R = json.load(open(os.path.join(DATA, f))); p = R['program']; nm = names.get(p)
        if not nm or nm in seen or p in STRUCK or decays(R): continue
        seen.add(nm)
        # (every other round of this program, in other orders: all of them must hear it; none: not asked)
        Rs = [R] + [json.load(open(os.path.join(DATA, d, f))) for d in sorted(os.listdir(DATA))
                    if d.startswith('seed') and os.path.exists(os.path.join(DATA, d, f))]
        if len(Rs) < 2: continue
        tr = trims(Rs, response(f, Rs))
        if nm in HELD and os.path.exists(EMITTED):  # (rows the owner heard and kept: as they were heard)
            tr = json.load(open(EMITTED)).get(f, {})
        for art, row in tr.items():
            L.append('    {"%s", %d, {%s}},' % (nm, 1 if art == 'legato' else 0, ', '.join('%.1ff' % v for v in row)))
            used.setdefault(f, {})[art] = row
    L += ['    {nullptr, 0, {}},', '};', '}  // namespace pajupilli', '']
    open(HEADER, 'w').write('\n'.join(L))
    json.dump(used, open(EMITTED, 'w'), indent=0)
    print(HEADER, len(L) - 11, 'rows')


def main():
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest='cmd', required=True)
    s = sub.add_parser('survey'); s.add_argument('--programs', default='0-127'); s.add_argument('--jobs', type=int, default=16)
    s.add_argument('--bin', default=os.path.join(ROOT, 'pajupilli')); s.add_argument('--force', action='store_true')
    sub.add_parser('report'); sub.add_parser('emit')
    a = ap.parse_args()
    {'survey': cmd_survey, 'report': cmd_report, 'emit': cmd_emit}[a.cmd](a)


if __name__ == '__main__':
    main()
