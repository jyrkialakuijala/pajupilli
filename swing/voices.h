// The people in front of the band who play no instrument: one who whistles, and singers. A singer is pajupilli's tract and vocal folds
// (../src/singer.h) with hands of its own here: syllables ("doo", "bah", "ooh"), lungs, vibrato. There are no words yet.
#pragma once

#include <algorithm>
#include <cmath>

#include "../src/rng.h"
#include "../src/singer.h"
#include "phrasing.h"

namespace swing {

enum Syllable { kGoesOn, kDoo, kBah, kWah, kOoh };  // (kGoesOn: the same breath and vowel, a new note)
struct Sung { int key = 60; float level = 0.5f, weight = 0, taper = 0, grow = 0, len = 0, cents = 0, vibrato = 1, scoop = 0; Syllable say = kDoo; };

class Mouth {
 public:
  virtual ~Mouth() = default;
  virtual void start(const Sung& s) = 0;
  virtual void render(float* x, int n) = 0;  // (at 48 kHz, n <= 32)
  void stop(int key) { if (key == now_.key) on_ = false; }
  void stop() { on_ = false; }

 protected:
  static constexpr double kFs = 48000;
  explicit Mouth(uint64_t seed) : rng_(seed) {}
  // The pitch: moving from the last note when the breath goes on, else from a little under; its own slow unsteadiness; the vibrato, which comes
  // in after a while and grows.
  double pitch(double dt, double glide, double rate, double extent, double unsteady) {
    note_ += (1 - std::exp(-dt / glide)) * (now_.key - note_);
    under_ *= std::exp(-dt / 0.05);
    drift_ += dt / 0.25 * -drift_ + std::sqrt(2 * dt / 0.25) * 1.732 * unsteady * rng_.sym();
    const double grown = std::clamp((age_ - 0.18) / 0.35, 0.0, 1.0);
    wide_ += (1 - std::exp(-dt / 0.06)) * (extent * now_.vibrato * grown * grown * (3 - 2 * grown) - wide_);
    turn_ += rate * (1 + 0.004 * drift_) * dt;
    turn_ -= std::floor(turn_);
    const double cents = now_.cents + drift_ - under_ + wide_ * std::sin(2 * M_PI * turn_);
    return 440 * std::exp2((note_ - 69 + 0.01 * cents) / 12);
  }
  void begin(const Sung& s, bool joined) {
    now_ = s, age_ = 0, on_ = true;
    if (!joined) note_ = s.key, under_ = 15 + s.scoop;
  }
  double db() const { return levelAt(now_.weight, now_.taper, now_.grow, now_.len > 0 ? age_ / now_.len : 0); }
  pajupilli::Rng rng_;
  Sung now_;
  bool on_ = false;
  double note_ = 60, under_ = 0, drift_ = 0, wide_ = 0, turn_ = 0, age_ = 0;
};

// A whistle: the lips' jet feeds the mouth's one resonance, which the tongue tunes, and takes its beat from it. Near its threshold such a thing is
// dz/dt = (growth (a - |z|^2) + i w) z + the jet's turbulence, a the breath over what is needed to sound (under 0: only air). So it speaks out of
// noise, is almost a sine, its second partial grows with its strength, and the air is heard round the note.
class Whistler : public Mouth {
 public:
  explicit Whistler(uint64_t seed) : Mouth(seed) {}
  void start(const Sung& s) override { begin(s, breath_ > 0.05); }
  void render(float* x, int n) override {
    const double dt = n / kFs, f = pitch(dt, 0.028, 5.6, 38, 5);
    age_ += dt;
    const double level = now_.level * std::pow(10.0, db() / 20) * (1 + 0.004 * wide_ * std::sin(2 * M_PI * turn_ + 0.8));
    const double to = on_ ? level * level : -0.35;
    const double turn = 2 * M_PI * f / kFs, c = std::cos(turn), s = std::sin(turn);
    const double soon = 1 - std::exp(-1 / ((to > breath_ ? 0.014 : 0.022) * kFs));
    const double band = std::exp(-M_PI * f / 5 / kFs);  // (the resonance as the turbulence hears it, Q 5)
    for (int k = 0; k < n; ++k) {
      breath_ += (to - breath_) * soon;
      const double air = std::max(0.0, breath_ + 0.02), w = rng_.sym();
      const double grow = 1 + kGrowth / kFs * (breath_ - (re_ * re_ + im_ * im_)), r = grow * (c * re_ - s * im_) + 0.0012 * air * w;
      im_ = grow * (s * re_ + c * im_), re_ = r;
      const double ar = band * (c * ar_ - s * ai_) + w;
      ai_ = band * (s * ar_ + c * ai_), ar_ = ar;
      x[k] = float(re_ + 0.05 * (re_ * re_ - im_ * im_) + air * (0.0035 * ar_ + 0.004 * w));
    }
    if (re_ * re_ + im_ * im_ < 1e-14) re_ = 1e-7, im_ = 0;
  }

 private:
  static constexpr double kGrowth = 160;  // 1/s: in about 10 ms, as a mouth's resonance (Q about 20 at 1500 Hz) lets it
  double re_ = 1e-7, im_ = 0, ar_ = 0, ai_ = 0, breath_ = -0.35;
};

struct Voice { double lengthCm; bool woman; double middle, breath, extent, rate; };  // (middle: the voice's middle key; extent in cents, rate in Hz: the vibrato)

class Vocalist : public Mouth {
 public:
  Vocalist(uint64_t seed, uint64_t noise, const Voice& v) : Mouth(seed), v_(v) {
    s_.init(kFs, noise, 0);
    pajupilli::Singer::Voicing g;
    g.lengthCm = v.lengthCm * (1 + 0.02 * rng_.sym()), g.female = v.woman;
    g.hump = 0.015 * rng_.sym(), g.lip = std::exp(0.1 * rng_.sym()), g.mouth = std::exp(0.08 * rng_.sym()), g.pharynx = std::exp(0.08 * rng_.sym());
    g.shimmer = 0.5;
    s_.setVoicing(g), s_.setTuneBreath(v.breath);
    rate_ = v.rate * (1 + 0.04 * rng_.sym());
  }
  void start(const Sung& s) override {
    const bool joined = lung_ > 150;
    if (idle_ > 0.1) s_.reset();
    begin(s, joined), idle_ = 0;
    if (s.say == kDoo) s_.setConstriction(0.85, 0.03), shut_ = 0.022;
    if (s.say == kBah) s_.setConstriction(1.0, 0.02), shut_ = 0.030;
  }
  void render(float* x, int n) override {
    if (!on_ && lung_ < 2) {
      lung_ = 0, idle_ += n / kFs;
      if (idle_ > 0.1) { std::fill(x, x + n, 0.0f); return; }
    }
    const int half = n > 16 ? 16 : n;
    for (int at = 0; at < n; at += half) block(x + at, std::min(half, n - at));
  }

 private:
  void block(float* x, int n) {
    const double dt = n / kFs, f = pitch(dt, 0.030, rate_, v_.extent, 3);
    age_ += dt;
    if (shut_ > 0 && (shut_ -= dt) <= 0) s_.setConstriction(0.85, 0);
    // The lungs: a decibel of the phrase is kStep of the way from 400 Pa to 3500; a high note needs more.
    const double way = std::clamp(now_.level + kStep * db(), 0.02, 1.1), high = std::clamp(std::pow(1.4, (note_ - v_.middle) / 12), 0.6, 2.0);
    const double to = on_ ? std::min(5000.0, 400 * std::pow(3500.0 / 400, way) * high) : 0;
    lung_ += (1 - std::exp(-dt / (to > lung_ ? 0.028 : on_ ? 0.05 : 0.065))) * (to - lung_);
    // (while the tongue or the lips are shut the breath waits, and comes back as they open: at full pressure behind them every "bah" went off as a
    // burst, 6 to 10 dB over its vowel)
    ease_ += (1 - std::exp(-dt / (shut_ > 0 ? 0.005 : 0.028))) * ((shut_ > 0 ? 0.25 : 1) - ease_);
    // The vowel: 0 u, 1 as in "book", 2 as in "law", 3 "ah". A long "wah" opens as it goes.
    const double open = std::clamp(age_ / 0.22, 0.0, 1.0);
    if (now_.say != kGoesOn) vowelTo_ = now_.say == kBah ? 2.9 : now_.say == kWah ? 0.4 + 2.2 * open : now_.say == kOoh ? 0.35 : 0.7;
    vowel_ += (1 - std::exp(-dt / 0.03)) * (vowelTo_ - vowel_);
    s_.setEffort(high);
    if (v_.woman) s_.setJaw(std::max(0.0, s_.jawFor(vowel_, f * 1.1)));
    s_.control(f, vowel_, lung_ * ease_, v_.breath + (on_ ? 0 : 0.2), 0, 5, note_, dt);  // (the vibrato is in f)
    for (int k = 0; k < n; ++k) x[k] = float(s_.sample());
  }
  static constexpr double kStep = 0.03;
  pajupilli::Singer s_;
  Voice v_;
  double lung_ = 0, vowel_ = 1, vowelTo_ = 1, shut_ = 0, ease_ = 1, idle_ = 1, rate_ = 5.5;
};

}  // namespace swing
