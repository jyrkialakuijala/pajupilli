"""kierros' shared pieces: the instruments, pajupilli's render, the spectrogram."""
import os, subprocess, shutil
import numpy as np
from scipy.io import wavfile
from scipy.signal import stft

HERE = os.path.dirname(os.path.abspath(__file__))
PJ = os.path.abspath(HERE + '/../..')
WORK = HERE + '/work'
os.makedirs(WORK, exist_ok=True)
SNAP = WORK + '/pajupilli.snapshot'
FS = 48000
HOP = 480                     # (10 ms frames)
ROOM = os.environ.get('KROOM', 'smallhall')
# literal playing: the written times and velocities, so the score is the truth; each stroke its own noise
ENV = dict(PJ_DIRECTOR='0', PJ_LINES='0', PJ_RUBATO='0', PJ_NOTE_SEEDS='1', PJ_PLAY_VELMEDIAN='127', PJ_AUTO_VOLUME='0')

# name: (GM program, lowest key, highest key)
INST = {
    'piano': (0, 21, 108), 'epiano': (4, 28, 103), 'harpsichord': (6, 29, 89), 'vibraphone': (11, 53, 89),
    'marimba': (12, 45, 96), 'organ': (19, 36, 96), 'nylon': (24, 40, 83), 'steel': (25, 40, 83),
    'jazzguitar': (26, 40, 83), 'acbass': (32, 28, 55), 'violin': (40, 55, 100), 'viola': (41, 48, 88),
    'cello': (42, 36, 76), 'contrabass': (43, 28, 60), 'pizzicato': (45, 36, 88), 'harp': (46, 24, 103),
    'strings': (48, 36, 96), 'choir': (52, 48, 79), 'trumpet': (56, 54, 82), 'trombone': (57, 40, 72),
    'tuba': (58, 28, 58), 'horn': (60, 41, 77), 'altosax': (65, 49, 81), 'oboe': (68, 58, 91),
    'bassoon': (70, 34, 72), 'clarinet': (71, 50, 91), 'flute': (73, 60, 96), 'recorder': (74, 72, 98),
}
FAMILY = dict(piano='keys', epiano='keys', harpsichord='keys', vibraphone='mallet', marimba='mallet', organ='organ',
              nylon='guitar', steel='guitar', jazzguitar='guitar', acbass='bass', violin='bowed', viola='bowed',
              cello='bowed', contrabass='bowed', pizzicato='plucked', harp='plucked', strings='bowed', choir='voice',
              trumpet='brass', trombone='brass', tuba='brass', horn='brass', altosax='reed', oboe='reed',
              bassoon='reed', clarinet='reed', flute='flute', recorder='flute')
PROG2NAME = {p: n for n, (p, _, _) in INST.items()}


def snapshot():
    """One copy of pajupilli for all of a run's renders (other sessions rebuild the binary meanwhile)."""
    if not os.path.exists(SNAP): shutil.copy2(PJ + '/pajupilli', SNAP)
    return SNAP


def render(src, out, secs=None, room=None, extra=None):
    src, out = os.path.abspath(src), os.path.abspath(out)
    if os.path.exists(out): return out
    tmp = out + '.full.wav'
    r = subprocess.run([snapshot(), '-play', src, '-room', room or ROOM, '-o', tmp],
                       env={**os.environ, **ENV, **(extra or {})}, capture_output=True, cwd=PJ)
    if r.returncode or not os.path.exists(tmp):
        raise RuntimeError('render %s: %s' % (src, r.stderr.decode('utf-8', 'replace')[-800:]))
    fs, x = wavfile.read(tmp)
    x = x.astype(np.float32) / (32768 if x.dtype == np.int16 else 1)
    if secs:
        n = int(secs * fs); x = np.concatenate([x, np.zeros((max(0, n - len(x)), x.shape[1]), np.float32)])[:n]
    wavfile.write(out, fs, x); os.remove(tmp)
    return out


def load(p):
    fs, x = wavfile.read(p)
    x = x.astype(np.float64) / (32768 if x.dtype == np.int16 else 1)
    return x if x.ndim == 2 else np.stack([x, x], 1)


# ---- the spectrogram: 1/3 semitone bands from MIDI 21 (27.5 Hz) to 132 (~16.7 kHz), magnitudes, 10 ms frames ----
BPS = 3
LO, HI = 21, 132
CENT = LO + np.arange((HI - LO) * BPS) / BPS          # (each band's centre as a key)
NB = len(CENT)
_FB = None


def _fb():
    global _FB
    if _FB is None:
        _FB = []
        fc = 440 * 2 ** ((CENT - 69) / 12)
        for n, lo, hi in ((16384, 0, 130), (8192, 130, 520), (4096, 520, 2000), (2048, 2000, 1e9)):
            f = np.arange(n // 2 + 1) * FS / n
            W = np.zeros((NB, len(f)))
            for j in range(NB):
                a = 440 * 2 ** ((CENT[j] - 1 / BPS - 69) / 12); c = fc[j]; b = 440 * 2 ** ((CENT[j] + 1 / BPS - 69) / 12)
                W[j] = np.clip(np.minimum((f - a) / (c - a), (b - f) / (b - c)), 0, None)
            sel = (fc >= lo) & (fc < hi)
            W[~sel] = 0
            # (a band narrower than a bin still takes its nearest bin)
            for j in np.flatnonzero(sel & (W.sum(1) == 0)): W[j, int(round(fc[j] * n / FS))] = 1
            _FB.append((n, W / np.maximum(W.sum(1, keepdims=True), 1e-9)))
    return _FB


def spec(x):
    """Magnitude per band and frame (NB, T)."""
    if x.ndim == 2: x = x.mean(1)
    T = len(x) // HOP + 1
    out = np.zeros((NB, T))
    for n, W in _fb():
        rows = np.flatnonzero(W.sum(1) > 0)
        if not len(rows): continue
        _, _, Z = stft(x, FS, window='hann', nperseg=n, noverlap=n - HOP, boundary='even', padded=True)
        M = np.abs(Z) * n / 2
        m = min(M.shape[1], T)
        out[rows, :m] = np.sqrt(W[rows] @ (M[:, :m] ** 2))
    return out
