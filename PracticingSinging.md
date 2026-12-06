# Practicing singing

The owner, 2026-12-06: "let's practice singing with louder vowels (mezzo forte, forte, fortissimo, forte fortissimo)
and less loud vowels (mezzo piano, piano, pianissimo, piano pianissimo) -- now I feel the volume is more or less the
same -- this may need more parameters to the speech model for building the right operation of the vocal coords and
larynx, as well as the resonant spaces -- I will give you more info before you start actually practicing, but you can
research practicing singing by yourself already".

This document is the plan and the record. The owner sent a singing teacher's notes with it: a practice session, final
consonants, the styles (jazz, Baroque, Classical, Romantic, pop lead and backing, the pop compressor, rock, belting),
twelve named techniques, scales, vowel unity, the languages (German, French, Italian, Latin both ways, Russian, Hindi,
Japanese, Mandarin with two songs), Sinatra's phrasing, the aesthetics, intervals, the harmonic tone, the
spectrogram. Section 6 keeps what of each a practice can measure. The dynamics come first (sections 1 to 5).

Nothing has been practised yet: the owner gives more information first. The owner's process (2026-12-06,
SingerRequirements.md): the requirements first (round 1, then round 2 by a team of experts), then the design, then the
architecture and the implementation. The plan below (sections 3-5) is an early note for the design phase.

The singer's phrasing as one equation over about 25 features (breath, folds, tract, pitch, vibrato, the line, the
tension toward the director's focus, emphasis, consonants, ornaments, the timing lean): `SingingODE.md`. The practice
here gives that equation its physical targets: for each voice, pitch and mark, the pressure, adduction, mass and
mouth that make the level.

Marks: **[M]** measured here; **[S]** a source (section 8); **[K]** what I know of the field without a source checked
in this round; **[A]** my assumption, to be measured or heard.

## 1. Where the singer is now [M]

A sustained "ah" on A4 (mezzo) and A3 (baritone), 3 s at each mark from pppp to ffff, no director, dry
(`scratchpad/sing/dyn_*.musicxml`, `-room dry -director off`). Level: RMS of 0.8-2.6 s of each note. Brightness: the
power in 2-4 kHz and in 4-8 kHz against the power under 1 kHz.

| mark | velocity | mezzo dB | 2-4k / <1k | 4-8k / <1k | baritone dB | 2-4k / <1k |
|---|---|---|---|---|---|---|
| pppp | 18 | -21.9 | -10.0 | -16.8 | -20.4 | -18.9 |
| ppp | 25 | -23.4 | -11.1 | -18.0 | -20.7 | -20.6 |
| pp | 36 | -22.4 | -10.7 | -15.9 | -20.8 | -19.4 |
| p | 49 | -20.3 | -9.3 | -15.3 | -19.0 | -18.1 |
| mp | 64 | -19.2 | -9.3 | -16.0 | -18.0 | -18.0 |
| mf | 80 | -17.7 | -8.7 | -15.1 | -16.5 | -17.0 |
| f | 96 | -14.0 | -6.2 | -11.4 | -13.4 | -14.8 |
| ff | 112 | -13.5 | -6.2 | -12.7 | -12.9 | -14.7 |
| fff | 122 | -9.9 | -4.1 | -9.4 | -10.2 | -13.1 |
| ffff | 126 | -10.6 | -4.7 | -10.6 | -10.5 | -13.0 |

**Remeasured 2026-12-06, after the sound engineer's review** (it found the singer's own compressor,
src/jazzsinger.cc:2303, 2 : 1 above -18 dB on every style, and the PJ_SINGER_DUMP point after it). The same build,
the same score, with and without it (PJ_SINGER_COMP=1):

| mark | pppp | ppp | pp | p | mp | mf | f | ff | fff | ffff | range |
|---|---|---|---|---|---|---|---|---|---|---|---|
| mezzo, compressor on | -24.9 | -26.4 | -25.5 | -23.3 | -22.2 | -20.6 | -16.6 | -15.7 | -12.4 | -12.1 | 14.3 |
| mezzo, compressor off | -35.8 | -38.2 | -36.3 | -32.5 | -30.0 | -27.1 | -19.0 | -17.3 | -10.2 | -10.0 | 28.2 |
| baritone, compressor on | -20.7 | -21.8 | -21.3 | -19.3 | -18.3 | -16.8 | -13.9 | -12.8 | -10.6 | -10.0 | 11.8 |
| baritone, compressor off | -31.0 | -33.0 | -31.7 | -28.0 | -25.8 | -23.1 | -17.0 | -14.8 | -10.0 | -9.0 | 24.0 |

So the compressor halves the range: the voice itself gives 24-28 dB. The flat steps remain without it (pppp = ppp =
pp; f and ff 2 dB apart): those are the velocity mapping's. The table below is the first measurement, with the
compressor.

The owner is right. The whole range from pppp to ffff is 11-12 dB. It is flat in steps: pppp = ppp = pp, f = ff,
fff = ffff. The brightness moves 6 dB in 2-4 kHz over those 11 dB, where a voice brightens faster than it grows
louder (section 2.4).

Why (read in src/jazzsinger.cc and src/puhuja/puhuja.cc):
- **Only the lungs move.** A note's level reaches the voice only as a lung-pressure factor (`Expr::press`, multiplying
  `lc.ps`). Adduction moves only with a scat syllable's stress, the mouth only with a long note's development. Fold
  mass, larynx height, the glottal gap and the source's tilt are set once per voice.
- **The velocity mapping squeezes the soft end.** `velPress` maps velocity to dB on (v / 127)^1.5. That puts velocities
  18, 25 and 36 (pppp, ppp, pp) at -11.4, -10.7 and -9.3 dB: 2 dB for three marks. f, ff, fff and ffff are at +1.3,
  +4.8, +6.8 and +7.6 dB.
- **The folds return less than asked.** The mapping asks for 19.8 dB from pppp to ffff, taking amplitude as Ps^1.5. The
  voice gives 11.3 dB: about 6.8 dB per doubling of the pressure, against Sundberg's 8-9 dB per doubling of the
  pressure over threshold [S1]. At the top it gives nothing more: f = ff.

## 2. What changes when a singer sings louder or softer

### 2.1 The breath: subglottal pressure

- **Pressure is the main control of loudness** [S1]. Doubling the excess pressure over the phonation threshold raises
  the SPL by 8-9 dB in neutral phonation; flow phonation gives the most level for the pressure [S1].
- **Pressure also rises with pitch.** Singers roughly double it for an octave up [S1, S2]. So "the same mf" is a higher
  pressure on a higher note. A high note cannot be sung very softly, and a low note cannot be sung very loudly. The
  voice range profile (section 2.6) is narrow at both ends of the range.
- **The pressure is held, not pushed** (appoggio). It stays steady across a phrase at a given level, and a crescendo is a
  slow rise in it. Too much pressure raises the larynx [K, the owner's notes].

### 2.2 The folds: closure, contact, mass

- **The closed phase grows with loudness.** In chest voice (mechanism 1) the open quotient falls as the intensity rises
  [S4, S5]. Trained men's closed quotient rose significantly at high intensity [S6]. The closing gets faster, and the
  maximum flow declination rate grows: that is what makes the upper harmonics stronger [K].
- **Soft singing keeps the closure but makes the contact light.** In classical singing a pp is not breathy (the
  owner's notes: "a focused, resonant pianissimo that carries"; "breathiness is considered a technical flaw" in bel
  canto). Pressure is lower, adduction a little lighter, and the vibrating mass thinner (more cricothyroid, less
  thyroarytenoid, toward a mix) [K]. In pop the soft voice is breathy on purpose, with a posterior gap left open
  [the owner's notes].
- **Loud singing does not press.** Pressed phonation (hyper-adduction) gives a high closed quotient with little level
  and harsh partials. Flow phonation (firm, not pressed) gives the most level for the pressure [S1; the owner's notes].
  So ff is more pressure with a firm closure, not the most adduction.
- **Above the register change the vibrating mass is less.** Soft high notes lean toward head voice or mix (M2 or
  M1-light); loud ones keep more M1 weight (and belting keeps chest weight high on purpose) [K, the owner's notes].

### 2.3 The tract: mouth, larynx, epilarynx

- **The jaw opens with loudness and pitch.** Singers open the jaw more for loud and high notes, which raises F1 so it
  meets a harmonic (F1 on 2f0 in chest and middle; on f0 for a soprano's top) [K; the owner's notes: "F1 tracking",
  "drop the jaw on high notes"]. A formant on a harmonic is the most efficient way to make a voice louder without more
  pressure [K].
- **The larynx.** Classical singing keeps it low and steady at every level (a longer tract, darker, and the singer's
  formant cluster). Belting lets it rise a little for brightness [the owner's notes]. Pushing loudness with pressure
  alone pulls it up [K].
- **The epilarynx and the singer's formant.** A narrow epilarynx with a wide lower pharynx clusters F3, F4 and F5 near
  2.5-3.2 kHz (the singer's formant). Its level rises with loudness [S3]. Careful: measured against F1 it rises with
  loudness partly by definition, because loud vowels have a flatter source [S3]. Trained singers reach a 95 dB third-octave
  maximum against 80 dB for the untrained, near the ear's most sensitive band [S7]. Twang (an aryepiglottic narrowing)
  is the contemporary way to the same band [the owner's notes].

### 2.4 The spectrum: louder is brighter

- **A louder voice is a brighter one.** As the closing speeds up, the source's tilt flattens and the upper harmonics
  rise faster than the fundamental. In loud speech the tilt flattens [S8]. The ear takes the brightness as loudness at
  least as much as the level: a loud voice played softly still sounds loud [K].
- **What to measure.**
  - The alpha ratio: 1-5 kHz against 50 Hz-1 kHz.
  - H1-H2: the first two harmonics, which shrink as the closed phase grows.
  - The singer's formant level: 2-4 kHz against the whole.
  - The tilt's slope against the level: dB of brightness per dB of level.

  I found no source for that last figure in singing this round. [A] It is more than 1 dB per dB (section 4 sets the
  target by the measurements in section 5.1).

### 2.5 Pitch, vibrato, noise

- **Intonation.** Soft singing tends to go flat when its support drops, and loud singing sharp [K; the owner's notes:
  descending leaps go flat when the breath relaxes]. The pitch control (`setPitchControl`) holds the note, but its
  effort per level is not practised.
- **Vibrato.** The extent grows with loudness, and the rate changes little [K]. A messa di voce begins straight and pp,
  with the vibrato coming at the peak [the owner's notes, Baroque].
- **Noise.** Breath noise between the harmonics above 3 kHz means air leaking past an open glottis: right for a
  breathy pop pp, a fault in a classical one [the owner's notes, spectrogram drill 4].

### 2.6 How wide the range is

- **Singers.** Some reach 45 dB of SPL from pp to ff, and choir singers 11 to 33 dB [S9]. The trained singer's
  advantage is mostly at the soft end: they sing softer [S9]. The range depends on the pitch: widest in the middle
  of the voice, and narrow at the ends (the voice range profile, the phonetogram) [S7].
- **[A] A first target for a mid-range note**, relative to mf: ppp -24, pp -18, p -11, mp -5, mf 0, f +5, ff +10,
  fff +13 dB. That is about 37 dB from ppp to fff. Each step is 5-7 dB, wider at the soft end, as a trained singer's is.
  Toward the top and the bottom of the voice the range closes, as its profile does. To be set from section 5.1's
  measurements and the owner's ear, never from a SoundFont.

## 3. What puhuja can move, and what it cannot yet

| control | in puhuja | over time? | used by the singer for level |
|---|---|---|---|
| lung pressure | `Expr::press` (x `lc.ps`) | yes | yes: the only one |
| adduction (rest gap) | `Expr::adduct` (x `restX`), `setAdduction` | yes | only a scat stress |
| mouth open (toward "ah", F1 up) | `Expr::open` | yes | a long note's development, not the level |
| tall, front, neutral (the vowel's space) | `Expr::tall`, `front`, `neutral` | yes | no |
| fold mass by pitch | `setFoldMass(scale, knee, power, ...)` | no: the voice's | no |
| fold bulge (the medial surface) | `setFoldBulge` | no | no |
| larynx low (the tract's length) | `setLarynx(lowerCm, raiseScale)`; `Event::lineRaise` per token | per token | no |
| posterior glottal gap (breathiness) | `Voice::glottalGap`, `breathiness`, `air` | no | no |
| source tilt | `Voice::sourceTiltDb`, `sourceUpperCutDb`, `sourceMidLiftDb` | no | no |
| tract shield | `setTractShield` | no | no |
| creak | `Event::creak` | per token | no |

Missing for dynamics, as the owner foresaw ("more parameters to the speech model"):
1. **The vibrating mass over time.** A thinner, lighter fold for pp and a thicker one for ff, as `Expr` controls
   (the thyroarytenoid's activity): today it follows the pitch only.
2. **The closure's speed.** How fast the folds close, which sets the high harmonics, apart from the gap at rest. It is
   possible that the bulge or the mass gives it in the physical folds. To be found in src/puhuja/folds.cc before
   anything new is added.
3. **The glottal gap over time.** For the pop pp's breath, and for none in the classical pp.
4. **The larynx's height over time.** Steady in the classical styles, rising with effort in pop and belting.
5. **The epilarynx.** A narrowing that clusters F3-F5 (the singer's formant) or twangs. I do not yet know whether the
   line tract has an epilaryngeal tube to narrow.
6. **F1 on a harmonic.** The jaw opened by the pitch and the level so that F1 meets 2f0 (or f0 at the top): `Expr::open`
   exists. The choice of how far to open is the practice's.

Each goes into src/puhuja with an entry in src/puhuja/CHANGES.md, its random sources (if any) on src/puhuja/rng.h.

## 4. The plan for practicing the dynamics

The way the other instruments were practised (the trumpet's lip curve, the brass section's rows): a practice renders,
measures and chooses. The ear (the owner) judges the result.

1. **Fix the mapping first.** Each mark's level as a target in dB (section 2.6), not a velocity's power curve: pppp,
   ppp and pp apart, f and ff apart. This alone gives the steps. It does not give the colour.
2. **The physics of each level.** For each voice (bass to coloratura), for each pitch of its range in semitones, and for
   each mark, a practice searches the controls:
   - the pressure;
   - the adduction;
   - the mass, from item 1 of section 3;
   - the mouth, toward F1 on 2f0 or f0;
   - the larynx, steady in the classical voices.

   It searches for the level of the mark with these objectives:
   - **the brightness that belongs to the level** (the tilt's slope, section 2.4);
   - **a clean source**: harmonics to noise in 3-6 kHz above a floor for the classical styles; for pop pp a breath
     share instead;
   - **the pitch held** (cents against the note: no sag at pp, no rise at ff);
   - **the least pressure for the level**: flow phonation, not pressed.

   The result is a table voice x pitch x mark, like the singer's practised trims (src/singer_data.h), read at
   singing time.
3. **The range closes at the ends.** Where a mark cannot be reached at a pitch (pp on a top note, ff on a bottom one),
   the nearest reachable level is taken, as a singer's profile has it. The table records where.
4. **The styles.**
   - **Classical, Romantic:** pp focused and closed, ff with a low larynx and the singer's formant.
   - **Baroque, Classical era:** a lighter ff, the vibrato narrower.
   - **Pop:** the pp breathy, the ff a mix or belt, the larynx free.
   - **Jazz (Sinatra):** a speech-level mix, the loud end not operatic.
   - **Rock:** a high-closure mix, twang.

   Each is a different path through the same controls.
5. **Messa di voce.** A long note from pp to ff and back, straight at the beginning, the vibrato at the peak: the test
   that the levels join smoothly, with no jump between two rows of the table.
6. **Listening.** A ladder (pppp .. ffff on one pitch per voice), before and after. Then a messa di voce. Then a song
   with written dynamics (Gute Nacht's pp, Gestillte Sehnsucht's p to f).

## 5. Measuring a practice

Each of these is computed from a rendering: its own program or a few lines of numpy, as tools/loudness.py is.

1. **Level:**
   - the RMS;
   - the loudness in phon (tools/loudness.py, ISO 532-style, as the grand's treble was refitted);
   - an A-weighted level for comparison with the singing literature. The literature warns that A-weighting
     under-reads the singer's formant by nearly 10 dB [S7].
2. **Brightness:**
   - the alpha ratio (1-5 kHz against 50 Hz-1 kHz);
   - the singer's formant (2-4 kHz against the whole);
   - H1-H2 (from a narrowband spectrum, 4096 points at 48 kHz: the owner's spectrogram notes).
3. **Source:**
   - the harmonics against the noise between them, 3-6 kHz (spectrogram drill 4: "the gaps pure black");
   - the closed quotient from puhuja's own glottal area, which a practice can read directly, unlike a singer's EGG.
4. **Pitch:** the mean cents against the note over the steady part; the vibrato's extent and rate.
5. **Effort:** the pressure used, which is the "least pressure for the level" of section 4.

## 6. The owner's notes, for later rounds

Kept as what each lets a practice measure or a rule decide. Not yet used.

- **A practice session:** short, a fixed phrase three times then on; warm up on semi-occluded sounds (hum, lip trill,
  straw), whose back-pressure regularises the folds. For the model, a semi-occluded onset may help a note start
  cleanly: a test.
- **Final consonants:**
  - The vowel holds the whole note; the final consonant falls on the cut-off.
  - Unvoiced plosives are light, with no extra breath. Voiced ones keep voicing through the closure, with a shadow
    vowel. Nasals and liquids are pitched extensions of the vowel.
  - Phrases are linked ("swee-tdreams").
  - The singer's coda timing (src/jazzsinger.cc: 70 ms a phone, at most 0.45 of the vowel) is the first thing to check
    against this.
- **Jazz:**
  - Behind or ahead of the beat by the tempo; swing eighths.
  - The off-beat accented and the on-beat ghosted; function words compressed, loaded words stretched; consonants as
    percussion.
  - Sinatra: long breaths, sneak breaths after a consonant, the vibrato only at a long ending, scoops from below,
    parlando.
- **Baroque:**
  - A straight tone, with the vibrato as an ornament.
  - Messa di voce, word painting, clean (glottal) articulation in runs.
  - Ornaments improvised on the da capo's return; A = 415 Hz (392 for French music).
- **Classical:** a narrow natural vibrato, appoggiaturas at phrase ends, short cadenzas at fermatas, and nothing
  heavy.
- **Romantic:**
  - Continuous vibrato.
  - Chiaroscuro: squillo near 2.8-3.2 kHz with a low larynx.
  - The covered top (voix sombrée), portamento, appoggio.
  - Lied and mélodie: less volume, more colour and diction.
- **Pop:**
  - Lead: a speech-level mix, breathy soft passages, fry onsets, cry, riffs, playing the microphone.
  - Backing: the lead's vowels and timbre, straight tone, cut-offs together within milliseconds, under the lead.
  - The compressor: an FET then an opto (2-4 dB then 3-6 dB of reduction), attack 15-40 ms to keep the consonants.
    Is the singer's chain in the pop room (band-room) one?
- **Rock and belting:**
  - A high closed quotient and a megaphone tract: F1 on 2f0, the pharynx narrow, the mouth wide.
  - The larynx a little high; twang.
  - Grit from the false folds over a clean note.
  - Closed vowels opened at the top (i toward ɪ, u toward ʊ).
- **Techniques:** messa di voce, falsetto, voix mixte, voix sombrée, twang, appoggio, sotto voce, yodel, overtone singing,
  vocal fry, false-fold distortion, subharmonic (kargyraa). Each is a path through the controls of section 3; several
  need a control that does not exist yet (the false folds, the epilarynx).
- **Scales and intervals:**
  - The pattern sets the test (5-note, octave arpeggio, 9-note, descending).
  - No scoop into a leap: land on the pitch. The vowel of the upper note is prepared on the lower one.
  - Descending leaps keep the support (they go flat otherwise).
  - The singer's practised intervals (src/singer_data.h) are where this lives.
- **Vowel unity:** one resonant space across i e a o u (the singer's formant lit on all five; spectrogram drill 2). A
  measure for the practice: the 2.5-3.2 kHz band's level across the vowels at one pitch and mark.
- **Languages** (src/lyrics.cc has German, English, Italian, Latin, French):
  - **German:** long closed and short open vowels; ü and ö (puhuja has Y and OE); the two schwas (-e [ə], -er [ɐ]: now
    "@ r"); ich-Laut [ç] and ach-Laut [x] (now both H); the r flipped before vowels and vocalic after long ones; a glottal
    onset before a word's initial vowel (not made now); final devoicing (made).
  - **French:** nasal vowels (missing in puhuja), the mute e sung on its note, liaison and enchaînement (not made),
    un-aspirated p t k.
  - **Italian:** doppie (the double consonant held), r tapped or rolled by place, open and closed e and o, vowels
    elided across words.
  - **Latin:** Italianate or Germanic by the composer (Bach, Haydn, Mozart, Brahms: Germanic), the rules given
    letter by letter.
  - **Russian, Hindi, Japanese, Mandarin:** for later; Mandarin's apical vowels and three sibilant rows would need
    new phonemes.
- **The aesthetics:** ease; spectral balance (the warmth and the ring); register unity; centred pitch and harmony-aware
  tuning (the singer tunes by what it hears: src/jazzsinger.cc `tune`); phrase direction; dynamic shading ("a focused,
  resonant pianissimo that carries just as reliably as a forte"); diction as music.
- **The harmonic tone:** flow phonation; formants on harmonics; the singer's formant cluster; vowel modification with
  pitch (aggiustamento); just intervals against the chord (the singer does this already); straight-tone calibration.
- **The spectrogram:**
  - narrowband 2048-4096 points for harmonics and wideband 256-512 for formants, linear 0-5 kHz, floor -60 to -70 dB;
  - the drills: the F2 sweep, the 2.8 kHz band across the vowels, the 2f0 stripe on an ascending scale, noise
    between the harmonics.

  These are the practice's pictures. A tool that draws them from a rendering would let the owner see what is
  practised.

## 7. Open questions for the owner

1. Which voices and styles first: the classical mezzo and baritone of the Lieder, or the lead singer of the band rooms
   (pop, jazz)?
2. The target steps (section 2.6): a fixed dB a mark, or the levels of a singer the owner has in mind?
3. Should the pp of the classical voice carry (closed, focused), and the pop pp breathe?

## 8. Sources

- [S1] Sundberg, Titze, Scherer, "Phonatory control in male singing: a study of the effects of subglottal pressure,
  fundamental frequency, and mode of phonation on the voice source", J. Voice 1993:
  https://iro.uiowa.edu/esploro/outputs/journalArticle/Phonatory-control-in-male-singing-A/9984719747402771
- [S2] Sundberg, ICPhS 1995, vol. 1: https://www.coli.uni-saarland.de/Phonetics/icphs/ICPhS1995/13_ICPhS_1995_Vol_1/p13.1_002.pdf
- [S3] Sundberg, "The singer's formant revisited", KTH STL-QPSR 1995: https://www.speech.kth.se/qpsr/1995/1995_36_2-3_083-096.pdf
- [S4] Henrich, d'Alessandro, Doval, Castellengo, "Glottal open quotient in singing", JASA 2005: https://hal.archives-ouvertes.fr/hal-00195256
- [S5] EGG handout, LMU Munich: https://www.phonetik.uni-muenchen.de/~hoole/kurse/handout_sommer/egg_demo/egg_demo.pdf
- [S6] Closed quotient at high intensity in trained singers (Korean J. Laryngology 2005): https://koreascience.kr/article/JAKO200509568614252.page
- [S7] Hunter, Švec, Titze, "Comparison of the produced and perceived voice range profiles in untrained and trained
  classical singers", J. Voice 2006: https://pmc.ncbi.nlm.nih.gov/articles/PMC4782147
- [S8] Loud and shouted speech, flattened tilt: https://newt.phys.unsw.edu.au/jw/reprints/shout.pdf
- [S9] Dynamic range of singers (45 dB pp-ff; choir singers 11-33 dB, Coleman 1994): https://pmc.ncbi.nlm.nih.gov/articles/PMC2763406

## The passaggio on the spectrogram (the owner's note, 2026-12-06)

The owner's note on reading the register change on a spectrogram is SingerRequirements.md 2.13a (PG1-PG5): its setup,
the four signatures of a break (the 2f0 crossover drop, the upper-harmonic blackout, the snow, the stair step) and
the three drills.

