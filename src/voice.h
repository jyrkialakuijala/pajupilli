// One instrument ready to play at 48 kHz: the model at its own rate (piccolo
// 96 kHz, alto flute 36 kHz, bass flute 24 kHz, ...), its player, and a
// polyphase resampler to the output rate.
#pragma once

#include <memory>
#include <vector>

#include "performer.h"
#include "tube.h"

namespace pajupilli {

// Rational L/M resampler: Kaiser-windowed sinc, 32 taps per phase at the
// input rate (latency 16 input samples: 0.17 ms piccolo .. 0.67 ms bass).
class Resampler {
 public:
  Resampler(int inRate, int outRate);
  bool identity() const { return L_ == M_; }
  // Inputs needed for the next n outputs (0 for n <= 0, which process() takes as nothing to do).
  int needed(int n) const;
  // Consume `needed(n)` inputs from `in`, write n outputs.
  void process(const float* in, float* out, int n);

 private:
  int L_, M_;
  static constexpr int kTaps = 32;
  std::vector<float> h_;    // h_[phase * kTaps + k]
  std::vector<float> buf_;  // the last kTaps inputs, then the new ones
  long long j_ = 0;         // next output index
  long long nin_ = 0;       // inputs consumed so far
};

class Voice {
 public:
  explicit Voice(const Instrument& inst = concertFlute());
  // The model and player for an instrument, at the model's rate.
  static std::unique_ptr<Tube> makeModel(const Instrument& inst);
  static std::unique_ptr<Performer> makePlayer(Tube& t);
  Tube& model() { return *model_; }
  Performer& player() { return *player_; }
  const Instrument& instrument() const { return model_->instrument(); }
  // 48 kHz. room (optional): the room's pressure at the instrument, n samples
  // at 48 kHz (Pa), taken to the model's rate.
  void render(float* out, int n, const float* room = nullptr);
  // A model that sounds differently to its two sides (the double bass): the
  // last n samples' difference (left = out + side, right = out - side), or null.
  const float* side(int n);
  // Its sound along its three axes (Tube::takeDipole) and those axes in the room, or null.
  const float* dipole(int n, int k);
  const float* dipoleAxes() const;
  const float* dipoleBeam() const;  // (Tube::dipoleBeam)
  void face(double yaw);             // (Tube::face)
  int dipoleParts() const;  // (3, or 8 with the second order: Tube::dipoleParts; 0 where dipole() is null, a resampled model)
  // Its parts at their own places (Tube::parts), or none.
  int parts() const;
  const float* partPlaces() const;
  const float* partLobes() const;
  const float* part(int n, int j);
  int partsMoved() const;  // (Tube::partsMoved)
  // Its own early sound (Tube::ownEarly), its last n samples x g, added to l and r.
  bool ownEarly() const;
  void early(int n, float* l, float* r, float g);
  bool ownLate() const;  // (Tube::ownLate)
  void seed(unsigned s) { model_->seed(s); player_->seed(s); }

 private:
  std::unique_ptr<Tube> model_;
  std::unique_ptr<Performer> player_;
  Resampler rs_;
  // A blown instrument in a maqam with keys beyond its lips' reach (src/maqam.h, tubeCents): the model
  // runs a little faster or slower than it is heard, as a shorter or longer instrument. Also a piece off
  // concert pitch (concertPitchCents), and the bagpipe at its own A (PJ_BAGPIPE_A, voice.cc: the chanter and
  // the drones resampled together by A / 440).
  bool bend_ = false;
  double bagA_ = 0;                   // (PJ_BAGPIPE_A for a bagpipe, Hz, read once; 0: not a bagpipe or not set)
  double ratio_ = 1, frac_ = 0;       // (model samples a sample heard, now; where between two of them)
  std::vector<float> bin_, bh_, bout_, broom_;  // (the coming ones, its interpolator's phases, scratch)
  void core(float* out, int n, const float* room);
  std::vector<float> in_, room_;
  float roomLast_ = 0;
  // A side or directional part with a NaN / Inf in it (its model reset that block): silence in
  // its place, so it does not reach the room or the mix. One buffer for all three (side, dipole, part):
  // the pointer they return holds until the next call of any of them, no longer.
  std::vector<float> zeros_;
  const float* finite(const float* p, int n);
};

}  // namespace pajupilli
