// The other instruments that move in the room with their players (the owner, 2026-12-24: "make music box, accordion, harmonica,
// tango accordion ... tinkle bell, agogo, woodblock, guitar fret noise, bird tweet, helicopter, gunshot, applause movable"), after
// the guitars and the banjo (src/lapsway.h): how far each goes and turns, and how its highs beam (kMoves); and the ways of what no
// player holds: a bird from perch to perch, a helicopter on its circle, a gun between its shots.
// The bowed strings change place in src/bassinst.cc (BassModel::turnStep), the brass in src/hornplayer.cc, the singers, saxophones
// and simple pipes where they turn (Performer::project). PJ_BODY_MOVE=0: all of these as before; PJ_AIM scales them (0: held still).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>

#include "knob.h"
#include "lapsway.h"
#include "rng.h"

namespace pajupilli {

inline bool bodiesMove() {
  static const bool kOn = knob("PJ_BODY_MOVE", 1) > 0;
  return kOn;
}

struct PlayerMove {
  const char* name;
  LapSway::Way way;                 // (m; degrees; whether a held note keeps the player going)
  double fc1, n1, fc2, n2, low;     // (Tube::beamOn: the highs' two bands and their orders, the lows' lobe)
};

inline const PlayerMove* playerMove(const char* name) {
  // (how far: estimates by how each is held, not measured: in the hands 6-8 cm, against the chest or on the knee 5, on a table or
  // the lap 3-4; a crowd's middle 10)
  static const PlayerMove kMoves[] = {
      {"music-box", {0.03, 8, 4, false}, 1500, 1, 4000, 2, 0.1},
      {"accordion", {0.05, 8, 4, true}, 900, 1, 2800, 2.5, 0.15},
      {"bandoneon", {0.05, 8, 6, true}, 900, 1, 2800, 2.5, 0.15},
      {"harmonica", {0.04, 12, 6, true}, 1200, 1.5, 3500, 3.5, 0.15},
      {"sitar", {0.03, 5, 3, false}, 700, 1, 2500, 2.5, 0.15},
      {"shamisen", {0.05, 8, 5, false}, 900, 1.5, 3000, 3, 0.2},
      {"kalimba", {0.06, 10, 6, false}, 1000, 1, 3000, 2, 0.1},
      {"mbira", {0.06, 10, 6, false}, 1000, 1, 3000, 2, 0.1},
      {"bagpipe", {0.05, 10, 3, true}, 1200, 1, 3500, 2.5, 0.1},
      {"shehnai", {0.09, 9, 8, true}, 1400, 3, 3200, 7, 0},
      {"tinkle-bell", {0.06, 12, 8, false}, 2000, 1, 5000, 2, 0},
      {"agogo", {0.08, 12, 8, false}, 1000, 1, 3000, 2.5, 0.1},
      {"woodblock", {0.06, 10, 6, false}, 1000, 1, 3000, 2.5, 0.1},
      {"fret-noise", {0.036, 6, 5, false}, 700, 1, 2500, 2.5, 0.15},
      {"applause", {0.10, 6, 2, true}, 1000, 0.5, 3000, 1, 0},
      {"synth-strings-1", {0.05, 7, 4, true}, 1500, 1.5, 4000, 4, 0.15},
      {"synth-strings-2", {0.05, 7, 4, true}, 1500, 1.5, 4000, 4, 0.15},
      {"synth-brass-1", {0.05, 7, 4, true}, 1500, 1.5, 4000, 4, 0.15},
      {"synth-brass-2", {0.05, 7, 4, true}, 1500, 1.5, 4000, 4, 0.15},
  };
  for (const PlayerMove& m : kMoves)
    if (std::strcmp(m.name, name) == 0) return &m;
  return nullptr;
}

// A small bird: silent for a moment, it hops to another perch, within a metre of the first; it faces another way for each song.
class BirdHops : public Mover {
 public:
  explicit BirdHops(uint64_t seed) : rng_(seed), scale_(std::clamp(knob("PJ_AIM", 1), 0.0, 3.0)) {}
  const LapPose& step(double dt, double power, bool, bool) override {
    if (!(dt > 0)) return pose_;
    if (!std::isfinite(power) || power < 0) power = 0;
    loud_ = std::max(power, loud_ * std::exp(-dt / 5.0));
    quiet_ = power > 1e-4 * loud_ && power > 1e-12 ? 0 : quiet_ + dt;
    if (quiet_ == 0) sung_ = true;
    if (sung_ && quiet_ > 0.3) {
      sung_ = false;
      for (int i = 0; i < 4; ++i) from_[i] = at_[i];
      to_[0] = rng_.sym(), to_[1] = 0.6 * rng_.sym(), to_[2] = 0.4 * rng_.sym(), to_[3] = 40 * M_PI / 180 * rng_.sym();
      hop_ = 0;
      const double d = std::sqrt((to_[0] - at_[0]) * (to_[0] - at_[0]) + (to_[1] - at_[1]) * (to_[1] - at_[1]) + (to_[2] - at_[2]) * (to_[2] - at_[2]));
      takes_ = 0.12 + 0.25 * d;
    }
    if (hop_ < takes_) {
      hop_ = std::min(hop_ + dt, takes_);
      const double u = hop_ / takes_, s = u * u * (3 - 2 * u);
      for (int i = 0; i < 4; ++i) at_[i] = from_[i] + (to_[i] - from_[i]) * s;
      pose_.lift = scale_ * (at_[2] + 0.1 * std::sin(M_PI * u));
    }
    pose_.side = scale_ * at_[0], pose_.ahead = scale_ * at_[1], pose_.turn = scale_ * at_[3];
    return pose_;
  }

 private:
  Rng rng_;
  double scale_, loud_ = 0, quiet_ = 0, hop_ = 0, takes_ = 0, from_[4] = {}, to_[4] = {}, at_[4] = {};
  bool sung_ = false;
};

// The helicopter's place in the room follows the circle it flies already (src/sfx.cc kHeli: its Doppler, level and air): its bearing
// up to 2.5 m to a side, nearer and farther by 1.5 m, so that the walls answer from where it is.
class HelicopterFlight : public Mover {
 public:
  // where: across and ahead of the listener (m), false on the ground.
  explicit HelicopterFlight(std::function<bool(double*, double*)> where) : where_(std::move(where)), scale_(std::clamp(knob("PJ_AIM", 1), 0.0, 3.0)) {}
  const LapPose& step(double dt, double, bool, bool) override {
    double x = 0, z = 0;
    if (!(dt > 0) || !where_(&x, &z)) return pose_;
    const double r = std::max(1.0, std::hypot(x, z)), to[2] = {2.5 * x / r, std::clamp(1.5 * (100 - r) / 60, -1.5, 1.5)};
    if (!flying_) at_[0] = to[0], at_[1] = to[1], flying_ = true;  // (a new flight begins silent, where it is)
    const double a = 1 - std::exp(-dt / 0.3);
    for (int i = 0; i < 2; ++i) at_[i] += a * (to[i] - at_[i]);
    pose_.side = scale_ * at_[0], pose_.ahead = scale_ * at_[1];
    return pose_;
  }

 private:
  std::function<bool(double*, double*)> where_;
  double scale_, at_[2] = {0, 0};
  bool flying_ = false;
};

// A gun: the recoil lifts the muzzle and pushes it back; before the next shot the shooter has stepped and aims elsewhere.
class GunStance : public Mover {
 public:
  explicit GunStance(uint64_t seed) : rng_(seed), scale_(std::clamp(knob("PJ_AIM", 1), 0.0, 3.0)) {}
  const LapPose& step(double dt, double power, bool, bool) override {
    if (!(dt > 0)) return pose_;
    if (!std::isfinite(power) || power < 0) power = 0;
    since_ += dt;
    if (power > 20 * mean_ && power > 1e-9 && since_ > 0.15) since_ = 0, stepped_ = false;  // (a shot)
    mean_ += (1 - std::exp(-dt / 0.1)) * (power - mean_);
    if (!stepped_ && since_ > 0.35) {
      stepped_ = true;
      to_[0] = 0.3 * rng_.sym(), to_[1] = 0.3 * rng_.sym(), to_[2] = 20 * M_PI / 180 * rng_.sym();
    }
    const double a = 1 - std::exp(-dt / 0.2), kick = since_ < 2 ? (since_ / 0.05) * std::exp(1 - since_ / 0.05) : 0;
    for (int i = 0; i < 3; ++i) at_[i] += a * (to_[i] - at_[i]);
    pose_.side = scale_ * at_[0], pose_.ahead = scale_ * (at_[1] - 0.04 * kick), pose_.lift = scale_ * 0.03 * kick;
    pose_.turn = scale_ * at_[2], pose_.bow = -scale_ * 8 * M_PI / 180 * kick;
    return pose_;
  }

 private:
  Rng rng_;
  double scale_, since_ = 1e9, mean_ = 0, to_[3] = {}, at_[3] = {};
  bool stepped_ = true;
};

}  // namespace pajupilli
