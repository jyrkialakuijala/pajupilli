// The horn player: valves, breath, the lips' tension and the tongue.
//   - Valves: the note's fingering (written pitch: valves and partial).
//   - Lips: the tension sets their resonance a little below the note (the
//     note sounds above it, the bore's resonance pulls it in). Calibrated per
//     note at soft, mezzo-forte and loud; the ear corrects it while a note is
//     held; the lip bend (pitch bend) moves it.
//   - Breath: a mouth pressure that grows with the note (LipParams::k, 7 to 12 Pa
//     per Hz at C4 and mezzo-forte, as f^1.45, within pressLo .. pressHi) and the dynamics.
//   - Tongue: "ta" holds the air behind the teeth while the mouth fills, then
//     lets it go; "da" is a lighter touch; a slur changes the lips (and the
//     valves) on the same breath; a soft key from silence is a light "da" (the
//     muted trumpet's a breath attack: PJ_BRASS_BREATHFIX, PJ_HORN_BREATHFIX).
#pragma once

#include <cstdint>
#include <string>

#include "airnoise.h"
#include "heldaim.h"
#include "horn.h"
#include "slurs.h"
#include "windplayer.h"
#include "rng.h"

namespace pajupilli {

class HornPlayer : public WindPlayer {
 public:
  explicit HornPlayer(Horn& h);
  double bendCents() const override { return horn_.hasSlide() ? 200 : 0; }  // (the slide's arm: a bend in cents)
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void setHold(bool h) override;
  void setMute(double x) override { horn_.setMute(x); }
  void render(float* out, int n) override;
  void windNow(WindFrame* f) const override;
  void seed(unsigned s) override;
  // One of a brass section (src/brasssect.cc): its own pitch a few cents off (the lips aim
  // there: the players beat as a section's do), its own attack.
  void vary(unsigned seat) override;
  // A breath taken in, heard softly (src/airnoise.h): s, litres, through the nose.
  void inhale(double secs, double litres, bool nose);
  bool inhaling() const { return airIn_.on(); }
  double seatCents() const { return seatCents_; }
  // (a stab, whatever its length: the brass section's. The tongue then lets go, or the tube, shut, rings on at -55 dB)
  void endWithTongue() { stopping_ = tongueEnd_ = true, stopClock_ = 0; }
  // A shake: the lips tipped up into the next partial and back by the vibrato's own swing (the log of their tension; 0.35 tips
  // a trumpet's F5, G5 and Bb5 by a minor third to a fourth; 0.3 only bends the F5, 0.9 falls to the partials below).
  void setShake(double x) { shake_ = x; }
  void setBendCents(double c) { bendCents_ = c; }  // (a section player's: a bend past the lips' roll, src/brasssect.cc)

 private:
  AirNoise airIn_;
  enum Attack { kSlur, kBreath, kDa, kTa, kAccent };
  void applyNote(Attack a);
  void stopBlowing();

  Horn& horn_;
  bool slideVibNow_ = false, jawVibNow_ = false;  // (the vibrato by the arm just now: the breath's pulse smaller)
  bool preheard_ = true;  // (this note began tongued: its lips were set for the tuning asked)
  // (PJ_BRASS_RESEAT: a slurred note heard settled 20 c or more off, the lips pushed once to the right side)
  bool reseatArm_ = false;
  double quietS_ = -1;  // (PJ_BRASS_QUIET's time constant (s) for this player, set at its first sound)
  double heldMean_ = 0, heldOff_ = 0, heldLast_ = 0, heldWait_ = 0, heldLift_ = 0;  // (a held note's flat regime: the mean heard, PJ_BRASS_HELDRESEAT)
  double reseatOff_ = 0, reseatT_ = -1, reseatDir_ = 0, reseatNow_ = 0, reseatClock_ = 0, reseatHeard_ = 0, reseatVar_ = 1e4, reseatLast_ = 0;
  double riseX_ = 1;  // (a practised start's breath rise, x the plain one: undone at the next slur)
  double kDynH_, kDynLip_, kRollLip_, kFl_, kSlurLip_, kSlurAir_, kSlurDip_, kSlurDipT_, kSlurTongue_, kEarTau_, kAtkP_, kAtkT_, kSlurDipUp_, kLegatoGap_, kSoftAir_, kSoftLips_, kSlurTongueMax_, kSlurTongueFloor_, kSlurAirDown_;
  double pendingOff_ = 0;  // a key let go: the air stops when this runs out
  // The bell turned with the dynamics (hornplayer.cc): the sound above its beaming, dB now.
  bool kBellTurn_ = false;
  double kBellSoft_ = -12, kBellLoud_ = 12, bellK_ = 0.05, bellDb_ = 0, bellVel_ = 0;
  float bellLp_ = 0;
  // (the horn's bell turned as a pose, PJ_HORN_BEAM: its angle off the listener (rad), smoothed; its
  // two bands' lobes, dry, from one-pole splits at the beam's corners)
  bool kHornBeam_ = false;
  double hornAng_ = 0.5236, hornPosed_ = -1, hornFc_[2] = {480, 1380}, hornN_[2] = {4, 12};
  float hornLp_[2] = {0, 0}, hornK_[2] = {0, 0};
  // A trumpet's bell raised and lowered as it plays (the owner, 2026-11-28: "trumpet can use up
  // and down direction for changing the ability to project"): its angle below the line to the
  // listener (radians, two lags), heard as the sound above its beaming (~1.5 kHz) PJ_TP_BEAM (6) dB
  // x (angle / 30 degrees)^2 against its usual 15 degrees. PJ_TP_AIM=0: still.
  bool kBellAim_ = false;
  // A trombone swaying as it plays (the owner, 2026-12-24: "trombone could move a little, +-10 cm"): the bell to the sides,
  // up when loud, down into a phrase's end (HeldAim::kSeated's way, m), its axis turning with it about the player's
  // shoulders. PJ_TROMBONE_MOVE=0: a point, as before (src/midifile.cc, its beam).
  HeldAim sway_;
  double swayAt_[2] = {0, 0}, swaySet_[2] = {1, 1}, swayRest_ = 1;  // (sideways and down; as last posed; s since a note)
  static constexpr double kSwayRest = 0.209, kSwayArm = 0.6;        // (the bell's axis at rest, 12 degrees down; m to the shoulders)
  // The others' place in the room, with the sway (the owner, 2026-12-24: "make ... all brass ... movable"): how far (m; 0: turned
  // only, as before): the trumpets 7 cm, the horn 4, the tuba 3 (src/midifile.cc).
 public:
  // posed: no player turns its bell (the tuba, the muted trumpet), which then goes with the sway from (down, side), radians.
  void standOn(double reach, bool posed = false, double down = 0, double side = 0) {
    stand_ = horn_.hasSlide() ? 0 : reach, standPosed_ = posed, standRest_[0] = down, standRest_[1] = side;
  }
 private:
  double stand_ = 0, standRest_[2] = {0, 0};
  bool standPosed_ = false;
  bool swaying() const { return horn_.hasSlide() && horn_.beamBands() > 0; }
  double kTpBeam_ = 6, aimAng_[2] = {0.26, 0.26}, aimDrift_ = 0, aimDb_ = 0, aimPosed_ = -1;
  float aimLp_ = 0, aimK_ = 0.18f;
  double atkPush_ = 0;
  // (A slur to another partial: the lips overshoot towards it and the air pushes, briefly:
  // slurLip_, the log of the lips' factor, and slurAir_, the breath's extra share, with their
  // times: src/windplayer.h, src/slurs.h.)
  TrillSense trillSense_;
  // ... the embouchure's set through the change (src/slurs.h: aperture .. setT)
  double setNow_ = 0, setAperture_ = 0, setFirm_ = 0, setFocus_ = 0, setVowel_ = 0, setVowelAt_ = 0, setT_ = 0.06;
  // (A practised slur's lead, leadLeft_: the valves go when it runs out; the lips went at the key.)
  int prevNote_ = -1;
  char prevSlideAt_ = 0;    // (the slide's position as played for it)
  int prevSlideNote_ = -1;  // (the last note, for its slide position)
  int glissAltNote_ = -1, glissAltPrev_ = 0;  // (PJ_TROMB_GLISS: temporary alternate slide position for same-partial glissando)
  bool ripActive_ = false;  // (PJ_HORN_RIP: horn upward rip walking partials without arrival spike)
  double ripTail_ = 0;      // (post-rip arrival pressure damping clock, s)
  double ripEndP_ = 0;      // (smoothed lung pressure held across rip arrival)
  double tubaLowW_ = 0;     // (PJ_TUBA_LOWENTRY: low-entry weight for Bb1..E2 onset settle)
  double tbEndGain_ = 1.0;  // (PJ_TROMBONE_ENDS: smoothed low C2..E2 and top F5 level trim)
  double hornFfGain_ = 1.0;  // (PJ_HORN_FF_BRASS: smoothed ff headroom past folded dynHi)
  double kSlideTongue_;
  double kContactZSoft_ = 0;  // (PJ_LIPCONTACTZ_SOFT: the contact's damping up to mezzo-forte, x PJ_LIPCONTACTZ)
  double kLip2Dyn_ = 0;  // (PJ_LIP2_DYN: the inward lip mode's share falling with the dynamics)
  double kLowHz_ = 0, kLowP_ = 0;  // (the low register's breath: LipParams::lowHz, lowP; PJ_LOWLIP_HZ, PJ_LOWLIP_P)
  int prevPartial_ = -1;
  std::string tabName_;   // (the practised tables' name: lipcontact.h)
  bool section_ = false;   // (vary: a section's player)
  double shake_ = 0;       // (setShake)
  bool tongueEnd_ = false;  // (endWithTongue)
  double bendCents_ = 0;   // (setBendCents)
  double seatCents_ = 0;   // its own offset from the note (c)
  bool quietRestart_ = false;  // (a tongued note soon after a rest: PJ_BRASS_QUIET)
};

}  // namespace pajupilli
