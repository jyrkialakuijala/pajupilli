// Mandarin words for the singer (the owner, 2026-12-08: Chinese singing): Hanyu Pinyin, with tone marks ("mò"),
// tone numbers ("mo4") or none, and Chinese characters (one character one syllable: lyrics_zh_table.h, the
// commonest reading of 8836 characters from the Unicode Han Database; a character not in it is sung on the
// neutral vowel and said so), read into puhuja's sounds, syllable by syllable, the way Chinese singing teaches
// it: the head (字头: the initial and the medial glide), the belly (字腹: the main vowel, which takes the note)
// and the tail (字尾: the closing i or u, the n or ng, placed late: 归韵).
//   Initials: p t k the voice's aspirated ones (a breath's noise after the burst), b d g its lenis b d g (an
//     approximation: Mandarin's are voiceless; PJ_LYRICS_ZH_STOPS=0: the unaspirated p t k, and p t k with an h
//     after them); z c as dz and ts; zh ch sh r the retroflex row (dʒ, tʃ and ʃ further back under a tongue
//     half-way to ɚ's; r the approximant ɹ); j q x the alveolo-palatal row (dʒ, tʃ and ʃ further forward under
//     i's tongue); h the velar fricative, lightened; m f n l s as they are.
//   Finals: a o e (ɤ: ʌ half-way to the neutral vowel), ai ei ao ou (the belly PJ_LYRICS_ZH_BELLY, 0.88, of the
//     vowel, the tail after it), an en ang eng ong (the nasal the syllable's coda), er and the r of erhua ("huar":
//     the tail or the n gives way to ɹ), the medials i u ü as a short vowel on the beat before the belly
//     (LyricSyl::lead), ü after j q x y, the apical vowels of zi ci si (i half-way to the neutral vowel) and of
//     zhi chi shi ri (i half-way to ɚ), ian and üan with ɛ, iu ui un as iou uei uen.
//   The tone (1 to 4; 5 the neutral one) goes with the syllable (LyricSyl::tone) for the singer's manner
//   (sing_zh.h); a neutral-tone syllable is sung lightly.
//   PJ_SINGER_LANG=zh forces the language; PJ_LYRICS_TRACE=1: each note's reading.
#ifndef PAJUPILLI_LYRICS_ZH_H_
#define PAJUPILLI_LYRICS_ZH_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

// What a score says of its words' language and of itself: its xml:lang ("zh", "zh-CN", "cmn"; "": none) and its
// title, composer and poet (for the manner: sing_zh.h). One score a process (the last one read).
void setMandarinScoreHint(const std::string& xmlLang, const std::string& about);
const std::string& mandarinScoreAbout();

// Whether a code names Mandarin ("zh", "zh-cn", "zh-tw", "cmn", "pinyin").
bool mandarinCode(const std::string& code);

// Whether the words are Mandarin: Chinese characters, pinyin with tone marks or tone numbers, a score that says
// so, or plain pinyin throughout with enough of its own spellings (zh, x, q, -ng, uo ...). why: the reason.
// certainOnly: not by the last, the weakest sign (asked first among the languages; the whole rule in its turn).
bool mandarinWords(const std::vector<std::string>& texts, std::string* why = nullptr, bool certainOnly = false);

// Each text's syllable, as lyricSyllables gives them.
std::vector<LyricSyl> mandarinSyllables(const std::vector<std::string>& texts);

// A text's reading as pinyin with the tone's digit ("mo4"; "": none found). known: false when a character was
// not in the table or the letters are no pinyin syllable.
std::string mandarinReading(const std::string& text, bool* known = nullptr);

// The language's settings on the singer's voice (a clear l, p t k with their breath).
void mandarinSetup(puhuja::Synth& synth);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_ZH_H_
