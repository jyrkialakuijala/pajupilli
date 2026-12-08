# Chinese singing: Mandarin words, the folk song and the national style (2026-12-08)

Notes for src/lyrics_zh.cc/.h (the words) and src/sing_zh.cc/.h (the manner). What was built and measured is in
SingerDesign.md section 17, step 9.

## The syllable

A Mandarin syllable is an initial (声母, optional), a final (韵母) and a tone. The final has up to three parts: a
medial glide (i, u, ü), the main vowel, and an ending (i, u, n, ng; r in erhua). Chinese singing teaches the
syllable in three parts, and the teaching goes back to the kunqu treatises (Shen Chongsui's Duqu xuzhi, 1639; Xu
Dachun's Yuefu chuansheng, 1748) and is the common ground of opera, folk and conservatory singing today:

- **字头, the head:** the initial and the medial. Short and clear: "咬字" (biting the word). The consonant is
  made firmly and released at once; the medial is a quick glide, never a held vowel ("jia" is not "ji-a").
- **字腹, the belly:** the main vowel. It takes the note, and all of a melisma. The mouth's shape is kept still
  through it; a compound final's first sound is the one held ("ai": a held, not a-i evenly).
- **字尾, the tail:** the closing i or u, the n or ng. "归韵" (returning to the rhyme) and "收声" (closing the
  sound): the tail is placed late, just before the note ends or the next syllable begins, and it must be there: an
  "an" sung without its n is a different word. The owner's diction notes give the belly 90 % of a compound vowel.

The thirteen rhyme groups (十三辙) of the northern stage and the four mouth shapes (四呼: open 开, even-teeth 齐
(i), closed 合 (u), pursed 撮 (ü)) classify the finals by the belly and the medial: the model's table has the same
division (medial, belly, tail, coda).

## The sounds, and what puhuja has for them

| pinyin | IPA | how it is made here |
|---|---|---|
| b d g | p t k (unaspirated, voiceless) | puhuja's lenis b d g (voiced between vowels: approximate) |
| p t k | pʰ tʰ kʰ | puhuja's aspirated p t k (its English setting): a breath's noise of 95 to 110 ms before the voice |
| z c | ts tsʰ | dz and ts (t released into s) |
| zh ch sh | ʈʂ ʈʂʰ ʂ | dʒ, tʃ and ʃ moved back (0.73 of the tract) under a tongue half-way to ɚ's: approximate |
| r | ʐ ~ ɻ | the approximant ɹ: approximate (no friction) |
| j q x | tɕ tɕʰ ɕ | dʒ, tʃ and ʃ moved forward (0.80) under i's tongue: approximate |
| h | x ~ h | the velar fricative, its slit 1.3 x wider (lighter than German's ach-sound) |
| e | ɤ | ʌ half-way to the neutral vowel: approximate (ɤ is ʌ's close neighbour, unrounded, back) |
| -i after z c s | ɹ̩ (ɿ) | i 0.55 of the way to the neutral vowel: approximate |
| -i after zh ch sh r | ɻ̩ (ʅ) | i 0.55 of the way to ɚ: approximate |
| ü | y | puhuja's y |
| ian, üan | jɛn, ɥɛn | ɛ for the a |
| ong, iong | ʊŋ, jʊŋ | ʊ |
| er, erhua | ɑɻ / ɚ | an open central vowel and ɹ as the coda; in erhua the tail i and the n give way to the r |

The three sibilant rows differ in the noise's pitch: s highest (about 6 to 8 kHz), ɕ next (4 to 5 kHz, with strong
i-like transitions into the vowel), ʂ lowest (2.5 to 3.5 kHz, the tongue's tip turned up, a cavity under it). In a
tube model the noise's peak follows the cavity in front of the narrowing: so ɕ is placed in front of ʃ and ʂ behind
it, whatever the textbook's place names suggest.

In sung Mandarin the neutral tone's reduced vowels are sung as full ones on their note (的 is sung "de" with a
clear ɤ, sometimes "di" in older style), lightly.

## Tone and melody

- Spoken tones on Chao's five-level scale: first 55 (high level), second 35 (rising), third 214 (low, dipping;
  21 before another syllable), fourth 51 (falling), neutral (short, its height from the tone before).
- In song the melody carries the pitch. How far composers follow the tones differs by genre: kunqu and the
  narrative genres (and Cantonese opera) set the tones strictly (依字行腔, "the tune moves by the word"); Chinese
  art song from Zhao Yuanren (Chao Yuen Ren) on cares about it (he wrote on it: a level tone on a held or high
  note, an oblique one moving); modern pop largely ignores Mandarin's tones.
- What stays in performance is an inflection at the note's start (字头的声调): a second tone comes up into the
  note, a third from further below with a slower rise, a fourth drops onto the note from a little above; a first
  begins on the pitch. This is "正字" (setting the word right) by ornament: where the melody goes against the
  tone, the singer adds a small grace before the note so that the word is still heard. It is strong in opera and
  folk song, lighter in the national style, and nearly absent in Western-style art-song delivery.
- Sizes used here (folk; the national style 0.7 of them, the art song 0.2): second tone from 60 cents under over
  90 ms, third from 95 cents under over 130 ms, fourth from 70 cents above over 80 ms. Half when the melody
  already moves that way into the note, 0.7 when it moves against it.

## The manner

- **Folk song (民歌, 原生态):** the natural voice, bright and forward, the words first; a straight tone, little or
  no vibrato; much local ornament (润腔). Southern (Jiangnan) small tunes (小调) such as 茉莉花 are stepwise,
  delicate, full of short melismas and turns; northern songs (陕北信天游, 山西, 东北) leap by fourths, are sung
  high and loud, and throw the phrase's last note down (甩腔) or up.
- **The national style (民族唱法)**, the conservatory's since the 1950s (Jin Tielin's school the best known): the
  folk voice's brightness and clear words on a trained, supported voice: a high, forward placement ("靠前",
  "明亮"), little covering, a narrow quick vibrato that arrives late or a straight tone, the head-belly-tail
  diction kept strictly.
- **Art song (艺术歌曲)** from the 1920s (Xiao Youmei, Zhao Yuanren, Huang Zi, Qing Zhu): the Western classical
  voice with Chinese diction; later singers mix in the national style's brightness.
- **Ornaments (润腔):** the slide (滑音: up 上滑, down 下滑) into or out of a note, commonest over the pentatonic's
  minor third; the grace note (倚音), usually from the scale's next note above; the mordent-like 波音; the
  trembling 颤音; the falling release (甩腔) of northern phrase ends; the 顿音 (a stopped note).
- **Tuning:** the pentatonic's notes as the instruments have them; nothing changed here.

## What is built and what is not

The aspiration contrast was tried two ways (PJ_LYRICS_ZH_STOPS). 0: the unaspirated p t k for b d g and the same
with an h after them for p t k: measured, the h after a voiceless stop is a silent lag of 45 ms, its noise 42 dB
under the vowel, so the pairs differ in timing alone. 1 (the default): the voice's own aspirated p t k against its
b d g: the noise before the voice 0 to 15 ms against 95 to 110 ms, 15 to 25 dB under the vowel; the price is that
b d g are voiced between vowels, which Mandarin's are not. The ear decides.

Built: the reader (characters by table, pinyin with marks, numbers or none), the head-belly-tail timing through
the singer's own syllable plan (the medial as a short vowel on the beat, the belly 0.88 of a compound vowel, the
nasal tail as the late coda), the tones' inflections by manner, slides, grace notes, falling releases, the
vibrato by manner, the larynx's height by manner.

Not built: tone sandhi (a third tone before a third is read as written; 一 and 不 by the table's reading, unless
the pinyin gives it); the choice between a character's readings by its word (the commonest reading only, some
particles as lyrics have them); the 波音 and 颤音; a thrown release upward; dialect readings (a Sichuan or
Shaanbei song is sung in standard Mandarin); two syllables on one note; Cantonese and the other Chinese languages.

## Sources

Written from what is generally known of these works; none was re-read for this note, and the web was used only
for the Unihan data.

- The Unicode Han Database (Unihan), Unihan_Readings.txt, kMandarin: the character table (Unicode License v3).
- Duanmu San, The Phonology of Standard Chinese (2nd ed., 2007): the syllable, the finals, the apical vowels.
- Lee Wai-Sum and Eric Zee, "Standard Chinese (Beijing)", Journal of the IPA 33 (2003): the sounds' IPA values.
- Chao Yuen Ren, A Grammar of Spoken Chinese (1968) and his notes on tone and tune in Chinese song ("Tone,
  intonation, singsong, chanting, recitative, tonal composition and atonal composition in Chinese", 1956).
- Shen Chongsui 沈宠绥, 度曲须知 (1639); Xu Dachun 徐大椿, 乐府传声 (1748): head, belly, tail; 归韵, 收声.
- The national style's teaching (Jin Tielin's school) as Chinese conservatory pedagogy describes it: from general
  knowledge, no single source read for this note.
- The owner's diction notes on two Mandarin songs (SingerRequirements.md W9): the three sibilant rows, the apical
  vowels, the aspiration contrast, -n against -ng, the belly vowel at 90 %.
