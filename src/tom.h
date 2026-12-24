// The jazz toms (-inst tom-10, tom-12, tom-13, tom-14, tom-16, tom-16-low;
// research/toms.md): two-headed drums tuned high and open, played with a
// stick or a wire brush.
//
//   - Two heads (membrane.h) on a shell of air (DrumAir): a coated batter and
//     a clear resonant head at the same lug pitch (the most sustain). The air
//     couples their m = 0 modes: the drum's note is the pair's lower member,
//     both heads moving together, well below either head's own (0,1).
//   - The tension is solved for: at construction the pair is struck and
//     listened to until its note is the drum's.
//   - A stick: a mass on a stiff contact, thrown from just over the head where
//     the head is now (a stroke meets the ringing). The contact is solved
//     for the end of each sample, as the head gives under it; the stick
//     rebounds and is gone. One key, one stroke.
//   - A brush (brush.h): the pull-out stroke. The hand turns up as the wires
//     land, the contact is over in a few ms, and the drum rings free. Struck
//     very softly, the brush is set down and drawn a little way instead: a
//     short hiss with the drum's pitch in it.
//   - A hard stick stroke stretches the heads: the note starts sharp and
//     falls. A brushed one hardly moves them, and keeps its pitch.
//   - The sound: two microphones over the batter (the resonant head heard
//     round the shell), and the contact's own click and the wire ends' "tss"
//     above what the modes carry.
//
// The melodic tom (General MIDI 118, -inst melodic-tom): a set of roto-toms,
// one tuned to each key: a single coated head on a frame, no shell, struck
// with a stick (the kit's two sticks). The air rides on both faces of the
// head; its back sounds against its front, a short way round the rim (a
// dipole: the lowest drums' thump partly cancels, little is lost to the
// room, and the note rings). The note is the head's (0,1), its tension
// solved for; the drum's size follows the key (18 in. at the bottom, 6 in.
// from about A4 up, tighter and tighter). (An open-shell concert tom was
// tried first: its air column weighs as much as the head, takes the (0,1)'s
// energy out of the open end in 0.1-0.2 s from C4 up, and above A4 the
// (0,1) cannot pass the shell's quarter wave: no drum to tune.)
#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "brush.h"
#include "membrane.h"
#include "performer.h"
#include "tube.h"

namespace pajupilli {

bool jazzTom(const Instrument& inst);

struct TomSpec {
  HeadSpec batter, reso;
  DrumAir air;
  bool frame = false;            // one head on a frame (the melodic tom's roto-toms): no shell, no resonant head
  BrushSpec brush;
  double note = 110;             // the drum's note (Hz): the in-phase (0,1) pair
  double depth = 0.356;          // shell, m
  double stickMass = 0.015;      // kg: what of the stick is behind the blow
  double stickK = 2e8;           // N/m^1.5: the tip on the coated film (Hertz)
  double micX = 0.2, micZ = 0.4; // the microphones: +- x, over the batter (m)
  double under = 0.5;            // the resonant head's share at them (round the shell)
  double click = 1, tss = 1;     // the stick's and the wire ends' own sound (x)
  double gain = 1;
};
TomSpec tomSpec(const char* name);  // with the PJ_TOM_* knobs
TomSpec concertTomSpec(int midi);    // the melodic tom's drum for a key (PJ_MTOM_* knobs)
bool melodicTom(const Instrument& inst);

class Tom {
 public:
  Tom(double fs, const TomSpec& spec);
  // A stick stroke: speed (m/s) at r (share of the radius), theta (rad).
  void stick(double speed, double r, double theta);
  // A brushed pull-out stroke: the hand's speed (m/s), at r, theta.
  void brush(double speed, double r, double theta);
  // The brush set down with `load` N and drawn from (r, theta) by `dist` m over
  // `dur` s, then lifted (the softest brushed strokes).
  void drag(double load, double r, double theta, double dist, double dur);
  void setOutside(float pBatter, float pReso);  // the room's sound at the heads (Pa)
  float sample();
  float side() const { return side_; }
  void reset();
  bool asleep() const { return asleep_; }
  const TomSpec& spec() const { return s_; }
  Membrane& batter() { return bat_; }
  Membrane& reso() { return res_; }
  Brush& hand() {
    if (!brush_) brush_.reset(new Brush(fs_, bat_, s_.brush, uint32_t(s_.note)));
    return *brush_;
  }
  bool touching() const { return stickOn() && lastF_ > 0; }
  double note() const { return s_.note; }
  // (The frame drums' grip: each grip's stroke on this head, what is left in its (0,1), into out[n].)
  void gripYields(const double* grips, int n, double* out);
  void setStickMass(double kg) { s_.stickMass = kg; }
  void setPitch(double ratio) { bat_.setPitch(ratio); }  // (the frame turned: the head's tension)
  void damp(double x) {
    bat_.setDamping(x);
    if (!s_.frame) res_.setDamping(x);
  }

 private:
  TomSpec s_;
  double fs_, dt_;
  Membrane bat_, res_;
  DrumAir air_;
  std::unique_ptr<Brush> brush_;
  // The two sticks (PJ_TOM_STICKS; 0: the first alone, thrown again whatever it was doing).
  struct Stick {
    std::vector<float> phi;      // the stick tip's place, each mode's share
    double zs = 1, vs = 0;       // the stick tip: height over the head's rest (m), speed
    double sG = 0;               // what the head gives there in one sample, per unit force (m/N)
    double k = 0;                // stroke Hertz contact stiffness (PJ_TOM_VELK)
    int age = 0;
    bool on = false;
    double x = 0;                // its dent last sample (m)
    bool hit = false, pend = false;  // landed; a stroke waiting for it to leave the head
    double pSpeed = 0, pR = 0, pTheta = 0;
  } st_[2];
  int cur_ = 0;                  // the stick of the last stroke
  static bool busy(const Stick& s) { return s.on && (s.x > 0 || !s.hit); }
  void throwStick(Stick& s, double speed, double r, double theta);

  bool stickOn() const { return st_[0].on || st_[1].on; }
  double lastF_ = 0, lastSpeed_ = 1.5;
  float spClick_ = 1.0f, aC_ = 0, clickK_ = 0;
  // The drag: its path and time.
  double dT_ = -1, dDur_ = 0, dX_ = 0, dY_ = 0, dDx_ = 0, dDy_ = 0, dAng_ = 0;
  std::vector<float> micB_[2], micR_[2];
  float prev_[2] = {}, hpC_ = 0, lastC_ = 0, side_ = 0;
  bool asleep_ = true;
  long long faults_ = 0;  // (the times its solver ran away and was reset)
  int quiet_ = 0;
  float pOutB_ = 0, pOutR_ = 0;
};

class TomModel : public Tube {
 public:
  explicit TomModel(const Instrument& inst);
  Tom& tom() { return tom_; }
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override;
  void resetAir() override;

 private:
  void controlStep() override {}
  float sample() override;
  Tom tom_;
  // The desk's presence on a rock record's close toms (tomsClose): a broad bell, the mono and the side.
  bool strip_ = false;
  double eb_[3] = {}, ea_[2] = {}, ex_[2][2] = {}, ey_[2][2] = {};
  float strip(float x, int c);
  float last_ = 0;
  std::vector<float> side_, sideOut_;
  std::vector<float> delay_;  // the room's pressure, for the far head
  int delayPos_ = 0;
};

// The drummer's hand on one tom. Keys: General MIDI's toms (41, 43, 45, 47,
// 48, 50: struck with a stick) and the same 24 up (65 .. 74: with a brush,
// the Brush kit's); of the others, 60 and up a brush too, under it a stick. Velocity is the speed
// (stick 0.1 .. 4 m/s; brush as the snare's). Each stroke lands a little
// elsewhere, between the middle and halfway out.
class TomPlayer : public Performer {
 public:
  explicit TomPlayer(TomModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int) override {}
  void render(float* out, int n) override;
  void setHold(bool h) override { hold_ = h; }
  void setMute(double x) override;
  void seed(unsigned s) override { rng_.reseed(streamSeed(Stream::kTomPlayer, s)); m_.tom().hand().reseed(s, 0); }
  static double stickSpeed(int velocity, double dynamics);  // m/s
  static double brushSpeed(int velocity, double dynamics);  // m/s

 private:
  double ur();
  TomModel& m_;
  Rng rng_{streamSeed(Stream::kTomPlayer)};
};

// The melodic tom: a concert tom for each key (concertTomSpec), the set in a
// row in front of the microphones, the low drums on the left (as the
// timpani: src/timpani.cc). Notes ring on; the release is not
// damped (a tom is let ring).
class MelodicTomModel : public Tube {
 public:
  explicit MelodicTomModel(const Instrument& inst);
  Tom& drum(int midi);
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override;
  void resetAir() override;
  bool asleep() const;
  // The pitch wheel: every frame turned, the ringing heads with them (a sleeping drum when struck).
  void setBend(double cents) { bend_ = std::exp2(cents / 1200); }
  void setMute(double x);

 private:
  void controlStep() override {}
  float sample() override;
  int lo_ = 36;
  double bend_ = 1;
  std::vector<std::unique_ptr<Tom>> d_;
  std::vector<float> pan_;
  float last_ = 0;
  std::vector<float> side_, sideOut_;
};

// The player: the key's drum, the velocity the stick's speed (as the kit's
// toms), each stroke a little elsewhere between the middle and halfway out;
// the pitch wheel turns the frames (a roto-tom's glide).
class MelodicTomPlayer : public Performer {
 public:
  explicit MelodicTomPlayer(MelodicTomModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int) override {}
  void render(float* out, int n) override;
  void setHold(bool h) override { hold_ = h; }
  void setMute(double x) override;
  void seed(unsigned s) override { rng_.reseed(streamSeed(Stream::kMelodicTomPlayer, s)); }

 private:
  MelodicTomModel& m_;
  Rng rng_{streamSeed(Stream::kMelodicTomPlayer)};
};

}  // namespace pajupilli
