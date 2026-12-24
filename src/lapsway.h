// How a seated player moves an acoustic guitar or a banjo as they play (the owner, 2026-12-24: "can all the acoustic guitars
// (nylon + steel) and banjo move in space"), after the seated bassoon and the trombone (src/heldaim.h kSeated).
//
//   - The body of the instrument sways from side to side with the player, a few centimetres at 0.13 .. 0.21 Hz, wider while they
//     play than between phrases; its top turns with it, a little behind, to one side of the audience and the other: the neck's
//     end, 0.6 m out, goes +-10 cm or so.
//   - It answers the playing: loud, the neck rises and the top lifts; soft, or into a phrase's end, the player bows over it.
// What is loud is read from the instrument's own finished sound by leaky integrators (its energy now against its own of the last
// ~10 s), so any plucked instrument can be moved so. The sound's place and its highs' beam follow (Tube::setBellPose); the neck's
// rise is a turn about the middle of the body, seen but not heard. PJ_AIM scales all of it (0: held still).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "knob.h"
#include "rng.h"

namespace pajupilli {

struct LapPose {
  // m from the rest: to the listener's right, towards the listener, up.
  double side = 0, ahead = 0, lift = 0;
  // radians: the top turned to the listener's right, bowed towards the floor, the neck raised.
  double turn = 0, bow = 0, neck = 0;
};

// What moves an instrument (Performer::moveWith): its pose, step by step, from its own sound.
class Mover {
 public:
  virtual ~Mover() = default;
  // dt s on; power: the mean square of the instrument's sound over them; starts, ending: the director's phrase.
  virtual const LapPose& step(double dt, double power, bool starts, bool ending) = 0;
  const LapPose& pose() const { return pose_; }
  // An instrument in two hands, each part its own way: part j of np placed (m; its lobe's direction with it) by the mover, from where
  // the model has it; false: all go together (Ensemble::carryParts).
  virtual bool place(int /*j*/, int /*np*/, float* /*at*/, float* /*lobe*/) const { return false; }

 protected:
  LapPose pose_;
};

class LapSway : public Mover {
 public:
  enum Kind { kNylon, kSteel, kBanjo };
  // Another instrument's way (src/movers.h): its reach (m), its turn and bow (degrees); held: a held note keeps the player going.
  struct Way { double reach, turn, bow; bool held; };
  LapSway(const Way& w, uint64_t seed) : LapSway(kNylon, seed) {
    reach_ = w.reach, turn_ = w.turn * M_PI / 180, bow_ = w.bow, held_ = w.held;
  }
  LapSway(Kind k, uint64_t seed) : rng_(seed) {
    reach_ = k == kNylon ? 0.036 : 0.048;
    turn_ = (k == kNylon ? 6.0 : k == kSteel ? 7.5 : 8.5) * M_PI / 180;
    scale_ = std::clamp(knob("PJ_AIM", 1), 0.0, 3.0);
    phase_ = 2 * M_PI * rng_.unit(), slow_ = 2 * M_PI * rng_.unit();
    rate_ = rateTo_ = 0.13 + 0.08 * rng_.unit();
  }

  const LapPose& step(double dt, double power, bool starts, bool ending) override {
    if (!(dt > 0)) return pose_;
    if (!std::isfinite(power) || power < 0) power = 0;
    auto leak = [dt](double* y, double x, double tau) { *y += (1 - std::exp(-dt / tau)) * (x - *y); };
    leak(&quick_, power, 0.015);
    leak(&before_, quick_, 0.10);
    leak(&now_, power, 0.30);
    leak(&usual_, std::max(now_, usual_), 0.5);
    leak(&usual_, now_, 10.0);
    since_ += dt;
    if (quick_ > 1.6 * before_ && quick_ > 0.003 * usual_ && quick_ > 1e-12) {  // (a stroke)
      if (since_ > 1.5 || (starts && !started_)) rateTo_ = 0.13 + 0.08 * rng_.unit();  // (a phrase its own pace)
      since_ = 0;
    }
    if (held_ && now_ > 0.003 * usual_ && now_ > 1e-12) since_ = std::min(since_, 0.5);
    started_ = starts;
    const bool on = since_ < 1.5;
    const double loud = usual_ > 1e-12 ? std::clamp(1 + 10 * std::log10(now_ / usual_ + 1e-9) / 18, 0.0, 1.0) : 0.5;
    leak(&rate_, rateTo_, 2.0);
    leak(&wide_, on ? 1.0 : 0.35, 1.2);
    phase_ = std::remainder(phase_ + 2 * M_PI * rate_ * dt, 2 * M_PI);
    slow_ = std::remainder(slow_ + 2 * M_PI * 0.071 * dt, 2 * M_PI);
    // (-1 bowed over it .. 1 lifted; twice over, as a body follows)
    const double to = (on ? 1.8 * (loud - 0.6) : -0.25) - (on && ending ? 0.7 : 0.0);
    leak(&lifted_[0], std::clamp(to, -1.0, 1.0), 0.35);
    leak(&lifted_[1], lifted_[0], 0.35);
    const double up = lifted_[1], s = wide_ * (0.8 * std::sin(phase_) + 0.2 * std::sin(slow_));
    pose_.side = scale_ * reach_ * s;
    pose_.ahead = scale_ * reach_ * (0.3 * wide_ * std::cos(phase_) - 0.35 * up);
    pose_.lift = scale_ * reach_ * 0.25 * up;
    pose_.turn = scale_ * turn_ * wide_ * (0.75 * std::sin(phase_ - 0.8) + 0.25 * std::sin(1.0 - slow_));
    pose_.bow = -scale_ * bow_ * M_PI / 180 * up;
    pose_.neck = scale_ * M_PI / 180 * (3.5 * up + 1.8 * wide_ * std::sin(phase_ + 1.2));
    return pose_;
  }

 private:
  Rng rng_;
  double bow_ = 5;
  bool held_ = false;
  double reach_, turn_, scale_ = 1;
  double phase_, slow_, rate_, rateTo_, wide_ = 0.35, since_ = 1e9, lifted_[2] = {0, 0};
  double quick_ = 0, before_ = 0, now_ = 0, usual_ = 0;
  bool started_ = false;
};

}  // namespace pajupilli
