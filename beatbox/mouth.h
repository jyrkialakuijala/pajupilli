// The flutist's mouth, beyond a plain tongue: an "s" blown into the flute, and beatboxing over and between its notes. (A rolled "r" is
// pajupilli's own flutter tongue.) What goes through the flute changes its jet (MouthFlute); what is heard past it is Mouth's.
#pragma once

#include <algorithm>
#include <cmath>

#include "../src/flute.h"
#include "../src/rng.h"

namespace beatbox {

// A flute into which one can say "s": the air passes the teeth, so that the jet comes on wide, turbulent and a little weaker, and the tone
// turns into wind of the same pitch.
class MouthFlute : public pajupilli::Flute {
 public:
  using Flute::Flute;
  float hiss = 0;  // 0 .. 1
  void process(float* out, int n) override {
    const float to = hiss;
    now_ += float(1 - std::exp(-n / (0.012 * 48000))) * (to - now_);
    if (now_ < 1e-3f) return Flute::process(out, n);
    const pajupilli::Embouchure was = embouchure();  // (as the player set it)
    pajupilli::Embouchure e = was;
    e.noise *= 1 + 9 * now_, e.air = e.air + (0.95 - e.air) * 0.8 * now_, e.lipH *= 1 + 0.25 * now_, e.lung *= 1 - 0.12 * now_;
    setEmbouchure(e);
    Flute::process(out, n);
    setEmbouchure(was);
  }

 private:
  float now_ = 0;
};

enum Said { kNothing, kBoom, kTs, kKa, kSs, kRr, kSaid };  // a lips' burst, a hi-hat, a snare, a long s, a rolled r on the breath alone

class Mouth {
 public:
  explicit Mouth(double fs) : fs_(float(fs)) {}
  void say(int what, float v, double secs) {
    One& o = at_[what];
    o.t = 0, o.v = v, o.secs = float(std::max(secs, 0.03)), o.on = true;
  }
  void quiet() { for (One& o : at_) o.on = false; }
  void add(float* x, int n) {
    bool any = false;
    for (const One& o : at_) any = any || o.on;
    if (!any) { if (rest_ <= 0) return; rest_ -= n; } else rest_ = int(0.05f * fs_);
    const float dt = 1 / fs_;
    for (int s = 0; s < n; ++s) {
      const float white = float(noise_.sym());
      // the mouth's places: the teeth (s, 5 .. 9 kHz), the palate (k, about 2 kHz), the lips (b, under 200 Hz with a short breath)
      float teeth = 0, palate = 0, lips = 0;
      if (One& o = at_[kTs]; run(o, dt)) teeth += 0.55f * o.v * std::exp(-o.t / 0.022f) * std::min(1.0f, o.t / 0.0008f);
      if (One& o = at_[kKa]; run(o, dt)) palate += 1.1f * o.v * std::exp(-o.t / 0.030f) * std::min(1.0f, o.t / 0.0008f), teeth += 0.40f * o.v * std::exp(-o.t / 0.055f);
      if (One& o = at_[kSs]; run(o, dt)) teeth += 0.30f * o.v * std::min(1.0f, o.t / 0.03f) * std::min(1.0f, (o.secs - o.t) / 0.04f);
      if (One& o = at_[kRr]; run(o, dt)) {
        const float beat = 0.5f - 0.5f * float(std::cos(2 * M_PI * 26 * o.t)), shape = o.v * std::min(1.0f, o.t / 0.03f) * std::min(1.0f, (o.secs - o.t) / 0.05f);
        palate += 0.8f * shape * beat * beat, teeth += 0.12f * shape * beat;
      }
      if (One& o = at_[kBoom]; run(o, dt)) {
        turn_ += dt * (62 + 110 * std::exp(-o.t / 0.018f));
        lips = o.v * std::min(1.0f, o.t / 0.001f) * std::exp(-o.t / 0.055f) * float(std::sin(2 * M_PI * turn_)) , palate += 0.35f * o.v * std::exp(-o.t / 0.006f);
      }
      const float hi = band(teeth_, white, 6800, 0.9f), mid = band(palate_, white, 1900, 1.1f);
      x[s] += kLevel * (0.9f * lips + 1.6f * palate * mid + 1.3f * teeth * hi);
    }
  }

 private:
  static constexpr float kLevel = 0.32f;
  struct One { bool on = false; float t = 0, v = 0, secs = 0.1f; } at_[kSaid];
  struct Svf { float a = 0, b = 0; } teeth_, palate_;
  bool run(One& o, float dt) const {
    if (!o.on) return false;
    o.t += dt;
    if (o.t >= std::max(o.secs, 0.02f)) o.on = false;
    return o.on;
  }
  float band(Svf& z, float x, float hz, float q) const {  // a state variable band-pass, 1 at its middle
    const float g = float(std::tan(M_PI * hz / fs_)), k = 1 / q, a1 = 1 / (1 + g * (g + k)), v3 = x - z.b, v1 = a1 * (z.a + g * v3), v2 = z.b + g * v1;
    z.a = 2 * v1 - z.a, z.b = 2 * v2 - z.b;
    return k * v1;
  }
  float fs_, turn_ = 0;
  int rest_ = 0;
  pajupilli::Rng noise_{909};
};

}  // namespace beatbox
