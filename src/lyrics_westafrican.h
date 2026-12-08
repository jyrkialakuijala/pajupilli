// West African words for the singer: Bambara / Mandinka (the Mande languages of the jeli's songs), Yoruba, and
// Wolof by its code. The letters are read by each language's own rules into IPA, written syllable by written
// syllable, and the IPA's sounds with their articulation by puhuja's IPA reader (Synth::ipaSounds), as the other
// languages' are (lyrics.h). All three are languages of open syllables: a consonant (or a nasal and a stop), a
// vowel, at most a nasal after it.
//   Bambara / Mandinka (bm): the standard orthography's seven vowels a e ɛ i o ɔ u and its ɲ ŋ c j; a vowel before
//     an n that closes its syllable is a nasal vowel, with the nasal heard at the next consonant's place when the
//     word goes on (Sun-ja-ta: ũ + ɲ) and at the velum at a Mandinka word's end (kaŋ, Mandeŋ); a doubled vowel is
//     one long one; a nasal before a stop at a word's beginning sounds at the stop's place (nba, ntɔ, nka; ng
//     before a vowel ŋ: ngɔni); a lone n is a syllable of its own (the syllabic nasal). The older French-style
//     spellings are read too: ou = u, dj and dy = j, tch and ty = c, gn ny ñ = ɲ, ch sh = ʃ, kh = x, è = ɛ, ò = ɔ,
//     é ó the close e o. Tone (high, low) is seldom written: a grave or an acute on a i u ɛ ɔ, a caron for the
//     rising one; where nothing is written none is known.
//   Yoruba (yo): a e ẹ i o ọ u (ẹ ɛ, ọ ɔ, the dot under the letter written as U+0323, U+0329 or U+0331), the
//     nasal vowels an ẹn in ọn un (ã ɛ̃ ĩ ɔ̃ ũ: the n is no consonant), a vowel after m or n lightly nasal, ṣ (and
//     sh) ʃ, j the palatal stop (sung as dʒ: approximate), r one tap, y the glide; p (and kp) and gb the doubly
//     articulated k͡p ɡ͡b, sung as p and b with the tongue's body raised to the soft palate in u's shape (the lips'
//     closure and release are right, the tongue's seal at the velum is not made: approximate); the syllabic
//     nasals (ń ǹ n̄ m̀, n before a consonant: ńlá) at the next consonant's place. Three level tones: the acute
//     high, the grave low, no mark (or a macron) mid; two vowels of different tones in one syllable a falling or
//     a rising tone. A text with no mark at all (a hymn book's "Ise Oluwa ko le baje") gets the dots and tones of
//     a short list of common words; the rest of it is of unknown tone.
//   Wolof (wo, by its code or the score's xml:lang): a e (ɛ) é (e) ë (ə) i o (ɔ) ó (o) u, ñ ŋ c j x q, the
//     prenasalised stops, a doubled letter one long one, the closing consonants kept. No tones.
//   The language is guessed from the special letters (ɛ ɔ ɲ ŋ; ẹ ọ ṣ) and from common words (Bambara: jeli,
//     Sunjata, Ala, mansa, i ni ce ...; Yoruba: Olúwa, Ọlọ́run, ọba, ọmọ, gbogbo ...), or given: PJ_SINGER_LANG=bm
//     (or man, mnk), yo, wo; a score's xml:lang.
//   PJ_LYRICS_TRACE=1: each note's sounds in IPA with its tone (˥ ˧ ˩ and the contours), one line a song.
#ifndef PAJUPILLI_LYRICS_WESTAFRICAN_H_
#define PAJUPILLI_LYRICS_WESTAFRICAN_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

// Bambara, Yoruba or Wolof.
bool lyricWestAfrican(LyricLang l);

// What a score says of its words' language (xml:lang "bm", "yo", "wo"; "": nothing). One score a process.
void setWestAfricanScoreHint(const std::string& xmlLang);

// Whether a text has a letter of these languages in it (a note with ɔ, ọ or ń alone has a syllable).
bool westAfricanHasLetters(const std::string& text);

// The language of a code ("bm", "bam", "man", "mnk", "yo", "yor", "wo", "wol"). false: not one of these.
bool westAfricanByCode(const std::string& code, LyricLang* lang);

// Whether the words are Bambara or Yoruba (or what the score's xml:lang says): then *lang is it.
bool westAfricanGuess(const std::vector<std::string>& texts, LyricLang* lang);

// Why the words are sung in this language (a line for the log).
std::string westAfricanWhy(const std::vector<std::string>& texts, LyricLang lang);

// Each text's syllable, as lyricSyllables gives them.
std::vector<LyricSyl> westAfricanSyllables(const std::vector<std::string>& texts, LyricLang lang);

// A syllable's lexical tone, as far as the text tells it.
enum class WaTone : signed char { kNone, kHigh, kMid, kLow, kFall, kRise };
// Each text's tone (kNone: not known), in the order of the texts.
std::vector<WaTone> westAfricanTones(const std::vector<std::string>& texts, LyricLang lang);

// The language's settings on the singer's voice (p t k without a breath puff, a clear l, the r one tap).
void westAfricanSetup(LyricLang lang, puhuja::Synth& synth);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_WESTAFRICAN_H_
