"""Fast tests of bodyprint.py (synthetic sounds only). python3 -m pytest -q test_bodyprint.py"""
import numpy as np
import pytest
from scipy.signal import sosfilt
import bodyprint as bp

FS = 48000


def peak_sos(f0, q, g):
    A = 10 ** (g / 40); w = 2 * np.pi * f0 / FS; al = np.sin(w) / (2 * q); c = np.cos(w)
    b = np.array([1 + al * A, -2 * c, 1 - al * A]); a = np.array([1 + al / A, -2 * c, 1 - al / A])
    return np.concatenate([b / a[0], a / a[0]])[None]


def body_noise(peaks, secs=3.0, seed=0):
    x = np.random.default_rng(seed).standard_normal(int(secs * FS))
    for f0, q, g in peaks: x = sosfilt(peak_sos(f0, q, g), x)
    return np.stack([x, x], 1)


BODY_A = [(300, 10, 12), (1100, 12, 10), (3000, 8, 8)]
BODY_B = [(450, 10, 12), (1600, 12, 10), (2200, 8, 8)]


def test_grid_spans_the_range():
    f = 2 ** bp.GRID
    assert f[0] == pytest.approx(100, rel=1e-6) and 7800 < f[-1] < 8000
    assert np.allclose(np.diff(bp.GRID), bp.STEP)


def test_ltas_of_a_sine_peaks_at_its_frequency():
    t = np.arange(FS) / FS
    L = bp.ltas(np.sin(2 * np.pi * 1000 * t))
    assert abs(2 ** bp.GRID[np.argmax(L)] - 1000) / 1000 < 0.02


def test_ltas_mono_and_stereo_agree():
    x = body_noise(BODY_A, secs=1.0)
    assert np.allclose(bp.ltas(x), bp.ltas(x[:, 0]))


def test_ltas_of_a_short_sound_does_not_fail():
    assert np.all(np.isfinite(bp.ltas(np.ones(100))))


def test_broad_of_a_line_is_the_line_inside():
    L = 3.0 * np.arange(len(bp.GRID)) * bp.STEP
    B = bp.broad(L)
    h = int(round(bp.SMOOTH / bp.STEP / 2))
    assert np.allclose(B[h:-h], L[h:-h])


def test_white_noise_print_is_flat_and_a_body_shows():
    a, w = bp.fine(np.random.default_rng(1).standard_normal(3 * FS))
    assert np.sqrt(np.average(a ** 2, weights=w)) < 0.6
    a, w = bp.fine(body_noise([(700, 10, 12)]))
    assert abs(2 ** bp.GRID[np.argmax(a)] - 700) / 700 < 0.03
    assert a.max() > 5


def test_fine_weights_quiet_bands_out():
    # (a steep low-pass: the top falls 60 dB under; it has no say)
    from scipy.signal import butter
    x = sosfilt(butter(8, 800, fs=FS, output='sos'), np.random.default_rng(2).standard_normal(3 * FS))
    a, w = bp.fine(x)
    f = 2 ** bp.GRID
    assert w[f < 500].min() == 1.0
    assert w[f > 6000].max() == 0.0


def test_corr_properties():
    rng = np.random.default_rng(3)
    a = rng.standard_normal(100); w = np.ones(100)
    assert bp.corr(a, a, w) == pytest.approx(1)
    assert bp.corr(a, -a, w) == pytest.approx(-1)
    assert bp.corr(a, 3 * a + 7, w) == pytest.approx(1)
    assert bp.corr(a, a, np.zeros(100)) == 0.0
    assert bp.corr(a, np.zeros(100), w) == 0.0
    b = a.copy(); b[50:] = rng.standard_normal(50)
    w2 = np.zeros(100); w2[:50] = 1
    assert bp.corr(a, b, w2) == pytest.approx(1)


def test_a_body_is_named_by_its_print_through_other_music():
    """Two bodies' prints from noise; a 'piece' through body A with a different tilt and some notes of its own is
    closer to A's print than to B's."""
    prints = {'A': bp.fine(body_noise(BODY_A, seed=4))[0], 'B': bp.fine(body_noise(BODY_B, seed=5))[0]}
    t = np.arange(3 * FS) / FS
    notes = sum(0.3 * np.sin(2 * np.pi * f * t) for f in (220, 330, 495))
    x = body_noise(BODY_A, seed=6)[:, 0] + notes
    from scipy.signal import butter
    x = sosfilt(butter(1, 2000, fs=FS, output='sos'), x)   # (another tilt: another room, other notes)
    s = bp.scores(x, prints=prints)
    assert s['A'] > 0.3 and s['A'] > s['B'] + 0.3


def test_scores_restricted_to_names():
    prints = {'A': bp.fine(body_noise(BODY_A, seed=4))[0], 'B': bp.fine(body_noise(BODY_B, seed=5))[0]}
    assert set(bp.scores(body_noise(BODY_A, secs=1), names=['B'], prints=prints)) == {'B'}


def test_library_builds_and_caches(tmp_path, monkeypatch):
    from scipy.io import wavfile
    monkeypatch.setattr(bp.common, 'WORK', str(tmp_path))
    monkeypatch.setattr(bp, 'CACHE', str(tmp_path / 'bp.npz'))
    wavfile.write(str(tmp_path / 'lib_violin_v80.wav'), FS, body_noise(BODY_A, secs=1).astype(np.float32))
    P = bp.library(['violin', 'cello'], vels=(80,))
    assert set(P) == {'violin'} and (tmp_path / 'bp.npz').exists()
    (tmp_path / 'lib_violin_v80.wav').unlink()
    P2 = bp.library(['violin'], vels=(80,))      # (from the cache now)
    assert np.allclose(P2['violin'], P['violin'])
