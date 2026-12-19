#!/usr/bin/env python3
"""The owner's ear on the organ's stops, as numbers (2026-12-18): how much air each stop's attack carries
and how promptly its pipes speak, measured on each stop alone, dry, on three keys.

  python3 -I tools/organ_judge.py [--organ large|janakkala|both] [--stops a,b] [--out FILE.tsv]

For each stop and key: a held note (0.8 s) and, after a rest, four short notes on the same key (70 ms
each, 50 ms apart), as in the Toccata's runs where the owner heard the reeds not speak. Measured:

  air_attack  the energy between the harmonics (the air: broadband; the tone is harmonic) in the held
              note's first 100 ms and in the short notes, against the held tone's harmonic energy (dB);
              300 Hz .. 16 kHz; the comb's pitch the largest every rank is a harmonic of (a Sesquialtera's
              2 2/3' + 1 3/5': the 8''s; a mixture's with a 1 1/3' the 16''s)
  air_steady  the same in the held tone (0.3 .. 0.7 s): a leaky, hissing resonator (dB)
  speak       the short notes' level 15 .. 60 ms in against the held tone's (dB; the median of the four)
  click       the loudest 5 ms of the first 15 ms of the short notes against the held tone's level (dB):
              a hard, abrupt attack

The limits these are judged against are in tools/organ_judgements.tsv: the owner's verdicts, each with the
value measured when it was given (tools/test.py organ_air_speech).
"""
from concurrent.futures import ThreadPoolExecutor
from fractions import Fraction
import argparse, math, os, re, subprocess, sys, tempfile
import numpy as np
from scipy.io import wavfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
BIN = os.path.join(ROOT, 'pajupilli')
HELD, REST, SHORT, GAP, TAIL = 0.8, 0.4, 0.07, 0.05, 0.5
EXACT = {'PJ_ORGAN_DETUNE_HZ': '0', 'PJ_ORGAN_RANK_HZ': '0'}


def stops():
    """kStops' tokens, their divisions and their lowest ratios (src/organ.cc)."""
    s = open(os.path.join(ROOT, 'src', 'organ.cc')).read()
    a = s.index('const Stop kStops[] = {')
    seg = s[a:s.index('\n};', a)]
    out = {}
    for m in re.finditer(r'\{"([a-z0-9_]+)", k(HW|SW|Pos|Ped), k\w+, ([0-9.]+), \d+, [-0-9.]+(?:, \{([0-9., ]+)\})?', seg):
        tok, div, ratio, comp = m.group(1), m.group(2), float(m.group(3)), m.group(4)
        rs = [float(x) for x in comp.split(',')] if comp else [ratio]
        rs = [Fraction(r).limit_denominator(8) for r in rs if r > 0]
        out.setdefault(tok, {'div': div, 'ratios': []})['ratios'] += rs
    for tok, info in out.items():  # (the comb's pitch: the largest x 8' pitch every rank is a harmonic of)
        g = Fraction(0)
        for r in info['ratios'] or [Fraction(1, 2)]:
            g = Fraction(math.gcd(g.numerator * r.denominator, r.numerator * g.denominator), g.denominator * r.denominator)
        info['lo'] = float(g)
    return out


def keys(div):
    return (36, 48, 55) if div == 'Ped' else (60, 72, 84)


def seq(key):
    s = f'on {key} 80 wait {HELD} off {key} wait {REST} '
    s += ' '.join(f'on {key} 80 wait {SHORT} off {key} wait {GAP}' for _ in range(4))
    return s + f' wait {TAIL}'


def comb_split(x, fs, f0):
    """The energies on and between the harmonics of f0 (Hann window), 300 Hz .. 16 kHz."""
    n = len(x)
    X = np.abs(np.fft.rfft(x * np.hanning(n), max(n, 1 << 14))) ** 2
    f = np.fft.rfftfreq(max(n, 1 << 14), 1 / fs)
    band = (f > 300) & (f < 16000)
    h = f / f0
    # (on a harmonic: within the window's main lobe, 2 bins of the n-point Hann, or a fifth of the spacing)
    half = max(2 * fs / n, 0.2 * f0) / f0
    on = np.abs(h - np.round(h)) <= half
    return X[band & on].sum() + 1e-30, X[band & ~on].sum() + 1e-30


def measure(wav, key, lo):
    fs, x = wavfile.read(wav)
    x = x.astype(float)
    if x.ndim > 1:
        x = x.mean(1)
    e = np.abs(x)
    t0 = np.argmax(e > e.max() * 1e-3) / fs  # (the held note's first sound)
    f0 = 440 * 2 ** ((key - 69) / 12) * lo  # (the stop's lowest pitch on this key)
    seg = lambda a, b: x[int((t0 + a) * fs):int((t0 + b) * fs)]
    lev = lambda s: 10 * math.log10((s ** 2).mean() + 1e-30)
    H, Hn = comb_split(seg(0.3, 0.7), fs, f0)
    air_steady = 10 * math.log10(Hn / H)
    att = [comb_split(seg(0, 0.1), fs, f0)[1]]
    starts = [HELD + REST + i * (SHORT + GAP) for i in range(4)]
    att += [comb_split(seg(s, s + 0.06), fs, f0)[1] * (0.1 / 0.06) for s in starts]
    air_attack = 10 * math.log10(np.mean(att) / 0.4 / H)  # (per 100 ms, against 400 ms of held tone)
    held = lev(seg(0.3, 0.7))
    speak = float(np.median([lev(seg(s + 0.015, s + 0.06)) - held for s in starts]))
    h = int(0.005 * fs)
    click = max(lev(x[int((t0 + s) * fs) + k * h:int((t0 + s) * fs) + (k + 1) * h]) - held for s in starts for k in range(3))
    return air_attack, air_steady, speak, click


def judge(organ, only=None, env=None, jobs=3):
    """Each stop on each key, jobs renders at once (one thread each); the rows in the stops' order."""
    st = stops()
    todo = [(tok, info, key) for tok, info in st.items()
            if tok.startswith('j_') == (organ == 'janakkala') and (not only or tok in only) for key in keys(info['div'])]
    with tempfile.TemporaryDirectory() as d:
        def one(t):
            tok, info, key = t
            wav = os.path.join(d, f'{tok}_{key}.wav')
            e = dict(os.environ, PJ_ORGAN_STOPS=tok, PJ_THREADS='1', **EXACT, **(env or {}))
            r = subprocess.run([BIN, '-inst', 'organ', '-organ', organ, '-seq', seq(key), '-o', wav],
                               capture_output=True, text=True, env=e, cwd=ROOT)
            if r.returncode or not os.path.exists(wav):
                return (organ, tok, key, None, None, None, None)
            row = (organ, tok, key) + measure(wav, key, info['lo'])
            os.remove(wav)
            return row
        with ThreadPoolExecutor(jobs) as pool:
            return list(pool.map(one, todo))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--organ', default='both')
    ap.add_argument('--stops')
    ap.add_argument('--out')
    a = ap.parse_args()
    only = set(a.stops.split(',')) if a.stops else None
    rows = []
    for organ in (('large', 'janakkala') if a.organ == 'both' else (a.organ,)):
        for r in judge(organ, only):
            rows.append(r)
            print('%-10s %-20s %3d ' % r[:3] + ('  air_attack %6.1f  air_steady %6.1f  speak %6.1f  click %6.1f' % r[3:]
                                                    if r[3] is not None else '  (no sound)'), flush=True)
    if a.out:
        with open(a.out, 'w') as f:
            f.write('organ\tstop\tkey\tair_attack\tair_steady\tspeak\tclick\n')
            for r in rows:
                f.write('\t'.join(str(v if not isinstance(v, float) else round(v, 2)) for v in r) + '\n')


if __name__ == '__main__':
    main()
