# Lens marathon: what was fixed

The lens marathon (`/tmp/lensmarathon.py`, runs in `/home/jyrki/lenses/runs/inst-NAME/`) reviews one instrument's
sources with 25 reviewers and leaves a ranked `todo.md`. This file records, run by run, what was fixed, what was
left and why. Only runs complete at 25 of 25 reviewers are worked on.

Status of the runs, 2026-12-18 06:00:

| run | reviewers | state |
| --- | --- | --- |
| inst-accordion | 25 / 25 | worked through below |
| inst-acid-bass | 25 / 25 | worked through below |
| inst-agogo | 25 / 25 | worked through below |
| inst-alto | 25 / 25 | worked through below |
| inst-alto-recorder | 25 / 25 | worked through below |
| inst-alto-sax | 25 / 25 | worked through below |
| inst-analog-kit | 25 / 25 | worked through below |
| inst-applause | 25 / 25 | worked through below |
| inst-bagpipe | 25 / 25 | worked through below |
| inst-bandoneon | 25 / 25 | worked through below |
| inst-banjo | 25 / 25 | worked through below |
| inst-baritone-sax | 24 / 25, accepted by the owner | worked through below |
| inst-baritone-sax, second review | 25 / 25 | worked through below |

## inst-accordion (2026-12-17)

49 problems in `todo.md` (accordion, free reed, harmonica, and the shared files of the snapshot: instruments, designs,
voice, performer, the data tables). 35 fixed (one of them in part), 14 left.

Checks made: built (`make -j3`); `tools/test.py accordions harmonica` gives the same result as the binary from
before the fixes (the same two failures with the same numbers, both older than this work: "the bellows turned under a
long chord" 97 ms, "the slide cross-fades ..." 93 ms); an accordion waltz, a harmonica line, an oboe line and a bassoon
line render bit-identical before and after where no fix applies.

### Fixed: behaviour

- **T7d7f3c38 Stradella button stuck down** (`src/accordion.cc`, `AccordionPlayer::noteOn`). A key struck again
  while it was still down or kept by the sustain pedal pressed its Stradella button a second time, and the one release
  that followed left the hold count at 1: the bass or chord reeds sounded for the rest of the piece. Now the first
  press is let go (no knock) before the new one, which also covers a key whose routing changes between the two
  presses (manual to chord button). Reached in practice through the pedal (CC 64); the file reader already closes a
  note struck twice without the pedal. Heard in the listening pair below.
- **T06171627 Marcato timer cutting a later note** (`src/accordion.cc`). A key let go by the file leaves the tango
  marcato's set of keys, and the timer is cleared when the last key is let go (`noteOff` and `setHold`), so a note
  on the same key within half a beat is no longer cut short.
- **T4fb60db0 Tuning table built once per process** (`tuneTable`). One table for each rate and kind, as the disk
  cache's key always said; was `call_once`, which gave a second rate the first one's table.
- **T07938942 Failed tuning kept as good** (`TuneTable::build`, the ear's octave pairs). A reed that does not speak in
  the tuner's window is named on stderr, and a table or pair set with such a reed is not written to the build cache
  (measured again at the next start).
- **Tc35d51df NaN from a negative bend-duct knob** (`src/freereed.h`, `setDuct`). The duct's scale is held above
  0.05.
- **Tdbf105a2 Variants without the fingering repairs** (`src/instruments.cc`, `noteInfo`). The oboe's B5/C6 and the
  bassoon's A3/Bb3 repairs are asked by `calibName`, so the Wiener and Baroque oboe and the French bassoon get them:
  they share the design and the calibration that was practised on those fingerings. Measured with `-note`:

  | note | before | after |
  | --- | --- | --- |
  | wiener-oboe C6 | +22 c | -1 c |
  | wiener-oboe B5 | -0 c, rms 0.052 (a hump over its neighbours' 0.037) | -1 c, rms 0.028 |
  | baroque-oboe B5, C6 | -0 c, -0 c | -0 c, -0 c |
  | french-bassoon A3 | -17 c | +1 c |
  | french-bassoon Bb3 | +1 c | +1 c |

  Not yet heard by the owner in a piece.
- **T145eb311 Key rows unreachable with PJ_KEYROW_TREND=0** (`gmKeyDb`). `PJ_CLARINET_KEYROW=0` and
  `PJ_HARP_POWER=0` are asked of the instrument's plain name, not of the already renamed row.
- **T853707d0 PJ_HARP_KEY=F#** (`src/harmonica.cc`, `parseHarpKey`). F#/Gb and 6 are the high F# harp (+6), the
  highest Richter harp sold; they were read as -6, an octave low. -6 as a number is still the low F#. "H" is read
  as B.
- **T95e1a9e0 dipoleParts() without dipole()** (`src/voice.cc`). 0 parts for a resampled model, as its siblings.
- **T2590b405 Unchecked downcasts in makePlayer** (`src/voice.cc`). All 55 `static_cast<X&>(t)` are `as<X>(t)`: a
  `dynamic_cast` that names the instrument and stops if `makeModel` and `makePlayer` ever fall out of step. The two
  chains are still two chains (see Left).
- **T86439f3b, T4e610b4c Performer bounds** (`src/performer.h`). `played()` masks the key to 0..127;
  `articulation()` checks its index, and a `static_assert` ties the names to the enum.
- **T928ba613 Key rows' counts unchecked** (`gmKeyDb`). Checked once at the first lookup: `n` within 0..88, the keys
  ascending, nothing listed past `n`; a wrong row is named on stderr. (A missing dB value alone cannot be seen at run
  time.)

### Fixed: knobs that failed without a word

Each now says what it did not understand and what it used instead.

- **T55daf794** `PJ_ACC_STRADELLA`: accepted values listed in the comment (auto; 0/off/false; 1/on/true/always); any
  other value warns and is auto (was: always on).
- **T6162191b** `PJ_HARP_KEY`: an unknown key warns once, with the key used.
- **T5bfc096b** `PJ_HARP_BEND_LIMIT`, `PJ_HARP_BULLET`: unknown values warn and are auto.
- **T4a684e8a** `PJ_HARP_TRACTHZ`, `PJ_HARP_TRACTQ`, `PJ_HARP_SLIDEMS`, `PJ_HARP_SLIDEOUTMS`: a value that is not a
  positive number warns and the default is used (was: NaN in every harmonica voice).
- **Tc546b138** A harmonica reed that does not speak for the tuner is named on stderr.
- **Te853c3c3** `PJ_BASSOON_FS`: the rate moved to is said; the three thresholds are in the comment.
- **T0bd38628** `PJ_TRYFINGER`: a value not of the form `MIDI=HOLES[:HARMONIC]` is said and ignored (and `:` before
  `=` no longer wraps the length).

### Fixed: comments and contracts

- **T1f2e9ad8, Td83e859a** `src/gmkeys_data.h` header: no longer "generated, do not edit"; says which kinds of row
  there are (measured, trend, piano, dated old rows) and what a value means in each.
- **T087c277a** `src/levels_data.h` header: hand rows and the rows beyond +-18 dB said; the nine instruments without
  a row named.
- **T3686b817** `src/gmlevels_data.h`: clavi-late's and clavi-early's comments each whole.
- **Tdf3b03b7** `src/streams.h`: entry 233 after 232 (numbers unchanged). `tools/seedaudit.py` now reads the file first and
  stops if a number is used twice or the numbers do not rise down the file.
- **T33e19de0** `src/instrument.h`: `ReedParams::vib` -1 documented (played straight: the clarinets, the bagpipe).
- **T514c9ecc, T13d63aea, T0ab84712, Tccdd3445, Tcbdcaede** `src/designs.cc`: the oboe's and the English horn's top
  fingerings marked as superseded at run time; the oboe's C#6 comment says the vents are open; the clarinet's throat
  Bb names the A#4 key; the shared note tables (whistle, ocarina, clarinet, bassoon) name every instrument that
  indexes them; the reference to a `cal_data.h` that does not exist is gone.
- **T219ef3e1** `src/performer.h` header: Performer is every player's base.
- **T96da40e3, T4ee7d7bc** `src/voice.cc`, `src/voice.h`: `PJ_BAGPIPE_A` up to 200 Hz is concert pitch; `bend_` is
  also the bagpipe's and the concert pitch's.
- **Ta2c95d23** `src/performer.cc`: one `#include <cstdlib>`.

### Left, and why

- **T14a2bd34 Diatonic overblows** (Eb4, F#5, C#6 on the blues harp sound a semitone off). True, and worse than the
  finding says: the fallback only picks a reed, it does not move its pitch. A real overblow is the other reed of the
  hole sounding as an opening reed; the model has no such regime. Needs model work. A comment at the site says so.
- **Tfccd91c7 Harmonica tuning not cached** (~0.65 s a start). Tried and taken out: the tuner's blowing leaves the
  model's other state where the last reed left it (noise generators, tremolo phase, hands, slide), so a build from
  kept ratios played other samples than a fresh one. A render must not depend on whether a cache was warm. To do it,
  the model's state after tuning has to be made the same on both paths first.
- **T538068da Nine instruments without a level trim** (electric grand, vibraphone, steel drums, taiko, sitar, banjo,
  shamisen, koto, kalimba). True. Not added: their file levels (`src/gmlevels_data.h`) were measured with the trim
  absent, and several of these have been heard and approved as they are; a trim alone would move them. Needs
  `tools/levels.py` and `tools/gmcompare.py levels` together, then listening.
- **Td6f37972 classical-viola treated as plucked** (`velocityAsGain`). True, and wider than the finding:
  `calibName`, `noteLead`, `bowSpeakAhead`, `src/fingering.cc`, `src/windear.cc` and `src/stringsect.cc` all know
  "viola" and not "classical-viola", and it has no rows in the GM level, key or velocity tables. Bringing it in line
  changes that instrument's level and dynamics throughout: its own task, with listening.
- **Tc6a1de80 voiceKey and the Stradella bank**. Not a fault as described: `voiceKey` carries the key's row
  (`gmKeyDb`, a fixed level for each pitch), not the note's dynamics, and the Stradella buttons have their own built
  voicing (0.72, 0.55). Whether the folded chord buttons should take a row of their own is a voicing question.
- **T21ad0e10, T88ed1a6c Baritone sax** (`earStart` 0 where the other saxes have 0.1; its palm-key comment the
  tenor's word for word). Needs `tools/attacks.py` on the baritone to decide; not guessed.
- **Tb1d9a895 Key rows clamped at +-10 dB**. A policy and refit question for `tools/keytrend.py`; the header now
  says what each kind of row is.
- **T2590b405, second half**: one dispatch for model and player instead of two chains. The casts are checked now; the
  merge is a refactor of its own.
- **T738ebca5, T1034eab9** No tests, no build file, missing headers, no pinned standard: true only of the snapshot the
  reviewers were given (22 files); the project has the Makefile (`-std=c++17`), `tools/test.py` and the headers.
- **T50ae0c08** `%p` in the `PJ_PROJECT_LOG` debug line: a local debug log, the pointer tells the voices apart.
- **T97b31a0d** `__builtin_expect`: the project builds with GCC only (6 uses).
- **Tef747b91** `kGmKeys` defined in a header: one includer.
- **T9e491e54** The harpsichord's all-zero key row: harmless, and its absence would read as "never measured".

### Seen on the way, not from the review

- `-note 85` (C#6) on the oboe, the Wiener and the Baroque oboe sounds D5 (-1098, -1068, -1140 c), before and after
  these fixes. The oboe's key row skips key 85. Whether the player's practised start reaches the note in a piece was
  not checked.

### Listening

Heard by the owner, 2026-12-17: "yes, the new accordion is better". Kept.

The accordion waltz (`/home/jyrki/claude-tmp/claude-1000/s/562157964100/scratchpad/makewaltz.py` writes it): 90
quarters a minute, a Stradella left hand; in bar 2 the bass key C2 is struck twice under the sustain pedal.

```sh
# Accordion, lens review fix T7d7f3c38 (Stradella button left down). A: before the fixes, B: after.
# The files are cut so that the pedal is let go at 2 s. Everything else in the two files is the same.
echo "Accordion waltz, A before, B after. From 2 s on: in A the bass button C stays down, a C reed drones under the G7 and F bars (clearest at 6.5-8 s and 10.5-13 s); in B the bass stops with its key."
mpv /home/jyrki/pajupilli/listen/lens-accordion-waltz-before.wav /home/jyrki/pajupilli/listen/lens-accordion-waltz-after.wav
```

## inst-acid-bass (2026-12-17)

The snapshot the reviewers were given holds no acid-bass source (11 shared files: designs, instrument, instruments,
knob, levels_data, performer, rng, streams, voice), so the 40 problems are about the shared code, and 9 of them are
the accordion run's again (fixed above: the variants' fingerings, `PJ_TRYFINGER`, `PJ_BASSOON_FS`, `played()`, the
shared whistle table, the +-18 dB header, `vib` -1, the superseded fingerings, the checked casts).
Of the other 31: 10 fixed (one in part), 21 left.

### Fixed

- **T5f9d4fbf knob() read a typo as 0** (`src/knob.h`). `knob()` parses with `strtod`; a value that is not a number
  is said once for each knob and the default used (was: 0 without a word, which turned a feature off or put 0 where a
  model divides). The words some knobs are also read by elsewhere are understood: on/true/yes 1, off/false/no 0, auto
  the default. This changes one case on purpose: `PJ_DUDUK_DAM=auto` and `=on` used to switch the file-level dam
  *off* in `src/midifile.cc` (atof of a word is 0) while `src/reedplayer.cc` read them as words; now both agree.
- **T2186d52e Design counts unchecked** (`src/designs.cc`). A `static_assert` for each of the 30 designs' bore and
  hole counts against its tables (all 30 were right).
- **T44a83347, the knob half** (`src/voice.cc`). `PJ_BAGPIPE_A` read once in the constructor (`bagA_`), not from the
  environment every 64 samples.
- **Td55f5c42 Stream numbers** : nothing to renumber now (the entries named were re-rolls recorded in their comments),
  but `tools/seedaudit.py` checks the file's rule before it renders (above).
- **Ta12330d7** `src/designs.cc`: the contrabassoon's fixed 24000 Hz said at its entry.
- Comments made true, each checked against the code or the strings beside it: **T43ad5f6f** the oboe's blades meet
  over the last 45 % (meetAt 0.55), **T61375479** the oboe's and English horn's ear waits 0.15 s where five comments
  cite them for 0.1 s, **Tc852c29a** the Bb clarinet's compass to written C7, **T787cfab3** the flute's C7 has its 5th
  and 6th keys up.
- **T48df5d86** `src/instruments.cc`: the second `<cmath>` and `<cstring>` gone.

Checks made: full rebuild (`knob.h` is included everywhere); `tools/test.py accordions harmonica nan_recovery` as
before (the same two older failures, the same numbers). The harmonica, oboe, bassoon and accordion lines are no longer
bit-identical to the binary from before: the new inline `knob()` moved the compiler's rounding, and the renders differ
by -165 dB (harmonica, at most 1e-7) and -240 dB (the others) under signals at -20..-27 dB. A mistyped knob was seen
to warn (`PJ_HARP_TRACTHZ=xyz is not a number: the default 500 used`).

### Left, and why

- **T28eed516** `PJ_SYNTH_PREKEY` "never read": it is read, in `src/ensemble.cc` and `src/main.cc`, which the
  snapshot did not hold.
- **T97170bcf, Tbefa62bd, Ta7868c9d, T5e8b02da, T4a90bed7** no build system, missing headers, tools and
  `make seedaudit` absent: true only of the snapshot.
- **T7ba8567a** `Voice::finite`'s one zero buffer: every call in a block asks for the same length, so the buffer is
  not moved and holds zeros for all of them; the reviewers' own belief was 0.23.
- **T58b4ce52, T5b472f89, T665e5bed, T5d9d7273, T6583378f** comments (the English horn's "the top", the piccolo's
  B6 derivation, the foot keys' numbers, a hole with no flags, the note tables' indexing): each needs the fingering
  charts or the tube code read with care to say the right thing; not guessed.
- **T67e80d84, T3a4b8329, T8a34cf07, T31d10615, T1c3d31b0, T873376b6, Tcb2a08e3, T137c105b, T44a83347 (the second
  resampler)**: structure (one dispatch for model and player, `noteInfo`'s special cases, the name tables in
  `src/instruments.cc`, shared and copied tables, positional initialisers, the 48000 literal). Refactors without a
  fault to point at; the casts' check and the design counts' asserts above take the silent-failure edge off two of
  them.
- **T25ad98da, T17532a90** `__builtin_expect`, `M_PI`: GCC only, as the Makefile.

### Listening

An acid bass line (`/home/jyrki/claude-tmp/claude-1000/s/562157964100/scratchpad/makeacid.py` writes it): six bars of
16ths at 125 quarters a minute, accents and slides. The two renders are the same sample for sample (largest
difference 0): this run's fixes are in the shared code (knob parsing, checks, comments) and none of them moves the
acid bass's sound. The pair is a check that nothing was broken, not a difference to hear.

```sh
# Acid bass, lens review round 2 (shared code only). A: before the fixes, B: after. The files are identical.
echo "Acid bass line, A before, B after: no difference is expected anywhere (the renders are the same sample for sample); listen only that the line plays as it should, accents and slides from the start."
mpv /home/jyrki/pajupilli/listen/lens-acid-bass-line-before.wav /home/jyrki/pajupilli/listen/lens-acid-bass-line-after.wav
```

## inst-agogo (2026-12-17, night)

25 reviewers, 82 findings merged into 42 problems (18 files: `band.cc`, `drumkit.cc`, `masterlimit.h`,
`velgain_data.h` new to this run, the rest shared with the earlier two). 12 of the 42 repeat findings of the earlier
runs and were already fixed or already decided; 17 fixed here (one in part); 13 left.

Checks: `nice -n 19 make -j3` built clean; `tools/test.py metal_perc drum_kits modals bagpipe_drones`: 2 failures,
both in `metal_perc` and both the same, with the same numbers, on the binary from before this run
(`--bin .../scratchpad/pajupilli-before-agogo`): "triangle: the open stroke rings (2 - 6 kHz): T60 6.1 s" and
"cowbell: the top (the tip) is drier and higher than the mouth ...: -13 dB on the mouth, -8 dB on the top". Not from
these changes. The agogo song below renders the same sample for sample before and after. The bagpipe's A4 by
`-note 69`, default and `PJ_BAGPIPE_A=475`: the same before and after.

### Already done in the earlier runs

- **T36423b77, Tfb427ebd** `knob()` and `atof` (a mistyped `PJ_WIND_EAR_HEAL` among them): `knob()` warns and keeps
  the default since the acid-bass run.
- **Tfe14a8aa, Tf87b0599, Tfe7b08d7** `src/gmkeys_data.h`: the header's provenance, and the rows checked once at the
  first use (n in 0..88, keys rising).
- **T008ae4f4** streams 232 and 233 in order. **T2e6bee80** `dipoleParts()` 0 for a resampled voice.
  **Tafcb366a** `ReedParams::vib` -1 documented. **T0e696d05** `PJ_SYNTH_PREKEY` is read (`src/ensemble.cc`,
  `src/main.cc`). **T8c8e152f** `Voice::finite`'s zero buffer: benign, as noted before. **T2498ca23** the two
  dispatch chains: the checked casts (`as<T>`) since the accordion run. **T7175496f** missing headers: the snapshot
  only.

### Fixed: behaviour

- **T19c260f1** Orchestra kit, key 59: `drumVelocity` moved it 59 -> 57 and then on, 57 -> 49, so the second
  cymbal read the first one's calibration row. Now each key is moved once (`else if`), as `drumFor` routes them.
  Changes the stroke of the Orchestra kit's key 59 only.
- **T9a7ebec3** `velocityRemap`: a velocity of 0 or less made the dB arithmetic NaN and came back as 127, the hardest
  stroke; now taken as 1. **Tf177ffc5** `velocityByDb`: the same guard before the logarithm.
- **Td9fa14d1** `DrumCalState`: every calibration row's kit (0..2) and key (0..127) is checked before it indexes
  the tables (the General MIDI 2 rows too); a row outside is left out and named on stderr.
- **Tec1ec62b** `Voice::core`: an empty block (n <= 0) returns at once; the resampled path read `room[n - 1]`.
- **T0fa2f21a** `PJ_BAGPIPE_A`: over 880 Hz (or not a number) is refused with one message and concert pitch
  played; the value sizes the resampler's buffers. 200..880 Hz as before.
- **T18368b96** contrabass, `PJ_BASS_KEYSMOOTH`: the row's first key (E1) and the keys under it took the raw value
  (-5.5 dB) while the keys just over it start from the smoothed one (-5.04 dB); now the smoothed one for both. A
  0.46 dB step at E1 gone. Not yet heard on its own.
- **T89d220e7** the bagpipe's flat key level: kept by the row and the instrument together, so another instrument
  on the same row would keep its row, and a second bagpipe its own compass.
- **T50829d8a** timing knobs: `PJ_BASS_PULL_MS`, `PJ_BASS_AHEAD`, `PJ_STROKE_HOLD` never give a negative time;
  `PJ_PAD_AHEAD_MAX` <= 0 gives no lead (it turned `std::clamp`'s bounds round before).

### Fixed: knobs that failed without a word

- **Tedf3f4ed** `PJ_KICK_KIND`: a name that is no kick played no bass drum at all; now refused with a message (the
  six kicks listed) and the piece's own choice kept.
- **T452b141f** `planKit`: a kick with no tuning plan is still tuned as the bop kit, but says so on stderr.
- **T606a6658** `PJ_KIT`: the message and the comment list all eleven names (sticks, tr909, techno were missing)
  and say that they are in lower case.
- **Te85fad43** `PJ_TRYFINGER`: the holes are checked against their alphabet (o, x, h, 1..9), the key against
  0..127; `77=zzzz` is refused with the message.

### Fixed: comments and contracts

- **T39993f05** `levelTrim`: both comments now say the cache is by the instrument's address.
- **Tb9f59523** (in part) `velocityGainDb`'s +6 dB cap: a comment says what it caps (the velocity's and the key's
  gain together, rows ask up to +10 dB) and that `velocityRemap` has no such cap. The two functions' different
  models are left as they are.
- **T701dd1aa** streams: `src/streams.h` says that a seed carries 15 bits of the number (1..32767), and
  `tools/seedaudit.py` refuses a number outside it.
- **T4d8234d4** `coverAt`: `static_assert(Calibration::kCurve > 5)` beside the index 5 it leans on.

### Left, and why

- **T9f98b47d** tempo lengths as divisors: a tempo of 0 microseconds is dropped where the file is read
  (`src/midifile.cc`, `if (us > 0)`), and the director's maps are built from those; no zero length reaches
  `melodyActivity` or `planCymbalSwirls`. Not a fault.
- **T4f78f682** the main output not checked for NaN: the players have their own recovery (the `NaN recovery` test
  of every instrument passes), and a check of every sample of every voice is a cost to weigh; postponed.
- **T7f57604b** the dulcimer's and timpani's key rows zigzag: the trend-fit rows were heard and approved by the
  owner ("tuned-perc key rows approved"); a refit is its own job with listening, not a review fix.
- **T9302d1f2** `padSpeakAhead` past its measured velocities (fx-goblins 0.61 s at 127): changes the pads' timing;
  wants a measurement at 127 and 20, not a guess. Postponed.
- **Te06a7dc0** side/dipole/early null for voices not at 48 kHz: a design limit (those fields are made at the
  model's rate), known; `dipoleParts()` agrees with it since the accordion run.
- **Ta12a6a3d** the oboe row without key 85: C#6 is the note that sounds wrong on the oboe (see "Seen on the way"
  above); the row gets its key when the note is right.
- **Ta9d6a046** `PJ_TUNEDPERC_KEYROW` also selects the tuba's and electric pianos' old rows: the knob's name is
  narrower than its use; renaming a knob the owner's notes use is not worth it. Left.
- **T7a3f8b2d** velocity rows copied from another instrument, linked by comments only; **Tc80c618f, T3745732e**
  correction constants and "the owner's ear" without the piece named; **Tf1c4e395** the limiter's knobs (read in
  files outside the snapshot): documentation and provenance, or the snapshot only.
- **T2fd628f8** environment values echoed to stderr, `%p` in a debug log: the user's own environment on the
  user's own terminal.
- **T2c46b665** the stream registry's two old renumberings: history; the order, range and uniqueness are now
  checked by `tools/seedaudit.py` at every run.

### Seen on the way, not from the review

- `PJ_BAGPIPE_A=475 ./pajupilli -inst bagpipe -note 69` reports A4 at 442.6 Hz (+10 c), not 475 Hz, before and after
  alike; the default gives 439.9 Hz. Whether `-note` goes round the pitch knob or the knob does less than it says
  was not looked into.

### Listening

An agogo song (`/home/jyrki/claude-tmp/claude-1000/s/562157964100/scratchpad/makeagogo.py` writes it): General MIDI
program 114, seven bars of 16ths at 104 quarters a minute, a samba bell pattern on a high and a low bell with a
third bell in the answering bars, accents by velocity. The two renders are the same sample for sample (largest
difference 0): none of this run's fixes moves the agogo's sound (they are in the kit's calibration and knobs, the
velocity guards and comments). The pair is a check that nothing was broken, not a difference to hear.

```sh
# Agogo, lens review round 3. A: before the fixes, B: after. The files are identical.
echo "Agogo bells, A before, B after: no difference is expected anywhere (the renders are the same sample for sample); listen only that the pattern plays as it should, three bells, accents clear from the start."
mpv /home/jyrki/pajupilli/listen/lens-agogo-bells-before.wav /home/jyrki/pajupilli/listen/lens-agogo-bells-after.wav
```

## inst-alto (2026-12-18)

The alto flute (`-inst alto`). 25 reviewers, 47 problems over 33 files; new to this run: the choir and the singers'
manners (`choir.cc`, `sing_african.cc`, `sing_latam.cc`), `flute.cc`, `player.cc`, `reedplayer.cc`, `recorders.cc`,
`saxwall.cc` and five data headers. 7 repeat earlier findings; 11 fixed here (two in part); 29 left, most of them
about provenance (tools, research notes and papers the snapshot did not hold).

Checks: `nice -n 19 make -j3` built clean; `tools/test.py woodwinds choir recorders`: 0 failed. The alto flute
song below renders the same sample for sample before and after.

### Already done in the earlier runs

- **T3fde0960** `Voice::finite`'s zero buffer (benign). **T2528163a** `PJ_TRYFINGER`'s alphabet (agogo run).
  **Tc1f14920** `Voice::core` with an empty block (agogo run). **T1b1aef79** the two dispatch chains (checked
  casts). **T431ce9cc, T9a0aff77** the data headers' "generated, do not edit" lines (rewritten in the accordion run).
  **Tac9f3077** missing headers and build file: the snapshot only.

### Fixed: knobs that failed without a word

- **T294bd382, T3b9b04b5** the reed player's knobs read with `getenv` and `atoi`:
  - `PJ_DUDUK_DAM`: anything that was not auto, on, off or a key 36..72 (a mistyped "of", a key 80) turned the drone
    ON at A3; now it is said and auto used. A behaviour change for such values only.
  - `PJ_REED_SLAP_TONGUE` (auto, 0, 1, 2), `PJ_REED_VIB_SCHOOL` (its names, 0..3), `PJ_BAGPIPE_PITCH` (highland,
    band, 420..500 Hz): a value outside is said and the default used (as before, but no longer silently).
- **Tee9baec6** `PJ_DUDUK_F4`, `PJ_DUDUK_G4`: a value that is not a fingering (o, x, h, 1..9) is said once and the
  design's half hole played, as "0"; before it went to the tube as it was.
- **T67f20028** `PJ_CHOIR_MANNER`: a name that is none of 0, off, none, auto, isicathamiya, mbube, makwaya is said
  (the rules still choose, as before).
- **T2748e2b1** (in part) `PJ_CHOIR_STYLE`: a name that is no style is said once (the piece's own style used, as
  before). The debug switches (`PJ_CHOIR_TRACE` and the like) are not documented further.

### Fixed: checks, comments

- **T61d0ff5f** `gmKeyDb`: a key row found wrong at the first look-up is now not used (its instrument plays every
  key at 0 dB, as one with no row), not only named. **T6de790dd** (in part): the comment says what cannot be
  checked, a dB list shorter than its count.
- **T486f244b** `static_assert`s for the pan flute's 49 and the bottles' 73 pipes beside the other counts.
- **T3ddb0222** `src/designs.cc`: the English horn's old C6 and C#6 each come back with their own switch
  (`PJ_OBOE_TOP=0`, `PJ_EHORN_CS6=0`), not with both together.
- **T2fcb70e0** `PJ_CHOIR_MANNER_SWELL` listed in `src/sing_african.h` (isicathamiya's alone).
- **T895088fb** `<functional>` included where `std::function` is used (`src/choir.cc`, `src/choir.h`).

### Left, and why

- **T8f0a865a** the choir's dealing drawn from a counter of the choirs made, not the user's seed: in a render the
  choirs are made in the file's order, so a render repeats (the owner heard and kept the deterministic renders);
  live, a second choir differs from the first on purpose. A seed for `-inst choir` is a feature, not a fix.
- **T298debc7** the instrument's gain on the main output but not on side/dipole/part: the ensemble scales those
  itself where it mixes them (`src/ensemble.cc`); whether every path does was not traced. Postponed, unclear.
- **T39f5e1a1** baritone sax: the attack guard at `note_ <= 41` against the prime's `<= 43`. May be meant (the
  accent trimmed only where the note broke); changing it moves two notes' attacks. Needs `-note` and attack
  measurements on F#2 and G2 first.
- **T6da9d179** `PJ_BSN_TENOR_GUARD` gates three things at three limits: true; splitting a knob needs the
  bassoon's slur measurements again. **Te8988c4d** the choir's 48000: every singer is built at 48 kHz.
- **Tf2eb3067** `choir.h`'s vowel axis "four rows" against a knob said to reach six: `SungVowel` has four rows
  (`kSungVowelN = 4`); where the knob's e and i come from was not found in the time given, so no comment was
  changed on a guess.
- **T2fe4a361** `PJ_SINGER_MANNER` with a name the Latin American manners do not know: by design, the name may be
  another tradition's manner (the comment there says so); the reviewers' belief 0.63.
- **T8d8b6708, T93f20525, T4c28d405** the trill's name said at each trill (`say`, the player's running account,
  as the other lines of it), `PJ_HOLES` an experiment's override, a key outside the compass not played: as meant.
- **T37593e52** `articulation()` says "slur" before any note: harmless, the name is asked after notes.
- **Tf1fbf5af** the unused `kLineMap_recorder` table: in a file `tools/linemap.py` writes; it goes at the next
  regeneration, not by hand.
- **T4c500696** the brass section's key row spans 26.6 dB against the header's "held to +-10 dB": true of the
  row; it is the section's own level model's business (`src/brasssect.cc` reads it its own way), not looked into.
- **Tc034c3cf** designs' rows superseded at run time by `noteInfo`: commented at each such row since the
  accordion run (oboe, English horn), the rest as found.
- **Te87b628d, T7e474ec2, Tab98256a, T2beeb949, Te8eac812, Taaf0ba82, T93d6773d, T6b0f0dc5, T8f85143e** tools,
  research notes and review documents "absent": they are in the repository (`tools/`, `research/`,
  `OrchestraReviewFixes.md`), outside the snapshot.
- **Tb8c2d7df, T4e1c4520, Taecef8b1, T39cd63db** no licence file, the SoundFonts' and the flute measurements'
  attribution, papers cited by author and year: the owner's decision, not a code fix. Worth a `LICENSE` and a
  short `SOURCES.md` when the project is published.
- **T9b388874, T86b6456b** the owner's words and "the panel" in comments: the project's way of recording why.

### Seen on the way, not from the review

- Two knobs set the bagpipe's pitch: `PJ_BAGPIPE_A` (`src/voice.cc`, the whole voice resampled) and
  `PJ_BAGPIPE_PITCH` (`src/reed.cc`, `src/reedplayer.cc`, the chanter's and drones' own scaling). This is likely why
  `PJ_BAGPIPE_A=475` alone gave 442.6 Hz in the agogo run's note. Which one is meant to stay was not decided.

### Listening

An alto flute tune (`/home/jyrki/claude-tmp/claude-1000/s/562157964100/scratchpad/makealto.py` prints it as a `-seq`
line): eight bars in G minor, sounding G3..D5, tongued and slurred notes. The two renders are the same sample for
sample (largest difference 0): this run's fixes are warnings, checks and comments, and none moves the alto flute's
sound. The pair is a check that nothing was broken, not a difference to hear.

```sh
# Alto flute, lens review round 4. A: before the fixes, B: after. The files are identical.
echo "Alto flute tune, A before, B after: no difference is expected anywhere (the renders are the same sample for sample); listen only that the tune plays as it should, slurs and tongued notes from the start."
mpv /home/jyrki/pajupilli/listen/lens-alto-flute-tune-before.wav /home/jyrki/pajupilli/listen/lens-alto-flute-tune-after.wav
```

## inst-alto-recorder (2026-12-18)

25 reviewers, 84 findings merged into 44 problems over 17 files (all but `recorders.cc` and `rng.h` seen by the
earlier runs). 10 repeat earlier findings; 5 fixed here; 29 left.

Checks: `nice -n 19 make -j3` (a full rebuild, `src/knob.h` changed) built clean; `tools/test.py recorders
woodwinds`: 0 failed. The alto recorder song below renders the same sample for sample before and after.

### Already done or decided in the earlier runs

- **Tca3aad5d** `PJ_DUDUK_F4`/`G4` validated (alto run). **T00826a53** the dB list's length cannot be checked: said
  in the comment (alto run). **Tb329a550** `gmlevels_data.h`'s header (accordion run). **Tf13630a8** stream numbers
  over 32767: refused by `tools/seedaudit.py` (agogo run). **T0df07df6** the two dispatch chains.
  **T9f4eff7b** the unused `kLineMap_recorder`: goes at the next regeneration. **Tf5d98c30** gain on the side
  signals: still not traced (see the alto run). **Tbf7a73ce** `PJ_SYNTH_PREKEY`, **T26274fb6** `PJ_LINES`,
  **T13e05729** `PJ_REED_VOICEGAIN`/`PJ_CAL_TOUCHED`: all read in files outside the snapshot (`src/ensemble.cc`,
  `src/midifile.cc`, `src/reedplayer.cc`, `src/calibrate.cc`).

### Fixed: behaviour

- **T774b164b** `Performer::decide`: hardness multiplies the breath attack's limit (35 x hardness) and divides the
  accent's (90 / hardness); over about 1.6 they cross, and the breath test came first, so a stroke from rest with a
  velocity between 90 / h and 35 h, hard enough for an accent, was played as a breath attack. Hardness goes to 1.9
  by the director's accent cue (`-play`) and to 2.0 by live's controller 75. Now a stroke over the accent's limit
  is an accent. Changes only notes begun from rest at hardness over 1.6 and velocity 47..66 (at 1.9); at hardness
  1 nothing moves. Whether hardness should RAISE the breath limit at all (a soft manner, 0.6, gives fewer breath
  attacks, a hard one more) is a question for the owner: left as it is.
  No measurement or listening pair yet: `-seq` cannot set hardness, and a `-play` piece with a strong accent cue on
  a soft stroke from rest was not looked for.

### Fixed: knobs

- **T22d4e87d** `knob()`: "nan", "inf" and "infinity" are numbers to `strtod`; now refused as any other value that
  is not a number (said once, the default used).
- **T8a132f47** `PJ_BAGPIPE_A`: a value from 0 up to 200 Hz (75 for 475) was taken as concert pitch without a word;
  now it is said, as over 880 Hz. 0 or unset: concert pitch, silently.

### Fixed: comments

- **T581b048f** `src/rng.h`: `pair()` takes two 24-bit fields (bits 40-63 and 8-31), not "two 32-bit halves".
- **T241c529c** `PJ_KEYROW_TREND=0` goes back to every `NAME-row1205k` row there is, the clarinet's too: said in
  the knob's comment.

### Left, and why

- **T75bf00ff** the volume-line maps of the ocarina (keys 72..90 against a compass of 69..89) and the shakuhachi
  (60..88 against 62..93): true. A key outside its map reads the nearest row (`windLoudness` clamps), so the
  ocarina's A4..B4 are played by C5's loudness row and the shakuhachi's top five keys by E6's. The fix is a new
  measurement with `tools/linemap.py` over the right keys, a job of its own (long renders), not an edit by hand.
  Sound-relevant; postponed.
- **Tbdb88ab4** `PJ_NOLEVELS`, `PJ_NOGMLEVELS`, `PJ_NOVELGAIN`, `PJ_NOGMKEYS`, `PJ_PROJECT_LOG` are on when set,
  even to nothing: the tools set them as bare flags; changing what an empty value means could turn a measuring
  tool's switch off without a word. Left as flags.
- **Tf8289945** `velocityRemap` returns the velocity as it came where there is no table and no key level: on
  purpose (agogo run), callers pass 0 through.
- **Ta918cafd, T07cc0690** the "fiddle" rows in `gmlevels_data.h` and `velgain_data.h` are never read
  (`calibName` gives the violin's): true; they are in generated files and cost nothing. **T3ce9afea** the fiddle's
  alias written out in three more places than `calibName`: a tidy-up, not a fault.
- **T6469d67e, Tdfa319dd, T2e3ca0f3** `PJ_TRYFINGER`: no message when the key is never played, no check of the
  holes' count, one shared trial note: an experimenter's knob, checked for its alphabet since the agogo run.
- **T1cd1a692** `plainLips` keeps copies by the instrument's address for the whole run: the instruments are
  static tables and per-run copies that are never freed, so no address is used twice.
- **Tdb12e8e9** the harpsichord's trim rows not from the file's rule, **Tec024f01, T8994f1c7, T10a58c3f,
  T6ca5fe2b, Tf92e9c06, Ta26c69b3, Tbf32fc66** generated tables with hand rows, counts typed by hand, copies kept
  in step by comments, the "+ff" names: data hygiene; each would be a change to a generator in `tools/`.
- **Tac98128b, Ta7725b2a, T2c72800f, T34877d9a, T9a41b67d, T4e85bfce, Tb345f019, Td7f6c044, T835a3cba**
  structure (`gmKeyDb`'s length, `noteInfo`'s special cases, family rules in `Performer`, positional initialisers,
  counts repeated and asserted, the saxes' shared rows, the recorders' choice written twice): refactors without a
  fault to point at.
- **Ta45e5144** no near-miss help for a mistyped instrument name: a nicety. **T7be35d18** belief 0.27.

### Listening

An alto recorder dance (`/home/jyrki/claude-tmp/claude-1000/s/562157964100/scratchpad/makealtorecorder.py` prints it
as a `-seq` line): F major, F4..D6, tongued notes and slurred pairs, 12.8 s. The two renders are the same sample for
sample (largest difference 0): the one fix that can change sound (the accent against the breath attack) acts only
at a hardness over 1.6, which a `-seq` line does not set. The pair is a check that nothing was broken, not a
difference to hear.

```sh
# Alto recorder, lens review round 5. A: before the fixes, B: after. The files are identical.
echo "Alto recorder dance, A before, B after: no difference is expected anywhere (the renders are the same sample for sample); listen only that the dance plays as it should, tongued notes and slurred pairs from the start."
mpv /home/jyrki/pajupilli/listen/lens-alto-recorder-dance-before.wav /home/jyrki/pajupilli/listen/lens-alto-recorder-dance-after.wav
```


## inst-alto-sax (2026-12-18)

42 problems. Most are the shared wind code seen again under new numbers; the saxophones' own are the baritone's
C#6 and the fingering tables' lengths.

### Checked, no fault

- **Td55636da** the baritone's written C#6 keeps the fingering the soprano, alto and tenor gave up. Measured: held
  +1 c (`-note 64`), and `tools/reedcheck.py ./pajupilli baritone-sax 62 66`: 0 of 44 starts off by 20 c (six
  velocities, tongued and slurred). Kept, and the measurement written at the row in `src/designs.cc`.
- **T256fa7b4** the pan flute's `runFrom_` "never cleared": `src/player.cc:382` clears it at every note (outside
  the snapshot). **T4358ddb2** `velresponse_data.h` is read by `src/voicing.cc`. **T6ff5e09b** `linemap_data.h` is
  read by the volume line (`src/volumeline.h`). **T2b9176fe** `PJ_SYNTH_PREKEY` is read in `src/ensemble.cc`.
  **T38f90a6c** `tubeCents` takes the key modulo 12 (`src/maqam.h` `keyCents`): 0..11 and a MIDI key are the same
  to it. **T4b365135** `listen()` during a glide: the reed player calls `glideEar()` instead while gliding
  (`src/reedplayer.cc:908`).

### Already done (earlier runs)

- **T3507b7c3** `knob()` nan/inf, **Ta5de953c** `PJ_BAGPIPE_A` under 200 Hz (alto-recorder run).
- **T519b06d3** the presence-only flags, **Tfaad9b79** the fiddle's unread rows, **T09e5c233** `velocityRemap`'s
  early return, **Tec854be8** `PJ_TRYFINGER`'s scope, **Tcb508ee9** `kLineMap_recorder`, **T98ab9f08** the dB
  list's length, **T6638d733** the two dispatch chains, **T860ac1cc** positional initialisers, **Te1e66175** the
  wide `Performer`, **Td8d66b8e** the harpsichord's row of zeros, **T4a0c7b5d** `bassoonFs` in the data file:
  left before, for the reasons given in the runs above. **Td733be92** the brass section's key row down to
  -24.6 dB: still open (sound-relevant, the owner's rows).

### Fixed

- **T58b2fbe8** (4 reviewers) `src/designs.cc`: a `static_assert` for each of the 23 fingering tables
  (`kBaroqueFluteAlt` too) against the key range its instruments have in `kDesigned`; a row added without the
  range, or a shared table changed for one of its users, now stops the build. All 36 designed instruments counted
  by script first: every one matched.
- **Tde27fc53** `Resampler`: a rate of 0 or less (an instrument without its `fs`) gave a filter of NaN or a read
  before the table; now said and played without resampling.
- **Td648aeb1** `Resampler::needed`/`process`: n <= 0 is nothing to do (was a negative count and a copy with its
  ends crossed).
- **T543fcf9d** `Performer::setCalibration`: the test of a sounding key against the written lo .. hi is gone
  (`noteInfo` holds the range itself, transposition and all). No transposing design has a `natural` note today, so
  nothing sounds different.
- **Td19bb5c8** `Performer::coverAt`: the key held to 0 .. 127 for both ways (the second read its tables without
  the test the first has).
- **Tfe347835** `PJ_TRYFINGER`: the key and the resonance must be digits (`abc=xxx` was key 0, `7x=xxx` key 7,
  without a word). Checked: both now print "not understood"; `60=...:1` is taken.
- Comments: **T6c3e783f** `voice.h`: side/dipole/part share one buffer, the pointer holds until the next call.
  **T9416c545** `noteLead`'s header names all it serves, not the maracas alone. **T675f5f12** `bowSpeakAhead`'s
  header gives the table's own least and most (violin 10 .. 27 ms, viola 12 .. 25, cello 14 .. 25 loud, 45 .. 62
  soft). **T8b8e3151** the ocarina's breath: x17.5 over a pitch ratio of 3.17, more than the square (x10), not
  "about the square".

### Left, and why

- **T7c71f8fd** `gmlevels_data.h`'s "do not edit" over 12 hand rows, **T47af599c** `intervaltrim_data.h`'s
  "from 0.5 dB" over entries of 0.3 (the 0.5 is on what was heard, before the share and the gain): both headers
  are written by their tools (`tools/gmcompare.py`, `tools/intervals.py`); the fix is in the tools' emit, with
  the hand rows merged. Not done.
- **T500c35fe** no NaN test on the main output: the models reset themselves (the family test's "NaN recovery"
  passes); a test a block on every voice costs time for a case not seen.
- **T231c004e** every `Performer`'s `projRng_` starts on one seed: it is never drawn before `projectOn` seeds it
  by part and voice. True that part 0, voice 0 seeds it to the same number; one stream still.
- **T39d8aab3** 88-slot rows full, **Tb1c659fe** `LineMap`'s layout not stated, **T2e474afa** no test of
  `kLevelTrims`' names, **Tc3ba861c, Td2d305a8** the maps' provenance and lone deep rows (the tools are in
  `tools/`, outside the snapshot), **Td711ab99** no list of knobs or word on a mistyped name: hygiene and
  tooling, each a job of its own.
- **Tbe2267ae** the resampler's division a sample: a speed-up without a measured need.

### Seen on the way

- The build prints three `-Warray-bounds` warnings ("outside array bounds of float [5]") from the standard
  headers and a sign-compare at `src/midifile.cc:10810`; not looked into, not from this round's files as far as
  seen.

### Checks

`make -j3` clean of errors; `tools/test.py woodwinds family`: 0 failed.

### Listening

An alto saxophone ballad phrase (`/home/jyrki/claude-tmp/claude-1000/s/562157964100/scratchpad/makealtosax.py`
prints it as a `-seq` line): Eb major, sounding Bb3 .. Ab5, slurred runs and tongued notes, 13.5 s. The two
renders are the same sample for sample (largest difference 0): no fix of this round changes what a saxophone
plays.

```sh
# Alto saxophone, lens review round 6. A: before the fixes, B: after. The files are identical.
echo "Alto sax ballad, A before, B after: no difference is expected anywhere (the renders are the same sample for sample); listen only that the phrase plays as it should, slurred runs and tongued notes from the start."
mpv /home/jyrki/pajupilli/listen/lens-alto-sax-ballad-before.wav /home/jyrki/pajupilli/listen/lens-alto-sax-ballad-after.wav
```


## Open sound findings of the earlier runs, taken up (2026-12-18, on the owner's word)

The owner asked for before/after files that differ, and for the open sound-relevant findings to be fixed, the
dulcimer's and timpani's key rows too ("make candidates ... even if I approved faulty versions before").

### Pairs for fixes made earlier

- Wiener oboe C6 (+22 c -> -1 c), French bassoon A3 (-17 c -> +1 c), from the accordion run's **Tdbf105a2**.
  Owner, 2026-12-18: "oboe and bassoon are much better".
- Orchestra kit key 59, the second cymbal on its own calibration row (agogo run, **T19c260f1**). Per stroke
  -0.7 .. +0.7 dB, one +3.5 dB (velocity 112). Owner, 2026-12-18: "cymbal2 feels nicer, too". (The before render
  is 20.0 s, the after 15.5 s: the tail's length was not explained.)

### Fixed now

- **The oboe's C#6** ("seen on the way" in the accordion run; **Ta12a6a3d**): every tongued start fell to D5
  (-1100 c at all six velocities; slurred into, it held). Now voiced as the keys over it (`kOboeDesign`'s
  voiceFrom 86 -> 85): `tools/reedcheck.py oboe 58 89`: 3 of 364 off (C#4 soft, +25 c, as before) against 9; the
  Wiener and the Baroque oboe the same. Voiced it stood 9 dB over C6 in a file: a key-row entry for 85, -9.8 dB,
  puts it between C6 and D6 (hall -20.2 / -21.4 / -22.6 dB, dry -28.2 / -27.4 / -26.6). Owner: "much better"
  (with the two above).
- **T75bf00ff** the ocarina's and the shakuhachi's loudness maps over their real compasses (69..89 and 62..93,
  were 72..90 and 60..88): measured with `tools/linemap.py`'s own `chunk()` and fit for those two alone
  (`/home/jyrki/claude-tmp/claude-1000/s/562157964100/scratchpad/linemap_two.py`; the whole tool would have
  written the file anew and lost what is kept by hand), the tool's ranges corrected for the next full run.
  Ocarina: residual rms 0.7 dB, breath span 0.9 dB. Shakuhachi: residual rms 4.2 dB, max 10.5, breath span 5.8.
  In a phrase: the ocarina's notes move up to 1 dB, the shakuhachi's up to 3 dB.
  Owner, 2026-12-18: "ocarina-after ok, shakuhachi-top-loudness-after is ok": adopted.
- **Dulcimer and timpani key rows (T7f57604b), candidates.** Measured with `tools/keytrend.py --refine`: the
  rows' zigzag is the correction of the models' own keys (the dulcimer alone steps up to 8.1 dB from key to key,
  rms 3.45; its box). With the row the dulcimer is within 2 dB of the trend except D6 .. F#6, 5-6 dB under, where
  the row stood at its +10 limit; the timpani kept 3.5 dB steps at E3/F3, A3/Bb3 and C6/C#6. Candidate rows (in
  the tree now): two more rounds of x0.8 of what is missed, the dulcimer within +-15 dB, the timpani +-12:

  | | steps rms / max, before | after | off the trend rms, before | after |
  | --- | --- | --- | --- | --- |
  | dulcimer | 1.45 / 4.8 dB | 1.17 / 4.4 dB | 1.92 dB | 1.38 dB |
  | timpani | 0.96 / 3.5 dB | 0.64 / 2.1 dB | 1.84 dB | 1.55 dB |

  The dulcimer's D6 .. F#6 are still 3-5 dB under: the hardest stroke gives no more. The cause is the model
  (those courses on the box), not the row; not looked into. In a phrase in the hall the candidates move notes by
  2 dB at most: a small change. The old rows: `.../scratchpad/gmkeys_data.h.before-rows`.
  Owner, 2026-12-18: "dulcimer-B is ok", "timpani-B is ok": both refined rows are adopted.

### Checked, no fault

- **T39f5e1a1** the baritone sax's attack guard at 41 against the prime's 43: `tools/reedcheck.py baritone-sax
  37 48`: 0 of 124 starts off by 20 c. Left as it is.

### Still open

- **T4c500696 / Td733be92** the brass section's key row (26.6 dB span). **T14a2bd34** the harmonica's overblows
  (no such regime in the model). **T298debc7** the gain on side/dipole/part, not traced. The choir's dealing by a
  fixed seed. The accent against the breath attack (**T774b164b**) still has no pair.

## inst-analog-kit (2026-12-18)

35 problems.

### Fixed: sound

- **T9d100cf5** (4 reviewers) the drum machines' accent: `PJ_DM_ACCENT_CURVE` drives velocities over 104 past the
  full trigger (to 1.14 at 127), but `Accent` held it to 1, so every velocity from 117 up was one stroke. First
  try: let it through. `tools/test.py drum_machines` then failed twice (velocity 40 to 127 raised the level 25.4 dB
  against a limit of 24; peaks 2.12 against 1.5), so that is not the default. Now: what the curve gives over 0.95
  (velocity 113 up) is laid on 0.95 .. `PJ_DM_ACCENT_TOP` (1 by default), so each velocity keeps its own stroke,
  127 as loud as before, 113 .. 126 up to 0.5 dB softer (bar rms in the groove: 0 .. -0.3 dB).
  `PJ_DM_ACCENT_TOP=1.14`: the curve as written, the accented bars 0.4 .. 1.8 dB louder: a candidate to hear.
  Owner, 2026-12-18: "something exactly between [the default and the hot one] could be the optimal": `PJ_DM_ACCENT_TOP=1.07`
  rendered (`listen/lens-analog-kit-accents-mid.wav`): the accented bars +0.3 .. +0.9 dB over the default, half of
  the hot one's in dB. With it `drum_machines` reads 24.1 dB (key 37) against the limit of 24 and a peak of 1.91
  (key 41) against 1.5 (1.70 at 1).
  Owner, 2026-12-18: "analog-kit-accents-mid is ok": 1.07 is the default now. `drum_machines` failed on those two
  limits with it; on the owner's word ("raise the limits like you propose") they are 25 dB and 2.0 in `tools/test.py`
  now, and the group passes.
- **Te06eb50f** the machines' noise source started from a bare number (`Rng rng{20240905u}`), the same for every
  machine, and `seed()` did nothing: now `streamSeed(Stream::kDrumMachineNoise, voice)` (stream 284, appended),
  set by `DrumMachineModel::seed`. The noise is drawn anew (the same hiss, other samples).
  **One test fails by it:** `drum_machines` "analog-kit: peaks under 1.5 at velocity 127: largest 1.70 (key 41)"
  (1.43 before). The tom's stroke has a 1.2 ms click of noise, and its peak is whatever the noise's first samples
  are: the limit held by the old number's draw. Open: either the click's level is held (a model change) or the
  limit is the owner's to move; not decided here.
- **T95d2c8cd** a projected lead's drift: the phase was wrapped at 2 pi under `sin(1.3 x)`, a step of about a
  degree in the pose every 10 s. Not wrapped now.
- **Taf9b2d3b** the bow out of a phrase ran from the phrase's start, so it was a step for any phrase over 0.8 s:
  now 0.8 s from where the ending is cued.
  (Neither lead fix has a pair or a measurement yet.)

### Fixed: other

- **T04a19a71** (6 reviewers) `planKickLength`: keys and beats of different lengths: no plan, and said (was a read
  past the shorter one).
- **Tbd880e8a** `DrumKit::describe` lists every key 0..127 (the effects kit's lie under 35) and keeps a part's
  colon when it has no key.
- **T3e493104** `PJ_KIT` as a number: digits alone, 0..127 ("130" was 127, "24x" 24). Not run: `PJ_KIT` is read
  by the live player only.

### Already done, or no fault

- **T8ab1da59** the fingering tables' lengths (alto-sax run). **T15f63ba2** the accent/breath crossing
  (alto-recorder run; a test of it is still missing). **T554fdfd6** `PJ_SYNTH_PREKEY` is read in
  `src/ensemble.cc`. **Tcd42c421, Te5ef8e94, T98748e94** the fingering knobs (alto run). **T0002ad3f**
  `listen()`'s crossing state: the players reset `lastCross_` at each note (`src/player.cc:550`,
  `src/reedplayer.cc:753`, `src/hornplayer.cc:358`).

- **Tf9f6cc86** the shakuhachi's C#5, "-85 c passive": as played it is in tune (`-note 73`: +2 c; the player
  brings the open tube up), against C5's -11 c and D5's +11 c, which are the instrument's own pitches.

### Left, and why

- **T9eaf5d2e** `ringOf` takes the machines' kick T60 at the default decay: the plan is made before the piece
  plays, the decay control moves during it. True; a plan that follows the control is a design of its own.
- **T1dbc52a8** `PJ_KICK_LEN_HOLD` a share in one place and a switch in another: at the default (1) the same.
- **T4aa6feed** `Rng`'s default seed 1, **T61d20b28** `streamSeed`'s ranges checked in audit builds only,
  **T495d647e** the asserts pin the tables, not the designs' count fields, **Ta9377725** positional
  initialisers, **T61e648d1** `HoleDef` flags 0, **T6dec0250, T74940bc5, T3dee7107** table checks,
  **Td81a3fa2, T284295c4, T26a6a6ae** what a debugging knob prints, **Tec085273, T08e0c2e4** contracts in
  comments, **T786eab5c** the designs' header naming a tool not in the tree: hygiene, not done.
- **T3bd708e5, T5613db2b, Tbfc50c07** licence and attribution, **T352699ff** "no tests" (they are in
  `tools/test.py`, outside the snapshot): the owner's.

### Checks

`tools/test.py drum_kits`, `woodwinds`, `volume_lines`, `shakuhachi_natural`, `shakuhachi_aim`, `modals`: 0 failed.
`drum_machines`: the one failure above. `leads`: 7 failures (lead-fifths, pad-warm, pad-polysynth, pad-bowed,
lead-fusion, lead-fusion-hot "tuned by its autotune", lead-fifths' locked fifth), the same 7 with the binary from
before this round. `make seedaudit` was not run
for stream 284.

### Listening

```sh
# Analog kit (TR-808), lens review round 7: accents over velocity 116 were all one stroke. A: before, B1: the default now, B2: the hot candidate (PJ_DM_ACCENT_TOP=1.14).
echo "Analog kit groove, A before, B1 default, B2 hot: the first bar (to 2 s) has accents at velocity 100 and is the same; from 2 s the kick, snare, clap and cowbell accents are at 120 to 127. A and B1 are nearly alike (B1 at most 0.3 dB softer in the bars at 120 and 124); in B2 the accents are up to 1.8 dB louder and follow the velocity. Judge whether B2's harder accents are wanted. The hiss is the same kind, drawn anew in B1 and B2."
mpv /home/jyrki/pajupilli/listen/lens-analog-kit-accents-before.wav /home/jyrki/pajupilli/listen/lens-analog-kit-accents-after.wav /home/jyrki/pajupilli/listen/lens-analog-kit-accents-hot.wav
# Dulcimer key row, candidate. A: the row as approved 2026-12-05, B: refined (D6..F#6 asked up to +15 dB).
echo "Dulcimer, A old row, B candidate: from 2 s the tune goes up to D6, E6 and F#6 against A5; in A those three are the weak notes (5-6 dB under the scale when measured dry), in B a little stronger (1-2 dB). Judge whether the top notes sit more evenly, and that nothing got harsher."
mpv /home/jyrki/pajupilli/listen/lens-dulcimer-keyrow-A.wav /home/jyrki/pajupilli/listen/lens-dulcimer-keyrow-B.wav
# Timpani key row, candidate. A: the row as approved 2026-12-05, B: refined.
echo "Timpani, A old row, B candidate: from 2 s E3 and F3 alternate, then A3 and Bb3 from 4 s; in A the pair's two notes differ by about 3 dB, in B by about 2 or less. Judge whether neighbouring notes are more equal."
mpv /home/jyrki/pajupilli/listen/lens-timpani-keyrow-A.wav /home/jyrki/pajupilli/listen/lens-timpani-keyrow-B.wav
# Ocarina and shakuhachi loudness maps over their real compasses. A: before, B: after. Small differences.
echo "Ocarina, A before, B after: from 2 s the low A4 and B4 are played (they used C5's loudness row before); they are up to 1 dB softer in B. Judge whether the low notes sit naturally under the rest."
mpv /home/jyrki/pajupilli/listen/lens-ocarina-low-loudness-before.wav /home/jyrki/pajupilli/listen/lens-ocarina-low-loudness-after.wav
echo "Shakuhachi, A before, B after: from 2 s the top notes F6 to A6 are played (they used E6's loudness row before); notes are up to 3 dB louder in B, the whole phrase a little. Judge whether the top is more even."
mpv /home/jyrki/pajupilli/listen/lens-shakuhachi-top-loudness-before.wav /home/jyrki/pajupilli/listen/lens-shakuhachi-top-loudness-after.wav
```

## inst-applause (2026-12-18, afternoon)

42 problems from 80 findings. The snapshot was taken at 11:15, before the morning's later fixes, so several
findings repeat things already done; none of the 42 is about the applause model's sound (one misplaced comment
in `src/sfx.h`). Build clean, `tools/test.py drum_kits woodwinds`: 0 failed; `seedaudit.streams_order()`: no faults.

### Fixed

- **T01d29215** Orchestra kit, key 39 (castanets): `drumVelocity` read the hand clap's calibration row, which
  softened the strokes (velocity 40 -> 33, 64 -> 55, 96 -> 89). Now struck at the file's velocity, as General
  MIDI 2's own castanets key 85. **Audible**: pair below. Key 55 (suspended cymbal) keeps the splash's row
  (a cymbal's row, none of its own measured: 40 -> 55, 64 -> 80, 96 -> 108, close to the crash's); said in the comment.
- **T599b615e** SFX kit (program 56): keys 2 and 3 now reach the caxixi when it plays; other free keys under 13
  stay silent. Not rendered (needs a piece where the caxixi plays on the SFX kit).
- **Tf8ea38e9** `PJ_NOGMKEYS` is a knob as the others: 1 turns the rows off; 0, "off" or empty leaves them on
  (until now any value turned them off). All tools pass 1. Comments in `instrument.h`, `gmkeys_data.h` and
  `tools/gmcompare.py`'s header text agree.
- **Tf0ea555f** `PJ_TRYFINGER` wins over the calibration's alternative fingering (Baroque flute): the
  three-argument `noteInfo` returns whatever is not the design's table row.
- **T884802c8** `streams.h`: `kLastStream` and a `static_assert` that no entry is over 32767. `kLastStream` must be
  moved with each new entry.
- **T6d9ca744** `melodyActivity`, `planCymbalSwirls`: a tempo entry of length 0 no longer divides by 0.
- **Ta06eddb1** (part) `drumName`: `kNames[]` sized by its list, with a `static_assert` on 47 names.
- Comments: **Td7f01971** (program 48, 49 counted from 1), **Tee2d255e** (clash cymbals, suspended cymbal, tam-tam
  are built), **T3fa74889** (ten points), **Tfd7fd806** (`ringing_`), **T7e68fa0a** (flute gains make up for the
  models' output, not the instruments' loudness), **T5952b15c** (bassoon B4 has no shade), **T951efef6** (five more
  names without a trim row), **Te4d49bd0** (`gmlevels_data.h` header: the generator keeps hand rows; also in
  `tools/gmcompare.py`), **T51415b04** (oboe C#6 voiced since this morning: comments now say so).
- **T715c839e** Baritone sax ear delay 0 against the others' 0.1 s: measured, not changed.
  `tools/reedcheck.py baritone-sax 37 69`: 0 of 376 starts off by 20 c as it is. A comment now says the three
  differing values are on purpose.

### Already done in earlier rounds (same substance, new IDs)

Tb4ebfe94 (`describe()`), Td2e6d3aa (drift wrap), T8e7df925 (phrase-end bow), T727600b8 in part (table-length asserts;
the range-against-table check is still open).

### Refuted

- **T0818dcd3** `PJ_SYNTH_PREKEY` is read in `src/ensemble.cc` and `src/main.cc` (files outside the snapshot).

### Not taken up

- **Tb9264d2d** `PJ_HAT_KITBRUSH=1` uncalibrated: off by default, its comment says so.
- **T95ee487d** `busy()` at the song's end: the silence after the last bar is a real change, so the bonus for a
  swirl ending there may be wanted; unclear, and changing it re-plans swirls in every jazz piece.
- **Tc39615d0** brass section key row (to -24.6 dB): still open from earlier rounds.
- **Tb5af0d60** fiddle row unused: by design until the fiddle is measured again (comment at `instruments.cc:118`).
- **Tb66bb84b**, **T08f62068** (legacy-row knobs: no warning when a row is missing; `PJ_TUNEDPERC_KEYROW` also
  covers tuba and electric pianos), **Tb4ff31a1** (dB list length), **T8b634645** (fingering string length),
  **T727600b8** (ranges), **T1845e83f** (positional initializers), **Tbf5b9bf0** (`drumKitNow` global),
  **T456d0b99**, **Te4d1b639**, **T6de7f7ed**, **Tf99a4282**, **Tfa99e069**, **T5905a33e**, **T949ff197**, and the
  speed findings Taf50628e, T2af26d70, Te988f816: structure and upkeep, no sound; postponed.

### Listening

Applause itself is unchanged: `listen/lens-applause-before.wav` and `-after.wav` are sample-identical (max
difference 0). The audible change is the Orchestra kit's castanets (first difference at 2.02 s):

```
echo "Orchestra kit castanets from 2 s: B strikes the soft strokes a little harder (file velocity, not the hand clap's row); judge whether the soft ones still sit under the accents"
mpv /home/jyrki/pajupilli/listen/lens-orchestra-kit-castanets-before.wav /home/jyrki/pajupilli/listen/lens-orchestra-kit-castanets-after.wav
```

## inst-bagpipe (2026-12-18, late afternoon)

45 problems from 87 findings. None is about the bagpipe's own sound: `listen/lens-bagpipe-before.wav` and
`-after.wav` are sample-identical. The round's audible change is on the shehnai, which shares the reed player.
Build clean; `tools/test.py bagpipe_drones woodwinds tuning arabic_lyrics`: 0 failed.

### Fixed

- **T7e63b166 Shehnai meend glide: wrong start pitch, and (found while checking it) notes knocked an octave
  off.** The glide's start was 0.7 of the interval in units of roll, which `bendCents` turns into 200 c down or
  120 c up a unit: a semitone up began 140 c under the note (40 c past the note left), a minor third up 400 c
  under. Now it starts on the previous note's pitch (`PJ_SHEHNAI_MEEND`, 1; 0: the old arithmetic).
  Measuring that with the new `tools/meendscan.py` (every tongued pair within 5 semitones, C4 .. G5, 170 pairs,
  the second note's pitch half a second in) showed a larger fault that the review did not name: the glide left
  many notes an octave off for their whole length.

  | pairs off by 50 c, of 170 | velocity 60 | 90 | 115 |
  |---|---|---|---|
  | no idiom (`PJ_SHEHNAI_IDIOM=0`) | 4 | 2 | 1 |
  | old glide | 29 | 29 | 36 |
  | new glide from the previous pitch, no limits | | 24 | |
  | new glide with per-note limits (the default now) | 1 | 0 | 0 |

  Also 1, 0, 0 at velocities 40, 75, 105 and 0 with a 150 ms gap. The limits (`PJ_SHEHNAI_MEEND_HOLD`, 1) are
  the deepest glide of 400, 200, 100, 50, 0 c at which no pair into a note failed: no glide up into D#5 .. G5
  (50 c into D5), none down into F4, G#4, D5, D#5, E5 (50 c into E4, F#4). So the second register is mostly
  entered without a glide. Caps under 50 c were not tried; the limits rest on tongued pairs, not on slurs.
  **Audible**: pair below; in it the old build plays D5 (8.0 s) 1278 c low and E4 (11.0 s) 1268 c high.
- **Tdbeb20f2** `PJ_DIRECTOR_MAQAM`: an unknown name is said and the piece read by itself; a tonic that is not a
  number is said and read from the piece (it became C). Tried: `hijazz`, `hijaz:abc`.
- **T3eccdf4b** A piece tuned by its own quarter tones and read as bayati or rast now carries that name in the
  tuning too (it stayed "kurd", which `src/sing_tarab.cc` reads for the singer's steps). Not rendered.
- **Tfb9561a6** `PJ_PITCH`: read as a knob; not a number or outside 380 .. 480 Hz is said, 440 used.
- **T9643d38a** `PJ_MAQAM_TITLE=off` works as 0.
- **Tfa7a7f81, T7193cc3d, T357dd88c** `readMaqam`: keys outside 0 .. 127 left out, a note ending before it starts
  has no length, ticks a quarter at least 1 everywhere.
- **Tba6fa900** `PJ_HOLES` in the reed player: letters checked, read once.
- Comments: **T956588b9** (the bite defaults differ from the history above them), **T7cb41a3c** (du's eased breath
  and firmer lips are off by default), **Tb0f642c4** (husayni).

### Checked, not changed

- **T875a088b** Baroque flute key 93 at -20.1 dB: `-play` only puts a flute on the Baroque flute when every note
  is within D4 .. D6, so keys over 86 are not reached. Model alone, keys 86 .. 93: -24.1 -17.9 -15.7 -15.4 -29.1
  -23.8 -19.7 -14.8 dB; with the row -30.8 -30.0 -29.3 -31.0 -32.1 -30.8 -23.1 -34.9: the row evens them, key 92
  is 7 dB over and 93 4 dB under, not a 17 dB hole. Left.
- **T12e0aaf5** Clarinet prime during calibration: true as read, but the clarinet as approved (2026-12-13, "much
  better") learned its notes with it. A guard would re-learn the whole instrument: not done without a reason by ear.
- **Td781e5a3** Oboe C#6: done this morning (comments updated in the applause round).
- **T28f20016** "linemap data is dead": refuted, the maps are used (the ocarina's and shakuhachi's re-measured
  maps changed the sound this morning); the snapshot lacked the consumer.

### Not taken up

T342846fa (licence file: the owner's matter), T4b7bc209 (brass section row: see the open-findings section),
Taeaf6817, T6fe0ae77, T3932a364, T3752bc3f, T23a1cc9b, T59e4b712, T11ebf467, T633fc86c, Te84cc8e7, T2be01879,
Ta5e7449e, T7175cd0b, Tcdfed14a (pure fifths have no named maqam: by design), T08fe14b2 (the owner's ear is the
project's judge), and the provenance findings (tools and research notes exist outside the reviewed snapshot).

### Listening

```
echo "Shehnai, tongued steps from 2 s: A glides into each note from 40 c past the previous one and plays D5 (8.0 s) and E4 (11.0 s) an octave off; B glides from the previous pitch and holds every note; judge the glides and the two notes"
mpv /home/jyrki/pajupilli/listen/lens-shehnai-meend-before.wav /home/jyrki/pajupilli/listen/lens-shehnai-meend-after.wav
```

Owner's verdict, 2026-12-18: "they are both ok, castanets and shehnai": both adopted.

## inst-bandoneon (2026-12-18, evening)

45 findings; most repeat earlier runs under new IDs (build files and headers missing from the snapshot, `M_PI`,
MSVC builtins, C++17 not pinned, cache validation, positional initialisers, `PJ_TUNEDPERC_KEYROW`'s reach,
`PJ_SINGER_MANNER`, `PJ_LINES` / `LV_OFFSET`, the brass section's row): see those sections.

Fixed:

- **T361f1bc0** Stradella auto mode never let go: after the first bass + chord pattern every bass key under C3
  had the punch reed for the rest of the piece. Now a bass key that comes `PJ_ACC_STRADELLA_HOLD` (8 s; 0: held
  for good, as before) after the last Stradella chord plays plain, until a chord answers a bass again
  (`src/accordion.cc`, `src/accordion.h`). The bandoneon itself has no Stradella hand (`bandoneon_`), so this is
  heard on the accordions. Pair: `listen/lens-stradella-release-before/after.wav`.
- **Tc71f79b2** `PJ_TRYFINGER`: the harmonic bounded to one digit (1 .. 9) and the key to three, so no `atoi`
  overflow; a longer run is refused with the message (`src/instruments.cc`).
- **T0520254f** the recorder's and the alto recorder's identical key rows say on both that they are a pair
  (`src/gmkeys_data.h`).
- **Tcfc47f32** `src/levels_data.h`: a row-less instrument plays at 0 dB, a drum kit's piece at its `drumTrimDb`.
- **T5ef26c7f** (and the earlier runs' same finding) the brass section's key row: measured at last, after the
  crash below. With the old row the keys lay 3.0 dB rms off the SoundFonts' trend (4-5 dB over at the bottom,
  2-5 under at the top): the -24.6 dB was a real correction of a model some 25 dB louder at its top, not a
  silenced top. One refinement round (x0.8 of what was missed): 1.4 dB rms off the trend, steps 2.1 -> 1.3 dB rms
  (max 4.9). The row's comment says what it is. Pair: `listen/lens-brass-section-row-before/after.wav`.

Found on the way (committed in 28e710f): the brass section and the choir kept a pointer to a part's seated
`RoomSpec` that was gone when the section was built again (`setBrassMode`, `setChoirRole`): a wrong room or a
segmentation fault in `Room::Room`, which is what killed the brass row measurement three times. Both keep the
room by value (`src/brasssect.cc`, `src/choir.cc`, `src/ensemble.h`). The file that crashed renders to its end.

Left: **T9f336395** (the bassoon's Bb3/A3 statics shared by bassoon and French bassoon: one design today, the
finding is about a future second one), **T361f1bc0**'s alternative (documenting the latch) not needed;
the structural and portability findings as in the earlier sections.

## inst-banjo (2026-12-18, night)

48 findings, most of them structure, portability and provenance repeats (missing headers and tools in the
snapshot, dispatch chains, duplicated resamplers, knob conventions, the recorder pair: already marked).

Fixed:

- **Td252b7ba** a piece of fewer than 16 notes that names its maqam in its title was not tuned (the size guard
  returned before the title was read). The guard lets a titled piece through (`src/maqam.cc`). Pair:
  `listen/lens-banjo-rast-before/after.wav` (fourteen notes on the banjo, as a cumbus, titled "Maqam Rast": before
  equal temperament in the studio, after rast on C with E -45 c and B -43 c, in the small hall as Arabic pieces are).
- **T68d172e7** the triad scan's events skip notes of no or negative length: their off sorted before their on and
  left the key sounding to the scan's end, moving the "triads on other roots" share that decides for or against a
  maqam (`src/maqam.cc`).
- **T9919d680** `bandPull` with a listener without partials returns no pull instead of 0 / 0 (`src/band.cc`).
- **T90ccf589** (the part with an effect) guitars on programs 29 .. 31 could lead a solo but were never called by
  name at its end: `nameOf` names all of `personOf`'s guitars (`src/bandlife.cc`). The one-table refactoring: left.
- **Te7441156** `SoundingSet::step`'s floor: the comment says what it is (an absolute floor on what the band hears,
  on purpose); no change of behaviour.

Brass section tests (from the room fix's check, 3.6 hours each on the loaded machine): on the build before the room
fix "a key against a trumpet" +8.8 dB (asks 1-3) and velocity 40 -> 127 34.8 dB (asks 10-17); with the fix +8.8 dB
and 22.4 dB. Both failures are older than the fix, which brought the velocity range nearer; not looked into further.
The choir groups pass with the fix.

Left: **T4d6188b6** (the +6 dB cap on velocity gain + key row: documented where it is applied), **T15ddb103**
(hands and finger slaps only in 4/4: a design limit, to be said in bandlife.h or generalised), **Tf73fb259** (band
life seeded by note count: a re-roll of every bluegrass piece, not without the owner), **T4741e2f6**, **Tdfe1424b**
(negative knob values), **T916c4bf1** (the three raw getenv switches; PJ_NOGMKEYS was done in the applause round),
**T4e593d20** (the harpsichord's 0 dB row), and the structural ones.

Owner's verdict, 2026-12-18 night, on the banjo pair: "ok for middle east tuning, but not for bluegrass". The title
fix stays; and a string band (the banjo and the fiddle a tenth of the notes, with the acoustic guitars a quarter,
two instruments at least, hardly any orchestra, brass, synth or distortion: -play's own rule) is never read as
Arabic or Middle Eastern, whatever its tune is called; only a maqam asked for by name still tunes it
(`src/maqam.cc`). Checked on a made string band tune titled "Maqam Hijaz Breakdown" (banjo, fiddle, guitar, a hijaz
scale over a drone on D): before, "Arabic or Middle Eastern (7 points ...)", tuned to hijaz on D; now "a string
band: no maqam read from its name", equal temperament, the bluegrass playing as before. The Rast example (a banjo
alone is no band) is still tuned. `tools/test.py tuning arabic_lyrics`: 0 failed.

Owner's verdict, 2026-12-18 night, on the brass section row pair: "the brass section got better": the refined row
is adopted.

Owner's verdict, 2026-12-18 night: "lens-stradella-release-after.wav is ok": the Stradella release (8 s) is adopted.

## inst-baritone-sax (2026-12-19)

57 problems, 11 of them never verified by the review: it stopped at 24 of 25 reviewers when the local model server
went away, and the owner took it as complete ("we can pretend that we don't need the reviewer 25"). The fixes were
begun by a pi session, taken over by a second session, and finished here after the machine restarted.

### Fixed: heard

- **T26487913** the baritone's second register, tongued, began in a wrong register. Most of it was two notes, its
  sounding E4 and F#4 (written C#6, D#6): wrong for 50 .. 260 ms at every velocity. The ring that starts the note
  (`PJ_SAX_PRIME`, 1e-4 m^3/s) was one size for all saxophones, and the baritone's bore is twice the alto's in every
  length, so the same ring takes about four times the flow. It has its own now, `PJ_SAX_PRIME_BARI`, 5e-4 (1e-4: as
  before) (`src/reedplayer.cc`). Sounding C4 .. A4, six velocities from silence:

  | prime | starts wrong for 20 ms or more, of 60 | wrong in all | overshoot over the held level, mean / max |
  | --- | --- | --- | --- |
  | 1e-4 (before) | 19 | 1960 ms | 0.5 / 4.4 dB |
  | 3e-4 | 11 | 855 ms | 0.7 / 4.4 dB |
  | 5e-4 (now) | 8 | 330 ms | 0.8 / 4.7 dB |
  | 8e-4 | 5 | 250 ms | 1.2 / 5.1 dB |

  What is left at 5e-4 is G#4 and A4 at v30 .. v50, voiced notes the ring does not serve, and edges of 20 .. 25 ms.
- **T526cc133** both bagpipe pitch knobs set moved the pitch twice (the drones at 513 Hz). Moved once now, by
  `PJ_BAGPIPE_PITCH`, with a message. Found behind it: either knob alone was wrong too. The calibration and the ear
  still tuned the chanter to 440, so against drones at 475 Hz its notes lay -86 .. +74 cents off; both aim at the
  pipes' own A now (`bagpipeSoundingHz`, `src/reed.cc`; `src/calibrate.cc`, `src/reedplayer.cc`). The nine chanter
  notes of a scale, drones off, cents from just on 475 Hz (G4 A4 B4 C#5 D5 E5 F#5 G5 A5):

  | knob at 475 | before | now |
  | --- | --- | --- |
  | `PJ_BAGPIPE_PITCH` | -20 +9 +34 +52 +74 +7 -1 +3 -26 | 0 +20 +1 0 +1 0 0 0 0 |
  | `PJ_BAGPIPE_A` | +11 -8 -14 -60 -64 -12 +31 -86 -65 | 0 +3 0 0 +1 0 0 0 -1 |

  (A4's +20: see "found on the way".) The bagpipe at 440 is the same byte for byte.
- **T9b3385bb** the sustain pedal let go during a saxophone's fall or a duduk's sob released the note a second time
  at the fall's end; now once, at its end (`ReedPlayer::setHold`). A tenor fall with the pedal in it renders
  differently from that moment on.

### Fixed: refused, said or checked

- **Tfe24cd0a, T5753bc50** `PJ_MOUTHVOL` of 0 or less, a negative `PJ_REEDQ` or `PJ_REEDSWEEP`: NaN for good;
  refused with a message, the default used. `setMouth` is held over 0 the same way.
- **T03500ece** (6 reviewers) `PJ_BAGPIPE_PITCH` parsed in two places, "475abc" taken: one parse.
- **T9ea02b18** `PJ_HOLES` of another length than the instrument's holes: refused, said once. (Nothing read past the
  string before: `setHoles` stops at its end.)
- **T4fe47954** `PJ_DUDUK_DAM=57x`: refused.
- **T7fbffa59** a key outside a reed's compass was dropped without a word: said once a voice.
- **T1252f257** `Reed::resetAir` left `played_` set: cleared. Renders are the same.
- **Tb44f794e** the asserts pin the fingering tables' lengths, not the ranges: `checkDesignRanges`
  (`src/designs.cc`), asked once by `findInstrument`, names an instrument whose range and table differ and stops.
  Tried on a copy with the alto's range grown by a key: "written range 58 .. 91 is 34 keys, its fingering table has
  33 rows".
- **T2159f7b9** `kVelGainVels` must rise: a `static_assert`.
- **T7e78fc02, T3b594c12, Tc1a90b64** the reed traces: slurred starts and the ear's correction in
  `PJ_REED_TONGUE_TRACE`, the instrument's name in the reed and wall probes.
- Comments: **Tfbf396d1** (`PJ_SAX_WALL` is off by default), **T25463ad2** (the designs that use contact and meeting
  blades), **Te8545f66** (the clarinet's lip bend, 200 c), **Tef0166ce** (the Baroque flute's taper), **Tbd4fc55b**
  (`linemap_data.h` is by the sounding key; in `tools/linemap.py` too).

### Refuted

- **T0ed956bb** the shakuhachi's A6 "3 semitones flat": `-note 93` is +4 c. **T7ba1447b** its two all-open rows: C#5
  +2 c, G6 +2 c played; a bore's third resonance need not lie at three times its first.
- **T6d127dc1** a key that failed its calibration keeps its settings on purpose: they are the nearest that were found
  (`verifyNote`'s comment). **T1c63ff85** the lip trims are `exp()` of something: never 0.
- **T8ee3cd4b** the main output without a NaN test: the render loop in `src/tube.h` resets the model and silences the
  block; the family test's "NaN recovery" passes.
- **T3425f2f0** the once-only message: the knob is one value a process. Nor does a maqam or concert pitch move the
  bagpipe after a refusal (`Voice`'s constructor returns before that for an instrument with drones).
- **T5902e1ca** (its mechanism) an octave error never reaches the ear's range test: `listen` takes only periods
  within a factor 1.3 of the note. `tools/reedcheck.py` and `tools/attacks.py` find those from renders.
- **T860e0a27** rows alike at every breath are the recorders' and the whistles', which are blown at one breath. The
  baritone's D#2 at breath 0.1 (-24.6 dB) and the shehnai's C#5 (-22.1) are the bottom of rows that rise all the way,
  notes that hardly speak there, not single bad cells. Not measured again.
- **Tee194894** the two low-note guards: measured in an earlier run (T39f5e1a1), 0 of 124 starts off.
- **Tff473a44** `PJ_SYNTH_PREKEY` is read in `src/ensemble.cc`, **Te0dd9ea3** `kVelResponses` in `src/voicing.cc`;
  **Tf062d2ac, T9cf4a8b6, T42827fd4, Tecb3e5d2, T2981f41f, T43dc799e, Ta3bc9625, T1f268137, Te66261f4** the tools and the build are missing
  from the reviewers' copy only.

### Left, and why

- **Te919b9c6** `Rng`'s default seed of 1: some members are made so and seeded before they draw;
  `tools/seedaudit.py` finds two live streams on one seed. **T489fef97** what that audit leaves out (`alike()`, the
  calibration's trials) is left out on purpose.
- **Tcb46db4e** `velocityRemap` gives back a velocity as it came where there is nothing to remap: on purpose (agogo
  run). **T6bb90fee** the bassoon's A3 and Bb3 statics: one design today (bandoneon run). **T0ccff38f** the
  recorder's two rows: marked as a pair there. **T717b2619** a short dB list, **T6cf0e914** the unread
  `kLineMap_recorder`, **T720fc30f** hand rows in generated files, **T854f5956, Tb03c8871, Td456f65e** the environment and a
  pointer in debug output: left before, same reasons.
- **Tf5933e3d, Td0f13b11, T3d54670d, T25bb9402** structure (positional initialisers, the key rows' and fingerings'
  special cases, four lists for a new instrument): refactors without a fault to mend.
- **T56bbbaec, Tad1597f5** measurements quoted in comments without their full settings: true of the old ones.

### Found on the way, open

- The bagpipe's low A (A4), slurred up from G4 in `-play`, settles into a warbling state instead of a plain tone:
  partials at 435.6 Hz with sidebands 24.5 Hz apart, for the whole note. The same before this run; alone
  (`-note 69`) and in `-seq` the note is plain, -1 c.
- `tools/test.py slurs`: the oboe's slurs settle late, nine in ten within 187 ms (limit 90; it was 89 on 2026-12-04),
  4 of 378 failing. The same numbers on the build from before this run; which change brought it back was not looked for.

### Checks

Built with `make -j3`. `tools/test.py woodwinds family bagpipe_drones nan_recovery played_notes register_map
slur_stability tuning`: 0 failed; `slurs`: the oboe's alone, above. `tools/reedcheck.py baritone-sax 49 69`: 0 of 232
off by 20 c. The baritone's starts over its whole compass (sounding 37 .. 69, six velocities): 10 of 198 wrong for
20 ms or more. Alto, tenor and soprano keep their prime.

### Listening

The owner, 2026-12-19: "bagpipe got much better, baritone improved a little, take after for both". Both kept.
Heard again, 2026-12-20: "baritone-sax after is much better".

```sh
# Lens review, baritone saxophone run. A: before the fixes, B: after. The tune enters at 2 s in every file.
echo "Baritone sax alone, A before, B after. From 2 s: the first two notes (E4, F#4) and each time they come back. A begins them with a blip in a wrong register, B should speak at once. Judge also whether B's attacks are too hard."
mpv /home/jyrki/pajupilli/listen/lens-baritone-sax-starts-before.wav /home/jyrki/pajupilli/listen/lens-baritone-sax-starts-after.wav
echo "Bagpipe at Highland pitch (PJ_BAGPIPE_PITCH=475), A before, B after. From 2 s, where the tune enters over the drones: A's chanter is out of tune with the drones, up to 74 cents; B should lock to them."
mpv /home/jyrki/pajupilli/listen/lens-bagpipe-highland-before.wav /home/jyrki/pajupilli/listen/lens-bagpipe-highland-after.wav
```

## inst-baritone-sax, second review (2026-12-19)

The same snapshot (the sources of 2026-12-18 22:42, from before the fixes above) was reviewed again to 25 of 25 reviewers, which wrote over
the first list: 48 problems under new IDs, most of them the first list's. Begun by a pi session (seven edits, six kept), finished here.

### Fixed

- **Td717d117** no velocity row for the duduk, bass clarinet, clarinet in A and contrabassoon, which a file reaches by its track's name: a
  part followed the model's own few dB. Own rows measured (`src/velgain_data.h`). Level against velocity 88, a part at one velocity:

  | instrument | v16 / v48 / v127 before | now | General MIDI's curve |
  | --- | --- | --- | --- |
  | duduk | -3.3 / -2.9 / +2.3 | -24.6 / -8.8 / +5.3 | -24.7 / -8.8 / +5.3 |
  | bass-clarinet | -5.6 / -5.5 / +4.2 | -24.7 / -8.9 / +5.2 | |
  | clarinet-a | -7.7 / -7.6 / +6.1 | -24.7 / -9.2 / +5.2 | |
  | contrabassoon | -3.0 / -2.3 / +1.5 | -24.7 / -8.8 / +5.3 | |

  In an ordinary `-play` the volume lines carry the dynamics and the rows matter little: from a phrase at 90 to one at 40 the duduk drops
  1.3 dB (0.6 before), the other three as before. With `PJ_LINES=0` the duduk drops 7.4 dB (3.2 before). The E flat clarinet follows the curve
  by itself within 1 dB from velocity 16 up: no row. The shawm is reached by `-inst` alone: not measured.
- **T6ec76aea** the held reed's lift in its high register (6 degrees at the most; of the reeds only the clarinet, the oboe and the English
  horn are held so) began two octaves over the WRITTEN low note, compared with the SOUNDING key: E5 on the clarinet, A#5 on the oboe, never
  on the English horn (top A5). Over the top octave of the sounding compass now (`ReedPlayer::aim`): from A#5, F5 and A4.
- **T5b13a5c3** a player seeded again kept its hold's old stream (pi).
- **Ted9e3ca4** `PJ_NOLEVELS`, `PJ_NOGMLEVELS`, `PJ_NOVELGAIN` are knobs as `PJ_NOGMKEYS` is: 0, "off" or empty leaves the rows on (pi). All
  tools pass 1. (Left as flags in the alto sax run, Tbdb88ab4.)
- **T7cb5edc9, T6a98c81c** (a short dB list in `gmkeys_data.h`), **Tab78fbab** (a map's `n` in `linemap_data.h`): checked as the file is
  built. Tried on copies with a key taken out and an `n` one too large: neither builds. The emitting tools write the same structs.
- **T1cc4b21d** `checkDesignRanges` also asks a letter a hole in every fingering; all 30 designs have it.
- **Tac489992** an empty `PJ_DUDUK_F4` / `_G4` is unset (pi). **T02a63fa2** a negative `PJ_PIANO_AHEAD_MS` is 0 (pi). **Td4d45830**
  `PJ_BAGPIPE_TENORS` compared as a number, not cast.
- Comments: **T80fa3e3a** the slap tongue's condition is velocity and length (pi); **Tff880fcc** the trim's 35 cents (pi); **T530d24bf** which
  fingerings pass over an alternative; **T15c5431b** trims under 0.5 dB come of the division by the instrument's answer; **T4738c832** the line
  maps' layout; **T25c94591** the unread recorder map says so; **T65c47586** the velocity rows set by hand.

### Fixed before, in the first list

**Tb00bf1fa** (T526cc133), **Ta3cb7c8b** (T03500ece), **Ta262558d** (T1252f257), **T3979f1d7** (Tfbf396d1), **T4242463f** (Tef0166ce).

### Refuted

- **Tdf833f20** `PJ_BAGPIPE_GRACING=0` still plays a single grace note: so it is meant ("0: single high-G/E only",
  `OrchestraReviewFixes.md`); without one a repeated note would not be heard as two. pi's change was taken back; the comment says it.
- **Tf094ca87** the drones do not set `blowing_` once the chanter has played: the chanter is silent in a rest here, and a note after it
  starts the reed, with nothing to split by a grace. A bag that sounds through the rests would be another instrument, not a repair.
- **T0face83a** the fiddle's -0.2 dB against rows 1.4 dB apart: the rows are trims on our own levels, not the fonts' levels; those are +5.5
  and +5.3 (`research/gm_levels.md`).
- **Tf1aaad2e** `urand()` is `WindPlayer`'s, on the player's registered stream. **T2c1a9de6** `src/player.cc` clears `runFrom_` at every note.
- **T3e34213b** `PJ_SYNTH_PREKEY` is read in `src/ensemble.cc` and `src/main.cc`. **T53e02920** `LICENSE` is Apache 2.0; **T671be8f6**
  `src/lipcontact.h` is there; **Tdbe41411, T31dd94ca, T271c6658, T9d24aed7, Tb12affa6, T2081a27b, T8e61e172** the build and the tools are missing
  from the reviewers' copy only.
- **T81162711** the stale `heard_` after a wrong register: the trim is set to 0 at every new note; as T5902e1ca above.

### Left, and why

- **Tae64224b** the brass "+ff" maps' scratch script (`ffmap.py`) is indeed not kept: they would be measured again with `tools/linemap.py`'s
  measure. **Te47cca15** levels measured from the SoundFonts, no part of them copied: naming them in the README is the owner's choice.
- **Tde817903** no print of the knobs a run used: useful, not a fault. **Ta1330fde** word knobs with their own parsers: they take words.
- **Tc4fd3120** (as T489fef97), **T4bf7df43** (as Tee194894), **Tcc019473** (as T720fc30f), **T0a3909ec** (as T854f5956): the same reasons. **Tb80b8ef3**
  the rows hold for the default dynamics: so do all measured rows.

### Found on the way, open

- The duduk hardly makes dynamics in `-play`: 1.3 dB from velocity 90 to 40, where the oboe drops 5.9, the clarinet 3.8 and the bassoon 3.6.

### Checks

Built with `make -j3`. `tools/test.py woodwinds family bagpipe_drones nan_recovery register_map played_notes tuning slur_stability`: 0
failed; `slurs`: the oboe's alone, 4 of 378 and 187 ms, the same numbers as before this run. A short part in a dry room on General MIDI 1,
41, 66, 69, 71, 72, 74 and 110 renders the same byte for byte before and after.

### Listening

```sh
# Lens review, baritone sax run, second list. A: before, B: after.
echo "Duduk alone, A before, B after. The first phrase is loud in both. From 2 s the soft phrase: B should be a little softer, about 1.5 dB. A small difference; judge whether B's soft phrases still carry."
mpv /home/jyrki/pajupilli/listen/lens-duduk-dynamics-before.wav /home/jyrki/pajupilli/listen/lens-duduk-dynamics-after.wav
```

The owner, 2026-12-20: "duduk-after is better". The four velocity rows (Td717d117) stay; where the section below says they are left, this one holds.

## inst-baritone-sax (2026-12-19, second pass, 25 of 25)

The run was resumed from its own snapshot and finished at 25 of 25 reviewers: 81 findings merged into 46 problems,
0 unverified, 15 rejected by verification, stop "expert budget reached"; the verifier refuted 12 of its 12
canaries. Most items re-report what the first pass above already fixed or left; the rest are knob edge cases,
comments and provenance claims. Worked against the live tree, which a second session was editing at the same time
— two fixes (T6ec76aea, Td4d45830) had already landed there and are recorded as found, not made, here.

### Fixed

- **Ted9e3ca4** `PJ_NOGMLEVELS` / `PJ_NOLEVELS` / `PJ_NOVELGAIN` were read as `getenv(name) != nullptr`, so an
  empty value or `0` — which `knob.h` reads as off — still switched the trim off. They read `knob(name, 0) > 0`
  now, as `PJ_NOGMKEYS` did on 2026-12-18 (`src/instruments.cc`).
- **Tac489992** `PJ_DUDUK_F4` / `PJ_DUDUK_G4` took an empty string as a fingering and silently replaced the
  instrument's own; empty is unset now and the default stands (`src/instruments.cc`).
- **T02a63fa2** `noteAhead`'s piano branch returned a negative `PJ_PIANO_AHEAD_MS` unclamped, playing the note
  late; it is floored at 0 (`src/instruments.cc`).
- **T5b13a5c3** `ReedPlayer::seed()` re-seeded the voice but not `heldAim_`, so a re-seeded player kept the old
  aim's stream; `aimKind_ = false` is set before the early return, so `heldAim_` re-seeds with the new `aimSeed_`
  (`src/reedplayer.cc`).
- Comments: **Tff880fcc** (the `trimHeard_` chase is the lips under 35 cents; 120 cents is `PJ_REEDEARRANGE`, the
  ear's regime) and **T80fa3e3a** (`PJ_REED_SLAP_TONGUE` fires on velocity and note length; no accent cue is read).

### Found, not made here (the second session)

- **T6ec76aea** `aim()`'s held-aim "high" came from `inst_.lo + 24`, pinning it at 0 for several reeds; it is the
  instrument's top octave now (`src/reedplayer.cc`).
- **Td4d45830** `PJ_BAGPIPE_TENORS` turned a validated-but-unbounded double into an `int`; it is compared `>= 2`
  now, with no implementation-defined conversion.

### Already done or no fault (re-reports of the first pass)

- **Ta3cb7c8b** an invalid `PJ_BAGPIPE_PITCH` in the chanter: one parse, the "not understood" message once
  (first pass T03500ece; `src/reed.cc:45`). **Ta262558d** `Reed::resetAir` and `played_`: cleared there
  (T1252f257; `src/reed.cc:323`). **T3e34213b** `PJ_SYNTH_PREKEY` is read (`src/ensemble.cc:1324`,
  `src/main.cc:1230`; Tff473a44). **T3979f1d7** `PJ_SAX_WALL`'s comment matches the code's 0 (Tfbf396d1).
  **T4242463f** the Baroque flute's bore comment now reads 19 -> 14.0 mm with the foot to 14.8, matching
  `kBaroqueFluteBore` (Tef0166ce).

### Refuted

- **Tf1aaad2e** the jitter is not outside the registry: `urand()` is `WindPlayer::urand()`
  (`streamSeed(kWindPlayer, 0)`), and `ReedPlayer::seed()` reseeds it through `streamSeed(kReedPlayer, s)`;
  `tools/seedaudit.py` covers it.
- **Tdbe41411, T31dd94ca, T271c6658, T9d24aed7, Tb12affa6, T8e61e172** "the build system, entry point, seed
  audit, generators and research notes are absent": all are in the tree (`Makefile`, `src/main.cc`,
  `tools/seedaudit.py`, `tools/velcurve.py`, `tools/velresponse.py`, `tools/recorderlevels.py`, `weaknesses.md`,
  `OrchestraReview*.md`); the reviewers' copy narrows them out. **Tae64224b** `ffmap.py` is kept outside the repo
  on purpose, as the finding itself says.

### Left, and why

- **Tdf833f20** `PJ_BAGPIPE_GRACING=0` leaves out only the ornamental groups (throw, birl, doubling, grip); the
  catch-all single gracenote still plays. A second session documented this as intended (`OrchestraReviewFixes.md`,
  `src/reedplayer.cc:404`); the lens review wanted it gated. Left as the tree has it, the disagreement noted.
- **Tb00bf1fa** two knobs set the bagpipe pitch: the first pass consolidated them onto `PJ_BAGPIPE_PITCH`
  (`bagpipeSoundingHz`); the single knob is the cross-check.
- **T4bf7df43** `PJ_BARISAX_LOW` covers `note <= 43` in `primeOf` but `note_ <= 41` in the attack guard. The two
  gates serve different mechanisms (bore prime vs attack pressure) and the comment's C#2..G2 is 37..43; whether
  the accent guard should reach 43 is the owner's call. Left.
- **Tf094ca87** `note_` is never reset to -1 (`noteOff` restores the stack or leaves it), so the `blowing_`
  recovery at `src/reedplayer.cc:1330-1331` is unreachable after the first note. `blowing_` is set by
  noteOn/noteOff, so the recovery is redundant rather than wrong; whether the "drone on, chanter silent" state
  matters is for the owner. Left.
- **Tde817903, T81162711** the PJ_* knob switches and the ear's `heard_` are not recorded or printed: feature
  gaps, recurring.
- **T53e02920** no license or copyright statement: a project-level decision for the owner.
- **Tab78fbab, T7cb5edc9, T1cc4b21d** hand-maintained counts and invariants (`LineMap.n`, `gmkeys_data.h`'s
  "both lists", `designs.cc`'s holes-string length): structural; the asserts that exist were added by the first
  pass.
- **Ta1330fde** knobs that bypass `knob()` with hand-written parsers: the duduk F4/G4 go through it now; the rest
  are left as before.
- **Tc4fd3120** seed-collision control: `tools/seedaudit.py` is the control; "the implementation is missing" is
  not so.
- **Td717d117** duduk, shawm and the unmapped clarinet/bassoon variants have no velocity-gain row: that needs
  measured rows, not guessed ones.
- **T65c47586, Tcc019473** hand-edited rows in `velgain_data.h` and `levels_data.h`: the generators exist; the
  rows are calibration the tools do not re-derive. Left.
- **T671be8f6** the brass "+ff" rows hold only under a `lipcontact.h` / `PJ_FF_DB` configuration: a config note,
  left with the rest of the brass provenance.
- **T0face83a** `gmLevelDb`'s -0.2 dB fiddle/kontra offset rests on a SoundFont gap the current data no longer
  shows: needs a measurement. Left.
- **T15c5431b, T530d24bf, T4738c832, T2c1a9de6** comment and contract notes (`intervaltrim_data.h`'s "from
  0.5 dB", the `noteInfo` bypass attribution, the file's layout contract, `runFrom_`'s promised -1): true of the
  comments; left for a comment pass rather than mixed into behaviour.
- **Tb80b8ef3** the velgain rows that keep reed levels in a mix compensate the reed's "bite": by design at the
  default dynamics. Left.
- **T0a3909ec** raw environment values echoed unsanitized into stderr: low risk, left.
- **Te47cca15** data derived from third-party soundfonts with no attribution: a licensing question for the owner.
- **T25c94591** the orphaned `kLineMap_recorder`: left in the first pass (T6cf0e914).

### Checks

`make -j3`, no warnings. `tools/test.py family bagpipe_drones tuning register_map`: 0 failed (17 s), RT margin
311 ns/sample, NaN recovery passes. `tools/seedaudit.py` lists no two live streams on one seed.

### Listening

The default render did not change this pass. A baritone-sax phrase and a bagpipe motif both come out byte-identical
from the pre-pass and the post-pass binary (md5 `4bd1be2b...` and `b9297cc9...`): every fix here is a knob edge
case, a comment or a determinism fix, none of which a default `-seq` touches. The first pass's pair above stays the
listening reference for this instrument.

```sh
# This pass changed no default render, so there is no new A/B; the pair below is the first pass's, kept as the
# reference for the baritone saxophone (the wrong-register starts it fixed).
echo "Baritone sax, first pass: A before, B after. From 2 s the first two notes (E4, F#4) speak at once in B; in A they blip in a wrong register first."
mpv /home/jyrki/pajupilli/listen/lens-baritone-sax-starts-before.wav /home/jyrki/pajupilli/listen/lens-baritone-sax-starts-after.wav
```
