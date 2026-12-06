# Singing: 100 design ideas (brainstorm)

The owner, 2026-12-06: "make 100 proposals or partial ideas that would related to building a design for singing,
make these brain storming like -- they don't need to actually work, but just participate scoping the ideas for the
eventual design".

These are not requirements and not decisions. They are seeds for the design phase, to be kept, merged or dropped.
Some contradict each other on purpose. The labels in brackets point to requirements in SingerRequirements.md (S1,
K6, E9, ...) or to the documents in [Singing.md](Singing.md).

## A. The layers of the singer

1. **Five layers, each with one job.** Reading (what the score asks), planning (the director's reading of the
   piece), the phrasing equation (continuous lines with inertia), the motor layer (lungs, folds, jaw, tongue, lips as
   targets with their own speeds), and the physics (puhuja's folds and tract). Each layer talks only to its
   neighbours.
2. **The singer as a musician who has rehearsed.** One pass reads the whole piece and practises it (as the oboe and
   brass players practise their slurs) before the performance pass. The practised plan is cached per piece and seed.
3. **A "score contract" object** between the readers and the singer: every mark the reader saw, with its kind,
   extent and source, so nothing is lost between musicxml.cc and the singer (K3). The singer logs which marks it
   honoured and which it could not.
4. **The motor layer as the only path to the physics.** No layer above sets puhuja's parameters directly; they ask
   for gestures ("more closure", "brighter vowel", "more air") and the motor layer turns them into muscles with
   physical rates. This keeps every effect physically consistent.
5. **One clock for the voice:** the phrasing equation runs at a control rate (say 1 kHz), the motor layer at 4-8
   kHz, the physics at 48 kHz, with explicit interpolation between them, so the layers can be tested apart.
6. **The singer as a set of voices, not one.** Lead, backing, choir sections and doubles are all the same singer
   class with different seats, voices and licences, so improvements reach all of them.
7. **Replace, don't branch.** The new singer replaces src/jazzsinger.cc outright (the owner's decision); the old one
   lives in git for before/after pairs.
8. **A dry stem first, the mix second.** The singer's output is always a dry, calibrated, mono 48 kHz voice plus tag
   tracks (breath, plosive air, sibilance); the room, microphone and chain are separate stages after it (E1, E8).
9. **Every knob named in musical words.** "closure", "air", "twang", "cry", "cover", "weight", not "Q2" or "a3": the
   style tables become readable by a musician.
10. **A per-note debug trace:** the reading, the plan, the equation's state and the motor targets written as JSON per
    note, with a small viewer, so a wrong note can be traced to the layer that chose it.

## B. Reading the score and the licence

11. **The licence as a 6x4 matrix per style:** six layers (time, pitch inflection, ornament, paraphrase, form,
    text) by four levels (as written, conventions, expected variation, improvised) (K1). A passage can override it
    (a cadenza, a da capo, a vamp).
12. **"Never adds" as unit tests.** Each style's never-list is a test that renders a probe and checks the output's
    pitch, timing and vibrato statistics (no portamento in Fauré, no vibrato in a barbershop tag) (K2, H24).
13. **The performed-ness score of a MIDI file:** onset deviation from the grid, pitch-bend activity, notes per
    syllable, grace-note density, velocity variance. Above a threshold the singer drops to "as written" (K4).
14. **A word dictionary of score terms** in Italian, German, French, English and Latin, each mapped to gestures:
    sotto voce = less closure, less pressure, nearer the microphone; parlando = speech pitch contour and speech
    timing; senza vibrato = vibrato off with a slight drift allowed (K3).
15. **Harmony from everything:** chord symbols when written, otherwise the chord estimated from the other parts at
    each sung note (the piano voicing code already reads chords), so the singer always knows its scale degree and the
    tension it sings.
16. **Function labels for every note:** chord tone, passing, neighbour, appoggiatura, suspension, anticipation,
    escape. The licence and the lean read these labels (K5).
17. **Form detection:** verses, choruses, the da capo, the second chorus, the tag, from repeated melodic and lyric
    material, so variation grows with form and not with chance (F7).
18. **Text meaning in a light way:** a small lexicon of emotional words in the 100 languages (night, love, death,
    joy) colouring the plan, with the owner able to override per piece (K13, the composers' R15).
19. **Characters inside a part:** the reader marks quoted speech and named characters (Erlkönig, a duet sung by one
    singer), and the planner assigns each a colour, register and pace (K11).
20. **Tessitura-led casting:** compute where the part mostly lies (a duration-weighted pitch histogram) and pick the
    voice type and transposition from it, not from the range alone (K12).

## C. The phrasing equation

21. **A second-order system per feature** (level, brightness, tempo lean, vibrato depth, legato): a spring towards
    the director's target with damping, so lines have inertia and overshoot a little, as a musician does.
22. **Jump inputs for written discontinuities:** subito p, fp, sfz and caesuras reset the state instead of feeding
    the spring, so a written surprise stays a surprise (K6, H27).
23. **Read-ahead with a horizon per feature:** dynamics look a phrase ahead, breath two phrases, tempo lean a bar,
    vibrato a note; the horizon is a style parameter.
24. **A phrase goal as an attractor:** the director places one goal note per phrase (the climax, the cadence); the
    level and brightness rise towards it and release after it.
25. **Couplings as a matrix:** louder couples to brighter, higher to louder, tension to slower, release to softer;
    the matrix is per style, so a crooner's "softer and closer" and an opera singer's "louder and brighter" come from
    one equation.
26. **A per-note agogic term on top of the slow lean:** a stress lengthens its note by a few percent and steals from
    the next, inside a protected envelope so written rhythms are kept (K6).
27. **Landing-point constraints:** the equation is free between structural points and forced to under 30 ms at them
    (sam, the clave, the phrase-end catch-up), as a boundary-value problem over each span (K8).
28. **Energy budgets:** each phrase has a breath budget and an effort budget; the equation spends them, and running
    out shows (a softer, airier end) when the score asks too much.
29. **Noise as the smallest term:** a slow, seeded, per-feature wander (from Rng, its own stream) under everything,
    so two verses are never identical even when the plan is.
30. **The director's focus curve per part** as the equation's main input, so the singer knows when it is the centre
    and when it is accompaniment, and backs off accordingly (memory: singing-ode-design).

## D. Breath and the body

31. **A lung model with volume and recoil:** the lungs fill and empty; pressure comes from muscles fighting or
    helping recoil, so a high-lung phrase start and a low-lung end sound different without a rule.
32. **Breath planning as a search:** place breaths where the text and the music allow (punctuation, rests, phrase
    ends, word-final t/k/p/d), minimising cost (a breath mid-word costs most) under the lung budget (memory:
    singing-ode-design).
33. **Breath types by time available:** a full low breath in a long rest, a quick top-up in an eighth rest, a "catch
    breath" through the consonant's release, each with its own sound and fill.
34. **Breath sound from the tract:** the inhalation through the shape the mouth is already in, so the breath before
    an "ee" sounds different from the breath before an "ah".
35. **Breath as the phrase's upbeat:** the breath's length and depth signal the coming phrase's tempo and dynamic, as
    a conductor's upbeat does (the choir and the band hear it).
36. **Staggered breathing as a section decision:** the choir's existing stagger extended to backing vocals and
    doubled leads.
37. **Circular singing for the styles that do it** (some throat-singing and drone traditions): breath taken through
    the nose while a fold or tract sound continues.
38. **Breath support as a resource that fades:** a long piece lowers the support ceiling slightly, recovering in
    rests: a singer tires.
39. **Posture states:** standing classical, seated folk, dancing pop, each changing the lung pressure range and the
    breath rate available.
40. **The editor's breath fader:** breath tracks kept, lowered or removed per style by the chain, not by the singer
    (E8, Y15).

## E. The folds and the source

41. **Four fold controls as the main source axes:** pressure, adduction (closure), fold tension (pitch), and
    thyroarytenoid activity (register, mass); every style is a region in this space.
42. **The register as a continuous mass parameter**, with a hysteresis around the passaggio so up and down scales
    change at different notes (2.13a, PG1-PG5).
43. **Passaggio management as a skill level:** a trained classical singer blends (covers, modifies the vowel), a
    yodeller flips on purpose, an untrained singer cracks; the same physics, a different controller.
44. **The false folds as their own source:** grit, growl, the throat-singing drone and the kargyraa undertone, from
    a second vibrating layer above the true folds.
45. **Subharmonics and period doubling** as a parameter (vocal fry, the vocal break's chaos, Tuvan styles), never
    by accident (the waveform rule: local changes for overtones, not accidental subharmonics).
46. **The sob and the cry as fold gestures:** a quick drop in closure and a larynx rise, timed by the planner.
47. **Glottal onsets as three kinds:** hard (glottal stop), balanced, breathy (aspirate), chosen per style and per
    word (Baroque runs articulated, not aspirated).
48. **Aperiodicity as its own control:** jitter, shimmer and turbulence from the folds' physics, raised in tiredness,
    soft singing and some styles; seeded per singer.
49. **Effort as one hidden variable:** pressure, closure, larynx height and twang rise together with effort, so pp
    and ff differ in colour and not only level (S2, E2).
50. **A voice profile per singer:** fold length, mass, tract length, its own small asymmetries, so two sopranos in a
    choir sound like two people; drawn from Rng per seat.

## F. The tract, vowels and words

51. **Vowel targets as formant regions, not points:** each language's vowel is a region, and the singer moves inside
    it by pitch (vowel modification at the top) and by style (darker in opera, brighter in musical theatre).
52. **The singer's formant (2.5-3.5 kHz) as a tract shape:** a narrow epilarynx and a wide pharynx, on in opera,
    off in folk, in between in musical theatre.
53. **Twang as a tract gesture:** the aryepiglottic narrowing that brightens and carries, a knob for musical theatre,
    country and belt.
54. **Formant tuning by register:** sopranos tune F1 to f0 at the top; belters tune F1 to 2f0; the planner chooses
    the strategy per style and note.
55. **Coarticulation as overlapping gestures** (articulatory phonology): each consonant and vowel a gesture with its
    own onset and release, overlapped as in speech, slower in singing.
56. **The vowel on the beat:** consonants scheduled before the beat so the vowel lands on it, in classical styles;
    in pop and rap, the consonant on the beat (K5).
57. **Final consonants as an ensemble event:** the choir's and backing vocals' final t, s, k placed together (K9).
58. **Language packs:** each of the 100 languages as a phoneme set, stress rules, vowel lengths, tone rules and the
    sounds puhuja must add, built when a piece asks for it (SingerLanguages.md).
59. **Tone-language agreement:** in Cantonese, Mandarin, Yoruba, Vietnamese, the singer checks whether the melody
    follows the tones and, where ornaments are free, keeps them from turning a word into another (K14).
60. **Accent as a separate control** from the style: the language's pronunciation and a chosen regional accent
    independent of the style preset (2.15 C1).

## G. Pitch, tuning, vibrato and ornaments

61. **Pitch as a target plus a controller:** the motor layer aims at a target pitch with a realistic controller
    (a little overshoot at a leap, a drift on a long soft note), so intonation errors are physical, not random.
62. **A tuning context per note:** the keyboard's pitch when a piano plays, just against drones and sustained
    voices, the mode's degree in modal traditions, the 12-tone grid in a cappella pop (P1).
63. **Drift limits for a cappella:** the just-tuning choir is pulled back towards its starting pitch over a phrase,
    so it never sinks a semitone in a long piece.
64. **Vibrato as an oscillator with a life:** rate, depth and onset per note from the plan; it starts late on long
    exposed notes (memory: vibrato-placed-on-long-notes), and its rate and depth drift slightly.
65. **Vibrato from the folds, not the pitch knob:** a laryngeal oscillation that also moves level and brightness, as
    a real vibrato does (the formants sweep the harmonics).
66. **A library of oscillations that are not vibrato:** andolan, kampita, kobushi, tahrir, the ʻiʻi, the powwow
    pulse, the trillo, each a gesture with its own shape and its own rules (K15).
67. **Ornaments as small gesture programs:** a turn, a mordent, a gamaka, a melisma figure, each with its timing in
    beats or in milliseconds, its pitch path and its fold gesture, so they combine like words.
68. **Scoops, falls and slides as first-class gestures** with a licence per style: the jazz scoop, the country
    break, the gospel run's onset, never in a Lied.
69. **Blue notes as a pitch region, not a pitch:** the third and seventh pulled between the minor and the major,
    aimed by the chord (K3's chord symbols).
70. **Pitch-correction emulation as a style:** the transparent setting inside the pitch controller, the hard-tune
    setting as an audio stage after it, with the singer singing for the tuner (E9).

## H. Style as data

71. **One style file per style,** 267 of them, generated first from the five per-style documents and refined by ear;
    the singer's code has no style names in it.
72. **Styles as points in the 113-cluster space:** a style file names its clusters and their weights, so a new style
    is a blend of existing clusters (SingingTechniques.md).
73. **Style inheritance:** a style file can say "like 64, with these changes", keeping the families' family likeness.
74. **Style switches inside a piece:** recitative to aria, verse to chorus, dialogue to song, each switching the
    style file at a boundary with a short transition (K7).
75. **The director picks the style** from the composer, the instrumentation, the language and the tempo, as it
    already picks rooms and kicks; the owner can force one.
76. **A style's own vocabulary of gestures:** each style lists which gestures it uses and how often, so the licence
    knows what it is allowed to add.
77. **Era within a style:** 1950s crooning against 2020s pop, Baroque against Romantic opera, as a second axis.
78. **Hybrid styles by interpolating style files:** a jazz singer singing a Lied, a classical singer in a musical, an
    imagined fusion; the owner can ask for blends.
79. **A style card:** a one-page human-readable summary rendered from each style file, with the reference recordings
    and what to listen for, so the owner can judge a style quickly.
80. **Style probes:** each style has a short MusicXML probe (from the composers' and engineers' test lists) rendered
    on every change, so a style's sound is never lost by accident.

## I. Ensembles and interplay

81. **The singer listens:** it hears the band (the existing tuning by ear) and the other singers, and leans in time
    with them through the microtiming agreement (memory: microtiming-agreement).
82. **Shared events as one decision:** a choir's breath, cut-off and final consonant are decided once and shared by
    every seat with a small per-seat spread (K9).
83. **The dissonant voice forward:** in a chord, the voice singing the dissonance leans and is slightly louder,
    releasing on the resolution.
84. **Call and response as a form object:** lead and chorus with turn-taking rules (the lead breathes while the
    chorus answers, the call may overlap the answer's end) (K9).
85. **Backing vocals as a section** that falls together, swipes together, sings straight under a free lead.
86. **Doubles as second performances,** each its own Rng stream, with timing, pitch and sibilance a little apart
    (E10).
87. **The accompanist follows in colla voce:** the pianist and the band slow and wait for the singer where the score
    says so or the style expects it (K6).
88. **The singer reacts to the soloist:** in jazz, a scat phrase answers the last instrumental phrase's rhythm or
    pitch.
89. **Choir sections with real people:** each seat a voice profile, an ability (some a little flat, some a little
    late), and a position in the room.
90. **Duets that breathe together** and match vowels on shared notes (one adapts towards the other).

## J. The microphone, the room and the chain

91. **The voice's directivity** by frequency, turning with the phrase, for the lead too (E5).
92. **A near-field microphone model:** pattern, distance, angle, proximity effect, plosive air, pop filter (E4,
    E6).
93. **The singer works the microphone:** close for soft intimacy, back for belted notes, a style gesture for
    crooners, gospel, enka (E4).
94. **Vocal channels per style family** as presets: high-pass, EQ, compression, de-esser, saturation, sends, built from
    SingingEngineerReview.md's ranges (E1).
95. **The singer's current compressor moves** into those channels; classical and field styles get none (E1).
96. **Room and chain chosen together:** a dry close vocal in a studio pop mix, a distant natural voice in a hall, a
    PA in a church for gospel.
97. **Historical chains:** the 1920s acoustic horn, the 1950s ribbon and plate, the 1980s gated reverb on vocals,
    the 2000s hard tune, each a chain preset for era authenticity.

## K. Practice, measurement and listening

98. **The singer practises its voice:** a calibration pass per voice profile measures its dynamic range, register
    breaks and vowel space and fits its controls, as the brass section's lip curves were fitted (PracticingSinging.md).
99. **Objective checks for every requirement** where one exists (the dynamics marks by colour at matched loudness,
    the drift limit, the landing points under 30 ms), run in tools/test.py; everything else by the owner's ear.
100. **Listening rounds as the final judge:** each design step ends with a few before/after pairs, naming the
    instrument, the change and the seconds to listen to, and the owner's verdict decides what stays (memories:
    listening-what-and-when, ok-means-better).

## L. Twelve crazy ones (2026-12-06: "list 12 crazy ideas for singing model design that no one else would think of")

101. **Plan the piece backwards.** The planner starts at the final note and works towards the first, as singers
     memorise from the end: what the last cadence needs (breath, register, energy) propagates back, so the climax
     never runs out of air.
102. **Speak the words first, then sing them.** puhuja speaks each line at its natural prosody; its f0, timing and
     energy are recorded, and the sung line is the score bent towards that speech by a style weight (parlando and
     recitative high, the Lied middle, a melisma none).
103. **Subtext, Stanislavski for a synthesizer.** Each line gets an unwritten sentence of what it means to the
     singer, written by the director from the text; the word that carries the subtext gets the stress, not the word
     the dictionary picks.
104. **Timbral entrainment.** The singer's tract leans a little towards the instrument it last answered: brighter after
     a trumpet solo, darker and rounder after a cello, as musicians unconsciously imitate each other.
105. **The Lombard effect.** A louder band makes the singer push: more pressure, brighter, slightly sharp, shorter
     vowels. The singer's level is not set but provoked by what it hears.
106. **Self-hearing through the bones.** The singer hears itself darker than the audience does and corrects towards
     what it hears, giving each voice profile its own small bias in brightness and pitch; in-ear monitors (pop)
     remove the bias.
107. **Stage nerves.** A slight adrenaline state at the start of a concert: a faster vibrato, shallower breaths, a
     little tremor, calming over the first minute; a hard high note later brings it back for a moment.
108. **The face is an articulator.** A smile shortens the tract and widens the lips, raising the formants; a frown
     and a lowered brow darken. The director's emotional curve moves the face, and it is heard.
109. **Singing to the room.** In a small stone chapel the singer listens to the room's answer and leans its vowels and
     pitch towards the modes that bloom, as monks and overtone singers do; in a dead studio it does not.
110. **The singer remembers itself.** It recalls how it sang a motif the first time and, on its return, quotes it,
     answers it or deliberately contradicts it, so the piece has a memory of its own performance.
111. **A teacher between renders.** A critic listens to the rendered singer, flags cracks, sags and wrong-style
     ornaments, and the singer practises those spots before the next render: lessons as a deterministic loop, like
     the brass players' practised tables.
112. **A singer who plays.** A singer-guitarist or singer-pianist whose breathing and timing entrain to its own strum
     or left hand: breaths on the strum's open beats, phrases leaning with the instrument it holds.

## M. The music around the singer entering the body (2026-12-06, the owner's question)

113. **Four paths, by size** (rough estimates, to check):
     - **Into the mouth and down the tract to the folds.** A band at about 100 dB SPL (2 Pa) at the mouth against a
       transglottal pressure of 0.5-3 kPa: about -55 dB. The tract's resonance can raise it 5-10 times at a formant.
       It acts as an injected force on a self-sustained oscillator, so it can pull the folds' pitch (Adler's locking:
       a range of about f0 x (injected / own) / 2Q), estimated at 1-5 cents, and only for a loud, sustained note near
       the sung pitch: a neighbour in a choir, a unison instrument close by. Small, real, and in the project's spirit
       of subtlety.
     - **Scattered back out by the mouth and tract:** the band coloured a little by the singer's open mouth. Far
       under the mix; not worth building.
     - **Through the body:** the chest and skull driven by the band, and the floor's bass felt. Negligible as sound;
       real as sensation (the felt kick steadies timing).
     - **Through the ears:** by far the strongest. Pitch matched to what is heard (tuning by ear, built), the Lombard
       push in a loud band, the voice heard darker through the bones, masking that makes singers oversing, in-ear
       monitors removing it. Latency of about 100-200 ms for pitch corrections, faster reflexes for level.
     - **Design:** the tract's lip end takes an incoming wave (the room's sound at the singer's seat) instead of
       silence, so the first path comes from the physics with no rule; the ears' path is the controller's input,
       the mix the singer hears, with its latency. A first test: inject a sine a few cents from f0 at 100 dB and
       measure the pull.
