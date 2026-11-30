// The reed player: fingerings, breath, the lips on the reed and the tongue.
//   - Breath: a pressure in the mouth set by the note (higher notes need more)
//     and the dynamics; the calibration trims it per note.
//   - Lips: the force on the reed (the embouchure) tunes the note: more force
//     closes the reed and raises the pitch. Calibrated per note at soft,
//     mezzo-forte and loud; the ear corrects it while a note is held. The lip
//     roll (pitch bend) relaxes or tightens it.
//   - Tongue: "tu" lifts the tongue off the reed (it was resting on it), "du"
//     is a shorter touch; slurs keep the reed going; a soft key from silence is
//     a breath attack (the reed starts on the breath alone).
//   - Vibrato: from the breath (oboe, bassoon, duduk, shawm) or the jaw
//     (saxophones: the lip force pulses); clarinets play it straight unless
//     the knob asks.
#pragma once

#include <cstdint>

#include "drone.h"
#include "heldaim.h"
#include "performer.h"
#include "reed.h"
#include "slurs.h"

namespace pajupilli {

class ReedPlayer : public Performer {
 public:
  explicit ReedPlayer(Reed& r);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  double pitchTrim() const override;
  void setHold(bool h) override;
  void render(float* out, int n) override;
  void seed(unsigned s) override;

 private:
  enum Attack { kSlur, kBreath, kDu, kTu, kAccent };
  void applyNote(Attack a);
  bool ringing_ = false;
  double kRingT_ = 0.002;
  bool rings(int from, int to) const;  // a slur down onto a note the old one is a harmonic of
  // A practised slur (src/slurs.h): its gesture, kept from slurPlan for applyNote.
  Attack slurPlan(int from, Attack a, bool plain);
  SlurGesture gesture_;
  TrillSense trillSense_;
  bool practised_ = false;
  double ringT_ = 0.002, tongueFloor_ = 0;
  double slurAir_ = 0, slurLip_ = 0, slurDip_ = 0, slurAirT_ = 0.03, slurLipT_ = 0.03, slurDipT_ = 0.08, sinceSlur_ = 1e9;
  // ... the embouchure's set through the change (src/slurs.h: firm .. setT)
  double setNow_ = 0, setFirm_ = 0, setFocus_ = 0, setVowel_ = 0, setVowelAt_ = 0, setT_ = 0.06;
  double leadLeft_ = 0, leadSpeed_ = 1;
  const char* leadHoles_ = nullptr;

  Reed& reed_;
  // Held into the room (Tube::aimOn, src/heldaim.h): the clarinet's, the oboe's motion.
  void aim(double dt);
  HeldAim heldAim_;
  double aimSet_[2] = {-1, 0};
  unsigned aimSeed_ = 0;
  bool aimNew_ = false, aimEnd_ = false, aimKind_ = false;
  int held_[128] = {};
  int stackTop_ = 0, stack_[16];
  int keyVel_ = 64;
  double lung_ = 0, lungAttack_ = 0.008, sinceOff_ = 1e9, sinceOn_ = 0;
  int toneFrom_ = -1;      // (a tongued note's key before, and the gap since it: toneGesture)
  double toneGap_ = 1e9;
  double riseX_ = 1;  // (a practised start's breath rise, x the plain one: undone at the next slur)
  // A bagpipe: the bag's steady pressure, no lips, no tongue; notes split by grace notes.
  bool bag_ = false;
  // Its drones: a pipe for each low key held (below the chanter), tuned to it.
  struct Drone { int midi = -1; DronePipe pipe; };
  Drone drones_[4];
  int droneNext_ = 0;
  bool droneOn_ = false;
  double lungHeld_ = 0;  // the breath while the note was blown (for the release)
  double graceLeft_ = 0;
  double tongueClock_ = 1e9, tongueClosed_ = 0.004, tongueRelease_ = 0.004;
  bool primePending_ = false;  // the start's ring of the air column, at the tongue's release
  double velAccent_ = 0, velDyn_ = 0, velDynTarget_ = 0;
  Vibrato vib_;  // its own vibrato (performer.h)
  double flutterPhase_ = 0, flutterRate_ = 27;
  double playedDyn_ = 0.5;
  double trimHeard_ = 0;  // (pitchTrim: what the ear hears beyond what is known of the note, cents)
  int trimNote_ = -1;
  double kEarStart_ = 0, kEarRange_ = 120, kDynP_, kDynLip_, kVelDyn_, kRollLip_, kP_;
  Rng rng_{4242};
  double w1a_ = 0, w1b_ = 0, w2a_ = 0, w2b_ = 0;
  double urand() { return rng_.sym(); }  // -1 .. 1
};

}  // namespace pajupilli
