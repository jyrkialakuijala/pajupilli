// Finnish and Estonian words for the singer (the owner, 2026-12-08: "singing in Finnish and Estonian, with the
// Finnish folk manners"): the letters read by the languages' own rules, written syllable by written syllable, into
// puhuja's sounds (the voice is natively a Finnish one: its a e i o u y ä ö and its consonants are the language's
// own, sung with the voice's default settings: p t k without a breath puff, a clear l).
//   Finnish: every letter one sound. A doubled vowel is one long vowel on its note or notes; a doubled consonant is
//     divided between two syllables as the score divides it (kuk-ka): closed at the end of the note before and held
//     into the next (the singer joins the two into one long sound; its first half's time LyricSyl::codaMs:
//     PJ_LYRICS_FI_GEM_STOP_MS 170 for a stop, whose single closure measures 100 to 115 ms in the singer,
//     PJ_LYRICS_FI_GEM_MS 110 for another consonant; joined as it was, with the 70 ms every closing consonant
//     has, a long stop measured no longer than a single one). ng is a long ŋ (kan-gas: ŋ closing the first
//     syllable and ŋ opening the next), nk ŋk, n before p as m. h is sounded in every place (lehti, vihko, kahvi:
//     the breath through the vowel's own mouth shape; PJ_LYRICS_FI_H_FRIC=1: after a front vowel at the palate,
//     after a back one at the soft palate, as some speakers narrow it). d is a d, v the soft ʋ, r the tongue tip's
//     trill. The diphthongs: the first vowel carries the note and the second closes it (ai ei oi ui yi äi öi au ou
//     eu iu äy öy), but the three that open, ie uo yö (only in a word's first syllable), pass quickly through the
//     first and hold the second (PJ_LYRICS_FI_RISING=0: as the others). Stress: the word's first syllable; small
//     words (ja, on, se, kun ...) light. Nothing else is stressed against the score.
//     Final gemination (rajageminaatio, "tule tänne" tulet tänne): where the form is certain: the allative -lle,
//     the adverbs in -sti of three syllables or more, tänne sinne minne jonne tuonne, the listed imperatives and
//     connegatives (tule, mene, ole, anna, ota, katso, kuule, laula ...) and the listed nouns in -e (vene, sade,
//     perhe, kirje, huone, terve ...): the next word's first consonant closes the word's last syllable too, when
//     no stop is written between. PJ_LYRICS_FI_RAJA=0: not.
//   Estonian: the same reading, with õ (the unrounded mid back vowel ɤ: o's tongue and lips drawn half-way to the
//     neutral vowel's: PJ_LYRICS_ET_OT_FROM, _AS, _MIX), ü (y), the three lengths of the stops as the spelling shows them (b d g short and
//     without voice, PJ_LYRICS_ET_LENIS_MS 35; p t k between voiced sounds half-long, PJ_LYRICS_ET_FORTIS_MS 105;
//     pp tt kk long: divided between two syllables), the other long consonants and the long vowels by their double
//     letters (the second and third quantity of those are not told apart by the spelling: the score's note lengths
//     carry them), palatalised l n s t d before i and j and in a list of common words whose i is lost (õnn, kass,
//     pall, kott, hunt ...: the tongue front raised toward i's, PJ_LYRICS_ET_PALATAL 0.4), ng as ŋ + g, the initial
//     h weak. Every diphthong's first vowel carries the note.
//   The language: by the score's xml:lang (fi, et), by PJ_SINGER_LANG=fi or et, or from the words (lyricFinnicGuess).
//   PJ_LYRICS_TRACE=1: each note's sounds in IPA, one line a song.
#ifndef PAJUPILLI_LYRICS_FINNIC_H_
#define PAJUPILLI_LYRICS_FINNIC_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

// Finnish or Estonian.
bool lyricFinnic(LyricLang l);

// What a score says of its words' language (xml:lang: "fi", "et"; "": nothing) and of itself (its title, composer
// and poet: the manner's cue, src/sing_finnic.h). One score a process (the last one read).
void setFinnicScoreHint(const std::string& xmlLang, const std::string& about);
const std::string& finnicScoreAbout();

// The language of a code ("fi", "fin", "et", "est", "ee"). false: not one of these.
bool lyricFinnicByCode(const std::string& code, LyricLang* lang);

// The guess among all languages: `low` the words in lower case with spaces between, `other` the best of the other
// languages and `otherScore` its count of marks. Finnish or Estonian if the words are that, else `other`. The
// words are Finnic when nine in ten of them are shaped as the languages' words are (their letters, no cluster at
// a word's beginning, Finnish: an ending in a vowel or n t s l r, front and back vowels not mixed) and they hold
// the languages' own marks (ää yy yö äy öy, y between consonants, õ ü, minä sinä kun niin että ..., see mu ma
// kui ning ..., the endings -ssä -llä -stä -nen -ksi -vad -sse): two of them, or one when the other languages
// have a mark at most or fewer marks than these (a shaped word's ä and ö count one each, as German counts them for
// itself). why: the count, for a log.
LyricLang lyricFinnicGuess(const std::string& low, LyricLang other, int otherScore, std::string* why = nullptr);

// Each text's syllable, as lyricSyllables gives them.
std::vector<LyricSyl> finnicSyllables(const std::vector<std::string>& texts, LyricLang lang);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_FINNIC_H_
