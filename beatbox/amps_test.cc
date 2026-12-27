// Checks the valve amplifiers (amps.h): their harmonics by Drive, the loudness kept, the cost. With an argument prints the feed each needs.
// g++ -O2 -std=c++17 -o build/amps_test amps_test.cc ../src/{guitaramp,bassspeaker,heard}.cc && build/amps_test
#include <chrono>
#include <cstdio>
#include <vector>

#include "amps.h"

using namespace beatbox;
constexpr double kFs = 48000;
static const char* const kNames[] = {"none", "clean combo", "British 30 W", "crunch stack", "high gain", "bass stack", "flip-top"};
static int failed = 0;
static double tone(const std::vector<float>& x, double hz) { double a = 0, b = 0; for (size_t i = 0; i < x.size(); ++i) a += x[i] * std::cos(2 * M_PI * hz * double(i) / kFs), b += x[i] * std::sin(2 * M_PI * hz * double(i) / kFs); return std::hypot(a, b) / double(x.size()) * 2; }
static double dirt(const std::vector<float>& x, double hz) { double s = 0; for (int k = 2; k <= 12; ++k) s += std::pow(tone(x, k * hz), 2); return std::sqrt(s) / tone(x, hz); }
static double power(const std::vector<float>& x) { double s = 0; for (float v : x) s += v * v; return s / double(x.size()); }

int main(int argc, char**) {
  for (int k = 1; k < kAmpKinds; ++k) {
    if (argc > 1) {  // the feed at which a sine at 0.316 is a tenth harmonics
      double lo = 1e-4, hi = 30;
      for (int t = 0; t < 22; ++t) {
        const double by = std::sqrt(lo * hi);
        pajupilli::GuitarAmp a(kFs, ampOf(k));
        a.connect({1e-3, 600, 100e-12, 1e6}, 100e-12);
        std::vector<float> y;
        for (int i = 0; i < 48000; ++i) { const float v = a.process(float(by * 0.316 * std::sin(2 * M_PI * 200 * i / kFs))); if (i >= 24000) y.push_back(v); }
        (dirt(y, 200) > 0.1 ? hi : lo) = by;
      }
      std::printf("%s %.4g\n", kNames[k], lo);
      continue;
    }
    double d[3], off = 0, cost = 0;
    for (int t = 0; t < 3; ++t) {
      Amp a(kFs);
      a.set(k);
      std::vector<float> x(96000), in(48000);
      for (size_t i = 0; i < x.size(); ++i) x[i] = float(0.316 * std::sin(2 * M_PI * 200 * double(i) / kFs));
      std::copy(x.begin() + 48000, x.end(), in.begin());
      const auto t0 = std::chrono::steady_clock::now();
      for (size_t i = 0; i < x.size(); i += 128) a.process(&x[i], int(std::min<size_t>(128, x.size() - i)), 0.5f * float(t), 1);
      cost = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count() / 2;
      const std::vector<float> y(x.begin() + 48000, x.end());
      d[t] = dirt(y, 200), off = std::max(off, std::fabs(10 * std::log10(power(y) / power(in))));
    }
    const bool ok = d[0] < 0.05 && d[1] > 0.06 && d[1] < 0.16 && d[2] > 0.2 && off < 0.5;
    failed += !ok;
    std::printf("%s %s: %.1f, %.0f and %.0f %% harmonics at Drive 0, 0.5 and 1, loudness within %.2f dB, %.1f %% of real time here\n", ok ? "ok  " : "FAIL", kNames[k], 100 * d[0], 100 * d[1], 100 * d[2], off, 100 * cost);
  }
  return failed ? 1 : 0;
}
