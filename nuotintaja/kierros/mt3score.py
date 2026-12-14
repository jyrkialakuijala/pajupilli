"""YourMT3+ as a baseline on kierros' cases (PROPOSALS 55): work/mt3/mid/CASE.mid (made by
~/midi_convert/batch_to_midi.py from the cases' truth.wav) scored against the case's truth with vertaa.compare,
beside kuulija's blind result.

  python3 mt3score.py [CASES_DIR]      the table; CASES_DIR defaults to work/cases
"""
import sys, os, glob, json, numpy as np
import common, score, vertaa

MT3 = common.WORK + '/mt3/mid'


def notes_of(path):
    """The MIDI's notes as {t, dur, key, vel, part} and {part: program}; drums (channel 10) dropped."""
    out, progs = [], {}
    for q in score.midi_notes(path):
        if q['prog'] == 128: continue
        part = 'p%d' % q['prog']; progs[part] = q['prog']
        out.append(dict(t=q['t'], dur=q['dur'], key=q['key'], vel=q['vel'], part=part))
    return out, progs


def one(d):
    name = os.path.basename(d.rstrip('/'))
    mid = '%s/%s.mid' % (MT3, name)
    if not os.path.exists(mid): return None
    ref, rp = score.read_xml(d + '/truth.musicxml')
    est, ep = notes_of(mid)
    r = json.load(open(d + '/result.json'))
    return dict(name=name, mt3=vertaa.compare(ref, rp, est, ep), blind=r['blind'],
                mt3_insts=sorted({common.PROG2NAME.get(p, 'gm%d' % p) for p in ep.values()}), truth=r['truth'])


if __name__ == '__main__':
    cases = sys.argv[1] if len(sys.argv) > 1 else common.WORK + '/cases'
    rows = [r for r in (one(d) for d in sorted(glob.glob(cases + '/*/'))) if r]
    keys = ('K', 'F', 'P', 'R', 'Foff', 'inst', 'fam')
    print('%-46s ' % 'case' + ' '.join('%5s' % k for k in keys) + ' | ' + ' '.join('%5s' % k for k in keys[:3]) + ' (kuulija) | mt3 instruments')
    for r in rows:
        print('%-46s ' % r['name'][:46] + ' '.join('%5.2f' % r['mt3'][k] for k in keys) + ' | ' +
              ' '.join('%5.2f' % r['blind'][k] for k in keys[:3]) + ' | ' + ','.join(r['mt3_insts']))
    for grp in ('single', 'combo2', 'combo3', 'combo5', 'piano', ''):
        g = [r for r in rows if r['name'].startswith(grp)]
        if not g: continue
        print('%-46s ' % ('mean %s (%d)' % (grp or 'all', len(g))) + ' '.join('%5.2f' % np.mean([r['mt3'][k] for r in g]) for k in keys) +
              ' | ' + ' '.join('%5.2f' % np.mean([r['blind'].get(k, np.nan) for r in g]) for k in keys))
