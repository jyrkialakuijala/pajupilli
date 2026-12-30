# Compression for the swing band: design and first listening

Status 2026-12-30: a design, tried offline on finished stems. Nothing of it is in `engine.cc` yet.

## The stack

Times in s. "Loud level": the 90th percentile of the stem's level, to be kept as a constant.

| Stage | Ratio, knee | Attack / release | Threshold | Took (median / most) |
|---|---|---|---|---|
| 1. drum bus: hi-hat and bass drum, one gain | 2.5:1, 6 dB | 0.015 / timed to the next stroke | 5 dB under the loud level | 1.2-1.4 / 4-5 dB |
| 2. a crushed copy of the drums (over 130 Hz) under them | 6:1, 6 dB | 0.002 / 0.09 | 14 dB under | 8-9 / 15-16 dB |
| 3. brass: one gain for the trumpets, one for the trombones | 2:1, 6 dB | 0.025 / 0.12, 40 % of it slow | 5 dB under, fixed | 0.3-0.7 / 3.7 dB (on the reeds: there is no brass here yet) |
| 4. the whole band, before the record | 1.5:1, 6 dB | 0.03 / 0.2, 50 % of it slow | 3 dB under | 0.3-0.5 / 1.7 dB |

- The timed release: (gap to the next stroke - 0.03) / 3, within 0.035 .. 0.30. The skip note under beats 2 and 4, at 92 / 147 a minute:
  -5.2 / -7.3 dB without; bus with a fixed 0.3 release -4.2 / -6.5; timed -3.9 / -5.9; with the crushed copy -3.3 / -4.9.
- The brass's threshold does not follow its own level: that would flatten a shout against a background. One gain a section keeps the lead on top.
- Nothing ducks under the drums, and the reeds stay as they are (`phrasing.h` shapes them).

## Heard

- Stages 1 and 2, drum levels matched, against none: the owner, 2026-12-30: "B sounds a little better but more 'studio' and A more natural, village
  orchester".
- Waiting for a verdict: the same at half strength, and stage 1 alone (it lifts the quiet moments 1.4-1.6 dB, the crushed copy with it does not).
- Until then the plan is: Punch (1, 2) about half strength, 0 the village band; brass from half strength; Glue (4) off.

## Where it would go

- Stages 1-3 before the room (`Band::block`), the traps' sound kept out of the drum bus (it is added to the bass drum's signal there).
- The gap to the next stroke is worked out when a bar is written: the event queue looks only 0.12 s ahead.
- Stage 4 in `finish()`, where the page's two halves meet.
- `Compressor` in `../beatbox/compressors.h` has the quick and slow integrators; its knee and rates would need to be settable.
