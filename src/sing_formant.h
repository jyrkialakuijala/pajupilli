// The singer's resonance aims (2026-12-08; SingerDesign.md 4.2 rows R1, R2, section 12 row 5): where a trained
// singer puts the tract's first resonance against the note's partials, by the tract's own shape.
//   - The practice (./pajupilli -singer-formants, practiseFormants): every voice, vowel and key held with the mouth
//     at twelve shapes from covered (closed and rounded, the larynx let down: puhuja's Expr::cover) to open (towards
//     "ah": Expr::open); for each the tract's resonances (from its area function, by chain matrices: tractResonances)
//     and what came out (the level, the ring). The table: src/singerformant_data.h.
//   - The rules (the plan, made once a voice from the table): a path through the keys that keeps the vowel's own
//     first resonance where it can, does not leave it at or just over a strong partial where the note booms, keeps
//     a woman's at or over her pitch (R1:f0), lets a man's fall under the second partial through his passaggio
//     (the cover, not the yell), and runs the level evenly from a key to its neighbours.
//   - The singing (formantFrame): each note's shape moved by its key's and vowel's step, eased from the note before.
// PJ_SINGER_FTUNE (0: off, the default: heard 2026-12-13, Après un rêve's mezzo without it "better"; 1: on; between: that share of the move). Classical schools only.
#ifndef PAJUPILLI_SING_FORMANT_H_
#define PAJUPILLI_SING_FORMANT_H_

#include <vector>

#include "puhuja/puhuja.h"

namespace pajupilli {

// The practice's hold on one singer (JazzSinger::heldNote): the mouth's shape forced to s (kSingerFormantS's unit),
// or the singer's own opening noted (record), and the tract's shape taken as it is sung.
struct FormantAim {
  bool force = false, record = false;
  float s = 0;
  float seenOpen = -1, seenSum = 0;
  int seenN = 0;
  puhuja::Synth::ShapeProbe probe;
};

bool formantTuneOn();
// One point of a sung note's expression line: the mouth's shape moved to the plan's. key, sig, nucleus: the note's
// (the key with its cents; its word's vowel as the vowels' practice numbers it, < 0: no word's; the vowel's letter
// a e i o u, for a note with no word); prevKey, prevSig, prevNucleus: the note sung before it in the phrase
// (prevKey < 0: none); tin: s into the note; classical: not one of the jazz schools. A vowel the table has not: as it is.
void formantFrame(FormantAim* a, const char* voice, double key, int sig, char nucleus, double prevKey, int prevSig, char prevNucleus, double tin, bool classical, puhuja::Synth::Expr* e,
                  double loudDb = 0);
// The evenness (PJ_SINGER_EVEN, 1; the owner, 2026-12-13: "uncontrolled resonances that brighten up some notes far too
// much, like a beginner singer -- these resonances have to be shifted when singing these notes unless it is some kind of
// choral fff"): where the aims are off, the same table planned for a vowel's level and ring even over the keys, the
// mouth's shape moved (rounded, covered, opened) on the keys whose partials meet a resonance; loudDb, the level meant
// against the voice's mezzo forte: let go over PJ_SINGER_EVEN_FFF.
bool evenOn();
// A sung vowel's first resonance (Hz) as practised, at the mouth's shape s (kSingerFormantS's unit: Expr::open, or less
// Expr::cover); 0: not practised. key, sig, nucleus: formantFrame's.
float firstResonance(const char* voice, double key, int sig, char nucleus, float s);
// A tract's resonances (Hz), lowest first, from its areas (cm^2, folds to lips) and length (cm): the peaks of the
// lips' flow against the folds' (chain matrices, yielding walls, a piston's radiation). Returns how many it found.
int tractResonances(const std::vector<float>& areas, double lengthCm, double* hz, int most);
// ./pajupilli -singer-formants: writes src/singerformant_data.h (the rows of other voices and of the other throat kept).
int practiseFormants(const char* outPath);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_FORMANT_H_
