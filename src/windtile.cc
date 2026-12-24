// A woodwind drawn as it is played: src/windtile.h.
#include "windtile.h"

#include <algorithm>
#include <cctype>
#include <cmath>

#include "tilepaint.h"

namespace pajupilli {

using namespace video;

namespace {

constexpr float kEye = 30 * kDeg;             // the pictures are taken from this far over the horizontal
constexpr double kLungs = 4e-3;               // the air a player spends of a full breath (m^3)
constexpr float kLeast = 0.12f;               // the lungs are never drawn emptier
constexpr float kLungTop = 178, kLungTall = 265, kLungWide = 116;  // under the lips, and a lobe's size (mm)

}  // namespace

bool windTileFits(const WindShape& s) {
  if ((s.family == "trumpet" || s.family == "trombone" || s.family == "horn" || s.family == "tuba") && s.valves > 0 && s.bore.size() >= 2 && s.end > 0) return true;
  if (s.holes.size() < 5 || s.bore.size() < 2 || !(s.end > 0)) return false;
  for (const char* no : {"bagpipe", "panflute", "ocarina", "bottle"})
    if (s.family == no) return false;
  return true;
}

std::string windLabel(const std::string& name) {
  std::string l = name;
  for (char& c : l)
    if (c == '-') c = ' ';
  if (l == "flute c") l = "flute";
  if (l == "alto" || l == "bass") l += " flute";
  if (l == "clarinet a") l = "clarinet in A";
  if (!l.empty()) l[0] = char(std::toupper(static_cast<unsigned char>(l[0])));
  return l;
}

WindTile::WindTile(WindPart part, float x, float y, float w, float h, const Theme& th) : part_(std::move(part)), th_(th), x_(x), y_(y), w_(w), h_(h) {
  std::vector<float> blown;
  for (WindFrame& f : part_.frames) {
    if (f.down <= -0.99f) f.down = f.side = 0, f.moves = false;  // (not posed yet)
    if (f.on) blown.push_back(f.lung);
    still_ = still_ && !f.moves;
  }
  if (!blown.empty()) {
    const auto at = blown.begin() + long((blown.size() - 1) * 95 / 100);
    std::nth_element(blown.begin(), at, blown.end());
    lungPeak_ = std::max(1.0f, *at);
  }
  // (the pose before the first one: the first)
  const auto posed = std::find_if(part_.frames.begin(), part_.frames.end(), [](const WindFrame& f) { return f.moves; });
  for (auto it = part_.frames.begin(); it != posed && posed != part_.frames.end(); ++it) it->down = posed->down, it->side = posed->side, it->moves = true;
  brass_ = part_.shape.valves > 0;
  if (brass_) buildBrass();
  else build();
  prepareBreath();
  // (the chest beside the instrument, never behind it, that the valve and the lungs are seen)
  if (brass_) (void)0;  // (buildBrass)
  else if (part_.shape.family == "bassoon") chestX_ = -48, chest_ = 1.25f;
  else if (foldAt_ > 0) chestX_ = -34;
  else if (!part_.shape.transverse) chestX_ = -190, chest_ = 0.95f;
  // (fitted into its place: everything it reaches in every pose it takes, and the lungs, about the lips)
  float x0 = chestX_ - chest_ * (kLungWide + 12), x1 = std::max(20.0f, chestX_ + chest_ * (kLungWide + 12)), y0 = chestX_ < -100 ? -50 : -20, y1 = chestY_ + chest_ * (kLungTop + kLungTall);
  auto reach = [&](const Pose& q) {
    const float c = std::cos(q.turn), s = std::sin(q.turn);
    for (const std::vector<Limb>* ls : {&limbs_, &slideLimbs_})
     for (const Limb& l : *ls)
      for (size_t i = 0; i < l.at.size(); ++i) {
        const float px = l.at[i].x + (ls == &slideLimbs_ ? slideMost_ : 0), py = l.at[i].y * q.along, r = l.half[i] + 6, ax = q.at.x, ay = q.at.y;
        x0 = std::min(x0, ax + px * c - py * s - r), x1 = std::max(x1, ax + px * c - py * s + r);
        y0 = std::min(y0, ay + px * s + py * c - r), y1 = std::max(y1, ay + px * s + py * c + r);
      }
  };
  auto chest = [&](const Pose& q) {  // (it goes with the lips)
    x0 = std::min(x0, q.at.x + chestX_ - chest_ * (kLungWide + 12)), x1 = std::max(x1, q.at.x + chestX_ + chest_ * (kLungWide + 12));
    y0 = std::min(y0, q.at.y - 20), y1 = std::max(y1, q.at.y + chestY_ + chest_ * (kLungTop + kLungTall));
  };
  reach(poseOf(WindFrame{}));
  if (!still_)
    for (size_t i = 0; i < part_.frames.size(); i += 20) reach(poseOf(part_.frames[i])), chest(poseOf(part_.frames[i]));
  scale_ = std::min(w_ / (x1 - x0), h_ / (y1 - y0));
  lips_ = {x_ + 0.5f * w_ - 0.5f * scale_ * (x0 + x1), y_ + 0.5f * h_ - 0.5f * scale_ * (y0 + y1)};
}

// The bore's middle x mm from its top: along the crook, down the body, and up again after the fold.
WindTile::P WindTile::boreAt(float x) const {
  if (!crook_.empty() && x < crookEnd_) {
    const float u = std::clamp(x / crookEnd_, 0.0f, 1.0f) * float(crook_.size() - 1);
    const size_t i = std::min(size_t(u), crook_.size() - 2);
    return {lerp(crook_[i].x, crook_[i + 1].x, u - i), lerp(crook_[i].y, crook_[i + 1].y, u - i)};
  }
  const P top = crook_.empty() ? P{0, crookEnd_} : crook_.back();  // (no crook: crookEnd_ the head over the bore's top)
  const float s = crook_.empty() ? x : x - crookEnd_;
  if (foldAt_ < 0 || x <= foldAt_) return {top.x, top.y + s};
  const float bottom = top.y + foldAt_ - crookEnd_;
  return {top.x + foldGap_, bottom - (x - foldAt_)};
}

void WindTile::build() {
  const WindShape& s = part_.shape;
  const std::string &fam = s.family, &name = s.name;
  end_ = 1000 * s.end;
  auto radius = [&](float x) {  // (the bore's, mm)
    const float u = std::clamp(x / end_, 0.0f, 1.0f) * float(s.bore.size() - 1);
    const size_t i = std::min(size_t(u), s.bore.size() - 2);
    return 500 * lerp(s.bore[i], s.bore[i + 1], u - i);
  };
  auto has = [&](const char* w) { return name.find(w) != std::string::npos; };
  const Rgb silver = c8(206, 210, 216), brass = c8(214, 176, 98), ivory = c8(236, 226, 204), cane = c8(222, 188, 122), ebonite = c8(44, 44, 49);
  const Rgb silverDeep = c8(84, 90, 100), brassDeep = c8(96, 62, 24), ivoryDeep = c8(150, 134, 104), caneDeep = c8(140, 98, 48), ebDeep = c8(12, 12, 14);
  const bool bassoon = fam == "bassoon", sax = fam == "sax", clarinet = fam == "clarinet", oboe = fam == "oboe";
  const bool doubleReed = bassoon || oboe || fam == "duduk" || fam == "shawm" || fam == "shehnai";
  const bool duct = fam == "recorder" || fam == "whistle";
  const bool metalFlute = s.transverse && !has("baroque");
  // The materials. (light: the air's, the organ's stop lamps' amber)
  look_ = {c8(74, 64, 60), c8(16, 13, 13), silver, c8(255, 190, 104), 0.55f};  // (grenadilla)
  float wall = 7;
  if (bassoon) look_.base = c8(150, 62, 34), look_.deep = c8(44, 14, 10), look_.gloss = 0.6f;  // (varnished maple)
  if (sax) look_.base = c8(232, 190, 104), look_.deep = c8(104, 62, 22), look_.metal = c8(240, 208, 134), look_.gloss = 0.9f, wall = 1, wide_ = 1.2f;
  if (metalFlute) look_.base = c8(214, 217, 222), look_.deep = c8(84, 90, 100), look_.gloss = 0.9f, wall = 1.2f;
  if (has("baroque") || has("classical") || fam == "recorder" || fam == "shawm") look_.base = c8(206, 158, 92), look_.deep = c8(96, 58, 26), look_.metal = brass, look_.gloss = 0.4f;  // (boxwood)
  if (fam == "duduk" || fam == "shehnai" || fam == "shakuhachi") look_.base = c8(178, 118, 66), look_.deep = c8(76, 42, 20), look_.metal = brass, look_.gloss = 0.35f;
  if (fam == "whistle") look_.base = brass, look_.deep = brassDeep, look_.gloss = 0.8f, wall = 1;
  if (fam == "recorder") wall = 6, wide_ = 1.4f;

  auto limb = [&](Rgb base, Rgb deep, float gloss, float flat = 0) -> Limb& {
    limbs_.push_back({{}, {}, base, deep, gloss, flat});
    return limbs_.back();
  };
  auto curve = [](P a, P b, P c, P d, int n, std::vector<P>* out) {
    for (int i = 0; i <= n; ++i) {
      const float u = float(i) / n, v = 1 - u, w0 = v * v * v, w1 = 3 * v * v * u, w2 = 3 * v * u * u, w3 = u * u * u;
      out->push_back({w0 * a.x + w1 * b.x + w2 * c.x + w3 * d.x, w0 * a.y + w1 * b.y + w2 * c.y + w3 * d.y});
    }
  };
  auto evenly = [](const std::vector<P>& in, int n) {  // (points at even distances along a line)
    std::vector<float> at(1, 0.0f);
    for (size_t i = 1; i < in.size(); ++i) at.push_back(at.back() + std::hypot(in[i].x - in[i - 1].x, in[i].y - in[i - 1].y));
    std::vector<P> out;
    size_t k = 0;
    for (int i = 0; i <= n; ++i) {
      const float d = at.back() * float(i) / n;
      while (k + 2 < at.size() && at[k + 1] < d) ++k;
      const float u = std::clamp((d - at[k]) / std::max(1e-6f, at[k + 1] - at[k]), 0.0f, 1.0f);
      out.push_back({lerp(in[k].x, in[k + 1].x, u), lerp(in[k].y, in[k + 1].y, u)});
    }
    return out;
  };
  // A body from x = a to b along the bore, its half width by `half` (mm, before the widening).
  auto body = [&](float a, float b, Rgb base, Rgb deep, float gloss, auto&& half) {
    Limb& l = limb(base, deep, gloss);
    const int n = std::max(2, int(std::fabs(b - a) / end_ * 160));
    for (int i = 0; i <= n; ++i) {
      const float x = lerp(a, b, float(i) / n);
      l.at.push_back(boreAt(x)), l.half.push_back(wide_ * half(x));
    }
  };
  auto wood = [&](float x) { return radius(x) + wall; };
  auto ring = [&](float x, float len, float over, Rgb base, Rgb deep) { body(x, x + len, base, deep, 0.9f, [&](float q) { return wood(q) + over; }); };

  if (bassoon) {
    // The reed and the bocal from the lips over to the wing joint, down into the boot, up the long joint to the bell
    // (bore lengths of a Heckel's: the design's; a contrabassoon the same, twice the size).
    const float k = end_ / 2625.5f;
    lean_ = 9 * kDeg;
    crookEnd_ = 355 * k, foldAt_ = 1240 * k, foldGap_ = 46 * k * wide_;
    std::vector<P> c = {{0, 0}};
    curve({42 * k, -37 * k}, {127 * k, -112 * k}, {272 * k, -70 * k}, {277 * k, 63 * k}, 40, &c);
    crook_ = evenly(c, 60);
    auto wing = [&](float) { return 21 * k; };
    auto longJoint = [&](float x) { return (19 + 3 * (x / k - 1640) / 620) * k; };
    auto bell = [&](float x) {
      const float u = std::clamp((x / k - 2260) / 340, 0.0f, 1.0f);
      return (23 + 8 * std::sin(float(M_PI) * std::min(1.0f, 0.25f + 0.62f * u))) * k;
    };
    body(1660 * k, 2270 * k, look_.base, look_.deep, look_.gloss, longJoint);
    body(2262 * k, 2603 * k, look_.base, look_.deep, look_.gloss, bell);
    body(2600 * k, 2625.5f * k, ivory, ivoryDeep, 0.5f, [&](float) { return 29 * k; });
    body(2254 * k, 2268 * k, silver, silverDeep, 0.9f, [&](float) { return 24.5f * k; });
    body(352 * k, 860 * k, look_.base, look_.deep, look_.gloss, wing);
    body(350 * k, 364 * k, silver, silverDeep, 0.9f, [&](float) { return 22.5f * k; });
    // (the boot, both bores in one oval of wood, its metal cap and band)
    const P mid = {boreAt(foldAt_).x + 0.5f * foldGap_, boreAt(foldAt_).y};
    auto oval = [&](float up0, float up1, float half, Rgb base, Rgb deep, float gloss) {
      Limb& l = limb(base, deep, gloss, 0.55f);
      for (int i = 0; i <= 12; ++i) l.at.push_back({mid.x, mid.y - lerp(up0, up1, i / 12.0f) * k}), l.half.push_back(half * k * wide_);
    };
    oval(-6, 412, 46, look_.base, look_.deep, look_.gloss);
    oval(-16, 20, 47.5f, silver, silverDeep, 0.8f);
    oval(396, 414, 47.5f, silver, silverDeep, 0.8f);
  } else if (sax && !has("soprano")) {
    const float k = end_ / 1066;
    lean_ = 5 * kDeg;
    crookEnd_ = 215 * k, foldAt_ = 730 * k, foldGap_ = 84 * k;
    std::vector<P> c = {{0, 0}};
    curve({30 * k, -9 * k}, {120 * k, -70 * k}, {196 * k, -60 * k}, {198 * k, 50 * k}, 40, &c);
    crook_ = evenly(c, 50);
    body(foldAt_, end_, look_.base, look_.deep, look_.gloss, [&](float x) { return wood(x) + 3 * k * std::pow((x - foldAt_) / (end_ - foldAt_), 8.0f); });
    Limb& bow = limb(look_.base, look_.deep, look_.gloss);
    for (int i = -1; i <= 25; ++i) {  // (its ends a little up into the legs)
      const float a = float(M_PI) * std::clamp(i, 0, 24) / 24;
      const P p = boreAt(foldAt_);
      bow.at.push_back({p.x + 0.5f * foldGap_ * (1 - std::cos(a)), p.y + 0.5f * foldGap_ * std::sin(a) - (i < 0 || i > 24 ? 8 * k : 0)});
      bow.half.push_back(wide_ * wood(foldAt_));
    }
    body(crookEnd_, foldAt_, look_.base, look_.deep, look_.gloss, wood);
    ring(crookEnd_, 14 * k, 2.5f * k, look_.metal, brassDeep);
    ring(foldAt_ - 10 * k, 10 * k, 2.0f * k, look_.metal, brassDeep);
  } else {
    // (straight: the head over the bore's top where the air is made below the lips, the recorder's beak)
    const float k = end_ / 600;
    if (duct) crookEnd_ = std::min(70.0f, 0.13f * end_);
    const float top = duct ? -crookEnd_ : s.transverse ? -0.09f * end_ : 0;
    const float from = doubleReed ? 0.075f * end_ : clarinet || sax ? 0.11f * end_ : top;
    body(from, end_, look_.base, look_.deep, look_.gloss, [&](float x) {
      const float beak = duct ? std::clamp((x - top) / crookEnd_, 0.0f, 1.0f) : 1;
      return wood(std::max(x, 0.0f)) * (0.5f + 0.5f * std::sqrt(beak));
    });
    if (s.transverse) body(-12 * k, 12 * k, look_.base, look_.deep, look_.gloss, [&](float x) { return wood(0) + 5 * k * std::sqrt(std::max(0.0f, 1 - x * x / (145 * k * k))); });
    if (clarinet || oboe)
      for (float at : {clarinet ? 0.215f : 0.40f, clarinet ? 0.53f : 0.80f, clarinet ? 0.875f : 0.93f}) ring(at * end_, 0.008f * end_, 0.8f, silver, silverDeep);
    if (fam == "recorder")
      for (float at : {0.16f, 0.88f}) ring(at * end_, 0.02f * end_, 2, ivory, ivoryDeep);
    if (metalFlute)
      for (float at : {0.18f, 0.86f}) ring(at * end_, 0.02f * end_, 0.8f, silver, silverDeep);
  }
  // The crook, and what is between the lips.
  if (!crook_.empty()) {
    Limb& l = limb(sax ? look_.base : silver, sax ? look_.deep : silverDeep, 0.9f);
    const float k = end_ / (bassoon ? 2625.5f : 1066.0f);
    for (size_t i = crook_.size() / 9; i < crook_.size(); ++i) {
      const float x = crookEnd_ * float(i) / float(crook_.size() - 1);
      l.at.push_back(crook_[i]), l.half.push_back(sax ? wide_ * wood(x) : wide_ * (radius(x) + 1.2f * k));
    }
  }
  {
    const float len = bassoon ? 58 * end_ / 2625.5f : doubleReed ? 0.075f * end_ : clarinet ? 0.11f * end_ : sax ? 0.085f * end_ : 0;
    if (len > 0) {
      Limb& l = doubleReed ? limb(cane, caneDeep, 0.25f) : limb(ebonite, ebDeep, 0.7f);
      const float neck = wide_ * (doubleReed ? radius(len) + 0.0014f * end_ : wood(len) * 0.92f);
      for (int i = 0; i <= 16; ++i) {
        const float u = i / 16.0f;
        l.at.push_back(boreAt(u * len));
        l.half.push_back(doubleReed ? neck * (u < 0.5f ? lerp(1.9f, 1.5f, 2 * u) : lerp(1.5f, 1, ease(2 * u - 1))) : neck * lerp(0.42f, 1, std::sqrt(std::min(1.0f, 1.25f * u))));
      }
    }
  }
  // The keys: each over its hole, its size the real pad's, a third larger (the bassoon's, small on so long a body, near twice) where its neighbours leave the room.
  std::vector<P> at;
  for (const WindShape::Hole& h : s.holes) {
    float x = 1000 * h.x;
    if (bassoon && std::fabs(x - foldAt_) < 0.018f * end_) x = foldAt_ + (x < foldAt_ ? -0.018f : 0.018f) * end_;  // (over the boot's cap)
    at.push_back(boreAt(x));
  }
  for (size_t i = 0; i < s.holes.size(); ++i) {
    const WindShape::Hole& h = s.holes[i];
    float room = 1e9f;
    for (size_t j = 0; j < at.size(); ++j)
      if (j != i) room = std::min(room, std::hypot(at[j].x - at[i].x, at[j].y - at[i].y));
    Key k;
    k.x = 1000 * h.x, k.at = at[i], k.finger = h.finger;
    const float b = 1000 * h.b, pad = 1000 * h.padR, a = radius(k.x);
    k.vent = b < 0.35f * a;
    k.r = std::min((bassoon ? 1.4f : 1.0f) * std::max(k.finger ? 1.9f * b : 1.35f * pad, 0.0032f * end_), 0.47f * room);
    k.hole = std::min(1.35f * b, 0.66f * k.r);
    // (outwards: away from the other leg; on a straight body the pads' side, the listener's right)
    const bool up = foldAt_ > 0 && k.x > foldAt_;
    k.away = {foldAt_ > 0 && !up ? -1.0f : 1.0f, 0};
    keys_.push_back(k);
  }
}

WindTile::Pose WindTile::poseOf(const WindFrame& f) const {
  Pose q;
  if (brass_) {  // (seen from the side: the bell up and down about the lips)
    q.turn = lean_ * (f.moves ? 0 : 1) + (f.moves ? f.down + std::sin(kEye) * f.side : 0);  // (its swing to the sides seen from kEye up)
    return q;
  }
  if (foldAt_ > 0) {  // (a folded one hangs beside the player: a turn to a side seen as its lean)
    q.turn = lean_ - (f.moves ? f.side : 0);
    if (part_.shape.family != "bassoon") return q;
    // (a bassoon turns about its boot's bottom, on the seat strap, the lips and the chest with it: Tube::setSeated; the
    // bell ahead is seen, from kEye over the horizontal, as a shorter instrument, its rest 13 degrees ahead)
    q.turn = lean_;
    if (!f.moves) return q;
    q.turn = lean_ + f.side;
    q.along = std::cos(13 * kDeg + f.down + kEye) / std::cos(13 * kDeg + kEye);
    const P b = {boreAt(foldAt_).x + 0.5f * foldGap_, boreAt(foldAt_).y};
    auto turned = [&](float a, float k) { return P{b.x * std::cos(a) - k * b.y * std::sin(a), b.x * std::sin(a) + k * b.y * std::cos(a)}; };
    const P was = turned(lean_, 1), is = turned(q.turn, q.along);
    q.at = {was.x - is.x, was.y - is.y};
    return q;
  }
  // (Tube::setPose's axis, x to the listener's right, y towards the listener, z up, seen from kEye over the horizontal)
  const bool across = part_.shape.transverse;
  const float down = f.moves ? f.down : (across ? 8 : 40) * kDeg, side = f.moves ? f.side : 0;
  const float cd = std::cos(down), sd = std::sin(down), cs = std::cos(side), ss = std::sin(side);
  const float ux = across ? -cs * cd : ss * cd, uy = across ? ss * cd : cs * cd, uz = -sd;
  const float sx = ux, sy = uy * std::sin(kEye) - uz * std::cos(kEye);
  q.turn = -std::atan2(sx, sy);
  q.along = std::hypot(sx, sy);
  return q;
}

WindTile::P WindTile::place(P p, const Pose& q) const {
  const float c = std::cos(q.turn), s = std::sin(q.turn), x = p.x, y = p.y * q.along;
  return {lips_.x + scale_ * (q.at.x + x * c - y * s), lips_.y + scale_ * (q.at.y + x * s + y * c)};
}

WindFrame WindTile::frameAt(double t) const {
  const std::vector<WindFrame>& F = part_.frames;
  if (F.empty()) return {};
  auto it = std::lower_bound(F.begin(), F.end(), t, [](const WindFrame& f, double v) { return f.t < v; });
  if (it == F.begin()) return F.front();
  if (it == F.end()) return F.back();
  const WindFrame &a = *(it - 1), &b = *it;
  const float u = float((t - a.t) / std::max(1e-9, b.t - a.t));
  WindFrame f = u < 0.5f ? a : b;
  f.lung = lerp(a.lung, b.lung, u), f.vib = lerp(a.vib, b.vib, u), f.vibDepth = lerp(a.vibDepth, b.vibDepth, u), f.tongue = lerp(a.tongue, b.tongue, u), f.down = lerp(a.down, b.down, u), f.side = lerp(a.side, b.side, u);
  f.slide = lerp(a.slide, b.slide, u), f.mute = lerp(a.mute, b.mute, u);
  for (int i = 0; i < 4; ++i) f.valve[i] = lerp(a.valve[i], b.valve[i], u);
  for (int i = 0; i < WindFrame::kHoles; ++i) f.open[i] = lerp(a.open[i], b.open[i], u);
  return f;
}

// The lungs' fill over the piece: emptied by the air drawn while a note is blown (where the model does not tell it, by the
// pressure's root, a loudest note lasting 9 s); filled in the rests, the last 0.7 s of a long one. A phrase longer than
// the breath spends it evenly to kLeast instead.
void WindTile::prepareBreath() {
  const std::vector<WindFrame>& F = part_.frames;
  if (F.empty()) return;
  std::vector<double> used(F.size(), 0.0);
  for (size_t i = 1; i < F.size(); ++i) {
    const double dt = F[i].t - F[i - 1].t;
    const double d = F[i].air >= 0 && F[i - 1].air >= 0 ? F[i].air - F[i - 1].air : F[i].on ? kLungs / 9 * std::sqrt(std::max(0.0f, F[i].lung) / lungPeak_) * dt : 0.0;
    used[i] = used[i - 1] + std::max(0.0, d) / kLungs;
  }
  float fill = 0.5f;
  size_t i = 0;
  while (i < F.size()) {
    size_t j = i;  // (a rest: i .. j)
    while (j < F.size() && !F[j].on) ++j;
    if (j > i) {
      const double t0 = F[i].t, t1 = j < F.size() ? F[j].t : F.back().t, in = std::min(0.7, t1 - t0);
      const bool more = j < F.size();
      float relaxed = fill;
      for (size_t k = i; k < j; ++k) {
        if (F[k].t < t1 - in || !more) relaxed = fill + (0.5f - fill) * float(1 - std::exp(-(F[k].t - t0) / 1.5)), breath_.push_back({F[k].t, relaxed});
        else breath_.push_back({F[k].t, relaxed + (1 - relaxed) * float(1 - std::exp(-in / 0.2)) * ease(float((F[k].t - (t1 - in)) / std::max(1e-3, in)))});
      }
      fill = more ? relaxed + (1 - relaxed) * float(1 - std::exp(-in / 0.2)) : relaxed;
    }
    i = j;
    while (j < F.size()) {  // (a breath's notes: until a rest of 80 ms or more)
      if (F[j].on) { ++j; continue; }
      size_t k = j;
      while (k < F.size() && !F[k].on) ++k;
      if (k == F.size() || F[k].t - F[j].t >= 0.08) break;
      j = k;
    }
    if (j == i) continue;
    const double spent = used[j - 1] - used[i];
    const float k = spent > fill - kLeast ? float(std::max(0.0f, fill - kLeast) / std::max(1e-9, spent)) : 1.0f, from = fill;
    for (size_t m = i; m < j; ++m) breath_.push_back({F[m].t, fill = from - k * float(used[m] - used[i])});
    i = j;
  }
}

float WindTile::breathAt(double t) const {
  if (breath_.empty()) return 0.5f;
  auto it = std::lower_bound(breath_.begin(), breath_.end(), t, [](const std::pair<double, float>& b, double v) { return b.first < v; });
  if (it == breath_.begin()) return it->second;
  if (it == breath_.end()) return breath_.back().second;
  const auto& a = *(it - 1);
  return lerp(a.second, it->second, float((t - a.first) / std::max(1e-9, it->first - a.first)));
}

// The body's soft shadow, thrown to the lower right.
void WindTile::drawShadow(Canvas& cv, const Pose& q, const std::vector<Limb>& limbs) const {
  const float soft = std::max(3.0f, 10 * scale_), dx = 4 + 6 * scale_, dy = 5 + 9 * scale_;
  Veil veil(cv);
  for (const Limb& l : limbs)
    for (size_t i = 0; i + 1 < l.at.size(); ++i) {
      P a = place(l.at[i], q), b = place(l.at[i + 1], q);
      a.x += dx, a.y += dy, b.x += dx, b.y += dy;
      const float r0 = scale_ * l.half[i], r1 = scale_ * l.half[i + 1];
      // (round at a bend's joints; its ends, and a straight run's joints, square)
      auto bends = [&](size_t j) {
        if (j == 0 || j + 1 >= l.at.size()) return false;
        const P &u = l.at[j - 1], &v = l.at[j], &w = l.at[j + 1];
        return std::fabs((v.x - u.x) * (w.y - v.y) - (v.y - u.y) * (w.x - v.x)) > 0.02f * std::hypot(v.x - u.x, v.y - u.y) * std::hypot(w.x - v.x, w.y - v.y);
      };
      veil.segment(a, b, std::max(r0, r1) + soft, [&](float d2, float u) { return ease((lerp(r0, r1, u) + 0.5f * soft - std::sqrt(d2)) / soft) * ((u <= 0 && !bends(i)) || (u >= 1 && !bends(i + 1)) ? 0.0f : 1.0f); });
    }
  veil.apply([](float* p, float m) { Canvas::blend(p, c8(0, 0, 0), 0.30f * m); });
}

// A round body lit from the upper left.
void WindTile::drawLimb(Canvas& cv, const Limb& l, const Pose& q) const {
  const bool grain = l.gloss < 0.65f && l.gloss > 0.3f;
  float run = 0;  // (px along it so far)
  // (how far a segment is laid over its neighbour at the joint at point i: no seam, and the wedge outside a bend filled)
  auto over = [&](size_t i) {
    if (i == 0 || i + 1 >= l.at.size()) return 0.7f;
    const P a = place(l.at[i - 1], q), b = place(l.at[i], q), c = place(l.at[i + 1], q);
    const float turn = std::fabs(std::remainder(std::atan2(c.y - b.y, c.x - b.x) - std::atan2(b.y - a.y, b.x - a.x), 2 * float(M_PI)));
    return 0.7f + scale_ * l.half[i] * std::tan(0.5f * std::min(turn, 1.5f));
  };
  for (size_t i = 0; i + 1 < l.at.size(); ++i) {
    const P a = place(l.at[i], q), b = place(l.at[i + 1], q);
    const float len = std::hypot(b.x - a.x, b.y - a.y);
    if (len < 1e-3f) continue;
    const float ex = (b.x - a.x) / len, ey = (b.y - a.y) / len, nx = -ey, ny = ex;
    const float r0 = scale_ * l.half[i], r1 = scale_ * l.half[i + 1], before = over(i), after = over(i + 1), R = std::max(r0, r1) + 2 + std::max(before, after);
    const bool first = i == 0, last = i + 2 == l.at.size();
    const int ix0 = std::max(0, int(std::min(a.x, b.x) - R)), ix1 = std::min(cv.width(), int(std::max(a.x, b.x) + R) + 1);
    const int iy0 = std::max(0, int(std::min(a.y, b.y) - R)), iy1 = std::min(cv.height(), int(std::max(a.y, b.y) + R) + 1);
    for (int y = iy0; y < iy1; ++y)
      for (int x = ix0; x < ix1; ++x) {
        const float px = x + 0.5f - a.x, py = y + 0.5f - a.y;
        const float s = px * ex + py * ey, d = px * nx + py * ny;
        if (s < -before || s > len + after) continue;
        const float r = lerp(r0, r1, std::clamp(s / len, 0.0f, 1.0f));
        float cover = std::clamp(r - std::fabs(d) + 0.5f, 0.0f, 1.0f);
        if (first) cover *= std::clamp(s + 0.5f, 0.0f, 1.0f);
        if (last) cover *= std::clamp(len - s + 0.5f, 0.0f, 1.0f);
        if (cover <= 0) continue;
        const float across = std::clamp(d / std::max(r, 0.5f), -1.0f, 1.0f);
        const float n = lerp(across, across * across * across * across * across, l.flat);  // (flat: its middle a plane, its sides round)
        const float z = std::sqrt(std::max(0.0f, 1 - n * n));
        const float side = n * (nx * -0.62f + ny * -0.42f);
        const float lit = std::clamp(0.12f + 0.58f * z + 0.62f * side, 0.0f, 1.0f);
        const float h = std::clamp(n * (nx * -0.36f + ny * -0.24f) + 0.90f * z, 0.0f, 1.0f);
        const float h2 = h * h, h4 = h2 * h2, h16 = h4 * h4 * h4 * h4;
        Rgb c = mix(l.deep, l.base, lit);
        if (grain) {  // (the wood's figure: long streaks, wavering slowly)
          const float w = across * r / std::max(0.4f, scale_), v = (run + s) / std::max(0.4f, scale_);
          c = scale(c, 1 + 0.050f * std::sin(0.55f * w + 1.3f * std::sin(0.011f * v)) + 0.030f * std::sin(1.31f * w + 0.9f * std::sin(0.023f * v + 1.7f)));
        }
        c = mix(c, c8(255, 248, 236), std::clamp(0.42f * l.gloss * h16 * h16, 0.0f, 1.0f));
        Canvas::blend(cv.px(x, y), c, cover);
      }
    run += len;
  }
}

void WindTile::drawBody(Canvas& cv, const Pose& q) const {
  drawShadow(cv, q, limbs_);
  for (const Limb& l : limbs_) drawLimb(cv, l, q);
  if (brass_) return;
  // (the keywork's rods, one along each leg on the pads' side, a post at each pad)
  const float w = std::max(1.0f, 1.7f * scale_ * std::sqrt(end_ / 650));
  for (int leg = 0; leg < 2; ++leg) {
    const Key *from = nullptr, *to = nullptr;
    auto on = [&](const Key& k) { return !k.finger && !(foldAt_ > 0 && k.x < crookEnd_) && (foldAt_ > 0 && k.x > foldAt_) == (leg == 1); };
    for (const Key& k : keys_)
      if (on(k)) from = from ? from : &k, to = &k;
    if (!from || from == to) continue;
    auto rodAt = [&](const Key& k) { return P{k.at.x + 1.02f * k.r * k.away.x, k.at.y}; };
    float out = 0;
    for (const Key& k : keys_)
      if (on(k)) out = std::max(out, 0.92f * k.r);
    const P a = place({rodAt(*from).x - (1.02f * from->r - out) * from->away.x, from->at.y}, q), b = place({rodAt(*to).x - (1.02f * to->r - out) * to->away.x, to->at.y}, q);
    cv.strokeSegment(a.x + w, a.y + w, b.x + w, b.y + w, 0.6f * w, 0.6f * w, 1e9f), cv.strokeApply(c8(0, 0, 0), 0.35f);
    cv.strokeSegment(a.x, a.y, b.x, b.y, 0.55f * w, 0.55f * w, 1e9f), cv.strokeApply(scale(look_.metal, 0.82f), 1);
  }
}

void WindTile::drawColumn(Canvas& cv, const Pose& q, const WindFrame& f, float level) const {
  if (level < 0.004f) return;
  // (the strength left past each hole)
  std::vector<std::pair<float, float>> after;  // place, strength from there on
  const WindShape& s = part_.shape;
  float a = 1;
  for (size_t i = 0; i < keys_.size() && i < size_t(WindFrame::kHoles); ++i) {
    const float u = std::clamp(keys_[i].x / end_, 0.0f, 1.0f) * float(s.bore.size() - 1);
    const float bore = 0.5f * s.bore[size_t(u)], ratio = s.holes[i].b / std::max(1e-4f, bore);
    a *= 1 - f.open[i] * std::clamp(3.2f * ratio * ratio, 0.06f, 0.92f);
    after.push_back({keys_[i].x, a});
  }
  auto strength = [&](float x) {
    float v = 1;
    for (const auto& [at, k] : after) {
      if (x <= at) break;
      v = k;
    }
    return v;
  };
  const float wide = std::max(1.5f, 0.0055f * std::sqrt(end_ * 900) * scale_), reach = 8 * wide;
  const int n = 260;
  float smooth = 1;
  P p0 = place(boreAt(0), q);
  bool turned = false;
  Veil veil(cv);
  for (int i = 0; i < n; ++i) {
    const float x1 = end_ * (i + 1) / n;
    smooth += 0.5f * (strength(x1) - smooth);
    const P p1 = place(boreAt(x1), q);
    const bool turn = foldAt_ > 0 && x1 > foldAt_ && !turned;  // (the fold's turn, inside the boot or the bow: not drawn)
    turned = turned || turn;
    const float amp = level * smooth;
    if (amp > 0.004f && !turn)
      veil.segment(p0, p1, reach, [&](float d2, float) { return amp * std::exp(-0.5f * std::sqrt(d2) / wide - 0.05f * d2 / (wide * wide)); });
    p0 = p1;
  }
  // (the glow a screen; where it is strongest, the thread itself, in the light's own colour)
  const Rgb light = look_.light, core = mix(light, c8(255, 255, 255), 0.35f);
  veil.apply([&](float* p, float m) {
    Canvas::screen(p, light, 0.42f * m);
    Canvas::blend(p, core, 0.80f * m * std::sqrt(m));
  });
}

void WindTile::drawKeys(Canvas& cv, const Pose& q, const WindFrame& f, float level) const {
  const Rgb dark = c8(14, 10, 9), finger = c8(240, 232, 216);
  float before = 1;
  const WindShape& s = part_.shape;
  for (size_t i = 0; i < keys_.size() && i < size_t(WindFrame::kHoles); ++i) {
    const Key& k = keys_[i];
    const float open = std::clamp(f.open[i], 0.0f, 1.0f);
    const float ratio = s.holes[i].b / std::max(1e-4f, 0.5f * s.bore[size_t(std::clamp(k.x / end_, 0.0f, 1.0f) * float(s.bore.size() - 1))]);
    const float leaves = before * open * std::clamp(3.2f * ratio * ratio, 0.06f, 0.92f);
    before -= leaves;
    const P c = place(k.at, q);
    const float hr = std::max(1.3f, scale_ * k.hole), r = std::max(2.2f, scale_ * k.r);
    // (the hole, its rim, the sound leaving through it)
    if (open > 0.01f || k.finger) {
      cv.disc(c.x, c.y, hr + std::max(0.8f, 0.16f * hr), scale(look_.base, 0.55f), scale(look_.base, 1.1f), 0.9f);
      cv.disc(c.x, c.y, hr, dark, mix(dark, look_.deep, 0.5f), 1);
      const float glow = level * leaves;
      if (glow > 0.01f) {
        cv.disc(c.x, c.y, 0.9f * hr, look_.light, look_.light, std::min(1.0f, 1.15f * glow), std::max(1.0f, 0.5f * hr));
        cv.halo(c.x, c.y, 1.25f * hr + 0.6f * r, 1.25f * hr + 0.6f * r, look_.light, 0.40f * glow);
      }
    }
    if (k.finger) {  // (a finger's place: a pale disc that comes down onto the hole)
      const float on = 1 - open, up = 0.55f * r * open;
      if (on < 0.02f) continue;
      cv.disc(c.x + 1 + 0.5f * up, c.y + 2 + up, 1.04f * r, c8(0, 0, 0), c8(0, 0, 0), 0.30f * on, 2.5f + up);
      cv.disc(c.x, c.y - up, r, finger, scale(finger, 0.80f), 0.93f * on, 1.4f);
      cv.disc(c.x - 0.18f * r, c.y - up - 0.22f * r, 0.5f * r, c8(255, 255, 255), c8(255, 255, 255), 0.30f * on, 0.8f * r);
      continue;
    }
    // (a pad: its cup swung off the hole on its arm, up towards the light as it opens)
    const float away = 1.15f * k.r * open;
    const P m = place({k.at.x + away * k.away.x, k.at.y}, q), arm = place({k.at.x + (away + 1.05f * k.r) * k.away.x, k.at.y}, q);
    const float w = std::max(0.9f, 0.17f * r), big = r * (1 + 0.05f * open);
    cv.disc(m.x + 1 + 3.2f * open, m.y + 1.5f + 4.5f * open, 1.03f * big, c8(0, 0, 0), c8(0, 0, 0), 0.42f - 0.12f * open, 1.8f + 0.35f * r * open);
    cv.strokeSegment(m.x, m.y, arm.x, arm.y, w, w, 1e9f), cv.strokeApply(scale(look_.metal, 0.74f), 1);
    cv.disc(m.x, m.y, big, scale(look_.metal, 0.62f), scale(look_.metal, 0.34f), 1);
    cv.disc(m.x, m.y, 0.88f * big, mix(look_.metal, c8(255, 255, 255), 0.18f), scale(look_.metal, 0.66f), 1);
    cv.disc(m.x, m.y, 0.56f * big, scale(look_.metal, 0.80f), mix(look_.metal, c8(255, 255, 255), 0.12f), 0.85f, 1.2f);
  }
}

void WindTile::drawChest(Canvas& cv, const Pose& q, const WindFrame& f, float fill, float level) const {
  const P lips = {lips_.x + scale_ * q.at.x, lips_.y + scale_ * q.at.y};
  const Rgb rose = th_.hand[2], ink = th_.light ? mix(rose, c8(60, 30, 30), 0.35f) : mix(rose, c8(255, 236, 224), 0.25f);
  const float grow = 0.72f + 0.28f * std::cbrt(std::clamp(fill, 0.0f, 1.0f)) * std::clamp(0.55f + 0.45f * fill, 0.0f, 1.0f);
  const float mm = scale_ * chest_, cx = lips.x + scale_ * chestX_;  // (a mm of the chest's; its middle)
  const float under = lips.y + scale_ * chestY_;
  const float top = under + mm * kLungTop, line = std::max(1.0f, 2.2f * mm);
  const float fork = top + 0.20f * mm * kLungTall;
  const float t0 = under + mm * 42, t1 = under + mm * 146, mid = 0.5f * (t0 + t1);  // (the throat)
  // (the windpipe: from the lungs to the throat; from the throat over to the lips)
  auto below = [&](float width, Rgb c, float a) {
    cv.strokeSegment(cx, t1, cx, fork, width, width, 1e9f);
    for (int side : {-1, 1}) cv.strokeSegment(cx, fork, cx + side * 0.30f * mm * kLungWide, fork + 0.13f * mm * kLungTall, width, 0.7f * width, 1e9f);
    cv.strokeApply(c, a);
  };
  auto above = [&](float width, Rgb c, float a) {
    // (straight up, or, the chest beside an upright instrument, over its top)
    const bool over = chestX_ < -100;
    const P p0{cx, t0}, p1{cx, lips.y + (over ? -62 : 14) * mm}, p2{over ? lips.x - 40 * scale_ : lerp(cx, lips.x, 0.45f), lips.y + (over ? -62 : 9) * mm}, p3{lips.x - 3 * scale_, lips.y + (over ? -5 : 4) * mm};
    P last = p0;
    for (int i = 1; i <= 24; ++i) {
      const float u = i / 24.0f, v = 1 - u, w0 = v * v * v, w1 = 3 * v * v * u, w2 = 3 * v * u * u, w3 = u * u * u;
      const P p{w0 * p0.x + w1 * p1.x + w2 * p2.x + w3 * p3.x, w0 * p0.y + w1 * p1.y + w2 * p2.y + w3 * p3.y};
      cv.strokeSegment(last.x, last.y, p.x, p.y, width, width, 1e9f);
      last = p;
    }
    cv.strokeApply(c, a);
  };
  below(5.5f * mm, rose, 0.20f + 0.10f * level), above(5.5f * mm, rose, 0.20f + 0.10f * level);
  for (int side : {-1, 1}) {
    // (a lobe: a narrow top, its outer side round, its inner side by the windpipe, its base on the diaphragm's dome)
    static const float kLobe[][2] = {{0.30f, 0.00f}, {0.52f, 0.055f}, {0.73f, 0.21f}, {0.89f, 0.44f}, {0.99f, 0.70f}, {1.00f, 0.90f}, {0.92f, 0.985f}, {0.70f, 0.955f},
                                     {0.40f, 0.905f}, {0.15f, 0.905f}, {0.05f, 0.83f}, {0.08f, 0.62f}, {0.07f, 0.38f}, {0.07f, 0.16f}, {0.15f, 0.03f}};
    const float W = mm * kLungWide * grow, H = mm * kLungTall * grow, in = 9 * mm;
    std::vector<P> o;
    for (const auto& p : kLobe) o.push_back({cx + side * (in + W * p[0]), top + H * p[1]});
    o = smoothOutline(o, 5);
    fillOutline(cv, o, 1.4f, [&](int x, int y, float cover, float d) {
      const float v = std::clamp((y - top) / H, 0.0f, 1.0f), edge = std::clamp(1 - d / (16 * mm), 0.0f, 1.0f);
      Canvas::blend(cv.px(x, y), rose, cover * (0.10f + 0.10f * v + 0.10f * edge));
      const float rim = std::clamp(1 - std::fabs(d - line) / line, 0.0f, 1.0f);
      Canvas::blend(cv.px(x, y), ink, 0.50f * rim);
      if (level > 0.01f) Canvas::screen(cv.px(x, y), look_.light, cover * level * (0.05f + 0.10f * std::exp(-d / (30 * mm))));
    });
  }
  // The valve's turn (0: along the air, open): none at a pulse's peak, the most at its trough. (0.08, an oboe's usual
  // depth, turns it 0 .. 50 degrees)
  const float swing = std::max(0.0f, f.vibDepth - f.vib);
  const float turn = 62 * kDeg * std::tanh(swing / 0.14f) * std::min(1.0f, 4 * level), pass = std::cos(turn);
  if (level > 0.01f) below(1.9f * mm, look_.light, 0.62f * level), above(1.9f * mm, look_.light, 0.70f * level * pass * pass);
  // (the throat: a small round chamber, the air in it lit)
  static const float kThroat[][2] = {{7, 0}, {25, 0.17f}, {34, 0.40f}, {34, 0.60f}, {25, 0.83f}, {7, 1}};
  std::vector<P> o;
  for (const auto& p : kThroat) o.push_back({cx + mm * p[0], lerp(t0, t1, p[1])});
  for (int k = 5; k >= 0; --k) o.push_back({cx - mm * kThroat[k][0], lerp(t0, t1, kThroat[k][1])});
  o = smoothOutline(o, 5);
  const Rgb ground = mix(th_.bgTop, th_.bgBottom, 0.4f);
  fillOutline(cv, o, 1.4f, [&](int x, int y, float cover, float d) {
    Canvas::blend(cv.px(x, y), mix(ground, rose, 0.24f), cover);
    if (level > 0.01f) {
      const float across = (x + 0.5f - cx) / (14 * mm), up = std::clamp((mid - y) / (12 * mm) + 0.5f, 0.0f, 1.0f);
      Canvas::screen(cv.px(x, y), look_.light, cover * level * 0.60f * std::exp(-0.5f * across * across) * lerp(1.0f, pass * pass, up));
    }
    Canvas::blend(cv.px(x, y), ink, 0.62f * std::clamp(1 - std::fabs(d - line) / line, 0.0f, 1.0f));
  });
  // (the disc, seen edge on, and its pivot)
  const float hx = 28 * mm * std::sin(turn), hy = 28 * mm * std::cos(turn), thick = std::max(1.2f, 3.1f * mm);
  cv.strokeSegment(cx - hx + 1.5f, mid + hy + 2, cx + hx + 1.5f, mid - hy + 2, thick, thick, 1e9f), cv.strokeApply(c8(0, 0, 0), 0.35f);
  cv.strokeSegment(cx - hx, mid + hy, cx + hx, mid - hy, thick, thick, 1e9f), cv.strokeApply(mix(look_.metal, c8(255, 255, 255), 0.10f), 1);
  cv.disc(cx, mid, 1.9f * thick, mix(look_.metal, c8(255, 255, 255), 0.25f), scale(look_.metal, 0.55f), 1);
}

void WindTile::drawStill(Canvas& cv) const {
  // (a pool of light behind the instrument, the label's ground)
  cv.halo(x_ + 0.5f * w_, y_ + 0.48f * h_, 0.30f * w_, 0.30f * h_, th_.light ? c8(255, 255, 255) : c8(150, 170, 190), th_.light ? 0.25f : 0.10f);
  // (one that sounds from a still point is drawn once)
  if (still_) drawBody(cv, poseOf(WindFrame{}));
}

void WindTile::draw(Canvas& cv, double t) const {
  const WindFrame f = frameAt(t);
  const Pose q = poseOf(f);
  const float breath = std::clamp(f.lung / lungPeak_, 0.0f, 1.2f), level = breath > 0 ? std::min(1.0f, std::pow(breath, 0.6f)) : 0.0f;
  drawChest(cv, q, f, breathAt(t), level);
  if (!still_) drawBody(cv, q);
  if (brass_) {
    drawBrassParts(cv, q, f);
    drawBrassColumn(cv, q, f, level * (0.35f + 0.65f * std::clamp(f.tongue, 0.0f, 1.0f)));
    drawLips(cv, q, level);
    return;
  }
  drawColumn(cv, q, f, level * (0.35f + 0.65f * std::clamp(f.tongue, 0.0f, 1.0f)));
  drawKeys(cv, q, f, level);
}

}  // namespace pajupilli
