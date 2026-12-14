"""Fast tests of the code-length criterion in kuulija (counts, note_cost, prune_mdl): the fake library of
test_seeded, Poisson noise of known strength, no renders."""
import numpy as np
from scipy.ndimage import uniform_filter1d
import kuulija
from test_seeded import fake_lib, spec_of, NB


def noisy(P, c, seed=1):
    return np.random.default_rng(seed).poisson(P * c) / c + 1e-9


def note(n, k, a, b):
    return dict(t=a / 100, dur=(b - a) / 100, key=k, vel=80, part=n)


def test_counts_recovers_poisson_scale():
    P = np.full((NB, 400), 0.5)
    for c in (20.0, 200.0):
        est = kuulija.counts(noisy(P, c), P)
        assert 0.8 * c < est < 1.25 * c


def test_counts_lowered_by_correlated_residual():
    """The same dispersion smeared over neighbouring frames: fewer independent samples, fewer counts."""
    rng = np.random.default_rng(2)
    P = np.full((NB, 400), 1.0)
    e = uniform_filter1d(rng.standard_normal(P.shape), 5, axis=1)
    e *= 0.1 / e.std()
    plain = rng.standard_normal(P.shape) * 0.1
    assert kuulija.counts(P + e, P, infl_=True) < 0.5 * kuulija.counts(P + plain, P, infl_=True)
    assert abs(kuulija.counts(P + e, P) / kuulija.counts(P + plain, P) - 1) < 0.1   # (off by default)


def test_note_cost_grows_with_choices():
    lib = fake_lib()
    W, meta = kuulija._dict(lib, ['A'])
    c1 = kuulija.note_cost(meta, 200, 1, NB)[0]['A']; c2 = kuulija.note_cost(meta, 200, 3, NB)[0]['A']
    c3 = kuulija.note_cost(meta, 2000, 1, NB)[0]['A']
    assert c2 > c1 and c3 > c1
    assert abs((c3 - c1) - np.log(10)) < 1e-9
    assert abs(kuulija.note_cost(meta, 200, 1, NB)[1] - 0.5 * np.log(NB)) < 1e-12
    assert kuulija.frames(note('A', 60, 20, 80), 200) == 60 + 2 * kuulija.PAD


def test_true_notes_kept_false_dropped():
    lib = fake_lib()
    W, meta = kuulija._dict(lib, ['A', 'B'])
    V = noisy(spec_of(lib, [('A', 60, 20, 80), ('B', 64, 100, 160)]), 2000)
    cand = [note('A', 60, 20, 80), note('B', 64, 100, 160), note('A', 64, 150, 190), note('B', 60, 20, 80)]
    kept, c = kuulija.prune_mdl(V, W, meta, cand)
    assert sorted((q['part'], q['key']) for q in kept) == [('A', 60), ('B', 64)]
    assert c > 100


def test_soft_note_kept_when_over_noise_dropped_under_it():
    """A note at 1/20 of the loud one stays at low noise; buried in noise (well under one count per frame), it
    costs more than it explains."""
    lib = fake_lib()
    W, meta = kuulija._dict(lib, ['A'])
    P = spec_of(lib, [('A', 60, 20, 80)]); P[:, 100:160] += 0.05 * spec_of(lib, [('A', 64, 100, 160)])[:, 100:160]
    cand = [note('A', 60, 20, 80), note('A', 64, 100, 160)]
    kept, _ = kuulija.prune_mdl(noisy(P, 1e5), W, meta, cand)
    assert len(kept) == 2
    runs = [[q['key'] for q in kuulija.prune_mdl(noisy(P, 0.2, seed=s), W, meta, cand)[0]] for s in range(10)]
    assert all(60 in r for r in runs)
    assert sum(64 in r for r in runs) <= 2      # (at the threshold of detection: rarely kept)


def test_mdl_off_by_default():
    assert kuulija.MDL is False or kuulija.MDL == (__import__('os').environ.get('K_MDL') == '1')
