// Japanese words for the singer (the owner, 2026-12-08: Japanese singing, "the words, and the min'yō and enka
// manner with kobushi"): a score's kana or rōmaji read mora by mora into sounds, each with its articulation, as the
// other languages' are (lyrics.h).
//   The writing: hiragana and katakana (one kana one mora, most often one note; the small ゃ ゅ ょ and the small
//     vowels joined to the kana before), rōmaji in Hepburn's and the kunrei way as Western scores print it (shi
//     and si, chi and ti, tsu and tu, fu and hu, ji and zi, sha and sya, cha and tya, ja and zya; a long vowel by
//     its macron or circumflex), and kanji only by a small table of the test songs' words (an unknown kanji is
//     said in the log and sung on "a").
//   The morae:
//     っ (a doubled consonant in rōmaji): the closure of the consonant that follows, held from the end of the
//       note before (that note's closing consonant; the singer joins it with the next note's equal one);
//     ん (n before a consonant or at the end, n', m before b p m): the moraic nasal. On a note of its own it is
//       sung on the nasal itself; with the kana before it on one note it closes that syllable. It takes the place
//       of what follows: m before p b m, n before t d n ts ch j z r, ŋ before k g, the uvular nasal at a pause
//       or the end, and before a vowel, y, w, s, sh, h, f a nasalised vowel (the vowel before it, the velum low);
//     a long vowel (ー, a macron): with its syllable on one note the vowel goes on; on a note of its own (a macron
//       vowel; ー alone on a note goes on as a melisma does) the vowel is sung again without a consonant. おう and
//       えい are sung as written, o-u and e-i, as singers do on notes of their own.
//   The sounds: five vowels, the u unrounded (ɯ: puhuja's u with the tongue a share of the way to the neutral
//     vowel's, PJ_LYRICS_JA_U 0.35); i and u between voiceless consonants are sung fully (a singer does not
//     devoice them); r one tap (ɾ); fu with both lips (ɸ: f made at the lips, weaker); shi and the sh row at the
//     hard palate (ɕ); chi tɕ, ji dʑ (puhuja's ʧ ʤ); tsu the affricate ts; hi and the hy row as ç; the y rows
//     (kya, nya as ɲ, rya ...) with the glide; wo is o. g inside a word and the particle ga as ŋ in the
//     traditional manners (setJapaneseNasalG: min'yō and enka; PJ_LYRICS_JA_NASAL_G=0/1 forces). The particles は
//     as wa and へ as e where the score writes them as words of their own after another word (a score that
//     divides no words at all gives no way to know them: は is then ha).
//   The language is known by the script (any kana or kanji), and in rōmaji by the words: every syllable of the
//     Japanese shapes ((C)(y)V, n, a doubled consonant) and its function words (no wa ga wo ni to de yo ne mo ka)
//     or marks (a macron, tsu, shi, chi, ky, ry ...) among them. PJ_SINGER_LANG=ja forces it.
//   PJ_LYRICS_TRACE=1: each note's sounds, one line a song.
#ifndef PAJUPILLI_LYRICS_JA_H_
#define PAJUPILLI_LYRICS_JA_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

// Whether a lyric text has Japanese writing to sing in it (kana or kanji; the long mark alone is not: its note
// goes on with the syllable before, as a melisma's does) or a vowel with a macron.
bool japaneseHasLetters(const std::string& text);

// Whether the words are Japanese: by the script, or rōmaji by its syllable shapes and function words.
// why: the reason, for the log (may be null).
bool japaneseWords(const std::vector<std::string>& texts, std::string* why = nullptr);

// g inside a word as ŋ for the syllables read next on this thread (the traditional manners; sing_japan.h).
void setJapaneseNasalG(bool on);

// Each text's syllable, as lyricSyllables gives them.
std::vector<LyricSyl> japaneseSyllables(const std::vector<std::string>& texts);

// The language's settings on the singer's voice (p t k with little breath, a clear l).
void japaneseSetup(puhuja::Synth& synth);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_JA_H_
