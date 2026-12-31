#include "iqa.h"

#include <algorithm>
#include <cmath>
#include <vector>
#include <string>
#include <cstdlib>
#include <cstdio>
#include <cstring>

namespace pajupilli {

namespace {
// The cycles, as the theory books and the drummers' notations have them (research/maqam.md), in slots.
struct Cycle { const char* name; const char* row; const char* riqq; };
const Cycle kCycles[] = {
    {"maqsum", "DT-TD-T-", "DsT-skT-D-s-T-k-"},            // (fallahi: the same, quick)
    {"baladi", "DD-TD-T-", "D-d-tkX-D-s-T-k-"},            // (masmudi saghir)
    {"saidi", "DT-DD-T-", "D-T-S-D-D-S-T-S-"},
    {"malfuf", "D--T--T-", "D-k-s-T-k-s-T-k-"},            // (wahda basita at half its speed)
    {"ayyub", "D--TD-T-", "D-s-k-T-D-k-T-k-"},
    {"masmudi kabir", "DD-TD-TT", "D-d-skT-D-skT-T-"},     // (in quarters)
    {"chiftetelli", "D-TT-TT-D-D-T---", "D-s-T-T-k-T-T-s-D-s-D-k-T-s-s-k-"},
    {"samai thaqil", "D--T-DDT--", "D---k-T-k-D-D-T-rrrr"},  // (10/8)
    {"karsilama", "D-T-D-TTT", "D-k-T-k-D-k-T-T-T-"},      // (9/8: 2 2 2 3)
    {"aqsaq", "D-T-D-T--", "D-k-T-k-D-k-X-s-k-"},          // (9/8: 2 2 2 3, the owner's notes)
    {"aqsaq (with the last)", "D-T-D-T-T", "D-k-T-k-D-k-X-k-T-"},
    {"dawr hindi", "D--T-D-", "D-s-k-T-s-d-k-"},           // (7/8: 3 2 2, the owner's notes)
    {"dawr hindi (filled)", "DTTD-T-", "D-T-T-D-k-T-k-"},
    {"nawakht", "D-TD-T-", "D-k-T-D-k-T-k-"},              // (7/8: 3 2 2)
};
constexpr double kEnough = 0.60;
}  // namespace

Iqa& iqaPiece() {
  static Iqa q;
  return q;
}

int iqaSide(int key, bool congas) {
  switch (key) {
    case 35: case 36: case 41: case 43: case 64: case 66: case 86: case 87: return 1;
    case 61: return congas ? -1 : 1;  // (with congas under it, the low bongo is a high voice)
    case 37: case 38: case 39: case 40: case 54: case 60: case 62: case 63: case 65: case 75: case 85: return -1;
    default: return 0;
  }
}

Iqa::Role Iqa::at(double beat, bool* first) const {
  if (first) *first = false;
  if (!(on || metre) || n == 0) return kNone;
  const double s = (beat - shift) / slot;
  const long k = std::lround(s);
  if (std::fabs(s - double(k)) * slot > 0.09) return kBetween;
  const int i = int(((k % n) + n) % n);
  if (first) *first = i == 0;
  return role[i] == 'D' ? kDum : role[i] == 'T' ? kTek : kBetween;
}

char Iqa::stroke(double beat) const {
  if (!on || n == 0) return '-';
  const double half = 0.5 * slot, s = (beat - shift) / half;
  const long k = std::lround(s);
  if (std::fabs(s - double(k)) * half > std::min(0.09, 0.4 * half)) return '-';
  return row[((k % (2 * n)) + 2 * n) % (2 * n)];
}

double Iqa::lean(double beat) const {
  if (!on || n == 0) return 0;
  const int N = 2 * n;
  const long k = std::lround((beat - shift) / (0.5 * slot));
  const int i = int(((k % N) + N) % N);
  const char c = stroke(beat);
  // (aqsaq's last three held back a little: its 8 and 9)
  if (n == 9 && i >= 14 && (c == 's' || c == 'k')) return -0.06 * slot;
  if (c == 'd') return 0.04 * slot;
  if (c != 'k' && c != 's') return 0;
  for (int j = 1; j <= 2; ++j) {
    const char x = row[(i + j) % N];
    if (x == '-') continue;
    if (x == 'T' || x == 'X' || x == 't') return 0.05 * slot;
    if (x == 'D' || x == 'd') return 0.035 * slot;
    break;
  }
  return 0;
}

double Iqa::weight(double beat) const {
  bool first = false;
  switch (at(beat, &first)) {
    case kDum: return first ? 1.0 : 0.65;
    case kTek: return 0.4;
    default: return 0.05;
  }
}

Iqa readMetre(const std::vector<MetreOnset>& onsets, int div, long barTicks, bool compound, std::string* why) {
  Iqa q;
  // (the unit: eighths, or sixteenths in a bar too short for them: 7/16)
  long unit = div / 2;
  if (unit > 0 && barTicks % unit != 0) unit = div / 4;
  if (unit <= 0 || barTicks % unit != 0) return q;
  const int n = int(barTicks / unit);
  if (n < 5 || n > 15 || !(n & 1)) return q;
  std::vector<double> at(n, 0.0);
  long last = 0;
  for (const MetreOnset& o : onsets) {
    if (o.tick < 0) continue;
    last = std::max(last, o.tick);
    const long g = (o.tick + unit / 4) / unit;
    if (std::labs(o.tick - g * unit) * 4 <= unit) at[size_t(g % n)] += o.says;
  }
  const double top = *std::max_element(at.begin(), at.end());
  if (last / barTicks < 4 || !(top > 0)) return q;
  // Every row of twos and threes: how much more the groups' heads say than the places inside them.
  double best = -1, next = -1;
  std::vector<int> groups;
  for (int threes = 0; threes < (1 << (n / 2)); ++threes) {  // (bit k: the group k has three)
    std::vector<int> g;
    int sum = 0;
    for (int k = 0; sum < n; ++k) g.push_back(2 + (threes >> k & 1)), sum += g.back();
    if (sum != n || (threes >> g.size()) != 0) continue;
    double head = 0, in = 0;
    for (int i = 0, k = 0, left = 0; i < n; ++i) {
      if (left == 0) head += at[size_t(i)], left = g[size_t(k++)];
      else in += at[size_t(i)];
      --left;
    }
    const double score = (head / double(g.size()) - in / double(n - int(g.size()))) / top;
    if (score > best) next = best, best = score, groups = g;
    else next = std::max(next, score);
  }
  const bool threes = std::all_of(groups.begin(), groups.end(), [](int g) { return g == 3; });
  if (threes || best < 0.25 || best - next < (compound ? 0.10 : 0.04)) return q;
  q.metre = true;
  q.n = n;
  q.slot = double(unit) / div;
  q.score = best;
  q.name = "the bar";
  std::string row;
  const bool oneLong = std::count(groups.begin(), groups.end(), 3) == 1;
  int i = 0;
  for (size_t k = 0; k < groups.size(); ++k) {
    q.role[i] = k == 0 || (oneLong && groups[k] == 3) ? 'D' : 'T';
    for (int j = 1; j < groups[k]; ++j) q.role[i + j] = '-';
    i += groups[k];
    row += (k ? "+" : "") + std::to_string(groups[k]);
  }
  std::memset(q.row, '-', size_t(2 * n));
  char buf[160];
  std::snprintf(buf, sizeof buf, "an additive bar: %s %s (%.2f, the next %.2f)", row.c_str(), unit == div / 2 ? "eighths" : "sixteenths", best, next);
  *why = buf;
  return q;
}

Iqa readIqa(const std::vector<std::pair<long, int>>& drums, int div, std::string* why) {
  Iqa q;
  q.on = true;
  bool congas = false;
  long end = 0;
  for (const auto& [t, k] : drums) {
    congas |= k >= 62 && k <= 64;
    end = std::max(end, t);
  }
  q.congas = congas;
  if (drums.size() < 32) {
    *why = "the iqa': too few strokes to read";
    return q;
  }
  double best = -1;
  std::string bestName;
  for (const Cycle& c : kCycles) {
    const int n = int(std::strlen(c.row));
    for (double slot : {0.25, 0.5, 1.0}) {
      const double cyc = n * slot;
      // (a cycle of one beat or less is no cycle; nor one longer than four bars)
      if (cyc < 1.9 || cyc > 16.1) continue;
      const long total = std::max(1L, std::lround(double(end) / div / cyc));
      if (total < 4) continue;
      // How many of the cycles have a low (a high) stroke in each slot (twice in one slot: once).
      std::vector<double> low(n, 0), high(n, 0), any(n, 0);
      std::vector<long> seenL(n, -1), seenH(n, -1), seenA(n, -1);
      double offGrid = 0, sided = 0;
      for (const auto& [t, k] : drums) {
        const int side = iqaSide(k, congas);
        if (side == 0) continue;
        ++sided;
        const double s = double(t) / div / slot;
        const long g = std::lround(s);
        if (std::fabs(s - double(g)) * slot > 0.09) { ++offGrid; continue; }
        const int i = int(g % n);
        const long cy = g / n;
        if (seenA[i] != cy) { seenA[i] = cy; ++any[i]; }
        if (side > 0 && seenL[i] != cy) { seenL[i] = cy; ++low[i]; }
        if (side < 0 && seenH[i] != cy) { seenH[i] = cy; ++high[i]; }
      }
      if (sided < 32) continue;
      double peak = 0;
      for (int i = 0; i < n; ++i) peak = std::max({peak, low[i], high[i]});
      if (peak < 0.25 * double(total)) continue;
      // (rotated: a file that begins with a pickup or on another stroke of it; its own bar line preferred)
      for (int rot = 0; rot < n; ++rot) {
        double d = 0, t = 0, stray = 0;
        int nd = 0, nt = 0;
        for (int i = 0; i < n; ++i) {
          const int at = (i + rot) % n;
          const double l = std::min(1.0, low[at] / peak), h = std::min(1.0, high[at] / peak);
          if (c.row[i] == 'D') { d += l; ++nd; }
          else if (c.row[i] == 'T') { t += std::max(0.0, h - 0.5 * l); ++nt; }
          else stray += l + 0.3 * h;
        }
        double score = 0.6 * d / nd + 0.4 * t / nt - 0.6 * stray / std::max(1, n - nd - nt) - 0.5 * offGrid / sided - (rot ? 0.15 : 0.0);
        // (teks where the row has none of them count against by `stray`; the odd meters must earn their place)
        if (n % 2) score -= 0.1;
        if (score > best) {
          best = score;
          q.name = c.name;
          q.n = n;
          q.slot = slot;
          q.shift = rot * slot;
          std::memset(q.role, 0, sizeof q.role);
          std::memcpy(q.role, c.row, size_t(n));
          std::memset(q.row, 0, sizeof q.row);
          std::memcpy(q.row, c.riqq, size_t(2 * n));
        }
      }
    }
  }
  q.score = std::max(0.0, best);
  char buf[200];
  if (best < kEnough) {
    std::snprintf(buf, sizeof buf, "the iqa': none of the known cycles (nearest %s, %.2f): a low drum a dum, a high one a tek", q.name, best);
    q.n = 0;
    q.name = "";
  } else {
    std::snprintf(buf, sizeof buf, "the iqa': %s, %s (%.2f), a slot %.2g of a quarter%s", q.name, q.role, best, q.slot,
                  q.shift > 0 ? ", begun off the bar line" : "");
    int on62 = 0, others = 0;
    for (const auto& [t, k] : drums)
      if ((k == 60 || k == 62 || k == 63) && q.at(double(t) / div) == Iqa::kTek) ++(k == 62 ? on62 : others);
    q.tek62 = on62 >= 8 && others < 0.25 * on62;
  }
  *why = buf;
  return q;
}

}  // namespace pajupilli
