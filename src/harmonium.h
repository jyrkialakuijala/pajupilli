// The reed organ (General MIDI 21, -inst reed-organ; research/reed_organ.md §8): a pressure
// harmonium of the Mustel / Schiedmayer Kunstharmonium kind, the reeds blown (not sucked).
//
//   - The wind: two feeders trodden in turn fill the air space. With Expression (the default) the
//     reservoir is shut off and the feet's pressure is the reeds' pressure: the dynamics. The
//     feet aim at a pressure from the key's velocity (and CC2 / channel pressure), each stroke's
//     changeover a small dip; a heavy chord at ff takes more than the feeders give and sags it.
//     Expression off (PJ_HARM_EXPR=0): the reservoir's steady ~800 Pa.
//   - The reeds: brass tongues, each in its cell *downstream* (src/freereed.h, sampleDown): the
//     chest's wind through the reed into the cell, the cell out through the key's pallet. Rows
//     (stops), both halves of the keyboard (the split at E4/F4): 1 Cor anglais / Flûte 8' (front,
//     broad, with the Percussion hammer), 2 Bourdon / Clarinette 16' (front), 3 Clairon / Fifre 4'
//     (back), 4 Basson / Hautbois 8' (back, narrow); the treble's Voix céleste 8' (back, ~1.5
//     beats/s at A4). PJ_HARM_REG: default (1 + 4, Percussion), flute (1), celeste (1 + céleste),
//     grandjeu (1 2 3 4).
//   - The sound: the pallets' flow; the front rows through a gentle low-pass, the back rows under
//     the closed forte lids (darker, quieter); the bass a little left, the treble right.
//   - The sustain pedal holds the keys down. No pitch bend (fixed reeds).
#pragma once

#include <vector>

#include "freereed.h"
#include "performer.h"
#include "rng.h"
#include "streams.h"
#include "tube.h"

namespace pajupilli {

bool harmoniumInstrument(const Instrument& inst);  // -inst reed-organ
// The registration the next reed organ built draws (the file player's plan: "flute", "celeste", "grandjeu" or
// "default"; empty: as PJ_HARM_REG says, else the default). PJ_HARM_REG, when set, wins.
void harmoniumNextRegistration(const char* reg);

class HarmoniumModel : public Tube {
 public:
  explicit HarmoniumModel(const Instrument& inst);
  static constexpr int kLo = 36, kHi = 96;
  void press(int midi, int velocity);
  void release(int midi);
  void setFeet(double pa, double tau) { feetP_ = pa; feetTau_ = tau; }
  void setFeetPressure(double pa) { feetP_ = pa; }
  // The double expression (research/reed_organ.md 2.2 item 4, 8.1 item 3): each half of the keyboard (bass C2-E4,
  // treble F4-C7) its own chamber, its inlet valve regulating it to at most `pa` (the knee lever's opening: a
  // large value, the knee out, the half following the feet). The feet's pressure is the most either half gets.
  void setHalf(int h, double pa) { set_[h & 1] = pa; }
  static bool doubleExpression();
  static int halfOf(int midi);
  void voiceKey(int midi, double db);
  // The feet's tremolo (a file's mod wheel, 0..1): the treading made deliberately uneven, faster and deeper
  // (research/reed_organ.md 8.3, "CC1: the treading tremolo depth"; Karg-Elert's tremolo by the feet).
  void setTremolo(double w) { tremW_ = w; }
  void seedFeet(unsigned s) { feet_.reseed(streamSeed(Stream::kHarmoniumFeet, s)); if (s) tread_ = feet_.unit(); }
  bool expression() const { return expression_; }
  double wind() const { return pL_; }
  double halfWind(int h) const { return pH_[h & 1]; }
  bool asleep() const { return active_.empty(); }
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override;
  void resetAir() override;

 private:
  struct Key {
    std::vector<FreeReed> reeds;
    std::vector<uint8_t> back;    // per reed: a back row (under the lids)
    std::vector<double> q;        // per reed: its pallet's damping (the cell's Q)
    std::vector<double> kick;     // per reed: the hammer's start (m/s at full velocity; 0: none)
    std::vector<double> area;     // per reed: its own pallet's area (m^2)
    double open = 0, speed = 250;
    double again = 0;             // (s left of the pallet's shutting before it is struck again)
    int againVel = 0;
    bool down = false;
    int half = 0;                 // (0 bass, 1 treble: its chamber)
    float pan = 0;
    // The Percussion hammer's own felt thump (8.1 item 6): one sine period (the derivative of the hammer's
    // raised-cosine push on the air), its length and amplitude; pos counts the samples (2x rate).
    double tickAmp = 0, tickLen = 0, tickPos = 1e9;
    float voice = 1;  // (the reeds' voicing: their sound's gain, -play's key level)
  };
  void hammer(Key& k, int velocity);
  void controlStep() override {}
  float sample() override;
  std::vector<Key> keys_;
  std::vector<int> active_;
  double fs2_;
  bool expression_;
  double feetP_ = 0, feetTau_ = 0.05, pL_ = 0, use_ = 0, tread_ = 0, tremW_ = 0, tremNow_ = 0, useAvg_ = 0;
  double set_[2] = {1e9, 1e9}, pH_[2] = {0, 0};
  Rng feet_{streamSeed(Stream::kHarmoniumFeet)};  // (the strokes' unevenness)
  double strokeW_[2][2] = {{0, 0}, {0, 0}}, strokeLen_ = 1, strokeDepth_ = 1;
  bool leftFoot_ = false;
  int forte_ = 0;            // the forte lids: 0 shut, 1 expressif (lifted by the wind), 2 fixe (open)
  bool metaphone_ = false;   // the shutters under the lids closed
  double lid_[2] = {0, 0}, meta_[2] = {0, 0}, aLid_ = 0, aMeta_ = 0;
  long dbgN_ = 0;
  double sFront_ = 0, sFront2_ = 0, sBack1_ = 0, sBack2_ = 0, sMeta_[2] = {0, 0};  // (the side's own way out)
  double front_ = 0, front2_ = 0, back1_ = 0, back2_ = 0, aFront_, aBack_;
  HalfBand downM_, downS_;
  float last_ = 0;
  std::vector<float> side_, sideOut_;
};

class HarmoniumPlayer : public Performer {
 public:
  explicit HarmoniumPlayer(HarmoniumModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  // (the key's level its reeds' voicing, the wind the file's velocity; PJ_HARMONIUM_VOICEKEYS=0: the key's level
  // a change of its velocity, the wind of every sounding key with it, as before)
  bool voicesKeys() const override;
  void voiceKey(int midi, double db) override { m_.voiceKey(midi, db); }
  // CC 2: the feet themselves, in place of the keys' velocity, from the first one on.
  bool breathController(double x) override;
  void seed(unsigned s) override { m_.seedFeet(s); }
  // The file's CC 11 (0 .. 1): the share of the keys' asking the feet tread.
  void setSwell(double x) { swell_ = std::clamp(x, 0.0, 1.0); }

 private:
  double pressure(int velocity) const;
  double swell_ = 1, rest_ = 1e9;  // (setSwell; s since the last key was let go)
  double feetCtl_ = -1;  // (CC 2, 0..1; < 0: none sent, the keys' velocity and pressure)
  HarmoniumModel& m_;
  bool down_[128] = {}, sustained_[128] = {};
  int held_ = 0, vel_[2] = {80, 80}, feetVel_ = 80;  // (vel_: each half's wind, the knee's; feetVel_: the feet's)
  int keyVel_[128] = {};  // (each sounding key's velocity: the feet tread for the loudest)
  int half(int midi) const;  // (0 without the double expression: one wind)
  int windVel(int h);
  bool sounds(int h);
  void easeWind();         // the loudest key still sounding (held or kept by the hold); 0: none
  double knee(int h) const;  // the half's regulated pressure (Pa; large: the knee out)
};

}  // namespace pajupilli
