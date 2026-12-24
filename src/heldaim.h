// How a player holding a wind moves it into the room as it plays (Tube::aimOn, setPose): the
// owner, 2026-11-28: "the minimum modulation that these instruments can do": an oboe, a clarinet
// or a recorder a small directional spiral, the sound projected more interestingly; a flute
// player sways a bit; the shakuhachi only up and down (its blowing is delicate), as a trumpet
// raises and lowers its bell.
//
//   - Every kind: the instrument lifts (towards the hall; a reed's bell the most, its highs beamed) as the playing grows loud, on an accent
//     and in the high register, and sinks into a phrase's end; between phrases it rests lower.
//   - kUpDown (the shakuhachi): only that.
//   - kFree (clarinet, oboe, recorder): around it the bell circles, a small ellipse (wider than
//     tall), its radius growing over a long note from about 1.5 to 7 degrees (a spiral outwards),
//     falling back between notes; each phrase its own speed (0.17 .. 0.28 turns a second) and sense.
//     (A tenor or a bass recorder, heavier in the hands or on its strap: a smaller one, setCircle.)
//   - kTransverse (the flute): the body sways, the flute and the face turning with it, 2 degrees,
//     growing to 5 over a long note, at 0.15 .. 0.25 Hz; the foot a little below the lips.
//   - kSeated (the bassoon; the owner, 2026-12-23: "the bassoon moves in the room, the top can move +-10 cm in normal
//     playing while sitting"): the boot hangs on the seat strap and stays, the player's upper body and the instrument
//     turn about it (Tube::foldOn, setSeated); stepSeated tells how far the bell has gone from its rest (m), reach_ at
//     the most: swaying from side to side, wider over a long note, a little forwards and back with it, up and back when
//     loud, accented or high, forwards into a phrase's end.
// The pose follows as a body moves: the lift in ~0.3 s twice over, the side in ~0.6 s twice over, so the circles and the
// sways come out smaller than the sizes above, which are what is aimed at: at 0.17 .. 0.28 turns a second the side
// reaches 0.71 .. 0.47 of them, the lift (0.7 of the side's) 0.91 .. 0.78, the circle near round. PJ_AIM
// scales the motion (0: held still).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

#include "knob.h"
#include "rng.h"

namespace pajupilli {

class HeldAim {
 public:
  enum Kind { kUpDown, kFree, kTransverse, kSeated };
  void setKind(Kind k, uint64_t seed) {
    kind_ = k;
    rng_.reseed(seed);
    scale_ = knob("PJ_AIM", 1);
    down_[0] = down_[1] = kind_ == kSeated ? 0 : rest();
    reach_ = std::clamp(knob("PJ_BASSOON_REACH", 0.10), 0.0, 0.4);
  }
  Kind kind() const { return kind_; }
  // The circling's width, x this.
  void setCircle(double x) { circle_ = x; }
  // A new phrase begins (a note after a rest, or after a phrase's end).
  void newPhrase() {
    rate_ = kind_ == kTransverse || kind_ == kSeated ? 0.15 + 0.1 * u01() : 0.17 + 0.11 * u01();
    if (u01() < 0.5) sense_ = -sense_;
  }
  // dt s on. on: a note sounding; loud 0 .. 1; high 0 .. 1 (the register); accent 0 .. 1;
  // ending: a phrase's last note; sinceOn: s into the note; sinceOff: s since the last ended.
  // The pose (radians: the axis below the horizontal, swung to the listener's right, the face).
  void step(double dt, bool on, double loud, double high, double accent, bool ending, double sinceOn, double sinceOff, double* down, double* side, double* turn) {
    constexpr double deg = M_PI / 180;
    double d = rest(), s = 0;
    if (on) {
      const double lift = kind_ == kTransverse ? 0.25 : 1.0;
      d = rest() - lift * ((kind_ == kFree ? 26 : 18) * deg * (loud - 0.5) + 6 * deg * high + 5 * deg * accent);
      if (ending) d += lift * 10 * deg * std::min(1.0, sinceOn / 0.8);  // (bowing into the phrase's end)
    }
    const bool held = !on && sinceOff < 1.5;  // (a short rest: held where it was)
    // (the circling or the sway: wider over a long note, settling between notes)
    const double grow = on ? std::clamp(sinceOn / 3, 0.0, 1.0) : 0.0;
    const double rTo = kind_ == kFree ? (on ? 1.5 + 5.5 * grow : 0.7) * circle_ * deg : kind_ == kTransverse ? (on ? 2 + 3 * grow : 1.5) * deg : 0.0;
    radius_ += (1 - std::exp(-dt / 0.8)) * (rTo - radius_);
    phase_ += 2 * M_PI * rate_ * sense_ * dt;
    if (phase_ > 2 * M_PI) phase_ -= 2 * M_PI;
    if (phase_ < 0) phase_ += 2 * M_PI;
    if (kind_ == kFree) {
      s += radius_ * std::cos(phase_);
      d += 0.7 * radius_ * std::sin(phase_);
    } else if (kind_ == kTransverse) {
      s += radius_ * std::sin(phase_);
    }
    const double lo = kind_ == kTransverse ? 0 : 28 * deg, hi = kind_ == kTransverse ? 20 * deg : 72 * deg;
    d = rest() + scale_ * (std::clamp(d, lo, hi) - rest());
    if (held) d = down_[0];  // (as posed, scaled already: fed through the scale again it ran away from PJ_AIM 1)
    s *= scale_;
    const double ad = 1 - std::exp(-dt / 0.3), as = 1 - std::exp(-dt / 0.6);
    down_[0] += ad * (d - down_[0]);
    down_[1] += ad * (down_[0] - down_[1]);
    side_[0] += as * (s - side_[0]);
    side_[1] += as * (side_[0] - side_[1]);
    *down = down_[1];
    *side = side_[1];
    *turn = kind_ == kTransverse ? side_[1] : 0.6 * side_[1];
  }

  // kSeated's: the bell's way from its rest (m), to the listener's right and ahead (towards the listener).
  void stepSeated(double dt, bool on, double loud, double high, double accent, bool ending, double sinceOn, double sinceOff, double* side, double* ahead) {
    double a = 0;
    if (on) {
      a = -0.5 * (1.6 * (loud - 0.5) + 0.3 * high + 0.3 * accent);
      if (ending) a += 0.6 * std::min(1.0, sinceOn / 0.8);
    } else if (sinceOff < 1.5) {
      a = lean_;  // (a short rest: held where it was)
    }
    lean_ = a;
    const double grow = on ? std::clamp(sinceOn / 3, 0.0, 1.0) : 0.0;
    radius_ += (1 - std::exp(-dt / 0.8)) * ((on ? 0.45 + 0.45 * grow : 0.2) - radius_);
    phase_ = std::remainder(phase_ + 2 * M_PI * rate_ * sense_ * dt, 2 * M_PI);
    // (what the body's two smoothers take at the sway's rate given back: the sizes here are those reached)
    const double wa = 2 * M_PI * rate_ * 0.3, ws = 2 * M_PI * rate_ * 0.6;
    const double s = radius_ * (1 + ws * ws) * std::sin(phase_), d = a + 0.35 * radius_ * (1 + wa * wa) * std::cos(phase_);
    const double ad = 1 - std::exp(-dt / 0.3), as = 1 - std::exp(-dt / 0.6);
    down_[0] += ad * (d - down_[0]);
    down_[1] += ad * (down_[0] - down_[1]);
    side_[0] += as * (s - side_[0]);
    side_[1] += as * (side_[0] - side_[1]);
    // (a soft stop at the reach, whichever way)
    const double r2 = side_[1] * side_[1] + down_[1] * down_[1], g = scale_ * reach_ / std::pow(1 + r2 * r2, 0.25);
    *side = g * side_[1];
    *ahead = g * down_[1];
  }

 private:
  double rest() const { return (kind_ == kTransverse ? 8.0 : kind_ == kFree ? 40.0 : 50.0) * M_PI / 180; }
  double u01() { return 0.5 * (rng_.uniform() + 1); }
  Kind kind_ = kUpDown;
  Rng rng_{streamSeed(Stream::kHeldAimUnset)};  // (setKind gives it its own)
  double scale_ = 1, circle_ = 1, rate_ = 0.22, sense_ = 1, phase_ = 0, radius_ = 0;
  double reach_ = 0.10, lean_ = 0;  // (kSeated: m; the lean aimed at, of the reach)
  double down_[2] = {0.873, 0.873}, side_[2] = {0, 0};
};

}  // namespace pajupilli
