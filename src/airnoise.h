// The sound of a wind player's breath taken in (Breathing.md 10): noise, through the mouth's corners
// with the throat open ("ho": ~350 Hz .. 2.4 kHz, opening with the flow), its level by the flow; it
// swells, and stops as the breath turns, where the note begins. Through the nose: softer, duller.
#pragma once

#include <algorithm>
#include <cmath>

#include "rng.h"

namespace pajupilli {

class AirNoise {
 public:
  // amp: the rms at its fullest, the flow's share in it.
  void start(double secs, double amp, bool nose, double fs) {
    len_ = std::clamp(secs, 0.05, 3.0);
    t_ = 0;
    fs_ = fs;
    nose_ = nose;
    amp_ = amp;
  }
  bool on() const { return t_ < len_; }
  float sample() {
    const double u = t_ / len_, turn = std::min(0.4, 0.025 / len_);  // (25 ms to turn the breath)
    t_ += 1 / fs_;
    const double env = u < 1 - turn ? std::sin(0.5 * M_PI * std::pow(u / (1 - turn), 0.7))
                                    : 0.5 * (1 + std::cos(M_PI * std::min(1.0, (u - 1 + turn) / turn)));
    const float hi = float(1 - std::exp(-2 * M_PI * (nose_ ? 900 + 500 * env : 1300 + 1100 * env) / fs_));
    const float lo = float(1 - std::exp(-2 * M_PI * (nose_ ? 250 : 350) / fs_));
    const float w = rng_.uniform();
    hi1_ += hi * (w - hi1_);
    hi2_ += hi * (hi1_ - hi2_);
    lo_ += lo * (hi2_ - lo_);
    return float(amp_ * env * kUnit()) * (hi2_ - lo_);
  }
  void seed(unsigned s) { rng_.reseed(familySeed((uint64_t(0xa1b0) << 32) | s, Stream::kAirNoise, s)); }

 private:
  // (the filters' rms at the fullest, inverted: measured at 48 kHz)
  double kUnit() const { return nose_ ? 9.7 : 7.2; }
  double len_ = 0, t_ = 1, fs_ = 48000, amp_ = 0;
  bool nose_ = false;
  float hi1_ = 0, hi2_ = 0, lo_ = 0;
  Rng rng_{0xa1b0};
};

}  // namespace pajupilli
