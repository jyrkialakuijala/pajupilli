// The hi-hat as an instrument (-inst hi-hat): the pair of cymbals (hihat.h)
// behind the Tube and Performer interfaces, with the drummer's foot and hand.
#pragma once

#include <algorithm>
#include <vector>

#include "hihat.h"
#include "performer.h"
#include "rng.h"
#include "tube.h"

namespace pajupilli {

bool hiHat(const Instrument& inst);

class HiHatModel : public Tube {
 public:
  explicit HiHatModel(const Instrument& inst);
  HiHat& hat() { return hat_; }
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override {
    sideOut_.assign(n, 0.0f);
    const int have = int(side_.size()), m = std::min(n, have);
    std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
    side_.clear();
    return sideOut_.data();
  }
  void resetAir() override;

 private:
  float shelfM_ = 0, shelfS_ = 0, shelfA_ = 0;  // (the highs' shelf)
  void controlStep() override {}
  float sample() override;
  HiHat hat_;
  float last_ = 0;
  std::vector<float> side_, sideOut_;
};

// The drummer at the hi-hat. The keys are General MIDI's:
//   42  closed: the foot down (it closes first if it was up), a stroke;
//   44  the foot alone: the pair closes, the "chick";
//   46  open: the foot up, a stroke; it rings until a 42 or 44 closes it.
// Velocity: the stroke's speed (hard ones with the stick's shoulder on the
// edge); for the foot, how fast and how hard it comes down (a heavy foot: a
// tighter, shorter closed sound).
// The foot keeps time as a drummer's does: after a chick it comes up again
// a little, quietly, ready for the next (unless closed strokes are being
// played). Each time it comes up the rod leans its own way, so the upper
// cymbal hangs differently for the next closing: sometimes level with the
// lower one (it lands flat: a clap on a cushion of air), more often not (one
// edge first, the rest rolling round after it).
// How the drummer accents a closed hat (a stroke 15 or more over the part's running median): in rock,
// funk and blues (the director's amped piece) on the stick's shoulder near the edge, the fat chunk of
// the rims; elsewhere (jazz, pop, Latin, the rest) with the tip, harder and a little further out, the
// chick as bright as the plain strokes' (the panel, 2026-12-11: a closed hat's accent dropped to a
// 715 Hz clank, its centroid 9.7 -> 1.2 kHz). Set once a piece, by the hat's plan.
void setHatAccentShoulder(bool on);

class HiHatPlayer : public Performer {
 public:
  explicit HiHatPlayer(HiHatModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int) override {}
  void render(float* out, int n) override;
  void setHold(bool h) override { hold_ = h; }
  void seed(unsigned s) override { rng_.reseed(streamSeed(Stream::kHiHatPlayer, s)); m_.hat().brush().reseed(s, 0); }
  // The foot's place on the pedal (CC 4: 0 up .. 1 down). The next 46 opens only as far as it
  // lets; while the hat is open, the foot moving there moves the plates (a closing to 1 chokes).
  void footController(double x) override;
  // The foot's height for an open stroke, 0 (down) .. 1 (the open gap) (the pedal's travel: hold()).
  static double heightOf(double cc) { return 1 - std::clamp(cc, 0.0, 1.0); }
  // The drummer's plan for the next stroke (src/hatplan.h), 0 .. 1: a 42, how loosely it is held
  // closed (0 pressed .. 1 the upper plate just resting); a 46, the foot's height (1 all the way).
  void footNext(double h) { next_ = std::clamp(h, 0.0, 1.0); }
  // The next stroke's velocity as the player means it (the file's or the plan's, not yet the drum's own by its level's calibration):
  // what an accent is told by. (Not called, live: the velocity played.)
  void writtenNext(int velocity) { written_ = velocity; }
  // K1: the closed hat's looseness (0 pressed, as written .. 1 the upper plate just resting on the
  // lower: washy); K2: how far a 46 opens at most (1 all the way .. 0 barely). -seq: knob 1 X.
  bool setKnob(int k, double x) override;

 private:
  double ur();
  void lean();          // where the rod leaves the upper plate hanging next
  void stroke(int velocity);
  void control(double dt);
  // The foot held at height h (0 .. 1) on the pedal, the rod moving there at up to `speed` m/s.
  // Below kRest of the travel the plates touch: pressed from the foot's force (h = 0) down to the
  // upper plate's own light rest (h = kRest); above it they part, up to the open gap at 1.
  void hold(double h, double speed);
  double foot46() const;  // how high the foot goes for a 46 now
  double cc4_ = -1;       // the foot controller's last value (-1: none sent: a 46 opens all the way)
  double height_ = 0;     // where the foot holds the pedal now
  bool hadStroke_ = false;
  int velHist_[16] = {};
  int velN_ = 0;
  int written_ = -1;
  double next_ = -1;      // the plan's height for the next stroke (-1: none)
  double loose_ = 0, openCap_ = 1;
  long traced_ = 0;
  HiHatModel& m_;
  Rng rng_{streamSeed(Stream::kHiHatPlayer)};
  enum Foot { kDown, kReady, kOpen } foot_ = kDown;
  double leanX_ = 0, leanY_ = 0;
  double strokeIn_ = -1, closeIn_ = -1, liftIn_ = -1, splashIn_ = -1, since42_ = 100;
  int strokeVel_ = 0;
  double closeSpeed_ = 0.6, closeForce_ = 30, closeLand_ = 0;
  static constexpr double kEase = 1.5e-3;  // (the foot eases off over the rims' last 1.5 mm)
  static double landSpeed(int velocity);   // how fast the foot lands the plates for a 44 (m/s; 0: not eased)
  bool brush_ = false;
  bool brushKey_ = false;  // this stroke is the brush's (keys 43, 47)
  double flat_ = 0.35;
};

}  // namespace pajupilli
