#!/usr/bin/env python3
"""Joins singer practice tables practised one voice at a time into the table the build uses.

  PJ_SINGER_PRACTICE_VOICE=tenor PJ_SINGER_PRACTICE_OUT=/tmp/dyn_tenor.h ./pajupilli -singer-dynamics
  tools/singertables.py src/singerdyn_data.h /tmp/dyn_tenor.h [more ...]

The rows of each voice in the given files replace that voice's rows in the table (other voices' rows stay as they
are); the same for src/singervowel_data.h with -singer-vowels (the files' vowel columns must be the table's).
"""
import re
import sys


def rows(text):
    return [l for l in text.split('\n') if re.match(r'\s*\{"[a-z]+", \d+,', l)]


def main():
    table, parts = sys.argv[1], sys.argv[2:]
    text = open(table).read()
    head = text[:text.index(rows(text)[0])] if rows(text) else None
    keep = rows(text)
    for p in parts:
        t = open(p).read()
        new = rows(t)
        if not new:
            sys.exit(f'{p}: no rows')
        sig = re.search(r'kSingerVowelSig\[[^\]]*\] = \{[^}]*\}', t)
        if sig and sig.group(0) not in text:
            if keep:
                sys.exit(f'{p}: its vowel columns are not the table\'s')
        if head is None or (sig and sig.group(0) not in text):
            text = t
            head = t[:t.index(new[0])]
        voices = {re.match(r'\s*\{"([a-z]+)"', l).group(1) for l in new}
        keep = [l for l in keep if re.match(r'\s*\{"([a-z]+)"', l).group(1) not in voices] + new
    tail = text[text.index('    {"", 0'):]
    open(table, 'w').write(head + '\n'.join(keep) + '\n' + tail)
    count = {}
    for l in keep:
        v = re.match(r'\s*\{"([a-z]+)"', l).group(1)
        count[v] = count.get(v, 0) + 1
    print(table, ' '.join(f'{v}:{n}' for v, n in count.items()))


if __name__ == '__main__':
    main()
