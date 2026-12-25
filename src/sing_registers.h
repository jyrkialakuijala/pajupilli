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
// Knobs: PJ_SINGER_REGISTERS (unset, the default: the mix school where the singing style says registers: mix, the
// classical and the jazz ones (PJ_SINGER_REGISTERS_MIX, 1, since 2026-12-12; 0: none), none for the others unless a
// yodel is recognised; 0: none; 1: the school by the
// style; mix, break, yodel, chest, falsetto, head: that school), PJ_SINGER_YODEL (1: a yodel whatever the words;
// 0: never), PJ_REG_SQ (1: x the squeeze's slope by the level; 0: no squeeze), PJ_REG_SQ_MF (0.35: the squeeze at a
// mezzo forte), PJ_REG_SQ_MIN and PJ_REG_SQ_MAX (-0.12, 1: its ends, a pianissimo's and a fortissimo's),
// PJ_REG_SQ_LEVEL_DB (3.5: the breath eased by this many dB of level for the squeeze's gain),
// PJ_REG_FLIP_MS (20),
// PJ_REG_KICK_C (0: an overshoot of the pitch added at a flip, cents, fading over 25 ms; the folds overshoot of
// themselves), PJ_REG_M2_PRIOR_C (40, 220 until 2026-12-13: the thin mechanism's tension known this many cents lower than the practised intonation's mix), PJ_REG_BREATHY (1.3: x the folds'
// opening in a falsetto that lets air through), PJ_REG_M2_PRESS (1: x the breath's pressure in the thin
// mechanism), PJ_REG_HEAD_SQ (1: the squeeze of a full head voice), PJ_YODEL_NATURAL (0; 1: a yodel's notes on the
// alphorn's natural scale over the part's last note as the tonic, the fourth the alphorn-fa, +51 cents;
// PJ_YODEL_TONIC: the tonic's pitch class 0-11 instead), PJ_REG_LOG (1: every note's mechanism on stderr),
// PJ_REG_CRACK (0.15: the break school's chance that a note near the ridge cracks; 0: never; SingerDesign.md 3.5).
// The mix school (2026-12-12): PJ_REG_ZONE (1: the crossfade by the pedagogy's zone for the voice, a bass A3-D4 ... a
// coloratura B4-F#5; 0: by the fold model's knees, as before), PJ_REG_DIP (1: a dip of one to three notes under the
// line's mechanism and up again sung on in the head mix; 0: none), PJ_REG_DIP_DEEP_FROM, _TO (3, 5: keys under the
// zone where the head mix gives out), PJ_REG_DIP_HELD_S (0.8: a soprano's note held this long begins to lean into the
// chest, all of it 0.5 s more; a bass 0.2 s later), PJ_REG_DIP_REST_S (0.35: that much sooner before a rest),
// PJ_REG_DIP_EASE_MS (270: the ramp in and out, a bass's 80 more), PJ_REG_MESSA (1: within a held note the mechanism
// follows its level's course, 1.5 keys a dynamic's step; 0: none).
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
    float k0 = 0;      // the mix school by the zone: its key less the loudness's shift at its beginning (keys)
    float dLevel = 0, swell = 0, swellPeak = 0.5f;  // ... and its level's course in it (0..1 pp..ff: the director's line, a hairpin)
    float crackAt = -1, crackS = 0;  // a crack: the voice in the other mechanism from crackAt s into the note for crackS s (< 0: none)
    bool start = false, stressed = false, peak = false, end = false;  // its role in the phrase, for the delivery's words
    float hz = 0;      // its pitch (Hz), for the delivery's floor of breath (the folds' threshold pressure there)
  };
  std::vector<Note> note;
  float headSq = 1;     // the thin mechanism's squeeze (about 1: closing fully; 0: a falsetto)
  float breathy = 1;    // x the folds' opening in the thin mechanism
  float m2Press = 1;    // x the breath's pressure there
  float sqPerDb = 0.12f;  // the thick fold's squeeze by the level: 0.12 the slope as measured (0.085 a dB), 0 none
  float woman = 0;
  int flips = 0;        // how many of the notes begin with a flip
  int cracks = 0;       // how many crack (the break school's, near the ridge)
  int dips = 0;         // the mix school: brief low dips sung on in the head-dominant mix
  // The delivery's power, source and larynx (singer/deliveries.table): x the lung pressure, + the thick fold's squeeze,
  // x the folds' rest opening, cm the larynx lower, the epilarynx narrowed to (cm^2; 0: as is), + the nasal port (cm^2), + grit; the voice's gain (x press^-1.5).
  float dPress = 1, dCq = 0, dAdduct = 1, dLarynx = 0, dTwang = 0, dNose = 0, dGain = 1;  // (dGain: the delivery's press^-1.5, for the log; the take's gain follows each point's own, registerShape's breathGain)
  float dGrit = 0;
  float f0Mean = 0;  // the voice's speaking pitch (Hz): Titze's threshold pressure rises with (f0 / it)^2
  float wOnset = 0, wBite = 0, wFlash = 0, wTail = 0;  // the delivery's words: onset, bite, flash, tail (singer/deliveries.table)  // + the folds' alternation (Synth::setDiplo): a growl's partial at half the pitch
  std::string delivery = "neutral";
  float zoneLo = 0, zoneHi = 0, zoneTop = 0;  // the mix school's crossfade zone (keys) and its thinnest (0: not by the zone)
};

// What a voice is, for the plan: its name, its two pivots (the crossover zone's ends, Hz) and where it lies between
// the man's voice (0) and the woman's (1).
// choir: one of three or more singers (keeps the head mix in a dip for the blend). styleSchool: the singing style's
// school (singer/styles: 0 none, 1 the mix, 2 the break; -1 no style: by `classical`), manTop: a man's thin share at
// his zone's top in the mix (the style's reg_man_top); zoneKeys: the crossfade's span round the zone's middle (0:
// the zone's own; reg_zone_keys), headSq: x the head mix's squeeze (reg_head_sq).
// delivery: the director's delivery (kSingerDeliveries, src/singerdelivery_data.h, from singer/deliveries.table; 0
// neutral), deliveryWhy: why it was chosen ("" none chosen: neutral; "PJ_SINGER_DELIVERY": asked, which turns the
// mix on whatever the style).
struct RegisterVoice { const char* name; float kneeHz, knee2Hz, woman; bool choir = false; int styleSchool = -1; float manTop = 0.4f; float zoneKeys = 0, headSq = 1;
                       int delivery = 0; std::string deliveryWhy; };

// The delivery named (a hyphen read as "_"; case ignored), or -1.
int deliveryByName(const std::string& name);
const char* deliveryName(int delivery);
const struct SingerDelivery& deliveryRow(int delivery);  // (its row: src/singerdelivery_data.h; out of range: neutral's)

// The plan for a singer's part, or nothing when the registers are off and the part is no yodel. notes: the part's
// notes (a yodel's natural scale moves their cents); phrases: each phrase's first note and count; text: each
// note's syllable as written (empty: none, or a melisma going on); about: the piece's title, names and
// file name, without its folders; classical:
// the singing style is a classical one (Baroque, Classical, Romantic). Says what it chose on stderr.
std::shared_ptr<const RegisterPlan> registerPlan(std::vector<SungNote>* notes, const std::vector<std::pair<int, int>>& phrases,
                                                 const std::vector<std::string>& text, const std::string& about, bool classical,
                                                 const RegisterVoice& voice, uint32_t singer = 0);

// One point of the voice's line: tin s into the note's sung part (len s long), the level meant there wantDb (dB
// against the voice's mezzo forte).
// breathGain, if given: the delivery's breath at this point taken back at the microphone, (delivered / as written
// press)^-1.5 (1 where it takes none)
// loss, if given: the level the thick fold's squeeze takes or gives on this key as practised (SqueezeLoss below); the
// breath pays for it. Not given: by the three figures measured 2026-12-14 (PJ_REG_SQ_LOSS).
// The squeeze's part of a level as practised (./pajupilli -singer-dynamics, src/singerdyn_data.h): the level (dB) of
// a held note at the squeezes kSqueezeLossUp (the thick fold's, before a woman's share) against the same breath at
// a mezzo forte's squeeze (PJ_REG_SQ_MF, 0.35: 0 there), and the thin fold's share the key was practised in.
constexpr int kSqueezeLossSteps = 5;
constexpr float kSqueezeLossUp[kSqueezeLossSteps] = {-0.12f, 0.1f, 0.6f, 0.85f, 1.0f};
struct SqueezeLoss { float db[kSqueezeLossSteps] = {0, 0, 0, 0, 0}; float mix = 0; bool practise = false; };  // (practise: being measured, each squeeze exactly as asked)
void registerShape(const RegisterPlan& plan, int note, double tin, double len, double wantDb, puhuja::Synth::Expr* e, float* breathGain = nullptr,
                   const SqueezeLoss* loss = nullptr);

// Whether the note begins with a flip (its pitch is then left and reached at once, registerFlipMs() ms asked of the
// voice's pitch line, PJ_REG_FLIP_WAY_MS, 3: no glide, whatever way the interval was practised with).
bool registerFlip(const RegisterPlan& plan, int note);
double registerFlipMs();
// The pitch line's speed limit for a part with flips (octaves a second; PJ_REG_PITCH_SPEED, 40; the speaker's is 3.3).
float registerPitchSpeed();

// Whether the words are a yodel's syllables (jo, ho, hol, di, ri, li, lü, ü ...), and why.
bool yodelSyllables(const std::vector<std::string>& text, std::string* why);
// Whether the piece is a yodel by its name (about: as registerPlan's) or its syllables, as registerPlan finds it
// (PJ_SINGER_YODEL 1: always, 0: never).
bool yodelPiece(const std::string& about, const std::vector<std::string>& text);

}  // namespace pajupilli

#endif  // PAJUPILLI_SING_REGISTERS_H_
