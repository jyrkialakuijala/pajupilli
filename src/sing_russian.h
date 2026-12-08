// The Russian manners of the lead singer (the owner, 2026-12-08: "singing in Russian and Church Slavonic, with the
// Russian choral and romance manners"; SingerDesign.md 17; research/singing_russian.md).
//   The Orthodox choir (Church Slavonic words; Russian words sung by three singers or more): a straight or nearly
//     straight tone: the choir's vibrato (PJ_SINGER_CHOIR_VIB of a soloist's) x PJ_RU_CHOIR_VIB (0.35) for the
//     sopranos, altos and tenors, x PJ_RU_BASS_VIB (0.5) for the baritones and basses, x PJ_RU_OKTAVIST_VIB (0.3)
//     for the basso profondo (the oktavist: the octave under the basses where the score writes it, dark and
//     steady); the larynx lower than the classical school's (the tract PJ_RU_CHOIR_LARYNX cm, 0.4, longer: the
//     dark, covered vowels; the profondo's PJ_RU_OKTAVIST_LARYNX, 0.6); a slow swell on every long note
//     (PJ_RU_SWELL_S, 1.5 s, or longer: PJ_RU_SWELL, 0.3 of the range pp .. ff, about 2 dB as measured, peaking past
//     the middle).
//   The romance (Russian words, one singer or two): the romantic manner as it is, with Russian diction and the
//     vowels placed darker (the tract PJ_RU_ROMANCE_LARYNX cm, 0.3, longer).
//   PJ_SINGER_RUSSIAN=choral or romance forces one (also for other words), =off: neither.
#ifndef PAJUPILLI_SING_RUSSIAN_H_
#define PAJUPILLI_SING_RUSSIAN_H_

#include <memory>
#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

struct SungNote;

struct RussianManner {
  enum Kind { kChoral, kRomance };
  Kind kind = kRomance;
  float vib = 1;        // x the singer's vibrato extent
  float larynxCm = 0;   // the tract longer by this
  float swell = 0;      // a long note's swell (SungNote::swell's unit)
};

// The manner of a part: lang its words' language, ensemble how many singers sing the piece, voice the singer's
// voice ("soprano" .. "profondo"). Null: none (other words, or PJ_SINGER_RUSSIAN=off). Says what it chose (stderr).
std::shared_ptr<const RussianManner> russianMannerFor(LyricLang lang, bool words, int ensemble, const char* voice, unsigned singer);

// The choir's slow swells on the part's long notes, before its line is built; how many.
// PJ_RU_LOG=1 says so.
int russianSwells(const RussianManner& m, std::vector<SungNote>* notes);

// Whether the director's ornaments (trills, appoggiaturas) are left out of a piece with these words: a Church
// Slavonic chant is sung as written (PJ_SINGER_RUSSIAN=off: not left out).
bool russianOrnamentsOut(const std::vector<std::string>& texts);

// Whether a part given to a bass is the oktavist's: Russian or Church Slavonic words and notes under the bass's
// range (E2) that the basso profondo has (down to A1). Says so (stderr). PJ_RU_OKTAVIST=0: never.
bool russianOktavist(const char* voice, const std::vector<SungNote>& notes);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_RUSSIAN_H_
