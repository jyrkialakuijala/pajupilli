// The layers giving way in many bands (32, 128 or 256, as wide as the ear's are, by the ERB scale) instead of five.
//
// Five FFT lengths at once, each for its own range, as in the owner's vocoder work: long windows where pitch has to be told apart,
// short ones where time has. Four frames overlap, and the ranges cross over in weights that add up to 1.
// 256 bands: that work's ladder, 4096 under 80 Hz, 2048 to 800, 1024 to 3000, 512 to 8000, 256 above.
// 128 bands: as Zimtohrli hears. Its channel is three leaky integrators of 1 / (13.8 w) s in a row, w Hz to the next channel; a Hann
//   window spreads as much in time at 33000 / w samples: 3300 at 80 Hz, 2000 at 250, 800 at 1000, 220 at 4000. So 2048 to 440 Hz,
//   1024 to 1120, 512 to 2330, 256 to 4950, 128 above; under 200 Hz that is quicker than the ear, to keep the kick's front.
// 32 bands: the same ladder at half the lengths.
//
// The FFTs make only what is taken away, and that is subtracted from the sound itself, delayed. So where nothing gives way the sound
// is the same to the sample, with no seam between the ranges; a mask in the FFT's place would colour all of it a little.
// The price is a delay, the longest window (21, 43 or 85 ms), for everything: the pattern stays in time with itself (step()'s others).
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

namespace beatbox {

class Fourier {  // complex, of a power of two, in place; Stockham's, by fours
 public:
  explicit Fourier(int n = 4) : n_(n), c_(n), s_(n), r_(n), i_(n) { for (int k = 0; k < n; ++k) c_[k] = float(std::cos(2 * M_PI * k / n)), s_[k] = float(-std::sin(2 * M_PI * k / n)); }
  void operator()(float* re, float* im) {
    float *a = re, *b = im, *c = r_.data(), *d = i_.data();
    int n = n_, s = 1;
    for (; n >= 4; n /= 4, s *= 4) {
      const int q = n / 4;
      for (int p = 0; p < q; ++p) {
        const float c1 = c_[p * s], s1 = s_[p * s], c2 = c_[2 * p * s], s2 = s_[2 * p * s], c3 = c_[3 * p * s], s3 = s_[3 * p * s];
        const float *a0 = a + s * p, *a1 = a0 + s * q, *a2 = a1 + s * q, *a3 = a2 + s * q, *b0 = b + s * p, *b1 = b0 + s * q, *b2 = b1 + s * q, *b3 = b2 + s * q;
        float *__restrict x = c + 4 * s * p, *__restrict y = d + 4 * s * p;
        for (int k = 0; k < s; ++k) {
          const float pr = a0[k] + a2[k], pi = b0[k] + b2[k], mr = a0[k] - a2[k], mi = b0[k] - b2[k], qr = a1[k] + a3[k], qi = b1[k] + b3[k], jr = b1[k] - b3[k], ji = a3[k] - a1[k];
          const float ur = mr + jr, ui = mi + ji, vr = pr - qr, vi = pi - qi, wr = mr - jr, wi = mi - ji;
          x[k] = pr + qr, y[k] = pi + qi;
          x[k + s] = c1 * ur - s1 * ui, y[k + s] = c1 * ui + s1 * ur;
          x[k + 2 * s] = c2 * vr - s2 * vi, y[k + 2 * s] = c2 * vi + s2 * vr;
          x[k + 3 * s] = c3 * wr - s3 * wi, y[k + 3 * s] = c3 * wi + s3 * wr;
        }
      }
      std::swap(a, c), std::swap(b, d);
    }
    if (n == 2) {
      for (int k = 0; k < s; ++k) c[k] = a[k] + a[k + s], d[k] = b[k] + b[k + s], c[k + s] = a[k] - a[k + s], d[k + s] = b[k] - b[k + s];
      std::swap(a, c), std::swap(b, d);
    }
    if (a != re) std::copy(a, a + n_, re), std::copy(b, b + n_, im);
  }

 private:
  int n_;
  std::vector<float> c_, s_, r_, i_;
};

class ManyBands {
 public:
  static constexpr int kPoints = 48;  // of the curves for the page
  struct Ask { const float *bass, *synth, *under; float back, glue; };  // octaves to give in the five bands (Way); the drums' release a sample; Glue
  int bands = 0, delay = 0;
  float bassCurve[kPoints] = {}, synthCurve[kPoints] = {};         // dB, along the ERB scale from 20 Hz to 20 kHz
  float bassGives[5] = {}, underDrums[5] = {}, underBass[5] = {};  // octaves: the most in each of the five

  void set(int count) {
    bands = count, t_ = 0;
    if (!count) { delay = 0; return; }
    const int longest = count >= 256 ? 4096 : count >= 128 ? 2048 : 1024;
    delay = longest;
    for (auto& r : ring_) r.assign(kRing, 0.0f);
    level_.clear();
    static constexpr double kLadder[2][5] = {{440, 1120, 2330, 4950, 1e9}, {80, 800, 3000, 8000, 1e9}};
    const double* kTo = kLadder[count >= 256];
    for (int l = 0; l < 5; ++l) level_.push_back(Level(longest >> l, l ? kTo[l - 1] : 0, kTo[l], count, l));
    re_.resize(longest), im_.resize(longest), sr_.resize(longest), si_.resize(longest);
  }
  int told() const {  // the bands that are really apart: below, one is never less than a bin
    int n = 0;
    for (const Level& v : level_) for (const Band& b : v.band) n += b.at >= v.from && b.at < v.to;
    return n;
  }
  // One sample: the drums to give way to; the bass and the synth (mid, side), which come back delayed and having given way; and all
  // else that has to stay in time with them, delayed as they are.
  template <int M> void step(const Ask& ask, float drums, float* b, float* m, float* sd, float* (&others)[M]) {
    static_assert(M <= kOthers);
    const int w = t_ & (kRing - 1);
    ring_[0][w] = drums, ring_[1][w] = *b, ring_[2][w] = *m, ring_[3][w] = *sd;
    for (int k = 0; k < M; ++k) ring_[7 + k][w] = *others[k];
    ++t_;
    for (Level& v : level_) if (((t_ + v.shift) & (v.hop - 1)) == 0) frame(v, ask);
    const int r = (t_ - delay) & (kRing - 1);
    float* out[3] = {b, m, sd};
    for (int k = 0; k < 3; ++k) *out[k] = ring_[1 + k][r] - ring_[4 + k][r], ring_[4 + k][r] = 0;
    for (int k = 0; k < M; ++k) *others[k] = ring_[7 + k][r];
    if (t_ >= 1 << 30) t_ -= 1 << 29;  // (a multiple of the ring and of every hop)
  }

 private:
  static constexpr int kRing = 8192, kOthers = 10;
  static double erb(double hz) { return 21.4 * std::log10(1 + 0.00437 * hz); }
  static double hertz(double e) { return (std::pow(10, e / 21.4) - 1) / 0.00437; }
  struct Band { int a, b; float at, place; float drums = 0, bass = 0, synth = 0, gb = 0, gs = 0; };  // bins a .. b - 1; its middle, Hz, and that among the five bands
  struct Level {
    int n, hop, shift, lo, hi;
    double from, to;
    Fourier fft;
    std::vector<float> win, weight, part;  // the window; what of each bin is this range's; where it is between two bands
    std::vector<int> of;
    std::vector<Band> band;
    Level(int size, double f0, double f1, int count, int l) : n(size), hop(size / 4), shift(l == 0 ? 128 : l == 1 ? 384 : 0), lo(size), hi(0), from(f0), to(f1), fft(size), win(size), weight(size / 2 + 1), part(size / 2 + 1), of(size / 2 + 1) {
      const double bin = 48000.0 / n;
      for (int k = 0; k < n; ++k) win[k] = float(0.5 - 0.5 * std::cos(2 * M_PI * k / n));
      auto under = [](double f, double edge) { if (edge > 1e8) return 1.0; if (edge <= 0) return 0.0; const double x = std::clamp(std::log2(std::max(f, 1e-3) / edge) + 0.5, 0.0, 1.0); return 0.5 + 0.5 * std::cos(M_PI * x); };
      for (int k = 0; k <= n / 2; ++k) { weight[k] = float(under(k * bin, f1) - under(k * bin, f0)); if (weight[k] > 1e-4f) lo = std::min(lo, k), hi = std::max(hi, k + 1); }
      const double wide = 0.318 * 128 / count;  // (Zimtohrli's 128 channels are so far apart, ERB)
      for (int a = lo, i = int(erb(lo * bin) / wide); a < hi; ++i) {
        const int b = std::min(hi, int(std::lround(hertz((i + 1) * wide) / bin)));
        if (b <= a) continue;
        Band x{};
        x.a = a, x.b = b, x.at = float((a + b - 1) * 0.5 * bin), a = b;
        static constexpr double kMiddle[5] = {65, 255, 1000, 3460, 11000};
        int j = 0;
        while (j < 3 && x.at > kMiddle[j + 1]) ++j;
        x.place = float(j + std::clamp(std::log(std::max<double>(x.at, 1) / kMiddle[j]) / std::log(kMiddle[j + 1] / kMiddle[j]), 0.0, 1.0));
        band.push_back(x);
      }
      for (int k = lo, j = 0; k < hi; ++k) {
        while (j + 2 < int(band.size()) && k * bin >= band[j + 1].at) ++j;
        of[k] = j, part[k] = band.size() < 2 ? 0 : float(std::clamp((k * bin - band[j].at) / (band[j + 1].at - band[j].at), 0.0, 1.0));
      }
    }
  };
  static float along(const float* five, float place) { const int j = std::min(int(place), 3); return five[j] + (place - j) * (five[j + 1] - five[j]); }

  void frame(Level& v, const Ask& ask) {
    const int n = v.n, mask = kRing - 1, from = t_ - n;
    float *__restrict zr = re_.data(), *__restrict zi = im_.data(), *__restrict sr = sr_.data(), *__restrict si = si_.data();
    float loud = 0;
    for (int k = 0; k < n; ++k) { const int r = (from + k) & mask; zr[k] = v.win[k] * ring_[0][r], zi[k] = v.win[k] * ring_[1][r], sr[k] = v.win[k] * ring_[2][r], si[k] = v.win[k] * ring_[3][r]; loud = std::max(loud, std::max(std::fabs(zi[k]), std::max(std::fabs(sr[k]), std::fabs(si[k])))); }
    const bool quiet = loud < 1e-6f;
    v.fft(zr, zi);
    if (!quiet) v.fft(sr, si);
    const float fall = float(1 - std::exp(-v.hop * ask.back)), own = float(1 - std::exp(-v.hop / (0.06 * 48000))), size = 1 / float(n);
    float most = 0;
    for (Band& b : v.band) {
      float d = 0, e = 0, s = 0;
      for (int k = b.a; k < b.b; ++k) {
        const int j = (n - k) & (n - 1);
        const float ar = zr[k] + zr[j], ai = zi[k] - zi[j], br = zi[k] + zi[j], bi = zr[j] - zr[k];  // (twice the drums' and the bass's)
        d += ar * ar + ai * ai, e += br * br + bi * bi;
        if (!quiet) s += 2 * (sr[k] * sr[k] + si[k] * si[k] + sr[j] * sr[j] + si[j] * si[j]);
      }
      d = size * std::sqrt(d), e = size * std::sqrt(e), s = size * std::sqrt(s);
      b.drums = std::max(d, b.drums - fall * (b.drums - d)), b.bass = std::max(e, b.bass - own * (b.bass - e)), b.synth = std::max(s, b.synth - own * (b.synth - s));
      auto clash = [](float over, float self) { const float a = 4 * over * over; return a / (a + self * self + 1e-9f); };
      const float gb = along(ask.bass, b.place) * clash(b.drums, b.bass), u = along(ask.synth, b.place) * clash(b.drums, b.synth), w = along(ask.under, b.place) * clash(0.5f * b.bass, b.synth), gs = std::max(u, w);
      b.gb = 1 - std::exp2(-ask.glue * gb), b.gs = 1 - std::exp2(-ask.glue * gs);
      most = std::max(most, std::max(b.gb, b.gs));
      if (b.at >= v.from && b.at < v.to) {
        const int f = std::min(4, int(b.place + 0.5f)), p = std::clamp(int((erb(b.at) - erb(20)) / (erb(20000) - erb(20)) * (kPoints - 1) + 0.5), 0, kPoints - 1);
        float* told[3] = {&bassGives[f], &underDrums[f], &underBass[f]};
        const float now[3] = {gb, u, w};
        for (int k = 0; k < 3; ++k) *told[k] = std::max(now[k], *told[k] * (1 - 0.5f * own));
        bassCurve[p] = 6.02f * ask.glue * gb, synthCurve[p] = 6.02f * ask.glue * gs;
      }
    }
    if (quiet || most < 1e-4f) return;
    // What is taken away, back in time (an inverse is a forward one with its two parts exchanged).
    tr_.assign(n, 0.0f), ti_.assign(n, 0.0f), ur_.assign(n, 0.0f), ui_.assign(n, 0.0f);
    for (int k = v.lo; k < v.hi; ++k) {
      const Band &x = v.band[v.of[k]], &y = v.band[std::min<int>(v.of[k] + 1, int(v.band.size()) - 1)];
      const float gb = v.weight[k] * (x.gb + v.part[k] * (y.gb - x.gb)), gs = v.weight[k] * (x.gs + v.part[k] * (y.gs - x.gs));
      const int j = (n - k) & (n - 1);
      const float br = 0.5f * gb * (zi[k] + zi[j]), bi = 0.5f * gb * (zr[j] - zr[k]);
      tr_[k] = br, ti_[k] = bi, tr_[j] = br, ti_[j] = -bi;
      ur_[k] = gs * sr[k], ui_[k] = gs * si[k];
      if (j != k) ur_[j] = gs * sr[j], ui_[j] = gs * si[j];
      else ti_[k] = 0;
    }
    v.fft(ti_.data(), tr_.data()), v.fft(ui_.data(), ur_.data());
    const float by = 1 / (1.5f * n);  // (the window twice, four frames over each other: 1.5)
    for (int k = 0; k < n; ++k) { const int r = (from + k) & mask; const float g = by * v.win[k]; ring_[4][r] += g * tr_[k], ring_[5][r] += g * ur_[k], ring_[6][r] += g * ui_[k]; }
  }

  int t_ = 0;
  std::vector<float> ring_[7 + kOthers], re_, im_, sr_, si_, tr_, ti_, ur_, ui_;
  std::vector<Level> level_;
};

}  // namespace beatbox
