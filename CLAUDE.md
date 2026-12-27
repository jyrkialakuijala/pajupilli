# pajupilli: project rules

## Random numbers

- Every random or noise source uses `Rng` from `src/rng.h` (xoshiro256**, seeded through
  splitmix64): `next()` 64 bits, `uniform()` float in [-1, 1), `pair()` two floats, `unit()` double in
  [0, 1), `sym()` double in [-1, 1). `Rng`'s seeding does the mixing.
- No two streams share a seed: not two purposes, not two players, voices, seats or parts. A new seed is
  `streamSeed(Stream::kPurpose, instance...)` with its own entry appended to `src/streams.h` (never
  reused, never renumbered); the instance is the voice or seat number `Ensemble` gives (unique in a
  render), a key, a stroke. Never a hand-composed `(tag << 32) | s` or a bare literal shared with
  another line. A stream meant to repeat (one instrument's build drawn again by its second voice) says
  so with `.alike()`. Check with `make seedaudit && tools/seedaudit.py --programs FILE.mid ...`: it
  must list no streams alive at once on one seed.
- Never cook your own: no inline LCGs (`* 1664525u + 1013904223u`), xorshifts, multiplicative hashes
  (`* 2654435761u`), `rand()`, or the like, not for noise, not for seeds, not in tools.
- `src/puhuja` (a copy of the speech synthesizer) uses its own `src/puhuja/rng.h`, the same generator,
  and every change there gets an entry in `src/puhuja/CHANGES.md`.

## Subtlety

- Success lives in subtlety: every subtlety is considered and made the best possible. A small effect is not skipped or
  dropped for being small; its parameters are chosen on their own merit, measured and refined.

## Waveforms

- Whatever moves a waveform (step lengths, pulse width, shape, LFOs, an attack's extra reach): the total wave length is
  always normalised to the wanted one, and the total DC to zero.
- Local manipulations of a waveform are for overtones, not for accidental subharmonics or pitch changes.
- This holds for every synth in pajupilli where such changes are made.

## Integer arithmetic

- Favor `(x & 1)` over `(x % 2)`, and `(x >> 1)` over `(x / 2)`. (Integers only. Where x can be negative the two differ:
  `-3 >> 1` is -2 and `-3 / 2` is -1; `-3 & 1` is 1 and `-3 % 2` is -1. Check which one is meant.)

## Audio format

- Favor 48000 Hz (48 kHz) and 2 channels for audio (renders, listening files, tools, analysis); 1 channel
  when it makes sense (a mono source, a single microphone or signal, a measurement).

## Listening files

- Give files to listen to as complete `mpv` command lines, ready to copy into another shell: no flags, only the
  audio files as parameters, each by its full absolute path (no `~`, variables, wildcards or relative paths).
- Everything around and between those command lines (what differs, what to listen for) is written as shell comments,
  each line beginning with `#`, in the same code block, so the whole block can be pasted into a shell as it is.
  What to listen for (what differs, where, what to judge) is an `echo` line just before its `mpv` line instead, so it
  is printed while the files play.
- A listening experiment is an A vs B pair on one `mpv` line, A then B, both cut so that the difference to listen to
  starts at 2 seconds into each file.
- Whenever a past listening request is mentioned again (a pair still waiting for the owner's verdict, a reminder), its
  full command block is given again with it (the `echo` and `mpv` lines, full paths), never only its name.
- Each file of a pair is 10-25 seconds long (the owner, 2026-12-13; this overrides the global 10-40 s): long enough to
  judge, short enough to make quickly. Render only that much: `-secs` does not stop `-play`, so a passage from a long
  piece is rendered from a copy of the file cut a few seconds after the excerpt ends (with `-start_time` a couple of
  seconds before it), never the piece to its end: `tools/cutmid.py IN.mid OUT.mid END_S SCALE`. A cut copy no longer matches its `tempos.tsv` line (the size is
  checked): give its scale with `PJ_TEMPO_SCALE`.
- Closeness is measured, not asked (the owner, 2026-12-20): which of several renders is nearer to which (is B nearer to
  A or to C) is answered with Zimtohrli (`pyohrli`, loaded as in `tools/continuity.py`), never by a listening request.
  Compare every pair, from where the difference starts, at 48 kHz and matched loudness, and report the distances. The
  owner is asked only what a distance cannot tell: which one sounds better, and what is wrong with it.

## Machine load

- The machine is shared by several sessions. Before starting a process (a build, a render, a practice, a test run, a
  sweep), look at the load average (`uptime`) against the cores (`nproc`). When it is over the core count, start
  nothing more that can wait, run what must run one at a time, and keep long jobs at low priority (`nice -n 19`, or
  `renice` them). Parallel sweeps (`xargs -P`, many `&`) only while the load leaves room, sized to the free cores.
- The owner's limit (2026-12-13): each session keeps to 2-3 cores in all: builds `make -j3` at most, one render or
  practice at a time, and a program's own threads counted against it.

## Authorship

- **No Co-Author Claude, ever.** Claude is just a tool: no `Co-Authored-By: Claude` line in commit messages, also when a tool's default asks for it.
