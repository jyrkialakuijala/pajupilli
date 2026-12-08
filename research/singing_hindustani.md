# Hindustani singing: khayal and bhajan (2026-12-08)

What the singer of src/sing_hindustani.cc and src/lyrics_hindi.cc was built on. Written from what is commonly taught of
the tradition (Bhatkhande's and Paluskar's schools' terms; the measured-intonation work of Jairazbhoy & Stone, Levy,
Rao & van der Meer; Datta et al. on shrutis; Ohala on Hindi's sounds and its schwa); no web source was fetched for
this note, so the numbers below are the commonly quoted ones and the places where sources disagree are said.

## The frame

- A **drone** (tanpura: four strings plucked in turn, Pa-Sa-Sa-Sa, or Ma-Sa-Sa-Sa for a raga without Pa such as
  Malkauns; the two middle strings the upper Sa, the last the lower) sounds throughout. Every note is heard as an
  interval over Sa. The tanpura's jawari bridge makes a rich buzzing spectrum whose partials (the 5th: Ga, the 3rd:
  Pa, the 7th...) are the reference a singer tunes to.
- **Sa and Pa are fixed** (achal svara); the other five have a lower (komal) and upper (shuddha; Ma: tivra) form.
- **Tala**: a cycle of beats; teental has 16 (4+4+4+4), its first beat **sam** the point of arrival; the ninth
  begins the khali ("empty") section. A bandish (composition) has a **mukhda**, the phrase that leads into sam, to
  which every improvisation returns; landing on sam together with the tabla is the form's main event. Between two
  sams the singer is free (bol-alap, taans against the beat, tihai: a phrase three times ending on sam).
- **Laya**: vilambit (slow, a beat a second or longer; ati-vilambit several seconds), madhya (medium), drut (fast,
  three beats a second and more). A khayal performance goes alap -> vilambit bandish with its unfolding -> drut
  bandish with taans (and perhaps a tarana, sung on syllables: ta na dere na, tom, nadir dir, yalali).
- What is sung in place of words: **aakaar** (the open vowel "aa", the norm for alap and taans in khayal), **sargam**
  (the notes' names: sa re ga ma pa dha ni), **bol** (the bandish's words), tarana syllables.

## The voice

- **No vibrato** in the Western sense. A held note is straight ("khada svara", a standing note); a note that moves
  moves by a named gesture. An even 5-6 Hz vibrato marks a singer as untrained in this music.
- Open chest-dominant tone, "aa" as the home vowel; the range centred on the middle octave with the lower octave
  (mandra) used much more than in Western classical singing; women sing about a fourth to a fifth above men
  (Sa near A3-B3 for women, C#3-D3 for men).

## The gestures

- **Meend**: a slow continuous glide between two notes, the notes between passed through without stopping (a wide
  one may touch one lightly). The soul of vilambit. Descending meends are the more common and the longer; an
  ascending one tends to linger and arrive late. Durations from a fifth of a second to more than a second. Each raga
  has its own: Yaman's Pa -> Re (through Ga) and Ni -> Dha -> Pa; Darbari's komal ni -> Pa and Ma -> Re; Bhimpalasi's
  Ma -> komal ga; Malkauns moves by meend nearly everywhere.
- **Kan** (kan-svara, a "grain" of a note): a touch of a neighbouring note before the main one, too short to be a
  note of its own (some tens of milliseconds), from above or below; which neighbour belongs to the raga (Yaman: Ni
  before Sa, tivra Ma before Pa; Darbari: Ma before komal ga, komal ni before komal dha).
- **Andolan**: a slow, gentle swing of one note, 1-2 Hz or slower, not symmetric round the note: it reaches toward
  a neighbour and comes back. A raga's property: **Darbari Kanada's komal ga and komal dha** (the ga very low, "ati-
  komal", swung under itself and begun from a touch of Ma; the dha from ni), **Bhairav's komal re and komal dha**.
  Measured studies of Darbari's ga find the pitch moving over tens of cents round a mean well under the 6/5 minor
  third (316 c): about 270-300 c, between the 7/6 (267 c) and the 32/27 (294 c) thirds; sources differ on which
  ratio to name, and the note never rests long enough to be one ratio.
- **Gamak**: a heavy, fast shake: each note of a passage struck from the note below (or from well below) with
  force, the pitch swinging through a tone or more at the notes' own rate (5-8 a second in a gamak taan). Also a
  held note shaken against its neighbour.
- **Khatka, murki**: quick turns of three or four notes round a note: khatka crisp and forceful (the note, its
  upper neighbour, the note, its lower neighbour, the note), murki soft and quick, typical of thumri and bhajan
  and of light touches in khayal.
- **Taan**: a fast run, in aakaar (the plain "sapat" taan straight up and down; gamak taan; patterned alankar
  taans), in sargam (the notes' names sung at speed), or on the bandish's words (bol-taan).
- A **bhajan** (a devotional song) is sung plainly: the words first, a clear tune in a light raga, few and small
  ornaments (a short meend, a touch, a murki now and then), no taans.

## Tuning

- Just intonation against the drone is the reference; the "22 shrutis" give two places for each movable note, a
  syntonic comma (22 c) apart: the five-limit one (16/15, 10/9, 6/5, 5/4, 45/32, 8/5, 5/3, 9/5, 15/8) and the
  Pythagorean one (256/243, 9/8, 32/27, 81/64, 729/512, 128/81, 27/16, 16/9, 243/128). Which one a raga takes is
  its character. Measurements of performers show wide, context-dependent variation (Jairazbhoy & Stone 1963; Levy
  1982); the table is the taught ideal, the consonant choice against Sa, Pa and Ma of the drone.
- The table built (src/sing_hindustani.cc kRagas; cents over Sa):

| raga | notes | the choices |
|---|---|---|
| Yaman | S R G M# P D N | R 9/8 (204), G 5/4 (386), M# 45/32 (590), D 27/16 (906: the fifth over Re), N 15/8 (1088) |
| Bhairav | S r G M P d N | r 16/15 (112), G 5/4, M 4/3 (498), d 8/5 (814), N 15/8; r and d swung |
| Bhairavi | S r g M P d n | r 16/15, g 6/5 (316), d 8/5, n 9/5 (1018) |
| Kafi | S R g M P D n | R 9/8, g 6/5, D 5/3 (884), n 9/5 |
| Bhimpalasi | S R g M P D n | as Kafi, n 16/9 (996: the fourth over its strong Ma) |
| Darbari Kanada | S R g M P d n | g 32/27 (294) at its top, swung 40 c under; d 128/81 (792), swung 35 c under; n 16/9 |
| Todi | S r g M# P d N | r 256/243 (90), g 32/27, M# 45/32, d 128/81, N 15/8 |
| Malkauns | S g M d n | g 6/5, M 4/3, d 8/5, n 16/9 |
| Bilawal, Khamaj, Asavari, Bhupali | | the plain five-limit places (Khamaj's komal ni 16/9) |

  Open: Yaman's Dha (27/16 or 5/3), Kafi's and Bhairavi's komal ni (9/5 or 16/9), Todi's tivra Ma are taught both
  ways; Darbari's ga as 32/27 at its top with the swing under it is one reading of "ati-komal" (the mean comes out
  near 275 c).

## Hindi and Braj as sung

- The stops are four ways at five places: voiceless unaspirated, voiceless aspirated, voiced, voiced aspirated
  (breathy: bh dh ḍh jh gh), at the lips, the teeth (t d: dental, the tongue's tip on the teeth), behind the ridge
  with the tip curled back (ṭ ḍ: retroflex), the palate (c j: affricates), the velum. The unaspirated ones have no
  breath puff at all (unlike English p t k).
- ṛ (ड़) and ṛh (ढ़) are retroflex flaps; r one tap; v a soft lip-teeth approximant between v and w; ś and ṣ are
  both said as sh in Hindi; h between vowels is voiced.
- Vowels: short a [ə] (the "inherent" vowel of every consonant letter), ā [aː], i [ɪ] ī [iː], u [ʊ] ū [uː],
  e [eː], ai [ɛː] (older and Braj: a diphthong), o [oː], au [ɔː]; each can be nasal (chandrabindu; anusvara before a
  stop is the stop's nasal).
- The inherent a is not said at a word's end in Hindi speech ("rām", written rāma) and is dropped in the middle
  by rule (Ohala's schwa deletion: VCəCV -> VCCV: "sunta"). **In song and verse it comes back wherever the metre
  or the tune gives it a note** ("Rā-ma", "pa-ti-ta pā-va-na"): the score's division tells which.
- Braj Bhasha, the language of most khayal bandishes, has -o / -au endings and "mohe, tore, piya, sakhi, eri" as
  its common words; its sounds are Hindi's.
- Romanisations: IAST (ā ī ū ṛ ṅ ñ ṭ ḍ ṇ ś ṣ ṃ; c = च, ch = छ) and the songbooks' loose kind (aa/ee/oo or bare
  a/i/u for the long vowels, ch = च, chh = छ, sh, no retroflex marks, a final n for a nasal vowel: "main, nahin").
  The loose kind is ambiguous (a: short or long; t d: dental or retroflex); a word list repairs the common words.

## What the voice lacks

- A true breathy-voiced (murmured) closure and a sublaminal retroflex; both approximated (lyrics_hindi.h).
- The tanpura itself: the drone part is given to the sitar (GM 105), the nearest string with a jawari bridge.
- A tabla-aware clock: the sam is kept by keeping the written times; the freedom between sams is not sung.
