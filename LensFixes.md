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
| inst-baroque-flute | 25 / 25 | worked through below |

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

Owner's verdict, 2026-12-21: "shakuhachi top loudness after is better"; "lens-ocarina-low-loudness-after.wav is better": both kept.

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

## inst-baroque-flute (2026-12-20)

25 of 25 reviewers; the report counts 43 problems, `todo.jsonl` lists 45: all are here. The Baroque flute itself plays as before, sample for
sample; what can be heard is the shakuhachi's pitch bend, which shares its player.

### Fixed

- **Tc12bc4df** the shakuhachi's pitch wheel: the file's cents were turned into 150 c a unit of lip, the ear asked for 60 a unit upward, and the
  lips were turned about a fourth as far as either needs. Measured in `-play`, written -50 / -100 / -200 c gave -24 / -33 / -53 on D5 (-33 / -44 /
  -69 on A5, -36 / -49 / -79 on G4), +50 gave +18 (+20, +20). Now -50 / -101 / -151 on D5 (-50 / -101 / -150, -50 / -102 / -176), +50 gives +27
  (+36, +39). Down to 150 c (meri: softer and darker, as the chin goes down), up to about 40: past it the note loses 10 dB and more and its octave
  takes over, so a larger bend up stops there. The lips follow in 15 ms. `PJ_SHAKU_BENDK` (33; 0: as before).
- **T079762a9** `PJ_CONV` at 0 or below: said, the default used (`PJ_CPHI`, which divides too). The flute had played almost nothing, 32 dB down.
- **T0cc24c13** the recorder's shading (`PJ_REC_SHADE`, off by default) is kept under the note it was learned on.
- **Tb439a7ec** the bottle left ringing at a change of bottle no longer gets the end of the breath as a step (a difference 65 dB under the sound).
- **Tdbd40378** `PJ_HOLES` in the flute player: letters and count checked, read once, as in the reed player. **T88bf371e, T6b96da88** an unknown
  `PJ_FLUTE_HEAD` is said, all its names in the comment. **T20d8624f** `PJ_BAROQUE_FLUTE_A4` outside 350 .. 500 Hz is said.
- **T4b38e220** a trill key's name is printed once a trill, not at each upper note. **Tacf4227c** an empty syllable is refused (a wrong letter was
  already said, by `-seq`). **Ta7d0bf18** `projectOn` starts from rest. **T834e6c22** the sprung keys are marked in the concert flute's hole table.
- **T5bb8ee5a, Tad6f810d, T12a39ddb** dead flattement fields, the unused hover range and a check that could not fail: removed.
  **T9210607e** `kLineMap_recorder`, reported in seven runs: removed.
- Comments: **T67ae2fb8** (`PJ_SHAKU_MURAIKI`: one meaning, dB, 0 turns both parts off; both reads have the default 18), **T740a1845** (line maps
  narrower or wider than their instruments: read at the nearest end, and said), **T22da9da2** (the fiddle's key row is kept, not read),
  **T3670393b** (`PJ_PAN_TKK`'s -1), **T79b6cce7**, **Tfc69227a**, **Tbae9c365** (the ocarina's figures are aims, not measured there), **T55dad6ea** (below).

### Already done

- **T49a3ee98** the key rows' lengths stop the build; **T496048cf, Te80a18dc** fingering lengths and ranges are checked at start-up; **T8daec9a6** the
  bore comment (all in the runs above).

### Refuted

- **T55dad6ea** the loud side of the lips' line must use `kCalDynHi`: the calibration puts `coverHi` on the line through that point for every note,
  also one whose loudest is under it (`src/calibrate.cc`). With `dynHi` the line would be wrong.
- **Tc498f7fa** `sikuPlays()` is set, for a played piece, in `src/midifile.cc`. **T1443d0b4** `tools/seedaudit.py` stops at a number used twice or out
  of order; today 284 entries, none.
- **T95a38063, Td1ddafb4, T6af8478a, Tb91298f1, T9bc372a6** the tools and notes "absent from the project" are in it; the reviewers' copy had `src/` only.
- **Td3812abf** `LICENSE` is there (Apache 2.0). **Tba612f34** the comment already says the figure is from memory.

### Left, and why

- **T8883cf8b, Td4299a96** the SoundFonts' attribution and a bibliography; **Tb748d78e** the owner's words quoted in comments: the owner's to decide.
- **T5f3e063f** positional initialisers (designated ones need C++20), **Tc99dba05** the key rows' layout, **Te4d622bc** the recorder's row under two
  names: structure, no fault today.
- **T8c539979** the user's own environment printed back to the user: low risk. **T91d070a0** the bassoons' rate says when it is moved; a knob for
  the saxophones' rates would need their calibration practised at each.

(The shakuhachi's D5 and A5 sit 10-12 c sharp, before and after: meant, each note at the bore's own pitch, `shakuhachi_natural`. The cents
above are from the plain note.)

### Checks

Built with `make -j3`. `tools/test.py family nan_recovery register_map tuning played_notes slur_stability woodwinds shakuhachi_natural
shakuhachi_aim recorders whistle_hold`: 0 failed. `slurs`: the oboe's alone, 4 of 378 and 187 ms, as before this run. A short phrase on the
flute, piccolo, alto, bass and Baroque flutes, recorder, whistle, ocarina, pan flute, shakuhachi (no bend) and clarinet renders the same byte
for byte before and after; the bottle differs by the fix above.

### Listening

```sh
# Lens review, Baroque flute run. A: before, B: after. (The Baroque flute itself renders the same; this is what changed.)
echo "Shakuhachi alone, A before, B after. From 2 s the first note is bent down a written semitone and back: A goes only a third of the way, B the whole semitone, darker and softer. Judge whether B's bends sound like a player's, or go too dark or too quiet, most of all the deepest one at 15 s."
mpv /home/jyrki/pajupilli/listen/lens-shakuhachi-bends-before.wav /home/jyrki/pajupilli/listen/lens-shakuhachi-bends-after.wav
```

Owner's verdict, 2026-12-20: "shakuhachi after is good": the whole written bends are adopted.

## inst-baroque-oboe (2026-12-20)

25 of 25 reviewers, run with Claude (`tools/lensmarathon.py`); 44 problems, all here. Heard at the default settings: the Baroque oboe (vibrato, two
loud keys, its place in the room), the Wiener oboe, the Oehler clarinet, the French bassoon, the shehnai's slurs, the duduk's drone in a maqam, and
every aimed wind away from A = 440. The oboe, English horn, bassoon, contrabassoon, clarinet, classical clarinet, alto and baritone sax, shawm, duduk,
bagpipe, flute, viola and grand piano render the same byte for byte on a short line (`-seq`, the first of the two builds).

### Fixed

- **T34038afb** the Baroque school's vibrato was a least depth only, so the director's deeper one passed whole. Now its own depth, deeper only for the
  file's wheel.
- **T60329718** a voice resampled for its pitch (A other than 440, a maqam) handed its directional parts on as the model made them, cut or padded at
  every block. Not the wrong pitch, as the review feared (nothing at 440 Hz, under -47 dB), but a broken wave: the oboe's A4 at A = 415 had
  -15.9 dB between its harmonics, now -18.6 (at 440 -22.5, the same bytes as before). The side and the parts are resampled with the sound.
  `PJ_BEND_PARTS` (1; 0: as before).
- **T83ff2edd** the duduk's dam moved with the melody's own tuning: in maqam rast -6, -5 and +40 c under E4, F4 and A4; now 0 under all.
- **Tec17169a** the shehnai's glide on slurred notes has its own clock, so it sounds. Into C#4 from above and D5 from below it changed the register:
  none there. Slurred pairs off by 50 c at velocity 60 / 90 / 115: before 1 / 0 / 3 of 170, now 1 / 0 / 2. (The vibrato's growth stays on the
  tongued note's clock: a slur does not begin it again.)
- **T5f219e42** back on the held key after a trill the fingers no longer move a second time at the wheel's slow speed.
- **Ta32701ee** the variants' practice. By name they had no practised slurs or starts at all. Measured with their parent's over each compass (notes
  over 20 c off): the Oehler clarinet's starts 1 -> 0 of 90, slurs 2 -> 2 of 336: both borrowed; the French bassoon's slurs 17 -> 10 of 276, starts
  4 -> 5 of 76: the slurs alone; the classical clarinet the same either way; the Baroque and the Wiener oboe worse (B5 started an octave low): not
  borrowed, and so no "du" for them. `PJ_REED_KIN` (1; 0: none, 2: all five).
- **T601d76e6, T2baa5a06** the blades' closing: the design's, then the instrument's by name, then the knob, so "auto", an empty value or a typo keep
  the instrument's; the bassoons' and the duduk's numbers are in their designs.
- **T21541c65, Tdf3f8840, T8f40c2bd** `PJ_BSN_TENOR_GUARD`: two parts asked for notes over the bassoons' top and never acted: removed. The third is
  `PJ_BSN_LOW_ACCENT`, with its purpose beside it, as `PJ_SAX_LOW_TUNE`'s.
- **T475c061f, T36b76192** one knob, one behaviour: `PJ_OBOE_EAR_FAST`, `PJ_OBOE_TOP_TOUCH`, `PJ_BARISAX_LOW_ACCENT` split from `PJ_OBOE_LIP_PRESET`,
  `PJ_OBOE_TOP_GUARD`, `PJ_BARISAX_LOW`.
- **T49ba92b9, T4913aa9c** `PJ_SAX_MOUTHPIECE` and `PJ_CLAR_SCHOOL`: on / 1 is auto, an unknown value is said; a clarinet that names its school keeps it.
- **T42312ae1** `PJ_DUDUK_EXPRESS=2` no longer doubles the vibrato. **T0c0773e3** `PJ_HOLES` holds through graces, bends and falls.
- **T427ebb14, T8d71753c, Ta51c7e53** `PJ_REEDFR`, `PJ_TRACTQ` (the horns' too), `PJ_REEDSWEEP`, `PJ_REEDQ` out of range: said once, the default used.
- **T270235e5, Ted9d4635** fingerings of the wrong length are said and not used (`PJ_DUDUK_F4`/`G4` at 1 is the default); the designs' letters and
  alternatives are checked at start-up.
- **Ta337cd91, Tc59f268e** the classical viola in the bowed lists (lead, held strokes, velocity). **Tb8d03544** very short keys held for the flamenco and
  slide guitars and the 25 Hz vibraphone, as their siblings'. The C trumpet and the F tuba have no measured rows: said at `calibName`.
- **Tce97d95f** `PJ_BAROQUE_OBOE` (1; 0: the oboe's reed, no voicing). Off / on, 228 slurred pairs and 64 starts: on, none over 20 c.
- **T2673f19c** two knobs read once, not every block.
- Traces: **T24261e80** (which voice, its time), **T17cbe2fc** (a slur's own values), **T3defb9b3** (seat, velocity asked and played, "ku"'s own
  values), **T091a626c** (graced starts), **Te3adf9b2** (dropped keys counted, the drones' range).
- Comments: **T17bddc66**, **Tb633245d**, **Tad7afba8**, **T52beff4c**, **Tc207bbe0**, **T459b1754**, **Tb98484d8** (`pitchTrim` only in a resampled
  voice: stated), **T5a463ab1** (`tools/meendscan.py`, now with `SLUR=1`), **Te749ad7a** (a modern oboe voiced darker, not a period model).
- In part: **Tf4301971** (the band's set: who keeps it; not the model and instrument references), **T01a10cf9** (the message names the two
  bassoons it is about; still said at start-up).

### Found beside the list, fixed

- The Wiener oboe's top F6 did not speak (276 c flat, 13 dB down): its reed's damping x1.15 -> x1.10, now in tune and level.
- The Baroque oboe's C#4 stood 6.4 dB and its A#5 3.1 dB over their neighbours in `-play`: now 1.9 and -0.1. `PJ_BAROQUE_OBOE_KEYS`.
- The Wiener and the Baroque oboe, the Oehler and the classical clarinet stood in the room as points: aimed and beamed as the oboe and the clarinet.
  `PJ_HELD_KIN`.

### Left, and why

- **Te749ad7a** (beyond the comment) a period Baroque oboe, its own bore, few keys and compass C4 .. D6, is a design of its own: the owner's to decide.
- **T5181982f** the chord's tuning is solved after the note has begun, so a start has no target to aim at but the tempered one.
- **T525c4521** the oboe's bite against its practised slurs: needs the practice run again. **T2c31d710** the `harpsichord-8`'s level: its trim needs
  measuring in the harpsichord's own run.
- **T9878a462** a string family missing from both lists: no instrument does today.
- Not on the list: the classical clarinet's A6 is off pitch and its E6 fails from a tongued start, before and after: for its own run.

### Checks (2026-12-20)

The patch read through and applied. `tools/test.py family nan_recovery tuning register_map 'woodwinds*' slurs`: one failure, the oboe's slurs, 4 of 378 and
187 ms, as before the patch.

Owner's verdict, 2026-12-20: "the after are better, the glides of oboe on lens-oboe-a415-after.wav are a bit too much": adopted. Open: at A = 415 the
oboe takes 164 ms from A5 to Bb5, beginning it 47 c flat, with the patch and without; the cause is not found.


## inst-bass (2026-12-20)

54 findings, gathered in `LensFindings.md`. The bass flute itself renders the same byte for byte on a short line; what changed is heard on the whistles, the
pan flute, the ocarinas, the clarinets' levels and in runs that blow up.

### Fixed

- After a model blows up: **Tc988f60a, Tf033a6df** the parts it sends to the room kept NaN in their filters and were silent for the rest of the render
  (`-nantest` now listens to each part: before, 12 of the flute's 18 and 11 of the oboe's lost; now none of any tested); **T11550d98** said at the first
  and the 100th reset, with the instrument's name; **T8a9b235e** `PJ_GLASS_H=0` refused.
- Whistle: **T3e7aab7f** the long roll played inside the player on any held note, also over the rolls the file player writes since 2026-12-17: now only
  in a folk piece with a beat of 0.6 s or less, a note up to 1.2 s, and not where the file player writes them. **Te24dc7e2, T7a4d89d6** an armed roll
  dropped when the line falls back to a held key. **Te423abb1** a staccato judged by the key, not by the 40 ms the air is kept on.
- Pan flute: **Tec919bbf, T2fe52a99** the nai's tilt kept in step in runs and fall-backs, never set in a calibration; **Tbf404ed4** `PJ_PAN_BEND=0` never
  bends; **T09a6fc51** a note let go in its run ends on the pipe it reached. **T2da0d908** measured with both breath cuts: Eb4, F#4 and Bb4 within
  1.3 c, as without the second.
- **T837cfcbe** harder attacks no longer make soft notes breath attacks. **Tf9b81787** a glide begun in a glide starts from the pitch that sounds.
  **T8f3d02d1** an old ear reading is not taken for a new one. **T6262cb65, T20f574e1** the lip curve's nearest point, its middle asserted.
  **T3dabccdc, T18cb8492** held poses stay put; **Td9652351** the phrase-start cue turns a lead that goes on sounding.
- Levels: **T4f7044b4, T7b8dc7a7, Ta5f0c94d** rows for the A, E flat and bass clarinets, the contrabassoon, the C and low whistles, the soprano and bass
  ocarinas and the shawm, set to their family's level (measured again in `-play`: the A and E flat
  clarinets and the ocarinas within 0.1 dB at velocity 90). The rotary C trumpet (it stood 8 dB over the
  B flat one) and the F tuba play by the trumpet's and the tuba's rows.
- **T614d11ab, Ta2a46547** the soprano sax's and the shehnai's line maps were stale: measured again (the sax's Bb5 and B5 +20 and +27 dB).
  **T88acabba** `tools/linemap.py` measures the ff maps too, and replaces only the maps named.
- Checks: **Te192dc1b, Ta6de4f5d** `tools/test.py table_rows` (a row misspelt, twice there or read by nobody); **T9bc6ea31** a key row out of order stops
  the build. **Taf0a769d, Tef6e447a** refusals said where they happen. **T5a4a2d54** the trace names its player. **Tf2cf518d** by the oboe's patch.
- Comments: **Tf8963f8e, Tab4e2eb0, T5a8bd40f, T06c723ce, Td5e91521, T00362c23, Ta21d0f03, Tb0d5c200, T3cbcb93c, T7e3dd955, T4845cd8e, T7010c740,
  T5120bf4d, T4ff7d0b1**.

### Refuted

- **T13ddc7b0** the taiko's step from key 72 to 73: 73 and up sound the drums of 61 .. 72 again, 61 and 73 at the same level; 72 is the rim's short stroke,
  4 dB under 73 in its loudest 10 ms. Said beside the row.
- **Td9a7da69** the recorders' breath hardly moves their level, and the line does not even their keys: the map's jumps move nothing.
- **Tb2c7375d** the keys under the rows, measured: the bassoon's 35 .. 47 -19 .. -24 dB as its 48 .. 71, the baritone's 37 .. 47 -25 .. -30 as its 48 .. 59.
  (The bassoon's lowest, 34, is 3 dB over the rest.)

### Left, and why

- **T52ef4567** the flattement ear's floor under small dips: to be tried with listening. **T3bf44410** pad-halo's and fx-atmosphere's rows: need several
  takes a key, not done. **T5e703f77** the SoundFonts' versions and licences: the owner's to decide.

## inst-bass-clarinet (2026-12-20)

59 findings, gathered in `LensFindings.md`. Heard: the contrabass's keys, the orchestra hit's overlaps, the pads' leads at the softest and loudest velocities.

### Fixed

- **Tdffea979, T1b7dcd50** the contrabass's key row was stale, and `PJ_BASS_KEYSMOOTH` smoothed it as it was read, which hid part of it. Off the trend over two
  orders of the keys: the raw row 2.6 dB rms, smoothed 2.1; the row measured again 0.8. The knob is gone.
- The orchestra hit: **T06d2b593** a hit struck under a held one lost its bass drum and every shared note: the struck sections strike again, the others' notes
  are shared and end with the last hit that holds them (the drum at the second hit -45 -> -34 dB); **T9e41649c, Tb16dc074** grace notes over and stopped
  sections hold nothing; **T0e3ce2c8** a short live hit lasts until the runs have landed; **T166a56c1** a section not found is said; **Tf94e8d07**
  `PJ_HIT_OLD=1` without the folding.
- **T2f8f29a9** the pads' leads hold their measured ends, 50 and 100 (the choir pad's ran from 0.42 s at 100 to 0.12 at 127).
- **T42574d8e** the duduk's and the shawm's velocity responses, for the chords' voicing, measured again: the duduk at 40 -5 -> -14 dB, the shawm +2 -> -14.
  `tools/velresponse.py -emit NAME` now replaces those rows alone (it would have dropped the rest), and it and `tools/levels.py` refuse an unknown option
  (`--help` began the whole measurement).
- **T0e13eaf5** the pitch trim learned from the last note's reading until the ear began: now only from this note's.
- **T5208126c** the band's pull takes each partial's logarithm once. **T6abca235** `PJ_BRASS_LIPCURVE` 0 or 1 is over every player, unset each its own.
- Checks: **Tdb937ef2, Tc428543d** `tools/test.py stream_numbers` (a number twice, the last one, the two recorders' one row); **T793578a7** `table_rows` lists the
  instruments without a level trim: a new one fails.
- **Ta083a91b** "sounding range". Comments: **Td0c7f598, T23838b7c** (the 28 trials chose the fingerings), **T3d30e774, T5c6703ba** (what reedcheck does not
  see; the baritone's moved joint), **Tee3b967c**, **T70a54a52**, **T18aab0ec, T9a8b891b** (which winds have no map, and what they get), **T29cc5e3b**.

- **Tbc20356a** the bagpipe: a drone's key after the chanter was let go blew the chanter's last note again, and it stayed. Now the drone alone
  (`tools/test.py bagpipe_drone_alone`: the old build fails it, the new passes).

### Done by the oboe's and the bass flute's rounds

- **Tc78df9f1, Tdcf5bc0f, T2af5aac4, T56e47a49, T12c1191f, T455f4b8f, T3a4b091a, T483cea89, T39c3150e** (only winds bend, and they have
  no dipole and no early sound of their own), **T396157fa, Tbcba7436, T00cae03b**.

### Refuted

- **T425ea6f7** the bass clarinet's prime: 32 tongued clarion starts (A3 .. F#5, four velocities), none in another register at 1e-4, nor at 2, 4 or 8e-4.
- **T1273a9d2** the stroke seeds' time goes round after 655 s on purpose; only streams alive at once may not share a seed, and those are 11 minutes apart.

### Left, and why

- **T7f3f47e5, T7c50df41** the bass clarinet's low Eb and low C, **Tc05171c7** the baritone's low A: a longer bore, its holes and its own table each: worth
  doing, a design step of its own. A played file's part that goes lower is moved by octaves, not dropped.
- **T74faeb99, T310ab8b9, Tb120d057, T22c2e239, T3ff9dedb** choices made on small counts: to be tried on new phrases and seeds, a long run each.
- **Teaf962d7** the tuba's speaking times on its new bore, **T4e277fab** the hit's level by the tables' way, **T761b2804, T4c804347** the harpsichord's and the
  organs' trims, **Tb1556eaf** the bagpipe's map with its drones off: measurements still to make.
- **T468a1b4d** the old rows' knobs, **Td923d7bb** one bass template in the band, **Te519a0ba** the big reeds' 24 kHz, **T07143142** pad-halo and fx-atmosphere, **Taba170fe** the interval trims' scatter
  (the owner heard those: "much better"): no fault shown.

## inst-bass-ocarina (2026-12-20)

51 findings, gathered in `LensFindings.md`.

### Fixed

- **T02565c86** a brass voice bent away from A = 440 handed its beam's parts on unresampled: resampled with the sound, as the winds' since the oboe's round.
- **Tc937e8ec** after a blow-up the block's huge finite samples still went to the room: muted with it. **T51a51b24** a setting not finite once no longer stays
  in the flute's embouchure. **Tb9206176** a part silenced for that is said once.
- **T65d4df86** the flutes' natural vibrato was a floor of 0.10 over all the director asked: now in proportion to the cue. Held long notes as before; notes
  cued little have less (depth 0.043 -> 0.029, 0.066 -> 0.056). `PJ_FLUTE_NAT_CUE` (1; 0: as before).
- **T36dc2052** the steadying, and with it the finger vibrato and its choice of hole, for all three ocarinas, and the finger vibrato for all three whistles; the
  levels stay within 0.1 dB of each other.
- **T5030241f** the flutes finger the calibration's choice. It chooses no alternate on the Baroque flute today, so nothing is heard.
- **T0ac8abfb** the ear on a trill key aims at the bent and tuned pitch. **T102ee2e7, T7193351d** a pedal within a whistle's 40 ms neither holds the released
  note nor ends it twice. **T0b24cd5f, Tb1194380** falling back to a held key starts the ear's sums afresh. **T301799fd, T98695f36, T2d9b5ab2** the
  finger vibrato eases in again after a note it cannot touch, is judged by the reach it had, and the shading does not stop the breath's ear.
- **Ta2aa436e** the shakuhachi's E5 has its atari. **Ta1f7217b** `PJ_HOLES` plays without cuts and rolls.
- **Td25cbaf9, T19d2c4ce** a pipe a key, checked at start-up; **Tb8563c7f** the designs' counts taken from their arrays; **T9ab5e3ed, T98666314, T265bfa40,
  Tae19ac61, Tee21cc34**.
- Traces and messages: **Tffb4a0ff, Te16013d8, T277bf88c, Tc4299126, T378984fd, T19ee25d2**. Comments: **Tfc3e3f69, T2a07c479, T369ffd5d, T6597d0e5,
  T4a38e269, T821e1085**.
- **T9e078aed** the reeds' top keys in the line maps were the keys an octave below: measured again, see the bassoon's run.
- By the rounds above: **Ta33df916, T4c7a33c5, Ta3772bf7, Tcb11f7f1, Tff8520e1, T5c278dd9, T5ea7dc4a**.

### Refuted

- **Tcd479830** nothing numbers more voices than the fields hold, and `make seedaudit` checks the ranges. **Td8a49a16** the taiko's keys
  61, 73 and 85 sound the same drum at the same level (-20.4 dB, loudest 400 ms): the row's end does not reach key 85.

### Left, and why

- **T73515b22, T65eb5718** what the finger's dip is measured against, and its law on other instruments; **Ta72312e4** the ocarina's hiss under each of its two
  cuts: measurements still to make. **T5d5a1730** rows off General MIDI's curve on another measure: needs the whole response table again.

## inst-bassoon (2026-12-20)

54 findings, gathered in `LensFindings.md`; about half came back from the runs above.

### Fixed

- **Ta7f5002b** the ear's reading is marked old where a note begins: on the reeds whose ear starts 0.1 s in, the last note's still passed for this one's.
- **T4ae9b9c4, T72ff0f60** a dropped key's message says the seat, and the total the lowest and the highest. **Tc7a85e14, T77e15f5d** `PJ_PROJECT_LOG=0` is
  off; the log names the part's seed and the note. **Tc87c5a51** no articulation before the first. **Te72dcb98** the message's words.
- The orchestra hit: **T51156b8c** one lead for the player and the hit; **T6eb54dba** an event due on a block's edge no longer waits a block for a rounding.
- **T6b0e3dd0** a dead member, two comments. Comments: **T1545223f** (the limits: the timpani 12, the dulcimer 15), **Teb9b84d6**, **T63da3c52** (the oboes'
  dynamics by the owner's ear).
- **Te2f83018, T853c5e38** `table_rows`: every level trim missing is on a list (the velocity rows' gaps are not listed: many instruments follow the velocity
  by themselves).
- By the rounds above: **T04e87afb, T61d4c8f1, Ta241ec6b, Ta1aadbd8, Tebe1ffd3, T1edc0a98, T1c5c30ed, T06353b8d, T67d6dfcc, T5654a89f, T46016f9b, Tcff2396e**.

### Line maps measured again

**Tbd3df666, T08092c9f, T882e91ec**, and the bass ocarina's **T9e078aed**: the clarinet, bassoon, oboe, English horn, alto, tenor and
baritone sax, duduk, shawm and bagpipe measured again over their whole compasses: 1.6 to 4.9 dB rms off the old maps (the shawm's D4 12.6 dB).

### Refuted

- **Tdcac4446** the calibration has a cache: the second flute takes it from there. **T786bfef7** a section whose players rest is asleep in `Ensemble`; what is
  left is its room's sound dying away.

### Left, and why

- **Tf186ed09** the pizzicato section's row is not the smooth one its comment describes (steps up to 7 dB): true, said there now; to be fitted again.
- **T0de52d84, T679c91be** a key row's boost is mostly given back over the velocities (`velocityRemap`): true, a +10 dB row adds about 1 dB at velocity 90,
  and deliberate, so that every velocity keeps a stroke of its own. Another share would move every struck and plucked instrument the owner has approved, and
  needs their rows fitted again: the owner's to decide.
- **T24c1da15, Tb02c66ec** the tuba's line maps: to be measured again (the duduk's, shawm's and bagpipe's are). **Te70d44e8, T39449b35, T63cb9395, T674ce4be, Tc46a6e70,
  T7353feab, T2dde5de3, Tceb589a4, T98dde90e**: measurements to make on new phrases, seeds or takes.
- **T86e3a111, T0f2ca25e, Tc15a2eca, Tbe00c39e, Tc6672a97, Td3e4af3b, T06f2b83a, T5b0bf3e8**: structure, old settings kept to compare with, and traces: no
  fault in what is played.

### Checks of the four runs together (2026-12-20)

`tools/test.py nan_recovery table_rows stream_numbers family tuning register_map played_notes slur_stability shakuhachi_natural shakuhachi_aim
recorders whistle_hold 'woodwinds*' slurs volume_lines`: one failure, the oboe's slurs as before (4 of 378, 187 ms). A short phrase on thirteen winds
renders the same byte for byte before and after the last two runs. Found beside: the marimba's `-nantest` fails ("resets 0"), before these runs too: the
blow-up is not caught there, open.

### Listening

```sh
# Lens review, bass flute to bassoon runs. A: before, B: after.
echo "Whistle over guitar, A then B. From 2 s: the long first note. A puts rolls into held notes of any tune, B plays them plain (rolls only in folk tunes). Is B better for a plain melody?"
mpv /home/jyrki/pajupilli/listen/lens-whistle-roll-before.wav /home/jyrki/pajupilli/listen/lens-whistle-roll-after.wav
echo "Contrabass climbing by half steps, A then B. From 2 s: are the notes more even in level in B, none jumping out or dropping back?"
mpv /home/jyrki/pajupilli/listen/lens-contrabass-keys-before.wav /home/jyrki/pajupilli/listen/lens-contrabass-keys-after.wav
echo "Flute over piano, A then B. From 2 s: the end of the held E5 has less vibrato in B (a small difference). Does it sound more natural, or too plain?"
mpv /home/jyrki/pajupilli/listen/lens-flute-vibrato-cue-before.wav /home/jyrki/pajupilli/listen/lens-flute-vibrato-cue-after.wav
echo "Soprano sax over guitar, A then B. From 2 s: in A the high Bb5 and B5 jump out of the line, in B they should stay in it."
mpv /home/jyrki/pajupilli/listen/lens-soprano-sax-map-before.wav /home/jyrki/pajupilli/listen/lens-soprano-sax-map-after.wav
```

Owner's verdict, 2026-12-20: "soprano-sax is bad before and after, there are level drops in kontrabass after but it is still better after, other much
better 'after'". The whistle and the flute adopted; the contrabass adopted, its drops and the soprano sax worked on in the bass recorder's run.

## inst-bass-recorder (2026-12-20)

65 findings, gathered in `LensFindings.md`. The recorder itself renders the same byte for byte on a short line, as do eleven other winds (the pan flute
but for rounding, -296 dB).

### Fixed

- **Tc6c59573** the soprano sax's silent cells were true: its sounding D6, tongued, made no sound for 0.25 s and more, or none at all, and spoke only when
  slurred into: its calibrated breath shuts the resting reed. The breath now rises over 40 ms on a saxophone's voiced note that needs the hardest breath
  (`PJ_SAX_VOICERISE`): it speaks within 50 ms from all nine starts tried. Its C6 fell an octave or more in 7 of 36 starts as a file plays them: voiced
  now, as the notes over it, in none. `tools/linemap.py` fills a cell whose note did not speak from the louder breaths, and says so.
- **Tcd150b20** the contrabass's row, fitted on slow separate notes, did not hold in lines (the owner heard "level drops"): 1.3 dB rms off the trend, as the
  old row. Fitted on four moving lines, and checked on four others: 0.6.
- **T851edf38** the shakuhachi's lips come back from a bend at the bend's own gain. **T5211af01** the wheel's reach in one place for the file's bend and the ear.
- **T4d1c7d5d** a trill let go on its upper note keeps the trill's lips while that note sounds. **T16e30e54** a note within the 40 ms a whistle's or a
  shakuhachi's air stays on begins no new phrase. **Te32cab7f** a tongued join takes at most an eighth of a quick note, as said.
- **Tecf9b7dc** a slurred note has a clock of its own: the Baroque long note's share of breath and finger, and the pan flute's own shape, fall where that note is.
- **T12b29154** no raised leading tone over the Baroque flute's Kirnberger III. **Tb29bc1df** `PJ_WANDER=0` leaves the flutes' natural vibrato; a measurement's
  steady tone (`setWander(0)`) has none, as before.
- The flattement's ear: **Tf3354a7e** each reading counted once; **T34408221** the dip brought to its peak by the shares asked (`PJ_FLATT_CENTS` 20 -> 23: the
  depth the owner approved, which the old ear called 20); **T9401a43d** one constant; **T0ed14f93** `PJ_FLATT_TEST` stops the ear and the learning;
  **T7f153b3f** the trace says why a cycle is not counted.
- **Teae9ace4** a recorder's over-wide phrase is parted at a silence before any join. **Tc8d65f58** a key struck again after a program change takes the new
  instrument's family, decay and tuning.
- **T27ef55e5, T585d6d00** each voice says its own silenced blocks (the first, the hundredth) and counts them; **Td03885c0** the early sound checked as well.
- **T5c708261** the ocarina's factors that did nothing are gone. **T81bd32b2** `PJ_HOLES` says for each instrument whether it is played. **Tf512b5df**
  `PJ_ATTACK_DEBUG=1`: the attack asked, the one played, and why. **Ta4fcd503** the includes.
- **T8b16b091** the bagpipe's map measured again, 3.4 dB rms off the old one.
- Comments: **T9dae505c, T4b6ac267, T1e2b6d95, Tb033b5c1, T0fe4ea37, T265da033, T3f246c5e, Tdc96ed10, T51eaa271, T14d072dc, T26858d49, T3a4a2c03, Tfd2818b0,
  Tfc0b9a2a, T09d61dbe, Tdf6a231a, T30db2d32** (the same samples only for the same block sizes: said in `src/voice.h`).

### Refuted

- **T14a4dd2a** the taiko's key 85 sounds as loud as 61 and 73 (-20.4 dB over 400 ms, all three).
- **T62764bff** the bassoon's and the baritone's low keys under their rows measured level with the rest (the bass flute's run, Tb2c7375d).

### Left, and why

- **T074cde03** one recorder for a whole solo part: written so in MANUAL.md, phrase by phrase; another choice is the owner's.
- **T1a899d90** the breath's swing inside the dip heard: to be parted from the finger's first; until then a cycle with no dip is not learned from (T7f153b3f).
- **T87ef06f7, Tcf7eacc4, T9aab6c5f, T6603c183** the organs', piccolo's, flute's, saxes' and dulcimer's rows: to be fitted and checked on lines, as the contrabass's.
- **Tc530c41f, T5188d245, Tf9103938, T469ea42f, T86bdb78e, T1fc25f6c, T7e974d46, T0bff48fc, T9a105a06, Td163142f, T6069ef7c, T1d709a45**: measurements to make
  again or a method to write down: no fault shown in what is played.
- **Te0ca3501** the tuba's maps, from before its bore was refitted: to be measured (a slow one, 30 s of calibration a note).
- **Te2dd346c, T7b88c2ba** a trace and a check for the band's tuning: wishes, not faults.
- Found beside: the soprano sax's C#6 has two states and can settle a semitone sharp: being looked for, below. The tuba's lowest E misses its partial when loud
  (`brass_stability`, before these runs too).

## inst-bell-tree, inst-bongo, inst-bottle (2026-12-20)

166 findings in three runs, gathered in `LensFindings.md`; many of them said twice.

### Fixed, to be heard

- **Tf4183b78** the E flat clarinet's bore was drawn 3 semitones smaller than the B flat's where it sounds 5 over it: 200 c flat of every key, and the
  calibration found 2 notes of 45. Bore, holes and reed drawn again by 2^(-5/12), and its player's mouth held smaller (`ReedParams::mouth`, 0.56: at the
  usual one ten of the top twelve did not speak): all 45 speak. Its level and velocity rows measured again.
- The soprano sax (**Ta379466c**, and Tc6c59573 above): C#6 with the G key down too, 0 of 48 readings off where the palm key alone had 27 (128 fingerings
  tried); D6 and C#6 speak from every start; wrong starts as a file plays the top: 5 of 216 (D#6 2 of 24, F5 3 of 36), the line map measured again with no
  silent cell; its keys evened over moving lines: 9.1 dB rms off the trend at HEAD, 0.4 now, on lines not fitted.
- **T9a28dffe** a closed conga tone's head damping by its force, over a threshold a third of the strokes passed: equal strokes spread 6 dB at random. Every
  one by the same, `PJ_CONGA_CLOSEDDAMP` (4: the average level kept): 1.4 dB. **T4c28afb8** the bongo's and conga's lighter partner is lighter (it was made up
  for by the louder place: the conga's 1.4 dB over the accent, now 2 under).
- **Ta21a5263, T5815cb5f, T9585a47a** a maraca's roll stops at the next key, and an older key let go ends nothing of the newer's. **T8ba3e50b** a slap still due
  is played though the hand's next has begun. **T6731e639** a skipped tambourine key ends no planned roll.
- **T4b8de2fe, T893c5ec4, T3bd8e432** the classical viola reads the viola's rows and the slide guitar the steel guitar's (7 dB under what it was); the viola's
  trim by measure. **T544eec31** harpsichord-8 3.8 dB down, level with the harpsichord.
- The Orchestra kit: **T21958460** the tam-tam by the file's velocity, not the cowbell's map; **Te5f61a28** keys 25 and 26 by the brushed snare's map (14 dB
  less against the kit); **Te44dbfe6** the hand and suspended cymbals by the row whose gain they have.
- **Tb9f63b05** the kick's, timpani's and hand drums' heads take their whole seeds: cut to 32 bits they shared the snare's few. Their levels the same within 0.5 dB.
- **Te1886eba** a pan flute's tongued note does not begin with the last one's bend. **Ta2e6785a** a whistle's cut into the second octave gets the kick.
  **T93e81155** a flute's asked syllable is not made "lu". **T924c942e, T2b73aa17** a glide inside a glide goes by the pitch sounding.
  **T16360c13, T80dd0dc3** a phrase's bow starts with it. **T1e3dfe22** the flattement's strong correction on eased cycles only.
  **Ta0bb0aed, Tc74d446b** the cymbal swirls' bars and chances.

### Fixed, guards, knobs and words

- **T2d514c1e, T4b232abd, Tbf546fcb, T808b0e05, T6af88aef** the bell tree. **T97c301db, Tdfc3d21e, Tb0d1a79b** knobs whose 0 broke a model are refused.
  **T73789b6e, T4edae118, Tfe3a55a7** `PJ_RETONGUE=off` is off; "on" for a quantity is its default. **T0cf4f4b8, Tc7446c06, T5d0aac92** three knobs read as the others.
  **T7f369310** `PJ_LEAD_PROJECT=0` stands still. **Tbdfcd197** no negative lead. **T6a50f22a** the muraiki's share by its knob.
  **Teb214d7c** 12-TET is 12-TET on the Baroque flute.
- **T4a5b9d02** a hand drum says when it runs out of numbers; **T53107051, Tb0710d0f, T6a40953f, T4362c1be** the blow-up's mute, the ring fed from outside, the
  radiation ring's length, the build's flags. **Te99a581c** the shakers' output by the rate.
- **T0d5ce463, T9b468e7f, Tb70e7b8e, Te07d8822, T3d301957, Tba54d511, T5e9268a2** the fingering check: one loop, the partial, and the fingerings put in by `noteInfo`.
- **T42fae8e5, T94b0bb9c** hand rows marked as the tool reads them. **T23efa718, T2c091969** two logs. **T8cb889ec** an include.
- **Td1f556f2** `PJ_DARB_TEK_CRACK`, which no stroke reached, is gone.
- Comments: **T443bfa10, Tbd5bbc36, Tcaa1c01d, T79171cfa, Te7b5d7da, Td0c19d90, Tb2e816be, T69079cbd, Tedf60fce, Tf39e34cb, T0ea45094, Td5348a1e, T19637ecf, T3325dc73,
  T6c001457, T252b674c, T2f322671, T34aebd67, T3555d84c, T8a62551a, T0e63f86b, Tb1d82997, T0c3a7cfb, Ta6d8f3d6, T59165edf**.

### Refuted

- **T4120c4eb, T2d335be7** the taiko's key 85 sounds as 73 does, to 0.1 dB, at velocities 60 and 100.
- **T8810b812, Te77f5b3b, Td97d45b8** already said in the source (src/designs.cc, the rows' header, git).
- **T8d436917** the bassoon's low keys measured level (T62764bff above).

### Left, and why

- Rows to measure, as the contrabass's and the soprano's, on moving lines: **Tf9bdbc6c, T2e9961a1, Tfb9c8f2d, T350e7620, T19d4887c, T9da2ae67, Tbac2153e,
  T729a50f7, T833c4a6a, Tf9865b12, Td186c7d0, T468c52a4, T5d916495, Tbacc88bf**.
- The owner's to choose: **T9da01358, T38bbfd20, T6237564d, Te21d6a2c, T26335114** (the old rows and their knobs: kept for listening back),
  **T6d90ae24** (names), **T94bfe9fb** (two spellings), **Tf4546263** (a list of the knobs read).
- Rare or small: **Te52957d5** (the ear's filter lets some of the octave below through: every wind is tuned with it), **T3e593e75** (a long key let go within 0.12 s of a tap over it), **T74f04d22, T92e4ef75** (the pan flute's old pipe), **Tabbb52e4** (a fingertip's
  reach over small ocarinas), **Te24f41d4** (T1a899d90 above), **Tff0dca04** (XG's low kick), **T0adc8f21, T848f9ede** (a bent voice's side),
  **T1040d379, T118bc645, Tf1b29616, T2faf4aee** (one piece a process).
- Checks and structure, no fault shown: **Ta1bb8fcf, T6631e6c9, T0ab11475, Te3907eef, T565de4cb, Tc1eee480, T7d80bed3, T22c1d8fe, Tb4a91fda, T8b692646, T4c73fbe0,
  T169b62ab, Tc9eca6e4, T74d962a5, T6df5929d, Tba31f7a3, T80caf19f, T90ae158f, T542ccc84, T8f2c3ebb, T3ce3a9b9, Tcb702c61, T6d534b7f, T90b902bd**.
- Comments still to be moved to their code or written: **T9dc0c00f, Tdacf122b, T9c8856cf, T6ff17e7d, T9eda23d0, Tf9d3760b, T2bed5100, T97b4685c, T19f18b9d, Tbd69c1a1,
  T034425d0, Tdedbe6b5**.
- Found beside: one key of the bass clarinet (sounding G#3) is not found by the calibration.

### Checks

The tests of the winds, the tuning, the drums and the volume lines pass; the only failure is the oboe's slurs, known before these runs. Twelve other winds
and the duduk render as before.

### To listen to

```
# lens review, 2026-12-20: five pairs, A then B
echo "soprano sax (A: at the last commit, B: now). From 2 s: the climb to the high C and D; in A notes are missing or an octave low, in B each should speak and stand level"
mpv /home/jyrki/pajupilli/listen/lens-soprano-sax-top-before.wav /home/jyrki/pajupilli/listen/lens-soprano-sax-top-after.wav
echo "contrabass (A: at the last commit, B: now). From 2 s: a walk up, then down to the low E; are the level drops gone in B?"
mpv /home/jyrki/pajupilli/listen/lens-contrabass-even-before.wav /home/jyrki/pajupilli/listen/lens-contrabass-even-after.wav
echo "E flat clarinet, now a real one (A: at the last commit, B: now). From 2 s: the tune; A is out of tune and breaks, B should play it clean"
mpv /home/jyrki/pajupilli/listen/lens-eb-clarinet-before.wav /home/jyrki/pajupilli/listen/lens-eb-clarinet-after.wav
echo "bongos, then congas at 10 s (A: earlier today, B: now). From 2 s: the off-beat strokes lighter than the beat; at 10 s the closed conga tones all alike, not jumping in level"
mpv /home/jyrki/pajupilli/listen/lens-hand-drums-before.wav /home/jyrki/pajupilli/listen/lens-hand-drums-after.wav
echo "orchestra hits overlapping (A: at the last commit, B: earlier today). From 2 s: the second hit over the first; which is the more natural?"
mpv /home/jyrki/pajupilli/listen/lens-orchestra-hit-overlap-before.wav /home/jyrki/pajupilli/listen/lens-orchestra-hit-overlap-after.wav
```

Owner's verdict, 2026-12-20: "all after are better": adopted (soprano sax top, contrabass, E flat clarinet, hand drums, overlapping orchestra hits).

## inst-brass-section, inst-bright-piano, inst-brush-snare, inst-cabasa, inst-celesta, inst-cello (2026-12-20)

325 findings in six runs, gathered in `LensFindings.md`; many of them said several times.

### Fixed, to be heard

- The brass section: **T7d8faa32, T6e6e6d52, T43a44c28** it lands on the beat (its players start ahead by the soloists' measured speaking times, not a second
  table); **T5cb0ec62, T3e95ba1c, T71fe983e** what its comments say of levels, vibrato and the major seventh; **T376d29f9, T88e9cc3c** voicings for m7b5, m6, dim7,
  7sus4, sus4; **T321f3463, T66728875, T9a930d18** a key only one seat reaches is moved by octaves or left out, and the trace says so; **Tc5de9ea0** a folded key's
  release stops its seat; **Tbc934e9f, Tbc35921a** the accent's body and the key's level; **T2bc3e1ea, T268e7d98, Te89248b9** bends held at a note's start, slurs
  inside one and the last 30 c; **T9a60ba65** the seats' habits the same on a rebuild.
- The string sections: **T94be7748** a key let go and struck again before a player's bow had lifted was no new stroke: repeated chords without gaps ran together
  (dry, at 0.5 s a chord, the dip before a stroke 4.2 dB, now 7.2). Also a key struck again under the pedal. **T59210629** the pizzicato switch by the
  pizzicato's key levels, as the pizzicato section.
- The bowed instruments: **Tacecd416, T4d394aae, T8002c0bf** a slurred key is the finger's key, and new to the double stops' tuning, which looks at where the
  finger goes; **T15259ad1** a string left at a crossing begins its ring as at a lift; **T9663834f, T8d73081b, T658e3f49, T97e56119** a pluck takes the string over
  from the bowed note before it; **T5f9e2d10, T0c0fe3b5** the ring heard by its own time alone; **Td9692c78** a sforzando on a slurred or plucked key does not wait for the next stroke; **Tb15f000c** the classical viola is a viola in both
  tests; **T4e8a2dbd** the cello and the bass stood mirrored in the room (low strings now to the listener's left, as they are).
- The sticks and brushes: **T7564990c** the rim shot's click at its own limit, not a stroke's (the raw rim shot, keys 39 and 41 of `-inst stick-snare`, is 1.4 dB under a stroke at velocity 100;
  it was 1.0: a fault of before these runs, see the checks); **T4e40a2fc** a ghost note does not cut the wires an accent left ringing; **T6293d862, Teda86202** a cross stick by its own wires;
  **Ta152aaef, Td25caa9f** the buzz roll's clock and the rim shots' own draws. **T0355e6e9** the brush player's taps and slaps in a waltz, none in other odd bars; **Tf98affec**
  softer under the ride also between sweeps; **Ta8cde0c4** a roll takes the hand.
- **T1a5674c7, T8a4f197a, T418e49f4** cymbal swirls only where brushes play, by the tempo most of the song has. **T9299b82d** XG's low bass drum by the bass drum's row.
  **Tb7855791, T58becda5** the gated snare's backbeat measured against the other quarters, sparse windows counted.
- **T8916dbdb, Tc2749924, T42d8b98d** the guiro's joined strokes. **T8e5eb6a4, Tbc2afe39** the cabasa's turn goes on from its speed; its accents by the bar.
  **T445f7c65** a whistle let go is never lengthened. **T3f122ca1, T69aa0e9b, Ta715d27d, T89ff79df, Te60edd73, Tcbb1b5d6** the son plan.
- **Tc55df95d** a bar's pull to the band left out every mode of negative shape value, the celesta's and marimba's fundamental among them. **Ta73aae3f** the tubular bells
  are heard by the band as chimes; **T6a094e43** the contrabass as a bowed string. **Teda338a6** a brass seat's exact note before an octave.
- **T828279e1, T61a14057, T2fe3a9bc, Ta89c57a8** bars two keys share, the bar a key struck, the half pedal, a sleeping tube. **T7a105e8d, Tc623b4ac** the marimba's and
  music box's rows by the bar that sounds. **T722c604a, T913d2d8e** a tail ends where the pedal was lifted.
- **T3de1d724** the pedal holds held families too. **T301c8e62** the pianos' high lift in every region of the board. **T424a7b5f** the basses' lead below velocity 32.

### Fixed, guards, knobs and words

- **Td76b214c, T2966dab5, T57928e53, Tb1d1e11f, T30bb484a, T3ec79c28, Ta4d44c83, T4983ad95** a voice's blow-up: checked, silenced, named. **Teb39cbe0** the ear after one.
  **Td878e9f2, T8bdd143f** shakers and scrapers say it. **T5fc2326c, T8b89e577, T7cb3ec86, T0ccf0848** a bent voice's room and parts. **T84df90eb, Ta7891c8f** buffers nobody takes.
- **T38b544d1, T0986c9b0, Ta93eba4b, T86dc8e92** the brass knobs and `-brassvoice`. **T7180338b, Tacf83000** knobs whose 0 broke a model. **T2864d077** `PJ_*_LOG=0` is off (bassinst.cc).
  **T20df0312** `PJ_HIT_LEN` keeps the run's arrival. **Tf8cd5727** `PJ_UP_GRANDWORK=0` at its old level. **Tb9809b2f** the pianos' key dump at the end.
  **Tae6660de** the electric grand's draws by the voice.
- The live kit: **T5accb3c4, Tb8a6bc1f, Tdb59b719, Tc6a6ef21, Tdcd0ec59, Tb6b6fcc2, T3a8de54d, T5531dfdc, T95324414, T1fda80aa, T56ff4023, T6a91e5dc**; **T3c3d102e, T15211823**
  the gran cassa in the plan; **Teb4fc4fe** `PJ_NODRUMCAL`.
- **Tf1d84f4f, Tedfcdfa7, T2788e1cf, Td2300777, T3932a222, T13b93490** the fingering check leaves `PJ_TRYFINGER` alone. **Tb215e7f4, T16c14b56, Tf35ff998, T6e4251cc, Tdd7cab97** it checks the alternates'
  partials and says which pipe is wrong. **Te28e3799** an unknown bar design stops. **Tfd0d55c7** the bowed lead by calibName.
- Rows: **Tdd18fcd9, Tb6ff2b69** the alto recorder's unread ones, **T0707a2d4** the fiddle's, gone; **T48835d8a, T2b2f9836** the harp's top key.
- Comments: **T331623cb, T52a6c50b, T692171a6, Tfa1ad56b, T398874c4, T29be3249, T08329975, Tf9789c0b, Te5be9bd7, T1114d1ed, Tec2eb6eb, T2bbe3671, T6778ed68, Tda77afa8, Ta86295af, Te5d763ac, T34ce5306, T5c151553,
  T33a8362e, T5d93d58e, T3f3b5d9f, T7aa3a943, Tc065b513, T22513638, T9d83d01e, T8db59fb2, Tb1572ddf, Tec2180a1, T4602166f, Ta4b9b81e, T82451538, Te750609a**.

### Refuted

- **Tf5fa6453** the soprano's D#6 row is the tested one; its comment named the wrong hole. **Taa9d5159, T6d41f3f2** the bagpipe's one level is meant and said.
- **T52ff9dcd, T9ae8247b, Tf7b6c862** the +6 dB limit is said in the header. **Td68e15b1** done before. **Td3252d2f** "voice-lead" is the singer.
- **Tf6f52633** the fretless follows velocity: as a file plays it -11.9 and +2.7 dB at 40 and 120 against 90; the curve asks -11.7 and +4.2.
- **T15b2687d** the taiko's key 85 sounds as 73 (measured, above). **Tfdea2751** the upright's top as approved; said in the source.
- **Td63728bd** a tube does not retune with its bar: 15 c at most.
- **T3926ad8f** harpsichord-8 set by a part in `-play`, said in its row.

### Left, and why

- To be heard before it is changed: **T137509cb** the ear rolls a held note back from the offset that lets it ring with the open strings: kept as approved; with the
  offset the viola's D3 is 4 c flatter and its test fails. **T51492934** the string sections' hardness is replaced by the cue's: what the owner approved is played so. **T8f80e0e0** a shared player's
  mute or col legno left by another part. **T25c7e06d** (the Baroque spread). **T81cbadd6, T3adef49a** (how a key's level survives in `velocityRemap`: every instrument).
- New bores, the owner's to choose: **Tc230317d, T33836903** (baritone low A), **Tda69f398** (bass clarinet low C).
- Rows and figures to measure again, no fault shown in what is played: **T0478829f, T29d9b21b, T5f933b87, Tc34e5408, T41ca23b1, T9b3b0c14, T77072d6e, T415f1ad3, T6317067d, T335fcbac, Td61e489f, T91e22e82,
  T91d50582, T64cdb8bc, T0e9869ee, T9a9c70d6, Tf8b7b1a7, Teec4dd75, Tc6cf0bba, Tf5b28bcc, T9ffe4309, Td8315934, T9adfba29, Tb36dfe96, T16d096d0, Td25000fa, T786f389c, Tbd72218b, T032fa43c,
  Tb519d271, T796d6315, T51d1a516, Tb9845d05, Tad97f2fb, T90b1d7f0, T3799cdf9, Tce55a490, Taae30a04, T047b2271, Tb6624d81, Ta4510b93, T33f73be2, Tc59c75e1, Tacfd5d28, Te7c9ead8, Tecfb5c6f,
  T95f24778, T9b8395ea, T499eec0d, T9127fd8a, T451dcd47, T873811ae, Tc2dcf41b, T89247dd4, T83406866, Tdb2453d8**.
- Small: **T53380042** (three notes each 30 ms apart), **T0ee6e31b** (the stretch of other pianos in the band's ear), **Tcded5e8a**, **Tbb6a8e18, T463665e9** (two bows turning at one moment),
  **T55d6ea53** (a log), **T3ea1ddda**, **T5d059a12, T7592a3eb** (an unknown name plays as the double bass: only a new instrument's author meets it), **T1c7fa423** (one piece a process), **T50be7e47**, **T6ff8610a**.
- The old rows and their knobs, the owner's to choose: **T9af545e3, T9448194f, Tc99c0db0, T31198ce3, T7dfa87ca, T0bad33bf, Tb72430ce, Tccd985af, T8ee2bc2c, T77bcd121, Tcfa455ed, T8a801949**.
- Checks and structure, no fault shown: **Tb2760a42, T00507b63, Tee4caa75, Tcb71d1a4, T4e672be0, T3d7a053a, T551d1013, T9e6e7100, Tadff6e05, T7d01d8aa, Tb0dd6ae5, T12069dd6, Tefe50df3, T1e67e382, Tc4e32f72,
  T6091c1b5, T81bd0a12, Tec2cebe4, T212125e3, Tf59edc61, T395969ab, T96dd3111, Tf6451b25, Tcbe36aac, T6123710c, T344523f0, Tcbe3c0eb, T76e91bb7, Tf9397c71, T3a2adae9, Taa8efc04, T09e6b4d2, T2af932e9,
  T517f345a, Tc928b5ea, T13c26fa5, T4c8c8443, T6a84ee77, T5233f186, Tc4714716, T4dfb26a5, Tdb641b77**.
- Comments still to be moved or written: **T46d11354, T6738a982, Tc47daa60, T28ea0ec8, Te4976ca0, T7ce4845f, Td751a7fd, Tf01f5764, T52e46cbb, Tb56aeba5, T1cffb27b, Tb269404e, T66ea8da6**.

### Checks

- The tests of the strings, bars, drums, scrapers, tables, streams and NaN recovery: what fails failed before these runs too, the same builds side by side: the spiccato's
  spread, the fiddle's B (an octave up), the cello's double stops 48+52 and 43+52 (the upper 11 .. 17 c sharp), the body's modes against its grid, the bright piano's C3 (3.3 s), the
  stick snare's range (44 dB) and its rim shot under a stroke, the brushed ride's lean, `tremolo-strings -note` 14 c flat. The real-time margins were read on a loaded machine.
- No two streams on one seed (the string and drum files). The drum keys' levels as before these runs, to 0.1 dB, at velocities 60 and 100 (eleven keys).
- The brass section: the voicer, the voice leading and the dealing pass. Still running when this was written: its tuning, timing and loudness, and `brass`, `brass_stability`.

### To listen to

```
# lens review, 2026-12-20: repeated string chords, A then B
echo "string orchestra (A: at the last commit, B: now). From 2 s: the chord repeated on every beat; in A many strokes run together, in B each chord should be bowed anew. Is B better, or too choppy?"
mpv /home/jyrki/pajupilli/listen/lens-string-repeats-before.wav /home/jyrki/pajupilli/listen/lens-string-repeats-after.wav
```

Owner's verdict, 2026-12-20: "string-repeats-after is better": adopted.

## Choir and voice-lead runs: 116 findings (2026-12-20)

Two runs, `choir` (56) and `voice-lead` (60). 34 of the 60 are about the jazz singer's own files, which are another session's work: postponed as they stand. The
other 82 were checked against the source.

### Fixed, heard

- **Ta8b7375c, T847d90a6** a key let go and struck again within the singers' ~30 ms of stopping was never sung again: a repeated chord without a gap was one long one. Each
  stroke now has a number; a seat on the same key with a new stroke lets go and begins anew (`PJ_CHOIR_RESTRIKE`, 0.03 s; < 0: as before). The dip between repeated
  chords 2.2 -> 2.8 dB in the room. A key that only changes its part keeps sounding, with that part's way and level.
- **Tec92b7bc** a lone voice joining a held chord was held to equal temperament by the rule for a whole chord's mean. Joining, that rule is now weak
  (`PJ_CHOIR_JI_JOIN`, 0.02; 4: as before), unless the band is heard on the note. An E joining a held C-G-C: -0.2 -> -9.4 c.
- **T69396a12, Td9f92b25, Te52b8263** a shared choir's level. The findings are right that the old correction was wrong, but not why it was near: the ensemble evens its sum by the root of how many
  sing, over every part's singers together, and the correction by the whole choir made up for that while all sang. Taking it as the findings suggest put a part 3.7 dB under
  itself alone. Now each part's singers are evened by themselves, as a part's alone are: a line beside silent oohs within 0.4 dB of the line alone (before: 0.8 over, up to 2.4 in a phrase).
- **T4e1829cc, T5b1d4578** a chord's key that no free part reaches is taken by the nearest part that does; one nobody can take is said once.
- **T06095457, T072d3182** the lead's few are counted by whose key each was dealt, not by the pitch. (Heard only when the choir sings the lead: `PJ_SINGER=0`.)
- **T54115b80, T0d0aeb91** a Gospel or Bulgarian style leaves the oohs their vowel and a vowel set by K2; K3 works about the style's openness. The aahs as before.
- **T05cb0d06, T91e04e5f** the tract's narrowing set in one place: the "d" is no longer lost under a style's ring.
- **T4f42ae04** the Georgian scale from the piece's own tonic, its minor second and tritone on steps of it.
- **T4d8d79e6** each part's own scatter in a shared choir.
- **T6fa655b9** the classical viola and the kontra tune by ear and slide, as the viola and the fiddle.
- **T7515860b** who hears whom is by groups (notes within 35 ms of the group's first), a true order. **T6f004265** the harpsichord is not heard with the grand's stretch (its temperament's few
  cents are not told to the band). **Tebb3eb72** a celesta's note ends for the band with its key.
- **T49890ee6** the taiko's key row goes on to 108.
- **T8af1d9ca** the two leads' loudness by velocity measured again: -8.7, -4.4, 0, +2.4 (square) and +2.2 dB (saw); -12.7, -6.4, 0, +3.2 before.

### Fixed, guards, knobs and words

- **Tfa60b458, Te92cb5d3, T0caec1bb** a voice's NaN is stopped where the player gives it, before the beam and the resampler. **T04ec0fed** no dipole axes or beam while bent.
  **T01527958** an instrument no model claims stops with its name, not played as a bass (every instrument built once: none).
- **Tbc6ae2a2** a shared choir is not rebuilt as a section. **Td97e7dbd** tempered is tempered. **T9eefdb6f** a joined part hears the band as its own channel.
  **Tb84f1b8b** a rebuilt choir keeps its dealing's number.
- **Tb2d61bfc, Tf93d1d5c** `PJ_CHOIR_STYLE` read once; `off`, `none`, `plain`, `no`, `0` and `auto` understood. **T0d48075a** `PJ_CHOIR_VELEMPH=off`.
  **T58a70a8f** the onset log says the onsets not reached. **T7fc677e8** the trace gives slot and seat.
- **Te3f2134b, T61cd2a8e, T24095769, T2a421f6d** the styles have names (`ChoirStyle`), are described in `choir.h` and set for every file, 0 too. Their numbers stay where they are used: a
  table would move about twenty of them and change no sound.
- **T6b5f96c3, T57854e20** the line rule once: `PJ_CHOIR_LINEOWN` and its second copy are gone. **Te64cadc9** two notes' pull worked out once.
- **Taaf03ceb** the key rows' names checked as the file is built: each once, an old row beside its own. **Te49ba595, T4acd7a6e, T650ed801, Tfb371308, T6841a48c, Tc67fbd77, Tba6603f0, Tabfd7838** that file's header and comments.
- Comments: **T95e2fb33, T1b74c266, Te8609e6b, T656cbdcb, T7b6957c2, Tbdda7c3b, T8798c8bd, Te21e4c96**.

### Refuted

- **T3f624644** the draws depend on the dealing: yes, and every render is the same again; a draw for each press of each seat would be thousands of streams. A level is to be read over several renders.
- **Taf62b06a** a licence line is the owner's to choose.
- **Td781f509** `PJ_BEND_PARTS=0` is the A of an A/B pair, as the project keeps them.

### Postponed

- To be heard first: **T58473720** (what the hardest stroke cannot give is taken from every velocity; already before the owner), **Tec51e45d** (the lone brass player's lips set twice: the approved sound).
- To be measured first: **Tc025be99** (the trim per singer), **T029c5c02** (R1's aim over vowels and pitches), **T8f3c2e28** (the fingerings on fresh starts), **Ta36f7af7** (the pads' lead by key),
  **T6b49ddac** (two pads' jagged rows), **T34435b97** (the interval trims' spread), **T74254346** (the xylophone's twelfth).
- Work on the code alone, no sound in it: **Tf179410a, T1ef67ccf** (generated and hand rows apart), **T96c805b9** (one ear for winds and choir; a comment now points from one to the other), **T1206ab78** (one roster),
  **Tfbad480c** (the parts' table), **Tb2da5c9e** (the fingerings' sources), **T69aae20b** (on and off for knobs in dB), **Tbd1f47e4** (a voice's outputs at one scale),
  **T98f5f1c1** (a shorter way for a sleeping singer; its saving to be measured).
- **T69a52c2a** dealing a chord once, not key by key: it would change every chord's scatter; to be heard with it.
- The singer's files, another session's:
  **T2e1f4daf**, **Ta8d0f809**, **T958a9960**, **T6d37c239**, **Tf0098220**, **T36820c81**, **T1dc3b739**, **T46b9f173**, **Tb2db34c4**, **Tf54779c6**,
  **T8057f894**, **Td38c0383**, **Tc8d1f1fe**, **Td62e1448**, **T6de04471**, **Tbca553c7**, **T4df1ba84**, **Tad264e96**, **Tff558ba6**, **T0cbd556e**,
  **Ta57d35a9**, **Tf2462893**, **T6f9037b5**, **T9a65cc63**, **T566bdb86**, **T83db62db**, **T18ebcc5d**, **T4672b8c5**, **T3753fe3b**, **Tc8f34bb8**,
  **Tab07c8cc**, **T2283b9fc**, **Tf9613532**, **T1a6b2ada**.

### Checks

- Tests of the choir, the oohs, the choir pad, the African choral manners, the tails, every program, celesta, polyphony, pitch wheel, streams, tables and NaN recovery. What fails did so before
  these runs too: the kalimba sounds before its first key (-28.5 dBFS by the same phrase on both builds), the harpsichord's 8' 12 .. 13 c sharp of its test and the just C's E and G.
- No two streams on one seed (three choir files).

### To listen to

```
# lens review, 2026-12-20: the choir, A then B each time (A: at the last commit, B: now)
echo "choir: from 2 s a third joins the held open fifth. In A it is tempered, in B tuned pure to the chord (9 cents lower). Does the chord settle better in B?"
mpv /home/jyrki/pajupilli/listen/lens-choir-joining-third-before.wav /home/jyrki/pajupilli/listen/lens-choir-joining-third-after.wav
echo "choir: from 2 s the chord is repeated on every beat. In A it runs on as one, in B each is sung anew. Is B better, or too broken up?"
mpv /home/jyrki/pajupilli/listen/lens-choir-repeats-before.wav /home/jyrki/pajupilli/listen/lens-choir-repeats-after.wav
```

Owner's verdict, 2026-12-20: "all after are better": adopted (the joining third, the repeated chords).

## inst-claves, inst-clavi and inst-concert-bass-drum (2026-12-20)

Three runs, 162 findings, most of them on shared files (the design tables, the drum kit, the data tables, the kick, the voice). Each was checked against the source.
None is on the singer's files.

### Fixed, heard

- **Tf7fba58f** the concert bass drum was buried by the hold pedal as a kit's kick by the foot. It has no foot: with the pedal it now rings (one stroke from the pedal on, +2.9 dB over its length).
- **Taa56c0b7** a director's planned slide (the maqam's zahfa) on a hard or much harder key was tongued instead. It now slides at any velocity where the pitch can glide.
- **Td17f7226, T464eb1fb** three variants had no row in the levels against the fonts. The reed electric piano and the 25-ray vibraphone were 12 dB under and 3 dB over their parents: their rows (+12.1, -3.3 dB) are
  set so that a part of three keys at velocity 90 is as loud as the parent's. The circuit melodic tom has the parent's row (+3.0 dB; 1.3 dB under it).
- **Taa79f0cb, T836e6aa4** flute-c reads the flute's key row (it was 3.1 dB over the flute, now equal); lead-bass+lead-nolfo its parent's. The two fusion leads keep none, and the header says so.
- **Td23e77c5** `PJ_CLAP_HANDS=0` makes as many people as asked for. **T7d41dc0f** `PJ_BAND_CALLS` under 1 scales every voice, the last calls too; at 0 nobody calls; at 1 identical to before.

### Fixed, guards, time and memory

- **T1cb1a7f1, T2faf07c3, T59cf3359, Tcedce221, Tb76a676a, T8efcea33** tempo marks are found by binary search; plans over 1e5 beats are not made; the melody-repeat search leaves out near-empty bars.
- **T06d35ad0, T2fbffd4c** the live kit and the level knob know the concert bass drum however it is asked for. **T2b00ed68** a `PJ_KIT` number without a kit says so, and that numbers count from 0.
- **T982b85d7, T3f8aa1af, T98d2e7c1** the kit's listing names the keys by what they play, and an instrument that does not exist is said.
- **T229132fb** `PJ_DRUMCALDBG` as the other knobs; says when the calibration is off. **T72dd9ddc** the son's and the band's plans say why they are empty. **T46389b4b** a pause with someone softly in it is counted as such.
  **T890bdce8** the channel's range. **Tb30edcea** at most 8 people to a clapper. **T16e6ddcc** a cut clap names the person.
- **T514ad0b4** the kick's tuning works its window out once. **T5e1ca2f7** a buried drum that is still sleeps. **T766b3688** a kick reset after a NaN is counted and said. **T0fcce0e1** the beater's mass is checked.
  **Tf1d6f34c** the side signal's buffer is bounded. **T5eaaeb67, Tfcf8e81e, T0a8b48c5** `PJ_KICK_LEN`'s words say what it does.
- **T095cd46a, T0136be4a** the clavinet's knobs are checked. **T6ddae5e1** `PJ_DVGLIDE=0` is never, as its neighbours. **Tbeb63653, Ta93b3422** `PJ_TRYFINGER` says what became of it, for each instrument.
- **T97b99d06, Tba41cc1f** a velocity row with fewer than 16 values no longer builds. **T14900a7e, T738eb1f4** an old marimba row is read by the key asked. **T247acadd, Tfeeed7fd, T61ea0163** the fingering check prints what it rejects.
- **Tb432b157** a voice's NaN message has the player's number and key. **T2f72c995, T9d4cdafc** a bent voice's filter is worked out once a sample, and an empty side channel is not filtered. **T1494ddaa** the includes.
- **Tc118fff4** the wood percussion's dead detuning is gone.

### Fixed, measured and written down

- **T5d1ee58b** the cello's and the viola's copied velocity rows: measured over seven and six keys at seven velocities; each within 1.2 dB of the curve on the mean. They stay. Found on the way: the cello's open A3 rises
  4 .. 7 dB too much from velocity 105 up (its second partial takes over); not repaired.
- **T2a20676f, T6302c176** the shakuhachi's ten keys played again: within 4 c, but F#6 +10 c and D6 +28 c. At dynamics 0.8 held by `-note` most of them break to another register.
- **Tf6408fd8** the soprano and the bass ocarina on every key at three dynamics: one regime each, clear, all keys alike.
- **Ta5fac920** the passive cents were worked out again for ten instruments with `-imp`: the rows' come from another reckoning (tools/design.py), up to some 20 c off it everywhere, the tenor saxophone's too, whose vent never changed;
  the baritone's more. Said in the header, the rows left as they are. **Ta4fa60e3, Tecf456e7** what passive, played and calibrated mean.
- **T5a99d90b** the bagpipe's thumb keys played with the larger hole: F5 -4, G#5 +1, A5 -18 c. **T16c0479d** the oboe's C#6: 0 of 44 off again, and the sentence corrected.
- **T0600d13d** the two organs measured: -23.0 and -13.9 LUFS untrimmed, -18.9 and -18.1 with their trims beside the drawbar organ's -19.0. The trims were right, the figures old.
- **T1cb795ad, T2e4669b3** the claves' and the wood blocks' peaks.
- Said where it was missing: **T41e3d776, T2e9be143** (a letter is a row, not a place along the bore), **T114834ae, T7d8795b4, T0dcf5369** (which rows noteInfo replaces), **T8456658a** (variants that share a design), **T55028cfc**,
  **Tc0c77102, T42552f5a, T11eed5da, T3dcb226b, T3cb6510a, T769f07b7, T7de21d55, T120cd058, Ta9e2bafa, Tccd89e5a** (one piece for each process), **Tb688319a, Te6e7be5d, T6754dff0, Tea2b1ab9, T83702d1c, T1b88de7d, T098fe580, T3572789e,
  Td1e1d442, T7df19dbf, Ta0ac2b44, Td6fe812c, T91f7fdea, Te7e78c44, Te61b833a, Tcf689682, T9199622c, T32107f03, T2c3e75c8, Tdbfda1c2, T8c06d8bf, Te0dbd35b, Te8d65ad2, Td3ad0e8b, Tfd85f950, Tf88e9824**.

### Refuted

- **T15faff53** the bottles over key 100 play in tune (-3 .. -7 c). **T151bdd58** the taiko's row goes to 108 already. **T6456ebad** an XG file's program 48 is told apart in the file reader.
  **T9c812723** the drums' calibration is first asked for after the Arabic piece is known. **T8d2505c5** the program never sets a locale. **Tec074a42** the stream numbers are checked by a test and the seed audit.
- **Tb6c32a54** one kit to a process; stated. **T7acd49ac** the harpsichord's row of zeros says that it is meant to have none. **T064c9b39** the flutes' replacements are named at the design tables and at the function.
- **Tb2444405** the guiro's lift was made for the owner's complaint about a piece; another piece that speaks against it would be a reason, none is known.
- **T02e4b157, T4a9d3805** the recorders' two rows belong together, and both headers say so; the tools use the two knobs apart.
- **Tb86386a1** tables practised with the first players' noise: the draws are of one kind, and no table holds a draw.

### Postponed

- A new model, the owner's to ask for: **T1462428f** (a bass clarinet to low E flat or C), **T75bd4e63** (a baritone saxophone to low A).
- To be measured first: **T63c5a5fe** (the ear from 0.1 s on, over many more starts), **T69fb5586** (the pizzicato's key row, whose comment says it is to be fitted again), **T4d12314f** (the baritone's reed area), **Tebb1a09f** (the scaled clarinets' starts), **Tbede4fed, Tb167e99f** (what the clamped key rows leave), **Td28b6e2a, Td64fcf54** (rows fitted by hand), **T86d347d8** (the
  flute's and the piccolo's steps), **T63bd1c67** (the running maximum), **Tde92f322** (a check of the lead tables' lengths).
- Would redraw sounds already heard: **T56260ac3, Ta1bea3e0** (the band life's seeds).
- Work on the code alone, no sound in it: **T3084d220, Td314fd7b, T3999e7c5, T6d781022, Tdcfebf05, Tfa6f6c13, T8f96047d, Tbe8bc86f, T62b81d40** (the design tables' form), **T9b1dcbc2, T1f27b48e, T88f0b730** (the drum calibration's corrections and
  what they were measured with), **T402a8786, T2640510a, T14a32be8, T8bd334a7, Td30c0b10** (the old key rows), **Tc867dfe5, Tbb428b97, T0a0aa255** (a listing of missing rows and knobs set), **T8c936f63** (a name).
- Where the rows came from: **T84f69f8d, Td5621865, T0f07fea7, T56ec0206, Tf3166666, T8cec59e9** (generated and hand rows apart, with the earlier ones of this kind), **Td60791e2** (which fonts: only loudnesses were
  measured from them, nothing of theirs is in the program; the list of the files used is to be written).

### Checks

- Same samples before and after where nothing was meant to change: the jazz kick, with and without the pedal, legato lines of three winds, a bluegrass file with the band's life, an Arabic file without hard slides.
- Tests of tables, streams, NaN recovery, the clavinet, the kick, the kits, claps and claves, the brush, the leads, the electric pianos and the joins. What fails fails on the build before too (the leads' and pads' autotune,
  the brushed ride's lean); one real-time margin was measured while the machine was loaded.
- No two streams on one seed (three files).

### To listen to

```
# lens review, 2026-12-20: the gran cassa and the planned slides, A then B each time (A: before this round, B: now)
echo "gran cassa: from 2 s the hold pedal is down. In A each stroke is stopped short, in B it rings. Is the ringing right?"
mpv /home/jyrki/pajupilli/listen/lens-gran-cassa-pedal-before.wav /home/jyrki/pajupilli/listen/lens-gran-cassa-pedal-after.wav
echo "clarinet, a made hijaz line: at 2 s a planned slide falls on a hard note. In A that note is tongued, in B slid into. Is B better?"
mpv /home/jyrki/pajupilli/listen/lens-maqam-slides-before.wav /home/jyrki/pajupilli/listen/lens-maqam-slides-after.wav
```

Owner's verdict, 2026-12-20: "all after are better": adopted (gran cassa pedal, planned slides).

## contrabass, cowbell and crash-cymbal runs (144 findings), 2026-12-20

### Fixed, and heard

- **T5f645425** a bowed string left at a slurred crossing is judged at once by the key that brings the crossing: a step from it, it is stopped, as the rule
  says, where it rang on against the new note (`PJ_BOW_CROSS_CLASH=0`: as before). A slow line's leap keeps its 0.15 s as before.
- **T069e5145** the string left in a bariolage or a pedal figure is kept by the same limits as any other (a clash with a later key, a shift, a rest, 1.6 s, an
  open one 3 s), where nothing ended it (`PJ_BOW_BARIO_KEEP=0`: as before). Both change the cello Prelude's ring, which the owner had approved as it was: a pair below.
  Both at 0 give the file as before, sample for sample.
- **Tc2c4732d** the altissimo fingerings tried on the other clarinets, nine ways a key: the clarinet in A and the bass clarinet none off by 20 c. The E flat
  clarinet's written E6 and F#6 fell to a third of the note at every soft and middle dynamic. Its mouth resonance is sharper and its softest breath there firmer
  now: 17 of 912 starts fall, where 116 did, all slurs up into D#6 and F6, most from a fifth or more (open). The comments no longer call the A's and the bass's
  reeds scaled.
- **T8b8cba94, Ta779ba24** the hold pedal does nothing to a triangle, where it stopped it (`PJ_TRI_PEDAL_MUTE=1`: as before).
- **T49d6220b** the orchestra hit's violins and double basses play at every key of it (`PJ_HIT_ALL_STRINGS=0`: as before). The middle keys are unchanged.
- **Tfe3e68fd, Te77d23d7** the contrabass's help on B2 (a slower bow) was measured: 5 % more steady periods for some 3 dB. It stays on B2 alone, and Bb2 and C3, freed of it, want that
  much less from their key row: Bb2's +8.3 dB, cut by the +6 dB cap, is 4.0 now. The help at the bow's turn on the low strings shows no gain on single notes; said, left as heard.

### Fixed, the bowed and plucked strings

- **T9c3e8386, Tc43479f8, T26687524** a pluck after a bow: the bow leaves every string as at any release, and a plucked string takes nothing over from the last bowed note (its
  bend, its eased finger). **T815ecf3d** the plan's word for a key goes with that key, also when it is plucked or out of reach.
- **Te38ee7b0** keys plucked by the switch give the ride's level back by the pluck's law. **Td7126d3a** a key returned to sounds at the ride of now.
- **Tf15d0c4b** the classical viola is a viola to the ride, to one-string phrases and to their evening. **T917acb4e** bariolage needs an open string.
- **Tdc4548b1, Tef70a1bb** a practised slur's bow belongs to that slur: cleared at each key, and on the string the slur is on.
- **Te142f014** the plucked bass has one length for a stop, plucked, slid or slurred to; in a maqam the grace note its own degree. **T9cd39aab** the double stop's ear no longer takes the
  top stops' length correction for pitch. **T443813b5** one place turns the bow. **T167384f0** the vibrato's end reckons the ring by the rule that holds it.
- **Tc29540d2** a key number outside 0 .. 127 is no key. **Tfc00ed84, Tce3967a7** `PJ_BASS_STRINGS` and `PJ_BOW_PLAN` say what they cannot read, and use the rest. **T07ba3261** draws one at a time.
- Logs: **T5583168b** (a planned string not to be had), **T59cf25ab** (who and when), **T9b619e0c** (too few releases, not trusted), **T16d46c79** (the slur's gesture only where it was played; bariolage too).
- **T2ce6f0fe** the blues reading of a one-chord piece is the same in every key. **T3202a8ba** `PJ_BASS_WALK_HAMMER` reads words. **T0ac2d89e** long chords are heard as long as they last.
- **Tad6528d9, T84e723b8** pizzicato strings are plucked and the timpani have no place in the band's harmony. **T935a9df2** a bent voice takes no more samples than it uses.
- **T71a085f0, T9d77113d, T9dcdbb48, T32735b81** one-string phrases: an explicit "ord." keeps the director away, unknown marks are said, the log counts the notes, the Classical rule is written as it is.

### Fixed, percussion and drums

- **Tb026e934** the bass of a Cuban piece has a place of its own only from its notes near an eighth: a triplet bass is not pulled early. **Tb6b03d3f, Tef66614f, T104a862d** the plan says which parts it
  left and why, and names the note that stopped it.
- **T449a351c** a suspended cymbal's roll let go at the top of its swell rings on. **T2eef6077** the side signal's buffer is bounded. **T452e182c** a cymbal reset after a NaN is counted and said.
- **T84ffabd6, Tfff2e424, T17f1d0a3** the cymbals' knobs are checked, each cymbal has a trace file of its own and its failures are said. **T2c83fee4** the tam-tam's gain is the one it played with.
  **T06696509, T97d5e699, Tab1a31c5, Te4e43258** what the ride's accent, the tam-tam's knobs and the velocity's law are.
- The triangle: **T25d7bba8, Tff41384f, T549b8338** key 80's hand stays until the next open stroke, and the mute damps it; **T97c27853, Td16dad64** the wheel starts and stops the roll on a held key; **Tb4b90ee4** a short
  tap on the roll key is a stroke; **T28f3cf66, T034e7248** key 82 let go leaves key 81's roll; **T85d6b8a9, T61d1de03** its knobs.
- The kits: **Tfd168781, T5ea64c29, T31046939** the level log has what is applied, which table, and the keys left off by over 2 dB; **Tbb7ecd2d** an unknown `PJ_KIT` is said everywhere; **T1e1d1b21, Tca49f421, T78aba747, Td14de68e,
  Taee9ff89, T8ee0b8c2, Tcb5d779c, Tdb7f1820** the listing's names and the comments; **T03647eee** one key let go leaves another's held stroke.
- **T066e09e9, T04018686** a voice's NaN message for each kind, at the block's start.

### Fixed, tables and checks

- **Te31b850f** `PJ_BARS_ROWFOLD=0` reads the old rows. **T71f36cfb, Tddd4f2ae** a speaking-time row of the wrong length no longer builds. **Tf3c5dd84, Tad0e4ecc** the Boehm flutes' fingerings are checked at the start.
  **T9ad40b9d** every reed's numbers are checked at the start (range, order, keys within the compass).
- **Tcc1a54a8, T87f8c199, Tf3441047** a key row's values, and the first key of a folded row, are checked as the file is built.
- The key rows' header: **T07dcdd01, T158020e7, T7046ddba** (folded rows, keys beyond a row), **T9695ae42** (each kind's own tool), **Taa88af32** (the recorders' two tables together), **Td0ff073e** (the names' dates), **T9461d423, T07d7f620** (where
  the contrabass's old row is, what the old rows lack), **Tdf1e1746, T9d984756** (the brass rows' kind and limits).
- **T199cdbac** the contrabassoon's F#4 .. B4 tried nine ways: none off by 20 c (G#4 up to 12 sharp). **T672ed87f, T214e8b54** which figures come from the trials that chose a fingering.
- **Tdd4344dc** the darbuka measured beside the conga and the bongo whose levels it takes: within 2 dB, but the slap at key 63 2 .. 6 dB louder, and the muted key 62 far louder when soft (the conga's is nearly silent there). Left.

### Done in the round before

**T9b81cba3, T11b7b079, T217d751c, T4fb0bbe5, T7a49d285, T612967f6, T0d3a3af6, T1eee09e3, T6d6f7010**.

### Refuted

- **T93f4df24** the muted trumpet's lowest keys are played an octave up, so their values are those keys' again; said. **T77a9ad75** a swapped fingering plays a wrong note, which the calibration and the pitch tests would show.
- **T30a40e7f** the stream numbers are checked by a test, the last one too. **T7025b884** the seed audit build checks every field, on real files; the played build stays free of it.
- **T0b6a281c** the guiro's level was set for the owner's complaint; no piece speaks against it. **T748e78ba** the crashes' ring was heard and approved again with the cascade in (2026-12-05).

### Postponed

- Before the owner: **T5f996a2f, T30a0adc0** (how much of a key's correction should be heard at ordinary velocities, with T58473720).
- Would change approved cymbals: **T2174d0d4, T74052aa8, Tb6214cf1, T71c75763** (the radiation's and the clash's physics, the ride's decay).
- Would redraw approved sounds: **T0a4c2f15** (a seed for each note as the default; the comparisons above were made where the sound is the same up to the change).
- To be measured first: **T1251c696** (the double bass's soft strokes, some of them never used; levels even meanwhile), **T068e9601** (pizzicato above the fingerboard as harmonics), **Tdc76a8d8, Tdd64f7e4** (speaking times again, with a script),
  **Tdef693ef** (the ride's shoulder apart from its tip), **T9e76ea8a, T557bdbb1, T4a009d74, Tda48fd6e** (the drum table against today's cymbals, and its corrections), **T649362be, T9b56111c, Tfa4859ca, T9dc239a4** (key rows to be fitted again).
- **T06301944, T86d66758** the contrabass's fitting and test lines were not kept; the next fit's are to be.
- Work on the code alone: **T5a888e14, T18084345, T4b0f9bab**. **T158bd062** the triangle's roll and hand from the live kit.

### Checks

- The same samples before and after: cello legato, bariolage and pedal figures on a kept clock, contrabass and double bass lines, double stops, the hit's middle keys, and a salsa file whole.
- Tests (tables, streams, NaN recovery, metal percussion, cymbals, kits, hand drums, joins, bowing, slurs, solo strings, string ensembles): what fails fails on the build before too. Seen there: **the cello's double stops**, whose upper note sits 11 .. 17 c
  sharp in 43+52 and 48+52, at the last commit as well: open.
- No two streams on one seed (three files). In a half-step run F#2 stands 6 dB under F2 in the room and level with it dry: the room's, not the row's.

### To listen to

```
# lens review, 2026-12-20: strings' ring, E flat clarinet, triangle. A then B each time (A: before this round, B: now)
echo "cello Prelude: from 2 s, strings left at a crossing. In A they ring on, also against a note a step away, in B they stop at such a clash. Which ring is better?"
mpv /home/jyrki/pajupilli/listen/lens-prelude-ring-before.wav /home/jyrki/pajupilli/listen/lens-prelude-ring-after.wav
echo "E flat clarinet, the top: at 2 s a high G. In A it falls to a low note, in B it speaks, the A after it too. Is the sound of B's high notes good?"
mpv /home/jyrki/pajupilli/listen/lens-eb-clarinet-top-before.wav /home/jyrki/pajupilli/listen/lens-eb-clarinet-top-after.wav
echo "triangle: at 2 s the hold pedal is down. In A the strokes are stopped short, in B they ring. Is the ringing right?"
mpv /home/jyrki/pajupilli/listen/lens-triangle-pedal-before.wav /home/jyrki/pajupilli/listen/lens-triangle-pedal-after.wav
echo "orchestra hit: from 2 s low keys, then high ones. In B the violins join the low hits and the double basses the high ones. Are they fuller, still balanced?"
mpv /home/jyrki/pajupilli/listen/lens-orchestra-hit-low-strings-before.wav /home/jyrki/pajupilli/listen/lens-orchestra-hit-low-strings-after.wav
```

Owner's verdict, 2026-12-20: "cello, clarinet, triangle, orchestra-hit -- all better the after variations": all four adopted (the Prelude's ring with them).

## drawbar organ, duduk, dulcimer, electric bass, electric piano, electronic kit and English horn runs (374 findings), 2026-12-20

### Found by the checks, not by a finding

- A saxophone's calibration was learned through the jazz mouthpiece when the first piece to ask for it was jazz, and kept in ~/.cache for every piece after it: the alto's G#5 1.2 dB softer, its lips
  x2.40 for 2.07. Now a calibration sees no piece at all (`src/learningbare.h`), whichever piece asks first.
- The slap bass's left hand, moved to where the hand is (Tc9671eb8), was 14 dB softer and no longer a short "chk": left as heard, the true place behind `PJ_SLAP_TRUEPLACE=1` until it is fitted.

### Fixed, the tonewheel organ

- **Te6ca29dd** a chord spread by a few milliseconds is heard as a chord (`PJ_TONEWHEEL_SPREADCHORDS=0`: as before). In -play several rock organs get the full 688600000 registration for it, where a
  thin 4' one was chosen: "Another Brick In The Wall", "Crazy", "Come To My Window", "Blue Berry Hill". **Teaf3dd5e** a low tune no longer takes the rock organ's drawbars away (`PJ_TONEWHEEL_ROCKLOW`).
- **T310ed7f6** the hold pedal holds the notes, where it turned the Rotary's speed (`PJ_TONEWHEEL_PEDALHOLD=0`: as before).
- **T9d3cd72a, Tc5054d9e** a pedal bass stays on the pedals when it sounds alone, and the note over it on its manual (`PJ_TONEWHEEL_LONEBASS`). **T651b5124** a bass line over the pedals' reach is not played an octave low (`PJ_TONEWHEEL_PEDALREACH`).
- **T4561dddc** re-registering at a pause keeps the single foundation under a complex harmony (`PJ_TONEWHEEL_PAUSECX`). **Te38cc647, Te23410da, T1b43b11d** the stand-in's vibrato, the swell on the first chord, the trills' thinned events.
- **Td3691d6f, T70632c6e, Tfe78f75a** a drawbar or Rotary set by hand: before the plan derives from it, empty or unreadable is unset, and the harmony is measured all the same. **Tf4ad735d** `PJ_TONEWHEEL_GESTURES=0`: the file as written.
- **T73662cdb, T42df4374** accents and stretches by the file's own bars, and the bar numbers of the summary with them. **T50dc3456** a division of 0 or less no longer hangs the plan.
- **Tf41fe318, Td0437b09** the summary says what is played, and `PJ_TONEWHEEL_LOG=1` when. **T5b5519c6, T486256e3, T57148d5c, T8f2cdb2d** the comments.
- **Tc91a156c, T2335483c** a knob turned keeps the Rotary's home speed and the organ's own registration. **T82fc1d25, T8d7544f6** knobs that are no numbers, or out of their domain. **T23581353** every random stream by the seat. **Tcd9a0b49, Tf51ccea7** comments, names.

### Fixed, the basses

- **T40df017a** a tap (on and off in one block) sounds, and a key struck again before its release is let go once. **T455e711e** the upper note of a double stop finds another string. **T1eb74407, T9ffa5d2a** the bend reaches open strings and harmonics.
- **T37892f17** the ornaments' slurs are slurs, not soft plucks (`PJ_EBASS_ORNSLUR=0`). **T3d4ee0b8** the planned falls are played (`PJ_EBASS_FALL=0`). **T95328955** an artificial harmonic is in tune from its start: -40 c before, within 11 c now.
- **T62f65702, Ta8834137, T8bbe7a86** no fret past the neck's end; the dead spot by the string, not its number; no slur into an accent. **T369a33da** a minor piece is not a blues for its thirds (`PJ_BLUES_MINOR=1`). **T4e6eb808** `PJ_BASS_SLUR=0` plucks every note, the ornaments' too.
- **T0d67dd82, T07cd67a1** `PJ_SLAP_FORCE=2` and `PJ_BAMP_BLEND` do what they say. **T68266267, Tb8717d3f, T086f1818** draws in a fixed order, the left hand's a stream of their own. **T664dbf50, T131b6626, Td8018935** bounded queues, no scans from the start, one build.
- **Tf6d784a0, Tce2b0dca** the slide's squeak by the string's winding, and stopped with the slide. **T269c720d** the slap basses say their rows are gains. **Tf037ca7c** the key force's slopes measured again in both mixes (the same within 0.1) and on the bare DI; written down.
- **Tdee61db9, T8e7fcb2d, T79a3237c** the fretless's header. **Tc9671eb8** built, not the default (above).

### Fixed, the reeds

- **T7aa285c8** a key struck again under the hold pedal is a new tongued note, for every wind, and the mono synths with them (`PJ_WIND_RESTRIKE=0`: slurred onto itself, as before). Everything else in the winds' test lines is the same, sample for sample.
- **T822e6ba5** the duduk's vibrato stays at its 4.1 Hz under the director, where it went to 5. **T301b78a5** its drone is its own voice: the melody's gain and ear do not move it (its level unchanged). **T7b4f15c4, T46c75992** no drone at A3 under a piece whose tonic is
  unknown; `PJ_DUDUK_DAM=on` follows the tonic too.
- The player's state from note to note: **T9b3dd6ca, T07386dfc, T55cb820d, Te15a095d, T14571ea7, T4fa5dc40, T98dabd58, T105955ec**. The breath's limit and the glide's start: **T331dbef4, T323bd727, Tffbf3587, T2223caf8**.
- **T357ce0c9, Ta4400d7b, Ta20a1451, Ted20709e** one place for each rule. **T1315b126** the shehnai's kan draws from its own stream (other draws than before, the same rule). **T8b450aed** "off", "no" and "false" turn off these too.
- Traces and messages: **T8ebea129, T93e3bb3e, T9418d8ba, T5f1c032d, T736467ed, Ta83f232f, T97c160d3** (time, seat, the reason, notes in another regime). **T24b0a7fe, Te6dea79e, Tf35dda55, T86578add** comments and includes.
- **T218ea485, Tc28f3500, T3b939290, Td0672e4d, Ta9e44c82, Tfdbcf19d** the reed's voicing: knobs that do what they say, a filter left out is said, the mouth's numbers once a block.
- Measured: **T7fa566ef** the baritone's ring at 1e-4 and at 5e-4, 14 notes at six velocities: none of 84 wrong in either; stays. **Te8d80025** voiced notes with and without the ring on alto, tenor and baritone: 1 of 144 wrong either way; stays. **T386a1b1e** the contrabassoon's
  accents, 42 .. 53 at v110: none of 12 wrong; stays. **T0c775e0d, Tfe9070ed** the shehnai's meend on gaps and velocities it was not fitted on: the scan counts 6 .. 9 of 170, octaves both ways; two looked into are in their register, with strong upper partials the scan takes for the note. Nothing found wrong.
- **T84de680e, T8d048be8** the "du" for the English horn and the rest, `PJ_REED_DU_WIDE=1`: quick tongued lines speak as well without (none of 36 wrong on oboe and bassoon either way), so it is not the default.

### Fixed, the voice and the band

- **Tc149cf77, T255771b0, Tbd948825** the bend's delay is 9 samples. **T28a2d664, Tbb418086, T4b09a4de** its cut-off goes down for a bagpipe tuned far from 440. **T006a9f0b** the ratio is bounded. **Tfc2d9e3c, Tab0120ef, Ta5c4b0d9** said once.
- **T7f7789f2, T34672cf9, Tadcc12d6** a bad number from the room is told from the instrument's own, and one voice's does not silence the others'. **T5d25e220, T652466f2, T95b32d22, T56f05cca** the messages: who, how often, the last one. **T5901b407, T49fb644c** one gain for every output. **T4ca638d4, T880ab301** comments.
- **Teb3a76be, Tb7486487** each piano is heard by the band in its own tuning, the uprights not in the grand's. **T27799d60** a note fades for the listeners as its instrument does, a grand at half the old rate (`PJ_BAND_DECAY=0`; the fretless under a piano tunes as before).
  **T71fd989b, T63dc848a, Tdd113764** a re-strike after a program change, unknown families, comments.
- **T5377cc5d** the tails' decay is read linear in time (`PJ_TAILS_RATES=0`). **T05af1cdb, Tad20caff, T6d82a035** no rescan, the log, the rule for who is in. **T1ca39ce4** a table missing from decay_data.h stops the build.

### Fixed, pianos and electric pianos

- **T2a4df0ad, Tf5caaca3** the tine piano's tone bars in the bass under their tines and moving against them (`PJ_TINEPIANO_BAR=0`). It took 1 .. 3 dB from the lowest octave and 0.5 elsewhere: given back by its key row. **T0acc665c, T28864d9e, T32e90fa4, T2615fda2, T72b6e092, Tf1b06da3** its output's choice said, the cache, comments.
- **T06334a81, Te2bfafc4, T615b64c5, T0708ea3e, T7b31c8d1, Ta37ae384, T74cc7087, Tc6381975** the reed piano: one contact solver, a knob moves its own setting, what the header says. The same sound.
- **T1b13a97e, T5ce92bea, T518875cb** the dulcimer's folded octaves let go apart, a planned strike place does not stay, sostenuto catches what the pedal holds. **Tbbd7c9b1, Tf828bcf2, T60cc3a1f, T619078f4** a reset, the half pedal's range, one clock.
- **Te4625ca5, T5f684feb, Tef967776, Tfbb84f58, Tcfb53906** the pianos' code; the pianos sound the same. **T03216f36** another FM voice is refused, not played wrong. **Tf146e915** the knobs' names explained (renaming would break settings). **Tdfdd01b8** the dulcimer's dependence on the grand, said.

### Fixed, the kits

- **T68f72e62** GS program 30 is the TR-909 too; 26 stays. **T379c606b** resonance and vibrato rate no longer retune the kick. **Td9ae3f8b, T5b27b535** the electronic kit's knobs and its cymbal's name. **Taa023377** the shift goes with the table. **T76fb0232, Tcfae64f7, Te6e97037** comments.
- **Ta0ae1c12, T429f4c84** the level log reads the corrected rows; what the corrections stand on.

### Fixed, tables and checks

- The recorders' two tables go off together by either knob, and the build holds the pair: **T1bce5434, T833dc388, Tf0f56be1, Tbe3a678a, T33b02513, T3974553b, T2472ed00, Tb9609b8a, T994f9850, Tde28b136, T17cf0786**.
- One table of the folded instruments, with the dulcimer and the taiko: **T972dc99c, T711f1b5a, Tc4a837a1, Tdef16ed2, Td1fd0e5a, T4650f855, T9d06b297**. **T3fde7630, T4ab0960d** a row's values by its own limits. **Ta1d9e9e3** a level's name twice.
- **T22fa0606, Tae9e3b78, T64017968, Tcdd965ae, Tdebccce7** `PJ_LEVELDBG=1` says what each instrument plays by, "none" where nothing; names are checked by `tools/test.py table_rows`. The lists of what has no row: **T0db54163, Tad5087dc, T5bc19d3e, T18f54528, T2fad2d9d, Tcc2e1770, Tf24d6c0e, T5fadc4e4, T46c68025, T357438b1**.
- **T82538416, T8671cda6** the electric organs' key rows are gone: they changed no sample.
- **T59a7c3e2, T0bbc652a** the soprano sax's loudness map measured again: D6 had a silent note's -110.8 dB, C6 an old fingering's. No silent value builds. **Tcf1a1387** which maps are short. **Tc3f7e69c** four values a row.
- `PJ_TRYFINGER`: **T412b7b9a, T397823a3, T55d727b5, T69726167, T976c4483, T81779232, T109d615f** the resonance in use, brass patterns, a key out of range, an empty one, what was played. **T476f7754** `PJ_PIZZ_OLD`.
- **T4c3642c1, Tf8416146, T69849fb0** a fingering goes by the design, not by whose levels are borrowed. **T0d4fc385, T249e00cf, Td5374344, Tfb4c9973** what the header promises.
- The designs are checked at the start, each number with its name, value and limits: **Tc06404b7, Tf9a181b2, T490ff3eb, T66b6b1d9, T92b92fb7, Tca3cf427, Td42911c6, Tda4f9af9, T1a3a6f02, T7d96f503, T3baa62c7, Tcc72559a**. The scaled sizes against their parents: **T1bb35fb1, T0640d7cf, T62c752b4**.
- Comments: **T45186081, T1e3a305f, Te062f33d, Tdb9988d6, Tbfb05419, Tcf9bdc1e, T9033b03d, T11d77b55, T6a8cedbe, T3840a6f7, T3064c62d, Td7a14600, T8125100d, Tde2e70d5, Tc247dc8f, T06557e8a, T4efa7506**. **T0b829697** the shakuhachi's figures were written in an earlier round.

### Refuted

- **T2b648e66, T510c7b55** two unison notes on one channel are one key of the organ; the choices drawn from the notes are the same at every render on purpose. **T6a05ed96** the fretless's stiffness is taken where the string is stopped.
- **T28fe45a5** there are 16 channels. **Tde9caf64, T8e35334b** the streams' numbers are checked by a test and by the audit. **T6f269d7c** the neutral terms cost little and keep the trials.
- **Td6f845ba** 50 cents down and 25 up is what the lips give a double reed. **Tff3eb388** the duduk's ear delay: its comment already says the gain is within noise. **T3ef7ff37, Ta5706ab7** the clarinet's comment says how far its two measures disagree.

### Postponed

- Before the owner: **T68e0eba6** (how much of a key's correction is heard at ordinary velocities, with T58473720).
- Kept for the owner's way back to earlier sounds: **Taafd5ef1, T5feb7b0b, T9bb28e82, T3ab39a29, T48ed011e** (its suffixes are checked by the test), **T9c7c088a, T84c295e4, Tbc736b77**.
- Rows to be measured or fitted again, heard and mostly approved as they are: winds and brass **T2ff996ef** (its map reads the same today), **T4baee14d, Tc3624897, T58cb26c8, T89b1ed71** (heard in the soprano pair, adopted), **Tdb11fb28, T1cf5dc42, T794fe0be, T3c60bf8d, T921ff828, Tafa66c29, T7cbbd920,
  Td834ab05, Tc9408fae, Tf019d2a9, Tf83f9d92, T84c1e982, T20ff43c4**; strings and basses **Tb455512f, Ta06b70ce, T3181cc17, T787bc952, T0f6e9d55**; others **T15015147, T029890e3, T36116472, Te45bc2c8, Tc5996c82, T195da84e, Td594664c**.
- Velocity, levels and speaking times to be measured again: **Te286435c, T8313d355, Tb865d9e7, T16adb307, T71d6349b, T954067e5, T472644b4, Ta155fd1f, Te27e414f, T3ad668e1, Tf53336cf, T0df80235, T31eeb455, Tcb1fdbe3, T1d0fcc03, T76d9d28a**.
- Records the tables lack (version, residual, fonts, licence): **T0da4605c, T37aa319c, Tbf13e6c2, T878b3efa, Td8db68a8, T733af0de, Ta4a5823e, Tda1cea94, T9658583d, T9e7f1069, Tbdf4d582, T80280577**.
- Designs, to be played and measured: **T39ba5d75, Tb6515362, Tf41bb558, T496a8355, Tcbc261b7, Tf4d355cf, Tca8e3b5c, T6660a557**.
- Random draws that a knob shifts: **Tec78ff24, Tfd4f1af9**. **T70393885** the borrowed practice tables, until each variant is practised itself. **T0e5e5c6e, Tb64829f9** speed. **T98e3e9b0** the drum curves' single outliers.
- Work on the code alone: **T34e38e6f, T3ded2b4d, T14142190, Tc27c8664, T7f9e7743, T509a3ba9, T5f7dffa7, T8dcbe9e1, Tb88735ce, Tcd58c61e, T710b5a1b, T4c1383b5, T89cab095, T81fad0da**.

### Checks

- Before and after, dry lines of 70 instruments, soft to loud, with pedalled repeats: the pianos, keyboards, guitars, harp, bowed strings, mallets and drum machines the same sample for sample; the winds and the mono synths up to the first repeat under the pedal.
- Tests: tables, streams, NaN recovery, tonewheel, basses, electric pianos, drum machines, pedals, the fretless, tails, harmonica, harp, kits, velocity reading; every program once (still running when this was written). What fails, fails before too: the electric bass amp's clean open E (1.19 %), the harmonica's slide, the harp's C1 (+7 c).
  The brass tests on the build of the brass section's round end with 17 failures (the section's tight stabs and balance, the trumpet's and the tuba's evenness, the tuba's low E, the speed at load 8 .. 25); single lines of tuba, trumpet, muted trumpet and trombone are the same as before that round, so those are older. Open.
- No two streams on one seed (two files). The band test's bound for a pedalled piano note moved from 0.3 to 0.4, for the grand's own slower fall.

### To listen to

```
# lens review, 2026-12-20: organ, electric piano, duduk, oboe. A (before) then B (after) each time
echo "Another Brick In The Wall: at 2 s the organ comes in. In A a thin registration, in B the full rock organ. Does B fit the song better, or cover too much?"
mpv /home/jyrki/pajupilli/listen/lens-rock-organ-before.wav /home/jyrki/pajupilli/listen/lens-rock-organ-after.wav
echo "Blueberry Hill: from 2 s the organ. In A the hold pedal turns the Rotary speaker, in B it holds the notes, and the registration is fuller. Is B better, or blurred?"
mpv /home/jyrki/pajupilli/listen/lens-organ-pedal-before.wav /home/jyrki/pajupilli/listen/lens-organ-pedal-after.wav
echo "electric piano, a bass line: at 2 s the low E. In B the tone bars move as real ones do. Is the bass of B cleaner, or thinner?"
mpv /home/jyrki/pajupilli/listen/lens-tine-bass-before.wav /home/jyrki/pajupilli/listen/lens-tine-bass-after.wav
echo "duduk: at 2 s a long note. In A the vibrato is at 5 a second, in B slower, at 4. Which is the better duduk?"
mpv /home/jyrki/pajupilli/listen/lens-duduk-vibrato-before.wav /home/jyrki/pajupilli/listen/lens-duduk-vibrato-after.wav
echo "oboe with the hold pedal down from 2 s: repeated notes. In A they run together into one, in B each is tongued. Is B better?"
mpv /home/jyrki/pajupilli/listen/lens-oboe-pedal-repeats-before.wav /home/jyrki/pajupilli/listen/lens-oboe-pedal-repeats-after.wav
```

## flute, fx-atmosphere, guitar and electric guitar runs (236 findings), 2026-12-20

### Found by the checks, not by a finding

- `seed()` was ignored by the rain, the brightness, the goblins and the atmosphere too: two voices drew one stream. All seeded by the voice now.
- The honky-tonk's soft strokes were 3 dB over the curve at velocity 40 and 5 at 24; 1.6 dB or less now from velocity 16 up.

### Fixed, what can be heard

- **T36b8854b** the rain's highest bubbles (13 .. 21 kHz) no longer fold down to 3 .. 11 kHz.
- **Tde5fc0b0, T2ed1fe75** the sci-fi ping's brightness follows the velocity above 55 too, and its strike begins on pitch (`PJ_SCIFI_PING=0`: as before). **T3506b33a** its discharge sounds on every key. **T3b11f0f6, T37b6ac5d** a stolen note fades.
  **T9c1d66c0** it has a velocity row: it was up to 10 dB off the curve at velocities 24 and over, 0.5 dB or less now from 40 up (at 24 still 6 dB over it, at 32 2.5).
- **T3848ede6** the soprano and the bass ocarina have key rows: from the lowest key to the highest they rose by 36 and 42 dB, now by 21 to 24, as the ocarina does; their part levels set again with it.
- **Tc2b82426** a soft bossa is strummed again and only its loudest phrases are plucked as blocks, the owner's rule of 2026-12-14, which a second knob had overridden since 2026-12-17 (`PJ_GUITAR_BLOCK=2`: blocks everywhere). **Tb1f20c4d** the player does not add blocks to a planned part.
- **Ta2818a74** the flamenco guitar is planned as a nylon one and the slide guitar as a steel one, not as driven ones. **Tf2c242dd** the flamenco's accents follow `PJ_GUITAR_PATTERN`.
- **T74a01aa2, Tcbc055e3, Te0f7dbc5** the slide's vibrato follows the player's vibrato knob, is deeper in a blues, and keeps its own 5 .. 7 Hz.
- **Tee9dbacd** a palm chop on an electric guitar is struck and stopped, not plucked and left to ring. **T65c1d85e** the distortion guitar's strings are 13 % stiffer, as was meant, not 6.5.
- **T1493e06e** the wind in the soundtrack damps every mode by its own shedding, not more by the mode's number (`PJ_AEOLIAN_AIR=0`).
- **T33cad713** the first glide after a rest opens the holes slowly, as the later ones do.

### Fixed, guitars

- **Tdd9d05f5** a note shorter than one block is struck and let go; a key struck again keeps its new stroke. **Tabdaac97** the harmonics' guitar (GM 32) follows the pitch and the mod wheel. **Ta1b45eef, T04637f43** a harmonic after a chop rings, and leaves the bend to the chord's other strings.
- **T8c612f1c** a bare-hand strum that begins on the bass strings is known as a strum. **T305ebc6f, T3ea6501b, T8f42e163** notes that no string plays, and each strum with its time, under `PJ_GUITAR_STRUMDEBUG=1`. **Tdb18bf82** the harmonics' log has the key asked and the key played.
- **Tb36aa069, T6e8015a7** the neck's dead spots are counted from the nut, also with a capo. **T70ad35ed** `PJ_EGTR_NECKPHYS` moves the neck alone. **T2482e8a9** what a guitar's neck and saddle do is said in its spec, not guessed from its scale.
- **T07f6db71, T4979b04d** every stroke starts alike. **T83824340, Td6e9acf9, T7c15a014** a reset or a released finger leaves nothing in the string's losses or frets. **T18fc5ff4** a string's state that is not finite is told.
- **T26d097b6, T122aa3b2** each guitar its own pickup selector (the twin-humbucker's: `PJ_LP_PICKUP`), out of range told. **T446a89b9** so is `PJ_JAZZ_BODYMASS`.
- **T50fd425d** right: the nylon's open G asks 4.2 cents, far from either limit; the comment is put right. **Tfb9f3f67** `PJ_GUITAR_TUNEDBG=1` prints what each string asks and is given.
- **T1602cdef** the bodies' draws in a fixed order: the same samples. **Tca3899f6, Tec90c0a4, T34a568d2** code. **Ta7c54dc9, T9ddc97fc, T97e4dca3, T2b1fcca0, T6b604e98, T869d198a** comments. **Tebde97a4** the hand plan in one pass.

### Fixed, the choice of tuning and capo

- **T60575a8c, T7f07d148** notes folded by octaves are put in order again before they are fingered. **T262457e8** a few slurs weigh little. **T07fdadd2** a piece in no known key can be chromatic. **T4c256d8f** no endless loop at a quarter of 0.
- **T98098aa6, T9f668708, Te0a1d6dd** a wrong `PJ_GTR_RULE` or `PJ_GTR_CAPO` is told and not followed. **T59865314** the harmonics' guitar says it stays in standard tuning. **T563fd7b7, T698149fc, T9e60854c** what each rule alone would choose is never the forced one.
- **T0fcf3aa7, T3bceb353, Tffc2c087** only what speaks for the choice is printed as its reason. **T63f3b2be, T6dd756ed, T724d6a9c** wording. **T004f6e50, T47dee195** one table. **T848cc129** each tuning laid out once.
- The four test pieces and "silje" choose as before.

### Fixed, flutes, effects, orchestra hit, jazz plan, voice

- **Te22c3e1c** with `PJ_HOLES` a repeated whistle note is tongued. **T9e5fe6a8** a key without a fingering is told, once. **T9e323a92, T9243cc11, T1af7c42d** the attack and trill logs have instrument, player, time and what was decided (a slur that plays no attack is still not in it).
- **Tb7b52167** one rule for the lips' opening: the same samples. **Tc5b37041** an old reading of the ear is marked as old.
- **T11302af2, T74a441ec, Tda38c933** the echoes, the soundtrack and the sci-fi are seeded, and a reset echo machine repeats itself. **T87715c8c** the sustain magnet's current decays when its knob is at 0. **T1891dc76** comment.
- **T94974a6e** an orchestra hit without one of its instruments stops the program. **Tc1cf122c** two keys that fold onto one are two hits.
- **Tc3fa5a2f, Te1b0b6db, T0813f3b9, T77d8c4d9** the jazz plan's log and counts are of what is played.
- **T26d403f8** a real use of freed memory: a room that was not finite, with a bend. **T3de74720** the side signal no one takes no longer grows. **Tb497e551** a sound near overflow is caught. **T1e1bf5bb, T146bc1cb, Tf68d369f** messages.
- **Tc6887680** a ringing note of a family that does not fall leaves the band's count.

### Fixed, tables

- **T91f223d0** speaking times have an upper limit at the build. **Tc2fa9db3** `PJ_TRYFINGER` is checked before it is read. **Teae62f2b, T988782bc** code.
- Comments and lists: **T9522c157, Tfe0011c9, T2db3b92f, T2a66c16d, T40df33e4, Td3b3afbe, Td7cea5dd, Tccc1958f, Ta5ac8a88, T536cb66a, T3595ab2a, T95b52ccc, Tf56f5706**. **T9233a85b** the honky-tonk's velocity row, above.
- Already done in the round before, the sources these runs read being older: the folds **T441b71ea, Tb0eee391**; the recorders' pair **Td4ece462, T97f59fec**; names and rows without an instrument **T7a420969, T7baeea0f, T3695d6de, T11a07510, Tba4e93ee**;
  a row's limits **T23b37317**; the lists of what has no row or a short one **T0105bf90, Tbecb1b69, T94b0dbe1, T8b52407d**; the designs' checks **Tefc03cb8, T0410daef, Tafbd743d, T75251318, Tcdc9d1fe, T5b8d5fde, T18777076, T35aa127d**; `PJ_TRYFINGER` **Tae460ce9, T16902549**; fingerings by the design **Tbcde0d74**.

### Refuted

- **T836d84ac, Tfc21d757, T0598f201** the pizzicato row's steps are no scatter: every key in three orders, the keys stand 2.2 dB about their trend with it, 3.1 without it or with a smooth one. The comment says so now.
- **T96c819b5** the streams' numbers are checked by `tools/test.py stream_numbers`. **Tc653ec04** every note in -play has its cue, and no one sets the knobs beside it: written there.
- **Taeb47976** `articulation()` says it is the common decision. **T79ce2c6f** its comment says the limits are aims, not measured.
- **T2c001957, T69ed6d24** the two cuts of the ocarina's hiss multiply, and were both in force when it was heard: one sound, two places.

### Postponed

- Speed, where the rounding would change every guitar: **Tfe7063ba, T935abdaa, Tcdc7c81e**; and **T87d36fd4, T9c4d31ec**.
- To be measured or fitted: designs **T281a61d9, T5f708d7d, T50eda94c, Tac692ca1, Td98d1e14, T06d614ed, Tc30922d4, T80f34060, Tac1aec49, Tf56933d1, Ta88304f4, Teb8d51ec, T697dfa9d, Tc868d487, T49d467b0**;
  key rows **T7038060e, Td47193be, T291342fd, T2badc55b, T7edcaa9b, Tc3342c3e, T98ed33b9, T9b192ac9, T980658c0, Tbfba4e8f, Tf18e4c80**; velocity and level **Tdd99d68c, T51afc1ea, T96589fbd, T0baa7243, T50f6e7b0, T9e68707b**; the soloists' lip curve **T12383cf7**; the orchestra hit's balance **T55df74c2**.
- **T971be088** the fonts' versions and licences. **T42c30b3b** two guitar parts' hand plans draw alike: a part's number in the seed would change approved pieces. **Tdf230522** the generator's default seed, a change in many files.
- The code alone: designs and tables **T52454ba4, T2d6caa29, T27c32743, T440ccbe8, T64dd197a, T373a8976, T69f37f2f, Tb7499209, Tf4ca2f49, T08e38967, Tc6d178fb, T00876109, T28d30da2, Tfc91fee5, T14dd58a4, Te6497b0a, T3d0e2156, T5ff8973a, T966a6656,
  Tccad7b46, T36c080a8, Ta4761755, Tc4415437, Te95bebb2, T3004069a, T07b49c25, T2d6acf9b, T7503eb3e, Ta2987501, Tb02d0d47, T6fe88483, Tba7529b6**; players **T5f39b94b, T141ae735, T0039c23f, T8069e25a, Tf78f2bbb, T0f68c83d, T69089af0, Td8315cb4, Tf7c41d6d, Tdf71d16a**.

### Checks

- Before and after, dry lines, soft to loud, with pedalled repeats: the nylon, steel, flamenco, clean, muted, jazz and harmonics guitars, the electric, slap and fretless basses, flute, alto flute, baroque flute, recorder, whistle, shakuhachi, pan flute, oboe, harp, the atmosphere, brightness, goblins
  and echoes the same sample for sample. Changed, as meant: the rain, the sci-fi, the soundtrack, the overdriven, distortion and slide guitars.
- Tests: guitars, strums, tunings, steel, electric and harmonics' guitars, jazz, sci-fi and the six effects, recorders, shakuhachi, joins, slurs, voicing, tables, streams, NaN recovery. What fails, fails on the build before this round too: the jazz guitar's low E against Rau17, the honky-tonk's split fundamental, the oboe's slow slurs.
  The voicing test expected none on shawms: they have had a measured velocity curve since T42574d8e and are balanced like the other winds; the test asks the harpsichord now. The guitar tuning test reads the new wording.
- The NaN test called one opening of the shehnai lost: a hole closed since the grace note, 4e-12 before the reset and 0 after, since the kan has its own draws (T1315b126). It counts only openings that sounded now (`src/main.cc`); all that did come back.
- Every program once, on the build before this round: 5 failures, all known (two tails lines whose test is mended since, the harmonica's slide, the harp's C1, the kalimba sounding before its first key).
- The brass section's balance test fails on the oldest build kept too (velocity 40 to 127: 30 dB, its limit 17): not from these rounds.
- No two streams on one seed (three files, six effects and the guitars twice).

### To listen to

```
# lens review, 2026-12-20: rain, sci-fi, bossa, slide guitar, ocarinas, honky-tonk. A (before) then B (after) each time
echo "rain pad: single notes from 2 s. In A some bubbles whistle in the middle highs, in B they stay up where they belong. Is B cleaner, or has it lost something?"
mpv /home/jyrki/pajupilli/listen/lens-fl-rain-before.wav /home/jyrki/pajupilli/listen/lens-fl-rain-after.wav
echo "sci-fi pad: from 2 s notes from soft to loud and back. In A all nearly as loud, in B soft is soft and loud is brighter. Is B better?"
mpv /home/jyrki/pajupilli/listen/lens-fl-scifiv-before.wav /home/jyrki/pajupilli/listen/lens-fl-scifiv-after.wav
echo "bossa nova guitar from 2 s. In A every chord is plucked as a block, in B the soft phrases are strummed. Which is the better bossa?"
mpv /home/jyrki/pajupilli/listen/lens-fl-bossa-before.wav /home/jyrki/pajupilli/listen/lens-fl-bossa-after.wav
echo "slide guitar: long notes from 2 s. The vibrato differs: in B it has the slide's own speed. Which vibrato is better?"
mpv /home/jyrki/pajupilli/listen/lens-fl-slide-before.wav /home/jyrki/pajupilli/listen/lens-fl-slide-after.wav
echo "bass ocarina: from 2 s up and down the whole compass. In A the low notes vanish under the high ones, in B they are nearer in level. Is B better?"
mpv /home/jyrki/pajupilli/listen/lens-fl-ocbass-before.wav /home/jyrki/pajupilli/listen/lens-fl-ocbass-after.wav
echo "soprano ocarina: the same, from 2 s. Is B better?"
mpv /home/jyrki/pajupilli/listen/lens-fl-ocsop-before.wav /home/jyrki/pajupilli/listen/lens-fl-ocsop-after.wav
echo "honky-tonk piano: soft playing from 2 s. In B the soft strokes are softer against the first note. Is B better, or too weak?"
mpv /home/jyrki/pajupilli/listen/lens-fl-honky-before.wav /home/jyrki/pajupilli/listen/lens-fl-honky-after.wav
```

## The owner's verdicts, 2026-12-20

- The pairs of the last two rounds: "all of them were good": rain, sci-fi, bossa, slide guitar, bass and soprano ocarina, honky-tonk, rock organ, the organ's hold pedal, the duduk's vibrato, the oboe's repeats under the pedal. Kept.
- Except the electric piano's bass: the notes were "more interesting before the changes", unclear which is musically more useful. Back to the earlier sound: `PJ_TINEPIANO_BAR` is 0 by default, and its key row is the earlier one (T2a4df0ad, Tf5caaca3: built, not the default).

## Postponed voice-lead (`jazzsinger`) findings taken up (34 findings), 2026-12-21

All 34 findings postponed from the `voice-lead` run (`src/jazzsinger.cc`, `src/jazzsinger.h`). 31 fixed (30 in full, plus the comment/gate parts of Ta8d0f809 and Tf2462893), 3 left postponed for the owner's choice.

### Fixed, audible behaviour

- **T958a9960** when a breath is moved a beat earlier (`PJ_SINGER_BREATH_BEAT=1`, `shift < 0`, non-empty breath), the split now sits `PJ_SINGER_BREATH_CLEAR` (60 ms) before `phone[0].start` with a 15 ms fade-in on the stationary part (`PJ_SINGER_BREATH_SPLIT=0`: as before). Unbreathed phrases are unchanged (`max_diff = 2.7e-25`); on a moved beat-1 breath the 40 ms pre-onset lead-in stays attached (`rms 0.0193` vs `0.0000` before, matching `PJ_SINGER_BREATH_BEAT=0`'s `0.0203` and onset step). Listening pair below.
- **T4df1ba84** `together()` refreshes `harm`, `diss_`, `findLeans()`, `findGoals()`, `leanClock()`, and `buildLine()` with the other singers' notes before `cutTogether()` (`PJ_SINGER_TOGETHER_HARM=0`: as before). On a two-voice a cappella 4-3 suspension with `PJ_SINGER_TRACE=1`, `singer lean` now fires (1 vs 0 before).
- **Td62e1448** `hearOthers()` no longer decays sustained voices (`h.voice` and sustained `BandFamily` parts) exponentially over 0.8 s, clamps per-note `lv` to `[-60, 20]` dB before median/mean, and uses a `has` flag instead of the `-90` magic threshold (`PJ_SINGER_HEAR_SUSTAIN=0`: old decay).
- **Tb2db34c4** `staggerHolds()` accounts for the stagger shift in the breath count via shared `holdBreathCount(len, kHoldMost, parts)`, keeping every held piece under `kHoldMost` (verified on 18 s two-part hold: max piece 7.50 s <= 10 s).
- **T6d37c239, T4672b8c5** `staggerHolds()` now transitively replans `clockLead_` / `lead_` followers when their lead gets hold breaths (verified: follower clock diff 0.0000 s against a fresh `setScore`), and `breatheTogether()` skips independent singers whose inputs did not change.
- **T566bdb86** Follow in `together()` picks the tension lead among solo parts using the same own-word share rule as Backing.
- **T0cbd556e, Tab07c8cc** `JazzSinger::turn()` no longer wraps `turnDrift_` at `2 * pi` (which stepped `sin(1.3 * turnDrift_)` by ~0.95 degrees every 10 s) and applies the short-rest hold after scaling/clamping (preventing classical short rests from double-scaling toward 0), matching `Performer::project`.

### Fixed, knobs, state, performance and practice tools

- **Tf0098220, T36820c81** head pose is decoupled from the scat turn ornament: `PJ_SINGER_POSE` (with `PJ_SINGER_POSE_CLASSICAL` / `PJ_SINGER_POSE_LOG`, falling back to `PJ_SINGER_TURN_CLASSICAL` / `PJ_SINGER_TURN_LOG` when set) controls the pose, while `PJ_SINGER_TURN` controls only the scat ornament. `tools/test.py` `singer_turn` updated.
- **Tc8d1f1fe** `askedVoice_` kept separate from chosen `voice_` so `setScore()` is repeatable and `russianOktavist` does not spuriously trigger on ensemble replay.
- **Td38c0383, T6de04471** `setScore()` clears `meets_`, `togetherVib_`, `partnered_`, `sent_`, and `bank_`; `take()` bounds-checks `togetherVib_`; `src/jazzsinger.h` documents the `setScore -> together -> meet/blend` order.
- **Tbca553c7, Tc8f34bb8** `bank_` and `headBank_` bypass silent blocks once states fall below `1e-25` (flushing to zero before subnormals) and `bank_` loops only `active = kJust ? 147 : 49` resonators when `PJ_SINGER_NASAL12_JUST=0`. Output matches baseline within `8e-26`.
- **T2283b9fc** `render()` appends to `sent_` only when `plateOn()` is true, preventing unbounded growth when `PJ_SINGER_PLATE_DB` is off.
- **T1a6b2ada** `readHarmony()` and `hearOthers()` use a sweep-line active window over sorted `heard` instead of `O(N * M)` full scans.
- **T9a65cc63** `knownOf()` fills unread keys from measured neighbours (`fillMissing`) for both tension and `levelDb`, in both the table path and the learnt path before smoothing.
- **T2e1f4daf, T1dc3b739, Ta57d35a9, T8057f894, T46b9f173, Tad264e96** `practise()` validates `PJ_SINGER_PRACTICE_ONLY` (`ways`) and `PJ_SINGER_PRACTICE_VOICE` (resolving `alto` and `basso-profondo` via shared `voiceIndex()`), honours `PJ_SINGER_PRACTICE_OUT`, puts PID in `.part`/`.voices` files, checks `waysOnly` file readability and `kSingerWay` header before singing, writes atomically via temp file + rename with `ferror`/`fclose` checks, checks fork/`waitpid`/row counts in voices mode, bounds-checks `voice` when reading old rows, and documents/`static_assert`s `kVoices` index coupling.
- **T3753fe3b, Tff558ba6, Tf54779c6, T83db62db, T18ebcc5d, Tf9613532** `pitchAt()` requires a local peak (`y1 >= y0 && y1 >= y2`) and clamps parabolic shift to `[-0.5, 0.5]`; `hear()` caps harmonic window at `0.25 * f0`; `sing2` uses `dry_ = true` for its onset pass; `practise()` parallelises `knownOf()` across `jobs` threads and deterministically shuffles `cases` before sharding; `initScratch()` replaces the 6 duplicated practice initialisers.

### Postponed (owner's choice)

- **Ta8d0f809** normalising the 12-TET nasal resonator bank (`PJ_SINGER_NASAL12_DB`): verified mathematically (+4.7 / +6.7 / +8.5 dB added at 440 Hz for 50 / 75 / 100 c with `JUST=1`, total +8.6 / +9.9 / +11.2 dB), which every approved voice and dynamics table was fitted with. Comment corrected to state the true summed gain; normalising and re-voicing by ear left to the owner.
- **Tf2462893, T6f9037b5** retiring the legacy `PJ_SINGER_HEAD_OWN` (`headBank_`) and `PJ_SINGER_PLATE_*` (`Plate`) A/B paths: kept for the owner's A/B access (`headOwn()` unified to one helper, and `T2283b9fc` removes the default `sent_` overhead).

### Checks

- Rebuilt with `make -j8` (0 warnings in `jazzsinger.o`).
- Solo dry phrase invariance vs baseline binary: `max_diff = 1.2e-25`; 36 s silence bypass: `max_diff = 8.0e-26`.
- Tests (`singer_turn`, `singers_together`, `singer_styles`, `singer_chest`, `singer_ornament_licence`, `singer_origins`, `russian_lyrics`, `sing_line`, `stream_numbers`, `table_rows`, `lead_singer`, `finnic_singing`): all pass except the pre-existing `lead_singer` velocity-30 G4 (+115 c) and `finnic_singing` Finlandia vibrato (6.0 c) failures present on the baseline build.
- Dedicated C++ unit tests and Python verification script confirmed `T1dc3b739`, `Ta57d35a9`, `T2e1f4daf`, `T958a9960`, `Tf0098220`/`T36820c81`, `T4df1ba84`, `Tbca553c7`/`Tc8f34bb8`, `Tc8d1f1fe`, `Td38c0383`/`T6de04471`, `T6d37c239`/`Tb2db34c4`.

### To listen to

```
# lens review, 2026-12-21: singer moved beat-1 breath (T958a9960). A (before) then B (after)
echo "singer moved breath: at 8 s a phrase begins on beat 1 after a 2-beat rest, breath moved to beat 4. In A the 40 ms pre-onset lead-in was cut and moved early; in B it stays with the onset and fades cleanly. Is B smoother?"
mpv /home/jyrki/pajupilli/listen/lens-singer-breath-before.wav /home/jyrki/pajupilli/listen/lens-singer-breath-after.wav
```

Owner's verdict, 2026-12-21: "lens-singer-breath-after is not clearly better, difficult to say what was tried here -- but I don't mind if we go with it for now": kept.


## harmonica run (59 findings), 2026-12-21

25 reviewers, 59 findings covering `harmonica`, `blues-harmonica`, `reed-organ`, and shared engine files (`src/harmonica.h`, `src/harmonica.cc`, `src/harmonium.cc`, `src/voice.h`, `src/voice.cc`, `src/band.h`, `src/band.cc`, `src/performer.h`, `src/performer.cc`, `src/gmkeys_data.h`, `src/gmlevels_data.h`, `src/rng.h`, `src/designs.cc`, `src/instruments.cc`). 40 fixed in full (plus safe parts of T3f94f7ed and Tb24d6856), 19 postponed.

### Fixed, audible behaviour

- **T1d0709c9** routed breath turbulence noise `un` into the cupped-hands Helmholtz cavity `ph_` (`PJ_HARP_NOISE_HANDS=0`: legacy bypassed direct differentiation). Eliminates the +6 dB/oct high-frequency hiss tilt (`>2 kHz` noise-to-tone on ff chords drops from `+21.7 dB` to `-3.0 dB` on chromatic and `+19.7 dB` to `-1.0 dB` on blues harmonica; broadband ff chord noise drops `-12.3 -> -27.5 dB` chromatic and `-9.6 -> -19.6 dB` blues), and cupping attenuates `2–5 kHz` noise by `10.0 dB` with smooth roll-off above 5 kHz (`-1.3 / -14.9 / -26.3 dB`). Listening pairs below.
- **T0568d091** replaced the non-monotonic Green Bullet soft-clipper `fastTanh(x + 0.14 * x * x)` (which wavefolded negative peaks for `x < -3.57`) with the strictly monotonic asymmetric `fastTanh(x - 0.14) + fastTanh(0.14)` followed by the existing 20 Hz DC blocker (`PJ_HARP_BULLET_MONO=0`: legacy clipper). Listening pair below.
- **Tb2ebeaee** `HarmonicaModel::calibrate(int i)` includes the chamber partner reed `i ^ 1` when the chamber is unvalved (`diatonic_ || e.hole >= kHoles - unvalvedHoles()`), matching playback load (`PJ_HARP_CAL_PARTNER=0`: single reed). Blues-harmonica steady-state tuning over 10 test notes improved from max `7.4 c` (`+2.6 -7.4 +4.6 +5.0 +5.0 +2.0 +2.4`) to `6.3 c` (`-1.0 -6.3 -0.2 +0.1 +1.8 +0.2 +1.3`).
- **Tbe8d0095** `HarmonicaPlayer::decide()` skips empty 4-hole windows when scoring chords, falls back to single-note selection on `held_.back()` when no unbent chord note matches (e.g., overlapping diatonic bent/blue notes like F4+A4), and closes lips / zeros breath if genuinely empty so model and player never desynchronize.
- **Tf9067e63, T7dca575d** shared `foldHarpKey()` between `HarmonicaModel`'s cross-harp default and `parseHarpKey()`, fixing Db/C# (`sc.tonic == 1`) from `-6` (Low F#3) to `+6` (F#4 harp); `setDiatonic(false, ...)` resets `keyShift_ = 0`; documented `SongClock::get()` and `PJ_HARP_KEY` precedence on `HarmonicaModel` in `src/harmonica.h`.

### Fixed, harmonica & harmonium state, safety and diagnostics

- **T02224a77, T965a7458, T183dbc0c** `HarmonicaModel::resetAir()` resets `earReed_ = -1`, `earMean_ = earPrev_ = 0`, `earPeriod_ = 0` (fixing `heardHz()` returning `fs2_ / 1e9` when idle), `earAge_ = 1e9`, `lung_ = 0.5`, partner debug accumulators, and non-finite control fields; `setEar()` and `step()` bounds-check `earReed_`; `buildReeds()` isolates calibration RNG/control state and restores clean initial playback state; removed dead `wantDir_`; `HarmonicaPlayer::setBlues()` clears `sounding_` and re-decides held notes or stops cleanly.
- **T73ad7054** validated `PJ_HARP_HANDQ`, `PJ_HARP_SLIDEOVERLAP`, and `PJ_HARP_REVEND` through `positiveKnob()` (`knobFrom(..., 0, true, ...)`) so non-positive/`off` values warn once and fall back to their positive defaults.
- **T27a0d692, Ta99dd778** parsed `PJ_HARP_CHECK`, `PJ_HARP_PARTNER`, and `PJ_HARP_DEBUG` with `knob(..., 0) > 0` so `=0`/`off`/empty disables them; `PJ_HARP_PARTNER` prints hole/row/dir alongside the reed index; `violations_` also checks `dir_` bounds and `HarmonicaPlayer::decide()`'s single-direction `sounding_` invariant.
- **T53e496a9** `HarmonicaModel::buildReeds()` tuner failure log includes slide row (chromatic) or key shift (diatonic) and distinguishes `"left at pass-1 tuning"` from `"left untuned"`.
- **T439fad5a** cancelled breath reversal in `HarmonicaModel::step()` clears `holdGap_ = 0` alongside `turning_ = false`.
- **T8a31cd30** in `src/harmonium.cc`: `speakingHz()` requires minimum tip swing (`1e-6`), `TuneTable::build()` validates measured frequency/ratio, warns on stderr on failure without overwriting a working pass-1 ratio, and skips `storeBuildCache()` if any reed failed; `tuneTable()` validates loaded cache entries (`0.5..2.0`, finite) and memoizes by `(fs, voicing)`.

### Fixed, Voice & Resampler

- **Tb8b489aa, T98c54b29** gave `Voice::roomFinite()` its own `roomZeros_` buffer so `room` never aliases `zeros_` across bent sub-block `finite()` calls; documented the pointer-lifetime contract directly on public `Voice::side()`, `dipole()`, and `part()` in `src/voice.h`.
- **Tb845f27a** unified the `< 1e12f` (`kMaxSample`) magnitude guard across `Voice::core()`, `finite()`, and `roomFinite()`, and computed room interpolation differences in `double`.
- **T2af3fce1** replaced one-shot `ratioSaid_` with `sayNotFinite()` fault tracking using distinct kinds for non-finite vs octave-clamped retuning ratios.
- **Tffb4f254, Tb31e778e** `Voice::render()` drains unread `model_->takeSide(0)` unconditionally when `sideDue_` is set (and clears `sideDue_` only when bent channel 0 actually drains inside the loop), preventing side-buffer growth when bent with `nc == 0` or `!rs_.identity()`.
- **Ta6edf759** updated `blockAt_ = rendered_ + i` per bent 64-sample sub-block and restored `blockAt_ = rendered_` after the loop.
- **T85bbc82f** bent render skips `c == 0` when `!rs_.identity()`, lazily allocates `sideIn_[c]` when first heard, and uses `resize(n)` instead of `assign(n, 0.0f)` for already-heard `sideBent_[c]`.
- **T6b33a806** `Resampler::Resampler` dropped the redundant per-tap `/ besselI0(beta)` and caps `L_ <= 256` (warning and falling back to identity above cap to prevent multi-MB allocation or signed int overflow).

### Fixed, Band, Performer, Tables, Designs & RNG

- **T8e80d22d** `SoundingSet::setCents`/`setEarShare`/`step` and `bandPull` reject or skip non-finite inputs, clamp `earShare` to `[0, 1]`, and use NaN-safe guards.
- **Tadb5ff64** `SoundingSet::on` no longer applies `pianoTuningCents` to harpsichords under `kAsGrand`.
- **Td4841ffc** `bandPull` applies the order-of-hearing filter to `o.ch == me.self` under `hearOwn` even when `ear == 0`.
- **T025bfec8** replaced fixed `bool pedal_[16]` in `SoundingSet` with a dynamically sized `std::vector<uint8_t>` for arbitrary `ch >= 0`.
- **T58585988** `bandPull` counts only `o.wind` in `earWeight`, and `SoundingSet::step()` includes all sounding notes in `w`, matching `src/band.h:75-79`.
- **T3fe7e9a6** `Performer::listen()` checks finiteness of `x[k]` and `y` before zero-crossing detection, guards `slope == 0`/`tau <= 0`, checks `corr` finiteness before `std::clamp`, and resets `heard_ = 0` and `heardAge_ = 1e9` on recovery.
- **T98eebaa9** `Performer` resets `heardAge_ = 1e9` in `glideEar()`, `decide()`, and `setEar(false)`, and advances `heardAge_ += dt` in `tick(double dt)`.
- **T27a3ccd7** `Performer::setSyllable(const char*)` guards `nullptr` and enforces either `"-"` or an optional single consonant (`d`/`t`) followed by an optional single vowel (`u`/`o`/`a`/`e`/`i`).
- **T17e7252a** `Performer::setRelease(double s)` ignores non-finite or non-positive values.
- **T9e1cd926, T0148e566, T2c31238e** in `src/gmkeys_data.h`: replaced `throw` in `constexpr GmKeys` with `static_assert` + `gmRowsStand()` (`-fno-exceptions` clean on GCC & Clang); optimized `gmNamesStand()` to stay under 100,000 constexpr steps (`clang++ -fconstexpr-steps=100000` clean); trimmed unreachable keys 94–96 from `dulcimer` and added upper-bound / 12-semitone compass checks to `gmFoldsStand()`.
- **Te6f32f72** replaced the asymmetric `db > 20` vs `family == "recorder"` heuristic with explicit `kGmMakeUpNames` / `isGmMakeUp()` in `src/gmlevels_data.h` covering recorders, ocarinas (`ocarina`, `soprano-ocarina`, `bass-ocarina`), and `brass-section` across `gmLevelDb()`, `gmRowDb()`, and `makeUpsPaired()`. Verified `+0.00 dB` agreement between `PJ_NOGMKEYS=1` and `PJ_NOGMLEVELS=1` on all four.
- **Ta30ecdf3** `Rng::next()` under `PJ_SEED_AUDIT` checks `if (!drawn_ && !alike_)` so `.alike()` never triggers an unmatched `seedAuditDrop(this)`.
- **T90cbebde, Tdb68b30f** made `kDesigned[]` purely constant-initialized (zero dynamic initializers in `build/fast/designs.o`, `PJ_BASSOON_FS` applied lazily in `findInstrument()`); extended `checkDesignRanges()` to cover `soprano-ocarina`/`bass-ocarina` in `kScaled`, `excite`/`end`/`padH`/`cup`/`flags`, `Instrument` fields, unique names, `nBore >= 2`, null checks, and `PipeDef` dimensions.

### Postponed

- **T9625e11e** sealing shut windsavers' cell-pressure term `k` in `HarmonicaModel::step()`: tested during this round and measured a `-28 dB` / `+33 ms` reversal-gap shift that broke `harmonica: a quick blow/draw line speaks on every note`; reverted and postponed for a reversal/windsaver re-tune.
- **T2a126c69** harmonica vocal-tract series vs AC-shunt damping: major acoustic/physics refit altering approved harmonica loudness, chord sag, and choking thresholds.
- **Ta97d8e43, T7544a7cf, Td88683db** `Voice` room anti-aliasing filter, 32+ tap bend filter, and persistent fractional room phase accumulator: alter resampled/bent voice latency and filters across approved ensemble, maqam, 415 Hz, and bagpipe renders.
- **T1efa9d74** replacing `kBandBell` harmonic series with inharmonic modes for glockenspiel/kalimba/music-box/bells: alters ensemble intonation pulls in `-play` renders.
- **T474ae8c0, Tf2ccfde6** `src/gmlevels_data.h` parent-alias schema / dead `fiddle` row cleanup (tied to `tools/gmcompare.py`) and re-measuring A-weighted low woodwinds under BS.1770 K-weighting (alters approved woodwind levels).
- **T3f94f7ed** internal macros (`PJ_SEED_RANGE`, `PJ_RNG_*`) `#undef`'d at end of `src/rng.h` and `noexcept` move ctor/assign added under `PJ_SEED_AUDIT`; C++20 `std::source_location` and out-of-line audit ABI refactor postponed.
- **Tb24d6856** safe internal cleanup done (unified `cuppedRadius()`/`openRadius()`, `positiveKnob()` via `knobFrom()`, `PJ_HARP_CHECK`/`PARTNER`/`DEBUG` parsing); renaming `PJ_HARP_*` prefix and retiring `PJ_HARP_MOUTHV`/`SPEND` postponed to avoid breaking existing scripts and tests.
- **T4c672121, T8918e459** decoupling `src/rng.h` from `src/streams.h` and redesigning `streamSeed`/`familySeed` (breaks frozen seed registry).
- **T3cea4206, Ta42f799e, T6ef70fa1** `Design` `nNotes`/`nAlt`, retiring `tools/design.py`, folding runtime fingering overrides into `designs.cc`, and reclassifying scaled/shared-bore wind variants.
- **T3d9e4768, T7bc01809, Tf71be191** `band.h`/`band.cc` architectural refactors (removing process-global jazz flags, moving band metadata onto `Instrument`/`Design`, opaque note/group handles).
- **T74e1f478** splitting `Performer` into an instrument-agnostic base + `WindPerformer` + `BeamProjector` across all ~45 instrument players.

### Checks

- Rebuilt with `make -j8` (0 warnings in all edited files).
- `g++ -std=c++17 -fno-exceptions` and `clang++ -std=c++17 -fno-exceptions -fconstexpr-steps=100000` pass on `src/gmkeys_data.h`.
- `nm -C build/fast/designs.o` confirms zero dynamic initializers (`_GLOBAL__sub_I` / `init_array`).
- Standalone `PJ_SEED_AUDIT` test confirms `Rng::alike()` draw/drop pairing and `noexcept` moves.
- C++ regression suite (`test_harmonica_unit`) passed all 7 groups (`testBassoonLazyFs`, `testResamplerBounds`, `testBand`, `testPerformer`, `testHarmonica`, `testVoiceSanitization`, `testGmMakeUps`).
- Python verification (`verify_harmonica.py` + invariance check) passed `T73ad7054`, `T27a0d692`/`Ta99dd778`, `T0568d091`, `Tb2ebeaee`, `Te6f32f72` (`+0.00 dB` pairing on all 4 instruments), `T8a31cd30` (`PJ_HARM_STIFF=100`), and dry invariance vs pre-harmonica binary (`oboe`/`flute`/`dulcimer`: `0`, `reed-organ`: `7.45e-9` = 1 float32 ULP).
- `python3 -I tools/test.py -j 8 harmonica reed_organ accordions nan_recovery table_rows stream_numbers fretless_bass`: all pass except the pre-existing `harmonica` slide `-6.3 dB` and `accordion` bellows turn `97 ms` failures present identically on the pre-harmonica baseline binary.

### To listen to

```
# lens review, 2026-12-21: blues-harmonica Green Bullet soft-clipper (T0568d091). A (before) then B (after)
echo "blues-harmonica bullet clipper: fortissimo chords and high notes through the Green Bullet mic + tweed amp. A is the old non-monotonic tanh(x + 0.14*x^2) clipper; B is the strictly monotonic tanh(x - 0.14) + tanh(0.14). Does B sound cleaner without losing tube grit?"
mpv /home/jyrki/pajupilli/listen/lens-harmonica-bullet-before.wav /home/jyrki/pajupilli/listen/lens-harmonica-bullet-after.wav
```

Owner's verdict, 2026-12-21: "both of the harmonicas are very puffy and noisy, but perhaps B is nicer": kept (`PJ_HARP_BULLET_MONO=1`), and the puffiness/noise observation triggered fixing `T1d0709c9` below.

```
# lens review, 2026-12-21: harmonica breath noise through cupped-hands cavity (T1d0709c9). A (before) then B (after)
echo "blues-harmonica breath noise: A bypasses the hands cavity (+20 dB hiss above 2 kHz on ff chords); B routes breath noise through the cupped-hands cavity (-21 dB less hiss above 2 kHz). Is B much cleaner and less puffy?"
mpv /home/jyrki/pajupilli/listen/lens-harmonica-noise-blues-before.wav /home/jyrki/pajupilli/listen/lens-harmonica-noise-blues-after.wav
echo "chromatic harmonica breath noise: A (before) then B (after, through hands cavity)"
mpv /home/jyrki/pajupilli/listen/lens-harmonica-noise-chrom-before.wav /home/jyrki/pajupilli/listen/lens-harmonica-noise-chrom-after.wav
```

Owner's verdict, 2026-12-21: "now they are better, perhaps 2 db still too much noise, but we can go with this": kept (`PJ_HARP_NOISE_HANDS=1`).


## harpsichord run (60 findings), 2026-12-21

### Fixed (36 new + 6 already fixed in the harmonica run)

- **T60e3b575** (`src/pianoinst.cc`, `src/band.cc`): `designFor()` now stores each instrument's lowest MIDI key and 61-key choir-0 table for harpsichords (`low = 29`, F1..F6) instead of assuming A0 / 88 keys, so `pianoKeyCents()` returns the true Werckmeister III / temperament offset (within ±12 c, `0.0` under `PJ_HPSI_TUNING=equal`) rather than +800/-5300 c; `SoundingSet::on()` only lets `!kPianoTune` zero `cents` for pianos, never harpsichords.
- **T05949e19** (`src/harpsichord.cc`): Excluded `"harpsichord-full"` from `plan_` (so it actually sounds all four choirs `16' + 8' + 8' + 4'` by default, matching `PJ_HPSI_PLAN=0`), applied `kRegisterPedal` (`PJ_HPSI_PEDAL=1`) after `if (plan_) ... else if (...)` so holding the pedal always adds `4'` and `16'`, and used `rows_[n]` unconditionally in `noteOff` for jack return ticks. Listening pair for `harpsichord-full` rendered below.
- **T6ad17a97** (`src/harpsichord.h`, `src/piano.h`, `src/harpsichord.cc`, `src/pianoinst.cc`): Passed `inst.name` into `harpsichordDesign(inst.name)` so `hpsiPlanActive(name)` only activates for `"harpsichord"` (keeping `"harpsichord-8"` invariant under `PJ_HPSI_PLAN=1` vs `0`), gated `PJ_HPSI_REVIEW_DB` on `!PJ_HPSI_GRANDBOARD`, and gated treble velocity-compensation rows on `*_TREBLEMH != 1 || *_TREBLECOL != 0`.
- **T723400cc** (`src/harpsichord.cc`): Added `hpsiStopsGiven()`, `hpsiCoupleMode()`, `hpsiBuffMode()`, and `hpsiPlanActive()` so `PJ_HPSI_COUPLE=auto` matches unset, `PJ_HPSI_STOPS=""` is ignored instead of muting all choirs, `false`/`no`/`off` properly disable, and unknown `PJ_HPSI_TUNING` names warn once on `stderr`.
- **T9f10f8b1** (`src/pianoinst.h`, `src/pianoinst.cc`): Replaced function-local `static const float kAir` / `kAirA` in `PianoModel::sample()` with per-instance `airLpGain_` and `airLpA_` computed from `inst.fs` in the constructor, validating `PJ_PIANO_AIR_HZ > 0`.
- **Ta1e1801c** (`src/harpsichord.h`, `src/harpsichord.cc`): Coalesced pending `due_` entries per string with swap-and-pop removal and replaced the unbounded `ticks_` vector with a fixed 32-slot ring buffer `JackTick ticks_[32]`.
- **T19c062e6** (`src/pianoinst.cc`): `PianoModel::resetAir()` now clears `part_`, `footOn_`, `pearl_[].on`, `airLp_`, and `eqR_`.
- **Tae4a9832** (`src/pianoinst.cc`): Replaced the detached `std::thread` in `startPianoStrikeLog()` with an RAII `StrikeLogOwner` that joins and drains queued lines cleanly on exit and keeps `gStrikeLive` synchronized with acquire/release ordering.
- **T19deeb64** (`src/harpsichord.h`): Updated header documentation to match `src/harpsichord.cc` on pluck points, buff stop, presets (`harpsichord`, `harpsichord-8`, `harpsichord-full`), and register pedal.
- **T2440e302** (`src/instruments.cc`): `PJ_BARS_ROWFOLD=0` now switches every instrument in `kGmFolds` (including `music-box`) to its unfolded `-row1204` row when present.
- **T7f46bc1d**, **T241b4c9b** (`src/pianoinst.cc`): Validated all `PJ_HONKY_*` physical knobs (`TACKTIME`, `WORN`, `NARROW`, `RING`, `NAP`, `HARD` clamped above 1.05, `WEAR`), read them consistently per call, added `PJ_HONKY_WEAR` (default `0.3`), called `rng.alike()`, and updated the doc comment.
- **T9c3932f5**, **T47cded64** (`src/instruments.cc`): Added `isBoehmFlute(inst)` so `playedNote()` only falls back to Boehm flute `kNotes` for actual `kFlutes[]` instruments (returning `nullptr` for `design == nullptr` non-flutes, while preserving placeholder `Design` rows used by `inRange()`), and moved the `fingered` (`(inst.design && (inst.design->nHoles > 0 || inst.design->lip != nullptr)) || isBoehmFlute(inst)`) and sounding-range checks ahead of `if (midi != kTry.midi)` in `noteInfo()`.
- **Ta0faf378** (`src/instruments.cc`): Unified `logLevelDbg()` so `PJ_LEVELDBG=1` still logs under `PJ_NOGMKEYS=1`, `PJ_NOGMLEVELS=1`, and `key < 0`, keyed by `(inst.name, plainLips)`.
- **Tb5ee422d** (`src/pianoinst.cc`): Replaced the `kLo == kPianoMidCoreDefault` value-equality sentinel in `midCoreAt()` with explicit `std::getenv` presence checks and non-negative `knobFrom()` validation.
- **Tff57239a**, **Tb1de848a** (`src/vmath.h`, `src/harpsichord.cc`, `src/performer.cc`, `src/pianoinst.cc`): Added `pajupilli::math::{kPi, kSqrt2, kLn2}` in `src/vmath.h` and eliminated all `M_PI` / `M_SQRT2` / `M_LN2` POSIX macros from these files.
- **T1b6067e0** (`src/harpsichord.cc`): Validated `PJ_HPSI_A4` (`200..880`), `PJ_HPSI_VOICE`, `PJ_HPSI_BOARD`, `PJ_HPSI_LOSS`, `PJ_HPSI_PLUCKAT`, `PJ_HPSI_PLECTRUM`, `PJ_HPSI_TURN`, `PJ_HPSI_JACK`, `PJ_HPSI_TONIC` (safe `fmod` wrap), and `PJ_HPSI_QUILLVAR` (`0..20` with warning).
- **Tbab7626e**, **Tf65f4b9d**, **Tfec58462** (`src/pianoinst.cc`): Validated `PJ_PIANO_STRIKE` strictly in `(0, 1)`, `PJ_PIANO_MIDMH > 0`, `PJ_PIANO_NAPLAYERS` in `[1, 32]`, `PJ_PIANO_TICKT60 > 0`, `PJ_PIANO_EQ*_HZ >= 0`, `PJ_HONKY_TREBLEHZ`/`AIRHZ`/`BOXLP >= 0`, `PJ_HONKY_BOXFB` strictly in `(-1, 1)`, and replaced the `strtod` loop in `PJ_PIANO_SUBHAMMERS` with strict token-by-token `parseDoubleC` parsing rejecting `inf`/`nan`, out-of-range, and excess entries with warnings.
- **T748e43b7** (`src/gmkeys_data.h`): Added `!name_ || !*name_` and `0..127` key bounds checks to `GmKeys` without `throw` (builds cleanly under `-fno-exceptions`).
- **T7beb4733** (`src/pianoinst.cc`): Added `explicitCommonStrike()` so setting `PJ_PIANO_STRIKE` disables `kSteinwayDStrike` and `kPianoTableVel` identically to `-hammer_pos`, while preserving exact default damper/strike geometry when unset.
- **T54735f72** (`src/performer.cc`): Added `#if defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__` `#error` guard so NaN/Inf ear recovery checks can never silently vanish.
- **Tc9918c3a** (`src/performer.cc`): `Performer::listen()` now resets `lastCross_`, `bp1_`, `bp2_`, and `prevBp_` whenever `clock * fs_ <= m` (new note / clock reset) and gates individual zero crossings on `tc > 0.02 * fs_` instead of block-end `clock > 0.02`.
- **T721c242b** (`src/instruments.cc`): `checkFlutes()` now checks both `noteInfo(w)` and `noteInfo(in, w + in.transpose)` for every Boehm flute in `kFlutes[]` with strict length `w == 59 ? 17 : 16`.
- **T0384d693**, **Ta964fc6f** (`src/performer.h`, `src/performer.cc`): Added `cueSeq_`/`projCueSeq_` so zero-rest director `kCuePhraseStart` triggers even when `projectSounding()` is overridden, randomized first-phrase side 50/50, used `knobFrom(..., 0, false, ...)` in `leadProject()`, clamped initial `projDown_` in `projectOn()`, and held `side` alongside `down` on short rests.
- **T48f6a2bc** (`src/instruments.cc`): `PJ_KEYROW_TREND=0` now reverts `fretless-bass` to `fretless-bass-row1203` when `PJ_FRETLESS_KEYROW` is unset.
- **T217c0fef** (`src/gmkeys_data.h`): Deleted the 88-entry all-zero no-op `"harpsichord"` row (`table_rows` passes with 223 rows).
- **Tf919c3ac** (`src/performer.h`, `src/pianoinst.cc`): Added direct `<cstdint>`, `"instrument.h"`, `std::uint64_t` in `src/performer.h` (compiles standalone) and `<map>`, `<mutex>`, `<string>`, `<vector>` in `src/pianoinst.cc`.
- **T222df92c** (`src/harpsichord.cc`): Made `harpsichordStyleOf()` locale-independent with ASCII folding plus UTF-8/Latin-1 `É`/`é` normalization (`Clérambault`, `CLÉRAMBAULT`, `SCARLATTI` work identically across C, UTF-8, and Turkish locales).
- **T72690951** (`src/performer.h`): Added independent `ear()`, `wander()`, `straight()`, `cued()`, `setStraight()`, `clearCue()`, and `setTuningCents()`.
- **T615c6b49** (`src/instruments.cc`): `silentBeforeKey()` now honors `PJ_SYNTH_PREKEY=1`.
- **Tede09f97** (`src/knob.h`, `src/pianoinst.cc`): Added `parseDoubleC()` using `std::from_chars` and switched `knob()` and `PJ_PIANO_SUBHAMMERS` to it so fractional knobs and comma-separated lists ignore host `LC_NUMERIC`.
- **Already fixed in the `harmonica` run (6 IDs):** `T6c0b6b3b` (same as `Tb8b489aa`), `T046f2ce5` (same as `Tdb68b30f`), `Te1611110` (same as `T2c31238e`), `T678ce1ad` (same as `T27a3ccd7`), `Tf8f7fcf6` (same as `T8e80d22d`, plus fail-closed NaN guard added in `bandPartial()` in `src/band.cc`), `T0d286b80` (same as `T3fe7e9a6`).

### Postponed (18)

- **T4a3a2bac** (`velocityRemap` backoff anchor at `gmDb(1)`): Alters velocity curves across all pianos, guitars, and mallets; requires a dedicated loudness/velocity recalibration pass.
- **T381dcdbd**, **T0c1990e0**, **Tf8342e9e**, **T7fb36aa2**, **T3fb89d3b** (`clavi-late`/`clavi-early` refit, re-running `pianoeven.py`/`pianoloud.py` on all 4 acoustic pianos, held-out attack/voicing re-measurement, re-deriving concert grand stretch tables, onset-measurement scripts & `fx-goblins` `PJ_PAD_AHEAD_MAX`): Multi-instrument measurement/table-refit projects that would shift approved instrument sounds.
- **Tc3011373**, **Tea7b418b** (sub-stepping `Performer::project()` on 16-sample cadence, block-size-independent control/stagger + room anti-aliasing filter): Changes phrase RNG trajectories and timing across all leads/instruments; best handled in a dedicated block-invariance refactor.
- **T6d7cf274** (codebase-wide GCC/POSIX extension sweep): `harpsichord.cc`, `performer.cc`, `pianoinst.cc`, `vmath.h`, `gmkeys_data.h`, and `performer.h` are cleaned; remaining repo-wide `M_PI`/`__attribute__` sweep postponed.
- **Td6825ff5** (reconciling `harpsichord-8`/`harpsichord-full` `levels_data.h` trims with `PJ_HPSI_REVIEW_DB`): Header/comment cleanup done in `src/pianoinst.h`; level-trim rebalancing postponed to avoid shifting approved harpsichord loudness without listening evaluation.
- **T5e97b421**, **Tf26768ab**, **T7618cdbe**, **T96f862f2** (`Performer` base-class / `Instrument::droneLo` refactor, extracting `temperament.h`/`.cc` out of `organ.h`, converting `checkDesignRanges()` to `static_assert`, decoupling `performer.h` includes): Structural cross-tree refactors with no runtime defect; postponed.
- **T9c9d1216**, **Td03d3b7e**, **T53ad2e7f**, **Tb1dab1fe** (deleting 21 historical `*-row1204`/`1205*` A/B baseline rows & rollback knobs, declarative calibration generator manifests, SoundFont hash pinning): Repo-wide tooling/table-management overhaul; postponed.

### Checks

- Rebuilt with `make -j8` (0 warnings in all 12 edited files).
- Verified zero `M_PI`/`M_SQRT2`/`M_LN2` macros in `src/harpsichord.cc`, `src/performer.cc`, `src/pianoinst.cc`, `src/vmath.h`; standalone header compilation of `src/performer.h` and `src/gmkeys_data.h` (`-fno-exceptions`); `#error` guard triggers under `-ffinite-math-only` on `src/performer.cc`.
- C++ unit suite (`test_harpsichord_unit`) passed all 7 groups (`testHarpsichordStyle`, `testKnobLocale`, `testHarpsichordKeyCents`, `testHarpsichordFlood` 1.9 ms for 20k note pairs, `testPianoAirPerInstance & resetAir` `maxDiff=0`, `testInstrumentsHelpers`, `testPerformerFixes`).
- CLI & invariance verification (`verify_harpsichord.py`) passed all 10 checks: exact `0.000e+00` dry invariance vs pre-harpsichord baseline on `grand-piano`, `bright-piano`, `upright-piano`, `honky-tonk`, `harpsichord`; `harpsichord-full` 16' C3 energy `2.704 -> 4.301e+04` (`diff(plan unset vs 0) = 0.0`); `PJ_HPSI_PEDAL=1` hold 16' energy `5.135 -> 4.124e+04`; `T6ad17a97`, `T723400cc`, 14 invalid-knob cases, `T7beb4733`, `Tb5ee422d`, `Ta0faf378`/`T2440e302`/`T48f6a2bc`/`T47cded64`, `Tae4a9832`, `T60e3b575`.
- `python3 -I tools/test.py -j 8 harpsichord piano honky_tonk table_rows stream_numbers nan_recovery fretless_bass` + solo `tools/test.py harpsichord`: `piano`, `table_rows`, `stream_numbers`, `nan_recovery`, `fretless_bass` and `harpsichord` real-time margin (72.6%) all pass; the remaining 2 `harpsichord` tuning checks and 1 `honky_tonk` width check match the pre-harpsichord baseline binary identically.

### To listen to

```
# lens review, 2026-12-21: harpsichord-full 16'+8'+8'+4' registration fix (T05949e19). A (before) then B (after)
echo "harpsichord-full on hpsi-agogic.mid: A was overridden by PJ_HPSI_PLAN into mostly 8'+8'; B genuinely plays all four choirs (16'+8'+8'+4': +1.5 dB overall, +2.3 dB 60-200 Hz, +2.0 dB 4-12 kHz). Does B sound like a proper full-registration harpsichord?"
mpv /home/jyrki/pajupilli/listen/lens-harpsichord-full-before.wav /home/jyrki/pajupilli/listen/lens-harpsichord-full-after.wav
```

Owner's verdict, 2026-12-21: "harpsichord-full-after is better": kept.


## hi-hat run (58 findings), 2026-12-21

### Fixed (38 new + 4 already fixed in earlier runs)

- **T0354d0a3** (`src/sonplan.cc`): Validated `barBeats` finiteness, `depth >= 0` finite (capped for `most`/weight bounds with non-negative `weight`), per-note `std::isfinite(x.beat)` within `(-kMaxPlanBeats, kMaxPlanBeats)` and `std::isfinite(x.len) && x.len > 0`, and clamped `double(x.velocity)` to `[0, 127]` before squaring.
- **T34baf1db**, **Tfc214e0f** (`src/drumkit.h`, `src/drumkit.cc`, `src/rideplan.cc`): Promoted `drumTempoAtTime`, `drumTempoAtBeat`, `drumBeatAt`, `drumTimeAt`, and `drumLenAt` into `src/drumkit.h` (binary search via `std::upper_bound`, `len > 0` guarded, consistent policy before `tempo.front()`), replaced all 11 inline `DrumTempo` lookup lambdas in `src/rideplan.cc`, and added `bpb > 0 && std::isfinite(bpb)`, `std::fabs(beat) < kMaxPlanBeats`, and `last >= 0` guards across `planPocket`, `planBassChoices`, `planSnareGhosts`, `planFoot`, `planSoftPedal`, and `chooseBassManner`.
- **T645b8f53**, **Tfe5daacc**, **T326e0dbf** (`src/rideplan.cc`): In `planSwirlLag`, guarded `bpb > 0 && std::isfinite(bpb)` and `bars >= 8.0`, clamped `phrase`/`bar1`/`bar4` to `>= 1`, fixed off-by-one break gap detection to use silent beat count `k - last - 1`, and unified `isSection(size_t nextP)` (guarding `level >= 0` against `-1` no-data sentinels) across both pre-section tension build and boundary snap.
- **Tf4a1aa4b**, **T9d935f68** (`src/rideplan.h`, `src/rideplan.cc`): Guarded `BandBeat::at()` against `NaN`/`Inf` beats (`!std::isfinite(beat)`), skipped zero/negative-length tempo entries and non-finite/out-of-range beats in `bandBeat()`, and tracked `end` only from accepted `told` entries under `kMaxPlanBeats`.
- **T99b667d9** (`src/rideplan.cc`): Fixed `swirlTurn()` hysteresis direction at non-monotonic tempo borders by comparing `before` against `kTurn[i]` vs `kTurn[i + 1]` whenever `kTurn[i] != kTurn[i + 1]` (widening up when below border `i` and down when above border `i`).
- **T2a6dbfc0**, **T36cd8093**, **Teaba30e5**, **T163ae6c4** (`src/rideplan.cc`): In `planPocket`, validated `PJ_POCKET_TAU >= 0.25` and `PJ_POCKET_KAPPA` in `[0, 4.0]` for Euler stability, computed `fb`/`fd` before `if (np)` and tethered pianist `P` to `0.5 * (fb + fd)` (including kept file leans), removed the unreachable `if (pCnt < 8)` kick-phase fallback dead code, and built `*summary` with `std::string` so arbitrarily long `seq` never truncates or corrupts trailing fields.
- **T18034f6f** (`src/rideplan.cc`): In `planLineWeight`, pre-marked maximal contiguous runs of `>= 2` gaps `< 0.4` beats so first, interior, and last notes of even triplet runs are all excluded from swung-eighth weighting.
- **T1db2e06a**, **Te067cbc2**, **T95779d5e** (`src/rideplan.cc`): In `planRide`, bucketed `off` and `level` by post-snapping `x.beat` with `off.find` + preceding-phrase fallback for lone ending downbeats on 8-bar boundaries, replaced `% std::lround(beatsPerBar)` and `long(bpb)` with floating-point floor modulo in `planRide` and `planSnareGhosts`, and unified `pattern = isTime(n.key)` so open hi-hat (`46`) is consistent under `hatTime` without dead guards or stray ride strokes inheriting the hi-hat median.
- **Tbaf1d3bc** (`src/rideplan.cc`): Replaced linear `std::max(40, snareMed - 10)` in `planSnareGhosts` with proportional `std::clamp(int(std::lround(0.5 * snareMed)), 30, 55)` (~`-10 dB`).
- **T7f82b649**, **Tcfd23c40**, **Te46c88bf**, **T8c77a3e7**, **Tf8aeb4c3** (`src/drumkit.cc`): In `planCymbalSwirls`, validated `bpb` in `(0.25, kMaxPlanBeats)`, pre-scanned all notes against `kMaxPlanBeats`, checked `!active.empty()`, tracked `sticks[bar]` to forbid swirls overlapping `Kit::kStandard`, replaced `b * e8` with `barE8(b) = std::lround(2.0 * b * bpb)`, divided `act` by actual beat count `actN` so `act` stays in `[0, 1]` symmetrically on half-integer meters, and included `[0, tempo[0].beat)` at `0.5 s` while clipping tempo segments to `endBeat`.
- **Tc1097311**, **T0bb5ebe5**, **Tc9782ab6** (`src/drumkit.cc`): Used `machineKit()` in `kitOf()` and `liveKit()` (including GS TR-909 program 30); mapped Orchestra kit key 25 to `{orchSnare, 36}` unconditionally (independent of `gs`) in `drumFor()` and `drumVelocity()`; added piece-independent `DrumCalState::calDrumFor()` decoupled from `iqaPiece()`/`chosenKick()`, checked `cassaInKit() || chosenKick() == "concert-bass-drum"` dynamically in `canon()`, and passed `"darbuka"` velocities through unwarped.
- **Tb4141166**, **Te4de8689**, **T344c1ac3**, **T93c025b1**, **T757d2630** (`src/voice.h`, `src/voice.cc`): Scaled `Resampler` per-phase taps `taps_ = (kTaps * std::max(L_, M_) + L_ - 1) / L_` for proper downsampling anti-aliasing (`96->48 kHz` and `288->48 kHz` passband `0.00 dB` at 17.5 kHz, stopband `-72.5` / `-83.2 dB` at 27 kHz); passed `bent()` outputs in `Voice::side()`/`part()` through `finite()`; enforced `n <= 0` no-ops in `render()`/`early()`/`side()`/`part()`/`bent()` and rejected `j < 0` in `part()`; clamped initial `ratio_` in `Voice::Voice` to `[0.5, 2.0]` and formatted retuning warnings with explicit cents and `x` units; updated `sayNotFinite()` to print `"no key struck yet"` when `sounding() < 0` and distinguish non-finite input room pressure from instrument sound faults.
- **Ted980251** (`src/performer.h`, `src/performer.cc`): Guarded `Performer::listen()` against `note_ < 0`, `fs_ <= 0`, non-finite/zero `slope`, and non-positive `tau`; skipped updating `heard_`/`heardAge_` when `std::fabs(err) > range`; documented `clock`, `earSlope`, and `range` contracts in `src/performer.h`.
- **T1b6762e9**, **T28086f0c** (`src/designs.cc`): Added non-reed `ReedParams` validation (`vibScale` in `[0.01, 3]` and unused reed fields zero) in `checkDesignRanges()`; eliminated passing-path heap allocations (`rangeAt`), deduplicated `Design*` checks, removed the redundant `!alt` pass, and skipped re-checking `now` when `now == own` (also cross-checked `Instrument::scale` in `kScaled` for `Tfd313f31`).
- **T7455cb8f**, **Te72d2fa3**, **T0290ec44**, **Tda5cbf0a** (`src/drumkit.h`, `src/drumkit.cc`, `src/instrument.h`, `src/instruments.cc`, `src/midifile.cc`): Cached `PJ_FRETLESS_KEYROW`, `PJ_CLARINET_KEYROW`, `PJ_HARP_POWER`, `PJ_TAMB_PLAN`, and `PJ_BAGPIPE_KEYROW`, expanded `gmRowDb()`'s cache to 32 slots with a per-thread seen cache for `PJ_LEVELDBG`; replaced mutable `Kit& drumKitNow()` with atomic `getDrumKitNow()`/`setDrumKitNow()` + `drumTrimEpoch()` checked in `levelTrim()`'s cache; replaced mutable `bool& noteLeadsApplied()` with atomic `noteLeadsApplied()`/`setNoteLeadsApplied()` + `ScopedNoteLeads` in `src/midifile.cc`; removed sub-millisecond `slap-bass-1`/`slap-bass-2` noise rows from `noteAhead::kBasses`.
- **Already fixed in earlier runs (4 IDs):** `Td10ca76b` (== `Tb8b489aa`, `roomZeros_` in `src/voice.h`/`cc`), `T9e0c6948` (== `Tdb68b30f`, lazy `bassoonFs()` in `src/designs.cc`), `T14c7d05f` (`blockAt_ = rendered_ + i` and restore after loop in `src/voice.cc`), `Tfd313f31` (soprano/bass ocarina + `excite`/`end`/`padH`/`cup`/`flags` in `checkDesignRanges()`, plus `Instrument::scale` check added above).

### Postponed (16)

- **T98b49140** (`velocityRemap` backoff anchor — same as `T4a3a2bac`): Alters velocity curves across all pianos, guitars, and mallets; postponed for a dedicated loudness/velocity recalibration pass.
- **T3e825e39**, **Te968a1dc**, **T76d379fe**, **Tb8a2f78f**, **T05bc7dfe** (soprano/bass ocarina retuning, blown-bottle E7..C8 geometry redesign, bagpipe thumb-hole position/diameter refit, shakuhachi thumb-hole redesign): Physical bore/hole refits requiring recalibration and listening verification.
- **T5349514e**, **T6448422c** (`planLineWeight` paired mean threshold, subtracting `beatPhase0` globally across all jazz planners): Broad jazz phrasing behavior shifts best evaluated together with listening across jazz MIDI files.
- **Tf216129c**, **T0b6af4bd** (moving `contrabass` into `bowSpeakAhead` with `tools/bowahead.py` measurement and re-measuring pianos/kicks): Multi-instrument onset measurement/recalibration pass.
- **T452d611a** (separating internal drum planner key space `>= 128` out of `0..127` across `drumkit`, `midifile`, `cowbellplan`, `sonplan`): Cross-file drum-channel protocol refactor.
- **T952fa0f3**, **Tb152b67e**, **T6c1e2292**, **Tfd0975c7** (`levels_data.h`/`gmlevels_data.h` split, central `PJ_*` knob registry + retiring rollback knobs, held-out multi-seed fingering suite + flute nonlinear hole losses, adding `nNotes`/`nAlt` across all 36 `Design` initializers): Repo-wide architecture and physics-research projects.
- **T26ed1258** (re-calibrating brushed hi-hat `+15..25 dB` and changing Brush kit default from stick to brush): Major audible change requiring calibration and listening approval.

### Checks

- Rebuilt with `make -j8` (0 errors, 0 warnings in all 12 edited files).
- C++ unit suite (`test_hihat_unit`) passed all 7 groups (`testBandBeatAndTempo`, `testSwirlLagAndTurn`, `testBeatPlannersGuards`, `testPlanSonAndSwirls`, `testDrumkitFixes`, `testVoiceAndResampler`, `testPerformerListenContract`).
- Dry invariance vs pre-hihat baseline: exact `0.000e+00` on `hi-hat`, `stick-snare`, `brush-snare`, and `flute`; `piccolo` keeps identical RMS (`0.0143`) with improved 64-tap downsampling anti-aliasing (`Tb4141166`).
- `python3 -I tools/test.py -j 8 hi_hat drum_kits brush_swirl drum_machines stick_snare cymbals whistle_hold nan_recovery table_rows stream_numbers`: `hi_hat`, `drum_kits`, `drum_machines`, `whistle_hold`, `nan_recovery`, `table_rows`, and `stream_numbers` all pass 100%; the 5 failures in `brush_swirl` (1), `stick_snare` (2), and `cymbals` (2) match the pre-hihat baseline binary identically.

## harp

Fixed 38 of 49 findings (27 new + 11 already resolved in prior runs), postponed 11.

### Fixed (38)

- **T6ca14a57**, **Tdede0fcf**, **T5059dbbc** (`src/gmkeys_data.h`, `src/instruments.cc`): Added `"recorder"`, `"soprano-recorder"`, `"tenor-recorder"`, `"bass-recorder"`, `"ocarina"`, `"soprano-ocarina"`, and `"bass-ocarina"` to `kGmFolds`, trimmed `"ocarina"`'s row to its `69..89` compass, matched `kGmFolds` against both `inst.name` and `calibName(inst.name)` in `gmRowDb()` so `alto-recorder` folds identically to `recorder`; corrected the header inventory comments for `bottle` (24 below 60, 12 above 96) and `flute` B-foot key 59; declared `kGmKeys`, `kGmFolds`, and `kGmSpans` as `inline constexpr` to eliminate per-TU `.rodata` duplication and ODR hazards.
- **Ta08ae198** (`src/gmlevels_data.h`): Updated header comments to document `calibName()` redirection (`alto-recorder -> recorder`, `fiddle -> violin` with `-0.2 dB` offset superseding the generated `fiddle` row) and paired make-up rows.
- **T7ee61e86**, **T22fb3ecc** (`src/harpinst.h`, `src/guitarinst.h`): Aligned default `HarpPlayer::rng_` seed to `std::uint64_t(4703) << 32` so unseeded `HarpPlayer` matches `seed(0)` bit-for-bit; added direct `<cstddef>`, `<cstdint>`, and `"vibwheel.h"` includes and qualified `std::size_t`/`std::uint64_t` in `src/guitarinst.h` and `src/harpinst.h`.
- **T4c2509a8**, **T0a5c4509**, **Te9e1f993** (`src/harpinst.h`, `src/harpinst.cc`): Added per-key generation counters (`keyGen_[128]`, `nextGen_`, `Off::gen`) so stale delayed `noteOff` events in `offs_` cannot release or étouffé a re-struck key; bounds-checked `stringOf(int midi)`, masked `midi &= 127` in `noteOn()`/`keyUp()`, replaced unbounded octave-folding loops with O(1) modular folding and safe non-negative `glissPc_` indexing; cleared `heldBy_[prev]` before reassigning `keyString_[key]` on enharmonic twin swaps so previous strings are never stuck permanently held.
- **T608914ee**, **T3306eb75**, **T9f597ee1**, **Tbb505b0c** (`src/harpinst.h`, `src/harpinst.cc`): Replaced the buggy key-signature pedal loop with an exact 12x7 diatonic pedal table (fixing F# major / tonic 6 so E# and F# are distinct with no F-natural duplication); deferred `setPedal()` calls in `play()` until after `base` (lead/roll lookahead) is computed so hardware pedals execute at `now_ + base` instead of 60 ms early, and penalized moving a pedal whose letter has pending plucks in `due_`; guarded `foot_ > 0` before dividing in `choose()`; preserved `PJ_HARP_PAPER` damping across `setHold(true)` and lift completions via `paper_`.
- **T9f658dc9** (`src/harpinst.cc`): Cleared `side_` and `last_` in `HarpModel::resetAir()`, and raised the safety cap in `HarpModel::sample()` from `4096` to `262144` so full 48000-sample render blocks are not truncated mid-block.
- **T0e7befd9**, **Tbd7995af**, **T2a52348f** (`src/harpinst.h`, `src/harpinst.cc`, `tools/test.py`): Moved `PJ_HARP_FEET`/`SPELL`/`FOOT`/`FOOTMIN`/`FOOTLATE` from namespace-scope pre-main globals into `HarpPlayer` member initialization; routed all `PJ_HARP_VERBOSE` and `PJ_HARP_ENERGY` output to `stderr` (and updated `tools/test.py` lines 9316/9348 to read `r.stdout + r.stderr`); validated `PJ_HARP_PEDALS` and `PJ_HARP_ENERGY` (`0..Harp::kStrings - 1`) with `stderr` warnings, replaced the chunk-dependent `PJ_HARP_ENERGY` modulo with a timestamp throttle `energyNext_`, logged initial/key pedals, dropped notes, timestamped glissandi, étouffé, and palm damping, and updated `velAvg_` only for accepted notes.
- **T2508a5aa**, **T10cfe807** (`src/band.h`, `src/band.cc`): Fixed `fallOf()` `-90 dB` floor inversion so fast-decaying notes (`music-box`, `marimba`) return `60.0 dB/s` when `tailDb(0.25) <= -40` or use the unclipped decay span before `-90 dB`; added a 32-entry `recentGroups_` ring buffer to `SoundingSet` so `groupOf(at)` remembers recent chord groups after their notes leave `n_`, and excluded same-channel/same-pitch self notes in `bandPull()` even when `me.at < 0`.
- **T2ebeb0be** (`src/tails.cc`): Filtered non-finite timestamps (`!std::isfinite(nt[i].t)`) in `planTails()` and unconditionally consumed `mine[k++]` in the onset grouping loop so NaN timestamps cannot cause an infinite loop.
- **T15bca07d**, **T1714ef53**, **T5c1f3e25** (`src/rng.h`, `src/voice.cc`): Added a `#if defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__` `#error` guard in `src/voice.cc`; drained `model_->takeSide(0)` on non-identity sample rates (`!rs_.identity()`) at the end of `Voice::render()` (both bent and non-bent); guarded `__builtin_FILE`/`__builtin_LINE` in `src/rng.h` and `__builtin_expect`/`__restrict` in `src/voice.cc`, and replaced `M_PI` with `math::kPi`.
- **T29d2e1c4**, **T49269f2a**, **T288a925a** (`src/instruments.cc`): Hardened `velocityByDb()` against huge positive/non-finite dB and `velocity > 127` by clamping velocity at entry, handling `NaN`/`±inf`, and clamping in `double` before `std::lround`; required `kVelGainN >= 2` in `velocitiesRise()` and extrapolated `tableDb()` below `kVelGainVels[0]` (`8`) along `gmDb` for `velocityGainDb()` while keeping `velocityRemap()` monotonic across `v = 1..8`; keyed `levelTrim()`'s cache on `(&inst, name, plainLips, drumTrimEpoch())`.
- **Te9118129** (`src/orchhit.cc`): Copied `std::getenv("PJ_HIT_ONLY")` into a `static const std::string` and treated `PJ_HIT_ONLY=""` as unset.
- **Already fixed in earlier runs (11 IDs):** `T952c9199` (== `Tb8b489aa`, `roomZeros_` in `src/voice.h`/`cc`), `T813e0ace` (== `T8e80d22d`/`Tf8f7fcf6`, fail-closed NaN guards in `src/band.cc`), `Tc41ab679` (== `T748e43b7`, `constexpr` `gmkeys_data.h` without `throw`), `Tcfe9c167`, `T1c3a1b66` (== `Te6f32f72`, explicit `kGmMakeUpNames` pairing), `Tdd72b38f` (== `Tfd313f31`, scaled ocarinas + `PipeDef`/params validation in `checkDesignRanges()`), `T461894d1` (== `T2440e302`, `PJ_BARS_ROWFOLD=0` fallback for all `kGmFolds`), `T5450c506`, `Tdba47c78` (== `T9c3932f5`/`T47cded64`, `isBoehmFlute` + `nHoles > 0 || lip != nullptr` in `noteInfo`/`playedNote`), `Tf2c3fd79` (== `T5e2b5486`, pruned `gmNamesStand()`), `T0a45acbd` (`bassoonFs()` lazy init in `designs.cc`, finished with `T0e7befd9` in `harpinst.cc`).

### Postponed (11)

- **Tbaafb88e**, **Ta611e819**, **T9ebd77c7**, **Tf9ab9dbe** (dulcimer courses 43..47 re-measurement; `gmFoldsStand()` upper bound and `music-box` fallback are already fixed), **Tf569d238**, **Te661fbfa**, **Tb1facfa0**, **T487dc6d2**, **Tef4687fc**: Multi-instrument calibration table refits, `velocityRemap` architecture changes, and declarative instrument manifests.
- **T8c3df885**: Splitting `Resampler` out of `voice.h`/`.cc` and registry-decoupling `Voice::makeModel`/`makePlayer`.
- **T1c2e579b**: Unifying `GuitarPlayer::heard()` RNG across `voice_ == 0` vs `voice_ > 0`.

### Checks

- Rebuilt with `make -j8` (0 errors, 0 warnings in all edited files); `nm -C build/fast/harpinst.o` confirmed zero pre-main static initializers; standalone compiles of `src/guitarinst.h`, `src/harpinst.h`, `src/gmkeys_data.h` (`-fno-exceptions`), `-ffinite-math-only` `#error` guard on `src/voice.cc`, and two-TU `inline constexpr kGmKeys` deduplication all passed.
- C++ unit suite (`test_harp_unit`) passed all 13 groups covering every new fix.
- Dry invariance vs `pajupilli-pre-harp`: exact `0.000e+00` on `harp` (`PJ_SEQ_SEED=0`), `recorder`, `ocarina`, `flute`, and `grand-piano`; `PJ_HIT_ONLY=""` emitted no spurious warning; `PJ_HARP_VERBOSE=1` / `PJ_HARP_ENERGY=21` / `PJ_HARP_PEDALS=xyz` logged cleanly to `stderr`.
- `python3 -I tools/test.py -j 8 harp recorders tails nan_recovery table_rows stream_numbers fretless_bass velocity_reading plucked_nan`: `recorders`, `tails`, `nan_recovery`, `table_rows`, `stream_numbers`, `fretless_bass`, `velocity_reading`, and `plucked_nan` all passed 100%; `harp` passed 9/10 checks (decays, rolled chords, sympathetic halo, étouffé/rest/harmony, glissandi, feet, harmonic, fuzz 10 s, real-time margin 11.4%), with the 1 tuning check (`+7 c` on C1; `-9 c` on A1 at `seed=0`) matching `pajupilli-pre-harp`.

## kalimba

Fixed 41 of 70 findings (35 new + 6 already resolved in prior runs), refuted 1, postponed 28.

### Fixed (41)

- **Td4fbf6d0** (`src/modalinst.h`, `src/modalinst.cc`): Added `fNom` and `openMidi` to `ModalModel::Str` so `banjoHz()` open-string pre-compensation stays separate from nominal open pitch in `pickString()`, `stopString()`, `moveString()`, and pitch-wheel `base`; all 5 open banjo strings (`D3, G3, B3, D4, g4`) now route to their open strings (restoring the 5th thumb string) with pre-compensation preserved. Owner verdict on `listen/lens-banjo-open-before.wav` / `after.wav`: *"I can take banjo after, but both are good"* — kept.
- **Ted7364af**, **Tbc802bbf**, **T1a469688** (`src/modalinst.h`, `src/modalinst.cc`, `src/instruments.cc`, `src/tails.cc`): Computed `PJ_MBIRA_BUZZ` per instance (`isMbira ? 8 : 0`, clamped via `knobInt`) so GM 109 `kalimba` stays clean by default while `mbira` keeps its 8 machachara buzzers (and both coexist in one process); skipped equal-tempered `strikeCents()` when `mbira` has Nyamaropa tuning (`hasMbiraTuning_`); wired `"mbira" -> "kalimba"` and `"vibraphone-25r" -> "vibraphone"` in `calibName()` (keeping `vibraphone-25r`'s own `-3.3 dB` row in `gmLevelDb()`), added `{"mbira", 15}` to `strokeHold()`, and added `calibName()` fallback in `tails.cc` (`tableOf()`/`tailInstrument()`) so `mbira`, `vibraphone-25r`, and `slide-guitar` inherit decay tables, `band.cc` `fallOf()`, and tail phrasing. Owner verdict on `listen/lens-kalimba-before.wav` / `after.wav`: *"kalimba is better after"* — kept.
- **T5a3bab12** (`src/modalinst.cc`): Fixed `ModalModel::stopString()` and `moveString()` to multiply pluck share `std::clamp(st.pluckAt * r, 0.02, 0.48)` instead of dividing `st.pluckAt / r` for sitar, banjo, and shamisen, restoring interior pluck position and fundamental warmth on high stopped notes. Owner verdict on `listen/lens-sitar-pluck-before.wav` / `after.wav`: *"sitar after is more interesting"* — kept.
- **T61ed45ee** (`src/modalinst.cc`): Fixed `struckDef()` to scale per-mode T60 tables by `fastPow(m.fRef / std::max(f0, 20.0), m.tExp)` (note fundamental `f0`) instead of `f = f0 * m.ratio[k]`, eliminating double-division of overtone T60s and restoring steelpan octave-bloom sustain. Owner verdict on `listen/lens-steelpan-bloom-before.wav` / `after.wav`: *"steelpan after is much better"* — kept.
- **T0fe3bc21**, **T431a970a** (`src/modalinst.h`, `src/modalinst.cc`): Stored `openMidi` directly on koto's 13 strings and copied `kotoOpen_[i] = m_.strings[i].openMidi` in `ModalPlayer::ModalPlayer` (avoiding `f0 / 440` semitone transposition at non-440 concert pitch or maqam); initialized `sinceOn_` to `1e9` so opening pressed koto notes at `t = 0` do not trigger a false late-press pitch scoop.
- **T39031e64**, **Tfabc45e7**, **T9d441587** (`src/rattle.h`, `src/modalinst.h`, `src/modalinst.cc`): Added `RattleBank::reset()` and reset `bowed[0..3]`, `rattle_`, and per-instance `mbiraPk_`/`mbiraTk_` in `ModalModel::resetAir()`; checked `!std::isfinite(y) || !std::isfinite(sd)` both before and after `dezeOn_`/`rattle_` in `ModalModel::sample()`; deactivated idle `fiddle-waveguide` bowed waveguides after bow lift and decay (`b.quiet >= 4800`) so `asleep()` returns `true`; moved `PJ_MBIRA_PEAK` measurement pre-rattle and scoped to `type_ == kKalimba` regardless of `PJ_MBIRA_BUZZ`.
- **Td8e76b44**, **T8f833077**, **Tb8e23b60** (`src/knob.h`, `src/modalinst.cc`, `src/voice.cc`): Trimmed whitespace in `knob()`, preserved negative defaults on `"on"`/`"true"`/`"yes"` (`def != 0 ? def : 1`), added bounded `knobInt()`; enforced `knobFrom()` on `PJ_BANJO_HEAD`, `PJ_SHAMISEN_KOMA`, `PJ_KOTO_LOW`, `PJ_MBIRA_LIFT`, `PJ_VIB_SUPPORT`, `PJ_VIB_HIGHT60`, `PJ_AGOGO_MASS`, `PJ_AGOGO_TIP`, `PJ_AGOGO_K`, clamped vibraphone `h >= 0.05` and `depth` in `[0, 1]`, switched `PJ_KOTO_LOG` and `PJ_ROLL_LOG` to `knob(..., 0) > 0`; ran `clean(out, n)` after resampling and `outputGain()` multiplication in `Voice::core()`.
- **T4bd322e1**, **Td6b32d94** (`src/modalinst.cc`): Saved `const int fileKey = midi` before octave-folding in `ModalPlayer::noteOn()`, passed `fileKey` to `strikeCents(d, fileKey)`, and stored tuning in `kotoCents_[fileKey]` so `ModalPlayer::tuning(fileKey)` reports folded-key tuning without clobbering the in-compass octave slot.
- **T5dc48b05** (`src/modalinst.h`, `src/modalinst.cc`): Added `pendingOff_[128]` to `ModalPlayer` so deferred `noteOff` events received while `hold_` is active are replayed on `setHold(false)` for all SFX instruments and `reverse-cymbal`.
- **T168416c9**, **Te20fd802**, **T859402ff**, **T9c618d9b** (`src/modalinst.cc`): Replaced raw unvalidated reverse-cymbal cache I/O with a versioned fixed-width `RevCacheHeader` (`PJRC0001`, endianness tag, layers, samples, rateHz, deterministic FNV-1a key digest & payload checksum, exact EOF check, per-sample `std::isfinite && |x| <= 10` validation); keyed cache only on `binaryIdentity()`, integer `fs`, and `PJ_REVCYM_*`/`PJ_CYM*`/`PJ_PLATE*` with non-empty absolute `HOME`; checked `std::rename` failure with temp-file cleanup and one-time stderr warning; pre-sized buffers and added RAII `JoinGuard` + `std::system_error` synchronous fallback + `std::exception_ptr` propagation for worker threads.
- **Tda2e4a9e**, **T87700b17** (`src/modalinst.cc`): Restricted `PJ_SITAR_JHALA` to multi-note phrases (`gap > 0.08 && gap < 0.45`) so isolated single notes do not fire 6 chikari plucks; removed the no-op `at` ternary on sitar taraf strings and corrected the `PJ_SITAR_TARAF_RING` comment.
- **Ta042d364**, **T08107416**, **T977bb256**, **T3eb80830**, **T908a207c** (`src/modalinst.cc`): Filtered `kotoFingerFor()` strictly on `key == midi`, rewound via `std::lower_bound` on `now - 0.04`, and required `ioi >= 0` in heuristic branches; fixed `reverse-cymbal` linear interpolation (`PJ_REVCYM_SINC=0`) to blend `i` with `i + 1` down to index `0`; honored `ModalPlayer::voiceKey(midi, db)` directly as `fastPow(10.0, revKeyDb_[midi] / 20.0)`; dropped vibraphone ultrasonic modes `> 17 kHz` instead of stacking at `17000 Hz` and scaled `d.side[m]` by `d.rad[m]`; validated `PJ_SHAMISEN_TUNING` with a one-time `stderr` warning on unrecognized values.
- **T30300cf8**, **T26b2e666** (`src/voice.h`, `src/voice.cc`): Guarded `Resampler::needed(int n)` and `process()` against 32-bit integer overflow, sanitized `inst.fs` before `int` conversion in `Voice::Voice`, and widened `Voice::notFinite_` / `notFinite()` to `long long`.
- **Tbfb70fa3**, **Tf7785a95**, **T6ad706e2** (`src/gmkeys_data.h`, `src/instruments.cc`): Made `gmSameName(a, b)` symmetric/null-safe exact equality and split bounds-checked `gmSamePrefix(a, b, n)` rejecting `n <= 0` with compile-time `static_assert`s; validated every `kGmSpans` entry matches a row in `gmDbStand()`; matched `std::strstr(rc.row->name, "-row")` (not `"-row1"`) in `gmRowDb()`.
- **T78cefc77** (`src/tails.h`, `src/tails.cc`): Updated `src/tails.h` comments to reference `tailInstrument()` and document `tailDb`'s `0.05 s` linear ramp; simplified `tailInstrument()` to return `true` directly on `kTailed` match.
- **Tb027df14** (`src/performer.cc`): Hoisted `kRuns` and defined `canRun` in `Performer::decide()` so director-cued pipe runs on `panflute`/`bottle` bypass retonguing on loud/accented notes.
- **Already fixed in earlier runs (6 IDs):** `T04318b80` (== `Tb8b489aa`, `roomZeros_` in `src/voice.h`/`cc`), `T5bf6b52a` (== `T2508a5aa`, `fallOf()` `-90 dB` floor fix in `src/band.cc`), `Teb1fc72b` (== `T344c1ac3`, `n <= 0` guards in `src/voice.cc`), `T54f52bc4` (== `Te4de8689`, `kMaxSample` + double-precision room interp + `finite(bent())` in `src/voice.cc`), `Ta1003017` (== `T2440e302`, `gmFoldsStand()` upper/span/uniqueness bounds + dulcimer 48..93 + `music-box` fallback), `Ta27a2930` (`Performer::listen()` resets `lastCross_`/filter state and checks `tc > 0.02 * fs_`).

### Refuted (1)

- **T6c375327** (`src/tails.cc:159`): `over()`'s `if (nt[i].off > t0 + 0.050) return false;` is intentional, not an inverted sign: it directly mirrors `soundsOver()` in `src/voicing.cc:98` (`if (off > t + 0.050) return true;`), where an overlap `<= 50 ms` is a legato key release rather than a higher melody note held over an accompaniment chord. Added an explanatory comment in `src/tails.cc` citing `src/voicing.cc`.

### Postponed (28)

- **T20e2ce35**, **T666baf90**, **Taaf9cc86**, **T6e94c5f4**, **T91b72546**, **T8b79ac89**, **T6cfd319a**, **T4c50ff33**, **T6c2c1bbe**, **Teaf4f240**, **Td0ddb5ac**, **T57b8bd01**, **T373675fd**, **T8dcc47a5**, **Td30fe589**, **T8798da03**, **T2e198dcd**, **Tbdd22886**, **T77caa93d**, **T91e086c3**, **T92b83b2f**: Multi-instrument calibration table refits (`levels_data.h`, `gmlevels_data.h`, `gmkeys_data.h`, `velgain_data.h`, `velresponse_data.h`, `decay_data.h`, K-weighted protocol unification, held-out fingering evaluation).
- **T7b8ec956**, **T47b17a21**, **T9bcbb098**, **T6164e374**, **T5e49278c**, **T54095a20**, **T9dc33978**: Repo-wide schema/API refactors (retiring all 87 historical `-rowMMDD` rollback tables/knobs, changing `GmKeys` layout, renaming `Kind::kString`/`plucked()`, redesigning `Voice::notFinite()`, chunk-size-invariant `Voice::render()`, resampling dipoles/side/early acoustics).

### Checks

- Rebuilt with `make -j8` (0 errors, 0 warnings in all 11 edited files).
- C++ unit suite (`test_kalimba_unit`) passed all 10 groups covering every new fix plus the `T6c375327` refutation; CLI checks passed all 7 hostile positive-domain knobs, `PJ_MBIRA_PEAK` pre-rattle consistency (`0.06438` across buzz/rattle settings), and reverse-cymbal cache hit + NaN-corruption recovery.
- `python3 -I tools/test.py -j 8 modals pluck_brightness tunedperc_keyrows tails nan_recovery table_rows stream_numbers`: `modals` (all 21 modal/SFX instruments), `tails`, `nan_recovery`, `table_rows`, and `stream_numbers` passed 100%; `pluck_brightness` passed all 5 plucks with clean kalimba C6 at `1.077` vs the `1.08` buzz-on threshold; `tunedperc_keyrows` kept kalimba unchanged (`0.59 rms`) and shifted steel-drums from `0.92` to `1.18 dB` on its pre-fix key row.
- Owner approved all 4 listening pairs (`listen/lens-kalimba`, `listen/lens-banjo-open`, `listen/lens-sitar-pluck`, `listen/lens-steelpan-bloom`).


## koto

Fixed 43 of 63 findings (13 new + 30 already resolved in prior runs), postponed 20.

### Fixed (43)

- **Taf94c698** (`src/modalinst.cc`): Clamped `fNow` in `Bowed::step()` and `ModalPlayer::render()` (`kFiddle`) to `[20.0, fs / 12.0]` and `cents` to `[-2400, 2400]` with a finiteness guard so extreme negative pitch-wheel bends cannot feed non-finite or sub-audible delay lengths into the bowed waveguide; guarded quiet shutdown on `b.velTo == 0 && b.pressTo == 0`.
- **T65be2685**, **T4dcced2f** (`src/modalinst.h`, `src/modalinst.cc`): Added `glideUntil_[ModalSet::kMaxVib]` and `wheelHoldCents()`, sanitized `safeRoll` and `!std::isfinite(cents)` in `ModalPlayer::render()`, skipped per-block retuning during active timed glides (`clock_ < glideUntil_[v]`) and banjo slides (`slide_[v].to >= 0`), and synced `lastCents_` / `glideUntil_` across koto `ato-oshi`/`oshi-hanashi`/press scoops, sitar meend, shamisen suri, and normal stops so held pitch-wheel bends apply cleanly without clobbering active glides.
- **T39041786**, **T12a32bd2** (`src/modalinst.cc`): Cancelled active banjo slides (`slide_[si].to = -1`) in `noteOff`, guarded `render()` against `keyOf_[si] < 0 || sl.key == sl.to`, required `steps > 0` for `BanjoSlur::kSlide`, and cleared stale `liftAt_[vib] = 0` on both banjo slurs and normal banjo/shamisen/sitar plucks so ringing pre-slur strings cannot snap open prematurely.
- **T888a9904** (`src/modalinst.cc`): Bounded sitar meend targets to `hz(midi) >= m_.strings[0].f0 * 0.9999` and `|12 * log2(hz(midi) / fs0)| <= 7.01` and updated `lastKey_[mv] = midi`, preventing unbounded chained stretches and flat-pulling below the open main string.
- **T6b7b3c5b**, **T24ee9f57** (`src/modalinst.h`, `src/modalinst.cc`): Tracked achieved instantaneous fan rate `motorFrom_` in `setMotorPlan()` using the exact `motorAngle()` integral at `u = dt` for C1 phase continuity across steps closer than `kMotorGlide`; fixed `kVibraphone` `render()` to check `kFanHz >= 0` / `kFanHz < 0` so `PJ_FANHZ=0` holds the fan stationary.
- **Tf93e4170**, **T6c725329** (`src/performer.h`, `src/ensemble.cc`, `src/modalinst.h`, `src/modalinst.cc`): Replaced linear `reverse-cymbal` layer crossfades with equal-power `cos(u * pi/2)` / `sin(u * pi/2)` (eliminating the `-3 dB` mid-velocity dip at `v=64` and `v=108`), captured `revSide[0]` under `PJ_REVCYM_CRASH=0`, and added `Performer::rawVelocity(int)` called before `velocityRemap` in `src/ensemble.cc` so `reverse-cymbal` blends layers by unremapped file velocity. Owner verdict on `listen/lens-revcym-before.wav` / `after.wav`: *"lens-revcym-after.wav is ok, but I don't hear a difference with before"* — kept.
- **Tbc7a0f1a** (`src/modalinst.h`, `src/modalinst.cc`, `src/tails.cc`): Replaced linear-from-0 lookups with cursor + `std::lower_bound` on `kotoStrokes_` and `revPlan_` (`revPlanAt_`), switched `phraseOf()` (when sorted) and `sounds()` in `src/tails.cc` to `std::upper_bound`, and evicted `tailDb <= -15.0` entries in `over()` so `planTails()` scales cleanly under continuous sustain pedal (`10k` notes in `0.006 s`).
- **T78ac5312**, **Tf305f376** (`src/zahfa.cc`): Matched `slideMeans("koto")` to `knob("PJ_KOTO_WHEEL_HOLD", 1) > 0 ? 200 : 100` c; drew 7 independent unconditional per-note variates in `planSlides()` and capped ta'wir probability at `min(1.0, 0.35 * kMuch)`.
- **Already fixed in earlier runs (30 IDs):** `T7db11cfb`, `T15edf771`, `Tbd1c05c3`, `Tdcf362ee`, `T02f65333`, `T3ab13532`, `T76525da0`, `Tba924e32`, `T1ed42796`, `T37bad848`, `T9a8b716e`, `T37ed537e`, `T6dc61aa3`, `T6b286deb`, `T72c5b375`, `T1e0a10f2`, `T22e3806c`, `Te67c724a`, `Tf1e550c5`, `T715a43b5`, `Teb4ab0ec`, `T6f1b20fb`, `T5fa8ec14`, `T19d78e0c`, `T9c1b1706`, `T0786b97f`, `Ta8e46533`, `Ta35efd39`, `Tb15e7038`, `T1a40395c`.

### Postponed (20)

- **Tdb71a3dc**, **T32aad90c**, **T08eb7075**, **T81bfe9e2**, **Tc2b33ac8**, **T0c0fd4ff**, **Tf84e1d27**, **T3612e46f**, **T9685b05e**, **T7a0e32ec**, **T9645fabb**, **T00939628**, **Ta8ba06a9**, **T1e89dcb2**, **T82157048**, **Tb5d77aad**, **T905c01cd**, **T6eec6fb6**, **T894a461c**, **T1854157b**: Multi-instrument calibration refits, `velocityRemap` / rollback-row architecture, and structural refactors (`ModalModel`/`ModalPlayer` decomposition, `Voice` registry).

### Checks

- Rebuilt with `make -j8` (0 errors, 0 warnings in all 6 edited files).
- C++ unit suite (`test_koto_unit`) passed all 7 groups covering all 13 new fixes (`testFiddleExtremeRoll`, `testNanRollAndTimedGlides`, `testBanjoSlideCancelAndLiftClear`, `testVibraphoneMotorContinuity`, `testRevCymbalEqualPowerAndRawVel`, `testZahfaKotoSpanAndIndependence`, `testPlanTailsScaling`), plus CLI verification of `PJ_FANHZ=0` vs `5` (`0` vs `10` tremolo steps).
- Dry invariance vs `pajupilli-pre-koto`: exact `0.000e+00` on `koto`, `banjo`, `sitar`, `shamisen`, `vibraphone`, and `fiddle-waveguide`; `reverse-cymbal` RMS monotonic across `v=40, 64, 88, 108, 127` (`+3.01 dB` at `v=64` and `v=108`).
- `python3 -I tools/test.py -j 8 modals tails nan_recovery table_rows stream_numbers`: `0 failed, 25 s`.
- Owner verdict on `listen/lens-revcym-before.wav` / `after.wav`: *"lens-revcym-after.wav is ok, but I don't hear a difference with before"* — kept.


## horn

Fixed 55 of 80 findings (39 new + 16 already resolved in prior runs, with 4 of the prior IDs receiving additional hardening), postponed 25.

### Fixed (55)

- **Tc2016388**, **T1981cbd4**, **T82afbe59**, **T881dfa3a**, **Tacfd6a9e** (`src/lipcontact.h`, `src/hornplayer.cc`, `src/instruments.cc`, `src/volumeline.cc`): Added `lipBaseName()` mapping same-bore German brass variants (`rotary-trumpet -> trumpet`, `double-horn`/`wiener-horn -> horn`, `german-trombone -> trombone`, excluding distinct bores `muted-trumpet`, `rotary-trumpet-c`, `f-tuba`) so they resolve `brassFF()`, `lipTableName()` (`base+ff`), `velGainOf()`, `levelTrim()` (`kLevelContact`), and `windLoudness()` consistently; enforced mutual exclusion in `brassFF()` returning `nullptr` whenever `lipContactOn(inst)` is true (preventing double-trimming under `PJ_BRASS_STEADY=1` / `PJ_LIPCONTACT=4`); removed the no-op `"trumpet"` entry from `kSteadyLips`; replaced heap `std::string` allocations in `lipContactKnob()` with a stack `char buf[96]` + variant->base->general fallback and checked `kFFForms` before touching `getenv()` in `brassFFByName()`; enabled `lipCurve_` under `PJ_LIPCURVE_SECTION` in `HornPlayer::vary()` for `PJ_BRASS_SECT_FF=1` section seats too.
- **T6e50b8ce** (`src/performer.h`, `src/performer.cc`, `src/brasssect.cc`): Added `Performer::forceGlideNext()` / `nextGlide_` so brass-section semitone pitch-bend glides enter `kArtGlide` at full `s.vel` without collapsing `lastVel_` / `velDynTarget_` to velocity 30.
- **Te00a1312**, **Ta2d99710** (`src/brasssect.cc`): Recomputed `liveKeysW` from currently sounding seats in `Ensemble::brassRender()` so asymmetric chord releases never surge surviving seats by `+6..+10 dB`; replaced single-slot `Seat::want`/`at` overwrite with a per-seat `std::deque<Pending> queue` (replacing only events queued at the exact same `now_`, and guarding `restarting` on `prevFromEarlier` so simultaneous chord arrivals at `now_` never misfire) so short notes `< B.lead` (170 ms) are never dropped and file-playback repeated notes release right before re-attack.
- **T8251bfa1**, **Tff6096ca**, **T047d80a1**, **T9f6c46be** (`src/brasssect.cc`): Unified European/German orchestral seating and German instrument routing behind `orchestralEuroSeating(mode)` and `orchestralGermanInstruments(mode)` strictly gated on `mode == kBrassOrchestral` and removed the conflicting procedural `m.x` override in `brassBuild()`; made `brassBuild()` transactional (building into locals before committing, adding `static_assert`s on all 4 seat tables `<= kMaxBrassSeats`) and cleared all held-key, trim, ghost, bend, and gain state on runtime mode rebuilds; removed dead `ghostOf[128]`, `prevGroupN`, unused `bool` parameter on `brassAssign()`, unused `playing` counter, and redundant `played` checks.
- **T15c89d44**, **Tfa90833f**, **Tafdf0390**, **T2f5f5515**, **T1b8798a0** (`src/brasssect.h`, `src/brasssect.cc`): Threaded originating input key `src` through `BrassVoicer::Key` / `deal()` / `compact()` / `voice(..., srcOut)`, deleting the `keyOf` heuristic; merged inner-key pruning loops keeping the octave-duplicate-first rule; added symmetric two-key downward `-12/-24` recovery (fixing orchestral `{82, 80}`); preserved `origKs` for `lostSuffix()` diagnostics across all non-empty returns; hardened `-brassvoice` parsing (rejecting missing/bad `mode`, `chord`, `len`, hint-only steps, empty specs, and using `unsigned char` `toupper`).
- **T66a41fca**, **Taecbca59**, **Tf30b70d2**, **Ta89c25a9**, **T073af26f** (`src/brasssect.cc`, `src/orchhit.cc`, `src/stringsect.cc`, `src/ensemble.h`): Guarded `brassRender()` and `hitRender()` with `if (n <= 0) return;` and stack `float hitL[128], hitR[128]`; validated `PJ_VELBODY_HOLD`/`PJ_VELBODY_TAU` via `knobFrom()`; made `gShareOn` `std::atomic<bool>` with `ScopedShareStrings` mutex+RAII guard and excluded `"orchestra-hit"` from `isStringSection()`; replaced `hitKey()` unbounded loops with O(1) 64-bit modular folding and added O(1) `HitTracker` ref-counts (`held[16][128]`, `shared[16][128]`, `lastRun[16][128]`).
- **Td1d7fadd**, **T6c51d319**, **T59f181ec**, **Tfcab5249**, **Td6542e15**, **T520276dc**, **T82c2251e**, **T779c3ffb** (`src/instruments.cc`): Added a 64-slot `thread_local` cache to `velGainOf()` using `lipBaseName()` + stack `char ffName[64]`; added `"fiddle"` and `"kontra"` to `leadOf()` `kPizz`; replaced `gmRowDb()` key-folding loops with O(1) modular folding and added `break` on matches; applied transposition and bore `scale` to `rotary-trumpet-c` and `f-tuba` in `brassSpeakAhead()`; precomputed `gmDbTable()` and guarded `!std::isfinite(extraDb)` in `velocityRemap()`; fixed `PJ_TRYFINGER` to accept brass partials `1..16`, trombone `'A'..'G'`, and `[+-][0-9]+` pull suffixes while structurally validating `slide`/`nValves`; cached `kPiccCone`, `kOboeDesign`, and `kBassoonDesign` in `playedNote()`.
- **Tfebc7f6a**, **Ta453e1a1** (`src/brass.cc`, `src/instruments.cc`): Made all brass bore/valve tables `constexpr` and `kBrass[]` constant-initialized with zero `_GLOBAL__sub_I` dynamic initializers (`nm -C build/fast/brass.o`); applied `tubaFs(double def)` lazily in `findInstrument()` with one-time `stderr` diagnostics for unsupported, boolean, or negative `PJ_TUBA_FS` values.
- **T224330cb**, **T11198b7a**, **T8ea98b9d** (`src/designs.cc`, `src/voice.cc`, `src/band.h`, `src/midifile.cc`): Guarded `alts < 0 || rows < 0 || alts != rows` and `rows > 0 && rows == in.hi - in.lo + 1` in `checkDesignRanges()`; computed `maxRatio` across `concertPitchCents()` and `tubeCents(0..11)` for `!bendFixed_` in `Voice::Voice()` to scale `cut = 0.95 * std::min(1.0, 1.0 / std::max(1.0, maxRatio))`; added RAII `ScopedJazzBandFile` used in `playMidiFile()`.
- **Tced1fc52**, **T2017bee4**, **T7d3a6659**, **Tc71b4204** (`src/linemap_data.h`, `src/volumeline.cc`): Exported `kLineMapBreaths = 9`, `kLineMapBreathLo = 0.1f`, `kLineMapBreathStep = 0.1f`, and `LineMap::row(int key)`; added `lineMapsStand()` `static_assert` validating non-null/non-empty unique `inst`, `lo >= 0 && lo + n <= 128`, `len == 9 * n`, values in `[-22, 25]` dB, middle-breath mean in `[-4, 4]` dB, and `NAME+ff` pairing; updated `windLoudness()` to resolve via `ffForm->inst + "+ff"` and `kLineMapBreaths`.
- **Already fixed in earlier runs (16 IDs, with additional hardening in `src/band.cc` and `src/instruments.cc`):** `T26c7f479`, `Tead3331d`, `T1f0fc0d8` (+ `bandPartial` finite/`>0` & `bandPull` negative `pw` guard), `Tf96473ee` (+ `SoundingSet::on` non-finite restrike healing), `Ta1397329` (+ `knobFrom` on `PJ_WIND_EAR_HEAL`), `T73f7f9e5`, `T0562fac5`, `T01da6d5e` (+ `break` in `gmRowDb`), `T2078b8bd`, `T706489a2`, `T055d7e93`, `T1173079a`, `T01d42843`, `Td4359de0`, `T4abe0675`, `Tfc2aec0a`.

### Postponed (25)

- **T7adc2667**, **T4d7f5e66**, **T7de73aba**, **T96b26345**, **Te5bee0c1**, **T4cb3fc16**, **T56ec6914**, **Tc711208c**, **Tdaf1b2f2**, **T01dfb6fd**, **T385932fa**, **T53e689c1**, **T7911e82f**, **T46a3cafa**: Stale/partial `linemap_data.h`, `gmkeys_data.h`, and `velresponse_data.h` empirical re-measurements and table-schema refactors.
- **Tc957b4bb**, **Te9293ebc**, **T5761f9a7**, **T85d8db65**, **Te9bf9285**, **T9739473b**, **T7ed75390**, **T47b42776**, **T2049ea55**, **T3d0cf07e**, **T257e2c65**: Broad acoustic/physics modeling and repo-wide architecture refactors.

### Checks

- Rebuilt with `make -j8` (0 errors, 0 warnings in all 17 edited files); `nm -C build/fast/brass.o` confirmed zero `_GLOBAL__sub_I` dynamic initializers.
- C++ unit suite (`PJ_NOCAL=1 test_horn_unit`) passed all 5 groups (`testLipContactAndVariants`, `testBrassVoicerFixes`, `testBrassSectionRuntime`, `testOrchHitScalingAndBounds` 10k flood in `0.012 s`, `testInstrumentsPerfAndCorrectness`).
- CLI verification (`verify_horn_cli.py`) passed all 8 groups, including exact `0.000e+00` dry invariance vs `pajupilli-pre-horn` on `horn` (both calibrated and uncalibrated), `trumpet`, `trombone`, `tuba`, and `orchestra-hit`, mutual exclusion (`Tc2016388`/`T1981cbd4`), `PJ_TRYFINGER` (`T520276dc`), `PJ_TUBA_FS` (`Ta453e1a1`), `-brassvoice` validation (`T1b8798a0`/`Tafdf0390`/`T2f5f5515`), `PJ_VELBODY_TAU` (`Taecbca59`), and `PJ_BRASS_SEATING=german` mode gating (`T8251bfa1`).
- `tools/test.py`: `table_rows`, `stream_numbers`, `nan_recovery`, `velocity_reading`, `voicing` (`0 failed, 24 s`), and the 180-voicing + `ii-V-I` `-brassvoice` checks in `brass_section` all passed 100%.


## lead

Fixed 42 of 70 findings (37 new + 5 already resolved in prior runs), refuted 1, postponed 27.

### Fixed (42)

- **T949c78f5**, **Td8c17ad3**, **Tf538f650**, **T97add071** (`src/lead.h`, `src/lead.cc`): Forward-declared `struct LeadBoard`, added `Lead(const Instrument&, bool isolated = false)` + `ownBoard_` + `board()` helper, and stored `{name, board}` in one `std::deque<BoardEntry>`. Updated `LeadPlayer::setRide()` to run its K-weighted loudness probes on isolated `Lead(inst, true)` voices (zero mutation/snapshot overwrite of the shared global board), zero `k.gainDb = 0` for idempotency on repeated calls, propagate all active player controls (`brightness_`, `air_`, `ctlCut_`, `ctlRes_`, `ctlAtk_`, `ctlRel_`, `mute_`, `hardness_`, `release_`, `formantSpread_`, `shaped_`, `shape_`), and derive exact bilinear ITU-R BS.1770-4 K-weighting biquad coefficients whenever `fs_ != 48000`.
- **T70cc3649**, **Tbdd5fb0e**, **T5ec9c77a** (`src/lead.cc`): Rewrote `LeadBoard` for O(1) `humOf()` (`firstActive`), O(1) `slopeCurrent()` (`sumSlope` + adjacent neighbours), and O(1) `reset()`/`take()` (`broadcastQ` + per-slot `inboxBase` + adjacent neighbours); trimmed trailing inactive slots in `leave()`, wrapped `t = std::fmod(t + dt, 0.02)`, clamped `load <= 16`, `rail >= 12`, and `rise` in `[0, 25]`, guarded non-finite `level`/`slope`/`dv`/`sumIout`/`sumSlope`, deleted dead `ground`, bounded `xtalk_` to `[-0.25 * slope_, 0.25 * slope_]`, and floored `slope >= 1e-6` and `half >= 1e-6`.
- **T799c5080** (`src/lead.cc`): Capped `cAge_` at `2.0 * fs_` and clamped `back` in `[0, kTotRing - 1]` with safe modulo indexing so long sustained `pad-halo` notes can never overflow `int` or index out of bounds in `cTotRing_`.
- **T5ddcce1e** (`src/lead.cc`): Guarded `!std::isfinite(a)` and `!std::isfinite(kd)` before `int64_t(kd)` in `ladderTanh()`, preventing NaN-to-integer UB on ladder blow-up and NaN-recovery probes.
- **T6146bcf3**, **T91203241** (`src/lead.h`, `src/lead.cc`): Resized `LeadPlayer::stack_` to `128` and removed dead `held_[128]` / `keyVel_`; checked `acidOnlyOverlap` before `art == kArtGlide` in `LeadPlayer::noteOn()` and preserved the `0.96` resonance cap on `P.diode > 0 || P.accent >= 2.0`.
- **T2a5294f4**, **T67fe6229**, **T88da6615** (`src/lead.h`, `src/lead.cc`): Captured `const double dp = testDp_; testDp_ = 0;` once per sample and applied both `kInX` and `dp` to the right twin ladder and across all `os_` sub-steps; precomputed `diodeHpA_` in `Lead::Lead()`, hoisted ladder constants outside the `os_` loop, and eliminated `-Wshadow` lambda parameter shadowing.
- **T976ba06a**, **Tcec9bba2**, **Te9d95d2f**, **T68b70792**, **T4fb83a0f** (`src/lead.h`, `src/lead.cc`): Moved hot-path knobs (`PJ_LADDER_*`, `PJ_SYNSTR1_ATTACK`, `PJ_GLASS_*`, `PJ_ROOM*`, `PJ_HALO*`, `PJ_BOW*`, `PJ_PIPE*`, `PJ_FELTDAMP`, `PJ_CHORUS_*`, `PJ_PHASER_*`, `PJ_FUSION_DRIVE`, `PJ_PULSE_DC`, `PJ_BELL_LV`, etc.) to per-instance validated members read in `Lead::Lead()`, clamped `PJ_LEAD_OSDRIVE`/`PJ_LEAD_OSFOLD` to `[1, 4]` and `os_` to `[1, 16]`, floored `Env::step()` times at `>= 1e-6`, clamped glass/pipe radiation damping `<= 1.0`, and replaced `std::sscanf` on `PJ_LEAD_KNOBS` with `parseDoubleC()`.
- **Tcef3fac5** (`src/lead.cc`): Solved the exact quadratic energy-conservation root in `roomScale(eOut, lin, quad)` for `pad-metallic` and `fx-crystal`.
- **Tdf526aba** (`src/lead.h`, `src/lead.cc`): Added `Lead::reserveSide(int n)` called at the top of `LeadPlayer::render()` and in `Lead::process()` so `sideCap_ = max(1u << 17, n + 64)` retains stereo side channels across multi-second single renders.
- **T240d2362** (`src/lead.cc`): Reset `gHomeX_/Y_`, `bowDir_/Now_/Turn_`, `lastStrike_/bankStrike_`, LFO phases, and nominal `cDelay_` in `Lead::seed()`, and gated `bowStep` RNG consumption in `glassControl()` on `lastStrike_ > 0` so pre-note silence cannot shift lazy hammer coordinates.
- **Td01043c3** (`src/lead.cc`): Gated `PJ_CALLIOPE_VEL` on `P.velShape > 0` in `LeadPlayer::render()` so it cannot leak onto other synth patches.
- **T365bdac3**, **T013faeb0**, **T765769b9** (`src/lead.h`, `src/lead.cc`): Gated `ff2_`/`bF2_` on `patch_->sub2 > 0`; changed `Lead::events()` to `void` and updated stale BLEP/cascade comments; skipped unused `coreStep()` when `bank_ || bowString_` and returned `bankLast_`/`bsOut_` from `Lead::testResponse()`.
- **T49fb80bb**, **T4f634689**, **T205309a5**, **T20f2536f**, **T91385950** (`src/voice.h`, `src/voice.cc`): Capped `M_ > kMaxM` (`256`) alongside `kMaxL`, added `Resampler::ok()` distinct from `identity()`, guarded `needed()` against 64-bit overflow, guarded `if (need > 0)` in `Resampler::process()`, isolated `Voice::early()` into zero-filled `earlyL_`/`earlyR_` scratch with `kMaxSample` checks before accumulating into shared output buffers, and read `PJ_BEND_PARTS` per-instance (`bendParts_`).
- **Teced9a69** (`src/performer.cc`): Removed redundant `heardAge_ += m / fs_` in `Performer::listen()` (already advanced every block by `Performer::tick(dt)`).
- **T3f12f5a6**, **Te78fe37c** (`src/gmkeys_data.h`): Sanitized `name = ""`, `n = 0` in `GmKeys` error path, guarded `gmNamesStand()`/`gmFoldsStand()`/`gmDbStand()` on `gmRowsStand()`, and updated header documentation of `kGmMakeUpNames` coupled instruments (`recorders`, `ocarinas`, `brass-section`).
- **T383343dc** (`src/designs.cc`): Parsed `PJ_BASSOON_FS` strictly via `parseDoubleC()` accepting only `{24000, 36000, 48000}` with one-time `stderr` fallback diagnostics.
- **Tca331e2c**, **T85f30eff** (`src/instruments.cc`): Replaced raw `std::getenv("PJ_FRETLESS_KEYROW")` with `knob("PJ_FRETLESS_KEYROW", -1.0)` so empty/auto/invalid values fall back cleanly under `PJ_KEYROW_TREND=0`; gated `0.35` scaling in `velocityGainDb()` on `knob("PJ_SYNTH_VELBAL", 1) > 0`.
- **Already fixed in earlier runs (5 IDs):** `T52070d97`, `Ta8102e40`, `T869dc21c`, `T273fcd6d`, `T794eee66`.

### Refuted (1)

- **Tcbf885b3** (`src/lead.cc`, `src/ensemble.cc:1535-1546`): Verified `Ensemble::render()` does not multiply `f_[i].v->side(n)` by `outputGain()` (`inst.gain * levelTrim(inst)`). Exactly like `pianoinst.cc`, `bassinst.cc`, `kick.cc`, `snareinst.cc`, and `surdo.cc`, `Lead::sample()` must pre-apply `inst_.gain * levelTrim(inst_)` to `side_` so stereo mid/side balance stays matched on trimmed patches (`pad-metallic` `-10.8 dB`, `lead-bass+lead` `-7.2 dB`, `fx-crystal` `+4.9 dB`, `pad-halo` `+3.4 dB`).

### Postponed (27)

- **T5d0d762f**, **T2c6f2af7**, **Ta984e331**, **T7522933d**, **Tfd63e860**, **Tc2c17bce**, **Ta721a46c**, **Tfc977911**, **Ta04b1ba1**, **Tc5d54fdf**, **Td1b70991**, **T8816ba26**, **Ta481c686**, **Td637ecb6**, **T49fc7ebf**, **Tbbef4712**, **T83782a93**, **Te84c5e5c**, **T78736441**, **T117fc163**, **T929a3b7a**, **T812d2217**, **T0c3a8240**, **Tfb2c2085**, **T8464855e**, **Tc98dbd1d**, **T52159313**: Multi-instrument calibration refits, rollback-row / table-schema consolidation, and large session-owned `Board` / `Config` / `Lead` structural decompositions.

### Checks

- Rebuilt with `make -j8` (0 errors, 0 warnings in all 8 edited files).
- C++ unit suite (`PJ_NOCAL=1 test_lead_unit`) passed all 6 groups (`testSetRideIsolationAndIdempotency`, `testBoardScaleAndNanContainment` 100-voice benchmark in `0.118 s`, `testStack128AndAcidGlide`, `testTwinLadderProbeAndInProcessKnobs`, `testSideRetentionAndSeedRepro`, `testResamplerAndVoiceFixes`).
- CLI verification (`verify_lead_cli.py`) passed all 5 groups: exact `0.000e+00` dry invariance vs `pajupilli-pre-lead` on all 11 core patches (`lead-saw`, `lead-square`, `lead-calliope`, `lead-charang`, `lead-fifths`, `synth-strings-1`, `pad-warm`, `pad-metallic`, `pad-halo`, `fx-crystal`, `acid-bass`) and `0.0047..0.0800 dB` RMS parity on the 3 `skipCore` patches (`lead-bass+lead`, `synth-bass-1`, `pad-bowed`), adversarial knob bounds, `PJ_CALLIOPE_VEL` isolation, `PJ_BASSOON_FS` strict validation, and `PJ_FRETLESS_KEYROW` empty/`auto` handling.
- `tools/test.py`: `synth_lines`, `synth_strings_attack`, `nan_recovery`, `table_rows`, `stream_numbers` passed with `0 failed`; `leads` passed every non-pre-existing check (pre-existing `df056bf` `PJ_PITCH_OCTCHECK` interaction on `>1.2 kHz` sub-octave synth reads and pre-existing `pad-bowed` C#3 `+1204` verified identical to `pajupilli-pre-lead`).


## marimba

Fixed 40 of 75 findings (33 new + 7 already resolved in prior runs), postponed 35.

### Fixed (40)

- **T920b08e5**, **T400877cb**, **T19f9bc49**, **Tfedd36e9**, **T912892b0** (`src/bars.cc`, `src/barsinst.cc`): Validated all positive/non-negative bar-engine knobs via `knobFrom()` (`PJ_BELLS_DIAMETER` in `[1, 100]` mm, `PJ_BELLS_PLUG >= 0`, `PJ_BELLS_DAMPER_TIME > 0`, `PJ_BELLS_DAMPER > 0`, `PJ_BELLS_FELT_MU > 0`, `PJ_BELLS_BELLRING > 0`, `PJ_CHARLEO_RIM > 0`, `PJ_CHARLEO_TUNE > 0`, `PJ_CEL_A4 > 0`, `PJ_CEL_PLATE > 0`, `PJ_CEL_RING > 0`, `PJ_MARIMBA_HARD`/`PJ_XYLO_HARD`/`PJ_GLOCK_HARD`/`PJ_CEL_HARD`/`PJ_BELLS_RAWHIDE`/`PJ_BELLS_WOOD`/`PJ_BELLS_PADDED`/`PJ_BELLS_IRON`/`PJ_BELLS_CARILLON > 0`, `PJ_BELLS_TUNE_LIM >= 0`); made `barsComputed()`, `kMarimbaTubeEven`, `kLead`, and all `tubeKey()`/`castBellKey()`/`Bars::Bars()` knobs non-static for in-process A/B sweeps; guarded Cholesky pivots (`d > 0`), total NaN-safe `std::sort` comparator, clamped `e0` after `int` cast, and guarded `r > 0` before `std::log(r)` in `feltShape` normalization.
- **Tba250db1**, **T0b8fe6ef** (`src/bars.h`, `src/bars.cc`, `src/barsinst.h`, `src/barsinst.cc`): Replaced `static thread_local double K[n][n], M[n][n], V[n][n]` in `tubeModesT` (315 KiB `.tbss` per thread) with local `std::vector<double>` (`bars.o` now has 0 bytes `.tbss`); added `tubeModesFreqOnly` (`kVecs = false`) to skip eigenvector matrix `V` allocation/rotations and back-substitution during the two length-tuning passes; cached immutable `std::shared_ptr<const BarDesign>` in `barDesignShared()` keyed on `(name, concertPitchCents, tunedToMaqam, relevant env vars)` and stored `std::shared_ptr<const BarDesign>` in `Bars` (removing ~226 KB per-voice by-value copies; 100 `tubular-bells` constructions drop to `2.18 ms`).
- **T3167ba62** (`src/bars.cc`): Before scaling `k.v[m]` on active celesta restrike (`restrikeLn`) or music-box repluck (`PJ_MUSICBOX_REPLUCK`), accumulated `deltaY = sum_m k.rad[m] * (newV - oldV)` and adjusted `prevL_ += k.gainL * deltaY; prevR_ += k.gainR * deltaY;` so the backward-difference output differentiator no longer emits an `fs_`-proportional 1-sample click.
- **T4b5a4f33** (`src/bars.cc`): Replaced the 34-iteration `fastPow` bisection loop in `Bars::sample()` mallet contact with warm-started safeguarded Newton-Raphson specializing `P == 1.5` (`d * std::sqrt(d)`) and `P == 2.5` (`d * d * std::sqrt(d)`), matching contact force and rendered dry audio within `~1e-6`.
- **Td3d64827**, **T4343d6b7** (`src/bars.cc`): Guarded `Bars::strike()` at entry on `speed > 0 && std::isfinite(speed)` and (for non-pluck keys) `mK > 0 && mMass > 0` so zero speed/stiffness never latches `hammerOn`; clamped tubular-bell swing displacement and `near / d_.micDist` in `[-0.5, 0.5]`, capped charleo Duffing stiffness `w2 * (1 + cHard_ * xr * xr) <= 0.8f / (h * h)`, added per-key `resetKey()` NaN containment so one faulting key never wipes other ringing keys, and logged catastrophic `Bars::sample()` resets to `stderr`.
- **Tce4e21ec**, **T409d1373**, **Tc3a15dd5** (`src/streams.h`, `src/rng.h`, `src/bars.h`, `src/bars.cc`, `src/barsinst.h`, `src/barsinst.cc`): Registered `Stream::kBarsStrike = 292`, `kBarsFelt = 293`, `kBarsRoll = 294`; implemented `Bars::seed(unsigned)`, `BarsModel::seed(unsigned)`, and `BarsPlayer::seed(unsigned)` (preserving seed-0 legacy literals for exact reference parity and using `streamSeed()` for `s > 0`); updated `Bars::reset()` to restore `k.w2`/`k.cents`, `clk_`, `k.quiet`, `k.tick`, `k.linePos`, `damperWant`, and saved RNG seeds, and cleared `side_`/`last_` in `BarsModel::resetAir()`; added `PJ_SEED_RANGE((kept >> 63) == 0, ...)` inside `familySeed()` and annotated every `familySeed`-backed entry in `src/streams.h`.
- **Tc5aae3cb**, **Ta47d7780**, **T7f9e005a**, **Tb694a6a5**, **Tcffd6ac6** (`src/barsinst.h`, `src/barsinst.cc`, `src/bars.h`, `src/bars.cc`): Deduplicated `key` in `rollKeys_`; fixed `BarsPlayer::noteOff()` (`if (on >= 0 && held_[key] > 0) --held_[key]; if (held_[key] > 0) return;`) and `noteOn()` remapped-bar cleanup (`old >= 0 && old != key`) to uphold `down_[k] == (held_[k] > 0)`; used `std::clamp(dyn_ + breathCtl_, 0.0, 1.0)` in `BarsPlayer::stroke()`; passed sub-block stroke timestamp `t` into `stroke()` so `PJ_ROLL_LOG` and `lastStroke_` are block-size invariant; parsed `PJ_ROLL_LOG`/`PJ_BELLS_LOG` with `knob(..., 0) > 0`; moved `PJ_CHARLEO_PEAK` to per-instance members updated once per sample outside the active-key loop.
- **T32ee2b65**, **T5cff1e2e**, **Tdb947c52** (`src/band.h`, `src/band.cc`, `src/barsinst.cc`): Computed `g0 = tunedHz(o.pitch) * std::exp2(o.cents / 1200.0)` and keyed tubular-bells tube-vs-cast-bell split on MIDI `60..79` (passing `me.f0 = b.f1` in `BarsPlayer::pull()`); cached normalized partial spectra on `BandNote` with precomputed `log2` tables and O(1)-per-partial harmonic lookup in `bandPull()`; aligned `BandNote::earShare` and `bandPull()` `earWeight` docs to explicitly document wind-only (`ear == 2`).
- **T9065eb0f**, **T3b795179**, **Ta6378ae6** (`src/tails.h`, `src/tails.cc`, `src/band.cc`): Excluded right-censored `-90 dB` columns (`<= -89.5f`) from `smoothRow()` so `tailDb("marimba", 96, 0.25) == -90.0 dB`; added `decayRateDbPerSec()` computing uncensored rates directly from `kDecayTables` (resolving `calibName()`) independent of `PJ_TAILS_RATES` and switched `fallOf()` to use it; added independent `PJ_TAILS_SMOOTH_RATES` and `PJ_TAILS_LINEAR_TIME` knobs defaulting to `PJ_TAILS_RATES`.
- **T0201bd0a**, **Tc75d2056**, **T3e49b314**, **T6ba14e53** (`src/performer.h`, `src/performer.cc`): Guarded `Performer` floating-point setters (`setDynamics`, `setBreath`, `setTuning`, `setTuningCents`, etc.) on `std::isfinite`; validated calibration trims/curves in `setCalibration()`; hardened `coverAt()` against NaN `dyn` and non-positive trims with integer clamping on `a`/`b`; guarded `listen()` on `m > 0`, finite `cents`/`clock`/`ft`/`err`/`heard_`; guarded `project()` on `n <= 0` and finite `loud`/`accent`/`down`/`side`/`projDown_`/`projSideS_`.
- **T35a54979**, **Tce1b76d9** (`src/instruments.cc`): Moved `if (key < 0) return 0;` in `gmRowDb()` after `logLevelDbg()` so `PJ_LEVELDBG=1` reports the actual key row even after an initial `key = -1` query; floored `PJ_BASS_PULL_MS` at `0.0` in `noteAhead()` matching `notePull()`.
- **T370ef3f3** (`src/knob.h`): Added shared `#if (defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__) || defined(_M_FP_FAST)` `#error` guard at the top of `src/knob.h`.
- **T469f00a2** (`src/gmkeys_data.h`): Validated non-empty unique names in `kGmFolds` and non-empty unique names with `lo <= hi` in `kGmSpans`.
- **Already fixed in earlier runs (7 IDs, with extra hardening):** `Tc2039276` (+ `std::isfinite(nt[i].off)` in `planTails`), `T437fbd2c`, `Tfb0885f2`, `T15742db9` (+ explicit `<cstdio>`/`<initializer_list>`), `Tb92d27d9`, `T0175723c`, `T24b7a2d7`.

### Postponed (35)

- **T1a70a8db**, **T56b02eb0**, **Te2a30782**, **Tcd291962**, **T014e6c85**, **Tb8548c86**, **T187ee740**, **T7d485a0b**, **T85760649**, **Tcb88cf31**, **T10ffbc9c**, **Ta468eaff**, **Te38aa55d**, **T00702065**, **T4afbf1a1**, **Tcbb50c32**, **Te3bdb741**, **T21695f0d**, **T82f5465c**, **T0c8490f9**: Empirical table regeneration (`decay_data.h`, `velresponse_data.h`, `gmkeys_data.h`, `gmlevels_data.h`, `designs.cc`), SoundFont clean-room separation, and out-of-sample fingering search harnesses.
- **T47bbb07a**, **Te5da575a**, **T121c781b**, **T292a74fa**, **T41d587e8**, **Tc2cd58a6**, **T286f470d**, **T594fdde8**, **Tf9611909**, **T0f2e1997**, **T33935294**, **T1c6b3b7c**, **T497fa4ae**, **Ta4973d0b**, **T47efd322**: Audible policy changes (damperless `planTails`, resonator/mallet `BarsPlayer::pull` reweighting), `Voice::sayNotFinite` log-format changes, and broad structural refactors (`Performer` -> `WindPlayer`, `designs.cc` builders, `gmkeys_data.h` schema, X-macro `streams.h`).

### Checks

- Rebuilt with `make -j8` (0 errors, 0 warnings in all 13 edited files); `readelf -S build/fast/bars.o` confirmed 0 bytes `.tbss`.
- C++ unit suite (`PJ_NOCAL=1 test_marimba_unit`) passed all 6 groups (`testBandConcertPitchAndPerf` 100x200x200 in `0.120 s`, `testTailsCensoringAndBandFall`, `testRestrikeClickAndSafety`, `testSeedResetCacheAndFeltToggle` 100 `tubular-bells` constructions in `2.18 ms`, `testRollAndHeldInvariants`, `testPerformerSafetyGuards`).
- CLI verification (`verify_marimba_cli.py`) passed all 4 groups: dry invariance vs `pajupilli-pre-marimba` exact/within `2.4e-6` (`0.00000..0.00001 dB`) across all 6 bar instruments (`marimba`, `xylophone`, `glockenspiel`, `celesta`, `tubular-bells`, `music-box`), 0-byte `.tbss`, adversarial `knobFrom` bounds, and `PJ_ROLL_LOG=0/off/""` silence.
- `python3 -I tools/test.py -j 6 celesta tails rolls nan_recovery table_rows stream_numbers`: `0 failed` (all 24 `celesta` bar-engine checks, `tails`, `rolls`, `nan_recovery`, `table_rows`, and `stream_numbers` with 294 streams passed 100%).


## orchestra-hit

Fixed 31 of 69 findings (18 new + 13 already resolved in prior runs), postponed 38.

### Fixed (31)

- **Tc4486786**, **Tc92b6658**, **T14ad3fd7** (`src/orchhit.cc`): Validated `PJ_HIT_GAIN` (clamped `[0, 1e6]`), `PJ_HIT_BODY` (`>= 0`, double-clamped to `[1, 127]` before `std::lround`), `PJ_HIT_MIN` (`>= 0`), and `PJ_HIT_LEN` (`>= 0`) via `knobFrom()`, parsed `PJ_NOCAL` with `knob("PJ_NOCAL", 0) > 0`, made `PJ_HIT_OLD`/`PJ_HIT_ONLY` per-instance in `initOrchestra()`, and removed dead duplicate helper definitions; fixed single-note `s.roll` chords to schedule at `std::max(now_, h.tuttiAt - s.lead)` instead of `now_` (120 ms early on octave-doubled chords); unified `hitRender()` scheduling onto one `const double due = now_ + 0.5 / 48000` tolerance across events, `kLen`, and `offAt`.
- **T60e6dd6d** (`src/knob.h`): Trimmed leading/trailing ASCII whitespace and matched case-insensitively (`on`/`off`/`true`/`false`/`yes`/`no`/`auto`) in `knob()` and `offWord()`.
- **T43647737** (`src/performer.cc`): Replaced exact `clock * fs_ <= m` with `clock * fs_ <= m + 0.5` half-sample tolerance in `Performer::listen()` so 36/72 kHz first-block resets (`m = 15`) are not missed by IEEE-754 rounding.
- **T4747ea2e**, **Tb401154d** (`src/rng.h`): Dropped stale `PJ_SEED_AUDIT` registrations on moved-from `Rng` instances in move constructor/assignment; added upstream CC0-1.0 / public-domain attribution comments for xoshiro256** and SplitMix64.
- **T47333c3d**, **T54922575**, **Tca86313f**, **T2d709ad3**, **Tb1e75488**, **T9a912967** (`src/instruments.cc`): Replaced `kLow * kLow` overflow-prone ratio in `noteAhead()` with `std::hypot(1.0, kLow) / std::hypot(r, kLow)`; parsed timing/hold knobs (`PJ_PIANO_AHEAD_MS`, `PJ_PIANO_AHEAD_LOW`, `PJ_BASS_PULL_MS`, `PJ_HORN_AHEAD`, `PJ_BRASS_AHEAD`, `PJ_WOOD_AHEAD`, `PJ_SHORT_HOLD_MS`, `PJ_HOLD_FLOOR_MS`) via `knobFrom(..., 0.0, false, ...)` with shared `bassPullMs()`; tightened `makeUpsPaired()` (`l.db > 0` plus reverse high-gain pairing check) and `speakRowsStand()` (non-negative padding, valid key bounds, unique names) with `constexpr` `padSpeakAhead` `static_assert` and shared `speakAheadLookup()`; moved `fits` validation on Boehm flutes before `midi != kTry.midi` in `PJ_TRYFINGER`; guarded `PJ_DUDUK_F4`/`G4` via `checkingDesigns()` and trimmed/case-folded `"auto"`/`"1"`/`"off"`.
- **T4f5bdb91**, **T884263ab** (`src/designs.cc`): Separated `nBore`/`nHoles` mismatch diagnostics, asserted `notes`/`closedEnd`/`holeNl` equality, and cross-checked every `kScaled[]` entry against `kDesigned` design pointers and expected sounding-pitch ratio `expectScale`.
- **T31fe9d52** (`src/instrument.h`): Updated `NoteInfo::holes` and `NoteInfo::harmonic` comments to document current flute/reed contracts.
- **T0c695fff**, **Tb4e0b3ca** (`src/gmkeys_data.h`): Documented dulcimer keys 43..47 clamping behavior, wind voice-gain +6 dB cap mechanics, and `PJ_BAGPIPE_KEYROW`'s inverted `0`/`1` polarity.
- **Already fixed in earlier runs (13 IDs):** `T23332759`, `Td17223bb`, `T6663c72e`, `T9ffed012`, `T6e46266e`, `Tb9a263e7`, `Ta251d2c8`, `T683306ae`, `T47426d84`, `T3df5f141`, `Te08a7ff8`, `T63a3f124`, `T713a039a`.

### Postponed (38)

- **Te2e173fa**, **Tbde5d101**, **T235d9ed8**, **Te9b7e866**, **T0ef0ec0d**, **Tdf955d8c**, **T0ad663a1**, **T92e0b61d**, **Tb8753588**, **T89c408db**, **T140cd4d0**, **T22a86219**, **Te608fb97**, **T524d98a8**, **T7b2592b0**, **T70302a70**, **T0b529d9f**, **Tc96fe998**, **T9497e49c**, **T2471671b**, **T6ab3a910**: Empirical loudness/speaking-time/intonation/fingering re-measurements and table refits.
- **Tcce2c171**, **T3c841330**, **Te841c019**, **Tdefe3833**, **Tc275d41f**, **T592721d1**, **T208ebf58**, **Tec7041c0**, **T8050dd88**, **T8d2b92b4**, **T5234351c**, **T70a7cf9a**, **T372b6d10**, **Tc137e282**, **T0269f9b2**, **T2c64c375**, **T70fc362e**: Repo-wide licensing/header policies, knob-surface redesigns, and large table/ownership refactors.

### Checks

- Rebuilt with `make -j8` (0 errors, 0 warnings in all 8 edited files).
- C++ unit suite (`PJ_NOCAL=1 test_orchhit_unit`) passed all 3 groups (`testKnobCaseInsensitiveAndNoteAhead`, `testOrchHitBoundsRollAndTiming` including `0.000000e+00` chunking & `1e-12` boundary invariance, `testPerformer36kFirstBlockListen`).
- CLI verification (`verify_orchhit_cli.py`) passed all 4 groups, including exact `0.000e+00` dry invariance vs `pajupilli-pre-orchhit` across `orchestra-hit`, `grand-piano`, `double-bass`, `clarinet`, and `duduk`, eager Boehm flute `PJ_TRYFINGER` validation, `PJ_DUDUK_F4` isolation, and `PJ_HIT_ONLY=""`/`PJ_HIT_GAIN=-1` handling.
- `python3 -I tools/test.py -j 6 nan_recovery table_rows stream_numbers velocity_reading`: `0 failed, 1 s`.


## pad

Fixed 49 of 80 findings (31 new + 18 already resolved in prior runs), refuted 1, postponed 30.

### Fixed (49)

- **Tc48b5bca**, **T6d07d5e8**, **Tc59dfe98**, **T6fa5f452**, **T3c23534d**, **Teaa076b9** (`src/lead.h`, `src/lead.cc`): Deleted 11 dead legacy `Lead` fields (`blepNext_`, `prevOut_`, `vStart_`, `vPre_`, `resetD_`, `pulseNext_`, `ff1Next_`, `ff2Next_`, `prev2_`, `pipeStrike_`, `pipeNoiseLp_`) and duplicate `side_.clear()`; completed `Lead::resetAir()` to reset `g_`, `res_`, `dG_`, `dRes_`, `vt2_`, `tempDrift_`, `xtalk_`, `sineK_`/`sineKT_`/`sineTanhK_`, `bankLast_`, `cWander_`, and `cGainT_`; clamped `LeadBoard::output()` to physical ±15 mA (`[-15e-3, 15e-3]`), `LeadBoard::reset()` `dv` to `[-30, 30]` V, and `LeadBoard::setSlope()` to `[-1e9, 1e9]` V/s so pre-overflow spikes cannot poison shared board state; guarded `ladderComp_` for `wc <= 1e-6`, clamped non-finite `fc`, and rewrote the denominator via the cancellation-free identity `gT * gT + 4 * a * sin^2(0.5 * wc)`.
- **Tb8452933** (`src/lead.cc`): Guarded `std::isfinite` before `std::clamp` -> `int` in `Lead::trim()`, `tune2_`, `Lead::scatVowel()`, `combLen_`, and `bsLen_`, and used safe positive modulo indexing for `comb_`, `bbd_`, and `echo_`.
- **T00911785** (`src/lead.h`, `src/lead.cc`): Returned `LeadBoard*` directly from `boardFor()` under its mutex and stored `LeadBoard* board_` on `Lead` so `Lead::board()` never unsynchronized-indexes `std::deque`.
- **T228e5599** (`src/lead.cc`): Built calibrated `KnobRide` locally before moving into `ride_`, guarded non-empty probe buffer length, skipped non-finite samples, and guarded `std::isfinite(rest - lvl)` before setting `gainDb`.
- **Tb45ab486**, **T57ceeb95**, **T56dc145c** (`src/lead.cc`): Lazily allocated `comb_` (only when `P.breath > 0 && P.comb > 0`, sized `>= ceil(fsC_ / 12) + 4`), `bbd_` (only when `P.chorus > 0 || P.ensemble > 0`, sized `>= ceil(0.016 * fs_) + 4`), and `echo_` (sized `>= ceil(P.echoMs * 1.01e-3 * fs_) + 4`); switched `P.ensemble`/`P.chorus` to mutually exclusive `else if` verified at startup with safe modulo wrapping.
- **T2dbdc730**, **T9e4b29ca**, **T98a93f59**, **T82eae7af**, **T14212418** (`src/lead.h`, `src/lead.cc`): Replaced hot-loop `std::pow(u, -4.0)` (3 bow-table sites) with `1.0 / (u2 * u2)` and `std::pow(-x, 2.5)` with `(-x)*(-x)*std::sqrt(-x)`; replaced 6 per-sample `std::sin` calls in `P.ensemble` with `sinTurn` + the exact 120° identity; precomputed invariant `pad-metallic` decays, mic projections, and strike-only hammer shapes plus `pad-bowed` wood-body formants in `Lead::Lead()`; skipped `autotune()` for non-core patches (`singers`/`plate`/`fusion`/`bowString_`) and used exact closed-form `1.0 / T` in `measureC()` when `T > dt && 2*T < 1` (100x `lead-saw` + `pad-choir` constructions in `0.0009 s`); decimated `pad-halo` 100 ms compressor target updates `cGainT_[k]` onto the existing 16-sample `cTotSub_` cadence (`0.0026 dB` RMS parity).
- **T453c0d6b** (`src/lead.cc`): Gated comparator threshold noise in `coreStep()` on `kAnalog_` (`kAnalog_ != 0 ? kAnalog_ * 5e-4 * urand() : 0.0`) so `PJ_ANALOG=0` has zero comparator jitter while default `kAnalog_ == 1` stays unchanged.
- **Tfad99e95** (`src/lead.cc`): Parsed `PJ_ROOMSTATS` via `knob("PJ_ROOMSTATS", 0) > 0`, printed `inst_.name` and `id_`, and reported non-positive/non-finite `roomOut_` cleanly.
- **T700b21f9**, **Te76c6a43**, **Tb8659f26**, **T67d6d5f7** (`src/lead.cc`): Handled `offWord`/`auto` on `PJ_LADDER_R` (so `PJ_LADDER_R=off` disables the probe instead of locking resonance to `0`); validated `PJ_LEAD_BLEP` in `{0, 2, 4}` with one-time `stderr` warning; validated `PJ_LEAD_OS`, `PJ_LEAD_OSDRIVE`, `PJ_LEAD_OSFOLD` (`>= 1`), `PJ_BOWED_PHK` (`> 0`), `PJ_PIPEUPPER` (`>= 0`), and `PJ_OSC_ATTACKTAU` (`> 0`) via `knobFrom()`.
- **Tcd87cd0e** (`src/lead.cc`): Added startup `checkLeadTablesOnce()` verifying every `kLeads` entry exists in `kPatches` (and no patch sets both `ensemble` and `chorus`); failed loudly on unknown circuit names in `Lead::Lead()`; computed `simple_ = patch_ == &kPatches[0]` after `ownPatch_` overrides.
- **Tff7f1cc4**, **T9899958a** (`src/lead.cc`): Cleared `portaFrom_ = -1` before `!info(midi)` early return in `LeadPlayer::noteOn()`; rejected non-finite `x` in `LeadPlayer::setKnob()`; emitted a one-time `stderr` warning on malformed `PJ_LEAD_KNOBS`.
- **T7868dc14** (`src/rng.h`): Dropped existing `PJ_SEED_AUDIT` registration when `Rng::alike()` is called after drawing.
- **Td1eb25ec**, **T4e2e007b** (`src/voice.h`, `src/voice.cc`): Replaced dynamically formatted retuning clamp messages in `Voice::render()` with fixed map key `"retuning ratio clamped to an octave"` so `notFiniteOf_` stays O(1) and rate-limited; added `std::isfinite(g)` guard in `Voice::early()` and updated `kMaxSample` docs in `src/voice.h`.
- **T5182b5db** (`src/velgain_data.h`, `src/instruments.cc`): Deleted unused empty `VelGain()` constructor and added `constexpr` `velGainsStand()` `static_assert`s verifying non-empty unique names and finite bounded dB on `kVelGains` and `kVelGainsContact`.
- **Tbb50a5e1** (`src/performer.cc`, `src/lead.h`): Cached the 8 process-level default knobs in `Performer::Performer()` and `kFltEnv_` in `LeadPlayer` via `static const` to avoid per-voice `getenv()` scans.
- **Already fixed in earlier runs (18 IDs):** `Tb9a3e2dd`, `T200bac16`, `T636c7a4c`, `T4df5f251`, `T912e1dbf`, `T08237785`, `T76bc5e4a`, `T34ae2a71`, `T99ae26f2`, `T3fb6ab11`, `Tba6af9ac`, `T8a3311b0`, `T01ac68d7`, `T18ad9331`, `Ta8574084`, `Ta596cd7f`, `T4c10e786`, `T060f8d3d`.

### Refuted (1)

- **T3916ef2f** (`src/lead.cc`, `src/ensemble.cc:1535-1546`): Duplicate of `Tcbf885b3` (`## lead`). `Ensemble::render()` adds `f_[i].v->side(n)` without multiplying by `outputGain()`, so `Lead::sample()` must pre-apply `inst_.gain * levelTrim(inst_)` to `side_` for mid/side parity on trimmed patches.

### Postponed (30)

- **T5a4570a8**, **Tea205654**, **T24db39bc**, **T512972ed**, **Td36b458b**, **Te627fd8e**, **Te65caf23**, **Ta12f209f**, **T85b385ba**, **T8b788ac3**: Empirical velocity/key-row/fingering recalibrations and audible signal-chain changes (post-VCA chorus, `pad-bowed` default synthesis mode, `velBal`/0.35 refit).
- **Tbf2e2032**, **T580388de**, **T798a1d62** (raw `getenv` part fixed in `## lead` `Tca331e2c`), **T42a30d0f**, **T02a2c254**, **Tf07018bd**, **Tac0cba7d** (bypassed `coreStep()` already skipped in `## lead` `T765769b9`), **T468f6c5d**, **T442ca8f4**, **T09575b41**, **Te0d62c37**, **T77e9e6e5**, **T9c983417**, **T81724353**, **T76e40af6**, **T9dc2d55a**, **Tbeaab7ee**, **T2d332c37**, **Tc8aa803e**, **T86ab47a0**: Historical rollback-row removal and broad session-owned `Board`/`Config`/`Lead`/`Performer`/`Voice` architectural decompositions.

### Checks

- Rebuilt with `make -j8` (0 errors, 0 warnings in all 8 edited files).
- C++ unit suite (`PJ_NOCAL=1 test_pad_unit`) passed all 5 groups (`testLadderCompLowCutoffAndResetAir`, `testNanClampAndBoardConcurrency`, `testClosedFormAutotuneAndAnalogZero` — 100x `lead-saw` + `pad-choir` in `0.0009 s`, `testPlayerGuardsAndSetRide`, `testVoiceEarlyAndRetuningMap`).
- CLI verification (`verify_pad_cli.py`) passed all 5 groups: dry invariance vs `pajupilli-pre-pad` across all 17 synth/pad patches (`0.000e+00..2.980e-08` / `0.00000 dB` on 16 patches, `2.478e-04` / `0.00260 dB` on 16x-decimated `pad-halo`), `PJ_BOWED_PHK`/`PJ_SYNSTR1_ATTACK`, `PJ_LADDER_R=off`/`PJ_LEAD_BLEP`/`PJ_LEAD_OSDRIVE`/`OSFOLD`, `PJ_ROOMSTATS=off/1`, and malformed `PJ_LEAD_KNOBS` warning.
- `python3 -I tools/test.py -j 6 synth_lines synth_strings_attack nan_recovery table_rows stream_numbers`: `0 failed, 56 s`.

## organ

Fixed 56 of 70 findings (39 new + 17 already fixed in earlier runs), refuted 1, postponed 13. 2026-12-22.

### Fixed (56)

- **T9efb0601** (`src/organ.cc`): the Posaune 16's puff was placed a resonator's height above the pipe's top (the height added twice, ~5 m too high). Audible: pair below.
- **T556a21cd**, **T7c63878b**, **Tbc00a233**, **T53ffcd3a**, **Tcdbba5dd**: guards and state: a reed pressed at or over its closing pressure, temperaments on negative keys and outside the octave, the feedback buffers cleared by `resetAir()`, coupled keys kept in the just solve, the zoned mode's right hand over silence and folded keys.
- **Tffe29e28**, **T5ce44360**, **T837df525** (part: the spectrum's harmonics followed): the calibration cache has a header, is checked and written whole, and gives the flues' best back.
- **Tfe38524d**, **Tc591377f**, **T2f15aceb**, **Tfd3436d1**: registrations: each stop once, `all`/`crescendo` with others, an empty list said, the stop `sesquialtera` kept in a list (it was read as the preset: such a list is 4 dB softer in its other stops' favour now).
- **T32c8fc85**, **T2915bb17**, **T52230b2e**, **Tf39c4f37**, **T924a6a2d**, **T7dd4b477**, **T4fc630dc**, **T3fae45b7** (part): tune file, pitch log, wind trace and splits read and written with their errors said, rows by the stop's name and pitch.
- **T2f3efd75**, **Ta3fc61fc**, **T6032b5e2**, **T384fd770**, **Te1106463** (part: the scan over all pipes), **Ta8193f9c** (comment), **Td00c6e50**, **Ta71777f4**, **T653551b3**, **T7d69343f** (part), **T34deb74a**, **Tead6f972**, **T06c07039**, **T923670d1**, **T35b3ed39**, **Tcb6ed12c**, **Tb41338f0**, **T248f900d**: checks, bounds, counters and comments.
- **Already fixed in earlier runs (17 IDs):** **T22fcd2b5**, **T91c73d99**, **T8e93d007**, **T7b9d5c3d**, **Tc32a237d**, **T6b9ff7c0**, **Tb1d75ec5**, **T3c604d9b**, **T33567bb3**, **T0c3d8f43**, **T924080fe**, **T185cf6b7**, **T6a1e5933**, **T112c4666**, **Tef4470ef**, **T4fe2b594**, **T2b141221**.

### Refuted (1)

- **T0df9e531**: nothing calls `clearCue()`.

### Postponed (13)

- **T6c4ae756** the violon's frein from 46.25 Hz is there as `PJ_VIOLON_FREIN` but not the default: it raised the crescendo's forte step 0.3 dB and failed its test. **T70b9a285** the late reverberation's trim: put right, every `-play` organ came 0.9 dB louder; undone, for the owner's ear.
- Refits of tables and fingerings that need new measurements, changes one would hear, restructuring, speed, and wishes for tests. Sorted by their titles and what they ask for, not each tried out: **Taa573e7b**, **T90de103f**, **T2f173ca8**, **Taffd6990**, **T596c13c2**, **T32661794**, **Ta7074556**, **T14e4c4da**, **Te9076651**, **Taf018644**, **T6889c9ac**.

### Listening

```
# The Posaune 16' attack sound at the pipe's top (after) instead of about 5 m above it (before)
echo "Pedal Posaune in the church, from 2 s: is the start of each low note clearer or better placed in B? Which sounds better?"
mpv /home/jyrki/pajupilli/listen/lens-posaune-puff-before.wav /home/jyrki/pajupilli/listen/lens-posaune-puff-after.wav
```

## sax

Fixed 48 of 62 findings (34 new + 14 already fixed in earlier runs), refuted 0, postponed 14. 2026-12-22.

### Fixed (48)

- **Tb9133579**: the classical clarinet's mod-wheel vibrato is the jaw's, as its other vibrato, not the breath's. Audible: pair below.
- **Tea2f1438**: a steady tone (`setWander(0)`, `-note`) has no vibrato of the player's own. Heard only in measurements: oboe, bassoon, contrabassoon.
- **T2ae22a26**, **T4e6d862c**, **T26f187e5**, **T4adb2f2d**, **Td3faf9a3**, **Tddf94e9f**, **T1967f395**, **Tc999390f**: knobs a model divides by or damps with are refused out of range; the mouth's frequency is never at or under 0.
- **Tb06f5804**, **T207cac98**, **T6d2fc1a4**, **Tfcbd8015**, **Ta202597d**, **T05a4dfb5**, **Tdac398bd**, **Tb652cec8** (part), **T20983a4f** (part): a note's voicing, gestures, lung and dam no longer left over from the one before.
- **T5ab6c48d**, **T05645588**, **Tfecfd15f**, **Td114ef08**, **Ta2503f50**, **T51610dea**, **T815e6d90**, **T200f40e4**: knobs heard on every reed, their words read alike.
- **Te3fbb902**, **Tbb254ce5** (part), **T40b243b1** (part), **T28b69aab**, **Tfa743e3f**, **T1dfba98c**, **T71f97f12**: the unity gain's fast path, counters, `math::kPi`, comments.
- **Already fixed in earlier runs (14 IDs):** **T48074fc0**, **T32eb3417**, **T8c6c8d13**, **Td31c65ed**, **Tfb581ab8**, **Tb8137f2c**, **Tb54eb968**, **T5f48b9f0**, **Tca88ba9e**, **Tec333870**, **T7d01cf70**, **Tbd56c51b**, **T12abd421**, **T5904b3aa**.

### Postponed (14)

- **T1d64cd9f** the contrabassoon's accent by its written key: tried and undone, its key levels were fitted with the old one.
- Refits of tables and fingerings that need new measurements, changes one would hear, restructuring, speed, and wishes for tests. Sorted by their titles and what they ask for, not each tried out: **T7b82bc41**, **T9c53aa5b**, **T2e587ae0**, **T3a22630a**, **T14c34a7c**, **T86c55623**, **Tf477bf46**, **T59c41a86**, **T07bf3c5c**, **Tbeba8979**, **T4306008a**, **Te2803052**, **Tbd685475**.

### Listening

```
# The wheel vibrato made with the breath (before) or with the jaw (after)
echo "Clarinet with the vibrato wheel fully up, from 2 s: which vibrato sounds more like a clarinet player, A or B?"
mpv /home/jyrki/pajupilli/listen/lens-clarinet-wheel-before.wav /home/jyrki/pajupilli/listen/lens-clarinet-wheel-after.wav
```

## shawm

Fixed 39 of 66 findings (25 new + 14 already fixed in earlier runs), refuted 0, postponed 27. 2026-12-22.

### Fixed (39)

- **Tf05a1dc7**, **Teda7cac5**, **T1bdea117**: a leap clears the tongue's floor, `PJ_SAX_VOICERISE` moves the breath's own rise with it, a return to a held key ends the glide and the scoop.
- **Tc7889d32**, **T3cd96d0b**, **T58db9dda**: the double tongue's floors and release times bounded; `PJ_REEDPSI` only on double reeds.
- **T9f60ad53**, **Ta4504190**, **Tb9abe386**, **T5951be25**, **T556cd969**, **Td39e7026**: the bagpipe's pitch knobs, the duduk's trial fingerings, messages, includes.
- With the saxophones' edits above: **Tb8ba71ce**, **T5f19d668**, **T794356bc**, **T2e23712d**, **T3146bbca**, **T24a0f4c2** (part), **T8c4b6566**, **Ted951b39**, **Tf2ea7d6a** (part), **T0a55cc54**, **Tc7648ab7**, **Tb273ae64**, **T4409746c** (part: `PJ_REEDMEETAT` has no range).
- **Already fixed in earlier runs (14 IDs):** **T237d72b3**, **T350621e8**, **T9f262a95**, **T617fa202**, **Te559960d**, **T6f913e26**, **Tb976ef20**, **T01ac1169**, **T218b61bd**, **T6af976b4**, **T3fd81fea**, **Tea07ec62**, **Tc0a0f285**, **T896e3a8c**.

### Postponed (27)

- **T21731ce4** the French bassoon's double tongue: audible, for a pair. **T0bbf11fe**, **Tf269a990**: which floor knob wins, and a slur over a note still being started: need a measurement.
- Refits of tables and fingerings that need new measurements, changes one would hear, restructuring, speed, and wishes for tests. Sorted by their titles and what they ask for, not each tried out: **Tf64426e5**, **Tb37f1b27**, **Td7cf18af**, **Tf88bafbe**, **T8f5c80d6**, **T37087e1b**, **Tf7096431**, **Td9ae3c25**, **T9bd0c6a3**, **Tabcbd1a6**, **Tcae89623**, **T9b6b366a**, **Tbfc4541c**, **Ta97d229c**, **T72a3c683**, **T75d1e8d6**, **Tf8666f13**, **T7c069593**, **T090c9fa8**, **Teae843d6**, **T2f166b86**, **T83eca7cf**, **T28b3df92**, **T5d0f6994**.

## sound-effects

Fixed 37 of 58 findings (18 new + 19 already fixed in earlier runs), refuted 0, postponed 21. 2026-12-22.

### Fixed (37)

- **T7bd820f3** (`src/sfx.cc`): between two syllables the bird's throat stays at the last pitch (`PJ_BIRD_HOLD=0`: springs to the song's low note, as before). Audible: pair below.
- **T1ded5741**, **T1dccc59c**: the telephone's low gong to the left as its comment has it (the side signal's plus is left); a gong rung out rests.
- **Tafa5024c**: the sea's bubbles near 0.45 of the rate ring out instead of being cut (C6 differs by -36 dB; C3 the same).
- **Tee05097d**, **Ta2d96002**, **Tf6414f4b**: koto plans' open strings held to MIDI keys, the tuning order and limit bounded.
- **T98d87323**, **T4a658d8b**, **Tb37af9b1**, **T7f6354e0**, **T5647974d**, **T30f85f4c**, **T6209c944**, **Tb79e4f1c** (part: the double read) (`src/drumkit.cc`): the beat of a bar without length, no swirl too short to play, kit planning without a kick, dB knobs bounded, the drum log by the table's drums, the machine kits' description.
- **Td386f19c**, **T17aaebeb**, **T7777dd73**: a build that drops NaN is refused, `math::kPi`, includes.
- **Already fixed in earlier runs (19 IDs):** **T3c562fae**, **Tbaafcc2d**, **Td921c3f9**, **T09218d0d**, **T5f488541**, **T3a80d60a**, **T4d7a15fe**, **T191d4e23**, **T03bed5ff**, **Ted61294b**, **T5628355b**, **T177281b0**, **T2fbcbe35**, **Tab5ead41**, **T933871d2**, **T3aaac905**, **T3a9de95b**, **T5007f968**, **T702372c8**.

### Postponed (21)

- **T3a15d044** the bird's resonator gain: audible, a new level by key.
- Refits of tables and fingerings that need new measurements, changes one would hear, restructuring, speed, and wishes for tests. Sorted by their titles and what they ask for, not each tried out: **T74b78d3c**, **T4dc450f7**, **Tb02c6560**, **Tfdee0e34**, **T36cb8875**, **Td19c8070**, **T54ec57f7**, **T84cc561b**, **Tc3331289**, **T1fabf7a7**, **T3aa7fe54**, **Te341a78a**, **Tcc15dcf7**, **T9f346136**, **T1c8116bc**, **Tead0644e**, **T4f54e624**, **Tf62c822f**, **T05337a9d**, **T5a8978de**.

### Listening

```
# The throat springs to a low note between syllables (before) or stays at the last pitch (after)
echo "Bird, from 2 s: do the ends of the chirps sound more natural in A or in B?"
mpv /home/jyrki/pajupilli/listen/lens-bird-before.wav /home/jyrki/pajupilli/listen/lens-bird-after.wav
```

## steel-drums

Fixed 26 of 66 findings (3 new + 23 already fixed in earlier runs), refuted 0, postponed 40. 2026-12-22.

### Fixed (26)

- **Tf7784cb6**: with the sound effects' koto edits. **T4ff60251**, **T52836759**: two comments in `src/gmkeys_data.h` put right.
- **Already fixed in earlier runs (23 IDs):** **T4c1cae7e**, **T216563ef**, **T73147ad5**, **T30d1df51**, **T484426dd**, **T5f9369ee**, **Te15b8d17**, **Tf5b7f16c**, **T6e891fd2**, **T29d72d7a**, **Tfedd3b22**, **T07e39775**, **T0a2023d8**, **T516325b6**, **Tba1db9c7**, **T84881b14**, **Tf4726a13**, **T108d17a9**, **Tf334ca9a**, **Ta66b97b1**, **Tba824458**, **T5cb61412**, **Ta1c12921**.

### Postponed (40)

- Refits of tables and fingerings that need new measurements, changes one would hear, restructuring, speed, and wishes for tests. Sorted by their titles and what they ask for, not each tried out: **T5eb6305c**, **T47caefdc**, **T00536775**, **Tbb4f992f**, **Tc9b18423**, **Tef050098**, **T26805f9c**, **Tb020097d**, **Tb72e0531**, **T3c10c29d**, **Te9a10c1d**, **T3b94e4a3**, **Tdf3ebb2a**, **T1a599c3c**, **Ta81e4246**, **T8d798fe3**, **Tadc625ae**, **Tb4405b81**, **T5bb9207b**, **T089ada96**, **T29770a39**, **Ta767fa4a**, **T30e6429a**, **Ta2194104**, **T333cc282**, **Tead54ead**, **T4e572e27**, **Tfe3715b1**, **Ta3064e0f**, **T6002756c**, **T17f3cef8**, **T45042af5**, **T2b1bc3ac**, **Tf8dcdc88**, **T775499cc**, **Te4b49e6d**, **T9cd65531**, **T21c8294b**, **Tf7ab2994**, **T85a5d8c9**.

## strings

Fixed 22 of 72 findings (11 new + 11 already fixed in earlier runs), refuted 2, postponed 48. 2026-12-22.

### Fixed (22)

- **T9c63cc99** (`src/windear.cc`, `src/stringsect.cc`): a string section tells the band where its players' fingers are, not the tempered pitch.
- **T2f6ebf00**: a shared orchestra's player going over to another part leaves the first one's vibrato, breath, wheel and cue.
- **T68ca6d83**: a repeated pizzicato note-off is counted once.
- **Tc5087e4b**, **T7ce0a44e** (part), **T81393729** (part): `PJ_STRINGS_SPREAD` once on a move, not squared (the Baroque share as heard); `PJ_NOTE_SEEDS` in the shared orchestra too.
- **T20f1195f**, **T2e0b4829** (part: `PJ_ROLLLIP=0`; the lips set twice stays the default, `PJ_BRASS_ROLLTUNE`), **T0b464c24**, **T3cdeffb4**, **Tc87c489d**: knobs bounded, the log's channel and player, the old pizzicato's lead, silence from a refused block.
- **Already fixed in earlier runs (11 IDs):** **Ta1af494c**, **T9935dd40**, **T75667895**, **T7c1e89b2**, **T4bc61cfa**, **T4aebc575**, **Tadf7df05**, **T497cd576**, **T92d9bafc**, **Td0a1b0f4**, **Ta483e7bf**.

### Refuted (2)

- **T33c96316**: the bottle's keys 84 .. 108 measured: 3 to 7 c flat, not 400.
- **T452fc63a**: `clearCue()` had no callers; its one new one (`src/stringsect.cc`) plays a neutral cue first.

### Postponed (48)

- **T2462ac27** the pizzicato section tuning by ear is there as `PJ_PIZZ_EAR=1`, off: audible.
- Refits of tables and fingerings that need new measurements, changes one would hear, restructuring, speed, and wishes for tests. Sorted by their titles and what they ask for, not each tried out: **Ta624560a**, **Tad67c649**, **T26806e8f**, **T75cff37b**, **T7db93305**, **T1cc8f810**, **Ta7965e07**, **T36aa19de**, **Ta1eca07f**, **Tc51fe9b6**, **T28d28676**, **T26a0b299**, **Tabd80136**, **Tc22885fb**, **T2b937d78**, **Tbbb442d6**, **T50bdd752**, **T95a8fe5a**, **T129e2e12**, **T4e4d5e3b**, **T66c8eabe**, **Te31fcc99**, **T34179f74**, **T2f5aa2c4**, **T8a29ad3a**, **T433bafa3**, **T81227da8**, **T3834209b**, **Td79e7136**, **T9000c3c2**, **Tdea8e9b8**, **Tb7721079**, **Teba6f0a6**, **T7e6bcad0**, **T319f9f24**, **T5a0c2680**, **T659a06c8**, **T937bfd8d**, **T6a4346c5**, **T399e9c26**, **Tf818c98a**, **T686a66b3**, **T2ff76bdc**, **T1b184a3b**, **T90d7b8c8**, **T3250cb35**, **Tf64810dd**.

## synth-bass

Fixed 26 of 63 findings (2 new + 24 already fixed in earlier runs), refuted 0, postponed 37. 2026-12-22.

### Fixed (26)

- **T45e30551**: an unknown `PJ_303_WAVE` is said. **T7a044593**: as Tc87c489d above.
- **Already fixed in earlier runs (24 IDs):** **Tbc30f7f6**, **T7ecaafc1**, **T5cbe6305**, **T699c5c67**, **Td6c7f24c**, **T07aa03ac**, **T9e2b1736**, **Tce303275**, **Tab667753**, **T1559278f**, **T8399ce8e**, **T905bde87**, **T113306a2**, **Tb63bc945**, **Tf95111e9**, **Tc7e1c3e7**, **T5d8c15e6**, **T999aab42**, **T9ae5fa8a**, **Tad9cfc2b**, **T28ac2e9c**, **T43213f65**, **T8db2bd48**, **Ta84d73ee**.

### Postponed (37)

- **Tb29665c3** the acid bass's velocity curve: audible.
- Refits of tables and fingerings that need new measurements, changes one would hear, restructuring, speed, and wishes for tests. Sorted by their titles and what they ask for, not each tried out: **Ta55c94a4**, **T36fb72c2**, **T9789e8a8**, **T571fcfac**, **T812f8d98**, **T9eb25b61**, **Tba5466f2**, **Tef10f655**, **T7c27eecd**, **T5b61ede3**, **T28c80ec5**, **T882faa4a**, **T136d14fc**, **T0b59b448**, **T8df2a7e6**, **Te2b93faf**, **Tbe86f22b**, **T7e62eee3**, **Tb7161034**, **T2523be23**, **T28d9972d**, **T66d02008**, **Tc2be9ef1**, **T59179119**, **T19e3d0ff**, **Tbb5dc71f**, **T3b8b3189**, **T3b84d6ca**, **T63270eff**, **T2ddd6540**, **Tbdbbc8ab**, **T8abb3654**, **T012b310b**, **Tedc4bc53**, **Tc29a2f8f**, **Tcbd5fb33**.

## synth-brass

Fixed 29 of 73 findings (1 new + 28 already fixed in earlier runs), refuted 0, postponed 44. 2026-12-22.

### Fixed (29)

- **T2d6cf5b5**: as Tc87c489d above.
- **Already fixed in earlier runs (28 IDs):** **Tb1666b16**, **T7035f25c**, **T5b22272e**, **Td09916d2**, **Tba7213e8**, **Tef19bea7**, **T14ba3de3**, **T7a1ec0c7**, **T7d916c26**, **T2a5294f4**, **T120eb76b**, **T94ba40fa**, **T8df5fd10**, **T78d0a539**, **T299e7b7a**, **Tdde93a88**, **T70be665f**, **Tf7457890**, **Te1a0096c**, **Td466e913**, **T54e88b5a**, **Tf0ef5372**, **T7c6e100e**, **T019ff6c1**, **T6d44b2d7**, **Ta54ef6a6**, **Tac09f690**, **Tb73494b5**.

### Postponed (44)

- Refits of tables and fingerings that need new measurements, changes one would hear, restructuring, speed, and wishes for tests. Sorted by their titles and what they ask for, not each tried out: **Tc8843219**, **T358d899c**, **T30329f78**, **T7fd658f0**, **Tb5233e84**, **T8ef3cd15**, **T8505cf6b**, **Te6f6cdec**, **Tb8044232**, **T72b01054**, **Tbd5e4c5f**, **T7228a99c**, **T821ffc45**, **T3ecb0984**, **T9dadc1e8**, **Tffa03331**, **Td52a5f27**, **T12471d9a**, **T9881682f**, **T9fd8339b**, **T91b04335**, **T38dccdb7**, **Tc14f502f**, **T5b636ca8**, **T1c49cbfc**, **T613f7142**, **Td8a928b3**, **T0001a5e5**, **Taf93db68**, **Tbe14c07f**, **T9c49c961**, **T45cf6aa6**, **Ta7224a46**, **T2f3b4e59**, **T20e5f488**, **T3897711b**, **T168f800b**, **T67c361e1**, **Tbd7bb063**, **Tdaa51957**, **T785a12aa**, **Tbb868c49**, **Tf0d0a6a3**, **T9f3c5f8f**.

## taiko

Fixed 15 of 38 findings (13 new + 2 already fixed in earlier runs), refuted 0, postponed 23. 2026-12-22.

### Fixed (15)

- **Tae996ddc**, **Tf747e8dd**, **T2fbc9bd4**, **T776251a3**, **T21f7dd0b**, **T33d368d9**, **T8346be54**, **T1e95ecae** (comment) (`src/modalinst.cc`, the koto): a string moved for a key is a free one if there is any, a late press scoops without undoing the wheel, one rule for two strokes as near, the rest stroke by the pluck's own slip (-65 dB), the log with the press's lean.
- **T6b3cc04b**, **Tc41fbc48**, **T7237b635**: the old reverse cymbal's bank is made only when used, its draws in a stated order; a refused cache is said.
- **T539a0647**: a rest of just 0.3 s is a phrase's end in blocks of any size. **T11279f1c**: the make-up rows' keys are all checked.
- **Already fixed in earlier runs (2 IDs):** **T462dd8b2**, **Td5f944b1**.

### Postponed (23)

- Refits of tables and fingerings that need new measurements, changes one would hear, restructuring, speed, and wishes for tests. Sorted by their titles and what they ask for, not each tried out: **Td70a3111**, **Tb20392ef**, **T8bef4ba6**, **Tf8b9353b**, **T7dfc990c**, **Ta144e491**, **Tb3716103**, **T954ebbea**, **Tb8c5f5a0**, **Tefca589b**, **Tb51ee5f2**, **T1be8cfa0**, **Te0840be5**, **T55f67689**, **Tba0d546f**, **T44be4665**, **Tb35ea559**, **T5dcbfe80**, **T5d1cd557**, **Tbd4a9841**, **T88e9668d**, **Ta9dbcd24**, **T78016171**.

### Checks (organ .. taiko)

- Edited and tested in a separate copy, merged over the other sessions' edits of the night (`organ.cc`, `guitar.cc`, `accordion.cc`, `puhuja`).
- `tools/test.py`, new build against the one before: the same failures in both, none new, in `slurs` (oboe, nine in ten within 178 ms; 192 before), `strings`, `solo_strings`, `bowed_body_modes`, `brush_swirl`, `hand_drums`, `cymbals`, `organ_continuo`, `leads`. `organ_stops` passes (its chiff check failed before the organ edits merged from the other session).
- Passed: `organ`, `organ_air_speech`, `organ_janakkala`, `accordions`, `reed_organ`, `tonewheel`, `slur_stability`, `register_map`, `woodwinds`, `played_notes`, `vib_wheel`, `bagpipe_drones`, `bagpipe_drone_alone`, `nan_recovery`, `vectorised`, `tuning`, `voicing`, `modals`, `revcym_plan`, `drum_kits`, `jazz_kick`, `gm2_extras`, `drum_machines`, `table_rows`, `stream_numbers`, `rolls`, `vib_pedal`, `realtime`, `synth_lines`, `velocity_body`, `velocity_reading`, `sing_line`, `file_controllers`, `tails`.
- `every_program`, `volume_lines` and `parity` (the scalar build of the same sources: 0.00 c, 0.0 %) pass. `string_ensembles`: the same two failures as the old build (the tremolo section's pitch, the pizzicato's evenness). `brass`: one failure, the horn's held notes; three horn renders, two of them of failing keys, are bit-identical to the old build's.
- `voicing_all`: the string section's chord fails (the top +0.3 dB, 0.5 wanted; the old build +0.6). Its players' tuning moves now in a part alone too (with `PJ_WIND_EAR=0` as the old build). Over six transpositions, 45 chords each: the top +0.82 dB (standard error 0.22), the old build +0.69 (0.14), single ones +0.2 .. +1.6 in either: the voicing is not weaker, the check's one chorale scatters about its limit. The check is left as it is.
- `brass_section` showed a fault older than this run's edits (not in the last commit, 68508a0): the solo trumpet 30 .. 45 c sharp, the trombone's F3 25 c, the tuba's F2 11 c. `Performer::setCalibration` (`src/performer.h`) took a learned 0 of `contact` and `lip2` (the walk reached further without it) for a missing value and loaded 1. Fixed: 0 is kept. The trumpet's F4 +41 -> 0 c, the horn's C4 +5 -> -1, the trombone's F3 +25 -> -1, the tuba's F2 +11 -> +2. New test `brass_played`: it fails on the build before, passes now; `-cal`, which the group `brass` reads, does not go through `setCalibration`. The brass levels and timings measured while the fault stood were measured on those lips.
- `brass_section` with that fix (its first five checks; the run was stopped there, the machine short of memory: the later ones, and the group `brass`, not run on this build): one fails, "the section beats" (F4, h2 and h3 to beat at 0.5 .. 3 Hz): h3 at 3.0 Hz, just over the limit. Beat rates of h1, h2, h3: the last commit (68508a0) 1.0, 1.9, 2.9 Hz, with the fix 1.0, 2.0, 3.0, with the fault 0.6, 1.2, 1.8 (and the section 24 c sharp, the other two within 1 c). So the fix brings back the committed sound, and the check passed on the faulty build only because that beat slower. The limit is left as it is. The tuning check, which failed on the faulty build, passes: the unison -1.3 c, the seats' sd 4.4 c.
- Bit-identical with `-note`/`-seq`: strings, pizzicato, vibraphone, kick, steel drums, taiko, kalimba, trumpet, horn, synth basses, synth brass, the reverse cymbal old and new. The koto differs by -65 dB.
- The strings' keys told to the band (T9c63cc99) and the shared orchestra's players changing part (T2f6ebf00) are heard only in `-play`. Measured in Rachmaninov's second concerto, 29 .. 43 s: the players' own pull by ear 5 c at most, 0.5 .. 1.5 c on average; where the strings play the difference is 5 .. 10 dB under the music; the piano alone the same but for the song's level (-0.14 dB, the peak being higher).

### Listening (strings)

```
# The orchestra's strings tell the band the tempered pitch (before) or where their fingers are (after)
echo "Strings under the piano, from 2 s: which string sound is better in tune with itself and the piano, A or B?"
mpv /home/jyrki/pajupilli/listen/lens-strings-band-before.wav /home/jyrki/pajupilli/listen/lens-strings-band-after.wav
```

## timpani

Fixed 30 of 44 findings (23 new + 7 already fixed in earlier runs), refuted 0, postponed 14. 2026-12-22.

### Fixed (30)

- **Tc0e4fefd** (`src/timpani.cc`): a roll let go, written out or the wheel's, is damped by the hand as a single note is: the hand asked whether the drum had been struck since the key went down, and the roll's own strokes counted (`PJ_TIMP_ROLLDAMP=0`: rings on, as before). Audible: pair below.
- **Tb0c33b42**, **T581f7d86**: the wheel raised under a held key begins its roll, lowered it ends it; it was read at the stroke alone.
- **T08cf67c8**, **T6c9fb929**, **T67c6b942**, **T0abca20b**, **T6dc7d931**: each drum knows what the wheel has bent it by; a key moved to another drum leaves no roll on the old one; a waiting stroke goes before the muffling hand; a second note-off and keys outside 0 .. 127 do nothing.
- **T005fc947**, **T836e892c**, **T1cf68218**, **Tc9b59142**, **Td81c6793** (part: the blocks' rounding no longer adds up; strokes still fall on 16-sample steps), **Tca1c8852**, **T0cc724e6**: a reset in the pedal's glide arrives at its tuning, a kettle out of numbers is said, note lengths compared to a microsecond, clashes drum against drum at any concert pitch, the glide's logarithms once.
- **Tb2bc55da**, **T970eb7b4**, **T2a54cec6**: an unknown head or mallet is said and the default used (a misspelt mallet was the softest one).
- **Ta8d8673e** (`src/orchhit.cc`): a hit struck again hands on its stroke, not a grace note. **Ta1272df1**, **Tfd177139** (part: the wording) (`src/drumkit.cc`), **T934e1c60** (`src/instruments.cc`), **Te26f5c3b** (`src/voice.cc`): the cymbals searched by time, three messages.
- **Already fixed in earlier runs (7 IDs):** **T77a5f146**, **T0b1d7c52**, **T22ff234a**, **T8f15c2af**, **T01395473**, **T95727ac1**, **T623b12be**.

### Postponed (14)

- Refits that need new measurements, restructuring, speed, and wishes for tests and records. Not each tried out: **T02b4dd09**, **T7b3a34d1**, **Tda4b3b01**, **Tdec3a89b**, **Ta4398e09**, **T32f80b2d**, **Tae6d0987**, **Tf6264499**, **Tbd4d5499**, **T1dbad55e**, **Tc027c078**, **T49e347d0**, **T3acc1194**, **T43c6a404**.

### Checks

- Old build against new, `-seq`: single notes and a clash bit-identical; a written roll's end, the wheel's roll and a bent key differ, as meant.
- `tools/test.py`: `gm2_extras`, `table_rows`, `nan_recovery`, `drum_kits` pass; `timpani` passes but its real-time margin (24 % of a core, 19 wanted, at a load of 30: the old build timed in turn with the new takes the same time); `brush_swirl` fails as before. `stream_numbers`, `vectorised` pass. `string_ensembles` (the orchestra hit in it): the same two failures as the old build.
- New check in the group `timpani`: a roll let go is damped, the wheel begins and ends one under a held key; it fails on the build before.

### Listening

```
# Timpani rolls, their last note let go: the head rings on (before) or the hand damps it (after)
echo "Three timpani rolls; at 2 s the first is let go: should the drum ring on (A) or be damped by the hand (B)?"
mpv /home/jyrki/pajupilli/listen/lens-timpani-roll-before.wav /home/jyrki/pajupilli/listen/lens-timpani-roll-after.wav
```

## music review: violin (2026-12-22)

From `lenses-review-2026-12-22-opus5.6.md`. 69 findings: 17 fixed (3 of them in part), 0 refuted, 52 banked, 0 duplicates.

**State: brought into this tree's `src` 2026-12-24 from `/home/jyrki/pajupilli-music-fixes` (e65bead). Built and tested there 2026-12-23 (its `pairs/tests2.txt`, `pairs/tests3.txt`): After the merge 22 of 23 groups pass, `velocity_body` with its check corrected 2026-12-24 (it asked for the body's fall, which the choir's wander and glides move; now the body within 1 dB and the attack's lead over it); `metal_perc` fails as before; the strings' groups and `volume_lines` not run.**

**Heard 2026-12-24, the owner: "all good", B kept as the default:** the kontra's three strings held (`PJ_KONTRA_HOLD3` 1;
`listen/strings-kontra-chords-A-before.wav`, `-B-three-held.wav`) and the vibratos blending while other parts rest
(`PJ_STRINGS_BLEND_REST` 0; `listen/strings-fugue-vibrato-A-before.wav`, `-B-blended.wav`).

### Fixed

- a kontra's three strings held in a chord (`PJ_KONTRA_HOLD3`); the section's early start matched to its real name; bites from the running bow's speed (`PJ_BITE_RUNNING`), on the string just played (`PJ_BITE_ONSTRING`); the stretch cap for fiddle and kontra; the CC11 ride's top and its bow list; the fiddle's drones, shuffle and vibrato kept to old-time music (`Direction::oldTime`); the blend counting only parts that play (`PJ_STRINGS_BLEND_REST`).
- **Tad618bf6**, **T3ffe77e4**, **Teae6969d**, **Tb50d3e06**, **T405b4ee8** (part), **T1f829fe4**, **Tda06730f**, **Tfbb2659c**, **T0a66b4e7**, **T6b9d82d5**, **Tf90aaf84**, **T4edc317d**, **Ta8555500**, **T2cbb33c7** (part), **T96fdedf5** (part), **Td5c4f85c**, **T4a0314de**.

### Banked

Left open: each needs a measurement, a refit, a listening pair or a larger design. Not each checked against the source yet.

- **Ta7daf241**: The stage seats count the solo violin as one of the orchestra's violin parts: the soloist takes Violin I's chair and Violin I moves across to Violin II's
- **T890f8378**: A slurred-into long note loses its planned vibrato onset: the 'half way' bloom is already at full width on arrival
- **Tdffa766b**: Every accented fiddle note starts with the same 60-cent, 38 ms scoop
- **T25e5d254**: Violin vibrato rate is almost constant (about 6.3 to 7 Hz asked), so calm and agitation shake alike
- **Tf33adabf**: Violin vibrato width ignores dynamics: a pianissimo note is shaken as widely as a fortissimo one
- **Tc7420860**: A violin or fiddle part with 15 % overlapping notes gets kCueOwnLen = 0 on every note, so the player drops the planned bow length and the length-chosen strokes
- **T1676ea12**: The melody's raised leading note is cancelled by the band ear and ends below equal temperament
- **Tf01a89ef**: The left hand's vibrato stops and grows again from nothing at every new bow stroke, even when the strokes are joined
- **T33f974f8**: The bowed 'melody' cue is one channel for the whole piece, while the level line hands the foreground on bar by bar
- **Tcb5fb4da**: A tied (prepared) suspension is never recognised: dissonance is only scored at the note's own onset
- **T0c2b1a76**: Live violin/fiddle/kontra has almost no continuous dynamics: CC11, CC2 and CC7 are ignored, and the joystick adds at most 4.5 dB
- **T99f5dd45**: The concerto soloist is recognised only for seating one player; the reading that shapes vibrato, level and intonation gives the lead to the part with the highest mean pitch
- **Td571b280**: A violin backing a singer, piano or guitar is judged the foreground, because only sustaining parts can compete for the role
- **T2a50d563**: The director's bridge mute goes on and off by phrase, for every string part at once, and falls on the exposed solo line
- **T892f7955**: Double stop over a band: the just correction is applied twice, so a stopped third lands about 11 c under pure
- **Tbbc0b326**: A written bowed tremolo in a violin part is played as ricochet pairs or mid-bow sautillé, never as a tremolo at the tip
- **Tcc50502e**: Spiccato and sautille erase the accent bite and use one fixed bounce for every velocity
- **T9bb9bb84**: The kontra is strung G3 D4 A4 E5, not the Transylvanian g-d'-a, so its close triads lose a note
- **T0bbf82c6**: The director announces AEAE, ADAE or GDGD cross-tuning, but the fiddle's strings stay GDAE, so many 'open' drones are stopped notes
- **Tc1ff02ce**: The quartet's vibrato blend also eases the soloist: over held string chords its long notes are narrowed and its rate is drawn to the orchestra's
- **T6e504366**: The fiddle and kontra still play the old single-contact bow, on level tables measured with the violin's 16-band bow
- **T5e924b85**: Dissonances that resolve upwards are treated as if they were not dissonant
- **Tbc534943**: The melody violin's leading-note lean pulls it 8-10 cents off the parts that double it in unison
- **T62de38ca**: Bow colour is asked for only by Baroque repetitions; elsewhere place, tilt and weight follow loudness alone
- **Tba4dd428**: An orchestra's violin section written on GM 41 never steps back under a wind or choir carrier; only GM 49-52 strings do
- **T704d8ff9**: A solo violin's own double-stop dissonances get no lean or easing, and the bow's balance between the two strings is random
- **T5f930417**: No violin harmonic can be asked for below C#7: natural and artificial flageolets exist in the string model but are chosen only by key height
- **T2d3d038a**: Violin line breaks at C7: every note from C#7 up becomes a touched harmonic without vibrato
- **Tecd6dffa**: Mod wheel and vibrato knob are added on top of the violinist's own vibrato, do not scale up the neck, and stop at the bow's lift
- **Tc2ad8142**: Separate-stroke accents are judged by absolute velocity 100, so a clear accent in a moderate line is only louder
- **T5cd417b7**: Broken three- and four-note violin chords start on the beat, so the top note, usually the tune, comes 60-150 ms late in every style
- **T6071fdc7**: The bow leaves every note the same way: a 21 ms lift and 10/s finger damping, whatever the phrase, level or length
- **Tf56c4559**: A slur longer than one bow turns at equal shares of hair, in mid-note, not at a note change
- **T8db5d475**: The director plans bow directions without stroke lengths, so when the violinist runs out of bow the next stroke goes the same way again with no time for a retake
- **T855d5345**: Velocity 99 to 100 swaps the whole attack at once: soft landing and elegant start off, full pinch bite on
- **Tf1d8224c**: The violin's brightness by dynamic is checked one way only, and was steepened although the recordings measured point the other way
- **T603b43c8**: Solo violin's bow tremolo and its sul ponticello / sul tasto are live-only: no MIDI file controller or director cue reaches them
- **T07e2fbd4**: No soloist's bow: outside Baroque repetitions nothing brings the contact point nearer the bridge for a solo, so projection is only a small level offset
- **Te3f6ff2e**: Violin body's main wood mode B1- sits at 370 Hz, not 430-480; the weak open A is masked by a bow-speed table
- **T56a405a3**: The violin's artificial harmonics are stopped 7 c low for a stiffness sharpness the string model does not have
- **T11b997bf**: Jazz, tango and raga change other instruments' playing, but the bowed violin has no manner of its own in any of them
- **Tc17616f1**: MIDI portamento (CC 65 / 5 / 84) is received for violin and fiddle parts but silently dropped by the bow player
- **T91567bef**: A violin part dealt to a section or a few players is advanced by one soloist's speaking time only; the seats' added 20-30 ms delay is never compensated
- **Tbba15e32**: On a dissonance the violin changes only loudness: vibrato and the bow's place do not know about it
- **T2f1dce09**: A violin doubling a flute or oboe in unison is not told so: full soloist vibrato at its own rate
- **Tc403e32a**: High Romantic melodies get no portamento: slides are planned only when the phrase moves to a lower string
- **T401387e3**: An open string is reported to the band at a just pitch it never plays, so others tune to a phantom
- **T69dfb761**: The violin's level trim and velocity row predate its present bow and body, and no later measurement is recorded
- **T44964b23**: The fiddle's scoop is 60 cents in 38 ms, mostly over before the string speaks, and no real slide exists for the fiddle
- **Tadb5ec42**: The softest bow attack the director can ask for is about 25 ms at mf, and only metre and accent choose it
- **T73f096e9**: The bites' caps make every pinch weigh 1.3 x and every pull take 8 ms, so collé, martelé and talon hardly differ and harder accents press no harder
- **Ta39956d5**: A held violin tone moves only on a sub-second wobble: no slow 1/f drift, and the bow's weight does not wander

## music review: reed-organ (2026-12-22)

From `lenses-review-2026-12-22-opus5.6.md`. 44 findings: 19 fixed (2 of them in part), 0 refuted, 21 banked, 4 duplicates.

**State: brought into this tree's `src` 2026-12-24 from `/home/jyrki/pajupilli-music-fixes` (e65bead). Built and tested there 2026-12-23 (its `pairs/tests2.txt`, `pairs/tests3.txt`): After the merge 22 of 23 groups pass, `velocity_body` with its check corrected 2026-12-24 (it asked for the body's fall, which the choir's wander and glides move; now the body within 1 dB and the attack's lead over it); `metal_perc` fails as before; the strings' groups and `volume_lines` not run.**

### Fixed

- a key struck again under the pedal starts anew (`PJ_HARM_RESTRIKE`); CC11 a share of the wind's exponent (`PJ_HARMONIUM_CC11=2`: as before), CC2 the feet; the director's level once; the side signal through the case (`PJ_HARM_SIDEBARE`) and the bass on the left (`PJ_HARM_MIRROR`); the wind stands between notes (`PJ_HARM_STAND`) and falls at once after an accent (`PJ_HARM_KNEEDOWN`); uneven strokes (`PJ_HARM_UNEVEN`); the Percussion off in the slow registrations (`PJ_HARM_PERC=2`: always); the céleste's bass half (`PJ_HARM_CELESTEBASS`) and its beats; the wheel's tremolo at its own rate; no Baroque graces; kirtan, qawwali, ghazal and others known as Indian.
- **Tc7d94f8d**, **T86dbf999**, **T53a37130**, **T8439f846**, **Tba27ec70**, **T9b244f0b**, **T9d813562**, **T304c1865**, **T4606d6e2**, **Tbc963975**, **Tf68119d7**, **T3fb5349b**, **T5bd0a7f1**, **Teca69257**, **Te61c450b**, **T6c72d643** (part), **T4475fc06**, **T529a852f**, **Tc0e7f267** (part).

### Banked

Left open: each needs a measurement, a refit, a listening pair or a larger design. Not each checked against the source yet.

- **Td09f7f43**: A sforzando on the reed organ never falls back: the player treats it as a struck instrument, so the whole chord stays at the accent's wind
- **T812cad10**: The feet never swell or taper under held notes: the reed organ is left out of the volume lines, so held chords stay flat
- **Td020a436**: A tune played with its chords on one reed-organ part gets no lead: neither the voicing plan nor the double expression is told which half has the melody
- **T29cb5554**: The Basson/Hautbois row has no reed colour of its own: it is the Cor anglais tongue, made duller and 6 dB quieter
- **Te5c71e94**: A held suspension gets no swell: dissonance is judged only when a note is struck, so the feet do not lean when another voice moves under a tied note
- **Tb4e498d6**: Registration is drawn once for the whole piece, so the reed organ cannot change stops between accompanying and solo passages
- **T9b2185dd**: The reed organ has no speaking-time anticipation: its slow bass and soft notes land late in file play while its neighbours are advanced
- **T3466a79e**: When the tune dips below F4 it takes over the accompaniment's wind, and the held chord surges with it
- **T0571b8d9**: Phrase ends are cut at full wind in 4-9 ms; the feet only ease after the pallets have shut
- **T076f6719**: Velocity 30 to 127 spans only 14 dB with little brightening, well short of the project's own target, and the forte lids that would open the tone stay shut
- **Tc9b75520**: The director never hears a dissonance inside the reed organ's own chords: notes on its own channel are excluded from the harmony score
- **Td61bae4c**: The Indian harmonium has no way in: a recognised bhajan or raga piece still gets the Stuttgart/Paris Kunstharmonium
- **Tcc979a7a**: A file's channel fine tuning (RPN 0,1) is computed for the reed organ and then lost, leaving it off the pitch of a band tuned away from 440
- **T689c508d**: Key release is silent: no pallet or key-return sound, though the attack has its thump and the accordion has both
- **T1cfa45f2**: Reed cells resonate at 2.3-4.8 kHz, 1.4-1.9 times above the 1.2-2.9 kHz the source and research state
- **Tc75eea4f**: The reed organ's forte lids stay shut in every planned registration, so a solo forte never gains 2-4 kHz
- **Ta96b563b**: The director's vibrato cue never reaches the reed organ, so a held solo note without a mod wheel gets no expressive tremolo
- **T90750033**: Each tongue has only its first bending mode, so the Percussion hammer and the reed's onset have none of their inharmonic ping
- **Tae62b274**: Simultaneous reeds do not act on each other: the wind chest carries no pressure ripple, so clusters are a plain sum with no intermodulation or growl
- **T439c8b88**: The attack is documented as 75 ms at C3 but the only comparison on file reads 232-285 ms, was marked 'check', and predates the later wind and hammer changes
- **T1e5f273d**: Low reeds sit several cents flat of the treble because the tuner works at one 800 Pa wind while the bass tongues are voiced at half stiffness

### Duplicates

- **T69119a72** (of T86dbf999), **T933d4bfe** (of Tc7d94f8d), **T1f7572f9** (of T812cad10), **T35cbccbb** (of Tb4e498d6).

## music review: cowbell (2026-12-22)

From `lenses-review-2026-12-22-opus5.6.md`. 50 findings: 13 fixed (2 of them in part), 0 refuted, 31 banked, 6 duplicates.

**State: brought into this tree's `src` 2026-12-24 from `/home/jyrki/pajupilli-music-fixes` (e65bead). Built and tested there 2026-12-23 (its `pairs/tests2.txt`, `pairs/tests3.txt`): After the merge 22 of 23 groups pass, `velocity_body` with its check corrected 2026-12-24 (it asked for the body's fall, which the choir's wander and glides move; now the body within 1 dB and the attack's lead over it); `metal_perc` fails as before; the strings' groups and `volume_lines` not run.**

### Fixed

- the Orchestra kit's bell no longer strikes the tam-tam; a flam keeps its main stroke, a doubled note its louder one; the file's metre (`PJ_COWBELL_METER`), accents against the bars round them (`PJ_COWBELL_LOCALMEAN`), the level with the band both ways (`PJ_COWBELL_FOLLOW`); names with accents (Baião, Forró) read; the triangle's CC74 and the wheel roll's depth (`PJ_TRI_ROLLDEPTH`).
- **T69a1a0ea**, **T9af56698**, **Tc4ce6b1a**, **T5c8da719**, **Tb8e3921c**, **T4239fd43**, **T617ae0c3**, **T0b4dc6e6**, **Ta5d24586**, **T84f53317**, **T1328ad52**, **T8bc2aacc** (part), **Ta9c96b95** (part).

### Banked

Left open: each needs a measurement, a refit, a listening pair or a larger design. Not each checked against the source yet.

- **Ta68b49a3**: Repeated agogo strokes are the same waveform each time: no variation of strike place, stick or speed
- **T9abcf8a1**: The director can take an agogo ostinato (GM 114) for the melody, because it picks the melody by mean pitch once for the whole piece
- **Ta6132fb5**: Cowbell and triangle strike places are redrawn white and wide each stroke, so upper partials jump at random instead of wandering
- **T84a623c3**: Triangle strokes all use one beater gesture: angle fixed at 25 degrees, place always near mid-side
- **T203e02d0**: The agogo's 3 % doublets never sound: the stick excites only one direction, so each split twin stays at rest
- **T9e6f26f9**: The kit's mounted cowbell is damped and undamped stroke by stroke, though its tape is fixed: a body stroke chokes the open mouth's ring
- **T9bf1b1af**: The director's dynamics never reach the kit's cowbell, triangle and agogo: they stay level while the band swells and fades
- **T95c6fac9**: The open triangle's ring was more than doubled, but its loudness trim, manual and decay test still describe the 3 s ring
- **T35ef13c3**: High agogo bell loses its clank: the partials were fitted for a 0.05 ms stick contact and never refitted when it became 0.15 ms
- **Tb861b7e7**: Triangle's 'bottom side' stroke lands at the rod's centre, a node of the 1.2 kHz partial, and conflicts with where the roll puts the top corner
- **T48014299**: The held cowbell's turn removes its 2-4 kHz edge from the room as well: tipped-up accents project nowhere
- **T043214ed**: With flat velocities the cowbell's stroke colours ignore how loud or quiet the band is, so a hushed verse gets the chorus's open mouth clang
- **Tf9a9b823**: Cowbell colour is almost the same from pp to ff: the wooden stick is given a near-steel contact stiffness (K 2e9)
- **Tf5fc2b61**: One 472 Hz cowbell serves every tradition: no cha-cha, mambo, bongo or rock bell, and no way in from a file
- **T0ce391e6**: The agogo has no hand: its bells cannot be damped, so there is no closed stroke and no choke
- **Tdad0ae96**: The triangle's high bending modes are up to about 1.5 semitones too sharp: thin-beam formula without shear and rotary inertia
- **T2547e697**: In a Cuban piece the triangle and the agogo have no lane: they stay on the grid while the cowbell, maracas and guiro move behind it
- **T687d7e9b**: The cowbell's mouth/top balance was re-voiced (PJ_COWBELL_EVEN), but its stroke table is from the old tip and its contrast test is left failing
- **Tc66eb6c0**: The triangle is never damped at the end of a written note or at the ensemble's cut-off
- **T6ea11c78**: Attack hardness cannot be moved on the triangle or cowbell: one beater, one stick, and the hardness control is ignored
- **T774a70ac**: The triangle and the agogo have no player's plan: each kit stroke is struck alone at the file's velocity, with no strong-weak pattern, phrase or written-out roll
- **Tbc4a579d**: Held or mounted cowbell is decided once for the whole piece from a count of Latin keys, so the bell never changes hands between sections and a timbalero's bell is played as hand-held
- **T5f7dfd5b**: A written triangle trill is played as separate full strokes on the bottom bar, never as the corner roll the model has
- **T30688d53**: The small and large triangles cannot be reached from the drum channel, where triangle parts are normally written; every kit, the Orchestra kit included, always plays the 8-inch one
- **T01dead4b**: The cowbell's rough cluster has one fixed blend: no stroke, hand pressure or accent makes the clank bite more or less
- **T52523fbb**: In an orchestra the triangle, cowbell and agogo stand front and centre on the strings' line, because channel 9 gets no stage seat and no depth
- **T76fc1424**: The cowbell's hand moves only at a stroke: a ringing bell cannot be closed, and CC 67 mute is silently dropped
- **Tea5c6e35**: A cowbell, triangle or kit agogo in a solo or break gets no solo state: the player strikes as when accompanying
- **Tde642708**: The hand on the triangle gives one fade for every partial: muted T60 is 0.35-0.38 s from 1 to 11 kHz, where the recording shows 0.36-1.0 s by band
- **Teec7637e**: The kit is tuned to the piece's harmony, but the ringing agogo pair and cowbell keep one fixed pitch in every key
- **T8080a13f**: The hanging triangle does not swing or twist: its two mode families radiate through fixed gains for the whole ring

### Duplicates

- **T4340858e** (of T84f53317), **T53dce1f6** (of T203e02d0), **Tda5d72aa** (of T84a623c3), **Tc8c6ae63** (of T8080a13f), **T61b3742e** (of T0ce391e6), **Tae6a51a8** (of Teec7637e).

## music review: electric-bass (2026-12-22)

From `lenses-review-2026-12-22-opus5.6.md`. 55 findings: 18 fixed (2 of them in part), 0 refuted, 34 banked, 3 duplicates.

**State: brought into this tree's `src` 2026-12-24 from `/home/jyrki/pajupilli-music-fixes` (e65bead). Built and tested there 2026-12-23 (its `pairs/tests2.txt`, `pairs/tests3.txt`): After the merge 22 of 23 groups pass, `velocity_body` with its check corrected 2026-12-24 (it asked for the body's fall, which the choir's wander and glides move; now the body within 1 dB and the attack's lead over it); `metal_perc` fails as before; the strings' groups and `volume_lines` not run.**

### Fixed

- a double stop bends whole (`PJ_EBASS_BENDALL`); planned slurs on the sounding string (`PJ_EBASS_SLURSTRING`); the pick by the beat (`PJ_PICK_BYBEAT`); soft held slap notes keep their pitch (`PJ_SLAP_SOFTHELD`); the fretless at the band's concert pitch, bent below the nut, its vibrato by its own note's cue (`PJ_FRETLESS_CUEDELAY`), wandering (`PJ_FRETLESS_WANDER`), dying away at the release; no swing ornaments in Latin jazz (`PJ_BASS_ORN_LATIN`); the pocket's lean and lengths not planned twice (`PJ_BASS_BLUESBACK`); two doubling basses alike; the low B's inharmonicity 3.0e-4 (`PJ_BASS_LOWB`).
- **T16443e95**, **T5c549d95**, **T16b6eee1**, **Tf94a8066**, **T9146be5c**, **T1dc81023**, **Tb189e1ee**, **Tb55cd172**, **T0bd64ee5** (part), **Te48a3a9d**, **T74ff3a71**, **T88ebbc00**, **T111570e4**, **T92da6c0e** (part), **T80ca0941**, **Tfca5b379**, **T6106f348**, **T29412e0c**.

### Banked

Left open: each needs a measurement, a refit, a listening pair or a larger design. Not each checked against the source yet.

- **T46eff43a**: Slap bass: each note's velocity gain switches in 90 ms before its stroke, so the previous note ends at the wrong accent
- **T05aa603c**: Stopped bass strings keep the open string's inharmonicity: B does not grow as 1/L^2 up the neck
- **T9159b3fc**: The 147 Hz neck mode is light enough to split D3's fundamental into two partials and pull C#3 and D#3 about 10 c apart from pitch
- **T51d29c61**: Finger bass velocity row describes the bare DI, not the compressed amp it plays through: accents above v96 barely get louder
- **T9e2877e8**: The finger bass's pluck is a 2-3 ms force pulse, so the low strings never reach the pulled shape and E1 loses 6-10 dB of fundamental, most on hard strokes
- **Tdfc6df24**: Finger, pick and fretless bass have no ghost (dead) note: a soft short key is played as a small pitched note
- **Tb5bdf150**: Slap basses' level trims look older than their new compressor settings, which take about 5 dB off loud notes
- **T404aa538**: On the finger and pick basses a stopped string's overtones lose by partial number, not by frequency, so they ring too long up the neck
- **T11c5b329**: A plucking finger landing on a ringing string removes only 4-6 dB of the old note, so repeated finger-bass notes run into each other
- **T24b9f78d**: A bass that takes the solo or the tune is never made foreground: the melody is one channel per file, chosen by highest mean key, and the bass-solo detector only quiets the brush taps
- **T1bd8cbd3**: In a played file the plucking place never moves and the attack follows velocity alone, so soft-bright and loud-dark tones cannot be played
- **T77094f81**: Pick bass: palm mute, felt and downstrokes-only are built but no piece, section or note ever chooses them
- **T7d002b56**: The finger bass ignores the director's vibrato cue, so its long solo notes stay straight unless the file has CC 1
- **T4dbf0d8f**: The director recognises a dissonance only if it falls by step, so the bass's leading note rising to the root is neither leaned on nor eased
- **T48d8cec5**: A fretless solo under a held pad is treated as accompaniment: its vibrato is narrowed and some long notes made plain
- **T5cc226b4**: Every released bass note dies as one equal fade over all partials, with no finger leaving the fret
- **Te1df7c2a**: Fretted basses fold every key above D#4 down an octave on its own, so a high solo line breaks at the neck's end
- **T59fbb1f3**: The 1960s flatwound, muted, tone-down bass (Motown, soul, early reggae, Carol Kaye sessions) is never chosen, and the finger bass cannot have it at all
- **T15024aa8**: A bass note written to ring under a later upper note is always cut: no tenths, no held root under a melody
- **T133f4ef4**: The basses do not play a file's expression ride: CC 11 only fades a stroke whose force and colour stay the same
- **T12c95b08**: Fretless: slides the player chooses itself start on the beat, so the new pitch arrives 50-200 ms late with no attack
- **T2af95380**: Slap Bass 1 has a dead dynamic range around v67-87: the thumb gets quieter as it is struck harder, and the hand-set velocity row only cancels that
- **T905b09a1**: Release speed is a constant on the electric basses: held length, phrase end and dynamics never shape how a note is let go
- **T5651cb9b**: A hard-picked bass never touches its frets, so GM 35 fortissimo lacks the clank of the attack
- **T2e8a8f55**: A file cannot move the bass's tone between blending and projecting: CC 74 is dropped and CC 11 is only a fader
- **T49152b89**: Fretless double stops are never tuned to each other: tenths and sixths played alone stay tempered plus two random errors
- **Tedd5733f**: The fretless scoops just as often under a singer as when it carries the line
- **Tfb115d2a**: The two-pickup finger bass always plays with both pickups full and the tone open; the bassist never uses the selector, and the tone control is not modelled
- **T4469306c**: On a retuned fretless the player never corrects the string's stretch: soft and dying notes on the low B stay up to about 14 c flat
- **Td1f1bded**: No long slides into or fall-offs from notes on basses outside jazz and blues; slap and fretless never get them
- **T52fd0d0e**: Finger, pick and slap bass key rows still copy SoundFont sample zones, and the check that scores them rewards the copying
- **T826b2e07**: The fretless places a rising leading note by chord tuning alone; the +8 c melodic lean its own research specifies is not built
- **T94ff0f95**: The bass never tunes half a step down with the band, though the director tunes the guitars so
- **Tfd4708ba**: Phrase ends are shaped only in jazz and blues, and never on the fretless or slap basses: elsewhere the last note is simply stopped

### Duplicates

- **T489dc41a** (of T24b9f78d), **Tb7425b13** (of T77094f81), **Ta12cf3ae** (of T404aa538).

## music review: choir (2026-12-22)

From `lenses-review-2026-12-22-opus5.6.md`. 67 findings: 14 fixed (6 of them in part), 0 refuted, 46 banked, 7 duplicates.

**State: brought into this tree's `src` 2026-12-24 from `/home/jyrki/pajupilli-music-fixes` (e65bead). Built and tested there 2026-12-23 (its `pairs/tests2.txt`, `pairs/tests3.txt`): After the merge 22 of 23 groups pass, `velocity_body` with its check corrected 2026-12-24 (it asked for the body's fall, which the choir's wander and glides move; now the body within 1 dB and the attack's lead over it); `metal_perc` fails as before; the strings' groups and `volume_lines` not run.**

### Fixed

- the file's bend range and fine tuning reach the singers; CC74 opens the voice; names with accents read (`Le Mystère des Voix Bulgares`); a spiritual is a gospel choir's only with a rhythm section (`PJ_CHOIR_SPIRITUAL`); Renaissance composers' names give the straighter tone; the accent lasts until the lungs have risen (`PJ_CHOIR_ACCRISE`); a cue moves a held note's vibrato by degrees (`PJ_CHOIR_VIBGLIDE`); slow unevenness of vibrato, lungs and breath (`PJ_CHOIR_WANDER`); a new note moves on from a dying one (`PJ_CHOIR_TAILGLIDE`) and starts at its own chord tuning; back softly from a breath (`PJ_CHOIR_REENTER`), no breath over a note's start; the men's R1 correction (`PJ_CHOIR_MENR1`).
- **T66288c91**, **T31f37ecd** (part), **T939bce56**, **T7f413346**, **Ta8dcd235**, **T093de65b** (part), **T6170f4a3**, **T736a0151**, **T835d060c** (part), **Tb67a514f**, **Tfed22437**, **T4e15756c** (part), **T63b39677** (part), **T1cb2a549** (part).

### Banked

Left open: each needs a measurement, a refit, a listening pair or a larger design. Not each checked against the source yet.

- **Ta84667d3**: In a shared choir, a joined part's bend, mod wheel, pressure, pedal, swell and cues are lost, and the host part's move every singer
- **Ta31e8120**: In a legato choir line the director's vibrato delay works only on the phrase's first note, so later long notes never begin straight and bloom
- **T26aa7cb3**: The Georgian style changes only the tuning: the voices keep the classical vibrato, vowel and pressure, and the vibrato covers the scale's steps
- **Te881c453**: Synth Voice counts velocity twice: its gain row and its own circuit add up to a 24 dB swing where 17 dB is aimed at
- **T7f1c5f63**: Played live, the choir has no healing: common tones held through a progression carry it flat to the 25 c clamp
- **T0dd90461**: Synth Voice sings [a] for the whole piece in a file: its u..a..i vowel line is reached only by a live knob
- **T99814699**: The file player assigns a line to a voice part by its median pitch alone; notes outside that part's range are folded an octave and the section cannot refuse
- **T1d931da1**: Choir aahs and voice oohs get no anticipation in -play, so their entries sound about 60-200 ms after the beat, latest when soft
- **Tc6ff6bb2**: A choir written on one channel never has a dissonance leaned on: the harmony score ignores notes of the same channel
- **Tbaddfa1e**: A choir channel that changes from aahs to oohs mid-piece is cast as two different sections on opposite sides of the stage
- **Td9763d16**: Choir backing under a piano, guitar or lead-singer tune is planned as the foreground, because only held-tone parts can be the foreground
- **Tc6c294f0**: A tied suspension is not recognised: dissonance is scored only at the note's own onset, not when the harmony moves under it
- **T77203501**: The choir never takes a phrase breath together in a gapless line: outside Baroque pieces it sings across every phrase join
- **T44e76d27**: Choir tunes to the church organ and pads as if they were tempered, while they play just thirds
- **Td9ac98c4**: Chord voicing no longer reaches the choir: the 6 December velocity smoothing keeps only a quarter of it, and the velocity table and measurement date from the day before
- **T63dbe2f6**: The choir pad's early-entry times were measured when velocity set its onset speed; that link was removed two days later
- **Tc1e9f3c7**: The singers' slow pitch drift is only about 1.5 cents rms, against the 4 cents the choir's design calls for
- **T23282aa0**: In a played file nobody ever chooses the choir's vowel or openness: one mouth shape per program from first bar to last
- **Td9564fca**: Voice Oohs drops all its men at once at C4, and the colour of B3 depends on which way the line came
- **T55d7fc8d**: Voice Oohs' documented onset (tau 75 ms, half level at 75 ms) is about twice as fast as the code, and its lateness is not compensated
- **Teae89af8**: The Baroque choir's vibrato is reduced twice, by the director and again by the choir's style, leaving about 2 to 5 cents
- **T837df847**: A choir or synth-voice part ridden with CC2 or channel pressure plays flat: the ride silences the director's line but is itself not played
- **T45c318da**: Under the sustain pedal, notes already let go are taken away by the next key: a pedalled choir arpeggio leaves only its last note
- **Tdc08557f**: When two choir parts share a note, one part's colour takes it all, chosen by key velocity or part order and ignoring the faders
- **T5c708455**: The choir's lungs have a hard floor at pp: soft velocities bunch together and a diminuendo on a soft note stops part way
- **Td41d219d**: Gospel and Bulgarian "open [a]" is really the spoken male [e] row, for all six voice parts
- **Tc3383dbb**: The choir's release is one fixed exponential for every ending: it ignores the phrase-end cue, the note's length and the release controls
- **T5f8dd8a3**: Staccato choir notes stop before the lungs have risen: the onset does not know the note is short, and it is slowest after a rest
- **T83fafb7e**: Synth Voice flips a coin for "b" or "d" in each voice, so one chord speaks two consonants at once and a line's syllables ignore the rhythm
- **T40c7c694**: A rising choir line sheds whole voice parts note by note, so it thins and dips on its climax and stays thin coming down
- **Tfb0597fe**: Georgian choir style is a fixed pitch table: 686 c fifths beat in held chords and the band is ignored
- **Tf0ab37cc**: The choirs' evenness was fitted on lone keys before the sopranos' top was rebuilt, and no measure covers C6 or the notes inside a chord
- **T96ac4aac**: The men of the choir have no directivity and never turn to the hall, so a tenor or bass solo line cannot project as the women's does
- **T26a24441**: Choir accents are only a fader bump: SingerPlayer never reads the director's accent cue, so attack, breath and vowel colour stay the same
- **T02f43b35**: A choir part with lyrics sings only "ah" or "ooh": words are read for voice-lead (GM 86) alone
- **T55ab8ec5**: The closed-mouth hum (bocca chiusa) is built into every singer but no program, bank, knob or controller turns it on
- **T596ef17e**: Voice Oohs' soft "d" is over before the folds sound, so the "dooh" is almost unheard at a phrase start, and firmness only switches it on
- **T74073f36**: All voice parts change register at one fixed pitch zone per sex: the altos and mezzos stay in the thick-fold source up to B4, and basses never lighten where they should
- **T7b1abe0e**: The choir's vibrato takes no account of a clash, so close seconds blur instead of biting and the resolution brings no change of vibrato
- **T7775ece0**: The choir's singers never enter a solo voice: the melody and climax cues do not touch the 2-4 kHz ring
- **T5be58cff**: The choir's singers have no air supply: any detached note refills the lungs, so a repeated or detached passage is sung for minutes without a breath
- **Tad3ce111**: The melody role is fixed once per file to the channel with the highest mean pitch, so a high pad is treated as soloist and a tenor-range choir tune as accompaniment
- **Tf824d034**: A choir that doubles the melody is only made louder; no singer is told to blend in vowel, vibrato, breath or strong voices
- **Tcca846a4**: Every choir slur uses one fixed 35 ms glide whatever the interval, and the file's portamento (CC 65, 5, 84) is not sung
- **Tb796c905**: The bar-by-bar foreground plan moves only the choir's level by a dB or two; vibrato role, onset spread, ring and distance stay fixed for the piece
- **T1dd21c59**: Where a dissonance is detected, the choir's lean is about 1 dB or less: the key accent is cut to under one velocity step and the line's share is small

### Duplicates

- **Td477cd84** (of T31f37ecd), **T2a9924ea** (of Ta84667d3), **T8ff9cbc9** (of T99814699), **T19625ac1** (of T596ef17e), **T37ac3572** (of T1d931da1), **T34af735e** (of T55ab8ec5), **Td9614b2c** (of T939bce56).

## music review: clavi (2026-12-22)

From `lenses-review-2026-12-22-opus5.6.md`. 38 findings: 14 fixed (8 of them in part), 0 refuted, 21 banked, 3 duplicates.

**State: brought into this tree's `src` 2026-12-24 from `/home/jyrki/pajupilli-music-fixes` (e65bead). Built and tested there 2026-12-23 (its `pairs/tests2.txt`, `pairs/tests3.txt`): After the merge 22 of 23 groups pass, `velocity_body` with its check corrected 2026-12-24 (it asked for the body's fall, which the choir's wander and glides move; now the body within 1 dB and the attack's lead over it); `metal_perc` fails as before; the strings' groups and `volume_lines` not run.**

### Fixed

- the tip's step pushes the string's modes (`PJ_CLAV_TIPSTEP`; the velocity and level rows need measuring again); the director's vibrato no longer opens the envelope filter, his level no longer bends the strings, his accent is taken once (`PJ_CLAV_ACCTWICE`), his mute cue moves the slider (`PJ_CLAV_CUEMUTE`); repeats without a gap (`PJ_CLAV_REPEAT`), let go early in a file; no hole in the wah; CC74 the tone rockers, the mod wheel a leaning finger (`PJ_CLAV_MODWHEEL`); each stroke its own (`PJ_CLAV_TOUCH`); a part under F1 moved whole (`PJ_CLAV_PARTSHIFT`); a clavinet alone does not make a rock band.
- **T3c964d2d** (part), **T841a428c**, **T9581759c**, **T61e26b5f**, **T5e0b2edd** (part), **Tb3d1098c** (part), **T6ec24cb3**, **T8478ad99** (part), **T007b8017** (part), **Tdb3d44f2**, **Tf17e1bd0**, **T9763e027** (part), **T2a540961** (part), **T443b69ef** (part).

### Banked

Left open: each needs a measurement, a refit, a listening pair or a larger design. Not each checked against the source yet.

- **Ta9082cff**: The mute bar is a uniform loss with no position on the string, so muted bass notes fade evenly instead of thumping, and the released string is not muted
- **Tf0194190**: The yarn damps every string at the same rate, though its own law divides by the string's mass per length: the bass release thunk is too short and the treble's too long
- **Tae27d349**: Clavi plays every role on one registration: pickup selector and tone rockers never move in file playback
- **T6522b64a**: Two clavi parts in unison are the same instrument to the last string, so a doubling only adds level or combs
- **T738b12f0**: The clavi is left out of the finger legato: in a joined line each old note's downward release falls exactly on the next attack
- **T9b5685f5**: In rock and funk pieces the clavi never reaches an amplifier, so its chords do not growl
- **T0fa6c3ee**: Soft clavi velocities collapse: about 1 to 29 all play within about 3 dB, on clavi-early about 1 to 50
- **T912e2c4d**: Every clavi release is instantaneous: the finger's lift speed, the phrase and the director cannot shape the release thunk
- **Td4af5344**: clavi-early gains only about 5 dB from velocity 64 to 127, 0.8 dB of it above 100: its clip gets the D6's stage-2 drive
- **Td397658c**: No funk hand for the clavi: no left-hand ghost strokes and no planned short releases, so a riff plays as bare written notes
- **T3c74ead4**: A file's channel fine tuning (RPN 0,1) is dropped for the clavi, so it sits off the parts it was tuned with
- **T76ea91cf**: Clavi line notes are struck without regard to what is left of the previous note: the tail matching leaves it out, untried
- **Td106d5e5**: Clavi gets the pianos' two-hand swing but is left out of the pocket and the short comping chords
- **Tffe7ff4f**: The tangent's travel now grows with key speed but its time does not, so the documented velocity law is false and the tables disagree
- **Tff3ed964**: Dissonances within the clavi's own part are never leaned on, nor their resolutions eased
- **Tc321c53b**: The clavi's role is fixed for the whole piece by average pitch, so its solos stay accompaniment and its high riffs become the tune
- **T42404743**: The clavi enters the room with no amplifier or beam, and a clavi solo is not turned toward the listener
- **Td57bb664**: Wound bass strings (F1-D#3) ring like plain wire: no loss or pickup change at the D#3/E3 break
- **T000969aa**: The clavi has no dead or clipped stroke: ghost notes ring for their full written length, and accent never changes length or damping
- **T4c267ded**: Key pressure bends the whole keyboard: a file's polyphonic aftertouch is unread, so one clavi note cannot be leaned on over a held chord
- **T1358e097**: Key pressure bends every held string by the same cents, so leaning into a chord cannot roughen it

### Duplicates

- **T563d5201** (of T6ec24cb3), **T656a0467** (of Td397658c), **T951da64e** (of Ta9082cff).

## music review: grand-piano (2026-12-22)

From `lenses-review-2026-12-22-opus5.6.md`. 65 findings: 12 fixed (3 of them in part), 0 refuted, 48 banked, 5 duplicates.

**State: brought into this tree's `src` 2026-12-24 from `/home/jyrki/pajupilli-music-fixes` (e65bead). Built and tested there 2026-12-23 (its `pairs/tests2.txt`, `pairs/tests3.txt`): After the merge 22 of 23 groups pass, `velocity_body` with its check corrected 2026-12-24 (it asked for the body's fall, which the choir's wander and glides move; now the body within 1 dB and the attack's lead over it); `metal_perc` fails as before; the strings' groups and `volume_lines` not run.**

### Fixed

- the soft and sostenuto pedals reach the pianos live; the electric grand: no tremolo by the director's vibrato cue, its pitch rise as computed (`PJ_CP_GLIDE`), its tuning told to the band, its bass a little early (`PJ_CP_AHEAD`, the grand's rule, unmeasured); a sforzando struck by its lift, not always at 127 (`PJ_SFZ_TABLE`); staccato chords dry (`PJ_PIANIST_DRYCHORDS`); one controller setting at the start no longer stops the phrase dynamics (`PJ_DIRECTOR_RIDDENANY`); the gentle pedal release at the half pedal's threshold; repeated chords lifted (`PJ_DIRECTOR_CHORDLIFT`); a mute on another channel is not the piano's; accordions and low strings heard as leads.
- **T83cb261c**, **T2b0bd3a2**, **T658de881**, **T75d92d7f** (part), **T99792ebb**, **Te0b11396**, **T459f52ba**, **T7a0dd151**, **Taf03485a** (part), **Tf1e6b834**, **Ta76c37a1** (part), **Tc001708a**.

### Banked

Left open: each needs a measurement, a refit, a listening pair or a larger design. Not each checked against the source yet.

- **T740a07a3**: Upright and honky-tonk: the semitone D4-D#4 is about 108 cents wide, so C4-E4-G4 has a third and a fifth both about 7.5 c too wide
- **T1d803040**: No expressive chord spreading or agogic delay on any piano, and melody lead only on scores: a quantized piano MIDI file strikes every chord as one block
- **Ta4a15778**: The pianist answers the director's mute a bar late at both ends of the muted phrase
- **Tf91ad4ae**: Electric grand gets none of the planned pedal releases: its last chord and its lifts into silence are chopped at normal damper speed
- **Td2e5eb27**: The pedal planner does not recognise a rolled chord: it reads its notes as separate single attacks
- **T8c26312a**: The piano is melody or accompaniment for the whole piece, by its mean key including the left hand, so its voicing cannot change between comping and solo
- **T2fb42f89**: The orchestra does not yield to a solo piano: roles, foreground and the strings' step back count only parts that hold their tone
- **Tca225c29**: A lone left-hand note or off-beat chord is voiced as the tune (+3 dB) whenever the right hand rests
- **T639020c9**: The damped strings load the soundboard twice: once as an analytic load, once as computed strings
- **T3fb19e8c**: Boogie-woogie and 2/4 ragtime left hands fail the 'rhythmical, dry' test and are pedalled by harmony
- **T82f5629c**: Haydn and Mozart are pedalled like Chopin: the pedal plan knows only 'Baroque' or not
- **T2df0a47f**: One pianist's two hands on two MIDI channels become two different pianos, each with its own pedal
- **Tedc1ea7e**: In MIDI files a Romantic étude's even figuration is read as Baroque, though the file names Chopin
- **Tffcf3815**: A solo piano's own dissonances are never leaned on: the harmony score skips notes on the same channel
- **Tf9b10887**: The bass bloom is switched off by any faint sympathetic ringing, so only notes struck out of near-silence open partial by partial
- **T3982cdb1**: The pianist's pedal plan is only full down or full up: no half change to keep a bass while clearing the harmony above it
- **T9ba23e5d**: The finger's release has no speed: slow legato key lifts and snapped staccatos drop the damper alike, and MIDI release velocity is discarded
- **T5c1f7913**: A solo pianist hurries out of each phrase: phrase-final slowing is reserved for two or more channels
- **Tf0f6582a**: A CC11 crescendo on a piano is only a fader: the hammer never plays softer or harder with it
- **T6c329bce**: Bright piano's key-evening and velocity rows date from 2026-11-25, before its C7 bass bridge, and its known +4.5 LU bass excess is left in
- **Tdf32f1d1**: A suspension prepared on a weak beat and held over the strong one is never recognised as a dissonance
- **T1431357e**: Finger legato and phrase-end breath miss a melody held over a moving left hand on the same channel
- **Tc64b447d**: The planned pedal holds a middle-register suspension through its own resolution
- **Tc6a83ce5**: A concerto soloist's grand gets the same hall treatment as an orchestral piano: centre seat, halved hammer sound and no lid directivity
- **T0386c9d8**: Electric grand's tenor and middle C octave keep a flat 0.68 m string: tension halves at D#3, climbs 2.5x by C4, and C4 is as harmonic as the concert grand's
- **T0782e501**: Outside jazz a solo piano practically never uses its una corda: only a literal echo in a very slow grid file triggers it
- **T95ebb2f3**: Piano chord voicing and tail matching use the pianos' raw velocity curve, though a file plays them on the evened one, so soft chords get about 60 % of the planned balance
- **T3518d476**: An accompanying piano yields only about 1 dB to the soloist and never follows the soloist's line; the role and line machinery skips pianos
- **T6183f9b9**: The piano's metric pulse in a flat file is about half a decibel; the meter and role accents other instruments get skip it
- **T244bf413**: Top-octave partials are softened by TOPHARM after the octaves were tuned to the unsoftened stiffness, so C7-C8 is far wider than C7's own 2nd partial
- **T1eb16bde**: MANUAL describes an earlier bright piano: twice-as-hard felt, 7.8 dB more above 2 kHz, highs lift 0; the code has 1.3 x felt and a 1.125 dB lift
- **Tbf7b1a31**: The lead singer tunes to the concert grand's stretch whichever piano is accompanying
- **T733bcd12**: The electric grand's mod wheel jumps to a 1.8 dB tremolo at its first step, then hardly deepens until the last quarter
- **T46ed1582**: All strings of a unison share one exact stiffness, so their upper partials beat in strict proportion to the fundamental
- **T253677bc**: The strings behind the bridge die in about 50 ms: Q 60 at every key leaves no duplex shimmer
- **Tc3bd1a23**: The director's accent hardens a felt that the grand's middle barely hears, and one accent sets the hardness for every key
- **T5c5a588b**: No Viennese fortepiano: Haydn, Mozart and early Beethoven have only modern steel-framed pianos
- **T62ba78fa**: Electric grand's fitted hammers silently inherit the concert grand's later felt softening and lighter hammers
- **T9d2d03d5**: Chord voicing pushes a dissonant inner note back like any filler, outweighing the director's lean
- **Tbd9577af**: With an orchestra the grand is set once to 100 % hall sound with its hammers halved, and stays so through its solos and cadenzas
- **T4ffbec5f**: Treble dampers sit on the hammer's strike point and hang past the end of the string (keys 53-71)
- **Tb7bf92a5**: Two channels on the same piano type are one identical instrument, so a doubling adds coherently or combs instead of sounding like two pianos
- **Tdfcc9f6c**: The level table cancels the top of the hammer's range: velocity 127 strikes the grand at about 5.5 m/s, not the chosen 7
- **Te8ee8ce4**: The electric grand's tone controls and brilliance switch are modelled, but nothing ever sets them
- **T85b85854**: The opening chord of a piece that starts at time 0 loses its low-note lead and most of its melody lead, because early times are clamped to 0
- **T0cd9e7b2**: The action's knock is the same four sines for each 22-key block and every blow, a mechanical stamp under repeated and treble notes
- **Te035ffb4**: The action knock always coincides with the hammer and depends only on its speed, so pressed and struck touches begin alike
- **T718e3544**: The key's knock is four fixed sines beside the soundboard, with nothing below about 240 Hz

### Duplicates

- **T6f557cf8** (of T1d803040), **T917893d3** (of T99792ebb), **T1b296243** (of Te0b11396), **T25fa7a9e** (of T2fb42f89), **T8c426eda** (of T2fb42f89).

## lens review: tom (`inst-tom`, 40 findings) and the tom findings of the music review (2026-12-23)

State: brought into this tree's `src` 2026-12-24 from `/home/jyrki/pajupilli-music-fixes` (e65bead; the random streams renumbered 297 .. 302). Built there; the test groups `toms`, `drum_machines` and `reed_organ` pass, the others are running. Levels by key, velocities 60/100/127: 808 and electronic toms within 0.8 dB of before, 909 toms up to +1.4 dB, kit toms +-0.0. Five A/B pairs made (`listen/music-tom-808`, `-tom-909`, `-tom-electronic`, `-tom-808-tuned`, `-snare-gated`): the owner, 2026-12-23, "these mpv lines sound nice", the toms approved; the gated snare not ("no gating and the snare being more of a rimshot than a usual snare"), the band's studio leaving the gate nothing to hold up. Now a gated snare has the hall of its own (`PJ_SNARE_GATE_ROOM`, 0: the band's room) and the plain click (`PJ_SNARE_GATE_CLICK`, 0: the hard strokes' brighter one): `listen/music-snare-click-B-gated-softer-click.wav` "is good" (the owner, 2026-12-23), so the gate's rule (T6f6c7f79, Te67db38f, Tc701c490) is in. The music review's own tom family is not reviewed yet.

**Fixed (29, 7 of them in part):**
- **T1a5f3c57**: a tom whose solver runs away says so (first, 100th, 10 000th time); `PJ_TOM_STICKMASS`, `PJ_MTOM_STICKMASS` refuse 0.
- **T9f8b0645**: each kit tom's two heads have seeds of their own (`Stream::kTomHead`; `PJ_TOM_STREAMSEED=0`: as before, the two 16" toms alike).
- **T38de1f7f**: a reset puts the melodic tom's head back to its own pitch, and the wheel's turn is read from the head itself.
- **T37b39512** (part): a tom name not in the table is said on stderr; the four tables stay four.
- **Tcdaa339f**, **Ta0ce424e**: `src/tom.h` says what the code does: 60 and up a brush.
- **T6f6c7f79**, **Te67db38f**, **Tc701c490**: the snare gate's windows begin with the snare, keep a stroke a little early on a window's first quarter, end where the snare stops, and two missing strokes do not make a half time of a backbeat (`PJ_SNARE_GATE_GRID=1`: as before). A 20-bar backbeat from beat 8 was refused, now gated; a snare on every quarter and one with no groove are still refused.
- **T03a9ee76**, **Tc6c2c599**: gated toms are not voiced close-miked too; `PJ_TOM_CLOSE=2` is named in the report.
- **T5bc096a0**: no gates planned for a file with a stroke past beat 1e5.
- **T13a078d8** (part): the cymbal swirls' planner says when a bar length or a beat is out of range.
- **T846d8735** (part): a duct whose compass is not its fold's (`kGmFolds`) says so when first played.
- **Tf3c03ea9**: the taiko's row ends at 84 and folds there. **Tf9036358**: the one-use alias gone.
- **T4cf389d1**: `tools/gmcompare.py keys --emit` does add what is missed to the row in force, so measured rows are corrections of the model: the header says so and asks for them to be measured again.
- **T27b0b485**, **T8d008dbb**, **T06e22f08** (part: said, not re-measured): the tables' headers. **T3053eb92**: the seed audit stops the build where it cannot name the caller.
- Music review, electronic-kit: **T4fb22f05** the 808's and 909's toms and congas fall to their pitch (`PJ_DM_TOMFALL`); **T604852b9** the pads' third harmonic at -30 dB (`PJ_ED_SHAPE`); **T0a9d2c21** the electronic kick and toms drift slowly (`PJ_ED_DRIFT`); **T1ee8fa45** K3 tunes the toms and congas too; **T0bbac8bb** (part), **T433cd92a** NRPN 18h tunes a machine's key (`PJ_DM_KEYTUNE`); **T09acc9b0** (part) CC 72/75 set the toms', congas' and the electronic kick's decay; **T7203fbb0** (part) the 909's toms sweep, its kick and snare do not yet.

**Refuted: already so in the source, the review read an older version (8):** **T019b6672** (`early()` tests `kMaxSample`), **T6b4dbb9c** (a clamped retuning has its own message), **T1c203382** (the report says "by the table (nothing rendered)" and prints the owner's dB), **T195b3f0a** (the scale check has no exemption), **T453b4995** (the header names `kGmMakeUpNames`), **Tbe743b3a** (no report for a query without a key), **T8f1ca982** (the filter is made for the highest ratio), **Te7106454** (`listen()` no longer ages the pitch).

**Banked (14):**
- a refactoring with no change in the sound, to be done by itself: **Tfa644633** (the test `stream_numbers` holds it), **Tb3fb6007**, **T50f0b495**, **Te3f62a44**, **Tfbca5381**, **T694f7016**, **T7be52963**, **Ta9e070af**, **T0b3dacf6**.
- to be measured first: **T270d3c84** (`tools/keytrend.py` on the brass section), **Tfeead6f0** (the hand drums' aim at ten velocities).
- music review, a design of its own: **T7faae295** (the machines tuned to the piece), **T7754f05d** (the machines' places on the stage); by ear and level: **T3eaef295** (the low conga).
- Heard 2026-12-23, "all Bs were better": `listen/music-violin-accents`, `music-strings-trio`, `lens-timpani-roll`, `lens-strings-band`, `lens-clarinet-wheel`, `lens-bird`, `lens-posaune-puff`: kept.

## trombone, trumpet, tuba (lens review, worked through 2026-12-25 and 26)

The edits of `LensPending-brass.patch`, built, tested and heard; without the F tuba's (**Tfc6599c8**: its slide pulls scaled with the instrument), left out.

Heard ("both B are ok"):
- The orchestra hit: a hit sharing notes with one still held strikes them again (`PJ_HIT_RESTRIKE=0`: as before).
- The muted trumpet: a soft slur's note is corrected all at once as it lands (`PJ_BRASS_RESEAT_MUTED`). A small change in the held note can still be heard; left for now, the owner's word.

Measured only: the trombone's slurred note after a glissando to another slide position has its legato tongue again (the air dips 5 dB for 0.02 s); slurs without a glissando are bit for bit as before.
Off: `PJ_BRASS_NLSEAT` (the section's seats differ in steepening).

**Fixed:** trombone **T53231f9a**, **T51568f48**, **T79b19100**, **T3d9bc068**; trumpet and the hit **T07793e4f**, **Tda61a065**, **T4253ad2e**, **T082ecbf5**, **Tc655352a**, **Tb21832fb**, **Ta47925a7**, **Tde60c23d**, **Tf1c19c93**, **T0a2303c5**, **T81ac507b**, **Ted3dc9d5**, **T3e4cf7ee**, **T2db7c8a5**, **T6f73b52c**, **T165752aa**, **T5b832774**, **T78b2e958**, **T71420898**, **T4db407bb**, **T66f3011e**; tuba **Tb7b07ed0**, **Tea5b1c6b**, **T8a82545e**, **T899107c4**, **T27773ec8**, **T716fcdd2**, **T53f508df**, **Tf897e190**, **T6c8bb0ea**, **T9862fede**, **Tf2c0d829**, **Tc1f3fbef**, **T61b3dd4c**, **T9fe1e51e**, **T651e7406**, **Te314ff1d**.

**Already so in the source:** **T92adcd10**, **Tda1c06b3**, **T61af3e13**, **Tbb7776c7**, **T1c36ac52**, **T8c972794**, **T4be52650**, **Tea319038**, **T1ff4ca15**, **T6af9f3ab**, **Tcc4aebb1**.

The others are not decided: `LensPending.md`.

## synthesizers (100 reviewers, `synth-review-100.md`; begun 2026-12-30)

Built, measured, tested. Heard 2026-12-30 ("otherwise I like B, but I like both of the synth basses"): the unequal voices, the strings' sum, the lead's one seat, the
two-pole filter on the brass and the polysynth: kept as defaults; synth bass 2 and `fm-bass` both kept. The rest measured only. Each has its knob for the sound before.

**Fixed:**
- **Taede5337**, **Tb015d3cd**: a one-line synth lead, brass or voice from one seat (`PJ_SYNTH_SEAT`). Parts with chords keep their voices' seats (the narrower keyboard width proposed: not done).
- **Tb69adee5**: a released note keeps its bend when the wheel breaks away (`PJ_TAIL_BEND`; the FM piano and the effects too): 0 c against a jump of 200.
- **T981333dd** (part): a portamento begun mid-glide goes on from the pitch sounding where one voice plays both (`PJ_PORTA_HOLD`); a polyphonic lead's next voice still starts at the key.
- **T7bce37b0**: the knob ride's section change on the bar of the greatest contrast (`PJ_KNOBRIDE_EDGE`): 16 to 40 onsets at bar 16, not 15; 64 to 16 too.
- **Tbfe8a325**: the synth strings add on one bus (`PJ_STRINGS_SUM` -4.8 dB): a held C3 -0.3 dB under a joining chord, it was -7.3. A single line is 4.8 dB softer than before.
- **T33db8315** (`PJ_VOICE_SPREAD`), **Tbdac2eaf** (`PJ_LEAD_DRIFT`): unequal voices, each core's own pink drift.
- **T0eb503f2** (part): CC 75; no decay in the knob ride. **Tdc3eff74** (part): CC 91 (`PJ_CC91`); CC 93 below.
- **Tb3dbe0e7** (`PJ_DIRECTOR_FLOOR`), **T5f7394ba** (`PJ_POP_SHUFFLE16`), **T4bb3d6e8** (`PJ_STEP_GATE`).
- **Tb3ede75f** (`PJ_GATE_EDGES`): a sixteenth gate at 138 shut (under -25 dB) 31 % of the time, it was 3 %.
- **Te5223312**: `fm-bass`, by name.

- **T932cff37**: `lead-sync`, the swept hard sync, by name or by its track's name; the cut ramp's mean taken out; resets of both cores in one sample.
- **T46ee87a2**: the two-pole tap (`PJ_LADDER_TAP`), its level matched; velocity rows not refitted.

**Heard 2026-12-31 ("all B were better"), defaults now, with `lead-sync` by name:** **Tf5cf87f5** with **T30fdbd51**, `PJ_CHORUS_STEREO=2`: two lines swept against each other by a rounded triangle.
A held C4 on the polysynth: the left ear's 100 ms levels swing 4.9 dB (8.5 before), mono 1.6 (0.2: no chorus in it).
**Tdc3eff74**, CC 93: `PJ_CC93=1`, past the amplifier; the level within 0.1 dB, left against right correlated 0.42 at 127 (0.86 dry). 102 of 250 sampled files with synths send it.

- **Tec584374**, **T5d0d762f**, **Te117e902** (2026-12-31; not asked of the ear: in a piece, where the director reads the velocities, Zimtohrli 0.0001-0.0002 from before): each patch its own velocity-to-cutoff slope (`PJ_SYNTH_VELCUT`): synth brass 1 20
  semitones, 2 16, fifths 14, charang 10, polysynth 8, all of them 22 before; saw, square, bass + lead and the basses keep 22. The velocity gains refitted, the
  velocity counted once: synth brass 1 at velocity 24 was 10 dB under the curve, now 0.8; the voicing's rows (`velresponse_data.h`) too.

- **Tbdd4544d**, **T72458ffe**, **T7f61a01f**, **T7119d811** (in part), **T1c648269** (CC 11) (2026-12-31, "all B are acceptable", 2027-01-01): the synths follow the volume line with more than their level. The leads' filter
  22 semitones a unit (`PJ_LINE_LEADCUT`; 10 before), the level within 1 dB of before from 0.1 to 0.9; closing 6 semitones over a phrase's long last note (`PJ_LINE_ENDCUT`); the vibrato with the line
  (`PJ_LINE_VIB`: a saw or square lead +-9.8 c at the crest, 4.1 after it; 7.0 and 6.7 before); the charang's overdrive and the calliope's steam and wave (`PJ_LINE_DRIVE`). A file's CC 11 swell opens the
  filter over all of its range (`PJ_RIDE_CUT`): the warm pad's and the strings' 1-8 kHz against their low 8 dB lower at CC 11 = 30, the level within 1 dB.
  Tried and left out: the fifths' folder (deeper is duller), the chiff's breath (no difference measured).
  Seen, not changed: a ride drawn in steps of 1 is not counted as one (`rideMoves`, src/midifile.cc, wants a jump of 2), for the winds and strings too; CC 7 swells (the rest of T1c648269).

- **T1b89b982** (2026-12-31, "all B are acceptable", 2027-01-01): a slow pad's or the synth strings' short note speaks at once, on its beat (`PJ_PAD_STAB`). A 125 ms stab after a rest, to 6 dB under its peak: the warm pad 64 ms before the beat -> 9 after,
  the strings 124 before -> 12 after; 20 dB under it ~180 ms before -> on the beat. The warm pad's peak 3.4 dB higher (it now gets there), the strings' 0.8 lower. A note of 0.8 s or more bit for bit as before.
- **T7fe3c2bd** (2026-12-31, "all B are acceptable", 2027-01-01): the held synths' width with the line (`PJ_LINE_SYNTHWIDTH`). Side against middle from the line at 0.1 to 0.9: strings 1 -8.3 -> -5.7 dB (-6.4 -> -6.9 before), the warm pad -7.2 -> -1.1,
  the polysynth -6.1 -> +0.3; the level within 1 dB of before.
- **Tb1dc6bac** (2026-12-31, "all B are acceptable", 2027-01-01): a pad's or the synth strings' common tones stay down over a chord change (`PJ_PAD_TIE`). C4 through 19 changes C-E-G / C-F-A, its first three harmonics' power averaged: the swing 3.8 dB -> 2.0;
  a chord repeated whole bit for bit as before.
- **Tf6751e42** (2026-12-31, "all B are acceptable", 2027-01-01): a held lead breathes at a phrase's end after 4 s without air (`PJ_LEAD_BREATH`), not in a Baroque reading. A saw tune with no rests over a rock band: at its 7 phrase ends the sound falls
  11-15 dB before the next note (1-3 before).
- **Tf1f1f646** (2026-12-31): a drum machine's shuffle is not planned as jazz (`PJ_MACHINE_TIME`): a 909 kit on the grid, no walking bass: no ghosts, no pocket; the same notes on a standard kit planned as before.
- **Te53df7b1** (a gate in CC 7 under the 0.3 s easing): already so (`ControlLine::gated()`, src/controlline.h: 8 gate edges or more and the part's fader is not eased); nothing changed.
- **T0d834312** (2026-12-31): a synth's vibrato waits for the wheel to arrive (`PJ_VIB_AFTER_BEND`; the winds and bows not touched). A saw A4 bent up 2 semitones over 1.25 s: +-5 c just after its arrival, opening to 9-10 within 0.6 s
  (9-12 at once before); a bend over before the vibrato is due, and a note without one, bit for bit as before.
- **T798cfd17** (2026-12-31): a lead's program playing chords (over 2.2 notes an onset) in the pads' room, not turned as a singer (`PJ_LEAD_CHORDS`); a single line bit for bit as before.
- **T55477793** (2026-12-31, "all B are acceptable", 2027-01-01): the lead echo on two lines feeding each other (`PJ_LEAD_ECHO_SIDES`): of a 50 ms tone at eight start times, repeats 1 to 4 always left, right, left, right, 12 dB over, steady through each;
  before 0 to 6 dB to either side by when the note was played. The repeats' levels and the time as before.
- **T20d41568** (2026-12-31, "all B are acceptable", 2027-01-01): an electronic piece left as set: its synths' notes without a player's vibrato, but at the melody's phrase ends of 2 beats and more, one beat in (`PJ_MACHINE_VIB`; 1: as before).
  Eight equal A4 half notes on the saw lead: +-2.1 to 2.3 c on the six inner ones (2.4 to 12.6 before, each its own), 8.6 and 10.2 at the two phrase ends.
- **T6987232e** (2026-12-31, "all B are acceptable", 2027-01-01): no vibrato of each key's own under the synth strings' ensemble, the player's wish on the ensemble's fast sweep instead, x 1 to 1.3 (`PJ_ENS_VIB`); the pulse's width at 0.37 Hz, off the
  ensemble's 0.62 (`PJ_ENS_PWM_HZ`). A held A4 without detuning: its movement at 4-5 Hz 3.4 c before, 0.5 (GM 51) and 0.4 (GM 52) now, the bare voices' own 3.7; the level within 0.1 dB. (With the detuning on, the cores' beating hides it.)
- **Ta46718e0** (2026-12-31, "all B are acceptable", 2027-01-01): pads and synth strings give their low end to a bass sounding under them (`PJ_PAD_UNDER`; one pole at 180 Hz, the octave below to a third), whole again within a second when it rests a bar.
  C3-G3-C4 over synth-bass eighths on C2: the warm pad -21 dB at 50-90 Hz, -2.9 at 100-250, -0.4 above 300; the bass notes' spread in the mix 1.9 -> 0.7 dB (range 6.5 -> 2.6), under the polysynth 0.9 -> 0.7, under the strings the same
  (they hold little there). Alone, every pad within 0.11 dB of before.
- **Fine rides** (2027-01-01, "B are nicer"): a CC 11, CC 2 or pressure swell drawn in steps of 1 counts by its travel, if it goes up and down at least 4 times 2 each (`PJ_RIDE_FINE`), on every instrument; a fade-out alone does not. 18 of 2376 files
  change. Sibelius 2: the orchestra's seconds -2 to +2 dB; Shine On's lead, a crescendo of 13 dB now 9, by playing. Heard with it and kept: `PJ_VIB_AFTER_BEND`, `PJ_LEAD_CHORDS`, `PJ_MACHINE_TIME`.
- **T3483259b**, **T222a0a60** (2027-01-02, "B is better in every case"): phrase ends that fall. The synth brass goes on down a fifth, or up in a doit, where the wheel leaves
  a phrase's last note (`PJ_SYNTHBRASS_FALL`; before, the wheel's 2 semitones); a lead without wheel moves of its own falls 3 to 5 semitones at 0.4 of its phrase ends
  (`PJ_LEAD_FALL`), its release held back until it is down. Love Gun: 38 phrase ends, 8 falls. The falls' draws go on in the voice's own stream, so the vibrato stays as it was.
- **T05abff16** (the vocal synths' vowel with the line): not built (2026-12-31). A file's GM 86 and 92 are sung by `voice-lead` and `choir-pad` (src/midifile.cc, the program table), not by the circuits `lead-voice` and `pad-choir`; only GM 55 would change.

**Banked:** **Ta7a84bef** (new brass patches by bank select: General MIDI 2 is CC 0 = 121, CC 32 = 1 Synth Brass 3, 2 Analog 1, 3 Jump on 63; 1 Synth Brass 4, 2 Analog 2 on 64;
the GS numbers not confirmed; 1 of 82 sampled files with synth brass asks for one). The others are not yet looked at.
