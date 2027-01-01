// The brass's arrangement and the drummer's (brass.h) against their rules, without an engine: every key in its player's range, nobody crossing, no semitone on
// top, no note of the brass in the last bar of a part (the places' and the pickup's), one note at a time; the trombones' held notes move by small steps;
// every accent off the beat is set up; the eights grow without a jump inside them. brass_test [show]
// g++ -O1 -std=c++17 brass_test.cc -o build/brass_test && build/brass_test
#include <cstdio>
#include <cstdlib>
#include "brass.h"
using namespace swing;
int main(int argc, char**) {
  int bad = 0, notes = 0;
  const auto fail = [&](const char* what, int eight, double at, int key) { ++bad, std::printf("BAD eight %d beat %.1f key %d: %s\n", eight, at, key, what); };
  const auto ranges = [&](const Six& s, int eight, double at) {
    for (int p = 0; p < kBrassMen; ++p) {
      const int k = s[size_t(p)];
      if (k < 0) continue;
      ++notes;
      if (k < (p < kTromboneOne ? kTrumpetLeast : kTromboneLeast) || k > (p < kTromboneOne ? kTrumpetMost : kTromboneMost)) fail("out of range", eight, at, k);
    }
  };
  for (int chart = 0; chart < kCharts; ++chart) for (int eight = 0; eight < 5; ++eight) {  // (4: the last A behind singers)
    double end = -1;
    for (const Say& y : sayingOf(std::min(eight, 3), eight == 4, chart)) {
      const Chord c = chordAt(32 * std::min(eight, 3) + y.at);
      const Six s = tutti(y.key + kKey, c);
      if (argc > 1) std::printf("eight %d beat %4.1f len %.2f: %d %d %d | %d %d %d\n", eight, y.at, y.len, s[0], s[1], s[2], s[3], s[4], s[5]);
      if (y.at < end) fail("notes overlap", eight, y.at, y.key);
      end = y.at + y.len;
      if (end > 28) fail("sounds in the part's last bar", eight, y.at, y.key);
      ranges(s, eight, y.at);
      for (int p = 0; p < 3; ++p) if (s[size_t(p)] <= s[size_t(p + 1)]) fail("players cross", eight, y.at, s[size_t(p)]);
      if (s[0] - s[1] < 2) fail("a semitone under the lead", eight, y.at, s[0]);
      const auto v = closeUnder(y.key + kKey - 12, c);
      ranges({-1, -1, -1, v[0], v[1], v[2]}, eight, y.at);
      bool chordal = false;
      for (int t : tonesOf(c.quality)) chordal |= (y.key + kKey - c.root - t + 48) % 12 == 0;
      if (!chordal && !(c.quality == kMinorSeven && (y.key + kKey - c.root + 48) % 12 == 5)) fail("not a note of the chord", eight, y.at, y.key + kKey);
    }
  }
  for (int c = 0; c < 12; ++c) if (chartOf(c) == chartOf(c + 1) || chartOf(c) == chartOf(c + 3)) fail("the same arrangement again", 0, c, chartOf(c));
  std::array<int, 3> at{60, 56, 51};
  for (int turn = 0; turn < 3; ++turn)
    for (int half = 0; half < 16; ++half) {
      const std::array<int, 3> was = at;
      const Six s = held(chordAt(64 + 2 * half), at);
      if (argc > 1 && !turn) std::printf("bridge bar %d.%d: %d %d %d\n", half / 2, half & 1, s[3], s[4], s[5]);
      ranges(s, 2, 2 * half);
      if (!(s[3] > s[4] && s[4] > s[5])) fail("trombones cross", 2, 2 * half, s[3]);
      for (int p = 0; p < 3; ++p) if (std::abs(at[size_t(p)] - was[size_t(p)]) > 4) fail("a trombone leaps", 2, 2 * half, at[size_t(p)]);
    }
  for (int bar = 0; bar < kBars; ++bar)
    for (double which : {0.1, 0.5, 0.9})
      for (bool heard : {false, true}) for (int chart = 0; chart < kCharts; ++chart) {
        const auto hits = hitsOf(bar, heard, which, chart);
        for (size_t i = 0; i < hits.size(); ++i) {
          const Hit& h = hits[i];
          if (h.at < 0 || h.at >= 4 || std::max({h.snare, h.hat, h.kick}) > 1) fail("a stroke's place or strength", bar >> 3, h.at, bar);
          if (h.hat > 0 && h.at != std::floor(h.at) && !(i > 0 && hits[i - 1].at == std::floor(h.at))) fail("an accent nobody set up", bar >> 3, h.at, bar);
          if (i > 0 && h.at == hits[i - 1].at) fail("two strokes at once", bar >> 3, h.at, bar);
        }
        if (!heard && (bar & 7) != 7 && !hits.empty()) fail("a stroke without the brass", bar >> 3, 0, bar);
      }
  for (double b = 0; b < 128; ++b) if (std::fabs(songAt(b + 1) - songAt(b)) > 2.1) fail("a step in the song's plan", int(b) >> 5, b, 0);
  std::printf("%d notes, %d wrong\n", notes, bad);
  return bad > 0;
}
