#include "bowing.h"

#include <algorithm>
#include <cmath>

#include "knob.h"

namespace pajupilli {

std::vector<int> planBowing(const std::vector<BowStroke>& s, BowingStats* st) {
  static const double kGrow = knob("PJ_BOWING_GROW", 1.0), kRetake = knob("PJ_BOWING_RETAKE", 0.3),
                      kHook = knob("PJ_BOWING_HOOK", 2.5), kGap = knob("PJ_BOWING_GAP", 0.15);
  const int n = int(s.size());
  std::vector<int> out(n, 1);
  if (n == 0) return out;
  // (each stroke's leaning towards a down-bow, +, or an up-bow, -)
  auto lean = [&](const BowStroke& x) {
    double w = x.weight >= 0.95 ? 0.5 : x.weight >= 0.55 ? 0.1 : x.weight >= 0.3 ? -0.15 : x.weight >= 0.05 ? -0.4 : -0.5;
    if (x.grow > 0) w -= kGrow * std::min(1.0, x.grow / 0.1);
    else if (x.grow < 0) w += 0.6 * kGrow * std::min(1.0, -x.grow / 0.1);
    if (x.taper) w += 0.3;
    return w;
  };
  // Viterbi: score[k][d] the best path's worth with stroke k going d (0 down, 1 up)
  std::vector<double> sc[2] = {std::vector<double>(n), std::vector<double>(n)};
  std::vector<int> from[2] = {std::vector<int>(n, 0), std::vector<int>(n, 1)};
  for (int d = 0; d < 2; ++d) sc[d][0] = (d == 0 ? 1 : -1) * lean(s[0]);
  for (int k = 1; k < n; ++k) {
    const double same = s[k].gap >= kGap ? kRetake : kHook;
    for (int d = 0; d < 2; ++d) {
      const double g = (d == 0 ? 1 : -1) * lean(s[k]);
      const double turn = sc[1 - d][k - 1], keep = sc[d][k - 1] - same;
      from[d][k] = turn >= keep ? 1 - d : d;
      sc[d][k] = std::max(turn, keep) + g;
    }
  }
  int d = sc[0][n - 1] >= sc[1][n - 1] ? 0 : 1;
  for (int k = n - 1; k >= 0; --k) {
    out[k] = d == 0 ? 1 : -1;
    d = from[d][k];
  }
  if (st) {
    st->strokes += n;
    for (int k = 0; k < n; ++k) {
      st->down += out[k] > 0;
      st->retakes += k > 0 && out[k] == out[k - 1];
      st->againstBeat += s[k].weight >= 0.95 && out[k] < 0;
    }
  }
  return out;
}

}  // namespace pajupilli
