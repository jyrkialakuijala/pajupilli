#include "membrane.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <mutex>

#include "rng.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRho = 1.2, kC = 343.0;
constexpr int kMemRadii = 96;  // must match Membrane::kRadii

double urand(Rng& r) { return r.unit(); }  // 0 .. 1

struct BesselZero {
  double j, j1;
  float tab[kMemRadii + 1];
};

struct BesselRow {
  double x = 0, y = 0;
  bool init = false;
  std::vector<BesselZero> zeros;
};

// The zeros of J_m and their normalized radial shapes J_m(j_mn r / R) are pure mathematical constants:
// compute lazily once per m and reuse across every Membrane constructed in the process.
void besselZerosFor(int m, double jmax, std::vector<BesselZero>& out) {
  static std::mutex mu;
  static std::vector<BesselRow> rows;
  std::lock_guard<std::mutex> lk(mu);
  if (m >= int(rows.size())) rows.resize(size_t(m + 1));
  BesselRow& row = rows[m];
  if (!row.init) {
    row.x = std::max(m + 0.5, 0.5);
    row.y = std::cyl_bessel_j(double(m), row.x);
    row.init = true;
  }
  while (row.x + 0.05 < jmax + 0.05) {
    const double x = row.x + 0.05;
    const double y = std::cyl_bessel_j(double(m), x);
    if ((row.y < 0) != (y < 0)) {
      double a = row.x, b = x, ya = row.y;
      for (int it = 0; it < 50; ++it) {
        const double mid = 0.5 * (a + b), ym = std::cyl_bessel_j(double(m), mid);
        if ((ya < 0) != (ym < 0)) b = mid; else { a = mid; ya = ym; }
      }
      BesselZero z;
      z.j = 0.5 * (a + b);
      z.j1 = std::cyl_bessel_j(double(m + 1), z.j);
      for (int i = 0; i <= kMemRadii; ++i)
        z.tab[i] = float(std::cyl_bessel_j(double(m), z.j * i / kMemRadii));
      row.zeros.push_back(z);
    }
    row.x = x;
    row.y = y;
  }
  out.clear();
  for (const BesselZero& z : row.zeros) {
    if (z.j <= jmax) out.push_back(z);
    else break;
  }
}
}  // namespace

Membrane::Membrane(double fs, const HeadSpec& spec) : spec_(spec), fs_(fs), dt_(1 / fs) {
  static_assert(kMemRadii == kRadii, "kMemRadii must match Membrane::kRadii");
  const double R = spec.radius, c = std::sqrt(spec.tension / spec.sigma);
  const double jmax = 2 * kPi * spec.top * R / c;
  struct Mode { double f; int m, fam, kind; double norm, vol, c0, s0; int n; double split; };
  std::vector<Mode> modes;
  std::vector<BesselZero> zeros;
  // (a registered seed is whole as it is; its low half alone gave the kick's, the timpani's, the hand drums' and the
  // snare's heads the same few numbers, one stream between them, until 2026-12-20, lens review Tb9f63b05)
  Rng rng(spec.seed >> 32 ? spec.seed : streamSeed(Stream::kMembrane, uint32_t(spec.seed)));
  int fam = 0;
  for (int m = 0;; ++m) {
    // The zeros of J_m up to jmax (the first lies above m).
    besselZerosFor(m, jmax, zeros);
    if (zeros.empty()) {
      if (m > jmax) break;
      continue;
    }
    maxM_ = m;
    for (size_t zi = 0; zi < zeros.size(); ++zi) {
      const double j = zeros[zi].j;
      const int nc = int(zi) + 1;
      const double f0 = j * c / (2 * kPi * R);
      const double j1 = zeros[zi].j1;
      double mass = spec.sigma * kPi * R * R * j1 * j1 * (m == 0 ? 1.0 : 0.5);
      double vol = 0, f = f0;
      if (m == 0) {
        vol = 2 * kPi * R * R * j1 / j;  // the shape's integral over the head
        const double share = vol / (kPi * R * R);
        const double air = spec.airMass * (8.0 / 3) * kRho * R * R * R * share * share;
        f = f0 * std::sqrt(mass / (mass + air));
        mass += air;
      }
      tab_.resize(size_t(fam + 1) * (kRadii + 1));
      std::memcpy(&tab_[size_t(fam) * (kRadii + 1)], zeros[zi].tab, sizeof(zeros[zi].tab));
      const double nrm = 1 / std::sqrt(mass);
      if (m == 0) {
        modes.push_back({f, 0, fam, 0, nrm, vol * nrm, 1, 0, nc, 1});
      } else {
        const double th0 = 2 * kPi * urand(rng), d = spec.split * urand(rng);
        modes.push_back({f * (1 - 0.5 * d), m, fam, 1, nrm, 0, std::cos(m * th0), std::sin(m * th0), nc, 1 - 0.5 * d});
        modes.push_back({f * (1 + 0.5 * d), m, fam, 2, nrm, 0, std::cos(m * th0), std::sin(m * th0), nc, 1 + 0.5 * d});
      }
      ++fam;
    }
  }
  std::sort(modes.begin(), modes.end(), [](const Mode& a, const Mode& b) { return a.f < b.f; });
  n_ = int(modes.size());
  const int pad = (n_ + 15) / 16 * 16;
  freq_.resize(n_);
  m_.resize(n_); fam_.resize(n_); kind_.resize(n_); nc_.resize(n_); split_.resize(n_); massX_.assign(n_, 1.0);
  norm_.assign(pad, 0); c0_.assign(pad, 0); s0_.assign(pad, 0);
  q_.assign(pad, 0); v_.assign(pad, 0); f_.assign(pad, 0); vol_.assign(pad, 0); w2_.assign(pad, 0);
  a11_.assign(pad, 0); a12_.assign(pad, 0); a21_.assign(pad, 0); a22_.assign(pad, 0); alpha_.assign(pad, 0);
  for (int k = 0; k < n_; ++k) {
    const Mode& md = modes[k];
    freq_[k] = md.f;
    m_[k] = md.m; fam_[k] = md.fam; kind_[k] = md.kind; nc_[k] = md.n; split_[k] = md.split;
    norm_[k] = float(md.norm); c0_[k] = float(md.c0); s0_[k] = float(md.s0);
    vol_[k] = float(md.vol);
    const double w = 2 * kPi * md.f;
    w2_[k] = float(w * w);
    const bool first = md.m == 0 && k == 0;
    const double z = md.m == 0 ? (first ? spec.zeta01 : spec.zeta0) : spec.zeta;
    alpha_[k] = float(z * w * (1 + md.f / spec.lossKnee));
  }
  // Berger's mean tension: T rises by E h / (2 pi R^2 (1 - nu^2)) times the
  // integral of the slope squared, which is the sum of w^2 q^2 / T.
  stretchK_ = float(spec.stretch / (2 * kPi * R * R * spec.tension * spec.tension));
  coefs();
}

void Membrane::coefs() {
  const bool hasPad = int(padW_.size()) == n_;
  for (int k = 0; k < n_; ++k) {
    const double dBase = freq_[k] < lowHz_ ? dampLow_ : damp_;
    const double dEff = hasPad ? std::max(0.0, 1.0 + (dBase - 1.0) * padW_[k]) : dBase;
    const double a = alpha_[k] * dEff, w0 = std::sqrt(double(w2_[k]));
    const double w = std::sqrt(std::max(w0 * w0 - a * a, 1.0));
    const double g = std::exp(-a * dt_), c = std::cos(w * dt_), s = std::sin(w * dt_);
    // (q, v) one sample on, exactly, for the damped swing.
    a11_[k] = float(g * (c + a / w * s));
    a12_[k] = float(g * s / w);
    a21_[k] = float(-g * (w0 * w0 / w) * s);
    a22_[k] = float(g * (c - a / w * s));
  }
}

void Membrane::setMode(int k, double hz, double t60, double mass) {
  const double f = hz * split_[k], w = 2 * kPi * f;
  freq_[k] = f;
  w2_[k] = float(w * w);
  stretchValid_ = false;
  alpha_[k] = float(6.907755 / std::max(t60, 1e-3));  // (amplitude: ln 1000 / T60)
  if (mass != massX_[k]) {
    const double g = std::sqrt(massX_[k] / mass);
    norm_[k] = float(norm_[k] * g);
    vol_[k] = float(vol_[k] * g);
    massX_[k] = mass;
  }
}

void Membrane::setPitch(double ratio) {
  if (ratio == pitch_) return;
  const double r = ratio / pitch_;
  for (int k = 0; k < n_; ++k) {
    w2_[k] = float(w2_[k] * r * r);
    freq_[k] *= r;
  }
  pitch_ = ratio;
  stretchValid_ = false;
  coefs();
}

void Membrane::setDamping(double x) {
  if (x == damp_ && lowHz_ == 0) return;
  damp_ = x;
  lowHz_ = 0;
  coefs();
}

void Membrane::setDamping(double x, double xLow, double lowHz) {
  if (x == damp_ && xLow == dampLow_ && lowHz == lowHz_) return;
  damp_ = x;
  dampLow_ = xLow;
  lowHz_ = lowHz;
  coefs();
}

void Membrane::setPadWeights(const float* w) {
  if (!w) padW_.clear();
  else padW_.assign(w, w + n_);
  coefs();
}

void Membrane::shape(double r, double theta, float* phi) const {
  const double u = std::clamp(r / spec_.radius, 0.0, 1.0) * kRadii;
  const int i = std::min(int(u), kRadii - 1);
  const float fr = float(u - i);
  float cm[128], sm[128];
  const int mm = std::min(maxM_, 127);
  const float c1 = float(std::cos(theta)), s1 = float(std::sin(theta));
  cm[0] = 1; sm[0] = 0;
  for (int m = 1; m <= mm; ++m) {
    cm[m] = cm[m - 1] * c1 - sm[m - 1] * s1;
    sm[m] = sm[m - 1] * c1 + cm[m - 1] * s1;
  }
  for (int k = 0; k < n_; ++k) {
    const float* t = &tab_[size_t(fam_[k]) * (kRadii + 1) + i];
    const float rad = t[0] + fr * (t[1] - t[0]);
    const int m = std::min(m_[k], mm);
    const float c = cm[m] * c0_[k] + sm[m] * s0_[k], s = sm[m] * c0_[k] - cm[m] * s0_[k];
    phi[k] = norm_[k] * rad * (kind_[k] == 2 ? s : c);
  }
}

void Membrane::step() {
  const float dt = float(dt_);
  const int n = n_;
  float* __restrict q = q_.data();
  float* __restrict v = v_.data();
  float* __restrict f = f_.data();
  const float* __restrict w2 = w2_.data();
  const float* __restrict a11 = a11_.data();
  const float* __restrict a12 = a12_.data();
  const float* __restrict a21 = a21_.data();
  const float* __restrict a22 = a22_.data();
  if (stretchK_ > 0) {
    if (!stretchValid_) {
      float e = 0;
      for (int k = 0; k < n; ++k) e += w2[k] * q[k] * q[k];
      stretchE_ = e;
      stretchValid_ = true;
    }
    const float gdt = dt * stretchK_ * stretchNow_ * stretchE_;  // the tension's rise, as a share, times dt
    float eNext = 0;
    if (dirtyF_) {
      for (int k = 0; k < n; ++k) {
        const float qk = q[k], w2k = w2[k], vk = v[k] + dt * f[k] - gdt * w2k * qk;
        const float qn = a11[k] * qk + a12[k] * vk;
        q[k] = qn;
        v[k] = a21[k] * qk + a22[k] * vk;
        f[k] = 0;
        eNext += w2k * qn * qn;
      }
      dirtyF_ = false;
    } else {
      for (int k = 0; k < n; ++k) {
        const float qk = q[k], w2k = w2[k], vk = v[k] - gdt * w2k * qk;
        const float qn = a11[k] * qk + a12[k] * vk;
        q[k] = qn;
        v[k] = a21[k] * qk + a22[k] * vk;
        eNext += w2k * qn * qn;
      }
    }
    stretchE_ = eNext;
  } else if (dirtyF_) {
    for (int k = 0; k < n; ++k) {
      const float qk = q[k], vk = v[k] + dt * f[k];
      q[k] = a11[k] * qk + a12[k] * vk;
      v[k] = a21[k] * qk + a22[k] * vk;
      f[k] = 0;
    }
    dirtyF_ = false;
  } else {
    for (int k = 0; k < n; ++k) {
      const float qk = q[k], vk = v[k];
      q[k] = a11[k] * qk + a12[k] * vk;
      v[k] = a21[k] * qk + a22[k] * vk;
    }
  }
}

void Membrane::reset() {
  std::fill(q_.begin(), q_.end(), 0.0f);
  std::fill(v_.begin(), v_.end(), 0.0f);
  std::fill(f_.begin(), f_.end(), 0.0f);
  stretchE_ = 0;
  dirtyF_ = false;
  stretchValid_ = true;
}

double Membrane::energy() const {
  double e = 0;
  for (int k = 0; k < n_; ++k) e += 0.5 * (double(v_[k]) * v_[k] + double(w2_[k]) * q_[k] * q_[k]);
  return e;
}

float DrumAir::couple(Membrane& top, Membrane& bottom, double dt) {
  double dv = 0;
  const float *qt = top.q(), *vt = top.volume(), *qb = bottom.q(), *vb = bottom.volume();
  for (int k = 0; k < top.modes(); ++k) dv += double(vt[k]) * qt[k];
  for (int k = 0; k < bottom.modes(); ++k) dv -= double(vb[k]) * qb[k];
  if (vent != ventFor || dt != dtFor) { ventA = 1 - std::exp(-2 * kPi * vent * dt); ventFor = vent; dtFor = dt; }
  leak += (dv - leak) * ventA;  // the vent lets the slow part out
  const float p = float(-kRho * kC * kC / volume * (dv - leak));
  float *ft = top.force(), *fb = bottom.force();
  for (int k = 0; k < top.modes(); ++k) ft[k] += p * vt[k];
  for (int k = 0; k < bottom.modes(); ++k) fb[k] -= p * vb[k];
  return p;
}

}  // namespace pajupilli
