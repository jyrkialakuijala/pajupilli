"""Cuts, levels, tunes and loops the rendered notes, and packs them: see tones.py."""
import struct
import numpy as np
from scipy.signal import resample_poly

HEAD, LOOP, JOIN = 0.7, 2.3, 0.35  # s: a held tone's beginning, its loop, and how long the loop's end runs into its start


def pitch(x, hz, rate, overtones=12):
    """The pitch near hz (within 60 cents) that best explains the first 12 overtones; hz itself where no pitch is clear."""
    n = min(len(x), rate * 2)
    spec = np.abs(np.fft.rfft(x[:n] * np.hanning(n), 4 * rate * 2))
    per = 4 * 2  # (bins a hertz)
    cents = np.arange(-60, 61, 1.0)
    score = np.zeros(len(cents))
    for k in range(1, overtones + 1):
        f = hz * k * np.exp2(cents / 1200)
        if f[-1] < rate / 2 - 10:
            score += np.log(1e-9 + np.interp(f * per, np.arange(len(spec)), spec) / (spec.max() + 1e-12) + 1e-3)
    score = np.convolve(np.pad(score, 3, "edge"), np.ones(7) / 7, "valid")
    return hz * np.exp2(cents[int(np.argmax(score))] / 1200)


def loop(x, rate):
    """x cut so that it can run head, loop, loop, ...: the loop's length is the one whose join is best in phase."""
    head, join = int(HEAD * rate), int(JOIN * rate)
    start = x[head - join:head]  # (what comes before the loop's first sample, that its end must turn into)
    best, at = -2, 0
    for end in range(int((HEAD + LOOP - 0.5) * rate), min(len(x), int((HEAD + LOOP + 0.3) * rate))):
        y = x[end - join:end:7]
        c = float(np.dot(y, start[::7]) / (np.linalg.norm(y) * np.linalg.norm(start[::7]) + 1e-12))
        if c > best:
            best, at = c, end
    out = x[:at].copy()
    w = 0.5 - 0.5 * np.cos(np.pi * (np.arange(join) + 0.5) / join)
    even = 1 / np.sqrt(w * w + (1 - w) ** 2 + 2 * w * (1 - w) * max(best, 0))  # (the same power through the join, however alike they are)
    out[at - join:at] = (x[at - join:at] * (1 - w) + start * w) * even
    return out, head, best


def squeeze(x):
    """8 bits a sample, a scale for every 32: the bytes, the scales as steps of 0.5 dB under full scale."""
    x = np.pad(x, (0, -len(x) % 32)).reshape(-1, 32)
    top = np.maximum(np.abs(x).max(1), 10 ** (-100 / 20))
    code = np.clip(np.floor(-20 * np.log10(np.minimum(top, 1)) / 0.5), 0, 200)
    scale = 10 ** (-0.5 * code / 20)
    return code.astype(np.uint8), np.clip(np.round(x / scale[:, None] * 127), -127, 127).astype(np.int8)


def straighten(x, hz, rate):
    """x with its pitch held still at hz: read along the phase of its own fundamental, so that a vibrato is gone (the engine has one)."""
    n = len(x)
    spec, f = np.fft.fft(x), np.fft.fftfreq(n, 1 / rate)
    band = np.exp(-0.5 * (np.maximum(np.abs(f - hz) - 0.12 * hz, 0) / (0.06 * hz)) ** 2) * (f > 0)
    turns = np.unwrap(np.angle(np.fft.ifft(spec * band))) / (2 * np.pi)
    turns = np.maximum.accumulate(turns + 1e-9 * np.arange(n))
    even = np.arange(turns[0], turns[-1], hz / rate)
    from scipy.interpolate import CubicSpline
    fine = resample_poly(x, 4, 1)
    return CubicSpline(np.arange(len(fine)) / 4, fine)(np.interp(even, turns, np.arange(n)))


def bridge(x, rate):
    """Towards the bridge: the bow's place there leaves the string its high overtones and thins its low ones (a shelf, +9 dB over 1500 Hz)."""
    f = np.fft.rfftfreq(len(x), 1 / rate)
    u = (f / 1500) ** 2
    return np.fft.irfft(np.fft.rfft(x) * np.sqrt((1 + 8 * u) / (1 + u)) * np.sqrt((0.25 + (f / 250) ** 2) / (1 + (f / 250) ** 2)), len(x))


def pack(places, jobs, order, apart, into):
    from scipy.io import wavfile
    tones, FS = [], 48000
    for name, (_, keys, _, held, _) in jobs.items():
        found = sorted((p for w in places for p in w.rglob(f"{name}.wav")), key=lambda p: p.stat().st_mtime)
        if not found:
            print(name, "is missing")
            continue
        player, bright = name.split("-")[0], name.endswith("-bright")
        fs, y = wavfile.read(found[-1])
        assert fs == FS
        whole = resample_poly(y[:, 0].astype(float), 1, 2)
        if name == "strings-bright":
            whole = bridge(whole, FS // 2)
        said, size = [], 0
        for i, key in enumerate(keys):
            rate = FS // 2
            # (1 s before the first; its true beginning, found by the level)
            part = whole[max(0, int((1 + i * apart - 0.3) * rate)):int((1 + i * apart + (5.4 if held or player in ("cymbals", "bassdrum") else 4.5)) * rate)].copy()
            top = np.abs(part).max() if len(part) > 60000 else 0
            if top < 1e-5:
                said.append(f"{key} SILENT")
                continue
            on = max(0, int(np.argmax(np.abs(part) > 0.02 * top)) - int(0.004 * rate))
            part, nominal = part[on:], 440 * 2 ** ((key - 69) / 12)
            power = np.abs(np.fft.rfft(part)) ** 2
            f = np.fft.rfftfreq(len(part), 1 / rate)
            for low in (12000, 16000):  # (the lowest rate that leaves out less than -55 dB)
                if power[f > 0.46 * low].sum() < 10 ** -5.5 * power.sum():
                    part, rate = resample_poly(part, low, rate), low
                    break
            part[:24] *= np.linspace(0, 1, 24)
            if held:
                if name.split("-")[-1] in ("men", "women", "profondo") or player in ("cello", "piccolo", "altoflute", "bassflute"):
                    part = straighten(part[int(0.05 * rate):], nominal, rate)
                part, head, alike = loop(part, rate)
                if alike < 0.5 and player not in ("strings", "choir"):  # (one player's loop that does not close: not usable)
                    said.append(f"{key} DROPPED {alike:.2f}")
                    continue
                part *= 0.1 / np.sqrt(np.mean(part[head:] ** 2))
                hz = pitch(part[head:], nominal, rate)
                said.append(f"{key} {1200 * np.log2(hz / nominal):+.0f}c {alike:.2f}")
            else:
                level = np.sqrt(np.convolve(part ** 2, np.ones(480) / 480, "same"))
                loud = level.max()
                last = min(len(part), int((4.7 if player in ("cymbals", "bassdrum") else 2.2) * rate), int(np.nonzero(level > loud * 10 ** (-42 / 20))[0][-1]) + 480)
                part, head = part[:last], 0
                fade = min(last // 4, int((1.2 if player in ("cymbals", "bassdrum") else 0.3) * rate))
                part[-fade:] *= 0.5 + 0.5 * np.cos(np.pi * np.arange(fade) / fade)
                part *= 0.2 / loud
                # (a bar's overtones are not harmonic: its own note only; a bell's note is a virtual one)
                hz = 0 if player in ("castanets", "cymbals", "bassdrum") else nominal if player == "bells" else pitch(part[int(0.02 * rate):], nominal, rate, 1)
                said.append(f"{key} {1200 * np.log2(hz / nominal) if hz else 0:+.0f}c {last / rate:.1f}s")
            peak = np.abs(part).max()
            if peak > 0.99:
                part *= 0.99 / peak
            tones.append((order.index(player) | bright << 8 | name.endswith("-straight") << 9, head, hz, rate, *squeeze(part)))
            size += len(tones[-1][5].ravel())
        print(f"{name} ({size / 1000:.0f} kB): " + ", ".join(said))
    out = struct.pack("<II", 0x324E4F54, len(tones))
    for number, head, hz, rate, code, body in tones:
        out += struct.pack("<IIIff", number, len(code), head, hz, rate)
    for *_, code, body in tones:
        out += code.tobytes() + body.tobytes()
    into.write_bytes(out)
    print(f"{into}: {len(tones)} tones, {len(out) / 1e6:.2f} MB")
