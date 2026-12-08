// A song's words for the singer (the owner, 2026-12-06: play MusicXML "and sing as well"): each note's lyric
// syllable, as a file gives it (MusicXML's, or a MIDI lyric event: "zo-" when the word goes on, "gen," when it
// ends; an elision "Schad'_um" two syllables on one note), turned into puhuja's phonemes: the consonants before
// the vowel, the vowel (two for a diphthong), the consonants after it, and whether the syllable carries its
// word's stress.
//   German and Italian: puhuja's readers (the Wiktionary lexicon and its letter rules: the word's sounds as the
//     reader says it, each with its articulation: ç x ʁ ʏ ɐ, the affricates, ɲ ʎ, the trilled r), the sounds dealt
//     to the written syllables; a long consonant split between two (prepared on the note before). PJ_LYRICS_LEXICON=0:
//     the spelling rules below. (German by them: the classical singer's diction: the r rolled, the final b d g
//     unvoiced, the ich- and ach-sound as h, the unstressed e as the neutral vowel; the long and short vowels by the
//     open or closed syllable; stress on the stem's first syllable, not on be-, ge-, er-, ver-, zer-, ent-, emp-.)
//   English: puhuja's own pronunciation (its rules and dictionary edits) of the whole word, its syllables
//     dealt out to the written ones.
//   Latin: sung in one of two ways, chosen for the piece (setLatinComposer below; PJ_SINGER_LATIN=it, de or at forces
//     one): the Italian (Roman) way of the Liber Usualis' rules (c and g soft before e i y ae oe, sc there as sh, gn as
//     in Italian, ti + vowel tsi, h silent but for mihi and nihil, ae and oe as e, the s softened between vowels), or
//     the German way (c there as ts, g hard, qu as kv, ae as a long open e, oe as ö, y as ü, h sounded, the s voiced
//     before a vowel, the final b d g unvoiced, the vowels closed in an open syllable and open in a closed one). The
//     written syllables are kept as the score divides them: two vowels in one are a diphthong ("lau-", "eu-ge",
//     "e-lei-son"), in two they are two ("De-us"). The sounds are puhuja's, with the articulation its Italian or
//     German reader gives them. Kyrie eleison is read in the same way. PJ_LYRICS_LATIN=0: the spelling rules below.
//   Italian with PJ_LYRICS_LEXICON=0: by its spelling rules (the vowels pure). French: a few of its rules on the same.
#ifndef PAJUPILLI_LYRICS_H_
#define PAJUPILLI_LYRICS_H_

#include <string>
#include <vector>

#include "puhuja/puhuja.h"

namespace pajupilli {

// (Spanish and Portuguese, each in two varieties: lyrics_iberian.h. kSpanish: Latin America's; kPortuguese: Brazil's.)
// (Arabic: lyrics_arabic.h. kArabic: Egyptian; kArabicFusha: the classical language; kArabicLevantine.)
enum class LyricLang { kGerman, kEnglish, kItalian, kLatin, kFrench, kSpanish, kSpanishSpain, kPortuguese, kPortuguesePortugal, kMandarin, kZulu, kXhosa, kSotho, kSwahili, kFinnish, kEstonian, kJapanese, kBambara, kYoruba, kWolof, kArabic, kArabicFusha, kArabicLevantine, kRussian, kChurchSlavonic, kHindi };

struct LyricSyl {
  std::vector<puhuja::Ph> onset, nucleus, coda;  // nucleus: one vowel, or two (a diphthong)
  // Each sound's articulation as puhuja's reader makes it (place, tongue shape, affricate, trill, its level), one per
  // phoneme above; empty: the phonemes' own (the spelling rules, English).
  std::vector<puhuja::Synth::Shape> onsetArt, nucleusArt, codaArt;
  bool wordStart = true, wordEnd = true;
  bool stressed = false;   // its word's stressed syllable
  bool light = false;      // a function word's (an article, a pronoun, a preposition): sung lightly
  std::string text;        // as written
  // A vowel sung short before the nucleus, on the note's beat and at its pitch (Spanish and Portuguese sinalefa:
  // "me_a-" e̯a, the e of the first word; lyrics_iberian.h), with its articulation; empty: none.
  std::vector<puhuja::Ph> lead;
  std::vector<puhuja::Synth::Shape> leadArt;
  // Mandarin (lyrics_zh.h): the syllable's lexical tone (1 to 4, 5 the neutral one; 0: none known, or not a tone
  // language), and the share of the vowel's time its first sound (the belly) takes when it has two (0: 0.6).
  int tone = 0;
  float turnAt = 0;
  // The closing consonants' time together, ms (0: 70 a consonant): a long consonant's first half, held (Finnish and
  // Estonian geminates: lyrics_finnic.h).
  float codaMs = 0;
};

// The way Latin is sung. kAustrian: the German way with the s never voiced (the south's habit), by the knob alone.
enum class LatinDiction { kItalianate, kGerman, kAustrian };
// The rule: a composer of the German-speaking lands' churches (Schütz, Bach, Haydn, Mozart, Schubert, Bruckner,
// Brahms, Rheinberger, Faist ...) the German way; everyone else, and a piece with no composer known, the Italian way
// (a composer whose Latin was written in Italy too: Handel, J. C. Bach). why: the reason, for the log.
LatinDiction latinDictionFor(const std::string& composer, std::string* why);
// A piece's composer as its file names it ("": not known): chooses the way its Latin is sung (the rule, or
// PJ_SINGER_LATIN=it / de / at), until the next piece's.
void setLatinComposer(const std::string& composer);
LatinDiction latinDiction();
// The line that says which Latin is sung and why, once a piece (the singer's, when its words are Latin).
void sayLatinDiction();

// The language of a song's lyrics (from its words).
LyricLang guessLyricLanguage(const std::vector<std::string>& texts);
const char* lyricLanguageName(LyricLang l);

// Each text's syllable, in order (the texts as in a file: "-" at the end when the word goes on).
std::vector<LyricSyl> lyricSyllables(const std::vector<std::string>& texts, LyricLang lang);

// Whether a lyric text has a syllable in it (not a dash or an extender's mark alone).
bool lyricHasLetters(const std::string& text);

// The vowel a nucleus phoneme is nearest to, in the singer's vowel code ('a', 'e', 'i', 'o', 'u', '@').
char lyricVowelCode(puhuja::Ph v);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_H_
