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

## Audio format

- Favor 48000 Hz (48 kHz) and 2 channels for audio (renders, listening files, tools, analysis); 1 channel
  when it makes sense (a mono source, a single microphone or signal, a measurement).

## Listening files

- Give files to listen to as complete `mpv` command lines, ready to copy into another shell: no flags, only the
  audio files as parameters, each by its full absolute path (no `~`, variables, wildcards or relative paths).
