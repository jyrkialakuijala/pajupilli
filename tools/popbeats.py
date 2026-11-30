#!/usr/bin/env python3
"""Sixteen pop drum beats, sixteen bars each, one General MIDI file a beat (demo/pop_beats).

    python3 -I tools/popbeats.py [folder]

Test pieces for the pop drum set (PopDrums.md; the patterns and their eras from its section 3 and
from research/pop_drums.md M.4). Each file is drums alone on channel 10:
  bars 1-7   the beat as a verse plays it       bar 8    a fill
  bars 9-15  as a chorus plays it (a crash on its first beat)   bar 16   a fill
  bar 17     the closing stroke: bass drum and crash
They are written as a machine would play them: on the grid, one velocity for each kind of stroke.
That is on purpose: making such a part sound played is the player's work, and these are what it
is tried on. Only what a programmer of the era would also have written is there: the ghost notes
(g), a few accents (X), the swing of the two swung beats.

A bar is a string of 16 steps (sixteenths), or 12 for the shuffle (triplets):
  -  nothing   x  a stroke   X  an accented one   g  a ghost note   o  (hi-hat line) the open hi-hat
"""
import os
import struct
import sys

TPQ = 480
#        key, x, X, g
VOICES = {
    'K': (36, 110, 122, 70),   # bass drum
    'S': (38, 112, 124, 38),   # snare
    'X': (37, 96, 110, 60),    # cross-stick
    'P': (39, 100, 114, 60),   # hand clap
    'H': (42, 84, 104, 50),    # closed hi-hat ('o': open, 46)
    'F': (44, 70, 84, 50),     # the hi-hat's pedal
    'R': (51, 88, 104, 60),    # ride
    'C': (49, 110, 120, 80),   # crash
    'T': (54, 78, 100, 50),    # tambourine
    'B': (56, 90, 104, 60),    # cowbell
    'Z': (82, 70, 90, 45),     # shaker
    '1': (50, 106, 118, 60),   # high tom
    '2': (47, 106, 118, 60),   # middle tom
    '3': (43, 108, 120, 60),   # floor tom
}
OPEN_HAT = (46, 96)

G = 'x-x-x-x-x-x-x-x-'       # eighths
Q = 'xxxxxxxxxxxxxxxx'       # sixteenths
BACK = '----x-------x---'    # 2 and 4
FOUR = 'x---x---x---x---'    # all four beats


def bar(**lines):
    return lines


# name, tempo, swing (the first sixteenth's share of a pair; 0.5 straight), verse bars, fill, chorus bars, fill
BEATS = [
    ('straight_eighths', 100, 0.5,
     [bar(K='x-------x-------', S=BACK, H=G)],
     bar(K='x-------x-------', S='----x-----x-xxxx', H='x-x-x-x-x-------'),
     [bar(K='x-------x-x-----', S=BACK, H='x-x-x-x-x-x-x-o-')],
     bar(K='x-------x-------', S='----x---xx------', H='x-x-x-x---------', **{'1': '----------xx----', '2': '------------xx--', '3': '--------------xx'})),
    ('kick_on_the_and_of_two', 112, 0.5,
     [bar(K='x-----x-x-------', S=BACK, H=G)],
     bar(K='x-----x-x-------', S='----x-------xxxx', H='x-x-x-x-x-x-----'),
     [bar(K='x-----x-x-----x-', S=BACK, H='x-x-x-x-x-x-x-o-')],
     bar(K='x-----x-x-------', S='----x---x-xx----', H='x-x-x-x---------', **{'2': '------------xx--', '3': '--------------xx'})),
    ('syncopated_kick', 96, 0.5,
     [bar(K='x------xx-x-----', S=BACK, H=G), bar(K='x--x----x-x---x-', S=BACK, H=G)],
     bar(K='x------xx-------', S='----x-----xx-xxx', H='x-x-x-x-x-------'),
     [bar(K='x------xx-x-----', S='----x--g----x---', H='x-x-x-x-x-x-x-o-'), bar(K='x--x----x-x---x-', S='----x--g----x--g', H='x-x-x-x-x-x-x-o-')],
     bar(K='x------xx-------', S='----x---xxx-----', H='x-x-x-x---------', **{'1': '-----------xx---', '3': '-------------xxx'})),
    ('sixteenth_hats_ghost_notes', 88, 0.5,
     [bar(K='x-------x-x-----', S='----x--g-g--x--g', H=Q)],
     bar(K='x-------x-x-----', S='----x--g-g--xxxx', H='xxxxxxxxxxxx----'),
     [bar(K='x------xx-x-----', S='----x--g-g--x--g', H='xxxxxxxxxxxxxxo-')],
     bar(K='x-------x-------', S='----x--gxx--x---', H='xxxxxxxx--------', **{'2': '----------xx----', '3': '-------------x-x'})),
    ('disco_open_hats', 120, 0.5,
     [bar(K=FOUR, S=BACK, P=BACK, H='x-o-x-o-x-o-x-o-')],
     bar(K=FOUR, S='----x-------x-xx', P=BACK, H='x-o-x-o-x-o-x---'),
     [bar(K=FOUR, S=BACK, P=BACK, H='xxo-xxo-xxo-xxo-')],
     bar(K=FOUR, S='----x---x-x-xxxx', P='----x-----------', H='xxo-xxo---------')),
    ('disco_sixteenths_clap', 126, 0.5,
     [bar(K=FOUR, P=BACK, H=Q)],
     bar(K=FOUR, P='----x-------x-x-', H=Q),
     [bar(K=FOUR, S=BACK, P=BACK, H='x-o-x-o-x-o-x-o-', T=Q)],
     bar(K=FOUR, S='----x-------xxxx', P='----x-------x-x-', H='x-o-x-o-x-o-----', T='xxxxxxxxxxxx----')),
    ('half_time_shuffle', 88, 0.5,   # twelve steps a bar
     [bar(K='x----x-----x', S='-g--g-x---g-', H='x-xx-xx-xx-x')],
     bar(K='x----x------', S='-g--g-x--xxx', H='x-xx-xx-x---'),
     [bar(K='x----x--x--x', S='-g--g-x-g-g-', R='x-xx-xx-xx-x', F='---x-----x--')],
     bar(K='x----x------', S='-g--g-x-----', R='x-xx-xx-----', **{'1': '---------x--', '2': '----------x-', '3': '-----------x'})),
    ('snare_on_all_four', 128, 0.5,
     [bar(K='x-------x-x-----', S=FOUR, H=G, T='x-x-X-x-x-x-X-x-')],
     bar(K='x-------x-x-----', S='x---x---x---xxxx', H='x-x-x-x-x-x-----', T='x-x-X-x-x-x-X---'),
     [bar(K='x-----x-x-x-----', S=FOUR, H=G, T='XxxxXxxxXxxxXxxx')],
     bar(K='x-------x-------', S='x---x---x-x-x-xx', H='x-x-x-x---------', T='XxxxXxxxXxxx----')),
    ('eighties_machine', 118, 0.5,
     [bar(K='x-------x-x-----', S=BACK, P=BACK, H='XxxxXxxxXxxxXxxx'), bar(K='x-------x-x-----', S=BACK, P='----x-------x-x-', H='XxxxXxxxXxxxXxxx')],
     bar(K='x-------x-x-----', S='----x-------x---', P='----x-------x-x-', H='XxxxXxxxXxxx----', **{'1': '------------x---', '2': '-------------x--', '3': '--------------xx'}),
     [bar(K='x-----x-x-x-----', S=BACK, P=BACK, H='XxxxXxxxXxxxXxo-', B='--x---x---x---x-'), bar(K='x-----x-x-x-----', S=BACK, P='----x-------x-x-', H='XxxxXxxxXxxxXxo-', B='--x---x---x---x-')],
     bar(K='x-------x-------', S='----x-----------', P='----x-----------', H='XxxxXxxx--------', **{'1': '--------xx------', '2': '----------xx----', '3': '------------xxxx'})),
    ('power_ballad_half_time', 66, 0.5,
     [bar(K='x-----x---------', S='--------x-------', H=G)],
     bar(K='x-----x---------', S='--------x-----xx', H='x-x-x-x-x-x-x---'),
     [bar(K='x-------x-x-----', S=BACK, R=G)],
     bar(K='x-------x-------', S='----x-----------', R='x-x-x-x---------', **{'1': '--------xxxx----', '2': '------------xx--', '3': '--------------xx'})),
    ('new_jack_swing', 104, 0.60,
     [bar(K='x-----xx--x-----', S=BACK, P=BACK, H='x-xxx-xxx-xxx-xx')],
     bar(K='x-----xx--x-----', S='----x-------x-xx', P=BACK, H='x-xxx-xxx-xx----'),
     [bar(K='x--x--xx--x--x--', S=BACK, P=BACK, H='x-xxx-xxx-xxx-o-')],
     bar(K='x-----xx--------', S='----x---x--xx-xx', P='----x-----------', H='x-xxx-xx--------')),
    ('nineties_natural', 112, 0.5,
     [bar(K='x------xx-------', S='----x-------x--g', H=G)],
     bar(K='x------xx-------', S='----x-----x-x-xx', H='x-x-x-x-x-------'),
     [bar(K='x------xx-x-----', S='----x-------x--g', R=G, F='----x-------x---')],
     bar(K='x------xx-------', S='----x---x-x-----', R='x-x-x-x---------', **{'1': '-----------x----', '2': '------------xx--', '3': '--------------xx'})),
    ('late_nineties_tight', 94, 0.5,
     [bar(K='x-----x---xx----', S=BACK, P=BACK, H=G)],
     bar(K='x-----x---------', S='----x-------xxxx', P='----x-----------', H='x-x-x-x-x-------'),
     [bar(K='x-----x---xx----', S=BACK, P=BACK, H=Q)],
     bar(K='x-----x-x-------', S='----x-----x-xxxx', P='----x-----------', H='xxxxxxxx--------')),
    ('dance_pop_four_on_the_floor', 128, 0.5,
     [bar(K=FOUR, P=BACK, H='--o---o---o---o-', F=FOUR)],
     bar(K=FOUR, P=BACK, S='x---x---x-x-xxxx', H='--o---o---o-----', F=FOUR),
     [bar(K=FOUR, S=BACK, P=BACK, H='xxo-xxo-xxo-xxo-')],
     bar(K='x---x-----------', S='x-x-x-x-xxxxxxxx', P='----x-----------', H='xxo-xxo---------')),
    ('three_three_two', 100, 0.5,
     [bar(K='x-----x-----x---', X=BACK, Z='XxxxXxxxXxxxXxxx')],
     bar(K='x-----x-----x---', X='----x-------x-xx', Z='XxxxXxxxXxxxXxxx'),
     [bar(K=FOUR, S='---x--x----x--x-', Z='XxxxXxxxXxxxXxxx')],
     bar(K=FOUR, S='---x--x----xx-xx', Z='XxxxXxxxXxxx----')),
    ('disco_revival', 120, 0.5,
     [bar(K=FOUR, S=BACK, H=G)],
     bar(K=FOUR, S='----x-------x-xx', H='x-x-x-x-x-x-x---'),
     [bar(K=FOUR, S=BACK, P=BACK, H='xxo-xxo-xxo-xxo-', T='x-x-X-x-x-x-X-x-')],
     bar(K=FOUR, S='----x-------xx-x', P='----x-----------', H='xxo-xxo-xxo-----', T='x-x-X-x-x-x-----', **{'3': '--------------x-'})),
]


def vlq(n):
    out = [n & 127]
    while n > 127:
        n >>= 7
        out.append(128 | (n & 127))
    return bytes(reversed(out))


def events_of(b, start, swing):
    ev = []  # (tick, key, velocity, length)
    for voice, line in b.items():
        key, vx, vX, vg = VOICES[voice]
        n = len(line)
        assert n in (12, 16), (voice, line)
        for i, c in enumerate(line):
            if c == '-':
                continue
            if n == 16:
                t = (i // 2) * (TPQ // 2) + (round(TPQ // 2 * swing) if i % 2 else 0)
            else:
                t = i * TPQ // 3
            if c == 'o':
                assert voice == 'H'
                ev.append((start + t, OPEN_HAT[0], OPEN_HAT[1], TPQ // 4))
            else:
                ev.append((start + t, key, {'x': vx, 'X': vX, 'g': vg}[c], TPQ // 8))
    return ev


def song(name, bpm, swing, verse, fill_a, chorus, fill_b):
    bar_ticks = 4 * TPQ
    ev = []
    for i in range(16):
        if i < 7:
            b = dict(verse[i % len(verse)])
        elif i == 7:
            b = dict(fill_a)
        elif i < 15:
            b = dict(chorus[(i - 8) % len(chorus)])
        else:
            b = dict(fill_b)
        if i in (0, 8):  # a crash opens the verse and the chorus, in place of the first hi-hat or ride stroke
            for v in ('H', 'R'):
                if v in b:
                    b[v] = '-' + b[v][1:]
            b['C'] = 'x' + '-' * (len(next(iter(b.values()))) - 1)
        ev += events_of(b, i * bar_ticks, swing)
    ev += [(16 * bar_ticks, 36, 118, TPQ // 8), (16 * bar_ticks, 49, 118, TPQ)]  # the closing stroke
    msgs = []
    for t, key, vel, length in ev:
        msgs.append((t, 1, bytes([0x99, key, vel])))
        msgs.append((t + length, 0, bytes([0x89, key, 0])))
    msgs.sort(key=lambda m: (m[0], m[1]))
    title = name.replace('_', ' ').encode()
    trk = b'\x00\xff\x03' + vlq(len(title)) + title
    trk += b'\x00\xff\x51\x03' + struct.pack('>I', round(60e6 / bpm))[1:]
    trk += b'\x00\xff\x58\x04\x04\x02\x18\x08'
    trk += b'\x00\xc9\x00'  # the Standard kit
    last = 0
    for t, _, data in msgs:
        trk += vlq(t - last) + data
        last = t
    trk += vlq(18 * bar_ticks - last) + b'\xff\x2f\x00'  # (a bar for the last crash to ring)
    return b'MThd' + struct.pack('>IHHH', 6, 0, 1, TPQ) + b'MTrk' + struct.pack('>I', len(trk)) + trk


def main():
    root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
    out = sys.argv[1] if len(sys.argv) > 1 else os.path.join(root, 'demo', 'pop_beats')
    os.makedirs(out, exist_ok=True)
    assert len(BEATS) == 16
    for i, beat in enumerate(BEATS):
        path = os.path.join(out, '%02d_%s.mid' % (i + 1, beat[0]))
        with open(path, 'wb') as f:
            f.write(song(*beat))
        print(path, '%d bpm, %.0f s' % (beat[1], 17 * 4 * 60 / beat[1]))


if __name__ == '__main__':
    main()
