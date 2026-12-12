"""mankeli's second tracker: the vibrato as one turning wheel across the notes.

A player's vibrato does not start anew at each note. The bowed strings' hand keeps shaking across a stroke's notes
(pajupilli: the hand's vibrato timed from the stroke, PJ_STRING_VIB_CARRY), the winds' breath and throat pulse
turns on through slurs, and a singer's vibrato runs through joined notes. So a short note's vibrato is read with
its neighbours': the rate and the phase from a sinusoid fitted over +-0.3 s across the notes (each note its own
centre), and only the depth (and the centre) from the note's own frames.

  phase(r, valid, note_id) -> rate (Hz), phi (rad), score (0..1) per frame
  local(r, phi, note_id, valid, period) -> offset, a, b, own (explained share) per frame: r ~ offset + a cos phi + b sin phi
"""
import numpy as np

FPS = 200.0                       # frames a second (5 ms)
RATES = np.arange(3.5, 9.01, 0.1)  # Hz
HALF = 60                         # +-0.3 s
STEP = 10                         # a fit every 50 ms


def phase(r, valid, note_id):
    """The wheel: per analysis point every STEP frames, the rate and phase of the sinusoid best explaining the
    remainder over +-HALF frames (Hann-weighted), each note's mean taken out; interpolated to every frame."""
    T = len(r)
    t_all = np.arange(T) / FPS
    pts, rates, phis, scores = [], [], [], []
    for t0 in range(0, T, STEP):
        a, b = max(0, t0 - HALF), min(T, t0 + HALF + 1)
        m = valid[a:b]
        if m.sum() < 30:
            continue
        idx = np.arange(a, b)[m]
        w = 0.5 + 0.5 * np.cos(np.pi * (idx - t0) / (HALF + 1))
        x = r[idx]; ids = note_id[idx]; tt = t_all[idx] - t0 / FPS
        # per-note weighted demeaning of x and of the sinusoids (= the notes' own centres fitted alongside)
        def dm(v):
            out = v.copy()
            for u in np.unique(ids):
                k = ids == u
                out[..., k] -= (v[..., k] * w[k]).sum(-1, keepdims=True) / w[k].sum()
            return out
        xd = dm(x)
        ph = 2 * np.pi * RATES[:, None] * tt[None]
        C, S = dm(np.cos(ph)), dm(np.sin(ph))
        cc = (w * C * C).sum(1); ss = (w * S * S).sum(1); cs = (w * C * S).sum(1)
        xc = (w * C * xd).sum(1); xs = (w * S * xd).sum(1)
        det = cc * ss - cs ** 2 + 1e-12
        A = (ss * xc - cs * xs) / det; B = (cc * xs - cs * xc) / det
        expl = A * xc + B * xs
        tot = (w * xd * xd).sum() + 1e-12
        k = int(np.argmax(expl))
        # (a parabola through the best rate and its neighbours)
        f = RATES[k]
        if 0 < k < len(RATES) - 1:
            y0, y1, y2 = expl[k - 1], expl[k], expl[k + 1]
            d = y0 - 2 * y1 + y2
            if d < 0: f = RATES[k] + 0.1 * 0.5 * (y0 - y2) / d
        pts.append(t0); rates.append(f); phis.append(np.arctan2(-B[k], A[k])); scores.append(expl[k] / tot)
    if not pts:
        return np.full(T, 5.5), np.zeros(T), np.zeros(T)
    pts = np.array(pts); rates = np.array(rates); phis = np.array(phis); scores = np.array(scores)
    # every frame: the wheels of the two nearest points carried to it, blended on the circle by their nearness
    t = np.arange(T)
    j = np.clip(np.searchsorted(pts, t) - 1, 0, len(pts) - 1); j2 = np.minimum(j + 1, len(pts) - 1)
    span = np.maximum(pts[j2] - pts[j], 1)
    w2 = np.clip((t - pts[j]) / span, 0, 1); w1 = 1 - w2
    z1 = np.exp(1j * (phis[j] + 2 * np.pi * rates[j] * (t - pts[j]) / FPS)) * (w1 * scores[j] + 1e-9)
    z2 = np.exp(1j * (phis[j2] + 2 * np.pi * rates[j2] * (t - pts[j2]) / FPS)) * (w2 * scores[j2] + 1e-9)
    phi = np.angle(z1 + z2)
    rate = w1 * rates[j] + w2 * rates[j2]
    score = w1 * scores[j] + w2 * scores[j2]
    return rate, np.unwrap(phi), score


def local(r, phi, note_id, valid, period):
    """Per frame: r ~ offset + a cos phi + b sin phi fitted on the frames of the same note within one period
    (period frames, per frame) either way; own: the share of the remainder's variance there it explains."""
    T = len(r)
    off = np.zeros(T); a = np.zeros(T); b = np.zeros(T); own = np.zeros(T)
    c, s = np.cos(phi), np.sin(phi)
    for u in np.unique(note_id[note_id >= 0]):
        fr = np.flatnonzero((note_id == u) & valid)
        if len(fr) < 8: continue
        X = np.stack([np.ones(len(fr)), c[fr], s[fr]], 1); y = r[fr]
        # cumulative sums for the sliding windows
        cs_ = lambda v: np.concatenate([np.zeros((1,) + v.shape[1:]), np.cumsum(v, 0)])
        XX = cs_(X[:, :, None] * X[:, None, :]); Xy = cs_(X * y[:, None]); yy = cs_(y * y); y1 = cs_(y)
        for i, t in enumerate(fr):
            P = int(period[t])
            lo = np.searchsorted(fr, t - P); hi = np.searchsorted(fr, t + P, 'right')
            if hi - lo < 12: lo, hi = 0, len(fr)
            M = XX[hi] - XX[lo]; v = Xy[hi] - Xy[lo]
            try: p = np.linalg.solve(M + 1e-6 * np.eye(3), v)
            except np.linalg.LinAlgError: continue
            n = hi - lo; mean = (y1[hi] - y1[lo]) / n
            tot = (yy[hi] - yy[lo]) - n * mean ** 2 + 1e-9
            res = (yy[hi] - yy[lo]) - 2 * p @ v + p @ M @ p
            off[t], a[t], b[t] = p
            own[t] = max(0.0, 1 - res / tot)
    return off, a, b, own
