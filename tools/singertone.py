#!/usr/bin/env python3
"""singertone.py: how much of a musical instrument a sung line is, measured on the singer alone.

  tools/singertone.py --bin ./pajupilli [--until S] [--csv FILE] [--label NAME] SCORE [SCORE ...] [-- ENV=VAL ...]

Renders the first --until seconds of each score (MusicXML or MIDI with a sung part) with PJ_SINGER_DUMP (the singer
before the hall, mono 48 kHz floats) and PJ_SINGER_LANDMARKS (each note's vowel in seconds and its key), and measures
on every vowel's inside what tells a tone from a croak (the owner, 2026-12-18: "more like a musical instrument than a
crow"):

  pitch   the median pitch against the key, cents (octave folded: the part may be moved by octaves)
  wander  the pitch's movement that is not vibrato: rms of the track after a 4-8 Hz band is taken out, cents
  jitter  period to period, % (the track at 2 ms hops, second difference)
  shimmer cycle energy to cycle energy, dB
  hnr     harmonics to noise, dB (the autocorrelation at one period)
  sub     the subharmonic: the autocorrelation at two periods over that at one, in dB of the missing part
  ring    the singer's formant: 2.2-3.6 kHz over 0.1-2 kHz, dB
  hf      noise up high: 5-10 kHz over 0.1-2 kHz, dB
  crest   the level's steadiness inside the vowel: rms of the 20 ms level track, dB

and pools each over the notes by a 3-norm of its badness (between the mean and the worst note), with the count of
notes that are plainly bad (off pitch by over 50 c, hnr under 10 dB, a subharmonic). One line of progress per score.
"""
import argparse, os, re, subprocess, sys, tempfile, time
import numpy as np

FS = 48000


def landmarks(stderr):
    out, pending = [], None
    for ln in stderr.splitlines():
        m = re.search(r'landmark\s+\d+\s+([\d.]+)\s+([\d.]+)\s+cons\s+[-+\d.]+\s+vowel\s+([-+\d.]+)\s+vend\s+([-+\d.]+)\s+wend\s+[-+\d.]+\s+\S+\s+(\S+)', ln)
        if m:
            on, off, vo, ve, txt = float(m.group(1)), float(m.group(2)), float(m.group(3)), float(m.group(4)), m.group(5)
            pending = (on + vo / 1000.0, off + ve / 1000.0, txt)
            continue
        k = re.search(r'landkey\s+\d+\s+([\d.]+)\s+(\d+)', ln)
        if k and pending is not None:
            out.append((pending[0], pending[1], int(k.group(2)), pending[2]))
            pending = None
    return out


def period_track(x, f_lo, f_hi, hop):
    """(times, f0, r1, r2) by normalised autocorrelation in windows of four longest periods; the shortest lag within
    0.9 of the best (no octave-down picks), refined by a parabola."""
    lo, hi = int(FS / f_hi), int(FS / f_lo) + 2
    win = 4 * hi
    f0s, r1s, r2s = [], [], []
    for a in range(0, len(x) - win - 2 * hi, hop):
        s = x[a:a + win + 2 * hi]
        ref = s[:win]
        e0 = float(ref @ ref) + 1e-20
        lags = np.arange(lo, 2 * hi)
        r = np.array([float(ref @ s[l:l + win]) / np.sqrt(e0 * (float(s[l:l + win] @ s[l:l + win]) + 1e-20)) for l in lags])
        seg = r[:hi - lo]
        best = seg.max()
        i = int(np.argmax(seg >= 0.9 * best))
        while i + 1 < len(seg) and seg[i + 1] > seg[i]:
            i += 1
        d = 0.0
        if 0 < i < len(seg) - 1:
            den = seg[i - 1] - 2 * seg[i] + seg[i + 1]
            d = 0.5 * (seg[i - 1] - seg[i + 1]) / den if den < 0 else 0.0
        lag = lags[i] + d
        f0s.append(FS / lag)
        r1s.append(seg[i])
        j = int(round(2 * lag)) - lo
        r2s.append(r[j] if 0 <= j < len(r) else seg[i])
    return np.array(f0s), np.array(r1s), np.array(r2s)


def band_db(x, lo, hi, ref_lo=100.0, ref_hi=2000.0):
    sp = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2
    f = np.fft.rfftfreq(len(x), 1 / FS)
    num = sp[(f >= lo) & (f < hi)].sum() + 1e-30
    den = sp[(f >= ref_lo) & (f < ref_hi)].sum() + 1e-30
    return 10 * np.log10(num / den)


def measure_note(sig, vs, ve, key):
    a, b = int((vs + 0.12) * FS), int((ve - 0.08) * FS)
    if b - a < int(0.12 * FS) or b > len(sig):
        return None
    x = sig[a:b].astype(float)
    if np.sqrt(np.mean(x ** 2)) < 1e-5:
        return dict(silent=1)
    target = 440.0 * 2 ** ((key - 69) / 12)
    hop = FS // 500
    f0, r1, r2 = period_track(x, target / 2.6, target * 2.6, hop)
    if len(f0) < 8:
        return None
    cents = 1200 * np.log2(f0 / target)
    med = float(np.median(cents))
    fold = 1200 * round(med / 1200)  # (the part moved by octaves)
    pitch = med - fold
    c = cents - np.median(cents)
    # vibrato out: a 4-8 Hz band of the track, by the FFT of the track (500 Hz rate)
    n = len(c)
    C = np.fft.rfft(c * np.hanning(n))
    fr = np.fft.rfftfreq(n, 1 / 500.0)
    vib = np.sqrt((np.abs(C[(fr >= 4) & (fr <= 8)]) ** 2).sum() / (np.abs(C) ** 2).sum() + 1e-12)
    cc = np.fft.rfft(c)
    cc[(fr >= 4) & (fr <= 8)] = 0
    cc[fr < 1.0] = 0  # (a slow glide or a hairpin's drift is the singer's line, not roughness)
    wander = float(np.sqrt(np.mean(np.fft.irfft(cc, n) ** 2)))
    per = 1.0 / f0
    jitter = float(100 * np.mean(np.abs(np.diff(per, 2))) / (2 * np.mean(per)))
    # shimmer: the energy of successive periods
    T = int(round(FS / np.median(f0)))
    k = (len(x) // T)
    e = np.array([np.sqrt(np.mean(x[i * T:(i + 1) * T] ** 2)) for i in range(k)]) + 1e-12
    ldb = 20 * np.log10(e)
    shimmer = float(np.mean(np.abs(np.diff(ldb, 2))) / 2) if k > 4 else 0.0
    r = float(np.clip(np.median(r1), 1e-6, 1 - 1e-6))
    hnr = 10 * np.log10(r / (1 - r))
    sub = float(np.median(r1) - np.median(r2))  # (r at 2T under r at T: a subharmonic makes r(2T) > r(T), negative)
    lv = np.array([np.sqrt(np.mean(x[i:i + 960] ** 2)) for i in range(0, len(x) - 960, 480)]) + 1e-12
    crest = float(np.std(20 * np.log10(lv)))
    return dict(pitch=pitch, wander=wander, jitter=jitter, shimmer=shimmer, hnr=hnr, sub=sub,
                ring=band_db(x, 2200, 3600), hf=band_db(x, 5000, 10000), crest=crest, vib=float(vib), octave=fold / 1200)


def norm3(v):
    v = np.asarray(v, float)
    return float(np.mean(np.abs(v) ** 3) ** (1 / 3)) if len(v) else 0.0


def run(binary, score, until, env_extra):
    with tempfile.TemporaryDirectory() as d:
        dump, wav = os.path.join(d, 's.f32'), os.path.join(d, 's.wav')
        env = dict(os.environ, PJ_SINGER_DUMP=dump, PJ_SINGER_LANDMARKS='1', PJ_PLAY_UNTIL=str(until), PJ_THREADS='2', **env_extra)
        r = subprocess.run(['nice', '-n', '19', binary, '-play', score, '-o', wav], env=env, capture_output=True, text=True)
        sig = np.fromfile(dump, dtype=np.float32) if os.path.exists(dump) else np.zeros(1, np.float32)
    return r.returncode, landmarks(r.stderr), sig


def main():
    argv = sys.argv[1:]
    env_extra = {}
    if '--' in argv:
        i = argv.index('--')
        env_extra = dict(a.split('=', 1) for a in argv[i + 1:])
        argv = argv[:i]
    ap = argparse.ArgumentParser()
    ap.add_argument('--bin', default='./pajupilli')
    ap.add_argument('--until', type=float, default=40.0)
    ap.add_argument('--csv')
    ap.add_argument('--label', default='')
    ap.add_argument('scores', nargs='+')
    a = ap.parse_args(argv)
    t0 = time.time()
    rows = []
    for i, score in enumerate(a.scores):
        rc, notes, sig = run(a.bin, score, a.until, env_extra)
        got = 0
        for vs, ve, key, txt in notes:
            m = measure_note(sig, vs, ve, key)
            if m is None:
                continue
            m.update(score=os.path.basename(os.path.dirname(score)) or os.path.basename(score), t=vs, key=key, txt=txt)
            rows.append(m)
            got += 1
        el = time.time() - t0
        print(f'  [{i + 1}/{len(a.scores)}] {os.path.basename(score)}: rc {rc}, {len(notes)} notes, {got} measured; {el:.0f} s spent, '
              f'about {el / (i + 1) * (len(a.scores) - i - 1):.0f} s left', file=sys.stderr, flush=True)
    good = [r for r in rows if 'silent' not in r]
    silent = len(rows) - len(good)
    if not good:
        print('no notes measured')
        return 1
    g = lambda k: np.array([r[k] for r in good])
    bad_pitch = int((np.abs(g('pitch')) > 50).sum())
    bad_hnr = int((g('hnr') < 10).sum())
    bad_sub = int((g('sub') < -0.02).sum())
    out = dict(
        notes=len(good), silent=silent,
        pitch=norm3(g('pitch')), wander=norm3(g('wander')), jitter=norm3(g('jitter')), shimmer=norm3(g('shimmer')),
        hnr=float(np.mean(g('hnr'))), hnr_low=float(np.percentile(g('hnr'), 10)),
        ring=float(np.mean(g('ring'))), hf=float(np.mean(g('hf'))), crest=norm3(g('crest')),
        bad_pitch=bad_pitch, bad_hnr=bad_hnr, bad_sub=bad_sub)
    lab = (a.label or ' '.join(f'{k}={v}' for k, v in env_extra.items()) or 'default')
    print(f'{lab}: {out["notes"]} notes ({silent} silent) | pitch {out["pitch"]:.1f} c (bad {bad_pitch}) | wander {out["wander"]:.1f} c | '
          f'jitter {out["jitter"]:.2f} % | shimmer {out["shimmer"]:.2f} dB | hnr {out["hnr"]:.1f} dB (10 %: {out["hnr_low"]:.1f}; bad {bad_hnr}) | '
          f'sub {bad_sub} | ring {out["ring"]:.1f} dB | hf {out["hf"]:.1f} dB | level {out["crest"]:.2f} dB', flush=True)
    if a.csv:
        keys = ['score', 't', 'key', 'txt', 'octave', 'pitch', 'wander', 'vib', 'jitter', 'shimmer', 'hnr', 'sub', 'ring', 'hf', 'crest']
        with open(a.csv, 'w') as f:
            f.write(','.join(keys) + '\n')
            for r in good:
                f.write(','.join(f'{r[k]:.3f}' if isinstance(r[k], float) else str(r[k]) for k in keys) + '\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
