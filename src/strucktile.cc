#include "strucktile.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "tilepaint.h"

namespace pajupilli {

using namespace video;

namespace {
bool isBars(const std::string& n) { return n.compare(0, 10, "vibraphone") == 0 || n == "marimba" || n == "xylophone" || n == "glockenspiel"; }
}  // namespace

bool struckTileFits(const std::string& n) { return isBars(n) || n == "tubular-bells" || n == "timpani" || n == "harp"; }

float struckTileAspect(const std::string& n) { return n == "harp" ? 0.72f : n == "tubular-bells" ? 0.95f : n == "timpani" ? 1.6f : 1.55f; }

std::unique_ptr<StruckTile> makeStruckTile(StruckPart part, float x, float y, float w, float h) {
  const std::string n = part.shape.name;
  if (n == "timpani") return makeTimpaniTile(std::move(part), x, y, w, h);
  if (n == "harp") return makeHarpTile(std::move(part), x, y, w, h);
  return makeBarsTile(std::move(part), x, y, w, h);
}

StruckTile::StruckTile(StruckPart part) : part_(std::move(part)) {
  std::vector<float> all;
  for (const StruckFrame& f : part_.frames)
    for (float r : f.ring)
      if (r > 1e-12f) all.push_back(r);
  if (all.empty()) return;
  const auto at = all.begin() + long((all.size() - 1) * 98 / 100);
  std::nth_element(all.begin(), at, all.end());
  peak_ = std::max(1e-12f, *at);
}

void StruckTile::fit(float x, float y, float w, float h, float left, float top, float right, float bottom) {
  scale_ = std::min(w / (right - left), h / (bottom - top));
  ox_ = x + 0.5f * w - 0.5f * scale_ * (left + right), oy_ = y + 0.5f * h - 0.5f * scale_ * (top + bottom);
}

size_t StruckTile::frameAt(double t) const {
  const auto& F = part_.frames;
  const size_t i = size_t(std::lower_bound(F.begin(), F.end(), t, [](const StruckFrame& f, double v) { return f.t < v; }) - F.begin());
  return std::min(i, F.size() - 1);
}

float StruckTile::ringOf(const StruckFrame& f, int piece) const {
  return size_t(piece) < f.ring.size() ? std::pow(std::clamp(f.ring[size_t(piece)] / peak_, 0.0f, 1.3f), 0.6f) : 0.0f;
}

void StruckTile::quad(Canvas& cv, std::vector<P> o, Rgb c, float gloss, float alpha) const {
  float x0 = 1e9f, x1 = -1e9f;
  for (P& p : o) p = place(p.x, p.y), x0 = std::min(x0, p.x), x1 = std::max(x1, p.x);
  fillOutline(cv, o, 1.2f, [&](int x, int y, float cover, float) {
    const float a = 2 * (float(x) + 0.5f - x0) / std::max(1.0f, x1 - x0) - 1;
    Canvas::blend(cv.px(x, y), mix(scale(c, 1.10f - 0.30f * std::max(0.0f, a)), c8(255, 246, 230), gloss * std::exp(-12 * (a + 0.35f) * (a + 0.35f))), alpha * cover);
  });
}

void MalletWays::plan(std::vector<Stroke> s, float reach, int most) {
  std::stable_sort(s.begin(), s.end(), [](const Stroke& a, const Stroke& b) { return a.t < b.t; });
  // (what falls together: within 35 ms of its first)
  std::vector<std::vector<Stroke>> chords;
  size_t widest = 1;
  for (const Stroke& q : s) {
    if (chords.empty() || q.t - chords.back()[0].t > 0.035) chords.emplace_back();
    chords.back().push_back(q);
    widest = std::max(widest, chords.back().size());
  }
  const int n = most >= 4 && widest > 2 ? 4 : 2;
  way_.assign(size_t(n), {});
  float at[4];
  double last[4] = {-9, -9, -9, -9};
  bool begun = false;
  for (auto& c : chords) {
    std::stable_sort(c.begin(), c.end(), [](const Stroke& a, const Stroke& b) { return a.x < b.x; });
    if (int(c.size()) > n) {  // (more than there are mallets: the outer ones)
      std::vector<Stroke> keep(c.begin(), c.begin() + n / 2);
      keep.insert(keep.end(), c.end() - n / 2, c.end());
      c = keep;
    }
    if (!begun)
      for (int k = 0; k < n; ++k) at[k] = c[0].x + (float(k) - 0.5f * float(n - 1)) * 0.5f * reach;
    begun = true;
    // (every way of giving them out from left to right, the hands not crossing: the least effort)
    int best = 0;
    float least = 1e30f;
    for (int set = 1; set < 1 << n; ++set) {
      if (__builtin_popcount(unsigned(set)) != int(c.size())) continue;
      float cost = 0;
      size_t j = 0;
      for (int k = 0; k < n; ++k) {
        if (!(set >> k & 1)) {
          for (const Stroke& q : c) {  // (one waiting on the wrong side of a stroke is in its way)
            const int by = __builtin_popcount(unsigned(set & ((1 << k) - 1)));
            const bool left = by <= int(&q - c.data());
            cost += 0.5f * std::max(0.0f, left ? at[k] - q.x : q.x - at[k]);
          }
          continue;
        }
        const Stroke& q = c[j++];
        const float since = float(q.t - last[k]);
        cost += std::fabs(q.x - at[k]) + 1.6f * reach * std::exp(-since / 0.16f);
        if (q.hand >= 0 && q.hand != (k >= n / 2)) cost += 4 * reach;
      }
      if (cost < least) least = cost, best = set;
    }
    size_t j = 0;
    for (int k = 0; k < n; ++k)
      if (best >> k & 1) at[k] = c[j].x, last[k] = c[j].t, way_[size_t(k)].push_back(c[j]), ++j;
  }
}

MalletWays::Pose MalletWays::at(int mallet, double t) const {
  const std::vector<Stroke>& w = way_[size_t(mallet)];
  if (w.empty()) return {0, 0, -1, 0};
  const size_t i = size_t(std::upper_bound(w.begin(), w.end(), t, [](double v, const Stroke& s) { return v < s.t; }) - w.begin());
  if (i == 0) return {w[0].x, w[0].y, ease(float(w[0].t - t) / 0.09f), 0};
  const Stroke& a = w[i - 1];
  const float since = float(t - a.t), hit = std::exp(-since / 0.12f);
  if (i == w.size()) return {a.x, a.y, ease(since / 0.09f), hit};
  const Stroke& b = w[i];
  const float span = float(b.t - a.t), go = std::min(span, 0.7f);
  // (it stays a moment, then is there a little before its stroke)
  const float u = ease((float(t - b.t) + go) / std::max(0.02f, 0.88f * go));
  const float high = std::min(1.0f, span / 0.14f);
  return {lerp(a.x, b.x, u), lerp(a.y, b.y, u), high * std::min(ease(since / 0.09f), ease(float(b.t - t) / 0.09f)), hit};
}

}  // namespace pajupilli
