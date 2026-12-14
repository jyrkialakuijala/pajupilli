// Small offline helpers: pitch estimation (YIN) and WAV writing.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <vector>

namespace pajupilli {

// YIN pitch of x[0..n) between fmin and fmax. clarity: 1 - the normalised
// difference at the chosen lag (1 = perfectly periodic).
inline double estimatePitch(const float* x, int n, double fs, double fmin, double fmax,
                            double* clarity = nullptr) {
  if (clarity) *clarity = 0;
  const int tmin = std::max(2, int(fs / fmax)), tmax = std::min(n / 2, int(fs / fmin) + 1);
  const int w = n - tmax - 1;
  if (w <= 0 || tmin >= tmax) return 0;
  std::vector<double> d(tmax + 2, 0.0);
  for (int t = 1; t <= tmax + 1; ++t) {
    float s = 0;
    const float* __restrict a = x;
    const float* __restrict b = x + t;
    for (int i = 0; i < w; ++i) { const float e = a[i] - b[i]; s += e * e; }
    d[t] = double(s);
  }
  // Cumulative mean normalised difference.
  std::vector<double> dn(tmax + 2, 1.0);
  double run = 0;
  for (int t = 1; t <= tmax + 1; ++t) { run += d[t]; dn[t] = run > 0 ? d[t] * t / run : 1; }
  int best = -1;
  for (int t = tmin; t <= tmax; ++t)
    if (dn[t] < 0.15 && dn[t] <= dn[t - 1] && dn[t] <= dn[t + 1]) { best = t; break; }
  if (best < 0) {
    best = tmin;
    for (int t = tmin; t <= tmax; ++t) if (dn[t] < dn[best]) best = t;
  }
  const double a = dn[best - 1], b = dn[best], c = dn[best + 1];
  const double den = a - 2 * b + c;
  const double off = den != 0 ? 0.5 * (a - c) / den : 0;
  if (clarity) *clarity = 1 - b;
  return fs / (best + off);
}

inline double rms(const float* x, int n) {
  double s = 0;
  for (int i = 0; i < n; ++i) s += double(x[i]) * x[i];
  return n ? std::sqrt(s / n) : 0;
}

// x: interleaved if channels > 1.
inline bool writeWav(const char* path, const std::vector<float>& x, int fs, int channels = 1) {
  if (x.size() > (UINT32_MAX - 36) / 4) return false;
  FILE* f = std::fopen(path, "wb");
  if (!f) return false;
  const uint32_t data = uint32_t(x.size() * 4);
  auto u32 = [f](uint32_t v) { return std::fwrite(&v, 4, 1, f) == 1; };
  auto u16 = [f](uint16_t v) { return std::fwrite(&v, 2, 1, f) == 1; };
  bool ok = std::fwrite("RIFF", 1, 4, f) == 4 && u32(36 + data) && std::fwrite("WAVEfmt ", 1, 8, f) == 8 &&
            u32(16) && u16(3) && u16(uint16_t(channels)) && u32(fs) && u32(fs * 4 * channels) &&
            u16(uint16_t(4 * channels)) && u16(32) && std::fwrite("data", 1, 4, f) == 4 && u32(data) &&
            std::fwrite(x.data(), 4, x.size(), f) == x.size();
  ok = std::fclose(f) == 0 && ok;
  return ok;
}

}  // namespace pajupilli
