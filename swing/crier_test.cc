// Every saying, slow and as fast as it is used, by a man and a woman: its vowels near their beats (most within 0.01 s; a small word between many consonants gives way), finite, over when it should be.
// g++ -O2 -std=c++17 crier_test.cc crier.cc build/native/puhuja/*.o -o build/crier_test
#include <cmath>
#include <cstdio>
#include "crier.h"
#include "sayings.h"
int main() {
  int bad = 0;
  for (int k = 0; k < swing::kSaid; ++k) {
    const swing::Saying& s = swing::kSayings[k];
    for (double beat : {0.65, std::fmax(0.27, swing::leastBeat(s))}) {
      swing::Crier c(7, swing::kThroats[k & 1 ? 0 : 2]);
      c.begin(k, beat, uint64_t(1000 + k));
      while (c.prepare(4800)) {}
      double off = 0, sum = 0;
      for (const auto& v : c.vowels()) off = std::fmax(off, std::fabs(v.at - v.beat) * beat);
      for (float v : c.sound()) sum += double(v) * v;
      const double long_ = double(c.sound().size()) / 48000 - swing::Crier::kLead, late = long_ - s.ends * beat;
      const bool ok = std::isfinite(sum) && sum > 100 && !c.vowels().empty() && off < 0.115 && late < 0.45;
      bad += !ok;
      std::printf("%s %-26s beat %.2f s: vowels within %3.0f ms, over %3.0f ms after its end\n", ok ? "ok " : "BAD", s.text, beat, 1000 * off, 1000 * late);
    }
  }
  return bad != 0;
}
