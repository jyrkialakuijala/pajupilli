// The rotary speaker (research/rotary.md §12): the organ's console signal into the cabinet's tube amp,
// an 800 Hz crossover, the treble horn and the bass drum's scoop each turned by its own motor and
// belt, heard by two microphones (stereo).
//
//   - The amp: the driver and the push-pull pair as a soft, slightly asymmetric clip whose drive
//     follows the organ's expression; its supply sags under a loud passage.
//   - The rotors: each speeds up and slows down by its own inertia (the horn ~0.5 s up, 0.8 s
//     down; the drum ~4 s up, ~8 s down), so a speed change is a gesture, the drum lagging.
//   - The horn: one mouth on a 0.17 m arm. To each microphone its direct path and two wall
//     reflections (image sources turning with it), each a delay line read at the moving distance
//     (the Doppler) and weighted by the mouth's directivity in three bands (the highs beam), plus
//     the base's leakage that does not turn.
//   - The drum: below ~200 Hz it does not modulate; above, the scoop's beam turns (amplitude and
//     a little Doppler).
//   - The cabinet: a short reverberation (a 4-line FDN, ~40 ms) of both rotors.
//   - The microphones: a pair ±60° off the front at 0.4 m: left and right.
#pragma once

#include <cmath>
#include <cstdint>
#include <vector>

#include "rng.h"

namespace pajupilli {

class Rotary {
 public:
  // spread: this cabinet's parts off their nominal values by up to this share each (0: as built;
  // two cabinets side by side: ~0.07), drawn from the seed.
  // speed: all its speeds x this; ratioSlow, ratioFast: the horn's speed over the drum's on chorale
  // and on tremolo (0: PJ_ROTARY_RATIO, 1.6).
  // flaws, parts: the cabinet's two streams' seeds (src/rng.h streamSeed: its owner's entries in
  // src/streams.h, the instrument's instance and the cabinet's number in it): its flaws, pulleys,
  // microphones and running noise; its parts' spread.
  void setup(double fs, uint64_t flaws, uint64_t parts, double spread = 0, bool log = true, double speed = 1, double ratioSlow = 0,
             double ratioFast = 0);
  // The drum's own time to run down and to run up, x the usual (its bearing's friction and its belt; its motor's pull).
  void drumRun(double down, double up) { runDown_ = down, runUp_ = up; }
  // (it is built and drawn at its first sample, process)
  // Other seeds, its other arguments as they were (the voice's instance, known after the model is
  // built: src/voice.h seed). Before the first sample.
  void reseed(uint64_t flaws, uint64_t parts);
  void setFast(bool fast) { fast_ = fast; brake_ = false; }
  // The slow speed x this (a planned nudge on a long note: 1 none).
  void setBoost(double b) { boost_ = b; }
  void setBrake(bool on) { brake_ = on; }
  void setDrive(double d) { drive_ = d; }  // the amp's input gain (1: clean at mezzo-forte)
  // Its sound's states cleared (the amp, the crossover, the horn's filters, the delay rings, the
  // drum's rattle, the inner reverberation): after a non-finite sample. The rotors turn on.
  void reset();
  bool fast() const { return fast_; }
  bool braked() const { return brake_; }
  double hornHz() const { return hornW_; }
  double drumHz() const { return drumW_; }
  // For the picture (-out_mp4, src/leslietile.cc), read only: the rotors' angles (rad, 0 to the front, then to the left; the drum turns
  // the other way), how strongly each is fed (the mean of the amplitude over 0.05 s).
  double hornAngle() const { return hornPh_; }
  double drumAngle() const;
  double drumTurn() const;  // (the drum's speed with its way, Hz)
  double hornLevel() const { return hornMeter_; }
  double drumLevel() const { return drumMeter_; }
  // One sample of the console signal in; left and right out.
  void process(float in, float& left, float& right, float* rays = nullptr);
  // The cabinet radiating into the room: the sound leaving it toward kRays directions round it
  // (0: the front, toward the listener; then +-60, +-120, 180 degrees), each with its Doppler
  // (the horn's distance along it) and the horn's beam toward it, at 1 m (filled when rays is
  // given to process()).
  static constexpr int kRays = 6;
  static double rayAngle(int k) { static const double a[kRays] = {0, 60, -60, 120, -120, 180}; return a[k] * M_PI / 180; }

 private:
  struct Ring {
    std::vector<float> b;
    int mask = 0, w = 0;
    void init(int n) { int s = 1; while (s < n) s <<= 1; b.assign(s, 0.0f); mask = s - 1; w = 0; }
    void push(float x) { b[w] = x; w = (w + 1) & mask; }
    // samples back (>= 1), cubic (4-point Lagrange)
    float read(double delay) const {
      const double rp = double(w) - delay;
      const int i = int(std::floor(rp));
      const double t = rp - i;
      const float y0 = b[(i - 1) & mask], y1 = b[i & mask], y2 = b[(i + 1) & mask], y3 = b[(i + 2) & mask];
      const double c0 = -t * (t - 1) * (t - 2) / 6, c1 = (t + 1) * (t - 1) * (t - 2) / 2;
      const double c2 = -(t + 1) * t * (t - 2) / 2, c3 = (t + 1) * t * (t - 1) / 6;
      return float(c0 * y0 + c1 * y1 + c2 * y2 + c3 * y3);
    }
  };
  double fs_ = 48000, dt_ = 1 / 48000.0;
  double runDown_ = 1, runUp_ = 1;  // (drumRun)
  double spread_ = 0, speed_ = 1, ratioSlow_ = 0, ratioFast_ = 0;  // (setup's, for build)
  uint64_t flaws_ = 0, parts_ = 0;
  bool built_ = false;
  void build();
  bool fast_ = false, brake_ = false;
  double boost_ = 1;
  double drive_ = 1, sag_ = 0, bias_ = 0, flux_ = 0;
  // (the amp run at 4 x the rate once it is driven past PJ_ROTARY_OSDRIVE (6: past every preset's,
  // the rock organ's 5; the overdrive knob's x8 reaches 40): its harmonics no longer fold back,
  // src/oversample_data.h's 192 kHz low-pass up and down; once on, it stays on (no step))
  bool os_ = false;
  double osIn_ = 1, biasPlain_ = 0, fluxPlain_ = 0;  // (the oversampler coming in: how far, < 0 not yet; the plain path's own states meanwhile)
  double osUp_[4][2] = {}, osDown_[4][2] = {};
  double outDc_ = 0, aOut_ = 0;  // (the output transformer: what it does not pass, its step)
  double hornW_ = 0.8, drumW_ = 0.67, hornPh_ = 0, drumPh_ = 0;
  double hornMeter_ = 0, drumMeter_ = 0;
  double hornI_ = 0, drumI_ = 0;  // (the speed controls' integrals)
  double hornSlow_, hornFast_, drumSlow_, drumFast_;
  double hornR_ = 0.17, drumR_ = 0.20, accH_ = 1, accD_ = 1;  // (the rotors' radii; their motors' strength x)
  bool log_ = true;
  // The crossover (2nd order at 800 Hz) and the bands.
  double lp1_[2] = {}, hp1_[2] = {};
  double xa_[3], xb_[3], xhb_[3];  // (the low-pass's numerator, the shared denominator, the high-pass's numerator)
  // The horn's own response (its cutoff, its mouth's ripple, its driver's top): fixed sections.
  static constexpr int kHornEq = 6;
  double hornEqB_[kHornEq][3] = {}, hornEqA_[kHornEq][3] = {}, hornEqS_[kHornEq][2] = {};
  double hornLo_ = 0, hornMid_ = 0, aLo_, aMid_;
  double drumLo_ = 0, aDrum_;
  Ring horn_[3], drum_;  // the horn's three bands, the drum's turning part
  Ring hornAll_;         // the horn's whole band (its reflections inside the cabinet)
  float drumFixed_[2048] = {};
  int dfw_ = 0;
  // The cabinet's tail.
  // The cabinet's own flaws (seeded by its serial; PJ_ROTARY_AGE scales them, PJ_ROTARY_NOISE the
  // machinery's noises).
  double age_ = 1, noise_ = 1;
  double hornEcc_ = 0, hornEccPh_ = 0, drumEcc_ = 0, drumEccPh_ = 0;  // a rotor's speed within a turn
  double beltEcc_[2] = {}, beltPh_[2] = {};                          // its belt's own wobble
  double huntH_ = 0, huntD_ = 0;                                     // the motors' hunting
  int ctl_ = 0;
  double micX_[2] = {}, micY_[2] = {}, micEl_[2] = {};
  double rayMean_ = 0;
  double a5000_ = 0, a1500_ = 0, a800_ = 0;  // one-pole steps at those frequencies (setup)
  double driveFor_ = -1, drivePow_ = 1;       // drive_^0.3, for the drive_ it was found for
  double windLp_ = 0, windHp_ = 0;                                   // the horn's wind
  double rattleX_ = 0, rattleV_ = 0, rattleW_ = 1000, rattleQ_ = 20, rattleGap_ = 1, rattleHp_ = 0, rattleIn_ = 0;
  double click_ = 0, clickPh_ = 0, t_ = 0;
  bool lastFast_ = false;
  double normal();
  std::vector<float> fdn_[4];
  int fdnPos_[4] = {}, fdnLen_[4] = {};
  double fdnG_[4] = {};
  Rng rng_{streamSeed(Stream::kRotary)};
};

// Rotary cabinets standing in a room, heard by the listener's pair (the organ's, src/tonewheel.cc;
// the electric piano's two, src/tinepiano.cc): each cabinet's rays (Rotary::process's) delayed
// along its paths to the two microphones, 2 m apart, aimed 55 degrees out to their sides, D m in
// front (PJ_ROTARY_LISTENER, 4): directly, off the side walls 4 m off, the back wall 1.5 m behind
// the rearmost cabinet, its corners, the floor 1 m down; each path fed by the two rays leaving the
// cabinet toward it (its facing), weighted by the reflection's loss, the microphone's aim and the
// distance.
class RotaryRoom {
 public:
  struct Place { double x = 0, y = 0, rot = 0; };  // (m: x toward the listener, y to the left; its facing, rad)
  void setup(double fs, const std::vector<Place>& places);
  // The room's shape before setup: the listener pair's distance and the side walls' (m; 0: the
  // organ's own small room, PJ_ROTARY_LISTENER (4) and 4 m).
  void shape(double listener, double sideWall) { listener_ = listener, sideWall_ = sideWall; }
  // One sample of nc cabinets' rays: the pair's early sound added to el, er; the rays' sum to sum.
  void step(const float (*rays)[Rotary::kRays], int nc, double& el, double& er, double& sum);
  void reset();

 private:
  struct Cab {
    Place p;
    std::vector<float> ring[Rotary::kRays];  // (its rays, delayed to the paths)
    // Per path (direct, left wall, right wall, back wall, back-left, back-right corners, the floor)
    // and microphone: the delay (samples), and the two rays leaving toward it with their gains.
    int dly[7][2] = {}, ray[7][2][2] = {};
    double g[7][2][2] = {};
  };
  std::vector<Cab> cab_;
  int pos_ = 0;
  double listener_ = 0, sideWall_ = 0;
};

// Two Leslies, one left and one right, for an electric piano (src/tinepiano.cc, src/fmsynth.cc):
// the organ's two-cabinet set (src/tonewheel.cc), each its parts +-7 % off nominal, its own speed
// (x 1.172, x 1.081: their cross ratios far from simple fractions) and horn-to-drum ratio (the
// model's own; the published 122's 1.20 slow, 1.17 fast), each its own valve amp. In the room as
// the organ's left and right cabinets: 0.3 m toward the listener, 2 m either side, each turned 25
// degrees in; their early sound the listener pair's own (the instrument's ownEarly / takeEarly),
// or their close microphones (PJ_ROTARY_MICS=close). Slow until setFast.
class LesliePair {
 public:
  // flaws, parts: its owner's entries in src/streams.h (the tine piano's, the FM piano's: their
  // cabinets' draws apart); each cabinet's seeds streamSeed(entry, instance, cabinet).
  void setup(double fs, Stream flaws, Stream parts, uint32_t instance = 0);
  // The voice's own pair (src/voice.h seed: Ensemble's instance), drawn again before the first sample.
  void seed(uint32_t instance);
  bool built() const { return built_; }
  void setFast(bool f) { for (Rotary& r : les_) if (r.fast() != f) r.setFast(f); }
  bool roomMics() const { return roomMics_; }
  // One sample in (to both). Close: a, b the cabinets' left and right (returns false). In the
  // room (once it has taken early sound): a, b the pair's early sound, sum the rays' sum for the
  // room's late field (returns true; the caller queues the early sound, scaled, by queueEarly).
  bool process(float in, double& a, double& b, double& sum);
  void queueEarly(float l, float r) { earlyL_.push_back(l), earlyR_.push_back(r); }
  // (the room's call: the queued early sound added, x g; from then on the cabinets radiate)
  void takeEarly(int n, float* l, float* r, float g);
  void reset() {
    room_.reset();
    for (Rotary& r : les_) r.reset();
    earlyL_.clear();
    earlyR_.clear();
  }

 private:
  Rotary les_[2];
  RotaryRoom room_;
  Stream flaws_ = Stream::kRotary, parts_ = Stream::kRotarySpeed;
  bool built_ = false, roomMics_ = true, inRoom_ = false;
  std::vector<float> earlyL_, earlyR_;
};

}  // namespace pajupilli
