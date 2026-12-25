// The free-reed instruments with a bellows (research/free_reeds.md §3, §4,
// §7): the accordion (General MIDI 22, -inst accordion) and the tango
// accordion, the bandoneón (GM 24, -inst bandoneon).
//
// Every key opens a pallet over its reeds' chamber; each reed set has two
// reeds on one plate (src/freereed.h), one speaking on the push, the other on
// the pull, each a little different. One bellows feeds them all: its
// pressure follows the arm (the key's velocity: how hard the player pushes,
// channel pressure on top; once a file sends CC 2, CC 2 alone), sags a little under the air a chord takes,
// and reverses now and then as the bellows run out, every few seconds,
// between notes if it can (the push reeds hand over to the pull reeds
// through a short gap as the pressure passes zero).
//
//   - Accordion: the right hand a French-style musette, three 8' sets, the
//     middle one in the cassotto (the tone chamber: its highs lowered), the
//     two outside it tuned apart by a few beats a second (PJ_ACC_BEAT);
//     the keys below C3 the bass, 16' + 8' in the cassotto.
//   - Bandoneón: two reeds an octave apart on each note (8' + 4', tuned
//     a pure octave), no cassotto, no musette; zinc plates nailed on (a
//     quicker, brighter attack), stiffer tongues and a harder arm (tango's
//     marcato); the sound out through the wooden reed blocks and end-plate
//     (darker: PJ_BN_BLOCK).
//   - Pitch bend down: the player pulls the bellows harder against a
//     pallet half shut, as on the accordion (EMS21: 10-35 cents down, the
//     level falling; never up): the duct's air heavier, the pressure higher.
//
// The reeds run at twice the output rate (their puffs are sharp), then a
// half-band filter brings them to 48 kHz. Bass reeds sound from the left
// (the bass box), the treble from the right.
#pragma once

#include <algorithm>
#include <vector>

#include "freereed.h"
#include "heldhands.h"
#include "performer.h"
#include "rng.h"
#include "tube.h"

namespace pajupilli {

bool accordionInstrument(const Instrument& inst);  // -inst accordion, bandoneon
// The next accordion built: its right hand's register, "musette" (or "") or "dry" (PJ_ACC_REG wins); the file
// player's choice by the piece, for the part's voices (it clears it after them).
void accordionNextRegister(const char* reg);

class AccordionModel : public Tube {
 public:
  explicit AccordionModel(const Instrument& inst);
  static constexpr int kLo = 24, kHi = 108;
  static constexpr int kBaseKeys = kHi - kLo + 1;
  static constexpr int kStradChord0 = kBaseKeys;       // 12 Stradella chord buttons folded into F3..E4 (MIDI 53..64)
  static constexpr int kStradBass0 = kBaseKeys + 12;   // 12 Stradella bass octave/counterbass punch reeds (MIDI 48..59)
  void press(int midi, int velocity);
  void pressStradella(int midi, int velocity, bool chord, bool silentKnock = false);
  void releaseStradella(int midi, bool chord, bool silentKnock = false);
  void voiceKey(int midi, double db);
  void release(int midi, bool silentKnock = false);
  // The arm: the bellows' pressure (Pa) it aims for, and how fast it gets
  // there (s).
  void setArm(double pa, double tau) { armP_ = pa; armTau_ = tau; }
  void setArmPressure(double pa) { armP_ = pa; }
  // Pitch bend (-1 .. 0: how hard the pallet is choked and the bellows pushed).
  void setBend(double b) { bend_ = b; }
  bool asleep() const;
  bool anyKey() const;
  double bellows() const { return pb_; }
  int direction() const { return dir_; }
  void reverse() { dir_ = -dir_; }
  void setDirection(int d) { dir_ = d; }
  // The air the sounding reeds pass (m^3/s, the last sample's): what empties or fills the bellows.
  double air() const { return flow_; }
  double testResponse() const override { return last_; }
  void seed(unsigned s) override {
    Tube::seed(s);
    act_.reseed(streamSeed(Stream::kAccordionAction, s));
  }
  const float* takeSide(int n) override;
  void resetAir() override;

 private:
  struct Key {
    std::vector<FreeReed> reeds;  // per set: push, pull
    std::vector<uint8_t> group;   // per reed: the cassotto (1) or not (0)
    double open = 0;              // the pallet, 0 shut .. 1
    double speed = 1 / 0.004;     // its stroke (1/s)
    bool down = false;
    float pan = 0;
    float voice = 1;  // (the reeds' voicing: their sound's gain, -play's key level)
    std::vector<float> reach;  // per reed: how far a bend pulls it (1 to G5, none from C6, by its own pitch)
  };
  // The action's noises (PJ_ACC_ACTION): a key's stop, a pallet shutting on its leather, the valves turning
  // over with the air: each a short burst of noise rung through its part's resonance, from the key's place.
  struct Knock {
    double amp = 0, decay = 0;  // (the envelope, at 2x)
    double b0 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;  // (a two-pole resonance)
    float pan = 0;
  };
  void knock(double amp, double hz, double q, double ms, float pan);
  std::vector<Knock> knocks_;
  Rng act_{streamSeed(Stream::kAccordionAction)};
  int lastDir_ = 1;
  bool lastLeft_ = false;  // (the bandoneón: the last key's box)
  void controlStep() override {}
  float sample() override;
  float half(float* hist, int& pos, float x0, float x1);
  std::vector<Key> keys_;
  std::vector<int> active_;
  int stradHold_[24] = {};  // reference counts for the 12 chord + 12 bass Stradella buttons
  bool bandoneon_, dry_ = false, stradella_ = false;
  double fs2_;
  int dir_ = 1;
  double pb_ = 0, armP_ = 0, armTau_ = 0.03, bend_ = 0, flow_ = 0;
  // The radiation's filters (at 2x): the cassotto's low-pass, the grille's,
  // the pull side's (the reeds sounding into the bellows); the bandoneón's
  // reed blocks and box.
  double cass1_ = 0, cass2_ = 0, grille_ = 0, pull_ = 0, pullS_ = 0, block_ = 0, valve_ = 0;
  double aCass_, aGrille_, aPull_, aBlock_ = 1;
  static constexpr int kHalf = 48;
  float histM_[2 * kHalf] = {}, histS_[2 * kHalf] = {};
  int posM_ = 0, posS_ = 0;
  float hb_[kHalf];
  float last_ = 0;
  std::vector<float> side_, sideOut_;
};

class AccordionPlayer : public Performer, public HeldHands {
 public:
  bool heldNow(std::vector<float>* v) const override {  // (-out_mp4)
    *v = {float(pos_), float(m_.direction()), float(m_.bellows())};
    return true;
  }
  double bendCents() const override { return 0; }  // (the wheel the bellows' bend down, not cents)
  explicit AccordionPlayer(AccordionModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  // Sustain pedal (CC 64, PJ_ACC_HOLD=1): holds released keys open until pedal lifts; 0: no-op.
  void setHold(bool h) override;
  void seed(unsigned s) override {
    rng_.reseed((uint64_t(4242) << 32) | s);  // (kept: src/rng.h)
    vib_.seed(s);
  }
  // CC 2: the arm itself, in place of the keys' velocity, from the first one on.
  // (the key's level its reeds' voicing, the bellows the file's velocity; PJ_ACC_VOICEKEYS=0: as before)
  bool voicesKeys() const override;
  void voiceKey(int midi, double db) override { m_.voiceKey(midi, db); }
  bool breathController(double x) override {
    bellowsCtl_ = std::clamp(x, 0.0, 1.0);
    return true;
  }

 private:
  double pressure(int velocity) const;
  double bellowsCtl_ = -1;  // (CC 2, 0..1; < 0: none sent, the keys' velocity and pressure)
  AccordionModel& m_;
  bool bandoneon_;
  bool down_[128] = {};
  bool sustained_[128] = {};
  uint8_t keyMode_[128] = {};  // 0 normal manual, 1 Stradella chord button, 2 Stradella bass (+ counterbass punch)
  int held_ = 0;
  int vel_ = 80;
  int lastOnKey_ = -1, lastOnVel_ = 80;
  double lastBassAt_ = -1e9;
  bool stradellaSeen_ = false;
  double lastStradellaChordAt_ = -1e9;  // (now_ of the last chord key sent to the Stradella buttons)
  int bodyVel_ = 0;        // (a held part's accent the attack's, bodyNext: the arm eases to this after it)
  double bodyIn_ = -1;     // (... in so many s)
  // Tango's marcato (tangoPiece()): the arm's pressure x armX_ (the push, the drag), let down to x marcatoP_ in so many
  // s (marcatoIn_, over marcatoTau_), its keys let go in so many s (marcatoKeys_).
  double marcatoIn_ = -1, marcatoTau_ = 0.04, marcatoP_ = 1, armX_ = 1, dragLeft_ = -1, dragLen_ = 0, dragFrom_ = 1, pushX_ = 1, pushS_ = 0, marcatoOff_ = -1, marcatoAt_ = -1e9, keyAt_[128] = {};
  bool marcatoKeys_[128] = {};
  int keyVel_[128] = {};  // (each held key's velocity)
  void easeArm();
  double travel_ = 0, travelMax_ = 3.5, lastOff_ = -1e9;
  // The bellows by the air (PJ_ACC_BELLOWS): how far open (0 closed .. 1 fully open), where this stroke is to turn
  // (the player's, short of the end), and the time of the last key let go (the bandoneón's valve in the rests).
  bool airBellows() const;
  void turnBellows();
  double pos_ = 0.5, turnAt_ = 0.9;
  Vibrato vib_;
  double vibNow_ = 0, vibT_ = 10.0;
  Rng rng_{4242};  // (kept: src/rng.h)
  double urand() { return rng_.unit(); }
};

}  // namespace pajupilli
