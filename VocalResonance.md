# Vocal resonance and spectral equalization

How the singer (src/jazzsinger.cc, src/sing_formant.cc, puhuja's tract) keeps its resonances from making single notes
bloom out of the line, as a trained singer does, and how we measure that. Started 2026-12-13.

## Requirements (the owner's words)

- 2026-12-13: "I feel there are 'uncontrolled' resonances that brighten up some notes far too much, like a beginner
  singer -- these resonances have to be shifted when singing these notes unless it is some kind of choral fff
  situation."
- 2026-12-13 (earlier, Après un rêve's mezzo): "I can hear some relatively low resonance in the voice popping out,
  making some notes louder than other perhaps around A5 (just guessing, didn't check where it is)".
- Within the line, loudness is a continuous line and big dynamic differences are more colour than level (2026-12-13,
  approved: SingerDesign.md "Velocity as a line"). A note's brightness must therefore come from the line, the vowel
  and the dynamic. It must not come from where a partial happens to fall on a resonance.

So:

0. **Every singer:** all nine voices, profondo, bass, baritone, tenor, countertenor, contralto, mezzo, soprano and
   coloratura (the owner, 2026-12-13: "it should include all singers from profundo to coloratura"). Each has its
   own resonance crossings: a profondo's 2 f0 and 3 f0 cross R1 low in the voice, a coloratura's f0 crosses R1 and
   then R2 high up.
1. **Even over the keys:** at one dynamic and vowel, the ring (brightness) and the level of neighbouring keys follow
   a smooth trend. No key blooms over its neighbours.
2. **By the singer's means:** shift the resonance (round or cover the vowel, open the jaw, lower the larynx, narrow the
   epilarynx, rein in the breath) on the notes where a partial meets it. A fixed EQ or a gain correction is not the
   singer's way.
3. **The vowel stays itself:** the shift is as small as does the job (F1 within about 15 %). The word stays
   understandable.
4. **The pitch is held:** a shift must not pull the note off its key.
5. **Fortissimo is the exception:** at a choral fff the bloom is the sound wanted, and the shaping lets go.
6. **Brightness follows intention:** the line's colour (accents, large steps, the level-to-colour shelf) stays as it is.
   Only the accidental bloom goes.

## Background: why notes bloom

The pasted pedagogy notes (2026-12-13) describe a mezzo, roughly A3 to F5. Where a strong harmonic meets a resonance,
an untrained voice surges in loudness, gets rough, or slips register. Two resonances matter:

- **The subglottal (tracheal) resonance** f_sub1, about 550 to 650 Hz, fixed in length. f0 crosses it about C5 to E5,
  and 2 f0 about C4 to E4. Just under the resonance it helps the folds; just over, it fights them, leaving a dip or a
  flip.
- **The first supraglottal resonance** f_R1, 350 to 750 Hz, depending on the vowel. With 2 f0 on R1 (an open /a/ on
  F4: 2 f0 = 698 Hz), the note blooms by 6 to 10 dB over its neighbours, then loses its ring once past.

A trained singer evens this out:

- **Mix early:** cricothyroid from B3 or C4, thinner folds, weaker 2 f0 and 3 f0. Ours is the passaggio mix,
  src/sing_registers.cc.
- **Round early (copertura):** about E4 to G4 on open vowels, R1 is lowered so that 2 f0 glides past it, and B1 is
  wider.
- **Narrow the epilarynx (twang):** a higher supraglottal impedance decouples the folds from the subglottal ripple.
- **Rein in the breath** on the notes where the resonance would add, instead of pushing.

## Per voice (the owner's notes, 2026-12-13)

The voices are ordered from the most critical to compensate (1) to the least (8). Frequencies and borders vary with the
singer's anatomy. Each entry gives the range, the zones where a partial meets a resonance, what an uncompensated voice
does there, and the fix. The fix's tools are named below the list.

1. **Coloratura** (C4 to F6+).
   - Zones: f0 crosses f_sub1 (600 to 650 Hz) at D5 to E5; f0 rises over R1 above E5.
   - Uncompensated: above E5 the fundamental loses R1's gain and the tone thins; fioritura crossing f_sub1 ripples
     in amplitude or flips register.
   - Fix: R1:f0 jaw-drop tracking above D5, strong epilaryngeal buffering at D5 to F#5.
2. **Soprano, lyric and dramatic** (B3 to C6).
   - Zones: 2 f0 crosses f_sub1 at E4 to F4; f0 crosses f_sub1 at D5 to E5; f0 over R1 above F5.
   - Uncompensated: more TA mass than a coloratura, so a level surge at E4 to F4, then thinning above E5.
   - Fix: a gradual TA-to-CT thinning curve, smooth R1:f0 tracking above E5, a singer's formant cluster near 3.0 kHz.
3. **Tenor** (C3 to C5).
   - Zones: 2 f0 meets f_sub1 (520 to 560 Hz) and R1 together at E4 to G4, the zona di passaggio.
   - Uncompensated: F4 to B4 sit just over f_sub1; a harsh, spread yell or a flip into falsetto.
   - Fix: copertura from E4 (R1 a little under 2 f0), R2 near 3 f0, more epilaryngeal narrowing.
4. **Mezzo** (G3 to A5).
   - Zones: 2 f0 on R1 at D4 to F#4; f0 crosses f_sub1 at C5 to E5.
   - Uncompensated: thick chest registration blooms 6 to 10 dB where 2 f0 meets R1 at E4 to F4; a dip or
     instability where f0 crosses f_sub1 at about D5.
   - Fix: TA-to-CT mixing from B3 to C4, a wider B1, mild copertura through the lower passaggio.
5. **Contralto** (E3 to F5).
   - Zones: 2 f0 crosses f_sub1 (530 to 570 Hz) and R1 at C#4 to E4; f0 crosses f_sub1 at B4 to D5.
   - Uncompensated: strong low chest resonance that drops off or cracks if carried up unmixed.
   - Fix: a smooth TA-to-CT blend at C4 to E4, a wider B1 against low-mid boom.
6. **Countertenor** (G3 to E5, up to A5).
   - Zones: f0 crosses f_sub1 at C5 to E5; 2 f0 crosses R1 at E4 to G4.
   - Uncompensated: CT-dominant thin folds, so milder R1 spikes, but pitch and amplitude jitter at D5 to E5.
   - Fix: steady epilaryngeal narrowing (twang), mild R1:f0 tracking above D5.
7. **Baritone** (G2 to G4).
   - Zones: 2 f0 crosses f_sub1 (500 to 540 Hz) and R1 at C4 to E4; 3 f0 and 4 f0 sweep R1 at G2 to D3.
   - Uncompensated: rarely flips; the top fifth (C4 to G4) open, spread, shouty.
   - Fix: copertura from B3 to C4 (R1 a little under 2 f0), a moderately wider B1 in the low octave.
8. **Bass and basso profondo** (C2 or B1 to E4).
   - Zones: 2 f0 crosses f_sub1 (450 to 510 Hz) at A3 to C4; 4 f0 to 8 f0 sweep R1 at C2 to G2.
   - Uncompensated: little breaks; the problems are colour: woofy low-mid bumps, a spread top (B3 to D4).
   - Fix: wider B1 (wall damping), early copertura above A3, a singer's formant cluster at 2.3 to 2.5 kHz.

Voices 1 to 4 fail in function without compensation: the fundamental starves where f0 > R1, the level surges where
2 f0 ≈ R1, the register cracks across f_sub1. Voices 5 to 8 stay playable, and their compensation is evenness of
colour: no low-mid tubbiness, no spread top, the same projection on every vowel.

What each fix is in our model:

- **R1:f0 tracking** (the jaw drop): the plan's rule keeping R1 at or over a woman's pitch (PJ_SINGER_FTUNE_OVER),
  with the open shapes of the table.
- **Copertura:** the table's covered shapes (puhuja's Expr::cover: rounded, larynx lowered). Also the man's passaggio
  rule (passaggioOf: bass A3, baritone B3, tenor D4).
- **Epilaryngeal narrowing:** puhuja's Expr::ring (since 2026-12-12) and the school's twang (singer/deliveries.table).
  Not yet planned by key.
- **TA-to-CT mix:** the passaggio mix, src/sing_registers.cc (pedagogy zones, PJ_REG_*).
- **Wider B1:** puhuja's formant bandwidth scale (bw[3]) and the walls' loss. Not yet used by the singer.
- **Singer's formant cluster:** the classical throat (singer-throat-by-school).
- **f_sub1: missing.** puhuja's trachea (src/puhuja/line.cc) is 12 cm of 2.5 cm² with a matched lung end. It does not
  ring at 450 to 650 Hz as a real trachea does: the bronchial tree reflects, Q about 7 to 10. Every effect the notes
  give to f_sub1 is absent from our voice. A resonant trachea would be a puhuja change (with src/puhuja/CHANGES.md)
  and would need its compensation at once. It should be tried only after the R1 and R2 blooms are even.

The metric checks each voice's blooms against its zones: a row's worst bloom should no longer sit in that voice's
zones above.

## Experience so far

- **Resonance aims** (PJ_SINGER_FTUNE, built 2026-12-08). The practised table, src/singerformant_data.h, gives each
  voice, vowel and key the level, ring, F1, F2 and pitch at twelve mouth shapes, from covered to open. The aims
  placed R1 against the partials and rewarded ring. Heard 2026-12-13 on Après un rêve: without them "B better". Off.
- **Partial resonances 3x and 5x** (PJ_SINGER_PARTIAL_DB): off by ear the same day.
- **What the loud notes were** (2026-12-13, Fauré): "ma-" C5, "ray-", "ra-" and "Dans" sat at hairpin peaks.
  Turning FTUNE, the partials or the drama off moved them by under 1 dB. The bloom is in the voice's own spectrum, not
  in the plan.
- **The singer's hearing** (singer hears / level correction) evens a note's level after the fact. It does not touch the
  ring, so a bloomed note stays too bright even at the right level.
- **Measured 2026-12-13** (`PJ_SINGER_FORMANT_CHECK=1`, mezzo, Latin la le li lo lu, A3 to A5, one breath). The ring
  jumps 10 to 20 dB from key to key, and every vowel's worst bloom is at F5 to A5. That is the owner's "around A5",
  and near where f0 crosses R1 of the open vowels and 2 f0 passes R2.
  - "li": -4 dB at C4, -23 dB at A4, -2.5 dB at F5.
  - "la": -7.6 dB at A5, against -15 and -21 at its neighbours.
  - "lu": -4.8 dB at G#5.
- **The table was stale:** practised 2026-12-08, before the throat, vowel table and onset changes. Its own-shape
  levels were off by 3 to 6 dB, and its ring peaks sat on other keys. Practised again on 2026-12-13 (mezzo, baritone).

## The approach (2026-12-13, PJ_SINGER_EVEN)

The same table, planned for evenness instead of aims (src/sing_formant.cc makePlan, `evenMode`):

1. For each vowel, the trends over the keys of its own shape's ring and level: a running median of 5 keys, then a
   mean of 3.
2. Each key and shape is costed by the vowel kept (F1 from its own: PJ_SINGER_FTUNE_KEEP and _RANGE), plus:
   - the ring over its trend squared, × PJ_SINGER_EVEN_RING 0.06;
   - under the trend, × PJ_SINGER_EVEN_DARK 0.3 of that;
   - the level off its trend squared, × PJ_SINGER_EVEN_LEVEL 0.04;
   - the safety rules kept: R1 not under a woman's pitch, the pitch held, a man's cover in his passaggio, a move's cost.
3. The path through the keys keeps neighbouring levels together and the shape from jumping, as before.
4. While singing, a note takes its key's shape, eased in from the note before (90 ms). From PJ_SINGER_EVEN_FFF, 8 dB
   over the voice's mezzo forte, to 6 dB more, the move lets go: the fff bloom stays.
5. Not yet used: narrowing the epilarynx (puhuja's Expr::ring, now an expression field) and reining in the breath on
   the bloomed key. They come next if the mouth shapes alone cannot meet the metric.
6. The table is practised for all nine voices: mezzo and baritone again on 2026-12-13, then profondo, bass, tenor,
   countertenor, contralto, soprano and coloratura for the first time. That is about 13 held notes for each voice,
   vowel and key, 4 to 5 hours on two cores.

## The metric

`tools/evenness.py CHECK.log` reads the check run, for every voice:

    PJ_SINGER_PRACTICE_VOICE=profondo,bass,baritone,tenor,countertenor,contralto,mezzo,soprano,coloratura PJ_SINGER_FORMANT_LANGS=la PJ_SINGER_FORMANT_CHECK=1 PJ_SINGER_FORMANT_JOBS=2 ./pajupilli -singer-formants 2> CHECK.log

That run holds every key of the voice on each vowel at one breath, as the singer would sing it. For each vowel row
the tool gives:

| measure | what | target |
|---|---|---|
| bloom | the ring's worst rise over its trend (median 5, mean 3), dB | ≤ 3 |
| ringsd | the ring's spread round its trend, dB | ≤ 2 |
| levsd | the level's spread round its trend, dB | ≤ 1.5 |
| step | the level's worst step between neighbouring keys, dB | ≤ 3 |
| pitch | the worst miss, cents | ≤ 10 |

The row's score adds up how far each measure is over its target (the pitch's per 5 c). It is 0 when every target is
met. The voice's score is the mean over its rows, and the singer's score is the mean over the nine voices. Success:
every voice's score at most 0.5, and no row's bloom over 4 dB.

Further checks on the result:

- **The vowel:** F1 is moved by at most 15 % (the plan's log, PJ_SINGER_FTUNE_LOG=1).
- **In a song:** no sung note's ring stands more than 3 dB over its phrase's trend at a dynamic under fff.
- **By ear:** an A/B pair on a song. The owner's ear outranks the numbers.

### Results

| date | build | voice, vowels | rows met | score | worst bloom |
|---|---|---|---|---|---|
| 2026-12-13 | the voice as sung, no evenness | mezzo, la le li lo lu | 0 of 5 | 6.80 | la 8.6 dB at A5 |

Baseline per voice, 2026-12-13, the voice as sung (pj before the evenness, the old table unused), Latin la le li lo lu:

| voice | score | rows met | worst bloom |
|---|---|---|---|
| profondo | 1.38 | 1 of 5 | le 3.8 dB at A3 |
| bass | 1.15 | 1 of 5 | lu 3.4 dB at Eb4 |
| baritone | 2.40 | 0 of 5 | lo 4.0 dB at A3 |
| tenor | 3.29 | 0 of 5 | lu 3.8 dB at F4 |
| countertenor | 37.97 | 0 of 5 | la 10.2 dB at E5 |
| contralto | 2.30 | 0 of 5 | lu 3.7 dB at G#4 |
| mezzo | 6.80 | 0 of 5 | la 8.6 dB at A5 |
| soprano | 2.51 | 0 of 5 | lu 5.3 dB at A5 |
| coloratura | 3.18 | 0 of 5 | lu 5.0 dB at A5 |

- **Countertenor:** cracks at E5 on every vowel (pitch off by 135 to 208 c, bloom up to 10 dB), where the notes put
  its f_sub1 jitter (D5 to E5). It is a register break, not a resonance: the registers' work (sing_registers), not
  the table's.
- **Women's voices:** bloom at F5 to A5 (mezzo 8.6 dB, soprano and coloratura "lu" 5 dB at A5).
- **Men's voices:** bloom little (1 to 4 dB). Their failures are level steps between neighbouring keys (4.6 to
  6.6 dB), the colour category of the notes.

### 2026-12-13: a first run, and the voice moving under it

- **First try** of the evenness (mezzo and baritone, the table practised at 06:22's build):
  - baritone: score 3.0 off, 1.3 on (rows "la" 3.0 → 0.3, "lu" 2.9 → 1.1);
  - mezzo: 4.2 off, 6.3 on (no better: "li" still cracks at E5, its pitch 73 to 84 c off).
- **That comparison is not valid.** In between, another session turned on the folds' bulge for every voice ("bulge
  is ok", jazzsinger.cc PJ_SINGER_BULGE). The voice changed under the table: the same check gave the mezzo's "la" a
  bloom of 8.6 dB before and 3.1 dB after.
- **Rule:** the table is practised on the build that sings it, and the baseline (PJ_SINGER_EVEN=0) is measured on
  the same build as the evenness. Practise again after any change to the folds, the throat, the vowels or the tract.
- All nine voices practised again on the build with the bulge (about 4 hours on 3 cores, started 15:50).

### 2026-12-13 evening: stale again, and a check for it

- The 15:50 table was installed and built (pj_r31) and checked with the evenness off and on:

  | build pj_r31, all nine voices | score | rows meeting all |
  |---|---|---|
  | PJ_SINGER_EVEN=0 | 3.02 | 0 of 45 |
  | PJ_SINGER_EVEN=1 | 3.36 | 2 of 45 |

  - the men and the countertenor were helped (countertenor "li" 15.1 → 2.8, "le" 10.0 → 6.5; tenor "lo" 3.5 → 1.3);
  - the women got worse: the plan jumped between shapes from key to key (soprano "lu" 1.1 → 10.5, worst level step
    9.4 dB; contralto "li" bloom 3.7 → 8.0 dB).
- **Cause:** the plan's predictions did not match the sung notes, even where the plan left the singer's own shape
  (soprano "lu" B4: the table said ring −24.7 dB, sung −18.8). Another session had re-practised the singer's own
  per-key data (src/singer_data.h, the mouth's opening and the breath per key) at 16:08, after the table's practice
  began. With the evenness off, the soprano's "lu" sang up to 10 dB differently in ring on pj_r30 and pj_r31.
- **The check now says so:** `PJ_SINGER_FORMANT_CHECK=1` prints, under each vowel's row, the table's level and ring
  at the shape sung (the plan's, or the singer's own) and the median distance of the sung notes from it, flagged
  STALE over 2 dB; tools/evenness.py repeats the stale rows under its score. On pj_r32 all five soprano vowels were
  STALE (level 3.2 to 5.3 dB off, ring 4.6 to 8.6 dB).
- **Rule added:** the table depends on src/singer_data.h as well; practise it again after the singer's own
  practice, and score nothing while the check says STALE.
- All nine voices practised again on pj_r32 (started 21:27). If a fresh table is still more than 2 dB off the sung
  notes, the practice measures a note differently than the singer sings it, and that is the next fix.

### 2026-12-13 night: a fresh table, and the evenness working

- **Practice merge fixed.** `PJ_SINGER_FORMANT_LANGS=la` used to drop all of a practised voice's rows, the other
  languages' 15 vowels with them; now only the vowels practised are replaced (sing_formant.cc practiseFormants).
- Latin's five vowels practised again on pj_r32 (35 minutes for nine voices on 3 cores), spliced into the table,
  built as pj_r33.
- **The table fits:** with the evenness off, every vowel of every voice is within 0.8 dB of the table in level and
  0.5 dB in ring (it was 3 to 9 dB on the stale table). The practice measures a note as it is sung.
- **Score on pj_r33:**

  | all nine voices | score | rows meeting all |
  |---|---|---|
  | PJ_SINGER_EVEN=0 | 3.02 | 0 of 45 |
  | PJ_SINGER_EVEN=1 | 1.42 | 9 of 45 |

  - men: nearly done (bass "lo" 1.80 → 0.00, tenor "le", "li", "lo" → 0.00, baritone "la" 3.76 → 1.20);
  - countertenor: "le" 10.0 → 0.1, "li" 15.1 → 0.9 (the shapes keep it off the crack's worst);
  - women: the level steps are gone, but some blooms stand out more against the trend than before (soprano "lu"
    2.8 → 5.1 dB at A5, coloratura "lu" 3.0 → 6.2 at E5, mezzo "lo" 7.9 → 6.7 at A5). The plan darkens
    neighbouring keys cheaply (PJ_SINGER_EVEN_DARK 0.3), and the one it could not darken is left alone.

### 2026-12-13 night: the second lever, the source's tilt

- **The mouth's shape alone cannot reach some blooms.** The mezzo's "lo" at A5 rings −3.9 to −10.8 dB on all twelve
  shapes the table has, while its neighbours ring −17 to −19 dB. Weighting the plan differently (PJ_SINGER_EVEN_DARK
  0.3 → 1.0, PJ_SINGER_EVEN_RING 0.06 → 0.15) moved the score only from 1.42 to 1.34.
- **The lever:** Expr::ring only narrows the larynx tube, which adds ring. The lever that takes it away is the source's
  tilt (Expr::tilt, the shelf over 1.2 kHz the singer's colour already uses): the breath and the folds' closure
  eased on that note.
- **The plan** (sing_formant.cc makePlan, Plan::dark):
  - after choosing the shapes, it takes the chosen ring's own trend over the keys (median of five, then mean of three,
    as tools/evenness.py judges);
  - where a key still rings over that trend by more than PJ_SINGER_EVEN_TILT_SLACK (1 dB), the source is darkened by
    the rest divided by PJ_SINGER_EVEN_TILT_RING (0.8 dB of ring a dB of tilt), at most PJ_SINGER_EVEN_TILT_MOST
    (6 dB);
  - formantFrame applies it eased in from the note before, as the shape is, and lets it go at a fortissimo with the
    shapes.
- **Score on pj_r34** (all nine voices, DARK 1.0, RING 0.15):

  | setting | score | rows meeting all | worst bloom |
  |---|---|---|---|
  | evenness off | 3.02 | 0 of 45 | 7.9 dB (mezzo "lo" A5) |
  | shapes only | 1.34 | 10 of 45 | 6.7 dB |
  | shapes + tilt, 0.8 | 0.99 | 12 of 45 | 4.1 dB (contralto "li" F5) |
  | shapes + tilt, 0.5 | 1.05 | 11 of 45 | 4.1 dB |

  Per voice (score, shapes + tilt 0.8): profondo 1.36, bass 0.70, baritone 1.02, tenor 0.12, countertenor 1.54,
  contralto 0.86, mezzo 0.86, soprano 0.36, coloratura 2.12.
- **What is left:**
  - level steps of 3.6 to 6 dB at the range's edges and the register breaks (the coloratura's top two keys rise
    6 dB; the countertenor falls 5.7 dB at D5 → Eb5). The breath per key is the singer's own practice
    (src/singer_data.h); it was practised without the evenness, and should be practised again with it on;
  - the low men's lowest keys miss the pitch by 14 to 28 c, as they do with the evenness off: not the resonances';
  - the countertenor's break.
- An A/B pair (Après un rêve's mezzo, evenness off and on) for the owner's ear is next; the default stays on
  (PJ_SINGER_EVEN 1) only if the ear agrees.
- **Heard 2026-12-14** (Après un rêve's mezzo with the piano, the song's end and its second phrase, evenness off
  against on): "e1 are better than e0". The evenness stays on by default (PJ_SINGER_EVEN 1, DARK 1.0, RING 0.15,
  TILT_RING 0.8).

### 2026-12-14: the owner's doubt, and a programming error found

- The owner: "I'm thinking it is a more honest programming error than a resonance issue ... either 'velocity'
  related -- or planned hairpins/difference equation based loudness planning are computed in a wrong way".
- **The held-note check could not see it:** it sings one note at a fixed breath, never through the velocity line,
  the hairpins or the level planning.
- **Ablation on Après un rêve** (voice alone, first minute, evenness off): normal against every dynamics path flat
  (PJ_SINGER_COLOUR_DYN, _ACCENT_COLOUR, _DYN_OVER_COLOUR, _DYN_RANGE, _DYN_DRAMA, _DYN_WEIGHT_DB, _BALANCE all 0):
  - with the dynamics, the ring rose 0.9 dB per dB of the planned level (r 0.47), over twice the colour meant (0.4);
  - whole notes were missing: the phrase from 16.14 s sang 55 dB under the level meant (silent for 2.3 s), the note at
    12.69 s 34 dB under. The hearing pass could only add its +10 dB at most.
- **One factor at a time:** only PJ_SINGER_DYN_RANGE=0 brought the notes back. The plan asked for −1.5 to −3 dB
  (breath 0.78 to 0.93, against 1.01 flat): a phrase that begins a few dB under mezzo forte did not start to phonate
  at all, while inside a started phrase 0.73 sang (on 2026-12-08 the dynamics table found these keys phonating at
  0.105).
- **Bisected over builds:** every build up to pj_r30 (2026-12-13 15:40) sang the phrase; from pj_r31 (20:54) the
  note at 12.7 s was silent, from pj_r35 (2026-12-14 01:04) the phrase at 16 s too. In between, another session
  merged upstream puhuja (CHANGES.md, "Up to puhuja's main, 2026-12-13", heard "after is more interesting, more
  powerful"), and changed it again at 00:53.
- **The cause, by reverting the merge's knobs one at a time** (env overrides on pj_r35): STRING_SHEAR 2 → 6.508 (the
  folds' tissue stiffer, as before) brings every note back at pj_r30's levels; LINE_TRACT_F 1.19 → 1 (the female
  tract as long as before) does too. STRING_REVFLOW, LARYNX_CYCLE_INTERP, LINE_IFACE_HMEAN, GESTURE_SNAP,
  LUNG_DRAIN_MUL, LARYNX_SRC_SHELF2_DB: no. Upstream fitted these to speech; on a sung soft phrase start the folds'
  oscillation does not set in.
- **Do the same values make the blooms?** The held-note check, all nine voices, evenness off, on pj_r35:

  | pj_r35, evenness off | score | worst bloom |
  |---|---|---|
  | as merged | 3.61 | mezzo 7.8 dB |
  | STRING_SHEAR 6.508 | 8.82 | mezzo 8.7 dB; the countertenor cracks (50.8) |
  | LINE_TRACT_F 1 | 4.04 | mezzo 2.7 dB, but contralto, soprano, coloratura worse |

  Not as a whole: the stiffer folds even the held notes less, and the longer female tract helps the mezzo and hurts
  the other women. The blooms are the resonances' after all; the dropouts are a separate fault of the merge on soft
  sung onsets.
- The table is STALE again on pj_r35 (32 of 45 rows): the voice moved once more (puhuja changed at 00:53, the
  singer's own practice at 23:34). To be practised again once the owner has decided on the soft onsets.
