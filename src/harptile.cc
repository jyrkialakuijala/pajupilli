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
    fit(x, y, w, h, -165, -1760, 940, 235);
    leans_ = std::any_of(part_.frames.begin(), part_.frames.end(), [](const StruckFrame& f) { return f.leans; });
    if (leans_) makeSprite(x, y, w, h);
    for (const StruckFrame& f : part_.frames)
      for (const StruckTouch& q : f.touches)
        if (q.piece >= 0 && q.piece < n_) plucks_.push_back({f.t, q.piece, q.force, q.hand});
  }

  void drawStill(Canvas& cv) const override {
    if (!leans_) { drawBody(cv); return; }
    const P a = place(-150, 172), b = place(330, 172);  // (its shadow on the floor)
    Veil v(cv);
    v.segment(a, b, 16 * scale_, [&](float d2, float) { return std::exp(-d2 / (60 * scale_ * scale_)); });
    v.apply([&](float* p, float m) { Canvas::blend(p, c8(0, 0, 0), 0.4f * m); });
  }

  void drawBody(Canvas& cv) const {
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
    const size_t at = frameAt(t);
    const StruckFrame& f = part_.frames[at];
    Turn turn;
    if (leans_) {
      const StruckFrame& g = part_.frames[std::min(at + 1, part_.frames.size() - 1)];
      const float u = g.t > f.t ? std::clamp(float((t - f.t) / (g.t - f.t)), 0.0f, 1.0f) : 0.0f;
      const float a = kRest + lerp(f.lean, g.lean, u);
      turn = {std::cos(a), std::sin(a)};
      drawSprite(cv, turn);
    }
    auto pt = [&](P p) { const P q = turn(p); return place(q.x, q.y); };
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
      quad(cv, smoothOutline(std::vector<P>{turn({x - 14, y - 7}), turn({x + 14, y - 7}), turn({x + 14, y + 7}), turn({x - 14, y + 7})}, 3), c8(226, 184, 104), 0.5f);
    }
    // The fingers, there a moment before their string sounds, going in behind it as it is let go.
    const auto from = std::lower_bound(plucks_.begin(), plucks_.end(), t - 0.5, [](const Pluck& p, double v) { return p.t < v; });
    for (auto it = from; it != plucks_.end() && it->t < t + 0.12; ++it) {
      const float since = float(t - it->t), there = since < 0 ? ease(1 + since / 0.12f) : 1 - ease(since / 0.34f);
      if (there < 0.02f) continue;
      const P b = board(float(it->string));
      const float x = b.x + (since > 0 ? 26 * ease(since / 0.2f) : 0), y = b.y - 0.42f * size(it->string), r = 8.5f * scale_;
      const bool left = it->hand == 0;
      const P tip = pt({x, y}), base = pt({x + 125, y + (left ? 34.0f : -30.0f)});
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
  // Turned about its hind feet, the player's side of the base (clockwise: towards the player).
  static constexpr float kFeetX = 300, kFeetY = 172, kRest = 4.5f * float(M_PI) / 180;
  struct Turn {
    float c = 1, s = 0;
    P operator()(P p) const { const float x = p.x - kFeetX, y = p.y - kFeetY; return {kFeetX + c * x - s * y, kFeetY + s * x + c * y}; }
    P back(P p) const { const float x = p.x - kFeetX, y = p.y - kFeetY; return {kFeetX + c * x + s * y, kFeetY - s * x + c * y}; }
  };
  // The body drawn once at twice the size, on black and on white: what differs is what shows through.
  void makeSprite(float x, float y, float w, float h) {
    sx_ = int(x) - 8, sy_ = int(y) - 8, sw_ = int(w) + 16, sh_ = int(h) + 16;
    const float scale0 = scale_, ox0 = ox_, oy0 = oy_;
    scale_ *= 2, ox_ = 2 * (ox_ - float(sx_)), oy_ = 2 * (oy_ - float(sy_));
    Canvas dark(2 * sw_, 2 * sh_), pale(2 * sw_, 2 * sh_);
    std::fill(pale.data().begin(), pale.data().end(), 255.0f);
    drawBody(dark), drawBody(pale);
    scale_ = scale0, ox_ = ox0, oy_ = oy0;
    sprite_.resize(size_t(4) * dark.data().size() / 3);
    for (size_t i = 0; i < sprite_.size() / 4; ++i) {
      const float *a = &dark.data()[3 * i], *b = &pale.data()[3 * i];
      for (size_t c = 0; c < 3; ++c) sprite_[4 * i + c] = a[c];
      sprite_[4 * i + 3] = std::clamp(1 - (b[0] - a[0] + b[1] - a[1] + b[2] - a[2]) / 765, 0.0f, 1.0f);
    }
  }
  void drawSprite(Canvas& cv, const Turn& turn) const {
    const float bx = 2 * (ox_ - float(sx_)), by = 2 * (oy_ - float(sy_));
    const int W = 2 * sw_, H = 2 * sh_;
    for (int y = std::max(0, sy_); y < std::min(cv.height(), sy_ + sh_); ++y)
      for (int x = std::max(0, sx_); x < std::min(cv.width(), sx_ + sw_); ++x) {
        const P q = turn.back({(float(x) + 0.5f - ox_) / scale_, (float(y) + 0.5f - oy_) / scale_});
        const float u = bx + 2 * scale_ * q.x - 0.5f, v = by + 2 * scale_ * q.y - 0.5f;
        if (!(u > 1 && v > 1 && u < float(W - 3) && v < float(H - 3))) continue;
        // (a tent one of the picture's pixels wide each way, two of its own: 3 x 3)
        const int iu = int(u + 0.5f), iv = int(v + 0.5f);
        const float fu = u - float(iu), fv = v - float(iv);
        const float wu[3] = {0.5f * (0.5f - fu), 0.5f, 0.5f * (0.5f + fu)}, wv[3] = {0.5f * (0.5f - fv), 0.5f, 0.5f * (0.5f + fv)};
        float s[4] = {0, 0, 0, 0};
        for (int j = 0; j < 3; ++j) {
          const float* r = &sprite_[4 * (size_t(iv + j - 1) * size_t(W) + size_t(iu - 1))];
          for (int i = 0; i < 3; ++i)
            for (int c = 0; c < 4; ++c) s[c] += wu[i] * wv[j] * r[4 * i + c];
        }
        if (s[3] <= 0.002f) continue;
        float* p = cv.px(x, y);
        for (int c = 0; c < 3; ++c) p[c] = p[c] * (1 - s[3]) + s[c];
      }
  }
  static float pedalX(int k) { return -62 + 46 * float(k) + (k > 2 ? 34 : 0); }  // (D C B, E F G A)
  int n_;
  std::vector<Pluck> plucks_;
  bool leans_ = false;
  std::vector<float> sprite_;  // (r, g, b laid on, how much covers)
  int sx_ = 0, sy_ = 0, sw_ = 0, sh_ = 0;
};

}  // namespace

std::unique_ptr<StruckTile> makeHarpTile(StruckPart part, float x, float y, float w, float h) {
  return std::make_unique<HarpTile>(std::move(part), x, y, w, h);
}

}  // namespace pajupilli
