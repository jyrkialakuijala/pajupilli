"""mankeli on several voices: pajupilli's duets (corpus.py duets), each voice's notes known (the score's, standing for
nuotintaja's). zr and back as bench.py's; and each voice's vibrato data written to work/out/duets/PAIR_PIECE.json
(vibdata: rate, depth, onset, wobble, synchronised to the eighths at the score's tempo, to the other voice).

  python3 duetbench.py NAME [knob=value ...] [--pieces duetA,duetB]
"""
import os, sys, ast, json, time, multiprocessing as mp
import numpy as np
import corpus, mankeli as M, vibdata as V, bench

HERE = os.path.dirname(os.path.abspath(__file__))
BPM = 60.0   # (the corpus's MIDI: a beat a second)


def one(job):
    pair, piece, kw = job
    base = '%s/%s_%s' % (corpus.OUT, corpus.duet_name(pair), piece)
    vib, flat = bench.load(base + '_vib.wav'), bench.load(base + '_flat.wav')
    ns = corpus.duet_notes(pair, piece)
    voices = {inst: [(s, s + d, k) for s, d, k, _ in n] for inst, n in zip(pair, ns)}
    sound, out = M.split_voices(vib, voices, insts={i: i for i in pair}, **kw)
    back = M.rebuild_voices(out)
    z0 = bench.zdist(flat, vib)
    r = dict(zr=bench.zdist(flat, sound) / z0 if z0 > 0 else np.nan, back=bench.zdist(vib, back) / z0 if z0 > 0 else np.nan)
    rows = {}
    for inst in pair:
        rows[inst] = V.beat_sync(V.per_note(out[inst], [(a, b) for a, b, _ in voices[inst]]), out[inst], BPM)
    V.voice_sync(out[pair[0]], rows[pair[0]], out[pair[1]], rows[pair[1]])
    d = HERE + '/work/out/duets'; os.makedirs(d, exist_ok=True)
    V.to_json('%s/%s_%s.json' % (d, corpus.duet_name(pair), piece), rows)
    r['vib_notes'] = {i: sum(1 for x in rows[i] if x.get('vibrato')) for i in pair}
    r['sync'] = {i: [x['sync'] for x in V.clean(rows[i]) if x['sync']] for i in pair}
    return pair, piece, r


if __name__ == '__main__':
    a = sys.argv[1:]; kw = {}; pieces = list(corpus.DUET_SEEDS); name = a[0]
    for x in a[1:]:
        if x.startswith('--pieces='): pieces = x.split('=', 1)[1].split(',')
        elif '=' in x: k, v = x.split('=', 1); kw[k] = ast.literal_eval(v)
    jobs = [(p, pc, kw) for p in corpus.DUETS for pc in pieces]
    with mp.Pool(len(jobs)) as pool: res = pool.map(one, jobs)
    for pair, pc, r in res:
        print('  %-16s %-6s zr %.3f  back %.3f  vibrato notes %s  synced %s' % (corpus.duet_name(pair), pc, r['zr'], r['back'], r['vib_notes'], r['sync']))
    line = '%-14s duets zr %.4f  back %.3f  %s' % (name, np.nanmean([r['zr'] for *_, r in res]), np.nanmean([r['back'] for *_, r in res]), json.dumps(kw))
    print(line)
    with open(HERE + '/work/bench.tsv', 'a') as f: f.write(time.strftime('%m-%d %H:%M ') + line + '\n')
