# Singing in pajupilli

The top of the singing documents. This file says what each document is for, how they relate to each other, and where
the work stands. It holds no requirements of its own.

## Where the work stands (2026-12-06)

The owner's process (memory: singer-process):
1. **Requirements, round 1: the landscape.** Done, awaiting the owner's sign-off.
2. **Requirements, round 2: crystallized** by a team of experts on a stronger model (Fable 5), from round 1's
   priorities.
3. **Design:** SingerDesign.md, with the owner's answers of 2026-12-06 in its section 18. Round 2 was dropped
   ("Decide yourself. I am not building new requirements now."): a requirement is corrected where the work meets it.
4. **Building,** in the order of SingerDesign.md 17, the Lieder's mezzo and baritone first. Begun 2026-12-06: the
   equation's core (src/singline.h) and step 1's first parts: the singer's level, emphasis, vibrato and mouth opening as rows of the line.

The aim: model all the world's singing traditions as faithfully as possible, with the owner's enjoyment as the
measure. Feedback that comes later, from anyone, is used to improve it. Nothing is gated in advance.

## The documents

### The spine

| document | what it is |
|---|---|
| [SingerRequirements.md](SingerRequirements.md) | **The requirements, round 1.** Goals, requirements 2.1-2.17 (voice, pitch, phrasing, words, breath, styles, the passaggio, cultural notes, the score and the singer's licence, the microphone and the chain), the aesthetics, the hazard table H1-H27, priorities, the round-2 expert team, open questions, sources. Everything else feeds this. |

### The landscape: what singing is, style by style

All five documents below use the same numbering of the 267 styles in 12 families: WA Western art 1-37, SC sacred and
chant 38-58, JB jazz and blues 59-76, PO popular 77-135, MT musical theatre and cabaret 136-143, FO European folk
144-178, LA Latin America 179-191, ME the Middle East and Central Asia 192-210, SA South Asia 211-223, EA East and
Southeast Asia 224-242, AF Africa 243-259, OI Oceania and Indigenous 260-267.

| document | what it holds |
|---|---|
| [SingingStyles.md](SingingStyles.md) | The list of 267 styles, each with five characteristic techniques tagged by mechanism (A breath, B folds, C tract, D pitch, E vibrato, F ornament, G time, H words). |
| [SingingTechniques.md](SingingTechniques.md) | The 1335 techniques clustered into 113 clusters, by style family first; nearest clusters across families. The likely shape of the singer's controls. |
| [SingingOrnaments.md](SingingOrnaments.md) | Ornamentation culture per style, two paragraphs each. |
| [SingingVibrato.md](SingingVibrato.md) | Vibrato per style, two paragraphs each. |
| [SingingBreathing.md](SingingBreathing.md) | Breathing per style, two paragraphs each. |
| [SingingVoiceProfiles.md](SingingVoiceProfiles.md) | 23 aspects per style, from seven experts: the folds, the tract, articulation, time and expression, emotional projection, the room and the sound engineering. |
| [SingerLanguages.md](SingerLanguages.md) | 100 languages, each with its own emphasis (sounds, stress, tone, length, what singing does to it), and the sounds puhuja is missing. |

### Reviews of the landscape

Background reading, with corrections for round 2. Their candidates are already gathered in SingerRequirements.md.

| document | review | in the requirements |
|---|---|---|
| [SingingAnthropology.md](SingingAnthropology.md) | Eight anthropologists' reviews: the taxonomy, factual errors per style, missing traditions, the traditions' own terms. Its proposed gates and its ownership framing were rejected by the owner (a red line); the facts and terms are used. | 2.15 |
| [SingingComposerReview.md](SingingComposerReview.md) | Three composers' reviews: the score contract, the singer's licence to add by style, the setting and the harmony leading the line, ensembles, test pieces. | 2.16; P1, P8, F7, H12, H24-H27 |
| [SingingEngineerReview.md](SingingEngineerReview.md) | Two sound engineers' reviews: the chain's order, chains by style family, the microphone's near field, pitch correction, dynamics after compression. | 2.17; S1, Y15 |

### The design

| document | what it holds |
|---|---|
| [SingerDesign.md](SingerDesign.md) | **The design** (2026-12-06, drawn from round 1 and the reviews; the owner's answers in its section 18). One equation form on three clocks (the line of about 25 rows, the body, the physics); everything that happens as a gesture on one score; jumps, a two-well register row and the vibrato wheel for what is not smooth; a reading layer that decides, and a rehearsal where it meets the equation; the technique practised from a school's aims; voices, languages and styles as data on a cascade; ensembles as coupled singers; capture, channel and room; what puhuja must grow; checks; the hard cases; an order of building; open questions. |

### Early design notes (inputs to the design)

| document | what it holds |
|---|---|
| [SingingDesignIdeas.md](SingingDesignIdeas.md) | 100 brainstormed design ideas in 11 groups (layers, score reading and licence, the phrasing equation, breath, folds, tract and words, pitch and ornaments, style as data, ensembles, microphone and chain, practice): seeds for the design, not decisions. |
| [SingingODE.md](SingingODE.md) | Phrasing as a differential equation of about 25 features led by the director's focus, one curve per part; breathing at a word-final t, k, p, d. The composers ask for a reading layer above it and jumps in it (K6). |
| [PracticingSinging.md](PracticingSinging.md) | The dynamics practice the equation needs: where the singer is now (pppp-ffff measured 11-14 dB with its own compressor, 24-28 dB without), why, and the plan. |

### Shared with the other instruments

| document | what it says about singing |
|---|---|
| [Phrasing.md](Phrasing.md), [Phrases.md](Phrases.md) | Phrasing and joins for every instrument, the singer among them. |
| [Breathing.md](Breathing.md) | The breath as the measure of a phrase for every player; the choir's staggered breathing and the singer's heard breath in, both built. |
| [Ornaments.md](Ornaments.md) | Ornaments as playing into what is free, for every instrument. |
| [research/choir.md](research/choir.md) | The choirs (GM 53, 54): research and what is built. |
| [research/solo_or_section.md](research/solo_or_section.md) | When a voice part is one singer, a section or a choir. |
| [research/band_room.md](research/band_room.md) | The rooms of pop and rock, the lead singer's room among them. |

## The code today

| file | what it does |
|---|---|
| src/jazzsinger.cc, .h | The lead singer: the director's plan per phrase, breaths, vibrato, scat, tuning by ear, its own compressor (2 : 1, to move to the vocal chains, E1). |
| src/singline.cc, .h | The singer's line (SingerDesign.md 3, 4.1): the rows' table, gestures, jumps, the wander, the exact step; solved for the whole part before it is sung. In use: L, W, the vibrato's urge and extent, the mouth's opening (`PJ_SINGER_LINE`). Checks: tools/singlinetest.cc. |
| src/singerdyn_data.h | The lead singer's practised dynamics (`./pajupilli -singer-dynamics`): the level each breath pressure gives, by voice and key. The mezzo and the baritone so far. |
| src/singerintone_data.h | The lead singer's practised intonation, generated (`./pajupilli -singer-intonation [voice ...]`, about 25 minutes on 32 threads for two voices; then build again): the folds' tension known beforehand, in cents, by voice, key, vowel, breath pressure and the colour's shelf, found with the ear off. Used in a song as feed-forward with the ear on (`PJ_SINGER_INTONE=0`: not). To be practised again after any change to the voice model, the shields, the tension by pitch or whether a voice has practised dynamics; `PJ_SINGER_INTONE_PROBE=1 ./pajupilli -singer-intonation` measures what the table leaves and writes nothing. The mezzo and the baritone so far (SingerDesign.md 17). |
| src/puhuja/ | The speech and singing synthesizer (folds and tract), a copy of puhuja; every change recorded in src/puhuja/CHANGES.md. |
| src/choir.cc, .h | The choirs. |
| src/lyrics.cc, .h | Words to syllables and their stress. |
| src/musicxml.cc, src/midifile.cc | The score readers: notes, lyrics, marks. The gaps round 1 found are listed under K3 in SingerRequirements.md. |

## Reading order

For the whole picture: this file, SingerRequirements.md sections 0-1 and 5 (the priorities), then the reviews'
summaries at the top of each. For one style: its number, then its entry in SingingStyles.md, SingingOrnaments.md,
SingingVibrato.md, SingingBreathing.md and SingingVoiceProfiles.md, and the anthropologists' notes on its family.
