# Lens review: work stopped 2026-12-23, and how to go on

The owner stopped the work here. Nothing below is in `src`: it is written, but **not compiled, not tested, not heard**.

## The state

- `src` holds the fixes up to and with the timpani (`LensFixes.md`), built and tested 2026-12-22. Nothing is committed.
- Gathered in `LensFindings.md`: 59 of 60 families. The whistle was broken off at 10 of 25 reviewers (26 problems, `/home/jyrki/lenses/runs/inst-whistle`).
  Go on with the same reviewer, or it starts over (as the tom did from Codex to Claude):
  `LENS_JOBS=1 nice -n 19 tools/lensqueue.sh --backend claude --model claude-opus-5-6 --effort medium --parallel 1`.
  A family takes some 40 minutes and 30 to 40 USD of Claude usage at API prices. Codex is at its limit until 2026-12-28 03:01.
- Not yet worked through: tubular-bells (55 findings), whistle.

## The brass edits: in `src` since 2026-12-26 (c41e650)

`LensPending-brass.patch` was built, tested and heard; the numbers are in `LensFixes.md`. The patch file is only a record now: do not apply it again.

Left from it:
- The F tuba's pulled slides scaled with the instrument (`LipParams::pullScale`, **Tfc6599c8**): not taken. First the tuning of its low notes.
- The muted trumpet's soft slur: a small change in the held note can still be heard; the owner: "we can leave it for now as is".
- `PJ_BRASS_NLSEAT` (0, off): `-fuzz` for stability and an A/B pair before it is turned on.
- `PJ_BRASS_ROLLTUNE` (1): the tuning is applied to the lips twice when a player tunes to the others (the trombone's Eb4 +44 c); with 0 it comes within 4 c. An A/B pair to be made.
- Tested since: `every_program`, `realtime` pass; `string_ensembles` its two old failures; `brass_section` four in the sound, all as before these edits:
  - fixed 2026-12-27: the section's fall (`PJ_BRASS_FALL`), the trumpets' lips raised while their valves went down. Left: at velocity 60 some falls land up to 55 c low, a bend held at 0.7 semitone sits up to 70 c high, one or two trombone notes jump up on the way.
  - stabs ring 0.50 s (limit 0.35), four keys +10.6 dB over one (4-9), velocity 40 to 127 31 dB (10-17), a key +5.9 dB over a trumpet (1-3): levels, by ear.

### trombone (45 findings)

- Fixed (4): **T53231f9a**, **T51568f48**, **T79b19100**, **T3d9bc068**.
- Seen to be fixed in `src` already (7): **T92adcd10**, **Tda1c06b3**, **T61af3e13**, **Tbb7776c7**, **T1c36ac52**, **T8c972794**, **T4be52650**.
- Not decided (34): **T5f4caec3**, **T06839e9b**, **T0b14d6d6**, **T400ad9ff**, **Taecac05e**, **Tc529fc87**, **T9c22ae4a**, **T96e71b8f**, **Tfd2c4b09**, **Tbb6abef1**, **Tb7d0e3f8**, **Td6fdc3cc**, **T348980bf**, **T18a56297**, **Tc67a8217**, **Tae7e16d6**, **Td86c3ab7**, **T7eaad381**, **Tb6d0e452**, **T8f1e6f81**, **T5eb6986a**, **T2af8e4a8**, **Te8101f21**, **T9d0ab16c**, **T76ddd1ac**, **T8e1aba5b**, **T616527bd**, **Ta7774b62**, **Td1bdc894**, **T0c76c6ca**, **T8620446f**, **T3099ee34**, **T7e667bff**, **T6b16ba01**.

### trumpet (36 findings)

- Fixed (21): **T07793e4f**, **Tda61a065**, **T4253ad2e**, **T082ecbf5**, **Tc655352a**, **Tb21832fb**, **Ta47925a7**, **Tde60c23d**, **Tf1c19c93**, **T0a2303c5**, **T81ac507b**, **Ted3dc9d5**, **T3e4cf7ee**, **T2db7c8a5**, **T6f73b52c**, **T165752aa**, **T5b832774**, **T78b2e958**, **T71420898**, **T4db407bb**, **T66f3011e**.
- Seen to be fixed in `src` already (2): **Tea319038**, **T1ff4ca15**.
- Not decided (13): **T98e03373**, **Ta115ee04**, **Te29bd38b**, **T0308c037**, **T6726feed**, **Tbdd42f94**, **T699af2f5**, **T663f4dcb**, **Tf6c5d077**, **T9cee398f**, **T39b8198d**, **T084d21ab**, **Te76df79b**.

### tuba (53 findings)

- Fixed (17): **Tb7b07ed0**, **Tea5b1c6b**, **T8a82545e**, **Tfc6599c8**, **T899107c4**, **T27773ec8**, **T716fcdd2**, **T53f508df**, **Tf897e190**, **T6c8bb0ea**, **T9862fede**, **Tf2c0d829**, **Tc1f3fbef**, **T61b3dd4c**, **T9fe1e51e**, **T651e7406**, **Te314ff1d**.
- Seen to be fixed in `src` already (2): **T6af9f3ab**, **Tcc4aebb1**.
- Not decided (34): **T8e56d721**, **T3128d6e6**, **T1c61387b**, **Tfbb7fc78**, **Tf993c7df**, **T53edabbe**, **Tfe6d8b39**, **Tea812408**, **T91e0e27f**, **T60a933ff**, **Tc96eeccb**, **T619f4552**, **T99b5425e**, **T368df72d**, **Tdc076cc3**, **Tce2dec66**, **T6691fe5d**, **Tb1d00815**, **T9f9b3b29**, **T60edd900**, **Tab5bb816**, **T0cdcdf3a**, **T97f5cc02**, **Tefb48990**, **T8544d701**, **T5e6b54bb**, **T673a02ec**, **T93295078**, **T63550748**, **T02ea9e6e**, **Tf9eed2c7**, **Tc43495fe**, **T935fd974**, **T3fca3a08**.

Most of those not decided ask for new measurements (level, key, velocity and speaking-time tables), restructuring, or a decision by ear. Those on the brass
section's voicing (`src/brasssect.cc`: T699af2f5, T9f9b3b29, T99b5425e, Tf6c5d077, T673a02ec, Tf9eed2c7) were left alone because another session was changing that file.
T98e03373 (the trumpet's bell never goes to its resting pose) would darken the first note after a rest: by ear.

## The tom edits: `LensPending-tom.patch`

**Another session fixed the tom's 40 findings in `/home/jyrki/pajupilli-music-fixes` (`LensFixes.md`, "lens review: tom"). Take that one.** This patch clashes with it (16 hunks refused) and is
kept only for what Codex's broken-off review found besides (`/home/jyrki/lenses/runs/inst-tom/codex-partial.md`). Look whether that session's version has these too:
- T43b2329f: two sticks down at once, each with its own stroke's brightness (it was the last stroke's for both).
- Tc3a5073d: a reset goes back to the first stick. T92d84ddf: `PJ_TOM_TUNE` held within 0.25 .. 4. T6475fbd8: `PJ_TOM_CLOSE_EQQ` and `_EQHZ` refuse 0. T0ac1b440: `PJ_MTOM_GRIPKEEP` at most 1.

## Left open from before

- `brass_section` on the build with the trumpet's tuning fixed: five checks run, one fails ("the section beats", 3.0 Hz against a limit of 3; the last commit 2.9). The later checks and the group `brass` have not been run on it.
- `src/organ.cc` and `src/organpipe.h` were changed by another session on 2026-12-23, after these tests.
