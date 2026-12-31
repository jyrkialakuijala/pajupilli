// The shouted lines held against what they should be: every voice in every line, slow and fast, is finite, speaks by its first word, is done soon after its last,
// has no mean, and is silent before and after. g++ -O2 -std=c++17 shout_test.cc ../src/singer.cc ../src/vibwheel.cc
#include <cstdio>
#include "shout.h"
int main() {
  int bad = 0;
  for (int line = 0; line < swing::kLines; ++line) for (double beat : {60 / 80.0, 60 / 150.0, 60 / 240.0}) for (bool woman : {false, true}) {
    swing::Shouter s(uint64_t(100 + 2 * line), uint64_t(101 + 2 * line), woman ? 15.2 : 17.3, woman, woman ? 370 : 200);
    const auto& said = swing::lineOf(line);
    std::vector<float> x(size_t((3 * beat + 1) * 48000) / 32 * 32);
    s.start(line, beat);
    for (size_t k = 0; k < x.size(); k += 32) if (s.heard()) s.add(&x[k], 32, 1);
    const double first = said.front().at * beat, last = (said.back().at + said.back().len) * beat;
    double peak = 0, sum = 0, word = 0, early = 0, late = 0;
    for (size_t k = 0; k < x.size(); ++k) {
      const double t = double(k) / 48000, p = std::fabs(x[k]);
      peak = std::fmax(peak, p), sum += x[k];
      if (t < first - 0.12) early = std::fmax(early, p);
      if (t > first && t < first + 0.1) word = std::fmax(word, p);
      if (t > last + 0.35) late = std::fmax(late, p);
    }
    const bool ok = std::isfinite(sum) && peak > 3 && peak < 60 && word > 0.15 * peak && early < 0.01 * peak && late < 0.01 * peak && std::fabs(sum) < 0.005 * peak * double(x.size()) && !s.heard();
    bad += !ok;
    std::printf("%s line %d, %3.0f a minute, %s: peak %.1f, first word %.2f of it, before %.4f, after %.4f, mean %.5f\n", ok ? "ok " : "BAD", line, 60 / beat, woman ? "she" : "he ", peak, word / peak, early / peak, late / peak, sum / double(x.size()) / peak);
  }
  return bad != 0;
}
