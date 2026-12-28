// The voicings of the whole chorus, checked: every instrument in its range, four different notes in a close chord, no semitone right under the
// melody (but in a passing chord's none can be), the melody on top. reeds_test show: prints them.
// g++ -std=c++17 -O1 -o build/reeds_test reeds_test.cc && build/reeds_test
#include <cstdio>
#include <cstring>

#include "barbershop.h"
#include "tune.h"

using namespace swing;
int main(int argc, char** argv) {
  const bool show = argc > 1 && std::strcmp(argv[1], "show") == 0;
  static const char* const kNames[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
  static const char* const kWays[] = {"unison", "close", "drop-2", "Miller"};
  constexpr int kLo[] = {50, 49, 49, 44, 44, 37}, kHi[] = {94, 81, 81, 76, 76, 69};
  int bad = 0, checked = 0;
  const auto wrong = [&](const Note& n, int how, const char* what) { ++bad, std::printf("bar %d beat %.1f, %s, melody %d: %s\n", int(n.at / 4) + 1, n.at - 4 * int(n.at / 4) + 1, kWays[how], n.key, what); };
  double end = 0;
  for (const Note& n : chorus()) {
    if (n.at < end - 1e-9) wrong(n, 0, "begins before the last one ends");
    end = n.at + n.len;
    for (int how = 0; how < kVoicings; ++how) {
      const Section s = voiced(n.key, chordAt(n.at), Voicing(how));
      int players = 0, top = 0;
      for (int k = 0; k < kReeds; ++k) {
        if (s[k] < 0) continue;
        ++players, top = std::max(top, s[k]);
        if (s[k] < kLo[k] || s[k] > kHi[k]) wrong(n, how, "out of an instrument's range");
        if (how != kUnison && s[k] == n.key - 1) wrong(n, how, "a semitone under the melody");
      }
      if (players != 5) wrong(n, how, "not five players");
      if (top != n.key) wrong(n, how, "the melody is not on top");
      if (how != kUnison)
        for (int a = 0; a < kReeds; ++a) for (int b = 0; b < a; ++b) if (s[a] >= 0 && s[a] == s[b]) wrong(n, how, "two on one note");
      ++checked;
      if (show && how == kMiller) {
        std::printf("%2d.%.1f %-2s%d ", int(n.at / 4) + 1, n.at - 4 * int(n.at / 4) + 1, kNames[chordAt(n.at).root], chordAt(n.at).quality);
        for (int k = 0; k < kReeds; ++k) if (s[k] >= 0) std::printf(" %s%d", kNames[s[k] % 12], s[k] / 12 - 1);
        std::puts("");
      }
    }
  }
  // The quartet: four different notes of four voices in their ranges, the bass lowest, the tenor highest.
  int low = 46;
  for (const Note& n : chorus()) {
    const Ring q = barbershop(n.key - 12, chordAt(n.at), low);
    low = q.key[kLowMan];
    bool ok = q.key[kTopTenor] > q.key[kLeadMan] && q.key[kTopTenor] > q.key[kFillMan] && low < q.key[kFillMan] && low < q.key[kLeadMan] && low >= 40 && q.key[kTopTenor] <= 75;
    for (int a = 0; a < kMen; ++a) for (int b = 0; b < a; ++b) ok &= (q.key[size_t(a)] - q.key[size_t(b)]) % 12 != 0;
    if (!ok) wrong(n, 0, "the quartet's chord");
    ++checked;
    if (show) std::printf("%2d.%.1f quartet %s%d %s%d %s%d %s%d\n", int(n.at / 4) + 1, n.at - 4 * int(n.at / 4) + 1, kNames[q.key[0] % 12], q.key[0] / 12 - 1, kNames[q.key[1] % 12], q.key[1] / 12 - 1, kNames[q.key[2] % 12], q.key[2] / 12 - 1, kNames[low % 12], low / 12 - 1);
  }
  if (end > 4 * kBars) std::puts("the tune is longer than its bars"), ++bad;
  std::printf("%d voicings, %d wrong\n", checked, bad);
  return bad != 0;
}
