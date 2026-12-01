#include "bassorn.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"
#include "rng.h"

namespace pajupilli {
namespace {

// What sounds of the band in (t, t + d): weights by pitch class.
void heard(const std::vector<BassOrnBand>& band, double t, double d, double (&w)[12]) {
  std::fill(w, w + 12, 0.0);
  auto it = std::lower_bound(band.begin(), band.end(), t - 4, [](const BassOrnBand& b, double v) { return b.t < v; });
  for (; it != band.end() && it->t < t + d; ++it) {
    const double in = std::min(it->off, t + d) - std::max(it->t, t);
    if (in > 0) w[(it->key + 120) % 12] += in;
  }
}

int rootOf(const std::vector<BassOrnNote>& notes, std::size_t i, double bar) {
  // the bass's note at this bar's beginning (or the last one near it)
  const double b0 = bar * std::floor(notes[i].beat / bar + 1e-6);
  std::size_t j = i;
  while (j > 0 && notes[j].beat > b0 + 0.1) --j;
  return std::fabs(notes[j].beat - b0) < 0.35 ? notes[j].key % 12 : -1;
}

}  // namespace

bool readsBlues(const std::vector<BassOrnNote>& bass, const std::vector<BassOrnBand>& band, double bar, std::string* why) {
  int chords = 0, sevenths = 0;
  int root[12] = {};
  for (std::size_t i = 0; i < bass.size(); ++i) {
    const double pos = bass[i].beat - bar * std::floor(bass[i].beat / bar + 1e-6);
    if (pos > 0.1) continue;
    double w[12];
    heard(band, bass[i].t, std::max(0.8, bass[i].off - bass[i].t), w);
    const int r = bass[i].key % 12;
    double all = 0;
    for (double x : w) all += x;
    if (all <= 0) continue;
    ++chords;
    ++root[r];
    sevenths += w[(r + 10) % 12] > 0.06 * all && w[(r + 11) % 12] < 0.5 * w[(r + 10) % 12] && w[(r + 4) % 12] > 0.04 * all;
  }
  int best = 0;
  double bestShare = 0;
  for (int t = 0; t < 12; ++t) {
    const double s = root[t] + root[(t + 5) % 12] + root[(t + 7) % 12];
    if (s > bestShare) { bestShare = s; best = t; }
  }
  (void)best;
  const double sh = chords ? bestShare / chords : 0, sv = chords ? double(sevenths) / chords : 0;
  const bool yes = chords >= 12 && sh >= 0.85 && sv >= 0.45;
  if (why) {
    char s[120];
    std::snprintf(s, sizeof s, "%s: %d %% of the bars on I, IV and V, the flat seventh in %d %%", yes ? "blues" : "not blues", int(100 * sh), int(100 * sv));
    *why = s;
  }
  return yes;
}

BassOrnPlan planBassOrn(const std::vector<BassOrnNote>& notes, const std::vector<BassOrnBand>& band, double beatLen, double bar, int style, bool electric, int seed) {
  BassOrnPlan plan;
  plan.shorten.assign(notes.size(), 1.0);
  const double orn = knob("PJ_BASS_ORN", 1), slurs = knob("PJ_BASS_SLURS", 1) * (orn > 0 ? 1.0 : 0.0);
  if (orn <= 0 || notes.size() < 8 || style == 0) return plan;
  // On the grid, or played?
  int grid = 0;
  for (const BassOrnNote& n : notes) grid += std::fabs(n.beat * 12 - std::round(n.beat * 12)) < 0.14 || std::fabs(n.beat * 16 - std::round(n.beat * 16)) < 0.18;
  if (grid < int(0.85 * double(notes.size()))) return plan;
  const bool blues = style == 2;
  plan.blues = blues;
  Rng rng(randomSeed(seed, 8101));
  int graces = 0, rubs = 0, joined = 0, falls = 0, hiccups = 0, shorts = 0;
  double lastOrn = -1e9;
  const double gapMin = 1.9 * beatLen;
  static const int kOpenE[4] = {28, 33, 38, 43};
  for (std::size_t i = 0; i < notes.size(); ++i) {
    const BassOrnNote& n = notes[i];
    if (n.dead) continue;
    const double len = n.off - n.t, ioi = i + 1 < notes.size() ? notes[i + 1].t - n.t : 4 * beatLen, prev = i ? n.t - notes[i - 1].t : 1e9;
    const double pos = n.beat - bar * std::floor(n.beat / bar + 1e-6);
    const int root = rootOf(notes, i, bar), deg = root < 0 ? -1 : ((n.key - root) % 12 + 12) % 12;
    // Slurs: a quick step on one string, from the note before. The eighths' skips, not the walking quarters.
    if (i && !notes[i - 1].dead && slurs > 0 && prev > 0.07 && prev < 0.75 * beatLen && std::abs(n.key - notes[i - 1].key) >= 1 && std::abs(n.key - notes[i - 1].key) <= 2 &&
        n.t - notes[i - 1].off < 0.4 * prev && (plan.orn.empty() || plan.orn.back().t != notes[i - 1].t || plan.orn.back().kind != BassOrn::kSlur) && n.vel <= notes[i - 1].vel + 14) {
      const int lo = std::min(n.key, notes[i - 1].key);
      bool onOne = false;
      for (int o : kOpenE) onOne |= lo >= o && std::max(n.key, notes[i - 1].key) - o <= 8;  // (one string, in the low positions)
      const double pr = (blues ? 0.45 : 0.3) * (pos - std::floor(pos) > 0.1 ? 1.3 : 0.8);
      if (onOne && rng.unit() < slurs * pr) {
        BassOrn o;
        o.t = n.t; o.key = n.key; o.kind = BassOrn::kSlur; o.from = notes[i - 1].key;
        o.secs = electric ? 0.012 : lo < 38 ? 0.028 : 0.018;  // (upright low: the finger slides)
        plan.orn.push_back(o);
        ++joined;
        continue;
      }
    }
    if (ioi < 0.16 || len < 0.12) continue;
    // Blues: the minor third, then the major.
    double w[12] = {};
    if (root >= 0) heard(band, n.t, std::max(0.4, len), w);
    double all = 0;
    for (double x : w) all += x;
    if (blues && deg == 4 && all > 0 && w[(root + 10) % 12] > 0.03 * all && n.t - lastOrn > 0.9 * gapMin && rng.unit() < 0.7 * orn) {
      BassOrn o;
      o.t = n.t; o.key = n.key; o.kind = BassOrn::kGrace; o.from = -1;
      o.wait = std::min(0.3 * ioi, 0.055 + 0.06 * rng.unit());  // (lingered on)
      o.secs = electric ? 0.012 : 0.035;
      plan.orn.push_back(o);
      lastOrn = n.t;
      ++rubs;
      continue;
    }
    // Jazz (and a blues now and then): a half step into the root or the third as the chord arrives.
    const bool arrives = pos < 0.1 && i && n.key % 12 != notes[i - 1].key % 12;
    const bool already = i && std::abs(n.key - notes[i - 1].key) == 1;  // (the line came by half step itself)
    if ((deg == 0 || deg == 3 || deg == 4) && arrives && !already && n.t - lastOrn > 2 * gapMin && rng.unit() < orn * (blues ? 0.12 : 0.17)) {
      BassOrn o;
      o.t = n.t; o.key = n.key; o.kind = BassOrn::kGrace;
      o.from = -1;
      o.wait = 0.018 + 0.015 * rng.unit();
      o.secs = electric ? 0.012 : 0.03 + 0.025 * rng.unit();
      plan.orn.push_back(o);
      lastOrn = n.t;
      ++graces;
      continue;
    }
    // A phrase's end: the note lets go downwards.
    if (i + 1 < notes.size() && ioi > 1.6 * len && ioi - len > 0.6 * beatLen && len > 0.35 && n.t - lastOrn > 4 * gapMin && n.key > 30 && rng.unit() < 0.3 * orn) {
      BassOrn o;
      o.t = n.t; o.key = n.key; o.kind = BassOrn::kFall;
      o.from = -(2 + int(1.99 * rng.unit()));
      o.secs = 0.10 + 0.05 * rng.unit();
      o.at = len - o.secs;
      plan.orn.push_back(o);
      lastOrn = n.t;
      ++falls;
      continue;
    }
    // The hiccup (high up on an upright: closer together).
    if (!blues && electric && n.key >= 34 && ioi > 0.5 * beatLen && len > 0.3 && len < 1.4 && n.t - lastOrn > 8 * gapMin && rng.unit() < 0.10 * orn) {
      BassOrn o;
      o.t = n.t; o.key = n.key; o.kind = BassOrn::kHiccup;
      o.from = rng.unit() < 0.6 ? 1 : 2;
      o.wait = 0.05 + 0.015 * rng.unit();
      o.secs = electric ? 0.010 : 0.022;
      plan.orn.push_back(o);
      lastOrn = n.t;
      ++hiccups;
    }
  }
  // The blues's lengths and time.
  if (blues) {
    const double k = knob("PJ_BLUES_SHORT", 1), q = beatLen;
    const bool slow = q > 0.72;
    if (!slow && k > 0)
      for (std::size_t i = 0; i + 1 < notes.size(); ++i) {
        const double ioi = notes[i + 1].t - notes[i].t, len = notes[i].off - notes[i].t;
        if (ioi < 0.8 * q || ioi > 1.3 * q || len < 0.82 * ioi) continue;  // (a written short one, a held one: as they are)
        plan.shorten[i] = std::max(0.5, 1 - 0.22 * k * (0.8 + 0.4 * rng.unit()));
        ++shorts;
      }
    plan.back = 0.001 * knob("PJ_BLUES_BACK", 8);
  }
  char say[260];
  std::snprintf(say, sizeof say, "%s: %d half steps slid into a chord's note, %d minor thirds into the major, %d steps slurred, %d falls, %d hiccups; %d notes shortened",
                blues ? "a blues" : "jazz", graces, rubs, joined, falls, hiccups, shorts);
  plan.summary = say;
  return plan;
}

}  // namespace pajupilli
