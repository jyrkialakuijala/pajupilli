# Japanese singing: the words, min'yō and enka (2026-12-08)

What the singer was taught for Japanese songs, where it comes from, and what is still approximate. The code:
`src/lyrics_ja.cc/.h` (the words), `src/sing_japan.cc/.h` (the manners). The build log's entry: SingerDesign.md 17,
step 9.

## The words

Japanese is sung by the mora. A kana is a mora and a score gives it a note; the exceptions are the three special
morae, which are exactly what a singer's diction is about:

- **ん** (the moraic nasal) takes a note of its own and is sung on the nasal itself, the mouth closed where the next
  sound will be made: [m] before p b m, [n] before t d n ts ch j z r, [ŋ] before k g, a uvular [ɴ] before a pause.
  Before a vowel, y, w, s, sh, h, f there is no closure at all: the vowel before it is held with the velum low (a
  nasalised vowel). (Vance, *The Sounds of Japanese*, ch. 5; the same rule in every singing-diction text.)
- **っ** (sokuon) is the closure of the consonant that follows, a mora long. Sung, the vowel before it is cut short
  and the closure held: it belongs to the end of the note before.
- **the long vowel** (ー, a macron in rōmaji): the vowel goes on, on its own note sung again without a consonant.

The sounds that differ from the European languages already sung: u is unrounded and further forward ([ɯ], F2 near
1200-1400 Hz against a cardinal u's 800); r is one tap [ɾ]; fu is made with both lips [ɸ]; shi, chi, ji are
alveolo-palatal [ɕ tɕ dʑ]; hi is [çi]; tsu the affricate. Speech devoices i and u between voiceless consonants
("sh'ta", "des'"); singing does not: each kana has its note and its vowel is sung whole. を is o. The particles は
and へ are wa and e.

**The nasal g** (bidakuon): g inside a word and the particle が as [ŋ] is the old Tokyo standard, kept as the
"beautiful" pronunciation by announcers, in min'yō, enka and school singing while everyday speech has largely lost
it. On for the two manners, off for plain Japanese singing (`PJ_LYRICS_JA_NASAL_G`).

Rōmaji in Western scores comes in Hepburn's spelling (shi chi tsu fu ji sha) and the kunrei one (si ti tu hu zi
sya); both are read. Kanji are not read (a reading needs a dictionary and the context): a table of about fifty
characters covers the test songs' words, an unknown one is named in the log.

## The scales

Koizumi Fumio's four tetrachords (a fourth with one note between) give the pentatonic scales: min'yō (minor third +
whole tone: E G A B D), miyako-bushi or in (semitone + major third: E F A B C), ritsu (whole tone + minor third),
Ryūkyū (major third + semitone). Sakura Sakura is in the in scale; most min'yō of Honshū in the min'yō or the yō
scale. Enka's melodies are in the *yonanuki* ("fourth and seventh left out") major and minor scales, Western keys
with two degrees dropped: the minor one, A B C E F, has the same five notes as the in scale and another tonic, which
is why enka sounds both Western and Japanese. The singer does not need to name the scale to ornament in it: the
kobushi's notes are the piece's own five notes (the neighbours of the held note among them); the name is found for
the log by the last note.

## Min'yō

A bright, tense, forward voice, high in the range, with almost no vibrato in the Western sense. What moves instead:

- **kobushi** ("little melody"): fast melismatic turns inside a held syllable, on the scale's notes around the main
  one, typically at the end of a syllable and before the line descends. A singer's kobushi is personal and is the
  measure of skill. Built: 2 to 5 notes of 60 to 100 ms.
- **yuri** ("swaying"): a slower, wide wavering on a long note; counted (two, three waves), uneven, growing.
- the phrase's end cut off with a short upward flick, or dropped.
- **hayashi kotoba**: the calls ("hai hai", "a dokkoisho", "choi") of the other singers. Sung here only where the
  score writes them, by the same voice.

Two rhythmic kinds: the metred songs (yagibushi style, with drum and shamisen: Sōran Bushi, Yagi Bushi) and the free
rhythm ones (oiwake style, with shakuhachi: Esashi Oiwake), where the long notes with their kobushi and yuri are the
whole song. Only the metred kind is handled: a free-rhythm song in a score is sung in the score's time.
(David W. Hughes, *Traditional Folk Song in Modern Japan*, 2008; Koizumi, *Nihon dentō ongaku no kenkyū*.)

## Enka

The ballad with a Western band (strings, guitar, saxophone), since the 1960s the genre's own *kata* (patterned
forms; Christine Yano, *Tears of Longing*, 2002):

- **kobushi** on chosen notes, far fewer than in min'yō: once or twice a phrase, on a long note before a descent;
- the phrase's last long note held straight and then given a strong, wide, slowish vibrato (about 5 Hz, 50 to 100
  cents either way) — the genre's signature;
- **shakuri**: a note bent into from below (karaoke scoring machines count shakuri, kobushi, fall and vibrato by
  these names);
- **the fall**: the pitch let go downward at a phrase's end;
- the sob or catch at the start of an emotional word: a glottal squeeze with a dip of the pitch.

Built as pitch and breath gestures on the notes of the score; nothing in the vocal tract is changed.

## What is approximate, and what was not built

- The alveolo-palatal ɕ is ʃ moved to the hard palate under i's tongue; tɕ dʑ are puhuja's ʧ ʤ unchanged; ɸ is f at
  the lips, ɯ is u a third of the way to the neutral vowel. The ear decides whether these are near enough.
- The min'yō voice itself (bright, tense, high placement) is not built: the timbre is the voice coach's work on the
  tract and the source; the manner here is pitch, breath and vibrato only.
- Kobushi are drawn from five figures. A real singer's are learnt song by song, and differ by region and school.
- No free rhythm (oiwake). No utai (Noh), no gidayū, no shōmyō, no Okinawan manner (the Ryūkyū scale is only named).
- The sob has no creak or break in it (that would be the glottal source's work).
- Pitch accent of the spoken word is not used (a song's melody overrides it; composers of shōka often follow it).
- The Sōran Bushi score used in the tests is a transcription from memory in the min'yō scale: approximate.
