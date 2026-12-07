# The bowed bodies' lobes: each overtone its own direction (`PJ_BODY_LOBES`)

The owner, 2026-12-06: "in all strings instruments, the different overtones from the resonance body resonate in
different directions of the concert hall -- this makes an important addition to their livelyhood and beauty".

## What was there

The body's modes (`src/bodymodes.h`) give each mode the three first-order moments of the coarse grid (`dipole()`),
which the room takes along each path's direction (`Room::setAxes`) and into the reverberant field along three
directions of their own. Measured from the instrument's answer to a force on the bass foot (`-imp`, `PJ_IMPDIP`:
the parts' impulse responses), at 400 directions: the level at one frequency differed between directions by at most
2.6 dB (sd; the violin at 1 kHz), mostly under 1 dB, the cello's 0.1 dB above 4 kHz. Measured instruments differ by
10 to 20 dB between directions above ~1 kHz, the pattern another from one resonance to the next (Weinreich,
"Directional tone color", JASA 101, 1997; Bissinger's radiativity measurements; Meyer, Acoustics and the Performance
of Music): with vibrato each partial sweeps over them, and each wall of the hall gets its own changing spectrum.

## What is built

- Each mode is given lobes of its own (`BassBody::setLobes`, drawn by the voice: `Stream::kBodyLobes`): to first
  order (three more shares along the dipole axes) and second (five quadrupoles, `Room::lobes2`: real spherical
  harmonics whose squares sum to 1 in every direction). The strength grows with the body's size against the
  wavelength (ka, a = half the top's length): first order G x / sqrt(1 + x^2), x = ka / 2; second G x^2 / (1 + x^2),
  x = ka / 3. Each mode's lobes are of its share of the whole microphone mix (far sound, f-hole, the bridge foot's
  velocity and its change: the cello's highs come mostly through the last two), so it is computed in the same
  16-wide loop as the modes' other outputs.
- A two-pole high-pass on each order's parts at its onset (ka = 2, 3): far under its resonance a mode's tail is the
  body's shared quasi-static motion, not its lobes (without it the violin spread 5 dB at 150 Hz, under its lowest
  mode).
- The power over all directions is kept: the sound heard all round passes a shelf (`BassBody::shelf`), down by
  1 / sqrt(1 + G^2) at the first onset and 1 / sqrt(1 + 2 G^2) at the second, back up to 1 from 0.7 x the highest mode
  that carries a tenth of the sound at its frequency. The lobes are scaled, a third of an octave at a time, to
  carry exactly what the shelf took: found when the instrument is built, from the modes in closed form (each a
  complex pole), 240 frequencies, three rounds, then a per-design table (four instruments of each, impulse at the bass
  foot) for what the closed form misses (it drives the bass foot alone; the bridge drives both and the strings
  answer). Scaling the modes themselves did not converge: where the plain sound is a small difference of large
  modal terms, the lobes, which do not cancel, stay.
- The room takes 3 or 8 parts per source (`Tube::dipoleParts`, `Room::kDirParts`): every early path by its leaving
  direction, the reverberant field a third (first order) or a fifth (second) of each part's power along its own
  random direction. With the lobes off every render is as before.

## Measured (G 0.6, four instruments of each)

| | 250 | 500 | 1k | 2k | 4k | 8k | 16k Hz |
|---|---|---|---|---|---|---|---|
| power over all directions vs without lobes, violin | -0.09 | -0.08 | -0.03 | +0.03 | -0.03 | -0.03 | -0.32 dB |
| viola | -0.10 | -0.01 | +0.07 | +0.12 | -0.04 | -0.05 | -0.08 |
| cello | -0.03 | +0.16 | -0.20 | -0.14 | +0.03 | +0.00 | -0.65 |
| double bass | +0.32 | +0.04 | +0.13 | -0.16 | +0.28 | -0.14 | -0.55 |

The spread between directions at one frequency (sd): the cello 2-4 dB from 200 Hz to 1 kHz, 4-7 dB above; the
violin 3-5.5 dB from 2 to 8 kHz; the double bass 3-6 dB from 150 Hz. Cost: the solo cello's render +16 % (8.2
against 7.2 s for 53 s), a string quartet +5 %. Renders: the long-term spectrum within 1 dB per octave of the one
without (but +1.2 dB at 4 kHz in the quartet: the direct sound reaches the listener along one direction, its lobes
the instrument's own).

## Heard

The owner on the BWV 1007 Sarabande and a string quartet, lobes off and on (G 0.6): "with lobes sounds better"
(2026-12-06). On by default at 0.6; `PJ_BODY_LOBES=0` takes them off.

## The player moves the instrument (`PJ_STRINGS_MOVE`, on)

The owner, 2026-12-06: "all string instruments move a little when played, cello and double base less -- but still
some degrees".

- The turn (`BassModel::turnStep`, every 16 samples, mixing ramped per sample): the axes a_k turned by R are the
  parts mixed, d'_j = sum_k (A R A^T)_jk d_k; the second order's five by D_lm = 5/12 sum_i q_l(u_i) q_m(M^T u_i) over
  the icosahedron's vertices (a 5-design: exact). Checked against turned axes: the field agrees to 3e-5 (the
  axes' rounded 0.866), D orthogonal to 2e-4. The room is untouched; the total power of the parts is kept.
- What turns it (degrees; sd for the noises, through two one-poles of the time given):

  | | sway (vertical) | nod | roll per string from the middle | lift, mf to ff | bow push |
  |---|---|---|---|---|---|
  | violin, viola, fiddle | 3.5, 1.5 s | 1.5, 2.5 s | 3.0 (0.25 s) | 3.0 (0.6 s) | 0.6 (0.12 s) |
  | cello | 1.5, 2.5 s | 0.6, 3 s | 1.2 | 1.0 | 0.3 |
  | double bass, contrabass | 1.2, 3 s | 0.5, 3.5 s | 1.0 | 0.7 | 0.25 |

  The bowed player hints the strings under the bow, their loudness and the stroke's direction; the plucking bassist
  the string last plucked and its loudness. Each voice its own noise (`Stream::kStringsTurn`).
- **[M]** moving against still (STFT 4096, the left channel's strong bins): the cello Sarabande's partials move
  0.06 dB sd (200-700 Hz), 0.14-0.15 (0.7-5 kHz); the quartet's 0.11, 0.36, 0.51, 0.58 dB (5-12 kHz). The 0.25 s
  band levels hardly at all (under 0.1 dB). Small, as it must be with lobes of order 2 at most: their pattern
  changes over tens of degrees, a real body's at 2-5 kHz (ka 10-15) over a few. The motion will be heard as much
  as the lobes are fine.
- Heard (the Sarabande and the quartet, still against moving): "moving sounds better than still" (2026-12-06). On by
  default (1); `PJ_STRINGS_MOVE=0` holds them still.

## Each mode's lobes by its symmetry (`PJ_BODY_LOBES_PARITY`, 0 until heard)

The owner, 2026-12-06: "some modes could send a +/- out-of-phase signal into the lobes, at the same time when another
signal is a +/+ signal to the same lobes". Drawn at random, every mode had a blend of odd and even parts, and a
mirrored pair of directions heard each mode neither alike nor opposed. The body is nearly its own mirror image across
(bass side against treble side) and through its thickness (top against back): a mode is even or odd under each,
and so are its lobes. Both classes from the mode's own motion in the grid (its far-field shares: the volume's change,
the moments' change over the speed of sound): odd across as much as it moves across (C2's rocking, CBR's and A2's
f-holes by turns), even as much as it breathes or moves along; odd through as much as top and back move together
(in-phase plate bending), even as much as it breathes or moves in the plane. Each part keeps only what its class
allows (x odd across, z odd through; xy, xz, yz by their products); the mode's lobe power (both orders) is kept. (The
first version drew the class through the thickness at random, a quarter of the other leaking.) The modes' classes
against the owner's catalogues: research/body_modes_catalogue.md.

- **[M]** The power over all directions against the sound without lobes (four of each, G 0.6) stays within 0.3 dB, as
  drawn at random: no new calibration.
- **[M]** (the first version, drawn through) The cello's lobes alone, 40 random directions and their mirror images: the weaker of sum and difference
  over the stronger (median, strong bins) across the instrument 0.34 -> 0.22 (0.7-2 kHz), 0.32 -> 0.10 (2-6 kHz);
  through it 0.38 -> 0.38, 0.38 -> 0.32. Where one class has the bin, the mirrored direction hears it alike or
  opposed.
- **[M]** Renders, left channel's long-term level, by symmetry against at random: the Sarabande +0.1, -0.2, -1.8,
  +1.4 dB (250-700, 0.7-2k, 2-5k, 5-12 kHz); the quartet +1.0, +0.8, +0.2, +1.4. Where the lobes point at the
  microphones changes (the cello's top faces the listener: along its normal only the parts odd through and the
  even 3 z^2 - 1 reach it).

## The top's highs beamed forward (`PJ_BODY_BEAM`, 0 until heard)

The owner's review (2026-12-06): above ~1-2 kHz on the violin, ~400 Hz on the bass, the top's small patches send the
sound forward within some +-15 .. 30 degrees (the back damped by the player, behind the air); turning the instrument
from a microphone dulls it. Built:

- Two bands off the sound heard all round (one-pole crossovers: violin 1.5 / 3.75 kHz, viola 1.2 / 3, cello
  0.7 / 1.75, bass 0.45 / 1.1), each into its own room part (`Room::setAxes`'s beam, parts 8 and 9): a path at angle
  theta to the top's normal takes it by sqrt(2 n + 1) ((1 + cos theta) / 2)^n, n 2 and 6 (half power at 47 and 27
  degrees), its mean power over all directions 1, the reverberant field the whole of it: the power kept.
  `PJ_BODY_BEAM_KEEP=1`: straight along the normal as before instead (the field then loses the highs by the beam's
  gain).
- The normal turns with the player's motion (`BassModel::turnStep`; `Room::setBeamAxis`, the paths' gains ramped).
- **[M]** Against the approved "moving" render, long-term band levels (250-700, 0.7-2k, 2-5k, 5-12k Hz): the quartet
  power-kept L -0.1 +0.1 -0.3 -0.1, R +0.9 +0.3 +0.4 -0.2; ahead-kept L +0.1 -0.3 -0.5 -2.1, R +0.7 -0.2 -0.1 -1.7.
  The Sarabande power-kept L -2.6 -0.1 +0.1 +0.8, R -0.7 -1.3 +0.7 +0.1; ahead-kept L -1.1 -0.9 -1.5 -3.5, R -0.1 -2.1
  -1.3 -3.0. All off: the approved render to -135 dB (rounding).

## Facing the conductor (`PJ_STRINGS_FACE`, 0 until heard)

The owner: the strings sit in semicircles round the conductor, so their dipoles, quadrupoles and beams point at
the conductor, not the listener. Two or more bowed players of one ensemble turn towards a point 0.4 of their span
ahead of their middle (1.5 .. 3.5 m): `Tube::face`, by atan((x - middle) / ahead) (`PJ_FACE_LOG=1` lists them).
**Found:** the file player gives each part its own room with one player, at the stage's middle, so a quartet's
four sit each alone, facing the listener; only a part played by a section (several seats on a line) turns. A
stage laid out (the parts' seats across and in depth, the conductor's point among them) is not there yet.

## The part no mode carries, its own lobes (`PJ_BODY_LOBES_RES`, 0)

The owner: "lower Q, i.e., more damped/more connected resonance modes that give energy early don't connect to the
room and then a chain of resonances eventually lights up the resonances that are connected". The body's sound
that no mode carries (the feet's own path to the outputs and the low-passes' states, `BodyModes::d`, `e`), against
the whole, per octave (`PJ_BODY_RES_LOG=1`): violin 250 Hz -22.5, 1k -11.4, 2k -7.5, 4k -2.0, 8k +0.8 dB; viola
alike; cello 1k -12.8, 2k -7.5, 4k -4.5; bass 1k -10.1, 4k -4.8. It went out all round only, shelved with the rest.
Now (on asking) in octave bands from ka 2, each with lobes drawn as a mode's, each carrying what the shelf took
from it there; the modes' lobes make up the rest. Power over all directions within 0.4 dB as before.
**[M]** The lobes' share of the power after a strike on the bass foot, so far, at 2 / 5 / 20 ms: the violin 1-4 kHz
25 / 25 / 26 % without, 23 / 24 / 25 % with; 4-12 kHz 28 % and 29 % throughout; the cello alike. No lag to mend: the
body's high modes are as damped as the part and ring up within the strike. Kept, off.

## The upper resonances felt by the bridge (`PJ_BANK_FEEL`, 0 until heard)

The owner: "some of the resonances should affect the slippage". The bank of upper resonances (`src/bodybank.h`,
Q ~35, above ~1 kHz: the violin's and the viola's, heard only, "the bridge does not feel them") now moves the feet by
the same shares that drive it (each a series resonator's admittance: passive), so the strings' bridge, and with it
the slip under the bow, feels them. The cello and the double bass get banks of their own when felt (450-6000 Hz one
per 35 Hz, 280-4000 per 18 Hz), heard where their motion is: the feet, by the top's and the pickup's microphones.
kappa per design (violin 0.105, viola 0.126, cello 0.045, bass 0.041 m/(N s)): at PJ_BANK_FEEL=1 the bank's mean
admittance at the strings' termination in its band equals the grid's (the bridge probe, linear in kappa).

Every bank is now drawn by its voice (`Stream::kBodyBankVoice`): the solo violin and viola had one seed (7), a
quartet's two violins the same resonances; a section's seats 7 + seat, alike between sections. Re-rolled: every
violin's and viola's upper resonances differ from before. Seed audit of the quartet: 0 colliding.

- **[M]** The bridge top's admittance sideways (geometric mean, m/(N s)), feel 0 / 0.5 / 1: violin 1-2 kHz 0.053 /
  0.095 / 0.122, 2-4 kHz 0.067 / 0.046 / 0.041 (the bridge's hill moved down and damped by its feet's added
  motion); cello 1-2 kHz 0.016 / 0.012 / 0.011. Little new peak structure: the resonances overlap (Q 35, one per 95 Hz
  at 3 kHz); on the cello and the bass they rather damp the grid's peaks (500-1000 Hz, sd about a 400 Hz smoothing,
  5.4 -> 3.0 dB).
- **[M]** Renders against feel 0 (band change dB, 60-250, 250-700, 0.7-2k, 2-5k, 5-12k): the Sarabande at 0.3 -1.6 -0.2
  -4.5 -0.3 -1.5, at 1 -1.5 +1.4 -5.2 +2.2 +3.0; the quartet at 0.3 +1.4 +1.3 +0.7 -0.9 +1.8, at 1 +2.2 +1.9 +0.6 -3.7
  +3.4. The cello's 0.7-2 kHz loses most: its bridge's resonance near 1 kHz damped by the added motion (first,
  felt but silent, -6.5 dB: a sink, mended by hearing it at the feet).
- Open: the grid's own high admittance is already the right size on average (the published curves); the bank
  added to it doubles it at 1. A truer split takes from the grid what the bank gives (the grid's wood loss above
  ~1 kHz stands in for the same resonances).

- Heard (the owner, 2026-12-06): "felt1 feels nice and intense, but perhaps it is spectrally already far from string
  instruments, perhaps a bit less like 0.7 would be better, and then somehow correcting for the spectral
  characteristics". **The correction** (`PJ_BANK_FEEL_EQ`, on with the feel): eight peaking filters an octave apart
  (125 Hz .. 16 kHz, Q 1.41), the same on the sound heard all round and on every directional part, fitted per
  instrument to its long-term spectrum at 0.7 against 0 (its whole range by -scale and its demo phrase, smoothed a
  third of an octave each side; two rounds): violin +0.4 -0.3 +1.0 -4.5 +5.6 +0.4 -2.2 +0.2 dB, viola ... +9.5 at 2 kHz,
  cello -8.1 at 500 Hz, -5.6 at 16 kHz, the bass -9 .. -14. Left over on the fitted material: 0.4-0.5 dB rms (the bass
  1.2). On the pieces (band change against feel 0, as above): the Sarabande 0.7 alone -2.2 +0.2 -5.4 +0.8 +0.1,
  corrected +2.0 -0.7 -2.3 -1.0 +0.2; the quartet alone +0.9 +0.8 0.0 -3.1 +1.5, corrected +1.7 -0.1 +0.9 +0.5 +1.9 (the
  pieces' playing is not the scale's; the renders are each scaled to their peak).

## The top's twisting modes (`PJ_BODY_TWIST`, on)

The owner: "whatever is the twisting mode of the top plate should have the largest impact on the slippage". The bow
pulls the bridge sideways, it rocks, its feet press by turns: the top twists under it. The grid (its plates held at
the ribs) makes no such mode below ~1 kHz on the violin. Now the twist and CBR as two modes of their own
(`Bass::twistInit`, `BodyBank::addResonance`): at the catalogue's frequencies, each player's drawn within them
(`Stream::kBodyTwist`), Q 35-50, driven by the feet's difference alone and moving them so (felt), radiating nothing
of their own (the catalogue's "boring" radiators; their energy goes into the wood).

- **[M]** The bridge top's admittance (the probe): sideways the violin's 300-500 Hz peak 0.139 at 439 Hz -> 0.181 at
  390 Hz (mean 0.025 -> 0.036), the cello's new peak 0.152 at 142 Hz (its grid's 0.121 at 170), the bass's 0.027 at
  89 Hz; up and down unchanged (the difference alone). Sized as each grid's strongest peaks below 700 Hz.
- **[M]** Renders against without: the Sarabande -1.6 -1.2 -0.8 -1.1 +0.3 dB (60-250 ... 5-12k), frame to frame
  0.7-5 kHz 1.6 dB rms (3.3 at the 95th percentile); the quartet within 0.6, 0.9 dB rms frame to frame.
- Heard: "cello_sarabande_twist.wav is nicer, quartet_twist.wav also nicer" (2026-12-06). On by default (1);
  `PJ_BODY_TWIST=0` takes them off.

## Open

The guitars, harp and other plucked bodies (their own bodies, `src/guitar.cc`'s dipoles); the section violins'
upper bank (`src/bodybank.h`, its own four-part directions) not yet with second-order lobes; higher orders (3: seven
more parts, 4: nine) where the room resolves them, which the motion needs to matter.

## Heard 2026-12-07

"all the after are consistently better and more interesting": on by default the felt bank at 0.7 with its correction
(PJ_BANK_FEEL 0.7, PJ_BANK_FEEL_EQ), the beam kept straight ahead (PJ_BODY_BEAM 1, PJ_BODY_BEAM_KEEP 1), the lobes by
the modes' symmetry (PJ_BODY_LOBES_PARITY 1). All together against the morning's defaults: the Sarabande +4.3 -0.5 -3.4
-2.7 -3.2 dB (60-250 ... 5-12k), the quartet +2.1 -0.4 +0.4 -0.3 -0.4 (listen/1207 *_all_after).

## The felt bank and the pitch (2026-12-07)

With the felt bank on (0.7) the full tests found notes pulled: the plucked bass's D3 / G3 -21 / -20 c (G3 -44 c at 2 s),
the bowed A1 -18 c, the cello's D2 to its octave, the cello's C2 and G2 at v120 slipping twice a period; the pull not
growing with the feel (G3 +1 / -6 / -44 / -12 c at 0 / 0.35 / 0.7 / 1). The grid's check apart below 125 Hz (-41 dB at
62.5 Hz on the cello; a phase -4.7 deg at 20-40 Hz), not by rounding (double integration: the same) nor by the rest.

- The owner's idea, built (`PJ_BANK_SNAP`, off): the N strongest resonances (by their weight at the feet,
  `PJ_BANK_SNAP_N` 5) moved onto the piece's pitches from a virtual pitch near 30 Hz (the key's tonic, SongClock; A
  without one): 1 12-tet with the key's third `PJ_BANK_SNAP_THIRD` (0.33) of the way to pure; 2 the virtual pitch's
  harmonics (in minor v / 5). On the test notes: the cello's D2 in tune in both (clarity 0.92 / 0.85, was 0.63); the
  bass's D3 / G3 unmoved, even with every resonance snapped (-21 / -24 c): not one resonance's place.
- The bass's D3 fundamental with the feel: 16 dB louder and 26 c flat in its first second, the bank's lowest resonance
  at 280 Hz. Read as the resonances' tails below the band adding to one spring under the feet; taking it off
  (C dF/dt, then through a low-pass) whistled, or at 40 Hz made G3 -70 c: removed. Moving the bank's lower edge (280 ->
  400 / 550 Hz) moved the pulls about but not away. Open.
- Heard pairs: listen/1207 cello_sarabande_snap0/snaptet/snapharm, quartet_snap*.

## Between the keys, A0 to the harmony, B1 split, the ideal viola (2026-12-07, all off until heard)

The owner's turns, the same day: the strongest resonances not on the keys but between them ("a resonance between notes
boosts both neighbours evenly, makes no wolf"); only A0 towards the piece's harmony; then the wolves (B1- and B1+, not
A0: the air is too damped), and the viola.

- `PJ_BANK_SNAP=1` now: the felt bank's 5 strongest exactly between the keys (12-tet of the virtual pitch + 50 c).
  Every instrument in the process shares one register (bankSnap's SnapTaken): no two snapped resonances within
  `PJ_BANK_SNAP_APART` 10 c; one instrument's own never on one key (its key: the one below the slot) nor a fifth apart
  (octaves included: key differences 0, 5, 7); the nearest free slot within three semitones, else the nearest as it
  is. Harmonic mode 2 kept (the virtual pitch's harmonics). Quartet: 20 snaps; mode 2 none stacked, no own clash;
  between-keys mode some fallbacks (four instruments' strongest crowd 1.4-2.2 kHz).
- `PJ_BODY_A0_TUNE=1`: A0 (the lowest mode within 15 dB of the strongest out of the f-holes under 700 Hz; the
  catalogue's 279.5 / 224.6 / 96.0 Hz found) moved by the air's stiffness (three rounds) onto the nearest note of the
  key's tonic triad (else, none within 1.5 semitones, the scale's), `PJ_BODY_A0_OFFSET` c short (0); never within 30 c
  of an octave under B1- (that note's second partial on B1-). Quartet: violins 279.5 -> 289.9 Hz (aim D4 293.7, air
  x1.22), viola 224.7 -> 221.9 (A3), cello 96.0 -> 97.2 (G2).
- `PJ_BODY_B1_SPLIT=K` (2, 4): B1- and B1+ (`PJ_BODY_B1_WHICH` 1 B1+, 2 B1-, 3 both), the two strongest at the bass
  foot from 1.3 to 2.3 x A0, each made K modes `PJ_BODY_B1_SPREAD` 30 c apart, each 1/K of every output's share: the
  area kept, the peak lower, nothing damped (bodymodes.cc; the grid, the definition, has none). The cello at v120,
  E3-G#3, 2.5 s: no period doubling with or without (no wolf in the model to tame); pitch wobble (vibrato in it)
  22 / 16 / 13 / 41 / 31 c -> split 4 19 / 18 / 10 / 42 / 26 c.
- `PJ_VIOLA_IDEAL=1`: the viola's body as the violin's to its strings, at 2/3 (the catalogue's middles: A0 187, B1- 303,
  B1+ 363 Hz): plates x0.671 (B1- 356.6 -> 301.0 Hz), air x0.904 (A0 224.7 -> 189.3 Hz). Its B1+ (read as 493 Hz;
  the 427 Hz mode is the air's A1: -60 dB at the foot) comes to ~420 Hz, not 363: the design's B1+ / B1- x1.38 (the
  violin catalogue's x1.20) kept by plates scaled alike. A seat varies about it.
- Heard: listen/1207 *_base, *_snapbetween, *_a0harmony, *_b1split4, quartet_violaideal, cello_wolfzone_split1/2/4.
- Open: B0 (the neck's bending, Bass low modes) matched to A0, as luthiers do.

## Chosen (2026-12-07)

"I like viola ideal, I like resonances in between, ... I like the B1 split to 4": on by default (PJ_VIOLA_IDEAL 1,
PJ_BANK_SNAP 1, PJ_BODY_B1_SPLIT 4). A0: "slightly higher than second lowest open string ... 1.5 or 2.5 semitones
higher, perhaps even 3.5 ... one of these if there are more instruments": PJ_BODY_A0_TUNE 2 (the default; 1 the
harmony's): each design's instruments take 2.5, 1.5, 3.5 st over its second open string in turn (A0Taken), by the
f-holes' size (BassBody::setHoles: the plugs' inverse mass x, grid and modes alike; PJ_BODY_HOLES_MAX 2). The air
first: x2.4 stiffer took the violin only 279.5 -> 310 Hz. The holes: the violin's A0 279.5 / 302 / 310.7 / 314.2 Hz at
x1 / 2 / 4 / 8 (the air's part moving to the mode above, 383 -> 431 Hz: the avoided crossing), the cello's 96.0 / 101.8
/ 103.6 at x1 / 3 / 8, the ideal viola's 186.5 / 188.8 / 189.5. A0 is held by the walls' give: the aims (violin 320-349,
viola 214-233, cello 107-117 Hz) need stiffer plates. The bass reaches its aim (63.6 Hz, A1 + 2.5 st, holes x0.87).
Quartet at x2: violins 302.0, viola 188.2, cello 100.3 Hz. Body-grid check run with the split off (the modes' alone).

Heard: listen/1207 *_chosen against *_base: "the chosen are better" (2026-12-07): kept as the defaults.
