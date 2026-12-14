"""progress: nuotintaja's benchmarks, sweeps and other long runs report as they go.

  pmap(fn, jobs, procs=3, label='bench', partial=None)   fn over jobs in worker processes (niced), results in the
        jobs' order; about every 60 s a line: done of all, time spent, time left, failures, partial results
        (partial(done) -> str, done: {index: result} so far); the first failing job stops the run at once with its
        traceback (on_error='keep': its result None, the run goes on, failures listed at the end)
  track(iterable, total=None, label=..)                  the same for a plain loop
  Progress(total, label=..)                              by hand: p.step(result), p.close()

Each run also keeps a status file, work/LABEL-PID.json (label, command, pid, state, done, total, failed, elapsed,
eta, partial, updated), written whole at every report, so a run can be looked at from outside:

  python3 progress.py            every run's state (a running one whose process is gone shown as died)
  python3 progress.py --clean    forget the finished and dead ones

The machine is shared (CLAUDE.md, machine load): procs defaults to PROGRESS_PROCS or 3, workers run at nice 19, and
the load average against the cores is printed when a run starts.
"""
import os, sys, json, time, traceback

HERE = os.path.dirname(os.path.abspath(__file__))
DIR = os.environ.get('PROGRESS_DIR', HERE + '/work')
EVERY = float(os.environ.get('PROGRESS_EVERY', '60'))
PROCS = int(os.environ.get('PROGRESS_PROCS', '3'))


def hms(s):
    """Seconds as 45 s, 12 min 5 s, 2 h 3 min."""
    if s is None or s != s: return '?'
    s = int(round(max(s, 0)))
    if s < 60: return '%d s' % s
    if s < 3600: return '%d min %d s' % (s // 60, s % 60)
    return '%d h %d min' % (s // 3600, s % 3600 // 60)


def _write(path, d):
    tmp = '%s.%d.tmp' % (path, os.getpid())
    with open(tmp, 'w') as f: json.dump(d, f)
    os.replace(tmp, path)


class Progress:
    """Counts finished jobs; reports at most once every `every` s (and at the end) to out and the status file."""

    def __init__(self, total, label='run', every=None, partial=None, out=None, clock=time.time, status=True):
        self.total, self.label, self.partial, self.clock = total, label, partial, clock
        self.every = EVERY if every is None else every
        self.out = out if out is not None else sys.stdout
        self.done, self.failed, self.results = 0, [], {}
        self.t0 = self.last = clock()
        self.state = 'running'
        self.final = False   # (the end reported)
        self.path = None
        if status:
            os.makedirs(DIR, exist_ok=True)
            self.path = '%s/%s-%d.json' % (DIR, ''.join(c if c.isalnum() or c in '-_.' else '_' for c in label), os.getpid())
            self._status('')

    def eta(self):
        if not self.done or self.total is None: return None
        return (self.clock() - self.t0) / self.done * (self.total - self.done)

    def line(self, extra=''):
        el = self.clock() - self.t0
        tot = '?' if self.total is None else self.total
        pct = ' (%d %%)' % (100 * self.done // self.total) if self.total else ''
        s = '[%s] %d/%s done%s, %s' % (self.label, self.done, tot, pct, hms(el))
        if self.total is not None and self.done < self.total: s += ', about %s left' % hms(self.eta())
        if self.failed: s += ', %d failed' % len(self.failed)
        return s + ('  ' + extra if extra else '')

    def _partial(self):
        if not self.partial or not self.results: return ''
        try: return str(self.partial(self.results))
        except Exception as e: return '(partial failed: %r)' % e

    def _status(self, extra):
        if not self.path: return
        _write(self.path, dict(label=self.label, cmd=' '.join(sys.argv), pid=os.getpid(), state=self.state,
                               done=self.done, total=self.total, failed=len(self.failed), started=self.t0,
                               elapsed=self.clock() - self.t0, eta=self.eta(), partial=extra, updated=self.clock()))

    def report(self):
        extra = self._partial()
        print(self.line(extra), file=self.out, flush=True)
        self._status(extra)
        self.last = self.clock()

    def step(self, result=None, index=None, failed=False):
        self.done += 1
        if failed: self.failed.append(index)
        else: self.results[self.done - 1 if index is None else index] = result
        if self.total is not None and self.done == self.total and not self.final:
            self.state = 'failed' if self.failed else 'done'; self.report(); self.final = True
        elif self.clock() - self.last >= self.every: self.report()

    def close(self, state=None):
        """The last report (if the end was not reported already) and the status file's final state."""
        if state: self.state = state
        elif self.state == 'running': self.state = 'failed' if self.failed else 'done'
        if not self.final: self.report(); self.final = True
        else: self._status(self._partial())

    def __enter__(self): return self

    def __exit__(self, et, ev, tb):
        self.close('failed' if et else None)
        return False


def track(it, total=None, label='run', **kw):
    """Yield it's items, reporting as Progress does."""
    if total is None and hasattr(it, '__len__'): total = len(it)
    p = Progress(total, label, **kw)
    ok = False
    try:
        for x in it:
            yield x
            p.step(x)
        ok = True
    finally:
        p.close(None if ok else 'failed')


def load_line():
    try:
        l1 = os.getloadavg()[0]; n = os.cpu_count() or 1
        return 'load %.0f on %d cores%s' % (l1, n, ' (over: start nothing that can wait)' if l1 > n else '')
    except OSError: return ''


class JobFailed(RuntimeError):
    pass


def _init(nice):
    if nice:
        try: os.nice(max(0, nice - os.nice(0)))
        except OSError: pass


def _call(a):
    fn, i, job = a
    try: return i, True, fn(job)
    except BaseException: return i, False, traceback.format_exc()


def pmap(fn, jobs, procs=None, label='run', partial=None, every=None, on_error='raise', nice=19, out=None, ctx=None):
    """[fn(job) for job in jobs] in worker processes, reported as it goes (see the module's notes)."""
    import multiprocessing as mp
    jobs = list(jobs)
    out = out if out is not None else sys.stdout
    procs = max(1, min(PROCS if procs is None else procs, len(jobs) or 1))
    print('[%s] %d jobs on %d processes; %s' % (label, len(jobs), procs, load_line()), file=out, flush=True)
    res = [None] * len(jobs)
    p = Progress(len(jobs), label, every=every, partial=partial, out=out)
    errs = []
    ctx = ctx or mp.get_context()
    try:
        with ctx.Pool(procs, initializer=_init, initargs=(nice,)) as pool:
            for i, ok, r in pool.imap_unordered(_call, [(fn, i, j) for i, j in enumerate(jobs)]):
                if ok:
                    res[i] = r; p.step(r, i)
                else:
                    errs.append((i, r))
                    print('[%s] job %d failed: %r\n%s' % (label, i, jobs[i], r.rstrip()), file=out, flush=True)
                    p.step(None, i, failed=True)
                    if on_error == 'raise':
                        pool.terminate()
                        raise JobFailed('%s: job %d (%r) failed:\n%s' % (label, i, jobs[i], r))
    except BaseException:
        p.close('failed'); raise
    p.close()
    if errs and on_error != 'keep': raise JobFailed('%s: %d jobs failed' % (label, len(errs)))
    return res


def runs(d=None):
    """Every status file's contents, with alive (its process still there) and state 'died' for a running one
    whose process is gone."""
    d = d or DIR
    out = []
    if not os.path.isdir(d): return out
    for f in sorted(os.listdir(d)):
        if not f.endswith('.json'): continue
        try: r = json.load(open(os.path.join(d, f)))
        except (OSError, ValueError): continue
        try: os.kill(int(r['pid']), 0); r['alive'] = True
        except ProcessLookupError: r['alive'] = False
        except PermissionError: r['alive'] = True
        if r['state'] == 'running' and not r['alive']: r['state'] = 'died'
        r['file'] = os.path.join(d, f)
        out.append(r)
    return out


def show(d=None, now=None, out=None):
    out = out if out is not None else sys.stdout
    now = time.time() if now is None else now
    rs = runs(d)
    if not rs: print('no runs', file=out); return
    for r in sorted(rs, key=lambda r: r['started']):
        tot = '?' if r['total'] is None else r['total']
        s = '%-8s %-24s %d/%s' % (r['state'], r['label'][:24], r['done'], tot)
        s += '  %s' % hms(r['elapsed'] if r['state'] != 'running' else now - r['started'])
        if r['state'] == 'running' and r.get('eta') is not None: s += ', about %s left' % hms(r['eta'] - (now - r['updated']))
        if r['failed']: s += ', %d failed' % r['failed']
        s += '  (reported %s ago)' % hms(now - r['updated'])
        if r.get('partial'): s += '\n         ' + r['partial']
        s += '\n         ' + r['cmd'][:150]
        print(s, file=out)


def clean(d=None):
    for r in runs(d):
        if r['state'] != 'running': os.remove(r['file'])


if __name__ == '__main__':
    if '--clean' in sys.argv[1:]: clean()
    show()
