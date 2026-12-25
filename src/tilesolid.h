// Simple solids seen from the hall, for the tiles of what turns in the room (src/heldtile.h): discs, solids of revolution, rods.
// Places in mm: x to the listener's right, y towards the listener, z up; the eye far away in front, raised by an angle, what is
// nearer a little larger. Light from the upper left, as on the other tiles.
#pragma once

#include <algorithm>
#include <cmath>
#include <utility>
#include <vector>

#include "lapsway.h"
#include "tilepaint.h"

namespace pajupilli {
namespace video {

struct V3 { float x = 0, y = 0, z = 0; };
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(float s, V3 a) { return {s * a.x, s * a.y, s * a.z}; }
inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline V3 unit(V3 a) { const float l = std::sqrt(std::max(1e-12f, dot(a, a))); return (1 / l) * a; }

// A body as it is carried and turned (LapPose: neck about y, bow about x, turn about z, then moved; as Ensemble::carryParts).
class Carried {
 public:
  Carried() : Carried(LapPose{}) {}
  explicit Carried(const LapPose& p)
      : cn_(float(std::cos(p.neck))), sn_(float(std::sin(p.neck))), cb_(float(std::cos(p.bow))), sb_(float(std::sin(p.bow))), ct_(float(std::cos(p.turn))), st_(float(std::sin(p.turn))),
        at_{1000 * float(p.side), 1000 * float(p.ahead), 1000 * float(p.lift)} {}
  V3 way(V3 p) const {
    const float x = p.x * cn_ + p.z * sn_, z0 = p.z * cn_ - p.x * sn_, y = p.y * cb_ + z0 * sb_, z = z0 * cb_ - p.y * sb_;
    return {x * ct_ + y * st_, y * ct_ - x * st_, z};
  }
  V3 operator()(V3 p) const { return way(p) + at_; }

 private:
  float cn_, sn_, cb_, sb_, ct_, st_;
  V3 at_;
};

struct Dot { float x, y; };

// A light round a centre, gone to nothing at 2.5 r (no edge to be seen).
inline void glow(Canvas& cv, Dot o, float r, float amount, Rgb col) {
  constexpr float kEnd = 0.043937f;  // (exp(-2.5^2 / 2))
  const float reach = 2.5f * r;
  for (int y = std::max(0, int(o.y - reach)); y < std::min(cv.height(), int(o.y + reach) + 1); ++y)
    for (int x = std::max(0, int(o.x - reach)); x < std::min(cv.width(), int(o.x + reach) + 1); ++x) {
      const float dx = (float(x) + 0.5f - o.x) / r, dy = (float(y) + 0.5f - o.y) / r, e = (std::exp(-0.5f * (dx * dx + dy * dy)) - kEnd) / (1 - kEnd);
      if (e <= 0) continue;
      float* p = cv.px(x, y);
      p[0] = 255 - (255 - p[0]) * (1 - amount * e * col.r / 255), p[1] = 255 - (255 - p[1]) * (1 - amount * e * col.g / 255), p[2] = 255 - (255 - p[2]) * (1 - amount * e * col.b / 255);
    }
}

class Stage {
 public:
  // raised: the eye's angle over the horizontal (degrees); from: how far it is (mm).
  explicit Stage(float raised, float from = 6000) : ce_(std::cos(raised * kDeg)), se_(std::sin(raised * kDeg)), from_(from) {}
  // What is seen of the room (mm across and up, about its origin) fitted into the tile.
  void fit(float x, float y, float w, float h, float left, float low, float right, float high) {
    s_ = std::min(w / (right - left), h / (high - low));
    ox_ = x + 0.5f * w - 0.5f * s_ * (left + right), oy_ = y + 0.5f * h + 0.5f * s_ * (low + high);
  }
  float up(V3 p) const { return p.z * ce_ - p.y * se_; }
  float near(V3 p) const { return p.y * ce_ + p.z * se_; }       // (towards the eye)
  float size(V3 p) const { return s_ * from_ / (from_ - std::min(0.8f * from_, near(p))); }  // (px a mm there)
  float scale() const { return s_; }
  Dot at(V3 p) const { const float k = size(p); return {ox_ + k * p.x, oy_ - k * up(p)}; }

  // A disc: paint(x, y, cover, a, b): a, b its own coordinates (-1 .. 1), across and along the way its normal leans.
  template <class Paint>
  void disc(Canvas& cv, V3 c, V3 n, float r, Paint&& paint) const {
    const float nx = n.x, nu = -up(n), nz = std::fabs(near(n)), l = std::hypot(nx, nu);  // (nu: down on the picture)
    const float vx = l > 1e-4f ? nx / l : 0, vy = l > 1e-4f ? nu / l : 1, ux = -vy, uy = vx, R = r * size(c), k = std::max(nz, 0.8f / std::max(1.0f, R));
    const Dot o = at(c);
    if (R < 0.3f) return;
    const float hx = std::hypot(R * ux, R * k * vx) + 1.5f, hy = std::hypot(R * uy, R * k * vy) + 1.5f;
    const int x0 = std::max(0, int(o.x - hx)), x1 = std::min(cv.width(), int(o.x + hx) + 2), y0 = std::max(0, int(o.y - hy)), y1 = std::min(cv.height(), int(o.y + hy) + 2);
    for (int y = y0; y < y1; ++y)
      for (int x = x0; x < x1; ++x) {
        const float px = float(x) + 0.5f - o.x, py = float(y) + 0.5f - o.y, a = (px * ux + py * uy) / R, b = (px * vx + py * vy) / (R * k), q = std::hypot(a, b);
        const float slope = q > 1e-3f ? std::hypot(a / R, b / (R * k)) / q : 0.0f;
        const float cover = slope > 0 ? std::clamp(0.5f + (1 - q) / slope, 0.0f, 1.0f) : 1.0f;
        if (cover > 0) paint(x, y, cover, a, b);
      }
  }
  // A place p on (or near) the disc in its own coordinates.
  std::pair<float, float> onDisc(V3 c, V3 n, float r, V3 p) const {
    const float nx = n.x, nu = -up(n), nz = std::fabs(near(n)), l = std::hypot(nx, nu), vx = l > 1e-4f ? nx / l : 0, vy = l > 1e-4f ? nu / l : 1, R = r * size(c), k = std::max(nz, 0.8f / std::max(1.0f, R));
    const Dot o = at(c), q = at(p);
    return {((q.x - o.x) * -vy + (q.y - o.y) * vx) / R, ((q.x - o.x) * vx + (q.y - o.y) * vy) / (R * k)};
  }

  struct Turned { float h, r; };  // (along the axis, how wide there)
  // A solid of revolution from c along a. col(share of the way 0 .. 1): its colour there. inside: what is seen in its open far end.
  template <class Colour>
  void lathe(Canvas& cv, V3 c, V3 a, const std::vector<Turned>& p, Colour&& col, float gloss, const Rgb* inside = nullptr, float alpha = 1) const {
    const float len = p.back().h - p.front().h, tilt = std::hypot(a.x, up(a)), k = size(c);
    const bool towards = near(a) >= 0;  // (its far end nearer to the eye: drawn last)
    const int n = std::clamp(int(len * k * tilt / 0.7f), 3, 420);
    auto wide = [&](float h) {
      size_t i = 1;
      while (i + 1 < p.size() && p[i].h < h) ++i;
      const float u = p[i].h > p[i - 1].h ? std::clamp((h - p[i - 1].h) / (p[i].h - p[i - 1].h), 0.0f, 1.0f) : 1.0f;
      return lerp(p[i - 1].r, p[i].r, u);
    };
    const float lx = up(a) > 0 ? 1.0f : -1.0f;  // (which side of a slice is the left)
    for (int i = 0; i <= n; ++i) {
      const float u = float(towards ? i : n - i) / float(n), h = p.front().h + u * len, r = wide(h), slope = (wide(std::min(h + 0.02f * len, p.back().h)) - wide(std::max(h - 0.02f * len, p.front().h))) / std::max(1e-3f, 0.04f * len);
      const Rgb q = col(u);
      const float over = 1 + 0.16f * std::clamp(-slope * a.z, -1.0f, 1.0f);  // (what widens downwards catches the light from above)
      disc(cv, c + h * a, a, r, [&](int x, int y, float cover, float s, float) {
        const float e = lx * s;
        Canvas::blend(cv.px(x, y), mix(video::scale(q, over * (1.08f - 0.42f * std::max(0.0f, e) - 0.16f * std::max(0.0f, -e - 0.45f))), c8(255, 246, 230), gloss * std::exp(-14 * (e + 0.42f) * (e + 0.42f))), alpha * cover);
      });
    }
    if (inside && towards) {
      const float r = p.back().r;
      const Rgb rim = col(1.0f), dark = *inside;
      disc(cv, c + p.back().h * a, a, r, [&](int x, int y, float cover, float s, float t) {
        const float q = std::hypot(s, t), in = std::clamp((0.93f - q) * r * k / 1.5f + 0.5f, 0.0f, 1.0f);
        Canvas::blend(cv.px(x, y), mix(video::scale(rim, 1.15f), video::scale(dark, 1.0f + 0.7f * q * q * (0.6f + 0.4f * lx * s)), in), alpha * cover);
      });
    }
  }
  // A round rod.
  void rod(Canvas& cv, V3 a, V3 b, float ra, float rb, Rgb c, float gloss = 0.3f, float alpha = 1) const {
    const Dot p = at(a), q = at(b);
    const float r0 = std::max(0.55f, ra * size(a)), r1 = std::max(0.55f, rb * size(b)), dx = q.x - p.x, dy = q.y - p.y, ll = std::max(1e-3f, dx * dx + dy * dy), l = std::sqrt(ll), R = std::max(r0, r1) + 1;
    const int x0 = std::max(0, int(std::min(p.x, q.x) - R)), x1 = std::min(cv.width(), int(std::max(p.x, q.x) + R) + 2), y0 = std::max(0, int(std::min(p.y, q.y) - R)), y1 = std::min(cv.height(), int(std::max(p.y, q.y) + R) + 2);
    const float side = dx * 0.5f - dy * 0.8f > 0 ? 1.0f : -1.0f;  // (which side the light is on)
    for (int y = y0; y < y1; ++y)
      for (int x = x0; x < x1; ++x) {
        const float px = float(x) + 0.5f - p.x, py = float(y) + 0.5f - p.y, u = std::clamp((px * dx + py * dy) / ll, 0.0f, 1.0f), r = lerp(r0, r1, u);
        const float d = std::hypot(px - u * dx, py - u * dy), cover = std::clamp(r + 0.5f - d, 0.0f, 1.0f);
        if (cover <= 0) continue;
        const float e = side * (px * dy - py * dx) / (l * r);  // (-1 .. 1 across)
        Canvas::blend(cv.px(x, y), mix(video::scale(c, 1.05f - 0.35f * std::max(0.0f, -e)), c8(255, 246, 230), gloss * std::exp(-10 * (e - 0.4f) * (e - 0.4f))), alpha * cover);
      }
  }
  void ball(Canvas& cv, V3 c, float r, Rgb col, float gloss = 0.5f, float alpha = 1) const {
    const Dot o = at(c);
    const float R = std::max(0.7f, r * size(c));
    cv.disc(o.x, o.y, R, mix(col, c8(255, 250, 240), 0.12f), video::scale(col, 0.62f), alpha);
    if (R > 2) cv.halo(o.x - 0.35f * R, o.y - 0.38f * R, 0.22f * R, 0.22f * R, c8(255, 250, 240), gloss * alpha);
  }
  // The light a stroke leaves, there.
  // A turned outline made round between its points from the first to the last named (cubic, through them all).
  static std::vector<Turned> rounded(const std::vector<Turned>& p, size_t from, size_t to) {
    std::vector<Turned> o;
    for (size_t i = 0; i < p.size(); ++i) {
      o.push_back(p[i]);
      if (i < from || i >= to || i + 1 >= p.size()) continue;
      auto slope = [&](size_t j) { const size_t a = j > from ? j - 1 : j, b = j < to ? j + 1 : j; return (p[b].r - p[a].r) / std::max(1e-3f, p[b].h - p[a].h); };
      const float w = p[i + 1].h - p[i].h, m0 = slope(i) * w, m1 = slope(i + 1) * w;
      for (int k = 1; k < 8; ++k) {
        const float u = float(k) / 8, v = 1 - u;
        o.push_back({p[i].h + u * w, std::max(0.0f, (1 + 2 * u) * v * v * p[i].r + u * v * v * m0 + u * u * (3 - 2 * u) * p[i + 1].r - u * u * v * m1)});
      }
    }
    return o;
  }
  void flash(Canvas& cv, V3 c, float r, float amount, Rgb col = {255, 214, 140}) const {
    if (amount < 0.02f) return;
    const Dot o = at(c);
    const float R = r * size(c);
    glow(cv, o, R, amount, col);
  }
  // A soft shadow on the floor, z mm high.
  void shadow(Canvas& cv, V3 c, float rx, float ry, float amount) const {
    const Dot o = at(c);
    const float X = rx * s_, Y = std::max(2.0f, ry * s_ * se_);
    for (int y = std::max(0, int(o.y - 2.2f * Y)); y < std::min(cv.height(), int(o.y + 2.2f * Y) + 1); ++y)
      for (int x = std::max(0, int(o.x - 2.2f * X)); x < std::min(cv.width(), int(o.x + 2.2f * X) + 1); ++x) {
        const float a = (float(x) + 0.5f - o.x) / X, b = (float(y) + 0.5f - o.y) / Y;
        Canvas::blend(cv.px(x, y), c8(0, 0, 0), amount * std::exp(-1.3f * (a * a + b * b)));
      }
  }

 private:
  float ce_, se_, from_, s_ = 1, ox_ = 0, oy_ = 0;
};

// A flat panel through its corners, lit from above; smooth: its corners rounded (smoothOutline's steps).
inline void solidPanel(const Stage& st, Canvas& cv, const std::vector<V3>& p, Rgb c, float gloss, float alpha = 1, int smooth = 0) {
  std::vector<Dot> o;
  for (V3 q : p) o.push_back(st.at(q));
  if (smooth) o = smoothOutline(o, smooth);
  float y0 = 1e9f, y1 = -1e9f;
  for (const Dot& d : o) y0 = std::min(y0, d.y), y1 = std::max(y1, d.y);
  fillOutline(cv, o, 1.2f, [&](int x, int y, float cover, float d) {
    const float a = 2 * (float(y) + 0.5f - y0) / std::max(1.0f, y1 - y0) - 1, edge = 1 + 0.20f * std::exp(-std::max(0.0f, d) / 1.6f);
    Canvas::blend(cv.px(x, y), mix(video::scale(c, edge * (1.08f - 0.16f * (a + 1))), c8(255, 246, 230), gloss * std::exp(-9 * (a + 0.6f) * (a + 0.6f))), alpha * cover);
  });
}

// A finger, its tip at `tip`, fading towards the hand that is not drawn.
inline void fingerOn(Canvas& cv, Dot tip, Dot base, float r, float alpha, float light) {
  if (alpha < 0.02f) return;
  Veil v(cv);
  auto lay = [&](float d, float soft) {
    v.segment(Dot{tip.x + d, tip.y + 1.3f * d}, Dot{base.x + d, base.y + 1.3f * d}, 1.12f * r + soft + 1, [&](float d2, float u) { return std::clamp((r * (1 + 0.12f * u) - std::sqrt(d2)) / soft + 0.5f, 0.0f, 1.0f) * (1 - ease(1.05f * u)); });
  };
  lay(0.35f * r, 0.6f * r + 1);
  v.apply([&](float* p, float m) { Canvas::blend(p, c8(0, 0, 0), 0.32f * alpha * m); });
  lay(0, 1.1f);
  const Rgb c = mix(c8(206, 168, 138), c8(244, 224, 200), 0.45f + 0.55f * light);
  v.apply([&](float* p, float m) { Canvas::blend(p, c, 0.94f * alpha * m); });
}

}  // namespace video
}  // namespace pajupilli
