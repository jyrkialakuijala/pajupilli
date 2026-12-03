#!/usr/bin/env python3
"""The director hears a recording (a cheat, to learn from): each part's notes' levels and vibrato
read from a recording of the piece, for the director to take instead of its own reading.

    tools/hearrec.py RECORDING.wav PIECE.mid OUT.heard [--rounds 3] [--keep DIR]

PIECE.mid holds the parts on their own channels, its notes at the recording's times (a
transcription of it). For every note of every part the recording is read where that note's
harmonics 1 .. 4 sound and no other part's do: its level at its start, middle and end (thirds of
the note), and on longer notes its vibrato's rate and depth (the 2nd harmonic under 500 Hz, the
1st above). Then pajupilli plays the piece with the director hearing OUT.heard (PJ_HEARD), the
render is read the same way, and the file is corrected by what is still apart (each note, each
part's balance against the others, each part's vibrato), `--rounds` times. Levels are on the
director's line scale (dB, 0 as written: a unit of 20 dB).

How a note joins the next of its part (a written join, at most 80 ms apart): the part's own
harmonics through the change against the notes either side; more than 10 dB down, it was
detached (a bow lifted or a stroke parted), else bound.

OUT.heard: one line a note: channel tick key start-dB mid-dB end-dB vibrato-depth-x vibrato-rate-x
join (1 bound, 0 detached, -1 the director's own).
"""
import argparse, os, subprocess, sys, tempfile
import numpy as np
from scipy.io import wavfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def read_midi(path):
    """Per channel: notes (on_s, off_s, key, vel, on_tick), from a MIDI file with its tempo map."""
    b = open(path, 'rb').read()
    tpq = int.from_bytes(b[12:14], 'big')
    i, raw, tempos = 14, [], []
    while i < len(b) - 8:
        if b[i:i + 4] != b'MTrk':
            i += 1
            continue
        n = int.from_bytes(b[i + 4:i + 8], 'big')
        t = b[i + 8:i + 8 + n]
        i += 8 + n
        j = rs = tick = 0
        on = {}

        def vlq():
            nonlocal j
            v = 0
            while t[j] & 0x80:
                v = (v << 7) | (t[j] & 0x7f)
                j += 1
            v = (v << 7) | t[j]
            j += 1
            return v
        while j < len(t):
            tick += vlq()
            st = t[j]
            if st & 0x80:
                j += 1
                rs = st
            else:
                st = rs
            if st == 0xFF:
                ty = t[j]
                j += 1
                ln = vlq()
                if ty == 0x51:
                    tempos.append((tick, int.from_bytes(t[j:j + 3], 'big')))
                j += ln
            elif st in (0xF0, 0xF7):
                j += vlq()
            else:
                hi, ch = st & 0xF0, st & 15
                if hi in (0xC0, 0xD0):
                    j += 1
                    continue
                k, v = t[j], t[j + 1]
                j += 2
                if hi == 0x90 and v > 0:
                    on[(ch, k)] = (tick, v)
                elif hi in (0x80, 0x90) and (ch, k) in on:
                    s, vv = on.pop((ch, k))
                    raw.append((ch, s, tick, k, vv))
    tempos = sorted(tempos) or [(0, 500000)]

    def sec(tk):
        t0, last, us = 0.0, 0, 500000
        for tt, u in tempos:
            if tt > tk:
                break
            t0 += (tt - last) * us / tpq / 1e6
            last, us = tt, u
        return t0 + (tk - last) * us / tpq / 1e6
    parts = {}
    for ch, s, e, k, v in raw:
        if ch != 9:
            parts.setdefault(ch, []).append((sec(s), sec(e), k, v, s))
    for p in parts.values():
        p.sort()
    return parts


def f0(k):
    return 440 * 2 ** ((k - 69) / 12)


def mono(path):
    fs, x = wavfile.read(path)
    x = x.astype(float)
    if np.issubdtype(x.dtype, np.integer):
        x /= 32768
    return fs, (x.mean(1) if x.ndim > 1 else x)


def levels(path, parts):
    """{(ch, i): (start, mid, end) dB} for each note heard clear of the other parts."""
    fs, x = mono(path)
    N, hop = 4096, 480
    w = np.hanning(N)
    nf = (len(x) - N) // hop
    S = np.array([np.abs(np.fft.rfft(x[i * hop:i * hop + N] * w)) ** 2 for i in range(nf)])
    tf = (np.arange(nf) * hop + N / 2) / fs
    alln = [(on, off, k, ch) for ch, p in parts.items() for on, off, k, v, tk in p]
    out = {}
    for ch, p in parts.items():
        for i, (on, off, k, v, tk) in enumerate(p):
            fr = np.where((tf >= on) & (tf < off))[0]
            if len(fr) < 3:
                continue
            others = [f0(kk) for a, b, kk, cc in alln if cc != ch and a < off and b > on]
            lev = np.zeros(len(fr))
            for n in range(1, 5):
                fn = n * f0(k)
                if any(abs(fn / (m * o) - 1) < 0.025 for o in others for m in range(1, 9)):
                    continue
                j = int(round(fn * N / fs))
                lev += S[fr, j - 2:j + 3].sum(1)
            if not lev.any():
                continue
            L = 10 * np.log10(lev + 1e-20)
            q = max(1, len(L) // 3)
            out[(ch, i)] = (float(np.mean(L[:q])), float(np.mean(L[q:len(L) - q] if len(L) > 2 * q else L)), float(np.mean(L[-q:])))
    return out


def vibratos(path, parts, minlen=0.6):
    """{(ch, i): (rate Hz, depth cents)} for the longer notes."""
    fs, x = mono(path)
    N, hop = 4096, 240
    w = np.hanning(N)
    out = {}
    for ch, p in parts.items():
        for i, (on, off, k, v, tk) in enumerate(p):
            if off - on < minlen:
                continue
            f = f0(k)
            h = 2 if f < 500 else 1
            cents = []
            for t in np.arange(on + 0.05, off - 0.05, hop / fs):
                a0 = int(t * fs - N / 2)
                if a0 < 0 or a0 + N > len(x):
                    continue
                X = np.abs(np.fft.rfft(x[a0:a0 + N] * w, 4 * N))
                df = fs / (4 * N)
                lo, hi = int(h * f * 2 ** (-0.6 / 12) / df), int(h * f * 2 ** (0.6 / 12) / df) + 1
                j = lo + int(np.argmax(X[lo:hi]))
                a, b, c = np.log(X[j - 1:j + 2] + 1e-12)
                den = a - 2 * b + c
                d = 0.5 * (a - c) / den if den < 0 else 0
                fr = (j + d) * df
                if fr > 0:
                    cents.append(1200 * np.log2(fr / (h * f)))
            c = np.array(cents)
            if len(c) < 60:
                continue
            cd = c - np.convolve(c, np.ones(41) / 41, 'same')
            core = cd[20:-20]
            sp = np.abs(np.fft.rfft(core * np.hanning(len(core)), 8 * len(core)))
            fq = np.fft.rfftfreq(8 * len(core), hop / fs)
            sel = (fq > 3) & (fq < 9)
            out[(ch, i)] = (float(fq[sel][np.argmax(sp[sel])]), float(np.sqrt(2) * np.std(core)))
    return out


def joins(path, parts):
    """{(ch, i): 1 bound to the next note, 0 detached} for written joins."""
    fs, x = mono(path)
    N = 4096
    w = np.hanning(N)

    def lev(t, k):
        i = int(t * fs - N / 2)
        if i < 0 or i + N > len(x):
            return 1e-20
        X = np.abs(np.fft.rfft(x[i:i + N] * w)) ** 2
        return sum(X[int(round(n * f0(k) * N / fs)) - 2:int(round(n * f0(k) * N / fs)) + 3].sum() for n in (1, 2, 3))
    out = {}
    for ch, p in parts.items():
        for i, ((a0, a1, k0, _, _), (b0, b1, k1, _, _)) in enumerate(zip(p, p[1:])):
            if b0 - a1 > 0.08 or a1 - a0 < 0.25 or b1 - b0 < 0.25:
                continue
            through = min(lev(t, k0) + lev(t, k1) for t in np.arange(b0 - 0.12, b0 + 0.12, 0.02))
            side = 0.5 * (lev(b0 - 0.2, k0) + lev(b0 + 0.2, k1))
            out[(ch, i)] = 0 if 10 * np.log10(through / side + 1e-12) < -10 else 1
    return out


def write(path, parts, heard, join):
    with open(path, 'w') as o:
        for (ch, i), (a, m, e, vd, vr) in sorted(heard.items()):
            on, off, k, v, tk = parts[ch][i]
            o.write(f'{ch} {tk} {k} {a:.2f} {m:.2f} {e:.2f} {vd:.3f} {vr:.3f} {join.get((ch, i), -1)}\n')


def render(mid, heard_path, wav, extra):
    env = dict(os.environ, PJ_HEARD=heard_path)
    r = subprocess.run([os.path.join(ROOT, 'pajupilli'), '-play', mid, '-o', wav] + extra, env=env, capture_output=True, text=True, cwd=ROOT)
    return r.stderr + r.stdout


def report(tag, rec, ours, parts):
    rows = []
    for ch in sorted(parts):
        ks = [key for key in rec if key[0] == ch and key in ours]
        if len(ks) < 5:
            continue
        r = np.array([rec[key][1] for key in ks])
        p = np.array([ours[key][1] for key in ks])
        rows.append((ch, len(ks), np.corrcoef(r, p)[0, 1], np.std((r - r.mean()) - (p - p.mean())), np.median(r) - np.median(p)))
    off = np.mean([x[4] for x in rows])
    print(f'  {tag}: ' + '; '.join(f'ch {ch + 1}: corr {c:.2f}, apart {d:.1f} dB, balance {b - off:+.1f}' for ch, n, c, d, b in rows))


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('recording')
    ap.add_argument('midi')
    ap.add_argument('out')
    ap.add_argument('--rounds', type=int, default=3)
    ap.add_argument('--keep', default=None, help='keep the renders here')
    ap.add_argument('--args', default='', help='more pajupilli options')
    a = ap.parse_args()
    parts = read_midi(a.midi)
    rec = levels(a.recording, parts)
    rvib = vibratos(a.recording, parts)
    join = joins(a.recording, parts)
    print(f'{len(rec)} notes heard clear in the recording, {len(rvib)} with a vibrato read, '
          f'{len(join)} joins read ({sum(1 for v in join.values() if v == 0)} detached)')
    # First: each part's notes about its own median, the parts as balanced as the recording
    # (measured alike, so a register's bias is the same in both: the loop takes it out).
    heard = {}
    med = {ch: np.median([v[1] for kk, v in rec.items() if kk[0] == ch]) for ch in parts if any(kk[0] == ch for kk in rec)}
    allmed = np.mean(list(med.values()))
    for key, (s, m, e) in rec.items():
        base = med[key[0]] + 0.0 * (med[key[0]] - allmed)
        heard[key] = [s - base, m - base, e - base, 1.0, 1.0]
    tmp = a.keep or tempfile.mkdtemp()
    os.makedirs(tmp, exist_ok=True)
    for rnd in range(a.rounds + 1):
        write(a.out, parts, heard, join)
        wav = os.path.join(tmp, f'round{rnd}.wav')
        log = render(a.midi, os.path.abspath(a.out), wav, a.args.split())
        ours = levels(wav, parts)
        ovib = vibratos(wav, parts)
        report(f'round {rnd}', rec, ours, parts)
        if rnd == a.rounds:
            break
        # Each part: its balance (median), each note's level at its three points; a part's vibrato
        # rate by its median, each note's depth by its own reading (else the part's median).
        for ch in parts:
            ks = [key for key in rec if key[0] == ch and key in ours]
            if len(ks) < 5:
                continue
            dr = np.median([rec[key][1] for key in ks]) - np.median([ours[key][1] for key in ks])
            dall = np.mean([np.median([rec[key][1] for key in rec if key[0] == c and key in ours]) -
                            np.median([ours[key][1] for key in rec if key[0] == c and key in ours]) for c in parts
                            if sum(1 for key in rec if key[0] == c and key in ours) >= 5])
            for key in ks:
                for j in range(3):
                    err = (rec[key][j] - ours[key][j]) - dall
                    heard[key][j] = float(np.clip(heard[key][j] + 0.7 * err, -18, 18))
            vk = [key for key in rvib if key[0] == ch and key in ovib]
            if vk:
                rate = np.median([rvib[key][0] for key in vk]) / max(1e-3, np.median([ovib[key][0] for key in vk]))
                dep = np.median([rvib[key][1] for key in vk]) / max(1e-3, np.median([ovib[key][1] for key in vk]))
                for key in [kk for kk in heard if kk[0] == ch]:
                    own = rvib[key][1] / max(0.5, ovib[key][1]) if key in rvib and key in ovib else dep
                    heard[key][3] = float(np.clip(heard[key][3] * own ** 0.7, 0.2, 5))
                    heard[key][4] = float(np.clip(heard[key][4] * rate, 0.6, 1.6))
                r1 = np.median([rvib[key][1] for key in vk]); o1 = np.median([ovib[key][1] for key in vk])
                print(f'    ch {ch + 1} vibrato: recording {np.median([rvib[key][0] for key in vk]):.1f} Hz {r1:.1f} c, '
                      f'ours {np.median([ovib[key][0] for key in vk]):.1f} Hz {o1:.1f} c')
    print('wrote', a.out)


if __name__ == '__main__':
    main()
