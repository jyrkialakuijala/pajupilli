# The bow's width: the hair as bands across the ribbon (PJ_BOW_BANDS)

The bow's hair touches the string over a ribbon 8-12 mm wide (violin; tilted, less). The model so far took the
contact as one point with the ribbon's averaged mode shape (Bass::bowShape's sinc). PJ_BOW_BANDS N (1..7, default 1:
the one contact, bit for bit) splits it into N bands, each with its own place, normal force, stick/slip and mode
shape. This note is the single-string side; double stops are research/double_stops.md 15. **2026-12-06: the new set
(16 bands on the violin, the viola and the cello, a section's seats 8, the double stops' set, the ears) is behind
PJ_BOW_NEW=1 (PJ_BOW_BANDS_SOLO picks the solo bands under it, 8 by default there); the default stays the one contact
until the strings' tests pass with it: sections 8-14.**

## 1. The literature

- *Pitteroff & Woodhouse 1998* (through Galluzzo 2003 and Mansour): the finite width rounds the corner and makes the
  release begin at one edge. Hair 0.16-0.25 mm a hair, E ~7 GPa; the hair's compliance across the ribbon is a spring
  and dashpot in series (their recommended hair model). Tilt reduces the backward partial slips at the bridge's edge.
- *Woodhouse 2014* (review): between the bridge and the ribbon a miniature Helmholtz motion; the slips start near the
  edges, the inner edge (bridge side) partial slips within the stick phase.
- *Galluzzo 2003*: the width matters most at small beta (0.045, 0.057): differential slips and overshoots; at normal
  beta the one-point model is close.
- *SMAC 2003* (Schoonderwaldt, Guettler, Askenfelt, tilt and width): a narrower ribbon gives +2-4 dB above partial
  11; tilting +1..+5 dB there and cleaner attacks (hair compliance and the narrower contact).
- *Schoonderwaldt, Guettler, Askenfelt 2008*: F_max = c_up / beta, F_min = c_low / beta^2; at 10 cm/s c_up 86 mN,
  c_low 0.47 mN; the minimum force does not depend on the bow's speed (against Schelleng's).
- *Matusiak & Chatziioannou 2024*: the hair's contact stiffness and damping per unit length of the ribbon,
  K 4.83e6 N/m^2, D 5.77e3 kg/(s m).
- *Desvages 2018*: a point bow only. *Maestre et al. 2014*: the nodes against the sample rate.
- The transit across the ribbon: 10 mm on a violin's E takes ~23 us, on a cello's G ~73 us: 2-7 steps at the
  violin's 96 kHz, so the bands are resolved in time.

## 2. The model (src/bass.cc: Bass::bandShapes, bandSolve, bandContact, bandDrive)

- *Geometry.* The touching width w = hair (1 - 0.6 t) (setBowTilt's), cut in N equal bands, band 0 nearest the
  bridge. Each band's shape is the mode's sine at its centre times the sinc of its own width (so flat, the bands'
  shapes average exactly to the old shape). Tilt t moves the pressure toward the bridge's edge: the weights
  (1 + t g_b), g_b from +1 (bridge) to -1, normalised; each band's normal force is its weight's share.
- *The contact.* The bands share the string: their admittance over a step is dt / M sum_k phi_b phi_c (the modes',
  Ys), plus the short waves the modes do not hold (the high-k local give: 1 / 2 Z0 minus the modes' self-give, spread
  over the bands by a kernel max(0, 1 - d / (c dt)) with its means removed, so only the bands' differences take it;
  without it the bands formed a stiff, near-singular coupling and chattered 7-12 slips a period). Each band has its
  own friction (the same law, mu_s 0.9, mu_d 0.35, v0 0.08, the same hysteresis). Solved together each step by an
  active set: the sticking bands' forces from the Schur complement given the slipping ones', the slipping ones' speeds
  by Newton from the fastest slip down to the larger root; a band let go with no slip root left is held at mu_s
  (pinned) for the step.
- *The hair between the bands.* Each band's hair is a massless Kelvin-Voigt element, K w_b and D w_b (Matusiak's per
  width), acting on the bands' differences only (the mean removed: the whole contact is as stiff as before, so
  N = 1 and the common motion are as today); PJ_BOW_BAND_COMMON 1 applies it to the whole contact too. The ribbon's
  shear between neighbours, PJ_BOW_BAND_SHEAR (N/m, 0).
- *The rosin flicker.* Each band its own stream (Stream::kBowBandFlicker by the voice, the string, the band), its
  amplitude times (sum w^2)^(-e/2), e = PJ_BOW_BAND_FLICK 0.5: e = 1 would keep the whole contact's flicker as
  today's for independent bands, but it is not converged in N and raises the minimum force; 0.5 is between that and
  a fully shared flicker.
- *The player's force* (PJ_BOW_BAND_FORCE 1.2, only with bands): see 4.
- The whole contact counts as slipping when the slipping bands' weight passes 0.5 (with hysteresis); its release
  time (the slip log, the slip transfer's clock) is when the weight crossed 0.5, interpolated from the bands'
  margins.

Knobs: PJ_BOW_BANDS, PJ_BOW_BAND_K, _D, _SHEAR, _FLICK, _COMMON, _WAVE (double stops), _XSPREAD (double stops),
_STRING (the high-k give, 1), _FORCE; PJ_BAND_LOG FILE (every band's release and capture: string, band, 1/0, time);
PJ_BAND_DEBUG (the strings' Z0, the modes' give, c dt, the band's width).

## 3. Single strings: what the bands do

Violin B4 (A string) and D4 (D string), cello E3 and A2; `-inst`, 2 s held, no vibrato; against today. "Partial":
band releases a period beyond the whole contact's; "sweep": the time from the first band's release to the last's;
"order" -1: the fingerboard's edge lets go first, +1: the bridge's.

| case | today | N 3 / 5 / 7 |
|---|---|---|
| (a) flat near the bridge, ff (beta 0.059, v127) violin B4 | 1.01 slips/T | 0.98 / 1.01 / 1.00; +2 / +5 / +6 c; -1.3 / -0.5 / -0.4 dB; 3-12 kHz within 0.6 dB; noise 0.1-8 kHz -2..-7 dB (N5); sweep 29-45 us, order -0.9, band slip 180-200 us |
| (a) violin D4 | 1.08 | 1.07 / 1.07 / 1.11; +1 / +2 / +3 c; +0.5 dB; 3-6 kHz -2..-4 dB (corner rounded); sweep 43-54 us |
| (b) normal, mf (beta 0.118, v64) violin B4 | 1.00 | 1.00; +2..+3 c; level +0.0; 3-6 kHz -4..-5 dB; noise -2..-4 dB; sweep 33-41 us (N7 127: the bridge band partly slips again, 1.1 partial/T) |
| (b) violin D4 | 1.00 | 1.00; +1.5..+1.9 c; +0.7..+0.8 dB; 1-3 kHz -2.6..-3.1, 3-6 kHz -1.5..-2 dB; sweep 45-152 us |
| (c) tilted far, pp (beta 0.15, v20) violin B4 | 1.00 | whole contact 1.00 / 1.02 / 1.70 (N7 unstable); the middle bands release 4-6 times a period (partial slips: 5-8 a period); +2 c; -0.6 dB; 3-12 kHz -1.5..-2 dB; noise -1.5..-3 dB |
| (c) violin D4 | 1.00 | 1.01 / 1.07 / 1.14; bands 1-3 6-9 releases a period; -0.1 c; -1.2..-1.4 dB |
| cello E3 ff / mf / pp | 1.05 / 1.00 / 1.00 | ff +1..+3 c, +0.2..+0.4 dB; mf +2 c, -0.2 dB, 3-12 kHz +1..+2 dB; pp -1.4..-1.9 c; sweeps 50-110 us, band slip 0.7-1 ms |
| cello A2 ff / mf / pp | 1.07 / 1.00 / 1.00 | ff +4..+6 c, +1.5 dB, 3-6 kHz -3..-4 dB, noise -5..-12 dB (N3-5); mf +1.5 c; pp +0..+2 c, -0.1..-0.8 dB |
| f (v96) violin B4 / D4, cello E3 / A2, N5 | | +4.9 / +2.8 / +3.0 / +2.4 c; +0.2 / +0.2 / -0.3 / +0.8 dB; 6-12 kHz +2.6 / +0.5 / +0.8 / +4.4 dB; D4 1.16 slips/T (some double slips) |

- *Slip duration and sweep.* The release sweeps across the ribbon in 30-55 us on the violin (the transit time is
  ~23 us), 50-150 us on the cello; the fingerboard's edge lets go first nearly always (order -0.8..-0.97), as
  Pitteroff and Woodhouse found for the inner and outer edges at normal pressure. Soft and tilted, the order turns
  (+0.6..+0.9): the bridge's edge carries the force there.
- *Multiple slips per period.* At (c) the middle bands slip and are caught again several times a period (backward
  partial slips, the miniature Helmholtz motion between the ribbon and the bridge), as Woodhouse describes, while the
  whole contact still releases once. At (a) and (b) the bridge's band adds 0.03-0.3 partial slips a period, more with
  finer N.
- *Corner rounding.* At mf the 3-6 kHz band falls 4-5 dB (violin A string), 1.5-3 dB on the D string: the corner is
  rounded over the sweep, the size of SMAC's width effect (2-4 dB above partial 11). At ff and on the cello the
  change is within +-1..3 dB and not one-signed.
- *Noise between the partials.* Lower with bands at most loudnesses (2-7 dB at ff on the violin's A, 2-4 dB at mf):
  the per-band flicker at e 0.5 partly averages out.
- *Pitch.* The bands *sharpen*, they do not flatten: +2..+6 c at ff/f/mf on the violin's A, +1..+3 on its D and
  the cello's E3, +4..+6 on the cello's A2 at ff. The flattening of the one contact (its sticking stretched at high
  force) is reduced by the sweep's earlier start. The tests' "bowed notes in tune" (violin, within 10 c) fails at
  +11 c on one note with bands.
- *Level.* Within +-0.8 dB except the cello's A2 at ff (+1.5 dB) and the violin's soft tilted notes (-0.6..-1.4 dB).

## 4. The playable region (Schelleng), and the player's force

A force sweep (PJ_BOW_FORCE_X 0.05-4 in 26 log steps, 2 s held, Helmholtz = within 3 % of one slip a period):

| violin | today | N5 (flicker e 0.5) | N3 |
|---|---|---|---|
| A, beta 0.059 (v127) | x 0.98 (2.09 N) | x 1.40 (2.97 N) | x 1.17 |
| A, beta 0.080 (v100) | x 0.98-1.17 (1.06-1.26 N) | x 1.40-1.67 (1.51-1.79 N) | x 0.98-1.40 |
| A, beta 0.118 (v64) | x 0.34-1.67 (0.13-0.63 N) | x 0.69-1.67 (0.26-0.63 N) | x 0.49-1.67 |
| G, beta 0.064 (v120) | x 1.17-1.40 (2.44-2.90 N) | x 1.40-1.67 (2.90-3.46 N) | x 1.40 |
| G, beta 0.099 (v80) | x 0.58-1.67 (0.42-1.19 N) | x 0.58-1.98 (0.42-1.42 N) | x 0.83-1.98 |

Without the flicker (PJ_BOW_NOISE 0) the minimum force is today's and the maximum rises ~19 %: the bands widen the
window upward, as a narrower contact would narrow it (the slip has to start at one edge, which a larger force at the
same beta can still do). With the flicker at e 0.5 the foot rises too (at beta 0.118 0.13 -> 0.26 N). In the
literature's terms the window moves up by ~20-40 % near the bridge; at beta 0.06 the whole window lies above the
one-contact player's force, so a player pressing as before gets double slips on the G string at ff and long attacks.
Both edges keep Schoonderwaldt's slopes (the top ~1/beta, the foot steeper).

The player of a wide ribbon presses so much harder: PJ_BOW_BAND_FORCE (only with bands), at beta <= 0.06 the full
factor, none from 0.12, linear between. A scan of the violin's eight keys G3..E6 at v100/115/127, N5, counting notes
off one release a period (|slips - 1| > 0.05):

| factor | 1 | 1.1 | 1.15 | **1.2** | 1.25 | 1.35 | today (one contact) |
|---|---|---|---|---|---|---|---|
| notes off of 24 | 12 | 11 | 7 | **3** | 7 | 4 (the A and E strings crushed: 0.83-0.96) | 7 |

1.2 is the default with bands. The attacks (Guettler's: 5 clean periods) at 1.2: the violin mostly within 2x of
today's (some longer, 62 v80 327 against 135 ms; some shorter, 55 v120 129 against 346), the G string's ff Helmholtz
again; the cello as today within ~2x, its C2 ff faster.

## 5. Cost (user time of a 10 s note, one core)

| | today | N3 | N5 | N7 |
|---|---|---|---|---|
| violin (96 kHz inside) | 0.53 s | 0.75-0.89 s | 0.90-1.04 s | 1.14 s |
| cello | 0.40 s | 0.54 s | 0.67 s | 0.75 s |
| violin double-stop phrase (24 s) | 2.18 s | 3.20 s | 4.01 s | 5.05 s |

N5 runs the violin ~10x faster than real time. N 3-5 are converged in the measurements above (sweep, slips, pitch
within 1-3 c, the spectrum within ~1 dB between 5 and 7); 7 is unstable at the softest, tilted notes (1.7 slips a
period at violin B4 pp; cello E3 pp leaned on by the slip ear). 5 is the choice.

## 6. Tests with bands (PJ_BOW_BANDS=5; at the defaults all strings tests pass)

- contrabass: A3 (57) and C6 (84) sound an octave up (+1211, +1206 c), at any band force, flicker and N 3-5;
  only a rigid hair (PJ_BOW_BAND_K 1e9, the bands tied) holds them. Contrabass held soft notes (33, 36, 43 at v16)
  1.3-1.6 slips a period. The contrabass's 16 mm ribbon, cut in 3.2 mm bands, is open.
- elastic bow stage 1: violin 55 v120 1.74, cello 43 v120 1.22 slips a period.
- viola bow turns: the fundamental more than 3 dB down 640 ms of 5 s.
- violin in tune: +11 c on one note (the sharpening above).
- violin double stops tuned by ear (65+74, 69+72): the tuning's beat fit misses (the sharpening differs between the
  strings).
- -play an open string bent: the stopped note's start -78 c.

## 7. Verdict

The bands give what the literature describes: a release sweeping across the ribbon from the fingerboard's edge in
30-55 us, backward partial slips at the bridge's edge, more of them soft and tilted, a rounded corner (-4..-5 dB at
3-6 kHz at mf on the violin's A), less noise between the partials, and a playable window moved up ~20-40 % near
the bridge. They sharpen by 2-6 c. Off by default: the contrabass's octaves, the tests above, and the ear's verdict
are open. Listening: research/double_stops.md 15's table (listen/1205/bands/).

## 8. 16 bands by default (2026-12-06, the owner: "violin, I prefer -bands5.wav over -today, with cello smaller difference but still better"; then of 15: "I like 15")

16 bands for one AVX-512 vector of floats (kBandMax 16; 8 bands are one vector of the doubles the solve keeps).
PJ_BOW_BANDS overrides every instrument (1: the one contact, bit for bit as before); PJ_BOW_BANDS_SEAT the section
seats (8). What had to change for 16 to be stable and the tests to pass:

- *The flicker's parts.* The one contact's flicker (s.bowNoise, the whole ribbon: stick, arm, the rosin's common
  state) and each band's own, sizes c and sqrt(1 - c^2) (PJ_BOW_BAND_NOISE_COMMON 0.5), the band's own x
  (its share)^(-1/2) (PJ_BOW_BAND_FLICK 1: independent hairs, the sum flickering as the one contact did however fine
  the cut; at 0.5, as before, the sum fell with N, at 16 bands 0.5 of the one contact's: the owner's "a bit too
  smooth and plasticy"). PJ_BOW_BAND_NOISE its size x (1).
- *The grip's limit flickers with the whole ribbon only* (BassSpec::gripFlicker of s.bowNoise, as the one contact's).
  A band's own flicker in its grip let the 16 bands go 3-17 times a period (violin A4 v90, the bridge's band 17).
  Each band's own limit is its rosin coat's (9).
- *The sliding flicker grows with the sliding*: x m / (m + PJ_BOW_BAND_NOISE_V) at the slip's speed m (0.05 m/s; in
  the Newton solve with its derivative). The rosin's micro stick-slip is a sliding's: so the noise sounds at the
  release's fast slip and dies as the string is caught. At its full size near the catch the violin's soft notes (v25,
  tilted, bands 0.34 mm) were caught and let go 3-5 times a period, the fundamental 5 dB down and the noise between
  partials +7..+14 dB; at half the size they held, but 6 dB under today's noise. With the speed: 1.01-1.11 slips a
  period, the noise today's (10).
- *The flicker in patches*: each band's own flicker is the bands' independent draws within a Gaussian
  PJ_BOW_BAND_NOISE_L across (2 mm, as the coherence), normalised; B.flick from the patches' covariance, so the whole
  contact's flicker stays the one contact's. Independent hairs a third of a millimetre wide split the cello's ff slips
  (a capture inside the slip, 1.2-1.4 releases a period).
- *The size: a third.* The owner of the bands3 files, 2026-12-06: "noise and rosin should be probably about 1/3 of
  existing values": PJ_BOW_BAND_NOISE 1/3 (-9.5 dB: violin B4's noise between partials -53 -43 -47 -46 -40 -34 dB
  against the one contact's -44 -34 -35 -37 -30 -14; cello E3 -56 -44 -36 -36 -9 -13 against -46 -35 -28 -31 +3 -10),
  PJ_BOW_ROSIN_VAR 0.01, PJ_BOW_ROSIN_ALONG 0.0067.
- *The ribbon's coherence*: the shear between neighbouring bands K l^2 / their spacing, l = PJ_BOW_BAND_COHERE 2 mm
  (the hairs held together by the rosin over ~10 hairs; Matusiak's K a metre of width), so the ribbon is the same
  however finely cut (PJ_BOW_BAND_SHEAR N/m in its place when given; 0 loose hairs as before). Loose, the cello's
  soft C string slipped 3.4 times a period at 16 bands.
- *The hairs' springs and the shear stepped implicitly* ((I + dt yl (K w + shear)) x' = x + dt yl F; its inverse kept
  while the band's width is as it was). Forward, the shear between bands a third of a millimetre wide (tilted) was
  over the step's limit at 3 mm coherence.
- *The solve*: the give's inverse with every band sticking (the commonest step) kept while the shapes, the shared give
  and the hairs' are as they were (44 rebuilds in 288 000 steps of a held violin note); with most bands sticking,
  Y_SS^-1 from it as G_SS - G_SQ G_QQ^-1 G_QS, a solve of the others' size. Double precision kept (the sticking
  forces are differences of near-equal sums; not tried in float).
- *Alignment*: every per-band array alignas(64) (Bass.h Bands; the stack arrays too); static_assert(alignof(Bass) >=
  64); checked at run time (PJ_BAND_DEBUG prints the offsets: 0 in a solo voice and in the 24 seats). The loops are
  left to the compiler (-O3 -march=native -mprefer-vector-width=512); no hand-written intrinsics yet.

## 9. The rosin's coat (PJ_BOW_ROSIN_VAR, PJ_BOW_ROSIN_ALONG)

The owner: "perhaps they could have 'rosin' applied to them in a way that makes them have a small fixed random pattern
in them for grabbability". Each band's static and sliding friction x (1 + var z), z of rms 1, the two partly alike
(r 0.7: a thicker coat grips more and drags more), drawn once for the bow (Stream::kBowRosin by the voice: every
string under the same bow the same coat; a section's seat its own bow). Along the hair a knot every 2 cm (32 knots,
wrapping), each band's value between two knots where the string is on the hair now (the bow's travel, integrated from
its speed: the pattern under the string drifts as the bow moves and comes back with the up-bow), friction x (1 + along
x it). Defaults var 0.03, along 0.02: "a few percent"; the measured spread of rosined-hair friction across one ribbon
was not found in the literature at hand (Smith & Woodhouse 2000 measure rosin's friction against temperature, not
across a bow), so the size is chosen, not fitted. Measured on violin B4 v80 (16 bands, no vibrato; var 0 / 0.03 /
0.06): the whole contact 1.077 / 1.083 / 1.083 releases a period (the bridge band's partial slips), the first band
to let go the bridge's in 97 % either way, the sweep 167 / 163 / 152 us, the noise between partials within 0.3 dB,
the pitch within 1 c (violin B4 +9 c, cello E3 +7 c without the ear). Its effect is in the details of each period's
release; by measure it is small: it is for listening (listen/1205/bands3/).

## 10. Noise against the one contact (between partials re partials, dB, octave bands 250 Hz .. 16 kHz)

| | one contact | 16 bands (noise 1) | 16 bands, +4 dB (noise 1.6) |
|---|---|---|---|
| violin B4 v80 | -44 -34 -35 -37 -30 -14 | -46 -34 -37 -36 -31 -25 | -42 -30 -32 -32 -27 -21 |
| violin D4 v25 | -48 -39 -44 -50 -28 -10 | -49 -39 -42 -47 -26 -12 | -45 -37 -40 -43 -25 -9 |
| cello E3 v80 | -46 -35 -28 -31 +3 -10 | -46 -35 -27 -26 +2 -5 | -38 -31 -23 -23 +3 -4 |

At the default the bands' noise is the one contact's within ~2 dB up to 8 kHz (the violin's top octave 11 dB under:
the release's sweep over 16 bands rounds it), the cello's 1-5 dB over. Bow noise measured on real instruments sits
30-40 dB under the partials between them at mf (the levels here); the literature's spectra (McIntyre & Woodhouse's
"noise in bowed strings", Schumacher's) were not at hand to match band by band.

## 11. Pitch: the sharpening and the player's ear (BowPlayer::intone, PJ_BOW_PITCH_EAR)

The bands sharpen a held note (5 bands +2..+6 c, 16 bands up to +9 c on the violin's B4 and +7 on the cello's E3;
the one contact +-7). The literature's flattening (McIntyre & Woodhouse: the corner's round trip delayed by the
hair's hysteresis, flat as the force rises; Pitteroff & Woodhouse Part III study it with the bow's width) is the
one contact's too; whether the width should lessen it was not settled here. Either way a player hears where a note
sounds and rolls the finger: BowPlayer::intone listens to the string's own periods (its releases from the hair, a
line through them over 0.25 s, from 0.3 s after the key and 0.15 s after a turn), against what the hand meant (the
note, the band's tuning by ear, the vibrato's and the tremor's mean), and moves the finger 0.8 of the way over 60 ms,
again every 0.25 s, at most 25 c; the next note on the string starts with half the last correction. Not on an open
string, a harmonic, a double stop (tunePure's) or the contrabass. Violin A3 +11 -> +5..+7 c, B5 +7 -> +1 c (YIN on
the sound; the releases themselves within 1-4 c of the aim).

## 12. The contrabass: one contact

With bands its A3 and C6 read an octave up. The cause is not the bands' coupling: the string is caught once a period
(1.01 releases a period, every band; the slip 13 % of the period at beta 0.10), and no knob of the bands (K, D, the
string's short waves, the shear, the force, the flicker, N 3-7) moves it; only a rigid hair did (K 1e9 is over the
explicit spring's step limit, no fix). The strings' force on the bridge is *more* Helmholtz-like with bands: its
second harmonic -6.7 dB under the first along the bow (a sawtooth's -6), against -14.5 with one contact. The body
answers at 441.65 Hz (an admittance peak; none between 180 and 244 Hz) and radiates 440 Hz ~28 dB better than 220:
so the sound's second harmonic stands 21 dB over its fundamental (one contact 4-25 dB by velocity, already octave-
prone), and YIN's first dip under 0.15 is the octave. C6 likewise (2093 Hz near a 2146 Hz peak, +11 dB with either
model, the octave read with bands only by 1 dB). The soft held notes (A1, C2, G2 v16) 1.3-1.6 slips a period: the
release chatters (a band let go, caught 60 us later, let go again), helped by the coherence (10) and a stiffer
dashpot but not removed. The body is not this work's; the contrabass keeps one contact (and the double stops' 0.7).

## 13. Cost (user time of a 4 s note, one core, a loaded machine)

| | one contact | 5 bands | 16 bands |
|---|---|---|---|
| violin A4 | 0.15-0.22 s | 0.22-0.33 s | 0.55-0.73 s (~15-18 % of a core) |
| cello C3 | 0.13-0.21 s | 0.21-0.30 s | 0.45-0.68 s |
| strings (24 seats), C4 | 7.0 s | | 13.7 s at 8 bands a seat (3.4 cores) |

The bands' contact is ~65 % of the 16-band violin's time; the active-set iterations of the slip phase are most of it.

## 14. Where it stands (2026-12-06, night)

The cello's E3 ff "worble" at 4 s (bands15: the level in 4 dB steps, the pitch +-4 c) was the bands' noise at full
size near the catch: the string caught and let go within the slip in bursts. With the sliding flicker grown with the
slip's speed, in patches, and the hairs stepped implicitly: the level's swing over 4.0-4.8 s 1.6 dB at 16 bands, 1.3 at
8, 1.4 with one contact (bands15 4.0), the pitch steady (listen/1205/bands3/17-*).

Not yet passing with PJ_BOW_NEW=1 (the "held notes caught once a period" scans, 1.5 s notes, 0.85-1.2 releases a
period): the cello's C string at ff (v110-127: 1.2-1.6, a capture inside the slip) and, at a third of the noise, its
soft C2 v16 (3 releases a period, a stable three-slip state the attack lands in; with the noise at 1 it was caught
once a period: the noise shook it out of it), the violin's G and D at v120 with the elastic bow (1.3-1.5). The bands
are chaotic (a 1e-6 change decorrelates within ~1 s), so a single note's count flips between runs of a knob: the
counts are a basin's size more than a threshold. The ear's new rule (pressed over the most force, slipping more than
once a period is crushed, ease: PJ_SLIP_EAR_CRUSH, bands only) did not settle it. Open: the attack's gesture (the
player's way out of a whistle is the bow's speed, not its weight), the hair's own rebound in the slip (D 2.9e3 helped
the cello's ff, not its soft C).

The contrabass with bands: its A3 and C6 "octave" is the reading, not the string (12): the string is caught once a
period at every band, the bridge force's second harmonic -6.7 dB (a sawtooth's -6), and the body's admittance peak at
441.65 Hz radiates 440 Hz ~28 dB better than 220, so YIN's 0.15 threshold takes the octave; a rigid hair (K 1e9)
"fixes" it only by rounding the corner back to the one contact's (h2 -14.5 dB). Its own bow (wider, heavier; Z0 ~5x
the cello's C) keeps K w and D w per metre of hair, which scale with the width already; the shear K l^2 with l 2 mm
the same. Rendered for the ear: listen/1205/bands3/23-*, 24-*.
