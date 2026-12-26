// Struck and plucked things as their modes (the GM ethnic and percussive
// families: research/sitar_shamisen.md, banjo_koto.md, kalimba_fiddle.md,
// steelpan_taiko.md, bells_blocks.md).
//
// An instrument is a set of vibrators (strings, tines, a pan's note areas,
// bells, heads) and, for the stringed ones, a body under a bridge:
//
//   - A vibrator: its lowest modes, each a damped oscillator of unit modal
//     mass, x'' + 2 s x' + w^2 x = f, stepped exactly (its free motion over a
//     sample is a matrix of four numbers; a force enters as an impulse on the
//     velocity first). Two directions: y (towards the bridge's top: what the
//     bridge feels, what a jawari bridge stops) and z (along the top), each
//     mode a hair apart between them, so the plane of its swing turns.
//   - The bridge and the body: the vibrators' y modes push the bridge (a
//     string's tension times its slope there; a tine's root force), the body
//     (its modes at the bridge, each with its own mass) moves, and its
//     acceleration drives every vibrator back: the strings not played ring
//     along (a sitar's sympathetic strings), the body's resonances colour
//     everything and take the energy away at their own rates.
//   - Contact: an obstacle under the string near its end (a sitar's jawari,
//     a shamisen's sawari): at a few points close to the termination the
//     string's height (from its modes) is compared with the obstacle's
//     surface; where it is below, a stiff one-sided spring pushes back
//     (linear, force ~ penetration, solved with the step) into the modes. The string wraps
//     on and off the curved bridge once per period: the buzz.
//   - Quadratic coupling (a steel pan's note: a shallow dome): the energy of
//     the fundamental flows into the octave and the twelfth after the hit
//     (forces from the potential a x1^2 x2 + b x1 x2 x3).
//   - Tension glide: a hard hit or pluck stretches the vibrator; every mode
//     runs a little faster while the amplitude is high (a taiko's thump).
//   - The excitation: a pluck (a force at a point that rises and lets go:
//     finger, plectrum, mizrab, tsume, thumbnail), a mallet (a mass with a
//     Hertz contact spring: stick, bachi, rubber beater, clapper), or a bow
//     (stick-slip friction solved each sample, as the double bass's).
//
// The sound: the body's (and each vibrator's own) radiating velocity,
// differentiated (a monopole's pressure ~ the volume acceleration); two
// projections for left and right.
#pragma once

#include <cstdint>

#include "wavejoin.h"
#include "rng.h"

namespace pajupilli {

class ModalSet {
 public:
  static constexpr int kMaxVib = 40, kModes = 64, kBody = 24, kContacts = 4;
  explicit ModalSet(double fs);
  double fs() const { return fs_; }

  // A vibrator's modes. freq: Hz; t60: s (each mode's own); n <= kModes.
  // exc: each mode's shape at the excitation point (unit modal mass);
  // bridge: the force on the bridge per unit of the mode's y (N/m: a
  // string's tension x its slope there, k pi T / L); back: how the bridge's acceleration drives the mode; rad: its
  // own radiation (for things with no body); side: left minus right.
  struct Def {
    int n = 0;
    float freq[kModes] = {}, t60[kModes] = {}, exc[kModes] = {}, bridge[kModes] = {}, back[kModes] = {},
          rad[kModes] = {}, side[kModes] = {};
    float modalMass = 1e-3f;  // kg: forces are divided by it
    float split = 0;          // z's modes: their frequency x (1 + split * a +-1 per mode)
    float zShare = 0.3f;      // the bridge feels z this much (its rocking)
    bool one = false;         // y only (a sympathetic string, a drone: z left out, half the work)
    // Contact: up to kContacts patches, each mode's shape there (a patch: a
    // short cosine-weighted stretch), the obstacle's height (m, the string at
    // rest 0, the obstacle below: negative), its stiffness (N/m, linear).
    int nc = 0;
    float cShape[kContacts][kModes] = {}, cHeight[kContacts] = {};
    float cK = 0;
    // Quadratic coupling (a steel pan's note, its shell's curvature: the
    // resonant terms of 1 : 2 : 3 or 1 : 2 : 4, tools/steelpan.py): up to
    // kQuad terms x_p'' += -g x_i x_j (per unit modal mass).
    static constexpr int kQuad = 6;
    int nq = 0;
    struct Quad { int p, i, j; float g; } quad[kQuad] = {};
    // Tension glide: every mode x sqrt(1 + glide * (amplitude / glideRef)^2).
    // `stiff`: the last so many modes are the stick's, not the skin's: they do not stretch with it.
    float glide = 0, glideRef = 1e-3f;
    int stiff = 0;
    // A string's tension modulation at audio rate (a banjo's "ring", Politzer): the string stretched by its
    // own swing (its sounding length L) and by the bridge's rise through the break angle (sin b), its
    // tension T x (1 + ea (stretch + sin b x_bridge)), ea = EA / (T L_total) (1/m; 0: none). Every mode then
    // feels -(dT/T) w_k^2 x_k, the bridge -ea T sin b stretch (the strings' pull at twice their frequencies).
    float ea = 0, tmL = 1, tmT = 0, tmSinB = 0;
    // Linear coupling between two of its modes (a vibraphone bar's
    // fundamental and the air in its resonator under it): a shared spring,
    // x_a'' += -g x_b and x_b'' += -g x_a (per unit modal mass), times the
    // vibrator's coupling (setCoupling: the fan's opening).
    static constexpr int kLin = 2;
    int nl = 0;
    struct Lin { int a, b; float g; } lin[kLin] = {};
  };
  void setVib(int i, const Def& d);
  // The same, of a string that rings on at another length (bridge at 0; m): its shape and its speed carried over, mode
  // by mode (shorter: up to the new end, the finger holding it there; longer: still beyond the old one).
  void setVibMoved(int i, const Def& d, double oldLen, double newLen);
  const Def& def(int i) const { return vib_[i].def; }
  int vibs() const { return nVib_; }
  // Every mode of vibrator i x ratio (a string pressed behind the bridge, a
  // meend, a stopped length; a retuned pan note), at once or over `glide` s.
  void retune(int i, double ratio, double glide = 0);
  double ratio(int i) const { return vib_[i].ratio; }
  // Vibrator i at rest at once (a pool's bell taken for another note).
  void silence(int i);
  // Its excitation point's shape (a different place to pluck or strike).
  void setExcitation(int i, const float* shape);

  // The body at the bridge: its modes (Hz, t60 s), each one's mass at the
  // bridge (kg), radiation and side weights.
  void setBody(int n, const float* freq, const float* t60, const float* mass, const float* rad, const float* side);

  // Pluck vibrator i: a force (N) rising over `rise` s, held `hold` s, let go
  // over `slip` s; angle: the pull's direction from z towards y (rad).
  // repluck: of a vibrator still ringing, the energy the pick takes from the modes that swing
  // fully where it meets the string (0: none, the new pull only added to the old motion).
  void pluck(int i, double force, double rise, double hold, double slip, double angle = 0.6, double repluck = 0);
  // The last pluck of vibrator i let go smoothly: the force falls as a Gaussian's integral (an erfc,
  // sigma = slip / sqrt 12, over +-3 sigma) instead of a straight line, so the release is a low-pass
  // with no nulls: every mode is taken the less the slower the release (a line's sinc puts nulls at
  // f = 1/slip, 2/slip ...), and modes well under 1/slip as by the line (the same second-order term).
  void smoothRelease(int i);
  // Something touching ringing vibrator i where its excitation shape is (a finger coming to rest on
  // a string): over `contact` s, each mode keeps (1 - take) ^ |its shape there| of its energy, the
  // swing toward the toucher's side only (the angle of its last pluck), as a repluck takes.
  void touch(int i, double take, double contact);
  // A mallet: mass (kg), speed (m/s), contact stiffness K (N/m^alpha), alpha.
  // (klin: a linear stiffness beside the power law, N/m: a wound mallet's yarn takes a first touch
  // with a finite stiffness, not the bare law's none; 0: the bare law, as every other caller.)
  void strike(int i, double mass, double speed, double K, double alpha = 1.5, double klin = 0);
  // The bow on vibrator i: its speed (m/s), force (N); exc is the shape under
  // the hair (set it with setExcitation). force 0: off the string.
  void bow(int i, double speed, double force, double rise = 0.03);
  bool bowing(int i) const { return vib_[i].bowOn; }
  // A force on the bridge from outside the set this sample (N; a bowed
  // waveguide string's): added to the vibrators' push.
  void push(float F) { extF_ += F; }
  // A knock on the body at the bridge: a half-sine force (N) lasting dur s,
  // after delay s (a shamisen's bachi meeting the skin after the string).
  void knock(double force, double dur, double delay = 0);
  // The linear couplings of vibrator i x s (a vibraphone's fan: 1 open, ~0 closed).
  void setCoupling(int i, float s) { vib_[i].couple = s; }
  // Single-mode frequency ratio and extra damping (1/s) modulation (vibraphone fan tube detuning & orifice loss).
  void setModeMod(int i, int mode, float freqScale, float extraLoss);
  bool vibAwake(int i) const { return i >= 0 && i < nVib_ && vib_[i].awake; }
  // A damper (a finger, the hand, a felt): every mode of i dies at `rate` 1/s (0: off).
  void damp(int i, double rate);
  // A finger resting on i at one place (a koto's left hand pressing behind the ji): each mode
  // its own added loss, 1/s (the more, the more the mode swings there); nullptr: none. Kept
  // through retunes and new defs (setVib) until set again.
  void dampModes(int i, const float* rate);
  // The vibrator's energy (per unit modal mass; tests).
  double energy(int i) const;

  // One sample: the sound (and its side signal, left = out + side).
  float sample();
  float side() const { return side_; }
  // Each vibrator's own share of sample()'s sound (keepEach(true) first; the body's is not in any):
  // a vibraphone's bars, each at its own place in the room.
  void keepEach(bool on) { keepEach_ = on; }
  float each(int i) const { return eachY_[i]; }
  bool asleep() const {
    if (kickT_ < kickDur_) return false;
    for (int i = 0; i < nVib_; ++i)
      if (vib_[i].awake) return false;
    for (int j = 0; j < nb_; ++j)
      if (bx_[j] * bx_[j] + bv_[j] * bv_[j] > 1e-18f) return false;
    return true;
  }
  void reset();

 private:
  struct Vib {
    Def def;
    alignas(64) float x[2][kModes] = {}, v[2][kModes] = {};
    alignas(64) float c00[2][kModes] = {}, c01[2][kModes] = {}, c10[2][kModes] = {}, c11[2][kModes] = {};
    alignas(64) float exc[kModes] = {};
    float cG[kContacts][kContacts] = {};  // contact patches: height per unit force over one step
    double ratio = 1, ratioFrom = 1, ratioTo = 1, glideT = 1, glideDur = 0;
    float bend = 0, stretch = 0, stretchK = 0;  // (dT/T: a glide's way to its new tuning; the skin's stretch, Def::glide, its 1 ms memory)
    double dampRate = 0;
    float dampMul = 1;
    float extra[kModes] = {};  // (dampModes: each mode's added loss, 1/s)
    float couple = 1;
    // Tension modulation (Def::ea): each mode's w^2 at the present tuning, the tension's share now (dT/T).
    alignas(64) float tmW2[kModes] = {};
    float tm = 0;
    // Pluck.
    double pF = 0, pRise = 0, pHold = 0, pSlip = 0, pT = 1e9, pAngle = 0.6;
    bool pSmooth = false;  // (smoothRelease: the erfc release over pSlip, which is then 6 sigma)
    // A pluck of a ringing vibrator: the motion it had (stepped on its own beside the whole),
    // each mode's loss (the log of its amplitude's gain over the whole contact), the contact's
    // sample (-1: none) and its length.
    alignas(64) float rx[2][kModes] = {}, rv[2][kModes] = {}, rLn[kModes] = {};
    int rT = -1, rN = 0;
    // Mallet.
    bool mOn = false;
    double mMass = 0, mZ = 0, mV = 0, mK = 0, mAlpha = 1.5, mT = 0, mKl = 0;
    // Bow.
    bool bowOn = false, slipping = true;
    float bowV = 0, bowF = 0, bowVTo = 0, bowFTo = 0, bowK = 0.01f, bowSum = 0, bowNoise = 0;
    bool awake = false, modeMod = false;
    int quiet = 0;
    float oNow = 0, oPrev = 0;  // (keepEach: its radiated velocity sum, now and a sample ago)
    int nv = 16;  // the modes stepped: n rounded up to a vector
  };
  void coefs(Vib& v);  // the modes' step matrices at the present tuning and damping
  double fs_, dt_;
  Vib vib_[kMaxVib];
  int nVib_ = 0;
  // Body.
  int nb_ = 0;
  alignas(64) float bx_[kBody] = {}, bv_[kBody] = {}, b00_[kBody] = {}, b01_[kBody] = {}, b10_[kBody] = {},
                    b11_[kBody] = {}, bInvM_[kBody] = {}, bRad_[kBody] = {}, bSide_[kBody] = {};
  float bridgeA_ = 0;  // the bridge's acceleration (last sample)
  double kickF_ = 0, kickDur_ = 0, kickT_ = 1e9;
  float extF_ = 0;
  double prevOut_ = 0, prevSide_ = 0;
  WaveJoin joinY_, joinS_;  // (silence(): the wave of a vibrator stopped while it still hummed)
  float side_ = 0;
  bool keepEach_ = false;
  float eachY_[kMaxVib] = {};
  int ctl_ = 0;
  Rng rng_{99991};
  float urand() { return rng_.uniform(); }  // -1 .. 1
};

// Mode shapes for the usual vibrators (helpers for the patches).
// A string of length L fixed at both ends (bridge at x = 0): mode k (1-based) at x.
double stringShape(int k, double x, double L);
// A cantilever (clamped at 0, free at L): the k-th mode's shape at x (1-based
// k, normalised to +-2 at the tip), and its frequency ratio to the first.
double cantileverShape(int k, double x, double L);
double cantileverRatio(int k);

}  // namespace pajupilli
