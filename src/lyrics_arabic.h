// Arabic words for the singer (the owner, 2026-12-08: the world's singing cultures, a tradition at a time): Arabic
// script, with or without its vowel marks, and the romanisations of scores and songbooks, read into sounds with
// their articulation (as the other languages' are: lyrics.h).
//   The script: the letters and the harakat (fatha, damma, kasra, sukun; the shadda a doubled, held consonant; the
//     tanwin -an -un -in, dropped where the line stops, -an then a long a; the dagger alif); the long vowels by alif,
//     waw and ya after their short vowel, the diphthongs ay and aw; the hamza on its seats; alif madda; alif maqsura;
//     the ta marbuta (-a; -at before a word with the article or under a vowel mark of its own); the tatweel (a
//     score's extender) passed over. The article al-: its l taken into a sun letter (t th d dh r z s sh, the
//     emphatics, l n), its vowel (hamzat al-wasl) not sung after a word that ends in a vowel when the article has
//     no note of its own. Allah with its dark l.
//   Text without vowel marks: a lexicon of the common song words and particles (with the prefixes wa- fa- bi- li-
//     ka- and the article), then the pattern rules (alif, waw and ya between consonants long vowels, an a after
//     every other consonant: "qalb", "maktab"). The words read by the rules alone are named on stderr once each
//     ("  (Arabic: read without vowel marks, by the pattern rules: ...)"): they may well be wrong.
//   Romanised: sh kh gh th dh, the doubled vowels and ou as long ones, ei and ay, the scholars' letters (ṣ ḍ ṭ ẓ ḥ ā
//     ī ū š ġ ʿ ʾ), the chat alphabet's digits (2 the hamza, 3 the ayn, 3' gh, 5 kh, 6 the emphatic t, 7 the deep h,
//     7' kh, 9 the emphatic s), an apostrophe as the ayn at a word's beginning and the hamza inside it, a capital
//     S D T Z H inside a word as the emphatic; and a lexicon of the song words whose spelling hides a sound
//     (habibi's deep h, 'ein and albi, ya leil).
//   The sounds: the emphatics ṣ ḍ ṭ ẓ with the tongue's back drawn to the throat's wall (the plain sound in ɑ's
//     tongue shape, PJ_LYRICS_AR_EMPH of the way), and the a beside them dark (ɑ; i and u a little toward the middle);
//     ḥ and the ayn as a narrowing low in the throat (the velar fricatives' sounds moved down to PJ_LYRICS_AR_PHAR_X
//     of the tract from the folds, in ɑ's shape; the ayn voiced, wide, hardly a hiss): approximate, the tract has
//     no epiglottis; q a stop at the uvula; kh and gh at the soft palate; the r one tap, doubled a trill; the hamza
//     a short closing of the folds. The a: in Egypt and the Levant fronted toward æ beside plain consonants.
//   The dialect: Egyptian by default (the tarab repertoire: q as the hamza, the jim as g, th dh as s z, ay aw as long
//     e o), the classical language (fusha: q, the jim as dʒ, th dh, the diphthongs) for a muwashshah or a qasida (by
//     the score's title, a text with its vowel marks, or its words), the Levant's (the jim as ʒ) by the knob.
//     PJ_SINGER_LANG=ar|ar-eg|ar-fus|ar-lev, PJ_LYRICS_AR_DIALECT=eg|fus|lev.
//   The score should give each sung syllable its own text: a whole word on one note keeps its stressed vowel and the
//     consonants round it (said in the trace).
//   PJ_LYRICS_TRACE=1: each note's sounds in IPA, one line a song.
#ifndef PAJUPILLI_LYRICS_ARABIC_H_
#define PAJUPILLI_LYRICS_ARABIC_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

bool lyricArabic(LyricLang l);

// What a score says of itself (its title, composer and poet): for the dialect. One score a process.
void setArabicScoreHint(const std::string& about);

// Whether the words are Arabic: in its script, or romanised with its song words (habibi, ya leil, ya 'ein, albi ...)
// or the chat alphabet's digits. *lang: the dialect by the rules above.
bool arabicGuess(const std::vector<std::string>& texts, LyricLang* lang);

// "ar" (the dialect by the rules), "ar-eg", "ar-fus" ("ar-msa"), "ar-lev". false: not one of these.
bool lyricArabicByCode(const std::string& code, const std::vector<std::string>& texts, LyricLang* lang);

// Why the words are sung in this dialect (a line for the log).
std::string arabicWhy(const std::vector<std::string>& texts, LyricLang lang);

// Each text's syllable, as lyricSyllables gives them.
std::vector<LyricSyl> arabicSyllables(const std::vector<std::string>& texts, LyricLang lang);

// The language's settings on the singer's voice.
void arabicSetup(LyricLang lang, puhuja::Synth& synth);

// Whether a text has Arabic letters in it.
bool arabicHasLetters(const std::string& text);

// Whether a note's text is one of the layali's words, in either writing: 2 leil, 'ein, leili, 'eini, aman, ah (or their
// first syllable); 1 ya or a last syllable of those (a layali's only beside one of the first kind); 0 not.
int arabicLayaliWord(const std::string& text);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_ARABIC_H_
