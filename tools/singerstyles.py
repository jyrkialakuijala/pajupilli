#!/usr/bin/env python3
"""The singer's style files compiled into a table (SingerDesign.md 9.2; 17 step 5).

  tools/singerstyles.py            reads singer/styles/*.style, checks them, writes src/singerstyle_data.h
  tools/singerstyles.py --check    checks them and that src/singerstyle_data.h is what they give (exit 1: not)
  tools/singerstyles.py --card     prints each style's card (a page a person can read)

The licence is checked here, before any sound: a value that adds something on a layer its style has not opened that
far, or that breaks the style's own "never adds" list, is an error.
"""
import glob, os, re, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LAYERS = ('time', 'inflection', 'ornament', 'paraphrase', 'form', 'text')
LEVELS = ('as written', 'conventions only', 'expected variation', 'improvised')
ORDER = ('jazz', 'ballad', 'bebop', 'baroque', 'classical', 'romantic', 'folk')  # JazzSinger::Style's order
VALUES = ('layback_ms', 'stress_scoop_st', 'turn_chance', 'turn_mischief', 'word_gap_share', 'word_gap_most_ms', 'phrase_clock', 'vib_least_s', 'vib_delay_most_s', 'vib_rate_x')


def read(path):
    s, src = {}, {}
    for n, line in enumerate(open(path, encoding='utf-8'), 1):
        line = line.split('#')[0].rstrip() if line.lstrip().startswith('#') else line.rstrip()
        if not line.strip(): continue
        m = re.match(r'([\w.]+):\s*(.*?)\s*(?:@\s*(.*))?$', line)
        if not m: sys.exit('%s:%d: not "key: value"' % (path, n))
        if m.group(1) in s: sys.exit('%s:%d: %s given twice' % (path, n, m.group(1)))
        s[m.group(1)], src[m.group(1)] = m.group(2), m.group(3) or ''
    return s, src


def load():
    out = {}
    for path in sorted(glob.glob(os.path.join(ROOT, 'singer', 'styles', '*.style'))):
        s, src = read(path)
        name = s.get('name')
        if name != os.path.basename(path)[:-6]: sys.exit('%s: name "%s" is not the file\'s' % (path, name))
        r = dict(name=name, school=s.get('school'), src=src, lic=[], dens=[])
        if r['school'] not in ('speech', 'classical'): sys.exit('%s: school speech or classical' % path)
        for l in LAYERS:
            v = s.get('licence.' + l, '').split()
            if len(v) != 2 or v[0] not in '0123': sys.exit('%s: licence.%s: "level density"' % (path, l))
            r['lic'].append(int(v[0])); r['dens'].append(float(v[1]))
        r['step_most_ms'] = float(s.get('never.step_most_ms', '0'))
        r['step_third_ms'] = float(s.get('never.step_third_ms', '0'))
        r['step_less_ms'] = float(s.get('never.step_less_ms', '0'))
        r['scoop_most_c'] = float(s.get('never.scoop_most_c', '0'))
        if s.get('never.added_pitch', 'yes') not in ('yes', 'no'): sys.exit('%s: never.added_pitch: yes or no' % path)
        r['added_pitch'] = s.get('never.added_pitch', 'yes') == 'yes'
        for k in VALUES:
            if k not in s: sys.exit('%s: %s missing' % (path, k))
            r[k] = float(s[k])
        known = {'name', 'school'} | {'licence.' + l for l in LAYERS} | {'never.step_most_ms', 'never.step_third_ms', 'never.step_less_ms', 'never.scoop_most_c', 'never.added_pitch'} | set(VALUES)
        for k in s:
            if k not in known: sys.exit('%s: "%s" is not a key' % (path, k))
        # the licence
        lic = dict(zip(LAYERS, r['lic']))
        bad = []
        if r['layback_ms'] > 0 and lic['time'] < 2: bad.append('layback_ms needs licence.time 2 (expected variation)')
        if r['stress_scoop_st'] > 0 and lic['inflection'] < 1: bad.append('stress_scoop_st needs licence.inflection 1')
        if r['turn_chance'] > 0 and lic['ornament'] < 3: bad.append('turn_chance needs licence.ornament 3 (improvised)')
        if r['turn_chance'] > 0 and not r['added_pitch']: bad.append('turn_chance adds pitches, never.added_pitch says no')
        if r['turn_mischief'] > 0 and r['turn_chance'] <= 0: bad.append('turn_mischief without turn_chance')
        if r['scoop_most_c'] > 0 and 100 * r['stress_scoop_st'] > r['scoop_most_c']: bad.append('stress_scoop_st is over never.scoop_most_c')
        if r['step_third_ms'] > 0 and r['step_most_ms'] > 0 and r['step_third_ms'] > r['step_most_ms']: bad.append('a minor third slower than the larger steps')
        if r['step_third_ms'] > 0 and r['step_third_ms'] - 2 * r['step_less_ms'] < 40: bad.append('a semitone under 40 ms')
        if not 0 <= r['word_gap_share'] <= 0.3: bad.append('word_gap_share 0 .. 0.3')
        for l in LAYERS:
            if lic[l] == 0 and r['dens'][LAYERS.index(l)] > 0: bad.append('licence.%s is 0 with a density' % l)
        if bad: sys.exit('%s: %s' % (path, '; '.join(bad)))
        out[name] = r
    if set(out) != set(ORDER): sys.exit('the styles are %s, the singer\'s are %s' % (sorted(out), sorted(ORDER)))
    return [out[n] for n in ORDER]


def header(rows):
    L = ['// The singer\'s styles as a table: written by tools/singerstyles.py from singer/styles/*.style. Not edited by hand.',
         '// (SingerDesign.md 9.2; the rows in JazzSinger::Style\'s order.)',
         '#pragma once', '', 'namespace pajupilli {', '',
         '// The licence\'s layers (SingerDesign.md 6.4) and levels: 0 as written, 1 conventions only, 2 expected variation,',
         '// 3 improvised.',
         'enum SingerLayer { kLayerTime, kLayerInflection, kLayerOrnament, kLayerParaphrase, kLayerForm, kLayerText, kSingerLayers };',
         '',
         'struct SingerStyleRow {',
         '  const char* name;',
         '  bool classicalSchool;          // the school: the classical one, or the speech-level (scat) one',
         '  int licence[kSingerLayers];    // each layer\'s level',
         '  float density[kSingerLayers];  // events a phrase where the layer is open',
         '  float stepMostMs;              // never: a step over a minor third inside a syllable longer than this (0: no limit)',
         '  float stepThirdMs, stepLessMs; // never: a minor third longer than stepThirdMs, each semitone under it stepLessMs less (0: no limit)',
         '  float scoopMostC;              // never: a note begun further under its pitch than this (0: no limit)',
         '  bool addedPitch;               // false: never a pitch that is not written',
         '  float laybackMs;               // the heavy syllables behind the beat',
         '  float stressScoopSt;           // a weighted syllable begun this far under its note, x its weight',
         '  float turnChance, turnMischief;  // a turn at a long note\'s beginning: its chance, and what the mischief adds',
         '  float wordGapShare, wordGapMostMs;  // an unweighted last syllable\'s silence before the next word: its share of the note, and its most (0: no limit)',
         '  float phraseClock;             // 1: the phrase\'s own clock (held back before a goal note, given back after)',
         '  double vibLeastS, vibDelayMostS, vibRateX;  // the vibrato: on every note over vibLeastS no later than vibDelayMostS in (0: placed), its rate x',
         '};', '',
         'inline constexpr SingerStyleRow kSingerStyles[] = {']
    f = lambda v: ('%g' % v) + ('f' if ('.' in '%g' % v or 'e' in '%g' % v) else '.0f')
    for r in rows:
        L.append('    {"%s", %s, {%s}, {%s}, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s},' % (
            r['name'], 'true' if r['school'] == 'classical' else 'false', ', '.join(str(v) for v in r['lic']), ', '.join(f(v) for v in r['dens']),
            f(r['step_most_ms']), f(r['step_third_ms']), f(r['step_less_ms']), f(r['scoop_most_c']), 'true' if r['added_pitch'] else 'false', f(r['layback_ms']), f(r['stress_scoop_st']), f(r['turn_chance']), f(r['turn_mischief']), f(r['word_gap_share']), f(r['word_gap_most_ms']), f(r['phrase_clock']), repr(float(r['vib_least_s'])), repr(float(r['vib_delay_most_s'])), repr(float(r['vib_rate_x']))))
    L += ['};', '', '}  // namespace pajupilli', '']
    return '\n'.join(L)


def card(r):
    L = ['%s (the %s school)' % (r['name'], 'classical' if r['school'] == 'classical' else 'speech-level')]
    for l, v, d in zip(LAYERS, r['lic'], r['dens']):
        L.append('  %-11s %d, %s%s' % (l, v, LEVELS[v], ', %g a phrase' % d if d > 0 else ''))
    nv = []
    if r['step_most_ms'] > 0: nv.append('a step over a minor third longer than %g ms' % r['step_most_ms'])
    if r['step_third_ms'] > 0: nv.append('a minor third longer than %g ms, a whole tone %g, a semitone %g' % (r['step_third_ms'], r['step_third_ms'] - r['step_less_ms'], r['step_third_ms'] - 2 * r['step_less_ms']))
    if r['scoop_most_c'] > 0: nv.append('a scoop over %g cents' % r['scoop_most_c'])
    if not r['added_pitch']: nv.append('a pitch that is not written')
    L.append('  never adds: ' + ('; '.join(nv) if nv else 'nothing forbidden'))
    L.append('  lay-back %g ms; stress scoop %g cents x weight; turn on a long note %g %% (+ %g %% x mischief)' % (r['layback_ms'], 100 * r['stress_scoop_st'], 100 * r['turn_chance'], 100 * r['turn_mischief']))
    heard = ['%s: %s' % (k, v) for k, v in r['src'].items() if v.startswith('heard')]
    if heard: L.append('  heard: ' + '; '.join(heard))
    return '\n'.join(L)


def main():
    rows = load()
    path = os.path.join(ROOT, 'src', 'singerstyle_data.h')
    h = header(rows)
    if '--card' in sys.argv:
        print('\n\n'.join(card(r) for r in rows)); return 0
    if '--check' in sys.argv:
        if not os.path.exists(path) or open(path).read() != h:
            print('src/singerstyle_data.h is not what singer/styles/*.style give: run tools/singerstyles.py'); return 1
        print('%d styles, the licence kept, src/singerstyle_data.h up to date' % len(rows)); return 0
    open(path, 'w').write(h)
    print('wrote src/singerstyle_data.h: %d styles' % len(rows))
    return 0


if __name__ == '__main__':
    sys.exit(main())
