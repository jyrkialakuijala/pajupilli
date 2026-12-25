// The free reeds (src/heldtile.h): the accordion and the bandoneon, seen from the hall, and the harmonica, seen as its player has it.
#include <algorithm>
#include <cmath>

#include "heldtile.h"

namespace pajupilli {

using namespace video;

namespace {

constexpr float kPi = float(M_PI);
const Rgb kPush = c8(255, 206, 122), kPull = c8(132, 186, 226);  // (the air: out of the bellows or the mouth, and in)

float peakOf(const std::vector<HeldFrame>& F, size_t k) {
  std::vector<float> all;
  for (const HeldFrame& f : F)
    if (k < f.v.size() && std::fabs(f.v[k]) > 1) all.push_back(std::fabs(f.v[k]));
  if (all.empty()) return 1;
  const auto at = all.begin() + long((all.size() - 1) * 97 / 100);
  std::nth_element(all.begin(), at, all.end());
  return std::max(1.0f, *at);
}

// A panel through its corners, lit from above.
void panel(const Stage& st, Canvas& cv, const std::vector<V3>& p, Rgb c, float gloss, float alpha = 1, int smooth = 0) {
  std::vector<Dot> o;
  for (V3 q : p) o.push_back(st.at(q));
  if (smooth) o = smoothOutline(o, smooth);
  float y0 = 1e9f, y1 = -1e9f;
  for (const Dot& d : o) y0 = std::min(y0, d.y), y1 = std::max(y1, d.y);
  fillOutline(cv, o, 1.2f, [&](int x, int y, float cover, float d) {
    const float a = 2 * (float(y) + 0.5f - y0) / std::max(1.0f, y1 - y0) - 1;
    const float edge = 1 + 0.22f * std::exp(-std::max(0.0f, d) / 1.6f);
    Canvas::blend(cv.px(x, y), mix(video::scale(c, edge * (1.08f - 0.16f * (a + 1))), c8(255, 246, 230), gloss * std::exp(-9 * (a + 0.62f) * (a + 0.62f))), alpha * cover);
  });
}

bool sharp(int k) { const int pc = ((k % 12) + 12) % 12; return pc == 1 || pc == 3 || pc == 6 || pc == 8 || pc == 10; }

class BellowsTile : public HeldTile {
 public:
  BellowsTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)), tango_(part_.name == "bandoneon"), stage_(4.0f, 3500.0f) {
    float most = 0.25f;  // (as large as its widest in the piece lets it be)
    for (const HeldFrame& f : part_.frames)
      if (!f.v.empty()) most = std::max(most, std::min(1.0f, f.v[0]));
    if (tango_) stage_.fit(x, y, w, h, -(290 + 300 * most), -290, 290 + 300 * most, 210);
    else stage_.fit(x, y, w, h, -385, -310, 260 + 250 * most, 320);
    peak_ = peakOf(part_.frames, 2);
    down_.assign(size_t(128), {});
    for (const HeldNote& n : part_.notes)
      if (n.key >= 0 && n.key < 128) down_[size_t(n.key)].push_back({n.t, n.off < 0 ? n.t + 3600 : n.off});
  }
  void drawStill(Canvas& cv) const override { stage_.shadow(cv, {tango_ ? 0.0f : 60.0f, 0, tango_ ? -262.0f : -300.0f}, tango_ ? 420 : 330, 300, 0.3f); }
  void draw(Canvas& cv, double t) const override {
    const float open = std::clamp(value(t, 0), 0.0f, 1.0f), air = std::min(1.2f, std::fabs(value(t, 2)) / peak_);
    const Rgb wind = value(t, 1) >= 0 ? kPush : kPull;
    (tango_ ? bandoneon(cv, t, open, air, wind) : accordion(cv, t, open, air, wind));
  }

 private:
  struct Held { double on, off; };
  float pressed(int key, double t) const {
    if (key < 0 || key > 127) return 0;
    const auto& d = down_[size_t(key)];
    const auto it = std::upper_bound(d.begin(), d.end(), t, [](double v, const Held& h) { return v < h.on; });
    if (it == d.begin()) return 0;
    const Held& h = *(it - 1);
    return t < h.off ? ease(float(t - h.on) / 0.03f + 0.3f) : 1 - ease(float(t - h.off) / 0.07f);
  }
  // The folds between two edges, each from its top to its foot.
  void folds(Canvas& cv, const Carried& at, V3 t0, V3 b0, V3 t1, V3 b1, int n, float sag, float air, Rgb wind, Rgb cloth) const {
    auto edge = [&](V3 a, V3 b, float u, float w) { V3 p = lerp3(a, b, u); p.z -= sag * 4 * u * (1 - u) * w; return p; };
    for (int i = 0; i < 2 * n; ++i) {
      const float u0 = float(i) / float(2 * n), u1 = float(i + 1) / float(2 * n);
      const float o0 = i & 1 ? 9.0f : 0.0f, o1 = i & 1 ? 0.0f : 9.0f;  // (the ridges stand out)
      const V3 a = edge(t0, t1, u0, 1), b = edge(t0, t1, u1, 1), c = edge(b0, b1, u1, 1), d = edge(b0, b1, u0, 1);
      const float deep = i & 1 ? 0.70f : 1.12f;
      const Rgb lit = mix(video::scale(cloth, deep), wind, (i & 1 ? 0.62f : 0.22f) * std::min(1.0f, air));
      panel(stage_, cv, {at(a + V3{0, o0, o0}), at(b + V3{0, o1, o1}), at(c + V3{0, o1, -o1}), at(d + V3{0, o0, -o0})}, lit, 0.06f);
    }
    for (int i = 1; i < n; ++i) {  // (the metal corners)
      const float u = float(i) / float(n);
      stage_.ball(cv, at(edge(t0, t1, u, 1) + V3{0, 9, 6}), 4.5f, c8(208, 206, 200), 0.6f), stage_.ball(cv, at(edge(b0, b1, u, 1) + V3{0, 9, -6}), 4.5f, c8(208, 206, 200), 0.4f);
    }
  }
  static V3 lerp3(V3 a, V3 b, float u) { return a + u * (b - a); }

  void accordion(Canvas& cv, double t, float open, float air, Rgb wind) const {
    const Carried at(poseAt(t));
    const Rgb red = c8(136, 28, 36), ivory = c8(240, 234, 218), black = c8(34, 30, 34), chrome = c8(202, 204, 208);
    constexpr float kHigh = 235;
    // (the left hand's box swings out about its foot, the bellows fanning open more at the top)
    const float lean = 0.05f + 0.30f * open, x1 = -40 + 70 + 175 * open;
    const V3 foot{x1, 0, -kHigh}, along{std::sin(lean), 0, std::cos(lean)}, out{std::cos(lean), 0, -std::sin(lean)};
    folds(cv, at, {-40, 0, kHigh - 8}, {-40, 0, -kHigh + 8}, foot + (2 * kHigh - 8) * along, foot + 8 * along, 15, -10 - 16 * open, air, wind, c8(66, 40, 46));
    // The bass box and its buttons, a column each fifth.
    auto box = [&](float u, float v) { return at(foot + u * out + v * along); };
    panel(stage_, cv, {box(0, 0), box(0, 470), box(16, 478), box(128, 462), box(140, 440), box(140, 30), box(128, 8), box(16, -8)}, red, 0.30f);
    panel(stage_, cv, {box(10, 8), box(10, 464), box(15, 464), box(15, 8)}, chrome, 0.3f);
    panel(stage_, cv, {box(38, 48), box(38, 424), box(46, 432), box(110, 424), box(118, 414), box(118, 56), box(110, 46), box(46, 40)}, video::scale(red, 0.62f), 0.12f);
    for (int row = 0; row < 15; ++row)
      for (int c = 0; c < 4; ++c) {
        const int pc = ((row - 7) * 7 % 12 + 120) % 12;
        float lit = 0;
        if (c == 1)
          for (int k = 24 + pc; k < 48; k += 12) lit = std::max(lit, std::abs(row - 7) <= 5 || row == 13 ? pressed(k, t) : 0.0f);
        const V3 p = box(50 + 19.0f * float(c), 64 + 24.5f * float(row) - 4.0f * float(c));
        stage_.ball(cv, p, 6.2f, mix(c == 1 && pc == 0 ? c8(216, 192, 140) : ivory, c8(255, 196, 96), lit), 0.5f);
        stage_.flash(cv, p, 20, 0.8f * lit);
      }
    // (the strap over the hand)
    stage_.rod(cv, box(134, 60), box(134, 420), 9, 9, c8(44, 32, 30), 0.12f);
    // The treble side: its grille and register switches, the keyboard down its edge, low notes at the top.
    auto tr = [&](float x, float z) { return at({x, 6, z}); };
    panel(stage_, cv, {tr(-222, 220), tr(-210, 246), tr(-52, 246), tr(-36, 232), tr(-36, -232), tr(-52, -246), tr(-210, -246), tr(-222, -220)}, red, 0.30f);
    panel(stage_, cv, {tr(-46, 238), tr(-41, 238), tr(-41, -238), tr(-46, -238)}, chrome, 0.3f);
    panel(stage_, cv, {tr(-150, 190), tr(-138, 214), tr(-80, 220), tr(-66, 206), tr(-66, -206), tr(-80, -220), tr(-138, -214), tr(-150, -190)}, video::scale(red, 0.55f), 0.1f);
    for (int i = 0; i < 11; ++i) {  // (the grille's slots, the reeds' light behind)
      const float z = 180 - 36.0f * float(i);
      stage_.rod(cv, tr(-140, z - 9), tr(-76, z + 9), 4.2f, 4.2f, mix(c8(24, 14, 16), wind, 0.75f * std::min(1.0f, air)), 0);
    }
    for (int i = 0; i < 5; ++i) stage_.rod(cv, tr(-171, 72 - 36.0f * float(i)), tr(-171, 50 - 36.0f * float(i)), 5.5f, 5.5f, i == 2 ? c8(228, 206, 150) : c8(38, 34, 38), 0.4f);
    const int lo = 53, hi = 93;  // (F3 .. A6, 41 keys)
    int whites = 0;
    for (int k = lo; k <= hi; ++k) whites += !sharp(k);
    const float step = 476.0f / float(whites);
    for (int pass = 0; pass < 2; ++pass) {
      float z = 238;
      for (int k = lo; k <= hi; ++k) {
        const bool s = sharp(k);
        const float zt = s ? z + 0.30f * step : z, zb = s ? z - 0.30f * step : z - step;
        if (!s) z -= step;
        if (s != (pass == 1)) continue;
        float d = pressed(k, t);
        for (int far = k + 12; k > hi - 12 && far <= 108; far += 12) d = std::max(d, pressed(far, t));
        for (int far = k - 12; k < lo + 12 && far >= 48; far -= 12) d = std::max(d, pressed(far, t));
        const float x0 = s ? -290.0f : -336.0f, x1k = -206;
        const V3 in{0, -7 * d, 0};
        panel(stage_, cv, {at(V3{x0, s ? 16.0f : 8.0f, zt - 0.8f} + in), at(V3{x1k, s ? 16.0f : 8.0f, zt - 0.8f} + in), at(V3{x1k, s ? 16.0f : 8.0f, zb + 0.8f} + in), at(V3{x0, s ? 16.0f : 8.0f, zb + 0.8f} + in)},
              mix(s ? black : ivory, c8(246, 178, 82), (s ? 0.85f : 0.75f) * d), s ? 0.25f : 0.05f);
      }
    }
  }

  void bandoneon(Canvas& cv, double t, float open, float air, Rgb wind) const {
    const Carried at(poseAt(t));
    const Rgb black = c8(38, 33, 35), pearl = c8(238, 232, 218), nickel = c8(202, 202, 198);
    // (on the knee: the ends sink as it opens)
    const float half = 38 + 285 * open, lean = 0.04f + 0.42f * open;
    V3 foot[2], along[2], out[2];
    for (int i = 0; i < 2; ++i) {
      const float s = i ? 1.0f : -1.0f;
      along[i] = {-s * -std::sin(lean), 0, std::cos(lean)}, out[i] = {s * std::cos(lean), 0, -std::sin(lean)};
      foot[i] = {s * half, 0, -170 - 70 * open * open};
    }
    folds(cv, at, foot[0] + 232 * along[0], foot[0] + 8 * along[0], foot[1] + 232 * along[1], foot[1] + 8 * along[1], 18, -46 - 120 * open * open, air, wind, c8(74, 56, 50));
    for (int i = 0; i < 2; ++i) {
      auto box = [&](float u, float v) { return at(foot[i] + u * out[i] + v * along[i] + V3{0, 6, 0}); };
      panel(stage_, cv, {box(0, -4), box(0, 244), box(12, 250), box(150, 250), box(162, 240), box(162, 0), box(150, -10), box(12, -10)}, black, 0.38f);
      panel(stage_, cv, {box(6, 2), box(6, 238), box(10, 238), box(10, 2)}, nickel, 0.3f);
      // (the fretwork over the reeds, their light)
      for (int r = 0; r < 5; ++r)
        for (int c = 0; c < 2; ++c) {
          const V3 p = box(28 + 20.0f * float(c), 40 + 40.0f * float(r));
          const Dot o = stage_.at(p);
          const float R = 7.5f * stage_.size(p);
          cv.disc(o.x, o.y, R, mix(c8(18, 14, 14), wind, 0.8f * std::min(1.0f, air)), mix(c8(26, 20, 18), wind, 0.6f * std::min(1.0f, air)), 1);
        }
      // (its buttons: the left hand's 33 under C4, the right hand's 38 from there up)
      const int from = i ? 60 : 36, n = i ? 38 : 33;
      for (int b = 0; b < n; ++b) {
        const int k = from + b;
        float d = pressed(k, t);
        if (i == 0) d = k < 60 ? d : 0;
        if (i == 1 && k == from + n - 1)
          for (int far = k + 1; far < 109; ++far) d = std::max(d, pressed(far, t));
        const V3 p = box(80 + 17.5f * float(b % 5), 22 + 26.5f * float(b / 5) + 3.6f * float(b % 5)) + V3{0, 10 - 6 * d, 0};
        stage_.ball(cv, p, 7.2f, mix(pearl, c8(255, 190, 90), d), 0.5f);
        stage_.flash(cv, p, 22, 0.85f * d);
      }
      stage_.rod(cv, box(168, 34), box(168, 206), 10, 10, c8(78, 50, 38), 0.15f);
    }
  }

  bool tango_;
  Stage stage_;
  float peak_ = 1;
  std::vector<std::vector<Held>> down_;
};

class HarmonicaTile : public HeldTile {
 public:
  HarmonicaTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)), stage_(12.0f, 1200.0f) {
    for (const HeldFrame& f : part_.frames)
      if (!f.v.empty()) { holes_ = std::clamp(int(f.v[0]), 1, 16); break; }
    long_ = holes_ > 10 ? 187 : 101;
    stage_.fit(x, y, w, h, -0.5f * long_ - 72, -86, 0.5f * long_ + 72, 84);
    peak_ = peakOf(part_.frames, 1);
    float lo = 1e9f, hi = 0;
    for (const HeldFrame& f : part_.frames)
      if (f.v.size() > 2 && f.v[2] > 0) lo = std::min(lo, f.v[2]), hi = std::max(hi, f.v[2]);
    shut_ = lo, wide_ = std::max(hi, lo + 1e-4f);
  }
  void draw(Canvas& cv, double t) const override {
    const Carried at(poseAt(t));
    const float breath = std::clamp(value(t, 1) / peak_, -1.2f, 1.2f), cup = std::clamp((value(t, 2) - shut_) / (wide_ - shut_), 0.0f, 1.0f), slide = holes_ > 10 ? value(t, 3) : 0;
    const Rgb wind = breath >= 0 ? kPush : kPull;
    const float level = std::min(1.0f, std::pow(std::fabs(breath), 0.7f)), hx = 0.5f * long_;
    // The hands behind it, opening like a door.
    for (int i = 0; i < 2; ++i) {
      const float s = i ? 1.0f : -1.0f, turn = (i ? 0.15f + 1.0f * cup : 0.12f + 0.25f * cup);
      for (int k = 0; k < 4; ++k) {
        const float z = 30 - 19.0f * float(k), l = (k == 0 ? 58.0f : k == 3 ? 54.0f : 66.0f) + (hx > 80 ? 26 : 0);
        const V3 knuckle{s * (hx + 14), -26, z - 6}, tip = knuckle + V3{-s * l * std::cos(turn), -16 - l * std::sin(turn), 5 + 24 * std::sin(turn)};
        fingerOn(cv, stage_.at(at(tip)), stage_.at(at(knuckle + V3{s * 22, 0, -8})), 9.5f * stage_.scale(), 0.70f, 0.35f);
      }
    }
    if (level > 0.02f) stage_.flash(cv, at({0, -30, 0}), 0.55f * long_, (0.10f + 0.28f * cup) * level, wind);  // (the sound out between them)
    // The covers, the comb with its holes.
    const Rgb chrome = c8(204, 208, 216), comb = holes_ > 10 ? c8(44, 40, 42) : c8(150, 92, 52);
    auto p = [&](float x, float y, float z) { return at({x, y, z}); };
    panel(stage_, cv, {p(-hx, 0, 13), p(-hx + 5, -20, 17), p(hx - 5, -20, 17), p(hx, 0, 13), p(hx, 6, 6), p(-hx, 6, 6)}, chrome, 0.55f);
    panel(stage_, cv, {p(-hx, 6, -6), p(hx, 6, -6), p(hx, 0, -13), p(-hx, 0, -13)}, video::scale(chrome, 0.72f), 0.25f);
    panel(stage_, cv, {p(-hx - 2, 8, 6.5f), p(hx + 2, 8, 6.5f), p(hx + 2, 8, -6.5f), p(-hx - 2, 8, -6.5f)}, comb, 0.10f);
    if (holes_ > 10) {  // (the slide's button)
      const float in = 7 * std::clamp(slide, 0.0f, 1.0f);
      stage_.rod(cv, p(hx, 6, 0), p(hx + 13 - in, 6, 0), 3.2f, 3.2f, chrome, 0.5f);
      stage_.ball(cv, p(hx + 15 - in, 6, 0), 5.5f, mix(chrome, c8(255, 214, 140), 0.6f * std::clamp(slide, 0.0f, 1.0f)), 0.6f);
    }
    const float step = (long_ - 12) / float(holes_), run = float(std::fmod(t, 100.0));
    for (int h = 0; h < holes_; ++h) {
      const float x = -hx + 6 + (float(h) + 0.5f) * step, on = std::clamp(value(t, size_t(4 + h)), 0.0f, 1.0f) * level, r = 0.33f * step;
      panel(stage_, cv, {p(x - r, 9, 4.6f), p(x + r, 9, 4.6f), p(x + r, 9, -4.6f), p(x - r, 9, -4.6f)}, mix(c8(16, 13, 13), wind, std::min(1.0f, 1.1f * on)), 0);
      if (on < 0.03f) continue;
      stage_.flash(cv, p(x, 9, 0), 13, 0.7f * on, wind);
      for (int k = 0; k < 3; ++k) {  // (the breath: motes going into the hole as it is blown, out of it as it is drawn)
        float u = std::fmod(1.7f * run + float(k) / 3, 1.0f);
        if (breath >= 0) u = 1 - u;
        const V3 q = p(x + 2.5f * std::sin(9 * u + float(h)), 14, -13 - 48 * u);
        stage_.flash(cv, q, 4.5f, 0.75f * on * std::sin(kPi * u), wind);
      }
    }
    // (the thumbs before it)
    for (int i = 0; i < 2; ++i) {
      const float s = i ? 1.0f : -1.0f;
      fingerOn(cv, stage_.at(p(s * (hx - 13), 14, -14)), stage_.at(p(s * (hx + 40), 6, -52)), 10 * stage_.scale(), 0.95f, 0.5f);
    }
  }

 private:
  Stage stage_;
  int holes_ = 10;
  float long_ = 101, peak_ = 1, shut_ = 0, wide_ = 1;
};

}  // namespace

std::unique_ptr<HeldTile> makeBellowsTile(HeldPart part, float x, float y, float w, float h) {
  if (part.name.find("harmonica") != std::string::npos) return std::make_unique<HarmonicaTile>(std::move(part), x, y, w, h);
  return std::make_unique<BellowsTile>(std::move(part), x, y, w, h);
}

}  // namespace pajupilli
