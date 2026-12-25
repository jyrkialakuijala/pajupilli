// The tonewheel organ and its rotary speakers (src/heldtile.h): the console with its drawbars, its two manuals, its pedals, the swell
// pedal and the speed switch; round it the cabinets where the listener has them (src/tonewheel.cc: the middle one in front, which plays
// mostly the upper manual; left and right the lower; the one behind the pedals), each cut open: the horn above with its dummy bell, the
// drum below with its scoop, at the angles that are heard. A light trails behind each, the longer the faster; it glows as loudly as it
// plays.
//
// HeldFrame::v (TonewheelPlayer::heldNow): the cabinets' number; 0 slow, 1 fast, 2 stopped; the swell; 9 + 9 + 2 drawbars (0 .. 8);
// then for each cabinet its place (m, towards the listener and to the left) and its facing (rad), the horn's angle, the drum's (rad,
// from its facing to the left), their speeds (Hz, the drum's negative: it turns the other way), their levels.
// HeldNote::key: the key + 256 x its division (0 the upper manual, 1 the lower, 2 the pedals).
#include <algorithm>
#include <cmath>

#include "heldtile.h"

namespace pajupilli {

using namespace video;

namespace {

constexpr float kPi = float(M_PI);
constexpr size_t kHead = 23, kEach = 9;
enum { kX, kY, kFacing, kHornAt, kDrumAt, kHornHz, kDrumHz, kHornLevel, kDrumLevel };

const Rgb kWalnut = c8(104, 66, 42), kInside = c8(30, 24, 22), kAmber = c8(255, 204, 122), kTeal = c8(126, 190, 210);

class LeslieTile : public HeldTile {
 public:
  LeslieTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)) {
    s_ = std::min(w / 80, h / 100), ox_ = x + 0.5f * w, oy_ = y + 0.5f * h;
    for (const HeldFrame& f : part_.frames)
      if (f.v.size() >= kHead) n_ = std::max(n_, std::min({4, int(f.v[0]), int((f.v.size() - kHead) / kEach)}));
    struct Spot { float x, z, h; };
    static const Spot kSpots[5][4] = {{}, {{0, -25, 47}}, {{-20, -25, 45}, {20, -25, 45}}, {{0, -27, 43}, {-27, 19, 32}, {27, 19, 32}}, {{0, -33, 32}, {-27, 0.5f, 32}, {27, 0.5f, 32}, {0, 34, 30}}};
    organ_ = n_ == 4 ? Box{0, 0.5f, 26.5f, 31} : n_ == 3 ? Box{0, 20, 26.5f, 31} : n_ ? Box{0, 25, 50, 44} : Box{0, 0, 76, 70};
    const HeldFrame* first = nullptr;
    for (const HeldFrame& f : part_.frames)
      if (f.v.size() >= kHead + size_t(n_) * kEach) { first = &f; break; }
    for (int c = 0; c < n_; ++c) {
      const Spot& q = kSpots[n_][c];
      Cabinet k{Stage(15, 9000), first ? first->v[kHead + size_t(c) * kEach + kFacing] : 0, 1, 1};
      const float hh = q.h * s_, ww = 0.80f * hh;
      k.stage.fit(ox_ + q.x * s_ - 0.5f * ww, oy_ - q.z * s_ - 0.5f * hh, ww, hh, -430, -75, 430, 1095);
      // (how loud its horn and its drum play at most, but for the loudest tenth)
      for (int r = 0; r < 2; ++r) {
        std::vector<float> all;
        for (const HeldFrame& f : part_.frames)
          if (f.v.size() >= kHead + size_t(n_) * kEach) all.push_back(f.v[kHead + size_t(c) * kEach + kHornLevel + size_t(r)]);
        if (all.empty()) continue;
        const auto at = all.begin() + long((all.size() - 1) * 9 / 10);
        std::nth_element(all.begin(), at, all.end());
        (r ? k.drumFull : k.hornFull) = std::max(1e-6f, *at);
      }
      cab_.push_back(k);
    }
    // (one scale for all, so that a cabinet that plays little glows little)
    float horn = 1e-6f, drum = 1e-6f;
    for (const Cabinet& k : cab_) horn = std::max(horn, k.hornFull), drum = std::max(drum, k.drumFull);
    for (Cabinet& k : cab_) k.hornFull = horn, k.drumFull = drum;
  }

  void drawStill(Canvas& cv) const override {
    for (const Cabinet& k : cab_) box(cv, k);
    console(cv);
    // (the organ's own console is beside it, src/keysvideo.cc: here only where it stands)
    if (part_.piece == 1) cv.bar(px(-0.01f), py(-0.01f), px(1.01f), py(1.01f), 0.9f * s_, c8(26, 31, 36), 0.62f, 1e9f);
  }

  void draw(Canvas& cv, double t) const override {
    if (part_.frames.empty()) return;
    for (int c = 0; c < n_; ++c) rotors(cv, cab_[size_t(c)], c, t);
    if (part_.piece != 1) playing(cv, t);
  }

 private:
  struct Box { float x, z, w, h; };
  struct Cabinet { Stage stage; float facing, hornFull, drumFull; };

  // A place in a cabinet: across to the right, out to its front, up (mm).
  static V3 in(const Cabinet& k, float a, float b, float z) { const float c = std::cos(k.facing), s = std::sin(k.facing); return {a * c - b * s, a * s + b * c, z}; }
  static V3 way(float angle) { return {-std::sin(angle), std::cos(angle), 0}; }  // (0: to the listener, then to the left)

  static constexpr float kW = 370, kD = 262, kTop = 1040, kHornZ = 838, kDrumTop = 322;

  void box(Canvas& cv, const Cabinet& k) const {
    const Stage& st = k.stage;
    auto wall = [&](float a0, float b0, float a1, float b1, float z0, float z1, Rgb c, float gloss) { solidPanel(st, cv, {in(k, a0, b0, z1), in(k, a1, b1, z1), in(k, a1, b1, z0), in(k, a0, b0, z0)}, c, gloss); };
    auto flat = [&](float a0, float a1, float z, Rgb c, float gloss) { solidPanel(st, cv, {in(k, a0, -kD, z), in(k, a1, -kD, z), in(k, a1, kD, z), in(k, a0, kD, z)}, c, gloss); };
    st.shadow(cv, {0, 60, 0}, 430, 520, 0.42f);
    for (float a : {-1.0f, 1.0f})  // (the outer side that is seen)
      if (a * std::sin(k.facing) > 0.02f) wall(a * kW, kD, a * kW, -kD, 0, kTop, video::scale(kWalnut, 0.72f), 0.05f);
    wall(-kW, kD, kW, kD, 0, kTop, video::scale(kWalnut, 0.95f), 0.10f);
    flat(-kW - 12, kW + 12, kTop, mix(kWalnut, c8(196, 140, 96), 0.30f), 0.22f);
    // (the two open bays: the back, the floor, the sides)
    for (int bay = 0; bay < 2; ++bay) {
      const float z0 = bay ? 690.0f : 62.0f, z1 = bay ? 1004.0f : 424.0f, a = kW - 34;
      wall(-a, kD, a, kD, z0, z1, video::scale(kInside, 0.62f), 0);
      auto inside = [&](V3 p) { return V3{p.x, p.y, p.z}; };
      const float seen = z0 + (z1 - z0) * 0.99f;
      std::vector<V3> back = {inside(in(k, -a, kD, seen)), inside(in(k, a, kD, seen)), inside(in(k, a, kD, z0 + 96)), inside(in(k, -a, kD, z0 + 96))};
      solidPanel(st, cv, back, kInside, 0.02f);
      solidPanel(st, cv, {in(k, -a + 40, kD, z0 + 96), in(k, a - 40, kD, z0 + 96), in(k, a, kD, z0), in(k, -a, kD, z0)}, c8(62, 46, 36), 0.04f);
    }
    // (the closed middle, its slats)
    for (int i = 0; i < 4; ++i) wall(-kW + 62, kD, kW - 62, kD, 474 + 48 * float(i), 492 + 48 * float(i), c8(44, 30, 24), 0);
    for (float a : {-kW + 6, kW - 6}) st.rod(cv, in(k, a, kD, 4), in(k, a, kD, kTop - 6), 7, 7, video::scale(kWalnut, 1.25f), 0.35f);
  }

  // An angle between two frames, turned on from the one before at the speed told there.
  float angle(double t, size_t at, size_t hz) const {
    const size_t i = frameAt(t);
    const HeldFrame &b = part_.frames[i], &a = part_.frames[i ? i - 1 : 0];
    if (a.v.size() <= hz || b.v.size() <= hz) return 0;
    const double u = b.t > a.t ? std::clamp((t - a.t) / (b.t - a.t), 0.0, 1.0) : 1.0;
    return a.v[at] + float(u) * std::remainder(b.v[at] - a.v[at], 2 * kPi);
  }

  void rotors(Canvas& cv, const Cabinet& k, int c, double t) const {
    const Stage& st = k.stage;
    const V3 o = in(k, 0, 150, 0);  // (the shafts, drawn a little forward: well inside the openings of a cabinet that is turned)
    const size_t base = kHead + size_t(c) * kEach;
    const float horn = k.facing + angle(t, base + kHornAt, base + kHornHz), drum = k.facing + angle(t, base + kDrumAt, base + kDrumHz);
    const float hornHz = value(t, base + kHornHz), drumHz = value(t, base + kDrumHz);
    const float loudH = glowOf(value(t, base + kHornLevel) / k.hornFull), loudD = glowOf(value(t, base + kDrumLevel) / k.drumFull);
    // The light behind a rotor: the way it turned in the last 0.10 s.
    auto trail = [&](V3 at0, float r, float r0, float at, float hz, Rgb col, float amount) {
      const float span = std::clamp(2 * kPi * std::fabs(hz) * 0.10f, 0.25f, 4.6f);
      st.disc(cv, at0, {0, 0, 1}, r, [&](int x, int y, float cover, float a, float b) {
        const float q = std::hypot(a, b);
        if (q * r < r0) return;
        float lag = std::fmod((at - std::atan2(-a, -b)) * (hz < 0 ? -1.0f : 1.0f), 2 * kPi);
        if (lag < 0) lag += 2 * kPi;
        const float e = lag < span ? 1 - lag / span : 0;
        if (e > 0) Canvas::screen(cv.px(x, y), col, amount * e * cover * std::clamp((q * r - r0) / 40, 0.0f, 1.0f));
      });
    };
    // The drum: a closed cylinder on its shaft, the scoop a quarter of its side open.
    const Rgb cloth = c8(92, 84, 78);
    st.rod(cv, o + V3{0, 0, 64}, o + V3{0, 0, 112}, 14, 14, c8(150, 148, 146));
    st.lathe(cv, o + V3{0, 0, 112}, {0, 0, 1}, {{0, 196}, {kDrumTop - 112, 196}}, [&](float u) { return u < 0.05f || u > 0.95f ? video::scale(cloth, 1.25f) : cloth; }, 0.10f);
    {
      const Rgb open = mix(c8(20, 20, 24), kTeal, 0.85f * loudD);
      std::vector<V3> hole;
      auto edge = [&](float z, bool back) {
        for (int i = 0; i <= 12; ++i) {
          const float a = drum + (back ? 1.0f - float(i) / 6 : float(i) / 6 - 1.0f) * 48 * kDeg;
          if (st.near(way(a)) > 0.03f) { const V3 w = way(a); hole.push_back(o + V3{198 * w.x, 198 * w.y, z}); }
        }
      };
      edge(kDrumTop - 24, false), edge(142, true);
      if (hole.size() >= 6) solidPanel(st, cv, hole, open, 0.02f);
      st.disc(cv, o + V3{0, 0, kDrumTop}, {0, 0, 1}, 196, [&](int x, int y, float cover, float a, float b) {
        const float off = std::fabs(std::remainder(std::atan2(-a, -b) - drum, 2 * kPi)), q = std::hypot(a, b);
        const float notch = std::clamp((48 * kDeg - off) * q * 24, 0.0f, 1.0f) * std::clamp((q - 0.30f) * 20, 0.0f, 1.0f);
        Canvas::blend(cv.px(x, y), mix(video::scale(cloth, 1.34f - 0.12f * b), open, 0.92f * notch), cover);
      });
      trail(o + V3{0, 0, kDrumTop}, 196, 40, drum, drumHz, kTeal, 0.55f + 0.40f * loudD);
      const V3 w = way(drum);
      st.flash(cv, o + V3{200 * w.x, 200 * w.y, 220}, 95, 0.55f * loudD * std::clamp(0.35f + st.near(w), 0.0f, 1.0f), kTeal);
    }
    // The horn, and the dummy bell that balances it: the farther first.
    st.rod(cv, o + V3{0, 0, 694}, o + V3{0, 0, kHornZ + 26}, 15, 15, c8(150, 148, 146));
    trail(o + V3{0, 0, kHornZ}, 226, 40, horn, hornHz, kAmber, 0.55f + 0.40f * loudH);
    static const std::vector<Stage::Turned> kBell = Stage::rounded({{8, 20}, {80, 26}, {150, 42}, {206, 76}}, 0, 3);
    auto bell = [&](bool real) {
      const V3 a = way(real ? horn : horn + kPi);
      const Rgb skin = real ? c8(216, 196, 160) : c8(74, 70, 70), dark = real ? mix(c8(28, 22, 20), kAmber, 0.9f * loudH) : c8(38, 35, 36);
      st.lathe(cv, o + V3{0, 0, kHornZ}, a, kBell, [&](float u) { return video::scale(skin, 0.80f + 0.24f * u); }, real ? 0.30f : 0.12f, &dark);
      if (real) st.flash(cv, o + V3{206 * a.x, 206 * a.y, kHornZ}, 80, 0.75f * loudH * std::clamp(0.30f + st.near(a), 0.0f, 1.0f), kAmber);
    };
    const bool towards = st.near(way(horn)) >= 0;
    bell(!towards);
    st.ball(cv, o + V3{0, 0, kHornZ}, 32, c8(120, 112, 104), 0.3f);
    bell(towards);
  }
  static float glowOf(float level) { return std::clamp(std::sqrt(std::clamp(level, 0.0f, 1.3f)), 0.0f, 1.0f); }

  // The console, from the player's side. Its places: u 0 .. 1 across, v 0 .. 1 down.
  float px(float u) const { return ox_ + s_ * (organ_.x + (u - 0.5f) * organ_.w); }
  float py(float v) const { return oy_ - s_ * (organ_.z + (0.5f - v) * organ_.h); }
  static constexpr float kManual[2] = {0.300f, 0.460f}, kDeep = 0.135f, kPedals = 0.74f;
  static bool sharp(int k) { return (0x54a >> (k % 12)) & 1; }
  void key(Canvas& cv, int div, int k, float down, Rgb lit) const {
    if (div < 2) {
      while (k < 36) k += 12;
      while (k > 96) k -= 12;
      int w = 0;
      for (int j = 36; j < k; ++j) w += !sharp(j);
      const float one = 0.90f / 36, x = 0.05f + one * float(w), y = kManual[div];
      if (sharp(k)) cv.bar(px(x - 0.30f * one), py(y), px(x + 0.30f * one), py(y + (0.60f + 0.03f * down) * kDeep), 1, mix(c8(30, 28, 30), lit, 0.92f * down), 1, 1e9f);
      else cv.bar(px(x + 0.04f * one), py(y), px(x + 0.96f * one), py(y + (1 + 0.03f * down) * kDeep), 1.2f, mix(c8(232, 226, 212), lit, 0.88f * down), 1, 1e9f);
    } else {
      while (k < 24) k += 12;
      while (k > 48) k -= 12;
      int w = 0;
      for (int j = 24; j < k; ++j) w += !sharp(j);
      const float one = 0.535f / 15, x = 0.335f + one * float(w), y = kPedals;
      if (sharp(k)) cv.bar(px(x - 0.24f * one), py(y), px(x + 0.24f * one), py(y + 0.10f), 1.5f, mix(c8(46, 36, 32), lit, 0.92f * down), 1, 1e9f);
      else cv.bar(px(x + 0.16f * one), py(y + 0.03f), px(x + 0.84f * one), py(y + 0.21f), 1.5f, mix(c8(150, 112, 78), lit, 0.88f * down), 1, 1e9f);
    }
  }
  void console(Canvas& cv) const {
    const float r = 0.9f * s_;
    cv.bar(px(0), py(0), px(1), py(0.625f), r, kWalnut, 1, 1e9f);
    cv.bar(px(0.03f), py(0.035f), px(0.97f), py(0.27f), 0.5f * r, c8(46, 32, 26), 1, 1e9f);
    for (float y : kManual) cv.bar(px(0.035f), py(y - 0.012f), px(0.965f), py(y + kDeep + 0.010f), 1.5f, c8(24, 20, 20), 1, 1e9f);
    for (float u : {0.04f, 0.90f}) cv.bar(px(u), py(0.62f), px(u + 0.06f), py(1), 1.5f, video::scale(kWalnut, 0.80f), 1, 1e9f);
    cv.bar(px(0.31f), py(0.715f), px(0.87f), py(0.97f), 2, c8(40, 30, 26), 1, 1e9f);
    for (int d = 0; d < 2; ++d)
      for (int pass = 0; pass < 2; ++pass)
        for (int k = 36; k <= 96; ++k)
          if (sharp(k) == (pass == 1)) key(cv, d, k, 0, kAmber);
    for (int pass = 0; pass < 2; ++pass)
      for (int k = 24; k <= 48; ++k)
        if (sharp(k) == (pass == 1)) key(cv, 2, k, 0, kAmber);
  }
  void playing(Canvas& cv, double t) const {
    if (value(t, 0) != value(t, 0)) return;
    // The drawbars: the upper manual's nine, the pedals' two, the lower's nine, as far out as they are drawn.
    static const Rgb kBar[3] = {c8(140, 78, 50), c8(236, 230, 216), c8(74, 72, 76)};
    static const int kOf[9] = {0, 0, 1, 1, 2, 1, 2, 2, 1};
    for (int i = 0; i < 20; ++i) {
      const int group = i < 9 ? 0 : i < 11 ? 1 : 2, nth = i < 9 ? i : i < 11 ? i - 9 : i - 11;
      const size_t from = group == 0 ? 3 + size_t(nth) : group == 1 ? 21 + size_t(nth) : 12 + size_t(nth);
      const float u = 0.052f + 0.0425f * float(i) + 0.024f * float(group), out = std::clamp(value(t, from) / 8, 0.0f, 1.0f), y1 = 0.075f + 0.165f * out;
      cv.bar(px(u + 0.012f), py(0.045f), px(u + 0.024f), py(y1), 0.5f, c8(150, 140, 126), 0.9f, 1e9f);
      cv.bar(px(u), py(y1 - 0.030f), px(u + 0.036f), py(y1 + 0.012f), 1.5f, kBar[kOf[nth]], 1, 1e9f);
    }
    // The keys held.
    float on[3][128] = {};
    for (const HeldNote& n : part_.notes) {
      if (n.t > t) break;
      if (n.off >= 0 && t > n.off + 0.3) continue;
      float& q = on[std::min(2, (n.key >> 8) & 3)][n.key & 127];
      q = std::max(q, n.off < 0 || t < n.off ? ease(float(t - n.t) / 0.02f) : std::exp(-float(t - n.off) / 0.05f));
    }
    for (int d = 0; d < 3; ++d)
      for (int pass = 0; pass < 2; ++pass)
        for (int k = 0; k < 128; ++k) {
          if (sharp(k) != (pass == 1)) continue;
          // (a white key lit is drawn over its sharps: they are drawn again beside it)
          if (on[d][k] > 0.02f) key(cv, d, k, on[d][k], d == 0 ? kAmber : d == 1 ? c8(222, 142, 116) : kTeal);
          if (pass == 1 && on[d][k] <= 0.02f && ((k > 0 && on[d][k - 1] > 0.02f) || (k < 127 && on[d][k + 1] > 0.02f))) key(cv, d, k, 0, kAmber);
        }
    // The swell pedal, its toe down as it opens; the speed switch: left slow, middle stopped, right fast.
    const float open = std::clamp(value(t, 2), 0.0f, 1.0f);
    cv.bar(px(0.13f), py(0.72f), px(0.27f), py(0.97f), 2, c8(40, 34, 32), 1, 1e9f);
    cv.bar(px(0.145f), py(0.74f + 0.09f * (1 - open)), px(0.255f), py(0.955f), 2, mix(c8(86, 78, 74), c8(196, 180, 156), open), 1, 1e9f);
    if (n_ > 0) {
      const float state = std::round(value(t, 1)), lean = state > 1.5f ? 0 : state > 0.5f ? 0.045f : -0.045f, cx = 0.135f, cy = 0.655f;
      cv.disc(px(cx), py(cy), 0.022f * organ_.w * s_, c8(200, 190, 170), c8(120, 110, 98), 1);
      Veil v(cv);
      const Dot a{px(cx), py(cy)}, b{px(cx + lean), py(cy + 0.028f)};
      v.segment(a, b, 0.6f * s_ + 1, [&](float d2, float) { return std::clamp(0.45f * s_ - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
      v.apply([&](float* p, float m) { Canvas::blend(p, state > 0.5f && state < 1.5f ? kAmber : c8(236, 230, 216), m); });
    }
  }

  float s_ = 1, ox_ = 0, oy_ = 0;
  int n_ = 0;
  Box organ_{};
  std::vector<Cabinet> cab_;
};

}  // namespace

std::unique_ptr<HeldTile> makeLeslieTile(HeldPart part, float x, float y, float w, float h) { return std::make_unique<LeslieTile>(std::move(part), x, y, w, h); }

}  // namespace pajupilli
