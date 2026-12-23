// The reed electric piano 200/200A (-inst electric-piano-reed; research/electric_pianos.md section 4).
//
// Per key (A1 .. C7, 64 keys):
//   - The reed: hardened spring steel clamped at one end with a lead-solder tuning mass at the tip,
//     modeled as two modes (fundamental f0, and tip-mass second mode at ~10..14 x f0 decaying fast).
//   - The hammer: miniature grand-like maple hammer with felt tip, Hunt-Crossley contact.
//   - The damper: felt damper engaging on key return (half-pedal supported).
//   - The electrostatic pickup: high-voltage plate with a slot per reed,
//     C(x) = Cr / (1 + u^2 + a*u), u = (x + x0) / w; asymmetric slot geometry gives a sweet
//     vibraphone-like tone at soft touch and an asymmetric bark when played hard.
//   - The reed bar node: all reeds' currents sum into C_b = 240 pF with R = 680 kOhm (f_c ~ 975 Hz).
//     PJ_REEDPIANO_PICKUP=0: the pickup as before this reading of it.
//   - 200A tremolo: LED/LDR at 5.7 Hz (5.5-6 Hz).
//   - The preamplifier's asymmetric soft clipping, and the 200A's own two oval speakers: 120 Hz high-pass, presence at
//     2.8 kHz, a roll-off at 5.8 kHz. PJ_REEDPIANO_SPEAKER=0: the line out, neither of them.
#pragma once

#include <memory>
#include <vector>

#include "performer.h"
#include "tube.h"

namespace pajupilli {

bool reedpiano(const Instrument& inst);  // -inst electric-piano-reed

class ReedPianoModel : public Tube {
 public:
  static constexpr int kLowest = 33, kKeys = 64;  // A1 .. C7
  explicit ReedPianoModel(const Instrument& inst);
  void strike(int key, double speed);
  void damp(int key, bool on, double press = 1);
  void setBend(double cents) { bend_ = std::exp2(cents / 1200); }
  void setTremolo(double rateHz, double depth) { tremRate_ = rateHz; tremDepth_ = depth; }
  bool asleep() const { return awake_ == 0; }
  double testResponse() const override { return last_; }
  void resetAir() override;

 private:
  void controlStep() override {}
  float sample() override;
  struct Mode {
    double re = 0, im = 0;
    double c = 1, s = 0, d = 1;
    double cs = 1, ss = 0, ds = 1;
    double w = 0, phiS = 0, mass = 0;
    double w0 = 0, sigma = 0;
  };
  struct Key {
    int nm = 0;
    Mode m[2];
    double w = 1e-3, x0 = 0.25e-3, asym = 0.25, sens = 1;
    double damp = 0, dampOn = 0, dampTarget = 1;
    double bent = 1;
    bool hammer = false;
    double xh = 0, vh = 0, k = 0, alpha = 2.5, mu = 0.5, M = 0.005;
    int hammerT = 0;
    double action = 1;
    bool awake = false;
    int quiet = 0;
  };
  void rotate(Mode& m, bool sub);
  // One substep of the hammer against the reed (the calibration's blows and the play's are the same one): true while they
  // touch. What the hammer does once they part is the caller's.
  bool contactStep(Key& K, double dts);
  void retune(Key& K, double bend);
  std::vector<Key> keys_;
  int awake_ = 0;
  double dt_;
  double bend_ = 1;
  double dampStep_ = 0;
  double barV_ = 0, barDecay_ = 0, barScale_ = 1;
  double hpX_ = 0, hpY_ = 0;
  double dcX_ = 0, dcY_ = 0;
  double tremRate_ = 5.7, tremDepth_ = 0.35, tremPh_ = 0, ldr_ = 1;
  bool speaker_ = true;
  struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double run(double x) {
      const double y = b0 * x + z1;
      z1 = b1 * x - a1 * y + z2;
      z2 = b2 * x - a2 * y;
      return y;
    }
    void reset() { z1 = z2 = 0; }
  };
  Biquad spk_[3];
  float last_ = 0;
};

class ReedPianoPlayer : public Performer {
 public:
  explicit ReedPianoPlayer(ReedPianoModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override;
  void sustainPedal(int cc) override;
  void seed(unsigned) override {}
  bool setKnob(int k, double x) override;

 private:
  ReedPianoModel& m_;
  bool keyDown_[128] = {};
  double rate_ = -1, depth_ = -1;
  double press_ = 1;
};

}  // namespace pajupilli
