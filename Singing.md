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
| src/singervowel_data.h | The words' vowels as practised, generated (`./pajupilli -singer-vowels`, about 6 minutes for the mezzo and the baritone; then build again): each vowel the lyric readers make (French u, eu and nasal vowels, German and English ones), held on every key, its level against the practice's "ah"; a sung word's vowel is evened by its own row (`PJ_SINGER_VOWEL_OWN=0`: by the nearest of the six of src/singerdyn_data.h). |
| src/sing_formant.cc, .h | The singer's resonance aims (`PJ_SINGER_FTUNE`, off until heard; SingerDesign.md 17, research/singer_formant_tuning.md): the tract's resonances computed from its area function (`tractResonances`, chain matrices), the practice `./pajupilli -singer-formants` (`practiseFormants`: every voice, vowel and key held at twelve mouth shapes from covered to open; `PJ_SINGER_FORMANT_CHECK=1`: the keys held as sung, their level, ring and pitch printed), the plan (a path through the keys that keeps the vowel, steps the first resonance off a booming partial, keeps a woman's at her pitch and lets a man's fall under the second partial in his passaggio) and the per-note shape (`formantFrame`, puhuja's `Expr::open` and `Expr::cover`). |
| src/singerformant_data.h | The resonances as practised, generated (`./pajupilli -singer-formants` with the singer's knobs as they will be sung, about 2.5 minutes for the mezzo and the baritone on 30 threads; then build again): for a voice, a throat (`PJ_SINGER_THROAT` on or off), a vowel sound and a key, the first and second resonance, the level, the ring and the pitch's miss at each of the twelve shapes, and the opening the singer gives the note by itself. Rows of other voices and of the other throat are kept. |
| src/puhuja/ | The speech and singing synthesizer (folds and tract), a copy of puhuja; every change recorded in src/puhuja/CHANGES.md. |
| src/choir.cc, .h | The choirs. |
| src/lyrics.cc, .h | Words to syllables and their stress. Latin sung the Italian (Roman) or the German way, chosen by the score's composer (`PJ_SINGER_LATIN`). |
| src/lyrics_iberian.cc, .h | Spanish (Latin America's and Spain's) and Portuguese (Brazil's and Portugal's) words to syllables: the letter rules, the stress, the open and closed vowels, sinalefa, the guess of the language and the rule for the variety (`PJ_SINGER_LANG=es`, `es-es`, `pt`, `pt-pt`; `PJ_LYRICS_TRACE=1` prints the sounds in IPA). SingerDesign.md 17, 2026-12-08. |
| src/lyrics_bantu.cc, .h | isiZulu, isiXhosa, Sesotho and Kiswahili words to syllables: the open syllable (a hyphenation's stray consonant moved on, a nasal with its own note, an elided vowel), the weight on the last syllable but one, the breath of ph th kh, hl dl, the clicks' stand-ins, Sesotho's vowels, the guess; `-bantu-ipa` |
| src/sing_african.cc, .h | The Southern and East African choir's manner for a choir score: isicathamiya, mbube, makwaya, call and response (the leader found, the bass's balance, the straight tone, the group's shared slides and falls, the written times); `SingManner`, `PJ_CHOIR_MANNER` |
| research/singing_african_choral.md | The languages' sounds and the choir styles, with sources |
| src/lyrics_finnic.cc, .h | Finnish and Estonian words to syllables, in puhuja's own phonemes: long vowels, the divided and held long consonants (`LyricSyl::codaMs`), ng nk, the opening diphthongs ie uo yö, the final gemination where certain; Estonian's õ, three stop lengths, palatalisation; the guess of the language (`PJ_SINGER_LANG=fi`, `et`; `PJ_LYRICS_FI_*`, `PJ_LYRICS_ET_*`) |
| src/sing_finnic.cc, .h | The Finnish and Estonian manners: runolaulu (the Kalevala metre's lines recognised: straight tone, the accents by the feet, an even level, the speech school, no director's ornaments), tango and iskelmä (a late, restrained vibrato), Lied and hymn (the classical manner); `PJ_SINGER_FINNIC=runo`, `tango`, `lied`, `0` |
| research/singing_finnic.md | Finnish and Estonian diction for singing, the runo song, the tango: what was built from, and the sources |
| src/lyrics_ja.cc, .h | Japanese words to syllables: kana and rōmaji (Hepburn, kunrei) read by the mora, the moraic nasal by what follows, the doubled consonant's closure, long vowels, the particles, a small kanji table; the guess of the language (`PJ_SINGER_LANG=ja`); `PJ_LYRICS_JA_NASAL_G`, `PJ_LYRICS_JA_U` |
| src/lyrics_arabic.cc, .h | Arabic words to syllables: the script with or without its vowel marks (a lexicon, pattern rules), romanisations with chat digits; Egyptian, classical and Levantine sounds (emphatics, the pharyngeals, q, the glottal stop, sun letters, tanwin); the language guessed by script or words |
| src/sing_tarab.cc, .h | The tarab manner on Arabic words or a maqam's tuning: ornaments in the maqam's steps, the zahfa slides for the singer, the narrow late vibrato, the qafla, raised leading tones (research/singing_arabic.md) |
| src/sing_japan.cc, .h | The min'yō and enka manners on Japanese words: kobushi on the piece's scale, yuri, the flicked release, shakuri, the sob, the fall, enka's phrase-end vibrato; chosen by the title or the music (`PJ_JA_MANNER=minyo`, `enka`, `off`; `PJ_JA_LOG=1`); research/singing_japanese.md |
| src/sing_latam.cc, .h | The Latin American manners on Spanish and Portuguese words: bossa nova, samba, bolero, ranchera, tango canción, huayno, yaraví (the clock against the beat, level and range, which notes take a vibrato, the pitch gestures, the breath in the tone, the microphone); `PJ_SINGER_MANNER`; research/singing_latin_america.md. |
| src/sing_iberia.cc, .h | Flamenco cante and Portuguese fado as manners of the lead singer: the part read before it is planned (the quejío and the melismas in the Andalusian mode's steps, terraced runs, the floating over the compás or the free palos' lengths; the fado's rubato inside the bar, voltinhas, phrase levels, the last phrase slowed) and what is asked of the voice (the cadence's degrees in cents, the wobble or the late quick vibrato, the glottal pulse of a melisma's notes, the pressed tone, the slide from below, the clean cut). `PJ_SINGER_IBERIA=cante\|fado\|0`, `PJ_CANTE_*`, `PJ_FADO_*`. Notes: research/singing_flamenco_fado.md. |
| src/lyrics_andaluz.cc, .h | The cante's Andalusian diction on the Spanish reader's sounds (a closing s breathed or dropped with the vowel opened, -ado as -ao, seseo, alma as arma, the last r l d dropped, soft ch, breathed j). `PJ_LYRICS_ANDALUZ`, `PJ_ANDALUZ_*` |
| src/lyrics_westafrican.cc, .h | Bambara / Mandinka, Yoruba and Wolof words to syllables: the seven vowels with open and close e o, nasal vowels, syllabic nasals, prenasalised stops, ɲ ŋ, Yoruba's doubly articulated p and gb (approximate), the older French-style Mande spellings; the lexical tones as far as the text gives them (`westAfricanTones`), with a list of common Yoruba words for texts without marks; the guess of the language by letters and words (`PJ_SINGER_LANG=bm`, `yo`, `wo`; `PJ_LYRICS_TRACE=1` prints the sounds in IPA with tone letters). SingerDesign.md 17, 2026-12-08. |
| src/sing_westafrican.cc, .h | The West African manners of the lead singer: the Mande jeli's (donkili and the declaimed sataro told apart by the phrase, the breath-shaped descent of level and brightness along a declaimed line, the tense bright straight voice with a shake at long notes' ends, mordents, the fall off a line's end) on Bambara words, Yoruba song's (the lead behind the beat, the chorus straight and on it) on Yoruba words, and both languages' tones as light onset gestures (`PJ_SINGER_WAF`, `PJ_JELI_*`, `PJ_YORUBA_LAG_MS`, `PJ_WAF_TONE*`). research/singing_west_african.md. |
| src/lyrics_russian.cc, .h | Russian and Church Slavonic words to syllables, Cyrillic or transliterated: soft and hard consonants, ы, the sung vowel reduction (none in Church Slavonic), the voicing rules, the stress by marks, a list of the repertoire's words, the music and the endings (`PJ_SINGER_LANG=ru`, `cu`; `PJ_LYRICS_RU_REDUCE`, `PJ_LYRICS_CU_G`). Notes: research/singing_russian.md. |
| src/sing_russian.cc, .h | The Russian manners: the Orthodox choir (a nearly straight tone, the oktavist steady and dark, slow swells) and the romance (the default manner, the vowels placed darker); `PJ_SINGER_RUSSIAN=choral`, `romance`, `off`. |
| src/sing_soul.cc, .h | The blues, gospel and soul manner of the lead singer on English words: blue notes as sung pitch by the chord heard (neutral third bent into, low seventh, the flat fifth a slide), pentatonic runs and flips landing on a beat, scoops, fall-offs, the manner's vibrato, phrases behind the beat, the meant breath, a squall's peak, a gospel choir's lead and response; `PJ_SINGER_MANNER=blues|gospel|soul|none`. Research: research/singing_blues_gospel_soul.md. |
| src/sing_registers.cc, .h | The registers as mechanisms on the lead singer, and the Alpine yodel: the plan of thick (chest, M1) or thin fold (falsetto, head: M2) note by note by the school (mix: no break; break: two wells with hysteresis; yodel: by pitch, vowel and leap; `PJ_SINGER_REGISTERS`), the thick fold's closed phase by the level, the flip (20 ms, no glide), a yodel recognised by its syllables or the piece's name (`PJ_SINGER_YODEL`), the alphorn's natural scale (`PJ_YODEL_NATURAL`); through puhuja's `Synth::Expr::thin` and `squeeze` (src/puhuja/CHANGES.md 2026-12-08). research/singing_registers_yodel.md; SingerDesign.md section 17 step 6. |
| src/lyrics_zh.cc, .h, src/lyrics_zh_table.h | Mandarin words to syllables: Chinese characters (the table, generated by tools/zhtable.py from the Unicode Han Database) and pinyin with tone marks, numbers or none; head, belly and tail; the tones (`PJ_SINGER_LANG=zh`, `PJ_LYRICS_ZH`, `PJ_LYRICS_ZH_STOPS`). |
| src/sing_zh.cc, .h | The Chinese manner for Mandarin words: the tones' inflections on the pitch line, slides, grace notes, the falling release, the vibrato and the larynx by manner: folk, northern, national (minzu), art song (`PJ_SINGER_ZH_MANNER`, `PJ_SINGER_ZH_TONE`, `PJ_SINGER_ZH_ORNAMENTS`); research/singing_chinese.md. |
| src/lyrics_hindi.cc, .h | Hindi and Braj words to syllables: Devanagari, IAST and the songbooks' romanisation, sargam, aakaar, tarana syllables; the inherent a dropped or sung by the note, aspirated, dental and retroflex stops (approximated), nasal vowels; the guess by script, marks and words (`PJ_LYRICS_HI_*`) |
| src/sing_hindustani.cc, .h | North Indian classical singing: the raga found (title, `PJ_SINGER_RAGA`, or the scale over a drone), Sa from the drone, the raga's just tuning set for the piece; the singer's plan of meend, kan, andolan, gamak, khatka and murki without vibrato, the sam kept; a bhajan's plain manner (research/singing_hindustani.md) |
| src/musicxml.cc, src/midifile.cc | The score readers: notes, lyrics, marks. The gaps round 1 found are listed under K3 in SingerRequirements.md. |

## Reading order

For the whole picture: this file, SingerRequirements.md sections 0-1 and 5 (the priorities), then the reviews'
summaries at the top of each. For one style: its number, then its entry in SingingStyles.md, SingingOrnaments.md,
SingingVibrato.md, SingingBreathing.md and SingingVoiceProfiles.md, and the anthropologists' notes on its family.
