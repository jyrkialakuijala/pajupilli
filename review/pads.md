# pajupilli pads review: nine readers of GM 89-96

Reviewers: nine Claude agents, each with one view (synthesizer enthusiast, pop musician, software
engineer, performance engineer, inventor, audio/DSP, music producer, electrical engineer,
aesthetician). Date: 2026-11-25, on the working tree after 71c42cf. Scope: `pad-new-age`,
`pad-warm`, `pad-polysynth`, `pad-choir`, `pad-bowed`, `pad-metallic`, `pad-halo`, `pad-sweep` in
`src/lead.cc` and `src/lead.h`, with the mixing and file-playing code as far as the pads use it.
All experiments ran in scratch copies; nothing here has been changed in the code. The machine was
heavily loaded (nine reviewers at once), so timings are min-of-N and good to about ±5 %.

Each item names who found it. "Measured" means rendered and analysed; "read" means from the code.
Levels, brightness and release lengths are for the ear to decide; they are listed, not settled.

## Defects

1. **[fixed 2026-12-03]** **pad-metallic whistles forever on high keys** (audio, measured). Keys 86-91, 95 and 96 leave a
   steady tone at 13.6-21.2 kHz (the 6.89x or 13.5x mode), -69 to -87 dBFS, unchanged 25-40 s after
   release; on key 96 it is only 40 dB under the note. The bow speed never reaches zero
   (`lead.cc:1198`, `vb0 = 0.04 + 0.22*lv`) and friction from the previous sample's velocity is
   negative damping near Nyquist. Fix: scale bow speed and rosin noise by the level so they reach
   0; leave modes above 10-12 kHz out of the bow force, or solve the friction implicitly.
2. **pad-metallic's pipes bypass the amplifier, the release and the tail keeper** (software, audio;
   measured). `pipeMid_` is added after the VCA (`lead.cc:1273`, `:1482`) and the hammers fire on
   every strike: twenty 5 ms notes peak at -3 dBFS against -10 for a sustained six-note chord; 120
   retriggers reach 0.60 against 0.145 for one note; the file ends with the pipes at -44 dB. A
   six-note chord peaks at -0.9 dBFS. Fix: damp the pipes on gate-off, soft-limit `pipeMid_`, give
   the tail keeper the patch's ring time, soften the hammer (`hamAmp_`, `lead.cc:760`).
3. **[fixed 2026-12-03]** **Gain steps about five times a second in all seven circuit pads** (audio, measured). The
   resonance wander's kick is applied per 16-sample block (`lead.cc:902`, `:907`, `:1476`). Steps of
   -15 to -20 dB re RMS at block boundaries; on warm, bowed and low new-age notes they are the main
   content above 9 kHz. Gone with `PJ_FILTERWANDER=0` or `PJ_ANALOG=0`. Fix: slew `res_` and `g_`
   per sample (5-10 ms).
4. **[partly fixed 2026-12-03: the file rings out (`PJ_PLAY_RINGOUT`); 2026-12-04: a pad's or a synth effect's voices are kept 4 s past their release (`PJ_PLAY_PADTAIL`): pad-warm's C3 under a new chord 1.7 s after its release 9 dB re its tail alone 12, was -9]** **Tails are cut** (audio, pop; measured). A voice is reused 1.5 s after note-off
   (`midifile.cc:919`, `kTail`): a new note 1.7 s after a release cut the old tail from -22 dB
   (halo) to -37 dB (warm) re sustain to nothing. The file ends 3.0 s after the last event
   (`midifile.cc:1703`) at -34 to -57 dB re sustain. Fix: the tail per instrument from the patch
   (release x `relMul`, plus the echo for halo); render until the mix is under about -90 dBFS.
5. **[fixed 2026-12-03]** **Signed overflow on every chord of four or more notes** (software, UBSan). `ensemble.cc:542`:
   `sig = sig * 1000003 + ...` on a `long long`. Make it unsigned.
6. **[fixed 2026-12-03]** **Pipe-mode slots are reshuffled when a mode crosses 0.45 fs** (software, audio; reproduced at
   about -68 dB). `lead.cc:793`: `continue` shifts later modes' indices, so `pRe_/pIm_` states move
   to other modes under a pitch bend near the top. Fix: slot `3*k+m` fixed, zero gain out of band.
7. **[fixed 2026-12-03]** **The hum adds coherently** (electrical, derived). `board().hum` is added in every voice
   (`lead.cc:1481`): -90 dB becomes about -72 dB at eight voices, and it passes each halo echo. Add
   it once at the mix.

## What several readers met independently

- **Filter envelope depth goes with velocity squared** (`lead.cc:1863-1864`; synth, producer, pop).
  pad-sweep's centroid peaks at 1286 Hz at v127, 813 at v90, 592 at v64, no trend at v40; from v50
  to v115 a held chord's centroid moves about 5 %. With half key-tracking under a four-pole ladder
  the top octaves go dull (pad-warm at C6: h2 -20 dB, h5 -51 dB). Six pads have centroids of
  260-480 Hz and nothing above 4 kHz; choir and halo are the only bright ones. Proposed: a linear
  law with a floor for the pad family (`0.5 + 0.5*vel`), key-tracking 0.75-1.0, polysynth `cutoff`
  +10..12 and `fltS` 0.6, metallic `cutoff` 6 -> 14, sweep `fltEnv` 1.4 -> 2.5 and `cutoff`
  -10 -> -4.
- **The chorus is mono, deep, and everybody's clock** (`lead.cc:1404-1423`; synth, aesthetician,
  electrical, producer). Dry 0.7 against two taps summing to 0.72, each swept by nearly a cycle of
  the fundamental: a held pad-new-age note swings 12-20 dB, pad-warm 11 dB. Its 0.6 Hz LFO is the
  strongest level-modulation line in new-age, polysynth, warm's chord and halo; polysynth's PWM is
  also 0.6 Hz (`lead.cc:685`). A dry single note has L/R correlation 1.000 on six pads. Proposed:
  wet about 0.25 per tap, delays 2-5 ms, the wet as ±side through `takeSide`; per-voice rates and
  `Wander`-style irregularity; PWM on its own rate. The electrical reader adds: a triangle LFO, two
  lines in antiphase, rate-scaled 3-pole filters (the coefficient 0.5 is fixed), hiss at -65 dB.
- **Transformer, chorus and phaser sit before the VCA, one per voice** (`lead.cc:1277-1296`,
  `:1404-1424`, VCA at `:1481`; electrical, inventor). pad-warm's harmonic profile is the same within
  0.1 dB at `-dyn 0.1` and `1.0`; chords do not intermodulate; the comment at `:161` says "after
  the amplifier". The transformer itself is a gain modulator on voltage, not flux
  (`:1281-1283`): no magnetising high-pass (1 V DC in gives 0.63 V out), the correction vanishes
  where real iron kinks, no hysteresis. Proposed form: `im = I0*sinh(flux/phiS) + flux/Lm;
  vout = vin - Rs*im; flux += vout/fs`, one instance on the summed bus.
- **pad-bowed is still** (producer, aesthetician, inventor, synth). Level sd 0.09-0.23 dB, centroid
  movement 3-5 % over 10-17 s; the bow never turns though metallic's does every 5-9 s
  (`lead.h:328`). The synth reader adds that GM 93 means bowed glass, nearer fx-crystal's plate.
  Proposed: reuse `bowStep`; `ensemble` 0.6 or `wobble` 4-6 c; `bow` 0.6 -> 0.9; or a real bow
  (ideas 2 and 3 below).
- **Levels between pads differ by 7-8 dB** (producer, audio). Held Cmaj9 in the hall: new-age
  -29.4 LUFS, sweep -26.9, the rest -22.3 to -24.4. The balance moves with the room (metallic -20.0
  dry, -24.4 hall; choir -25.9 dry, -22.8 hall). Within a pad over C2..C7: metallic 11.8 dB, bowed
  8.4 (C4 on the 280 Hz body mode, `lead.cc:869`), new-age 7.4. Proposed `gmlevels_data.h`:
  new-age 1.4 -> about 5.5, sweep 1.9 -> about 4.5, halo -1.5 dB.
- **Controllers do little** (synth, pop). From a file the mod wheel does nothing for pads
  (`midifile.cc:2186-2191`), CC71-74 are unhandled, channel pressure gives +2 to +4 dB of level and
  no timbre. Pitch bend works (±2 semitones). Proposed: wheel to vibrato or PWM depth, CC74 and
  aftertouch to cutoff.

## Playing them (pop musician)

- **[2026-12-04: `PJ_PAD_SUM=1` sums a pad's voices, off until heard]** **Chords are levelled to one note's loudness** (`ensemble.cc:1147`, 1/sqrt(n), down in 40 ms,
  back over 2 s; measured). A triad is 1-7 dB under a single note; a held C3 drops 5-10 dB when a
  five-note chord lands on it (choir 17) and takes seconds to return. Proposed: fixed per-voice
  gain for the pad family with a soft limiter on the bus, as `mixFixed_` does for brass.
- **The sustain pedal does not reserve voices in `-play`** (`midifile.cc:918`, `:1029`; measured).
  Four five-note chords under one pedal got 10 voices; chord 1's D4 was at -32 to -38 dB by
  chord 3. Re-striking a triad under pedal stacks a second voice per key (`ensemble.cc:270-279`).
- **Live voice choice suits a line, not a pad** (read). Default pool 8, at most 16 (`live.h:23`,
  `main.cc:603`); the free voice is the nearest in pitch and most recently released
  (`ensemble.cc:246`), which cuts the tail just left. For pads: the oldest-released, default 16.
- **Velocity differs between file and live.** In files v20..v127 spans 22-28 dB (measured); live,
  level is `0.6 + 0.4*vel`, about 4 dB (`lead.cc:1874`, read). Velocity does not shorten the attack
  (`lead.cc:1824`).
- **Per patch** (measured): new-age's bell peaks 13 dB over the sustain on every attack; warm
  wobbles 7 dB on one note from its 8 c beat; metallic has a 13.5 dB hammer spike at C2; new-age,
  warm and sweep put 90-98 % of a C2 triad under 200 Hz.
- Would use: polysynth, choir, bowed, halo for intros. Not yet: warm, new-age, sweep, metallic.

## In a mix (producer)

Held Cmaj9 (C3 G3 E4 B4 D5), 8 bars at 90 bpm, velocity 80, default hall:

| pad | LUFS | centroid Hz | energy < 200 Hz | > 2 kHz re total | level sd dB / centroid sd |
|---|---|---|---|---|---|
| new-age | -29.4 | 362 | 39 % | -34 dB | 1.15 / 10 % |
| warm | -24.4 | 260 | 58 % | -40 dB | 0.95 / 17 % |
| polysynth | -23.8 | 396 | 33 % | -28 dB | 0.75 / 7 % |
| choir | -22.8 | 1426 | 0.6 % | -10 dB | 1.15 / 12 % |
| bowed | -22.3 | 364 | 30 % | -30 dB | 0.23 / 5 % |
| metallic | -24.4 | 478 | 34 % | -34 dB | 1.11 / 7 % |
| halo | -22.4 | 1262 | 11 % | -5 dB | 0.76 / 19 % |
| sweep | -26.9 | 414 | 20 % | -29 dB | 1.53 / 41 % |

- **Warm's sub duplicates the bass**: under bass, piano and flute it carries 1.4 dB more below
  100 Hz than the rest of the band together (`sub = 0.3`, `lead.cc:226`). Proposed: `sub` 0.1 and
  `hpf` about 70; polysynth `sub` 0.4 -> 0.2.
- **The choir's per-key table hides a hole and is clamped**: `gmkeys_data.h:100` asks +7.7 to
  +10 dB at keys 41-45, `velocityGainDb` caps velocity plus key gain at +6 dB
  (`instruments.cc:174`), so G2 gains 0.2 dB from v112 to v127, and F2-G#2 still sit 4-6 dB under
  their neighbours. The fix belongs in the singer's low register.
- **Halo sits in the vocal presence band** and its tail is still -48 dB 2.2 s after release.
  Proposed: `relMul` 3 -> 2, `echoFb` 0.55 -> 0.45. The choir's 4-8 kHz is breath, 9 dB over the
  rest of the band there.
- **Stereo**: width comes from seats and the room only. In the default hall a single centred C4
  has L/R correlation -0.38 below 300 Hz (bowed -0.67 overall); chords lose 3.6-6.8 dB in mono.
  Studio and concert rooms are positive (+0.16, +0.58). Dry, the golden-ratio pan
  (`ensemble.cc:130-143`) leaves a five-note chord up to 3.1 dB left-heavy.
- Too similar: polysynth and bowed in sustain. Weakest: bowed.

## Synthesist's notes

- **pad-new-age's bell has no strike**: it is added before the amplifier, whose attack is 0.18 s
  (`lead.cc:1180-1185`, `:1481`), so it comes up over 100-200 ms. Add it after the VCA with its own
  envelope, as `pipeMid_` is.
- **pad-metallic is a lottery**: over six identical attacks the 1.2x partial ran from -1 to -72 dB
  against the fundamental, 2.5x from -3 to -76 dB, level 6 dB (`lead.cc:745-750`, `:780`). When
  pipe 0 is struck and decays, the bowed minor third equals the root: a major triad carries both
  thirds. Proposed: always bow pipe 0, 1.5x or 2x in place of 1.2x, more above 3 kHz.
- **pad-halo changes vowel and attack on every key** (`lead.cc:715-727`): centroid 371-1036 Hz and
  t90 0.04-2.2 s between neighbouring keys. Its promised swell ("~0.5 s to full", `lead.cc:260`)
  is not there: level is flat from 50 ms (aesthetician). **[2026-12-04: still so (+-2 dB from 50 ms); the comment now says it]**
- **pad-sweep**: Q about 2.5 at mezzo (`resScale` 0.85); with the filter nearly closed its two
  equal saws beat 13-16 dB at 1.5 Hz; the opening is over by 2 s and a 10 s note sees barely one
  phaser cycle. Proposed: `resScale` 1.1-1.2, `second` 0.5, a slow LFO on cutoff in sustain.
- **pad-choir is a bright trio**: three singers within ±6 c, no chorus, centroid 1300-2000 Hz;
  the unused triple-BBD `ensemble` (`lead.cc:1381`) would suit it.

## The circuits (electrical engineer)

- **Ladder feedback is 1.5 samples late at 96 kHz, uncompensated** (`lead.cc:1457-1458`, derived):
  resonance lands +28 c at 1 kHz, +99 c at 4 kHz, +180 c at 12 kHz, and needs r = 1.03, 1.12, 1.21
  to oscillate (analog: 1 everywhere). On pad-sweep the effective Q falls from about 17 to 6 as the
  filter opens. Fix: Huovilainen's correction polynomials, or a delay-free solve
  (`y4 = (G^4 x + S)/(1 + 4 r G^4)`, `G = g/(1+g)`).
- **Drive**: pad-warm's mix is about 200 mV into the input pair (4 x 2VT, hard-clipped), then
  several volts into `tanh(y/2)`. Proposed: scale the mixer by 1/sum of levels; VCA
  `tanh(0.15*y)/0.15`.
- **Echo "compander"** (`lead.cc:1684`) is a static soft clip; an NE570 pumps.
- Right as they are: the phaser's six all-passes, the RC envelopes, the sine shaper, PWM
  comparator, flip-flop subs, expo/VT handling.
- Not rate-scaled, harmless at 48 kHz: `level_ += 0.02*...` (`:1472`), `brLp_` 0.45/0.06 (`:1111`),
  `bbdLp_` 0.5; `bbd_` 2048 samples overflows above about 160 kHz.

## Signal quality (audio)

| Pad | Chord level dry (LUFS) | Worst alias at C7 / C6 (dB re f0) | DC (dBFS) | Release T60 (s) |
|---|---|---|---|---|
| new-age | -24.5 | bell products -40 | < -98 | 2.3-2.7 |
| warm | -19.9 | none above -50 | -83 | 3.0-3.3 |
| polysynth | -19.9 | -35 / -47 | -78 | 1.5-1.8 |
| choir | -24.3 | about -40 at C6 | < -112 | 1.6 |
| bowed | -16.6 | none found | < -100 | 2.2 |
| metallic | -16.7 | -44 at C7 | -91 | 3.0; never on 8 top keys |
| halo | -20.8 | hidden by breath | -84 | 3.4-4.0 |
| sweep | -21.3 | -35 / -43 | -75 | 2.1-2.4 |

No clicks at onset or offset; DC clean; aliasing only matters above C6 (a 4-point polyBLEP would
cure it; oversampling the nonlinearities is not needed).

## Speed (performance engineer)

ns/sample per voice, vector build, C4, steady: new-age 264, warm 245, polysynth 205, choir 337,
bowed 207, metallic 355, halo 500, sweep 177 (lead-saw 157). Tails cost the same as sustain.

| Ensemble size | Mean cost, share of real time | 64-frame block (budget 1.33 ms) |
|---|---|---|
| 8 (live default) | 8 % (sweep) to 24 % (halo) | worst 0.24-0.56 ms |
| 16 (live maximum) | halo 43 %, choir and metallic about 32 % | halo p99 0.73, worst 0.94 ms |
| 32 (`-play` cap) | halo 90 %, metallic 63 %, choir 61 %, warm 46 % | halo p99 1.50 ms: over |

1. **Idle and released circuit voices always run, on one thread** (`ensemble.cc:975-999`,
   `midifile.cc:1772`). pad-choir and fx-crystal never touch the board and could idle and use the
   voice threads; the others could gate cascade, pipes and echo once decayed.
2. **pad-halo's compressor**: pow and cbrt per sample in five stages (`lead.cc:1345-1355`) for a
   0.1 s glide. Gain targets every 16 samples: 542 -> 360 ns (-32 %), output differs at -68 dB.
3. **pad-metallic's `controlStep`** recomputes per-mode constants every 16 samples
   (`lead.cc:788-821`). Cached per strike: 381 -> 266 ns (-28 %), bit-identical.
4. **pad-choir's `Singer::coefs()`** runs every block (`singer.cc:191`). Skipped when nothing
   changed: 358 -> 305 ns (-15 %), bit-identical.
5. **`std::tanh` where `fastTanh` exists** (`lead.cc:1085`, `:1184`, `:1282`, `:1307`, `:1685`):
   -8 % on new-age and warm.
6. The ladder's 11 `exp` per sample are the floor (52 % of lead-saw); an inlined `exp` did not help.
7. `Ensemble::block` allocates every 32-frame block (`ensemble.cc:946-970`) and `Lead::side_` grows
   by `push_back` per sample (`lead.cc:1493`, `:1500`). Denormals are fine in both builds.

## Code and prose (software engineer, aesthetician)

- `ensemble` and `xring` are set by no patch (`lead.h:112`, `:116`; `lead.cc:1091`, `:1381`);
  `ensemble` shares `bbd_` with the chorus, so both together would double-write. Write-only fields:
  `held_`, `keyVel_`, `pipeStrike_`, `pipeNoiseLp_`.
- Stale comments: `lead.h:126-130` and `lead.cc:247-251` say "3.5 x", "each bowed", "half as loud";
  the code has a per-key top ratio (`:747`), two pipes struck (`:740`), -9/-12/-12 dB (`:813`). The
  manual is right. Orphaned trailing comments at `lead.h:297`, `:309`, `:310`; the header at
  `lead.h:272-274` introduces parts declared at 363-369.
- `LeadPatch` has about 45 fields; every voice carries every part's state. Proposed: part objects
  (Bell, Pipes, Cascade, Echo, Phaser), each with its own reset/control/sample.
- Family by `strcmp` per block (`lead.cc:1762`, `:1873`; `ensemble.cc:470`, `:718`; `live.cc:146`);
  `kLeads` and `kPatches` are matched by name, and a missing patch falls back to lead-saw silently
  (`:336`). Function-local statics capture the first instance's `fs_` (`:1321`, `:1376`).
- Halo's control stack (compressor, delayed whole, cap, leveller; `lead.cc:1308-1379`) narrates its
  own debugging; its manual row is ten times warm's. fx-crystal sits between GM 95 and 96 in the
  table and first in the manual's pad table; MANUAL.md:3074's "each pad keeps the core and the
  ladder" is false for choir.
- Graceful: `roomScale`'s budget (`lead.h:325`), `Wander` (`lead.h:213-216`), the felt that
  "deadens the motion under it" (`lead.cc:1213`), "the rosin's grain" (`lead.cc:1195`).
- Missing tests: a polyphonic `-play` fuzz with a room and an ASan/UBSan target; level under fast
  repeats per pad; release to silence and the end-of-file level; each pad's own part (bell decay,
  echo at 340 ms, phaser sweep, transformer, side signal); the pipes' tuning (the tuning test runs
  with `PJ_INHARM=0`); every `kLeads` name has a patch.

## Where the readers disagree

- pad-bowed: the pop musician would use it because it is steady; four others call it the weakest
  for the same reason.
- pad-polysynth: liked for comping as it is; the synthesist and producer want it bright.
- Releases: short for pads (synthesist: -20 dB in 0.42-0.88 s) or fine (pop musician).

## Ideas (inventor), by excitement x feasibility

Every shared-bus idea needs a small sample-clocked ring in `Board` (`lead.cc:34`), because voices
render one after another in 16-sample blocks (`lead.cc:1887`).

1. **One iron core for the whole chord** (pad-warm). Move `flux_` (`lead.cc:1277-1284`) to a bus
   flux in `Board`, with a remanence state so the chord just released biases the next. A numpy
   prototype on a 220/276/330 Hz saw triad: 2f1-f2 from -87.5 to -45.3 dB, f2-f1 from -80.5 to
   -53.9 dB, stable. About 40 lines, 3 flops a sample. Risk: mud on dense low chords.
2. **Sympathetic strings on a shared bridge** (pad-bowed): about 14 undamped strings driven by
   every voice's bridge force. Prototype stable; the tail -11 dB at 0.5 s, -27 dB at 1.5 s, ringing
   only on strings the chord matched. About 80 lines.
3. **[built 2026-12-04 as a trial, `PJ_BOWED_STRING=1`: a waveguide string bowed by the pipes' friction, turning bow; not heard]** **A real bow for pad-bowed**: the pipes' friction table (`lead.cc:1197-1210`) on 10-12 string
   modes or a `harp.h` string, with `bowStep` turns. About 100 lines.
4. **Aftertouch as bow force, mod wheel as bow speed** (metallic, fx-crystal, idea 3); velocity as
   hammer position. About 30 lines, no CPU.
5. **The sustain pedal lifts the dampers** of the pipes and idea 2's strings; half-pedal is partial
   felt. About 25 lines.
6. **One rack for all the pipes** (pad-metallic): every voice's pipes on one bar, so near-coincident
   modes of different keys exchange energy. About 30 lines; budget the joint as `roomScale` does.
7. **Aeolian harp** (pad-sweep): the sweep as wind speed; a van der Pol wake oscillator at the
   Strouhal frequency locking in harmonic by harmonic. About 90 lines.
8. **[2026-12-04: no change needed: in `-play` every voice runs from the start, their phasers already in one phase]** **One phaser for the whole instrument** (pad-sweep): clock `phPh_` (`lead.cc:847`) from
   `Board.t`, with about 5 % corner spread per voice. About 10 lines.
9. **Rubbed singing bowl** (pad-new-age): (2,0) and (3,0) mode doublets split by about 1 Hz; a
   held key is a mallet circling the rim. About 70 lines.
10. **Overtone singers** (pad-choir): on CC1 a khoomei tongue cavity (`Singer::setConstriction`,
    `singer.h:54`) tunes a merged F2/F3 onto harmonic n, each singer a different n. About 60 lines.
11. **Choral breathing** (pad-choir): a lung volume per singer, staggered inhales. About 40 lines.
12. **Paraphonic ladder** (pad-polysynth): all voices through one tanh ladder on the bus, as a
    string machine. About 60 lines; the largest change.

Also from the aesthetician: let warm's flux remember over seconds; singers who stop a little apart;
give halo its bloom; one long gesture for sweep, the filter still opening at 6-8 s.

## First changes, by reader

- Audio: stop the metallic bow at zero level; slew `res_` and `g_`; per-instrument tails.
- Software: gate, damp and limit the pipes; `sig` unsigned and an ASan target; one patch table with
  explicit flags, the dead paths removed.
- Performance: halo's compressor at control rate; metallic's constants cached; `coefs()` skipped.
- Synthesist: the velocity law and key-tracking; the chorus rebalanced and stereo; the bell after
  the VCA and metallic's pipe choice.
- Electrical: transformer, chorus and phaser after the VCA on the bus; the magnetising-current
  transformer; the ladder loop compensated.
- Pop: no 1/sqrt(n) for pads; pedalled notes counted in the pool; wheel and aftertouch mapped.
- Producer: filters opened on polysynth, metallic, sweep; less sub on warm and polysynth; bowed
  given movement and the choir's low hole fixed in the singer.
- Aesthetician: break the shared 0.6 Hz; a turning bow and halo's bloom; repair the prose.
- Inventor: the shared iron core, this week.
