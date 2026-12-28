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
//     (saxophones: the lip force pulses); clarinets play straight, but for a
//     file's mod wheel, in jazz, and in maqam, iqa', flamenco and tango pieces
//     (PJ_CLAR_FOLK_VIB=0: not in those four).
//   - The duduk's companion: in -play a second player holds the piece's tonic
//     under it, the dam drone (PJ_DUDUK_DAM: auto, the default, in -play alone
//     and where the tonic is known; on: always, at the tonic, or A3 where none is
//     known; off; or a MIDI key 36 .. 72, always there. PJ_DUDUK_DAM_TONIC=0:
//     A3 whatever the tonic). Its slow deep vibrato is -play's too
//     (PJ_DUDUK_EXPRESS: 1; 2 always, 0 never). The pipes below (Drone,
//     PJ_DRONE_GAIN) are the bagpipe's alone.
#pragma once

#include <cstdint>
#include <string>

#include "drone.h"
#include "heldaim.h"
#include "windplayer.h"
#include "reed.h"
#include "slurs.h"

namespace pajupilli {

class ReedPlayer : public WindPlayer {
 public:
  explicit ReedPlayer(Reed& r);
  ~ReedPlayer() override;
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  // (bendCents() stays the base's 0: the wheel is the lips' roll, how far it bends is the instrument's, bendRange, and a
  // file's bend range is not read)
  double bendNow() const;  // the bend asked now, the wheel's and a scoop's, that the ear aims for (cents)
  void bendRange(double* down, double* up) const;  // how far the lips (a clarinet's fingers too) bend it, cents a unit of roll
  double scoopNow() const;   // a scoop's roll now (src/reedplayer.cc)
  double scoopAmt_ = 0, scoopRise_ = 0.08;
  double sinceScoop_ = 1e9;  // (s since the scoop or the meend began: a slur starts one too, and leaves sinceOn_ running)
  Rng kanRng_{streamSeed(Stream::kReedKan, 0)};      // (the shehnai's touched grace notes)
  Rng scoopRng_{streamSeed(Stream::kReedScoop, 0)};  // (a saxophone's scoops, the shehnai's glides, the bagpipe's grips: no instrument has two of them; its own draws: a scoop chosen or not leaves the player's other randomness as it was)
  double pitchTrim() const override;
  void setHold(bool h) override;
  void render(float* out, int n) override;
  void seed(unsigned s) override;
  void windNow(WindFrame* f) const override;

 private:
  enum Attack { kSlur, kBreath, kDu, kTu, kAccent };
  void applyNote(Attack a);
  bool ringing_ = false;
  double voiceGainDb_ = 0, voiceGain_ = 1, voiceOver_ = 0;  // the voiced note's level past its dynamics (PJ_REED_VOICEGAIN)
  double voiceLeft_ = 0;  // s the mouth still follows a voiced note's set (PJ_REED_VOICEHOLD)
  bool voiceSnap_ = false;  // a rung voiced start: the mouth set at once (PJ_REED_VOICESNAP)
  double kRingT_ = 0.002;
  bool rings(int from, int to) const;  // a slur down onto a note the old one is a harmonic of
  bool voicedNote(int note) const;  // a voiced top note (ReedParams::voiceFrom); not rung by the register's start, primeOf
  double voicedLo(int m) const;  // a voiced note's softest dynamics (PJ_REED_VOICEFLOOR)
  double leapRing(int from, int to, double gap) const;  // the clarinet's leap down out of its clarion, the bassoon's slur into its tenor (s of tongue)
  double primeOf(int note) const;  // the skilled start's ring (m^3/s; 0: none)
  // A practised slur (src/slurs.h): its gesture, kept from slurPlan for applyNote.
  Attack slurPlan(int from, Attack a, bool plain);
  SlurGesture gesture_;
  TrillSense trillSense_;
  bool practised_ = false;
  double ringT_ = 0.002;
  // ... the embouchure's set through the change (src/slurs.h: firm .. setT)
  double setNow_ = 0, setFirm_ = 0, setFocus_ = 0, setVowel_ = 0, setVowelAt_ = 0, setT_ = 0.06;

  Reed& reed_;
  // Held into the room (Tube::aimOn, src/heldaim.h): the clarinet's, the oboe's motion.
  void aim(double dt);
  HeldAim heldAim_;
  double airDrawn_ = 0;  // (the air through the reed since the start, m^3: windNow)
  double aimSet_[2] = {-1, 0};
  unsigned aimSeed_ = 0;
  bool aimNew_ = false, aimEnd_ = false, aimKind_ = false, seated_ = false;  // (seated_: a bassoon on its strap)
  int toneFrom_ = -1;      // (a tongued note's key before, and the gap since it: toneGesture)
  double toneGap_ = 1e9;
  double riseX_ = 1;  // (a practised start's breath rise, x the plain one: undone at the next slur)
  // A bagpipe: the bag's steady pressure, no lips, no tongue; notes split by grace notes.
  bool bag_ = false;
  bool shehnai_ = false;  // Indian double reed: vocalic meend glides, kan touch graces, straight tone (PJ_SHEHNAI_IDIOM)
  bool duduk_ = false;    // Armenian duduk: slow deep lip vibrato & sobbing drops (PJ_DUDUK_EXPRESS)
  // Its drones: a pipe for each low key held (below the chanter), tuned to it.
  struct Drone { int midi = -1; DronePipe pipe, twin; };  // (twin: a second tenor, PJ_BAGPIPE_TENORS)
  Drone drones_[4];
  int droneNext_ = 0;
  bool droneOn_ = false;
  double lungHeld_ = 0;  // the breath while the note was blown (for the release)
  double graceLeft_ = 0;
  int graceSeq_[4] = {};     // Highland gracing (doubling, throw on D, birl, grip) or shehnai kan grace queue
  double graceDur_[4] = {};
  int graceN_ = 0, graceIdx_ = 0;
  bool primePending_ = false;  // the start's ring of the air column, at the tongue's release
  double playedDyn_ = 0.5;
  // Where the note's pitch is known to lie (cents) at the dynamics and the lips' correction now: the calibration's.
  double knownCents(bool ear) const;
  // Diagnosis (PJ_REED_TONGUE_TRACE=1): each line begun the same way, the time, the instrument, the seat, the note's
  // ordinal and key; why a slur became a touch of the tongue; the time a note has sounded out of the ear's range.
  static bool tracing();
  std::string traceHead() const;
  long long notes_ = 0, strayNotes_ = 0;
  mutable int holesFit_ = -1;  // (PJ_HOLES: -1 not looked at yet, 1 it fits this instrument, 0 not)
  const char* slurWhy_ = "";
  int slurFrom_ = -1;
  double strayT_ = 0, strayErr_ = 0;
  void strayEnd();
  double trimHeard_ = 0;  // (pitchTrim: what the ear hears beyond what is known of the note, cents)
  int trimNote_ = -1;
  double kEarStart_ = 0, kEarRange_ = 120, kDynLip_, kRollLip_;
  // The dynamics by the bite (weaknesses.md 2.2): the reed's rest opening, and the breath with it,
  // x e^(kDynOpen_ (dyn - 0.5)); the lower lip's damping on the reed x e^(-kDynDamp_ (dyn - 0.5)).
  double kDynOpen_ = 0, kDynDamp_ = 0;
  // (PJ_SAX_COLOUR: the saxophone's colour with the dynamics, src/reedplayer.cc)
  double kColSoft_ = 0, kColComp_ = 0;
  // A double-tongued run's back syllable, "ku" / "gu" (the director's kCueTongue, PJ_REED_DOUBLE; src/reedplayer.cc
  // applyNote): the back of the tongue shuts the mouth at the palate, the tip leaves the reed alone. backClock_: s since
  // it began to close (1e9: none); its closing, held and release times (s), what it leaves open, the mouth's volume
  // behind the reed (x), the breath and the lips the player evens it with.
  bool backNote_ = false;
  // The double reeds' legato "du" by register (PJ_REED_DU, duShape); duLegato_: a du in a sounding line (no start
  // practised from silence).
  void duShape();
  bool duOn() const;
  bool duLegato_ = false, duSlur_ = false, duStill_ = false;
  double backClock_ = 1e9, backClose_ = 0.003, backHeld_ = 0, backRelease_ = 0.01, backFloor_ = 0.1, backMouth_ = 1;
  double backPush_ = 0, backLip_ = 0;
  // Jazz/blues saxophone phrase-end downward fall (PJ_SAX_FALL=1, OrchestraReview Saxophones #4).
  bool wheelInto_ = false;                      // (a saxophone's note begun with the wheel away from it: a scoop, a plop)
  int wheelStep_ = 0;                           // (a saxophone's fall written by the wheel, PJ_SAX_FALL_TO: the semitones run down so far)
  double wheelAt_ = -1, wheelSecs_ = 0, wheelWas_ = 0;  // ... since when (s; -1: none), its time, the wheel before
  double fallLeft_ = 0, fallDur_ = 0.12;
  int fallStep_ = 0;
  // Armenian duduk expressive phrase-end falling sob (PJ_DUDUK_EXPRESS=1, OrchestraReview World p.2518).
  double sobLeft_ = 0, sobDur_ = 0.085;
  // (keys outside the written range: the first said, the rest counted and said at the end)
  int dropped_ = 0, dropLo_ = 127, dropHi_ = 0;
  double dropAt_ = 0;  // (the last one's time, s)
  int askedVel_ = 0;  // (the key's velocity as it came, before the note's calibrated range: the trace)
  const char *ways_ = "", *startWays_ = "";  // (whose practised slurs, and whose starts, it plays: PJ_REED_KIN)
  const char* holesOf(int key) const;
  // Active fingering during wide clarinet glissando bends (PJ_CLAR_GLISS_BEND).
  int glissFing_ = -1;
};

}  // namespace pajupilli
