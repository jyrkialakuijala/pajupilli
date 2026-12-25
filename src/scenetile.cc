// The sound effects as small scenes, and the church organ's front pipes (src/heldtile.h).
#include <algorithm>
#include <cmath>

#include "heldtile.h"

namespace pajupilli {

using namespace video;

namespace {

constexpr float kPi = float(M_PI);

class Scenic : public HeldTile {
 protected:
  Scenic(HeldPart part, float x, float y, float w, float h, float aspect) : HeldTile(std::move(part)) {
    s_ = std::min(w / (100 * aspect), h / 100), ox_ = x + 0.5f * w, oy_ = y + 0.5f * h, half_ = 50 * aspect;
  }
  Dot at(float x, float z) const { return {ox_ + s_ * x, oy_ - s_ * z}; }  // (z up, -50 .. 50; x across, -half_ .. half_)
  // How strongly it sounds: every note's onset and its release, `tail` s long.
  float sounding(double t, float rise, float tail) const {
    float most = 0;
    for (const HeldNote& n : part_.notes) {
      if (n.t > t) break;
      const float in = ease(float(t - n.t) / rise);
      most = std::max(most, n.force * (n.off < 0 || t < n.off ? in : in * std::exp(-float(t - n.off) / tail)));
    }
    return most;
  }
  void line(Canvas& cv, Dot a, Dot b, float r, Rgb c, float alpha) const {
    Veil v(cv);
    const float R = std::max(0.5f, r * s_);
    v.segment(a, b, R + 1, [&](float d2, float) { return std::clamp(R - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
    v.apply([&](float* p, float m) { Canvas::blend(p, c, alpha * m); });
  }
  void shape(Canvas& cv, const std::vector<Dot>& p, Rgb c, int smooth, float alpha = 1) const {
    std::vector<Dot> o = smooth ? smoothOutline(p, smooth) : p;
    float y0 = 1e9f, y1 = -1e9f;
    for (const Dot& d : o) y0 = std::min(y0, d.y), y1 = std::max(y1, d.y);
    fillOutline(cv, o, 1.2f, [&](int x, int y, float cover, float) { Canvas::blend(cv.px(x, y), video::scale(c, 1.12f - 0.26f * (float(y) - y0) / std::max(1.0f, y1 - y0)), alpha * cover); });
  }
  // A picture's frame: its sky, darkening to its round corners.
  void sky(Canvas& cv, Rgb top, Rgb low) const {
    const Dot a = at(-half_, 50), b = at(half_, -50);
    for (int y = std::max(0, int(a.y)); y < std::min(cv.height(), int(b.y) + 1); ++y)
      for (int x = std::max(0, int(a.x)); x < std::min(cv.width(), int(b.x) + 1); ++x) Canvas::blend(cv.px(x, y), mix(top, low, (float(y) - a.y) / (b.y - a.y)), 0.9f * within(float(x) + 0.5f, float(y) + 0.5f));
  }
  float within(float x, float y) const {
    const float r = 7 * s_, dx = std::max(0.0f, std::fabs(x - ox_) - half_ * s_ + r), dy = std::max(0.0f, std::fabs(y - oy_) - 50 * s_ + r);
    return std::clamp(r - std::hypot(dx, dy) + 0.5f, 0.0f, 1.0f);
  }
  float s_ = 1, ox_ = 0, oy_ = 0, half_ = 75;
};

class SceneTile : public Scenic {
 public:
  SceneTile(HeldPart part, float x, float y, float w, float h) : Scenic(std::move(part), x, y, w, h, 1.5f) {}
  void drawStill(Canvas& cv) const override {
    const std::string& n = part_.name;
    if (n == "seashore") sky(cv, c8(44, 66, 92), c8(164, 122, 104));
    else if (n == "fx-rain") sky(cv, c8(38, 48, 62), c8(66, 80, 94));
    else if (n == "helicopter") sky(cv, c8(52, 78, 108), c8(142, 150, 158));
    else if (n == "bird-tweet") sky(cv, c8(74, 108, 122), c8(176, 168, 132));
    else if (n == "applause") sky(cv, c8(36, 26, 32), c8(76, 38, 40));
    else if (n == "gunshot") sky(cv, c8(34, 34, 42), c8(74, 60, 58));
  }
  void draw(Canvas& cv, double t) const override {
    const std::string& n = part_.name;
    if (n == "seashore") sea(cv, t);
    else if (n == "fx-rain") rain(cv, t);
    else if (n == "helicopter") helicopter(cv, t);
    else if (n == "bird-tweet") bird(cv, t);
    else if (n == "telephone") telephone(cv, t);
    else if (n == "applause") applause(cv, t);
    else gunshot(cv, t);
  }

 private:
  static float phase(double t) { return float(std::fmod(t, 600.0)); }
  void sea(Canvas& cv, double t) const {
    const float on = sounding(t, 1.2f, 1.5f), p = phase(t);
    const Dot sun = at(26, 6);
    glow(cv, sun, 13 * s_, 0.6f, c8(255, 214, 150)), cv.disc(sun.x, sun.y, 6 * s_, c8(255, 236, 200), c8(255, 206, 140), 0.95f);
    static const Rgb kSea[4] = {{66, 92, 114}, {52, 86, 112}, {40, 78, 106}, {30, 66, 94}};
    for (int k = 0; k < 4; ++k) {  // (four rows of waves, the near ones the larger, as high as the sound is strong)
      const float base = -2 - 12.0f * float(k), high = (0.5f + 1.1f * float(k)) * (0.25f + 1.6f * on), wave = 26 + 12.0f * float(k);
      const int x0 = std::max(0, int(at(-half_, 0).x)), x1 = std::min(cv.width(), int(at(half_, 0).x) + 1), yb = std::min(cv.height(), int(at(0, -50).y) + 1);
      for (int x = x0; x < x1; ++x) {
        const float a = (float(x) + 0.5f - ox_) / s_, th = 2 * kPi * a / wave - (0.7f + 0.12f * float(k)) * p + 1.7f * float(k), crest = std::exp(1.3f * (std::sin(th) - 1)), z = base + high * (2 * crest - 0.6f + 0.25f * std::sin(2.3f * th + 1));
        const float top = at(0, z).y;
        for (int y = std::max(0, int(top)); y < yb; ++y) {
          const float d = (float(y) + 0.5f - top) / s_, cover = std::clamp(float(y) + 1 - top, 0.0f, 1.0f) * within(float(x) + 0.5f, float(y) + 0.5f), foam = crest * crest * on * std::exp(-d / (1.0f + 0.5f * float(k)));
          Canvas::blend(cv.px(x, y), mix(video::scale(kSea[k], 1.12f - 0.012f * d), c8(238, 244, 244), std::min(0.95f, 1.3f * foam)), cover);
        }
      }
    }
  }
  void rain(Canvas& cv, double t) const {
    const float on = sounding(t, 0.4f, 1.0f), p = phase(t);
    for (int i = 0; i < 7; ++i) {  // (a cloud)
      const Dot c = at(-48 + 16.0f * float(i), 34 + 5 * std::sin(2.2f * float(i)));
      cv.disc(c.x, c.y, (11 + 3 * std::cos(1.7f * float(i))) * s_, c8(120, 132, 146), c8(74, 86, 102), 0.85f, 3 * s_);
    }
    for (int i = 0; i < 90; ++i) {  // (drops by the golden angle's fractions, none beside another)
      if (float(i) > 90 * std::min(1.0f, 1.5f * on)) break;
      const float x = -half_ + 4 + (2 * half_ - 8) * std::fmod(0.618034f * float(i), 1.0f), speed = 0.9f + 0.35f * std::fmod(0.754878f * float(i), 1.0f), u = std::fmod(speed * p + 0.569840f * float(i), 1.0f), ground = -34 - 13 * std::fmod(0.41421f * float(i), 1.0f);
      const float z = 26 + u * 1.25f * (ground - 26);
      if (u < 0.8f) line(cv, at(x, z), at(x - 0.7f, z + 6), 0.28f, c8(186, 212, 234), 0.65f);
      else {  // (its ring on the wet ground)
        const float r = (u - 0.8f) / 0.2f;
        const Dot c = at(x - 0.4f, ground);
        for (int k = 0; k < 14; ++k) { const float a = 2 * kPi * float(k) / 14, b = 2 * kPi * float(k + 1) / 14, R = 5 * r * s_; line(cv, {c.x + R * std::cos(a), c.y + 0.35f * R * std::sin(a)}, {c.x + R * std::cos(b), c.y + 0.35f * R * std::sin(b)}, 0.2f, c8(200, 222, 240), 0.55f * (1 - r)); }
      }
    }
  }
  void helicopter(Canvas& cv, double t) const {
    const float on = sounding(t, 0.6f, 1.2f), p = phase(t), x0 = 3 * std::sin(0.7f * p), z0 = -4 + 5 * on + 1.5f * std::sin(1.1f * p);
    const Rgb red = c8(176, 52, 46), dark = c8(46, 48, 56);
    auto q = [&](float x, float z) { return at(x0 + x, z0 + z); };
    shape(cv, {q(-46, 9), q(-6, 7), q(-6, 0), q(-46, 6)}, video::scale(red, 0.9f), 0), shape(cv, {q(-50, 18), q(-43, 18), q(-41, 5), q(-47, 5)}, red, 0);
    shape(cv, {q(-12, 9), q(2, 14), q(18, 11), q(28, 0), q(24, -9), q(4, -12), q(-10, -6)}, red, 5);
    shape(cv, {q(9, 10), q(18, 8), q(25, 0), q(23, -3), q(9, -2)}, c8(150, 196, 220), 3, 0.9f);
    line(cv, q(-10, -18), q(26, -18), 0.9f, dark, 1), line(cv, q(-2, -11), q(-4, -18), 0.6f, dark, 1), line(cv, q(14, -11), q(17, -18), 0.6f, dark, 1), line(cv, q(3, 13), q(3, 19), 0.9f, dark, 1);
    for (int k = 0; k < 6; ++k) {  // (its two blades: a streak behind each, seen from the side)
      const float a = 2 * kPi * 5.3f * p * (on > 0.02f ? 1.0f : 0.0f) - 0.16f * float(k), l = 46 * std::cos(a);
      line(cv, q(3 - l, 19.5f), q(3 + l, 19.5f), 0.7f, c8(210, 216, 224), 0.75f / float(1 + k));
      const float b = 2 * kPi * 9.1f * p * (on > 0.02f ? 1.0f : 0.0f) - 0.3f * float(k);
      line(cv, q(-46.5f - 8 * std::cos(b), 15 - 8 * std::sin(b)), q(-46.5f + 8 * std::cos(b), 15 + 8 * std::sin(b)), 0.45f, c8(210, 216, 224), 0.7f / float(1 + k));
    }
  }
  void bird(Canvas& cv, double t) const {
    const Beat b = beat(t);
    const float on = sounding(t, 0.05f, 0.12f), trill = 0.5f + 0.5f * std::sin(2 * kPi * 11 * std::min(b.since, 100.0f)), open = on * (0.35f + 0.65f * trill);
    line(cv, at(-half_ + 5, -24), at(half_ - 5, -18), 1.7f, c8(84, 58, 40), 1);
    for (int i = 0; i < 4; ++i) { const float x = 26 + 11.0f * float(i), z = -20 + (i & 1 ? 7.0f : -6.0f); shape(cv, {at(x, -20.4f), at(x + 4, z), at(x + 9, z + (i & 1 ? 2.0f : -2.0f)), at(x + 5, 0.5f * (z - 20))}, c8(98, 138, 74), 4); }
    const Rgb blue = c8(70, 112, 156), breast = c8(222, 142, 84);
    const float puff = 1.5f * on;
    shape(cv, {at(-34, -24), at(-16, -6), at(-12, -11), at(-31, -28)}, video::scale(blue, 0.8f), 0);
    shape(cv, {at(-18, -8), at(-8, 4), at(4, 10), at(14, 4), at(16 + puff, -8), at(8, -19), at(-8, -19)}, blue, 5);
    shape(cv, {at(6, 3), at(14, 3), at(17 + puff, -7), at(9, -17), at(0, -17), at(4, -8)}, breast, 5);
    shape(cv, {at(-19, -11), at(-6, 0), at(3, -5), at(-4, -13)}, video::scale(blue, 0.78f), 4);
    const Dot h = at(10, 14 + 1.5f * open);
    cv.disc(h.x, h.y, 10 * s_, video::scale(blue, 1.15f), video::scale(blue, 0.85f), 1);
    const float hz = 14 + 1.5f * open;
    shape(cv, {at(18, hz + 3), at(28, hz + 1 + 4 * open), at(19, hz - 0.5f)}, c8(236, 190, 96), 0), shape(cv, {at(18, hz), at(26, hz - 1 - 4 * open), at(17.5f, hz - 3)}, c8(214, 164, 78), 0);
    const Dot e = at(13, hz + 3);
    cv.disc(e.x, e.y, 1.7f * s_, c8(16, 16, 18), c8(16, 16, 18), 1), cv.disc(e.x - 0.5f * s_, e.y - 0.6f * s_, 0.5f * s_, c8(255, 255, 255), c8(255, 255, 255), 0.9f);
    line(cv, at(-1, -19), at(-1, -22), 0.5f, c8(196, 142, 84), 1), line(cv, at(4, -19), at(4, -22), 0.5f, c8(196, 142, 84), 1);
    glow(cv, at(31, hz + 1), 12 * s_, 0.6f * open, c8(255, 224, 150));
  }
  void telephone(Canvas& cv, double t) const {
    const float on = sounding(t, 0.02f, 0.10f), shake = on * std::sin(2 * kPi * 23 * phase(t));
    const Rgb black = c8(52, 48, 52), brass = c8(212, 176, 98);
    glow(cv, at(0, 10), 42 * s_, 0.35f * on, c8(255, 214, 140));
    shape(cv, {at(-34, -36), at(34, -36), at(30, -22), at(19, 4), at(-19, 4), at(-30, -22)}, black, 4);
    const Dot d = at(0, -15);
    cv.disc(d.x, d.y, 16 * s_, brass, video::scale(brass, 0.7f), 1), cv.disc(d.x, d.y, 14.3f * s_, c8(34, 32, 36), c8(24, 22, 26), 1);
    for (int i = 0; i < 10; ++i) { const float a = 0.9f + 0.52f * float(i); cv.disc(d.x + 10.3f * s_ * std::cos(a), d.y - 10.3f * s_ * std::sin(a), 2.3f * s_, c8(240, 234, 218), c8(206, 198, 180), 1); }
    cv.disc(d.x, d.y, 5 * s_, brass, video::scale(brass, 0.75f), 1);
    for (float w : {-1.0f, 1.0f}) line(cv, at(w * 13, 4), at(w * 16, 13), 1.6f, brass, 1);
    // (the receiver, trembling on its rest)
    auto r = [&](float x, float z) { return at(x + 0.5f * shake, 16 + z + 1.1f * std::fabs(shake) + 0.05f * x * shake); };
    line(cv, r(-29, 1), r(29, 1), 3.6f, black, 1), line(cv, r(-29, 3), r(29, 3), 0.7f, c8(120, 116, 124), 0.7f);
    for (float w : {-1.0f, 1.0f}) shape(cv, {r(w * 24, 5), r(w * 39, 3), r(w * 41, -9), r(w * 26, -9)}, black, 4), line(cv, r(w * 26.5f, -9.4f), r(w * 40.5f, -9.4f), 1.0f, brass, 1);
    for (float w : {-1.0f, 1.0f})
      for (int k = 0; k < 2; ++k) { const float a = 48 + 6.0f * float(k); line(cv, at(w * a, 8), at(w * (a + 3), 15), 0.7f, c8(255, 220, 150), 0.7f * on), line(cv, at(w * (a + 3), 15), at(w * a, 22), 0.7f, c8(255, 220, 150), 0.7f * on); }
  }
  void applause(Canvas& cv, double t) const {
    const float on = sounding(t, 0.5f, 0.9f), p = phase(t);
    for (int row = 0; row < 3; ++row)
      for (int i = 0; i < 9; ++i) {
        const int k = 9 * row + i;
        const float x = -62 + 15.4f * float(i) + 3 * std::sin(1.9f * float(k)), z = 26 - 20.0f * float(row) + 2.5f * std::sin(2.7f * float(k)), size = 0.72f + 0.14f * float(row);
        if (std::fabs(x) > half_ - 9) continue;
        // (each claps in time of their own, 3 to 5 a second)
        const float rate = 3 + 2 * std::fmod(0.618034f * float(k), 1.0f), u = std::fmod(rate * p + 0.754878f * float(k), 1.0f), apart = on * 5 * std::sin(kPi * u) + 0.9f, h = on * std::exp(-8 * u);
        const Rgb coat = mix(c8(44, 40, 56), c8(92, 58, 60), std::fmod(0.569840f * float(k), 1.0f)), skin = mix(c8(236, 200, 170), c8(140, 94, 66), std::fmod(0.41421f * float(k), 1.0f));
        shape(cv, {at(x - 7 * size, z - 5 * size), at(x + 7 * size, z - 5 * size), at(x + 8 * size, std::max(-48.0f, z - 26 * size)), at(x - 8 * size, std::max(-48.0f, z - 26 * size))}, coat, 3);
        const Dot head = at(x, z);
        cv.disc(head.x, head.y, 4.6f * size * s_, skin, video::scale(skin, 0.8f), 1);
        for (float w : {-1.0f, 1.0f}) line(cv, at(x + w * (apart + 0.8f) * size, z - 15 * size), at(x + w * (0.6f * apart + 0.6f) * size, z - 9.5f * size), 1.25f * size, video::scale(skin, 1.06f), 1);
        if (h > 0.05f) glow(cv, at(x, z - 11 * size), 5 * size * s_, 0.6f * h, c8(255, 220, 150));
      }
  }
  void gunshot(Canvas& cv, double t) const {
    const Beat b = beat(t);
    const float f = b.last >= 0 ? part_.notes[size_t(b.last)].force : 0, flash = f * std::exp(-std::min(b.since, 50.0f) / 0.045f), kick = f * std::exp(-std::min(b.since, 50.0f) / 0.14f) * ease(b.since / 0.03f), smoke = f * std::exp(-std::min(b.since, 50.0f) / 1.3f);
    const float a = 0.30f * kick, ca = std::cos(a), sa = std::sin(a);
    auto q = [&](float x, float z) { return at(-34 + x * ca - z * sa - 3 * kick, -8 + z * ca + x * sa); };
    // (a starter's pistol)
    shape(cv, {q(-9, 4), q(5, 5), q(3, -20), q(-14, -20)}, c8(112, 66, 42), 3);
    shape(cv, {q(-9, 12), q(20, 12), q(20, 1), q(-9, 1)}, c8(128, 132, 142), 0), shape(cv, {q(16, 11), q(56, 11), q(56, 5), q(16, 5)}, c8(150, 154, 164), 0);
    line(cv, q(5, 1), q(8, -8), 0.8f, c8(118, 122, 130), 1), line(cv, q(8, -8), q(16, -4), 0.8f, c8(118, 122, 130), 1), line(cv, q(16, -4), q(16, 1), 0.8f, c8(118, 122, 130), 1);
    for (int k = 0; k < 6 && smoke > 0.03f && b.since > 0.02f; ++k) {
      const float u = std::min(b.since, 6.0f), x = 60 + (5 + 2.4f * float(k)) * (1 - std::exp(-2 * u)) * 2, z = 8 + 9 * u + 3 * std::sin(1.9f * float(k) + 2 * u);
      const Dot c = q(x, z);
      glow(cv, c, (3 + 4 * u + 0.6f * float(k)) * s_, 0.20f * smoke, c8(196, 198, 206));
    }
    if (flash > 0.02f) glow(cv, q(62, 8), 17 * s_, flash, c8(255, 206, 120)), glow(cv, q(60, 8), 7 * s_, flash, c8(255, 250, 230));
  }
};

// The organ's front: five towers and flats of tin pipes, the Pedal's great ones outside, the manuals' between; a pipe that speaks lit
// at its mouth. HeldNote::key: the key + 256 x its division (0 Hauptwerk, 1 Swell, 2 Positiv, 3 Pedal).
class PipesTile : public Scenic {
 public:
  PipesTile(HeldPart part, float x, float y, float w, float h) : Scenic(std::move(part), x, y, w, h, 0.92f) {
    // (the keys of each division there are, laid into its own field: the long ones to the field's middle, as fronts have them)
    struct Field { int div; float x0, x1, foot, top; };
    static const Field kFields[] = {{3, -45, -31.5f, -44, 47}, {3, 31.5f, 45, -44, 47}, {0, -29.5f, 29.5f, -44, 12}, {1, -29.5f, -1.5f, 15, 44}, {2, 1.5f, 29.5f, 15, 44}};
    for (int f = 0; f < 5; ++f) {
      const Field& q = kFields[f];
      const bool pedal = q.div == 3;
      std::vector<int> keys;
      for (int k = 36; k <= (pedal ? 67 : 96); ++k)
        if (!pedal || (k & 1) == f) keys.push_back(k);  // (the Pedal's C side and its C sharp side)
      const int n = int(keys.size());
      const float gap = (q.x1 - q.x0) / float(n);
      for (int i = 0; i < n; ++i) {  // (from the middle outwards, by turns)
        const int place = n / 2 + (i & 1 ? -(i + 1) / 2 : i / 2), key = keys[size_t(i)];
        if (place < 0 || place >= n) continue;
        const float u = float(i) / float(n - 1), room = q.top - q.foot;
        pipe_.push_back({q.div, key, q.x0 + (float(place) + 0.5f) * gap, q.foot, q.foot + room * (0.26f + 0.72f * std::exp2(-2.1f * u)), 0.46f * gap});
      }
    }
  }
  void drawStill(Canvas& cv) const override {
    const Rgb oak = c8(92, 58, 38);
    shape(cv, {at(-46, 49), at(46, 49), at(46, -50), at(-46, -50)}, c8(30, 24, 24), 0);
    for (const Pipe& p : pipe_) pipe(cv, p, 0);
    for (float x : {-45.8f, -30.5f, 30.5f, 45.8f}) shape(cv, {at(x - 0.8f, 49.5f), at(x + 0.8f, 49.5f), at(x + 0.8f, -50), at(x - 0.8f, -50)}, oak, 0);
    shape(cv, {at(-0.7f, 46), at(0.7f, 46), at(0.7f, 14), at(-0.7f, 14)}, oak, 0);
    for (float z : {49.0f, 13.5f, -46.5f}) shape(cv, {at(z > 20 || z < 0 ? -47.0f : -30.5f, z + 1.4f), at(z > 20 || z < 0 ? 47.0f : 30.5f, z + 1.4f), at(z > 20 || z < 0 ? 47.0f : 30.5f, z - 1.4f), at(z > 20 || z < 0 ? -47.0f : -30.5f, z - 1.4f)}, video::scale(oak, 1.2f), 0);
  }
  void draw(Canvas& cv, double t) const override {
    float on[4][128] = {};
    for (const HeldNote& n : part_.notes) {
      if (n.t > t) break;
      if (n.off >= 0 && t > n.off + 0.5) continue;
      const int d = (n.key >> 8) & 3, k = n.key & 127;
      const float in = ease(float(t - n.t) / 0.05f);
      on[d][k] = std::max(on[d][k], n.off < 0 || t < n.off ? in : in * std::exp(-float(t - n.off) / 0.11f));
    }
    for (const Pipe& p : pipe_)
      if (on[p.div][p.key] > 0.02f) pipe(cv, p, on[p.div][p.key]);
  }

 private:
  struct Pipe { int div, key; float x, foot, top, r; };
  void pipe(Canvas& cv, const Pipe& p, float on) const {
    const Dot a = at(p.x, p.top), b = at(p.x, p.foot);
    const float R = p.r * s_, mouth = at(0, p.foot + std::min(9.0f, 0.24f * (p.top - p.foot))).y, cone = std::min(6.5f, 0.17f * (p.top - p.foot)) * s_;
    for (int y = std::max(0, int(a.y)); y < std::min(cv.height(), int(b.y) + 1); ++y) {
      const float up = b.y - float(y), r = up < cone ? R * (0.28f + 0.72f * up / cone) : R;
      for (int x = std::max(0, int(p.x * s_ + ox_ - r - 1)); x < std::min(cv.width(), int(p.x * s_ + ox_ + r) + 2); ++x) {
        const float u = (float(x) + 0.5f - a.x) / r, cover = std::clamp((1 - std::fabs(u)) * r + 0.5f, 0.0f, 1.0f);
        if (cover <= 0) continue;
        const Rgb tin = video::scale(p.div == 3 ? c8(176, 172, 164) : c8(196, 198, 202), 0.62f + 0.55f * std::exp(-5 * (u + 0.35f) * (u + 0.35f)) + 0.10f * std::exp(-30 * (u - 0.75f) * (u - 0.75f)));
        Canvas::blend(cv.px(x, y), mix(tin, c8(255, 208, 124), 0.62f * on), cover);
      }
    }
    const float h = std::max(1.0f, 0.55f * R);
    for (int y = std::max(0, int(mouth - h)); y < std::min(cv.height(), int(mouth) + 1); ++y)
      for (int x = std::max(0, int(a.x - 0.7f * R)); x < std::min(cv.width(), int(a.x + 0.7f * R) + 1); ++x) Canvas::blend(cv.px(x, y), mix(c8(26, 22, 24), c8(255, 246, 214), on), 0.9f);
    if (on > 0.02f) glow(cv, {a.x, mouth}, std::max(6.0f, 2.6f * R), 0.8f * on, c8(255, 210, 130));
  }
  std::vector<Pipe> pipe_;
};

}  // namespace

std::unique_ptr<HeldTile> makeSceneTile(HeldPart part, float x, float y, float w, float h) { return std::make_unique<SceneTile>(std::move(part), x, y, w, h); }
std::unique_ptr<HeldTile> makePipesTile(HeldPart part, float x, float y, float w, float h) { return std::make_unique<PipesTile>(std::move(part), x, y, w, h); }

}  // namespace pajupilli
