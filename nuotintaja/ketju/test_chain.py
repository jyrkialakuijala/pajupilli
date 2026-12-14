"""Fast tests of ketju's stage bookkeeping. python3 -m pytest -q test_chain.py"""
import re
import chain


def test_body_tag_default_is_never_bare():
    assert chain.body_tag({}) == '_body_m0.5'          # (the default: half the resonances undone)
    assert chain.body_tag({'KETJU_BODYMODAL': '0', 'KETJU_BODYCASCADE': ''}) == '_body'


def test_defaults_agree_with_the_runner():
    import re
    for e, v in chain.DEFAULTS.items():
        assert re.search(r"get\('%s', '%s'\)" % (e, re.escape(v)), chain.RUNNERS['body'][1])


def test_body_tag_knobs():
    assert chain.body_tag({'KETJU_BODYMODAL': '0.5'}) == '_body_m0.5'
    assert chain.body_tag({'KETJU_BODYMODAL': '0.5', 'KETJU_BODYCASCADE': '1'}) == '_body_m0.5_c1'
    assert chain.body_tag({'KETJU_BODYMODAL': '0.25'}) != chain.body_tag({'KETJU_BODYMODAL': '0.5'})


def test_every_knob_the_body_runner_reads_is_in_the_tag():
    """A knob read by the body stage but missing from BODY_KNOBS would let a cached output made under another
    setting be reused silently (it happened: 2026-12-13)."""
    read = set(re.findall(r"KETJU_BODY\w+", chain.RUNNERS['body'][1]))
    assert read == {e for _, e in chain.BODY_KNOBS}
