# Singing in Russian and Church Slavonic (2026-12-08)

What the singer needs of the two languages and of the Russian choral and romance manners, and how much of it
src/lyrics_russian.cc and src/sing_russian.cc build. The sources are named from memory at the end; nothing here was
checked against them on the day, and the stress list was written by hand.

## Sung Russian (lyric diction)

Singers' Russian is the old Moscow stage norm slowed down: the same sounds as careful speech, with the unstressed
vowels reduced less, because a reduced vowel has to be held for a whole note.

- **Soft and hard consonants.** Nearly every consonant comes in two kinds. A consonant is soft (palatalised: the
  tongue's body raised toward the hard palate through it, as for j) before е ё и ю я and ь; ж ш ц are always hard
  (и after them sounds ы, е sounds э), ч щ й always soft. The softness is in the consonant and its transitions,
  not an added [j]: the commonest foreign fault is "nyet" with a full glide. A real j comes only from я ю е ё at a
  word's start, after a vowel and after ь ъ ("пью", "семья"), and from й.
  - Built: the consonant's own sound with the tongue body 0.7 of the way into j's shape through it (Shape::shapeAs).
    Measured, that shape is heard on l and the fricatives but not on the stops and nasals (their sound is over
    before the tongue shows), so before a o u and the reduced vowels the consonant lets go through a 45 ms j at
    0.8 of its level (PJ_LYRICS_RU_SOFT_GLIDE_MS, _LEVEL): a transition's length, not the full glide of the
    foreign "nyet"; before i and e nothing is added. The soft t d after a vowel let go through a short s z
    (PJ_LYRICS_RU_SOFT_T 0.2; not straight before a vowel: an affricate there left the whole note about 10 dB
    under its level); the soft x is ç. Approximate: the lips' and the velars' softness is the same tongue gesture
    (the velars' closure is not moved forward); whether 45 ms reads as soft or as "ny" is for the ear.
  - Measured (one syllable on C3, dry, the share of the sound over 1.5 kHz against under it in the vowel's first
    tenth of a second): на -12 dB, ня -4; та, тя, да, дя, пя alike (-12..-13 hard, -3..-4 soft), the vowel's level
    the same (60-61 dB); ла -25..-29, ля -2..-17.
  - с з т д н are softened by a following soft т д н, н by ч щ ("песня", "кончик"): built; the weaker cases (before
    soft labials, the old "дверь" with dʲvʲ) are not.
- **л.** The hard л is dark (velarised, the tongue's back drawn down and back), the soft one clear and palatal.
  Built: the tongue's body half-way to ɑ's for the hard one, j's for the soft.
- **ы** [ɨ]: a close central unrounded vowel; sung, it is held as one vowel, not a glide ɯi. Built: puhuja's ɨ (i's
  tongue drawn half-way to the neutral vowel's, added for European Portuguese the same day).
- **ж ш** are hard (retroflex-like, ʐ ʂ), **щ** a long soft ɕː, **ч** tɕ, **ц** ts. Built: ʒ ʃ as they are (the
  retroflex colour is not made: approximate), щ as ʃ under i's tongue, 130 ms long (PJ_LYRICS_RU_SHCH_MS): longer and
  with a palatal exit, but its noise is not brighter than ш's (centroid 3.9 kHz both; made from s further back it
  came out 3.6-4.2 kHz, с itself 4.4: no clear gain, so the plain ʃ is kept; approximate), ч as tʃ with half the
  softening, ц as t and s, two sounds (as one affricate the note after it was 10-16 dB too quiet).
- **р** rolled: one tap between vowels, a short trill elsewhere.
- **Voicing.** A word's last b d g v z ʒ are unvoiced ("сад" sat, "друг" druk, "хлеб" xlʲep); a run of obstruents
  takes the voice of its last ("всё" fsʲo, "сделать" zʲdʲ-), but в does not voice what stands before it ("свет").
  Prepositions lean on the next word ("в саду" f sadu, "с тобою" s taboju, "к дому" g domu). Built.
- **г**: [g]; [v] in the endings -ого -его and in сегодня, его; [x] in Бог and before к (лёгкий, мягкий). Built.
  (много, строго, дорого keep g.)
- **Single words and groups**: что, чтобы, конечно, скучно with ʃ; сч зч as щ (счастье); the silent letters of
  солнце, сердце, поздно, -стн- (грустный), здравствуй, чувство; -тся -ться as tsa. Built.
- **Vowel reduction as sung** (the conservative norm of the diction books):
  - о and а just before the stress and at a word's beginning: [a] ("молоко" m-ʌ-la-ko, "она" ana); elsewhere
    unstressed a darker short [ʌ] where speech has ə ("хорошо" xʌraʃo, "слово" slovʌ).
  - е and я before the stress: [ɪ] with the consonant before it soft ("меня" mʲɪnʲa, "язык" jɪzɨk); after the
    stress е is [ɪ] inside the word and [ɛ] at its end ("поле", "-ое", "-ие" keep their e), я is [ʌ] ("время").
  - е after ж ш ц unstressed: [ɨ] ("жена").
  - у и ы are not reduced.
  - PJ_LYRICS_RU_REDUCE: 1 this; 0 every vowel as written (a choir's very slow tempo, or an "okanye" reading);
    2 the spoken ə.
- **е stressed**: [ɛ]; closer, [e], between two soft consonants ("день", "петь"). **ё** is always stressed, [o]
  after a soft consonant.
- **Stress** is not written and decides every vowel around it. Built, in this order: an accent mark in the text
  (U+0301; scores for learners and the church books print it), ё, a hand-written list of about 500 word forms of
  the liturgy and the romances (src/lyrics_russian.cc, kStress), a one-syllable word; then **the music**: composers
  set the stressed syllable on the stronger beat and the longer note, so of an unknown word's syllables the one
  whose note stands out (the bar's first beat 1, its middle 0.75, another beat 0.5, off the beat 0.2, plus 0.2 a
  beat of length; it must lead by 0.12) is taken as stressed; then a few endings (-ание -ение, the adjective
  endings, -ать -ил -ала) and at last the syllable before the last for a word ending in a vowel, the last for one
  ending in a consonant. The words without stress (и, в, на, не, но, с, к, у, о, от, по, за, из, до, же, ли, бы,
  а, да, ни, для, без, под, над, при) are sung lightly and lean on the next word.
  What this cannot do: a word that is in no list and whose stressed syllable falls on a weak beat (syncopated
  settings, Mussorgsky's speech rhythms, chant in free rhythm) is read by its ending and may be wrong; the trace
  (PJ_LYRICS_TRACE=1) says for every word what decided ("m l 1 b e").

## Church Slavonic as Russian choirs sing it

The liturgical language of the All-Night Vigil, the Liturgy and the sacred concertos (Bortniansky, Tchaikovsky,
Rachmaninoff, Chesnokov, Kastalsky, Grechaninov) is read in the Russian recension with these differences from
Russian:

- **No vowel reduction.** Every vowel has its written quality: о stays [o] in every place ("Богородице" bo-go-ro-,
  not ba-ga-ro-), е stays [e], я stays [a]. This is the plainest mark of the church reading and the easiest to
  hear. Built (the language's rule, no knob).
- **е never becomes ё**: "поем", "живет", "твое" with e. Built (a ё in a Church Slavonic text is read as е).
- **-аго, -яго, -ого, -его as written**, with g: "святаго", "единаго", "твоего". Built.
- **г.** Two traditions: the old clerical [ɣ] (a voiced fricative, from the Kiev-trained clergy, kept longest in
  Господи, Бога, благо-, Богородице), and the plain stop [g] of the Moscow and Petersburg choirs, which is what
  the choral editions' pronunciation guides ask of choirs today. The stop is taken as the choral norm; Бог ends in
  [x] in both. PJ_LYRICS_CU_G=gh gives the fricative in the words named.
- **The final consonants are unvoiced and the runs assimilated as in Russian** (a Russian choir does not sing
  "Бог" with g or "хлеб" with b), and the soft and hard consonants are Russian's.
- **щ** as in Russian (ɕː), not the Bulgarian ʃt.
- **Stress as printed** where the edition gives it (read: U+0301, the grave, the kamora); else the list, the music,
  the endings as above.
- The old letters are read as their modern ones: ѣ е, і и, ѡ о, ѧ я, ѵ и, ѳ ф, ѕ з; a final ъ is silent.

Which language a text is in: Cyrillic letters make it Russian; it is Church Slavonic when two of its typical words
are there (Господи, помилуй, Богородице Дево, аллилуия, присно, во веки веков, аминь, еси, небесех, иже, яко, отче,
благослови, святый, Христе, воскресе, днесь, ныне, слава, -аго ...), or one of them and a title or names that say
a liturgy (vigil, vespers, liturgy, всенощное, литургия, тропарь, Chesnokov, Bortniansky, op. 37 ...). A
transliterated text is found by the same words in Latin letters and read back into Cyrillic.

## Transliterations

Scores for Western choirs print a singer's transliteration: zh kh ts ch sh shch, ya yu yo (ye), y for both ы and
й, an apostrophe for ь ("Bogoroditse Devo, raduysya", "Gospod' s Toboyu", "tol'ko"); scholarly editions č š ž c j
and ʹ. Both are turned into Cyrillic letters before reading (y: й after a vowel, at a word's start and before a
vowel, else ы; i after a vowel and not before one: й; e at a word's start э). What is lost: e for both е and э
inside a word (read as е), the ё printed as e (unless the edition writes yo or ë), ia at a word's end (read ия).

## The manners

- **The Orthodox choir.** Unaccompanied, in four to eight parts with the basses divided and the oktavists an octave
  under the second basses where the composer writes it (the low B flat of Rachmaninoff's "Ныне отпущаеши", the
  low A's and G's of Chesnokov and Kastalsky). The sound the tradition's descriptions agree on: a nearly straight
  tone in the sopranos, altos and tenors (boys' voices in the old Synodal choir), a very connected line with the
  consonants late and short, slow swells over the long chords instead of accents, the text's own rhythm rather
  than the bar's, dark covered vowels, and the low basses steady, with hardly any vibrato, as a pedal under the
  choir.
  Built (src/sing_russian.cc): the vibrato extent of every singer x 0.35 on top of the choir's 0.55 of a soloist
  (so about a fifth of a soloist's), the baritones and basses x 0.5, the profondo x 0.3; the larynx 0.4 cm lower
  than the classical school's (0.6 for the profondo); a swell of 0.3 of the range pp .. ff (PJ_RU_SWELL; measured about 2 dB, peaking past the middle) on every note
  of 1.5 s or more (PJ_RU_SWELL_S). Measured on the test hymn, dry, one part alone: the soprano's vibrato (the
  pitch's wavering at 4.5-7 Hz, median over the held notes) 11.0 c either way in the default manner, 3.6 c in
  this one; the profondo's 13.9 -> 5.4 c, its spectrum's centre (200-5000 Hz) 759 -> 716 Hz, its A1 at 54.9-55.0
  Hz and B flat 1 at 58.1-58.3 Hz. A choir part named basso profondo or oktavist, or a bass part reaching under
  D2 with words in these languages, is sung by the profondo (PJ_RU_OKTAVIST=0: not). The profondo of the voice table reaches A1 (MIDI 33), which
  covers the Vigil's B flat 1; G1 and below (Chesnokov's low G) are out of its range.
  Not built: the later, shorter consonants; the text rhythm of an unmetred chant (the score's rhythm is sung as
  written); staggered breathing (each singer still breathes at the phrase's breaks); the boys' sound.
- **The romance** (Glinka, Dargomyzhsky, Tchaikovsky, Rachmaninoff): the romantic solo manner the singer has, with
  Russian diction; the Russian school's vowels are placed darker and further back than the Italian's (a lowered
  larynx, "covered" a and o). Built: the tract 0.3 cm longer (measured on the Tchaikovsky phrase: the centre of 200-5000 Hz 879 -> 853 Hz,
  the vibrato unchanged, 14.5 and 15.4 c); everything else is the default manner.

## Sources (from memory; not consulted on the day)

- Anton Belov, the IPA conventions of his "Libretti of Russian Operas" and Russian art song texts (the sung
  reduction: [ɑ] before the stress, [ʌ] elsewhere; [ɪ] for unstressed е я).
- Craig M. Grayson, "Russian Lyric Diction: a practical guide with introduction and annotations and a bibliography
  with annotations on selected sources" (DMA dissertation, University of Washington, 2012).
- Laurence R. Richter, "Tchaikovsky's Complete Song Texts", "Rachmaninov's Complete Song Texts" (IPA and
  word-for-word translations).
- Jean Piatak and Regina Avrashov, "Russian Songs and Arias: Phonetic Readings, Word-by-Word Translations, and a
  Concise Guide to Russian Diction".
- Vladimir Morosan, "Choral Performance in Pre-Revolutionary Russia", and the pronunciation guide of his Musica
  Russica editions ("Monuments of Russian Sacred Music": Church Slavonic sung without reduction, g hard).
- R. I. Avanesov, "Русское литературное произношение" (the stage norm: assimilations, -ого, the old soft
  assimilation of dentals).
