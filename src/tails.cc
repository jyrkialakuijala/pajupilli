#include "tails.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "decay_data.h"
#include "knob.h"
#include "voicing.h"

namespace pajupilli {

namespace {

const DecayTable* tableOf(const char* name) {
  if (!name) return nullptr;
  for (const DecayTable& t : kDecayTables)
    if (std::strcmp(t.name, name) == 0) return &t;
  return nullptr;
}

bool strums(const char* name) {
  for (const char* n : {"nylon-guitar", "steel-guitar", "jazz-guitar", "clean-guitar"})
    if (std::strcmp(n, name) == 0) return true;
  return false;
}

// (a row smoothed: a vibraphone's motor and an FM piano's beating read as the decay under them; then
// never rising)
void smoothRow(const float* in, double* out) {
  for (int k = 0; k < 5; ++k) {
    const double a = in[std::max(0, k - 1)], b = in[k], c = in[std::min(4, k + 1)];
    out[k] = (a + 2 * b + c) / 4;
  }
  out[0] = std::min(out[0], 0.0);
  for (int k = 1; k < 5; ++k) out[k] = std::min(out[k], out[k - 1]);
}

}  // namespace

bool tailInstrument(const char* name) {
  if (!name) return false;
  for (const char* n : {"grand-piano", "bright-piano", "electric-grand", "honky-tonk", "upright-piano", "electric-piano-1",
                        "celesta", "vibraphone", "harp", "kalimba", "dulcimer", "nylon-guitar", "steel-guitar",
                        "jazz-guitar", "clean-guitar", "music-box", "koto"})
    if (std::strcmp(n, name) == 0) return tableOf(name) != nullptr;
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
  // (the time: from the loudest 50 ms (0 dB at 0.05 s) to 0.25 s straight, then in log time; past 4 s the
  // last octave's fall goes on)
  static const double kT[5] = {0.25, 0.5, 1, 2, 4};
  double v;
  if (t <= 0.05) v = 0;
  else if (t <= kT[0]) v = row[0] * (t - 0.05) / (kT[0] - 0.05);
  else {
    int k = 0;
    while (k < 3 && t > kT[k + 1]) ++k;
    v = row[k] + (row[k + 1] - row[k]) * std::log2(t / kT[k]);
  }
  return std::clamp(v, -90.0, 0.0);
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
  auto phraseOf = [&](long tick) {
    for (size_t p = 0; p < phrases.size(); ++p)
      if (tick >= phrases[p].first && tick < phrases[p].second) return int(p);
    return -1;
  };
  for (int ch = 0; ch < 16; ++ch) {
    const char* name = part[ch].name;
    if (!tailInstrument(name)) continue;
    const bool strum = strums(name);
    auto pedalDown = [&](double t) {
      for (const auto& [d, u] : part[ch].pedal)
        if (t >= d && t < u) return true;
      return false;
    };
    // (the part's onsets, and each one's line note: its top, if nothing higher of the part is held over it)
    std::vector<std::vector<int>> on;
    std::vector<int> mine;
    for (int i = 0; i < n; ++i)
      if (nt[i].ch == ch) mine.push_back(i);
    for (size_t k = 0; k < mine.size();) {
      std::vector<int> c;
      const double t0 = nt[mine[k]].t;
      while (k < mine.size() && nt[mine[k]].t - t0 <= 0.030) c.push_back(mine[k++]);
      on.push_back(c);
    }
    std::vector<int> line(on.size(), -1);  // (the onset's line note; -1: none)
    for (size_t o = 0; o < on.size(); ++o) {
      if (strum && on[o].size() > 1) continue;
      int top = on[o][0];
      for (int i : on[o]) if (nt[i].key > nt[top].key) top = i;
      const double t0 = nt[on[o][0]].t;
      bool under = false;
      for (int i : mine) {
        if (nt[i].t >= t0 - 0.030) break;
        under |= nt[i].key > nt[top].key && soundsOver(name, nt[i].key, nt[i].t, nt[i].off, t0, part[ch].pedal);
      }
      if (!under) line[o] = top;
    }
    // (sounding at t: its key held, or let go under a pedal down since)
    auto sounds = [&](int i, double t) { return nt[i].off >= t - 0.02 || (pedalDown(t) && pedalDown(nt[i].off)); };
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
      if (st) (move < 0 ? st->eased : st->lifted) += 1, (move < 0 ? st->easedDb : st->liftedDb) += move;
      static const bool kLog = std::getenv("PJ_TAILS_LOG") != nullptr;
      if (kLog)
        std::fprintf(stderr, "  (tail %7.2f s ch %d: %d v%d after %d v%d %.2f s before: its tail %+.1f dB, the new %+.1f over it -> %+.1f dB)\n",
                     at, ch + 1, nt[i].key, nt[i].vel, nt[q].key, nt[q].vel, at - nt[q].t, tail, diff, move);
      for (int j : on[L[m]]) {  // (the hand as one)
        const double v = velocityForDb(name, velocityDb(name, nt[j].vel) + move);
        out[j] = std::clamp(int(std::lround(v)), 1, 127);
      }
    }
  }
  return out;
}

}  // namespace pajupilli
