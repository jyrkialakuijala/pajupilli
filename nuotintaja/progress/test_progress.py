"""Fast tests of progress.py. python3 -m pytest -q test_progress.py"""
import io, json, os, time
import pytest
import multiprocessing as mp
import progress as E

FORK = mp.get_context('fork')   # (workers as copies: no forkserver re-imports, fast on a loaded machine)


@pytest.fixture(autouse=True)
def status_dir(tmp_path, monkeypatch):
    monkeypatch.setattr(E, 'DIR', str(tmp_path))
    return tmp_path


class Clock:
    def __init__(self): self.t = 1000.0
    def __call__(self): return self.t


def test_hms():
    assert E.hms(0) == '0 s' and E.hms(44.6) == '45 s'
    assert E.hms(725) == '12 min 5 s' and E.hms(7380) == '2 h 3 min'
    assert E.hms(None) == '?' and E.hms(float('nan')) == '?' and E.hms(-5) == '0 s'


def test_reports_once_a_period_and_at_the_end(status_dir):
    c = Clock(); out = io.StringIO()
    p = E.Progress(10, 'b', every=60, out=out, clock=c)
    for i in range(10):
        c.t += 25; p.step(i)
    p.close()
    lines = out.getvalue().splitlines()
    # (reports at 75 s (3 done), 150 s (6), 225 s (9), and the end at 250 s: never twice for the end)
    assert len(lines) == 4, lines
    assert lines[0] == '[b] 3/10 done (30 %), 1 min 15 s, about 2 min 55 s left'
    assert lines[-1] == '[b] 10/10 done (100 %), 4 min 10 s'
    st = json.load(open(p.path))
    assert st['state'] == 'done' and st['done'] == 10 and st['total'] == 10 and st['elapsed'] == 250


def test_partial_results_and_a_failing_partial(status_dir):
    c = Clock(); out = io.StringIO()
    p = E.Progress(4, 'b', every=0, out=out, clock=c, partial=lambda d: 'mean %.1f' % (sum(d.values()) / len(d)))
    p.step(2.0); p.step(4.0)
    assert out.getvalue().splitlines()[-1].endswith('mean 3.0')
    assert json.load(open(p.path))['partial'] == 'mean 3.0'
    p.partial = lambda d: 1 / 0
    p.step(1.0)
    assert 'partial failed' in out.getvalue().splitlines()[-1]


def test_unknown_total_and_failures(status_dir):
    c = Clock(); out = io.StringIO()
    p = E.Progress(None, 'u', every=0, out=out, clock=c)
    c.t += 5; p.step(1); c.t += 5; p.step(None, index=1, failed=True)
    p.close()
    lines = out.getvalue().splitlines()
    assert lines[0] == '[u] 1/? done, 5 s'
    assert lines[1].endswith('1 failed')
    assert json.load(open(p.path))['state'] == 'failed'


def test_context_manager_marks_an_exception_failed(status_dir):
    with pytest.raises(KeyError):
        with E.Progress(3, 'x', out=io.StringIO()) as p:
            p.step(1); raise KeyError('k')
    assert json.load(open(p.path))['state'] == 'failed'


def test_label_is_a_safe_file_name(status_dir):
    p = E.Progress(1, 'a/b c:d', out=io.StringIO())
    assert os.path.basename(p.path).startswith('a_b_c_d-') and os.path.dirname(p.path) == str(status_dir)


def test_track_passes_items_and_reports(status_dir):
    out = io.StringIO()
    assert list(E.track(range(5), label='t', every=0, out=out)) == [0, 1, 2, 3, 4]
    lines = out.getvalue().splitlines()
    assert lines[-1].startswith('[t] 5/5 done (100 %)') and len(lines) == 5


def test_track_a_broken_loop_is_failed(status_dir):
    def gen():
        yield 1; raise ValueError('boom')
    with pytest.raises(ValueError):
        for _ in E.track(gen(), total=3, label='t', out=io.StringIO()): pass
    assert E.runs()[0]['state'] == 'failed'


# --- pmap: real worker processes (two, tiny jobs) ---

def square(x): return x * x


def slow_square(x):
    time.sleep(0.05 * (5 - x)); return x * x


def fails_on_3(x):
    if x == 3: raise ValueError('three')
    return x


def my_nice(_): return os.nice(0)


def test_pmap_keeps_the_jobs_order(status_dir):
    out = io.StringIO()
    assert E.pmap(slow_square, range(6), procs=2, label='sq', every=0, out=out, ctx=FORK) == [0, 1, 4, 9, 16, 25]
    lines = out.getvalue().splitlines()
    assert lines[0].startswith('[sq] 6 jobs on 2 processes; load')
    assert lines[-1].startswith('[sq] 6/6 done (100 %)')
    assert E.runs()[0]['state'] == 'done'


def test_pmap_partial_sees_results_by_index(status_dir):
    out = io.StringIO()
    E.pmap(square, [1, 2, 3], procs=2, label='p', every=0, out=out, ctx=FORK, partial=lambda d: 'sum %d' % sum(d.values()))
    assert out.getvalue().splitlines()[-1].endswith('sum 14')


def test_pmap_fails_fast_with_the_job_and_its_traceback(status_dir):
    out = io.StringIO()
    with pytest.raises(E.JobFailed) as e:
        E.pmap(fails_on_3, range(6), procs=2, label='f', out=out, ctx=FORK)
    assert 'job 3 (3)' in str(e.value) and "ValueError: three" in str(e.value)
    assert 'job 3 failed: 3' in out.getvalue()
    assert E.runs()[0]['state'] == 'failed'


def test_pmap_keep_goes_on(status_dir):
    out = io.StringIO()
    r = E.pmap(fails_on_3, range(6), procs=2, label='k', out=out, ctx=FORK, on_error='keep')
    assert r == [0, 1, 2, None, 4, 5]
    assert E.runs()[0]['failed'] == 1 and E.runs()[0]['state'] == 'failed'


def test_pmap_workers_are_niced_and_procs_capped(status_dir):
    out = io.StringIO()
    assert all(n >= 19 for n in E.pmap(my_nice, range(2), procs=50, label='n', out=out, ctx=FORK))
    assert '2 jobs on 2 processes' in out.getvalue()
    assert E.pmap(square, [], label='e', out=io.StringIO(), ctx=FORK) == []


def test_pmap_default_procs_is_the_limit(status_dir, monkeypatch):
    monkeypatch.setattr(E, 'PROCS', 3)
    out = io.StringIO()
    E.pmap(square, range(10), label='d', out=out, ctx=FORK)
    assert '10 jobs on 3 processes' in out.getvalue()


# --- looking at runs from outside ---

def write_status(d, **kw):
    r = dict(label='x', cmd='python3 bench.py', pid=os.getpid(), state='running', done=3, total=10, failed=0,
             started=1000.0, elapsed=30.0, eta=70.0, partial='mean 0.5', updated=1030.0)
    r.update(kw)
    (d / ('%s-%d.json' % (r['label'], r['pid']))).write_text(json.dumps(r))


def test_runs_and_show(status_dir):
    write_status(status_dir, label='alive')
    write_status(status_dir, label='gone', pid=2 ** 22 + 12345)   # (no such process)
    write_status(status_dir, label='fin', state='done', done=10)
    st = {r['label']: r['state'] for r in E.runs()}
    assert st == {'alive': 'running', 'gone': 'died', 'fin': 'done'}
    out = io.StringIO()
    E.show(now=1040.0, out=out)
    s = out.getvalue()
    assert 'running  alive' in s and '3/10  40 s, about 1 min 0 s left' in s and 'mean 0.5' in s
    assert 'died     gone' in s and 'reported 10 s ago' in s


def test_clean_keeps_only_the_running(status_dir):
    write_status(status_dir, label='alive')
    write_status(status_dir, label='gone', pid=2 ** 22 + 12345)
    write_status(status_dir, label='fin', state='done')
    E.clean()
    assert [r['label'] for r in E.runs()] == ['alive']


def test_show_with_nothing_and_junk(status_dir):
    (status_dir / 'junk.json').write_text('{not json')
    out = io.StringIO()
    E.show(out=out)
    assert out.getvalue() == 'no runs\n'
