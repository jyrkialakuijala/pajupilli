#include "pianostrike.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"
#include "pianostriketrim_data.h"

namespace pajupilli {

namespace {
const char* const kNote[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};

// (a plain middle string's stiffness, roughly as the grand's: 1.5e-4 at C3, x 2.8 an octave up)
double stiffness(int midi) { return 1.5e-4 * std::exp2((midi - 48) / 12.0 * 1.5); }

struct Partials {
  int n = 0;
  double f[24], a[24];
};
// A struck string's partials: sin(j pi x) / j^1.5, rolled off over 4 kHz, up to 6 kHz; x 0: no node (another instrument,
// 1 / j); the power 1. (PJ_PIANO_STRIKESCORE 1: only the notches, the comb's nulls from the first on, its shape below and
// between them flat: the places compared by the partials they remove alone, not by the brightness they give.)
Partials partials(int midi, double x) {
  static const bool kNotch = knob("PJ_PIANO_STRIKESCORE", 0) != 0;
  Partials p;
  const double f0 = 440 * std::exp2((midi - 69) / 12.0), B = stiffness(midi);
  double pw = 0;
  for (int j = 1; j <= 24; ++j) {
    const double f = j * f0 * std::sqrt(1 + B * j * j);
    if (f > 6000) break;
    const double comb = x <= 0 ? std::sqrt(double(j))
                        : !kNotch ? std::fabs(std::sin(j * M_PI * x))
                        : j < 0.5 / x ? 1.0 : std::min(1.0, std::fabs(std::sin(j * M_PI * x)) / std::sin(M_PI / 4));
    const double a = comb / std::pow(j, 1.5) * std::exp(-f / 4000);
    p.f[p.n] = f;
    p.a[p.n] = a;
    pw += a * a;
    ++p.n;
  }
  const double g = pw > 0 ? 1 / std::sqrt(pw) : 0;
  for (int j = 0; j < p.n; ++j) p.a[j] *= g;
  return p;
}
// (Plomp and Levelt's curve as Sethares fits it: two partials' roughness per amplitude product)
double rough(double f1, double f2) {
  const double lo = std::min(f1, f2), d = std::fabs(f1 - f2), s = 0.24 / (0.0207 * lo + 18.96);
  return std::exp(-3.5 * s * d) - std::exp(-5.75 * s * d);
}
double strikeX(int midi, double n) { return pianoMidStrikeAt(midi, 0.125, n); }
}  // namespace

double strikeRoughness(int key, double n, const std::vector<std::pair<int, double>>& context) {
  const Partials me = partials(key, strikeX(key, n));
  double r = 0;
  for (const auto& [k, w] : context) {
    const Partials o = partials(k, 0.125);
    for (int i = 0; i < me.n; ++i)
      for (int j = 0; j < o.n; ++j) r += w * me.a[i] * o.a[j] * rough(me.f[i], o.f[j]);
  }
  return r;
}

PieceStrike choosePieceStrike(const std::vector<StrikeNote>& all) {
  PieceStrike out;
  double hist[12] = {}, total = 0;
  for (const StrikeNote& n : all) {
    const double d = std::clamp(n.off - n.on, 0.0, 2.0);
    hist[((n.key % 12) + 12) % 12] += d;
    total += d;
  }
  if (total <= 0) { out.why = "no notes"; return out; }
  static const double maj[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
  static const double min[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
  double best[2] = {-2, -2};
  int tonic[2] = {0, 0};
  for (int m = 0; m < 2; ++m)
    for (int t = 0; t < 12; ++t) {
      double sxy = 0, sx = 0, sy = 0, sxx = 0, syy = 0;
      for (int i = 0; i < 12; ++i) {
        const double x = hist[(t + i) % 12], y = m ? min[i] : maj[i];
        sxy += x * y; sx += x; sy += y; sxx += x * x; syy += y * y;
      }
      const double r = (12 * sxy - sx * sy) / std::sqrt(std::max((12 * sxx - sx * sx) * (12 * syy - sy * sy), 1e-30));
      if (r > best[m]) { best[m] = r; tonic[m] = t; }
    }
  static const double kMargin = knob("PJ_PIANO_STRIKEMARGIN", 0.03);
  static const double kMinor = knob("PJ_PIANO_STRIKEMINOR", 10), kMajor = knob("PJ_PIANO_STRIKEMAJOR", 8);
  const int mode = best[1] > best[0] ? 1 : 0, t = tonic[mode];
  // (the thirds over the tonic: how long the minor and the major third sound)
  const double m3 = hist[(t + 3) % 12], M3 = hist[(t + 4) % 12];
  const double fit = best[mode], lead = std::fabs(best[1] - best[0]);
  const bool thirdsAgree = mode ? m3 > M3 : M3 > m3;
  char b[256];
  std::snprintf(b, sizeof b, "%s %s (major r %.2f at %s, minor %.2f at %s; the minor third %.0f %% of the thirds)", kNote[t],
                mode ? "minor" : "major", best[0], kNote[tonic[0]], best[1], kNote[tonic[1]], 100 * m3 / std::max(1e-9, m3 + M3));
  out.why = b;
  if (fit < 0.5 || lead < kMargin || !thirdsAgree) {
    out.n = 8;
    out.why += fit < 0.5 ? ": no clear key" : lead < kMargin ? ": the mode unclear" : ": the thirds against the mode";
    out.why += ", the grand's own 1/8";
    return out;
  }
  out.n = mode ? kMinor : kMajor;
  std::snprintf(b, sizeof b, ": 1/%g in the middle", out.n);
  out.why += b;
  return out;
}

NoteStrikes planNoteStrikes(const std::vector<StrikeNote>& allIn, int part, double base, bool style, double quarter) {
  NoteStrikes out;
  static const double kHyst = knob("PJ_PIANO_STRIKEHYST", 0.02);
  static const bool kStep = knob("PJ_PIANO_STRIKESTEP", 0) != 0;
  static const double kTau = knob("PJ_PIANO_STRIKETAU", 1.5);  // (s: a sounding note's weight falls so with its age)
  std::vector<double> cands = {7, 8, 10, 12};
  if (std::find(cands.begin(), cands.end(), base) == cands.end()) cands.push_back(base);
  std::sort(cands.begin(), cands.end());
  std::vector<StrikeNote> all = allIn;
  std::stable_sort(all.begin(), all.end(), [](const StrikeNote& a, const StrikeNote& b) { return a.on < b.on; });
  const double look = std::clamp(quarter, 0.4, 1.0);
  double cur[128];
  unsigned harmony[128];
  for (int k = 0; k < 128; ++k) cur[k] = base, harmony[k] = 0;
  std::map<std::pair<int, long>, float> chosen;  // (this part's notes decided so far)
  int planned = 0, changed = 0, dissonant = 0;
  std::map<double, int> count;
  double cost = 0;
  for (size_t i = 0; i < all.size(); ++i) {
    const StrikeNote& me = all[i];
    if (me.part != part || pianoMidStrikeShare(me.key) <= 0) continue;
    ++planned;
    double n = cur[me.key];
    if (style) {
      // The context: the notes sounding at its start (and struck with it), those coming next.
      struct Ctx { int key; double w; double x; };
      std::vector<Ctx> ctx;
      unsigned pcs = 1u << (me.key % 12), sound = 0;
      const auto upper = std::upper_bound(all.begin(), all.end(), me.on + look, [](double t, const StrikeNote& a) { return t < a.on; });
      for (auto it = upper; it != all.begin();) {
        --it;
        const StrikeNote& o = *it;
        if (o.on < me.on - 8) break;
        if (&o == &me || (o.key == me.key && o.part == me.part && o.on == me.on)) continue;
        const double vel = std::pow(std::max(1, o.vel) / 80.0, 1.2);
        double w;
        if (o.on <= me.on + 0.03) {
          if (o.off <= me.on) continue;
          w = vel * std::exp(-std::max(0.0, me.on - o.on) / kTau);
          if (w > 0.25) pcs |= 1u << (o.key % 12), sound |= 1u << (o.key % 12);
        } else {
          w = 0.5 * vel * std::exp(-(o.on - me.on) / look);
        }
        double x = 0;
        if (o.part == part) {
          auto c = chosen.find({o.key, o.tick});
          x = strikeX(o.key, c != chosen.end() ? c->second : base);
        }
        ctx.push_back({o.key, w, x});
      }
      // (the setting consonant: no second, seventh or tritone among its pitch classes)
      bool consonant = true;
      for (int a = 0; a < 12 && consonant; ++a)
        for (int b = a + 1; b < 12 && consonant; ++b)
          if ((pcs >> a & 1) && (pcs >> b & 1)) {
            const int ic = std::min(b - a, 12 - (b - a));
            if (ic == 1 || ic == 2 || ic == 6) consonant = false;
          }
      if (!consonant) {
        ++dissonant;
      } else if (sound != harmony[me.key] || harmony[me.key] == 0) {
        // Each partial's roughness against the context, then each candidate's: its partials' amplitudes at that place.
        const Partials p0 = partials(me.key, 0.125);
        double R[24] = {};
        for (const Ctx& c : ctx) {
          const Partials o = partials(c.key, c.x);
          for (int a = 0; a < p0.n; ++a)
            for (int b = 0; b < o.n; ++b) R[a] += c.w * o.a[b] * rough(p0.f[a], o.f[b]);
        }
        double score[8] = {}, best = 1e30, now = 0;
        int bi = 0;
        for (size_t c = 0; c < cands.size(); ++c) {
          const Partials p = partials(me.key, strikeX(me.key, cands[c]));
          for (int a = 0; a < p.n; ++a) score[c] += p.a[a] * R[a];
          if (score[c] < best) best = score[c], bi = int(c);
          if (cands[c] == n) now = score[c];
        }
        if (best < now * (1 - kHyst)) {
          double to = cands[bi];
          if (kStep) {  // (one step along the candidates towards it)
            const int ci = int(std::find(cands.begin(), cands.end(), n) - cands.begin());
            to = cands[ci + (bi > ci ? 1 : -1)];
          }
          if (to != n) ++changed;
          n = to;
        }
        cost += 1;
        harmony[me.key] = sound;
      }
    }
    cur[me.key] = n;
    chosen[{me.key, me.tick}] = float(n);
    ++count[n];
  }
  out.at = chosen;
  char b[160];
  std::snprintf(b, sizeof b, "%d notes in the middle, %d changes of place (%d in a dissonant setting kept)%s:", planned, changed, dissonant,
                style ? "" : ", none by the style (jazz, blues, rock)");
  out.summary = b;
  for (const auto& [n, c] : count) {
    std::snprintf(b, sizeof b, " 1/%g %d", n, c);
    out.summary += b;
  }
  (void)cost;
  return out;
}

}  // namespace pajupilli
