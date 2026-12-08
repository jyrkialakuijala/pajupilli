// The Finnish and Estonian manners of singing (the owner, 2026-12-08: "singing in Finnish and Estonian, with the
// Finnish folk manners"; research/singing_finnic.md), chosen once a singer from its words' language (Finnish or
// Estonian: src/lyrics_finnic.h), the score's title and the lines themselves. PJ_SINGER_FINNIC=runo, tango or
// lied forces one (on any words), 0 none (the singer's default manner).
//   Runolaulu (the Kalevala-metre runo song, Estonian regilaul): recognised by the title (runo, Kalevala,
//     Kanteletar, regilaul) or by the lines: three in four of them eight syllables, a syllable a note, within a
//     major sixth, begun on the beat. Sung with a straight tone (no vibrato at all), the accents on the feet's
//     rises (the line's syllables 1 3 5 7) and not on the words' first syllables: a "broken" line, whose word
//     stress falls on a foot's fall ("ai-vo-ni a-jat-te-le-vi"), is sung through as the metre goes, with no
//     correction (PJ_SINGER_RUNO_RISE 0.55, PJ_SINGER_RUNO_FALL 0.3, the line's first 0.62; none reaches the
//     weight at which the singer scoops into a stressed syllable); the level even (the notes' velocities and the
//     director's hairpins drawn PJ_SINGER_RUNO_EVEN 0.3 of their way from the middle, no accents); and in the
//     speech school (the larynx at speech level, as the singer's folk style; PJ_SINGER_RUNO_SCHOOL=0: the
//     score's own). A lead singer and a second who repeats the line are two parts of the score, each sung so (a
//     line of three syllables or fewer is the other singer's joining of a line's end: its feet counted from the
//     line's end, and it is not among the lines counted).
//     The line's end is as long as the score writes it (the 5/4 form's two long last notes). The director's
//     own ornaments are not written into a runo (finnicOrnamentsOut).
//   Tango and iskelmä (the title says tango or iskelmä): the vibrato restrained and late: none on a note under
//     PJ_SINGER_TANGO_VIB_MIN 0.7 s, on a longer one from PJ_SINGER_TANGO_VIB_AT 0.45 of it on at
//     PJ_SINGER_TANGO_VIB 0.75 of the depth.
//   Lied and hymn (everything else with Finnish or Estonian words): the classical manner as it is, with the
//     language's diction.
#ifndef PAJUPILLI_SING_FINNIC_H_
#define PAJUPILLI_SING_FINNIC_H_

#include <string>
#include <vector>

namespace pajupilli {

struct SungNote;

struct FinnicManner {
  enum Kind { kNone, kRuno, kTango, kLied };
  int kind = kNone;
  // Runo: each note's place in its line's feet: 2 the line's first syllable, 1 another foot's rise, 0 a fall,
  // -1 a note with no syllable of its own.
  std::vector<signed char> foot;
};

// The manner of a singer's part (its notes with their words), said on stderr. The runo's even level is put on the
// notes here. speechSchool: the part is sung in the speech school (the singer's folk style).
FinnicManner finnicManner(std::vector<SungNote>* notes, unsigned singer, bool* speechSchool);

// Whether a piece with these words (every part's lyric texts) is a runo song by its title or its lines (the lines
// alone, with no notes to go by): the director's own ornaments (mordents, trills: PJ_ORNAMENTS) are then not
// written into it, a runo being sung a note a syllable.
bool finnicOrnamentsOut(const std::vector<std::string>& texts);

// A note's vibrato in the manner (len: its sung length, s).
void finnicVibrato(const FinnicManner& m, double len, double* depth, double* delay);

// The syllables' weights in the manner (runo: by the feet).
void finnicWeights(const FinnicManner& m, std::vector<float>* weight);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_FINNIC_H_
