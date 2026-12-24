// The brass drawn as they are played, tiles as the woodwinds' (src/windtile.h): seen from the side, the lips at the left,
// the bell to the right, a millimetre of the real instrument one of the picture's, the tubes a little thicker.
//   - the valves go down as the model's do (Horn::valve), and a pressed one's loop is lit with the rest of the tube: the
//     lit tube is the one the air goes through, longer for a lower note;
//   - a trombone's slide stands where the model's does (half of the tube it adds), its glides and the arm's vibrato in it;
//   - the lips part as the breath grows; the bell goes up and down as the room hears it (HornPlayer, a trumpet's).
#include <algorithm>
#include <cmath>

#include "tilepaint.h"
#include "windtile.h"

namespace pajupilli {

using namespace video;

void WindTile::buildBrass() {
  const WindShape& s = part_.shape;
  auto has = [&](const char* w) { return s.name.find(w) != std::string::npos; };
  const Rgb gold = c8(232, 186, 96), goldDeep = c8(98, 56, 18), silver = c8(212, 215, 220), silverDeep = c8(82, 88, 98);
  look_ = {gold, goldDeep, silver, c8(255, 190, 104), 0.95f};
  end_ = 1000 * s.end;
  wide_ = 1.25f;
  auto limb = [&](std::vector<Limb>& to, std::vector<P> at, float half, Rgb base, Rgb deep) {
    to.push_back({at, std::vector<float>(at.size(), wide_ * half), base, deep, 0.95f, 0});
  };
  // Half a turn from (x, y0) to (x, y1), bulging to the right (dir 1) or the left (-1).
  auto bow = [](float x, float y0, float y1, int dir) {
    std::vector<P> o;
    const float r = 0.5f * (y1 - y0);
    for (int i = 0; i <= 24; ++i) {
      const float a = float(M_PI) * i / 24;
      o.push_back({x + dir * std::fabs(r) * std::sin(a), y0 + r * (1 - std::cos(a))});
    }
    return o;
  };
  // The bell: from (x0, y) to its rim at x1, a Bessel horn's: its half width falls from the rim's (the model's own) as
  // (1 + the way in / b)^-g, with g what makes it the tube's at x0. (The shape's bore is too coarse for the last centimetres.)
  auto bell = [&](float x0, float x1, float y, float b, float tube) {
    Limb l{{}, {}, gold, goldDeep, 0.95f, 0};
    const float wide = 500 * s.bore.back(), g = std::log(wide / tube) / std::log(1 + (x1 - x0) / b);
    for (int i = 0; i <= 160; ++i) {
      const float u = 1 - i / 160.0f, in = (x1 - x0) * u * u * u;  // (closer where it flares)
      l.at.push_back({x1 - in, y}), l.half.push_back(wide * std::pow(1 + in / b, -g));
    }
    const float rim = l.half.back();
    limbs_.push_back(l);
    limbs_.push_back({{{x1 - 1.5f, y}, {x1 + 2, y}}, {rim + 1.5f, rim + 1.5f}, c8(248, 214, 140), goldDeep, 0.95f, 0});
  };
  auto mouthpiece = [&](float len, float cup) {
    Limb l{{}, {}, silver, silverDeep, 0.95f, 0};
    for (int i = 0; i <= 24; ++i) {
      const float u = i / 24.0f;
      l.at.push_back({u * len, 0});
      l.half.push_back(wide_ * (u < 0.06f ? cup : lerp(0.34f * cup, 0.92f * cup, std::pow(std::clamp(1 - (u - 0.06f) / 0.36f, 0.0f, 1.0f), 0.7f)) + 0.06f * cup * u));
    }
    limbs_.push_back(l);
  };
  // A run of tube widening along the path to the rim at its end, as the model's own bore does so far from its rim (x
  // stretch: the picture's tube is shorter than the real one); the last 60 mm a Bessel horn's (the shape's bore too coarse).
  auto widening = [&](const std::vector<P>& at, float stretch) {
    Limb l{at, std::vector<float>(at.size()), gold, goldDeep, 0.95f, 0};
    auto bore = [&](float in) {
      const float u = std::clamp(1 - in * stretch / end_, 0.0f, 1.0f) * float(s.bore.size() - 1);
      const size_t k = std::min(size_t(u), s.bore.size() - 2);
      return 500 * lerp(s.bore[k], s.bore[k + 1], u - k);
    };
    const float rim = 500 * s.bore.back(), r60 = bore(60), g = std::log(rim / r60) / std::log(1 + 60 / 15.0f);
    float in = 0;
    for (size_t i = at.size(); i-- > 0;) {
      if (i + 1 < at.size()) in += std::hypot(at[i + 1].x - at[i].x, at[i + 1].y - at[i].y);
      l.half[i] = std::max(wide_ * 6.0f, (in < 60 ? rim * std::pow(1 + in / 15, -g) : bore(in)) + 1);
    }
    // (the bore's steps smoothed out over ~30 mm, less and less towards the rim; the start as thin as the tube before it)
    std::vector<float> to_rim(at.size(), 0.0f), from(at.size(), 0.0f);
    for (size_t i = 1; i < at.size(); ++i) from[i] = from[i - 1] + std::hypot(at[i].x - at[i - 1].x, at[i].y - at[i - 1].y);
    for (size_t i = 0; i < at.size(); ++i) to_rim[i] = from.back() - from[i];
    const std::vector<float> raw = l.half;
    for (size_t i = 0; i < at.size(); ++i) {
      const float reach = std::min(30.0f, 0.4f * std::min(to_rim[i], from[i]));
      float sum = 0, weight = 0;
      for (size_t k = 0; k < at.size(); ++k) {
        const float w = std::max(0.0f, 1 - std::fabs(from[k] - from[i]) / (reach + 0.01f));
        sum += w * raw[k], weight += w;
      }
      l.half[i] = lerp(std::min(sum / weight, wide_ * 5.8f), sum / weight, ease(from[i] / 260));
    }
    return l;
  };
  auto arc = [](P c, float r, float a0, float a1) {  // (degrees, 0 to the right, 90 down)
    std::vector<P> o;
    const int n = std::max(4, int(std::fabs(a1 - a0) / 6));
    for (int i = 0; i <= n; ++i) o.push_back({c.x + r * std::cos(kDeg * lerp(a0, a1, float(i) / n)), c.y + r * std::sin(kDeg * lerp(a0, a1, float(i) / n))});
    return o;
  };
  auto onward = [](std::vector<P>* to, P b, int n) {
    const P a = to->back();
    for (int i = 1; i <= n; ++i) to->push_back({lerp(a.x, b.x, float(i) / n), lerp(a.y, b.y, float(i) / n)});
  };
  auto join = [](std::vector<P>* to, const std::vector<P>& more) { to->insert(to->end(), more.begin(), more.end()); };
  auto rimOf = [&](const Limb& l) {
    const P a = l.at[l.at.size() - 2], b = l.at.back();
    const float d = std::hypot(b.x - a.x, b.y - a.y), ux = (b.x - a.x) / d, uy = (b.y - a.y) / d, r = l.half.back() + 1.5f;
    return Limb{{{b.x - 1.5f * ux, b.y - 1.5f * uy}, {b.x + 2.5f * ux, b.y + 2.5f * uy}}, {r, r}, c8(248, 214, 140), goldDeep, 0.95f, 0};
  };
  if (s.family == "horn") {
    // The horn: the leadpipe to the coil's top, once round it, in to the valves; out of them round again, widening, and
    // away under the coil to the bell. The valves' loops hang inside the coil.
    lean_ = 0, chestX_ = -52;
    const P c{250, 112};
    constexpr float vy = 92, r = 116, R = 128;
    std::vector<P> in = {{0, 0}, {80, 0}, {150, -2}};
    join(&in, arc(c, r, -100, 180 + 8));
    in.push_back({c.x - 104, c.y - 32}), in.push_back({c.x - 88, vy - 6}), in.push_back({c.x - 66, vy});
    std::vector<P> tail = {{c.x + 70, vy}, {c.x + 96, vy + 2}, {c.x + 116, vy - 4}};
    std::vector<P> out = arc(c, R, -14, -270);
    onward(&out, {out.back().x + 40, out.back().y + 3}, 6);
    onward(&out, {out.back().x + 150, out.back().y + 28}, 40);
    limb(limbs_, in, 5.8f, gold, goldDeep);
    const int n = std::min(4, s.valves);
    std::vector<std::vector<P>> loop;
    static constexpr float kLong[4] = {52, 28, 74, 40};
    for (int k = 0; k < n; ++k) {
      const float x = k < 3 ? c.x - 48 + 44 * k : c.x - 80, w = 9;
      std::vector<P> o = {{x - w, vy}, {x - w, vy + kLong[k]}};
      join(&o, arc({x, vy + kLong[k]}, w, 180, 0));
      o.push_back({x + w, vy});
      loop.push_back(o);
    }
    for (const auto& o : loop) limb(limbs_, o, 4.8f, gold, goldDeep);
    std::vector<P> through = {{c.x - 66, vy}, {c.x + 70, vy}};
    limb(limbs_, through, 5.8f, gold, goldDeep);
    limb(limbs_, tail, 5.8f, gold, goldDeep);
    for (int k = 0; k < n; ++k) {
      const float x = k < 3 ? c.x - 48 + 44 * k : c.x - 80;
      limb(limbs_, {{x - 15, vy}, {x + 15, vy}}, 13, silver, silverDeep);
      pistons_.push_back({{x, vy}, 0, 13, true});
    }
    limbs_.push_back(widening(out, 1.7f)), limbs_.push_back(rimOf(limbs_.back()));
    mouthpiece(78, 9.5f);
    join(&in, through), join(&in, tail), join(&in, out);
    runs_.push_back({in});
    for (int k = 0; k < n; ++k) runs_.push_back({loop[size_t(k)], k});
    return;
  }
  if (s.family == "tuba") {
    // The tuba: the leadpipe from the lips over the body to the pistons, out of them into the inner branch, and from there
    // widening all the way: up, over the top bow, down the near side, round the bottom bow and up to the bell.
    lean_ = 7 * kDeg, chestX_ = -58;
    const float big = std::clamp(s.end / 5.4f, 0.7f, 1.2f);  // (an F tuba's smaller)
    const float left = 165, inner = left + 104, axis = left + 262 * big, top = -250 * big, low = 330 * big, vy = 96;
    std::vector<P> in = {{0, 0}, {70, 0}, {120, 6}, {150, 22}, {166, 48}, {172, 76}, {186, 92}, {206, vy}};
    const int n = std::min(4, s.valves);
    std::vector<P> through = {{206, vy}, {206 + 36.0f * n, vy}};
    const float xo = through.back().x;
    std::vector<P> out = {{xo, vy}};
    const float bend = 0.5f * (xo + 20 - inner);
    join(&out, arc({xo, vy + 20}, 20, -90, 0));
    out.push_back({xo + 20, 226}), join(&out, arc({inner + bend, 226}, std::fabs(bend), 0, 180));
    onward(&out, {inner, top}, 20), join(&out, arc({0.5f * (left + inner), top}, 0.5f * (inner - left), 0, -180));
    onward(&out, {left, low}, 30), join(&out, arc({0.5f * (left + axis), low}, 0.5f * (axis - left), 180, 0));
    onward(&out, {axis, -520 * big}, 90);
    limbs_.push_back(widening(out, 1.15f)), limbs_.push_back(rimOf(limbs_.back()));
    std::vector<std::vector<P>> loop;
    static constexpr float kLong[4] = {58, 30, 92, 150};
    for (int k = 0; k < n; ++k) {
      const float x = 224 + 36.0f * k, w = 10, y0 = vy + 40;
      std::vector<P> o = {{x - w, y0}, {x - w, y0 + kLong[k]}};
      join(&o, arc({x, y0 + kLong[k]}, w, 180, 0));
      o.push_back({x + w, y0});
      loop.push_back(o);
      limb(limbs_, o, 6.5f, gold, goldDeep);
    }
    limb(limbs_, in, 7.2f, gold, goldDeep);
    for (int k = 0; k < n; ++k) {
      const float x = 224 + 36.0f * k;
      limb(limbs_, {{x, 20}, {x, 160}}, 12.6f, silver, silverDeep);
      for (float y : {20.0f, 154.0f}) limb(limbs_, {{x, y - 6}, {x, y + 6}}, 14, gold, goldDeep);
      pistons_.push_back({{x, 14}, 20, 11, false});
    }
    mouthpiece(94, 15);
    join(&in, through), join(&in, out);
    runs_.push_back({in});
    for (int k = 0; k < n; ++k) runs_.push_back({loop[size_t(k)], k});
    return;
  }
  if (s.slide > 0) {
    // The trombone: the hand slide ahead of the lips, its lower tube going on back past them over the shoulder, the
    // tuning bow behind, the bell above; the trigger's loop within the bell's bend.
    lean_ = 12 * kDeg;
    constexpr float low = 80, up = -76, back = -205, rim = 335, joint = 92, tip = 742;
    chestY_ = 78;
    bell(back, rim, up, 14, wide_ * 8.5f);
    limb(limbs_, bow(back, low, up, -1), 8.5f, gold, goldDeep);
    limb(limbs_, {{back, low}, {joint, low}}, 7.2f, gold, goldDeep);
    std::vector<P> loop = {{-62, low}, {-62, -10}};
    for (int i = 1; i < 24; ++i) loop.push_back({-83 + 21 * std::cos(float(M_PI) * i / 24), -10 - 21 * std::sin(float(M_PI) * i / 24)});
    loop.push_back({-104, -10}), loop.push_back({-104, low});
    limb(limbs_, loop, 6.2f, gold, goldDeep);
    limb(limbs_, {{-70, low}, {-54, low}}, 14, silver, silverDeep);  // (the rotor's case)
    for (float x : {back + 14, -20.0f}) limb(limbs_, {{x, up + 8}, {x, low - 8}}, 2.2f, gold, goldDeep);  // (the bell's stays)
    limb(limbs_, {{joint - 16, low}, {joint + 6, low}}, 10, silver, silverDeep);
    limb(limbs_, {{60, 0}, {tip - 40, 0}}, 6.6f, silver, silverDeep);  // (the inner slide)
    limb(limbs_, {{joint, low}, {tip - 40, low}}, 6.6f, silver, silverDeep);
    limb(limbs_, {{joint + 4, 0}, {joint + 4, low}}, 3, gold, goldDeep);
    mouthpiece(84, 13);
    limb(slideLimbs_, {{joint + 34, 0}, {tip, 0}}, 8.2f, gold, goldDeep);
    limb(slideLimbs_, {{joint + 34, low}, {tip, low}}, 8.2f, gold, goldDeep);
    limb(slideLimbs_, bow(tip, 0, low, 1), 8.2f, gold, goldDeep);
    limb(slideLimbs_, {{joint + 46, 0}, {joint + 46, low}}, 3.4f, silver, silverDeep);  // (where the hand holds it)
    for (float y : {0.0f, low}) limb(slideLimbs_, {{joint + 30, y}, {joint + 40, y}}, 9.8f, silver, silverDeep);
    for (const WindFrame& f : part_.frames) slideMost_ = std::max(slideMost_, 500 * f.slide);
    pistons_.push_back({{-62, low}, 0, 11, true});
    runs_.push_back({{{0, 0}, {tip, 0}}, -1, false, true});
    runs_.push_back({bow(tip, 0, low, 1), -1, true, false});
    runs_.push_back({{{-62, low}, {tip, low}}, -1, false, true});
    runs_.push_back({loop, 0});
    std::vector<P> rest = {{-62, low}};
    for (const P& p : bow(back, low, up, -1)) rest.push_back(p);
    rest.push_back({rim, up});
    runs_.push_back({rest});
    return;
  }
  // The trumpet: the leadpipe from the lips over to the tuning slide, back through the valves, round behind and forward
  // to the bell; each valve's loop where a player sees it (the first's towards the player, the third's ahead).
  lean_ = 15 * kDeg;
  chestX_ = -46;
  constexpr float lead = -15, line = 13, low = 66, front = 392, rear = 92, rim = 482;
  constexpr float vx[3] = {212, 244, 276}, vTop = -34, vBottom = 98;
  bell(rear, rim, line, 9, wide_ * 6.2f);
  limb(limbs_, bow(rear, low, line, -1), 6.2f, gold, goldDeep);
  limb(limbs_, {{rear, low}, {vx[0], low}}, 6.2f, gold, goldDeep);
  limb(limbs_, {{vx[2], low}, {front, low}}, 6.2f, gold, goldDeep);
  limb(limbs_, bow(front, lead, low, 1), 6.4f, gold, goldDeep);
  limb(limbs_, {{70, 0}, {110, lead}, {front, lead}}, 6.0f, gold, goldDeep);
  for (float y : {lead, low}) limb(limbs_, {{front - 34, y}, {front - 8, y}}, 7.6f, silver, silverDeep);
  std::vector<P> loop[3];
  auto loopOf = [&](float x0, float x1, float y0, float y1, int dir) {
    std::vector<P> o = {{x0, y0}, {x1, y0}};
    for (const P& p : bow(x1, y0, y1, dir)) o.push_back(p);
    o.push_back({x0, y1});
    return o;
  };
  loop[0] = loopOf(vx[0], 160, 28, 49, -1), loop[1] = loopOf(vx[1] + 4, vx[1] + 6, 26, 50, 1), loop[2] = loopOf(vx[2], 352, 28, 49, 1);
  for (int k : {0, 2}) limb(limbs_, loop[k], 5.4f, gold, goldDeep);
  for (int k = 0; k < 3; ++k) {
    const float x = vx[k];
    limb(limbs_, {{x, vTop}, {x, vBottom}}, 11.2f, silver, silverDeep);
    limb(limbs_, {{x, vTop - 5}, {x, vTop + 7}}, 12.6f, gold, goldDeep);
    limb(limbs_, {{x, vBottom - 9}, {x, vBottom + 5}}, 12.6f, gold, goldDeep);
    pistons_.push_back({{x, vTop - 6}, 17, 9.5f, has("rotary")});
  }
  limb(limbs_, loop[1], 4.6f, gold, goldDeep);  // (the second's small one, towards the viewer)
  if (has("muted")) {
    Limb l{{}, {}, c8(150, 156, 166), c8(48, 52, 60), 0.9f, 0};
    for (int i = 0; i <= 20; ++i) l.at.push_back({lerp(rim - 34, rim + 46, i / 20.0f), line}), l.half.push_back(lerp(31, 49, i / 20.0f));
    limbs_.insert(limbs_.begin(), l);  // (its end out of the bell)
    limbs_.push_back({{{rim + 44, line}, {rim + 50, line}}, {50, 50}, c8(196, 70, 52), c8(70, 20, 16), 0.6f, 0});
  }
  mouthpiece(88, 11.5f);
  std::vector<P> in = {{0, 0}, {70, 0}, {110, lead}, {front, lead}};
  for (const P& p : bow(front, lead, low, 1)) in.push_back(p);
  in.push_back({vx[2], low}), in.push_back({vx[0], low}), in.push_back({rear, low});
  for (const P& p : bow(rear, low, line, -1)) in.push_back(p);
  in.push_back({rim, line});
  runs_.push_back({in});
  for (int k = 0; k < 3; ++k) runs_.push_back({loop[k], k});
}

// What moves on it: the slide over the body, the valves' buttons.
void WindTile::drawBrassParts(Canvas& cv, const Pose& q, const WindFrame& f) const {
  if (!slideLimbs_.empty()) {
    std::vector<Limb> out = slideLimbs_;
    for (Limb& l : out)
      for (P& p : l.at) p.x += 500 * f.slide;  // (two legs: half the tube it adds)
    drawShadow(cv, q, out);
    for (const Limb& l : out) drawLimb(cv, l, q);
  }
  const Rgb silver = look_.metal, pearl = c8(246, 242, 232);
  for (size_t i = 0; i < pistons_.size() && i < 4; ++i) {
    const Piston& p = pistons_[i];
    const float down = std::clamp(f.valve[i], 0.0f, 1.0f);
    if (p.rotor) {  // (its cap turned a quarter)
      const P c = place(p.top, q);
      const float r = std::max(2.5f, scale_ * p.r), a = q.turn + down * 0.5f * float(M_PI);
      cv.disc(c.x, c.y, r, mix(silver, pearl, 0.4f), scale(silver, 0.6f), 1);
      cv.strokeSegment(c.x - 0.7f * r * std::cos(a), c.y - 0.7f * r * std::sin(a), c.x + 0.7f * r * std::cos(a), c.y + 0.7f * r * std::sin(a), 0.16f * r, 0.16f * r, 1e9f);
      cv.strokeApply(c8(70, 44, 20), 0.9f);
      continue;
    }
    const float y = p.top.y - 24 + p.way * down;
    const P top = place({p.top.x, y}, q), foot = place(p.top, q), l = place({p.top.x - p.r, y}, q), r = place({p.top.x + p.r, y}, q);
    const float stem = std::max(1.0f, 2.6f * scale_), cap = std::max(1.4f, 3.4f * scale_);
    cv.strokeSegment(top.x, top.y, foot.x, foot.y, stem, stem, 1e9f), cv.strokeApply(scale(silver, 0.78f), 1);
    cv.strokeSegment(l.x + 1, l.y + 2, r.x + 1, r.y + 2, cap, cap, 1e9f), cv.strokeApply(c8(0, 0, 0), 0.35f);
    cv.strokeSegment(l.x, l.y, r.x, r.y, cap, cap, 1e9f), cv.strokeApply(silver, 1);
    const float in = 0.72f;
    cv.strokeSegment(lerp(top.x, l.x, in), lerp(top.y, l.y, in) - 0.35f * cap, lerp(top.x, r.x, in), lerp(top.y, r.y, in) - 0.35f * cap, 0.55f * cap, 0.55f * cap, 1e9f);
    cv.strokeApply(mix(pearl, look_.light, 0.55f * down), 1);
  }
}

// The air's light through the tube it goes through now.
void WindTile::drawBrassColumn(Canvas& cv, const Pose& q, const WindFrame& f, float level) const {
  if (level < 0.004f) return;
  const float wide = std::max(1.4f, 3.4f * scale_), reach = 8 * wide, ext = 500 * f.slide;
  Veil veil(cv);
  for (const Run& r : runs_) {
    const float amp = level * (r.valve < 0 ? 1.0f : std::clamp(f.valve[r.valve], 0.0f, 1.0f));
    if (amp < 0.004f) continue;
    for (size_t i = 0; i + 1 < r.at.size(); ++i) {
      P a = r.at[i], b = r.at[i + 1];
      if (r.slides) a.x += ext;
      if (r.slides || (r.stretches && i + 2 == r.at.size())) b.x += ext;
      veil.segment(place(a, q), place(b, q), reach, [&](float d2, float) { return amp * std::exp(-0.5f * std::sqrt(d2) / wide - 0.05f * d2 / (wide * wide)); });
    }
  }
  const Rgb light = look_.light, core = mix(light, c8(255, 255, 255), 0.45f);
  veil.apply([&](float* p, float m) {
    Canvas::screen(p, light, 0.34f * m);
    Canvas::blend(p, core, 0.78f * m * std::sqrt(m));
  });
}

// The two lips at the cup, apart by the breath.
void WindTile::drawLips(Canvas& cv, const Pose& q, float level) const {
  const Rgb rose = mix(th_.hand[2], c8(214, 96, 88), 0.45f);
  for (int side : {-1, 1}) {
    const float open = 4.5f + 5.5f * level;
    const P a = place({-15, side * (open + 6)}, q), b = place({-6, side * open}, q);
    const float r = std::max(1.6f, 5.2f * scale_);
    cv.strokeSegment(a.x + 1, a.y + 2, b.x + 1, b.y + 2, r, 0.9f * r, 1e9f), cv.strokeApply(c8(0, 0, 0), 0.30f);
    cv.strokeSegment(a.x, a.y, b.x, b.y, r, 0.9f * r, 1e9f), cv.strokeApply(mix(rose, look_.light, 0.25f * level), 1);
  }
}

}  // namespace pajupilli
