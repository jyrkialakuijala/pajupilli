"""mankeli's synchronisation test, on synthetic voices with known vibratos (pajupilli's players don't lock theirs to
the beat). Two voices at 90 bpm, 12 s, notes of 1 s, 15 cents deep, harmonic tones with a body-like colour:

  0-4 s    both at 6.0 Hz, phase-locked to the eighths (two turns an eighth) and to each other   -> both
  4-8 s    both at 5.5 Hz, in phase with each other, not with the beat                          -> voices
  8-12 s   upper 6.0 Hz locked to the eighths, lower free at 5.2 Hz                              -> eighth / none

  python3 synctest.py [mix]     each voice alone (default), or the two mixed (mankeli's several voices)
"""
import sys
import numpy as np
import mankeli as M, vibdata as V

FS = 48000
BPM = 90.0
EIGHTH = 30.0 / BPM
SECS = 12.0
KEYS = {'upper': [76, 74, 72, 74, 76, 77, 79, 77, 76, 74, 72, 71], 'lower': [52, 55, 57, 55, 53, 52, 50, 52, 53, 55, 57, 55]}


def wheel(voice, t):
    """The vibrato's phase (rad) and rate by the plan."""
    ph = np.zeros_like(t)
    p1 = t < 4; p2 = (t >= 4) & (t < 8); p3 = t >= 8
    ph[p1] = 2 * np.pi * 6.0 * t[p1]                              # (locked: 2 turns per eighth from beat 0)
    ph[p2] = 2 * np.pi * 5.5 * t[p2] + 1.0                        # (both voices alike, off the beat)
    if voice == 'upper': ph[p3] = 2 * np.pi * 6.0 * t[p3]
    else: ph[p3] = 2 * np.pi * 5.2 * t[p3] + 2.3
    return ph


TRUTH = {'upper': ['both'] * 4 + ['voices'] * 4 + ['eighth'] * 4, 'lower': ['both'] * 4 + ['voices'] * 4 + [None] * 4}


def synth(voice, seed):
    rng = np.random.default_rng([seed, 31])
    t = np.arange(int(SECS * FS)) / FS
    y = np.zeros_like(t)
    for i, k in enumerate(KEYS[voice]):
        a, b = i * 1.0, i * 1.0 + 0.97
        m = (t >= a) & (t < b)
        tt = t[m]
        env = np.minimum(1, (tt - a) / 0.03) * np.minimum(1, (b - tt) / 0.05)
        grow = np.clip((tt - a - 0.1) / 0.25, 0, 1)               # (the vibrato comes in over 0.25 s)
        cents = 15 * grow * np.sin(wheel(voice, tt))
        f = 440 * 2 ** ((k - 69) / 12 + cents / 1200)
        phase = 2 * np.pi * np.cumsum(f) / FS
        for h in range(1, 16):
            fh = f * h
            if fh.max() > 15000: break
            # (a body-like colour: partials near 1 and 2.6 kHz louder, so the vibrato moves the levels too)
            g = (1 / h) * (1 + 1.5 * np.exp(-((np.log2(fh / 1000)) ** 2) / 0.05) + np.exp(-((np.log2(fh / 2600)) ** 2) / 0.03))
            y[m] += env * g * np.sin(h * phase + rng.uniform(0, 2 * np.pi))
    y += 1e-3 * rng.standard_normal(len(y))
    return 0.1 * y / np.abs(y).max()


def notes_of(voice): return [(i * 1.0, i * 1.0 + 0.97) for i in range(len(KEYS[voice]))]


def report(rows, voice):
    ok = 0
    for r, tr in zip(V.clean(rows), TRUTH[voice]):
        got = r['sync']
        ok += got == tr
        print('  %-6s %4.1f s  rate %s  depth %s  onset %s  sync %-7s truth %-7s %s' % (
            voice, r['start'], r.get('rate'), r.get('depth'), r.get('onset'), got, tr, '' if got == tr else '<-- wrong'))
    return ok


if __name__ == '__main__':
    mix = sys.argv[1:] == ['mix']
    xs = {v: synth(v, s) for v, s in (('upper', 1), ('lower', 2))}
    vs, rows = {}, {}
    if mix:
        x = xs['upper'] + xs['lower']
        x = np.stack([x, x], 1)
        sound, voices = M.split_voices(x, {v: [(a, b, k) for (a, b), k in zip(notes_of(v), KEYS[v])] for v in xs})
        for v in xs: vs[v] = voices[v]
    else:
        for v, x in xs.items():
            _, vs[v] = M.split(np.stack([x, x], 1))
    for v in xs:
        rows[v] = V.beat_sync(V.per_note(vs[v], notes_of(v)), vs[v], BPM)
    V.voice_sync(vs['upper'], rows['upper'], vs['lower'], rows['lower'])
    n = sum(report(rows[v], v) for v in xs)
    print('right %d of 24' % n)
