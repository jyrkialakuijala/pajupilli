"""The body's resonances, measured from pajupilli's test click and undone one by one.

A resonance standing proud of the body's smooth response is, near its frequency, a peaking filter: a boost of G dB
over a bandwidth f0 / Q (RBJ's definition: Q from the width at half the boost in dB). Its exact inverse is the same
peaking filter cutting G dB: minimum phase, causal, and it undoes the ring too (the ring time Q / (pi f0) grows with
the wave length; the CLAUDE.md rule). Undoing only a fraction of G is the conservative step, and the learned gain
(learned.py) then takes what is left.

  python3 modal.py measure     the resonances from work/click/NAME_b{0,1}.wav -> work/click/modal.json
  python3 modal.py bench [N] [V,..]  zr on the judged pieces (N processes); V: learned, body, m:F (F of the
                               resonances undone), g:F (guided), mL:F, gL:F (then the learned gain)

Measuring: H = Y X* / (|X|^2 + eps), its level in dB against a baseline (the running median over a third of an
octave: the body's broad colour, left to the learned gain), peaks over PROM dB above it from FMIN to FMAX, each one's
Q from where it falls to half its prominence; peaks with Q over QMAX are the strings', not the box's, and left out.
"""
import os, sys, json
import numpy as np
from scipy.signal import find_peaks, sosfilt

HERE = os.path.dirname(os.path.abspath(__file__))
CLICK = HERE + '/work/click/'
FS = 48000
FMIN, FMAX = 90.0, 6000.0     # (under 90 Hz the box does not resonate: README, "rings up slower")
PROM = 4.0                    # (dB over the baseline)
QMAX = 150.0
QMIN = 2.0
SKIRT = 6.0
LOCAL = 3.0                   # (dB a peak stands over its own surroundings)
BASE_OCT = 2 / 3
# kaikukoppa's corpus names -> pajupilli's instrument names (the click renders)
CLICKNAME = dict(violin='violin', viola='viola', cello='cello', contrabass='contrabass', piano='grand-piano',
                 nylon='nylon-guitar', steel='steel-guitar', harp='harp', harpsichord='harpsichord',
                 dulcimer='dulcimer', koto='koto', banjo='banjo')


def transfer(x, y, eps=1e-6):
    """x the input, y the output (1-d, one length): frequencies and the regularized H = Y X* / (|X|^2 + eps max)."""
    X = np.fft.rfft(x); Y = np.fft.rfft(y)
    P = np.abs(X) ** 2
    return np.fft.rfftfreq(len(x), 1 / FS), Y * X.conj() / (P + eps * P.max() + 1e-300)


def smooth_power(f, P, q=600.0):
    """|H|^2 averaged over f / q around each frequency (constant Q, finer than any resonance kept): the click's
    noise and the bins' ripple taken off before the peaks are looked for."""
    cs = np.concatenate([[0.0], np.cumsum(P)])
    df = f[1] - f[0]
    half = np.maximum(0.5 * f / q / df, 0.5)
    lo = np.clip(np.floor(np.arange(len(f)) - half).astype(int), 0, len(f) - 1)
    hi = np.clip(np.ceil(np.arange(len(f)) + half).astype(int) + 1, 1, len(f))
    return (cs[hi] - cs[lo]) / (hi - lo)


def baseline(f, A, width_oct=None, step_oct=1 / 96, rounds=6, clip=0.5, below=3.0):
    """The body's smooth response under A (dB): at each frequency a straight line in log frequency fitted over
    width_oct octaves around it, fitted again without the points over clip dB above the last fit or below dB under
    it (rounds times): a resonance's own skirt does not lift it, a notch does not pull it down, on a tilt too (a
    running median would be lifted: on a slope the middle ranks are the window's centre, where the resonance is).
    A is taken as power-smoothed over a twelfth of an octave first (a notch's dB depth is not the body's level)."""
    width_oct = BASE_OCT if width_oct is None else width_oct
    ok = f > 0
    lf = np.log2(f[ok])
    grid = np.arange(lf[0], lf[-1] + step_oct, step_oct)
    Pg = np.interp(grid, lf, 10 ** (A[ok] / 10))
    k = max(1, int(round(1 / 12 / step_oct)))
    Ag = 10 * np.log10(np.convolve(np.pad(Pg, k, mode='edge'), np.ones(2 * k + 1) / (2 * k + 1), 'valid') + 1e-30)
    h = max(1, int(round(width_oct / step_oct / 2)))
    x = np.arange(-h, h + 1, dtype=float)
    # (beyond the ends: the line continued, mirrored about the end point)
    pad = np.concatenate([2 * Ag[0] - Ag[h:0:-1], Ag, 2 * Ag[-1] - Ag[-2:-h - 2:-1]])
    V = np.lib.stride_tricks.sliding_window_view(pad, 2 * h + 1)
    W = np.ones_like(V)
    for _ in range(rounds + 1):
        sw = W.sum(1); sx = W @ x; sxx = W @ (x * x); sv = (W * V).sum(1); sxv = (W * V) @ x
        det = sw * sxx - sx * sx
        a = (sxx * sv - sx * sxv) / np.where(det > 0, det, 1)
        b = (sw * sxv - sx * sv) / np.where(det > 0, det, 1)
        Bg = np.where(det > 0, a, sv / np.maximum(sw, 1))
        L = Bg[:, None] + b[:, None] * x[None]
        W = ((V <= L + clip) & (V >= L - below)).astype(float)
    out = np.empty_like(A)
    out[ok] = np.interp(lf, grid, Bg); out[~ok] = Bg[0]
    return out


def find_modes(f, H, fmin=FMIN, fmax=FMAX, prom=PROM, qmin=QMIN, qmax=QMAX):
    """The resonances of H: list of dict(f, q, gain) (gain: dB over the baseline), strongest first; a peak inside a
    stronger one's band (f0 / q around it) is its ripple, not its own resonance."""
    A = 10 * np.log10(smooth_power(f, np.abs(H) ** 2) + 1e-40)
    R = A - baseline(f, A)
    band = (f >= fmin) & (f <= fmax)
    pk, pr = find_peaks(np.where(band, R, -400.0), height=prom, prominence=LOCAL, width=0, rel_height=0.5)
    cand = []
    for k, wl in zip(pk, pr['widths']):
        # (the width at half its own prominence: a narrow tooth of ripple on a broad resonance is not a resonance)
        if f[k] / max(wl * (f[1] - f[0]), 1e-9) > qmax: continue
        g = R[k]; half = g / 2
        l = k
        while l > 0 and R[l] > half: l -= 1
        r = k
        while r < len(R) - 1 and R[r] > half: r += 1
        if l == 0 or r == len(R) - 1: continue
        fl = np.interp(half, [R[l], R[l + 1]], [f[l], f[l + 1]])
        fr = np.interp(half, [R[r], R[r - 1]], [f[r], f[r - 1]])
        # (the peak's frequency between bins: a parabola through the three around it)
        a, b, c = R[k - 1], R[k], R[k + 1]
        d = 0.5 * (a - c) / (a - 2 * b + c) if (a - 2 * b + c) < 0 else 0.0
        f0 = f[k] + d * (f[1] - f[0])
        if fr <= fl: continue
        cand.append(dict(f=float(f0), q=float(f0 / (fr - fl)), gain=float(g), lo=float(fl), hi=float(fr)))
    out = []
    for m in sorted(cand, key=lambda m: -m['gain']):
        # (inside a stronger one's half-gain band: its ripple; within f0 / q of it and SKIRT dB weaker: its skirt's
        # noise; two near resonances of like strength, like the violin's 292 and 303 Hz, both kept)
        if any(o['lo'] <= m['f'] <= o['hi'] or (abs(m['f'] - o['f']) < o['f'] / o['q'] and o['gain'] - m['gain'] > SKIRT)
               for o in out): continue
        out.append(m)
    return [dict(f=m['f'], q=m['q'], gain=m['gain']) for m in out if qmin <= m['q'] <= qmax]


def peaking(f0, q, gain_db, fs=FS):
    """RBJ's peaking filter as one sos row: gain_db at f0, bandwidth f0 / q at half that gain in dB."""
    A = 10 ** (gain_db / 40); w = 2 * np.pi * f0 / fs; al = np.sin(w) / (2 * q); c = np.cos(w)
    b = np.array([1 + al * A, -2 * c, 1 - al * A]); a = np.array([1 + al / A, -2 * c, 1 - al / A])
    return np.concatenate([b / a[0], a / a[0]])


def undo_sos(modes, frac=0.5, maxcut=12.0, n=None, fs=FS):
    """The cuts undoing frac of each resonance (at most maxcut dB; the n strongest): an sos array (k, 6)."""
    ms = sorted(modes, key=lambda m: -m['gain'])[:n]
    rows = [peaking(m['f'], m['q'], -min(maxcut, frac * m['gain']), fs) for m in ms if m['f'] < 0.45 * fs]
    return np.array(rows) if rows else np.zeros((0, 6))


def apply_sos(sos, x):
    """Causal filtering along time (axis 0), any number of channels."""
    if len(sos) == 0: return np.array(x, dtype=float, copy=True)
    return sosfilt(sos, x, axis=0)


def onsets_hf(x, fs=FS, fc=2000.0, rise=6.0, floor=50.0, gap=0.03):
    """Note starts from the high band, whose sound starts sharply (the low band's resonances ring up slowly and
    blur it): over fc, the level in 2 ms frames, rising by over rise dB within 4 ms, within floor dB of the loudest,
    the steepest point of each rise, at least gap s apart. Returns sample positions (the rise's start)."""
    from scipy.signal import butter
    m = x.mean(1) if x.ndim == 2 else x
    e = sosfilt(butter(4, fc, 'highpass', fs=fs, output='sos'), m) ** 2
    hop = int(fs * 0.001); n = len(e) // hop
    if n < 8: return np.zeros(0, int)
    L = 10 * np.log10(np.convolve(e[:n * hop].reshape(n, hop).mean(1), np.ones(2) / 2, 'same') + 1e-20)
    d = L[4:] - L[:-4]
    ok = (d > rise) & (L[4:] > L.max() - floor)
    pk, _ = find_peaks(np.where(ok, d, 0), height=rise, distance=max(1, int(gap * 1000)))
    return (pk * hop).astype(int)


def ramp(n, onsets, tau, fs=FS):
    """The undo's weight in time for a resonance ringing up with time tau (s): 0 at each note start, then
    1 - exp(-t / tau) as the resonance builds up (undoing it any sooner divides by its build-up, near zero: unstable);
    1 before the first start."""
    w = np.ones(n)
    on = sorted(int(o) for o in onsets if 0 <= o < n)
    for i, o in enumerate(on):
        e = on[i + 1] if i + 1 < len(on) else n
        w[o:e] = 1 - np.exp(-np.arange(e - o) / (tau * fs))
    return w


def undo_guided(x, ms, onsets, frac=0.5, maxcut=12.0, slow=1.0, fs=FS):
    """undo with each resonance's cut faded in after each note start over its own ring-up time slow Q / (pi f0):
    the cut filter runs throughout; only its effect is weighted."""
    y = np.array(x, dtype=float, copy=True)
    for m in ms:
        if m['f'] >= 0.45 * fs: continue
        s = peaking(m['f'], m['q'], -min(maxcut, frac * m['gain']), fs)[None]
        w = ramp(len(y), onsets, slow * m['q'] / (np.pi * m['f']), fs)
        c = sosfilt(s, y, axis=0)
        y = y + (w[:, None] if y.ndim == 2 else w) * (c - y)
    return y


_MODES = None


def modes(inst, path=None):
    """The measured resonances of a kaikukoppa instrument (corpus name or pajupilli name); [] if none measured."""
    global _MODES
    if _MODES is None or path is not None:
        p = path or CLICK + 'modal.json'
        _MODES = json.load(open(p)) if os.path.exists(p) else {}
    return _MODES.get(CLICKNAME.get(inst, inst), [])


def undo(x, inst, frac=0.5, maxcut=12.0, n=None, guided=True, slow=1.0):
    """The body sound x (n, 2) with frac of its instrument's measured resonances undone (guided: faded in after
    each note start the high band shows)."""
    ms = sorted(modes(inst), key=lambda m: -m['gain'])[:n]
    if guided: return undo_guided(x, ms, onsets_hf(x), frac, maxcut, slow)
    return apply_sos(undo_sos(ms, frac, maxcut), x)


def measure(names=None):
    from scipy.io import wavfile
    out = {}
    for name in names or sorted(set(CLICKNAME.values())):
        if not os.path.exists(CLICK + name + '_b0.wav'): continue
        _, y = wavfile.read(CLICK + name + '_b0.wav'); _, x = wavfile.read(CLICK + name + '_b1.wav')
        f, H = transfer(x.astype(float), y.astype(float))
        out[name] = find_modes(f, H)
        print('%-13s %2d resonances: %s' % (name, len(out[name]), ' '.join('%.0f/Q%.0f/%+.1f' % (m['f'], m['q'], m['gain']) for m in out[name][:8])))
    json.dump(out, open(CLICK + 'modal.json', 'w'), indent=1)


def _bench_one(job):
    import bench, judge, learned
    inst, p, v = job
    b, s = bench.pair(inst, p); s = judge.mono(s)
    if v == 'learned': y = learned.apply(b, inst)
    elif v == 'body': y = b
    else:   # (KIND:FRAC; KIND m plain, g guided; mL, gL then the learned gain)
        kind, frac = v.split(':'); x = undo(b, inst, float(frac), guided=kind.startswith('g'))
        y = learned.apply(x, inst) if kind.endswith('L') else x
    return inst, v, judge.zdist(s, judge.level_to(s, judge.mono(y))) / judge.zdist(s, judge.level_to(s, judge.mono(b)))


VARIANT = r'^(learned|body|[mg]L?:[0-9.]+)$'


def run_bench(variants, procs=3):
    import re, corpus, bench, collections
    bad = [v for v in variants if not re.match(VARIANT, v)]
    if bad: raise SystemExit('unknown variants %s (learned, body, m:F, g:F, mL:F, gL:F)' % bad)
    jobs = [(i, p, v) for i in corpus.INST for p, st in corpus.pieces(i).items() if st == 'judge' and bench.have(i, p) for v in variants]
    sys.path.insert(0, HERE + '/../progress'); import progress

    def partial(done):   # (each variant's mean zr over the pieces done so far)
        return '  '.join('%s %.3f' % (v, np.mean([r[2] for r in done.values() if r[1] == v]))
                         for v in variants if any(r[1] == v for r in done.values()))
    d = collections.defaultdict(list)
    for i, v, z in progress.pmap(_bench_one, jobs, procs, label='modal-bench', partial=partial):
        d[(i, v)].append(z)
    print('%-12s' % '' + ''.join('%10s' % v for v in variants))
    for i in corpus.INST: print('%-12s' % i + ''.join('%10.3f' % np.mean(d[(i, v)]) for v in variants))
    print('%-12s' % 'mean' + ''.join('%10.3f' % np.mean([np.mean(d[(i, v)]) for i in corpus.INST]) for v in variants), flush=True)
    return d


if __name__ == '__main__':
    if sys.argv[1] == 'measure': measure()
    elif sys.argv[1] == 'bench':
        vs = sys.argv[3].split(',') if len(sys.argv) > 3 else ['learned', 'm:0.5', 'mL:0.5', 'mL:1']
        run_bench(vs, int(sys.argv[2]) if len(sys.argv) > 2 else 3)
