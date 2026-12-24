// The harp (src/strucktile.h): from its side, the column at the left, the player at the right.
#include <algorithm>
#include <cmath>

#include "strucktile.h"
#include "tilepaint.h"

namespace pajupilli {

using namespace video;

namespace {

class HarpTile : public StruckTile {
 public:
  HarpTile(StruckPart part, float x, float y, float w, float h) : StruckTile(std::move(part)), n_(part_.shape.pieces) {
    fit(x, y, w, h, -165, -1760, 860, 235);
    for (const StruckFrame& f : part_.frames)
      for (const StruckTouch& q : f.touches)
        if (q.piece >= 0 && q.piece < n_) plucks_.push_back({f.t, q.piece, q.force, q.hand});
  }

  void drawStill(Canvas& cv) const override {
    const Rgb wood = c8(150, 88, 46), gold = c8(212, 168, 92), dark = c8(92, 52, 30);
    // Their shadow, the sound box behind the board, the base.
    const P b0 = board(-1.5f), b1 = board(float(n_) + 0.5f);
    quad(cv, {{b0.x + 40, b0.y + 60}, {b1.x + 30, b1.y + 20}, {b1.x + 120, b1.y + 40}, {b0.x + 330, b0.y + 90}}, c8(0, 0, 0), 0, 0.25f);
    quad(cv, smoothOutline(std::vector<P>{{b0.x, b0.y}, {0.5f * (b0.x + b1.x), 0.5f * (b0.y + b1.y)}, {b1.x, b1.y}, {b1.x + 72, b1.y + 24}, {0.5f * (b0.x + b1.x) + 150, 0.5f * (b0.y + b1.y) + 66}, {b0.x + 236, b0.y + 62}}, 6), wood, 0.16f);
    quad(cv, {{b0.x - 3, b0.y}, {b1.x - 3, b1.y}, {b1.x + 9, b1.y + 5}, {b0.x + 11, b0.y + 5}}, c8(222, 186, 130), 0.1f);  // (the board, edge on)
    quad(cv, smoothOutline(std::vector<P>{{-120, 58}, {300, 58}, {318, 172}, {-138, 172}}, 5), dark, 0.10f);
    // The column, fluted, with its capital and its foot.
    quad(cv, {{-104, -1560}, {-50, -1560}, {-46, 70}, {-108, 70}}, gold, 0.45f);
    for (float x : {-92.0f, -78.0f, -64.0f}) quad(cv, {{x - 1.5f, -1530}, {x + 1.5f, -1530}, {x + 1.5f, 40}, {x - 1.5f, 40}}, scale(gold, 0.62f), 0, 0.6f);
    quad(cv, smoothOutline(std::vector<P>{{-124, -1700}, {-30, -1700}, {-44, -1540}, {-110, -1540}}, 5), scale(gold, 1.06f), 0.4f);
    quad(cv, smoothOutline(std::vector<P>{{-124, 20}, {-30, 20}, {-22, 80}, {-132, 80}}, 5), scale(gold, 0.95f), 0.3f);
    // The neck over the strings' tops, its pins.
    std::vector<P> neck;
    for (int s = -3; s <= n_ + 1; s += 2) { const P t = top(float(s)); neck.push_back({t.x, t.y - 34}); }
    std::vector<P> upper;
    for (int s = n_ + 1; s >= -3; s -= 4) { const P t = top(float(s)); const float k = std::clamp(1 - float(s) / float(n_), 0.0f, 1.1f); upper.push_back({t.x + 4, t.y - 34 - 74 - 34 * std::sin(3.0f * k)}); }
    neck.insert(neck.end(), upper.begin(), upper.end());
    quad(cv, smoothOutline(neck, 3), wood, 0.14f);
    for (int s = 0; s < n_; ++s) {
      const P t = top(float(s)), pin = place(t.x, t.y - 58), disc = place(t.x, t.y - 12);
      cv.disc(pin.x, pin.y, std::max(1.0f, 5 * scale_), c8(232, 226, 210), c8(140, 132, 116), 1);
      cv.disc(disc.x, disc.y, std::max(0.8f, 3.6f * scale_), c8(236, 200, 120), c8(160, 120, 60), 0.9f);
    }
    // The pedals' slots: three notches each, flat at the top.
    for (int k = 0; k < 7; ++k)
      for (int j = -1; j <= 1; ++j) {
        const P p = place(pedalX(k), 115 + 28 * float(j));
        cv.disc(p.x, p.y, std::max(1.2f, 6 * scale_), c8(40, 24, 16), c8(58, 36, 24), 1);
      }
  }

  void draw(Canvas& cv, double t) const override {
    if (part_.frames.empty()) return;
    const StruckFrame& f = part_.frames[frameAt(t)];
    for (int s = 0; s < n_; ++s) {
      const P a = pt(board(float(s))), b = pt(top(float(s)));
      // (the Cs red, the Fs blue; the low ones wound with metal)
      const int letter = s % 7;
      const Rgb c = letter == 0 ? c8(226, 84, 72) : letter == 3 ? c8(96, 134, 196) : s < 12 ? c8(206, 194, 170) : c8(236, 226, 204);
      const float thin = std::max(0.55f, (s < 12 ? 1.5f - 0.05f * float(s) : 0.85f - 0.012f * float(s - 12)) * scale_);
      Veil v(cv);
      v.segment(a, b, thin + 1, [&](float d2, float) { return std::clamp(thin - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
      v.apply([&](float* p, float m) { Canvas::blend(p, c, 0.88f * m); });
      const float ring = std::min(1.1f, ringOf(f, s));
      if (ring < 0.03f) continue;
      const float wide = (2 + 6.5f * ring * std::min(1.0f, 0.4f + size(s) / 900)) * scale_;
      constexpr int kN = 14;
      for (int i = 0; i < kN; ++i) {
        const float u0 = float(i) / kN, u1 = float(i + 1) / kN, r0 = thin + wide * std::sin(float(M_PI) * u0), r1 = thin + wide * std::sin(float(M_PI) * u1);
        v.segment(P{lerp(a.x, b.x, u0), lerp(a.y, b.y, u0)}, P{lerp(a.x, b.x, u1), lerp(a.y, b.y, u1)}, std::max(r0, r1) + 1, [&](float d2, float q) { return std::clamp(lerp(r0, r1, q) - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
      }
      v.apply([&](float* p, float m) { Canvas::blend(p, mix(c8(255, 214, 140), c, letter == 0 || letter == 3 ? 0.45f : 0.0f), std::min(0.8f, 0.9f * ring) * m); });
    }
    for (int k = 0; k < 7; ++k) {
      const float y = 115 + 28 * std::clamp(f.tune[k], -1.0f, 1.0f), x = pedalX(k);
      quad(cv, smoothOutline(std::vector<P>{{x - 14, y - 7}, {x + 14, y - 7}, {x + 14, y + 7}, {x - 14, y + 7}}, 3), c8(226, 184, 104), 0.5f);
    }
    // The fingers, there a moment before their string sounds, going in behind it as it is let go.
    const auto from = std::lower_bound(plucks_.begin(), plucks_.end(), t - 0.5, [](const Pluck& p, double v) { return p.t < v; });
    for (auto it = from; it != plucks_.end() && it->t < t + 0.12; ++it) {
      const float since = float(t - it->t), there = since < 0 ? ease(1 + since / 0.12f) : 1 - ease(since / 0.34f);
      if (there < 0.02f) continue;
      const P b = board(float(it->string));
      const float x = b.x + (since > 0 ? 26 * ease(since / 0.2f) : 0), y = b.y - 0.42f * size(it->string), r = 8.5f * scale_;
      const bool left = it->hand == 0;
      const P tip = place(x, y), base = place(x + 125, y + (left ? 34.0f : -30.0f));
      const float lit = since < 0 ? 0 : std::exp(-since / 0.13f);
      if (lit > 0.03f) cv.halo(tip.x, tip.y, 5 * r, 5 * r, c8(255, 206, 128), 0.38f * lit);
      Veil v(cv);
      auto lay = [&](float d, float soft) {
        v.segment(P{tip.x + d, tip.y + 1.3f * d}, P{base.x + d, base.y + 1.3f * d}, r + soft + 1, [&](float d2, float u) { return std::clamp((r * (1 + 0.12f * u) - std::sqrt(d2)) / soft + 0.5f, 0.0f, 1.0f) * (1 - ease(1.05f * u)); });
      };
      lay(3 * scale_, 5);
      v.apply([&](float* p, float m) { Canvas::blend(p, c8(0, 0, 0), 0.32f * there * m); });
      lay(0, 1.1f);
      const Rgb skin = left ? c8(214, 178, 158) : c8(238, 206, 178);
      v.apply([&](float* p, float m) { Canvas::blend(p, skin, 0.94f * there * m); });
    }
  }

 private:
  struct Pluck { double t; int string; float force; int hand; };
  float size(int s) const { return 1000 * part_.shape.size[size_t(std::clamp(s, 0, n_ - 1))]; }
  // (mm; the base at 0, up is less) string s where it leaves the board, and its top at the neck.
  P board(float s) const { return {14.2f * s, -20 - 18.6f * s}; }
  P top(float s) const {
    const P b = board(s);
    const float q = std::clamp(s, 0.0f, float(n_ - 1)), len = lerp(size(int(q)), size(int(q) + 1), q - std::floor(q));
    // (the two lowest, without discs, are hung on longer: drawn in the neck's own curve)
    if (s < 2) { const P u = top(2), v = top(6); return {b.x, u.y + (v.y - u.y) / 4 * (s - 2)}; }
    return {b.x, board(q).y - len};
  }
  P pt(P p) const { return place(p.x, p.y); }
  static float pedalX(int k) { return -62 + 46 * float(k) + (k > 2 ? 34 : 0); }  // (D C B, E F G A)
  int n_;
  std::vector<Pluck> plucks_;
};

}  // namespace

std::unique_ptr<StruckTile> makeHarpTile(StruckPart part, float x, float y, float w, float h) {
  return std::make_unique<HarpTile>(std::move(part), x, y, w, h);
}

}  // namespace pajupilli
