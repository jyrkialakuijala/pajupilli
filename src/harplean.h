// How a harp tips with its player (the owner, 2026-12-24: "harp leans on the floor, but one point leans on the shoulder of the
// player and it can move +- 7 cm or so with the player, usually it moves with the phrasing, perhaps being more upright in the
// beginning and end of the phrase and in a lower position in the middle of the phrase, but this varies with players -- there is
// no fixed style").
//
//   - The harp stands on its base's hind feet and leans on the right shoulder: it can only turn about those feet, in the plane
//     of its strings. at(): how far the point on the shoulder has gone from its middle (m; + towards the player and lower, -
//     more upright), within PJ_HARP_REACH (0.07) either way; angle(): the turn (radians).
//   - A phrase begins and ends the more upright and is lowest somewhere in its middle. How upright, how low, where its lowest
//     point lies, and how much the player moves of their own accord besides (a slow wander) are each player's own, drawn from
//     the seed, and no two phrases are alike; a short phrase moves it less.
//   - The body follows late (two leaky integrators); it is asked that much ahead.
// Where the phrases lie is read from the file before it is played (phrases()). PJ_AIM scales it (0: held still).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "knob.h"
#include "rng.h"

namespace pajupilli {

class HarpLean {
 public:
  static constexpr double kShoulder = 1.15;  // (the shoulder's point over the hind feet, m)
  // The sound board's middle from the hind feet, at rest: towards the column and up (m).
  static constexpr double kBoardBack = 0.03, kBoardUp = 0.62;
  // Which way the board faces at rest, the column turned towards the audience: to the listener's left, and up (radians).
  static constexpr double kSide = -40 * 3.14159265358979 / 180, kUp = 37 * 3.14159265358979 / 180;

  struct Note { double on, off; bool starts, ends; };  // (s; the director's phrase)
  struct Phrase { double from, to; };

  // By the director's marks, at rests, and where one goes on over 14 s at its widest gap near the middle.
  static std::vector<Phrase> phrases(std::vector<Note> notes) {
    std::vector<Phrase> out;
    std::stable_sort(notes.begin(), notes.end(), [](const Note& a, const Note& b) { return a.on < b.on; });
    size_t first = 0;
    double off = -1e9, last = -1e9;
    bool ended = false;
    for (size_t i = 0; i <= notes.size(); ++i) {
      const bool over = i == notes.size();
      if (i > first && (over || (notes[i].on > last + 0.05 && (ended || notes[i].starts || notes[i].on - off > 0.6)))) {
        split(notes, first, i, off, &out);
        first = i, ended = false, off = -1e9;
      }
      if (over) break;
      if (notes[i].ends) ended = true;
      off = std::max(off, notes[i].off), last = notes[i].on;
    }
    return out;
  }

  HarpLean(std::vector<Phrase> phrases, uint64_t seed) : phrases_(std::move(phrases)), rng_(seed) {
    reach_ = std::clamp(knob("PJ_HARP_REACH", 0.07), 0.0, 0.2) * std::clamp(knob("PJ_AIM", 1), 0.0, 3.0);
    upright_ = 0.4 + 0.6 * rng_.unit(), low_ = 0.4 + 0.6 * rng_.unit();
    lowest_ = 0.35 + 0.35 * rng_.unit();
    free_ = 0.08 + 0.3 * rng_.unit() * rng_.unit();
    for (double& p : turn_) p = 2 * M_PI * rng_.unit();
    for (const Phrase& p : phrases_) {
      const double len = std::max(0.1, p.to - p.from);
      own_.push_back({(0.75 + 0.4 * rng_.unit()) * len / (len + 1.0), std::clamp(lowest_ + 0.12 * rng_.sym(), 0.25, 0.78)});
    }
    y_[0] = y_[1] = target(-1e9);
  }

  // now: the song's time (s); dt: since the last step.
  double step(double now, double dt) {
    if (!(dt > 0) || !std::isfinite(now)) return at();
    static constexpr double kRate[2] = {0.083, 0.137};  // (Hz)
    double wander = 0;
    for (int i = 0; i < 2; ++i) {
      turn_[i] = std::remainder(turn_[i] + 2 * M_PI * kRate[i] * dt, 2 * M_PI);
      wander += 0.5 * std::sin(turn_[i]);
    }
    const double to = target(now + 2 * kBody) + free_ * wander, a = 1 - std::exp(-dt / kBody);
    y_[0] += a * (to - y_[0]);
    y_[1] += a * (y_[0] - y_[1]);
    return at();
  }
  double at() const { return reach_ * y_[1] / std::pow(1 + std::pow(std::fabs(y_[1]), 6), 1.0 / 6); }  // (a soft stop at the reach)
  double angle() const { return at() / kShoulder; }

  // ... for the room (Tube::setBellPose): the board's middle (m) and the way it faces. Seen from above the strings' plane runs
  // from the player to the column, kSide off the way to the listener.
  void pose(double* down, double* side, double place[3]) const {
    const double a = angle(), away = -(kBoardUp * std::sin(a) + kBoardBack * (1 - std::cos(a)));
    place[0] = std::sin(kSide) * away, place[1] = std::cos(kSide) * away;
    place[2] = -kBoardBack * std::sin(a) - kBoardUp * (1 - std::cos(a));
    *down = -(kUp + a), *side = kSide;
  }
  // The beam's reference: the angle between the way the board faces at rest and the listener.
  static double rest() { return std::acos(std::cos(kSide) * std::cos(kUp)); }

 private:
  static constexpr double kBody = 0.4;  // (s, twice over)
  struct Own { double size, lowest; };

  static void split(const std::vector<Note>& n, size_t from, size_t to, double off, std::vector<Phrase>* out) {
    const double a = n[from].on, b = std::max(off, n[to - 1].on + 0.1);
    if (b - a > 14 && to - from > 3) {
      size_t cut = 0;
      double best = 0;
      for (size_t i = from + 1; i < to; ++i) {
        const double u = (n[i].on - a) / (b - a), gap = (n[i].on - n[i - 1].on) * (1 - std::fabs(2 * u - 1));
        if (u > 0.25 && u < 0.75 && gap > best) best = gap, cut = i;
      }
      if (cut) {
        split(n, from, cut, n[cut].on, out);
        split(n, cut, to, off, out);
        return;
      }
    }
    out->push_back({a, b});
  }

  // -1 upright .. 1 low, before the wander.
  double target(double t) {
    while (next_ < phrases_.size() && t >= phrases_[next_].to) ++next_;
    if (next_ >= phrases_.size() || t <= phrases_[next_].from) return -0.6 * upright_;  // (between phrases, and when all is played)
    const Phrase& p = phrases_[next_];
    const Own& o = own_[next_];
    const double u = (t - p.from) / (p.to - p.from), v = u < o.lowest ? 0.5 * u / o.lowest : 0.5 + 0.5 * (u - o.lowest) / (1 - o.lowest);
    const double s = std::sin(M_PI * v), arc = s * s;
    // (from where it rests between phrases, a little further up as it begins and ends, down in the middle)
    return -0.6 * upright_ + o.size * (-0.4 * upright_ * (1 - arc) * std::min(1.0, 4 * std::min(v, 1 - v)) + (0.6 * upright_ + low_) * arc);
  }

  std::vector<Phrase> phrases_;
  std::vector<Own> own_;
  size_t next_ = 0;
  Rng rng_;
  double reach_ = 0.07, upright_ = 0.7, low_ = 0.7, lowest_ = 0.5, free_ = 0.15, turn_[2] = {0, 0}, y_[2] = {0, 0};
};

}  // namespace pajupilli
