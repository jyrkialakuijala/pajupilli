# Singing in Finnish and Estonian, and the Finnish manners (2026-12-08)

Notes for `src/lyrics_finnic.cc/.h` (the words) and `src/sing_finnic.cc/.h` (the manners). Written from what is
known of the languages and the traditions; the sources at the end are the ones to check a doubt against (they were
not re-read today). What only listening can settle is marked "to hear".

## 1. Finnish diction for a singer

- **One letter, one sound.** Eight vowels a e i o u y ä ö [ɑ e i o u y æ ø], each short or long; the long one is
  written double and is the same quality held (aa is not a different vowel from a). puhuja is natively a Finnish
  voice, so its table vowels and consonants are the language's own and the default settings (p t k unaspirated,
  clear l, the soft ʋ for v) are right as they are.
- **Length is phonemic** for vowels and consonants: tuli (fire), tuuli (wind), tulli (customs). In song the vowel's
  length is the note's: a composer who sets Finnish well gives the long vowel the longer note, and the singer does
  not add to it. What the singer does keep is the **consonant's** length: a geminate is closed early, at the end of
  the note before, and held into the next beat (kuk-ka: the k's silence is part of the first note's time). This is
  the same handling as the Italian doubled consonants, and the score's own syllable division (kuk-ka, tul-li)
  gives it: the first half closes the syllable before, the second opens the next, the voice joins the two.
- **ng** is a long velar nasal [ŋː] (kangas [kɑŋːɑs]), **nk** [ŋk]; n before p is [m] (olenpa).
- **h** is sounded in every position: at a word's beginning, between vowels (voiced there, [ɦ]: vaha), and before a
  consonant (lehti, vihko, kahvi, tuhka), where it takes the colour of the vowel before it and for many speakers
  narrows toward [ç] after front vowels and [x] after back ones. Kept as the plain h in the vowel's mouth shape by
  default; the narrowed forms behind `PJ_LYRICS_FI_H_FRIC=1` (to hear: whether the fricative is too strong).
- **d** is a d (a western and standard sound; the old dialects had r, l or nothing in its place, which a runo
  singer of the east would use: not built). **r** is the tongue-tip trill, short between vowels, long when double.
- **Diphthongs**: 18 of them, only inside one syllable. Sixteen close (ai ei oi ui yi äi öi au ou eu iu äy öy ey
  iy ...): the first vowel is the syllable's and carries the note, the second closes it late. Three **open**: ie uo
  yö (historically long e o ö; only in a word's first syllable): the classical singer's habit is to pass through
  the first and sustain the second, more open, vowel (Suo-mi sung on its o, yö on its ö). Built so: the first
  vowel is a short lead on the beat (the singer's `LyricSyl::lead`, 70 ms or a quarter of the vowel).
  `PJ_LYRICS_FI_RISING=0` sings them as the others. To hear: whether 70 ms is too quick for a slow hymn.
- **Stress** is always on the word's first syllable, weak secondary stresses on later odd syllables. Composers set
  it on the beat; the reader marks only the first syllable and adds nothing against the score. One-syllable
  function words (ja, on, se, kun, jos, ei ...) are light.
- **Final gemination** (rajageminaatio, loppukahdennus): after certain forms that end in a vowel the next word's
  first consonant is doubled: "tule tänne" [tulet̚ tænːe], "anna mulle", "vene kulkee" [venek̚ kulkeː]. The forms:
  the 2nd person imperative and the connegative (tule, en tule), the first infinitive (tulla), nouns in -e (vene,
  sade, perhe), the allative -lle, adverbs in -sti and -nne, a few more. Many of these cannot be told from other
  forms without grammar (an infinitive in -ta from a partitive, "tuo" the verb from "tuo" the pronoun), so only
  the certain ones are read: the allative -lle (not Kalle, Nalle, Ville, Pelle), the -sti adverbs of three
  syllables or more, tänne sinne minne jonne tuonne, a list of imperatives/connegatives that are no other form,
  and a list of -e nouns. Never across a written stop. Before a vowel the gemination is a glottal stop: not built.
- Not built: compound words' second stress (needs a lexicon), sandhi across words other than the gemination
  (pojan pallo [m p]), the glottal stop.

## 2. Estonian diction

- Nine vowels: a e i o u õ ä ö ü. **õ** is [ɤ], the unrounded mid back vowel (often somewhat central); ü is [y].
  õ is made here from o's shape drawn half-way to the neutral vowel's (tongue forward of o, lips half-way to
  neutral): measured F1/F2 are in SingerDesign.md's entry. To hear: its colour against a native õ.
- **Three quantities** (short, long, overlong). The spelling shows them fully only for the stops: b d g are short
  (and voiceless, weakly articulated: [p t k] short, not voiced as in English), single p t k between voiced sounds
  are long (second quantity), pp tt kk overlong. For vowels and the other consonants a single letter is short and a
  double one long or overlong (lina, linna; the difference between the second and third degree, "linna" of the
  town and "linna" into the town, is not written). Built: the stop series by closure length (35 ms; 90 ms; the
  geminate divided between two notes and joined), every other double consonant as a geminate, double vowels long
  by their note. The second/third distinction of vowels rests with the score's note lengths.
- **Palatalisation** of l n s t d: before i and j regularly (weakly), and in words where a following i was lost
  (õnn, kass, pall, kott, hunt, palk ...), which the spelling does not show: a list of common ones. Made as the
  tongue front raised toward i's shape during the consonant (0.4 of the way).
- h is weak at a word's beginning; ng is [ŋg] (not the Finnish long ŋ). Stress on the first syllable. All
  diphthongs fall (the first vowel carries the note). No final gemination.

## 3. Runolaulu (Kalevala-metre song; Estonian regilaul)

- **The metre**: trochaic tetrameter, eight syllables a line in four feet (rise + fall). A word's stressed (first)
  syllable, if long, stands on a rise; if short, on a fall. So about half of the lines are "broken"
  (murrelmasäe): a stressed short syllable sits on the fall and the word stress runs against the foot
  ("ai-vo-ni a-jat-te-le-vi": the stressed a- of ajattelevi falls on the fourth position). **The singers do not
  correct this**: the tune's pulse goes on evenly through the line and the words ride on it; the play between the
  word stress and the tune's stress is the form's own rhythm. Hence in the runo manner the syllables' weights come
  from the feet (positions 1 3 5 7), not from the words.
- **The tune**: narrow, often within a fifth (a pentachord), one or two lines long, repeated for hundreds of lines
  with small variation. The best known shape is in 5/4: six eighth notes and two quarters, so that the last two
  syllables of each line are twice as long (the line-end lengthening written into the metre); 4/4 lines of even
  notes are as common in the Karelian and Ingrian collections.
- **The voice**: speech-like, straight tone with no vibrato, even level, no romantic swelling toward a line's
  climax, syllabic (a note a syllable), the consonants plain. The older recordings (Ingria, Viena Karelia) have a
  firm, sometimes hard chest voice.
- **Two singers**: the lead (päämies, esilaulaja) sings a line; the second (puoltaja, säestäjä) joins on the
  line's last foot or last two syllables and then repeats the whole line, during whose end the lead joins and goes
  on to the next line. In Estonian regilaul the same, a leader and a choir that repeats, overlapping at the line's
  end so that the sound never breaks for a breath.
- Estonian regilaul shares the metre and the manner (Ross and Lehiste measured that the sung line's syllables are
  nearly isochronous: the quantity oppositions of speech are much reduced in the song).

## 4. Lied and hymn

Sibelius, Merikanto, Kuula, Madetoja, Kilpinen; the virsi. The classical manner as the singer has it, with the
diction of section 1. The rule that matters most is the geminates (held, in time borrowed from the note before) and
pure, unreduced vowels in unstressed syllables (Finnish has no reduction: every vowel keeps its full quality,
which the singer's reader gives since no syllable is the neutral vowel).

## 5. Tango and iskelmä

The Finnish tango (from the 1940s on; Toivo Kärki, Unto Mononen's Satumaa; Olavi Virta, Reijo Taipale): minor,
slow, legato, a dark covered tone, the vibrato held back and brought in late on the long notes, small portamenti
into the long notes, consonants soft. Built: only the vibrato's placement (none under 0.7 s, late and at 0.75 of
its depth on longer notes). Open: the portamento, the darker vowel colour, the microphone voice.

## Sources (to check against)

- Suomi, Toivanen, Ylitalo: Finnish Sound Structure (2008): the sounds, quantity, the diphthongs, sandhi.
- Iso suomen kielioppi (2004), on rajageminaatio (the list of forms).
- Asu and Teras: Estonian, Journal of the IPA illustrations (2009): the vowels, õ, quantity, palatalisation.
- Pentti Leino: Language and Metre (1986); Matti Sadeniemi: Die Metrik des Kalevala-Verses (1951): the metre and
  its broken lines.
- Armas Launis: Suomen kansan sävelmiä IV, Runosävelmät (1910, 1930): the tunes; A. O. Väisänen's writings.
- Heikki Laitinen's essays on runo singing; Kati Kallio: Laulamisen tapoja (2013): how it is sung, the two singers.
- Jaan Ross and Ilse Lehiste: The Temporal Structure of Estonian Runic Songs (2001).
- Pekka Jalkanen, Vesa Kurkela: Suomen musiikin historia, Populaarimusiikki (2003): the tango and iskelmä.
