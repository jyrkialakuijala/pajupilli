// The flutist: turns notes into fingerings, breath, tongue and lip settings,
// with the timing of tonguing, slurs and releases.
#pragma once

#include "flute.h"
#include "heldaim.h"
#include "longnote.h"
#include "windplayer.h"
#include "rng.h"
#include "slurs.h"

#include <cstdint>

namespace pajupilli {

// An Andean piece (the file player decides, src/midifile.cc): its pan flutes are siku, two rows in hocket.
bool& sikuPlays();

class Player : public WindPlayer {
 public:
  explicit Player(Flute& f);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void setHold(bool h) override;
  void render(float* out, int n) override;
  void seed(unsigned s) override;
  void direct(const Cue& c) override;
  double bendCents() const override;
  double bendUnit() const;   // cents a unit of the wheel
  double bendAim() const;    // where the wheel now asks the ear to be (cents)
  double shakuBend() const;  // the shakuhachi's bend, as far as its lips go (cents)
  double shakuTurn_ = 0;     // ... and the lips' turn toward it (units of roll)
  void windNow(WindFrame* f) const override;

 private:
  // (kGu, kKu: the back of the tongue, "ga", "ka": a fast run's second syllable; kLu: the tip
  // flicked, "la", a tongued legato barely breaking the air: a pan flute's, a bottle's)
  enum Attack { kSlur, kBreath, kDu, kTu, kAccent, kGu, kKu, kLu };
  void applyNote(Attack a);
  // Trills on the trill keys: one note of a pair held, the other slurred over
  // it. The fingers stay on the lower note; the upper sounds through the trill
  // key(s). trill_: the trill in progress (or null), trillBase_: its sounding
  // lower note.
  struct Trill;
  static constexpr int kNumTrills = 9;
  static const Trill kTrills[kNumTrills];
  const Trill* trill_ = nullptr;
  int trillBase_ = -1;
  bool trillOver_ = false;  // (both its keys let go, its upper note still sounding)
  const char* holesFor(int midi);
  char trillHoles_[kHoles + 1] = {};
  const void* trillTold_ = nullptr;  // (the trill whose key has been named: once a trill, not at each upper note)
  // The tin whistle's cut (PJ_WHISTLE_CUTS): a released note's air kept on for cutWait_; the same
  // note again within it is joined by a cut, a finger above it lifted for 20-35 ms, not the tongue.
  double cutWait_ = 0;
  bool cutOff_ = false;  // (the pedal came during that wait: the note ends at it all the same)
  char cutHoles_[kHoles + 1] = {};
  Rng cutRng_{4 * 256};  // (kept: src/rng.h)
  bool whistle_ = false;
  // A pan flute's run (a glide over the pipes): the pipes still to sound, the time to the next.
  int runNotes_[24] = {}, runN_ = 0, runAt_ = 0, runTarget_ = -1;
  double runNext_ = 0, runStep_ = 0.03;
  double trillCover_ = 1, kTrillCover_;  // lip coverage for the upper note
  // On a trill key the player listens and tunes with the lips (no fingering
  // change): a band-pass at the note, its zero crossings give the pitch, and
  // the coverage moves to bring it to the note (time constant kTrillTune_).
  // The correction is remembered per trill: the next time it starts closer.
  bool onTrillKey_ = false;
  double trillClock_ = 0, trillLip_ = 1, kTrillTune_, kTrillHeld_;
  double trillCorr_[kNumTrills] = {};  // log coverage, per trill
  bool heldTold_ = false;
  // A trill starts only when its two notes alternate fast: the last key event
  // (press or release) was one of them, under kTrillFast_ seconds before (not a
  // slow B C D E, nor a fast scale).
  double keyClock_ = 1e9, kTrillFast_;
  int lastKey_ = -1;
  Flute& flute_;
  double kFace_ = 1;
  double kW_, kY0_, kY0Exp_, kPipeLips_, kVibThroat_, breath_;
  // A pan flute's vibrato (direct): the director plans it, the player chooses its kind per note:
  // the throat's share (vibThroat_), the hand's (vibHand_: the instrument rocked under the lips,
  // the rim covered and uncovered: pitch and colour, little level), the rest the diaphragm.
  double vibThroat_ = 0, vibHand_ = 0, kPanVib_ = 1.6, kPanHand_ = 0.35, kPanHandK_ = 3;
  bool pipes_ = false;
  bool shaku_ = false;  // (the shakuhachi: its vibrato the head's)
  // A recorder's flattement (Player::direct): the vibrato's share made by a finger over the first vent (Baroque
  // readings, the melody's long notes the director gives a vibrato), and how near it goes (1; the second register: the
  // rim only, the note would crack).
  // flattBy_: 1 the Baroque's (the recorders, the one-keyed flute: an ornament of a Baroque reading's melody), 2 the
  // folk flutes' (the whistle's edge-shading on long notes, the ocarina's finger over a sub-hole: a share of any
  // vibrato they play; their breath pushes them sharp). flattPeak_, flattClimax_: where the note's swell peaks (its
  // breath vibrato's middle), and whether it is the phrase's climax (more breath there).
  int flattBy_ = 0;
  double flatt_ = 0, flattPeak_ = 0.55, flattClimax_ = 0;
  // The finger's depth learned by ear, note by note (a cross-fingering's vent is touchy, a plain one's dull): x
  // its reach, nudged at each judged cycle of flattement toward PJ_FLATT_CENTS of dip (the pitch heard with the finger near
  // against away); the block's nearness (the flattement's alone), the heard pitch's sums near and away.
  double flattGain_[128] = {}, flattFinger_ = 0, flattHi_ = 0, flattLo_ = 0, flattDh_ = 0, flattDl_ = 0;
  double noteClock_ = 1e9;   // s since this note began, slurred in or tongued (sinceOn_: since the breath's last attack)
  int flattNh_ = 0, flattNl_ = 0;
  // The finger's vibrato eased in (the owner, 2026-12-13: "starts a bit abruptly"): its first cycle at 1/4 of the
  // reach, the second at 1/2, then whole, each step taken where the finger is farthest (the cycle's bottom); the
  // cycles counted, the last sv and its slope.
  int flattCycle_ = -1;
  double flattSaid_ = 0;  // (PJ_FLATT_DEBUG: s since this player last said)
  double flattSv_ = 0, flattDsv_ = 0;
  bool flattEnd_ = false;  // (a cycle ended: sv at its bottom)
  double flattD_ = 0, flattDpk_ = 0, flattNorm_ = 0, flattJudged_ = 0;  // (the dip wanted now, the cycle's peak, its peak over the gain)
  int flattHeard_ = 0;                          // (cycles the ear has judged on this note)
  // A fast run's tonguing (the director's kCueTongue): the note's place in its pair or three;
  // the player's three is da-da-ga (TTK) or, by habit, da-ga-ga (TKK; a seeded
  // player's own choice, one in three; the first player TTK. PJ_PAN_TKK: 1 all TKK, 0 all TTK, -1 each its own).
  int tongueCue_ = 0;
  bool tkk_ = false;
  // A slur down a semitone or two on the same pipe (bottle): the lip covers more of the rim and
  // the air goes down into it, the pitch sinks (at two semitones darker and weaker, at one barely
  // changed). pipeNote_: the pipe under the lips (a note's own, or the bent one's); bend_ the
  // semitones bent now, moving to the target over ~50 ms. kBend_: log uncovered width per
  // semitone; kBendProb_: how often a player bends rather than moves (PJ_PAN_BEND, x; 0 never).
  int pipeNote_ = -1;
  double bend_ = 0, kBend_ = 0.5, kBendProb_ = 1;
  void ownPipe(int midi);  // (a key's own pipe, tilted where the nai's row has none: pipeNote_, tilted_)
  void earToNote(int from);
  bool ownHoles_ = false;  // (PJ_HOLES' fingering played)
  Rng bendRng_{3 * 256};  // (kept: src/rng.h; seed() moves it to the player's own)
  // A pan flute's phrase end (the director's cue, not the piece's last): blown softer and more
  // diffuse, a lower, airier breath, growing over the note (endAir_ 0 .. 1).
  bool endSoft_ = false;
  double endAir_ = 0, kPanEndDyn_ = 0.12, kPanEndAir_ = 0.3, kPanEndTune_ = 0.17, kPanEndP_ = 0.4;
  // A pan flute's long note shaped by the player itself where the cue gives no shape (the
  // director silent or leaving the level flat; kCueOwn*: what it hears around the note): it
  // expands (grows, then holds) over a busy band, sinks a little over a quiet one, less once
  // the vibrato has come in, and grows towards its end when it leads up into a higher, harder
  // note. ownDyn_: the dynamics now (added); its gain on the sound (PJ_PAN_OWNDB per unit).
  void shapeOwn(double dt);
  LongShape own_;
  bool ownFresh_ = false;
  double ownSink_ = 0, ownDyn_ = 0, ownGain_ = 1;
  double kPanLong_ = 0.9, kPanExp_ = 0.12, kPanCresc_ = 0.18, kPanDecr_ = 0.1, kPanOwnDb_ = 16;
  // The bottles' jugs and vials (C2..C4, C6..C8): radiation grows with pitch, ~9 dB an octave
  // out there against ~5 dB in the middle; a player picks a jug a size up to be heard, and blows
  // a vial gently. Trimmed (dB an octave, below C4 and above C6) towards ~3 dB an octave.
  bool bottles_ = false;
  double pipeGain_ = 1, pipeTarget_ = 1, kJugTrim_ = 6.5, kVialTrim_ = 5;
  // A jug's start (weaknesses.md 2.5): its Helmholtz resonance, blown near its threshold (C2 ~75 Pa),
  // grew from the jet's noise over hundreds of ms (C2 half its level at 500 ms, G#3 64 ms; a 60 ms
  // note 12-39 dB under its held level, in a run some never spoke). The player pops a jug: a firmer
  // breath for its first periods, the lips drawn back with it. The breath x (1 + jugKick_
  // e^(-t / jugKickT_)) from the tongue's opening: PJ_JUG_KICK (1.25; 0: as before) at C2..C3, less
  // up to none at PJ_JUG_KICKTOP (60, C4), over PJ_JUG_KICKT periods (20); the jet x that factor^
  // PJ_JUG_KICKW (0.67), the lips moving over PJ_JUG_KICKWTAU (s, 0.01). Chosen where the held
  // level lands as before (C2 -33.9 dB either way: a shorter or weaker pop left C2-F#2 on a second,
  // 4-5 dB quieter way of sounding, or none) and the short notes in tune (0.5 s notes C2..C#4
  // within 10 c).
  double jugKick_ = 0, jugKickT_ = 0.01, kJugKick_ = 1.25, kJugKickT_ = 20, kJugKickTop_ = 60, kJugKickW_ = 0.67, kJugKickWTau_ = 0.01, jugW_ = 1;
  // The instrument aimed into the room (Tube::aimOn: the shakuhachi held in the hands): how far
  // its foot is lowered below the horizontal and swung to a side, each moving as a body moves
  // (two lags). Lifted for loud playing, an accent and the high notes, bowed for a phrase's end
  // and while resting; each phrase turns to a side of its own, mostly the other one, with a slow
  // sway inside it (aim()). PJ_AIM scales the motion (0: held still, at 50 degrees).
  void aim(double dt);
  HeldAim held_aim_;
  bool piccAim_ = false;  // (its openings trimmed note by note: aim())
  double aimSet_[2] = {-1, 0}, kAim_ = 1, aimSince_ = 0;
  bool aimNew_ = false, aimEnd_ = false, aimKind_ = false;
  unsigned aimSeed_ = 0;
  bool unplayable_[128] = {};  // (keys asked for without a fingering, each told once)
  double glottisClock_ = 1e9;
  bool kLipCloseAll_ = true;
  double regKick_ = 0, kLipClose_ = 0.012, kRelTune_ = 0, lungHeld_ = 0, kKickH_ = 0, kKickY_ = 0, kGeoH_ = 0.5, kGeoY_ = 1, kKickP_, kKickW_, kKickT_, kKickDyn_, kSlurKick_ = 1.9, kVentKickDyn_ = 0,
         kVentKickT_ = 0.04, kickT_ = 0.06;
  double slurKick(int to);  // the register kick for a slur up to `to` (sets its duration)
  double kDynH_;
  double ocarinaSure_ = 0, kOcarinaRise_ = 0, ocarinaRise_ = 0, kOcarinaLetGo_ = 1, kOcarinaPush_ = 0, ocarinaPush_ = 0;  // (an ocarina's breath at a note's start: player.cc)
  double kDuctDynP_ = 0.35;  // (a duct flute's breath from pp to ff: player.cc)
  double kAttackKick_;
  // The flutist's third slow wander, the lips' opening (~3 Hz), beside the breath support's and
  // the jet's aim (src/windplayer.h).
  double w3a_ = 0, w3b_ = 0;
  // A practised slur (src/slurs.h; tools/slurs.py, kind 'jet'): on top of the register kick, the
  // air pushed or eased at the change, the lips' jet shortened (up) or lengthened (down) and
  // settling, the fingers' speed, the lips and air going first (lead), or a soft tongue ("d").
  SlurGesture gesture_;
  bool practised_ = false;
  bool tilted_ = false;  // (this note a nai's tilted accidental: on the pipe a semitone above)
  bool siku_ = false;    // (an Andean piece's pan flute: a siku's row, breathy, the golpe on the beat)
  // (A trial, off by default, PJ_REC_SHADE.) A recorder's shading for pitch (OrchestraReview, the recorder maker: "breath for colour, shading for pitch,
  // gain for the rest"): the harder breath's sharpness taken back by a finger held over the first vent, its dip
  // as a share of the note's whole (the flattement's units), learned by ear on the note and kept, by the note and
  // its loudness (five steps), for the next time.
  bool shadePitch_ = false;
  double shadeD_ = 0;
  float shadeOf_[128][5] = {};
  int shadeBin_ = 2;
  // A semi-slur: the director's word for the next note (kCueJoin), whether this note is one, the brush.
  int joinCue_ = 0;
  bool semi_ = false;
  double kSemi_, kSemiClosed_, kSemiRelease_, kSemiFloor_;
  double semiFloor() const;
  bool joinTongue_ = false;
  int kJoinTry_ = 0;
  double kJoinTongue_, joinLen_ = 0;
  double touchScale(double base) const;
  int slurDir_ = 0;
  // Irish whistle long roll on held notes (PJ_WHISTLE_ROLL): scheduled mid-note upper cut + lower strike/tap.
  int rollStage_ = 0;
  double rollAt_ = 0;
  double rollStep_ = 0;
  char rollCutHoles_[kHoles + 1] = {};
  char rollTapHoles_[kHoles + 1] = {};
  const char* rollBaseHoles_ = nullptr;
};

}  // namespace pajupilli
