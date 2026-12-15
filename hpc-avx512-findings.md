# Pajupilli HPC & AVX-512 Code Review Findings

This document collects concrete, assembly- and code-verified optimization findings from the 101-expert HPC/AVX-512 team (`high-performance-team.md`), structured for an orchestrator to prioritize and fix. Each expert runs as a strict, dedicated individual pass without pooling, continuing sequentially through all 101 experts without stopping early.

## Status (2026-12-15; the speed pass is paused)

What was done with these findings in the pass of 2026-12-13 to 15, what was tried and left, and
what was not touched. The measurements, the method and the lessons are in `SPEED.md`, sections 1
and 7; each commit message carries its own numbers. A finding not named here was not looked at.

### Done

| Finding | What | Commit | Result |
|---|---|---|---|
| `EXP15-1`, `EXP02-1`, `EXP17-1` | `Room::block`: the microphones' accumulators in registers, the ring's block-wide copy, masked `n < 32` tails | `fca2380` | part of strings 2.83 -> 2.3 CPU s per s; same bits |
| `EXP12`, `EXP20` | `Room::block`: four accumulator chains a microphone | `3c62489` | 516-542k -> 432-446k ticks a call; -135 dB |
| `EXP93-1` | per-kernel timing, `PJ_KERNEL_TIME=1` (`src/kerneltime.h`) | `3c62489` | the median call holds within ~5 % under load |
| `EXP69-1` | the room's Hadamard transform in registers | `555e05f` | 89-92k -> 68-70k ticks under one oboe; same bits |
| `EXP06-1` | the organ's watch lists (awake pipes only), the sounding pipes listed once | `043f04f` | organ passage 4.03 -> 2.86 s; same bits |
| `EXP53-1` | the synths' `tanh` without a call (`tableTanh`) | `555e05f`, `de9c26d` | a pad note -11 % instructions; same file |

Not from a finding, found by profiling in the same pass: the room's early sound sent instead of
fetched (`8eef286`, `PJ_ROOM_EMIT`, the largest win: the block's share of a string section about
25 % -> 10 %); the scattered clusters by their mirror path's block (`555e05f`); the delay lines'
filters sixteen abreast (`8eef286`); the start-up caches (body modes, reed tuning tables, the
accordion's ear, the organ room's paths) and the caches keyed on the binary's build ID (branch
`speed-findings`, not yet on `main`); `make trial` for flag tries (`12476dd`).

### Found already in the source when the pass began

`EXP04-1` (the resampler's forward-indexed taps), `EXP37-1` (a block-level `processLoop` instead
of a virtual `sample()` a sample), `EXP58-1` (the shared decimator tap cache), `EXP81-1`,
`EXP82-1` (the task pool's `openMask_`, cache-line padding), `EXP68-1` (`estimatePitch`'s float
inner loop), `EXP101-1` (the fused membrane step). No before/after numbers were kept for these.

### Tried and left out (measured)

| Finding | What | Result |
|---|---|---|
| Expert #33 | link-time optimisation | -6 to +5 % on six passages, the noise; the organ's bits change |
| Expert #34, `EXP39-1` | profile-guided optimisation, hot/cold splitting | -1 to -2 % on strings and choir, nothing in the kernels |
| `EXP26-1` | the piano's strings a block at a time | not possible: strings and board coupled every sample |
| `EXP54-1` | the string modes' 1 / sqrt by estimate and Newton steps | no faster by the median |
| Expert #9 (width), #98 (flags) | the bowed strings' file with 256-bit vectors, no unrolling, no SLP, -O2 | no gain; 256-bit slower (1806 against 1462-1505 ticks) |
| `EXP87-1` | heaviest jobs first, tried where the voices are handed out (`Ensemble::block`), not in `midifile.cc` | no change: the phase is as long as its slowest voice |
| `EXP83-1` (in part) | the thread count swept (2, 4, 8, 16, 32) | more threads cost CPU for little time (`SPEED.md`); the default left; nothing CCD-aware built |
| (task pool, not a finding) | a caller that sleeps instead of spinning; one wake call; workers spinning before sleep | CPU -22 % on one passage for +9 % wall time; the others nothing or worse |

### Not done

- `EXP16-1`, `EXP38-1`, `EXP21-1`: the organ's per-sample `decOn` / `os` branches and its
  remaining items of roadmap point 2.
- `EXP01-1`, `EXP01-4`, `EXP11-1`, `EXP14-1`: the register spills and shuffles in
  `Bass::bandContact` and `Plate::nlForceVec` (roadmap point 4). `bandContact` is 0.4 % of an
  orchestral cut's profile.
- `EXP10-1`, `EXP22-1`, `EXP23-1`, `EXP24-1`: the piano's stride padding, alignment hints and
  half-precision tables (roadmap point 6). `Piano::sample` is flat in the line profile; nothing
  was tried inside it.
- `EXP31-1`, `EXP101-2` and every finding not named above: not looked at.
- The roadmap's eight points: 1 was already in; 2 the scan done, the branches not; 3 done;
  4 not; 5 `EXP04-1` already in; 6 not (`EXP26-1` impossible); 7 done or already in; 8 the mask
  and padding already in, the rest tried without gain.

---

## Expert #1: Dr. Sanna Lindqvist — 512-Bit `zmm` Register Allocation & Spill Prevention Specialist

**Principle**: *"Every `vmovups [rsp+...]` inside an inner loop is a confession that you unrolled too greedily."*

### Audit Summary (`g++ -O3 -march=native -mprefer-vector-width=512 -ffast-math -fno-finite-math-only -std=c++17 -S`)

| File | Total `zmm` lines | `zmm` stack spills/reloads | Status |
|---|---:|---:|---|
| `src/bore.cc` | 252 | 1 (setup `buildU()`) | **Clean** (`Bore::step` / `stepNonlinear` = 0 spills) |
| `src/piano.cc` | 1,272 | 49 (32 `stretch()`, 15 `build()`, 2 `keepRegions()`) | **Clean hot loop** (0 spills in modal stepping) |
| `src/bars.cc` | 1,059 | 21 | Mostly setup/init |
| `src/membrane.cc` | 132 | 3 | Minor |
| `src/rotary.cc` | 98 | 13 | Minor |
| `src/brush.cc` | 182 | 35 (31 in `dots<8>`) | **Hot-loop spills** |
| `src/plate.cc` | 1,748 | 78 (40 in `nlForceVec`, 32 in `nlPack`) | **Hot-loop spills** |
| `src/room.cc` | 1,384 | 228 (106 in `block<16>`, 69 in `block<32>`) | **Hot-function spills** |
| `src/bass.cc` | 4,096 | 466 (249 in `bandContact`, 49 `bend`, 33 `dcStep`, 29 `stepStrings`) | **Severe hot-loop spills** |

### Actionable Findings

- **[EXP01-1] `src/bass.cc` (`Bass::bandContact`, `Bass::stepStrings`) — Severe `zmm` Register Spilling**:
  - `Bass::bandContact` has 249 `zmm` stack spills/reloads (`vmovaps %zmm3, -14832(%rbp)`, stack-reloaded `vbroadcastss`s, ~15 KB stack frame) and `Bass::stepStrings<false,false,true>` has 29 spills.
  - **Fix**: Split `bandContact` into smaller single-purpose phases or cap loop unrolling (`#pragma GCC unroll 2` / smaller accumulator batches) so live `zmm` registers stay <= 28.
- **[EXP01-2] `src/room.cc` (`Room::block<16>`, `Room::block<32>`) — Monolithic Function Spilling**:
  - `Room::block<16>` (106 spills) and `Room::block<32>` (69 spills) inline ring buffering, directional dipoles/beams, early reflections, allpass diffusers, and the 16/32-line Hadamard FDN into one function.
  - **Fix**: Factor the early-reflection pass and the FDN/diffuser pass into separate `[[gnu::noinline]]` (or tightly scoped) helper functions so each phase has all 32 `zmm` registers.
- **[EXP01-3] `src/brush.cc` (`dots<8>`) — 16 Live Accumulators Exceeding 32 `zmm`s**:
  - `dots<8>` holds 8 `z` and 8 `dz` `zmm` accumulators simultaneously plus operands and reduction temporaries, spilling `%zmm0` to `576(%rsp)`..`768(%rsp)` (31 spills).
  - **Fix**: Test `W = 4` (`dots<4>`) or process `z` and `dz` in separate 4-accumulator groups (matching `pajupilli-scalar` parity).
- **[EXP01-4] `src/plate.cc` (`Plate::nlForceVec`, `Plate::nlPack`) — Modal Nonlinearity Spills**:
  - `nlForceVec<QBIG, CBIG>` has 40 `zmm` spills (`%zmm1`, `%zmm31` to `(%rsp)`).
  - **Fix**: Split quadratic and cubic coupling passes or reduce simultaneously live broadcast constants.

---

## Expert #2: Dr. Kenji Takahashi — AVX-512 Masking (`k0`–`k7`) & Predicated Tail-Loop Architect

**Principle**: *"A scalar tail loop is just a branch misprediction waiting for an odd array length."*

### Actionable Findings

- **[EXP02-1] `src/room.cc:720-755` (`Room::addRun`, `addRamp`, `addRun2`) — Scalar Fallback When `n < 32`**:
  - `addRun`, `addRamp`, and `addRun2` branch on `if (n == Room::kBlock)` and fall back to scalar loops for `n < 32` (which occurs whenever `diffLen_ < 32` in small rooms or on partial blocks).
  - **Fix**: Replace the scalar `else` branch with AVX-512 opmask predication (`__mmask16 m0 = n >= 16 ? 0xffff : (1U << n) - 1;`, `__mmask16 m1 = n > 16 ? (1U << (n - 16)) - 1 : 0;`) so every `n` from 1 to 32 executes in 2 branchless `zmm` FMAs.
- **[EXP02-2] `src/voice.cc:424-425` (`Voice::core` Gain Scaling) & `src/ensemble.cc:1462` (`mix_` Scaling)**:
  - Short block tail loops (`n % 16 != 0`) emit scalar cleanup loops. Using `_mm512_maskz_loadu_ps` / `_mm512_mask_storeu_ps` with `_cvtu32_mask16((1U << rem) - 1)` eliminates scalar tail branches and reduces code size.
- **[EXP02-3] `src/piano.cc` (`Piano::feltSums`, `Piano::step`) — `kmov` Usage**:
  - `piano.cc` uses `kmov` (20 occurrences) for mode-count tails (`s.use` rounded to 16), which is good; extending explicit `(s.use + 15) & ~15` padding to `Bars` and `Bass` modal loops will similarly eliminate scalar tails.

---

## Expert #3: Dr. Haoran Zhang (张浩然) — Embedded Broadcast (`{1to16}`) & Memory-Operand Folding Expert

**Principle**: *"The fastest register is the one you never had to allocate (省下即赚到)."*

### Actionable Findings

- **[EXP03-1] `src/room.cc`, `src/bass.cc`, `src/plate.cc`, `src/piano.cc` — Near-Zero `{1to16}` Folding vs. Hundreds of `vbroadcastss` Instructions**:
  - Assembly audit shows `{1to16}=0` in `bore.cc`, `room.cc`, `plate.cc`, `voice.cc` (and only `1` in `piano.cc`, `7` in `bass.cc`), while `vbroadcastss` appears **234 times in `room.cc`**, **216 in `bass.cc`**, **171 in `piano.cc`**, and **40 in `plate.cc`**.
  - Because GCC hoists scalar floats into `zmm` registers via `vbroadcastss` instead of folding `{1to16}` memory operands into `vfmadd213ps`, `room.cc` and `bass.cc` suffer massive `zmm` register pressure and stack spills (see EXP01-1, EXP01-2).
  - **Fix**: For hot loops with many scalar coefficients (e.g., `Bass::bandContact`, `Room::block`), pass/store coefficients in an `alignas(64)` struct in L1d memory or use explicit `_mm512_fmadd_ps(vec, _mm512_set1_ps(*coefPtr), acc)` where the compiler can emit `vfmadd213ps zmm, zmm, dword ptr [ptr]{1to16}`, freeing `zmm` registers.

---

## Expert #4: Dr. Priya Subramanian — Cross-Lane Shuffle, Permute & `vpermt2ps` / `valign` Specialist

**Principle**: *"Data movement is the real compute; arithmetic is just the punctuation."*

### Actionable Findings

- **[EXP04-1] `src/voice.cc:118` (`Resampler::process`) — Backwards Indexing `x[-k]` Prevents `zmm` Vectorization**:
  - `Resampler::process` computes `for (int k = 0; k < kTaps; ++k) s += hp[k] * x[-k];`. Because `x[-k]` walks backwards in memory, GCC emits **0 `zmm` instructions** for `Resampler::process` (running 32 scalar MACs per output sample on every resampled wind instrument: piccolo 96 kHz, alto flute 36 kHz, bass flute 24 kHz, etc.).
  - **Fix**: Reverse the tap order in `Resampler::Resampler()` (`h_[ph * kTaps + (kTaps - 1 - k)]`) and index forward (`x[k - kTaps + 1]`), turning the 32-tap dot product into two clean 16-wide `zmm` FMAs with zero shuffles.
- **[EXP04-2] `src/decimator.h:85-86` (`Interp2::put`) — Backwards Strided Indexing `h_[2 * j] * x0[-j]`**:
  - `Interp2::put` steps backwards (`x0[-j]`) and strides `h_` by `2 * j`. Splitting `h_` into two contiguous forward-ordered half-arrays (`hEven_`, `hOdd_`) and reversing history order enables pure contiguous `zmm` dot products.
- **[EXP04-3] `src/room.cc` (481 shuffle instructions) & `src/plate.cc` (296 shuffle instructions)**:
  - High shuffle count in `Room::block` stems from the 16/32-line Hadamard butterfly and horizontal reductions; verify in `uiCA`/`llvm-mca` that Port 5 is not saturated relative to FMA ports.

---

## Expert #5: Dr. Henrik Solberg — AVX-512 Horizontal Reduction & Tree-Summation Specialist

**Principle**: *"Never sum horizontally inside a loop when you can carry sixteen vertical sums out the door."*

### Actionable Findings

- **[EXP05-1] `src/voice.cc:118` (`Resampler::process`) & `src/decimator.h:59` (`Decimator::out`) — Single-Output Horizontal Sum Per Sample**:
  - Computing one dot product per output sample forces a horizontal 16-to-1 reduction on every sample.
  - **Fix**: In `Resampler::process` (when `M` is small or for `L` phases) and `Piano::feltSums` (`src/piano.cc:2079`, which computes `kDPts = 4` dot products over the same string modes), compute 4 or 8 dot products into independent `zmm` accumulators and perform one batched 4x16 -> 4x1 transpose reduction at the end of the mode loop.
- **[EXP05-2] `src/brush.cc:20-50` (`half16`, `half8`, `red4`) — Manual Reduction Tree**:
  - Good: Explicitly matches GCC's `-ffast-math` reduction tree to preserve chaotic parity with `pajupilli-scalar`. Keep this documented as the canonical pattern whenever chaotic parity is required.

---

## Expert #6: Dr. Nadia Okafor — `vcompress` / `vpcompressd` & `vexpand` Stream-Compaction Expert

**Principle**: *"Do not compute zeros at 512 bits wide; compact the truth and burn through it dense."*

### Actionable Findings

- **[EXP06-1] `src/organ.cc:2659-2672` (`OrganModel::renderEnclosure`) — Scanning All Sleeping Pipes Inside the Per-Sample Loop**:
  - At `2645`, `renderEnclosure` already loops over `encPipes_[e]` once before the `s = 0..kBlock` loop to check `awake()`. Then inside `for (int s = 0; s < kBlock; ++s)` (`2658`), it iterates over **all** `encPipes_[e]` again (hundreds of pipes per enclosure), branching on `if (!pp.p.awake())` 32 times per pipe per block even when only 5–30 pipes are sounding.
  - **Fix**: Compact the `awake()` pipe indices into a pre-allocated active list during the pre-loop at `2645` (handling `dec.reset()` once on sleep transition instead of 32 times), and iterate only over the compacted active list inside `for (int s = 0; s < kBlock; ++s)`.
- **[EXP06-2] `src/bore.cc:280-296` (`Bore::step`, `fullList_`) — Sparse Tone-Hole 3x3 Node Updates**:
  - When `nFull_` (open tone holes + foot) is 4–15 cells scattered across a 512-cell bore, `Bore::step` falls back to a scalar loop over `fullList_[0..nFull_-1]`.
  - **Fix**: Compact the `nFull_` cell indices or gather/compress their `(p, q, l)` state and 3x3 `m` coefficients into one contiguous 16-wide `zmm` batch (masked by `(1U << nFull_) - 1`) to solve all sparse tone holes in a single `zmm` 3x3 matvec.
- **[EXP06-3] `src/room.cc:1005-1048` (`Room::block`) — Per-Tap `pass(tp)` / `pquiet_[j]` Branching**:
  - `Room::block` checks `if (pquiet_[j] >= kRing) continue;` and `if (!pass(tp)) continue;` inside the early-reflection loop.
  - **Fix**: Maintain a compacted active-tap index list (rebuilt only when `quiet_` or `pquiet_` transitions) or use `vpcompressd` on active tap masks so the inner `addRun`/`addRamp` loop runs branch-free.

---

## Expert #7: Dr. Zixuan Chen (陈子轩) — Gather (`vgatherdps`) & Scatter (`vscatterdps`) Latency & Fallback Specialist

**Principle**: *"Seek truth from measurements (实事求是) — never trust a single-instruction abstraction until you have timed its microcode."*

### Actionable Findings

- **[EXP07-1] Codebase-Wide Hardware Gather/Scatter Audit**:
  - Assembly inspection across `bore.cc`, `room.cc`, `piano.cc`, `bass.cc`, `plate.cc`, `brush.cc`, `bars.cc`, and `rotary.cc` shows **0 `vgather*`**, **0 `vscatter*`**, and **0 `vpconflict*`** instructions. This avoids Gather Data Sampling (GDS) mitigation penalties on modern Intel/AMD CPUs.
- **[EXP07-2] `src/bore.cc:278-296` (`fullList_`) & `src/plate.cc` (`nlForceVec`) — Scalar Fallback on Indirect Indices**:
  - Where indirect indices occur (e.g., `fullList_[b]` for sparse tone holes in `Bore::step`), GCC falls back to scalar load-compute-store rather than `vgatherdps` or manual packing. Because `fullList_` indices are static between key changes, pre-packing the branched cells' `(p, q, l)` and coefficients at `setHoles()` / `update()` time (or gathering via `vinsertf32x4` for small counts) avoids both `vgatherdps` latency and scalar serialization.

---

## Expert #8: Dr. Claire Beaumont — EVEX Compressed Displacement (`disp8*N`) & Code-Size Optimizer

**Principle**: *"A bloated loop that misses the uop cache loses before the ALU even wakes up."*

### Actionable Findings

- **[EXP08-1] `src/bore.cc` (`build/fast/bore.o`: 56 large `zmm` displacements) & `src/bass.cc` (`build/fast/bass.o`: 771 large `zmm` displacements)**:
  - EVEX `disp8*N` compressed 1-byte displacement (`N = 64` for `zmm`) only reaches `+8,128` bytes (`0x1fc0`). Because `BoreState`/`BoreCoefs` (`kRow = 528` floats = 2,112 B per row) and `Bass` structs exceed 8 KB, member offsets past `0x2000` force **4-byte `disp32`** encodings on 56 `zmm` instructions in `bore.o` and **771** in `bass.o` (whereas `room.o`, `piano.o`, and `plate.o` have 0).
  - **Fix**: In `Bore::step` and `Bass::bandContact`/`stepStrings`, bind local `__restrict` pointers to the hot sub-arrays (`const float* __restrict m00 = k.m[0][0];`, etc.) before the loop, or group the hottest fields within the first 8 KB of `BoreState`/`BoreCoefs`/`Bass` so EVEX `disp8*64` encodes in 1 byte, shrinking hot-loop instruction bytes and improving DSB/Op-Cache residency.
- **[EXP08-2] `src/bass.cc` (`Bass::bandContact`) — Stack Frame Size & Op-Cache Bloat**:
  - `bandContact`'s ~15 KB stack frame (`-14832(%rbp)`) forces 4-byte `disp32` on every stack spill/reload in addition to struct accesses. Reducing register pressure (EXP01-1) simultaneously eliminates these `disp32` spill encodings.

---

## Expert #9: Dr. David Vance — 256-Bit vs. 512-Bit (`ymm` vs. `zmm`) Width-Selection Strategist

**Principle**: *"Wider vectors are only faster if the clock and the cache can feed them."*

### Actionable Findings

- **[EXP09-1] `Makefile:4` — Global `-mprefer-vector-width=512` Across Control & Planning TUs**:
  - `-mprefer-vector-width=512` is applied globally to all `src/*.cc` files, including control-plane and non-DSP modules (`director.cc`, `midifile.cc`, `keysvideo.cc`). On Intel Skylake-X/Cascade Lake hosts, sporadic 512-bit `zmm` instructions in mostly-scalar phases can trigger AVX-512 turbo-frequency downclocking across the core.
  - **Fix**: Keep `-mprefer-vector-width=512` on sustained DSP TUs (`bore.cc`, `piano.cc`, `plate.cc`, `room.cc`, `bass.cc`, `organ.cc`, `bars.cc`) or gate non-DSP TUs with `-mprefer-vector-width=256` (`AVX-512VL`) so they retain `ymm16`–`ymm31` and opmasks without 512-bit power-license penalties.
- **[EXP09-2] `src/bass.cc` (`Bass::bandContact`) & `src/brush.cc` (`dots<8>`) — `AVX-512VL` (`ymm`) Evaluation**:
  - On register-pressured or double-pumped Zen 4 cores, testing `__attribute__((target("prefer-vector-width=256")))` on `bandContact` or `dots<8>` benchmarks whether 256-bit `ymm` (`AVX-512VL`) reduces spill/cache-port pressure while preserving all 32 registers.

---

## Expert #10: Dr. Mei-Ling Zhou — AVX-512FP16, BF16 & Mixed-Precision Packing Specialist

**Principle**: *"Store at the precision of the measurement; accumulate at the precision of the physics."*

### Actionable Findings

- **[EXP10-1] `src/harpsichordboard_data.h` (1.9 MB), `pianoboard_data.h` (799 KB), `brightboard_data.h` (760 KB), `uprightboard_data.h` (688 KB), `dulcimerboard_data.h` (667 KB) — Half-Precision Modal Coupling Storage**:
  - These read-only soundboard coupling tables (`kPhi`) are stored in `float32`, consuming ~5.1 MB of `.rodata` and L2/L3 cache bandwidth during keyboard synthesis.
  - **Fix**: Store read-only modal coupling matrices in IEEE-754 `fp16` (`_Float16` / `uint16_t`) and widen 16 elements at a time in 1 instruction via `_mm512_cvtph_ps` (`vcvtph2ps`) into `fp32` `zmm` accumulators, cutting cache/DRAM traffic by 50% while keeping all recursive string/board states in `fp32`.
- **[EXP10-2] `src/room.cc` (`Room::ring_`, `upRing_`, `dring_`) — Large Delay-Ring Bandwidth**:
  - In multi-source rooms (`Room::kRing`), each source's delay ring and directional rings can exceed L2 cache. On `AVX512_FP16` hosts (or via `vcvtph2ps` / `vcvtps2ph` for non-recursive delay lines), `fp16` storage for high-frequency `upRing_` / late-tail lines halves ring-buffer memory traffic with negligible quantization noise.

---

## Expert #11: Dr. Lukas Weber — Port-Contention & Execution-Unit Balancer (Intel P0/P1/P5 & Zen Pipes)

**Principle**: *"An unbalanced execution schedule turns a 6-wide superscalar core into a 1-wide bottleneck."*

### Actionable Findings

- **[EXP11-1] `src/plate.cc` (`Plate::nlForceVec<true, true>`) — Severe Port-5 Shuffle Saturation (`160` Shuffles vs. `42` FMA/ALU)**:
  - Assembly breakdown of `Plate::nlForceVec<true, true>` shows `fma_alu=42`, `shuf=160` (`vperm`/`vshuf`/`vunpck`/`vinsert`/`vextract`), `mem_ops=94`. On Intel AVX-512 cores where cross-lane shuffles compete with 512-bit FMA on Port 5, a 3.8:1 shuffle-to-FMA ratio bottlenecks the entire nonlinear modal loop on Port 5.
  - **Fix**: Pre-permute/pack `nlPack()` outputs into contiguous 16-wide SoA mode bricks during setup so `nlForceVec` reads aligned `zmm` vectors directly without runtime `vperm`/`vshuf` butterflies.
- **[EXP11-2] `src/bore.cc` (`Bore::step`) — Balanced Port Profile**:
  - `Bore::step` has `fma_alu=35`, `shuf=0`, `mem_ops=49` — zero Port-5 shuffle contention.

---

## Expert #12: Dr. Elena Petrova — FMA Latency-Chain Breaker & Recurrence Unroller

**Principle**: *"If your loop waits 4 cycles for its own previous result, you only own a quarter of a CPU."*

### Actionable Findings

- **[EXP12-1] `src/piano.cc:2149, 2303` (`Piano` Per-Sample String/Hammer Dot Products) — Single-Accumulator FMA Latency Chain**:
  - `for (int i = 0; i < s.n; ++i) y += hc[i] * x[i] + hs[i] * v[i];` accumulates into a single `y` (`s.n` up to 100+ modes). Even when vectorized to 16-wide `zmm`, a single `vfmadd` accumulator stalls for 4 cycles per iteration (0.25x of dual-FMA peak).
  - **Fix**: Unroll the mode loop by 4x (`y0`, `y1`, `y2`, `y3` independent `zmm` accumulators, or `#pragma GCC unroll 4` with `-ffast-math`) and sum `y0 + y1 + y2 + y3` once after the loop.
- **[EXP12-2] `src/decimator.h:59` (`Decimator::out`) — Serial `double` Accumulator Chain**:
  - `for (int i = 0; i < n; ++i) s += h_[i] * x[i];` (`n` = 61–121 taps) runs on a single `double` accumulator `s`. Breaking into 4–8 independent `zmm` accumulators (in `float` or `double`) cuts latency-bound stalls by ~4x on `Organ`, `Lead`, and `GuitarAmp` oversamplers.
- **[EXP12-3] `src/room.cc:898, 905` (`Room::block`) — FDN Output Tap Dot Product**:
  - `for (int k = 0; k < NL; ++k) acc += dir[k] * x[k];` runs per sample for each of `NL = 16` or `32` lines. Keeping 2 independent `zmm` accumulators (for `NL = 32`) avoids serializing across the two halves.

---

## Expert #13: Dr. Jianping Li (李建平) — AVX-512 License & Frequency-Downclocking Analyst

**Principle**: *"Measure the whole system, not just the kernel (全局最优): a 20% clock drop on 99% of your code is too high a price for a 2x speedup on 1%."*

### Actionable Findings

- **[EXP13-1] `midifile.o` (`12,465` `zmm` / `51` heavy FMA), `director.o` (`1,592` `zmm`), `keysvideo.o` (`3,615` `zmm` / `362` heavy FMA), `musicxml.o` (`570` `zmm`)**:
  - Global `-mprefer-vector-width=512` causes GCC to emit thousands of `zmm` moves/zeroes and sporadic heavy 512-bit FMA/multiply instructions in control-plane, parser, and video TUs.
  - On Intel Skylake-X/Cascade Lake CPUs, sporadic `zmm` heavy instructions trigger L1/L2 AVX-512 frequency downclocking without sustained 512-bit throughput benefit.
  - **Fix**: Compile non-DSP TUs (`midifile.cc`, `director.cc`, `musicxml.cc`, `main.cc`, `keysvideo.cc`, `*plan.cc`, `lyrics_*.cc`) with `-mprefer-vector-width=256`, reserving `-mprefer-vector-width=512` for sustained DSP physics TUs (`bore.cc`, `piano.cc`, `bass.cc`, `plate.cc`, `room.cc`, `organ.cc`, `bars.cc`, `brush.cc`).

---

## Expert #14: Dr. Hannah Lindholm — Front-End Decode, LSD & Uop-Cache (DSB / Op Cache) Engineer

**Principle**: *"Unrolling past the uop cache is like widening a highway into a dirt road."*

### Actionable Findings

- **[EXP14-1] `src/bass.cc` (`Bass::bandContact` = `46,042` B, `Bass::stepStrings<...>` = `40–44 KB` x 4) — L1i Cache & Op-Cache Overflow**:
  - `nm -S` shows `Bass::bandContact` is **46 KB** and each `Bass::stepStrings` instantiation is **40–44 KB** (~170 KB combined across 4 instantiations)—exceeding the **32 KB L1i cache** and dwarfing the DSB/Op Cache (~6–16 KB).
  - **Fix**: Factor cold/rare branches and per-mode sub-passes out of `bandContact` and `stepStrings` into `[[gnu::noinline]]` helpers, and cap excessive GCC unrolling (`#pragma GCC unroll 2` or `-Os` on cold blocks) so hot loops fit inside the Op Cache.
- **[EXP14-2] `src/room.cc` (`Room::block<16>` = `37.8 KB`, `Room::block<32>` = `23.2 KB`) & `src/piano.cc` (`Piano::sample` = `20.7 KB`)**:
  - Monolithic inlining inflates `Room::block<16>` past 32 KB L1i and `Piano::sample` to 20.7 KB.
  - **Fix**: Split `Room::block` into separate early-reflection and FDN helpers, and mark `Piano::sample` cold paths (`dozeTick`, reset) `noinline` + `cold`.
- **[EXP14-3] `Makefile:4` — Missing `-falign-loops=64` on Hot DSP TUs**:
  - Adding `-falign-loops=32` or `-falign-loops=64` on hot DSP files avoids 32B/64B fetch-window splits across inner loop headers.

---

## Expert #15: Dr. Omar Al-Mansoor — Reorder Buffer (ROB) & Load/Store Queue (LSQ) Saturation Analyst

**Principle**: *"Latency is harmless as long as the out-of-order window has independent work to chew on."*

### Actionable Findings

- **[EXP15-1] `src/room.cc:1046-1064` (`Room::block`) — Serialized Read-Modify-Write `addRun` Chain on `e[tp.mic]`**:
  - Inside the early-reflection loop (`24` taps per source), each tap executes `addRun(e[tp.mic], ...)` plus up to `10` dipole `addRun` calls to `e[tp.mic]`, performing ~264 read-modify-write cycles to `e[0]`/`e[1]` in L1d per dipole source and saturating the Load/Store Queue with dependent store-to-load chains.
  - **Fix**: Keep the `n <= 32` early accumulators `e[0]` and `e[1]` (`4` `zmm` registers total) in registers (or accumulate per-tap into two `zmm` pairs for `mic == 0` and `mic == 1` separately), eliminating 260+ L1d store-to-load round-trips per source.
- **[EXP15-2] `src/room.cc:1011-1035` (`Room::block` `partFrom_`) — Independent Ring Streams vs. MLP**:
  - Scattered `pring_[j * kSpan]` delays (`(rpos_ - dl[k]) & (kRing - 1)`) hit L2/L3 across `j`. Grouping taps by `mic` (`0` then `1`) and keeping `e[mic]` in `zmm` registers lets the ROB overlap multiple independent `pring_` L2 misses concurrently.

---

## Expert #16: Dr. Sofia Rossi — Branch Predictor & BTB Footprint Optimizer

**Principle**: *"Every unpredictable branch in a tight loop costs twenty cycles of nothing."*

### Actionable Findings

- **[EXP16-1] `src/organ.cc:2672-2705` (`OrganModel::renderEnclosure`) — Loop-Invariant Branches Inside Per-Sample Pipe Loop**:
  - Inside `for (int s = 0; s < kBlock; ++s)` and for every pipe `pp`, `renderEnclosure` branches on `pp.decOn`, `windOn_`, `windSmooth_`, and `pitchLog_`, all of which are invariant over the 32-sample block (and `pitchLog_` is invariant for the entire process).
  - **Fix**: Hoist `decOn` (e.g., separate active-decimated vs. active-undecimated pipe lists or dispatch once per pipe over `kBlock` samples if `near` coupling allows) and hoist `pitchLog_` out of the per-sample loop.
- **[EXP16-2] `src/flute.cc:460-515` (`Flute::sample`) — Per-Sample Mode Branches**:
  - `Flute::sample` checks `if (duct())`, `if (pipe_ >= 0 && kPanAero_ > 0)`, and `if (pulseAmp_ > 0)` on every sample (`48–96 kHz`).
  - **Fix**: `duct()` is fixed per `Flute` instance; templating `Flute::process` or dispatching `sampleDuct` vs. `sampleTransverse` at block level removes an invariant branch from the 96 kHz inner loop.

---

## Expert #17: Dr. Bowen Wu (吴博文) — Store-to-Load Forwarding (STLF) & Aliasing-Stall Specialist

**Principle**: *"Alignment and symmetry are not aesthetics; they are hardware contracts — never write narrow and immediately read wide."*

### Actionable Findings

- **[EXP17-1] `src/room.cc:781-810` (`Room::block`) — Scalar 4-Byte Ring Writes Feeding 64-Byte `zmm` Reads (STLF Stall)**:
  - `Room::block` writes `ring[at] = in[i]` (and `upRing`, `dring`, `pring`) one scalar 4-byte `float` at a time with `if (at < kBlock)` inside the loop. Immediately afterward, `addRun`/`addRamp` reads 32–64 bytes wide (`ymm`/`zmm`) from those rings; any short-delay tap (`delay <= kBlock`) hitting the just-written region suffers a 10–15 cycle store-to-load forwarding failure.
  - **Fix**: When `(rpos_ & (kRing - 1)) + n <= kRing` (always true for aligned `n == kBlock == 32` blocks), copy `in[0..n-1]` into `ring + (rpos_ & (kRing - 1))` with two 512-bit `zmm` stores (and mirror `ring[kRing..kRing+kBlock-1]` once when `at == 0`), matching the width of `addRun` loads and eliminating STLF replays.
- **[EXP17-2] `src/bore.cc:280-296` (`Bore::step`) — `p[fullList_[b]] = pFull[b]`**:
  - `Bore::step` writes `p[fullList_[b]]` as scalar 4-byte stores at the end of `step()`, and the next step's momentum loop reads `p[i + 1] - p[i]` as 64-byte `zmm` loads—causing an STLF stall on the `zmm` vector containing each tone hole. Keeping `dense_` bitmasks/masked `zmm` stores on branched vectors avoids narrow-store-to-wide-load stalls.

---

## Expert #18: Dr. Anja Kowalski — Subnormal / Denormal Assist & MXCSR Specialist

**Principle**: *"A dying reverb tail should never take more CPU than a fortissimo chord."*

### Actionable Findings

- **[EXP18-1] `src/parallel.h` (`TaskPool::loop`) — Worker Threads Rely on `MXCSR` Inheritance**:
  - FTZ/DAZ (`0x8040`) is set in `src/main.cc:648` on the main thread, and `TaskPool` worker threads only inherit it if `TaskPool::shared()` is first constructed after `run()` sets `MXCSR` (and `OrganModel` creates its own `TaskPool` when `PJ_ORGAN_RENDER_THREADS > 1`).
  - **Fix**: Explicitly set FTZ/DAZ (`_mm_setcsr(_mm_getcsr() | 0x8040)` / ARM64 `FPCR`) at the start of `TaskPool::loop()` so every worker thread is guaranteed immune to 100+ cycle subnormal microcode assists regardless of initialization order or `pajupilli-scalar` builds.
- **[EXP18-2] `src/puhuja/` (Built Without `-ffast-math`) — Subnormal Risk in Decaying Vocal-Tract Lines**:
  - Because `Makefile:16` builds `src/puhuja` without `-ffast-math` (and thus without `crtfastmath.o`), `puhuja` relies entirely on runtime `MXCSR` FTZ/DAZ set by `main.cc:648`. Ensuring `TaskPool` workers also set `MXCSR` protects parallel `JazzSinger` / `ChoirModel` renders from subnormal stalls during breath/consonant silences.

---

## Expert #19: Dr. Tariq Haddad — Zen 4 / Zen 5 vs. Intel Skylake-X / Sapphire Rapids Microarch Tuner

**Principle**: *"Never optimize for one vendor's microcode quirk at the expense of the other's native datapath."*

### Actionable Findings

- **[EXP19-1] `Makefile:4` (`-march=native` on AMD Ryzen 9 9950X3D / `znver5`)**:
  - `-march=native` emits Zen 5-specific instructions (e.g., `avx512_vp2intersect`, `avx512_bf16`, `avx512vbmi2`, `znver5` scheduling), which is optimal locally on Zen 5's native single-cycle 512-bit datapath, but non-portable across Intel Skylake-X/Ice Lake or Zen 4 without a portable `-march=x86-64-v4` target.
- **[EXP19-2] `src/plate.cc` (`nlForceVec`) — Cross-Vendor `vpermt2ps` / Shuffle Asymmetry**:
  - The 160 shuffle/permute instructions in `Plate::nlForceVec<true, true>` (`EXP11-1`) are especially costly on Zen 4 (double-pumped 256-bit) and Intel (single Port-5 cross-lane permute). Eliminating runtime permutes via SoA-16 pre-packing speeds up both Zen 4/5 and Intel Ice Lake/Sapphire Rapids equally.

---

## Expert #20: Dr. Ingrid Lindner — Instruction-Level Parallelism (ILP) & Critical-Path Scheduler

**Principle**: *"Associativity is free parallelism whenever you are allowed to re-parenthesize."*

### Actionable Findings

- **[EXP20-1] `src/bore.cc:262-270` (`Bore::step` Momentum Loop) — Left-to-Right 5-Deep FMA Dependency Chain**:
  - `un = k.au[i] * u[i] - k.bu[i] * (p[i + 1] - p[i]) - k.ck[0][i] * s.psi[0][i] - k.ck[1][i] * s.psi[1][i] - k.ck[2][i] * s.psi[2][i];` forms a serial 5-stage dependent FMA chain before `du = un - u[i]` can begin.
  - **Fix**: Explicitly tree-reassociate into `drv = k.au[i] * u[i] - k.bu[i] * (p[i + 1] - p[i])` and `loss = (k.ck[0][i] * s.psi[0][i] + k.ck[1][i] * s.psi[1][i]) + k.ck[2][i] * s.psi[2][i]`, `un = drv - loss;`, cutting critical-path DAG height by ~40% (and keeping parity with `-ffast-math` or improving ILP in `pajupilli-scalar`).
- **[EXP20-2] `src/bore.cc:280-296` (`Bore::step` `fullList_` & `dense_` 3x3 Node Update)**:
  - Each row `p`, `q`, `l` sums 5 terms (`m[r][0]*p0 + m[r][1]*q0 + m[r][2]*l0 + v[r]*j + e[r]*pRoom`) serially left-to-right. Grouping `(m0*p0 + m1*q0) + (m2*l0 + v*j) + e*pRoom` reduces dependency depth per row.

---

## Expert #21: Dr. Gabriel Morales — Structure-of-Arrays (SoA) & AoSoA-16 Data-Layout Architect

**Principle**: *"The CPU does not care about your class hierarchy; it only sees cache lines."*

### Actionable Findings

- **[EXP21-1] `src/organ.h:145-185` (`OrganModel::Pipe`) — Cold Metadata Polluting Hot Per-Sample AoS Struct**:
  - `struct Pipe` (~500+ bytes) mixes hot per-sample state (`AnyPipe p`, `y`, `near`, `div`) with cold calibration/diagnostic fields (`std::vector<float> spectrum`, `struct PitchLog log` = 120 bytes, `hz`, `target`, `baseRatio`, `at`, `key`, `stop`). Scanning `pipes_[i].p.awake()` across 1,000+ pipes in `renderEnclosure` touches hundreds of dispersed cache lines.
  - **Fix**: Split cold metadata (`spectrum`, `log`, `target`, `baseRatio`, `at`) into a separate `PipeMeta` vector and maintain a dense `uint8_t` / bitmask `awake` array per enclosure (512 pipes per 64-byte cache line).
- **[EXP21-2] `src/room.h:224-233` (`Room::Tap`) — Cold Image Indices Mixed Into Hot Tap Struct**:
  - `Tap` (~92 bytes) embeds `u, w, z` and `float n[3]` (only needed at construction or `pass()`) alongside hot `mic`, `delay`, `gain`, `dg[10]`, `up`. Splitting `u, w, z, n[3]` out (or converting `early_` to SoA) halves the cache footprint of `early_`.

---

## Expert #22: Dr. Astrid Holmberg — L1d Set-Associativity & Cache-Bank Conflict Specialist

**Principle**: *"When two hot arrays share the same cache set, your 48 KB L1 behaves like 4 KB."*

### Actionable Findings

- **[EXP22-1] `src/piano.cc:660-669` (`Piano::build`) — 29 Consecutive Arrays at Uniform `r16(total_)` Stride**:
  - `Piano::build` allocates 29 consecutive modal arrays (`x_[0..1]`, `v_[0..1]`, `cs_`, `sn_`, `cs1_`, `sn1_`, `in_`, `out_`, `damp_`, `hk_`, `hc_`, `hs_`, `vw_`, `dk_`, `nw_`, and `12` damper arrays) at exact stride `r16(total_)`. Whenever `r16(total_) * 4` is a multiple of 512, 1024, or 4096 bytes, all 29 arrays alias to the same L1d cache sets (8-way/12-way eviction thrashing) and risk 4K-aliasing STLF stalls.
  - **Fix**: Apply the same odd-cache-line stride padding used in `src/bore.h:41` (`kRow = kCells + kVec`): set the arena stride to `((r16(total_) + 15) & ~15) + 16` (or ensure `(stride * 4) % 4096 != 0` and `(stride * 4 / 64)` is odd), adding only 64 bytes per array.

---

## Expert #23: Dr. Yuting Wang (王雨婷) — 64-Byte Cache-Line Alignment & Split-Load Eliminator

**Principle**: *"Clean boundaries make fast pipelines (边界清晰): a vector load that crosses a cache-line boundary is two loads pretending to be one."*

### Actionable Findings

- **[EXP23-1] `src/piano.cc` (`piano.o`: `304` `vmovups` vs `155` `vmovaps`) & `src/bore.h` (`bore.o`: `72` `vmovups` vs `22` `vmovaps`) — Missing `__builtin_assume_aligned(..., 64)`**:
  - `Piano::build()` allocates `mem_` with `std::aligned_alloc(64, ...)` and rounds every sub-array to 16 floats (64 bytes), and `BoreState`/`BoreCoefs` are `alignas(64)` with `kPad = 16` floats (64 bytes). However, GCC cannot prove 64-byte alignment through `float*` class members or `s.p()`/`s.u()` accessors, emitting `vmovups` and runtime alignment-peeling loops.
  - **Fix**: Annotate `BoreState::p()`/`u()` and `Piano` modal pointer aliases (`float* __restrict x0 = static_cast<float*>(__builtin_assume_aligned(x_[0], 64));`) inside hot loops so GCC emits `vmovaps` and drops alignment-peeling tails.
- **[EXP23-2] `src/room.cc` (`e[0]`, `e[1]` in `Room::block`) — Ensure 64-Byte Alignment on Output Accumulators**:
  - Ensuring `e[0]`/`e[1]` and `left`/`right` scratch buffers are `alignas(64)` eliminates cache-line splits on `addRun`/`addRamp` accumulators (while `ring + at` remains unaligned by delay).

---

## Expert #24: Dr. Rachel Goldstein — Hardware Prefetcher & Stream-Count Optimizer

**Principle**: *"If the hardware prefetcher is guessing wrong, your ALU is just waiting on DRAM."*

### Actionable Findings

- **[EXP24-1] `src/piano.cc:2447-2472` (`Piano` String Modal Loop) — 11 Concurrent Sequential Streams**:
  - The main string modal loop reads/writes `x0`, `x1`, `v0`, `v1` and reads `in`, `out`, `c0`, `s0`, `c1`, `s1`, `dm` (**11 independent sequential streams**). When total active piano modes exceed L1d (e.g., dense sustain-pedal chords across 244 strings), 11 simultaneous streams push past per-core hardware stream-prefetcher tracker limits (typically 8–12).
  - **Fix**: Pack the 7 read-only per-mode arrays (`in, out, c0, s0, c1, s1, dm`) into one contiguous **AoSoA-16** brick array and the 4 mutable state arrays (`x0, v0, x1, v1`) into a second AoSoA-16 brick array, collapsing 11 hardware prefetcher streams down to **2**.
- **[EXP24-2] `src/bore.cc:262-296` (`Bore::step`) — 9–14 Concurrent Streams**:
  - `Bore::step` momentum + dense continuity loops access `u, p, au, bu, ck[0..2], psi[0..2]` (10 streams in momentum, 18 in dense `3x3` continuity). Because `Bore` fits in L1d (`kCells <= 512`, ~18 KB total), it stays L1d-resident; keeping `n_` minimal (`(foot_ / 16 + 1) * 16`) ensures it never spills out of L1d into prefetcher-limited L2.

---

## Expert #25: Dr. Victor Kovalenko — Software Prefetching (`_mm_prefetch`) & Cache-Bypassing (`_mm512_stream_ps`) Specialist

**Principle**: *"Never allocate a cache line for a write-only buffer that exceeds L3."*

### Actionable Findings

- **[EXP25-1] `src/room.cc:1011-1064` (`Room::block`) — Irregular Delay-Tap Reads Without Software Prefetch**:
  - Early-reflection taps read `ring_`, `upRing_`, `dring_`, and `pring_` at irregular delays spanning 64–128 KB+ per source/part (exceeding L1d). Hardware stride prefetchers cannot predict random `tp.delay` offsets across taps.
  - **Fix**: Issue `_mm_prefetch(ring + nextAt, _MM_HINT_T0)` 1–2 taps ahead inside the `early_` loop so L2/L3 cache lines are in flight while the current tap's `addRun`/`addRamp` executes.
- **[EXP25-2] `src/midifile.cc:11320` (`all` Output Buffer in Offline `-o` Renders) — RFO Cache Pollution**:
  - Writing `all[2 * n .. 2 * n + 63]` (256 bytes/block) over a multi-minute render triggers Read-For-Ownership cache fills into L1/L2/L3 for data not read until `masterLimit()` at the end of the song.
  - **Fix**: When `!streaming`, buffer 4 KB of stereo output per thread/block and flush with `_mm512_stream_ps` + `_mm_sfence()` at end-of-render, preserving L2/L3 capacity for `Piano`/`Organ`/`Room` working sets.

---

## Expert #26: Dr. Jin-Woo Park — Cache-Oblivious & Tiled Blocking (L1/L2/L3) Architect

**Principle**: *"Compute everything you can on a cache line before you let it get evicted."*

### Actionable Findings

- **[EXP26-1] `src/piano.cc:2498` (`Piano::sample`) & `src/pianoinst.cc:628` (`PianoModel::sample`) — Sample-by-Sample Sweeps Over L1d-Exceeding String Modes**:
  - `PianoModel` calls `piano_.sample()` one sample at a time across all active strings (`total_` modes x 29 arrays can reach ~500–700 KB when sustain pedal is held, exceeding L1d and pushing L2). Streaming all modes every sample repeats L2 loads 48,000 times/sec.
  - **Fix**: Tile strings in L1d-resident blocks (1–4 strings at a time) over `B = 16` or `32` samples where board feedback allows (or precompute/block-advance the board force into a 16-sample buffer), keeping each string's `x`/`v`/`c`/`s` arrays hot in L1d for 16–32 samples per L2 round-trip.
- **[EXP26-2] `src/organ.cc:2658` (`OrganModel::renderEnclosure`) — Sample-Outer / Pipe-Inner Loop Order**:
  - `renderEnclosure` loops `for (int s = 0; s < kBlock; ++s)` on the outside and `for (int i : encPipes_[e])` on the inside, streaming all pipe states and decimators through L1d 32 times per block.
  - **Fix**: For pipes without `near[4]` inter-pipe coupling (or by computing `heard` in a block), invert the loop to pipe-outer / `s = 0..kBlock`-inner so each pipe's `AnyPipe` + `Decimator` state stays L1d-resident across all 32 samples.

---

## Expert #27: Dr. Zhihao Xu (徐志豪) — TLB Miss & Huge-Page (`2MB` / `THP`) Memory Analyst

**Principle**: *"Consolidate your memory footprint before tuning your instructions — a DTLB miss is a cache miss multiplied by four."*

### Actionable Findings

- **[EXP27-1] `src/piano.cc:675-678` (`Piano::build`) — 10 Separate `std::vector` Allocations Outside `mem_`**:
  - While `mem_` consolidates 29 arrays into one `aligned_alloc(64, ...)` slab, `outFull_`, `restrikeLn_`, `hTail_`, `hF_`, `wdt_`, `cs0_`, `sn0_`, `cs10_`, `sn10_`, and `bloomTau_` are allocated as 10 separate heap `std::vector`s on distinct 4 KB pages. Folding them into `mem_` reduces DTLB page entries during `census()`/`dozeTick()`.
- **[EXP27-2] `src/midifile.cc:9922` (`all` Output Vector) & `src/organ.cc` (`OrganModel::nave_`) — Missing `MADV_HUGEPAGE`**:
  - Multi-megabyte render buffers (`all`, `organ` nave impulse/delay lines, `Room::ring_`) span thousands of 4 KB pages without `madvise(..., MADV_HUGEPAGE)` (Linux THP), increasing STLB walk overhead on long renders.

---

## Expert #28: Dr. Lucas Ferreira — Heap-Allocation & Allocator-Churn Eliminator

**Principle**: *"If it calls `new` inside a 32-sample block, it is a bug."*

### Actionable Findings

- **[EXP28-1] `src/choir.cc:709-1009` (`choirAssign`, `choirTune`) — Per-Event Nested `std::vector<std::vector<...>>` Allocations**:
  - `choirAssign` and `choirTune` allocate `std::vector<std::vector<...>>` (`ck`, `spec`) on chord/note changes during live/MIDI rendering. Reusing `ChoirState` scratch buffers eliminates dynamic allocator traffic on the audio thread.
- **[EXP28-2] `src/piano.cc:1237` (`Piano::boardNow`) — Per-Update `std::vector<double>` Allocations**:
  - `Piano::boardNow()` allocates `r(kB)` and `x(kB)` on the heap whenever board/damper state updates; moving them to `Piano` member scratch vectors avoids heap churn.

---

## Expert #29: Dr. Katrin Becker — Ring-Buffer & Sliding-Window Zero-Wrap Engineer

**Principle**: *"Modulo arithmetic does not belong inside a sample loop."*

### Actionable Findings

- **[EXP29-1] `src/voice.cc:394` (`Voice::render` Maqam Pitch-Bend Resampler) — Per-Block `std::vector::erase(begin())` Memmove**:
  - `Voice::render` calls `bin_.insert(...)` and `bin_.erase(bin_.begin(), bin_.begin() + used)` on every 64-sample block, shifting the remaining 16-tap history via `memmove` on every block.
  - **Fix**: Replace `bin_` with a small mirrored circular buffer (`kCap = 256` floats) or maintain a `head_` offset and compact only when `head_ > kCap / 2`.
- **[EXP29-2] `src/piano.cc:2654-2677` (`Piano::sample` Soundboard Ring) — Per-Sample Bitmasking Across 32-Mic Array**:
  - Each of the `kP <= 64` patches and `32` array mics computes `(ringPos_ - ai[m]) & 511` and `(i - 1) & 511` per sample. Mirroring `ring[0]` at `ring[kRing]` (or transposing to `[kRing][kP]` with block-16 stepping) removes the `(i - 1) & 511` wrap and enables `zmm` vectorization across patches.

---

## Expert #30: Dr. Samuel Osei — Roofline-Model & Memory-vs-Compute Bound Diagnostician

**Principle**: *"Measure your operational intensity before you write a single intrinsic."*

### Actionable Findings

- **[EXP30-1] Roofline Classification of Core Kernels — L1d/L2 Bandwidth Bound (`0.17–0.38` FLOP/byte)**:
  - `Room::block` (`addRun`): ~`0.17` FLOP/byte (read `e`, read `ring`, write `e` = 12 B for 2 FLOPs). Keeping `e[0]`/`e[1]` in 4 `zmm` registers (EXP15-1) cuts memory traffic 3x, raising operational intensity to `0.50` FLOP/byte.
  - `Piano::sample` (modal loop): ~`0.32` FLOP/byte (44 B/mode for ~14 FLOPs). Blocking 16–32 samples per string (EXP26-1) raises intensity from `0.32` to `>4.0` FLOP/byte by reusing `in, out, c0, s0, c1, s1` in L1d/registers.
  - `Bore::step` (momentum): ~`0.38` FLOP/byte (L1d-port bound; already L1d-resident for `n <= 512`). Fusing or minimizing spilled stack traffic is the primary lever.

---

## Expert #31: Dr. Wei-Chen Lin — GCC & Clang Auto-Vectorization Enabler

**Principle**: *"Write C++ so clear the compiler's vectorizer has no excuse to say no."*

### Actionable Findings

- **[EXP31-1] `src/voice.cc:118` (`Resampler::process`) & `src/decimator.h:85` (`Interp2::put`) — Negative-Stride Inner Loops**:
  - `Resampler::process` (`x[-k]`) and `Interp2::put` (`x0[-j]`, `h_[2 * j]`) walk backwards/strided, causing GCC's loop vectorizer to leave `Resampler::process` completely scalar (`0 zmm`s).
  - **Fix**: Store reversed taps at init and walk `x` forward (`k = 0..kTaps-1`) with contiguous `float* __restrict` pointers so GCC auto-vectorizes into two `zmm` FMAs.
- **[EXP31-2] `src/piano.cc:2662-2663` (`Piano::sample` Mic Array Loop) — Modulo-Indexed Inner Loop**:
  - `for (int m = 0; m < n; ++m)` computes `(ringPos_ - ai[m]) & (kRing - 1)` per mic, preventing GCC from auto-vectorizing across `m` without explicit `gather` or transposed `[kRing][kP]` ring layout.

---

## Expert #32: Dr. Isabelle Moreau — Alias-Analysis (`__restrict`, TBAA) & Overlap-Guard Specialist

**Principle**: *"If the compiler thinks two pointers might overlap, it will refuse to keep your state in registers."*

### Actionable Findings

- **[EXP32-1] `src/bars.cc`, `src/membrane.cc`, `src/voice.cc:118`, `src/decimator.h:59`, `src/piano.cc:2046` — Missing `__restrict` on Disjoint Hot Pointers**:
  - While `bore.cc`, `room.cc`, `bodybank.h`, and `piano.cc` (`swing`/`dot4`) use `__restrict` effectively, `Bars`, `Membrane`, `Resampler::process` (`hp`, `x`, `out`), `Decimator::out` (`h_.data()`, `x`), and `Piano::damperContact` (`v`, `k0..k3`) omit `__restrict`, forcing conservative alias-check versioning or redundant loads.
  - **Fix**: Bind disjoint `float* __restrict` / `double* __restrict` local aliases before each inner loop.

---

## Expert #33: Dr. Jiawei Sun (孙家伟) — Link-Time Optimization (LTO) & ThinLTO Architect

**Principle**: *"Boundaries between `.cc` files should be for human modularity, never for blinding the optimizer."*

### Actionable Findings

- **[EXP33-1] `Makefile:4` — Missing `-flto=auto` Across Per-Sample Cross-TU Call Boundaries**:
  - `Tube::sample` (`flute.cc`, `reed.cc`, `horn.cc`) calls `Bore::step()` (`bore.cc`) across a translation-unit boundary on **every sample** (48–96 kHz per voice), preventing inlining and constant propagation of `ec` (`embCell()`). Similarly, `Cymbal` (`cymbal.cc`) calls `Plate` (`plate.cc`), and `PianoModel` (`pianoinst.cc`) calls `Piano::sample` (`piano.cc`).
  - **Fix**: Add an optional `LTO=1` / `-flto=auto` build configuration for `OBJS` (keeping `build/libpuhuja.a` non-LTO with its strict `PUHUJA_FLAGS`), or move `Bore::step` into `bore.h` if non-LTO builds also need inlining.

---

## Expert #34: Dr. Nina Vance — Profile-Guided Optimization (PGO) & BOLT Engineer

**Principle**: *"Let real musical workloads decide which branches are hot, not human intuition."*

### Actionable Findings

- **[EXP34-1] `Makefile` — No PGO (`-fprofile-generate` / `-fprofile-use`) Target for the 24 MB Binary**:
  - `pajupilli` is ~24 MB with heavy polymorphic dispatch (`Tube`, `Performer`, `AnyPipe`) and hundreds of conditional instrument/style branches (`midifile.cc`, `jazzsinger.cc`, `director.cc`, `organ.cc`).
  - **Fix**: Add a `make pgo` target that builds with `-fprofile-generate=build/pgo`, runs a representative multi-instrument `-play` / `tools/test.py` battery, and rebuilds with `-fprofile-use=build/pgo -fprofile-correction` to optimize basic-block layout, loop unrolling, and indirect-call speculation.

---

## Expert #35: Dr. Pavel Horak — `libmvec` & `#pragma omp simd` Vector-Math Integrator

**Principle**: *"Sixteen scalar `call expf` instructions in a loop are sixteen missed opportunities."*

### Actionable Findings

- **[EXP35-1] `src/vmath.h` (`vexpf`, `vtanhf`, `vsinf`, `vcosf`) — Underutilized Across `src/`**:
  - `nm build/fast/rotary.o` confirms `vexpf` emits `_ZGVeN16v_expf` (16-wide AVX-512 `libmvec`). However, `rotary.cc:512` is the **only** call site in the entire codebase; `vtanhf`, `vexpm1f`, `vsinf`, and `vcosf` have 0 call sites.
  - **Fix**: Batch `exp`/`tanh`/`sin`/`cos` evaluations in `lead.cc` (e.g., modal/phaser/saturation loops), `guitaramp.cc`, and `organ.cc` into contiguous `float` arrays and call `vexpf`/`vtanhf`/`vsinf`/`vcosf` to trigger `_ZGVeN16v_*` 16-wide vector math.

---

## Expert #36: Dr. Evelyn Carter — `-ffast-math` Granular Flag & Finite-Math Strategist

**Principle**: *"Never enable an unsafe math flag whose silent `NaN` assumptions you haven't audited."*

### Actionable Findings

- **[EXP36-1] `Makefile:4` — Global `-ffast-math` Including `-freciprocal-math` on Setup Solvers**:
  - Keeping `-fno-finite-math-only` in `Makefile:4` properly preserves `std::isfinite`/`std::isnan` output guards. However, global `-ffast-math` also applies `-freciprocal-math` and `-fassociative-math` to setup/control solvers (`Bore::buildNode`'s `invert3`, `Ensemble::retune`'s Gaussian elimination, `masterlimit.cc` gain division).
  - **Fix**: Replace blunt `-ffast-math -fno-finite-math-only` with explicit flags (`-fno-math-errno -fno-signed-zeros -fno-trapping-math -fassociative-math -ffp-contract=fast`), or add `__attribute__((optimize("no-reciprocal-math")))` on `invert3` and `Ensemble::retune` where exact division precision matters.

---

## Expert #37: Dr. Mateo Rossi-Silva — Devirtualization, CRTP & Static-Dispatch Refactorer

**Principle**: *"Polymorphism is for architecture; templates and inline functions are for inner loops."*

### Actionable Findings

- **[EXP37-1] `src/tube.cc:550-559` (`Tube::process`) — Per-Sample Virtual Dispatch `sample()` Across All ~40+ Instrument Models**:
  - `Tube::process(float* out, int n)` calls `out[i] = sample();` (and `controlStep()` every 16 samples) via virtual dispatch **inside the per-sample loop** (`48,000–96,000` indirect `call *(%rax)` calls/sec per active voice), completely blocking GCC from inlining `sample()` or keeping `sample()` state in registers across samples.
  - **Fix**: Make `Tube::process` virtual (or provide a CRTP helper `TubeImpl<Derived>` that overrides `process(float* out, int n)` and calls `static_cast<Derived*>(this)->sample()` in a template loop), turning 48k–96k indirect virtual calls/sec into 1 block-level virtual call and full inlining of `sample()`.
- **[EXP37-2] `src/surface.h` (`Brush` -> `Surface::q()/v()/force()`) — Per-Sample Virtual Calls**:
  - `Brush::step()` calls `s_.q()`, `s_.v()`, `s_.force()` virtually on every sample. Passing raw `float*` or templating `Brush` on the `Surface` type (`Feel`) eliminates 3 virtual calls per sample.

---

## Expert #38: Dr. Yuki Nakamura — Template Specialization & Branch-Hoisting Engineer

**Principle**: *"If a boolean doesn't change within a block, it has no business being an `if` inside the sample loop."*

### Actionable Findings

- **[EXP38-1] `src/organ.cc:2672-2691` (`OrganModel::renderEnclosure`) — Per-Sample `pp.decOn` & Dynamic `pp.os` Loop**:
  - For every active pipe and every sample `s = 0..kBlock-1`, `renderEnclosure` branches on `if (pp.decOn)` and loops `for (int k = 0; k < pp.os; ++k)` (`os` is `1`, `2`, or `4`).
  - **Fix**: Specialize `template <bool DecOn, int OS>` at the pipe/block level so `os = 1, 2, 4` unrolls statically and `decOn` is never branched inside the sample loop.
- **[EXP38-2] `src/room.cc:1011-1064` (`Room::block`) — Per-Tap `pass(tp)` & `pMove_[s] == 2` Branches**:
  - `pass(tp)` checks `kOut` (a process-wide `static const int`) and `t.scattered` / `t.u == 0` on every tap, every block. Pre-filtering `early_` into `activeEarly_` when `kOut` is set (or templating `kOut == 0`) eliminates per-tap `pass(tp)` branching.

---

## Expert #39: Dr. Xiaoyan Zhao (赵晓燕) — Inlining, Hot/Cold Attributes & Code-Footprint Tuner

**Principle**: *"Keep the main path lean and the cold path exiled (主干精炼) — inlining an error handler punishes the 99.999% case."*

### Actionable Findings

- **[EXP39-1] `src/tube.cc:556`, `src/bass.cc:2770, 3291`, `src/piano.cc:1418`, `src/cymbal.cc:506` — Cold Reset/Trace/Doze Paths Inlined Into Hot Loops**:
  - `[[gnu::cold, gnu::noinline]]` is not used on `Tube::resetAir`, `Bass::slipLog_` tracing, `Cymbal::trace_`, or `Piano::dozeTick` / `census`, allowing GCC to inline cold diagnostic/recovery code into hot per-sample functions (`Bass::bandContact` = 46 KB, `Piano::sample` = 20.7 KB).
  - **Fix**: Mark all `resetAir`, `reset`, `dozeTick`, and `slipLog_`/`trace_` helper functions `[[gnu::cold, gnu::noinline]]` so GCC keeps their code out of hot L1i cache lines.

---

## Expert #40: Dr. Nora Lindberg — Calling Convention & Vector-ABI (`vectorcall` / `zmm` Passing) Specialist

**Principle**: *"Never force a 512-bit register onto the stack just to cross a function call."*

### Actionable Findings

- **[EXP40-1] `bass.o` (`425` `vzeroupper`), `plate.o` (`244`), `room.o` (`114`) — Frequent `vzeroupper` Transitions Around Non-Inlined Calls**:
  - System V AMD64 ABI clobbers `zmm` registers across non-inlined calls, forcing GCC to emit `vzeroupper` + `zmm` save/restore around `libm`, `std::vector`, or `fprintf` calls inside vectorized functions.
  - **Fix**: Keep `vzeroupper`-inducing calls (`fprintf`, `std::vector::resize`, scalar `expf`/`powf`) outside `zmm`-hot scopes or replace scalar `libm` calls with `vmath.h` / inline polynomials.

---

## Expert #41: Dr. Jean-Luc Picard — FMA (Fused Multiply-Add) Precision & Cancellation Analyst

**Principle**: *"Never subtract two nearly equal products without an FMA error-free compensation."*

### Actionable Findings

- **[EXP41-1] `src/bore.cc:19-33` (`invert3`) — Uncompensated `2x2` Cofactor Subtractions & Unchecked `det`**:
  - `invert3` computes cofactors `a[1][1] * a[2][2] - a[1][2] * a[2][1]` in `double`; when a `Branch` has very large or very small `g`/`hl`/`rr` ratios, `det` can suffer cancellation.
  - **Fix**: Use Kahan's FMA trick (`w = c * d; fma(a, b, -w) + fma(-c, d, w)`) for the cofactors and guard `det != 0` before `1.0 / det`.

---

## Expert #42: Dr. Amina Diallo — Compensated Summation (Kahan / Neumaier) & Accumulator Drift Specialist

**Principle**: *"A naive `float` sum over a long render is just a slow random-number generator for the low bits."*

### Actionable Findings

- **[EXP42-1] `src/masterlimit.cc:62-64` (`masterLimit`) — Sliding-Window Running Sum Drift**:
  - `sum += held - win[n % kLook];` runs across millions of frames (`all` stereo samples). While `double` precision keeps drift small and `std::min(..., need(n))` protects the ceiling, downward rounding drift in `sum` over long renders can slightly over-attenuate `sum / kLook`.
  - **Fix**: Recompute `sum` every ~48,000 samples (once per second) or use Neumaier compensation (`double t = sum + d; c += ...`) to keep zero drift at negligible cost.

---

## Expert #43: Dr. Mingze Huang (黄明泽) — Iterative & Recursive Filter Numerical Stability Specialist

**Principle**: *"Respect numerical conditioning from the lowest partial up — Direct-Form I in `float32` at 96 kHz is a numerical time bomb."*

### Actionable Findings

- **[EXP43-1] `src/bodybank.h:148-154` (`BodyBank`) — `float32` Direct-Form I Biquad Topology on Low-Frequency Body Modes**:
  - `BodyBank` evaluates `y = b0[k] * (x - x2[k]) - a1[k] * y1[k] - a2[k] * y2[k]` in `float32` Direct-Form I across 16 modes at a time. At low frequencies (e.g., 50–120 Hz contrabass/cello body modes at 48 kHz) with high Q, Direct-Form I in `float32` suffers pole quantization and limit-cycle floor noise.
  - **Fix**: Switch `BodyBank` to Transposed Direct-Form II (or coupled-form / SVF) in `float32`—which preserves 16-wide `zmm` vectorization (`#pragma GCC ivdep`) with identical memory footprint while eliminating low-frequency Direct-Form I quantization error.

---

## Expert #44: Dr. Catarina Mendes — CFL, Leapfrog & Implicit PDE Time-Stepping Numerical Analyst

**Principle**: *"Make the stiffest local coupling implicit so your global Courant step stays free."*

### Actionable Findings

- **[EXP44-1] `src/bore.h:105` (`Bore::setNonlinear`) — Missing CFL Headroom Enforcement**:
  - `Bore::stepNonlinear` clamps compression speed to `1.12 * c` (`kVMax = 0.1 * c`, `kPMax = 0.12 * rho * c^2`). `Horn` remembers to call `setCourant(kNlCourant)` before `setBore()`, but `Bore::setNonlinear(true)` itself does not clamp or warn if `courant_ > 0.89`, which would violate CFL stability (`c_eff * dt / dx > 1.0`) for any new nonlinear bore caller.
  - **Fix**: Guard `if (on && courant_ > 0.88)` in `Bore::setNonlinear` (or document/assert `setCourant` before `setBore`).

---

## Expert #45: Dr. Daniel Kim — Matrix Conditioning, Pivoting & Small Linear-System Solver Expert

**Principle**: *"Every `1.0 / det` without a conditioning check is an Inf waiting for a degenerate chord."*

### Actionable Findings

- **[EXP45-1] `src/ensemble.cc:1100-1110` (`Ensemble::retune`) — Unpivoted Gaussian Elimination Without Diagonal Guard**:
  - `Ensemble::retune` solves the symmetric positive-definite `n x n` (`n <= 64`) tuning system via unpivoted Gaussian elimination without checking `std::fabs(A[k][k]) < 1e-12`.
  - **Fix**: Replace with `LL^T` Cholesky decomposition (exploiting symmetry for 2x fewer operations) or add a diagonal zero-guard (`if (std::fabs(A[k][k]) < 1e-12) continue;`).

---

## Expert #46: Dr. Fatima Zahra — `NaN` / `Inf` Guarding & Fast-Recovery Architect

**Principle**: *"One unguarded `NaN` in a feedback delay line will silence an entire orchestra forever."*

### Actionable Findings

- **[EXP46-1] `src/voice.cc:169-171` (`Voice::early`) — Unguarded `takeEarly` Output Added to Stereo Mix**:
  - `Voice::side`, `Voice::dipole`, and `Voice::part` all wrap their pointers in `Voice::finite()`, whereas `Voice::early` calls `model_->takeEarly(n, l, r, g)` directly into the room's `l`/`r` buffers without a finiteness check.
  - **Fix**: Check `std::isfinite` on `l`/`r` (or sanitize `OrganModel::takeEarly` output) before summing into the shared mix, and use SIMD `_mm512_cmp_ps_mask(..., _CMP_UNORD_Q)` in `Voice::finite()` to test 16 floats in 1 instruction.

---

## Expert #47: Dr. Linfeng Guo (郭林峰) — `float32` vs. `float64` Mixed-Precision Numerics Strategist

**Principle**: *"Spend precision only where sensitivity demands it (好钢用在刀刃上): `double` in setup, `float` in the 16-wide loop."*

### Actionable Findings

- **[EXP47-1] `src/decimator.h:42-95` (`Decimator`, `Interp2`) — `double`-Precision Taps and History Buffers Halving `zmm` Width**:
  - `Decimator` and `Interp2` store `h_` and `buf_` as `std::vector<double>` and accumulate in `double`, limiting AVX-512 width to 8 lanes per `zmm` instead of 16.
  - Because `decimatorTaps` targets an 80 dB stopband (well within `float32`'s ~144 dB dynamic range), computing taps in `double` at `init()` and storing `h_` and `buf_` as `float` doubles SIMD throughput in `Organ`, `Lead`, and `GuitarAmp`.

---

## Expert #48: Dr. Owen Pritchard — Fixed-Point & Integer-Phase Arithmetic Specialist

**Principle**: *"Let `uint32_t` overflow do your modulo arithmetic for free."*

### Actionable Findings

- **[EXP48-1] `src/singer.cc:372` & `src/puhuja/puhuja.cc:12999` — Branching Float Phase Wrap (`if (phase_ >= 1)`)**:
  - Branching `if (phase_ >= 1)` per sample prevents SIMD phase vectorization and introduces branch mispredictions on pitch modulation. Using `uint32_t` Q32 phase accumulators (`phase += dphase`, matching `src/fmsynth.cc:135`) wraps modulo $2^{32}$ with zero branches and uniform bit precision across multi-hour renders.

---

## Expert #49: Dr. Clara Lind — Bit-Exact Reproducibility & Deterministic Floating-Point Auditor

**Principle**: *"If your scalar build and your AVX-512 build disagree on a chaotic attractor, find out which lane order drifted."*

### Actionable Findings

- **[EXP49-1] `src/brush.cc:20-50` (`half16`, `half8`, `red4`) & Parallel Reduction Discipline**:
  - `Ensemble::block`, `midifile.cc`, and `OrganModel` all cleanly isolate parallel worker writes into private buffers and mix sequentially in deterministic order.
  - `Brush` explicitly hardcodes GCC's 16-lane AVX-512 reduction tree (`half16`/`half8`/`red4`) to preserve chaotic parity. Documenting/testing this parity per compiler upgrade (`tools/test.py parity`) prevents silent chaotic drift if GCC changes its tree-reduction order.

---

## Expert #50: Dr. Viktor Szabo — Rounding, Clamping & Boundary-Precision Engineer

**Principle**: *"Every fractional table lookup must survive `x == 1.0f - eps` rounding up to `1.0f`."*

### Actionable Findings

- **[EXP50-1] `src/voice.cc:356, 385-391` (`Voice::render` Sinc Table Lookup) — Out-of-Bounds Read When `(pos - a) * kPh` Rounds to `kPh`**:
  - `bh_` is sized `(kPh + 1) * kTaps` (`65 * 16` floats). If `pos - a` is `1.0 - 1e-16`, `ph = (pos - a) * kPh` rounds to `64.0`, making `p = 64` and `h1 = &bh_[65 * 16]`, reading 16 floats past the end of `bh_` in `h1[q]`.
  - **Fix**: Clamp `const int p = std::min(kPh - 1, int(ph));` (and `const float u = float(ph - p);`).

---

## Expert #51: Dr. Sylvie Laurent — Minimax Polynomial (`Remez` / Sollya) Approximation Specialist

**Principle**: *"Never call `libm` in a hot loop when five FMAs give you 23 bits of accuracy."*

### Actionable Findings

- **[EXP51-1] `src/vmath.h:24` (`fastTanh`) & `src/lead.cc` / `src/guitaramp.cc` — Scalar `exp` Inside Nonlinear Waveshapers**:
  - `fastTanh` falls back to `std::exp(2 * x)` for `|x| >= 0.02`, which is scalar in `double`.
  - **Fix**: Add a 16-wide `float32` AVX-512 minimax/Estrin `expf` and rational `[5/4]` `tanhf` helper in `vmath.h` (exact to 1–2 ULP on `[-4.5, 4.5]`, clamped to `+-1` outside) for oversampled circuit/amp waveshapers.

---

## Expert #52: Dr. Hiroshi Sato — Range-Reduction (`Cody-Waite` / `Payne-Hanek`) & Bit-Manipulation Expert

**Principle**: *"Accurate range reduction is 90% of a transcendental function; the polynomial is the easy part."*

### Actionable Findings

- **[EXP52-1] `src/rotary.cc:512` (`vexpf`) & `src/lead.cc:798` — Function-Call Boundary on Vector `expf`**:
  - Calling `libmvec` (`_ZGVeN16v_expf`) in `rotary.cc` crosses a function-call ABI boundary (`vzeroupper`). Using inline AVX-512 `vrndscaleps` + Cody-Waite subtraction + `vscalefps` computes 16 `expf`s in ~10 cycles completely inline with zero ABI call overhead.

---

## Expert #53: Dr. Ruoxi Yang (杨若曦) — Fast `tanh` / `sigmoid` / Saturator Vectorizer

**Principle**: *"Match the approximation to the physical ear — a waveshaper needs smoothness, monotonicity, and speed, not `libm`'s 24th bit."*

### Actionable Findings

- **[EXP53-1] `src/flute.cc:676-677`, `src/tinepiano.cc:786-787`, `src/rotary.cc:259, 276`, `src/clavi.cc:444, 483`, `src/tonewheel.cc:998`, `src/atmosphere.cc:227-228` — Per-Sample `std::tanh` Calls**:
  - Dozens of per-sample saturation sites call full `libm` `std::tanh` (20–40 cycles each, non-inlined `call tanh`) instead of `fastTanh` (`src/vmath.h:26` or `organpipe.h:40`).
  - **Fix**: Replace per-sample saturator `std::tanh` calls with `fastTanh` (or a `[5/4]` Padé rational approximant in `float32` for audio saturators), cutting waveshaper latency by 4x–8x.

---

## Expert #54: Dr. Jonas Lindholm — `vrcp14ps` / `vrsqrt14ps` + Newton-Raphson Division & Sqrt Specialist

**Principle**: *"Hardware division is a luxury for cold setup code, not inner loops."*

### Actionable Findings

- **[EXP54-1] `src/bass.cc` (`bass.o`: `41` `zmm` `vdivps`/`vsqrtps`, `0` `vrcp14ps`/`vrsqrt14ps`)**:
  - `bass.o` executes 41 slow 512-bit hardware `vdivps`/`vsqrtps` instructions (12–20 cycles latency each, non-pipelined on divider units).
  - **Fix**: Replace per-sample reciprocal/rsqrt computations in `Bass` with `_mm512_rcp14_ps` / `_mm512_rsqrt14_ps` + 1 Newton-Raphson step (`r * (2 - d * r)` or `r * (1.5f - 0.5f * x * r * r)`), achieving ~23-bit `float32` accuracy in 4–5 pipelined FMA cycles.

---

## Expert #55: Dr. Leila Mansouri — Lookup-Table (LUT) vs. On-the-Fly Compute Tradeoff Analyst

**Principle**: *"Memory is the bottleneck; a `zmm` polynomial never suffers a cache-bank conflict."*

### Actionable Findings

- **[EXP55-1] `src/fmsynth.cc:127-140` (`sinTable[4097]`) — 16 KB LUT vs. `zmm` Minimax Sine**:
  - `FmSynthModel::sinQ24` indexes a 16 KB `sinTable` with linear interpolation (`sinTable[i]`, `sinTable[i + 1]`). While fine for scalar operator loops, any 16-operator `zmm` batching should evaluate a 5-term `zmm` minimax sine polynomial directly in registers rather than gathering 32 entries from L1d.

---

## Expert #56: Dr. Alexei Volkov — In-Register `zmm` Table Lookup (`vpermt2ps` / `vpshufb`) Engineer

**Principle**: *"The fastest cache is a `zmm` register you already loaded before the loop."*

### Actionable Findings

- **[EXP56-1] `src/guitaramp.cc` (`TriodeTable` Small Curve Segments) & `src/bass.cc` — In-Register `vpermt2ps` Lookup**:
  - Small 16-to-32-entry empirical curves (e.g., coarse 16-segment triode or velocity-curve tables) can be held in 1–2 `zmm` registers and looked up across 16 samples/voices simultaneously in 3 cycles via `_mm512_permutex2var_ps` with zero L1d memory traffic.

---

## Expert #57: Dr. Grace Liu — `fastPow` & `exp2` / `log2` Specialization Expert

**Principle**: *"Friends don't let friends call `std::pow(x, 0.5)`."*

### Actionable Findings

- **[EXP57-1] `src/` — Trivial `std::pow(..., 2)`, `std::pow(..., 1.5)`, `std::pow(..., -0.5)` & `std::pow(10, ...)` Calls**:
  - `src/sing_latam.cc:519`, `src/guitar.cc:381`, `src/atmosphere.cc:149`, and `src/beatgrid.h:141` call `std::pow(x, 2)` instead of `x * x`.
  - `src/sing_latam.cc:266` and `src/barsinst.cc:181` call `std::pow(v, 1.5)` instead of `v * std::sqrt(v)`.
  - `src/organroom.h:340` calls `std::pow(T / T0, -0.5)` instead of `1.0 / std::sqrt(T / T0)`.
  - `src/bassbody.cc:366` and `src/fmsynth.cc:424` call `std::pow(10, ...)` instead of `fastPow` or `std::exp2(x * log2(10))`.
  - **Fix**: Replace with direct arithmetic / `sqrt` / `fastPow` (`src/vmath.h:40`).

---

## Expert #58: Dr. Sebastian Braun — Special Functions (`Bessel J_m/I_m`, `erf`, `sinc`) Accelerator

**Principle**: *"Startup math still counts—never make a live musician wait 20 seconds for a Bessel root."*

### Actionable Findings

- **[EXP58-1] `src/decimator.h:44` & `src/organ.cc:103` (`Decimator::init`) — Recomputing & Duplicating Identical Kaiser-Sinc Taps Per Pipe**:
  - `OrganModel` creates 3 `Decimator`s (`dec`, `decTop`, `decPuff`) per oversampled pipe, calling `decimatorTaps(...)` (~61–121 taps x 30 `besselI0` iterations each) **thousands of times** for identical `(os, fsOut, passHz, stopHz)` tuples and storing thousands of duplicate `h_` vectors in memory.
  - **Fix**: Cache `decimatorTaps` in a small thread-safe map returning `const std::vector<float>*` (or `std::shared_ptr<const std::vector<float>>`) so every `Decimator` with matching parameters shares one read-only tap table in L1d/L2 and computes `besselI0` once.

---

## Expert #59: Dr. Tianyu Ma (马天宇) — Branchless Bit-Trick & IEEE-754 Exponent-Hack Specialist

**Principle**: *"Every `float` is just 32 bits waiting for a clean bitwise mask."*

### Actionable Findings

- **[EXP59-1] `src/midifile.cc:11822` (`streaming` Soft-Knee) & `src/voice.cc:385` — `vrndscaleps` / `vpternlogd` Opportunities**:
  - In `Voice::render` (`src/voice.cc:385`), `int a = int(pos);` + `ph = (pos - a) * kPh` converts `double`->`int`->`double` per sample; in a 16-wide AVX-512 resampler, `_mm512_roundscale_ps(..., _MM_FROUND_TO_NEG_INF)` computes `floor(pos)` and `pos - floor(pos)` across 16 samples in 2 cycles without `int` round-trips.

---

## Expert #60: Dr. Ethan Brooks — Randomized & Exhaustive ULP Accuracy Verifier

**Principle**: *"If you didn't test `-0.0f`, subnormals, and `FLT_MAX`, you didn't test your math function."*

### Actionable Findings

- **[EXP60-1] `src/vmath.h` (`fastTanh`, `fastPow`) & `src/organpipe.h:40` (`fastTanh(float)`) — Unaudited ULP & Boundary-Continuity Contracts**:
  - `src/vmath.h:26` (`fastTanh`) switches formulas at `|x| = 0.02` and `|x| = 19`, and `src/organpipe.h:40` defines a second `fastTanh(float)`. There is no automated ULP/continuity sweep verifying `-0.0f`, `+-0.02`, `+-Inf`, and `NaN` propagation across `fastTanh`, `fastPow`, and `vmath.h` `libmvec` wrappers.
  - **Fix**: Add a fast C++ exhaustive `float32` sweep tool (running all $2^{32}$ bit patterns in ~2 seconds via AVX-512) to verify every fast-math approximation against `double` `libm` before deploying new SIMD polynomials.

---

## Expert #61: Dr. Akira Watanabe — Micro-Kernel (`MR x NR`) Register-Blocked GEMM / Matrix-Vector Architect

**Principle**: *"Never load `C` twice when you can keep the whole micro-tile in `zmm` registers."*

### Actionable Findings

- **[EXP61-1] `src/piano.cc:2479-2496` (`dot4`, `axpy4`) — Unblocked 4-Row Soundboard Projections**:
  - `dot4` and `axpy4` stream `x[n]` and `y[n]` for 4 board modes per call (`kB` = 64–256 modes, `kB / 4` = 16–64 passes over `x[n]`/`y[n]`).
  - **Fix**: Tile `dot8`/`axpy8` (8 board rows per pass over `x`/`y` using 8 `zmm` accumulators + 8 row weights), cutting `x`/`y` L1d loads in half.

---

## Expert #62: Dr. Maren Solheim — 1D/2D/3D Stencil & Finite-Difference Waveguide Optimizer

**Principle**: *"Padding 64 bytes at the edges is infinitely cheaper than an `if (i == 0)` inside the grid."*

### Actionable Findings

- **[EXP62-1] `src/bore.cc:314-370` (`Bore::stepNonlinear`) — 4 Separate Grid Sweeps Per Sample**:
  - `stepNonlinear` executes 4 separate loops over `n` cells (`nlK_` kinetic pressure, `u` momentum + Lax-Wendroff, `nlDp_`, and continuity `p`), streaming `p` and `u` through L1d four times per sample.
  - **Fix**: Compute `K[i]` and `K[i+1]` on the fly inside the `u` momentum loop (2-vector sliding window in `zmm` registers), eliminating the `nlK_` array and one full `u` sweep.

---

## Expert #63: Dr. Chenguang Li (李晨光) — Sparse Modal & Irregular-Graph Vectorizer

**Principle**: *"Prune what cannot be heard, align what remains to 16, and let `zmm` fly."*

### Actionable Findings

- **[EXP63-1] `src/bars.cc`, `src/membrane.cc`, `src/metalperc.cc` — Small Unpadded Modal Loops**:
  - Unlike `Piano` (`(n + 15) & ~15`), percussion modal banks (`Bars`, `Membrane`, `MetalPerc`) run scalar or unpadded mode counts (`4..24` modes). Padding mode counts to `16` with zero gains enables branchless 16-wide `zmm` rotation FMAs.

---

## Expert #64: Dr. Nadia Benali — Small-Matrix (`3x3`, `4x4`, `6x6`) Batched SIMD Solver Specialist

**Principle**: *"Never solve one `3x3` matrix at a time when you have sixteen lanes waiting."*

### Actionable Findings

- **[EXP64-1] `src/bore.cc:282-299` (`Bore::step`) — `dense_` Batched vs. `fullList_` Scalar `3x3` Nodes**:
  - `dense_` vectors execute `3x3` matvecs across 16 cells in `zmm` cleanly; `fullList_` (`nFull_` sparse tone holes) falls back to scalar `3x3` updates. Batching `fullList_` up to 16 holes into one masked `zmm` `3x3` matvec removes scalar serialization.

---

## Expert #65: Dr. Oliver Grant — Batched Complex Arithmetic & Coupled-Oscillator Vectorizer

**Principle**: *"Interleaved `(re, im)` is for file formats; split `re[]` and `im[]` is for `zmm` registers."*

### Actionable Findings

- **[EXP65-1] `src/piano.cc`, `src/plate.cc`, `src/bass.cc` — Split-Complex SoA Verification**:
  - **Positive finding**: `Piano` (`cs_`/`sn_`, `x`/`v`), `Plate` (`q_`/`v_`), and `Bass` (`q`/`v`, `cs`/`sn`) all use split-complex SoA layout, enabling 4-FMA complex rotations without interleaved shuffles.

---

## Expert #66: Dr. Linnea Holm — Triangular, Banded & Tridiagonal (TDMA / Thomas) Parallelizer

**Principle**: *"When a 1D solve is serial along `x`, vectorize across 16 independent systems."*

### Actionable Findings

- **[EXP66-1] `src/puhuja/string.cc`, `src/puhuja/line.cc` — Serial Vocal-Tract Segment Sweeps**:
  - In `choir.cc` / `sing_african.cc`, multiple `SingerModel` voices run `puhuja` independently on separate threads or sequentially. Batching 8–16 choir vocal tracts in SoA-16 would amortize fold/tract line solves across choir sections.

---

## Expert #67: Dr. Sanjay Kulkarni — Sparse Matrix-Vector (SpMV / CSR / ELLPACK) Cache & SIMD Engineer

**Principle**: *"Padding Rows to Sixteen: Making Sparse Coupling Matrices Love AVX-512."*

### Actionable Findings

- **[EXP67-1] `src/plate.cc:845-920` (`Plate::nlForceVec`) — Unaligned Coupling Index Planes**:
  - `Plate::nlForceVec` packs 4-way modal coupling indices via `planes`/`look64`, generating 160 shuffles per instantiation (`EXP11-1`). Grouping coupling terms into 16-aligned SELL-16 bricks eliminates cross-lane permutes.

---

## Expert #68: Dr. Camille Desrosiers — Fast Fourier Transform (FFT) & Convolution Partitioner

**Principle**: *"Never let a 4096-point FFT land on a single 32-sample audio deadline."*

### Actionable Findings

- **[EXP68-1] `src/analysis.h:15-21` (`estimatePitch` YIN) — $O(N \cdot T_{\max})$ Scalar `double` Difference-Squared Loop**:
  - `estimatePitch` runs `for (t = 1..tmax) for (i = 0..w) d[t] += (x[i] - x[i+t])^2;` in scalar `double` (~32 million iterations for `n = 16000, tmax = 2000`). Because `estimatePitch` drives `calibrate()` and `tools/test.py`, it dominates calibration startup time.
  - **Fix**: Vectorize the `i = 0..w` inner loop in `float32` `zmm` (with `double` reduction) for a ~12x speedup, or compute via radix-2/4 FFT autocorrelation for `n >= 2048`.

---

## Expert #69: Dr. Yifan Deng (邓一凡) — Orthogonal Butterfly (`Hadamard`, `Householder`, `DCT`) Optimizer

**Principle**: *"Exploit algebraic structure before brute-forcing arithmetic (以巧破力): $N \log_2 N$ butterflies fit in two `zmm`s."*

### Actionable Findings

- **[EXP69-1] `src/room.cc:942-952` (`Room::block<NL>` Hadamard FDN) — Scalar/Loop Butterfly Emitting 481 Shuffles**:
  - `Room::block` runs a nested 3-level scalar loop (`for (h = 1; h < NL; h <<= 1)`) for the 16- or 32-point Hadamard transform per sample, generating heavy shuffle traffic when auto-vectorized.
  - **Fix**: Write explicit 1-`zmm` (`NL=16`) and 2-`zmm` (`NL=32`) in-register butterfly helpers (`_mm512_permute_ps` + `_mm512_shuffle_f32x4` + add/sub) fused directly with the `kNorm` multiply and delay-line writeback.

---

## Expert #70: Dr. Rebecca Shaw — Dimensionality Reduction & Active-Set Pruning Strategist

**Principle**: *"The fastest instruction is the one you pruned at the block gate."*

### Actionable Findings

- **[EXP70-1] `src/organ.cc:2645-2672` (`OrganModel::renderEnclosure`) & `src/piano.cc` (`dozeTick`)**:
  - `Piano::dozeTick`, `Horn::still`, and `Room::forget_` prune silent entities well. Extending active-pipe compaction to `OrganModel::renderEnclosure` (`EXP06-1`) eliminates scanning hundreds of sleeping organ pipes per sample.

---

## Expert #71: Dr. Martin Lindholm — Block-Based (`32`/`64`/`128` Samples) Vector-Axis Strategist

**Principle**: *"Every DSP graph has an axis of 16 independent things—find it before writing a single loop."*

### Actionable Findings

- **[EXP71-1] `src/organ.cc:2658-2705` (`OrganModel::renderEnclosure`) — Scalar Per-Pipe Execution**:
  - `Bore` vectorizes across cells, `Piano` across modes, and `Room` across time (`kBlock=32`), whereas `OrganModel` steps each `AnyPipe` (`FluePipe`/`ReedPipe`) one pipe at a time in scalar.
  - **Fix**: Group uncoupled flue pipes (`os == 1`) into 16-pipe SoA `zmm` batches (`FluePipe16`) to advance 16 organ pipes per cycle.

---

## Expert #72: Dr. Yael Shapira — Polyphase FIR & Resampler AVX-512 Vectorizer

**Principle**: *"Pad every FIR kernel to a multiple of 16 and let `vfmadd231ps` eat the zeros."*

### Actionable Findings

- **[EXP72-1] `src/voice.cc:118` (`Resampler::process`) & `src/decimator.h:59` (`Decimator::out`) — Scalar / Half-Width FIR Loops**:
  - `Resampler::process` (`32` taps) runs 0 `zmm` instructions due to `x[-k]`, and `Decimator::out` (`61`–`121` taps) runs `double` instead of `float32` padded to 16.
  - **Fix**: Pad `Decimator` taps to `((n + 15) & ~15)` in `float32`, reverse `Resampler` taps to forward-index `x`, and unroll 2x–4x across `zmm` accumulators.

---

## Expert #73: Dr. Zhenyu Tang (唐振宇) — IIR Biquad Bank & Parallel State-Space Vectorizer

**Principle**: *"An IIR filter is only serial if you refuse to reformulate its state-space block matrix."*

### Actionable Findings

- **[EXP73-1] `src/guitaramp.h:238` (`GuitarAmp::Biquad`) — Serial Per-Sample EQ Stages**:
  - Multi-stage serial biquads (`eq`, tone stack) run sample-by-sample in scalar `double`. For linear EQ chains ahead of or behind the nonlinear tube stage, time-domain state-space blocking (16 samples at a time in `zmm`) or processing 16-sample blocks amortizes filter overhead.

---

## Expert #74: Dr. Chloe Beaumont — Fractional Delay-Line & Cubic/Lagrange/Sinc Interpolator Vectorizer

**Principle**: *"Constant delays copy blocks; moving delays vectorize across paths."*

### Actionable Findings

- **[EXP74-1] `src/rotary.cc:516-525` (`Rotary::process`) — 36 Scalar Fractional Delay Reads Per Sample**:
  - `Rotary` computes `kRays` (16) x 3 bands x 2 bells fractional delay reads (`horn_[b].read(delay)`) per sample in scalar `double`.
  - **Fix**: Vectorize across all `kRays = 16` rays in a single `zmm` (`_mm512_i32gather_ps` or linear-interp `zmm` across rays with `float32` delay lines), cutting `Rotary` cost by ~6x–8x.

---

## Expert #75: Dr. Antonin Dvorak — Nonlinear Physical-Model (`Stick-Slip`, `Hammer`, `Reed`) Vectorizer

**Principle**: *"Isolate the Nonlinearity: Keep the Strings Vectorized and the Felt Scalar."*

### Actionable Findings

- **[EXP75-1] `src/bass.cc` (`Bass::bandContact`) — Nonlinear Contact Mixed With Modal Projection**:
  - Unlike `Piano` (which cleanly isolates `swing()`/`dot4()` from `damperContact()`), `Bass::bandContact` mixes nonlinear stick-slip evaluation with modal projections in one 46 KB function (`EXP01-1`, `EXP14-1`). Separating the linear modal update from the scalar contact solve restores `zmm` register cleanliness.

---

## Expert #76: Dr. Sofia Lindqvist-Vane — Multi-Rate Audio Pipeline & Oversampling (`2x`/`4x`/`8x`) Optimizer

**Principle**: *"Only oversample the nonlinearities; linear tone stacks belong at 1x."*

### Actionable Findings

- **[EXP76-1] `src/decimator.h:76` (`Interp2`) — Half-Band Symmetry Unused**:
  - `Interp2` uses a general 61-tap Kaiser-sinc filter (`decimatorTaps(2, fsOut)`). A half-band FIR of the same transition width has every odd tap (except the center tap) equal to `0.0`, cutting `Interp2::put` and `2x` `Decimator` MACs in half.

---

## Expert #77: Dr. Mateo Fernandez — Room Acoustics FDN & Image-Source Batch Vectorizer

**Principle**: *"Process a 32-sample block per reflection tap so every memory read hits two clean `zmm`s."*

### Actionable Findings

- **[EXP77-1] `src/room.cc:720-1064` (`Room::block`) — Register-Resident Early Accumulators & Masked Tails**:
  - Combining `EXP02-1` (masked `zmm` for `n < 32`), `EXP15-1` (holding `e[0]`/`e[1]` in 4 `zmm` registers), `EXP17-1` (64B-wide ring writes), and `EXP69-1` (in-register Hadamard butterfly) removes the top 4 microarchitectural bottlenecks in `Room::block`.

---

## Expert #78: Dr. Hannah Park — Modal Synthesis Bank (`Piano`, `Plate`, `Bars`) SIMD Engine Architect

**Principle**: *"Align every string's mode count to 16 and cull the dead highs as they fade."*

### Actionable Findings

- **[EXP78-1] `src/piano.cc` vs. `src/bars.cc` / `src/membrane.cc` — Modal Alignment Consistency**:
  - `Piano` (`s.use` rounded to 16, `dozeTick`) is the reference implementation. Applying the same 16-aligned modal block layout and dynamic `use` culling to `Bars` and `Membrane` brings uniform AVX-512 scaling to all modal percussion.

---

## Expert #79: Dr. Peishan He (何佩珊) — Envelope, Gain-Smoothing & Control-Rate Decoupling Specialist

**Principle**: *"Separate slow control from fast physics (快慢分离): compute transcendentals at control rate, step linearly at sample rate."*

### Actionable Findings

- **[EXP79-1] `src/ensemble.cc:1344-1355` (`Ensemble::block` `s.vg`) — Block-Stepped Voice Gain**:
  - `midifile.cc:11284` linearly interpolates `p.faderG` over `kBlock`, whereas `Ensemble::block` updates `s.vg` once per 32-sample block (`s.vg += ...`) and multiplies the whole block by constant `float(s.vg)`. Fast velocity-gain transitions (`vgTau = 0.005 s`) can step across 32-sample boundaries unless linearly ramped (`g0 + dg * j`) like `faderG`.

---

## Expert #80: Dr. Rachel Chen — Real-Time Audio Buffer & Latency-Jitter Eliminator

**Principle**: *"Average Speed Means Nothing If One Block Takes 3 Milliseconds."*

### Actionable Findings

- **[EXP80-1] `src/piano.cc:1418` (`Piano::dozeTick`) & `src/ensemble.cc:800` (`Ensemble::retune`) — Periodic Block Latency Spikes**:
  - `dozeTick` scans all active keys/strings periodically, and `retune()` solves an `n x n` linear system on `kHealEvery = 0.1 s`. In `-live` mode (`-period 64` = 1.33 ms budget), staggering `dozeTick` across a few keys per block prevents worst-case latency spikes.

---

## Expert #81: Dr. Henrik Strand — Work-Stealing & Nested-Task Scheduler Architect

**Principle**: *"Never allocate a `std::function` to wake up a worker thread every 64 samples."*

### Actionable Findings

- **[EXP81-1] `src/parallel.h:195-210` (`TaskPool::help`) — Linear Scan Over All 64 Slots**:
  - Every idle/helping worker scans all `kSlots = 64` `Slot::open` atomics in a loop on every `help()` call, touching up to 64 cache lines when checking for work.
  - **Fix**: Maintain a single `std::atomic<uint64_t> openMask_{0}` bitmask of open slots; `help()` scans only set bits via `__builtin_ctzll(mask)` in 1–2 instructions.

---

## Expert #82: Dr. Maya Deshmukh — Cache-Line Padding (`alignas(64)`) & False-Sharing Eliminator

**Principle**: *"Two threads writing to different variables on the same 64-byte line are effectively holding a hidden mutex."*

### Actionable Findings

- **[EXP82-1] `src/parallel.h:244-249` (`TaskPool` Control Atomics) & `src/pianoinst.cc:159`**:
  - `TaskPool::rot_`, `sleepers_`, `gen_`, and `quit_` share one cache line, causing coherency traffic during worker wakeups. Similarly, `gStrikeHead` and `gStrikeTail` in `src/pianoinst.cc:159` sit on the same cache line.
  - **Fix**: Separate hot producer/consumer atomics (`rot_`, `sleepers_`, `gen_`; `gStrikeHead`, `gStrikeTail`) with `alignas(64)`.

---

## Expert #83: Dr. Kangning Lu (陆康宁) — NUMA Topology & Core-Pinning (`sched_setaffinity`) Specialist

**Principle**: *"Respect physical topology (因地制宜): more threads across a slow interconnect are slower than fewer threads sharing one L3."*

### Actionable Findings

- **[EXP83-1] `src/parallel.h:131` (`TaskPool::shared`) — Unpinned 32-Thread Default Across Dual-CCD + SMT Topologies**:
  - On dual-CCD / 3D V-Cache CPUs (e.g., Ryzen 9 9950X3D: 16 cores / 32 threads across 2 CCDs), `TaskPool::shared()` defaults to `min(32, hardware_concurrency) = 32` threads, spanning both CCDs (cross-CCD Infinity Fabric penalty on 32-sample blocks) and SMT siblings (halving `zmm` execution resources per thread).
  - **Fix**: Default `TaskPool` to physical core count (or single-CCD core count for low-latency `-live` / small-block renders) and support `PJ_PIN_CORES=1` (`sched_setaffinity`) to keep threads within one L3/CCD.

---

## Expert #84: Dr. Nadia Al-Khoury — Lock-Free SPSC / MPSC Ring-Buffer Engineer

**Principle**: *"A dropped log line is harmless; a permanently stalled consumer or blocked audio thread is fatal."*

### Actionable Findings

- **[EXP84-1] `src/pianoinst.cc:189` (`startPianoStrikeLog`) — Unjoined Detached Thread & Exit Race**:
  - While the ring-buffer overflow stall (`gStrikeHead`) is now fixed, `startPianoStrikeLog()` still calls `.detach()` on a `for (;;)` sleeping thread that accesses global `gStrikeLine`/`gStrikeTicket` and `stderr` until process termination.
  - **Fix**: Replace `.detach()` with a managed `std::thread` + `std::atomic<bool> stop` joined via `atexit` or RAII guard.

---

## Expert #85: Dr. Julian Mercer — Memory-Order (`acquire` / `release` / `relaxed`) Formalist

**Principle**: *"Every `memory_order_relaxed` needs a happens-before proof; every `seq_cst` needs a justification."*

### Actionable Findings

- **[EXP85-1] `src/parallel.h:150-170` (`TaskPool::run`, `help`, `loop`) — Heavy `seq_cst` Fences**:
  - `TaskPool` uses `std::memory_order_seq_cst` on `gen_`, `sleepers_`, `open`, and `users` on every 32-sample block, emitting full `xchg`/`mfence` barriers. Keeping `seq_cst` only on the Dekker `open`/`users` store-load pair while using `acq_rel`/`acquire`/`release` on `gen_` and `sleepers_` (verified under `TSan`) cuts synchronization cost.

---

## Expert #86: Dr. Mei-Fang Wu — Adaptive Spin-Sleep & Futex-Wakeup Tuner

**Principle**: *"Waking sixteen threads for two items of work wastes more cycles than doing it yourself."*

### Actionable Findings

- **[EXP86-1] `src/parallel.h:200` (`TaskPool::spinUs`) — `PJ_POOL_SPIN_US=0` Futex Wakeup Latency in `-play`**:
  - Defaulting `PJ_POOL_SPIN_US = 0` avoids idle CPU burn, but in continuous `-play` renders (`midifile.cc`, 32-sample blocks every ~0.67 ms), workers sleep immediately and incur ~5–15 µs kernel futex wakeup overhead per block. Enabling a brief ~15–25 µs spin during active `-play` rendering (when `PJ_THREADS <= physical_cores`) recovers wakeup latency.

---

## Expert #87: Dr. Carlos Mendoza — Longest-Processing-Time-First (LPT) & Heterogeneous Task Scheduler

**Principle**: *"Put your heaviest task on the first worker, not the last."*

### Actionable Findings

- **[EXP87-1] `src/midifile.cc:9953` (`jobs` LPT Sorting) — Sorting by `ens->size()` Under-Weights 1-Voice Heavy Models**:
  - `midifile.cc` sorts `others` by `ens->size()` descending. However, `OrganModel`, `PianoModel`, and `JazzSinger` have `ens->size() == 1` despite being 10x–50x heavier than a 2-voice flute ensemble, causing `OrganModel` to be dispatched last as a straggler.
  - **Fix**: Weight `jobs` by estimated model cost (e.g., `OrganModel` / `PianoModel` / `ChoirModel` / `BrassSection` > multi-voice sections > single winds/percussion).

---

## Expert #88: Dr. Astrid Lindqvist-Vance — Parallel Reduction & Deterministic Merge Engineer

**Principle**: *"Parallel speed must never come at the cost of non-deterministic floating-point noise."*

### Actionable Findings

- **[EXP88-1] `src/ensemble.cc:1289` & `src/midifile.cc:11270` — Deterministic Merge Verification**:
  - **Positive finding**: Both `Ensemble::block` and `midifile.cc` render voices/parts into private buffers in parallel and sum sequentially in deterministic index order, guaranteeing bit-identical results across `PJ_THREADS=1..32`.

---

## Expert #89: Dr. Yunfei Bai (白云飞) — Hybrid Pthread / `SCHED_FIFO` Real-Time Threading Specialist

**Principle**: *"Eliminate uncertainty before chasing peak speed — a single major page fault on the audio thread ruins a live performance."*

### Actionable Findings

- **[EXP89-1] `src/live.cc:369` (`mlockall(MCL_CURRENT | MCL_FUTURE)`) — Unchecked Return Value & `MCL_FUTURE` Risk**:
  - `mlockall` return value is ignored (`-v` doesn't warn if `RLIMIT_MEMLOCK` fails), and `MCL_FUTURE` pins any subsequent large buffer allocations into physical RAM. Checking the return value and warning under `-v` (like `sched_setscheduler` on line 367) aids live xrun diagnostics.

---

## Expert #90: Dr. Helene Bergstrom — Multi-Process vs. Multi-Thread Scaling Strategist

**Principle**: *"Processes for Isolation, Threads for Shared Clocks."*

### Actionable Findings

- **[EXP90-1] `tools/test.py` & `tools/seedaudit.py` — Process-Level Calibration Cache Contention**:
  - When `tools/test.py -j N` launches `N` parallel processes after a fresh build (cold `~/.cache/pajupilli`), multiple processes calibrating the same instrument simultaneously duplicate work before the first writes `.tmp<pid>` -> `cal-*.bin`. Pre-warming calibration once before spawning `-j N` workers avoids redundant startup work.

---

## Expert #91: Dr. Nathan Foster — Hardware PMU (`perf stat` / `perf record` / Top-Down TMAM) Analyst

**Principle**: *"Every optimization hypothesis must name the PMU counter it expects to move."*

### Actionable Findings

- **[EXP91-1] `tools/speedprofile.py` — Add Top-Down PMU Metrics (`cycles`, `fp_arith_inst_retired.512b_packed_single`, `l1d.replacement`, `fp_assist.any`)**:
  - `tools/speedprofile.py` currently runs `perf record` for wall-time function hotspots, but does not collect PMU ratios (`IPC`, 512-bit FMA share, L1d misses, branch-misses, or `fp_assist.any`) to separate Memory-Bound from Core-Bound / Front-End-Bound stages.
  - **Fix**: Add an optional `--stat` mode to `tools/speedprofile.py` wrapping `perf stat -M TopdownL1` (or `cycles,instructions,branch-misses,L1-dcache-load-misses`) per instrument.

---

## Expert #92: Dr. Klara Novakova — Static Assembly & Throughput Analyzer (`llvm-mca` / `uiCA` / `objdump`)

**Principle**: *"If `llvm-mca` shows a 4-cycle FMA stall or a spill, you don't even need a profiler yet."*

### Actionable Findings

- **[EXP92-1] `Makefile:78` (`make asm`) — Expand Static Assembly Audit Beyond `src/bore.cc` `zmm` Count**:
  - `Makefile:78` checks only `src/bore.cc | grep -c zmm`. It does not check `zmm` stack spills (`(%rsp)` / `(%rbp)`), `Room::block`, `Bass::bandContact`, `Plate::nlForceVec`, or `Resampler::process` (`0 zmm`s).
  - **Fix**: Extend `make asm` (or a Python check in `tools/test.py vectorised`) to fail on regressions in `zmm` count or unexpected `(%rsp)`/`(%rbp)` `zmm` spills in `Bore::step` and `Piano::sample`.

---

## Expert #93: Dr. Siyu Jiang (姜思宇) — Microbenchmark Harness & Anti-Dead-Code-Elimination Specialist

**Principle**: *"Verify the measurement apparatus before trusting the numbers (工欲善其事，必先利其器)."*

### Actionable Findings

- **[EXP93-1] `tools/test.py` (`realtime` Group) — No Isolated Kernel Microbenchmark Target**:
  - `tools/test.py` tests end-to-end real-time margin, which is sensitive to system noise. There is no isolated microbenchmark binary for `Bore::step`, `Room::block`, `Piano::sample`, `Plate::nlForceVec`, or `Resampler::process` with `DoNotOptimize` / `ClobberMemory` barriers and median/p99 cycle reporting.
  - **Fix**: Add a lightweight `tools/bench_kernels.cc` microbenchmark harness measuring cycles/sample for the 5 hottest kernels before and after SIMD/layout changes.

---

## Expert #94: Dr. Sofia Al-Mansoor — Real-Time Margin & Macro-Workload Profiler

**Principle**: *"Microbenchmarks Lie; Only the Full Orchestra Tells You Where Time Goes."*

### Actionable Findings

- **[EXP94-1] `tools/speedprofile.py` — Macro-Workload Coverage**:
  - `tools/speedprofile.py` profiles individual GM programs (`grand piano`, `harp`, `strings`, `choir`, `organ`), which misses multi-part `Room::process` + `Ensemble::block` + `TaskPool` contention present in full orchestral `-play` MIDI renders. Adding a `--midi` mode to `tools/speedprofile.py` captures full-mix hotspots.

---

## Expert #95: Dr. Wenhua Zhu (朱文华) — Roofline & Memory-Traffic Profiler (`likwid` / `VTune` / `AMD uProf`)

**Principle**: *"If adding cores stops speeding up your render, look straight at the uncore memory controller."*

### Actionable Findings

- **[EXP95-1] Multi-Core Bandwidth Scaling (`PJ_THREADS=1..32`)**:
  - On multi-instrument renders with large `Piano` soundboards and multi-source `Room` rings, uncore DRAM/L3 bandwidth should be measured across `PJ_THREADS=1, 4, 8, 16, 32` to verify whether 16–32 threads saturate memory controllers or cross-CCD Infinity Fabric.

---

## Expert #96: Dr. Chloe Park — Vector-vs-Scalar Bit/Perceptual Parity Verifier

**Principle**: *"Speed means nothing if the piccolo drifts 15 cents sharp."*

### Actionable Findings

- **[EXP96-1] `tools/test.py parity` — Expand Parity Coverage Beyond Flute**:
  - `tools/test.py parity` verifies `pajupilli` vs. `pajupilli-scalar` on flute pitches (`60, 69, 81`). Extending parity checks to `Piano`, `Organ`, `Bass`, `Plate` (cymbal), and `Room` ensures upcoming AVX-512 optimizations (`EXP01`–`EXP80`) never introduce silent drift in modal/FDN/nonlinear models.

---

## Expert #97: Dr. Qiming Fang (方启明) — Sanitizer (`ASan`, `UBSan`, `TSan`) & Valgrind Performance-Safe Tester

**Principle**: *"Correctness is the foundation of speed (无规矩不成方圆) — if `-O3` only works via UB, it is already broken."*

### Actionable Findings

- **[EXP97-1] `Makefile` — Missing `asan`, `ubsan`, and `tsan` Build Targets**:
  - Adding `make asan` (`-fsanitize=address,undefined -fno-omit-frame-pointer -O1 -g`) and `make tsan` (`-fsanitize=thread -O2 -g`) targets enables automated verification of `__restrict`, `alignas(64)`, `TaskPool`, and ring-buffer bounds fixes under `-fuzz` and `-play`.

---

## Expert #98: Dr. Amara Nwosu — Compiler-Regression & Flag-Sweep Benchmarker

**Principle**: *"Never upgrade a compiler or touch `CXXFLAGS` without checking `make asm` and a full benchmark."*

### Actionable Findings

- **[EXP98-1] `Makefile` — Compiler-Flag Sweep (`-mprefer-vector-width=256` vs `512`, `-flto`)**:
  - Running an automated A/B sweep via `tools/speedprofile.py` across `CXXFLAGS` variants (`256` vs `512` width, `LTO=1`, `PGO`) provides empirical proof for per-TU flag decisions (`EXP09-1`, `EXP13-1`, `EXP33-1`).

---

## Expert #99: Dr. Zhenguo Cao (曹振国) — Power, Thermal & Sustained-Throughput Analyst

**Principle**: *"Think in sustained endurance, not 2-second bursts (行稳致远) — thermal throttling cuts peak performance in half."*

### Actionable Findings

- **[EXP99-1] Long-Render Sustained Clock & `RAPL` Energy Monitoring**:
  - Multi-minute orchestral `-play -o` renders with all 32 threads running 512-bit AVX-512 can hit package TDP limits. Measuring sustained wall-clock throughput (`PJ_THREADS=8` vs `16` vs `32`) under RAPL power monitoring identifies the sweet spot for sustained performance per watt.

---

## Expert #100: Dr. Elena Rostova — Performance-Engineering Synthesizer & Bottleneck Prioritizer

**Principle**: *"Never optimize a 0.5% kernel while a 35% bottleneck sits in unblocked memory traffic or redundant allocations."*

### Prioritized Optimization Roadmap (Top End-to-End Wins)
1. **`Tube::process` per-sample virtual `sample()` dispatch (`EXP37-1`)** — affects all ~40+ instrument models on every single sample.
2. **`OrganModel::renderEnclosure` sleeping-pipe scan + duplicate `decimatorTaps` (`EXP06-1`, `EXP16-1`, `EXP21-1`, `EXP38-1`, `EXP58-1`)** — massive speedup on church organ renders.
3. **`Room::block` register-resident `e[0]`/`e[1]`, 64B ring writes, masked `n < 32`, and in-register Hadamard (`EXP02-1`, `EXP15-1`, `EXP17-1`, `EXP69-1`)** — affects every room-enabled render.
4. **`Bass::bandContact` & `Plate::nlForceVec` `zmm` register-spill & Port-5 shuffle fixes (`EXP01-1`, `EXP01-4`, `EXP11-1`, `EXP14-1`)** — removes 249 `zmm` spills and 160 shuffles in bowed strings and cymbals.
5. **`Resampler::process` forward-indexing `zmm` vectorization (`EXP04-1`, `EXP31-1`)** — turns 0 `zmm` scalar resampling into 2 `zmm` FMAs for piccolo/alto/bass winds.
6. **`Piano::build` L1d stride padding, `__builtin_assume_aligned`, and `fp16` board tables (`EXP10-1`, `EXP22-1`, `EXP23-1`, `EXP24-1`, `EXP26-1`)** — cuts piano L1d/L2 traffic.
7. **`estimatePitch` YIN vectorization (`EXP68-1`) & `fastTanh` waveshapers (`EXP53-1`)** — speeds up calibration and virtual-analog synths/winds.
8. **`TaskPool` `openMask_` bitmask, cache-line padding, CCD-aware `PJ_THREADS`, and `midifile.cc` LPT cost weighting (`EXP81-1`, `EXP82-1`, `EXP83-1`, `EXP87-1`)**.

---

## Expert #101: Dr. Ánne-Márjá Gaup — Cycle-Exact Membrane Synthesis & Bare-Metal Vector Timing Specialist (Sámi Shaman & *Noitarumpu* Drummer)

**Principle**: *"If you can fit a 3D starfield and a SID synthesizer into 64 KB at 50 Hz, you have no excuse for wasting cache lines on a 5 GHz AVX-512 core."*

### Actionable Findings

- **[EXP101-1] `src/membrane.cc:162-209` (`Membrane::step`, `energy`, `couple`) — 4 Separate Passes Over Tiny Register-Resident Drumhead Modes**:
  - `Membrane::step` loops `for (int k = 0; k < n_; ++k)` **four separate times** (`162`, `175` tension energy, `177` tension force, `179` integration) over `n_` modes (typically `16`–`48` modes, which fit completely in **1–3 `zmm` registers**—smaller than a C=64 sprite block!), without `16`-alignment padding or `__restrict`.
  - **Fix**: Pad `n_` to a multiple of `16`, keep `q_`, `v_`, `w2_` in `1`–`3` `zmm` registers across the fused energy/force/step pass, and precompute `w2_[k] * q_[k]` once instead of loading `w2_[k]` and `q_[k]` three times per sample.
- **[EXP101-2] `src/membrane.cc:195-209` (`energy`, `couple`) — Unpadded Scalar `double` Accumulation**:
  - `energy()` and `couple()` accumulate in scalar `double` over `float` mode arrays. Converting to 16-wide `zmm` `float` dot products (or 8-wide `double` if needed) with `((n + 15) & ~15)` zero-padding keeps every percussion drumhead cycle-predictable and free of scalar tail jitter.
