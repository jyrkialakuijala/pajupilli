// The church bells, the handbells and the steel pan (src/heldtile.h).
#include <algorithm>
#include <cmath>
#include <map>

#include "heldtile.h"
#include "strucktile.h"

namespace pajupilli {

using namespace video;

namespace {

constexpr float kPi = float(M_PI);
// A bell's side from its crown (0) to its mouth (1): its radius of the mouth's.
const std::vector<Stage::Turned> kBell = {{0, 0.12f}, {0.015f, 0.34f}, {0.05f, 0.46f}, {0.12f, 0.53f}, {0.30f, 0.57f}, {0.52f, 0.63f}, {0.70f, 0.72f}, {0.84f, 0.84f}, {0.94f, 0.96f}, {1, 1}};

// HeldFrame::v, ten numbers a bell: its key, church (1) or hand (0), its mouth from its rest (m) and its way, the time since its stroke
// (s; < 0: none), how hard.
constexpr size_t kEach = 10;

class BellsTile : public HeldTile {
 public:
  BellsTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)), church_(part_.name == "church-bells"), stage_(church_ ? 5.0f : 10.0f, church_ ? 30000.0f : 5000.0f) {
    // (the bells that ring in the piece, the low ones at the left)
    std::map<size_t, int> low;
    for (const HeldFrame& f : part_.frames)
      for (size_t j = 0; (j + 1) * kEach <= f.v.size(); ++j)
        if (f.v[j * kEach + 8] >= 0) {
          const int k = int(f.v[j * kEach]);
          auto [it, fresh] = low.insert({j, k});
          if (!fresh) it->second = std::min(it->second, k);
        }
    for (const auto& [j, k] : low) bell_.push_back({j, k, wide(k), 0, 0});
    std::stable_sort(bell_.begin(), bell_.end(), [](const Bell& a, const Bell& b) { return a.key < b.key; });
    // (in one row, or two over each other)
    const size_t n = bell_.size(), rows = n > (church_ ? 5u : 6u) ? 2 : 1, first = (n + rows - 1) / rows;
    float most = 0, right = 0;
    for (const Bell& b : bell_) most = std::max(most, b.w);
    const float tall = church_ ? 1.35f * most : 560;
    rows_ = int(rows);
    for (size_t r = 0; r < rows; ++r) {
      const size_t i0 = r ? first : 0, i1 = r ? n : std::min(first, n);
      float at = 0;
      for (size_t i = i0; i < i1; ++i) { const float half = church_ ? 0.60f * bell_[i].w : 128; at += half, bell_[i].x = at, bell_[i].z = -float(r) * tall, at += half; }
      for (size_t i = i0; i < i1; ++i) bell_[i].x -= 0.5f * at;
      right = std::max(right, 0.5f * at), span_[r] = 0.5f * at;
    }
    tall_ = tall;
    if (church_) stage_.fit(x, y, w, h, -right - 0.12f * most, -float(rows - 1) * tall - 1.0f * most, right + 0.12f * most, 0.24f * most);
    else stage_.fit(x, y, w, h, -right, -float(rows - 1) * tall - 280, right, 400);
    most_ = most;
  }

  void drawStill(Canvas& cv) const override {
    if (!church_) return;
    const Rgb oak = c8(94, 66, 46);
    for (int r = 0; r < rows_; ++r) {  // (the frame's beams, before and behind)
      const float z = -float(r) * tall_, e = span_[r] + 0.06f * most_;
      stage_.rod(cv, {-e, -0.3f * most_, z + 0.05f * most_}, {e, -0.3f * most_, z + 0.05f * most_}, 0.045f * most_, 0.045f * most_, video::scale(oak, 0.7f), 0.05f);
    }
    for (float s : {-1.0f, 1.0f}) {
      const float e = std::max(span_[0], span_[1]) + 0.06f * most_;
      stage_.rod(cv, {s * e, 0, 0.16f * most_}, {s * e, 0, -float(rows_ - 1) * tall_ - 0.95f * most_}, 0.05f * most_, 0.05f * most_, oak, 0.10f);
    }
  }

  void draw(Canvas& cv, double t) const override {
    if (part_.frames.empty()) return;
    const size_t i = frameAt(t);
    const HeldFrame& f = part_.frames[i];
    for (const Bell& b : bell_) {
      const size_t k = b.seat * kEach;
      if (k + kEach > f.v.size()) continue;
      auto v = [&](size_t q) { return value(t, k + q); };
      const V3 at{b.x + 1000 * v(2), 1000 * v(3), b.z + 1000 * v(4)}, m = unit({v(5), v(6), v(7)});
      const float since = f.v[k + 8] < 0 ? 1e6f : std::max(0.0f, f.v[k + 8] - float(f.t - t)), force = f.v[k + 9];
      if (church_) swinging(cv, b, m, since, force);
      else inHand(cv, b, at, m, since, force);
    }
  }

 private:
  struct Bell { size_t seat; int key; float w, x, z; };
  float wide(int key) const { return church_ ? 1000 * std::clamp(1.5f * std::exp2(float(60 - key) / 12), 0.2f, 3.0f) : 118 * std::exp2(std::clamp(float(84 - key) / 26, -1.0f, 1.2f)); }

  void swinging(Canvas& cv, const Bell& b, V3 m, float since, float force) const {
    const float H = 0.72f * b.w, R = 0.5f * b.w, glow = force * std::exp(-since / 1.5f), lit = force * std::exp(-since / 0.18f);
    const V3 pin{b.x, 0, b.z};
    const Rgb oak = c8(120, 82, 54), bronze = mix(c8(148, 112, 66), c8(255, 214, 140), std::min(0.6f, 0.45f * glow + 0.3f * lit)), dark = c8(40, 28, 22);
    // (the headstock on its axle, turning with the bell)
    const V3 axle = std::fabs(m.x) < 0.98f ? unit(cross(m, cross({1, 0, 0}, m))) : V3{0, 1, 0};
    stage_.rod(cv, pin - 0.56f * b.w * V3{1, 0, 0}, pin + 0.56f * b.w * V3{1, 0, 0}, 0.018f * b.w, 0.018f * b.w, c8(120, 124, 130), 0.4f);
    stage_.rod(cv, pin - 0.36f * b.w * axle - 0.06f * b.w * m, pin + 0.36f * b.w * axle - 0.06f * b.w * m, 0.075f * b.w, 0.075f * b.w, oak, 0.15f);
    std::vector<Stage::Turned> p;
    for (const Stage::Turned& q : kBell) p.push_back({0.035f * b.w + q.h * H, q.r * R});
    stage_.lathe(cv, pin, m, p, [&](float u) {
      const bool band = (u > 0.15f && u < 0.17f) || (u > 0.20f && u < 0.215f) || (u > 0.76f && u < 0.78f) || (u > 0.80f && u < 0.812f);
      return video::scale(bronze, band ? 1.22f : u > 0.93f ? 1.06f : 1.0f);
    }, 0.42f, &dark);
    // (the clapper: against the side it struck, seen when the mouth looks at the hall)
    if (stage_.near(m) > 0.12f) {
      const V3 e = unit(cross(m, cross(V3{0, 0, -1}, m)));  // (down within the mouth)
      const float off = 0.72f * R * (1 - 0.35f * ease(since / 0.5f));
      stage_.rod(cv, pin + 0.25f * H * m, pin + 0.97f * H * m + off * e, 0.018f * b.w, 0.022f * b.w, c8(74, 66, 62), 0.2f);
      stage_.ball(cv, pin + 0.97f * H * m + off * e, 0.075f * b.w, c8(104, 94, 88), 0.4f);
    }
    stage_.flash(cv, pin + 0.95f * H * m, 0.85f * b.w, 0.55f * lit);
    stage_.flash(cv, pin + 0.55f * H * m, 0.75f * b.w, 0.16f * glow);
  }

  void inHand(Canvas& cv, const Bell& b, V3 at, V3 m, float since, float force) const {
    const float w = b.w, H = 0.86f * w, R = 0.5f * w, glow = force * std::exp(-since / 0.9f), lit = force * std::exp(-since / 0.12f);
    const V3 crown = at - H * m;
    const Rgb dark = c8(46, 34, 26), brass = mix(c8(222, 182, 96), c8(255, 236, 184), std::min(0.7f, 0.5f * glow + 0.3f * lit));
    // (its strap of leather, a loop round the hand)
    const V3 back = crown - 108 * m, side = std::fabs(m.x) < 0.9f ? unit(cross(m, cross({1, 0, 0}, m))) : V3{0, 1, 0};
    for (float s : {-1.0f, 1.0f}) stage_.rod(cv, crown + s * 5 * side, back + s * 16 * side, 5, 6, c8(66, 40, 32), 0.15f);
    stage_.rod(cv, back - 16 * side, back + 16 * side, 6, 6, c8(66, 40, 32), 0.15f);
    std::vector<Stage::Turned> p;
    for (const Stage::Turned& q : kBell) p.push_back({q.h * H, q.r * R});
    stage_.lathe(cv, crown, m, p, [&](float) { return brass; }, 0.75f, &dark);
    if (stage_.near(m) > 0.12f) stage_.ball(cv, crown + 0.9f * H * m + 0.5f * R * unit(cross(m, cross(V3{0, 0, -1}, m))), 0.09f * w, c8(120, 108, 100), 0.4f);
    for (int k = 0; k < 3; ++k) {
      const V3 q = back + (22 + 21.0f * float(k)) * m;
      fingerOn(cv, stage_.at(q + 17 * side + V3{0, 10, 0}), stage_.at(q - 70 * side - V3{0, 0, 20}), 9.5f * stage_.scale(), 0.95f, 0.5f);
    }
    stage_.flash(cv, at, 1.3f * w, 0.7f * lit);
    stage_.flash(cv, at - 0.5f * H * m, 0.9f * w, 0.25f * glow);
  }

  bool church_;
  Stage stage_;
  std::vector<Bell> bell_;
  int rows_ = 1;
  float most_ = 0, tall_ = 0, span_[2] = {0, 0};
};

// The tenor pan from above: the low notes round its rim, the higher ones within, each a hammered oval lit as it sounds.
class PanTile : public HeldTile {
 public:
  PanTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)), stage_(52.0f, 3500.0f) {
    stage_.fit(x, y, w, h, -345, -300, 345, 330);
    std::vector<MalletWays::Stroke> s;
    for (const HeldNote& n : part_.notes) {
      const V3 p = spot(n.key);
      s.push_back({n.t, p.x, p.y, n.force, -1});
    }
    ways_.plan(std::move(s), 150, 2);
  }
  void drawStill(Canvas& cv) const override {
    stage_.shadow(cv, {0, 0, -250}, 250, 200, 0.4f);
    for (float s : {-1.0f, 1.0f}) stage_.rod(cv, {s * 325, 0, -290}, {s * 325, 0, 100}, 9, 9, c8(120, 124, 132));
  }
  void draw(Canvas& cv, double t) const override {
    const Carried at(poseAt(t));
    for (float s : {-1.0f, 1.0f}) stage_.rod(cv, {s * 325, 0, 96}, at({s * 290, 0, 0}), 2, 2, c8(226, 220, 206), 0);  // (its cords)
    const V3 up = at.way({0, 0, 1}), c = at({0, 0, 0});
    const Rgb chrome = c8(186, 192, 202);
    stage_.lathe(cv, at({0, 0, -150}), up, {{0, 288}, {146, 288}, {150, 292}}, [&](float u) { return video::scale(chrome, 0.60f + 0.32f * u); }, 0.5f);
    stage_.disc(cv, c, up, 292, [&](int x, int y, float cover, float a, float b) {  // (the bowl: lit at its far side)
      const float q = std::hypot(a, b);
      Canvas::blend(cv.px(x, y), q > 0.965f ? video::scale(chrome, 1.12f) : video::scale(chrome, 0.70f + 0.20f * q * q + 0.17f * (0.5f * a + b) * q), cover);
    });
    for (int k = 60; k <= 88; ++k) {
      const V3 p = at(spot(k));
      float ring = 0;
      for (auto it = std::upper_bound(part_.notes.begin(), part_.notes.end(), t, [](double v, const HeldNote& n) { return v < n.t; }); it != part_.notes.begin() && t - (it - 1)->t < 3; --it)
        if (folded((it - 1)->key) == k) ring = std::max(ring, (it - 1)->force * std::exp(-float(t - (it - 1)->t) / 0.55f));
      const float r = 50 - 1.05f * float(k - 60);
      stage_.disc(cv, p, up, r, [&](int x, int y, float cover, float a, float b) {
        const float q = std::hypot(a, b), edge = std::exp(-26 * (q - 0.9f) * (q - 0.9f));
        Rgb g = video::scale(chrome, 0.98f - 0.26f * edge - 0.13f * (0.5f * a + b));
        g = mix(g, c8(255, 208, 120), std::min(0.95f, 1.2f * ring * (1 - 0.35f * q)));
        Canvas::blend(cv.px(x, y), g, cover);
      });
      stage_.flash(cv, p, 1.5f * r, 0.35f * ring);
    }
    for (int k = 0; k < ways_.count(); ++k) {
      const MalletWays::Pose p = ways_.at(k, t);
      if (p.lift < 0) continue;
      const V3 on = at({p.x, p.y, bowl(p.x, p.y)}) + V3{0, 0, 8 + 75 * p.lift}, hand = on + V3{k ? 80.0f : -80.0f, -150, 130};
      stage_.rod(cv, hand, on, 5.5f, 5, c8(222, 192, 146));
      stage_.ball(cv, on, 11, c8(58, 60, 66), 0.4f);
    }
  }

 private:
  static int folded(int k) { while (k < 60) k += 12; while (k > 88) k -= 12; return k; }
  static float bowl(float x, float y) { const float q = std::hypot(x, y) / 288; return -92 * std::max(0.0f, 1 - q * q); }
  // (round the circle of fifths as on a tenor pan, C nearest the player, who stands behind it)
  static V3 spot(int key) {
    const int k = folded(key), row = (k - 60) / 12, pc = (k - 60) % 12;
    const float th = -kPi / 2 + 2 * kPi * float((pc * 7) % 12) / 12, r = row == 0 ? 232 : row == 1 ? 142 : 62;
    const float x = r * std::cos(th), y = r * std::sin(th);
    return {x, y, bowl(x, y)};
  }
  Stage stage_;
  MalletWays ways_;
};

}  // namespace

std::unique_ptr<HeldTile> makeBellTile(HeldPart part, float x, float y, float w, float h) {
  if (part.name == "steel-drums") return std::make_unique<PanTile>(std::move(part), x, y, w, h);
  return std::make_unique<BellsTile>(std::move(part), x, y, w, h);
}

}  // namespace pajupilli
