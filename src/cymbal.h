// The cymbals of a jazz kit (research/cymbal_plan.md steps 2, 3, 5;
// research/cymbals_built.md): -inst ride-cymbal (a 22" thin jazz ride),
// ride-cymbal-2 (a 20" drier, heavier ride), crash-cymbal (16" thin),
// crash-cymbal-2 (18" thin), splash-cymbal (10"), china-cymbal (18").
//
//   - The plate (plate.h): a thin bronze plate with a free edge, as its modes
//     to 16 kHz (a 22" ride: ~1500), the dome lifting the stretching modes,
//     each pair of a hammered cymbal a little apart. One plate lives through
//     the whole song: strokes pile up in modes that ring for seconds (the
//     ride's wash), and each stroke meets the plate where it is.
//   - The whole cymbal also moves as a body on its stand: up and down on the
//     felt, and rocking on the tilter (~1.5 Hz). That is the give behind the
//     stick, not a sound.
//   - The bell: the plate here is uniform; the cup in the middle, thick and
//     stiff, rings as its own few modes (a clear, pitched tone), driven by
//     what strikes inside its rim.
//   - What touches it:
//       * a stick: its tip (12 g behind the blow) or its shoulder (30 g, on
//         the edge), a hard Hertz contact solved against the plate's own give
//         each sample (as the hi-hat's); the stick's own three bending modes
//         ring a moment (the "wood" in the ping);
//       * a brush (brush.h): the hand, grip, fan and wire ends on the plate;
//       * the hand: choking, a loss on the modes that move at the edge.
//   - The sound: two microphones over the cymbal, every mode by its shape
//     (a Rayleigh sum over the plate; below the coincidence pitch only its
//     edge sounds).
//
// The plate's nonlinearity (cymbal_plan.md step 4): by default (PJ_CYM_NL=1, on since
// 2026-12-05, heard: "made sounds more interesting") von Karman's stretching over the modes
// under 1.5 kHz and the cascade above them (PlateSpec::nlCore). PJ_CYM_NL=0: a hard stroke on
// the crashes, splash and china has its cascade in a simple form (PlateSpec::bloomRate): the
// low modes drained, a part of it a short burst in the highs.
#pragma once

#include <cstdint>
#include <cmath>
#include <cstdio>
#include <memory>
#include <vector>

#include "brush.h"
#include "performer.h"
#include "rng.h"
#include "plate.h"
#include "tube.h"

namespace pajupilli {

bool cymbal(const Instrument& inst);

struct CymbalSpec {
  PlateSpec plate;
  BrushSpec brush;
  bool ride = true;            // played with the tip on the bow (a ride), or the shoulder on the edge (a crash)
  double bowAt = 0.62;         // the ride's bow, as a share of the radius
  // The bell: its rim (m), its modes (Hz, T60 s), how much of a stroke inside
  // it goes into them (their mass, kg) and how loud they are heard.
  double bellR = 0.065;
  int bellN = 6;
  double bellF[6] = {820, 1255, 1730, 2205, 2790, 3440};
  double bellT60[6] = {4.5, 4.0, 3.5, 3.0, 2.5, 2.0};
  double bellMass = 0.15, bellGain = 1.0;
  // The body on the stand.
  double seatK = 2e4, seatLoss = 0.3;   // N/m; share of critical
  double tiltK = 5, tiltLoss = 0.05;    // N m/rad
  // The hand on the edge: the loss (1/s, for a mode of middling edge motion)
  // when fully choked.
  double choke = 300;
  // The brush lying on the plate (a swirl): its wires' rub, a loss (1/s,
  // for a mode of middling motion on the circle where it lies) per N it is
  // pressed with: a light touch lets the cymbal ring, a heavy one chokes it.
  double press = 2;
  // The plate's thickness from the bell to the edge, as 1 + taper (1 - 2 r/R)
  // of its mean: under the wire ends it is stiffer towards the bell (the
  // plate's give at a point ~ 1/h^2), so they spring off sooner (brighter),
  // and softer at the edge (they sink in and stay: washier).
  double taper = 0.5;
  // The stick's own ring (its bending modes, damped by the hand), by how
  // much of the blow (a share of the plate's own sound).
  double wood = 0.03;
  double micX = 0.25, micZ = 0.5;
  double gain = 1;
  // Each mode's loss times a factor by its pitch (log-interpolated between
  // these points), fitted to measured band decays.
  int nFix = 0;
  double fixF[8] = {}, fixMul[8] = {};
  // The blow's own sound (Cymbal::sample, research/cymbals_built.md 6): the plate pushed down
  // under the stick, heard as a monopole from the strike point, x click (0: none, as before
  // 2026-12-04).
  double click = 0;
};
// The six: 0 ride 22", 1 ride 20", 2 crash 16", 3 crash 18", 4 splash 10", 5 china 18",
// plus orchestral (OrchestraReview Percussion #6): 6 tam-tam 36", 7 suspended-cymbal 18", 8 clash-cymbals 18" (the left hand's), 9 the
// right hand's, a plate of its own.
CymbalSpec cymbalSpec(int which);
// The orchestra's pair of cymbals (the owner, 2026-12-25: 46 cm for a small orchestra, 51 cm for a symphony orchestra, struck with the
// most weight in the biggest): 0 the 46 cm pair; 1 the 51 cm; to 2, the same with ever more of the plates' weight in the clash. Set
// for the piece before its players are built (-play), by how many different orchestral instruments it has: 4 or fewer 0, 5 .. 12
// from 1 to 2. PJ_CLASH_SIZE: one size for every piece; 1.5 where no piece says.
double& clashSize();
double clashSizeFor(int kinds);

class Cymbal {
 public:
  // What the brush touches: the plate as it is, its pushes kept apart (the
  // cymbal hands them on, scaled: the brushed level).
  struct Feel : public Surface {
    explicit Feel(Plate& p) : p_(p), f((p.modes() + 15) / 16 * 16, 0.0f) {}
    int modes() const override { return p_.modes(); }
    double radius() const override { return p_.radius(); }
    void shape(double r, double theta, float* phi) const override { p_.shape(r, theta, phi); }
    const float* q() const override { return p_.q(); }
    const float* v() const override { return p_.v(); }
    float* force() override { dirty = true; return f.data(); }
    Plate& p_;
    std::vector<float> f;
    bool dirty = false;
  };
  Cymbal(double fs, const CymbalSpec& spec, uint32_t seed);
  ~Cymbal() { if (trace_) std::fclose(trace_); }
  Cymbal(const Cymbal&) = delete;
  Cymbal& operator=(const Cymbal&) = delete;
  // A stick: the tip (or the shoulder) at `speed` m/s, r from the centre (m), theta.
  void stick(double speed, double r, double theta, bool shoulder);
  // A soft yarn/fleece mallet or bronze clash impact: custom mass (kg) and Hertz stiffness (N/m^1.5).
  void mallet(double speed, double r, double theta, double mass, double K);
  Brush& brush() { return *brush_; }
  Plate& plate() { return plate_; }
  // The hand on the edge: 0 off .. 1 a full grip.
  void choke(double amount) { choke_ = amount; if (amount > 0) wake(); }
  // Where the brush lies now, from the centre (m).
  double brushRadius() const { return std::hypot(brush_->x(), brush_->y()); }
  float sample();
  // The cymbal's rock on its tilter now (rad, about x and y): how its narrow high lobes are aimed.
  double tilt(int k) const { return k ? ay_ : ax_; }
  // The plate's modes dealt into kGroups groups in turn (mode k to k mod kGroups: each group the
  // whole range, its shine too), each group's share of sample()'s plate sound (keepGroups(true)
  // first; the bell's and the stick's are in none).
  static constexpr int kGroups = 8;
  void keepGroups(bool on) { keepGroups_ = on; }
  float group(int j) const { return group_[j]; }
  float side() const { return side_; }
  void reset();
  bool asleep() const { return asleep_; }
  void wake() { asleep_ = false; quiet_ = 0; }
  const CymbalSpec& spec() const { return s_; }

 private:
  CymbalSpec s_;
  double fs_, dt_;
  FILE* trace_ = nullptr;  // PJ_CYM_TRACE: the brush's force, float32 per sample
  Plate plate_;
  std::unique_ptr<Feel> feel_;
  std::unique_ptr<Brush> brush_;
  float brushGain_ = 1, swirlGain_ = 1;
  // The body: height and two tilts.
  double z_ = 0, vz_ = 0, ax_ = 0, wx_ = 0, ay_ = 0, wy_ = 0;
  // The stick.
  bool stickOn_ = false;
  double sz_ = 0, sv_ = 0, sm_ = 0.012, sK_ = 1e9, sG_ = 0, sx_ = 0, sy_ = 0, sBell_ = 0;
  int sAge_ = 0;
  std::vector<float> sPhi_;
  // The bell's and the stick's own modes: complex amplitudes, turns.
  float bRe_[6] = {}, bIm_[6] = {}, bPr_[6] = {}, bPi_[6] = {}, bW_[6] = {};
  float wRe_[3] = {}, wIm_[3] = {}, wPr_[3] = {}, wPi_[3] = {}, woodW_[3] = {1, 1, 1};
  // The blow's own sound: each microphone's delay line (N to Pa, its delay in samples), the
  // round the edge high-pass and the three sections of the microphones' rule below coincidence.
  static constexpr int kClickLen = 64;
  float clickBuf_[2][kClickLen] = {}, clickK_[2] = {}, clickDelay_[2] = {};
  float clickHp_[2] = {}, clickIn_[2] = {}, clickA_ = 1;
  float clickB0_[3] = {}, clickB1_[3] = {}, clickA1_[3] = {}, clickZ_[2][3] = {};
  int clickPos_ = 0;
  float clickSound(int mic, float x);
  // The choke.
  std::vector<float> edge_;
  double choke_ = 0, mid_ = 1;
  // The brush's press: each mode's share where it lies, the loss, and when
  // they were last found; the plate's stiffness under the ends at the bow.
  std::vector<float> press_;
  float pressRate_ = 0;
  int pressAge_ = 0;
  double bowStiff_ = 1;
  void brushFeel();
  // The microphones.
  std::vector<float> mic_[2];
  float prev_[2] = {}, bPrev_ = 0, side_ = 0;
  bool keepGroups_ = false;
  std::vector<float> micMono_;  // (the two microphones' mean weight, for the groups)
  float group_[kGroups] = {}, gPrev_[kGroups] = {};
  bool asleep_ = true;
  int quiet_ = 0, resets_ = 0;
  double lastSpeed_ = 0, lastR_ = 0;  // (the last stroke's, m/s and m: said with a reset)
};

class CymbalModel : public Tube {
 public:
  explicit CymbalModel(const Instrument& inst);
  Cymbal& cymbal() { return cym_; }
  // The other cymbal of a pair (the clash cymbals: one in each hand, each its own plate and simulation), or nullptr.
  Cymbal* other() { return other_.get(); }
  int which() const { return which_; }
  double testResponse() const override { return last_; }
  const float* takeSide(int n) override {
    sideOut_.assign(n, 0.0f);
    const int have = int(side_.size()), m = std::min(n, have);
    std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
    side_.clear();
    return sideOut_.data();
  }
  void resetAir() override;
  // The plate's groups as parts at their places round it, each with its own lobe (a plate's modes
  // throw their sound out unevenly, each group its own way); the bell, the stick and the rest at
  // the middle: the last part. The room then gives every path its own mix of them: the shine
  // spreads into the room, not from one point.
  int parts() const override { return partPlace_.empty() ? Tube::parts() : int(partPlace_.size()) / 3; }
  const float* partPlaces() const override { return partPlace_.empty() ? Tube::partPlaces() : partPlace_.data(); }
  const float* partLobes() const override { return partLobe_.empty() ? Tube::partLobes() : partLobe_.data(); }
  const float* takePart(int n, int j) override;
  const float* sway(int* np) const override { *np = int(part_.size()) - 1; return part_.empty() ? nullptr : aimW_; }

 private:
  std::vector<float> partPlace_, partLobe_, partOut_;
  std::vector<std::vector<float>> part_;
  // (each plate's groups and then its middle: kPer parts a plate)
  static constexpr int kPer = Cymbal::kGroups + 1;
  float gShelf_[2 * kPer] = {};
  // (the brush lying on the plate: the groups' highs dealt towards its side, sample())
  float aimW_[2 * kPer], aimTo_[2 * kPer];
  int aimAge_ = 0;
  float shelfM_ = 0, shelfS_ = 0;  // (the highs' shelf)
  float shelfO_ = 0;               // (... of the pair's other plate alone)
 public:
  void process(float* out, int n) override;
 private:
  void controlStep() override {}
  float sample() override;
  int which_;
  Cymbal cym_;
  std::unique_ptr<Cymbal> other_;
  float last_ = 0;
  std::vector<float> side_, sideOut_;
};

// The drummer's hand at a cymbal. Keys (General MIDI's; a brush stroke is
// the same key 24 higher, as the kit sends the Brush kit's cymbals):
//   51, 59  the ride's bow with the tip (an accent, a velocity 15 or more over the median of
//           the ride's last 16 strokes on any key, from the fifth on: the shoulder a little
//           further out. So a stroke alone is the tip's, and what is measured by single strokes too); the place drifts over the bow by
//           phrases (research/stroke_placement.md 7.2): held for a while,
//           then moved, two times in three to the other side;
//   53      the bell with the tip;
//   49, 57, 55, 52  a crash: the shoulder on the edge (soft, velocity < 48:
//           the tip near the edge, a swell's stroke);
//   other keys: the tip, from the edge (low) to the bell (high).
// With a brush: a tap that lands and is drawn on a little (a crash: a
// sweep across the edge), quiet, no ping.
//   84      the brush swirled on the cymbal for as long as the key is held
//           (velocity: how hard it is pressed, light): the fan lies on the
//           plate and is drawn round in long loops along the lathing, a
//           turn every two beats, the loops' middle wandering between the
//           edge (lower, washier) and towards the bell (higher, glassier),
//           the press easing and leaning on the beat. A stroke while it is
//           held takes the hand for a moment, and it swirls on after.
//           (-play sends it of its own accord with the brushes: drumkit.h.)
// The suspended cymbal: 58 or 83 held, a roll of two yarn mallets; the pressure swells it, and after the key is let
// go chokes only once it has been down and comes up again.
// The choke: the breath (channel pressure, pad pressure) is the hand
// grabbing the edge. Note-offs do nothing (GM's drum keys), unless
// PJ_CYM_NOTEOFF=1 (then a note-off chokes, as an e-kit's cymbal pad does).
class CymbalPlayer : public Performer {
 public:
  explicit CymbalPlayer(CymbalModel& m);
  void noteOn(int midi, int velocity) override;
  void noteOff(int midi) override;
  void render(float* out, int n) override;
  void setHold(bool h) override { hold_ = h; }
  void seed(unsigned s) override { rng_.reseed(streamSeed(Stream::kCymbalPlayer, s)); }
  static double stickSpeed(int velocity, double dynamics);  // m/s
  // The next stroke is one of a written-out roll (midifile.cc, PJ_CYM_ROLLS): a yarn mallet's, the two in turn, not a stick's.
  void rollNext() { rollStroke_ = true; }

 private:
  double ur();
  double bowPlace();   // the ride's bow, drifting by phrases (share of the radius)
  double angle();      // the side facing the drummer, wandering (rad)
  double lean(int velocity);  // how much a brush stroke is leaned on, 0 .. 1
  void swirl(double dt);       // the brush swirled, one block
  void rollStep(double dt);    // suspended cymbal yarn-mallet roll & clash glancing hits
  CymbalModel& m_;
  // The swirl: held, how hard (N), where in its turn, the loop's middle
  // (share of the radius) and where it is going, turns left there, the
  // middle's angle; a stroke's pause (s).
  bool swirl_ = false, swirling_ = false;
  double swLoad_ = 0, swPhase_ = 0, swR_ = 0.6, swRTo_ = 0.6, swTh_ = 0, swPause_ = 0;
  int swHold_ = 0, swSide_ = 1;
  // One turn's own way (PJ_CYM_SWIRLVARY: how much, 0: all alike): how long its arc is and how
  // wide across the grooves, its weight, how much the hand hurries through one part of it and
  // where, the fan's slant; where round the plate the arc's middle is going. What the hand aims
  // for this turn, and where it is on the way.
  struct Turn { double arc = 1, wid = 1, load = 1, pull = 0, at = 0, slant = 0; };
  Turn swAim_, swNow_;
  double swThTo_ = 0, swThHome_ = 0;
  int swTurn_ = 0;
  Rng rng_{streamSeed(Stream::kCymbalPlayer, 0)};
  // The drift: where the hand is, where it goes, strokes left at this place.
  double bow_ = 0, bowTo_ = 0, home_ = 0, wander_ = 0, thWander_ = 0;
  int held_ = 0, side_ = 1;
  double choked_ = 0, noteChoke_ = 0;
  int velHist_[16] = {}, velN_ = 0;
  // Orchestral suspended-cymbal yarn-mallet roll (key 58 / 83) and clash-cymbal glancing hits.
  bool rolling_ = false, swelled_ = false;  // (swelled_: the pressure is still the last roll's swell)
  int rollVel_ = 80, rollHand_ = 0;
  double rollNext_ = 0, rollTh_ = 0.6;
  bool rollStroke_ = false;
  struct PendingHit { double left, speed, r, th, mass, K; Cymbal* on; };
  std::vector<PendingHit> pending_;
};

}  // namespace pajupilli
