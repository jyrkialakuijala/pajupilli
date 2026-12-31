#include "player.h"
#include "songclock.h"
#include "heard.h"

#include <cstdio>
#include <cstring>
#include <cstdlib>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <set>
#include <string>
#include <utility>

#include "director.h"
#include "knob.h"
#include "rng.h"
#include "heldaim.h"
#include "longnote.h"
#include "maqam.h"
#include "organ.h"
#include "vmath.h"

namespace pajupilli {
namespace {

}  // namespace

// Standard trill-key trills (written MIDI): hold the lower note's fingering,
// trill the key(s). cover: the lips' coverage for the upper note, where the
// trill fingering is out of tune (measured on the flute).
struct Player::Trill {
  int lo, hi;
  const char* keys;  // "1" D trill key, "2" D# trill key
  const char* name;
  double cover;
  bool keepLips = false;   // the upper note keeps the lower note's embouchure, kicked up
  const char* notOn = "";  // an instrument where it falls out of its register
};
const Player::Trill Player::kTrills[] = {
    {72, 74, "1", "trill-c5-d5", 1.0},
    {73, 74, "1", "trill-cis5-d5", 0.8},     // +28 c without the lips
    {73, 75, "2", "trill-cis5-dis5", 0.88},  // +16 c without the lips
    {83, 85, "1", "trill-b5-cis6", 1.0},
    {84, 86, "2", "trill-c6-d6", 1.0},
    {85, 86, "1", "trill-cis6-d6", 1.0},
    {85, 87, "12", "trill-cis6-dis6", 1.0, false, "piccolo"},
    {86, 87, "12", "trill-d6-dis6", 1.0, true},  // D6-Eb6
    {93, 94, "12", "trill-a6-ais6", 1.0, true},  // A6-Bb6 (A5 + both keys is a minor third up)
};

bool& sikuPlays() {
  static bool on = false;
  return on;
}

Player::Player(Flute& f) : WindPlayer(f), flute_(f) {
  whistle_ = std::strcmp(inst_.family, "whistle") == 0;
  tongueRelease_ = 0.005;  // (the flutist's own, until an articulation sets them)
  lungAttack_ = 0.005;
  kW_ = knob("PJ_W", 1);
  kFace_ = knob("PJ_FACE", 1);
  kY0_ = knob("PJ_Y0", 0.8);
  kY0Exp_ = knob("PJ_Y0EXP", 1);
  kPipeLips_ = knob("PJ_PIPELIPS", 0.7);
  kP_ = knob("PJ_P", 1);
  kVibThroat_ = knob("PJ_VIBTHROAT", 0);
  vibThroat_ = kVibThroat_;
  kAim_ = knob("PJ_AIM", 1);
  pipes_ = inst_.design && inst_.design->pipes;
  shaku_ = std::strcmp(inst_.name, "shakuhachi") == 0;
  flattBy_ = std::strcmp(inst_.family, "recorder") == 0 || std::strcmp(inst_.name, "baroque-flute") == 0 ? 1
             : std::strcmp(inst_.family, "whistle") == 0 || std::strcmp(inst_.family, "ocarina") == 0 ? 2 : 0;  // (a pan flute; the blown bottles, a pan flute of glass)
  bottles_ = pipes_ && inst_.design->pipes[0].neck > 0;
  kJugTrim_ = knob("PJ_JUGTRIM", kJugTrim_);
  kBend_ = knob("PJ_PAN_BENDK", kBend_);
  kBendProb_ = knob("PJ_PAN_BEND", kBendProb_);
  kVialTrim_ = knob("PJ_VIALTRIM", kVialTrim_);
  kJugKick_ = knob("PJ_JUG_KICK", kJugKick_);
  kJugKickT_ = knobFrom("PJ_JUG_KICKT", kJugKickT_, 0, true, "the pop's periods (PJ_JUG_KICK=0: no pop)");
  kJugKickTop_ = knob("PJ_JUG_KICKTOP", kJugKickTop_);
  kJugKickW_ = knob("PJ_JUG_KICKW", kJugKickW_);
  kJugKickWTau_ = std::max(1e-4, knob("PJ_JUG_KICKWTAU", kJugKickWTau_));
  kPanVib_ = knob("PJ_PAN_VIB", 1.6);       // its vibrato's depth x a flute's (the nai sings with it)
  kPanHand_ = knob("PJ_PAN_HAND", 0.35);    // the hand's usual share
  kPanHandK_ = knob("PJ_PAN_HANDK", 3);     // the hand: log uncovered width per unit of vibrato
  kPanEndDyn_ = knob("PJ_PAN_ENDDYN", 0.12);  // a phrase's last note: this much softer (dynamics) ...
  kPanEndAir_ = knob("PJ_PAN_ENDAIR", 0.3);   // ... and airier (a wider, less focused lip opening)
  kPanEndTune_ = knob("PJ_PAN_ENDTUNE", 0.17);
  kPanLong_ = knob("PJ_PAN_LONG", 0.9);     // a long note's own shape: from this long (s) ...
  kPanExp_ = knob("PJ_PAN_EXPAND", 0.12);   // ... expanding by this much (dynamics) over a busy band,
  kPanCresc_ = knob("PJ_PAN_CRESC", 0.18);  // ... growing by this much into a higher, harder note,
  kPanDecr_ = knob("PJ_PAN_DECR", 0.1);     // ... sinking by this much over a quiet one;
  kPanOwnDb_ = knob("PJ_PAN_OWNDB", 16);    // ... heard as this many dB per unit (as the director's, PJ_DIRECTOR_WINDDB)
  kPanEndP_ = knob("PJ_PAN_ENDP", 0.4);      // ... the breath this much lower  // ... the lips uncovering that much more (log) to keep it in tune
  breath_ = knob("PJ_BREATH", 0.01);
  kKickP_ = knob("PJ_KICKP", 0.3);
  // The register kick's jet shape (besides PJ_KICKP's pressure and PJ_KICKW's shorter jet): the
  // opening narrowed (PJ_KICKH) and the aim moved in (PJ_KICKY), x the kick. 0: as before.
  kKickH_ = knob("PJ_KICKH", 0);
  kKickY_ = knob("PJ_KICKY", 0);
  kGeoH_ = knob("PJ_SLURGEO_H", 0.5);
  kGeoY_ = knob("PJ_SLURGEO_Y", 1);
  kLipClose_ = knob("PJ_FLUTE_LIPCLOSE", 0.012);
  kLipCloseAll_ = knob("PJ_FLUTE_LIPCLOSE_ALL", 1) > 0;  // (the first register's notes too)
  kRelTune_ = knob("PJ_FLUTE_RELTUNE", 0.08);
  kTrillCover_ = knob("PJ_TRILLCOVER", 1);  // 0: no lip correction on trill notes
  kTrillTune_ = knob("PJ_TRILLTUNE", 0.05);  // s; 0: the lips do not listen
  kTrillHeld_ = 0.3;                          // s on the trill key: report the tuning
  kTrillFast_ = knob("PJ_TRILLFAST", 0.12);  // s     // s, other keys -> trill key
  kDynH_ = knob("PJ_DYNH", 0.7);
  // The breath from pp to ff, x e^(this (dyn - 0.5)). A transverse flute's 1.05 (since 2026-12-03,
  // weaknesses.md 2.2; 0.6 as the rest): the key's range, velocity 16 .. 127, then about doubles the
  // pressure, the order of a flutist's pp to ff on one note (Fletcher 1975, from memory: not checked
  // against the paper here); with 0.6 it moved the flute's
  // D4 by 3.4 dB and its centroid by 7 % (dry, no gain), now 5.4 dB and 23 % (and -12 .. +2 c, was
  // -4 .. 0). From the second octave up the notes hold only from about mezzo-forte: as before. The
  // concert flutes only: the piccolo, alto and bass flutes with it broke slurs (tools/test.py family:
  // piccolo 62->74 at 0.8 8 c, alto 71->74 at 0.2 42 frames off, bass 84->86 25 %); the
  // end-blown flutes keep 0.6; the duct flutes have their own, PJ_DUCTDYNP below (or PJ_REC_DYNP), and this does nothing there.
  kDynP_ = knob("PJ_DYNP", inst_.kind == Kind::kFlute && (!std::strcmp(inst_.name, "flute") || !std::strcmp(inst_.name, "flute-c")) ? 1.05 : 0.6);
  kVelDyn_ = knob("PJ_VELDYN", 0.35);
  kDuctDynP_ = knob("PJ_DUCTDYNP", 0.35);  // (a duct's breath from pp to ff, x e^(this (dyn - 0.5)))
  // (the recorders: a wider breath, x e^(PJ_REC_DYNP 1.0 (dyn - 0.5)): its colour moves with the dynamics, the
  // sharpness it brings shaded away (shadePitch_); the level stays the gain's, the owner's key by key)
  // (off by default: tried 2026-12-14 on the soprano's G5, v20 -> v127, the centroid went 1.35 1.55 1.30 1.85 1.46
  // 1.45 x f0, up and down with no clear rise for the breath: one note, one reading each, unexplained; and the loud end
  // came 2-3 dB over the owner's levels)
  shadePitch_ = std::strcmp(inst_.family, "recorder") == 0 && knob("PJ_REC_SHADE", 0) > 0;
  if (shadePitch_) kDuctDynP_ = knob("PJ_REC_DYNP", 1.0);
  air_ = knob("PJ_AIR", 0.35);
  wander_ = knob("PJ_WANDER", 1);
  kAttackKick_ = knob("PJ_ATTACKKICK", 1);
  // Ocarina swell, wobble & residual hiss steadying (PJ_OCARINA_STEADY=1, OrchestraReview
  // Saxophones/Flutes #9): less wander, attack push and breath, aimed at a wobble under 1.5 c, an
  // overshoot after the attack under 1 dB and noise under -30 dB (the aims: nothing here measures them).
  if (std::strcmp(inst_.family, "ocarina") == 0 && knob("PJ_OCARINA_STEADY", 1) > 0) {  // (all three sizes; until 2026-12-20 the alto alone)
    wander_ *= 0.30;
    kAttackKick_ *= 0.20;
    breath_ *= 0.55;
  }
  if (std::strcmp(inst_.family, "ocarina") == 0) {
    ocarinaSure_ = knob("PJ_OCARINA_SURE", 1);
    kOcarinaPush_ = knob("PJ_OCARINA_PUSH", 0.2);
    kOcarinaLetGo_ = knob("PJ_OCARINA_LETGO", 0.02);
    kOcarinaRise_ = knob("PJ_OCARINA_RISE", 0.25);  // (a tongued note's breath begins this share short, "du", and rises into it in ~0.1 s)
  }
  kKickW_ = knob("PJ_KICKW", 0.2);
  kSlurKick_ = knob("PJ_SLURKICK", 1.9);
  kVentKickT_ = knob("PJ_VENTKICKT", 0.04);
  kVentKickDyn_ = knob("PJ_VENTKICKDYN", 0);
  kKickT_ = knob("PJ_KICKT", 0.06);
  kickT_ = kKickT_;
  kKickDyn_ = knob("PJ_KICKDYN", 0.9);
  // The semi-slur's brush of the tongue: how long, its release (s), and how much of the tongue's opening it leaves.
  kSemi_ = knob("PJ_SEMISLUR", 1);
  // (By the instrument, for the same 4-6 dB dip in the line: a recorder's windway holds the tone through
  // it, a whistle's and an ocarina's, loosely coupled, drops it at a feather's touch.)
  const bool duct = inst_.kind == Kind::kDuct, recorder = std::strcmp(inst_.family, "recorder") == 0;
  kSemiClosed_ = knob("PJ_SEMI_CLOSED", recorder ? 0.014 : 0.010);
  kSemiRelease_ = knob("PJ_SEMI_RELEASE", 0.010);
  kSemiFloor_ = knob("PJ_SEMI_FLOOR", recorder ? 0.45 : duct ? 0.8 : 0.45);
  kJoinTongue_ = knob("PJ_JOIN_TONGUE", recorder ? 0.020 : duct ? 0.012 : 0.018);  // a note tongued in a joined line (kCueJoin 3): the seal (s)
  kJoinTry_ = int(knob("PJ_JOINTRY", 0));        // (experiments: every overlapped key joined so)
}

// A note's finger gain before the ear has judged it (PJ_FLATT_PRIOR: the flattement's, below).
// The dip the finger's flattement is given at its whole reach (cents, PJ_FLATT_CENTS), peak. 23: what the owner heard
// and approved ("eased 1/4, 1/2, full", 2026-12-13) as 20, by an ear that took the mean over the cycle's top, 0.88 of it.
static double flattCents() {
  static const double k = knobFrom("PJ_FLATT_CENTS", 23, 0, true, "the flattement's dip, cents, over 0");
  return k;
}
// PJ_FLATT_TEST (tests): the finger held this near on every note, the ear and what it learns stopped; -1: not.
static double flattTest() {
  static const double k = knob("PJ_FLATT_TEST", -1);
  return k;
}
static double flattPrior() {
  static const double k = knobFrom("PJ_FLATT_PRIOR", 0.4, 0, true, "the finger's first reach (PJ_FLATTEMENT=0: no flattement)");
  return k;
}

void Player::noteOn(int midi, int velocity) {
  if (!info(midi)) {
    if (!unplayable_[midi & 127]) {
      unplayable_[midi & 127] = true;
      say(stderr, "%s (player %u): no fingering for key %d: not played\n", inst_.name, aimSeed_, midi);
    }
    return;
  }
  // (a note the director did not cue just now has no shape of its own: none is carried over)
  if (!ownFresh_) own_.on = false;
  ownFresh_ = false;
  if (trillOver_) trill_ = nullptr, trillBase_ = -1, trillOver_ = false;
  pressKey(midi);
  // (a tin whistle's repeated note, its air still on: a cut; under PJ_WHISTLE_CUT_CHANGE=1,
  // OrchestraReview Saxophones/Flutes #5, accented/strong-beat steps between different notes in a
  // connected whistle line also take a crisp upper-finger cut, 0: repeated notes only.)
  // (the shakuhachi's: an atari, a finger struck on the note's first vent; Ro, all closed, has none: its breath alone)
  static const bool kCutChange = knob("PJ_WHISTLE_CUT_CHANGE", 1) > 0;
  const bool whistleChangeCut = kCutChange && whistle_ && cutWait_ > 0 && midi != note_ && blowing_ &&
                                played(midi)->holes[0] != 'o' && ((cued_ && cue_.v[kCueAccent] >= 0.35f) || velocity >= 88);
  // (under PJ_HOLES no finger is lifted for it: tongued, as any)
  const bool cut = !ownHoles_ && ((cutWait_ > 0 && midi == note_ && blowing_ &&
                    (shaku_ ? std::strpbrk(played(midi)->holes, "oh123456789") != nullptr : played(midi)->holes[0] != 'o')) ||
                   whistleChangeCut);  // (not over the open C#)
  const bool waited = cutWait_ > 0;  // (its air has not stopped since the last note: sinceOff_ is an older release's)
  cutWait_ = 0;
  const bool legato = note_ >= 0 && blowing_ && (stackTop_ > 1 || hold_);
  const Articulation art = articulate(midi, velocity, legato);
  // Slurring up into a higher register: the flutist kicks the jet over
  // (faster air, lips closer to the edge for a moment), or the old mode stays.
  if ((legato || whistleChangeCut) && info(note_) && played(midi)->harmonic > played(note_)->harmonic) regKick_ = slurKick(midi);
  {  // One note of a trill pair slurred over the other (either held): the
     // fingers stay on the lower note and the trill key(s) give the upper.
    const int w = midi - inst_.transpose, tr = inst_.transpose;
    const Trill* t = nullptr;
    if (legato && !inst_.design)  // the trill keys: the Boehm flutes
      for (const Trill& k : kTrills) {
        if (std::strcmp(k.notOn, inst_.name) == 0) continue;
        const bool fast = keyClock_ < kTrillFast_ &&
                          (lastKey_ == k.lo + tr || lastKey_ == k.hi + tr);
        if (!fast && trill_ != &k) continue;
        if ((k.lo == w && held_[k.hi + tr]) || (k.hi == w && held_[k.lo + tr])) {
          t = &k;
          break;
        }
      }
    if (t) { trill_ = t; trillBase_ = t->lo + tr; }
    else if (!trill_ || (w != trill_->hi && w != trill_->lo)) { trill_ = nullptr; trillBase_ = -1; }
  }
  if (trill_) {
    regKick_ = trill_->keepLips && midi != trillBase_ ? slurKick(midi) : 0;
    cancelGlide();  // a trill is never a glide
  }
  // (the aim: a phrase begins after a breath or after the director's phrase end; this note ends one)
  if (!legato && ((sinceOff_ > 0.35 && !waited) || aimEnd_)) aimNew_ = true;
  aimEnd_ = cued_ && cue_.v[kCuePhraseEnd] > 0.5f;
  aimSince_ = 0;
  keyClock_ = 0;
  lastKey_ = midi;
  const int from = note_;
  note_ = midi;
  if (!legato) flattCycle_ = -1;  // (the finger eases in again on a new breath's note; a slurred one goes on)
  keyVel_ = velocity;
  if (kJoinTry_) joinCue_ = kJoinTry_;
  joinTongue_ = joinCue_ == 3 && legato;
  // research/playing_techniques.md 5.1: overlap = slur; a short gap = "du";
  // from silence, velocity picks a breath attack, "tu" or an accented "t".
  // (Performer::articulate: overlap and velocity also choose tongued legato
  // and a glide.)
  const bool panRun = pipes_ && tongueCue_ > 0;
  // (the shakuhachi does not tongue (honkyoku: the notes parted by the breath and the fingers): its attacks are the
  // breath's, the oshi a push of it, a strong one the muraiki's rush (PJ_SHAKU_NOTONGUE 1; 0: tongued as a flute))
  static const bool kNoTongue = knob("PJ_SHAKU_NOTONGUE", 1) > 0;
  const Attack a = shaku_ && kNoTongue && art != kArtSlur && art != kArtGlide ? kBreath
                   : (joinCue_ == 3 && legato && !pipes_ && art != kArtGlide) ? (velocity > 90 / std::max(0.3, hardness_) ? kTu : kDu)
                   : art == kArtSlur || art == kArtGlide ? kSlur
                   : art == kArtTongueLegato || art == kArtDu ? kDu
                   : art == kArtBreath ? kBreath
                   : art == kArtAccent ? kAccent : kTu;
  // Velocity is also how much air: +-0.35 dynamics around the knob (64 = none).
  // A slurred note moves there over ~60 ms; a new attack starts there. (A
  // glide's soft key is its sign, not a diminuendo.)
  if (art != kArtGlide) velDynTarget_ = kVelDyn_ * (velocity - 64) / 63.0;
  earToNote(from);
  armBody(art != kArtGlide ? std::exchange(nextBody_, 0) : (nextBody_ = 0));
  // A slur this player has practised (src/slurs.h): its gesture; one found unplayable is tongued
  // lightly ("du"), as is one practised with a touch of the tongue (a soft "d" on a wide leap).
  // None practised (the modern flutes): the old way, the register kick alone.
  practised_ = false;
  Attack a1 = a;
  if (a == kSlur && art == kArtSlur && !trill_ && from >= 0 && from != midi &&
      slurGesture(inst_.name, from, midi, std::clamp(dyn_ + breathCtl_ + velDynTarget_, 0.0, 1.0), &gesture_, sinceOn_)) {
    if (gesture_.fails) {
      a1 = kLu;  // (no gesture found: the lightest tongue, the air kept on)
    } else {
      practised_ = true;
      slurDir_ = midi > from ? 1 : -1;
      if (gesture_.tongue > 0) a1 = kDu;
    }
  }
  // A pan flute's (a bottle's) fast run, tongued through: its syllables from the director's
  // groups, the front "t" / "d" and the back "g" / "k". Its tongued legato elsewhere: the tip's "l".
  // (Not a trill on its keys, not a glide.)
  static const bool kFluteDouble = knob("PJ_FLUTE_DOUBLE", 1) > 0;
  if (pipes_ && tongueCue_ > 0 && art != kArtGlide && !trill_) {
    const bool back = tongueCue_ == 2 || tongueCue_ == 5 || (tongueCue_ == 4 && tkk_);
    // (the user's syllables: a pair "ta-ga", a three "da-da-ga" / "da-ga-ga"; a very soft key's
    // pair "da-ga", an accented back syllable a "k")
    const bool three = tongueCue_ >= 3;
    a1 = back ? (a == kAccent ? kKu : kGu) : a == kAccent ? kAccent : !three && velocity >= 50 ? kTu : kDu;
    practised_ = false;
  } else if (pipes_ && art == kArtTongueLegato) {
    a1 = kLu;
  } else if (kFluteDouble && inst_.kind == Kind::kFlute && !pipes_ && !shaku_ &&
             tongueCue_ > 0 && art != kArtGlide && !trill_ && a != kSlur && a != kBreath) {
    // Director double/triple tonguing on transverse Boehm & Baroque flutes (PJ_FLUTE_DOUBLE=1).
    const bool back = tongueCue_ == 2 || tongueCue_ == 5 || (tongueCue_ == 4 && tkk_);
    const bool three = tongueCue_ >= 3;
    a1 = back ? ((a == kAccent || !legato || velocity >= 80) ? kKu : kGu)
              : a == kAccent ? kAccent : (!three && velocity >= 50) ? kTu : kDu;
    practised_ = false;
  }
  const bool cuedTongue = kFluteDouble && tongueCue_ > 0 && (a1 == kTu || a1 == kDu || a1 == kGu || a1 == kKu);  // (a syllable asked for: not turned into "lu")
  tongueCue_ = 0;
  // Semi-slurred (the director's kCueJoin, or a live overlapped key struck a little harder than the one
  // before): the air goes on, the tongue only brushes it ("lu", "ru"). A slur's practised gesture under
  // it. A pan pipe's is its own "l" (above).
  semi_ = false;
  if (!trill_ && art != kArtGlide && from >= 0 && from != midi && legato) {
    const bool brush = joinCue_ == 2 || (joinCue_ == 0 && art == kArtTongueLegato && velocity < kRetongue_ / std::max(0.3, hardness_));
    if ((brush || joinCue_ == 1) && pipes_ && !panRun) a1 = kLu;
    if (brush && !pipes_ && !cuedTongue && kSemi_ > 0) {
      if (slurGesture(inst_.name, from, midi, std::clamp(dyn_ + breathCtl_ + velDynTarget_, 0.0, 1.0), &gesture_, sinceOn_) && !gesture_.fails) {
        practised_ = true;
        slurDir_ = midi > from ? 1 : -1;
        gesture_.tongue = 0;  // (the brush is the tongue here)
      }
      semi_ = true;
      a1 = kLu;
    }
  }
  joinCue_ = 0;
  // A slur down a semitone or two: bent on the pipe at the lips (a player's choice, a semitone
  // the likelier), and once bent, slurs within its two semitones stay on it (back up unbent).
  {
    const int pipe = pipeNote_;
    pipeNote_ = midi;
    if (pipes_ && a == kSlur && art == kArtSlur && !trill_ && pipe >= 0 && from >= 0) {
      const int down = pipe - midi;
      const bool bent = pipe != from && !tilted_;  // (the last note already bent on this pipe; tilted_: still that note's)
      const double p = kBendProb_ * (down == 1 ? 0.65 : down == 2 ? 0.35 : 0);
      if (kBendProb_ > 0 && down >= 0 && down <= 2 && (bent || 0.5 * (bendRng_.uniform() + 1) < p)) {
        pipeNote_ = pipe;
        a1 = kSlur;
        practised_ = false;
      }
    }
  }
  if (cut) {
    a1 = kSlur;
    practised_ = false;
  }
  tilted_ = false;
  if (pipeNote_ == midi) ownPipe(midi);
  if (tilted_) {
    practised_ = false;
    if (a1 != kSlur) bend_ = 1;
  } else if (pipes_ && a1 != kSlur && pipeNote_ == midi) {
    bend_ = 0;  // (a tongued note on its own pipe: the last one's tilt or lips are not its own)
  }
  if (a1 != kSlur) velDyn_ = velDynTarget_;
  // Accent: a pressure overshoot growing with velocity above ~50 (tongued only).
  const double over = std::max(0.0, (velocity - 50) / 77.0);
  velAccent_ = a1 == kAccent ? 1.2 * over : a1 == kTu ? over : a1 == kKu ? 0.6 * over : 0;
  // The siku's golpe: a note begun on the beat pushed from the chest (the diaphragm behind the tongue), its
  // pressure overshooting PJ_SIKU_GOLPE (0.5) over the note's own accent on the bar's first beat, half that on the others.
  siku_ = pipes_ && !bottles_ && sikuPlays() && cued_;  // (a played piece's note: never the calibration's, which is cached for any piece)
  if (siku_ && a1 != kSlur) {
    static const double kGolpe = knob("PJ_SIKU_GOLPE", 0.5);
    const SongClock& sc = SongClock::get();
    const double fr = sc.beat - std::floor(sc.beat + 0.5);
    if (sc.valid && std::fabs(fr) < 0.1) {
      const bool one = std::fmod(std::floor(sc.beat + 0.5), std::max(1.0, sc.beatsPerBar)) < 0.5;
      velAccent_ += kGolpe * (one ? 1.0 : 0.5);
    }
  }
  // A pan flute's run (Performer::decide asked for one: a glide gesture or the director's slide): the
  // jet slides over the pipes between, each of the piece's scale sounding ~30 ms (the nai's quick
  // run: 25-40 ms a pipe, a little slower over a wide leap), slurred, the pipes it leaves ringing on;
  // the note itself last. The scale: the piece's key (major or natural minor), C major when not known.
  runN_ = 0;
  runTarget_ = -1;
  if (pipes_ && runFrom_ >= 0 && art == kArtSlur && runFrom_ != midi) {
    const SongClock& sc = SongClock::get();
    const int tonic = sc.tonic >= 0 ? sc.tonic : 0;
    static const int kMajor[7] = {0, 2, 4, 5, 7, 9, 11}, kMinor[7] = {0, 2, 3, 5, 7, 8, 10};
    const int* sc7 = sc.tonic >= 0 && sc.minor ? kMinor : kMajor;
    auto inScale = [&](int k) {
      const int pc = ((k - tonic) % 12 + 12) % 12;
      for (int i = 0; i < 7; ++i) if (sc7[i] == pc) return true;
      return false;
    };
    const int dir = midi > runFrom_ ? 1 : -1;
    for (int k = runFrom_ + dir; k != midi && runN_ < 24; k += dir)
      if (inScale(k) && info(k)) runNotes_[runN_++] = k;
    if (runN_ > 0) {
      runStep_ = std::clamp(0.025 + 0.002 * runN_, 0.025, 0.04);
      runTarget_ = midi;
      runAt_ = 0;
      note_ = runNotes_[runAt_++];
      ownPipe(note_);
      runNext_ = runStep_;
    }
  }
  runFrom_ = -1;
  // (PJ_ATTACK_DEBUG: what the player made of the articulation decided: Performer::articulation() names the decision)
  if (static const bool kDbg = knob("PJ_ATTACK_DEBUG", 0) > 0; kDbg) {
    auto nm = [](Attack x) { return x == kSlur ? "slur" : x == kBreath ? "breath" : x == kDu ? "du" : x == kTu ? "tu" : x == kAccent ? "accent" : x == kLu ? "lu" : x == kGu ? "gu" : x == kKu ? "ku" : "?"; };
    std::fprintf(stderr, "attack: %s seat %u %.3f s note %d v%d: decided %s, for it %s%s, played %s%s%s%s%s%s%s\n", inst_.name, aimSeed_, now_, midi, velocity, articulation(), nm(a), art == kArtGlide ? " (a glide)" : "", nm(a1),
                 cut ? ", a cut" : "", semi_ ? ", semi-slur" : "", practised_ ? ", a practised slur" : "", a == kSlur && a1 != kSlur && gesture_.fails ? ", no gesture for the slur" : "",
                 tilted_ ? ", on a tilted pipe" : pipeNote_ != note_ && pipes_ ? ", bent on its pipe" : "", trill_ ? ", on a trill key" : "");
  }
  applyNote(a1);
  // The cut: a finger above the note lifted and put back. Which: the G finger (the third hole) over
  // the bottom hand's notes, else the finger two above the last closed hole, the top one over B; none
  // over the open C# (it is tongued: as the players do, a "tip" of the tongue). 20-35 ms, the finger
  // quick. (The whistle players' cuts: Larsen, The Essential Guide to Irish Flute and Tin Whistle.)
  rollStage_ = 0;
  if (cut) {
    const char* holes = played(midi)->holes;
    int k = 0;
    while (k < kHoles && holes[k] && holes[k] != 'o') ++k;
    if (shaku_) {
      // The atari (shakuhachi): the note's first vent struck shut and let go, 25-40 ms, the pitch dipping a step
      // or more under the note and back: the honkyoku's way to say a note again without the tongue.
      std::strncpy(cutHoles_, holes, kHoles);
      char* v = std::strpbrk(cutHoles_, "oh123456789");
      if (v) *v = 'x';
      flute_.setHoles(cutHoles_, 2.0);
      leadHoles_ = holes;
      leadSpeed_ = 2.0;
      leadLeft_ = 0.025 + 0.015 * rng_.unit();  // (the player's own stream, as the approved ones were drawn)
    } else if (k > 0) {
      const int lift = k >= 4 ? 2 : std::max(0, k - 2);
      std::strncpy(cutHoles_, holes, kHoles);
      cutHoles_[lift] = 'o';
      flute_.setHoles(cutHoles_, 2.0);
      leadHoles_ = holes;
      leadSpeed_ = 2.0;
      leadLeft_ = 0.02 + 0.015 * cutRng_.unit();
    }
  } else if (whistle_ && !shaku_ && !ownHoles_ && cued_ && cue_.v[kCueOwnLen] >= 0.30f) {
    // Traditional Irish whistle long roll on held notes in a reel/jig (PJ_WHISTLE_ROLL=1: a folk piece, its beat 0.6 s or
    // shorter, a note up to 1.2 s, and not where the file player has written the whistle's rolls itself, PJ_WHISTLE_ORN,
    // src/midifile.cc; until 2026-12-20 in any piece, and on top of those; OrchestraReview
    // Saxophones #5; 2 forces every eligible note, 0 disables): brief upper cut (~22 ms) followed by a
    // brief lower finger strike/tap (~22 ms) inside the sustained note.
    static const int kRoll = int(knob("PJ_WHISTLE_ROLL", 1));
    static const bool kWritten = knob("PJ_WHISTLE_ORN", 1) > 0;
    const bool dance = folkPiece() && SongClock::get().beatLen <= 0.6 && cue_.v[kCueOwnLen] <= 1.2f &&
                       !(kWritten && std::strcmp(inst_.name, "whistle") == 0);
    if (kRoll >= 2 || (kRoll == 1 && dance)) {
      const char* holes = played(midi)->holes;
      int k = 0;
      while (k < kHoles && holes[k] && holes[k] != 'o') ++k;
      if (k > 0 && k < 6 && holes[k] == 'o' && (kRoll >= 2 || cutRng_.unit() < 0.65)) {
        const int lift = k >= 4 ? 2 : std::max(0, k - 2);
        std::strncpy(rollCutHoles_, holes, kHoles);
        rollCutHoles_[kHoles] = '\0';
        rollCutHoles_[lift] = 'o';
        std::strncpy(rollTapHoles_, holes, kHoles);
        rollTapHoles_[kHoles] = '\0';
        rollTapHoles_[k] = 'x';
        rollBaseHoles_ = holes;
        const double len = std::min(double(cue_.v[kCueOwnLen]), 0.9);
        rollAt_ = std::clamp(0.32 * len, 0.085, 0.24);
        rollStep_ = std::clamp(0.28 * len, 0.075, 0.20);
        rollStage_ = 1;
      }
    }
  }
}

// The nai's diatonic row (OrchestraReview: "my instrument is diatonic"): a nai is a row of the piece's
// major scale (a minor piece's relative major: a doina's raised seventh is tilted, as on the instrument),
// and a note not in it is played on the pipe a semitone above, the pipe tilted so that the lower lip covers
// more of it: the pitch down, the tone darker and softer (the bend's own cover, x kBend_ a semitone). A
// tongued one is tilted before the breath starts; a slurred one tilts with the lip (~50 ms, as a bend).
// PJ_PAN_DIATONIC 0: every note on its own pipe (a chromatic pan flute).
// (a played piece's notes alone, cued_: the calibration, cached for any piece, measures each on its own pipe)
void Player::ownPipe(int midi) {
  pipeNote_ = midi;
  tilted_ = false;
  static const bool kRow = knob("PJ_PAN_DIATONIC", 1) > 0;
  const SongClock& sc = SongClock::get();
  if (!kRow || !pipes_ || bottles_ || !cued_ || sc.tonic < 0 || !info(midi + 1)) return;
  static const bool kMajorRow[12] = {1, 0, 1, 0, 1, 1, 0, 1, 0, 1, 0, 1};
  const int row = sc.minor ? (sc.tonic + 3) % 12 : sc.tonic;
  if (kMajorRow[((midi - row) % 12 + 12) % 12]) return;
  pipeNote_ = midi + 1;
  tilted_ = true;
}

// Another note under the fingers (note_, from `from`): what the ear gathers is this one's own: the flattement's sums,
// the shading kept by note and loudness (velDynTarget_).
void Player::earToNote(int from) {
  flattHi_ = flattLo_ = flattDh_ = flattDl_ = 0;
  flattNh_ = flattNl_ = flattHeard_ = 0;
  if (!shadePitch_) return;
  if (from >= 0 && from < 128) shadeOf_[from][shadeBin_] = float(shadeD_);
  if (note_ >= 0 && note_ < 128) {
    shadeBin_ = std::clamp(int(std::lround((velDynTarget_ / std::max(kVelDyn_, 1e-3) + 1) * 2)), 0, 4);
    shadeD_ = shadeOf_[note_][shadeBin_];
  }
}

void Player::noteOff(int midi) {
  if (midi < 0 || midi > 127) return;
  liftKey(midi);
  keyClock_ = 0;
  lastKey_ = midi;
  if (trill_) {  // the trill ends when neither of its notes is held
    const int lo = trill_->lo + inst_.transpose, hi = trill_->hi + inst_.transpose;
    if (!held_[lo] && !held_[hi]) {
      // (its upper note sounding on, under the pedal or dying away: still the lower note's fingering with the trill key,
      // and its lips; over with the next note)
      if (note_ == hi && midi == hi && blowing_ && stackTop_ == 0) trillOver_ = true;
      else trill_ = nullptr, trillBase_ = -1;
    }
  }
  if (runTarget_ >= 0 && midi == runTarget_) {  // (let go during its run)
    if (stackTop_ == 0 && hold_) return;  // (the pedal holds it: the run goes on to it)
    runTarget_ = -1;
    midi = note_;  // (the run ends on the pipe it reached: the note is that one's, not a bend from it to the target)
  }
  if (midi != note_) return;
  if (stackTop_ > 0) {  // fall back to the last held key, slurred
    if (played(stack_[stackTop_ - 1])->harmonic > played(note_)->harmonic && !trill_) regKick_ = slurKick(stack_[stackTop_ - 1]);
    const int from = note_;
    note_ = stack_[stackTop_ - 1];
    earToNote(from);
    ownPipe(note_);
    rollStage_ = 0;  // (a whistle's roll was the note's let go)
    keyVel_ = 64;  // lifting fingers: the springs do most of the work
    applyNote(kSlur);
  } else if (!hold_) {
    // (a tin whistle: the air on for 40 ms more, in case the note comes again: a cut)
    static const bool kCuts = knob("PJ_WHISTLE_CUTS", 1) > 0, kAtari = knob("PJ_SHAKU_ATARI", 1) > 0;
    if (((kCuts && whistle_) || (kAtari && shaku_)) && !pipes_) {
      cutWait_ = 0.04;
      cutOff_ = false;
      return;
    }
    blowing_ = false;  // stop blowing; the fingering stays
    sinceOff_ = 0;
    released();
  }
}

// Each player its own draws (s: the voice or seat) and, but for the first, its own ways: the vibrato's rate and depth,
// the flutter, the pan flute's threes.
void Player::seed(unsigned s) {
  rng_.reseed(streamSeed(Stream::kFlutePlayer, s));
  aimSeed_ = s;
  vib_.seed(s);
  tkk_ = knob("PJ_PAN_TKK", 0) > 0;
  bendRng_.reseed(familySeed(3 * 256 + s, Stream::kFluteBend, s));
  cutRng_.reseed(familySeed(4 * 256 + s, Stream::kFluteCut, s));  // (each player its own; the first as before)
  if (s == 0) return;  // the default player keeps its sequence (tests, golden files)
  for (int i = 0; i < 4; ++i) urand();
  // Players differ: vibrato rate +-8 %, depth +-15 %, flutter 23..31 Hz, all
  // starting at a random point of their cycles.
  ownWays();
  tkk_ = knob("PJ_PAN_TKK", -1) >= 0 ? knob("PJ_PAN_TKK", -1) > 0 : Rng(familySeed(2 * 256 + s, Stream::kPanFluteTkk, s)).next() % 3 == 0;
}

// How much of its opening the tongue leaves in a semi-slur: measured by the jet it feeds, so the brush is
// the same touch on a piccolo and a bass recorder (the tongue's own opening is ~9 x a flute's jet; the
// pressure behind the jet falls by 1 / (1 + (jet / opening)^2): PJ_SEMI_FLOOR, x the jet's area).
double Player::semiFloor() const {
  const Embouchure& e = flute_.embouchure();
  const bool duct = flute_.duct();  // (its jet is the windway's)
  const double jet = 0.8 * (duct ? inst_.design->jet.h * inst_.design->jet.width : e.lipH * e.lipWidth);
  return std::clamp(kSemiFloor_ * jet / 50e-6, 0.01, 0.6);
}

// The touch in a line, by the note: a low note's air column rings on longer and needs a longer touch to be
// heard, (x (440 / f)^0.4); a quick note has no room for it (at most an eighth of it, whatever the touch, base s long:
// until 2026-12-20 reckoned by the semi-slur's, and a tongued join took up to a fifth).
double Player::touchScale(double base) const {
  const double s = std::clamp(fastPow(440.0 / noteFrequency(std::max(note_, 0)), 0.4), 0.5, 2.0);
  return joinLen_ > 0 ? std::min(s, 0.125 * joinLen_ / std::max(1e-3, base)) : s;
}

// How hard to kick an upward register slur: with little air the jet needs a
// firm push, with a lot of air a full kick overblows past the note (piccolo D7).
double Player::slurKick(int to) {
  const double dyn = dyn_ + breathCtl_ + velDyn_;
  // Up into a vented fingering (the C# hole open as a vent: D5, D#5, D6 and
  // most of the third octave) the player pushes harder and moves the lips
  // closer, at any dynamics: with the dispersive jet, G5 -> D6 stayed on the
  // vented fingering's second mode with the octave slurs' kick.
  // A short, strong kick (40 ms): a long one overshot the pitch by 60 cents.
  const char* h = played(to)->holes;
  if (!inst_.design && h[2] == 'o' && h[3] == 'x') {
    kickT_ = kVentKickT_;
    // (soft, harder still: x(1 + 0.5 (0.5 - dyn)), PJ_VENTKICKSOFT (2 moved the alto flute; 1 swung it 3 c); G5 -> D6 at 0.2 stayed on the
    // fingering's lower mode, 860 Hz, with the plain kick. Loud as before, kVentKickDyn_ 0.)
    static const double kSoft = knob("PJ_VENTKICKSOFT", 0.5);
    return kSlurKick_ * std::clamp(1 + kVentKickDyn_ * (0.5 - dyn) + kSoft * std::max(0.0, 0.5 - dyn), 0.5, 1.5);
  }
  kickT_ = kKickT_;
  return std::clamp(1 + kKickDyn_ * (0.5 - dyn), 0.5, 1.5);
}

void Player::setHold(bool h) {
  // (a whistle's note let go just before the pedal came, its breath still on for a cut: let go, not held by it)
  if (h && !hold_ && cutWait_ > 0 && stackTop_ == 0) cutOff_ = true;
  hold_ = h;
  if (!h && stackTop_ == 0 && blowing_) {
    blowing_ = false;
    sinceOff_ = 0;
    rollStage_ = 0;
    const double waited = cutWait_ > 0 && !shaku_ ? 0.04 - cutWait_ : 0;
    cutWait_ = 0;  // (not let go a second time at the wait's end)
    released(waited);
  }
}

const char* Player::holesFor(int midi) {
  trillCover_ = 1;
  onTrillKey_ = false;
  if (!trill_) trillTold_ = nullptr;
  if (!trill_ || midi == trillBase_) {
    // (PJ_FLUTE_HARMONIC=1, OrchestraReview Flute/Clarinet #13: play upper-register flute notes
    // on the low-octave fundamental fingering overblown onto harmonic 2 for veiled orchestral
    // harmonic timbre; 0: normal fingerings bit-for-bit.)
    static const bool kHarm = knob("PJ_FLUTE_HARMONIC", 0) > 0;
    if (kHarm && inst_.kind == Kind::kFlute && !pipes_ && midi - 12 >= inst_.lo + inst_.transpose && info(midi - 12))
      return played(midi - 12)->holes;
    return played(midi)->holes;
  }
  onTrillKey_ = true;
  trillClock_ = 0;
  heldTold_ = false;
  lastCross_ = -1;
  // The upper note: the lower note's fingering with the trill key(s) open.
  // Key 1 = the D trill key (hole 2), key 2 = the D# trill key (hole 1).
  std::strncpy(trillHoles_, played(trillBase_)->holes, kHoles);
  for (const char* k = trill_->keys; *k; ++k) trillHoles_[*k == '1' ? 1 : 0] = 'o';
  trillCover_ = fastPow(trill_->cover, kTrillCover_);
  if (trillTold_ != trill_) say(stderr, "%s (player %u) %.3f s: %s\n", inst_.name, aimSeed_, now_, trill_->name);
  trillTold_ = trill_;
  return trillHoles_;
}

void Player::applyNote(Attack a) {
  // Key velocity = finger speed: 64 moves a key in 10 ms, 127 in 5 ms, 1 in 20 ms;
  // a faster finger lands the pad harder (a louder key click).
  flute_.selectPipe(pipes_ && pipeNote_ >= 0 ? pipeNote_ : note_);
  flute_.setGlide(takeHoleGlide());
  const char* holes = holesFor(note_);
  // (PJ_HOLES: any fingering, for experiments. Read once, held to the fingerings' letters and to this instrument's
  // count of them, as the reed player's is: anything else is said and not played)
  static const std::string kOv = [] {
    const char* e = std::getenv("PJ_HOLES");
    std::string h = e ? e : "";
    if (h.find_first_not_of("oxh123456789") != std::string::npos) {
      std::fprintf(stderr, "PJ_HOLES=%s: not a fingering (o, x, h, 1 .. 9 for each hole): ignored\n", h.c_str());
      h.clear();
    }
    return h;
  }();
  ownHoles_ = false;  // (PJ_HOLES played: no cut or roll then, which are made from the table's fingering)
  if (!kOv.empty()) {
    // (the Boehm flute's are written with 16 letters, the B foot's key, the 17th, open where left out)
    const size_t n = inst_.design ? size_t(inst_.design->nHoles) : size_t(kHoles);
    // (said once an instrument, taken or not, not for every note of a file)
    static std::mutex m;
    static std::set<std::string> told;
    bool first;
    {
      std::lock_guard<std::mutex> l(m);
      first = told.insert(inst_.name).second;
    }
    if (n > 0 && (kOv.size() == n || (!inst_.design && kOv.size() + 1 == n))) holes = kOv.c_str(), ownHoles_ = true;
    if (first && ownHoles_) std::fprintf(stderr, "PJ_HOLES=%s: %s plays every note so\n", kOv.c_str(), inst_.name);
    else if (first)
      std::fprintf(stderr, "PJ_HOLES=%s: %zu holes, %s has %zu: not used\n", kOv.c_str(), kOv.size(), inst_.name, n);
  }
  const double fingerSpeed = std::exp2((keyVel_ - 64) / 63.0) * (practised_ ? gesture_.fingers : 1);
  leadLeft_ = 0;
  tongueFloor_ = 0;
  if (practised_) {
    slurAir_ = gesture_.air;
    slurLip_ = gesture_.lip;
    slurDip_ = gesture_.dip;
    slurAirT_ = std::max(1e-3f, gesture_.airT);
    slurLipT_ = std::max(1e-3f, gesture_.lipT);
    slurDipT_ = std::max(1e-3f, gesture_.dipT);
    sinceSlur_ = 0;
    if (gesture_.tongue > 0) tongueFloor_ = std::clamp(double(gesture_.floor), 0.0, 1.0);
  }
  if (practised_ && gesture_.lead > 0) {  // the lips and the air first: the fingers follow
    leadLeft_ = gesture_.lead;
    leadHoles_ = holes;
    leadSpeed_ = fingerSpeed;
  } else {
    flute_.setHoles(holes, fingerSpeed);
  }
  const bool soft = practised_ && gesture_.tongue > 0;
  practised_ = false;
  // (An ocarina's tongued note rises into its breath: the less, the quicker the notes follow, 0.14 s apart and under,
  // and the higher the note: the top ones speak only on their full breath. A note joined on a held breath has a push
  // instead, the more the higher, over in ~0.03 s, before the note is heard: without it the top notes drop out there.)
  const double ocarinaUp = std::clamp(double(note_ - inst_.lo) / std::max(1, inst_.hi - inst_.lo), 0.0, 1.0);
  ocarinaRise_ = a != kSlur && !blowing_ ? kOcarinaRise_ * (1 - ocarinaUp * ocarinaUp) * std::clamp((noteClock_ - 0.04) / 0.1, 0.0, 1.0) : 0;
  ocarinaPush_ = blowing_ ? kOcarinaPush_ * ocarinaUp : 0;
  blowing_ = true;
  noteClock_ = 0;
  // A new note: the lips start from its calibrated place; the ear takes over.
  // (An ocarina's breath is its pitch: louder is sharper. A practised player knows by how much, and starts each note on
  // the breath that is in tune at its loudness; found by ear only, every loud note began 50-90 c sharp, and a quick one
  // was over before the ear had it. PJ_OCARINA_SURE: the share known, 0: found by ear, as before 2026-12-31.)
  if (!gliding()) earCorr_ = ear_ && ocarinaSure_ > 0 ? -ocarinaSure_ * kDuctDynP_ * (std::clamp(dyn_ + breathCtl_ + velDynTarget_, 0.0, 1.0) - 0.5) : 0;
  earClock_ = 0;
  heardAge_ = 1e9;  // (nothing heard of this note yet)
  if (!onTrillKey_) lastCross_ = -1;
  switch (a) {
    case kSlur: return;
    case kBreath:  // "h": no tongue; the glottis opens from a slit over ~40 ms
      tongueClosed_ = 0;
      tongueRelease_ = 0.001;
      lungAttack_ = 0.005;
      glottisClock_ = 0;
      break;
    case kDu:  // soft tongue: short seal, gentle release (a practised slur's "d": its own length)
      tongueClosed_ = soft ? gesture_.tongue : joinTongue_ && !pipes_ ? kJoinTongue_ * touchScale(kJoinTongue_) : 0.002;
      tongueRelease_ = 0.008;
      lungAttack_ = 0.005;
      break;
    case kLu:  // the tip flicked against the ridge: the air barely broken
      tongueClosed_ = 0.0008;
      tongueRelease_ = 0.006;
      lungAttack_ = 0.005;
      tongueFloor_ = 0.35;
      if (!pipes_) {  // (a fingered flute's: the tongue's brush long enough for the fingers to change under it)
        tongueClosed_ = (semi_ ? kSemiClosed_ : 0.004) * touchScale(semi_ ? kSemiClosed_ : 0.004);
        tongueRelease_ = kSemiRelease_;
        tongueFloor_ = semi_ ? semiFloor() : 0.5 * semiFloor();
      }
      break;
    case kGu:  // the back of the tongue against the soft palate, gently: a rounder, later start
      tongueClosed_ = 0.003;
      tongueRelease_ = 0.014;
      lungAttack_ = 0.006;
      break;
    case kKu: {  // ... firmly: the seal further back, its release slower and less sharp than a "t"
      const double v = keyVel_ / 127.0;
      tongueClosed_ = 0.004;
      tongueRelease_ = 0.0036 + 0.02 * (1 - v);
      lungAttack_ = 0.005 * std::exp2((64 - keyVel_) / 40.0);
      break;
    }
    case kTu:
    case kAccent: {  // the tongue seals, the mouth fills, the tongue lets go
      // Soft keys: a slow push and a lazy tongue (16 ms); hard keys: a fast
      // push and a sharp release (2 ms).
      const double v = keyVel_ / 127.0;
      tongueClosed_ = joinTongue_ && !pipes_ ? kJoinTongue_ * touchScale(kJoinTongue_) : 0.004;
      tongueRelease_ = 0.002 + 0.014 * (1 - v);
      lungAttack_ = 0.005 * std::exp2((64 - keyVel_) / 40.0);
      break;
    }
  }
  // Notes that sound only a little above their softest playable breath (the
  // third octave) start slowly: the flutist gives them a firmer start, more
  // air and the lips closer to the edge for a moment (the same kick as an
  // upward register slur).
  // Only near that floor: with more air the note speaks anyway, and a kick on
  // top would overblow it.
  if (a != kSlur) {
    const double dynNow = std::clamp(dyn_ + breathCtl_ + velDyn_, dynLo[note_], 1.0);
    const double needs = std::clamp((dynLo[note_] - 0.15) / 0.3, 0.0, 1.0) *
                         std::clamp(1 - (dynNow - dynLo[note_]) / 0.35, 0.0, 1.0);
    if (kAttackKick_ * needs > regKick_) {
      regKick_ = kAttackKick_ * needs;
      kickT_ = kKickT_;
    }
  }
  // A recorder's tongued (or breathed) start in its first register: a burst of breath at the tongue's
  // opening, then the low steady pressure (Flute::pulseAt), up to 3.9 (soprano), 4.8 (alto), 5.7 (tenor)
  // or 6.9 (bass) times it: each size's best, measured on players the search did not use (the soprano's
  // octave 10 dB up at twice its share). Above the first register it did nothing, or cracked a shaky note.
  // (PJ_RECORDER_PULSE, 1: x this; 0: none)
  if (a != kSlur && a != kLu && !soft && flute_.duct() && std::strcmp(inst_.family, "recorder") == 0) {
    static const double kPulse = knob("PJ_RECORDER_PULSE", 1);
    const bool first = played(note_) && played(note_)->harmonic == 1;
    const double size = std::strcmp(inst_.name, "soprano-recorder") == 0 ? 0.5
                        : std::strcmp(inst_.name, "tenor-recorder") == 0 ? 0.8
                        : std::strcmp(inst_.name, "bass-recorder") == 0  ? 1.0
                                                                         : 0.65;  // (the alto, "recorder")
    if (kPulse > 0 && first) flute_.startPulse(5.9 * size * kPulse, tongueClosed_);
  }
  // A jug's pop (Player::jugKick_): the lower the bottle, the more, none from PJ_JUG_KICKTOP up.
  jugKick_ = 0;
  if (a != kSlur && bottles_ && kJugKick_ > 0) {
    const int en = note_ - inst_.transpose;
    const double w = std::clamp((kJugKickTop_ - en) / 12.0, 0.0, 1.0);
    jugKick_ = kJugKick_ * w;
    jugKickT_ = kJugKickT_ / noteFrequency(en);
  }
  // No two attacks alike: the tongue and the push vary by ~+-15 %.
  tongueRelease_ *= 1 + 0.15 * wander_ * urand();
  lungAttack_ *= 1 + 0.15 * wander_ * urand();
  velAccent_ *= 1 + 0.2 * wander_ * urand();
  tongueClock_ = 0;
  sinceOn_ = 0;
}

// The director's vibrato for the next note (Performer::direct: its depth and speed). A pan
// flutist chooses how to make it (research/panflute.md 5b): mostly the diaphragm, the hand
// rocking the instrument for a note the director leans on (a deeper cue: more of the hand, as a
// nai player's singing vibrato), the throat for a quicker, urgent one (a faster cue); high notes
// take less of the hand (a small rim: a little rocking bends them far).
void Player::direct(const Cue& c) {
  Performer::direct(c);
  joinCue_ = int(std::lround(c.v[kCueJoin]));
  joinLen_ = c.v[kCueOwnLen];
  // The shakuhachi's vibrato is the head's (Vibrato.md, "Pipes": the chin moving, pitch and tone going flat and
  // back, slow and wide): the edge covered more and less, as the pan flute's hand rocking it, most of it the
  // head's (PJ_SHAKU_HEAD, 0.6; more on a note the director leans on), a little of the breath with it.
  if (shaku_) {
    static const double kHead = knob("PJ_SHAKU_HEAD", 0.6);
    const double deep = std::clamp(double(c.v[kCueVibDepth]) - 0.8, -0.8, 0.7);
    vibHand_ = std::clamp(kHead * (1 + 0.5 * deep) * (1 + 0.2 * wander_ * urand()), 0.0, 0.85);
    vibThroat_ = 0;
  }
  // The recorder's flattement (Hotteterre 1707; Quantz 1752): in a Baroque reading the finger vibrato is an ornament
  // of the long notes the director gives a vibrato (phrase peaks, cadences, tender lines: its placement), the breath
  // held steady under it (a breath vibrato pushes a recorder sharp). The melody's only: a consort's inner voices keep
  // a pure tone, their pitches would blur the chords (PJ_REC_FLATT: its share; 0 off; PJ_REC_FLATT_ALL 1: any part).
  // The folk flutes' share (PJ_FOLK_FLATT, 0.5): the whistle's edge-shading on a slow air's long notes, the ocarina's
  // finger hovering over a sub-hole, with their breath vibrato, the two at one rate (the finger's flat against the
  // breath's sharp: the pitch's centre held).
  if (flattBy_ == 1) {
    static const double kFlatt = knob("PJ_REC_FLATT", 1), kAll = knob("PJ_REC_FLATT_ALL", 0);
    flatt_ = int(std::lround(c.v[kCueEra])) == 1 && (c.v[kCueMelody] > 0.5f || kAll > 0) ? std::clamp(kFlatt, 0.0, 1.0) : 0.0;
  } else if (flattBy_ == 2) {
    static const double kFolk = knob("PJ_FOLK_FLATT", 0.5);
    flatt_ = std::clamp(kFolk, 0.0, 1.0);
  }
  flattPeak_ = c.v[kCueSwell] > 0 && c.v[kCueSwellPeak] > 0 ? std::clamp(double(c.v[kCueSwellPeak]), 0.2, 0.8) : 0.55;
  flattClimax_ = c.v[kCueClimax] > 0.5f ? 1 : 0;
  static const bool kFluteDouble = knob("PJ_FLUTE_DOUBLE", 1) > 0;
  if (pipes_ || (kFluteDouble && inst_.kind == Kind::kFlute && !shaku_))
    tongueCue_ = int(std::lround(c.v[kCueTongue]));
  if (!pipes_) return;
  endSoft_ = c.v[kCuePhraseEnd] > 0.5f && c.v[kCuePhraseEnd] < 1.5f;  // (the piece's own end: as written)
  vibDepth_ *= kPanVib_;
  const double deep = std::clamp(double(c.v[kCueVibDepth]) - 0.8, -0.8, 0.7);
  const double quick = std::clamp((double(c.v[kCueVibRate]) - 1) / 0.06, 0.0, 1.0);
  vibHand_ = std::clamp(kPanHand_ * (1 + 1.2 * deep) * (1 + 0.3 * wander_ * urand()), 0.0, 0.7);
  vibThroat_ = std::clamp(kVibThroat_ + 0.1 + 0.3 * quick, 0.0, 0.6);
  if (vibHand_ + vibThroat_ > 0.9) vibHand_ = 0.9 - vibThroat_;
  // The long note's own shape, where the cue has none (src/longnote.h, research/panflute.md 7c).
  own_ = longShape(c, kPanExp_, kPanCresc_, kPanDecr_, kPanLong_, endSoft_, wander_ * urand());
  ownFresh_ = true;
  ownSink_ = 0;
}

double Player::bendCents() const {
  if (knob("PJ_FLUTE_BEND", 1) <= 0) return 0;
  return bendUnit();
}

// The wheel's reach in cents a unit, the one place it is written: what a file's bend is scaled by (bendCents) and what
// the ear aims at (bendAim).
double Player::bendUnit() const { return shaku_ ? 150 : pipes_ ? 80 : 50; }  // (the shakuhachi's down, the meri's reach; up the lips give less: shakuBend)

double Player::bendAim() const {
  static const bool kOn = knob("PJ_FLUTE_BEND", 1) > 0, kShakuOld = knob("PJ_SHAKU_BENDK", 33) <= 0;
  if (!kOn) return 0;
  if (shaku_) return kShakuOld ? (roll_ < 0 ? bendUnit() : 60.0) * roll_ : shakuBend();
  return bendUnit() * roll_;
}

// The shakuhachi's bend, in cents: the wheel's 150 a unit, down to 150 (meri: the chin down, the jet longer and the
// rim covered, the note darker and softer, 10 dB at a semitone) and up to 40 (kari: past it the note collapses, 10 dB
// down at +45 c and 20 at +55, its octave taking over). Until 2026-12-20 the lips were turned a fourth as far and the
// ear asked for 60 c a unit upward, against a wheel scaled by 150: a file's +-50 c came out as +18 and -28.
// PJ_SHAKU_BENDK: the cents one unit of the lips' turn gives (33, measured D4 .. D6; 0: as before).
double Player::shakuBend() const { return std::clamp(bendUnit() * roll_, -bendUnit(), 40.0); }

// The long note's own shape now (Player::direct, src/longnote.h), followed in ~60 ms: a breath, not a step.
void Player::shapeOwn(double dt) {
  const double to = own_.on && note_ >= 0 && blowing_ ? longShapeAt(own_, noteClock_, dt, vib_.env(), ownSink_) : 0.0;
  ownDyn_ += (1 - std::exp(-dt / 0.06)) * (to - ownDyn_);
}

void Player::windNow(WindFrame* f) const {
  WindPlayer::windNow(f);
  const Embouchure& e = flute_.embouchure();
  f->lung = float(e.lung);  // (the vibrato in it)
  f->tongue = float(e.tongue);
  if (flute_.aimed()) f->moves = true, f->down = float(aimSet_[0]), f->side = float(aimSet_[1]);
}

// How the instrument is held into the room (Tube::setPose, src/heldaim.h): the shakuhachi lifted
// and lowered only (its blowing is delicate), the recorder circling freely as an oboe does, the
// flute held across and swayed with the body.
void Player::aim(double dt) {
  if (!aimKind_) {
    aimKind_ = true;
    const bool across = inst_.kind == Kind::kFlute;
    const HeldAim::Kind k = std::strcmp(inst_.name, "shakuhachi") == 0 ? HeldAim::kUpDown : across ? HeldAim::kTransverse : HeldAim::kFree;
    held_aim_.setKind(k, familySeed(11 * 256 + aimSeed_, Stream::kFluteAim, aimSeed_));
    if (inst_.kind == Kind::kDuct) held_aim_.setCircle(std::min(1.0, 1 / (inst_.emb * inst_.emb)));  // (a tenor, a bass recorder)
    flute_.setTransverse(across);
    piccAim_ = std::strcmp(inst_.name, "piccolo") == 0;
  }
  // The piccolo's notes towards a register's end, F#6 .. C#7 and F#7 .. A#7: calibrated where the embouchure's and the holes'
  // sounds half cancel (a point 1 m ahead), which a room fills in, so its openings gave them up to 4 dB over the rest.
  // Measured held, every key, the mean of six rooms (se 0.3 .. 1 dB), smoothed over the keys (dB; 2026-12-23).
  static const bool kPiccTrim = knob("PJ_PICC_AIMTRIM", 1) > 0;
  if (piccAim_ && kPiccTrim && note_ >= 0) {
    static constexpr float kOver[] = {0.8f, 1.1f, 1.5f, 2.1f, 2.4f, 2.6f, 3.2f, 3.3f, 0, 0, 0, 0, 1.0f, 0.8f, 1.0f, 2.8f, 3.3f};  // (90 .. 106)
    const int i = note_ - 90;
    flute_.setAimTrim(i >= 0 && i < int(sizeof kOver / sizeof *kOver) ? std::pow(10.0, -kOver[i] / 20) : 1.0);
  }
  aimSince_ += dt;
  if (aimNew_) {
    aimNew_ = false;
    held_aim_.newPhrase();
  }
  const bool on = note_ >= 0 && blowing_;
  const double loud = std::clamp(dyn_ + breathCtl_ + velDyn_, 0.0, 1.0);
  // (a recorder's register is its own compass's: four sizes of one instrument)
  const int low = inst_.kind == Kind::kDuct && inst_.design ? inst_.lo + inst_.transpose + 4 : 69;
  const double high = std::clamp((note_ - low) / 17.0, 0.0, 1.0);
  const double accent = cued_ ? std::max(0.0, double(cue_.v[kCueAccent])) : 0.0;
  double down = 0, side = 0, turn = 0;
  held_aim_.step(dt, on, loud, high, accent, aimEnd_, aimSince_, sinceOff_, &down, &side, &turn);
  // (the room hears a new pose once it has moved by a millimetre at the foot)
  if (std::fabs(down - aimSet_[0]) + std::fabs(side - aimSet_[1]) > 0.002) {
    aimSet_[0] = down;
    aimSet_[1] = side;
    flute_.setPose(down, side, turn);
  }
}

void Player::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double bdt = m / fs_;
    keyClock_ += bdt;
    tick(bdt);
    if (flute_.aimed()) aim(bdt);
    {  // (a phrase's last note: the softer, airier breath grows in over ~0.15 s, goes in 50 ms)
      // (not on the top pipes, C#7 and up from G#6: there the jet barely holds as it is)
      const double t = endSoft_ && note_ >= 0 ? std::clamp((96 - note_) / 4.0, 0.0, 1.0) : 0.0;
      endAir_ += (1 - std::exp(-bdt / (t > endAir_ ? 0.15 : 0.05))) * (t - endAir_);
    }
    {  // (a bend: the lip moves over the rim in ~50 ms)
      const double to = pipes_ && note_ >= 0 && pipeNote_ >= 0 ? pipeNote_ - note_ : 0;
      bend_ += (1 - std::exp(-bdt / 0.05)) * (to - bend_);
    }
    if (pipes_) shapeOwn(bdt);
    sinceSlur_ += bdt;
    if (runTarget_ >= 0 && (runNext_ -= bdt) <= 0) {  // (the run: the next pipe, or the note itself)
      if (note_ >= 0 && (held_[runTarget_] || hold_)) {
        const bool last = runAt_ >= runN_;
        note_ = last ? runTarget_ : runNotes_[runAt_++];
        ownPipe(note_);
        runNext_ = runStep_;
        if (last) runTarget_ = -1;
        applyNote(kSlur);
      } else {
        runTarget_ = -1;
      }
    }
    if (cutWait_ > 0 && (cutWait_ -= bdt) <= 0) {  // (no note came: the breath stops as it would have)
      cutWait_ = 0;
      if (stackTop_ == 0 && (!hold_ || cutOff_)) {
        blowing_ = false;
        sinceOff_ = 0;
        released(shaku_ ? 0 : 0.04);  // (the wait, noteOff's: a staccato is one by its key. The shakuhachi's ends with the breath)
      }
    }
    if (leadLeft_ > 0 && (leadLeft_ -= bdt) <= 0) flute_.setHoles(leadHoles_, leadSpeed_);
    if (rollStage_ > 0 && blowing_ && note_ >= 0 && rollBaseHoles_) {
      if ((rollAt_ -= bdt) <= 0) {
        if (rollStage_ == 1) {
          flute_.setHoles(rollCutHoles_, 2.0);
          leadHoles_ = rollBaseHoles_;
          leadSpeed_ = 2.0;
          leadLeft_ = 0.022;
          rollAt_ = rollStep_;
          rollStage_ = 2;
        } else {
          flute_.setHoles(rollTapHoles_, 2.0);
          leadHoles_ = rollBaseHoles_;
          leadSpeed_ = 2.0;
          leadLeft_ = 0.022;
          rollStage_ = 0;
        }
      }
    } else if (!blowing_) {
      rollStage_ = 0;
    }
    if (gliding()) glideEar();
    double lipTarget = trillCover_;
    const bool trillEar = onTrillKey_ && trill_;
    if (!trillEar && (ear_ || (flattBy_ && flatt_ > 0) || shadePitch_) && note_ >= 0) {  // (the flattement's and the shading's own listening too)
      earClock_ += bdt;
      lipTarget *= std::exp(earCorr_);
    }
    if (trillEar) {
      trillClock_ += bdt;
      lipTarget *= std::exp(trillCorr_[trill_ - kTrills]);
      if (!heldTold_ && trillClock_ > kTrillHeld_) {  // held on the key: say how the lips sit
        heldTold_ = true;
        say(stderr, "%s (player %u) %.3f s: %s: held, lips %+.0f c\n", inst_.name, aimSeed_, now_, trill_->name,
                     116 * trillCorr_[trill_ - kTrills]);
      }
    }
    trillLip_ += (1 - std::exp(-bdt / 0.002)) * (lipTarget - trillLip_);
    Embouchure e = flute_.embouchure();
    double lungTarget = 0;
    // (a jug's pop, Player::jugKick_: the breath's factor now, from the tongue's opening; dying on
    // through a release, as the breath does: cut there, the jet's step clicked, a 0.1 s C2 at 0.72)
    const double jugK = jugKick_ > 0 ? 1 + jugKick_ * std::exp(-std::max(0.0, sinceOn_ - tongueClosed_) / jugKickT_) : 1;
    if (note_ >= 0) {
      // Breath and jet length follow the sounding pitch (Fletcher's rules keep the
      // jet's travel time a fixed share of the period on any flute); the lips and
      // the embouchure hole are the instrument's size, set by the written pitch.
      // The calibrated lips, jet and breath: the note's own, or on a third-octave
      // trill key the lower note's (the flutist keeps that embouchure; with the
      // upper note's own the flute's D6-Eb6 fell an octave).
      // (A bend: the pipe at the lips, its own calibration.)
      const int en = pipes_ && pipeNote_ >= 0 && pipeNote_ != note_ ? pipeNote_
                     : onTrillKey_ && trill_ && trill_->keepLips ? trillBase_ : note_;
      // (A glide: the pitch the fingers pass.)
      const double f = glideFrequency();
      const double fw = f * std::exp2(-inst_.transpose / 12.0);
      // (A pan flute's bass pipes, wider than the nai's 15 mm, and a bottle's wide neck: a bigger,
      // looser embouchure, the lips and the uncovered rim x (rim / 15 mm)^PJ_PIPELIPS (0.7), as a toyo player's.)
      double ke = inst_.emb;
      if (inst_.design && inst_.design->pipes) {
        const Design& d = *inst_.design;
        for (int k = 0; k < d.nPipes; ++k)
          if (d.pipes[k].midi == en - inst_.transpose) {  // (a bottle: its neck is the rim)
            const double rim = d.pipes[k].neck > 0 ? d.pipes[k].neckD : d.pipes[k].d;
            if (rim > 15) ke *= fastPow(rim / 15, kPipeLips_);
          }
      }
      // Dynamics: knob + breath controls + key velocity, never below the softest
      // the note holds its register at (learned by calibration).
      // (a bend's air goes down into the pipe: at a semitone barely changed, at two darker,
      // airier and weaker)
      const double dyn = std::clamp(dyn_ + breathCtl_ + velDyn_ + ownDyn_ - kPanEndDyn_ * endAir_ - 0.03 * bend_ * bend_, dynLo[en], std::max(dynLo[en], dynHi[en]));
      double air = air_ + kPanEndAir_ * endAir_ + 0.03 * bend_ * bend_;
      static const double kSikuAir = knob("PJ_SIKU_AIR", 0.35);  // (a siku's breathy tone: the lips looser, the jet unfocused: its hiss +3.5 dB)
      if (siku_) air += kSikuAir;
      // The shakuhachi's muraiki: forte is more wind, not a purer tone (honkyoku lives on the breath): over mezzo
      // forte the lips open wider and less focused, the jet's rush grows with it, and a strong attack rushes in
      // with a burst of it (PJ_SHAKU_MURAIKI: the wind's growth, dB from mf to the top, 18; 0: as the concert flute,
      // the velocity's breath noise below off too).
      double mura = 0;
      if (shaku_) {
        static const double kMura = knob("PJ_SHAKU_MURAIKI", 18);
        // (by the force the player means, not the note's calibrated range: Ro's narrow range held it at mezzo forte)
        const double u = std::clamp((dyn_ + breathCtl_ + velDyn_ - 0.45) / 0.5, 0.0, 1.0);
        mura = kMura * u * std::sqrt(u) * (1 + 0.8 * std::exp(-sinceOn_ / 0.09));
        air += 0.25 * kMura / 12 * u;
      }
      // Fletcher 1975: p ~ 0.8 f Pa, lip to edge l ~ 1.8 + 100 / sqrt(f) mm, of
      // which the first 1.8 mm is where the jet forms; the jet's convective length
      // is the rest, which makes W f / Uj ~ 0.087 for every note.
      e.jetLen = 100 / std::sqrt(f) * 1e-3 * kW_ * jetTrim[en] * (1 - kKickW_ * regKick_);
      // (a jug's pop: the lips drawn back with the firmer breath, x its factor^PJ_JUG_KICKW; at 0.5 the
      // jet's travel time would be kept, but the faster jet also sharpens the jug: 0.67 keeps it in tune.
      // The lips move over PJ_JUG_KICKWTAU (10 ms): stepped at the next note's start, from one pop's
      // tail to the next one's, the jet's length jumped and the tongue's opening clicked, 4 kHz up
      // peaking at -15 dBFS in a line of quarter-second jugs, 15-20 dB over the line without the pop)
      if (jugKick_ > 0 || jugW_ != 1) {
        jugW_ += (1 - std::exp(-bdt / kJugKickWTau_)) * (fastPow(jugK, kJugKickW_) - jugW_);
        if (jugKick_ == 0 && std::fabs(jugW_ - 1) < 1e-6) jugW_ = 1;
        e.jetLen *= jugW_;
      }
      // (softer than mezzo-forte, where the calibration found the note needs it: the lips come forward
      // as the breath falls, the jet's length x (the breath's pressure / mezzo-forte's)^(jetSoft / 2),
      // at 1 its travel time kept: a soft high note held in its register)
      if (jetSoftTrim[en] > 0 && dyn < 0.5) e.jetLen *= std::exp(jetSoftTrim[en] * 0.5 * kDynP_ * (dyn - 0.5));
      // (a phrase's end on a lower breath: the lips come forward with it, the jet's travel time kept)
      if (endAir_ > 0) e.jetLen *= std::sqrt(std::max(0.2, 1 - kPanEndP_ * endAir_));
      // (a pipe bent or tilted down: the lips roll in with the pipe and the jet runs a little longer, the breath a
      // little lower, x exp(PJ_PAN_TILTJET 0.15 / PJ_PAN_TILTBREATH -0.15 a semitone): measured on a doina's Eb4 and
      // F#4 (2026-12-13), with the cover alone a tilted note fell 12 dB and brightened (its fundamental lost);
      // with these 4-5 dB under its own pipe, in tune, the tone as dark (larger: the pipe jumps register). With the
      // second cut of PJ_NAI_TILT_COLOR below, as it plays (2026-12-20): about 6 dB under, Eb4, F#4 and Bb4 within 1.3 c)
      static const double kTiltJet = knob("PJ_PAN_TILTJET", 0.15), kTiltBreath = knob("PJ_PAN_TILTBREATH", -0.15);
      if (pipes_ && bend_ > 0) e.jetLen *= std::exp(kTiltJet * bend_);
      // (a practised slur's lips, the flutist's way into another register: not harder blowing but
      // the jet's shape. Going up the lips come forward (a shorter jet, it reaches the edge
      // sooner), the opening narrows (a thinner, faster jet for the same breath, and quieter) and
      // the air is aimed deeper into the hole; coming down the reverse. geo in log units, signed
      // with the slur: leading, then settling from the other side. The opening by
      // PJ_SLURGEO_H of it (0.5), the aim by PJ_SLURGEO_Y (1).)
      double geo = 0;
      if (sinceSlur_ < 2) {
        const double el = std::exp(-sinceSlur_ / slurLipT_);
        geo = slurDir_ * (slurLip_ * el - slurDip_ * (std::exp(-sinceSlur_ / slurDipT_) - el));
        e.jetLen *= std::exp(-geo);
      }
      // Coltman: uncovered width 6 mm at C4 .. 3.5 mm at A6; the calibration
      // trims it per note; rolling the flute (pitch bend) covers more or less.
      // (a bend: the pipe's own width, the lip's cover on top)
      const double fp = en == pipeNote_ && pipes_ ? fw * std::exp2((pipeNote_ - note_) / 12.0) : fw;
      const double t = std::clamp(std::log(fp / 261.6) / std::log(1760 / 261.6), 0.0, 1.2);
      // The lips follow the dynamics: coverage learned soft, mezzo-forte and loud.
      const double ct = coverAt(en, dyn) * glideCover(en, dyn);
      static const bool kFluteBend = knob("PJ_FLUTE_BEND", 1) > 0;
      static const double kShakuBendK = knob("PJ_SHAKU_BENDK", 33);
      // (the chin follows in ~15 ms: a file's wheel comes in steps, up to 1.3 dB each at this reach)
      if (shaku_ && kShakuBendK > 0) shakuTurn_ += (1 - std::exp(-bdt / 0.015)) * (shakuBend() / kShakuBendK - shakuTurn_);
      const bool turns = shaku_ && kFluteBend && kShakuBendK > 0;
      const double turn = turns ? shakuTurn_ : roll_;
      // (the chin still on its way back from a bend when the wheel is at 0: its gain the bend's to the end)
      const double rollK = turns ? 0.50 : (kFluteBend && roll_ != 0) ? (shaku_ ? 0.50 : 0.42) : 0.3;
      e.uncovered = (6.0 - 2.5 * t) * 1e-3 * ke * ct * trillLip_ * std::exp(rollK * turn - kBend_ * bend_);
      // (the airier phrase end sags flat: the lips uncover a little more, by ear)
      // (a small rim bends far: x (261.6 / f)^0.5, at most 0.35; fitted C3..G6)
      if (endAir_ > 0) e.uncovered *= std::exp(std::min(0.35, kPanEndTune_ * std::sqrt(261.6 / fw)) * endAir_ * kPanEndAir_ / 0.3);
      // As the breath dies at a release the jet slows and the note sags flat; the lips follow it
      // out (uncovering more, as on a diminuendo) so the end stays within ~15 c. PJ_FLUTE_RELTUNE:
      // the uncovered width x (held breath / breath now)^this (0.08; 0: the lips stay).
      if (!blowing_ && kRelTune_ > 0 && lungHeld_ > 0 && lung_ > 0)
        e.uncovered *= fastPow(std::clamp(lungHeld_ / lung_, 1.0, 20.0), kRelTune_);
      // The face and lips load the window more as the pitch rises (Dickens
      // 2007, fitted to played flutes: ~ 2.937 ln m - 11.63, x4.5 from C4 to
      // C7); A4 keeps the constant 2 mm. Without it the third octave ran sharp
      // with the window nearly closed.
      {
        const double mw = 69 + 12 * std::log2(fw / 440);
        const double sh = std::max(0.1, (2.937 * std::log(mw) - 11.63) / (2.937 * std::log(69.0) - 11.63));
        // (A transverse flute's: an end-blown rim keeps its load.)
        e.face = inst_.kind == Kind::kFlute ? 1 + kFace_ * (sh - 1) : 1;
      }
      // Louder: more breath and a bigger lip opening (Fletcher: all players open the lips).
      // Fletcher 1975: louder = a thicker and faster jet; the lip opening
      // changes most. Both scale around their mezzo-forte values (dyn 0.5).
      // Airy: a wider, less focused lip opening for the same breath (more
      // flow, turbulence and edge hiss; the jet spreads before the edge).
      const double airy = 1 + 0.5 * (air - 0.35);
      e.lipH = 0.75e-3 * ke * std::exp(kDynH_ * (dyn - 0.5)) * airy * (1 + 0.1 * wander_ * w3b_) *
               (1 - kKickH_ * regKick_) * std::exp(-kGeoH_ * geo);
      // At the release of an overblown note (its second register or higher) the lips close as the
      // breath stops: the jet ends with the air. Left open while the breath fades, the slowing jet
      // falls into the lower register, the note dropping an octave as it dies (no flutist's
      // ending). PJ_FLUTE_LIPCLOSE: their time constant (s; 0: they stay as they were).
      // (Not a pan pipe's, a bottle's: they have no lower register to fall into, and closed on the
      // offset jet they clicked, the slowing jet flapped wholly in and out by the ringing pipe:
      // a jug's C2 +49 dB of highs at the release. Their player only stops the breath.)
      if (!blowing_ && kLipClose_ > 0 && !pipes_ && note_ >= 0 && played(note_) && (kLipCloseAll_ || played(note_)->harmonic > 1))
        e.lipH *= std::exp(-sinceOff_ / kLipClose_);
      e.lipWidth = (7 + 4 * dyn) * 1e-3 * ke * airy;
      e.air = air;
      // Jet offset at the edge: players aim further off-centre on low notes,
      // where the jet swings further (even harmonics need offset ~ swing).
      static const bool kOcarinaCalm = knob("PJ_OCARINA_CALM", 1) > 0;
      const bool isOcarina = std::strcmp(inst_.family, "ocarina") == 0;
      const double wScale = kOcarinaCalm && isOcarina ? 0.35 : 1.0;
      // (a duct's aim and breath are its own, below: PJ_Y0, PJ_Y0EXP, PJ_KICKY, PJ_P and PJ_DYNP do nothing there)
      e.y0 = kY0_ * ke * fastPow(261.6 / fw, kY0Exp_) * brightness_ * 1e-3 * (1 + 0.3 * wander_ * w2b_) *
             (1 - kKickY_ * regKick_) * std::exp(-kGeoY_ * geo);
      // Piccolo middle-octave purity (PJ_PICC_PURE=1, OrchestraReview Flute/Clarinet #9): centre the
      // jet gently on E6..B6 (MIDI 88..95) so E6 keeps a pure fundamental (centroid <= 1.6*f0); 0: prior.
      static const bool kPiccPure = knob("PJ_PICC_PURE", 1) > 0;
      if (kPiccPure && std::strcmp(inst_.name, "piccolo") == 0 && note_ >= 88 && note_ <= 95) e.y0 *= 0.78;
      // Flute low-register H2/H3 balance & full-compass dynamic jet swing (PJ_FLUTE_LOWH3=1,
      // PJ_FLUTE_JET_DYN=1; OrchestraReview Flute/Clarinet #3 & #4): ease low-octave y0 out of the
      // H3 null and scale jet swing monotonically with dynamics across all registers of transverse
      // flutes and piccolo (1.0 at mf, dyn 0.5; 0.90 from dyn 0.12 down; 1.38 at dyn 1) so v100/v115/v127 stay distinct.
      e.agcSwing = 1.0;
      static const bool kLowH3 = knob("PJ_FLUTE_LOWH3", 1) > 0;
      static const bool kJetDyn = knob("PJ_FLUTE_JET_DYN", 1) > 0;
      if (inst_.kind == Kind::kFlute && !pipes_) {
        if (kJetDyn) e.agcSwing = std::clamp(1.0 + 0.26 * (dyn - 0.5) + 0.50 * std::max(0.0, dyn - 0.5), 0.90, 1.40);
        if (kLowH3 && (!std::strcmp(inst_.name, "flute") || !std::strcmp(inst_.name, "flute-c"))) {
          const double lowReg = std::clamp((523.25 - fw) / 261.6, 0.0, 1.0);
          if (lowReg > 0) {
            e.y0 *= 1.0 - 0.28 * lowReg;
            e.agcSwing = std::max(e.agcSwing, 1.0 + lowReg * (0.35 + 0.55 * (dyn - 0.5)));
          }
        }
      }
      // Duct & edge flute breath colour (PJ_DUCT_COLOUR=1, OrchestraReview Saxophones/Flutes #1):
      // velocity/dynamics tilts the upper spectrum (-4.5 dB at pp .. +4.5 dB at ff above 1.4 kHz,
      // exact bypass at mf dyn=0.5) so recorder, whistle, ocarina, shakuhachi and panflute brighten
      // ~1.25-1.4x from v20 to v127 without pulling pitch; 0 restores flat timbre bit-for-bit.
      e.breathColour = 0.0;
      static const bool kDuctCol = knob("PJ_DUCT_COLOUR", 1) > 0;
      if (kDuctCol && (inst_.kind == Kind::kDuct || inst_.kind == Kind::kEndBlown) && !bottles_)
        e.breathColour = std::clamp(2.0 * (dyn - 0.5), -1.0, 1.0);
      // Nai pan-flute chromatic accidental tilt colour (PJ_NAI_TILT_COLOR=1, OrchestraReview
      // Saxophones/Flutes #7): tilted chromatic pipes sound darker than open ones, by this ~2.5 dB
      // softer; with the tilt itself ~6 dB in all.
      static const bool kNaiTilt = knob("PJ_NAI_TILT_COLOR", 1) > 0;
      if (kNaiTilt && pipes_ && !bottles_ && tilted_)
        e.breathColour = std::max(-1.0, e.breathColour - 0.55);
      // Shakuhachi velocity-scaled muraiki breath noise (with any PJ_SHAKU_MURAIKI over 0, OrchestraReview
      // Saxophones/Flutes #6): scales edge/breath hiss x 2.2^(2 (dyn - 0.5)), 0.45 at 0 to 2.2 at 1.
      // On top of the muraiki's own growth (its 18 dB) and the air's: from mf to the top some 27 dB in all.
      // (its share by the knob: at 18 as written here, at 9 half of it in dB)
      static const double kShakuMura = std::max(0.0, knob("PJ_SHAKU_MURAIKI", 18)) / 18;
      const double shakuNoise = (kShakuMura > 0 && shaku_) ? fastPow(2.2, 2.0 * (dyn - 0.5) * kShakuMura) : 1.0;
      e.noise = breath_ * noiseCtl_ * inst_.noise * (0.4 + 1.7 * air) * shakuNoise * (mura > 0 ? fastPow(10.0, mura / 20) : 1.0);
      if (blowing_) lungTarget = 0.8 * f * std::exp(kDynP_ * (dyn - 0.5)) * pressTrim[en] * kP_ * pressScale_ * (1 + kKickP_ * regKick_);
      if (kNaiTilt && pipes_ && !bottles_ && tilted_) lungTarget *= 0.85;
      // (PJ_FLUTE_WHISTLE, OrchestraReview Flute/Clarinet #13: 1 forces contemporary whistle-tone
      // voicing on transverse flutes — low jet speed, centred pure fundamental, gentle air halo;
      // 0: normal flute bit-for-bit.)
      static const bool kWhistle = knob("PJ_FLUTE_WHISTLE", 0) > 0;
      if (kWhistle && inst_.kind == Kind::kFlute && !pipes_) {
        lungTarget *= 0.48;
        e.y0 *= 0.35;
        e.agcSwing = 0.45;
        e.noise *= 1.6;
      }
      if (blowing_ && sinceSlur_ < 2) lungTarget *= std::max(0.1, 1 + slurAir_ * std::exp(-sinceSlur_ / slurAirT_));
      lungTarget *= 1 - kPanEndP_ * endAir_;  // (a phrase's end: a lower breath through the wider lips)
      if (pipes_ && bend_ > 0) lungTarget *= std::exp(kTiltBreath * bend_);
      if (flute_.duct()) {
        // A duct: the windway and the window are fixed; the player has only the
        // breath. It sets the pitch (the calibration's "cover" is the breath
        // here: no lips to tune with) and the loudness, which on a recorder
        // cannot be separated: louder is sharper, as on the real one.
        const JetParams& j = inst_.design->jet;
        const double lo = noteFrequency(inst_.lo), hi = noteFrequency(inst_.hi);
        const double u = std::clamp(std::log(fw / lo) / std::log(hi / lo), 0.0, 1.0);
        const double p0 = j.press * fastPow(j.pressHi / j.press, u);
        e.y0 = j.y0 + 0.1e-3 * (brightness_ - 1) * (1 + 0.3 * wander_ * wScale * w2b_);
        // The top notes: ocarina players tuck the chin (head down) to steady
        // the hard breath and cut the wind noise: half the breath noise in the
        // top sixth of the range.
        e.noise *= 1 - 0.5 * std::clamp((u - 0.83) / 0.17, 0.0, 1.0);
        // The breath tunes by ear on the note (the ear's correction), the
        // roll (pitch bend) blows harder or softer.
        const double ductRollK = (kFluteBend && roll_ != 0) ? 0.50 : 0.4;
        lungTarget = blowing_ ? p0 * coverTrim[en] * glideCover(en, 0.5) * trillLip_ * std::exp(kDuctDynP_ * (dyn - 0.5) + ductRollK * roll_) *
                                    pressScale_ * (1 + 0.5 * kKickP_ * (kOcarinaCalm && isOcarina ? 0.35 : 1.0) * regKick_) *
                                    (sinceSlur_ < 2 ? std::max(0.1, 1 + slurAir_ * std::exp(-sinceSlur_ / slurAirT_)) : 1.0)
                              : 0;
        if (ocarinaRise_ > 0) lungTarget *= 1 - ocarinaRise_ * std::exp(-noteClock_ / 0.035);
        if (ocarinaPush_ > 0) lungTarget *= 1 + ocarinaPush_ * std::exp(-(noteClock_ / 0.025) * (noteClock_ / 0.025));
      }
    }
    regKick_ *= std::exp(-bdt / kickT_);
    {  // wander: two-pole low-passed noise, ~1 Hz (support), ~2 Hz (aim), ~3 Hz (lips)
      wanderOn(bdt);
      wanderAt(w3a_, w3b_, 3.0, bdt);
    }
    followVelocity(bdt);
    // Lungs: fast push (5 ms), slower release (30 ms).
    // (An ocarina's leap down needs far less breath at once: the belly lets go as quickly as it pushes, or the low note
    // is blown with the high one's breath, 100-190 c sharp.)
    const double letGo = release_;
    if (ocarinaSure_ > 0 && blowing_ && noteClock_ < 0.1) release_ = std::min(release_, kOcarinaLetGo_);
    fillLungs(bdt, lungTarget);
    release_ = letGo;
    if (blowing_) lungHeld_ = lung_;  // (the breath the note was held with: its release measured against it)
    // Tongue: closed for 4 ms while the mouth fills, then opens.
    tongueClock_ += bdt;
    sinceOn_ += bdt;
    noteClock_ += bdt;
    sinceOff_ += bdt;
    if (tongueClock_ < tongueClosed_) e.tongue = 0;
    else e.tongue = std::min(1.0, (tongueClock_ - tongueClosed_) / tongueRelease_);
    if (tongueFloor_ > 0 && tongueClock_ < tongueClosed_ + tongueRelease_) e.tongue = std::max(e.tongue, tongueFloor_);
    e.tongue *= tongueStop();  // a staccato note ends with the tongue
    // Flutter tongue: the tongue tip trills against the ridge (~27 Hz).
    // Never a machine: the rate drifts with the player's lips (~3 Hz wander).
    flutterTongue(bdt, 1 + 0.1 * wander_ * w3b_, e.tongue);
    // Vibrato: pressure modulation in the mouth, fading in after 300 ms. A
    // share comes from the lungs (abdomen), the rest from the throat: the
    // glottis is held a little narrowed and pulses (Hwang & Thorpe 2000).
    // Each player's own rotating vibrato (performer.h: Vibrato), its rate
    // drifting a little with the breath support (~1 Hz wander), breathing.
    const double sv = turnVibrato(bdt);  // (with the director's delay, where there is one: src/windplayer.h)
    // (PJ_FLUTE_NAT_VIB, 1: Boehm flutes carry natural breath vibrato on held notes even without
    // a director cue, but not on the calibration's and the measurements' straight tone, setWander(0) (~10 % pressure depth in modern/Romantic playing, ~6 % Classical, ~2 % Baroque/HIP;
    // OrchestraReview Flute #5). Excluded: Baroque flute, recorders, whistles, ocarina, shakuhachi,
    // pan flutes. Respects vibOut() (PJ_VIB_OUT=0) and blooms smoothly via vib_.env(). 0: old.)
    static const double kFluteNatVib = knob("PJ_FLUTE_NAT_VIB", 1.0);
    const bool boehm = inst_.kind == Kind::kFlute && !pipes_ && !flattBy_ && !shaku_;
    // (a cued note's: x the cue's depth up to a plain note's, 0.05, so that a note the director wants straight is, and
    // one it wants little on has little; until 2026-12-20 the same on every note, over most of what the cue asked.
    // PJ_FLUTE_NAT_CUE=0: as then)
    static const bool kNatCue = knob("PJ_FLUTE_NAT_CUE", 1) > 0;
    const double natBase = (pieceEra() == 1 ? 0.02 : pieceEra() == 2 ? 0.06 : 0.10) * (kNatCue && cued_ ? std::clamp(vibDepth_ / 0.05, 0.0, 1.0) : 1.0);
    const double natVib = boehm && kFluteNatVib > 0 && !straight_ ? vibOut() * (kFluteNatVib * natBase) * vib_.depthMul * vib_.env() : 0.0;
    const double vib = std::max(vibratoDepth(), natVib);
    // Accented attack: a short pressure overshoot.
    double accent = 1 + 0.25 * velAccent_ * std::exp(-sinceOn_ / 0.04);
    accent *= jugK;  // (a jug's pop: Player::jugKick_)
    double vt = vibThroat_ * vib, vh = vibHand_ * vib, vl = std::max(0.0, 1 - vibThroat_ - vibHand_) * vib;
    if (flattBy_) {
      // (flattement: the finger shakes toward the first vent, one-sided, the note dipping flat and back; where the
      // fingering has none free (low F, all closed), a light breath pulse instead; over the octave break the rim
      // only, half as near: the second register's vent too sensitive, a full shading would crack it. A Baroque long
      // note: the finger while it is soft, the breath's vibrato joining at its swell's peak (more at the climax),
      // the finger again as it tapers, so that it does not sag flat (PJ_FLATT_MID, the breath's share there).)
      // (PJ_FLATT_POW, the law below: 0 or less, straight; fitted on two notes of the alto recorder, for the others
      // taken over, the ear's nudges closing on the depth)
      static const double kPow = knob("PJ_FLATT_POW", 2.3);
      auto nearOf = [](double d) { return kPow > 0 ? std::pow(d, 1 / kPow) : d; };
      double near = 0;
      if (flatt_ > 0 && note_ >= 0 && flute_.hoverable()) {
        static const double kRim = knob("PJ_REC_FLATT_RIM", 0.5), kMid = knob("PJ_FLATT_MID", 0.45);
        const double rim = played(note_) && played(note_)->harmonic > 1 ? kRim : 1.0;
        double share = flatt_;
        if (flattBy_ == 1) {
          const double x = noteClock_ / std::max(joinLen_, 0.2), u = (x - flattPeak_) / 0.2;
          share *= 1 - std::min(0.9, kMid * (1 + 0.6 * flattClimax_)) * std::exp(-u * u);
        }
        // (the finger's whole reach at half the breath vibrato's usual depth: a Baroque reading's ornamental cue)
        // (a note not yet heard: a cautious reach, 0.4 of the usual (the alto's dips at the whole reach run 29 c on G4
        // to 89 c on Bb4: the first, eased cycle rather under than over, the ear then corrects it))
        if (flattGain_[note_] <= 0) flattGain_[note_] = flattPrior();
        // (the ease-in: a cycle ends at its bottom, sv's minimum, the finger farthest: the step there unheard)
        static const double kEase1 = knob("PJ_FLATT_EASE1", 0.25), kEase2 = knob("PJ_FLATT_EASE2", 0.5);
        // (the cycles end at sv's bottom, where the finger is farthest: each step of the ease taken there, unheard.
        // Counted as the vibrato's own cycles while the finger plays: from its first (the bloom begun), and from -1
        // again wherever it rests: a slurred line's vibrato goes on under notes the finger does not touch. While the
        // finger plays the breath's share eases with it (its own bloom is about one cycle, a jump beside the finger))
        const double dsv = sv - flattSv_;
        flattEnd_ = flattDsv_ < 0 && dsv >= 0 && sv < -0.5;
        if (flattEnd_) {
          const bool plays = vib_.env() > 0.05 && share * flattGain_[note_] > 0.05 && vib > 0.0005;
          flattCycle_ = plays ? std::min(flattCycle_ + 1, 8) : -1;
          flattJudged_ = flattNorm_;  // (the cycle ended: its own share)
        }
        flattSv_ = sv;
        flattDsv_ = dsv;
        static const double kEase3 = knob("PJ_FLATT_EASE3", 1);  // (a test's: the whole cycle's share)
        const double ease = flattCycle_ < 0 ? (vib > 0.0005 ? 0.1 : 0.0) : flattCycle_ == 0 ? kEase1 : flattCycle_ == 1 ? kEase2 : kEase3;
        if (static const bool kDbgE = knob("PJ_FLATT_DEBUG", 0) > 0; kDbgE && flattEnd_)
          std::fprintf(stderr, "flatt bottom: %s seat %u note %d t %.3f cycle %d ease %.2f vib %.4f gain %.2f share %.2f env %.2f\n", inst_.name, aimSeed_, note_, sinceOn_, flattCycle_,
                       ease, vib, note_ >= 0 ? flattGain_[note_] : 0.0, share, vib_.env());
        // (the dip wanted, a share of the whole, d, made by the finger's nearness: measured on the alto's G4 and Bb4
        // (frozen ear, 2026-12-13), the dip grows as nearness^2.3 (0.5: 1/5 of the whole, 0.85: 2/3), so the
        // nearness for d is d^(1 / 2.3): the ease's quarter and half are of the swing heard (5, 10, 20 c), and each
        // dip a rounded swell, not a notch)
        // (the finger has its own ease, so it takes the vibrato's grown depth, not the bloom's: vib / env)
        const double vibFull = vib_.env() > 0.05 ? vib / vib_.env() : 0.0;
        const double d = std::clamp(ease * flattGain_[note_] * share * vibFull / 0.025 * 0.5 * (1 + sv), 0.0, 1.0);
        flattD_ = d;
        flattDpk_ = std::min(1.0, ease * flattGain_[note_] * share * vibFull / 0.025);
        flattNorm_ = flattDpk_ / flattGain_[note_];  // (what the finger was given: its reach ends at 1)
        near = nearOf(d) * rim;
        // (the breath's share at its grown depth, eased with the finger: vl was max(0, 1 - vt - vh) x vib)
        vl *= (1 - share) * (vib_.env() > 0.05 ? ease / vib_.env() : 1.0);
      } else if (flatt_ > 0) {
        vl *= 0.5;
        flattCycle_ = -1;  // (the finger rests under this note: it eases in again after it)
        flattEnd_ = false;
        flattD_ = flattDpk_ = flattNorm_ = 0;
        flattDsv_ = sv - flattSv_;
        flattSv_ = sv;
      }
      flattFinger_ = near;
      // (the shading for pitch under the flattement: one finger, their dips added in the dip's own units)
      if (shadePitch_ && note_ >= 0 && flute_.hoverable() && shadeD_ > 0) {
        static const double kRimS = knob("PJ_REC_FLATT_RIM", 0.5);
        const double rimS = played(note_) && played(note_)->harmonic > 1 ? kRimS : 1.0;
        const double dF = flatt_ > 0 ? flattD_ : 0.0;
        near = nearOf(std::min(1.0, dF + shadeD_)) * rimS;
      }
      if (flattTest() >= 0) flattFinger_ = near = flattTest();
      flute_.setHover(near);
      if (static const bool kDbg = knob("PJ_FLATT_DEBUG", 0) > 0; kDbg && (flatt_ > 0 || shadeD_ > 0) && (flattSaid_ += bdt) > 0.2) {
        flattSaid_ = 0;
        std::fprintf(stderr, "flatt %s seat %u note %d vib %.4f sv %+.2f near %.2f shade %.2f heard %+.1f c%s\n", inst_.name, aimSeed_, note_, vib, sv, near,
                     shadeD_, heard_, heardNow() ? "" : " (an old reading: nothing within a fourth of the note now)");
      }
    }
    // (the hand: the rim covered a little more and less as the instrument rocks; covered, flatter)
    // (the shakuhachi's head: its own reach, the chin over a wide rim, PJ_SHAKU_HEADK; and one-sided, the note
    // going flat and back from where the lips are (the ear then centres it, slowly): a long A5 or F4 24-48 c peak to
    // peak, the tone 1-6 dB darker at the bottom)
    static const double kShakuK = knob("PJ_SHAKU_HEADK", 28);
    if (vh > 0 && note_ >= 0)
      e.uncovered *= std::exp((shaku_ ? kShakuK * 0.5 * (sv - 1) : kPanHandK_ * sv) * vh * (1 - 0.5 * std::clamp((note_ - 79) / 12.0, 0.0, 1.0)));
    // Throat: a glottal drop of a fraction d of the lung pressure needs an
    // area Ag = Aj sqrt((1 - d) / d) (Bernoulli, same flow as the lip jet).
    const double d = std::clamp(0.01 + 0.65 * vt * (1 - sv), 0.01, 0.6);
    vibNow_ = vib * sv, vibWide_ = vib;
    e.lung = lung_ * accent * (1 + vl * sv) * (1 + 0.06 * wander_ * w1b_) / (1 - (0.01 + 0.65 * vt));
    const double aj = 0.8 * e.lipH * e.lipWidth;
    double ag = std::min(1.5e-4, aj * std::sqrt((1 - d) / d));
    // "h" attack: the glottis opens from a slit (3 mm^2) over ~40 ms.
    glottisClock_ += bdt;
    if (glottisClock_ < 0.040) ag = std::min(ag, 3e-6 * fastPow(ag / 3e-6, glottisClock_ / 0.040));
    e.glottis = ag;
    flute_.setEmbouchure(e);
    flute_.process(out + i, m);
    if (bottles_) {  // (the jugs up, the vials down; glided, ~40 ms: a vial's last ring not lifted with a jug's gain)
      const int en = note_ >= 0 ? note_ - inst_.transpose : -1;
      if (en >= 0) pipeTarget_ = fastPow(10.0, (kJugTrim_ * std::max(0, 60 - en) - kVialTrim_ * std::max(0, en - 84)) / 240.0);
      const double a = 1 - std::exp(-1.0 / (0.040 * fs_));
      for (int k = 0; k < m; ++k) out[i + k] *= float(pipeGain_ += a * (pipeTarget_ - pipeGain_));
    }
    if (pipes_ && (ownDyn_ != 0 || ownGain_ != 1)) {  // (the long note's own shape heard as its loudness too)
      const double g1 = fastPow(10.0, kPanOwnDb_ * ownDyn_ / 20), a = 1 - std::exp(-1.0 / (0.02 * fs_));
      for (int k = 0; k < m; ++k) out[i + k] *= float(ownGain_ += a * (g1 - ownGain_));
    }
    if (kTrillTune_ > 0 && note_ >= 0) {
      // Pitch-wheel target offset so Player's ear follows the bend instead of undoing it (PJ_FLUTE_BEND=1).
      const double bendC = bendAim();
      if (trillEar) listen(out + i, m, trillCorr_[trill_ - kTrills], earCents_ + bendC, trillClock_, 116, kTrillTune_);
      // (an instrument's own note: tuned from its own pitch, not pulled to the tempered one by
      // the lips; pulled, the shakuhachi's kan F5 wavered as its jet was pushed off its place)
      else if (ear_ || (flattBy_ && flatt_ > 0 && note_ >= 0 && flattGain_[note_] > 0) || (shadePitch_ && note_ >= 0 && flute_.hoverable())) {
        // (under a flattement the breath is tuned by the pitch heard while the finger is away, not by its dips (a
        // dead zone instead let a duct's breath drift sharp and loud: a whistle's high notes +20 c, +3 dB); and the
        // ear learns how deep this note's finger goes: a player hears its own ornament even where it does not tune
        // (no ear_: the breath's correction thrown away))
        const bool fl = flattBy_ && flatt_ > 0 && note_ >= 0 && flattGain_[note_] > 0;
        double none = earCorr_;
        // (a recorder that shades for pitch: its breath is the colour's, so the ear's breath only answers a flat
        // note (more breath); a sharp one is the finger's to shade, the breath taking it only once the shading is
        // at its depth (PJ_REC_SHADE_MAX, 0.9 of the dip))
        static const double kShadeMax = knob("PJ_REC_SHADE_MAX", 0.9), kFlatOk = knob("PJ_REC_FLAT_OK", 6);
        const bool shading = shadePitch_ && flute_.hoverable() && shadeD_ < kShadeMax - 0.01;
        const double was = earCorr_;
        // Expressive solo leading-tone intonation (PJ_WIND_LEADING=1, OrchestraReview Flute/Clarinet #11):
        // in a playing tonal piece without ensemble JI override, lift the leading tone (degree 11) +7 c.
        static const double kLeadCents = knob("PJ_WIND_LEADING", 1) > 0 ? 7.0 : 0.0;
        const SongClock& sc = SongClock::get();
        // (not over the Baroque flute's temperament, below: that has its own leading tones)
        static const int kBfTemp = int(knob("PJ_BAROQUE_FLUTE_TEMP", 1));
        const bool bfTemp = std::strcmp(inst_.name, "baroque-flute") == 0 && kBfTemp > 0 && (kBfTemp >= 2 || sc.playing) && !tunedToMaqam() && std::fabs(earCents_) < 0.5;
        const double leadC = kLeadCents > 0 && !bfTemp && !(std::strcmp(inst_.name, "baroque-flute") == 0 && kBfTemp <= 0) && sc.playing && sc.tonic >= 0 && !tunedToMaqam() &&
                             std::fabs(earCents_) < 0.5 && ((note_ - sc.tonic) % 12 + 12) % 12 == 11 ? kLeadCents : 0.0;
        // Baroque traverso Kirnberger III unequal temperament & historical A4 (OrchestraReview
        // Flute/Clarinet p.625): PJ_BAROQUE_FLUTE_TEMP=1 applies Kirnberger III during -play
        // (2: always; 0: 12-TET); PJ_BAROQUE_FLUTE_A4 (e.g. 415 or 392; 0: built A440) tracks the
        // physically scaled bore pitch.
        double bfC = 0.0;
        if (std::strcmp(inst_.name, "baroque-flute") == 0) {
          if (bfTemp)
            bfC += temperamentCentsOf(kKirnberger3, note_) - concertPitchCents();  // (the temperament alone: the tube brings the concert pitch, Voice; until 2026-12-30 both did, and at A = 415 the flute was 40 c flat)
          static const double kBfA4 = [] {
            const double a = knob("PJ_BAROQUE_FLUTE_A4", 0.0);
            return a > 350.0 && a < 500.0 ? a : 0.0;  // (the bore's builder says so: src/flute.cc)
          }();
          if (kBfA4 > 0) bfC += 1200.0 * std::log2(kBfA4 / 440.0);
        }
        listen(out + i, m, ear_ && flattTest() < 0 && (!fl || flattFinger_ < 0.05) ? earCorr_ : none, earCents_ + ownCents[note_] + leadC + bfC + bendC, earClock_, flute_.duct() ? 150 : 116,
               kTrillTune_);
        if (shading && earCorr_ < was) earCorr_ = was;
        // (and a soft note's flatness, to PJ_REC_FLAT_OK cents, left as it is: a recorder's piano sits a little low,
        // its softer breath the colour's (the ear's breath back up to pitch had taken all of it))
        if (shadePitch_ && flute_.hoverable() && earCorr_ > was && heard_ > -kFlatOk) earCorr_ = was;
        // (the shading for pitch: while the finger's flattement is away, a sharp note shaded down, over ~0.15 s
        // (PJ_REC_SHADE_T), a flat one let up; the dip asked as the note's learned share (PJ_FLATT_CENTS over its gain))
        if (shadePitch_ && flattTest() < 0 && heardNow() && earClock_ > 0.12 && note_ >= 0 && flute_.hoverable() && (!fl || flattD_ < 0.05)) {
          static const double kShadeT = knob("PJ_REC_SHADE_T", 0.15);
          if (flattGain_[note_] <= 0) flattGain_[note_] = flattPrior();
          const double err = std::clamp(heard_, -40.0, 40.0);
          static const double kShadeMaxI = knob("PJ_REC_SHADE_MAX", 0.9);
          shadeD_ = std::clamp(shadeD_ + double(m) / fs_ / kShadeT * err * flattGain_[note_] / flattCents() * 0.5, 0.0, kShadeMaxI);
        }
        if (fl && earClock_ > 0.1) {
          // (judged cycle by cycle, at each bottom: the dip heard near the cycle's own peak against the finger away,
          // over the ease the cycle had (the dip follows the share asked: see the gap's law above), so that the eased
          // cycles teach the ear too, before the first whole one)
          const double kCents = flattCents();
          // (a reading a period of the note, each counted once, with the share asked when it came: until 2026-12-20 the
          // last one again every 16 samples, so that one crossing could pass for three readings)
          if (heardAge_ > 0 || !heardNow()) {}  // (nothing new; another register, or no pitch yet: no sample of the finger's)
          else if (flattDpk_ > 0.02 && flattD_ > 0.7 * flattDpk_) { flattHi_ += heard_; flattDh_ += flattD_; ++flattNh_; }
          else if (flattD_ < 0.05 * std::max(flattDpk_, 0.02)) { flattLo_ += heard_; flattDl_ += flattD_; ++flattNl_; }
          static const bool kLearn = knob("PJ_FLATT_LEARN", 1) > 0;
          if (flattEnd_) {
            // (judged only where the dip asked is big enough to hear, 2 c, and the one heard plausible: a release's
            // fall or a slur's step is not the finger's (a -55 c 'dip' had thrown a note's reach x2.5))
            const double asked = kCents * flattJudged_ * flattGain_[note_];
            // (the means over the cycle's top and over the finger away, brought to its peak by the shares asked there)
            const double span = flattNh_ > 0 && flattNl_ > 0 ? flattDh_ / flattNh_ - flattDl_ / flattNl_ : 0.0;
            const double rawDip = span > 0.01 ? (flattLo_ / flattNl_ - flattHi_ / flattNh_) * flattJudged_ * flattGain_[note_] / span : 0.0;
            // (a dip of nothing, or upward, is not learned from: where the breath keeps a share of the vibrato its own
            // swing, the other way, hides a finger that works)
            const char* const why = flattTest() >= 0 ? "a test" : !kLearn ? "learning off" : flattNh_ <= 2 || flattNl_ <= 2 ? "too few readings" : asked <= 2 ? "little asked"
                                    : rawDip <= 0.5 ? "no dip heard" : rawDip >= 6 * asked + 10 ? "too deep to be the finger's" : nullptr;
            if (!why) {
              // (the dip over the share asked (ease, the breath's share, the depth: flattNorm_); the first two judged
              // cycles, the eased ones, are the practice: corrected almost whole, so that the full one lands; then gently)
              const double dip = rawDip / std::max(0.1, flattJudged_);
              const double r = kCents / std::max(dip, 3.0);
              flattGain_[note_] = std::clamp(flattGain_[note_] * (flattHeard_++ < 2 && flattJudged_ < 0.95 ? std::clamp(std::pow(r, 0.85), 0.4, 2.0) : std::clamp(std::sqrt(r), 0.7, 1.4)),
                                             0.05, 4.0);
            }
            if (static const bool kDbg = knob("PJ_FLATT_DEBUG", 0) > 0; kDbg)
              std::fprintf(stderr, "flatt ear: %s seat %u note %d asked %.1f c, heard %.1f (readings near %d, away %d): %s%s, gain %.2f\n", inst_.name, aimSeed_, note_, asked, rawDip, flattNh_,
                           flattNl_, why ? "not counted: " : "learned", why ? why : "", flattGain_[note_]);
            flattHi_ = flattLo_ = flattDh_ = flattDl_ = 0;
            flattNh_ = flattNl_ = 0;
          }
        }
      }
    }
  }
}

}  // namespace pajupilli
