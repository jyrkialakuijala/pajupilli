// The hand percussion, the drums in the lap, the orchestra's cymbals and the hung ones (src/heldtile.h).
#include <algorithm>
#include <cmath>
#include <functional>

#include "heldtile.h"

namespace pajupilli {

using namespace video;

namespace {

const Rgb kGold = c8(212, 168, 90), kSteel = c8(196, 200, 208), kWood = c8(172, 112, 62), kDarkWood = c8(92, 54, 34), kSkinHead = c8(236, 226, 204), kStick = c8(222, 192, 146);
constexpr float kPi = float(M_PI);

class HandTile : public HeldTile {
 public:
  HandTile(HeldPart part, float x, float y, float w, float h) : HeldTile(std::move(part)), stage_(raisedFor(part_.name)) {
    struct Way { const char* name; float l, lo, r, hi; void (HandTile::*draw)(Canvas&, double) const; };
    static const Way kWays[] = {
        {"castanets", -88, -92, 88, 78, &HandTile::castanets},     {"clash-cymbals", -860, -290, 860, 720, &HandTile::clash},
        {"tambourine", -215, -190, 215, 215, &HandTile::tambourine}, {"triangle", -165, -190, 185, 165, &HandTile::triangle},
        {"cowbell", -165, -140, 165, 170, &HandTile::cowbell},       {"agogo", -190, -190, 190, 170, &HandTile::agogo},
        {"shaker", -190, -150, 190, 150, &HandTile::shaker},         {"maracas", -200, -230, 200, 170, &HandTile::shaker},
        {"caxixi", -165, -170, 165, 170, &HandTile::shaker},         {"cabasa", -190, -230, 190, 160, &HandTile::shaker},
        {"jingle-bell", -190, -170, 190, 170, &HandTile::shaker},    {"claves", -190, -120, 190, 150, &HandTile::twoSticks},
        {"stick-click", -290, -180, 290, 230, &HandTile::twoSticks}, {"slapstick", -260, -200, 260, 230, &HandTile::slapstick},
        {"guiro", -240, -150, 240, 190, &HandTile::guiro},           {"hand-clap", -170, -170, 170, 170, &HandTile::clap},
        {"bongo", -270, -200, 270, 190, &HandTile::lapDrums},        {"conga", -420, -560, 420, 330, &HandTile::lapDrums},
        {"timbale", -420, -300, 420, 260, &HandTile::lapDrums},      {"darbuka", -260, -260, 260, 260, &HandTile::darbuka},
        {"surdo", -390, -480, 390, 460, &HandTile::lapDrums},        {"cuica", -230, -260, 230, 230, &HandTile::lapDrums},
        {"concert-bass-drum", -640, -600, 700, 520, &HandTile::bassDrum}, {"concert-snare", -290, -400, 290, 330, &HandTile::snare},
        {"taiko", -450, -540, 450, 480, &HandTile::taiko},           {"wood-blocks", -260, -130, 260, 220, &HandTile::blocks},
        {"woodblock", -290, -130, 290, 220, &HandTile::blocks},      {"vibraslap", -250, -170, 260, 220, &HandTile::vibraslap},
        {"bell-tree", -230, -360, 330, 400, &HandTile::bellTree},    {"finger-snap", -140, -190, 140, 110, &HandTile::snap},
        {"pea-whistle", -190, -160, 210, 150, &HandTile::whistle},   {"charrasca", -250, -150, 280, 260, &HandTile::charrasca},
        {"music-box", -320, -270, 320, 220, &HandTile::musicBox},
        {"tam-tam", -620, -640, 620, 600, &HandTile::tamtam},        {"suspended-cymbal", -330, -330, 330, 250, &HandTile::suspended},
    };
    for (const Way& k : kWays)
      if (part_.name == k.name) {
        stage_.fit(x, y, w, h, k.l, k.lo, k.r, k.hi);
        draw_ = k.draw;
      }
  }
  void drawStill(Canvas& cv) const override {
    const std::string& n = part_.name;
    if (n == "tam-tam") {  // (its frame)
      stage_.shadow(cv, {0, 0, -640}, 560, 160, 0.35f);
      for (float s : {-1.0f, 1.0f}) stage_.rod(cv, {s * 540, 0, -630}, {s * 540, 0, 560}, 17, 17, kDarkWood, 0.25f), stage_.rod(cv, {s * 540, -120, -630}, {s * 540, 120, -630}, 17, 17, kDarkWood, 0.2f);
      stage_.rod(cv, {-560, 0, 560}, {560, 0, 560}, 19, 19, kDarkWood, 0.3f);
    } else if (n == "timbale" || n == "conga" || n == "surdo") {
      stage_.shadow(cv, {0, 40, n == "timbale" ? -250.0f : n == "surdo" ? -400.0f : -440.0f}, 300, 190, 0.35f);
      if (n == "timbale") stage_.rod(cv, {0, 0, -260}, {0, 0, 60}, 14, 14, c8(120, 124, 130)), stage_.rod(cv, {-150, 0, 30}, {150, 0, 30}, 10, 10, c8(120, 124, 130));
    }
  }
  void draw(Canvas& cv, double t) const override { if (draw_) (this->*draw_)(cv, t); }

 private:
  static float raisedFor(const std::string& n) {
    return n == "clash-cymbals" || n == "tam-tam" || n == "castanets" || n == "triangle" ? 6.0f : n == "bongo" || n == "conga" || n == "timbale" || n == "surdo" || n == "cuica" ? 34.0f
         : n == "suspended-cymbal" ? 24.0f : n == "concert-snare" || n == "music-box" ? 36.0f : n == "concert-bass-drum" ? 8.0f : n == "bell-tree" ? 10.0f : 16.0f;
  }
  // The strokes of some keys alone.
  template <class Is>
  Beat beatOf(double t, Is&& is) const {
    const auto& N = part_.notes;
    const long at = std::upper_bound(N.begin(), N.end(), t, [](double v, const HeldNote& n) { return v < n.t; }) - N.begin();
    Beat b{-1, 1e6f, 1e6f, 1e6f};
    for (long i = at - 1; i >= 0 && t - N[size_t(i)].t < 8; --i)
      if (is(N[size_t(i)].key)) { b.last = int(i), b.since = float(t - N[size_t(i)].t); break; }
    for (size_t i = size_t(at); i < N.size() && N[i].t - t < 3; ++i)
      if (is(N[i].key)) { b.until = float(N[i].t - t); break; }
    if (b.last >= 0 && b.until < 1e5f) b.gap = b.since + b.until;
    return b;
  }
  float force(const Beat& b) const { return b.last >= 0 ? part_.notes[size_t(b.last)].force : 0.0f; }
  static float hit(const Beat& b, float tau = 0.12f) { return b.since < 1e5f ? std::exp(-b.since / tau) : 0.0f; }

  // A flat piece.
  void face(Canvas& cv, const std::vector<V3>& p, Rgb c, float alpha = 1) const {
    std::vector<Dot> o;
    for (V3 q : p) o.push_back(stage_.at(q));
    fillOutline(cv, o, 1.2f, [&](int x, int y, float cover, float) { Canvas::blend(cv.px(x, y), c, alpha * cover); });
  }
  // A box from c along a, growing from half sizes (p0, q0) along e and f to (p1, q1); mouth: its far end open.
  void box(Canvas& cv, V3 c, V3 a, V3 e, V3 f, float len, float p0, float q0, float p1, float q1, Rgb col, bool mouth) const {
    V3 k[8];
    for (int i = 0; i < 4; ++i) {
      const float s = i == 0 || i == 3 ? -1.0f : 1.0f, r = i < 2 ? -1.0f : 1.0f;
      k[i] = c + s * p0 * e + r * q0 * f, k[4 + i] = c + len * a + s * p1 * e + r * q1 * f;
    }
    static const int kSide[6][4] = {{0, 1, 2, 3}, {4, 5, 6, 7}, {0, 1, 5, 4}, {1, 2, 6, 5}, {2, 3, 7, 6}, {3, 0, 4, 7}};
    const V3 mid = c + 0.5f * len * a, sun = unit({-0.45f, 0.55f, 0.75f});
    for (int s = 0; s < 6; ++s) {
      V3 n = unit(cross(k[kSide[s][1]] - k[kSide[s][0]], k[kSide[s][2]] - k[kSide[s][0]]));
      const V3 m = 0.25f * (k[kSide[s][0]] + k[kSide[s][1]] + k[kSide[s][2]] + k[kSide[s][3]]);
      if (dot(n, m - mid) < 0) n = -1 * n;
      if (stage_.near(n) <= 0.01f) continue;
      face(cv, {k[kSide[s][0]], k[kSide[s][1]], k[kSide[s][2]], k[kSide[s][3]]}, video::scale(col, 0.62f + 0.55f * std::max(0.0f, dot(n, sun))));
      if (s == 1 && mouth) {
        std::vector<V3> in;
        for (int i = 4; i < 8; ++i) in.push_back(m + 0.88f * (k[i] - m));
        face(cv, in, c8(22, 18, 18));
      }
    }
  }
  // A cymbal's plate, its dome on the side n points to: its grooves, its light turning with it.
  void plate(Canvas& cv, V3 c, V3 n, float r, float sheen, Rgb metal) const {
    const bool dome = stage_.near(n) > 0;
    const Dot o = stage_.at(c);
    stage_.disc(cv, c, n, r, [&](int x, int y, float cover, float a, float b) {
      const float q = std::hypot(a, b), th = std::atan2(float(y) + 0.5f - o.y, float(x) + 0.5f - o.x), px = r * stage_.scale();
      const float ray = std::pow(std::fabs(std::cos(th + 0.9f)), 10.0f) + 0.55f * std::pow(std::fabs(std::cos(th - 0.55f)), 16.0f);
      float lit = (dome ? 0.86f : 0.74f) + 0.34f * ray * (0.6f + 0.4f * q) + 0.030f * std::sin(q * std::min(95.0f, 0.9f * px)) - 0.10f * q;
      const float bell = std::clamp((0.255f - q) * px / 2 + 0.5f, 0.0f, 1.0f);
      lit += bell * (dome ? 0.10f - 0.35f * (0.7f * a + 0.7f * b) : -0.16f + 0.3f * (0.7f * a + 0.7f * b));
      if (q > 0.975f) lit *= 0.8f;
      Canvas::blend(cv.px(x, y), mix(video::scale(metal, lit), c8(255, 236, 190), std::min(0.55f, 0.5f * sheen * (0.35f + 0.65f * ray))), cover);
    });
  }
  // A drum: from c along a, its shell by the profile, the head at its far end, lit where it was struck.
  struct Struck { const Beat* b; float reach; };
  void drum(Canvas& cv, V3 c, V3 a, const std::vector<Stage::Turned>& p, Rgb shell, Rgb hoop, const Beat& b, float reach, bool hands) const {
    const float len = p.back().h - p.front().h, r = p.back().r;
    stage_.lathe(cv, c, a, p, [&](float u) { return u > 1 - 14 / len ? hoop : u < 9 / len ? video::scale(hoop, 0.85f) : shell; }, 0.35f);
    const V3 top = c + p.back().h * a;
    if (stage_.near(a) <= 0) return;
    const float age = b.since, v = force(b);
    // (where it is struck: about the middle or nearer the rim, never twice in one place)
    const V3 e = unit(cross(a, {0.13f, 1, 0.21f})), f = cross(a, e);
    auto spot = [&](int i) { const float th = 2.399963f * float(i), q = r * reach * (0.75f + 0.25f * std::cos(1.7f * float(i))); return top + q * std::cos(th) * e + q * std::sin(th) * f; };
    const V3 at = spot(std::max(0, b.last));
    const auto [ha, hb] = stage_.onDisc(top, a, r, at);
    const float ring = age < 1 ? v * std::exp(-age / 0.16f) : 0, wave = 0.12f + 5.5f * age;
    stage_.disc(cv, top, a, r * 0.955f, [&, ha = ha, hb = hb](int x, int y, float cover, float s, float u) {
      const float q = std::hypot(s, u), d = std::hypot(s - ha, u - hb);
      Rgb k = video::scale(kSkinHead, 1.02f - 0.10f * q * q - 0.05f * (s + u) - 0.10f * std::exp(-9 * (q - 0.45f) * (q - 0.45f)));
      if (ring > 0.01f) k = mix(k, c8(255, 206, 120), std::min(0.9f, 1.25f * ring * (std::exp(-14 * d * d) + 0.55f * std::exp(-60 * (d - wave) * (d - wave)))));
      Canvas::blend(cv.px(x, y), k, cover);
    });
    if (hands) {
      const float in = b.until < 0.12f ? ease(1 - b.until / 0.12f) : 0, out = age < 0.24f ? 1 - ease(age / 0.24f) : 0;
      for (int pass = 0; pass < 2; ++pass) {
        const float w = pass ? in : out;
        if (w < 0.02f) continue;
        const int i = pass ? b.last + 1 : b.last;
        const V3 on = pass ? spot(b.last < 0 ? 0 : b.last + 1) : at;
        const float side = i & 1 ? 1.0f : -1.0f;
        for (int k = -1; k <= 1; ++k) {
          const V3 tip = on + V3{side * 11.0f * float(k), 7.0f * float(std::abs(k)), 60 * (1 - w)};
          fingerOn(cv, stage_.at(tip), stage_.at(tip + V3{side * (70 + 6 * float(k)), -60, 75}), 9 * stage_.scale(), w, pass ? 0.4f : std::exp(-age / 0.1f));
        }
      }
    }
  }
  // A stick or a beater whose head comes to `on` from `from` (its lift), held at `hand`.
  void stick(Canvas& cv, V3 on, V3 from, V3 hand, float up, float rad, Rgb wood, float ball, Rgb wool) const {
    const V3 tip = on + up * from, h = hand + 0.35f * up * from;
    stage_.rod(cv, h, tip, 1.15f * rad, 0.8f * rad, wood);
    if (ball > 0) stage_.ball(cv, tip, ball, wool, 0.35f);
  }

  void castanets(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    // (shut at the stroke, the cord opening them after it)
    const float g = 0.03f + 0.30f * std::min(ease(b.since / 0.05f), ease(b.until / 0.035f)) * std::min(1.0f, b.gap / 0.09f);
    const V3 hinge{0, 0, 36};
    struct Shell { V3 c, n; };
    Shell s[2];
    for (int i = 0; i < 2; ++i) {
      const float w = i ? 1.0f : -1.0f;
      s[i] = {at(hinge + 38 * V3{0, w * std::sin(g), -std::cos(g)} + V3{0, w * 1.0f, 0}), at.way({0, w * std::cos(g), std::sin(g)})};
    }
    if (stage_.near(s[0].c + 12 * s[0].n) > stage_.near(s[1].c + 12 * s[1].n)) std::swap(s[0], s[1]);
    const Rgb wood = c8(122, 58, 34);
    const V3 l = at({-22, 0, 40}), r = at({22, 0, 40});
    const float hitNow = hit(b, 0.09f) * (0.5f + 0.5f * force(b));
    for (int i = 0; i < 2; ++i) {
      stage_.lathe(cv, s[i].c, s[i].n, {{0, 37}, {2.5f, 38}, {7, 36}, {12, 27}, {15, 15}, {16.5f, 4}}, [&](float u) { return mix(wood, c8(196, 116, 62), 0.45f * u + 0.18f * std::pow(std::sin(9 * u), 6.0f)); }, 0.45f);
      if (stage_.near(s[i].n) < 0)  // (its hollow, seen from within)
        stage_.disc(cv, s[i].c, s[i].n, 25, [&](int x, int y, float cover, float a, float d) { Canvas::blend(cv.px(x, y), video::scale(c8(66, 30, 20), 1 + 0.4f * (a + d)), 0.9f * cover); });
      if (i == 0) stage_.flash(cv, at({0, 0, -36}), 46, 0.8f * hitNow);
    }
    // (the cord over the shells' ears, its tassel)
    const Rgb cord = c8(196, 52, 46);
    stage_.rod(cv, l, r, 3.0f, 3.0f, cord, 0.2f);
    stage_.rod(cv, l, at({-4, 0, 62}), 2.4f, 2.4f, cord, 0.2f), stage_.rod(cv, r, at({4, 0, 62}), 2.4f, 2.4f, cord, 0.2f);
    stage_.rod(cv, r, at({44, 2, 10}), 2.2f, 2.0f, cord, 0.2f), stage_.rod(cv, at({44, 2, 10}), at({47, 2, -14}), 4.5f, 5.5f, cord, 0.2f);
  }

  void clash(Canvas& cv, double t) const {
    const LapPose p = poseAt(t);
    const Beat b = beat(t);
    const float open = float(p.turn / (M_PI / 2)), way = 1000 * float(open > 1e-4f ? p.ahead / open : 0.0), a = open * kPi / 2;
    const float ring = force(b) * (b.since < 1e5f ? std::exp(-b.since / 1.6f) : 0.0f);
    for (int s = -1; s <= 1; s += 2) {
      const float w = float(s);
      const V3 n{-w * std::cos(a), std::sin(a), 0};
      const V3 c{w * (0.73f * way * open + 7), 0.25f * way * open, 0.64f * way * open};
      // (a shimmer as it rings: the edge's light trembles)
      const float trembling = ring * (0.75f + 0.25f * std::sin(float(std::fmod(t, 100.0)) * 2 * kPi * (s > 0 ? 7.3f : 6.7f)));
      plate(cv, c, -1 * n, 230, trembling, kGold);
      // (the strap through its dome, and the fingers that hold it)
      if (stage_.near(n) < 0.9f) stage_.rod(cv, c - 26 * n, c - 78 * n + V3{0, 0, -24}, 9, 7, c8(70, 44, 32), 0.1f);
      stage_.flash(cv, c, 300, 0.30f * trembling);
    }
    stage_.flash(cv, {0, 0, 0}, 260, 0.75f * force(b) * hit(b, 0.10f));
  }

  void tambourine(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const float v = force(b), shake = v * std::exp(-std::min(b.since, 50.0f) / 0.16f), wob = float(std::fmod(t, 100.0));
    const V3 n = unit(at.way({-0.20f, 0.86f, 0.46f})), e = unit(cross({0, 0, 1}, n)), f = cross(n, e), c = at({0, 0, 0});
    const Rgb wood = c8(196, 134, 74);
    for (int i = 0; i < 8; ++i) {
      const float th = 2 * kPi * (float(i) + 0.5f) / 8;
      for (int k = 0; k < 2; ++k) {
        const float off = (k ? 8.0f : -4.0f) + 3.5f * shake * std::sin(wob * 160 + 2.1f * float(i) + 2.6f * float(k));
        const V3 z = c + 137 * (std::cos(th) * e + std::sin(th) * f) + (off - 20) * n + 3 * shake * std::sin(wob * 131 + float(i)) * f;
        stage_.disc(cv, z, unit(n + 0.25f * shake * std::sin(wob * 143 + float(3 * i + k)) * e), 25, [&](int x, int y, float cover, float a, float d) {
          Canvas::blend(cv.px(x, y), mix(video::scale(kGold, 0.95f - 0.3f * d - 0.15f * a), c8(255, 244, 210), std::min(0.8f, 0.75f * shake)), cover);
        });
      }
    }
    stage_.lathe(cv, c - 42 * n, n, {{0, 125}, {42, 125}}, [&](float u) { return video::scale(wood, 0.75f + 0.25f * u); }, 0.3f);
    const float wave = 0.1f + 6 * b.since;
    stage_.disc(cv, c, n, 125, [&](int x, int y, float cover, float a, float d) {
      const float q = std::hypot(a, d);
      Rgb k = q > 0.945f ? video::scale(wood, 1.12f) : video::scale(kSkinHead, 1.0f - 0.08f * q * q - 0.06f * (a + d));
      if (q <= 0.945f && shake > 0.01f) k = mix(k, c8(255, 206, 120), std::min(0.8f, shake * (std::exp(-7 * q * q) + 0.5f * std::exp(-50 * (q - wave) * (q - wave)))));
      Canvas::blend(cv.px(x, y), k, cover);
    });
  }

  void triangle(Canvas& cv, double t) const {
    const LapPose p = poseAt(t);
    const Carried at(p);
    const Beat b = beat(t);
    const bool open = b.last < 0 || part_.notes[size_t(b.last)].key != 80;
    const float ring = force(b) * (b.since < 1e5f ? std::exp(-b.since / (open ? 1.4f : 0.10f)) : 0.0f);
    const V3 top{0, 0, 92}, l{-100, 0, -78}, r{100, 0, -78};
    const V3 hook{1000 * float(p.side) * 0.3f, 0, 158};
    stage_.rod(cv, hook, at(top + V3{0, 0, 4}), 1.0f, 1.0f, c8(214, 206, 190), 0);
    stage_.rod(cv, hook + V3{-16, 0, 2}, hook + V3{16, 0, 2}, 5, 5, kDarkWood, 0.2f);
    const Rgb steel = mix(kSteel, c8(255, 226, 160), std::min(0.85f, 1.1f * ring));
    if (ring > 0.02f)
      for (int i = 0; i < 3; ++i) stage_.flash(cv, at(0.5f * (i == 0 ? top + l : i == 1 ? l + r : r + top)), 62, 0.34f * ring);
    stage_.rod(cv, at(top), at(l), 5, 5, steel, 0.6f), stage_.rod(cv, at(l), at(r), 5, 5, steel, 0.6f), stage_.rod(cv, at(r), at(top + V3{12, 0, -20}), 5, 5, steel, 0.6f);
    if (!open && b.since < 0.6f) fingerOn(cv, stage_.at(at({-46, 0, 14})), stage_.at({-130, 0, 60}), 9 * stage_.scale(), 1 - ease((b.since - 0.35f) / 0.25f), 0.6f);
    const float up = lifted(b, 0.09f);
    const V3 on = at({52, 0, -70});
    stick(cv, on, {34, 10, 62}, on + V3{118, 20, 74}, up, 3.2f, kSteel, 0, kSteel);
    stage_.flash(cv, on, 34, 0.8f * hit(b) * force(b));
  }

  void cowbell(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const V3 a = unit(at.way({0.62f, 0.72f, -0.10f})), e = unit(cross({0, 0, 1}, a)), f = cross(a, e), c = at({-46, -52, 0});
    const float h = hit(b) * force(b);
    box(cv, c, a, e, f, 138, 30, 15, 52, 31, mix(c8(74, 78, 88), c8(190, 160, 110), 0.5f * h), true);
    stage_.flash(cv, c + 138 * a, 90, 0.35f * h);
    const V3 on = c + 100 * a + 27 * f;
    stick(cv, on, {10, -8, 78}, on + V3{120, -130, 62}, lifted(b), 7, kStick, 0, kStick);
    stage_.flash(cv, on, 40, 0.8f * h);
  }

  void agogo(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    int lo = 127, hi = 0;
    for (const HeldNote& n : part_.notes) lo = std::min(lo, n.key), hi = std::max(hi, n.key);
    const bool drumKeys = lo >= 67 && hi <= 68;  // (the kit's: 67 the high one)
    auto high = [&](int k) { return drumKeys ? k == 67 : 2 * k >= lo + hi; };
    const Beat all = beat(t);
    const V3 grip = at({0, 0, -120}), rise = at({0, 0, -20});
    stage_.rod(cv, grip, rise, 6, 6, kSteel);
    for (int i = 0; i < 2; ++i) {
      const float s = i ? 1.0f : -1.0f, big = i ? 0.8f : 1.0f;  // (the low one at the left)
      const Beat b = beatOf(t, [&](int k) { return high(k) == (i == 1); });
      const float h = hit(b, 0.16f) * force(b);
      const V3 c = at({s * 52, 0, 24}), a = unit(at.way({s * 0.42f, 0.55f, 0.72f}));
      stage_.rod(cv, rise, c, 5, 5, kSteel);
      const Rgb dark = c8(30, 24, 22);
      stage_.lathe(cv, c, a, {{0, 7}, {12 * big, 20 * big}, {108 * big, 47 * big}}, [&](float) { return mix(kGold, c8(255, 232, 170), 0.5f * h); }, 0.5f, &dark);
      stage_.flash(cv, c + 90 * big * a, 85, 0.45f * h);
    }
    const bool nextHigh = all.until < 0.12f && size_t(all.last + 1) < part_.notes.size() ? high(part_.notes[size_t(all.last + 1)].key) : all.last >= 0 && high(part_.notes[size_t(all.last)].key);
    const float s = nextHigh ? 1.0f : -1.0f;
    const V3 on = at({s * 82, 46, 62});
    stick(cv, on, {20, 20, 66}, on + V3{110, 40, 90}, lifted(all, 0.08f), 6, kStick, 0, kStick);
  }

  // What is shaken: thrown by the mover's stroke, the grains inside a breath of light.
  void shaker(Canvas& cv, double t) const {
    const std::string& n = part_.name;
    const Beat b = beat(t);
    const float h = hit(b, 0.10f) * force(b), fling = 26 * std::sin(std::min(kPi, kPi * b.since / 0.16f)) * std::min(1.0f, b.since * 1e4f);
    const Carried at(poseAt(t));
    const float to = b.last >= 0 && (b.last & 1) ? 1.0f : -1.0f;
    if (n == "maracas") {
      for (int i = 0; i < 2; ++i) {
        const float s = i ? 1.0f : -1.0f, mine = s == to ? 1.0f : 0.25f;
        const V3 g = at({s * 74, 0, -150 + mine * fling * 0.4f}), a = unit(at.way({s * (0.22f - 0.10f * mine * h), 0.25f + 0.5f * mine * fling / 26, 0.95f}));
        const Rgb red = c8(176, 58, 44);
        stage_.lathe(cv, g, a, Stage::rounded({{0, 9}, {8, 11}, {130, 9}, {140, 16}, {160, 37}, {190, 51}, {218, 52}, {246, 40}, {262, 20}, {267, 5}}, 2, 9), [&](float u) { return u < 0.50f ? kStick : mix(u > 0.66f && u < 0.74f ? c8(236, 196, 110) : red, c8(255, 220, 150), 0.35f * mine * h); }, 0.4f);
        stage_.flash(cv, g + 205 * a, 85, 0.45f * mine * h);
      }
      return;
    }
    if (n == "jingle-bell") {
      const V3 c = at({0, to * fling, 0}), a = unit(at.way({1, 0.15f, 0.12f}));
      stage_.lathe(cv, c - 170 * a, a, {{0, 13}, {100, 15}, {104, 11}, {330, 11}}, [&](float u) { return u < 0.31f ? c8(60, 34, 28) : kWood; }, 0.3f);
      const float wob = float(std::fmod(t, 100.0));
      for (int i = 0; i < 15; ++i) {
        const float th = 2 * kPi * float(i % 3) / 3 + 0.5f * float(i / 3), j = 4 * h * std::sin(wob * 170 + 1.9f * float(i));
        const V3 q = c + (-46 + 46.0f * float(i / 3)) * a + (30 + j) * V3{0, std::cos(th), std::sin(th)};
        stage_.ball(cv, q, 17, mix(kGold, c8(255, 240, 196), 0.7f * h), 0.7f);
      }
      stage_.flash(cv, c + 40 * a, 130, 0.4f * h);
      return;
    }
    if (n == "caxixi") {
      const V3 c = at({0, to * fling, -92}), a = unit(at.way({0.12f, 0.12f, 1}));
      stage_.lathe(cv, c, a, Stage::rounded({{0, 60}, {6, 62}, {60, 58}, {120, 36}, {150, 14}}, 1, 4), [&](float u) { return u < 0.05f ? kDarkWood : video::scale(mix(c8(206, 164, 96), c8(255, 226, 160), 0.4f * h), 0.86f + 0.14f * std::sin(95 * u)); }, 0.15f);
      const V3 l = c + 140 * a;
      V3 was = l + at.way({-16, 0, 0});
      for (int i = 1; i <= 10; ++i) { const float th = kPi * float(i) / 10; const V3 q = l + at.way({-16 * std::cos(th) * (1 + 0.8f * std::sin(th)), 0, 62 * std::sin(th)}); stage_.rod(cv, was, q, 5, 5, c8(190, 146, 84), 0.2f); was = q; }
      stage_.flash(cv, c + 60 * a, 100, 0.45f * h);
      return;
    }
    if (n == "cabasa") {
      const float turn = 1.4f * std::sin(std::min(kPi / 2, kPi / 2 * b.since / 0.12f)) * to;
      const V3 c = at({0, 0, -165}), a = unit(at.way({0.18f, 0.22f, 1}));
      stage_.lathe(cv, c, a, {{0, 15}, {110, 17}, {112, 40}, {118, 74}, {200, 74}, {206, 40}, {214, 38}}, [&](float u) { return u < 0.51f ? kDarkWood : u > 0.55f && u < 0.94f ? video::scale(kSteel, 0.9f + 0.1f * std::sin(260 * u)) : c8(120, 124, 132); }, 0.4f);
      for (int row = 0; row < 5; ++row)
        for (int i = 0; i < 26; ++i) {
          const float th = 2 * kPi * (float(i) + 0.5f * float(row & 1)) / 26 + turn;
          const V3 e = unit(cross(a, {0, 1, 0})), f = cross(a, e), d = std::cos(th) * e + std::sin(th) * f;
          if (stage_.near(d) < 0.05f) continue;
          stage_.ball(cv, c + (128 + 16.0f * float(row)) * a + 77 * d, 6.5f, mix(kSteel, c8(255, 236, 190), 0.6f * h), 0.8f);
        }
      stage_.flash(cv, c + 160 * a, 110, 0.35f * h);
      return;
    }
    const V3 c = at({0, to * fling, 0}), a = unit(at.way({0.94f, 0.30f, 0.16f}));
    stage_.lathe(cv, c - 105 * a, a, {{0, 24}, {4, 29}, {206, 29}, {210, 24}}, [&](float u) { return u < 0.06f || u > 0.94f ? c8(58, 60, 66) : mix(c8(112, 128, 142), c8(255, 226, 170), 0.35f * h); }, 0.6f);
    stage_.flash(cv, c + to * 60 * a, 100, 0.5f * h);
  }

  void twoSticks(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const bool claves = part_.name == "claves";
    const float len = claves ? 200 : 400, r = claves ? 13 : 7.5f, up = lifted(b), h = hit(b) * force(b);
    const Rgb wood = claves ? c8(120, 58, 34) : kStick;
    const V3 on = at({0, 0, 0});
    // (the one lying in the hand, the other coming down across it)
    const V3 a = unit(at.way({1, 0.15f, 0.10f})), d = unit(at.way({-0.42f, 0.85f, -0.10f - 0.5f * up}));
    stage_.lathe(cv, on - 0.5f * len * a - r * V3{0, 0, 1}, a, {{0, 0.7f * r}, {0.03f * len, r}, {0.97f * len, r}, {len, 0.6f * r}}, [&](float) { return wood; }, 0.45f);
    const V3 low = on + r * V3{0, 0, 1} + 70 * up * V3{0.3f, 0, 1};
    stage_.lathe(cv, low - 0.62f * len * d, d, {{0, 0.8f * r}, {0.03f * len, r}, {0.97f * len, r}, {len, 0.6f * r}}, [&](float) { return video::scale(wood, 1.12f); }, 0.45f);
    stage_.flash(cv, on, 60, 0.9f * h);
  }

  void slapstick(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const float g = 0.42f * lifted(b, 0.13f), h = hit(b) * force(b);
    const V3 hinge = at({-190, 0, -60}), a0 = unit(at.way({0.93f, 0.20f, 0.30f})), f0 = unit(cross(a0, at.way({0, 1, 0}))), e = cross(f0, a0);
    for (int i = 0; i < 2; ++i) {
      const float s = i ? g : -g;
      const V3 a = std::cos(s) * a0 + std::sin(s) * f0, f = std::cos(s) * f0 - std::sin(s) * a0;
      box(cv, hinge + (i ? 8.0f : -8.0f) * f, a, e, f, 380, 38, 6, 38, 6, kWood, false);
    }
    stage_.rod(cv, hinge - 48 * e, hinge + 48 * e, 9, 9, kGold);
    stage_.flash(cv, hinge + 300 * a0, 130, 0.9f * h);
  }

  void guiro(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const V3 c = at({-170, 0, -20}), a = unit(at.way({1, 0.12f, 0.10f}));
    const std::vector<Stage::Turned> p = Stage::rounded({{0, 8}, {12, 26}, {60, 46}, {150, 58}, {250, 50}, {310, 30}, {345, 12}, {355, 5}}, 1, 7);
    stage_.lathe(cv, c, a, p, [&](float u) { return u > 0.2f && u < 0.80f ? video::scale(c8(196, 140, 70), 0.80f + 0.20f * std::sin(150 * u)) : c8(176, 118, 58); }, 0.3f);
    // (the stick drawn along the notches: a short stroke in 0.1 s, a long one in 0.35)
    const bool isLong = b.last >= 0 && part_.notes[size_t(b.last)].key == 74;
    const float take = isLong ? 0.35f : 0.11f, u = std::clamp(b.since / take, 0.0f, 1.0f), to = b.last & 1 ? 1.0f : 0.0f, on = to > 0 ? u : 1 - u;
    const float where = b.since > 1e5f ? 0.0f : on, going = u < 1 ? force(b) : 0;
    const V3 q = c + lerp(80, 285, where) * a + 55 * V3{0, 0.25f, 0.95f};
    stick(cv, q, {0, 0, 22}, q + V3{70, 30, 120}, u < 1 ? 0.0f : 0.6f * std::min(1.0f, b.until / 0.08f), 4.5f, kStick, 0, kStick);
    stage_.flash(cv, q, 45, 0.75f * going);
  }

  void clap(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const float up = lifted(b, 0.11f), h = hit(b) * force(b);
    for (int i = 0; i < 2; ++i) {  // (two hands, their palms to each other)
      const float s = i ? 1.0f : -1.0f, out = s * (13 + 62 * up), lean = s * 0.30f * up;
      const V3 heel = at({out, 0, -62});
      auto pt = [&](float along, float across) { return heel + V3{along * std::sin(lean) + 0.25f * across, across, along * std::cos(lean)}; };
      const Rgb skin = i ? c8(238, 206, 178) : c8(226, 190, 160);
      stage_.rod(cv, heel + V3{s * 46, 10, -92}, pt(8, 0), 25, 24, video::scale(skin, 0.86f), 0.05f);
      stage_.rod(cv, pt(6, 0), pt(58, 0), 26, 25, skin, 0.10f);
      for (int k = 0; k < 4; ++k) {
        const float a = -30 + 20.0f * float(k), l = k == 0 ? 62.0f : k == 1 ? 76.0f : k == 2 ? 70.0f : 54.0f;
        stage_.rod(cv, pt(56, a), pt(62 + l, 1.12f * a), 10.5f, 8.5f, video::scale(skin, 0.94f + 0.04f * float(k)), 0.12f);
      }
      stage_.rod(cv, pt(20, 26), pt(66, 46) + V3{-s * 10, 0, 0}, 11, 8.5f, video::scale(skin, 1.03f), 0.12f);
    }
    stage_.flash(cv, at({0, 30, 20}), 95, 0.75f * h);
  }

  // The big drums: the gran cassa on its stand, its head to the player's side; the snare on its tripod; the taiko on its stand.
  void bassDrum(Canvas& cv, double t) const {
    const Beat b = beat(t);
    const V3 a = unit({0.62f, 0.76f, 0.10f}), c{-110, -120, 0};
    for (float s : {-1.0f, 1.0f}) stage_.rod(cv, {s * 330 - 60, 40, -560}, {s * 210 - 60, 0, -330}, 13, 13, kDarkWood, 0.2f);
    stage_.rod(cv, {-410, 40, -560}, {290, 40, -560}, 14, 14, kDarkWood, 0.2f);
    drum(cv, c, a, {{0, 440}, {16, 432}, {380, 432}, {400, 442}}, c8(142, 74, 42), c8(196, 150, 92), b, 0.22f, false);
    const V3 on = c + 402 * a + V3{20, 20, -30};
    stick(cv, on, {150, 130, 70}, on + V3{310, 60, -170}, lifted(b, 0.22f), 11, kStick, 52, c8(236, 230, 216));
  }
  void snare(Canvas& cv, double t) const {
    const V3 up{0, 0.10f, 0.995f};
    // (its two sticks by turns)
    const Beat b = beat(t);
    for (int i = 0; i < 3; ++i) { const float th = 2.1f * float(i) + 0.5f; stage_.rod(cv, {0, 0, -180}, {190 * std::cos(th), 150 * std::sin(th), -380}, 8, 8, kSteel, 0.3f); }
    stage_.rod(cv, {0, 0, -190}, {0, 0, -60}, 10, 10, kSteel, 0.4f);
    drum(cv, {0, 0, -70}, up, {{0, 178}, {12, 174}, {128, 174}, {142, 180}}, c8(150, 88, 48), c8(206, 176, 112), b, 0.30f, false);
    for (int i = 0; i < 8; ++i) { const float th = kPi * (0.08f + 0.84f * float(i) / 7); stage_.rod(cv, V3{176 * std::cos(th), 176 * std::sin(th), -58}, V3{176 * std::cos(th), 176 * std::sin(th), 58}, 3.4f, 3.4f, c8(214, 206, 188), 0.5f); }
    for (int i = 0; i < 2; ++i) {
      const float s = i ? 1.0f : -1.0f;
      const bool mine = b.last >= 0 && (b.last & 1) == i;
      const V3 on = V3{s * 26, 30, 74};
      Beat q = b;
      if (!mine) q.since = std::max(q.since, 0.12f);
      else q.until = std::max(q.until, 0.12f);
      stick(cv, on, {s * 20, -10, 130}, on + V3{s * 190, 250, 120}, lifted(q, 0.08f), 7, kStick, 0, kStick);
    }
  }
  void taiko(Canvas& cv, double t) const {
    const Beat b = beat(t);
    const V3 a = unit({0, 0.80f, 0.60f}), c{0, -150, -130};
    for (float s : {-1.0f, 1.0f}) stage_.rod(cv, {s * 330, 80, -470}, {s * 250, -40, 40}, 22, 18, kDarkWood, 0.15f);
    stage_.rod(cv, {-330, 80, -430}, {330, 80, -430}, 18, 18, kDarkWood, 0.15f);
    drum(cv, c, a, Stage::rounded({{0, 262}, {150, 318}, {300, 330}, {450, 318}, {600, 268}}, 0, 4), c8(132, 44, 30), c8(44, 32, 30), b, 0.25f, false);
    // (the tacks that hold the skin)
    const V3 top = c + 592 * a, e{1, 0, 0}, f = cross(a, e);
    for (int i = 0; i < 28; ++i) { const float th = 2 * kPi * float(i) / 28; stage_.ball(cv, top + 262 * std::cos(th) * e + 262 * std::sin(th) * f, 7.5f, c8(70, 62, 60), 0.5f); }
    for (int i = 0; i < 2; ++i) {
      const float s = i ? 1.0f : -1.0f;
      const bool mine = b.last >= 0 && (b.last & 1) == i;
      Beat q = b;
      if (!mine) q.since = std::max(q.since, 0.3f);
      else q.until = std::max(q.until, 0.3f);
      const V3 on = c + 608 * a + V3{s * 62, 0, 14};
      stick(cv, on, {s * 40, 70, 210}, on + V3{s * 250, 190, 90}, lifted(q, 0.16f), 15, kStick, 0, kStick);
    }
  }
  // Temple-like blocks on a rail, the low ones large, each with its slit; one for each pitch there is.
  void blocks(Canvas& cv, double t) const {
    std::vector<int> keys;
    for (const HeldNote& n : part_.notes)
      if (std::find(keys.begin(), keys.end(), n.key) == keys.end()) keys.push_back(n.key);
    // (the kit's 76 is the high block, 77 the low; a melody's go up with the key)
    const bool kit = part_.name == "wood-blocks";
    std::sort(keys.begin(), keys.end(), [&](int a, int b) { return kit ? a > b : a < b; });
    if (keys.size() > 10) {  // (ten at the most: by their share of the way up)
      std::vector<int> few;
      for (int i = 0; i < 10; ++i) few.push_back(keys[size_t(i) * (keys.size() - 1) / 9]);
      keys = few;
    }
    const int n = int(keys.size());
    if (!n) return;
    const float gap = std::min(170.0f, 460.0f / float(n));
    stage_.rod(cv, {-0.5f * gap * float(n) - 10, 20, -52}, {0.5f * gap * float(n) + 10, 20, -52}, 7, 7, kSteel, 0.4f);
    for (int i = 0; i < n; ++i) {
      const int lo = i ? (keys[size_t(i - 1)] + keys[size_t(i)]) / 2 : 0;
      const int hi = i + 1 < n ? (keys[size_t(i)] + keys[size_t(i + 1)]) / 2 : 127;
      const Beat b = beatOf(t, [&](int k) { return kit || n < 10 ? k == keys[size_t(i)] : k > lo && k <= hi; });
      const float u = n > 1 ? float(i) / float(n - 1) : 0.5f, w = 0.42f * gap * (1.1f - 0.30f * u), z = 40 * (1 - 0.35f * u), x = (float(i) - 0.5f * float(n - 1)) * gap, h = hit(b) * force(b);
      const Rgb c = mix(mix(c8(150, 78, 40), c8(206, 148, 86), u), c8(255, 220, 150), 0.45f * h);
      stage_.flash(cv, {x, 0, 0}, 1.1f * w, 0.7f * h);
      solidPanel(stage_, cv, {{x - w, -40, z}, {x + w, -40, z}, {x + w, 40, z}, {x - w, 40, z}}, video::scale(c, 1.12f), 0.15f);
      solidPanel(stage_, cv, {{x - w, 40, z}, {x + w, 40, z}, {x + w, 40, -z}, {x - w, 40, -z}}, c, 0.18f);
      stage_.rod(cv, {x - 0.78f * w, 42, -0.15f * z}, {x + 0.78f * w, 42, -0.15f * z}, 0.13f * z, 0.13f * z, c8(36, 20, 14), 0);
      if (b.since < 0.5f || b.until < 0.35f) {
        const V3 on{x, 0, z + 4};
        stick(cv, on, {10, -10, 90}, on + V3{60, 150, 120}, lifted(b), 5, kStick, 13, c8(168, 52, 46));
      }
    }
  }
  void vibraslap(Canvas& cv, double t) const {
    const Beat b = beat(t);
    const float ring = force(b) * (b.since < 1e5f ? std::exp(-b.since / 0.55f) : 0.0f), wob = 9 * ring * std::sin(2 * kPi * 13 * std::min(b.since, 10.0f));
    const V3 ball{-150, 0, 70 + wob}, box{140, 0, -20 - 0.4f * wob}, bend{-20, 40, -110};
    stage_.rod(cv, ball, bend + V3{-34, 0, 26}, 5, 5, kSteel, 0.5f), stage_.rod(cv, bend + V3{-34, 0, 26}, bend + V3{34, 0, 8}, 5, 5, kSteel, 0.5f), stage_.rod(cv, bend + V3{34, 0, 8}, box, 5, 5, kSteel, 0.5f);
    stage_.flash(cv, box, 90, 0.8f * ring);
    const Rgb c = mix(kWood, c8(255, 220, 150), 0.4f * ring);
    solidPanel(stage_, cv, {{70, -34, 34 - wob}, {220, -34, 34 - wob}, {220, 34, 34 - wob}, {70, 34, 34 - wob}}, video::scale(c, 1.12f), 0.2f);
    solidPanel(stage_, cv, {{70, 34, 34 - wob}, {220, 34, 34 - wob}, {220, 34, -34 - wob}, {70, 34, -34 - wob}}, c, 0.2f);
    for (int i = 0; i < 5; ++i) stage_.rod(cv, {92 + 26.0f * float(i), 36, -12 - wob + 3 * ring * std::sin(150 * std::min(b.since, 10.0f) + float(i))}, {92 + 26.0f * float(i), 36, 14 - wob}, 2.5f, 2.5f, kGold, 0.5f);
    stage_.ball(cv, ball, 34, c8(178, 58, 44), 0.5f);
    const float up = lifted(b, 0.1f);
    fingerOn(cv, stage_.at(ball + V3{0, 10, 40 + 60 * up}), stage_.at(ball + V3{-90, 10, 150 + 60 * up}), 13 * stage_.scale(), 1 - 0.6f * up, 0.6f);
  }
  // The bell tree: its bowls nested on a rod, the beater drawn down them, each lit as it passes.
  void bellTree(Canvas& cv, double t) const {
    const Beat b = beat(t);
    constexpr int kN = 22;
    const float take = 1.1f, pass = b.since / take * float(kN);
    stage_.rod(cv, {0, 0, -330}, {0, 0, 350}, 5, 5, kSteel, 0.4f);
    for (int i = kN - 1; i >= 0; --i) {
      const float u = float(i) / float(kN - 1), r = 34 + 66 * u, z = 300 - 27.0f * float(i), since = (pass - float(i)) * take / float(kN);
      const float lit = b.last >= 0 && since > 0 ? force(b) * std::exp(-since / 0.9f) : 0;
      stage_.lathe(cv, {0, 0, z - 0.42f * r}, {0, 0, 1}, Stage::rounded({{0, r}, {0.2f * r, 0.93f * r}, {0.38f * r, 0.6f * r}, {0.46f * r, 0.14f * r}}, 0, 3), [&](float) { return mix(kGold, c8(255, 244, 206), 0.75f * lit); }, 0.6f);
      if (lit > 0.3f) stage_.flash(cv, {0, 20, z}, r, 0.30f * lit);
    }
    const float where = b.last >= 0 && b.since < take ? b.since / take : 0, up = b.last >= 0 && b.since < take ? 0.0f : lifted(b, 0.2f), r = 34 + 66 * where;
    stick(cv, {0.8f * r, 0.5f * r, 300 - 27 * float(kN - 1) * where}, {60, 30, 50}, V3{0.8f * r + 190, 80, 340 - 27 * float(kN - 1) * where}, up, 5, kStick, 13, c8(222, 214, 196));
  }
  void snap(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const float up = lifted(b, 0.09f), h = hit(b, 0.08f) * force(b);
    // (a fist seen from the thumb's side: the fingers folded into the palm; the middle one held against the thumb, then down with the rest)
    const Rgb skin = c8(236, 204, 176);
    const float down = b.last >= 0 ? up : 0;
    stage_.rod(cv, at({52, 0, -160}), at({30, 0, -66}), 32, 38, video::scale(skin, 0.86f), 0.05f);
    stage_.rod(cv, at({34, -6, -52}), at({26, -6, -2}), 42, 34, video::scale(skin, 0.90f), 0.05f);
    auto finger = [&](float x, float z, float fold, float r, float light) {  // (its knuckle; 1: folded onto the palm, 0: held up to the thumb's tip)
      const V3 k = at({x + 22, 0, z}), m = at(lerpTo({x - 34, 6, z + 34}, {x - 36, 6, z + 8}, fold)), e = at(lerpTo({x - 62, 12, z + 8}, {x - 12, 20, z - 14}, fold));
      stage_.rod(cv, k, m, r + 1.5f, r, video::scale(skin, light), 0.08f), stage_.rod(cv, m, e, r, r - 2, video::scale(skin, 1.05f * light), 0.08f);
    };
    finger(20, -58, 1, 11, 0.80f), finger(18, -36, 1, 12, 0.86f), finger(16, 20, 0.55f, 12, 0.88f), finger(16, -10, down, 12, 0.96f);
    // (the thumb, its tip where the middle finger's was)
    stage_.rod(cv, at({12, 22, -74}), at({-26, 26, -34}), 17, 14, skin, 0.08f), stage_.rod(cv, at({-26, 26, -34}), at({-48 + 6 * down, 24, 0 + 14 * down}), 14, 11, skin, 0.08f);
    stage_.flash(cv, at({-44, 26, 4}), 62, 0.85f * h);
  }
  static V3 lerpTo(V3 a, V3 b, float u) { return a + u * (b - a); }
  void whistle(Canvas& cv, double t) const {
    const Beat b = beat(t);
    const bool isLong = b.last >= 0 && part_.notes[size_t(b.last)].key == 72;
    const float len = isLong ? 0.75f : 0.2f, on = b.last >= 0 ? 1 - ease((b.since - len) / 0.05f) : 0, wob = 2 * kPi * 9 * std::min(b.since, 10.0f);
    const Rgb steel = mix(kSteel, c8(255, 226, 160), 0.35f * on);
    const V3 c{-20, 0, -8};
    stage_.flash(cv, c + V3{10, 0, 60}, 70, 0.6f * on);
    stage_.lathe(cv, c + V3{0, -24, 0}, {0, 1, 0}, {{0, 52}, {4, 56}, {44, 56}, {48, 52}}, [&](float) { return steel; }, 0.5f);
    solidPanel(stage_, cv, {{-14, 25, 48}, {128, 25, 48}, {128, 25, 20}, {30, 25, 14}}, steel, 0.4f);
    solidPanel(stage_, cv, {{-14, -25, 48}, {128, -25, 48}, {128, 25, 48}, {-14, 25, 48}}, video::scale(steel, 1.12f), 0.4f);
    solidPanel(stage_, cv, {{6, -18, 49}, {34, -18, 49}, {34, 18, 49}, {6, 18, 49}}, c8(24, 24, 28), 0);
    stage_.disc(cv, c + V3{0, 25, 0}, {0, 1, 0}, 40, [&](int x, int y, float cover, float a, float d) { Canvas::blend(cv.px(x, y), video::scale(c8(74, 78, 86), 1 - 0.3f * (a + d)), cover); });
    // (the pea, thrown round inside)
    stage_.ball(cv, c + V3{24 * on * std::cos(wob), 27, on > 0.02f ? 24 * on * std::sin(wob) - 20 * (1 - on) : -22.0f}, 13, c8(206, 160, 98), 0.3f);
    for (int k = 0; k < 4 && on > 0.02f; ++k) {
      const float u = std::fmod(3 * b.since + 0.25f * float(k), 1.0f);
      stage_.flash(cv, {190 - 62 * u, 25, 34}, 9, 0.6f * on * std::sin(kPi * u), c8(180, 210, 236));
    }
    stage_.rod(cv, {-78, 0, -20}, {-96, 0, -34}, 6, 6, steel, 0.5f), stage_.rod(cv, {-96, 0, -34}, {-150, 10, -150}, 3, 3, c8(170, 44, 44), 0.1f);
  }
  // The charrasca: a notched steel tube, a thin rod drawn along it down and up.
  void charrasca(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const V3 c = at({-190, 0, -40}), a = unit(at.way({1, 0.10f, 0.22f}));
    stage_.lathe(cv, c, a, {{0, 26}, {4, 28}, {376, 28}, {380, 26}}, [&](float u) { return u > 0.12f && u < 0.9f ? video::scale(kSteel, 0.82f + 0.18f * std::sin(190 * u)) : kSteel; }, 0.5f);
    const float u = std::clamp(b.since / 0.10f, 0.0f, 1.0f), where = b.last < 0 ? 0 : (b.last & 1 ? u : 1 - u);
    const V3 q = c + lerp(70, 320, where) * a + V3{0, 14, 30};
    stick(cv, q, {0, 0, 18}, q + V3{80, 40, 150}, u < 1 ? 0.0f : 0.5f, 3.2f, kSteel, 0, kSteel);
    stage_.flash(cv, q, 48, 0.75f * force(b) * (1 - u));
  }
  // The music box: its pinned cylinder turning under the comb, a pin lifting each tooth as it sounds.
  void musicBox(Canvas& cv, double t) const {
    int lo = 127, hi = 0;
    for (const HeldNote& n : part_.notes) lo = std::min(lo, n.key), hi = std::max(hi, n.key);
    if (hi < lo) return;
    while (hi - lo < 24) --lo, ++hi;
    const int n = hi - lo + 1;
    const float W = 230, step = 2 * W / float(n);
    auto X = [&](int k) { return -W + (float(k - lo) + 0.5f) * step; };
    const Rgb box = c8(104, 54, 34);
    solidPanel(stage_, cv, {{-290, -170, -70}, {290, -170, -70}, {290, -170, 118}, {-290, -170, 118}}, video::scale(box, 0.8f), 0.12f);  // (its lid, open)
    solidPanel(stage_, cv, {{-268, -168, -56}, {268, -168, -56}, {268, -168, 98}, {-268, -168, 98}}, c8(120, 30, 40), 0.05f);
    solidPanel(stage_, cv, {{-290, -170, -70}, {290, -170, -70}, {290, 170, -70}, {-290, 170, -70}}, c8(58, 32, 24), 0);
    // (a turn takes 12 s; the pins come up to the teeth as their notes do)
    constexpr float kTurn = 12, kR = 56;
    const V3 c{0, -62, -30};
    stage_.lathe(cv, c - V3{W + 16, 0, 0}, {1, 0, 0}, {{0, kR - 6}, {4, kR}, {2 * W + 28, kR}, {2 * W + 32, kR - 6}}, [&](float) { return kGold; }, 0.45f);
    const auto from = std::lower_bound(part_.notes.begin(), part_.notes.end(), t - 0.30 * kTurn, [](const HeldNote& q, double v) { return q.t < v; });
    for (auto it = from; it != part_.notes.end() && it->t < t + 0.40 * kTurn; ++it) {
      const float th = 2 * kPi * float(it->t - t) / kTurn;  // (0 at the teeth, the player's side; coming over the top)
      const V3 way{0, std::cos(th), std::sin(th)};
      if (stage_.near(way) < 0) continue;
      stage_.ball(cv, c + V3{X(it->key), 0, 0} + (kR + 1) * way, std::min(3.4f, 0.42f * step), it->t <= t && t - it->t < 0.25 ? c8(255, 240, 200) : c8(250, 226, 160), 0.7f);
    }
    // The comb: its bass teeth long, the treble's short.
    solidPanel(stage_, cv, {{-W - 8, 78, -28}, {W + 8, 78, -28}, {W + 8, 140, -28}, {-W - 8, 140, -28}}, c8(150, 154, 164), 0.3f);
    std::vector<float> ring(size_t(n), 0.0f);
    std::vector<float> up(size_t(n), 0.0f);
    for (auto it = std::upper_bound(part_.notes.begin(), part_.notes.end(), t, [](double v, const HeldNote& q) { return v < q.t; }); it != part_.notes.begin() && t - (it - 1)->t < 4; --it)
      ring[size_t((it - 1)->key - lo)] = std::max(ring[size_t((it - 1)->key - lo)], (it - 1)->force * std::exp(-float(t - (it - 1)->t) / 1.0f));
    for (auto it = std::upper_bound(part_.notes.begin(), part_.notes.end(), t, [](double v, const HeldNote& q) { return v < q.t; }); it != part_.notes.end() && it->t - t < 0.12; ++it) up[size_t(it->key - lo)] = 1 - float(it->t - t) / 0.12f;
    for (int k = lo; k <= hi; ++k) {
      const float r = ring[size_t(k - lo)], z = -26 + 7 * up[size_t(k - lo)] + 2 * r * std::sin(90 * float(std::fmod(t, 100.0)) + float(k));
      const Rgb q = mix(c8(206, 210, 218), c8(255, 208, 120), std::min(1.0f, 1.1f * r));
      stage_.rod(cv, {X(k), 84, -24}, {X(k), -2, z}, 0.40f * step, 0.34f * step, q, 0.5f);
      if (r > 0.03f) stage_.flash(cv, {X(k), 6, z}, 20, 0.65f * r);
    }
    solidPanel(stage_, cv, {{-290, 170, -70}, {290, 170, -70}, {290, 170, -128}, {-290, 170, -128}}, box, 0.18f);
    for (float s : {-1.0f, 1.0f}) solidPanel(stage_, cv, {{s * 290, -170, -70}, {s * 290, 170, -70}, {s * 276, 170, -70}, {s * 276, -170, -70}}, video::scale(box, 1.1f), 0.1f);
  }

  void lapDrums(Canvas& cv, double t) const {
    const std::string& n = part_.name;
    const Carried at(poseAt(t));
    const V3 up = at.way({0, 0, 1});
    if (n == "bongo") {
      for (int i = 0; i < 2; ++i) {
        const Beat b = beatOf(t, [&](int k) { return (k == 60) == (i == 1); });
        const float r = i ? 92 : 112;
        if (i == 1) stage_.rod(cv, at({-20, 0, -20}), at({40, 0, -20}), 26, 26, kDarkWood, 0.1f);
        drum(cv, at({i ? 118.0f : -112.0f, 0, -80}), up, {{0, 0.82f * r}, {150, r}, {164, r + 5}}, i ? kWood : video::scale(kWood, 0.92f), kSteel, b, 0.55f, true);
      }
    } else if (n == "conga") {
      bool low = false, high = false;
      for (const HeldNote& q : part_.notes) (q.key == 64 ? low : high) = true;
      const bool two = low && high;
      for (int i = 0; i < 2; ++i) {
        if (!two && (i == 1) != high) continue;
        const Beat b = beatOf(t, [&](int k) { return (k != 64) == (i == 1); });
        const float r = i ? 140 : 155;
        drum(cv, at({two ? (i ? 185.0f : -185.0f) : 0.0f, 0, -440}), up, {{0, 0.66f * r}, {200, 1.02f * r}, {380, 1.16f * r}, {560, 1.08f * r}, {680, r}, {698, r + 7}}, i ? c8(158, 62, 40) : c8(140, 52, 36), kSteel, b, 0.6f, true);
      }
    } else if (n == "timbale") {
      for (int i = 0; i < 2; ++i) {
        const Beat b = beatOf(t, [&](int k) { return (k == 65) == (i == 1); });
        const float r = i ? 165 : 180;
        const V3 c = at({i ? 190.0f : -190.0f, 0, -40});
        drum(cv, c, up, {{0, r}, {150, r}, {166, r + 6}}, mix(kSteel, kGold, 0.35f), kSteel, b, 0.45f, false);
        const V3 on = c + 166 * up + V3{i ? 34.0f : -34.0f, 30, 0};
        stick(cv, on, {0, -20, 120}, on + V3{i ? 150.0f : -150.0f, -230, 130}, lifted(b), 6, kStick, 0, kStick);
      }
    } else if (n == "surdo") {
      const Beat b = beat(t);
      drum(cv, at({0, 0, -300}), up, {{0, 256}, {16, 250}, {500, 250}, {520, 257}}, c8(186, 188, 196), c8(208, 172, 80), b, 0.2f, false);
      const V3 on = at({0, 0, 0}) + 220 * up;
      stick(cv, on, {60, -30, 170}, on + V3{260, -260, 190}, lifted(b, 0.16f), 9, kStick, 38, c8(232, 226, 212));
    } else {  // (the cuica: rubbed, not struck: its stick's wet cloth going in and out under the head)
      const Beat b = beat(t);
      const bool on = b.last >= 0 && b.since < 0.45f;
      const float rub = on ? 22 * std::sin(2 * kPi * 7 * b.since) * std::exp(-b.since / 0.3f) : 0;
      const V3 c = at({0, 0, -110});
      const V3 a = unit(at.way({0.25f, 0.25f, 1}));
      stage_.rod(cv, c - (70 + rub) * a, c + 40 * a, 5, 5, kStick);
      drum(cv, c, a, {{0, 100}, {12, 96}, {215, 104}, {230, 110}}, kSteel, kGold, b, 0.1f, true);
    }
  }

  void darbuka(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    // (under the arm, its head to the audience and a little up)
    const V3 a = unit(at.way({-0.50f, 0.74f, 0.26f})), c = at({150, -210, -70});
    const bool low = b.last >= 0 && part_.notes[size_t(b.last)].key == 61;
    drum(cv, c, a, {{0, 92}, {60, 74}, {150, 56}, {210, 62}, {290, 120}, {395, 128}, {410, 133}}, c8(172, 130, 72), kSteel, b, low ? 0.15f : 0.72f, true);
  }

  void tamtam(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const float ring = force(b) * (b.since < 1e5f ? (1 - std::exp(-b.since / 0.25f)) * std::exp(-b.since / 4.0f) : 0.0f);  // (it blooms)
    for (float s : {-1.0f, 1.0f}) stage_.rod(cv, {s * 210, 0, 555}, at({s * 210, 0, 400}), 5, 5, c8(196, 178, 146), 0.1f);
    const V3 n = at.way({0, 1, 0}), c = at({0, 0, 0});
    plate(cv, c, n, 455, 0.9f * ring, c8(160, 116, 62));
    stage_.flash(cv, c, 420, 0.45f * ring);
    const V3 on = c + 30 * n + V3{60, 0, -70};
    stick(cv, on, {120, 200, 60}, on + V3{330, 160, -210}, lifted(b, 0.22f), 13, kDarkWood, 62, c8(216, 206, 190));
    stage_.flash(cv, on, 120, 0.7f * hit(b) * force(b));
  }

  void suspended(Canvas& cv, double t) const {
    const Carried at(poseAt(t));
    const Beat b = beat(t);
    const float ring = force(b) * (b.since < 1e5f ? std::exp(-b.since / 1.8f) : 0.0f);
    stage_.shadow(cv, {0, 0, -310}, 170, 110, 0.35f);
    for (int k = 0; k < 3; ++k) stage_.rod(cv, {0, 0, -210}, {170 * std::cos(2.1f * float(k) + 0.6f), 170 * std::sin(2.1f * float(k) + 0.6f), -310}, 7, 7, c8(130, 134, 142));
    stage_.rod(cv, {0, 0, -250}, {0, 0, 24}, 8, 7, c8(150, 154, 162));
    plate(cv, at({0, 0, 0}), at.way({0, 0, 1}), 230, ring, kGold);
    stage_.ball(cv, {0, 0, 26}, 13, c8(60, 56, 56), 0.2f);
    for (int i = 0; i < 2; ++i) {
      Beat q = b;  // (a roll by turns)
      if (b.last >= 0 && (b.last & 1) != i) q.since += 0.2f;
      if (((b.last + 1) & 1) != i) q.until += 0.2f;
      const float s = i ? 1.0f : -1.0f;
      const V3 on = at({s * 178, 20, 6});
      stick(cv, on, {s * 20, 0, 110}, on + V3{s * 120, -200, 120}, lifted(q, 0.10f), 6, kStick, 24, c8(188, 60, 56));
    }
    stage_.flash(cv, at({0, 0, 0}), 210, 0.35f * ring);
  }

  Stage stage_;
  void (HandTile::*draw_)(Canvas&, double) const = nullptr;
};

}  // namespace

std::unique_ptr<HeldTile> makeHandTile(HeldPart part, float x, float y, float w, float h) { return std::make_unique<HandTile>(std::move(part), x, y, w, h); }

}  // namespace pajupilli
