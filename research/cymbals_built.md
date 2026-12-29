# The cymbals as built

Status: 2026-11-16 (second round: §4). What `src/cymbal.h/.cc` is, against `cymbal_plan.md` steps 2, 3 and 5. Step 4
(the nonlinearity) is not built. Numbers are measured with `-inst ... -seq` renders (scripts in the
session's scratchpad). `tools/test.py cymbals()` checks the main ones.

## 1. What is built

- **Six instruments, one object each, living through the song:**

| Instrument | Cymbal | Keys |
|---|---|---|
| `ride-cymbal` | 22" thin jazz ride, ~1600 modes to 16 kHz | 51 bow, 53 bell |
| `ride-cymbal-2` | 20" medium, drier ride | 59 |
| `crash-cymbal` | 16" thin crash | 49 |
| `crash-cymbal-2` | 18" thin crash | 57 |
| `splash-cymbal` | 10" splash | 55 |
| `china-cymbal` | 18" china | 52 |

  - A brush stroke is the same key 24 higher (73–83). `PJ_CYM_BRUSH=1` brushes everything.
  - Other keys (live): the tip, from the edge (low keys) to the bell (high).
- **The plate is the other session's `Plate`:** free round plate modes, the dome as one sphere's
  stiffness, hammered pairs split. Per cymbal: radius, mean thickness (jazz_drums.md §3.1), dome,
  split, losses.
- **Additions in `cymbal.cc`:**
  - **The body on the stand:** height on the felt, two tilts on the tilter, ~1.5 Hz. It is the give
    behind the stick, not a sound.
  - **The bell:** six modes of its own (a ride's from 820 Hz, T60 4.5–2 s), driven by what strikes
    inside its rim, heard as a small piston.
  - **The stick:** copied from `hihat.cc`. A tip of 12 g or a shoulder of 30 g on a Hertz contact,
    solved against the plate's own give each sample. Its three bending modes (324, 892, 1749 Hz)
    ring for ~40 ms.
  - **The microphones:** copied from `hihat.cc`. A Rayleigh sum over the plate, with 2 m_max + 16
    angles so that no diameter count aliases, times min(1, √(f / coincidence)).
  - **The choke:** a loss on the modes by their motion at 0.95 R, at least 0.3 of the middle
    mode's share (a hand covers more than a ring). The cymbal falls 45 dB in 100 ms and 69 dB in
    150 ms.
- **The player:**
  - **Ride bow:** the place drifts by phrases (stroke_placement.md §7.2: held 8–16 strokes, then
    moved, two times in three to the other side). Between moves it wanders, so no two strokes
    land on the same spot: a few mm to a cm in r, a few degrees round.
  - **Ride brush strokes:** they go continuously from the slowed tip to the thrown fan by a "lean",
    0–1. The lean is the velocity and, in a song (SongClock: the file's bar), a touch of the beat:
    2 and 4 0.04 more, 1 and 3 0.04 less, offbeats between (since 2026-12-02; see 4).
    - Share of wire ends 0.4–1.
    - Arrival speed 0.6–1× the hand's.
    - Follow-through 0–1 mm.
    - In a song, the hand's speed also ×(0.8 + 0.4 × the lean).
    - Live, the velocity alone.
  - **Crash, splash, china:** the shoulder at 0.9 R. A soft stroke (velocity < 48) is the tip at
    0.9 R.
  - **The choke:** the breath (channel pressure) is the hand on the edge. With `PJ_CYM_NOTEOFF=1`
    a note-off grabs and holds until the next stroke.

## 2. Measured

| Quantity | Built | Target |
|---|---|---|
| Ride T60, 500/1k/2k/4k/8k/12.5k Hz | 5.3 / 5.4 / 5.2 / 3.5 / 2.2 / 1.4 s (2026-12-28) | 35 % longer (`PJ_RIDE_RING` 1.35) than FluidR3's ride: 3.8 / 3.9 / 3.9 / 2.6 / 1.65 / 1.06 s |
| Ride at 250 Hz | almost no energy (below its ~440 Hz dome pitch only the weakly radiating (m,0) modes remain) | 2.9 s |
| Crash 16"/18" T60, 1k/4k/12.5k | 3.1 / 1.6–1.7 / 0.9 s | ~3 s / 1.5–2.5 s / < 1 s (jd §3.3) |
| Splash T60, 1k/12.5k | 1.7 / 0.6 s | 1–2 s |
| Ride time 200 bpm: the wash before a stroke, bar 5 over bar 1 | +3.9 dB (1 kHz), +7.0 (2 kHz), +1.7 (4 kHz) | builds |
| Wash at the end over one stroke's tail of the same age (1 kHz) | +25 dB | — |
| Ping over wash, 200 bpm | +4–5 dB (1–8 kHz) | Francis ride 12–19 dB |
| Ping over wash, Bönner's tempo (quarters 0.55 s, skip notes) | +5.6 / 6.3 / 6.7 / 11.1 dB at 1/2/4/8 kHz | 12–19 dB |
| Ride stroke centroid, 0–0.1 s / 0.3–1 s | 13.3 / 6.2 kHz | FluidR3: 9.8 → 3.5 kHz |
| Bell centroid 0.3–1 s; level against the bow at the same velocity | 2.2 kHz; +6.7 dB | pitched, cutting |
| Velocity 16 → 127 (LAFmax, A): ride stick / crash / splash / brushed ride | 30.1 / 30.2 / 32.3 / 33 dB | GM ~30 |
| Brushed ride against a stick stroke, velocity 80 | −12 to −15 dB | quiet |
| Crash centroid, first 0.1 s (v120) | 8.5 kHz (16"), 9.1 kHz (18") | brightest 3–8 kHz |
| Choke | −45 dB at 100 ms, −69 dB at 150 ms | 50–100 ms to silence |
| Level at velocity 90 (BS.1770, with the trims) | −28.2 LUFS each | the common level |
| Cost, random playing (`tools/test.py`) | ride 1150 ns/sample (5.5 % of a core), brushed 1490 (7.1 %), 18" crash 1220 (5.8 %) | < 10 % |
| Stability | fuzz 10 s on all six (and brushed), no resets | — |

## 3. What is missing or wrong

- **A simple bloom only.** Step 4's nonlinear core is not built. Since 2026-11-27 the crashes,
  splash and china have step 4c's cascade in a simple form (`PlateSpec::bloomRate`, the user's
  "sharp burst"): over a threshold (each plate's core energy at about velocity 70) the modes
  under 2.5 kHz are drained down to the geometric mean of the threshold and the stroke's own
  energy, 8 % of it kicked into 2.5–12 kHz (falling as 1/f) and those modes damped while it
  runs. At velocity 110 on the 16" crash: +5.6 dB in 3–8 kHz over the first 0.1 s, the tail
  2.7 dB lower at its own slope (8.6 s). The 3–8 kHz band flares at once, not 0.1–0.3 s later,
  and a hard ride stroke still does not wash up (the rides stay linear).
- **Too little ping over the wash** (+5–7 dB against the recording's 12–19).
  - With the measured band decays (~4 s at 1–2 kHz), a linear plate struck 2–5 times a second
    holds a wash within a few dB of each stroke's energy, by energy balance alone.
  - A stronger stick ring (`PJ_CYM_WOOD`) did not help.
  - What a real ride has that this lacks: an early, faster decay (a two-slope decay), or a ping
    carried by something that dies within tens of ms. The nonlinearity, or the true profile's
    mode shapes, may give it; to be measured on the stems' rides (cymbal_plan step 0).
- **Brighter than the recorded ride** by about half an octave in centroid.
- **The 2 kHz band decays too fast** (2.5 against 3.9 s); 500 Hz too slowly (5.6 against 3.8 s).
- **The dome pile-up (a Plate request).**
  - Every mode with a nodal circle whose flat pitch is below the dome's frequency is lifted to
    just above it. Dozens pile up there.
  - On an edge stroke their round members, monopoles, drown the rest: the crash's 400–800 Hz
    octave held all but 0.7 dB of the energy, the splash's 800–1600 Hz all but 0.1 dB.
  - Until Plate has the true profile (step 1), the crashes, splash and china take a dome a quarter
    of their real height (`PJ_CYM_DOME`, 0.25) and twice the felt.
- **The china** is a crash plate with wide-split pairs (4 %), a flatter dome and more loss up high.
  No flange.
- **No rivets** (no sizzle ride), no stick-shoulder accent sound beyond the heavier mass, no
  rocking heard.
- **The brushed ride's body** (600–1200 Hz) against its highs does not move with the lean on this
  plate (−42 to −52 dB, no trend). On the hi-hat the other session measured 11 dB between the
  slowed tip and the thrown fan.
- **Not checked end to end:** the beat emphasis (SongClock) needs `-play` with the cymbal keys
  routed in `drumFor`.

## 4. Second round (2026-11-16)

- **The brush on bronze:** 48 groups of wire ends, 2.5e-5 kg each, contact 1.2e4 N/m, `together`
  0.1 (each end bounces on its own), `tipLoss` 0.15.
  - The brush feels only the modes below 7 kHz (`BrushSpec::modes`, `PJ_CYM_BRUSHTOP`).
  - The brushed level: the brush's pushes reach the plate +20 dB (`PJ_CYM_BRUSHDB`) through an
    adapter surface. The level is in the stroke, so nothing already ringing jumps.
  - A brushed ride at velocity 80 is 11.5 dB(A) under a stick stroke; the brushed range over
    velocity is 28 dB.
- **The ride's brush strokes, landings** (summed force; bumps standing 15 % over the dip):

| Stroke | Before (24 tied ends, 6e4 N/m) | Now |
|---|---|---|
| Slowed tip, v40 | 3 landings over 2.3 ms, peak 1.9 N | 5 over 2.5 ms, 0.6 N |
| v80 | 2 over 3.1 ms, 5.2 N | 7 over 3.4 ms, 2.1 N |
| Thrown fan, v120 | 2 over 3.3 ms, 13 N | 3 over 3.8 ms, 7.2 N |
| Crash sweep, v90 | 5 over 39 ms, 15 N | 2 over 40 ms, 23 N |

  - The fan stroke's follow-through is 1–1.5 mm, not the 3–5 mm asked. At 3–5 mm the hand keeps the
    fan pressed and the landings run together: one bump over 6–8 ms, peak 5 N (v80) and 17 N
    (v120).
  - The hi-hat's 6–8 landings over 11–26 ms are not reached on the ride. The hand stops one
    follow-through after the first touch, so a wider spread only means fewer ends land.
  - The crash's sweep keeps 3–5 mm (a sweep, one long press).
- **The ride's decays:** each mode's loss times a factor by pitch (`Plate::setLoss`, `retune`).
  T60 at 500/1k/2k/4k/8k/12.5k Hz is now 3.7/3.8/4.1/2.6/1.7/1.1 s (before 5.6/4.5/2.5/2.3/1.7/1.3;
  FluidR3 3.8/3.9/3.9/2.6/1.65/1.06).
- **The ping did not move:** +6.1/4.9/6.8/10.8 dB at 1/2/4/8 kHz at Bönner's tempo (before
  5.6/6.3/6.7/11.1), against the recording's 12–19.
- **`domeTaper` does not remove the pile-up.** At the real dome height, any taper from 0 to 1.6
  leaves the crash's 400–800 Hz octave with all but 0.1–0.2 dB of the energy, and the splash's
  800–1600 Hz with all but 0.1. At a given height the taper moves the bands by about 1–2 dB. The
  crashes, splash and china keep a quarter of the real height (taper 1.4 on), felt back to 1×.
- **The beat, in a song:** the player learns where the bar is from the ride's own strokes: the
  quarters' phase, and 2 and 4 as the beats a skip note leads into (a song may start with a
  pickup).
  - On a synthetic Brush-kit spang-a-lang at equal velocities, beats 1 and 3 come out 3.0 dB louder
    and 2 and 4 2.0 dB softer than with the emphasis off (`PJ_CYM_BEAT=0`). The same holds with a
    one-beat pickup.
  - **Mended 2026-12-02** (weaknesses.md: "the brushed ride leans on 1 and 3"; the owner's default is a slight
    accent on 2 and 4, `Hihat.md`). The guess above was wrong: a skip leads into 3 and 1, not 2 and 4, and the
    beat was half the lean. Rendered, the ride alone, above 2 kHz, the first 30 ms of each stroke: the brush's
    lean put 2 and 4 +4.6 dB over 1 and 3 on the test's spang-a-lang (+6.4 with the drummer's plan), +8.1 dB on
    jazzy.mid (the plan alone +0.75), and 1 and 3 +6.3 dB on walking.mid's ride alone. Now the bar is the file's,
    as the plan's and the brushed snare's, and the beat moves the lean by ±0.04: the brush alone +0.4 dB on 2
    and 4; with the plan +1.1 (test), jazzy.mid +1.13, peace.mid (a ballad, Brush kit) +1.43 (before +2.71;
    the plan alone +1.02); walking.mid with brushes (not read as jazz: no plan, the file's own accents on 1 and
    3, -1.24 with the brush's beat off) -0.37 (before -7.51).
  - goodbait.mid selects the Brush kit only for its first 132 beats (then the Jazz, then the
    Standard kit), with five ride strokes in that part. Its brushed ride is too short to measure.
- **Cost:** ride 1060 ns/sample (5.1 %), brushed 1280 (6.1 %), 18" crash 1280 (6.2 %).

## 5. The hi-hat's continuous foot: half open (2026-12-03)

The study, the build and the numbers: `Hihat.md` 7. In short, for this file's reader:

- **The pedal is a height, 0 .. 1** (`HiHatPlayer::hold`): below 0.12 of it (`PJ_HH_REST`) the plates touch,
  pressed from the foot's 25-60 N down to the upper plate's 2 N rest (`PJ_HH_LIGHT`); above, the rod rises to
  the 6 mm open gap. Half open is the same model as closed and open (the 16 rim points, the rub, the air):
  the upper plate leans on one side of the lower and a stroke knocks it into it ~1000 times a second
  (`HiHat::knocks`, `PJ_HAT_TRACE=1`). Not a crossfade.
- **The sizzle (second round, after the owner's "half open sounds like closed"):** while the foot
  holds the plates lightly together the rims feel the plates' modes up to 14 kHz
  (`PJ_HAT_RIMTOP_LIGHT`; pressed or apart 10 kHz as before): every knock rings the highs. The first
  version's light-press rub (`PJ_HAT_RUBEXP` 0.5) is off again (1): it ate the level, and the tail was
  the open hat's low ring (716 Hz) fading.
- **Velocity 90:** the hit as loud as the open hat (-19.0 against -19.1 dB); the 3-12 kHz band at
  200 ms 7 dB under its peak (closed 56, open 6); to -40 dB closed 0.15 s, closed resting 1.1 s, half
  open (CC 102-110) 2.0-2.5 s, open 3.3 s; the tail's flatness ~0.01 (a noise) against the closed and
  open hats' lines (<0.0001); ~1400 knocks a second. The closed hat, the chick and the open hat the old
  binary's to the decimal.
- **Reached by** CC 4 on the drum channel (0 open .. 127 closed, the e-drums' way; `-seq foot CC`), K1/K2
  (looseness, opening), and the drummer's plan (`src/hatplan.h`: the lift's time, rock and pop choruses
  washier, quiet sections less open). Tests: `tools/test.py hi_hat`.
- **Cost:** random half-open playing 1840 ns/sample (8.8 % of a core, a loaded machine).

## 6. The ride's ping, the soft chick, the nonlinearity (2026-12-04)

**The ping.** Ping over wash (research/jazz_drums.md 3.6: a band's energy 0-60 ms after each stroke
over the 60 ms before; 16 bars of spang-a-lang at 109, velocity 80) at 1 / 2 / 4 / 8 kHz:

| | 1 kHz | 2 kHz | 4 kHz | 8 kHz |
|---|---|---|---|---|
| ride-cymbal before | +11.3 | +4.3 | +5.8 | +9.1 |
| ride-cymbal now | +9.5 | +5.2 | +6.3 | +9.2 |
| ride-cymbal-2 before / now | +10.5 / +9.4 | +9.1 / +9.8 | +9.0 / +9.5 | +11.9 / +11.9 |
| FluidR3, TimGM6mb, Jnsgm2, SGM (key 51) | 5.5, 5.4, 7.1, 5.9 | 5.4, 4.0, 5.8, 4.4 | 8.0, 8.6, 9.0, 11.7 | 12.4, 11.1, 15.1, 16.5 |

- **Why the metric hardly moves.** In a linear plate whose modes at one pitch share a decay, the ping
  over the wash is energy balance: what one stroke puts in against what the strokes before left
  ringing, set by the band's decay and the tempo, not by the stick's contact, the strike place or bow
  against bell. The owner's highs held 25 % longer (4 kHz T60 3.31 s against FluidR3's 2.6, 8 kHz
  2.06 against 1.65) raise the wash by ~1.5 dB at 4 kHz and ~2.5 at 8: allowing for that, the ride is
  within ~1 dB of FluidR3 at 4-8 kHz. The old ride's +11.3 at 1 kHz was the stick's wood (its 892 Hz
  mode; `PJ_CYM_WOOD=0`: +4.1).
- **What was wrong is the attack.** Of a stroke's first 60 ms at 4 kHz the recorded and sampled rides
  put 21-82 % in the first 5 ms, ours 10 % (8 kHz: 11 % against 18-41 %): the ping came late and
  smeared. Missing was the drive point's own sound: a point force on a plate pushes the bronze under
  it down as a whole, a volume acceleration F / (rho h) whatever the bending does, which below
  coincidence is the one sound it radiates at once (Cremer & Heckl; p = rho0 F / (2 pi d rho h) baffled).
  The modes' sum cannot give it: the microphones' weights are each mode's Rayleigh sum over 20
  radii, under-sampled for modes with up to ~12 oscillations along a radius (sampled finer,
  `PJ_CYM_MICR` 100-320, converged, they are 5.7 dB lower at 500 Hz, 8.7 at 1k, 9.2 at 2k, 9.0 at 4k,
  18.6 in the 8-16k band), and their `min(1, sqrt(f / fCoin))` breaks the modes' completeness. The
  under-sampling is likely the "half an octave too bright" of section 3; it is the approved timbre
  (the -4.3 dB shelf set by ear) and was left.
- **Built (`PJ_CYM_CLICK`, rides):** the blow as a monopole from the strike point, each microphone by
  its own distance and delay, through the microphones' own rule for the plate (three zero-pole pairs,
  zeros at fCoin x 0.0093, 0.056, 0.290, poles at x 0.0246, 0.125, 0.800, within 0.4 dB of
  `min(1, sqrt(f / fCoin))` from 150 Hz to 20 kHz), below c / (2 pi R) the back face's push round the
  edge (a first-order high-pass). The share in the first 5 ms at 1 / 2 / 4 / 8 kHz: 79 / 15 / 10 / 11 %
  before, 94 / 48 / 56 / 18 % now (ride 2: 80 / 29 / 9 / 12 -> 93 / 40 / 53 / 24). One stroke at 4 kHz
  falls 4.7 dB from its first 60 ms to the next (fonts 3.4-9.9). The level 0-0.4 s -33.4 dB (was
  -33.6). The band decays unchanged (3.5, 3.3, 2.1, 1.4 s). Cost within the noise (1.10 against 1.11 s
  of CPU for 20 s of ride time).
- **The stick's wood heard as a rod (`PJ_CYM_WOODRAD`, rides):** its three modes were heard alike. A
  slender rod's bending wave outruns sound above ~1.3 kHz; below, its segments cancel. Its sound per
  m/s at the tip, from the mode shapes as compact dipoles along it summed with the air's phase: 324 Hz
  0.0038, 892 Hz 0.059, 1749 Hz 0.37 Pa at the microphones: the two low ones now 0.0103 and 0.160 of
  the third (which keeps its level).
- **Tried and dropped, with figures:** the plate's radiation loss from the Lommel integrals (negligible
  below 8 kHz, 4-8 kHz mean 0.04 /s; up to 230 /s near coincidence, 15 kHz, which shortens the 12.5 kHz
  decay past its test; ping +9.6 at 8 kHz); the stick's 12 Timoshenko bending modes (319, 861, 1635,
  2600, 3714, 4943, 6254, 7624, 9035, 10472, 11927, 13391 Hz, matching fast lines in the fonts: gm.sf2
  2666 / 3562 / 4890 / 5988, Jnsgm2 2959 / 4031 / 5019 / 6085 / 7301): radiated physically they rule
  1-2 kHz (ping +18-29 dB), and coupled into the contact they take 79 % of the stroke's energy (0.019 J
  against the plate's 0.004 J, where the stiff stick gave the plate 0.021 J over 0.8 ms, 132 N peak);
  a felt ring (1-2 kHz only); a log-normal spread of the modes' losses (a worse ping, longer decays);
  the blow unshaped (+20.2 at 1 kHz, rms +2.5 dB).
- **The test's wash reading** (`tools/test.py` cymbals, "ride time builds a wash"): its band was
  filtered both ways, so the 50 ms before a stroke heard the stroke itself smeared back (bar 1's
  windows read -59..-60 dB flat, the stroke's skirt, where filtered forward only they read -82..-69).
  With the blow it read +0.9 dB; the wash itself is the old binary's (forward filter: +2.4 both,
  third-octave +12.8 both). The band is now filtered forward; the limit (2 dB) as it was.

**The soft chick (`PJ_HH_SOFTFOOT`).** Key 44's level followed the plates' landing speed, which never
went under 0.25 m/s (`closeSpeed_ = 0.25 + v`): 12.4 dB from velocity 4 to 127 in the drum table, 4-8 dB
from 40 to 127 measured here (its loudest 0.1 s, 3 seeds), the sampled sets 24. Now the foot travels at
its old speed and eases off over the rims' last 1.5 mm to land at 0.03 + 1.22 (v/127)^1.3 m/s (0.30 at
velocity 40), its weight settling onto the plates over 6 ms. From a closed hat it first lifts as gently
as still lets the clutch spring off and parts the plates by 0.5 mm in the 12 ms (less did not part them
after a hard closed stroke; a fast let-off then a slow parting rattled the pair, 6 dB louder).
Measured, its loudest 0.1 s in the first 0.16 s, re full scale:

| velocity | 4 | 16 | 32 | 48 | 64 | 80 | 96 | 112 | 127 |
|---|---|---|---|---|---|---|---|---|---|
| from the start, before | -42.0 | -41.8 | -41.0 | -39.9 | -38.8 | -37.5 | -36.3 | -35.2 | -34.2 |
| from the start, now | -55.8 | -56.5 | -54.7 | -49.6 | -44.4 | -40.3 | -37.6 | -35.7 | -34.2 |
| after a closed hat, before | -42.8 | -42.7 | -42.5 | -42.1 | -41.5 | -40.7 | -39.9 | -39.0 | -38.2 |
| after a closed hat, now | -56.5 | -57.1 | -56.6 | -54.6 | -51.0 | -44.9 | -41.5 | -39.8 | -38.2 |

Velocity 40 is 17-19 dB under 127 (test: more than 12). Under ~30 the lift's own parting is all there
is. The first touch comes 11-19 ms after the note (before 14.5-19.4). The drum table's key 44 rows
(`src/drumcal_data.h`) were measured on the old foot and are to be measured again.

**The nonlinearity: not built; its cost and plan.** How far the plate moves (the modes' rms over the
plate, and at the strike point, peak, re the thickness h): ride velocity 40 0.04 h (0.06 h at the stick),
80 0.13 h (0.20 h), 127 with the shoulder 1.07 h (2.3 h); 16" crash 110 1.8 h (4.6 h), 127 2.4 h (5.7 h).
A plate's pitch glides by ~(w/h)^2 / 10 [calc, the cubic stiffening order of magnitude]: a jazz ride
stroke (velocity under ~90) moves its modes by well under 1 %, inaudible against their 2-4 % splits; a
ride accent and every crash are strongly nonlinear, where the bloom stand-in already acts on the
crashes. Cost [calc]: the von Karman modal core is N_Psi N_Phi^2 multiply-adds a step, ~3.4e6 at a 150
mode core, 8e10 a second at 24 kHz (tens of cores); sparse tables at 10 % ~8e9 (2-4 cores); the grid
form of `research/cymbal_plan.md` 4b ~1e5 operations a step, 2.4e9 a second, 0.3-0.6 of a core (the
0.1-0.5 of `research/jazz_drums.md`), against the whole ride now 7 % (1465 ns/sample, tests). Plan, in
order: 4a the offline reference (`tools/cymbalnl.py`) to learn how many modes the 0-3 kHz result needs;
then the grid core, run only while w > 0.1 h (a jazz ride at velocity 80 grazes it, a crash lives
there), at most two at once; then the cascade 4c fitted to it, replacing the bloom.

## 7. The plate's nonlinearity built, off (2026-12-05)

`PJ_CYM_NL=1` (default 0; with it off every cymbal renders bit-identical, checked on all six, sticks,
brushes, a swirl, and a `-play` excerpt of walking.mid). `src/plate.cc` `nlBuild`, `nlForce`, `nlTick`;
`PlateSpec::nl*`.

**What it is.** Von Karman's plate in Touzé, Thomas and Chaigne's modal form, over the plate's modes
under 1.5 kHz (the core: 113 modes on the 16" crash, 159 on the 22" ride). The stress function is
expanded in the free plate's in-plane modes (clamped biharmonic shapes, Psi = Psi_r = 0 at the edge),
up to 2.2 x the core's top wavenumber (~200). The tables H_n,ij = int Psi_n L(Phi_i, Phi_j) (and the
dome's rows G_n,i = int Psi_n L(Phi_i, z0), the dome's curvature as the linear plate's, tapered) are
integrated at construction: the radial parts on 400 points from the modes' own Bessel shapes, the
angular parts exactly (three cosines). The energy is E h / 8 sum (Q_n^2 + 4 Q_n D_n) / zeta_n^4, the
force minus its gradient: energy kept by construction. The membrane energy's quadratic part is the
dome's linear stiffness, already in the plate's pitches, so it is left out; where the tables' own dome
stiffness exceeded the linear plate's lift (ratio 1.0-1.7 on the crash's modes with nodal circles) the
rest pulled the plate apart (blew up at velocity 110 in 10 ms): each angular order's dome rows are
scaled so their stiffness stays under 0.85 of the lift (largest eigenvalue), the energy bounded below.
Entries under 1 % of the strongest (at equal energy per mode) dropped: 6006 entries on the crash (of
34322; 0.3 % kept the same character at 4x the cost, 3 % changed it). Run every 4 samples on the core
predicted midway (q + v t), the force held: held from where the core was, it lagged and blew up at 2;
given at once as a kick it rang at fs / 4 (the 1 s centroid 1.4 -> 10 kHz); 8 blows up. Gated on the
core's rms motion over 0.1 h, held 0.1 s.

4c, the cascade above: the core's top half octave (1.06-1.5 kHz) loses 3e8 x (its rms motion / h)^4 1/s
(its motion ~0.02 h at a crash's start, 0.007 h at 1 s: the fourth power lets the hand-off fade as the
crash calms; the square kept feeding the highs at 1-2 s, +19 dB at 8-16 kHz), and 0.3 of what that
takes is kicked into 1.5-12 kHz falling as 1 / f (its own stream, `Stream::kPlateCascade`). It takes
the bloom's place.

**Measured (16" crash, on against off = the approved bloom; ana in the session's scratch):**

| velocity | 3-8 kHz 0-0.1 s | 3-8 kHz 0.2-0.5 s | 0-1 s | at 3 s | T60 2-6 s | centroid 0-50 / 50-300 ms / 1 s |
|---|---|---|---|---|---|---|
| 60 | +0.4 | +1.5 | +0.7 | +4.9 | 9.9 (8.5) | 7702 / 6876 / 825 (8261 / 7249 / 1338) |
| 90 | -2.0 | +2.0 | +0.3 | -0.5 | 9.9 (8.5) | 8070 / 7638 / 2499 (8802 / 8382 / 1973) |
| 110 | -1.2 | +3.0 | +1.2 | +7.3 | 8.2 (8.5) | 8234 / 8219 / 5263 (8724 / 8359 / 2644) |
| 127 | +1.2 | +4.6 | +3.5 | -3.3 | 8.9 (8.5) | 8639 / 8419 / 5586 (8724 / 8425 / 3085) |

The flare at once is gone into a swell held ~0.3 s (velocity 110, 3-8 kHz in 20 ms steps: -23 dB flat
to 0.2 s, -24 at 0.3, -28 at 0.6; the bloom -21 at 20-60 ms then falling; the linear plate -25 falling);
no peak after 0.1 s (the plan's check): the linear stroke's own start is already the brightest moment
(centroid ~8 kHz), the nonlinearity holds it up rather than lifting it later. The core alone (no 4c)
moved energy from the lowest modes (20-200 Hz, struck hard at the edge, ~0.5-1 h for seconds) into
300-700 Hz (+9-10 dB there for 2 s) and hardly touched 3-8 kHz (+0.3-1.6 dB). The tail is chaotic: its
level at 3 s scatters -3 to +7 dB from stroke to stroke; the 2-6 s slope stays (8.2-9.9 s against 8.5,
never shorter than -4 %). 60 s of random playing on all six: no blow-up, no reset.

**The rides** (spang-a-lang at 109, ping over the 60 ms before, strokes 2-10, 1/2/4/8 kHz): velocity 80
+14.3 / 7.8 / 7.9 / 9.7 off, +14.3 / 7.9 / 7.9 / 9.6 on; 110 +14.3 / 7.8 / 7.9 / 9.6 off, +14.6 / 7.8 /
7.8 / 8.9 on. The wash at 1 kHz, bar 4 over bar 1: +10.0 -> +11.6 dB (80), +10.1 -> +11.4 (110). The
nonlinearity does not give the recording's 12-19 dB ping: it builds the wash a little more, if anything
lowering the ping (8 kHz -0.7 dB at 110). The two-slope decay remains the open cause.

**Cost** (CPU per sample, -fuzz 10, lightly loaded): ride 1375 -> 2500 ns, crash-cymbal-2 1812 -> 3875 ns,
a 16" crash struck at 127 every 2 s 708 -> 2875 ns: ~2.2 us a sample (~10 % of a core) while it runs,
inside the plan's 0.3-0.6 core. Off: unchanged (tests: 1302-1818 against 1311-1827 ns).

**Not done:** 4a's offline reference (`tools/cymbalnl.py`) and its checks against the published plates;
"at most two cores at once"; a level trim for it (on, the crash is up to +3.5 dB over its first second).
Not heard yet.

## 8. The nonlinearity's run made cheap (2026-12-05)

On by default since this morning, `PJ_CYM_NL` doubled the cymbals' cost and the three real-time checks
failed. Its sound is untouched: every render below is **bit-identical** to the build before (all
samples equal, max difference 0, i.e. -inf dB under the peak): `-inst crash-cymbal -seq 'on 49 110 wait 7'`,
the ride (51) and the china (52) likewise, crash-cymbal-2 struck three times, the ride brushed three
times, the 16" crash with `PJ_CYM_NL=0` (the bloom), a hi-hat sequence, with the cache cold and warm,
and with the vector run compiled out (the entry-by-entry loops). The system is chaotic: a force summed
in another order (still float, ~1e-7 apart) drifted to -29 dB (crash-cymbal-2) and -18 dB (brushed
ride) under the peak within seconds, so nothing was reordered; no knob, nlEvery or nlCore changed.

What changed (`src/plate.cc`, `src/plate.h`, the microphones in `src/cymbal.cc`):
- `nlForce` (47 % of crash-cymbal-2's time): the scatter `f[i] += g q[j]; f[j] += g q[i]` became, per
  core mode, its terms in the order the scatter added them, summed sixteen modes at a time (`nlPack`,
  `nlForceVec`); Q and D sixteen Airy modes at a time in the grouping gcc gave the old loop (two running
  sums over blocks of four, then the rest one by one). The core and c are looked up in registers as
  256-float tables, 64 at a time, by byte permutes over the floats' four byte planes (AVX-512 VBMI; the
  CPU's gathers measured slower than scalar loads). ~18.2k -> 10.4k instructions a sample on the 18"
  crash (all of the plate's step), nlForce ~10 -> ~1.7 us a run. Without AVX-512 VBMI, or past 255 core
  modes or 128 Airy modes, the old loops run.
- The set-up (~0.5 s, 25-45 % of a 10 s check): the plate's tables (its modes' roots, the
  nonlinearity's integrals) and the microphones' sums are a function of the spec alone; kept in memory
  and in `~/.cache/pajupilli/plate-*.bin`, `cymbalmic-*.bin` (keyed on this binary and every input
  exactly, as the calibrations are; `PJ_NOCALCACHE` bypasses the disk). Warm: 0.55 -> 0.00 s.

The checks, `-fuzz 10`, CPU per sample (min of 3, the machine at load ~25):

| check | before | after (warm) | after (cache cold) |
|---|---|---|---|
| ride-cymbal, random playing | 2354 | 1125 | ~2400 |
| ride-cymbal, brushes | 2958 | 1396 | ~2550 |
| crash-cymbal-2 | 4208 | 2188 | ~2800 |

`tools/test.py cymbals` alone: 912-968, 1314-1403, 1645-1745 ns (limit 2500). What is left of
crash-cymbal-2's time: the brush/stick contact (`Brush::step`, 37 %), nlForceVec 25 %, the output sum
13 %, the linear step 11 %, nlTick 5 % (its kicks' Rng draws, kept as they are).
