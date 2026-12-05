# A concert grand: research and model plan

Status: a first version is built (2026-11-14, `-inst grand-piano`); section 10 says what it has
and what is still open. Sections 1-9 are the research as written before building.

The instrument: a concert grand (the 274 cm concert grand is the one the literature measures), GM
program 1, MIDI 21–108. A physical model like the rest of the project: hammers, strings, bridge,
soundboard, no samples.

Where each number comes from is marked: **[web]** from the sources in section 9, **[calc]**
computed here from those numbers, **[memory]** from the general literature as remembered, not
looked up for this document, to be checked before it is relied on.

## 1. The two questions, answered first

**CPU or GPU: CPU.** The whole piano, every string always ringing, is about 20 000–30 000 modal
oscillators (section 3). Measured figures for exactly this kind of work (banks of modes at 48 kHz)
**[web, Frontiers 2025]**:

| Platform | Modes in real time | Latency |
|---|---|---|
| One CPU thread (Apple M1/M2) | 65 000–70 000 | none added; any buffer from 128 up, unchanged |
| 8 CPU threads | 280 000–420 000 | |
| RTX 4070, 256-sample buffers | 494 000 | 0.2 ms at 48k modes, 2.2 ms at 768k; varies more from call to call |

- The piano needs a third to a half of what one thread does. The GPU starts to pay beyond some
  hundreds of thousands of modes: ten times more than this model has.
- A GPU works in buffers. Earlier measurements **[web, Renney 2020]**: buffers under 32 samples
  cannot keep the sample rate, 256 is the comfortable size. The live loop here runs periods of
  1.3 ms (64 samples); a 256-sample buffer alone is 5.3 ms, before the sound server.
- The hammer on the string and the strings on the bridge are feedback loops closed every sample.
  On the CPU the whole state (about 0.5 MB) stays in the cache of one core.
- This machine: Ryzen 9950X3D with AVX-512 (16 floats per register, as the build already uses)
  and an RTX 5090. **The GPU's place is offline:** fitting the model's parameters to recordings
  (thousands of renderings in parallel), and computing the soundboard's modes from a fine mesh.

**16 × 16 floats for the wood: yes, as 256 modes rather than 256 grid points** (section 4).
**16 floats per string: enough from about C4 up, far too few below** (section 3): 16 per string
is one register; the bass strings need 8–12 registers each.

## 2. What the instrument is

- **Strings [memory]:** 88 keys, 243 strings on a 274 cm concert grand: keys 1–8 one wound string, 9–13
  two wound, 14–20 three wound, 21–88 three plain steel. Speaking lengths about 2.0 m (A0) to
  5 cm (C8). Tension 600–1300 N per string, about 20 tonnes in all.
- **One measured string [web, Chabassier RR-8181]:** D#1: L = 1.945 m, steel area 1.31 mm²,
  T = 1328 N, E = 202 GPa, ρ = 7850 kg/m³.
- **String impedance [web, Askenfelt via Ege]:** about 10 kg/s (bass) to 5 kg/s (treble).
- **Bridge impedance [web, Ege & Boutillon; Conklin; Giordano]:** about 1000 kg/s from 100 Hz to
  1 kHz (near a rib 1000–2000, between ribs 600–700), falling to 200–300 kg/s by 2.5–10 kHz.
  A hundred times the string's: the string gives its energy slowly, hence the long sustain.
- **Inharmonicity [web, range only]:** partial n at n·f0·√(1 + B n²), B from about 10⁻⁴ in the
  low-middle to 10⁻² at the top. A 274 cm concert grand's tuning stretch: about −22 c at A0 to +46 c at C8
  **[web, a users' forum, unverified]**.
- **Hammers [web, KTH lectures]:** 11–12 g in the bass to 3.5–6 g in the treble. Felt as a
  spring that hardens: F = K·δ^p, p = 2.2–3.5 for played hammers, 1.5–2.8 for new ones (Hall &
  Askenfelt). One value: C#5, 7.9 g, K = 2.8·10¹⁰ (Chaigne). The felt also loses energy
  (hysteresis: Stulov's model); a plain power law "did not sound very good", with hysteresis
  "much improved" (the Purdue group).
- **Contact time [web]:** 4–5 ms for soft bass notes to under 1 ms (0.5 ms loud) in the top
  octave; about a tenth of the period in the bass.
- **Strike point [memory]:** about 1/8 of the string in the bass and middle, moving towards
  1/12–1/17 in the top octaves.

## 3. The strings

A string as a bank of modes, as in `src/bass.cc` (64 modes × 2 directions there). Modes needed
below a frequency limit, with inharmonicity, summed over the 243 strings **[calc, with a rough
B curve from memory]**:

| Limit | A0 | C2 | C4 | C6 | C8 | All 243 strings, one direction |
|---|---|---|---|---|---|---|
| 5 kHz | 98 | 61 | 18 | 4 | 1 | 5 400 |
| 10 kHz | 145 | 99 | 32 | 8 | 2 | 9 100 |
| 20 kHz | 209 | 149 | 54 | 15 | 4 | 14 500 |

- **16 per string** reaches 440 Hz on A0, 1 kHz on C2, 4.2 kHz on C4, 16.7 kHz on C6: a dull
  bass. Bank's real-time modal piano uses up to about 140 per note in the bass, falling to a
  handful at the top **[web, Bank 2010, fig. 7]**.
- **Proposed:** modes up to 10 kHz (to 12 kHz where affordable), in whole registers of 16: bass
  strings 8–12 registers, middle 2–4, the top two octaves 1. About 10 000 modes per direction.
- **Two directions per string.** A string swings up-and-down (the hammer's direction: gives its
  energy to the soundboard fast) and sideways (slow). The two together are the piano's double
  decay: a quick first fall, then a long aftersound (Weinreich) **[memory]**. So about 20 000
  oscillators. The bass model already carries both directions and their slow turning.
- **Three strings per key, slightly mistuned** (0.5–2 c): they beat, exchange energy through the
  bridge, and the aftersound grows from it. This comes for free once each string is its own bank
  and the bridge is shared. It matters more to the tone than any detail of the wood.
- **All strings always computed.** With every string a cheap bank, the sustain pedal's wash
  (all 243 strings answering through the bridge) and the undamped top octave and a half are simply
  there. Bank needed separate "secondary resonators" for this (30 % of his cost).
- **Lengthwise motion.** A loud bass note has a ringing "ping" from the string's stretching:
  free longitudinal modes (16–20 times the transverse fundamental **[web, Bank]**) and phantom
  partials at sums of transverse partials. Bank's method: the stretching force from products of
  the transverse modes' amplitudes, a few longitudinal resonators (5–10), one-way coupling.
  25 % of his cost.
  **Built (2026-11-21, `Piano::stretch`, `PJ_PIANO_LONG`):** on the strings whose first
  lengthwise mode is under 2.5 kHz (the wound bass and the low plain strings, A0 to about E3),
  up to 8 lengthwise modes each (the core's E A from B, the whole string's mass: A0 440 Hz, 16 x;
  key 21 1.3 kHz, 15 x), Q 50, driven by the slopes' products (pairs k apart and pairs adding to
  k, both directions of swing); the bridge gets the even tension (the partials' squares) plus
  each mode's motion less what it would hold at rest (the phantoms, rising near the modes).
  That push along the string rocks the bridge: it moves the board as 0.7 of it would at 1 kHz,
  as sqrt(f) (bridge height 3 cm x the board's bending wavenumber under the bass bridge,
  ~24 /m: an estimate; Conklin found the bridge about as mobile along the strings as across).
  One-way, as Bank's. Computed after each blow until the string has lost 20 dB (at most 4 s).
  Measured (dry, A0 A1 C2 G2 C3 at 127 against the old piano): 2-5 kHz over the first 0.2 s
  +2.8 +1.3 +1.8 +2.5 +0.6 dB, over 0.5-1.5 s +1.5 +1.0 +0.3 +1.2 +0.5; level +0.5 .. +0.1 dB;
  at 64 under 0.3 dB anywhere; the added 1-5 kHz sound falls 13 dB in its first second at C2
  and G2 (A0's partials die slowly, and so do its phantoms: 4 dB). In Taking a Chance on Love's
  loudest bass passage (142-165 s, velocities to 99) the 1-5 kHz band +0.4 dB, the level
  unchanged. Cost: ~0.75 % of a core per loud bass key while it is computed.
- **Damping per mode:** a law in frequency (air, internal friction) plus what the bridge takes;
  T60 from tens of seconds in the bass to under a second at the top **[memory]**; to be fitted to
  recordings.
- **Beyond the speaking length:** duplex scales and the lengths behind the bridge, as extra
  short banks on the same bridge (the bass model's after-lengths). Later.

## 4. The soundboard: 16 × 16 floats

A concert grand's board: about 2 m² of spruce, 6–9 mm thick, 17 ribs across the grain, two
bridges, a crown, the rim **[memory]**. Spruce: 380 kg/m³, E along the grain 11 GPa **[web,
Chabassier]**. What is measured on boards **[web, Ege & Boutillon, an upright: 1.39 × 0.91 m,
9 kg]**:
- Up to 1.1 kHz it behaves as a uniform plate: one mode per 19.5 Hz, mean loss factor 2 %.
- Above 1.1–1.2 kHz the waves are trapped between ribs (rib spacing 12.8 cm): the board, seen
  from the bridge, becomes three narrow strips; the impedance falls from 800 to 230 kg/s at
  2.5 kHz. Modes overlap; no single one is heard.
- A grand's board is about 1.6 times the area: about one mode per 12 Hz **[calc]**. A plate
  estimate for 2 m² of 9 mm spruce gives one per 7–14 Hz **[calc]**.

Two ways to spend 256 floats:

| | 16 × 16 grid of masses (as `BassBody`) | 256 modes of a finer board |
|---|---|---|
| Spacing | 12 cm × 9 cm: one point per rib bay | computed offline on e.g. 96 × 64 with ribs, bridges, crown |
| Accurate to | about 300 Hz (bending wavelength along the grain at 1 kHz is 30 cm, across 15 cm **[calc]**: 2–3 points per wave) | every mode exact; 256 modes reach 2–3 kHz on a grand **[calc]** |
| Above that | modes in the wrong places, none between ribs | a statistical tail (below) |
| Damping | one law for the plate | per mode |
| Stability | a step limit (met at 48 kHz for spacing over 3.4 cm **[calc]**) | exact, unconditional |
| Cost per sample | 256 points × 13 neighbours | 256 oscillators + the bridge sums |
| Changing the board at run time | easy (mass, stiffness per point) | recompute the modes |

**Proposed: 256 modes.** Each mode keeps its shape at the bridge points (where each key's
strings sit: 88 numbers, or 16 per bridge segment interpolated) and its radiation weights. The
plate is computed once, offline, in Python (the bass's `tools/` pattern), with ribs and bridges as
added stiffness and mass, the way the bass bar is done.

- **The tail above the last mode:** the bridge there is nearly a plain resistance (200–300
  kg/s). A second set of 64–128 broad resonances, spaced evenly in pitch up to 10 kHz, stands for
  the thousands of overlapping modes; Bank's soundboard filter is 100 such resonances.
- **The bridge in two directions.** The board resists up-and-down motion (1000 kg/s) and motion
  along the string (200–300 kg/s in the treble, comparable **[web, Conklin via Ege]**); sideways it
  is stiffer. This sets the double decay and how the longitudinal "ping" gets out.
- **The full-physics reference** (Chabassier, Chaigne & Joly: nonlinear stiff strings, 2400
  soundboard modes to 10 kHz **[memory]**, 3-D air; hours on a cluster per second of sound) shows
  what matters; it is far from real time, and its extra cost is mostly the air.

## 5. The hammer

- A mass (per key) on a hardening, lossy spring, striking at one point of each string of the key,
  both felt and string free to move: solved every sample, implicitly (an explicit step goes
  unstable for hard blows **[web, Bank]**). The top octave's contact (0.5 ms = 24 samples) needs
  the hammer at 2× the sample rate, or the implicit solve.
- Velocity sets the hammer's speed (about 0.5 m/s pp to 5 m/s ff **[web, Chabassier: 0.5, 1.5,
  3 m/s]**); the hardening spring makes loud notes brighter: no separate "brightness" control.
- The hammer's width (about 1 cm of felt) rounds the high modes, as the bow hair does in the bass.
- Left pedal: the hammers shift, striking two of three strings with fresh felt; the third string
  still rings with the others.
- Noise of the action: the thump of the key bed and the hammer shank, into the soundboard
  directly: audible in the top octaves, where the note itself is short. Second stage.

## 6. Dampers, pedals, sound

- Dampers: felt on the string near the hammer: a damping per mode by its shape there, coming on
  over 30–100 ms (the bass model's `touch`). Half pedalling follows from the felt's pressure.
  Keys 72–88 (G#6–C8, the top 17) have none **[memory]**.
- Sustain pedal: all dampers up. Sostenuto: those up at that moment stay.
- **The dampers landing and the trapwork (built 2026-11-21, `PJ_PIANO_PEDALNOISE`, 0 = the old
  piano byte for byte).** No published level found (Askenfelt & Jansson measured the action's
  timing and the key-bottom noise, not the pedal's; Schutz et al. 2008 only "a noise floor" with
  the pedal); numbers are estimates **[calc]**:
  - Each damper (head, wire, the underlever's share: 20 g in the bass to 12 g at key 71; the
    upright's x 0.6, spring-driven) lands at the pedal's speed: 0.15 m/s x 0.75-1.25 for an
    on/off CC 64 (seeded), from the foot's speed (6 mm of damper lift over the CC's travel,
    at most 0.3 m/s) when CC 64 moves through values between; a key let go, 0.12 m/s (the
    upright 0.18). Its momentum m v goes into the strings at the damper's place (the felt's
    length-averaged mode shape) in a half sine of 8 ms (soft felt, ~2.5 kN/m), pushing them
    down (the grand) or towards the board (the upright); each head late by its regulation
    (0-0.5 mm of lift over its speed, fixed per instrument): a "chuff", not one click. Its grip
    starts when it touches: half within the push, the rest over 25 ms (was: 50 ms linear from
    the key's release).
  - The lift rail and the pedal's lever (0.6 kg) land on their felt stop in 8 ms; half the knock
    reaches the board through the rim (entering at the two ends of the bridges); a press knocks
    at 0.3 of it. The dampers leaving the strings give up only their resting weight: left out.
  - Measured (dry): a 5-note mezzo-forte chord's ringing stopped by the pedal: the thump ~32 dB
    under the chord's peak (50 ms windows), 40-500 Hz (none above 4 kHz), -20 dB within 25 ms
    plus the strings' quicker damping; the pedal alone 40-45 dB under; in Don't Explain (61
    releases in 60 s) the difference 31 dB under the music's loudest 50 ms, 22 dB under the
    music around each release. Cost: only during the 8 ms pushes.
- **Sympathetic strings (checked 2026-11-21).** With the dampers up every string is computed
  and driven by the bridge's motion (`key_.acc`); measured as string energies after a C4
  strike, pedal down: C3 (its 2nd partial on C4's fundamental) 6-10 dB under C4, C2 11-15,
  F1/F2 14-18; non-coinciding strings (C#, D, F#, A) 40-60 dB under; C5 struck: F3 (3rd
  partial ~2 c off) 11-14 dB under, C6 18-29, C4 (2nd partial ~2-3 c off) 16-24. That is what
  first-order theory gives: board coupling of a string ~ its board-loaded decay (~0.5 /s at
  C5) against mistunings of 0.3-1 Hz: (kappa / delta omega)^2 ~ -15 .. -25 dB. The board's
  transfer between keys' bridge points (from its 352 resonances) is 0-8 dB under the drive
  point to 1 kHz, 7-19 dB above 2 kHz. A broadband knock into the board (the key bottoming,
  tried at 27-31 dB under the note) changed no string's energy measurably: a struck note's
  halo comes from its partials, not from a knock. The pedal-down output: C3/C4 9-12 dB louder
  after 1-2 s, partials' off-harmonic share -66 -> -36 dB (C4). Left as it is (no tuning
  changed).
- **The sympathy restored (2026-12-04, `PJ_PIANO_SYMBACK`, 1).** The owner: "symphatic strings
  might be possible to restore to original or higher levels now that higher partials/string
  stiffness in the ends of the strings has been improved". Since 2026-11-23 (c211a25) the bridge
  gives back to a string only `bridgeIn` 0.5 of its motion, x `bridgeBass` 0.25 more at C3 and
  under (0.125), while the string's push on the board is in full: the struck notes' longer
  sustain. Strings ringing along got the same cut.
  - **What sets a string's sympathy.** String A struck, string B along: B's amplitude is
    c_in(B) c_out(A) F_A / (sigma_B + i d omega), heard through c_out(B), against A heard
    through c_out(A). So B's level against A goes as c_in(B) c_out(B) / d omega for a mistuned
    partial (the usual case), and as c_in(B) c_out(B) / sigma_B in tune. That is B's own bridge
    coupling: its bridge loss. A weaker way back lowers the sympathy by the same amount, 6 dB in
    the treble and 18 dB from C3 down. Scaling the board's coupling both ways (sqrt(0.5) each,
    reciprocal) would keep the sustain and also keep the sympathy where it is now.
  - **Measured.** A scratch diagnostic summed each key's force on the bridge per 0.1 s (the
    sound it gives the board). Dry, velocity 80, struck 0.2 s into the pedal; levels 1-3 s after
    the blow, in dB, against the struck strings' first 0.5 s (the blow) / against the struck
    strings in the same 1-3 s. "11-21" is the build before c211a25 (c211a25^, built in a
    scratch worktree). It matches the 2026-11-21 figures above: C3 7, C2 14 and F3 10 dB under
    the struck note in the same window. "now" is `PJ_PIANO_SYMBACK=0`. "recip" is the exchange
    made reciprocal everywhere (`PJ_PIANO_BRIDGEIN=1 PJ_PIANO_BRIDGEBASS=1`, today's build).

    | struck, along | 11-21 | now | restored | recip |
    |---|---|---|---|---|
    | C4 pedal: C3 | -18 / -7 | -33 / -26 | -22 / -16 | -25 / -12 |
    | C4 pedal: C2 | -24 / -14 | -42 / -34 | -32 / -26 | -33 / -20 |
    | C4 pedal: F3 | -36 / -25 | -28 / -20 | -20 / -13 | -24 / -12 |
    | C4 pedal: C5 | -37 / -26 | -33 / -25 | -28 / -22 | -32 / -20 |
    | C4 pedal: C#4 (no partial shared) | -51 / -40 | -52 / -45 | -46 / -39 | -50 / -38 |
    | C4 pedal: G6-C8 (the 17 open strings and G6) | -66 / -55 | -49 / -42 | -48 / -41 | -51 / -39 |
    | C3 pedal: C2 | -10 / +2 | -24 / -19 | -13 / -8 | -15 / -4 |
    | C3 pedal: G3 | -19 / -7 | -37 / -31 | -22 / -17 | -24 / -13 |
    | C3 pedal: C4 | -15 / -3 | -20 / -15 | -15 / -10 | -21 / -10 |
    | C5 pedal: F3 | -28 / -10 | -49 / -38 | -34 / -23 | -39 / -22 |
    | C5 pedal: C4 | -39 / -21 | -45 / -34 | -33 / -22 | -40 / -23 |
    | C5 pedal: C6 | -41 / -23 | -32 / -21 | -27 / -15 | -31 / -14 |
    | C3-E3-G3-C4 pedal: all other strings | -12 / +1 | -19 / -13 | -12 / -6 | -15 / -3 |
    | C3-E3-G3-C4 pedal: C2 | -15 / -2 | -27 / -21 | -16 / -11 | -19 / -7 |
    | C4 pedal up: G6-C8 | -73 / -57 | -65 / -57 | -61 / -54 | -67 / -51 |
    | the chord pedal up: G6-C8 | -66 / -54 | -66 / -61 | -62 / -57 | -67 / -54 |

    The three effects asked about, apart: (a) the way-back cut is nearly all of the loss, 5-18 dB
    (most from C3 down). (b) Today's seats change the sympathy by 0-0.3 dB below C6 and lower the
    open strings by 1 dB (`PJ_PIANO_SEAT=0` against 1, both exchanges). (c) `symTop`, the cap on
    the modes of a string ringing only along, is not set on the grand (0: every mode computed)
    nor on the bright piano, upright or honky-tonk. Only the harpsichord sets it (5 kHz). Nothing
    to give back there. Between the 11-21 build and today's reciprocal exchange there is another
    4-12 dB (C2, C3 under C4; F3 under C5). It moves with none of today's knobs (BASSLEN, BLOOM,
    HIDECAY, REAR, TOPBRIDGE, SEAT, LONG, DGRIP: within 0.3 dB; GLIDE=0 +1-5 dB). It comes with
    the concert scale and stretch of c211a25: which partials meet, and how near. It is a tuning
    matter, not the exchange's.
  - **Built.** `PJ_PIANO_SYMBACK` 1: a string ringing only in sympathy takes the bridge's
    motion in full (`Key::symBack` = `inBack`), the exchange reciprocal for it. A struck string
    keeps the cut (`fresh`) until its own sound is `PJ_PIANO_SYMBACKDB` (60) dB under its loudest,
    by the census every 1024 samples. Then it rings along as the others. So a held note's
    audible life is untouched, and only what lies under its last 60 dB loses to the bridge as a
    string never struck does. Under a damper nothing changes (`inBack` there already). Against
    the blow, the restored sympathy is at the reciprocal exchange's level or over it by 0-6 dB,
    because the struck note it rings with sustains longer. Against the struck note in the same
    window it is 1-6 dB under recip (that note is louder, by its approved sustain). The open
    strings with the pedal up gain 3-5 dB, -54..-61 dB under the note. In a hall render of
    held mid notes (pedal up) the whole change is 50 dB under the signal.
  - **Reciprocal everywhere (tried, not taken).** `BRIDGEIN=1 BRIDGEBASS=1` gives the clean
    exchange that weaknesses.md asks for. It takes the approved sustain away: T60 to -20 dB
    of the EDC, pedal up, v80, fundamental / partial 3 / partial 10: C2 22.8 / 21.7 / 14.5 s ->
    22.0 / 9.2 / 7.7; C3 20.5 / 18.7 / 6.6 -> 4.4 / 11.3 / 5.3; C4 15.7 / 8.9 / 2.8 -> 5.0 / 6.4 /
    2.1; C5 10.0 / 3.1 / 1.0 -> 4.6 / 2.8 / 1.0. Neither the seats (they add loss) nor the
    board's own loss (`PJ_PIANO_ETA` 0.5, 0.25: C4's fundamental 5.0 s both, C3's 3.1, 2.1) can
    win it back. The board's coupling at the bridge sets both the sustain and the sympathy.
  - **No "higher" found in physics.** The way back in full is the reciprocal value. More would
    be a larger bridge admittance, which shortens every note, or a gain. The strings behind
    the bridge already ring along: the grand computes every string while awake, damped ones too
    (`PJ_PIANO_ALLSTRINGS`), and their segments behind the bridge have no damper. The aliquot is
    not built. Inside a played chord, the struck strings' exchange with each other keeps the cut.
  - **Sustain (struck notes, T60 s, partials 1 2 3 4 5 6 8 10 12).** Pedal up: identical to
    0.1 s at C2-C6 (only the open strings differ). Pedal down, against now: C2 22.8 22.4 19.9
    21.9 17.7 15.2 12.0 13.9 11.2 (was 22.8 22.0 21.1 21.2 17.8 17.6 12.0 13.4 12.1); C4 18.4
    14.8 8.9 5.9 5.7 4.6 2.2 2.8 2.6 (15.4 15.2 9.0 5.9 5.9 4.8 2.1 2.8 2.6); C5 9.9 5.0 3.1
    2.1 2.0 1.9 1.3 1.1 0.9 (10.0 4.9 3.0 2.2 1.9 1.9 1.1 1.0 0.9). The strings along take and
    give back: some partials up to 20 % longer (C4's fundamental), some shorter (C2's sixth).
  - **The dampers.** Released keys with the pedal up: the same (-30.6 dB 0.1 s on, -72 to -74
    0.3 s on). A pedalled chord let go: -30 dB within 0.1 s as before; the tail from -40 dB is
    2-4 dB higher (-48.5 against -52.2 at 0.3 s). That tail is F1 (MIDI 29): its 3rd, 6th and
    9th partials meet C3, C4 and G4, so it now holds 14 dB more energy, mostly in a component
    its felt takes at ~65 dB/s (the same rate as before). Its damper is unchanged; its string
    rings more.
  - **Tests.** `tools/test.py piano` "a slow release lands softer" reads -2.9 dB, asked under
    -3 (was -4.2). Its measure (the release with the pedal's noise less the same without, over
    3.9-4.4 s) is ringing-dependent, not the thump. The old exchange gives -7.7, -5.9, -4.2,
    -2.9, -3.0, -4.7 for chords at velocity 64, 72, 80, 88, 96, 104 (fails at 88 and 96 too),
    the new -6.5, -4.7, -2.9, -1.5, -1.2, -2.7. The quick release's thump falls with the
    chord's velocity (a fixed momentum), the slow one's "thump" stays at the same level under
    it: it is the felt catching ringing strings differently with and without the push. Left
    failing for the owner, limit unchanged.
  - Stability: `-fuzz 60` seeds 1-3 on the grand and the bright piano, no resets (peaks within
    3 %). 16 bars of ten-note ff chords with the pedal held 31 s: no ringing up, the same level
    curve. Cost: the same (grand, middle C 4 s, one thread, six interleaved runs on a loaded
    machine: medians 7937 / 7918 ns per sample pedal up, 6709 / 6842 down).
  - `PJ_PIANO_SYMBACK=0`: every piano byte-identical to before (cmp: grand, bright, upright,
    honky-tonk, electric grand, harpsichord, dulcimer). The upright, the honky-tonk and the
    electric grand were never cut (`bridgeIn` 1): reciprocal already, unchanged with the knob on.
    Listening: `listen/piano-sym-{passage,staccato,notes}-{now,restored,recip}.wav`. Not heard
    yet. Work: the scratchpad's `piano_sym/w` (sym.py, run*.py, sus.py, damp.py, slowtest.py).
- Sound: the modes' radiation weights for two or three microphone positions (player, in the
  curve of the rim, the hall), then the project's room. Lid as a fixed colouring at first.

## 7. Cost, estimated

| Part | State | Per sample |
|---|---|---|
| Strings, 2 directions | 20 000 oscillators (1250 registers of 16) | rotation + bridge sum: the bulk |
| Lengthwise (stage 2) | about 10 per bass and middle string | products of mode pairs |
| Soundboard | 256 modes + 64–128 tail | small |
| Hammers | up to 10–20 in contact at once | one small solve each |

- From the measured 65–70k modes per thread, and the bass model's 2.4 µs per sample for 512
  string oscillators with a far heavier contact model: **about 30–50 % of one core** with every
  string ringing; less when quiet strings (below −100 dB) are skipped. To be measured.
- If more is wanted (20 kHz, 30 000+ oscillators), split by register over two or three cores:
  strings only meet at the bridge, one sample late.

### 7a. Measured: this CPU against this GPU (2026-11-14)

One benchmark, the same float32 arithmetic on both: string oscillators grouped by 88 keys, each
taking the board's velocity at its bridge point and adding to its key's bridge force; 384 board
modes; feedback closed every sample. No hammers or dampers. CPU: one thread, AVX-512. GPU: RTX
5090 through CUDA, three ways of closing the loop: (A) three kernel launches per sample; (B) one
launch per buffer, one block of 1024 threads; (C) one launch per buffer, many blocks meeting at a
barrier every sample. The machine was busy: load about 17, the GPU at 100 % with other jobs, so
the GPU figures are under contention.

Time for one 64-sample period (budget 1.33 ms), median:

| String oscillators | CPU, one thread | GPU A | GPU B | GPU C (best block count) |
|---|---|---|---|---|
| 21 120 (the piano) | **0.45 ms (34 %)** | 2.09 ms (156 %) | 4.28 ms (321 %) | 1.75 ms (131 %) |
| 84 480 | 1.42 ms (107 %) | 2.17 ms (162 %) | 16.6 ms | 4.3 ms (324 %) |
| 337 920 | 3.92 ms (294 %) | 5.5 ms (412 %) | 63 ms | 3.1 ms (232 %) |
| 1 351 680 | 25.6 ms | 6.3 ms (472 %) | 269 ms | 6.6 ms (494 %) |

- The CPU plays the piano's size in a third of a core, steadily (95 % of periods within 0.46 ms).
- The GPU does not reach real time at any size while the loop is closed every sample: each
  sample costs it about 30 µs (the launches, or the barrier) against a budget of 20.8 µs. Buffers
  of 256 change nothing: the cost is per sample.
- The GPU overtakes one CPU thread only near 340 000 oscillators, sixteen times the piano, and is
  still 2–5 times too slow there.
- Not measured: a GPU with the bridge's feedback delayed by a whole buffer (the published
  494 000 modes at 256 samples are of that kind). That is another instrument: the strings would
  hear the board 1–5 ms late.

## 8. Plan

1. One key, three strings, two directions, hammer, a single-resonance bridge: check the attack
   spectrum against velocity, the double decay, the beating.
2. The soundboard's 256 modes from an offline plate model (ribs, bridges, rim), and the tail;
   check the bridge impedance against the measured 1000 kg/s and its fall.
3. All 88 keys always running; dampers and pedals; `-inst grand-piano` on the controller.
4. Fit string damping, hammer hardness per key and unison mistuning to the solo piano recordings
   in `~/Music` (Beethoven, Schubert, Debussy tracks): parameters only, as for the bass.
5. Lengthwise motion, duplex lengths, action noise, lid.

Open choices for the user: the frequency limit of the strings (10 kHz proposed; 16 or 20 kHz
costs 1.3–1.6 times), and whether the board should be changeable at run time (then the grid).

## 9. Sources

- B. Bank, S. Zambon, F. Fontana, "A Modal-Based Real-Time Piano Synthesizer", IEEE TASLP 18(4),
  2010. https://home.mit.bme.hu/~bank/publist/taslp10.pdf
- K. Ege, X. Boutillon, "Synthetic description of the piano soundboard mechanical mobility",
  ISMA 2010. https://arxiv.org/pdf/1210.5688
- X. Boutillon, K. Ege, "Vibroacoustics of the piano soundboard", J. Sound Vib. 332, 2013.
  https://arxiv.org/abs/1305.3057
- J. Chabassier, A. Chaigne, P. Joly, "Modeling and simulation of a grand piano", JASA 134, 2013;
  INRIA report RR-8181. https://inria.hal.science/hal-00768234
- "Evaluating CPU, GPU, and FPGA performance in the context of modal reverberation", Frontiers
  in Signal Processing, 2025.
  https://www.frontiersin.org/journals/signal-processing/articles/10.3389/frsip.2025.1522604/full
- H. Renney, B. Mitchell, T. Mitchell, "There and Back Again: The Practicality of GPU Accelerated
  Digital Audio", NIME 2020. https://nime.org/proc/nime2020_39/
- KTH "Five lectures on the acoustics of the piano" (Askenfelt, Hall, Conklin).
  https://www.speech.kth.se/music/5_lectures/
- D. Russell, "The piano hammer as a nonlinear spring".
  https://www.acs.psu.edu/drussell/piano/nonlinearhammer.html
- Piano physics at Purdue (Giordano). https://www.physics.purdue.edu/piano/piano.html

## 10. As built (first version, 2026-11-14)

Files: `src/piano.h/.cc` (the model), `src/pianoinst.h/.cc` (instrument and player),
`tools/pianoboard.py` -> `src/pianoboard_data.h` (the soundboard).

- **Strings:** 243, modes to 10 kHz (bass) .. 20 kHz (from C5), in registers of 16: 12 288 per
  direction, two directions. Scale (lengths, diameters, tensions) from a rounded concert-grand
  table **[memory]**, B from the wire: 1.2e-4 (A0), 3.2e-4 (C4), 2.0e-2 (C8). Tuned by partials:
  -6 c at A0, +30 c at C8 (a real D: about -22 and +46 **[web, unverified]**: the bass stretch is
  too small).
- **Bridge:** the string's end rides on the board. The exchange is done in two exact halves per
  sample (the bridge's displacement shifts the string's modes; the modes' change of momentum is
  the board's): energy is neither made nor lost by it. A first version with the board's
  acceleration fed back as a force was unstable.
- **Soundboard:** 2.5 cm grid turned to the grain, 1.86 m^2, 10.8 kg with 17 ribs and the two
  bridges as beams along their own lines; lowest resonances 69, 110, 153 Hz; 256 resonances
  reach 2.3 kHz (one per 6.7 Hz: denser than section 4 expected), 96 broad ones to 10 kHz.
  Impedance on the long bridge 1300-3200 kg/s between 300 Hz and 2.5 kHz, 1000-1700 above
  (measured on real bridges: 1000-2000).
- **Hammers:** 10.5 g to 4.5 g; felt K and p from Chaigne & Askenfelt's three notes **[memory]**,
  hysteresis as a rate term (not Stulov's); solved implicitly each sample. Contact: 3.7 ms (C1),
  1.8 ms (C4), 0.5 ms (C8) at 2 m/s (literature: 4 ms to under 1 ms).
- **Sound:** the board in 48 patches of 20 cm, each a source in a wall, heard by two
  microphones 65 cm over the strings after its own delay; above 700 Hz each resonance's
  radiation is brought up to full (above the coincidence the patches are too coarse).
- **Decay at 2 m/s** (time to fall 20 / 60 dB): C1 4.6 s / over 30 s; C3 2.6 / 13 s; C4 2.6 /
  12 s; C5 1.9 / 7 s; C6 0.9 / 4.6 s; C7 0.4 / 2.1 s; C8 0.4 / 1.4 s. A quick first fall, then a
  slow aftersound, on every note.
- **Cost (CPU time):** one note 1.5 us per sample (7 % of a core); pedal down, all 243 strings,
  5.8 us (28 %).

Open:
- Nothing is fitted to a recording yet (step 4 of the plan): string losses, felt hardness per
  key, unison mistuning and the balance between registers are first guesses.
- The top two octaves are weak: C7 and above read about 15 dB under the middle (loudness
  over one second), C6 about 5 dB. Part of it is real (short notes, the hammer on the string
  for two periods), how much is not known.
- The bass is dull (A0's spectral centre near 250 Hz) and its tuning stretch small.
- Not built: lengthwise string motion (the bass's ring), duplex lengths, the air under the lid
  and the lid itself, the frame, the hammer's and key's noise, the left and middle pedals,
  half-pedalling.
- The strings' static pull on the bridge (T / L per string) is left out of the board.

## 11. Fitted to two recorded grands (2026-11-15)

Step 4 of the plan. Two solo piano tracks from the user's own CDs, both judged good pianos
by ear (a Beethoven track: the reference; a Debussy track: "a little darker"). Parameters only:
nothing of the recordings is in the repository or in the sound.

**Method** (`tools/pianofit.py`): no score. The tool finds note onsets, and at each onset
followed by 0.3 s or more without another, takes what the spectrum gained and matches it to a
stiff string's series n f0 sqrt(1 + B n^2). A note is kept if one key (or two) explains 80 % of
the gain with its low partials in a row. Per partial it measures frequency, level and decay
over the clear time. 267 notes (Beethoven) and 107 (Debussy) passed, A0 to G#5; nothing above
(the music's clean notes end there). The clear time is short (median 0.55 s), so the decays are
early decays; the model's notes were measured by the same code over the same 0.55 s. Tables
are medians per register of six keys; they are noisy (other notes sound on), and a quantity
was only fitted where both pianos and neighbouring registers agree. A transcription network
(downloaded) would have given keys and velocities directly; running it was not permitted in
this session, so loudness is only known as each track's own quiet / middle / loud thirds,
set against hammer speeds 0.6 / 1.5 / 3.5 m/s.

**What was fitted, and to what:**

| What | First version | Now | Recorded |
| --- | --- | --- | --- |
| Stiffness B, keys 13-20 (wound) | 9e-5 .. 1e-4 | 4.5e-5 .. 5.5e-5 | 3.7e-5 .. 5e-5 |
| B, keys 21-30 (lowest plain) | 9e-5 .. 1.5e-4 | 6e-5 .. 1.2e-4 | 7e-5 .. 9.5e-5 |
| B, C4 / A4-region / G5 | 3.2e-4 / 8e-4 / 1.3e-3 | 2.9e-4 / 7e-4 / 1.3e-3 | 2.5-3.4e-4 / 6.5e-4-1.2e-3 / 1.3-1.5e-3 |
| Tuning, bass and tenor against the middle | -1 .. -7 c | -3 .. -6 c | -4 .. -6 c |
| Decay of partials at 2-4 kHz, keys 31-48 | 6-13 dB/s (over 1.5 s) | 22-29 dB/s | 23-37 dB/s |
| Decay at 4-8 kHz, keys 43-60 | 15-20 dB/s (over 1.5 s) | 37-45 dB/s | 34-41 dB/s (Debussy 23) |
| Decay below 500 Hz, keys 37-48 | 24-33 dB/s (before the taller bridge) | 9-16 dB/s | 11-23 dB/s |
| 2-4 kHz share of a middle-loud note, keys 49-60 | -19 dB | -25 .. -28 dB | -28 .. -42 dB |

- **Stiffness** follows one law from the lowest plain string up (doubling every 8.2 keys:
  7.5e-5 at key 24); the plain strings' lengths now follow from it and the wire: 1.90 m at
  key 21 (a 274 cm concert grand's is about 1.87 m **[memory]**), 0.695 m at C4, 53 mm at C8. The wound
  bass has the least near key 13 (4.5e-5); below key 7 the recordings give too few partials
  to say, and 8e-5 at A0 is a guess.
- **Tuning:** an equal-tempered octave D#4-D5, 2:1 octaves going up, 6:3 going down (was 4:2,
  6:3 only in the low bass). With the fitted stiffness this gives the recorded pianos' curve.
- **String loss:** a term rising with frequency, 3.5e-4 /s per Hz (a Q of 9000 for the wire),
  and the f^2 term lowered to 3e-8.
- **Unisons:** 0.08 c apart at the bottom falling to 0.03 c at the top (was 0.35 .. 1.1 c).
  Wider unisons make the upper partials beat away within the half second: with the old
  spread the model's 1-4 kHz partials fell at 40-60 dB/s against the recorded 17-30.
- **Hammers:** the felt's stiffness from the middle up three to ten times softer than
  Chaigne & Askenfelt's C4 and C7 (1.3e9 at key 30, 1.7e9 at key 49, 2.5e10 at key 64; theirs
  kept in the bass and at keys 76-88, where there is nothing to fit to). Contact at 2 m/s:
  3.6 ms (C1), 2.0 (C4), 1.7 (C5), 1.2 (C6), 0.7 (C7), 0.5 ms (C8).
- **Bridge above 2.3 kHz:** rising with frequency as a mass (2500 kg/s x f / 2.3 kHz; was
  2000 falling). The upper keys' 4-8 kHz partials decayed twice too fast, and by more the
  higher the key: the mark of the bridge, not of the wire.
- **Bridge and ribs taller** (bridge 36 x 42 mm, ribs 25 mm; were 35 x 35 and 22): the low
  partials of the middle died twice too fast.

**Found on the way** (the model, not numbers):

- **The damped strings load the board.** 200 strings rest damped on the bridges; from the
  bridge each looks like a line that swallows what is sent down it (impedance
  -i Zc cot(kL) with the damper's loss). Each board resonance is damped and raised by them
  (on the first board the lowest went from 69.5 to 79 Hz, and the loss factors of the next
  ones from 0.03 to 0.05-0.085). Without it a key whose
  fundamental met a board resonance lost it at once (A2 did). A lifted damper takes its
  key's load off. Each resonance also has its loss to the air now (0.005-0.02).
- **Bridge placement.** The long bridge stood too far from the front edge in the treble
  (0.04 + 0.93 L): each key from C#5 to C6 then sat half a bending wave from the edge at its
  own fundamental, a dead spot that made that octave 5 dB weak. Now the string starts at the
  agraffe 7 cm before the board's edge; the bar runs 8 cm past its last string; the board is
  2.12 m long (1.98 m^2, 12.8 kg) so that the 1.90 m strings end 29 cm before the tail.
  Key-to-key unevenness (rms off the neighbours' mean, both microphones' power): 2.7 -> 1.7 dB.
- **The broad resonances above 2.3 kHz** are as broad as the seven or so real ones each
  stands for (loss factor 0.08), radiating the same share: single notes of the top octave no
  longer find gaps between them (one key had been 10 dB down).
- **Full radiation from 700 Hz** (rising from 350; was 1400 from 700).
- **Dampers slower** (a released middle note gone in about 0.15 s, was 0.05 s; **[memory]**,
  not measured): see repeated notes below.

**Repeated notes.** A key struck again meets what is left on its strings: the felt is pushed
by the string's own motion, and the new wave adds to some partials and cancels others. C4 at
2 m/s every 0.17 s: with the dampers up, partials 3-8 differ by 2-7 dB between blows; with
the key released 40 ms before each blow, by up to 2 dB (with the old dampers: 0.0-0.2 dB,
every blow the same). `listen/piano_repeat.wav`.

**As it stands** (2 m/s, time to fall 20 / 60 dB): C1 3.5 s / over 14 s; C2 3.2 / over 14;
C3 1.9 / 8.0; C4 1.4 / 4.7; C5 2.1 / 6.3; C6 1.0 / 2.8; C7 0.5 / 1.6; C8 0.15 / 0.85 s. One
recorded C#4 held 4 s fell 20 dB in 1.5 s and 35 dB in 3 s, without a knee: as the model.
Cost unchanged: 8 % of a core for one note, 29 % with the pedal down.

**The felt, soft outside and hard inside** (by ear, after the fit). With the fitted softness
at every force a loud note in the low middle and up kept its sound in the first two partials
(the third 10-17 dB down): hollow, "like a clarinet", and dull where a loud piano should
blaze; the bass was fine. A power law as soft as fitted stays soft however hard it is hit.
Now the felt is as fitted at a gentle blow's force (2 N a string) and its exponent is 2
higher from there (`PJ_PIANO_COLOUR`, `PJ_PIANO_PIVOT`): about twice as stiff at a middling
blow, five times at a hard one. The share of a note's sound above 2 kHz at 0.6 / 1.5 / 3.5 m/s:
keys 19-30 -46 / -21 / -19 dB (was -50 / -29 / -22); keys 43-54 -37 / -20 / -16 dB (was
-46 / -27 / -20). This is brighter than the recordings' middle and loud thirds from A4 up
(2-4 kHz: -15 dB against their -29 .. -36): the ear's choice over the fit there.

**The microphones** (the user's idea): two pressure-gradient (figure-of-eight) microphones
close together 65 cm over the strings, one turned 45 degrees to the bass side, one to the
treble side, instead of two all-round ones 80 cm apart. Each hears a patch of the board by
the cosine of its angle off the microphone's axis (behind 90 degrees: inverted). A partial
now sits in the stereo picture by where the board moves with it (left against right differs
by up to 20 dB from partial to partial of one note, some in opposite sign), and the two
channels together are one such microphone looking down: the old pair's sum had gaps from the
two distances (middle C's third and fifth partials 25-32 dB down in mono). The sound comes
from the board only, patch by patch; the strings do not radiate themselves (in a real piano
hardly either), and the hammer's and key's own knock is still not modelled.

**The sideways swing, heard** (by ear: the tone was "clarinety" in every register, also
the bass). With unisons this pure a note was one steady tone falling in a straight line: no
inner movement, like a wind instrument; the single-string bass always was. The model's
sideways swing did not help: both swings pushed one bridge motion at one pitch, so they
settled at once into the mix that moves the bridge and the mix that does not, and the long
part was silent (raising its strength changed nothing above -80 dB). Now the sideways swing
is tuned 0.5-1.5 c apart from the vertical (`PJ_PIANO_SIDETUNE`: a real bridge gives
differently the two ways), the blow sets the string swinging further off the vertical
(0.4, was 0.055), and the bridge takes 0.4 of the sideways swing (was 0.2). A note now falls
quickly, then slowly, the two parts drifting against each other: middle C's fundamental
bends 30 dB down and wavers from there; 60 dB down after 7.8 s (was 4.7 s; C3 9 s, C5
5.8 s, C6 3.5 s, C7 1.9 s). The first half second, which the recordings fix, is unchanged
(2-4 kHz: 19-30 dB/s; 4-8 kHz: 27-43 dB/s).

**Evenness, and the upper register at a hard blow** (by ear: "could be more beautiful").
The spectra there were in order; what was not: one key 4 dB over its neighbours, another 14 dB
under, some dying three times faster than the next (a note there is nearly all fundamental,
so it takes whatever the board and the microphones do at that one frequency). Three changes:
- the felt's extra hardening tapers from 2 at key 40 to 0.8 from key 64 up (little difference
  to the partials: there a hard blow's contact is set by the hammer's mass);
- the plate's resonances from 250 Hz up are made up to three times broader (at 1 kHz and
  above), radiating the same share: a stand-in for the denser, broader resonances of a real
  board, whose bridge mobility is smooth there; the low ones stay as computed;
- the microphones stand 50 cm from the keyboard's end of the board (were 75): the treble
  bridge is within 20 cm of that end, and from further along the board its sound arrived by
  paths that cancelled at some notes.
Level of the first 0.3 s at 4 m/s, rms off the neighbours' mean: keys 1-44 0.9 dB (was 0.9),
45-66 1.0 dB (was 2.4), 67-88 1.7 dB (was 2.8); the largest step between neighbours 4.3 dB
(was 9.4). The top octave is 6-10 dB under the middle (was 10-20).

**A third recording** (a Schubert track, 8 minutes; added after the fit as a check, nothing
changed for it): 357 notes measured, the most of the three. Stiffness and tuning as the
other two (B 4.0e-5 at keys 7-12, 2.0e-4 at 31-36, 4.7e-4 at 43-48; -5 .. -7 c in the bass,
+1 c at keys 55-60). Decays as fitted (2-4 kHz: 21-33 dB/s; 4-8 kHz in the middle 45-48 dB/s,
faster than the Beethoven's 30-41: the model's 31-37 lies between the three). In brightness
it sits with the Debussy: 2-4 kHz at -38 .. -42 dB of a middle-loud note through the bass and
middle, where the Beethoven has -22 .. -31 and the model -27 .. -35: the model is voiced
like the brightest of the three.

One doubt the third recording raised: at keys 49-54 both the Beethoven and the Schubert read
B = 1.2e-3, nearly three times the 4.2-4.7e-4 six keys lower and off the law (7.4e-4); the
Debussy reads 6.5e-4. Four times the stiffness an octave lower is what a note read an octave
too high would give (its even partials only), so those two readings are probably the
finder's octave mistakes, and the law is kept.

Still open:
- The treble (keys 49-60) is still brighter than both recordings in its 1-4 kHz partials (by
  2-15 dB), and softer felt alone does not close it; nothing is known above G#5.
- The fundamentals of F2-G#2 (the low end of the long bridge) are weak (20 dB under the
  second partial).
- The slow aftersound: with unisons this pure a note falls in one straight line; the
  recordings' clear stretches are too short to show whether theirs do.
- Loudness of single notes in the recordings (hammer speed) is not known; a transcription
  would give it.
- As before: lengthwise string motion, duplex lengths, lid and air under it, frame, action
  noise, the other pedals.

**The second partial in the middle** (the user: "there could be in the middle octaves a bit
more of the 2nd partial"). Measured on keys 35–48 (G3–G#4) against the first partial, the model's
second stood about where the recordings' does (median −3 dB in both), but its third to sixth
stood some 8 dB over the recordings', so the second was outshone. What moves the second alone
is little: the hammer's width, the pivot, the board's loss and the strings' load each under
1 dB. Moving the microphone pair 15 cm towards the bass side gave +2.4 dB but brought back the
upper register's unevenness (1.4 → 2.1 dB, largest step 4.3 → 8.5 dB), so they stay. Kept:
- the board radiates fully from 500 Hz, rising from 250 (was 700 from 350): the band of these
  keys' second partials;
- the microphones three quarters figure-of-eight, a quarter all round (`PJ_PIANO_MICPATTERN`
  0.75, was 1).
Together the second partial gains 1.3–1.7 dB on the first and as much on the third, at every
speed; the evenness is as before (0.9–1.0 and 1.5 dB, largest step 4.8 dB); the level rose
1.5 dB (trim 12.0). Cost 9 % of a core for one note, 34 % with the pedal down. The stronger
lever, left alone, is a softer felt in the middle: it takes the third and higher down by more.

**Later the same day, two more remarks of the user's.**
- "My 183 cm grand rings quite a bit longer ... could it be that it damps energy too quickly?"
  Yes. Held notes at 2 m/s fell 40 dB in 5.2 s at C4 (60 dB in 9 s), 4.3 s at C5, 8.5 s at C3:
  after the first seconds the fall was about 6 dB/s where a grand's aftersound falls 2–3. The
  fit had only the first 0.55 s of the recordings' notes, which the bridge sets; the wire's own
  loss, which sets the aftersound, was never pinned by it. Now `PJ_PIANO_LOSS` 0.05 (was 0.12)
  and `PJ_PIANO_LOSS2` 2e-4 from key 40 up (was 3.5e-4; the wound bass keeps 3.5e-4 at key 16
  and below, `PJ_PIANO_LOSS2BASS`: with less, C1's upper partials outlast its fundamental).
  To −40 dB now: C1 17 s (was 11), C2 10 (9), C3 11 (8.5), C4 12 (5), C5 6 (4), C6 2.6 (2.5);
  to −60 dB: C5 12 s (6), C6 8 (4), C7 4 (2), C4 and below over 20 s. The first half second
  falls 4.9 dB at C4 (was 5.7). `listen/piano_ring.wav`: C2, C4, C6 and a chord held.
- "The microphones could include more 'differential' resonances from the sound board, to make
  it sound more spatial." The pattern is back to a pure figure-of-eight (0.75 had narrowed the
  picture: the difference of the channels 1.5–4 dB lower against their sum in the lower five
  octaves), and the pair is turned 60° to either side (was 45°): the difference signal 1.7 dB
  higher against the sum than at 45°, the evenness as before (0.8 and 1.4 dB, largest step
  4.6 dB). 75° gives 3.5 dB but empties the sum. Of the second partial's gain the board's part
  stays: +1.4 dB at 1.5 m/s on keys 35–48. Trim 13.9. Cost 8 % and 30 %.

**Three more of the user's remarks, the same afternoon.**
- "The grand piano could use a bit more reverb, perhaps 5 dB." The grand's sound goes into the
  room 5 dB stronger than the others' (`PJ_PIANO_REVERB`, `src/ensemble.cc`); its direct sound
  and first reflections are unchanged. In the hall the reverberant field stands 6 dB under the
  rest of the piano's sound (was 11). Later: "perhaps 4 dB less reverb for the piano": the send is now
  1 dB (10 dB under).
- "Perhaps a bit too much odd partials." Found in the octave below middle C, and it was the
  board, not the hammer. Re-measured on the recordings with the transcribed notes (the
  network's keys; `py/tr3.py` in the scratchpad), partials 1–5 of A2–G#3 read −6, 0, −7, −11,
  −14 dB; the model's −14, −1, 0, −14, −16: its first partial 8 dB weak and its third the
  strongest. (The earlier finder had also taken some notes here an octave low, which made the
  recordings look even less odd than they are: −8.9 dB odd against even where the transcribed
  notes give −5.7.) Microphone place, pattern, string load, board loss, felt: each under 2 dB.
  The cause: the patches carry only 0.27 of a full radiation below 300 Hz, and the ramp that
  makes it up began at 250 Hz. Now `RAD_FROM, RAD_FULL = 50, 120`: partials 1–5 there −6, 0,
  −2, −14, −19; odd against even −1.8 dB (was −0.7); an octave higher −7.4 (the recordings
  −5.8 to −8). The second partial above middle C gained another 3 dB by it. The bass and the
  middle are 4–5 dB louder against the top two octaves than before (trim 9.5); C1 and C2 now
  read clear (0.89, 0.97) and at pitch. Still open: the third partial below middle C is 5 dB
  over the recordings', and A1–G#2 has partials 3–7 some 10 dB over them (the recordings are
  soft playing there).
- "At the lowest velocity it should be only the fundamental and perhaps some of the 2nd
  partial ... and this should ramp into the spectral richness through a complex path that
  would have bends." Measured first: from C4 down the low partials hardly moved with velocity
  at all (C4's second from −10 to −6 dB, C3 nothing), since the single power law is a straight
  line in the logarithm. Now the felt has a nap (`PianoKey::nap`, `napK`): a loose outer layer,
  0.9 mm at C4 and below (0.6 at first), a spring of 1200 N/m a string at C4 that stiffens without limit as it
  is pressed flat, lying on the felt proper (two springs in a row, solved for the force). The
  softest blows never get through it: a long gentle push. From about velocity 20 to 50 it is
  flat within the blow and the felt under it takes over: the bend. Thinner and firmer up the
  keyboard (halving twice an octave above C4, stiffness x 5.7 an octave), softer below
  (`PJ_PIANO_NAP`, `NAPK`, `NAPTHIN`, `NAPSLOPE`, `NAPSLOPEBASS`).
  C4, partials 2 and 3 against the first: velocity 1 −27, −26 dB; 20 −23, −30; 40 −12, −16;
  65 −8, −10; 127 −7, −7. C3: −5, −16; −1, −4 (20); +1, +2 (40). C5: −29, −37; −24, −46;
  −15, −27; −10, −17; −6, −13. The softest notes are 6 dB quieter than before. C3 keeps a
  second partial 5 dB under the first at the softest: a contact long enough to take it out
  would be longer than the hammer stays on the string. `listen/piano_velocity.wav`.
  The listening files are now rendered in the hall (the program's usual room), not the studio.
- "The low velocity highest octave or 1.5 octaves can be darker, less of even the 2nd
  partial." From key 76 up the fitted felt is hard (K 1e12 and more) on a light hammer, and
  soft notes there kept a second partial 23–30 dB under the first. A thicker nap does not
  help (a contact longer than the note's period takes the fundamental away as well). Instead,
  rising over keys 68–76 and full above: the felt at a gentle blow 0.3 times as stiff
  (`PJ_PIANO_KHIGH`) and its exponent 2 higher above the pivot (`PJ_PIANO_COLOURHIGH`).
  Second partial against the first at velocities 1, 15, 30, C7: −45, −33, −30 dB (was −26,
  −26, −23); D#7: −50, −39, −28 (−32, −30, −23); C8: −76, −63, −44 (−32, −47, −45); from
  velocity 60 up as before (−21 to −11), and the notes' levels within 2 dB of before at
  every velocity.

## 13. The wound strings' hammers softer (2026-11-28)

The owner: "the bass hammers on grand piano that are on copper wired strings, they need to be a bit
softer"; then: "perhaps the felt could harden a bit when hit with high velocity but be softer at
lower velocities -- think of it as the felt fibers jamming together". In `grandDesign`
(src/piano.cc), keys 1-20 (A0-E2), fading out by key 25 (A2):
- the felt × `PJ_PIANO_KWOUND` (0.6);
- its fibres jam from a force × `PJ_PIANO_PIVOTWOUND` (12; the felt's pivot, 2 N elsewhere), and
  more steeply from there: the hardening × `PJ_PIANO_COLOURWOUND` (2.0).

A bass note's hardness lies above 1.5 kHz (A0's partials 5-16 are under 450 Hz). There, against
before (attack 0-150 ms; the body to 1 s alike):

| | v40 | v80 | v115 |
|---|---|---|---|
| A0 | −7.8 | −3.7 | −2.3 |
| E1 | −9.6 | −2.9 | −1.5 |
| A1 | −6.6 | −2.9 | −1.5 |
| E2 | −9.4 | −3.0 | −1.7 |
| F2 | −4.1 | −1.9 | −1.1 |

The level within 0.8 dB; A2 up unchanged.

- The first version (felt × 0.6, hardening × 0.7, the pivot as elsewhere): v40 −4 to −8, v80 −2
  to −4, v115 −1.5 to −3: softer at every blow alike. Listening: `listen/piano-wound-flat-listen.wav`
  against `piano-wound-jam-listen.wav` (now) and `piano-wound-before-listen.wav`.
- A steeper hardening alone undoes it at every velocity: even a v40 blow on the bass's 10 g heads
  is past the 2 N pivot. Hence the later jamming (× 12); further (× 16, hardening × 2.4) changes
  under 0.3 dB.
- Before that: × 0.75 and × 0.85 gave −1 to −2 dB at mezzo-forte, too little. The nap (which holds
  the middle's overtones back) jumps over the wound keys: × 1.25 deeper gave −21 dB at E2 v40, −0.4
  at v115.
- Work: research/gm_compare/work/woundham (notes.mid, passage.mid, an2.py).

## 14. The strings' seats: a thick wire's turning at its ends (2026-12-04)

The owner, after listening: "it feels like middle frequencies (overtones 3 and above) decay a little too
slow in mid register, they could decay 10 % faster or something like that, perhaps some slight
non-ideality how the ends of the strings connect to piano could improve on this?", and then: "the
frequency-related loss could for example relate to the thickness of the string -- a thick string tries
to stay straight, this is easier for a low frequency wave than for a higher partial".

**What the string's ends were.** Each mode lost energy by the wire's own loss (`loss + b2 f + b3 f^2`,
fitted to the recordings in 11; b3 a constant 3e-8, not tied to the wire's gauge; the drawn `hiDecay`
x1.5 above ~1 kHz from the mid-bass up) and by the bridge, the board's resonances moving under the
string's end (half of that motion given back, `PJ_PIANO_BRIDGEIN`). The far end (agraffe or capo bar)
was rigid, both ends ideal hinges: a stiff wire's ends cost nothing.

**The mechanism.** A wire of bending stiffness EI = E pi d^4 / 64 is held at a seat (the agraffe's or
capo's bearing edge, the bridge cap and its pins) nearly clamped: it leaves the seat straight, and
within sqrt(EI / T) of it (~3.6 mm at C4) bends into the speaking length's slope. The seat then carries
a moment of sqrt(EI T) per radian of that slope (Fletcher 1964's clamped stiff string). If the seat
gives a little to that turning, with a loss in the contact (the wire's friction on the cap and pin, the
wood or brass under it: a spring K with a viscous part, its loss rising to a corner f_c and holding
from there), each cycle does work against it. Per mode:

    sigma = EI / L x (1 / K) x w x (f / f_c) / (1 + (f / f_c)^2)      (1/s, both seats together)

with EI = B T L^2 / pi^2 from the model's own stiffness: the thickness sets the amount (d^4), the
length dilutes it (the seats are a smaller share of a long string), and it rises as f^2 below f_c and
as f above: a thick wire's high partials lose the most, its fundamental almost nothing. In the plain
strings d falls from 1.1 mm (C3) to 0.8 mm (C7) and L from 1.26 m to 0.095 m: EI / L 0.011 (C3),
0.015 (C4), 0.020 (C5), 0.029 (C6), 0.044 (C7). The wound bass's EI is its core's (1.05-1.4 mm),
its L long, its partials low: it takes almost nothing. From C#5 up the speaking length begins at the
capo bar, a V cast in the plate: stiffer than an agraffe, its share taken as none, the bridge's seat
alone (x 0.5). (A concert grand's capo section is taken as from about C#5 **[memory]**: a knob.)

The reactive part, the seat's give lowering the clamped wire's partials by about (2 / pi) sqrt(B)
sqrt(EI T) / K, is ~0.1 c and nearly alike for every partial: it is the tuner's (the pitch and B as
tuned and measured include the seats), so only the loss is built.

Values: 1 / K = 1.8e-3 rad / N m for the two seats (K ~ 550 N m / rad, ~200 times the wire's own
sqrt(EI T) = 2.7 at C4: the clamped limit holds), f_c 2500 Hz (`PJ_PIANO_SEAT`, `PJ_PIANO_SEATHZ`,
`PJ_PIANO_SEATCAPO` 73, `PJ_PIANO_SEATCAPOX` 0.5). At C4's third partial the seats lose what an end
admittance of ~1e-4 of the string's own (Z0 Re Y) would, against the bridge's 1e-3 and more: a slight
non-ideality.

**Measured** (dry, held 8 s, velocity 80; T60 from each partial's energy decay curve to -20 dB, before
-> after; partial 8 at C4 and C5 lies at the hammer's node):

| | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 9 | 10 | 11 | 12 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| C2 | 23.1 -> 23.1 | 22.1 -> 22.0 | 22.0 | 22.0 | 18.3 -> 18.2 | 17.3 -> 17.2 | 15.4 -> 15.3 | 15.9 -> 15.5 | 14.8 -> 14.5 | 12.8 -> 12.4 | 12.6 -> 12.2 |
| C3 | 20.7 | 16.1 | 18.9 -> 18.8 | 17.2 -> 16.7 | 13.9 -> 13.1 | 12.1 -> 11.5 | 10.4 -> 10.0 | 8.2 -> 7.6 | 7.2 -> 6.7 | 6.5 -> 6.0 | 5.6 -> 5.3 |
| C4 | 15.8 -> 15.7 | 13.9 -> 13.6 | 9.4 -> 9.1 | 6.5 -> 6.2 | 6.9 -> 6.1 | 5.8 -> 5.1 | 4.9 -> 4.3 | 3.4 -> 3.0 | 3.2 -> 2.8 | 3.3 -> 2.8 | 3.1 -> 2.7 |
| C5 | 10.6 -> 10.1 | 5.2 -> 5.0 | 3.3 -> 3.1 | 2.4 -> 2.3 | 2.0 -> 1.9 | 2.2 -> 2.0 | 1.7 -> 1.5 | 1.3 -> 1.1 | 1.1 -> 1.0 | 1.0 | 1.0 -> 0.9 |
| C7 | 1.1 -> 1.0 | 0.5 | 0.8 -> 0.7 | 0.7 | 0.6 | 0.5 | 0.4 | 0.3 | | | |

The decay rates' ratios, C3-C6 at velocities 40 and 80: partials 1-2 x1.00-1.04 (C5 v40's
fundamental 1.08), partial 3 x1.01-1.12, 5-12 x1.05-1.19 (C4, G4, C5: 1.09-1.19); the bass (C2)
x1.00-1.04, the top (C7) 1.00-1.18 on fast-dying partials. The aftersound (the curve from -20 to -40 dB,
where the sideways swing, loosely held by the bridge, carries the note) moves more: C4 partials 4-12
x1.14-1.47, C5 x1.06-1.73, the fundamentals x0.98-1.06 (C6 x1.06, C7 x1.18). Partial frequencies
within 0.1 c (C2-C5, partials 1-12), the pitch as -note reads it unchanged C3-C7, the fitted B within
0.6 % (C2-C6). Level: the first 0.5 s within 0.1 dB everywhere; 2-5 s after the blow C3 -0.1, C4 -0.15,
G4 -0.5, C5 -0.6, G5 -0.85, C6 -1.4, C7 -5.4 dB (there already 60 dB down); 5-8 s C4 -0.2, C5 -1.0,
C6 -2.8. No level table refitted. The cost: none per sample (the loss is folded into each mode's
decay at build).

The upright and the honky-tonk take it with the grand's later work (`PJ_UP_GRANDWORK`, section 8 of
GrandPiano.md): a wire's seats are the wire's, whatever board it stands on; the bright piano (the
semi-concert grand) takes it with the grand's voicing. `PJ_PIANO_SEAT=0`: every piano byte-identical
to before (cmp: held notes, chords, a phrase on the grand, bright, upright, honky-tonk).

Listening: `listen/piano-seat-{notes,chords,phrase}-{before,after}.wav`. Not heard yet. Work:
the scratchpad's `piano_decay/w` (decay.py, table.py).

The seats and the sympathy (2026-12-04, section 6, "The sympathy restored"): the seats change the strings'
sympathy by 0-0.3 dB below C6 and lower the open strings' by 1 dB, either exchange. The sympathy
lost since 2026-11-23 was the bridge's way back, not the strings' ends. It is given back by
`PJ_PIANO_SYMBACK` for the strings ringing only along. The seats keep their share of every
partial's decay, struck or along.

## 15. The middle hammers harder, D3 to A4 (2026-12-04)

The owner: "the grand-piano hammers somewhere around D3 to A4 are likely too soft ... 'plastic' like, leaky, and not
enough substance ... let's try a bit harder hammers first". Full account, table and listening in GrandPiano.md 9.

- **The sag.** Section 11's felt (K 1.3e9 at key 30, 1.7e9 at key 49, 2.5e10 at key 64) with p rising over it,
  after the build's colour: the compression a 10 N push takes is 0.32 mm at D3, 0.40 at C4, 0.58 at A4, 0.50 at E5,
  0.41 at C6. A measured set does not sag: Stulov's fit to a whole set of unvoiced Abel hammers (Kartofelev and
  Stulov 2010: Q0 = 183 e^(0.045 n) N/mm^p, p = 3.7 + 0.015 n, n the key) gives 0.36, 0.33, 0.32, 0.30, 0.29 mm
  there; Chaigne and Askenfelt's C4 (4.5e9, p 2.5) is 3x section 11's. Over this lies the nap (1.4 mm to C4).
- **What moves the middle's blow.** At velocity 80 the contact (C4 2.85 ms, A4 1.58) hardly answers to the felt
  (K x4: -3.5 %): it is the strings' (three strings, Z ~2 kg/s each side, against 8.8 g: ~0.7 ms) and the nap's.
  The hereditary relaxation's depth and time (`PJ_PIANO_RELAX`, `_RELAXT`) move it under 1 dB: not the "leak".
  The nap's depth moves everything (x0.5: contact -15 %, partials 5-15 +1.4..+3.8 dB at velocity 80, +16..+26 at 40).
  The nap's stiffness raised with the felt (the whole head x a at every depth) made mezzo-forte duller: the nap then
  packs over a wider force, rounding the step where the felt takes over.
- **Built.** The felt x 2^s and the nap x 2^(-s/2) (`PJ_PIANO_MIDHARD` s: 1 default, 2 clearly harder; `_MIDHARDK`,
  `_MIDHARDNAP`), fully G3-A4, smoothly in from A#2 and out by F5, the levels kept by velocity rows
  (`PJ_PIANO_MIDTRIM`, `src/pianomidtrim_data.h`, `tools/pianotrim.py --mid`). Over A3-A4 at velocity 64: partials
  2-4 +1.2 / +1.8 dB, 5-15 +2.7 / +5.0, contact x0.93 / x0.87; at 80 +0.7 / +1.1, +2.0 / +3.2; ff under +0.5.
  Levels within 0.8 dB, pitch within 0.1 c, the double decay and the cost unchanged. Grand only (and the bright
  piano's `PJ_BRIGHT_GRANDWORK` candidate).
- **Open.** The strike place (1/8, `PJ_PIANO_STRIKE`) and the head's shape, which the owner named too; the upright's felt
  sags the same way; the nap's packing step itself (its sharp corner gives the mezzo-forte its upper partials:
  a felt with a smooth outer layer would need its own fit).

## 16. The middle's strike place and its attack (2026-12-04)

The owner: the middle's soft and medium blows still "plastic"; the strike at 1/10 "fits the minor chords"; then several
places (1/7, 1/8, 1/10, 1/12) chosen per piece and per note. Full account, tables and listening in GrandPiano.md 10.

- **The hammer's place in the model.** Each mode is driven by sin(n pi x) times the felt's footprint (a raised cosine,
  18 mm across at C4, which scales a mode but does not fill a null), so at 1/n partial n vanishes entirely (-100 dB): the
  grand at 1/8 has no 8th partial in the middle. Three strings' slightly different seats would leave some in a real one;
  the model's null is exact. `Piano::setStrike` moves a key's place between notes, recomputing its strings' coupling (and the
  restrike's share) from the build's own numbers: at the built place bit-identical.
- **Measured** (dry, partials vs the fundamental, 1/n minus 1/8): nearer the end, partials 2-6 rise ~1 dB per step (C4
  velocity 64: 1/10 +2.4 dB on 2-4, 1/12 +4.2); 1/7 is ~1-1.5 dB darker on 2-4 and 4-9 dB on 5-15 at a soft blow. Levels
  within 1 dB at velocity 64-80, to -2 dB at 40 (1/12), kept by rows: with them every change within 1 dB at C3-D5,
  velocity 16-120 (rms 0.08-0.24 dB). Pitch within 0.1 c.
- **Roughness.** One note's level-matched partials against a triad's, Sethares' fit of Plomp-Levelt: 1/7 is always the
  least rough (0.97-0.99 of 1/8), 1/12 the most (1.01-1.08), more so in major; the notches alone differ by under 0.6 %.
  Brightness in partials 2-6 and the 7th partial's 31 c (Helmholtz's argument for 1/7-1/9) decide it, not the 10th
  partial's rub on a minor third (~35 dB down). A per-note choice by roughness leans to 1/7.
- **Built.** `PJ_PIANO_MIDSTRIKE` (fixed), `PJ_PIANO_STRIKEMODE` (by the key and mode: minor 1/10, major 1/8 or 7),
  `PJ_PIANO_STRIKENOTE` (per note, src/pianostrike.cc), the graded nap (`PJ_PIANO_NAPGRADE`, `_NAPCENTRE`, `_NAPLAYERS`),
  heavier middle hammers (`PJ_PIANO_MIDMH`, `_MIDMHFELT`), unevenly met strings (`PJ_PIANO_UNEVEN`, `_UNEVENGAP`,
  `_UNEVENHARD`); all off; rows by `tools/pianotrim.py --attack` (`PJ_PIANO_ATTACKTRIM`).
- **Open.** The owner's ear on 1/7-1/12, B and C; whether the exact null should be softened (the head's width across
  three strings); the upright's place (its own action, not touched).

## 17. The damped strings made cheaper (2026-12-04)

Since `PJ_PIANO_ALLSTRINGS` (on) every string of an awake grand is computed, under its damper too, so the
cost is the whole instrument's: middle C alone 8700 ns a sample (42 % of a core), 94 % of it the strings'
mode loops. The damped strings are not negligible: left out altogether (`ALLSTRINGS=0`) middle C's null
against the full model is -23 dB (in a piece, most keys played anyway, -66 dB). Their push on the bridge
lies some 30 dB under the sounding strings', nearly all in each string's first 16 modes. So they are kept,
and made cheaper under a budget of their sound (`PJ_PIANO_DOZE`, 80 dB; `src/piano.cc` `dozeTick`):

- **The measure.** Every 1024 samples each string's modes are weighed by their push into the bridge,
  out^2 (w dt)^2 (x^2 + v^2), the sideways swing by kSide^2: the square of the force they give the board.
  At 60, 50, 40, 30 dB of budget middle C's null came out -62, -53, -39, -30 dB: the measure tracks
  the sound one for one, about 10 dB under the budget.
- **The unisons merged.** A key resting on its seated damper (linear, the rail carrying none of it), its
  strings no longer ringing from their own stroke, is computed as its first string with all their push
  (`PJ_PIANO_DOZEMERGE`): tuned 0.03-0.08 c apart, a few cents sideways, their modes some hertz wide under
  the felt, driven by one bridge, each string's swing is the first's times its share. Merged when what
  they differ by weighs under a twentieth of the budget; split again, each taking the first's swing, at a
  stroke, a damper lifted or let down, or the contact taking the felt again.
- **The weakest modes left out.** Then the weakest 16s of the whole piano's damped strings, each string's
  from its top down, while all that is left out stays under half the budget. What is left out is carried
  on by the key's drive (the square of the bridge's motion there and of its step, against the last
  census: the low and the high of it), and given back from rest, the largest first, once the sum passes
  the budget; held three censuses before anything is left out again. Nothing more is left out or merged
  near silence (90 dB under the loudest since waking) or where no drive was measured: there a mode at
  rest weighs nothing, and the next drive would find it missing (found on a pedal let down after a
  silence: the first version left out every resting mode and never gave them back).
- **Measured** (dry, one thread, instructions; 80 dB against 0): middle C 4 s 21.0 -> 15.6 G
  (-26 %; cpu time 2.41 -> 1.52 s), null -88 dB; Reverie, its first 20 s, 235 -> 224 G (-5 %), -93 dB;
  the Impromptu op. 90/2, 15 s, 170 -> 153 G (-10 %), -78 dB; a chord let go, the pedal pressed after
  1.5 s of near silence, -81 dB; chords under a half pedal sweeping 0-87, the grand 46.6 -> 37.8 G (-19 %),
  -77 dB, the bright piano 42.6 -> 35.4 G, -75 dB, the upright -80 dB. The pieces gain little: their
  pedal holds the dampers up, and the open strings (the halo) are all computed as before. Their high
  modes cannot be estimated on as the damped ones are: an open mode builds up over seconds on a partial
  that stays, which the drive's level does not show.
- **Not on the honky-tonk or the harpsichord.** Their tacked or worn hammers and quills meet a string
  whose state is off by -100 dB and come off it differently: another stroke, not a quieter error (the
  honky-tonk's null -70 dB at a budget of 120 dB, -48 dB at 80). The harpsichord gained nothing.
- **The electric grand** (`PJ_PIANO_RIGIDQUIET`, 1): on its rigid support nothing passes between strings,
  so only the strings played are computed, and those come to rest are left out, damped or not. The same
  sound (null -269 dB on a held note, -138 dB with the pedal), middle C 9.5 -> 0.32 G instructions,
  chords with the pedal 10.6 -> 2.5 G.
- **Open.** The halo's cost with the pedal down (`grand-piano, pedal down` 10500 ns a sample): to keep it
  and raise the test's limit, or a measure for the open strings' modes; the per-key board sums (each
  awake key's two passes over the board's 352 resonances), now a large share of middle C's cost (not
  measured apart).

## 18. The exchange made reciprocal again (2026-12-05, `PJ_PIANO_RECIP`, off)

Since c211a25 (2026-11-23) the bridge has given back to a struck string only `bridgeIn` 0.5 of its motion (0.125
from C3 down) while the string pushed the board in full: a longer sustain without the loss to pay for it, then
`inBack`, `DGRIP` and `SYMBACK` to undo it under the dampers and for the strings ringing along. `PJ_PIANO_RECIP=1`
takes the way back in full for every string: one admittance per bridge point, Y(w) = sum_m i w phi_m^2 /
(w_m^2 - w^2 + i w eta_m w_m), from the board's modes (the board as tools/pianoboard.py computed and section 11
fitted, under reciprocal coupling). A string's bridge loss is then Re Y T / L per string (x3 for a unison in phase:
the prompt sound; anti-phase, the aftersound), checked against the renders: C3 (T/L 630 N/m, Re Y near its
fundamental 7.8e-4 by the 126 Hz mode) gives T60 ~4 s, C4 (Re Y 3.7e-4) ~5 s, as measured. The dampers keep the
grip they were voiced with. Measured (weaknesses.md, the grand's bridge item): C4's prompt fall 16 dB/s (recorded
11-23; the voiced exchange 6), then an aftersound of 2.3-3 dB/s from -24 dB; the middle to -40 dB as long as the
voiced, the bass a third shorter; tuning within 4 c; the pedal's sympathy +6..8 dB over a held key at C3-C4
(voiced +3). Not heard; off until it is.
