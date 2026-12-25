# Double stops on one violin: what happens, and what the model does

The owner, 2026-12-05: "there is some 'critical bandwidth' thing going on with the bridge or the top plate that
stops it from just being the two audio signals summed together, and it sounds more earthy and more dissonant
when played on the same violin than summing two violins together ... I am guessing it is the bridge mostly
trying to vibrate with two pitches, and when those pitches are close to each other, the magic happens in
consequent resonances (or already in the bridge itself), and then the resonances are born differently in the
resonance chain that observes the bridge -- this is my personal theory, research this and make it right".

This document tests that theory against the literature and against the model, and says what was built.
Tags: **[measured]** a published measurement; **[read]** taken from the source's own text; **[2nd]** seen only
as cited by others; **[model]** measured on pajupilli; **[estimate]** my arithmetic or reasoning, no source.

## 1. The verdict, briefly

- **Right: one violin is not two violins summed, and the difference is physical. It is not only in the
  ear.** A dyad played on one violin radiates *combination tones*. These are peaks at h f1 + k f2, the
  harmonics of the dyad's greatest common divisor. Two violins 2.7 m apart do not produce them, and
  neither do the two notes recorded apart and summed. The two-violin and summed recordings do not
  differ from each other statistically [measured: Caselli et al. 2020].
- **Partly right: the probable seat of this nonlinearity is the bridge, the top or the post.** It is
  probably not the bow. The combination tones remained when the strings were driven
  electromagnetically (a preliminary test). A shaker's two tones on the body alone also made them
  [measured, preliminary: Caselli et al. 2020; Lohri et al. 2011]. Nobody has located it more exactly.
  "The bridge mostly trying to vibrate with two pitches" is a fair description of a *product* term in
  that structure: the radiated sound fits "sum + z · note1 × note2" to within noise [measured: Caselli].
- **Not supported: that it depends on the two pitches being close.** It is not a "critical bandwidth
  of the bridge". The combination tones appeared at every interval tried: fifth, fourth, major and
  minor third, major and minor sixth, whole tones. The bridge's own coupling between two strings acts
  over less than ~0.2-0.4 Hz. That is a fraction of a cent, far too narrow for any musical interval
  (§4).
- **Not supported: that "the resonances are born differently" downstream.** The bridge and body are
  linear to first order [read: Woodhouse 2014 review]. A linear chain treats a sum exactly as it treats
  each part. Two partials that fall in one body resonance beat in one violin exactly as their filtered
  sum would.
- **What the owner most likely hears as "more dissonant": the perceptual critical bandwidth**, acting
  on a sound that one body has made coherent:
  - both notes come through the *same* body response and directivity, so near-coincident partials
    reach every ear with nearly equal levels and beat at full depth;
  - two violins give those partials different levels and directions, so their beats are shallower
    and different at each ear;
  - the combination tones fall in the gaps between the notes' partials, adding lines within a
    critical band of existing ones.
- **What the owner most likely hears as "more earthy": those combination tones themselves.** They form
  the harmonic series of a low fundamental, the "fundamental combination tone". For a third D4 + F#4
  that is D2 (73 Hz), two octaves below the lower note. Its upper harmonics are radiated, though the
  73 Hz itself hardly is (it lies far below the violin's lowest radiating resonance). The ear hears the
  series as a low residue, the bass of the dyad.

## 2. One violin against two: the candidate mechanisms

| mechanism | in one violin's dyad | in two violins | evidence | in pajupilli |
|---|---|---|---|---|
| combination tones from a nonlinearity in the bridge, top or post | yes, ~35-50 dB under the strongest partial | no | measured (Caselli 2020, Lohri 2011) | built now: `PJ_DS_IMD` (§7) |
| one body response for both notes (same gain and phase for close partials) | yes | each note its own body: levels 4-5 dB apart per third-octave between violins, more per partial | measured spread (17 violins, Bass::vary's comment); consequence for beat depth: estimate | yes: one `Bass`; two violins: `vary()` gives each its own build |
| one place, one directivity | yes: both notes radiated from one point, the same pattern in each band | two sources, different patterns ("directional tone colour", Weinreich 1997) | measured directivity (Meyer 1972; Weinreich 1997) | yes: one instrument in the room; two players seated apart |
| one bow: one speed, one place, shared weight | yes | two bows | pedagogy (Galamian, Flesch) | yes: BowPlayer's shared bow (since 2026-12-03) |
| the hair's compliance between the two stick-slips | yes, small | no | hair figures measured (Guettler; Pitteroff & Woodhouse 1998); no double-stop measurement exists | yes, along the stroke (`shareBow`); across: built now, off (`PJ_DS_NORMAL`) |
| the bridge coupling the strings (mode locking, sympathy) | yes, a fraction of a cent wide | no | Weinreich 1977 (piano); model measured | yes: one bridge, every string driven by it |
| one hand: vibrato and intonation together, intervals tuned by ear | yes | two players, independent | pedagogy; Ternström 1993 on unison scatter | yes: `tunePure`, one vibrato |
| combination tones in the ear (Tartini's third tone) | yes | yes, equally (Tartini heard it with two players) | Plomp 1965; Caselli's reading of Tartini | not modelled: the listener's ear does it |

## 3. The shared bow

**What one bow on two strings is.** The hair is a ribbon of 140-200 horsehairs under ~60 N. Guettler
gives "typically 50 to 65 N before playing", 0.03 g a hair, a single hair's stiffness "about 0.2 N/mm"
at 650 mm, longitudinal waves ~2300 m/s and transverse waves ~90 m/s at 60 N [read: Guettler, *Some
physical properties of the modern violin bow*]. Tilted between two adjacent strings, the ribbon touches
both, ~11 mm apart along its length. The arm's level shares the weight between them [Galamian 1962;
Flesch]. Bowing-machine forces reach ~1-2 N, and the machine's force fluctuation was ~20 mN [measured:
Schoonderwaldt, Guettler & Askenfelt 2008, Acta Acustica 94, 604-622]. Pitteroff and Woodhouse showed
the hair's compliance shaping the slip at the contact [Pitteroff & Woodhouse 1998, Acustica 84, parts
I-III, as reported in Galluzzo's thesis]. That refuted Cremer's view that it hardly matters. Schumacher's
published hair impedance of 0.6 kg/s per hair was a misprint for 0.15 [read: Galluzzo 2003, thesis,
Cambridge].

**How the two stick-slips meet through the hair.**

- *Along the stroke*: each string's friction pushes the hair back. The other string feels that as its
  bowing speed changing. The ribbon's give at mid-hair is ~1-2 x 10^5 N/m, about 13-60 kg/s at a few
  hundred Hz. The friction's swing is a few tenths of a newton. So the other string's bow speed is
  modulated by ~1-3 % [estimate].
- *Across the stroke*: the short piece of hair between the two strings is a line under the hair's
  tension, a spring T / d ≈ 60 N / 11 mm ≈ 5.5 x 10^3 N/m [estimate from Guettler's tension]. A string
  rising into the hair takes more of the arm's weight, and its neighbour less. In the model the strings'
  motion across the stroke under the hair is ~6-7 µm rms. That moves ~0.02 N of a ~1 N bow force: a 2 %
  modulation of each string's friction by the other's motion [model, `PJ_DS_LOG`].

**Why this makes little sound.** The Helmholtz motion's amplitude is set by the bow's speed and place,
v_b / β, not by its force. Within the playable range the force only shapes the corner [Schelleng 1973;
Schoonderwaldt et al. 2008: the minimum force does not even depend on bow speed]. A 2 % swing of force
therefore hardly reaches the string's motion. A 1-3 % swing of speed reaches it only as a ripple. Measured
on the model with the across-stroke coupling on (§6), the combination-tone lines did not rise above the
run-to-run spread. The literature agrees: Caselli et al. found the combination tones with the bow
replaced by electromagnetic drive ("seems to be excluded"; preliminary).

**Locking.** No paper measures or simulates two strings bowed by one bow. Desvages' two-polarisation
model leaves several strings as further work [read: Desvages 2018, thesis, §6.3]. Galluzzo's thesis never
mentions double stops [read]. On the model, the bridge and the hair together pull two bowed notes into
step over less than ~0.2 Hz at the meeting partial [model: weaknesses.md 9, "Double stops and the bridge"].
Players tune their open strings by the beats of a bowed fifth, under 1 Hz [practice]. A lock several
cents wide would make that impossible, so the lock must be at least as narrow as that.

## 4. The shared bridge and body

**Linear.** Woodhouse's review: micro-scale damping is nonlinear, but "it is generally thought that the
macroscopic behaviour ... can be adequately approximated using linear theory". Bridge admittance measured
through a bowed glissando and through an impulse hammer differs only a little, and mostly by the forcing's
direction [read: Woodhouse, "The acoustics of the violin: a review", Rep. Prog. Phys. 77 (2014) 115901,
§2.3.2, §3.3.1]. To first order, then, one body passes a sum exactly as it would pass the two notes alone.
The owner's "resonances born differently" cannot come from a linear chain. A small nonlinearity is allowed
by these measurements, however: the combination tones in §5 are ~40 dB down, a 1 % effect no admittance
measurement would notice.

**The bridge and body, in numbers.**

- The bridge hill: a broad hump at 2-3 kHz. The first in-plane (rocking) bridge mode is typically ~3 kHz
  and the bouncing mode ~6 kHz [read: Woodhouse 2014, after Jansson; Woodhouse 2005, Acta Acustica 91,
  155-165].
- One violin's signature modes: CBR 436 Hz, B1- 454 Hz, B1+ 538 Hz [read: review, fig. 16]. A0 lies near
  ~290 Hz [2nd].
- Body-mode Q is ~25-50 [2nd: Gough 2016]: bandwidths f / Q of ~10-20 Hz at 500 Hz. The modal overlap
  exceeds 1 from ~1-2 kHz up [read: review].
- In the model: the violin's bridge sideways at 2.8 kHz, Q 2.9; up and down at 4.5 kHz, Q 6.7
  (weaknesses.md 9).

**Coupling through a common termination (Weinreich).** Two strings on one bridge are coupled modes. A
springy support lowers their frequency, a massy one raises it, and a resistive one damps without moving
it. For some bridge admittances the two frequencies attract and lock. Within the locking range, retuning
one string changes only the decay, not the pitch. For his mid-range piano parameters "there are no beats
unless the 'mistuning' is more than about 0.3 Hz"; below that comes one beat null and a beatless
aftersound. This is the two-stage decay [read: Weinreich, "The coupled motion of piano strings", Five
Lectures on the Acoustics of the Piano, 1990; the paper: Weinreich 1977, JASA 62, 1474-1484].

This *is* a "mechanical critical bandwidth": the coupling width, ~Z0 |Y| times the frequency. For a violin
it is Z0 ≈ 0.18-0.34 kg/s [measured: Schoonderwaldt 2008; Woodhouse 2014 uses 0.34] against the bridge's
admittance between the body's peaks. In the model that is ~0.003 at 880 Hz, a passive coupling of ~0.4 Hz.
On a bowed string it acts on one partial of the many that time the slip, so the lock is narrower still.

The coupling width is tenths of a hertz. Musical intervals, and the partials that meet in them, are many
hertz apart. A mistuned unison within a few tenths of a hertz is the only case where the bridge's
coupling width could matter. The partial that meets a resonance does not pull its neighbour into the
resonance's band either: a body mode 15 Hz wide filters two partials 10 Hz apart almost identically, and
each one passes as it would alone.

**Sympathetic strings.** The open strings ring along at every coincidence with a partial of either note.
Fletcher & Sanders heard their "after-ring" as the vibrato sweeps through a coincidence [read: Fletcher &
Sanders 1967, JASA 41, 1534-1544]. These are linear too. Two violins have eight sympathetic strings
instead of four, each set excited only by its own note. In the model every string is driven by the bridge
(`PJ_BASS_SYMP`).

## 5. Combination tones: in the air and in the ear

**In the air.** Caselli, Cecchi, Malacarne & Masetti recorded the same dyads three ways [read: "Analysis of
violin combination tones and their contribution to Tartini's third tone", Savart Journal, 10 Oct 2020,
article 29]:

- one player on one violin;
- two players 2.7 m apart, one note each;
- the two notes recorded apart and summed electronically.

Their 2 s FFTs at 192 kHz showed the following.

- *Single-player dyads* had extra peaks at h f1 + k f2. These are multiples of f1 / n for f2 = f1 m / n:
  the harmonics of the "fundamental combination tone". The peaks appeared at every interval tried: C5-G5,
  C5-F5, C5-E5, C#5-E5, E5-C#6, E5-C6, G5-A5, A5-B5.
- *Two players and the summed notes* had none, and did not differ from each other statistically
  (ANOVA, Tukey).
- *Level*: in their fig. 2 (C5 + G5), read off the figure [estimate], the combination tones stand ~35-50
  dB under the strongest peak and ~20-25 dB over the summed recording's spectrum at those frequencies.
- *Model*: "sum + z · note1 × note2" (z = 1/2 on their 24-bit normalised signals) reproduced the
  single-player spectra within the noise.
- *The bow*: excluded, preliminarily, by electromagnetically driven strings. They point at the bridge or
  the top plate.

Lohri, Carral & Chatziioannou drove a violin body with a shaker at 440 + 704 Hz and found "a similar
distribution of combination tones" [read: "Combination tones in violins", Archives of Acoustics 36 (2011),
727-740]. That suggests a nonlinear body, but the shaker and its mount could contribute, as they say. A
combination tone clearly heard in a recording was "significantly weaker when isolated". They conclude
that in most cases the ear's own distortion dominates what is heard as a third tone.

**In the ear.** Tartini heard the third tone equally with two players [Caselli's reading of Tartini 1754].
So the classical third tone is mostly the ear's own: the cochlea's f2 - f1, 2 f1 - f2 and 3 f1 - 2 f2
[2nd: Plomp 1965, JASA 37, 1110-1123; Goldstein 1967, JASA 41, 676].

The player's left ear is a few centimetres from the f-holes, where the level is high [estimate: ~90-100 dB
SPL]. It hears its own third tones strongly, and so does any listener at a loud enough level. Those need no
modelling: the listener's ear makes them from whatever is played.

**Earthy.** A third's combination tones lie at multiples of f1 / 4, two octaves under the lower note. They
fill the spectrum between the notes' partials with a harmonic series on that low fundamental.

## 6. "Critical bandwidth": which one

| | width | what it does in a double stop |
|---|---|---|
| perceptual (ERB, Glasberg & Moore 1990: 24.7 (4.37 f/kHz + 1)) | 57 Hz at 300 Hz, 72 Hz at 440, 133 Hz at 1 kHz, 241 Hz at 2 kHz | two partials closer than ~1 ERB are heard as one fluctuating tone: beats below ~15 Hz, roughness above, the most at about 1/4 of a critical band (Plomp & Levelt 1965, JASA 38, 548-560); gone past ~1 band |
| a body mode's bandwidth (f / Q, Q 25-50) | ~10-20 Hz at 500 Hz | two partials inside it come out at the same level and phase relation as they went in: on one violin the same for both notes |
| the bridge hill's | ~1 kHz around 2-3 kHz | the same, broadly |
| the strings' coupling through the bridge (Weinreich) | ~0.2-0.4 Hz | locking, two-stage decay: only for near-unisons |

The one the owner hears is the perceptual one. The mechanical bandwidths do not *create* dissonance. They
decide whether two close partials keep their relation on the way out, and on one violin they do:

- **Beat depth.** Two partials of amplitudes a ≥ b beat with depth b / a: (a - b) to (a + b). At equal
  levels the beat is complete, falling to zero. On one violin, two partials a few hertz apart share every
  body and bridge gain to within a fraction of a dB [estimate], at every listening direction, so they keep
  the levels the strings gave them. Two violins differ by 4-5 dB per third-octave, standard deviation
  [measured, 17 violins, Bass::vary's source], and by more for single partials, plus the directivity's
  rapid changes [read: Woodhouse 2014 §4; Weinreich 1997]. At 6 dB apart the depth is 0.5; at 10 dB, 0.32.
- **Two ears.** One source reaches both ears with the same beat pattern, delayed and filtered. Two sources
  give each ear its own mixture, so the beats' depth and phase differ between the ears. The evidence on
  whether dichotic presentation lowers roughness is thin and mixed. An unreviewed preprint reports that it
  "considerably reduced roughness"; other work holds that dissonance persists dichotically
  [2nd: OSF 10.31234/osf.io/52bej; Feeney 1997]. Binaural beats exist only below ~35 Hz difference and
  ~1 kHz [2nd: Licklider et al. 1950]. So: probable, unquantified.
- **One hand.** One player's two notes share the vibrato's phase and rate, the bow's swells and the
  intonation by ear (pure). Two players' are independent. Unison scatter of several cents is heard as
  ensemble smoothness, with 0-5 c preferred and 14 c tolerated in choirs [2nd: Ternström 1993]. Two
  players' independent vibratos smear the beats into a chorus. One player's pure third beats slowly or not
  at all, but its combination tones are stable and harmonic.

## 7. Intonation in double stops

Players tune double stops by their beats. Thirds and sixths go pure, the upper note of a major third ~14 c
under tempered. Pedagogy is unanimous [Benjamin 2019, thesis, Huddersfield: tuning recipes such as the
pure sixth 5/3; Galamian; Flesch]. I found no measurement of violinists' double-stop intervals. Loosen
1993 measured melodic playing, between Pythagorean and tempered [2nd: JASA 93, 525-539]. Fletcher and
Sanders found that a vibrato moves all of a tone's harmonics alike in cents [read: 1967]. One hand's two
fingers rock together, but nobody has measured that.

pajupilli: `BowPlayer::tunePure` (`PJ_DS_PURE`, since 2026-12-05) tunes the loudest meeting partials by ear,
weighted by the bridge's passing them. It went 80-90 % of the way to the ratio, and the ear that keeps a single
note in tune was off, so loud low pairs sat 10-33 c from theirs.

Since 2026-12-25 (`PJ_DS_INTONE`, 1; 0: as before) "in tune" is a ratio of whole numbers, not a place in equal
temperament (the owner's correction):

- Two stopped strings: 6:5, 5:4, 4:3, 3:2, 8:5, 5:3 or 2:1 in full. Both notes are compared with what else is
  sounding (`bandPull`) and the pair moves as one, by at most 15 c, so its own ratio stays.
- Nothing else sounding: a note already held stays; a pair begun together stands where one of its notes makes a
  fifth, fourth or octave with an open string.
- Seconds, sevenths and tritones: no ratio between the two; each note goes by the orchestra or the open strings.
- One string open: the finger follows it.
- The orchestra is told where each string of the pair really is (`Ensemble::keyCents`), and tunes to that.

Measured over 21 pairs without vibrato, from the ratio: mean 1.1 c, largest 5.2 c (before: 3.9 and 33.2). Over 58
with vibrato: median 2.4 c at the first hearing, 0.6 c once settled. Very loud low pairs may still begin 10-25 c
off for half a second. In the ratio the upper note is 0.6-1.8 dB softer than before (violin 62+66, cello 43+52,
velocity 90). Contrabass and section seats are as they were.

## 8. The model

**Already there, and right** (src/bass.cc `stepStrings`):

- all four strings pull on one bridge top, whose motion drives every string's modes every sub-step;
- one body, driven by the feet's forces once a sample, its motion fed back to the bridge;
- a double stop's strings share the hair along the stroke (`shareBow`; the cello's elastic hair);
- BowPlayer gives them one bow speed, one place, the arm's shared weight and its wandering tilt, one
  vibrato, and `tunePure`.

The earlier measurement found the passive coupling's locking under ~0.2 Hz (weaknesses.md 9). That stands,
and agrees with §4.

**Missing: the combination tones.** On today's model one violin's dyad and the two notes rendered alone
(each retuned to the dyad's pitch) and summed showed almost the same spectrum. The product lines' mean
prominence over the noise was 3-6 dB in both. That is the opposite of Caselli's finding.

**Built** (2026-12-05; src/bass.cc, src/bass.h, src/bassinst.cc):

- **`PJ_DS_IMD` (1, on): the bridge's feet meet the two strings.** `Bass::dsFeet`.
  - *Where*: each foot's contact with the top is pressed by half the strings' down-bearing: Σ T (sin
    10.3 ° + sin 15 °) / 2, ~40 N a foot on the violin. A contact stiffening under load (a Hertzian give
    grows as F^(2/3)) adds a part in the square of the foot's dynamic force: (κ / F0) ΔF².
  - *Only products*: a string's own square was in its measured single-note sound all along, so only the
    products of different strings are added, 2 (κ / F0) Σ ΔF_i ΔF_j. This is the same reasoning as the
    hair's (`shareBow`).
  - *Each string's share of the feet*: its pull through a copy of the bridge top on its legs (the
    bridge's own resonances filtering it as they filter the real pull), tilted by its notch. Only the
    strings being bowed take part.
  - *κ = 1*: fitted to Caselli's level. A Hertzian contact carrying all of the foot's give would be κ =
    1/6 [estimate], so this stands for the body's nonlinearity lumped at the feet. Where it really lives
    is not known.
  - *A quadratic*: at pp the products fall twice as fast as the notes.
  - *Only the vibrations meet* (fixed later on 2026-12-05): each string's slow load on each foot (the bow's mean
    push, under ~2 Hz, `PJ_DS_IMD_SLOW` 0.08 s) is taken away before the products. Kept, it multiplied the other
    string's partials as a steady factor: a gain, not a combination tone (the violin's D4 under F#4 +0.3 dB at
    κ = 1, +1.1 dB at κ = 4, its frequency unmoved). Now +0.0 at any κ; the difference tone is kept.
  - *Heard* (2026-12-05): κ = 1 "starting to have a bit of double stops feel"; κ = 2 and 4 "did not produce the
    sound I am after". More combination-tone level is not what the owner misses: κ stays 1, and section 11 looks
    at the slip.
- **`PJ_DS_PLANE` (0, off): the bow's plane across a double stop.** The hair lies on both strings, so each
  is bowed along their crown's chord, half the crown's angle (~7.5 ° on the violin) off its own stroke,
  rolled there in ~15 ms. It is geometrically certain. It moved the two notes' balance by 2-5 dB (e.g.
  D4 + D5: -2.7 / -5.4 dB; G3 + G4: +2.9 / +2.6) and added no combination tone. Off until heard: the
  bowing levels (`PJ_ARCO_EVEN`) were set by ear for the old directions.
- **`PJ_DS_NORMAL` (0, off): the normal force shared through the hair across the stroke.** The spring T / d
  between the strings' places under the hair; each string's friction follows its share of the weight, and
  the push acts on the strings; the slow part (under 5 Hz) is the arm's own balance and is taken away. It
  modulated the friction ~2 % rms and made no combination tone above the spread. Its push across the
  stroke changed some notes' regime: D4 + F#4's F#4 came out 11-14 dB over itself alone, on both seeds
  tried, even at 0.25 x. Nothing measured supports that. Off.
- **`PJ_DS_DETUNE` (tests, 0)**: cents added to a double stop's upper note, to measure mistuned intervals.
  **`PJ_DS_LOG`** (tests): the normal force's swing.

A single note on the violin, viola, cello, contrabass and fiddle is bit for bit as before. So is a double
stop with `PJ_DS_IMD=0`. Both were checked against a build of the same tree with these changes taken out.

**Measured** (violin, -seq, v85, no vibrato or tremor; 0.8-2.3 s; "sum" = the two notes rendered alone, each
retuned to the dyad's pitch, summed):

| interval | strongest product, dB under the strongest partial: today / new / sum | product lines over the noise, mean / max dB: today / new / sum | roughness proxy: today / new / sum |
|---|---|---|---|
| third F#4 + A#4 | -40 / -34 / -47 | 5.6 / 18.2 · 10.3 / 24.6 · 3.2 / 8.7 | 0.229 / 0.230 / 0.236 |
| third B4 + D#5 | -54 / -35 / -48 | 2.6 / 13.3 · 11.4 / 28.4 · 3.9 / 8.5 | 0.183 / 0.186 / 0.189 |
| sixth F4 + D5 | -46 / -43 / -50 | 6.4 / 16.0 · 12.1 / 25.4 · 3.8 / 8.6 | 0.175 / 0.175 / 0.177 |
| fifth E4 + B4 | -60 / -50 / -61 | 4.7 / 8.1 · 14.2 / 16.8 · 0.2 / 2.8 | 0.200 / 0.201 / 0.204 |
| fifth E4 + B4, +4 c | -55 / -51 / -58 | 4.2 / 12.9 · 9.2 / 19.1 · 2.0 / 5.5 | 0.194 / 0.194 / 0.198 |

The products a fifth's lines name are its octave-below series: 827 Hz is 2.5 x E4, 1157 Hz 3.5 x E4. The
third B4 + D#5's strongest line, 373 Hz, is 3 x (f2 - f1), on its D#3 series. The roughness proxy is
gammatone bands 1 ERB apart, each band's envelope fluctuation at 15-300 Hz over its mean, weighted by
level. It does not move: the combination tones are 35+ dB down.

For the octaves G3 + G4 (+4 c) and D4 + D5 (-3 c), every product falls on a partial. Their beat depth at
the meeting partial was within the run-to-run spread, today against new. The difference tone f2 - f1 of a
third (92 Hz for F#4 + A#4) lies far under the body's lowest radiating mode and stays at about -66 dB, in
the ear's province (§5).

**One violin against two violins in the room** (-play, a phrase of the dyads, stereo, the band room; two
violins = `PJ_SOLO_STRINGS=few`, two players with their own builds, places, vibratos and intonation):

- The roughness proxy per ear differed by interval and in no consistent direction. Two violins were lower
  in the thirds A4 + C#5 (0.25/0.28 against 0.23/0.25), the sixth E4 + C#5 (0.27 against 0.21) and the
  minor third B4 + D5 (0.33 against 0.29). They were higher in the sixth F#4 + D5, the fifth D4 + A4 and
  the octave G3 + G4.
- The two ears' envelope fluctuations were uncorrelated in all three (|r| < 0.2): the room's reverberation
  decorrelates them.

The coherence argument of §6 is real but needs a drier listening position to show. In the model the two
violins' differences are their intonation (not tuned to each other pure), vibratos and placement.

## 9. Open

- Where exactly the violin's nonlinearity lives (the feet, the post, the top's arching), and how it grows
  with level. A measurement: a dyad at pp, mf and ff on one violin, and the body alone shaken with two
  tones at those forces. Caselli's levels came from a figure, not a table; their variation between
  players and violins ("varied considerably") is not quantified.
- The cello, viola and bass take κ = 1 unmeasured. Lohri et al. found combination tones on the viola and
  cello too, without levels.
- Pizzicato double stops are not given the products (bowed strings only).
- The two switched-off mechanisms (`PJ_DS_PLANE`, `PJ_DS_NORMAL`) wait for the owner's ear. The plane is
  certain geometry, and would want the bowing levels re-heard with it.
- The pizzicato and the open strings ringing along stay linear.

## 10. Listening

`listen/1205/dstops2/`, 48 kHz stereo, -play on one MIDI phrase of dyads, mf, ~2.25 s each:

| file | what it is |
|---|---|
| violin-doublestops-today.wav | one violin, double stops, as before (`PJ_DS_IMD=0`) |
| violin-doublestops-new.wav | one violin, double stops, with the feet's products (default) |
| violin-two-violins.wav | the same notes on two violins, one note each (`PJ_SOLO_STRINGS=few`) |

The seconds of each dyad (the director's ritardando stretches the last):

| s | dyad |
|---|---|
| 0.2-2.4 | third D4 + F#4 |
| 2.4-4.6 | third A4 + C#5 |
| 4.6-6.8 | sixth F#4 + D5 |
| 6.8-9.1 | sixth E4 + C#5 |
| 9.1-11.4 | fifth D4 + A4 (open A) |
| 11.4-13.7 | fifth E4 + B4 |
| 13.7-16.0 | octave G3 + G4 (open G) |
| 16.0-18.1 | octave D4 + D5 |
| 18.1-20.6 | minor third B4 + D5 |
| 20.6-24 | sixth A4 + F#5 |

What to listen for: in today's against new, a faint low "floor" under the thirds and sixths, the dyad's
bass (the D2 under D4 + F#4). Between one violin and two, the notes fuse on one violin; on two they spread
in space and pitch.

## 11. The slip coupled through the bridge

The owner, 2026-12-05: "perhaps the other string affect the 'slip' on the other string through the bridge, and this
creates the interesting double stop sound?" The physics: in Helmholtz motion the string lets go of the hair when the
returning corner reaches the bow, and that moment is sensitive to small disturbances there. The bridge moves under
both strings, so string B's pull moves A's termination; the wave it launches reaches A's bow and shifts A's release.
That is a phase modulation of A at B's partials, through the friction's strong nonlinearity: sidebands at
f1 ± k f2, combination tones, and some shared roughness, even with a linear bridge and body.

**Literature.** I found no study of one string's slip timed by another string through the bridge. (Searched for
double stops, two strings, slip timing and bridge coupling; the related work treats one string.) What is near it
(recalled, not re-read today):

- McIntyre, Schumacher and Woodhouse, "Aperiodicity in bowed-string motion" (Acustica 49, 1981): the period-to-period
  jitter of one bowed string, its causes in the friction and the reflections, and how precisely the bridge force
  times the transitions. One string.
- The wolf note (Raman; Schelleng, "The violin as a circuit", JASA 35, 1963; Woodhouse, "On the playability of
  violins", Acustica 78, 1993): string and body coupled through the bridge strongly enough to break the Helmholtz
  motion. It proves the path exists. It needs a body resonance's admittance, ~10 x the bridge's between resonances,
  and a string's own partial on it.
- Galluzzo's thesis ("On the playability of stringed instruments", Cambridge, 2003): Helmholtz motion breaking into
  double slipping, near the minimum bow force. One string.
- The "anomalous low frequencies" (Hanson, Schneider and Halgedahl 1994; Guettler 1994): subharmonic periods at high
  bow force. One string, the bow's own mechanism.
- Caselli et al. 2020: the combination tones stayed when the strings were driven electromagnetically, without a bow
  (a preliminary test). So at least part of them is not a bow-slip effect. The two mechanisms can coexist; this one is
  judged by its size.

**In the model: the path is there.** All four strings pull on one bridge top, and its acceleration drives every
string's modes every sub-step (the moving frame, `bridgeIn`), and at the bow the frame's motion is added to the
string's velocity under the hair (`bowBr`). So B's waves reach A's bow. The bridge top's admittance sideways (the
bowing direction), as a string sees it, body and the other strings included (`PJ_BRIDGE_PROBE`, a 1e-6 N s push):

| band | violin m/(N s) | viola | cello |
|---|---|---|---|
| 200-400 Hz | 0.018 (peaks 0.07) | 0.037 (0.20) | 0.014 (0.12) |
| 400-700 Hz | 0.030 (0.20) | 0.022 (0.11) | 0.015 (0.17) |
| 700-1000 Hz | 0.027 (0.09) | 0.043 (0.15) | 0.025 (0.07) |
| 1-2 kHz | 0.053 (0.14) | 0.063 (0.10) | 0.016 (0.03) |
| 2-3 kHz | 0.07 (0.10): the hill | 0.067 (0.09) | 0.008 |
| 4-6 kHz | 0.040 | 0.025 | 0.004 |

(geometric means of |Y|, the band's peak in brackets). The violin's is of the order of the published curves (the
hill at 2-3 kHz near -20 dB re 1 m/(N s), the signature modes' peaks some 0.1-0.3 [recalled: Woodhouse 2014 review;
Jansson]), so the coupling is neither missing nor much too weak.

**Measured: the release instants** (`PJ_SLIP_LOG`: each release, interpolated within the step where the grip's
margin crossed; violin, v80, no vibrato or tremor, tempered, 0.5-1.4 s; jitter = rms of the period-to-period
change about a smooth line; "PM" = the release times' modulation fitted at the other note's frequency, against a
control frequency 1.37 x it):

- With the rosin's flicker (default): jitter ~5-6 us together and alone alike (A4 + C#5: 5.4 / 4.9 us; alone 5.1 /
  5.1). PM at the other note 0.3-0.9 us, the control frequencies 0.2-3 us: nothing over the noise.
- Without it (`PJ_BOW_NOISE=0`), to see the bridge alone: alone 0.1-1.0 us, together 0.5-1.1 us; PM at the other
  note 0.13-0.21 us, the control 0.1-0.18 us. A slight rise, at the floor.
- Every string kept one release a period (`PJ_SLIP_PROBE`: 1.00 slips a period together and alone): clean corners,
  no early or late releases, no double slips. Each string's bow force together is near its force alone (A4 under
  C#5 0.75 N, alone 0.69; C#5 0.48, alone 0.42), inside Schelleng's window; one bow speed.
- Arithmetic [estimate]: B's pull at its partials, ~0.3 N, moves the bridge |Y| F ~ 6-27 mm/s; reflected into A
  that changes the force on the hair by ~2 Z0 v ~ 2-9 mN; the arriving corner raises it ~0.5 N in ~20 us; the release
  moves 0.1-0.4 us. A phase modulation of 2 pi f dt ~ 5e-4 .. 1e-3 rad: sidebands 60-70 dB under the partial,
  20-30 dB under Caselli's combination tones. The model agrees with the arithmetic.

So at a real bridge's admittance the slip modulation is physical and inaudible. It would need ~30 x the admittance
(a wolf) or a string bowed at the edge of its force window, where a ripple rather than the corner lets it go.

**Strengthened, for the ear** (`PJ_DS_SLIPK`, K, 1: as the bridge gives it). Each bowed string's termination (its
modes' frame and the bow point) feels the other bowed strings' push K times: the extra (K - 1) x their accelerations
through the copies of the bridge top on its legs (`dsFeet`'s, feet held: the bridge hill's share, not the body's).
A single note bit for bit. Measured (`PJ_DS_IMD=0`): K = 3 left the PM at the other note at ~0.2 us and raised the
jitter 2-3 x (0.9 -> 2.5 us); the combination tones rose 2-6 dB (strongest product -38.6 / -44.6 / -40.5 / -54.3 ->
-36.6 / -40.2 / -38.0 / -48.0 dB for F#4 + A#4, B4 + D#5, F4 + D5, E4 + B4), mostly at the hill (2.8 kHz); the
roughness proxy unchanged. K = 5 runs away (B4 + D#5 and E4 + B4 jump in pitch, the roughness x 25), and in the phrase
K = 2.5 and 3 burst +10 dB at the thirds: the two strings and the bridge copies form a loop whose gain passes 1
near K 2.3. Usable only to ~2, where it is hardly distinguishable from today.

**The force regime** (an existing knob, for comparison): with the arm's balance between the strings at +-50 %
(`PJ_DS_BALANCE=0.5`, default 0.12), one string of each dyad near its minimum force, the periods' irregularity
(median |change| over the period) rose from 0.5 % to 0.7-1.4 % in the phrase; K = 2 added nothing to that. This
is the direction the literature points to for an irregular, "earthy" stroke: in a real double stop the arm cannot
set each string's force at its optimum, and a string near its minimum force is the one whose release the other
string's waves can move. In the model the player gives each string its own pressure (`bowForce`) x a 12 % balance.

**Verdict.** The slip coupling through the bridge is real and is in the model at the right strength; it moves the
releases ~0.2 us and makes no audible sideband (~-65 dB), so it does not carry the double-stop character. It cannot
let κ come down: at its stable strengths it adds less than κ = 0.5 would. `PJ_DS_SLIPK` stays 1 (a listening knob);
`PJ_DS_IMD` stays 1. Open, and more promising for "earthy, more dissonant": one arm's weight on two strings (the force
of each not set at its own optimum, one string often near its minimum, its releases then loose), one rosin flicker
and one stick's vibration shared by both strings (in the model each string's flicker is its own), and the coherent
beats of section 6.

**Listening** (`listen/1205/dstops3/`, the same phrase as section 10, 48 kHz stereo; seconds as there):

| file | what it is |
|---|---|
| violin-ds-today-imd1.wav | today's default: one violin, κ = 1 |
| violin-ds-slipk1.5.wav | the slip coupling 1.5 x the bridge's, κ = 1 |
| violin-ds-slipk2.wav | the slip coupling 2 x (the stable limit), κ = 1 |
| violin-ds-arm-balance50.wav | κ = 1, K = 1, the arm's balance +-50 %: one string of each dyad lighter |
| violin-ds-two-violins.wav | reference: the lower and the upper line rendered alone and summed, level matched |

## 12. What K = 2 changes, the hair between the strings, one rosin, the tailpiece

The owner, 2026-12-05, on `listen/1205/dstops3/`: "violin-ds-slipk2.wav seems best, but it is not great yet -- perhaps
it can be improved somehow"; then "the slippage forces also progresses with elasticity through the hair, not just more
solidly through the bridge", and "I think modeling the hair will make the sound right".

**What K = 2 does that K = 1 does not** [model]:

- *Why it runs away.* Each bowed string's termination is the real bridge (all strings on one top: admittance matrix Y
  [[1, 1], [1, 1]], Y the top's) plus (K - 1) x the others' push through the bridge-top copies: Y [[1, K], [K, 1]]. Its
  eigenvalues are Y (1 + K), the strings moving together, and Y (1 - K), against each other. For K > 1 the second is
  a negative resistance: the bridge feeds the strings' antiphase motion instead of damping it, most where Y is large
  (the hill, 2-3 kHz). The strings' own losses hold it until K ~ 2.3. The threshold is the same at twice the
  oversampling (`PJ_VIOLIN_OS=4`: the phrase's A4 + C#5 bursts +10-12 dB at K = 2.5 at both rates), so it is not
  the step or the one-step delay of the push. It is the knob itself: K > 1 is not passive. K = 1 is the physical
  value. With one shared bridge point the cross admittance is already as large as the self admittance, the most a
  passive bridge can give. More coupling would need a more mobile bridge for both notes, which also changes each note
  alone.
- *Is the bridge too stiff?* No. Woodhouse's measured corner-to-corner admittance in the bowing direction (2014
  review, Fig. 1, read off the plot): the signature modes' peaks -16 to -20 dB re 1 m/(N s) (0.10-0.16), the hill's
  peaks -14 to -17 dB on a trend near -25 dB (~0.06), the troughs -45 to -49 dB. The model's (§11) is 0.07-0.2 at
  the peaks and 0.07 over the hill.
- *Heard as what.* In the phrase, K = 2 against K = 1: +0.24 dB overall at the same peak; the noise between the
  partials 0.3-0.6 dB *lower* on average (A4 + F#5 2-4 dB cleaner); each dyad's band balance within +-1-2 dB.
  Dry, without vibrato, over six dyads: the jitter of the releases 1.41 -> 1.65 us without the rosin's flicker (9.6 ->
  10.0 us with it); the partials' level fluctuation 2.06 -> 2.19 dB; the noise between partials under 1 kHz +0.7 dB.
  The strongest product line moved within the run-to-run spread. So K = 2 is a slightly louder, slightly less damped
  antiphase motion near the hill, a near-instability on a few dyads (A4 + C#5, D4 + D5, A4 + F#5: the ones that burst
  at 2.5). Nothing in it is large. It may be partly a different draw of the same sound.

**Built, all off by default** (src/bass.cc, src/bass.h). A single note on the violin, viola, cello and bass, and the
phrase's double stops, are bit for bit as before with every knob at its default. A single violin note is unchanged
even with `PJ_DS_HAIR` and `PJ_DS_FLICKER` on.

- **`PJ_DS_HAIR`: the hair between the two contacts** (`Bass::dsHairModes`; the number of hairs touching both strings,
  0 off). The strings touch the same hairs, their spacing (`PJ_DS_HAIR_GAP`, the notches', 11 mm on the violin) apart
  along them. The highest string is nearest the frog, since the right hand is on the E side. The hairs are one
  longitudinal line from the frog (the hand holds it) to the head. The head sits on the stick's give along the hair,
  `PJ_DS_HAIR_STICK` 6e4 N/m: Guettler's head pulled back ~1 mm by 60 N of tightening [read]. Its modes are sin(kx)
  with tan(kL) = -EA k / k_stick: 1.0-1.4 kHz and up. Each bowed string's friction pushes the line at its own place,
  and each string slides against the hair's speed at its own place. Its own give is taken at once in the friction's
  solve, as the elastic bow's is. The other string's slip therefore arrives as a velocity kick through a compliant
  path. This replaces the double stop's lumped shared spring (`shareBow`) while on. The rigid bow only (violin, viola,
  bass); the cello's elastic bow keeps its one contact. Figures:
  - hair d 0.2 mm, E 4.5 GPa, 1350 kg/m3, so c ~ 1.8 km/s;
  - Askenfelt via Ablitzer et al. 2012 [read]: 160-190 hairs, d 0.2 +- 0.05 mm, E 4-7 GPa, the ribbon 30 N/mm at
    60 N over 650 mm, i.e. EA ~ 2e4 N;
  - Guettler [read]: 140-200 hairs, one hair 0.2 N/mm at 650 mm, longitudinal waves ~2300 m/s;
  - losses Q 10 (`PJ_DS_HAIR_Q`), an estimate: no loss factor of the hair itself was found.
  - Soft, medium and stiff are 60, 110 and 175 hairs. 175 is the flat ribbon (EA 2.5e4 N, Askenfelt's); fewer stand
    for the stick tilted, only the edge's hairs on the strings.
- **`PJ_DS_FLICKER`: one rosin** (0 each string its own flicker, as before; r: sqrt(1 - r^2) own + r shared, the
  variance kept). The shared draw comes from the instrument's own `rng_`, one stream per instrument, and only while
  two strings are bowed. Physically the rosin's grip is local to each contact. The shared part of a double stop's
  irregularity is the hair's and the stick's motion, which `PJ_DS_HAIR` now models. So this is a stand-in, for the
  ear.
- **`PJ_TAIL_ROCK`: the tailpiece rocking about its long axis** (Hz, 0 off; `PJ_TAIL_ROCK_Q` 60). Each string's end
  moves by its place across times the angle. The moment of inertia is the tailpiece's mass x (4 spacings)^2 / 12.
  Stough's violin tailpiece modes [via Łapiński et al. 2024, Table 1]: swing 100-160 Hz (Q 50-80), swing under
  180-230 Hz, rotations about the horizontal and vertical axes 300-800 Hz (Q 34-110). The cello's are in Fouilhé et
  al. 2011 [read]: windscreen-wiper swing 46-55 Hz, "bat" 58-65 Hz, torsions ~265 and 827-857 Hz.
  - *Measured* at 500 Hz, Q 60 (and at 300 Hz, Q 35) on a third: the output moved by 2e-5 of 0.08, -72 dB. Every
    double-stop measure was unchanged to the last digit. The strings reach the tailpiece only through their stiff
    6-mode afterlengths, and its rocking hardly moves them back.
  - *Tension modulation through it* [estimate]: a bowed string's tension swings ~0.01 N at 2f. Through the anchors'
    yaw and the other string's EA/L that is ~1.5e-3 N, Δf/f ~ 1.5e-5, a modulation index ~1e-5: sidebands near
    -100 dB, -75 dB on a Q 20 resonance.
  - Not a path the owner can hear. No render.

**Measured** (violin, -seq v80, six dyads D4+F#4 A4+C#5 F#4+D5 E4+B4 B4+D5 G3+G4, no vibrato or tremor, 0.8-2.3 s):

| | noise between partials, dB re total (0.1-1k / 1-2k / 2-4k / 4-8k) | partials' fluctuation dB | attack's noise dB | jitter us (no flicker) |
|---|---|---|---|---|
| K 1 (today) | -25.9 -21.6 -23.1 -36.7 | 2.06 | -17.6 | 1.41 |
| K 2 | -25.2 -21.8 -23.2 -36.7 | 2.19 | -18.1 | 1.65 |
| hair 60 | -25.2 -21.8 -22.8 -36.2 | 2.00 | -16.6 | 1.38 |
| hair 110 | -25.0 -22.0 -23.4 -36.9 | 2.02 | -17.4 | 1.36 |
| hair 175 | -24.9 -21.5 -23.1 -36.6 | 1.94 | -16.7 | 1.37 |
| hair 60 + K 2 | -25.6 -20.9 -22.8 -35.8 | 2.27 | -17.6 | 1.66 |
| one rosin 0.7 | -25.5 -23.3 -25.2 -38.1 | 2.15 | -16.3 | - |
| arm balance 0.3 | -24.8 -21.6 -23.8 -36.6 | 1.95 | -16.6 | - |

- The hair's speed at the contacts is 5-7 mm/s rms against a bow speed of 280-330 mm/s (`PJ_DS_HAIR_LOG`, 110
  hairs): ~2 %. Against the string's admittance at the bow (~2 m/(N s)) that is ~3 mN on the grip. It is of the
  bridge path's order (§11, 2-9 mN) and moves the releases by tenths of a microsecond.
- The hair makes the attacks ~1 dB noisier (the start's slips kick each other) and adds ~0.5-1 dB of noise between
  partials. The combination tones stay within the spread. The physical hair is a real path, as weak as the bridge's.
- One rosin makes the noise between partials 1.7-2 dB *lower* above 1 kHz: the two strings' flickers partly cancel
  in the bridge's sum.

**Listening** (`listen/1205/dstops4/`, the phrase of §10, 48 kHz stereo, -play; the seconds as there):

| file | knobs |
|---|---|
| violin-ds-slipk2.wav | `PJ_DS_SLIPK=2` (reference, the file heard best) |
| violin-ds-hair-soft60.wav | `PJ_DS_HAIR=60` |
| violin-ds-hair-medium110.wav | `PJ_DS_HAIR=110` |
| violin-ds-hair-stiff175.wav | `PJ_DS_HAIR=175` |
| violin-ds-slipk2-hair-soft60.wav | `PJ_DS_SLIPK=2 PJ_DS_HAIR=60` |
| violin-ds-slipk2-hair-medium110.wav | `PJ_DS_SLIPK=2 PJ_DS_HAIR=110` |
| violin-ds-slipk2-hair-stiff175.wav | `PJ_DS_SLIPK=2 PJ_DS_HAIR=175` |
| violin-ds-slipk2-one-rosin.wav | `PJ_DS_SLIPK=2 PJ_DS_FLICKER=0.7` |
| violin-ds-slipk2-arm-balance30.wav | `PJ_DS_SLIPK=2 PJ_DS_BALANCE=0.3` |
| violin-ds-best-guess.wav | `PJ_DS_SLIPK=2 PJ_DS_HAIR=110 PJ_DS_FLICKER=0.5 PJ_DS_BALANCE=0.25` |

**Open.** Pitteroff & Woodhouse's contact compliance (the hairs' shear and the rosin layer, in series at each
contact) was not read and is not modelled. The hair's own loss is unmeasured. If the owner hears the hair, the
cello's elastic bow could take the two places too.

## 13. The hair and bow in tension: who pulls whom

The owner, 2026-12-06, on `listen/1205/dstops4/`: "violin-ds-slipk2-hair-stiff175.wav is the closest to the right sound,
but I feel we didn't get it right yet". Then four ideas:

- the hair carries a transient only by pulling, and a pulling transient can let the other string go early, its own
  impulse "releasing itself from the friction", so up-bow and down-bow carry differently: "down bow from a slip on a
  higher string to the low string, and the opposite for up bow";
- the whole hair and the whole bow are an elastic spring, which either string grabs;
- think of it all as pulling, since pushing "is less of a thing here";
- the hair's mass matters at this microscopic scale.

**The geometry** [model, worked out]. The highest bowed string touches the hair nearest the frog (the right hand is on
the E side), and each lower one 11 mm further towards the head. In a down-bow the bow travels frog first. Each string's
friction drags the hair back towards the head. Its frog side is stretched (it pulls the hand), and its head side is
eased. The model's log agrees, in a down-bow at the frog: frog side +0.2..+0.6 N, between the strings +0.0..+0.4 N,
head side -0.4..0 N.

- *A release* is the friction falling sharply by ~0.3-0.5 N (from the static grip to the sliding friction). At the
  contact that is a kick towards the frog, the bow's own way. A wave runs out each way, and both move the hair the bow's
  way. Towards the head it is a rise in tension, a pull; towards the frog it is a fall, a slackening.
  - Down-bow: the high string's release pulls on the low string; the low string's release slackens the segment to the
    high string.
  - Up-bow: everything mirrors. The low string's release pulls on the high string.
  - This is the owner's rule exactly. `PJ_DS_HAIR_MIRROR=1` puts the strings the other way along the hair (the low
    string nearest the frog), which mirrors the direction.
- *A capture* (the string caught again) is the friction rising, so its waves have the opposite signs. In a down-bow the
  low string's capture pulls on the high string; in an up-bow the high string's capture pulls on the low string. So
  each string is pulled by the other once a period in either bow direction. The direction only decides which of the
  other string's events pulls: its release or its capture.
- *Near the frog against near the tip*: the frog is held (the hand), and a tension wave comes back from it with the
  same sign within 2 x / c (20-60 us at 2-6 cm). The head sits on the stick's bending, and a wave comes back from it
  later, softened. Near the frog a contact therefore hears its own and the other's pulls again within tens of
  microseconds; near the tip it hears them through the long line and the stick.

**Does the hair go slack?** [estimate, then measured] At the hair's own scale, no. The hairs touching both strings are
the whole ribbon: each crosses both strings, at ~0.35 N each, ~60 N in all. The friction's swings are ~0.3-0.5 N on the
ribbon, so a few mN a hair. The log's tension swings stay within +-1.4 N of 60 N, at the attack included. Nothing
slackens, so the pull-only rule changes nothing at the real tension; pull-only and linear render the same (below).
Pushing really is "less of a thing", but because 60 N of pre-tension carries a push as an unloading. It is not cut off.
For the segment between the contacts to slacken, the pre-tension would have to be under ~0.2 N, a bow with its screw
undone. Then it slackens in the up-bow (its mean change is -0.2 N there, the strings' friction compressing it) and
stays taut in the down-bow.

**Built** (src/bass.cc, src/bass.h, src/bassinst.cc; all behind knobs, defaults bit for bit as before: a single note and
the phrase of section 10, and `PJ_DS_SLIPK=2 PJ_DS_HAIR=175` against the reference render of dstops4; one note on the
viola too):

- **`PJ_DS_HAIR_CHAIN`**, with `PJ_DS_HAIR` (the hair count): **the whole hair and bow in tension** (`Bass::dcSetup`,
  `dcStep`). 1: pull only. 2: the plain linear spring, for comparison. 0: the modal line of section 12.
  - *The line.* The ribbon from frog to head is a line of point masses, one element per 11 mm (59 on the violin). The
    hair's mass is distributed: 175 hairs of 0.2 mm at 1350 kg/m3 is 7.4e-3 kg/m, 5 g in all. EA is 2.5e4 N, so
    c = 1.83 km/s. Its longitudinal waves run 11 mm in 6 us, and its first mode is 0.98 kHz (frog held, head on the
    stick). The contacts move along the elements as the bow moves, interpolated (`bowAtFine_`, not the 2 mm steps of
    the modal shapes). The contact places follow the player's bow (`BowPlayer`'s `bowAt_`).
  - *The step* (the CFL check): 4 sub-steps of 2.6 us at the violin's 96 kHz. The waves cross under half an element per
    sub-step, and the stiffest motion's damped turn is inside the explicit limit (`dcSetup` checks both). It is stable
    in every render, and costs ~15 % more than the modal line.
  - *Every element carries only tension* (mode 1). The ribbon's pre-tension is `PJ_DS_HAIR_T0`: by default `hairT_` x
    hairs / 160, which is 60 N. It is uneven from hair to hair, taken as evenly spread between none and twice the mean.
    Stretched by s = EA strain >= 0, the bundle pulls T0 + s. Shortened, the hairs go slack one by one:
    T = (2 T0 + s)^2 / (4 T0), down to none at s = -2 T0. Its slope is continuous (no clicks), and it never pushes.
    Each element's internal loss acts only in the hairs still taut.
  - *Losses*: Q `PJ_DS_HAIR_Q` (10) at the first mode and at 4 x it (Rayleigh: a Kelvin-Voigt part and a part on the
    speed against the bow).
  - *The bow's acceleration* pushes every mass, since the line rides on the bow (bow changes).
  - *The stick* (`PJ_DS_STICK` 1): the head sits on the stick's lowest four bending modes in series, 65, 190, 380 and
    640 Hz [recalled: Askenfelt 1992, Gough 2012; not re-read]. They carry 55/25/13/7 % of Guettler's 6e4 N/m give
    [estimate], at Q `PJ_DS_STICK_Q` 30 [estimate]. 0: a plain spring under half an element's mass. The frog is held
    by the hand. Its grip's compliance is not modelled: it moves the whole bow, not the hair against the bow.
  - *Each string's friction* pulls the two masses beside its contact. The string slides against the hair's speed there,
    and the line's own give, 1 / (2 Z) = 0.037 m/(N s) (Z = sqrt(EA rho A)), is taken in the friction's solve.
  - *The normal force* (`PJ_DS_HAIR_NORMAL`, 1 within the chain). The arm's weight is carried by the ribbon's tension
    over its bend at the contact. Each contact's force therefore follows the tensions beside it, weighted by the
    angles: (L - x) / L the frog side, x / L the head side, over T0. The slow part (under ~3 Hz), the arm's own
    balance, is taken away. At 60 N it swings 0.2-0.5 %.
  - *Transverse hair waves* (c ~ 90 m/s) are not modelled. They would change the contact force only through that
    normal force, at that 0.2-0.5 %.
- **`PJ_DS_HAIR_REL`** (N, 0 off): **the arriving pull lets the grip go early.** The pull arriving at a contact is
  separated from the contact's own outgoing waves by the line's characteristics: from the frog side (T - Z v) / 2,
  from the head side (T + Z v) / 2. Its rise over ~0.2 ms is p. While the string sticks, its grip's limit falls from
  the static towards the sliding coefficient by p / (p + P0). Only a rise (a pull) does this; a slackening does not.
  - This is the owner's idea built as asked. It is a phenomenological stand-in: rosin's grip under an impulsive
    loading has not been measured [not found]. The physics found here points the other way, if at all: a tension rise
    raises the normal force a little (0.2-0.5 %) and so steadies the grip.
  - `PJ_SLIP_LOG` marks these releases (string + 0.25).
- **`PJ_DS_HAIR_MIRROR`**: the strings' order along the hair reversed.
- **`PJ_BOW_PLAN`** (tests, BowPlayer): each new stroke's way and starting place in turn ("d0.03 u- u0.97 d-": down
  from the frog, up from where it left off, up from the tip, down from where it left off).

**Measured** (violin, -seq v80, six dyads D4+F#4 A4+C#5 F#4+D5 E4+B4 B4+D5 G3+G4, no vibrato or tremor, 0.35-1.15 s; four
strokes: dF down from the frog (0.02 -> ~0.3 m), uF up from 0.3 m to the frog, dT down from 0.38 m towards the tip, uT up from the tip
(0.68 -> ~0.3 m); means over the dyads; "early/s" = the releases the pull let go, per second, both strings, and in
brackets those within 0.3 ms after the other string's release; timing without the rosin's flicker):

| | noise between partials dB (0.1-1k / 1-2k / 2-4k / 4-8k), with flicker | jitter us, no flicker (low / high) | early/s | of which after the other's release, low / high |
|---|---|---|---|---|
| reference: K 2, modal hair 175 | -28.0..-29.2 / -22.9..-23.7 / -24.4..-25.3 / -37.7..-38.3 | 1.4-1.7 / 1.2-1.4 | 0 | - |
| chain, linear | -28.7..-29.1 / -23.4..-23.7 / -24.5..-24.7 / -37.3..-37.8 | 1.1-1.2 / 0.9-1.0 | 0 | - |
| chain, pull only | identical to linear, to 0.1 dB and 0.05 us | | 0 | - |
| K 2 + chain, pull only | -28.9..-29.2 / -23.3..-23.9 / -24.4..-25.1 / -37.1..-37.9 | 1.5 / 1.3 | 0 | - |
| + release, P0 1 N | -28.1..-28.9 / -23.2..-23.6 / -24.9..-25.0 / -37.7..-38.0 | 1.3-1.8 / 1.2-1.5 | 64-89 | 4-11 / 2-7 |
| + release, P0 0.3 N | -28.4..-29.2 / -22.9..-23.8 / -24.5..-25.4 / -37.2..-38.4 | 1.4-1.8 / 1.1-1.6 | 164-195 | 16-23 / 9-19 |
| + release, P0 0.1 N | -28.1..-28.2 / -22.1..-23.7 / -23.8..-25.9 / -36.1..-38.8 | 1.8-2.1 / 1.5-1.9 | 361-476 | 30-48 / 12-34 |
| K 2 + loose hair T0 0.3 N, pull / linear | within 0.3 dB of each other | 1.6-1.8 / 1.1-1.5 both | 0 | - |
| K 2 + stick a plain spring | within 0.2 dB of the stick's modes | 1.5-1.8 / 1.2-1.6 | 0 | - |

- *Pull-only against linear*: the same sound at the real tension. Even at T0 0.3 N, the difference stays within the
  run-to-run spread.
- *The mass*: the chain (distributed mass, 59 elements) and the modal line (16 modes) differ by < 1 dB. So does the
  default lumped shared spring (`shareBow`, no `PJ_DS_HAIR`): its release timing measured alike, 1.2 / 0.9 us without
  flicker. So the distributed mass is in the model now, but it does not change what is measured. The pull's wave
  arrives in 6 us, as estimated. Its size, ~0.2 N steady and ~1 N in the attack, moves a grip of ~0.5 N only when
  that grip is already near its limit.
- *The direction*: no measure separates down-bow from up-bow, or frog from tip, by more than the spread between dyads.
  With the release on, the pulled releases are not mostly the ones right after the other string's release: 10-15 %
  were. The rest come from the captures' pulls, the reflections from frog and head, and the stick. That fits the
  geometry above: each string is pulled once a period in either direction.
- *Release triggering*: P0 1 N lets ~5 % of the releases go early, 0.3 N ~10 %, 0.1 N ~25 %. Each is a few
  microseconds early. At 0.3-0.1 N some dyads flip into an irregular regime (the PM at the other note jumps to
  100-200 us on one dyad in one stroke, a different one each time). The noise between the partials rises 0.5-2 dB at
  0.1 N. The roughness proxy does not move (0.13-0.15 throughout), and nor do the combination tones (strongest product
  -55..-59 dB).

**Verdict.** The geometry gives the owner's direction: on a down-bow the high string's release pulls on the low string,
on an up-bow the low string's on the high string. But the capture pulls the other way, so each string is pulled by the
other once a period in both directions. The ribbon's 60 N keeps every segment taut: "pull only" is true but never
binds. The whole hair with its mass and the stick's modes are built and stable. They sound like the modal hair, a
little cleaner without the K-2 bursts. The audible lever is the release rule (`PJ_DS_HAIR_REL`): an assumption about
the rosin, not a derived physics. It adds a rougher, slightly noisier contact at 0.3 N and an unstable one at 0.1 N.
Defaults unchanged.

**Listening** (`listen/1205/dstops5/`, 48 kHz stereo, -play; the phrase of section 10 with its seconds, and a down/up
phrase):

| file | knobs | listen for |
|---|---|---|
| violin-ds-ref-slipk2-hair-stiff175.wav | `PJ_DS_SLIPK=2 PJ_DS_HAIR=175` | the reference (bit for bit dstops4's) |
| violin-ds-hairbow-pull175.wav | `PJ_DS_HAIR=175 PJ_DS_HAIR_CHAIN=1` | the whole hair and bow, pull only |
| violin-ds-hairbow-linear175.wav | `... PJ_DS_HAIR_CHAIN=2` | the same, a plain spring: what pull-only adds (nothing expected) |
| violin-ds-slipk2-hairbow-pull175.wav | `PJ_DS_SLIPK=2 PJ_DS_HAIR=175 PJ_DS_HAIR_CHAIN=1` | the reference's slip coupling with the new hair |
| violin-ds-slipk2-hairbow-linear175.wav | `... PJ_DS_HAIR_CHAIN=2` | its comparison |
| violin-ds-slipk2-hairbow-pull175-release1N.wav | `... CHAIN=1 PJ_DS_HAIR_REL=1` | the pull letting go early, gently |
| violin-ds-slipk2-hairbow-pull175-release0.3N.wav | `... PJ_DS_HAIR_REL=0.3` | medium: a grainier contact |
| violin-ds-slipk2-hairbow-pull175-release0.1N.wav | `... PJ_DS_HAIR_REL=0.1` | strong: irregular, noisier |
| violin-ds-hairbow-pull175-release0.3N.wav | `PJ_DS_HAIR=175 PJ_DS_HAIR_CHAIN=1 PJ_DS_HAIR_REL=0.3` | medium, without K 2 |
| violin-ds-slipk2-hairbow-pull175-release0.3N-mirror.wav | `... PJ_DS_HAIR_REL=0.3 PJ_DS_HAIR_MIRROR=1` | the other direction |
| violin-ds-slipk2-hairbow-loose0.3N-pull.wav | `PJ_DS_SLIPK=2 PJ_DS_HAIR=175 PJ_DS_HAIR_CHAIN=1 PJ_DS_HAIR_T0=0.3 PJ_DS_HAIR_NORMAL=0` | a nearly loose hair, where pull-only can bind |
| violin-ds-slipk2-hairbow-loose0.3N-linear.wav | the same, `CHAIN=2` | its comparison |
| downup-ref-slipk2-hair-stiff175.wav | `PJ_BOW_PLAN=... PJ_DS_SLIPK=2 PJ_DS_HAIR=175` | today's, down/up, frog/tip |
| downup-slipk2-hairbow-pull175.wav | `... PJ_DS_HAIR_CHAIN=1` | the new hair |
| downup-slipk2-hairbow-linear175.wav | `... PJ_DS_HAIR_CHAIN=2` | its linear comparison |
| downup-slipk2-hairbow-pull175-release0.3N.wav | `... CHAIN=1 PJ_DS_HAIR_REL=0.3` | the new hair with the release |

The down/up phrase: the ten dyads of section 10 in order, each in four strokes of 1 s (0.25 s apart, 0.75 s between
dyads): down from the frog, up back to the frog, up from the tip, down back towards the middle
(`PJ_BOW_PLAN="d0.03 u- u0.97 d-"` x 10). Dyad k starts at about 5.5 k s; its strokes at +0, +1.25, +2.5, +3.75 s.

## 14. One slip dips the other's grip: the slip transfer (PJ_DS_SLIPXFER)

The owner, 2026-12-06: "the other strings slip should affect the sound more, how to do that -- perhaps at the time of the
slip, or 6 microseconds later, to lower the slippage threshold by the amount of the slip * magic-friction-factor"; then
"an opportunity to co-start the slippage"; "it should work towards the pulling direction more, perhaps 7x more and only a
little bit backwards"; and "the slip is a sharper transient on the hair and thus we can concentrate on its impact in
modulating the threshold". On dstops5 the whole hair, pull only (`PJ_DS_SLIPK=2 PJ_DS_HAIR=175 PJ_DS_HAIR_CHAIN=1`), was
"nicer" than the modal hair, and the release rule of §13 (`PJ_DS_HAIR_REL`) brought no improvement. So this rule is built
on the whole hair, without `PJ_DS_HAIR_REL`, and it is a different trigger: the other string's slip itself, not every
pull wave that arrives.

**Why phenomenological.** §11-§13 measured every physical path between the two contacts (the bridge, the modal hair,
the whole hair with its mass and the stick): each moves the other string's release by tenths of a microsecond, because
a slip's ~0.3 N fall spreads into the hair's 60 N and reaches the other contact as a few mN. The owner's "magic friction
factor" k is a direct gain from one slip to the other string's static limit, as large as the ear wants. Nothing in the
literature found gives it a value. It stands for whatever the rosin and the hair do at the microscopic scale that the
model does not have.

**The rule** (src/bass.cc, src/bass.h; `Bass::xferK_`; all off at k = 0, bit for bit):

- *Trigger: the slip.* String A's release (stick to slip) and the following steps while its friction keeps falling are
  the transient. Each step's piece is the fall's rate, (|f| before - |f| now) / dt. The force fall was chosen over a speed
  jump: it is in newtons, like the limit it dips, and it is the event itself, not its effect on the string's speed. A's
  capture sends nothing (`PJ_DS_SLIPXFER_CAPT`, 0; a share s sends s x the capture's friction rise, in the capture's
  own pull direction, which §13 found is the opposite one).
- *Size: the sharpness.* The dip is k x ref x the fall's rate, `PJ_DS_SLIPXFER_REF` = 11.2 us. `PJ_DS_SLIPXFER_LOG`
  measured the violin's slips (five dyads, 1000 each): the whole fall is 0.24-0.44 N (medians; 10-90 %: 0.16-0.56), and
  fall / peak rate is 11.1-11.5 us (10-90 %: 10.4-13.0). So a slip of typical sharpness dips the limit by k x its fall,
  and k keeps its meaning. A sharper slip dips more. At the strings' 96 kHz the model's fall is nearly all in one step
  (10.4 us), so sharpness varies only ~+-10 % from slip to slip; the fall's size varies more (+-40 %).
- *Delay and shape.* Each piece arrives at B after the hair's travel between the contacts, the strings' spacing at
  c = sqrt(EA / rho A) (`PJ_DS_SLIPXFER_US`; 6.0 us on the violin with 175 hairs; 6 us without `PJ_DS_HAIR`). The dip
  follows the transient: it is set at once to the arriving piece's size if that is deeper than what is left, and it
  recovers with `PJ_DS_SLIPXFER_TAU` = 10 us. It is a dip, not a slow decay.
- *Sub-step timing.* The arrivals wait in a small ring per string (time, size). Each is taken at its own moment within
  B's step: B's margin (its stick force against its limit) is interpolated there between the last step's and this
  one's. A release it causes is logged at that moment (`PJ_SLIP_LOG` marks it string + 0.125). The strings step in
  order: an arrival that falls inside a step a lower string has already taken is taken at the start of its next step,
  at most min(delay, one step) late (~6 us).
- *The limit stays above sliding.* The dip is clamped to 0.9 x Fd (muS - muD), so B's limit stays above its sliding
  friction. A dipped limit lets a sticking B go, and keeps a slipping B from being caught while it lasts.
- *Direction* (§13's geometry): in a down-bow the higher string's slip pulls on the lower, in an up-bow the lower's on
  the higher. That way gets k; the other gets k x `PJ_DS_SLIPXFER_BACK` (1/7, the owner's 7:1). 1 is symmetric, 0 pull
  only. `PJ_DS_HAIR_MIRROR` reverses the strings' order along the hair.
- *The co-start variant* (`PJ_DS_COSTART` = margin m > 0): no dip over time. At the arrival B lets go at once if its stick
  force is within m x (k x A's slip) of its limit, together with A; otherwise nothing.
- A single string, the viola's and the violin's single notes, and the defaults: bit for bit as before (checked: the
  phrase at the defaults, the dstops5 references, single notes with k on).

**Measured** (violin, -seq v80, six dyads D4+F#4 A4+C#5 F#4+D5 E4+B4 B4+D5 G3+G4, no vibrato or tremor, 0.35-1.15 s, on
the hairbow-pull175 base; dF down from the frog, uF up to the frog; "triggered" = the share of a string's releases the
rule let go, low / high string; "co-start" = the share of a string's releases within 12 us after the other's (the
chance rate is the k = 0 row); PM = the release times' modulation at the other note's frequency, median over dyads;
"extra" = the receiving string's releases a second more than at k = 0, the range over dyads):

| k | triggered dF / uF | co-start low after high (dF) / high after low (uF) | PM us, receiving string dF / uF | extra releases | interval drift, worst dyad |
|---|---|---|---|---|---|
| 0 | 0 / 0 | 0.3 % / 0.4 % (chance) | 1.1 / 0.8 | - | -3 c (tunePure's own) |
| 0.25 | 0.1 % / 0.7 % | 0.5 / 1.1 % | 1.1 / 1.0 | 0 | - |
| 0.4 | 0.8 / 1.1 % | 1.1 / 1.5 % | 1.1 / 1.6 | 0..+3 % | -7 c (B4+D5) |
| 0.5 | 1.8 / 3.1 % | 2.4 / 3.4 % | 2.0 / 2.1 | 0..+14 % | -7 c |
| 0.6 | 4.5 / 6.7 % | 5.0 / 6.9 % | 6.5 / 2.7 | 0..+30 % | -10 c |
| 0.7 | 9.8 / 10.2 % | 10.1 / 10.5 % | 43 / 21 | +2..+40 % | -89 c: B4+D5 breaks |
| 0.8 | 14.7 / 13.2 % | 14.9 / 13.5 % | 56 / 12 | +3..+45 % | -463 c: B4+D5 breaks |
| 1.0 | 25 / 20 % | 25 / 21 % | 35 / 66 | +11..+64 % | most dyads break (-500..-840 c) |
| 1.5-3 | 39-42 / 27-28 % | 40-43 / 27-28 % | - | - | every dyad broken |

- *What it does.* The receiving string (the pull's: the low string in a down-bow, the high one in an up-bow) is let go by
  the other's slip, but only where its own grip is already near its limit. So at low k the co-starts happen where the
  two periods' releases nearly coincide: at k 0.4-0.5, F#4+D5 and E4+B4 co-start 13-16 times a second with a vector
  strength 0.41-0.51 at the dyad's common period (they recur at one phase of the common period: a rhythm at the dyad's
  root), B4+D5 45 times a second (0.18). The thirds D4+F#4 and A4+C#5 hardly co-start (0-2 a second). From k 0.6 the
  early releases are mostly *extra* releases: B lets go early, is caught again, and lets go once more at its own corner,
  so its release count rises (A4+C#5 up-bow +30 % at 0.6) and its release times carry A's period (the PM, 6-40 us). The
  rhythm then spreads (vector strength 0.05-0.15): B is partly entrained by A.
- *Overdone* from k ~0.75: the receiver's corner locks to the sender's period on some dyads (B4+D5 first, then the
  sixths and fifths): it sounds at another pitch or in double slipping (the interval off by hundreds of cents). k = 1 breaks
  most dyads; k >= 1.5 all.
- *The direction* is clear in the counts: at 7:1 the back way (k/7 <= 0.14) triggers nothing, and the asymmetric rule
  measures as pull only (identical to 0.1 %). Symmetric (`BACK=1`) at 0.6 makes both strings receive in either stroke
  (4.0 / 6.5 % triggered). Its co-starts are more regular on the octave G3+G4 (vector strength 1.00) and A4+C#5 (0.33).
- *The delay*: 0 against 6 us changes the counts by < 1 % (absolute) at 0.6. The dip lasts ~10 us, about one step, and
  the receiving string's margin changes little within 6 us.
- *The co-start variant* at margin 1 measures within 0.1 % of the dip at the same k (with a 10 us recovery the dip acts
  only at the arrival); its renders differ only by the chaotic divergence of one changed release.
- *Capture share* 0.5 at k 0.6: slightly fewer triggered releases (3.7 / 5.7 %), a little more on the back way.
- *Unchanged* through k = 1: the combination tones (strongest product -57..-58 dB), the roughness proxy (0.14-0.15), the
  level (within 0.2 dB), bursts (20 ms peak over median 0.6-0.8 dB). The noise between partials *falls* 0.5-1.5 dB above
  1 kHz as k rises: the co-started releases are cleaner corners, not noise.
- *Pitch.* Where no dyad breaks (k <= 0.6), the strings' periods move < 2 c and the interval drifts up to ~8 c (B4+D5;
  the others 0-5 c) past tunePure's own -2..-3 c: tunePure still holds the pair, a little less exactly. In the phrase (with vibrato, -play) the notes' fundamentals stay within the
  measurement's +-5 c through k = 0.7, except B4 in E4+B4 (-12..-17 c from 0.55 up) and the upper note of D4+D5 (-10 c
  at 0.7). At 0.85 and 1, E4+B4 and B4+D5 have one string in another regime for much of the dyad (its release periods
  off by 350-830 c), heard as a cracked, doubled note. In the phrase at 0.7, 4-15 % of the receiving string's releases
  are triggered (B4+D5's D5 15 %, E4+B4's E4 15 %).

**Verdict.** The rule gives what was asked: a direct, tunable coupling of the slips, timed to the other string's period,
with co-starts where the two corners meet. Its useful range is narrow: k 0.4 barely, 0.5-0.6 audible on some dyads, 0.7
strong (one dyad on the edge), 0.85 and up overdone. The combination tones and the roughness proxy do not move. What
changes is the corner's timing and extra releases at the other's period. Defaults unchanged (k 0).

**Listening** (`listen/1205/dstops6/`, 48 kHz stereo, -play; the phrase of §10 with its seconds, the down/up phrase of §13;
the base everywhere `PJ_DS_SLIPK=2 PJ_DS_HAIR=175 PJ_DS_HAIR_CHAIN=1`, asymmetric 7:1, 6 us, 10 us recovery):

| file | knobs | listen for |
|---|---|---|
| 00-ref-phrase-hairbow-pull175.wav | the base (bit for bit dstops5's violin-ds-slipk2-hairbow-pull175.wav) | reference |
| 01-ref-downup-hairbow-pull175.wav | the base, down/up (bit for bit dstops5's) | reference, the one heard nicer |
| 02-phrase-slipxfer0.4.wav | `PJ_DS_SLIPXFER=0.4` | barely: ~1 % of releases |
| 03-phrase-slipxfer0.55.wav | 0.55 | subtle: the sixths' and B4+D5's corners co-starting |
| 04-phrase-slipxfer0.7.wav | 0.7 | strong: 5-15 % let go by the other string |
| 05-phrase-slipxfer0.85.wav | 0.85 | overdone: E4+B4 (11.4-13.7 s) and B4+D5 (18.1-20.6 s) crack |
| 06-phrase-slipxfer1.0.wav | 1.0 | clearly overdone: also D4+F#4 (0.2-2.4 s) |
| 07-phrase-slipxfer0.7-symmetric.wav | 0.7, `PJ_DS_SLIPXFER_BACK=1` | both ways alike |
| 08-phrase-slipxfer0.7-delay0us.wav | 0.7, `PJ_DS_SLIPXFER_US=0` | no delay: should match 04 |
| 09-phrase-costart0.7.wav | 0.7, `PJ_DS_COSTART=1` | the pure co-start: should match 04 |
| 10-downup-slipxfer0.7.wav | 0.7, down/up | the asymmetry between strokes: down-bows dip the low string, up-bows the high |
| 11-downup-slipxfer0.7-symmetric.wav | 0.7, `BACK=1`, down/up | the same both ways |

## 15. The hair in bands across the ribbon (PJ_BOW_BANDS) with double stops

research/bow_width.md has the model and the single strings. With a double stop each string has its own N bands (the
same geometry on each string). The whole-hair chain (PJ_DS_HAIR_CHAIN) and the hair's line take the string's whole
contact force (the bands' sum) as before; the bands' *differences* travel band by band between the strings
(PJ_BOW_BAND_WAVE 1: band b of one string feels band b of the other's last-step hair speed through the line's
differential part). The slip transfer (PJ_DS_SLIPXFER, the pull direction, 7:1 by default) acts band by band: band b's
release on string A dips band b's grip on string B (the same hairs); PJ_BOW_BAND_XSPREAD 1 spreads it over all of B's
bands by their weights instead (the whole sweep dips the whole contact, as the one-contact rule did).

Measured on §14's dyad set (meas6: six dyads, down and up, 1.5 s each, with tunePure), the base PJ_DS_SLIPK 2,
PJ_DS_HAIR 175, PJ_DS_HAIR_CHAIN 1, N5 with the player's force 1.2:

| | trig lo / hi % | B4+D5 interval c | E4+B4 c | low strings' releases a period, dF / uF (all dyads) |
|---|---|---|---|---|
| one contact, k 0 | 0 / 0 | -1.9 | -2.6 | 1.00 / 1.00 |
| one contact, k 0.7 | 9.8 / 0.1 dF, 0 / 10.2 uF | **-89.1** (broken) | -6.3 | 1.00 / 1.00 |
| N5, k 0 | 0 / 0 | -1.2 | -1.6 | 1.00 / 1.02 |
| N5, k 0.7 (band to band) | 0.5 / 0.0 dF, 0.1 / 0.4 uF | **-1.5** | -1.2 | 1.00 / 0.99 |
| N5, k 0.7, spread | 0.7 / 0.1, 0.0 / 0.5 | -1.3 | -0.9 | 1.00 / 0.99 (up-bow G3+G4: G3 off) |
| N5, k 3, spread | 7.3 / 0.1, 0.3 / 10.0 | -7.0 | -2.8 | 1.07 / 1.00 |
| N5, k 5, spread | 31 / 0.2, 0.4 / 30 | -1105 (broken) | -700 | |

- *B4+D5 at k 0.7*: with bands it holds (-1.5 c against tunePure's pure, as at k 0) where the one contact broke
  (-89 c). But not because the bands carry the dip better: they absorb it. One band's dip lets that band go in a
  partial slip while the other four hold, and the whole contact does not release: only 0.5 % of the receiver's
  releases are triggered against 10 % with one contact. The coupling at k 0.7 is nearly gone.
- *Spread over the bands* (XSPREAD 1) the dip is weaker per band still. The bands need k ~3 for the one contact's
  0.7: 7-10 % triggered, the receiver's extra releases +10..+36 %, co-starts 16-39 a second on the sixths and
  B4+D5, B4+D5 at -7 c (the one contact at 0.7 had it broken), E4+B4 -2.8 c. k 5 breaks most dyads, as the one
  contact's 0.85-1. So "k 3 spread" is the bands' counterpart of the one contact's 0.7, a little more stable.
- *Backward interplay through the ribbon's shear*: none measurable. PJ_BOW_BAND_SHEAR 5000 and 50000 N/m change the
  back way's triggered share by < 0.5 % and nothing else beyond the chaotic divergence; the shear couples the bands of
  one string, not the strings. The symmetric rule (BACK 1) remains the way to have it (at k 0.7 spread: 0.5 / 0.7 %
  both ways, A4+C#5's co-starts 36 a second with vector strength 1.00).
- *The up-bow G3+G4*: with bands, G3 at the dyad's force sits near its window's top (the window moved up, bow_width
  4); at k 0.7 (in one of two runs), 0.7 spread, 1, 1.5 and 2, G3 sits in another regime in the up-bow (+114..+200 c
  for the interval). Without the player's force 1.2 it broke at k 0 too.
- *Unchanged*: the combination products (-56..-58 dB), the roughness proxy (0.13 against 0.145: a little smoother),
  the level within 0.2 dB, bursts. The noise between partials 0.5-2.5 dB lower (the per-band flicker averaged).
- *Pitch*: both strings +3..+3.6 c sharper than the one contact's (the single string's sharpening, bow_width 3);
  the interval within 1 c of the one contact's.

**Listening** (`listen/1205/bands/`, 48 kHz stereo, -play; N5, the player's force 1.2; doubles on the base
`PJ_DS_SLIPK=2 PJ_DS_HAIR=175 PJ_DS_HAIR_CHAIN=1`, asymmetric 7:1):

| file | knobs | listen for |
|---|---|---|
| 01-violin-single-today.wav | one contact | the violin's D5 B4 G4 D4 at ff (0.5-6.4 s), mf (7.1-13.0), pp (13.7-19.6) |
| 02-violin-single-bands5.wav | `PJ_BOW_BANDS=5` | the same: rounder corner at mf, the soft notes' partial slips, +2..+5 c |
| 03-cello-single-today.wav | one contact | A3 G3 E3 C3 at ff (0.5-6.4 s), mf (7.1-13.0), pp (13.7-19.6) |
| 04-cello-single-bands5.wav | `PJ_BOW_BANDS=5` | the same |
| 05-phrase-slipxfer0.7-today.wav | `PJ_DS_SLIPXFER=0.7` | the owner's best (in today's tree), B4+D5 cracked 18.1-20.6 s |
| 06-phrase-slipxfer0.7-bands5.wav | 0.7, bands 5 | B4+D5 whole; the transfer mostly absorbed |
| 07-phrase-slipxfer3-spread-bands5.wav | `PJ_DS_SLIPXFER=3 PJ_BOW_BAND_XSPREAD=1`, bands 5 | the bands' counterpart of 0.7 |
| 08-downup-slipxfer0.7-today.wav | 0.7, down/up | reference |
| 09-downup-slipxfer0.7-bands5.wav | 0.7, bands 5, down/up | |
| 10-downup-slipxfer3-spread-bands5.wav | 3 spread, bands 5, down/up | |

05 is not bit for bit dstops6's 04: another session's change in the tree since then (the repo's own build gives 05
exactly; the bands' code at N = 1 is bit for bit the one contact's).

## Sources

- Caselli, G., Cecchi, G., Malacarne, M., Masetti, G. (2020). Analysis of violin combination tones and their
  contribution to Tartini's third tone. Savart Journal, art. 29. http://SavartJournal.org/index.php/sj/article/view/29
- Lohri, A., Carral, S., Chatziioannou, V. (2011). Combination tones in violins. Archives of Acoustics 36(4),
  727-740. doi:10.2478/v10168-011-0049-1
- Woodhouse, J. (2014). The acoustics of the violin: a review. Rep. Prog. Phys. 77, 115901.
  doi:10.1088/0034-4885/77/11/115901
- Woodhouse, J. (2005). On the "bridge hill" of the violin. Acta Acustica united with Acustica 91, 155-165.
- Weinreich, G. (1977). Coupled piano strings. JASA 62, 1474-1484; and "The coupled motion of piano strings",
  Five Lectures on the Acoustics of the Piano (1990), https://www.speech.kth.se/music/5_lectures/weinreic/
- Weinreich, G. (1997). Directional tone color. JASA 101, 2338-2346.
- Guettler, K. Some physical properties of the modern violin bow. https://knutsacoustics.com/files/some-bow-properties-cism.pdf
- Pitteroff, R., Woodhouse, J. (1998). Mechanics of the contact area between a violin bow and a string, I-III.
  Acustica 84, 543-562, 744-757, 929-946 (through Galluzzo).
- Galluzzo, P. M. (2003). On the playability of stringed instruments. PhD thesis, Cambridge.
- Schoonderwaldt, E., Guettler, K., Askenfelt, A. (2008). An empirical investigation of bow-force limits in the
  Schelleng diagram. Acta Acustica united with Acustica 94, 604-622. doi:10.3813/AAA.918070
- Schelleng, J. C. (1973). The bowed string and the player. JASA 53, 26-41.
- Desvages, C. (2018). Physical modelling of the bowed string and applications to sound synthesis. PhD thesis,
  Edinburgh; Desvages, C., Bilbao, S. (2016), Applied Sciences 6(5), 135.
- Fletcher, H., Sanders, L. C. (1967). Quality of violin vibrato tones. JASA 41, 1534-1544.
- Plomp, R., Levelt, W. J. M. (1965). Tonal consonance and critical bandwidth. JASA 38, 548-560.
- Plomp, R. (1965). Detectability threshold for combination tones. JASA 37, 1110-1123.
- Glasberg, B. R., Moore, B. C. J. (1990). Derivation of auditory filter shapes from notched-noise data. Hearing
  Research 47, 103-138.
- Licklider, J. C. R., Webster, J. C., Hedlund, J. M. (1950). On the frequency limits of binaural beats. JASA
  22, 468.
- Ternström, S. (1993). Perceptual evaluations of voice scatter in unison choir sounds. J. Voice 7, 129-135.
- Meyer, J. (1972). Directivity of the bowed stringed instruments and its effect on orchestral sound in concert
  halls. JASA 51, 1994-2009.
- Loosen, F. (1993). Intonation of solo violin performance with reference to equally tempered, Pythagorean, and
  just intonations. JASA 93, 525-539.
- Benjamin, M. (2019). Thick relationality. PhD thesis, Huddersfield. http://eprints.hud.ac.uk/id/eprint/35116/
- Ablitzer, F., Dalmont, J.-P., Dauchez, N. (2012). Static model of a violin bow: influence of camber and hair
  tension on mechanical behavior. JASA 131(1), 773-782. doi:10.1121/1.3651230 (Askenfelt 1995's hair figures)
- Askenfelt, A. (1995). Observations on the violin bow and the interaction with the string. ISMA 95 (through Ablitzer).
- Stough, B. (1996). The lower violin tailpiece resonances. CAS Journal 3(1), 17-24 (through Łapiński, Skrodzka,
  Wicher 2024, Archives of Acoustics 49(1), 11-18).
- Fouilhé, E., Goli, G., Houssay, A., Stoppani, G. (2011). Vibration modes of the cello tailpiece. Archives of
  Acoustics 36(4), 713-726.
- Galamian, I. (1962). Principles of violin playing and teaching; Flesch, C., The art of violin playing.
