// A held note's body planned over its length (src/busylight.h's bell shapes, Phrasing.md 2.5c): after its attack
// the body's velocity moves along a course the director drew from the score, not a step to one level. The course is
// the body's velocity less the note's body velocity (bodyNext's; <= 0 a lighter body), at kPoints points evenly
// over `len` s from the note's start, linear between them, the last held after. Each player carries it by its own
// means, as it carries the body (Performer::bodyNext): a reed's or a brass player's air (src/windplayer.h), a
// singer's lungs (src/choir.cc), a voice's velocity gain (src/ensemble.cc).
#pragma once

#include <algorithm>

namespace pajupilli {

struct BodyCourse {
  static constexpr int kPoints = 9;
  float len = 0;              // s (0: none)
  float d[kPoints] = {};      // velocity steps against the body's
  float depth = 0;            // dB: the lightening it was drawn from (its group's, > 0)
  bool speaks = false;        // the first note of its group: its attack its own (a slurred note's goes on from the last)
  float onset = 1;            // ... x its onset's time, where the player has one of its own (a singer's lungs)
  float impulse = 0;          // ... a share of pressure more for a moment after it speaks (a singer's appoggio: busylight.h)
  bool on() const { return len > 0; }
  // The velocity steps at t s into the note.
  double at(double t) const {
    if (len <= 0) return 0;
    const double x = std::clamp(t / len, 0.0, 1.0) * (kPoints - 1);
    const int i = std::min(kPoints - 2, int(x));
    return d[i] + (d[i + 1] - d[i]) * (x - i);
  }
};

}  // namespace pajupilli
