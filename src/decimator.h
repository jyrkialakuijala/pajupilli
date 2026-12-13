// A decimating low-pass: a circuit run at os x the output rate (its oscillators' resets, its
// shapers' curves make content far past the output's Nyquist) brought back to the output rate.
// A Kaiser-windowed sinc, linear phase: flat to 20 kHz, 80 dB down from 28 kHz (what lies
// between 24 and 28 kHz folds into 20-24 kHz, above hearing). os 2: 61 taps (0.31 ms), os 4: 121.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace pajupilli {

// The low-pass at os x fsOut (unity gain at DC, an odd length: its delay (n - 1) / 2 fast samples).
// stopHz > 0: flat to passHz, 80 dB down from stopHz instead (stopHz at fsOut / 2: nothing folds back
// even above 20 kHz; the transition half as wide, twice the taps).
inline std::vector<double> decimatorTaps(int os, double fsOut, double passHz = 0, double stopHz = 0) {
  auto i0 = [](double x) {
    double s = 1, t = 1;
    for (int k = 1; k < 30; ++k) {
      t *= (x / (2 * k)) * (x / (2 * k));
      s += t;
    }
    return s;
  };
  const bool edges = stopHz > 0 && passHz > 0 && passHz < stopHz;
  const double fsIn = os * fsOut, A = 80, dw = 2 * M_PI * (edges ? stopHz - passHz : 8000) / fsIn;
  int n = int(std::ceil((A - 8) / (2.285 * dw))) + 1;
  n |= 1;
  const double beta = 0.1102 * (A - 8.7), fc = edges ? 0.5 * (passHz + stopHz) / fsIn : 0.5 * fsOut / fsIn, c = 0.5 * (n - 1);
  std::vector<double> h(n, 0.0);
  double sum = 0;
  for (int i = 0; i < n; ++i) {
    const double t = i - c, r = t / c;
    const double s = t == 0 ? 2 * fc : std::sin(2 * M_PI * fc * t) / (M_PI * t);
    h[i] = s * i0(beta * std::sqrt(std::max(0.0, 1 - r * r)));
    sum += h[i];
  }
  for (double& v : h) v /= sum;
  return h;
}

class Decimator {
 public:
  void init(int os, double fsOut, double passHz = 0, double stopHz = 0) {
    os_ = std::max(1, os);
    if (os_ == 1) return;
    h_ = decimatorTaps(os_, fsOut, passHz, stopHz);
    buf_.assign(2 * h_.size(), 0.0);
    pos_ = 0;
  }
  int taps() const { return int(h_.size()); }
  // One input at the fast rate.
  void put(double x) {
    const int n = int(h_.size());
    if (n == 0) return;
    buf_[pos_] = buf_[pos_ + n] = x;
    if (++pos_ == n) pos_ = 0;
  }
  // The output now (after os_ puts): the newest n inputs through the filter.
  double out() const {
    const int n = int(h_.size());
    if (n == 0) return 0;
    const double* x = buf_.data() + pos_;  // oldest .. newest
    double s = 0;
    for (int i = 0; i < n; ++i) s += h_[i] * x[i];
    return s;
  }
  void reset() { std::fill(buf_.begin(), buf_.end(), 0.0); }

 private:
  int os_ = 1, pos_ = 0;
  std::vector<double> h_, buf_;
};

// Twice the rate: each input gives two outputs (zeros between the inputs, the same low-pass, x2),
// for a curve run at 2x between this and a Decimator(2): together (n - 1) / 2 output samples late
// (61 taps: 30, 0.625 ms at 48 kHz).
class Interp2 {
 public:
  void init(double fsOut) {
    h_ = decimatorTaps(2, fsOut);
    const int n = int(h_.size()), m = (n + 1) / 2;
    buf_.assign(2 * m, 0.0);
    pos_ = 0;
  }
  int delay() const { return int(h_.size()) - 1; }  // (both: in fast samples, twice the output's)
  void put(double x, double& a, double& b) {
    const int n = int(h_.size()), m = (n + 1) / 2;
    buf_[pos_] = buf_[pos_ + m] = x;
    if (++pos_ == m) pos_ = 0;
    // buf_[pos_ + m - 1 - j] is the input j back; the even taps on the even outputs, the odd on the odd.
    const double* x0 = buf_.data() + pos_ + m - 1;
    double s0 = 0, s1 = 0;
    for (int j = 0; 2 * j < n; ++j) s0 += h_[2 * j] * x0[-j];
    for (int j = 0; 2 * j + 1 < n; ++j) s1 += h_[2 * j + 1] * x0[-j];
    a = 2 * s0;
    b = 2 * s1;
  }
  void reset() { std::fill(buf_.begin(), buf_.end(), 0.0); }

 private:
  int pos_ = 0;
  std::vector<double> h_, buf_;
};

}  // namespace pajupilli
