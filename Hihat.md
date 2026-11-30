# The ride and the hi-hat: rhythmic emphasis and naturalness (study, 2026-11-28)

(The timing between the drummer, the bassist and the pianist, and what it expresses: `Microtiming.md`.)

The owner: "I feel that the drummer needs to play the ride particularly, but also the hi-hat, with
more rhytmic emphasis and naturality -- now it is like bureaucrat playing -- might fit to some
pieces but it is too boring for most jazz pieces, study how to emphasize the ride and hi-hat".

A study and a plan. **Built (2026-11-28, `src/rideplan.{h,cc}`, wired in src/midifile.cc):**

- **The swing of a straight-written jazz file.** The owner: "all straight written jazz should swung,
  particularly drums and bass togther". In a jazz reading, a file whose off-beat eighths are written
  straight is swung (at least 16 of them, three times as many at the half beat as at two thirds, 70 % of
  the notes on a 12th-of-a-beat grid). The drums and the bass are swung together at the drummer's ratio
  for the tempo (3.2's table), the other parts at a soloist's, 1 + 0.6 (ratio − 1). A Latin piece is not
  swung: bongos, congas, timbales, claves, guiro, cabasa or maracas (16 strokes), a cross-stick
  bossa (32), or bossa, samba, latin, mambo, rumba, salsa, beguine or bolero in its name.
  `PJ_SWING` scales the swing (0: as written).
- **The ride and the hi-hat (`planRide`), in a jazz reading:**
  - **The default way**, "slight accent on 2 and 4" (the owner): 2 and 4 1 dB over 1 and 3, and the
    skip 6 dB under them (`PJ_RIDE_LEAN`, `PJ_RIDE_SKIP`), on a flat ride.
  - **The level follows the band**, ±4 dB (`PJ_RIDE_FOLLOW`). The form: +1 dB on every fourth
    bar's 1, +1.5 on every eighth's, the bar before it growing into it.
  - **Variation:** the skip before 1 or 3 left out in a bar of ten, each stroke ±0.5 dB, and on a
    quantized file the time loosened (2 and 4 sd 3 ms, the rest 6 ms).
  - **The hi-hat:** the foot on 2 and 4 12 ms ahead on a quantized file and following the band; a
    stick on the closed hat accented as the ride is.
  - **A played-in ride is made straight** (2026-11-30, the owner: "the ride must be straight and follow more precisely the
    advice on jazz drumming"; `PJ_RIDE_STRAIGHT` 0.85, 0: as below). The band's beat is followed through its drift from the file's clock
    (`bandBeat`: ride, foot, bass, bass drum, each one's own place taken off). On it: the beats, the skips at the tempo's swing (0.6, and 0.4 the
    drummer's own; straight eighths where the ride's are), middle partials; a ride and its bell within 40 ms one stroke; the foot 10 ms ahead
    on 2 and 4; the levels to the plan's (2 and 4 +1 dB, the skip -6), a third of its own left, two thirds of its accents. Eight bars over
    60 ms off any beat are left. sixteengoing.mid: 28 ms off before, 4 after; its quarters' gaps sd 21 -> 9 ms, the pocket's leans included.
  - **Where not straightened** it keeps its accents and times. It gets the lean if its beats are even, and
    half the band's following.
  - `PJ_RIDE_PLAN=0`: the file's strokes.
- **[M]** jazzy.mid (a flat ride at 61, quantized), the ride alone without the kick and snare:
  off, every place within −46.2 .. −47.2 dB. On, 1 and 3 −47.3, 2 and 4 −46.7 (+0.7), the skips
  −51.0 .. −51.6 (4 dB under; the wash of the strokes before fills the measuring window). jazzy002
  (straight eighths at 145 bpm): tempo ratio 2.09 : 1; as played, through the course, the drums and bass 1.96 : 1 on average, the
  others' notes 1.30; a part's beats written in triplets left in place. Autumn Leaves (Standard
  Jazz, with congas and bongos): left straight. Brazil: not read as jazz.
- Not built yet: the other ways (bop, even, skip-led, quarters), the extra skips and triplets, the open hat
  on 4 before a section, the half-open hat in loud choruses, four on the hat.

Marks: **[M]** measured here, **[C]** from a
cited source, **[E]** to be set by ear (no source has a number).

## 1. What the drummer does now

The ride (`CymbalPlayer`, src/cymbal.h) and the hi-hat (`HiHatPlayer`, src/hihatinst.h) play each
of the file's strokes at its velocity and its time. The players add only the physical
variation: the ride's stick drifts over the bow by phrases, a stroke at velocity 112 or more hits with
the shoulder, and the hi-hat foot lands on a slightly different tilt each time. Nobody shapes the beats:

- The director (src/director.cc) only reads whether a piece is jazz (swung off-beats, the ride
  kept, a walking bass). It neither swings a straight file nor shapes the drums' dynamics. The
  cowbell has a plan (src/cowbellplan.h) that chooses each stroke from the meter and the band; the ride and
  hi-hat have none.
- The drum velocity calibration (src/drumcal_data.h, the SoundFonts' level) keeps the ride's
  range: the target level is −22, −13, −7.5 and −3.4 dB at velocity 40, 64, 96 and 127.

**[M] What the files give** (research/gm_compare/work/ridehat/survey.py; the ride's mean
velocity by place in the bar, "+" the off-beat):

| file | tempo | ride velocities | the off-beat | hi-hat |
|---|---|---|---|---|
| cherokee.mid | 240 | all 127 | early beats, played in | foot all 127 |
| jazzy.mid | 112 | all 61 | 2/3 | — |
| Brazil (Standard Jazz) | 106 | all 124 | straight (0.51) | open hat 110/125 |
| Autumn Leaves (Standard Jazz) | 160 | beats 106, off-beats 96 | **straight (0.51)** | 96–103 |
| jazz.mid | 172 | 118–122, flat | 0.64 | stick 111–118 |
| jazzy003, jazzy009 | 140–150 | 1, 3: 80; **2, 4: 93**; skip 63 | 0.72 | foot 2 and 4 at 70, flat |
| bushgrafts Easy does it | 126 | beats 79–83, skips 52–63 | 2/3 | foot 2 and 4, 64 |
| bushgrafts milestones | 220 | 72–82 | 0.65 | foot 88 |
| bushgrafts maidenvoyage | 125 | 61–72 | 0.53 | — |

So most General MIDI jazz files hand the drummer a flat ride (one or two velocities), often
quantized, sometimes not even swung. The played-in files (bushgrafts) have their skip notes softer, but
their four beats are even.

**[M] As rendered** (Easy does it, the ride alone, `strokes.py`): the level follows the velocity
(0.19 dB a unit, r = 0.92). The skips are 4–6 dB under the beats, but the beats 1, 2, 3, 4 are
−30.9, −30.9, −31.2, −30.5 dB, the same within 0.7 dB. A flat file gives a metronome. That is
the "bureaucrat".

## 2. What jazz drummers do

### 2.1 The swing follows the tempo [C]

- The ride's long-to-short ratio grows from about 1:1 near 300 bpm to about 3:1 near 120 bpm, and
  to almost 3.5 at slow tempi. The short note (the skip) stays about 100 ms from medium to fast
  tempi. (Friberg & Sundström 2002; Frane & Shams 2017's summary; the ASA summary of the KTH work.)
- At medium tempi the drummer swings harder than the soloists. The drummer's ratio is always over 2,
  the soloists' under 2 (KTH). Soloists' ratios are mostly under 1.5 (Nelias et al. 2022).
- Expert drummers keep their ratio very steadily but adapt it to the tempo, each in their own way
  (Honing & de Haas 2008). Ratios were larger at 168 bpm than at 208 (Hofmann et al. 2017).
- Pedagogy: from about 240 bpm the eighths are played nearly straight (Maldonado 2017); slower
  tempi lean towards a dotted-eighth feel (Wertico).

### 2.2 The timing between the players [C]

- The ride and the bass sit nearly together: the ride +2.1 ms after the bass on average (+5.3,
  +1.4 and −0.1 ms for three drummers) (Hofmann et al. 2017).
- **The hi-hat's foot leads the ride on 2 and 4**, by 27.9, 13.0 and 8.6 ms for the three drummers,
  2-26 ms ahead of the pulse; the bassists 7-26 ms behind the hi-hat. Every player was tighter
  on 2 and 4 than on 1 and 3 (Hofmann et al. 2017).
- Soloists are late on the downbeats (about 30 ms at 150 bpm, less when faster) and with the
  ride on the off-beats (Nelias et al. 2022; Friberg & Sundström 2002).
- The groove suffers when offsets between players pass about 20-30 ms. Listeners preferred
  under about 19 ms (cited in Hofmann et al. 2017).
- The bands sped up through a tune: by over 10 % in the slower songs (Hofmann et al. 2017).

### 2.3 The accents [C]

- The bop style (Blakey, Roach, Kenny Clarke, Philly Joe Jones, Art Taylor) accents 2 and 4,
  moderately to strongly, with a strong hi-hat on 2 and 4 (Bishop). The pedagogy says 2 and 4,
  "strong or subtle", never 1 and 3 (Wertico). Fifteen professionals played 2 and 4 stronger
  (Parsons & Cholakis 1995, via Hofmann).
- But measured drummers differ: of three, one accented 2 and 4, one 1 and 3, one none (Hofmann et al.
  2017). A bassist's view: the ride evenly in 4, the strong accent left to the hi-hat (Israels).
- Elvin Jones, Pete La Roca, Roy Haynes: the skip note accented and the note after it ghosted or
  left out. This leans into dotted-quarter cross-rhythms. Billy Higgins: "just the facts", even
  (Bishop). Tony Williams: a quarter-note pulse on the ride.
- The skip note's level against the beat: **no measured value found**. In the played-in files here
  it is 15-30 velocity under the beat (−4 to −6 dB rendered) **[M]**.
- At the top of a chorus or section, Philly Joe put an open hi-hat and a bass drum accent on 4
  (Bishop). Accents follow the prevailing level (Israels).

### 2.4 The hi-hat [C]

- The foot on 2 and 4, closed; also half-open: 1 and 3 open but touching, 2 and 4 closed, the "let"
  in between half closed ("lift your toes a little more and it's louder"; Fidyk, Modern Drummer
  2012). Philly Joe was one of the first to play it half open for a legato sound.
- On all four beats at times: Tony Williams ("Blue Rondo"), Roy Haynes with a feathered bass drum.
- Keep it subtle: exaggerated 2 and 4 accents interrupt the flow (Israels).

### 2.5 Variation

- Dropping the skip before 1 and 3; double time on the ride to stir a solo (Israels). The bass
  drum "dropping bombs" (Kenny Clarke, Philly Joe).
- **No source gives a rate** for how often a pattern repeats unchanged, nor where on the cymbal
  accents are struck **[E]**. The played-in files: no two ride bars alike in Easy does it (82
  different of 83), milestones and maidenvoyage the same **[M]**. The quantized General MIDI files:
  one bar repeated 24-66 times.

## 3. The plan: the drummer reads the ride and the hi-hat

A plan read before the song, as the cowbell's is (src/cowbellplan.h): `src/rideplan.h`,
`planRide(notes, tempo, band)`, in src/midifile.cc next to the cowbell's. It changes the file's
ride (51, 59, 53) and hi-hat (42, 44, 46) strokes' velocities and times, and may add or drop
strokes. `PJ_RIDE_PLAN=0`: the file's strokes as they are.

### 3.1 When, and how much

- **Only in a jazz reading** (the director's `jazz`, or the trio rule), and where the ride keeps
  the time (16 or more strokes, as the director counts).
- **A flat file** (the ride's velocities 3 or fewer distinct values, or their spread under
  4) is all the plan's: the accents, the swing, the variations.
- **A played-in file** (varied velocities, off the grid): its own accents and timing kept; the
  plan adds only what it lacks. That is the phrase shape (3.4) and, if its four beats are even, the
  default's slight lean on 2 and 4.

### 3.2 The drummer's way, chosen per piece

As the kick is chosen by rule (`chooseKick`), one way for the piece. It can be seeded by the piece and
leaned by its tempo and band. The owner (2026-11-28): "default style is slight accent on 2 and 4".

| way | beats | skip | when |
|---|---|---|---|
| **the default**: a slight lean | 2 and 4 +1 dB over 1 and 3 | −6 dB under 1 and 3 | every jazz piece, unless one below fits better |
| bop | 2 and 4 +2 dB over 1 and 3 | −6 dB under 1 and 3 | hard bop, a band with horns, loud choruses |
| even (Higgins) | all alike | −5 dB | a trio, a singer |
| skip-led (Elvin) | even | the skip +1 dB, the next beat −3 dB in every other bar | modal tunes, fast and dense |
| quarters (Tony) | all, skips left out in most bars | — | 260 bpm and up |

The dB values are starting points **[E]**. As velocities they come through the calibration's
slope (~0.3 dB a unit at mezzo forte).

### 3.3 The swing and the timing

- **The ride's ratio from the tempo [C]**, where the file's off-beats are on a grid (straight
  0.5, or exactly 2/3). The owner (2026-11-28) first: swing is "triolish" (2/3 and 1/3),
  then: "Swing ratio is not always 2/3 and 1/3", with a logistic model: ratio
  1 + 1.6 / (1 + exp(0.025 (bpm − 175))), 2.4 at 100 bpm, 2.1 at 145, 1.8 at 175, 1.2 at 250,
  1.1 at 300; the skip never under 100 ms (`PJ_SWING_TOP` 2.6, `_MID` 175, `_STEEP` 0.025).
  The other parts by instrument (the owner's profiles; rhythmic friction between the parts, not one
  grid, gives swing its push):
  - keyboards by hand, blended across a split key (logistic, per key): the low hand (comping) on
    the drummer's curve topped at its own ceiling, the high hand (melody) topped lower, middle
    155 bpm, steepness 0.028. Piano 2.40 / 1.75 at C4 (width 0.25), drawbar organ 2.50 / 1.60 at
    58 (0.35), vibraphone 2.30 / 1.70 at 62 (0.22), celesta 2.00 / 1.45 at 60 (0.30). The piano
    at 145 bpm: 1.95 at E2, 1.69 at C4, 1.45 at C5;
  - horns and winds (programs 56-79) straightest, topped at 1.7 (`PJ_SWING_HORN_TOP`): 1.35 at
    130 bpm, and laid back 8 ms (`PJ_SWING_LAYBACK_MS`);
  - the rest (guitars, strings, voices): topped at 2.0 around 130 bpm (1.6 at 120, 1.4 at 145).
  Notes written at a third or two thirds of the beat (triplets) are not moved.
  Not modelled (the owner's notes): sixteenth-note swing at slow tempi (a 65 bpm groove swings as
  130), hard shuffles at 3:1 even at 130-160 bpm, double- and half-time feels (the felt pulse, not
  the written one), irregular "drunk" pockets. A played-in file keeps its own.
  - The rest of the band is not moved here (the soloists swing less than the drummer, [C]). A
    straight-written jazz file's other parts are the director's question.
- **What is swung (the gate).** `jazzPiece() || jazzBand` alone swung 81 of 184 surveyed files, Creep
  and Hero among them (a piano and a GM upright bass is in many pop files). Now also: a walking bass
  (the lowest line; a third or more of its steps a quarter to another pitch, 45 % or less quicker),
  no backbeat (snare on both 2 and 4 in under 40 % of the drummed bars), 3 ride strokes a bar. The ride
  plan and the grooves need that, or off-beats already swung in the file. A search of 5992 files: 12
  swung (9 pieces), of which jazzy002 and the Flintstones are plainly jazz; a march (blasmusi), a
  Garth Brooks file and some pop remain (tools: research/gm_compare/work/swing/).
- **The director's course**: before the song, the swing's depth x by the beat, dx/dt = (T - x) / tau,
  tau 60 ms flattening, 300 ms deepening (`swingCourse`). T: the phrase's groove x the dynamics
  (1 + 0.25 d, d the band's level against the piece's median), 0 in straight passages and in the
  last two beats. The tempo taken 0.35 s ahead.
- **Straight inside the swing**: a part's even runs (found from their spacing; heads x 1.08), ensemble
  breaks, the drummer's float before a chorus top; a breath (up to 140 ms) as the band comes back.
- **Grooves by 8 bars** (`planGrooves`): grounded on 1 and 3 (straighter), the pocket, shout (hard 2 and
  4), from the level, the bass's two-feel and the runs against the piece's own norm.
- Not built: stutters and hemiolas, the cues for them, quintuplet / septuplet grooves (3:2, 4:3).
- **The hi-hat's foot 12 ms ahead of the ride on 2 and 4 [C]** (the measured 9-28 ms). The ride
  with the bass, as written.
- **Timing spread [C]**: 2 and 4 tighter (sd 3 ms), 1 and 3 and the skips looser (sd 6 ms). The
  offsets between the parts stay under 20 ms.

### 3.4 The phrase: listening to the band

- **Following the level:** the ride's and the foot's velocities follow the band's level around them
  (the pitched parts' velocities over the last bar, as `bandVel` does for the swirls), ±4 dB, a bar's lag
  **[E]**. Under a singer or a quiet solo it comes down. When a horn solo builds, it goes up.
- **The form:** the first beat of a 4- and 8-bar phrase +1 dB. The first beat of a section or chorus
  (where the director's phrases begin after a two-bar gap or a change of lead) +2 dB, with the
  shoulder (velocity at least 112) or once in a while the bell **[E]**. The last bar before it grows
  +2 dB. With the bop way (or the default), an open hi-hat on 4 before it, in one of three such places
  (Philly Joe, [C]).
- **Head and solos:** where the file's drums move from the hi-hat to the ride (or back), that
  is kept. It is the drummer's own form.

### 3.5 Variation, so no two bars are alike

Per bar, by chance (the rates **[E]**, none published), from `Rng`:

- the skip before 1 or 3 left out (10 %);
- an extra skip, the "and" of 1 or 3 (6 %);
- a triplet on 4 into the next bar at a phrase's end (3 %);
- each stroke's velocity ±4 (the hand: about ±1 dB).

A pattern bar never three times running exactly alike. The quarters way skips nothing at up-tempo.

### 3.6 The hi-hat

- **The foot:** 2 and 4, closed (`44`), at the ride's level minus 4 dB **[E]**, following the band
  as the ride does. Softer under a singer (a breath, not a clap).
- **Half open in loud choruses** (bop, the band's level over forte for two bars): the strokes on
  1 and 3 as `46` let barely open, closed on 2 and 4 (Fidyk, [C]). This needs `HiHatPlayer` to know a
  "barely open" foot, which it doesn't yet: a velocity range of `46`, or a new key.
- **Four on the hat** at 260 bpm and up with the quarters way (Tony Williams, [C]).
- **A stick on the closed hat** (42) when the file has it is kept, with the same accents as the ride.

## 4. What to measure when it is built

- The render's beats by place (`strokes.py`): 2 and 4 over 1 and 3 by the chosen way's amount, the skip
  under them, a flat file no longer flat.
- The ratio: the rendered off-beats against the tempo, on a flat file at 100, 160, 220, 280 bpm.
- The foot's lead on the ride on 2 and 4 (onset times).
- Repetition: no bar alike three times running; the commonest bar under 10 % of the bars.
- Listening: Autumn Leaves (Standard Jazz; flat, straight), cherokee (flat 127), Easy does it
  (played in), plan off against on.

## 5. Questions for the owner

- ~~Which way by default~~: a slight accent on 2 and 4 (the owner, 2026-11-28).
- The skip's level against the beat (−6 dB to start, `PJ_RIDE_SKIP`): by ear.
- ~~Swing the other parts?~~ All straight-written jazz swung, the drums and bass together (the owner).

## 6. Sources

- Friberg, A., Sundström, A. (2002). Swing ratios and ensemble timing in jazz performance:
  evidence for a common rhythmic pattern. *Music Perception* 19(3), 333-349. Summaries:
  https://www.speech.kth.se/music/performance/Texts/ensemble_swing.htm,
  https://acoustics.org/pressroom/httpdocs/137th/friberg.html
- Honing, H., de Haas, W. B. (2008). Swing once more: relating timing and tempo in expert jazz
  drumming. *Music Perception* 25(5), 471-476. https://mcg.uva.nl/mcg-2023/papers/honing-haas-2008.pdf
- Hofmann, A., Wesolowski, B. C., Goebl, W. (2017). The tight-interlocked rhythm section:
  production and perception of synchronisation in jazz trio performance. *Journal of New Music
  Research* 46(4), 329-341.
- Nelias, C. et al. (2022). Downbeat delays are a key component of swing in jazz. *Communications
  Physics* 5, 237. https://doi.org/10.1038/s42005-022-00995-z
- Frane, A. V., Shams, L. (2017). Effects of tempo, swing density, and listener's drumming
  experience on swing detection thresholds. *JASA* 141, 4200-4208. https://doi.org/10.1121/1.4984285
- Dittmar, C., Pfleiderer, M., Müller, M. (2015). Automated estimation of ride cymbal swing ratios
  in jazz recordings. ISMIR, 271-277. Dittmar, C., Pfleiderer, M., Balke, S., Müller, M. (2018). A
  swingogram representation for tracking micro-rhythmic variation in jazz performances. *JNMR*
  47(2), 97-113. (Not read in full.)
- Butterfield, M. (2011). Why do jazz musicians swing their eighth notes? *Music Theory Spectrum*
  33(1), 3-26.
- Pedagogy: T. Bishop, "Species of ride cymbal interpretation in jazz",
  https://cruiseshipdrummer.com/2015/05/20/species-of-ride-cymbal-interpretation-in-jazz/;
  P. Wertico, https://paulwertico.com/articles/jazzridecymbal1.php; S. Fidyk, "Focus on the
  Hi-Hat", *Modern Drummer* 2012, https://moderndrummer.com/2012/01/jazz-drummers-workshop-swing-hi-hat/;
  C. Israels, https://chuckisraelsjazz.com/blogs/news/jazz-drumming-from-a-bass-player-composers-point-of-view;
  D. Maldonado, https://www.learnjazzstandards.com/blog/learning-jazz/drums/jazz-drumming-mastering-ride-cymbal-part-2/

Work files: research/gm_compare/work/ridehat (survey.py, keysonly.py, strokes.py).
