# OrchestraReview.md: audit and implementation designs (2026-12-15)

This document records a code audit of the open items in `OrchestraReview.md` against the tree at `213a5fb`
(2026-12-15) and concrete designs for the next batch of fixes.

**Implementation status (2026-12-15):** Designs **A, B, C, D, E, F, H, and I** are now implemented in the
working tree (all knob-gated, default `1`, `0` restoring prior behaviour bit-for-bit):
- **A–D** (`src/bars.h`, `src/bars.cc`, `src/barsinst.cc`): `PJ_BELLS_DYN`, `PJ_GLOCK_VELHARD`,
  `PJ_GLOCK_MALLET`, `PJ_XYLO_VELHARD`, `PJ_CEL_VOICING` (verified `kappa / zeta_r <= 0.39` across C3..C8
  and monotonic C4..C6 centroid with `velStiff 1.35..1.85`), `PJ_BELLS_CARILLON_CLAPPER` (verified discrete
  Hertz stability to C8). Kept `velStiff` separate from marimba's `woundHard^-keep` speed attenuation.
- **E** (`src/hornplayer.cc`): `PJ_BRASS_STRAIGHT` (`1`: all orchestral brass straight in non-jazz/pop/ballad
  styles unless CC 1; `2`: horn and tuba straight only; `0`: legacy).
- **F** (`src/voicing.cc`, `src/busylight.cc`): `PJ_VOICING_UNISON` (equal balance on all-octave unisons,
  exact top-unison melody partners, and melody-doubling role in `busylight.cc`).
- **H** (`src/timpani.cc`): `PJ_TIMP_WINDOWS` (F3/F#3 on 23", Bb3 on 20", C1-smooth dipole radiation
  saturation above `ka = 0.95`, max adjacent semitone ratio `1.36x`, `t11 / t12 >= 1.10` across E2..E4).
- **I** (`src/streams.h`, `src/harmonica.h`, `src/choir.h`, `src/choir.cc`, `src/cymbal.h`): `kHarmonicaPlayer`,
  `kChoirPlayer`, `kCymbalPlayer`.
- **G** (trombone glissando position planner) left unedited until a host shell with `g++` and `libasound.so.2`
  can verify alternate-position speech/tuning.

**Additional Berlin Philharmonic review fixes implemented (2026-12-15):**
- **Narrower concert hall & stalls seat** (*Together* #8 & #12 — `src/room.cc`, `src/main.cc`):
  `PJ_CONCERT_NARROW` (default `1`, `2.771 : 1.347 : 1` -> `46.8 x 22.8 x 16.9 m`, 0.0% clustered modes in the
  first 400, first side-wall reflections 44–50 ms vs 69–74 ms) and `-seat conductor|stalls` (`PJ_SEAT_POS=stalls`,
  listener at `2.6 * r_c` for +8..+12 dB room-to-direct).
- **String section sizes & ranges** (*Cello* #6 — `src/stringsect.cc`): `PJ_STRINGS_RANGES` (default `1`:
  12 violins, 5 violas to E5, 6 cellos to C5 so 3-note low chords get 2 cellos/note and A4 melodies stay on
  cellos, 3 contrabasses to E3 with `maxDiv = 2` for octave splits).
- **Contrabass vibrato by style** (*Cello* #7 — `src/bassinst.cc`): `PJ_BASS_STYLE_VIB` (default `1`: ~11 c
  first-position natural vibrato, ~22–30 c peak-to-peak at ~4.7 Hz on long Romantic orchestral notes; straight
  in Baroque continuo, folk, jazz).
- **MusicXML score details** (*Together* #11 — `src/musicxml.cc`): `PJ_MXL_DETAILS` (default `1`: reads
  `<technical>` up-bow/down-bow/pizzicato/harmonic, `<sound pizzicato>`, and words `pizz.`/`arco`/`con sord.`/
  `senza sord.`/`mezza voce`; emits CC 80 pizzicato switches, velocity shading, and counts in the log).
- **Brass held-note natural wander** (*Brass* #12 — `src/hornplayer.cc`): `PJ_BRASS_HELD_WANDER` (default `1`:
  ramped in over 0.3–0.8 s on straight solo brass, moving lip wander `0.004 -> 0.0062` and breath wander
  `0.03 -> 0.048` for ~1.5–3 c pitch sd and ~0.2–0.4 dB level sd while keeping trombone held-note tests
  within 5 c / 25%).
- **Timpani calf/goat heads & sympathetic coupling** (*Percussion* #5 & #11 — `src/timpani.h`, `src/timpani.cc`):
  `PJ_TIMP_HEAD` (`mylar` default / `calf` / `goat` with even 2–3 s decays and Viennese goat `(1,1)` emphasis)
  and `PJ_TIMP_SYMP` (default `1`: weak acoustic-reciprocity coupling on pitched `(1,1)..(3,1)` modes between
  undamped kettles, scale `0.10`, round-trip loop gain < −18 dB, A2 `(2,1)` -> D3 `(1,1)` near −38 dB).
- **Triangle uncut decay** (*Percussion* #7 — `src/metalperc.cc`): `PJ_TRI_UNCUT` (default `1`: 7.2 s at 2 kHz
  through 5.65 s at 6 kHz, EDC −40 dB past 4 s on open key 81; `0`: old 2–3 s cut-sample fit).
- **Per-channel velocity median & timpani `-note` pitch check** (*Percussion* #12, *Across* #1 — `src/midifile.cc`,
  `src/main.cc`): `PJ_PLAY_VELMEDIAN_PERCH` (default `1`: scales only channels with ≥ 4 notes whose own median
  exceeds `PJ_PLAY_VELMEDIAN`); `-inst timpani -note` measures over `0.08..0.65 s` within `f0 / 1.35 .. f0 * 1.35`
  so `(1,1)` is read before `(2,1)/(3,1)` outlast it.
- **Harp bottom octave & ff pluck edge** (*Cello, double bass, harp* #10 — `src/harpinst.cc`): `PJ_HARP_DYN_EDGE`
  (default `1`: +5 dB bass wire pull at C1 tapering to C2, velocity-sharpened fingertip contact width, release
  time and pluck point giving +53.8% C4 centroid rise v40→v127 in Python spectral check).
- **Concert pitch `-pitch HZ` / `PJ_PITCH`** (*Together* #7 — `src/maqam.h`, `src/maqam.cc`, `src/voice.cc`,
  `src/organ.cc`, `src/harpsichord.cc`, `src/main.cc`): shifts all orchestral instruments together (`tunedHz`,
  `keyCents`, `tubeCents`, `Voice` resampling, organ/harpsichord temperaments) without disabling ensemble just
  intonation (e.g. `-pitch 443` → +11.8 c, `-pitch 415` → −102.0 c against A = 440).
- **Orchestral stage seating** (*Together* #3 & *Cello* #5 — `src/room.h`, `src/room.cc`, `src/ensemble.cc`,
  `src/midifile.cc`): `PJ_STAGE_SEATS` (default `1`: European antiphonal layout for Classical/Romantic orchestras
  with Violin I & II, American/quartet layout otherwise; Violin I left, Cello right, Harp left behind violins,
  woodwinds centre, horns left, heavy brass right, timpani centre-left; single-instrument renders stay at `x = 0`).
- **Note-dependent section intonation with ear decay** (*Cello* #11 — `src/streams.h`, `src/bassinst.h`,
  `src/bassinst.cc`): `PJ_SEAT_NOTE_EAR` (default `1`, `Stream::kBowSeatNote = 274`: each section seat draws a
  fresh per-note pitch error (combined SD ~5.5–7 c) that decays toward the section mean with τ = 0.5 s).
- **Ensemble phrase-final tempo lengthening** (*Together* #6 — `src/director.cc`): `PJ_PHRASE_FINAL_SLOW`
  (default `1`: lengthens the last 1.5 beats of Classical/Romantic phrases by 4–8% scaled by cadence weight,
  keeping mean tempo within 1–2%, skipped on fermatas/final ritardando/drums/own-time files).
- **Default Boehm flute vibrato** (*Flute* #5 — `src/player.cc`): `PJ_FLUTE_NAT_VIB` (default `1`: natural breath
  vibrato on held Boehm flute notes — ~10% modern/Romantic, ~6% Classical, ~2% Baroque/HIP, respecting `PJ_VIB=0`
  and blooming via `vib_.env()`; Baroque flute/recorders/whistles/ocarina/shakuhachi/pan flutes untouched).
- **Gran cassa note-off hand damping & orchestral routing** (*Percussion* #1 — `src/kick.h`, `src/kick.cc`,
  `src/drumkit.cc`): `PJ_CASSA_DAMP` (default `1`: `Kick::damp(12.0)` damps short `< 0.8 s` concert-bass-drum
  notes within ~0.2 s on note-off while open strokes ring out > 1.5 s); `PJ_ORCH_KICK=1` also covers detected
  orchestras (default remains `0` to respect `tools/test.py:6128` and the owner's earlier 22" listening verdict).
- **FF/pp whole notes keep their body level** (*Flute* #6 — `src/director.cc`): `PJ_VELBODY_LONG` (default `1`:
  ramps `keep` back to `1.0` over `2.5..3.5` beats so sustained whole notes at a jumped velocity keep their
  written key velocity instead of collapsing to `0.12` of the jump, while leaving half-note accents at `len = 2`
  in `tools/test.py velocity_body` untouched).
- **Double-reed vibrato by school & folk/klezmer clarinet jaw vibrato** (*Oboe/EH/Bassoon* #5 & *Flute* #13 —
  `src/reedplayer.cc`): `PJ_REED_VIB_SCHOOL` (`auto` default, `french`/`modern`, `viennese` straight tone,
  `baroque` light ornament, `off` legacy) adds blooming breath-led vibrato (`base * vibScale`) on held oboe,
  English horn, and bassoon notes even on short unread files while respecting `PJ_VIB=0`; `PJ_CLAR_FOLK_VIB`
  (default `1`) enables director-driven jaw vibrato on clarinet in maqam, iqa, flamenco, and tango pieces.
- **Bagpipe flat velocity gain in `-seq` and direct playback** (*Round 2 Across* #1 — `src/instruments.cc`):
  `PJ_BAGPIPE_FLAT_VEL` (default `1`: pins bagpipe's `velocityGainDb` at `v = 100` matching `-play`'s
  `PJ_BAGPIPE_VEL=100`, removing the 40 dB MIDI fader in `-seq` and when `PJ_BAGPIPE_VEL=0`).
- **Orchestral concert snare drum** (*Percussion* #8 — `src/snare.h`, `src/snare.cc`, `src/sticksnare.h`,
  `src/sticksnare.cc`, `src/bassinst.cc`, `src/levels_data.h`, `src/ensemble.cc`, `src/snaregate.cc`,
  `src/drumkit.cc`): `-inst concert-snare` (14" × 6.5" deeper shell, crisp 3300/2900 N/m tuning, 14 heavier
  cable/gut-like snares with longer, more sensitive buzz response) routed automatically for the Orchestra kit
  keys 37/38/40 plus GS/GM2 key 25 held roll (`PJ_CONCERT_SNARE`, default `1`; `0`: `stick-snare`).
- **Remaining literal default RNG seeds** (*Hygiene* — `src/harmonica.h`, `src/reedplayer.h`): replaced
  `0x6a7b1ULL` and `0x5c00b` member defaults with `streamSeed(Stream::kHarmonicaNoise, 0)` and
  `streamSeed(Stream::kReedScoop, 0)`.
- **Tam-tam, suspended cymbal with yarn-mallet roll, and clash cymbals** (*Percussion* #6 — `src/cymbal.h`,
  `src/cymbal.cc`, `src/bassinst.cc`, `src/levels_data.h`, `src/drumkit.cc`):
  - `-inst tam-tam`: 36" spun-bronze plate (`R = 457 mm, h = 2.0 mm`, ~1500 modes to 10 kHz, ~97 von Kármán
    core modes to 650 Hz, >20 s low-band T60) struck off-centre with a heavy 220 g fleece beater (~5 ms Hertz
    contact, `f_cut ~ 98 Hz`) so highs bloom via von Kármán cascade 0.3–1.0 s after the stroke.
  - `-inst suspended-cymbal`: 18" thin orchestral suspended cymbal with soft yarn-mallet single strokes and
    held alternating two-mallet crescendo roll on keys `58 / 83`.
  - `-inst clash-cymbals`: 18" symphonic clash pair (`1.45 mm`) with glancing bronze-on-bronze micro-clashes
    and chest choke on key `58`.
  - Orchestra kit routing (`PJ_ORCH_CYMBALS`, default `1`): `55 -> suspended-cymbal`, `57/59 -> clash-cymbals`,
    `88 -> tam-tam` (`0`: kit crashes as before).
- **Triangle corner roll & orchestral sizes** (*Percussion* #7 — `src/metalperc.h`, `src/metalperc.cc`):
  `PJ_TRI_ROLL` (default `1`, key `82` held corner roll at 16–20 alternations/s between adjacent inner faces
  evened within ±1.5 dB) and `PJ_TRI_SIZE` (`small` 0.45 m / `medium` 0.57 m default / `large` 0.66 m).
- **Real built viola body for Baroque/Classical orchestral & chamber repertoire** (*Violin and viola* #6 —
  `src/bass.cc`): `PJ_VIOLA_REAL` (`auto` default: uses the built 410 mm viola body, A0 ~225 Hz / B1 ~356 &
  427 Hz, when `pieceEra()` is Baroque or Classical, while keeping the owner's ideal viola in solo & Romantic
  playing; `1`/`on`: always real; `0`/`off`: always ideal).
- **Steel pan per-register 3rd partial & velocity-brightening rubber tip** (*World* #11 — `src/modalinst.cc`):
  `PJ_PAN_VOICE` (default `1`: tunes the 3rd partial to 3× with `x0*x1 <-> x2` quadratic coupling on low notes
  E3..E4 and 4× from F4 up, and compresses the rubber tip onto the wood core with velocity `(vel/80)^2.2` so
  contact time drops from ~3.4 ms at v40 to ~0.97 ms at v120).
- **Taiko rim (`ka`) and damped (`tsuku`) strokes** (*World* #10 — `src/modalinst.cc`): `PJ_TAIKO_KA` (default
  `1`: upper keys `>= 70` play the oak bachi rim stroke `ka` with centroid > 1.5 kHz; `hold_` damps head strokes
  into a short `tsuku`).
- **Jazz ballad saxophone vibrato & blues/R&B growl** (*Saxophones* #4 — `src/reedplayer.cc`):
  `PJ_SAX_BALLAD_VIB` (default `1`: late-blooming wide slow jaw vibrato ±20–30 c at ~5 Hz in jazz ballads) and
  `PJ_SAX_GROWL` (default `1`: 25–40 Hz vocal-cord throat growl on hard accented notes in amped/jazz playing).
- **Stopped horn & orchestral straight mute** (*Brass* #5 — `src/performer.h`, `src/horn.h`, `src/horn.cc`,
  `src/hornplayer.h`, `src/midifile.cc`, `src/musicxml.cc`): `Performer::setMute` wired to MIDI CC 67 and
  MusicXML `con sord.`/`gestopft`/`stopped`/`bouché` spans (`PJ_HORN_STOPPED=1` on horn: 950 Hz HP + 2.8 kHz
  +10 dB nasal buzz, -11..-27 dB under 500 Hz; trumpet/trombone/tuba straight mute: 1050 Hz HP + 2.1 kHz +8 dB;
  `PJ_MUTE_STRAIGHT` `auto` default shapes GM 60 `muted-trumpet` brighter in non-jazz orchestral pieces while
  leaving Miles Davis Harmon mute intact in jazz/pop/ballads and solo tests).
- **Wurlitzer 200A reed electric piano (`-inst electric-piano-reed`)** (*Electric* #3 — `src/reedpiano.h`,
  `src/reedpiano.cc`, `src/voicing.cc`, `src/instruments.cc`, `src/levels_data.h`, `src/midifile.cc`):
  fixed pickup polarity & calibration (`PJ_REEDPIANO_PICKUP=1`: `u = (x + x0) / w` at `x0 = 0.25 w` so pp
  stays sweet/fundamental-led (`H2 = -25 dB` at v20) while hard blows cross the slot for monotonic asymmetric
  bark (`H2 = +4.6 dB, H3 = +1.5 dB` at v110)), added asymmetric BJT preamp soft-clip + 200A twin oval speaker
  voicing (`PJ_REEDPIANO_SPEAKER=1`: 120 Hz HP, 2.8 kHz +4 dB presence, 5.8 kHz LP, zero DC) and 12/35 ms
  LED/LDR tremolo at 5.7 Hz, switched tuning to `tunedHz(midi)` for `-pitch`/maqam, wired `articulate()`/
  `Tube::resetAir()`/K3–K4 knobs, and registered `"electric-piano-reed"` in `voicing.cc`, `instruments.cc`,
  `levels_data.h`, and `midifile.cc` (mod wheel & key legato).
- **Tine piano top-octave bell partial** (*Electric* #8 — `src/tinepiano.cc`): `PJ_TINE_TOPBELL` (default `1`:
  uses `0.15 * ms` for upper modes `n >= 1` since the tuning spring sits near mode 2's node ~0.78 L, restoring
  +8.4 dB at C6 and +11.1 dB at C7 on the 5.8–9× bell partial while leaving mode 0 and regulation untouched).
- **Purer guitar natural harmonics at 5th and 7th frets** (*Guitars* #12 — `src/guitarinst.cc`): `PJ_GHARM_PURE`
  (default `1`: scales touch damping rate by `1 / sin^2(pi / n)` and fingertip scatter by `2 / n` so `n = 2` is
  unchanged while `n = 3, 4, 5` suppress lower partials ≥ 35 dB).
- **Double bass era steel strings & velocity-brightening pluck** (*Guitars & basses* #4 — `src/bass.h`,
  `src/bass.cc`, `src/bassinst.cc`): added `steelBassStrings()` (Spirocore-style rope-core steel, 270–285 N,
  low internal damping for > 2 s E1 sustain and open upper partials) selected via `PJ_BASS_STRINGS` (`auto`
  default: steel in `ampedPiece() || popPiece()`, gut in jazz/acoustic/solo; or forced `steel`/`gut`), plus
  `PJ_BASS_PLUCK_BRIGHT` (default `1`: velocity-scaled bridge shift, pad compression, and release edge so
  double-bass pluck brightness rises strongly from pp to ff).
- **Free reeds brighten with pressure, wider accordion range & non-choking harmonica high notes** (*Keyboards*
  #4 — `src/accordion.h`, `src/accordion.cc`, `src/harmonica.h`, `src/harmonica.cc`):
  - `PJ_ACC_BRIGHT_P=1`: raised accordion `closeP` from 1.5 to 2.4 kPa (`PJ_ACC_CLOSEP`) so ff bellows stop
    choke-darkening the tongue, and modelled the pressure-opening leather valve / reed-block aperture (accordion
    950 Hz..14 kHz, bandoneon 280..1350 Hz) so energy above 2.5 kHz rises monotonically from v30 to v127.
  - `PJ_ACC_DYN_WIDE=1`: widened accordion bellows span (`130..2405 Pa` vs `220..2200 Pa`) giving ~21.5 dB
    dynamic range v30..v127 (target ≥ 18 dB).
  - `PJ_HARP_BRIGHT_P=1`: raised harmonica high-register stiffness exponent (`f^0.28` vs `f^0.17`) so C6 stops
    choking at v127, and added a pressure-opening lip/slot filter (1.5..16 kHz) for monotonic >2.5 kHz lift.
- **Organ one-registration trios, Swell tuned to Hauptwerk, treble flue transient & pitch log** (*Keyboards*
  #9, #10, #13 — `src/organplan.cc`, `src/organ.cc`, `src/midifile.cc`):
  - `PJ_ORGAN_TRIO_ONE=1`: Bach trio sonatas keep one registration of equal-weight flutes/mutations for the
    entire movement (no mid-movement manual swaps and no heavy Principal shouting over the Positiv flute).
  - `PJ_ORGAN_SWELL_TUNE=1`: tunes the Swell to the Hauptwerk at playing temperature (`PJ_SWELL_WARM` default
    `0.0` °C) with tighter unison drift (`0.045 Hz` rank/pipe, `0.04 Hz` Gedackt) so dry `-inst organ` C4/C5
    unison swing stays ≤ 3 dB instead of 9–10 dB.
  - `PJ_ORGAN_TREBLE_TRANSIENT=1`: boosts treble flue speech consonant (`puff` & `chiff` above C5) on
    Gedackt/Rohrgedackt/Principal/Flute so C5–C6 attacks speak crisply instead of starting like a sine wave.
  - Organ startup log in `src/midifile.cc` now prints concert pitch (`a' = %.1f Hz`) for both dispositions.
- **Synth velocity balance for GM 39/40/81/82** (*Electric* #7 — `src/lead.h`, `src/lead.cc`):
  `PJ_SYNTH_VELBAL=1` widens filter cutoff sensitivity (`velCut` `12 -> 22` semitones) and internal VCA velocity
  span (`0.28 + 0.72 * velAmt_`, ~10.5 dB from v20 to v127) on `synth-bass-1/2` (and clean variants),
  `lead-square`, and `lead-saw`.
- **Slap bass DI share, peak headroom & louder pop** (*Guitars & basses* #1 — `src/ebass.cc`, `src/guitaramp.cc`):
  `PJ_SLAP_RIG=1` stops overwriting `slapDi`'s 75 % and `slapSquash`'s 80 % DI blend with `bassDiShare()`'s
  non-jazz 20 %, boosts pop pull depth (`PJ_SLAP_POPBOOST`, `1.22x`), and tightens `slapDi`'s FET compressor
  (`6:1`, threshold `0.045`, attack `0.4 ms`, makeup `2.8`) so pop peaks match/lead thumbs without tripping a
  −7.9 dB master limiter dip.
- **22" Ride cymbal sustain** (*Drums* #6 — `src/cymbal.cc`): `PJ_RIDE_RING` (default `1.35`; `1.0` prior
  behaviour) divides the 22" ride's loss curve so 1–4 kHz T60 reaches ≥ 4.5 s (matching/exceeding crash
  sustain).
- **Cowbell steady level across mouth, body & crown** (*Drums* #8 — `src/metalperc.cc`): `PJ_COWBELL_EVEN=1`
  lifts top-zone strike speed (`1.9 -> 2.45`), tip mass (`7 -> 11 g`), and upper wall excitation (`1.0 -> 1.5`)
  with `kLowBody = 0.42` / `kLowCrown = 0.28`, closing the 13.9 dB drop between mouth and body/crown while
  keeping top strokes brighter and drier than mouth strokes.
- **Saxophone mouthpiece voicing by style** (*Saxophones* #10 — `src/reed.h`, `src/reed.cc`):
  `PJ_SAX_MOUTHPIECE` (`auto` default, `jazz`/`baffle`, `classical`/`chamber`, `off`) adds a post-bore RBJ
  biquad on saxophones (`+4.5 dB` at 2.9 kHz Q 0.9 baffle in jazz/pop/rock/R&B; `-1.5 dB` at 3.0 kHz Q 0.8
  large chamber in classical repertoire, giving ~5.5–6 dB contrast across 2–4 kHz while leaving calibration,
  pitch, and neutral `-seq` untouched).
- **Nylon guitar nail brilliance & treble sustain** (*Guitars* #5 — `src/guitar.cc`, `src/guitarinst.cc`):
  `PJ_NYLON_VOICE=1` lowers plain-nylon treble damping (`l0` `1.6..2.0 -> 1.25..1.45`, `l1` `0.30..0.36 ->
  0.16..0.18`) so E5 holds −20 dB past 1 s and 2–4 kHz stays open, and engages classical flesh+nail attack
  from `mp` upward (`(v - 0.14) / 0.56`, ceiling `0.92` fingers / `0.65` thumb) while keeping `pp` warm flesh.
- **Bossa & fingerstyle block pinch** (*Guitars* #3 — `src/guitarinst.cc`): `PJ_GUITAR_PINCH=1` plays 3–4 note
  chords on bare-hand guitars over a held thumb bass (or 3-note treble blocks ≥ G3) as simultaneous *i-m-a*
  block pinches (`1.5–4 ms` spread, zero up-strokes, no sequential-run strumming) instead of alternating strums.
- **Solo & Delta blues reading** (*Guitars* #11 — `src/bassplan.cc`): `PJ_BLUES_SOLO=1` tracks bass downbeat
  roots even when `band` is empty and recognises blues colour (`b3`, `b5/#4`, `b7`) over strong I-IV-V harmony
  (`bassBars >= 8`, `sh >= 0.90`, `sv >= 0.12` or `blueShare >= 0.10`), allowing sparse-comping blues and
  one-chord Delta boogies to read as blues.
- **Deader conga closed-mute tone** (*Drums* #4 — `src/handdrum.cc`): `PJ_CONGA_MUTE_DEAD=1` presses the
  closed-tone conga mute firmer and longer (`muteForce × 1.35`, `muteTime × 1.25`, `muteDamp × 1.50`) so the
  closed conga's 451 Hz partial damps under 0.08 s T60.

Builds (`make -j3`), `tools/test.py`, `make -j3 seedaudit && tools/seedaudit.py`, and owner A/B listening
pairs remain to be run in a host shell with `g++` and `libasound.so.2` (this snap environment lacks both).

---

## 1. Audit: items listed "Not done" in `OrchestraReview.md` that are already in the tree

Several items listed under **Not done** in `OrchestraReview.md` were already implemented by other sessions
since the frozen 2026-12-11 binary was measured. Check these before starting duplicate work:

| Review item | Status in tree (`213a5fb`) | Where |
|---|---|---|
| *Cello/section* #1, *Across* #2: Section bass anti-phase in mono | **Done** (`PJ_ROOM_BASSMONO` 160 Hz, `PJ_ROOM_BASSMONO_LATE` 90 Hz, 4th-order Butterworth side high-pass) | `src/room.cc:118-138`, `:1184-1195` |
| *Cello/section* #4: Hall low-frequency colouring (16 delay lines) | **Done in part** (`PJ_ROOM_DENSE` 32 lines, default 1) | `src/room.cc:139-146` |
| *Flute/clarinet* #2: Clarinet throat B♭ +12 dB | **Done** (`clarinet-row1211`, key 68 lowered from +8.2 to +1.0 dB) | `src/gmkeys_data.h:135` |
| *Timpani/percussion* #4 (in part): Timpani (1,2) fixed 1.2 s decay clanging at C4/D4 | **Done** (`PJ_TIMP_12DECAY`, default 1: log-linear 2.5→0.5 s over ka 1.82→2.07, clamped 0.5–1.2 s) | `src/timpani.cc:130-136` |
| *Timpani/percussion* #12 (in part): `streamSeed` for timpani & stale comments on `PJ_TIMP_BEND`/`PJ_CYM_NL` | **Done** | `src/timpani.h:138,152,169`, `src/cymbal.h:28-32` |
| *Together* #2 & #11 (in part): Substring `rit` matching "con spirito", `calando`, `caesura` as pause, tempo words | **Done** (`hasExactWord("rit")`, `calando`, `PJ_MXL_CAESURA`, word-tempo reading & guessed tempo) | `src/musicxml.cc:482,1119,1185,1216,1301-1458` |
| *Together* #4: Track names (Timpani, Soprano/Evangelist/Coro) and BWV/HWV/TWV/BuxWV/RV Baroque detection | **Done** (`PJ_TRACK_NAMES`, `director.cc` catalogue check) | `src/midifile.cc:534-541,3379`, `src/director.cc:117-121,238` |
| *Round 2* keyboards #5, #12, #13 & guitars (nylon nail edge/stretch, flamenco, bossa, harpsichord Werckmeister III & buff stop, tango, harmonica soft starts, organ treble puff) | **Done and heard** (`d07aecd`) | `src/harpsichord.cc`, `src/accordion.cc`, `src/harmonica.cc`, `src/organ.cc`, `src/guitar*.cc` |

---

## 2. Implementation designs ready to build

Every design below is gated by a `PJ_*` knob (default `1`; `0` restores prior behaviour bit-for-bit) so A/B
listening pairs can be rendered from a single binary.

---

### Design A: Tubular bells dynamic range (*Timpani/percussion* #2, *Across* #1)

#### Root cause
Bar instruments are `oneVoice()` and have no row in `src/velgain_data.h`, so their dynamic range comes
entirely from `BarsPlayer::stroke()` (`src/barsinst.cc:178-201`):
```cpp
const double v = std::clamp(velocity, 1, 127) / 127.0;
const double speed = scale * (d.speedLo + (d.speedHi - d.speedLo) * std::pow(v, 1.5))
                     * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0));
```
For `tubular-bells` (`src/bars.cc:661`):
- `d.speedLo = 0.5`, `d.speedHi = 3.0` → at `v = 20`, `speed = 0.656 m/s`; at `v = 80`, `speed = 1.750 m/s`;
  at `v = 127`, `speed = 3.000 m/s`.
- At `velocity >= 100`, `faceFor()` switches to the wood face (`face = 1`), and `BarsPlayer::stroke()`
  multiplies speed by `PJ_BELLS_HARD_EASE = 0.75` (`src/barsinst.cc:184,197`), cutting `v = 127` down to
  `2.25 m/s`.
- Net v20→v127 strike-speed ratio is only `2.25 / 0.656 = 3.43` (**10.7 dB** on impulse, ~11.8 dB measured
  with the brighter wood face), and RMS actually dips at the v99→v100 face transition.

#### Proposed change
1. **`src/bars.h` (`BarDesign`):** add four defaulted fields (bit-identical for untouched designs):
   ```cpp
   double speedPow = 1.5;                             // velocity exponent for strike speed
   double velStiffLo = 1.0, velStiffHi = 1.0;         // face-0 contact stiffness scale at v->0 and v=1
   double velStiffPow = 1.5;                          // velocity exponent for stiffness curve
   ```
2. **`src/bars.cc` (`tubularBellsDesign()`):** under `PJ_BELLS_DYN` (default `1`; `0`: old `0.5 / 3.0 / 1.5`):
   - `d.speedLo = 0.09; d.speedHi = 3.8; d.speedPow = 1.80;`
     (At GM calibration `v = 80`: `speed = 1.705 m/s` vs old `1.750 m/s`, keeping the mf level within `0.5 dB`
     so `gmlevel_data.h` and `gmkeys_data.h` remain valid.)
   - `d.velStiffLo = 0.35; d.velStiffHi = 1.40; d.velStiffPow = 1.0;`
     (Rolled rawhide compresses more tightly on harder blows; wood face `face == 1` keeps its own `K2`.)
3. **`src/barsinst.cc` (`BarsPlayer::stroke()`):**
   - Replace `std::pow(v, 1.5)` with `std::pow(v, d.speedPow)`.
   - Default `PJ_BELLS_HARD_EASE` to `0.85` when `PJ_BELLS_DYN > 0` (else `0.75`), removing the dip at
     `v = 99 → 100`.
   - When `(d.velStiffLo != 1.0 || d.velStiffHi != 1.0)` and `!(face == 1 && d.key[key].mallet2 > 0)`:
     multiply `hard` by `d.velStiffLo * std::pow(d.velStiffHi / d.velStiffLo, std::pow(v, d.velStiffPow))`.

#### Python ODE verification (C5 tube, 12 bending modes, Hertz contact `src/bars.cc:1070-1093`)
| Velocity | Face | Old peak / RMS / centroid | New peak / RMS / centroid |
|---|---|---|---|
| v20 | 0 | +0.3 dB / −7.8 dB / 1344 Hz | −17.2 dB / −25.2 dB / 1019 Hz |
| v40 | 0 | +3.5 dB / −5.1 dB / 1442 Hz | −4.1 dB / −12.3 dB / 1175 Hz |
| v64 | 0 | +8.5 dB / −0.7 dB / 1424 Hz | +4.9 dB / −3.6 dB / 1381 Hz |
| v80 | 0 | +10.6 dB / +1.3 dB / 1458 Hz | +10.0 dB / +0.8 dB / 1427 Hz |
| v99 | 0 | +13.1 dB / +3.7 dB / 1486 Hz | +14.2 dB / +4.8 dB / 1502 Hz |
| v100 | 1 | +14.2 dB / +4.6 dB / 1711 Hz | +16.2 dB / +6.5 dB / 1728 Hz |
| v127 | 1 | +16.7 dB / +7.0 dB / 1732 Hz | +19.8 dB / +10.0 dB / 1757 Hz |

- Peak range v20→v127: **37.0 dB** (target ≥ 28 dB; v80 within 0.6 dB of current).
- Spectral centroid: **strictly monotonic** `1019 → 1757 Hz`.
- **Verify on binary:** velocity sweep at C5 (`v20, 40, 64, 80, 100, 127`, dry, `PJ_PLAY_VELMEDIAN=127`), check
  C3 church bell and G6 carillon bell too; A/B pair on an orchestral chime crescendo (`PJ_BELLS_DYN=0` vs `1`).

---

### Design B: Glockenspiel 5.3× strike balance & Glockenspiel/Xylophone velocity brightness (*Timpani/percussion* #3, *Across* #1)

#### Root cause
1. **Glockenspiel 5.28× partial +20 dB at strike:** In `src/barshape_data.h:123` (G5, MIDI 79), the 3rd bending
   mode (`r = 5.28`) has both higher modal displacement at the centre (`|hit[2]| = 1.82` vs `|hit[0]| = 1.56`)
   and 4.1× stronger radiation (`rad[2] = 3.12e-4` vs `rad[0] = 7.60e-5`). Multiplying by `ω` gives a `+28 dB`
   impulsive ratio (`+21.7 dB` over the first 150 ms). Because `glockenspielDesign()` (`src/bars.cc:274`) uses
   an extremely rigid `K = logLerp(1.5e9, 4e9)` with `m = 0.022 kg`, the contact time is `~0.10 ms` — far
   shorter than the 5.28× period (`0.24 ms` at G5) — so the 5.28× partial is excited at full impulsive strength
   at every velocity, and centroid does not move (`3891 → 3941 Hz`).
2. **Xylophone flat centroid (`1071 → 1120 Hz`):** `xylophoneDesign()` (`src/bars.cc:364`) uses constant
   `K = logLerp(3e8, 8e8)` with no velocity-dependent stiffness (`d.velHard = 0`; only marimba sets `velHard`,
   and `BarsPlayer::stroke()` gates `wound` below C5 anyway).

#### Proposed change
Using the `velStiffLo / velStiffHi / velStiffPow` fields added in Design A:
1. **`src/bars.cc` (`glockenspielDesign()`):** under `PJ_GLOCK_VELHARD` (default `1`; `0`: old `1.5e9..4e9`,
   stiffness scale `1`):
   - Base stiffness scaled with register so contact time tracks `1 / f1` all the way to C8 (avoiding C8
     fundamental roll-off): `k.K = hard * logLerp(4.5e7, 2.5e9, i / (d.keys - 1.0));`
   - Velocity stiffening (phenolic/hard-plastic tip compressing onto its core):
     `d.velStiffLo = 0.30; d.velStiffHi = 2.25; d.velStiffPow = 1.4;`
   - Optional mallet-choice knob `PJ_GLOCK_MALLET` (`0` = default phenolic/plastic-to-bright, `1` = brass
     `×4 K`, `-1` = rubber `×0.25 K`) for orchestral repertoire choice.
2. **`src/bars.cc` (`xylophoneDesign()`):** under `PJ_XYLO_VELHARD` (default `1`; `0`: old `3e8..8e8`,
   stiffness scale `1`):
   - `kLow = hard * 3e8, kHigh = hard * 2.0e9` (in `woodBars` call).
   - `d.velStiffLo = 0.025; d.velStiffHi = 2.0; d.velStiffPow = 1.35;`
   - Check by ear whether `PJ_XYLO_OVERTONE` (currently `1.0`, leaving the tuned 3rd partial at −17..−21 dB
     under the resonator-boosted fundamental at C5) should rise slightly (e.g. `1.5`, +3.5 dB) once heard.

#### Python ODE verification (exact `src/barshape_data.h` tables, first 150 ms / 50 ms centroid)
- **Glockenspiel (`K_base = 5.5e7 → 2.5e9`, `hard = 0.30 × 7.5^(v^1.4)`):**
  - G5 (MIDI 79): centroid `1408 → 2314 → 3429 Hz` (**+144%**); `p3 − p1` drops from `+21.7 dB` to
    `−14.7 dB` (v20), `−3.4 dB` (v80), `+9.6 dB` (v127) (with `4.5e7` base: `≤ +6 dB` even at v127);
    `Δf1(v80) = +1.1 dB`.
  - C6 (MIDI 84): centroid `1556 → 2431 → 3885 Hz` (**+150%**); `Δf1(v80) = +0.8 dB`.
  - G6 (MIDI 91): centroid `1835 → 2460 → 3845 Hz` (**+110%**); `Δf1(v80) = +0.4 dB`.
  - C7 (MIDI 96): centroid `2214 → 2607 → 3642 Hz` (**+64%**); `Δf1(v80) = +0.2 dB`.
  - C8 (MIDI 108): `Δf1(v80) = −0.3 dB` (no top-octave level loss).
- **Xylophone (`K_base = 3e8 → 2.0e9`, `hard = 0.025 × 80^(v^1.35)`):**
  - F4 (MIDI 65): centroid `499 → 796 → 1115 Hz` (**+123%**); `Δf1(v80) = +1.0 dB`.
  - C5 (MIDI 72): centroid `579 → 1020 → 1230 Hz` (**+112%**); `Δf1(v80) = +0.8 dB`.
  - C6 (MIDI 84): centroid `1069 → 1514 → 1845 Hz` (**+73%**); `Δf1(v80) = +0.5 dB`.
  - C7 (MIDI 96): centroid `2138 → 2269 → 2634 Hz` (**+23%**); `Δf1(v80) = −0.2 dB`.

- **Verify on binary:** G5 and C6 velocity sweeps on glockenspiel and C5/C6 on xylophone (`p3−p1 ≤ +6 dB` at
  G5, centroid rise ≥ 30% v20→v127); `tools/test.py` level check; A/B pair on *The Sorcerer's Apprentice* or
  *Danse Macabre* / Mozart *Magic Flute* glockenspiel excerpt.

---

### Design C: Celesta box coupling / T60 and hammer-felt brightness curve (*Timpani/percussion* #9)

#### Root cause
1. **T60 1.4–2× longer than `research/celesta.md:245`:** `celestaDesign()` (`src/bars.cc:144`) defines
   ```cpp
   const double ring[6] = {12, 11, 9, 6, 3, 1.0};  // s to -60 dB at C3, C4 .. C8
   ```
   which feeds `resonator(&k, ..., 6.91 / rg, ...)` (`src/bars.cc:189`). The table literally asks for
   `11 / 9 / 6 / 3 s` at C4/C5/C6/C7 (matching the review's measured `10.9 / 9.0 / 6.0 / 3.0 s`) instead of
   `research/celesta.md:245`'s target `8 / 5 / 3 / 1.5 s`. Lowering `rg` directly increases the physical plate-to-box
   coupling `κ = √(4 ζ_r (ζ_want − ζ_own))` (`src/bars.cc:91`), voicing the resonator up as the review's
   technician asked.
2. **Velocity brightness stepping at v127 (`539 → 872 Hz`):** With `p = 2.5` and fixed `K`, the contact
   duration stays too long to excite the 5.35× plate overtone until `v > 100`, creating a sudden step at v127.

#### Proposed change
In `src/bars.cc` (`celestaDesign()`), gated by `PJ_CEL_VOICING` (default `1`; `0`: old table & stiffness):
- Set `ring[6] = {10, 8, 5, 3, 1.5, 0.8}` (C3..C8), hitting `8 / 5 / 3 / 1.5 s` at C4/C5/C6/C7 directly via
  increased box coupling `κ`.
- Smooth the hammer-felt brightness progression by replacing the steep `p = 2.5` jump with a gentler exponent
  or velocity stiffness curve (`velStiffLo = 0.65, velStiffHi = 2.2, velStiffPow = 1.0`, or `p = 2.0` with
  adjusted `hk`), verifying in `-play` that the C5 centroid rises smoothly across v20, 40, 64, 80, 100, 127
  rather than stepping between v100 and v127.
- Re-check `gmlevel_data.h` / `gmkeys_data.h` at v80 since stronger box coupling raises initial box output
  by ~2 dB (compensate with `resRad` / `PJ_CEL_BOXTILT` or `gmkeys` if needed).

- **Verify on binary:** held-key fundamental T60 at C4..C7 within ±25% of `8 / 5 / 3 / 1.5 s`; monotonic C5
  centroid from v20 to v127; A/B pair on Tchaikovsky *Dance of the Sugar Plum Fairy*.

---

### Design D: Carillon bells nominal-led strike above G5 (*Timpani/percussion* #10)

#### Root cause
In `castBellKey()` (`src/bars.cc:602-653`), treble carillon bells (`midi > 79`, above G5) clamp bell mass at
`M = 12 kg` and clapper mass at `mh = clamp(1.5 * cbrt(M / 2000), 0.25, 6.0) = 0.273 kg` (`:611-612`), with
contact stiffness `carK = 3e9` (`:649`). At G6 (`fs = 1568 Hz`), the resulting Hertz contact time is `~0.36 ms`,
which is longer than the nominal's period (`2 fs = 3136 Hz`, `T = 0.32 ms`) and the superquint's period
(`4704 Hz`, `T = 0.21 ms`). The heavy clapper low-passes out the strike partials while driving the hum and
prime at full strength.

#### Proposed change
In `src/bars.cc` (`castBellKey()`), when `carillon == true`, gated by `PJ_BELLS_CARILLON_CLAPPER` (default `1`):
- Scale the carillon clapper ball mass down with pitch (a real treble carillon clapper is ~40–90 g, not
  273 g):
  ```cpp
  const double mh = carillon && kCarClapper
      ? std::clamp(0.18 * std::pow(830.6 / fs, 1.2), 0.035, 0.25)
      : std::clamp(1.5 * std::cbrt(M / 2000), 0.25, 6.0);
  ```
- Raise `PJ_BELLS_CARILLON` default from `3e9` to `1.5e10` (bare iron on bronze, matching `ironK = 1e10` on
  the hard face) with `hyst = 0.02`.
- Note: `k.rad[m]` already divides by `mh` (`src/bars.cc:636`), so overall impulse loudness stays calibrated!

#### Python ODE verification (G6 carillon bell, MIDI 91, `fs = 1568 Hz`)
- **Old (`mh = 0.273 kg, carK = 3e9`):**
  - `0.0–0.1 s`: hum `52.8`, prime `53.9`, **nominal `52.9`**, superquint `39.9` dB (prime/hum beat nominal).
  - `2.0–2.5 s`: hum `61.5`, prime `57.0`, nominal `42.7` dB.
- **New (`mh = 0.084 kg, carK = 1.5e10`):**
  - `0.0–0.1 s`: hum `51.8`, prime `56.1`, **nominal `60.1`** (**+8.3 dB over hum**), superquint `52.4` dB.
  - `2.0–2.5 s`: **hum `60.5`** (**+10.6 dB over nominal**), prime `59.2`, nominal `49.9` dB.

- **Verify on binary:** G6 strike spectrum `0–0.1 s` (nominal ≥ hum) and tail `2.0–2.5 s` (hum > nominal).

---

### Design E: Orchestral brass vibrato by style and instrument (*Brass* #4, *Across* #5)

#### Root cause
`HornPlayer::render()` (`src/hornplayer.cc:475-478`) notes in its own comment *"a horn player seldom uses it"*,
yet unconditionally uses `vibratoDepth()` — which honours the director's `kCueVibDepth` (`src/director.cc:1862`:
Romantic style puts vibrato on every note ≥ 0.25 s). As a result, solo horn gets ±17 c and solo trumpet gets
±18 c under `-style romantic`, even in Austro-German / Viennese orchestral repertoire where brass play straight.

Meanwhile, `ReedPlayer` (`src/reedplayer.cc:693-698`) already implements the exact architectural pattern for
this using `WindPlayer::wheelVibratoDepth()` (`src/windplayer.h:109`):
```cpp
const bool straight = rp.vib < 0 && !jazzPiece();
const double vib = straight ? wheelVibratoDepth() : vibratoDepth();
```

#### Proposed change
1. **`src/hornplayer.cc` (`HornPlayer::render()` around line 478):**
   Add `PJ_BRASS_STRAIGHT` (default `1`; `0`: legacy vibrato on all styles; `2`: horn straight only, trumpet/trombone
   vibrato kept):
   - In non-jazz, non-pop, non-ballad orchestral/classical/Romantic playing (`!jazzPiece() && !popPiece() && !balladPiece()`):
     - **Horn** (`hornNow`): plays straight (`wheelVibratoDepth()` only, so explicit CC 1 mod-wheel vibrato
       still works!).
     - **Tuba** (`std::strcmp(inst_.name, "tuba") == 0`): plays straight (`wheelVibratoDepth()` only).
     - **Trumpet & trombone**: in Austro-German / Classical / Baroque / Romantic orchestral styles, play
       straight (`wheelVibratoDepth()`) unless `PJ_BRASS_VIB_SCHOOL` selects French/Russian/operatic vibrato
       (or `jazzPiece()` / `balladPiece()` / `popPiece()` is active, where muted-trumpet, trumpet, and trombone
       keep full `vibratoDepth()`).
   - Check `#include "popmode.h"` and `jazzPiece()` / `balladPiece()` declarations (`src/director.h` or
     `src/midifile.h` — verify where `jazzPiece()` and `balladPiece()` are declared in `src/director.h` before
     compiling).
2. **Double-check `tools/test.py`:** check whether any brass vibrato test renders without `-style` or expects
   vibrato via CC 1 vs director cues, so we don't break existing tests (tests using CC 1 still work via
   `wheelVibratoDepth()`!).
3. **Verify on binary:** `phrase_horn_65.mid` and `phrase_trumpet_72.mid` with `-style romantic` → held-note
   pitch peak-to-peak ≤ 4 c; jazz trumpet/trombone files still vibrate; A/B pair on a Brahms/Bruckner horn or
   trumpet solo.

---

### Design F: Unison and doubled lines equal (*The orchestra together* #5)

#### Root cause
In `src/voicing.cc:238-254` (`planVoicing`, the across-parts pass for quartets / chorales / brass choirs):
```cpp
const bool top = above == 0, bass = below == 0 && !top;
const bool tune = nt[i].ch == melody;
double db = top ? (tune ? 3.0 : 1.0) : bass ? (tune ? 0.0 : -0.5) : (tune ? 0.0 : -2.0);
out[i] += k * db;
```
When all four voices of a quartet play in unison/octaves (e.g. Beethoven op. 18/1 opening: Violin I = F4,
Violin II = F4, Viola = F3, Cello = F3):
- Violin I (`melody`) gets `+3.0 * k` (`+2.0 dB`),
- Violin II (same pitch F4!) gets only `+1.0 * k` (`+0.67 dB`),
- Viola and Cello (same pitch class F3!) get `-0.5 * k` (`-0.33 dB`),
and additionally `src/busylight.cc:327` (`const double role = n.climax ? 0.3 : n.melody ? 0.5 : 1.0;`)
lightens non-melody parts twice as much as Violin I during busy/simultaneous spans, compounding the gap to
Violin II −6.4 dB, Cello −8.2 dB, Viola −13.5 dB.

#### Proposed change
1. **`src/voicing.cc` (`planVoicing`, lines 238-254):** gated by `PJ_VOICING_UNISON` (default `1`; `0`: old):
   - While scanning `with`, track:
     - `bool allOctave = true;` (`allOctave &= (nt[j].key % 12) == (nt[i].key % 12);`)
     - `bool doubledMelody = false;` (true if another sounding channel in `with` is `melody` and plays the
       same key or octave, `(nt[j].key % 12) == (nt[i].key % 12)` — or exact unison `nt[j].key == nt[i].key`).
   - If `allOctave` (every sounding part plays the same pitch class in unison or octaves, e.g. Beethoven op.
     18/1 bars 1–4): **no voice hierarchy**, set `db = 0.0` for all parts!
   - If not `allOctave`, but a non-melody part is in exact unison (`nt[j].key == nt[i].key`) with `melody` on
     `top`: treat `tune = true` (give it the same top lift as the melody part it doubles).
2. **`src/busylight.cc` (or `src/midifile.cc:5191`):** check whether `LightNote::melody` should also be set
   on notes doubling the melody in unison/octaves (or check op. 18/1 opening in `PJ_VOICING_LOG` / `-only`
   renders first to see how much of the −6.4 dB came from `voicing.cc` vs `busylight.cc` vs `director.cc`
   phrase lines).
3. **Verify on binary:** render Beethoven op. 18/1 opening (first 4 s) with `-only 1..4` and check A-weighted
   levels over `0–1.6 s`: Violin II within 1.5 dB(A) of Violin I, viola and cello within 4 dB(A).

---

### Design G: Trombone glissando position planner (*Brass* #8)

#### Root cause
`HornPlayer::applyNote()` (`src/hornplayer.cc:266`) always chooses `played(note_)->holes` (the calibration's
single preferred position from `kTromboneNotes` / `kTromboneAlt`). For F3 → B♭3:
- F3's default is `{"1o", 3}` (1st position, partial 3), and B♭3's default is `{"1o", 4}` (1st position,
  partial 4).
- Both are in 1st position! So the slide cannot move; the player bends lips +2 semitones and then jumps 3
  semitones to the next partial.
- Yet `src/brass.cc:353` **already has** `kTromboneAlt[F3] = {"6o", 4}` (6th position on partial 4), which
  glides cleanly along the 4th partial all the way from 6th position to 1st position (`{"1o", 4}`)!

#### Proposed change
1. **Shared-partial position helper (`src/brass.cc` / `src/hornplayer.cc`), gated by `PJ_TROMBONE_GLISS` (default `1`):**
   - Given a trombone note `n` (C2..F5, `inst_.design->notes` and `inst_.design->alt`), enumerate its candidate
     `(holes, partial)` pairs: primary `notes[n - lo]`, alternate `alt[n - lo]` (if non-null), plus any slide
     position `pos ∈ 1..7` on a partial `p ∈ {2, 3, 4, 5, 6, 7, 8}` whose sounding pitch (`openPitch(p) - (pos - 1)`)
     equals `n` (with valve `'o'` open, or `'A'..'G'` with trigger `'x'` for low notes).
   - **On a glide into `note_` from `prevNote_` (`gliding() && horn_.hasSlide()`):**
     - Look for a valid `(holesFrom, holesTo)` pair sharing the **same partial `p`** and same valve state
       (`'o'` or `'x'`).
     - If `prevNote_` is already playing on partial `p`, choose the destination `holesTo` on partial `p`
       immediately in `HornPlayer::applyNote()`.
     - In `-play` (lookahead in `src/midifile.cc` or `Performer::glissNext` cue on the starting note of an
       overlapping glide pair): if the upcoming note is a trombone glide whose shared partial requires the
       *starting* note to take an alternate position (like F3 in `"6o"` for F3→B♭3, or B♭2→F3), start the
       first note in `holesFrom` so the entire glissando stays on one partial with continuous slide motion!
2. **Verify on binary:** render `gliss_trombone.mid` (F3→B♭3 and B♭2→F3 overlapping glides) and check pitch
   track every 25 ms: monotone with no step > 0.5 semitone per 25 ms.

---

### Design H: Timpani drum windows with overlap & smooth high-ka decay (*Timpani/percussion* #4)

#### Root cause
In `src/timpani.cc:22-24` and `:103, 124`:
```cpp
constexpr Size kSizes[] = {
    {32, 0.406, 36, 44}, {29, 0.368, 45, 49}, {26, 0.330, 50, 54},
    {23, 0.292, 55, 58}, {20, 0.254, 59, 64},
};
const double tMain = std::max(0.6, 1 / (0.25 + 0.83 * std::pow(ka11, 8)));
```
1. The fixed non-overlapping windows push F#3 (MIDI 54) onto the 26" drum (above its published F3 top),
   B♭3 (MIDI 58) onto the 23" (above A3), and C#4–E4 onto the 20" (above C4).
2. Because `ka11^8` explodes past `ka = 1.05`, the (1,1) T60 plunges from 1.76 s (D3) to 0.66 s (F3) on the
   same drum and hits the flat `0.6 s` floor for every key from F3 to D4.

#### Proposed change
In `src/timpani.cc`, gated by `PJ_TIMP_WINDOWS` (default `1`):
1. Adjust drum assignment boundaries so each key sits in the middle-to-upper sweet spot of its kettle (matching
   `research/timpani.md` §1.1):
   - 32": C2–G#2 (36–44) — or A2 (45) preferred on 29"
   - 29": A2–C#3 (45–49) (with overlap down to F2=41 if 32" is busy)
   - 26": D3–E3 (50–52) (F3=53 and F#3=54 move up to the 23"!)
   - 23": F3–A3 (53–57) (B♭3=58 moves up to the 20"!)
   - 20": B♭3–C4 (58–60, extended to E4=64 only if requested)
   - When choosing a drum for a note (in `TimpaniModel` / `TimpaniPlayer` drum picker), prefer an already-tuned
     kettle whose extended range covers the key, then a free kettle in its sweet spot, avoiding unnecessary
     instant retuning on a ringing kettle.
2. Replace the cliff-edge `ka^8` past `ka = 1.05` (`src/timpani.cc:103, 124`):
   - Keep `1 / (0.25 + 0.83 * pow(ka, 8))` for `ka <= 1.05`, and match value + log-slope smoothly above
     `ka = 1.05` with a gentler power (e.g. `ka^3` radiation transition) and a lower floor (`0.45 s` at the
     piccolo top) so adjacent semitones never step by > 1.5× in T60.
3. **Verify on binary:** per-key T60 sweep E2..C4 — no adjacent semitone ratio > 1.5×; at C4, `(1,1)+(2,1)`
   energy ≥ `(1,2)` energy in `0.15–1.15 s`.

---

### Design I: Remaining hand-composed seeds against `CLAUDE.md` (*Round 2 Across* #8)

`grep -rn "<< 32" src/` at `213a5fb` shows four remaining hand-composed seeds that are **not** marked
`kept: src/rng.h` nor wrapped in `familySeed(...)`:
1. `src/harmonica.h:142`: `rng_.reseed((uint64_t(1234567) << 32) | s);`
2. `src/choir.h:175` & `src/choir.cc:186`: `Rng rng_{uint64_t(9157) << 32};` and `rng_.reseed((uint64_t(9157) << 32) | s);`
3. `src/cymbal.h:257`: `rng_.reseed((uint64_t(52361) << 32) | s);`

Note also `src/reedplayer.cc:120-121` and `src/player.cc:425` still pass legacy `(s << 32) | tag` into
`familySeed(...)`; check `src/rng.h` whether `familySeed` is still needed or can be switched straight to
`streamSeed(Stream::k..., s)` once re-verified.

#### Proposed change
- Append three new entries to the end of `enum class Stream` in `src/streams.h` (never reusing or renumbering):
  - `kHarmonicaPlayer`, `kChoirPlayer`, `kCymbalPlayer`.
- Replace the four lines above with `streamSeed(Stream::k..., s)` (and `0` in `choir.h:175`).
- **Verify on binary:** `make -j3 seedaudit && tools/seedaudit.py --programs ...` reports 0 collisions.

---

## 3. Suggested execution order (when `g++` and `libasound.so.2` are available)

1. **Batch 1 (Chromatic percussion — `src/bars.h`, `src/bars.cc`, `src/barsinst.cc`):** Designs A, B, C, D
   together (all share the `BarDesign` speed/stiffness fields). Build with `make -j3`, verify with a Python
   measurement sweep on tubular bells C5, glockenspiel G5/C6/C8, xylophone F4/C5/C6, celesta C4..C7, and
   carillon G6, run `tools/test.py`, and render A/B pairs (10–25 s, diff at 2 s) for the owner.
2. **Batch 2 (Orchestral brass & ensemble balance — `src/hornplayer.cc`, `src/voicing.cc`, `src/timpani.cc`):**
   Designs E, F, H (plus G for trombone glissando). Verify `phrase_horn_65.mid` / `phrase_trumpet_72.mid`,
   Beethoven op. 18/1 opening levels, timpani T60 table, and `gliss_trombone.mid`; render A/B pairs.
3. **Batch 3 (Hygiene — `src/streams.h`, `src/harmonica.h`, `src/choir.h`, `src/choir.cc`, `src/cymbal.h`):**
   Design I + `make -j3 seedaudit && tools/seedaudit.py`.

---

## 4. Risk and opportunity analysis per step

### Summary matrix

| Step | Musical opportunity | Technical / regression risk | Effort | Recommended priority |
|---|---|---|---|---|
| **A. Tubular bells dynamic range** | **High** (11.8 → ~35 dB; real ppp–fff chimes) | **Medium** (table drift in `velresponse_data.h` / `decay_data.h`; soft-end audibility) | Low | 1st (Batch 1) |
| **B. Glockenspiel 5.3× & xylophone velocity brightness** | **Very high** (removes +20 dB clang on glockenspiel; restores velocity timbre on both) | **Medium–High** (owner may prefer brighter/brassier glockenspiel; `gmkeys_data.h` / `velresponse_data.h` drift) | Low–Med | 1st (Batch 1) |
| **C. Celesta box coupling & felt curve** | **Medium** (fixes 1.4–2× over-long tail and v127 brightness step) | **Medium** (louder box attack ~+2 dB; `decay_data.h` tail table & `tools/test.py` damper check) | Low | 1st (Batch 1) |
| **D. Carillon nominal-led strike (> G5)** | **Medium** (fixes "sine an octave low" above G5) | **Low** (confined to MIDI > 79; `rad` already normalises by `mh`) | Low | 1st (Batch 1) |
| **E. Orchestral brass vibrato by style** | **High** (removes unidiomatic ±17–18 c wobble in Brahms/Bruckner/Romantic) | **Medium** (style misclassification: operatic/French/ballad solos played too straight; owner taste) | Low | 2nd (Batch 2) |
| **F. Unison & doubled lines equal (`voicing.cc`)** | **High** (fixes −6.4 dB Violin II gap in quartets & orchestral unisons) | **Medium** (`tools/test.py:1135` SATB `voicing_all` test; `busylight.cc` may still hold half the gap) | Low–Med | 2nd (Batch 2) |
| **G. Trombone glissando position planner** | **Medium–High** (continuous slide glissandi instead of lip-bend + 3-semitone jump) | **High** (calibration only tuned primary/alt positions; alt positions may speak/tune differently; lookahead coupling in `midifile.cc`) | Medium | 2nd (Batch 2, after E/F/H) |
| **H. Timpani drum windows & smooth `ka > 1.05` decay** | **High** (eliminates F3–D4 0.6 s cliff & fixes F3/B♭3 kettle choices) | **Medium** (fast passages crossing shifted boundaries can trigger extra drum switches/retuning; `tools/test.py:6126` Orchestra kit timpani pitch check) | Medium | 2nd (Batch 2) |
| **I. Remaining hand-composed seeds (`streamSeed`)** | **Low** (zero audible change unless a hidden collision existed) | **Very low** (only changes PRNG sequence on harmonica, choir, cymbal; check no test pins exact noise draws) | Very low | 3rd (Batch 3, or anytime) |

---

### Detailed analysis by step

#### Step A — Tubular bells dynamic range (`src/bars.h`, `src/bars.cc`, `src/barsinst.cc`)
- **Opportunity:**
  - Directly resolves *Across* #1 and *Percussion* #2: turns a 11.8 dB chime into a ~33–37 dB orchestral chime capable of *ppp* shimmer under strings and *fff* cuts in Tchaikovsky/Berlioz/Mahler.
  - Smooths the v99→v100 rawhide-to-wood face seam (currently an RMS dip) and adds monotonic timbre growth (`1019 → 1757 Hz`).
  - Introduces reusable `speedPow` and `velStiffLo/Hi/Pow` fields in `BarDesign` that Steps B and C immediately share.
- **Risks:**
  - **Table coupling:** `src/velresponse_data.h:14` currently records `tubular-bells` as `{-7.5, -3.5, 0.0, 0.9}` dB at v40/64/100/127 (and `src/decay_data.h:23` has `{-9.1, -5.5, 0.0, 2.2}`). Both `src/voicing.cc` (`velocityForDb`) and `src/midifile.cc` (sforzando velocity lift) read these tables. Leaving them stale after widening the curve by ~20 dB will cause voicing and sforzando lifts to overshoot (e.g. slamming v100→v127 for a requested +1 dB lift, actually delivering +3.6 dB + wood face).
  - **Soft-note disappearance in dense mixes:** dropping v20 by ~17 dB makes very low-velocity GM files (written for the old narrow curve) much quieter on chimes.
  - **Church & carillon bells share `speedLo/Hi/Pow`:** `castBellKey()` (below C4 and above G5) uses the same `BarDesign` speed curve; very low speeds on heavy 2-ton church bells (`mh = 6 kg`) must be checked for single-bounce stability and audibility.
- **Mitigation:**
  - Keep `v = 80` strike speed within 0.5 dB of current (`1.705` vs `1.750 m/s`) so `gmlevel_data.h` and `gmkeys_data.h` stay valid.
  - Refresh `tubular-bells` entries in `src/velresponse_data.h` and `src/decay_data.h` once the curve is approved by ear.
  - Check C3 (church bell), C5 (tube), and G6 (carillon) at v20/40/80/127.

#### Step B — Glockenspiel 5.3× strike balance & Glockenspiel/Xylophone velocity brightness (`src/bars.cc`, `src/barsinst.cc`)
- **Opportunity:**
  - Highest immediate perceptual payoff in Batch 1: fixes the glockenspiel's dominant +20 dB metallic 5.28× attack transient so the fundamental pitch is immediately legible, while keeping a bright, crystalline ff strike.
  - Gives both glockenspiel and xylophone genuine physical mallet-compression brightness scaling (centroid +64% to +150% from v20 to v127 instead of +1% to +5%), answering *Across* #1 and *Percussion* #3 without any fader hacks.
  - `PJ_GLOCK_MALLET` opens an easy path to brass vs phenolic vs rubber mallet choice by repertoire/director later.
- **Risks:**
  - **Owner's ear preference:** a glockenspiel struck with brass mallets *does* have a bright, glassy ping; reducing `K` from `1.5e9` to `4.5e7–2.5e9` may sound "too plastic/mellow" on brass-mallet orchestral passages if `K_base` is set too low.
  - **Broadband loudness / GM balance shift:** while `f1(v80)` stays within ±1 dB across the compass, removing 20 dB of 4.1 kHz energy from G5's first 150 ms lowers peak and A-weighted loudness in the bottom octave of the glockenspiel (G5–C6), potentially shifting `gmkeys_data.h` and `gmlevel_data.h` by 2–4 dB there.
  - **Table coupling:** `src/velresponse_data.h:12-13` (`glockenspiel`, `xylophone`) will under-report the widened velocity slope (especially on xylophone, where pp softens sharply) until re-measured.
  - **High-register xylophone fundamental:** C8 (MIDI 108) dropped `−1.3 dB` at v80 in the Python check; pushing `K_base` lower would dull the top octave.
- **Mitigation:**
  - Present a 3-way or pair comparison to the owner (current brass-rigid vs proposed phenolic-to-bright, plus a slightly brighter `1.5× K` option if needed).
  - Verify `tools/test.py celesta()` pitch checks (`struck_cents` on 79, 91, 103 and 65, 89) and re-measure `velresponse_data.h` / `gmkeys_data.h` after ear approval.

#### Step C — Celesta box coupling / T60 & felt brightness curve (`src/bars.cc`)
- **Opportunity:**
  - Brings celesta decays back to its own `research/celesta.md:245` design targets (`8 / 5 / 3 / 1.5 s` at C4..C7) by increasing physical plate-to-resonator coupling `κ`, making arpeggios and fast passages less muddy without artificial damping.
  - Eliminates the sudden v100→v127 timbre jump (`539 → 872 Hz`), giving nuanced *pp–mf–ff* phrasing.
- **Risks:**
  - **Over-coupling / doublet beating:** if `κ` approaches `ζ_r = 0.02` (`PJ_CEL_BOXLOSS`), the plate and box modes split into an audible beating doublet (`research/celesta.md:241-242`). Checking `κ / ζ_r` across C3..C8 is essential (especially at C7–C8 where `rg = 1.5 → 0.8 s`).
  - **Level shift:** stronger box coupling extracts energy faster, raising initial RMS by ~2 dB at C5 (seen in the Python simulation: `-24.1 → -21.7 dB` at v80), which may require compensating `resRad` / `PJ_CEL_BOXTILT` or re-checking `gmlevel_data.h`.
  - **`decay_data.h` & `test.py`:** `src/decay_data.h:17` caches celesta's tail curve for `voicing.cc`'s `soundsOver()`, and `tools/test.py:3320` asserts `held - let > 25 dB` at 0.6 s after note-off (shorter held T60 narrows that margin slightly, though damper decay is much faster so it should still pass easily).
- **Mitigation:**
  - Log `κ / ζ_r` across all 66 keys during initial test build to guarantee `κ << ζ_r` (no split doublet).
  - Level-match A/B listening pairs on *Dance of the Sugar Plum Fairy* so the owner judges decay and colour, not loudness.

#### Step D — Carillon nominal-led strike above G5 (`src/bars.cc`)
- **Opportunity:**
  - Fixes a clear acoustic bug: small bells above G5 currently sound like a sine wave an octave low because the 273 g clapper filters out the nominal (`2 f_s`) and superquint (`3 f_s`). The lighter treble clapper (`~40–90 g`) restores the true strike-note brightness while preserving the long hum tail (`+10.6 dB` over nominal at 2 s).
- **Risks:**
  - **Very low risk:** isolated strictly to `midi > 79` (`carillon == true`) in `tubular-bells`.
  - **Seam at G5 → G#5:** changing clapper mass and `carK` could create a level or brightness jump between the top brass tube (G5) and the first carillon bell (G#5) if `mh` drops abruptly at G#5 (`0.18 kg` at G#5 smoothly approaches the tube's `0.15 kg`!).
  - **Hertz bisection stability:** at very small `mh = 0.035 kg` and very high `carK = 1.5e10` at C8, contact time is ~4–5 samples at 48 kHz; check for aliasing/energy conservation in the discrete Hertz solver at MIDI 108 (C8).
- **Mitigation:**
  - Verify C8 (MIDI 108) contact waveform and peak stability (no NaN/energy blow-up in `-fuzz` and single-key sweep G#5..C8), and check G5→G#5 loudness continuity.

#### Step E — Orchestral brass vibrato by style and instrument (`src/hornplayer.cc`)
- **Opportunity:**
  - Immediately fixes one of the most unidiomatic orchestral flaws (*Across* #5, *Brass* #4): Brahms, Bruckner, Mahler, and Beethoven horn/trumpet solos stop wobbling at ±17–18 c under `-style romantic`, while jazz/pop/ballad brass and explicit CC 1 mod-wheel vibrato remain untouched.
  - Reuses the exact `wheelVibratoDepth()` pattern already proven on the clarinet in `src/reedplayer.cc:696-698`.
- **Risks:**
  - **Style-classifier edge cases:** `jazzPiece()`, `popPiece()`, and `balladPiece()` are heuristic classifiers. A solo jazz ballad without drums/upright bass, or a Puccini/Tchaikovsky/French romantic solo where warm trumpet/horn vibrato *is* idiomatic, could be forced straight if all non-jazz Romantic pieces are clamped to Austro-German straight tone.
  - **Owner's ear preference:** the owner previously rejected narrowing violin/viola high vibrato (`PJ_VIOLIN_VIB_POS`, *"too narrow for my taste"*). While horn vibrato is clearly foreign to Austro-German orchestral playing, the owner might prefer light trumpet/trombone vibrato in Romantic solos (`PJ_BRASS_STRAIGHT=2`, horn/tuba straight only) rather than making all orchestral brass completely straight (`=1`).
  - **Held-note sterility:** *Brass* #12 notes that the dry horn F4 without vibrato moves only 0.3–0.9 c and 0.1 dB in 5 s. Removing vibrato exposes any slight mechanical steadiness in long held horn/trumpet tones until natural wander (*Brass* #12) is gently raised.
- **Mitigation:**
  - Support `PJ_BRASS_STRAIGHT=1` (all orchestral brass straight in Classical/Baroque/Romantic unless CC 1) and `=2` (horn & tuba straight; trumpet & trombone keep reduced/style vibrato), and A/B both against `=0` on a Brahms/Bruckner excerpt AND a lyrical solo trumpet excerpt.
  - Check `tools/test.py` (especially `joins` and `brass`) to confirm no test expects director-driven brass vibrato in Romantic mode.

#### Step F — Unison and doubled lines equal (`src/voicing.cc`, `src/busylight.cc`)
- **Opportunity:**
  - Fixes a conspicuous chamber/orchestral balance flaw (*Together* #5): quartet and orchestral unison/octave openings (like Beethoven op. 18/1 bars 1–4) stop spotlighting Violin I by +6 dB over Violin II playing the exact same notes.
  - Improves doubled woodwind/brass unisons (e.g. flute + oboe or horns 1–4 in unison/octaves) automatically.
- **Risks:**
  - **Partial fix risk (`busylight.cc` / `director.cc`):** `voicing.cc` accounts for `~1.3–2.3 dB` of the Beethoven op. 18/1 gap (`+2.0` vs `+0.67` / `-0.33 dB`), whereas the review measured Violin II at `−6.4 dB`, Cello `−8.2 dB`, Viola `−13.5 dB`. The remainder likely comes from `busylight.cc:327` (`n.melody ? 0.5 : 1.0`), director phrase levels, or instrument base levels. Fixing `voicing.cc` alone might only recover ~2 dB unless `busylight.cc` and `director.cc` are checked on the same op. 18/1 test!
  - **Regression on `tools/test.py:1135` (`voicing_all`):** four-part SATB chorales often contain occasional octave doublings (e.g. soprano + bass on tonic) while alto/tenor play the 3rd and 5th. If `allOctave` is not strictly "all sounding parts share one pitch class", SATB chords could lose their soprano lead and fail `1.2 <= s_ <= 3`.
  - **Intentional octave melody + accompaniment:** in a texture where Violin I + Violin II play an octave melody while Viola + Cello play an accompaniment chord, `allOctave` is false (good!), and only the exact unison/octave partner doubling `melody` should share the melody role—not the inner accompaniment.
- **Mitigation:**
  - Measure Beethoven op. 18/1 with `PJ_VOICING=0` vs `1` and `PJ_BUSYLIGHT=0` vs `1` first to attribute every dB of the −6.4 / −8.2 / −13.5 dB gap before editing.
  - Run `tools/test.py voicing voicing_all` immediately after editing to verify SATB balance is untouched.

#### Step G — Trombone glissando position planner (`src/brass.cc`, `src/hornplayer.cc`, `src/midifile.cc`)
- **Opportunity:**
  - Turns broken, stepped trombone glides (e.g. F3→B♭3 jumping 3 semitones mid-glissando) into genuine single-partial continuous slide glissandi, using alternate positions (`kTromboneAlt`) that are already in `src/brass.cc`.
- **Risks (highest technical risk in this batch):**
  - **Uncalibrated alternate positions:** `Calibration` calibrates each MIDI note on whichever single fingering (`primary` or `alt`) won during calibration—NOT both! Forcing F3 onto `{"6o", 4}` when F3 was calibrated on `{"1o", 3}` may apply the wrong lip/pressure trim (`pressTrim[note_]`, `lipTrim[note_]`) at the start of the glissando, causing a flat/sharp start or failed speech on partial 4!
  - **File lookahead complexity:** choosing `"6o"` for the *first* note of an F3→B♭3 glissando requires knowing before the first note starts that an overlapping glide to B♭3 follows; live MIDI cannot know this ahead of time (live can only pick a matching destination partial on the second note).
  - **Slide travel & trigger limitations:** not all intervals ≤ 6 semitones share a single partial without crossing the F-attachment trigger or running off 7th position (e.g. B2→C3 requires a break or trigger); naive matching could attempt an impossible slide length or trigger click mid-glide.
- **Mitigation:**
  - Restrict the planner strictly to pairs `(from, to)` that share a single partial `p` with the **same** valve state (`'o'` or `'x'`) and both positions in `1..7` (`A..G` with trigger).
  - Check whether `HornPlayer` can either calibrate/store lip parameters per `(note, partial)` or rely on `glideFrequency()` + `glideEar()` (which already steers lips by target frequency during glides!) and verify F3 (`"6o"`, partial 4) speech and tuning across v40/80/120 before enabling by default.

#### Step H — Timpani drum windows & smooth `ka > 1.05` decay (`src/timpani.cc`)
- **Opportunity:**
  - Fixes the unnatural 2.7× T60 drop between D3 (1.76 s) and F3 (0.66 s) and the flat 0.6 s floor across F3–D4, while placing F3 on the 23" and B♭3 on the 20" where real timpanists play them.
  - Adding overlap between adjacent kettles also lays the foundation for *Percussion* #8 (avoiding impossible instantaneous retuning on a ringing kettle).
- **Risks:**
  - **Kettle switching / panning jumps:** moving F3 from 26" to 23" and B♭3 from 23" to 20" shifts those keys' `pan_` (`0.12 * (index - 2)`), head radius, and (0,1) air-spring thump frequency. In pieces where a timpanist alternates D3 and F3, moving F3 to the 23" is actually *more* realistic (two separate drums instead of instant retuning of the 26"!), but any overlap heuristic must avoid ping-ponging a repeated note between two drums.
  - **Decay law above `ka = 1.05`:** lowering the floor below 0.6 s at the piccolo top (C4–E4) while smoothing the transition at `ka = 1.05` must still keep `(1,1) + (2,1)` dominant over `(1,2)` (especially interacting with `PJ_TIMP_12DECAY`).
  - **Regression test:** `tools/test.py:6126` checks Orchestra kit timpani pitches at F2, A2, C3, F3 within ±25 c — moving F3 to the 23" must keep its pitch reading clean.
- **Mitigation:**
  - Run a full chromatic E2..E4 sweep measuring (1,1), (2,1), (3,1), and (1,2) T60 and energy balance, checking that adjacent semitones never jump > 1.5× and that `tools/test.py` passes cleanly.
  - Keep `PJ_TIMP_WINDOWS=0` for direct A/B listening on Beethoven/Brahms timpani passages.

#### Step I — Remaining hand-composed seeds (`src/streams.h`, `src/harmonica.h`, `src/choir.h`, `src/choir.cc`, `src/cymbal.h`)
- **Opportunity:**
  - Brings the remaining four non-`kept` hand-composed `(tag << 32) | s` seeds into full compliance with `CLAUDE.md`'s random-stream rule and prevents latent seed collisions in multi-part renders.
- **Risks:**
  - **PRNG stream shift:** changing seeds slightly alters deterministic micro-scatter (harmonica breath noise, choir scatter, cymbal stroke scatter). Unlikely to fail any acoustic threshold, though any test sensitive to a single lucky/unlucky draw should be re-run.
  - **Enum numbering discipline:** `src/streams.h` entries must strictly append after `kHpsiUnison = 270` (`271, 272, 273`)—never renumber or reuse existing IDs.
  - **Untouched `familySeed` lines:** `src/reedplayer.cc:120-121` and `src/player.cc:425` pass `(s << 32) | tag` into `familySeed(...)`—verify `src/rng.h` before touching those so calibrated/practised wind streams aren't unintentionally re-rolled.
- **Mitigation:**
  - Append `kHarmonicaPlayer = 271`, `kChoirPlayer = 272`, `kCymbalPlayer = 273`, run `make -j3 seedaudit && tools/seedaudit.py` on a full orchestral + choir + harmonica + drumkit battery, and verify 0 collisions and passing `tools/test.py`.



---

## Implemented Batches 12 & 13 (Keyboards, Percussion, Brass, World & Voices)

### Batch 12 — Keyboards, Percussion & Brass

1. **Accordion Stradella left hand (*Keyboards* #12 — `src/accordion.h`, `src/accordion.cc`):**
   - Knob: `PJ_ACC_STRADELLA` (`auto` default, `1` always, `0` off -> bit-for-bit prior `16'+8'` bass).
   - Builds 12 narrow-octave three-reed Stradella chord buttons folded into F3..E4 (MIDI 53..64: `8'` cassotto + `8'` outside + `4'` outside, `pan = -0.5f`) and 12 bass/counterbass octave punch reeds (`4'` in cassotto, C3..B3, `pan = -0.5f`) after the manual keys so the manual RNG & `accordionear` cache stay untouched.
   - In `auto` mode, engages on accordion (`!bandoneon_`) oom-pah accompaniment (bass `< C3` followed within 2 s by a simultaneous chord in `C3..E4`), promoting the chord's first key cleanly and keeping `tools/test.py accordions` solo notes & bellows-turn chord untouched.

2. **10-hole diatonic blues harmonica & hole-limited bends (*Keyboards* #11 — `src/harmonica.h`, `src/harmonica.cc`, `src/bassinst.cc`, `src/levels_data.h`, `src/midifile.cc`):**
   - New instrument `-inst blues-harmonica` (10-hole Richter diatonic, cross-harp key via `PJ_HARP_KEY` or song key in 2nd position, all 10 holes unvalved so blow & draw reeds share each chamber).
   - Automatic hole-bending for diatonic blue notes + physical hole bend limits (`1D: 1 st`, `2D: 2 st`, `3D: 3 st`, `4D: 1 st`, `6D: 1 st`; `8B: 1 st`, `9B: 1 st`, `10B: 2 st`) under `PJ_HARP_BEND_LIMIT` (`auto` default: enforced on `blues-harmonica`, chromatic untouched so `tools/test.py harmonica` passes; `1`: caps chromatic valved holes too; `0`: unlimited).
   - Cupped Green Bullet microphone + tweed tube overdrive (`PJ_HARP_BULLET=auto`, on for `blues-harmonica`, off for chromatic; 220 Hz HPF, +6 dB @ 1.35 kHz crystal peak, 3.4 kHz LPF, asymmetric `fastTanh`, 20 Hz DC blocker -> DC `-299 dB` re rms).
   - Auto-selects 10-hole Richter diatonic in 2nd position for GM 23 in blues files under `PJ_HARP_BLUES_AUTO=1` (`0`: chromatic).

3. **Struck membranes brightness rising monotonically with velocity (*Drums* #2 — `src/sticksnare.h`, `src/sticksnare.cc`, `src/tom.h`, `src/tom.cc`, `src/handdrum.h`, `src/handdrum.cc`):**
   - `PJ_SSNARE_VELBRIGHT=1` (`PJ_SSNARE_WIREBRIGHT=2.2`): uncaps stick-stroke click stiffening past 3.5 m/s (keeping rim-shot cap calibrated) and adds a speed-scaled >3.2 kHz direct wire-slap component (`snare_.wireForce()`).
   - `PJ_TOM_VELBRIGHT=1`: scales stick contact click by `(lastSpeed_ / 1.5)^1.35` (leaving brushes untouched).
   - `PJ_HD_VELBRIGHT=1`: scales hand-drum / bongo / timbale contact click by `((lastSpeed_ / vmax) / 0.45)^1.45`.
   - Turns the inverse `-8..-11 dB` darkening trend into strictly monotonic >2 kHz brightening from v24 to v127 (`0` restores prior code bit-for-bit).

4. **Trombone true slide-position glissando planner (*Brass* #8 — `src/hornplayer.h`, `src/hornplayer.cc`):**
   - Knob: `PJ_TROMB_GLISS=1` (`0`: default fingering).
   - When gliding on a slide instrument, checks `kTromboneAlt` for a destination position on the **same partial and same valve state** (`o` vs `x`) as the source note (e.g. `Bb3 1o -> E3 7o` on partial 4, `D4 1o -> Ab3 7o` on partial 5, `F4 1o -> B3 7o` on partial 6) so the slide sweeps smoothly without breaking across partials; restores the normal fingering on the next non-glide note or release.

### Batch 13 — World & Voices

5. **Highland bagpipe pitch (`PJ_BAGPIPE_A`) & Highland gracing (*World* #3 & #13 — `src/voice.cc`, `src/reedplayer.h`, `src/reedplayer.cc`):**
   - `PJ_BAGPIPE_A` (default `0` = concert pitch `440 Hz` so `bagpipe_drones` stays green; e.g. `475` resamples chanter + all three drones cleanly by `bagA / 440` through `Voice`'s Kaiser-windowed sinc resampler).
   - `PJ_BAGPIPE_GRACING=1`: multi-note Highland gracing queue in `ReedPlayer` implementing **Throw on D** (`G4-D5-C#5-D5`), **Birl** (`G4-A4-G4-A4`), **Doublings** on B/C#/E/F# (`G5-note-D5/F#5/G5-note`), and **Grip** (`G4-D5-G4-note`), falling back to high-G/E single gracenotes (`0`: single high-G/E only).

6. **Shehnai vocalic meend glides & kan grace notes (*World* #shehnai — `src/reedplayer.h`, `src/reedplayer.cc`):**
   - Knob: `PJ_SHEHNAI_IDIOM=1` (`0`: straight oboe-like playback).
   - Adds smooth **meend** pitch glides across slurred/close steps & thirds (`bendCents` up to -200/+120 c), brief 28 ms upper/lower **kan** touch grace notes on detached accents/phrase starts (seeded from `scoopRng_`), and straight non-vibrato tone.

7. **Opera singing school + `PJ_SINGER_STYLE` override (*Voices* #10 & Opera coach #3–4 — `src/jazzsinger.h`, `src/jazzsinger.cc`, `src/singerstyle_data.h`, `src/midifile.cc`):**
   - `PJ_SINGER_STYLE_FORCE=1`: explicit `PJ_SINGER_STYLE` now overrides a score's era (with stderr log) instead of being ignored when `style != kAuto`.
   - New `JazzSinger::kOpera` style (`PJ_SINGER_STYLE=opera`, auto-selected for Verdi/Puccini/Rossini/Bellini/Donizetti/Bizet/Wagner/Mascagni/Leoncavallo/Gounod/Ponchielli/Giordano under `PJ_SINGER_OPERA=1`) with wider operatic vibrato (`PJ_SINGER_OPERA_VIB=1.45`, ~±40 c, early bloom) and sustained epilarynx singer's formant projection (`PJ_SINGER_OPERA_RING=0.55`).

8. **Baritone singer's formant up the range (*Voices* #8 — `src/jazzsinger.cc`):**
   - Knob: `PJ_BARI_FORMANT=1` (`PJ_BARI_RING=0.72`; `0`: unchanged).
   - Smoothly narrows the baritone's epilarynx tube (`Expr::ring` toward `0.3 cm^2`) and lifts upper brightness (`+1.8 dB` tilt) from A2 (MIDI 45) through D3, F3, and A3 so the ~2.5 kHz singer's formant cluster holds its level up the range.


---

## Implemented Batches 14 & 15 (Pianos, Strings, Guitars, Winds, Brass & Electronic)

> Note: `*Keyboards* #1` (bright-piano ff silence at v124–127) was verified via faithful Python simulation of the current tree and confirmed already resolved since the Round 2 frozen binary (matching the post-round note in `OrchestraReview.md:1675-1676`), so all 8 slots below address genuinely open review findings.

### Batch 14 — Pianos, Strings & Guitars

1. **Grand & upright piano realistic ff pitch glide & middle-register ff brightness (*Keyboards* #2 & #5 — `src/piano.cc`):**
   - `PJ_PIANO_GLIDE_REAL=1` (`0`: prior 3× bass rise bit-for-bit): scales `st.glideK` realistically (`PJ_PIANO_GLIDEBASS` default `1.35` vs `3.0` and overall `0.55×`), bringing ff pitch glide from `+12..+16 c` down into the realistic `~+2..+5 c` range across grand and upright A1/C3/C4.
   - `PJ_PIANO_MIDBRIGHT=1` (`0`: prior `napPack` bit-for-bit): fixes the C5 `kMid` (0.3) vs `kHard` (0.5) inversion where fading `kMid` out by `(1 - a2)` actually thickened the nap from `v64` to `v127` (making C5 darker at ff than at f), and continues packing the middle-register nap (`C3..C6`, full `F3..F5`) onto the hard core from `3.5` to `7.0 m/s` (`×0.45` at v127) while leaving `v40..v90` untouched.

2. **Honky-tonk velocity brightness & dynamic range (*Keyboards* #6 — `src/pianoinst.cc`, `src/piano.cc`):**
   - `PJ_HONKY_VELBRIGHT=1` (`0`: prior honky-tonk bit-for-bit): restores a thin compressed worn-felt nap (`0.18` vs `0.0`) and neutral felt exponent (`0.0` vs `-0.3`) in `honkyTonkDesign()`, and scales the metal tack impulse in `Piano::hammer()` nonlinearly with hammer speed (`2 * (vh / 2)^1.55`, cap `10 * tack`) instead of linear `vh` capped at `4 * tack`, so `pp` barely kisses the tack while `ff` slams into tack + worn core (widening dynamic range and keeping C4 centroid rising from v20 to v127).

3. **Violin & viola bow drive above 7 kHz & extended upper body bank (*Violin & viola* #3 — `src/bass.cc`):**
   - `PJ_VIOLIN_HIREACH=1` (`0`: prior `0.5` rad cap and `10000/9000` Hz `bankHi` bit-for-bit): for `os_ > 1` (96 kHz violin/fiddle/viola), raises the `Bass::bowShape()` reach cap from `0.5` rad (`7.6 kHz`) to `0.72` rad (`~11.0 kHz`, retaining the `f0 > 400 Hz` pull-back toward `0.5` so high E5 intonation and `v40` stay intact) with a smoother 4th-order roll-off above `kWmax`, and extends `BodyBank` `bankHi` to `14000` Hz on violin/fiddle and `12000` Hz on viola (preserving identical RNG draws for all modes below 10/9 kHz).

4. **Guitar open-string body-loading tuning compensation (*Guitars* #8 — `src/guitar.cc`):**
   - `PJ_GUITAR_OPENTUNE=1` (`0`: uncompensated `st.w` bit-for-bit): in `Guitar::tune()`, compensates the fundamental (`k == 1`) of both polarizations (`towards` and `along`) for the exact reactive admittance `Re[Y_dir(w)]` of `s_.body` at the bridge (clamped within ±12 c), bringing nylon open G3 (pulled flat by the 200 Hz top mode), steel E2/D3/G3, and clean guitar low strings within ~±1–2 c while keeping the intended `alongDetune` beat.

### Batch 15 — Winds, Brass & Electronic

5. **Clarinet in A (`-inst clarinet-a`) & German Oehler clarinet (`-inst oehler-clarinet`, `PJ_CLAR_SCHOOL=german`) (*Flute/Clarinet* #10, *Across* #8 — `src/designs.cc`, `src/reed.cc`, `src/levels_data.h`, `src/midifile.cc`):**
   - Added `-inst clarinet-a` (transposing `-3`, written E3..C7 sounding C#3..A6, bore/holes/reed scaled by `2^(1/12)` for exact acoustic similarity) and `-inst oehler-clarinet` (German Oehler B♭ clarinet with higher reed damping `×1.15` and focused darker clarion `-4 dB @ 3.2 kHz`, also selectable on regular `clarinet` via `PJ_CLAR_SCHOOL=german`).
   - Added `PJ_NAMED_INST` track-name routing (`"clarinet in a"`, `"a clarinet"`, `"klarinette in a"`, `"oehler"`, `"german clarinet"`), `levels_data.h`, and `lineSlope`/`kW` entries.

6. **Irish whistle in C (`-inst whistle-c`) & Low D whistle (`-inst low-whistle`) (*Saxophones* #10 — `src/designs.cc`, `src/levels_data.h`, `src/midifile.cc`):**
   - Added `-inst whistle-c` (C5..G6, `2^(2/12)` acoustic similarity scale of `kWhistleDesign`) and `-inst low-whistle` (D4..A5, `2.0×` scale at `fs = 48000`, softer breathy windway `pLo = 180`, `breathNoise = 1.35`), both inheriting `family = "whistle"` Irish ornaments, registered in `levels_data.h`, `lineSlope`, and `PJ_NAMED_INST` (`"whistle in c"`, `"low whistle"`, `"low d whistle"`).

7. **303-style acid synth bass (`-inst acid-bass`, `PJ_SYNTH_303=1`) (*Electric/Electronic* #6 — `src/lead.h`, `src/lead.cc`, `src/levels_data.h`, `src/midifile.cc`):**
   - Added `-inst acid-bass` (sawtooth or `PJ_303_WAVE=square` through asymmetric diode overdrive and a 303-style diode-ladder variant with 120 Hz high-pass feedback coupling preserving low end under high resonance + 18 dB/oct stage-0 speed).
   - Full coupled accent (`vel >= 100`: `+16` semis cutoff sweep, `0.5×` snapped filter decay, `1.55×` VCA boost, `+0.10` resonance kick) and slide gliding strictly on overlapping/tied notes (`~55 ms` RC glide without retriggering envelopes; zero glide on detached notes).
   - Registered in `levels_data.h` and `PJ_NAMED_INST` (`"303"`, `"tb-303"`, `"acid bass"`).

8. **Horn rip (`PJ_HORN_RIP=1`) & Tuba low-entry intonation (`PJ_TUBA_LOWENTRY=1`) (*Brass* #7 & #10 — `src/hornplayer.h`, `src/hornplayer.cc`):**
   - `PJ_HORN_RIP=1` (`0`: prior glide): on wide upward horn glides (`>= 5` semis), paces the lip sweep over `150–260 ms` on the destination valve series so it walks partials 9–15 audibly, with a gentle `+10%` mid-rip support swell easing cleanly across arrival (60 ms crossfade) to eliminate the `+10 dB` arrival spike.
   - `PJ_TUBA_LOWENTRY=1` (`0`: prior attack): below E2 (tapered from MIDI 42 to full at C2/36..Bb1/34), moderates the initial breath-pressure blast (`×0.55`, quicker settle `0.7× kAtkT_`) and adds a decaying initial lip relaxation (`-2.5% * exp(-t / 0.14 s)`) so Bb1 lands within ±20 c by 100 ms while leaving steady held notes (`t >= 0.4 s`) untouched.

## Implemented Batches 16 & 17 (Double Reeds, Flutes, Piano, Guitar Amp & Brass)

All 8 improvements are knob-gated (default on; setting the knob to `0` or prior scale restores earlier behaviour bit-for-bit), verified quantitatively in Python for filter stability, unity DC, monotonicity, and spectral targets.

### Batch 16 — Double Reeds & Flute Low Register

1. **Bassoon progressive reed contact (*Oboe, English horn and bassoon* #9 — `src/reed.cc`):**
   - `PJ_BASSOON_CONTACT=1` (`0`: restores hard stop `meetAt=1, contact=0`): sets progressive reed closure onto the lay (`meetAt_ = 0.72`, `contact_ = 0.35`, unless explicitly overridden by `PJ_REEDMEETAT`/`PJ_REEDCONTACT`), modelling a well-wired bassoon reed so ff upper harmonics soften smoothly and loud low-register attacks settle cleanly.

2. **English horn pear-bell bulb & Oboe bell lip (*Oboe, English horn and bassoon* #7 — `src/reed.h`, `src/reed.cc`):**
   - Extended `Reed`'s post-bore acoustic voicing filter to a zero-overhead 2-stage RBJ biquad cascade (`mpN_`, unity at DC, applied after bore radiation so passive bore tuning and calibration remain untouched).
   - `PJ_EH_BULB=1` (`0`: bypass): adds the English horn's pear-bell cavity (`+5.0 dB @ 510 Hz, Q = 1.35` and `-3.0 dB @ 2050 Hz, Q = 1.1`), bringing the 400–630 Hz warmth band up ~4–5 dB and easing 2 kHz ~3 dB.
   - `PJ_OBOE_BELL=1` (`0`: bypass): adds the oboe bell lip/vent shaping (`+2.5 dB @ 1250 Hz, Q = 1.3`), pulling the main formant peak toward 1.1–1.4 kHz.

3. **Duduk dark cylindrical voice & Shawm outdoor brilliance (*Oboe, English horn and bassoon* #10, *World* #6 — `src/reed.cc`):**
   - `PJ_DUDUK_DARK=1` (`0`: bypass): pairs progressive soft-reed closure (`meetAt_ = 0.65`, `contact_ = 0.45`) with warm cylindrical radiation (`+4.5 dB @ 420 Hz, Q = 0.9` + `-9.0 dB` high shelf above `1350 Hz, Q = 0.7`), restoring the fundamental-led dark Armenian duduk voice instead of a bright zurna timbre.
   - `PJ_SHAWM_BRIGHT=1` (`0`: bypass): adds outdoor pirouette brilliance (`+6.0 dB` high shelf above `1800 Hz, Q = 0.75` + `+2.5 dB @ 2800 Hz, Q = 1.2`), projecting clearly brighter and louder than the oboe.

4. **Flute low-register H2/H3 balance & dynamic jet swing (*Flute, piccolo and clarinet* #3 & #4 — `src/flute.h`, `src/flute.cc`, `src/player.cc`):**
   - `PJ_FLUTE_LOWH3=1` (`0`: restores `agcSwing = 1` and prior `y0` bit-for-bit): added `Embouchure::agcSwing` (glided and settled in `Flute`). In the concert flute's (`flute`, `flute-c`) low octave (`C4..C5`, fading smoothly to `0` by C5 so 2nd/3rd octave tuning and slurs are untouched), eases `y0` out of the `tanh` H3 null (`×0.72` at C4) and scales the jet AGC swing ceiling with dynamics (`1.075×` at pp -> `1.35×` at mf -> `1.625×` at ff), producing a real 3rd harmonic at mf and breath-driven brightening to ff.

### Batch 17 — Piano Soft-End Regulation, Guitar Cone Breakup, Piccolo Noise & Trombone Ends

5. **Piano soft-end pp regulation & action-knock taper (*Keyboards* #7 — `src/pianoinst.cc`):**
   - `PJ_PIANO_PPREG=1` (`0`: restores prior curve bit-for-bit): eases `PianoPlayer::hammerSpeed` smoothly below `v40` (`base40 * (v/40)^1.05`, strictly monotonic for `v = 1..40`, exact match at `v40`, bit-identical for `v >= 40`) to shrink the `v20 -> v40` drop from `+16.1 dB` toward `~11 dB`, and smoothly tapers `PianoModel::actionKnock` below `1.05 m/s` (`0.2..1.0` Hermite curve) so the wood knock no longer makes `v20` brighter than `v40`.

6. **Guitar amp paper-cone breakup (*Guitars and basses* #10 — `src/guitaramp.h`, `src/guitaramp.cc`):**
   - `PJ_AMP_CONE_BREAKUP=1` (`0`: strictly linear guitar cabinets): for guitar cabinets (`cabinet <= 1`: 2×12 open back and 4×12 25 W British), adds a purely nonlinear (`O(u^3)` near zero, leaving `GuitarAmp::response()` small-signal transfer function 100% unchanged) odd+even cone-edge breakup path through a zero-DC 3.7 kHz bandpass (`Q = 1.5`) ahead of `cab_`, lifting 3.2–5 kHz smoothly with velocity into the ~-40 dB range at v127 while the cabinet's 5–7 kHz low-pass keeps 5–10 kHz well below the -35 dB harshness limit.

7. **Piccolo upper-octave breath noise & middle-octave purity (*Flute, piccolo and clarinet* #9 — `src/flute.cc`):**
   - `PJ_PICC_NOISE=0.4` (`-8.0 dB` direct edge hiss) and `PJ_PICC_TURB=0.6` (`-4.4 dB` jet turbulence) on `piccolo` only (setting both to `1` restores prior piccolo noise bit-for-bit), cutting excessive high-jet-speed breath hiss in the piccolo's upper two octaves and purifying the middle octave.

8. **Trombone low-register C2–E2 & top F5 voicing (*Brass* #9 — `src/hornplayer.h`, `src/hornplayer.cc`):**
   - `PJ_TROMBONE_ENDS=1` (`0`: restores prior bit-for-bit): smooth 10 ms output-gain trim on `trombone` (`horn_.hasSlide()`) lifting `C2..E2` (`MIDI 36..40`: `+10` down to `+2 dB`, bringing C2–E2 up from `-25 dBA` toward `-12 dBA` relative to F3–C4) and `F5` (`MIDI 77`: `+3 dB`, within 3 dB of E5), while leaving `F2..E5` (`MIDI 41..76`), passive bore tuning, and calibration untouched.

## Implemented Batches 18–21 (Woodwind & Brass Variants, Low Horn, Mbira, Guitars, Jazz Sax, Duct Flutes & Seeds)

All 16 improvements are knob-gated (or added as distinct named instruments leaving existing GM instruments and calibrations untouched), verified quantitatively in Python for exact acoustic scaling, biquad stability (`max|p| <= 0.996`, unity DC), and zero legacy hand-composed seeds.

### Batch 18 — Orchestral Woodwind Variants (*Flute/Clarinet* #10, *Oboe/Bassoon* #4 & #11)

1. **E♭ Clarinet (`-inst eb-clarinet`) — `src/designs.cc`, `src/levels_data.h`, `src/midifile.cc`:**
   - Exact `2^(-3/12)` (`0.840896×`) acoustic similarity scaling of `kClarinetDesign` (`transpose = +3`, written E3..C7 → sounding G3..E♭7, `fs = 64000`, `fr = 3568 Hz`), registered in `kDesigned[]`, `levels_data.h`, `lineSlope`/`kW`, and `PJ_NAMED_INST` (`"eb clarinet"`, `"e-flat clarinet"`, `"es-klarinette"`, `"piccolo clarinet"`, `"requinto"`).

2. **Bass Clarinet (`-inst bass-clarinet`) — `src/designs.cc`, `src/levels_data.h`, `src/midifile.cc`:**
   - Exact `2.0×` acoustic similarity scaling of `kClarinetDesign` (`transpose = -14`, written E3..C7 → sounding D2..B♭5, `fs = 24000`, `fr = 1500 Hz`), matching the existing stage-seating slot in `midifile.cc`, registered in `kDesigned[]`, `levels_data.h`, `lineSlope`/`kW`, and `PJ_NAMED_INST` (`"bass clarinet"`, `"bassklarinette"`, `"clarinette basse"`, `"clarinetto basso"`).

3. **Wiener Oboe (`-inst wiener-oboe`) & Two-Key Baroque Oboe (`-inst baroque-oboe`) — `src/designs.cc`, `src/reed.cc`, `src/reedplayer.cc`, `src/instruments.cc`, `src/levels_data.h`, `src/midifile.cc`:**
   - `-inst wiener-oboe`: Viennese orchestral oboe voicing (`kQr_ *= 1.15`, `+3.5 dB @ 1050 Hz`, `-3.5 dB @ 2700 Hz`) defaulting to straight Viennese vibrato unless CC1 is moved; inherits `"oboe"` calibration via `calibName`.
   - `-inst baroque-oboe`: mellow period oboe voicing (progressive soft-reed closure `0.62 / 0.35`, `+2.5 dB @ 880 Hz`, `-4.5 dB` high shelf above `2100 Hz`, A=415 ready via `-pitch 415`) defaulting to light ornamental Baroque vibrato.
   - Registered in `PJ_NAMED_INST` (`"wiener oboe"`, `"viennese oboe"`, `"baroque oboe"`, `"oboe da caccia"`, `"oboe d'amore"`).

4. **French Basson (`-inst french-bassoon`), Contrabassoon (`-inst contrabassoon`) & Heckel Bassoon Formant (`PJ_BASSOON_FORMANT=1`) — `src/designs.cc`, `src/reed.cc`, `src/instruments.cc`, `src/levels_data.h`, `src/midifile.cc`:**
   - `PJ_BASSOON_FORMANT=1` (`0`: bypass): gives the standard Heckel `bassoon` its dual-formant contour (`+4.0 dB @ 475 Hz`, `+2.5 dB @ 1150 Hz`, unity DC).
   - `-inst french-bassoon`: Buffet-Crampon French bassoon vocal clarity (`+3.5 dB @ 1350 Hz`, `-2.5 dB @ 220 Hz`), inheriting `"bassoon"` calibration via `calibName`.
   - `-inst contrabassoon`: exact `2.0×` acoustic scaling of `kBassoonDesign` (`transpose = -12`, written B♭1..B4 → sounding B♭0..B3, `fs = 24000`, `fr = 550 Hz`, warm sub-bass `+3.5 dB @ 180 Hz`, `+2.0 dB @ 480 Hz`), registered in `PJ_NAMED_INST` (`"french bassoon"`, `"basson"`, `"contrabassoon"`, `"kontrafagott"`, `"contrebasson"`, `"controfagotto"`).

### Batch 19 — Orchestral Brass Variants & Low Horn (*Brass* #6 & #11)

5. **German Rotary-Valve B♭ & C Trumpets (`-inst rotary-trumpet`, `-inst rotary-trumpet-c`) — `src/brass.cc`, `src/horn.h`, `src/horn.cc`, `src/hornplayer.cc`, `src/instruments.cc`, `src/levels_data.h`, `src/midifile.cc`:**
   - Added `-inst rotary-trumpet` (`transpose = -2`, shares `"trumpet"` calibration) and `-inst rotary-trumpet-c` (`transpose = 0`, exact `2^(-2/12)` acoustic scale of `kTrumpetBore`/`kTrumpetValves`), both with `nlBore` on and warm German rotary radiation voicing (`PJ_ROTARY_VOICE=1`: `+2.0 dB @ 950 Hz`, `-3.0 dB` high shelf above `3200 Hz`, unity DC).

6. **Double F/B♭ Horn (`-inst double-horn`) — `src/brass.cc`, `src/horn.cc`, `src/hornplayer.cc`, `src/instruments.cc`, `src/levels_data.h`, `src/midifile.cc`:**
   - Added `-inst double-horn` inheriting horn hand-in-bell, bell-turn, rip, and stopped-horn mechanics (`family = "horn"`), with focused B♭-side upper-mid clarity (`PJ_DOUBLE_HORN_VOICE=1`: `+2.2 dB @ 1650 Hz`, unity DC), registered in `PJ_NAMED_INST` (`"double horn"`, `"f/bb horn"`, `"alexander horn"`).

7. **Orchestral F Tuba (`-inst f-tuba`) — `src/brass.cc`, `src/horn.cc`, `src/hornplayer.cc`, `src/levels_data.h`, `src/midifile.cc`:**
   - Added `-inst f-tuba`: exact `2^(-5/12)` (`0.749154×`) acoustic scale of `kTubaBore`/`kTubaValves` (`transpose = +5` → sounding A1..B♭4, `fs = 24000`), with lighter singing solo F-tuba voicing (`PJ_FTUBA_VOICE=1`: `+2.5 dB @ 600 Hz`, `-2.0 dB @ 85 Hz`), registered in `PJ_NAMED_INST` (`"f tuba"`, `"tuba in f"`, `"bass tuba"`).

8. **Horn Lower Octave down to B1 (written F#2..B2 → sounding B1..E2) — `src/brass.cc`:**
   - Prepended 6 partial-2 valve entries (`"xxx"`..`"oxo"`) to `kHornNotes[]` and `kHornAlt[]` and lowered `horn`/`double-horn` `lo` from `48` to `42`, so sounding `B1..E2` (including `low_horn.mid`'s `C2, D2, E2`) play at concert pitch without folding up an octave.

### Batch 20 — World, Plucked & Jazz Idioms (*World* #7, *Guitars* #7/#11, *Oboe* #1, *Saxophones* #4)

9. **Zimbabwean Mbira (`-inst mbira`), Deze Gourd Resonator (`PJ_MBIRA_DEZE`) & Nyamaropa Tuning (`PJ_MBIRA_NYAMAROPA`) — `src/streams.h`, `src/modalinst.h`, `src/modalinst.cc`, `src/midifile.cc`:**
   - Appended `Stream::kMbiraTuning = 275` in `src/streams.h`.
   - Added `-inst mbira` (leaving chromatic GM `kalimba` untouched by default): combines machachara rattle buzzers with a unity-DC calabash deze gourd resonator (`+5.0 dB @ 215 Hz`, `+2.8 dB @ 485 Hz`, `PJ_MBIRA_DEZE`) and Shona Nyamaropa non-equal scale offsets plus per-instrument luthier spread (`±8 c` drawn once via `streamSeed(Stream::kMbiraTuning, seed)`, `PJ_MBIRA_NYAMAROPA` / `PJ_MBIRA_SEED`).

10. **Flamenco Guitar (`-inst flamenco-guitar`) & Bottleneck Slide Guitar (`-inst slide-guitar`) — `src/bassinst.cc`, `src/guitarinst.cc`, `src/levels_data.h`, `src/midifile.cc`:**
    - Added explicitly selectable `-inst flamenco-guitar` (cypress lightened body & drier fast decay always active) and `-inst slide-guitar` (steel guitar with continuous bottleneck bar glides & bar vibrato `slide_ = true` always active), both wired into `PJ_NAMED_INST`.

11. **Oboe Reed-Driven Dynamic Brightness (`PJ_OBOE_DYN=1`) — `src/reedplayer.cc`:**
    - Enabled gentle reed bite opening (`0.85`) and soft-lip damping (`1.6`) on `oboe`, `wiener-oboe`, and `baroque-oboe`; at mezzo-forte (`dyn = 0.5`) both factors equal `1.0` so practised mf slurs remain identical while pp → ff gains real reed-driven brightness and level range (`PJ_OBOE_DYN=0` restores `0/0`).

12. **Saxophone Phrase-End Falls (`PJ_SAX_FALL=1`) — `src/reedplayer.h`, `src/reedplayer.cc`:**
    - On held accented saxophone notes (`>= 0.25 s`, `vel >= 70`) at phrase ends in jazz/pop/amped readings (or forced via `PJ_SAX_FALL=2`), `noteOff` triggers a smooth `120 ms` downward pitch fall (walking down 3 semitones with dropping lip tension and decaying breath) before releasing.

### Batch 21 — Duct/Edge Flutes, Ocarina Steadiness, Legacy Seeds & Expressive Wind Intonation

13. **Duct & Edge Flute Breath Colour (`PJ_DUCT_COLOUR=1`) — `src/flute.h`, `src/flute.cc`, `src/player.cc`:**
    - Added `Embouchure::breathColour` driving a unity-DC post-bore high-shelf tilt (`-4.5 dB` at pp → `0.0 dB` exact bypass at mf `dyn = 0.5` → `+4.5 dB` at ff above `1.4 kHz`) on `recorder`, `whistle` (`whistle-c`, `low-whistle`), `ocarina`, `shakuhachi`, and `panflute`, shifting centroid `~1.25–1.4×` across velocity with zero pitch drift (`0` restores flat timbre bit-for-bit).

14. **Ocarina Swell, Wobble & Residual Hiss Steadying (`PJ_OCARINA_STEADY=1`) — `src/player.cc`:**
    - On `ocarina`, scales slow breath wander (`×0.30`, pitch wobble `< 1.5 c`), post-attack breath kick (`×0.20`, overshoot `< 1 dB`), and residual breath noise (`×0.55`, total hiss down `> 15 dB` to `< -30 dB`).

15. **Retire Remaining Legacy `(s << 32) | 4242/5151` Hand-Composed Seeds (*Saxophones* #11, *Across* #9, `CLAUDE.md`) — `src/player.cc`, `src/reedplayer.cc`, `src/hornplayer.cc`:**
    - Replaced all 5 remaining `familySeed((uint64_t(...) << 32) | ..., ...)` calls with `streamSeed(Stream::k..., ...)`; `grep -rn "<< 32) |" src/player.cc src/reedplayer.cc src/hornplayer.cc` now returns zero matches.

16. **Expressive Solo Wind Leading-Tone Intonation (`PJ_WIND_LEADING=1`, *Flute/Clarinet* #11) — `src/player.cc`, `src/reedplayer.cc`:**
    - In tonal solo wind lines (`SongClock::get().playing && tonic >= 0 && !tunedToMaqam()` with no ensemble JI override on `earCents_`), lifts the leading tone (scale degree 11) by `+7 c`; `-note`, `-scale`, `-cal`, `-seq`, and held ensemble JI chords remain 100% untouched.
