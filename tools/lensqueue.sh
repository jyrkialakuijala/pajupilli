#!/bin/sh
# Every family of tools/lensfamilies.txt not yet in LensFindings.md, reviewed and gathered there.
# Set LENS_JOBS=N (default 1) to run N families concurrently; extra args are forwarded to tools/lensmarathon.py.
# Stops starting new families at the first review that does not finish (a usage limit, an error); started again, it goes on from there.
cd "$(dirname "$0")/.." || exit 1
jobs="${LENS_JOBS:-1}"
if [ "$jobs" -le 1 ] 2>/dev/null; then
  total=$(grep -c '^[a-z]' tools/lensfamilies.txt); n=0
  for f in $(sed -n 's/^\([a-z][a-z0-9-]*\):.*/\1/p' tools/lensfamilies.txt); do
    n=$((n + 1))
    grep -q "^## $f\$" LensFindings.md && continue
    echo "$(date '+%F %T') $f ($n of $total)"
    nice -n 19 tools/lensmarathon.py "$f" --family "$@" </dev/null || { echo "$f: the review stopped"; exit 1; }
    tools/lensgather.py "$f"
    grep -q "^## $f\$" LensFindings.md || { echo "$f: not complete, stopping"; exit 1; }
  done
  echo "all $total families are in LensFindings.md"
  exit 0
fi

exec python3 - "$jobs" "$@" <<'PY'
import os, re, subprocess, sys, time
from concurrent.futures import FIRST_COMPLETED, ThreadPoolExecutor, wait

jobs = max(1, int(sys.argv[1]))
extra = sys.argv[2:]
fams = [m.group(1) for line in open("tools/lensfamilies.txt") if (m := re.match(r"^([a-z][a-z0-9-]*):", line))]
total = len(fams)
doc = open("LensFindings.md").read() if os.path.exists("LensFindings.md") else ""
todo = [(i + 1, f) for i, f in enumerate(fams) if f"\n## {f}\n" not in doc]
if not todo:
    print(f"all {total} families are in LensFindings.md", flush=True)
    sys.exit(0)

def run_one(idx, f):
    ts = time.strftime("%F %T")
    print(f"{ts} start {f} ({idx} of {total})", flush=True)
    r = subprocess.run(["nice", "-n", "19", "tools/lensmarathon.py", f, "--family", *extra], stdin=subprocess.DEVNULL)
    if r.returncode != 0:
        print(f"{time.strftime('%F %T')} {f}: the review stopped (exit {r.returncode})", flush=True)
        return f, False
    g = subprocess.run(["tools/lensgather.py", f], stdin=subprocess.DEVNULL)
    if g.returncode != 0:
        print(f"{time.strftime('%F %T')} {f}: gather failed", flush=True)
        return f, False
    present = f"\n## {f}\n" in open("LensFindings.md").read()
    if not present:
        print(f"{time.strftime('%F %T')} {f}: not complete, stopping", flush=True)
        return f, False
    print(f"{time.strftime('%F %T')} done  {f} ({idx} of {total})", flush=True)
    return f, True

failed = False
it = iter(todo)
with ThreadPoolExecutor(max_workers=jobs) as pool:
    pending = {}
    def submit_more():
        while not failed and len(pending) < jobs:
            try:
                idx, f = next(it)
            except StopIteration:
                break
            pending[pool.submit(run_one, idx, f)] = f
    submit_more()
    while pending:
        done, _ = wait(list(pending), return_when=FIRST_COMPLETED)
        for fut in done:
            pending.pop(fut)
            _, ok = fut.result()
            if not ok:
                failed = True
        submit_more()

if failed:
    sys.exit(1)
print(f"all {total} families are in LensFindings.md", flush=True)
PY
