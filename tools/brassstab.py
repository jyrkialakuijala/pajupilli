#!/usr/bin/env python3
"""tools/brassstab.py (the brass team's stab.py, 2026-12-02, after the 09:30 slur fix): the yardstick for the brass's steadiness of tone.
Used by tools/test.py brass_stability; run it alone for the whole grid.

Renders every brass instrument with `-inst NAME -seq ...` (one player, no room, mono, 48 kHz) at keys across
its compass (every 3rd semitone from the lowest, plus the top), at velocities 30/70/110, in three tests:
  held  a 3 s note
  rep   4 tongued notes (0.40 s on, 0.15 s off)
  slur  a slurred line of 5 notes (0.45 s each, overlapped by 30 ms), up from the key (down if it would leave the compass)
and measures each note (see README.md for the definitions). Writes results.csv and summary.md to --out.

  python3 stab.py --bin /path/to/pajupilli --mode still --out DIR
  python3 stab.py --bin ... --mode live --insts trumpet,horn --env PJ_FOO=1 --out DIR --wav 5
"""
import argparse, csv, math, os, subprocess, sys, tempfile, time
from concurrent.futures import ProcessPoolExecutor
import numpy as np
from scipy import signal
from scipy.io import wavfile

FS = 48000
BRASS = ["trumpet", "muted-trumpet", "trombone", "horn", "tuba", "brass-section", "synth-brass-1", "synth-brass-2"]
MODES = {  # the intended motion off (still) or as shipped (live). -seq has no director, volume lines or vibrato by default.
    # (PJ_WANDER is left out of the calibration cache's key, so both modes share one calibration; PJ_VIBNOISE,
    # PJ_LINES and PJ_TP_BREATH were checked to give byte-identical -seq renders once the wander is off, and are
    # in the key, so they are not set: setting them only forces a recalibration.)
    "still": {"PJ_WANDER": "0"},
    "live": {},
}
VELS = (30, 70, 110)
HOLD, REP_ON, REP_OFF, SLUR_LEN, SLUR_OVL = 3.0, 0.40, 0.15, 0.45, 0.03
LINE = (0, 2, 4, 5, 7)
# Flag thresholds: beyond these a note counts as unsteady (heuristics, see README.md). score = sum(max(0, x/thr - 1)).
THR = dict(jitter_c=3.0, wander_c=5.0, drift_c=8.0, shimmer_db=0.4, step_db=1.5, centroid_cv=5.0, settle_ms=120.0,
           sub_db=-30.0, rep_spread_db=2.0, rep_cents_spread=10.0, slur_settle_ms=90.0)


def f_of(key):
    return 440.0 * 2 ** ((key - 69) / 12)


def compass(binary, inst, env):
    r = subprocess.run([binary, "-inst", inst, "-seq", "on 1 70, wait 0.1"], capture_output=True, text=True, env={**env, "PJ_NOCAL": "1"},
                       cwd=os.path.dirname(binary))
    for line in (r.stdout + r.stderr).splitlines():
        if "plays MIDI" in line:
            lo, hi = line.split("plays MIDI")[1].split()[0].split("..")
            return int(lo), int(hi)
    raise RuntimeError(f"no compass for {inst}: {r.stderr[-300:]}")


def seq_for(test, key, vel, lo, hi):
    if test == "held":
        return f"on {key} {vel}, wait {HOLD}, off {key}, wait 0.4", [(0.0, HOLD, key)]
    if test == "rep":
        s, notes, t = [], [], 0.0
        for _ in range(4):
            s.append(f"on {key} {vel}, wait {REP_ON}, off {key}, wait {REP_OFF}")
            notes.append((t, REP_ON, key))
            t += REP_ON + REP_OFF
        return ", ".join(s), notes
    keys = [key + d for d in LINE]
    if keys[-1] > hi:
        keys = [key - d for d in LINE]
    keys = [k for k in keys if lo <= k <= hi]
    s, ons = [f"on {keys[0]} {vel}"], [0.0]
    for i, k in enumerate(keys):
        if i + 1 < len(keys):  # (the next key SLUR_OVL before this one's off: a slur)
            s.append(f"wait {SLUR_LEN - SLUR_OVL:.2f}, on {keys[i + 1]} {vel}, wait {SLUR_OVL}, off {k}")
            ons.append(ons[-1] + (SLUR_LEN - SLUR_OVL if i == 0 else SLUR_LEN))
        else:
            s.append(f"wait {SLUR_LEN}, off {k}, wait 0.4")
    end = ons[-1] + SLUR_OVL + SLUR_LEN if len(keys) > 1 else SLUR_LEN
    # (each note measured from its key to the next key: the overlap belongs to the next note)
    notes = [(ons[i], (ons[i + 1] if i + 1 < len(ons) else end) - ons[i], k) for i, k in enumerate(keys)]
    return ", ".join(s), notes


def render(binary, inst, seq, env, path):
    r = subprocess.run([binary, "-inst", inst, "-seq", seq, "-o", path], capture_output=True, text=True, env=env,
                       cwd=os.path.dirname(binary))
    if r.returncode != 0:
        raise RuntimeError(f"{inst} {seq[:40]}: {r.stderr[-300:]}")
    fs, x = wavfile.read(path)
    assert fs == FS
    x = x.astype(np.float64)
    return x if x.ndim == 1 else x.mean(axis=1)


# ---------------------------------------------------------------- analysis
HOP = 120  # 2.5 ms


def yin_track(x, f0, t0, t1):
    """f0 (Hz), aperiodicity (YIN's d' at the dip) and rms (dB) every 2.5 ms from t0 to t1 (s).
    Window 2.5 periods of the expected f0 (at least 10 ms); periods searched from 1/(3 f0) to 1/(0.42 f0)."""
    W = int(round(FS / f0 * max(3, math.ceil(0.010 * f0))))  # (whole periods, >= 3 and >= 10 ms: no ripple in the level)
    tmin, tmax = max(2, int(FS / (3.0 * f0))), int(FS / (0.42 * f0)) + 2
    starts = np.arange(int(t0 * FS), int(t1 * FS) - W - tmax, HOP)
    if len(starts) == 0:
        return np.zeros(0), np.zeros(0), np.zeros(0), np.zeros(0)
    N = 1 << int(math.ceil(math.log2(W + tmax)))
    fr, ap, lv = [], [], []
    for c0 in range(0, len(starts), 256):
        st = starts[c0:c0 + 256]
        idx = st[:, None] + np.arange(W + tmax)[None, :]
        F = x[idx]
        A = np.fft.rfft(F[:, :W], N)
        B = np.fft.rfft(F, N)
        r = np.fft.irfft(np.conj(A) * B, N)[:, :tmax + 1]  # r[tau] = sum_j x_j x_{j+tau}, j < W
        sq = np.cumsum(np.concatenate([np.zeros((len(st), 1)), F ** 2], axis=1), axis=1)
        e0 = sq[:, W][:, None]
        taus = np.arange(tmax + 1)
        e1 = sq[:, taus + W] - sq[:, taus]
        d = e0 + e1 - 2 * r
        d[:, 0] = 0
        cm = np.cumsum(d[:, 1:], axis=1) / np.arange(1, tmax + 1)
        dn = np.ones_like(d)
        dn[:, 1:] = d[:, 1:] / np.maximum(cm, 1e-20)
        for i in range(len(st)):
            row = dn[i]
            seg = row[tmin:tmax]
            cand = np.where(seg < 0.15)[0]
            if len(cand):
                k = cand[0]
                while k + 1 < len(seg) and seg[k + 1] < seg[k]:
                    k += 1
            else:
                k = int(np.argmin(seg))
            tau = k + tmin
            a = row[tau]
            if 1 <= tau < tmax:
                y0, y1, y2 = row[tau - 1], row[tau], row[tau + 1]
                den = y0 - 2 * y1 + y2
                tau = tau + (0.5 * (y0 - y2) / den if abs(den) > 1e-12 else 0)
            fr.append(FS / min(max(tau, tmin - 1.0), tmax + 1.0))  # (interpolation in silence can run wild)
            ap.append(a)
        lv.append(10 * np.log10(e0[:, 0] / W + 1e-20))
    t = (starts + W / 2) / FS
    return t, np.array(fr), np.array(ap), np.concatenate(lv)


def bandrms(v, lo, hi, rate=FS / HOP):
    v = np.asarray(v, float)
    if len(v) < 40 or not np.all(np.isfinite(v)):
        return float("nan")
    v = signal.detrend(v)
    if lo <= 0:
        sos = signal.butter(2, hi, "lowpass", fs=rate, output="sos")
    else:
        sos = signal.butter(2, [lo, hi], "bandpass", fs=rate, output="sos")
    y = signal.sosfiltfilt(sos, v)
    return float(np.sqrt(np.mean(y ** 2)))


def smooth(v, n):  # (a moving mean, the ends padded with their own values)
    if len(v) <= n:
        return v
    p = np.pad(v, (n // 2, n - 1 - n // 2), mode="edge")
    return np.convolve(p, np.ones(n) / n, mode="valid")


def note_metrics(x, t0, dur, key, steady=True):
    """One note from t0 (its key's moment) for dur seconds. steady: a held note's full set."""
    f0 = f_of(key)
    t, fr, ap, lv = yin_track(x, f0, t0, t0 + dur)
    out = dict(key=key, f0=round(f0, 2))
    seg = x[int(t0 * FS):int((t0 + dur) * FS)]
    peak_lv = 10 * np.log10(np.max(smooth(seg ** 2, 2400)) + 1e-20) if len(seg) > 2400 else -200
    out["level_db"] = round(peak_lv, 2)
    if len(t) < 8 or peak_lv < -70:
        out.update(speaks=0, score_flags="silent")
        return out, None
    cents = 1200 * np.log2(np.maximum(fr, 1e-3) / f0)
    periodic = ap < 0.3
    loud = lv > peak_lv - 20
    good = periodic & loud
    # the settled tone: the last 40 % (held: from 1 s) sets the reference
    ref_from = int(len(t) * 0.6)
    cref = float(np.median(cents[ref_from:][good[ref_from:]])) if np.any(good[ref_from:]) else float("nan")
    lref = float(np.median(lv[ref_from:]))
    out["steady_db"] = round(lref, 2)
    out["speaks"] = int(np.mean(good[ref_from:]) > 0.5 and not math.isnan(cref))
    out["cents"] = round(cref, 1) if not math.isnan(cref) else ""
    ratio = 2 ** (cref / 1200) if not math.isnan(cref) else 0
    out["ratio"] = round(ratio, 3)
    out["wrong_regime"] = int(not math.isnan(cref) and abs(cref) > 70)
    # settle: from the note's start until pitch within 25 c of the reference and level within 3 dB, for good
    cs = smooth(cents, 4)
    ls = smooth(lv, 8)
    ok = good & (np.abs(cs - cref) < 25) & (np.abs(ls - lref) < 3) if not math.isnan(cref) else np.zeros(len(t), bool)
    bad = np.where(~ok[: len(ok) - 2])[0]
    settle_i = int(bad[-1] + 1) if len(bad) else 0
    out["settle_ms"] = round(1000 * (t[min(settle_i, len(t) - 1)] - t0), 1)
    if not steady:
        return out, dict(t=t, cents=cents, lv=lv, good=good)
    s = slice(min(settle_i, len(t) - 40), len(t) - 4)  # the steady part (to the release)
    if s.stop - s.start < 40:
        s = slice(len(t) // 3, len(t) - 4)
    c, l, g = cents[s], lv[s], good[s]
    out["off_frac"] = round(float(np.mean(~g | (np.abs(c - cref) > 50))), 3)  # frames off the note's own pitch or aperiodic
    jumps, state = 0, None
    for v in (np.abs(smooth(c, 8) - cref) > 50):  # (sustained 20 ms)
        if state is not None and v != state:
            jumps += 1
        state = v
    out["jumps"] = jumps // 2
    cg = np.where(g & np.isfinite(c), c, cref)
    out["jitter_c"] = round(bandrms(cg, 10, 50), 2)
    out["wander_c"] = round(bandrms(cg, 0.5, 10), 2)
    n3 = int(0.3 * FS / HOP)
    out["drift_c"] = round(float(np.median(cg[-n3:]) - np.median(cg[:n3])), 1) if len(cg) > 2 * n3 else ""
    out["shimmer_db"] = round(bandrms(l, 10, 50), 3)
    out["level_wander_db"] = round(bandrms(l, 0.5, 10), 2)
    ls50 = smooth(l, 20)  # 50 ms means
    out["step_db"] = round(float(np.max(np.abs(ls50[20:-10] - ls50[:-30]))) if len(ls50) > 60 else 0.0, 2)
    ls100 = smooth(l, 40)[20:-20]  # (0.1 s means: how far the level moves inside the note, Brass-Storming.md idea 1)
    out["range_db"] = round(float(ls100.max() - ls100.min()), 2) if len(ls100) > 4 else 0.0
    # centroid wander and subharmonics over the steady part
    a, b = int(t[s.start] * FS), int(t[s.stop - 1] * FS)
    y = x[a:b]
    if len(y) > 4096:
        f, tt, Z = signal.stft(y, FS, nperseg=2048, noverlap=2048 - 480)
        P = np.abs(Z) ** 2
        cen = (f[:, None] * P).sum(0) / (P.sum(0) + 1e-30)
        e = P.sum(0)
        cen = cen[e > 0.1 * np.median(e)]
        out["centroid_hz"] = round(float(np.mean(cen)), 1)
        out["centroid_cv"] = round(float(100 * np.std(cen) / np.mean(cen)), 2)
        fr_, Pw = signal.welch(y, FS, nperseg=min(len(y), 1 << 15))
        fm = f0 * ratio if ratio > 0 else f0
        df = fr_[1] - fr_[0]

        def pw(fc):
            sel = np.abs(fr_ - fc) <= max(fm * 0.04, 2 * df)
            return float(Pw[sel].sum()) if fc < FS / 2 - 100 else 0.0
        harm = sum(pw(k * fm) for k in range(1, 9)) + 1e-30
        out["sub2_db"] = round(10 * np.log10(sum(pw((k + 0.5) * fm) for k in range(0, 8)) / harm + 1e-12), 1)
        out["sub3_db"] = round(10 * np.log10(sum(pw((k + q) * fm) for k in range(0, 8) for q in (1 / 3, 2 / 3)) / harm + 1e-12), 1)
    return out, dict(t=t, cents=cents, lv=lv, good=good)


def score(r):
    if not r.get("speaks", 0):
        return 20.0
    s = 10.0 * r.get("wrong_regime", 0) + 2.0 * min(5, r.get("jumps", 0) or 0) + 10 * max(0, (r.get("off_frac") or 0) - 0.02)
    for k, thr in THR.items():
        v = r.get(k)
        if k != "sub_db" and (v in (None, "") or (isinstance(v, float) and math.isnan(v))):
            continue
        if k == "sub_db":
            for kk in ("sub2_db", "sub3_db"):
                if r.get(kk) not in (None, ""):
                    s += max(0.0, (r[kk] - thr) / 6)
            continue
        s += max(0.0, abs(v) / thr - 1)
    return round(s, 2)


def job(args):
    try:
        return job1(args)
    except Exception as e:  # (one bad note must not lose the run)
        binary, env, inst, key, vel, test, lo, hi, tmpdir = args
        return [dict(inst=inst, key0=key, vel=vel, test=test, key=key, speaks=0, score=20.0, detail=f"error: {e}"[:200])]


def job1(args):
    binary, env, inst, key, vel, test, lo, hi, tmpdir = args
    seq, notes = seq_for(test, key, vel, lo, hi)
    path = os.path.join(tmpdir, f"{inst}_{key}_{vel}_{test}_{os.getpid()}.wav")
    try:
        x = render(binary, inst, seq, env, path)
    finally:
        if os.path.exists(path):
            os.remove(path)
    rows = []
    base = dict(inst=inst, key0=key, vel=vel, test=test)
    if test == "held":
        m, _ = note_metrics(x, 0.0, HOLD, key, steady=True)
        r = {**base, **m}
        r["score"] = score(r)
        rows.append(r)
    elif test == "rep":
        ms = [note_metrics(x, t0, d, k, steady=False)[0] for t0, d, k in notes]
        lv = [m.get("level_db", -200) for m in ms]
        cs = [m["cents"] for m in ms if m.get("cents") not in (None, "")]
        r = {**base, "key": key, "f0": round(f_of(key), 2), "speaks": int(all(m.get("speaks", 0) for m in ms)),
             "level_db": round(float(np.mean(lv)), 2), "rep_spread_db": round(max(lv) - min(lv), 2),
             "rep_cents_spread": round(max(cs) - min(cs), 1) if len(cs) > 1 else "",
             "wrong_regime": int(any(m.get("wrong_regime", 0) for m in ms)),
             "settle_ms": max(m.get("settle_ms", 0) for m in ms),
             "detail": " ".join(f"{m.get('level_db', 0):.1f}dB/{m.get('cents', '?')}c/{m.get('settle_ms', '?')}ms" for m in ms)}
        r["score"] = score(r)
        rows.append(r)
    else:
        ms = []
        for i, (t0, d, k) in enumerate(notes):
            m, tr = note_metrics(x, t0, d, k, steady=False)
            ms.append(m)
        worst = max((m.get("settle_ms", 0) for m in ms[1:]), default=0)
        r = {**base, "key": key, "f0": round(f_of(key), 2), "speaks": int(all(m.get("speaks", 0) for m in ms)),
             "level_db": round(float(np.mean([m.get("level_db", -200) for m in ms])), 2),
             "wrong_regime": int(any(m.get("wrong_regime", 0) for m in ms)), "slur_settle_ms": worst,
             "detail": " ".join(f"{m['key']}:{m.get('cents', '?')}c/{m.get('settle_ms', '?')}ms" for m in ms)}
        r["score"] = score(r)
        rows.append(r)
    for r in rows:
        r["seq"] = seq
    return rows


COLS = ["inst", "test", "key0", "vel", "key", "f0", "speaks", "score", "wrong_regime", "ratio", "cents", "off_frac", "jumps",
        "jitter_c", "wander_c", "drift_c", "shimmer_db", "level_wander_db", "step_db", "range_db", "centroid_hz", "centroid_cv",
        "sub2_db", "sub3_db", "settle_ms", "level_db", "steady_db", "rep_spread_db", "rep_cents_spread", "slur_settle_ms", "detail", "seq"]


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("--bin", default="/home/jyrki/pajupilli/pajupilli")
    ap.add_argument("--mode", choices=list(MODES), default="still")
    ap.add_argument("--env", action="append", default=[], help="K=V, repeatable (on top of the mode's)")
    ap.add_argument("--insts", default=",".join(BRASS))
    ap.add_argument("--vels", default=",".join(map(str, VELS)))
    ap.add_argument("--step", type=int, default=3, help="semitones between keys (default 3)")
    ap.add_argument("--tests", default="held,rep,slur")
    ap.add_argument("--jobs", type=int, default=6)
    ap.add_argument("--out", required=True)
    ap.add_argument("--wav", type=int, default=0, help="keep wavs of the N worst rows in OUT/wav")
    ap.add_argument("--resummarise", action="store_true", help="only rewrite summary.md and levels.csv from OUT/results.csv")
    a = ap.parse_args()
    if a.resummarise:
        rows = []
        for r in csv.DictReader(open(os.path.join(a.out, "results.csv"))):
            for k, v in list(r.items()):
                if k in ("inst", "test", "detail", "seq"):
                    continue
                try:
                    r[k] = (int(v) if v != "" else 0) if k in ("key0", "vel", "key", "speaks", "wrong_regime", "jumps") else float(v) if v != "" else ""
                except ValueError:
                    pass
            rows.append(r)
        insts = sorted({r["inst"] for r in rows}, key=lambda i: BRASS.index(i) if i in BRASS else 99)
        a.insts = ",".join(insts)
        comp = {i: (min(r["key0"] for r in rows if r["inst"] == i), max(r["key0"] for r in rows if r["inst"] == i)) for i in insts}
        env = dict(os.environ); env.update(MODES[a.mode])
        write_summary(rows, a, env, 0, comp)
        print(f"rewrote {a.out}/summary.md")
        return
    binary = os.path.abspath(a.bin)
    os.makedirs(a.out, exist_ok=True)
    env = dict(os.environ)
    env.update(MODES[a.mode])
    for kv in a.env:
        k, v = kv.split("=", 1)
        env[k] = v
    env["PJ_THREADS"] = "1"
    insts = a.insts.split(",")
    vels = [int(v) for v in a.vels.split(",")]
    tests = a.tests.split(",")
    t_start = time.time()
    # Warm the calibrations (one per instrument, in parallel; then cached in ~/.cache/pajupilli by binary + PJ_ env)
    with ProcessPoolExecutor(min(a.jobs, 6)) as ex:
        comp = dict(zip(insts, ex.map(compass, [binary] * len(insts), insts, [env] * len(insts))))
        list(ex.map(render, [binary] * len(insts), insts, [f"on {comp[i][0] + 12} 70, wait 0.1, off {comp[i][0] + 12}" for i in insts],
                    [env] * len(insts), [os.path.join(a.out, f"warm_{i}.wav") for i in insts]))
    for i in insts:
        p = os.path.join(a.out, f"warm_{i}.wav")
        if os.path.exists(p):
            os.remove(p)
    jobs = []
    tmpdir = tempfile.mkdtemp(dir=a.out, prefix="tmp")
    for inst in insts:
        lo, hi = comp[inst]
        keys = list(range(lo, hi + 1, a.step))
        if keys[-1] != hi:
            keys.append(hi)
        for k in keys:
            for v in vels:
                for t in tests:
                    jobs.append((binary, env, inst, k, v, t, lo, hi, tmpdir))
    rows = []
    with ProcessPoolExecutor(min(a.jobs, 6)) as ex:
        for rr in ex.map(job, jobs, chunksize=2):
            rows.extend(rr)
    os.rmdir(tmpdir)
    with open(os.path.join(a.out, "results.csv"), "w", newline="") as f:
        w = csv.DictWriter(f, fieldnames=COLS, extrasaction="ignore")
        w.writeheader()
        for r in rows:
            w.writerow(r)
    write_summary(rows, a, env, time.time() - t_start, comp)
    if a.wav:
        wd = os.path.join(a.out, "wav")
        os.makedirs(wd, exist_ok=True)
        for r in sorted(rows, key=lambda r: -r["score"])[:a.wav]:
            name = f"{r['inst']}_{r['test']}_{r['key0']}_v{r['vel']}.wav"
            subprocess.run([binary, "-inst", r["inst"], "-seq", r["seq"], "-o", os.path.join(wd, name)], env=env,
                           capture_output=True, cwd=os.path.dirname(binary))
    print(f"wrote {a.out}/results.csv and summary.md ({len(rows)} rows, {time.time() - t_start:.0f} s)")


def med(rows, k):
    v = [r[k] for r in rows if r.get(k) not in (None, "") and not (isinstance(r[k], float) and math.isnan(r[k]))]
    return f"{np.median(v):.2f}" if v else "-"


def p90(rows, k):
    v = [(r[k] if k.startswith("sub") else abs(r[k])) for r in rows if r.get(k) not in (None, "") and not (isinstance(r[k], float) and math.isnan(r[k]))]
    return f"{np.percentile(v, 90):.2f}" if v else "-"


def level_map(rows):
    """Held notes' steady level (dB) by (inst, vel, key): the step to the next key up in the grid, and each key's
    soft-to-loud range (the highest velocity's level minus the lowest's)."""
    H = {}
    for r in rows:
        if r["test"] == "held" and r.get("speaks") and r.get("steady_db") not in (None, ""):
            H[(r["inst"], r["vel"], r["key0"])] = r["steady_db"]
    steps, ranges, residuals = [], [], []
    for inst in sorted({k[0] for k in H}):
        vels = sorted({k[1] for k in H if k[0] == inst})
        keys = sorted({k[2] for k in H if k[0] == inst})
        for v in vels:
            ks = [k for k in keys if (inst, v, k) in H]
            for k0, k1 in zip(ks, ks[1:]):
                steps.append(dict(inst=inst, vel=v, key=k0, key_next=k1, step_db=round(H[(inst, v, k1)] - H[(inst, v, k0)], 2)))
            for i, k in enumerate(ks):  # (acceptance A1: the key's level minus the running median of it and its two neighbours)
                nb = [H[(inst, v, ks[j])] for j in (i - 1, i, i + 1) if 0 <= j < len(ks)]
                if len(nb) == 3:
                    residuals.append(dict(inst=inst, vel=v, key=k, res_db=round(H[(inst, v, k)] - float(np.median(nb)), 2)))
        for k in keys:
            have = [v for v in vels if (inst, v, k) in H]
            if len(have) >= 2:
                ranges.append(dict(inst=inst, key=k, soft_db=H[(inst, have[0], k)], loud_db=H[(inst, have[-1], k)],
                                   range_db=round(H[(inst, have[-1], k)] - H[(inst, have[0], k)], 2)))
    return steps, ranges, residuals


def write_summary(rows, a, env, secs, comp):
    L = [f"# stab.py: {a.mode}", "", f"binary `{os.path.abspath(a.bin)}`, env " +
         " ".join(f"{k}={v}" for k, v in sorted(env.items()) if k.startswith("PJ_")) + f"; {len(rows)} rows in {secs:.0f} s", ""]
    L.append("## Per instrument (held notes: median / 90th percentile; rep and slur: counts)")
    L.append("")
    L.append("| inst | compass | mean score | silent | wrong regime | jitter c | wander c | drift c | shimmer dB | step dB | centroid cv % | sub2 dB | settle ms | rep spread dB | slur settle ms |")
    L.append("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for inst in a.insts.split(","):
        R = [r for r in rows if r["inst"] == inst]
        H = [r for r in R if r["test"] == "held"]
        P = [r for r in R if r["test"] == "rep"]
        S = [r for r in R if r["test"] == "slur"]
        L.append(f"| {inst} | {comp[inst][0]}..{comp[inst][1]} | {np.mean([r['score'] for r in R]):.2f} | {sum(1 for r in R if not r.get('speaks'))}/{len(R)} | "
                 f"{sum(r.get('wrong_regime', 0) for r in R)} | {med(H, 'jitter_c')} / {p90(H, 'jitter_c')} | {med(H, 'wander_c')} / {p90(H, 'wander_c')} | "
                 f"{med(H, 'drift_c')} / {p90(H, 'drift_c')} | {med(H, 'shimmer_db')} / {p90(H, 'shimmer_db')} | {med(H, 'step_db')} / {p90(H, 'step_db')} | "
                 f"{med(H, 'centroid_cv')} / {p90(H, 'centroid_cv')} | {med(H, 'sub2_db')} / {p90(H, 'sub2_db')} | {med(H, 'settle_ms')} / {p90(H, 'settle_ms')} | "
                 f"{med(P, 'rep_spread_db')} / {p90(P, 'rep_spread_db')} | {med(S, 'slur_settle_ms')} / {p90(S, 'slur_settle_ms')} |")
    steps, ranges, residuals = level_map(rows)
    with open(os.path.join(a.out, "levels.csv"), "w", newline="") as f:
        w = csv.writer(f)
        w.writerow(["inst", "kind", "key", "key_next", "vel", "db"])
        for s_ in steps:
            w.writerow([s_["inst"], "step", s_["key"], s_["key_next"], s_["vel"], s_["step_db"]])
        for r_ in ranges:
            w.writerow([r_["inst"], "range", r_["key"], "", "", r_["range_db"]])
        for r_ in residuals:
            w.writerow([r_["inst"], "residual", r_["key"], "", r_["vel"], r_["res_db"]])
    L += ["", f"## Level from key to key (held notes' steady level; neighbouring keys of the grid, --step {a.step}) and soft-to-loud range", "",
          "| inst | largest key-to-key steps (key->next @vel: dB) | median abs step dB | keys with abs(residual) > 2 dB (A1), worst | range v-lo..v-hi dB: min / median / max (key of min) | keys under 4 dB range; soft louder than loud |",
          "|---|---|---|---|---|---|"]
    for inst in a.insts.split(","):
        S_ = [x for x in steps if x["inst"] == inst]
        R_ = [x for x in ranges if x["inst"] == inst]
        if not S_:
            continue
        big = sorted(S_, key=lambda x: -abs(x["step_db"]))[:4]
        rr = sorted(R_, key=lambda x: x["range_db"])
        Q_ = [x for x in residuals if x["inst"] == inst]
        badq = [x for x in Q_ if abs(x["res_db"]) > 2]
        wq = max(Q_, key=lambda x: abs(x["res_db"])) if Q_ else None
        L.append(f"| {inst} | " + ", ".join(f"{x['key']}->{x['key_next']} @{x['vel']}: {x['step_db']:+.1f}" for x in big) +
                 f" | {np.median([abs(x['step_db']) for x in S_]):.1f} | {len(badq)}/{len(Q_)}" +
                 (f", {wq['key']} @{wq['vel']}: {wq['res_db']:+.1f}" if wq else "") + " | " +
                 (f"{rr[0]['range_db']:.1f} / {np.median([x['range_db'] for x in rr]):.1f} / {rr[-1]['range_db']:.1f} (key {rr[0]['key']})" if rr else "-") +
                 f" | {sum(1 for x in rr if x['range_db'] < 4)}/{len(rr)}; {sum(1 for x in rr if x['range_db'] < 0)} |")
    L += ["", "## The 25 worst rows", "", "| score | inst | test | key | vel | what |", "|---|---|---|---|---|---|"]
    for r in sorted(rows, key=lambda r: -r["score"])[:25]:
        what = []
        if not r.get("speaks"):
            what.append("does not speak")
        if r.get("wrong_regime"):
            what.append(f"wrong regime (ratio {r.get('ratio', '?')})")
        for k, thr in THR.items():
            v = r.get(k)
            if k != "sub_db" and v not in (None, "") and not (isinstance(v, float) and math.isnan(v)) and abs(v) > thr:
                what.append(f"{k} {v}")
        for kk in ("sub2_db", "sub3_db"):
            if r.get(kk) not in (None, "") and r[kk] > THR["sub_db"]:
                what.append(f"{kk} {r[kk]}")
        if r.get("jumps"):
            what.append(f"jumps {r['jumps']}")
        if r.get("detail"):
            what.append(f"[{r['detail']}]")
        L.append(f"| {r['score']} | {r['inst']} | {r['test']} | {r['key0']} | {r['vel']} | {'; '.join(what)} |")
    open(os.path.join(a.out, "summary.md"), "w").write("\n".join(L) + "\n")


if __name__ == "__main__":
    main()
