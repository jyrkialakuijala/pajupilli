// The mallet instruments and the tubular bells (src/strucktile.h).
#include <algorithm>
#include <cmath>

#include "strucktile.h"
#include "tilepaint.h"

namespace pajupilli {

using namespace video;

namespace {

bool black(int midi) { const int pc = midi % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }

class BarsTile : public StruckTile {
 public:
  BarsTile(StruckPart part, float x, float y, float w, float h) : StruckTile(std::move(part)) {
    const std::string& n = part_.shape.name;
    kind_ = n == "marimba" ? kMarimba : n == "xylophone" ? kXylophone : n == "glockenspiel" ? kGlockenspiel : kVibraphone;
    lay();
    float left = 1e9f, right = -1e9f, top = 1e9f, bottom = -1e9f;
    for (const Bar& b : bars_) left = std::min(left, b.x - b.w), right = std::max(right, b.x + b.w), top = std::min(top, b.y0), bottom = std::max(bottom, b.y1);
    shaft_ = 0.62f * (bottom - top);
    fit(x, y, w, h, left - 0.03f * (right - left), top - 0.10f * (bottom - top), right + 0.03f * (right - left), bottom + 0.45f * shaft_);
    std::vector<MalletWays::Stroke> s;
    for (const StruckFrame& f : part_.frames)
      for (const StruckTouch& q : f.touches)
        if (q.piece >= 0 && q.piece < int(bars_.size())) {
          const Bar& b = bars_[size_t(q.piece)];
          // (a natural near its middle; a sharp at its near end, over the naturals)
          s.push_back({f.t, b.x, black(part_.shape.low + q.piece) ? b.y1 - 0.10f * (b.y1 - b.y0) : lerp(b.y0, b.y1, 0.46f), q.force, q.hand});
        }
    ways_.plan(std::move(s), 0.16f * (right - left), kind_ == kGlockenspiel || kind_ == kXylophone ? 2 : 4);
  }

  void drawStill(Canvas& cv) const override {
    const Bar &a = bars_.front(), &z = bars_.back();
    const bool wood = kind_ == kMarimba || kind_ == kXylophone;
    // The frame: two rails under each row, through the bars' nodes, and the ends.
    const Rgb rail = kind_ == kVibraphone ? c8(74, 78, 86) : c8(58, 44, 38);
    auto row = [&](bool sharps) {
      const Bar *p = nullptr, *q = nullptr;
      for (size_t i = 0; i < bars_.size(); ++i)
        if (black(part_.shape.low + int(i)) == sharps) { if (!p) p = &bars_[i]; q = &bars_[i]; }
      if (!p) return;
      for (float u : {0.224f, 0.776f}) {
        const float ya = lerp(p->y0, p->y1, u), yb = lerp(q->y0, q->y1, u), k = 0.012f * (a.y1 - a.y0) + 3;
        quad(cv, {{a.x - a.w, ya - k}, {z.x + z.w, yb - k}, {z.x + z.w, yb + k}, {a.x - a.w, ya + k}}, rail, 0);
      }
    };
    row(true), row(false);
    for (const Bar* e : {&a, &z}) {
      const float s = e == &a ? -1.0f : 1.0f, x0 = e->x + s * (0.5f * e->w + 6), x1 = x0 + s * 0.35f * a.w;
      quad(cv, smoothOutline(std::vector<P>{{std::min(x0, x1), -0.9f * (e->y1 - e->y0)}, {std::max(x0, x1), -0.9f * (e->y1 - e->y0)}, {std::max(x0, x1), 0.95f * (e->y1 - e->y0)}, {std::min(x0, x1), 0.95f * (e->y1 - e->y0)}}, 3), scale(rail, 1.25f), 0.10f);
    }
    for (size_t i = 0; i < bars_.size(); ++i) {
      const Bar& b = bars_[i];
      const float r = std::min(0.16f * b.w, 6.0f) * scale_;
      const P p = place(b.x - 0.5f * b.w, b.y0), q = place(b.x + 0.5f * b.w, b.y1);
      cv.bar(p.x + 0.09f * b.w * scale_, p.y + 0.11f * b.w * scale_, q.x + 0.12f * b.w * scale_, q.y + 0.18f * b.w * scale_, r, c8(0, 0, 0), 0.34f, 1e9f);
      const float vary = 1 + (wood ? 0.05f : 0.015f) * std::sin(12.9f * float(i));
      const Rgb c = scale(kind_ == kVibraphone ? c8(196, 190, 176) : kind_ == kMarimba ? c8(148, 74, 44) : kind_ == kXylophone ? c8(166, 88, 50) : c8(198, 204, 214), vary);
      cv.bar(p.x, p.y, q.x, q.y, r, c, 1, 1e9f);
      // (its grain, or the metal's brushed light)
      const int x0 = std::max(0, int(p.x + 1)), x1 = std::min(cv.width(), int(q.x)), y0 = std::max(0, int(p.y + 1)), y1 = std::min(cv.height(), int(q.y));
      for (int y = y0; y < y1; ++y)
        for (int x = x0; x < x1; ++x) {
          const float u = (float(x) - p.x) / (q.x - p.x), v = (float(y) - p.y) / (q.y - p.y);
          const float g = wood ? 0.05f * std::sin(26 * u + 2.0f * std::sin(5 * v + float(i))) + 0.05f * (0.5f - v) : 0.10f * std::exp(-30 * (u - 0.3f) * (u - 0.3f)) - 0.06f * v;
          float* k = cv.px(x, y);
          for (int ch = 0; ch < 3; ++ch) k[ch] = std::clamp(k[ch] * (1 + g), 0.0f, 255.0f);
        }
      for (float u : {0.224f, 0.776f}) {  // (the cord's holes)
        const P h = place(b.x, lerp(b.y0, b.y1, u));
        cv.disc(h.x, h.y, std::max(1.0f, 0.085f * b.w * scale_), c8(24, 20, 20), c8(60, 54, 52), 0.8f);
      }
    }
  }

  void draw(Canvas& cv, double t) const override {
    if (part_.frames.empty()) return;
    const StruckFrame& f = part_.frames[frameAt(t)];
    const float open = kind_ == kVibraphone ? 0.45f + 0.55f * f.fan : 1.0f;
    for (size_t i = 0; i < bars_.size(); ++i) {
      const float a = std::min(1.0f, 1.15f * ringOf(f, int(i))) * open;
      if (a < 0.02f) continue;
      const Bar& b = bars_[i];
      const P p = place(b.x - 0.5f * b.w, b.y0), q = place(b.x + 0.5f * b.w, b.y1);
      const P m = place(b.x, 0.5f * (b.y0 + b.y1));
      cv.halo(m.x, m.y, 1.5f * b.w * scale_, 0.62f * (q.y - p.y), c8(255, 196, 110), 0.30f * a);
      const int x0 = std::max(0, int(p.x + 1)), x1 = std::min(cv.width(), int(q.x)), y0 = std::max(0, int(p.y + 1)), y1 = std::min(cv.height(), int(q.y));
      for (int y = y0; y < y1; ++y) {
        // (the first mode: still at 0.224 of the length from each end)
        const float v = 2 * (float(y) + 0.5f - p.y) / (q.y - p.y) - 1, mode = std::min(1.0f, std::fabs(1 - v * v / 0.305f));
        for (int x = x0; x < x1; ++x) Canvas::blend(cv.px(x, y), c8(255, 214, 138), a * (0.16f + 0.62f * mode));
      }
    }
    if (kind_ == kVibraphone) {  // (the damper's felt between the rows: up against the bars, or let down)
      const Bar &a = bars_.front(), &z = bars_.back();
      quad(cv, {{a.x - 0.5f * a.w, -7}, {z.x + 0.5f * z.w, -7}, {z.x + 0.5f * z.w, 7}, {a.x - 0.5f * a.w, 7}}, mix(c8(44, 46, 52), c8(172, 60, 56), f.felt), 0, 0.92f);
    }
    drawMallets(cv, t);
  }

 private:
  enum Kind { kVibraphone, kMarimba, kXylophone, kGlockenspiel };
  struct Bar { float x, w, y0, y1; };  // (mm: its middle, its width, its far end and its near one)

  void lay() {
    const int n = part_.shape.pieces, low = part_.shape.low;
    const float l0 = kind_ == kMarimba ? 480 : kind_ == kXylophone ? 360 : kind_ == kGlockenspiel ? 230 : 381, l1 = kind_ == kMarimba ? 195 : kind_ == kXylophone ? 135 : kind_ == kGlockenspiel ? 105 : 175;
    const float w0 = kind_ == kMarimba ? 66 : kind_ == kXylophone ? 40 : kind_ == kGlockenspiel ? 33 : 57, w1 = kind_ == kXylophone ? 38 : kind_ == kMarimba ? 41 : kind_ == kGlockenspiel ? 31 : 38;
    const float gap = kind_ == kGlockenspiel ? 6 : 10;
    auto part = [&](int i) { return n > 1 ? float(i) / float(n - 1) : 0.0f; };
    auto len = [&](int i) { return l0 * std::pow(l1 / l0, part(i)); };
    auto wid = [&](int i) { return w0 * std::pow(w1 / w0, part(i)); };
    bars_.resize(size_t(n));
    float edge = 0;
    for (int i = 0; i < n; ++i)
      if (!black(low + i)) bars_[size_t(i)].x = edge + 0.5f * wid(i), edge += wid(i) + gap;
    for (int i = 0; i < n; ++i) {
      Bar& b = bars_[size_t(i)];
      b.w = wid(i);
      if (black(low + i)) b.x = i == 0 ? bars_[1].x - 0.5f * (b.w + gap) : i == n - 1 ? bars_[size_t(i - 1)].x + 0.5f * (b.w + gap) : 0.5f * (bars_[size_t(i - 1)].x + bars_[size_t(i + 1)].x), b.y0 = -9 - len(i), b.y1 = -9;
      else b.y0 = 9, b.y1 = 9 + len(i);
    }
  }

  void drawMallets(Canvas& cv, double t) const {
    const int n = ways_.count();
    const float head = kind_ == kMarimba ? 19 : kind_ == kVibraphone ? 16 : kind_ == kXylophone ? 12.5f : 9.5f, up = kind_ == kGlockenspiel ? 34 : 62;
    const Rgb wool = kind_ == kMarimba ? c8(164, 62, 58) : kind_ == kVibraphone ? c8(74, 112, 156) : kind_ == kXylophone ? c8(52, 44, 44) : c8(216, 176, 96);
    // (a hand's two mallets meet in it)
    for (int k = 0; k < n; ++k) {
      const MalletWays::Pose p = ways_.at(k, t);
      if (p.lift < 0) continue;
      const bool right = k >= n / 2;
      const int mate = n == 4 ? (k ^ 1) : k;
      const MalletWays::Pose m = ways_.at(mate, t);
      const float grip = 0.5f * (p.x + (m.lift < 0 ? p.x : m.x)) + (right ? 1.0f : -1.0f) * 0.16f * shaft_;
      const float lift = up * p.lift;
      const P tip = place(p.x, p.y - 0.45f * lift), hand = place(grip, p.y + shaft_), under = place(p.x + 0.35f * lift, p.y + 0.42f * lift);
      const float r = head * scale_ * (1 + 0.10f * p.lift);
      Veil v(cv);
      const float thick = std::max(1.1f, 3.0f * scale_);
      v.segment(P{under.x, under.y}, P{hand.x + 0.35f * lift * scale_, hand.y + 0.4f * lift * scale_}, thick + 4, [&](float d2, float u) { return std::clamp((thick + 2 - std::sqrt(d2)) / 4, 0.0f, 1.0f) * (1 - ease(1.15f * u)); });
      v.apply([&](float* q, float a) { Canvas::blend(q, c8(0, 0, 0), 0.30f * a); });
      cv.disc(under.x, under.y, r, c8(0, 0, 0), c8(0, 0, 0), 0.34f - 0.12f * p.lift, 3 + 7 * p.lift);
      v.segment(tip, hand, thick + 1, [&](float d2, float u) { return std::clamp(thick - std::sqrt(d2) + 0.5f, 0.0f, 1.0f) * (1 - ease(1.15f * u)); });
      v.apply([&](float* q, float a) { Canvas::blend(q, c8(222, 194, 148), 0.95f * a); });
      if (p.hit > 0.05f) cv.halo(tip.x, tip.y, 2.4f * r, 2.4f * r, c8(255, 214, 140), 0.55f * p.hit);
      cv.disc(tip.x, tip.y, r, mix(wool, c8(255, 250, 240), 0.32f), scale(wool, 0.72f), 1);
    }
  }

  Kind kind_;
  std::vector<Bar> bars_;
  MalletWays ways_;
  float shaft_ = 300;
};

class BellsTile : public StruckTile {
 public:
  BellsTile(StruckPart part, float x, float y, float w, float h) : StruckTile(std::move(part)) {
    // (the usual set, C4 to F5, and what the piece plays beyond it, of all the model has)
    int lo = std::max(0, 60 - part_.shape.low), hi = std::min(part_.shape.pieces - 1, 77 - part_.shape.low);
    for (const StruckFrame& f : part_.frames)
      for (const StruckTouch& q : f.touches)
        if (q.piece >= 0 && q.piece < part_.shape.pieces) lo = std::min(lo, q.piece), hi = std::max(hi, q.piece);
    while (lo > 0 && black(part_.shape.low + lo)) --lo;
    first_ = lo;
    const int n = std::max(1, hi - lo + 1), low = part_.shape.low + lo;
    tubes_.resize(size_t(n));
    float edge = 0;
    for (int i = 0; i < n; ++i)
      if (!black(low + i)) tubes_[size_t(i)].x = edge, edge += 78;
    for (int i = 0; i < n; ++i) {
      Tubes& b = tubes_[size_t(i)];
      b.sharp = black(low + i);
      if (b.sharp) b.x = i > 0 && i + 1 < n ? 0.5f * (tubes_[size_t(i - 1)].x + tubes_[size_t(i + 1)].x) : i ? tubes_[size_t(i - 1)].x + 39 : -39;
      // (a tube's pitch goes as one over its length squared)
      b.top = b.sharp ? -120 : 0, b.bottom = b.top + 1500 * std::pow(2.0f, -float(i) / 24);
    }
    right_ = edge - 78;
    fit(x, y, w, h, -110, -270, right_ + 110, 1590);
    std::vector<MalletWays::Stroke> s;
    for (const StruckFrame& f : part_.frames)
      for (const StruckTouch& q : f.touches)
        if (const int i = q.piece - first_; i >= 0 && i < n) s.push_back({f.t, tubes_[size_t(i)].x, tubes_[size_t(i)].top + 12, q.force, q.hand});
    ways_.plan(std::move(s), 220, 2);
  }

  void drawStill(Canvas& cv) const override {
    const Rgb frame = c8(66, 70, 78);
    for (float x : {-88.0f, right_ + 88}) quad(cv, {{x - 13, -190}, {x + 13, -190}, {x + 13, 1560}, {x - 13, 1560}}, frame, 0.25f);
    quad(cv, {{-100, 1535}, {right_ + 100, 1535}, {right_ + 100, 1565}, {-100, 1565}}, scale(frame, 0.9f), 0.05f);
    for (bool sharp : {true, false}) {
      const float y = sharp ? -165 : -45;
      quad(cv, {{-95, y - 12}, {right_ + 95, y - 12}, {right_ + 95, y + 12}, {-95, y + 12}}, scale(frame, sharp ? 0.85f : 1.1f), 0.08f);
      for (const Tubes& b : tubes_)
        if (b.sharp == sharp) tube(cv, b);
    }
  }

  void draw(Canvas& cv, double t) const override {
    if (part_.frames.empty()) return;
    const StruckFrame& f = part_.frames[frameAt(t)];
    for (size_t i = 0; i < tubes_.size(); ++i) {
      const float a = std::min(1.0f, 1.1f * ringOf(f, first_ + int(i)));
      if (a < 0.02f) continue;
      const Tubes& b = tubes_[i];
      Veil v(cv);
      const float r = 17 * scale_, wide = r + 34 * scale_ * a;
      v.segment(place(b.x, b.top + 14), place(b.x, b.bottom - 8), wide + 1, [&](float d2, float) {
        const float d = std::sqrt(d2);
        return d < r ? 0.72f : 0.34f * std::pow(std::max(0.0f, 1 - (d - r) / (wide - r + 0.1f)), 2.0f);
      });
      v.apply([&](float* p, float m) { Canvas::blend(p, c8(255, 214, 138), a * m); });
    }
    for (int k = 0; k < ways_.count(); ++k) {  // (the hammers: a rawhide head on a wooden handle, from the side)
      const MalletWays::Pose p = ways_.at(k, t);
      if (p.lift < 0) continue;
      const float s = k ? 1.0f : -1.0f, x = p.x + s * (26 + 95 * p.lift), y = p.y - 30 * p.lift;
      const P a = place(x + s * 32, y), b = place(x + s * 60, y - 230);
      Veil v(cv);
      const float thick = std::max(1.2f, 7 * scale_);
      v.segment(a, b, thick + 1, [&](float d2, float u) { return std::clamp(thick - std::sqrt(d2) + 0.5f, 0.0f, 1.0f) * (1 - std::clamp(1.3f * u - 0.3f, 0.0f, 1.0f)); });
      v.apply([&](float* q, float m) { Canvas::blend(q, c8(196, 152, 104), 0.95f * m); });
      if (p.hit > 0.05f) { const P h = place(p.x, p.y); cv.halo(h.x, h.y, 90 * scale_, 90 * scale_, c8(255, 214, 140), 0.6f * p.hit); }
      const float x0 = std::min(x, x + s * 74), x1 = std::max(x, x + s * 74);
      quad(cv, smoothOutline(std::vector<P>{{x0, y - 23}, {x1, y - 23}, {x1, y + 23}, {x0, y + 23}}, 4), c8(214, 186, 142), 0.2f);
    }
  }

 private:
  struct Tubes { float x = 0, top = 0, bottom = 0; bool sharp = false; };
  void tube(Canvas& cv, const Tubes& b) const {
    quad(cv, {{b.x - 1.5f, b.top - 48}, {b.x + 1.5f, b.top - 48}, {b.x + 1.5f, b.top + 40}, {b.x - 1.5f, b.top + 40}}, c8(210, 204, 190), 0);
    quad(cv, {{b.x - 8, b.top + 8}, {b.x + 30, b.top + 8}, {b.x + 30, b.bottom + 14}, {b.x - 8, b.bottom + 14}}, c8(0, 0, 0), 0, 0.22f);
    const Rgb brass = b.sharp ? c8(168, 132, 74) : c8(206, 166, 96);
    quad(cv, {{b.x - 17, b.top}, {b.x + 17, b.top}, {b.x + 17, b.bottom}, {b.x - 17, b.bottom}}, brass, 0.55f);
    quad(cv, {{b.x - 19, b.top - 3}, {b.x + 19, b.top - 3}, {b.x + 19, b.top + 24}, {b.x - 19, b.top + 24}}, scale(brass, 1.12f), 0.6f);
  }
  std::vector<Tubes> tubes_;
  MalletWays ways_;
  float right_ = 0;
  int first_ = 0;  // (the lowest tube drawn)
};

}  // namespace

std::unique_ptr<StruckTile> makeBarsTile(StruckPart part, float x, float y, float w, float h) {
  if (part.shape.name == "tubular-bells") return std::make_unique<BellsTile>(std::move(part), x, y, w, h);
  return std::make_unique<BarsTile>(std::move(part), x, y, w, h);
}

}  // namespace pajupilli
