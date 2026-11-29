// A reverberation plate as a studio's aux return (the riff guitarist's: research/riff_guitar.md): a thin
// steel sheet's bending modes (2 x 1 m, 0.5 mm, its edges held), dense and even over the frequency,
// driven at one point and heard at two; fed the part's own sound (its two channels' mean) late by the
// pre-delay, its return without the low mids and the fizz. And a slapback beside it: one quiet repeat,
// its two sides 6 ms apart. The lead singer's plate (src/jazzsinger.cc) is the same sheet, its own.
#pragma once

#include <cmath>
#include <vector>

namespace pajupilli {

class SteelPlate {
 public:
  struct Spec { double fs = 48000, t60 = 0.8, preDelay = 0.032, sendDb = -17, lowHz = 300, highHz = 5000, slapDb = -99, slap = 0.095; };
  explicit SteelPlate(const Spec& s) {
    const double A = 2.0, B = 1.0, h = 0.5e-3, E = 2.0e11, rho = 7850, nu = 0.3;
    const double K = 0.5 * M_PI * h * std::sqrt(E / (12 * rho * (1 - nu * nu)));  // f = K ((m / A)^2 + (n / B)^2)
    const double dx = 0.47, dy = 0.42, lx = 0.21, ly = 0.71, rx = 0.81, ry = 0.29;
    const double top = 1.4 * s.highHz, bottom = 0.6 * s.lowHz;
    double el = 0, er = 0;
    for (int m = 1; m < 400; ++m)
      for (int n = 1; n < 200; ++n) {
        const double f = K * (double(m) * m / (A * A) + double(n) * n / (B * B));
        if (f < bottom || f > top) continue;
        const double colour = f * f / (f * f + s.lowHz * s.lowHz) / std::sqrt(1 + std::pow(f / s.highHz, 6));
        const double t60 = s.t60 / (1 + std::pow(f / 5000, 1.2));
        const double r = std::exp(-6.91 / (t60 * s.fs)), w = 2 * M_PI * f / s.fs;
        const double pd = std::sin(m * M_PI * dx) * std::sin(n * M_PI * dy);
        const double pl = std::sin(m * M_PI * lx) * std::sin(n * M_PI * ly), pr = std::sin(m * M_PI * rx) * std::sin(n * M_PI * ry);
        if (std::fabs(pd) < 0.05) continue;
        a1_.push_back(float(2 * r * std::cos(w)));
        a2_.push_back(float(-r * r));
        b_.push_back(float(std::sin(w) * pd * colour));
        cl_.push_back(float(pl));
        cr_.push_back(float(pr));
        const double e = (pd * colour) * (pd * colour) / (2 * (1 - r * r));
        el += e * pl * pl;
        er += e * pr * pr;
      }
    // (Each side's impulse response of unit energy, times the send.)
    const double send = std::pow(10.0, s.sendDb / 20);
    for (float& v : cl_) v *= float(send / std::sqrt(std::max(el, 1e-20)));
    for (float& v : cr_) v *= float(send / std::sqrt(std::max(er, 1e-20)));
    y1_.assign(a1_.size(), 0.0f);
    y2_.assign(a1_.size(), 0.0f);
    pre_ = size_t(std::max(1.0, s.preDelay * s.fs));
    slapL_ = size_t(s.slap * s.fs);
    slapR_ = size_t((s.slap + 0.006) * s.fs);
    slap_ = s.slapDb > -90 ? float(std::pow(10.0, s.slapDb / 20)) : 0.0f;
    line_.assign(std::max(pre_, slapR_) + 1, 0.0f);
  }
  // Its return and the slapback of the part's two channels (inL, inR) added to l, r.
  void add(const float* inL, const float* inR, float* l, float* r, int n) {
    const int modes = int(a1_.size());
    const size_t size = line_.size();
    for (int i = 0; i < n; ++i) {
      line_[at_] = 0.5f * (inL[i] + inR[i]);
      auto tap = [&](size_t d) { return line_[(at_ + size - d) % size]; };
      const float x = tap(pre_);
      float sl = 0, sr = 0;
      const float *a1 = a1_.data(), *a2 = a2_.data(), *b = b_.data(), *cl = cl_.data(), *cr = cr_.data();
      float *y1 = y1_.data(), *y2 = y2_.data();
      for (int k = 0; k < modes; ++k) {
        const float y = a1[k] * y1[k] + a2[k] * y2[k] + b[k] * x;
        y2[k] = y1[k];
        y1[k] = y;
        sl += cl[k] * y;
        sr += cr[k] * y;
      }
      l[i] += sl + (slap_ > 0 ? slap_ * tap(slapL_) : 0.0f);
      r[i] += sr + (slap_ > 0 ? slap_ * tap(slapR_) : 0.0f);
      if (++at_ == size) at_ = 0;
    }
  }
  int modes() const { return int(a1_.size()); }

 private:
  std::vector<float> a1_, a2_, b_, cl_, cr_, y1_, y2_, line_;
  size_t at_ = 0, pre_ = 1, slapL_ = 1, slapR_ = 1;
  float slap_ = 0;
};

}  // namespace pajupilli
