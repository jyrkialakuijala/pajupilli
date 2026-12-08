# The singer's throat: why the solo voices sound throaty, and what was built (2026-12-08)

The owner, 2026-12-08: "perhaps there are more possibilities for 'head resonances' than the nasal resonances, since
the singing sounds still like it is throaty and not full classical singing -- perhaps let a voice coaching expert look
into this".

State: built behind knobs, off by default, **not yet heard**. Everything below is measured, not listened to.

## 1. The diagnosis

### What a teacher would say

- **The throat is narrow and the vowels are all one open "ah".** Every vowel is sung about half way to a back,
  pharyngeal "ah" whose tongue root lies 0.64 cm^2 from the back wall. The first resonance sits near 800 Hz on every
  vowel at every pitch; the front vowels' second resonance is pulled down. That is the published description of a
  throaty voice.
- **No ring, least of all in the baritone.** His upper resonances lie apart and too high for his voice; nothing
  gathers near 2.5 kHz.
- **The folds are held tight and pass little air.** A small, stiff swing: a quarter of a singer's flow. Not
  "pressed" by the closed phase (that is short), but tight by the air used.
- **The larynx is hardly lowered:** 0.6 cm for the baritone, 0.4 for the mezzo, as a stretch of the whole tube.
- **The "head resonance" there is today is laid on from outside:** six fixed resonances after the voice
  (`PJ_SINGER_HEAD`) and a row of resonances a semitone apart (`PJ_SINGER_NASAL12_DB`). They colour the sound but
  are not part of the tract and do not act on the folds.

### The numbers behind it

Before, defaults; the voice alone and dry (`PJ_SINGER_DUMP`), the middle of every note of 0.3 s or more.

| measure | baritone, Gute Nacht (309 notes) | mezzo, Après un rêve (157 notes) | trained classical voices |
|---|---|---|---|
| singing power ratio (strongest partial 2-4 kHz against the strongest under 2 kHz), median | -27.4 dB | -16.8 dB | singers clearly higher than non-singers (Omori et al. 1996; group means about -13 and -20 dB, read from a damaged table: unverified) |
| the ring's centre | 3.06 kHz | 3.16 kHz | baritone 2.45 +- 0.21 kHz, soprano 3.09 +- 0.28 kHz (Müller et al. 2022); baritone about 2.6, alto 3.0 (Sundberg 2001, from memory) |
| long-time spectrum, 300 Hz wide: the strongest of 2-4.2 kHz under the strongest below | 22.8 dB | 7.7 dB | the level in the literature was not found in a source that could be read |
| where the spectrum is strongest | 785 Hz | 1.52 kHz | |
| 1-5 kHz against under 1 kHz | -17.1 dB | +0.4 dB | |

The tract's own resonances, computed from the area functions the voice traces (`PUHUJA_CAVITY_TRACE`; chain matrices
with yielding walls and a piston's radiation, scratch tool tf.py), a held note in the middle of the range:

| vowel | baritone D3 before: F1, F2, F3, F4, F5 (Hz) | larynx tube / space above / narrowest pharynx (cm^2) |
|---|---|---|
| a | 790, 1280, 2985, 3490, 4185 | 0.36 / 1.72 / 0.64 |
| e | 815, 1350, 2795, 3495, 4245 | 0.38 / 1.85 / 1.08 |
| i | 785, 1490, 2730, 3430, 4225 | 0.50 / 1.57 / 1.42 |
| o | 695, 1085, 2845, 3385, 4110 | 0.70 / 2.41 / 0.89 |
| u | 725, 1180, 2685, 3200, 4145 | 0.58 / 2.12 / 1.47 |

- An "ee" with its first resonance at 785 Hz and its second at 1490 is not an "ee". The mezzo's at D4: 895 and 1675.
- Why: the singer adds a fixed opening towards "ah" on every note: the classical school's 0.3
  (`PJ_SINGER_CLASSICAL_OPEN`), 0.1 with the head's resonances (`PJ_SINGER_HEAD_OPEN`), 0.29 for "20 % more aah"
  (`PJ_SINGER_AH`), more with the level. Together about half the way to "ah" at any pitch. Each was approved by ear
  in its time, when the closed vowels had no ring to carry them and came out dull (with all three off the baritone's
  "ee", "oh", "oo" have a singing power ratio of -24 to -33 dB).
- The space above the larynx tube is 3 to 4.6 times the tube's opening. The tube rings as its own resonator from
  about six times (Sundberg 1974, 1977); a real singer measured about 4.5 (Sundberg 1995), and a later model found a
  gradual gain, not a threshold (Delvaux & Howard 2014).
- The baritone's tract is 17.1 cm long.

The source (`PUHUJA_STRING_TRACE`: the glottal area and flow), held "ah":

| measure | baritone A2 .. F4 | mezzo A3 .. A5 | singers |
|---|---|---|---|
| closed quotient (area) | 0.31 - 0.35 at every pitch | 0.33 - 0.34 | saturates near 0.6 in loud male singing (Sundberg, Titze & Scherer 1993) |
| glottal area at its widest | 0.03 - 0.05 cm^2 | 0.04 - 0.08 | |
| flow, peak / mean | 27 - 154 / 30 - 60 cm^3/s | 15 - 219 / 46 - 86 | peak to peak 200 - 800, mean 100 - 200 (from memory, unverified) |
| NAQ (Alku 2002) | 0.15 - 0.18 | 0.10 - 0.17 | breathy 0.165, classical 0.16, flow 0.155, neutral 0.138, pressed 0.086 (one singer; Sundberg et al. 2004) |
| the flow's fall, 0.3 - 3 kHz | 13 - 17 dB an octave | 13 - 14 | 12 is the usual assumption |

- By NAQ the source is classical. By the air it passes it is small: the folds feel 42 % of the air's pressure on
  their surfaces (`STRING_KAPPA`, fitted for speech).
- The closed quotient does not move with pitch, voice or throat. A register change is a change of mass by pitch
  only.

### Throaty or "knödel"?

Throaty: a narrow pharynx, the first resonance raised, the front vowels' second lowered (Laukkanen, Björkner &
Sundberg 2006: narrower pharynx on all four vowels by MRI, F1 up, F4 down, F2 down in front vowels). The model has
exactly this. It does not have the opposite fault (a depressed tongue root with a low, muffled first resonance).

## 2. What "head resonance" can be, and what the model has

| mechanism | before | now | still lacks |
|---|---|---|---|
| (a) the larynx tube (epilarynx) | a tube of 0.26 - 1.0 cm^2 by the vowel over 2.15 cm, the space above it 4.06 times it over 2 cm (men), 2.79 over 1 cm (women) | settable per voice: one area on every vowel, its length, the space above it (`Synth::setSingTract`) | narrowing over time (ring rising with the level; twang) |
| (b) low larynx, wide pharynx | 0.4 - 0.6 cm as a stretch of the whole tube; no widening | 1 cm more; the tongue root off the back wall | the lowering lengthens the mouth too, not the pharynx alone |
| (c) piriform recesses | the code existed, off (`LINE_PIRIFORM_HZ` 0) | settable per voice (`setPiriform`); tried, no gain, off | a branch as deep as the real ones (a quarter-wave stub, not a neck and a volume) |
| (d) paranasal sinuses, velum a little open | the sinuses and a tree of resonators are on the nasal line, reached only in nasal sounds | the port can be left open through the vowels (`velum`); tried, little change, off | |
| (e) wall and tissue radiation | the walls' flow is added to the lips' in one output; the nose's walls and the windpipe at 0 | unchanged | the radiators apart (SingerDesign.md 11.5, section 12 row 3) |
| (f) subglottal resonances | a windpipe line under the folds, coupled | unchanged | |
| (g) the register mechanism | the folds' mass by pitch; the closed quotient constant | the folds' drive settable per voice (`Synth::setFoldDrive`) | a thin-fold mechanism, a closed quotient that follows register and level |
| outside the tract | six fixed resonances and a semitone row after the voice | can be turned off with the throat on (`PJ_SINGER_HEAD=0`) | |

## 3. What was built

All off by default. With every knob at its default the singer's dry voice is bit for bit what it was.

- **The throat** (`PJ_SINGER_THROAT=1`; src/jazzsinger.cc `voice()`, src/puhuja `Synth::setSingTract`,
  `singThroat()`): geometry only.
  - the larynx tube 0.45 cm^2 on every vowel, 3.2 cm long (`PJ_SINGER_EPI_A`, `PJ_SINGER_EPI_L`). The length is
    longer than the anatomy's 2 cm: the shape blends over half a centimetre either side, and the tube stands in
    for the ventricle too. It was chosen by where the cluster lands.
  - the space above it 6 cm^2 over 3 cm for a man, 3 cm^2 for a woman (`PJ_SINGER_HYPO_A`, `_HYPO_A_WOMAN`,
    `PJ_SINGER_HYPO_L`). With the man's value the mezzo's first resonance fell to 695 Hz, under her E5.
  - the tongue root at least 1.2 cm^2 from the back wall (`PJ_SINGER_ROOT_A`).
  - the larynx 1 cm lower still (`PJ_SINGER_THROAT_LOW`).
  - a woman's areas x 0.75 and lengths x 0.87 at the mezzo, by the voice's place between the two presets.
  - the piriform recesses (`PJ_SINGER_PIRI_HZ`, 0) and the velum's port (`PJ_SINGER_VELUM`, 0): built, off.
- **The vowels kept** (existing knobs): `PJ_SINGER_AH=0.1 PJ_SINGER_CLASSICAL_OPEN=0.15 PJ_SINGER_HEAD_OPEN=0.05`,
  half of each. The opening by pitch (the practised one, the migration from C5, the soprano's "tall") is untouched.
- **The folds' drive** (`PJ_SINGER_DRIVE`, `PJ_SINGER_DRIVE_WOMAN`; `Synth::setFoldDrive`): the share of the air's
  pressure that moves the folds, 1.0 for the whole of it.

Two candidates:

- **A, throat and vowels:**
  `PJ_SINGER_THROAT=1 PJ_SINGER_AH=0.1 PJ_SINGER_CLASSICAL_OPEN=0.15 PJ_SINGER_HEAD_OPEN=0.05`
- **B, A with the men's folds driven fully and the outside resonances off** (the ring from the tract alone):
  `PJ_SINGER_THROAT=1 PJ_SINGER_AH=0.1 PJ_SINGER_CLASSICAL_OPEN=0.15 PJ_SINGER_HEAD_OPEN=0.05 PJ_SINGER_DRIVE=1.0 PJ_SINGER_DRIVE_WOMAN=0.42 PJ_SINGER_HEAD=0`

## 4. Before and after

The songs, the voice alone and dry:

| | baritone before | A | B | mezzo before | A | B |
|---|---|---|---|---|---|---|
| singing power ratio, median (dB) | -27.4 | -19.5 | -17.9 | -16.8 | -11.5 | -15.9 |
| ... its softest and strongest tenth of notes | -35 / -21 | -28 / -13 | -25 / -11 | -23 / -11 | -19 / -6 | -22 / -9 |
| the ring's centre (kHz) | 3.06 | 2.70 | 2.66 | 3.16 | 2.94 | 2.92 |
| long-time spectrum: the ring under the strongest low band (dB) | 22.8 | 12.1 | 11.3 | 7.7 | 4.6 | 9.2 |
| where the spectrum is strongest (Hz) | 785 | 580 | 580 | 1523 | 1529 | 659 |
| pitch: median miss / worst tenth (cents) | 5.7 / 11.3 | 5.7 / 11.3 | 5.4 / 10.9 | 8.8 / 17.9 | 8.8 / 17.5 | 8.8 / 17.2 |
| the notes' level spread (notecheck, dB) | 2.37 | 2.28 | 2.79 | 2.04 | 2.62 | 2.44 |

- The mezzo's B has about the ring she had before, now from her tract and not from the six outside resonances, and
  her spectrum's weight has moved from 1.5 kHz to 660 Hz: darker.
- The mezzo's A may be too bright for a woman's voice (sopranos show no true singer's formant: Weiss, Brown & Morris
  2001). Only the ear can say.

Held vowels, the tract's resonances (Hz):

| vowel | baritone D3 before: F1, F2 | A: F1, F2, then the cluster | mezzo D4 before: F1, F2 | A: F1, F2 |
|---|---|---|---|---|
| a | 790, 1280 | 545, 1385; 2820 | 990, 1430 | 810, 1570 |
| e | 815, 1350 | 560, 1395; 2955 | 965, 1565 | 800, 1625 |
| i | 785, 1490 | 565, 1765; 2660, 3055 | 895, 1675 | 675, 1985 |
| o | 695, 1085 | 590, 1070; 2655, 2830 | 855, 1230 | 770, 1300 |
| u | 725, 1180 | 545, 1200; 2480, 2860 | 840, 1370 | 660, 1420 |

- In the tract's own gain the cluster is now 1 to 3 dB over the first resonance for the baritone (before: 6 to 10
  under), 0 to 3 under for the mezzo (before: 10 to 15 under).
- The vowels are further apart than before but still close: the baritone's five first resonances span 545 to
  590 Hz. Half of the opening towards "ah" is still there, by choice, so that the owner's earlier approvals are
  not undone in one step.

The source with the drive at 1.0 (baritone A2 held): the folds open to 0.15 cm^2 for 0.05, peak flow 336 for 154,
mean 135 for 59 cm^3/s, the flow's 1.6 - 3.2 kHz octave 8 dB stronger against its fundamental. The closed quotient
stays 0.35.

## 5. Checks

- `python3 tools/test.py --bin BIN sing_line lead_singer musicxml` at the defaults: "0 failed, 120 s".
- With candidate A's knobs on: "0 failed, 156 s"; with B's: "0 failed, 184 s".
- Held notes with A, not practised again: the mezzo's "ah" from A3 to A5 differs by 11 dB in level between notes
  (before: 2 dB), her E5 is carried by its fundamental (first partial 18 dB over the second).

## 6. What must be practised again when a candidate becomes the default

The level tables and the intonation table were practised on the old throat and folds:

- `-singer-dynamics` (src/singerdyn_data.h), `-singer-vowels` (src/singervowel_data.h), `-singer-intonation`
  (src/singerintone_data.h), and the notes' own trims, `-singer-practice` (src/singer_data.h: its practised mouth
  opening was found against the old first resonances).
- In the "after" files nothing was practised again. The piece's level is set by the calibration, and the ear holds
  the pitch (the misses above are unchanged), but the evenness between notes and vowels is the old tables' on a new
  voice: the level spread rose from 2.04 to 2.62 dB for the mezzo in A.

## 7. Open

- **Held notes go dull where a partial sits just under the first resonance.** The baritone's held E3 on "ah" with
  the throat: 10 dB louder than its neighbours and its ring 10 to 18 dB weaker (singing power ratio -34; with the
  drive at 1.0, -42, and the held D3 vowels -31 to -41). In the songs the same keys are not worse than before
  (D3: -27 before, -23 in A, -24 in B). It is the folds answering the tract; a singer moves the resonance off the
  partial. This is section 12's row 5 (resonance aims), not built.
- **The drive is uneven from note to note** on held notes. It is in B for the men only, and B's level spread is
  the widest (2.79 dB). It needs the practice run again before it is judged for evenness.
- **The closed quotient never moves** (0.31 - 0.36 everywhere). A loud classical male voice closes for longer. The
  folds' rest gap (`Expr::adduct`) does not change it. The source's part of the ring is therefore still short, and
  it does not grow with the dynamic except through the outside shelf (`PJ_SINGER_COLOUR_DYN`).
- **The velum's port and the piriform recesses gave nothing here.** The port at 0.2 cm^2: the baritone's ratio
  -13.9 for -13.2 dB, his level spread 1.99 for 2.73 dB. The recesses at 4.5 kHz took 5 dB from 3.6 - 5.5 kHz and
  nothing came to the ring; on the mezzo they spoilt it. The literature's 5 dB for the port (Sundberg et al. 2007)
  was not reproduced; the port's place and the nasal line's losses would be the first things to look at.
- **The cluster's centre for the baritone, 2.7 kHz,** is at the upper edge of the published range (2.45 +- 0.21).
- **The choirs** (src/choir.cc) use their own light tract and are untouched.
- **The other voices** (soprano, tenor, bass ...) take the same knobs through `voice()` but were not measured.

## Sources

Read this session (abstract or text): Sundberg 2001, J Voice 15:176; Müller, Wang, Caffier & Caffier 2022, Sci Rep
12; Sundberg 1995, STL-QPSR 36(2-3):83; Sundberg 1977, Sci Am 236(3):82; Weiss, Brown & Morris 2001, J Voice
15:457; Omori, Kacker, Carroll, Riley & Blaugrund 1996, J Voice 10:228; Sundberg & Nordenberg 2006, JASA 120:453;
Sundberg, Titze & Scherer 1993, J Voice 7:15; Sundberg, Thalén, Alku & Vilkman 2004, J Voice 18:56; Alku,
Bäckström & Vilkman 2002, JASA 112:701; Laukkanen, Björkner & Sundberg 2006, J Voice 20:25; Birch et al. 2002,
J Voice 16:61; Sundberg et al. 2007, J Voice 21:127; Gill, Lee, Lã & Sundberg 2020, J Voice 34:346; Dang & Honda
1997, JASA 101:456; Delvaux & Howard 2014, PLoS ONE 9:e102680; Titze & Story 1997, JASA 101:2234; Joliveau, Smith
& Wolfe 2004, JASA 116:2434; Sundberg, Lã & Gill 2013, J Voice 27:278.

From memory or a secondary source, to be checked before they are leaned on: the per-voice centre frequencies of
Sundberg 2001; Omori's group means; the typical flows and pressures; Sundberg 1974, JASA 55:838 (the primary
source for the six-to-one condition).
