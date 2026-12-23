// Reed instruments on the bore waveguide: a reed valve at the top of the air
// column (the mouthpiece or the staple), driven by the player's mouth pressure.
//
//   - The reed: a damped mass-spring per unit area (Wilson & Beavers 1974;
//     Chaigne & Kergomard 2016, ch. 9): x'' + qr wr x' + wr^2 x = (pm - p) / mu,
//     x the displacement towards the lay (or the other blade), the opening
//     h = H - x; it beats (closes) when x reaches H. The lips set H, add
//     stiffness and damping (the player's "lip force"); the tongue on the
//     reed closes and damps it.
//   - The flow through the slit: Bernoulli, U = w h sqrt(2 |pm - p| / rho)
//     (the jet's kinetic energy is lost in the mouthpiece). A double reed's
//     narrow duct adds a head loss: (pm - p) = rho U^2 / 2 (1 / (w h)^2 + psi / sd^2)
//     (Vergez et al. 2003): the flow saturates sooner. Every design keeps psi 0:
//     Almeida, Vergez & Causse 2007 measured oboe and bassoon reeds working as the
//     clarinet's, their difference pressure recovery in the staple, not this loss.
//   - The reed sweeps air as it moves: sr dx/dt into the mouthpiece.
// The mouthpiece cell's pressure and the reed flow are solved together each
// sample (trapezoidal, the flow's square root in closed form).
#pragma once

#include <algorithm>
#include <cmath>

#include <memory>

#include "flute.h"  // Embouchure
#include "saxwall.h"
#include "tube.h"
#include "vmath.h"

namespace pajupilli {

// PJ_BAGPIPE_PITCH: the A the pipes are tuned to (440 default, "highland"/"band" 475 for the modern
// pipe-band pitch, or the A in Hz 420 .. 500). One parse for the chanter's geometry (Reed's constructor)
// and the drones' tuning (src/reedplayer.cc), so the two never disagree and an invalid value is said
// once (lens review T03500ece).
double bagpipePitchHz();
// PJ_BAGPIPE_A: the pipes built at 440 and resampled to this A (src/voice.cc); 0: not set, refused, or
// PJ_BAGPIPE_PITCH set too.
double bagpipeResampleHz();
// The A the pipes sound at, by either knob: what the calibration tunes the chanter to.
double bagpipeSoundingHz();

class Reed : public Tube {
 public:
  explicit Reed(const Instrument& inst);
  void setEmbouchure(const Embouchure& e) { target_ = e; }
  const Embouchure& embouchure() const { return target_; }
  // The mouth's resonance (Embouchure::tract) set at once to what was asked, not glided in.
  void snapTract();
  // The mouth's volume, x its own (the back of the tongue raised for a "ku" leaves the whole mouth before the reed,
  // and the "oh" behind it: src/reedplayer.cc, PJ_REED_KU_MOUTH).
  // (held over 0: a mouth of no volume divides by it, as PJ_MOUTHVOL=0 did; PJ_REED_KU_MOUTH=0 came here)
  void setMouth(double x) {
    const double v = std::max(x, 0.01);
    if (v != mouthX_) mouthX_ = v, mouthSet();
  }
  // A few cycles of flow at hz into the mouthpiece (peak m^3/s), from now:
  // the player's start (ReedParams::prime).
  void prime(double peak, double hz, double cycles) {
    if (!(hz > 0) || !(cycles > 0)) { primeAt_ = primeLen_ = 0; return; }
    primeAmp_ = peak;
    primeW_ = 2 * math::kPi * hz / fs_;
    primeLen_ = int(std::clamp(cycles * fs_ / hz, 1.0, 1e9));
    primeAt_ = 0;
  }
  // Percussive reed slap-tongue transient (OrchestraReview Flute/Clarinet #13):
  // zero-DC suction-release flow pop injected into the mouthpiece cell over durSec (~3 ms).
  void slapPulse(double peak, double durSec) {
    slapAmp_ = peak;
    slapLen_ = int(std::clamp(durSec > 0 ? durSec * fs_ : 0.0, 2.0, 1e9));
    slapAt_ = 0;
  }

  double testResponse() const override { return bore_.s.p()[ec_]; }
  void resetAir() override;
  // Introspection for tests.
  double mouthPressure() const { return pm_; }
  double mouthpiecePressure() const { return bore_.s.p()[ec_]; }
  double reedOpening() const { return h_; }
  double reedFlow() const { return u_; }
  const SaxWall* wall() const { return wall_.get(); }
  // Closing pressure at mezzo-forte lips: the reed's own scale of pressure (Pa).
  double closingPressure() const { return inst_.design->reed.k * inst_.design->reed.h0; }
  void setThroatRes(double x) { throatRes_ = x; }
  // The duduk's companion player's drone (PJ_DUDUK_DAM): its pitch and level, and its next sample, which the player adds
  // to the voice's sound (src/reedplayer.cc: past the ear, and past the melody's own gain).
  // (hz of 20 or less, or a gain of 0: it fades where it stands)
  void setDamDrone(double hz, double gain) {
    if (hz > 20) damHz_ = hz, damTarget_ = gain;
    else damTarget_ = 0;
  }
  float damSample();

 public:
  void process(float* out, int n) override;
 private:
  void controlStep() override;
  void settle() override;
  float sample() override;

  const ReedParams& rp_;
  Embouchure target_, cur_;
  double tongue_ = 0;
  bool played_ = false;  // blown at least once (the tongue may rest on the reed)
  // The reed: displacement towards closing and its velocity; the opening.
  double x_ = 0, v_ = 0, h_ = 0, dp_ = 0;
  // Per control block: rest opening, wr^2, damping, 1 / mu, trapezoid matrix.
  double H_ = 0, w2_ = 0, g_ = 0, invMu_ = 0;
  double t00_ = 1, t01_ = 0, t10_ = 0, t11_ = 1, b0_ = 0, b1_ = 0;
  // Mouth.
  double pm_ = 0, u_ = 0, ut_ = 0, mouthX_ = 1;
  // (... its volume's compliance and the vowel's tube, set with the controls: mouthSet)
  void mouthSet();
  double mouthC_ = 0, mouthCdt_ = 0, vowelDt_ = 0, vowelDen_ = 1;
  double primeAmp_ = 0, primeW_ = 0;
  int primeLen_ = 0, primeAt_ = 0;
  double slapAmp_ = 0;
  int slapLen_ = 0, slapAt_ = 0;
  double glotLp_ = 0, noiseLp_ = 0, noiseHp_ = 0, glotA_, noiseA_, noiseHpA_;
  double kNoise_, kSweep_, kLipH_, kGlotNoise_, kFr_ = 1, kQr_ = 1;
  double psi_ = 0;  // the double reed's duct loss (the design's, or PJ_REEDPSI)
  // (Experiments. The blades' progressive closing: a contact spring past contactAt
  // (PJ_REEDCONTACT*), and its trapezoid matrix; the slit narrowing from the sides
  // past meetAt (PJ_REEDMEET*). The design's (the oboes, the bassoons, the
  // duduk), or by the name of a variant that shares its design (reedLay, src/reed.cc: the baroque oboe, the
  // classical clarinet); the knobs over both.
  double contact_ = 0, contactAt_ = 0.5, contactD_ = 0.5;
  double c00_ = 1, c01_ = 0, c10_ = 0, c11_ = 1, cb0_ = 0, cb1_ = 0;
  double meetAt_ = 1, meet_ = 1;
  // (Diagnosis, PJ_REEDPROBE: the mouth pressure against the closing pressure, the share of the cycle shut.)
  std::unique_ptr<SaxWall> wall_;  // (PJ_SAX_WALL: the bell's brass wall, src/saxwall.h)
  // Post-bore acoustic voicing biquad cascade (saxophone mouthpiece, Oehler clarinet, English horn
  // pear-bell bulb, oboe bell lip, duduk dark cylindrical radiation, shawm outdoor brilliance;
  // applied after bore radiation so calibration and passive bore tuning stay untouched).
  // (The saxophone's piece, its mouthpiece's, is read when the model is made: the piece's style, era and director are set
  // before its voices, and a voice does not outlive its piece.)
  static constexpr int kMaxVoiceBiquads = 4;  // (one past the bassoon's three; a filter over it is said, not dropped)
  int mpN_ = 0;
  double mpB_[kMaxVoiceBiquads][3] = {{1, 0, 0}, {1, 0, 0}, {1, 0, 0}};
  double mpA_[kMaxVoiceBiquads][2] = {{0, 0}, {0, 0}, {0, 0}};
  double mpZ_[kMaxVoiceBiquads][2] = {{0, 0}, {0, 0}, {0, 0}};
  double throatRes_ = 0;
  double tractHissScale_ = 1;
  double damHz_ = 0, damTarget_ = 0, damEnv_ = 0, damPh_ = 0, damLp_ = 0;
  double damUpA_ = 0, damDnA_ = 0, damLpA_ = 0;
  double prAt_ = 0, prN_ = 0, prG_ = 0, prShut_ = 0, prT_ = 0, prH_ = 0, prK_ = 0, kEff_ = 0, prY_ = 0, prYY_ = 0, prDD_ = 0, prWallPk_ = 0;
};

}  // namespace pajupilli
