#include "stops.h"

#include <algorithm>
#include <cmath>

namespace pajupilli {

namespace {
// The stopping finger's place: its distance from the nut (m), semitones above the open string.
double fingerAt(const StopHand& h, int semis) { return h.length * (1 - std::exp2(-semis / 12.0)); }
}  // namespace

double chordSpan(const StopHand& h, const int* keys, const int* string, int n) {
  double lo = 1e9, hi = -1e9;
  for (int i = 0; i < n; ++i) {
    const int semis = keys[i] - h.open[string[i]];
    if (semis <= 0) continue;  // (an open string: no finger)
    const double d = fingerAt(h, semis);
    lo = std::min(lo, d);
    hi = std::max(hi, d);
  }
  return hi > lo ? hi - lo : 0.0;
}

bool fingerChord(const StopHand& h, const int* keys, int n, int* string, double* cost) {
  if (n < 1 || n > 4) return false;
  int idx[4], sorted[4];
  for (int i = 0; i < n; ++i) idx[i] = i;
  std::sort(idx, idx + n, [&](int a, int b) { return keys[a] < keys[b]; });
  for (int i = 0; i < n; ++i) sorted[i] = keys[idx[i]];
  for (int i = 1; i < n; ++i)
    if (sorted[i] == sorted[i - 1]) return false;  // (one key twice: not a chord of one hand)
  double best = 1e18;
  int bestS0 = -1;
  for (int s0 = 0; s0 + n <= 4; ++s0) {
    int str[4];
    bool ok = true;
    double posSum = 0;
    int opens = 0;
    for (int i = 0; i < n && ok; ++i) {
      str[i] = s0 + i;
      const int semis = sorted[i] - h.open[str[i]];
      ok = semis >= 0 && sorted[i] <= h.top;
      posSum += std::max(0, semis);
      opens += semis == 0;
    }
    if (!ok) continue;
    const double span = chordSpan(h, sorted, str, n);
    if (span > h.reach) continue;
    // (the position, a semitone a unit; the hand opened towards its reach, up to 2 more; an open
    // string a little welcome: it rings, and frees a finger)
    const double c = posSum / n + 2 * (span / h.reach) * (span / h.reach) - 0.3 * opens;
    if (c < best) best = c, bestS0 = s0;
  }
  if (bestS0 < 0) return false;
  for (int i = 0; i < n; ++i) string[idx[i]] = bestS0 + i;
  if (cost) *cost = best;
  return true;
}

}  // namespace pajupilli
