// The choir (src/heldtile.h): its singers on their risers, the sopranos at the left, the basses at the right, no faces but their
// mouths, each as open as its vowel and its jaw, lit as strongly as its lungs press; each turned as it turns in the room.
#include <algorithm>
#include <cmath>

#include "heldtile.h"
#include "tilesolid.h"

namespace pajupilli {

using namespace video;

namespace {

// HeldFrame::v, seven numbers a singer: its part (0 bass .. 5 soprano), 1 while it sings, its lungs (Pa), its vowel (0 u .. 5 i), its jaw,
// how far it is turned down and to a side (radians).
constexpr size_t kEach = 7;

class ChoirTile : public HeldTile {
 public:
  ChoirTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)) {
    size_t n = 0;
    for (const HeldFrame& f : part_.frames) n = std::max(n, f.v.size() / kEach);
    std::vector<float> lungs;
    std::vector<int> voice(n, 0);
    for (const HeldFrame& f : part_.frames)
      for (size_t k = 0; (k + 1) * kEach <= f.v.size(); ++k) {
        voice[k] = int(f.v[k * kEach]);
        if (f.v[k * kEach + 2] > 10) lungs.push_back(f.v[k * kEach + 2]);
      }
    if (!lungs.empty()) {
      const auto at = lungs.begin() + long((lungs.size() - 1) * 95 / 100);
      std::nth_element(lungs.begin(), at, lungs.end());
      peak_ = std::max(50.0f, *at);
    }
    // (the men behind, the women before them, the highest voices at the left; in as many rows each as make the singers largest)
    std::vector<size_t> group[2];
    for (size_t k = 0; k < n; ++k) group[voice[k] <= 2 ? 0 : 1].push_back(k);
    size_t most = 0;
    for (auto& g : group) std::stable_sort(g.begin(), g.end(), [&](size_t a, size_t b) { return voice[a] > voice[b]; }), most = std::max(most, g.size());
    const int groups = int(!group[0].empty()) + int(!group[1].empty());
    int each = 1;
    float top = 0;
    const float foot = 560;
    s_ = 0;
    for (int m = 1; m <= 4; ++m) {
      const int rows = m * groups;
      const float wide = 440 * (float((most + size_t(m) - 1) / size_t(m)) + (rows > 1 ? 0.5f : 0)) + 80, up = -230 - 330.0f * float(rows - 1), size = std::min(w / wide, h / (foot - up));
      if (size > s_) s_ = size, each = m, top = up;
    }
    // (each row half a place beside the one before it, as few as can be moved off their middle for it)
    size_t odd = 0, even = 0;
    for (int back = 0; back < groups * each; ++back) {
      const size_t m = (group[1].empty() || back >= each ? group[0] : group[1]).size(), r = size_t(back % each);
      const size_t len = m > r ? (m - r + size_t(each) - 1) / size_t(each) : 0;
      even += ((len ^ size_t(back)) & 1) == 0, odd += ((len ^ size_t(back)) & 1) == 1;
    }
    odd = odd > even ? 1 : 0;
    for (int back = groups * each - 1; back >= 0; --back) {  // (drawn from the last row)
      const std::vector<size_t>& g = group[1].empty() || back >= each ? group[0] : group[1];
      const int r = back % each;  // (0 the first of its own rows; a section stands together, one behind the other)
      std::vector<size_t> row;
      for (size_t i = size_t(r); i < g.size(); i += size_t(each)) row.push_back(g[i]);
      for (size_t i = 0; i < row.size(); ++i)
        who_.push_back({row[i], voice[row[i]], (float(i) - 0.5f * float(row.size() - 1)) * 440 + (((row.size() ^ size_t(back)) & 1) == odd ? 0 : 220.0f), -330.0f * float(back)});
    }
    float left = 0, right = 0;
    for (const Singer& q : who_) left = std::min(left, q.x), right = std::max(right, q.x);
    for (Singer& q : who_) q.x -= 0.5f * (left + right);
    ox_ = x + 0.5f * w, oy_ = y + 0.5f * h - 0.5f * s_ * (top + foot);
  }

  void draw(Canvas& cv, double t) const override {
    if (part_.frames.empty()) return;
    for (const Singer& q : who_) {
      const size_t k = q.at * kEach;
      const float on = value(t, k + 1), lung = std::min(1.2f, value(t, k + 2) / peak_), vowel = std::clamp(value(t, k + 3), 0.0f, 5.0f), jaw = std::clamp(value(t, k + 4), -0.3f, 1.5f);
      const float down = value(t, k + 5), side = value(t, k + 6), sing = on * std::min(1.0f, std::pow(std::max(0.0f, lung), 0.7f));
      const bool man = q.voice <= 2;
      const float big = man ? 1.06f : 0.97f, x = q.x + 60 * side, y = q.y;
      auto pt = [&](float a, float b) { return Dot{ox_ + s_ * (x + big * a), oy_ + s_ * (y + big * b)}; };
      const float up = -5 * sing;  // (the chest lifts with the breath)
      // The hair, behind the shoulders; the gown.
      const float turn = 74 * std::sin(1.6f * side), nod = 40 * std::sin(down);
      const Rgb hair = man ? c8(58, 44, 38) : c8(92, 60, 40);
      auto oval = [&](float ax, float ay, float rx, float ry, Rgb c, float shade, float alpha) {
        const Dot p = pt(ax, ay);
        const float X = rx * big * s_, Y = ry * big * s_;
        for (int py = std::max(0, int(p.y - Y - 2)); py < std::min(cv.height(), int(p.y + Y) + 3); ++py)
          for (int px = std::max(0, int(p.x - X - 2)); px < std::min(cv.width(), int(p.x + X) + 3); ++px) {
            const float a = (float(px) + 0.5f - p.x) / X, b = (float(py) + 0.5f - p.y) / Y, r = std::hypot(a, b), slope = r > 1e-3f ? std::hypot(a / X, b / Y) / r : 1 / X;
            const float cover = std::clamp(0.5f + (1 - r) / slope, 0.0f, 1.0f);
            if (cover > 0) Canvas::blend(cv.px(px, py), video::scale(c, 1.04f - shade * (0.55f * a + 0.35f * b + 0.45f * r * r)), alpha * cover);
          }
      };
      oval(-0.12f * turn, -12 + up, man ? 80 : 90, man ? 104 : 116, hair, 0.25f, 1);
      if (!man) oval(-0.25f * turn, 58 + up, 84, 78, hair, 0.25f, 1);
      const Rgb gown = man ? c8(44, 48, 60) : c8(78, 34, 44);
      std::vector<Dot> o = smoothOutline(std::vector<Dot>{pt(-44, 122 + up), pt(-120, 160 + up), pt(-178, 230 + up), pt(-196, 400), pt(-200, 640), pt(200, 640), pt(196, 400), pt(178, 230 + up), pt(120, 160 + up), pt(44, 122 + up)}, 5);
      const float cx = pt(0, 0).x, reach = 200 * big * s_;
      fillOutline(cv, o, 1.4f, [&](int px, int py, float cover, float d) {
        if (float(py) > oy_ + s_ * 552) return;
        const float a = (float(px) - cx) / reach, fold = 0.05f * std::sin(17 * a) * std::clamp((float(py) - pt(0, 220).y) / (100 * s_), 0.0f, 1.0f);
        Canvas::blend(cv.px(px, py), video::scale(gown, 1.10f - 0.24f * a + fold + 0.30f * std::exp(-std::max(0.0f, d) / (5 * s_ + 0.5f))), cover);
      });
      // (the neck, then the head: turned, its mouth and its light go with it)
      const Rgb skin = c8(226, 188, 158);
      oval(0, 118 + up, 40, 62, video::scale(skin, 0.74f), 0.1f, 1);
      oval(0.20f * turn, 12 + up + 0.4f * nod, 68, 90, mix(skin, c8(255, 226, 180), 0.35f * sing), 0.24f, 1);
      // The mouth: u, the short u, o, a, e, i.
      static const float kWide[6] = {12, 15, 19, 25, 31, 33}, kHigh[6] = {9, 11, 17, 23, 13, 7};
      const int i = std::min(4, int(vowel));
      const float f = vowel - float(i), open = ease(3.0f * sing), mw = lerp(20, lerp(kWide[i], kWide[i + 1], f), open), mh = lerp(1.6f, lerp(kHigh[i], kHigh[i + 1], f) * (1 + 0.55f * jaw) * (0.72f + 0.28f * sing), open);
      const float mx = 0.50f * turn, my = 52 + up + 0.8f * nod + 0.35f * mh;
      oval(mx, my, mw + 5, mh + 5.5f, c8(176, 92, 84), 0.1f, 0.9f);
      if (open > 0.02f) oval(mx, my, mw, mh, c8(70, 22, 24), -0.2f, open);
      if (sing > 0.03f) { const Dot p = pt(mx, my); glow(cv, p, 95 * s_, 0.42f * sing, c8(255, 206, 128)); }
      // (the folder held before the chest)
      std::vector<Dot> book = {pt(-104, 300), pt(0, 322), pt(104, 300), pt(112, 424), pt(0, 446), pt(-112, 424)};
      fillOutline(cv, book, 1.3f, [&](int px, int py, float cover, float) { Canvas::blend(cv.px(px, py), video::scale(c8(28, 27, 31), 1.25f - 0.35f * std::fabs((float(px) - cx) / (112 * big * s_))), cover); });
    }
  }

 private:
  struct Singer { size_t at; int voice; float x, y; };
  std::vector<Singer> who_;
  float peak_ = 1000, s_ = 1, ox_ = 0, oy_ = 0;
};

}  // namespace

std::unique_ptr<HeldTile> makeChoirTile(HeldPart part, float x, float y, float w, float h) { return std::make_unique<ChoirTile>(std::move(part), x, y, w, h); }

}  // namespace pajupilli
