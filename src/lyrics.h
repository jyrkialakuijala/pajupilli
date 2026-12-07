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
//   Latin (and Italian with PJ_LYRICS_LEXICON=0): by their spelling rules (the vowels pure). French: a few of its rules
//   on the same.
#ifndef PAJUPILLI_LYRICS_H_
#define PAJUPILLI_LYRICS_H_

#include <string>
#include <vector>

#include "puhuja/puhuja.h"

namespace pajupilli {

enum class LyricLang { kGerman, kEnglish, kItalian, kLatin, kFrench };

struct LyricSyl {
  std::vector<puhuja::Ph> onset, nucleus, coda;  // nucleus: one vowel, or two (a diphthong)
  // Each sound's articulation as puhuja's reader makes it (place, tongue shape, affricate, trill, its level), one per
  // phoneme above; empty: the phonemes' own (the spelling rules, English).
  std::vector<puhuja::Synth::Shape> onsetArt, nucleusArt, codaArt;
  bool wordStart = true, wordEnd = true;
  bool stressed = false;   // its word's stressed syllable
  bool light = false;      // a function word's (an article, a pronoun, a preposition): sung lightly
  std::string text;        // as written
};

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
