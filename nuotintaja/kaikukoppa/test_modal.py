"""Fast tests of modal.py (synthetic signals only: no corpus, no model files). python3 -m pytest -q test_modal.py"""
import json
import numpy as np
import pytest
from scipy.signal import sosfreqz, sosfilt
import modal

FS = 48000


def db_at(sos, f):
    w, h = sosfreqz(np.atleast_2d(sos), worN=np.atleast_1d(f), fs=FS)
    return 20 * np.log10(np.abs(h))


def synth_H(f, modes, tilt=-6.0):
    """A body response: a tilt of dB per octave around 500 Hz times peaking boosts."""
    A = tilt * np.log2(np.maximum(f, 1) / 500)
    H = 10 ** (A / 20) + 0j
    for m in modes:
        _, h = sosfreqz(modal.peaking(m['f'], m['q'], m['gain'])[None], worN=f, fs=FS)
        H = H * h
    return H


F = np.fft.rfftfreq(3 * FS, 1 / FS)   # (3 s: a third of a hertz)


@pytest.mark.parametrize('f0,q,g', [(300, 20, 10), (1500, 40, 6), (120, 8, 12), (4000, 60, -8)])
def test_peaking_gain_at_centre_and_far(f0, q, g):
    s = modal.peaking(f0, q, g)
    assert abs(db_at(s, f0)[0] - g) < 0.01
    assert abs(db_at(s, f0 * 8 if f0 * 8 < 20000 else f0 / 8)[0]) < 0.3


def test_peaking_half_gain_width_is_f0_over_q():
    f0, q, g = 800.0, 25.0, 12.0
    s = modal.peaking(f0, q, g)
    ff = np.linspace(f0 * 0.8, f0 * 1.2, 40001)
    a = db_at(s, ff)
    above = ff[a >= g / 2]
    bw = above[-1] - above[0]
    assert abs(bw - f0 / q) / (f0 / q) < 0.05


@pytest.mark.parametrize('f0,q,g', [(200, 30, 9), (2500, 12, 15), (95, 60, 6)])
def test_cut_is_exact_inverse_of_boost(f0, q, g):
    x = np.zeros(48000); x[0] = 1
    y = sosfilt(np.stack([modal.peaking(f0, q, g), modal.peaking(f0, q, -g)]), x)
    assert np.max(np.abs(y - x)) < 1e-9


@pytest.mark.parametrize('g', [3, 12, -12])
def test_peaking_is_stable_and_minimum_phase(g):
    s = modal.peaking(330, 80, g)
    zeros = np.roots(s[:3]); poles = np.roots(s[3:])
    assert np.all(np.abs(poles) < 1) and np.all(np.abs(zeros) < 1)


def test_baseline_of_a_tilt_is_the_tilt():
    A = -6 * np.log2(np.maximum(F, 1) / 500)
    B = modal.baseline(F, A)
    m = (F > 100) & (F < 10000)
    assert np.max(np.abs(B[m] - A[m])) < 0.3


def test_baseline_ignores_a_narrow_peak():
    A = np.zeros_like(F); A[(F > 995) & (F < 1005)] = 20
    B = modal.baseline(F, A)
    assert abs(B[np.argmin(np.abs(F - 1000))]) < 0.5


def test_find_modes_recovers_frequency_q_gain():
    truth = [dict(f=300.0, q=20.0, gain=10.0), dict(f=1210.0, q=40.0, gain=8.0), dict(f=3300.0, q=15.0, gain=6.0)]
    got = modal.find_modes(F, synth_H(F, truth))
    assert len(got) == 3
    for t in truth:
        m = min(got, key=lambda m: abs(m['f'] - t['f']))
        assert abs(m['f'] - t['f']) / t['f'] < 0.003
        assert abs(m['q'] - t['q']) / t['q'] < 0.15
        assert abs(m['gain'] - t['gain']) < 1.5
    assert [m['gain'] for m in got] == sorted([m['gain'] for m in got], reverse=True)


def test_find_modes_leaves_out_strings_low_end_and_dips():
    truth = [dict(f=500.0, q=400.0, gain=10.0),    # (a string's Q)
             dict(f=60.0, q=10.0, gain=10.0),      # (under the box's lowest resonance)
             dict(f=900.0, q=20.0, gain=-10.0),    # (a dip)
             dict(f=700.0, q=20.0, gain=2.0)]      # (too small)
    assert modal.find_modes(F, synth_H(F, truth)) == []


def test_transfer_of_a_filtered_noise():
    rng = np.random.default_rng(1)
    x = rng.standard_normal(2 * FS)
    s = modal.peaking(700, 20, 10)
    f, H = modal.transfer(x, sosfilt(s[None], x))
    k = np.argmin(np.abs(f - 700))
    assert abs(20 * np.log10(np.abs(H[k])) - 10) < 0.5
    k = np.argmin(np.abs(f - 5000))
    assert abs(20 * np.log10(np.abs(H[k]))) < 0.5


def test_measured_click_undo_takes_the_ring_off():
    """A body with two resonances driven by a click: measured from the click, undone in full, the ring after 30 ms
    falls by over 20 dB; half undone, by less (and still some)."""
    body = [dict(f=280.0, q=40.0, gain=12.0), dict(f=850.0, q=30.0, gain=9.0)]
    sos = np.stack([modal.peaking(m['f'], m['q'], m['gain']) for m in body])
    x = np.zeros(3 * FS); x[FS // 4] = 1
    y = sosfilt(sos, x)
    f, H = modal.transfer(x, y)
    ms = modal.find_modes(f, H)
    assert len(ms) == 2

    def tail_db(z):
        return 10 * np.log10(np.sum(z[FS // 4 + int(0.03 * FS):] ** 2) + 1e-30)

    full = modal.apply_sos(modal.undo_sos(ms, frac=1.0, maxcut=40), y)
    half = modal.apply_sos(modal.undo_sos(ms, frac=0.5), y)
    assert tail_db(y) - tail_db(full) > 20
    assert 2 < tail_db(y) - tail_db(half) < tail_db(y) - tail_db(full)


def test_undo_sos_frac_maxcut_and_count():
    ms = [dict(f=300.0, q=20.0, gain=20.0), dict(f=1000.0, q=20.0, gain=6.0)]
    s = modal.undo_sos(ms, frac=0.5, maxcut=8)
    assert s.shape == (2, 6)
    assert abs(db_at(s[0], 300)[0] + 8) < 0.01           # (0.5 x 20 clamped to 8)
    assert abs(db_at(s[1], 1000)[0] + 3) < 0.01          # (0.5 x 6)
    assert modal.undo_sos(ms, n=1).shape == (1, 6)
    assert modal.undo_sos([]).shape == (0, 6)
    assert modal.undo_sos([dict(f=23000.0, q=10.0, gain=6.0)]).shape == (0, 6)   # (over Nyquist's safe range)


def test_apply_sos_shapes_and_identity():
    x = np.random.default_rng(2).standard_normal((1000, 2))
    y = modal.apply_sos(np.zeros((0, 6)), x)
    assert y is not x and np.array_equal(y, x)
    s = modal.undo_sos([dict(f=500.0, q=10.0, gain=6.0)])
    y2 = modal.apply_sos(s, x)
    assert y2.shape == x.shape
    assert np.allclose(y2[:, 0], modal.apply_sos(s, x[:, 0]))   # (channels filtered alike, independently)


def test_undo_is_causal():
    x = np.zeros((4800, 2)); x[2400:] = 1
    s = modal.undo_sos([dict(f=500.0, q=10.0, gain=6.0)])
    assert np.all(modal.apply_sos(s, x)[:2400] == 0)


def test_modes_by_either_name(tmp_path):
    p = tmp_path / 'm.json'
    p.write_text(json.dumps({'grand-piano': [dict(f=100.0, q=5.0, gain=6.0)]}))
    assert modal.modes('piano', str(p))[0]['f'] == 100.0
    assert modal.modes('grand-piano', str(p))[0]['q'] == 5.0
    assert modal.modes('kazoo', str(p)) == []
    modal._MODES = None


def test_every_corpus_instrument_has_a_click_name():
    import corpus
    assert set(corpus.INST) == set(modal.CLICKNAME)


# --- the finder on a noisy, notched response (as the click gives it) ---

def test_find_modes_on_noisy_notched_response():
    rng = np.random.default_rng(3)
    truth = [dict(f=200.0, q=12.0, gain=14.0), dict(f=550.0, q=25.0, gain=10.0), dict(f=2100.0, q=30.0, gain=8.0)]
    H = synth_H(F, truth)
    H = H * (1 + 0.15 * (rng.standard_normal(len(F)) + 1j * rng.standard_normal(len(F))))   # (bin noise)
    for fn in (330.0, 900.0, 1500.0, 3000.0):                                                  # (deep notches)
        H = H * np.abs(1 - 0.97 * np.exp(-((F - fn) / 3.0) ** 2))
    got = modal.find_modes(F, H)
    assert len(got) == 3, got
    for t in truth:
        m = min(got, key=lambda m: abs(m['f'] - t['f']))
        assert abs(m['f'] - t['f']) / t['f'] < 0.01
        assert abs(m['q'] - t['q']) / t['q'] < 0.3
        assert abs(m['gain'] - t['gain']) < 2.0


def test_ripple_on_a_broad_resonance_is_one_resonance():
    truth = [dict(f=1000.0, q=5.0, gain=12.0)]
    H = synth_H(F, truth) * (1 + 0.6 * np.cos(2 * np.pi * F / 40.0) ** 40)   # (narrow ripple teeth on its top)
    got = modal.find_modes(F, H)
    assert len(got) == 1 and abs(got[0]['f'] - 1000) < 5


# --- note starts from the high band ---

def notes_at(times, dur=0.4, f0=220.0, hf=True, secs=2.0, seed=4):
    rng = np.random.default_rng(seed)
    t = np.arange(int(secs * FS)) / FS
    x = np.zeros_like(t)
    for s in times:
        u = t - s; on = u >= 0
        env = np.where(on, np.exp(-np.maximum(u, 0) / dur), 0)
        x += env * np.sin(2 * np.pi * f0 * t)
        if hf: x += np.where(on, np.exp(-np.maximum(u, 0) / 0.01), 0) * 0.3 * rng.standard_normal(len(t))
    return np.stack([x, x], 1)


def test_onsets_found_where_the_notes_start():
    times = [0.2, 0.65, 1.1, 1.5]
    on = modal.onsets_hf(notes_at(times)) / FS
    assert len(on) == 4, on
    assert np.max(np.abs(on - np.array(times))) < 0.004


def test_no_onsets_in_a_steady_tone_silence_or_a_low_swell():
    t = np.arange(2 * FS) / FS
    assert len(modal.onsets_hf(np.sin(2 * np.pi * 3000 * t))) == 0
    assert len(modal.onsets_hf(np.zeros(2 * FS))) == 0
    swell = np.minimum(t / 0.5, 1) * np.sin(2 * np.pi * 110 * t)
    assert len(modal.onsets_hf(swell)) == 0


def test_onsets_ignore_tiny_noise_far_under_the_music():
    x = notes_at([0.5])
    x[int(1.5 * FS):int(1.5 * FS) + 200] += 1e-5   # (a blip 80 dB under)
    assert len(modal.onsets_hf(x)) == 1


def test_onsets_apart_by_the_gap():
    on = modal.onsets_hf(notes_at([0.5, 0.51]))
    assert len(on) == 1


# --- the weight in time ---

def test_ramp_shape():
    n = FS; tau = 0.02
    w = modal.ramp(n, [1000, 30000], tau)
    assert np.all(w[:1000] == 1)
    assert w[1000] == 0 and w[30000] == 0
    assert abs(w[1000 + int(tau * FS)] - (1 - np.exp(-1))) < 1e-3
    assert w[29999] > 0.999
    assert np.all(np.diff(w[1000:30000]) >= 0)


def test_ramp_no_onsets_is_one_and_bad_onsets_ignored():
    assert np.all(modal.ramp(100, [], 0.01) == 1)
    assert np.all(modal.ramp(100, [-5, 500], 0.01) == 1)


def test_low_resonances_come_back_slower():
    """tau = Q / (pi f): at one Q a 100 Hz resonance's weight lags a 1 kHz one's."""
    ms = [dict(f=100.0, q=20.0), dict(f=1000.0, q=20.0)]
    ws = [modal.ramp(FS, [0], m['q'] / (np.pi * m['f'])) for m in ms]
    k = int(0.02 * FS)
    assert ws[0][k] < 0.5 < ws[1][k]


# --- the guided undo ---

MS = [dict(f=280.0, q=30.0, gain=12.0), dict(f=850.0, q=20.0, gain=9.0)]


def test_guided_without_onsets_is_the_plain_undo():
    x = np.random.default_rng(5).standard_normal((FS // 2, 2))
    a = modal.undo_guided(x, MS, [], frac=0.5)
    b = modal.apply_sos(modal.undo_sos(MS, frac=0.5), x)
    assert np.allclose(a, b, atol=1e-9)


def test_guided_leaves_the_note_start_alone():
    x = notes_at([0.5])
    o = int(0.5 * FS)
    y = modal.undo_guided(x, MS, [o], frac=1.0)
    k = int(0.1 * min(m['q'] / (np.pi * m['f']) for m in MS) * FS)
    seg = slice(o, o + k)
    assert np.max(np.abs(y[seg] - x[seg])) < 0.15 * np.max(np.abs(x[seg]))
    assert np.max(np.abs(y[o + int(0.3 * FS):] - modal.apply_sos(modal.undo_sos(MS, 1.0), x)[o + int(0.3 * FS):])) < 0.05


def test_linear_inverse_needs_no_buildup_weight():
    """The finding behind guided=False being kept an option: the cut filter is the resonance's linear inverse, not
    a division by its build-up envelope; its own correction starts at 0 and builds up with the resonance's time,
    and its direct path keeps gain 1. Weighting it again after a note start double-counts the build-up: with the
    resonances right, or 4 % / 8 % off in frequency and Q x1.5 / x2, the plain inverse errs less against the
    strings than the guided one in the first 20 ms, and both less than the untouched body."""
    s = notes_at([0.3, 1.0], hf=True)
    true = [dict(f=260.0, q=25.0, gain=12.0), dict(f=900.0, q=20.0, gain=9.0)]
    body = sosfilt(np.stack([modal.peaking(m['f'], m['q'], m['gain']) for m in true]), s, axis=0)
    on = modal.onsets_hf(body)
    assert len(on) == 2

    def err(y): return sum(np.sum((y[o:o + int(0.02 * FS)] - s[o:o + int(0.02 * FS)]) ** 2) for o in on)
    for df, dq in ((1.0, 1.0), (1.04, 1.5), (1.08, 2.0)):
        ms = [dict(f=m['f'] * df, q=m['q'] * dq, gain=m['gain']) for m in true]
        plain = modal.apply_sos(modal.undo_sos(ms, frac=1.0, maxcut=40), body)
        guided = modal.undo_guided(body, ms, on, frac=1.0, maxcut=40)
        assert err(plain) < err(guided) < err(body)


def test_guided_undo_never_blows_up():
    x = np.random.default_rng(6).standard_normal((FS, 2))
    on = list(range(0, FS, 2400))   # (a start every 50 ms)
    y = modal.undo_guided(x, MS + [dict(f=95.0, q=150.0, gain=30.0)], on, frac=1.0, maxcut=12)
    assert np.all(np.isfinite(y))
    assert np.sqrt((y ** 2).mean()) < 1.5 * np.sqrt((x ** 2).mean())


def test_bench_variant_names():
    import re
    for v in ('learned', 'body', 'm:0.5', 'gL:1', 'mL:0.25'): assert re.match(modal.VARIANT, v)
    for v in ('m>L:0.5', 'm', 'x:1', 'mL'): assert not re.match(modal.VARIANT, v)
    with pytest.raises(SystemExit): modal.run_bench(['m>L:0.5'])
