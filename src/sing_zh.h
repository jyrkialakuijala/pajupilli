// The Chinese manner of singing Mandarin words (the owner, 2026-12-08: Chinese folk song, min'ge 民歌, the
// national style, minzu changfa 民族唱法, and the art song): what the lexical tones leave on the melody, the
// ornaments, the vibrato and the placement, on the controls the singer has (its pitch line, its vibrato, the
// larynx's height). The tract's resonances are not touched.
//   The tones: in Chinese song the melody carries the pitch; a syllable's tone is heard as a small inflection where
//     the note begins (字头): a second tone comes up into the note from below, a third from further below and
//     more slowly, a fourth falls onto it from above, a first begins on the pitch. Strong in folk song (and
//     opera), lighter in the national style, a trace in art song. PJ_SINGER_ZH_TONE x the manner's depth (0: none).
//   The ornaments (润腔), drawn per note from the singer's own stream: the slide (滑音) into a note a third or a
//     fourth above the one before (the pentatonic's leap; some downward too), the grace note (倚音) from the
//     scale's next note above on a longer note that begins a phrase or sits on a beat, and the thrown, falling
//     release (甩腔) of a phrase's last note in the northern styles. PJ_SINGER_ZH_ORNAMENTS x how often (0: none).
//   The vibrato: the folk singer's tone straight, a narrow vibrato only late in a long note; the national style's
//     narrow and quick, arriving late; the art song's the classical one. PJ_SINGER_ZH_VIB=0: the singer's own.
//   The placement: bright and forward, little covering: the larynx at speech height or a little under
//     (PJ_SINGER_ZH_LARYNX cm: folk -0.5, national -0.3, art 0: the classical low larynx).
//   Which manner: PJ_SINGER_ZH_MANNER=folk|north|minzu|art|0, else by the score's title and names (a folk song,
//     a northern form, an art song's composer), else the national style. One log line says which and why.
#ifndef PAJUPILLI_SING_ZH_H_
#define PAJUPILLI_SING_ZH_H_

#include <string>
#include <vector>

#include "lyrics.h"

namespace pajupilli {

struct SungNote;

// One note's gestures on the pitch line, in cents against the note.
struct ZhGesture {
  float fromCents = 0, fromMs = 0;    // it begins this far off and eases onto the note in this time (a tone, a slide)
  float graceCents = 0, graceMs = 0;  // a grace note this far off, held this long, then onto the note
  float fallCents = 0, fallMs = 0;    // its end falls this far over its last ms
  char what = 0;                      // for the log: 't' a tone, 's' a slide, 'g' a grace, 0 none
};

struct ZhManner {
  enum Kind { kNone, kArt, kMinzu, kFolk, kNorth };
  int kind = kNone;
  std::vector<ZhGesture> gesture;  // per note of the part
  float larynx = 0;                // cm
};

// The manner for a part's notes and their syllables (syllOf: each note's syllable in lyr, -1 none; newSyl: the
// note begins it). Not Mandarin: kNone. classical: the singer was asked for a classical style.
ZhManner mandarinManner(bool mandarin, const std::vector<SungNote>& notes, const std::vector<LyricSyl>& lyr, const std::vector<int>& syllOf,
                        const std::vector<char>& newSyl, unsigned singer, bool classical);

// The pitch line's offset (cents) t seconds into note index's sung part, len long.
float mandarinAim(const ZhManner& m, int index, double t, double len);

// The manner's vibrato on a note len long: its depth, when it comes in and its rate.
void mandarinVibrato(const ZhManner& m, double len, double* depth, double* delay, double* hz);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_ZH_H_
