// A bagpipe's drone: a cylindrical pipe (cane or blackwood, a tuning slide)
// sounded by a single beating reed (an idioglot cane reed: a tongue cut in
// the tube's wall), fed by the bag's steady pressure, one fixed pitch.
//
// Closed at the reed, open at the top: a quarter-wave pipe, its odd
// harmonics strong (the drone's buzzing, clarinet-like tone). As a digital
// waveguide (the reed as a pressure-controlled reflection, the classic
// McIntyre-Schumacher-Woodhouse clarinet form): one delay line for the
// round trip, the open end's reflection (inverting, losing the highs), the
// reed's reflection from the pressure across it, clipped as it closes. The
// tuning slide sets the length (a fractional delay), so a drone can be
// tuned to any pitch below the chanter's.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "rng.h"

namespace pajupilli {

class DronePipe {
 public:
  void start(double fs, double hz, uint64_t seed) {
    fs_ = fs;
    // The top's losses: brighter for a short (tenor) pipe than a long (bass).
    lpA_ = float(std::clamp(0.35 + 0.0004 * hz, 0.35, 0.75));
    // The round trip of a quarter-wave pipe is half the period, less the
    // low-pass's own delay at the pitch (the slide set so it sounds in tune).
    const double w = 2 * M_PI * hz / fs, b = 1 - lpA_;
    const double lpDelay = std::atan2(b * std::sin(w), 1 - b * std::cos(w)) / w;
    const double d = fs / hz / 2 - lpDelay;
    n_ = std::max(4, int(std::ceil(d)) + 2);
    line_.assign(n_, 0.0f);
    frac_ = float(d);
    w_ = 0;
    lp_ = 0;
    on_ = true;
    level_ = tail_ = 0;
    topA_ = 1 - std::exp(-2 * M_PI * 5 / fs);
    top_ = 0;
    rng_.reseed(seed);
  }
  void stop() { on_ = false; }
  // (until what leaves the top has died away too: the steady pressure under it goes slower than the bag's air, and the drone was
  // cut off with it still there, a step, until 2026-12-26)
  bool sounding() const { return on_ || level_ > 1e-4f || tail_ > 1e-5f; }
  // One sample: the bag's pressure (0 .. 1, the reed's own scale).
  float sample(float bag) {
    if (n_ == 0) return 0;
    // The bag's air comes on (the reed starts, ~40 ms) and goes (~25 ms).
    level_ += (on_ ? 1.0f / (0.04f * float(fs_)) : -1.0f / (0.025f * float(fs_)));
    level_ = std::clamp(level_, 0.0f, 1.0f);
    // Read the round trip (linear interpolation of the fractional delay).
    float rp = float(w_) - frac_;
    while (rp < 0) rp += float(n_);
    const int i0 = int(rp), i1 = (i0 + 1) % n_;
    const float a = rp - float(i0);
    const float back = line_[i0] * (1 - a) + line_[i1] * a;
    // The open top: inverting, the highs lost (a one-pole low-pass).
    lp_ += lpA_ * (back - lp_);
    const float refl = -0.96f * lp_;
    // The reed: its reflection from the pressure across it (the bag minus
    // the bore's), clipped as the tongue closes onto the tube.
    const float noise = 0.004f * rng_.uniform();
    const float pm = bag * level_ * (1 + noise);
    const float dp = refl - pm;
    const float r = std::clamp(0.7f - 0.3f * dp, -1.0f, 1.0f);
    const float in = pm + dp * r;
    line_[w_] = in;
    w_ = (w_ + 1) % n_;
    // What leaves the top: the bag's steady pressure stays in the pipe (the air flows through it,
    // nothing is radiated by a steady flow); only the changes are heard. A first-order high-pass at
    // ~5 Hz, as the chanter's output (Tube::finish): the lowest drone's A1 0.04 dB down.
    top_ += topA_ * (double(back) - top_);
    const float y = float(back - top_);
    tail_ = std::max(std::fabs(y), tail_ * 0.999f);
    return y;
  }

 private:
  double fs_ = 48000;
  std::vector<float> line_;
  int n_ = 0, w_ = 0;
  float frac_ = 0, lp_ = 0, lpA_ = 0.5f, level_ = 0, tail_ = 0;
  double topA_ = 0, top_ = 0;  // the steady pressure under the sound (a one-pole's state)
  bool on_ = false;
  Rng rng_;
};

}  // namespace pajupilli
