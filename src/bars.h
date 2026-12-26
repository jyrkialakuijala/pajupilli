// Struck bars, tubes and teeth: the chromatic percussion (General MIDI 9 ..
// 15) on one engine. An instrument here is a row of sounding pieces, one per
// key, each with its own modes, what strikes it, and (some) a resonator and
// a damper; the designs say what each is:
//
//   celesta        steel plates on felt, a tuned wooden box under each, felt
//                  hammers, dampers and a pedal (research/celesta.md);
//   glockenspiel   thick steel bars, bare, hard mallets: every overtone of
//                  the free bar rings on (1 : 2.76 : 5.40 : 8.93);
//   marimba        rosewood bars carved thin in the middle so that the
//                  second mode sounds two octaves over the first, a tuned
//                  tube under each, yarn mallets;
//   xylophone      rosewood bars carved for a twelfth (1 : 3), hard mallets,
//                  short tubes: a bright clack and a short note;
//   tubular-bells  three kinds of bell on one keyboard (research/tubular_bells.md):
//                  church bells below C4, brass tubes C4 .. G5 (hung by one end,
//                  struck on its cap with a two-faced hammer, rawhide or wood:
//                  no mode sounds at the pitch heard, the 4th, 5th and 6th lie
//                  near 2 : 3 : 4 and the ear supplies the note an octave under
//                  the 4th), carillon bells above G5;
//   music-box      a steel comb's teeth, clamped at one end (1 : 6.27 :
//                  17.5), not struck but plucked: a pin bends the tooth and
//                  lets it go; the box it is screwed to is what sounds.
//
// (research/chromatic_percussion.md; the vibraphone is src/modalinst.cc's.)
//
// Per key, in the engine: up to nine modes, each with its share under the
// mallet (and how that share changes as the mallet lands a little
// elsewhere, stroke by stroke), its loss, its share under the damper, its
// push on the resonator's air and its sound at the microphones; the
// resonator's one air mode; the mallet, a mass on a felt, yarn or hard
// contact, its force found against the piece's own give (it meets the piece
// where it is: a second blow on a ringing bar may add to its swing or take
// it away); or a pluck.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

#include "wavejoin.h"
#include "rng.h"

namespace pajupilli {

struct BarKey {
  static constexpr int kModes = 28;
  double f1 = 440;             // the pitch (Hz): the first mode's, or what the ratios are against
  int modes = 0;
  double ratio[kModes] = {};   // each mode's frequency / f1
  double hit[kModes] = {};     // its share under the mallet (mass-normalised, 1/sqrt(kg))
  double hitVary[kModes] = {}; // ... and what is added x a number in -1 .. 1, new for each stroke
  double loss[kModes] = {};    // its own loss (1/s)
  double damp[kModes] = {};    // the damper's on it, resting (1/s)
  // A mallet landing on it still ringing (as the grand's hammer, src/piano.cc restrikeLn_): the log
  // of what is left of each mode's swing, by how far the mode moves where it lands (0: nothing taken).
  double restrikeLn[kModes] = {};
  double couple[kModes] = {};  // its push on the resonator's air and the air's on it (1/s^2)
  double rad[kModes] = {};     // its sound at a microphone, Pa per unit acceleration
  bool resonator = false;
  double resF = 440, resLoss = 30, resRad = 0;  // the air: Hz, 1/s, Pa per unit acceleration
  double mallet = 0.02, K = 1e8, p = 1.5, hyst = 0;  // kg; N/m^p; more force pressing than parting (s/m)
  bool pluck = false;          // not struck: bent by `K` N per m/s of the key's speed, and let go
  double x = 0;                // where it stands, m from the middle (the bass to the left)
  // A doublet (a tube or a bell not quite round): mode m and pair[m] are one mode's two
  // directions; a stroke at angle th shares the mode's `hit` between them as cos th and sin th,
  // th = theta0 + thetaVary x a number in -1 .. 1, new for each stroke. -1: no partner.
  int pair[kModes];
  double theta0 = 0, thetaVary = 0;
  // (A bell's doublet: its mode's order round the bell, m nodal meridians; a stroke at th shares it as
  // cos m th and sin m th. 1: a tube's or a bar's bending, as before.)
  int order[kModes];
  // A second face of the mallet (the tubes' wood, the bells' iron): its mass, K, p and hyst
  // (mallet2 0: none). knock[face]: how much of the blow goes into the design's knock.
  double mallet2 = 0, K2 = 0, p2 = 1.5, hyst2 = 0;
  double knock[2] = {1, 1};
  // The damper's felt on a tube (the tubular bells, research/tubular_bells.md 6, 11 item 6): each
  // mode's mean square displacement over the felt's strip (mass-normalised, 1/kg; 0: the old law),
  // its signed displacement at the strip's middle (as `hit`, the top's sign), and which direction of
  // its doublet it is (0 the first, 1 the second, 2 neither: the longitudinal mode).
  double feltPhi2[kModes] = {};
  double feltPhi[kModes] = {};
  int dir[kModes];
  // The tube's swing on its cord and its twist about it (research/tubular_bells.md 5, 11 item 7):
  // the slow pendulum (rad/s, 1/s), its velocity per N s of the blow at the top, and the middle's
  // (the centre of mass's) displacement per unit of it; how much of that is towards the listener.
  // The twist: rad/s, 1/s; the blow's tangential share per m of the hammer's miss (1/m, the friction
  // capping it at twistCap), and the twist's speed per N s of tangential blow at the rim (1/(kg m)).
  bool swing = false;
  double swW = 0, swA = 0, swGamma = 0, swCm = 0, swToward = 0;
  double twW = 0, twA = 0, twShare = 0, twCap = 0, twGain = 0;
  BarKey() { for (int& q : pair) q = -1; for (int& q : dir) q = 2; for (int& q : order) q = 1; }
};

// The charleo plays (a Guatemalan or Mexican marimba's buzz: set by the piece's reading, src/midifile.cc; PJ_CHARLEO).
bool& charleoPlays();

struct BarDesign {
  static constexpr int kMaxKeys = 80;
  const char* name = "celesta";
  int keys = 0, lowMidi = 48;
  BarKey key[kMaxKeys];
  bool dampers = false;        // a damper on each key, lifted by the key and by the pedal
  double damperTime = 0.03;    // ... coming to rest over this (s)
  // What the blows do to the case or frame: up to four short resonances
  // (Hz, s to -60 dB, strength), driven by the mallets' force.
  double knockF[4] = {}, knockT[4] = {}, knockG[4] = {};
  double micDist = 1.0, micApart = 0.6;
  double speedLo = 0.4, speedHi = 3.0;  // the mallet's speed at the softest and the hardest key (m/s)
  double speedPow = 1.5;                // ... velocity curve's power
  // Velocity-dependent contact stiffness on face 0 (1, 1: fixed): a rawhide, phenolic or felt head
  // compresses stiffer on a harder blow, scaling K across velStiffLo .. velStiffHi by v^velStiffPow.
  double velStiffLo = 1.0, velStiffHi = 1.0, velStiffPow = 1.5;
  // A wound mallet's material by the stroke: a soft one lands on the yarn alone, a hard one goes
  // through it to the core; how much (0: one mallet for every stroke; see Bars::strike).
  double velHard = 0;
  // The felt's own sound as it comes down on a ringing tube (0: none): the bar's push into the tube
  // (N s, a soft half-sine of feltPulseT s) and the rubbing of its fibres on the moving tube (N rms
  // of a fluctuating friction force at the full press). The swing's and twist's damping by the felt
  // pressed on (1/s at the full press).
  double feltPush = 0, feltPulseT = 0.008, feltRub = 0, feltHold = 0;
  double swingMiss = 0;  // (the hammer's miss of a tube's axis, at most (m): the twist's start)
};

BarDesign celestaDesign();
BarDesign glockenspielDesign();
BarDesign marimbaDesign();
BarDesign xylophoneDesign();
BarDesign tubularBellsDesign();
BarDesign musicBoxDesign();
// By the instrument's name; false if it is none of these.
bool barDesignFor(const char* name, BarDesign* d);
// Shared immutable cached design by name (invalidated automatically when knobs or concert pitch change).
std::shared_ptr<const BarDesign> barDesignShared(const char* name);

class Bars {
 public:
  static constexpr int kMaxKeys = BarDesign::kMaxKeys, kModes = BarKey::kModes;
  Bars(double fs, const BarDesign& design);
  Bars(double fs, std::shared_ptr<const BarDesign> design);
  int keys() const { return n_; }
  int lowMidi() const { return d_.lowMidi; }
  const BarDesign& design() const { return d_; }
  // Per-voice RNG seed (0 keeps legacy seeds 2024/2025 for reference parity; s > 0 uses streamSeed).
  void seed(unsigned s);
  // Key 0 .. keys() - 1. The mallet arrives at `speed` (m/s), with its face 0 or 1 (BarKey's
  // mallet2: the second face, where the key has one).
  void strike(int key, double speed, int face = 0, double hardness = 1);
  // The key's tuning, cents from its design (its modes all moved alike); its coefficients anew.
  void retune(int key, double cents);
  double cents(int key) const { return key_[key].cents; }
  bool ringing(int key) const { return key_[key].active; }
  // How fast the bar swings in its first four modes (the picture's: src/strucktile.h).
  float swing(int key) const {
    const Key& k = key_[key];
    float e = 0;
    for (int m = 0; k.active && m < std::min(k.nm, 4); ++m) e += k.v[m] * k.v[m] + k.w2[m] * k.q[m] * k.q[m];
    return std::sqrt(e);
  }
  void damper(int key, bool down) { damper(key, down ? 1.0f : 0.0f); }
  // ... laid on only partly (0 lifted .. 1 fully down): a half pedal, a slower dying out.
  void damper(int key, float depth);
  float damperDepth(int key) const { return key_[key].damperWant; }
  float sample();              // the two microphones' mean
  float side() const { return side_; }
  // Bells kept apart (BarsModel::placeBells): key k's sound also summed into seat seat[k] (-1: none) of kSeats.
  static constexpr int kSeats = 12;
  void keepSeats(const signed char* seat) { seats_ = true; std::copy(seat, seat + n_, seatOf_); }
  float seat(int j) const { return seatY_[j]; }
  void reset();
  bool asleep() const { return nActive_ == 0 && !knockOn_; }
  double frequency(int key) const { return d_.key[key].f1; }

 private:
  struct Key {
    int nm = 0;
    float q[kModes + 1] = {}, v[kModes + 1] = {};
    float w2[kModes + 1] = {}, alpha[kModes + 1] = {};
    float a11[kModes + 1], a12[kModes + 1], a21[kModes + 1], a22[kModes + 1];
    float hit[kModes] = {}, damp[kModes] = {}, couple[kModes] = {}, rad[kModes + 1] = {};
    float gainL = 1, gainR = 1;
    float G = 0;
    double hz = 0, hv = 0;
    bool hammerOn = false;
    float dPrev = 0;
    float engage = 0;
    float damperWant = 0;  // where the damper is going: 0 lifted .. 1 resting fully
    bool active = false;
    int quiet = 0, tick = 0;
    float mMass = 0.02f, mK = 1e8f, mP = 1.5f, mHyst = 0, knockGain = 1;  // the face striking now
    double cents = 0;
    // The felt's touch: time since it met the ringing tube (s; < 0 none) and how hard; the felt's
    // press across the row in the doublet's frame (its first direction, its second).
    double touchT = -1, touchJ = 0;
    float nA = 1, nB = 0, rub = 0;
    bool felt = false;  // (the felt's own sound reaches this key: a tube)
    // The swing (a tube's): the pendulum and the twist, each a damped oscillator (position,
    // velocity; its step's coefficients), this stroke's tangential share, the sample it was last
    // stepped at (asleep it goes on: caught up at the next stroke), the dipole's gains toward the
    // listener and their slopes, and the sound's way to the microphones (a short line, read
    // between its samples as the tube comes nearer or goes away).
    double sx = 0, sv = 0, tq = 0, tv = 0, twNow = 0;
    double s11 = 1, s12 = 0, s21 = 0, s22 = 1, t11 = 1, t12 = 0, t21 = 0, t22 = 1;
    long long at = 0;
    float radD[3][kModes] = {};  // (rad by the doublet's direction: the first, the second, neither)
    float cRim = 1;        // the charleo's rim for this key's tube (Bars::Bars)
    float mx = 0, mv = 0;  // the charleo's membrane (Bars::charleo_): its displacement (the air mode's units), velocity
    float gA = 1, gB = 1, dgA = 0, dgB = 0;
    float line[8] = {};
    int linePos = 0;
  };
  void coefs(Key& k, const BarKey& b);
  void swingCoefs(Key& k, const BarKey& b);
  void catchUp(Key& k, const BarKey& b);
  void resetKey(int idx);
  std::shared_ptr<const BarDesign> dPtr_;
  const BarDesign& d_;
  double fs_, dt_;
  int n_ = 0;
  Key key_[kMaxKeys];
  int active_[kMaxKeys], nActive_ = 0;
  float prevL_ = 0, prevR_ = 0, side_ = 0;
  WaveJoin joinL_, joinR_;  // (strike(): the wave of a piece whose ring the mallet takes part of)
  void ringTaken(int key, float deltaY, bool join = true);
  bool seats_ = false;
  signed char seatOf_[kMaxKeys] = {};
  float seatSum_[kSeats] = {}, seatPrev_[kSeats] = {}, seatY_[kSeats] = {};
  struct Case { float x = 0, v = 0, a11, a12, a21, a22, gain; };
  std::vector<Case> case_;
  float knockIn_ = 0;
  bool knockOn_ = false;
  unsigned seed_ = 0;
  Rng rng_{2024};
  Rng feltRng_{2025};  // (the felt's rubbing; the swing's misses: rng_'s strokes stay as they were)
  long long clk_ = 0;  // (samples rendered)
  // The charleo (a marimba's buzzing membrane at each resonator's foot: Bars::Bars, PJ_CHARLEO): on, the air
  // mode's swing that brings the membrane to the hole's rim, the membrane's hardening, its damping, its share of the
  // sound and its tuning over the tube.
  bool charleo_ = false;
  float cRim_ = 1, cHard_ = 0.5f, cZeta_ = 0.08f, cOut_ = 0.11f, cTune_ = 1.35f;
  bool charleoPeak_ = false;
  float charleoPk_ = 0;
  long long charleoTk_ = 0;
};

}  // namespace pajupilli
