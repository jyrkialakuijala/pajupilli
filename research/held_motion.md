# Winds moved as they are played (2026-11-28)

The owner: "the minimum modulation that these instruments can do is that oboe or clarinet can do a small
directional spiral in the room where then the sound is projected more interestingly, flute player can sway a
bit, trumpet can use up and down direction for changing the ability to project"; "shakuhachi blowing technique is
delicate/difficult -- it is likely better moved only up and down like trumpet"; "recorder can be moved freely in
space like oboe and clarinet".

## What was built

- **Held into the room** (`Tube::aimOn`, as the shakuhachi was since 2026-11-27): each opening (the
  embouchure, every tone hole, the bell or foot) radiates from its own place and direction, and the room gives
  each its own paths. Now also the clarinet, the oboe, the cor anglais, the recorder, the flutes (flute, flute-c,
  piccolo, Baroque flute). `PJ_HELD_AIM=0`: the shakuhachi alone, as before.
  - The cost was no concern: the clarinet's file rendered in 20.8 s aimed, against 23.3 s as a point (noise).
- **The motion** (`src/heldaim.h`, driven by `Player::aim` and `ReedPlayer::aim`):
  - **Every kind:** lifted towards the hall as the playing grows loud, on an accent and in the high register;
    bowed into a phrase's end. Between phrases it rests lower. Two lags: the lift in ~0.3 s, the side in ~0.6 s.
  - **Up and down only** (the shakuhachi): its side turns per phrase and its sway are gone.
  - **Free** (clarinet, oboe, cor anglais, recorder): held 40° below the horizontal, the bell circling in a
    small ellipse (wider than tall). Its radius grows over a long note from 1° to 5°, a spiral outwards, and
    settles back between notes. Each phrase gets its own speed (0.17–0.28 turns a second) and sense.
  - **Transverse** (the flutes): a new geometry in `Tube::setPose` (`setTransverse`). The axis runs to the
    player's right, the foot 8° below the lips, the holes looking up and a little out. The body sways (the flute
    and the face with it), 2°, growing to 5° over a long note, at 0.15–0.25 Hz. Its lift is a quarter of the
    others'.
  - `PJ_AIM` scales all of it (0: held still).
- **The trumpet's bell** (`HornPlayer`, `PJ_TP_AIM`): raised and lowered as the playing asks:
  - 15° below the listener as usual, rising 36° per unit of level, 4° on an accent, 3° in the high octave;
  - lowered 10° into a phrase's end; resting at 30° between phrases; a slow drift of ±1.5°.
  - Heard as a shelf above 1.5 kHz (the bell's beaming): −`PJ_TP_BEAM` (6) dB × (angle / 30°)², against the
    usual angle. First tried as −20 dB × (1 − cos): near the axis that hardly moves (±0.2 dB).
- **[M]** The long-note test file (`research/gm_compare/work/panflute-long/long-<instrument>.mid`), moving against
  aimed but held still (`PJ_AIM=0`): the R–L balance per 0.25 s window moves by clarinet 1.3 dB rms (2.5 dB at the
  90th percentile), oboe 1.0 (2.1), recorder 0.9 (1.4), flute 0.6 (0.8). The level changes by −1.3 dB (clarinet)
  and −1.0 dB (oboe), from the lift. The trumpet, above 3 kHz: −1.0 dB at velocity 30, +0.9 dB at 110; +1.5 dB in
  the test file's busy passage.
- **Tests:** `shakuhachi_aim` passes with the lift alone (R–L moved +0.0, +3.4, −1.6 dB by phrase, through the
  room's paths); its text now says up and down. `brass` passes.
- **Listening:** `long-<instrument>-moving.wav` against `-still.wav` (the motion and the aiming off; the trumpet's
  bell still).

## The bells beam their highs, and the room answers (2026-11-28, later)

The owner, on the first version: "moving variations sound more interesting -- I think clarinet and oboe as well
as trumpet are very directional with their sound, and moving should be more easy to notice in how the whole space
reacts to the sound".

- **The beam** (`Tube::beamOn`, `PJ_BELL_BEAM` scales the orders, 0: none). The bell's sound is split by one-pole
  crossovers. Above them it goes out as its own room parts, beamed along the bell's axis: a path at angle θ to it
  hears it × ((1 + cos θ) / 2)^n (`Room`'s lobes: a strength below 0 is a beam of order n).
  | | crossovers | orders | rest pose |
  |---|---|---|---|
  | clarinet | 1.2 / 3.0 kHz | 3 / 7 | 40° down (aimed) |
  | oboe | 1.4 / 3.2 kHz | 3 / 7 | 40° |
  | cor anglais | 1.0 / 2.6 kHz | 3 / 6 | 40° |
  | trumpet | 0.9 / 2.5 kHz | 4 / 12 (below: a lobe of 0.3) | 15° |
  - An order of 7 is −6 dB at 37° off the axis, 12 at 28°; −6 dB at 30° is a trumpet's at 3–4 kHz.
  - The reeds' split is of the foot's sound alone (the holes radiate their own share as before).
  - The trumpet isn't aimed. Its player hands the finished sound to `Tube::feedBeam` and poses the bell
    (`setBellPose`, from the lift above). Its shelf is then off; played dry (no room), the shelf is as before.
  - The trumpet's bands sound from the player's place; only the beam turns. Placed at the bell, 45 cm ahead,
    a held note's harmonics moved through the reflections' combs (the brass-section test's lone G4 4 dB down),
    and a moving bell would flange. Held still, its sound is now as before: −0.0 dB overall, −0.2 dB in the highs.
- **The whole room reacts** (`Room::partRev`): a beamed band's share of the reverberant field follows its aim.
  What it throws into the hall ahead (0.8 × the beam's forward component²) the audience takes; what goes into the
  stage's floor, ceiling and walls stays. Lifting the bell gives more direct highs and fewer in the reverberation;
  lowering it, the reverse.
- **Calibrated at rest:** each band's early sound at the microphones, at the rest pose, carries the energy the
  same band sent all round would (`pNorm_`), and the field's share is 1 there. Against the aimed reeds without
  the beam, held still, the highs (2–8 kHz) differ by +0.4 dB (clarinet) and −0.2 dB (oboe).
- **The reeds move more:** the lift 26° per unit of level (was 18°), the spiral 1.5° → 7° (was 1° → 5°). On the
  solo test file the clarinet's bell now ranges 31°–58° below the horizontal.
- **[C] What that does.** With the direct path near the horizontal:
  - The clarinet's top band (above 3 kHz) is 12 dB stronger in the direct sound at 31° than at 58°, and the
    reverberation's 5.5 dB weaker. So the direct-to-reverberant ratio of its highs swings about 17 dB.
  - The trumpet's top band is +1.8 dB lifted to the horizontal, −11 dB at 40°.
- **[M]** Solo test files (`solo-<instrument>.mid`, five phrases soft to loud, no band), moving against held
  still: the 2–8 kHz level at the pair moves 1.0 dB rms for the clarinet (1.6 at the 90th percentile), 0.6 for
  the oboe, 1.7 for the trumpet (2.9; the shelf gave 0.5). The high-band balance between the channels moves
  1.5 dB (clarinet) and 1.5 dB (trumpet). The direct sound and the reverberation move against each other, so the
  level moves less than the room's character does.
- **Listening:** `solo-<instrument>-beam.wav` (all of it), `-beamstill.wav` (the beams, the motion off),
  `-still.wav` (neither, nor the aiming).

## Open

- The aiming itself (sounding from its own places, not as a point) changes the level a little against before,
  and the recorder's and flute's balance between their notes. It was not recalibrated.
- The beam's audience share (0.8) is one number for every room; a church's or a studio's floor ahead isn't an
  audience.
- The brass section, the saxophones and the bassoon are not moved. Neither is the pan flute, whose
  tilting forward and back is in its own backlog.
