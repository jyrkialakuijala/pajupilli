// The timpani (src/strucktile.h): from above, the player at the bottom, the largest drum at the left.
#include <algorithm>
#include <array>
#include <cmath>

#include "strucktile.h"
#include "tilepaint.h"

namespace pajupilli {

using namespace video;

namespace {

class TimpaniTile : public StruckTile {
 public:
  TimpaniTile(StruckPart part, float x, float y, float w, float h) : StruckTile(std::move(part)) {
    static constexpr float kInch[5] = {32, 29, 26, 23, 20};
    constexpr float R = 1180, kGap = 95;
    float a[5] = {}, all = 0;
    for (int i = 1; i < 5; ++i) all += (12.7f * (kInch[i - 1] + kInch[i]) + kGap) / R, a[i] = all;
    float left = 1e9f, right = -1e9f, top = 1e9f, bottom = -1e9f;
    for (int i = 0; i < 5; ++i) {
      const float g = a[i] - 0.5f * all, r = 12.7f * kInch[i];
      drum_[i] = {R * std::sin(g), -R * std::cos(g), r, -std::sin(g), std::cos(g)};
      left = std::min(left, drum_[i].x - r), right = std::max(right, drum_[i].x + r), top = std::min(top, drum_[i].y - r), bottom = std::max(bottom, drum_[i].y + r);
    }
    fit(x, y, w, h, left - 80, top - 150, right + 80, bottom + 60);
    // The heads' sound: what each stroke gives, dying away as the drum does, sooner under a hand.
    const size_t n = part_.frames.size();
    ring_.assign(n, {});
    std::array<Ring, 5> now{};
    std::vector<MalletWays::Stroke> s;
    for (size_t i = 0; i < n; ++i) {
      const StruckFrame& f = part_.frames[i];
      const float dt = i ? float(f.t - part_.frames[i - 1].t) : 0;
      for (int d = 0; d < 5; ++d) {
        const float t60 = size_t(d) < f.ring.size() ? std::max(0.3f, f.ring[size_t(d)]) : 2.0f;
        now[size_t(d)].amp *= std::exp(-dt * (f.hand[d] ? 14.0f : 3.0f / t60));  // (seen: a square root of the power's)
        now[size_t(d)].wave += dt;
        now[size_t(d)].lain = !f.hand[d] ? 9 : i && part_.frames[i - 1].hand[d] ? now[size_t(d)].lain + dt : 0;
      }
      for (const StruckTouch& q : f.touches) {
        if (q.piece < 0 || q.piece > 4) continue;
        const Drum& d = drum_[q.piece];
        const float side = q.hand == 0 ? -0.13f : 0.13f, r = d.r * std::clamp(q.r, 0.0f, 0.95f);
        const float hx = d.x + r * d.px - side * d.r * d.py, hy = d.y + r * d.py + side * d.r * d.px;
        Ring& g = now[size_t(q.piece)];
        g.amp = std::min(1.0f, std::max(g.amp, 0.25f + 0.75f * q.force)), g.wave = 0, g.x = hx, g.y = hy;
        s.push_back({f.t, hx, hy, q.force, -1});
      }
      ring_[i] = now;
    }
    ways_.plan(std::move(s), 420, 2);
  }

  void drawStill(Canvas& cv) const override {
    for (const Drum& d : drum_) {
      const P c = place(d.x, d.y);
      const float r = d.r * scale_;
      cv.disc(c.x + 0.05f * r, c.y + 0.09f * r, 1.10f * r, c8(0, 0, 0), c8(0, 0, 0), 0.32f, 0.22f * r);
      cv.disc(c.x, c.y, 1.085f * r, c8(214, 140, 88), c8(112, 58, 34), 1);    // (the copper bowl)
      cv.disc(c.x, c.y, 1.035f * r, c8(214, 216, 222), c8(120, 124, 132), 1);  // (the counterhoop)
      cv.disc(c.x, c.y, 0.985f * r, c8(72, 66, 60), c8(96, 90, 82), 1);
      cv.disc(c.x, c.y, 0.965f * r, c8(238, 228, 206), c8(206, 192, 164), 1);  // (the head)
      cv.halo(c.x - 0.22f * r, c.y - 0.26f * r, 0.34f * r, 0.30f * r, c8(255, 250, 236), 0.20f);
      for (int k = 0; k < 8; ++k) {
        const float a = (float(k) + 0.5f) * float(M_PI) / 4;
        cv.disc(c.x + 1.045f * r * std::cos(a), c.y + 1.045f * r * std::sin(a), 0.045f * r, c8(236, 238, 242), c8(110, 114, 122), 1);
      }
      // (the gauge, across the drum from the player)
      Veil v(cv);
      for (int k = 0; k < 12; ++k) v.segment(gauge(d, float(k) / 12, 1.20f), gauge(d, float(k + 1) / 12, 1.20f), 3, [&](float d2, float) { return std::clamp(1.6f - std::sqrt(d2), 0.0f, 1.0f); });
      v.apply([&](float* p, float m) { Canvas::blend(p, c8(150, 154, 162), 0.6f * m); });
    }
  }

  void draw(Canvas& cv, double t) const override {
    if (part_.frames.empty()) return;
    const size_t at = frameAt(t);
    const StruckFrame& f = part_.frames[at];
    for (int i = 0; i < 5; ++i) {
      const Drum& d = drum_[i];
      const Ring& g = ring_[at][size_t(i)];
      const P c = place(d.x, d.y);
      const float r = 0.965f * d.r * scale_;
      if (g.amp > 0.02f) {
        // The head lit from where it was struck, and a wave going out over it.
        const P h = place(g.x, g.y);
        const float wave = 2.2f * r * (1 - std::exp(-g.wave / 0.16f)), thick = 0.10f * r, fresh = std::exp(-g.wave / 0.14f);
        const int x0 = std::max(0, int(c.x - r)), x1 = std::min(cv.width(), int(c.x + r) + 1), y0 = std::max(0, int(c.y - r)), y1 = std::min(cv.height(), int(c.y + r) + 1);
        for (int y = y0; y < y1; ++y)
          for (int x = x0; x < x1; ++x) {
            const float dx = float(x) + 0.5f - c.x, dy = float(y) + 0.5f - c.y, in = r - std::sqrt(dx * dx + dy * dy);
            if (in <= 0) continue;
            const float hx = float(x) + 0.5f - h.x, hy = float(y) + 0.5f - h.y, q = std::sqrt(hx * hx + hy * hy), w = (q - wave) / thick;
            const float a = g.amp * (0.42f * std::exp(-q * q / (1.1f * r * r)) + 0.45f * fresh * std::exp(-w * w)) * std::min(1.0f, in / (0.05f * r));
            Canvas::blend(cv.px(x, y), c8(255, 176, 84), std::min(0.85f, a));
          }
      }
      if (const float lies = ease(g.lain / 0.06f) * (1 - ease((g.lain - 0.45f) / 0.35f)); lies > 0.01f) cv.disc(c.x + 0.45f * r * d.px, c.y + 0.45f * r * d.py, 0.26f * r, c8(226, 188, 158), c8(188, 142, 112), 0.55f * lies, 0.16f * r);
      const float lo = size_t(2 * i + 1) < part_.shape.size.size() ? part_.shape.size[size_t(2 * i)] : 36, hi = size_t(2 * i + 1) < part_.shape.size.size() ? part_.shape.size[size_t(2 * i + 1)] : 60;
      const P n = gauge(d, std::clamp((f.tune[i] - lo) / std::max(1.0f, hi - lo), 0.0f, 1.0f), 1.20f);
      cv.disc(n.x, n.y, std::max(2.5f, 15 * scale_), c8(255, 206, 128), c8(214, 146, 72), 0.55f + 0.45f * std::min(1.0f, g.amp * 1.5f));
    }
    for (int k = 0; k < ways_.count(); ++k) {
      const MalletWays::Pose p = ways_.at(k, t);
      if (p.lift < 0) continue;
      const float lift = 120 * p.lift;
      const P tip = place(p.x, p.y - 0.4f * lift), under = place(p.x + 0.35f * lift, p.y + 0.45f * lift), hand = place(0.45f * p.x + (k ? 90.0f : -90.0f), std::min(60.0f, p.y + 640));
      const float r = 27 * scale_, thick = std::max(1.2f, 7 * scale_);
      cv.disc(under.x, under.y, r, c8(0, 0, 0), c8(0, 0, 0), 0.30f - 0.1f * p.lift, 3 + 8 * p.lift);
      Veil v(cv);
      v.segment(tip, hand, thick + 1, [&](float d2, float u) { const float w = std::clamp(1.2f * u, 0.0f, 1.0f); return std::clamp(thick - std::sqrt(d2) + 0.5f, 0.0f, 1.0f) * (1 - w * w * (3 - 2 * w)); });
      v.apply([&](float* q, float a) { Canvas::blend(q, c8(206, 170, 120), 0.95f * a); });
      cv.disc(tip.x, tip.y, r, c8(250, 246, 238), c8(190, 182, 170), 1, 1.6f);
    }
  }

 private:
  struct Drum { float x, y, r, px, py; };  // (px, py: towards the player)
  struct Ring { float amp = 0, wave = 9, x = 0, y = 0, lain = 9; };  // (lain: s since the hand came down on it)
  P gauge(const Drum& d, float u, float out) const {
    const float a = std::atan2(-d.py, -d.px) + (u - 0.5f) * 1.25f;
    return place(d.x + out * d.r * std::cos(a), d.y + out * d.r * std::sin(a));
  }
  Drum drum_[5];
  std::vector<std::array<Ring, 5>> ring_;  // (one a frame)
  MalletWays ways_;
};

}  // namespace

std::unique_ptr<StruckTile> makeTimpaniTile(StruckPart part, float x, float y, float w, float h) {
  return std::make_unique<TimpaniTile>(std::move(part), x, y, w, h);
}

}  // namespace pajupilli
