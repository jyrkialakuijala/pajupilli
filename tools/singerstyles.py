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
ORDER = ('jazz', 'ballad', 'bebop', 'baroque', 'classical', 'romantic', 'folk', 'opera')  # JazzSinger::Style's order
VALUES = ('layback_ms', 'stress_scoop_st', 'turn_chance', 'turn_mischief', 'word_gap_share', 'word_gap_most_ms', 'phrase_clock', 'vib_least_s', 'vib_delay_most_s', 'vib_rate_x', 'vib_man_halfway', 'vib_man_start', 'release_s', 'cons_sung_x', 'cons_hiss_x')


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
        r['vibrato_c'] = float(s.get('never.vibrato_c', '0'))
        for k in VALUES:
            if k not in s: sys.exit('%s: %s missing' % (path, k))
            r[k] = float(s[k])
        r['registers'] = s.get('registers', '')
        if r['registers'] not in ('mix', 'break', 'none'): sys.exit('%s: registers: mix, break or none' % path)
        r['reg_man_top'] = float(s.get('reg_man_top', '0.4'))
        if not 0 <= r['reg_man_top'] <= 1: sys.exit('%s: reg_man_top 0 .. 1' % path)
        r['reg_zone_keys'] = float(s.get('reg_zone_keys', '0'))
        r['reg_head_sq'] = float(s.get('reg_head_sq', '1'))
        if not 0 <= r['reg_zone_keys'] <= 12 or not 0 <= r['reg_head_sq'] <= 1.5: sys.exit('%s: reg_zone_keys 0 .. 12, reg_head_sq 0 .. 1.5' % path)
        known = {'name', 'school', 'registers', 'reg_man_top', 'reg_zone_keys', 'reg_head_sq'} | {'licence.' + l for l in LAYERS} | {'never.step_most_ms', 'never.step_third_ms', 'never.step_less_ms', 'never.scoop_most_c', 'never.added_pitch', 'never.vibrato_c'} | set(VALUES)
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
        if r['vib_man_halfway'] < 0 or r['vib_man_start'] < 0 or r['vib_man_halfway'] + r['vib_man_start'] > 1: bad.append('vib_man_halfway + vib_man_start 0 .. 1')
        if r['vibrato_c'] > 0 and r['vib_delay_most_s'] > 0: bad.append('never.vibrato_c with a vibrato on every note (vib_delay_most_s)')
        if r['release_s'] < 0 or r['release_s'] > 1: bad.append('release_s 0 .. 1')
        if not 0.5 <= r['cons_sung_x'] <= 2 or not 0.5 <= r['cons_hiss_x'] <= 2: bad.append('cons_sung_x and cons_hiss_x 0.5 .. 2')
        for l in LAYERS:
            if lic[l] == 0 and r['dens'][LAYERS.index(l)] > 0: bad.append('licence.%s is 0 with a density' % l)
        if bad: sys.exit('%s: %s' % (path, '; '.join(bad)))
        out[name] = r
    if set(out) != set(ORDER): sys.exit('the styles are %s, the singer\'s are %s' % (sorted(out), sorted(ORDER)))
    return [out[n] for n in ORDER]


def lexicon():
    """singer/styles/scat.lexicon: (class, who, word) in its order."""
    path = os.path.join(ROOT, 'singer', 'styles', 'scat.lexicon')
    out = []
    for n, line in enumerate(open(path, encoding='utf-8'), 1):
        line = line.split('#')[0].strip()
        if not line: continue
        m = re.match(r'([1-4])\s+([BLE])\s+(\S.*)$', line)
        if not m: sys.exit('%s:%d: "class who word": class 1-4, who B, L or E' % (path, n))
        word = m.group(3).split()
        for syl in word:
            if not re.fullmatch(r'[a-zA-Z@]{1,4}', syl): sys.exit('%s:%d: "%s" is not a syllable of the singer\'s spelling' % (path, n, syl))
        out.append((int(m.group(1)), m.group(2), ' '.join(word)))
    if not out: sys.exit('%s: no words' % path)
    return out


MANNER_NUMBERS = ('level_db', 'range', 'air', 'adduct', 'larynx_cm', 'release_s', 'near_db')


def manners():
    """singer/manners/*.manner: the traditions' manners' whole-song numbers, by tradition, in their order."""
    out = []
    for path in sorted(glob.glob(os.path.join(ROOT, 'singer', 'manners', '*.manner'))):
        s, src = read(path)
        if s.get('tradition') != 'latam': sys.exit('%s: tradition: latam (the one so far)' % path)
        for k in ('name', 'kind', 'order', 'names') + MANNER_NUMBERS:
            if k not in s: sys.exit('%s: %s missing' % (path, k))
        for k in s:
            if k not in ('name', 'tradition', 'kind', 'order', 'names') + MANNER_NUMBERS: sys.exit('%s: "%s" is not a key' % (path, k))
        r = {k: float(s[k]) for k in MANNER_NUMBERS}
        r.update(name=s['name'], kind=s['kind'], order=int(s['order']), names=s['names'].split('|'), path=path)
        bad = []
        if not 0 <= r['air'] <= 1: bad.append('air 0 .. 1')
        if not 0.5 <= r['adduct'] <= 1.5: bad.append('adduct 0.5 .. 1.5')
        if not 0 < r['release_s'] <= 1: bad.append('release_s 0 .. 1')
        if r['range'] <= 0: bad.append('range over 0')
        if bad: sys.exit('%s: %s' % (path, '; '.join(bad)))
        out.append(r)
    out.sort(key=lambda r: r['order'])
    if [r['order'] for r in out] != list(range(len(out))): sys.exit('singer/manners: the orders are not 0 .. %d' % (len(out) - 1))
    return out


def manner_header(ms):
    f = lambda v: repr(float(v)) + 'f'
    L = ['// The singing manners\' whole-song numbers: written by tools/singerstyles.py from singer/manners/*.manner. Not edited',
         '// by hand. (SingerDesign.md 9.2; 17 step 5.)', '#pragma once', '', '#include <utility>', '', '#include "sing_latam.h"', '',
         'namespace pajupilli {', '',
         '// The Latin American manners (src/sing_latam.h LatamManner): kind, name, level dB, range, air, adduct, larynx cm,',
         '// release s, near dB.',
         'inline const LatamManner kLatamManners[] = {']
    for r in ms:
        L.append('    {LatamKind::%s, "%s", %s},' % (r['kind'], r['name'], ', '.join(f(r[k]) for k in MANNER_NUMBERS)))
    L += ['};', '', '// What PJ_SINGER_MANNER may call each.', 'inline const std::pair<const char*, LatamKind> kLatamNames[] = {']
    for r in ms:
        for a in r['names']:
            L.append('    {"%s", LatamKind::%s},' % (a, r['kind']))
    L += ['};', '', '}  // namespace pajupilli', '']
    return '\n'.join(L)


def header(rows, lex=()):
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
         '  double vibManHalfway, vibManStart;  // a man in the speech-level school: the shares of his long notes whose vibrato comes about half-way, from the start (the rest: a trace at the end); 0 0: not so placed',
         '  double releaseS;               // a note let go to breath before a silence over its last so many s (0: not let go)',
         '  float vibratoC;                // never: a vibrato wider than this, cents (0: no limit)',
         '  float consSungX, consHissX;    // the diction: a syllable\'s m n ng l x consSungX (sung on), its s sh f th x consHissX',
         '  int registers;                 // the passaggio: 0 no register plan, 1 the mix, 2 the break (src/sing_registers.h)',
         '  float regManTop;               // a man\'s share of the thin mechanism at his zone\'s top in the mix',
         '  float regZoneKeys, regHeadSq;  // the mix: its span in keys round the voice\'s zone (0: the zone\'s own), the head mix\'s squeeze',
         '};', '',
         'inline constexpr SingerStyleRow kSingerStyles[] = {']
    f = lambda v: ('%g' % v) + ('f' if ('.' in '%g' % v or 'e' in '%g' % v) else '.0f')
    for r in rows:
        L.append('    {"%s", %s, {%s}, {%s}, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %s, %d, %s, %s, %s},' % (
            r['name'], 'true' if r['school'] == 'classical' else 'false', ', '.join(str(v) for v in r['lic']), ', '.join(f(v) for v in r['dens']),
            f(r['step_most_ms']), f(r['step_third_ms']), f(r['step_less_ms']), f(r['scoop_most_c']), 'true' if r['added_pitch'] else 'false', f(r['layback_ms']), f(r['stress_scoop_st']), f(r['turn_chance']), f(r['turn_mischief']), f(r['word_gap_share']), f(r['word_gap_most_ms']), f(r['phrase_clock']), repr(float(r['vib_least_s'])), repr(float(r['vib_delay_most_s'])), repr(float(r['vib_rate_x'])), repr(float(r['vib_man_halfway'])), repr(float(r['vib_man_start'])), repr(float(r['release_s'])), f(r['vibrato_c']), f(r['cons_sung_x']), f(r['cons_hiss_x']), {'none': 0, 'mix': 1, 'break': 2}[r['registers']], f(r['reg_man_top']), f(r['reg_zone_keys']), f(r['reg_head_sq'])))
    L += ['};', '']
    L += ['// The scat singers\' words (singer/styles/scat.lexicon): how rare (1 common .. 4 rare), whose (B everyone\'s,',
          '// L the men\'s, Louis Armstrong\'s; E the women\'s, Ella Fitzgerald\'s), the word in the singer\'s spelling.',
          'struct ScatLexWord { int cls; char who; const char* text; };',
          'inline constexpr ScatLexWord kScatLex[] = {']
    for c, w, t in lex:
        L.append('    {%d, \'%s\', "%s"},' % (c, w, t))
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
    if r['vibrato_c'] > 0: nv.append('a vibrato over %g cents' % r['vibrato_c'])
    L.append('  never adds: ' + ('; '.join(nv) if nv else 'nothing forbidden'))
    L.append('  lay-back %g ms; stress scoop %g cents x weight; turn on a long note %g %% (+ %g %% x mischief)' % (r['layback_ms'], 100 * r['stress_scoop_st'], 100 * r['turn_chance'], 100 * r['turn_mischief']))
    heard = ['%s: %s' % (k, v) for k, v in r['src'].items() if v.startswith('heard')]
    if heard: L.append('  heard: ' + '; '.join(heard))
    return '\n'.join(L)


def numbers():
    """singer/manners/*.numbers: the other traditions' whole-song numbers, each under the knob that overrides it."""
    out = []
    for path in sorted(glob.glob(os.path.join(ROOT, 'singer', 'manners', '*.numbers'))):
        s, src = read(path)
        tr = s.get('tradition')
        if not tr or not os.path.exists(os.path.join(ROOT, 'src', 'sing_%s.cc' % tr)): sys.exit('%s: tradition: one with a src/sing_*.cc' % path)
        code = open(os.path.join(ROOT, 'src', 'sing_%s.cc' % tr)).read()
        for k, v in s.items():
            if k == 'tradition': continue
            if not re.fullmatch(r'PJ_[A-Z0-9_]+', k): sys.exit('%s: "%s" is not a knob\'s name' % (path, k))
            try: float(v)
            except ValueError: sys.exit('%s: %s: "%s" is not a number' % (path, k, v))
            if 'mannerv::%s' % k not in code: sys.exit('%s: %s is not used in src/sing_%s.cc' % (path, k, tr))
            out.append((tr, k, v))
    names = [k for _, k, _ in out]
    if len(set(names)) != len(names): sys.exit('singer/manners/*.numbers: a knob given twice')
    return out


def numbers_header(ns):
    L = ['// The traditions\' whole-song numbers: written by tools/singerstyles.py from singer/manners/*.numbers. Not edited by',
         '// hand. Each is the default of the knob of its name. (SingerDesign.md 9.2; 17 step 5.)', '#pragma once', '',
         'namespace pajupilli {', 'namespace mannerv {', '']
    last = None
    for tr, k, v in ns:
        if tr != last:
            if last: L.append('')
            L.append('// src/sing_%s.cc' % tr); last = tr
        L.append('inline constexpr double %s = %s;' % (k, v))
    L += ['', '}  // namespace mannerv', '}  // namespace pajupilli', '']
    return '\n'.join(L)


def deliveries():
    """singer/deliveries.table: the director's deliveries and what each does to the passaggio."""
    path = os.path.join(ROOT, 'singer', 'deliveries.table')
    s, src = read(path)
    out = []
    for name, v in s.items():
        f = v.split()
        if len(f) != 24 or f[0] not in ('mix', 'yodel'): sys.exit('%s: %s: "school shift width top sq air hold deep press cq adduct larynx twang nose grit onset bite flash tail lag vib vlate scoop cons"' % (path, name))
        try: x = [float(a) for a in f[1:]]
        except ValueError: sys.exit('%s: %s: not numbers' % (path, name))
        shift, width, top, sq, air, hold, deep, press, cq, adduct, larynx, twang, nose, grit, onset, bite, flash, tail, lag, vib, vlate, scoop, cons = x
        if not (-6 <= shift <= 6 and 0.4 <= width <= 2 and 0.2 <= top <= 3 and 0.2 <= sq <= 1.6 and 0.5 <= air <= 2 and 0.3 <= hold <= 2 and -3 <= deep <= 3):
            sys.exit('%s: %s: shift -6..6, width 0.4..2, top 0.2..3, sq 0.2..1.6, air 0.5..2, hold 0.3..2, deep -3..3' % (path, name))
        if not (0.3 <= press <= 2.6 and -0.5 <= cq <= 0.6 and 0.6 <= adduct <= 2.2 and -1.5 <= larynx <= 1.5 and (twang == 0 or 0.15 <= twang <= 1.0) and 0 <= nose <= 0.1 and 0 <= grit <= 0.15 and -1 <= onset <= 1 and 0 <= bite <= 1 and 0 <= flash <= 0.15 and 0 <= tail <= 1 and -60 <= lag <= 100 and 0 <= vib <= 1.5 and 0.5 <= vlate <= 2 and 0 <= scoop <= 0.6 and 0.6 <= cons <= 1.5):
            sys.exit('%s: %s: press 0.3..2.6 (the practised ladder), cq -0.5..0.6, adduct 0.6..2.2, larynx -1.5..1.5, twang 0 or 0.15..1 cm^2, nose 0..0.1, grit 0..0.15, onset -1..1, bite 0..1, flash 0..0.15, tail 0..1, lag -60..100, vib 0..1.5, vlate 0.5..2, scoop 0..0.6, cons 0.6..1.5' % (path, name))
        out.append((name, f[0], x, src[name]))
    if not out or out[0][0] != 'neutral': sys.exit('%s: the first delivery is neutral' % path)
    return out


def delivery_header(ds):
    f = lambda v: ('%g' % v) + ('f' if ('.' in '%g' % v or 'e' in '%g' % v) else '.0f')
    L = ['// The deliveries: written by tools/singerstyles.py from singer/deliveries.table. Not edited by hand.',
         '// (SingerDesign.md 3.5; src/sing_registers.h: what each does to the passaggio.)', '#pragma once', '',
         'namespace pajupilli {', '',
         'struct SingerDelivery {',
         '  const char* name;',
         '  bool yodel;           // the yodel\'s flips instead of the crossfade',
         '  float shift, width;   // the zone moved (keys, + the chest higher), x its span',
         '  float top, sq, air;   // x the thin share at the top, x the head mix\'s squeeze, x its opening',
         '  float hold, deep;     // x a dip\'s held time before the chest, + keys the head mix carries down',
         '  float press, cq;      // x the lung pressure (the gain x press^-1.5), + the thick fold\'s squeeze',
         '  float adduct, larynx; // x the folds\' rest opening, cm the larynx lower',
         '  float twang, nose;    // the epilarynx narrowed to (cm^2; 0: as is), + the nasal port (cm^2)',
         '  float grit;           // + the folds\' alternation: a growl\'s partial at half the pitch',
         '  float onset, bite;    // the words: a phrase\'s first (+ aspirate, - hard), a stressed word\'s ring',
         '  float flash, tail;    // the peak note\'s grit, the last note\'s breath tail',
         '  float lag, vib, vlate; // ms behind the beat on the style\'s lay-back, x the vibrato\'s depth, x its delay',
         '  float scoop, cons;    // + semitones a weighted syllable begins under, x the consonants\' lengths',
         '};', '',
         'inline constexpr SingerDelivery kSingerDeliveries[] = {']
    for name, school, x, src in ds:
        L.append('    {"%s", %s, %s},  // %s' % (name, 'true' if school == 'yodel' else 'false', ', '.join(f(v) for v in x), src))
    L += ['};', '', '}  // namespace pajupilli', '']
    return '\n'.join(L)


def main():
    rows = load()
    path = os.path.join(ROOT, 'src', 'singerstyle_data.h')
    h = header(rows, lexicon())
    if '--card' in sys.argv:
        print('\n\n'.join(card(r) for r in rows)); return 0
    mpath = os.path.join(ROOT, 'src', 'singermanner_data.h')
    mh = manner_header(manners())
    npath = os.path.join(ROOT, 'src', 'singernumbers_data.h')
    nh = numbers_header(numbers())
    dpath = os.path.join(ROOT, 'src', 'singerdelivery_data.h')
    dh = delivery_header(deliveries())
    if '--check' in sys.argv:
        if not os.path.exists(path) or open(path).read() != h:
            print('src/singerstyle_data.h is not what singer/styles/*.style give: run tools/singerstyles.py'); return 1
        if not os.path.exists(mpath) or open(mpath).read() != mh:
            print('src/singermanner_data.h is not what singer/manners/*.manner give: run tools/singerstyles.py'); return 1
        if not os.path.exists(npath) or open(npath).read() != nh:
            print('src/singernumbers_data.h is not what singer/manners/*.numbers give: run tools/singerstyles.py'); return 1
        if not os.path.exists(dpath) or open(dpath).read() != dh:
            print('src/singerdelivery_data.h is not what singer/deliveries.table gives: run tools/singerstyles.py'); return 1
        print('%d styles, the licence kept, src/singerstyle_data.h up to date' % len(rows)); return 0
    open(path, 'w').write(h)
    open(mpath, 'w').write(mh)
    open(npath, 'w').write(nh)
    open(dpath, 'w').write(dh)
    print('wrote src/singerstyle_data.h: %d styles; src/singermanner_data.h: %d manners; src/singernumbers_data.h: %d numbers; src/singerdelivery_data.h: %d deliveries'
          % (len(rows), len(manners()), len(numbers()), len(deliveries())))
    return 0


if __name__ == '__main__':
    sys.exit(main())
