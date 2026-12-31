// One of the band as a shouter: puhuja's vocal folds, throat, mouth and nose (../src/puhuja), pitched high, pressed and wide open, a saying (sayings.h) set to the beat.
// It takes a fifth of a second of a processor to say one, in a page a second or two: so the page has a worker of its own for it (cry.cc), which gets the lines
// ready long before the band comes to them, and the engine only plays them.
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

namespace puhuja { class Synth; }

namespace swing {

struct Throat { float hz, mass, knee, knee2, tract, woman; };  // (the shouting pitch; the folds; the tract, cm over puhuja's; 0 a man's voice .. 1 a woman's)
struct Tone;

class Crier {
 public:
  Crier(uint64_t nose, const Throat& who);  // (nose: whose it is, the same every time)
  ~Crier();
  void begin(int saying, double beat, uint64_t alike);  // for a bar whose beat is so long (s); alike: this time's own small differences
  bool prepare(int n);                                  // n more samples of it at most; false: all is there
  const std::vector<float>& sound() const { return x_; }  // 48 kHz, from kLead before the bar's first beat; at an rms of 0.85 where it sounds
  struct Heard { double beat, at; };                    // (for the tests: a vowel's beat, and where it begins, in beats)
  const std::vector<Heard>& vowels() const { return vowels_; }
  static constexpr double kLead = 0.1;

 private:
  void plan(const std::vector<Tone>& tones, const std::vector<double>& gives, uint64_t own);
  void finish();
  Throat who_;
  uint64_t nose_;
  double beat_ = 0.6;
  std::unique_ptr<puhuja::Synth> synth_;
  std::vector<float> made_, x_;
  std::vector<double> asked_;  // (each sound's beat, -1 a consonant)
  std::vector<size_t> whose_;  // (which of the saying's sounds it is)
  std::vector<Heard> vowels_;
};

// Those of the band who shout so (the engine knows their seats, in this order): mezzo, tenor, lead, baritone, bass; guitarist, drummer, first trombone.
constexpr int kCriers = 8;
constexpr Throat kThroats[kCriers] = {
    {345, 0.30f, 470, 630, 0.0f, 1.0f}, {240, 0.62f, 262, 350, -0.3f, 0.1f}, {215, 0.75f, 247, 330, 0.0f, 0.0f}, {195, 0.85f, 235, 315, 0.3f, 0.0f},
    {172, 1.05f, 220, 300, 0.6f, -0.1f}, {205, 0.80f, 240, 322, 0.2f, 0.05f}, {228, 0.68f, 255, 340, -0.1f, 0.0f}, {186, 0.92f, 228, 308, 0.4f, -0.05f}};
std::vector<float> cry(int who, int saying, double beat, uint64_t seed);  // (all of it at once)

}  // namespace swing
