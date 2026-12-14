#!/home/jyrki/.venvs/score/bin/python
# A copy of a MIDI file cut off at END_S seconds of its render (the tempo map / SCALE, tempos.tsv's x), its
# sounding notes let go there: to render a listening pair's passage without the rest of the piece (CLAUDE.md).
# Usage: tools/cutmid.py IN.mid OUT.mid END_S SCALE
import mido, sys
src, dst, end_s, scale = sys.argv[1], sys.argv[2], float(sys.argv[3]), float(sys.argv[4])
m = mido.MidiFile(src); div = m.ticks_per_beat
tempos = sorted((t, msg.tempo) for tr in m.tracks for t, msg in ((sum(x.time for x in tr[:i+1]), tr[i]) for i in range(len(tr))) if msg.type == 'set_tempo')
def sec(tick):
    s = 0; last = 0; tp = 500000
    for tt, tv in tempos:
        if tt >= tick: break
        s += (tt - last) * tp / div / 1e6; last = tt; tp = tv
    return (s + (tick - last) * tp / div / 1e6) / scale
lo, hi = 0, 10**7
while hi - lo > 1:
    mid = (lo + hi) // 2
    lo, hi = (mid, hi) if sec(mid) < end_s else (lo, mid)
cut = hi
out = mido.MidiFile(ticks_per_beat=div, type=m.type)
for tr in m.tracks:
    t = 0; ev = []; on = set()
    for msg in tr:
        t += msg.time
        if msg.is_meta and msg.type == 'end_of_track': continue
        if t > cut:
            if msg.type in ('note_off', 'note_on') and (msg.channel, msg.note) in on and (msg.type == 'note_off' or msg.velocity == 0):
                ev.append((cut, mido.Message('note_off', channel=msg.channel, note=msg.note))); on.discard((msg.channel, msg.note))
            continue
        if msg.type == 'note_on' and msg.velocity > 0: on.add((msg.channel, msg.note))
        elif msg.type in ('note_off', 'note_on'): on.discard((msg.channel, msg.note))
        ev.append((t, msg))
    for c, n in sorted(on): ev.append((cut, mido.Message('note_off', channel=c, note=n)))
    nt = mido.MidiTrack(); last = 0
    for tt, msg in ev:
        nt.append(msg.copy(time=tt - last)); last = tt
    nt.append(mido.MetaMessage('end_of_track', time=0)); out.tracks.append(nt)
out.save(dst); print('cut at tick', cut, 'render s', round(sec(cut), 2))
