# Making the models faster: what has worked, what has not

2026-11-25. Collected from speed work in pajupilli (the pads review, the pow conversion, the
piano and synth-strings passes) and in puhuja (LEARNINGS.md "Speed", OPEN_TECHNICAL.md section 5).
Every number was measured in the place named; none is a general promise. The same file is kept
in both repos (`~/pajupilli/SPEED.md`, `~/puhuja/SPEED.md`): add a finding to both.

## 1. Measuring

- **Profile first.** Guesses are wrong. In puhuja the wave-propagation loops, the obvious kernel,
  are under 5 % of a render; the fold model is 26-28 %, the per-sample control function 14 %. In
  pajupilli's pads the cost was in things recomputed around the filter, not in the filter.
- **Count instructions, not time, on a loaded machine.** `perf stat -e instructions:u` repeats to
  a few parts per million; cycles moved 23-31 G for one binary (puhuja). Wall time with nine
  agents running was good to about ±5 % even as the minimum of several runs (pajupilli).
- Instructions miss cache misses and store-forwarding stalls (section 4), so confirm a win in
  time once on a quiet machine.
- **A unit to compare by:** ns per sample per voice (pajupilli's pads: 177-500), G instructions
  for a fixed render (puhuja's Kennedy: 266.7 -> 246.3; pajupilli's 34 s piano sequence:
  331 -> 181).
- **For live playing the worst block counts, not the mean.** A 64-frame block has 1.33 ms; the
  halo pad at 32 voices has a mean of 90 % of real time and a p99 of 1.50 ms: over.
- **Keep the binary from before the change** and compare the output with it: identical, or the
  difference in dB. A microbenchmark of one function says little about a render: pow ~16 ns
  alone, 45 ns on the loaded machine.
- **On a machine loaded past its cores, time the calls, not the render** (pajupilli, 2026-12-14):
  `PJ_KERNEL_TIME=1` (`src/kerneltime.h`) prints each timed kernel's calls, 10th percentile,
  median and mean at exit. A render's cycles swung ±30 % from run to run at load 85-110 on 32
  threads; the median call held within about 5 %. Whole renders are compared interleaved (old,
  new, old, new), three rounds.
- **A new binary's first run is not a timing**: it calibrates (an orchestral cut 107 s of CPU
  against 6.6 s warm). Run twice, time the second.
- **Line profiles of one file:** compile that file alone with `-g`, link it with the usual
  objects, `perf annotate -l`. A whole `-g` build is not needed.
- **Start-up is its own measure:** a 0.1 s note of each program. A piece is short notes on many
  instruments; a string program spent 1.6 s before its first sample.
- Two test runs at once share temporary files in pajupilli (`tools/.swirl.mid`,
  `tools/.fretlessboard`) and fail each other. One at a time.

## 2. The cheapest wins: do it less often

These gave the largest gains and most keep every bit.

| What | Where | Gain | Output |
|---|---|---|---|
| Constants of a mode recomputed every 16 samples, cached per strike | pad-metallic `controlStep` | 381 -> 266 ns (-28 %) | identical |
| Coefficients recomputed every block, skipped when nothing changed | pad-choir `Singer::coefs()` | 358 -> 305 ns (-15 %) | identical |
| A slow gain (0.1 s glide) computed per sample with pow and cbrt, moved to every 16 samples | pad-halo's compressor | 542 -> 360 ns (-32 %) | -68 dB |
| A system that has become linear treated as linear | the piano's seated dampers (`PJ_PIANO_DLIN`) | 331 -> 181 G | -46 dB |
| Several sums over the same data in one pass | the piano's `feltSums` | (part of the above) | exact |

- Ask of each line in the sample loop: how fast does its input change? Envelope, wander, a
  knob: control rate. A note's pitch and build: once per note.
- When a control-rate value steps, slew it, or the step is a click (the pads' resonance wander
  steps the gain once a block; puhuja's clicks are the same fault).
- Voices that are silent should cost nothing. Pajupilli's circuit voices run idle and released,
  on one thread: not fixed yet.
- No allocation in the audio path (`Ensemble::block` allocates every block; `Lead::side_` grows
  by `push_back` per sample: not fixed yet).

## 3. Mathematical functions

Measured alone on this machine: `pow` ~16 ns, `exp(y * log(x))` ~10 ns, `cbrt` ~14 ns,
`exp` ~5 ns.

- **`pow` with a variable base is the slow one.** Pajupilli: `fastPow(x, y)` in `src/vmath.h`
  (`exp(y * log(x))` for x > 0, `std::pow` otherwise), within ~1e-15 of `pow`; renders equal in
  float32 but for the violin (-102 dB).
- **What the compiler already does** (GCC, `-ffast-math`): a constant base becomes `exp` or
  `exp2`; exponents that are multiples of 1/4 (2, 3, 1.5, 0.25, -0.5) become multiplies and
  square roots. Rewriting those by hand wins nothing. Without `-ffast-math` (puhuja) do not
  assume it: look at the assembly.
- **Converting 372 pows did not speed up a render** in pajupilli: nearly all sit at note-on or
  control rate. Find the pows in the sample loop first (puhuja: `powf` in `setAreas` was 4 % of
  the time; four square roots replaced it).
- Use the fast forms that exist: `std::tanh` where `fastTanh` would do cost 8 % on two pads.
- An `exp` that the model needs per sample is a floor: the ladder filter's 11 `exp` are 52 % of
  a lead voice, and inlining `exp` did not help.
- Divisions: 3.5 % of a puhuja render, most divisors changing every step. Little there.
- `-ffast-math` lets glibc swap `exp` / `log` / `pow` in vectorised loops for libmvec, so an
  unrelated edit can change the rounding. Puhuja builds without it for that reason (and `-O3`
  without it was faster there: 1.34 against 1.70 s). Pajupilli builds with it.

## 4. Vector code

- **Check, do not assume:** `-fopt-info-vec-missed`. A `bool` test on the loop index kept a
  16-lane loop scalar; computing every lane and blending the special ones to zero vectorised it
  (puhuja).
- **Store-forwarding:** a scalar loop reading single floats from a row just stored as a whole
  vector waits for the store. One such line was 7 % of a puhuja render. Keep whole vectors (a
  lane shift inside the register).
- Denormals: checked in pajupilli's pads, fine in both builds.

## 5. Keeping the bits

- **Bit-identical changes first, in their own commits.** They need no listening.
- What keeps the bits: caching a value computed by the same expression; hoisting a quotient with
  a constant divisor, written the same way. What changes the last bit: `x * (1/c)` for `x / c`;
  regrouping a product of constants; `x * x` or `sqrtf` for `powf` (differs for about 0.07 % of
  floats); `exp(y log x)` for `pow`.
- **In a chaotic model a last bit is a new performance.** Puhuja's folds decorrelate within a
  second, so every such change is a new draw of the same reading and has to pass the gate.
  Collect them and gate once. In pajupilli most instruments stay within -100 dB and a comparison
  of the renders is enough.
- Stored reference binaries depend on the system's libm: link it statically or record the
  toolchain (puhuja, open).

## 6. Build flags

- Profile-guided optimisation: 17 % slower (puhuja). Link-time optimisation: 3 % faster, and the
  build faster. In pajupilli neither gave anything (section 7); `make trial TRIALFLAGS="..."`
  builds a second binary (`pajupilli-trial`) beside the usual one for such tries.
- Pajupilli: `-O3 -march=native -mprefer-vector-width=512 -ffast-math -fno-finite-math-only`,
  and a scalar `-O2` build to compare with.
- Puhuja: `-O3 -march=native -fno-math-errno -fno-signed-zeros -fno-trapping-math
  -ffp-contract=off`.

## 7. Pajupilli's pass of 2026-12-13 to 15

From the findings list `hpc-avx512-findings.md` (its "Status" section says which finding is
which) and from profiles of 128 programs. CPU seconds per second of sound over the pass, on the
loaded machine: strings 2.95 -> 1.82, pad 0.65 -> 0.55, organ 0.47 -> 0.32, choir 0.27 -> 0.23,
oboe 0.12 -> 0.07, piano 0.43 -> 0.44 (not touched).

### What worked

| What | Where | Gain | Output |
|---|---|---|---|
| Sound sent to where it will be heard, not fetched from where it was made: each source's fresh block added into the microphone's ring at the path's delay ahead, instead of every path reading up to twelve 64 kB rings | `Room::block` (`PJ_ROOM_EMIT`) | the block's share of a 20-seat string section about 25 % -> 10 %; it held 57 % of the render's cache misses | -102 dB; heard, "no big difference" |
| Four accumulator chains a microphone instead of one (each multiply-add waited 4 cycles for the one before) | `Room::block` | 516-542k -> 432-446k ticks a call | -135 dB |
| A cluster of paths whose gains are one path's by a ratio: that path's weighted block scaled, not weighted again | the walls' scattered clusters | 301k -> 189-196k ticks | -167 dB |
| The mixing matrix (Hadamard, 32 lines) as masked stages in two registers; a source's paths listed once for all its parts | `Room::block` | 89-92k -> 68-70k ticks under one oboe | identical |
| Accumulators kept in registers across a loop of calls (a store-to-load round-trip each) | the room's taps | (part of strings 2.83 -> 2.3) | identical |
| A list of what is awake instead of a walk over everything asleep | the organ's pipes (`OrganModel::watch`) | a passage 4.03 -> 2.86 s; an idle enclosure 600 -> 43 ticks | identical |
| `tanh` from a table of 2^(k/64) and a short polynomial, no call | the synths (`tableTanh`, `src/vmath.h`) | a pad note -11 % instructions | identical file |
| A division a mode kept as a stored quotient | the strings' `stepModes` | (part of strings 2.83 -> 2.3) | identical |
| What is built the same way at every start kept on disk | body modes (an eigenproblem), reed tuning tables, the accordion's ear, the organ room's paths (`loadBuildCache`, `src/plate.h`) | a 0.1 s note: strings 1.58 -> 0.15 s, reed organ 0.87 -> 0.00, bandoneon 0.83 -> 0.00, accordion 0.61 -> 0.00, an organ plan 0.73 -> 0.23 | identical |
| The caches know the binary by its contents (the linker's build ID), not its size and time | every cache in `~/.cache/pajupilli` (`binaryIdentity`) | a relink or a rebuild of unchanged sources: 107 s -> 6.6-7.0 s on the first render | identical |

- **Memory traffic before arithmetic.** The largest win of the pass was the order of memory
  access (send, not fetch), not a faster formula.
- **A cache's key holds everything its value reads and nothing else.** The organ room's paths
  read no knobs: with the knobs in the key every knob combination wrote 16 MB again.
- The start-up caches and the build ID are on the branch `speed-findings`, not yet on `main`
  (2026-12-15).

### What did not work (measured, left out)

| What | Result |
|---|---|
| Link-time optimisation | -6 to +5 % on six passages, within the noise; the organ's bits change (-77 dB) |
| Profile-guided optimisation, and hot/cold splitting with it | -1 to -2 % on strings and choir; `Piano::sample`'s median the same; a profile to keep fresh in a tree several sessions build |
| The piano's strings a block at a time | not possible: strings and board exchange force and motion every sample |
| The bowed strings' file with other flags (no unrolling, 256-bit vectors, no SLP, -O2) | `stepStrings` 1462-1505 ticks in four of five, 1806 with 256-bit vectors |
| 1 / sqrt by an estimate and Newton steps in the string modes | no faster by the median |
| A run's caller sleeping instead of spinning for the items others took | woken through the pool's shared condition: 5.2 s against 2.4 s on four cores (every finished run woke every sleeper); parked on its own slot: CPU 6.5 -> 5.1 s on an orchestral cut but wall time 2.57 -> 2.80 s, nothing on strings and organ |
| Voices handed out heaviest first; the sleepers woken with one call | no change: the parallel phase is as long as its slowest voice |
| Idle workers spinning 100-2000 us before they sleep | CPU x3 to x8, wall time longer |

- **More threads, more CPU, little time.** Organ: 2 threads 1.30 s wall and 1.7 s CPU, 32
  threads 1.5 s and 4.2 s. Orchestral cut: 2.6 s wall either way, 4.8 against 6.7 s CPU. Only
  the 20-seat string section gains: 4.7 -> 2.6 s wall for 8.0 -> 13.5 s CPU. `PJ_THREADS=2`
  costs little on a shared machine; the default (the cores, at most 32) was left.
- A third of a many-part render's CPU is the callers' pause loops (`TaskPool::run` shows as its
  caller, `playMidiFile`, in a profile). It is CPU, not time: see the table.

## 8. Open

- Pajupilli: the three pad wins of section 2 are measured, not applied (`review/pads.md`);
  idle voices; allocation in `Ensemble::block` (its "who is playing" string is built every
  block). (`tanh` in `lead.cc`: done, section 7.)
- Pajupilli, after the pass of section 7 (paused 2026-12-15):
  - `Piano::sample` is flat (28 % of an orchestral cut, 7.8 % over 128 programs): no line
    stands out; nothing tried inside it.
  - The room is serial on the caller's thread: 0.54 s of a string section's 2.4 s of wall time.
    Its delay network and its early sound do not read each other within a block and could be
    two tasks; `Room::beamGains` (0.18 s there) is a scalar loop over a source's paths.
  - A true recalibration (code changed) is the wind models played for trial notes:
    `Bore::step` 21 %, `Tube::radiate` 13 %, `estimatePitch` 6 % of 107 s.
  - Start-up left: the orchestra hit 0.78 s, the melodic tom 0.43 s (Bessel functions), the
    harmonica 0.2 s, the tubular bells 0.2 s.
  - Looked at and left for a few per cent each: the guitar amplifier's `std::cbrt` (20 % of a
    picked bass), the rotary speaker's and the tonewheels' trigonometry, `Room::moveParts`,
    `Lead::events`.
  - `~/.cache/pajupilli` held about 101 000 files, 2.8 GB (86 000 calibrations): nothing
    removes the files of binaries that no longer exist.
- Pajupilli's synth strings went from 1856 to 1105 instructions a sample (within -146 dB) in
  another session; what did it is not written up here.
- Puhuja: the fold model (`StringFolds::step`, 28 %) and the tract substeps (17 %) are what is
  left; `make bench` on instructions beside output md5s.
- **An `if` around the stores keeps a loop scalar** (puhuja, 2026-12-24, ef84fe5): the line's two loss loops ran one section at a
  time, 36 % of a render; computing always and choosing the stored value (`x = on ? new : old`) made them 16 at once. Ask the
  compiler: `-fopt-info-vec-missed`. With the fold tables rebuilt only when an input changes: CPU time x 0.62 for speech, x 0.72 ..
  0.76 for a singer in pajupilli, the samples identical.
- The click guards for puhuja cost about +3.6 % (`CLICKS.md`).
