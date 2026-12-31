// Finger snaps held against what they should be: every hand's peak when it lands, its pitch, how soon it is gone, no mean. g++ -O1 -std=c++17 snap_test.cc ../src/rng.cc
#include <cstdio>
#include <vector>
#include "snap.h"
int main() {
  int bad = 0;
  for (int h = 0; h < 5; ++h) for (double level : {0.25, 1.0}) {
    swing::Fingers f(uint64_t(100 + h), h / 4.0); f.snap(level);
    std::vector<float> x(4800); for (size_t k = 0; k < x.size(); k += 32) f.add(&x[k], 32, 1);
    double peak = 0, sum = 0, all = 0, late = 0, best = 0, hz = 0; size_t at = 0;
    for (size_t k = 0; k < x.size(); ++k) { if (std::fabs(x[k]) > peak) peak = std::fabs(x[k]), at = k; sum += x[k], all += x[k] * x[k]; if (k > 336 + 960) late += x[k] * x[k]; }
    for (double w = 200; w < 9000; w += 20) { double c = 0, s = 0; for (size_t k = 0; k < x.size(); ++k) c += x[k] * std::cos(2 * M_PI * w * k / 48000), s += x[k] * std::sin(2 * M_PI * w * k / 48000); if (c * c + s * s > best) best = c * c + s * s, hz = w; }
    const bool ok = std::isfinite(all) && at > 300 && at < 400 && hz > 1500 && hz < 3800 && late < 0.01 * all && std::fabs(sum) < 0.02 * peak * 480; bad += !ok;
    std::printf("%s hand %d level %.2f: peak %.3f Pa at %.2f ms, %.0f Hz, after 20 ms %.1f dB, sum %.3f\n", ok ? "ok " : "BAD", h, level, peak, at / 48.0, hz, 10 * std::log10(late / all + 1e-12), sum);
  }
  return bad != 0;
}
