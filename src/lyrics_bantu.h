// isiZulu, isiXhosa, Sesotho and Kiswahili words for the singer (the owner, 2026-12-08: Southern and East African
// choral singing): the letters read by the languages' regular spelling into sounds, written syllable by written
// syllable, as the other languages' are (lyrics.h, lyrics_iberian.h).
//   The Bantu syllable: open, consonants + vowel. A consonant a score's hyphenation left at a syllable's end inside
//     a word ("phon-do", "kwen-kos'") begins the next syllable (a prenasalised stop mb nd ng nj nk is one onset); a
//     consonant after a word's last vowel (an elided vowel: "sikelel'", "kwenkos'"; Sesotho's final -ng) closes it.
//     A nasal with a note of its own ("m-ntwana", "N-kosi", "m-tu", Sesotho "m-me") is the note's sound: the nasal,
//     then the note held on a nasal u (the voice holds a pitch and a level on vowels only: the nearest it has to a
//     hum; PJ_LYRICS_SYLLABIC_NASAL). A true closed-mouth hum is open.
//   The weight: on a word's last syllable but one (all four languages; the music gives the lengths).
//   Vowels: five (a ɛ i ɔ u); in Zulu and Xhosa e and o close (e o) before a syllable with i or u; Sesotho's seven
//     from its five letters by rule where the rule is known (the prefixes mo- bo- lo- ho, se- le- ke- re- and a list
//     of common words the near-close ones; close before i, u; else open).
//   Consonants: ph th kh with a breath after the stop, p t k plain (the voice has no ejectives: unaspirated stops);
//     b and bh both the plain voiced b (the implosive and the breathy one are not among the voice's sounds); hl ɬ and
//     dl ɮ a hiss at the ridge under l's tongue; sh, tsh, j, ty, dy, ny, ng (ŋg; ŋ in Sesotho and for Swahili's ng'),
//     Swahili's th dh gh kh, Sesotho's kg tl tlh tj tjh ts tsh, its li and lu as di and du, its r rolled.
//   Clicks c q x (and ch qh xh, gc gq gx, nc nq nx): the voice has no click (SingerDesign.md 12, row 9: two closures
//     at once). Each is given the stop nearest it that the voice can make, short and sharp: c a dental t, q a t drawn
//     back toward the palate, x a t let go over the tongue's side (a short ɬ after it); the aspirated ones with a
//     breath, the voiced ones on d, the nasal ones with n sounding into them. True clicks are open.
//   Tone is not sung against the melody.
//   The language: PJ_SINGER_LANG=zu|xh|st|sw, else by the words (bantuGuess).
//   PJ_LYRICS_TRACE=1: each note's sounds in IPA, one line a song (a click's stand-in as t[ǀ] t[ǃ] t[ǁ]).
#ifndef PAJUPILLI_LYRICS_BANTU_H_
#define PAJUPILLI_LYRICS_BANTU_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

// isiZulu, isiXhosa, Sesotho or Kiswahili.
bool lyricBantu(LyricLang l);

// The language of a code ("zu", "xh", "st", "sw"). false: not one of these.
bool lyricBantuByCode(const std::string& code, LyricLang* lang);

// The guess among all languages: `low` the words in lower case with spaces between (guessLyricLanguage's), `other`
// the best of the other languages and `otherScore` the count of marks of the best of German, English, French,
// Italian and Latin. One of the four if the words are that, else `other`.
LyricLang bantuGuess(const std::string& low, LyricLang other, int otherScore);

// Each text's syllable, as lyricSyllables gives them.
std::vector<LyricSyl> bantuSyllables(const std::vector<std::string>& texts, LyricLang lang);

// The language's settings on the singer's voice (p t k without a breath puff, a clear l).
void bantuSetup(LyricLang lang, puhuja::Synth& synth);

// One word's sounds in IPA, its syllables (given with hyphens, "N-ko-si"; none: the language's own division) parted
// by dots, the weighted one marked: for the log and the tests.
std::string bantuIpa(const std::string& word, LyricLang lang);

// -bantu-ipa LANG WORD...: each word's bantuIpa on a line ("guess" as LANG: the language guessed from the words).
int bantuIpaMain(int argc, char** argv);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_BANTU_H_
