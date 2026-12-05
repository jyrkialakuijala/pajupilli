#!/usr/bin/env python3
"""Append to src/streams.h every Stream::kName the sources use and the registry lacks (numbers after
the last; an entry's number is in its streams' seeds, so existing ones never move)."""
import os, re, subprocess
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
H = os.path.join(ROOT, 'src', 'streams.h')
s = open(H).read()
have = dict((m.group(1), int(m.group(2))) for m in re.finditer(r'^\s+(k\w+) = (\d+),', s, re.M))
used = {}
out = subprocess.run(['grep', '-rnoE', r'Stream::k[A-Za-z0-9]+', 'src', '--include=*.cc', '--include=*.h'],
                     cwd=ROOT, capture_output=True, text=True).stdout
for line in out.splitlines():
    f, _, m = line.split(':', 2)
    if f.startswith('src/puhuja') or f in ('src/rng.h', 'src/streams.h'): continue
    used.setdefault(m.split('::')[1], set()).add(f[4:])
new = [k for k in sorted(used) if k not in have]
n = max(have.values(), default=0)
add = ''.join(f'  {k} = {n + i},  // {", ".join(sorted(used[k]))}\n' for i, k in enumerate(new, 1))
s = s.replace('};\n\n}  // namespace pajupilli', add + '};\n\n}  // namespace pajupilli')
open(H, 'w').write(s)
print('added', ', '.join(new) or 'nothing')
unused = sorted(k for k in have if k not in used)
if unused: print('unused (keep their numbers):', ', '.join(unused))
