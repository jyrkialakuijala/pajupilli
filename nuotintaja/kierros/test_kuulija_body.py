"""Fast tests of the body print in kuulija's instrument choice (a tiny fake library: no renders, no lib.npz).
python3 -m pytest -q test_kuulija_body.py"""
import numpy as np
import pytest
import common, kuulija


def test_body_z():
    z = kuulija.body_z({'a': 0.1, 'b': 0.3, 'c': 0.5})
    assert z['b'] == pytest.approx(0) and z['c'] == pytest.approx(-z['a']) and z['c'] > 0
    v = np.array(list(z.values()))
    assert v.mean() == pytest.approx(0) and v.std() == pytest.approx(1)
    assert kuulija.body_z({'a': 0.2, 'b': 0.2}) == {'a': 0.0, 'b': 0.0}
    assert kuulija.body_z({}) == {}


SHARE = {'a': 0.40, 'b': 0.30, 'c': 0.20, 'd': 0.06, 'e': 0.04}


def test_rank_without_body_is_the_share_order():
    old = [n for n, v in sorted(SHARE.items(), key=lambda q: -q[1]) if v >= kuulija.SHARE / 2][:kuulija.CANDS]
    assert kuulija.rank(SHARE, {}, 0.0) == old
    assert kuulija.rank(SHARE, {'a': 2, 'b': -1}, 0.0) == old


def test_rank_body_promotes_and_demotes():
    z = {'a': -1.0, 'b': 1.5, 'c': 0.0, 'd': 0.0, 'e': 0.0}
    r = kuulija.rank(SHARE, z, 1.0)
    assert r[0] == 'b' and r.index('a') > r.index('b')


def test_rank_body_can_bring_in_a_small_share_and_drop_one():
    z = {'a': 0.0, 'b': 0.0, 'c': -3.0, 'd': 0.0, 'e': 3.0}
    r = kuulija.rank(SHARE, z, 1.0)
    assert 'e' in r and 'c' not in r


def test_rank_caps_at_cands():
    share = {str(i): 1.0 for i in range(20)}
    assert len(kuulija.rank(share, {}, 0.0)) == min(kuulija.CANDS, 20)


def test_needed():
    assert kuulija.needed(1.3, 0.0) == kuulija.GAIN
    assert kuulija.needed(1.0, 1.0) < kuulija.GAIN < kuulija.needed(-1.0, 1.0)
    assert kuulija.needed(10.0, 1.0) == pytest.approx(kuulija.GAIN / 4)
    assert kuulija.needed(-10.0, 1.0) == pytest.approx(kuulija.GAIN * 4)


# --- choose on a fake library ---

def fake_lib(seed=0, names=('aa', 'bb', 'cc'), keys=range(60, 66)):
    rng = np.random.default_rng(seed)
    lib = {}
    for n in names:
        tpl = rng.random((len(keys), 3, 4, common.NB)) ** 8          # (sparse, peaky spectra: each its own)
        tpl /= tpl.sum(-1, keepdims=True)
        lib[n] = dict(keys=np.array(list(keys)), tpl=tpl, lev=np.ones((len(keys), 3)), vels=np.array([40, 80, 115]))
    return lib


def sound_of(lib, n, T=300, seed=1):
    rng = np.random.default_rng(seed)
    d = lib[n]; W = d['tpl'][:, 1, 2].T                               # (velocity 80, held stage)
    H = (rng.random((W.shape[1], T)) < 0.1) * rng.random((W.shape[1], T)) * 100
    return W @ H + 1e-6


def test_choose_finds_the_one_instrument():
    lib = fake_lib()
    keep, share = kuulija.choose(sound_of(lib, 'bb'), lib)
    assert keep == ['bb'] and max(share, key=share.get) == 'bb'


def test_choose_uses_the_body_print_when_given(monkeypatch):
    """The body print given (mocked): with BODY1 large it decides which comes first even against the shares; with
    the weights 0 or no sound given it is not even computed."""
    import bodyprint
    lib = fake_lib()
    V = sound_of(lib, 'bb')
    calls = []

    def fake_scores(x, names=None):
        calls.append(1); return {'aa': 0.9, 'bb': 0.0, 'cc': 0.0}
    monkeypatch.setattr(bodyprint, 'scores', fake_scores)
    monkeypatch.setattr(kuulija, 'BODY1', 0.0); monkeypatch.setattr(kuulija, 'BODY2', 0.0)
    assert kuulija.choose(V, lib, x=np.zeros(10))[0] == ['bb'] and calls == []
    monkeypatch.setattr(kuulija, 'BODY1', 20.0)
    assert kuulija.choose(V, lib)[0] == ['bb'] and calls == []              # (no sound: no print)
    keep, _ = kuulija.choose(V, lib, x=np.zeros(10))
    assert calls == [1] and keep[0] == 'aa'
