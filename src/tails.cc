#include "tails.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "decay_data.h"
#include "instrument.h"
#include "knob.h"
#include "voicing.h"

namespace pajupilli {

namespace {

const DecayTable* tableOf(const char* name) {
  if (!name) return nullptr;
  for (const DecayTable& t : kDecayTables)
    if (std::strcmp(t.name, name) == 0) return &t;
  const char* const parent = calibName(name);
  if (parent && parent != name)
    for (const DecayTable& t : kDecayTables)
      if (std::strcmp(t.name, parent) == 0) return &t;
  return nullptr;
}

bool strums(const char* name) {
  for (const char* n : {"nylon-guitar", "steel-guitar", "jazz-guitar", "clean-guitar"})
    if (std::strcmp(n, name) == 0) return true;
  return false;
}

constexpr double kT[6] = {0.05, 0.25, 0.5, 1, 2, 4};  // (s: the loudest 50 ms, then the table's columns)

// (a row smoothed: a vibraphone's motor and an FM piano's beating read as the decay under them; then never rising. Its
// rates are smoothed, dB a second from column to column, 1 : 2 : 1, and summed again: a note dying away evenly falls by
// the same rate throughout and is left as it is. The levels themselves smoothed so, over times an octave apart, read it
// 12 % too far down, as before 2026-12-20: PJ_TAILS_RATES=0. Right-censored -90 dB floor columns are excluded from rate
// smoothing so an artificial 0 dB/s floor slope is never smeared into earlier uncensored intervals. PJ_TAILS_SMOOTH_RATES
// and PJ_TAILS_LINEAR_TIME can independently override row smoothing and time interpolation, both defaulting to PJ_TAILS_RATES.)
bool smoothByRates() {
  static const bool k = knob("PJ_TAILS_SMOOTH_RATES", knob("PJ_TAILS_RATES", 1)) > 0;
  return k;
}
bool interpLinearTime() {
  static const bool k = knob("PJ_TAILS_LINEAR_TIME", knob("PJ_TAILS_RATES", 1)) > 0;
  return k;
}
void smoothRow(const float* in, double* out) {
  // Exclude right-censored -90 dB floor columns from smoothing so 0 dB/s floor slopes do not flatten earlier decays.
  int nUncens = 0;
  while (nUncens < 5 && in[nUncens] > -89.5f) ++nUncens;
  if (smoothByRates()) {
    double r[5];
    for (int k = 0; k < nUncens; ++k) r[k] = (in[k] - (k ? in[k - 1] : 0)) / (kT[k + 1] - kT[k]);
    for (int k = 0; k < nUncens; ++k) {
      const double s = (r[std::max(0, k - 1)] + 2 * r[k] + r[std::min(nUncens - 1, k + 1)]) / 4;
      out[k] = (k ? out[k - 1] : 0) + std::min(s, 0.0) * (kT[k + 1] - kT[k]);
    }
    for (int k = nUncens; k < 5; ++k) out[k] = -90.0;
    return;
  }
  for (int k = 0; k < nUncens; ++k) {
    const double a = in[std::max(0, k - 1)], b = in[k], c = in[std::min(nUncens - 1, k + 1)];
    out[k] = (a + 2 * b + c) / 4;
  }
  for (int k = nUncens; k < 5; ++k) out[k] = -90.0;
  out[0] = std::min(out[0], 0.0);
  for (int k = 1; k < 5; ++k) out[k] = std::min(out[k], out[k - 1]);
}

double rawRowDecayRate(const float* in) {
  // Earliest uncensored interval(s) directly from raw decay_data.h columns {0.25, 0.5, 1, 2, 4} s (0 dB at 0.05 s).
  if (in[0] <= -40.0f) return 60.0;
  if (in[3] > -89.5f) {
    const double fell = double(in[0]) - double(in[3]);
    return fell > 0 ? std::clamp(fell / 1.75, 1.0, 60.0) : 0.0;
  }
  if (in[2] > -89.5f) {
    const double rate = std::max((double(in[0]) - double(in[2])) / 0.75, -double(in[2]) / 0.95);
    return std::clamp(rate, 1.0, 60.0);
  }
  if (in[1] > -89.5f) {
    const double rate = std::max((double(in[0]) - double(in[1])) / 0.25, -double(in[1]) / 0.45);
    return std::clamp(rate, 1.0, 60.0);
  }
  return std::clamp(-double(in[0]) / 0.20, 1.0, 60.0);
}

}  // namespace

// Whose line's notes are matched to the tail before them: those that carry a melody and still ring a quarter of a second
// on over most of their compass. Of the rest of the table's: the banjo, the marimba, the xylophone, the muted guitar, the
// sitar, the shamisen, the plucked strings and the steel drums have fallen by 13 to 40 dB by then, in the middle of their
// compass; the tubular bells and the glockenspiel ring on over whatever comes (their notes are no line to be joined); the
// clavi and the FM piano, which would fit, have not been tried here.
constexpr const char* kTailed[] = {"grand-piano", "bright-piano", "electric-grand", "honky-tonk", "upright-piano", "electric-piano-1",
                                   "celesta", "vibraphone", "harp", "kalimba", "dulcimer", "nylon-guitar", "steel-guitar",
                                   "jazz-guitar", "clean-guitar", "music-box", "koto"};
// (each has its table, and the tables their rows in order: one lost or renamed as the file is emitted stops the build)
constexpr bool decaysStand() {
  auto same = [](const char* a, const char* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
  };
  for (const char* n : kTailed) {
    int found = 0;
    for (const DecayTable& t : kDecayTables) found += same(t.name, n);
    if (found != 1) return false;
  }
  for (const DecayTable& t : kDecayTables) {
    if (t.n < 1 || t.n > 12) return false;
    for (int i = 0; i + 1 < t.n; ++i)
      if (t.row[i].key >= t.row[i + 1].key) return false;
  }
  return true;
}
static_assert(decaysStand(), "decay_data.h: no table for an instrument of kTailed, or a table's rows not 1 .. 12 with rising keys");
bool tailInstrument(const char* name) {
  if (!name) return false;
  const char* const resolved = calibName(name);
  for (const char* n : kTailed)
    if (std::strcmp(n, name) == 0 || (resolved && std::strcmp(n, resolved) == 0)) return true;
  return false;
}

double tailDb(const char* name, int key, double t) {
  const DecayTable* tb = tableOf(name);
  if (!tb || t <= 0) return 0;
  // (the key: between its rows)
  double row[5];
  int i = 0;
  while (i + 1 < tb->n && tb->row[i + 1].key <= key) ++i;
  double a[5], b[5];
  smoothRow(tb->row[i].db, a);
  if (i + 1 < tb->n && key > tb->row[i].key) {
    smoothRow(tb->row[i + 1].db, b);
    const double w = double(key - tb->row[i].key) / double(tb->row[i + 1].key - tb->row[i].key);
    for (int k = 0; k < 5; ++k) row[k] = a[k] + w * (b[k] - a[k]);
  } else {
    for (int k = 0; k < 5; ++k) row[k] = a[k];
  }
  // (the time: from the loudest 50 ms (0 dB at 0.05 s) on, straight in dB between the columns, as a note dies away; past
  // 4 s the last rate goes on. Until 2026-12-20 in log time from 0.25 s: too far down between the columns, too little
  // after the last.)
  double v;
  if (t <= kT[0]) v = 0;
  else if (t <= kT[1]) v = row[0] * (t - kT[0]) / (kT[1] - kT[0]);
  else {
    int k = 0;
    while (k < 3 && t > kT[k + 2]) ++k;
    v = row[k] + (row[k + 1] - row[k]) * (interpLinearTime() ? (t - kT[k + 1]) / (kT[k + 2] - kT[k + 1]) : std::log2(t / kT[k + 1]));
  }
  return std::clamp(v, -90.0, 0.0);
}

double decayRateDbPerSec(const char* name, int key) {
  const DecayTable* tb = tableOf(name);
  if (!tb || tb->n <= 0) return 0.0;
  int i = 0;
  while (i + 1 < tb->n && tb->row[i + 1].key <= key) ++i;
  const double ra = rawRowDecayRate(tb->row[i].db);
  if (i + 1 < tb->n && key > tb->row[i].key) {
    const double rb = rawRowDecayRate(tb->row[i + 1].db);
    const double w = double(key - tb->row[i].key) / double(tb->row[i + 1].key - tb->row[i].key);
    if (ra > 0 && rb > 0) return std::clamp(ra + w * (rb - ra), 1.0, 60.0);
    return ra > 0 ? ra : rb;
  }
  return ra;
}

std::vector<int> planTails(const std::vector<TailNote>& nt, const TailPart part[16], const std::vector<std::pair<long, long>>& phrases,
                           bool played, TailStats* st) {
  static const double kScale = knob("PJ_TAILS", 1.0);
  static const double kOver = knob("PJ_TAILS_OVER", 9), kEase = knob("PJ_TAILS_EASE", 0.4), kEaseMax = knob("PJ_TAILS_EASEMAX", 1.5);
  static const double kUnder = knob("PJ_TAILS_UNDER", -8), kLift = knob("PJ_TAILS_LIFT", -6), kLiftMax = knob("PJ_TAILS_LIFTMAX", 4);
  static const double kLiftAge = knob("PJ_TAILS_LIFTAGE", 0.4), kGap = knob("PJ_TAILS_GAP", 0.1);
  static const double kGone = knob("PJ_TAILS_GONE", -20);
  const int n = int(nt.size());
  std::vector<int> out(n, 0);
  if (kScale == 0) return out;
  const double strength = kScale * (played ? 0.5 : 1.0);
  const bool phrasesSorted = std::is_sorted(phrases.begin(), phrases.end(),
                                            [](const std::pair<long, long>& a, const std::pair<long, long>& b) {
                                              return a.first < b.first;
                                            });
  auto phraseOf = [&](long tick) {
    if (phrasesSorted) {
      auto it = std::upper_bound(phrases.begin(), phrases.end(), tick,
                                 [](long x, const std::pair<long, long>& p) { return x < p.first; });
      if (it != phrases.begin()) {
        --it;
        if (tick >= it->first && tick < it->second) return int(it - phrases.begin());
      }
      return -1;
    }
    for (size_t p = 0; p < phrases.size(); ++p)
      if (tick >= phrases[p].first && tick < phrases[p].second) return int(p);
    return -1;
  };
  for (int ch = 0; ch < 16; ++ch) {
    const char* name = part[ch].name;
    if (!tailInstrument(name)) continue;
    const bool strum = strums(name);
    // (the part's onsets, and each one's line note: its top, if nothing higher of the part is held over it)
    std::vector<std::vector<int>> on;
    std::vector<int> mine;
    for (int i = 0; i < n; ++i)
      if (nt[i].ch == ch && std::isfinite(nt[i].t) && std::isfinite(nt[i].off)) mine.push_back(i);
    for (size_t k = 0; k < mine.size();) {
      std::vector<int> c;
      const double t0 = nt[mine[k]].t;
      c.push_back(mine[k++]);
      while (k < mine.size() && nt[mine[k]].t - t0 <= 0.030) c.push_back(mine[k++]);
      on.push_back(c);
    }
    std::vector<int> line(on.size(), -1);  // (the onset's line note; -1: none)
    // (those of the part that may still sound at the onset: one is dropped once its key is up and no pedal it was let go
    // under is still down, so that an onset looks at what sounds and not at the whole part before it)
    std::vector<int> live;
    size_t fed = 0;
    auto over = [&](int i, double t0) {
      // Mirrors soundsOver() in src/voicing.cc (`off > t + 0.050`): a note overlapping <= 50 ms is
      // legato release, not a melody held over a chord, so it cannot sound over t0 or any later onset.
      if (nt[i].off > t0 + 0.050) return false;
      // For pedal-held notes, soundsOver() also requires tailDb > -15 dB; once below -15 dB it can
      // never sound over t0 or any later onset (bounds `live` even when pedal is held continuously).
      if (tailDb(name, nt[i].key, t0 - nt[i].t) <= -15.0) return true;
      auto it = std::upper_bound(part[ch].pedal.begin(), part[ch].pedal.end(), nt[i].off + 0.010,
                                 [](double x, const std::pair<double, double>& p) { return x < p.first; });
      for (; it != part[ch].pedal.begin();) {
        --it;
        if (nt[i].off < it->second) return t0 >= it->second;
        break;  // (the pedals lie one after another: the last begun before its release, or none)
      }
      return true;
    };
    for (size_t o = 0; o < on.size(); ++o) {
      if (strum && on[o].size() > 1) continue;
      int top = on[o][0];
      for (int i : on[o]) if (nt[i].key > nt[top].key) top = i;
      const double t0 = nt[on[o][0]].t;
      bool under = false;
      for (; fed < mine.size() && nt[mine[fed]].t < t0 - 0.030; ++fed) live.push_back(mine[fed]);
      live.erase(std::remove_if(live.begin(), live.end(), [&](int i) { return over(i, t0); }), live.end());
      for (int i : live) {
        if (nt[i].key > nt[top].key && soundsOver(name, nt[i].key, nt[i].t, nt[i].off, t0, part[ch].pedal)) { under = true; break; }
      }
      if (!under) line[o] = top;
    }
    // (sounding at t: its key held, or let go under a pedal down since; O(log P) via upper_bound)
    auto sounds = [&](int i, double t) {
      if (nt[i].off >= t - 0.02) return true;
      const auto& ped = part[ch].pedal;
      auto it = std::upper_bound(ped.begin(), ped.end(), nt[i].off,
                                 [](double x, const std::pair<double, double>& p) { return x < p.first; });
      if (it != ped.begin()) {
        --it;
        if (nt[i].off >= it->first && nt[i].off < it->second && t < it->second) return true;
      }
      return false;
    };
    // the line's notes in order, with their onsets
    std::vector<size_t> L;
    for (size_t o = 0; o < on.size(); ++o) if (line[o] >= 0) L.push_back(o);
    // (each phrase's highest line note: its climax)
    std::vector<int> peak(phrases.size(), -1);
    for (size_t k : L) {
      const int i = line[k], p = phraseOf(nt[i].tick);
      if (p >= 0 && (peak[p] < 0 || nt[i].key > nt[peak[p]].key)) peak[p] = i;
    }
    for (size_t m = 1; m < L.size(); ++m) {
      const int i = line[L[m]], q = line[L[m - 1]];
      if (st) ++st->line;
      const double at = nt[i].t;
      if (!sounds(q, at)) continue;  // (nothing left to match: a new start)
      if (at - nt[q].t < kGap) continue;  // (a chord spread, a grace: not a line's step)
      const int p = phraseOf(nt[i].tick);
      if (p >= 0 && phraseOf(nt[q].tick) != p) continue;  // (a phrase's first note)
      const double tail = tailDb(name, nt[q].key, at - nt[q].t);
      if (tail < kGone) continue;
      const double was = velocityDb(name, nt[q].vel) + tail, now = velocityDb(name, nt[i].vel);
      const double diff = now - was;
      const int next = m + 1 < L.size() ? line[L[m + 1]] : -1;
      double move = 0;
      if (diff > kOver) {
        const bool climax = p >= 0 && peak[p] == i;
        const bool leap = nt[i].key - nt[q].key >= 5;
        const bool accent = nt[i].vel >= nt[q].vel + 8 && (next < 0 || nt[i].vel >= nt[next].vel + 8);
        if (!climax && !leap && !accent) move = -std::min(kEaseMax, kEase * (diff - kOver));
      } else if (diff < kUnder && at - nt[q].t >= kLiftAge) {
        const bool last = next < 0 || (p >= 0 ? phraseOf(nt[next].tick) != p : !sounds(i, nt[next].t));
        const int qq = m >= 2 ? line[L[m - 2]] : -1;
        const bool falling = qq >= 0 && nt[qq].vel > nt[q].vel && nt[q].vel > nt[i].vel;
        if (!last && !falling) move = std::min(kLiftMax, kLift - diff);
      }
      move *= strength;
      if (std::fabs(move) < 0.05) continue;
      int moved = 0;
      for (int j : on[L[m]]) {  // (the hand as one)
        const double v = velocityForDb(name, velocityDb(name, nt[j].vel) + move);
        out[j] = std::clamp(int(std::lround(v)), 1, 127);
        moved += out[j] != nt[j].vel;
      }
      // (counted and told by what came of it: a move under half a step of velocity changes nothing)
      const double got = velocityDb(name, out[i]) - now;
      if (st && out[i] != nt[i].vel) (move < 0 ? st->eased : st->lifted) += 1, (move < 0 ? st->easedDb : st->liftedDb) += got;
      static const bool kLog = knob("PJ_TAILS_LOG", 0) > 0;
      if (kLog)
        std::fprintf(stderr, "  (tail %7.2f s ch %d: %d v%d after %d v%d %.2f s before: its tail %+.1f dB, the new %+.1f over it -> %+.1f dB asked, v%d, %+.1f dB; %d of the %d struck with it moved)\n",
                     at, ch + 1, nt[i].key, nt[i].vel, nt[q].key, nt[q].vel, at - nt[q].t, tail, diff, move, out[i], got, moved, int(on[L[m]].size()));
    }
  }
  return out;
}

}  // namespace pajupilli
