"""Fast tests of seeded.py (a learned transcriber's notes judged by the library): a tiny fake library, a spectrogram
built from its own templates, no renders."""
import numpy as np
import common, kuulija, seeded

NB = 40


def fake_lib():
    """Two instruments on keys 60 and 64: A's templates in the low bands, B's in the high ones, each key its own band
    pair; three velocities with rising levels."""
    lib = {}
    for n, off in (('A', 0), ('B', 20)):
        keys = np.array([60, 64])
        tpl = np.zeros((2, 3, 4, NB))
        for j, k in enumerate(keys):
            b = off + (0 if k == 60 else 8)
            for vi in range(3):
                for st in range(4):
                    t = np.full(NB, 1e-4); t[b] = 1; t[b + 1] = 0.5 + 0.1 * st; tpl[j, vi, st] = t / t.sum()
        lib[n] = dict(keys=keys, tpl=tpl, lev=np.array([[0.1, 1.0, 10.0]] * 2), vels=np.array([40, 80, 115]))
    return lib


def spec_of(lib, notes, T=200):
    """V from the library's held templates: each note its key's column over its frames at level 1."""
    V = np.full((NB, T), 1e-6)
    for n, k, a, b in notes:
        j = int(np.flatnonzero(lib[n]['keys'] == k)[0])
        V[:, a:b] += lib[n]['tpl'][j, 1, 2][:, None]
    return V


def seed(k, a, b):
    return dict(t=a / 100, dur=(b - a) / 100, key=k, vel=80, part='p0')


def test_gm_class_widens_to_the_class():
    s = seeded.gm_class_insts([48])                       # (GM strings ensemble: class 6)
    assert 'strings' in s and 'choir' in s and 'violin' not in s
    s = seeded.gm_class_insts([40, 56])
    assert {'violin', 'viola', 'cello', 'contrabass', 'trumpet', 'tuba'} <= set(s)
    assert seeded.gm_class_insts([]) == []


def test_assign_picks_the_instrument_that_sounds():
    lib = fake_lib()
    V = spec_of(lib, [('B', 60, 20, 80), ('A', 64, 100, 160)])
    notes, W, meta = seeded.assign(V, lib, [seed(60, 20, 80), seed(64, 100, 160)], ['A', 'B'])
    assert [q['part'] for q in notes] == ['B', 'A']
    assert all(q['gain'] > 0.5 for q in notes)


def test_assign_drops_notes_no_candidate_has():
    lib = fake_lib()
    V = spec_of(lib, [('A', 60, 20, 80)])
    notes, _, _ = seeded.assign(V, lib, [seed(60, 20, 80), seed(67, 20, 80)], ['A', 'B'])
    assert [q['key'] for q in notes] == [60]


def test_false_seed_note_is_pruned():
    """A seed note where nothing sounds explains nothing and is dropped; the true one stays."""
    lib = fake_lib()
    V = spec_of(lib, [('A', 60, 20, 80)])
    notes, _ = seeded.transcribe_V(V, [seed(60, 20, 80), seed(64, 120, 180)], ['A'], lib=lib, known=True)
    assert [(q['part'], q['key']) for q in notes] == [('A', 60)]


def test_unused_instrument_dropped_when_blind():
    lib = fake_lib()
    V = spec_of(lib, [('A', 60, 20, 80), ('A', 64, 100, 160)])
    notes, progs = seeded.transcribe_V(V, [seed(60, 20, 80), seed(64, 100, 160)], ['A', 'B'], lib=lib)
    assert {q['part'] for q in notes} == {'A'}
    assert list(progs) == ['A'] or set(progs) == {'A'}


def test_velocity_follows_level():
    lib = fake_lib()
    V = spec_of(lib, [('A', 60, 20, 80)]); V2 = V.copy(); V2[:, 20:80] *= 8
    W, meta = kuulija._dict(lib, ['A'])
    q = [dict(seed(60, 20, 80), part='A')]
    v1 = seeded.velocities(V, W, meta, lib, q)[0]['vel']; v2 = seeded.velocities(V2, W, meta, lib, q)[0]['vel']
    assert v2 > v1 + 10
