"""mankeli: a sound split into its vibrato and its 'sound' (the mangle: the waves pressed flat).

  split(x) -> sound, vib       x: (n, 2) at 48 kHz, one voice (a solo line)
  rebuild(sound, vib) -> x     the vibrato put back (the split's check: rebuild(split(x)) ~ x)

vib holds what was taken out:
  cents   the vibrato, cents about each note's centre, a value per HOP (5 ms); 0 where no note sounds
  centre  each note's centre (cents re A4), the pitch line the sound keeps; nan unvoiced
  am      the vibrato's loudness and colour, dB per band (sixth octaves) and frame (only with am=True)

How:
 1. The pitch, a value per 5 ms (track): a harmonic sum over a 5-cent grid for the coarse pitch (the subharmonic's
    shadow subtracted), then each of the first harmonics' instantaneous frequency (the phase's advance over one
    sample) weighted by its power: a precise f0.
 2. The centre (centre): a running median over 0.2 s (it keeps a note's steps), then the remainder's mean over one
    local vibrato period (its rate from the remainder's autocorrelation): a whole period's mean takes a periodic
    vibrato off exactly, whatever its shape. Notes: runs of voiced frames without a step of 50 cents in the median.
 3. The pitch flattened by warping time: the output at t reads the input at tau(t), dtau/dt = 2^(-cents/1200), so
    each partial keeps its own ratio to f0 and the noise and the attack's shape go along. Per note the warp is
    normalised so its total length is the note's: no time is gained or lost across a note (pajupilli's waveform
    rule). Reading: 8x upsampled, cubic.
 4. (am=True) The vibrato's loudness and colour: in the warped sound, each band's level over the frames, less its
    mean over one vibrato period, taken off where the note has vibrato (its depth over 3 cents).
"""
import numpy as np
from scipy.signal import stft, istft, resample_poly
from scipy.ndimage import median_filter, uniform_filter1d

FS = 48000
HOP = 240                                   # 5 ms
NFFT = 4096
A4 = 440.0


def mono(x): return x.mean(1) if x.ndim == 2 else x


# ---- 1. the pitch -------------------------------------------------------------------------------------------------

HINT = None      # (Hz per frame, nan where unknown: the written pitch; the coarse pitch searched within HINTC of it)
HINTC = 150.0


def track(x, fmin=35.0, fmax=2200.0, nharm=8):
    """f0 (Hz) per HOP, nan unvoiced; and the voiced frames."""
    m = mono(x)
    win = np.hanning(NFFT)
    pad = np.concatenate([np.zeros(NFFT // 2), m, np.zeros(NFFT // 2 + HOP + 1)])
    T = (len(m) + HOP - 1) // HOP
    idx = np.arange(T)[:, None] * HOP + np.arange(NFFT)[None]
    X0 = np.fft.rfft(pad[idx] * win, axis=1)
    X1 = np.fft.rfft(pad[idx + 1] * win, axis=1)
    P = np.abs(X0) ** 2
    fbin = np.arange(P.shape[1]) * FS / NFFT
    # instantaneous frequency per bin: the phase's advance over one sample
    IF = np.angle(X1 * np.conj(X0)) * FS / (2 * np.pi)
    IF = np.where(IF < 0, IF + FS, IF)
    # coarse: harmonic sum of compressed magnitude, minus the half-harmonics (the octave below's shadow)
    A = np.sqrt(np.sqrt(P))
    cand = fmin * 2 ** (np.arange(0, 1200 * np.log2(fmax / fmin), 5) / 1200)
    S = np.zeros((T, len(cand)))
    for h in range(1, nharm + 1):
        bi = np.clip(np.round(h * cand * NFFT / FS).astype(int), 0, P.shape[1] - 1)
        hi = np.clip(np.round((h - 0.5) * cand * NFFT / FS).astype(int), 0, P.shape[1] - 1)
        Amax = np.maximum(A[:, bi], np.maximum(A[:, np.maximum(bi - 1, 0)], A[:, np.minimum(bi + 1, P.shape[1] - 1)]))
        S += (Amax - 0.5 * A[:, hi]) / h ** 0.3
    if HINT is not None:   # (the written pitch known: only candidates near it)
        h = np.full(T, np.nan); n = min(T, len(HINT)); h[:n] = HINT[:n]
        known = np.isfinite(h)
        dc = np.abs(1200 * np.log2(cand[None] / np.where(known, h, 1.0)[:, None]))
        S = np.where(known[:, None] & (dc > HINTC), -np.inf, S)
    best = np.argmax(S, 1)
    f0c = cand[best]
    # voicing: frame level within 45 dB of the loudest, and the harmonic sum standing out
    lev = 10 * np.log10(P.sum(1) + 1e-20)
    voiced = (lev > lev.max() - 45)
    # fine: the harmonics' instantaneous frequencies near h f0c (the strongest bin within 1.5 %), each weighted by
    # its power, those more than 3 % off h f0c left out
    num = np.zeros(T); den = np.zeros(T); F = P.shape[1]; ar = np.arange(T)[:, None]
    for h in range(1, nharm + 1):
        c = h * f0c * NFFT / FS
        w = int(np.ceil(0.015 * c.max())) + 1
        k = np.round(c).astype(int)[:, None] + np.arange(-w, w + 1)[None]
        inside = (np.abs(k - c[:, None]) <= 0.015 * c[:, None] + 1) & (k > 0) & (k < F - 1)
        kk = np.clip(k, 0, F - 1)
        pw = np.where(inside, P[ar, kk], -1)
        j = np.argmax(pw, 1)
        kb = kk[np.arange(T), j]; wb = P[np.arange(T), kb]; fi = IF[np.arange(T), kb] / h
        use = (np.abs(fi - f0c) < 0.03 * f0c) & (pw[np.arange(T), j] >= 0)
        num += np.where(use, wb * fi, 0); den += np.where(use, wb, 0)
    f0 = np.where(voiced & (den > 0), num / np.maximum(den, 1e-30), np.nan)
    return f0, voiced


# ---- 2. the centre ------------------------------------------------------------------------------------------------

MINAC = 0.4      # (a vibrato: the remainder's autocorrelation at its period at least this share of its power)
MINDEPTH = 2.0   # (and its rms over the period at least this many cents)
LOWPASS = 14.0   # (the vibrato curve low-passed, Hz: the tracker's jitter is not vibrato)
OUTLIER = 80.0   # (a frame this many cents off the note's median is the tracker's slip, read from its neighbours)


def _rate(r, valid, t0, half=60):
    """The local vibrato period in frames from the remainder's autocorrelation over +-0.3 s."""
    a, b = max(0, t0 - half), min(len(r), t0 + half)
    seg = np.where(valid[a:b], r[a:b], 0.0)
    if (valid[a:b]).sum() < 40: return None
    seg = seg - seg[valid[a:b]].mean() * valid[a:b]
    ac = np.correlate(seg, seg, 'full')[len(seg) - 1:]
    lo, hi = int(FS / HOP / 9), int(FS / HOP / 3.5)          # 3.5 .. 9 Hz
    if hi >= len(ac) or ac[0] <= 0: return None
    k = lo + int(np.argmax(ac[lo:hi]))
    if ac[k] < MINAC * ac[0]: return None
    return k


TRACKER = 'wheel'   # ('wheel': vibfit, one wheel across the notes; 'ac': each note alone, by autocorrelation)
OWNEV = 0.5         # (wheel: a note's own frames must have this share of their wobble explained by the wheel)
WHEELSCORE = 0.4    # (wheel: and the wheel across the notes this share of the remainder there)
OWNSOLO = 0.65      # (wheel: a note whose own frames the wheel's phase explains this well counts though the wheel is weak
                    # across its neighbours: a short note, a bowed vibrato started anew with the stroke)
SHORTMED = 120      # (wheel: notes under this many frames get one centre, not the running median)
SOLO_INSTS = ('violin', 'viola', 'cello')   # (OWNSOLO's and GLIDE's: a bowed vibrato started anew with the stroke, a
                    # finger's slide; elsewhere they let wrong vibrato on (a trumpet's short note, the double bass's plain
                    # notes): bench 2026-12-12)
GLIDEEND = 8        # (wheel: frames cut before the slide out of a note leaves GLIDE: it starts inside it)
GLIDEHOLD = 8       # (wheel: frames the pitch must stay within GLIDE for the slide to have ended)
GLIDE = 40.0        # (wheel: a slide into or out of a note, cents off the note's median, kept out of the fit; 0: off)
OPENEV = 0.6        # (wheel: on a bowed instrument's open string's pitch, this share, and twice MINDEPTH)
OPEN = {'violin': (55, 62, 69, 76), 'viola': (48, 55, 62, 69), 'cello': (36, 43, 50, 57),
        'contrabass': (28, 33, 38, 43)}
INST = None         # (the instrument, as nuotintaja names it: its open strings)


# (the tracker by family where the instrument is known: the flutes' and reeds' vibrato is mostly loudness, its pitch
# 1-3 cents, and each note's own autocorrelation reads it more safely; 2026-12-12 bench all_ac / all_wheel)
BY_FAMILY = {'flute': 'ac', 'oboe': 'ac', 'clarinet': 'ac', 'altosax': 'ac', 'recorder': 'ac', 'bassoon': 'ac'}


def centre(f0, voiced):
    """Each frame's note centre (cents re A4, nan unvoiced), vibrato cents, the notes (start, end) and the period
    per frame."""
    if BY_FAMILY.get(INST, TRACKER) == 'wheel': return centre_wheel(f0, voiced)
    T = len(f0)
    ok = voiced & np.isfinite(f0)
    c = np.where(ok, 1200 * np.log2(np.where(ok, f0, A4) / A4), np.nan)
    # notes: runs of ok frames, cut where the rough centre steps by 50 cents
    med = median_filter(np.where(ok, c, np.interp(np.arange(T), np.flatnonzero(ok), c[ok]) if ok.any() else 0), 41, mode='nearest')
    notes, s = [], None
    for t in range(T):
        if ok[t] and s is not None and abs(med[t] - med[t - 1]) > 50: notes.append((s, t)); s = t
        elif ok[t] and s is None: s = t
        elif not ok[t] and s is not None: notes.append((s, t)); s = None
    if s is not None: notes.append((s, T))
    notes = [(a, b) for a, b in notes if b - a >= 8]
    cen = np.full(T, np.nan); vib = np.zeros(T); per = np.zeros(T)
    from scipy.signal import butter, filtfilt
    bl, al = butter(2, LOWPASS / (FS / HOP / 2))
    for a, b in notes:
        seg = c[a:b]; mseg = med[a:b]
        good = np.isfinite(seg) & (np.abs(seg - mseg) < OUTLIER)
        if good.sum() < 8: continue
        seg = np.interp(np.arange(b - a), np.flatnonzero(good), seg[good])
        if b - a > 15: seg = filtfilt(bl, al, seg, padlen=min(12, b - a - 2))
        r = seg - mseg
        cc = mseg.copy()
        # the remainder's mean over one local period, the period re-read every 50 ms
        p = np.zeros(b - a, int)
        for t in range(0, b - a, 10):
            k = _rate(r, np.ones(b - a, bool), t)
            p[t:t + 10] = k if k else 0
        for t in range(b - a):
            if p[t] <= 0: continue
            lo = t - p[t] // 2; hi = lo + p[t]
            if lo < 0: lo, hi = 0, p[t]
            if hi > b - a: lo, hi = max(0, b - a - p[t]), b - a
            cc[t] = mseg[t] + r[lo:hi].mean()
        # (where no period is found, or the vibrato is under MINDEPTH: no vibrato, the pitch left as it is)
        vv = seg - cc
        rms = np.sqrt(uniform_filter1d(vv ** 2, 30, mode='nearest'))
        on = (p > 0) & (rms >= MINDEPTH)
        # (in and out over 25 ms, not a step)
        on = uniform_filter1d(on.astype(float), 5, mode='nearest')
        cen[a:b] = np.where(on > 0, cc, seg)
        vib[a:b] = on * vv
        per[a:b] = p
    _wheel_of(vib, notes)
    return cen, vib, notes, per


def _wheel_of(vib, notes):
    """WHEEL (rate, phase, depth) read off a finished vibrato curve, for the notes' data."""
    import vibfit
    global WHEEL
    T = len(vib); nid = np.full(T, -1)
    for i, (a, b) in enumerate(notes): nid[a:b] = i
    valid = np.abs(vib) > 0
    rate, phi, score = vibfit.phase(vib, valid, nid)
    period = np.round(vibfit.FPS / np.maximum(rate, 3.5)).astype(int)
    off, ca, sb, own = vibfit.local(vib, phi, nid, valid, period)
    WHEEL = dict(rate=rate, phi=phi, score=score, own=own, a=ca * valid, b=sb * valid,
                 depth=np.sqrt((ca ** 2 + sb ** 2) / 2) * valid, nid=nid, tune=0.0)


SEGMED = 15      # (frames: the median the notes are cut by; 75 ms, under a short note's length)
ROUGHMED = 41    # (frames: the rough centre's median, inside the note)
VIBMAX = 120.0   # (cents: wider is a slip, not vibrato)
KNOWN = None     # (the notes' bounds when known, nuotintaja's: [(start s, end s)]; None: cut by the pitch)


def _notes(c, ok):
    """The notes (frames) and each frame's rough centre: the note's own mean pitch (a running median would
    follow the vibrato or smear a short note)."""
    T = len(c)
    fill = np.where(ok, c, np.interp(np.arange(T), np.flatnonzero(ok), c[ok]) if ok.any() else 0)
    if KNOWN is not None:
        notes = []
        for s0, e0 in KNOWN:
            a, b = int(round(s0 * FS / HOP)), min(T, int(round(e0 * FS / HOP)))
            fr = np.flatnonzero(ok[a:b])
            if len(fr) >= 8: notes.append((a + fr[0], a + fr[-1] + 1))
    else:
        med = median_filter(fill, SEGMED, mode='nearest')
        notes, s = [], None
        for t in range(T):
            if ok[t] and s is not None and abs(med[t] - med[t - 1]) > 50: notes.append((s, t)); s = t
            elif ok[t] and s is None: s = t
            elif not ok[t] and s is not None: notes.append((s, t)); s = None
        if s is not None: notes.append((s, T))
        notes = [(a, b) for a, b in notes if b - a >= 8]
    # (within each note alone: a running median over ROUGHMED frames, the note's own frames only)
    rough = median_filter(fill, 41, mode='nearest')
    for a, b in notes:
        seg = fill[a:b]
        w = min(ROUGHMED, (b - a) // 2 * 2 - 1)
        rough[a:b] = median_filter(seg, max(1, w), mode='nearest') if w >= 3 else np.median(seg)
    return rough, notes


def _short_fit(r, valid, rate0):
    """r ~ offset + slope t + A cos(2 pi f t) + B sin(2 pi f t) on the valid frames, f scanned over rate0 +- 25 %:
    (the share of r's variance the sinusoid explains, its rms depth, the sinusoid over the whole note) or None."""
    fr = np.flatnonzero(valid)
    if len(fr) < 16: return None
    t = np.arange(len(r)) / (FS / HOP); y = r[fr]
    tot = float(((y - y.mean()) ** 2).sum()) + 1e-9
    base = np.stack([np.ones(len(fr)), t[fr] - t[fr].mean()], 1)
    pb, *_ = np.linalg.lstsq(base, y, rcond=None)
    rb = float(((y - base @ pb) ** 2).sum())   # (the line alone)
    best = None
    for f in np.linspace(0.75 * rate0, 1.25 * rate0, 26):
        if f < 3.5 or f > 9.5: continue
        X = np.concatenate([base, np.stack([np.cos(2 * np.pi * f * t[fr]), np.sin(2 * np.pi * f * t[fr])], 1)], 1)
        p, *_ = np.linalg.lstsq(X, y, rcond=None)
        res = float(((y - X @ p) ** 2).sum())
        if best is None or res < best[0]: best = (res, f, p)
    if best is None: return None
    res, f, p = best
    r2 = max(0.0, (rb - res) / tot)               # (the share the sinusoid adds to the line)
    d = float(np.sqrt((p[2] ** 2 + p[3] ** 2) / 2))
    return r2, d, p[2] * np.cos(2 * np.pi * f * t) + p[3] * np.sin(2 * np.pi * f * t)


SHORTFIT = True
# (the short notes' own centre line and sinusoid: violin and viola, whose short notes' pitch reads clean; on the cello and
# the double bass the low partials' pitch over 0.4 s is too rough, the fit takes its noise for vibrato: bench 2026-12-12)
SHORT_INSTS = ('violin', 'viola')
SHORTEV = 0.6       # (the short fit's own share of the note's wobble at least this)
SHORTDEPTH = 1.5    # (and its depth this many times the usual least)


def centre_wheel(f0, voiced):
    """As centre, by vibfit: the wheel's rate and phase read across the notes, each note's depth and centre from
    its own frames; on an open string's pitch (INST's) a vibrato must be plainer to count. Also keeps the wheel
    (rate, phi, score, own) in WHEEL for the loudness and the notes' data."""
    import vibfit
    from scipy.signal import butter, filtfilt
    T = len(f0)
    ok = voiced & np.isfinite(f0)
    c = np.where(ok, 1200 * np.log2(np.where(ok, f0, A4) / A4), np.nan)
    med, notes = _notes(c, ok)
    bl, al = butter(2, LOWPASS / (FS / HOP / 2))
    r = np.zeros(T); seg_all = np.full(T, np.nan); nid = np.full(T, -1); valid = np.zeros(T, bool)
    for i, (a, b) in enumerate(notes):
        seg = c[a:b]; mseg = med[a:b]
        good = np.isfinite(seg) & (np.abs(seg - mseg) < OUTLIER)
        if good.sum() < 8: continue
        seg = np.interp(np.arange(b - a), np.flatnonzero(good), seg[good])
        if b - a > 15: seg = filtfilt(bl, al, seg, padlen=min(12, b - a - 2))
        seg_all[a:b] = seg; nid[a:b] = i
        v = np.zeros(b - a, bool); v[min(4, (b - a) // 4):b - a - min(4, (b - a) // 4)] = True   # (not the glides)
        if GLIDE > 0 and INST in SOLO_INSTS:   # (and a slide into or out of the note: its frames until the pitch first comes within GLIDE
            # cents of the note's median, from either end, and 4 more)
            # (stays: GLIDEHOLD frames on end within it, so an attack's tracker spike does not end the trim)
            inn = (np.abs(seg - mseg) < GLIDE).astype(float)
            k = min(GLIDEHOLD, b - a)
            held = np.convolve(inn, np.ones(k), 'valid') >= k - 0.5
            near = np.flatnonzero(held)
            if len(near):
                near = np.concatenate([near, [near[-1] + k - 1]])
                v[:min(b - a, near[0] + 4)] = False; v[max(0, near[-1] - GLIDEEND):] = False
        if b - a < SHORTMED and v.sum() >= 8 and INST in SHORT_INSTS:
            # (a short note: one centre over its steady frames; a running median's window, cut by the note's ends,
            # follows the vibrato itself there)
            # (a straight line: a short note's pitch often drifts, and a flat centre would leave that ramp as vibrato)
            fv = np.flatnonzero(v)
            mseg = np.polyval(np.polyfit(fv, seg[v], 1), np.arange(b - a))
        r[a:b] = seg - mseg
        valid[a:b] = v
    rate, phi, score = vibfit.phase(r, valid, nid)
    period = np.round(vibfit.FPS / np.maximum(rate, 3.5)).astype(int)
    off, ca, sb, own = vibfit.local(r, phi, nid, nid >= 0, period)
    depth = np.sqrt((ca ** 2 + sb ** 2) / 2)                # (rms cents)
    # the tuning's offset from A4 = 440 by the notes' centres, for the open strings
    opens = OPEN.get(INST, ())
    tune = 0.0
    if opens and ok.any():
        fr = (med[ok] + 50) % 100 - 50
        tune = float(np.median(fr))
    cen = np.full(T, np.nan); vib = np.zeros(T)
    for i, (a, b) in enumerate(notes):
        if not (nid[a:b] == i).any(): continue
        seg = seg_all[a:b]
        need_ev, need_d = OWNEV, MINDEPTH
        key = 69 + (np.nanmedian(med[a:b]) - tune) / 100
        if any(abs(key - o) < 0.15 for o in opens): need_ev, need_d = OPENEV, 2 * MINDEPTH
        on = (own[a:b] >= need_ev) & (depth[a:b] >= need_d) & ((score[a:b] >= WHEELSCORE) | ((own[a:b] >= OWNSOLO) & (INST in SOLO_INSTS)))
        on = uniform_filter1d(on.astype(float), 5, mode='nearest')
        vv = ca[a:b] * np.cos(phi[a:b]) + sb[a:b] * np.sin(phi[a:b])
        if b - a < SHORTMED and SHORTFIT and INST in SHORT_INSTS:
            # (a short note: its own sinusoid, the rate scanned within 25 % of the wheel's, if it explains the note's
            # steady frames better than the wheel's phase does; it takes the wheel's place there)
            sf = _short_fit(r[a:b], valid[a:b], float(np.median(rate[a:b])))
            if sf is not None:
                r2, d, curve = sf
                if r2 >= max(need_ev, SHORTEV) and d >= SHORTDEPTH * need_d and r2 > float(np.mean(own[a:b][valid[a:b]])):
                    # (on all its frames near the centre: the slides' far frames left alone)
                    near = np.abs(r[a:b] - curve) < GLIDE if GLIDE > 0 else np.ones(b - a, bool)
                    on = uniform_filter1d(near.astype(float), 5, mode='nearest') * near
                    vv = curve
                    depth[a:b] = d; own[a:b] = r2
        cen[a:b] = np.where(on > 0, seg - on * vv, seg)
        vib[a:b] = on * vv
    global WHEEL
    WHEEL = dict(rate=rate, phi=phi, score=score, own=own, a=ca, b=sb, depth=depth, nid=nid, tune=tune)
    # (the period for the loudness step wherever the wheel is plain, the pitch's vibrato counted or not: a wind's
    # vibrato is mostly loudness)
    return cen, vib, notes, period * ((np.abs(vib) > 0) | ((score >= WHEELSCORE) & (nid >= 0)))


WHEEL = None


# ---- 3. the warp --------------------------------------------------------------------------------------------------

def _read(x, tau):
    """x (n, C) read at fractional sample times tau: 8x upsampled, 4-point cubic (Catmull-Rom)."""
    U = 8
    xu = resample_poly(x, U, 1, axis=0)
    p = np.clip(tau * U, 1, len(xu) - 3)
    i = np.floor(p).astype(int); f = (p - i)[:, None]
    a, b, c, d = xu[i - 1], xu[i], xu[i + 1], xu[i + 2]
    return b + 0.5 * f * (c - a + f * (2 * a - 5 * b + 4 * c - d + f * (3 * (b - c) + d - a)))


def _warp(x, cents, notes, sign):
    """y(t) = x(tau(t)); the rate dtau/dt = 2^(-sign cents/1200), normalised per note to the note's length."""
    n = len(x)
    tf = (np.arange(len(cents)) * HOP).astype(float)
    rate = np.ones(len(cents))
    for a, b in notes:
        r = 2 ** (-sign * cents[a:b] / 1200)
        # (fade the warp in and out over 20 ms at the note's ends)
        e = np.ones(b - a); k = min(4, (b - a) // 2)
        if k > 0: e[:k] = np.linspace(0, 1, k + 1)[1:]; e[-k:] = np.minimum(e[-k:], np.linspace(1, 0, k + 1)[:-1])
        r = 1 + e * (r - 1)
        r = r - (r.mean() - 1)                                      # (the note's length kept)
        rate[a:b] = r
    rs = np.interp(np.arange(n), tf, rate)
    tau = np.concatenate([[0], np.cumsum(rs[:-1])])
    return _read(x, tau)


AMSCALE = 1.0    # (the share of the vibrato's loudness and colour taken off)
AMDEPTH = 3.0    # (where the vibrato reaches this many cents)
AMCLIP = 6.0     # (dB, the most taken off or added in a band)
ONSETDB = 4.0    # (an attack's rise of the whole level in 20 ms, dB; 0: no guard)
ONSETGUARD = 0.1 # (s about it left alone)


def split(x, am=True, notes=None, keys=None, analysis=None, **knobs):
    """knobs: minac, mindepth, lowpass, outlier, amscale, amdepth (the module's constants, upper case)."""
    for k, v in knobs.items():
        assert k.upper() in globals(), k
        globals()[k.upper()] = v
    global KNOWN, HINT
    KNOWN = notes
    HINT = None
    if notes is not None and keys is not None:
        HINT = np.full((len(x) + HOP - 1) // HOP, np.nan)
        for (s0, e0), k in zip(notes, keys):
            HINT[int(s0 * FS / HOP):int(e0 * FS / HOP)] = 440 * 2 ** ((k - 69) / 12)
    # (the pitch read from the signal best for reading it, analysis: in a chain, e.g. a WPE-dereverberated copy; the
    # warp and the loudness step on x)
    f0, voiced = track(x if analysis is None else analysis)
    HINT = None
    cen, vib, notes, per = centre(f0, voiced)
    vib = np.where(np.abs(vib) > VIBMAX, 0.0, vib)   # (no vibrato is this wide: the tracker's slip)
    sound = _warp(x, vib, notes, +1)
    out = dict(cents=vib, centre=cen, notes=notes, period=per, wheel=WHEEL)
    if am:
        sound, out['am'] = _am_off(sound, vib, notes, per)
    return sound, out


def rebuild(sound, v):
    x = sound
    if 'am' in v: x = _am_on(x, v['am'])
    # (back: the inverse warp, the vibrato's rate the other way; to first order exact)
    return _warp(x, v['cents'], v['notes'], -1)


# ---- 4. the vibrato's loudness and colour -------------------------------------------------------------------------

AM_NFFT = 2048
EDGES = 40 * 2 ** (np.arange(53) / 6)


AMLEVEL = 1     # (1: the vibrato's period also read from the bands' levels, a wind's vibrato being mostly loudness)


def _level_period(L, a, b, t0, half=60):
    """The period (frames) of the bands' level wobble over +-0.3 s: the autocorrelations of each loud band's level
    less its 0.2 s mean, summed weighted by the band's loudness; None if not periodic (MINAC)."""
    lo, hi = max(a, t0 - half), min(b, t0 + half)
    if hi - lo < 40: return None
    S = L[:, lo:hi]
    top = S.max()
    use = S.mean(1) > top - 35
    if not use.any(): return None
    R = S[use] - uniform_filter1d(S[use], 40, axis=1, mode='nearest')
    w = 10 ** ((S[use].mean(1) - top) / 20)
    ac = 0
    for r, wi in zip(R, w): ac = ac + wi * np.correlate(r, r, 'full')[len(r) - 1:]
    l1, l2 = int(FS / HOP / 9), int(FS / HOP / 3.5)
    if l2 >= len(ac) or ac[0] <= 0: return None
    k = l1 + int(np.argmax(ac[l1:l2]))
    return k if ac[k] >= MINAC * ac[0] else None


AMMODE = 'period'  # ('period': the level's mean over a vibrato period; 'wheel': fitted to the wheel's phase; 'curve':
                   # fitted as a curve of the pitch's deviation. Both fits lose to the period's mean, 2026-12-12)
LEVSCORE = 2.0     # (wheel: where the pitch has no vibrato, the total level's own wheel must explain this share)
AMEV = 0.25        # (wheel: a band's share of its wobble the phase must explain to be taken off)


def _am_wheel(x, vib, notes):
    """The vibrato's loudness and colour, predicted from its phase: per note and band, the level (dB) fitted to
    a slow trend (1, t, t^2) and e cos phi, e sin phi, e^2 cos 2phi, e^2 sin 2phi (e: the vibrato's depth envelope,
    the overtones sliding along the body's response: at the vibrato's rate, and at twice it where one crosses a
    peak); the fitted vibrato terms taken off. phi: the pitch's wheel where its vibrato counts, else the total
    level's own wheel (a wind's breath pulse), if plain (LEVSCORE)."""
    import vibfit
    f, _, X = stft(x.T, FS, nperseg=AM_NFFT, noverlap=AM_NFFT - HOP)
    T = X.shape[2]
    P = (np.abs(X) ** 2).sum(0)
    idx = np.clip(np.searchsorted(EDGES, f) - 1, 0, len(EDGES) - 2)
    nb = len(EDGES) - 1
    B = np.zeros((nb, T)); np.add.at(B, idx, P)
    L = 10 * np.log10(B + 1e-20)
    W = WHEEL
    n = min(T, len(W['phi']))
    # the total level's wheel
    tot = 10 * np.log10(B.sum(0) + 1e-20)
    rl = np.zeros(T); nid = np.full(T, -1); valid = np.zeros(T, bool)
    for i, (a, b) in enumerate(notes):
        b = min(b, T)
        if b - a < 8: continue
        rl[a:b] = tot[a:b] - uniform_filter1d(tot[a:b], 40, mode='nearest'); nid[a:b] = i
        k = min(4, (b - a) // 4); valid[a + k:b - k] = True
    lrate, lphi, lscore = vibfit.phase(rl, valid, nid)
    G = np.zeros((nb, T))
    for i, (a, b) in enumerate(notes):
        b = min(b, n)
        if b - a < 16: continue
        on = np.abs(vib[a:b]) > 0
        if on.mean() > 0.3:
            phi = W['phi'][a:b]; e = np.sqrt(W['a'][a:b] ** 2 + W['b'][a:b] ** 2) * on
        elif lscore[a:b].mean() >= LEVSCORE and np.std(lrate[a:b]) < 0.3:
            phi = lphi[a:b]; e = np.ones(b - a)
        else: continue
        if e.max() <= 0: continue
        e = e / e.max()
        tt = np.linspace(-1, 1, b - a)
        if AMMODE == 'curve' and on.mean() > 0.3:
            # (the level as a curve of the pitch's deviation itself: an overtone sliding along a fixed response)
            u = vib[a:b] / max(np.abs(vib[a:b]).max(), 1e-6)
            D = np.stack([np.ones(b - a), tt, tt ** 2, u, u ** 2 - (u ** 2).mean(), u ** 3], 1)
        else:
            D = np.stack([np.ones(b - a), tt, tt ** 2, e * np.cos(phi), e * np.sin(phi), e * e * np.cos(2 * phi), e * e * np.sin(2 * phi)], 1)
        Y = L[:, a:b].T
        loud = Y.mean(0) > L[:, a:b].max() - 40
        if not loud.any() or b - a < 3 * D.shape[1]: continue
        coef, *_ = np.linalg.lstsq(D, Y[:, loud], rcond=None)
        slow = D[:, :3] @ coef[:3]; fast = D[:, 3:] @ coef[3:]
        res0 = ((Y[:, loud] - slow) ** 2).sum(0); res1 = ((Y[:, loud] - slow - fast) ** 2).sum(0)
        # (a band's wobble taken off only where the vibrato's phase explains AMEV of it)
        keep = (1 - res1 / np.maximum(res0, 1e-9)) >= AMEV
        G[np.flatnonzero(loud)[keep], a:b] = -fast[:, keep].T
    if ONSETDB > 0:
        rise = tot - np.minimum.accumulate(np.lib.stride_tricks.sliding_window_view(np.concatenate([np.full(4, tot[0]), tot]), 5)[:, ::-1], axis=1)[:, -1]
        g = int(ONSETGUARD * FS / HOP)
        guard = uniform_filter1d((rise[:T] > ONSETDB).astype(float), 2 * g + 1, mode='constant') > 0
        G[:, guard] = 0
    G = AMSCALE * np.clip(G, -AMCLIP, AMCLIP)
    Y = X * (10 ** (G[idx] / 20))[None]
    _, y = istft(Y, FS, nperseg=AM_NFFT, noverlap=AM_NFFT - HOP)
    y = y.T[:len(x)]
    if len(y) < len(x): y = np.concatenate([y, np.zeros((len(x) - len(y), y.shape[1]))])
    return y, G


def _am_off(x, vib, notes, per):
    if AMMODE in ('wheel', 'curve') and TRACKER == 'wheel': return _am_wheel(x, vib, notes)
    f, _, X = stft(x.T, FS, nperseg=AM_NFFT, noverlap=AM_NFFT - HOP)
    T = X.shape[2]
    P = (np.abs(X) ** 2).sum(0)
    idx = np.clip(np.searchsorted(EDGES, f) - 1, 0, len(EDGES) - 2)
    nb = len(EDGES) - 1
    B = np.zeros((nb, T)); np.add.at(B, idx, P)
    L = 10 * np.log10(B + 1e-20)
    G = np.zeros((nb, T))
    for a, b in notes:
        b = min(b, T)
        lp = np.zeros(b - a, int)
        if AMLEVEL:
            for t in range(a, b, 10):
                k = _level_period(L, a, b, t)
                lp[t - a:t - a + 10] = k or 0
        for t in range(a, b):
            pp = int(per[t]) if t < len(per) else 0
            p = pp if pp > 0 and np.abs(vib[max(a, t - pp // 2):t + pp // 2 + 1]).max() >= AMDEPTH else lp[t - a]
            if p <= 0: continue
            lo = max(a, t - p // 2); hi = min(b, lo + p)
            if hi - lo < p: continue
            G[:, t] = L[:, lo:hi].mean(1) - L[:, t]
    # (an attack is not vibrato: no correction within ONSETGUARD s of a rise of the whole level by ONSETDB in 20 ms,
    # a tongued or rebowed note inside one pitch's run)
    if ONSETDB > 0:
        tot = 10 * np.log10(B.sum(0) + 1e-20)
        rise = tot - np.minimum.accumulate(np.lib.stride_tricks.sliding_window_view(np.concatenate([np.full(4, tot[0]), tot]), 5)[:, ::-1], axis=1)[:, -1]
        g = int(ONSETGUARD * FS / HOP)
        guard = uniform_filter1d((rise[:T] > ONSETDB).astype(float), 2 * g + 1, mode='constant') > 0
        G[:, guard] = 0
    G = AMSCALE * np.clip(G, -AMCLIP, AMCLIP)
    gbin = G[idx]
    Y = X * (10 ** (gbin / 20))[None]
    _, y = istft(Y, FS, nperseg=AM_NFFT, noverlap=AM_NFFT - HOP)
    y = y.T[:len(x)]
    if len(y) < len(x): y = np.concatenate([y, np.zeros((len(x) - len(y), y.shape[1]))])
    return y, G


def _am_on(x, G):
    f, _, X = stft(x.T, FS, nperseg=AM_NFFT, noverlap=AM_NFFT - HOP)
    idx = np.clip(np.searchsorted(EDGES, f) - 1, 0, len(EDGES) - 2)
    T = min(X.shape[2], G.shape[1])
    g = np.zeros((len(f), X.shape[2])); g[:, :T] = -G[idx][:, :T]
    _, y = istft(X * (10 ** (g / 20))[None], FS, nperseg=AM_NFFT, noverlap=AM_NFFT - HOP)
    y = y.T[:len(x)]
    return np.concatenate([y, np.zeros((len(x) - len(y), y.shape[1]))]) if len(y) < len(x) else y


# ---- several voices -----------------------------------------------------------------------------------------------

VOICE_NFFT, VOICE_HOP = 4096, 512
VOICE_BAND = 60.0    # (cents either way of each harmonic of a voice's written key: wide enough for its vibrato)
VOICE_HARM = 40


def _voice_masks(f, T, voices, tune_cents=0.0):
    """Per voice a mask (F x T, 0/1): the bins within VOICE_BAND of a harmonic of its sounding key; a bin two voices
    claim goes to the one whose harmonic is nearer (in cents)."""
    names = list(voices)
    lf = 1200 * np.log2(np.maximum(f, 1) / A4)
    best = np.full((len(f), T), np.inf); owner = np.full((len(f), T), -1)
    for vi, n in enumerate(names):
        for s0, e0, key in voices[n]:
            a, b = int(s0 * FS / VOICE_HOP), min(T, int(np.ceil((e0 + 0.08) * FS / VOICE_HOP)))   # (its ring a little)
            if b <= a: continue
            for h in range(1, VOICE_HARM + 1):
                c = (key - 69) * 100 + tune_cents + 1200 * np.log2(h)
                if 440 * 2 ** (c / 1200) > FS / 2 - 500: break
                d = np.abs(lf - c)
                k = np.flatnonzero(d < VOICE_BAND)
                if not len(k): continue
                dk = d[k][:, None]
                sub = best[k, a:b]
                win = dk < sub
                best[k, a:b] = np.where(win, dk, sub)
                owner[k, a:b] = np.where(win, vi, owner[k, a:b])
    return {n: (owner == vi) for vi, n in enumerate(names)}


VOICE_BAND2 = 25.0   # (cents either way of each tracked partial in the second pass; at least VOICE_BINS bins)
VOICE_BINS = 1.5
VOICE_PASSES = 2


def _tracked_masks(f, T, tracks):
    """Per voice a mask round its tracked partials (tracks: {name: f0 Hz per VOICE_HOP frame, nan silent}); a bin
    two claim goes to the nearer partial."""
    names = list(tracks)
    df = f[1] - f[0]
    best = np.full((len(f), T), np.inf); owner = np.full((len(f), T), -1)
    for vi, n in enumerate(names):
        f0 = tracks[n][:T]
        for t in np.flatnonzero(np.isfinite(f0)):
            for h in range(1, VOICE_HARM + 1):
                fh = h * f0[t]
                if fh > FS / 2 - 500: break
                w = max(fh * (2 ** (VOICE_BAND2 / 1200) - 1), VOICE_BINS * df)
                lo, hi = np.searchsorted(f, fh - w), np.searchsorted(f, fh + w, 'right')
                d = np.abs(f[lo:hi] - fh) / w
                sub = best[lo:hi, t]; win = d < sub
                best[lo:hi, t] = np.where(win, d, sub); owner[lo:hi, t] = np.where(win, vi, owner[lo:hi, t])
    return {n: (owner == vi) for vi, n in enumerate(names)}


def split_voices(x, voices, insts=None, **knobs):
    """voices: {name: [(start s, end s, written key)]}; insts: {name: instrument}. Returns the sound (each voice
    flattened, the rest as it was) and per voice its vib (as split's, with 'part': its flattened sound)."""
    global INST
    for k, v in knobs.items():   # (set before the masks are cut)
        assert k.upper() in globals(), k
        globals()[k.upper()] = v
    f, _, X = stft(x.T, FS, nperseg=VOICE_NFFT, noverlap=VOICE_NFFT - VOICE_HOP)
    T = X.shape[2]
    masks = _voice_masks(f, T, voices)
    for _ in range(VOICE_PASSES - 1):   # (each voice tracked on its coarse mask, then cut round its own partials)
        tracks = {}
        for n, m in masks.items():
            _, part = istft(X * m[None], FS, nperseg=VOICE_NFFT, noverlap=VOICE_NFFT - VOICE_HOP)
            part = part.T[:len(x)]
            global HINT
            HINT = np.full((len(part) + HOP - 1) // HOP, np.nan)
            for s0, e0, k in voices[n]: HINT[int(s0 * FS / HOP):int(e0 * FS / HOP)] = 440 * 2 ** ((k - 69) / 12)
            f0, vo = track(part)
            HINT = None
            f0 = np.where(vo, f0, np.nan)
            tv = np.arange(T) * VOICE_HOP / HOP
            tracks[n] = np.interp(tv, np.arange(len(f0)), np.nan_to_num(f0, nan=-1.0))
            tracks[n][tracks[n] <= 0] = np.nan
            # (a frame next to a silent one is half silent: nan)
            tracks[n][np.isnan(np.interp(tv, np.arange(len(f0)), f0))] = np.nan
        masks = _tracked_masks(f, T, tracks)
    rest = x.copy()
    out, total = {}, np.zeros_like(x)
    for n, m in masks.items():
        _, part = istft(X * m[None], FS, nperseg=VOICE_NFFT, noverlap=VOICE_NFFT - VOICE_HOP)
        part = part.T[:len(x)]
        if len(part) < len(x): part = np.concatenate([part, np.zeros((len(x) - len(part), x.shape[1]))])
        rest = rest - part
        INST = (insts or {}).get(n)
        snd, v = split(part, notes=[(s0, e0) for s0, e0, _ in voices[n]], keys=[k for *_, k in voices[n]], **knobs)
        v['part'] = snd
        out[n] = v
        total = total + snd
    INST = None
    out['_rest'] = rest
    return total + rest, out


def rebuild_voices(out):
    y = out['_rest'].copy()
    for n, v in out.items():
        if n == '_rest': continue
        y = y + rebuild(v['part'], v)
    return y
