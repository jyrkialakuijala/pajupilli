// The blown instruments that are no single bore with keys (src/heldtile.h): the bagpipe, the pan flute, the ocarina, the blown bottles.
// HeldFrame::v: 1 while it blows, the breath's or the bag's pressure (Pa), the aim down and to a side, each hole's opening.
#include <algorithm>
#include <cmath>
#include <set>

#include "heldtile.h"

namespace pajupilli {

using namespace video;

namespace {

constexpr float kPi = float(M_PI);
const Rgb kAir = c8(255, 206, 122);

class Blown : public HeldTile {
 protected:
  Blown(HeldPart part, float raised, float from) : HeldTile(std::move(part)), stage_(raised, from) {
    std::vector<float> all;
    for (const HeldFrame& f : part_.frames)
      if (f.v.size() > 1 && f.v[0] > 0 && f.v[1] > 1) all.push_back(f.v[1]);
    if (!all.empty()) {
      const auto at = all.begin() + long((all.size() - 1) * 95 / 100);
      std::nth_element(all.begin(), at, all.end());
      peak_ = std::max(1.0f, *at);
    }
  }
  float breath(double t) const { return std::clamp(value(t, 1) / peak_, 0.0f, 1.2f); }
  // How much of a key sounds now (its onset and release eased).
  float sounding(const HeldNote& n, double t) const {
    if (t < n.t) return 0;
    const float in = ease(float(t - n.t) / 0.05f);
    return n.off < 0 || t < n.off ? in : in * (1 - ease(float(t - n.off) / 0.10f));
  }
  template <class Is>
  float keyed(double t, Is&& is) const {
    float most = 0;
    for (const HeldNote& n : part_.notes) {
      if (n.t > t) break;
      if (is(n.key)) most = std::max(most, sounding(n, t));
    }
    return most;
  }
  // The air as motes from a to b.
  void motes(Canvas& cv, V3 a, V3 b, double t, float amount, float r) const {
    const float run = float(std::fmod(t, 100.0));
    for (int k = 0; k < 4 && amount > 0.02f; ++k) {
      const float u = std::fmod(1.5f * run + 0.25f * float(k), 1.0f);
      stage_.flash(cv, a + u * (b - a), r, 0.7f * amount * std::sin(kPi * u), c8(196, 220, 240));
    }
  }
  Stage stage_;
  float peak_ = 1;
};

// The Highland pipe: the bag under the arm, three drones over the shoulder, the blowpipe, the chanter with its holes.
class BagpipeTile : public Blown {
 public:
  BagpipeTile(HeldPart part, float x, float y, float w, float h) : Blown(std::move(part), 6, 5000) {
    stage_.fit(x, y, w, h, -440, -500, 350, 590);
    for (const HeldNote& n : part_.notes) drones_ = drones_ || n.key < kLowA;
  }
  void draw(Canvas& cv, double t) const override {
    const Rgb black = c8(54, 44, 44), ivory = c8(240, 232, 212), silver = c8(206, 208, 214), cloth = c8(34, 74, 58);
    // (how full the bag is: the arm's pressure draws it in; the blowing that fills it, a breath each 3 s, is the picture's own)
    const float bass = drone(t, true), tenor = drone(t, false), press = std::max(breath(t) * value(t, 0), 0.85f * std::max(bass, tenor)), run = float(std::fmod(t, 300.0)), cycle = std::fmod(run / 3.0f, 1.0f), blow = press > 0.05f && cycle < 0.38f ? std::sin(kPi * cycle / 0.38f) : 0;
    const float full = 1 - 0.09f * press + 0.05f * blow;
    const V3 stock[3] = {{-60, -30, 60}, {-10, -30, 74}, {40, -30, 80}};
    const V3 end[3] = {{-330, -90, 500}, {-150, -90, 360}, {16, -90, 376}};
    for (int i = 0; i < 3; ++i) {  // (the bass, the two tenors)
      const float on = i == 0 ? bass : tenor;
      const V3 a = stock[i], d = end[i] - a;
      auto p = [&](float u) { return a + u * d; };
      stage_.rod(cv, p(0), p(0.22f), 17, 15, black, 0.35f), stage_.rod(cv, p(0.22f), p(0.60f), 10, 10, black, 0.35f), stage_.rod(cv, p(0.55f), p(0.95f), 15, 14, black, 0.35f);
      for (float u : {0.22f, 0.55f}) stage_.rod(cv, p(u - 0.012f), p(u + 0.012f), 18, 18, silver, 0.6f);
      stage_.rod(cv, p(0.93f), p(1.0f), 17, 21, ivory, 0.4f);
      if (on > 0.02f) {
        stage_.rod(cv, p(0.10f), p(0.95f), 5, 5, kAir, 0, 0.55f * on * std::min(1.0f, press));
        const float beat = 0.9f + 0.1f * std::sin(run * (i ? 9.0f : 6.0f));
        stage_.flash(cv, p(1.03f), i ? 58.0f : 78.0f, 0.75f * on * beat, kAir);
      }
    }
    // (the cord from drone to drone, its tassels)
    const Rgb cord = c8(178, 44, 48);
    auto on = [&](int i, float u) { return stock[i] + u * (end[i] - stock[i]) + V3{0, 14, 0}; };
    auto swag = [&](V3 a, V3 b, float sag) { V3 was = a; for (int k = 1; k <= 10; ++k) { const float u = float(k) / 10; V3 q = a + u * (b - a); q.z -= sag * 4 * u * (1 - u); stage_.rod(cv, was, q, 4, 4, cord, 0.1f); was = q; } };
    swag(on(0, 0.55f), on(1, 0.6f), 40), swag(on(1, 0.6f), on(2, 0.6f), 34), swag(on(2, 0.6f), {120, 20, 190}, 30);
    stage_.rod(cv, {120, 20, 190}, {124, 20, 140}, 8, 12, cord, 0.1f);
    // The blowpipe up to the lips.
    const V3 lips{262, 60, 330}, foot{120, 0, 60};
    stage_.rod(cv, foot, lips, 15, 9, black, 0.35f), stage_.rod(cv, foot + 0.9f * (lips - foot), lips, 9, 7, ivory, 0.4f);
    motes(cv, lips + V3{70, 10, 60}, lips, t, blow * std::min(1.0f, 2 * press), 15);
    // The bag: its cloth, drawn in where the arm presses.
    std::vector<V3> bag;
    for (int i = 0; i < 48; ++i) {
      const float th = 2 * kPi * float(i) / 48, c = std::cos(th), s = std::sin(th);
      const float dent = 1 - 0.30f * (0.4f + 0.6f * press) * std::exp(-6 * (c + 0.75f) * (c + 0.75f)) * (s > 0 ? 1.0f : 0.3f);
      bag.push_back({20 + 250 * c * full * dent + 30 * s, 20, -60 + 142 * s * full * dent - 34 * c});
    }
    solidPanel(stage_, cv, bag, mix(cloth, c8(70, 120, 92), 0.25f * press), 0.16f);
    std::vector<Dot> clip;
    for (V3 q : bag) clip.push_back(stage_.at(q));
    const float s = stage_.scale();
    fillOutline(cv, clip, 1.2f, [&](int x, int y, float cover, float) {  // (a tartan's lines, faint)
      const float a = (0.94f * float(x) + 0.34f * float(y)) / (46 * s), b = (-0.34f * float(x) + 0.94f * float(y)) / (46 * s);
      auto lines = [](float q) { const float f = q - std::floor(q); return std::exp(-900 * (f - 0.5f) * (f - 0.5f)) + 0.6f * std::exp(-300 * (f - 0.2f) * (f - 0.2f)); };
      Canvas::blend(cv.px(x, y), c8(214, 190, 120), 0.20f * cover * std::min(1.0f, lines(a) + lines(b)));
    });
    // The chanter, its holes, the fingers on those that are shut.
    const V3 top{-196, 60, -100}, way{-0.36f, 0.10f, -0.93f};
    auto c = [&](float mm) { return top + mm * way; };
    stage_.rod(cv, c(-26), c(24), 17, 15, black, 0.35f), stage_.rod(cv, c(20), c(28), 18, 18, silver, 0.6f);
    stage_.rod(cv, c(26), c(400), 9, 17, black, 0.35f), stage_.rod(cv, c(396), c(408), 30, 28, ivory, 0.4f);
    const size_t n = part_.frames.empty() || part_.frames[frameAt(t)].v.size() < 5 ? 0 : part_.frames[frameAt(t)].v.size() - 4;
    const float play = keyed(t, [](int k) { return k >= kLowA; }) * std::min(1.0f, press);
    size_t first = n;  // (the air sounds down to the first open hole)
    for (size_t i = 0; i < n; ++i)
      if (value(t, 4 + i) > 0.5f) { first = i; break; }
    auto hole = [&](size_t i) { return 62 + 296 * (n > 1 ? float(i) / float(n - 1) : 0.0f); };
    if (play > 0.02f) stage_.rod(cv, c(10), c(first < n ? hole(first) : 400), 5, 6, kAir, 0, 0.6f * play), stage_.flash(cv, c(first < n ? hole(first) : 404) + V3{0, 16, 0}, 42, 0.8f * play, kAir);
    for (size_t i = 0; i < n; ++i) {
      const float open = std::clamp(value(t, 4 + i), 0.0f, 1.0f);
      const V3 q = c(hole(i)) + V3{0, 14, 0};
      stage_.ball(cv, q, 6.0f, mix(c8(16, 12, 12), kAir, 0.8f * play * (i == first ? 1.0f : 0.0f)), 0);
      const float side = i < n / 2 ? 1.0f : -1.0f;
      fingerOn(cv, stage_.at(q + V3{-side * 8 + side * 16 * open, 8, 20 * open}), stage_.at(q + V3{side * 100, 8, 26 + 20 * open}), 12.5f * s, 1 - 0.5f * open, 0.5f);
    }
  }

 private:
  static constexpr int kLowA = 67;  // (the keys under the chanter's lowest: the drones; designs.cc's row)
  float drone(double t, bool bass) const { return keyed(t, [&](int k) { return k < kLowA && (bass ? k < kLowA - 10 : k >= kLowA - 10); }); }
  bool drones_ = false;
};

// The pan flute: a pipe for each note, the long ones at the player's right (the picture's left).
class PanTile : public Blown {
 public:
  PanTile(HeldPart part, float x, float y, float w, float h) : Blown(std::move(part), 4, 4000) {
    lo_ = 127, hi_ = 0;
    for (const HeldNote& n : part_.notes) lo_ = std::min(lo_, n.key), hi_ = std::max(hi_, n.key);
    if (hi_ < lo_) lo_ = 60, hi_ = 84;
    while (hi_ - lo_ < 20) hi_ += 1, lo_ -= (hi_ - lo_ < 20);
    const float half = 0.5f * float(hi_ - lo_ + 1) * kStep;
    long_ = length(lo_);
    stage_.fit(x, y, w, h, -half - 40, -long_ - 30, half + 40, 130);
  }
  void draw(Canvas& cv, double t) const override {
    const float air = breath(t);
    const Rgb cane = c8(206, 158, 88);
    const int n = hi_ - lo_ + 1;
    auto X = [&](int k) { return (float(k - lo_) - 0.5f * float(n - 1)) * kStep; };
    auto Z = [&](int k) { const float u = 2 * float(k - lo_) / float(n - 1) - 1; return -14 * (1 - u * u); };  // (the row curved round the lips)
    for (int k = lo_; k <= hi_; ++k) {
      const float x = X(k), z = Z(k), l = length(k), on = keyed(t, [&](int q) { return q == k; }) * std::min(1.0f, 0.35f + air);
      stage_.rod(cv, {x, 0, z}, {x, 0, z - l}, 0.47f * kStep, 0.47f * kStep, video::scale(cane, (k & 1 ? 0.92f : 1.02f)), 0.30f);
      stage_.disc(cv, {x, 0, z}, unit({0, 0.55f, 0.84f}), 0.40f * kStep, [&](int px, int py, float cover, float, float) { Canvas::blend(cv.px(px, py), mix(c8(34, 22, 14), kAir, 0.85f * on), cover); });
      if (on < 0.02f) continue;
      stage_.rod(cv, {x, 8, z - 6}, {x, 8, z - l + 6}, 0.25f * kStep, 0.25f * kStep, kAir, 0, 0.75f * on);
      stage_.flash(cv, {x, 10, z}, 46, 0.75f * on, kAir);
      motes(cv, {x + 6, 40, z + 92}, {x, 10, z + 6}, t, on, 8);
    }
    // (the cane bands that hold them)
    for (float d : {34.0f, 58.0f})
      for (int k = lo_; k < hi_; ++k) stage_.rod(cv, {X(k), 14, Z(k) - d}, {X(k + 1), 14, Z(k + 1) - d}, 5, 5, c8(128, 74, 40), 0.25f);
    for (int s = 0; s < 2; ++s) {  // (the hands at its two ends)
      const int k = s ? hi_ : lo_;
      const float side = s ? 1.0f : -1.0f, z = Z(k) - 0.55f * length(k);
      for (int q = 0; q < 3; ++q) fingerOn(cv, stage_.at({X(k) - side * (26 - 5.0f * float(q)), 20, z + 24 - 20.0f * float(q)}), stage_.at({X(k) + side * 90, 20, z + 40 - 26.0f * float(q)}), 10 * stage_.scale(), 0.9f, 0.45f);
    }
  }

 private:
  static constexpr float kStep = 17;
  static float length(int key) { return std::clamp(170.0f * std::exp2(float(72 - key) / 12), 40.0f, 330.0f); }  // (stopped: a quarter wave)
  int lo_, hi_;
  float long_;
};

class OcarinaTile : public Blown {
 public:
  OcarinaTile(HeldPart part, float x, float y, float w, float h) : Blown(std::move(part), 0, 4000) { stage_.fit(x, y, w, h, -150, -112, 150, 118); }
  void draw(Canvas& cv, double t) const override {
    const float side = value(t, 3), down = value(t, 2), air = breath(t) * value(t, 0), ca = std::cos(-0.10f - 0.5f * side), sa = std::sin(-0.10f - 0.5f * side);
    auto at = [&](float x, float z) { return V3{x * ca + z * sa, 0, z * ca - x * sa - 40 * std::sin(down)}; };
    const Rgb clay = c8(166, 84, 50);
    stage_.flash(cv, at(0, 0), 110, 0.35f * air, kAir);
    // (the mouthpiece, the body like a sweet potato)
    solidPanel(stage_, cv, {at(-44, 26), at(-30, 88), at(-6, 90), at(8, 30)}, video::scale(clay, 0.92f), 0.2f, 1, 3);
    std::vector<V3> body;
    for (int i = 0; i < 56; ++i) {
      const float th = 2 * kPi * float(i) / 56, c = std::cos(th), s = std::sin(th);
      body.push_back(at(118 * c, s * (46 - 15 * c - 4 * std::cos(2 * th))));
    }
    solidPanel(stage_, cv, body, mix(clay, c8(255, 190, 110), 0.22f * air), 0.28f);
    const V3 win = at(-14, 34);
    stage_.ball(cv, win, 8, mix(c8(30, 16, 12), kAir, 0.8f * air), 0), stage_.flash(cv, win, 26, 0.7f * air, kAir);
    motes(cv, at(-4, 140), at(-18, 92), t, air, 8);
    const size_t n = part_.frames.empty() || part_.frames[frameAt(t)].v.size() < 5 ? 0 : part_.frames[frameAt(t)].v.size() - 4;
    for (size_t i = 0; i < n; ++i) {  // (four a hand, the rest smaller between them)
      const float u = n > 1 ? float(i) / float(n - 1) : 0.5f, open = std::clamp(value(t, 4 + i), 0.0f, 1.0f), x = -84 + 172 * u, z = (i & 1 ? -12.0f : 9.0f) - 3;
      const V3 q = at(x, z);
      stage_.ball(cv, q, 6.5f, mix(c8(30, 16, 12), kAir, 0.7f * air * open), 0);
      stage_.flash(cv, q, 15, 0.55f * air * open, kAir);
      fingerOn(cv, stage_.at(q + V3{0, 0, -13 * open}), stage_.at(q + V3{(u - 0.5f) * 60, 0, -92}), 10.5f * stage_.scale(), 1 - 0.55f * open, 0.5f);
    }
  }
};

// Bottles in a row, a pitch each: the more water, the smaller the air in them, the higher the note.
class BottleTile : public Blown {
 public:
  BottleTile(HeldPart part, float x, float y, float w, float h) : Blown(std::move(part), 3, 5000) {
    std::set<int> keys;
    for (const HeldNote& n : part_.notes) keys.insert(n.key);
    keys_.assign(keys.begin(), keys.end());
    if (keys_.size() > 14) {  // (an octave apart shares a bottle)
      keys.clear();
      for (const HeldNote& n : part_.notes) keys.insert(n.key % 12 + 60);
      keys_.assign(keys.begin(), keys.end()), folded_ = true;
    }
    const float half = 0.5f * kStep * float(std::max<size_t>(3, keys_.size())) + 20;
    stage_.fit(x, y, w, h, -half, -40, half, 370);
  }
  void drawStill(Canvas& cv) const override { stage_.shadow(cv, {0, 0, -4}, 0.45f * kStep * float(keys_.size()), 300, 0.35f); }
  void draw(Canvas& cv, double t) const override {
    const float air = breath(t);
    for (size_t i = 0; i < keys_.size(); ++i) {
      const int k = keys_[i];
      const float x = (float(i) - 0.5f * float(keys_.size() - 1)) * kStep, on = keyed(t, [&](int q) { return (folded_ ? q % 12 + 60 : q) == k; }) * std::min(1.0f, 0.35f + air);
      const float fill = 12 + 150 * (keys_.size() > 1 ? float(k - keys_.front()) / float(std::max(1, keys_.back() - keys_.front())) : 0.4f), ripple = 1.6f * on * std::sin(40 * float(std::fmod(t, 100.0)));
      const Rgb glass = i & 1 ? c8(70, 128, 92) : c8(62, 116, 128);
      auto side = [](float z) { return z < 175 ? 36.0f : z < 225 ? lerp(36, 14, ease((z - 175) / 50)) : 14.0f; };
      auto shape = [&](float z0, float z1, float in) {
        std::vector<V3> o;
        for (int q = 0; q <= 24; ++q) { const float z = lerp(z0, z1, float(q) / 24); o.push_back({x + side(z) - in, 0, z}); }
        for (int q = 24; q >= 0; --q) { const float z = lerp(z0, z1, float(q) / 24); o.push_back({x - side(z) + in, 0, z}); }
        return o;
      };
      stage_.flash(cv, {x, 0, 0.5f * (fill + 280)}, 70, 0.4f * on, kAir);
      solidPanel(stage_, cv, shape(0, 285, 0), glass, 0.25f, 0.50f);
      solidPanel(stage_, cv, shape(4, fill + ripple, 4), c8(120, 186, 214), 0.1f, 0.55f);
      if (on > 0.02f) solidPanel(stage_, cv, shape(fill + ripple, 280, 5), kAir, 0, 0.45f * on);
      stage_.rod(cv, {x - 22, 6, 24}, {x - 22, 6, 160}, 3, 3, c8(236, 250, 250), 0, 0.35f);
      stage_.rod(cv, {x - 14, 0, 283}, {x + 14, 0, 283}, 5, 5, video::scale(glass, 1.3f), 0.5f);
      motes(cv, {x + 66, 10, 316}, {x + 6, 0, 294}, t, on, 9);
    }
  }

 private:
  static constexpr float kStep = 92;
  std::vector<int> keys_;
  bool folded_ = false;
};

}  // namespace

std::unique_ptr<HeldTile> makeBlownTile(HeldPart part, float x, float y, float w, float h) {
  if (part.name == "bagpipe") return std::make_unique<BagpipeTile>(std::move(part), x, y, w, h);
  if (part.name == "panflute") return std::make_unique<PanTile>(std::move(part), x, y, w, h);
  if (part.name == "bottle") return std::make_unique<BottleTile>(std::move(part), x, y, w, h);
  return std::make_unique<OcarinaTile>(std::move(part), x, y, w, h);
}

}  // namespace pajupilli
