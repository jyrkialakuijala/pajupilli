// Four men in barbershop style: the lead has the tune, the tenor sings over him, the bass under everybody, on the chord's root or fifth when he
// can, and the baritone takes the note that is missing. Four different notes, all of them of one chord, tuned pure (their beats against each
// other stop: the chord "rings"), and the whole chord moved so that it is in the middle of the band's tuning.
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>

#include "reeds.h"

namespace swing {

enum Man { kTopTenor, kLeadMan, kFillMan, kLowMan, kMen };
struct Ring { std::array<int, kMen> key; std::array<double, kMen> cents; };

inline Ring barbershop(int lead, Chord c, int lastBass) {
  const std::array<int, 4> v = closeUnder(lead, c);
  const auto over = [&](int k) { return (((k - c.root) % 12) + 12) % 12; };
  const bool passing = v[1] == lead - 3 && v[2] == lead - 6 && v[3] == lead - 9;
  Ring best{{lead + 4, lead, lead - 4, lead - 9}, {}};
  double least = 1e9;
  std::array<int, 3> o{1, 2, 3};
  do {
    for (int low = 40; low <= 57; ++low) {
      if ((low - v[size_t(o[0])]) % 12) continue;
      for (int top = lead + 2; top <= std::min(lead + 12, 75); ++top) {
        if ((top - v[size_t(o[1])]) % 12) continue;
        for (int fill = std::max(low + 3, 47); fill < top; ++fill) {
          if ((fill - v[size_t(o[2])]) % 12 || fill == lead) continue;
          const int role = over(low), near = std::min(std::abs(fill - lead), top - fill);
          double cost = passing || role == 0 ? 0 : role == 7 ? 1.2 : 4;
          cost += 0.12 * std::abs(low - lastBass) + 0.25 * std::max(0, top - lead - 7) + (near < 2 ? 3 : 0) + (top - lead < 3 ? 1 : 0);
          cost += 0.2 * std::max(0, std::abs(fill - lead) - 5) + (fill > lead ? 0.8 : 0) + (lead < low + 4 ? 5 : 0);
          if (cost < least) least = cost, best.key = {top, lead, fill, low};
        }
      }
    }
  } while (std::next_permutation(o.begin(), o.end()));
  if (passing || c.quality == kDim) return best;
  static constexpr double kPure[12] = {0, 12, 4, 16, -14, -2, -10, 2, 14, -16, 18, -12};
  double mean = 0;
  for (int m = 0; m < kMen; ++m) {
    const int d = over(best.key[size_t(m)]);
    best.cents[size_t(m)] = d == 10 && c.quality == kSeven ? -31 : d == 3 && c.quality == kMinorSix ? -33 : kPure[d];  // (the harmonic seventh, 7:4; the low third, 7:6, which is pure to the sixth)
    mean += best.cents[size_t(m)] / kMen;
  }
  for (double& x : best.cents) x -= mean;
  return best;
}

}  // namespace swing
