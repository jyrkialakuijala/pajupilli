"""The designed instruments (tools/design.py turns these into src/designs.cc).

Each: a bore profile (mm from the top: the reed tip, or the top of the air
column at a window), tone holes (top to bottom), the fingerings that place the
holes ("core": note -> pattern, resonance, weight; fitted by least squares),
a generator of candidate fingerings for the other notes (cross fingerings,
half-holes, vents: the best in tune is kept), and the excitation.

Hole dimensions, bores and reeds are typical of the real instruments (sources
in the docstrings); the hole positions and the bore's length are fitted. The
keywork is simplified where a real instrument shares holes between notes in
ways the fingering charts cannot show without the full mechanism: a keyed
instrument here has a hole for each semitone of its lowest register (as the
saxophone nearly has), and the upper registers add a vent.
"""
import math

FINGER, NCLOSED, PERF = 1, 2, 4


def hole(name, x, d, t, padH=None, cup=None, flags=0, **kw):
    if flags & FINGER:
        padH = padH or 8.0   # a finger lifts ~8 mm
        cup = cup or 15.0    # a fingertip
    else:
        padH = padH or max(1.5, 0.3 * d)
        cup = cup or d + 5
    h = dict(name=name, x=x, d=d, t=t, padH=padH, cup=cup, flags=flags)
    h.update(kw)
    return h


def lin(pts, x):
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        if x <= x1:
            return y0 + (y1 - y0) * (x - x0) / (x1 - x0)
    return pts[-1][1]


def first_open(holes, k, vents=(), shut=()):
    """Pattern with every hole above hole k closed, k and below open (normally
    closed keys below stay closed), the vents open."""
    p = []
    for i, h in enumerate(holes):
        if h['name'] in vents:
            p.append('o')
        elif h['name'] in shut:
            p.append('x')
        elif i < k:
            p.append('x')
        elif i > k and h['flags'] & NCLOSED:
            p.append('x')
        else:
            p.append('o')
    return ''.join(p)


def all_closed(holes, vents=()):
    return ''.join('o' if h['name'] in vents else 'x' for h in holes)


NAMES = ['C', 'C#', 'D', 'D#', 'E', 'F', 'F#', 'G', 'G#', 'A', 'A#', 'B']


def midi(n):
    """'F#3' -> 54."""
    name, octave = n[:-1], int(n[-1])
    return 12 * (octave + 1) + NAMES.index(name)


def nm(m):
    return NAMES[m % 12] + str(m // 12 - 1)


# ---------------------------------------------------------------------------
# Clarinet in Bb (Boehm), written E3..G6. A cylindrical bore closed at the reed:
# odd harmonics, the second register a twelfth up (register key).
# Bore 14.6 mm, mouthpiece ~ its volume, bell flaring to 60 mm (Nederveen 1969;
# Dalmont, Gazengel, Kergomard & Ollivier 1995: the clarinet's reed and mouthpiece).

def clarinet():
    names = ['reg', 'A#4', 'A4', 'G#4', 'G4', 'F#4', 'F4', 'E4', 'D#4', 'D4', 'C#4', 'C4',
             'B3', 'A#3', 'A3', 'G#3', 'G3', 'F#3', 'F3']
    fingers = {'G4', 'F4', 'E4', 'D4', 'C4', 'A#3', 'A3'}
    keys_nc = {'reg', 'A#4', 'A4', 'G#4', 'F#4', 'D#4', 'C#4', 'B3', 'G#3'}
    holes = []
    for i, n in enumerate(names):
        if n == 'reg':
            holes.append(hole('register', 140, 3.0, 13.0, padH=1.2, cup=6, flags=NCLOSED, lo=100, hi=200))
            continue
        m = midi(n)
        u = (70 - m) / (70 - 53)  # 0 at the throat .. 1 at F3
        d = 5.0 + 7.5 * u if n not in fingers else 6.5 + 4 * u
        t = 7.0 - 3 * u
        flags = (FINGER if n in fingers else 0) | (NCLOSED if n in keys_nc else 0)
        # start: a quarter-wave from the reed, lengthened by the bell's correction
        x0 = 349.5e3 / (4 * 440 * 2 ** ((m - 2 - 69) / 12)) - 25
        holes.append(hole(n, x0, d, t, flags=flags))

    def bore(end, mp=1.0):
        return [(0, 9.0 * mp), (12, 12.5 * mp), (30, 14.0 * mp), (60, 14.6), (end - 75, 14.8), (end - 50, 17.5),
                (end - 30, 23.0), (end - 12, 36.0), (end, 60.0)]
    core = {}
    for k, h in enumerate(holes):
        if k == 0:
            continue
        core[midi(h['name'])] = (first_open(holes, k), 1, 1.0)
    core[midi('E3')] = (all_closed(holes), 1, 1.0)
    for m in range(midi('E3'), midi('F4') + 1):  # clarion: the chalumeau + register key, a twelfth up
        pat, _, _ = core[m]
        core[m + 19] = (pat[:0] + 'o' + pat[1:], 2, 0.7)

    def cand(m, notes):
        # Altissimo: the third resonance of a chalumeau fingering, the register
        # key open, maybe a finger hole half open as a second vent.
        out = []
        for b in range(midi('E3'), midi('A#4') + 1):
            base = core[b][0]
            for vent in (None, 4, 6, 7):
                p = list('o' + base[1:])
                cost = 0
                if vent is not None:
                    if p[vent] == 'o':
                        continue
                    p[vent] = 'h'
                    cost = 3
                out.append((''.join(p), 3, cost))
        return out
    return dict(
        name='clarinet', title='Clarinet in Bb (Boehm), written E3..C6', family='clarinet',
        kind='reed', transpose=-2, lo=midi('E3'), hi=midi('C6'), fs=48000, gain=0.5, offset=25,
        end=665, bore_fn=bore, holes=holes, core=core, candidates=cand, gap=9, extra=[('mp', 1.0, 0.7, 1.3)],
        doc="""A cylindrical bore closed at the reed: odd harmonics; the register key
        opens the second register a twelfth up; the altissimo is the third resonance.""",
        reed=dict(width=12e-3, h0=0.42e-3, k=8e6, fr=3000, qr=0.35, sr=1.2e-4, press=1600, pressHi=2100, vib=-1),
    )



def chromatic(holes, lo_note, vents_for=lambda m: (), n_for=lambda m: 1):
    """A keyed instrument's first register: hole k sounds its note when it is
    the first open hole; the lowest note has every hole closed."""
    core = {midi(lo_note): (all_closed(holes), 1, 1.0)}
    for k, h in enumerate(holes):
        try:
            m = midi(h['name'])
        except (ValueError, IndexError):
            continue
        core[m] = (first_open(holes, k), 1, 1.0)
    return core


def with_vent(holes, pat, vent):
    i = [h['name'] for h in holes].index(vent)
    return pat[:i] + 'o' + pat[i + 1:]


# ---------------------------------------------------------------------------
# Saxophones: a cone (half-angle ~1.6 deg) from the neck to the bell, the
# mouthpiece standing in for the missing apex (its volume ~ the cone's);
# one tone hole per semitone from low Bb to C#5, two octave vents (body, neck)
# switched by the octave key, palm keys D6..F#6. Large holes (0.6 of the bore)
# with pads (Nederveen 1969; Benade 1976; Chen, Smith & Wolfe 2009 on the
# saxophone's resonances). The family is the alto scaled: soprano x2/3, tenor
# x4/3, baritone x2 (the real ones are nearly geometrically similar).

def sax(name, s, transpose, fs, reed, gain, title, top=None):
    top = top or midi('D#6')  # (the palm keys above: their first mode wins, see PLAN)
    slope = 0.0555
    neck_x, neck_d = 62 * s, 12.0 * s
    apex = neck_x - neck_d / slope  # where the cone would end (mm, negative)

    def bore(end, mp=1.0):
        dend = neck_d + slope * (end - 40 * s - neck_x)
        return [(0, 15 * s * mp), (25 * s, 17 * s * mp), (50 * s, 14 * s * mp), (neck_x, neck_d),
                (end - 40 * s, dend), (end, dend * 1.3)]
    names = ['neck', 'F#6', 'F6', 'E6', 'D#6', 'D6', 'body', 'C#5', 'C5', 'B4', 'A#4', 'A4', 'G#4',
             'G4', 'F#4', 'F4', 'E4', 'D#4', 'D4', 'C#4', 'C4', 'B3']
    nc = {'neck', 'body', 'F#6', 'F6', 'E6', 'D#6', 'D6', 'A#4', 'G#4', 'D#4', 'C#4', 'C5', 'F#4'}

    def xs(m):  # first guess: where an open end would sound m (sounding)
        f = 440 * 2 ** ((m + transpose - 69) / 12)
        return 349.5e3 / (2 * f) + apex - 35 * s
    holes = []
    for n in names:
        if n in ('neck', 'body'):
            x0 = 0.42 * xs(midi('D4')) if n == 'neck' else 0.5 * xs(midi('C#5'))
            # Each vent near the pressure node of the second mode it serves (half
            # the sounding length from the cone's apex): the neck's for A5..C#6,
            # the body's for D5..G#5.
            lo, hi = ((110 * s, 190 * s) if n == 'neck' else (200 * s, 330 * s))
            holes.append(hole(n, 0.5 * (lo + hi), (2.6 if n == 'neck' else 3.2) * s, 5 * s, padH=1.5 * s, cup=8 * s,
                              flags=NCLOSED, lo=lo, hi=hi))
            continue
        m = midi(n)
        palm = m >= midi('D6')
        x0 = xs(m - 12) if palm else xs(m)
        bd = neck_d + slope * (x0 - neck_x)
        d = (0.45 if palm else 0.62) * bd
        kw = dict(lo=200 * s, hi=xs(midi('C#5'))) if palm else {}
        holes.append(hole(n, x0, max(d, 6 * s), 4 * s, flags=NCLOSED if n in nc else 0, **kw))
    core = chromatic(holes, 'A#3')
    for m in range(midi('D5'), midi('C#6') + 1):
        pat = core[m - 12][0]
        core[m] = (with_vent(holes, pat, 'body' if m <= midi('G#5') else 'neck'), 2, 0.8)
    for n in ('D6', 'D#6', 'E6', 'F6', 'F#6'):  # palm keys: their own hole, the neck vent, mode 2
        k = names.index(n)
        core[midi(n)] = (first_open(holes, k, vents=('neck',)), 2, 0.6)
    return dict(name=name, title=title, family='sax', kind='reed', transpose=transpose, lo=midi('A#3'),
                hi=top, fs=fs, gain=gain, offset=15, end=xs(midi('A#3')) + 40 * s, bore_fn=bore,
                holes=holes, core=core, gap=10 * s, scale=s, extra=[('mp', 1.0, 0.6, 1.6)],
                doc="""A conical bore: all harmonics, the octave key opens a vent (body or neck)
                for the second register; palm keys open their own holes for D6..F#6.""",
                reed=reed)


# ---------------------------------------------------------------------------
# Oboe (conservatoire system, simplified): a narrow cone from the staple
# (4.6 mm) to ~15.5 mm, the bell; the double reed's own cavity (2-3 mm) and
# staple stand for the missing apex. Small holes in a thick wall; two octave
# vents. Bore after Nederveen 1969 / Almeida et al. 2007 (the oboe reed).

def oboe(name='oboe', s=1.0, transpose=0, fs=48000, gain=0.35, title='Oboe, Bb3..C#6', reed=None, family='oboe'):
    v2 = True  # (the first fit's geometry, v2 False: kept for reference)
    names = ['oct2', 'oct1', 'C#5', 'C5', 'B4', 'A#4', 'A4', 'G#4', 'G4', 'F#4', 'F4', 'E4', 'D#4', 'D4',
             'C#4', 'C4', 'B3']
    fingers = {'C5', 'B4', 'A4', 'G4', 'F#4', 'E4'}
    nc = {'oct2', 'oct1', 'C#5', 'A#4', 'G#4', 'F4', 'D#4', 'C#4'}

    def bore_v1(end, top=1.0):  # (the English horn's, scaled from the first oboe fit)
        return [(0, 1.8 * top * s), (10 * s, 2.2 * top * s), (25 * s, 2.8 * top * s), (72 * s, 4.6 * s),
                (end - 60 * s, 15.5 * s), (end - 40 * s, 16.5 * s), (end - 20 * s, 22.0 * s), (end, 36.0 * s)]

    # The staple and the reed's cavity: a narrow cone from the reed (1.8 x top
    # mm) meeting the body's cone at `staple` mm (fitted: with the reed's
    # compliance it stands in for the missing apex, and sets how harmonic the
    # resonances are). The bell: a gradual flare.
    def bore(end, top=1.0, staple=72.0):
        sl = (15.5 - 4.6) / (end / s - 60 - 72)  # the body's cone: 4.6 mm at 72 mm, 15.5 mm 80 mm above the end
        dj = 4.6 + sl * (staple - 72)
        d0 = 1.8 * top
        return ([(0, d0 * s), (0.35 * staple * s, (d0 + 0.35 * (dj - d0)) * s), (staple * s, dj * s)] +
                ([(72 * s, 4.6 * s)] if staple < 71 else []) +
                [(end - 80 * s, 15.8 * s), (end - 50 * s, 17.0 * s), (end - 25 * s, 22.0 * s), (end, 32.0 * s)])
    apex = -147 * s

    def xs(m):  # where an open end would sound m (written)
        return 349.5e3 / (2 * 440 * 2 ** ((m + transpose - 69) / 12)) + apex - 30 * s
    holes = []
    for n in names:
        if n.startswith('oct'):
            # (The oboe's: near the second mode's pressure node, where they
            # detune the first mode most: the second register then speaks.)
            lo, hi = ((25 * s, 60 * s) if n == 'oct2' else (85 * s, 130 * s)) if v2 else \
                ((100 * s, 170 * s) if n == 'oct2' else (160 * s, 240 * s))
            holes.append(hole(n, 0.5 * (lo + hi), 1.1 * s, 12 * s, padH=1.0 * s, cup=5 * s, flags=NCLOSED,
                              lo=lo, hi=hi))
            continue
        m = midi(n)
        u = (73 - m) / 14
        d = (3.2 + 5.0 * u) * s
        holes.append(hole(n, xs(m), d, (8.5 - 3.5 * u) * s,
                          flags=(FINGER if n in fingers else 0) | (NCLOSED if n in nc else 0),
                          **({} if s == 1 else dict(padH=(8.0 if n in fingers else 2.5) * s, cup=(15.0 if n in fingers else 9.0) * s))))
    core = chromatic(holes, 'A#3')
    # (The oboe's second register weighs less in the fit: the lips tune it;
    # a first-register fingering pulled flat to serve its octave (D4, 22 c)
    # spoke an octave up.)
    for m in range(midi('D5'), midi('C#6') + 1):
        core[m] = (with_vent(holes, core[m - 12][0], 'oct1' if m <= midi('G#5') else 'oct2'), 2, 0.5 if v2 else 0.8)
    # (The oboe's C#6: the C#5 fingering with the upper vent kept its first resonance (636 Hz) as
    # strong as the second, and the reed fell to it, D#5 20 c flat, from every key and velocity.
    # Both vents open and the C5 hole closed: the second resonance on the note (+0 c passive), and
    # the note speaks from every key, velocity and repetition tried.)
    if name == 'oboe':
        p = with_vent(holes, with_vent(holes, core[midi('C#5')][0], 'oct1'), 'oct2')
        i = [h['name'] for h in holes].index('C5')
        core[midi('C#6')] = (p[:i] + 'x' + p[i + 1:], 2, 0.5 if v2 else 0.8)

    def cand(m, notes):
        out = []
        for b in range(midi('A#3'), midi('C#5') + 1):
            for n in (3, 4):
                if abs(b + 12 * math.log2(n) - m) > 1.5:
                    continue
                for vs in ((), ('oct1',), ('oct2',), ('oct1', 'oct2')):
                    p = core[b][0]
                    for v in vs:
                        p = with_vent(holes, p, v)
                    out.append((p, n, len(vs)))
        return out
    return dict(name=name, title=title, family=family, kind='dreed', transpose=transpose, lo=midi('A#3'),
                hi=midi('C#6'), fs=fs, gain=gain, offset=-5 if v2 else 20, end=650 * s, bore_fn=bore if v2 else bore_v1, holes=holes,
                core=core, candidates=cand, gap=7 * s, scale=s,
                extra=[('top', 2.4, 0.6, 4.0), ('staple', 72.0, 30.0, 110.0)] if v2 else [('top', 2.4, 1.2, 4.0)],
                doc="""A narrow cone and a double reed; octave vents for the second register,
                the third register by search among vented fingerings.""",
                reed=reed or dict(width=7e-3, h0=0.25e-3, k=4.8e7, fr=3000, qr=0.9, sr=9e-5, psi=0, sd=4.5e-6,
                                  press=5000, pressHi=7000, vib=0, meetAt=0.75, roll=0.5, earStart=0.15))


# English horn (cor anglais) in F, written Bb3..C#6, sounding a fifth lower:
# the oboe's geometry x 1.5, fitted on its own (the real one is close to it,
# with a bulb bell, not modelled: a plain flare). Its reed is the oboe's
# scaled with the bore: the resonance / 1.5, the same damping and blades
# meeting, and the compliance sr / k x 1.5^3 (it is part of the cone's apex
# volume: with less, 4.2e-12 against 6.3e-12 m^3/Pa, the registers could not
# be brought in line: the fit's rms 23 c, the second register 20..105 c
# sharp of the first, notes falling into the wrong register; with it 4 c).
# The slit: wider and softer than the oboe's, the closing pressure 9.6 kPa
# (the oboe's 12), blown a little gentler. The player sets the column ringing
# at the start (prime) and listens 0.15 s into a note before tuning it
# (earStart: chasing the attack's flat start sent D#4 and F5 to another
# register).

def english_horn():
    return oboe('english-horn', 1.5, -7, 48000, 0.4, 'English horn in F, written Bb3..C#6', family='oboe',
                reed=dict(width=8e-3, h0=0.4e-3, k=2.4e7, fr=2000, qr=0.9, sr=1.5e-4, psi=0, sd=1.0e-5, press=4000,
                          pressHi=5500, vib=0, meetAt=0.75, roll=0.5, prime=1e-4, earStart=0.15))


# ---------------------------------------------------------------------------
# Bassoon (Heckel, simplified): a 2.5 m cone folded in two, from the bocal
# (4 -> 8.5 mm) to ~40 mm at the bell; small holes drilled obliquely through
# the thick wing and boot joints (long chimneys); flick-key vents for the
# second register. After Nederveen 1969 and Lehman / Fransson on the bassoon.

def bassoon():
    names = ['vent2', 'vent1', 'F3', 'E3', 'D#3', 'D3', 'C#3', 'C3', 'B2', 'A#2', 'A2', 'G#2', 'G2', 'F#2',
             'F2', 'E2', 'D#2', 'D2', 'C#2', 'C2', 'B1']
    fingers = {'F3', 'E3', 'D3', 'C3', 'B2', 'A2'}
    nc = {'vent2', 'vent1', 'D#3', 'C#3', 'A#2', 'G#2', 'F#2', 'D#2', 'C#2'}
    slope = 0.0143

    def bd(x):
        return 8.5 + slope * (x - 355) if x > 355 else 4.0 + 4.5 * (x - 55) / 300

    def bore(end, top=1.0):
        return [(0, 3.0 * top), (55, 4.0 * top), (355, 8.5), (end - 100, bd(end - 100)), (end, bd(end - 100) * 1.08)]
    apex = -212

    def xs(m):
        return 349.5e3 / (2 * 440 * 2 ** ((m - 69) / 12)) + apex - 40
    holes = []
    for n in names:
        if n.startswith('vent'):
            lo, hi = (250, 500) if n == 'vent2' else (500, 800)
            holes.append(hole(n, 0.5 * (lo + hi), 2.0, 10, padH=1.2, cup=7, flags=NCLOSED, lo=lo, hi=hi))
            continue
        m = midi(n)
        x0 = xs(m)
        t = 25 if x0 < 900 else 14 if x0 < 1500 else 6
        holes.append(hole(n, x0, min(16, max(4.5, 0.5 * bd(x0))), t,
                          flags=(FINGER if n in fingers else 0) | (NCLOSED if n in nc else 0)))
    core = chromatic(holes, 'A#1')
    for m in range(midi('F#3'), midi('F4') + 1):
        core[m] = (with_vent(holes, core[m - 12][0], 'vent1' if m <= midi('A#3') else 'vent2'), 2, 0.8)
    # (E4 and F4, 2026-12-04: their octave fingerings hold on firmer lips and harder breath, the
    # calibration's last resort, src/calibrate.cc; F#4 up still break in a piece)
    return dict(name='bassoon', title='Bassoon, Bb1..F4', family='bassoon', kind='dreed', transpose=0,
                lo=midi('A#1'), hi=midi('F4'), fs=24000, gain=0.6, offset=20, end=xs(midi('A#1')) + 60, bore_fn=bore,
                holes=holes, core=core, gap=10, extra=[('top', 2.0, 0.8, 4.0)],
                doc="""A long narrow cone and a double reed; small holes with long oblique
                chimneys; flick-key vents for the second register.""",
                reed=dict(width=13e-3, h0=0.6e-3, k=1e7, fr=1100, qr=0.35, sr=6e-5, psi=0, sd=1.3e-5,
                          press=2500, pressHi=3800, vib=0))


def finger_cands(holes, core, m, notes, thumb=None, max_cross=2, half=True, ns=(1, 2, 3)):
    """Fingerings a player tries: a closed prefix, then open holes, with up to
    max_cross holes closed below the first open one (cross fingerings) and
    the first open hole perhaps half-holed; `thumb` (index) may be x / o / h."""
    nh = len(holes)
    out = []
    fingers = [i for i in range(nh) if i != thumb]
    for k in range(len(fingers) + 1):
        below = fingers[k:]
        for nx in range(0, max_cross + 1):
            for cross in itertools_combinations(below[1:], nx):
                for hf in ((False, True) if half and k < len(fingers) else (False,)):
                    p = ['x'] * nh
                    for i in below:
                        p[i] = 'x' if i in cross else 'o'
                    if hf:
                        p[below[0]] = 'h'
                    for tc in (('x', 'o', 'h') if thumb is not None else (None,)):
                        if tc:
                            p[thumb] = tc
                        pat = ''.join(p)
                        for n in ns:
                            cost = 2 * nx + (2 if hf else 0) + (1 if tc == 'h' else 0) + 3 * (n - 1)
                            out.append((pat, n, cost))
    return out


def itertools_combinations(seq, n):
    import itertools
    return itertools.combinations(seq, n)


# ---------------------------------------------------------------------------
# Duduk in A: a cylindrical bore of apricot wood (~11 -> 12.5 mm) and a large
# flat double reed (the ghamish, ~ 20 mm wide, soft): closed at the reed, it
# sounds an octave lower than its length suggests; eight finger holes and a
# thumb hole; semitones by half-holing, cross fingerings and the lips (the
# duduk's pitch bends a long way with the lips).

def duduk():
    names = ['thumb', '1', '2', '3', '4', '5', '6', '7', '8']
    holes = [hole(n, 0, 6.0 if n == 'thumb' else 6.8, 5.5, flags=FINGER) for n in names]
    seq = ['C#5', 'B4', 'A4', 'G#4', 'F#4', 'E4', 'D4', 'C#4', 'B3']  # opened from the bottom
    for i, n in enumerate(seq):
        f = 440 * 2 ** ((midi(n) - 69) / 12)
        holes[i]['x'] = 349.5e3 / (4 * f) - 20
    core = {midi('A3'): ('x' * 9, 1, 1.0)}
    for i, n in enumerate(seq):  # hole i is the first open (the thumb last)
        core[midi(n)] = ('x' * i + 'o' * (9 - i), 1, 1.0)

    def bore(end):
        return [(0, 4.5), (30, 6.5), (90, 11.0), (end, 12.5)]

    def cand(m, notes):
        return finger_cands(holes, core, m, notes, thumb=None, ns=(1,))
    return dict(name='duduk', title='Duduk in A, A3..C#5', family='duduk', kind='dreed', transpose=0,
                lo=midi('A3'), hi=midi('C#5'), fs=48000, gain=0.3, offset=35, end=380, bore_fn=bore, holes=holes,
                core=core, candidates=cand, gap=12,
                doc="""A cylindrical bore and a large soft double reed; diatonic finger holes,
                the semitones by half-holing and cross fingerings (and the lips).""",
                reed=dict(width=18e-3, h0=0.5e-3, k=5e6, fr=900, qr=0.5, sr=8e-5, psi=0, sd=2e-5,
                          press=1100, pressHi=1500, vib=0.6))


# ---------------------------------------------------------------------------
# Treble shawm in D (Renaissance): a wide cone and a flared bell, a large
# double reed played with the lips against the pirouette (not on the reed:
# little damping), seven finger holes. Loud. Second register by overblowing.

def shawm():
    names = ['1', '2', '3', '4', '5', '6', '7']
    # (the holes' diameters fitted too, 4 to 8.5 mm: 5.4 mm for the top hole, 8.4-8.5 for the rest)
    holes = [hole(n, 0, 7.0, 6.0, flags=FINGER, dlo=4.0, dhi=8.5) for n in names]
    seq = ['C#5', 'B4', 'A4', 'G4', 'F#4', 'E4']
    apex = -57

    def xs(m):
        return 349.5e3 / (2 * 440 * 2 ** ((m - 69) / 12)) + apex - 40
    holes[0]['x'] = xs(midi('D5'))
    for i, n in enumerate(seq):
        holes[i + 1]['x'] = xs(midi(n))
    core = {midi('D4'): ('x' * 7, 1, 1.0)}
    for i, n in enumerate(['D5'] + seq):
        core[midi(n)] = ('x' * i + 'o' * (7 - i), 1, 1.0)

    # (A cone running to the reed with a small reed, which fixes the octave on
    # paper, played 100-270 c flat and unsteady: the second register is open.)
    # (2026-12-03: the cone runs straight to the reed, ~5.6 mm there, where a 3 -> 5 mm neck
    # stood: the reed's compliance (sr / k, as 0.7 cm^3 of air) at the top of that narrow neck
    # pulled the second and third resonances of the long fingerings 170-500 c flat of the
    # octave and twelfth, and D4..F#4 fell between them (E4 silent, D#4 -121 c, D5 an octave
    # down). The wider top is the missing apex's volume the reed stands for; the second and
    # third resonances weigh in the fit (harmonic_fit), the holes' diameters too, D4 thrice.
    # Fingerings chosen by playing them (-cal): E4 with hole 6 shaded two tenths open ('2',
    # src/tube.cc: on the plain fingering the reed went to the octave), F4 with it half open,
    # Bb4 the renaissance cross fingering 1 2 _ 4.)
    # (2026-12-03, the owner: "let's go with smooth bore": one curve, not a cone and two bell
    # segments. The cone (its top the fitted 'top', 28 mm at 80 mm from the end) plus an
    # exponential flare reaching the 80 mm rim, 22 mm its length scale, sampled at 100 points
    # (5 mm, finer than the waveguide's cells). Fitted on it: 13/13 held within 9 c. Its
    # second resonance on D4 stands sharper of the octave than the segmented bell's
    # (612 / 301 Hz against 608 / 301) and pulls the played D4 up: D4 aims 17 c flat
    # (offsets). The fit's own flare length runs to its shortest bound (an abrupt bell:
    # 12 mm silenced C5, 18 mm too); C5 then takes the cross fingering 1 _ 3 4.)
    def bore(end, top=1.0, flare=22.0, n=100):
        d0 = 5.0 * top
        s = (28.0 - d0) / (end - 80.0)
        a = 80.0 - (d0 + s * end)
        e0 = math.exp(-end / flare)
        return [(x, d0 + s * x + a * (math.exp((x - end) / flare) - e0) / (1 - e0))
                for x in (end * i / (n - 1) for i in range(n))]

    core[midi('D4')] = (core[midi('D4')][0], 1, 3.0)
    fixed = {midi('E4'): ('xxxxx2o', 1), midi('F4'): ('xxxxx5o', 1), midi('A#4'): ('xxoxooo', 1)}

    def cand(m, notes):
        return finger_cands(holes, core, m, notes, ns=(1,))
    return dict(name='shawm', title='Treble shawm in D, D4..D5', family='shawm', kind='dreed', transpose=0,
                lo=midi('D4'), hi=midi('D5'), fs=48000, gain=0.2, offset=40, end=xs(midi('D4')) + 80, bore_fn=bore,
                holes=holes, core=core, candidates=cand, gap=12, extra=[('top', 1.0, 0.7, 1.5)],
                fit='xd', harmonic_fit=0.3, fixed=fixed, offsets={midi('D4'): -17},
                doc="""A wide cone, a flared bell and a large double reed behind a pirouette
                (the lips barely damp it); seven finger holes.""",
                reed=dict(width=12e-3, h0=0.6e-3, k=1e7, fr=2500, qr=0.12, sr=5e-5, psi=0, sd=1.6e-5,
                          press=2800, pressHi=3800, vib=0))


# ---------------------------------------------------------------------------
# Shehnai (GM's "shanai"): a narrow conical wooden body with a flared metal
# bell and a small double reed held between the lips (not behind a pirouette:
# the lips damp it and bend the pitch: meend). Seven finger holes, opened from
# the bottom for a major scale (Bilawal) from Sa; the komal notes by
# half-holing; the second register by overblowing with firmer lips. Designed
# 45 c flat (the reed pulls it up; at 15-30 c the low notes played 50-90 c flat).

def shehnai():
    names = ['1', '2', '3', '4', '5', '6', '7']
    holes = [hole(n, 0, 6.0, 5.0, flags=FINGER) for n in names]
    seq = ['B4', 'A4', 'G4', 'F4', 'E4', 'D4']  # hole k+1 open (all below open)
    apex = -40

    def xs(m):
        return 349.5e3 / (2 * 440 * 2 ** ((m - 69) / 12)) + apex - 30
    holes[0]['x'] = xs(midi('C5'))
    for i, n in enumerate(seq):
        holes[i + 1]['x'] = xs(midi(n))
    core = {midi('C4'): ('x' * 7, 1, 1.0)}
    for i, n in enumerate(['C5'] + seq):
        core[midi(n)] = ('x' * i + 'o' * (7 - i), 1, 1.0)
    for n in ('D', 'E', 'F', 'G'):  # the second register: the first's fingerings, overblown
        core[midi(n + '5')] = (core[midi(n + '4')][0], 2, 0.7)

    def bore(end, top=1.0):
        return [(0, 2.8 * top), (25, 4.2 * top), (50, 5.5), (end - 70, 20.0), (end - 35, 30.0), (end, 70.0)]

    def cand(m, notes):
        return finger_cands(holes, core, m, notes, ns=(1,) if m <= midi('C5') else (2,))
    # (2026-12-03: the reed's end a plain cone (2.8 -> 4.2 -> 5.5 mm), no longer a fitted chamber:
    # fitted x1.54, its 6.5 mm bulge under the reed put a resonance at ~1.17 kHz into every
    # fingering, and F4 and G5 fell to a period-doubled state or the lower register. The
    # second and third resonances weigh a little in the fit (harmonic_fit). Fingerings chosen
    # by playing them (-cal and held from the key), as a player finds them, the holes shaded by
    # tenths ('3': three tenths open, src/tube.cc): D#4 holes 5 and 6 two and four tenths
    # (half-holed it held its octave, the fundamental 20-45 dB down), F4 hole 5 seven tenths
    # (open, a period-doubled state), F#4 and F#5 hole 4 three tenths, D#5 hole 6 three
    # tenths (half-holed, D#4 or period doubling); C#5 with the top hole shaded two tenths
    # open as a vent, as an oboist's half-hole (overblown plainly it fell to C#4).)
    fixed = {midi('D#4'): ('xxxx24o', 1), midi('F4'): ('xxxx7oo', 1), midi('F#4'): ('xxx3ooo', 1),
             midi('C#5'): ('2xxxxxh', 2), midi('D#5'): ('xxxxx3o', 2), midi('F#5'): ('xxx3ooo', 2)}
    return dict(name='shehnai', title='Shehnai in C, C4..G5', family='shehnai', kind='dreed', transpose=0,
                lo=midi('C4'), hi=midi('G5'), fs=48000, gain=0.25, offset=45, end=xs(midi('C4')) + 60,
                bore_fn=bore, holes=holes, core=core, candidates=cand, gap=12, harmonic_fit=0.15, fixed=fixed,
                doc="""A narrow cone with a flared metal bell, a small double reed between the
                lips; seven finger holes, half-holing for the komal notes.""",
                reed=dict(width=8e-3, h0=0.4e-3, k=2e7, fr=2600, qr=0.3, sr=4e-5, psi=0, sd=8e-6,
                          press=3000, pressHi=4500, vib=0.3))


# ---------------------------------------------------------------------------
# Bagpipe (GM's "bag pipe"): a Great Highland chanter, its A at 440 Hz (the
# pipes play near Bb today). A cone (4.5 -> 14 mm) with a small flared sole,
# a thumb hole and seven finger holes; the double reed sits in the bag: no
# lips, the bag's steady pressure (~7 kPa). Nine notes, low G to high A
# (mixolydian), opened from the bottom; the semitones between by cross
# fingering and half-holing. The player (src/reedplayer.cc) never tongues:
# a repeated note is split by a grace note; the drones are not modelled.

def bagpipe():
    names = ['thumb', 'L1', 'L2', 'L3', 'R1', 'R2', 'R3', 'R4']
    ds = [5.0, 5.5, 6.0, 6.0, 6.5, 6.5, 6.0, 5.5]
    holes = [hole(n, 0, d, 5.0, flags=FINGER) for n, d in zip(names, ds)]
    apex = -50

    def xs(m):
        return 349.5e3 / (2 * 440 * 2 ** ((m - 69) / 12)) + apex - 30
    opens = ['A5', 'G5', 'F#5', 'E5', 'D5', 'C#5', 'B4', 'A4']  # hole k open (all below open)
    for h, n in zip(holes, opens):
        h['x'] = xs(midi(n))
    holes[0]['x'] = holes[1]['x'] - 15  # the thumb above L1, on the back
    core = {midi('G4'): ('x' * 8, 1, 1.0)}
    for i, n in enumerate(reversed(opens)):  # A4 .. A5: one more hole open from the bottom
        core[midi(n)] = ('x' * (7 - i) + 'o' * (i + 1), 1, 1.0)

    def bore(end, top=1.0):
        return [(0, 3.0 * top), (20, 4.5 * top), (end - 30, 14.0), (end - 10, 18.0), (end, 26.0)]

    def cand(m, notes):
        return finger_cands(holes, core, m, notes, thumb=0, ns=(1,))
    return dict(name='bagpipe', title='Bagpipe chanter (Great Highland), G4..A5', family='bagpipe', kind='dreed',
                transpose=0, lo=midi('G4'), hi=midi('A5'), fs=48000, gain=0.2, offset=20, end=xs(midi('G4')) + 30,
                bore_fn=bore, holes=holes, core=core, candidates=cand, gap=10, extra=[('top', 1.0, 0.5, 2.0)],
                doc="""A conical chanter, its double reed in the bag (no lips, steady
                pressure); eight holes, low G to high A.""",
                reed=dict(width=9e-3, h0=0.35e-3, k=3e7, fr=2200, qr=0.15, sr=4e-5, psi=0, sd=1e-5,
                          press=7000, pressHi=7500, vib=-1))


# ---------------------------------------------------------------------------
# Recorders: soprano in C, alto in F, tenor in C, bass in F (Baroque fingering): a
# duct (windway), the window and labium at the top, a reverse-conical bore, a thumb
# hole and seven finger holes, the lowest two double. The thumb half-holed opens the
# second and third registers: two octaves and a tone. Each has its own bore, holes, wall
# and window (a bigger recorder is relatively narrower), all fitted by
# tools/recorderfit.py, not by design.py's own fit.

# The chart, by semitones over the lowest note: thumb, 1-5, 6 (its two), 7 (its two); 'h' the thumb pinched.
RECORDER_CHART = {
    0: 'xxxxxxxxxx', 1: 'xxxxxxxxxo', 2: 'xxxxxxxxoo', 3: 'xxxxxxxooo', 4: 'xxxxxxoooo', 5: 'xxxxxoxxxx',
    6: 'xxxxoxxxoo', 7: 'xxxxoooooo', 8: 'xxxoxxoooo', 9: 'xxxooooooo', 10: 'xxoxxooooo', 11: 'xxoooooooo',
    12: 'xoxooooooo', 13: 'oxxooooooo', 14: 'ooxooooooo', 15: 'ooxxxxxxoo', 16: 'hxxxxxoooo', 17: 'hxxxxoxooo',
    18: 'hxxxoxoooo', 19: 'hxxxoooooo', 20: 'hxxoxooooo', 21: 'hxxooooooo', 22: 'hxxoxxxxoo', 23: 'hxxoxxoooo',
    24: 'hxooxxoooo', 26: 'hxoxxoxxoo'}
# What is played instead, by the size: the chart's own fingering speaks from rest, but in runs and leaps these
# notes jumped to another resonance (the top but one, an alto's F#6, the chart leaves to the bell covered). Found by
# playing every fingering near its note on the waveguide, reached from eight notes around it, slurred and tongued, slow
# and fast (2026-12-01: of 24..32 arrivals 7-19 missed at the worst of them, now 0-2).
RECORDER_PLAYED = {
    'soprano-recorder': {18: 'oooxxoxooo', 20: 'hxxxooxoxo', 21: 'hxxxoxxxoo', 22: 'hxxoxoxxoo', 23: 'oxxoooxooo', 24: 'hxoooooooo', 25: 'hxooxxooxo'},
    'recorder': {18: 'hxxxooxxoo', 20: 'hxxxooxoxo', 21: 'hxxxoxxxoo', 22: 'hxxoxoxxoo', 23: 'oxxoooxooo', 24: 'hxoooooooo', 25: 'hxooxxooxo'},
    'tenor-recorder': {20: 'hxxxooxoxo', 22: 'hxxoxoxxoo', 23: 'hxooooooxx', 24: 'hxoooooooo', 25: 'hxooxxooxo'},
    'bass-recorder': {22: 'hxxooxxxoo', 23: 'hxooooooxx', 24: 'hxoooooooo', 25: 'hxooxxooxo'}}


def recorder_partial(q):
    return 1 if q <= 15 else 2 if q <= 21 else 3 if q <= 24 else 4


def recorder(name, title, lo, end, bore, fs, dk, wall, emb, jet):
    names = ['T', '1', '2', '3', '4', '5', '6a', '6b', '7a', '7b']
    hd = [d * dk for d in (6.2, 5.1, 5.6, 6.0, 5.3, 5.2, 4.7, 2.9, 5.0, 3.0)]
    x = [v * end / 440 for v in (140, 142, 179, 215, 251, 268, 317, 308, 369, 364)]
    holes = [hole(n, v, d, wall, flags=FINGER) for n, v, d in zip(names, x, hd)]
    at = (0, 0.12, 0.3, 0.5, 0.7, 0.88, 0.96, 1.0)
    shape = (1, 1, 0.926, 0.821, 0.716, 0.642, 0.632, 0.663)

    def bore_fn(end, **b):
        return [(u * end, bore * b['b%d' % i]) for i, u in enumerate(at)]
    core = {lo + q: (p, recorder_partial(q), 1.0) for q, p in RECORDER_CHART.items()}
    return dict(name=name, title=title, family='recorder', kind='duct', transpose=0, lo=lo, hi=lo + 26, fs=fs,
                gain=1.0, end=end, bore_fn=bore_fn, holes=holes, core=core, gap=4, emb=emb, fit='xd',
                extra=[('b%d' % i, v, 0.85 * v, 1.15 * v) for i, v in enumerate(shape)], hd=hd, dk=dk,
                doc="""A duct forms the jet; a reverse-conical bore; the thumb pinched opens
                the second register. The breath sets the pitch: louder is sharper.""", jet=jet)


def recorders():
    def jet(h, w, window, chimney, channel, y0, press, pressHi):
        return dict(h=h, width=window, w=w, window=window, chimney=chimney, channel=channel, y0=y0, press=press, pressHi=pressHi)
    alto = (65, 440, 19.0, 48000, 1.0, 5.0, 1.0, jet(0.95, 1.92, 12, 2.0, 55, 0.3, 80, 2050))
    return [recorder('recorder', 'Alto (treble) recorder in F (Baroque fingering), F4..G6', *alto),
            recorder('soprano-recorder', 'Soprano (descant) recorder in C, C5..D7', 72, 294, 13.6, 72000, 0.72, 4.2, 0.8,
                     jet(0.7, 1.4, 9.5, 1.6, 42, 0.22, 100, 2400)),
            recorder('tenor-recorder', 'Tenor recorder in C, C4..D6', 60, 587, 24.4, 48000, 1.28, 6.0, 1.2,
                     jet(1.0, 2.3, 15, 2.4, 70, 0.24, 72, 1800)),
            recorder('bass-recorder', 'Bass recorder in F, F3..G5', 53, 880, 31.0, 36000, 1.7, 7.0, 1.5,
                     jet(1.3, 2.9, 18.5, 3.0, 90, 0.2, 52, 1250))]


# ---------------------------------------------------------------------------
# Tin whistle in D (GM's "whistle"): a duct (a flat windway ~1 x 8 mm) on a
# cylindrical tube (12.5 mm), six finger holes. The same fingerings in two
# octaves (the second by blowing harder: the cylinder's second mode); C
# natural is cross-fingered (oxxooo) or half-holed. The window is short
# (2 mm) for the second octave to speak; B6 (the top of the second octave)
# played ~80 c sharp: the range ends at A6.

def whistle():
    names = ['1', '2', '3', '4', '5', '6']  # top to bottom: left hand 1-3, right hand 4-6
    ds = [6.8, 7.0, 6.2, 6.6, 7.0, 5.6]
    holes = [hole(n, 0, d, 1.2, flags=FINGER) for n, d in zip(names, ds)]

    def bore(end):
        return [(0, 12.5), (end, 12.5)]
    opens = ['C#6', 'B5', 'A5', 'G5', 'F#5', 'E5']  # hole k open (all below open): this note
    for h, n in zip(holes, opens):
        f = 440 * 2 ** ((midi(n) - 69) / 12)
        h['x'] = 349.5e3 / (2 * f) - 30
    seq = ['D5', 'E5', 'F#5', 'G5', 'A5', 'B5', 'C#6']
    core = {}
    for i, n in enumerate(seq):  # i holes open from the bottom
        pat = 'x' * (6 - i) + 'o' * i
        core[midi(n)] = (pat, 1, 1.0)
        if n != 'C#6':
            core[midi(n) + 12] = (pat, 2, 0.8)
    core[midi('C6')] = ('oxxooo', 1, 0.6)

    def cand(m, notes):
        # (the second octave overblown: a first mode up there needs nearly every hole open)
        return finger_cands(holes, core, m, notes, thumb=None, max_cross=2, half=True,
                            ns=(1,) if m < midi('D6') else (2,))
    return dict(name='whistle', title='Tin whistle in D, D5..A6', family='whistle', kind='duct', transpose=0,
                lo=midi('D5'), hi=midi('A6'), fs=96000, gain=0.8, end=300, bore_fn=bore, holes=holes, core=core,
                candidates=cand, gap=7, emb=0.8, fit='xd',
                doc="""A duct on a cylinder, six finger holes; the second octave by overblowing
                the same fingerings. The breath sets the pitch.""",
                jet=dict(h=1.0, width=8, w=2.0, window=8, chimney=1.5, channel=25, y0=0.2, press=300, pressHi=2600))


# ---------------------------------------------------------------------------
# Shakuhachi 1.8 (in D): end-blown; the lower lip covers part of the open top
# (the utaguchi's edge), whose coverage bends the pitch a semitone or more
# (meri / kari); four front holes and a thumb hole; a bore narrowing from
# 20 mm to ~16.5 mm and widening again to the root end.

def shakuhachi():
    names = ['5', '4', '3', '2', '1']  # top to bottom: the thumb hole (back), then 4 .. 1
    holes = [hole(n, 0, 10.0 if n != '5' else 9.5, 6.0, flags=FINGER) for n in names]
    seq = {'1': 'F4', '2': 'G4', '3': 'A4', '4': 'C5', '5': 'D5'}
    for h in holes:
        f = 440 * 2 ** ((midi(seq[h['name']]) - 69) / 12)
        h['x'] = 349.5e3 / (2 * f) - 40
    core = {midi('D4'): ('xxxxx', 1, 1.0), midi('F4'): ('xxxxo', 1, 1.0), midi('G4'): ('xxxoo', 1, 1.0),
            midi('A4'): ('xxooo', 1, 1.0), midi('C5'): ('xoooo', 1, 1.0),
            midi('D5'): ('xxxxx', 2, 0.7), midi('F5'): ('xxxxo', 2, 0.7), midi('G5'): ('xxxoo', 2, 0.7),
            midi('A5'): ('xxooo', 2, 0.7), midi('C6'): ('xoooo', 2, 0.7)}

    def bore(end, narrow=16.5, top=20.5, root=21.0):
        f = [(0, top), (0.11, 0.5 * (top + 19.5)), (0.37, 0.5 * (narrow + 18.5)), (0.55, narrow),
             (0.73, 0.5 * (narrow + 17.5)), (0.88, 0.5 * (root + 17)), (1.0, root)]
        return [(u * end, d) for u, d in f]

    # The registers as a player overblows them: otsu (D4..C#5) on the 1st
    # resonance; kan (D5..C#6) on the 2nd (the 3rd costlier), by otsu's own
    # fingering an octave down where it speaks there (cross fingerings on the
    # 1st do not, up here); dai-kan (D6..A6) on the 3rd to 5th. The search
    # here does not find them all: src/designs.cc carries ten by hand (D#5,
    # E5, G#5, A#5, D6, D#6, F6, F#6, G#6, A6), found by playing every
    # fingering (one half-hole at most) in the waveguide; the kan's chromatic
    # ones the otsu fingering a semitone up, lipped down (meri).
    def cand(m, notes):
        regs = (1,) if m < midi('D5') else (2, 3) if m < midi('D6') else (3, 4, 5)
        low = notes.get(m - 12)
        out = []
        for p in itertools_product('xoh', 5):
            pat = ''.join(p)
            nh = pat.count('h')
            if nh > 1:
                continue
            for n in regs:
                same = n == 2 and low is not None and low[0] == pat
                out.append((pat, n, (0 if same else 8) + 2 * nh + 3 * (n - regs[0]) +
                            sum(1 for a, b in zip(pat, pat[1:]) if a == 'o' and b == 'x')))
        return out
    return dict(name='shakuhachi', title='Shakuhachi 1.8 (in D), D4..A6', family='shakuhachi', kind='end',
                transpose=0, lo=midi('D4'), hi=midi('A6'), fs=48000, gain=1.0, end=545, bore_fn=bore, holes=holes,
                core=core, candidates=cand, gap=15, emb=1.3, fit='xd',
                # (its own notes: the open fingerings, Ro Tsu Re Chi Ri, and their overblown octaves,
                # Ro's two up too, played at the bore's pitch with the lips at rest: src/instrument.h)
                natural=[midi(n) for n in ('D4', 'F4', 'G4', 'A4', 'C5', 'D5', 'F5', 'G5', 'A5', 'C6', 'D6')], extra=[('narrow', 16.5, 12.0, 20.0), ('top', 20.5, 16.0, 24.0), ('root', 21.0, 15.0, 28.0)],
                doc="""End-blown: the lips cover part of the top's rim, which bends the pitch
                (meri / kari); four front holes, a thumb hole.
                (Its length, holes and all, x0.9908 of the fit's: as a maker sets it by the
                middle joint, Ro (D4) in tune with the lips at rest; the open notes then
                where the bore puts them, src/instrument.h's NoteInfo::natural.)""",
                jet=dict(chimney=1.0))


def itertools_product(a, n):
    import itertools
    return itertools.product(a, repeat=n)


# ---------------------------------------------------------------------------
# Alto C ocarina, 12 holes: a vessel (a Helmholtz resonator: the pitch is set
# by the open holes' total area, not where they are), a duct, sounding A4..F6.
# The holes in the order a rising scale opens them (a standard 12-hole chart):
# the two small sub-holes beside the middle fingers' holes (all closed: A4;
# the right one open: B4; both open: C5), the right hand's four from the little
# finger up (D5..G5), the left hand's four (A5..D6; C6: every front hole but
# L1 open), then the left thumb (E6) and the right thumb (F6: every hole open).
# The player's pitch is the breath: low notes soft, high notes much harder.

def ocarina():
    names = ['sub-R', 'sub-L', 'R4', 'R3', 'R2', 'R1', 'L4', 'L3', 'L2', 'L1', 'thumb-L', 'thumb-R']
    holes = [hole(n, 10 + 4 * i, 4.0 + 0.5 * i, 4.0, flags=FINGER) for i, n in enumerate(names)]
    seq = ['A4', 'B4', 'C5', 'D5', 'E5', 'F5', 'G5', 'A5', 'B5', 'C6', 'D6', 'E6', 'F6']
    core = {midi(n): ('o' * i + 'x' * (12 - i), 1, 1.0) for i, n in enumerate(seq)}

    def cand(m, notes):
        out = []
        base = [core[k][0] for k in (m - 1, m + 1) if k in core]
        for b in base:
            for i in range(12):
                for j in range(i, 12):
                    p = list(b)
                    p[i] = 'o' if p[i] == 'x' else 'x'
                    if j != i:
                        p[j] = 'o' if p[j] == 'x' else 'x'
                    out.append((''.join(p), 1, 2 if j == i else 4))
                    pp = list(b)
                    pp[i] = 'h'
                    out.append((''.join(pp), 1, 2))
        return out
    return dict(name='ocarina', title='Alto C ocarina (12 holes), A4..F6', family='ocarina', kind='duct',
                transpose=0, lo=midi('A4'), hi=midi('F6'), fs=48000, gain=0.5, end=62, fit='d', closed=True,
                bore=[(0, 36.0), (1000, 36.0)], holes=holes, core=core, candidates=cand, emb=1.0,
                doc="""A vessel flute: the pitch follows the open holes' total area (Helmholtz);
                a duct forms the jet.
                The breath (the jet's last two numbers: Pa at A4 and at F6) follows the
                vessel's breath curve: every note sounds in tune, steady and clear on one
                regime only, at 400 Pa on A4 rising to 7000 Pa on F6 (x18, about the square
                of the pitch, as the jet's travel time across the window must keep pace
                with the period). Planned at 320..1300 Pa, F5..F6 needed more than the
                calibration's x2.5 and fell 4x lower onto a weak, breathy side regime
                (pitch 35..45 c per 5 % breath, against 15 on the main one, breaking at
                mezzo-forte): 20 dB quieter than E5 and up to 60 c sharp at forte.""",
                # (400 and 7000 as src/designs.cc has them since the fix above; 2026-12-03: here too,
                # so a regeneration keeps them)
                jet=dict(h=0.9, width=10, w=4.5, window=10, chimney=3.0, channel=20, y0=0.15, press=400, pressHi=7000))


# ---------------------------------------------------------------------------
# Pan flute, chromatic: one stopped pipe per note, blown across its rim; the
# lips cover part of the top (tilting the pipe bends the pitch). G4..C7 a nai's
# compass; below it the bass pipes of a bass nai or an Andean toyo, down to C3
# (a 26 mm pipe of 66 cm), the bore following the same law (Fletcher 2005:
# d = 1.32 L^0.43 mm; this one ~15 % wider).

def panflute():
    lo, hi = midi('C3'), midi('C7')

    def dia(m):
        return 15.0 * (6.5 / 15.0) ** ((m - midi('G4')) / (hi - midi('G4')))

    def pipes(spec, Model):
        out = []
        for m in range(lo, hi + 1):
            d = dia(m)
            t = 440 * 2 ** ((m - 69) / 12)
            exc = 0.5 * 349.5 / (0.975 * spec['fs']) * 1e3
            a, b = 5.0, 349.5e3 / (4 * t) + 5
            for _ in range(40):
                L = 0.5 * (a + b)
                sp = dict(spec, bore=[(0, d), (2000, d)], end=exc + L, closed=True, holes=[], excite=exc)
                sp.pop('bore_fn', None)
                f = Model(sp).resonance('', 1, t, m)
                if f is None or f > t:
                    a = L
                else:
                    b = L
            out.append((m, 0.5 * (a + b), d))
        return out
    return dict(name='panflute', title='Pan flute (nai, toyo), chromatic, C3..C7', family='panflute', kind='end',
                transpose=0, lo=lo, hi=hi, fs=96000, gain=1.0, end=200, closed=True,
                bore=[(0, 15.0), (1000, 15.0)], holes=[], core={}, pipes_fn=pipes, emb=0.8,
                doc="""One stopped pipe per note, blown across the rim.""", jet=dict(chimney=0.5))


# ---------------------------------------------------------------------------
# Blown bottles (GM's "blown bottle"): one bottle per note, blown across the
# neck's rim, as a pan flute's pipes; tuned by the air above the water. A
# Helmholtz resonator: the neck's air mass on the body's air spring. From a
# wine bottle (body 70 mm, neck 20 x 60 mm) at C4 to a small vial at C6.

def bottles():
    lo, hi = midi('C2'), midi('C8')  # (a jug, a carboy at C2; a vial at C8)

    def shape(m):  # (the C4..C6 bottles as they were, the same geometric run on past them)
        u = (m - midi('C4')) / (midi('C6') - midi('C4'))
        un = u if u <= 1 else 1 + 0.5 * (u - 1)  # (a vial's neck narrows slower: ~7 mm at C8, room to tune it by the lips)
        return 70.0 * (25 / 70) ** u, 60.0 * (25 / 60) ** u, 20.0 * (10 / 20) ** un  # body d, neck length, neck d

    def pipes(spec, Model):
        out = []
        for m in range(lo, hi + 1):
            bd, nl, nd = shape(m)
            t = 440 * 2 ** ((m - 69) / 12)
            exc = 0.5 * 349.5 / (0.975 * spec['fs']) * 1e3
            bore = [(0, nd), (nl, nd), (nl + 2, bd), (3000, bd)]
            a, b = nl + 3, nl + 400
            for _ in range(40):
                L = 0.5 * (a + b)
                sp = dict(spec, bore=bore, end=exc + L, closed=True, holes=[], excite=exc)
                sp.pop('bore_fn', None)
                pk = Model(sp).peaks('', 0.05 * t, 4 * t, m, step=2.0)  # the lowest: the Helmholtz mode
                f = pk[0] if pk else None
                if f is None or f > t:
                    a = L
                else:
                    b = L
            out.append((m, 0.5 * (a + b), bd, nl, nd))
        return out
    return dict(name='bottle', title='Blown bottles (one per note, jugs to vials), C2..C8', family='bottle', kind='end',
                transpose=0, lo=lo, hi=hi, fs=96000, gain=1.0, end=200, closed=True,
                bore=[(0, 20.0), (1000, 20.0)], holes=[], core={}, pipes_fn=pipes, emb=1.0,
                doc="""One bottle per note, blown across the neck (a Helmholtz resonator).""",
                jet=dict(chimney=1.5))


# ---------------------------------------------------------------------------
# One-keyed Baroque flute (traverso) in D, fitted D4..D6; src/designs.cc carries it on to A6 by
# hand (the third octave's fingerings found by playing every fingering, and one half-hole, in the
# waveguide: this spec's search does not reach them), with alternates for Bb5, C6, D6..A6: boxwood, a cylindrical head
# (19 mm) and a contracting conical body (~19 -> ~11.6 mm at the foot, a
# little flare at the end); six small finger holes (5-7 mm, a thick wooden
# wall) and one closed key, D#. A small, round embouchure hole with little
# undercut. The chromatic notes are fork (cross) fingered (Hotteterre 1707,
# Quantz 1752): F, G#, A#, C are veiled and a little softer, as on the real
# one. Most notes are played with the D# key open (the charts' rule: it
# clears the tone); D and the forks with it closed. Designed at the program's
# pitch (A = 440), not at 415: the ensemble has one pitch.

def baroque_flute():
    names = ['1', '2', '3', '4', '5', '6', 'Eb']
    ds = [6.6, 6.8, 5.6, 7.0, 6.4, 5.4]
    holes = [hole(n, 0, d, 4.6, flags=FINGER, dlo=0.8 * d, dhi=1.25 * d) for n, d in zip(names, ds)]
    holes.append(hole('Eb', 0, 6.8, 4.0, padH=2.5, cup=11.0, flags=NCLOSED, dlo=5.5, dhi=8.0))
    excite = 26.0  # (the cork a little further than a bore's width: it tunes the octaves)
    seq = {'1': 'C#5', '2': 'B4', '3': 'A4', '4': 'G4', '5': 'F#4', '6': 'E4', 'Eb': 'D#4'}
    for h in holes:
        f = 440 * 2 ** ((midi(seq[h['name']]) - 69) / 12)
        h['x'] = excite + 349.5e3 / (2 * f) - 35

    # (the head a cylinder to its socket; the body contracts, most in the upper joint; the foot
    # nearly cylindrical, a little flare at the end. The fit sets the taper: a steep one widens
    # the octaves.)
    def bore(end, mid=15.5, foot=12.8):
        return [(0, 19.0), (excite + 165, 19.0), (0.62 * end, mid), (0.86 * end, foot), (end, foot + 0.8)]
    core = {
        midi('D4'): ('xxxxxxx', 1, 1.0), midi('D#4'): ('xxxxxxo', 1, 1.0), midi('E4'): ('xxxxxoo', 1, 1.0),
        midi('F#4'): ('xxxxooo', 1, 1.0), midi('G4'): ('xxxoooo', 1, 1.0), midi('A4'): ('xxooooo', 1, 1.0),
        midi('B4'): ('xoooooo', 1, 1.0), midi('C#5'): ('ooooooo', 1, 1.0),
        midi('D5'): ('oxxxxxx', 2, 0.8), midi('E5'): ('xxxxxoo', 2, 0.8), midi('F#5'): ('xxxxooo', 2, 0.8),
        midi('G5'): ('xxxoooo', 2, 0.8), midi('A5'): ('xxooooo', 2, 0.8), midi('B5'): ('xoooooo', 2, 0.6),
        # (the forks the charts give, lightly weighted: they pull the holes as on a real flute)
        midi('F4'): ('xxxxoxx', 1, 0.8), midi('G#4'): ('xxoxxxx', 1, 0.5), midi('A#4'): ('xoxxooo', 1, 0.6),
        midi('C5'): ('oxxoooo', 1, 0.6), midi('D#5'): ('xxxxxxo', 2, 0.5),
    }

    def cand(m, notes):
        out = []
        ns = (1,) if m < midi('D5') else (2,) if m < midi('C#6') else (2, 3)
        for pat, n, cost in finger_cands(holes[:6], core, m, notes, thumb=None, max_cross=2, half=False, ns=ns):
            for key in 'xo':  # the D# key: closed or open
                out.append((pat + key, n, cost))
        return out
    return dict(name='baroque-flute', title='One-keyed Baroque flute (traverso) in D, D4..D6', family='flute',
                kind='side', transpose=0, lo=midi('D4'), hi=midi('D6'), fs=48000, gain=1.0, end=590, excite=excite,
                bore_fn=bore, holes=holes, core=core, candidates=cand, gap=12, emb=0.85, fit='xd',
                extra=[('mid', 15.5, 14.0, 17.5), ('foot', 12.8, 11.5, 14.0)],
                doc="""Boxwood: a cylindrical head, a contracting conical body (19 -> 11.6 mm),
                six small finger holes and one closed key (D#); a small round embouchure.
                The chromatic notes fork-fingered: veiled and softer.""",
                jet=dict(chimney=4.8))


INSTRUMENTS = {}
for f in (clarinet, oboe, english_horn, bassoon, duduk, shawm, shehnai, bagpipe, baroque_flute, whistle, shakuhachi, ocarina, panflute, bottles,
          lambda: sax('soprano-sax', 2 / 3, -2, 48000, dict(width=11e-3, h0=0.8e-3, k=4.5e6, fr=2400, qr=0.3,
                      sr=4.3e-5, press=1700, pressHi=2300, vib=1), 0.5, 'Soprano saxophone in Bb, written Bb3..D6', midi('D6')),
          lambda: sax('alto-sax', 1.0, -9, 48000, dict(width=13e-3, h0=0.8e-3, k=4e6, fr=1900, qr=0.3,
                      sr=6e-5, press=1500, pressHi=2100, vib=1), 0.5, 'Alto saxophone in Eb, written Bb3..D#6'),
          lambda: sax('tenor-sax', 4 / 3, -14, 36000, dict(width=15e-3, h0=0.85e-3, k=3.5e6, fr=1500, qr=0.3,
                      sr=8e-5, press=1400, pressHi=2000, vib=1), 0.4, 'Tenor saxophone in Bb, written Bb3..D#6'),
          # (the baritone: tools/design.py -scale alto-sax baritone-sax 2; its reed's
          # compliance sr / k, part of the cone's apex volume, x 2^3 of the alto's.
          # A soft reed (k 2.4e6, was 3e6) meeting the lay gradually, from 30 % of
          # its closure: fitted to Gerry Mulligan, Georgia on My Mind, its first
          # 1.5 s (C3 .. C4 at mezzo-piano): the harmonics to 2.5 kHz within ~5 dB
          # per band, 2.5-4 kHz +3 dB (the stiffer reed closing at its tip alone:
          # +12 dB, and +28 dB at 4-6.5 kHz); the softer reed keeps the low notes
          # in tune (meeting gradually, the stiffer one went 10-20 c sharp).)
          lambda: sax('baritone-sax', 2.0, -21, 24000, dict(width=17e-3, h0=0.9e-3, k=2.4e6, fr=1150, qr=0.3,
                      sr=3.6e-4, press=1300, pressHi=1900, vib=1, meetAt=0.3, contact=1), 0.45,
                      'Baritone saxophone in Eb, written Bb3..D#6'),
          ):
    s = f()
    INSTRUMENTS[s['name']] = s
for s in recorders():
    INSTRUMENTS[s['name']] = s
