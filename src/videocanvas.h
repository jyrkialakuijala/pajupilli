// The picture -out_mp4 draws on (src/keysvideo.cc's keyboards, bass and drums, src/windtile.cc's woodwinds): the
// colours, the themes, and a float RGB canvas of sub-pixel shapes.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace pajupilli::video {

struct Rgb { float r, g, b; };
inline Rgb mix(Rgb a, Rgb b, float t) { return {a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t}; }
inline Rgb scale(Rgb a, float s) { return {a.r * s, a.g * s, a.b * s}; }
inline Rgb c8(int r, int g, int b) { return {float(r), float(g), float(b)}; }

struct Theme {
  const char* name;
  Rgb bgTop, bgBottom;
  bool light;            // a light paper: the guides dark, the title ink
  Rgb hand[4];           // right hand / main manual, left hand / Pedal, Swell, Positiv
  Rgb white, black, felt, panel;
  Rgb title;             // the title card's text
};

// (each pair's luminance well apart: the right hand and the left are told apart without their hues)
inline const Theme kThemes[] = {
    {"slate", c8(36, 42, 49), c8(22, 26, 31), false,
     {c8(216, 178, 106), c8(92, 146, 166), c8(188, 120, 108), c8(146, 176, 124)},
     c8(238, 234, 223), c8(27, 27, 30), c8(112, 38, 42), c8(19, 22, 26), c8(232, 226, 212)},
    {"ivory", c8(247, 244, 237), c8(234, 230, 220), true,
     {c8(52, 55, 62), c8(128, 150, 174), c8(150, 96, 86), c8(112, 136, 96)},
     c8(253, 251, 246), c8(30, 30, 33), c8(118, 40, 44), c8(38, 40, 45), c8(40, 42, 48)},
    {"parchment", c8(241, 229, 205), c8(226, 210, 180), true,
     {c8(40, 50, 80), c8(160, 112, 66), c8(124, 58, 70), c8(86, 118, 88)},
     c8(251, 245, 231), c8(34, 30, 28), c8(104, 40, 40), c8(46, 38, 32), c8(42, 46, 70)},
    {"sage", c8(233, 232, 222), c8(218, 221, 206), true,
     {c8(58, 94, 70), c8(190, 128, 98), c8(118, 98, 142), c8(184, 156, 84)},
     c8(251, 249, 241), c8(35, 40, 36), c8(92, 50, 44), c8(42, 50, 44), c8(46, 66, 52)},
    {"night", c8(18, 22, 37), c8(9, 11, 21), false,
     {c8(228, 224, 214), c8(104, 126, 190), c8(204, 150, 172), c8(146, 190, 170)},
     c8(236, 234, 228), c8(20, 20, 24), c8(92, 30, 52), c8(9, 11, 19), c8(230, 226, 216)},
    {"walnut", c8(60, 44, 33), c8(39, 28, 21), false,
     {c8(238, 216, 172), c8(184, 112, 70), c8(152, 164, 120), c8(132, 152, 184)},
     c8(241, 233, 215), c8(25, 20, 18), c8(122, 40, 36), c8(29, 21, 17), c8(240, 228, 204)},
};

class Canvas {
 public:
  int width() const { return w_; }
  int height() const { return h_; }
  static void blend(float* p, Rgb c, float a) {
    p[0] += (c.r - p[0]) * a, p[1] += (c.g - p[1]) * a, p[2] += (c.b - p[2]) * a;
  }
  // Light over what is there, as a screen.
  static void screen(float* p, Rgb c, float a) {
    p[0] = 255 - (255 - p[0]) * (1 - a * c.r / 255);
    p[1] = 255 - (255 - p[1]) * (1 - a * c.g / 255);
    p[2] = 255 - (255 - p[2]) * (1 - a * c.b / 255);
  }
  Canvas(int w, int h) : w_(w), h_(h), p_(size_t(w) * h * 3) {}
  float* px(int x, int y) { return &p_[(size_t(y) * w_ + x) * 3]; }
  // A rectangle (sub-pixel edges), its colour at alpha a (a vertical ramp from aTop to aBottom).
  void rect(float x0, float y0, float x1, float y1, Rgb c, float aTop, float aBottom = -1) {
    if (aBottom < 0) aBottom = aTop;
    const int ix0 = std::max(0, int(std::floor(x0))), ix1 = std::min(w_, int(std::ceil(x1)));
    const int iy0 = std::max(0, int(std::floor(y0))), iy1 = std::min(h_, int(std::ceil(y1)));
    for (int y = iy0; y < iy1; ++y) {
      const float cy = std::clamp(std::min(float(y + 1), y1) - std::max(float(y), y0), 0.0f, 1.0f);
      const float a = aTop + (aBottom - aTop) * ((y + 0.5f - y0) / std::max(1e-3f, y1 - y0));
      for (int x = ix0; x < ix1; ++x) {
        const float cx = std::clamp(std::min(float(x + 1), x1) - std::max(float(x), x0), 0.0f, 1.0f);
        blend(px(x, y), c, a * cx * cy);
      }
    }
  }
  // A rounded bar with a soft bevel: lighter on its left and top, a thin darker edge; clipped under clipY.
  void bar(float x0, float y0, float x1, float y1, float r, Rgb c, float alpha, float clipY, float clipTop = -1e9f) {
    const float hx = 0.5f * (x1 - x0), hy = 0.5f * (y1 - y0), cx = 0.5f * (x0 + x1), cy = 0.5f * (y0 + y1);
    r = std::min({r, hx, hy});
    const Rgb edge = scale(c, 0.68f), light = mix(c, c8(255, 255, 255), 0.16f);
    const int ix0 = std::max(0, int(std::floor(x0))), ix1 = std::min(w_, int(std::ceil(x1)));
    const int iy0 = std::max({0, int(std::floor(y0)), int(std::floor(clipTop))}), iy1 = std::min({h_, int(std::ceil(y1)), int(std::ceil(clipY))});
    for (int y = iy0; y < iy1; ++y) {
      const float clip = std::clamp(clipY - y, 0.0f, 1.0f) * std::clamp(y + 1 - clipTop, 0.0f, 1.0f);
      for (int x = ix0; x < ix1; ++x) {
        const float qx = std::fabs(x + 0.5f - cx) - hx + r, qy = std::fabs(y + 0.5f - cy) - hy + r;
        const float d = std::hypot(std::max(qx, 0.0f), std::max(qy, 0.0f)) + std::min(std::max(qx, qy), 0.0f) - r;
        const float cov = std::clamp(0.5f - d, 0.0f, 1.0f) * clip;
        if (cov <= 0) continue;
        // (the bevel: light from the upper left, over the first 2 px; the edge the last 1.2 px)
        const float fromL = x + 0.5f - x0, fromT = y + 0.5f - y0;
        Rgb col = c;
        const float lit = std::max(std::clamp(1 - fromL / 2.5f, 0.0f, 1.0f), std::clamp(1 - fromT / 2.5f, 0.0f, 1.0f));
        col = mix(col, light, 0.7f * lit);
        col = mix(col, edge, std::clamp(1.0f + d / 1.2f, 0.0f, 1.0f) * 0.8f);
        blend(px(x, y), col, alpha * cov);
      }
    }
  }
  // Light added as a screen, an ellipse's soft fall-off (a Gaussian), above y = base only.
  void glow(float cx, float base, float rx, float ry, Rgb c, float amount) {
    const int ix0 = std::max(0, int(cx - 2.5f * rx)), ix1 = std::min(w_, int(cx + 2.5f * rx) + 1);
    const int iy0 = std::max(0, int(base - 2.5f * ry)), iy1 = std::min(h_, int(base));
    for (int y = iy0; y < iy1; ++y)
      for (int x = ix0; x < ix1; ++x) {
        const float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - base) / ry;
        const float a = amount * std::exp(-0.5f * (dx * dx + dy * dy));
        float* p = px(x, y);
        p[0] = 255 - (255 - p[0]) * (1 - a * c.r / 255);
        p[1] = 255 - (255 - p[1]) * (1 - a * c.g / 255);
        p[2] = 255 - (255 - p[2]) * (1 - a * c.b / 255);
      }
  }
  // A disc, its colour from cTop at its top to cBottom at its bottom; feather: its edge's softness (px).
  void disc(float cx, float cy, float r, Rgb cTop, Rgb cBottom, float alpha, float feather = 1.0f) {
    const int ix0 = std::max(0, int(cx - r - feather - 1)), ix1 = std::min(w_, int(cx + r + feather + 2));
    const int iy0 = std::max(0, int(cy - r - feather - 1)), iy1 = std::min(h_, int(cy + r + feather + 2));
    for (int y = iy0; y < iy1; ++y) {
      const Rgb c = mix(cTop, cBottom, std::clamp((y + 0.5f - (cy - r)) / (2 * r), 0.0f, 1.0f));
      for (int x = ix0; x < ix1; ++x) {
        const float d = std::hypot(x + 0.5f - cx, y + 0.5f - cy) - r;
        const float cov = std::clamp(0.5f - d / feather, 0.0f, 1.0f);
        if (cov > 0) blend(px(x, y), c, alpha * cov);
      }
    }
  }
  // ... the same all round a centre (a lamp's halo).
  void halo(float cx, float cy, float rx, float ry, Rgb c, float amount) {
    const int ix0 = std::max(0, int(cx - 2.5f * rx)), ix1 = std::min(w_, int(cx + 2.5f * rx) + 1);
    const int iy0 = std::max(0, int(cy - 2.5f * ry)), iy1 = std::min(h_, int(cy + 2.5f * ry) + 1);
    for (int y = iy0; y < iy1; ++y)
      for (int x = ix0; x < ix1; ++x) {
        const float dx = (x + 0.5f - cx) / rx, dy = (y + 0.5f - cy) / ry;
        const float a = amount * std::exp(-0.5f * (dx * dx + dy * dy));
        float* p = px(x, y);
        p[0] = 255 - (255 - p[0]) * (1 - a * c.r / 255);
        p[1] = 255 - (255 - p[1]) * (1 - a * c.g / 255);
        p[2] = 255 - (255 - p[2]) * (1 - a * c.b / 255);
      }
  }
  // A stroke: segments laid into a coverage mask (the most of any at a pixel, so the joints do not darken), then
  // blended at once. Segment: from (x0, y0) radius r0 to (x1, y1) radius r1; nothing at y >= clipY.
  void strokeSegment(float x0, float y0, float x1, float y1, float r0, float r1, float clipY) {
    if (m_.empty()) m_.assign(size_t(w_) * h_, 0.0f);
    const float R = std::max(r0, r1) + 1.5f;
    const int ix0 = std::max(0, int(std::min(x0, x1) - R)), ix1 = std::min(w_, int(std::max(x0, x1) + R) + 1);
    const int iy0 = std::max(0, int(std::min(y0, y1) - R)), iy1 = std::min({h_, int(std::max(y0, y1) + R) + 1, int(std::ceil(clipY))});
    const float dx = x1 - x0, dy = y1 - y0, ll = dx * dx + dy * dy;
    for (int y = iy0; y < iy1; ++y)
      for (int x = ix0; x < ix1; ++x) {
        const float px_ = x + 0.5f - x0, py_ = y + 0.5f - y0;
        const float u = ll > 0 ? std::clamp((px_ * dx + py_ * dy) / ll, 0.0f, 1.0f) : 0.0f;
        const float d = std::hypot(px_ - u * dx, py_ - u * dy), r = r0 + (r1 - r0) * u;
        const float cov = std::clamp(r + 0.5f - d, 0.0f, 1.0f) * std::clamp(clipY - y, 0.0f, 1.0f);
        if (cov <= 0) continue;
        float& m = m_[size_t(y) * w_ + x];
        m = std::max(m, cov);
        mx0_ = std::min(mx0_, x), mx1_ = std::max(mx1_, x + 1), my0_ = std::min(my0_, y), my1_ = std::max(my1_, y + 1);
      }
  }
  void strokeApply(Rgb c, float alpha) {
    for (int y = my0_; y < my1_; ++y)
      for (int x = mx0_; x < mx1_; ++x) {
        float& m = m_[size_t(y) * w_ + x];
        if (m > 0) blend(px(x, y), c, alpha * m), m = 0;
      }
    mx0_ = my0_ = 1 << 30, mx1_ = my1_ = 0;
  }
  void copyFrom(const std::vector<float>& src) { std::copy(src.begin(), src.end(), p_.begin()); }
  std::vector<float>& data() { return p_; }
  void toBytes(uint8_t* out) const {
    for (size_t i = 0; i < p_.size(); ++i) out[i] = uint8_t(std::clamp(int(std::lround(p_[i])), 0, 255));
  }


 private:
  int w_, h_;
  std::vector<float> p_;
  std::vector<float> m_;  // (strokeSegment's coverage)
  int mx0_ = 1 << 30, mx1_ = 0, my0_ = 1 << 30, my1_ = 0;
};

// From 0 to 1, starting and ending at rest.
inline float ease(float u) { u = std::clamp(u, 0.0f, 1.0f); return u * u * (3 - 2 * u); }

}  // namespace pajupilli::video
