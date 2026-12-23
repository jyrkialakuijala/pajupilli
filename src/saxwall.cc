#include "saxwall.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"
#include "vmath.h"

namespace pajupilli {
namespace {

constexpr double kE = 100e9, kRhoW = 8500, kNu = 0.33;  // yellow brass
constexpr int kGX = 24, kGT = 48;                         // the tables' grid along and round

struct Mode {
  int n, fam, sin;  // lobes; 0 the rim's, 1 Donnell's half wave; sin (1) or cos (0)
  double f;
};

}  // namespace


SaxWall::SaxWall(double fs, const std::vector<int>& cells, const std::vector<double>& xi, const std::vector<double>& radius,
                 double cellLen) {
  dt_ = 1 / fs;
  cell_ = cells;
  nc_ = int(cells.size());
  double rm = 0;
  for (double r : radius) rm += r;
  rm /= std::max(1, nc_);
  const double len = cellLen * nc_;
  h_ = knobFrom("PJ_SAX_WALL_H", 0.55e-3, 0, true, "a wall thickness") * std::pow(rm / 0.05, 0.3);  // (the alto's 0.55 mm, thicker on the larger)
  const double gain = std::max(1e-3, knob("PJ_SAX_WALL_GAIN", 1));
  // (the air column loaded by the wall as at its physical size whatever the gain, PJ_SAX_WALL_LOAD x that: grown x30
  // and more, the wall's compliance against a bell cell's air fed back a sample late ran away near Nyquist)
  load_ = float(knob("PJ_SAX_WALL_LOAD", 1) / gain);
  const double rimX = knobFrom("PJ_SAX_WALL_RIM", 2, 0, true, "a frequency factor"), asym = knob("PJ_SAX_WALL_ASYM", 0.02);
  const double memb = knobFrom("PJ_SAX_WALL_MEMB", 1, 0, false, "a stiffening"), zeta = knobFrom("PJ_SAX_WALL_ZETA", 0.004, 0, false, "a damping ratio");
  const double top = std::min(0.4 * fs, 12000.0);
  std::vector<Mode> md;
  const double cb = std::sqrt(kE / (12 * kRhoW * (1 - kNu * kNu)));
  for (int n = 2; n <= 6; ++n) {  // the free rim's ovalling
    const double f = rimX * h_ / (rm * rm) * cb * n * (n * n - 1) / std::sqrt(n * n + 1.0) / (2 * math::kPi);
    for (int s = 0; s < 2; ++s) md.push_back({n, 0, s, f * (s ? 1.004 : 1)});
  }
  for (int n = 0; n <= 4; ++n) {  // Donnell's, one half wave along
    const double lam = math::kPi * rm / len, nl = n * n + lam * lam;
    const double w2 = kE / (kRhoW * (1 - kNu * kNu) * rm * rm) *
                      ((1 - kNu * kNu) * lam * lam * lam * lam / (nl * nl) + h_ * h_ / (12 * rm * rm) * nl * nl);
    const double f = std::sqrt(w2) / (2 * math::kPi);
    for (int s = 0; s < (n ? 2 : 1); ++s) md.push_back({n, 1, s, f * (s ? 1.004 : 1)});
  }
  md.erase(std::remove_if(md.begin(), md.end(), [top](const Mode& m) { return m.f > top; }), md.end());
  if (md.size() > 64) md.resize(64);  // (step's sums)
  n_ = int(md.size());
  auto psi = [&](const Mode& m, double x) { return m.fam == 0 ? x * x : std::sin(math::kPi * x); };
  auto dpsi = [&](const Mode& m, double x) { return m.fam == 0 ? 2 * x : math::kPi * std::cos(math::kPi * x); };  // d/dxi
  auto ang = [](const Mode& m, double t) { return m.n == 0 ? 1.0 : m.sin ? std::sin(m.n * t) : std::cos(m.n * t); };
  auto dang = [](const Mode& m, double t) { return m.n == 0 ? 0.0 : m.sin ? m.n * std::cos(m.n * t) : -m.n * std::sin(m.n * t); };
  // The shapes, their gradients (along, round: per metre) on the grid; the area element.
  const int G = kGX * kGT;
  const double dA = (len / kGX) * (2 * math::kPi * rm / kGT);
  std::vector<double> ph(n_ * G), gx(n_ * G), gt(n_ * G);
  for (int i = 0; i < n_; ++i)
    for (int a = 0; a < kGX; ++a)
      for (int b = 0; b < kGT; ++b) {
        const double x = (a + 0.5) / kGX, t = 2 * math::kPi * (b + 0.5) / kGT;
        const int p = i * G + a * kGT + b;
        ph[p] = psi(md[i], x) * ang(md[i], t);
        gx[p] = dpsi(md[i], x) / len * ang(md[i], t);
        gt[p] = psi(md[i], x) * dang(md[i], t) / rm;
      }
  freq_.resize(n_);
  w2_.resize(n_); dw_.resize(n_); invM_.resize(n_); M_.resize(n_); K_.resize(n_);
  for (int i = 0; i < n_; ++i) {
    double m2 = 0;
    for (int p = 0; p < G; ++p) m2 += ph[i * G + p] * ph[i * G + p];
    const double M = kRhoW * h_ * m2 * dA / gain, w = 2 * math::kPi * md[i].f;
    freq_[i] = md[i].f;
    M_[i] = float(M);
    K_[i] = float(M * w * w);
    invM_[i] = float(1 / M);
    w2_[i] = float(w * w);
    dw_[i] = float(2 * zeta * w);
    wMax_ = std::max(wMax_, w);
  }
  // The air on the wall, by cell: the breathing mode the whole surface, the lobed ones the asymmetry's share.
  coup_.assign(n_ * nc_, 0);
  for (int i = 0; i < n_; ++i)
    for (int c = 0; c < nc_; ++c) {
      const double area = 2 * math::kPi * radius[c] * cellLen * psi(md[i], std::clamp(xi[c], 0.0, 1.0));
      coup_[i * nc_ + c] = float(md[i].n == 0 ? area : area * asym * (md[i].sin ? 0.3 : 1.0));
    }
  // The stretching (von Karman's, as the cymbal's plate: e = |grad w|^2 / 2, its energy c4 |grad w|^4 over the
  // surface, c4 = memb E h / (8 (1 - nu^2))), on a coarse grid of the shapes' gradients: exactly positive, so it
  // only hardens and hands energy between the modes (by their products of three). (The shell's curvature term,
  // (w / R) |grad w|^2, left out: without the in-plane motion that relaxes it (the cymbal's Airy modes) it softened
  // the rim's lobed modes into collapse from 1 % of the thickness; a lobed mode of a ring is inextensional.)
  {
    const int gx0 = 8, gt0 = 16;
    ng_ = gx0 * gt0;
    gdx_.assign(size_t(ng_) * n_, 0);
    gdt_.assign(size_t(ng_) * n_, 0);
    for (int a = 0; a < gx0; ++a)
      for (int b = 0; b < gt0; ++b) {
        const double x = (a + 0.5) / gx0, t = 2 * math::kPi * (b + 0.5) / gt0;
        const int pnt = a * gt0 + b;
        for (int i = 0; i < n_; ++i) {
          gdx_[size_t(pnt) * n_ + i] = float(dpsi(md[i], x) / len * ang(md[i], t));
          gdt_[size_t(pnt) * n_ + i] = float(psi(md[i], x) * dang(md[i], t) / rm);
        }
      }
    c4_ = float(4 * kE * h_ / (8 * (1 - kNu * kNu)) / gain * (len * 2 * math::kPi * rm / ng_));
    // (how strong, at a motion of h of one mode alone, over its own stiffness: for the gate and the sub-steps)
    for (int i = 0; i < n_; ++i) {
      double f = 0;
      for (int pnt = 0; pnt < ng_; ++pnt) {
        const double gx = gdx_[size_t(pnt) * n_ + i] * h_, gt = gdt_[size_t(pnt) * n_ + i] * h_;
        const double s2 = gx * gx + gt * gt;
        f += s2 * s2 / (h_ * h_);
      }
      s4_ = std::max(s4_, c4_ * f / (K_[i] * h_) * h_ / h_);
    }
    // (Unrelaxed, the stretching at a motion of h runs to ~3000 x the lobed modes' stiffness (the alto): a ring's
    // lobed modes are inextensional, their in-plane motion taking up nearly all of it. Scaled so the strongest mode's
    // stretching at h is the flat plate's own, 1.5 x its bending stiffness (von Karman: (Eh/8) k^4 w^4 against
    // (E h^3 / 24) k^4 w^2), x PJ_SAX_WALL_MEMB: the nonlinearity then matters from a few tenths of the thickness, as
    // a shell's (Amabili 2008).)
    if (s4_ > 0) {
      c4_ *= float(1.5 * memb / s4_);
      s4_ = 1.5 * memb;
    }
    (void)ph; (void)gx; (void)gt;
  }
  {
    const double r = knobFrom("PJ_SAX_WALL_GATE", 1e-3, 0, false, "a gate");
    gate_ = h_ * (s4_ > 0 ? std::sqrt(r / s4_) : 1e9);
  }
  q_.assign(n_, 0);
  v_.assign(n_, 0);
  ww_.assign(n_, 0);
  fa_.assign(n_, 0);
  f_.assign(n_, 0);
  pc_.assign(nc_, 0);
  if (knob("PJ_SAX_WALL_INFO", 0) > 0) {
    std::fprintf(stderr, "sax wall: h %.2f mm, radius %.1f mm, length %.0f mm, %d cells, %d modes, stretching at h x%.3g of the stiffness, gate %.2g of h\n",
                 1e3 * h_, 1e3 * rm, 1e3 * len, nc_, n_, s4_, gate_ / h_);
    for (int i = 0; i < n_; ++i) std::fprintf(stderr, "  mode %d: n %d %s %s %.0f Hz\n", i, md[i].n, md[i].fam ? "shell" : "rim", md[i].sin ? "sin" : "cos", md[i].f);
  }
}

void SaxWall::reset() {
  std::fill(q_.begin(), q_.end(), 0.0f);
  std::fill(v_.begin(), v_.end(), 0.0f);
}

double SaxWall::peakOverH() const {
  double m = 0;
  for (int i = 0; i < n_; ++i) m = std::max(m, double(std::fabs(q_[i])));
  return m / h_;
}

double SaxWall::energy() const {
  double e = 0;
  for (int i = 0; i < n_; ++i) {
    const double v = v_[i];
    e += 0.5 * M_[i] * v * v + 0.5 * K_[i] * q_[i] * q_[i];
  }
  return e;
}

double SaxWall::step(Bore& bore) {
  const float* p = bore.s.p();
  for (int c = 0; c < nc_; ++c) pc_[c] = p[cell_[c]];
  for (int i = 0; i < n_; ++i) {
    float f = 0;
    const float* a = &coup_[i * nc_];
    for (int c = 0; c < nc_; ++c) f += a[c] * pc_[c];
    fa_[i] = f;
  }
  // Symplectic Euler in sub-steps short enough for the stiffest mode as the stretching stiffens it
  // (omega dt <= 0.5 at its effective omega, at most 32): the air's force held over the sample.
  float big = 0;
  for (int i = 0; i < n_; ++i) big = std::max(big, std::fabs(q_[i]));
  const double r = big / h_, stiff = std::sqrt(1 + 3 * s4_ * r * r);
  // (omega ds <= PJ_SAX_WALL_COUR (0.8) at the stiffest's effective omega; each mode's omega^2 pre-warped for the step, so its
  // discrete swing keeps its frequency: (2 / ds) sin(omega ds / 2))
  static const double kCour = knobFrom("PJ_SAX_WALL_COUR", 0.8, 0, true, "a Courant number");  // (1.2 ran away grown x300)
  const double want = std::ceil(wMax_ * stiff * dt_ / kCour);
  const int sub = std::isfinite(want) ? int(std::clamp(want, 1.0, 64.0)) : 64;
  const float ds = float(dt_ / sub);
  if (sub != warpSub_) {
    warpSub_ = sub;
    for (int i = 0; i < n_; ++i) {
      const double w = std::sqrt(double(w2_[i])), x = 2 / double(ds) * std::sin(0.5 * w * ds);
      ww_[i] = float(x * x);
    }
  }
  bool ran = false;
  double vsum[64] = {};
  for (int st = 0; st < sub; ++st) {
    for (int i = 0; i < n_; ++i) f_[i] = fa_[i];
    float bg = 0;
    for (int i = 0; i < n_; ++i) bg = std::max(bg, std::fabs(q_[i]));
    if (bg > gate_) {  // f_i -= c4 4 sum_p |grad w|^2 grad w . grad phi_i dA
      for (int pnt = 0; pnt < ng_; ++pnt) {
        const float* ax = &gdx_[size_t(pnt) * n_];
        const float* at = &gdt_[size_t(pnt) * n_];
        float wx = 0, wt = 0;
        for (int i = 0; i < n_; ++i) wx += ax[i] * q_[i], wt += at[i] * q_[i];
        const float sw = c4_ * (wx * wx + wt * wt), sx = sw * wx, sy = sw * wt;
        for (int i = 0; i < n_; ++i) f_[i] -= sx * ax[i] + sy * at[i];
      }
      ran = true;
    }
    for (int i = 0; i < n_; ++i) {
      v_[i] += ds * (invM_[i] * f_[i] - ww_[i] * q_[i] - dw_[i] * v_[i]);
      q_[i] += ds * v_[i];
      vsum[i] += v_[i];
    }
  }
  if (ran) ++nlRuns_;  // (a sample, not a sub-step)
  bool bad = false;
  for (int i = 0; i < n_; ++i) bad |= !std::isfinite(q_[i]) || std::fabs(q_[i]) > 50 * h_;
  if (bad) {  // (a guard: a grown wall run away)
    reset();
    for (int i = 0; i < n_; ++i) vsum[i] = 0;
  }
  double out = 0;
  for (int c = 0; c < nc_; ++c) pc_[c] = 0;
  for (int i = 0; i < n_; ++i) {
    const float v = float(vsum[i] / sub);  // (the sample's mean velocity: the volume it moved)
    const float* a = &coup_[i * nc_];
    for (int c = 0; c < nc_; ++c) pc_[c] += a[c] * v;
  }
  for (int c = 0; c < nc_; ++c) {
    bore.inject(cell_[c], load_ * pc_[c]);  // (the wall moving out takes air from the cell)
    out += pc_[c];
  }
  return out;
}

}  // namespace pajupilli
