// The koto, the hammered dulcimer, the kalimba and the mbira (src/heldtile.h), from above, as their players see them.
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

#include "heldtile.h"
#include "kotoplan.h"
#include "strucktile.h"

namespace pajupilli {

using namespace video;

namespace {

constexpr float kPi = float(M_PI);

void panel(const Stage& st, Canvas& cv, const std::vector<V3>& p, Rgb c, float gloss, float grain = 0, int smooth = 0) {
  std::vector<Dot> o;
  for (V3 q : p) o.push_back(st.at(q));
  if (smooth) o = smoothOutline(o, smooth);
  float y0 = 1e9f, y1 = -1e9f;
  for (const Dot& d : o) y0 = std::min(y0, d.y), y1 = std::max(y1, d.y);
  fillOutline(cv, o, 1.2f, [&](int x, int y, float cover, float d) {
    const float a = 2 * (float(y) + 0.5f - y0) / std::max(1.0f, y1 - y0) - 1, mm = (float(y) - y0) / st.scale();
    const float lit = (1.06f - 0.10f * (a + 1)) * (1 + grain * (std::sin(1.1f * mm + 0.8f * std::sin(0.13f * mm + 0.006f * float(x))) + 0.6f * std::sin(0.37f * mm))) * (1 - 0.18f * std::exp(-std::max(0.0f, d) / (5 * st.scale() + 0.5f)));
    Canvas::blend(cv.px(x, y), mix(video::scale(c, lit), c8(255, 246, 230), gloss * std::exp(-7 * (a + 0.5f) * (a + 0.5f))), cover);
  });
}

// A string from a to b, and the light of its swing (mm).
void string(const Stage& st, Canvas& cv, V3 a, V3 b, float thick, float swing, Rgb c, float light) {
  const Dot p = st.at(a), q = st.at(b);
  const float r = std::max(0.55f, thick * st.scale()), w = swing * st.scale();
  Veil v(cv);
  v.segment(p, q, r + 1, [&](float d2, float) { return std::clamp(r - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
  v.apply([&](float* x, float m) { Canvas::blend(x, c, 0.88f * m); });
  if (w < 0.25f) return;
  constexpr int kN = 14;
  for (int i = 0; i < kN; ++i) {
    const float u0 = float(i) / kN, u1 = float(i + 1) / kN, r0 = r + w * std::sin(kPi * u0), r1 = r + w * std::sin(kPi * u1);
    v.segment(Dot{lerp(p.x, q.x, u0), lerp(p.y, q.y, u0)}, Dot{lerp(p.x, q.x, u1), lerp(p.y, q.y, u1)}, std::max(r0, r1) + 1, [&](float d2, float u) { return std::clamp(lerp(r0, r1, u) - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
  }
  v.apply([&](float* x, float m) { Canvas::blend(x, c8(255, 206, 122), light * m); });
}

class KotoTile : public HeldTile {
 public:
  KotoTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)), stage_(90.0f, 1e6f) {
    stage_.fit(x, y, w, h, -935, -235, 935, 190);
    std::vector<float> all;
    float was = 0;
    for (const HeldFrame& f : part_.frames) {
      if (f.v.size() < 42) continue;
      for (int s = 0; s < 13; ++s)
        if (f.v[size_t(3 * s + 1)] > 1e-9f) all.push_back(f.v[size_t(3 * s + 1)]);
      if (f.v[39] != was) was = f.v[39], strokes_.push_back({f.t, int(f.v[40]), int(f.v[41])});
    }
    if (!all.empty()) {
      const auto at = all.begin() + long((all.size() - 1) * 97 / 100);
      std::nth_element(all.begin(), at, all.end());
      peak_ = std::max(1e-9f, *at);
    }
  }
  void drawStill(Canvas& cv) const override {
    // (its long body of paulownia, burnt brown, arched; the right end by the player's right hand)
    std::vector<V3> o = {{-905, -108, 0}, {905, -122, 0}, {915, 0, 0}, {905, 122, 0}, {-905, 108, 0}, {-918, 0, 0}};
    std::vector<V3> low;
    for (V3 p : o) low.push_back(p + V3{10, 16, 0});
    std::vector<Dot> sh;
    for (V3 p : low) sh.push_back(stage_.at(p));
    fillOutline(cv, sh, 22, [&](int x, int y, float cover, float) { Canvas::blend(cv.px(x, y), c8(0, 0, 0), 0.34f * cover); });
    panel(stage_, cv, o, c8(168, 112, 64), 0.10f, 0.045f);
    for (float x : {kFixed + 22, -835.0f}) panel(stage_, cv, {{x - 34, -112, 0}, {x + 74, -114, 0}, {x + 74, 114, 0}, {x - 34, 112, 0}}, c8(84, 38, 32), 0.14f);
    panel(stage_, cv, {{kFixed - 4, -112, 0}, {kFixed + 4, -112, 0}, {kFixed + 4, 112, 0}, {kFixed - 4, 112, 0}}, c8(236, 228, 208), 0.1f);
    panel(stage_, cv, {{-800, -104, 0}, {-793, -104, 0}, {-793, 104, 0}, {-800, 104, 0}}, c8(236, 228, 208), 0.1f);
  }
  void draw(Canvas& cv, double t) const override {
    if (part_.frames.empty() || part_.frames[frameAt(t)].v.size() < 42) return;
    float bridge[13], ringing[13];
    const auto from = std::lower_bound(strokes_.begin(), strokes_.end(), t - 0.6, [](const Stroke& s, double v) { return s.t < v; });
    for (int s = 0; s < 13; ++s) {
      const float y = at(s);
      // (its ji where its open pitch puts it: 147 N, 1.2 g/m)
      const float hz = 440 * std::exp2((value(t, size_t(3 * s + 2)) - 69) / 12), len = 1000 * std::sqrt(147 / 1.2e-3f) / (2 * hz);
      bridge[s] = std::max(-770.0f, kFixed - len);
      ringing[s] = std::pow(std::clamp(value(t, size_t(3 * s + 1)) / peak_, 0.0f, 1.3f), 0.6f);
      const float press = value(t, size_t(3 * s));
      const Rgb silk = c8(246, 238, 216);
      string(stage_, cv, {-797, y, 0}, {bridge[s], y, 0}, 0.8f, 0, video::scale(silk, 0.8f), 0);
      string(stage_, cv, {bridge[s], y, 0}, {kFixed, y, 0}, 0.9f, 7.0f * ringing[s], silk, std::min(0.85f, 0.9f * ringing[s]));
      // (the ji: an ivory foot astride)
      const Dot p = stage_.at({bridge[s], y, 0});
      const float r = stage_.scale();
      fillOutline(cv, std::vector<Dot>{{p.x - 5 * r, p.y + 11 * r}, {p.x - 1.5f * r, p.y - 8 * r}, {p.x + 1.5f * r, p.y - 8 * r}, {p.x + 5 * r, p.y + 11 * r}}, 1.2f, [&](int x, int yy, float cover, float) { Canvas::blend(cv.px(x, yy), mix(c8(238, 230, 210), c8(255, 214, 140), 0.5f * std::min(1.0f, ringing[s])), cover); });
      if (press > 0.05f) {  // (the left hand pressing the string beyond the ji)
        const float k = std::min(1.0f, press);
        for (int f = 0; f < 2; ++f) fingerOn(cv, stage_.at({bridge[s] - 78 - 24.0f * float(f), y - 6 + 6 * k, 0}), stage_.at({bridge[s] - 118 - 26.0f * float(f), y + 118, 0}), 9.5f * stage_.scale(), k, k);
      }
    }
    // The right hand: thumb, index and middle with their ivory tsume, each where it plucks next.
    for (auto it = from; it != strokes_.end() && it->t < t + 0.14; ++it) {
      const float since = float(t - it->t), there = since < 0 ? ease(1 + since / 0.14f) : 1 - ease((since - 0.12f) / 0.3f);
      if (there < 0.02f) continue;
      const bool left = it->finger == kKotoLeft, thumb = it->finger == kKotoThumb;
      const float x = kFixed - (thumb ? 44.0f : it->finger == kKotoIndex ? 34.0f : left ? 110.0f : 24.0f), go = since > 0 ? 11 * ease(since / 0.05f) : 0;
      const V3 tip{x, at(it->string) + (thumb ? -go : go), 0}, base = tip + V3{left ? -60.0f : thumb ? -46.0f : 52.0f, 128, 0};
      const float lit = since >= 0 ? std::exp(-since / 0.13f) : 0;
      stage_.flash(cv, tip, 30, 0.6f * lit);
      const V3 way = unit(base - tip);
      fingerOn(cv, stage_.at(tip + (left ? 0.0f : 16.0f) * way), stage_.at(base), 9.5f * stage_.scale(), there, 0.5f + 0.5f * lit);
      if (!left) stage_.rod(cv, tip, tip + 24 * way, 5.5f, 8.5f, c8(250, 244, 228), 0.3f, there);
    }
  }

 private:
  static constexpr float kFixed = 780;
  struct Stroke { double t; int string, finger; };
  static float at(int s) { return -96 + 16.0f * float(s); }  // (the first, the lowest, farthest from the player)
  Stage stage_;
  std::vector<Stroke> strokes_;
  float peak_ = 1;
};

class DulcimerTile : public HeldTile {
 public:
  DulcimerTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)), stage_(90.0f, 1e6f) {
    stage_.fit(x, y, w, h, -560, -285, 560, 400);
    std::vector<MalletWays::Stroke> s;
    for (const HeldNote& n : part_.notes) {
      const Course c = course(n.key);
      s.push_back({n.t, c.strike, c.y, n.force, -1});
    }
    ways_.plan(std::move(s), 260, 2);
  }
  void drawStill(Canvas& cv) const override {
    // (a trapezoid, its long side to the player)
    std::vector<V3> o = {{-330, -225, 0}, {330, -225, 0}, {520, 225, 0}, {-520, 225, 0}};
    std::vector<Dot> sh;
    for (V3 p : o) sh.push_back(stage_.at(p + V3{9, 14, 0}));
    fillOutline(cv, sh, 22, [&](int x, int y, float cover, float) { Canvas::blend(cv.px(x, y), c8(0, 0, 0), 0.34f * cover); });
    panel(stage_, cv, o, c8(112, 58, 36), 0.10f, 0.02f);
    panel(stage_, cv, {{-286, -212, 0}, {286, -212, 0}, {466, 212, 0}, {-466, 212, 0}}, c8(206, 152, 92), 0.10f, 0.04f);
    for (float x : {-170.0f, 170.0f}) {  // (its two roses)
      const Dot p = stage_.at({x * 0.55f, 60, 0});
      const float r = stage_.scale();
      cv.disc(p.x, p.y, 42 * r, c8(96, 54, 34), c8(80, 44, 28), 1);
      cv.disc(p.x, p.y, 37 * r, c8(34, 22, 18), c8(48, 32, 24), 1);
      for (int i = 0; i < 6; ++i) cv.disc(p.x + 20 * r * std::cos(kPi * float(i) / 3), p.y + 20 * r * std::sin(kPi * float(i) / 3), 8.5f * r, c8(150, 100, 60), c8(128, 82, 48), 0.8f);
    }
    for (float s : {-1.0f, 1.0f}) {
      const float top = s < 0 ? -64.0f : 128.0f, foot = s < 0 ? -112.0f : 196.0f;
      panel(stage_, cv, {{top - 6, -205, 0}, {top + 6, -205, 0}, {foot + 7, 205, 0}, {foot - 7, 205, 0}}, c8(64, 40, 32), 0.15f);
    }
  }
  void draw(Canvas& cv, double t) const override {
    float ring[kHi - kLo + 1] = {};
    for (auto it = std::upper_bound(part_.notes.begin(), part_.notes.end(), t, [](double v, const HeldNote& n) { return v < n.t; }); it != part_.notes.begin() && t - (it - 1)->t < 5; --it) {
      const HeldNote& n = *(it - 1);
      float& r = ring[std::clamp(folded(n.key), kLo, kHi) - kLo];
      r = std::max(r, n.force * std::exp(-float(t - n.t) / (2.2f * std::exp2(-float(folded(n.key) - 55) / 22))));
    }
    for (int k = kLo; k <= kHi; ++k) {
      const Course c = course(k);
      const float r = ring[k - kLo], edge = 298 + 168 * (c.y + 205) / 410;
      for (float d : {-1.9f, 1.9f}) string(stage_, cv, {-edge, c.y + d + (c.bass ? 4.0f : 0.0f), 0}, {edge, c.y + d, 0}, 0.5f, 0, c.bass ? c8(222, 184, 120) : c8(228, 226, 220), 0);
      if (r > 0.02f) string(stage_, cv, {c.bass ? c.bridge : -edge, c.y, 0}, {c.bass ? edge : c.bridge, c.y, 0}, 1.6f, 4.5f * r, c8(255, 220, 150), std::min(0.9f, r));
    }
    for (int k = 0; k < ways_.count(); ++k) {  // (the hammers, thin and springy, their heads curved up)
      const MalletWays::Pose p = ways_.at(k, t);
      if (p.lift < 0) continue;
      const float s = k ? 1.0f : -1.0f;
      const V3 tip{p.x, p.y - 26 * p.lift, 0}, hand{p.x + s * (62 + 20 * p.lift), p.y + 190, 0};
      const Dot a = stage_.at(tip + V3{7, 12 + 22 * p.lift, 0}), b = stage_.at(hand + V3{10, 16, 0});
      Veil v(cv);
      v.segment(a, b, 6, [&](float d2, float u) { return std::exp(-d2 / 6) * (1 - ease(u)); });
      v.apply([&](float* q, float m) { Canvas::blend(q, c8(0, 0, 0), 0.3f * m); });
      if (p.hit > 0.03f) stage_.flash(cv, tip, 42, 0.7f * p.hit);
      stage_.rod(cv, tip, hand, 4.2f, 3.4f, c8(236, 212, 170), 0.3f);
      stage_.rod(cv, tip + V3{0, -9, 0}, tip + V3{s * 3, 14, 0}, 7.5f, 5, c8(196, 142, 88), 0.3f);
      fingerOn(cv, stage_.at(hand + V3{-s * 5, -14, 0}), stage_.at(hand + V3{s * 28, 46, 0}), 11 * stage_.scale(), 0.95f, 0.5f);
    }
  }

 private:
  static constexpr int kLo = 43, kHi = 93, kSplit = 62;
  struct Course { float y, strike, bridge; bool bass; };
  static int folded(int k) { while (k < kLo) k += 12; while (k > kHi) k -= 12; return k; }
  static Course course(int key) {
    const int k = folded(key);
    const bool bass = k < kSplit;  // (the low ones over the right bridge, the high ones over the left; the low notes nearest)
    const float u = bass ? float(k - kLo) / float(kSplit - 1 - kLo) : float(k - kSplit) / float(kHi - kSplit), y = 198 - 396 * u;
    const float v = (y + 205) / 410, bridge = bass ? lerp(128, 196, v) : lerp(-64, -112, v);
    return {y, bridge + (bass ? 62.0f : -58.0f), bridge, bass};
  }
  Stage stage_;
  MalletWays ways_;
};

// The thumb pianos: the longest tine in the middle, the higher ones to the left and the right by turns.
class ThumbTile : public HeldTile {
 public:
  ThumbTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)), mbira_(part_.name == "mbira"), stage_(62.0f, 1500.0f) {
    stage_.fit(x, y, w, h, mbira_ ? -205 : -145, mbira_ ? -190 : -165, mbira_ ? 205 : 145, mbira_ ? 180 : 130);
    std::set<int> keys;
    for (const HeldNote& n : part_.notes) keys.insert(folded(n.key));
    for (int k : {60, 62, 64, 65, 67, 69, 71, 72, 74, 76, 77, 79, 81, 83, 84, 86, 88}) keys.insert(k);
    const int n = int(keys.size());
    int i = 0;
    gap_ = std::min(12.5f, 196.0f / float(n));
    for (int k : keys) {
      const int side = i & 1 ? 1 : -1, step = (i + 1) / 2;
      at_[k] = {float(side * step) * gap_ + (n & 1 ? 0.0f : -0.5f * gap_), 122 * std::exp2(-float(k - *keys.begin()) / 34), i};
      ++i;
    }
    half_ = 0.5f * float(n) * gap_ + 14;
  }
  void drawStill(Canvas& cv) const override { stage_.shadow(cv, {8, 20, -70}, 120, 130, 0.35f); }
  void draw(Canvas& cv, double t) const override {
    const Carried at(poseAt(t));
    if (mbira_) {  // (its gourd round it)
      const V3 up = at.way({0, 0, 1});
      const Rgb dark = c8(70, 44, 26);
      stage_.lathe(cv, at({0, 0, -150}), up, {{0, 60}, {30, 130}, {80, 178}, {130, 186}}, [&](float) { return c8(196, 146, 78); }, 0.3f, &dark);
      for (int i = 0; i < 18; ++i) { const float th = 2 * kPi * float(i) / 18; stage_.ball(cv, at({183 * std::cos(th), 183 * std::sin(th), -18}), 9, c8(226, 206, 170), 0.5f); }
    }
    const Rgb wood = c8(178, 112, 60), steel = c8(208, 210, 216);
    auto board = [&](float grow, float z) {
      std::vector<V3> o;
      for (int i = 0; i < 64; ++i) {  // (a rectangle with round corners, a little narrower at its foot)
        const float th = 2 * kPi * float(i) / 64, c = std::cos(th), s = std::sin(th), q = std::pow(std::pow(std::fabs(c), 7.0f) + std::pow(std::fabs(s), 7.0f), -1 / 7.0f);
        o.push_back(at({c * q * half_ * (1 - 0.05f * s * q) * grow, (6 + 98 * s * q) * grow, z}));
      }
      return o;
    };
    panel(stage_, cv, board(1.0f, -26), video::scale(wood, 0.55f), 0);
    panel(stage_, cv, board(1.0f, 0), wood, 0.16f, 0.035f);
    const Dot hole = stage_.at(at({0, 72, 1}));
    if (!mbira_) cv.disc(hole.x, hole.y, 15 * stage_.scale(), c8(28, 18, 14), c8(44, 28, 20), 1);
    stage_.rod(cv, at({-half_ + 10, -52, 6}), at({half_ - 10, -52, 6}), 4, 4, steel, 0.5f);
    stage_.rod(cv, at({-half_ + 10, -30, 5}), at({half_ - 10, -30, 5}), 3, 3, c8(120, 78, 46), 0.2f);
    std::map<int, float> ring;
    for (auto it = std::upper_bound(part_.notes.begin(), part_.notes.end(), t, [](double v, const HeldNote& n) { return v < n.t; }); it != part_.notes.begin() && t - (it - 1)->t < 4; --it) {
      float& r = ring[folded((it - 1)->key)];
      r = std::max(r, (it - 1)->force * std::exp(-float(t - (it - 1)->t) / 0.8f));
    }
    for (const auto& [k, p] : at_) {
      const auto it = ring.find(k);
      const float r = it == ring.end() ? 0.0f : it->second;
      const V3 a = at({p.x, -70, 5}), b = at({p.x, -52 + p.len, 13});
      stage_.rod(cv, at({p.x + 2, -50, 1}), at({p.x + 3, -50 + p.len, 1}), 0.30f * gap_, 0.32f * gap_, c8(60, 34, 22), 0, 0.5f);
      if (r > 0.02f) stage_.rod(cv, at({p.x, -30, 8}), b, 0.32f * gap_, (0.36f + 0.55f * r) * gap_, c8(255, 206, 122), 0, 0.5f * r);
      stage_.rod(cv, a, b, 0.30f * gap_, 0.38f * gap_, mix(steel, c8(255, 214, 140), 0.85f * std::min(1.0f, r)), 0.6f);
      stage_.flash(cv, b, 13, 0.5f * r);
    }
    // The thumbs, each on its own side, going to its next tine.
    for (int s = 0; s < 2; ++s) {
      const Tine* was = nullptr;
      const Tine* next = nullptr;
      float since = 1e6f, until = 1e6f;
      const auto now = std::upper_bound(part_.notes.begin(), part_.notes.end(), t, [](double v, const HeldNote& n) { return v < n.t; });
      auto mine = [&](int key) -> const Tine* { const auto i = at_.find(folded(key)); return i != at_.end() && ((i->second.x > 0) == (s == 1)) ? &i->second : nullptr; };
      for (auto it = now; it != part_.notes.begin() && t - (it - 1)->t < 6; --it)
        if (const Tine* q = mine((it - 1)->key)) { was = q, since = float(t - (it - 1)->t); break; }
      for (auto it = now; it != part_.notes.end() && it->t - t < 1; ++it)
        if (const Tine* q = mine(it->key)) { next = q, until = float(it->t - t); break; }
      const float side = s ? 1.0f : -1.0f;
      const Tine rest{side * 0.5f * half_, 80, 0};
      const Tine& a = was ? *was : rest;
      const float u = next ? ease(1 - (until - 0.02f) / 0.16f) : 0, x = lerp(a.x, next ? next->x : a.x, u), y = -52 + lerp(a.len, next ? next->len : a.len, u);
      const float up = std::min(ease(since / 0.08f), ease(until / 0.05f));
      fingerOn(cv, stage_.at(at({x, y - 3 + 12 * up, 14 + 16 * up})), stage_.at(at({x + side * 66, y + 92, 20})), 10.5f * stage_.scale(), 1, 0.4f + 0.6f * std::exp(-since / 0.12f));
    }
  }

 private:
  struct Tine { float x, len; int order; };
  static int folded(int k) { while (k < 48) k += 12; while (k > 88) k -= 12; return k; }
  bool mbira_;
  Stage stage_;
  std::map<int, Tine> at_;
  float gap_ = 12, half_ = 100;
};

}  // namespace

std::unique_ptr<HeldTile> makeZitherTile(HeldPart part, float x, float y, float w, float h) {
  if (part.name == "koto") return std::make_unique<KotoTile>(std::move(part), x, y, w, h);
  if (part.name == "dulcimer") return std::make_unique<DulcimerTile>(std::move(part), x, y, w, h);
  return std::make_unique<ThumbTile>(std::move(part), x, y, w, h);
}

}  // namespace pajupilli
