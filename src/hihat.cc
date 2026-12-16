#include "hihat.h"

#include <algorithm>
#include <cmath>
#include <complex>

#include "knob.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRho = 1.2, kC = 343.0;
}  // namespace

HiHatSpec hiHatSpec() {
  HiHatSpec s;
  // 14" jazz hats: a thin top, a heavier bottom.
  s.top.thickness = knob("PJ_HAT_THICK", 1.15e-3);
  s.bottom.thickness = knob("PJ_HAT_THICK2", 1.5e-3);
  s.top.top = s.bottom.top = knob("PJ_HAT_TOP", 16000);
  s.top.domeRadius = s.bottom.domeRadius = knob("PJ_HAT_DOME", 0.8);
  s.top.lossA = s.bottom.lossA = knob("PJ_HAT_LOSSA", 0.0025);
  s.top.lossB = s.bottom.lossB = knob("PJ_HAT_LOSSB", 0.7);
  s.top.seed = 11;
  s.bottom.seed = 12;
  s.rimK = knob("PJ_HAT_RIMK", 1.5e5);
  s.rimLoss = knob("PJ_HAT_RIMLOSS", 20);
  s.rimRub = knob("PJ_HAT_RIMRUB", 60);
  s.rubExp = knob("PJ_HAT_RUBEXP", 1);
  s.tilt = knob("PJ_HAT_TILT", 0.010);
  s.wobbleK = knob("PJ_HAT_WOBBLEK", 5);
  s.wobbleLoss = knob("PJ_HAT_WOBBLELOSS", 0.06);
  s.openGap = knob("PJ_HAT_GAP", 6e-3);
  s.cavity = knob("PJ_HAT_CAVITY", 2.5e-3);
  s.jet = knob("PJ_HAT_JET", 1e-3);
  s.leak = knob("PJ_HAT_LEAK", 0.3e-3);
  s.patches = int(knob("PJ_HAT_PATCHES", 16));
  s.rimTop = knob("PJ_HAT_RIMTOP", 10000);
  s.rimTopLight = knob("PJ_HAT_RIMTOP_LIGHT", 14000);
  s.under = knob("PJ_HAT_UNDER", 0.5);
  s.gain = knob("PJ_HAT_GAIN", 1);
  s.brush = BrushSpec();
  // On bronze nothing gives but the wire itself, which bends: a soft, light
  // touch for each end, and many of them, each on its own (a scatter, not
  // one blow).
  s.brush.tips = int(knob("PJ_HAT_BRUSHTIPS", 48));
  s.brush.tipMass = knob("PJ_HAT_BRUSHTIPMASS", 2.5e-5);
  s.brush.contact = knob("PJ_HAT_BRUSHK", 1.2e4);
  s.brush.together = knob("PJ_HAT_BRUSHTOGETHER", 0.1);
  s.brush.tipLoss = knob("PJ_HAT_BRUSHTIPLOSS", 0.15);
  s.brush.fanLoss = knob("PJ_HAT_BRUSHFANLOSS", 0.4);
  s.brush.rough = knob("PJ_HAT_ROUGH", 3e-6);    // (lathing grooves)
  s.brush.grain = 0.3e-3;
  return s;
}

HiHat::HiHat(double fs, const HiHatSpec& spec)
    : s_(spec), fs_(fs), dt_(1 / fs), top_(fs, spec.top), bot_(fs, spec.bottom) {
  brush_.reset(new Brush(fs, top_, spec.brush, 7));
  np_ = s_.patches;
  auto upTo = [&](Plate& p, double top) {
    int n = 0;
    while (n < p.modes() && p.frequency(n) < top) ++n;
    return std::min((n + 15) / 16 * 16, p.modes());
  };
  // The rims feel the modes up to rimTop when pressed or apart (an economy: there the knocks are
  // few, or held), and up to rimTopLight when the foot holds them lightly together (half open,
  // resting: holdNear), where each knock is the sound: its highs are the sizzle. (Over ~14 kHz a
  // bending half wave, ~6 mm, is about the rims' contact length: averaged out. [E])
  ntLo_ = upTo(top_, s_.rimTop);
  nbLo_ = upTo(bot_, s_.rimTop);
  sT_ = ntHi_ = std::max(ntLo_, upTo(top_, s_.rimTopLight));
  sB_ = nbHi_ = std::max(nbLo_, upTo(bot_, s_.rimTopLight));
  nt_ = ntLo_;
  nb_ = nbLo_;
  phT_.assign(size_t(np_) * sT_, 0);
  phB_.assign(size_t(np_) * sB_, 0);
  px_.resize(np_); py_.resize(np_); fRim_.assign(np_, 0); was_.assign(np_, 0);
  std::vector<float> ph(std::max(top_.modes(), bot_.modes()));
  const double rc = s_.rimAt * top_.radius();
  for (int p = 0; p < np_; ++p) {
    const double th = 2 * kPi * (p + 0.37) / np_;
    px_[p] = float(rc * std::cos(th)); py_[p] = float(rc * std::sin(th));
    top_.shape(rc, th, ph.data());
    std::copy(ph.begin(), ph.begin() + sT_, phT_.begin() + size_t(p) * sT_);
    bot_.shape(rc, th, ph.data());
    std::copy(ph.begin(), ph.begin() + sB_, phB_.begin() + size_t(p) * sB_);
  }
  // What a rim point's two sides give in speed, in one sample, per unit force (with the modes felt).
  for (int hi = 0; hi < 2; ++hi) {
    std::vector<float>& G = hi ? rimGHi_ : rimGLo_;
    const int nt = hi ? ntHi_ : ntLo_, nb = hi ? nbHi_ : nbLo_;
    G.resize(np_);
    const double mT = top_.mass(), mB = bot_.mass(), R = top_.radius();
    for (int p = 0; p < np_; ++p) {
      double g = 1 / mT + 1 / mB + rc * rc * (4 / (mT * R * R) + 4 / (mB * R * R));
      for (int k = 0; k < nt; ++k) g += double(phT_[size_t(p) * sT_ + k]) * phT_[size_t(p) * sT_ + k];
      for (int k = 0; k < nb; ++k) g += double(phB_[size_t(p) * sB_ + k]) * phB_[size_t(p) * sB_ + k];
      G[p] = float(dt_ * g);
    }
  }
  rimG_ = rimGLo_;
  sPhi_.assign(top_.modes(), 0);
  for (int which = 0; which < 2; ++which) {
    Plate& h = which ? bot_ : top_;
    std::vector<float>& rub = which ? rubB_ : rubT_;
    rub.assign((h.modes() + 15) / 16 * 16, 0.0f);
    h.ringShare(rc, rub.data());
    // (Against the middle mode's share: the modes that live at the rim
    // alone, many diameters and no circle, have many times that and go first.)
    std::vector<float> sorted(rub.begin(), rub.begin() + h.modes());
    std::nth_element(sorted.begin(), sorted.begin() + sorted.size() / 2, sorted.end());
    const double mid = sorted[sorted.size() / 2];
    for (float& x : rub) x = float(std::min(x / mid, 20.0) * s_.rimRub / 30);
  }
  // The microphones: each mode by its shape, summed over the plate with
  // every patch's distance and delay at the mode's pitch. A plate in the
  // open sounds from both faces, opposite: below about c / (2 pi R) they
  // cancel, the more the lower the pitch.
  const int kR = 20, kT = 64;
  double fCoin[2];
  for (int which = 0; which < 2; ++which) {
    const PlateSpec& ps = which ? s_.bottom : s_.top;
    fCoin[which] = kC * kC * std::sqrt(12.0) / (2 * kPi * ps.thickness * std::sqrt(ps.E / (ps.rho * (1 - ps.nu * ps.nu))));
  }
  for (int which = 0; which < 2; ++which) {
    Plate& h = which ? bot_ : top_;
    std::vector<float> pm(h.modes());
    for (int mic = 0; mic < 2; ++mic) {
      std::vector<std::complex<double>> g(h.modes());
      const double mx = (mic ? 1 : -1) * s_.micX, mz = s_.micZ + (which ? 0.03 : 0.0);
      const double d0 = std::hypot(mx, mz);
      for (int ir = 0; ir < kR; ++ir)
        for (int it = 0; it < kT; ++it) {
          const double r = h.radius() * (ir + 0.5) / kR, th = 2 * kPi * (it + 0.5) / kT;
          const double dA = 2 * kPi * r * (h.radius() / kR) / kT;
          h.shape(r, th, pm.data());
          const double ddx = r * std::cos(th) - mx, ddy = r * std::sin(th);
          const double d = std::sqrt(ddx * ddx + ddy * ddy + mz * mz);
          for (int k = 0; k < h.modes(); ++k) {
            const double kk = 2 * kPi * h.frequency(k) / kC;
            g[k] += double(pm[k]) * dA * std::exp(std::complex<double>(0, -kk * (d - d0))) / d;
          }
        }
      std::vector<float>& out = which ? micB_[mic] : micT_[mic];
      out.assign((h.modes() + 15) / 16 * 16, 0.0f);
      for (int k = 0; k < h.modes(); ++k) {
        // (Below the pitch where the plate's bending waves outrun sound,
        // only its edge sounds: the share falls as sqrt(f / that pitch).)
        const double eff = std::min(1.0, std::sqrt(h.frequency(k) / fCoin[which]));
        out[k] = float((g[k].real() < 0 ? -1 : 1) * std::abs(g[k]) * kRho / (2 * kPi) * eff * (which ? s_.under : 1.0));
      }
    }
  }
  reset();
}

void HiHat::reset() {
  if (resetting_) return;
  resetting_ = true;
  top_.reset();
  bot_.reset();
  brush_->rest(0);
  t_ = Body();
  b_ = Body();
  b_.ax = s_.tilt;
  // Closed, the foot resting on the pedal.
  target_ = 0;
  land_ = 0;
  landT_ = -1;
  holdNear(true, false);
  rod_ = -force_ / s_.clutchK;
  rodV_ = 0;
  p_ = u_ = 0;
  press_ = 0;
  touching_ = 0;
  knocks_ = 0;
  std::fill(fRim_.begin(), fRim_.end(), 0.0f);
  std::fill(was_.begin(), was_.end(), uint8_t(0));
  stickOn_ = false;
  prev_[0] = prev_[1] = hp_[0] = hp_[1] = hpIn_[0] = hpIn_[1] = 0;
  // Let it settle onto the lower plate.
  asleep_ = false;
  t_.ax = s_.tilt;
  for (int i = 0; i < int(0.2 * fs_); ++i) sample();
  prev_[0] = prev_[1] = hp_[0] = hp_[1] = 0;
  asleep_ = true;
  quiet_ = 0;
  resetting_ = false;
}

void HiHat::pedal(double open, double speed, double force, double leanX, double leanY, double land, double ease) {
  target_ = std::clamp(open, 0.0, 1.0);
  speed_ = std::max(speed, 0.01);
  land_ = target_ <= 0 ? std::min(std::max(land, 0.0), speed_) : 0.0;
  landT_ = -1;
  ease_ = std::max(ease, 1e-4);
  force_ = std::max(force, 1.0);
  leanX_ = leanX; leanY_ = leanY;
  wake();
}

void HiHat::snapPedal(double open) {
  target_ = std::clamp(open, 0.0, 1.0);
  rod_ = target_ > 0 ? target_ * s_.openGap : -force_ / s_.clutchK;
  rodV_ = 0;
  t_.z = target_ * s_.openGap;
  t_.vz = 0;
  // (open from the start: both plates let go of the press they held closed, their modes at rest, and
  // the upper one hanging still at its own lean. Before, the closed pair's static press was released into
  // the first open stroke of a piece: a dark swell over 0.3 s, 6 dB over the next of the same velocity,
  // the centroid 2.2 against 5.5 kHz; the panel, 2026-12-11. Now within 0.5 dB, 6.6 kHz.)
  if (target_ > 0) {
    t_.ax = leanX_;
    t_.ay = leanY_;
    t_.wx = t_.wy = 0;
    top_.reset();
    bot_.reset();
    b_ = Body{};
    b_.ax = s_.tilt;
  }
}

double HiHat::gap() const {
  double g = 1;
  for (int p = 0; p < np_; ++p)
    g = std::min(g, (t_.z + t_.ax * px_[p] + t_.ay * py_[p]) - (b_.z + b_.ax * px_[p] + b_.ay * py_[p]));
  return g;
}

double HiHat::rimSwing() const {
  double m = 0;
  for (int p = 0; p < np_; ++p) {
    double z = 0;
    for (int k = 0; k < nt_; ++k) z += double(phT_[size_t(p) * sT_ + k]) * top_.q()[k];
    m = std::max(m, std::fabs(z));
  }
  return m;
}

double HiHat::tiltOfTop() const { return std::hypot(t_.ax - b_.ax, t_.ay - b_.ay); }

void HiHat::stick(double speed, double r, double theta, bool shoulder) {
  wake();
  sx_ = r * std::cos(theta); sy_ = r * std::sin(theta);
  top_.shape(r, theta, sPhi_.data());
  double g = 0;
  for (int k = 0; k < top_.modes(); ++k) g += double(sPhi_[k]) * sPhi_[k];
  sm_ = shoulder ? 0.030 : 0.012;       // what of the stick is behind the blow (kg)
  sK_ = shoulder ? 4e8 : 1.2e9;         // hickory on bronze: 4/3 E sqrt(R) (N/m^1.5)
  // What the plate gives at that place in one sample, per unit force: its
  // modes, and the plate as a body (its mass, and its tilt by the lever).
  const double m = top_.mass(), I = m * top_.radius() * top_.radius() / 4;
  sG_ = dt_ * dt_ * (g + 1 / m + r * r / I);
  sz_ = t_.z + t_.ax * sx_ + t_.ay * sy_ + top_.height(sPhi_.data()) + 0.05e-3;
  sv_ = -speed;
  stickOn_ = true;
  sAge_ = 0;
}

float HiHat::sample() {
  if (asleep_) {
    if (!stickOn_ && brush_->up()) { side_ = 0; return 0; }
    asleep_ = false;
    quiet_ = 0;
  }
  // The rod: to where the foot wants it.
  const double want = target_ > 0 ? target_ * s_.openGap : -force_ / s_.clutchK;
  double vMax = speed_;
  if (land_ > 0) {
    // (the foot easing off as the rims near: from its speed down to the landing's over the last
    // ease_ of the gap; once they touch, its weight settles onto them over kSettle, back up to its
    // speed: a soft landing, then pressed as firmly as the foot means to)
    constexpr double kSettle = 0.006;
    const double g = gap();
    if (landT_ < 0 && g <= 0) landT_ = 0;
    if (landT_ >= 0) {
      landT_ += dt_;
      vMax = land_ + (speed_ - land_) * std::min(1.0, landT_ / kSettle);
    } else {
      vMax = land_ + (speed_ - land_) * std::clamp(g / ease_, 0.0, 1.0);
    }
  }
  rodV_ = std::clamp((want - rod_) / 0.003, -vMax, vMax);
  rod_ += rodV_ * dt_;
  const double mT = top_.mass(), mB = bot_.mass();
  const double iT = mT * top_.radius() * top_.radius() / 4, iB = mB * bot_.radius() * bot_.radius() / 4;
  double fzT = s_.clutchK * (rod_ - t_.z) + 2 * s_.clutchLoss * std::sqrt(s_.clutchK * mT) * (rodV_ - t_.vz);
  double txT = -s_.wobbleK * (t_.ax - leanX_) - 2 * s_.wobbleLoss * std::sqrt(s_.wobbleK * iT) * t_.wx;
  double tyT = -s_.wobbleK * (t_.ay - leanY_) - 2 * s_.wobbleLoss * std::sqrt(s_.wobbleK * iT) * t_.wy;
  double fzB = -s_.seatK * b_.z - 2 * s_.seatLoss * std::sqrt(s_.seatK * mB) * b_.vz;
  double txB = -s_.seatTiltK * (b_.ax - s_.tilt) - 2 * s_.seatTiltLoss * std::sqrt(s_.seatTiltK * iB) * b_.wx;
  double tyB = -s_.seatTiltK * b_.ay - 2 * s_.seatTiltLoss * std::sqrt(s_.seatTiltK * iB) * b_.wy;
  // The rims.
  const float *qT = top_.q(), *vT = top_.v(), *qB = bot_.q(), *vB = bot_.v();
  float *fT = top_.force(), *fB = bot_.force();
  touching_ = 0;
  double area = 0;
  const double ds = 2 * kPi * s_.rimAt * top_.radius() / np_;
  const double rigidGap = gap();
  const bool near = rigidGap < 1.5e-3;
  for (int p = 0; p < np_; ++p) {
    double g = (t_.z + t_.ax * px_[p] + t_.ay * py_[p]) - (b_.z + b_.ax * px_[p] + b_.ay * py_[p]);
    double gv = (t_.vz + t_.wx * px_[p] + t_.wy * py_[p]) - (b_.vz + b_.wx * px_[p] + b_.wy * py_[p]);
    float f = 0;
    if (near) {
      const float *a = &phT_[size_t(p) * sT_], *b = &phB_[size_t(p) * sB_];
      float zt = 0, wt = 0, zb = 0, wb = 0;
      for (int k = 0; k < nt_; ++k) { zt += a[k] * qT[k]; wt += a[k] * vT[k]; }
      for (int k = 0; k < nb_; ++k) { zb += b[k] * qB[k]; wb += b[k] * vB[k]; }
      g += zt - zb;
      gv += wt - wb;
      if (g < 0) {
        // Pressed together the rims rub: a loss that grows with the press
        // (the foot's weight sets how fast the closed pair dies). The force
        // is found for the end of the sample, as both rims give under it.
        const double c = s_.rimLoss * s_.rimK * -g;
        f = float(std::max(0.0, (s_.rimK * -g - c * gv) / (1 + (c + s_.rimK * dt_) * rimG_[p])));
        ++touching_;
        for (int k = 0; k < nt_; ++k) fT[k] += a[k] * f;
        for (int k = 0; k < nb_; ++k) fB[k] -= b[k] * f;
        fzT += f; txT += f * px_[p]; tyT += f * py_[p];
        fzB -= f; txB -= f * px_[p]; tyB -= f * py_[p];
      }
    }
    fRim_[p] = f;
    if (f > 0 && !was_[p]) ++knocks_;
    was_[p] = f > 0;
    area += std::max(g, s_.leak) * ds;
  }
  {
    double sum = 0;
    for (int p = 0; p < np_; ++p) sum += fRim_[p];
    press_ += 0.01f * (float(sum) - press_);
    if (press_ > 0.01f) {
      // (PJ_HAT_RUBEXP under 1: rims held lightly together slip further under the same rub, the loss
      // as the press to it, the same at 30 N, while the foot holds them near. The default 1: in
      // proportion; 0.5 was tried for the half-open hat and ate its sizzle, Hihat.md 7.3.)
      const float rate = rubExp_ == 1 ? press_ : float(30 * std::pow(press_ / 30.0, rubExp_));
      top_.rub(rubT_.data(), rate);
      bot_.rub(rubB_.data(), rate);
    }
  }
  // The air between: squeezed out through the rims' gap (the faster the
  // narrower), its pressure on both plates.
  {
    const double S = 0.9 * kPi * top_.radius() * top_.radius();
    const double a = kRho * kC * kC / s_.cavity * dt_, dV = S * (t_.vz - b_.vz), u0 = 0.5;
    double p = p_;
    for (int it = 0; it < 6; ++it) {
      const double root = std::sqrt(2 * std::fabs(p) / kRho + u0 * u0);
      const double Q = area * p / (kRho * root), dQ = area / (kRho * root) * (1 - std::fabs(p) / (kRho * root * root));
      const double F = p - p_ - a * (-dV - Q);
      p -= F / (1 + a * dQ);
    }
    p_ = p;
    u_ = std::sqrt(2 * std::fabs(p) / kRho);
    fzT += p * S;
    fzB -= p * S;
  }
  // The stick: its tip against the plate where it is, the force found for
  // the end of the sample (a hard contact: the plate gives under it).
  if (stickOn_) {
    const double h = t_.z + t_.ax * sx_ + t_.ay * sy_ + top_.height(sPhi_.data());
    const double hv = t_.vz + t_.wx * sx_ + t_.wy * sy_ + top_.speed(sPhi_.data());
    const double free = (h - sz_) + dt_ * (hv - sv_), G = sG_ + dt_ * dt_ / sm_;
    double f = 0;
    if (free > 0) {
      double lo = 0, hi = free;  // the dent left once the force has pushed both apart
      for (int it = 0; it < 30; ++it) {
        const double x = 0.5 * (lo + hi);
        if (x + G * sK_ * x * std::sqrt(x) > free) hi = x; else lo = x;
      }
      const double x = 0.5 * (lo + hi);
      f = sK_ * x * std::sqrt(x);
    }
    sv_ += dt_ * f / sm_;
    sz_ += dt_ * sv_;
    if (f > 0) {
      top_.push(sPhi_.data(), float(-f));
      fzT -= f; txT -= f * sx_; tyT -= f * sy_;
    }
    if (++sAge_ > int(0.02 * fs_) || (f == 0 && sv_ > 0)) stickOn_ = false;
  }
  brush_->step();
  // The two bodies.
  t_.vz += dt_ * fzT / mT; t_.z += dt_ * t_.vz;
  t_.wx += dt_ * txT / iT; t_.ax += dt_ * t_.wx;
  t_.wy += dt_ * tyT / iT; t_.ay += dt_ * t_.wy;
  b_.vz += dt_ * fzB / mB; b_.z += dt_ * b_.vz;
  b_.wx += dt_ * txB / iB; b_.ax += dt_ * b_.wx;
  b_.wy += dt_ * tyB / iB; b_.ay += dt_ * b_.wy;
  top_.step();
  bot_.step();
  // The microphones; the rush of air as its own hiss (its strength as the
  // cube of its speed, by the gap it comes through).
  const float rMic = float(std::hypot(s_.micX, s_.micZ));
  const float jet = float(kRho * u_ * u_ * u_ * std::sqrt(s_.jet * area / (2 * kPi)) / (kC * rMic));
  float y[2];
  for (int mic = 0; mic < 2; ++mic) {
    float s = 0;
    const float *mt = micT_[mic].data(), *mb = micB_[mic].data();
    for (int k = 0; k < top_.modes(); ++k) s += mt[k] * vT[k];
    for (int k = 0; k < bot_.modes(); ++k) s += mb[k] * vB[k];
    y[mic] = (s - prev_[mic]) * float(fs_);
    prev_[mic] = s;
    const float w = rng_.uniform() * 1.73f;  // unit rms
    const float a = float(std::exp(-2 * kPi * 1500 * dt_));
    hp_[mic] = a * (hp_[mic] + w - hpIn_[mic]);
    hpIn_[mic] = w;
    y[mic] += jet * hp_[mic];
  }
  const float g = float(s_.gain);
  const float l = g * y[0], r = g * y[1];
  side_ = 0.5f * (l - r);
  const float mono = 0.5f * (l + r);
  if (!std::isfinite(mono) || !std::isfinite(t_.z)) { reset(); return 0; }
  const bool still = std::fabs(want - rod_) < 1e-6 && std::fabs(t_.vz) < 1e-4;
  if (std::fabs(mono) < 1e-6f && still && !stickOn_ && brush_->up()) {
    if (++quiet_ > int(0.3 * fs_)) asleep_ = true;
  } else {
    quiet_ = 0;
  }
  return mono;
}

}  // namespace pajupilli
