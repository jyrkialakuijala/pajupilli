// Spanish and Portuguese words for the singer (the owner, 2026-12-08: "sing in Spanish and Portuguese"): the
// letters read by the languages' own rules into IPA, written syllable by written syllable, and the IPA's sounds
// with their articulation by puhuja's IPA reader (Synth::ipaSounds), as the other languages' are (lyrics.h).
//   Spanish: five pure vowels; b d g as stops after a pause or a nasal (d after l too), else the approximants
//     β ð̞ ɣ̞; c before e i and z as s (Latin America) or θ (Spain); j and g before e i as x; ch tʃ; ll ʝ (ʎ in
//     Spain's sung diction, PJ_LYRICS_ES_LL); ñ ɲ; r one tap, rr and the r that begins a word or follows n l s
//     the trill; h silent; qu, gu, gü; x; y. Stress by the written accent and the ending. Diphthongs and hiatus
//     by the strong and weak vowels, and by the score's own division.
//   Portuguese: Brazil's and Portugal's: the nasal vowels and diphthongs (ã õ, -ão -ãe -õe, a vowel before m n
//     that close its syllable, -am -em), the unstressed vowels reduced (Brazil: final -o u, -e i, -a ɐ; Portugal:
//     e ɨ, a ɐ, o u), t d before i as tʃ dʒ in Brazil, lh ʎ, nh ɲ, ch ʃ, x by its place and a list of words, s z
//     by place (a final one s in Brazil, ʃ in Portugal, z before a vowel), r (one tap; rr and the r that begins a
//     word h in Brazil, ʁ in Portugal), l closing a syllable as w in Brazil, ç, the open and closed e and o by the
//     accents, the endings and a list of common words.
//   Sinalefa: two words' vowels on one note (the score's elision, an undertie or a space in a syllable) are sung
//     as one syllable: equal vowels as one, the stressed or more open one the note's vowel, an i or u beside it a
//     glide, another vowel before it short (LyricSyl::lead).
//   The variety: by the score's language (xml:lang es-ES, pt-PT), its title and names, and the words themselves
//     (lyricLanguageWhy says which); PJ_SINGER_LANG=es|es-es|es-419|pt|pt-br|pt-pt, PJ_LYRICS_ES_VARIETY,
//     PJ_LYRICS_PT_VARIETY.
//   PJ_LYRICS_TRACE=1: each note's sounds in IPA, one line a song.
#ifndef PAJUPILLI_LYRICS_IBERIAN_H_
#define PAJUPILLI_LYRICS_IBERIAN_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

// Spanish or Portuguese, either variety.
bool lyricIberian(LyricLang l);

// What a score says of its words' language: its xml:lang ("es", "es-ES", "pt-PT"; "": none) and its title,
// composer and poet (for the variety). One score a process (the last one read).
void setLyricScoreHint(const std::string& xmlLang, const std::string& about);
std::string lyricScoreAbout();  // (the title and names last given)

// The language of a code ("es", "es-es", "es-mx", "es-419", "pt", "pt-br", "pt-pt"; a code without a variety:
// the variety by the rules, from the words). false: not one of these.
bool lyricIberianByCode(const std::string& code, const std::vector<std::string>& texts, LyricLang* lang);

// The guess among all languages: `low` the words in lower case with spaces between, `other` and `otherScore`
// the best of the other languages and its count of marks. Spanish or Portuguese (with the variety) if the words
// are that, else `other`.
LyricLang iberianGuess(const std::string& low, LyricLang other, int otherScore);

// Why the words are sung in this language and variety (a line for the log).
std::string lyricLanguageWhy(const std::vector<std::string>& texts, LyricLang lang);

// Each text's syllable, as lyricSyllables gives them.
std::vector<LyricSyl> iberianSyllables(const std::vector<std::string>& texts, LyricLang lang);

// The language's settings on the singer's voice (unaspirated p t k, a clear l; Portugal's l dark).
void iberianSetup(LyricLang lang, puhuja::Synth& synth);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_IBERIAN_H_
