// What the instruments' tiles are painted with (src/windtile.cc, src/brasstile.cc), over src/videocanvas.h.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "videocanvas.h"

namespace pajupilli {
namespace video {

constexpr float kDeg = float(M_PI) / 180;
inline float lerp(float a, float b, float u) { return a + (b - a) * u; }

// A closed outline filled, smooth at its edge: paint(x, y, cover) at each pixel it covers; feather: the edge (px).
template <class Point, class Paint>
void fillOutline(Canvas& cv, const std::vector<Point>& o, float feather, Paint&& paint) {
  float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
  for (const Point& p : o) x0 = std::min(x0, p.x), x1 = std::max(x1, p.x), y0 = std::min(y0, p.y), y1 = std::max(y1, p.y);
  const int ix0 = std::max(0, int(x0 - feather - 1)), ix1 = std::min(cv.width(), int(x1 + feather + 2));
  const int iy0 = std::max(0, int(y0 - feather - 1)), iy1 = std::min(cv.height(), int(y1 + feather + 2));
  for (int y = iy0; y < iy1; ++y)
    for (int x = ix0; x < ix1; ++x) {
      const float px = x + 0.5f, py = y + 0.5f;
      float best = 1e18f;
      bool in = false;
      for (size_t i = 0, j = o.size() - 1; i < o.size(); j = i++) {
        const Point &a = o[j], &b = o[i];
        const float dx = b.x - a.x, dy = b.y - a.y, ll = dx * dx + dy * dy;
        const float u = ll > 0 ? std::clamp(((px - a.x) * dx + (py - a.y) * dy) / ll, 0.0f, 1.0f) : 0.0f;
        const float ex = px - a.x - u * dx, ey = py - a.y - u * dy;
        best = std::min(best, ex * ex + ey * ey);
        if ((a.y > py) != (b.y > py) && px < a.x + (py - a.y) / (b.y - a.y) * dx) in = !in;
      }
      const float d = in ? std::sqrt(best) : -std::sqrt(best);  // (inwards)
      const float cover = std::clamp(0.5f + d / feather, 0.0f, 1.0f);
      if (cover > 0) paint(x, y, cover, d);
    }
}

// What is laid over the picture see-through along a line of segments: the most of any segment at each pixel, so that
// a bend's segments neither add up nor leave gaps; then applied at once. One a thread, kept clear between uses.
class Veil {
 public:
  explicit Veil(Canvas& cv) : cv_(cv), m_(mask()) {
    if (m_.size() != size_t(cv.width()) * cv.height()) m_.assign(size_t(cv.width()) * cv.height(), 0.0f);
  }
  // amount(distance over the reach at that place) along a to b, up to `reach` px away.
  template <class Point, class Amount>
  void segment(Point a, Point b, float reach, Amount&& amount) {
    const float dx = b.x - a.x, dy = b.y - a.y, ll = dx * dx + dy * dy;
    const int ix0 = std::max(0, int(std::min(a.x, b.x) - reach)), ix1 = std::min(cv_.width(), int(std::max(a.x, b.x) + reach) + 1);
    const int iy0 = std::max(0, int(std::min(a.y, b.y) - reach)), iy1 = std::min(cv_.height(), int(std::max(a.y, b.y) + reach) + 1);
    for (int y = iy0; y < iy1; ++y)
      for (int x = ix0; x < ix1; ++x) {
        const float px = x + 0.5f - a.x, py = y + 0.5f - a.y;
        const float u = ll > 0 ? std::clamp((px * dx + py * dy) / ll, 0.0f, 1.0f) : 0.0f;
        const float ex = px - u * dx, ey = py - u * dy, d2 = ex * ex + ey * ey;
        if (d2 >= reach * reach) continue;
        float& m = m_[size_t(y) * cv_.width() + x];
        m = std::max(m, amount(d2, u));
      }
    if (ix0 < ix1 && iy0 < iy1) x0_ = std::min(x0_, ix0), x1_ = std::max(x1_, ix1), y0_ = std::min(y0_, iy0), y1_ = std::max(y1_, iy1);
  }
  template <class Lay>
  void apply(Lay&& lay) {
    for (int y = y0_; y < y1_; ++y)
      for (int x = x0_; x < x1_; ++x) {
        float& m = m_[size_t(y) * cv_.width() + x];
        if (m > 0) lay(cv_.px(x, y), m), m = 0;
      }
    x0_ = y0_ = 1 << 30, x1_ = y1_ = 0;
  }

 private:
  static std::vector<float>& mask() {
    static thread_local std::vector<float> m;
    return m;
  }
  Canvas& cv_;
  std::vector<float>& m_;
  int x0_ = 1 << 30, x1_ = 0, y0_ = 1 << 30, y1_ = 0;
};

// A closed smooth curve through the points (Catmull-Rom), n segments between two of them.
template <class Point>
std::vector<Point> smoothOutline(const std::vector<Point>& p, int n) {
  std::vector<Point> o;
  const size_t N = p.size();
  for (size_t i = 0; i < N; ++i) {
    const Point &a = p[(i + N - 1) % N], &b = p[i], &c = p[(i + 1) % N], &d = p[(i + 2) % N];
    for (int k = 0; k < n; ++k) {
      const float u = float(k) / n, u2 = u * u, u3 = u2 * u;
      auto at = [&](float w, float x, float y, float z) { return 0.5f * (2 * x + (y - w) * u + (2 * w - 5 * x + 4 * y - z) * u2 + (3 * x - w - 3 * y + z) * u3); };
      o.push_back({at(a.x, b.x, c.x, d.x), at(a.y, b.y, c.y, d.y)});
    }
  }
  return o;
}

}  // namespace video
}  // namespace pajupilli
