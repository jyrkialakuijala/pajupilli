// Hindi and Braj words for the singer of khayal and bhajan (the owner, 2026-12-08: North Indian classical singing),
// and what a khayal sings in place of words: sargam (sa re ga ma pa dha ni), the aakaar ("aa") and a tarana's
// syllables (ta na dere na, tom, nadir dir). Read written syllable by written syllable into sounds, as the other
// languages' words are (lyrics.h); the sounds are puhuja's, made by its IPA reader (Synth::ipaSounds) with their
// articulation moved where Hindi's differ.
//   Scripts: Devanagari (the inherent a, the matras, the virama, anusvara and chandrabindu, the nukta letters);
//     IAST (ā ī ū ṛ ṅ ñ ṭ ḍ ṇ ś ṣ ṃ: "c" is च, "ch" छ); and the loose romanisation of the songbooks ("ch" is च,
//     "chh" छ, "sh", "aa" "ee" "oo", a word's last "a" and "i" long), with a list of the common words of bandish and
//     bhajan whose vowel lengths and retroflexes the loose spelling does not show (ram, raja, sita, piya, aali ...).
//   The inherent a is the neutral vowel [ə]. A written syllable's last inherent a is sung if it is the only vowel
//     the note has ("रा-म": Raa-ma, as verse and song have it), and dropped as speech drops it when the syllable has
//     another vowel before it ("राम" on one note: raam).
//   The stops four ways (p ph b bh, and so the others): the unaspirated ones without a breath puff; an aspirated one
//     is the stop and a short h after it (PJ_LYRICS_HI_ASP_MS, 55), which between a voiced stop and its vowel is
//     the voice's murmured h: bh dh gh jh as a breathy release. An approximation: the voice has no breathy-voiced
//     closure of its own.
//   Dental t d n: the tongue's tip at the teeth (PJ_LYRICS_HI_DENTAL_X, 0.92 of the tract). Retroflex ṭ ḍ ṇ and the
//     flap ṛ (ड़): the closure behind the ridge (PJ_LYRICS_HI_RETRO_X, 0.80) with part of the curled tongue of the
//     English r (PJ_LYRICS_HI_RETRO_MIX, 0.35): the nearest the tract has, not a true sublaminal closure. ṣ is sung
//     as ś (as Hindi says it). r is one tap. v is the lips' approximant (ʋ). c j are the affricates tʃ dʒ.
//   A nasal vowel (chandrabindu, an anusvara before no stop, the loose "main", "nahin", "haan"): the velum open
//     through the vowel (PJ_LYRICS_HI_NASAL, 0.7 of a nasal consonant's opening); an anusvara before a stop is the
//     stop's own nasal.
//   Long and short vowels: i ɪ, u ʊ, aa a, e, o, ai ɛ, au ɔ.
// Never Hindi: words with another language's letters (Yoruba's and Vietnamese's dotted and hooked vowels and tone
// accents); a dotted ṣ, ṅ or ś alone decides nothing (IAST for sure: a macron vowel with two of its marks, or with
// one of ṭ ḍ ṇ ṛ ṃ ḥ).
// The language is guessed from the script, IAST's letters, or the romanised words (the sargam and tarana syllables
// and the common words of the songs); PJ_SINGER_LANG=hi forces it. PJ_LYRICS_TRACE=1: each note's sounds.
#ifndef PAJUPILLI_LYRICS_HINDI_H_
#define PAJUPILLI_LYRICS_HINDI_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

// A letter of Devanagari or of IAST beyond Latin-1; whether a lyric text has one (it has a syllable in it then).
bool hindiLetter(char32_t c);
bool hindiHasLetters(const std::string& text);

// Whether a song's words are Hindi (or sargam, a tarana, an aakaar in a piece the director has found a raga for):
// `otherScore` the count of marks of the best other language (< 0: only if it is sure: the script, IAST's letters, a
// sargam passage, a piece with a raga).
bool hindiGuess(const std::vector<std::string>& texts, int otherScore);

// Whether the words are a devotional song's (a bhajan's: Ram, Hari, Krishna, bhaj ...): the plain manner.
bool hindiDevotional(const std::vector<std::string>& texts);

// Each text's syllable, as lyricSyllables gives them.
std::vector<LyricSyl> hindiSyllables(const std::vector<std::string>& texts);

// The language's settings on the singer's voice (p t k without a breath puff, a clear l, the tapped r).
void hindiSetup(puhuja::Synth& synth);

// A text's sounds as read, in a plain ASCII code ("r aa | gh a v"): for the tests and the trace.
std::string hindiReading(const std::vector<std::string>& texts);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_HINDI_H_
