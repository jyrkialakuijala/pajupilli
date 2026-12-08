# Arabic singing: the words, and the tarab manner over the maqam (2026-12-08)

What was gathered for src/lyrics_arabic.cc and src/sing_tarab.cc, and what of it is built. The maqam's tuning itself
is research/maqam.md and src/maqam.h; the slides are src/zahfa.h (the owner's notes of 2026-11-29).

## The manner

- **Tarab** is both the repertoire (the Cairo-centred art song of the late 19th to the mid 20th century: the wasla,
  the dawr, the qasida, the muwashshah, the taqtuqa, the long songs of Umm Kulthum, Abdel Wahab, Asmahan, Farid
  al-Atrash) and the state it aims at: the listener's rapture, built by repeating a line with new ornaments each
  time and by the cadence that releases it (Racy). The singer (mutrib, mutriba) is judged on intonation in the
  maqam, on diction, on the ornaments ('urab), and above all on the cadences.
- **The melisma and its ornaments.** A long vowel carries the melisma. The ornaments are small and quick and move
  by the maqam's own steps: a touch of the upper or lower neighbour and back (a mordent), a turn round the note, a
  note begun from the degree above. The neighbour is a degree of the jins the phrase is in, at its tuning: over
  rast's third (E half-flat) the next step up is about three quarters of a tone, and so is the one under it. A
  tempered semitone or whole tone there is the mark of a singer who does not know the maqam (Marcus; Farraj and
  Abu Shumays). Built: mordents, doubled mordents, turns, notes begun from above, 68 to 88 ms a step, on the
  home scale's degrees.
- **The slide** between notes is slow and deliberate, downward more than upward, and most of all into the tonic at
  a phrase's end; upward it lingers and arrives late. A long note may be bent by a fraction of a quarter tone and
  let back. These are the project's zahfa and ta'wir rules for the instruments (src/zahfa.h); the singer now uses
  the same plan on its pitch line.
- **The vibrato** of the tarab singers is not the operatic one: the tone is held straight, and a narrow, quick
  shimmer comes late in a long note or not at all; the note a slide settles on may take a wider, slower shake
  (the hazzah). Built: 14 cents at 6.4 Hz from the note's middle on notes of 0.9 s or more; the hazzah 22 cents at
  5.6 Hz from 0.15 s. These numbers are from descriptions and from the instruments' rule, not from a measured
  corpus: the owner's ear decides.
- **The qafla** is the cadential formula that closes a phrase onto the tonic (or onto the jins's resting note): a
  short descending, ornamented figure, a slight holding back, and a clear stop; the audience answers a good one
  ("Allah!"). It is the most judged moment of the singing (Racy; Farraj and Abu Shumays, the chapter on the
  qafla). Built: where a phrase of three or more notes comes down by step or third onto the tonic and stops: the
  note before the last turned with its upper neighbour, the slow slide down, on some a touch of the degree under
  the tonic as the last note begins, the last two notes 5 and 9 % late (45 and 110 ms at most), the tonic plain.
  Only the tonic is recognised as a resting note: a qafla on the ghammaz (the fifth or fourth) is not yet.
- **The leading tone** under a note it rises to is sung high, close to its target (described for the leading tones of
  nahawand and hijaz cadences in the writing on Egyptian practice; the size here is this work's own choice, not a
  cited figure). Built: 10 cents, growing through the note.
- **The layali and the mawwal.** The layali is the singer's improvisation on "ya leil, ya 'ein" (o night, o eye)
  in free rhythm, before or inside a song, showing the maqam; the mawwal an improvised setting of colloquial
  verse, also unmetred, breath by breath. Built: the layali's words are recognised and the ornaments come half as
  often again; only written notes are sung. Not built: free rhythm (the written times are kept), improvisation.
- **The sayr.** A maqam is a path through its ajnas, each with its own neighbours (rast's upper jins may be rast or
  nahawand on the fifth; bayati modulates to its relatives). Not built: the neighbours are the home scale's.

## The words

- **Sung dialects.** The tarab repertoire is sung in Egyptian colloquial (the dawr, the taqtuqa, the film songs)
  and in the classical language (the qasida, the muwashshah, sung with the classical consonants even by Egyptian
  singers, though Egyptian singers keep g for the jim in some qasidas). The differences that are heard: qaf as q
  (classical) or the hamza (Cairo, the Levant's cities); the jim as dʒ (classical), g (Cairo), ʒ (the Levant); th
  and dh as θ ð or s z; ay and aw kept or as long e and o; the article al- or el-/il-.
- **The emphatics** ṣ ḍ ṭ ẓ are pharyngealised: the tongue's back drawn toward the throat's wall, which lowers the
  second resonance of the vowels beside them (a becomes ɑ, i and u are drawn to the middle). In Cairo the emphasis
  spreads over the word; in the classical language it is local (Watson). Built: the consonant in ɑ's tongue
  shape, half way; the a beside it ɑ; in Egypt and the Levant three sounds either way, classical one.
- **The ayn and the deep h** are made at the epiglottis and the lower throat. The tract here has no epiglottis:
  they are the velar fricatives' sounds moved down to 30 % of the tract's length from the folds, in ɑ's shape, the
  ayn voiced and wide. Approximate; to be heard.
- **Length.** Long vowels and doubled consonants are distinctive; in song the note gives the vowel its length,
  the doubled consonant is held across two syllables (closing the one, opening the next).
- **Joining.** The article's l is taken into the sun letters; the article's vowel is not sung after a vowel; the
  ta marbuta is -a, and -at when bound to the next word; the tanwin is dropped where the line stops (-an then a
  long a).
- **Stress.** A last syllable with a long vowel and a consonant or with two consonants; else a heavy syllable
  before the last; else the third from the end; in Cairo the one before the last when a heavy one stands before
  it (mad-RA-sa).
- **Unvowelled text** cannot be read with certainty without a dictionary and the grammar. Built: a lexicon of
  about 150 song words and particles with the usual prefixes, then pattern rules, and a log line naming the words
  read by the rules alone.
- **Romanisations.** Songbooks write sh kh gh, doubled vowels or ou/ee for the long ones, an apostrophe for the
  ayn and for the hamza alike; the chat alphabet writes 2 3 5 6 7 9. The h of "habibi" is the deep one, which no
  songbook spelling shows: a lexicon of such words.

## Sources

- A. J. Racy, Making Music in the Arab World: The Culture and Artistry of Tarab (Cambridge, 2003).
- Scott Marcus, Music in Egypt (Oxford, 2007); and his Arab Music Theory in the Modern Period (diss., UCLA, 1989).
- Johnny Farraj and Sami Abu Shumays, Inside Arabic Music (Oxford, 2019), and maqamworld.com.
- Habib Hassan Touma, The Music of the Arabs (Amadeus, 1996).
- Virginia Danielson, The Voice of Egypt: Umm Kulthum, Arabic Song, and Egyptian Society (Chicago, 1997).
- Janet Watson, The Phonology and Morphology of Arabic (Oxford, 2002).
- Robin Thelwall and M. Akram Sa'adeddin, "Arabic", Journal of the IPA 20 (1990).
- The muwashshah "Lamma bada yatathanna" (traditional, maqam nahawand, sama'i thaqil 10/8) as commonly printed;
  the test score's tune is written from memory after it and is not a critical edition.

## Measured, 2026-12-08 (mezzo, dry, the singer's own dump; not yet heard)

- Lamma bada yatathanna, nahawand on A, 10/8: the romanised text, the script with its vowel marks and the script
  without give the same sounds. Three ornaments: neighbours +114 for +113, +201 and +197 for +204 cents (mean 3.6
  off). The slide C to B: -90 for -90. The qafla: the slide -207 for -204, 285 ms for its middle 70 %; the tonic
  written at 12.725 s, planned 110 ms late, in tune (within 20 cents) from 12.760 s; held 13 cents flat.
- A layali in bayati on D (E flat 48 cents high): slides -148 for -148, +147 for +146; twelve neighbours 13 cents
  off on average, 29 at worst; the qafla's tonic in tune 10 ms after its written time, held 8 cents flat.
- A rast line on C (E 45 and B 43 cents low): six neighbours 19 cents off on average, 33 at worst. Its qaflas'
  tonics begin a syllable with a stop consonant, after which the voice comes on about 90 cents low and takes half a
  second to the pitch, with the manner or without: the tonic is in tune only 0.5 s after its written time.
- Inside one vowel the singer moves to the next note slowly (about 250 cents a second, half of the way after the
  note's beginning), with the manner or without. An ornament placed on that way measured 50 to 100 cents off; it
  now waits for the arrival. What makes this slow way was not found (not the practised ways' times, not the plan's
  pitch speed): a quicker step inside a melisma is open.
