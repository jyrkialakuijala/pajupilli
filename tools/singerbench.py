#!/usr/bin/env python3
"""A fixed benchmark of the singers: the same short passages in words, every voice, one score a voice and the worst notes named.

  tools/singerbench.py [--bin PATH ...] [--voices mezzo,bass] [--jobs N] [--worst N]

Several --bin: each measured on the same passages, side by side. A passage is a line, not single notes: a held "ee" that
is in tune alone after a rest fell 300 cents inside one (2026-12-31). Note times are the singer's own (PJ_SINGER_LANDMARKS),
not the score's. Measured on the voice alone (PJ_SINGER_DUMP), for each note:
  start   the pitch's miss, cents, 0.05 .. 0.35 s into the vowel (median)
  held    the same from 0.35 s to 0.12 s before the next note
  waver   the held part's spread about its own slow line, cents (a leaky average of 0.25 s: vibrato's slow part is left out)
  lost    the share of the held part, %, over 60 cents off or with no clear period
  half    the partials half way between the harmonics against the harmonics, dB: a doubled period
Each is divided by what is just acceptable (LIMIT); a voice's score is the 3-norm over its notes and measures: 1 is acceptable.
Appoggiaturas the director writes in are off (PJ_ORNAMENTS=0): they are not misses."""
import argparse, concurrent.futures, os, re, subprocess, sys, tempfile
import numpy as np

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FS = 48000
LIMIT = {'start': 25.0, 'held': 15.0, 'waver': 25.0, 'lost': 10.0, 'half': 1.0}  # (half: 1 at -20 dB, twice that for each 6 dB more)
MIDDLE = {'soprano': 70, 'coloratura': 72, 'mezzo': 66, 'contralto': 62, 'countertenor': 64, 'tenor': 57, 'baritone': 53, 'bass': 48, 'profondo': 45}  # (the lines' key 0)
# (name, dynamic, velocity, quarter notes a minute, [(beats, semitones from the middle, Latin syllable)])
PASSAGES = [
    ('held-soft', 'pp', 30, 72, [(1, 3, 'so'), (1, 2, 'le'), (2, 0, 'mi'), (1, 1, 're'), (2, 5, 'gi'), (1, 1, 'do'), (2, -2, 'bi'), (1, -4, 'no'), (2, 0, 'lu'), (1, 3, 'a')]),
    ('held-mf', 'mf', 80, 72, [(1, 3, 'so'), (1, 2, 'le'), (2, 0, 'mi'), (1, 1, 're'), (2, 5, 'gi'), (1, 1, 'do'), (2, -2, 'bi'), (1, -4, 'no'), (2, 0, 'lu'), (1, 3, 'a')]),
    ('scale-f', 'f', 100, 100, [(1, d, s) for d, s in zip((-5, -3, -1, 0, 2, 4, 6, 7, 9, 7, 6, 4, 2, 0), 'la ne mi do lu ma re li a so me vi tu la'.split())]),
    ('leaps-p', 'p', 45, 84, [(1, -5, 'la'), (2, 7, 'me'), (1, 0, 'mu'), (2, 5, 'li'), (1, -2, 'no'), (2, 7, 'ra'), (1, 2, 'vi'), (2, -5, 'lo')]),
    ('quick-mf', 'mf', 80, 112, [(.5, d, s) for d, s in zip((0, 2, 4, 5, 4, 2, 0, -1, 0, 4, 7, 4, 2, 5, 2, 0), 'la mi ne tu do re si ma lu na ve li to mu ni la'.split())]),
]
STEPS = ('C 0', 'C 1', 'D 0', 'E -1', 'E 0', 'F 0', 'F 1', 'G 0', 'A -1', 'A 0', 'B -1', 'B 0')


def score(voice, passage):
    _, dyn, vel, tempo, line = passage
    body = ''
    for beats, off, word in line:
        key = MIDDLE[voice] + off
        step, alter = STEPS[key % 12].split()
        body += (f'<note><pitch><step>{step}</step><alter>{alter}</alter><octave>{key // 12 - 1}</octave></pitch><duration>{int(beats * 2)}</duration><voice>1</voice>'
                 f'<lyric number="1"><syllabic>single</syllabic><text xml:lang="la">{word}</text></lyric></note>')
    beats = int(np.ceil(sum(b for b, _, _ in line)))
    return ('<?xml version="1.0" encoding="UTF-8"?><score-partwise version="3.1"><part-list><score-part id="P1"><part-name>Voice</part-name></score-part></part-list><part id="P1">'
            f'<measure number="1"><attributes><divisions>2</divisions><time><beats>{beats}</beats><beat-type>4</beat-type></time></attributes><direction><direction-type><dynamics>'
            f'<{dyn}/></dynamics></direction-type><sound tempo="{tempo}" dynamics="{vel}"/></direction>{body}</measure></part></score-partwise>')


def track(x, t0, t1, hz):
    """The pitch every 10 ms, cents off hz (nan: no clear period): the best lag of six periods against the next, 5.5 semitones either way."""
    p, out = FS / hz, []
    n, lags = int(6 * p), np.arange(int(p * .73), int(p * 1.38) + 1)
    for t in np.arange(t0, max(t1 - 7.4 / hz, t0 + .011), .01):  # (the whole window before t1: a low voice's reached into the glide to the next note)
        s = x[int(t * FS):int(t * FS) + n + lags[-1] + 1]
        if t < 0 or len(s) < n + lags[-1] + 1: break
        w = np.lib.stride_tricks.sliding_window_view(s, n)
        e = np.concatenate(([0], np.cumsum(s * s)))
        c = w[lags] @ s[:n] / np.sqrt((e[n] - e[0]) * (e[lags + n] - e[lags]) + 1e-20)
        j = int(np.argmax(c))
        if not 0 < j < len(c) - 1 or c[j] < .6:
            out.append(np.nan)
            continue
        l = lags[j] + .5 * (c[j - 1] - c[j + 1]) / (c[j - 1] - 2 * c[j] + c[j + 1] - 1e-12)
        out.append(1200 * np.log2(p / l))
    return np.array(out)


def sounding(x, t0, t1):
    """Where the note's fading tail begins: the last 50 ms within 6 dB of its middle's level (a closure or a release is not a
    miss), less the pitch's own window. A break in the middle stays in."""
    db = np.array([10 * np.log10(np.mean(x[int(t * FS):int((t + .05) * FS)] ** 2) + 1e-20) for t in np.arange(t0 + .05, max(t1, t0 + .1), .01) if (t + .05) * FS < len(x)])
    if len(db) < 5: return t1
    on = np.nonzero(db > np.median(db[:max(5, len(db) * 2 // 3)]) - 6)[0]
    return min(t1, t0 + .05 + .01 * on[-1]) if len(on) else t1


def half_pitch(x, t0, t1, hz):
    s = x[int(t0 * FS):int(t1 * FS)]
    if len(s) < .15 * FS: return -60.0
    f = np.abs(np.fft.rfft(s * np.hanning(len(s)), 1 << 17)) ** 2
    at = lambda h: f[int(h * .985 * (1 << 17) / FS):int(h * 1.015 * (1 << 17) / FS) + 2].max()
    return 10 * np.log10(sum(at(hz * (k + .5)) for k in range(1, 5)) / (sum(at(hz * k) for k in range(1, 6)) + 1e-20) + 1e-9)


def measure(job):
    binary, voice, passage = job
    with tempfile.TemporaryDirectory() as d:
        src, wav, raw = (os.path.join(d, f) for f in ('s.musicxml', 's.wav', 's.f32'))
        open(src, 'w').write(score(voice, passage))
        env = dict(os.environ, PJ_SINGER_VOICE=voice, PJ_SINGER_LANG='la', PJ_SINGER_LANDMARKS='1', PJ_SINGER_DUMP=raw, PJ_THREADS='1', PJ_ORNAMENTS='0')
        r = subprocess.run([binary, '-play', src, '-o', wav], env=env, capture_output=True, text=True)
        x = np.fromfile(raw, '<f4').astype(float) if os.path.exists(raw) else np.zeros(1)
    notes = sorted((float(t), int(k)) for t, k in re.findall(r'landkey \d+ (\S+) (\d+)', r.stderr))
    words = {float(t): w for t, w in re.findall(r'landword \d+ (\S+) \+?(\S+)', r.stderr)}
    rows = []
    if len(notes) != len(passage[4]): print(f'{voice} {passage[0]}: {len(notes)} notes sung of {len(passage[4])}', file=sys.stderr)
    for i, (t, key) in enumerate(notes):
        hz = 440 * 2 ** ((key - 69) / 12)
        end = notes[i + 1][0] - .12 if i + 1 < len(notes) else t + passage[4][-1][0] * 60 / passage[3] - .15
        end = sounding(x, t, end)
        a, b = track(x, t + .05, min(t + .35, end), hz), track(x, t + .35, end, hz)
        m = {'start': float(np.nanmedian(np.abs(a))) if np.isfinite(a).any() else 300.0}
        if len(b) >= 10:
            ok = b[np.isfinite(b)]
            m['held'] = float(abs(np.median(ok))) if len(ok) else 300.0
            slow, dev = ok[0] if len(ok) else 0, []
            for c in ok:
                slow += (c - slow) * (1 - np.exp(-.01 / .25))
                dev.append(c - slow)
            m['waver'] = float(np.sqrt(np.mean(np.square(dev)))) if dev else 300.0
            m['lost'] = 100 * float(np.mean(~(np.abs(b) <= 60)))
            m['half'] = 2 ** ((half_pitch(x, t + .35, end, hz) + 20) / 6)
        bad = {k: v / LIMIT[k] for k, v in m.items()}
        rows.append((float(np.mean([v ** 3 for v in bad.values()]) ** (1 / 3)), passage[0], words.get(t, '?'), key, t, m))
    return binary, voice, rows


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--bin', action='append')
    ap.add_argument('--voices', default=','.join(MIDDLE))
    ap.add_argument('--jobs', type=int, default=1)
    ap.add_argument('--worst', type=int, default=3)
    a = ap.parse_args()
    bins = [os.path.abspath(b) for b in a.bin or [os.path.join(ROOT, 'pajupilli')]]
    voices, got, done = a.voices.split(','), {}, 0
    jobs = [(b, v, p) for v in voices for p in PASSAGES for b in bins]
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as ex:
        for b, v, rows in ex.map(measure, jobs):
            got.setdefault((v, b), []).extend(rows)
            done += 1
            if done % (len(PASSAGES) * len(bins)): continue
            for b in bins:
                rows = got[v, b]
                pool = lambda k: np.mean([r[5][k] ** 3 for r in rows if k in r[5]]) ** (1 / 3)
                total = np.mean([r[0] ** 3 for r in rows]) ** (1 / 3)
                print(f'{v:13s}{b.split("/")[-2][:10] + "/" + b.split("/")[-1][-12:] if len(bins) > 1 else ""} score {total:5.2f}   ' + '  '.join(f'{k} {pool(k):5.1f}' for k in LIMIT)
                      + '   worst: ' + '; '.join(f'{r[1]} {r[2]} (key {r[3]}, {r[4]:.1f} s) {r[0]:.1f}' for r in sorted(rows, key=lambda r: -r[0])[:a.worst]), flush=True)
    for b in bins:
        s = [np.mean([r[0] ** 3 for r in got[v, b]]) ** (1 / 3) for v in voices]
        print(f'all voices{" " + b if len(bins) > 1 else ""}: {np.mean(np.power(s, 3)) ** (1 / 3):.2f}')


if __name__ == '__main__':
    main()
