// The soloist's hands: what else is played with a note, and how far off the keyboard's pitch it is, chosen by how much the sounds rub.
// Roughness is Plomp and Levelt's, summed over every pair of partials (Sethares), the partials falling as 1 / n; two notes through a
// distorting amplifier make their difference tone too, which rubs along. Tension 0 .. 1 is how much of the roughness there is to be had
// is wanted: at rest the spectra match (just intervals, power chords), at the top of a phrase they grate (a tritone, a second, a
// quarter tone between the keys).
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace beatbox {

inline double hzOf(double key) { return 440 * std::exp2((key - 69) / 12); }
struct Partial { double hz, a; };
inline void sound(std::vector<Partial>* out, double key, double a = 1) { for (int n = 1; n <= 6; ++n) out->push_back({n * hzOf(key), a / n}); }
inline double rubbing(const std::vector<Partial>& x, const std::vector<Partial>& y) {
  double sum = 0, all = 1e-9;
  for (const Partial& p : x) for (const Partial& q : y) {
    const double low = std::min(p.hz, q.hz), d = std::fabs(p.hz - q.hz) * 0.24 / (0.021 * low + 19), a = p.a * q.a;
    all += a;
    if (d < 1.6) sum += a * (std::exp(-3.5 * d) - std::exp(-5.75 * d));
  }
  return sum / all;
}

struct Stop { int n; int down[3]; };  // (semitones under the melody's note)
// Double stops and power chords: the one whose roughness is nearest to the tension asked for; what is not in the scale costs a little.
template <class InScale, class Dice> Stop stopFor(int key, float tension, float dirt, bool full, int lowest, const InScale& in, Dice& dice) {
  static constexpr Stop kStops[] = {{2, {5, 12}}, {3, {5, 12, 17}}, {1, {5, 0}}, {1, {12, 0}}, {1, {3, 0}}, {1, {4, 0}}, {1, {8, 0}}, {1, {9, 0}}, {1, {6, 0}}, {1, {10, 0}}, {1, {2, 0}}, {1, {1, 0}}};
  constexpr int kMany = int(sizeof(kStops) / sizeof(kStops[0]));
  double rub[kMany], most = 1e-9;
  for (int k = 0; k < kMany; ++k) {
    rub[k] = 0;
    std::vector<Partial> top, under;
    sound(&top, key);
    for (int j = 0; j < kStops[k].n; ++j) sound(&under, key - kStops[k].down[j]), under.push_back({std::fabs(hzOf(key) - hzOf(key - kStops[k].down[j])), 0.5 * dirt});
    rub[k] = rubbing(top, under), most = std::max(most, rub[k]);
  }
  int best = -1;
  double least = 1e9;
  for (int k = 0; k < kMany; ++k) {
    if (key - kStops[k].down[kStops[k].n - 1] < lowest) continue;
    double c = std::fabs(rub[k] / most - tension) + 0.15 * dice.unit() + (full && k < 2 ? -0.25 : 0);
    for (int j = 0; j < kStops[k].n; ++j) if (!in(key - kStops[k].down[j])) c += 0.2 * (1 - tension);
    if (c < least) least = c, best = k;
  }
  return best < 0 ? Stop{0, {0, 0}} : kStops[best];
}

// How far to pull the notes (cents, -50 .. 50) against what else sounds: at rest to where the partials meet, tense to between them.
inline float pullFor(const int* keys, int n, const int* others, int m, float tension) {
  if (!n || !m) return 0;
  std::vector<Partial> back;
  for (int k = 0; k < m; ++k) sound(&back, others[k]);
  constexpr int kTries = 21;
  double rub[kTries], least = 1e9, most = 0;
  for (int i = 0; i < kTries; ++i) {
    std::vector<Partial> mine;
    for (int k = 0; k < n; ++k) sound(&mine, keys[k] + (5 * i - 50) / 100.0);
    rub[i] = rubbing(mine, back), least = std::min(least, rub[i]), most = std::max(most, rub[i]);
  }
  int best = 10;
  double cost = 1e9;
  for (int i = 0; i < kTries; ++i) {
    const double off = (5 * i - 50) / 50.0, want = std::max(0.0, 1.4 * tension - 0.4), c = std::fabs((rub[i] - least) / (most - least + 1e-9) - want) + (0.8 - 0.5 * tension) * off * off;
    if (c < cost) cost = c, best = i;
  }
  return float(5 * best - 50);
}

}  // namespace beatbox
