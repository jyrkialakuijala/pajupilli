#include "hitvoicing.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <unordered_map>
#include <cstdint>

#include "hitspectra_data.h"

namespace pajupilli {

namespace {
using F = HitFamily;
constexpr int kPartials = 16;
inline bool has(int set, int pc) { return (set >> pc) & 1; }
inline int bits(int set) { int n = 0; for (; set; set &= set - 1) ++n; return n; }

// The kinds of chord known, by their notes over the root; the first whose core is there wins, by the order tried in hitChord.
struct Kind {
  const char* name;
  int core;      // the notes that must be there (the fifth may be missing)
  int guide;
  int added;     // the added notes it can carry
  double ratio[12];  // over the root; 0: no note of it
};
constexpr int B(int a, int b = -1, int c = -1, int d = -1) {
  return 1 << a | (b >= 0 ? 1 << b : 0) | (c >= 0 ? 1 << c : 0) | (d >= 0 ? 1 << d : 0);
}
constexpr double kMinor[12] = {1, 0, 9 / 8., 6 / 5., 0, 4 / 3., 0, 3 / 2., 8 / 5., 5 / 3., 9 / 5., 15 / 8.};
constexpr double kMajor[12] = {1, 0, 9 / 8., 0, 5 / 4., 4 / 3., 45 / 32., 3 / 2., 8 / 5., 5 / 3., 0, 15 / 8.};
constexpr double kDominant[12] = {1, 17 / 16., 9 / 8., 19 / 16., 5 / 4., 4 / 3., 11 / 8., 3 / 2., 13 / 8., 5 / 3., 7 / 4., 0};
constexpr double kDim[12] = {1, 0, 9 / 8., 6 / 5., 0, 4 / 3., 36 / 25., 0, 8 / 5., 216 / 125., 9 / 5., 0};
constexpr double kSus[12] = {1, 0, 9 / 8., 0, 0, 4 / 3., 0, 3 / 2., 0, 5 / 3., 16 / 9., 0};
#define PJ_R(t) {t[0], t[1], t[2], t[3], t[4], t[5], t[6], t[7], t[8], t[9], t[10], t[11]}
const Kind kKinds[] = {
    {"m7", B(0, 3, 10), B(3, 10), B(2, 5, 9), PJ_R(kMinor)},
    {"7", B(0, 4, 10), B(4, 10), B(1, 2, 6, 9) | B(3, 5, 8), PJ_R(kDominant)},
    {"maj7", B(0, 4, 11), B(4, 11), B(2, 6, 9), PJ_R(kMajor)},
    {"m7b5", B(0, 3, 6, 10), B(3, 10), B(2, 5), PJ_R(kDim)},
    {"dim7", B(0, 3, 6, 9), B(3, 9), 0, PJ_R(kDim)},
    {"m(maj7)", B(0, 3, 11), B(3, 11), B(2, 5, 9), PJ_R(kMinor)},
    {"m", B(0, 3), B(3), B(2, 5, 9), PJ_R(kMinor)},
    {"", B(0, 4), B(4), B(2, 9), PJ_R(kMajor)},
    {"dim", B(0, 3, 6), B(3, 6), 0, PJ_R(kDim)},
    {"7sus4", B(0, 5, 10), B(5, 10), B(2, 9), PJ_R(kSus)},
    {"sus4", B(0, 5, 7), B(5), B(2), PJ_R(kSus)},
};
#undef PJ_R
constexpr const char* kNames[12] = {"C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B"};

// A family's level in the hit, its players sharing it (dB): the brass 0, the strings -1, the woodwinds -6 (kSections).
double seatLevel(int inst) {
  return inst == 8 ? -1 - 10 * std::log10(5.0) : inst >= 4 ? -10 * std::log10(7.0) : -6 - 10 * std::log10(6.0);
}

struct Part {
  int n = 0;
  float f[kPartials], a[kPartials];
};

// A plan's memory: each player's partials at a key, each pair's roughness, once.
class Ear {
 public:
  explicit Ear(const HitChord& c) : c_(c) {}
  float pair(int si, int p, int sj, int q) {
    int i = kHitSeat[si].inst, j = kHitSeat[sj].inst;
    if (i > j || (i == j && p > q)) { std::swap(i, j); std::swap(p, q); }
    const uint32_t key = uint32_t(i) << 18 | uint32_t(j) << 14 | uint32_t(p) << 7 | uint32_t(q);
    const auto at = pairs_.find(key);
    if (at != pairs_.end()) return at->second;
    const Part &x = part(i, p), &y = part(j, q);
    float sum = 0;
    for (int m = 0; m < x.n; ++m) {
      float d = 0;
      for (int n = 0; n < y.n; ++n) {
        const float lo = std::min(x.f[m], y.f[n]), df = std::fabs(x.f[m] - y.f[n]), s = 0.24f / (0.0207f * lo + 18.96f);
        d += std::min(x.a[m], y.a[n]) * (std::exp(-3.51f * s * df) - std::exp(-5.75f * s * df));
      }
      sum += d;
    }
    return pairs_[key] = sum;
  }

 private:
  const Part& part(int inst, int p) {
    Part& o = parts_[inst * 128 + p];
    if (o.n) return o;
    const HitSpectrum *lo = nullptr, *hi = nullptr;
    for (const HitSpectrum& s : kHitSpectra) {
      if (s.inst != inst) continue;
      if (!lo || s.key < p) lo = &s;
      if (!hi || hi->key < p) hi = &s;
    }
    const double w = hi->key == lo->key ? 0 : std::clamp(double(p - lo->key) / (hi->key - lo->key), 0.0, 1.0);
    const double g = std::pow(10.0, seatLevel(inst) / 20) * (has(c_.added, p % 12) ? kHitAddedGain : 1.0);
    const double f0 = 440 * std::exp2((p - 69 + c_.planned[p % 12] / 100) / 12);
    for (int h = 0; h < kPartials; ++h) {
      const double a = g * std::exp((1 - w) * double(lo->lnAmp[h]) + w * double(hi->lnAmp[h]));
      if (a <= 1e-3) continue;
      o.f[o.n] = float(f0 * (h + 1));
      o.a[o.n++] = float(a);
    }
    return o;
  }
  static constexpr double kHitAddedGain = 0.5;  // (the added notes 6 dB under the chord's core)
  const HitChord& c_;
  std::unordered_map<int, Part> parts_;
  std::unordered_map<uint32_t, float> pairs_;
};

// How far under its first place in the root's harmonic series a note is played (octaves): a third or a seventh low down is mud.
double seriesCost(int p, const HitChord& c) {
  static constexpr int kFirst[12] = {0, 49, 38, 27, 28, 41, 42, 19, 44, 44, 34, 47};  // (semitones over the root: 3:1, 5:1, 7:1, 9:1 ...)
  return std::max(0, 24 + c.root + kFirst[(p - c.root + 12) % 12] - p) / 12.0;
}

// What a plan costs without its roughness: the way from the chord before, how the notes are shared out, no player a semitone
// from another, no close intervals low down, first players over second.
double shapeCost(const int* pos, const int* prev, const HitChord& c) {
  double cost = 0;
  int cnt[12] = {}, fam[12] = {};
  bool on[130] = {};
  for (int i = 0; i < kHitSeats; ++i) {
    const HitSeat& s = kHitSeat[i];
    const int p = pos[i], d = std::abs(p - prev[i]);
    cost += d * (s.family == F::kWood ? 0.5 : 0.8) + (d > 7 ? 4 : 0) + 0.12 * std::abs(p - s.home) + 5 * seriesCost(p, c);
    if (s.family != F::kBass) ++cnt[p % 12];
    fam[p % 12] |= s.family == F::kWood ? 1 : s.family == F::kStrings || s.family == F::kBass ? 2 : 4;
    on[p] = true;
  }
  // (the bassoon and the tuba are bass players, but no strings: counted with them all the same)
  for (int k = 0; k < 12; ++k) {
    if (!has(c.pcs, k)) continue;
    if (!cnt[k]) cost += (k - c.root + 12) % 12 == 7 ? 10 : 70;
    if (has(c.added, k)) cost += 18 * (cnt[k] < 2) + 14 * std::max(0, cnt[k] - 3);
    else if (has(c.guide, k)) cost += 12 * std::max(0, 2 - cnt[k]) + 5 * std::max(0, cnt[k] - 4) + 5 * (3 - bits(fam[k]));
    else cost += 2 * std::max(0, cnt[k] - 6);
  }
  int last = -1;
  for (int p = 0; p < 116; ++p) {
    if (!on[p]) continue;
    if (last >= 0 && last <= 50 && p - last < 5) cost += 25;
    last = p;
    if (on[p + 1]) cost += 30;
    if (p < 72 && on[p + 13]) cost += 12;
    if (p < 62 && on[p + 2]) cost += 10;
  }
  static constexpr int kPairs[][2] = {{1, 2}, {3, 4}, {6, 7}, {8, 9}, {10, 11}, {13, 14}, {14, 15}, {15, 16}, {16, 17}};
  for (const auto& q : kPairs) cost += pos[q[0]] < pos[q[1]] ? 20 : 0;
  return cost;
}
constexpr double kRough = 9;
}  // namespace

const HitSeat kHitSeat[kHitSeats] = {
    {"flute", 0, 72, 88, 84, F::kWood, 5},      {"oboe 1", 1, 64, 84, 72, F::kWood, 4},     {"oboe 2", 1, 60, 81, 72, F::kWood, 4},
    {"clarinet 1", 2, 60, 86, 72, F::kWood, 5}, {"clarinet 2", 2, 52, 79, 60, F::kWood, 5}, {"bassoon", 3, 34, 55, 48, F::kBass, 4},
    {"horn 1", 4, 50, 72, 60, F::kHorn, 3},     {"horn 2", 4, 43, 65, 48, F::kHorn, 3},     {"trumpet 1", 5, 60, 82, 72, F::kBrass, 2},
    {"trumpet 2", 5, 55, 77, 60, F::kBrass, 2}, {"trombone 1", 6, 48, 69, 60, F::kBrass, 2}, {"trombone 2", 6, 43, 64, 48, F::kBrass, 2},
    {"tuba", 7, 28, 48, 36, F::kBass, 3},       {"violins 1", 8, 67, 91, 84, F::kStrings, 7}, {"violins 2", 8, 60, 81, 72, F::kStrings, 7},
    {"violas", 8, 52, 74, 60, F::kStrings, 7},  {"cellos", 8, 41, 60, 48, F::kStrings, 7},  {"basses", 8, 28, 48, 36, F::kBass, 7}};

HitChord hitChord(const int* keys, int n) {
  HitChord c;
  if (n <= 0) return c;
  int low = keys[0];
  for (int i = 0; i < n; ++i) {
    low = std::min(low, keys[i]);
    c.pcs |= 1 << ((keys[i] % 12 + 12) % 12);
  }
  c.root = c.bass = (low % 12 + 12) % 12;
  std::snprintf(c.name, sizeof c.name, "%s", kNames[c.root]);
  if (bits(c.pcs) < 2) return c;
  // The root and the kind that explain the keys best: the bass is the root unless another note does it better (an inversion), no
  // note left over, few added ones, a fifth.
  double best = -1e9;
  const Kind* kind = nullptr;
  int root = c.root;
  for (int r = 0; r < 12; ++r) {
    if (!has(c.pcs, r)) continue;
    const int rel = ((c.pcs >> r) | (c.pcs << (12 - r))) & 0xfff;
    for (const Kind& k : kKinds) {
      if ((rel & k.core) != k.core) continue;
      const bool tritone = has(k.core, 6);
      const int known = k.core | k.added | (tritone ? 0 : 1 << 7), left = bits(rel & ~known), add = bits(rel & k.added & ~k.core);
      const double s = 4 * bits(k.core) + (tritone || has(rel, 7) ? 3 : 0) - 1.0 * add - 8 * left + (r == c.bass ? 3.5 : 0) - 0.01 * double(&k - kKinds);
      if (s > best) { best = s; kind = &k; root = r; }
    }
  }
  if (!kind) return c;
  c.chord = true;
  c.root = root;
  const auto turn = [&](int rel) { return ((rel << root) | (rel >> (12 - root))) & 0xfff; };
  c.guide = turn(kind->guide) & c.pcs;
  c.added = turn(kind->added & ~kind->core) & c.pcs;
  for (int i = 0; i < 12; ++i)
    if (has(c.pcs, (root + i) % 12) && kind->ratio[i] > 0) c.cents[(root + i) % 12] = std::round(10 * (1200 * std::log2(kind->ratio[i]) - 100 * i)) / 10;
  std::copy(c.cents, c.cents + 12, c.planned);
  // (the dominant's seventh is planned at 7:4, 31 c low, but played at 16:9, 4 c low: it is most often held over from the chord
  // before, a minor third there, 16 c high, and a trumpet held on it came only part of the way, 40 c over the oboe struck on it)
  if (kind->ratio[10] == 7 / 4. && has(c.pcs, (root + 10) % 12)) c.cents[(root + 10) % 12] = std::round(10 * (1200 * std::log2(16 / 9.) - 1000)) / 10;
  std::string add;
  for (const auto& t : {std::pair<int, const char*>{1, "b9"}, {2, "9"}, {5, "11"}, {6, "#11"}, {8, "b13"}, {9, "13"}})
    if (has(c.added, (root + t.first) % 12)) add += std::string(add.empty() ? "" : ",") + t.second;
  std::snprintf(c.name, sizeof c.name, "%s%s%s%s%s%s%s", kNames[root], kind->name, add.empty() ? "" : "(", add.c_str(), add.empty() ? "" : ")",
                c.bass != root ? "/" : "", c.bass != root ? kNames[c.bass] : "");
  return c;
}

void hitHomes(int bassPc, int pos[kHitSeats]) {
  for (int i = 0; i < kHitSeats; ++i) {
    int p = kHitSeat[i].home + (bassPc <= 6 ? bassPc : bassPc - 12);
    while (p < kHitSeat[i].lo) p += 12;
    while (p > kHitSeat[i].hi) p -= 12;
    pos[i] = p;
  }
}

double hitRoughness(const HitChord& c, const int pos[kHitSeats]) {
  Ear ear(c);
  double r = 0;
  for (int i = 0; i < kHitSeats; ++i)
    for (int j = 0; j < i; ++j) r += double(ear.pair(i, pos[i], j, pos[j]));
  return r;
}

void hitVoice(const HitChord& c, const int prev[kHitSeats], int out[kHitSeats]) {
  Ear ear(c);
  int cand[kHitSeats][32], nc[kHitSeats] = {};
  for (int i = 0; i < kHitSeats; ++i)
    for (int p = kHitSeat[i].lo; p <= kHitSeat[i].hi; ++p)
      if (kHitSeat[i].family == F::kBass ? p % 12 == c.bass : has(c.pcs, p % 12)) cand[i][nc[i]++] = p;
  // (one player's roughness against all the others)
  const auto against = [&](const int* pos, int i, int p, int skip) {
    double r = 0;
    for (int j = 0; j < kHitSeats; ++j)
      if (j != i && j != skip) r += double(ear.pair(i, p, j, pos[j]));
    return r;
  };
  double best = 1e18;
  for (int d : {0, -4, 4}) {  // (three starts: the nearest notes, and those a third down and up)
    int pos[kHitSeats];
    for (int i = 0; i < kHitSeats; ++i)
      pos[i] = *std::min_element(cand[i], cand[i] + nc[i], [&](int a, int b) { return std::abs(a - prev[i] - d) < std::abs(b - prev[i] - d); });
    double rough = 0;
    for (int i = 0; i < kHitSeats; ++i)
      for (int j = 0; j < i; ++j) rough += double(ear.pair(i, pos[i], j, pos[j]));
    double cost = kRough * rough + shapeCost(pos, prev, c);
    for (int round = 0; round < 50; ++round) {
      const double old = cost;
      for (int i = 0; i < kHitSeats; ++i) {
        double mine = against(pos, i, pos[i], -1);
        for (int n = 0; n < nc[i]; ++n) {
          const int p = cand[i][n], was = pos[i];
          if (p == was) continue;
          pos[i] = p;
          const double shape = shapeCost(pos, prev, c);
          double t = 1e18, r = 0, other = 0;
          if (shape + kRough * (rough - mine) < cost) {  // (else no roughness could save it)
            other = against(pos, i, p, -1);
            r = rough - mine + other;
            t = kRough * r + shape;
          }
          if (t < cost - 1e-6) { cost = t; rough = r; mine = other; }
          else pos[i] = was;
        }
      }
      for (int i = 0; i < kHitSeats; ++i)
        for (int j = 0; j < i; ++j) {
          const int a = pos[i], b = pos[j];
          if (a == b || std::find(cand[i], cand[i] + nc[i], b) == cand[i] + nc[i] || std::find(cand[j], cand[j] + nc[j], a) == cand[j] + nc[j]) continue;
          const double before = against(pos, i, a, j) + against(pos, j, b, i) + double(ear.pair(i, a, j, b));
          pos[i] = b;
          pos[j] = a;
          const double r = rough - before + against(pos, i, b, j) + against(pos, j, a, i) + double(ear.pair(i, b, j, a));
          const double t = kRough * r + shapeCost(pos, prev, c);
          if (t < cost - 1e-6) { cost = t; rough = r; }
          else { pos[i] = a; pos[j] = b; }
        }
      if (cost >= old - 1e-6) break;
    }
    if (cost < best) { best = cost; std::copy(pos, pos + kHitSeats, out); }
  }
}

HitMove hitMove(int seat, int from, int to, double gap, int rise, const HitChord& was, const HitChord& now) {
  const HitSeat& s = kHitSeat[seat];
  if (gap > 0.12) return HitMove::kStrike;
  // (how great a rise in velocity still stays legato)
  static constexpr int kRise[] = {24, 16, 10, 30, 20};
  if (rise + 200 * std::max(0.0, gap) > kRise[int(s.family)]) return HitMove::kStrike;
  if (s.family == F::kBass ? now.bass != was.bass
                           : s.family != F::kStrings && !has(was.pcs, to % 12) && has(now.added | now.guide, to % 12)) return HitMove::kStrike;
  return from == to ? HitMove::kHold : std::abs(to - from) <= s.reach ? HitMove::kSlur : HitMove::kStrike;
}

}  // namespace pajupilli
