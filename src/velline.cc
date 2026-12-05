#include "velline.h"

#include <algorithm>
#include <cmath>
#include <map>

namespace pajupilli {

std::vector<VelReading> readVelocities(const std::vector<VelNote>& part, int tpq) {
  constexpr int kDead = 6;  // (velocity steps: under this a difference is the line's own)
  std::vector<VelReading> out(part.size());
  // The moments: notes struck together, the loudest key reading for all.
  struct Moment {
    long tick, off;
    int vel;
    size_t first, last;  // notes [first, last)
    float line = 0, lineEnd = 0;
  };
  std::vector<Moment> m;
  for (size_t i = 0; i < part.size(); ++i) {
    if (!m.empty() && part[i].tick - m.back().tick < tpq / 16 + 1) {
      m.back().vel = std::max(m.back().vel, part[i].vel);
      m.back().off = std::max(m.back().off, part[i].tickOff);
      m.back().last = i + 1;
    } else {
      m.push_back({part[i].tick, part[i].tickOff, part[i].vel, i, i + 1});
    }
  }
  for (size_t a = 0; a < m.size();) {
    size_t b = a + 1;  // the phrase [a, b)
    while (b < m.size() && m[b].tick - m[b - 1].off < tpq) ++b;
    const int n = int(b - a);
    auto v = [&](int k) { return m[a + std::clamp(k, 0, n - 1)].vel; };
    for (int k = 0; k < n; ++k) {
      // (at the phrase's ends the line is continued from inside: a ramp's first and last notes
      // are on it, a loud first note over a level line is an accent)
      const int pre = k > 0 ? v(k - 1) : n >= 3 ? 2 * v(1) - v(2) : v(k);
      const int post = k + 1 < n ? v(k + 1) : n >= 3 ? 2 * v(n - 2) - v(n - 3) : v(k);
      int three[3] = {pre, v(k), k == 0 ? v(1) : k + 1 == n ? v(n - 2) : post};
      if (k == 0) three[0] = pre;
      if (k + 1 == n && n > 1) three[2] = post, three[0] = v(n - 2);
      std::sort(three, three + 3);
      float line = float(n <= 2 ? v(k) : three[1]);
      if (std::abs(v(k) - line) < kDead) line = float(v(k));
      m[a + k].line = m[a + k].lineEnd = line;
    }
    for (int k = 0; k + 1 < n; ++k) {  // the glides: inside a run of three or more one way
      const float d = m[a + k + 1].line - m[a + k].line;
      if (std::abs(d) < kDead) continue;
      const bool before = k > 0 && (m[a + k].line - m[a + k - 1].line) * d > 0 && std::abs(m[a + k].line - m[a + k - 1].line) >= kDead;
      const bool after = k + 2 < n && (m[a + k + 2].line - m[a + k + 1].line) * d > 0 && std::abs(m[a + k + 2].line - m[a + k + 1].line) >= kDead;
      const bool bound = m[a + k + 1].tick - m[a + k].off < tpq / 4 + 1;
      if ((before || after) && bound) m[a + k].lineEnd = m[a + k + 1].line;
    }
    a = b;
  }
  for (const Moment& mo : m)
    for (size_t i = mo.first; i < mo.last; ++i) {
      // (a chord's softer keys keep their balance under its loudest: the same line, their own shortfall)
      out[i] = {mo.line, mo.lineEnd, float(mo.vel) - mo.line + (float(part[i].vel) - float(mo.vel))};
    }
  return out;
}

const char* velKindName(VelInfo::Kind k) {
  static const char* const n[] = {"constant", "terraced", "metric", "jitter", "performed", "unrelated"};
  return n[k];
}

namespace {
double corr(const std::vector<double>& a, const std::vector<double>& b) {
  const size_t n = a.size();
  if (n < 3) return 0;
  double ma = 0, mb = 0;
  for (size_t i = 0; i < n; ++i) ma += a[i], mb += b[i];
  ma /= n, mb /= n;
  double sab = 0, saa = 0, sbb = 0;
  for (size_t i = 0; i < n; ++i) sab += (a[i] - ma) * (b[i] - mb), saa += (a[i] - ma) * (a[i] - ma), sbb += (b[i] - mb) * (b[i] - mb);
  return saa > 1e-12 && sbb > 1e-12 ? sab / std::sqrt(saa * sbb) : 0;
}
double var(const std::vector<double>& a) {
  if (a.empty()) return 0;
  double m = 0, s = 0;
  for (double x : a) m += x;
  m /= a.size();
  for (double x : a) s += (x - m) * (x - m);
  return s / a.size();
}
}  // namespace

VelInfo judgeVelocities(const std::vector<VelNote>& part, int tpq, long barTicks, const std::vector<int>& keys) {
  VelInfo r;
  // The moments (a chord's loudest key), as readVelocities.
  struct M { long tick, off; int vel, key; };
  std::vector<M> m;
  for (size_t i = 0; i < part.size(); ++i) {
    const int key = i < keys.size() ? keys[i] : 60;
    if (!m.empty() && part[i].tick - m.back().tick < tpq / 16 + 1) {
      if (part[i].vel > m.back().vel) m.back().vel = part[i].vel;
      m.back().key = std::max(m.back().key, key);
      m.back().off = std::max(m.back().off, part[i].tickOff);
      continue;
    }
    m.push_back({part[i].tick, part[i].tickOff, part[i].vel, key});
  }
  const size_t n = m.size();
  if (n < 8) return r;
  std::vector<double> db(n), key(n), len(n);
  for (size_t i = 0; i < n; ++i) {
    db[i] = 33.3 * std::log10(std::max(1, m[i].vel));
    key[i] = m[i].key;
    len[i] = std::log2(std::max(1.0, double(m[i].off - m[i].tick)) / tpq);
  }
  const double v = var(db);
  r.spreadDb = float(std::sqrt(v));
  int same = 0;
  for (size_t i = 1; i < n; ++i) same += m[i].vel == m[i - 1].vel;
  r.same = float(same) / float(n - 1);
  // (how many values it has, and the commonest one's share: a notation program's level with a few written
  // accents over it repeats seldom note to note (each accent breaks two pairs) but has few values)
  int distinct = 0, most = 0;
  {
    int cnt[128] = {};
    for (size_t i = 0; i < n; ++i) cnt[std::clamp(m[i].vel, 0, 127)]++;
    for (int c : cnt) distinct += c > 0, most = std::max(most, c);
  }
  const double modeShare = double(most) / double(n);
  if (r.spreadDb < 0.8) return r;  // (constant)
  // The slow contour: the median of five, within a phrase (a rest of a beat ends one).
  std::vector<double> slow(n), rest(n);
  for (size_t i = 0; i < n; ++i) {
    std::vector<double> w;
    for (long k = long(i); k >= 0 && long(i) - k <= 2; --k) {
      w.push_back(db[k]);
      if (k > 0 && m[k].tick - m[k - 1].off >= tpq) break;
    }
    for (size_t k = i + 1; k < n && k - i <= 2; ++k) {
      if (m[k].tick - m[k - 1].off >= tpq) break;
      w.push_back(db[k]);
    }
    std::nth_element(w.begin(), w.begin() + w.size() / 2, w.end());
    slow[i] = w[w.size() / 2];
    rest[i] = db[i] - slow[i];
  }
  r.slow = float(std::clamp(var(slow) / v, 0.0, 1.0));
  // The bar's pattern: the mean at each sixteenth of the bar (places with three notes or more).
  const long bar = barTicks > 0 ? barTicks : 4L * tpq, q = std::max(1, tpq / 4);
  std::map<long, std::pair<double, int>> at;
  for (size_t i = 0; i < n; ++i) { auto& a = at[(m[i].tick % bar + q / 2) / q]; a.first += db[i]; ++a.second; }
  double mean = 0;
  for (double x : db) mean += x;
  mean /= n;
  double expl = 0;
  std::vector<double> unmetric(n);
  for (size_t i = 0; i < n; ++i) {
    const auto& a = at[(m[i].tick % bar + q / 2) / q];
    const double mu = a.second >= 3 ? a.first / a.second : mean;
    expl += (mu - mean) * (mu - mean);
    unmetric[i] = db[i] - mu;
  }
  r.metric = float(std::clamp(expl / n / v, 0.0, 1.0));
  {
    std::vector<double> a(unmetric.begin(), unmetric.end() - 1), b(unmetric.begin() + 1, unmetric.end());
    r.lag1 = float(corr(a, b));
  }
  r.pitch = float(corr(db, key));
  r.length = float(corr(db, len));
  {
    double s = 0;
    int k = 0;
    for (size_t i = 0; i + 1 < n; ++i)
      if (m[i + 1].tick - m[i].off >= tpq && i > 0) s += db[i] - slow[i - 1], ++k;
    r.ends = k ? float(s / k) : 0.0f;
  }
  // What it is. (Each relation against chance: over n notes a correlation of noise is within ~2.5 / sqrt(n).)
  const double chance = 2.5 / std::sqrt(double(n));
  const double follows = std::max(0.0, double(r.pitch) - chance) + std::max(0.0, double(r.length) - chance) +
                         std::max(0.0, (-double(r.ends) - 1.5) / 4);  // (the line's height, the long notes, the phrase ends tapered)
  const bool joined = r.lag1 > chance;  // (each note near the last: a line, not a draw)
  if (r.same >= 0.75 || (r.same >= 0.5 && r.lag1 >= 0.6 && r.slow >= 0.9)) {  // (a notation program's p, mf, f)
    r.kind = VelInfo::kTerraced, r.line = 1, r.accent = 1;  // (a note over its terrace: a written accent, sf or >)
  } else if (r.metric >= 0.55 && (r.slow < 0.35 || r.metric >= 0.8)) {
    r.kind = VelInfo::kMetric, r.line = 0.3f, r.accent = 0.25f;
  } else if (distinct <= 4 && modeShare >= 0.55) {  // (one level and a few written accents, sf or >, off the beat's pattern)
    r.kind = VelInfo::kTerraced, r.line = 1, r.accent = 1;
  } else if (r.spreadDb < 4 && !joined && follows < 0.05) {
    r.kind = VelInfo::kJitter, r.line = 0, r.accent = 0;
  } else if (joined || follows >= 0.1) {
    r.kind = VelInfo::kPerformed;
    r.line = float(std::clamp(0.6 + std::max(0.0, double(r.lag1)) + follows, 0.6, 1.0));
    r.accent = float(std::clamp(0.5 + 2 * follows, 0.5, 1.0));
  } else {
    r.kind = VelInfo::kUnrelated, r.line = 0.5f, r.accent = 0.3f;
  }
  return r;
}

}  // namespace pajupilli

