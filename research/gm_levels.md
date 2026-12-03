# The General MIDI programs' levels against the SoundFonts

tools/gmcompare.py levels. Each melodic program plays five keys over the middle of its GM range at velocities 40, 64, 96, 127 (held 2 s), after a piano's C3, C4, C5 at velocity 96 in the same file. Measure: loudest 400 ms, K-weighted (BS.1770), each synth's note against its own piano, averaged over the keys. pajupilli less the mean of FluidR3, TimGM6mb, Jnsgm2, SGM, dB: positive = pajupilli's instrument is louder against its piano than the fonts'. sd: the spread of the four fonts (their standard deviation) at velocity 96. The dynamic range is v127 less v40.

## Re-measured 2026-12-01: the piano is 7.4 dB louder than in the stored numbers

Written by hand (`gmcompare.py levels` rewrites this file). All 128 programs, the four fonts and pajupilli; the binary: 370928e and the uncommitted work of 2026-12-01 09:30
(sha256 5f1dd0e3...), one core, `--force --jobs 1`. Why: the synth basses measured 8-10 dB under the stored reference (`synth_bass.md` 7). The stored numbers were
those of 3526e8b (2026-11-22): built again, it gives the stored anchor to 0.1 dB. The trims (`src/gmlevels_data.h`) are not touched.

- **The fonts' side did not move**: within 0.02 dB in every program (0.1 in any note).
- **pajupilli's piano did**: the anchor (C3, C4, C5 at velocity 96, loudest 400 ms) went from -21.1 to -13.7 dB, +7.4: the grand's new scale, stretch and voicing +4.3
  (8b30bbc -0.5, c211a25 +2.5, 33fe28c +1.9, 8257e31 +0.4), 2 dB by ear on 2026-11-28 (`levels_data.h`, 11.8), +1.1 later that day (between the builds of 17:04 and 20:01; not
  looked into), +0.1 since. C3 +11.3, C4 +7.9, C5 +2.8 dB. Every instrument measured against it seems 7.4 dB too quiet; median of the misses -7.6 dB.
- **The synth basses**: 8.6 and 8.8 dB under = 7.4 the piano + 1.2 and 1.3 their own (Bass 1: -22.0 stored; -22.5 on 11-22, -23.1 on 11-28, -24.8 the old patch
  on 11-30, the 7 % reverb 1.1 dB of that, -23.2 the new patch). No trim was lost, and the one-off measurement was right.
- **Do not `--emit` from these numbers unread**: it would raise nearly everything 5-8 dB (some onto the +15 dB clip) to follow a piano that was partly set by ear, where the piano 7 dB
  down against the rest is the same thing; and it would drop the rows made by hand (`baroque-flute`, the synth basses' `-clean`, `pad-choir`, `lead-voice`).
- **The piano's reading depends on the file**: two grand channels make the first the bright piano (program 1's own file: -15.3), a bass as in jazz -14.9, the church organ -14.7.
- **GM 77 `bottle` is left out: it blows up** (up to +143 dB, from the first note: key 67 at velocity 40). The build of 2026-11-27 18:19 does it too, 8257e31 (11-24) does not.
- **GM 92 `choir-pad` is 31 dB under**: it took `pad-choir`'s place on 2026-11-26 (5d0fe40) and has no row in either table of levels (`pad-choir` -5.2 and +3.3). `voice-lead` (GM 86,
  for `lead-voice`) has none either, but the singer's level is at the fonts' (+0.1).

Programs whose own level moved by over 2 dB (weighted as `--emit`; own: before the piano is taken off; miss: pajupilli less the fonts, both against their pianos).
The miss of every other measured program moved by -5.4 to -9.3 dB, by the piano (the grand's by -4.1 and the church organ's by -3.8: their files' anchors):

| GM | pajupilli | miss stored | miss now | fonts' reference | piano anchor | own |
|---|---|---|---|---|---|---|
| 2 | bright-piano | +0.0 | -4.1 | +0.0 | +7.4 | +3.2 |
| 3 | electric-grand | +0.0 | -11.4 | +0.0 | +7.4 | -4.0 |
| 4 | honky-tonk | +0.1 | -9.5 | +0.0 | +7.4 | -2.2 |
| 5 | electric-piano-1 | -0.1 | -15.5 | +0.0 | +7.4 | -8.0 |
| 11 | music-box | +0.1 | -4.5 | +0.0 | +7.4 | +2.8 |
| 12 | vibraphone | -0.0 | -10.4 | +0.0 | +7.4 | -3.0 |
| 38 | slap-bass-2 | -0.0 | -3.8 | +0.0 | +7.4 | +3.6 |
| 48 | timpani | +0.1 | -8.3 | +0.0 | +6.2 | -2.1 |
| 53 | choir | -0.1 | -10.1 | +0.0 | +7.4 | -2.6 |
| 54 | voice-oohs | +0.0 | -9.4 | +0.0 | +7.4 | -2.1 |
| 62 | brass-section | +7.4 | -12.3 | +0.0 | +7.4 | -12.3 |
| 65 | soprano-sax | +0.1 | -2.6 | +0.0 | +7.4 | +4.7 |
| 66 | alto-sax | +0.1 | -4.6 | +0.0 | +7.4 | +2.8 |
| 67 | tenor-sax | +0.1 | -1.8 | +0.0 | +7.4 | +5.6 |
| 68 | baritone-sax | +0.1 | -1.0 | +0.0 | +7.4 | +6.3 |
| 69 | oboe | +0.0 | -2.4 | -0.0 | +7.4 | +4.9 |
| 70 | english-horn | -0.0 | -3.1 | +0.0 | +7.4 | +4.3 |
| 71 | bassoon | -0.0 | -4.2 | +0.0 | +7.4 | +3.2 |
| 72 | clarinet | -0.1 | -3.3 | +0.0 | +7.4 | +4.1 |
| 73 | piccolo | -0.0 | -4.5 | +0.0 | +7.4 | +2.9 |
| 74 | flute | -0.1 | -1.8 | +0.0 | +7.4 | +5.7 |
| 75 | recorder | -0.1 | -5.4 | +0.0 | +7.4 | +2.1 |
| 76 | panflute | -0.2 | -2.8 | +0.0 | +7.4 | +4.7 |
| 78 | shakuhachi | -0.1 | +3.3 | +0.0 | +7.4 | +10.8 |
| 79 | whistle | -0.1 | -2.1 | +0.0 | +7.4 | +5.4 |
| 86 | voice-lead | -0.1 | +0.1 | +0.0 | +7.4 | +7.6 |
| 88 | lead-bass+lead | -0.1 | -10.7 | +0.0 | +7.4 | -3.2 |
| 92 | choir-pad | -0.0 | -31.0 | +0.0 | +7.4 | -23.6 |
| 98 | fx-soundtrack | -0.0 | -9.6 | -0.0 | +7.4 | -2.2 |
| 103 | fx-echoes | -0.1 | -10.0 | +0.0 | +7.4 | -2.5 |
| 110 | bagpipe | +0.0 | -10.2 | +0.0 | +7.4 | -2.9 |
| 117 | taiko | +0.0 | -11.7 | +0.0 | +7.4 | -4.4 |

- **2026-12-03, the ocarina**: its key row moved under the velocity cap (its keys' gains and the velocity's stop at
  +6 dB together; the row's top now +2, the level file +12 for it, `tools/gmcompare.py` KY_WIDE/LV_WIDE) and refitted
  dry. Its trim set so its miss stays its own of before, -5.7 dB (13.0 in `src/gmlevels_data.h`), not brought to 0
  while the rest read 5-9 dB under through the piano. This section was lost to a rewrite on 2026-12-03 and put back;
  the tool now keeps the sections between the header and "## Summary".

## Summary

| | v40 | v64 | v96 | v127 |
|---|---|---|---|---|
| mean | -4.8 | -6.8 | -7.9 | -8.9 |
| mean abs | 5.7 | 6.9 | 8.0 | 8.9 |
| within 3 dB | 21 % | 10 % | 5 % | 6 % |

The fonts' own spread at v96: median sd 3.0 dB. Dynamic range v40-v127: pajupilli median 14.3 dB, fonts 17.5 dB.

## Piano

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 1 | Acoustic Grand Piano | grand-piano | -1.3 | -2.6 | -0.4 | -0.5 | -1.5 | 0.5 | 18.3 / 17.3 | -1.7 / -1.2 |
| 2 | Bright Acoustic Piano | bright-piano | -4.3 | -4.9 | -3.5 | -4.1 | -4.5 | 0.7 | 17.4 / 17.0 | -4.5 / -0.4 |
| 3 | Electric Grand Piano | electric-grand | -11.7 | -13.7 | -11.1 | -10.6 | -11.5 | 2.2 | 19.9 / 17.8 | -10.1 / 0.4 |
| 4 | Honky-tonk Piano | honky-tonk | -9.5 | -6.3 | -8.5 | -10.7 | -12.5 | 1.9 | 11.3 / 17.5 | -9.3 / 1.4 |
| 5 | Electric Piano 1 | electric-piano-1 | -16.0 | -13.5 | -14.7 | -16.5 | -19.2 | 2.0 | 11.8 / 17.6 | -12.9 / 3.6 |
| 6 | Electric Piano 2 | electric-piano-2 | -8.5 | -2.8 | -8.1 | -10.5 | -12.4 | 2.3 | 8.1 / 17.6 | -9.8 / 0.7 |
| 7 | Harpsichord | harpsichord | -5.9 | +4.3 | -3.5 | -10.7 | -13.7 | 1.4 | -0.4 / 17.5 | -10.0 / 0.7 |
| 8 | Clavi | clavi | -7.4 | -3.4 | -7.2 | -8.6 | -10.5 | 2.6 | 10.4 / 17.5 | -8.7 / -0.1 |

## Chromatic percussion

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 9 | Celesta | celesta | -5.9 | -2.8 | -5.1 | -6.7 | -8.9 | 2.5 | 11.5 / 17.6 | -6.2 / 0.5 |
| 10 | Glockenspiel | glockenspiel | -6.5 | -3.2 | -5.7 | -7.7 | -9.6 | 1.7 | 11.5 / 17.9 | -6.8 / 0.9 |
| 11 | Music Box | music-box | -4.4 | +1.8 | -2.9 | -6.7 | -9.8 | 3.7 | 5.9 / 17.5 | -7.0 / -0.3 |
| 12 | Vibraphone | vibraphone | -10.5 | -11.1 | -11.0 | -9.7 | -10.2 | 4.1 | 18.6 / 17.7 | -8.2 / 1.5 |
| 13 | Marimba | marimba | -7.3 | -5.4 | -6.4 | -7.9 | -9.6 | 3.2 | 13.4 / 17.5 | -8.7 / -0.9 |
| 14 | Xylophone | xylophone | -6.9 | -3.5 | -5.3 | -7.8 | -10.8 | 3.5 | 10.4 / 17.7 | -14.1 / -6.4 |
| 15 | Tubular Bells | tubular-bells | -8.0 | -3.3 | -7.3 | -9.4 | -12.1 | 3.4 | 8.7 / 17.5 | -7.2 / 2.3 |
| 16 | Dulcimer | dulcimer | -6.5 | -3.7 | -5.8 | -7.4 | -9.0 | 3.3 | 12.3 / 17.6 | -10.9 / -3.5 |

## Organ

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 17 | Drawbar Organ | drawbar-organ | -9.1 | +0.2 | -7.2 | -12.9 | -16.4 | 2.7 | 1.3 / 17.9 | -8.2 / 4.7 |
| 18 | Percussive Organ | percussive-organ | -7.9 | +1.2 | -6.2 | -11.7 | -15.0 | 2.1 | 1.3 / 17.5 | -10.1 / 1.6 |
| 19 | Rock Organ | rock-organ | -1.6 | +7.8 | +0.3 | -5.6 | -8.8 | 3.5 | 0.9 / 17.5 | -4.1 / 1.6 |
| 20 | Church Organ | organ-plan | -3.6 | +6.0 | -1.0 | -7.7 | -11.8 | 2.0 | -0.3 / 17.5 | -4.0 / 3.7 |
| 21 | Reed Organ | reed-organ | -6.5 | -3.4 | -5.9 | -7.7 | -9.1 | 2.4 | 11.8 / 17.5 | -2.3 / 5.3 |
| 22 | Accordion | accordion | -8.1 | -3.9 | -7.9 | -9.1 | -11.4 | 1.9 | 10.1 / 17.5 | -5.1 / 4.0 |
| 23 | Harmonica | harmonica | -7.9 | -3.6 | -6.8 | -9.6 | -11.5 | 2.4 | 9.6 / 17.6 | -6.9 / 2.7 |
| 24 | Tango Accordion | bandoneon | -6.5 | -3.2 | -6.4 | -7.5 | -9.0 | 1.6 | 11.7 / 17.5 | -2.7 / 4.8 |

## Guitar

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 25 | Nylon Guitar | nylon-guitar | -8.0 | -9.0 | -8.8 | -6.4 | -7.9 | 3.3 | 18.6 / 17.5 | -5.1 / 1.2 |
| 26 | Steel Guitar | steel-guitar | -7.9 | -5.6 | -7.2 | -8.4 | -10.3 | 3.9 | 12.8 / 17.5 | -8.2 / 0.2 |
| 27 | Jazz Guitar | jazz-guitar | -9.6 | -9.9 | -8.6 | -9.4 | -10.3 | 3.2 | 18.0 / 18.4 | -5.6 / 3.9 |
| 28 | Clean Guitar | clean-guitar | -7.2 | -6.0 | -6.3 | -7.1 | -9.3 | 2.6 | 14.3 / 17.6 | -6.2 / 1.0 |
| 29 | Muted Guitar | muted-guitar | -8.4 | -8.4 | -7.1 | -7.8 | -10.2 | 5.1 | 15.8 / 17.5 | -11.4 / -3.6 |
| 30 | Overdriven Guitar | overdriven-guitar | -7.8 | -8.0 | -6.9 | -6.0 | -10.1 | 3.5 | 15.4 / 17.5 | -2.4 / 3.6 |
| 31 | Distortion Guitar | distortion-guitar | -8.6 | -3.6 | -8.8 | -9.3 | -12.6 | 5.6 | 8.5 / 17.5 | -2.4 / 6.8 |
| 32 | Guitar Harmonics | guitar-harmonics | -6.7 | -5.9 | -6.2 | -6.8 | -7.6 | 2.8 | 15.9 / 17.5 | -2.9 / 3.9 |

## Bass

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 33 | Acoustic Bass | double-bass | -7.9 | -5.1 | -7.9 | -9.0 | -9.4 | 2.5 | 13.2 / 17.5 | -6.7 / 2.4 |
| 34 | Finger Bass | electric-bass | -5.7 | -4.6 | -4.3 | -5.5 | -8.6 | 2.5 | 13.5 / 17.5 | -3.6 / 1.8 |
| 35 | Pick Bass | pick-bass | -7.1 | -6.1 | -6.5 | -6.6 | -9.1 | 4.0 | 14.5 / 17.5 | -6.0 / 0.6 |
| 36 | Fretless Bass | fretless-bass | -8.3 | -5.4 | -8.2 | -9.3 | -10.4 | 2.8 | 12.5 / 17.5 | -6.7 / 2.6 |
| 37 | Slap Bass 1 | slap-bass-1 | -5.9 | -4.1 | -5.4 | -7.6 | -6.3 | 5.7 | 15.3 / 17.5 | -6.9 / 0.7 |
| 38 | Slap Bass 2 | slap-bass-2 | -3.7 | -1.8 | -3.4 | -4.2 | -5.5 | 4.5 | 13.8 / 17.5 | -4.6 / -0.4 |
| 39 | Synth Bass 1 | synth-bass-1 | -8.6 | -8.1 | -8.8 | -8.7 | -8.9 | 3.2 | 16.7 / 17.5 | -6.0 / 2.7 |
| 40 | Synth Bass 2 | synth-bass-2 | -8.6 | -7.7 | -9.4 | -9.1 | -8.1 | 1.7 | 17.1 / 17.5 | -4.2 / 4.9 |

## Strings

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 41 | Violin | violin | -6.6 | -7.6 | -6.0 | -6.6 | -6.2 | 3.5 | 18.9 / 17.5 | -1.1 / 5.5 |
| 42 | Viola | viola | -8.4 | -7.3 | -8.7 | -8.4 | -9.0 | 3.1 | 15.9 / 17.6 | -3.7 / 4.7 |
| 43 | Cello | cello | -6.1 | -6.4 | -6.9 | -6.0 | -5.2 | 2.6 | 18.7 / 17.5 | -0.2 / 5.8 |
| 44 | Contrabass | contrabass | -6.4 | -6.6 | -6.6 | -6.1 | -6.2 | 3.9 | 18.0 / 17.5 | -2.3 / 3.8 |
| 45 | Tremolo Strings | tremolo-strings | -6.4 | -6.6 | -6.5 | -6.0 | -6.5 | 3.5 | 17.7 / 17.5 | -2.5 / 3.5 |
| 46 | Pizzicato Strings | pizzicato-strings | -0.3 | -0.1 | +1.7 | -0.6 | -2.2 | 3.4 | 15.4 / 17.5 | -1.6 / -1.0 |
| 47 | Orchestral Harp | harp | -7.7 | -5.0 | -7.4 | -8.7 | -9.9 | 3.7 | 12.6 / 17.5 | -6.1 / 2.5 |
| 48 | Timpani | timpani | -8.1 | -11.4 | -11.9 | -5.4 | -3.7 | 4.0 | 25.3 / 17.6 | -7.2 / -1.8 |

## Ensemble

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 49 | String Ensemble 1 | strings | -6.5 | -6.8 | -6.0 | -6.4 | -6.6 | 3.7 | 17.7 / 17.5 | -3.2 / 3.2 |
| 50 | String Ensemble 2 | slow-strings | -6.3 | -5.3 | -6.2 | -6.8 | -6.9 | 4.3 | 15.9 / 17.5 | -4.0 / 2.8 |
| 51 | Synth Strings 1 | synth-strings-1 | -7.7 | -7.8 | -8.2 | -7.2 | -7.4 | 2.2 | 17.9 / 17.5 | -4.2 / 3.0 |
| 52 | Synth Strings 2 | synth-strings-2 | -8.3 | -8.0 | -8.1 | -8.5 | -8.6 | 2.2 | 16.8 / 17.4 | -3.6 / 5.0 |
| 53 | Choir Aahs | choir | -9.6 | -9.9 | -12.4 | -9.7 | -6.5 | 2.5 | 21.0 / 17.5 | -5.0 / 4.7 |
| 54 | Voice Oohs | voice-oohs | -9.0 | -6.7 | -10.4 | -10.3 | -8.7 | 2.4 | 15.5 / 17.5 | -7.7 / 2.6 |
| 55 | Synth Voice | synth-voice | -6.6 | -8.1 | -7.0 | -6.5 | -4.9 | 2.9 | 20.7 / 17.5 | -3.1 / 3.4 |
| 56 | Orchestra Hit | orchestra-hit | -8.9 | -7.5 | -9.0 | -9.2 | -9.9 | 2.0 | 15.2 / 17.5 | -6.6 / 2.7 |

## Brass

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 57 | Trumpet | trumpet | -8.5 | -3.7 | -9.6 | -10.7 | -10.0 | 3.7 | 11.3 / 17.6 | -10.5 / 0.2 |
| 58 | Trombone | trombone | -6.7 | -2.6 | -7.1 | -8.5 | -8.4 | 2.2 | 11.6 / 17.4 | -5.2 / 3.3 |
| 59 | Tuba | tuba | -4.9 | -2.1 | -6.0 | -6.5 | -5.1 | 2.5 | 14.5 / 17.5 | -1.9 / 4.6 |
| 60 | Muted Trumpet | muted-trumpet | -7.9 | -3.6 | -8.6 | -10.1 | -9.2 | 2.2 | 12.9 / 18.5 | -10.0 / 0.1 |
| 61 | French Horn | horn | -5.9 | -3.2 | -6.9 | -6.9 | -6.6 | 2.5 | 14.1 / 17.5 | 0.2 / 7.2 |
| 62 | Brass Section | brass-section | -12.2 | -10.5 | -11.2 | -12.8 | -14.3 | 2.0 | 13.9 / 17.6 | -11.0 / 1.8 |
| 63 | Synth Brass 1 | synth-brass-1 | -8.1 | -6.8 | -7.8 | -8.5 | -9.3 | 3.2 | 15.1 / 17.5 | -5.9 / 2.6 |
| 64 | Synth Brass 2 | synth-brass-2 | -8.5 | -8.1 | -8.4 | -8.3 | -9.1 | 3.0 | 16.5 / 17.5 | -5.3 / 3.0 |

## Reed

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 65 | Soprano Sax | soprano-sax | -2.5 | +1.1 | -2.4 | -3.5 | -5.1 | 2.3 | 11.4 / 17.6 | 1.4 / 4.9 |
| 66 | Alto Sax | alto-sax | -4.3 | -0.5 | -4.6 | -5.7 | -6.3 | 3.3 | 11.7 / 17.5 | -1.1 / 4.6 |
| 67 | Tenor Sax | tenor-sax | -1.4 | +2.6 | -2.0 | -2.8 | -3.6 | 4.0 | 11.4 / 17.5 | 0.4 / 3.2 |
| 68 | Baritone Sax | baritone-sax | -0.7 | +2.1 | -1.8 | -1.5 | -1.5 | 2.3 | 14.0 / 17.5 | 1.6 / 3.1 |
| 69 | Oboe | oboe | -2.1 | +2.0 | -2.3 | -3.8 | -4.5 | 2.3 | 11.0 / 17.5 | 2.6 / 6.4 |
| 70 | English Horn | english-horn | -2.8 | -0.3 | -3.7 | -3.7 | -3.7 | 2.9 | 14.2 / 17.5 | 2.3 / 6.0 |
| 71 | Bassoon | bassoon | -3.8 | +0.4 | -4.1 | -5.8 | -5.9 | 2.9 | 11.2 / 17.5 | -1.9 / 3.9 |
| 72 | Clarinet | clarinet | -3.0 | +0.3 | -3.9 | -4.2 | -4.1 | 3.9 | 13.1 / 17.5 | 1.3 / 5.6 |

## Pipe

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 73 | Piccolo | piccolo | -4.1 | -0.4 | -5.1 | -5.5 | -5.6 | 3.0 | 12.4 / 17.5 | 0.2 / 5.6 |
| 74 | Flute | flute | -1.3 | +1.8 | -2.6 | -2.9 | -1.5 | 2.2 | 14.3 / 17.5 | 4.1 / 7.0 |
| 75 | Recorder | recorder | -5.1 | +0.6 | -4.2 | -7.4 | -9.5 | 1.6 | 7.2 / 17.4 | -0.2 / 7.2 |
| 76 | Pan Flute | panflute | -2.4 | +2.0 | -3.2 | -4.2 | -4.3 | 2.0 | 11.3 / 17.5 | 0.8 / 5.1 |
| 77 | Blown Bottle | | missing | | | | | | | |
| 78 | Shakuhachi | shakuhachi | +3.5 | +7.2 | +2.4 | +3.2 | +1.3 | 1.9 | 11.6 / 17.5 | 8.5 / 5.3 |
| 79 | Whistle | whistle | -1.5 | +2.6 | -2.7 | -3.9 | -2.1 | 1.6 | 12.8 / 17.5 | 5.9 / 9.8 |
| 80 | Ocarina | ocarina | +0.3 | +3.6 | -0.3 | -2.2 | +0.2 | 3.2 | 14.1 / 17.5 | 6.6 / 8.8 |

## Synth lead

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 81 | Lead 1 (square) | lead-square | -7.9 | -7.2 | -7.9 | -8.1 | -8.5 | 2.7 | 16.2 / 17.5 | -1.3 / 6.8 |
| 82 | Lead 2 (sawtooth) | lead-saw | -7.9 | -7.0 | -7.9 | -8.1 | -8.6 | 2.9 | 15.9 / 17.5 | -4.0 / 4.1 |
| 83 | Lead 3 (calliope) | lead-calliope | -8.3 | -7.7 | -7.9 | -9.0 | -8.7 | 4.0 | 16.9 / 17.9 | -4.4 / 4.5 |
| 84 | Lead 4 (chiff) | lead-chiff | -8.1 | -7.0 | -7.7 | -8.6 | -9.0 | 3.7 | 16.0 / 18.0 | -4.5 / 4.0 |
| 85 | Lead 5 (charang) | lead-charang | -8.1 | -8.1 | -8.0 | -8.2 | -8.2 | 4.0 | 17.4 / 17.6 | -5.2 / 3.0 |
| 86 | Lead 6 (voice) | voice-lead | +0.2 | +8.1 | +4.3 | -4.5 | -7.2 | 2.9 | 2.2 / 17.5 | 1.3 / 5.7 |
| 87 | Lead 7 (fifths) | lead-fifths | -8.5 | -7.7 | -8.5 | -8.8 | -8.9 | 3.3 | 16.3 / 17.5 | -5.0 / 3.8 |
| 88 | Lead 8 (bass + lead) | lead-bass+lead | -10.7 | -9.5 | -10.2 | -11.2 | -11.9 | 2.9 | 15.1 / 17.5 | -4.7 / 6.5 |

## Synth pad

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 89 | Pad 1 (new age) | pad-new-age | -9.1 | -7.8 | -8.8 | -9.3 | -10.3 | 3.4 | 15.1 / 17.5 | -7.9 / 1.3 |
| 90 | Pad 2 (warm) | pad-warm | -8.4 | -7.4 | -9.1 | -9.1 | -7.9 | 3.0 | 17.0 / 17.5 | -5.0 / 4.1 |
| 91 | Pad 3 (polysynth) | pad-polysynth | -8.4 | -7.7 | -8.5 | -8.6 | -9.0 | 2.9 | 16.3 / 17.5 | -3.9 / 4.7 |
| 92 | Pad 4 (choir) | choir-pad | -30.5 | -28.6 | -31.6 | -32.5 | -29.1 | 3.0 | 17.0 / 17.5 | -29.1 / 3.4 |
| 93 | Pad 5 (bowed) | pad-bowed | -7.4 | -6.9 | -7.4 | -7.6 | -7.7 | 3.0 | 16.7 / 17.5 | -6.3 / 1.3 |
| 94 | Pad 6 (metallic) | pad-metallic | -7.4 | -7.0 | -6.8 | -8.1 | -7.7 | 3.9 | 16.8 / 17.5 | -5.4 / 2.8 |
| 95 | Pad 7 (halo) | pad-halo | -6.2 | -3.8 | -5.3 | -7.5 | -8.0 | 3.5 | 13.3 / 17.5 | -4.0 / 3.5 |
| 96 | Pad 8 (sweep) | pad-sweep | -8.4 | -6.4 | -8.3 | -8.8 | -9.9 | 4.6 | 14.1 / 17.7 | -6.8 / 2.0 |

## Synth effects

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 97 | FX 1 (rain) | fx-rain | -7.5 | -7.4 | -5.7 | -8.2 | -8.5 | 3.4 | 16.0 / 17.1 | -6.9 / 1.4 |
| 98 | FX 2 (soundtrack) | fx-soundtrack | -9.6 | -9.1 | -9.7 | -9.6 | -9.8 | 2.7 | 17.0 / 17.6 | -6.0 / 3.7 |
| 99 | FX 3 (crystal) | fx-crystal | -6.5 | -3.8 | -7.3 | -7.3 | -7.7 | 4.8 | 13.6 / 17.6 | -6.2 / 1.0 |
| 100 | FX 4 (atmosphere) | fx-atmosphere | -8.4 | -6.3 | -8.1 | -8.5 | -10.7 | 4.0 | 13.3 / 17.7 | -5.7 / 2.8 |
| 101 | FX 5 (brightness) | fx-brightness | -8.5 | -7.5 | -8.1 | -8.5 | -9.7 | 3.2 | 15.3 / 17.5 | -5.5 / 3.0 |
| 102 | FX 6 (goblins) | fx-goblins | -8.7 | -4.7 | -8.0 | -10.1 | -12.0 | 3.0 | 10.1 / 17.3 | -5.3 / 4.8 |
| 103 | FX 7 (echoes) | fx-echoes | -10.0 | -8.9 | -9.3 | -10.7 | -11.4 | 2.9 | 15.4 / 17.9 | -6.1 / 4.5 |
| 104 | FX 8 (sci-fi) | fx-sci-fi | -8.6 | -2.1 | -7.5 | -10.6 | -14.2 | 3.3 | 5.8 / 17.9 | -7.3 / 3.3 |

## Ethnic

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 105 | Sitar | sitar | -7.9 | -6.3 | -8.1 | -8.8 | -8.5 | 2.5 | 15.3 / 17.6 | -6.9 / 1.9 |
| 106 | Banjo | banjo | -8.9 | -7.4 | -8.8 | -9.7 | -9.8 | 3.6 | 15.1 / 17.5 | -8.8 / 0.9 |
| 107 | Shamisen | shamisen | -6.6 | -4.7 | -6.4 | -7.5 | -7.9 | 2.8 | 15.1 / 18.2 | -10.8 / -3.4 |
| 108 | Koto | koto | -9.0 | -8.4 | -8.8 | -9.1 | -9.5 | 3.6 | 16.5 / 17.6 | -8.1 / 1.0 |
| 109 | Kalimba | kalimba | -9.3 | -8.0 | -8.9 | -9.5 | -10.7 | 4.4 | 14.8 / 17.5 | -12.2 / -2.7 |
| 110 | Bagpipe | bagpipe | -10.3 | -8.5 | -9.5 | -10.9 | -12.2 | 3.3 | 15.4 / 19.1 | -7.7 / 3.1 |
| 111 | Fiddle | fiddle | -9.2 | -7.3 | -8.8 | -9.8 | -10.7 | 3.7 | 14.1 / 17.5 | -4.5 / 5.3 |
| 112 | Shanai | shehnai | -7.0 | -5.9 | -7.0 | -7.1 | -8.1 | 2.4 | 17.5 / 19.7 | -2.2 / 4.9 |

## Percussive

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 113 | Tinkle Bell | tinkle-bell | -6.8 | -6.1 | -6.2 | -6.3 | -8.4 | 2.6 | 15.2 / 17.5 | -6.3 / 0.0 |
| 114 | Agogo | agogo | -7.5 | -6.6 | -6.7 | -7.3 | -9.6 | 3.0 | 14.5 / 17.5 | -11.7 / -4.3 |
| 115 | Steel Drums | steel-drums | -7.0 | -6.3 | -7.0 | -6.9 | -7.7 | 2.4 | 16.1 / 17.5 | -5.8 / 1.1 |
| 116 | Woodblock | woodblock | -7.9 | -7.3 | -7.5 | -8.2 | -8.8 | 2.9 | 16.1 / 17.5 | -14.2 / -6.0 |
| 117 | Taiko Drum | taiko | -11.7 | -11.8 | -11.3 | -12.5 | -11.1 | 2.3 | 18.3 / 17.5 | -11.4 / 1.1 |
| 118 | Melodic Tom | melodic-tom | -6.0 | -5.3 | -6.0 | -6.3 | -6.5 | 1.8 | 16.3 / 17.5 | -7.3 / -1.0 |
| 119 | Synth Drum | synth-drum | -6.6 | -4.8 | -6.1 | -7.3 | -8.1 | 3.3 | 14.2 / 17.5 | -4.2 / 3.0 |
| 120 | Reverse Cymbal | reverse-cymbal | -7.7 | -1.8 | -6.1 | -10.0 | -12.8 | 4.3 | 6.5 / 17.5 | -11.1 / -1.1 |

## Sound effects

| GM | program | pajupilli | mean | v40 | v64 | v96 | v127 | sd | range pj / fonts | re piano v96 pj / fonts |
|---|---|---|---|---|---|---|---|---|---|---|
| 121 | Guitar Fret Noise | fret-noise | -7.6 | -1.4 | -7.0 | -9.3 | -12.6 | 3.2 | 6.3 / 17.5 | -13.4 / -4.0 |
| 122 | Breath Noise | breath-noise | -7.4 | +0.6 | -5.0 | -10.4 | -14.7 | 8.3 | 2.2 / 17.6 | -20.6 / -10.2 |
| 123 | Seashore | seashore | -8.0 | -4.7 | -6.1 | -9.2 | -11.9 | 3.0 | 10.3 / 17.5 | -7.2 / 2.0 |
| 124 | Bird Tweet | bird-tweet | -7.7 | -7.2 | -7.1 | -7.5 | -9.2 | 2.6 | 15.5 / 17.5 | -4.7 / 2.8 |
| 125 | Telephone Ring | telephone | -6.0 | +3.4 | -3.7 | -10.0 | -13.9 | 2.7 | 0.3 / 17.5 | -6.4 / 3.6 |
| 126 | Helicopter | helicopter | -8.5 | -6.8 | -8.2 | -8.6 | -10.6 | 3.7 | 13.7 / 17.5 | -13.2 / -4.7 |
| 127 | Applause | applause | -7.8 | -6.7 | -7.3 | -7.3 | -9.8 | 3.0 | 14.1 / 17.3 | -6.6 / 0.7 |
| 128 | Gunshot | gunshot | -8.3 | -7.3 | -7.6 | -8.0 | -10.2 | 2.3 | 14.6 / 17.5 | -7.5 / 0.5 |

