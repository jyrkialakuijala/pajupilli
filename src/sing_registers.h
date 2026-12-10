// The registers as mechanisms on the lead singer (JazzSinger), and the Alpine yodel that shows them
// (SingerDesign.md 3.5, 4.5, section 12 row 4, section 17 step 6; research/singing_registers_yodel.md).
//
// The voice model's folds (src/puhuja/string.cc) have two controls for it (src/puhuja/CHANGES.md 2026-12-08):
//   Synth::Expr::thin     the mechanism: 0 the thick fold (chest, M1), 1 the thin (falsetto and head, M2: less of
//                         the fold swings, its lower lip off the midline, the layers moving as one edge);
//   Synth::Expr::squeeze  the medial compression: > 0 the folds pressed towards the midline, the lower layer most
//                         (a longer closed phase), < 0 let apart.
// This file is the singer's side: a plan of the mechanism note by note (the register row m of SingerDesign.md 3.5,
// read at the notes), and what the voice is asked at each moment of a note.
//
// How to ask for the thin mechanism on a note (for any tradition's own file): after the singer's point of the
// expression line is made, set e->thin (1: M2; a share: a mix) and e->squeeze (0: a falsetto that lets air through;
// about 1: the thin fold closing fully, a classical head voice), let the folds a little apart for a breathy falsetto
// (e->adduct x 1.2 to 1.4), and change thin from one value to the other over 20 to 40 ms where a flip is to be heard
// (over 80 ms and more for a join that is not). registerShape() below does this from a RegisterPlan; a tradition
// that places its own flips (krimanchuli, the falsete of a ranchera, a soul falsetto, leo ki'eki'e) can fill a
// RegisterPlan's notes itself (RegisterPlan::Note::m, flip) and hand it to registerShape, or set the two fields.
//
// The schools (RegisterPlan::School), chosen by the singing style and the voice, or by PJ_SINGER_REGISTERS:
//   mix       a trained classical voice: no break. A woman's voice thins gradually through her crossover zone to a
//             head voice that closes fully; a man's stays thick with a share of thinning at his top (the covered
//             "mixed" top); a countertenor sings in the thin mechanism from the bottom of his range.
//   break     folk, jazz and popular styles: two wells. The voice stays in the mechanism it is in until the pitch
//             is well past the zone (up later than down: hysteresis), then flips at a note's beginning; its
//             falsetto lets air through.
//   yodel     the Alpine yodel: the mechanism chosen note by note by the pitch, the vowel (a, o: chest; i, u, ü:
//             falsetto) and the leap, the flip at the note's beginning with no glide.
//   chest, falsetto, head: every note in that one (for tests and drills).
// In every school the thick fold's closed phase follows the level (the squeeze by the level meant, dB against the
// voice's mezzo forte): PJ_REG_SQ.
//
// Knobs: PJ_SINGER_REGISTERS (0, the default: no register plan unless a yodel is recognised; 1: the school by the
// style; mix, break, yodel, chest, falsetto, head: that school), PJ_SINGER_YODEL (1: a yodel whatever the words;
// 0: never), PJ_REG_SQ (1: x the squeeze's slope by the level; 0: no squeeze), PJ_REG_SQ_MF (0.35: the squeeze at a
// mezzo forte), PJ_REG_SQ_MIN and PJ_REG_SQ_MAX (-0.12, 1: its ends, a pianissimo's and a fortissimo's),
// PJ_REG_SQ_LEVEL_DB (3.5: the breath eased by this many dB of level for the squeeze's gain),
// PJ_REG_FLIP_MS (20),
// PJ_REG_KICK_C (0: an overshoot of the pitch added at a flip, cents, fading over 25 ms; the folds overshoot of
// themselves), PJ_REG_M2_PRIOR_C (220: the thin mechanism's tension known this many cents lower), PJ_REG_BREATHY (1.3: x the folds'
// opening in a falsetto that lets air through), PJ_REG_M2_PRESS (1: x the breath's pressure in the thin
// mechanism), PJ_REG_HEAD_SQ (1: the squeeze of a full head voice), PJ_YODEL_NATURAL (0; 1: a yodel's notes on the
// alphorn's natural scale over the part's last note as the tonic, the fourth the alphorn-fa, +51 cents;
// PJ_YODEL_TONIC: the tonic's pitch class 0-11 instead), PJ_REG_LOG (1: every note's mechanism on stderr),
// PJ_REG_CRACK (0.15: the break school's chance that a note near the ridge cracks; 0: never; SingerDesign.md 3.5).
#ifndef PAJUPILLI_SING_REGISTERS_H_
#define PAJUPILLI_SING_REGISTERS_H_

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "puhuja/puhuja.h"

namespace pajupilli {

struct SungNote;

struct RegisterPlan {
  enum School { kMix, kBreak, kYodel, kChest, kFalsetto, kHead };
  School school = kMix;
  struct Note {
    float m = 0;       // the mechanism sung: 0 thick, 1 thin
    float from = 0;    // ... and the one it comes from (the note before's; its own at a phrase's beginning)
    float flipMs = 0;  // the time of the change at its beginning (0: none)
    bool flip = false; // the change is a flip, heard (else a join that is not)
    float kick = 0;    // an overshoot of the pitch added at a flip (cents, in the flip's direction; the folds make their own)
    float close = 0;   // + the thin mechanism's squeeze on this note (a low note's)
    float crackAt = -1, crackS = 0;  // a crack: the voice in the other mechanism from crackAt s into the note for crackS s (< 0: none)
  };
  std::vector<Note> note;
  float headSq = 1;     // the thin mechanism's squeeze (about 1: closing fully; 0: a falsetto)
  float breathy = 1;    // x the folds' opening in the thin mechanism
  float m2Press = 1;    // x the breath's pressure there
  float sqPerDb = 0.12f;  // the thick fold's squeeze by the level: 0.12 the slope as measured (0.085 a dB), 0 none
  float woman = 0;
  int flips = 0;        // how many of the notes begin with a flip
  int cracks = 0;       // how many crack (the break school's, near the ridge)
};

// What a voice is, for the plan: its name, its two pivots (the crossover zone's ends, Hz) and where it lies between
// the man's voice (0) and the woman's (1).
struct RegisterVoice { const char* name; float kneeHz, knee2Hz, woman; };

// The plan for a singer's part, or nothing when the registers are off and the part is no yodel. notes: the part's
// notes (a yodel's natural scale moves their cents); phrases: each phrase's first note and count; text: each
// note's syllable as written (empty: none, or a melisma going on); about: the piece's title and names; classical:
// the singing style is a classical one (Baroque, Classical, Romantic). Says what it chose on stderr.
std::shared_ptr<const RegisterPlan> registerPlan(std::vector<SungNote>* notes, const std::vector<std::pair<int, int>>& phrases,
                                                 const std::vector<std::string>& text, const std::string& about, bool classical,
                                                 const RegisterVoice& voice, uint32_t singer = 0);

// One point of the voice's line: tin s into the note's sung part (len s long), the level meant there wantDb (dB
// against the voice's mezzo forte).
void registerShape(const RegisterPlan& plan, int note, double tin, double len, double wantDb, puhuja::Synth::Expr* e);

// Whether the note begins with a flip (its pitch is then left and reached at once, registerFlipMs() ms asked of the
// voice's pitch line, PJ_REG_FLIP_WAY_MS, 3: no glide, whatever way the interval was practised with).
bool registerFlip(const RegisterPlan& plan, int note);
double registerFlipMs();
// The pitch line's speed limit for a part with flips (octaves a second; PJ_REG_PITCH_SPEED, 40; the speaker's is 3.3).
float registerPitchSpeed();

// Whether the words are a yodel's syllables (jo, ho, hol, di, ri, li, lü, ü ...), and why.
bool yodelSyllables(const std::vector<std::string>& text, std::string* why);
// Whether the piece is a yodel by its name (about: the title and names) or its syllables, as registerPlan finds it
// (PJ_SINGER_YODEL 1: always, 0: never).
bool yodelPiece(const std::string& about, const std::vector<std::string>& text);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_REGISTERS_H_
