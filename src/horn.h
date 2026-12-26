// Brass on the bore waveguide: the lips buzzing in a cup mouthpiece at the top
// of the air column, the valves switching loops of tubing in.
//
//   - The lips: an outward-striking valve (Elliott & Bowsher 1982; Velut et
//     al. 2017; research/horns.md 1.2), one mass per area:
//       x'' + (wl / Q) x' + wl^2 x = (pm - p) / mu,   opening h = H + x,
//     the mouth pressure pushes them open into the cup, the cup's pressure
//     pushes them shut. The player sets the resonance fl (tension) per note,
//     a little below the partial; the rest opening H = hk / fl. They may
//     overlap a little when shut (no flow); the opening is smoothed near zero
//     (Vergez & Rodet 2001) so the flow's derivative stays continuous.
//   - The flow: Bernoulli through w h (the jet's energy is lost in the cup),
//     plus the lips' swept flow sr dx/dt.
//   - The cup is a volume in the first cell, the throat's mass is in the
//     first interfaces (the exact integral of dx / S over each).
//   - A valve: its loop is a bore of its own, linked to the two cells around
//     the valve's port in the main bore. Pressing it shuts the port and opens
//     the links over the stroke: half-way both paths are part open (a
//     half-valve). The links are leapfrog interfaces too (a mass and, part
//     open, a resistance), solved before the bores step, their flows applied
//     after.
#pragma once

#include <algorithm>
#include <memory>

#include "flute.h"  // Embouchure
#include "tube.h"

namespace pajupilli {

class Horn : public Tube {
 public:
  explicit Horn(const Instrument& inst);
  // e.reed: the lip resonance (Hz); e.lung, e.tongue, e.glottis, e.noise, e.air.
  void setEmbouchure(const Embouchure& e) { target_ = e; }
  const Embouchure& embouchure() const { return target_; }
  // The valves: 'x' pressed, valve 1 first. fingerSpeed as for keys.
  void setHoles(const char* pattern, double fingerSpeed = 1) override;

  double testResponse() const override { return bore_.s.p()[ec_]; }
  void resetAir() override;
  void fadeBore(float g);  // the bore's and the valves' standing wave x g (a restart's quieting, PJ_BRASS_QUIET)
  // One of a brass section (src/brasssect.cc): this instrument's own build, fixed for its seat.
  void vary(unsigned seat) override;
  // Introspection for tests.
  double mouthPressure() const { return pm_; }
  double cupPressure() const { return bore_.s.p()[ec_]; }
  double lipOpening() const { return h_; }
  double lipFlow() const { return u_; }
  double valve(int i) const { return valve_[i].s; }
  double slide() const { return slideNow_; }  // the slide's extension (mm of tube)
  double slideHeld() const;                   // ... with the arm's bend and vibrato in it (as setSlide has it)
  int valves() const { return nValves_; }
  double slideMost() const { return lp_.slide ? lp_.slide[6] : 0; }  // (7th position's)
  double muted() const { return muteNow_; }
  // The arm had this long (s) since the last note ended: the slide is that far on its way
  // before the new one speaks (after a rest it is there; without this every tongued note
  // began while the slide still travelled, a scoop of 50 cents into a note in 7th).
  void slideAhead(double secs);
  // A slide instrument: the pitch wheel's bend as the arm's (cents, the slide moved by it over the position the
  // note has: out to bend down, in to bend up, never shorter than 1st position).
  bool hasSlide() const { return lp_.slide != nullptr; }
  void setSlideBend(double cents);
  // Hand-stopping (horn) or orchestral straight mute (trumpet/trombone/tuba): 0 open .. 1 muted/stopped.
  void setMute(double amt) { muteTarget_ = std::clamp(amt, 0.0, 1.0); }
  // Extra ff cuivre shock brassiness above calibrated dynHi on horn (PJ_HORN_FF_BRASS).
  void setCuivre(double over) { nlCuivre_ = std::clamp(over, 0.0, 1.0); }

 public:
  void process(float* out, int n) override;
 private:
  void controlStep() override;
  void settle() override;
  float sample() override;

  // A damped mass-spring, trapezoidal: x'' + g x' + w^2 x = F.
  struct Mode {
    double x = 0, v = 0;
    double t00 = 1, t01 = 0, t10 = 0, t11 = 1, b0 = 0, b1 = 0;
    void set(double w, double g, double dt);
    void step(double f) {
      const double xn = t00 * x + t01 * v + b0 * f;
      v = t10 * x + t11 * v + b1 * f;
      x = xn;
    }
  };

  struct Valve {
    std::unique_ptr<Bore> loop;
    int a = 0;          // the port: the interface between main cells a and a + 1
    int n = 0;          // the loop's cells
    double link = 0;    // each link's length (m)
    double area = 0;    // the loop's area (m^2)
    double s = 0;       // 0 up .. 1 down (the loop's open share)
    double t = 0;       // stroke time 0 .. 1
    int target = 0;
    double stroke = 0.012;
    float cw = 0, cp = 0;   // link update: w+ = cw w + cp (p_from - p_to)
    float w1 = 0, w2 = 0;   // into the loop at a, out of it into a + 1
    bool awake = false;     // the loop's air moves: stepped (always while linked)
  };
  // A valve up: its loop, shut off, rings down to still air.
  static bool still(const Bore& b, double area);
  void setValveCoefs(Valve& v);

  const LipParams& lp_;
  Embouchure target_, cur_;
  double tongue_ = 0;
  // The lips: the outward mode (displacement into the cup) and the inward
  // one (towards the mouth); the opening and the force on them.
  Mode out_, in_;
  Mode shut_;  // (the outward mode's step while the lips press shut: PJ_LIPCONTACT)
  double shutK_ = 0, contactK_ = 0, contactZ_ = 0.5, contactLoud_ = 0, contactLoudZ_ = 0.5;
  double h_ = 0, dp_ = 0;
  double H_ = 0, invMu_ = 0;
  double lowHz_ = 0, lowMu_ = 0, lowW_ = 0, wScale_ = 1;  // (the low register's lips: LipParams::lowHz; wScale_ the width's)
  bool nlLoops_ = false;  // (LipParams::nlLoops)
  bool nlBore_ = false;   // (PJ_BRASS_NL: the steepening in the bore, Bore::setNonlinear)
  // Mouth.
  double pm_ = 0, u_ = 0, ut_ = 0;
  double kTractQ_, tractDtOverMt_ = 0, tractDen_ = 1;
  double glotLp_ = 0, noiseLp_ = 0, noiseHp_ = 0, glotA_, noiseA_, noiseHpA_;
  double kNoise_, kSweep_, kGlotNoise_, kQ_, kEps_, kPress_ = 1, kRelease_, kStroke_, kStrokeMin_ = 0, kMu_, kHk_, kW_, kIn2_, kInQ_, kInA_, kQExp_;
  double inA_ = 0;  // the inward mode's share now: kInA_ x the embouchure's (PJ_LIP2_DYN)
  Valve valve_[4];
  int nValves_ = 0;
  // The slide: its cells (stretched evenly), where it is (mm of added tube)
  // and where it goes, over a stroke (s).
  int slideA_ = 0, slideB_ = 0;
  double slideLen_ = 0;  // the slide's tube in 1st position (m)
  double slideNow_ = 0, slideFrom_ = 0, slideTo_ = 0, slideT_ = 1, slideDur_ = 0.05;
  void setSlide(double mm);
  void setTract();
  double slideBendCents_ = 0;
  // Brassiness: the outgoing wave at cell nlCell_, its samples' arrival times
  // at the bell (earlier the higher the pressure: c + beta u), warped onto the
  // output's clock; the difference from the linear wave radiates.
  static constexpr int kNlRing = 256, kNlLook = 48;
  int nlCell_ = -1;
  double nlK_ = 0, nlK0_ = 0, nlD0_ = 0, nlGain_ = 0, nlPrev_ = 0, nlPrev2_ = 0, nlLpA_ = 1, nlLpB_ = 1, nlLp1_ = 0, nlLp2_ = 0;
  double nlEnv_ = 0, nlEnvA_ = 0, nlFfBoost_ = 0, nlFfLo_ = 1200.0, nlCuivre_ = 0;
  float nlVal_[kNlRing] = {};
  double nlT_[kNlRing] = {};
  long nlIn_ = 0, nlOut_ = 0;
  double nlMax_ = -1e9;
  double brassy(double pPlus);
  // The bell's radiation above ka ~ 1 (horn.cc): a resistance and a compliance in series,
  // beside the bore's own low-ka load at the last cell.
  int bellCell_ = -1;
  double bellG_ = 0, bellCk_ = 0, bellPc_ = 0, bellW_ = 0;
  // Hand-stopping / orchestral straight mute radiation filter (Horn::setMute; OrchestraReview Brass #5).
  struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    double run(double x) {
      const double y = b0 * x + z1;
      z1 = b1 * x - a1 * y + z2;
      z2 = b2 * x - a2 * y;
      return y;
    }
    void reset() { z1 = z2 = 0; }
  };
  Biquad muteHp_, mutePk_, voice_[2];
  int voiceN_ = 0;
  double muteTarget_ = 0, muteNow_ = 0, muteAlpha_ = 1;
  bool muteIsHorn_ = false, muteIsHarmon_ = false, muteFfEdge_ = false;
};

}  // namespace pajupilli
