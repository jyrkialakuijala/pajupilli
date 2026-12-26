#include "modal.h"
#include "knob.h"
#include "vmath.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>

namespace pajupilli {

namespace {
constexpr float kBodyOutScale = 0.3f;  // (PJ_BODY_OUT: the force in N to the output; set to the body's level: kaikukoppa)
constexpr double kLn1000 = 6.907755278982137;  // t60: e^(-s t) falls by 60 dB
}

double stringShape(int k, double x, double L) { return std::sin(k * M_PI * x / L); }

// The clamped-free beam's roots: cos b cosh b = -1.
double cantileverRoot(int k) {
  static const double r[] = {1.8751040687, 4.6940911330, 7.8547574382, 10.9955407349, 14.1371683910};
  return k <= 5 ? r[k - 1] : (k - 0.5) * M_PI;
}

double cantileverRatio(int k) {
  const double b = cantileverRoot(k), b1 = cantileverRoot(1);
  return b * b / (b1 * b1);
}

double cantileverShape(int k, double x, double L) {
  const double b = cantileverRoot(k), u = b * x / L;
  const double s = (std::cosh(b) + std::cos(b)) / (std::sinh(b) + std::sin(b));
  // (cosh u - cos u) - s (sinh u - sin u), computed without cancelling: for
  // large u, cosh - s sinh is small.
  const double ch_sh = std::exp(-u) * 0.5 * (1 + s) + std::exp(u) * 0.5 * (1 - s);
  return ch_sh - std::cos(u) + s * std::sin(u);
}

ModalSet::ModalSet(double fs) : fs_(fs), dt_(1 / fs) {}

void ModalSet::reset() {
  for (int i = 0; i < nVib_; ++i) {
    Vib& v = vib_[i];
    std::memset(v.x, 0, sizeof v.x);
    std::memset(v.v, 0, sizeof v.v);
    v.pT = 1e9;
    v.rT = -1;
    v.mOn = false;
    v.bowOn = false;
    v.bowF = v.bowV = 0;
    v.awake = false;
    v.oNow = v.oPrev = 0;
    if (v.modeMod) { v.modeMod = false; coefs(v); }
  }
  std::fill(eachY_, eachY_ + kMaxVib, 0.0f);
  std::fill(bx_, bx_ + kBody, 0.0f);
  std::fill(bv_, bv_ + kBody, 0.0f);
  bridgeA_ = 0;
  prevOut_ = prevSide_ = 0;
  joinY_.reset();
  joinS_.reset();
}

void ModalSet::setVib(int i, const Def& d) {
  Vib& v = vib_[i];
  v.def = d;
  std::copy(d.exc, d.exc + kModes, v.exc);
  v.ratio = v.ratioFrom = v.ratioTo = 1;
  v.glideT = 1;
  v.bend = v.stretch = 0;
  v.stretchK = float(1 - std::exp(-dt_ / 1e-3));
  nVib_ = std::max(nVib_, i + 1);
  coefs(v);
}

void ModalSet::setVibMoved(int i, const Def& d, double oldLen, double newLen) {
  Vib& v = vib_[i];
  const int n0 = v.def.n, n1 = d.n;
  const double end = std::min(oldLen, newLen);
  static thread_local float nx[2][kModes], nv[2][kModes];
  for (int p = 0; p < 2; ++p) {
    double yEnd = 0, vEnd = 0;  // (at the finger: zero from now on, the rest a straight line off)
    if (newLen < oldLen)
      for (int k = 1; k <= n0; ++k) {
        const double w = std::sin(k * M_PI * end / oldLen);
        yEnd += w * v.x[p][k - 1];
        vEnd += w * v.v[p][k - 1];
      }
    for (int j = 1; j <= kModes; ++j) {
      double x = 0, u = 0;
      if (j <= n1) {
        const double b = j * M_PI / newLen;
        for (int k = 1; k <= n0; ++k) {
          const double a = k * M_PI / oldLen, dm = a - b, dp = a + b;
          const double in = (std::fabs(dm * end) < 1e-9 ? 0.5 * end : std::sin(dm * end) / (2 * dm)) - std::sin(dp * end) / (2 * dp);
          x += in * v.x[p][k - 1];
          u += in * v.v[p][k - 1];
        }
        const double ramp = newLen / (j * M_PI) * (j & 1 ? 1 : -1);
        x = 2 / newLen * (x - ramp * yEnd);
        u = 2 / newLen * (u - ramp * vEnd);
      }
      nx[p][j - 1] = float(x);
      nv[p][j - 1] = float(u);
    }
  }
  v.rT = -1;
  setVib(i, d);
  for (int p = 0; p < 2; ++p) {
    std::copy(nx[p], nx[p] + kModes, v.x[p]);
    std::copy(nv[p], nv[p] + kModes, v.v[p]);
  }
}

void ModalSet::setExcitation(int i, const float* shape) { std::copy(shape, shape + kModes, vib_[i].exc); }

void ModalSet::setModeMod(int i, int mode, float freqScale, float extraLoss) {
  if (i < 0 || i >= nVib_) return;
  Vib& v = vib_[i];
  const Def& d = v.def;
  if (mode < 0 || mode >= d.n || d.t60[mode] <= 0) return;
  v.modeMod = true;
  const double r = v.ratio * double(freqScale);
  const int np = d.one ? 1 : 2;
  for (int p = 0; p < np; ++p) {
    const double f = d.freq[mode] * r;
    if (f <= 0 || f > 0.45 * fs_) {
      v.c00[p][mode] = v.c01[p][mode] = v.c10[p][mode] = v.c11[p][mode] = 0;
      continue;
    }
    const double w = 2 * M_PI * f, s = kLn1000 / d.t60[mode] + v.extra[mode] + double(extraLoss);
    const double wd = std::sqrt(std::max(w * w - s * s, 1e-6)), e = std::exp(-s * dt_);
    const double c = std::cos(wd * dt_), sn = std::sin(wd * dt_);
    v.c00[p][mode] = float(e * (c + s / wd * sn));
    v.c01[p][mode] = float(e * sn / wd);
    v.c10[p][mode] = float(-e * w * w * sn / wd);
    v.c11[p][mode] = float(e * (c - s / wd * sn));
  }
}

void ModalSet::coefs(Vib& v) {
  const Def& d = v.def;
  v.nv = std::min(int(kModes), (d.n + 15) & ~15);
  std::fill(v.tmW2, v.tmW2 + kModes, 0.0f);
  const double r = v.ratio;
  // z: each mode a hair off y's, its sign drawn once for the mode's number.
  static const auto kSplitSign = [] {
    std::array<signed char, kModes> sg{};
    Rng g(streamSeed(Stream::kModalSpread));
    for (signed char& x : sg) x = (g.next() >> 63) ? 1 : -1;
    return sg;
  }();
  for (int p = 0; p < 2; ++p)
    for (int k = 0; k < kModes; ++k) {
      double f = k < d.n ? d.freq[k] * r : 0;
      if (p == 1) f *= 1 + d.split * kSplitSign[k];
      if (f <= 0 || f > 0.45 * fs_ || d.t60[k] <= 0) {
        v.c00[p][k] = v.c01[p][k] = v.c10[p][k] = v.c11[p][k] = 0;
        continue;
      }
      // (Uniform damping is applied per-sample by v.dampMul in sample(); do not add v.dampRate here,
      // or coefs() called during a damped glide/retune double-damps and bakes stale dampRate in.)
      const double w = 2 * M_PI * f, s = kLn1000 / d.t60[k] + v.extra[k];
      if (p == 0) v.tmW2[k] = float(w * w);
      const double wd = std::sqrt(std::max(w * w - s * s, 1e-6)), e = std::exp(-s * dt_);
      const double c = std::cos(wd * dt_), sn = std::sin(wd * dt_);
      v.c00[p][k] = float(e * (c + s / wd * sn));
      v.c01[p][k] = float(e * sn / wd);
      v.c10[p][k] = float(-e * w * w * sn / wd);
      v.c11[p][k] = float(e * (c - s / wd * sn));
    }
  // The contact patches' heights per unit force through one step.
  for (int a = 0; a < d.nc; ++a)
    for (int b = 0; b < d.nc; ++b) {
      double g = 0;
      for (int k = 0; k < kModes; ++k) g += d.cShape[a][k] * d.cShape[b][k] * v.c01[0][k];
      v.cG[a][b] = float(g * dt_ / d.modalMass);
    }
}

// Every mode's frequency x g: a slow change of tension keeps each mode's
// energy / frequency (an adiabatic invariant), so w x and v scale by sqrt(g):
// a bend neither pumps energy in nor takes it out beyond that.
static void adiabatic(float (&x)[2][ModalSet::kModes], float (&v)[2][ModalSet::kModes], int n, double g) {
  const float sv = float(std::sqrt(g)), sx = float(1 / std::sqrt(g));
  for (int p = 0; p < 2; ++p)
    for (int k = 0; k < n; ++k) {
      x[p][k] *= sx;
      v[p][k] *= sv;
    }
}

void ModalSet::silence(int i) {
  Vib& v = vib_[i];
  // (Still humming, by its neighbours through the bridge or at its ring's end: its speed out of the sum before, or the output,
  // the sum's change, was one wrong sample; its wave carried on for 2 ms, or it was a step.)
  if (v.awake) {
    double o = 0, s = 0;
    for (int k = 0; k < v.nv; ++k) {
      const double vk = v.v[0][k] + v.def.zShare * v.v[1][k];
      o += v.def.rad[k] * vk;
      s += v.def.side[k] * vk;
    }
    if (o != 0 || s != 0) {
      prevOut_ -= o;
      prevSide_ -= s;
      v.oPrev -= o;
      joinY_.mark(int(2e-3 * fs_));
      joinS_.mark(int(2e-3 * fs_));
    }
  }
  std::memset(v.x, 0, sizeof v.x);
  std::memset(v.v, 0, sizeof v.v);
  v.mOn = false;
  v.pT = 1e9;
  v.rT = -1;
  v.stretch = 0;
}

void ModalSet::retune(int i, double ratio, double glide) {
  Vib& v = vib_[i];
  if (glide <= 0) {
    // (The output is the velocity's change from sample to sample: the rescaling's own share is no sound, only its new motion.)
    auto heard = [&](const float* r) {
      double o = 0;
      for (int k = 0; k < v.nv; ++k) o += r[k] * (v.v[0][k] + v.def.zShare * v.v[1][k]);
      return o;
    };
    const double o = heard(v.def.rad), sd = heard(v.def.side);
    adiabatic(v.x, v.v, v.nv, ratio / v.ratio);
    const double jump = v.awake ? heard(v.def.rad) - o : 0;
    prevOut_ += jump;
    v.oPrev += jump;
    if (v.awake) prevSide_ += heard(v.def.side) - sd;
    v.bend = 0;
    v.ratio = v.ratioFrom = v.ratioTo = ratio;
    v.glideT = 1;
    coefs(v);
    return;
  }
  v.ratioFrom = v.ratio;
  v.ratioTo = ratio;
  v.glideT = 0;
  v.glideDur = glide;
}

void ModalSet::setBody(int n, const float* freq, const float* t60, const float* mass, const float* rad,
                       const float* side) {
  nb_ = std::min(n, int(kBody));
  for (int j = 0; j < kBody; ++j) {
    if (j >= nb_) {
      b00_[j] = b01_[j] = b10_[j] = b11_[j] = bInvM_[j] = bRad_[j] = bSide_[j] = 0;
      continue;
    }
    const double w = 2 * M_PI * freq[j], s = kLn1000 / t60[j];
    const double wd = std::sqrt(std::max(w * w - s * s, 1e-6)), e = std::exp(-s * dt_);
    const double c = std::cos(wd * dt_), sn = std::sin(wd * dt_);
    b00_[j] = float(e * (c + s / wd * sn));
    b01_[j] = float(e * sn / wd);
    b10_[j] = float(-e * w * w * sn / wd);
    b11_[j] = float(e * (c - s / wd * sn));
    bInvM_[j] = float(1 / mass[j]);
    bRad_[j] = rad[j];
    bSide_[j] = side ? side[j] : 0;
  }
}

// (A pick on a string still ringing stops part of what swings into it, as a piano's hammer does
// on its string: the modes by how far they move where the pick meets the string (none of one
// with a node there, the most of one that swings fully), and each only while it is on the pick's
// side of the string. repluck: the energy taken from a mode that swings fully there and stays on
// the pick's side; one that turns within the contact is caught only on its half-turns, so it is
// taken twice as fast then. The motion the string had is kept beside the whole for the contact's
// time, so only the old ring is taken from, by its own phase: the new pull is the same as on a
// string at rest. By the owner's ear, 2026-11-26.)
void ModalSet::pluck(int i, double force, double rise, double hold, double slip, double angle, double repluck) {
  Vib& v = vib_[i];
  v.pF = force;
  v.pRise = std::max(rise, dt_);
  v.pHold = hold;
  v.pSlip = std::max(slip, dt_);
  v.pT = 0;
  v.pAngle = angle;
  v.pSmooth = false;
  v.rT = -1;
  if (repluck > 0) touch(i, repluck, v.pRise + v.pHold + v.pSlip);
  v.awake = true;
}

void ModalSet::smoothRelease(int i) {
  Vib& v = vib_[i];
  if (v.pSmooth) return;
  v.pSmooth = true;
  v.pSlip = std::max(v.pSlip * std::sqrt(3.0), dt_);  // (6 sigma, sigma = the line's slip / sqrt 12)
}

void ModalSet::touch(int i, double take, double contact) {
  Vib& v = vib_[i];
  if (take <= 0 || !v.awake || energy(i) <= 1e-13) return;
  contact = std::max(contact, dt_);
  const double left = 0.5 * std::log(std::max(1 - take, 1e-3));
  std::memcpy(v.rx, v.x, sizeof v.rx);
  std::memcpy(v.rv, v.v, sizeof v.rv);
  for (int k = 0; k < kModes; ++k) {
    const double f = k < v.def.n ? v.def.freq[k] * v.ratio : 0;
    v.rLn[k] = float(left * std::min(1.0, std::fabs(double(v.exc[k]))) * (1 + std::min(1.0, f * contact)));
  }
  v.rN = std::max(1, int(contact * fs_));
  v.rT = 0;
}

void ModalSet::strike(int i, double mass, double speed, double K, double alpha, double klin) {
  Vib& v = vib_[i];
  // The mallet comes down onto the surface (y), from just above it.
  double y = 0;
  for (int k = 0; k < v.def.n; ++k) y += v.exc[k] * v.x[0][k];
  v.mOn = true;
  v.mMass = mass;
  v.mZ = y + 1e-6;
  v.mV = -std::fabs(speed);
  v.mK = K;
  v.mAlpha = alpha;
  v.mKl = klin;
  v.mT = 0;
  v.awake = true;
}

void ModalSet::bow(int i, double speed, double force, double rise) {
  Vib& v = vib_[i];
  v.bowVTo = float(speed);
  v.bowFTo = float(force);
  v.bowK = float(1 - std::exp(-dt_ / std::max(rise, 1e-3)));
  if (force > 0 && !v.bowOn) {
    v.bowOn = true;
    v.slipping = false;
    float s = 0;
    for (int k = 0; k < v.def.n; ++k) s += v.exc[k] * v.exc[k];
    v.bowSum = s;
  }
  if (force > 0) v.awake = true;
}

void ModalSet::knock(double force, double dur, double delay) {
  kickF_ = force;
  kickDur_ = std::max(dur, dt_);
  kickT_ = -delay;
}

void ModalSet::damp(int i, double rate) {
  Vib& v = vib_[i];
  v.dampRate = rate;
  v.dampMul = float(std::exp(-rate * dt_));
}

void ModalSet::dampModes(int i, const float* rate) {
  Vib& v = vib_[i];
  bool same = true;
  for (int k = 0; k < kModes; ++k) {
    const float r = rate ? rate[k] : 0.0f;
    same = same && r == v.extra[k];
    v.extra[k] = r;
  }
  if (!same) coefs(v);
}

double ModalSet::energy(int i) const {
  const Vib& v = vib_[i];
  double e = 0;
  for (int p = 0; p < 2; ++p)
    for (int k = 0; k < v.def.n; ++k) {
      const double w = 2 * M_PI * v.def.freq[k] * v.ratio;
      e += 0.5 * (v.v[p][k] * v.v[p][k] + w * w * v.x[p][k] * v.x[p][k]);
    }
  return e;
}

float ModalSet::sample() {
  // --- Every 16 samples: glides, the tension's stretch, who is awake.
  if (++ctl_ >= 16) {
    ctl_ = 0;
    const double bdt = 16 * dt_;
    for (int i = 0; i < nVib_; ++i) {
      Vib& v = vib_[i];
      bool changed = false;
      if (v.glideT < 1) {
        v.glideT = std::min(1.0, v.glideT + bdt / v.glideDur);
        const double u = v.glideT * v.glideT * (3 - 2 * v.glideT);
        const double r = v.ratioFrom * fastPow(v.ratioTo / v.ratioFrom, u);
        v.bend = float(v.ratio * v.ratio / (r * r) - 1);  // (from the tuning it had, a line over these 16 samples)
        v.ratio = r;
        changed = true;
      } else {
        v.bend = 0;
      }
      if (changed) coefs(v);
      if (v.awake && v.pT > v.pRise + v.pHold + v.pSlip && !v.mOn && !v.bowOn) {
        const double e = energy(i);
        v.quiet = e < 1e-13 ? v.quiet + 1 : 0;
        if (v.quiet > 8) {  // still for ~3 ms: asleep, until excited or the bridge moves
          v.awake = false;
          std::memset(v.x, 0, sizeof v.x);
          std::memset(v.v, 0, sizeof v.v);
        }
      }
    }
  }
  // --- The strings' tension now (Def::ea): stretched by their own swing and the bridge's rise; the
  // stretch pulls the bridge down through the break angle.
  float Fb = 0;
  {
    float xb = 0;
    bool any = false;
    for (int i = 0; i < nVib_ && !any; ++i) any = vib_[i].def.ea > 0;
    if (any) {
      for (int j = 0; j < kBody; ++j) xb += bx_[j];
      for (int i = 0; i < nVib_; ++i) {
        Vib& v = vib_[i];
        const Def& d = v.def;
        if (d.ea <= 0) continue;
        if (!v.awake) { v.tm = d.ea * d.tmSinB * xb; continue; }
        float st = 0;
        const float c = float(M_PI * M_PI / (4 * d.tmL));
        for (int p = 0; p < (d.one ? 1 : 2); ++p)
          for (int k = 0; k < d.n; ++k) st += float((k + 1) * (k + 1)) * v.x[p][k] * v.x[p][k];
        st *= c;
        v.tm = d.ea * (st + d.tmSinB * xb);
        Fb -= d.ea * d.tmT * d.tmSinB * st;
      }
    }
  }
  // --- The bridge: the vibrators' push, the body's answer.
  for (int i = 0; i < nVib_; ++i) {
    Vib& v = vib_[i];
    if (!v.awake) continue;
    const float zs = v.def.zShare;
    float f = 0;
    for (int k = 0; k < v.nv; ++k) f += v.def.bridge[k] * (v.x[0][k] + zs * v.x[1][k]);
    Fb += f;
  }
  Fb += extF_;
  extF_ = 0;
  if (kickT_ < 0) {  // a knock on the body itself (a bachi on the skin), after its delay
    kickT_ += dt_;
  } else if (kickT_ < kickDur_) {
    Fb += float(kickF_ * std::sin(M_PI * kickT_ / kickDur_));
    kickT_ += dt_;
  }
  float before = 0, after = 0;
  for (int j = 0; j < kBody; ++j) before += bv_[j];
  for (int j = 0; j < kBody; ++j) {
    const float vv = bv_[j] + dt_ * Fb * bInvM_[j];
    const float xn = b00_[j] * bx_[j] + b01_[j] * vv;
    bv_[j] = b10_[j] * bx_[j] + b11_[j] * vv;
    bx_[j] = xn;
  }
  for (int j = 0; j < kBody; ++j) after += bv_[j];
  bridgeA_ = (after - before) * float(fs_);
  const bool shaking = std::fabs(bridgeA_) > 1e-4f;
  // --- Each vibrator.
  double out = 0, side = 0;
  for (int j = 0; j < kBody; ++j) {
    out += bRad_[j] * bv_[j];
    side += bSide_[j] * bv_[j];
  }
  for (int i = 0; i < nVib_; ++i) {
    Vib& v = vib_[i];
    if (!v.awake) {
      if (!shaking || v.def.back[0] == 0) continue;
      v.awake = true;
      v.quiet = 0;
    }
    const Def& d = v.def;
    const int nv = v.nv;
    const float im = 1 / d.modalMass, dt = float(dt_);
    alignas(64) float f0[kModes], f1[kModes];
    const float ab = bridgeA_ * dt;
    for (int k = 0; k < nv; ++k) {
      f0[k] = d.back[k] * ab;
      f1[k] = d.back[k] * ab * d.zShare;
    }
    // The pluck: a force rising, held, let go.
    if (v.pT < v.pRise + v.pHold + v.pSlip) {
      double F;
      if (v.pT < v.pRise) {
        const double u = v.pT / v.pRise;
        F = v.pF * u * u * (3 - 2 * u);
      } else if (v.pT < v.pRise + v.pHold) {
        F = v.pF;
      } else if (v.pSmooth) {
        // (an erfc over +-3 sigma, its ends' 0.00135 taken off so it starts at pF and ends at 0)
        const double z = 6 * (v.pT - v.pRise - v.pHold) / v.pSlip - 3;
        constexpr double e = 0.0013498980316301;
        F = v.pF * (0.5 * std::erfc(z * M_SQRT1_2) - e) / (1 - 2 * e);
      } else {
        F = v.pF * (1 - (v.pT - v.pRise - v.pHold) / v.pSlip);
      }
      v.pT += dt_;
      const float fy = float(F * std::sin(v.pAngle)) * im * dt, fz = float(F * std::cos(v.pAngle)) * im * dt;
      for (int k = 0; k < nv; ++k) {
        f0[k] += fy * v.exc[k];
        f1[k] += fz * v.exc[k];
      }
    } else {
      v.pT += dt_;
    }
    // The mallet: Hertz contact while it presses into the surface, solved
    // with the step (a stiff stick on a light bell would ring the explicit
    // contact up): the surface's and the mallet's places after this sample
    // without the force, how far a force moves them apart, F = K c^alpha by
    // Newton.
    if (v.mOn) {
      float yf = 0, g = 0;
      for (int k = 0; k < nv; ++k) {
        yf += v.exc[k] * (v.c00[0][k] * v.x[0][k] + v.c01[0][k] * (v.v[0][k] + f0[k]));
        g += v.exc[k] * v.exc[k] * v.c01[0][k];
      }
      const double G = g * dt_ / d.modalMass + dt_ * dt_ / v.mMass;
      const double zf = v.mZ + v.mV * dt_;
      const double c0 = yf - zf;
      double F = 0;
      if (c0 > 0) {
        // F = K (c0 - G F)^alpha: monotone; Newton from the bracket's middle.
        double lo = 0, hi = c0 / G;
        F = 0.5 * hi;
        for (int it = 0; it < 30; ++it) {
          const double c = std::max(c0 - G * F, 0.0);
          const double r = F - v.mK * fastPow(c, v.mAlpha) - v.mKl * c;
          if (r > 0) hi = F; else lo = F;
          const double dr = 1 + (v.mK * v.mAlpha * fastPow(std::max(c, 1e-12), v.mAlpha - 1) + v.mKl) * G;
          double Fn = F - r / dr;
          if (Fn <= lo || Fn >= hi) Fn = 0.5 * (lo + hi);
          if (std::fabs(Fn - F) < 1e-9 * (1 + F)) { F = Fn; break; }
          F = Fn;
        }
      }
      v.mV += F / v.mMass * dt_;
      v.mZ += v.mV * dt_;
      v.mT += dt_;
      const float fm = float(-F) * im * dt;
      for (int k = 0; k < nv; ++k) f0[k] += fm * v.exc[k];
      if ((c0 < 0 && v.mV > 0 && v.mT > 1e-3) || v.mT > 0.05) v.mOn = false;
    }
    // The bow (along the top: z), stick-slip as the double bass's.
    if (v.bowOn) {
      v.bowV += v.bowK * (v.bowVTo - v.bowV);
      v.bowF += v.bowK * (v.bowFTo - v.bowF);
      if (v.bowFTo <= 0 && v.bowF < 2e-3f) {
        v.bowOn = false;
        v.bowF = 0;
      } else {
        constexpr float kMuS = 0.9f, kMuD = 0.35f, kMuV = 0.08f;
        static const float kBowNoise = float(std::getenv("PJ_MBOWNOISE") ? std::atof(std::getenv("PJ_MBOWNOISE")) : 0.1);
        // The string's velocity under the hair after this sample's step
        // without the bow's force, and how much a force moves it (the step
        // turns each mode: the high ones a good way round in one sample, so
        // their share counts as c11, not 1).
        float vh = 0, ys = 0;
        for (int k = 0; k < nv; ++k) {
          vh += v.exc[k] * (v.c10[1][k] * v.x[1][k] + v.c11[1][k] * (v.v[1][k] + f1[k]));
          ys += v.exc[k] * v.exc[k] * v.c11[1][k];
        }
        const float Y = std::max(dt * im * ys, 1e-6f);
        v.bowNoise += 0.3f * (urand() - v.bowNoise);
        const float Fn = v.bowF * (1 + kBowNoise * v.bowNoise);
        const float a = vh - v.bowV, A = std::fabs(a), sg = a > 0 ? 1.0f : -1.0f;
        const bool canStick = A <= Y * Fn * kMuS;
        const float a1 = A - Y * Fn * kMuD;
        const float disc = (a1 + kMuV) * (a1 + kMuV) - 4 * kMuV * Y * Fn * (kMuS - kMuD);
        const float u = disc >= 0 ? 0.5f * (a1 - kMuV + std::sqrt(disc)) : -1.0f;
        v.slipping = v.slipping ? u > 0 || !canStick : !canStick;
        const float f = v.slipping ? -sg * Fn * (kMuD + (kMuS - kMuD) / (1 + std::max(u, 0.0f) / kMuV)) : -a / Y;
        const float fb = f * im * dt;
        for (int k = 0; k < nv; ++k) f1[k] += fb * v.exc[k];
      }
    }
    // Contact with the obstacle (y): a one-sided linear spring on each patch,
    // solved with the step (van Walstijn, Bridges & Mehes 2016's tanpura):
    // the patch's height after this sample without the contact, plus what a
    // contact force would move it, F = K (h - y) where positive. Two
    // Gauss-Seidel passes over the patches (they share the modes).
    if (d.nc > 0) {
      float yf[kContacts], F[kContacts] = {};
      for (int c = 0; c < d.nc; ++c) {
        float y = 0;
        for (int k = 0; k < nv; ++k) y += d.cShape[c][k] * (v.c00[0][k] * v.x[0][k] + v.c01[0][k] * (v.v[0][k] + f0[k]));
        yf[c] = y;
      }
      for (int pass = 0; pass < 2; ++pass)
        for (int c = 0; c < d.nc; ++c) {
          float y = yf[c];
          for (int e = 0; e < d.nc; ++e)
            if (e != c) y += v.cG[c][e] * F[e];
          F[c] = std::max(0.0f, d.cK * (d.cHeight[c] - y) / (1 + d.cK * v.cG[c][c]));
        }
      for (int c = 0; c < d.nc; ++c) {
        if (F[c] <= 0) continue;
        const float Fi = F[c] * im * dt;
        for (int k = 0; k < nv; ++k) f0[k] += Fi * d.cShape[c][k];
      }
    }
    // The tension's change: every mode's spring x (1 + dT/T), a force in every sample: the string's own (Def::ea), a
    // glide's way to its new tuning, a skin stretched by a hard stroke (Def::glide). A spring that changes smoothly
    // keeps each mode's energy / frequency by itself. (Until 2026-12-26 a glide and a stretch scaled the modes' x and v
    // every 16 samples: the output is the velocity's change from sample to sample, so each one was a click.)
    float dT = (d.ea > 0 ? v.tm : 0.0f) + v.bend * float(15 - ctl_) * (1 / 16.0f);
    if (d.glide > 0) {
      // The swing's mean square where it is struck, half of x^2 + (v / w)^2: it falls smoothly, with no ripple at twice
      // the pitch. Up to 1.2 x the frequency, bent softly into that limit.
      float a2 = 0;
      for (int k = 0; k < d.n - d.stiff; ++k)
        if (v.tmW2[k] > 0) a2 += 0.5f * (v.x[0][k] * v.x[0][k] + v.v[0][k] * v.v[0][k] / v.tmW2[k]);
      const float u = d.glide * a2 / (d.glideRef * d.glideRef), q = u / 0.44f;
      v.stretch += v.stretchK * (u / std::sqrt(std::sqrt(1 + q * q * q * q)) - v.stretch);
      const float g = dt * v.stretch;
      for (int k = 0; k < d.n - d.stiff; ++k) {
        f0[k] -= g * v.tmW2[k] * v.x[0][k];
        f1[k] -= g * v.tmW2[k] * v.x[1][k];
      }
    }
    if (dT != 0) {
      const float g = dt * dT;
      for (int k = 0; k < nv; ++k) {
        f0[k] -= g * v.tmW2[k] * v.x[0][k];
        f1[k] -= g * v.tmW2[k] * v.x[1][k];
      }
    }
    // The shell's quadratic coupling.
    for (int t = 0; t < d.nq; ++t) {
      const Def::Quad& q = d.quad[t];
      f0[q.p] -= dt * q.g * v.x[0][q.i] * v.x[0][q.j];
    }
    // Linear couplings (a bar and its resonator).
    for (int t = 0; t < d.nl; ++t) {
      const Def::Lin& q = d.lin[t];
      const float g = dt * q.g * v.couple;
      f0[q.a] -= g * v.x[0][q.b];
      f0[q.b] -= g * v.x[0][q.a];
    }
    // Step every mode: the impulse, the damper, the free motion over a sample.
    const float dm = v.dampMul;
    float o = 0, s = 0;
    for (int p = 0; p < (d.one ? 1 : 2); ++p) {
      float* x = v.x[p];
      float* vv = v.v[p];
      const float* f = p == 0 ? f0 : f1;
      for (int k = 0; k < nv; ++k) {
        const float vk = (vv[k] + f[k]) * dm, xk = x[k] * dm;
        x[k] = v.c00[p][k] * xk + v.c01[p][k] * vk;
        vv[k] = v.c10[p][k] * xk + v.c11[p][k] * vk;
      }
    }
    // A pluck's contact on a ringing vibrator (pluck()): the old motion a step on, and its
    // share of the whole taken down with it, over a smooth window, while it is on the pick's
    // side (the pick pulls towards +; the old swing's place along the pull, where the pick is).
    if (v.rT >= 0) {
      const float sw = std::sin(float(M_PI) * (v.rT + 0.5f) / v.rN), w = 2 * sw * sw / v.rN;
      const float ay = d.one ? 1.0f : float(std::sin(v.pAngle)), az = d.one ? 0.0f : float(std::cos(v.pAngle));
      for (int p = 0; p < (d.one ? 1 : 2); ++p)
        for (int k = 0; k < nv; ++k) {
          const float vk = v.rv[p][k] * dm, xk = v.rx[p][k] * dm;
          v.rx[p][k] = v.c00[p][k] * xk + v.c01[p][k] * vk;
          v.rv[p][k] = v.c10[p][k] * xk + v.c11[p][k] * vk;
        }
      for (int k = 0; k < nv; ++k) {
        // (Its side: 2 at the far point of its swing on the pick's side, 0 on the other, by the swing's phase, so it comes
        // and goes smoothly; 1 or 0 by the sign, until 2026-12-26, switched the loss at full speed: a step in the sound.)
        const float at = (ay * v.rx[0][k] + az * v.rx[1][k]) * v.exc[k];
        if (at >= 0) continue;
        const float sp = (ay * v.rv[0][k] + az * v.rv[1][k]) * v.exc[k], e = at * at * v.tmW2[k];
        const float share = e > 0 ? 2 * e / (e + sp * sp) : 0.0f;
        const float g = std::max(0.0f, 1 + v.rLn[k] * w * share) - 1;
        for (int p = 0; p < 2; ++p) {
          v.x[p][k] += g * v.rx[p][k];
          v.v[p][k] += g * v.rv[p][k];
          v.rx[p][k] += g * v.rx[p][k];
          v.rv[p][k] += g * v.rv[p][k];
        }
      }
      if (++v.rT >= v.rN) v.rT = -1;
    }
    for (int k = 0; k < nv; ++k) {
      const float vk = v.v[0][k] + d.zShare * v.v[1][k];
      o += d.rad[k] * vk;
      s += d.side[k] * vk;
    }
    out += o;
    side += s;
    v.oNow = o;
  }
  if (keepEach_)
    for (int i = 0; i < nVib_; ++i) {
      Vib& v = vib_[i];
      if (!v.awake) v.oNow = 0;
      eachY_[i] = float((v.oNow - v.oPrev) * fs_ * 1e-3);
      v.oPrev = v.oNow;
    }
  // The pressure ~ the volume acceleration.
  float y = float((out - prevOut_) * fs_ * 1e-3);
  if (bodyOut() && nb_ > 0) {  // (PJ_BODY_OUT, src/knob.h: the force on the bridge instead, the body's own knock with it)
    y = kBodyOutScale * Fb;
    side = prevSide_;
  }
  side_ = float((side - prevSide_) * fs_ * 1e-3);
  prevOut_ = out;
  prevSide_ = side;
  side_ = joinS_(side_);
  return joinY_(y);
}

}  // namespace pajupilli
