# The practice round for intervals

Written by tools/intervals.py report from research/intervals/*.json. Each program plays every interval 1..12 up
and down from keys over its range, slurred and detached, velocity 80, -director off, dry; the new note against
the same key begun alone, at the same time after its start. Pitch in cents, level in dB.

- n: the intervals measured (both keys inside the compass: each sounds alone at its own octave); dies: the new note
  settled over 15 dB under the same note alone;
- glide: ms until the new note is within 50 c of the note alone (the slur's passage), median / 90th;
- sag: the lowest 100 ms mean of the new note's pitch against the note alone, from 30 ms after the glide to 400 ms,
  10th percentile over the cells; peak: the highest, 90th; set: |settled pitch, 450-750 ms|, 90th;
- rec: ms until the 200 ms mean stays within 10 c of the note alone, median / 90th;
- after: the level 50-450 ms against the note alone, median (a note in a phrase against one out of silence);
- by iv: the level 50-450 ms / 450-750 ms against the mean of every interval into the same key, 10th .. 90th.

| program | art | n | dies | glide | sag | peak | set | rec | after | by iv 50-450 | by iv 450-750 |
|---|---|---|---|---|---|---|---|---|---|---|---|
| 1 grand-piano | legato | 370 | 0 | 32 / 79 | -4 | 3 | 0 | 0 / 95 | +0.0 | -0.2 .. +0.2 | -0.1 .. +0.1 |
| 1 grand-piano | detached | 370 | 0 | 22 / 42 | -0 | 2 | 0 | 0 / 87 | -0.0 | -0.1 .. +0.1 | -0.1 .. +0.1 |
| 2 bright-piano | legato | 387 | 0 | 32 / 64 | -3 | 3 | 0 | 6 / 95 | +0.0 | -0.2 .. +0.2 | -0.1 .. +0.2 |
| 2 bright-piano | detached | 387 | 0 | 16 / 37 | -0 | 2 | 0 | 0 / 83 | +0.0 | -0.1 .. +0.1 | -0.1 .. +0.1 |
| 3 electric-grand | legato | 393 | 0 | 43 / 180 | -8 | 3 | 0 | 18 / 97 | +0.1 | -0.3 .. +0.3 | -0.3 .. +0.3 |
| 3 electric-grand | detached | 393 | 0 | 28 / 88 | -0 | 0 | 0 | 0 / 91 | +0.0 | -0.1 .. +0.1 | -0.1 .. +0.1 |
| 4 honky-tonk | legato | 340 | 0 | 27 / 181 | -14 | 11 | 1 | 85 / 229 | -0.1 | -0.8 .. +0.7 | -0.3 .. +0.3 |
| 4 honky-tonk | detached | 340 | 0 | 18 / 51 | -7 | 6 | 1 | 75 / 125 | +0.0 | -0.5 .. +0.5 | -0.1 .. +0.1 |
| 5 electric-piano-1 | legato | 459 | 0 | 45 / 80 | -14 | 12 | 2 | 95 / 129 | +0.1 | -1.2 .. +1.1 | -1.2 .. +1.2 |
| 5 electric-piano-1 | detached | 459 | 0 | 20 / 43 | -9 | 8 | 3 | 0 / 88 | +0.0 | -1.0 .. +1.1 | -1.3 .. +1.2 |
| 6 electric-piano-2 | legato | 489 | 0 | 35 / 81 | -11 | 8 | 3 | 87 / 101 | -0.3 | -1.5 .. +1.4 | -1.9 .. +2.0 |
| 6 electric-piano-2 | detached | 489 | 0 | 19 / 41 | -3 | 3 | 3 | 17 / 92 | -0.2 | -1.6 .. +1.6 | -1.9 .. +2.0 |
| 7 harpsichord | legato | 306 | 0 | 51 / 88 | -1 | 0 | 0 | 96 / 107 | +0.0 | -0.2 .. +0.2 | -0.1 .. +0.1 |
| 7 harpsichord | detached | 306 | 0 | 26 / 81 | -0 | 0 | 0 | 0 / 94 | +0.0 | -0.2 .. +0.2 | -0.1 .. +0.1 |
| 8 clavi | legato | 306 | 0 | 39 / 81 | -7 | 5 | 0 | 89 / 140 | +0.0 | -0.3 .. +0.2 | -0.0 .. +0.0 |
| 8 clavi | detached | 306 | 0 | 13 / 41 | 0 | 0 | 0 | 0 / 94 | +0.0 | -0.1 .. +0.1 | -0.0 .. +0.0 |
| 9 celesta | legato | 264 | 0 | 43 / 96 | -22 | 16 | 12 | 117 / 699 | +0.1 | -0.6 .. +0.6 | -0.6 .. +0.5 |
| 9 celesta | detached | 264 | 0 | 20 / 40 | -9 | 6 | 12 | 83 / 699 | +0.0 | -0.5 .. +0.5 | -0.5 .. +0.4 |
| 12 vibraphone | legato | 180 | 0 | 40 / 131 | -48 | 39 | 73 | 698 / 700 | +0.1 | -2.0 .. +1.7 | -3.2 .. +2.8 |
| 12 vibraphone | detached | 180 | 0 | 36 / 95 | -51 | 31 | 70 | 698 / 700 | +0.2 | -2.0 .. +1.7 | -3.1 .. +2.8 |
| 13 marimba | legato | 264 | 0 | 3 / 31 | -16 | 14 | 9 | 0 / 698 | +0.0 | -0.9 .. +0.8 | -1.6 .. +1.6 |
| 13 marimba | detached | 264 | 0 | 3 / 28 | -16 | 13 | 8 | 0 / 699 | -0.0 | -1.0 .. +1.1 | -1.8 .. +1.8 |
| 15 tubular-bells | legato | 5 | 0 | 50 / 577 | -44 | 38 | 28 | 700 / 700 | +1.5 | +nan .. +nan | +nan .. +nan |
| 15 tubular-bells | detached | 5 | 0 | 10 / 54 | -81 | 146 | 23 | 699 / 700 | +1.6 | +nan .. +nan | +nan .. +nan |
| 16 dulcimer | legato | 148 | 0 | 24 / 47 | -25 | 18 | 43 | 478 / 699 | +0.1 | -0.5 .. +0.6 | -0.8 .. +1.2 |
| 16 dulcimer | detached | 148 | 0 | 22 / 47 | -25 | 15 | 43 | 398 / 699 | +0.4 | -0.3 .. +0.4 | -0.8 .. +1.0 |
| 17 drawbar-organ | legato | 336 | 0 | 34 / 46 | -15 | 18 | 6 | 87 / 636 | -0.4 | -2.0 .. +2.0 | -2.0 .. +2.0 |
| 17 drawbar-organ | detached | 336 | 0 | 7 / 17 | -12 | 15 | 5 | 0 / 661 | -0.3 | -2.2 .. +2.2 | -2.4 .. +2.4 |
| 18 percussive-organ | legato | 336 | 0 | 34 / 49 | -8 | 9 | 3 | 66 / 120 | -0.5 | -2.2 .. +2.5 | -2.0 .. +2.2 |
| 18 percussive-organ | detached | 336 | 0 | 10 / 32 | -6 | 7 | 3 | 0 / 134 | +0.1 | -2.2 .. +2.1 | -2.2 .. +2.4 |
| 19 rock-organ | legato | 336 | 0 | 34 / 47 | -23 | 18 | 6 | 87 / 683 | +0.0 | -2.2 .. +2.4 | -2.6 .. +2.3 |
| 19 rock-organ | detached | 336 | 0 | 8 / 18 | -24 | 18 | 5 | 0 / 682 | +0.1 | -2.6 .. +2.6 | -2.1 .. +1.9 |
| 20 organ-plan | legato | 126 | 0 | 52 / 65 | -6 | 6 | 4 | 107 / 698 | -0.3 | -1.1 .. +1.1 | -1.1 .. +1.1 |
| 20 organ-plan | detached | 126 | 0 | 26 / 52 | -7 | 6 | 3 | 30 / 698 | +0.0 | -1.2 .. +1.1 | -1.3 .. +1.3 |
| 21 reed-organ | legato | 324 | 0 | 53 / 73 | -1 | 11 | 0 | 113 / 128 | +0.6 | -0.2 .. +0.1 | -0.2 .. +0.1 |
| 21 reed-organ | detached | 324 | 0 | 9 / 28 | -3 | 4 | 0 | 0 / 0 | +0.5 | -0.2 .. +0.2 | -0.2 .. +0.2 |
| 22 accordion | legato | 268 | 0 | 47 / 67 | -3 | 7 | 1 | 101 / 112 | +0.1 | -0.6 .. +0.8 | -0.6 .. +0.7 |
| 22 accordion | detached | 268 | 0 | 11 / 25 | -2 | 6 | 2 | 0 / 0 | +0.0 | -0.7 .. +0.8 | -0.7 .. +0.7 |
| 23 harmonica | legato | 264 | 1 | 86 / 137 | -29 | 18 | 2 | 136 / 235 | -0.5 | -0.7 .. +1.3 | -1.2 .. +1.9 |
| 23 harmonica | detached | 264 | 0 | 56 / 112 | -26 | 17 | 1 | 102 / 179 | -0.2 | -0.4 .. +0.4 | -0.7 .. +0.8 |
| 24 bandoneon | legato | 336 | 0 | 52 / 65 | -10 | 9 | 0 | 110 / 119 | +0.5 | -0.0 .. +0.0 | -0.0 .. +0.0 |
| 24 bandoneon | detached | 336 | 0 | 14 / 42 | -1 | 6 | 0 | 0 / 98 | -0.8 | -0.1 .. +0.0 | -0.0 .. +0.0 |
| 25 nylon-guitar | legato | 235 | 0 | 40 / 70 | -5 | 4 | 2 | 90 / 99 | -0.6 | -1.4 .. +1.5 | -1.4 .. +1.6 |
| 25 nylon-guitar | detached | 235 | 0 | 24 / 64 | -2 | 2 | 2 | 0 / 84 | -0.1 | -1.1 .. +1.2 | -1.2 .. +1.3 |
| 26 steel-guitar | legato | 240 | 0 | 35 / 47 | -4 | 5 | 2 | 86 / 98 | +0.2 | -1.9 .. +1.9 | -2.3 .. +1.9 |
| 26 steel-guitar | detached | 240 | 0 | 7 / 32 | -3 | 3 | 2 | 0 / 89 | +0.2 | -1.7 .. +1.5 | -1.7 .. +1.7 |
| 27 jazz-guitar | legato | 240 | 0 | 42 / 58 | -7 | 6 | 1 | 103 / 113 | +0.0 | -2.2 .. +2.2 | -2.9 .. +3.1 |
| 27 jazz-guitar | detached | 240 | 0 | 22 / 27 | -1 | 1 | 0 | 0 / 0 | +0.2 | -2.1 .. +1.5 | -2.6 .. +2.2 |
| 28 clean-guitar | legato | 210 | 1 | 28 / 43 | -9 | 5 | 5 | 84 / 260 | -0.1 | -2.5 .. +2.9 | -3.2 .. +3.1 |
| 28 clean-guitar | detached | 210 | 1 | 6 / 24 | -9 | 5 | 5 | 0 / 260 | -0.2 | -2.4 .. +2.6 | -2.9 .. +2.7 |
| 29 muted-guitar | legato | 1 | 0 | 28 / 28 | -5 | 2 | nan | 80 / 80 | -3.8 | +nan .. +nan | +nan .. +nan |
| 29 muted-guitar | detached | 1 | 0 | 30 / 30 | -4 | 2 | nan | 0 / 0 | -4.1 | +nan .. +nan | +nan .. +nan |
| 30 overdriven-guitar | legato | 225 | 3 | 28 / 45 | -5 | 4 | 5 | 81 / 97 | -0.1 | -1.9 .. +2.5 | -2.2 .. +2.8 |
| 30 overdriven-guitar | detached | 225 | 1 | 6 / 16 | -4 | 4 | 5 | 0 / 82 | -0.3 | -1.9 .. +2.2 | -2.1 .. +2.5 |
| 31 distortion-guitar | legato | 195 | 2 | 33 / 46 | -2 | 3 | 3 | 80 / 97 | +0.2 | -1.7 .. +2.2 | -1.6 .. +3.1 |
| 31 distortion-guitar | detached | 195 | 3 | 7 / 19 | -2 | 1 | 2 | 0 / 78 | +0.0 | -1.9 .. +1.9 | -1.4 .. +3.0 |
| 32 guitar-harmonics | legato | 129 | 0 | 31 / 49 | -10 | 9 | 10 | 97 / 699 | +0.5 | -1.0 .. +1.0 | -1.8 .. +1.8 |
| 32 guitar-harmonics | detached | 129 | 0 | 31 / 48 | -4 | 12 | 9 | 95 / 677 | +0.3 | -1.1 .. +1.2 | -1.7 .. +1.7 |
| 33 double-bass | legato | 200 | 0 | 28 / 79 | -26 | 13 | 16 | 100 / 699 | +0.4 | -1.8 .. +1.7 | -1.9 .. +1.9 |
| 33 double-bass | detached | 200 | 0 | 25 / 76 | -13 | 14 | 12 | 0 / 699 | -0.2 | -0.9 .. +1.1 | -1.1 .. +1.1 |
| 34 electric-bass | legato | 212 | 0 | 27 / 42 | -6 | 7 | 3 | 81 / 97 | +0.1 | -1.6 .. +1.2 | -2.0 .. +1.5 |
| 34 electric-bass | detached | 212 | 0 | 15 / 34 | -7 | 5 | 3 | 15 / 88 | -0.1 | -1.0 .. +1.2 | -0.9 .. +1.0 |
| 35 pick-bass | legato | 212 | 0 | 28 / 44 | -5 | 8 | 7 | 83 / 109 | +0.7 | -2.0 .. +2.0 | -2.2 .. +2.5 |
| 35 pick-bass | detached | 212 | 0 | 17 / 33 | -7 | 8 | 5 | 6 / 89 | +0.5 | -1.4 .. +1.4 | -1.5 .. +2.1 |
| 36 fretless-bass | legato | 212 | 0 | 30 / 41 | -10 | 14 | 7 | 80 / 195 | -0.3 | -2.5 .. +2.4 | -2.1 .. +2.5 |
| 36 fretless-bass | detached | 212 | 0 | 25 / 36 | -9 | 12 | 7 | 0 / 89 | -0.3 | -1.4 .. +1.4 | -1.5 .. +1.7 |
| 37 slap-bass-1 | legato | 212 | 0 | 33 / 56 | -10 | 11 | 6 | 75 / 132 | +0.1 | -3.8 .. +2.8 | -3.9 .. +3.5 |
| 37 slap-bass-1 | detached | 212 | 0 | 27 / 49 | -9 | 10 | 7 | 0 / 104 | +0.2 | -3.0 .. +2.3 | -3.3 .. +2.8 |
| 38 slap-bass-2 | legato | 205 | 0 | 38 / 83 | -11 | 9 | 7 | 73 / 234 | +0.1 | -1.8 .. +2.2 | -2.1 .. +2.6 |
| 38 slap-bass-2 | detached | 205 | 0 | 35 / 75 | -9 | 7 | 6 | 0 / 133 | -0.0 | -1.8 .. +1.8 | -2.1 .. +1.8 |
| 39 synth-bass-1 | legato | 212 | 0 | 39 / 58 | -10 | 9 | 2 | 85 / 104 | -0.9 | -0.6 .. +0.6 | -0.6 .. +0.6 |
| 39 synth-bass-1 | detached | 212 | 0 | 21 / 35 | -3 | 3 | 1 | 0 / 88 | +0.2 | -0.7 .. +0.6 | -0.7 .. +0.6 |
| 40 synth-bass-2 | legato | 212 | 0 | 43 / 69 | -10 | 10 | 2 | 79 / 99 | -1.0 | -0.6 .. +0.5 | -0.6 .. +0.7 |
| 40 synth-bass-2 | detached | 212 | 0 | 25 / 38 | -7 | 6 | 2 | 0 / 89 | -0.1 | -0.6 .. +0.6 | -0.8 .. +0.9 |
| 41 violin | legato | 219 | 0 | 56 / 135 | -24 | 23 | 9 | 119 / 523 | +0.7 | -1.0 .. +1.1 | -1.1 .. +0.8 |
| 41 violin | detached | 219 | 0 | 32 / 71 | -9 | 11 | 6 | 93 / 151 | +0.3 | -0.9 .. +0.9 | -0.7 .. +0.7 |
| 42 viola | legato | 252 | 0 | 62 / 170 | -20 | 22 | 8 | 118 / 450 | +0.4 | -1.3 .. +1.3 | -1.0 .. +1.0 |
| 42 viola | detached | 252 | 0 | 36 / 110 | -10 | 19 | 6 | 100 / 218 | +0.1 | -1.2 .. +1.2 | -0.9 .. +0.8 |
| 43 cello | legato | 243 | 0 | 75 / 184 | -27 | 31 | 8 | 145 / 351 | +0.5 | -1.7 .. +1.7 | -1.4 .. +1.4 |
| 43 cello | detached | 243 | 0 | 78 / 188 | -26 | 22 | 8 | 139 / 235 | -0.2 | -1.3 .. +1.4 | -1.3 .. +1.4 |
| 44 contrabass | legato | 204 | 0 | 125 / 318 | -22 | 38 | 9 | 228 / 593 | +0.8 | -1.5 .. +1.7 | -1.2 .. +1.2 |
| 44 contrabass | detached | 204 | 0 | 135 / 377 | -35 | 39 | 7 | 194 / 462 | -0.2 | -1.7 .. +2.0 | -0.8 .. +0.9 |
| 45 tremolo-strings | legato | 263 | 0 | 102 / 279 | -27 | 22 | 6 | 172 / 584 | +0.1 | -1.4 .. +1.5 | -1.5 .. +1.6 |
| 45 tremolo-strings | detached | 263 | 0 | 75 / 206 | -21 | 16 | 5 | 131 / 366 | -0.4 | -1.5 .. +1.5 | -1.6 .. +1.6 |
| 46 pizzicato-strings | legato | 108 | 0 | 49 / 97 | -31 | 26 | 19 | 228 / 699 | -1.1 | -2.6 .. +2.9 | -4.1 .. +3.6 |
| 46 pizzicato-strings | detached | 108 | 0 | 46 / 73 | -28 | 28 | 20 | 153 / 699 | -1.4 | -3.0 .. +3.0 | -3.2 .. +3.1 |
| 47 harp | legato | 296 | 0 | 48 / 65 | -26 | 22 | 45 | 114 / 699 | +0.6 | -1.4 .. +1.3 | -1.6 .. +1.6 |
| 47 harp | detached | 296 | 0 | 47 / 61 | -20 | 13 | 33 | 109 / 699 | +0.3 | -1.2 .. +1.2 | -1.5 .. +1.7 |
| 49 strings | legato | 336 | 0 | 112 / 258 | -23 | 22 | 5 | 161 / 433 | +0.5 | -1.6 .. +1.6 | -1.9 .. +1.6 |
| 49 strings | detached | 336 | 0 | 86 / 196 | -15 | 16 | 4 | 126 / 239 | -0.2 | -1.7 .. +1.9 | -1.9 .. +1.8 |
| 50 slow-strings | legato | 336 | 0 | 142 / 411 | -26 | 33 | 7 | 215 / 509 | +0.9 | -1.6 .. +1.8 | -1.9 .. +1.6 |
| 50 slow-strings | detached | 336 | 0 | 196 / 368 | -35 | 34 | 9 | 274 / 654 | +0.5 | -1.6 .. +1.6 | -1.6 .. +1.6 |
| 51 synth-strings-1 | legato | 336 | 0 | 172 / 386 | -63 | 51 | 16 | 528 / 699 | -0.1 | -1.1 .. +1.0 | -1.1 .. +1.2 |
| 51 synth-strings-1 | detached | 336 | 0 | 95 / 248 | -62 | 50 | 11 | 424 / 698 | +0.9 | -0.9 .. +1.0 | -1.2 .. +1.3 |
| 52 synth-strings-2 | legato | 336 | 0 | 141 / 244 | -64 | 39 | 5 | 343 / 518 | +0.4 | -0.7 .. +0.6 | -0.9 .. +0.8 |
| 52 synth-strings-2 | detached | 336 | 0 | 98 / 169 | -41 | 32 | 4 | 211 / 394 | +0.8 | -0.7 .. +0.7 | -0.9 .. +0.9 |
| 53 choir | legato | 208 | 0 | 114 / 148 | -34 | 28 | 7 | 207 / 322 | +1.2 | -1.5 .. +1.5 | -1.5 .. +1.5 |
| 53 choir | detached | 208 | 0 | 48 / 74 | -20 | 9 | 4 | 106 / 150 | +0.6 | -1.8 .. +1.9 | -1.8 .. +1.8 |
| 54 voice-oohs | legato | 208 | 0 | 126 / 181 | -31 | 30 | 10 | 305 / 699 | +1.5 | -2.7 .. +2.5 | -2.9 .. +2.7 |
| 54 voice-oohs | detached | 208 | 0 | 72 / 123 | -26 | 20 | 7 | 160 / 698 | +0.1 | -2.8 .. +2.9 | -3.3 .. +3.0 |
| 55 synth-voice | legato | 195 | 0 | 86 / 174 | -26 | 18 | 1 | 116 / 252 | -0.4 | -1.5 .. +1.7 | -1.6 .. +1.9 |
| 55 synth-voice | detached | 195 | 0 | 47 / 64 | -15 | 11 | 1 | 103 / 127 | +0.1 | -1.4 .. +1.6 | -1.4 .. +1.6 |
| 56 orchestra-hit | legato | 2 | 0 | 84 / 108 | -3 | 2 | 0 | 0 / 0 | -1.6 | +nan .. +nan | +nan .. +nan |
| 56 orchestra-hit | detached | 2 | 0 | 428 / 428 | nan | nan | 0 | nan / nan | -1.1 | +nan .. +nan | +nan .. +nan |
| 57 trumpet | legato | 168 | 0 | 48 / 63 | -12 | 24 | 7 | 108 / 182 | +0.9 | -1.7 .. +1.3 | -1.8 .. +1.3 |
| 57 trumpet | detached | 168 | 0 | 15 / 32 | -10 | 11 | 7 | 71 / 82 | +0.6 | -1.4 .. +1.4 | -1.5 .. +1.4 |
| 58 trombone | legato | 195 | 0 | 60 / 73 | -15 | 21 | 8 | 116 / 160 | +0.3 | -1.6 .. +1.7 | -1.4 .. +1.5 |
| 58 trombone | detached | 195 | 0 | 18 / 39 | -15 | 12 | 7 | 71 / 92 | +0.2 | -1.6 .. +1.4 | -1.6 .. +1.4 |
| 59 tuba | legato | 123 | 0 | 72 / 89 | -16 | 26 | 7 | 139 / 249 | +0.6 | -1.0 .. +1.0 | -1.1 .. +1.0 |
| 59 tuba | detached | 123 | 0 | 6 / 42 | -21 | 13 | 7 | 73 / 222 | +0.3 | -1.0 .. +0.8 | -1.0 .. +1.0 |
| 60 muted-trumpet | legato | 168 | 0 | 44 / 62 | -23 | 20 | 8 | 106 / 126 | +1.5 | -2.0 .. +2.0 | -2.0 .. +2.1 |
| 60 muted-trumpet | detached | 168 | 0 | 11 / 33 | -15 | 15 | 8 | 74 / 89 | +0.9 | -1.8 .. +2.0 | -1.8 .. +2.0 |
| 61 horn | legato | 180 | 1 | 60 / 87 | -31 | 21 | 11 | 120 / 244 | +0.3 | -1.0 .. +1.2 | -0.9 .. +0.8 |
| 61 horn | detached | 180 | 1 | 1 / 9 | -33 | 20 | 9 | 59 / 207 | -0.4 | -0.9 .. +0.9 | -0.9 .. +0.9 |
| 62 brass-section | legato | 126 | 0 | 96 / 206 | -22 | 15 | 6 | 125 / 280 | +1.4 | -3.5 .. +3.5 | -3.5 .. +4.3 |
| 62 brass-section | detached | 126 | 0 | 53 / 91 | -15 | 18 | 3 | 99 / 189 | -0.3 | -2.3 .. +2.0 | -2.2 .. +2.4 |
| 63 synth-brass-1 | legato | 240 | 0 | 64 / 136 | -30 | 29 | 2 | 148 / 241 | -0.5 | -1.0 .. +0.9 | -1.2 .. +1.2 |
| 63 synth-brass-1 | detached | 240 | 0 | 37 / 52 | -15 | 11 | 2 | 99 / 131 | +0.2 | -1.0 .. +1.0 | -1.2 .. +1.3 |
| 64 synth-brass-2 | legato | 240 | 0 | 80 / 140 | -32 | 30 | 0 | 172 / 248 | -0.5 | -0.4 .. +0.4 | -0.3 .. +0.3 |
| 64 synth-brass-2 | detached | 240 | 0 | 46 / 59 | -17 | 14 | 0 | 105 / 141 | +0.2 | -0.3 .. +0.3 | -0.3 .. +0.3 |
| 65 soprano-sax | legato | 188 | 0 | 39 / 55 | -19 | 15 | 7 | 102 / 158 | +1.8 | -1.8 .. +1.8 | -1.8 .. +1.8 |
| 65 soprano-sax | detached | 188 | 0 | 25 / 35 | -8 | 11 | 5 | 0 / 39 | +0.8 | -1.7 .. +1.6 | -1.9 .. +1.6 |
| 66 alto-sax | legato | 188 | 0 | 42 / 58 | -22 | 18 | 4 | 104 / 279 | +1.7 | -1.5 .. +1.6 | -1.5 .. +1.3 |
| 66 alto-sax | detached | 188 | 0 | 30 / 41 | -7 | 17 | 4 | 0 / 103 | +0.9 | -1.6 .. +1.6 | -1.7 .. +1.6 |
| 67 tenor-sax | legato | 160 | 0 | 41 / 57 | -18 | 14 | 2 | 101 / 137 | +1.3 | -1.2 .. +1.3 | -1.2 .. +1.2 |
| 67 tenor-sax | detached | 160 | 0 | 32 / 53 | -12 | 12 | 2 | 59 / 137 | +0.7 | -1.8 .. +1.6 | -1.8 .. +1.6 |
| 68 baritone-sax | legato | 108 | 0 | 48 / 61 | -42 | 13 | 4 | 107 / 204 | +1.9 | -1.4 .. +1.3 | -1.3 .. +1.4 |
| 68 baritone-sax | detached | 108 | 0 | 40 / 51 | -16 | 12 | 3 | 46 / 149 | +0.9 | -1.4 .. +1.4 | -1.5 .. +1.6 |
| 69 oboe | legato | 145 | 0 | 43 / 60 | -16 | 19 | 2 | 104 / 197 | +0.9 | -1.6 .. +1.6 | -1.6 .. +1.5 |
| 69 oboe | detached | 145 | 0 | 28 / 64 | -9 | 15 | 2 | 0 / 171 | +0.4 | -1.5 .. +1.6 | -1.5 .. +1.4 |
| 70 english-horn | legato | 172 | 0 | 40 / 57 | -19 | 13 | 3 | 103 / 269 | +1.4 | -1.4 .. +1.2 | -1.3 .. +1.3 |
| 70 english-horn | detached | 172 | 0 | 29 / 39 | -12 | 14 | 3 | 0 / 135 | +0.8 | -1.7 .. +1.5 | -1.6 .. +1.5 |
| 71 bassoon | legato | 87 | 0 | 58 / 78 | -30 | 14 | 5 | 110 / 217 | +1.2 | -1.3 .. +1.4 | -1.4 .. +1.6 |
| 71 bassoon | detached | 87 | 0 | 55 / 70 | -10 | 9 | 4 | 0 / 120 | +0.7 | -1.2 .. +1.7 | -1.3 .. +1.5 |
| 72 clarinet | legato | 212 | 0 | 39 / 59 | -10 | 13 | 3 | 99 / 122 | +1.2 | -1.8 .. +1.9 | -1.7 .. +1.7 |
| 72 clarinet | detached | 212 | 0 | 35 / 67 | -7 | 7 | 2 | 0 / 8 | +0.7 | -1.8 .. +1.6 | -1.8 .. +1.7 |
| 73 piccolo | legato | 136 | 0 | 38 / 56 | -7 | 6 | 1 | 99 / 113 | +1.7 | -2.0 .. +1.7 | -2.0 .. +1.7 |
| 73 piccolo | detached | 136 | 0 | 22 / 28 | -3 | 3 | 1 | 0 / 60 | +1.2 | -1.8 .. +1.7 | -1.6 .. +1.6 |
| 74 flute | legato | 252 | 0 | 40 / 63 | -19 | 12 | 2 | 106 / 142 | +1.3 | -1.7 .. +1.6 | -1.6 .. +1.5 |
| 74 flute | detached | 252 | 0 | 25 / 42 | -10 | 8 | 2 | 66 / 100 | +0.5 | -1.3 .. +1.2 | -1.4 .. +1.2 |
| 75 recorder | legato | 252 | 0 | 46 / 60 | -20 | 24 | 6 | 106 / 166 | +1.0 | -1.5 .. +1.5 | -1.4 .. +1.5 |
| 75 recorder | detached | 252 | 0 | 20 / 26 | -11 | 12 | 6 | 0 / 61 | +0.4 | -1.6 .. +1.4 | -1.6 .. +1.6 |
| 76 panflute | legato | 252 | 0 | 33 / 55 | -14 | 15 | 6 | 97 / 111 | +1.2 | -1.9 .. +1.9 | -1.8 .. +1.9 |
| 76 panflute | detached | 252 | 0 | 20 / 29 | -10 | 10 | 6 | 0 / 57 | +0.8 | -1.6 .. +1.5 | -1.7 .. +1.5 |
| 77 bottle | legato | 232 | 0 | 31 / 54 | -21 | 20 | 8 | 102 / 172 | +2.1 | -2.1 .. +1.9 | -2.4 .. +2.2 |
| 77 bottle | detached | 232 | 0 | 22 / 31 | -13 | 14 | 6 | 0 / 80 | +1.0 | -1.8 .. +1.7 | -2.1 .. +2.0 |
| 78 shakuhachi | legato | 208 | 0 | 45 / 87 | -43 | 28 | 16 | 180 / 699 | +1.1 | -1.5 .. +1.9 | -1.5 .. +1.8 |
| 78 shakuhachi | detached | 208 | 0 | 45 / 74 | -27 | 22 | 17 | 78 / 699 | +0.5 | -1.7 .. +1.7 | -1.7 .. +1.7 |
| 79 whistle | legato | 112 | 0 | 42 / 56 | -20 | 21 | 5 | 104 / 186 | +1.8 | -1.7 .. +1.5 | -1.5 .. +1.4 |
| 79 whistle | detached | 112 | 0 | 18 / 32 | -9 | 11 | 6 | 66 / 81 | +0.8 | -1.9 .. +1.8 | -1.7 .. +1.6 |
| 80 ocarina | legato | 116 | 0 | 48 / 64 | -21 | 21 | 7 | 105 / 152 | +1.2 | -1.5 .. +1.6 | -1.7 .. +1.6 |
| 80 ocarina | detached | 116 | 0 | 16 / 20 | -13 | 13 | 6 | 0 / 0 | +0.2 | -1.7 .. +1.9 | -1.7 .. +1.7 |
| 81 lead-square | legato | 264 | 0 | 57 / 129 | -30 | 26 | 1 | 123 / 222 | -0.5 | -0.3 .. +0.3 | -0.2 .. +0.2 |
| 81 lead-square | detached | 264 | 0 | 30 / 45 | -8 | 6 | 1 | 92 / 101 | +0.2 | -0.3 .. +0.3 | -0.3 .. +0.3 |
| 82 lead-saw | legato | 264 | 0 | 68 / 132 | -24 | 20 | 1 | 98 / 219 | -0.6 | -0.2 .. +0.2 | -0.2 .. +0.2 |
| 82 lead-saw | detached | 264 | 0 | 27 / 45 | -5 | 4 | 0 | 89 / 99 | +0.2 | -0.3 .. +0.3 | -0.2 .. +0.2 |
| 83 lead-calliope | legato | 264 | 0 | 81 / 168 | -38 | 37 | 4 | 213 / 348 | -0.6 | -0.3 .. +0.3 | -0.4 .. +0.4 |
| 83 lead-calliope | detached | 264 | 0 | 44 / 59 | -22 | 19 | 4 | 107 / 211 | +0.2 | -0.3 .. +0.3 | -0.4 .. +0.4 |
| 84 lead-chiff | legato | 264 | 0 | 68 / 152 | -38 | 36 | 1 | 201 / 338 | -0.6 | -0.3 .. +0.3 | -0.2 .. +0.2 |
| 84 lead-chiff | detached | 264 | 0 | 35 / 48 | -18 | 14 | 0 | 96 / 166 | +0.2 | -0.3 .. +0.3 | -0.2 .. +0.2 |
| 85 lead-charang | legato | 264 | 0 | 75 / 153 | -36 | 26 | 1 | 162 / 279 | -0.3 | -0.4 .. +0.4 | -0.6 .. +0.5 |
| 85 lead-charang | detached | 264 | 0 | 29 / 45 | -12 | 9 | 1 | 93 / 118 | +0.4 | -0.5 .. +0.5 | -0.6 .. +0.5 |
| 86 voice-lead | legato | 114 | 0 | 68 / 82 | -14 | 48 | 18 | 175 / 472 | -1.1 | -3.0 .. +3.2 | -2.4 .. +1.9 |
| 86 voice-lead | detached | 114 | 0 | 50 / 81 | -15 | 38 | 19 | 176 / 482 | -1.3 | -2.8 .. +2.7 | -2.2 .. +2.0 |
| 87 lead-fifths | legato | 264 | 0 | 85 / 129 | -4 | 5 | 0 | 0 / 101 | -0.6 | -0.3 .. +0.3 | -0.2 .. +0.2 |
| 87 lead-fifths | detached | 264 | 0 | 15 / 38 | -2 | 2 | 0 | 0 / 94 | +0.2 | -0.3 .. +0.3 | -0.2 .. +0.2 |
| 88 lead-bass+lead | legato | 264 | 0 | 67 / 86 | -2 | 2 | 0 | 0 / 100 | -0.7 | -0.6 .. +0.6 | -0.6 .. +0.6 |
| 88 lead-bass+lead | detached | 264 | 0 | 10 / 37 | -0 | 0 | 0 | 0 / 91 | +0.2 | -0.6 .. +0.6 | -0.5 .. +0.6 |
| 90 pad-warm | legato | 264 | 0 | 310 / 493 | -36 | 41 | 9 | 390 / 589 | +0.2 | -1.0 .. +1.1 | -1.7 .. +1.5 |
| 90 pad-warm | detached | 264 | 0 | 219 / 365 | -36 | 37 | 6 | 336 / 481 | +0.3 | -1.2 .. +1.2 | -1.8 .. +1.7 |
| 91 pad-polysynth | legato | 140 | 0 | 118 / 221 | -38 | 33 | 1 | 235 / 352 | +0.9 | -0.3 .. +0.4 | -0.5 .. +0.5 |
| 91 pad-polysynth | detached | 140 | 0 | 45 / 93 | -29 | 20 | 1 | 104 / 221 | +0.5 | -0.5 .. +0.5 | -0.5 .. +0.5 |
| 92 choir-pad | legato | 260 | 0 | 159 / 283 | -41 | 37 | 17 | 509 / 699 | +0.6 | -3.2 .. +2.9 | -3.2 .. +3.7 |
| 92 choir-pad | detached | 260 | 0 | 68 / 189 | -49 | 39 | 14 | 561 / 699 | -0.1 | -3.8 .. +3.2 | -3.2 .. +3.1 |
| 93 pad-bowed | legato | 244 | 0 | 290 / 360 | -36 | 34 | 2 | 361 / 453 | +0.0 | -1.2 .. +0.9 | -0.4 .. +0.7 |
| 93 pad-bowed | detached | 244 | 0 | 183 / 258 | -34 | 32 | 1 | 256 / 341 | -0.4 | -0.7 .. +0.7 | -0.2 .. +0.7 |
| 94 pad-metallic | legato | 151 | 0 | 33 / 411 | -56 | 48 | 34 | 585 / 699 | -0.4 | -1.8 .. +1.8 | -2.5 .. +2.4 |
| 94 pad-metallic | detached | 151 | 0 | 31 / 330 | -52 | 52 | 33 | 627 / 699 | -0.5 | -2.0 .. +1.6 | -2.4 .. +2.2 |
| 95 pad-halo | legato | 223 | 0 | 184 / 486 | -52 | 48 | 18 | 343 / 699 | +1.7 | -1.1 .. +0.9 | -1.4 .. +1.2 |
| 95 pad-halo | detached | 223 | 0 | 113 / 429 | -37 | 38 | 11 | 263 / 658 | +1.1 | -0.9 .. +0.9 | -1.4 .. +1.5 |
| 96 pad-sweep | legato | 264 | 0 | 245 / 372 | -53 | 43 | 9 | 424 / 658 | -0.3 | -1.5 .. +1.5 | -1.5 .. +1.7 |
| 96 pad-sweep | detached | 264 | 0 | 156 / 282 | -51 | 38 | 6 | 329 / 537 | -0.4 | -1.3 .. +1.4 | -1.4 .. +1.6 |
| 97 fx-rain | legato | 264 | 0 | 38 / 187 | -28 | 31 | 4 | 157 / 541 | +0.6 | -2.9 .. +2.5 | -2.7 .. +2.5 |
| 97 fx-rain | detached | 264 | 0 | 34 / 161 | -20 | 30 | 4 | 121 / 507 | +0.5 | -3.0 .. +2.8 | -2.7 .. +2.9 |
| 98 fx-soundtrack | legato | 259 | 0 | 569 / 694 | -306 | 12 | 80 | 154 / 673 | -0.1 | -2.4 .. +2.4 | -1.9 .. +1.8 |
| 98 fx-soundtrack | detached | 259 | 0 | 468 / 614 | -302 | 37 | 17 | 179 / 555 | -2.7 | -2.2 .. +2.5 | -2.2 .. +2.4 |
| 99 fx-crystal | legato | 154 | 0 | 35 / 373 | -50 | 68 | 50 | 636 / 699 | -0.1 | -2.8 .. +2.4 | -1.9 .. +1.9 |
| 99 fx-crystal | detached | 154 | 0 | 36 / 557 | -45 | 40 | 39 | 535 / 699 | +0.1 | -2.2 .. +2.1 | -2.4 .. +2.2 |
| 100 fx-atmosphere | legato | 264 | 0 | 46 / 221 | -30 | 20 | 3 | 102 / 354 | +1.1 | -2.4 .. +2.3 | -2.7 .. +3.2 |
| 100 fx-atmosphere | detached | 264 | 0 | 37 / 110 | -11 | 9 | 2 | 93 / 149 | +0.6 | -2.6 .. +2.4 | -3.0 .. +2.9 |
| 101 fx-brightness | legato | 264 | 0 | 86 / 249 | -25 | 26 | 2 | 108 / 328 | +1.1 | -0.3 .. +0.3 | -0.3 .. +0.3 |
| 101 fx-brightness | detached | 264 | 0 | 40 / 67 | -15 | 14 | 1 | 98 / 189 | +0.5 | -0.2 .. +0.3 | -0.3 .. +0.3 |
| 102 fx-goblins | legato | 264 | 0 | 625 / 732 | -559 | 404 | 492 | 699 / 700 | +0.8 | -1.0 .. +1.0 | -1.8 .. +1.9 |
| 102 fx-goblins | detached | 264 | 2 | 581 / 710 | -502 | 402 | 291 | 606 / 700 | -1.2 | -0.9 .. +1.1 | -3.1 .. +3.3 |
| 103 fx-echoes | legato | 264 | 0 | 62 / 249 | -45 | 33 | 30 | 382 / 699 | +0.8 | -0.4 .. +0.4 | -1.3 .. +1.2 |
| 103 fx-echoes | detached | 264 | 0 | 38 / 97 | -38 | 38 | 20 | 410 / 689 | +0.6 | -0.3 .. +0.3 | -1.4 .. +1.3 |
| 104 fx-sci-fi | legato | 264 | 0 | 108 / 150 | -7 | 5 | 0 | 0 / 97 | +0.1 | -0.2 .. +0.2 | -0.4 .. +0.3 |
| 104 fx-sci-fi | detached | 264 | 0 | 103 / 134 | -4 | 3 | 0 | 0 / 95 | +0.0 | -0.1 .. +0.1 | -0.4 .. +0.3 |
| 105 sitar | legato | 147 | 5 | 20 / 43 | -6 | 10 | 6 | 91 / 662 | -2.1 | -3.1 .. +2.5 | -3.0 .. +3.6 |
| 105 sitar | detached | 147 | 0 | 22 / 43 | -5 | 6 | 4 | 88 / 586 | +0.1 | -3.2 .. +2.6 | -2.2 .. +2.5 |
| 107 shamisen | legato | 14 | 8 | 89 / 204 | -4 | 1035 | 268 | 537 / 699 | -23.3 | +nan .. +nan | +nan .. +nan |
| 107 shamisen | detached | 14 | 0 | 75 / 214 | -3 | 3 | 2 | 0 / 567 | +0.2 | +nan .. +nan | +nan .. +nan |
| 108 koto | legato | 196 | 4 | 31 / 49 | -26 | 18 | 26 | 100 / 699 | -0.5 | -1.9 .. +2.3 | -2.7 .. +2.9 |
| 108 koto | detached | 196 | 0 | 31 / 47 | -18 | 17 | 21 | 97 / 700 | +0.2 | -1.4 .. +0.9 | -2.4 .. +1.7 |
| 109 kalimba | legato | 184 | 0 | 48 / 64 | -30 | 23 | 36 | 698 / 700 | -0.2 | -0.5 .. +0.6 | -0.6 .. +0.8 |
| 109 kalimba | detached | 184 | 0 | 44 / 63 | -29 | 24 | 36 | 698 / 700 | +0.2 | -0.2 .. +0.2 | -0.3 .. +0.3 |
| 110 bagpipe | legato | 37 | 0 | 78 / 276 | -208 | 59 | 159 | 195 / 699 | +0.4 | -2.9 .. +3.5 | -2.8 .. +3.1 |
| 110 bagpipe | detached | 37 | 0 | 69 / 162 | -134 | 140 | 181 | 189 / 699 | +0.3 | -2.5 .. +2.7 | -2.4 .. +2.4 |
| 111 fiddle | legato | 147 | 0 | 62 / 138 | -22 | 20 | 5 | 127 / 249 | +0.7 | -1.2 .. +1.3 | -1.1 .. +1.2 |
| 111 fiddle | detached | 147 | 0 | 33 / 62 | -9 | 18 | 5 | 97 / 143 | +0.1 | -1.3 .. +1.1 | -1.0 .. +1.1 |
| 112 shehnai | legato | 59 | 0 | 40 / 51 | -27 | 15 | 7 | 101 / 477 | +1.9 | -1.8 .. +1.8 | -1.6 .. +1.6 |
| 112 shehnai | detached | 59 | 0 | 34 / 61 | -12 | 9 | 5 | 0 / 91 | +1.0 | -2.2 .. +1.6 | -2.1 .. +1.8 |
| 113 tinkle-bell | legato | 33 | 0 | 35 / 42 | -59 | 59 | 94 | 699 / 700 | +0.6 | -0.1 .. +0.1 | -0.3 .. +0.4 |
| 113 tinkle-bell | detached | 33 | 0 | 35 / 43 | -61 | 47 | 81 | 699 / 699 | +0.6 | -0.2 .. +0.1 | -0.3 .. +0.4 |
| 115 steel-drums | legato | 24 | 0 | 11 / 36 | -14 | 12 | 14 | 89 / 699 | +0.1 | -0.2 .. +0.2 | -0.5 .. +0.3 |
| 115 steel-drums | detached | 24 | 0 | 12 / 37 | -9 | 11 | 13 | 85 / 639 | +0.1 | -0.2 .. +0.3 | -0.3 .. +0.4 |
| 117 taiko | legato | 118 | 0 | 28 / 43 | -12 | 17 | 19 | 92 / 699 | +0.2 | -0.2 .. +0.2 | -0.2 .. +0.2 |
| 117 taiko | detached | 118 | 0 | 28 / 42 | -12 | 17 | 18 | 92 / 699 | +0.1 | -0.1 .. +0.2 | -0.1 .. +0.2 |
| 118 melodic-tom | legato | 51 | 0 | 17 / 31 | -13 | 11 | 18 | 83 / 699 | +0.1 | -0.3 .. +0.3 | -0.4 .. +0.4 |
| 118 melodic-tom | detached | 51 | 0 | 17 / 31 | -12 | 10 | 20 | 83 / 699 | +0.1 | -0.2 .. +0.3 | -0.4 .. +0.5 |
| 119 synth-drum | legato | 264 | 0 | 36 / 46 | -2 | 4 | 0 | 88 / 97 | -1.0 | -0.2 .. +0.3 | -0.2 .. +0.2 |
| 119 synth-drum | detached | 264 | 0 | 35 / 45 | -3 | 3 | 0 | 88 / 97 | +0.2 | -0.3 .. +0.3 | -0.3 .. +0.3 |
| 120 reverse-cymbal | legato | 2 | 0 | 32 / 41 | -33 | 52 | 5 | 600 / 679 | +0.9 | +nan .. +nan | +nan .. +nan |
| 120 reverse-cymbal | detached | 2 | 0 | 34 / 60 | -11 | 56 | 4 | 572 / 674 | +2.1 | +nan .. +nan | +nan .. +nan |

## What every round heard

Per sustained program, the intervals whose effect every round (in its own order of the cells) heard: the level
(dB, (50-450 + 450-750) / 2 against the mean of every interval into the same key, from 0.6 dB) and the mean pitch
of the arrival (c, against the note alone, from 5 c), each with its rounds' medians.

- 17 drawbar-organ (2 rounds): nothing
- 18 percussive-organ (2 rounds): nothing
- 19 rock-organ (2 rounds): nothing
- 20 organ-plan (2 rounds): nothing
- 21 reed-organ (2 rounds): nothing
- 22 accordion (2 rounds): nothing
- 23 harmonica (2 rounds): nothing
- 24 bandoneon (2 rounds): nothing
- 41 violin (2 rounds): nothing
- 42 viola (2 rounds): nothing
- 43 cello (2 rounds): leg -12 -0.7/-1.1 dB; leg -11 -1.2/-0.7 dB; det +12 -1.1/-0.8 dB
- 44 contrabass (2 rounds): nothing
- 45 tremolo-strings (2 rounds): nothing
- 49 strings (2 rounds): det +8 +0.9/+1.2 dB
- 50 slow-strings (2 rounds): leg +11 +0.7/+0.6 dB
- 51 synth-strings-1 (2 rounds): leg -11 -37/-27 c; leg -10 -26/-49 c; leg -8 +24/+30 c; leg -6 -31/-34 c; leg -5 +16/+27 c; leg -4 +27/+23 c; leg -3 +25/+24 c; leg -2 +28/+30 c; leg -1 +16/+23 c; leg +1 -21/-18 c; leg +2 -26/-13 c; leg +3 -22/-22 c; leg +4 -25/-22 c; leg +9 +8/+15 c; leg +10 +15/+19 c; leg +11 +14/+13 c; det -11 -28/-22 c; det -10 -26/-27 c; det -9 -21/-21 c; det -6 -17/-12 c; det -4 +19/+20 c; det -3 +22/+16 c; det -2 +23/+17 c; det -1 +16/+14 c; det +1 -15/-13 c; det +2 -16/-15 c; det +3 -24/-15 c; det +7 -10/-8 c; det +9 +6/+9 c; det +10 +12/+11 c; det +11 +9/+11 c
- 52 synth-strings-2 (2 rounds): leg -11 -19/-20 c; leg -10 -20/-14 c; leg -6 -16/-56 c; leg -3 +15/+16 c; leg -2 +18/+20 c; leg -1 +14/+15 c; leg +1 -13/-15 c; leg +2 -16/-12 c; leg +3 -12/-16 c; leg +4 -9/-7 c; leg +11 +9/+10 c; det -11 -11/-12 c; det -10 -7/-10 c; det -4 +7/+5 c; det -3 +10/+8 c; det -2 +11/+13 c; det -1 +9/+10 c; det +1 -8/-9 c; det +2 -10/-8 c; det +3 -7/-6 c
- 53 choir (2 rounds): leg -11 -0.9/-0.8 dB; leg +12 -1.1/-1.0 dB; det -10 -1.1/-1.0 dB; det +2 +0.7/+0.8 dB; det +12 -0.9/-1.1 dB
- 54 voice-oohs (2 rounds): leg -5 +6/+6 c; leg -3 +1.1/+0.9 dB
- 55 synth-voice (2 rounds): leg -2 +5/+8 c; leg -1 +8/+7 c; leg +1 -8/-8 c; leg +2 -7/-6 c
- 57 trumpet (2 rounds): leg -6 -1.4/-2.1 dB
- 58 trombone (2 rounds): leg -3 -0.7/-1.1 dB
- 59 tuba (2 rounds): nothing
- 60 muted-trumpet (2 rounds): leg -10 +1.1/+0.9 dB
- 61 horn (2 rounds): nothing
- 62 brass-section (2 rounds): leg -11 +2.7/+2.4 dB; leg -10 +3.2/+3.1 dB; leg -9 +4.3/+4.1 dB; leg -7 +3.7/+2.7 dB; leg -6 +2.9/+2.8 dB; leg -5 -1.6/-1.6 dB; leg -3 -1.9/-2.1 dB; leg -2 -2.2/-1.7 dB; leg +1 -1.7/-1.4 dB; leg +6 -1.8/-2.1 dB; leg +10 -1.7/-1.6 dB; det -4 +0.8/+0.8 dB
- 63 synth-brass-1 (2 rounds): leg -11 -7/-7 c; leg -10 -7/-7 c; leg -3 +5/+5 c; leg -2 +7/+6 c
- 64 synth-brass-2 (2 rounds): leg -11 -7/-7 c; leg -10 -7/-7 c; leg -9 -7/-6 c; leg -8 +6/+5 c; leg -5 +6/+6 c; leg -4 +6/+6 c; leg -3 +5/+6 c; leg +5 -6/-6 c
- 65 soprano-sax (2 rounds): leg -12 +2.0/+1.3 dB; leg -3 -1.0/-1.2 dB; det -5 -0.8/-1.1 dB; det -4 -0.8/-1.1 dB; det +8 +0.8/+0.9 dB
- 66 alto-sax (2 rounds): leg +2 -0.7/-0.7 dB
- 67 tenor-sax (2 rounds): leg -5 -0.8/-1.8 dB; leg -1 -0.9/-1.7 dB
- 68 baritone-sax (2 rounds): leg +5 +1.0/+1.1 dB; leg +9 +1.3/+1.2 dB; det -7 -1.2/-1.5 dB
- 69 oboe (2 rounds): leg -12 +0.8/+1.1 dB; leg -11 +1.7/+2.2 dB; leg +8 -1.4/-0.8 dB; leg +9 +1.5/+0.6 dB; det -12 +1.0/+1.5 dB
- 70 english-horn (2 rounds): leg -8 -1.1/-1.3 dB
- 71 bassoon (2 rounds): nothing
- 72 clarinet (2 rounds): leg -12 +1.8/+1.2 dB; leg -3 -1.1/-0.9 dB; det -9 -1.0/-1.2 dB; det -6 -1.0/-1.1 dB; det -4 -0.8/-1.0 dB; det +5 +1.5/+1.4 dB; det +12 +0.8/+1.1 dB
- 73 piccolo (2 rounds): det -12 +1.6/+1.3 dB
- 74 flute (2 rounds): leg +2 +0.7/+1.1 dB
- 75 recorder (2 rounds): leg +2 +0.8/+1.1 dB; leg +5 +0.9/+0.8 dB; det -6 -1.2/-1.0 dB; det -5 -1.0/-0.8 dB; det -4 -0.7/-0.8 dB; det +5 +1.0/+0.8 dB; det +9 +1.1/+0.7 dB
- 76 panflute (2 rounds): leg -1 -3.0/-1.9 dB; leg +2 +1.4/+0.6 dB
- 77 bottle (2 rounds): leg -11 +1.4/+1.4 dB; leg -1 -2.6/-3.0 dB; leg +11 +1.1/+1.4 dB; leg +12 +0.9/+1.1 dB; det -9 -0.7/-1.2 dB
- 78 shakuhachi (2 rounds): leg +2 +0.7/+1.1 dB; leg +4 +1.2/+1.3 dB; det +2 +1.2/+1.0 dB
- 79 whistle (2 rounds): leg -10 -6/-6 c; leg -8 -6/-6 c; leg -7 -5/-5 c; det +8 -1.2/-0.7 dB
- 80 ocarina (2 rounds): det +2 +1.7/+1.2 dB; det +9 -0.9/-0.9 dB
- 81 lead-square (2 rounds): leg -11 -10/-11 c; leg -10 -7/-6 c; leg -9 -6/-5 c; leg -3 +7/+6 c; leg -2 +6/+7 c; leg -1 +6/+7 c; leg +1 -6/-6 c; leg +2 -6/-6 c
- 82 lead-saw (2 rounds): leg -11 -11/-11 c; leg -2 +7/+8 c; leg -1 +6/+6 c; leg +1 -7/-6 c; leg +2 -7/-7 c
- 83 lead-calliope (2 rounds): leg -11 -16/-17 c; leg -10 -16/-14 c; leg -9 -12/-11 c; leg -8 +6/+9 c; leg -6 -6/-7 c; leg -5 +16/+15 c; leg -4 +11/+10 c; leg -3 +10/+10 c; leg -2 +9/+10 c; leg +3 -8/-5 c; leg +4 -6/-8 c; leg +5 -9/-8 c; leg +6 -9/-8 c; leg +7 -6/-6 c; leg +10 +5/+7 c; det -11 -6/-6 c; det -10 -6/-7 c; det -9 -6/-9 c; det -5 +7/+7 c
- 84 lead-chiff (2 rounds): leg -11 -17/-17 c; leg -10 -15/-14 c; leg -9 -14/-16 c; leg -5 +9/+9 c; leg -4 +13/+10 c; leg -3 +12/+13 c; leg -2 +8/+8 c; leg +2 -6/-7 c; leg +3 -7/-8 c; leg +4 -8/-10 c; leg +5 -9/-10 c; leg +6 -8/-7 c; det -10 -6/-6 c; det -9 -6/-6 c
- 85 lead-charang (2 rounds): leg -11 -12/-13 c; leg -10 -5/-5 c; leg -2 +9/+8 c; leg -1 +10/+7 c; leg +1 -7/-8 c; leg +2 -7/-8 c; leg +3 -7/-5 c
- 86 voice-lead (2 rounds): leg -9 +1.3/+1.5 dB; leg +9 -2.2/-1.5 dB; det -10 +1.0/+1.4 dB; det +7 -1.6/-1.4 dB; det +8 -1.4/-1.5 dB
- 87 lead-fifths (2 rounds): nothing
- 88 lead-bass+lead (2 rounds): nothing
- 89 pad-new-age (2 rounds): nothing
- 90 pad-warm (2 rounds): leg -8 +35/+35 c; leg -6 -25/-23 c; leg -1 +18/+19 c; leg +1 -20/-23 c; leg +9 +12/+6 c; leg +10 +12/+21 c; leg +11 +15/+12 c; det -11 -19/-14 c; det -8 +20/+12 c; det -6 -15/-10 c; det -3 +16/+7 c; det -2 +15/+14 c; det -1 +19/+15 c; det +1 -13/-14 c; det +2 -12/-14 c; det +9 +9/+6 c; det +10 +14/+10 c; det +11 +9/+8 c
- 91 pad-polysynth (2 rounds): leg -11 -22/-22 c; leg -10 -23/-22 c; leg -8 +20/+14 c; leg -6 -12/-16 c; leg -4 +7/+10 c; leg -3 +12/+13 c; leg -2 +11/+12 c; leg -1 +10/+9 c; leg +1 -8/-8 c; leg +2 -10/-10 c; leg +3 -11/-12 c; leg +4 -9/-10 c; leg +5 -5/-7 c; leg +9 +7/+6 c; leg +10 +6/+5 c; det -11 -14/-11 c; det -10 -14/-11 c; det -6 -7/-6 c; det -3 +7/+9 c; det -2 +8/+8 c; det +3 -7/-6 c; det +4 -5/-7 c
- 92 choir-pad (2 rounds): det +9 -1.4/-1.7 dB; det +10 -1.4/-2.0 dB
- 93 pad-bowed (2 rounds): leg -11 -19/-18 c; leg -10 -21/-16 c; leg -9 -16/-15 c; leg -8 +35/+37 c; leg -4 +16/+14 c; leg -3 +17/+17 c; leg -2 +18/+17 c; leg -1 +14/+15 c; leg +1 -13/-15 c; leg +2 -14/-16 c; leg +3 -16/-14 c; leg +4 -17/-14 c; leg +9 +11/+9 c; leg +10 +11/+12 c; leg +11 +13/+12 c; det -11 -12/-12 c; det -10 -10/-10 c; det -9 -7/-7 c; det -8 +17/+16 c; det -6 -14/-13 c; det -4 +12/+11 c; det -3 +10/+10 c; det -1 +9/+10 c; det +1 -8/-9 c; det +2 -9/-9 c; det +3 -10/-11 c; det +4 -9/-9 c; det +5 -7/-8 c; det +10 +6/+7 c; det +11 +7/+7 c
- 94 pad-metallic (2 rounds): leg -6 -24/-22 c; leg +3 -37/-22 c; det -11 -33/-33 c; det -6 -26/-42 c; det -2 +23/+22 c
- 95 pad-halo (2 rounds): leg -11 -21/-25 c; leg -1 +38/+20 c; leg +1 -21/-24 c; det -11 -13/-32 c; det -1 +22/+34 c; det +1 -14/-12 c
- 96 pad-sweep (2 rounds): leg -11 -24/-28 c; leg -10 -22/-20 c; leg -8 +40/+39 c; leg -3 +21/+17 c; leg -1 +15/+17 c; leg +1 -13/-18 c; leg +2 -10/-18 c; leg +4 -18/-9 c; leg +9 +19/+14 c; leg +11 +11/+12 c; det -11 -15/-21 c; det -10 -14/-14 c; det -8 +17/+7 c; det -4 +19/+14 c; det -3 +17/+19 c; det -2 +13/+15 c; det -1 +11/+17 c; det +1 -10/-11 c; det +2 -14/-15 c; det +3 -20/-13 c; det +4 -13/-11 c; det +10 +7/+10 c; det +11 +6/+9 c
- 97 fx-rain (2 rounds): leg -11 -17/-6 c; leg -3 +8/+6 c; leg -2 +6/+8 c; leg +10 +1.2/+1.0 dB
- 98 fx-soundtrack (2 rounds): nothing
- 99 fx-crystal (2 rounds): leg -11 -14/-27 c; leg -10 -47/-58 c; leg -9 -12/-15 c; leg -7 -17/-8 c; det -10 -24/-40 c; det +5 +2.0/+1.2 dB
- 100 fx-atmosphere (2 rounds): leg -11 -10/-10 c; leg -10 -9/-8 c; leg -4 +7/+8 c; leg -3 +10/+10 c; leg -2 +8/+6 c; leg +2 -11/-8 c; leg +3 -9/-7 c; leg +4 -10/-8 c; det +5 -1.5/-1.3 dB
- 101 fx-brightness (2 rounds): leg -11 -23/-26 c; leg -3 +9/+10 c; leg -2 +16/+17 c; leg -1 +17/+18 c; leg +1 -15/-14 c; leg +2 -12/-12 c; leg +3 -9/-7 c; det -11 -12/-15 c; det -10 -5/-6 c; det -3 +6/+7 c; det -2 +8/+7 c; det -1 +8/+7 c; det +1 -6/-6 c; det +2 -5/-5 c
- 102 fx-goblins (2 rounds): leg -11 -97/-106 c; leg -5 +506/+504 c; leg -4 +400/+402 c; leg -3 +303/+298 c; leg -2 +202/+207 c; leg -1 +103/+102 c; leg +1 -97/-99 c; leg +2 -198/-196 c; leg +3 -295/-296 c; leg +5 -497/-504 c; leg +6 -601/-595 c; leg +7 -685/-688 c
- 103 fx-echoes (2 rounds): leg -11 -21/-30 c; leg -5 +12/+18 c; leg -4 +17/+18 c; leg -3 +12/+24 c; leg -2 +10/+10 c; leg +3 -18/-22 c; leg +4 -14/-13 c; leg +9 +8/+8 c; det -11 -23/-24 c; det -10 -32/-32 c; det -9 -31/-38 c; det -5 +32/+23 c; det -4 +33/+22 c; det -3 +24/+13 c; det -2 +8/+12 c; det +3 -14/-15 c; det +4 -18/-8 c; det +5 -21/-23 c; det +6 -17/-13 c; det +7 -11/-16 c
- 104 fx-sci-fi (2 rounds): nothing
- 110 bagpipe (2 rounds): nothing
- 111 fiddle (2 rounds): det -8 +1.2/+0.9 dB; det +12 -1.0/-1.6 dB
- 112 shehnai (2 rounds): nothing

## Keys that arrive out of tune

Per sustained program, the keys a new note arrives at 10 c or more from equal temperament in every round (its
pitch 150-400 ms, the median over every interval into the key), slurred (leg) or detached (det); in brackets the
same key begun alone, arriving (150-400 ms) and settled (450-750 ms). Then the keys out of tune alone: arriving or
settled 10 c or more off in every round.

- 42 viola: det E3 +11/+11 (alone +11 / +9); leg A3 +11/+12 (alone +7 / +2)
- 43 cello: det D2 +11/+11 (alone +10 / +10)
- 45 tremolo-strings: leg D3 -14/-20 (alone -19 / -16); det D3 -13/-11 (alone -19 / -16); det F3 -10/-13 (alone -11 / -11); leg G3 -15/-13 (alone -17 / -13); det G3 -13/-14 (alone -17 / -13); det C4 -12/-11 (alone -16 / -9); leg D4 -13/-13 (alone -11 / -10); det D4 -13/-13 (alone -11 / -10); det D#4 -10/-10 (alone -9 / -7); leg B6 +15/+20 (alone +13 / +10); det B6 +11/+10 (alone +13 / +10). Alone: F2 settled -21/-26; F#2 settled -16/-25; B2 settled -11/-14; D3 arriving -19/-13; F3 settled -11/-11; G3 arriving -17/-16; G3 settled -13/-13; C4 arriving -16/-11; D4 arriving -11/-16; D4 settled -10/-11; B6 arriving +13/+12
- 49 strings: leg B6 +13/+16 (alone +8 / +8). Alone: E3 settled +11/+10
- 50 slow-strings: det F2 -21/-11 (alone -8 / -2); leg B6 +13/+18 (alone +8 / +12); det B6 +18/+14 (alone +8 / +12). Alone: C2 arriving -22/-10; B6 settled +12/+12
- 51 synth-strings-1: det D#2 -19/-11 (alone -6 / -5); leg A#2 -11/-10 (alone -1 / -2); leg F3 -11/-27 (alone -7 / -3); det F3 -11/-12 (alone -7 / -3); leg F#3 -26/-29 (alone -1 / -3); det A#3 -13/-11 (alone -2 / -4); leg D4 -17/-29 (alone -6 / -1); leg F#4 -26/-27 (alone -1 / -3); det F#4 -12/-15 (alone -1 / -3); leg A4 -11/-27 (alone -6 / -4); leg A#4 -16/-25 (alone -5 / -3); det A#4 -15/-23 (alone -5 / -3); leg B4 +12/+12 (alone -3 / -4); leg D5 -22/-37 (alone -1 / -4); leg F5 -15/-11 (alone -8 / -4); leg F#5 -16/-30 (alone -7 / -7); det F#5 -11/-13 (alone -7 / -7); leg A5 -19/-11 (alone -6 / -5); leg A#5 -40/-22 (alone -6 / -6); det A#5 -14/-25 (alone -6 / -6); leg C#6 -13/-19 (alone -5 / -4); leg D6 -35/-35 (alone -3 / -5); det D6 -19/-24 (alone -3 / -5); det F#6 -14/-20 (alone -5 / -5); leg G6 +10/+43 (alone -3 / -5)
- 52 synth-strings-2: leg A#5 -13/-11 (alone -2 / +1)
- 59 tuba: leg E3 -13/-13 (alone -4 / +4); det E3 -11/-11 (alone -4 / +4); leg G3 -12/-12 (alone -16 / -11); det G3 -11/-13 (alone -16 / -11); leg C4 -12/-12 (alone -12 / -9); det C4 -12/-12 (alone -12 / -9); det D4 -12/-11 (alone -9 / -8). Alone: F#2 arriving -12/-12; G3 arriving -16/-16; G3 settled -11/-11; B3 arriving -12/-13; C4 arriving -12/-12
- 61 horn: det D5 -25/-14 (alone -11 / -10); leg E5 -62/-85 (alone -4 / -4). Alone: D5 arriving -11/-10
- 62 brass-section: leg C#4 -13/-12 (alone -2 / -1). Alone: F2 arriving +13/+12
- 65 soprano-sax: leg B5 -14/-13 (alone -3 / -4)
- 66 alto-sax: leg C#3 +15/+14 (alone +8 / +14); leg E5 +21/+21 (alone +34 / +20); det E5 +34/+36 (alone +34 / +20); det F5 +12/+12 (alone +14 / +1); leg F#5 -66/-64 (alone -4 / -1). Alone: E5 arriving +34/+36; E5 settled +20/+19; F5 arriving +14/+12
- 68 baritone-sax: leg C3 +13/+12 (alone +17 / +9); det C3 +15/+15 (alone +17 / +9); det E4 +17/+17 (alone +12 / +12). Alone: C3 arriving +17/+12; E4 arriving +12/+17; E4 settled +12/+12
- 69 oboe: leg A#3 +12/+11 (alone +11 / +8); det A#3 +12/+12 (alone +11 / +8); leg A#5 +10/+16 (alone +10 / +6). Alone: A#3 arriving +11/+11
- 70 english-horn: arrivals in tune. Alone: F#5 arriving +130/+140
- 71 bassoon: det A3 -12/-13 (alone -12 / -0). Alone: A3 arriving -12/-13
- 72 clarinet: leg G#4 -20/-19 (alone -14 / -13); det G#4 -21/-18 (alone -14 / -13); det A#5 +15/+15 (alone +13 / +6). Alone: G#4 arriving -14/-11; G#4 settled -13/-11; A#5 arriving +13/+14
- 77 bottle: arrivals in tune. Alone: A#4 settled +13/+10; D5 settled -10/-13
- 78 shakuhachi: leg F4 -23/-16 (alone -11 / -15); det F4 -12/-13 (alone -11 / -15); leg C5 -15/-11 (alone -8 / -17); det C5 -10/-12 (alone -8 / -17); det D5 +11/+11 (alone +12 / +12); leg D6 +28/+27 (alone +26 / +29); det D6 +27/+28 (alone +26 / +29). Alone: F4 arriving -11/-17; F4 settled -15/-17; C5 settled -17/-12; D5 arriving +12/+11; D5 settled +12/+12; D6 arriving +26/+28; D6 settled +29/+25
- 86 voice-lead: arrivals in tune. Alone: C3 settled -12/-11
- 90 pad-warm: leg F2 -29/-20 (alone +1 / +1); leg C#3 -13/-29 (alone +2 / -1); leg A3 -19/-51 (alone +2 / -1); leg C#4 -35/-50 (alone -3 / -1); det C#4 -14/-25 (alone -3 / -1); leg D#4 +18/+15 (alone -2 / +0); det F#4 -13/-11 (alone -2 / -1); leg A4 -48/-20 (alone +0 / -1); leg A#4 -14/-30 (alone -1 / -0); leg C#5 -30/-36 (alone -1 / -1); det D5 -11/-13 (alone -2 / -1); det F5 +14/+12 (alone +0 / -1); leg F#5 +40/+14 (alone -2 / -1); det A5 +18/+19 (alone -1 / -2)
- 92 choir-pad: leg A#3 -22/-22 (alone -8 / -12); leg F5 -14/-10 (alone +7 / -1)
- 93 pad-bowed: leg F#3 -16/-20 (alone +1 / +1); leg A#3 -21/-24 (alone +1 / +1); leg D4 -32/-40 (alone +2 / +2); leg F4 -16/-12 (alone +2 / +1); leg F#4 -28/-34 (alone +2 / +1); leg G4 +17/+20 (alone +2 / +1); leg A#4 -41/-41 (alone +2 / +2); leg D5 -20/-18 (alone +2 / +2); leg E5 +14/+11 (alone +2 / +2); leg G5 +19/+26 (alone +2 / +2); leg A#5 +56/+59 (alone +2 / +2); leg B5 +31/+33 (alone +2 / +1)
- 94 pad-metallic: det A#2 -19/-39 (alone -23 / -8). Alone: D#2 arriving +19/+22; D#2 settled +11/+13; G#2 arriving +24/+21; G#2 settled +14/+14; A3 arriving +12/+15; C4 arriving +12/+22; C4 settled +14/+14; G#4 arriving -48/-56; G#4 settled -34/-33; A#4 arriving +23/+28; A#4 settled +13/+16; C#5 arriving +23/+17; C#5 settled +11/+17; D5 arriving +14/+79; D5 settled +14/+62; G5 arriving -12/-17; A#5 arriving +67/+31; A#5 settled +36/+38
- 95 pad-halo: leg C#3 -14/-104 (alone +1 / +1); leg C#4 -31/-32 (alone -0 / -0); det F4 -26/-19 (alone -0 / +1); det F#4 +22/+29 (alone +1 / -0); leg D5 -18/-11 (alone +2 / +0); det A#5 +23/+10 (alone +0 / +1)
- 96 pad-sweep: leg C#2 -33/-25 (alone +2 / +0); leg D2 -34/-31 (alone +5 / +1); leg D#2 -31/-35 (alone +2 / +3); leg F2 -22/-13 (alone +1 / +1); det A#2 -26/-13 (alone +4 / +2); leg D3 -15/-41 (alone +1 / +3); leg F#3 -28/-45 (alone +0 / +1); det F#3 -13/-11 (alone +0 / +1); leg A#3 -51/-47 (alone -2 / -0); leg B3 +14/+23 (alone +1 / -1); det D4 -20/-16 (alone +0 / +1); leg D#4 +15/+16 (alone +1 / +1); leg F#4 -21/-36 (alone -2 / +0); leg A#4 -28/-31 (alone -1 / -0); leg D5 -44/-26 (alone +1 / +0); leg G5 +17/+19 (alone +1 / +1); det G5 +12/+11 (alone +1 / +1); leg A#5 +39/+51 (alone +3 / +0); leg B5 +31/+28 (alone +1 / -0)
- 98 fx-soundtrack: leg F2 -100/-101 (alone +2 / +2); det F2 -100/-100 (alone +2 / +2); det A2 -100/-500 (alone +1 / +1); leg C#3 -101/-99 (alone +1 / +0); det C#3 -294/-100 (alone +1 / +0); leg F3 -101/-100 (alone -1 / -1); det F3 -100/-97 (alone -1 / -1); det F#3 -200/-594 (alone -0 / -1); leg A3 -100/-300 (alone -0 / -1); det A3 -100/-100 (alone -0 / -1); det B3 -299/-299 (alone -1 / -1); leg C#4 -100/-299 (alone +0 / +0); det C#4 -102/-100 (alone +0 / +0); leg F4 -100/-101 (alone +0 / +1); det F4 -100/-101 (alone +0 / +1); leg A4 -100/-300 (alone -1 / -0); leg C#5 -100/-101 (alone -0 / -1); det C#5 -96/-290 (alone -0 / -1)
- 99 fx-crystal: leg F3 -15/-16 (alone +2 / +2); leg C#4 -25/-10 (alone +0 / +2). Alone: B4 settled +11/+26
- 102 fx-goblins: leg C#2 +100/+99 (alone +2 / +1); leg D2 +199/+202 (alone -9 / -4); det D2 +198/+199 (alone -9 / -4); leg D#2 +96/+96 (alone -7 / -2); det D#2 +99/+103 (alone -7 / -2); leg F2 -99/-98 (alone -7 / -3); det F2 -100/-100 (alone -7 / -3); leg G2 -99/-99 (alone -10 / -3); det G2 +99/+97 (alone -10 / -3); leg A2 -99/-100 (alone -5 / -1); det A2 -98/-99 (alone -5 / -1); leg B2 +98/+100 (alone -6 / -2); det B2 +99/+97 (alone -6 / -2); leg C#3 -97/-100 (alone -5 / -1); det C#3 -100/-102 (alone -5 / -1); leg D#3 +99/+98 (alone -2 / -1); det D#3 +99/+94 (alone -2 / -1); leg F3 -100/-101 (alone -1 / -1); det F3 -97/-101 (alone -1 / -1); leg G3 +100/+99 (alone -3 / -1); det G3 +99/+97 (alone -3 / -1); leg A3 -99/-100 (alone -2 / -1); det A3 -100/-99 (alone -2 / -1); leg B3 +99/+97 (alone -4 / -1); det B3 +98/+98 (alone -4 / -1); leg C#4 -101/-99 (alone -5 / -2); det C#4 -99/-101 (alone -5 / -2); leg D#4 +97/+100 (alone -2 / -1); det D#4 +99/+98 (alone -2 / -1); leg F4 -100/-100 (alone -3 / -1); det F4 -100/-100 (alone -3 / -1); leg G4 +100/+99 (alone -1 / -1); det G4 +98/+98 (alone -1 / -1); leg A4 -101/-100 (alone -2 / -1); det A4 -100/-99 (alone -2 / -1); leg B4 +99/+100 (alone -2 / -1); det B4 +95/+99 (alone -2 / -1); leg C#5 -100/-100 (alone -1 / -1); det C#5 -100/-100 (alone -1 / -1); leg D#5 +100/+100 (alone -1 / -1); det D#5 +98/+98 (alone -1 / -1); leg F5 +100/+99 (alone -1 / -1); det F5 +99/+99 (alone -1 / -1); leg G5 +99/+99 (alone -0 / -1); det G5 +96/+98 (alone -0 / -1); leg A5 -101/-100 (alone -2 / -1); det A5 -100/-100 (alone -2 / -1); leg A#5 -201/-200 (alone -1 / -1); det A#5 -201/-199 (alone -1 / -1); leg B5 +99/+99 (alone -2 / -2). Alone: C2 arriving -12/-18
- 103 fx-echoes: leg C2 +30/+38 (alone -24 / -11); det C2 +20/+28 (alone -24 / -11); leg D2 -35/-36 (alone +0 / -0); det D2 -27/-21 (alone +0 / -0); leg D#2 -68/-73 (alone +9 / +4); leg E2 +20/+16 (alone +35 / +26); det E2 +18/+16 (alone +35 / +26); det F#2 -28/-31 (alone +6 / +1); leg G#2 +26/+27 (alone +6 / +1); leg D3 -19/-17 (alone -6 / -1); leg F#3 -17/-28 (alone -3 / -0). Alone: E2 arriving +35/+29; E2 settled +26/+20
- 104 fx-sci-fi: leg C2 +55/+53 (alone +54 / +1); det C2 +53/+55 (alone +54 / +1); leg C#2 +49/+48 (alone +54 / -1); det C#2 +54/+54 (alone +54 / -1); leg D2 +49/+52 (alone +46 / -1); det D2 +48/+47 (alone +46 / -1); leg D#2 +48/+46 (alone +52 / -0); det D#2 +48/+47 (alone +52 / -0); leg E2 +38/+40 (alone +38 / -2); det E2 +39/+38 (alone +38 / -2); leg F2 +25/+24 (alone +27 / +0); det F2 +26/+26 (alone +27 / +0); leg F#2 +25/+25 (alone +30 / -2); det F#2 +27/+28 (alone +30 / -2); leg G2 +22/+22 (alone +23 / -0); det G2 +23/+22 (alone +23 / -0); leg G#2 +20/+19 (alone +20 / -0); det G#2 +20/+20 (alone +20 / -0); leg A2 +24/+24 (alone +25 / -2); det A2 +26/+26 (alone +25 / -2); leg A#2 +15/+15 (alone +16 / -1); det A#2 +16/+16 (alone +16 / -1); leg B2 +18/+18 (alone +16 / -0); det B2 +16/+17 (alone +16 / -0); leg C3 +17/+16 (alone +15 / -1); det C3 +16/+16 (alone +15 / -1); leg C#3 +14/+14 (alone +15 / -1); det C#3 +15/+14 (alone +15 / -1); leg D3 +16/+17 (alone +19 / -1); det D3 +19/+19 (alone +19 / -1); leg D#3 +10/+10 (alone +12 / -0); det D#3 +12/+12 (alone +12 / -0); leg G#3 +12/+11 (alone +11 / -0); det G#3 +11/+11 (alone +11 / -0). Alone: C2 arriving +54/+56; C#2 arriving +54/+54; D2 arriving +46/+48; D#2 arriving +52/+51; E2 arriving +38/+40; F2 arriving +27/+28; F#2 arriving +30/+29; G2 arriving +23/+23; G#2 arriving +20/+20; A2 arriving +25/+23; A#2 arriving +16/+17; B2 arriving +16/+16; C3 arriving +15/+16; C#3 arriving +15/+14; D3 arriving +19/+18; D#3 arriving +12/+12; G#3 arriving +11/+11
- 110 bagpipe: arrivals in tune. Alone: C3 settled -35/-24
- 112 shehnai: arrivals in tune. Alone: C4 arriving +41/+41; C4 settled +42/+41

## With the trims

Rounds played with src/intervaltrim_data.h on (trimmed1001, trimmed999), against the rounds without: per trimmed program the
interval, its level against the mean of every interval into the same key, without (mean of the rounds) ->
with; and the spread over the intervals (mean |level|) without -> with.

- 43 cello: leg -12 -0.9 -> -0.0; leg -11 -0.9 -> -0.2; det +12 -0.9 -> -0.1. Spread leg 0.39 -> 0.27 dB, det 0.27 -> 0.22 dB
- 49 strings: det +8 +1.0 -> -0.3. Spread leg 0.28 -> 0.24 dB, det 0.35 -> 0.30 dB
- 50 slow-strings: leg +11 +0.7 -> +0.0. Spread leg 0.30 -> 0.29 dB, det 0.25 -> 0.32 dB
- 53 choir: leg -11 -0.8 -> -0.0; leg +12 -1.0 -> +0.4; det -10 -1.0 -> +0.8; det +2 +0.7 -> -0.3; det +12 -1.0 -> +1.7. Spread leg 0.45 -> 0.41 dB, det 0.52 -> 0.53 dB
- 54 voice-oohs: leg -3 +1.0 -> -0.7. Spread leg 0.38 -> 0.47 dB, det 0.50 -> 0.74 dB
- 57 trumpet: leg -6 -1.8 -> +0.8. Spread leg 0.42 -> 0.51 dB, det 0.32 -> 0.31 dB
- 58 trombone: leg -3 -0.9 -> +0.8. Spread leg 0.34 -> 0.36 dB, det 0.32 -> 0.31 dB
- 60 muted-trumpet: leg -10 +1.0 -> -0.1. Spread leg 0.49 -> 0.55 dB, det 0.36 -> 0.56 dB
- 62 brass-section: leg -11 +2.6 -> +1.0; leg -10 +3.2 -> +1.2; leg -9 +4.2 -> +1.9; leg -7 +3.2 -> +3.1; leg -6 +2.8 -> +1.4; leg -5 -1.6 -> +0.2; leg -3 -2.0 -> -0.6; leg -2 -1.9 -> +0.1; leg +1 -1.6 -> -0.6; leg +6 -2.0 -> -0.9; leg +10 -1.6 -> -0.9; det -4 +0.8 -> -0.9. Spread leg 1.83 -> 1.17 dB, det 0.31 -> 0.53 dB
- 65 soprano-sax: leg -12 +1.6 -> -0.5; leg -3 -1.1 -> +0.1; det -5 -1.0 -> +0.1; det -4 -1.0 -> +0.3; det +8 +0.9 -> +0.1. Spread leg 0.48 -> 0.43 dB, det 0.45 -> 0.49 dB
- 66 alto-sax: leg +2 -0.7 -> +0.4. Spread leg 0.33 -> 0.28 dB, det 0.38 -> 0.44 dB
- 67 tenor-sax: leg -5 -1.3 -> +0.1; leg -1 -1.3 -> +0.7. Spread leg 0.51 -> 0.41 dB, det 0.60 -> 0.54 dB
- 68 baritone-sax: leg +5 +1.1 -> -0.4; leg +9 +1.3 -> +0.6; det -7 -1.4 -> +0.1. Spread leg 0.34 -> 0.30 dB, det 0.36 -> 0.41 dB
- 69 oboe: leg -12 +1.0 -> -0.0; leg -11 +1.9 -> -0.2; leg +8 -1.1 -> +1.4; leg +9 +1.1 -> -0.5; det -12 +1.2 -> -0.9. Spread leg 0.55 -> 0.41 dB, det 0.37 -> 0.53 dB
- 70 english-horn: leg -8 -1.2 -> +0.8. Spread leg 0.38 -> 0.39 dB, det 0.46 -> 0.43 dB
- 72 clarinet: leg -12 +1.5 -> +0.3; leg -3 -1.0 -> +0.5; det -9 -1.1 -> -0.1; det -6 -1.1 -> +0.4; det -4 -0.9 -> -0.3; det +5 +1.5 -> -0.4; det +12 +1.0 -> -0.1. Spread leg 0.42 -> 0.46 dB, det 0.58 -> 0.43 dB
- 73 piccolo: det -12 +1.5 -> +0.1. Spread leg 0.39 -> 0.70 dB, det 0.49 -> 0.46 dB
- 74 flute: leg +2 +0.9 -> +0.1. Spread leg 0.33 -> 0.29 dB, det 0.34 -> 0.34 dB
- 75 recorder: leg +2 +0.9 -> +0.8; leg +5 +0.8 -> +0.3; det -6 -1.1 -> -0.6; det -5 -0.9 -> -0.4; det -4 -0.8 -> -0.4; det +5 +0.9 -> +0.3; det +9 +0.9 -> +0.6. Spread leg 0.41 -> 0.34 dB, det 0.51 -> 0.38 dB
- 76 panflute: leg -1 -2.5 -> -0.9; leg +2 +1.0 -> +0.3. Spread leg 0.56 -> 0.44 dB, det 0.32 -> 0.45 dB
- 77 bottle: leg -11 +1.4 -> -0.1; leg -1 -2.8 -> -0.6; leg +11 +1.2 -> +0.5; leg +12 +1.0 -> +0.2; det -9 -1.0 -> -0.2. Spread leg 0.62 -> 0.35 dB, det 0.44 -> 0.27 dB
- 78 shakuhachi: leg +2 +0.9 -> +0.2; leg +4 +1.3 -> -0.5; det +2 +1.1 -> +0.4. Spread leg 0.51 -> 0.40 dB, det 0.49 -> 0.43 dB
- 79 whistle: det +8 -0.9 -> -0.1. Spread leg 0.28 -> 0.27 dB, det 0.37 -> 0.34 dB
- 80 ocarina: det +2 +1.5 -> +0.2; det +9 -0.9 -> +0.3. Spread leg 0.25 -> 0.35 dB, det 0.48 -> 0.32 dB
- 86 voice-lead: leg -9 +1.4 -> +1.0; leg +9 -1.8 -> -0.3; det -10 +1.2 -> +0.9; det +7 -1.5 -> -0.5; det +8 -1.4 -> -1.0. Spread leg 0.77 -> 0.90 dB, det 0.79 -> 0.51 dB
- 92 choir-pad: det +9 -1.6 -> +0.4; det +10 -1.7 -> -0.0. Spread leg 0.64 -> 0.76 dB, det 0.56 -> 0.62 dB
- 100 fx-atmosphere: det +5 -1.4 -> -0.5. Spread leg 0.37 -> 0.30 dB, det 0.36 -> 0.39 dB
- 111 fiddle: det -8 +1.1 -> -0.5; det +12 -1.3 -> -0.9. Spread leg 0.28 -> 0.31 dB, det 0.30 -> 0.32 dB
