// The vibrato wheel (VibratoWheel.md): one oscillator for whatever wavers by a player's or a
// circuit's hand. A point turning on a rim gives the wave; an odometer beside it, the turns made
// and never wrapped, says how far the wheel is from a beat or from another wheel and how many
// cycles a note's vibrato has run.
//   - The body: how steadily it is turned (the speed's and the depth's wander).
//   - The bloom: one note's coming in: drawn by the wheel at each attack, as the players'
//     shared vibrato always did, or given from outside (a plan made ahead).
//   - The sync: the speed, never the angle, drawn towards a target's odometer: the song's
//     beat times so many turns, another wheel, a group's middle. Free unless asked.
//   - The cam: the wave's shape, read off the angle: its mean over a turn zero before a centre
//     is added, the turn's length the wheel's alone (the project's rule for waveforms).
// The wheel has no units: cents and decibels are its user's. Free, with its own bloom, it is
// the former Vibrato of performer.h number for number (tools/vibwheeltest.cc keeps that law's
// copy and compares).
// A circuit's and a motor's wheels are the same one with another body (WheelBody::circuit, motor),
// steered at the control rate and rolled by their user (steer, roll).
// Not here yet: the board the band reads (to come with its first reader).
#pragma once

#include <cmath>
#include <cstdint>

#include "rng.h"
#include "songclock.h"

namespace pajupilli {

// How steadily the wheel is turned. The default is a person: the speed wandering 15 % within
// a few pulses, the depth 20 % more slowly, each a noise through two low-passes; a harder
// support a little faster.
struct WheelBody {
  double rateWander = 0.15;   // the speed's wander (x a noise of unit deviation)
  double rateTau;             // s, each of its two low-passes (PJ_VIBRATETAU, 0.15)
  double depthWander = 0.20;  // the depth's
  double depthTau = 0.6;      // s
  double supportRate = 0.06;  // the speed's gain from the support at 1 against 0
  double inertia = 0;         // s: the speed follows the wanted one this slowly (0: at once)
  int stages = 2;             // the speed's noise through two low-passes, or a motor's one
  WheelBody();
  // Someone keeping a vibrato to a beat or to a partner has given up some freedom to do it:
  // a third of the speed's wander. (With all of it a light pull does not hold: VibratoWheel.md 3.)
  static WheelBody keepingTime();
  // A synth voice's oscillator (two integrators in a loop, their leakage and temperature): the
  // speed 10 % and the depth 20 %, both over 0.6 s; no breath behind it.
  static WheelBody circuit();
  // A motor (an echo machine's): the speed's wander alone, one low-pass of wanderSec, and inertia.
  static WheelBody motor(double wander, double wanderSec, double inertia);
};

// One note's coming in.
struct WheelBloom {
  double from = 0.3;       // s into the note: nothing before it
  double rise = 0.4;       // s to come in (a smoothstep ...
  double curve = 1;        // ... to this power)
  double startRate = 1;    // the speed at the beginning, x its own (1: steady from the start)
  double quickenS = 0.6;   // s to reach its own speed
  bool byRatio = true;     // the quickening by ratio (Trills.md 3); false: along a smoothstep, as the wheel's own draw

  // A person's chance round a delay and a rise: each within 30 %, the curve's power 0.66 .. 1.5,
  // most notes at their rate from the start, one in ten slower (55-80 %) and reaching it over
  // 1.5 x the rise. The wheel's own draw at each attack (0.3 s, 0.4 s), and a synth note's (0.35 s,
  // 0.6 s). planned: the delay is a plan's (the director's cue), so its chance is a hand's timing,
  // 0.09 s at most either way, not a share of a long wait.
  void draw(Rng& rng, double from0 = 0.3, double rise0 = 0.4, bool planned = false);
  double envAt(double sinceOn) const;    // how far in: 0 .. 1
  double quickAt(double sinceOn) const;  // the speed's share now
  // A plan's delay as a player is to hear it: itself, or 0 (none given: the player's own) where
  // it gives none or PJ_VIB_CUEDELAY is 0 (each player's own onset, as before 2026-12-01).
  static double heard(double plannedDelay);
};

// What draws the wheel. err = target + offset - odometer, wrapped to half a turn either way;
// the speed x (1 + lean + pull sin(2 pi err) / 2 pi); the lean grows by learn x the same sine
// x the wheel's own rate (not its speed of the moment: two wheels drawn to each other then keep
// their shared speed), within learnMax. A pull that is set comes in over `ease`, so a wheel a
// quarter turn off does not change its speed at a stroke. Nothing drawing it (pull and learn
// 0; the target need not be given any more): what drew it eases out over `forget`.
struct WheelSync {
  double offset = 0;       // turns: where on the turn the target's whole numbers fall
  double pull = 0;         // 0.6 a person's light pull, 1.5 leaning on a beat, 3 held
  double learn = 0;        // how fast the lean grows, a turn of its own (0.5 holds a target 12 % off)
  double learnMax = 0.12;
  double ease = 0.3;       // s (0: at once: a machine, set to its angle and then drawn)
  double forget = 2.0;     // s (0: at once)
  bool straight = false;   // drawn by the error itself, not its sine: a machine's law (the echo's):
                           // the same for a small error, and no slack at half a turn off
  bool on() const { return pull > 0 || learn > 0; }
};

// The wave's shape. Plain (all 0): the rim point's own cosine.
struct WheelCam {
  double centre = 0;  // -1 all below the note .. 0 round it .. +1 all above (x the width)
  double skew = 0;    // > 0: the rise quicker than the fall (0.3: rising 41 % of the turn)
  double dwell = 0;   // > 0: long above, a short deeper visit below (its mean taken out by prepare)
  void prepare();     // after skew or dwell is set
  double at(double turns) const;
  bool plain() const { return centre == 0 && skew == 0 && dwell == 0; }

 private:
  double raw(double turns) const;
  double mean_ = 0;
};

class VibWheel {
 public:
  void seed(uint64_t s) { rng_.reseed(s); }
  // Where on its turn it is (the odometer set with it).
  void setAngle(double turns) { setAngleRad(2 * M_PI * turns); turns_ = turns; }
  void setAngleRad(double rad) { re_ = std::cos(rad); im_ = std::sin(rad); turns_ = rad / (2 * M_PI); }
  // The coming in of the notes from now on, in place of the wheel's own draw at each attack.
  void setBloom(const WheelBloom& b) { bloom_ = b; given_ = true; }
  void ownBloom() { given_ = false; }
  // The delay alone given, for the attacks from now on (s; 0: its own): the rest of the coming
  // in, and its chance, still the wheel's draw.
  void cueFrom(double s) { from_ = s; }

  WheelBody body;
  WheelSync sync;
  double rateMul = 1, depthMul = 1;  // this player's own

  // One control step: the rate (Hz), the time since the attack (s: a new attack when it goes
  // back), the support (0 .. 1, dynamics), the wander (0 a machine .. 1 the body's own), and
  // the odometer it is drawn to when its sync is on. Returns the rim point's real part x the
  // depth's wander; env() is the bloom.
  double step(double dt, double rate, double sinceOn, double support, double wander, double target = 0);
  // The plain turn, for an engine that keeps its own onset, depth and steadiness (a finger on a
  // string, a singer in a choir): no wander, no bloom (env() is 1), the wheel turned at hz and
  // drawn when its sync is on. Returns re(), the cosine; im() is the sine of the same angle.
  double turn(double dt, double hz, double target = 0);
  // A machine, in two parts. steer: one control step that finds the speed (the body's wander
  // and inertia, the sync) and does not turn the wheel; no bloom (env() is 1). `from`: the noise
  // source to draw from in place of the wheel's own (a circuit whose one source it shares).
  // roll: the wheel turned at that speed, as often as its user likes (every sample). dt is in
  // whatever unit the rate is turns of (steer's dt against the body's times: seconds).
  void steer(double dt, double rate, double wander, double target = 0, Rng* from = nullptr);
  void roll(double dt);
  void setSpeed(double rate) { have_ = speed_ = rate; }  // (a body with inertia: the speed it has now)
  // The cam at the wheel's angle less a lag (turns), x the bloom x the depth's wander: several
  // movers of one body (the breath, and the jaw a little after it), two sides half a turn apart.
  double tap(const WheelCam& cam, double lag = 0) const;

  double env() const { return env_; }
  double depth() const { return depthNow_; }  // the depth's wander (x 1)
  double turns() const { return turns_; }    // the odometer
  double speed() const { return speed_; }    // Hz, at the last step
  double err() const { return err_; }        // turns from its target, at the last step
  double lean() const { return lean_; }
  // Turns since this note's bloom passed half (0: not yet): "the vibrato has been in for a few cycles".
  double cyclesIn() const { return in_ < 0 ? 0 : turns_ - in_; }
  double re() const { return re_; }
  double im() const { return im_; }

 private:
  void breathe(double dt, double wander, Rng& from);
  void draw(double dt, double speed, double own, double target);
  void advance(double dt, double speed, double own, double target) { draw(dt, speed, own, target); roll(dt); }
  double re_ = 1, im_ = 0, n1_ = 0, rateN_ = 0, d1_ = 0, depthN_ = 0, env_ = 0, last_ = 1e9;
  double turns_ = 0, lean_ = 0, pullNow_ = 0, drew_ = 0, err_ = 0, have_ = -1, speed_ = 0, in_ = -1, depthNow_ = 1;
  double rollA_ = 0, rollC_ = 1, rollS_ = 0;
  WheelBloom bloom_;
  bool given_ = false;
  double from_ = 0;
  Rng rng_{31337};
  double urand() { return rng_.sym(); }  // -1 .. 1
};

// The odometer of the song's beat at so many turns a quarter note (2 its eighths, 3 its
// triplets, 4 its sixteenths): a wheel's target.
inline double beatTarget(const SongClock& c, double turnsPerBeat) { return c.beat * turnsPerBeat; }
// The turns a quarter note whose rate is nearest (by ratio) to hz at this tempo, among 1, 1.5
// (quarter triplets), 2, 3, 4, 6 and 8; offBy: that rate against hz, less 1.
double nearestSubdivision(double hz, double beatLen, double* offBy = nullptr);

}  // namespace pajupilli
