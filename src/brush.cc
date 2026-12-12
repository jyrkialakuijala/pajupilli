#include "brush.h"

#include <algorithm>
#include <cmath>

#include "knob.h"

#ifdef __AVX512F__
#include <immintrin.h>
#endif

namespace pajupilli {

namespace {
constexpr int kTex = 8192;
double urand(Rng& s) { return s.unit(); }

#ifdef __AVX512F__
// The wire ends' heights and speeds on the head, several ends at once (each its own sums, so the ends' chains
// of adds run side by side), each sum in exactly the order gcc's vectorised loop `z += phi[k] * q[k]` gives
// (-O3 -ffast-math, 512-bit: 16 lanes over the whole sixteens, then the lanes halved 16 -> 8 -> 4 -> 2 -> 1;
// the rest 8, 4 and one at a time on the partial sums), so the output is the same to the bit: the brush on a
// plate is chaotic, and any other order drifts it.
inline float red4(__m128 a) {
  a = _mm_add_ps(a, _mm_movehl_ps(a, a));
  return _mm_cvtss_f32(_mm_add_ss(a, _mm_shuffle_ps(a, a, 0x55)));
}
inline __m128 half8(__m256 a) { return _mm_add_ps(_mm256_castps256_ps128(a), _mm256_extractf128_ps(a, 1)); }
inline __m256 half16(__m512 a) {
  return _mm256_add_ps(_mm512_castps512_ps256(a), _mm256_castpd_ps(_mm512_extractf64x4_pd(_mm512_castps_pd(a), 1)));
}
// The sum's end: A the sixteen lanes over [0, m16), then [m16, n).
inline float finish(__m512 A, const float* phi, const float* x, int m16, int n) {
  int i = m16, rem = n - m16;
  float s;
  if (rem >= 8) {
    __m256 a8 = _mm256_fmadd_ps(_mm256_loadu_ps(phi + i), _mm256_loadu_ps(x + i), half16(A));
    __m128 a4 = half8(a8);
    s = red4(a4);
    i += 8; rem -= 8;
    if (rem >= 4) {
      a4 = _mm_fmadd_ps(_mm_loadu_ps(phi + i), _mm_loadu_ps(x + i), a4);
      s = red4(a4);
      i += 4;
    }
  } else {
    s = red4(half8(half16(A)));
    if (rem >= 4) {
      s = red4(_mm_fmadd_ps(_mm_loadu_ps(phi + i), _mm_loadu_ps(x + i), _mm_set_ss(s)));
      i += 4;
    }
  }
  for (; i < n; ++i) s = std::fma(phi[i], x[i], s);
  return s;
}
#endif
}  // namespace

#ifdef __AVX512F__
namespace {
// W ends' sums side by side over the whole sixteens, then each finished on its own.
template <int W>
inline void dots(const float* p0, size_t stride, const float* q, const float* v, int n, float* zs, float* vs) {
  const int m16 = n & ~15;
  __m512 z[W], w[W];
  for (int c = 0; c < W; ++c) z[c] = w[c] = _mm512_setzero_ps();
  for (int k = 0; k < m16; k += 16) {
    const __m512 qk = _mm512_loadu_ps(q + k), vk = _mm512_loadu_ps(v + k);
    for (int c = 0; c < W; ++c) {
      const __m512 a = _mm512_load_ps(p0 + c * stride + k);
      z[c] = _mm512_fmadd_ps(a, qk, z[c]);
      w[c] = _mm512_fmadd_ps(a, vk, w[c]);
    }
  }
  for (int c = 0; c < W; ++c) {
    zs[c] = finish(z[c], p0 + c * stride, q, m16, n);
    vs[c] = finish(w[c], p0 + c * stride, v, m16, n);
  }
}
}  // namespace
#endif

void Brush::heights(const float* q, const float* v, int i0, int na) {
#ifdef __AVX512F__
  int i = i0;
  for (; i + kBlock <= na; i += kBlock) dots<kBlock>(row(i), stride_, q, v, n_, &zs_[i], &vs_[i]);
  for (; i < na; ++i) dots<1>(row(i), stride_, q, v, n_, &zs_[i], &vs_[i]);
#else
  const int n = n_;
  for (int i = i0; i < na; ++i) {
    const float* phi = row(i);
    float zs = 0, vs = 0;
    for (int k = 0; k < n; ++k) { zs += phi[k] * q[k]; vs += phi[k] * v[k]; }
    zs_[i] = zs; vs_[i] = vs;
  }
#endif
}

Brush::Brush(double fs, Surface& head, const BrushSpec& spec, uint32_t seed)
    : head_(head), s_(spec), fs_(fs), dt_(1 / fs),
      n_(spec.modes > 0 ? std::min(spec.modes, head.modes()) : head.modes()), rng_(streamSeed(Stream::kBrushLayoutBuilt, seed)) {
  full_.assign(head.modes(), 0.0f);
  tip_.assign(s_.tips, Tip{});  // (laid out at each stroke: nothing drawn before the player has reseeded it)
  // (Each end's row on a cache line of its own, padded to whole lines: the rows are read in sixteens.)
  stride_ = (n_ + 15) & ~15;
  phi_.assign(size_t(s_.tips) * stride_ + 16, 0.0f);
  phi0_ = phi_.data() + ((64 - reinterpret_cast<uintptr_t>(phi_.data()) % 64) % 64) / sizeof(float);
  zs_.assign(s_.tips, 0.0f);
  vs_.assign(s_.tips, 0.0f);
  // The grain: heights at one grain's spacing, each a little like its
  // neighbour (the wire end is as wide as a grain or two), unit rms.
  tex_.resize(kTex);
  Rng r(streamSeed(Stream::kBrushStroke, seed));
  double y = 0, sum2 = 0;
  for (int i = 0; i < kTex + 64; ++i) {
    const double w = urand(r) + urand(r) + urand(r) - 1.5;
    y = 0.5 * y + w;
    if (i >= 64) { tex_[i - 64] = float(y); sum2 += y * y; }
  }
  const float g = float(1 / std::sqrt(sum2 / kTex));
  for (float& t : tex_) t *= g;
  // The drag's grain (what the wire leans on as it is drawn): the same kind of profile read at every
  // seventh grain, so its neighbours all but unrelated (0.5^7); its own draws from the same generator.
  // (Was the grain table itself read at (j * 7 + 1234) % kTex, a hand-made index; PJ_BRUSH_DRAGTEX=0.)
  tex2_.resize(kTex);
  double sum2b = 0;
  y = 0;
  for (int i = 0; i < 7 * kTex + 64; ++i) {
    const double w = urand(r) + urand(r) + urand(r) - 1.5;
    y = 0.5 * y + w;
    if (i >= 64 && (i - 64) % 7 == 0) { tex2_[(i - 64) / 7] = float(y); sum2b += y * y; }
  }
  const float g2 = float(1 / std::sqrt(sum2b / kTex));
  for (float& t : tex2_) t *= g2;
}

void Brush::layout(double share) {
  // (The tip alone: the ends that reach the head lie close together; the
  // rest of the fan stays in the air.)
  const double k = std::clamp(share, 0.1, 1.0), foot = 0.25 + 0.75 * k;
  active_ = std::max(2, int(std::lround(k * s_.tips)));
  for (Tip& t : tip_) {
    t.u = (urand(rng_) - 0.5) * s_.length * foot;
    t.w = (urand(rng_) - 0.5) * s_.width * foot;
    t.h = 0;
    t.z = t.v = 0;
    t.travel = urand(rng_) * kTex;
    t.on = false;
  }
}

double Brush::heightAt(int i) const {
  const float *phi = row(i), *q = head_.q();
  float z = 0;
  for (int k = 0; k < n_; ++k) z += phi[k] * q[k];
  return z;
}

void Brush::shapes(int i) {
  Tip& t = tip_[i];
  const double c = std::cos(ang_), s = std::sin(ang_);
  // (across the fan: at right angles to the wires; along: with them.)
  const double px = x_ - s * t.u + c * t.w, py = y_ + c * t.u + s * t.w;
  const double r = std::min(std::hypot(px, py), 0.97 * head_.radius());
  head_.shape(r, std::atan2(py, px), full_.data());
  std::copy(full_.begin(), full_.begin() + n_, row(i));
}

void Brush::place(double x, double y, double angle) { xTo_ = x; yTo_ = y; angTo_ = angle; }

void Brush::jump(double x, double y, double angle) {
  x_ = xTo_ = x; y_ = yTo_ = y; ang_ = angTo_ = angle;
}

void Brush::strike(double speed, double spread, double follow, double dwell, double share) {
  rebound_ = 0;
  layout(share);
  x_ = xTo_; y_ = yTo_; ang_ = angTo_;
  double low = 0;
  for (int i = 0; i < s_.tips; ++i) {
    Tip& t = tip_[i];
    // The tilt: the ends hang lower along the fan, each a little off the line.
    t.h = spread * ((t.u / s_.length + 0.5) * 0.8 + 0.2 * urand(rng_));
    if (i >= active_) { t.h = -0.05; continue; }  // (held back: 5 cm up, never down)
    shapes(i);
    low = std::max(low, heightAt(i) + t.h);
  }
  // The lowest end a hair over the head as it is now, all coming down together.
  zHandle_ = zHand_ = low + 0.2e-3;
  vHandle_ = vHand_ = -speed;
  for (Tip& t : tip_) { t.z = zHandle_ - t.h; t.v = -speed; }
  speed_ = speed; follow_ = follow; dwell_ = dwell;
  mode_ = kDown;
  t_ = 0;
}

void Brush::rest(double load, double share) {
  if (load <= 0) {
    if (mode_ == kRest) { mode_ = kLift; speed_ = 0.3; rebound_ = 0; }
    return;
  }
  if (mode_ != kRest) {
    rebound_ = 0;
    layout(share);
    x_ = xTo_; y_ = yTo_; ang_ = angTo_;
    double low = 0;
    for (int i = 0; i < s_.tips; ++i) {
      Tip& t = tip_[i];
      if (i >= active_) { t.h = -0.05; continue; }  // (held back: in the air)
      // (a light hand: only the longest ends touch; a heavy one: all. The brush lies at lie_ degrees to the head (setLie; the snare's, PJ_SNARE_LIE_DEG 20: the
      // owner 2026-12-12, "the brush that is swooshing is almost aligned with the drum membrane -- the angle between the brush
      // and the drum membrane can be 20 degrees"): the ends furthest from the hand hang lowest, by the fan's length along the
      // wires at that angle, what the wires' bend leaves of it (0.14: the 2 mm the ends hung within before, 4 cm at 20 deg),
      // each still a little off the line. 0: 2 mm at random, as before, the cymbals' and toms' brushes)
      const double lie = lie_ > 0 ? std::tan(std::min(lie_, 60.0) * 3.14159265358979 / 180) * 0.14 * s_.width : 0;
      t.h = lie > 0 ? lie * (0.7 * (t.w / s_.width + 0.5) + 0.3 * urand(rng_)) : 2.0e-3 * urand(rng_);
      shapes(i);
      low = std::max(low, heightAt(i) + t.h);
    }
    zHandle_ = zHand_ = low + 0.3e-3;
    vHandle_ = vHand_ = 0;
    for (Tip& t : tip_) { t.z = zHandle_ - t.h; t.v = 0; }
    zTouch_ = low;
    mode_ = kRest;
  }
  load_ = load;
}

void Brush::step() {
  force_ = scrape_ = 0;
  if (mode_ == kUp) return;
  // The hand's path over the head: towards where it was sent, within a few ms.
  const double k = 1 - std::exp(-dt_ / 0.004);
  const double dx = (xTo_ - x_) * k, dy = (yTo_ - y_) * k;
  x_ += dx; y_ += dy;
  ang_ += (angTo_ - ang_) * k;
  const double moved = std::hypot(dx, dy);
  // Which way it is drawn against the wires' lie: +1 pushed point first, -1 pulled.
  const double lead = moved > 1e-9 ? (dx * std::cos(ang_) + dy * std::sin(ang_)) / moved : 0;
  drawn_ += moved;
  if (moved > 1e-7 && drawn_ >= s_.reshape) {  // one end's shares a sample, in turn (those that are down)
    drawn_ = 0;
    if (next_ >= active_) next_ = 0;
    shapes(next_);
    next_ = (next_ + 1) % std::max(active_, 1);
  }
  const double ca = std::cos(ang_), sa = std::sin(ang_);
  // The hand's height.
  t_ += dt_;
  switch (mode_) {
    case kDown:
      if (touching_ > 0) { mode_ = kFollow; zTouch_ = zHand_; }
      break;
    case kFollow: {
      // Slowing over the follow distance, then stopping.
      const double left = follow_ - (zTouch_ - zHand_);
      vHand_ = -speed_ * std::clamp(left / std::max(follow_, 1e-5), 0.0, 1.0) - 0.02;
      if (left <= 0) { mode_ = kDwell; t_ = 0; vHand_ = 0; }
      break;
    }
    case kDwell:
      if (t_ >= dwell_) { mode_ = kLift; t_ = 0; }
      break;
    case kLift:
      vHand_ += ((rebound_ > 0 ? std::sqrt(2 * 9.81 * rebound_) : 0.5 * speed_ + 0.3) - vHand_) * (1 - std::exp(-dt_ / 0.003));
      if (touching_ == 0 && zHand_ > zTouch_ + 4e-3) { mode_ = kUp; return; }
      break;
    case kRest: {
      // The hand leans on the fan until it carries the load.
      const double want = load_ / s_.fan;
      vHand_ = ((zTouch_ - want) - zHand_) / 0.02;
      break;
    }
    default: break;
  }
  zHand_ += vHand_ * dt_;
  // The handle on the grip; the fan from the handle to each end.
  const int nt = s_.tips;
  const double kf = s_.fan / nt, cf = 2 * s_.fanLoss * std::sqrt(s_.fan * s_.handle) / nt;
  const double cg = 2 * s_.gripLoss * std::sqrt(s_.grip * s_.handle);
  double fHandle = s_.grip * (zHand_ - zHandle_) + cg * (vHand_ - vHandle_);
  // The fan's friction: the wires rub on each other as the fan is squeezed,
  // which holds back the fan as a whole (its ends' mean) far more than it
  // ties any one wire end to the handle: left to themselves the ends each
  // bounce and chatter on what they strike (together: the share of that
  // friction that does act end by end).
  double vbar = 0;
  for (int i = 0; i < active_; ++i) vbar += tip_[i].v / std::max(active_, 1);
  const double cOwn = s_.together * cf, cAll = (1 - s_.together) * cf;
  const double cTip = 2 * s_.tipLoss * std::sqrt(kf * s_.tipMass);
  const double bitten = mode_ == kRest ? grip_ : 1.0f;
  touching_ = 0;
  const double contact = s_.contact * (mode_ == kRest ? restStiff_ : 1.0), grain = s_.grain * (mode_ == kRest ? restGrain_ : 1.0);
  for (int i = 0; i < nt; ++i) {
    Tip& t = tip_[i];
    const float* phi = row(i);
    if (i >= active_) continue;  // (held back in the air)
    const double fFan = kf * (zHandle_ - t.h - t.z) + (cOwn + cTip) * (vHandle_ - t.v) + cAll * (vHandle_ - vbar);
    fHandle -= fFan;
    // The grain under the end, read as it is drawn along.
    t.travel += moved / grain;
    if (t.travel >= kTex) t.travel -= kTex;
    const int j = int(t.travel);
    const double fr = t.travel - j;
    double g = bitten * s_.rough * (1 + s_.bite * lead) * (tex_[j] + fr * (tex_[(j + 1) % kTex] - tex_[j]));
    if (s_.ridge > 0) {
      // The lathing under this end, at its own radius: a ridge, rounded,
      // every groove's width (the end, ~0.3 mm, rides over its crest).
      const double px = x_ - sa * t.u + ca * t.w, py = y_ + ca * t.u + sa * t.w;
      const double c = std::hypot(px, py) / s_.groove;
      const double f = c - std::floor(c) - 0.5;
      g += s_.ridge * (1 / 3.0 - 4 * f * f);  // (its mean 0)
    }
    // (Where the head's heights were read the old way, behind two calls to the surface: the barrier keeps gcc's
    // -ffast-math reassociation of what follows as it was, so the output stays the same to the bit.)
    float zs, vs;
    {
      const float *q = head_.q(), *v = head_.v();
      // (The head stands still while the ends are worked out, only its forces gather: kBlock ends' heights at
      // a time, side by side, their rows then still at hand for the pushes. 2026-12-05: the brush on
      // crash-cymbal-2 1.6e9 -> 1.1e9 cycles in 10 s of random playing, the output the same to the bit.)
      if (i % kBlock == 0) heights(q, v, i, std::min(i + kBlock, std::min(active_, nt)));
      zs = zs_[i]; vs = vs_[i];
    }
    const double zh = zs, vh = vs;
    // How far the end is into the film. (Summed as gcc's -ffast-math summed it when the heights were found here:
    // (g - z) + zh; the barrier keeps it so, the output the same to the bit.)
    double gz = g - t.z;
    asm("" : "+x"(gz));
    const double pen = gz + zh;
    double fc = 0;
    if (pen > 0) {
      fc = stiff_ * contact * pen * std::max(0.0, 1 + s_.contactLoss * (vh - t.v));
      // Drawn along, the wire leans on the grain it meets: its press on
      // the head rises and falls with the grain, in proportion to the press.
      static const bool kDragTex = knob("PJ_BRUSH_DRAGTEX", 1) > 0;
      double grain;
      if (kDragTex) {
        grain = tex2_[j] + fr * (tex2_[(j + 1) % kTex] - tex2_[j]);
      } else {
        const int j2 = (j * 7 + 1234) % kTex;
        grain = tex_[j2] + fr * (tex_[(j2 + 7) % kTex] - tex_[j2]);
      }
      fc *= std::max(0.0, 1 + bitten * s_.drag * (1 + s_.bite * lead) * grain * std::min(1.0, moved * fs_ / 0.05));
      ++touching_;
      scrape_ += float(stiff_ * contact * g);
    }
    t.on = pen > 0;
    t.v += dt_ * (fFan + fc) / s_.tipMass;
    t.z += dt_ * t.v;
    if (fc > 0) {
      float* f = head_.force();
      const float g = float(-fc) * (mode_ == kRest ? restHead_ * restSound_ : 1.0f);
      for (int k = 0; k < n_; ++k) f[k] += phi[k] * g;
    }
    force_ += float(fc);
  }
  vHandle_ += dt_ * fHandle / s_.handle;
  zHandle_ = std::fma(dt_, vHandle_, zHandle_);  // (fused, as gcc fused it before: the same to the bit)
}

}  // namespace pajupilli
