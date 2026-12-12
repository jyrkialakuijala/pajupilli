// A wire brush in a hand, on a drum head (research/toms.md 4.5,
// research/jazz_drums.md 5.6). Not a force pulse: a small mechanism that
// meets the head where the head is.
//
//   - The hand moves a target: down and away again (a tap), down and into
//     the head (a slap, a press), or lying on the head and drawn along it
//     (a sweep).
//   - The handle (a mass) follows the hand through the grip (a spring).
//   - The fan: the wires, a soft spring with much friction, from the handle
//     to the wire ends.
//   - The wire ends, in groups (each a small mass), spread over the fan's
//     footprint and, by the fan's tilt, in height: they land one after
//     another, each on its own spot of the head through a stiff contact.
//   - Drawn along the head, each end rides the coating's grain: its height
//     under the end is a rough profile read at the speed it is drawn. Faster
//     is brighter and louder; pushed against the wires' lie it bites more
//     than pulled along it.
//
// What the head gets is the contact forces at the ends' places; force() is
// their sum (the wires themselves are heard too: the "tss").
#pragma once

#include <cstdint>
#include <vector>

#include "rng.h"
#include "surface.h"

namespace pajupilli {

struct BrushSpec {
  int tips = 24;              // groups of wire ends
  double handle = 0.020;      // kg
  double grip = 2000;         // N/m (a firm hand; 300: a loose one)
  double gripLoss = 1.0;      // share of critical
  double fan = 400;           // N/m, all wires together
  double fanLoss = 2.0;       // share of critical, against the handle
  // The fan's friction end by end (1: every end tied to the handle by it, the
  // brush lands as one soft thing) or on the fan as a whole (0: the ends
  // free to bounce each on its own, a scatter of small touches); and each
  // end's own small loss (share of critical, on its own spring).
  double together = 1.0, tipLoss = 0.0;
  // The wire ends feel only the surface's lowest `modes` modes (0: all; a
  // big cymbal's highest are not theirs to move, and are most of the cost).
  int modes = 0;
  double tipMass = 5e-5;      // kg a group (the ends of half a dozen wires)
  // A group on the film: the film gives under each end (what the head's
  // modes above their top would have given), N/m; its loss: the force
  // x (1 + this x the closing speed), s/m.
  double contact = 2e4;
  double contactLoss = 0.6;
  double length = 0.08, width = 0.04;  // the footprint: across the fan, along the wires (m)
  double grain = 0.18e-3;     // the coating's grain (m)
  double rough = 8e-6;        // its height, rms (m)
  double drag = 0.5;          // the press's own rise and fall on the grain (a share of it, rms)
  double bite = 0.5;          // rougher by this share pushed against the wires, smoother pulled along them
  // A cymbal's lathing: concentric grooves `groove` m apart, their ridges
  // `ridge` m high (0: none, a drum head). Each wire end rides them at its
  // own radius: drawn along a groove it feels only the grain; drawn across
  // the grooves it is lifted over a ridge every `groove` m (a buzz at the
  // radial speed over the pitch).
  double groove = 0, ridge = 0;
  // Drawn along, the ends' shares of each mode are found anew one end at a
  // time, each time the fan has moved this far (m; 0: every sample). (A
  // big plate's shapes are dear, and its modes to 7 kHz change little over
  // a tenth of a millimetre.)
  double reshape = 0;
};

class Brush {
 public:
  Brush(double fs, Surface& head, const BrushSpec& spec, uint32_t seed);
  // The fan's place on the head (its middle: x, y from the centre, m) and
  // which way the wires point (rad, from +x); moved there over the next
  // samples as the hand moves (a place held still: no sweep).
  void place(double x, double y, double angle);
  void jump(double x, double y, double angle);  // (lifted: there at once)
  // A stroke from the air: the hand comes down at `speed` (m/s) with the fan
  // tilted so its ends land over `spread` m of height; from the first touch
  // it goes `follow` m further, stays `dwell` s, and lifts.
  // share: how much of the fan gets to the head, 1 all of it .. 0.2 its tip
  // alone. A hand that slows as it arrives (not thrown through) brings only
  // the fan's tip down: fewer wire ends, on a smaller spot, and with follow
  // 0 they are off again at once: little of the brush lies on what it has
  // struck, so that rings on brighter and longer.
  void strike(double speed, double spread, double follow, double dwell, double share = 1);
  // The same as a flick of the wrist (the owner 2026-12-12: "when you hit the drum with a brush, you want the brush to naturally
  // rebound from the membrane about 2 cm up"; "it doesn't need to be hit hard but can be a bit of a whipping motion but still
  // gentle"): it does not stay on the head; the hand lets it go as soon as the fan has given, and it flies up as from a
  // bounce `rebound` m high (rising at sqrt(2 g h)).
  void flick(double speed, double spread, double follow, double rebound, double share = 1) {
    strike(speed, spread, follow, 0, share);
    rebound_ = rebound;
  }
  // Lying on the head with `load` N (0: lift). The ends ride the grain as
  // place() draws them along. share: how much of the fan lies on it (as
  // strike's; set when it comes down).
  void rest(double load, double share = 1);
  // The surface's own give under the wire ends, times this (a cymbal is
  // thicker, stiffer, towards its bell: the ends spring off it sooner).
  void stiffness(double k) { stiff_ = k; }
  double x() const { return x_; }
  double y() const { return y_; }
  double load() const { return mode_ == kRest ? load_ : 0; }
  // How much of a lying, drawn brush's press reaches the head (1: all of it): a sweep's wires ride the film's grain
  // and hiss themselves; less of that pressed into the head is less of the drum under the sweep. A stroke: all of it.
  void setRestHead(double x) { restHead_ = float(x); }
  // A lying, drawn brush's whole sound x `x` (1: as ever): its press on the head and the ends' own hiss alike (heard()); a
  // stroke as it is.
  void setRestSound(double x) { restSound_ = float(x); }
  // The angle (degrees) the lying brush makes with the head: its far ends hang lowest (0: the ends at random heights).
  void setLie(double deg) { lie_ = deg; }
  float heard() const { return mode_ == kRest ? restSound_ * force_ : force_; }  // (force() as the microphones get it)
  // While it lies and is drawn: the grain bites this much more (1: as ever). A slow brush's wires settle into the coating and drag harder on it
  // (dry friction falls with the speed), which leaning on it does not give: the weight also holds the head down.
  void setGrip(double x) { grip_ = float(x); }
  // A lying, drawn brush's wires on the film: the film's give under an end stiffer by `stiff` and the
  // coating's grain finer by `grain` (a share of BrushSpec's), so the swirl hisses higher; a stroke
  // keeps BrushSpec's (1, 1: alike).
  void setRestGrain(double stiff, double grain) { restStiff_ = stiff; restGrain_ = grain; }
  float restHead_ = 1, restSound_ = 1;
  double lie_ = 0, rebound_ = 0;  // (rebound_: a flick's height, m; 0: lifted by the hand)
  float grip_ = 1;
  double restStiff_ = 1, restGrain_ = 1;
  bool up() const { return mode_ == kUp; }
  bool touching() const { return touching_ > 0; }
  // One sample, before the head's step(): the ends against the head.
  void step();
  float force() const { return force_; }      // the ends' contact forces, summed (N)
  float scrape() const { return scrape_; }    // ... the part of it that is the grain (N)
  // The player's voice and which hand: the draws of each stroke (where the wire ends lie, how they hang) its own.
  void reseed(unsigned voice, unsigned hand) { rng_.reseed(streamSeed(Stream::kBrushLayout, voice, hand)); }

 private:
  void layout(double share = 1);  // the ends' own places in the footprint, new for each stroke
  void shapes(int i);     // end i's share of each mode where it is now
  double heightAt(int i) const;
  static constexpr int kBlock = 8;  // ends whose heights are found together (their rows then at hand for the pushes)
  void heights(const float* q, const float* v, int i0, int i1);  // zs_, vs_ [i0, i1): the ends' heights and speeds on the head
  Surface& head_;
  BrushSpec s_;
  double fs_, dt_;
  enum Mode { kUp, kDown, kFollow, kDwell, kLift, kRest } mode_ = kUp;
  // The hand: height and speed; the handle; the path.
  double zHand_ = 0, vHand_ = 0, zHandle_ = 0, vHandle_ = 0;
  double speed_ = 0, follow_ = 0, dwell_ = 0, load_ = 0, t_ = 0, zTouch_ = 0;
  double x_ = 0, y_ = 0, ang_ = 0, xTo_ = 0, yTo_ = 0, angTo_ = 0;
  struct Tip {
    double u = 0, w = 0;  // its place in the footprint (across, along; m)
    double h = 0;         // how far below the handle's line it hangs (m; the tilt)
    double z = 0, v = 0;  // its height and speed
    double travel = 0;    // how far it has been drawn over the grain (in grains)
    double px = 0, py = 0;  // where it was on the head a sample ago
    bool on = false;
  };
  std::vector<Tip> tip_;
  std::vector<float> phi_, full_;   // [tip][mode] (rows stride_ apart from phi0_, 64-byte aligned); one shape of all the surface's modes
  float* phi0_ = nullptr;
  int stride_ = 0;
  float* row(int i) { return phi0_ + size_t(i) * stride_; }
  const float* row(int i) const { return phi0_ + size_t(i) * stride_; }
  std::vector<float> tex_;   // the grain's profile
  std::vector<float> tex2_;  // the drag's grain (every seventh of a profile of its own)
  std::vector<float> zs_, vs_;  // [tip]
  int n_, next_ = 0, touching_ = 0, active_ = 0;
  double stiff_ = 1, drawn_ = 0;
  float force_ = 0, scrape_ = 0;
  Rng rng_;
};

}  // namespace pajupilli
