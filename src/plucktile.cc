// The guitars', the electric basses' and the banjo's tiles (src/plucktile.h).
#include "plucktile.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "tilepaint.h"

namespace pajupilli {

using namespace video;

namespace {

float smooth(float u) { u = std::clamp(u, 0.0f, 1.0f); return u * u * (3 - 2 * u); }
constexpr float kFrame = 0.00533f;  // (s between two frames kept: src/midifile.cc)
const Rgb kSkin = c8(244, 224, 200), kSkinDeep = c8(206, 168, 138);

}  // namespace

bool pluckTileFits(const std::string& n) {
  for (const char* k : {"nylon-guitar", "flamenco-guitar", "steel-guitar", "slide-guitar", "jazz-guitar", "clean-guitar", "muted-guitar",
                        "overdriven-guitar", "distortion-guitar", "electric-bass", "pick-bass", "slap-bass-1", "slap-bass-2",
                        "fretless-bass", "banjo", "sitar", "shamisen"})
    if (n == k) return true;
  return false;
}

PluckTile::PluckTile(PluckPart part, float x, float y, float w, float h, const Theme& th)
    : part_(std::move(part)), th_(th), x_(x), y_(y), w_(w), h_(h), n_(std::min(part_.shape.strings, PluckFrame::kStrings)), full_(1000 * part_.shape.scale) {
  const std::string& n = part_.shape.name;
  body_ = n == "nylon-guitar" || n == "flamenco-guitar" ? kClassical : n == "steel-guitar" || n == "slide-guitar" ? kDreadnought
        : n == "jazz-guitar" ? kArchtop : n == "distortion-guitar" ? kSingleCut : n == "banjo" ? kBanjo : n == "sitar" ? kSitar : n == "shamisen" ? kShamisen : n.find("bass") != std::string::npos ? kBassBody : kSolid;
  bridgeGap_ = body_ == kClassical ? 11.6f : body_ == kBassBody ? (n_ > 4 ? 17.5f : 19.0f) : 10.6f;
  nutGap_ = body_ == kClassical ? 8.8f : body_ == kBassBody ? 10.0f : 7.4f;
  if (body_ == kSitar) bridgeGap_ = 9.5f, nutGap_ = 9.5f;
  if (body_ == kShamisen) bridgeGap_ = 11.0f, nutGap_ = 7.6f;
  pluckAt_ = body_ == kSitar ? 165 : body_ == kShamisen ? 48 : body_ == kClassical || body_ == kDreadnought ? 135 : body_ == kArchtop ? 150 : body_ == kBanjo ? 62 : body_ == kBassBody ? 140 : 105;
  const float left = body_ == kBassBody ? -165 : body_ == kDreadnought || body_ == kArchtop ? -238 : body_ == kBanjo ? -150 : body_ == kSitar ? -170 : body_ == kShamisen ? -110 : -195;
  const float right = full_ + (body_ == kBassBody ? 225 : body_ == kSitar ? 245 : 185), half = body_ == kArchtop ? 222 : body_ == kSitar ? 185 : body_ == kShamisen ? 150 : 205;
  for (const PluckFrame& f : part_.frames) moves_ = moves_ || f.moves;
  const float room = moves_ ? 55 : 0;  // (to move in, mm)
  scale_ = std::min(w_ / (right - left + 2 * room), h_ / (2 * half + 1.2f * room));
  ox_ = x_ + 0.5f * w_ - 0.5f * scale_ * (left + right), oy_ = y_ + 0.5f * h_;
  std::vector<float> swings;
  for (const PluckFrame& f : part_.frames)
    for (int s = 0; s < n_; ++s)
      if (f.swing[s] > 1e-9f) swings.push_back(f.swing[s]);
  if (!swings.empty()) {
    const auto at = swings.begin() + long((swings.size() - 1) * 97 / 100);
    std::nth_element(swings.begin(), at, swings.end());
    swingPeak_ = std::max(1e-9f, *at);
  }
  leftHand();
  rightHand();
  if (moves_) makeSprite();
}

PluckTile::Map& PluckTile::held() {
  static thread_local Map m{};
  return m;
}

// About the middle of the body: seen from 2.4 m, so that what is nearer is a little larger.
PluckTile::Map PluckTile::mapOf(const LapPose& p) const {
  constexpr float kMiddle = 50, kFrom = 2400;
  const float ct = float(std::cos(p.turn)), st = float(std::sin(p.turn)), cn = float(std::cos(p.neck)), sn = float(std::sin(p.neck));
  const float cx = ox_ + scale_ * (kMiddle + 1000 * float(p.side)), cy = oy_ - scale_ * 1000 * float(p.lift);
  // (u = x - kMiddle: right and down on the picture; the depth: the neck goes back as the top turns to the right)
  const float g = st / kFrom, k = 1 - 1000 * float(p.ahead) / kFrom - g * kMiddle;
  Map m{scale_ * cn * ct, scale_ * sn, -scale_ * cn * ct * kMiddle, -scale_ * sn * ct, scale_ * cn, scale_ * sn * ct * kMiddle, g, 0, k};
  for (int c = 0; c < 3; ++c) m[size_t(c)] += cx * m[size_t(6 + c)], m[size_t(3 + c)] += cy * m[size_t(6 + c)];
  return m;
}

// Drawn once on black and once on white: what differs is what shows through.
void PluckTile::makeSprite() {
  sx_ = int(x_) - 8, sy_ = int(y_) - 8, sw_ = int(w_) + 16, sh_ = int(h_) + 16;
  const float scale0 = scale_, ox0 = ox_, oy0 = oy_;
  scale_ *= 2, ox_ = 2 * (ox_ - float(sx_)), oy_ = 2 * (oy_ - float(sy_));
  Canvas dark(2 * sw_, 2 * sh_), pale(2 * sw_, 2 * sh_);
  std::fill(pale.data().begin(), pale.data().end(), 255.0f);
  drawBody(dark), drawBody(pale);
  scale_ = scale0, ox_ = ox0, oy_ = oy0;
  sprite_.resize(size_t(4) * dark.data().size() / 3);
  for (size_t i = 0; i < sprite_.size() / 4; ++i) {
    const float* a = &dark.data()[3 * i];
    const float* b = &pale.data()[3 * i];
    for (int c = 0; c < 3; ++c) sprite_[4 * i + size_t(c)] = a[c];
    sprite_[4 * i + 3] = std::clamp(1 - (b[0] - a[0] + b[1] - a[1] + b[2] - a[2]) / 765, 0.0f, 1.0f);
  }
}

void PluckTile::drawSprite(Canvas& cv, const Map& m) const {
  // The way back, from the picture to the sprite: the inverse of m, then mm to its pixels.
  const auto& a = m;
  Map q{a[4] * a[8] - a[5] * a[7], a[2] * a[7] - a[1] * a[8], a[1] * a[5] - a[2] * a[4], a[5] * a[6] - a[3] * a[8], a[0] * a[8] - a[2] * a[6],
        a[2] * a[3] - a[0] * a[5], a[3] * a[7] - a[4] * a[6], a[1] * a[6] - a[0] * a[7], a[0] * a[4] - a[1] * a[3]};
  const float bx = 2 * (ox_ - float(sx_)), by = 2 * (oy_ - float(sy_));
  const int W = 2 * sw_, H = 2 * sh_;
  const int x0 = std::max(0, sx_), x1 = std::min(cv.width(), sx_ + sw_), y0 = std::max(0, sy_), y1 = std::min(cv.height(), sy_ + sh_);
  for (int y = y0; y < y1; ++y)
    for (int x = x0; x < x1; ++x) {
      const float px = float(x) + 0.5f, py = float(y) + 0.5f, w = 1 / (q[6] * px + q[7] * py + q[8]);
      const float u = bx + 2 * scale_ * w * (q[0] * px + q[1] * py + q[2]) - 0.5f, v = by + 2 * scale_ * w * (q[3] * px + q[4] * py + q[5]) - 0.5f;
      if (!(u > 1 && v > 1 && u < float(W - 3) && v < float(H - 3))) continue;
      // (a tent two of its pixels wide each way, one of the picture's: 3 x 3)
      const int iu = int(u + 0.5f), iv = int(v + 0.5f);
      const float fu = u - float(iu), fv = v - float(iv);
      const float wu[3] = {0.5f * (0.5f - fu), 0.5f, 0.5f * (0.5f + fu)}, wv[3] = {0.5f * (0.5f - fv), 0.5f, 0.5f * (0.5f + fv)};
      float s[4] = {0, 0, 0, 0};
      for (int j = 0; j < 3; ++j) {
        const float* r = &sprite_[4 * (size_t(iv + j - 1) * size_t(W) + size_t(iu - 1))];
        for (int i = 0; i < 3; ++i)
          for (int c = 0; c < 4; ++c) s[c] += wv[j] * wu[i] * r[4 * i + c];
      }
      if (s[3] < 0.002f) continue;
      float* p = cv.px(x, y);
      for (int c = 0; c < 3; ++c) p[c] = p[c] * (1 - s[3]) + s[c];
    }
}

float PluckTile::stringY(int s, float x) const { return (float(s) - 0.5f * float(n_ - 1)) * lerp(bridgeGap_, nutGap_, x / full_); }

float PluckTile::startOf(int s) const { return body_ == kBanjo && s == 0 ? fretX(5) : body_ == kSitar && s < 2 ? (s ? 450.0f : 600.0f) : full_; }

float PluckTile::push(int s, float cents) const { return body_ == kSitar ? -std::clamp(0.055f * cents, 0.0f, 34.0f) : (s >= n_ / 2 ? -1.0f : 1.0f) * std::clamp(0.045f * cents, -11.0f, 11.0f); }

// The fingers over the whole piece: which holds what, at each change of what is held; then eased (~25 ms), read 40 ms
// ahead, so that a finger is there as its string is struck.
void PluckTile::leftHand() {
  const std::vector<PluckFrame>& F = part_.frames;
  const size_t n = F.size();
  std::vector<Fingers> aim(n);
  float hand = 2;  // (the first finger's fret)
  int was[PluckFrame::kStrings];
  std::fill(was, was + PluckFrame::kStrings, -1);
  struct Hold { int first, last; bool used; };  // (the strings a finger lies on)
  std::array<Hold, 4> hold{};
  for (size_t i = 0; i < n; ++i) {
    const PluckFrame& f = F[i];
    int now[PluckFrame::kStrings];
    bool changed = i == 0;
    for (int s = 0; s < n_; ++s) now[s] = f.down[s] && f.fret[s] > 0.3f ? int(std::lround(f.fret[s])) : 0, changed = changed || now[s] != was[s];
    if (changed) {
      std::copy(now, now + n_, was);
      std::vector<std::pair<int, int>> held;  // (fret, string)
      for (int s = 0; s < n_; ++s)
        if (now[s] > 0) held.push_back({now[s], s});
      std::sort(held.begin(), held.end());
      for (Hold& h : hold) h.used = false;
      if (!held.empty()) {
        const int lo = held.front().first, hi = held.back().first;
        if (held.size() > 1 || lo < hand) hand = float(lo);
        else if (float(hi) > hand + 3) hand = float(hi - 3);
        // (fewer fingers than strings: one laid across those at one fret, the lowest fret first)
        std::vector<std::array<int, 3>> groups;  // (fret, its first and last string)
        for (const auto& [fret, s] : held) groups.push_back({fret, s, s});
        for (size_t g = 0; groups.size() > 4 && g < groups.size(); ++g)
          while (groups.size() > 4 && g + 1 < groups.size() && groups[g + 1][0] == groups[g][0]) groups[g][2] = groups[g + 1][2], groups.erase(groups.begin() + long(g) + 1);
        if (groups.size() > 4) groups.resize(4);
        int least = 0;
        for (size_t g = 0; g < groups.size(); ++g) {
          const int most = 4 - int(groups.size() - g), k = std::clamp(int(std::lround(float(groups[g][0]) - hand)), least, most);
          hold[size_t(k)] = {groups[g][1], groups[g][2], true};
          least = k + 1;
        }
      }
    }
    for (int k = 0; k < 4; ++k) {
      const Hold& h = hold[size_t(k)];
      Finger& q = aim[i][size_t(k)];
      const float capo = float(part_.shape.capo);
      auto at = [&](float fret) {  // (just behind the fret; on a fretless on its place)
        const float a = fretX(capo + fret);
        return part_.shape.fretless || part_.shape.bar ? a : a + std::min(0.40f * (fretX(capo + fret - 1) - a), 9.0f);
      };
      if (h.used) {
        q.x = at(f.fret[h.first]);
        q.y = stringY(h.first, q.x) + push(h.first, f.bend[h.first]), q.y1 = stringY(h.last, q.x) + push(h.last, f.bend[h.last]), q.press = 1;
      } else {
        q.x = at(std::max(1.0f, hand + float(k)));
        q.y = q.y1 = stringY(n_ - 1, q.x) + 15, q.press = 0;
      }
    }
  }
  left_.resize(n);
  const float keep = std::exp(-kFrame / 0.018f);
  Fingers x{};
  for (size_t i = 0; i < n; ++i) {
    const Fingers& a = aim[std::min(n - 1, i + 7)];
    for (size_t k = 0; k < 4; ++k) {
      auto ease = [&](float& v, float to) { v = i ? lerp(to, v, keep) : to; };
      ease(x[k].x, a[k].x), ease(x[k].y, a[k].y), ease(x[k].y1, a[k].y1), ease(x[k].press, a[k].press);
    }
    left_[i] = x;
  }
}

// The right hand's strokes: what comes within 25 ms by one means is one gesture, a strum where it crosses three strings or
// more; fingers no one named are dealt (the thumb the low strings, the others upwards; a banjo's roll by thumb, index and
// middle, no finger twice in a row).
void PluckTile::rightHand() {
  struct Hit { float t; PluckTouch p; };
  std::vector<Hit> hits;
  for (const PluckFrame& f : part_.frames)
    for (const PluckTouch& p : f.touches)
      if (p.hand != PluckTouch::kLeft && p.string >= 0 && p.string < n_) hits.push_back({float(f.t), p});
  int lastFinger = -1;
  float lastT = -10;
  for (size_t i = 0; i < hits.size();) {
    const int hand = hits[i].p.hand, group = hand == PluckTouch::kPick ? kGroupPick : hand == PluckTouch::kStrumming ? kGroupStrum : kGroupFingers;
    auto same = [&](const Hit& h) { return (h.p.hand == PluckTouch::kPick ? kGroupPick : h.p.hand == PluckTouch::kStrumming ? kGroupStrum : kGroupFingers) == group; };
    size_t j = i + 1;
    unsigned seen = 1u << hits[i].p.string;
    while (j < hits.size() && same(hits[j]) && hits[j].t - hits[j - 1].t < 0.025f && !(seen >> hits[j].p.string & 1)) seen |= 1u << hits[j++].p.string;
    const int a = hits[i].p.string, b = hits[j - 1].p.string;
    if (group == kGroupFingers) {
      std::vector<size_t> up;
      for (size_t k = i; k < j; ++k) up.push_back(k);
      std::sort(up.begin(), up.end(), [&](size_t p, size_t q) { return hits[p].p.string < hits[q].p.string; });
      int least = 0;
      for (size_t k = 0; k < up.size(); ++k) {
        Hit& h = hits[up[k]];
        int f = h.p.hand;
        if (f == PluckTouch::kFingers) {
          const int s = h.p.string, low = n_ == 5 ? 1 : 2;
          if (body_ == kBanjo) {
            f = s <= 1 ? 0 : s == 2 ? (lastFinger == 0 && h.t - lastT < 0.3f ? 1 : 0) : s == 3 ? 1 : 2;
            if (f == lastFinger && h.t - lastT < 0.3f && s >= 2) f = f == 2 ? 1 : f == 1 ? 2 : 1;
          } else if (s <= low && least == 0) f = 0;
          else f = up.size() > 1 ? std::max(1, std::min(3, s - (n_ - 4))) : lastFinger == 1 && h.t - lastT < 0.5f ? 2 : 1;
          f = std::clamp(f, least, 3);
        }
        least = std::min(f + 1, 4);
        lastFinger = f, lastT = h.t;
        const float y = stringY(h.p.string, pluckAt_), way = f == 0 ? 1.0f : -1.0f, throwBy = h.p.kind == PluckTouch::kPop ? 13.0f : 7.5f;
        std::vector<Key>& keys = finger_[size_t(f)];
        keys.push_back({h.t, y}), keys.push_back({h.t + 0.045f, y + way * throwBy});
        hits_[size_t(f)].push_back(h.t);
        strokes_.push_back({h.t, h.t, y, y, int(way), group, h.p.kind});
      }
    } else {
      const bool strum = j - i >= 3;
      const int way = j - i > 1 ? (b >= a ? 1 : -1) : hits[i].p.way >= 0 ? 1 : -1;
      const float t0 = hits[i].t, t1 = hits[j - 1].t, over = strum ? 26 : 5, lead = strum ? 0.045f : 0.018f;
      const float y0 = stringY(a, pluckAt_) - float(way) * over, y1 = stringY(b, pluckAt_) + float(way) * over;
      std::vector<Key>& keys = group == kGroupPick ? pick_ : hand_;
      keys.push_back({t0 - lead, y0});
      if (strum) keys.push_back({t0, stringY(a, pluckAt_)}), keys.push_back({t1 + 0.001f, stringY(b, pluckAt_)});
      keys.push_back({t1 + lead, y1});
      strokes_.push_back({t0, t1, strum ? y0 : stringY(a, pluckAt_), strum ? y1 : stringY(b, pluckAt_), way, group, hits[i].p.kind});
    }
    i = j;
  }
  // (strokes closer than their leads: the later one's keys win)
  auto tidy = [](std::vector<Key>& k) {
    std::vector<Key> o;
    for (const Key& q : k) {
      while (!o.empty() && o.back().t >= q.t - 0.002f) o.pop_back();
      o.push_back(q);
    }
    k = std::move(o);
  };
  for (std::vector<Key>& k : finger_) tidy(k);
  tidy(pick_), tidy(hand_);
  std::stable_sort(strokes_.begin(), strokes_.end(), [](const Stroke& a, const Stroke& b) { return a.t0 < b.t0; });
}

float PluckTile::actorY(const std::vector<Key>& keys, double t, float rest) const {
  if (keys.empty()) return rest;
  const auto it = std::lower_bound(keys.begin(), keys.end(), t, [](const Key& k, double v) { return k.t < v; });
  const Key* a = it == keys.begin() ? nullptr : &*(it - 1);
  const Key* b = it == keys.end() ? nullptr : &*it;
  if (a && b && b->t - a->t < 0.30f) return lerp(a->y, b->y, smooth(float(t - a->t) / (b->t - a->t)));
  // (long between: back to its rest, then to the next in time)
  float y = rest;
  if (a) y = lerp(a->y, rest, smooth(float(t - a->t) / 0.14f));
  if (b && b->t - t < 0.15) y = lerp(y, b->y, smooth(1 - float(b->t - t) / 0.15f));
  return y;
}

float PluckTile::shown(int group, double t) const {
  if (strokes_.empty()) return 0;
  const auto it = std::upper_bound(strokes_.begin(), strokes_.end(), t, [](double v, const Stroke& s) { return v < s.t0; });
  const Stroke* a = it == strokes_.begin() ? nullptr : &*(it - 1);
  const Stroke* b = it == strokes_.end() ? nullptr : &*it;
  const int before = a ? a->group : b->group, after = b ? b->group : a->group;
  if (before == after) return group == before ? 1.0f : 0.0f;
  const float gap = b->t0 - a->t1, change = std::min(0.18f, 0.7f * gap), u = smooth(1 - (b->t0 - 0.1f * gap - float(t)) / std::max(0.01f, change));
  return group == before ? 1 - u : group == after ? u : 0.0f;
}

void PluckTile::quad(Canvas& cv, std::vector<P> o, Rgb c, float gloss, float alpha) const {
  float y0 = 1e9f, y1 = -1e9f;
  for (P& p : o) p = place(p.x, p.y), y0 = std::min(y0, p.y), y1 = std::max(y1, p.y);
  fillOutline(cv, o, 1.2f, [&](int x, int y, float cover, float) {
    const float a = 2 * (y + 0.5f - y0) / std::max(1.0f, y1 - y0) - 1;
    Canvas::blend(cv.px(x, y), mix(scale(c, 1.10f - 0.34f * std::max(0.0f, a)), c8(255, 246, 230), gloss * std::exp(-12 * (a + 0.4f) * (a + 0.4f))), alpha * cover);
  });
}

void PluckTile::drawStill(Canvas& cv) const {
  if (!moves_) drawBody(cv);
}

// The sitar: its gourd and its table, the wide neck with its arched frets, the sympathetic strings under them, the upper gourd.
void PluckTile::drawSitar(Canvas& cv) const {
  const Rgb teak = c8(122, 64, 36), dark = c8(74, 38, 24), bone = c8(238, 230, 210), brass = c8(214, 178, 104);
  auto round = [&](float x, float y, float r, Rgb top, Rgb low, float alpha = 1, float feather = 1) { const P q = place(x, y); cv.disc(q.x, q.y, r * scale_, top, low, alpha, feather); };
  round(38, 10, 166, c8(0, 0, 0), c8(0, 0, 0), 0.30f, 22 * scale_ + 1);
  round(790, 8, 92, c8(0, 0, 0), c8(0, 0, 0), 0.25f, 16 * scale_ + 1);
  round(785, 0, 92, c8(188, 120, 60), c8(96, 50, 28));  // (the upper gourd, behind the neck)
  round(765, -28, 34, c8(255, 226, 170), c8(255, 226, 170), 0.16f, 40 * scale_ + 1);
  round(28, 0, 165, c8(170, 98, 52), c8(84, 42, 26));
  quad(cv, smoothOutline(std::vector<P>{{120, -118}, {190, -62}, {262, -43}, {262, 43}, {190, 62}, {120, 118}}, 6), teak, 0.12f);
  round(24, 0, 146, bone, scale(bone, 0.82f)), round(24, 0, 142.5f, dark, dark), round(24, 0, 140, c8(206, 146, 86), c8(170, 110, 62));
  for (int i = 0; i < 20; ++i) { const float a = 2 * float(M_PI) * (float(i) + 0.5f) / 20; if (std::cos(a) < 0.9f) round(24 + 128 * std::cos(a), 128 * std::sin(a), 3.4f, c8(96, 44, 28), c8(96, 44, 28)); }
  // The neck, hollowed, its bone edges; the head with its carved end.
  const float end = full_ + 195;
  quad(cv, {{228, -45}, {end - 25, -43}, {end, -26}, {end + 14, 0}, {end, 26}, {end - 25, 43}, {228, 45}}, teak, 0.10f);
  quad(cv, {{228, -38}, {full_, -37}, {full_, 37}, {228, 38}}, scale(dark, 0.95f), 0.05f);
  for (float y : {-41.0f, 41.0f}) quad(cv, {{232, y - 1.6f}, {end - 30, y - 1.6f}, {end - 30, y + 1.6f}, {232, y + 1.6f}}, bone, 0, 0.9f);
  auto rod = [&](P a, P b, float r, Rgb c, float alpha) {
    Veil v(cv);
    const float q = std::max(0.5f, r * scale_);
    v.segment(place(a.x, a.y), place(b.x, b.y), q + 1, [&](float d2, float) { return std::clamp(q - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
    v.apply([&](float* p, float m) { Canvas::blend(p, c, alpha * m); });
  };
  for (int i = 0; i < 11; ++i) {  // (the tarafs, under the frets, each to its own peg)
    const float y = -30 + 6.0f * float(i), x = 330 + 38.0f * float(i);
    rod({-6, 0.8f * y}, {x, y}, 0.35f, c8(226, 214, 184), 0.45f), round(x, y, 2.2f, bone, scale(bone, 0.7f));
    rod({x, 43}, {x, 58}, 3.0f, dark, 1), round(x, 60, 5.0f, scale(teak, 1.2f), dark);
  }
  for (int f = 1; f <= 19; ++f) {
    if (f == 1 || f == 8 || f == 13) continue;  // (tied on for the raga's notes)
    const float x = fretX(float(f));
    if (x < 246) break;
    rod({x + 3, 45}, {x + 3, -43}, 2.4f, c8(0, 0, 0), 0.35f), rod({x, 45}, {x, -45}, 2.0f, brass, 1), rod({x - 0.7f, 30}, {x - 0.7f, -36}, 0.7f, c8(255, 246, 214), 0.8f);
  }
  for (int i = 0; i < 5; ++i) {  // (the main strings' pegs)
    const bool side = i > 2;
    const float x = side ? 0 : full_ + 38 + 48.0f * float(i);
    if (side) { const float px = i == 3 ? 600.0f : 450.0f; rod({px, -43}, {px, -66}, 4, dark, 1), round(px, -70, 9, scale(teak, 1.25f), dark), round(px, -43, 2.6f, bone, bone); continue; }
    rod({x, -42}, {x, -66}, 4, dark, 1), round(x, -72, 10, scale(teak, 1.25f), dark);
  }
  for (float x : {full_ - 2, full_ + 13}) quad(cv, {{x, -30}, {x + 4, -30}, {x + 4, 32}, {x, 32}}, bone, 0.1f);
  quad(cv, smoothOutline(std::vector<P>{{-13, -36}, {13, -36}, {13, 36}, {-13, 36}}, 3), bone, 0.12f);  // (the jawari)
  quad(cv, {{-134, -13}, {-112, -9}, {-112, 9}, {-134, 13}}, bone, 0.1f);
}

// The shamisen: a small square body skinned on both sides, a long bare neck, three long pegs.
void PluckTile::drawShamisen(Canvas& cv) const {
  const Rgb karin = c8(126, 54, 34), skin = c8(240, 232, 212), ivory = c8(244, 238, 222);
  const std::vector<P> body = smoothOutline(std::vector<P>{{-88, -72}, {-74, -92}, {26, -98}, {124, -90}, {136, -72}, {139, 0}, {136, 72}, {124, 90}, {26, 98}, {-74, 92}, {-88, 72}, {-91, 0}}, 5);
  std::vector<P> shade;
  for (const P& p : body) { P q = place(p.x, p.y); q.x += 7 * scale_, q.y += 11 * scale_; shade.push_back(q); }
  fillOutline(cv, shade, 20, [&](int x, int y, float cover, float) { Canvas::blend(cv.px(x, y), c8(0, 0, 0), 0.30f * cover); });
  quad(cv, body, karin, 0.22f);
  std::vector<P> in;
  for (const P& p : body) in.push_back({24 + (p.x - 24) * 0.93f, p.y * 0.92f});
  quad(cv, in, skin, 0.05f);
  quad(cv, smoothOutline(std::vector<P>{{-10, -96}, {62, -98}, {58, -74}, {-6, -74}}, 5), c8(58, 72, 104), 0.12f);  // (the forearm's cover)
  quad(cv, {{128, -14.5f}, {full_ + 6, -12.5f}, {full_ + 6, 12.5f}, {128, 14.5f}}, karin, 0.30f);
  quad(cv, {{full_ - 2, -13}, {full_ + 3, -13}, {full_ + 3, 13}, {full_ - 2, 13}}, ivory, 0.1f);
  quad(cv, smoothOutline(std::vector<P>{{full_ + 3, -11}, {full_ + 70, -13}, {full_ + 118, -20}, {full_ + 150, -40}, {full_ + 160, -28}, {full_ + 142, 2}, {full_ + 110, 13}, {full_ + 60, 12}, {full_ + 3, 11}}, 5), karin, 0.18f);
  for (int i = 0; i < 3; ++i) {
    const float x = full_ + 34 + 32.0f * float(i), s = i == 1 ? 1.0f : -1.0f;
    quad(cv, {{x - 3, s * 8}, {x + 3, s * 8}, {x + 8, s * 74}, {x - 8, s * 74}}, ivory, 0.25f);
  }
  quad(cv, {{-3.5f, -19}, {3.5f, -19}, {3.5f, 19}, {-3.5f, 19}}, c8(214, 196, 150), 0.1f);
  quad(cv, smoothOutline(std::vector<P>{{-96, -10}, {-62, -13}, {-62, 13}, {-96, 10}}, 3), c8(196, 44, 48), 0.15f);
}

void PluckTile::drawBody(Canvas& cv) const {
  if (body_ == kSitar) { drawSitar(cv); return; }
  if (body_ == kShamisen) { drawShamisen(cv); return; }
  const std::string& name = part_.shape.name;
  const Rgb ebony = c8(38, 32, 31), rosewood = c8(66, 43, 34), metal = c8(196, 198, 202), ivory = c8(232, 224, 204);
  std::vector<P> o;
  float joint = 0;  // (where the neck meets the body)
  Rgb mid{}, edge{};
  bool arched = false;
  if (body_ == kClassical || body_ == kDreadnought || body_ == kArchtop) {
    joint = fretX(body_ == kClassical ? 12 : 14);
    const float len = body_ == kClassical ? 490 : body_ == kArchtop ? 515 : 505;
    const float u = body_ == kClassical ? 140 : body_ == kArchtop ? 152 : 147, w = body_ == kClassical ? 118 : body_ == kArchtop ? 128 : 137;
    const float l = body_ == kClassical ? 185 : body_ == kArchtop ? 213 : 199;
    const P run[] = {{0, 0.26f * u}, {0.012f, 0.60f * u}, {0.055f, 0.86f * u}, {0.125f, 0.985f * u}, {0.19f, u}, {0.27f, 0.95f * u}, {0.385f, w},
                     {0.49f, 0.5f * (w + l) - 2}, {0.62f, 0.965f * l}, {0.715f, l}, {0.82f, 0.95f * l}, {0.915f, 0.76f * l}, {0.975f, 0.44f * l}, {1, 0}};
    const P cut[] = {{0.185f, 0.17f * u}, {0.165f, 0.36f * u}, {0.115f, 0.56f * u}, {0.075f, 0.74f * u}, {0.085f, 0.90f * u}, {0.135f, 0.985f * u}};
    std::vector<P> top, low;
    for (const P& p : run) top.push_back({joint - len * p.x, -p.y});
    if (body_ == kArchtop) {
      for (const P& p : cut) low.push_back({joint - len * p.x, p.y});
      for (size_t i = 4; i < 13; ++i) low.push_back({joint - len * run[i].x, run[i].y});
    } else
      for (size_t i = 0; i < 13; ++i) low.push_back({joint - len * run[i].x, run[i].y});
    o = top;
    o.insert(o.end(), low.rbegin(), low.rend());
    mid = body_ == kClassical ? c8(214, 158, 92) : body_ == kDreadnought ? c8(222, 178, 116) : c8(206, 132, 58);
    edge = body_ == kClassical ? c8(150, 92, 48) : body_ == kDreadnought ? c8(164, 112, 62) : c8(52, 24, 14);
    arched = true;
  } else if (body_ == kSolid || body_ == kSingleCut) {
    if (body_ == kSolid)
      o = {{228, -30}, {238, -66}, {272, -94}, {302, -114}, {294, -138}, {240, -156}, {180, -151}, {120, -138}, {50, -141}, {-30, -158}, {-100, -150},
           {-150, -110}, {-168, -40}, {-165, 40}, {-140, 110}, {-85, 155}, {-10, 165}, {60, 148}, {120, 133}, {180, 141}, {228, 148}, {262, 136}, {268, 112}, {240, 86}, {208, 62}, {202, 30}};
    else
      o = {{246, -30}, {258, -80}, {244, -124}, {200, -148}, {140, -141}, {80, -126}, {20, -135}, {-50, -160}, {-120, -152}, {-170, -98}, {-186, 0},
           {-170, 98}, {-120, 152}, {-50, 165}, {20, 146}, {80, 129}, {140, 135}, {195, 141}, {238, 126}, {252, 98}, {226, 70}, {202, 48}, {196, 28}};
    joint = 232;
    if (name == "overdriven-guitar") mid = c8(214, 142, 60), edge = c8(48, 22, 16);
    else if (name == "distortion-guitar") mid = c8(134, 34, 34), edge = c8(48, 12, 16);
    else if (name == "muted-guitar") mid = c8(110, 150, 158), edge = c8(66, 98, 108);
    else mid = c8(226, 214, 186), edge = c8(178, 162, 132);
    arched = name == "overdriven-guitar" || name == "distortion-guitar";
  } else if (body_ == kBassBody) {
    joint = fretX(16);
    const float j = joint - 343;
    o = {{330 + j, -32}, {346 + j, -74}, {388 + j, -104}, {424 + j, -125}, {417 + j, -149}, {360, -167}, {270, -164}, {180, -149}, {90, -151}, {0, -171},
         {-70, -164}, {-125, -120}, {-146, -40}, {-140, 50}, {-110, 125}, {-50, 170}, {40, 177}, {120, 159}, {200, 149}, {270, 163}, {325, 163}, {357, 144}, {354, 117}, {326, 91}, {301, 64}, {296, 32}};
    const bool slap = name.compare(0, 4, "slap") == 0;
    if (name == "fretless-bass") mid = c8(176, 104, 54), edge = c8(70, 34, 20), arched = true;
    else if (slap) mid = c8(216, 196, 158), edge = c8(160, 134, 96), arched = true;
    else if (name == "pick-bass") mid = c8(58, 62, 70), edge = c8(30, 32, 38);
    else mid = c8(204, 124, 52), edge = c8(44, 20, 14), arched = true;
  } else {
    constexpr int kN = 72;
    joint = 178;
    for (int i = 0; i < kN; ++i) o.push_back({35 + 146 * std::cos(2 * float(M_PI) * i / kN), 146 * std::sin(2 * float(M_PI) * i / kN)});
    mid = c8(150, 88, 46), edge = c8(92, 48, 28);
  }
  if (body_ != kBanjo) o = smoothOutline(o, body_ == kSolid || body_ == kSingleCut || body_ == kBassBody ? 5 : 7);
  std::vector<P> px;
  for (const P& p : o) px.push_back(place(p.x, p.y));
  std::vector<P> shade = px;
  for (P& p : shade) p.x += 7 * scale_, p.y += 11 * scale_;
  fillOutline(cv, shade, 24, [&](int x, int y, float cover, float) { Canvas::blend(cv.px(x, y), c8(0, 0, 0), 0.30f * cover); });
  const P c = place(20, 0);
  const bool acoustic = body_ == kClassical || body_ == kDreadnought;
  const float R = 230 * scale_, burst = (acoustic ? 60 : body_ == kArchtop ? 95 : 80) * scale_;
  const Rgb binding = acoustic ? c8(92, 52, 32) : c8(226, 212, 182);
  const bool bound = acoustic || body_ == kArchtop || body_ == kSingleCut;
  fillOutline(cv, px, 1.2f, [&](int x, int y, float cover, float d) {
    const float ex = (x - c.x) / R, ey = (y - c.y) / R, in = smooth(d / burst);
    float lit = 1.0f - 0.10f * ex - 0.17f * ey + 0.10f * std::exp(-7 * ((ex + 0.3f) * (ex + 0.3f) + (ey + 0.35f) * (ey + 0.35f))) - 0.22f * std::pow(1 - std::clamp(d / (12 * scale_), 0.0f, 1.0f), 2.0f);
    if (acoustic || body_ == kArchtop) { const float mm = (y - c.y) / scale_; lit *= 1 + 0.020f * std::sin(2.3f * mm + 0.7f * std::sin(0.21f * mm)) + 0.014f * std::sin(0.71f * mm); }
    Rgb q = arched ? mix(edge, mid, in) : mix(edge, mid, 0.35f + 0.65f * in);
    if (bound && d < 4.0f * scale_) q = mix(q, binding, std::clamp((4.0f * scale_ - d) / 1.2f, 0.0f, 1.0f));
    Canvas::blend(cv.px(x, y), scale(q, lit), cover);
  });
  auto round = [&](float x, float y, float r, Rgb top, Rgb low, float alpha = 1) { const P q = place(x, y); cv.disc(q.x, q.y, r * scale_, top, low, alpha); };
  const float fan = 0.5f * float(n_ - 1), span = fan * bridgeGap_;
  auto pickup = [&](float x, float wide, Rgb col, bool poles) {
    const float half = fan * lerp(bridgeGap_, nutGap_, x / full_) + 8;
    quad(cv, smoothOutline(std::vector<P>{{x - 0.5f * wide, -half}, {x + 0.5f * wide, -half}, {x + 0.5f * wide, half}, {x - 0.5f * wide, half}}, 1), col, 0.12f);
    if (poles)
      for (int s = 0; s < n_; ++s) round(x, stringY(s, x), 2.1f, metal, scale(metal, 0.6f));
  };
  if (acoustic) {
    const float hx = body_ == kClassical ? 175 : 162;
    round(hx, 0, body_ == kClassical ? 57 : 54, c8(120, 72, 42), c8(86, 48, 30), 0.85f);
    round(hx, 0, 52, c8(214, 176, 120), c8(196, 152, 98), 0.55f);
    round(hx, 0, 48.5f, c8(110, 62, 38), c8(80, 44, 28));
    round(hx, 0, 44, c8(20, 14, 12), c8(34, 22, 17));
    if (body_ == kDreadnought) quad(cv, smoothOutline(std::vector<P>{{190, 58}, {112, 44}, {82, 76}, {62, 118}, {104, 120}, {150, 92}, {188, 82}}, 7), c8(56, 30, 24), 0.12f, 0.92f);
    quad(cv, {{-16, -(span + 34)}, {13, -(span + 34)}, {13, span + 34}, {-16, span + 34}}, rosewood, 0.12f);
    quad(cv, {{-1.5f, -(span + 7)}, {1.5f, -(span + 7)}, {1.5f, span + 7}, {-1.5f, span + 7}}, ivory, 0);
  } else if (body_ == kArchtop) {
    Veil dark(cv);
    const P hole[] = {{52, 0}, {60, 3}, {61, 9}, {52, 13}, {34, 14}, {8, 16}, {-18, 19}, {-38, 22}, {-46, 28}, {-42, 35}, {-34, 35}};
    for (int side = -1; side <= 1; side += 2)
      for (int i = 0; i + 1 < 11; ++i) {
        auto at = [&](int q) { return place(10 + hole[q].x, float(side) * (72 + 0.9f * hole[q].y)); };
        const float r0 = scale_ * (1.6f + 3.2f * std::exp(-0.09f * float((i - 5) * (i - 5)))), r1 = scale_ * (1.6f + 3.2f * std::exp(-0.09f * float((i - 4) * (i - 4))));
        dark.segment(at(i), at(i + 1), std::max(r0, r1) + 1, [&](float d2, float a) { return std::clamp(lerp(r0, r1, a) - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
      }
    dark.apply([&](float* p, float m) { Canvas::blend(p, c8(16, 9, 8), 0.94f * m); });
    quad(cv, {{-228, -12}, {-108, -span - 3}, {-96, -span - 3}, {-96, span + 3}, {-108, span + 3}, {-228, 12}}, c8(188, 158, 92), 0.25f);  // (the tailpiece)
    quad(cv, {{-7, -span - 14}, {7, -span - 14}, {7, span + 14}, {-7, span + 14}}, ebony, 0.12f);
    pickup(fretX(21) - 26, 34, c8(196, 166, 98), true);
  } else if (body_ == kBanjo) {
    for (int i = 0; i < 24; ++i) {  // (the brackets round the rim)
      const float a = 2 * float(M_PI) * (i + 0.5f) / 24;
      round(35 + 144 * std::cos(a), 144 * std::sin(a), 4.2f, metal, scale(metal, 0.55f));
    }
    round(35, 0, 140, metal, scale(metal, 0.62f));
    round(35, 0, 134, c8(206, 196, 176), c8(176, 166, 146));
    quad(cv, {{-3, -span - 9}, {3, -span - 9}, {3, span + 9}, {-3, span + 9}}, c8(176, 120, 70), 0.1f);
    quad(cv, {{-104, -14}, {-66, -10}, {-66, 10}, {-104, 14}}, metal, 0.2f);
  } else {
    if (body_ == kBassBody) {
      const bool two = name.compare(0, 4, "slap") == 0 || name == "fretless-bass";
      if (two) pickup(62, 20, ebony, true), pickup(150, 20, ebony, true);
      else
        for (int half = 0; half < 2; ++half) {  // (the split one)
          const float x = half ? 118.0f : 142.0f, y = (half ? 0.25f : -0.25f) * float(n_) * 17.0f;
          quad(cv, {{x - 13, y - 26}, {x + 13, y - 26}, {x + 13, y + 26}, {x - 13, y + 26}}, ebony, 0.12f);
        }
    } else if (body_ == kSingleCut) pickup(44, 36, c8(32, 30, 32), true), pickup(148, 36, c8(32, 30, 32), true);
    else {
      quad(cv, smoothOutline(std::vector<P>{{216, -44}, {150, -52}, {60, -46}, {16, -36}, {14, 44}, {-14, 92}, {-60, 124}, {-34, 136}, {40, 112}, {120, 96}, {196, 84}, {214, 52}}, 6),
           name == "clean-guitar" ? c8(244, 240, 228) : name == "muted-guitar" ? c8(236, 234, 226) : c8(38, 34, 36), 0.05f, 0.95f);
      const Rgb cover = name == "overdriven-guitar" ? c8(226, 220, 202) : c8(60, 58, 60);
      pickup(42, 17, cover, true), pickup(100, 17, cover, true), pickup(160, 17, cover, true);
    }
    quad(cv, {{-30, -span - 9}, {8, -span - 9}, {8, span + 9}, {-30, span + 9}}, metal, 0.22f);
    for (int k = 0; k < 3; ++k) round(-48 - 34.0f * k * 0.8f, 98 + 12.0f * k * (body_ == kBassBody ? 0.6f : 0.4f), 9.5f, c8(70, 66, 66), c8(28, 26, 28));
  }
  // The neck: the board, its frets and dots, the nut, the head and its tuners.
  const float nut = full_, nutHalf = fan * nutGap_ + 4.0f;
  const float end = fretX(float(part_.shape.fretless ? 24 : std::max(part_.shape.frets + part_.shape.capo, 19))) - 5, endHalf = fan * lerp(bridgeGap_, nutGap_, end / full_) + 4.0f;
  const Rgb wood = body_ == kClassical ? c8(140, 86, 52) : body_ == kSolid || body_ == kBassBody ? c8(206, 164, 104) : c8(118, 66, 42);
  const Rgb head = body_ == kArchtop || body_ == kSingleCut || body_ == kBanjo ? c8(40, 33, 33) : wood;
  const bool inLine = body_ == kSolid || body_ == kBassBody;
  const float headLen = body_ == kBassBody ? 210 : inLine ? 172 : 165;
  if (inLine)
    quad(cv, smoothOutline(std::vector<P>{{nut, -nutHalf}, {nut + 18, -nutHalf - 14}, {nut + 0.55f * headLen, -nutHalf - 20}, {nut + headLen - 8, -nutHalf - 24}, {nut + headLen, -8},
                                          {nut + headLen - 22, 12}, {nut + 0.6f * headLen, 12}, {nut + 26, nutHalf + 1}, {nut, nutHalf}}, 5), head, 0.08f);
  else
    quad(cv, {{nut - 1, -nutHalf}, {nut + 22, -nutHalf - 8}, {nut + headLen, -nutHalf - 14}, {nut + headLen + 4, 0}, {nut + headLen, nutHalf + 14}, {nut + 22, nutHalf + 8}, {nut - 1, nutHalf}}, head, 0.08f);
  auto peg = [&](float x, float y, float side) {
    quad(cv, {{x - 2, y}, {x + 2, y}, {x + 2, y + side * 20}, {x - 2, y + side * 20}}, metal, 0.1f);
    quad(cv, smoothOutline(std::vector<P>{{x - 7, y + side * 17}, {x + 7, y + side * 17}, {x + 8, y + side * 29}, {x - 8, y + side * 29}}, 5), body_ == kClassical ? ivory : metal, 0.15f);
    round(x, y - side * 7, 3.6f, metal, scale(metal, 0.6f));
  };
  if (inLine)
    for (int s = 0; s < n_; ++s) peg(nut + 34 + float(s) * (headLen - 56) / float(n_ - 1), -nutHalf - 14 - 3.0f * s * 0.6f, -1);
  else {
    const int each = n_ == 5 ? 2 : 3;
    for (int s = 0; s < each; ++s) peg(nut + 38 + 44.0f * s, -nutHalf - 9, -1), peg(nut + 38 + 44.0f * s, nutHalf + 9, 1);
  }
  const Rgb board = body_ == kClassical || body_ == kArchtop || part_.shape.fretless ? ebony : body_ == kSolid && name != "overdriven-guitar" ? c8(196, 148, 90) : rosewood;
  quad(cv, {{end, -endHalf}, {nut, -nutHalf}, {nut, nutHalf}, {end, endHalf}}, board, 0.05f);
  const bool light = board.r > 150;
  if (!part_.shape.fretless)
    for (int f = 1; f <= part_.shape.frets + part_.shape.capo; ++f) {
      const float x = fretX(float(f)), half = fan * lerp(bridgeGap_, nutGap_, x / full_) + 3.6f;
      if (x < end) break;
      const P a = place(x, -half), b = place(x, half);
      Veil v(cv);
      const float r = std::max(0.6f, 0.9f * scale_);
      v.segment(a, b, r + 1, [&](float d2, float) { return std::clamp(r - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
      v.apply([&](float* p, float m) { Canvas::blend(p, light ? c8(128, 118, 104) : c8(178, 176, 170), 0.8f * m); });
    }
  if (body_ != kClassical)
    for (int f : {3, 5, 7, 9, 12, 15, 17, 19}) {
      const float x = 0.5f * (fretX(float(f)) + fretX(float(f - 1)));
      if (x < end + 6) break;
      const Rgb dot = light ? c8(46, 40, 38) : c8(214, 208, 192);
      if (f == 12) round(x, -0.62f * nutHalf, 2.6f, dot, dot, 0.85f), round(x, 0.62f * nutHalf, 2.6f, dot, dot, 0.85f);
      else round(x, 0, 2.6f, dot, dot, 0.85f);
    }
  if (body_ == kBanjo) peg(fretX(5) + 9, stringY(0, fretX(5)) - 3, -1);
  quad(cv, {{nut - 1, -nutHalf}, {nut + 3, -nutHalf}, {nut + 3, nutHalf}, {nut - 1, nutHalf}}, ivory, 0);
}

void PluckTile::drawStrings(Canvas& cv, const PluckFrame& f) const {
  const float capo = float(part_.shape.capo);
  for (int s = 0; s < n_; ++s) {
    const float start = startOf(s);
    const bool pale = body_ == kBanjo || body_ == kShamisen;
    const float stop = std::min(start, body_ == kSitar && s < 2 ? start : full_ * std::exp2(-(capo + std::max(0.0f, f.fret[s]) + (body_ == kBanjo && s == 0 ? 5.0f : 0.0f)) / 12));
    const bool fretted = f.down[s] && f.fret[s] > 0.3f;
    const float aside = fretted ? push(s, f.bend[s]) : 0;
    const float swing = std::pow(std::clamp(f.swing[s] / swingPeak_, 0.0f, 1.3f), 0.6f);
    const float heavy = body_ == kBassBody ? 1.25f - 0.17f * s : body_ == kBanjo ? (s == 1 ? 0.6f : 0.4f) : body_ == kSitar ? (s == 2 || s == 3 ? 0.8f : 0.5f) : body_ == kShamisen ? 0.95f - 0.2f * s : 0.72f - 0.085f * s;
    const float thin = std::max(0.62f, heavy * scale_), wide = 0.42f * bridgeGap_ * swing * scale_;
    const Rgb metal = body_ == kClassical && s > 2 ? c8(236, 226, 206) : body_ == kBanjo ? c8(250, 248, 242) : body_ == kShamisen ? c8(250, 236, 196) : c8(218, 212, 200);
    const P saddle = place(0, stringY(s, 0)), end = place(stop, stringY(s, stop) + aside), nut = place(start, stringY(s, start));
    Veil line(cv);
    auto even = [&](float d2, float) { return std::clamp(thin - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); };
    if (pale) {  // (their shadows on the pale head)
      Veil under(cv);
      under.segment(P{saddle.x, saddle.y + 2.2f * scale_}, P{place(178, 0).x, lerp(saddle.y, end.y, std::min(1.0f, 178 / stop)) + 2.2f * scale_}, thin + 2, [&](float d2, float) { return std::clamp((thin + 0.6f - std::sqrt(d2)) / 1.4f + 0.5f, 0.0f, 1.0f); });
      under.apply([&](float* p, float m) { Canvas::blend(p, c8(58, 44, 34), 0.75f * m); });
    }
    line.segment(saddle, end, thin + 1, even);
    line.segment(end, nut, thin + 1, even);
    line.apply([&](float* p, float m) { Canvas::blend(p, metal, 0.85f * m); });
    if (wide > 0.3f) {
      Veil v(cv);
      constexpr int kN = 20;
      for (int i = 0; i < kN; ++i) {
        const float u0 = float(i) / kN, u1 = float(i + 1) / kN, r0 = thin + wide * std::sin(float(M_PI) * u0), r1 = thin + wide * std::sin(float(M_PI) * u1);
        v.segment(P{lerp(saddle.x, end.x, u0), lerp(saddle.y, end.y, u0)}, P{lerp(saddle.x, end.x, u1), lerp(saddle.y, end.y, u1)}, std::max(r0, r1) + 1,
                  [&](float d2, float a) { return std::clamp(lerp(r0, r1, a) - std::sqrt(d2) + 0.5f, 0.0f, 1.0f); });
      }
      const float a = 0.60f * std::min(1.0f, 1.5f * swing);
      v.apply([&](float* p, float m) { Canvas::blend(p, pale ? c8(255, 196, 92) : c8(255, 214, 140), a * m); });
    }
  }
}

void PluckTile::drawCapo(Canvas& cv) const {
  if (part_.shape.capo <= 0) return;
  const float f = float(part_.shape.capo), x = fretX(f), wide = std::min(9.0f, 0.5f * (fretX(f - 1) - x)), at = x + 2 + 0.5f * wide;
  const float half = 0.5f * float(n_ - 1) * lerp(bridgeGap_, nutGap_, at / full_) + 7;
  quad(cv, {{at - 0.5f * wide + 2, -half + 4}, {at + 0.5f * wide + 4, -half + 4}, {at + 0.5f * wide + 4, half + 14}, {at - 0.5f * wide + 2, half + 14}}, c8(0, 0, 0), 0, 0.35f);
  quad(cv, smoothOutline(std::vector<P>{{at - 0.5f * wide, -half}, {at + 0.5f * wide, -half}, {at + 0.5f * wide, half + 8}, {at - 0.5f * wide, half + 8}}, 3), c8(64, 68, 76), 0.42f);
  const P k = place(at, half + 11);
  cv.disc(k.x, k.y, 6.5f * scale_, c8(206, 208, 214), c8(120, 124, 132), 1);
}

void PluckTile::drawFinger(Canvas& cv, P tip, P tip1, P base, float r, float alpha, float light) const {
  if (alpha <= 0.01f) return;
  Veil shade(cv), v(cv);
  const float R = r * scale_;
  const P off{3.0f * scale_, 4.0f * scale_};
  // (the finger's own length fades towards the hand that is not drawn)
  auto lay = [&](P d, float soft) {
    v.segment(P{tip1.x + d.x, tip1.y + d.y}, P{base.x + d.x, base.y + d.y}, R + soft + 1, [&](float d2, float u) {
      return std::clamp((R * (1 + 0.12f * u) - std::sqrt(d2)) / soft + 0.5f, 0.0f, 1.0f) * (1 - smooth(1.05f * u));
    });
    v.segment(P{tip.x + d.x, tip.y + d.y}, P{tip1.x + d.x, tip1.y + d.y}, R + soft + 1, [&](float d2, float) { return std::clamp((R - std::sqrt(d2)) / soft + 0.5f, 0.0f, 1.0f); });
  };
  lay(off, 5);
  v.apply([&](float* p, float m) { Canvas::blend(p, c8(0, 0, 0), 0.32f * alpha * m); });
  lay(P{0, 0}, 1.1f);
  const Rgb c = body_ == kBanjo || body_ == kShamisen ? mix(c8(132, 100, 80), c8(238, 134, 58), light * light) : mix(kSkinDeep, kSkin, 0.45f + 0.55f * light);  // (against the banjo's pale head)
  v.apply([&](float* p, float m) { Canvas::blend(p, c, 0.94f * alpha * m); });
  cv.disc(tip.x, tip.y, 0.62f * R, mix(c, c8(255, 250, 240), 0.55f), c, 0.8f * alpha * (0.4f + 0.6f * light));  // (the nail)
}

void PluckTile::drawLeft(Canvas& cv, const Fingers& h) const {
  if (part_.shape.bar) {  // (the bottleneck: a glass tube across the strings, where the first held string ends)
    const Finger* q = nullptr;
    for (const Finger& f : h)
      if (!q || f.press > q->press) q = &f;
    const float half = 0.5f * float(n_ - 1) * nutGap_ + 12;
    quad(cv, smoothOutline(std::vector<P>{{q->x - 9, -half}, {q->x + 9, -half}, {q->x + 9, half + 8}, {q->x - 9, half + 8}}, 4), c8(196, 216, 222), 0.5f, 0.30f + 0.35f * q->press);
    return;
  }
  for (int k = 3; k >= 0; --k) {
    const Finger& q = h[size_t(k)];
    const float under = stringY(n_ - 1, q.x) + 58;  // (from under the neck)
    drawFinger(cv, place(q.x, q.y), place(q.x, std::max(q.y, q.y1)), place(q.x + 5.0f - 3.5f * float(k), std::max(under, q.y1 + 44)), body_ == kBassBody ? 6.6f : 5.4f, lerp(0.42f, 1.0f, q.press), q.press);
  }
}

void PluckTile::drawRight(Canvas& cv, double t) const {
  // The strums' and the strokes' trails: light left where the hand has passed, gone in ~0.3 s.
  const auto from = std::lower_bound(strokes_.begin(), strokes_.end(), t - 0.6, [](const Stroke& s, double v) { return s.t0 < v; });
  for (auto it = from; it != strokes_.end() && it->t0 - 0.05 <= t; ++it) {
    if (it->group == kGroupFingers || std::fabs(it->y1 - it->y0) < 20) continue;
    const float head = smooth(float(t - it->t0 + 0.045f) / (it->t1 - it->t0 + 0.09f)), gone = std::exp(-std::max(0.0f, float(t) - it->t1) / 0.22f);
    if (gone < 0.02f) continue;
    const float yh = lerp(it->y0, it->y1, head);
    const P a = place(pluckAt_, it->y0), b = place(pluckAt_, yh);
    const float r = 19 * scale_;
    Veil v(cv);
    v.segment(a, b, r + 1, [&](float d2, float u) { const float q = std::sqrt(d2) / (r * (0.25f + 0.75f * u) + 0.1f); return q < 1 ? (1 - q * q) * u : 0.0f; });
    const Rgb c = it->kind == PluckTouch::kDead ? c8(170, 184, 196) : c8(255, 214, 140);
    v.apply([&](float* p, float m) { Canvas::blend(p, c, 0.72f * gone * m); });
    // (its way: an arrow's head)
    const float w = float(it->way), tipY = yh + w * 5;
    const float s = gone * smooth(3 * head);
    quad(cv, {{pluckAt_, tipY + w * 17}, {pluckAt_ - 17, tipY - w * 3}, {pluckAt_, tipY + w * 4}, {pluckAt_ + 17, tipY - w * 3}}, c, 0, 0.92f * s);
  }
  auto flash = [&](float hit) { return std::exp(-std::max(0.0f, float(t) - hit) / 0.13f); };
  if (const float a = shown(kGroupStrum, t); a > 0.01f) {  // (the bare hand: three fingers together)
    const float y = actorY(hand_, t, stringY(0, pluckAt_) - 34);
    for (int k = 2; k >= 0; --k) {
      const P tip = place(pluckAt_ - 13 + 13.0f * k, y - 3.0f * std::fabs(float(k) - 1)), base = place(pluckAt_ - 52 + 11.0f * k, y - 66);
      drawFinger(cv, tip, tip, base, 6.2f, a, 0.8f);
    }
  }
  if (const float a = shown(kGroupPick, t); a > 0.01f) {
    const float y = actorY(pick_, t, stringY(0, pluckAt_) - 14);
    if (body_ == kShamisen) {  // (the bachi, broad as a hand)
      drawFinger(cv, place(pluckAt_ - 62, y - 66), place(pluckAt_ - 62, y - 66), place(pluckAt_ - 128, y - 128), 13, 0.95f * a, 0.5f);
      quad(cv, {{pluckAt_ + 10, y + 3}, {pluckAt_ - 50, y - 62}, {pluckAt_ - 88, y - 102}, {pluckAt_ - 97, y - 92}, {pluckAt_ - 62, y - 50}, {pluckAt_ - 34, y + 34}}, c8(250, 244, 226), 0.25f, a);
      drawFinger(cv, place(pluckAt_ - 66, y - 60), place(pluckAt_ - 66, y - 60), place(pluckAt_ - 128, y - 104), 10, a, 0.9f);
      return;
    }
    drawFinger(cv, place(pluckAt_ - 12, y - 13), place(pluckAt_ - 12, y - 13), place(pluckAt_ - 62, y - 62), 7.2f, 0.9f * a, 0.5f);
    quad(cv, smoothOutline(std::vector<P>{{pluckAt_, y + 4}, {pluckAt_ - 9, y - 9}, {pluckAt_ - 7, y - 17}, {pluckAt_ + 7, y - 17}, {pluckAt_ + 9, y - 9}}, 5), c8(228, 122, 74), 0.25f, a);
    drawFinger(cv, place(pluckAt_ - 2, y - 17), place(pluckAt_ - 2, y - 17), place(pluckAt_ - 50, y - 72), 6.6f, a, 0.9f);
  }
  if (const float a = shown(kGroupFingers, t); a > 0.01f) {
    const int most = body_ == kBanjo || body_ == kBassBody ? 2 : 3, highest = n_ - 1;
    for (int k = finger_[4].empty() ? most : 4; k >= 0; --k) {
      // (at rest: the thumb over the low strings, the others each over its own)
      const int home = k == 0 ? (n_ == 6 ? 1 : 0) : std::clamp(highest - most + k, 0, highest);
      const float ax = pluckAt_ + (k == 0 ? 26.0f : 6.0f - 13.0f * float(k)), rest = stringY(home, pluckAt_) + (k == 0 ? -5.0f : 5.0f);
      const float y = actorY(finger_[size_t(k)], t, rest);
      const std::vector<float>& H = hits_[size_t(k)];
      const auto it = std::upper_bound(H.begin(), H.end(), float(t));
      const float lit = it == H.begin() ? 0 : flash(*(it - 1));
      const P tip = place(ax, y), base = k == 0 ? place(ax - 58, y - 46) : place(ax - 44, y - 74);
      if (lit > 0.03f) cv.halo(tip.x, tip.y, 24 * scale_, 24 * scale_, c8(255, 206, 128), 0.75f * lit * a);
      drawFinger(cv, tip, tip, base, k == 0 ? 7.4f : 5.8f, a * lerp(0.72f, 1.0f, lit), 0.25f + 0.75f * lit);
    }
  }
}

void PluckTile::draw(Canvas& cv, double t) const {
  const std::vector<PluckFrame>& F = part_.frames;
  if (F.empty()) return;
  size_t i = size_t(std::lower_bound(F.begin(), F.end(), t, [](const PluckFrame& f, double v) { return f.t < v; }) - F.begin());
  i = std::min(i, F.size() - 1);
  if (moves_) held() = mapOf(F[i].pose), drawSprite(cv, held());
  drawStrings(cv, F[i]);
  drawCapo(cv);
  drawLeft(cv, left_[i]);
  drawRight(cv, t);
  held() = Map{};
}

}  // namespace pajupilli
