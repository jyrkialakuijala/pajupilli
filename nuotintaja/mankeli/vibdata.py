"""mankeli's vibrato as performance data for nuotintaja: per note its rate, depth, onset and loudness wobble, and
whether it is synchronised to the beat's eighths, to another voice's vibrato, or both.

  per_note(v, notes=None) -> [dict]           v: split()'s vib (with its wheel); notes: [(start s, end s)] or the
                                              tracker's own
  beat_sync(rows, v, bpm, beat0=0.0)          marks each row's 'eighth': its vibrato's cycles per eighth note when
                                              phase-locked to the eighths (1/2, 1, 3/2, 2, 3 ...), else None
  voice_sync(va, rows_a, vb, rows_b)          marks rows of two voices whose vibratos turn together ('with': the
                                              other voice's note index, 'lag': its phase lead in degrees)
  to_json(path, voices) / to_musicxml_marks   written next to nuotintaja's MusicXML

The tests: synctest.py (synthetic voices with known rates, phases and locks).
"""
import json
import numpy as np

FPS = 200.0
PLV_LOCK = 0.8      # (phase-locking value over the note's vibrato for a lock)
RATE_TOL = 0.04     # (the rates' ratio within 4 % of the lock's)
RATIOS = (0.5, 1.0, 1.5, 2.0, 2.5, 3.0, 4.0)   # (vibrato cycles per eighth note that count as a beat lock)


def per_note(v, notes=None):
    W = v['wheel']
    on = np.abs(v['cents']) > 0
    rows = []
    ns = notes if notes is not None else [(a / FPS, b / FPS) for a, b in v['notes']]
    am = v.get('am')
    for i, (s, e) in enumerate(ns):
        a, b = int(round(s * FPS)), min(len(on), int(round(e * FPS)))
        row = dict(i=i, start=round(s, 3), end=round(e, 3))
        cen = v['centre'][a:b]
        if np.isfinite(cen).any(): row['key'] = round(69 + float(np.nanmedian(cen)) / 100, 2)
        m = on[a:b]
        if b - a < 4 or m.sum() < 4:
            row['vibrato'] = False; rows.append(row); continue
        d = np.sqrt(W['a'][a:b] ** 2 + W['b'][a:b] ** 2)        # (the peak deviation, cents)
        dm = np.where(m, d, 0)
        top = dm.max()
        k = int(np.argmax(dm >= 0.5 * top))
        row.update(vibrato=True, rate=round(float(W['rate'][a:b][m].mean()), 2),
                   depth=round(float(np.median(d[m])), 1),               # (cents either way)
                   onset=round(k / FPS, 3),                               # (s from the note's start to half depth)
                   reach=round(float(np.argmax(dm >= 0.9 * top) - k) / FPS, 3))   # (s from half to 90 % depth)
        if am is not None and am.shape[1] >= b:
            g = am[:, a:b][:, m]
            row['wobble_db'] = round(float(np.sqrt((g ** 2).mean(1)).max() * np.sqrt(2)), 1)   # (the loudest band's swing)
        row['_frames'] = (a, b)
        rows.append(row)
    return rows


def _plv(x): return float(np.abs(np.exp(1j * x).mean())) if len(x) else 0.0


BEAT_WIN = 4.0      # (s: a lock to the eighths must hold this long, across notes; over one note a near rate
                    # looks locked by chance)
VOICE_WIN = 2.0     # (s: two voices' vibratos turning together this long)
MIN_ON = 0.6        # (the share of a window's frames with vibrato)
AGREE = 50.0        # (degrees: a frame of a locked window counts as locked if its own phase is this near the lock's)


def _windows(n, win):
    w = int(win * FPS)
    return [(a, min(n, a + w)) for a in range(0, max(1, n - w + 1), int(0.25 * FPS))]


def beat_lock(v, bpm, beat0=0.0):
    """Per frame the eighths' ratio the vibrato is locked to (0: none): windows of BEAT_WIN where it turns at a
    ratio of the eighths (RATIOS, within RATE_TOL) and keeps its phase to them (PLV_LOCK); also the phase."""
    W = v['wheel']; on = np.abs(v['cents']) > 0
    n = len(on); eighth = 30.0 / bpm
    lock = np.zeros(n); lph = np.zeros(n); t_all = np.arange(n) / FPS - beat0
    for a, b in _windows(n, BEAT_WIN):
        m = on[a:b]
        if m.mean() < MIN_ON: continue
        q = W['rate'][a:b][m].mean() * eighth
        best = min(RATIOS, key=lambda k: abs(q / k - 1))
        if abs(q / best - 1) > RATE_TOL: continue
        th = W['phi'][a:b][m] - 2 * np.pi * best * t_all[a:b][m] / eighth
        if _plv(th) >= PLV_LOCK:
            mean = np.angle(np.exp(1j * th).mean())
            # (only the frames whose own phase agrees: a window mostly locked would mark its edge's free frames)
            agree = np.zeros(b - a, bool); agree[m] = np.abs(np.angle(np.exp(1j * (th - mean)))) < np.radians(AGREE)
            lock[a:b] = np.where(agree, best, lock[a:b]); lph[a:b] = np.where(agree, np.degrees(mean), lph[a:b])
    return lock, lph


def beat_sync(rows, v, bpm, beat0=0.0):
    lock, lph = beat_lock(v, bpm, beat0)
    on = np.abs(v['cents']) > 0
    for r in rows:
        r['eighth'] = None
        if not r.get('vibrato'): continue
        a, b = r['_frames']; m = on[a:b]
        l = lock[a:b][m]
        if (l > 0).mean() > 0.5:
            vals, cnt = np.unique(l[l > 0], return_counts=True)
            r['eighth'] = float(vals[np.argmax(cnt)])
            r['eighth_phase'] = round(float(np.median(lph[a:b][m][l > 0])), 0)   # (where in the turn the eighths fall)
    return rows


def voice_lock(va, vb):
    """Per frame whether two voices' vibratos turn together: windows of VOICE_WIN where both have vibrato, their
    rates within RATE_TOL and their phase difference steady (PLV_LOCK); and that difference (degrees)."""
    Wa, Wb = va['wheel'], vb['wheel']
    n = min(len(va['cents']), len(vb['cents']))
    both = (np.abs(va['cents'][:n]) > 0) & (np.abs(vb['cents'][:n]) > 0)
    lock = np.zeros(n, bool); lag = np.zeros(n)
    for a, b in _windows(n, VOICE_WIN):
        m = both[a:b]
        if m.mean() < MIN_ON: continue
        fa, fb = Wa['rate'][a:b][m].mean(), Wb['rate'][a:b][m].mean()
        if abs(fa / fb - 1) > RATE_TOL: continue
        d = (Wa['phi'][a:b] - Wb['phi'][a:b])[m]
        if _plv(d) >= PLV_LOCK:
            mean = np.angle(np.exp(1j * d).mean())
            agree = np.zeros(b - a, bool); agree[m] = np.abs(np.angle(np.exp(1j * (d - mean)))) < np.radians(AGREE)
            lock[a:b] |= agree; lag[a:b] = np.where(agree, np.degrees(mean), lag[a:b])
    return lock, lag


def voice_sync(va, rows_a, vb, rows_b):
    lock, lag = voice_lock(va, vb)
    for r in rows_a + rows_b: r.setdefault('with', None)
    for ra in rows_a:
        if not ra.get('vibrato'): continue
        a0, a1 = ra['_frames']
        for rb in rows_b:
            if not rb.get('vibrato'): continue
            b0, b1 = rb['_frames']
            lo, hi = max(a0, b0), min(a1, b1, len(lock))
            if hi - lo < 40: continue                          # (together at least 0.2 s)
            if lock[lo:hi].mean() > 0.5:
                g = round(float(np.median(lag[lo:hi][lock[lo:hi]])), 0)
                ra['with'] = rb['i']; ra['lag'] = g
                rb['with'] = ra['i']; rb['lag'] = -g
    return rows_a, rows_b


def sync_kind(r):
    """'eighth', 'voices', 'both' or None."""
    e, w = r.get('eighth') is not None, r.get('with') is not None
    return 'both' if e and w else 'eighth' if e else 'voices' if w else None


def clean(rows):
    out = []
    for r in rows:
        r = {k: v for k, v in r.items() if not k.startswith('_')}
        r['sync'] = sync_kind(r)
        out.append(r)
    return out


def to_json(path, voices):
    """voices: {name: rows}"""
    json.dump({n: clean(r) for n, r in voices.items()}, open(path, 'w'), indent=1)


def to_musicxml_marks(rows):
    """Per note the text for a MusicXML <technical><other-technical> mark, e.g. 'vib 5.6 Hz 12 c +0.30 s [eighth x2]'."""
    out = []
    for r in clean(rows):
        if not r.get('vibrato'): out.append(None); continue
        t = 'vib %.1f Hz %.0f c +%.2f s' % (r['rate'], r['depth'], r['onset'])
        if r['sync']: t += ' [%s%s]' % (r['sync'], ' x%g' % r['eighth'] if r.get('eighth') else '')
        out.append(t)
    return out
