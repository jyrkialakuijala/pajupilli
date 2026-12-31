// A finger snap. The middle finger, pressed against the thumb, slips off it and is thrown at the palm in about 7 ms (Acharya, Challita, Ilton and Bhamla, "The
// ultrafast snap of a finger is mediated by skin friction", J. R. Soc. Interface 18, 2021), and lands in the hollow between the ring finger and the ball of the
// thumb. What is heard is that hollow: a little air (a spring) shut in at once and pushed out through the gap that stays (a mass). It rings at its own pitch,
// about 2 to 3 kHz here, and the skin and the jet's loss stop it in a few cycles. Under it, much softer: the skin's slip, the jet's hiss, the finger's flesh.
// The hand may sway as its singer does, 0.25 m, once from left to right and back in a bar: a snap on two is at its left end, one on four at its right, and no two are quite
// in one place, nor turned quite the same way.
// As the hand clap's hands (../src/clap.h), smaller and faster. The pitch follows from the sizes; no measurement of real snaps stands behind them.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>

#include "../src/rng.h"

namespace swing {

class Fingers {
 public:
  static constexpr double kThrown = 0.007;  // s from the slip to the palm
  // small: 0 a large hand .. 1 a small one, whose hollow is smaller and higher
  Fingers(uint64_t seed, double small) : rng_(seed) {
    pad_ = 3.4e-4 * (1 - 0.25 * small) * (1 + 0.06 * rng_.sym());       // m^2, the finger that lands
    hollow_ = 1.75e-6 * (1 - 0.40 * small) * (1 + 0.12 * rng_.sym());   // m^3
    gap_ = 3.4e-5 * (1 - 0.15 * small) * (1 + 0.10 * rng_.sym());       // m^2
    habit_ = rng_.sym();
  }
  double habit() const { return habit_; }  // (-1 .. 1: early or late among the others)
  // Where the hand is and where its hollow faces, for Room::setParts: m from the mouth (to the listener's right, towards the listener, up), and a unit vector
  // with how much it favours that way.
  const std::array<float, 3>& at() const { return at_; }
  const std::array<float, 4>& faces() const { return faces_; }
  void sway(double beat, double much) {  // (beats into the bar; 1: 0.25 m from end to end, as it is swayed, 0: it stays, but for a centimetre or two)
    const double turn = -std::sin(0.5 * M_PI * beat + 0.15 * rng_.sym()) * much, side = turn * (0.125 + 0.015 * habit_ + 0.015 * rng_.sym());
    at_ = {float(side + 0.012 * rng_.sym()), float(0.30 + 0.02 * rng_.sym()), float(-0.28 + 0.03 * turn * turn + 0.02 * rng_.sym())};  // (as the forearm swings: higher at its ends)
    const double turned = 0.6 * turn + 0.10 * rng_.sym();
    faces_ = {float(0.98 * std::sin(turned)), float(0.98 * std::cos(turned)), 0.199f, 0.6f};
  }
  void snap(double level) {                // (1: a firm one)
    speed_ = 5 * std::cbrt(std::clamp(level, 0.0, 2.0)) * (1 + 0.04 * rng_.sym());
    volume_ = hollow_ * (1 + 0.07 * rng_.sym()), loud_ = level, lies_ = false, soft_ = std::pow(std::max(level, 0.0), 2.0 / 3);  // (never closed twice the same)
    t_ = 0, x_ = 0.5 * speed_ * kThrown, v_ = 0, p_ = flow_ = was_ = 0, on_ = true;
  }
  void add(float* y, int n, float gain) {
    if (!on_) return;
    for (int k = 0; k < n && on_; ++k) y[k] += gain * float(step());
  }

 private:
  static constexpr double kFs = 48000, kRho = 1.2, kStiff = 1.4 * 101325;  // (Hz; kg/m^3; Pa, the air's)
  static constexpr int kSteps = 4;
  static constexpr double kLasts = 0.080;  // s
  struct Band { double a = 0, b = 0; double run(double x, double hz, double k) {  // (a band-pass, 1 at its peak)
    const double g = std::tan(M_PI * hz / kFs), a1 = 1 / (1 + g * (g + k)), v3 = x - b, v1 = a1 * (a + g * v3), v2 = b + g * v1;
    a = 2 * v1 - a, b = 2 * v2 - b;
    return k * v1; } };

  double step() {
    const double dt = 1 / (kFs * kSteps);
    double air = 0, jet = 0, hit = 0;
    for (int s = 0; s < kSteps; ++s) {
      // The finger: thrown evenly faster, then stopped by the palm's flesh within a millisecond, and it stays there.
      double into = 0;
      if (x_ > 0 && !lies_) v_ += dt * speed_ / kThrown;
      else lies_ = true, into = v_ * dt / 0.00025, v_ -= into;
      hit += into;
      x_ -= dt * v_;
      const double open = gap_ + 0.05 * std::max(x_, 0.0), room = volume_ + pad_ * std::max(x_, 0.0), shuts = pad_ * v_;
      const double neck = 0.007 + 0.6 * std::sqrt(open), mass = kRho * neck / open;
      const double lost = mass * std::sqrt(kStiff * open / (room * kRho * neck)) / 5 + 0.5 * kRho * std::fabs(flow_) / (open * open);
      flow_ = (flow_ + dt * p_ / mass) / (1 + dt * lost / mass);
      p_ += dt * kStiff / room * (shuts - flow_);
      const double u = flow_ / open, squeezed = flow_ - shuts;  // (the air merely pushed aside flows back behind the finger)
      air += kRho / (4 * M_PI) * (squeezed - was_) / dt / kSteps, was_ = squeezed;
      jet += 0.5 * kRho * u * u * std::sqrt(open) / kSteps;
    }
    const double slips = t_ < 0.4 * kThrown ? std::sin(M_PI * t_ / (0.4 * kThrown)) : 0;  // (skin on skin, till the finger is off the thumb)
    const double noise = rng_.sym();
    double y = air + hiss_.run(0.05 * jet * noise, 4200, 1.4) + slip_.run(0.05 * loud_ * slips * noise, 3000, 1.0);
    y += flesh_.run(0.9 * hit, 310, 0.5) + bone_.run(1.1 * hit, 1150, 0.35);
    t_ += 1 / kFs, y *= soft_;  // (as loud as asked: the speed alone makes little of it)
    const double left = kLasts - t_;
    if (left <= 0) on_ = false, hiss_ = slip_ = flesh_ = bone_ = Band{};
    return left < 0.01 ? y * std::max(left, 0.0) / 0.01 : y;
  }

  pajupilli::Rng rng_;
  std::array<float, 3> at_{0, 0.30f, -0.28f};
  std::array<float, 4> faces_{0, 0.98f, 0.199f, 0.6f};
  double pad_, hollow_, gap_, habit_;
  double speed_ = 0, volume_ = 1e-6, loud_ = 0, soft_ = 1, t_ = 0, x_ = 0, v_ = 0, p_ = 0, flow_ = 0, was_ = 0;
  bool on_ = false, lies_ = false;
  Band hiss_, slip_, flesh_, bone_;
};

}  // namespace swing
