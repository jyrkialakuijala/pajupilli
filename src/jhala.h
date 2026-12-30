// Jhala, the fast close of a raga on the sitar: a melody in even, strong strokes with the chikari filling the gaps.
#pragma once
#include <cmath>

namespace pajupilli {

// Follows a melody's strokes. In a jhala from the fourth of even ones (each gap within 1/5 of the last), slow enough
// to leave room for the chikari (0.26 .. 0.8 s; a taan leaves none), their loudness (a leaky mean, 0.3 a stroke: a
// player's own strokes differ by a dozen velocity steps) at velocity 75 and up, none under 60.
struct JhalaEar {
  int run = 0;  // even gaps so far
  double last = 0, level = 0;
  bool stroke(double gap, int velocity) {  // (gap: s since the stroke before)
    const bool room = velocity >= 60 && gap > 0.26 && gap < 0.8;
    run = !room ? 0 : run > 0 && std::abs(gap - last) > 0.2 * last ? 1 : run + 1;
    level = run > 0 ? level + 0.3 * (velocity - level) : velocity;
    last = gap;
    return run >= 3 && level >= 75;
  }
};

}  // namespace pajupilli
