# What the players learned, from what, and how well

| Learned | From | Tested on works kept out |
|---|---|---|
| where a trill, mordent, appoggiatura or slide goes | 787,726 notes in parts that have such signs (BMdataset) | AUC 0.91; 0.106 nats a note against 0.149 by the shares alone; trill 0.93, prall and mordent 0.92, appoggiatura from above 0.90, from below 0.98, slide 0.81 |
| where a slur begins and how long it is | 1,117,719 notes in parts that have slurs | AUC 0.84 against 0.64 by the simplest rule; 60 % cover two notes, 29 % three |
| how loud each note is in its phrase | 59 of Bach's keyboard pieces in 169 performances, 162,536 notes ((n)ASAP) | correlation 0.42; two pianists agree with each other at 0.49 |
| the figures of fast notes | 61,064 figures from 370 works | 156 figures are 85 % of all of them |
| how likely each instrument is | 1,074 scorings | see `../Instruments.md` |

What the scores say: trills like dotted notes (5 times the usual share), long notes before short ones (4.4 times) and a falling step after them. Seven slurs in ten begin by step, and strong beats begin more of them than weak ones.

## What the players do with it (`../players.js`)

    const played = Players.perform(song, { seed: 1 });   // song: as music.js has it, before withContinuo

- **Ornaments**: the network chooses the place and the kind; the cadence has its trill as a duty; the same motif gets the same ornament; two parts never ornament against each other; repeats get more.
- **Divisions** of long steps in slow movements, for at most two soloists.
- **Cadenzas** (`cadenza`: "auto", 1 or 0): before the last close of a slow movement, or a short one on a half close that leads to the next movement. The movement's own motif, learned figures over I, ii and V, a slow way in, a trill.
- **Slurs** and **note levels**.
- `ornaments`, `divisions`, `cadenza`, `slurs`, `weights`: 0 turns each off. The same seed gives the same performance.
- The engine's own ornaments must be off with it: `PJ_ORNAMENTS=0`.
- The native player tunes to 440 unless told: `PJ_PITCH=415`, as the page does.

`node players_test.cjs [-all]` runs all 32 movements: sorted whole ticks, no key struck while it is down, features equal to those the networks were trained on (503,316 of them, within 1.1e-7).

## What did not work, or is not known

- **Tempo**: only 0.20 without the last five quarters, so it is left to the director's final ritardando.
- **Hands apart** (onsets): 0.08. Nothing learned.
- **Note lengths**: 0.36, but from pianos; the engine's own articulation is kept.
- **The levels come from Bach on the modern piano.** Violins and oboes may want something else.
- **Cadenzas are composed by rules** from learned figures. No collection of written-out Baroque cadenzas was found to learn from.
- The signs are those of modern editions, uneven from one editor to the next. How often a player adds one where nothing is written cannot be learned from them: that amount is my guess.
- Slurs are written as overlaps; how many the engine's director keeps has not been counted.
- The LilyPond reader agrees with LilyPond's own MIDI in 2,238 of 2,392 parts (40 works).

## Making it again

    corpus.py BMDATASET corpus.pickle            # 1,808 movements of 373 works
    tables.py scores corpus.pickle scores.npz;  tables.py performances ASAP perf.npz
    fit.py signs | slurs | playing;  figures.py
    wikipedia_scorings.py, instruments.py        # also ../Instruments.md
    pack_models.py                               # ../players_data.js: always the last
    render.cjs PIECE MOVEMENT OUT                # a movement plain and played, as MIDI

Sources: [BMdataset](https://zenodo.org/records/18723290) (CC BY-NC-ND 4.0), [(n)ASAP](https://github.com/CPJKU/asap-dataset) (CC BY-NC-SA 4.0). Only statistics and network weights are kept here, never their scores.
The 800 ideas come from `/home/jyrki/lenses/runs/baroque-2026-12-30/` (`run.py ideas`, `merge`, `check`, then `write.py`).
