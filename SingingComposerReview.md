# The singer: a composer's review (2026-12-06)

Three reviews from a composer's chair, asked by the owner ("a musical composer expert agent could review the singing related documents"): the requirements and the phrasing equation; the notated traditions (Western art, sacred, musical theatre); lead sheets, MIDI and oral traditions. Written from general knowledge; doubts marked "(to check)". Their candidates are gathered in SingerRequirements.md 2.16, the corrections applied there (P1, P8, F7, H12, H24-H27). Each review keeps its own numbering (R, R, L).

## A composer's review: the requirements and the phrasing equation

Reviewer's chair: a composer of vocal music (art song, opera, choral and sacred music, music theater, jazz and popular
songwriting, arranging for voices). Read in full: SingerRequirements.md, SingingODE.md, PracticingSinging.md,
SingingTechniques.md; SingingStyles.md's list of 267 (and its Lied, mélodie, Russian romance and recitativo secco
entries). For the notation questions I also looked at what src/musicxml.cc reads today, only to ground a few
observations (cited by line; read only). The question throughout: what does a score ask of the singer, and can these
requirements and the planned equation deliver it?

### Observations

#### What the documents do well

1. **The diagnosis is right.** "A note forgets the last one" (SingingODE.md 1) is exactly what a composer hears in
   synthesized singing. The written line is continuous; the notes are only where the line is written down. F1
   (continuity) and F3 (hairpins as lines) are the two requirements a composer would put first after correctness.
2. **The breath is treated as music, not as a gap.** B1-B3 and the plosive breath (SingingODE.md 3) are good
   craft. Composers write long phrases on the assumption that the singer knows these tricks.
3. **Style as a path through shared controls** (Y1, PracticingSinging.md 4.4, the twelve contrasts in 2.14) is
   the right abstraction. A composer writing for a jazz singer and for a Lied singer writes the same notes and
   expects different realizations.
4. **The dynamic range work** (PracticingSinging.md 1-2) is necessary. A composer who writes pp and gets mf has lost
   half the score.
5. **P8 and the singer's tuning by ear** and the passaggio drills (PG1-PG5) are serious and measurable.

#### Where the composer's view differs

6. **The documents describe the voice and the styles, not the score.** Of about 110 requirements, almost none says
   "when the score writes X, the singer does Y". The score is the composer's only channel. The requirements need a
   section that is a contract with the notation: each mark, what it means in each style family, and a check. Today
   the reading is scattered (F3, F8, Y10, the director's cues) and partly missing (below).
7. **What src/musicxml.cc reads today, as a composer would test it** (observed, not judged by ear):
   - a breath mark and a caesura are both read as portato (a detached note, line 820). A breath mark is a breath
     point the composer chose; a caesura ("railroad tracks") is a silence that stops time. Neither is a portato.
   - Of the words in a score, only cresc., dim./decresc., rit./rall./allarg./smorz., accel./string. and a tempo are
     read (lines 727-731). Not read: sotto voce, mezza voce, dolce, espressivo, parlando, senza vibrato, non vibrato,
     portamento, colla voce, a piacere, ad lib., morendo, perdendo, calando, subito, sempre, poco a poco, tenuto/riten.
     as distinct from rit., "Tempo rubato", "senza rigore", "sans rigueur", "innig", "zart", "ausdrucksvoll",
     "Tonlos" (to check whether some reach the director elsewhere).
   - "rit" as a substring also catches ritenuto (an immediate holding back, not a gradual one), and smorzando is read
     as a tempo change though it is first a dying away in level.
   - sf, sfz, fp, sfp are read (lines 710-712). Good.
8. **The phrasing equation is a performance layer, and it needs a reading layer above it.** The ODE turns targets
   into smooth, coupled motion. It does not decide where the goal of a phrase is, which syllable bears the
   appoggiatura's weight, whether this fermata is long or short, whether the singer may add a note. Those are
   discrete musical decisions that come from the score, the harmony, the text and the style. SingingODE.md 3 puts
   some of them in the director (focus, breath points, planOrnaments). The requirements should name that layer and
   its decisions explicitly, so the design does not try to make the equation's couplings stand in for them.
9. **Smoothness is not always what the composer wrote.** Composers write discontinuities on purpose: subito p,
   fp, sfz, a sudden pp after a climax (a Schubert habit), a short <> on a single note, a cut-off that is a gesture,
   the stopped spinning wheel in "Gretchen am Spinnrade". The ODE has jumps only in W (emphasis), K and V. L (the
   line) is second order with a lead, so a subito p would come out as a fast diminuendo begun early. The lead
   ("the singer prepares") is right for a hairpin's arrival and wrong for a subito: preparing a subito is the very
   thing a singer must not let the listener hear.
10. **The documents guard against too little expression, never against too much.** H1 is "flat expression"; there
    is no hazard for the ham: every phrase swelled in the middle, rubato on every bar, vibrato on every note, a
    scoop into every leap, a sob in Schubert. To a composer this is the more common failure of trained singers and
    the one that most damages trust. The brief's "too much rubato" has no requirement or hazard.
11. **Text setting is treated as diction, not as prosody already composed.** The ODE's W takes "the words' stress" from
    src/lyrics.cc. In a composed song the composer has already placed the stress by meter, duration, pitch height
    and harmony, and sometimes deliberately against the spoken stress (a hemiola, a sigh on a weak beat, an
    appoggiatura on a weak syllable). In art music the setting outranks the dictionary; in pop and jazz the singer
    re-phrases toward speech (Y7). That precedence is a requirement and it is missing.
12. **Harmony is nearly absent from the phrasing.** The focus F_part takes "the dissonances the director leans on".
    That is the right seed, but a composer's phrase is shaped mostly by harmonic tension and release: the
    appoggiatura leaned on and released, the suspension, the leading tone, the deceptive cadence that turns the
    goal away, the dominant pedal that holds tension, the final tonic that releases it. The requirements have P6 and
    P8 (tuning in the chord) but nothing that makes the harmony drive the line's weight.
13. **The ensemble is per part.** "One curve per part" is right for the soloist. Duets, backing vocals and choirs
    also need couplings between parts: breaths taken together or staggered by plan, consonants and cut-offs placed
    together, the voice with the dissonance coming forward and the one resolving receding, the inner voice yielding
    to the melody. Only the duet's vibrato meeting (P3) and Y14 touch this. Microtiming.md has the coupled-timing
    idea; the singer's equation should couple across singers too.
14. **Leadership in time runs both ways.** Y2 and F9 have the director lead and the singer follow or agree. Composers
    also write the opposite: colla voce, recitative, a piacere, cadenzas and fermatas, where the accompaniment follows
    the singer. "Planned, not live" (SingingODE.md 6) can do this, but only if the plan's order allows the singer's
    timing to be decided first and the accompaniment's derived from it.
15. **F7 (verses differ by a small seeded variation) contradicts how strophic songs are performed.** In a strophic
    song the composer repeats the music and relies on the singer to change it by the text: color, tempo, dynamics,
    the weight of words (SingingStyles.md 25 "strophic variation" says so). The difference between verses should
    come from the words and the form, with noise only as the last and smallest term. The same holds for the da capo
    (ornamented A'), the last chorus of a pop song, and a hymn's last verse.
16. **Rhythm is under-specified.** D, the timing lean, moves over 1-2 s. A singer's rhythm also has per-note agogics
    (a stressed syllable slightly long, a leading tone stretched before its resolution), consonants placed before the
    beat so the vowel lands on it, dotted rhythms kept crisp and triplets kept distinct from duplets. Nothing in the
    state or the requirements carries per-note duration choices, and nothing protects the written rhythm.
17. **The style list is broad; a few composer-central regions are thin.** Missing or merged: Nordic art song
    (Grieg, Sibelius); Czech and Slavic art song and Janáček's speech melody; Classical-era Lied (Mozart, Haydn,
    Beethoven) as distinct from Romantic; Latin American art song (Villa-Lobos, Ginastera); Japanese kakyoku and
    Chinese art song (named as missing in SingerRequirements.md 0); the choral anthem and motet as a soloist-in-choir
    setting; children's songs and lullabies as a register of their own. Each matters because composers set their
    own language's prosody in their own way.
18. **Requirements about tessitura are missing; S8 is about range and the named voice.** Composers write for a
    tessitura (where the part lies most of the time) and around a passaggio (they avoid sustaining a tenor on E4-F#4
    pp on [i], or they ask for it knowingly). A voice can have a part's range and be wrong for its tessitura.
    Transposition is standard practice for Lieder (high, medium and low editions).

### Missing or wrong

1. **No score contract.** There is no list of notations with their realization per style family and a check per
   item (see candidates R1-R12).
2. **Breath marks and caesuras misread** (observation 7). A written breath mark should be a breath point with
   priority over the singer's own; a caesura should stop time; a comma in the text is a candidate breath point,
   weaker than either.
3. **Expression terms in the score are not read** (observation 7). For a composer, "mezza voce", "sotto voce",
   "senza vibrato", "parlando" and "colla voce" are as binding as a dynamic mark.
4. **No hazard for over-interpretation.** Add one (scores: severity 4, occurrence uncertain once the equation exists,
   detection 4): "the singer adds what the composer did not write: portamento, scoops, sobs, rubato, ornaments, a
   held top note, a vibrato in a straight-tone style". Its mitigations are the fidelity rules (R2, R3).
5. **No hazard for underlay and rhythm errors.** A syllable on the wrong note, a melisma split, a word sung a beat
   late because of a parsing or timing slip: a composer stops listening at once. This is hygiene with severity 5
   and should lead the hygiene list ahead of S7 and P1. Wrong rhythm (dotted rhythms softened by the timing lean,
   triplets turned into swing) belongs with it.
6. **The weights favor expression over words for every style.** Section 7's open question 1 is the right
   question. From the composer's chair: in art song, opera recitative, music theater, chanson, folk ballad and rap
   the words weigh at least as much as the line; in vocalise, scat and melismatic chant less. The weight should be per
   style family.
7. **Y10's "clean glottal articulation" in Baroque runs is contested.** Many teachers and conductors reject
   aspirated or glottal runs (the "ha-ha-ha" fault) and want a legato run articulated by the breath and a light
   change of the folds' tension; some HIP singers use a light throat articulation (to check). The requirement should
   say "articulated, not aspirated, not smeared", with the degree by style, not "glottal".
8. **P8's just intervals need a rule for the piano.** Against a sustained equal-tempered piano third, a just third
   14 cents low beats against the piano's (to check how singers actually tune with piano; the measurements I
   recall point to a compromise near equal temperament, with expressive leading tones raised in melodic motion).
   The requirement should be: just against sustained voices, a cappella and drones; close to the accompaniment's
   own tuning against a fixed-pitch instrument; melodic leading tones and the third of a dominant raised in
   expressive solo lines by style (to check how much).
9. **Ornament rules are not in the requirements.** F8 says "written ones sung", but realizing a written ornament is
   itself a style rule: in the Baroque and Classical eras a trill begins on the upper note and on the beat; in the
   19th century often on the main note (to check by composer); a Classical grace note before an equal-length note
   is often an appoggiatura taking half its value; a short grace (acciaccatura) is before or on the beat by era;
   the final notes of a trill (Nachschlag) are written or implied. A composer trusts a singer who gets these right.
10. **Recitative is missing as a requirement.** It appears only in the landscape and in Y10. Secco recitative asks
    for speech rhythm over the written rhythm, the cadential appoggiatura on feminine endings written as two repeated
    notes (Handel, Mozart; to check the extent of the convention), the cue pickup, and the accompaniment's chords
    following the voice. Accompagnato is in time with the orchestra between free passages.
11. **Cadenzas, fermatas and ad libitum have no requirement.** F8 mentions "cadenzas at Classical fermatas". Missing:
    the length of a fermata by context (on a dominant before a cadenza, on a final chord, on a rest, a "lunga"
    fermata), the breath plan through a cadenza (it is one breath by convention in many arias, to check), the
    choice between the composer's written cadenza, a traditional one, or none.
12. **Characters inside one part are missing.** "Erlkönig" has a narrator, a father, a child and the Erlking in one
    voice; opera arias have quoted speech; ballads have dialogue. The singer needs colors per character, chosen by
    the text (quotation marks, the score's own markings) and held consistently.
13. **The text's meaning has no input.** Lied and mélodie ask for "color over volume" (WA10), which is chosen by
    what the words mean (dark word, tender word, irony). The director reads harmony and form; nothing reads the
    text's affect. Even a coarse per-phrase affect (tender, dark, bright, agitated, ironic, neutral), annotated or
    derived, would give the color controls (H, R, M, G) something to follow.
14. **The relation to the accompaniment is thin.** Y4 is balance. A composer also writes: the piano doubling the
    voice (the singer matches its pitch and rhythm, rubato only together), the piano answering the voice in the
    rests (the singer waits and stays in the phrase), interludes (the voice's breath and preparation), the pitch of
    an entry given by the accompaniment's last chord (an entry after a long rest must be in tune at once: P5).
15. **No requirement on endings.** The last note's length, its release (tapered in classical styles, held with
    vibrato in pop, cut on a beat in jazz and choral music, the final consonant placed on the written release beat),
    a song that ends unresolved ("Im wunderschönen Monat Mai") and must not sound concluded, a morendo.
16. **The documents do not say which marks the singer may override.** "Celeste Aida" ends on a B-flat marked pp
    morendo, and the tradition sings it forte (to check the details). The requirement should say: the score by
    default; a documented tradition only as a style choice the director makes and records.

### Requirement candidates

Numbered for round 2. Each has a rationale and, where possible, a check. "Score" means MusicXML or MIDI with lyrics.

#### The score contract

- **R1 The score's text, rhythm and pitches are sung as written.** Every syllable on its written note or melisma;
  every written pitch sung; no syllable early or late beyond the style's timing freedom. Rationale: underlay and
  rhythm errors are the first thing a composer hears. Check: an alignment of the rendered syllables to the score
  (vowel onsets against note times): zero misassigned syllables; vowel onsets within +-30 ms of the written time in
  strict styles, within the style's declared freedom elsewhere (numbers to check against recordings).
- **R2 A fidelity level per style.** Each style declares what the singer may change: (a) nothing beyond
  agogics and conventions (Renaissance polyphony, Lied, oratorio, choral parts); (b) ornaments and cadenzas in their
  places (Baroque da capo, bel canto repeats, Classical fermatas); (c) rhythmic re-phrasing and a few altered notes
  (Sinatra's "one or two notes", jazz standards); (d) free re-composition (gospel ad-libs, scat, taan, mawwal).
  Rationale: what a performer adds is a style's question, and the answer is a scale, not a switch. Check: count of
  sung pitches not in the score and onsets moved more than an eighth, per minute, against the style's ceiling (0 for
  level a).
- **R3 The singer never adds what the style forbids.** No portamento, scoop, sob, fall, blue note or added vibrato in
  a style or passage where it is not idiomatic or marked; no held top note the composer did not write, unless the
  director chose a documented tradition (R16). Check: per style, counts of glides over 50 cents between notes, onset
  scoops over 30 cents, vibrato extent on notes marked senza vibrato (all thresholds to check).
- **R4 Every expression mark in the score is read.** At least: dynamics including subito, sf, fp, morendo, perdendo,
  calando; hairpins including <> on one note; accents (>, ^, sf), tenuto, staccato, portato; slurs (in vocal music
  mostly the melisma's grouping, sometimes a legato phrase); breath marks, commas, caesuras; fermatas (with lunga,
  breve); tempo words including riten. as distinct from rit., a tempo, Tempo I, colla voce, a piacere, ad lib.,
  rubato; character words (dolce, espressivo, sotto voce, mezza voce, parlando, senza vibrato, non vib., portamento,
  con voce, Sprechstimme notation (x note heads), innig, zart, sans rigueur, sans nuances). Each with its effect per
  style family. Check: a test score with each mark, one per bar; each produces its measurable effect (R5-R12).
- **R5 Discontinuities are kept.** A subito, an fp, an sfz, a cut-off and a caesura arrive at their written time
  without preparation the listener can hear. Rationale: observation 9. Check: subito p: level down by at least the
  mark difference (for example 10 dB f to p, to check) within 80 ms of the written time, with no fall in the 300 ms
  before; fp: the attack at f, the p reached within 150 ms.
- **R6 A hairpin spans exactly what is written.** It starts where written, arrives where written, at the next mark's
  level; the ODE's lead may shape the arrival's settling but not move its start earlier. Check: the level's
  trajectory crosses 10 % and 90 % of the change within one beat after the start and before the end.
- **R7 Breath marks are breath points of the first rank.** A written breath mark or comma is taken (a breath may be
  a catch or plosive breath by tempo); no breath inside a slur or melisma unless the singer could not otherwise
  finish (and then it is placed before a strong syllable, never between a syllable's consonant and its vowel, never
  in the middle of a word). A caesura stops time. Check: breaths at 100 % of written breath marks; zero breaths
  inside a word; breaths inside a slur only where the breath plan proves necessity.
- **R8 Fermatas by context.** A fermata on a final chord, on a dominant before a cadenza, on a rest, over a bar line
  (a pause between sections) each has its length and release; a fermata releases with the accompaniment unless the
  voice holds over it (colla voce). Check: the director's chosen length per fermata recorded; voice and
  accompaniment release within 30 ms of each other where they share it.
- **R9 Colla voce, recitative and a piacere invert the lead.** There the singer's plan is made first and the
  accompaniment's timing follows it (chords placed after the voice's syllables, as continuo players do). Check: in
  marked passages, the accompaniment's onsets lag the voice's by a small positive amount and never lead it.
- **R10 Text-driven tempo inside recitative.** Secco recitative's written eighths are a guide: syllable lengths
  follow the language's stress and the line's sense, at near speech speed; the cadential appoggiatura is added on
  feminine endings where the period's convention applies (Handel, Mozart; to check per composer); the final cadence
  chords may come after the voice. Check: the syllable rate in secco near the language's speech rate (to measure);
  appoggiaturas present on the written repeated-note feminine endings in a Mozart recit test score.
- **R11 Ornaments realized by period.** Trill start (upper note on the beat before about 1800; main note common later,
  to check by composer), termination, appoggiatura length (half the note, two thirds before a dotted note, by the
  period's treatises, to check), acciaccatura before or on the beat by era, turn shapes; mordents and slides by
  national style (French agréments). Check: a set of written ornaments rendered and transcribed back; each matches
  the period's rule.
- **R12 Senza vibrato means it.** Where marked (or where the style is straight tone), vibrato extent under a
  threshold (for example 15 cents peak to peak, to check); where "vibrato" or "espressivo" is asked in a straight
  style, the ornamental vibrato appears on the marked note.

#### Prosody and harmony as the source of the line

- **R13 The setting's stress outranks the dictionary in composed music.** In art music the meter, durations, pitch
  peaks and harmonic weight of the setting decide which syllable leans; the lexical stress adds where the setting is
  neutral. In jazz, pop and folk the singer may move toward speech stress (Y7). Check: in a test with a deliberate
  hemiola or a weak-beat stressed syllable, the emphasis (W) follows the setting in the art style and the speech in
  the pop style.
- **R14 The harmony drives weight.** Dissonance on a strong beat (appoggiatura, suspension) is leaned on and its
  resolution released (lighter, often slightly shorter, tapered); a leading tone carries forward; a deceptive cadence
  does not release; the final tonic releases. The director gives a harmonic tension curve per beat, an input to
  F_part and to W. Check: across test phrases with appoggiaturas, the dissonant note's level exceeds its resolution's
  by a few dB (to tune by ear) and the resolution's syllable is never the louder.
- **R15 Text affect as an input to color.** A per-phrase affect label (from annotation or analysis) drives the color
  controls (larynx, rounding, mass, breathiness) within the style's limits. Rationale: Lied, mélodie, chanson,
  fado, enka ask for color over volume. Check: two verses of a strophic song with different affect differ
  measurably in brightness (alpha ratio) at equal level.
- **R16 Traditions are explicit choices.** Where a performance tradition departs from the score (an interpolated
  high note, the Allegri Miserere's top C, Celeste Aida's forte ending, a traditional cadenza), it is a named option
  the director chooses per piece, recorded in its plan; the default is the score.
- **R17 Not every phrase is an arch.** The focus curve's gain is scaled down where the composer asks for plainness
  (senza espressione, sans nuances, Tonlos, recitation tones, minimalism, chant, deadpan pop) and the generic
  "rise to the middle and fall" shape is never the default; the goal is found from the score (R14, the climax, the
  text), and a phrase without one stays level. Check: the level's variance within phrases of a chant or a "sans
  nuances" passage under a small ceiling; in a test set of phrases whose written peaks lie at the start, middle and
  end, the rendered level peaks follow the written ones.
- **R18 Agogics per note.** A stressed syllable, a leading tone before its resolution, the top of a phrase may be
  lengthened by a few percent and the time recovered nearby; in strict styles within a small budget per bar.
  Rationale: the timing lean D cannot do this. Check: the summed onset deviation over a bar stays within the style's
  budget; dotted ratios within +-10 % of written (to check), triplets distinguishable from swung eighths.
- **R19 The vowel on the beat (classical, choral, music theater); the consonant on the beat where the style puts it
  there (jazz percussive consonants, rap).** Initial consonants are moved before the note so the vowel starts on its
  time. Check: vowel onsets, not syllable onsets, on the written time within the R1 tolerance in classical renders.

#### Form

- **R20 Repetition differs by the text and the form, then by noise.** Strophic verses vary by their words' affect
  (R15) and position (the last verse heightened or hushed as the text asks); a da capo's A' is ornamented within the
  style; the last chorus of a pop song is built up (PO17). F7's seeded noise is the smallest term. Check: two
  verses with different affect differ more than two renders of one verse with different seeds.
- **R21 Endings are composed.** The final note's length, release and vibrato by style; an unresolved ending not
  sung as a cadence (no final ritardando or swell unless marked); the final consonant on the written release.
  Check: the last note's release time equals the written one within the style's tolerance; no unmarked
  ritardando over 10 % in the last bar in strict styles (to check).
- **R22 Cadenzas and ad lib.** A written cadenza is sung as written in a free tempo with one breath plan; a
  missing cadenza at a Classical fermata on a 6/4 chord is supplied only if the style's fidelity (R2) allows, short,
  in the aria's own motives and range (to check against period practice).

#### Ensemble

- **R23 Singers couple.** Duets, backing vocals and choral parts share: breaths (together at section breaks,
  staggered in long-held chords where marked or needed), cut-offs (within 20 ms, to check), final consonants (placed
  together, one consonant's worth of sound for the section, not several), vowel color (Y14), and vibrato (P3). The
  part carrying the dissonance or the melody comes forward; a part that doubles another blends under it. Check:
  cut-off spread between singers; consonant onset spread; the dissonant part's level against the others at the
  dissonance.
- **R24 The accompaniment is a partner.** Where the accompaniment doubles the voice, pitch and timing follow it
  (rubato only together); where it answers the voice, the voice waits and does not end its phrase early; before an
  entry after a long rest, the pitch is taken from the accompaniment's last harmony and lands without a search (P5).
  Check: entries after rests of more than two bars: pitch within 10 cents of target within 60 ms of the vowel onset
  (to check).
- **R25 Tuning with fixed pitch.** Against a piano or other fixed-pitch instrument sustaining the same pitch class,
  the voice stays within a few cents of the instrument; just thirds and sevenths apply against voices, drones and
  a cappella; expressive raising of leading tones in solo melodic lines only by style (to check amounts). Check:
  sustained thirds against a piano measured; a cappella barbershop sevenths near 7/4 (MT4).

#### Voice and tessitura

- **R26 The voice is chosen by tessitura, not only range.** The director computes the part's duration-weighted
  pitch profile and chooses the voice type (or a transposition, as published high/low editions do) so the tessitura
  sits in the voice's comfortable middle; the clef and the named voice decide only when the tessitura allows.
  Check: the chosen voice's comfortable range covers at least 80 % of the part's sung time (number to check).
- **R27 The passaggio as the composer wrote it.** Where a composer sustains a note at the passaggio pp (a tenor's
  E4-F#4, a soprano's E5-F#5, by voice type, to check), the voice covers or mixes as its style does, without a crack
  and without the hollow flip (PG2); where the composer writes an exposed register leap on purpose (a yodel, a
  cry), the break is kept. Check: PG1-PG4 on test phrases taken from real scores, not only scales.
- **R28 Characters within one part.** Quoted speech and dialogue in one part (Erlkönig, ballads, arias that quote)
  get distinct, consistent colors and registers per character. Check: brightness and fold mass per character
  separated more than within one character's lines.

#### The equation (input to the design phase)

- **R29 A reading layer is named.** Between the score and the ODE, a planning layer makes the discrete decisions
  (goal per phrase, breath points chosen, ornaments realized, fermata lengths, agogic budget, tradition options,
  who leads in time) and hands the ODE targets and events. The ODE does continuity, coupling and the physics; it is
  not asked to make musical choices through its couplings.
- **R30 Jump inputs for every row the score can jump.** L (subito, fp, cut-offs), A (senza vibrato starting on a
  beat), H and R (a character change), D (a caesura): each row has an event input that bypasses its lead and
  inertia. Lead time per row is zero for events marked as sudden.
- **R31 Couplings across parts.** The ODE's state includes or receives the other singers' V (breathing together),
  release times and vibrato phase; the choir and harmony singers use the same equation with a "follow" weight.
- **R32 A counterweight hazard is measured.** Alongside H1 (too flat), track over-shaping: vibrato coverage,
  portamento count, rubato magnitude, phrase-arch uniformity (the correlation of every phrase's level shape with one
  template; high correlation means a mannerism). Check: these against per-style ceilings, each with an ear check.

### Test material

Public domain where I am confident; "(to check)" where copyright depends on country or edition. Each item names
the requirements it probes.

#### Western art song

- **Schubert, "Gretchen am Spinnrade" D 118:** the climax at "und ach, sein Kuss!" with the piano stopping and
  restarting (R5, R14, R17's goal finding, R24); the hairpins over the spinning figure (R6).
- **Schubert, "Erlkönig" D 328:** four characters in one voice (R28); the child's cries rising by step each time
  (R14, R20); the final recitative "In seinen Armen das Kind war tot" (R9, R10, R21).
- **Schubert, "Gute Nacht" (Winterreise 1):** strophic with the last verse in major (R20, R15); the owner already
  uses it, which gives a baseline. **"Der Leiermann" (Winterreise 24):** plainness, no arch (R17), drone (R25).
- **Schumann, "Im wunderschönen Monat Mai" (Dichterliebe 1):** the unresolved dominant-seventh ending (R21);
  **"Ich grolle nicht"** (Dichterliebe 7): the optional high note (ossia), a written choice (R16).
- **Brahms, "Wiegenlied" Op. 49/4:** strophic, sotto voce, simple; any added portamento or vibrato swell is
  audible at once (R3, R12, R20).
- **Fauré, "Après un rêve" Op. 7/1:** legato, French nasals, the line's single climax and the return (R14, R17);
  also the owner's baseline. **Debussy, "Beau soir":** fine dynamic shading, French text stress (R13).
- **Mahler, "Ich bin der Welt abhanden gekommen":** sustained pp, long breaths, the pp ending (R5, R7, R21)
  (public domain; edition to check).
- **Richard Strauss, "Morgen!" Op. 27/4 (1894):** the long piano introduction and the entry in mid-phrase (R24),
  pp sustained high notes (R27) (to check public-domain status in each country).

#### Opera, oratorio, Baroque

- **Monteverdi, "Possente spirto" (L'Orfeo, 1609):** the print gives an ornamented line and a plain one (to check
  the exact presentation); the ideal test of R2 and R11, the composer's own ornaments against a plain reading.
- **Caccini, "Amarilli, mia bella" (Le nuove musiche, 1602):** messa di voce and esclamazione as Caccini's
  preface describes them (F6, R5); written ornaments (R11).
- **Purcell, "When I am laid in earth" (Dido and Aeneas):** the ground bass, the repeated "Remember me" (R20), the
  high G (R14), the composed sighs (R13).
- **Handel, "Lascia ch'io pianga" (Rinaldo) or "Ombra mai fu" (Serse):** da capo with an ornamented A' (R20, R2b,
  R11); "Ombra mai fu" also the opening messa di voce (F6).
- **Handel, Messiah: "Comfort ye" (accompagnato) and "Every valley":** recitative to aria (R9, R10); word painting
  on "exalted", "crooked", "plain" (R13); runs, not aspirated (Missing 7). **"There were shepherds" / "And lo, the
  angel":** secco against accompagnato.
- **Bach, St Matthew Passion, an Evangelist recitative:** text-driven tempo (R10), German diction.
- **Mozart, "Porgi amor" and "Dove sono" (Figaro), and a secco recitative from Figaro or Don Giovanni:** Classical
  appoggiaturas at feminine endings (R10, R11) and Classical restraint (R3, R12).
- **Mozart, "Là ci darem la mano":** a duet that passes the line back and forth and joins in thirds (R23).
- **Mozart, "Exsultate, jubilate" K. 165, the "Alleluia":** coloratura, the fermata cadenza (R22).
- **Verdi, "Caro nome" (Rigoletto):** the trills and the traditional cadenza (R11, R16, R22); **"Celeste Aida":**
  the pp morendo B-flat against the forte tradition (R16, R5).
- **Puccini, "O mio babbino caro" (1918):** colla voce, portamento by style (R9, R3); public domain in most
  countries (to check).
- **Delibes, "Flower Duet" (Lakmé, 1883):** two voices in thirds and crossing, breath and vibrato coupling (R23).
- **Gilbert and Sullivan, "I am the very model of a modern Major-General":** patter: diction at speed, the vowel on
  the beat (R19, W1).

#### Choral, chant, early polyphony

- **Gregorian "Victimae paschali laudes" or "Puer natus est":** text-led rhythm, straight tone, no arch (R17, R12).
- **Palestrina, "Sicut cervus":** equal voices, imitation, just thirds, shared cut-offs (R23, R25).
- **Allegri, "Miserere" in its familiar version:** the top C as a later tradition (R16) (to check which edition).
- **Bach, a four-part chorale (for example "Befiehl du deine Wege" from the St Matthew Passion):** fermatas at line
  ends as breaths, not holds, by current practice (R8, R7, R23) (to check the practice the owner prefers).
- **Tallis, "If ye love me":** English text, homophony and imitation (R23, R13).
- **"Sweet Adeline" (1903) or another early barbershop song:** ringing sevenths (R25, MT4).

#### Jazz, popular song, music theater

- **"Georgia on My Mind" (Carmichael and Gorrell, 1930):** the owner already has a bass part; ballad phrasing,
  straight tone with late vibrato (R2c, Y9), the written melody against the singer's re-phrasing. Public domain in
  the United States since 2026 (works of 1930); elsewhere to check.
- **"Body and Soul" (1930):** chromatic harmony that tests tuning to the changes (R25, P6); same status (to check).
- **"Stardust" (Carmichael, 1929):** the verse as rubato parlando, the chorus in time (R9, R13).
- **"St. Louis Blues" (Handy, 1914):** blue notes and the habanera section (R3: where bends belong and where not).
- **"Ol' Man River" (Show Boat, 1927):** legit music theater, the low bass tessitura (R26); US public domain since
  2023 (to check elsewhere).
- **Lehár, "Vilja-Lied" (Die lustige Witwe, 1905):** operetta, the hummed return, a strophic song with a chorus
  echo (R20, R23).

#### Folk and traditional

- **"Barbara Allen", "Shenandoah", "Scarborough Fair" (traditional):** plain ballad voice, many verses with the
  story moving (R20, R17, FO1); grace notes by tradition, not by a Baroque rule (R2, R11).
- **"Danny Boy" (Londonderry Air, words by Weatherly, 1913):** the high climax on the last verse's peak (R14), the
  long breath lines (R7).
- **"Deep River" (Burleigh's arrangement, 1917) and "Swing Low, Sweet Chariot":** spiritual phrasing, concert vs
  folk (R2).
- **"Amazing Grace":** a hymn sung as a congregation and as a gospel solo with runs: same notes, fidelity levels a
  and d (R2).
- **The owner's two Mandarin songs (W9):** tone against melody (W8).

#### Probes built for the purpose (short MusicXML files)

- One bar per mark: every term in R4 in turn on a sustained note and a short phrase, each with its expected effect.
- A subito p after a crescendo; an fp; a <> on one half note; a caesura; a breath mark inside a slur (R5-R7).
- The same phrase in three settings: the stressed syllable on the downbeat, on a weak beat with a long value, in a
  hemiola (R13, R18).
- An appoggiatura pair, a suspension chain, a deceptive cadence, all under one sustained line (R14).
- A two-verse strophic song with contrasting text (R15, R20).
- A sustained pp at each voice's passaggio on [i], [a], [u] (R27).
- A duet in thirds with a shared final consonant and cut-off (R23).

## A composer's review, part 2: the notated traditions

Scope: SingingStyles.md 1-58 (Western art music; sacred and chant) and 136-143 (musical theatre and cabaret), with
their entries in SingingOrnaments.md, SingingVibrato.md, SingingBreathing.md and SingingVoiceProfiles.md, read against
SingerRequirements.md. The question throughout is the composer's: where does my notation stop, where does the
performer's tradition start, and what must a singer read from my score before adding anything of their own?

A quick read of src/musicxml.cc (read only) is used where it shows what the singer gets from a score today; those points
are marked "(from the reader, to check)".

### Observations

#### 1. The score is a contract, and it differs by era in what it leaves open

From the composer's chair, the style documents describe the singer's side well, but each era also has a different deal
between page and performer. The deal decides what the singer must add and what the singer must never add:

| era or genre | what the page fixes | what the performer is expected to add | what the performer must not add |
|---|---|---|---|
| Medieval monophony (1) | pitches, often not rhythm | rhythm from the poem, light graces at line ends, the instrumental support | anything that hides the rhyme or the words |
| Ars nova, Renaissance polyphony (2, 3) | the lines | musica ficta (raised leading tones, avoided tritones), tuning, sometimes cadential groppi by one voice at a time | vibrato, ornaments in several voices at once, Romantic dynamics |
| Madrigal (5) | lines and word painting | text timing, color, tempo flexibility | added ornament (it blurs the imagery) |
| Early Baroque monody (7) | a bass and a plain line; sometimes the ornamented line printed beside it (Possente spirto) | sprezzatura, esclamazione, trillo, gruppo, passaggi on long penultimate syllables | passaggi on short or key words |
| Italian Baroque aria (8, 11, 12) | the A section plain | varied A' (more decoration toward cadences), cadential trills, one-breath cadenza at the last fermata, messa di voce, vibrato as ornament | an identical da capo; a cadenza that outruns the aria; vibrato on every note |
| French Baroque (9) | agréments by sign, much of the rest by convention | the signs realized by French rules (tremblement from above with appui, port de voix, coulé), notes inégales on stepwise even values (to check how far it applies to the voice in each source) | Italian runs and freedom (Lully reportedly disliked singers' additions) |
| Bach (10) | nearly everything, ornaments written | recitative appoggiaturas, the occasional upper-note cadential trill | anything in chorales; competing with the obbligato |
| Recitativo secco (13) | pitches and a notional rhythm | speech rhythm, appoggiaturas at most (not all) feminine endings, pauses, cue pickups | a vibrato on every syllable; metronomic eighths |
| Classical (14, 16, 17) | the melody, the dynamics, fermatas marking where | appoggiaturas, Eingänge and short cadenzas at fermatas, narrow vibrato | display in folk-like songs (Singspiel), long cadenzas in a mass |
| Bel canto (18) | melody and harmony | portamento, variazioni in the cabaletta's repeat, cadenzas, interpolated high notes | ornament that does not express the character |
| Verdi, Wagner, verismo (19-21) | almost everything, with dense marks (ppp, morendo, a mezza voce, portamento marked, accents) | traditional interpolated high notes (Verdi, verismo), sobs and parlando (verismo, by tradition), full-voice climaxes | anything in Wagner; in Verdi, overriding the marks (the classic case: the end of "Celeste Aida", marked pp morendo, traditionally sung forte) |
| Lied, mélodie, art song (25-30) | everything; the score is regarded as fixed | color, rubato agreed with the pianist, vibrato as a chosen color, verse-by-verse characterization | ornaments (Vogl's are a debated historical exception), sobs, operatic portamento; in mélodie any portamento |
| 20th century (32-34, 37) | everything, including the vocal manner (Sprechstimme, straight tone, extended techniques) | precision; the uncanny zone between speech and song in Pierrot | vibrato, scoops, portamento; any added ornament |
| Chant (38-50) | the formulas and the neumes; liturgy sets the text | rhythm by the text and the school (Solesmes or semiological), the reciting tone's pace, the cadence formula | free ornament; Western vibrato |
| Hymn, chorale, psalmody (51, 52, 58) | the tune and harmony | pointing (Anglican), breaths at line ends, verse color | ornament of any kind |
| Gospel, spirituals, CCM (53-57) | a lead sheet or an arrangement | nearly everything in the lead's line, growing through the song | runs that only show off; in concert spirituals, false dialect |
| Legit musical theatre (136) | the vocal score, sung as written | an agreed held fermata or optional high note (music director's call) | pop riffs, scoops, audible register breaks |
| Contemporary belt, pop/rock musical (137, 138) | the line; riffs often fixed in rehearsal and copied from the cast album | late vibrato, riffs at the dramatic turn, ad libs in the last chorus | riffs over story-bearing verses |
| Golden-age character, cabaret, chanson (139-141) | the tune and rhythm | how much to speak, comic timing, the button | lush vibrato and portamento except as parody |
| Barbershop (142) | the arrangement (swipes, tags, posts written) | tuning (the seventh low), the ring | vibrato on chords |

The documents carry all of this, scattered over four files. The requirements carry only a sentence of it (F8: "written
ones sung, improvised ones by style"). The table is the requirement a composer would ask for first.

#### 2. Many of the decisive conventions are relations between the voice and the harmony, not voice properties

The recitative appoggiatura exists because of the bass under it; a suspension is leaned on because it is a dissonance;
a cadential trill goes on the note that the harmony makes the penultimate; a Classical cadenza sits on the fermata over
the cadential 6/4. The singer's planner needs the harmony (the accompaniment's chords at each vocal note), not only
the vocal line. SingerRequirements.md mentions harmony only for tuning (P1, P6, P8).

#### 3. The text setting is treated as diction, not as prosody

W1-W10 are about phonemes. What a composer sets is prosody: stressed syllables on strong beats or lengthened, weak
endings (feminine endings) after the stress, punctuation in the rests, a question rising. The Lied profile (style 25,
aspect 16) has the right detail: "consonant clusters placed before the beat so the vowel lands on it", "strophic songs
vary timing per verse". Nothing in section 2 requires that the composer's own stress pattern be read and respected,
or that a mis-fitting second verse (a different syllable count or stress) be handled the way singers do.

#### 4. Within one piece the style changes by section

A Bach Passion moves recitative -> arioso -> aria -> chorale; a Mozart opera secco -> accompagnato -> aria with a
cadenza; a Singspiel spoken dialogue -> melodrama -> song; a chanson verse (parlé) -> refrain (sung); a musical
dialogue -> underscored speech -> song -> button. Y1 chooses a style per piece, from the composer's era. The documents
show that the vibrato, the breath, the rhythm's strictness and who leads (singer or conductor) all switch at these
boundaries (SingingVibrato.md 13: "singers whose arias carry full vibrato often switch to almost straight
speech-singing in recitative, and listeners take that switch as a mark of stylistic understanding").

#### 5. What the singer gets from a score today (from the reader, to check)

- Read: dynamics, wedges, the words cresc., dim., rit., rall., allarg., smorz., accel., string(endo), a tempo; tempo
  marks; slurs, ties, staccato, staccatissimo, tenuto, accent, strong accent, detached-legato; fermatas (as a span);
  trill, mordents, turns, tremolo; grace notes (with the slash); lyrics with verses and elisions; repeats, endings, da
  capo and dal segno; clef octave changes; cue notes skipped.
- Breath marks and caesuras are read as portato (the note shortened to 0.75). For a singer a breath mark is the
  composer's fixed breath, the anchor of the breath plan (B1), and a caesura is a stop that usually adds time.
- Not read as far as I can see: other expression words (mezza voce, sotto voce, dolce, espressivo, parlando, senza
  vibrato, portamento, colla voce, a piacere, ad lib., morendo, and the German and French equivalents: mit halber
  Stimme, innig, zurückhaltend, à demi-voix, retenu, cédez, serrez, sans rigueur); glissando and slide lines; notehead
  shapes (x or crossed stems for Sprechstimme, the diamond or other heads for spoken or whispered notes); the lyric's
  extend line; ossia staves and notes in parentheses; fermata shapes (short, long); editorial (bracketed or
  above-the-staff) accidentals as ficta.
- "smorz." is mapped to a slowing; it is first a dying away in loudness (it may also slow). "string" matched as a
  substring would also match a word like "strings" (to check).

#### 6. MIDI input carries none of this

Many of pajupilli's songs come as MIDI with lyric events: no slurs, breath marks, fermatas or words. The requirements
should say which decisions the singer infers when the notation is missing (breaths at rests and punctuation, melisma
grouping from the lyric events, phrase goals from the harmony), and that a score's marks override the inference.

#### 7. The documents agree on one rule the requirements do not state

Across all 66 styles reviewed, the ornament and vibrato entries say, in different words, "too much is a fault and too
little is a fault, and the line is drawn by the text". The requirements have hazards for doing too little (H1 flat
expression) but none for doing too much (an added sob, portamento in Fauré, vibrato in Pärt, a riff in Rodgers and
Hammerstein, an ornament in a chorale). For a composer the second is worse: flatness is a weak performance of my
music, an unwanted addition is someone else's music.

### Missing or wrong

1. **Missing: a score-reading layer.** No requirement says that every mark a composer can write reaches the voice with
   its meaning: expression words in Italian, German, French and English; breath marks; caesuras; fermata kinds; slurs as
   melisma grouping (in vocal notation a slur mostly shows which notes share a syllable, not an articulation); dots
   under a slur (portato, common in Lieder and recitative); portamento marks; glissandi; Sprechstimme noteheads;
   ossia notes; "spoken", "whispered", "bocca chiusa" (humming). See R1-R6.

2. **Missing: the licence to add, and a default of fidelity.** F8 says "improvised ones by style". A composer needs
   the order the other way: sing what is written; add only what the style's convention expects; improvise only where
   the style and the passage open the door (a da capo, a fermata, a cabaletta repeat, a gospel vamp, a final chorus).
   See R7-R9.

3. **Missing hazards.** Add to section 4:
   - H24, an unwanted addition: an ornament, portamento, sob, scoop, riff or vibrato where the style or the mark
     forbids it. S 5 in a Lied, mélodie, chorale, Pärt or Wagner; the composer's notes no longer the composer's.
   - H25, a convention omitted: no recitative appoggiaturas in Mozart, a da capo sung identically, no cadenza at a
     Classical fermata, a Baroque cadence without its trill. S 3; an expert hears it at once.
   - H26, a mark ignored: pp sung mf, morendo sung forte, a breath mark not breathed, a fermata not held, a rest
     filled. S 4, D 2 (measurable).
   - H27, the written rhythm distorted: rubato or speech timing applied where the style keeps time (an aria with
     orchestra, a chorale, Glass), or dotted rhythms smoothed. S 3.

4. **Wrong as written: P1 and P8, just intervals "against the chord", as a general rule.** Against a piano or organ in
   equal temperament a just major third 14 cents low beats against the keyboard's sustained third; Lied singers sing
   close to the piano (style 25, aspect 15: "Equal with the piano"). Just tuning is right a cappella, against sustained
   strings or winds, against a drone, in barbershop (the seventh near 7:4) and in Renaissance polyphony; Pythagorean
   fifths and high leading tones in ars nova and in melodic (expressive) intonation; equal temperament with the band in
   a cappella pop (style 143). And a cappella just tuning drifts (the comma problem): a choir that tunes every chord
   pure may end a piece flat or sharp against where it began. The requirement needs the accompaniment, the style and
   a drift limit. See R14-R16.

5. **Wrong in emphasis: F7, verses "differ only by what the music asks and a small seeded variation".** In the Lied
   and in hymnody the verses differ by what the words ask (style 25: "identical music for verses given different
   color, tempo and diction per stanza so the story moves on"; style 52: "dynamics and tone changing with the text from
   verse to verse"). In the da capo aria the return must differ. Consistency is right for repeated performances of the
   same verse, not for different verses. See R10.

6. **Incomplete: Y1, style from the composer's era.** Era is not enough: genre (aria, recitative, chorale, Lied),
   national style (French against Italian Baroque, Viennese against G&S operetta), section (R11) and the singer's role
   in the texture (soloist, one-to-a-part, choir, quartet) choose the path. Composers' names are already in the reader
   (the era lists in src/musicxml.cc); recitative, chorale and aria are not detected.

7. **Incomplete: S1, dynamics in dB at mid-voice.** For a composer, marks are relative to the register and to the
   voice type: a soprano's f at C4 is weaker than her p at A5 in absolute level; a tenor's pp on a high B-flat is voix
   mixte, not a quiet chest voice (style 22, 19: "Verdi's marked ppp high notes sung in a thinned mix"). Marks also
   carry intent beyond level: subito p, fp, sf on a voice, "<>" over a short group in Schumann and Brahms (which also
   lingers, to check), Schubert's long ">" marks (accent or diminuendo, debated by editors, to check). See R12.

8. **Missing: the harmony as an input to the phrase.** F2's focus curve comes from the director. A composer would add
   that the goal of a phrase is often the harmonic arrival or the dissonance before it, not the highest note, and
   that appoggiaturas and suspensions lean and resolve (stress on the dissonance, release into the resolution). See
   R13.

9. **Missing: ensembles written by a composer.** The requirements cover lead plus harmony singers and leave the choir
   aside. The notated traditions are full of ensemble writing where each part has its own role at once (the Rigoletto
   quartet, the Act 2 Figaro finale, madrigals one to a part, Bach's four-part chorales, barbershop, Anglican chant):
   shared pulse and tuning, consonants together, the melody voice above the inner voices, entries in imitation brought
   out (style 3: "each line enters with the point of imitation at the same weight"). See R20-R22.

10. **Missing: free-rhythm and recitation notation.** Chant, psalm tones, Anglican chant, recitative and Sprechstimme
    are written with notes whose durations are guides, stemless noteheads or one reciting note under many syllables.
    The singer must time these from the text. See R17.

11. **Missing: the passaggio as the composer writes around it.** S6 asks for register unity. Composers set open vowels
    on high held notes, avoid sustained notes on the passaggio, give an ossia for a high note, or mark a high pp that
    asks for a lighter mechanism. The singer must sing the written pitch on the written word: vowel modification may
    not change the word beyond recognition on a word the composer painted (style 25, aspect 12: "colour changes chosen
    by text, not pitch"). See R18-R19.

12. **Mis-prioritized: words.** Open question 1 asks whether words weigh most in a Lied. From the composer's chair, yes,
    and in recitative, mélodie, Singspiel, patter, cabaret, chant and psalmody too: in roughly half of the 66 styles
    reviewed here the text is the music's reason. A per-style weight (text against line against tone) is the honest
    answer, not one global x1.5.

13. **Missing: the relation to the accompaniment beyond rubato.** Who leads changes by passage (the singer in
    recitative and at colla voce, the conductor in the aria); an instrument doubling the voice sets the tuning and the
    articulation (Verdi's and Puccini's unison climaxes, Bach's obbligati); a piano interlude is the singer's breath and
    must not be covered by an audible intake; the final note against the postlude. See R23-R25.

14. **Missing: musical theatre's own score conventions.** "Colla voce", "ad lib.", "vamp" (repeat until the singer
    enters), "safety", "spoken" or "(spoken in rhythm)", "freely", the button ending, dialogue over underscoring, and
    the key change into the last chorus. See R26-R27.

15. **Small but real: the breath mark read as portato** (from the reader, to check). It shortens the note as a breath
    would, but it does not tell the breath plan that the composer put a breath here. A caesura adds time; portato does
    not.

### Requirement candidates

Each: the requirement, a short rationale, and a check where one can be measured. Numbers are new; the cross references
are to SingerRequirements.md.

#### Reading the score

1. **R1 Every mark reaches the singer with its meaning.** Dynamics, hairpins, accents (accent, marcato, tenuto,
   sforzando, fp), staccato and portato (dots under a slur), slurs, ties, fermatas, breath marks, caesuras, grace notes,
   trills, turns, mordents, glissando and slide lines, noteheads (x, diamond, slashed), ossia, and lyric extend lines.
   *Rationale:* the composer's only channel. *Check:* a test score with each mark once, on a sung part; the render's
   pitch, level and timing track show each mark's effect at its note (one assertion per mark in tools/test.py).

2. **R2 Expression words in four languages.** A table from the word to its effect on the singer: mezza voce / mit halber
   Stimme / à demi-voix; sotto voce; dolce, dolcissimo, doux; espressivo, con espressione, innig, ausdrucksvoll;
   parlando, quasi parlando, quasi recitativo; senza vibrato, non vibrato, (molto) vibrato; portamento; colla voce, colla
   parte; a piacere, ad lib., senza misura, sans rigueur, frei; morendo, smorzando, perdendosi, en mourant; rit., rall.,
   allargando, zurückhaltend, retenu, cédez; accel., stringendo, serrez, en animant, drängend; a tempo, Tempo I;
   bocca chiusa, à bouche fermée, gesummt; gesprochen, parlé, spoken; whispered, geflüstert, chuchoté. *Rationale:*
   composers in all four languages write these to the singer; most change the voice, not only the level. *Check:* each
   word on a held phrase changes the measured quantity it names (mezza voce: level and the 2-4 kHz band down, closure
   kept; senza vibrato: extent under ±10 cents; morendo: level falling to the end, tempo slightly slower).

3. **R3 The breath mark is the breath plan's fixed point; a caesura is a silence.** At a breath mark the singer
   breathes, taking the time from the note before; at a caesura the music stops, by default for a short time in tempo
   (to be refined by style). *Rationale:* B1 plans breaths; the composer's marks override the plan. *Check:* every
   breath mark has an intake in the render; no intake elsewhere inside a slur.

4. **R4 Slurs in a vocal part are read as syllable groups.** Notes under one slur on one syllable are one vowel: no
   new onset, no consonant, no re-attack beyond the style's articulation of runs (light glottal articulation in Baroque
   and bel canto coloratura, legato elsewhere). Where the lyrics and the slur disagree, the lyrics win. *Check:* within
   a melisma, no consonant and no level drop deeper than the style's run articulation (a number per style).

5. **R5 Fermatas classified by context.** Over the cadential 6/4 in a Classical or Baroque aria: a cadenza place (R8);
   over a dominant before a return: an Eingang place; at a chorale line end: a line-end breath (held or not by the
   director's choice, a debated practice); over a rest: a silence; on the final chord: a hold that the director ends;
   in musical theatre: the conductor's hold, often with the button after. *Rationale:* the same sign means five things.
   *Check:* a test file with each kind; the render shows a cadenza, a lead-in, a breath, a silence and a hold.

6. **R6 Grace notes realized by era.** Baroque and Classical small-note appoggiaturas long, on the beat and stressed
   (by the usual rule half the main note's value, two thirds of a dotted one; to check against C. P. E. Bach and Leopold
   Mozart); slashed graces short; 19th-century graces short and, by context, before the beat (to check); French
   agréments by their signs. Trills by era: upper-note start with an appui in Baroque and Classical music, main-note
   start from about the 19th century (to check), the written termination sung, the rate accelerating in long trills.
   *Check:* onset time and length of the grace's pitch against the main note, per era; the first pitch of each trill.

#### The licence to add

7. **R7 Fidelity first.** The written pitches, rhythms, words and marks are sung as written unless a rule of the
   piece's style (R8) or a mark (ad lib., a piacere, ossia) opens a choice. *Rationale:* the condition for a composer's
   trust. *Check:* on a style-0 score (a Lied, a mélodie, a chorale, Pärt), the rendered pitch track matches the
   written notes: no glide over 2 semitones longer than 60 ms unless marked (portamento, gliss.), no added pitch, no
   pitch moved from its written place.

8. **R8 A licence level per style and passage.**
   - 0, nothing added: Lied, mélodie, art song, Wagner, 20th-century and minimalist scores, chant, chorale, psalmody,
     Taizé, barbershop chords, legit musical theatre.
   - 1, conventions only: recitative appoggiaturas, a Baroque cadential trill on the penultimate note, the Classical
     Eingang and short cadenza at a fermata, French agréments from signs, Verdi's traditional interpolations where the
     director allows.
   - 2, expected variation: the da capo's A', the cabaletta's repeat, the air de cour's doubles, the lute song's later
     stanzas, Handel's repeats, the final chorus in a contemporary musical.
   - 3, improvised: hazzanut, gospel vamps, CCM ad libs (and outside this part: jazz, pop, maqam, raga).

   The director's reading decides inside the level, seeded and deterministic (E1). *Check:* a score at level 0 renders
   with zero added ornaments (R7's check); at level 1, the Mozart recitative test (R9); at level 2, the da capo test
   (R10).

9. **R9 Recitative appoggiaturas.** In Baroque and Classical Italian recitative, at a feminine ending written as two
   equal notes (a stressed syllable and a weak one, the second the same pitch), the stressed note is sung a step above
   (or at the pitch of the preceding note after a falling fourth). Most endings get one, not all; a question may get a
   rising one. The dissonance is louder than its resolution. *Rationale:* the clearest test of a singer who knows the
   style (style 13: "expects appoggiaturas at most feminine endings but not at every one"). *Check:* on Figaro's
   recitatives, 60-90 % of feminine endings carry one (a range to be set with the owner); the upper note 2-4 dB over
   the resolution (to check by listening).

10. **R10 Repeats and verses differ by intent.** A da capo's A' carries more ornament than A, denser toward the
    cadences, and fits in the same breaths as A (style 8, breathing: "an ornamented return should not need more
    breaths than the plain one"). A strophic song's verses differ by their words: color, tempo inside the agreed
    rubato, dynamics, diction. Two runs of the same piece are identical (E1). *Check:* in a da capo aria, A' has at
    least one ornament per cadence and no extra breath; in Gute Nacht, the measured level, vibrato and tempo of verse 4
    (in major) differ from verses 1-3.

#### The phrase, the words and the harmony

11. **R11 The style switches by section.** Recitative, arioso, aria, chorale, dialogue, melodrama, verse, refrain:
    each section its own vibrato, breath, rhythmic strictness and leader. Detected from marks (recit., arioso,
    accompagnato, "spoken", the absence of a meter), from the text layout and from the setting (continuo alone).
    *Check:* in a Bach Passion excerpt, the Evangelist's recitative has a narrower vibrato and freer timing than the
    aria after it, and the chorale is straight and in time.

12. **R12 Dynamics relative to the voice and the register.** A mark is a level relative to what the voice can do at
    that pitch (the voice range profile) and a manner (pp high is the lighter mechanism, f low is full chest weight).
    *Check:* pp on a high note keeps the ring and drops the closure, not only the level; ff at the bottom of the voice
    is not louder than the voice range profile allows there.

13. **R13 Dissonance leans, resolution releases.** Appoggiaturas (written or added), suspensions and accented passing
    tones get the stress and a slight lengthening; the resolution is softer and the phrase's weight carried forward.
    Feminine endings taper. *Rationale:* the harmonic grammar of tonal music; the documents name it for madrigal,
    Bach, Purcell (styles 5, 10, 11). *Check:* level of dissonant note over its resolution, 2-5 dB in Baroque and
    Classical, less in mélodie (to set by listening).

14. **R14 Prosody: the composer's stress is kept.** Stressed syllables on strong beats or longer notes are leaned on;
    unstressed ones are light even on a strong beat. When a later verse puts a weak syllable on the composer's strong
    note, the singer lightens it. *Check:* per syllable, the level against the language's lexical stress (stressed
    syllables at least 1-3 dB over unstressed ones of the same note value; to set by listening).

15. **R15 Punctuation reaches the phrasing.** Commas, full stops, question and exclamation marks in the lyrics shape
    breaths, lifts and the pitch inflection in recitative. *Check:* breaths fall at punctuation or rests (B1); no
    breath between an article and its noun.

16. **R16 Vowel on the beat, consonant before it.** In the classical styles the onset consonant takes its time before
    the beat and the vowel starts on it; the release consonant goes on the rest or the next beat (the choral
    convention). In patter the consonants are on the beat. *Check:* the vowel onset within ±15 ms of the written
    onset (to check the number); the final consonant within ±20 ms of the release point.

#### Pitch against the harmony

17. **R17 Tuning by setting.** With piano or organ: close to equal temperament, leading tones and expressive chromatic
    notes a little high, never flat. A cappella and against sustained instruments: thirds and sixths toward just
    while held, fifths pure. In ars nova and medieval styles: Pythagorean fifths, high leading tones. Barbershop: the
    dominant seventh's seventh low, toward 7:4. A cappella pop: equal temperament. *Rationale:* replaces P8 as a
    universal rule. *Check:* per setting, the measured cents of held thirds against their bass.

18. **R18 No drift in a cappella.** A piece sung a cappella ends within 15-20 cents of its starting pitch reference
    (to check against choral practice). *Check:* the tonic's measured pitch at the end against the beginning.

19. **R19 Doubling sets the pitch and the articulation.** When an instrument in the file doubles the voice (same
    pitches at the same times), the singer's pitch center matches it and its articulation (slurs, staccato, trills'
    start note and rate) follows the instrument's. *Check:* pitch difference under 5 cents averaged over held doubled
    notes; the same trill start.

#### Free rhythm

20. **R20 Text-timed passages.** Chant, psalm tones, Anglican chant, secco recitative, Sprechstimme and passages marked
    senza misura or a piacere are timed from the text: stressed syllables longer, reciting tones at the pace of careful
    reading (the Anglican pointing; the Solesmes or semiological reading of the neumes as a director's choice); the
    written rhythm a guide. Stemless and unmeasured noteheads and one reciting note under many syllables are read.
    *Check:* on a psalm tone, syllable durations correlate with lexical stress; the cadence lands on the pointed
    syllable.

#### The voice and the part

21. **R21 The part's tessitura chooses the voice.** The time-weighted pitch distribution of the part, not its extremes,
    decides the voice type (with S8); the clef's octave (treble 8vb for tenors) is honored. *Check:* the chosen voice's
    comfortable range covers the part's 10th-90th percentile of pitch.

22. **R22 The written pitch on the written word.** Vowel modification at the top keeps the word recognizable; where
    the composer gives an ossia, the director chooses by the voice and the tradition (the tradition's high note, the
    composer's written one). *Check:* intelligibility of top-note words (W1's check) not below that of the same words
    lower.

#### Ensembles

23. **R23 Each part in an ensemble has its own role at once.** In a quartet or a madrigal each singer keeps their own
    character, dynamics and text, with a shared pulse and tuning; the melody stands above the inner parts; imitative
    entries are brought out and then yield. [choir too] *Check:* the entering voice of an imitation 2-3 dB over the
    others for its first notes.

24. **R24 Together.** Onsets, releases, breaths and final consonants of voices sharing a rhythm within 20 ms; matched
    vowels on shared syllables; vibrato straight or matched by style (Y14). [choir too] *Check:* onset spread per
    chord.

25. **R25 Staggered breathing for held lines.** In a choir or drone (Pärt, Russian basses, Lux aeterna-type writing,
    barbershop tags) voices breathe at different moments so the sound never breaks. [choir too] *Check:* the summed
    level never dips more than 3 dB during a held chord with breaths in it.

#### The accompaniment

26. **R26 Who leads, by passage.** Recitative and colla voce: the accompaniment follows the singer's timing; aria with
    orchestra: the singer follows the conductor within F9's agreed rubato; Lied: shared. *Check:* in colla voce, the
    accompaniment's onsets trail the singer's by a small, steady lag (to set); in an aria, the singer's onsets stay
    within the band's spread.

27. **R27 The accompaniment's own moments.** The voice does not breathe audibly over a pianissimo interlude; it enters
    in the tempo the introduction set; a rest in the voice under the piano's answer is silence (Lied, style 25: "the
    voice waits for, or leans into, piano figures that paint the text"). *Check:* no intake louder than the piano's
    level during its solo bars.

#### Musical theatre and cabaret

28. **R28 Speech, underscored speech and song are one voice.** Spoken lines and melodrama (Singspiel, operetta, golden
    age, Weill) in the same voice and placement as the song, timed to the music's cues; the switch into song without a
    color jump (style 16, 24). *Rationale:* a composer of music theatre writes the transitions. *Check:* the formant
    and level statistics of the last spoken line and the first sung line differ by no more than the sung line's own
    variation (a listening test first).

29. **R29 Theatre's vocal-score conventions.** Colla voce, ad lib., vamp until the entry, "freely", the button, the
    key change, the held fermata as the conductor's choice; legit (vibrato from the onset, sung as written) and belt
    (straight then late vibrato, riffs agreed and fixed) chosen by the score's era and marks. *Check:* a belt-style
    long note is straight for its first half and then blooms; a legit one has vibrato within 200 ms.

30. **R30 Sprechstimme and parlando by the composer's notation.** Notated speech-song (x noteheads, crossed stems, the
    word "gesprochen") touches the pitch and leaves it by a glide while the rhythm is exact; sung notes in the same
    piece contrast with it. Cabaret's half-speech chooses its amount by the piece. *Check:* on Pierrot lunaire's
    Sprechstimme, the pitch at each onset within a semitone of the written note and moving more than a semitone within
    the syllable; on the sung notes, held.

#### The hazard of addition

31. **R31 A negative test set.** For each licence-0 style, a list of things that must never appear, each measurable:
    portamento (glides over a minor third longer than 80 ms), sobs (glottal interruptions inside a vowel), scoops
    (onsets more than 50 cents under the note for over 40 ms), vibrato in straight-tone styles (extent over ±15 cents),
    added pitches, riffs. *Rationale:* H24; nothing in tools/test.py guards it today as far as the requirements say.
    *Check:* run on every listening round's renders of these styles.

### Test material

Public domain where possible (composers who died before 1956 and works published before 1931 are generally out of
copyright in both the EU and the US; individual editions and translations may not be, to check per file). Each entry
names what it probes.

#### Western art music

- **Medieval:** Bernart de Ventadorn, "Can vei la lauzeta mover" (free rhythm from the poem, strophic, R20);
  Walther von der Vogelweide, "Palästinalied" (Middle High German, strophic); Machaut, "Douce dame jolie" (virelai,
  refrain, monophony); Landini, "Ecco la primavera" (the Landini cadence, ficta, R17).
- **Ars antiqua and nova:** Pérotin, "Viderunt omnes" (organum, Pythagorean fifths, long held tenor); Machaut, Messe de
  Nostre Dame (hocket in the Amen of the Gloria (to check), double leading-tone cadences, R17, R24).
- **Renaissance:** Palestrina, "Sicut cervus" (imitative entries, just thirds, R23, R17); Josquin, "Ave Maria ... virgo
  serena" (paired imitation); Byrd, "Ave verum corpus" (word stress against the tactus, R14); Tallis, "If ye love me"
  (English, homophony); Allegri, Miserere (the top C and the abbellimenti: a notated tradition built on ornament,
  R8).
- **Madrigal:** Weelkes, "As Vesta was from Latmos hill descending" (word painting: "descending", "two by two", "all
  alone"); Monteverdi, "Cruda Amarilli" (unprepared dissonance leaned on, R13); Gesualdo, "Moro, lasso" (chromatic
  tuning a cappella, R18); Morley, "Now is the month of maying" (fa-la refrain, crisp diction); Arcadelt, "Il bianco e
  dolce cigno".
- **Lute song and air de cour:** Dowland, "Flow my tears" (affect, falling tetrachord) and "Come again" (the stanza's
  climax "to see, to hear, to touch, to kiss, to die", R10 by verse); a Guédron or Boësset air with its printed double
  (to check which, R10).
- **Early Baroque monody:** Caccini, "Amarilli, mia bella" (with the preface's esclamazione and trillo, R6, R8);
  Monteverdi, "Possente spirto" (Orfeo; the printed ornamented line beside the plain one: a direct check of passaggi
  against the composer's own); Monteverdi, "Lasciatemi morire" (Lamento d'Arianna; sprezzatura).
- **Italian Baroque, Handel:** "Lascia ch'io pianga" (Rinaldo; da capo A', messa di voce, R10); "Ombra mai fù" (Serse;
  messa di voce on the first note); Messiah: "Comfort ye" (accompagnato, then "Ev'ry valley", divisions), "There were
  shepherds" (secco, recitative appoggiaturas in English, R9), "He was despised" (da capo), "Rejoice greatly"
  (divisions, varied return), "I know that my Redeemer liveth" (cadential trills); Pergolesi, Stabat Mater, "Stabat
  mater dolorosa" (two voices in suspensions, R13, R23).
- **French Baroque:** Lully, "Bois épais" (Amadis; agréments, French declamation); Rameau, "Tristes apprêts" (Castor
  et Pollux; tremblement, port de voix by sign, R6); Charpentier, a Leçon de Ténèbres (to check which).
- **English Baroque:** Purcell, "When I am laid in earth" (Dido; ground bass, appoggiaturas, the repeated "remember
  me", R13); "Music for a while" (word painting "drop"); "Sweeter than roses" (recitative into running divisions).
- **Bach:** St. Matthew Passion: an Evangelist recitative into "Erbarme dich" (alto with violin obbligato, R11, R19)
  and the chorale "O Haupt voll Blut und Wunden" or "Wenn ich einmal soll scheiden" (fermatas at line ends, R5, R24);
  "Aus Liebe will mein Heiland sterben" (no continuo, flute obbligato; the lightest support); Cantata BWV 51, "Jauchzet
  Gott in allen Landen" (clean coloratura matched to the trumpet, R19).
- **Classical:** Mozart, Le nozze di Figaro: the recitative before "Deh vieni, non tardar" (appoggiaturas, R9), "Voi
  che sapete" (Classical poise, strophic shape), "Dove sono" (recitative, aria, the return; long arches); Die
  Zauberflöte: "Der Hölle Rache" (staccato coloratura to F6), "Ein Mädchen oder Weibchen" (strophic, Singspiel
  simplicity, R8 level 0), spoken dialogue around it (R28); Mozart, "Exsultate, jubilate" (Alleluia; cadenza at a
  fermata, to check its place, R5); Haydn, The Creation: "With verdure clad" (word painting, Classical oratorio).
- **Bel canto:** Bellini, "Casta diva" (long lines, portamento, the final cadenza); Bellini, "Vaga luna, che
  inargenti" (song, portamento placement); Donizetti, "Una furtiva lagrima" (the traditional final cadenza); Rossini,
  "Una voce poco fa" (variants on the repeat, R8 level 2); Donizetti, Lucia's mad scene (the added flute cadenza: a
  tradition that is not the composer's).
- **Verdi:** "Celeste Aida" (the end marked pp morendo on a high B-flat: R2, R12, R26; the most famous test of a
  mark against a tradition); "Caro nome" (written trills, staccati); "La donna è mobile" (strophic, the traditional
  final cadenza and high note); the Rigoletto quartet "Bella figlia dell'amore" (four characters at once, R23).
- **Wagner:** "Dich, teure Halle" (Tannhäuser; written ornaments of the early style); Isolde's "Mild und leise" (the
  long line over a large orchestra, no additions); "Winterstürme wichen dem Wonnemond" (Die Walküre; German
  consonants on pitch).
- **Verismo:** Leoncavallo, "Vesti la giubba" (the sob and the laughter: a tradition beyond the notation); Puccini, "O
  mio babbino caro" (portamento, Italian legato), "Vissi d'arte" (narrowed vibrato in the quiet phrases); Mascagni,
  Cavalleria rusticana, "Voi lo sapete" (parlando, chest low).
- **French opera:** Gounod, the Jewel Song (Faust; trills and runs in French vowels); Bizet, "Je dis que rien ne
  m'épouvante" (Micaëla) or "Je crois entendre encore" (Les pêcheurs de perles; the tenor's voix mixte, R12);
  Massenet, "Pourquoi me réveiller" (Werther).
- **Russian opera and romance:** Mussorgsky, Boris's monologue "Dostig ya vysshey vlasti" (speech-led declamation,
  R14); Tchaikovsky, Lensky's aria (Eugene Onegin) and "None but the lonely heart" (Op. 6 No. 6, rubato,
  portamento); Rachmaninoff, Vocalise (a wordless line: the slur, the breath and the phrase without diction).
- **Operetta:** Sullivan, "I am the very model of a modern Major-General" (patter, R16 on the beat); Sullivan, "Poor
  wand'ring one" (parody coloratura); Johann Strauss II, "Mein Herr Marquis" (Adele's laughing song); Lehár,
  "Vilja-Lied" (waltz lilt, the spoken-to-sung switch); Offenbach, Olympia's "Les oiseaux dans la charmille" (the doll
  that winds down: a written mechanical style the singer must perform on purpose).
- **Lied:** Schubert, Winterreise "Gute Nacht" (strophic, verse 4 in major, R10) and "Der Leiermann" (straight color,
  stillness); "Erlkönig" (four characters in one voice, the closing recitative "war tot", R11); "Gretchen am
  Spinnrade" (the climax that breaks off and restarts); "Heidenröslein" (strophic, level 0, nothing added);
  "Die Forelle" (the varied last verse); Schumann, "Ich grolle nicht" (the ossia high notes, R22) and "Mondnacht"
  (pp line); Brahms, "Feldeinsamkeit" (long breath, slow line); Wolf, "Verborgenheit"; Strauss, "Morgen!" (entering
  mid-phrase after the piano, R27) and "Zueignung"; Mahler, "Ich bin der Welt abhanden gekommen" (stillness, straight
  color as a choice).
- **Mélodie:** Fauré, "Après un rêve" (no portamento, the long line, R31) and "Clair de lune"; Duparc, "L'invitation
  au voyage" (fuller climax, the refrain) and "Chanson triste"; Debussy, "Beau soir" and Ariettes oubliées "C'est
  l'extase" (near-spoken French, nasal vowels held steady); Hahn, "À Chloris" (Baroque pastiche: plain line, no
  additions).
- **Spanish:** Falla, Siete canciones populares españolas, "Nana" and "Polo" (written melismas, folk hints without
  flamenco rasp); Granados, "La maja dolorosa" (to check the copyright of the editions).
- **English and American:** Quilter, "Now sleeps the crimson petal" (smooth line, occasional portamento); Vaughan
  Williams, Songs of Travel, "The Vagabond" (to check copyright: published 1905, US public domain, EU until 2029);
  Foster, "Beautiful Dreamer" and "Hard Times Come Again No More" (plain American diction, strophic); Burleigh,
  "Deep River" (concert spiritual: legato, dignity, no false dialect).
- **Coloratura:** "Der Hölle Rache" (above); Delibes, the Bell Song (Lakmé; staccati, whistle-register top);
  Strauss II, "Frühlingsstimmen" (waltz coloratura).
- **Sprechstimme:** Schoenberg, Pierrot lunaire, "Mondestrunken" (R30; PD in the US, EU since 2022, to check
  editions); Humperdinck, Königskinder, the 1897 melodrama version (an earlier pitched-speech notation, to check).
- **Contemporary (reference only, copyrighted):** Pärt, "Spiegel im Spiegel"-type choral works such as "Magnificat";
  Ligeti, "Lux aeterna"; Berio, Sequenza III. Useful for listening, not as files.

#### Sacred and chant

- **Gregorian:** "Puer natus est" (introit; neumes, R20); "Victimae paschali laudes" (sequence, syllabic); "Alleluia,
  Pascha nostrum" (the jubilus melisma, R4); "Salve Regina" (simple tone); a psalm on tone 8G (reciting tone and
  cadences, R20). Editions: Liber Usualis (1961 and earlier), Graduale Triplex for the neumes (to check rights).
- **Hildegard of Bingen:** "O virtus sapientiae", "Columba aspexit" (wide-ranging melismatic chant).
- **Byzantine:** a psalm verse or "Ti Ypermacho" with ison (drone, moria intervals, to check sources).
- **Russian:** Rachmaninoff, All-Night Vigil (1915): "Bogoroditse Devo" (blend, pp to ff) and "Nyne otpushchayeshi"
  (the basses' descending scale to B-flat 1: an oktavist test, R21).
- **Lutheran and Anglican:** "Ein feste Burg" (congregational, strophic, R10 by verse); a Bach chorale harmonization
  (four parts, R24); Psalm 23 or 121 to an Anglican chant with a printed pointing (R20; the Parish Psalter, to check
  edition rights).
- **Shape note:** "Northfield" and "Idumea" from The Sacred Harp (open voice, square beat, octave-doubled parts).
- **Spirituals and gospel:** "Swing Low, Sweet Chariot" and "Steal Away" (folk spiritual: call and response, R23);
  Thomas A. Dorsey's "Take My Hand, Precious Lord" (1932, copyrighted; reference only).
- **Taizé:** copyrighted (Berthier); reference only. A public-domain substitute for the ostinato-and-cantor texture:
  a repeated short Latin antiphon with free verses over it (to construct).

#### Musical theatre and cabaret

- **Legit and operetta-adjacent:** Victor Herbert, "Ah! Sweet Mystery of Life" (1910; vibrato from the onset, legit
  line); Kern, "They Didn't Believe Me" (1914) and Show Boat (1927): "Can't Help Lovin' Dat Man", "Ol' Man River"
  (US public domain; to check EU status: Kern died 1945, Hammerstein 1960, so the lyrics are protected in the EU).
- **Golden-age character and comedy:** George M. Cohan, "Give My Regards to Broadway" (1904; button ending, R29);
  Irving Berlin, "Alexander's Ragtime Band" (1911); Gilbert and Sullivan patter (above).
- **Weill and cabaret:** "Die Moritat von Mackie Messer" and "Seeräuber-Jenny" (Die Dreigroschenoper, 1928: R30's
  half-speech, straight tone, irony); "Surabaya Johnny" (1929). Music public domain in the US and in the EU (Weill died
  1950); Brecht's German lyrics protected in the EU until the end of 2026 (to check).
- **Chanson:** "Le temps des cerises" (1866; the French realist line, rolled r, the final held note).
- **Barbershop:** "Sweet Adeline" (1903), "Shine On, Harvest Moon" (1908), "Down by the Old Mill Stream" (1910): the
  tenor above the lead, the seventh low, a tag with a post (R17, R24, R25).
- **Contemporary belt and pop/rock musicals (reference only, copyrighted):** "Defying Gravity", "Seasons of Love"
  (straight-then-late vibrato, the riff at the turn); legit revivals of Rodgers and Hammerstein for the contrast of
  vibrato onset (R29). Use for listening and measurement, not as files.

#### Constructed probes (made for the tests, no rights issues)

- One sung phrase per expression word of R2, the same notes each time.
- A recitative with ten feminine endings, half on questions (R9).
- A short da capo aria in Handel's manner (R10): A, B, A' with fermatas at the cadential 6/4.
- A two-verse strophic song whose second verse puts a weak syllable on the strong beat (R14).
- A held major chord sung against a piano and a cappella, and a four-chord a cappella progression around the circle
  of fifths and back (R17, R18).
- An ossia bar, a breath mark, a caesura, each fermata kind (R3, R5, R22).
- The same melody marked once as legit and once as belt (R29).

## A composer's review, part 3: lead sheets, MIDI files and oral traditions

Scope: the traditions where the "score" is a lead sheet (melody, lyrics, chord symbols), a MIDI file (often a
karaoke file or a transcription of a record) or nothing written at all (a tune learned by ear, a mode, a form).
Read: SingingStyles.md (whole); for 49 styles their entries in SingingOrnaments.md, and for 16 to 25 of them in
SingingVibrato.md, SingingBreathing.md and SingingVoiceProfiles.md (aspects 14-17): 59, 64, 66, 67, 73, 75, 80, 82,
90, 110, 115, 118, 127, 129, 132, 133, 137, 142, 144, 150, 164, 171, 172, 176, 179, 181, 183, 185, 192, 199, 202,
209, 211, 214, 215, 216, 218, 224, 226, 228, 238, 240, 244, 250, 254, 258, 260, 263, 266. Also SingerRequirements.md
(whole), SingerLanguages.md (intro, Cantonese, Yoruba), and a look at what the input readers take in
(src/midifile.cc, src/musicxml.cc, src/jazzsinger.h).

The point of view: in these traditions a composer or songwriter writes less than in a Lied, and expects more. A
lead sheet is a promise that a singer will make it into music. The question for the singer is not "how to sing
these notes" but "how much of what I sing are these notes", and that differs from style to style and from file
to file.

### Observations

1. **The per-style documents already answer the composer's main question, but nobody has collected the answer.**
   Almost every ornament entry's second paragraph says who decides: "nobody writes this ornament" (Delta blues),
   "the arranger decides nearly all ornament" (vocal jazz ensemble, barbershop), "producers and songwriters plan
   much of the ornament ... the singer reproduces it" (contemporary pop), "the music director composes and often
   dictates the ornaments" (Bollywood), "the composer fixes the melody; the singer decides how many times a line
   returns" (tarab), "the notation is a skeleton and the singer adds the ornaments that tradition expects" (Turkish
   art music), "wrong gamaka is wrong raga" (Carnatic), "the text-tone match is set by the lyricist and the ornament
   by the singer" (Cantonese opera). This is exactly the line between notation and tradition. It is in prose in 267
   places and in no requirement. The requirements' F8 ("written ones sung, improvised ones by style") is the only
   trace, and it treats the problem as one of ornaments only.

2. **What a singer adds to a bare melody comes in six layers, and each tradition opens a different set of them.**
   From the sample:
   - *Time:* back-phrasing and catching up (swing vocal, jazz ballad, reggae, neo-soul), anticipation onto the "and"
     (swing, salsa), floating over a pulse while landing on structural points (bossa nova, sindhen's seleh, khayal's
     sam, flamenco's compás accents, Arabic qafla).
   - *Pitch inflection on written notes:* scoops, falls, blue thirds aimed between minor and major, cry breaks,
     shakuri, the sob.
   - *Ornament:* runs, turns, kobushi, murki, gırtlak, tahrir, krekhts, sean-nós graces.
   - *Paraphrase:* melody notes changed on a second chorus or a later verse (jazz, cabaret, sean-nós "each verse
     sung differently", Carnatic sangati, ghazal's repeated first line, fado castiço).
   - *Form-level additions:* a free verse before the tempo (Songbook), layali or mawwal before a metered song,
     the amanes, the alaap, an ad-lib vamp and fade (soul, gospel), the tag (barbershop, pop), a final held note
     over the band's ending, a key change already written.
   - *Text-level additions:* repeated lines (tarab, qawwali takrar, bol banao), inserted verses (girah), vocables
     and interjections (hayashi kotoba, "aman", "ay", gritos, "yeah"), shouted cues ("take it to the bridge").
   A Western art song opens only the first two lightly. A bossa nova opens the first fully and almost nothing
   else. A khayal opens all six, but under a grammar so strict that most of them are not free.

3. **The input type matters as much as the style.** The same song reaches pajupilli in very different states:
   - a MusicXML lead sheet: plain notes, lyrics, chord symbols, perhaps "Swing" or "Rubato" in words;
   - a karaoke or GM MIDI file transcribed from a record: the singer's own scoops already in pitch bend, the
     back-phrasing already in the onsets, the runs already as notes (five notes on one syllable), the grace notes as
     30 ms notes;
   - a MIDI file quantized from a songbook: the lead sheet again, but without chord symbols;
   - a melody played by an instrument track (a flute playing the tune), which the director decides to give to a
     voice.
   A singer that adds a scoop, a run or a lay-back to the second kind ornaments the ornament and delays the delay.
   A singer that adds nothing to the first kind is the "machine" the owner heard. Nothing in the requirements tells
   the two apart.

4. **The harmony is half of a lead sheet, and the singer does not see it.** src/musicxml.cc does not read
   `<harmony>` (chord symbols; no match for "harmony" or "root-step" in the file). In MIDI there are no chord
   symbols at all. Yet several things the requirements already want depend on knowing the chord: tuning in the
   chord (P1, P8), blue notes (a b3 against a major chord is a blue note, against a minor chord it is the third),
   scat over the changes (Y8; the ornament entry for bebop scat names "clear chord tones on strong beats" as the
   mark of a master), the jazz ending bent up to the sixth or ninth "of the chord", and the backing singers'
   voicings. The singer's tuning by ear (P8, built) hears the accompaniment, but an intention (where to aim a bend,
   which tone to land a run on) needs the chord before it sounds.

5. **Karaoke files carry their lyrics in a form the reader skips** (to check against the owner's file collection).
   src/midifile.cc reads lyric meta events (type 5). The common .kar convention puts the syllables in text events
   (type 1) with "/" and "\" as line and paragraph marks and "@" header lines; those are only collected as names
   there. Much of the world's sung popular repertoire in MIDI form is in that format.

6. **F7 (consistency: "two verses differ only by what the music asks and a small seeded variation") is right for a
   Lied and wrong for most of this scope.** In sean-nós each verse must be sung a little differently; in tarab the
   art is repetition with variation; in Carnatic the sangatis are composed variations; in the jazz standard the
   second chorus is paraphrased; in the Aka polyphony "repeating a part exactly is considered poor singing"; in fado
   castiço variation increases with repetition. Here what F7 should require is that the variation is *directed*:
   it grows through the piece, it follows the text, and it returns to the theme at the end. The same reading for the
   same music remains right for a rendering run twice (determinism, E1).

7. **Call and response is a form, not a texture, and the requirements have it only as a role in section 0.** The
   sample shows its rules: the lead breathes while the chorus answers (soul, salsa, qawwali, jùjú, powwow,
   mor lam); the response is plain and unornamented, in unison or parallel thirds (jùjú: "the chorus answers in
   parallel harmony and does not ornament"); the call may overlap the response's end (Zulu, mbube, vodou: "overlapping
   the call's end"), so the lead must not wait for silence; in salsa the coro is fixed and the soneo improvised; in
   the vamp the lead's ad-libs grow over a fixed answer. A singer that treats the lead and the response alike, or
   breathes at the same time as the coro, breaks the form.

8. **The tone languages put a composer's decision inside the notes.** In Cantopop and Cantonese opera the lyricist
   writes the words to the tune so that tone heights follow the melody; in Yoruba jùjú the melody follows the
   tones; in mor lam the improvised text's tones generate the melody; in Mandopop the melody overrides the tones.
   W8 says "the singer needs to know which way a style goes". The file itself tells it: with the tones of the words
   and the melody's direction, the agreement rate between them shows whether the setting is tone-following. And the
   rule the ornament entries state for every tone-following style is the same: an ornament may surround a syllable's
   target pitch but must land on it, and must not reverse the tone's direction (Cantonese opera, jingju's
   "the character leads the tune", Yoruba, mor lam, ca trù).

9. **The modal traditions arrive in MIDI with the mode's pitches already wrong.** A maqam piece in a MIDI file
   carries E or E-flat for E-half-flat, perhaps with a pitch bend, perhaps not. pajupilli already chooses a maqam
   tuning for a piece (main.cc's -maqam: hijaz, saba, bayati, rast and others), and the director's instruments use
   it. Whether the singer sings those degrees is not in the requirements (to check in the code). P1's "tuned to the
   harmony heard (just against the chord)" is the wrong rule for these traditions: in tarab, khayal, Carnatic,
   Turkish makam, gamelan and Georgian song the reference is the mode and the drone, and some degrees depend on the
   direction of motion (Turkish segah; Carnatic notes that "exist only as oscillations" in Todi). In khayal and
   Carnatic a vibrato on a held note is itself an error ("sur", the steady note; "a Western vibrato would be
   considered a fault"). P4's "vibrato by style" lists only Western eras.

10. **Landing points are the shared idea behind free time.** The sample is consistent across very distant
    traditions: the singer is free between structural points and exact on them. The jazz ballad catches up at the
    phrase end; the sindhen "always lands on the seleh"; khayal returns to the sam with the mukhda; flamenco
    "melismas that fit the compás"; the qafla "lands with inevitability"; tango "rubato that never loses the
    orchestra"; salsa singing "cruzado" (off clave) is "a serious fault". F9 and Y5 describe being behind or ahead;
    nothing describes where it must stop.

11. **Backing vocals are composed, and the arranger's devices are a vocabulary.** Doo-wop's bass riff and "oohs",
    barbershop's swipe, post, bell chord and tag, the vocal jazz section's shared falls and doits, the gospel and
    soul answers, the pop stack and its octave doubles, the bluegrass trio with the tenor above the lead, the Welsh
    and Samoan hymn in four parts. Y14 asks the backing singers to match the lead; it does not ask them to sing as a
    section of their own (a shared fall is the section's, not each singer's), nor that the lead stays the top or the
    named voice of the stack (in bluegrass and barbershop it is deliberately not the top).

12. **The improvising traditions need a frame from the file, not invention from nothing.** Scat (built in part),
    soneo, layali, alaap, kalpanaswaram, bertsolaritza, extempo, dohori and mor lam repartee are improvised in
    performance. For a renderer of files the composer's position is: improvise only where the file leaves the
    space and the style fills it (a vamp with a written coro and empty lead bars; a free-rhythm opening marked or
    left as a long held note; a "Lead 6 (voice)" track with no lyrics). Inventing a new section the file does not
    have changes the composition.

### Missing or wrong

1. **Missing: a license per style and per input** (what the singer may change, in each of the six layers, and how
   much). Without it the singer either sings a lead sheet like a MIDI player or decorates a transcription twice.
   This is the requirement a songwriter would ask about first.
2. **Missing: detecting what the file already contains.** Quantized or humanized onsets, pitch bend on the part,
   notes per syllable, very short notes before long ones (written graces). These decide the license (above).
3. **Missing: chord symbols and harmonic context.** MusicXML `<harmony>` unread; for MIDI, the chord per beat
   inferred from the other tracks. Several built and planned behaviors silently depend on it.
4. **Missing: .kar lyrics** (text events with "/" and "\"), to check against real files.
5. **Missing: form.** Verse, chorus, bridge, vamp, tag, the repeats and their verse numbers (MusicXML verse numbers
   are read: musicxml.cc verseOf), the first and last chorus, a written key change. What the singer does depends
   on where in the form it is: the first statement plain, later ones freer, the climax at the last chorus, ad-libs
   only in the vamp. F2 (one focus curve per part) is the right engine; its input should include the form.
6. **Wrong for this scope: F7's "small seeded variation" between verses.** Replace by directed variation (Observation
   6), with an explicit "theme returns" at the end.
7. **Wrong for this scope: P1 "just against the chord" as the only tuning reference.** Add the mode and the drone
   as references, chosen by style, and direction-dependent degrees.
8. **Wrong for this scope: P4 and Y18 list Western and pop settings only.** Straight tone with ornamental
   oscillation (khayal's andolan, Carnatic kampita, enka's separate kobushi and vibrato, Hawaiian ʻiʻi, powwow
   pulsation, Ethiopian wavering) is a different kind of oscillation, not a vibrato setting. The ornament entries
   distinguish them by width, rate, articulation and placement; the requirements should too.
9. **Missing: a "never add" list per style.** The ornament and vibrato entries say plainly what is wrong in each
   tradition: vibrato in bossa nova, barbershop chords, sean-nós, Bulgarian and khayal held notes; gospel runs in a
   jazz ballad (debated), in country ("too pop") and in reggae ("American-style long runs ... out of place"); any
   pitch ornament that reverses a lexical tone; ornament on a consonant that must be heard (ghazal); ornament by
   the chorus in a call and response; any personal vibrato or scoop in a vocal jazz section or a barbershop chord;
   rubato off the clave or the compás. A composer trusts a performer first by what they do not add.
10. **Missing: breath placement by the form and the text in these traditions.** B1 places breaths at rests and
    after final plosives, a Western classical rule. The sample adds: the lead breathes in the response (all
    call-and-response styles), in the instrumental answer (tarab's lazima, avaz's javab), on the clave's gaps
    (salsa), never inside a word or a name (tajwid's waqf in tarab, Hawaiian oli), stolen silently inside a melisma
    at a pitch turn (jingju), and audibly as part of the groove (soul, rap: "breaths placed like snare hits"). The
    breath is a style's choice in where, how loud and whether heard.
11. **Missing: syllable-to-note alignment repair.** In lead sheets and karaoke files the second verse often has
    more or fewer syllables than the first verse's notes. A singer splits a long note into repeated notes for extra
    syllables, slurs two notes for one, and moves a pickup so a stressed syllable lands on the strong beat. The
    reader takes the alignment as given.
12. **Mis-prioritized: H12 (style mismatch) at priority 27 and H18 (style's own technique missing) at 36.** From the
    composer's chair a wrong-style ornament (a pop run in a raga, a blue scoop on a Cantonese word, vibrato in a
    barbershop tag) is as damaging as a wrong note: it is noticed by every listener of that tradition and it
    changes the piece. Detection is easy with the license and never-add tables (D 2), so the risk can be brought
    down cheaply; severity should be 4 or 5, not 3.
13. **Missing in section 0's landscape:** the lead sheet itself as an object (melody, words, changes, form, a style
    word), and the arranger as a role beside the composer. The requirements speak of "the score" as if it were
    complete.

### Requirement candidates

Numbered for this review (L for "lead sheet and oral"). Each with its rationale and, where possible, a measurable
check on a rendering or on the singer's plan.

**L1. The six layers and a license per style.** The singer's realization is described in six layers (time,
inflection, ornament, paraphrase, form additions, text additions). Each style gives each layer a license from 0 (as
written) to 3 (free within the style's grammar), and a density (events per phrase). *Rationale:* Observation 2;
the per-style ornament entries already state it in prose. *Check:* for a test piece per style, count the events
per layer in the singer's plan; each count within the style's range (for example bossa nova: inflection events
at most one per phrase, ornament 0, vibrato-bearing notes 0; sean-nós: ornament on most stressed long syllables,
vibrato 0; enka: kobushi on 1-3 held notes per phrase, a late wide vibrato on the line's last note).

**L2. The input's own realization is detected and not doubled.** Before the singer adds anything, it classifies its
part: onsets on a grid or off it (the spread of onset deviations from the nearest 16th or triplet), pitch bend
present, notes per syllable, written graces (notes under about 80 ms before a longer note on one syllable). A
realized part lowers the licenses of the layers it already contains. *Rationale:* Observation 3. *Check:* render a
transcription with a written scoop and run, and the same melody quantized and plain; the singer adds no scoop or
run where the file has one (zero added inflection events within 150 ms of a pitch-bend gesture or a written
melisma), and adds them to the plain version per L1.

**L3. Harmonic context for the singer.** The chord at each beat is known to the singer before it sounds: from
MusicXML `<harmony>`, otherwise inferred from the accompanying tracks (root, quality, extensions). *Rationale:*
Observation 4. *Check:* on a lead sheet with symbols, the inferred and the read chords agree on 90 % or more of
beats when the accompaniment is rendered from the same chords; blue notes, scat targets and bent endings refer to
it (L7, L12).

**L4. Lyrics from karaoke files** (text events, "/" and "\" as line and paragraph marks, "@" headers skipped), to
check against the owner's files. *Check:* a .kar test file renders with its words; syllable count equals the
lyric events after header removal.

**L5. Form-aware realization.** The singer knows the section (verse, chorus, bridge, vamp, tag, intro, ending), the
pass (verse number) and which statement of the theme it is. License and focus grow through the form: the first
statement nearest the written melody, paraphrase on later ones, the most at the last chorus or the vamp, and the
theme recognizable again at the end. *Rationale:* Observations 2 and 6; F2's focus curve. *Check:* the share of
written melody notes sung unchanged (pitch within 50 cents, onset within an eighth note) is highest in the first
chorus (jazz: 90 % or more), lower in later ones (60-85 %), and back above 80 % in the final line.

**L6. Directed variation across repeats** (replacing F7's "small seeded variation" for the styles that vary). In
strophic and repeating styles, repeats differ by plan, more as the piece goes on, with the variation placed on the
words that carry the verse's sense. The rendering stays deterministic. *Rationale:* Observation 6. *Check:* in
sean-nós and tarab tests, the ornament plans of verse 1 and verse 3 differ in at least a third of stressed
syllables; two renders of the same file are identical.

**L7. Pitch inflection by the harmony and the style.** Scoops, falls, blue thirds and sevenths, cry breaks and
shakuri are placed by rule (key words, phrase ends, the third and seventh of the chord) and sized by style. Blue
notes are aimed between the minor and major degree against a major chord and left there (Delta blues: "the slide is
the note"). *Rationale:* the sample's inflection entries. *Check:* in a 12-bar blues test, the sung b3 over the I
chord has a pitch distribution centered between 300 and 400 cents above the root, not on either; in a Cantopop test,
zero blue inflections.

**L8. Landing points.** Each style defines the structural points the singer must meet exactly (phrase ends, the
sam, the seleh, clave strokes, compás accents, the qafla, the band's hits and stops), and is free between them.
*Rationale:* Observation 10. *Check:* in a swing ballad, onset offsets against the beat may reach 150-300 ms in mid
phrase but are within 30 ms at the marked landing points; in a salsa montuno, every phrase start falls on the
clave's side the coro uses (zero "cruzado" phrases).

**L9. Time feel by style and tempo** (extends Y5): behind the beat with catch-up (swing, ballad, reggae, neo-soul),
on the grid (synth-pop, K-pop, disco, EDM), anticipations onto the "and" (swing, salsa, samba), floating over a
batida (bossa nova), swing ratio straightening with tempo. *Check:* mean onset offset against the rhythm section per
style within its range (to be set by round 2, for example reggae lead +20 to +60 ms behind; synth-pop within
plus or minus 10 ms); swing ratio measured on eighth-note pairs falls from about 2:1 at slow tempos toward 1.3:1 at
fast ones (to check values).

**L10. Call and response as a form.** The singer knows whether it is the lead or the response. The response sings
plainly (no ornament, no personal vibrato, unison or the written harmony, onsets together within 20 ms). The lead
breathes during the response, may overlap the response's end where the style does (South African, West African,
vodou), and ornaments or improvises only in its own turns; in a vamp the lead's ad-libs grow over the fixed answer.
*Rationale:* Observation 7. *Check:* lead breath intakes overlapping the lead's own sung notes in a call-and-response
test: zero; lead breaths falling in response turns: 80 % or more; response singers' added ornament events: zero.

**L11. Backing vocals as a section.** Backing parts realize the arranger's devices together: a shared fall or doit
starts within 20 ms across voices and has one shape; swipes, posts and tags in barbershop are sung straight;
stacked harmonies straight, with the lead's vowel. The voice the arranger names as lead keeps its role in the stack
(not necessarily the top: bluegrass tenor above, barbershop tenor above). When the singer moves a part by an octave
(S8), it does not move the lead under its own harmony without the arranger's reason. *Rationale:* Observation 11.
*Check:* in a barbershop tag, the vibrato extent on held chords under 15 cents in every voice and the dominant
seventh's seventh tuned low (toward 7:4, about 30 cents under equal temperament; to check target); in a vocal-jazz
shout chord, fall onsets aligned within 20 ms.

**L12. Improvisation only where the file leaves room.** The singer improvises (scat, soneo, ad-lib, layali-like
opening, alaap-like opening, taans) only where (a) the style requires it, (b) the file leaves the space (empty lead
bars over a vamp, a long free note marked or implied, a wordless lead track), and (c) the licenses (L1) allow it.
Improvised lines target chord tones on strong beats (jazz, from L3), stay in the mode (maqam, raga), and land on
the landing points (L8). It never adds a section the file does not have. *Rationale:* Observation 12. *Check:* in a
scat test over known changes, 70 % or more of strong-beat notes are chord tones (to check value); sung duration
outside the file's lead bars: zero.

**L13. Tone-language setting is read from the file and kept.** For a tone language, the singer computes the
agreement between each pair of successive syllables' tone direction and the melody's direction. A high agreement
marks a tone-following setting (Cantopop, Cantonese opera, Yoruba, mor lam, ca trù): then a pitch ornament on a
tone-bearing syllable must start or end on the syllable's note and must not reverse its tone's direction; melisma
goes on the vowel after the tone is established, or on vocables. A low agreement (Mandopop) frees the pitch and puts
the weight on the consonants. *Rationale:* Observation 8; W8. *Check:* in a Cantopop test, zero ornaments that move
a syllable's main pitch against its tone; an inverted-tone listening test on the rendered words (a speaker judges
whether each word is heard as itself; target 90 % or more, to check).

**L14. The mode is the tuning reference where the style says so.** Where the style is modal and drone- or
heterophony-based (maqam, makam, dastgah, raga, gamelan, Georgian, Bulgarian diaphony), the singer's degrees come from
the piece's mode (pajupilli's maqam choice, a raga's table), not the MIDI note's equal-tempered pitch or a chord,
including direction-dependent degrees. *Rationale:* Observation 9. *Check:* in a bayati test, the sung second degree
sits about 150 cents above the tonic (the neutral second; to check the target per maqam), within 15 cents, on every
long note; in a Bhairav test, komal re measurably below the equal-tempered minor second (to check target).

**L15. Oscillations that are not vibrato.** Andolan, kampita, gamak, kobushi, tahrir, gırtlak, ʻiʻi, powwow
pulsation, the Ethiopian wavering and the sindhen's luk and gregel are separate controls with their own width, rate,
articulation and placement, and the style says on which notes they go and that a continuous vibrato is wrong there.
*Rationale:* Missing 8. *Check:* in a khayal test, held notes without a written or grammatical oscillation have a
pitch deviation under 10 cents rms after onset; andolan notes oscillate at 0.5-2 Hz (to check), not 5-6 Hz.

**L16. A never-add list per style.** Each style lists what the singer must not add (vibrato, runs, blue notes,
breathiness, back-phrasing, ornament on given syllables or roles). The list is checked on every rendering of a
style's test piece. *Rationale:* Missing 9. *Check:* count of forbidden events per style: zero.

**L17. Text-level additions as a planned, limited device.** Line repeats (tarab, ghazal, qawwali), vocables and
interjections (gritos, hayashi kotoba, "aman", "yeah") are sung where the file writes them; added only where the
style requires them in a space the file leaves (an instrumental break in ranchera or vallenato, a vamp), and then at
a rate set by the style. *Rationale:* Observation 2; many sample entries. *Check:* added interjections per minute
within the style's range; none over a sung line of another voice.

**L18. Syllable and note alignment repaired by lead-sheet convention.** When a verse's syllables do not match the
notes, the singer splits a long note into repeated notes, slurs notes for fewer syllables, and keeps stressed
syllables on strong beats. *Rationale:* Missing 11. *Check:* a test with a two-verse lead sheet whose second verse
has two syllables more: every syllable sung, no syllable on a weak beat where the language stresses it and a strong
beat is near.

**L19. Breath by form and style** (extends B1-B3). Breath places come from the form (the response, the instrumental
answer), the text's meaning (never inside a word or a name; tajwid's stops in tarab-trained styles), the rhythm (on
the clave's gaps; on a beat in rap), and its audibility from the style (silent in tarab and jingju; part of the
groove in soul and rap). *Check:* per test piece, breaths inside words: zero; breath noise level against the voice
within the style's range.

**L20. Microphone styles are respected as part of the writing.** For close-microphone styles (crooning, bossa nova,
cool jazz, bedroom pop, contemporary pop verses) the songwriter writes soft low lines that only work at a close
microphone; the singer must not project them. Y15 covers the compressor; this asks that the level and colour
(breathy, low pressure) follow the style when the file's velocity is the same. *Check:* in a bossa nova test, the
voice's spectral tilt and breath noise inside the style's range at a written mf (to be measured).

**L21. A style word in the file is honored.** "Swing", "Straight eighths", "Rubato", "Ad lib.", "Colla voce",
"Freely", "Bossa", "Ballad", "Tag", "Vamp and fade", "Repeat and fade", "Spoken", "Scat" in MusicXML words or
MIDI text events set the license, time feel and form for the passage. *Check:* the same melody marked "Freely"
and unmarked: onset offsets larger and phrase-end fermatas longer in the marked one.

### Test material

Public-domain status below is for the United States as of 2026 (works published in 1930 or earlier) unless noted;
it differs by country ("to check" where uncertain). For styles with nothing in the public domain, the test is a
short newly written lead sheet or MIDI file in the style, which the owner can make freely; the per-style documents
give enough to write one.

**Jazz and blues**
- *St. Louis Blues* (W. C. Handy, 1914): blue thirds and sevenths over the I chord, the habanera section's time
  feel, falls at phrase ends (L7, L9).
- *Careless Love*, *C. C. Rider* (traditional): Delta and classic blues inflection, bars stretched to the words,
  the voice answering a guitar (L7, L8, L10).
- *Georgia on My Mind* (Carmichael, Gorrell, 1930) and *Body and Soul* (Green, 1930), US public domain from 2026
  (to check): ballad rubato with catch-up at phrase ends, delayed vibrato, a free verse before the tempo (L5, L8,
  L21).
- *Ain't Misbehavin'* (Waller, Razaf, 1929), *Sweet Georgia Brown* (1925), *Honeysuckle Rose* (1929): swing
  vocal, anticipations, first chorus straight and a paraphrased second chorus (L5, L9); a scat chorus over known
  changes (L3, L12).
- *I Got Rhythm* (Gershwin, 1930; US public domain from 2026, to check): rhythm changes for scat at a fast tempo,
  chord-tone targeting (L12).
- *Star Dust* (Carmichael, 1927; lyrics Parish, 1929): the Songbook verse sung freely before the refrain (L5, L21).

**Popular, gospel and theatre**
- *Amazing Grace* (lined-out hymn practice), *Wade in the Water*, *Swing Low, Sweet Chariot*, *Down by the
  Riverside* (traditional): gospel call and response, the lead breathing in the response, a vamp with ad-libs
  over a fixed answer (L10, L17, L19).
- A newly written 8-bar soul vamp with a written coro and empty lead bars: the ad-lib license and its growth (L5,
  L12, L17).
- A newly written I-vi-IV-V doo-wop chorus with a bass riff, "ooh" backing and a falsetto lead (L11).
- *Sweet Adeline* (1903), *Shine On, Harvest Moon* (1908): barbershop ring, a swipe and a tag sung straight,
  the seventh tuned low (L11).
- *Ol' Man River* and *Can't Help Lovin' Dat Man* (Show Boat, 1927): legit musical theatre against a parlando
  delivery (L20, L21).
- *Mack the Knife* (Weill, 1928; the German lyrics are Brecht's, protected outside the US, to check): Weimar
  speech-song, ironic straight tone (L16).
- A karaoke (.kar) file of any song the owner has: lyric reading, and a transcription's scoops and runs not doubled
  (L2, L4).

**Folk, Europe and the Americas**
- *Úna Bhán*, *Amhrán na Leabhar* (traditional Irish; the latter by Tomás Rua Ó Súilleabháin, 19th century):
  sean-nós, verse-to-verse variation, no vibrato, ornaments that keep the words clear (L6, L15, L16).
- *Barbara Allen*, *Wayfaring Stranger*, *House of the Rising Sun* (traditional): the English and Appalachian
  ballad, strophic with plain variation, modal tuning (L6, L18 when verses differ in syllable count).
- *Keep on the Sunny Side* (1899), *Will the Circle Be Unbroken* (1907 hymn): bluegrass trio with the tenor above
  the lead (L11).
- *Polegnala e Todora*, *Kalimankou Denkou* (traditional Bulgarian; the famous choir arrangements are protected):
  straight open-throat tone, seconds held to beat, ornaments inside an asymmetric meter (L8, L16).
- A soleá and a bulería (forms; traditional letras): melisma fitted to the 12-beat compás, accents landed (L8).
- *Fado Menor* and *Fado Mouraria* (traditional fado castiço tunes): rubato over a steady guitar, variation
  growing with repetition (L6, L8).
- *Tumbalalaika* (traditional), *Oyfn Pripetshik* (Warshawsky, died 1907): the krekhts placed on held notes, the
  freygish mode (L14 for the augmented second, L15).
- *Le Temps des cerises* (Renard, Clément, 1866-68): chanson, text first, conversational rubato (L5, L16).

**Latin America and the Caribbean**
- *Cielito Lindo* (Mendoza, 1882): ranchera full voice, the sob, a long final note, gritos in the instrumental
  breaks only (L17).
- *El Manisero* (Simons, 1928): son, the pregón, a montuno with a fixed coro and improvised soneos in clave (L8,
  L10, L12).
- *Mi noche triste* (Castriota, Contursi, 1917): tango canción, rubato that never loses the orchestra (L8).
- A newly written bossa nova chorus: straight tone, near-speech level, displacement against the batida (L9, L16,
  L20).

**Middle East and Central Asia**
- *Lamma Bada Yatathanna* (traditional muwashshah): maqam tuning in unison, the 10/8 sama'i thaqil cycle (L8, L14).
- *Zuruni Kulli Sana Marra* and *Salma ya Salama* (Sayed Darwish, died 1923): Egyptian song in maqam, a line
  repeated with variation (L6, L14).
- A Hacı Arif Bey şarkı (died 1885; for example *Olmaz İlâç Sîne-i Sad-pâreme*, hüzzam, to check attribution):
  makam degrees by direction, gırtlak kept refined (L14, L15).
- A gusheh of the vocal radif (Davami's, as taught; traditional) on a Hafez ghazal: tahrir on the hemistich's last
  vowel, breath in the instrument's answer (L15, L19).

**South Asia**
- A drut bandish in Yaman and one in Bhairav (traditional compositions): sam landed, the steady sur, andolan only on
  komal re and dha in Bhairav, no vibrato on held notes (L8, L14, L15, L16).
- *Endaro Mahanubhavulu* (Sri raga), *Nagumomu* (Abheri), *Jagadananda Karaka* (Nata) (Tyagaraja, died 1847):
  gamaka as raga grammar, composed sangatis as directed variation (L6, L15).
- *Chhaap Tilak* (text after Amir Khusrau; tunes vary): qawwali lead and chorus, takrar with growing intensity
  (L10, L17).
- A Ghalib ghazal set to a newly written tune: ornament never on consonants that must be heard, the first line
  repeated with variation (L6, L16).

**East and Southeast Asia**
- *Mo Li Hua* (traditional), *Kangding Love Song* (traditional): Mandarin folk melody against tones (a low
  agreement, so the pitch is free; L13).
- A short Cantonese lyric written by tin ci to a traditional tune, and the same tune with deliberately mismatched
  words: the tone check, and ornaments that land on target (L13).
- *Sōran Bushi*, *Esashi Oiwake*, *Sakura Sakura* (traditional): min'yō kobushi, free rhythm against dance meter,
  hayashi kotoba where written (L15, L17).
- *Kōjō no Tsuki* (Taki, 1901): Japanese diction and the yonanuki-like minor, sung plainly as a check that enka
  habits are not added where the style is art song (L16).
- *Arirang* (traditional): Korean folk melody, the nonghyeon placed on chosen notes (L15).
- A gamelan gending with a written sindhen line (to choose with round 2's specialist): floating time, the seleh
  landed (L8).

**Africa**
- *Thula Baba*, *Shosholoza* (traditional Zulu): call and response with overlap, close harmony with little vibrato
  (L10, L11).
- A Yoruba hymn or children's song with tone marks (to choose; traditional): tone-following melody, ornament inside
  the tone pattern (L13).
- A newly written Aka-style hocket with four short yodel parts: variation from cycle to cycle, breaths in one's own
  gaps (L6, L19).

**Oceania**
- *Aloha ʻOe* (Liliʻuokalani, 1878): Hawaiian falsetto, haʻi breaks, vowel length and the ʻokina (L15).
- *Pōkarekare Ana* (traditional, published about 1914, to check): waiata in unison, staggered breathing.
- A Samoan or Tongan hymn in four parts (19th-century mission hymnody): full voice, straight chords, the descant's
  late vibrato only (L11, L16).

