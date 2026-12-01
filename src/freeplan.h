// How freely the director asks a band's pickers to play (the owner, 2026-12-01: "director can ask for normal picking up for
// traditional feel, or a ratio of this kind of playing to normal playing"). A piece is cut in fours of bars from where its tune begins;
// a share of them is free (the left hand's joins, the banjo's leaning phrase ends), the rest picked as it is written. The whole
// band has the same ones: the tune is said plainly first, then answered freely. PJ_DIRECTOR_FREE: the share (0 all normal .. 1 all free).
#pragma once

#include <cmath>
#include <vector>

namespace pajupilli {

struct FreePlan {
  double from = 0, len = 16;  // (quarters)
  std::vector<char> on;       // (empty: all free)
  bool at(double beat) const {
    if (on.empty()) return true;
    const double k = std::floor((beat - from) / len);
    return on[k < 0 ? 0 : std::size_t(k) < on.size() ? std::size_t(k) : on.size() - 1] != 0;
  }
  int count() const { int c = 0; for (char x : on) c += x != 0; return c; }
};

inline FreePlan planFree(double share, double from, double end, double barBeats) {
  FreePlan p;
  if (share >= 1) return p;
  p.from = from;
  p.len = 4 * barBeats;
  double acc = 0;
  for (double b = from; b < end || p.on.empty(); b += p.len) {
    acc += share;
    const bool f = acc > 1 - 1e-9;
    if (f) acc -= 1;
    p.on.push_back(f);
  }
  return p;
}

}  // namespace pajupilli
