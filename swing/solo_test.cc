// A thousand solos against the rules in solo.h: in range, no two notes at once, the holes and the bridge's pickup free, long notes on their chords, each
// solo another one and the same again from its seed. solo_test [show SEED]
#include <cstdio>
#include <cstdlib>
#include <set>

#include "solo.h"

int main(int argc, char** argv) {
  using namespace swing;
  const std::vector<Note> tune = chorus();
  static const char* const kNames[] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};
  if (argc > 2) {
    pajupilli::Rng die(uint64_t(std::atoll(argv[2])));
    for (const Note& n : soloOver(tune, die)) std::printf("%s%s%d(%g@%g)", n.first ? "\n" : " ", kNames[n.key % 12], n.key / 12 - 1, n.len, n.at);
    return std::puts(""), 0;
  }
  int wrong = 0, notes = 0, outside = 0, leaps = 0, same = 0, heavy = 0;
  const auto fail = [&](const char* what, int seed, double at) { if (++wrong < 20) std::printf("seed %d, beat %g: %s\n", seed, at, what); };
  std::set<std::vector<int>> all;
  for (int seed = 1; seed <= 1000; ++seed) {
    pajupilli::Rng die{uint64_t(seed)}, again{uint64_t(seed)};
    const std::vector<Note> s = soloOver(tune, die), t = soloOver(tune, again);
    std::vector<int> keys;
    for (size_t i = 0; i < s.size(); ++i) {
      const Note& n = s[i];
      keys.push_back(n.key), ++notes;
      if (n.key != t[i].key) fail("not the same again", seed, n.at);
      if (n.key < kSoloLeast || n.key > kSoloMost) fail("out of range", seed, n.at);
      if (i && n.at < s[i - 1].at + s[i - 1].len - 1e-9) fail("two notes at once", seed, n.at);
      if (n.at + n.len > 28 && n.at < 30) fail("in the first hole", seed, n.at);
      if (n.at + n.len > 60) fail("in the last hole", seed, n.at);
      const Chord c = chordAt(n.at + 128), after = chordAt(n.at + 128.5);
      if (n.len >= 1 && n.at > 7.5) ++heavy, outside += improvised::sits(n.key, c, 0) > 0.7 && improvised::sits(n.key, after, 0) > 0.7;
      if (i && !n.first) leaps += std::abs(n.key - s[i - 1].key) > 7, same += n.key == s[i - 1].key;
    }
    all.insert(keys);
  }
  if (all.size() < 1000) fail("two solos alike", 0, 0);
  if (outside > 0.02 * heavy) fail("long notes off their chords", 0, 0);
  std::printf("1000 solos, %d notes, %d wrong; long notes outside the chord %.1f %%, leaps over a fifth %.1f %%, repeated keys %.1f %%\n", notes, wrong, 100.0 * outside / heavy, 100.0 * leaps / notes, 100.0 * same / notes);
  return wrong > 0;
}
