# Compression: starting points

From the owner's texts of 2026-12-27. Ratio; attack / release in ms; dB taken in the loud moments. Starting points, not rules.

## What the beatbox's chain is set to (`compressors.h`)

| Layer | Broken and slow (hip-hop) | Four to the floor (dance) | Fast, 155 a minute and over (drum and bass) |
|---|---|---|---|
| kick | 4:1; 15-30 / 50-100; 2-4 | 4:1; 10-25 / 30-60; 2-4 | 4:1; 10-20 / 20-40; 2-4 |
| snare, clap | 4:1; 10-25 / 40-80; 3-5 | 4:1; 10-20 / 30-70; 2-4 | 4-6:1; 10-25 / 30-60; 3-5 |
| hats | 2-3:1; 1-5 / 30-60; 1-3 | | 2-3:1; 5-15 / 20-50; 2-4 |
| drum bus | 2-4:1; 10-30 / auto; 1-3, then a soft clip | 2-3 dB | 2-3 dB |
| bass by itself | 3-4:1; 10-30 / 60-150; 2-4 | 3:1; 10-20; 2-3 | 3-4:1; 15-30 / 50-100; 2-4 |
| bass under the drums | lows only; back in 10-30; 3-5 | back in 80-150, with the tempo; 4-8 | kick and snare; back in 20-50; 4-8 |
| synth under the drums | light | 2-5, back a little softer | light |
| synth by itself | 2-3:1; 10-20 / 100-200; 2-4 | 3:1; 10-15 / 60-120; 2-3 | |
| whole mix | | 2-4:1; 30 / auto; 1.5-3 | 2-4:1; 30 / auto; 1.5-3 |

The chain has one attack and release for each drum, for all three. Trance goes further: bass 6-10 dB down, back in 40-90 ms.

## For layers to come

| Layer | By itself | Under others |
|---|---|---|
| lead voice, hip-hop, dance | 4:1; 1-10 / 30-100; 3-5, then a slow one, 2-4 | over all |
| lead voice, ballad, blues, jazz | a slow one, 1-4; before it at most 2-3 of peaks (not jazz) | over all |
| pads | 2-3:1; 20-40 / 150-300; 1-3 | voice: 500-4000 Hz, 5-15 / 100-250, 1.5-3 (over 4 is heard) |
| piano | 2-3:1; 20-35 / 100-250; 1-3 (jazz 1.5-2:1, 1-2) | |
| guitar, clean | 3-4:1; 5-15 / 30-80; 3-6 | voice: 1-3 kHz, 1.5-3 |
| guitar, acoustic | 2-3:1; 15-25 / 80-150; 2-4 (behind a voice 5-15 attack) | voice: 1-3 kHz, 1.5-3 |
| guitar, distorted | none over the whole band; 100-250 Hz only, 3-4:1, 5-15 / 40-80, 2-4 on muted strokes | |
| bass guitar, upright bass | 3-4:1; 15-30 / 80-150; 3-5 (upright 2-3:1, 2-4) | |
| brass, woodwinds | 2-3:1; 10-30 / 80-150; 1-4 | |
| whole mix: ballad, blues; jazz | 1.5-2:1; 30 / auto; at most 1-2; jazz under 1-1.5 or none | |

- Compress before the reverb; hold the reverb itself down by the dry sound, so that it blooms in the gaps.
- An attack under 5-10 ms on a low note bends the wave itself (50 Hz: 20 ms a period).
- A crushed copy under the clean one: 8:1 and over, 8-12 dB; bring it up until it is noticed, then 1-2 dB back.
- Stereo layers: both sides take the same gain.
