"""kierros ("the round"): MusicXML -> wav -> MusicXML -> wav, judged as scores (vertaa) and as sound (Zimtohrli).

  python3 kierros.py single      each instrument alone on a line from the MIDI files
  python3 kierros.py combo N     N instruments together on N lines of one piece (several cases, random)
  python3 kierros.py piano       piano snippets from the MIDI files' piano parts
  python3 kierros.py table       the results so far

A case: work/cases/NAME/ truth.musicxml, truth.wav, est.musicxml (instruments chosen blind), est.wav,
known.musicxml (the true instruments given), semi.wav (the truth a semitone up: a scale for Zimtohrli), result.json.
"""
import os, sys, json, multiprocessing as mp
import numpy as np
import common, score, vertaa
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'progress')); import progress   # (progress as it goes)

MIDI = '/home/jyrki/midi/'
SECS = 10.0
# pieces whose tracks are lines played together: name: (file, [tracks])
LINES = {
    'quartet': ('quartet.mid', [1, 2, 3, 4]),
    'trio': ('bwv525-1.mid', [1, 2, 3]),
    'fugue': ('strings/quartet_bach_art_of_fugue_1.mid', None),
    'rach2': ('rachmaninov_concerto_2_1_(c)galimberti.mid', [1, 2, 3, 4, 5, 6, 7, 8]),
    'symph1': ('symphony_1_1_(c)lucarelli.mid', [1, 2, 3, 4, 5, 7]),
    'cello': ('bwv1007-1.mid', [1]),
    'sarabande': ('strings/cello_bach_suite1_sarabande.mid', None),
}
PIANO = {
    'rach2': ('rachmaninov_concerto_2_1_(c)galimberti.mid', [10]),
    'rach1': ('rachmaninoff_piano_concerto_1_1_(c)finley.mid', None),
    'nightingale': ('Anighting.mid', [0]),
    'benblues': ('benblues.mid', [1, 2]),
    'walking': ('walking.mid', [1]),
}
# K_CASES: another directory for a variant's cases (its truth and semitone renders copied from the default one when
# there); K_KNOWN_FROM: take the known-instrument result from that directory's case (it does not depend on the choice)
CASES = os.environ.get('K_CASES', common.WORK + '/cases')
BASE_CASES = common.WORK + '/cases'


def tracks_of(spec):
    f, trs = spec
    n = score.midi_notes(MIDI + f)
    if trs is None:
        trs = sorted({q['track'] for q in n if q['ch'] != 9})
        if f.startswith('rachmaninoff_piano_concerto_1'): trs = sorted({q['track'] for q in n if q['prog'] == 0})
    return {t: [q for q in n if q['track'] == t and q['ch'] != 9] for t in trs}


def mono(line):
    """The highest note at each onset; each note cut at the next onset."""
    by = {}
    for q in line: by[round(q['t'], 3)] = max(by.get(round(q['t'], 3), q), q, key=lambda z: z['key'])
    out = [dict(q) for _, q in sorted(by.items())]
    for a, b in zip(out, out[1:]): a['dur'] = min(a['dur'], b['t'] - a['t'])
    return [q for q in out if q['dur'] > 0.03]


def window(lines, rng, need=5, tries=400):
    ends = max(q['t'] for l in lines for q in l)
    for _ in range(tries):
        s = rng.uniform(0, max(0.1, ends - SECS))
        if all(sum(s <= q['t'] < s + SECS for q in l) >= need for l in lines): return s
    return None


def cut(line, s):
    out = []
    for q in line:
        if s <= q['t'] < s + SECS:
            r = dict(q); r['t'] = q['t'] - s + 0.5; r['dur'] = min(q['dur'], s + SECS - q['t']); out.append(r)
    return out


def fit(line, inst):
    """Moved by octaves to the instrument's range (the median near its middle), the rest folded in."""
    _, lo, hi = common.INST[inst]
    med = np.median([q['key'] for q in line])
    centre = lo + 0.45 * (hi - lo)
    sh = 12 * int(round((centre - med) / 12))
    out = []
    for q in line:
        k = q['key'] + sh
        while k < lo: k += 12
        while k > hi: k -= 12
        r = dict(q); r['key'] = k; r['part'] = inst; out.append(r)
    return out


def run_case(job):
    name, notes, progs = job
    d = '%s/%s' % (CASES, name); os.makedirs(d, exist_ok=True)
    rj = d + '/result.json'
    if os.path.exists(rj): return json.load(open(rj))
    import kuulija, shutil
    for f in ('truth.wav', 'semi.wav'):
        b = '%s/%s/%s' % (BASE_CASES, name, f)
        if d != os.path.dirname(b) and os.path.exists(b) and not os.path.exists(d + '/' + f): shutil.copy(b, d + '/' + f)
    score.write_xml(notes, progs, d + '/truth.musicxml')
    ref, ref_progs = score.read_xml(d + '/truth.musicxml')
    tw = common.render(d + '/truth.musicxml', d + '/truth.wav', secs=SECS + 2)
    x = common.load(tw)
    est, est_progs, info = kuulija.transcribe(x)
    score.write_xml(est, est_progs, d + '/est.musicxml')
    kf = os.environ.get('K_KNOWN_FROM')
    if kf and os.path.exists('%s/%s/known.musicxml' % (kf, name)):
        shutil.copy('%s/%s/known.musicxml' % (kf, name), d + '/known.musicxml')
    else:
        known, kp, _ = kuulija.transcribe(x, insts=[common.PROG2NAME[p] for p in progs.values()])
        score.write_xml(known, kp, d + '/known.musicxml')
    e, ep = score.read_xml(d + '/est.musicxml'); k, kpp = score.read_xml(d + '/known.musicxml')
    r = dict(name=name, truth=sorted(progs), chosen=info['insts'],
             share={a: round(b, 3) for a, b in sorted(info['share'].items(), key=lambda q: -q[1])[:6]},
             blind=vertaa.compare(ref, ref_progs, e, ep), known=vertaa.compare(ref, ref_progs, k, kpp))
    # the sound: the blind result rendered, against the truth's render; the truth a semitone up as the scale
    if e:
        ew = common.render(d + '/est.musicxml', d + '/est.wav', secs=SECS + 2)
        r['z'] = vertaa.zdist(x, common.load(ew))
    else: r['z'] = None
    semi = [dict(q, key=q['key'] + 1) for q in ref]
    score.write_xml(semi, ref_progs, d + '/semi.musicxml')
    r['z_semi'] = vertaa.zdist(x, common.load(common.render(d + '/semi.musicxml', d + '/semi.wav', secs=SECS + 2)))
    json.dump(r, open(rj, 'w'), indent=1)
    return r


def jobs_single(seed=1):
    rng = np.random.default_rng(seed)
    pool = {k: tracks_of(v) for k, v in LINES.items()}
    lines = [(k, t, mono(l)) for k, ls in pool.items() for t, l in ls.items() if len(l) > 20]
    out = []
    for inst in common.INST:
        src, t, line = lines[rng.integers(len(lines))]
        s = window([line], rng)
        if s is None: continue
        notes = fit(cut(line, s), inst)
        out.append(('single_%s_%s%d' % (inst, src, t), notes, {inst: common.INST[inst][0]}))
    return out


def jobs_combo(n, cases=6, seed=2):
    rng = np.random.default_rng(seed + 100 * n)
    pool = {k: tracks_of(v) for k, v in LINES.items()}
    pool = {k: {t: mono(l) for t, l in v.items() if len(l) > 20} for k, v in pool.items()}
    srcs = [k for k, v in pool.items() if len(v) >= n]
    out = []
    names = list(common.INST)
    while len(out) < cases:
        src = srcs[rng.integers(len(srcs))]
        trs = list(rng.choice(sorted(pool[src]), n, replace=False))
        lines = [pool[src][t] for t in trs]
        s = window(lines, rng, need=4)
        if s is None: continue
        insts = list(rng.choice(names, n, replace=False))
        notes = [q for l, i in zip(lines, insts) for q in fit(cut(l, s), i)]
        out.append(('combo%d_%s_%s_%d' % (n, '+'.join(insts), src, len(out)), notes, {i: common.INST[i][0] for i in insts}))
    return out


def jobs_piano(cases=8, seed=3):
    rng = np.random.default_rng(seed)
    out = []
    srcs = {k: tracks_of(v) for k, v in PIANO.items()}
    while len(out) < cases:
        k = list(srcs)[rng.integers(len(srcs))]
        allnotes = [q for l in srcs[k].values() for q in l]
        s = window([allnotes], rng, need=12)
        if s is None: continue
        notes = [dict(q, part='piano') for q in cut(allnotes, s)]
        for q in notes: q['key'] = int(np.clip(q['key'], 21, 108))
        out.append(('piano_%s_%d' % (k, len(out)), notes, {'piano': 0}))
    return out


def table(rows):
    print('%-58s %5s %5s %5s %5s %5s | %5s %5s | %6s %6s | %s' % ('case', 'K', 'F', 'Foff', 'inst', 'vel', 'Kkn', 'Fkn', 'z', 'zsemi', 'chosen'))
    for r in rows:
        b, k = r['blind'], r['known']
        print('%-58s %5.2f %5.2f %5.2f %5.2f %5.2f | %5.2f %5.2f | %6.4f %6.4f | %s' % (
            r['name'][:58], b['K'], b['F'], b['Foff'], b['inst'], b['vel'], k['K'], k['F'], r['z'] or np.nan, r['z_semi'], ','.join(r['chosen'])))
    if rows:
        m = lambda f: np.nanmean([f(r) for r in rows])
        print('%-58s %5.2f %5.2f %5.2f %5.2f %5.2f | %5.2f %5.2f | %6.4f %6.4f' % (
            'mean (%d)' % len(rows), m(lambda r: r['blind']['K']), m(lambda r: r['blind']['F']), m(lambda r: r['blind']['Foff']),
            m(lambda r: r['blind']['inst']), m(lambda r: r['blind']['vel']), m(lambda r: r['known']['K']), m(lambda r: r['known']['F']),
            m(lambda r: r['z'] if r['z'] is not None else np.nan), m(lambda r: r['z_semi'])))


if __name__ == '__main__':
    what = sys.argv[1]
    if what == 'table':
        import glob
        pre = sys.argv[2] if len(sys.argv) > 2 else ''
        rows = [json.load(open(p)) for p in sorted(glob.glob(CASES + '/%s*/result.json' % pre))]  # K_CASES picks the set
        table(rows); sys.exit()
    if what == 'all': jobs = jobs_single() + jobs_combo(2) + jobs_combo(3) + jobs_combo(5) + jobs_piano()
    else: jobs = jobs_single() if what == 'single' else jobs_piano() if what == 'piano' else jobs_combo(int(sys.argv[2]))
    if len(sys.argv) > 3: jobs = [j for j in jobs if sys.argv[3] in j[0]]
    rows = progress.pmap(run_case, jobs, int(os.environ['K_PROCS']) if 'K_PROCS' in os.environ else None, label='kierros-' + what)
    table(rows)
