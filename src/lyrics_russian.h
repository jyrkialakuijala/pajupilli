// Russian and Church Slavonic words for the singer (the owner, 2026-12-08: "singing in Russian and Church
// Slavonic, with the Russian choral and romance manners"): the letters read by sung Russian's rules (lyric diction
// as it is taught to singers) into IPA, written syllable by written syllable, and the IPA's sounds with their
// articulation by puhuja's IPA reader (Synth::ipaSounds), as the other languages' are (lyrics.h).
//   The letters: Cyrillic (UTF-8), or a transliteration as scores print it (the singer's "Bogoroditse Devo,
//     raduysya", "zh kh ts ch sh shch ya yu yo y '", the scholar's "č š ž j c ʹ"): turned to Cyrillic first.
//   Russian: a consonant soft before е ё и ю я ь (the tongue's body in j's shape through it, and a 45 ms j into
//     a o u), ж ш ц always hard (и after them ы), ч щ й always soft; с з т д н soft before a soft т д н, н before ч щ; the hard л
//     dark; ы ɨ; щ a long soft ɕ; ч tɕ; ц ts; the final b d g v z ʒ unvoiced, a run of them voiced or unvoiced by its
//     last (not before в); г as v in -ого -его, as x in Бог and before к; что, конечно with ʃ; сч as щ; the silent
//     letters of солнце, сердце, поздно, -стн-, здравствуй; -тся -ться tsa. The unstressed vowels as sung (less
//     reduced than spoken): о as a before the stress and at the word's beginning, ʌ elsewhere; а ʌ after the stress;
//     е and я ɪ before the stress, е ɪ after it but ɛ at the word's end, я ʌ after it (PJ_LYRICS_RU_REDUCE=0: as
//     written, 2: the spoken ə). Stress: an accent mark in the text, ё, a list of the repertoire's words, else the
//     music (the word's syllable on the strongest beat, the longer note between equals), else the endings.
//   Church Slavonic, as Russian choirs sing it: no vowel reduced (о stays o), е never ё, -аго -его as written, г a
//     stop (the choral norm; x in Бог; PJ_LYRICS_CU_G=gh: the old ɣ in Господи, Бога, благо-, Богородице), the
//     final consonants unvoiced as in Russian. The old letters ѣ і ѡ ѧ ѵ ѳ ѕ read as е и о я и ф з.
//   Which of the two: Cyrillic letters are Russian; Church Slavonic by its words (Господи, помилуй, Богородице
//     Дево, слава, аллилуия, ныне и присно, еси, небесех ...) and by the score's title and names (a vigil, a
//     liturgy, a troparion); a transliteration by the same words. xml:lang ru or cu, PJ_SINGER_LANG=ru or cu.
//   PJ_LYRICS_TRACE=1: each note's sounds in IPA, one line a song (ʲ: soft; the stress mark before its syllable).
#ifndef PAJUPILLI_LYRICS_RUSSIAN_H_
#define PAJUPILLI_LYRICS_RUSSIAN_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

// Russian or Church Slavonic.
bool lyricRussian(LyricLang l);

// Whether a lyric text has a Cyrillic letter in it (PJ_LYRICS_CYRILLIC=0: not read, as before 2026-12-08, when a
// part with Cyrillic words was sung on scat syllables).
bool russianHasLetters(const std::string& text);

// What a score says of its words: its xml:lang ("ru", "cu"; "": none) and its title, composer and poet. One score
// a process (the last one read).
void setRussianScoreHint(const std::string& xmlLang, const std::string& about);

// The language of a code ("ru", "cu", "chu", "ru-church"). false: not one of these.
bool lyricRussianByCode(const std::string& code, LyricLang* lang);

// Whether the words are Russian or Church Slavonic (Cyrillic, or a transliteration with marks enough: more than
// `otherScore`, the best other language's count), and which.
bool russianGuess(const std::vector<std::string>& texts, int otherScore, LyricLang* lang);

// Why the words are sung in this language (a line for the log).
std::string russianWhy(const std::vector<std::string>& texts, LyricLang lang);

// Each text's syllable, as lyricSyllables gives them. weight: each text's weight in the music (a strong beat, a
// long note: russianMusicWeight), for the stress of a word the list does not know; none: the endings' rules.
std::vector<LyricSyl> russianSyllables(const std::vector<std::string>& texts, LyricLang lang, const std::vector<float>* weight = nullptr);

// The weights of the next russianSyllables call on this thread that is given none (the singer's, through
// lyricSyllables): one a text.
void setRussianMusic(const std::vector<float>& weight);

// A note's weight for the stress: its place in the bar (SungNote::beat: 1 the bar's first beat .. 0.2 off the
// beat; < 0 not known) and its length in beats.
float russianMusicWeight(float beat, double seconds, double beatSeconds);

// The language's settings on the singer's voice (p t k without a breath puff, the sounds' reader).
void russianSetup(LyricLang lang, puhuja::Synth& synth);

}  // namespace pajupilli

#endif  // PAJUPILLI_LYRICS_RUSSIAN_H_
