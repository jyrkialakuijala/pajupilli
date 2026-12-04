# The guitar's tuning and capo, chosen for the piece (2026-12-03)

The owner, 2026-12-03: "Director could help to tune a guitar -- or if to use a 'capo' to match the key of the piece (to get
better open strings and easier slurs)", and "tuning rules could be spectral -- or could be just heuristics based on the style
and key / minor/major use of the piece, or emotionality / complexity". Built in `src/gtrtune.{h,cc}`, wired in
`src/midifile.cc` (-play), the strings in `src/guitar.{h,cc}` (`GuitarSpec::nutLoss`, `give`, `capo`), the players in
`src/guitarinst.cc` and `src/jazzguitar.cc`, the planners (`src/jazzplan.cc`, `src/riffplan.cc`, `src/guitarfit.cc`) through
`planTuning()`. Tests: `tools/test.py guitar_tunings`. Survey: `tools/gtrtune_survey.py`.

Marks: [W] a web source (URL given), [C] my calculation, [E] an estimate to be checked by ear.

## 1. What players do

1. **Drop D** (only the 6th string, E to D). Gives a heavier, darker low end, two semitones more range, and power chords under one
   finger. Early rock examples are the Beatles' "I Want You (She's So Heavy)" and Led Zeppelin's "Moby Dick" (both 1969). Later
   it became the sound of King's X, Soundgarden, the Melvins, Rage Against the Machine, Tool, Helmet and the Deftones [W]
   https://en.wikipedia.org/wiki/Drop_D_tuning; Kim Thayil on it: https://guitarworld.com/news/soundgarden-kim-thayil-drop-d-trolls.
   On the classical guitar it is "probably the most common type of re-tuning", used for a strong bass in D [W]
   https://www.classicalguitarcorner.com/drop-d-tuning-tips. It came from the lute and the classical guitar (Dowland among the
   first) [W, the Wikipedia page above]. No figure was found for how common it is in the classical repertoire.
2. **Half a step down** (Eb Ab Db Gb Bb Eb). Hendrix tuned so, and Stevie Ray Vaughan after him [W]
   https://www.guitarworld.com/features/stevie-ray-vaughan-soul-soul. The reasons given (blogs, not interviews): the singer's
   range, heavy strings (Vaughan used up to .013 on top) that still bend, and a darker sound [W]
   https://killerguitarrigs.com/complete-guide-to-eb-tuning/, https://happybluesman.com/5-reasons-use-e-flat-tuning. The 80s
   rock bands (Van Halen, Guns N' Roses) are commonly named but not verified here. **Drop C#** is Eb tuning with the 6th string
   dropped a whole step, so drop D's shapes still work [W] https://guitartuner.io/tuning/drop-csharp.
3. **DADGAD.** Davy Graham made it popular in the early 1960s (from playing along with Moroccan oud music); Pierre Bensusan
   treats it as his standard tuning; Jimmy Page used it on "Kashmir" and "Black Mountain Side" [W]
   https://en.wikipedia.org/wiki/DADGAD, https://www.guitarworld.com/lessons/dadgad-tuning-introduction. It is Dsus4, neither major
   nor minor, with drones on open strings: at home in D and G, modal and Celtic music [W]
   https://www.musicradar.com/tuition/guitars/how-to-play-dadgad-like-pierre-bensusan-222924.
4. **Open G, D, E.** Keith Richards' open G on five strings ("Brown Sugar", "Honky Tonk Women", "Start Me Up") [W]
   https://www.wikipedia.org/wiki/Open_G. Open D: Elmore James ("Dust My Broom"), Joni Mitchell, slide players [W]
   https://en.wikipedia.org/wiki/Open_D_tuning. Open E: most of Duane Allman's slide ("Statesboro Blues"). Many players keep open D
   and put a capo at 2 instead [W] https://en.wikipedia.org/wiki/Open_E_tuning, because open E raises the tension ("snap-safer"
   with the capo: https://ragajunglism.org/tunings/menu/open-e/; open D's lower tension against open E's higher:
   https://forum.gibson.com/topic/59018-do-open-tunings-hurt-your-guitar/). Raising a string a whole step adds 26 % to its tension,
   a half step 12 % [C].
5. **The capo.** Flamenco, Irish traditional, and British and American folk "frequently use a capo"; classical and jazz players
   "rarely" do [W] https://en.wikipedia.org/wiki/Capo_(musical_device). In flamenco "nearly all" players use the cejilla, at frets
   1-4 and most often 2, to match the singer, sometimes up to 9 [W] https://onlineguitaracademy.net/?p=587. Bluegrass players use
   2, 3, 4 or 1 most, 5 and 7 rarely or often depending on who answers (a forum, not a survey) [W]
   https://umgf.com/how-often-do-you-use-a-capo-t182871.html. Famous high ones: "Here Comes the Sun" capo 7 (D shapes, sounding
   A) [W] https://en.wikipedia.org/wiki/Here_Comes_the_Sun; "Hotel California" capo 7 [W]
   https://www.guitarworld.com/news/capo-songs. No real statistics on capo positions were found.
6. **Physics.** String tension goes with the square of the frequency, T = UW (2 L F)^2 / 386.4 (pounds, inches, Hz) [W]
   https://www.daddario.com/blogs/guitar/all-about-string-tension; tension chart:
   https://www.daddario.com/globalassets/pdfs/accessories/tension_chart_13934.pdf. A whole step down leaves 0.794 of the tension
   (-20.6 %), half a step 0.891 (-10.9 %) [C]. Inharmonicity B = pi^3 E d^4 / (64 T L^2): B ~ 1/T and 1/L^2 (Fletcher & Rossing
   pp. 64-65, Fletcher 1964 JASA) [W] https://www.acs.psu.edu/drussell/Demos/Stiffness-Inharmonicity/Stiffness-B.html,
   https://en.wikipedia.org/wiki/Inharmonicity. That slack strings buzz more and change their intonation is players' lore, not
   verified by a source here.
7. **What a capo does.** It shortens every string and clamps it on a padded bar. A hard pad bends the string over the fret and
   stretches it sharp, most on the wound strings; side-clamping capos pull the strings sideways unevenly [W]
   https://shubb.com/bestcapo/. Players retune after putting it on [W] https://guitarworld.com/lessons/how-to-use-a-capo-on-guitar.
   The shorter length "may alter the tone" [W, the Wikipedia capo page]. No measurement of a capo's loss of sustain was found.
8. **Nashville tuning** is not a retuning: the four low strings are replaced by a 12-string set's octave strings (D'Addario
   EJ38H) [W] https://en.wikipedia.org/wiki/Nashville_tuning, https://www.premierguitar.com/diy/exploring-nashville-tuning. Left out.
9. **The banjo:** open G (gDGBD) is standard; double C (gCGCD), sawmill / G modal (gDGCD, old-time clawhammer) and open D
   (f#DF#AD) are the others [W] https://deeringbanjos.com/pages/how-to-tune-a-banjo,
   https://www.dummies.com/article/academics-the-arts/music/instruments/banjo/double-c-tuning-on-a-banjo-155937. Double C with a
   capo at 2, for D, is very common [W] https://www.banjohangout.org/archive/406710.

## 2. What was built

**The catalogue** (`src/gtrtune.cc`): standard, halfdown, dropd, dropcs, dadgad, openg (DGDGBD), opend (DADF#AD), opene
(EBEG#BE), each with a capo at 0-7. Retuned once a piece, never in the middle of one.

**The strings** (`retuned()`), from the instrument's own spec:
- each string at its new pitch r = 2^(semitones / 12): tension x r^2, B x 1/r^2, the loss above the fundamental where it was in
  frequency (loss1 x r^e: e the spec's loss exponent), its own air loss as it was;
- the hand: a slacker string swings wider for the same hand, `give` = 1/r = sqrt(T0/T) on every stroke's depth (pluck, pick,
  the jazz pick, the pad), so its energy is the same; the bridge then takes less of a slacker string (its pull ~ T): it rings a
  little longer and its spectrum moves with the lower B. The steel guitar's drop D string: 111 N -> 88 N, B x1.26, give 1.12;
- the capo: the scale from its fret (x 2^(-c/12)), the frets above it (frets - c), the open pitch raised, the tension and B as
  the model keeps them for a fretted string; the open strings end on the capo's padded bar, x1.15 (a fret's) x
  `PJ_GTR_CAPOLOSS` (1.1) the nut's loss [E]. The fret numbers the hands use count from the capo.

**The hands.** The players read the open keys from the tuning (`m_.tuning().nut(s)`), so the string and fret chooser, the
open-string bonus, the hammer-ons, pull-offs and slides follow by themselves. The planners (the joins, the riff, the fit of a
part written for another instrument) get the part's tuning in force while they plan.

**The choice** (`chooseGuitarTuning`): costs, lower is better; standard without a capo is 0.
- *Priors* (the heuristics): each change's effort (drop D 0.35, half down 0.5, drop C# 0.8, DADGAD 0.9, open G/D 1.0, open E 1.3;
  a capo 0.3 + 0.04 a fret, + 0.3 a fret above 5); the instrument (the jazz archtop +4 for anything; nylon: no open tunings,
  half down +0.8, a capo +0.3, +0.15 in a Latin piece; the driven guitars: no open tunings or DADGAD, a capo +1.5; the clean
  electric's capo +0.5, the funk muted guitar's +0.8); the style (jazz: +2 for any tuning, +1.2 for a capo; rock: drop tunings
  -0.2, half down -0.15; folk, pop, string band, bluegrass: a capo -0.25; Latin +0.4; amped blues, major: open tunings -0.3; no
  blues or slide in the band: open tunings +0.6); the key and its mode (a capo onto the C, D, E, G, A shapes, or Dm, Em, Am in
  minor: -0.5; drop D on D -0.4; DADGAD on D -0.7 in minor, -0.2 in major; an open tuning on its own tonic -0.3, elsewhere +0.5,
  in minor +0.6 more); the mood (a dark piece, minor and slow: the lower tunings -0.15, a capo +0.03 a fret; a bright one, major
  and quick: a capo -0.03 a fret to 5); the complexity (the share of the sound off the key's scale over 8 %, and the key
  changes by 16-quarter windows: up to +1.8 for anything not standard).
- *Spectral evidence*: the whole file's pitch classes, each note weighted by its length and velocity (the bass's under C3
  apart), against each open string and its low partials (unison and octaves 1, the string's 3rd partial 0.5, the note's 3rd on
  the string 0.33, the 5ths 0.2, the 7ths' and 9ths' 0.08), less 1.2 x the clashes (semitones 1, the tritone 0.6, the whole
  tone's neighbours 0.15), and 0.25 x the clash with the tonic; the low strings weigh more (1.4 .. 0.8). x3.5 against standard's.
- *The part on the strings*: a note folded an octave costs 12 x its share (whatever the rule: a wrong octave is a wrong note);
  the share of the part's sound on open strings x3, the slurs within a position x0.8 (two single notes 1-4 semitones apart,
  close together, on one string under the 7th fret), the reach over four frets x0.5, the shifts x0.8, the hand's height x0.03:
  all against standard's, x the part's variety (its distinct keys / 8, at most 1: a part of one repeated note says little).
- A change must win by `PJ_GTR_MARGIN` (0.4).
- `PJ_GTR_RULE`: both (the sum), spectral (the effort, the folding, the part and the spectral fit; no style, key, mood or
  complexity), heuristic (the priors and the folding only).

## 3. Numbers

The test pieces (made by a script, `-play`; the open strings' share of the guitar part's sound):

| piece | chosen (both) | spectral | heuristic | on open strings | folded |
|---|---|---|---|---|---|
| folk fingerpicking in E-flat, steel | capo 1 (D shapes) | DADGAD capo 1 | standard | 3 % -> 22 % | 0 |
| folk strum in B, steel | capo 2 (A shapes) | open G capo 4 | standard | 0 % -> 15 % | 0 |
| rock riff on D2, distortion | drop D | DADGAD | drop D | 38 % -> 69 % | 25 % -> 0 |
| arpeggios in D over a D drone, steel | DADGAD | DADGAD | drop D | 42 % -> 59 % | 15 % -> 0 |
| jazz comping in Bb, archtop | standard | standard | standard | 4 % | 0 |

The collection (`tools/gtrtune_survey.py -n 60`, the first 60 files with a guitar program after a seeded shuffle of
/home/jyrki/midifiles/MIDI Collection): 133 guitar parts; the spectral and the heuristic rules disagree on 65 (49 %). The
spectral rule leaves standard on 63, the heuristic on 8, both together on 45 (34 %): the acoustic guitars 31 of 61 (mostly a
capo at 5, 3 or 1), the clean electrics 10 of 32, the driven guitars 4 of 19, the jazz archtop none of 21. The capos chosen sit
higher than players' habit (5: 12, 3: 11, 1: 9, 2: only 2, where the flamenco players' commonest is 2 [W, 1.5]): the shapes'
term does not yet prefer the commonest fret [E].

The strings: in tune with a capo within 3 c (steel at 3, nylon at 5, clean at 2: open at the capo, fretted, and high); drop D's
D2 has its 73 Hz fundamental 0-14 dB under its octave where standard folds it to D3 (50-110 dB under).

### 3.1 The keys of half down and drop D (2026-12-03)

A key table the owner pasted (players' guidance, not a source checked here) is now part of `prior()`, as small bonuses:

| tuning | major keys | minor keys | in `prior()` |
|---|---|---|---|
| half a step down, no capo | Eb Ab Db Gb (Bb a little) | Eb C F Bb (G a little) | -0.3 (-0.1): E A D G shapes; Em C#m F#m Bm shapes |
| drop D | D A G | D B A G | tonic -0.4, A -0.1 (minor -0.15), G -0.1, Bm -0.15; F and C power chords -0.05 in riffs |
| drop C# | Db Ab Gb | Bb F Eb | drop D's table a semitone lower |

Before, half down got the key's bonus only under a capo, and drop D only on D and A. The survey's 133 parts choose the same as
before: the folded low notes and the spectral fit had already decided where these keys matter (an Eb riff on Eb2 goes half
down by its fold alone). The table breaks near ties: a rock riff in G now tips to drop D (-0.04), one in Ab goes half down by
a clearer margin (-4.3 against drop C#'s -3.6; test `guitar_tunings`), B and A minor riffs stay standard by the margin 0.4. Heard 2026-12-04, the owner, of the A-flat riff (standard, then half down): "these are good sounding demos".

## 4. Open, and for the ear

Heard 2026-12-03: the owner, of the listening pairs (each piece forced to standard against the
director's choice): "auto.wav sounds better than standard.wav". The choice stays on by default.


- The margin, the weights and the capo's loss are estimates [E]: they want the owner's ear on the listening pairs.
- The capo's bar does not pull the strings sharp here (Shubb's point): the model's capo is in tune by construction.
- The spectral rule alone is bold (DADGAD for a rock riff, open G for a folk strum); the heuristic alone is shy (standard
  wherever no note folds). Their sum is the default.
- **The banjo (a plan, not built).** `src/banjoplan.cc` keeps its own open G (`kOpen[5] = {67, 50, 55, 59, 62}`), and the banjo's
  strings are not the guitar's model. To do: the same choice with the banjo's catalogue (open G; double C gCGCD; sawmill gDGCD;
  open D f#DF#AD), a capo (2 for D in double C, the commonest), the fifth string raised to match (a spike, not the capo: the
  fifth string starts at the 5th fret), the priors bluegrass open G / old-time double C and sawmill by the mode (minor or modal:
  sawmill), the same spectral fit and fold cost; the strings retuned as the guitar's are, by tension.
- Nashville tuning: not a retuning (other strings): not built.
