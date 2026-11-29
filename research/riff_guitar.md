# The riff guitarist: bare fingers and a cocked wah

Built 2026-11-28 for GM 30 and 31 parts read as a riff (`src/riffplan.*`, `GuitarPlayer::setRiff`,
`GuitarModel::riff`, `GuitarAmp::cockedWah`). From the owner's description of how the late-70s/80s
fingerstyle rock riff is played and recorded [L]; the numbers are estimates [E] or measured here.

- **Right hand.** Thumb's side on strings 6-4 (6 mm wide, slip 0.6 ms, up to 2.2 mm); index and middle hook
  strings 3-1 out of the body (2.5 mm, 0.25 ms, up to 1.8 mm). The frets are obstacles (`fretContact`,
  action 1.7-2.2 mm at the 17th): on a popped C4 the pickup's centroid is 1.35 kHz in the first 40 ms and
  0.9 kHz at 0.5 s; with the frets off 0.74 and 0.64 kHz. Thumbed notes do not reach the frets. First tried
  with a deeper pull and a lower action: the strings buzzed throughout and the fundamental fell.
- **Damping.** 160 /s at the key's release (a pick player's 60): -20 dB in 8-16 ms. A double stop written
  through to the next stroke (0.7-1.3 beats) is let go at 0.6 of it, a longer one 0.4 beat before.
- **Dead hits.** On the sixteenths between the last sound and the next stroke, never in a gap over 4.5
  beats, only within 2 beats of the next stroke. The odds by place (off-beat eighth 0.75, "a" 0.6, beat
  0.4, "e" 0.2; a snare there +0.3, a hi-hat +0.2) drawn by place in eight beats, so the groove repeats.
  3-5 strings brushed, damped at 150 /s.
- **Pulls** (the owner: releases not always decorated; the blue notes and the less settled degrees more, the
  root and the fifth less). The chord over the next beat, from the band's pitch classes and its bass (a triad
  template); the key where the band is silent. Weights [E]: b3 and b5 1, 7 0.85, 2 0.8, b7 0.75, b2 and b6 0.4, 6
  0.35, 3 0.3, 4 0.25, 5 0.06, 1 0.03; the key's b3, b5, b7 at least 0.9, 0.9, 0.7 (a third of it where that note
  is the chord's root or fifth). The odds are the largest weight of the stroke (x0.6 for a single note); each
  string pulled 30-50 cents times its own weight (none under 0.3), in by 110 ms, half let back; not
  open strings, not a stroke before a gap of 1.4 beats, not right after a pulled one.
- **Phrasing** (the owner: variations, but with the musical context, not change for change). A place in the bar
  is played the same each time unless the band gives a reason. Under a line (three or more onsets from C4 up
  in the half bar): -7 % velocity, half the dead hits, double stops 12 % shorter. In a pause after a line: +3 %,
  1.3x the dead hits. The bar before a section that grows (two bars' onsets 1.5x the two before, four bars apart
  at least) rises 0.95 to 1.09; before one that thins it eases 10 % and its last double stop rings; a section's
  first stroke +8 % and rings. A channel that doubles the part is not counted as the band. All [E]; nothing
  heard yet. `PJ_RIFF_PHRASE` 0: none. "The line" is register and onsets only: it cannot tell a singer from a synth.
- **Accents.** Only when the part's velocities hardly differ (deviation under 6).
- **The rig** (the record as the owner's second description has it [L]: a 1958 humbucker at the bridge, a British
  tube amp turned up, a stray microphone's comb, a FET compressor, hardly any room). The bridge pickup 4.2 H
  at two thirds of GM 30's signal; a compressor in front (4:1 over 80 mV, 1 ms, 60 ms): the dead
  hits 3 dB under the strokes (12 without it; measured on the stack); a band-pass at 900 Hz (Q 4, +8 dB over
  a floor of 0.25 under 1.2 kHz); the head of section 2; after it +4 dB at 900 Hz and -4 dB at 2.1 kHz,
  for the clipping refills the upper middle (with the wah alone the octave above was as loud).
  The space (the owner: a close mic, a live room, a short plate 10-18 %, 25-45 ms late, 0.6-1.0 s, 250-350 Hz to 4.5-6
  kHz): the cabinet dry (no room). The owner's shares (2026-11-29): 12 % to a reverb of 800 ms (-60 dB): the plate
  (`src/steelplate.h`) at -18.4 dB, 32 ms late, 300 Hz to 5 kHz; 5 % to a tap delay: -26 dB, at the song's sixteenth brought
  within 80-160 ms (112 ms at 134 a minute: on the grid of the dead hits), 6 ms apart on the two sides. The live room of 0.35 s is
  off (`PJ_RIFF_LIVE=-15`). Measured: a staccato double stop's gap -20 / -36 dB 0.2 / 0.39 s after its start (the hall
  -4 / -12; the studio room at 2 m -12 / -35). Some 8 % of a core with both, less with the plate alone.
- **The verdict.** Read on 434 overdriven and distortion parts in 250 files: the first rule also caught four
  other tunes' parts (all double stops, or all fourths); with fifths >= 25 % and double stops 45-80 % of the
  strokes it takes one. It was fitted to one tune: other riffs of the kind may be missed (`PJ_RIFF=2`).

Not built: the double on GM 29 (muted guitar) keeps its palm and compressor; no bends between frets beyond
the pull; the plan is read from a file, live only the fingers, the damping and the rig (`PJ_RIFF=2`).

## 2. The head (`british70`)

From two schematics read for this: a British 100 W head's of the early 70s with a built-in fuzz (one
page, schematicheaven.net) and its 1969 forerunner's preamp and power amp (redrawn, drtube.com). [T]
V1 100 k, 1.5 k + 25 uF, 22 nF into a 1 M volume pot with a switched 100 pF; 100 k mixers (1969: 470 k, 270 pF across
one); 820 Ohm unbypassed, 100 k, a DC-coupled follower on 100 k; stack 56 k, 250 pF (270), 22 nF, 22 nF, 250 k,
1 M, 25 k (22 k); phase inverter 470 Ohm + 10 k, 91 k (82 k) and 100 k, 100 nF into 220 k; feedback 100 k and a 5 k presence
pot; four EL34s on ~600 V, a silicon bridge, 33 uF. No master. The fuzz: a pair on a 1.5 k + 10 k tail, its supply
dropped by 47 k to 80 V, one plate on it, 10 k at the other. [E]: gains 58, 41 and ~3, the pair's swing, the Miller
corner, the sag, the power stage's clip (`PJ_AMP_CLIP` 45, at its edge: the peaks 0.9 of it). `PJ_AMP_KLIPP=1`
switches the fuzz in, `PJ_AMP_GAIN` is the volume (0.25: V2a driven to 3.4 times its knee).

## 3. The 30 W combo (`british30`, `PJ_AMP_HEAD=1`)

A 1999 British 30 W combo's drive channel, from its service drawings (circuit and board) [T]: V1a 100 k, 1.5 k +
2.2 uF; 220 k and two 4.7 nF into a dual 1 M pot (gang 1, 100 pF across), V2b 2.2 k + 680 nF, gang 2, V2a 10 k
unbypassed, 470 k + 470 k with 470 pF (the circuit drawing seems to say 22 nF; the board and the parts list 470 pF),
V3a 820 Ohm, its follower, the stack 33 k / 470 pF / 22 nF / 22 nF / 220 k / 1 M / 22 k, four EL84s cathode-biased
(56 Ohm), 290 V. Left out: the op-amp effects loop and the spring reverb. [E]: the gains, biases and knobs (the gang at
0.025, the drive volume 0.55). Newer than the record: an alternative, not the default.

## Exposed: the riff as the solo (2026-11-29)

The owner: the overdriven guitar "has exposed positions in Money for Nothing; it should be considered a solo or near
instrument, and get something like +2 dB". Where no line of the band's (three onsets from C4 up in half a bar) is over it
for two bars or more, the direct sound is up `PJ_RIFF_NEAR` (3; 2 at first, the owner: "another 1 dB") dB and its plate and tap are not; eased over about
half a second. Fills under a bar do not count. In Money for Nothing: 175 of its 219 bars, up to the voice's entry at 125 s and between its
phrases; measured +1.9 dB of the part there at 2, 0 under the line. `PJ_RIFF_NEAR_ALL=1`: throughout; `PJ_RIFF_NEAR=0`: as before.

The owner: "+3 dB is good, perhaps also some more bass when it is alone, like +6 dB below 120 Hz, this will make attacks more
earthy". Alone: exposed and no band note under C3 sounding for two bars or more (8 bars here, 97-111 s): a low shelf on the direct sound,
6 dB, its half-way point at 165 Hz (at 120 the riff's 98 Hz roots got 4.3 dB). `PJ_RIFF_LOW`, `_LOWHZ`, `_LOW_ALL`.
Then "200 Hz lower, and 1 dB less", read as from 200 Hz down: 5 dB, the half-way point at 275 Hz.
