// Valve amplifiers for a part of the mix: pajupilli's (../src/guitaramp.h: the stages with their grid currents and sagging supply, the
// tone stack, the power stage, the speaker and its cabinet), fed from a line instead of a pickup. Drive is how hard they are fed, the
// same measure of dirt for all of them; Blend how much of the part goes through. What comes out is as loud as what went in, so
// that it is heard for its sound: leaky integrators over the two powers.
#pragma once

#include <algorithm>
#include <cmath>
#include <memory>

#include "../src/guitaramp.h"

namespace beatbox {

enum AmpKind { kNoAmp, kCleanCombo, kBritish30, kCrunchStack, kHighGain, kBassStack, kFliptop, kAmpKinds };

inline pajupilli::GuitarAmp::Preset ampOf(int kind) {
  using G = pajupilli::GuitarAmp;
  G::Preset p = kind == kCleanCombo ? G::cleanCombo() : kind == kBritish30 ? G::british30() : kind == kCrunchStack ? G::crunchStack() : kind == kHighGain ? G::slo() : kind == kBassStack ? G::bassStack() : G::fliptopDi();
  p.hiss = p.hum = p.gateAt = p.gateDrop = p.compRatio = 0, p.studio = 0, p.blend = 0;  // (no noise, no gate, no compressor of theirs: the chain has its own)
  p.oversample = std::max(p.oversample, 2);
  return p;
}
// Volts at the input for a full-scale line at Drive's middle: where a sine 10 dB under it is a tenth harmonics (amps_test.cc).
constexpr float kFeed[kAmpKinds] = {0, 4.8f, 1.27f, 1.15f, 0.0258f, 1.83f, 3.94f};

class Amp {
 public:
  explicit Amp(double fs) : fs_(fs), slow_(float(1 - std::exp(-1 / (0.25 * fs)))), ease_(float(1 - std::exp(-1 / (0.01 * fs)))) {}
  void set(int kind) {
    if (kind == kind_) return;
    kind_ = kind, amp_.reset(), in_ = out_ = 0;
    if (!kind) return;
    amp_.reset(new pajupilli::GuitarAmp(fs_, ampOf(kind)));
    amp_->connect({1e-3, 600, 100e-12, 1e6}, 100e-12);  // (a line: flat)
  }
  int kind() const { return kind_; }
  static float feed(int kind, float drive) { return kFeed[kind] * std::exp2(8 * (std::clamp(drive, 0.0f, 1.0f) - 0.5f)); }
  void process(float* x, int n, float drive, float blend) {
    if (!amp_) return;
    const float to = feed(kind_, drive);
    for (int s = 0; s < n; ++s) {
      feed_ += ease_ * (to - feed_), blend_ += ease_ * (blend - blend_);
      const float dry = x[s];
      float wet = amp_->process(dry * feed_);
      if (!std::isfinite(wet)) amp_->reset(), wet = 0;
      in_ += slow_ * (dry * dry - in_), out_ += slow_ * (wet * wet - out_);
      const float up = out_ > 1e-12f ? std::min(1e3f, std::sqrt((in_ + 1e-10f) / (out_ + 1e-12f))) : 0;
      x[s] = dry + blend_ * (wet * up - dry);
    }
  }

 private:
  double fs_;
  float slow_, ease_, feed_ = 0, blend_ = 0, in_ = 0, out_ = 0;
  int kind_ = kNoAmp;
  std::unique_ptr<pajupilli::GuitarAmp> amp_;
};

}  // namespace beatbox
