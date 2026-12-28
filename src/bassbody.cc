#include "bassbody.h"
#include "kerneltime.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "cellobody_data.h"
#include "knob.h"
#include "rng.h"
#include "violabody_data.h"
#include "violinbody_data.h"

namespace pajupilli {

using namespace bassdata;

extern const BodyData kBassBodyData = {kTopK, kTopInvM, kBackK, kBackInvM, kNodeArea, kRowY, kColX, kAirK, kSlugArea,
                                       kSlugInv, kPlugArea, kPlugInvM, kPostBehind, kBridgeI, kBassJ, kTrebleJ, 250, 700};
static_assert(cellodata::kNX == kNX && cellodata::kNY == kNY && cellodata::kOffsets == kOffsets, "the same grid");
// (A cello's top is 0.65 x the bass's: its sides differ from 0.65 x shorter waves on.)
extern const BodyData kCelloBodyData = {cellodata::kTopK, cellodata::kTopInvM, cellodata::kBackK, cellodata::kBackInvM,
                                        cellodata::kNodeArea, cellodata::kRowY, cellodata::kColX, cellodata::kAirK,
                                        cellodata::kSlugArea, cellodata::kSlugInv, cellodata::kPlugArea, cellodata::kPlugInvM,
                                        cellodata::kPostBehind, cellodata::kBridgeI, cellodata::kBassJ, cellodata::kTrebleJ,
                                        385, 1080, 1, 0.117f};
static_assert(violadata::kNX == kNX && violadata::kNY == kNY && violadata::kOffsets == kOffsets, "the same grid");
// (The viola's top is 0.54 x the cello's: its sides differ from 1.85 x the cello's frequencies on.)
extern const BodyData kViolaBodyData = {violadata::kTopK, violadata::kTopInvM, violadata::kBackK, violadata::kBackInvM,
                                        violadata::kNodeArea, violadata::kRowY, violadata::kColX, violadata::kAirK,
                                        violadata::kSlugArea, violadata::kSlugInv, violadata::kPlugArea, violadata::kPlugInvM,
                                        // (The post 17 mm behind the treble foot, 0.65 of a node, not the design's 7 mm
                                        // (violadata::kPostBehind 0.26): on this grid a post that near pins the foot, and the
                                        // A string, which presses that foot most, came out weak: the open A 5 dB under the
                                        // range's median, 2.4 dB at 17 mm. Viola.md, finding 11.)
                                        0.65f, violadata::kBridgeI, violadata::kBassJ, violadata::kTrebleJ,
                                        710, 2000, 3, 0.038f, float(knob("PJ_AIR_HF", 0.7e-6)),  // (Q 46 at 4.9 kHz, 1000 at A0)
                                        int(knob("PJ_VIOLA_HOLES", 3))};
static_assert(violindata::kNX == kNX && violindata::kNY == kNY && violindata::kOffsets == kOffsets, "the same grid");
// (PJ_VIOLIN_OLD=1: the violin as before the viola's fixes reached it, for listening side by side:
// its body here, its strings and bow in src/bass.cc.)
static const bool kViolinOld = knob("PJ_VIOLIN_OLD", 0) > 0;
// (The violin's top is 0.75 x the viola's: its sides differ from 1.15 x the viola's frequencies on.)
extern const BodyData kViolinBodyData = {violindata::kTopK, violindata::kTopInvM, violindata::kBackK, violindata::kBackInvM,
                                         violindata::kNodeArea, violindata::kRowY, violindata::kColX, violindata::kAirK,
                                         violindata::kSlugArea, violindata::kSlugInv, violindata::kPlugArea, violindata::kPlugInvM,
                                         // (The post 0.65 of a node behind the treble foot, 14.5 mm, the viola's place at the
                                         // violin's size (Viola.md, finding 11), not the design's 0.3 mm, under the foot: of
                                         // 0.0135, 0.25, 0.45, 0.65 and 0.8 the keys' most even (4.4 -> 3.9 dB, G5 .. C#6 on
                                         // the E string 2 .. 4 dB up; the open A 1 dB down: it lies between the body's 370
                                         // and 534 Hz modes, which no place of the post moves). Violin.md, 2026-12-03.)
                                         kViolinOld ? violindata::kPostBehind : float(knob("PJ_VIOLIN_POST", 0.65)),
                                         violindata::kBridgeI, violindata::kBassJ, violindata::kTrebleJ,
                                         // (The f-holes over three cells: a violin's ~72 mm holes over its 22 mm cells. From
                                         // one cell the slice of air at the bridge rang on the holes' plugs at 4.46 and 5.18
                                         // kHz, Q 205 and 295, held down by the air's losses at 2.2e-6 s; over three they are
                                         // gone, and the losses go to the viola's at the violin's size, 0.6e-6 s (Q 46 at
                                         // 5.6 kHz). A0 269 -> 280 Hz.)
                                         820, 2300, 4, 0.031f, float(knob("PJ_AIR_HF", kViolinOld ? 2.2e-6 : 0.6e-6)),
                                         kViolinOld ? 1 : int(knob("PJ_VIOLIN_HOLES", 3))};

BassBody::BassBody(double fs, const BodyData& data) : d_(data), dt_(float(1 / (fs * data.substeps))) {
  fs_ = fs;
  sideA_ = float(1 - std::exp(-2 * M_PI * d_.sideLo * dt_));
  sideB_ = float(1 - std::exp(-2 * M_PI * d_.sideHi * dt_));
  // The air crossing between the body's two halves, in each cell: a slug as long as half the
  // body's width there (centre to centre), through the body's depth.
  sides_ = knob("PJ_AIR_SIDES", 1) > 0;
  const float dx = d_.colX[1] - d_.colX[0], dy = d_.rowY[1] - d_.rowY[0];
  crossArea_ = dx * d_.depth;
  for (int i = 0; i < kNX; ++i) {
    int rows = 0;
    for (int j = 0; j < kNY; ++j) rows += d_.topInvM[j][i] > 0;
    crossInv_[i] = rows >= 2 ? d_.slugInv * dx / (0.5f * rows * dy) : 0.0f;
  }
  // The f-holes: one each side of the bridge, about a fifth of the body's width from its middle.
  holeY_ = 0.2f * kNY * dy;
}

namespace {
// (PJ_POST_BEHIND: the post's place behind the treble foot, as a share of a node's spacing,
// instead of the design's: to try it nearer or further.)
float postBehind(const BodyData& d) {
  static const float kPostKnob = float(knob("PJ_POST_BEHIND", -1));
  return kPostKnob >= 0 ? kPostKnob : d.postBehind;
}
}  // namespace

// The violin's modes at 1.3 .. 1.4 kHz (two of the top's, the f-holes' at 1389 Hz) radiate too strongly: against 17
// recorded violins the body stands ~15 dB over there (Violin.md, the split), and 23 dB over its answer at 659 Hz, so that the
// open E's fundamental lay 17 .. 20 dB under its octave. PJ_VIOLIN_EASE (dB, 6; 0: as designed): their radiation less by so
// much at PJ_VIOLIN_EASE_HZ, falling off over PJ_VIOLIN_EASE_OCT (a Gaussian's sd, octaves). The sound alone (outputs
// 0 .. 5): the feet's motion, which the strings and the bow feel (6 .. 9), stays the design's.
void BassBody::easeModes() {
  static const double kEase = knob("PJ_VIOLIN_EASE", 6), kHz = knob("PJ_VIOLIN_EASE_HZ", 1350), kOct = knob("PJ_VIOLIN_EASE_OCT", 0.15);
  if (kEase == 0 || &d_ != &kViolinBodyData) return;
  auto m = std::make_shared<BodyModes>(*modes_);
  for (int k = 0; k < m->modes; ++k) {
    BodyModes::Group& G = m->groups[size_t(k / 16)];
    const int l = k % 16;
    const double f = std::fabs(std::arg(std::complex<double>(G.lr[l], G.li[l]))) * fs_ / (2 * M_PI);
    if (f < 1) continue;
    const double o = std::log2(f / kHz) / kOct;
    const float g = float(std::pow(10, -kEase * std::exp(-0.5 * o * o) / 20));
    for (int j = 0; j < 6; ++j) G.wr[j][l] *= g, G.wi[j][l] *= g;
  }
  modes_ = m;
}

void BassBody::prepare() {
  dirty_ = false;
  static const bool kGrid = knob("PJ_BODY_GRID", 0) > 0;
  if (grid_ < 0 ? kGrid : grid_ > 0) {
    modes_.reset();
    buildLobes();  // (none on the grid)
    return;
  }
  modes_ = bodyModes({&d_, fs_, rate_, stiff_, airRate_, plateK_, airKs_, postBehind(d_), sides_, plugs_, holeK_});
  easeModes();
  zr_.assign(modes_->groups.size(), BodyModes::v16{});
  zi_.assign(modes_->groups.size(), BodyModes::v16{});
  std::memset(phi_, 0, sizeof phi_);
  std::memset(feet_, 0, sizeof feet_);
  fhole_ = side_ = 0;
  std::memset(dip_, 0, sizeof dip_);
  buildLobes();
}

namespace {
// The mode between lo and hi Hz with the most energy at output o from the bass foot (|w|^2 |b|^2 / (1 - |L|^2)); or,
// lowestWithin > 0, the lowest within that many dB of it.
double strongest(const BodyModes& m, double fs, int o, double lo, double hi, double lowestWithin = 0) {
  std::vector<std::pair<double, double>> all;
  double best = -1, hz = 0;
  for (int k = 0; k < m.modes; ++k) {
    const BodyModes::Group& G = m.groups[k / 16];
    const int l = k % 16;
    const std::complex<double> L(G.lr[l], G.li[l]);
    const double f = std::arg(L) * fs / (2 * M_PI);
    if (f < lo || f > hi) continue;
    const double e = (double(G.wr[o][l]) * G.wr[o][l] + double(G.wi[o][l]) * G.wi[o][l]) *
                     (double(G.b0r[l]) * G.b0r[l] + double(G.b0i[l]) * G.b0i[l]) / std::max(1e-30, 1 - std::norm(L));
    all.push_back({f, e});
    if (e > best) best = e, hz = f;
  }
  if (lowestWithin > 0) {
    std::sort(all.begin(), all.end());
    for (const auto& x : all)
      if (x.second >= best * std::pow(10, -lowestWithin / 10)) return x.first;
  }
  return hz;
}
}  // namespace

void BassBody::dumpModes(double air) const {  // (tests, PJ_BODY_MODES_DUMP: each mode under 1 kHz, its f-hole and bass foot energies, its shift with the air x1.1)
  const auto m = bodyModes({&d_, fs_, rate_, stiff_, airRate_, plateK_, float(air), postBehind(d_), sides_, plugs_, holeK_});
  const auto m2 = bodyModes({&d_, fs_, rate_, stiff_, airRate_, plateK_, float(air * 1.1), postBehind(d_), sides_, plugs_, holeK_});
  auto list = [&](const BodyModes& mm, int o, std::vector<std::pair<double, double>>& out) {
    for (int k = 0; k < mm.modes; ++k) {
      const BodyModes::Group& G = mm.groups[k / 16];
      const int l = k % 16;
      const std::complex<double> L(G.lr[l], G.li[l]);
      const double f = std::arg(L) * fs_ / (2 * M_PI);
      if (f < 20 || f > 1000) continue;
      const double e = (double(G.wr[o][l]) * G.wr[o][l] + double(G.wi[o][l]) * G.wi[o][l]) *
                       (double(G.b0r[l]) * G.b0r[l] + double(G.b0i[l]) * G.b0i[l]) / std::max(1e-30, 1 - std::norm(L));
      out.push_back({f, e});
    }
    std::sort(out.begin(), out.end());
  };
  std::vector<std::pair<double, double>> a, b, c;
  list(*m, 1, a);
  list(*m, 8, b);
  list(*m2, 1, c);
  double ma = 0, mb = 0;
  for (auto& x : a) ma = std::max(ma, x.second);
  for (auto& x : b) mb = std::max(mb, x.second);
  for (size_t i = 0; i < a.size(); ++i) {
    double sh = 0, best = 1e9;  // (the nearest mode with the stiffer air: its shift, %)
    for (auto& x : c) if (std::fabs(x.first - a[i].first) < best) best = std::fabs(x.first - a[i].first), sh = 100 * (x.first / a[i].first - 1);
    std::fprintf(stderr, "mode %7.1f Hz  fhole %6.1f dB  foot %6.1f dB  air+10%% %+5.2f %%\n", a[i].first, 10 * std::log10(a[i].second / ma + 1e-30),
                 10 * std::log10((i < b.size() ? b[i].second : 0) / mb + 1e-30), sh);
  }
}

double BassBody::airHz(double air) const {
  const auto m = bodyModes({&d_, fs_, rate_, stiff_, airRate_, plateK_, float(air), postBehind(d_), sides_, plugs_, holeK_});
  return strongest(*m, fs_, 1, 20, 700, 15);  // (the lowest within 15 dB of the strongest out of the f-holes: the cello's
                                             // 96 Hz at -11.9 dB; the violin's B1- at 372 Hz the strongest)
}

double BassBody::b1Hz(double air) const {
  const auto m = bodyModes({&d_, fs_, rate_, stiff_, airRate_, plateK_, float(air), postBehind(d_), sides_, plugs_, holeK_});
  const double a0 = strongest(*m, fs_, 1, 20, 700, 15);
  return strongest(*m, fs_, 8, 1.3 * a0, 2.2 * a0);  // (the bass foot's velocity)
}

void BassBody::buildLobes() {
  std::memset(lobe_, 0, sizeof lobe_);
  std::memset(hpS_, 0, sizeof hpS_);
  lobes_.clear();
  if (!modes_ || lobeGain_ <= 0) return;
  typedef std::complex<double> cd;
  const BodyModes& m = *modes_;
  const double a = 0.5 * bassdata::kNY * std::fabs(d_.rowY[1] - d_.rowY[0]);  // (half the top's length, m)
  const double G = lobeGain_;
  for (int o = 0; o < 2; ++o) {  // (the high-passes: Butterworth, the bilinear transform)
    const double fc = (o == 0 ? 2.0 : 3.0) * 343.0 / (2 * M_PI * a);
    const double K = std::tan(M_PI * std::min(fc, 0.45 * fs_) / fs_), q = M_SQRT1_2, nrm = 1 / (1 + K / q + K * K);
    hp_[o][0] = float(nrm);
    hp_[o][1] = float(-2 * nrm);
    hp_[o][2] = float(nrm);
    hp_[o][3] = float(2 * (K * K - 1) * nrm);
    hp_[o][4] = float((1 - K / q + K * K) * nrm);
  }
  // Each mode: its pole, its drive from the bass foot, its share of the mix, its order's strengths and its directions.
  struct Mode { cd lam, b, c; double f, g1, g2, dir[8]; };
  std::vector<Mode> ms;
  Rng r(streamSeed(Stream::kBodyLobes, lobeSeed_));
  static const bool kParity = knob("PJ_BODY_LOBES_PARITY", 1) > 0;  // (heard: "all the after are consistently better and more interesting", 2026-12-07)  // (each mode's lobes by its symmetry, below)
  static const bool kParityLog = std::getenv("PJ_BODY_LOBES_LOG") != nullptr;
  auto normal = [&]() {  // (a normal draw: Box-Muller)
    const double u1 = std::max(1e-12, r.unit()), u2 = r.unit();
    return std::sqrt(-2 * std::log(u1)) * std::cos(2 * M_PI * u2);
  };
  for (size_t g = 0; g < m.groups.size(); ++g) {
    const BodyModes::Group& c = m.groups[g];
    for (int l = 0; l < 16; ++l) {
      Mode md;
      md.lam = cd(c.lr[l], c.li[l]);
      md.b = cd(c.b0r[l], c.b0i[l]);
      md.f = std::fabs(std::arg(md.lam)) * fs_ / (2 * M_PI);
      const double ka = 2 * M_PI * md.f * a / 343.0, x1 = ka / 2, x2 = ka / 3;
      md.g1 = G * x1 / std::sqrt(1 + x1 * x1);
      md.g2 = G * x2 * x2 / (1 + x2 * x2);
      double c1[3], c2[5], n1 = 0, n2 = 0;
      for (double& v : c1) { v = normal(); n1 += v * v; }
      for (double& v : c2) { v = normal(); n2 += v * v; }
      if (kParity > 0 && std::abs(md.lam) >= 1e-12) {
        // Each mode by its symmetry (PJ_BODY_LOBES_PARITY; the owner, 2026-12-06: "some modes could send a +/-
        // out-of-phase signal into the lobes, at the same time when another signal is a +/+ signal to the same
        // lobes"). The body is nearly its own mirror image across (bass side against treble side) and through its
        // thickness (top against back): a mode is even or odd under each, and its lobes with it, so a mirrored pair
        // of directions hears it alike (+/+) or opposed (+/-), the next mode perhaps the other way. Both from the
        // mode's own motion in the grid (its far-field shares: the volume's change, the moments' change over the
        // speed of sound), as the violin's low modes are classed (Gough, Bissinger; the owner's catalogue,
        // research/body_lobes.md):
        //   - across: odd as much as it moves across (dipole 0: C2's lower bout rocking side to side, CBR's and A2's
        //     f-holes in and out by turns), even as much as it breathes or moves along (A0, B1-, B1+; C1 along);
        //   - through: odd as much as top and back move together (dipole 2: the in-phase plate bending, the box
        //     neither filling nor emptying), even as much as it breathes or moves in the plane.
        // The soundpost, the bass bar and the f-holes on the top alone mix the classes, as the grid finds them.
        // Each part's class (x across, y along, z out of the top): first order x odd/even, y even/even, z
        // even/odd; second xy odd/even, yz even/odd, xz odd/odd, x^2 - y^2 and 3 z^2 - 1 even/even. The mode's lobe
        // power (both orders) is kept.
        const double m0 = std::abs(cd(c.wr[0][l], c.wi[0][l])), mx = std::abs(cd(c.wr[3][l], c.wi[3][l])),
                     my = std::abs(cd(c.wr[4][l], c.wi[4][l])), mz = std::abs(cd(c.wr[5][l], c.wi[5][l]));
        const double evx = std::hypot(m0, std::hypot(my, mz)), hx = std::hypot(mx, evx);
        const double evz = std::hypot(m0, std::hypot(mx, my)), hz = std::hypot(mz, evz);
        const double ax = hx > 0 ? mx / hx : M_SQRT1_2, sx = hx > 0 ? evx / hx : M_SQRT1_2;
        const double oz = hz > 0 ? mz / hz : M_SQRT1_2, ez = hz > 0 ? evz / hz : M_SQRT1_2;
        if (kParityLog)
          std::fprintf(stderr, "lobe class %7.1f Hz  odd across %.2f  odd through %.2f  (vol %.3g hole %.3g x %.3g y %.3g z %.3g drive %.3g)\n", md.f, ax, oz, m0,
                       std::abs(cd(c.wr[1][l], c.wi[1][l])), mx, my, mz, std::abs(md.b));
        const double w1[3] = {ax * ez, sx * ez, sx * oz}, w2[5] = {ax * ez, sx * oz, ax * oz, sx * ez, sx * ez};
        const double p1 = md.g1 * md.g1, p2 = md.g2 * md.g2;
        double q1 = 0, q2 = 0;
        for (int j = 0; j < 3; ++j) c1[j] *= w1[j], q1 += c1[j] * c1[j];
        for (int j = 0; j < 5; ++j) c2[j] *= w2[j], q2 += c2[j] * c2[j];
        // (the two orders' power shared as the classes give it, their sum the mode's p1 + p2: the expected shares
        // p1 E|w1 c1|^2 / 3 ... so each order keeps its own strength's weight)
        const double e1 = (w1[0] * w1[0] + w1[1] * w1[1] + w1[2] * w1[2]) / 3, e2 = (w2[0] * w2[0] + w2[1] * w2[1] + w2[2] * w2[2] + w2[3] * w2[3] + w2[4] * w2[4]) / 5;
        const double t1 = p1 * e1, t2 = p2 * e2, sc = std::sqrt((p1 + p2) / std::max(1e-30, t1 + t2));
        const double a1 = sc * std::sqrt(t1 / std::max(1e-30, q1)), a2 = sc * std::sqrt(t2 / std::max(1e-30, q2));
        for (int j = 0; j < 3; ++j) md.dir[j] = std::sqrt(3.0) * a1 * c1[j];
        for (int j = 0; j < 5; ++j) md.dir[3 + j] = std::sqrt(5.0) * a2 * c2[j];
      } else {
        n1 = std::sqrt(std::max(n1, 1e-12));
        n2 = std::sqrt(std::max(n2, 1e-12));
        // (each order's parts: its strength x sqrt(its count) x a unit direction: over all directions the order's mean
        // power is g^2 x the mode's own, the room's lobes taking a third (first) and a fifth (second) of each part's)
        for (int j = 0; j < 3; ++j) md.dir[j] = md.g1 * std::sqrt(3.0) * c1[j] / n1;
        for (int j = 0; j < 5; ++j) md.dir[3 + j] = md.g2 * std::sqrt(5.0) * c2[j] / n2;
      }
      // (the mode's share of the mix: the far sound, the f-hole, the bass foot's velocity and its change a sample x
      // the rate, (1 - 1 / lambda) fs on the mode's state)
      const cd v(c.wr[8][l], c.wi[8][l]);
      md.c = std::abs(md.lam) < 1e-12 ? cd(0)  // (a group's empty places: no mode)
                                       : double(mix_[0]) * cd(c.wr[0][l], c.wi[0][l]) + double(mix_[1]) * cd(c.wr[1][l], c.wi[1][l]) +
                                             double(mix_[2]) * v + double(mix_[3]) * fs_ * (1.0 - 1.0 / md.lam) * v;
      ms.push_back(md);
    }
  }
  // How much each mode is scaled (its sound all round and its lobes alike): so that, a third of an octave at a time,
  // the power the instrument sends out over all directions is what it was without lobes (the timbre the hall
  // gathers, the key rows, as heard and approved), only where each overtone goes its own. Found from the body's
  // answer to a force on the bass foot, as the modes give it in closed form (each the real part of a complex pole's
  // state, read the sample before the force comes in), with the parts it has besides (the feet straight to the
  // outputs, the sides' and directions' low-passes): on 240 frequencies from 60 Hz, three rounds.
  const int nf = 240;
  const double fLo = 60, fHi = std::min(16000.0, 0.45 * fs_);
  std::vector<double> fq(nf);
  for (int i = 0; i < nf; ++i) fq[i] = fLo * std::pow(fHi / fLo, double(i) / (nf - 1));
  std::vector<cd> T(nf), hp0(nf), hp1(nf), Tres(nf);
  static const bool kResLog = std::getenv("PJ_BODY_RES_LOG") != nullptr;
  std::vector<cd> rr(ms.size() * nf);  // (each mode's sound in the mix, at each frequency)
  constexpr int kG = BodyModes::kGlobal;
  for (int i = 0; i < nf; ++i) {
    const double w = 2 * M_PI * fq[i] / fs_;
    const cd e1 = std::polar(1.0, -w);
    // (the low-passes' states: (I - ps e1) phi = qs[.][0])
    cd A[kG][kG + 1];
    for (int rw = 0; rw < kG; ++rw) {
      for (int c = 0; c < kG; ++c) A[rw][c] = (rw == c ? 1.0 : 0.0) - double(m.ps[rw][c]) * e1;
      A[rw][kG] = double(m.qs[rw][0]);
    }
    for (int c = 0; c < kG; ++c) {
      int pv = c;
      for (int rw = c + 1; rw < kG; ++rw) if (std::abs(A[rw][c]) > std::abs(A[pv][c])) pv = rw;
      for (int k = 0; k <= kG; ++k) std::swap(A[c][k], A[pv][k]);
      if (std::abs(A[c][c]) < 1e-300) continue;
      for (int rw = 0; rw < kG; ++rw) {
        if (rw == c) continue;
        const cd f = A[rw][c] / A[c][c];
        for (int k = c; k <= kG; ++k) A[rw][k] -= f * A[c][k];
      }
    }
    cd phi[kG];
    for (int c = 0; c < kG; ++c) phi[c] = std::abs(A[c][c]) > 1e-300 ? A[c][kG] / A[c][c] : 0.0;
    cd H[3];  // (the far sound, the f-hole, the bass foot's velocity)
    const int outs[3] = {0, 1, 8};
    for (int q = 0; q < 3; ++q) {
      const int o = outs[q];
      cd h = double(m.d[o][0]);
      for (int c = 0; c < kG; ++c) h += double(m.e[o][c]) * phi[c];
      H[q] = h;
    }
    // (the part of the sound no mode carries: the feet's own path and the low-passes' states)
    Tres[i] = double(mix_[0]) * H[0] + double(mix_[1]) * H[1] + double(mix_[2]) * H[2] + double(mix_[3]) * fs_ * (1.0 - e1) * H[2];
    for (size_t k = 0; k < ms.size(); ++k) {
      const Mode& md = ms[k];
      const cd R = e1 / (1.0 - md.lam * e1), Rc = e1 / (1.0 - std::conj(md.lam) * e1);
      auto real = [&](cd wv) { return 0.5 * (wv * md.b * R + std::conj(wv * md.b) * Rc); };  // (Re(w z)'s spectrum)
      const BodyModes::Group& cg = m.groups[k / 16];
      const int l = int(k % 16);
      H[0] += real(cd(cg.wr[0][l], cg.wi[0][l]));
      H[1] += real(cd(cg.wr[1][l], cg.wi[1][l]));
      H[2] += real(cd(cg.wr[8][l], cg.wi[8][l]));
      rr[k * nf + i] = real(md.c);
    }
    T[i] = double(mix_[0]) * H[0] + double(mix_[1]) * H[1] + double(mix_[2]) * H[2] + double(mix_[3]) * fs_ * (1.0 - e1) * H[2];
    auto biq = [&](const float* c) { return (double(c[0]) + double(c[1]) * e1 + double(c[2]) * e1 * e1) / (1.0 + double(c[3]) * e1 + double(c[4]) * e1 * e1); };
    hp0[i] = biq(hp_[0]);
    hp1[i] = biq(hp_[1]);
  }
  if (kResLog) {
    std::fprintf(stderr, "body: the part no mode carries, against the whole (dB, power per octave):");
    for (double fc = 62.5; fc < fHi; fc *= 2) {
      double pr = 0, pt = 0;
      for (int i = 0; i < nf; ++i)
        if (fq[i] >= fc / M_SQRT2 && fq[i] < fc * M_SQRT2) pr += std::norm(Tres[i]), pt += std::norm(T[i]);
      if (pt > 0) std::fprintf(stderr, " %.0f:%+.1f", fc, 10 * std::log10(std::max(1e-30, pr) / pt));
    }
    std::fprintf(stderr, "\n");
  }
  // The sound heard all round: a shelf on the whole (shelf()), two first-order steps at the orders' onsets, down to
  // 1 / sqrt(1 + G^2) and 1 / sqrt(1 + 2 G^2): what goes into the lobes is taken from it; and a third back up to 1 from
  // 0.7 x the highest mode that carries the sound (above it no mode is left to carry lobes: the body's highest octave kept whole).
  // (the highest mode that carries a tenth or more of the sound at its own frequency, as the closed form below finds it)
  double fTop = 0;
  // (what the lobes carry against what the shelf took, as measured by the instrument's answer to a force on its
  // bass foot (tools: lobe power over all directions against the sound without them, four instruments of each, G
  // 0.6), dB an octave from 250 Hz to 16 kHz: the closed form here drives the bass foot alone, the instrument's
  // bridge both and its strings answer; this takes the difference out)
  static const double kTab[4][7] = {{7.2, 2.2, -1.2, -1.5, -0.8, -0.4, 0},   // (the violin)
                                    {4.0, -0.8, -3.4, -2.9, -1.0, 0.2, 0},   // (the viola)
                                    {0.1, -4.7, -0.2, 0.0, -0.4, 1.5, 0},    // (the cello)
                                    {-6.0, -2.5, -3.6, 0.0, -3.2, 3.8, 0}};  // (the double bass; two rounds)
  const double* tab = &d_ == &kViolinBodyData ? kTab[0] : &d_ == &kViolaBodyData ? kTab[1] : &d_ == &kCelloBodyData ? kTab[2] : kTab[3];
  static const bool kCal = knob("PJ_BODY_LOBES_CAL", 1) > 0;
  auto tabAt = [&](double f) {
    if (!kCal) return 1.0;
    const double u = std::clamp(std::log2(f / 250), 0.0, 6.0);
    const int i = std::min(5, int(u));
    return std::pow(10, std::clamp(tab[i] + (u - i) * (tab[i + 1] - tab[i]), -6.0, 6.0) / 10);
  };
  for (size_t k = 0; k < ms.size(); ++k) {
    if (ms[k].f < fLo || ms[k].f > fHi) continue;
    const int i = std::clamp(int(std::lround((nf - 1) * std::log(ms[k].f / fLo) / std::log(fHi / fLo))), 0, nf - 1);
    if (std::abs(rr[k * nf + i]) >= 0.1 * std::abs(T[i])) fTop = std::max(fTop, ms[k].f);
  }
  if (fTop <= 0) fTop = fHi;
  for (int o = 0; o < 3; ++o) {
    const double fc = o == 2 ? std::min(0.7 * fTop, 0.45 * fs_) : (o == 0 ? 2.0 : 3.0) * 343.0 / (2 * M_PI * a);
    shelfP_[o] = float(std::exp(-2 * M_PI * fc / fs_));
    shelfA_[o] = float(o == 0 ? 1 / std::sqrt(1 + G * G) : o == 1 ? std::sqrt((1 + G * G) / (1 + 2 * G * G)) : std::sqrt(1 + 2 * G * G));
  }
  std::vector<double> sh2(nf);
  for (int i = 0; i < nf; ++i) {
    const cd e1 = std::polar(1.0, -2 * M_PI * fq[i] / fs_);
    cd S = 1;
    for (int o = 0; o < 3; ++o) {
      const cd lp = (1.0 - double(shelfP_[o])) / (1.0 - double(shelfP_[o]) * e1);
      S *= lp + double(shelfA_[o]) * (1.0 - lp);
    }
    sh2[i] = std::norm(S);
  }
  // The lobes: each mode's, x a factor found a third of an octave at a time, so that their power over all
  // directions is what the shelf took from the sound all round (its power x (1 - |S|^2)): the instrument's power
  // over all directions as before at every frequency, only spread. Three rounds (a mode's lobes reach its
  // neighbours' frequencies too).
  // The part no mode carries, its own lobes (PJ_BODY_LOBES_RES; resLobes): octave bands from the first order's onset
  // (ka 2), each band's directions drawn as a mode's (its orders' strengths at the band's middle), each scaled so its
  // lobes carry what the shelf took from that part in its band; the modes' lobes then make up the rest.
  static const bool kRes = knob("PJ_BODY_LOBES_RES", 0) > 0;
  nRes_ = 0;
  std::vector<std::vector<cd>> rb;  // [band][frequency]: the part's sound in the band
  std::vector<std::array<double, 8>> rdir;
  if (kRes) {
    const double e0 = 2 * 343.0 / (2 * M_PI * a);
    while (nRes_ < kResBands && e0 * std::exp2(nRes_) < 0.45 * fs_) {
      resLp_[nRes_] = float(1 - std::exp(-2 * M_PI * e0 * std::exp2(nRes_) / fs_));
      ++nRes_;
    }
    rb.assign(nRes_, std::vector<cd>(nf));
    for (int i = 0; i < nf; ++i) {
      const cd e1 = std::polar(1.0, -2 * M_PI * fq[i] / fs_);
      cd lp[kResBands + 1];
      for (int b = 0; b < nRes_; ++b) lp[b] = double(resLp_[b]) / (1.0 - (1.0 - double(resLp_[b])) * e1);
      for (int b = 0; b < nRes_; ++b) rb[b][i] = Tres[i] * ((b + 1 < nRes_ ? lp[b + 1] : cd(1)) - lp[b]);
    }
    for (int b = 0; b < nRes_; ++b) {
      const double f = e0 * std::exp2(b + 0.5), ka = 2 * M_PI * f * a / 343.0, x1 = ka / 2, x2 = ka / 3;
      const double g1 = G * x1 / std::sqrt(1 + x1 * x1), g2 = G * x2 * x2 / (1 + x2 * x2);
      double c1[3], c2[5], n1 = 0, n2 = 0;
      for (double& v : c1) { v = normal(); n1 += v * v; }
      for (double& v : c2) { v = normal(); n2 += v * v; }
      std::array<double, 8> dd{};
      for (int j = 0; j < 3; ++j) dd[size_t(j)] = g1 * std::sqrt(3.0) * c1[j] / std::sqrt(std::max(n1, 1e-12));
      for (int j = 0; j < 5; ++j) dd[size_t(3 + j)] = g2 * std::sqrt(5.0) * c2[j] / std::sqrt(std::max(n2, 1e-12));
      // (its scale: what the shelf took from the part in the band, against its lobes' power there)
      double po = 0, pn = 0;
      for (int i = 0; i < nf; ++i) {
        po += std::max(0.0, 1 - sh2[i]) * std::norm(rb[b][i]) * tabAt(fq[i]);
        double p = 0;
        for (int j = 0; j < 3; ++j) p += std::norm(hp0[i] * dd[size_t(j)] * rb[b][i]) / 3;
        for (int j = 0; j < 5; ++j) p += std::norm(hp1[i] * dd[size_t(3 + j)] * rb[b][i]) / 5;
        pn += p;
      }
      const double k = pn > 0 ? std::sqrt(po / pn) : 0.0;
      for (double& v : dd) v *= k;
      rdir.push_back(dd);
      for (int o = 0; o < kLobeOut; ++o) resDir_[b][o] = float(dd[size_t(o)]);
    }
  }
  std::vector<double> sc(ms.size(), 1.0), pOld(nf), pNew(nf);
  for (int round = 0; round < 3; ++round) {
    for (int i = 0; i < nf; ++i) {
      cd l1[3] = {}, l2[5] = {};
      for (int b = 0; b < nRes_; ++b) {
        for (int j = 0; j < 3; ++j) l1[j] += rdir[size_t(b)][size_t(j)] * rb[b][i];
        for (int j = 0; j < 5; ++j) l2[j] += rdir[size_t(b)][size_t(3 + j)] * rb[b][i];
      }
      for (size_t k = 0; k < ms.size(); ++k) {
        const cd x = sc[k] * rr[k * nf + i];
        for (int j = 0; j < 3; ++j) l1[j] += ms[k].dir[j] * x;
        for (int j = 0; j < 5; ++j) l2[j] += ms[k].dir[3 + j] * x;
      }
      double p = 0;
      for (const cd& v : l1) p += std::norm(hp0[i] * v) / 3;
      for (const cd& v : l2) p += std::norm(hp1[i] * v) / 5;
      pOld[i] = std::max(0.0, 1 - sh2[i]) * std::norm(T[i]) * tabAt(fq[i]);  // (the power the lobes should carry)
      pNew[i] = p;
    }
    for (size_t k = 0; k < ms.size(); ++k) {
      if (ms[k].f < fLo) continue;
      double po = 0, pn = 0;
      for (int i = 0; i < nf; ++i)
        if (std::fabs(std::log2(fq[i] / ms[k].f)) <= 1.0 / 6) { po += pOld[i]; pn += pNew[i]; }
      if (pn > 0) sc[k] = std::min(4.0, sc[k] * std::sqrt(po / pn));
    }
  }
  if (std::getenv("PJ_BODY_LOBES_LOG")) {
    std::fprintf(stderr, "  (lobes: %zu modes, the highest %.0f Hz; their power against what the shelf took:", ms.size(), fTop);
    for (double f0 = 125; f0 < fHi; f0 *= 2) {
      double po = 0, pn = 0, pt = 0;
      for (int i = 0; i < nf; ++i) if (fq[i] >= f0 && fq[i] < 2 * f0) { po += pOld[i]; pn += pNew[i]; pt += std::norm(T[i]); }
      std::fprintf(stderr, " %g Hz %+.2f dB (shelf %.1f dB)", f0, 10 * std::log10(std::max(1e-300, pn) / std::max(1e-300, po)), 10 * std::log10(std::max(1e-300, (pt - po) / pt)));
    }
    std::fprintf(stderr, ")\n");
  }
  lobes_.resize(m.groups.size());
  for (size_t k = 0; k < ms.size(); ++k) {
    LobeGroup& L = lobes_[k / 16];
    const int l = int(k % 16);
    double kk[kLobeOut];
    for (int j = 0; j < 8; ++j) kk[j] = sc[k] * ms[k].dir[j];
    for (int j = 0; j < kLobeOut; ++j) {
      L.wr[j][l] = float(ms[k].c.real() * kk[j]);
      L.wi[j][l] = float(ms[k].c.imag() * kk[j]);
    }
  }
}

void BassBody::lobeFilter(float* y) {
  for (int o = 0; o < kLobeOut; ++o) {  // (transposed direct form II)
    const float* c = hp_[o >= 3 && o < 8 ? 1 : 0];
    const float x = y[o], v = c[0] * x + hpS_[o][0];
    hpS_[o][0] = c[1] * x - c[3] * v + hpS_[o][1];
    hpS_[o][1] = c[2] * x - c[4] * v;
    y[o] = v;
  }
}

float BassBody::stepModes(float bassFoot, float trebleFoot) {
  PJ_KERNEL_TIME("BassBody::stepModes");
  using v16 = BodyModes::v16;
  const BodyModes& m = *modes_;
  constexpr int kG = BodyModes::kGlobal, kO = BodyModes::kOut;
  // The low-passes' own states (the sides', the directions'), driven by the feet.
  float phi[kG];
  for (int r = 0; r < kG; ++r) {
    float s = m.qs[r][0] * bassFoot + m.qs[r][1] * trebleFoot;
    for (int c = 0; c < kG; ++c) s += m.ps[r][c] * phi_[c];
    phi[r] = s;
  }
  std::memcpy(phi_, phi, sizeof phi);
  if (!m.plug.empty()) return stepModesPlugs(phi, bassFoot, trebleFoot);
  // The modes, 16 at a time: each output's share of their states, then their step.
  v16 acc[kO] = {};
  const int ng = int(m.groups.size());
  if (!lobes_.empty()) {
    v16 accL[kLobeOut] = {};
    for (int g = 0; g < ng; ++g) {
      const BodyModes::Group& c = m.groups[g];
      const LobeGroup& L = lobes_[g];
      const v16 zr = zr_[g], zi = zi_[g];
      for (int o = 0; o < kO; ++o) acc[o] += c.wr[o] * zr - c.wi[o] * zi;
      for (int o = 0; o < kLobeOut; ++o) accL[o] += L.wr[o] * zr - L.wi[o] * zi;
      zr_[g] = c.lr * zr - c.li * zi + c.b0r * bassFoot + c.b1r * trebleFoot;
      zi_[g] = c.lr * zi + c.li * zr + c.b0i * bassFoot + c.b1i * trebleFoot;
    }
    for (int o = 0; o < kLobeOut; ++o) {
      float t = 0;
      for (int l = 0; l < 16; ++l) t += accL[o][l];
      lobe_[o] = t;
    }
  } else
    for (int g = 0; g < ng; ++g) {
      const BodyModes::Group& c = m.groups[g];
      const v16 zr = zr_[g], zi = zi_[g];
      for (int o = 0; o < kO; ++o) acc[o] += c.wr[o] * zr - c.wi[o] * zi;
      zr_[g] = c.lr * zr - c.li * zi + c.b0r * bassFoot + c.b1r * trebleFoot;
      zi_[g] = c.lr * zi + c.li * zr + c.b0i * bassFoot + c.b1i * trebleFoot;
    }
  float y[kO], res[kO];
  for (int o = 0; o < kO; ++o) {
    float s = m.d[o][0] * bassFoot + m.d[o][1] * trebleFoot;
    for (int r = 0; r < kG; ++r) s += m.e[o][r] * phi[r];
    res[o] = s;
    for (int l = 0; l < 16; ++l) s += acc[o][l];
    y[o] = s;
  }
  if (!lobes_.empty()) {
    resLobes(res[0], res[1], res[8]);
    lobeFilter(lobe_);
  }
  fhole_ = y[1];
  side_ = y[2];
  dip_[0] = y[3];
  dip_[1] = y[4];
  dip_[2] = y[5];
  feet_[0] = y[6];
  feet_[1] = y[7];
  feet_[2] = y[8];
  feet_[3] = y[9];
  return y[0];
}

// stepModes with the f-holes' plugs as inputs and outputs too (setPlugs: BodyModes::plug); phi: the low-passes'
// states as stepModes found them from the feet alone, the plugs' pushes added here.
float BassBody::stepModesPlugs(float* phi, float bassFoot, float trebleFoot) {
  using v16 = BodyModes::v16;
  const BodyModes& m = *modes_;
  constexpr int kG = BodyModes::kGlobal, kO = BodyModes::kOut, kP = BodyModes::kPlugOut;
  const float p0 = push_[0], p1 = push_[1];
  for (int r = 0; r < kG; ++r) phi[r] += m.qsPlug[r][0] * p0 + m.qsPlug[r][1] * p1;
  std::memcpy(phi_, phi, sizeof phi_);
  v16 acc[kO] = {}, accP[kP] = {}, accL[kLobeOut] = {};
  const int ng = int(m.groups.size());
  for (int g = 0; g < ng; ++g) {
    const BodyModes::Group& c = m.groups[g];
    const BodyModes::PlugGroup& cp = m.plug[g];
    const v16 zr = zr_[g], zi = zi_[g];
    for (int o = 0; o < kO; ++o) acc[o] += c.wr[o] * zr - c.wi[o] * zi;
    for (int o = 0; o < kP; ++o) accP[o] += cp.wr[o] * zr - cp.wi[o] * zi;
    if (!lobes_.empty())
      for (int o = 0; o < kLobeOut; ++o) accL[o] += lobes_[g].wr[o] * zr - lobes_[g].wi[o] * zi;
    zr_[g] = c.lr * zr - c.li * zi + c.b0r * bassFoot + c.b1r * trebleFoot + cp.b2r * p0 + cp.b3r * p1;
    zi_[g] = c.lr * zi + c.li * zr + c.b0i * bassFoot + c.b1i * trebleFoot + cp.b2i * p0 + cp.b3i * p1;
  }
  float y[kO], res[kO];
  for (int o = 0; o < kO; ++o) {
    float s = m.d[o][0] * bassFoot + m.d[o][1] * trebleFoot + m.dPlug[o][0] * p0 + m.dPlug[o][1] * p1;
    for (int r = 0; r < kG; ++r) s += m.e[o][r] * phi[r];
    res[o] = s;
    for (int l = 0; l < 16; ++l) s += acc[o][l];
    y[o] = s;
  }
  float yp[kP];
  for (int o = 0; o < kP; ++o) {
    float s = m.dOut[o][0] * bassFoot + m.dOut[o][1] * trebleFoot + m.dOut[o][2] * p0 + m.dOut[o][3] * p1;
    for (int l = 0; l < 16; ++l) s += accP[o][l];
    yp[o] = s;
  }
  fhole_ = y[1];
  side_ = y[2];
  dip_[0] = y[3];
  dip_[1] = y[4];
  dip_[2] = y[5];
  feet_[0] = y[6];
  feet_[1] = y[7];
  feet_[2] = y[8];
  feet_[3] = y[9];
  plugV_[0] = yp[0];
  plugV_[1] = yp[1];
  plugPh_[0] = yp[2];
  plugPh_[1] = yp[3];
  if (!lobes_.empty())
    for (int o = 0; o < kLobeOut; ++o) {
      float t = 0;
      for (int l = 0; l < 16; ++l) t += accL[o][l];
      lobe_[o] = t;
    }
  if (!lobes_.empty()) {
    resLobes(res[0], res[1], res[8]);
    lobeFilter(lobe_);
  }
  return y[0];
}

void BassBody::reset() {
  for (auto& z : zr_) z = BodyModes::v16{};
  for (auto& z : zi_) z = BodyModes::v16{};
  std::memset(phi_, 0, sizeof phi_);
  std::memset(hpS_, 0, sizeof hpS_);
  std::memset(lobe_, 0, sizeof lobe_);
  std::memset(resS_, 0, sizeof resS_);
  res8Prev_ = 0;
  std::memset(shelfLp_, 0, sizeof shelfLp_);
  std::memset(feet_, 0, sizeof feet_);
  std::memset(w_, 0, sizeof w_);
  std::memset(v_, 0, sizeof v_);
  std::memset(f_, 0, sizeof f_);
  std::memset(fPrev_, 0, sizeof fPrev_);
  std::memset(plugW_, 0, sizeof plugW_);
  std::memset(plugV_, 0, sizeof plugV_);
  std::memset(plugPh_, 0, sizeof plugPh_);
  std::memset(crossW_, 0, sizeof crossW_);
  std::memset(crossV_, 0, sizeof crossV_);
  std::memset(dip_, 0, sizeof dip_);
  std::memset(dip1_, 0, sizeof dip1_);
  std::memset(momPrev_, 0, sizeof momPrev_);
  std::memset(pressPrev_, 0, sizeof pressPrev_);
  side_ = side1_ = dipPrev_ = 0;
  std::memset(slugW_, 0, sizeof slugW_);
  std::memset(slugV_, 0, sizeof slugV_);
}

float BassBody::stepOne(float bassFoot, float trebleFoot) {
  // (the design's numbers as locals, under the names the generated header gives them)
  const float (*K[2])[kNY][kNX] = {d_.topK, d_.backK};
  const float (*invM[2])[kNX] = {d_.topInvM, d_.backInvM};
  const float kNodeArea = d_.nodeArea, kSlugInv = d_.slugInv, kPlugArea = d_.plugArea, kPlugInvM = d_.plugInvM;
  const float kPostBehind = postBehind(d_);
  const float* const kRowY = d_.rowY;
  const float* const kColX = d_.colX;
  const float* const kAirK = d_.airK;
  const float* const kSlugArea = d_.slugArea;
  const int kBridgeI = d_.bridgeI, kBassJ = d_.bassJ, kTrebleJ = d_.trebleJ;
  // --- Collect the forces. The plates' stiffness: each mass and its 13
  // neighbours (rows of 16: one register each). The air cells' volumes: the
  // plates' rows summed down each column (one register).
  alignas(64) float vol[2][kNX];  // [the bass side's half, the treble side's]
  for (int i = 0; i < kNX; ++i) vol[0][i] = vol[1][i] = 0;
  for (int p = 0; p < 2; ++p) {
    for (int j = 0; j < kNY; ++j) {
      float* f = f_[p][j];
      for (int i = 0; i < kNX; ++i) f[i] = 0;
      for (int o = 0; o < kOffsets; ++o) {
        const float* c = K[p][o][j];
        const float* w = &w_[p][j + kPad + kOffJ[o]][kPad + kOffI[o]];
        for (int i = 0; i < kNX; ++i) f[i] -= c[i] * w[i];
      }
      const float* w = &w_[p][j + kPad][kPad];
      float* vs = vol[j >= kNY / 2];
      for (int i = 0; i < kNX; ++i) vs[i] += kNodeArea * w[i];
    }
  }
  // The wood's internal friction: the stiffness force's rate of change.
  for (int p = 0; p < 2; ++p)
    for (int j = 0; j < kNY; ++j) {
      float* f = f_[p][j];
      float* fp = fPrev_[p][j];
      for (int i = 0; i < kNX; ++i) {
        const float fk = plateK_ * f[i];
        f[i] = fk + stiff_ / dt_ * (fk - fp[i]);
        fp[i] = fk;
      }
    }
  // The air: 16 cells along the body. Each cell's volume: the plates over it,
  // the slugs of air leaving it for its neighbours, the f-holes' plugs (at
  // the bridge's cell). Its pressure pushes the plates, the slugs, the plugs.
  // (Each half of a cell has half its volume and half its passages; the air crosses between
  // the halves. Moved alike, the two halves are the one column of before.)
  alignas(64) float press[2][kNX + 1];
  for (int s = 0; s < 2; ++s) {
    for (int i = 0; i < kNX; ++i)
      vol[s][i] += 0.5f * (kSlugArea[i] * slugW_[s][i + 1] - (i > 0 ? kSlugArea[i - 1] : 0.0f) * slugW_[s][i]) +
                   (s == 0 ? crossArea_ : -crossArea_) * crossW_[i];
    if (d_.holeCells >= 3) {
      vol[s][kBridgeI - 1] += 0.125f * kPlugArea * plugW_[s];
      vol[s][kBridgeI] += 0.25f * kPlugArea * plugW_[s];
      vol[s][kBridgeI + 1] += 0.125f * kPlugArea * plugW_[s];
    } else {
      vol[s][kBridgeI] += 0.5f * kPlugArea * plugW_[s];
    }
  }
  for (int i = 0; i < kNX; ++i) {
    if (sides_) {
      press[0][i] = -2 * airKs_ * kAirK[i] * vol[0][i];
      press[1][i] = -2 * airKs_ * kAirK[i] * vol[1][i];
    } else {
      press[0][i] = press[1][i] = -airKs_ * kAirK[i] * (vol[0][i] + vol[1][i]);
    }
  }
  press[0][kNX] = press[1][kNX] = 0;
  for (int p = 0; p < 2; ++p)
    for (int j = 0; j < kNY; ++j) {
      float* f = f_[p][j];
      const float* im = invM[p][j];
      const float* pr = press[j >= kNY / 2];
      for (int i = 0; i < kNX; ++i) f[i] += im[i] > 0 ? pr[i] * kNodeArea : 0.0f;
    }
  // The bridge's feet.
  f_[0][kBassJ][kBridgeI] += bassFoot;
  f_[0][kTrebleJ][kBridgeI] += trebleFoot;
  // The sound post, a little behind the treble foot: rigid. Its ends (a point
  // of the top, the point of the back under it) move together: the top going
  // in is the back going out (both displacements are outward-positive, so
  // their sum there stays 0). The post's force is whatever keeps it so after
  // this step, with all the other forces known.
  {
    const int r = kTrebleJ + kPad, c = kBridgeI + kPad;
    const float a = 1 - kPostBehind, b = kPostBehind;
    const float keep = 1 - rate_ * dt_;
    float g = 0, gv = 0, ga = 0, cmc = 0;
    for (int p = 0; p < 2; ++p) {
      const float i0 = invM[p][kTrebleJ][kBridgeI], i1 = invM[p][kTrebleJ][kBridgeI + 1];
      g += a * w_[p][r][c] + b * w_[p][r][c + 1];
      gv += a * v_[p][r][c] + b * v_[p][r][c + 1];
      ga += a * f_[p][kTrebleJ][kBridgeI] * i0 + b * f_[p][kTrebleJ][kBridgeI + 1] * i1;
      cmc += a * a * i0 + b * b * i1;
    }
    const float lambda = (-g / (dt_ * dt_) - keep * gv / dt_ - ga) / cmc;
    for (int p = 0; p < 2; ++p) {
      f_[p][kTrebleJ][kBridgeI] += lambda * a;
      f_[p][kTrebleJ][kBridgeI + 1] += lambda * b;
    }
  }
  // --- Velocities, then displacements; the radiated sound: the volume's
  // acceleration.
  const float keep = 1 - rate_ * dt_;
  float accel = 0, dipY = 0, dipX = 0;
  float mom[3] = {0, 0, 0};  // the displaced volume's moments (both plates): across, along, out of the top
  for (int p = 0; p < 2; ++p)
    for (int j = 0; j < kNY; ++j) {
      const float* f = f_[p][j];
      const float* im = invM[p][j];
      float* v = &v_[p][j + kPad][kPad];
      float* w = &w_[p][j + kPad][kPad];
      float s = 0, sx = 0;
      for (int i = 0; i < kNX; ++i) {
        const float a = f[i] * im[i];
        s += a;
        sx += a * kColX[i];
        v[i] = keep * v[i] + a * dt_;
        w[i] += v[i] * dt_;
      }
      accel += kNodeArea * s;
      mom[0] += kNodeArea * s * kRowY[j];
      mom[1] += kNodeArea * sx;
      mom[2] += (p == 0 ? 0.5f : -0.5f) * d_.depth * kNodeArea * s;
      if (p == 0) {  // where on the top the motion is: across it, along it
        dipY += kNodeArea * s * kRowY[j];
        dipX += kNodeArea * sx;
      }
    }
  // To one side of the bass the top's near half is heard a little earlier
  // than its far half: the sound there is the whole volume's (above) plus
  // the rate of change of the motion's moment across the top, over the speed
  // of sound (the first term of the top's directivity; with a share of the
  // moment along the top, for ears or microphones not level with its middle).
  // Each resonance of the plates has its own moment, so each overtone its own
  // balance between the two sides.
  {
    const float m = dipY + 0.5f * dipX;
    // (That first term holds while the top is small against the wavelength:
    // up to ~250 Hz. Above, the difference stops growing: a low-pass there.)
    side1_ += sideA_ * ((m - dipPrev_) / (dt_ * 349.5f) - side1_);
    // (Higher still, the top's patches are many and small: their differences
    // average out towards the sides: a second, gentler low-pass at 700 Hz.)
    side_ += sideB_ * (side1_ - side_);
    dipPrev_ = m;
  }
  // (The air along the body rubs on the plates and ribs: more loss than the
  // plugs in the f-holes.)
  const float keepAir = 1 - airRate_ * dt_, keepSlug = 1 - 4 * airRate_ * dt_;
  // (The air's losses that grow with frequency: BodyData::airHf. The plates feel the pressure
  // itself, above.)
  if (d_.airHf > 0) {
    const float h = d_.airHf / dt_;
    for (int s = 0; s < 2; ++s)
      for (int i = 0; i < kNX; ++i) {
        const float p = press[s][i];
        press[s][i] = p + h * (p - pressPrev_[s][i]);
        pressPrev_[s][i] = p;
      }
  }
  for (int s = 0; s < 2; ++s)
    for (int i = 0; i + 1 < kNX; ++i) {  // slug i: between cells i and i + 1 (slugW_[i + 1])
      const float a = (press[s][i] - press[s][i + 1]) * kSlugInv;
      slugV_[s][i + 1] = keepSlug * slugV_[s][i + 1] + a * dt_;
      slugW_[s][i + 1] += slugV_[s][i + 1] * dt_;
    }
  if (sides_)
    for (int i = 0; i < kNX; ++i) {  // across, from the bass side's half to the treble side's
      const float a = (press[0][i] - press[1][i]) * crossInv_[i];
      crossV_[i] = keepSlug * crossV_[i] + a * dt_;
      crossW_[i] += crossV_[i] * dt_;
    }
  // The two f-holes, each from its own half: the air out of both together (the air resonance:
  // heard all round), or in at one and out at the other (heard to the sides, with opposite signs).
  fhole_ = 0;
  for (int s = 0; s < 2; ++s) {
    // (a long hole feels its cells' pressures as it takes its air from them)
    const float ph = d_.holeCells >= 3 ? 0.25f * press[s][kBridgeI - 1] + 0.5f * press[s][kBridgeI] + 0.25f * press[s][kBridgeI + 1]
                                       : press[s][kBridgeI];
    plugPh_[s] = ph;
    const float a = (ph + push_[s]) * kPlugArea * kPlugInvM * holeK_;  // (push_: Bass::setFhole; 0 as before; holeK_: setHoles)
    const float q = 0.5f * kPlugArea * a;
    accel += q;
    fhole_ += q;
    mom[0] += (s == 0 ? -holeY_ : holeY_) * q;
    mom[1] += kColX[kBridgeI] * q;
    mom[2] += 0.5f * d_.depth * q;
    plugV_[s] = keepAir * plugV_[s] + a * dt_;
    plugW_[s] += plugV_[s] * dt_;
  }
  // Each moment's sound along its axis: its rate of change over the speed of sound, while the
  // body is small against the wavelength; above (the first low-pass of the sides' difference)
  // it stops growing and stays as large as the moment's own volume is: there the body's patches
  // send the sound out in lobes, each overtone in its own, and the moments carry what a
  // listener to one side gets of that and one to the other does not. (Not the second low-pass:
  // the directions matter most where the overtones are many.)
  for (int k = 0; k < 3; ++k) {
    dip1_[k] += sideA_ * ((mom[k] - momPrev_[k]) / (dt_ * 349.5f) - dip1_[k]);
    dip_[k] = dip1_[k];
    momPrev_[k] = mom[k];
  }
  return accel;
}

}  // namespace pajupilli
