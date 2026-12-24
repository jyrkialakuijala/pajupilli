// The bowed strings' tiles (src/stringtile.h).
#include "stringtile.h"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "tilepaint.h"

namespace pajupilli {

using namespace video;

namespace {

float smooth(float u) { u = std::clamp(u, 0.0f, 1.0f); return u * u * (3 - 2 * u); }

}  // namespace

bool stringTileFits(const std::string& n) {
  return n == "violin" || n == "fiddle" || n == "viola" || n == "classical-viola" || n == "cello" || n == "contrabass";
}

std::string StringTile::label(const std::string& name) {
  if (name == "contrabass") return "Double bass";
  if (name == "classical-viola") return "Viola";
  std::string l = name;
  if (!l.empty()) l[0] = char(std::toupper(static_cast<unsigned char>(l[0])));
  return l;
}

float StringTile::aspect(const std::string& n) { return n == "contrabass" ? 0.75f : n == "cello" ? 0.85f : 1.15f; }

StringTile::Build StringTile::buildOf(const std::string& n) {
  if (n == "contrabass") return {1060, 1120, 610, 510, 370, 670, 200, 88, 43, 270, 190, true};
  if (n == "cello") return {690, 755, 400, 340, 230, 435, 110, 62, 32, 190, 210, true};
  if (n == "viola" || n == "classical-viola") return {370, 410, 220, 190, 130, 240, 55, 46, 25, 122, 0, false};
  return {328, 355, 195, 167, 112, 207, 50, 42, 24, 108, 0, false};
}

StringTile::StringTile(StringPart part, float x, float y, float w, float h, const Theme& th)
    : part_(std::move(part)), th_(th), x_(x), y_(y), w_(w), h_(h), b_(buildOf(part_.shape.name)) {
  const float top = -b_.string - b_.head, bottom = b_.body - b_.stop + b_.endpin + 8, tall = bottom - top;
  const float half = std::min(1000 * part_.shape.hair, (b_.endpin > 0 ? 0.36f : 0.42f) * tall);  // (a whole bow would leave the instrument small: it fades at the sides)
  scale_ = std::min(w_ / (2 * half), h_ / tall);
  ox_ = x_ + 0.5f * w_, oy_ = y_ + 0.5f * h_ - 0.5f * scale_ * (top + bottom);
  std::vector<float> swings;
  for (const StringFrame& f : part_.frames)
    for (int s = 0; s < 4; ++s)
      if (f.bowed[s] && f.swing[s] > 0) swings.push_back(f.swing[s]);
  if (swings.empty())  // (plucked all through)
    for (const StringFrame& f : part_.frames)
      for (float v : f.swing)
        if (v > 1e-6f) swings.push_back(v);
  if (!swings.empty()) {
    const auto at = swings.begin() + long((swings.size() - 1) * 95 / 100);
    std::nth_element(swings.begin(), at, swings.end());
    swingPeak_ = std::max(1e-6f, *at);
  }
  prepareBow();
}

StringTile::P StringTile::stringAt(int s, float y) const {
  const float bridge = 1000 * part_.shape.notch, nut = 0.76f * b_.nutWide / 3, u = -y / b_.string;
  return {(s - 1.5f) * lerp(bridge, nut, u), y};
}

// The bow's way over the whole piece: on the string as the model has it, eased over a crossing (~40 ms) and over a
// retake; between two strokes carried from the one's place to the next one's.
void StringTile::prepareBow() {
  const std::vector<StringFrame>& F = part_.frames;
  const size_t n = F.size();
  bow_.assign(n, {500 * part_.shape.hair, 0, -b_.boardEnd * 0.6f, 0, 1, 0});
  auto aim = [&](size_t i) {
    BowPose p{1000 * F[i].hairAt, 0, 0, 0, 0, 1};
    float k = 0, at = 0;
    for (int s = 0; s < 4; ++s)
      if (F[i].bowed[s]) p.y -= 1000 * F[i].place[s], at += float(s), k += 1;
    p.y /= k, at /= k;
    p.x = lerp(stringAt(int(at), p.y).x, stringAt(std::min(3, int(at) + 1), p.y).x, at - std::floor(at));
    p.slope = (at - 1.5f) * 3.2f * kDeg;
    return p;
  };
  auto bowedAt = [&](size_t i) { return F[i].bowing() && F[i].hairAt >= 0; };
  float jump = 0;  // (what is left of a retake's jump along the hair)
  size_t last = n;  // (the last bowed one)
  for (size_t i = 0; i < n;) {
    if (bowedAt(i)) {
      BowPose p = aim(i);
      if (last < n) {
        const BowPose& b = bow_[i - 1];
        const float dt = float(F[i].t - F[i - 1].t), keep = std::exp(-dt / 0.04f);
        jump *= std::exp(-dt / 0.06f);
        if (std::fabs(p.hairAt + jump - b.hairAt) > 30) jump = b.hairAt - p.hairAt;
        p.hairAt += jump;
        p.x = lerp(p.x, b.x, keep), p.y = lerp(p.y, b.y, keep), p.slope = lerp(p.slope, b.slope, keep), p.lift = b.lift * std::exp(-dt / 0.02f);
      }
      bow_[i] = p, last = i++;
      continue;
    }
    size_t j = i;
    while (j < n && !bowedAt(j)) ++j;
    if (last >= n && j >= n) return;  // (never bowed)
    const BowPose from = last < n ? bow_[last] : aim(j), to = j < n ? aim(j) : from;
    const double t0 = last < n ? F[last].t : F[i].t - 9, t1 = j < n ? F[j].t : F[n - 1].t + 9;
    for (size_t k = i; k < j; ++k) {
      const float since = float(F[k].t - t0), left = float(t1 - F[k].t), u = smooth(since / std::max(1e-3f, since + left));
      const float up = std::min(smooth(since / 0.16f), smooth(left / 0.16f));
      bow_[k] = {lerp(from.hairAt, to.hairAt, u), lerp(from.x, to.x, u), lerp(from.y, to.y, u), lerp(from.slope, to.slope, u), up,
                 1 - std::min(smooth((since - 1.2f) / 0.6f), smooth((left - 0.4f) / 0.6f))};
    }
    jump = 0, i = j;
  }
}

float StringTile::edge(float x) const { return smooth(std::min(x - x_, x_ + w_ - x) / (0.09f * w_)); }

void StringTile::drawStill(Canvas& cv) const {
  const float u = 0.5f * b_.upper, w = 0.5f * b_.waist, l = 0.5f * b_.lower, top = -b_.stop, B = b_.body, k = B / 355;
  // The outline's right half in three smooth runs between the corners, then its mirror.
  std::vector<P> half;
  auto run = [&](const std::vector<P>& p) {
    for (size_t i = 0; i + 1 < p.size(); ++i) {
      const P &b = p[i], &c = p[i + 1], a = i ? p[i - 1] : P{2 * b.x - c.x, 2 * b.y - c.y}, d = i + 2 < p.size() ? p[i + 2] : P{2 * c.x - b.x, 2 * c.y - b.y};
      for (int q = 0; q < 8; ++q) {
        const float t = q / 8.0f, t2 = t * t, t3 = t2 * t;
        auto f = [&](float m, float x, float y, float z) { return 0.5f * (2 * x + (y - m) * t + (2 * m - 5 * x + 4 * y - z) * t2 + (3 * x - m - 3 * y + z) * t3); };
        half.push_back({f(a.x, b.x, c.x, d.x), top + B * f(a.y, b.y, c.y, d.y)});
      }
    }
  };
  if (part_.shape.name == "contrabass")  // (its sloping shoulders)
    run({{0.10f * u, 0}, {0.26f * u, 0.022f}, {0.52f * u, 0.065f}, {0.82f * u, 0.125f}, {0.98f * u, 0.195f}, {0.98f * u, 0.27f}, {0.88f * u, 0.33f}, {0.95f * u, 0.372f}});
  else
    run({{0.10f * u, 0}, {0.42f * u, 0.012f}, {0.76f * u, 0.055f}, {0.96f * u, 0.125f}, {1.0f * u, 0.19f}, {0.95f * u, 0.265f}, {0.86f * u, 0.33f}, {0.93f * u, 0.368f}});
  run({{0.93f * u, 0.368f}, {1.07f * w, 0.405f}, {1.0f * w, 0.47f}, {1.06f * w, 0.545f}, {0.90f * l, 0.618f}});
  run({{0.90f * l, 0.618f}, {0.89f * l, 0.66f}, {0.97f * l, 0.73f}, {1.0f * l, 0.80f}, {0.94f * l, 0.885f}, {0.74f * l, 0.952f}, {0.40f * l, 0.99f}, {0, 1.0f}});
  std::vector<P> body;
  for (const P& p : half) body.push_back(place(p.x, p.y));
  for (size_t i = half.size(); i-- > 0;) body.push_back(place(-half[i].x, half[i].y));

  auto quad = [&](std::vector<P> o, Rgb c, float gloss, float alpha = 1) {
    float x0 = 1e9f, x1 = -1e9f;
    for (P& p : o) p = place(p.x, p.y), x0 = std::min(x0, p.x), x1 = std::max(x1, p.x);
    fillOutline(cv, o, 1.2f, [&](int x, int y, float cover, float) {
      const float a = 2 * (x + 0.5f - x0) / std::max(1.0f, x1 - x0) - 1;
      Canvas::blend(cv.px(x, y), mix(scale(c, 1.12f - 0.40f * std::max(0.0f, a)), c8(255, 246, 230), gloss * std::exp(-14 * (a + 0.35f) * (a + 0.35f))), alpha * cover);
    });
  };
  // Its shadow.
  std::vector<P> shade = body;
  for (P& p : shade) p.x += 9 * std::sqrt(k) * scale_, p.y += 11 * std::sqrt(k) * scale_;
  fillOutline(cv, shade, 26, [&](int x, int y, float cover, float) { Canvas::blend(cv.px(x, y), c8(0, 0, 0), 0.30f * cover); });
  const Rgb varnish = part_.shape.name == "cello" ? c8(164, 82, 38) : part_.shape.name == "contrabass" ? c8(140, 74, 36) : c8(176, 92, 40);
  const Rgb deep = scale(varnish, 0.42f), ebony = c8(34, 30, 30), peg = c8(104, 62, 46), maple = scale(varnish, 0.86f);
  if (b_.endpin > 0) quad({{-4, B - b_.stop - 4}, {4, B - b_.stop - 4}, {2.5f, B - b_.stop + b_.endpin}, {-2.5f, B - b_.stop + b_.endpin}}, c8(150, 152, 156), 0.5f);
  // The top: arched (its edge turned away from the light at the lower right), the spruce's grain, the purfling.
  const P mid = place(0, top + 0.52f * B);
  const float R = 0.5f * B * scale_, rim = 15 * k * scale_, line = 5.0f * k * scale_;
  fillOutline(cv, body, 1.2f, [&](int x, int y, float cover, float d) {
    const float ex = (x - mid.x) / R, ey = (y - mid.y) / R, in = std::clamp(d / rim, 0.0f, 1.0f);
    float lit = 0.80f - 0.26f * ex - 0.14f * ey - 0.22f * (ex * ex + 0.5f * ey * ey) - 0.20f * (1 - in) * (1 - in);
    lit += 0.16f * std::exp(-9 * ((ex + 0.24f) * (ex + 0.24f) + 0.25f * (ey + 0.35f) * (ey + 0.35f)));
    const float mm = (x - mid.x) / (scale_ * k);
    lit *= 1 + 0.022f * std::sin(2.9f * mm + 0.6f * std::sin(0.31f * mm)) + 0.018f * std::sin(0.83f * mm + 1.0f);
    Rgb c = mix(deep, varnish, std::clamp(lit, 0.0f, 1.0f));
    c = mix(c, c8(255, 214, 150), 0.22f * std::clamp(lit - 0.72f, 0.0f, 0.4f));
    const float pd = std::fabs(d - line) / std::max(0.7f, 0.7f * k * scale_);
    c = mix(c, scale(deep, 0.5f), 0.65f * std::exp(-pd * pd));
    Canvas::blend(cv.px(x, y), c, cover);
  });
  // The f-holes (mm of a violin, x k): the upper eyes inwards, the lower outwards.
  const P hole[] = {{20, -34}, {21, -40}, {26, -42.5f}, {30.5f, -37}, {32, -26}, {33, -8}, {35, 10}, {37, 26}, {41, 33}, {46.5f, 32}, {48.5f, 25}};
  Veil dark(cv);
  for (int side = -1; side <= 1; side += 2) {
    for (int i = 0; i + 1 < 11; ++i) {
      auto wide = [](int q) { return 0.9f + 2.0f * std::exp(-0.10f * float((q - 5) * (q - 5))); };
      const float r0 = k * scale_ * wide(i), r1 = k * scale_ * wide(i + 1);
      dark.segment(place(side * k * hole[i].x, k * hole[i].y), place(side * k * hole[i + 1].x, k * hole[i + 1].y), std::max(r0, r1) + 1,
                   [&](float d2, float a) { return std::clamp(lerp(r0, r1, a) - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
    }
    for (const P& e : {P{21.5f, -33.5f}, P{46.5f, 25}}) {
      const P c = place(side * k * e.x, k * e.y);
      const float r = (e.y < 0 ? 3.0f : 4.0f) * k * scale_;
      dark.segment(c, c, r + 1, [&](float d2, float) { return std::clamp(r - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
    }
  }
  dark.apply([&](float* p, float m) { Canvas::blend(p, c8(18, 11, 9), 0.94f * m); });
  // The tailpiece, the neck and the head, the pegs, the board, the bridge.
  const float tail = b_.string / 6, end = B - b_.stop, nw = 0.5f * b_.nutWide, bw = 0.5f * b_.boardWide, nut = -b_.string, h = b_.head;
  quad({{-0.52f * b_.boardWide, tail}, {0.52f * b_.boardWide, tail}, {0.20f * b_.boardWide, end - 4 * k}, {-0.20f * b_.boardWide, end - 4 * k}}, ebony, 0.10f);
  for (int i = 0; i < 4; ++i) {  // (the pegs, two a side)
    const float y = nut - h * (0.16f + 0.13f * i), s = i % 2 ? 1.0f : -1.0f, r = 0.028f * h, out = nw + 0.20f * h;
    quad({{0, y - 0.5f * r}, {s * out, y - 0.5f * r}, {s * out, y + 0.5f * r}, {0, y + 0.5f * r}}, peg, 0.1f);
    quad(smoothOutline(std::vector<P>{{s * (out - 0.02f * h), y - 0.8f * r}, {s * (out + 0.07f * h), y - 1.9f * r}, {s * (out + 0.13f * h), y}, {s * (out + 0.07f * h), y + 1.9f * r}, {s * (out - 0.02f * h), y + 0.8f * r}}, 6), peg, 0.2f);
  }
  quad({{-nw, nut + 2}, {-0.80f * nw, nut - 0.60f * h}, {0.80f * nw, nut - 0.60f * h}, {nw, nut + 2}}, maple, 0.10f);
  quad({{-0.45f * nw, nut - 0.05f * h}, {-0.36f * nw, nut - 0.58f * h}, {0.36f * nw, nut - 0.58f * h}, {0.45f * nw, nut - 0.05f * h}}, scale(deep, 0.55f), 0);  // (the pegbox, open)
  const float sy = nut - 0.78f * h, sr = 0.21f * h;  // (the scroll from the front: its middle and an eye each side)
  quad(smoothOutline(std::vector<P>{{0, sy - sr}, {0.62f * sr, sy - 0.75f * sr}, {0.74f * sr, sy}, {0.70f * sr, sy + 0.9f * sr}, {-0.70f * sr, sy + 0.9f * sr}, {-0.74f * sr, sy}, {-0.62f * sr, sy - 0.75f * sr}}, 8), maple, 0.14f);
  for (int s = -1; s <= 1; s += 2)
    quad(smoothOutline(std::vector<P>{{s * 0.60f * sr, sy - 0.42f * sr}, {s * 1.08f * sr, sy - 0.22f * sr}, {s * 1.08f * sr, sy + 0.30f * sr}, {s * 0.60f * sr, sy + 0.48f * sr}}, 8), scale(maple, 0.90f), 0.16f);
  quad({{-nw, nut}, {nw, nut}, {bw, -b_.boardEnd}, {-bw, -b_.boardEnd}}, ebony, 0.13f);
  quad({{-nw, nut - 2.5f * std::sqrt(k)}, {nw, nut - 2.5f * std::sqrt(k)}, {nw, nut + 1}, {-nw, nut + 1}}, c8(222, 212, 190), 0.1f);
  const float foot = 1.5f * 1000 * part_.shape.notch + 5 * k, thick = 3.0f * std::sqrt(k);
  quad({{-foot, -0.4f * thick}, {foot, -0.4f * thick}, {foot + 1.5f * k, thick}, {-foot - 1.5f * k, thick}}, c8(214, 176, 118), 0.16f);
}

void StringTile::drawStrings(Canvas& cv, const StringFrame& f) const {
  const float k = b_.body / 355, tail = b_.string / 6;
  for (int s = 0; s < 4; ++s) {
    const float open = std::max(0.01f, part_.shape.open[s]), share = f.length[s] > 0 ? std::clamp(f.length[s] / open, 0.1f, 1.0f) : 1.0f;
    const bool stopped = share < 0.997f;
    const float len = share * b_.string;
    const float swing = std::pow(std::clamp(f.swing[s] / swingPeak_, 0.0f, 1.4f), 0.7f), wide = 0.55f * 1000 * part_.shape.notch * swing * scale_;
    const float thin = std::max(0.75f, (0.62f - 0.11f * s) * std::sqrt(k) * scale_);
    const Rgb metal = mix(c8(206, 200, 188), c8(226, 226, 228), s / 3.0f);
    auto thread = [&](float y0, float y1, float alpha) {
      const P a = place(stringAt(s, y0).x, y0), b = place(stringAt(s, y1).x, y1);
      Veil v(cv);
      v.segment(a, b, thin + 1, [&](float d2, float) { return std::clamp(thin - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
      v.apply([&](float* p, float m) { Canvas::blend(p, metal, alpha * m); });
    };
    thread(tail, 0, 0.65f);
    thread(-len, -b_.string, 0.70f);
    thread(0, -len, lerp(0.85f, 0.60f, std::min(1.0f, swing)));
    if (wide > 0.3f) {  // (the swing: a spindle of light between the bridge and the finger)
      Veil v(cv);
      constexpr int kN = 18;
      for (int i = 0; i < kN; ++i) {
        const float u0 = float(i) / kN, u1 = float(i + 1) / kN, r0 = thin + wide * std::sin(float(M_PI) * u0), r1 = thin + wide * std::sin(float(M_PI) * u1);
        v.segment(place(stringAt(s, -len * u0).x, -len * u0), place(stringAt(s, -len * u1).x, -len * u1), std::max(r0, r1) + 1, [&](float d2, float a) {
          return 0.75f * std::clamp(lerp(r0, r1, a) - std::sqrt(d2) + 0.5f, 0.0f, 1.0f);  // (even: the segments' caps would show)
        });
      }
      const float a = 0.90f * std::min(1.0f, 1.6f * swing);
      v.apply([&](float* p, float m) { Canvas::screen(p, c8(255, 206, 128), a * m); });
    }
    const float show = std::max(f.bowed[s] ? 1.0f : 0.0f, std::min(1.0f, 4 * swing));
    if ((stopped || f.harmonic[s]) && show > 0.02f) {
      const float y = -len * (1 - 2 * f.cents[s] * float(M_LN2) / 1200);
      const P c = place(stringAt(s, y).x, y);
      const float r = std::max(4.5f, 4.6f * std::pow(k, 0.55f) * scale_);
      cv.disc(c.x + 1.5f, c.y + 2, r + 1, c8(0, 0, 0), c8(0, 0, 0), 0.35f * show, 3);
      cv.disc(c.x, c.y, r, c8(250, 238, 218), c8(222, 198, 168), 0.96f * show);
      if (f.harmonic[s]) cv.disc(c.x, c.y, 0.58f * r, c8(40, 34, 32), c8(40, 34, 32), 0.9f * show);
    }
  }
}

void StringTile::drawBow(Canvas& cv, const BowPose& b) const {
  if (b.there <= 0.01f) return;
  const float hair = 1000 * part_.shape.hair, k = b_.body > 500 ? 1.35f : 1.0f, frog = b_.frogLeft ? -1.0f : 1.0f;
  const float c = std::cos(b.slope), s = std::sin(b.slope), up = 9 * k * b.lift;
  // (along the hair, mm from the frog; aside: towards the scroll)
  auto at = [&](float along, float aside) {
    const float x = frog * (b.hairAt - along), y = -aside;
    return place(b.x + x * c - y * s, b.y - up + x * s + y * c);
  };
  auto stick = [&](float along) {  // (its camber: nearest to the hair past the middle)
    const float u = along / hair;
    return k * (17 - 9.0f * std::sin(float(M_PI) * std::clamp(0.08f + 0.86f * u, 0.0f, 1.0f)));
  };
  auto band = [&](float from, float to, auto mid, float r0, float r1) {
    std::vector<P> o;
    constexpr int kN = 14;
    for (int i = 0; i <= kN; ++i) { const float a = lerp(from, to, float(i) / kN); o.push_back(at(a, mid(a) + lerp(r0, r1, float(i) / kN))); }
    for (int i = kN; i >= 0; --i) { const float a = lerp(from, to, float(i) / kN); o.push_back(at(a, mid(a) - lerp(r0, r1, float(i) / kN))); }
    return o;
  };
  auto lay = [&](const std::vector<P>& o, Rgb top, Rgb low, float alpha, float feather = 1.2f) {
    float y0 = 1e9f, y1 = -1e9f;
    for (const P& p : o) y0 = std::min(y0, p.y), y1 = std::max(y1, p.y);
    fillOutline(cv, o, feather, [&](int x, int y, float cover, float) {
      Canvas::blend(cv.px(x, y), mix(top, low, std::clamp((y + 0.5f - y0) / std::max(1.0f, y1 - y0), 0.0f, 1.0f)), alpha * b.there * edge(x + 0.5f) * cover);
    });
  };
  const float back = -34 * k, tip = hair + 14 * k;
  std::vector<P> shade = band(back, tip, [&](float) { return 5 * k; }, 8 * k, 6 * k);
  for (P& p : shade) p.x += scale_ * (3 + 5 * b.lift) * k, p.y += scale_ * (9 + 12 * b.lift) * k;
  lay(shade, c8(0, 0, 0), c8(0, 0, 0), 0.34f - 0.14f * b.lift, 9);
  lay(band(0, hair, [](float) { return 0.0f; }, 2.6f * k, 2.0f * k), c8(250, 246, 234), c8(214, 206, 188), 0.93f);
  lay(band(back, tip, stick, 3.6f * k, 2.4f * k), c8(172, 92, 54), c8(84, 38, 24), 1);
  lay({at(-20 * k, stick(-20 * k) - 1), at(-20 * k, -3 * k), at(16 * k, -3 * k), at(24 * k, stick(24 * k) - 1)}, c8(52, 46, 46), c8(20, 18, 19), 1);
  lay({at(hair - 5 * k, stick(hair) + 1), at(hair - 1 * k, -2.5f * k), at(hair + 6 * k, -2.5f * k), at(tip, stick(tip) + 1)}, c8(236, 228, 208), c8(190, 180, 160), 1);
  const P e = at(-4 * k, 6.5f * k);
  cv.disc(e.x, e.y, 2.6f * k * scale_, c8(236, 236, 240), c8(176, 180, 190), 0.9f * b.there * edge(e.x));
}

void StringTile::draw(Canvas& cv, double t) const {
  const std::vector<StringFrame>& F = part_.frames;
  if (F.empty()) return;
  size_t i = size_t(std::lower_bound(F.begin(), F.end(), t, [](const StringFrame& f, double v) { return f.t < v; }) - F.begin());
  i = std::min(i, F.size() - 1);
  drawStrings(cv, F[i]);
  drawBow(cv, bow_[i]);
}

}  // namespace pajupilli
