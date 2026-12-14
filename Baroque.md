# Baroque: how the players could speak the music of 1600–1750

Ideas for the director (`Director.md`, `src/director.cc`) and the players, built and still to build.
The rule over all of them: the music is **rhetoric**, a sentence spoken to someone, not a pattern
played evenly. Quantz (*Versuch*, 1752), Hotteterre (*Principes*, 1707), C. P. E. Bach (*Versuch*,
1753), Leopold Mozart (*Violinschule*, 1756), Muffat (*Florilegium secundum*, 1698) and Mattheson
(*Der vollkommene Capellmeister*, 1739) are the sources. The ear decides the sizes.

## Built

- **Good and bad notes:** the note on the beat a little louder and tongued harder, the ones
  between softer and lighter (the winds' speech, `PJ_DIRECTOR_SPEECH`).
- **Each note relaxes once spoken**; long notes are a *messa di voce*: begun softly, swelled, faded.
- **The sigh** (*Seufzer*): a stressed note falling by a step onto a weaker one is leaned on and
  slurred; its resolution is softer and lifted.
- **Breaths** where a flutist would take them, after about 5 s of running line.
- **Terraced dynamics and echoes**, Baroque detaching of short notes, and vibrato only as an
  ornament on long notes.
- **The winds' own reading** when the file has its own timing: the phrase arc and the piece's
  drama, measured by how busy it is (`PJ_WIND_ARC`, `PJ_WIND_DRAMA`).
- **Flutes** (`PJ_WIND_LEAP`, `PJ_FLUTE_TAKA`, `PJ_FLUTE_REPEAT`):
  - **High notes:** the highest note is not blown the most. Notes above the part's middle note
    are held back; an accompanying part keeps only a third of the arc.
  - **Leaps up:** tongued softly ("dah") and grown into.
  - **Trills:** tongued ta-ka.
  - **Three repeated notes opening an accompanying passage:** shaped by where the beat falls.
    - Only the first on the beat: DA-ra-da.
    - Only the third on the beat: ri-ti-DA.
    - Only the second on the beat: da-DA-da.
    - None on a beat: ti-RI-ti.
- **Dissonance and resolution** (`PJ_DIRECTOR_HARMONY`): a note struck on a beat that clashes
  with the other parts and resolves down by a step is leaned on, the sharper the clash the more:
  a minor second or major seventh most, then a tritone, a major second or minor seventh, and a
  fourth over the bass. Its resolution is softer. All the parts' accents; the speaking winds'
  level too.
- **Compound metre** found from where the notes begin (6/8, 9/8, 12/8: the dotted beats weighted).
- **Dances** (`PJ_DIRECTOR_DANCE`, Baroque):
  - sarabande: the second beat leaned on;
  - minuet: felt in one;
  - gavotte and bourrée: the half bar strong;
  - gigue: the lilt of each dotted beat's first note.
- **Trills played alive** (`PJ_TRILL_QUICKEN`, 0.2): a wind's written-out trill begins slower and
  quickens; begun on the upper note, that note is leaned on.
- ***Notes inégales*** (`-style french`, or `PJ_INEGALES=1`; `PJ_INEGALES_RATIO` 0.6): running
  eighths by step, long-short, in every part.
- **Style forced:** `-style baroque` or `-style french`.
- **A one-keyed Baroque flute** (`-inst baroque-flute`). A file's flutes are put on it by
  themselves when the director reads the piece as Baroque, or when the file name carries a
  Baroque catalogue number (BWV, HWV, TWV, BuxWV, RV), and only when every flute note is in its
  compass. `PJ_BAROQUE_FLUTE=0` never does this, and `=2` does it wherever the notes fit.
  `-reinstrument flute=...` decides instead. The instrument itself: boxwood, a cylindrical head and a contracting conical
  body, six small holes and a D# key, D4–A6, at the ensemble's pitch (A = 440). Its fork-fingered
  notes (F, G#, Bb, C and their octaves) come out about 3 dB softer than their neighbours from
  the tube itself; the whole flute is 2–7 dB softer and darker than the Boehm flute.

## Ideas

### Speech and articulation

- ***Notes inégales*** (French music; Hotteterre, Couperin): pairs of the shortest running notes
  played long-short, about 55:45 to 2:1. Only by step, not in leaps, not in Italian music. It
  needs a guess at "French" (an overture's dotted rhythms, dance names in the file's track names).
- **Over-dotting** in a French overture: the dot held longer and the short note snapped late, all
  parts together.
- **Slur patterns from the figure:** two notes slurred and two tongued in running sixteenths; a
  slur over a step and a tongue on a leap.
- **The feminine ending:** the cadence's last note soft and short after a leaned appoggiatura,
  never punched.
- **Repeated notes in general** (not only flutes, not only at a start): the strings with light
  separate strokes, the organ with each repeat clearly lifted. None of them alike.
- **The bow's rule** (Muffat, Leopold Mozart): down-bow on the bar's first note, so strong beats
  get the heavier stroke. Two up-bows in a row at a triple-metre bar's end (the *craquer*).
- **Rests speak:** the note before a rest is released, not cut. A rest after a cadence gets a
  moment more.

### Reed tonguing (the owner's notes, 2026-12-14)

The quick stepwise runs joined "tu ru" (`PJ_BAROQUE_RU`, `src/joins.cc`) reach a reed as a legato tongue, "du". By ear
the oboe took it ("possibly better (new is more colorful)") and the bassoon did not ("likely worse ... breaks here and
there"), so the bassoon's runs stayed slurred until its "du" was played as below. Neither reed had double tonguing.

Since (2026-12-14, `PJ_REED_DU`, `PJ_BSN_TURU`, `PJ_REED_DOUBLE`; MANUAL.md "The double reeds' du and double tongue"):
the breaks were not the tongue but the start under it. A "du" in a line was played as a start from silence, with that
start's practised push of the breath, which threw the bassoon's vented A3 and Bb3 into the wrong regime (up to 65 c flat,
or half partials). Now a du in a line keeps the practised slur's embouchure between its two notes with the tongue's light
touch on top, broad and soft low, light and quick high; the bassoon's run then plays as its slurred version does (no note
25 c off it, the accents +0.1 dB). The fast runs (over 8.5 notes a second) are double-tongued, the "ku"/"gu" the back of
the tongue closing the airway behind the mouth, not the reed.

By ear (2026-12-14): the bassoon's tongued Baroque run "better", the oboe's fast "du-gu" "better", the bassoon's fast
runs "slurred better"; "all of them are good and usable". So the bassoon is not double-tongued (`PJ_BSN_DOUBLE`, 0).

**The oboe**
- **Legato "du":** the tip of the tongue touches the tip of the reed while the air keeps going. A detached "tu" is
  crisp. Never an "r".
- **Fast passages:** double tonguing, "tu-ku" detached or "du-gu" legato. The "ku" sits further back in the mouth than
  a flutist's, and it easily comes out heavier or flatter than the "tu"; the player evens it.
- **Vowel:** high and narrow, "tü" / "dü".

**The bassoon**
- **Where the tongue goes:** on the edge of the lower blade, not into the opening at the tip.
- **The air is one stream, the tongue only a valve.** Pressure gathers behind the resting tongue, and its release
  neither pops nor accents the note.
- **Low register (below F2):** a broader, softer "du" on warmer, slower air, so that the reed does not chirp up an
  octave. That chirp is the likely cause of the breaks heard in the runs.
- **Tenor and high register (above G3):** a very light, quick stroke with a firmer "tü" shape, so that the notes do
  not sag flat.
- **Mouth:** an open "oh" / "aw" cavity with the jaw still.
- **Runs:** "du-du" for most of them. Where it is double tongued, "tu-ku" with the "ku" matched to the "tu" in level
  and colour.

### Harmony as dynamics (needs a chord reading)

- **Dissonance louder, resolution softer** (Quantz XVII.vi): a weight per harmony, from consonance
  to the diminished seventh, as "louder" and "more vibrato". The single biggest missing idea.
- **The cadence's weight:** a perfect cadence, a half cadence and a deceptive cadence each
  breathe differently; the deceptive one is a surprise, held a moment.
- **Hemiola** before cadences in triple metre: two bars of 3/4 felt as one bar of 3/2, and the
  stress moves with it.
- **Sequences:** each step of a sequence a little louder going up, softer going down, and never
  quite the same.
- **The bass speaks the harmony:** a harmony change in the bass gets a little weight; repeated
  bass notes under one harmony get less.

### Rhetorical figures (Mattheson, Burmeister)

- ***Exclamatio***: a leap up of a minor sixth (or any wide leap after a rest), the one place
  where a leap up *is* leaned on, unlike the flute's eased leap.
- ***Passus duriusculus***: a chromatic line falling by half steps, played legato and darkening.
- ***Suspiratio***: a rest breaking the line in mid-phrase, the voice taken away.
- ***Anabasis* and *catabasis***: a line rising grows; a line falling settles.
- **Pause and *abruptio***: a sudden general rest, held a little longer than written.

### Dances (the metre's own weights)

The dance gives the bar its weights; the director's single bar weighting could take one of these:
- **Sarabande:** the second beat leaned on, often longer.
- **Minuet:** in one, the bar's first beat light-footed, with hemiolas before the cadences.
- **Gigue:** lilting, the first of each triplet group.
- **Bourrée and gavotte:** starting on an upbeat; the half-bar pulse.
- **Courante:** shifting between 3/2 and 6/4.
- **Allemande:** a running upbeat, calm.

The dance could be detected from the metre, the tempo, the upbeat and the rhythm patterns, or
named in the file.

### Ornaments

- **Trills from the upper note, on the beat**, starting slow and quickening, and ending with a
  turn or a stop before the resolution. Cadential trills could be added where the file has none
  (`PJ_ADD_TRILLS`, off by default).
- **The long appoggiatura** taking half the main note (two-thirds before a dotted note), leaned
  on and resolved softly.
- **Mordents** on the strong notes of a bass line, and *port de voix* on rising steps.
- **A repeat's second time ornamented** or played as an echo.

### Time

- **Steady bass, free melody:** the melody moves slightly ahead or behind (*tempo rubato* in its
  old sense) while the bass keeps the time.
- **The final ritardando is short:** the last two beats, not the last two bars.
- **The *tactus***: the pulse a slow quarter or half note, with tempo choices from the time
  signature (C, ¢, 3/2, 3/8) as the period read them.

### The continuo and the ensemble

- **The harpsichord spreads its chords** (*arpeggiando*), longer chords slower, from the bass up.
  A dissonant chord gets an *acciaccatura*.
- **The organ continuo** lifts its chords before the bass's next note, and is lighter under a
  solo.
- **Balance:** treble and bass polarity. The outer voices lead and the inner parts are lighter,
  especially the second violins and violas in full textures.
- **Concertino against ripieno:** the solo group a step forward, the tutti a terrace louder.

### Sound

- **Pitch and temperament:** A = 415 and a well temperament per piece, as an option. The tuning
  per instrument exists (`-tuning`).
- **Gut strings:** less sustain and a faster bow decay than modern strings. A Baroque bow's
  natural *messa di voce* on every long note.
- **Natural horns and trumpets:** stopped notes darker; the harmonics' own tuning (the 11th and
  13th) left in where the player cannot lip them.
- **The Baroque oboe and flute:** fork-fingered notes veiled and a little softer (the
  cross-fingering's colour), from the fingering tables.

### The piano as a Baroque ensemble (the owner's notes, 2026-11-29)

The modern piano played with the harpsichord's varied articulation and a flute's or a singer's breath: weight, small contours and silence between gestures, not swells and pedal.

| Advice | Here |
|---|---|
| speaking detache by default, a spectrum of non-legato | built for every part (Baroque detaching of short notes); one degree, not a spectrum by voice |
| two- and three-note slurs: lean on the first, taper and shorten the last | the sigh (a step down) is built; slurred groups in general are not |
| dissonance leaned on, resolution released | built (`PJ_DIRECTOR_HARMONY`) |
| strong and weak beats; upbeats light and moving on | the good and bad notes, built |
| dances: the sarabande's second beat, the gigue's lilt | built (`PJ_DIRECTOR_DANCE`) |
| think across the bar line: three-note upbeats and sequences drive to the cadence | not built |
| counterpoint: the subject its own articulation, the episodes lighter | not built: no subject is found |
| a voice ending while another enters recedes | not built |
| terraces at the structure's joints, small inflections inside | terraces built (texture, echo); ritornellos are not found |
| dry by default; a shallow half pedal on long basses, broken chords, the last cadence | `-pianist` in Baroque pedals only long chords; a half pedal is not built |

First to try: taper of a voice where another enters, and the slur groups; both need the voices of a keyboard part told apart.

### Jazz and Baroque (the owner: they "can have interesting connections")

Two musics of a bass line, a shorthand of chords and players who complete them on the spot. What is built for one may serve the other:

| Baroque | Jazz | What could be shared |
|---|---|---|
| *notes inegales* (long-short by taste and tempo) | swing | one curve: the ratio by the tempo, the director's course (`swingCourse`), straight where it runs; the inegal ratio is a fixed 0.6 today |
| the figured bass, realised at the keyboard | chord symbols, comping | the comping rules (short chords, space for the lead, locked on hits) for a continuo player |
| a walking bass (Bach, Corelli) | the walking bass | the bassist's least freedom, the pulse's keeper (`Pocket.md`); Baroque spread 0 |
| the melody's rubato over a steady bass | laying back over the rhythm section | the pocket's P with B = 0: the same equation |
| good and bad notes, DA-da | da-DAH, off-beats accented | opposite signs of one weight: `planLineWeight` with its dB turned round |
| dances' own accents | 2 and 4; Latin claves | a table of weights by the metre's kind |
| the sigh, dissonance and release | blue notes, tensions resolved | `PJ_DIRECTOR_HARMONY` in jazz (none there now) |
| terraces, ritornello and episode | choruses, trading, shout | the grooves by section instead of by 8 bars |
| ornaments, *tirate* (runs into a note) | decorative runs | the run slowing into its goal is off in the Baroque, as the figures are structure; a *tirata* is an ornament and could have it, small |
| breaths in the line | breaths, space | the breath plan (`Pocket.md` 1.7) |
| hemiola at the cadence | cross rhythm, 3 over 4 | one finder of threes against the metre |

## Priorities

1. Dissonance and resolution (needs a light chord reading per beat).
2. Dance weights from the metre.
3. *Notes inégales* and over-dotting, when the piece is French.
4. The harpsichord's spread chords.
5. Trills from above, on the beat, quickening.
