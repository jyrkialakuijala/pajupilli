# progress: long runs report as they go

Every nuotintaja benchmark, sweep and training run reports as it goes (the owner, 2026-12-13: "make them output
some amount of progress, for example once in 60 seconds"), instead of printing only at the end, and a failing job
stops the run at once with its traceback instead of after the hour the rest took.

    sys.path.insert(0, '.../nuotintaja/progress'); import progress
    res = progress.pmap(fn, jobs, label='kaiuton-' + name, partial=lambda done: 'zr %.4f' % ...)

prints, about once every 60 s (`PROGRESS_EVERY`):

    [kaiuton-eq] 24 jobs on 3 processes; load 68 on 32 cores (over: start nothing that can wait)
    [kaiuton-eq] 7/24 done (29 %), 2 min 3 s, about 4 min 58 s left  zr 0.4410
    [kaiuton-eq] 24/24 done (100 %), 7 min 1 s  zr 0.4382

- `pmap(fn, jobs, procs=None, label, partial, every, on_error='raise', nice=19)`: results in the jobs' order;
  `partial(done)` gets `{index: result}` of the jobs finished so far. Workers at nice 19; procs `PROGRESS_PROCS`
  or 3 (the owner's limit of 2-3 cores a session). `on_error='keep'`: a failed job's result is None and the run
  goes on.
- `track(iterable, total, label)` for a plain loop; `Progress(total, label)` by hand (`step`, `close`).
- Each run keeps `work/LABEL-PID.json`; `python3 progress.py` lists every run (running, done, failed, or died when
  its process is gone) with its progress, time left and partial result; `--clean` forgets the finished ones.

Using it: kaikukoppa/bench.py, kaikukoppa/learned.py (features), kaikukoppa/modal.py, kaiuton/bench.py,
mankeli/bench.py, tahti/evaluate.py, ketju/chain.py, kierros/kierros.py. Tests: `python3 -m pytest -q
test_progress.py` (a fake clock; the process tests on fork, under a second each).
