# nuotintaja: a recording written down as a score

A subproject of pajupilli (named by the owner, 2026-12-08): a wav file in, a MusicXML score out.
pajupilli plays scores (`src/musicxml.*`); nuotintaja goes the other way, and pajupilli checks it by
playing the result back.

State: research trials only (`trials/`). No program yet. `Transients.md`: all 189 instruments ranked by how well their starts are found under a held
harmony. `Mathematician.md`: 138 candidate
algorithms for dividing the sound, with what each assumes, and an order to try them in.

## The aim

The owner, 2026-12-08: "an approach that can produce extremely high quality musicxml files for a high
quality recording -- with particular interest to classical music", for old recordings (the 1930s)
and modern ones alike.

- **The notation is constructed from the sound alone.** No existing edition is aligned, looked up or
  copied into the output: the point is a score free of an existing MusicXML file's rights.
- **Training material only from clearly free sources:** scores made here, public-domain works encoded
  here, OpenScore Lieder (CC0). PDMX's own README reports a licence discrepancy: left out or filtered.
- **Two kinds of recording, one model.** The recording is the score played (the players, the
  instruments), then a chain of linear systems (the room; for an old recording also the microphone,
  the cutter and the disc), then noise. A modern recording is the clean case of it: stereo, full
  band, the pitch as played. A 1930s one: mono, about 100 Hz to 6 kHz, surface noise and crackle, the
  speed (so the pitch) uncertain and able to jump at a side change every four to five minutes, and
  the period's playing (portamento, wide rubato, hands not together, rolled chords, cuts).
- **Analysis by synthesis.** The score is right when pajupilli, playing it through the fitted chain,
  sounds like the recording; where it does not, the difference says where to correct. Four layers:
  hearing (the trials below), proposing (a network trained on pajupilli's renders of free scores),
  verifying (render, compare in the perceptual spectrogram, correct, repeat; the instruments' and
  the chain's parameters fitted with the notes), writing (the performance inverted, not quantised:
  a trill one note with its sign, a ritardando a marking, a repeated section repeat signs; by the
  era's practice, the playing style of the recording's own time).
- Every note and mark carries a confidence.
- Order: solo piano; voice and piano; string quartet; larger. Modern recordings first in each, the
  old ones after with the same machinery.
- Rights, as understood (not legal advice): the score reproduces the composition, whose status
  follows the composer, not the recording's age. Whether the recording used must itself be old is
  open.

## The way through

1. **The whole piece's spectrogram first.** Its tuning (A = 440..443 from the partials folded on the
   semitone grid; baroque A = 415 is a semitone under 440 and is decided from the content: the key,
   the instruments' open strings and ranges), then each band's room.
2. **Notes and room solved together.** The heard spectrogram = the notes' templates on the tuned grid
   x their activations, convolved in time with a room kernel per band (the reverberation is a linear
   system). Not a dereverberation step before transcription.
3. **A Zimtohrli-like spectrogram** as one option for the bank: rotating phasors with three leaky
   integrators (`~/zimtohrli/cpp/zimt/zimtohrli.h`, `Rotators`), the channels on the tuned semitone
   grid, time resolution finer with frequency.
4. **Played notes to beats:** `src/beatgrid.h`, with the audio's onsets as a second witness, the tempo
   kept as a tempo map.
5. **Beats to written rhythm:** the simplest division that explains the notes (tuplets, swing as
   written eighths, ties, rests).
6. **Parts, staves, voices;** key and spelling; clefs, transposing instruments.
7. **Marks read from the sound:** dynamics and hairpins, slurs and staccato, fermatas and rit.,
   ornaments folded back, pedal.
8. **The writer:** MusicXML as `src/musicxml.cc` reads it.

Stages: one line (a flute, a violin, a singer without words), the piano, small ensembles, full mixes.
Sung words are a later problem of their own.

## Measuring

- A score rendered by pajupilli, written down again, compared with the score: exact truth in every
  instrument and room.
- The written score played by pajupilli and compared with the recording (as `tools/hearrec.py`):
  works on real recordings.
- A small set of real recordings with known scores.
- Notes are scored against the *performed* times: pajupilli's playing moves notes up to 200 ms from
  the written ones.

## Trials so far (2026-12-08)

A flute and piano piece of 21 notes (`trials/mk.py`), rendered dry, in the hall (RT60 1.8 s) and in
the church (4.0 s). Distances to the dry render over 48 log bands (LSD); the residue is the level
left where the dry render is silent.

| | hall LSD | hall residue | church LSD | church residue |
|---|---|---|---|---|
| untouched | 6.5 dB | -18.4 dB | 7.5 dB | -18.6 dB |
| WPE, 2 channels, 40 taps (`wpe.py`) | 9.8 dB | -21.0 dB | 9.3 dB | -20.7 dB |
| tail taken off the STFT power (`sd.py`) | 5.2 dB | -22.0 dB | 6.1 dB | -23.8 dB |

- **WPE** (weighted prediction error, the standard blind method for a linear room) made the spectrum
  worse: a held note predicts itself as well as its reverberation does (the likely reason, not
  isolated).
- **Tail subtraction in the STFT** (each band's decay from the piece's clean straight falls, direct
  sound + an exponential tail, one pole a band) helps modestly. Its decay readings are off where an
  instrument rings longer than the room (4 s read under 100 Hz in the hall) and in the church
  (1.7..2.3 s read); early reflections are not modelled.
- **The same in rotator channels** (`rot.py`, `rot2.py`) is worse than untouched (hall 6.3 dB against
  5.5 dB in that spectrogram): a held tone in a narrow channel has no tail to subtract; the room
  shows only where notes start and end.
- **Tuning** (`sd.py`): A = 439.6 Hz read, the same dry or wet.
- **Notes and room together** (`joint.py`; free activations a frame, a shared spectral envelope):

  | | recall | precision | notes F1 | frames F1 |
  |---|---|---|---|---|
  | dry, no room kernel | 0.95 | 0.43 | 0.60 | 0.51 |
  | hall, no room kernel | 0.81 | 0.35 | 0.49 | 0.53 |
  | hall, room kernel fitted | 0.90 | 0.37 | 0.53 | 0.55 |

  The kernel gives back about two thirds of the recall the hall cost. Precision is poor even dry
  (46 notes reported for 21, the extras at harmonics of real notes). The kernel did not find the
  room (RT60 0.2..0.5 s read): the free activations take the tail themselves. Best over a sweep of
  thresholds, one short piece: indicative only.

## First trial on a real recording (2026-12-09)

Tchaikovsky's Dance of the Sugar-Plum Fairy from `~/Music/m1` (celesta over pizzicato strings; the
`m` and `p` folders hold the pieces resampled by semitones: this one sounds in D sharp minor, a
semitone under the written E minor). `trials/sugarplum/`: `bank.py` (tuning, the rotator bank on
the tuned grid), `det2.py` (starts by level), `cplx.py` (strikes by prediction failure).

- **Tuning:** +15 cents on the semitone grid: A = 443.8 Hz, or 418.9 a semitone under. The fine
  pitch is read; which semitone is not decidable from it (here the answer is the lower one).
- **Pizzicato, the four bars before the celesta (0 to 9 s):** every bass note (9 of 9, 1.106 s
  apart) and every off-beat chord (8 of 8) found by a rise of 10 dB against the channel's last
  100 ms that stays 6 dB up, peak-picked across channels. Once the celesta rings this detector
  fails (held tones' flutter fires it; re-struck ringing notes do not rise enough).
- **Celesta, its first phrase (9.6 to 17.1 s, 20 melody notes):** each channel's phasor predicted
  from its last two steps; a strike is where the prediction fails (a new sinusoid of its own phase
  arrives, whether the channel was silent or still ringing), kept if the channel still rings 40 to
  90 ms later (the hammer's click lights every high channel for a few ms and does not). 18 of the
  20 notes are among the notes found at their times, the three-note repetitions included; 16 of 20
  when the melody is taken blindly as the highest note found (twice the note before is still
  ringing above); 3 doubled detections within 0.1 s. The reference is the tune as remembered, not
  a score. The chord notes found under the melody form the expected triads (D sharp minor first).
- Not yet: lengths, the celesta's notes told from the strings' by their sound (here by register),
  anything after 18.5 s (the bass clarinet, fuller texture).

## Matching rendered notes of the obvious instruments (2026-12-09)

`trials/match/`: a library of 495 notes rendered by pajupilli (celesta, glockenspiel, xylophone,
marimba, vibraphone, tubular bells, harp, pizzicato, piano, timpani on every key of their ranges;
two crashes, open and muted triangle, snare, bass drum, two woodblocks, castanets, claves,
tambourine), each a 0.6 s picture in a semitone bank (`lib.py`). At each start found, notes are
fitted greedily and one is assumed when the bits it saves exceed its cost, 25 bits, or 10 for an
instrument found in the last 4 s (`match.py`). The test: a piece of 16 s in the hall with 162
known notes of those instruments over a held harmony of strings, horns, flute, oboe and bassoon
(`genpiece.py`), and its stems.

| | notes | found | the note, another instrument | false |
|---|---|---|---|---|
| drums alone, dry templates | 44 | 14 | 3 | 68 |
| drums alone, templates rendered in the same hall | 44 | 33 | 0 | 19 |
| celesta alone, hall templates | 16 | 7 | 5 | 11 |
| pizzicato alone, hall templates | 32 | 24 | 1 | 47 |
| everything over the harmony, hall templates | 162 | 29 | 9 | 95 |

(Of the drums' 19 false, 10 are the eight open triangle strokes read as the muted triangle: the
strokes are 0.1 s long and are damped. With those the drums are 41 of 44.)

Not reliable yet. What the trial showed:

- **The room must be in the templates.** In the hall a woodblock's click rings on as
  reverberation, and its first 160 ms tie with a piano, vibraphone or celesta note on the same
  pitch (140 to 146 bits each). With the templates rendered in the same hall the unpitched
  percussion alone is found almost whole. For a real recording that room has to be estimated
  first (`Mathematician.md` 135).
- **Pure tones tie between instruments.** A celesta's C6 scores 586 bits as a celesta, 624 as a
  marimba, 590 as a piano, 588 as a vibraphone: the pitch is right in every one, the instrument
  is not decided by a semitone bank's first 160 ms. It needs the weak upper modes, the strike's
  click and the decay; or the prior (hysteresis).
- **Low notes are a semitone or two off** (a pizzicato A1 read as G1): the low channels are too
  slow for a 160 ms footprint.
- **Under the harmony the clicks vanish from a power picture.** Castanets, woodblocks, triangle
  and snare: 0 of 36, though alone they were 34 of 36. A click adds little to a channel's power
  where a string section already sounds, and semitone channels smear it in time. The celesta
  trial found strikes under ringing tones by each channel's *prediction failure*; the templates
  should be matched to that (what the ongoing sound does not predict), and clicks in a bank with
  wide channels at the top (Zimtohrli's own spacing), the semitone bank kept for pitch.
- **Counting bits:** every time-frequency cell as an independent sample turns a small steady
  misfit into hundreds of bits and false notes; three degrees of freedom a channel and a 6 dB
  tolerance in log power were used instead. The Itakura-Saito likelihood forgives a template
  that predicts too much (a crash explained every stroke).

Not run on the real recordings yet.

## Matching what is not predicted, jointly, by a confidence queue (2026-12-09)

The three next steps of the trial above, and the owner's fourth: "a confidence priority queue to
choose one event at a time and converge to a better and better notation". In `trials/match/`:

- **Prediction failure** (`inn.py`, `inn2.py`): the bank's channels are kept as phasors in 1 ms
  steps. At a start each channel's three-step predictor is fitted on the 150 ms before it and
  frozen; the recording's next 140 ms and every candidate note go through that same filter, so a
  note is compared with what it adds to what the ongoing sound does not predict. The harmony of
  the test piece is predicted 35 to 42 dB deep under 500 Hz, 27 dB in the octave of C4, 17 dB in
  that of C5 and only 5 to 8 dB above (section vibrato and chorus).
- **A clicks' bank**: 37 channels one ERB wide, 60 Hz to 15 kHz, beside the 97 semitone
  channels. Start times found per stem rose to 41 of 42 for the drums, 29 of 32 for pizzicato
  (the low semitone channels alone were 60 to 100 ms late).
- **The key from a longer look**: the 140 ms decide the instrument and the region; the semitone
  is chosen among the instrument's neighbouring keys from 400 ms of the semitone channels
  (pizzicato A1 was read as G#1 to B1 before; right key at 3 of 29 starts before, 22 after).
- **Joint fit and queue** (`confq2.py`): at a start all candidates are fitted together
  (non-negative least squares, errors relative to the level), each anywhere in the footprint
  (instruments on one beat sound 10 to 80 ms apart). A note's worth is the bits lost when it
  alone is taken out. The surest note anywhere in the piece is assumed first; its instrument is
  then cheaper within 4 s, before and after.

Hall templates, costs 40 and 15 bits unless said; found / assumed, of the notes there:

| | notes | one at a time, in time order | queue, one at a time | queue, joint fit | joint, costs 20 and 8 |
|---|---|---|---|---|---|
| drums alone | 44 | 25 / 41 of the starts | 25 / 33 | 19 / 31 | 23 / 41 |
| celesta alone | 16 | 7 / 11 | 10 / 17 | 10 / 13 | |
| pizzicato alone | 32 | 22 / 29 | 27 / 37 | 25 / 28 | 28 / 48 |
| harp alone | 16 | 13 / 14 | 14 / 15 | 12 / 13 | |
| piano alone | 32 | 5 / 6 | 7 / 9 | 14 / 20 | |
| all obvious instruments, no harmony (stems summed) | 162 | | 26 / 73 | 20 / 32 | 40 / 72 |
| the same with the harmony 12 dB down | 162 | | 17 / 62 | 6 / 12 | 26 / 53 |
| the piece | 162 | 17 / 34 | 13 / 37 | 7 / 13 | 13 / 24 |
| the harmony alone (all false) | 0 | 3 | 5 | 0 | 1 |

(The drums' count leaves out the eight short triangle strokes read as the muted triangle.)

Still not reliable; what was learned:

- **The harmony is not what breaks it.** Each instrument alone is found mostly; all of them
  together with no harmony at all are found a quarter (40 of 162 at best). The break is several
  instruments striking on one beat. The joint fit raised precision everywhere (pizzicato alone
  25 of 28 assumed are right, the harmony alone gives no false note) but the worth of a note,
  bits lost on its removal, falls when a neighbour can cover for it, and lowering the cost buys
  recall and false notes alike (59 found, 70 false at costs 10 and 4).
- **Dry templates serve as well as the hall's in the first 140 ms** without harmony (39 against
  40 found); with the harmony they are worse (4 against 13). The room estimate matters less for
  finding than it seemed, more for the long look.
- **Hysteresis is a positive feedback.** With one note at a time, an instrument once assumed
  cheaply took every later start (a harp note at each, a crash for every triangle). In the joint
  fit it does less harm; it still needs evidence of its own, a pattern or a line, not time alone.
- **A log-power fit counts every channel alike**: a click's leakage 60 dB down over 80 channels
  outvoted a celesta's tone, which was read as castanets. The floor is now 40 dB under the
  footprint's peak and never under the context's own unpredicted level.
- **Degrees of freedom as bandwidth times duration** made the wide high channels dominate and
  the result worse (6 found, 42 false in the piece); three a channel was kept.
- A mistake of the trial itself: the first stems' sum was cut to the shortest stem (9.4 s);
  the table is from the corrected files.

On ten seconds of the real Sugar-Plum recording (dry templates, A 443.8, costs 20 and 8) the
queue's first five notes are all celesta and 14 of the 36 assumed are; marimba (6), harp (8)
and tubular bells (5) are assumed too, which do not play. The keys were not checked against a
score.

To do here: a note's worth with the others refitted without it; unpitched strokes fitted by a
few components each (a triangle stroke damped or not is one instrument); velocity layers in the
library (one velocity now); the instrument set of a piece decided first from its surest notes,
the others then excluded, not only cheaper; moves that take a note back or swap it, so the
notation can converge.

## Unidentified notes, and the first MusicXML files (2026-12-09)

The owner: "you can also come up with an 'unidentified' note with a numerically defined pitch and
spectrum for a later match". In `confq2.py`: when the queue has ended, what no named note explains
at a start is kept as up to three unnamed notes, each with its time, its pitch in numbers (the key
as a fraction and Hz, from the strongest harmonic row in the semitone channels), its spectrum over
the 134 channels, its envelope over the 140 ms and its bits; the cost of one is 40 bits. A first
later match lists the three library notes with the most alike spectrum.

Of the notes that got no name, an unnamed one stands at the right time and pitch for few yet
(`scoreu.py`): all obvious instruments together 2 of 142 on the pitch, 5 on a harmonic of it, 10
unpitched strokes caught; 4 of the 21 unnamed match nothing. Pizzicato alone: 26 of 28 unnamed
match nothing (the string's later ring read as new events). The pitch read from a harmonic row
takes a strong overtone for the note; to do: the row weighed by the template-free periodicity,
unnamed notes of like spectrum gathered into an instrument of the recording's own, with its room.

`toxml.py` writes what was found as MusicXML that pajupilli plays (`-play FILE.musicxml`): a part
an instrument, the drums one part on channel 10, the pitched unnamed notes a part of their own.
Rhythm is not read yet: the test piece goes to sixteenths at its known tempo, a real recording to
a fine grid of time as played. In `trials/match/out/`: `testpiece_mix.musicxml` (24 named notes,
13 right), `testpiece_obv.musicxml` (72, 40 right), `sugarplum_10s.musicxml` (36, unchecked).

## All instruments in the library; a first try on symphonic music (2026-12-09)

The owner: "add next tier of obviousness instruments, then all the way to less and less obvious",
then "let's try it out to find all the musical notes in complex symphonic music".

- **The library of everything** (`genall.py`, `inn2.py`): all 128 programs on every key of a usual
  range and the kit's 61 keys, in the hall: 4626 notes of 189 instruments. A naming test
  (`ident.py`: 1700 notes at another velocity, each alone, named against the whole library) is to
  give the measured order of obviousness; it was still running when this was written.
- **Mozart, Symphony No. 40, the first 22 s** (a recording from `~/Music/Mozart`, strings, then
  winds). The transient matcher with the whole library: 133 starts, 2 notes named, both wrong
  (a piano, a jazz guitar), 21 unidentified. It looks for struck and plucked starts in 140 ms;
  bowed and blown notes have none, and with 4626 notes in the library every note's worth falls,
  a like one covering for it. For this music the held harmony has to be read.
- **The held harmony, first form** (`harm.py`): the semitone channels' level in 50 ms frames
  fitted by non-negative least squares with the held spectra of the orchestra's instruments
  (violin, viola, cello, contrabass, strings, flute, oboe, clarinet, bassoon, horn, trumpet,
  timpani), a column a key; a key over 6 % of its frame starts a note, under 3 % ends it, 150 ms
  the least. 179 notes. The violas' figure (G3, B flat 3, D4) and the bass G are there; the
  melody in parts; repeated notes run together; the instrument named is mostly wrong (78 notes a
  horn's, where strings play): a held spectrum in a semitone bank does not tell a section of
  violins from a horn. Not checked against a score.
- **The tuning**: the partials lie 30 cents under the 440 grid's semitones, which reads as A 432
  or as A 455. The first estimate took 432 and every note came out a semitone high (G sharp
  minor). The bass's 101.1 Hz and the triad over it say G minor at about A 455: this copy of the
  recording sounds a good half semitone sharp. Without knowing the key the two cannot be told
  apart from the fine pitch (as with A 415 before).
- `toxml2.py` writes notes with lengths: up to four voices a part, ties over the bar lines, time
  as played on a 1/48 s grid. `out/mozart40_22s_as_fitted.musicxml` (the instruments as fitted),
  `out/mozart40_22s_strings.musicxml` (the same notes given to the strings by register).

## The naming test of all instruments (2026-12-09)

`trials/match/ident.py`, the table in `trials/match/identtab.md`. Every instrument's notes at
velocity 100 (the library has 80), every third key, each alone in the hall, named against all
4626 library notes by the first 140 ms and the key by 400 ms. 1386 notes of 174 instruments
(15 not tested: the every-third-key cut left none, or the sound effects' start was not found).

- Named right 1174 of 1386 (85 %); the key right 1186 of 1332 (89 %).
- 128 instruments are named right at 90 % or more of their notes, 27 at 50 to 90 %, 14 at 10 to
  50 %, 5 under 10 %.
- The orchestra: flute, oboe, clarinet, bassoon, trumpet, trombone, tuba, viola, timpani, harp,
  celesta, xylophone, piano 100 %; pizzicato 94 %; violin 92 % (once a fiddle); contrabass 89 %;
  cello and horn 82 %.
- The least obvious are those with a twin: strings 1 58 % (tremolo strings, strings 2), strings 2
  33 %, synth strings 25 %, drawbar organ 27 %, rock organ 33 %, saw lead 27 %, pad choir 0 %
  (a harmonica). The tubular bells 20 %, key never right (to look into).
- The key fails where the row of partials is uneven: glockenspiel 45 %, clarinet 58 %.

**This is the easy case and says little about recordings**: the same model, the same room, one
note alone; only the velocity differs. It shows the library and the fit are sound (an
instrument is told from 188 others by 140 ms) and which instruments have twins. The Mozart
trial above is the other end: none named. The order of tiers by this test: the 128 first,
the twins last; between them the test does not separate, and a harder test is needed (other
rooms, other players' instruments, under harmony).

## The end result against the original by Zimtohrli; instruments chosen greedily (2026-12-09)

The owner: "you can compare end result with zimtohrli with the original -- they are quite far away
still", and "perhaps try to greedily choose the instruments but then fit them using linear algebra
or iterative approaches".

**Zimtohrli** (`trials/match/zcmp.py`; the result moved in time to fit the original's level over
time, its level matched; pyohrli from `~/zimtohrli`):

| against the test piece without harmony | distance |
|---|---|
| all its 162 true notes written to MusicXML and played again | 0.0100 |
| what the queue found (40 right of 72) | 0.0218 |
| near silence | 0.0404 |

| against the Mozart recording (22 s) | distance |
|---|---|
| itself moved 10 ms | 0.0004 |
| near silence | 0.0233 |
| white noise at its level | 0.0280 |
| other music (the test piece) | 0.0329 |
| the held-harmony notes, instruments as fitted (A 440) | 0.0252 |
| the same notes on the strings, played at A 455 | 0.0263 |
| instruments chosen greedily (piano, horn), at A 455 | 0.0268 |

So the measure has a scale where the instruments are the library's own (a perfect notation 0.010,
silence 0.040, the result between), and on the Mozart every result is farther than silence: by
the ear's measure nothing is right there yet. The time fit itself is unsure at these distances
(it moved the renders by 0.9 to 1.8 s). This is the end-to-end number to bring down; a
transcription's floor on a real recording is not known (another orchestra, another room).

**Instruments chosen greedily, notes by least squares** (`harm2.py`): the instrument whose keys
most lower the whole excerpt's misfit is added, until the gain is under 0.4 %; then all the
notes are fitted together in turn with one tone-colour curve for the recording.

- Unbounded, it chose marimba, a synth bass, celesta, a music box: the purest tones. Any
  spectrum can be built of near-sines when their number is free.
- With at most six notes a frame (chosen one by one, refitted together): electric grand, jazz
  guitar, melodic tom, horn.
- Among the orchestra's own, the strings as one family: piano 6.8 %, harp and strings 7.9 %; with
  the tone curve fitted for each candidate the strings 7.6 %, the electric grand 5.8 %.

A held spectrum in semitone channels with a free level every frame does not name the
instrument: a piano's spectrum fits a string section as well as a violin's does. What tells
them is in time: a piano note decays, a bowed one is held and swells, has vibrato, starts
slowly. The notes must be events with an envelope (a column a note, not a frame), which is also
what splits repeated notes; and the choice of instruments must count the notes it needs
(code length), not only the misfit.

## Levels, sections and the basics, settled by Zimtohrli (2026-12-09)

The owner: "the strings should be louder -- you need to do the level fit in a way that makes
sense, and communicate something through the musicxml about the level fit (perhaps in the form of
p, mp, mf, f etc.)", then "explore the basics and do zimtohrli to find the roughly right way for
things". The Mozart opening (22 s), everything judged by Zimtohrli against the recording.

- **The scale on this recording** (`sens.py`, the recording against altered copies of itself):
  moved 250 ms 0.0015, a quarter tone up 0.0043, low-passed at 2 kHz 0.0078, a semitone up 0.0119,
  high-passed at 500 Hz 0.0182, near silence 0.0233, its own bars shuffled 0.0278. Zimtohrli
  hardly minds timing and minds spectral balance a great deal.
- **The chain** (`chain.py`): the render was 5 to 10 dB too bright above 1.4 kHz, too full at 56
  to 180 Hz, and the recording is cut off at 14 kHz (a coded copy). A smooth third-octave curve, the
  recording's long-term spectrum over the render's, is applied to the render before judging: every
  result 0.0015 to 0.002 nearer. With it the notes start to count (the result 0.0227, its bars
  shuffled 0.0285).
- **What wrong notes cost** (with the chain): two semitones up +0.0044, random times +0.0036,
  random keys +0.0034, 60 % dropped +0.0031, an octave up +0.0016, a semitone up +0.0011.
- **Tuning**: A 455 0.0260, A 440 0.0268, A 432 0.0276 (the key read from the bass was right).
- **Instruments**: the notes given to the strings by register beat the fitted names in every
  room (0.0218 against 0.0227 at best); a held spectrum cannot tell the winds from the strings yet.
- **Room**: church and concert best, studio worst (0.0222 / 0.0227 / 0.0275 before the levels).
- **Levels**: a part called "violin" was one player; the parts are now Violins, Violas, Cellos,
  Double basses and rendered as sections (`PJ_SOLO_STRINGS=section`; a one-line part is played by
  one player otherwise, whatever its name). How loud a section plays at each dynamic was measured
  (`cal.py`): pp is 12 dB under mf, ff 5 dB over, nothing quieter under pp (velocity 36). A first
  measurement was wrong twice over (the fit gave loud notes' energy to other keys; the render's
  notes drift from their written times): each note is now found where it sounds and measured by
  its total power. Each note's dynamic is the velocity that plays it as loud as its fitted power
  (`lev.py`), then fitted by rendering (`leviter.py`): the render's level over time against the
  recording's, each note moved by the difference, three rounds. The recording rises 17 dB from
  its quiet opening to the forte at 19 s; the render now follows within about 5 dB (the last
  seconds 2 to 5 dB short: the forte is the whole orchestra, the strings are at ff already).
- **In the MusicXML** every change of level is a dynamics mark (pp, p, mp, mf, f, ff, the nearest)
  with the exact level in `<sound dynamics="..."/>`, which pajupilli reads as the velocity.
- **Notes**: the reader's settings (frame 25/50/100 ms, 4 to 12 notes at once, thresholds, least
  length, splitting on a rise) are a plateau (0.0219 to 0.0237); the reader is the limit. Adding
  and removing notes by rendering (`absyn.py`) made it worse (0.0220 to 0.0243): the excess is
  fitted with spectra that do not tell a note from its overtones.

Result: `out/mozart40_22s_levels.musicxml` (172 notes, strings, dynamics marks), rendered in the
church as sections: Zimtohrli 0.0215 with the chain (near silence 0.0233, random keys 0.0255).

## One-sided level fit and the sounds still missing (2026-12-09)

No instrument can make the recording quieter, so the notes' levels are fitted one-sidedly. An
explained joule counts 1. A joule over the recording costs LAM, but only beyond TOL dB of what the
recording masks there (spread 4 dB a semitone and 1.5 dB per 20 ms forward). Each note has a gain,
a decay while held and a decay after its end. Then the residual is read for notes still missing.

- **Stems** (`stems.py`): each note is rendered alone by pajupilli (church, sections, A=455 by
  resampling, through the recording's fixed chain curve). It is taken as semitone bands in 20 ms
  frames; the STFT window is long enough to part semitones in each octave.
- **Literal play is needed:** the director acts only on pieces of 8 notes or more, so a stem was
  played literally and the score was not. Both now use `PJ_DIRECTOR=0 PJ_LINES=0`.
- **Not additive even then:** voices sharing a section, joins and seats change a note in context
  (violins −6.6 dB). Stems explain at most 48–65 % of their own full render, even smoothed
  (`ST=7` frames, ±1 semitone).
- **A note's level change** is therefore its gain fitted to the recording minus its gain fitted to
  the full literal render (`of_two.py`). A weak pull of each gain to the common one (`REG=0.2`)
  is needed; unpulled gains spread over −34..+15 dB and every such variant scored worse.
- **Missing sounds** (`of_add.py`): harmonic rows lasting 160 ms or more in the positive
  residual. Each row is tried with the strings by register and the five wind kinds, rendered
  alone with its best gain. A row is kept when it lowers the loss by more than COST 0.3.

| step | notes | explained | Zimtohrli |
|---|---|---|---|
| levels by time (before) | 172 | 0.32 | 0.02148 |
| levels by this fit (no additions) | 132–172 | | 0.0221–0.0231 |
| + 3 rounds of missing sounds, new notes at mf | 230 | 0.44 | 0.02094 |
| + fitted levels at half strength (LAM 6, REG 0.2) | 230 | | **0.02057** |
| + 2 more rounds of missing sounds | 250 | 0.42 | 0.0207–0.0212 |

The missing sounds found are the winds: 19 flute, 14 clarinet, 12 horn, 2 bassoon and 1 oboe
note, plus 10 string notes.

Cutting notes where the recording decays faster made every variant worse. In the fit, the
recording decays faster than the renders: about 25 dB/s while held and 6 dB/s after the end,
against 1 and 0 for the renders. The church still wins over the concert hall (0.0213), the hall
(0.0216), the small hall (0.0217), the studio (0.0229) and dry (0.0243).

Result: `out/mozart40_22s_onesided.musicxml`, rendered with `PJ_DIRECTOR=0 PJ_LINES=0
PJ_SOLO_STRINGS=section` in the church.

**Strings heard 17 dB too quiet (owner, 2026-12-09).** In the renders judged above, the strings already
carry the energy: violins at −3 dB of the whole, and 6–18 dB over the winds A-weighted. With pajupilli's
defaults, though, the parts were few players: one on a single line, 2–3 by the chord rules. The
section came only from `PJ_SOLO_STRINGS=section`.
- **pajupilli** (`src/director.cc` bowedVoices) now reads a plural section name ("Violins", "Cellos",
  "Double basses", "tutti", …) in an orchestra or a string ensemble as the section, before the chord
  rules. The plain render then equals the forced-section one (Zimtohrli 0.02111 with the director,
  0.02057 without).
- **Per-instrument balancing** (`balance.py`, `balance2.py`): each part rendered alone, a gain per
  part and per 2 s fitted one-sidedly, LAM 1.5 for the strings and 8 for the winds. One offset is
  chosen so that the wanted changes fit the instruments' velocity ranges. It made things worse
  (0.0207 → 0.0214–0.0216) and does not settle: about 100 notes want to go under their quietest
  velocity, and violins in the forte are already at 113–127.
- **What remains:** the dynamics are compressed. The quiet opening is 6–12 dB over the recording,
  the forte 2–5 dB under, and the forte has no double bass notes at all.

### Zimtohrli's noise, the true calibration, and losses in dB (2026-12-09, evening)

- **One render is one take.** Nudging every velocity by at most ±1 gives a wholly different render:
  the wave difference has 1.7× the signal's energy and the cells differ by ±3 dB. Bowed stick-slip at
  many seats is chaotic. Zimtohrli varies by about ±0.0003 between such takes (0.02049–0.02128 for the
  best score). Every single-render comparison before this point lies inside that noise, the
  greedy balancing's "0.02029" included. Candidates are now judged as the mean of 6 (or 12) takes,
  with the same jitter seeds for every candidate (`ev.py`; `evd.py` with the director on).
- **Stems over velocity 96 were scaled down.** pajupilli scales a file whose median velocity is
  over 96 (`PJ_PLAY_VELMEDIAN`), and a lone note is its own median. Stems now set it to 127; those
  over 96 are cached anew under `M_`.
- **The calibration rows were wrong.** They were measured as a run of notes with the director and
  the volume lines on, while every render judged plays literally. The old horn G3 row spanned 1.1 dB
  from velocity 36 to 112, and the violin's was flat from 10 to 36. They are measured again from
  literal one-note stems (`callit.py`, `cal/levels_lit.pkl`): 32–41 dB from velocity 10 to 127. The
  horn's own curve is odd in pajupilli: it is flat over 64 in the middle keys, and at G4 velocity 96
  is 4.7 dB louder than 127.
- **Losses** (`vfit.py`). The notes add in energy (what the instruments send), and the error is
  counted in energy, in dB (what is heard), or both. The variants: dB-weighted energy, dB squared
  and asymmetric, mixed, reverse Itakura–Saito, max-pooled spectra, and a direct
  log-ratio inverse. Each loss is scaled to the energy loss's size, so REG pulls equally hard.
- **How waves of random phase add** (`phase.py`). In energy, the weaker wave's energy is added on
  average: +0.4 dB at 10 dB down, +0.04 dB at 20 dB down. In dB, on average nothing is added: the
  mean dB of the sum is exactly the louder wave's (Jensen's formula), and the rest becomes flutter
  (σ 2 dB at 10 dB down). N equal waves average 2.5 dB under their energy sum. Smoothing over k
  cells brings the mean back toward the energy sum (−0.8 dB at k = 3, −0.3 dB at k = 7).
  pajupilli's notes, summed and smoothed, lie between the two rules. Two notes in one string
  part play 3.3–3.7 dB under their lone renders, because the section divides.
  Tried as a power sum (Σmᵖ)^(1/p) in the model.
- **Results**, the mean of 6 takes against the base (0.02094 literal):

  | variant | difference | ± |
  |---|---|---|
  | energy loss, half strength | −0.00002 (−0.00007 on 12 more takes) | 0.0001 |
  | dB loss, p = 2 | −0.00012 (+0.00003 on 12 more takes) | 0.0001 |
  | dB / mixed / p = 3, 4 / LP 2 | −0.00001 … +0.00045 | 0.0001 |
  | energy loss, p = 2 | +0.00027 … +0.00039 | 0.0001 |
  | missing lines added (B♭3 violas 2–7 s, D5 etc.) | +0.00012 … +0.00057 | 0.0001 |
  | energy loss, half strength, director on | +0.00029 | 0.00012 |

  No level fit beats the base. Levels lie on a plateau for Zimtohrli, under one take's chaos.
  Every addition of notes is worse. The base (`mozart40_22s_onesided.musicxml`) stays the result.
- **Still true:** the model sits 4–14 dB under the recording's loudest line (D5 at 3.5–6, 10, 13 and
  19.5–21.5 s) because overshoot is costly. Only one quiet note on 74 is written, so the melody is
  thin.

### The recording is at A = 459, and the volume lines (2026-12-10, night)

Judged as the mean of 6 takes (12 for confirmation), paired:

- **Tuning.** The recording's spectral peaks lie 15 cents over A = 455, which gives A = 458.9
  (`tunemeas`); pajupilli renders to within 2 cents of what it is asked. Rendering at 459 is
  −0.0002 (replicated twice). The whole analysis is now at 459 (`STUNE=459`: stems in `stems459/`,
  the semitone bands, the self render). The level fit at 459 is −0.00027 ± 0.00005. With a weaker
  pull of the gains toward their mean (REG 0.05; 0.2 before; 0.02 and 0 are worse), full strength,
  energy loss, LAM 6, it is **0.02039, −0.00047 ± 0.00008 against the old base on 12 fresh takes**.
  dB, mixed and power-sum losses are as good or worse at 459.
- **The volume lines cost 0.0008–0.0009 on a transcribed file.** The director stays out of this
  file, since its velocities are varied, but the volume lines still read the velocities as lines and
  accents and overwrite the fitted dynamics. With `PJ_LINES=0` the default render equals the literal
  one. Switching off the winds' own lines or the planned vibrato as well costs +0.0002 each, so
  those stay. As you would play it, the new file without the lines is **−0.00080 ± 0.00006**
  against the old file with them. Proposal for pajupilli: leave the volume lines off where the
  director stays out because the file has its own performance.
- **No better:** velocity curves per instrument (knots every 1 s, all parts iterated together, part
  renders fitted jointly): +0.00015 … +0.00028, as they lose per-note detail. Started from flat mf,
  they reach the same place in 2–3 rounds. Also no better: strings or winds ±8, two violin parts
  (+0.0012: louder strings are worse), onsets moved to the recording's rises, ghost semitone pairs
  dropped, the bass G♯ folded into G (it cancels the 459 gain), and notes added for the missing
  lines.
- **The big arc** (`arc.py`, `arc2.py`). Zimtohrli hardly weighs the loudness contour over seconds:
  all notes in a 2 s slice moved together by the slice's error against the recording scores
  +0.00003 … −0.00010 ± 0.00015, so it is neutral. The contour error falls from 3.3 dB to 1.1 dB
  after two passes. The rise from the opening to the forte becomes 16.6 dB, against the
  recording's 19.3; the last 4 s stay 2–3 dB short, because the forte notes are at 127.
- **The clarinets out:** −0.00012 ± 0.00013 and −0.00018 ± 0.00011 on two sets of takes. Their
  lines given to the oboes are worse (+0.00014). The recording is likely Mozart's first version,
  which has no clarinets. Removing the winds before 8 s is worse (+0.0003 … +0.00045).
- **No better (2026-12-10, morning):** a second fit pass at half strength (equal on 12 takes) and a
  third (+0.0004). Neither is fitting against the average of 5 self takes (+0.00067): the
  recording is one take, and a self reference averaged over takes is smoother than any real one.
  Other changes that don't help: tempo ±0.3 … 1 %, shifts of ±15 … 120 ms, and a local
  time warp from onset-envelope lags. The render measures 80–180 ms late, but Zimtohrli doesn't
  care. The missing-sound search redone at 459 is worse (+0.0009).
- **Where the error is:** Zimtohrli per 2 s slice is worst at 14–16 s (0.0289), 12–14 s and 8–10 s,
  and best at 2–4 s (0.0159). At 12–16 s the bass register is 7–15 dB under the recording and
  67/72/79 are 4–7 dB over. Neither helps: an arc per register, bass / middle / high matched per
  slice (+0.00023), or the missing bass notes added (B1/A1, C3; +0.0003). The register arc can't
  close the bass gap, because notes are missing there, and added notes keep scoring worse.
- **String sections:** full sections are right ("few" +0.00074, "one" +0.0003).
- **Result:** `out/mozart40_22s_a459.musicxml`: the A = 459 levels, the arc and no clarinets; 216
  notes in 8 parts. Listening: `/home/jyrki/pajupilli/listen/1210-nuotintaja-mozart40_22s_a459.wav` (A = 459,
  `PJ_LINES=0`, church).

## Lengths, one misplaced bass note, and what the forte wants (2026-12-10, later)

Every candidate is the mean of 6 or 12 paired takes (`bx27.py` … `bx44.py`).

- **The bass gap at 12 s was one misplaced note.** The recording's C2 (with C3, B2 over it) at
  11.9–12.6 s was 30–47 dB under in the render. The transcription had that cello C2 at 12.45 s,
  and the level fit had pushed it to the floor (velocity 10). Moved to 11.95 s at velocity 75,
  with the B♭2 notes at 13.35/13.70 s raised to 45 and the C2s at 14.40/14.65 s by 15:
  −0.00017, −0.00003, −0.00027 on three seed sets.
- **The flutes are too short.** The flutes 1.6 times longer (1.6 … 2.2 are equal) is
  −0.0001 … −0.0002. Horns keep their lengths (horns ×1.6 is +0.00011 against ×1.0). The
  bassoons and the oboe are ×1.6. ×2.0 for all winds is already +0.0003, and holding each wind
  note to its next one is +0.0003 … +0.0007.
- **No help:**
  - String lengths: all ±20 % (+0.00013 … +0.00027), violins 0.9/1.2, low strings 0.8/1.3,
    violas 1.3.
  - Repeated string notes joined (+0.0006 … +0.0008): the repeats are real.
  - Long string notes split at the recording's re-attacks (−0.00006 … +0.00043).
  - Slurs written in the MusicXML on steps in the strings (4 rules, 5 … 59 slurs; +0.00005 …
    +0.00028). `toxml2.py` can write them (`SLUR`), off.
  - Every low note's start moved to the recording's rise (+0.00004 … +0.00022).
  - One inverse step on all the low notes' velocities from their deficits (+0.00013 …
    +0.00023; neutral after the C2 fix).
  - The saturated forte notes doubled in a second violin part or the oboes (−0.00010 ± 0.00015,
    −0.00005).
  - Flute or horn levels ±3 dB after the lengthening (+0.00002 … +0.00021).
  - The notes the render plays 11–15 dB over the recording removed (3, 6, 9 notes: +0.00001 …
    +0.00046).
  - Families moved in time: winds ±40 ms, violins ±30 ms, low strings −80 … +40 ms (12 fresh
    takes: +0.00007 … +0.00017).
  - Up to 6 voices a part written, so that the 2 notes over 4 voices aren't dropped (+0.00018).
  - Everything before the forte made 2 … 6 dB quieter (+0.0002 … +0.0007). The forte measures
    5–13 dB under the recording at 19–21 s with its notes at 127, but Zimtohrli doesn't want it
    louder against the rest.
- **Result:** `out/mozart40_22s_a459b.musicxml` (`trials/match/fl16_hn1.pkl`): against
  `mozart40_22s_a459` −0.00032 ± 0.00013 on 12 fresh takes (0.01994 against 0.02025).
  Listening: `/home/jyrki/pajupilli/listen/1210-nuotintaja-mozart40_22s_a459b.wav`.

### The proposals tried: the room by its decays, a quieter judge (2026-12-11)

From `PROPOSALS.md`, the owner's top list.

- **The room read from the fastest falls** (1, 7; `decay2.py`). The 2nd-percentile slope of each
  octave band over every 0.2 / 0.4 / 0.8 s stretch is the fastest the room lets the sound fall:

  | | 500 Hz | 1 kHz | 2 kHz | 4 kHz |
  |---|---|---|---|---|
  | recording | 67/34/18 | 55/34/18 | 39/32/20 | 46/36/24 |
  | hall (1.8 s) | 50/31/19 | 43/27/18 | 41/31/21 | 43/38/32 |
  | concert (2.0 s) | 52/28/16 | 43/26/17 | 39/32/22 | 44/37/29 |
  | church (4.0 s) | 43/25/13 | 38/20/11 | 34/21/14 | 30/20/16 |

  (dB/s over 0.2/0.4/0.8 s.) The recording's room is a hall of about 1.8 s; the church falls too
  slowly in every band. **Zimtohrli still wants the church:** with the notes as they are, the hall
  is +0.00055, the church at 3.0 / 3.5 / 5.0 s +0.00033 / +0.00021 / +0.00023, the concert hall
  +0.00066. Refitting the levels in the hall (stems in the hall, `ROOM=hall`) doesn't help:
  +0.00055 at half strength, +0.00097 full. The church's tail fills notes the transcription lacks
  (proposal 7): the decay-matched room can win only when those notes are found. Nor is the church
  making up for notes too short: in the hall, every note ×1.5 or ×2, the strings ×1.5, or the strings
  held to their next note score +0.0013 … +0.0017, worse than the hall alone.
- **pajupilli: `PJ_ROOM_RT60`, `PJ_ROOM_RTHIGH`** (src/room.cc): a room's mid reverberation time
  and its ratio to the top's (3), to render a measured room in a named room's walls. Defaults as before.
  The church's treble ringing longer (ratio 2) was −0.00007 ± 0.00004 on 6 takes, −0.00002 on 12
  fresh ones: neutral.
- **A quieter judge: `PJ_NOTE_SEEDS`** (43). One velocity +1 on one violin note re-rolled the whole
  violin section to the end of the piece (3.1 dB rms in semitone bands, 5.8 dB on a note after 5 s of
  silence): the bow's noise streams ran on from note to note, and a louder note drew more numbers.
  With `PJ_NOTE_SEEDS=1` each bowed stroke draws its noise (the bow's, the bands', the f-holes',
  the turning) and its grace, double-stop and seat draws anew from its own time, and a section's
  dealing from its moment (Stream::kBowNoteNoise, kBowNoteDraws, kSectNoteSpread). A lone player's
  note after a rest is then the same (0.17 dB), an edit heals within ~6 s in the section (before: never);
  a section after a long rest still differs, through the strings' own ring (1e-8) that the next
  stroke amplifies. **The judge's noise: the takes' spread ±0.00011 → ±0.00005; a paired edit of a
  violin note ±0.00014 → ±0.00005.** On in nuotintaja's renders (`stems.LIT`; `NS=0`: off); off by
  default in pajupilli. The base is 0.01978 with it.
- **The held notes' fall as a bell** (17): the strings' strokes falling as the Classical bell
  (`PJ_BELL_UNCUED`, new in src/bassinst.cc: the bell of a stroke whose era no director tells; 0 as
  before). 0.3: +0.00012 ± 0.00011; 0.6: +0.00085; 1.0: +0.00100; 0.6 in the hall: +0.00139.
- **No mastering compressor** (27): the recording's 400 ms level spans 19.1 dB (p10–p90) against the
  render's 15.2, and its crest factor is 11.6 dB loud and quiet alike.
- **Natural horns** (210): horns in B♭ alto (B♭1's harmonics) and G (G1's) can't play 6 of the
  12 horn notes (A3 twice, F♯4, E♭4, the forte's E♭3 + C♯3 at 127). Snapped to the nearest
  harmonic: +0.00007 ± 0.00012 (+0.00008 ± 0.00006 on 12 fresh takes); dropped: +0.00030 ± 0.00014. They stand in for other sound.
- **The violas' eighths** (275): the B♭3 band is 8–28 dB under the recording at 3–6 s. The beat from
  the notes' onsets: an eighth 0.13 s (half note 115), the first downbeat 2.155 s. G3 + B♭3
  eighths over the first three bars, or on to 7.9 s with the recording's strongest viola-register
  keys, at velocity 35 or 50: +0.00014 … +0.00030. Still no.
- **pajupilli can't yet render at A = 459 directly** (100–103): our renders play at 440 and are
  resampled, which is the "resampled copy" hypothesis; its opposite needs a global A4 in pajupilli.

## kaiuton: the hall taken off, the held notes kept (2026-12-11)

The room's removal as a subproblem of its own, in `kaiuton/` (its README and its 100 proposals).

- **An exact truth.** pajupilli's `PJ_ROOM_OUT` renders one performance with the whole room, with only
  the direct paths, and with all but the late reverberation.
- **The judge.** It reads Zimtohrli to the truth, the tail left, and the held notes' level against the truth
  and against the attacks. Blind readings stand in where there is no truth, and they are checked against
  the truth.
- **WPE and spectral subtraction are the "strings removed"**, in numbers: WPE takes 10 dB off the held notes.
- **A gain learned from the pairs is the first that helps.** On pieces it never saw, it takes 8 dB of the
  tail off at Zimtohrli 0.89–0.93 of untouched, with the held notes' balance kept.

## kaikukoppa and mankeli (separate stages, 2026-12-12)

- `kaikukoppa/`: the instrument's body taken off (soundboards, resonator boxes), after kaiuton. Truth from
  pajupilli's `PJ_BODY_OUT`. See its README.
- `mankeli/`: one voice split into its vibrato (pitch curve, loudness and colour) and its flat 'sound', with
  an exact rebuild. Truth from pajupilli's `PJ_VIB_OUT`. See its README.

## Sounds without pitch or attack: the brush swoosh (the owner, 2026-12-12)

A jazz brush's swoosh (a sweep across the head, circling at a tempo) has no pitch and no transient. It is
coloured noise with a microstructure, and needs its own extraction and abstraction, not the notes'
matching. Planned as its own stage, **kahina** ("rustle"):
- **What it is:**
  - a band-limited noise, mostly 1–10 kHz, shaped by the head and the snares;
  - a slow level contour (the sweep's pressure and speed; a circle's swell at its rate);
  - a microstructure: the bristles' stick-slip grains, a density and roughness of tiny clicks, measured
    as the envelope's kurtosis and its modulation spectrum 20–200 Hz;
  - with no stable partials.
- **Extraction:** after the notes are taken, what is left is noise-like (no partial track, flat spectral
  peaks, a high spectral flatness over 100–300 ms) and has a slow level contour. That residue is fitted
  by a sweep model: start, length, a level contour of a few points, a spectral envelope at start and end
  (a few cepstral coefficients or sixth-octave levels), the circle's rate, the grain density.
- **Truth and a test set:** pajupilli's brush (`src/brush.cc`) renders swooshes with known plans (circles
  by tempo, swirl weight, flicks). Rendered alone and in a trio, the swoosh's own track is the truth.
- **In the notation:** a brush part, the sweep as a held note with a technique mark (`swirl`, `sweep`),
  its length in beats, the circle's rate if it follows the tempo. pajupilli's director then plays it from
  these.

### Applause in kahina too (the owner, 2026-12-12)

Applause is a non-musical event found in many recordings: at a piece's ends, after a solo in jazz, at an
entrance. It is kahina's kind of sound, noise without pitch, but with a different microstructure from the
swoosh:
- **Many claps,** each 5–30 ms with a broad peak at 1–3 kHz (a palm's cavity). Each person claps 2–10
  times a second, and hundreds overlap.
- **Its envelope** is a dense crackle (a high kurtosis at the 1–5 ms scale while each clap is still
  heard). The whole rises over a second or two and dies out over several seconds; cheers and whistles
  (pitched, short) ride on it.
- **In jazz,** after a solo it often runs under the music.

**Detection:**
- noise-like (no partial track, high spectral flatness);
- a spectrum broad round 1–3 kHz;
- a clap-onset density far above any instrument's note rate;
- no beat (the claps are unsynchronised; rhythmic clapping on the beat is another, musical, case).

**Abstraction:** start, end, the level contour, the clap density and the spectral centre. In the
notation: a text direction ("applause"), or removed from the music before the notes are read (the
removal is kaiuton-like: a learned gain).

**Truth:** pajupilli has hand claps (GM 39) and the band's calls (stomps, claps). An audience can be
rendered as many independent clappers in the room, each with its own hands, rate and drift, mixed
over a piece's end.

## A beat detector (2026-12-12)

nuotintaja has none yet. Rhythm is not read: the test piece goes to sixteenths at its known tempo, a real
recording to a fine time grid. The notation needs one, and so do mankeli's vibrato synchrony and the
brush's circles. Built in `tahti/` ("beat, bar"): onset strength by SuperFlux and a bar-pointer Viterbi path.
Truth comes from pajupilli's tempo map, checked against each recording. On 13 judged pieces: F 0.71,
AMLt 0.74, ALLt 0.82 (with the ternary levels). See its README.

## A string section is its own kind of instrument (the owner, 2026-12-12)

The owner believes the strings should be treated specially, as another kind of instrument, because a
section hides its individual players. A section's violins are not one violin played louder. Its players'
pitches, vibratos and bow changes differ a little, so the sound is a chorus: the partials are widened, and
no one vibrato curve, attack or bow stroke can be read from it.

What follows for nuotintaja:
- **The section is recognised and named as a section** (pajupilli's string ensemble, GM 48/49 and the
  section seats), not as one solo instrument or as several players to be separated.
- **mankeli does not warp a section by one vibrato curve.** Its vibrato is a spread, a width and a
  shimmer, not a curve. It reads as the section's character (players, their spread in pitch and timing,
  the vibratos' spread) rather than as performance data per note.
- **kaikukoppa's body removal assumes one body.** A section is many bodies, and its own learned case or
  none.
- **The notes' timing and loudness** are read as the section's centre, its attack smeared by the players'
  spread.
- **Truth:** pajupilli's string sections render with the same seats and their own streams, so the section
  and its players can each be rendered alone.

## Next

(The direction since 2026-12-14: "The aim: one inverse of one forward model", at the end.)

1. Notes as events (a start, an envelope, an end) instead of free frames, so that the tail is left
   to the room kernel.
2. Templates per instrument learned from pajupilli's own renders, against the ghost notes.
3. The performed note times out of pajupilli itself; a longer piece in all the rooms.

## The trials' files

Run in a work directory holding `t_dry.wav`, `t_hall.wav`, `t_church.wav`
(`python3 mk.py t.mid`, then `./pajupilli -play t.mid -room ROOM -o t_ROOM.wav`):
`wpe.py IN OUT`, `sd.py IN [OUT]`, `meas.py DRY FILE...`, `rot.py ROOM [channels a semitone]`
(writes `rot_ROOM.npz`), `rot2.py ROOM`, `joint.py rot_ROOM.npz D0|W 0|1 [sparsity] [tail] [show]`.

Others' work to measure against: `~/wavtomidi/wav_to_midi.py` (YourMT3).

## Long runs report their progress (2026-12-13)

The benchmarks and sweeps run through `progress/` (`progress.pmap`): a line about once a minute with jobs done, time
left and the partial result, a failing job stopping the run at once, workers at nice 19 on 3 processes by default,
and `python3 progress/progress.py` listing every run's state from outside.

## Learned front ends, our forward model as the judge (ideas, 2026-12-13)

A pipeline the owner saw posted for wind instruments has three stages:
1. Source separation with BS-RoFormer, a band-split transformer, takes out the instruments in the way.
2. A learned transcriber (MuScriptor) turns the separated track into MIDI.
3. An LLM (Codex) looks at the harmonics and the attack points and corrects the transcription's errors.

The same three steps already exist here, joined into one loop:

| their stage | here |
|---|---|
| separation in front | none in front: kuulija separates as part of the fit (NMF over pajupilli's renders of each instrument) |
| learned wav → MIDI | kuulija's NMF and note picking, explain and prune |
| an LLM reading harmonics and onsets | analysis by synthesis: render the guess with pajupilli, take the misfit and Zimtohrli |

**Where theirs is stronger.** The first guess. On real recordings a learned separator and transcriber propose far
better than library NMF. NMF's typical errors are notes assembled from another instrument's keys and harmonics
taken for notes (kierros, "Notes that must each be one key's own sound"). A model trained on real performances
seldom makes those errors.

**Where ours is stronger.** The correction. Stage 3 has no forward model: an LLM reading harmonics cannot tell
whether a corrected note sounds like the recording. A render-and-compare loop can, and it gives a number to
minimise. Separation also leaves artefacts (bleed, smeared attacks, a phasey sustain) that the transcriber then reads
as notes. That stays hidden unless the result is resynthesised and compared with the original mix, not with the
separated stem.

**The one app.** Learned models propose; pajupilli, the misfit and Zimtohrli verify and correct. (The owner, a day
later: outside models such as YourMT3 are baselines and diagnostics, not the final method; see "The aim: one inverse
of one forward model" below.)
1. **A learned transcriber as the proposer.** YourMT3 (already at `~/wavtomidi/wav_to_midi.py`), MT3 or Basic Pitch
   seeds kuulija:
   - its notes start the activations, or limit the candidate instruments and keys per frame;
   - kuulija's explain and prune then keep only the notes whose render lowers the misfit.

   This is PROPOSALS 55–56 made the default path, not only a baseline. Measure it on kierros' 54 cases against
   today's blind result (F, inst, z).
2. **Separation for what we cannot model.** A separator (BS-RoFormer or the like) in front only for parts that have
   no pajupilli instrument (voices, unknown ethnic instruments, drums in the way). The judge always compares
   against the original mix, so what the separator smears is caught.
3. **The correction stays physical.** Errors are found by the forward model's residual (where the render and the
   recording differ, in time and band), not by rules about harmonics and onsets. Rules of that kind (a note an
   octave or a twelfth above a stronger one, an onset without a high-frequency rise) can rank which notes to try
   removing first, but the misfit decides.
4. **Keep the learning busy.** Every kierros and ketju round writes rendered pairs of truth and recording (the score,
   the wav, the room, the instruments). Collect them as training data:
   - fine-tune the proposer on pajupilli's renders: notes, instruments and velocities exact, any room;
   - fine-tune the separator on its stems, which can be rendered alone.

   The forward model makes the labelled data; the learned models get better at proposing; the forward model keeps
   the last word.
5. **Where an LLM helps.** In the musical decisions over a whole piece, not in signal analysis: is a part plausible
   for its instrument and style, are doublings and voice leading idiomatic, is a 7-against-8 really a tuplet or
   rubato. These become priors or tie-breakers between transcriptions whose misfits are equal.

## The aim: one inverse of one forward model (the owner, 2026-12-14)

On the kuulija + YourMT3 combination (`kierros/seeded.py`) the owner said: "perhaps it is not a bad idea to try a
combo of kuulija and YourMT3, but I'm hoping that we would eventually be able to find more elegant solutions".

**Outside models are baselines and diagnostics, not the method.** YourMT3, separators and the like measure how far
we are, and show where kuulija loses:
- if YourMT3's notes judged by our library score high, kuulija's weakness is proposing notes;
- if even the true instruments given gain little over YourMT3 alone, the library fit itself is the limit.

They are not to become stages of the final pipeline.

**The method is one inverse of one forward model.** pajupilli renders a score in a room; nuotintaja inverts that
rendering. Every part of the solution is a part of that inverse:

1. **Our own learned inverse, trained only on pajupilli.** kierros and ketju can render any number of scores, with
   exact labels (notes, instruments, velocities, rooms). A network trained on them proposes in pajupilli's own
   instruments, not in GM classes. The fit to the forward model has the last word, and its failures become new
   training cases. One model throughout, and the learning kept busy.
2. **Notes as parametric events, not free frames.** Each note has a start, a key, a level, an envelope (leaky
   integrators) and its instrument's partials, ringing with τ = Q/(πf). The fit is regularized maximum a posteriori
   over a few hundred event parameters, with a pink-noise (1/f) prior on the residual. A note exists only as a whole
   event, so the ghosts (neighbour keys, harmonics) and the notes pieced together from another instrument's keys have
   no place to live.
3. **A code length per note (minimum description length).** The misfit plus the bits each note costs decides how many
   notes and which instruments, in one criterion. It replaces the separate thresholds (PRUNE, DROP, GAIN, the
   ghost and shadow rules). This is the price per note that choosing instruments by their notes' misfit lacked
   (kierros README, `K_NOTESEL`).

The three fit together: (1) gives the starting point, (2) is what is fitted, (3) says how much of it to keep.

**How to apply.** Prefer a change that removes a rule or a threshold by making the model or the criterion more
right, over one that adds a stage. A combination of outside tools is fine as a measurement, written up as one,
and taken out of the default path afterwards.
