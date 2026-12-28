// How a section moves while it plays: together, in time. The bells swing to one side and back once a bar; they come up with a heavy note and sink as
// it gets lighter; the section stands up when it has the tune and sits down behind someone else's. What is heard of it: a bell sends its highs along
// its axis (Tube::beamOn), so the brightness and the hall's answer move with it, and the player's own path to the microphone and off the floor changes.
#pragma once

#include <algorithm>
#include <cmath>

namespace swing {

// (how far a section's bells go: rad to the side and up and down, m the body goes with them, m it rises when it stands)
struct Moves { double side, lift, body, rise; };
constexpr Moves kSaxMoves{0.30, 0.22, 0.10, 0.35};       // a saxophone turns with its player's whole body
constexpr Moves kTromboneMoves{0.55, 0.50, 0.12, 0.40};  // (for the brass to come: from the floor to over the heads, and from side to side)

class BellMover {
 public:
  // ownWay, ownSize: -1 .. 1, this player's. beat: into the bar. decibels: the note's weight now (phrasing.h); amount: 0 still .. 1 .. 1.5.
  void step(double dt, const Moves& m, double beat, bool sounds, bool stands, double decibels, double amount, double loose, double ownWay, double ownSize) {
    const double size = amount * (1 + 0.25 * loose * ownSize);
    const double to[3] = {size * m.side * std::sin(0.5 * M_PI * (beat - 0.12 * loose * ownWay)) * (stands ? 1 : 0.35),
                          size * m.lift * (sounds ? std::clamp(-0.12 * decibels, -1.0, 1.0) : 0.6) + (stands ? 0 : 0.10) * amount, stands ? amount * m.rise : 0};
    static constexpr double kTime[3] = {0.10, 0.07, 0.30};  // s, twice over: a body's own
    for (int k = 0; k < 3; ++k) {
      const double a = 1 - std::exp(-dt / kTime[k]);
      first_[k] += a * (to[k] - first_[k]), now_[k] += a * (first_[k] - now_[k]);
    }
    at_[0] = m.side > 0 ? m.body * now_[0] / m.side : 0, at_[1] = 0, at_[2] = now_[2] - 0.1 * now_[1];
  }
  double side() const { return now_[0]; }
  double down() const { return now_[1]; }
  double rise() const { return now_[2]; }
  const double* at() const { return at_; }
  // Gone far enough since the room was last told (0.3 degrees, 1 mm)?
  bool went() {
    if (std::fabs(now_[0] - told_[0]) + std::fabs(now_[1] - told_[1]) < 0.005 && std::fabs(at_[0] - told_[2]) + std::fabs(at_[2] - told_[3]) < 0.001) return false;
    told_[0] = now_[0], told_[1] = now_[1], told_[2] = at_[0], told_[3] = at_[2];
    return true;
  }

 private:
  double first_[3] = {}, now_[3] = {}, at_[3] = {}, told_[4] = {};
};

}  // namespace swing
