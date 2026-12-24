// How the drums and the hand percussion that can move do so in the room (the owner, 2026-12-24: "some of the drums are movable, like
// the hand clap, tamburine, cowbell and the triangle -- some are hanging from their stand but moving around a bit (like cymbals), but
// their movement attenuates after the attack, some others can move with the rhythm or expression (phrasing)"):
//
//   - hung or on a stand (the cymbals, the tam-tam, the bell tree, the triangle on its loop): each stroke pushes it, by how hard it
//     is, and it swings about its stand and comes to rest: a damped pendulum over two axes, a triangle turning on its loop besides.
//     A cymbal's middle stays where the stand holds it (the owner: "in a drum set, the cymbals only sway on their middle point being
//     fixed"): it only tilts;
//   - in the hands (the clap, the tambourine, the cowbell, the shakers): the player sways with the bar, to one side on 1 and the other
//     on 3 (SongClock), wider as they play, up as it grows loud and down as it softens; each stroke throws the hand a few centimetres
//     and it comes back.
//   - an orchestra's pair of cymbals (ClashPair; the owner: "they are in the hands of the percussionist and move like 80 cm each! when
//     sounding, and turning 90 degrees to be perpendicular to the audience when hit together and then opening to have their surface
//     normal pointing to the audience").
// What stands on the floor or a heavy stand (the kick, the snares, the toms, timbales, wood blocks) stays. A drum's sound is
// made of parts at places of its own (Tube::spreadOn, the cymbals' groups): the ensemble carries them all together
// (Ensemble::moveTogether). The sizes are estimates, not measured. PJ_DRUM_MOVE=0: all in place, as before; PJ_AIM scales it.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "knob.h"
#include "lapsway.h"
#include "rng.h"
#include "songclock.h"

namespace pajupilli {

struct DrumMove {
  const char* name;
  // Hung: swings a second, the time to die by 60 dB (s), the hardest stroke's swing (degrees; m), its turn on its loop (degrees).
  double hz, t60, swing, shift, twist;
  // In the hands: the sway's reach (m), a stroke's throw (m), the turn with the sway (degrees); 0: none.
  double reach, thrown, turn;
};

inline const DrumMove* drumMove(const char* name) {
  static const DrumMove kMoves[] = {
      {"crash-cymbal", 1.3, 4, 10, 0, 0, 0, 0, 0},   {"crash-cymbal-2", 1.1, 4.5, 10, 0, 0, 0, 0, 0},
      {"china-cymbal", 1.1, 4, 10, 0, 0, 0, 0, 0},   {"splash-cymbal", 2.0, 2.5, 12, 0, 0, 0, 0, 0},
      {"ride-cymbal", 1.0, 3, 3, 0, 0, 0, 0, 0},    {"ride-cymbal-2", 1.0, 3, 3, 0, 0, 0, 0, 0},
      {"suspended-cymbal", 1.1, 4, 7, 0, 0, 0, 0, 0}, {"hi-hat", 2.5, 0.6, 1.5, 0, 0, 0, 0, 0},
      {"tam-tam", 0.6, 9, 5, 0.04, 0, 0, 0, 0},         {"bell-tree", 0.8, 4, 4, 0.03, 0, 0, 0, 0},
      {"triangle", 1.3, 4, 8, 0.02, 30, 0.03, 0, 3},
      {"hand-clap", 0, 0, 0, 0, 0, 0.06, 0.03, 8},      {"tambourine", 0, 0, 0, 0, 0, 0.07, 0.06, 12},
      {"cowbell", 0, 0, 0, 0, 0, 0.05, 0.03, 0},  // (its turns are the player's, src/cowbellplan.h)
      {"agogo", 0, 0, 0, 0, 0, 0.05, 0.02, 8},          {"shaker", 0, 0, 0, 0, 0, 0.06, 0.06, 6},
      {"maracas", 0, 0, 0, 0, 0, 0.06, 0.06, 8},        {"caxixi", 0, 0, 0, 0, 0, 0.06, 0.05, 8},
      {"cabasa", 0, 0, 0, 0, 0, 0.05, 0.02, 6},         {"jingle-bell", 0, 0, 0, 0, 0, 0.06, 0.05, 8},
      {"claves", 0, 0, 0, 0, 0, 0.04, 0.02, 6},         {"guiro", 0, 0, 0, 0, 0, 0.04, 0.02, 6},
      {"charrasca", 0, 0, 0, 0, 0, 0.04, 0.02, 6},      {"vibraslap", 0, 0, 0, 0, 0, 0.05, 0.05, 8},
      {"pea-whistle", 0, 0, 0, 0, 0, 0.04, 0, 8},       {"cuica", 0, 0, 0, 0, 0, 0.05, 0.02, 8},
      {"castanets", 0, 0, 0, 0, 0, 0.03, 0.02, 5},     {"finger-snap", 0, 0, 0, 0, 0, 0.06, 0.03, 10},
      {"slapstick", 0, 0, 0, 0, 0, 0.10, 0.05, 15},     {"stick-click", 0, 0, 0, 0, 0, 0.08, 0.03, 10},
      // (in the lap, between the knees, on a strap)
      {"darbuka", 0, 0, 0, 0, 0, 0.04, 0.01, 10},       {"bongo", 0, 0, 0, 0, 0, 0.03, 0.01, 6},
      {"conga", 0, 0, 0, 0, 0, 0.02, 0.005, 5},         {"surdo", 0, 0, 0, 0, 0, 0.05, 0.015, 6},
      // (a steel pan on its cords: played as an instrument, midifile.cc's block for src/movers.h)
      {"steel-drums", 0.9, 3, 4, 0.03, 0, 0, 0, 0},
  };
  for (const DrumMove& m : kMoves)
    if (std::strcmp(m.name, name) == 0) return &m;
  return nullptr;
}

class DrumBody : public Mover {
 public:
  DrumBody(const DrumMove& m, uint64_t seed) : m_(m), rng_(seed), scale_(std::clamp(knob("PJ_AIM", 1), 0.0, 3.0)) {
    late_ = 0.06 * rng_.unit(), slow_ = 2 * M_PI * rng_.unit();
  }

  // (as LapPose: side, ahead, lift; turn, bow; neck here the tilt to a side)
  const LapPose& step(double dt, double power, bool, bool) override {
    if (!(dt > 0)) return pose_;
    if (!std::isfinite(power) || power < 0) power = 0;
    auto leak = [dt](double* y, double x, double tau) { *y += (1 - std::exp(-dt / tau)) * (x - *y); };
    leak(&quick_, power, 0.004);
    leak(&before_, quick_, 0.05);
    leak(&now_, power, 0.5);
    most_ = std::max(quick_, most_ * std::exp(-dt / 20.0));
    since_ += dt;
    if (since_ > 0.06 && quick_ > 2 * before_ && quick_ > 1e-5 * most_ && quick_ > 1e-12) {  // (a stroke: how hard, against the hardest lately)
      since_ = 0;
      hard_ = std::pow(quick_ / most_, 0.25);
      other_ = -other_;
      const double a = 0.6 * rng_.sym();  // (mostly away from the player; no two alike)
      kick(0, std::cos(a) * hard_), kick(1, std::sin(a) * hard_), kick(2, 0.7 * rng_.sym() * hard_);
    }
    double x = 0, y = 0, z = 0, turn = 0, bow = 0, tilt = 0;
    if (m_.hz > 0) {
      const double damp = 6.91 / m_.t60;
      const double hz[3] = {m_.hz, 1.07 * m_.hz, 0.35 * m_.hz};  // (two axes a little apart, the loop's turn slower)
      for (int i = 0; i < 3; ++i) {
        const double w = 2 * M_PI * hz[i], c = std::cos(w * dt), s = std::sin(w * dt), e = std::exp(-damp * dt), u = at_[i], v = v_[i];
        at_[i] = e * (u * c + v * s), v_[i] = e * (v * c - u * s);  // (v: the speed over w)
      }
      const double deg = M_PI / 180;
      bow -= m_.swing * deg * at_[0], tilt += m_.swing * deg * at_[1], turn += m_.twist * deg * at_[2];
      y += m_.shift * at_[0], x += m_.shift * at_[1];
    }
    if (m_.reach > 0) {
      const SongClock& clock = SongClock::get();
      slow_ = std::remainder(slow_ + 2 * M_PI * 0.09 * dt, 2 * M_PI);
      double go = std::sin(slow_);
      if (clock.valid && clock.beatLen > 0) {
        const double bar = clock.beatLen < 0.4 ? 8 : 4;  // (beats to and fro: a fast piece over two bars)
        go = 0.85 * std::cos(2 * M_PI * (clock.beat - late_ / clock.beatLen) / bar) + 0.15 * std::sin(slow_);
      }
      const bool on = since_ < 2.5;
      leak(&wide_, on ? 1.0 : 0.25, 0.8);
      leak(&side_, wide_ * go, 0.12);
      leak(&usual_, now_, now_ > usual_ ? 1.0 : 12.0);
      const double loud = on && usual_ > 1e-14 ? std::clamp(1 + 10 * std::log10(now_ / usual_ + 1e-9) / 12, -1.0, 1.0) : -0.5;
      leak(&up_, loud, 0.5);
      const double u = since_ / 0.05, thrown = u < 20 ? hard_ * u * std::exp(1 - u) : 0;
      x += m_.reach * side_ + 0.4 * m_.thrown * thrown * other_;
      y += 0.3 * m_.reach * up_ + 0.8 * m_.thrown * thrown;
      z += 0.4 * m_.reach * up_ - 0.3 * m_.thrown * thrown;
      turn += m_.turn * M_PI / 180 * side_;
      bow -= 0.4 * m_.turn * M_PI / 180 * up_;
    }
    pose_.side = scale_ * x, pose_.ahead = scale_ * y, pose_.lift = scale_ * z;
    pose_.turn = scale_ * turn, pose_.bow = scale_ * bow, pose_.neck = scale_ * tilt;
    return pose_;
  }

 private:
  // (a stroke into a swing already under way adds to it, up to the hardest stroke's)
  void kick(int i, double by) {
    v_[i] += by;
    const double r = std::hypot(at_[i], v_[i]);
    if (r > 1) v_[i] /= r, at_[i] /= r;
  }
  DrumMove m_;
  Rng rng_;
  double scale_, late_, slow_, other_ = 1, hard_ = 0, since_ = 1e9;
  double quick_ = 0, before_ = 0, now_ = 0, most_ = 0, usual_ = 0;
  double at_[3] = {}, v_[3] = {}, wide_ = 0.25, side_ = 0, up_ = 0;
};

// The pair of cymbals in the percussionist's hands, one in each, each its own plate (CymbalModel::other): brought together edge-on to
// the audience for the clash (their strokes known from the file), then each opened PJ_CLASH_OPEN (0.8 m) out, up and a little ahead,
// turning 90 degrees until its inside faces the audience. The way left halves every PJ_CLASH_HALF (0.5 s; the owner: "half-time of
// the movement could be about 500 ms", "exponentially slowing down towards the end so that it would 'never' stop (until the sound has
// attenuated)"): a leaky integrator, the hands' start smoothed by kStart; lowered when the sound is 50 dB down. The parts: each plate's
// groups of modes and then its middle, plate after plate.
// The castanets (the owner, 2026-12-24: "castanets could rotate more than move, perhaps also some moving, but rotating from the
// surfaces being towards the audience to the surfaces being 90 degrees (left or right), progressively turning during a sequence
// perhaps for most fun -- depends if the piece is joyful and playful (turning) or furious/serious (less turning)"). Each run of
// strokes (no gap over kGap) sets out from facing the audience and turns to a side, ending there; a long one swings over to the
// other side and back, a way of about kWay at a time, each wider than the last (from 0.6 of the full turn); after it they come
// back to face the audience. How far: PJ_CAST_TURN (90 degrees; 0: not) x (0.25 + 0.75 x the play in the piece), 0 .. 1: more in
// major, at a lively tempo; less in minor, struck hard (furious; a hot file's
// velocities are brought to a median of 96, 0.76, before this), slow (serious). PJ_CAST_PLAY sets it (0 .. 1; under 0: by the piece).
class CastanetTurn : public DrumBody {
 public:
  struct Stroke { double t, hard; };  // (s, velocity 0 .. 1)
  CastanetTurn(const DrumMove& m, std::vector<Stroke> strokes, uint64_t seed, uint64_t turnSeed) : DrumBody(m, seed) {
    std::sort(strokes.begin(), strokes.end(), [](const Stroke& a, const Stroke& b) { return a.t < b.t; });
    Rng rng(turnSeed);
    double side = rng.next() & 1 ? 1 : -1;
    for (size_t i = 0; i < strokes.size();) {
      size_t j = i + 1;
      double hard = strokes[i].hard;
      while (j < strokes.size() && strokes[j].t - strokes[j - 1].t < kGap) hard += strokes[j++].hard;
      const double t0 = strokes[i].t, t1 = strokes[j - 1].t;
      // (quarter periods of a sine, an odd number: from the front to the full turn at a side)
      const int ways = 2 * int(std::floor(0.5 * (t1 - t0) / kWay)) + 1;
      runs_.push_back({t0, t1, hard / double(j - i), side * (0.93 + 0.07 * rng.sym()), ways});
      side = -side;
      i = j;
    }
    most_ = std::clamp(knob("PJ_CAST_TURN", 90), 0.0, 180.0) * M_PI / 180 * std::clamp(knob("PJ_AIM", 1), 0.0, 1.5);
    play_ = knob("PJ_CAST_PLAY", -1);
  }

  static double play(bool minor, double bpm, double hard) {
    const double lively = std::clamp((bpm - 85) / 35, -1.0, 1.0);
    return std::clamp(0.55 + (minor ? -0.25 : 0.2) + 0.25 * lively - 0.5 * std::clamp((hard - 0.6) / 0.15, 0.0, 1.0), 0.0, 1.0);
  }

  const LapPose& step(double dt, double power, bool a, bool b) override {
    DrumBody::step(dt, power, a, b);
    if (!(dt > 0) || most_ <= 0) return pose_;
    const SongClock& clock = SongClock::get();
    while (at_ < runs_.size() && clock.now > runs_[at_].t1 + kLinger) ++at_;
    double want = 0;
    if (at_ < runs_.size() && clock.now >= runs_[at_].t0) {
      const Run& r = runs_[at_];
      if (at_ != read_) {
        read_ = at_;
        const double p = play_ >= 0 ? std::min(play_, 1.0) : play(clock.minor, clock.valid && clock.beatLen > 0 ? 60 / clock.beatLen : 110, r.hard);
        far_ = most_ * (0.25 + 0.75 * p);
        if (knob("PJ_MOVE_LOG", 0) > 0) std::fprintf(stderr, "  (castanets at %.2f s: %.1f s, %d ways, play %.2f, to %.0f degrees)\n", r.t0, r.t1 - r.t0, r.ways, p, far_ * r.side * 180 / M_PI);
      }
      const double len = r.t1 - r.t0, u = len > 0 ? std::min(1.0, (clock.now - r.t0) / len) : 1;
      want = far_ * r.side * std::min(1.0, len / 1.5) * (r.ways > 1 ? 0.6 + 0.4 * u : 1) * std::sin(M_PI / 2 * r.ways * u);
    }
    // (the wrists: two leaks, quicker while they play than coming back to the front)
    const double tau = want != 0 ? 0.08 : 0.35, k = 1 - std::exp(-dt / tau);
    mid_ += k * (want - mid_), turn_ += k * (mid_ - turn_);
    pose_.turn += turn_;
    return pose_;
  }

 private:
  static constexpr double kGap = 1.3, kWay = 3.5, kLinger = 0.3;  // (s)
  struct Run { double t0, t1, hard, side; int ways; };
  std::vector<Run> runs_;
  size_t at_ = 0, read_ = size_t(-1);
  double most_ = 0, play_ = -1, far_ = 0, mid_ = 0, turn_ = 0;
};

class ClashPair : public Mover {
 public:
  explicit ClashPair(std::vector<double> strokes) : t_(std::move(strokes)) {
    std::sort(t_.begin(), t_.end());
    way_ = std::clamp(knob("PJ_CLASH_OPEN", 0.8), 0.0, 1.5) * std::clamp(knob("PJ_AIM", 1), 0.0, 1.5);
    still_ = knob("PJ_AIM", 1) <= 0;
    tau_ = std::clamp(knob("PJ_CLASH_HALF", 0.5), 0.05, 5.0) / M_LN2;
  }
  const LapPose& step(double dt, double power, bool, bool) override {
    if (!(dt > 0)) return pose_;
    if (!std::isfinite(power) || power < 0) power = 0;
    const double now = SongClock::get().now;
    const size_t struck = size_t(std::upper_bound(t_.begin(), t_.end(), now) - t_.begin());
    if (struck != struck_) struck_ = struck, most_ = level_ = 0, lowered_ = 0;  // (a clash: the plates together, whatever was before)
    level_ += (1 - std::exp(-dt / 0.1)) * (power - level_);
    most_ = std::max(most_, level_);
    if (struck > 0 && most_ > 0 && level_ < 1e-5 * most_) lowered_ += (1 - std::exp(-dt / 1.5)) * (1 - lowered_);
    open_ = still_ ? 0 : openAt(now);
    pose_.ahead = way_ * open_, pose_.turn = open_ * M_PI / 2;  // (for what asks whether it has moved: Ensemble::block)
    return pose_;
  }
  bool place(int j, int np, float* at, float* lobe) const override {
    if (still_) return false;
    const double up = 0.64 * way_ * open_, ahead = 0.25 * way_ * open_, out = 0.73 * way_ * open_;
    const double s = 2 * j >= np ? 1 : -1, a = open_ * M_PI / 2;  // (the listener's left plate first; a: its inside from the other plate to the audience)
    const double n[3] = {-s * std::cos(a), std::sin(a), 0}, e[3] = {0, 0, 1}, f[3] = {n[1], -n[0], 0};  // (its normal, up, and across it)
    auto put = [&](float* p) {
      const double x = p[0], y = p[1], z = p[2];
      for (int k = 0; k < 3; ++k) p[k] = float(x * e[k] + y * f[k] + z * n[k]);
    };
    put(at);
    at[0] += float(s * out), at[1] += float(ahead), at[2] += float(up);
    if (lobe) put(lobe);
    return true;
  }

 private:
  static double ease(double u) { u = std::clamp(u, 0.0, 1.0); return u * u * u * (10 - 15 * u + 6 * u * u); }
  double openAt(double now) const {
    constexpr double kRest = 0.3, kStart = 0.02;
    const double next = struck_ < t_.size() ? t_[struck_] - now : 1e9;
    double f = kRest, gap = 1e9;
    if (struck_ > 0) {
      const double since = std::max(0.0, now - t_[struck_ - 1]);
      gap = since + next;
      f = 1 - (tau_ * std::exp(-since / tau_) - kStart * std::exp(-since / kStart)) / (tau_ - kStart);
      f += (kRest - f) * lowered_;
    }
    return next < 0.6 ? f * (1 - ease(1 - next / std::min(0.45, 0.5 * gap))) : f;
  }
  std::vector<double> t_;
  double way_, tau_, open_ = 0, level_ = 0, most_ = 0, lowered_ = 0;
  size_t struck_ = 0;
  bool still_ = false;
};

}  // namespace pajupilli
