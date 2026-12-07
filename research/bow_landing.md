# The bow's landing (`PJ_BOW_LAND`, on: 0.6)

The owner, 2026-12-06: "the violin teacher shows that the bow should 'land' on the string like an airplane when a new
note is started, I hear our string instruments having a bit more brutal start".

## What the start was

A new stroke: the weight first (riseForce 0.25 x the rise), the speed easing in exponentially (its acceleration
greatest at the touch). Traced on the cello's open G at v70 (PJ_SLIP_PROBE): the hair holds the string for 57-63 ms
(5.6 periods) while the bow drags it, and the first slip lets it all go: a smooth thump of ~2 ms at half the note's
steady peak, then the note at full size (-30 -> -10 dB in 1-2 ms). On the cello's and the double bass's notes the
first 3 ms peak up to 0.57 (cello) and 0.28 (bass) of the steady peak; the violin and the viola not (0.01).

## Tried

- Weight in two stages (S-curve), the bow already drawn at half speed: the hair held as long (the thump stays);
  the clean motion (Guettler: 5 periods in a row) 100-300 ms later.
- Weight lagging the speed (lead 1.5): first slip after one period (9 ms on the G), no thump, but the string slides
  on its surface 100-400 ms before locking.
- Weight tied to the speed (F = F_to (v/v_to)^p, p 0.5-1): the thump back on the cello (0.16-0.41).
- **Mode 1 (now)**, Guettler's: the speed at a constant acceleration to its own over the landing (0.6 x the stroke's
  ease-in, 15-80 ms; v < 100 only, an accent bites as before), the weight settling at the touch in two stages of
  0.41 x 3 ms to PJ_BOW_LAND_WEIGHT (0.5) of the stroke's and growing with the speed to all of it. Thump median
  0.00-0.05 (max 0.21 cello, 0.19 bass); the note grows through -10 dB at ~40 ms on the cello instead of jumping at
  ~60; the violin and viola 2-3 dB more surface sound in the first 60 ms, a little later to full level.
  Weight 0.3 / 0.7 scanned: 0.3 softer and brighter at the start, 0.7 nearer the old.

## The owner's correction (2026-12-06)

"the bow speed should be the same, the pressure is the thing that the landing controls -- the bow is like a landing
airplane touching ground gently (ground being the string)". **Mode 2 (now the default mode)**: the bow at the stroke's
speed from the touch; the weight from nothing to the stroke's over the landing (0.6 x the ease-in, 15-80 ms), a
sine-in curve (PJ_BOW_LAND_SHAPE 2; linear 0 and smoothstep 1 alike). Thump gone everywhere (median 0.00-0.01, max
0.01-0.02). The clean motion (5 periods in a row) at ~90 ms violin, ~145 viola, ~170 cello, ~270 bass, against
23/38/68/163 ms before: the light weight at full speed slips twice a period first (the airy start of a light landing).
Fixed short landings (PJ_BOW_LAND_MS): 2-4 ms thump again (0.2-0.47 on the violin: a fast string caught hard),
from 10 ms gone.

## Open

- Heard: "land2 is good" (2026-12-06): mode 2 at 0.6 on by default; PJ_BOW_LAND=0 the old start.
- The old start's long first stick on the cello and the bass is a defect by itself, landing or not.

## The bites: martelé, collé, fouetté (`PJ_BOW_BITE`, 0 until heard)

The owner's paste (2026-12-06): martelé, a pinch at rest (pronation) then a fast pull, the weight let go at the break;
collé, a small sharp pinch and flick, the bow off; fouetté, thrown, the weight and a fast pull at the touch. Our old
start's long first stick and its one big release is the bite's own mechanism, left on without the release.

`Bass::biteNext(press, pinch, kick, acc, rel, decay)`: the weight to press x the stroke's in 2 ms at rest for pinch s
(no sound), the speed to kick x the stroke's in acc s, the weight held until the string first slips (at most 40 ms),
then let go to the stroke's in rel s, the speed back over decay s. The player (BowPlayer::start) bites an accented
(v >= 100) new stroke by its note's length (the director's cue; a key alone 0.3 s): under 0.15 s collé (1.5-1.9 x, 6
ms, kick 1.9-2.2 in 1.5 ms, release 3 ms, decay 30 ms), under 0.6 s martelé (1.7-2.2 x, 10 ms, 1.5-1.8 in 2 ms, 4 ms,
70 ms), longer fouetté (1.8-2.4 x at the touch, no pinch, 1.5-1.7 at once, 8 ms, 80 ms). PJ_BOW_BITE_KIND forces one
(tests).

- **[M]** Single notes at v115 (violin D4/A4/E5, cello G2/D3/A3; medians), the start's peak over the body, 70 % of the
  body reached, 3-8 kHz in the first 20 ms against the body's:
  violin old 1.04 / 26 ms / +0.2 dB; collé 1.69 / 3 / +3.1; martelé 1.36 / 11 / +0.5; fouetté 1.97 / 5 / -0.4.
  cello old 0.96 / 25 / -14.0; collé 1.96 / 6 / +10.2; martelé 1.76 / 13 / +8.0; fouetté 2.19 / 6 / +9.7.
  The pinch delays the sound 6 (collé) / 10 ms (martelé).
- To hear: violin_accents_{old,colle,martele,fouette}, cello_accents_*, quartet_land2 / quartet_bite (listen/1206).

## The strokes (the owner's list, 2026-12-07)

Had: détaché, legato and slurs, portato (director), unmeasured tremolo, the sounding point (sul tasto .. ponticello),
the landing, the bites (martelé, collé, fouetté), stage 2's thrown spiccato (off: stage 2 not trusted). Missing:
détaché lancé / porté, son filé as a stroke, slurred and flying staccato, Viotti bowing, brushed spiccato, sautillé,
ricochet / jeté, arpeggio ricochet, saltato, col legno (battuto, tratto), gettato, coup de talon, fingered tremolo,
bariolage played (the director only names it).

**Drawn bounce (`PJ_SPICCATO_DRAWN`, 0 until heard; `Bass::bounce`)**: on the rigid bow, the contact force drawn as
one half sine per note, peak 1.5 x the stroke's weight over half the bow's bounce period at the spiccato point
(bounceHz from the stick's spring and mass: the violin ~11.5 Hz at 0.45 of the hair), then off (the string rings);
the bow at the stroke's speed throughout. Notes faster than 0.8 x the bounce rate: sautillé, contact 0.6 of each
note's time, 1.3 x, the hair never quite off (0.1 x). Chosen for a short (< 0.16 s) detached note within 0.25 s of
the last. The first note of a passage is not bounced in -seq (no cue: the last key's length unknown).
- **[M]** violin D major at 8 notes a second: the level's dip within each note 9.2 -> 11.8 dB; at 13 a second
  (spiccato still: 75 ms > 0.8 / 11.5 Hz) 9.0 -> 7.9.
- To hear: listen/1207 violin_8ps_*, violin_15ps_*, cello_8ps_* (plain / spiccato).
