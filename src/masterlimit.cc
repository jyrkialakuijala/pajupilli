#include "masterlimit.h"

#include <algorithm>
#include <cmath>
#include <deque>

#include "knob.h"

namespace pajupilli {

MasterLimitReport masterLimit(std::vector<float>& all, int rate, const std::vector<std::pair<size_t, size_t>>& blown) {
  MasterLimitReport rep;
  const size_t frames = all.size() / 2;
  const float kCeil = 0.98f;
  std::vector<float> a(frames);
  for (size_t n = 0; n < frames; ++n) {
    if (!std::isfinite(all[2 * n])) all[2 * n] = 0;
    if (!std::isfinite(all[2 * n + 1])) all[2 * n + 1] = 0;
    a[n] = std::max(std::fabs(all[2 * n]), std::fabs(all[2 * n + 1]));
  }
  for (float v : a) rep.peak = std::max(rep.peak, double(v));
  if (rep.peak <= kCeil) return rep;
  static const bool kOn = knob("PJ_LIMIT", 1) != 0;
  if (!kOn) {
    rep.limiter = false;
    const float g = kCeil / float(rep.peak);
    rep.gainDb = 20 * std::log10(double(g));
    for (float& v : all) v *= g;
    return rep;
  }
  // The song's gain, from its loud passages.
  static const double kDb = std::max(0.0, knob("PJ_LIMIT_DB", 2));
  static const double kShare = std::clamp(knob("PJ_LIMIT_SHARE", 0.05), 0.0, 50.0) / 100;
  const size_t blk = std::max<size_t>(1, size_t(rate / 100));
  std::vector<float> bp;
  for (size_t s = 0; s < frames; s += blk) {
    const size_t e = std::min(frames, s + blk);
    if (std::any_of(blown.begin(), blown.end(), [&](const std::pair<size_t, size_t>& b) { return b.first < e && s < b.second; })) continue;
    bp.push_back(*std::max_element(a.begin() + s, a.begin() + e));
  }
  if (bp.empty()) bp.push_back(kCeil);
  std::sort(bp.begin(), bp.end(), std::greater<float>());
  static const double kBusy = std::clamp(knob("PJ_LIMIT_BUSY", 0.1), 0.0, 50.0) / 100;
  const size_t out = std::min(bp.size() - 1, std::max<size_t>(3, size_t(kShare * bp.size())));
  const size_t busy = std::min(bp.size() - 1, std::max(out, size_t(kBusy * bp.size())));
  // (the loudest block that is not an outlier may be bent by PJ_LIMIT_DB; past the loudest
  // PJ_LIMIT_BUSY % of them none at all: a sustained loud passage turns the song down, it is not squeezed)
  const double G = std::min({1.0, std::max(kCeil / rep.peak, kCeil * std::pow(10.0, kDb / 20) / bp[out]),
                             std::max(kCeil / rep.peak, double(kCeil) / bp[busy])});
  rep.gainDb = 20 * std::log10(G);
  // The limiter: each sample's gain at most what keeps it under the ceiling; the smallest of
  // these over the look-ahead, let back up by the release, then averaged over the look-ahead,
  // so the level bends smoothly into a peak and every sample of it stays under the ceiling.
  static const size_t kLook = std::max<size_t>(1, size_t(knob("PJ_LIMIT_LOOK", 2) * 1e-3 * rate));
  static const double kRel = 1 - std::exp(-1 / (std::max(1.0, knob("PJ_LIMIT_RELEASE", 60)) * 1e-3 * rate));
  std::vector<float> m(frames);
  std::deque<size_t> q;  // (indices of increasing need over the window ahead: a sliding minimum)
  auto need = [&](size_t n) { return std::min(1.0f, kCeil / std::max(1e-30f, float(G) * a[n])); };
  for (size_t n = frames; n-- > 0;) {
    const float r = need(n);
    while (!q.empty() && need(q.back()) >= r) q.pop_back();
    q.push_back(n);
    while (q.front() >= n + kLook) q.pop_front();
    m[n] = need(q.front());
  }
  double held = 1, sum = 0;
  std::vector<double> win(kLook, 1.0);
  sum = double(kLook);
  size_t limited = 0;
  for (size_t n = 0; n < frames; ++n) {
    held = std::min(double(m[n]), held + (1 - held) * kRel);
    sum += held - win[n % kLook];
    win[n % kLook] = held;
    const double g = std::min(sum / double(kLook), double(need(n)));  // (the min: rounding in the running sum)
    if (g < 0.98855) ++limited;  // (0.1 dB)
    const double db = 20 * std::log10(std::max(g, 1e-30));
    if (db < rep.deepestDb) { rep.deepestDb = db; rep.deepestT = double(n) / rate; }
    all[2 * n] = float(G * g * all[2 * n]);
    all[2 * n + 1] = float(G * g * all[2 * n + 1]);
  }
  rep.limitedMs = 1e3 * double(limited) / rate;
  return rep;
}

}  // namespace pajupilli
