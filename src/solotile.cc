// The solo singer (src/heldtile.h), in a concert gown or a tailcoat (the owner, 2026-12-25: "a solo singer needs a dress or a
// penguin-tuxedo"): standing in the room as the sound does, turned as it turns; the lungs lit in the chest, filled and emptied, the
// folds in the throat, the mouth by the vowel sung. No face besides: two closed lids.
// HeldFrame::v: 1 a woman, the pitch (MIDI; 0: no tone), the level (0 .. 1), the lungs (0 empty .. 1 full), the breath in (0 .. 1), the
// mouth's opening and its width (0 round .. 1 spread), turned down and to a side (radians), the arms' lift (0 .. 1), which singer.
#include <algorithm>
#include <cmath>

#include "heldtile.h"

namespace pajupilli {

using namespace video;

namespace {

constexpr float kPi = float(M_PI);

class SoloTile : public HeldTile {
 public:
  SoloTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)) {
    s_ = std::min(w / 1060, h / 1880);
    ox_ = x + 0.5f * w, oy_ = y + 0.5f * h + 0.5f * s_ * 1800;
    woman_ = !part_.frames.empty() && part_.frames[0].v.size() > 0 && part_.frames[0].v[0] > 0.5f;
    who_ = part_.frames.empty() || part_.frames[0].v.size() < 11 ? 0 : int(part_.frames[0].v[10]);
    for (const HeldFrame& f : part_.frames)
      if (f.v.size() > 1 && f.v[1] > 0) lo_ = std::min(lo_, f.v[1]), hi_ = std::max(hi_, f.v[1]);
    hi_ = std::max(hi_, lo_ + 5);
  }
  void drawStill(Canvas& cv) const override {
    const float X = (woman_ ? 430 : 300) * s_, Y = 46 * s_;
    for (int y = std::max(0, int(oy_ - 2.2f * Y)); y < std::min(cv.height(), int(oy_ + 2.2f * Y)); ++y)
      for (int x = std::max(0, int(ox_ - 2.2f * X)); x < std::min(cv.width(), int(ox_ + 2.2f * X)); ++x) {
        const float a = (float(x) - ox_) / X, b = (float(y) - oy_) / Y;
        Canvas::blend(cv.px(x, y), c8(0, 0, 0), 0.4f * std::exp(-1.3f * (a * a + b * b)));
      }
  }
  void draw(Canvas& cv, double t) const override {
    if (part_.frames.empty()) return;
    const float level = std::clamp(value(t, 2), 0.0f, 1.0f), lungs = std::clamp(value(t, 3), 0.0f, 1.0f), in = std::clamp(value(t, 4), 0.0f, 1.0f);
    const float down = value(t, 7), side = value(t, 8), arms = std::clamp(value(t, 9), 0.0f, 1.0f);
    Body b{side, down, 10 * lungs};
    if (woman_) gown(cv, b, arms);
    else tailcoat(cv, b, arms);
    const float note = value(t, 1), up = note > 0 ? std::clamp((note - lo_) / (hi_ - lo_), 0.0f, 1.0f) : 0;
    chest(cv, b, level, lungs, in, up);
    head(cv, b, t, level, in, up);
  }

 private:
  // The stance: the feet stand, what is higher leans with the turn; the chest lifts with the breath.
  struct Body { float side, down, lift; };
  Dot at(const Body& b, float x, float z) const {
    const float u = std::clamp(z / 1750, 0.0f, 1.0f), turn = 0.93f + 0.07f * std::cos(2 * b.side);
    return {ox_ + s_ * (x * turn + 70 * b.side * u * u), oy_ - s_ * (z + b.lift * std::clamp((z - 1000) / 300, 0.0f, 1.0f) - 34 * b.down * u * u)};
  }
  template <class Lit>
  void shape(Canvas& cv, const Body& b, const std::vector<Dot>& p, Rgb c, int smooth, Lit&& lit, float alpha = 1) const {
    std::vector<Dot> o;
    for (const Dot& d : p) o.push_back(at(b, d.x, d.y));
    if (smooth) o = smoothOutline(o, smooth);
    fillOutline(cv, o, 1.2f, [&](int x, int y, float cover, float d) {
      const float mx = (float(x) + 0.5f - ox_) / s_, mz = (oy_ - float(y) - 0.5f) / s_;
      Canvas::blend(cv.px(x, y), video::scale(c, lit(mx, mz) + 0.30f * std::exp(-std::max(0.0f, d) / (5 * s_ + 0.5f))), alpha * cover);
    });
  }
  static std::vector<Dot> both(const std::vector<Dot>& right) {  // (the right half given from the top down; the left its mirror)
    std::vector<Dot> o = right;
    for (size_t i = right.size(); i-- > 0;) o.push_back({-right[i].x, right[i].y});
    return o;
  }
  void limb(Canvas& cv, const Body& b, Dot a, Dot e, float r0, float r1, Rgb c) const {
    const Dot p = at(b, a.x, a.y), q = at(b, e.x, e.y);
    const float R0 = r0 * s_, R1 = r1 * s_, l = std::max(1e-3f, std::hypot(q.x - p.x, q.y - p.y)), nx = -(q.y - p.y) / l, ny = (q.x - p.x) / l;
    const float lx = nx * -0.6f + ny * -0.8f;  // (which of its sides is lit)
    const int x0 = std::max(0, int(std::min(p.x, q.x) - R0 - 2)), x1 = std::min(cv.width(), int(std::max(p.x, q.x) + R0) + 3), y0 = std::max(0, int(std::min(p.y, q.y) - R0 - 2)), y1 = std::min(cv.height(), int(std::max(p.y, q.y) + R0) + 3);
    for (int y = y0; y < y1; ++y)
      for (int x = x0; x < x1; ++x) {
        const float dx = float(x) + 0.5f - p.x, dy = float(y) + 0.5f - p.y, u = std::clamp((dx * (q.x - p.x) + dy * (q.y - p.y)) / (l * l), 0.0f, 1.0f), r = lerp(R0, R1, u);
        const float ex = dx - u * (q.x - p.x), ey = dy - u * (q.y - p.y), d = std::hypot(ex, ey), cover = std::clamp(r - d + 0.5f, 0.0f, 1.0f);
        if (cover > 0) Canvas::blend(cv.px(x, y), video::scale(c, 0.93f + 0.20f * lx * (ex * nx + ey * ny) / r - 0.10f * (d / r) * (d / r)), cover);
      }
  }
  // An arm: from the shoulder over the elbow to the hand; sleeve: cloth to the wrist, a white cuff.
  void arm(Canvas& cv, const Body& b, float w, Dot shoulder, Dot elbow, Dot hand, Rgb c, bool sleeve) const {
    const Rgb skin = kSkinTone;
    auto m = [&](Dot p) { return Dot{w * p.x, p.y}; };
    const float r = sleeve ? 1.35f : 1.0f;
    limb(cv, b, m(shoulder), m(elbow), 42 * r, 33 * r, c), limb(cv, b, m(elbow), m(hand), 33 * r, 22 * r, c);
    const Dot d{hand.x - elbow.x, hand.y - elbow.y};
    const float l = std::max(1.0f, std::hypot(d.x, d.y));
    const Dot e{d.x / l, d.y / l}, palm{hand.x + 38 * e.x, hand.y + 38 * e.y}, tips{hand.x + 105 * e.x, hand.y + 105 * e.y + 10};
    if (sleeve) limb(cv, b, m({hand.x - 6 * e.x, hand.y - 6 * e.y}), m({hand.x + 10 * e.x, hand.y + 10 * e.y}), 29, 28, c8(240, 240, 238));
    limb(cv, b, m(hand), m(palm), 20, 27, skin), limb(cv, b, m(palm), m(tips), 25, 10, skin);
  }

  void gown(Canvas& cv, const Body& b, float arms) const {
    static const Rgb kGowns[4] = {{126, 26, 48}, {24, 92, 82}, {42, 54, 122}, {104, 54, 112}};
    const Rgb silk = kGowns[size_t(who_) & 3];
    const float sway = 40 * b.side;
    // The skirt to the floor, its folds; the bodice; the shoulders bare.
    shape(cv, b, both({{88, 1130}, {104, 1060}, {150, 960}, {196, 780}, {250, 500}, {330, 180}, {410, 24}, {250, 6}, {90, 0}}), silk, 6, [&](float x, float z) {
      const float open = std::clamp((1120 - z) / 1120, 0.0f, 1.0f), a = x / (110 + 300 * open);
      return 1.02f - 0.26f * a + 0.17f * open * std::sin(15 * a + 1.1f * std::sin(4 * open) + 0.02f * sway) + 0.07f * open * std::sin(37 * a + 2 * open);
    });
    shape(cv, b, both({{46, 1468}, {110, 1434}, {168, 1408}, {182, 1376}, {166, 1330}, {0, 1310}}), kSkinTone, 5, [](float x, float) { return 0.97f - 0.0007f * x; });
    limb(cv, b, {0, 1400}, {0, 1510}, 50, 44, video::scale(kSkinTone, 0.84f));
    shape(cv, b, {{-146, 1352}, {-84, 1386}, {-40, 1376}, {0, 1346}, {40, 1376}, {84, 1386}, {146, 1352}, {142, 1270}, {112, 1190}, {90, 1120}, {0, 1100}, {-90, 1120}, {-112, 1190}, {-142, 1270}}, silk, 5,
          [&](float x, float z) { return 1.12f - 0.0021f * x + 0.10f * std::exp(-0.0006f * (z - 1310) * (z - 1310)) + 0.05f * std::sin(0.11f * x); });
    shape(cv, b, {{-92, 1128}, {92, 1128}, {90, 1100}, {-90, 1100}}, c8(224, 196, 134), 0, [](float x, float) { return 0.95f - 0.001f * x + 0.10f * std::sin(0.35f * x); });
    // (a necklace)
    for (int i = -6; i <= 6; ++i) { const float u = float(i) / 6; const Dot p = at(b, 62 * u, 1440 - 34 * (1 - u * u)); cv.disc(p.x, p.y, 5.0f * s_, c8(255, 250, 236), c8(206, 196, 176), 1); }
    // The hands clasped before her in the soft passages, opened to the hall in the loud ones.
    for (float w : {-1.0f, 1.0f}) {
      const Dot elbow{lerp(216, 262, arms), lerp(1140, 1172, arms)}, hand{lerp(52, 372, arms), lerp(1072, 1226, arms)};
      arm(cv, b, w, {166, 1372}, elbow, hand, kSkinTone, false);
    }
  }

  void tailcoat(Canvas& cv, const Body& b, float arms) const {
    const Rgb black = c8(52, 54, 63), satin = c8(88, 91, 104), white = c8(244, 243, 238);
    auto cloth = [](float x, float z) { return 0.96f - 0.0007f * x + 0.03f * std::sin(0.012f * z); };
    // The tails hang behind the legs, swinging a little against the turn.
    const float swing = -46 * b.side;
    shape(cv, b, {{-150, 1010}, {150, 1010}, {158 + 0.6f * swing, 700}, {112 + swing, 430}, {52 + swing, 440}, {18, 900}, {-18, 900}, {-52 + swing, 440}, {-112 + swing, 430}, {-158 + 0.6f * swing, 700}}, video::scale(black, 0.80f), 4, cloth);
    for (float w : {-1.0f, 1.0f}) {
      shape(cv, b, {{w * 4, 960}, {w * 138, 980}, {w * 132, 700}, {w * 108, 400}, {w * 96, 60}, {w * 26, 60}, {w * 22, 420}}, black, 4, [&](float x, float) { const float a = (x * w - 72) / 60; return 0.92f + 0.16f * std::exp(-7 * a * a); });
      shape(cv, b, {{w * 16, 62}, {w * 98, 64}, {w * 134, 22}, {w * 132, 0}, {w * 22, 0}}, c8(30, 30, 36), 4, [&](float x, float z) { return 1.0f + 2.2f * std::exp(-0.004f * (z - 38) * (z - 38) - 0.0012f * (x * w - 70) * (x * w - 70)); });
    }
    limb(cv, b, {0, 1420}, {0, 1530}, 58, 54, video::scale(kSkinTone, 0.84f));
    // The coat, cut away at the waist; the white waistcoat and shirt in its front; the lapels' satin.
    shape(cv, b, both({{58, 1472}, {150, 1444}, {222, 1404}, {226, 1330}, {196, 1180}, {172, 1040}, {150, 985}, {100, 962}, {60, 990}, {0, 1000}}), black, 4, cloth);
    shape(cv, b, both({{50, 1474}, {74, 1400}, {80, 1250}, {76, 1100}, {58, 978}, {30, 950}, {0, 978}}), white, 3, [](float x, float z) { return 0.99f - 0.0010f * x + (z < 1205 ? -0.07f + 0.02f * std::sin(0.4f * (x + z)) : 0.0f); });
    shape(cv, b, {{-80, 1262}, {0, 1150}, {80, 1262}, {76, 1236}, {0, 1118}, {-76, 1236}}, c8(206, 205, 200), 0, [](float, float) { return 1.0f; });
    for (float w : {-1.0f, 1.0f}) shape(cv, b, {{w * 56, 1474}, {w * 92, 1452}, {w * 150, 1330}, {w * 104, 1306}, {w * 78, 1110}, {w * 70, 1262}, {w * 62, 1400}}, satin, 0, [&](float x, float z) { return 0.92f + 0.35f * std::exp(-0.0016f * std::pow(x * w - 96 + 0.12f * (1330 - z), 2.0f)); });
    for (float z : {1300.0f, 1360.0f, 1165.0f, 1100.0f, 1040.0f}) { const Dot p = at(b, 0, z); cv.disc(p.x, p.y, 5 * s_, c8(255, 255, 252), c8(178, 176, 170), 1); }
    // (the wing collar and the white tie)
    shape(cv, b, both({{54, 1512}, {60, 1470}, {24, 1452}, {0, 1462}}), white, 0, [](float x, float) { return 1.0f - 0.001f * x; });
    for (float w : {-1.0f, 1.0f}) shape(cv, b, {{w * 4, 1470}, {w * 58, 1494}, {w * 64, 1464}, {w * 58, 1436}, {w * 4, 1458}}, c8(255, 255, 252), 3, [&](float x, float) { return 0.90f + 0.0014f * x * w; });
    const Dot k = at(b, 0, 1464);
    cv.disc(k.x, k.y, 11 * s_, c8(255, 255, 252), c8(214, 213, 208), 1);
    // One hand on the coat's front when soft, both arms opened when loud.
    for (float w : {-1.0f, 1.0f}) {
      const Dot elbow{lerp(262, 306, arms), lerp(1126, 1164, arms)}, hand = w < 0 ? Dot{lerp(250, 418, arms), lerp(880, 1208, arms)} : Dot{lerp(120, 418, arms), lerp(1130, 1208, arms)};
      arm(cv, b, w, {196, 1372}, elbow, hand, black, true);
    }
  }

  // The lungs through the cloth, a soft light as high as they are full, warmer the more they press; the folds in the throat.
  void chest(Canvas& cv, const Body& b, float level, float lungs, float in, float up) const {
    const Rgb air = mix(c8(150, 200, 232), c8(255, 196, 108), ease(1.4f * level + 0.15f - in));
    for (float w : {-1.0f, 1.0f}) {
      const Dot c = at(b, w * 70, 1262);
      const float X = (44 + 8 * lungs) * s_, Y = (104 + 16 * lungs) * s_;
      for (int y = std::max(0, int(c.y - Y - 2)); y < std::min(cv.height(), int(c.y + Y) + 3); ++y)
        for (int x = std::max(0, int(c.x - X - 2)); x < std::min(cv.width(), int(c.x + X) + 3); ++x) {
          const float v = (float(y) + 0.5f - c.y) / Y, u = (float(x) + 0.5f - c.x) / (X * (0.66f + 0.34f * std::clamp(0.5f + 0.8f * v, 0.0f, 1.0f))), q = std::hypot(u, v);
          if (q >= 1.05f) continue;
          const float cover = std::clamp((1.04f - q) * 9, 0.0f, 1.0f), full = std::clamp((v - (1 - 2 * lungs)) * 7 + 0.5f, 0.0f, 1.0f), rim = std::exp(-60 * (q - 0.96f) * (q - 0.96f));
          Canvas::blend(cv.px(x, y), air, cover * ((0.10f + 0.46f * std::max(level, 0.5f * in)) * full + 0.22f * rim));
        }
    }
    // (the folds: apart in the breath, together and trembling when they sound, stretched thin for the high notes)
    const Dot g = at(b, 0, 1468 + (woman_ ? 6.0f : 30.0f));
    const float R = 25 * s_;
    glow(cv, g, 2.0f * R, 0.55f * level, c8(255, 206, 128));
    cv.disc(g.x, g.y, R, c8(108, 46, 46), c8(70, 26, 30), 0.88f);
    const float open = 0.10f + 0.62f * in + 0.10f * (1 - level);
    for (float w : {-1.0f, 1.0f}) {
      Veil v(cv);
      const Dot back{g.x + w * open * R, g.y + 0.72f * R}, front{g.x + w * 0.06f * R, g.y - 0.74f * R};
      const float r = std::max(0.8f, (0.17f - 0.05f * up) * R + 0.05f * R * level);
      v.segment(front, back, r + 1, [&](float d2, float) { return std::clamp(r - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
      v.apply([&](float* p, float m) { Canvas::blend(p, mix(c8(232, 196, 178), c8(255, 236, 190), level), 0.95f * m); });
    }
  }

  void head(Canvas& cv, const Body& b, double t, float level, float in, float up) const {
    const float turn = 34 * std::sin(1.5f * b.side), nod = 26 * std::sin(b.down), z = woman_ ? 1602.0f : 1632.0f;
    const Rgb hair = woman_ ? kHair[size_t(who_) & 3] : mix(kHair[size_t(who_ + 1) & 3], c8(40, 34, 34), 0.45f);
    auto oval = [&](float x, float dz, float rx, float ry, Rgb c, float shade, float alpha) {
      const Dot p = at(b, x, z + dz);
      const float X = std::max(0.4f, rx * s_), Y = std::max(0.4f, ry * s_);
      for (int py = std::max(0, int(p.y - Y - 2)); py < std::min(cv.height(), int(p.y + Y) + 3); ++py)
        for (int px = std::max(0, int(p.x - X - 2)); px < std::min(cv.width(), int(p.x + X) + 3); ++px) {
          const float u = (float(px) + 0.5f - p.x) / X, v = (float(py) + 0.5f - p.y) / Y, r = std::hypot(u, v), slope = r > 1e-3f ? std::hypot(u / X, v / Y) / r : 1 / X, cover = std::clamp(0.5f + (1 - r) / slope, 0.0f, 1.0f);
          if (cover > 0) Canvas::blend(cv.px(px, py), video::scale(c, 1.04f - shade * (0.55f * u + 0.35f * v + 0.45f * r * r)), alpha * cover);
        }
    };
    if (woman_) oval(-0.9f * turn, 118, 46, 40, video::scale(hair, 0.95f), 0.3f, 1);  // (the hair put up)
    oval(-0.35f * turn, 26, woman_ ? 92 : 84, woman_ ? 112 : 104, hair, 0.28f, 1);
    if (!woman_) for (float w : {-1.0f, 1.0f}) oval(w * 80 - 0.2f * turn, -6, 13, 24, video::scale(kSkinTone, 0.92f), 0.2f, 1);
    oval(0.30f * turn, -6 - 0.5f * nod, 74, 100, mix(kSkinTone, c8(255, 226, 184), 0.25f * level), 0.24f, 1);
    if (woman_) for (float w : {-1.0f, 1.0f}) oval(w * 78 - 0.1f * turn, -42, 6, 9, c8(250, 240, 210), 0.4f, 1);
    // (the lids and the brows, raised with the high notes)
    for (float w : {-1.0f, 1.0f}) {
      auto arc = [&](float dz, float half, float bend, float r, Rgb c, float alpha) {
        Veil v(cv);
        const float R = std::max(0.6f, r * s_);
        for (int i = 0; i < 6; ++i) {
          const float a = float(i) / 3 - 1, e = float(i + 1) / 3 - 1, x = 0.55f * turn + w * 31;
          const Dot p = at(b, x + half * a, z + dz - 0.7f * nod + bend * (1 - a * a)), q = at(b, x + half * e, z + dz - 0.7f * nod + bend * (1 - e * e));
          v.segment(p, q, R + 1, [&](float d2, float) { return std::clamp(R - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
        }
        v.apply([&](float* p, float m) { Canvas::blend(p, c, alpha * m); });
      };
      arc(14, 15, -6, woman_ ? 2.6f : 2.0f, c8(62, 40, 36), 0.85f);
      arc(34 + 7 * up * level, 18, 6, 2.6f, mix(hair, kSkinTone, 0.25f), 0.75f);
    }
    oval(0.62f * turn, -18 - 0.8f * nod, 7, 5, video::scale(kSkinTone, 0.86f), 0, 0.6f);
    // The mouth.
    const float wide = std::clamp(value(t, 6), 0.0f, 1.0f), open = std::max(std::clamp(value(t, 5), 0.0f, 1.0f) * (0.75f + 0.35f * level), 0.35f * in), mw = lerp(20, 13 + 17 * wide, ease(3 * open)), mh = 1.4f + 27 * open, mx = 0.60f * turn;
    const Rgb lip = woman_ ? c8(184, 62, 70) : c8(178, 104, 92);
    oval(mx, -50 - 0.8f * nod - 0.4f * mh, mw + 5.5f, mh + 6, lip, 0.15f, 0.95f);
    if (open > 0.02f) {
      oval(mx, -50 - 0.8f * nod - 0.4f * mh, mw, mh, c8(66, 20, 24), -0.2f, 1);
      if (open > 0.35f) oval(mx, -50 - 0.8f * nod - 0.4f * mh + 0.70f * mh, 0.62f * mw, 0.16f * mh, c8(244, 240, 230), 0, 0.9f);  // (the upper teeth)
    }
    glow(cv, at(b, mx, z - 55), 80 * s_, 0.42f * level, c8(255, 206, 128));
  }

  static constexpr Rgb kSkinTone{230, 192, 162};
  static constexpr Rgb kHair[4] = {{74, 44, 30}, {40, 32, 32}, {150, 100, 54}, {112, 52, 32}};
  float s_ = 1, ox_ = 0, oy_ = 0, lo_ = 127, hi_ = 0;
  bool woman_ = true;
  int who_ = 0;
};

}  // namespace

std::unique_ptr<HeldTile> makeSoloTile(HeldPart part, float x, float y, float w, float h) { return std::make_unique<SoloTile>(std::move(part), x, y, w, h); }

}  // namespace pajupilli
