#include "iqa.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace pajupilli {

namespace {
// The cycles, as the theory books and the drummers' notations have them (research/maqam.md), in slots.
struct Cycle { const char* name; const char* row; };
const Cycle kCycles[] = {
    {"maqsum", "DT-TD-T-"},            // (fallahi: the same, quick)
    {"baladi", "DD-TD-T-"},            // (masmudi saghir)
    {"saidi", "DT-DD-T-"},
    {"malfuf", "D--T--T-"},            // (wahda basita at half its speed)
    {"ayyub", "D--TD-T-"},
    {"masmudi kabir", "DD-TD-TT"},     // (in quarters)
    {"chiftetelli", "D-TT-TT-D-D-T---"},
    {"samai thaqil", "D--T-DDT--"},    // (10/8)
    {"karsilama", "D-T-D-TTT"},        // (9/8: 2 2 2 3)
    {"aqsaq", "D-T-D-T-T"},            // (9/8)
    {"dawr hindi", "DTTD-T-"},         // (7/8)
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
  if (!on || n == 0) return kNone;
  const double s = (beat - shift) / slot;
  const long k = std::lround(s);
  if (std::fabs(s - double(k)) * slot > 0.09) return kBetween;
  const int i = int(((k % n) + n) % n);
  if (first) *first = i == 0;
  return role[i] == 'D' ? kDum : role[i] == 'T' ? kTek : kBetween;
}

double Iqa::weight(double beat) const {
  bool first = false;
  switch (at(beat, &first)) {
    case kDum: return first ? 1.0 : 0.65;
    case kTek: return 0.4;
    default: return 0.05;
  }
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
  }
  *why = buf;
  return q;
}

}  // namespace pajupilli
