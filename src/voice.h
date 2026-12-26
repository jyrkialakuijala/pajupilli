// One instrument ready to play at 48 kHz: the model at its own rate (piccolo
// 96 kHz, alto flute 36 kHz, bass flute 24 kHz, ...), its player, and a
// polyphase resampler to the output rate.
#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "performer.h"
#include "tube.h"

namespace pajupilli {

// Rational L/M resampler: Kaiser-windowed sinc, 32 taps per phase at the
// input rate, more going down (64 at 2:1; latency 16 input samples, 32 at 2:1: 0.33 ms piccolo .. 0.67 ms bass).
class Resampler {
 public:
  Resampler(int inRate, int outRate, const char* who = nullptr);  // (who: named where a rate is refused)
  bool ok() const { return !failed_; }
  bool identity() const { return !failed_ && L_ == M_; }
  // Inputs needed for the next n outputs (0 for n <= 0, which process() takes as nothing to do).
  int needed(int n) const;
  // Consume `needed(n)` inputs from `in`, write n outputs.
  void process(const float* in, float* out, int n);

 private:
  int L_, M_;
  bool failed_ = false;
  static constexpr int kTaps = 32;
  int taps_ = kTaps;
  std::vector<float> h_;    // h_[phase * taps_ + k]
  std::vector<float> buf_;  // the last taps_ inputs, then the new ones
  long long j_ = 0;         // next output index
  long long nin_ = 0;       // inputs consumed so far
};

// What a voice is: the model and the player that belong to an instrument's name, the model's rate taken to 48 kHz, the
// whole instrument resampled where its tuning asks for it (bend_), the level trim and the gain on the main sound, and
// silence in place of a block that is not finite. (Retuned here: the blown instruments alone, which cannot all bend
// their notes so far. The strings, bars, organs and circuits build their notes at tunedHz themselves; the bagpipe, its
// drones with it, follows PJ_BAGPIPE_A and PJ_BAGPIPE_PITCH alone, a pipe band's own pitch.) What it leaves to its caller: the gain on the side, the dipoles, the
// parts and the early sound. What it does not carry: a model at another rate gives no side, no dipole and
// no early sound, and its parts only where its beam is fed at 48 kHz (Tube::beamAtOut) or its openings are resampled (partsUp); a bent one at 48 kHz its side and
// parts, but no dipole and no early sound.
class Voice {
 public:
  explicit Voice(const Instrument& inst = concertFlute());
  ~Voice();  // (tells what it silenced, where that was more than once)
  Voice(const Voice&) = delete;
  Voice& operator=(const Voice&) = delete;
  // The model and player for an instrument, at the model's rate.
  static std::unique_ptr<Tube> makeModel(const Instrument& inst);
  static std::unique_ptr<Performer> makePlayer(Tube& t);
  Tube& model() { return *model_; }
  Performer& player() { return *player_; }
  long long notFinite() const { return notFinite_; }  // blocks silenced for a NaN / Inf in them: the main sound's and those for the room (each channel a block; a bent
  // sound's blocks are up to 64 samples of the output, else a render's)
  const Instrument& instrument() const { return model_->instrument(); }
  // The gain render() gives the main sound, the instrument's x its level trim: what the side, the dipoles, the parts and
  // the early sound still need from the caller.
  double outputGain() const;
  // 48 kHz. room (optional): the room's pressure at the instrument, n samples
  // at 48 kHz (Pa), taken to the model's rate. The player's control steps (16 samples) begin anew in every call, and the
  // room's and a bend's resampling go call by call: the same notes and seed give the same samples only for the same n's.
  void render(float* out, int n, const float* room = nullptr, bool onward = false);  // (onward: a further piece of the same block, its side taken for the whole at its end)
  // A model that sounds differently to its two sides (the double bass): the
  // last n samples' difference (left = out + side, right = out - side), or null. As the model gives it: render()'s out
  // carries the instrument's gain x levelTrim besides, which the caller gives side, dipole, part and early's g.
  // Pointer lifetime: the returned pointer (and those of dipole() and part()) is valid only until the next call to
  // side(), dipole(), part(), or render() (when a NaN/Inf/overflow block triggers the shared zero fallback).
  const float* side(int n);
  // Its sound along its three axes (Tube::takeDipole) and those axes in the room, or null.
  // Pointer lifetime: invalidated by subsequent calls to side(), dipole(), part(), or render().
  const float* dipole(int n, int k);
  const float* dipoleAxes() const;
  const float* dipoleBeam() const;  // (Tube::dipoleBeam)
  void face(double yaw);             // (Tube::face)
  int dipoleParts() const;  // (3, or 8 with the second order: Tube::dipoleParts; 0 where dipole() is null, a resampled model)
  // Its parts at their own places (Tube::parts), or none.
  // Pointer lifetime: part() pointers are invalidated by subsequent calls to side(), dipole(), part(), or render().
  int parts() const;
  const float* partPlaces() const;
  const float* partLobes() const;
  const float* part(int n, int j);
  int partsMoved() const;  // (Tube::partsMoved)
  // Its own early sound (Tube::ownEarly), its last n samples x g, added to l and r.
  bool ownEarly() const;
  void early(int n, float* l, float* r, float g);
  bool ownLate() const;  // (Tube::ownLate)
  void seed(unsigned s) { seed_ = s; model_->seed(s); player_->seed(s); }

 private:
  std::unique_ptr<Tube> model_;
  std::unique_ptr<Performer> player_;
  Resampler rs_;
  unsigned seed_ = 0;  // (its number in the render: said where a block is silenced)
  // A blown instrument in a maqam with keys beyond its lips' reach (src/maqam.h, tubeCents): the model
  // runs a little faster or slower than it is heard, as a shorter or longer instrument. Also a piece off
  // concert pitch (concertPitchCents), and the bagpipe at its own A (PJ_BAGPIPE_A, voice.cc: the chanter and
  // the drones resampled together by A / 440).
  bool bend_ = false;
  double ratio_ = 1, frac_ = 0;       // (model samples a sample heard, now; where between two of them)
  // (the bend's interpolator: a Kaiser-windowed sinc of kBendTaps taps at kBendPhases places between two samples and one
  // more, the next sample's first, so that each place has its neighbour to go linearly to: bh_[place * kBendTaps + tap].
  // 16 taps hold the voice's band within a ratio of about 1.05; 64 places, linear between, keep the images down.)
  static constexpr int kBendTaps = 16, kBendPhases = 64;
  bool bendFixed_ = false;  // (the ratio one for the whole voice, the bagpipe's; else it follows the note)
  bool bendParts_ = true;   // (PJ_BEND_PARTS, read per-instance in Voice::Voice)
  std::vector<float> bin_, bh_, bout_, broom_;  // (the coming ones, its interpolator's phases, scratch)
  // Its side and its directional parts, resampled with it (a channel each: the side, the parts): a voice aimed into the
  // room is its parts there. [channel][sample]: the coming ones, and the last render's.
  std::vector<std::vector<float>> sideIn_, sideBent_;
  std::vector<char> sideHeard_;  // (channels the model has given anything in: the others are not filtered, and null to the caller)
  void core(float* out, int n, const float* room);
  // The openings of a moving bassoon (24 kHz), piccolo (96), alto (36) and bass flute (24; Tube::partsUp), each taken to 48 kHz by a
  // resampler of its own in step with the main sound's: made by core(), waiting in partUp_ until they are taken.
  bool partsUp() const { return !rs_.identity() && model_->partsUp(); }
  bool hasParts() const { return rs_.identity() || model_->beamAtOut() || partsUp(); }
  const float* givenPart(int n, int j);  // (the model's own, or these)
  std::vector<Resampler> partRs_;
  std::vector<std::vector<float>> partUp_;
  std::vector<float> partOut_, partIn_;  // (partIn_: silence)
  std::vector<float> in_, room_;
  float roomLast_ = 0, broomLast_ = 0;
  // Sample magnitude guard shared by core(), finite(), roomFinite(), and early(): anything non-finite or >= kMaxSample
  // is silenced before filters, interpolation, mix accumulation, or gain can overflow to Inf/NaN.
  static constexpr float kMaxSample = 1e12f;
  // A side or directional part with a NaN / Inf / overflow in it (its model reset that block): silence in
  // its place, so it does not reach the room or the mix. One buffer for side(), dipole(), and part()
  // (their returned pointers hold until the next call of side(), dipole(), part(), or render());
  // roomZeros_ is dedicated to roomFinite() so room never aliases zeros_ across bent sub-block finite() calls.
  std::vector<float> zeros_, roomZeros_;
  bool sideDue_ = false;  // (the last block's side not yet taken)
  const float* finite(const float* p, int n, const char* what, int channel = -1);
  const float* roomFinite(const float* room, int n);
  void sayNotFinite(const char* what, int channel = -1, bool fromInput = false);
  long long rendered_ = 0;  // (samples at 48 kHz so far)
  long long retuneOdd_ = 0;  // (retuning ratios out of an octave or not a number)
  long long notFinite_ = 0;  // (blocks silenced so, of all kinds)
  long long blockAt_ = 0;  // (where the block being rendered, or the last one, begins)
  struct Faults { long long n = 0, first = 0, last = 0; };  // (how many, the first's and the last's sample)
  std::map<std::string, Faults> notFiniteOf_;               // (of each kind, each channel)
  std::vector<float> earlyL_, earlyR_;
  const float* bent(int c, int n) const;
};

}  // namespace pajupilli
