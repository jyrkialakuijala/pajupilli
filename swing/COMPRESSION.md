# Compression for the swing band: design and first listening

Status 2026-12-30: stages 1 and 2 (`Punch`) and 3 (`Evener`) are in `engine.cc`, set together by `punch`: 0 the drums and the brass as they are (the same bits),
0.5 as it starts, 1 all of it. Stage 4 is a design, tried offline on finished stems.

## The stack

Times in s. "Loud level": the 90th percentile of the stem's level, to be kept as a constant.

| Stage | Ratio, knee | Attack / release | Threshold | Took (median / most) |
|---|---|---|---|---|
| 1. drum bus: hi-hat and bass drum, one gain | 2.5:1, 6 dB | 0.015 / timed to the next stroke | 5 dB under the loud level | 1.2-1.4 / 4-5 dB |
| 2. a crushed copy of the drums (over 130 Hz) under them | 6:1, 6 dB | 0.002 / 0.09 | 14 dB under | 8-9 / 15-16 dB |
| 3. brass: one gain for the trumpets, one for the trombones | 2:1, 6 dB | 0.025 / 0.12, 40 % of it slow | 5 dB under, fixed | 1.3-1.4 / 4 dB |
| 4. the whole band, before the record | 1.5:1, 6 dB | 0.03 / 0.2, 50 % of it slow | 3 dB under | 0.3-0.5 / 1.7 dB |

- The timed release: (gap to the next stroke - 0.03) / 3, within 0.035 .. 0.30. The skip note under beats 2 and 4, at 92 / 147 a minute:
  -5.2 / -7.3 dB without; bus with a fixed 0.3 release -4.2 / -6.5; timed -3.9 / -5.9; with the crushed copy -3.3 / -4.9.
- The brass's threshold does not follow its own level: that would flatten a shout against a background. One gain a section keeps the lead on top.
- Nothing ducks under the drums, and the reeds stay as they are (`phrasing.h` shapes them).

## Heard

- Stages 1 and 2, drum levels matched, against none: the owner, 2026-12-30: "B sounds a little better but more 'studio' and A more natural, village
  orchester".
- The same at half strength, and stage 1 alone (it lifts the quiet moments 1.4-1.6 dB, the crushed copy with it does not): "they are all good". Built at half
  strength, the nearest to the village band.
- The brass at half strength against none, alone and in the band: "ok both good, perhaps B-half is good". Built so.
- Drums and brass together in the engine, at half strength: "B is ok, perhaps a little too clean". Kept as it is for now, and the work on the compression rests
  here (the owner, 2026-12-30). If it is taken up again: rather less than more. Stage 4 is not built.

## In the engine

- Before the room and before the levels (muting one drum does not change the other). The traps, with the listening drummer's snare among them, are added after it.
- The gap to the next stroke is read from the events already written, or is the time to the next bar: the drummer who listens never plays the same twice.
- The loud level there is -23 dB (energy 0.2 .. 0.95: -25 .. -21). 20 s of the drums alone, at energy 0.34 / 0.75: the skip note goes from -9.9 / -9.4 dB under
  beats 2 and 4 to -7.2 / -7.7 at 0.5 and -5.7 / -6.2 at 1; the drums' loudness stays within 0.5 dB at 0.5, 0.75 at 1; the bus takes 0.9 / 1.4 dB (median), 5 / 8 at most.

- The brass: after each player's own phrasing, before the levels. The loud level (the last A's) is -10 dB for the trumpets and -5.5 for the trombones, within
  0.7 dB from energy 0.34 to 0.8. It is fixed, so the soft answers of the second A pass nearly as they are.
  The make-up (x 1.16, x 1.09) keeps each section's loudness within 0.3 dB at 1.

## Where the rest would go

- Stage 4 in `finish()`, where the page's three parts meet.
