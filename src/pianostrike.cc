#include "pianostrike.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "knob.h"
#include "pianostriketrim_data.h"
#include "pianostriketable.h"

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
double strikeX(int midi, double n) { return pianoMidStrikeAt(midi, strikeOwnX(midi), n); }
}  // namespace

bool strikeTableOn() {
  static const bool k = [] {
    const char* v = std::getenv("PJ_PIANO_STRIKETABLE");
    const char* f = std::getenv("PJ_PIANO_STRIKE");
    return !(v && std::strcmp(v, "flat") == 0) && !(f && *f);
  }();
  return k;
}

double strikeOwnX(int midi) {
  static const double kCommon = knob("PJ_PIANO_STRIKE", 0.125);
  return strikeTableOn() && midi >= 21 && midi <= 108 ? kSteinwayDStrike[midi - 21] : kCommon;
}

bool strikeSetOld() {
  static const bool kOld = [] {
    const char* v = std::getenv("PJ_PIANO_STRIKESET");
    return v && (std::strcmp(v, "old") == 0 || std::strcmp(v, "4") == 0);
  }();
  return kOld;
}

int strikeNLo() {
  static const int k = std::max(2, int(std::lround(knob("PJ_PIANO_STRIKEMIN", kStrikeNLo))));
  return k;
}
int strikeNHi() {
  static const int k = std::max(strikeNLo(), int(std::lround(knob("PJ_PIANO_STRIKEMAX", kStrikeNHi))));
  return k;
}

double strikeClamp(double n) { return std::clamp(n, double(strikeNLo()), double(strikeNHi())); }

double strikeMidOwn() {
  static const double k = [] {
    const double m = knob("PJ_PIANO_MIDSTRIKE", 0), c = strikeClamp(m > 0 ? m : 8);
    return m > 0 || c != 8 ? c : 0.0;
  }();
  return k;
}

std::vector<double> strikeCandidates(double base) {
  std::vector<double> c;
  if (strikeSetOld()) c = {7, 8, 10, 12};
  else
    for (int n = strikeNLo(); n <= strikeNHi(); ++n) c.push_back(n);
  if (std::find(c.begin(), c.end(), base) == c.end() && (strikeSetOld() || base == strikeClamp(base))) c.push_back(base);
  std::sort(c.begin(), c.end());
  return c;
}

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
  if (!strikeSetOld()) base = strikeClamp(base);  // (the range a hard limit: the kept notes and the bowl there too)
  static const double kHyst = knob("PJ_PIANO_STRIKEHYST", 0.02);
  static const bool kStep = knob("PJ_PIANO_STRIKESTEP", 0) != 0;
  static const double kTau = knob("PJ_PIANO_STRIKETAU", 1.5);  // (s: a sounding note's weight falls so with its age)
  const bool oldSet = strikeSetOld();
  // (each key's own place: the piece's (by its key, or PJ_PIANO_MIDSTRIKE), else the grand's own at that key, the Steinway
  // D's (strikeOwnX) as 1/n, held to the range; the candidates the range's and every key's own, each note weighing the
  // range's and its key's own alone)
  const bool pieceBase = base != 8 || oldSet;
  const auto keyBase = [&](int key) { return pieceBase ? base : strikeClamp(std::round(1000 / strikeOwnX(key)) / 1000); };
  const std::vector<double> rangeSet = strikeCandidates(base);
  std::vector<double> cands = rangeSet;
  for (int k = 0; k < 128; ++k)
    if (pianoMidStrikeShare(k) > 0 && std::find(cands.begin(), cands.end(), keyBase(k)) == cands.end()) cands.push_back(keyBase(k));
  std::sort(cands.begin(), cands.end());
  // (PJ_PIANO_STRIKESTEP with the old four: one place along them a change. With 1/5 .. 1/20 a step in n is uneven, 1/5 ->
  // 1/6 the hammer 35 mm along a 1 m string, 1/19 -> 1/20 3 mm, and the low partials' levels (~ n pi x) move by log x: a
  // step is a reach in x, the places within PJ_PIANO_STRIKESTEPRATIO (1.25: 1/8 -> 1/10 or 1/7, as the old four's steps)
  // of the present one, the least rough of them.)
  static const double kStepRatio = knob("PJ_PIANO_STRIKESTEPRATIO", 1.25);
  // (PJ_PIANO_STRIKEPRIOR p: a bowl round the piece's place (1/8 unless chosen by the key), p log2 (n / base)^2 added to
  // the score: with the richness below the score is nearly straight in log n, and would jump from end to end)
  static const double kPrior = knob("PJ_PIANO_STRIKEPRIOR", oldSet ? 0 : kStrikePriorDefault);
  // (the bowl's centre, 1/c: PJ_PIANO_STRIKECENTRE c; 0 (the default): the piece's place when the key chose one
  // (PJ_PIANO_STRIKEMODE), else kStrikeCentreDefault inside the range, clamped to it)
  static const double kCentre = knob("PJ_PIANO_STRIKECENTRE", 0);
  const double centre = kCentre > 0 ? kCentre : base != 8 ? base
                        : std::clamp(kStrikeCentreDefault, double(strikeNLo()), double(strikeNHi()));
  // (PJ_PIANO_STRIKERICH w, the owner 2026-12-07: "some bias in spectral selection should favor the more rich spectra,
  // because those are going to be less favorable from the information point of view, but can still sound more
  // interesting". The roughness alone prefers the places that take partials away (1/5, 1/6: dull, sparse); a place's
  // richness, q = ln (its effective number of partials / the piece's place's), is taken off its relative roughness, w
  // times: w 0.1 lets a place 10 % richer (q 0.1) win over one 1 % less rough.)
  static const double kRich = knob("PJ_PIANO_STRIKERICH", oldSet ? 0 : kStrikeRichDefault);
  static const bool kStats = knob("PJ_PIANO_STRIKESTATS", 0) != 0;  // (the candidates' mean r and q, in the summary)
  struct { std::vector<double> r, q, cr, cq; std::vector<int> cn; int n = 0; } st;
  st.cr.assign(cands.size(), 0.0);
  st.cq.assign(cands.size(), 0.0);
  st.cn.assign(cands.size(), 0);
  st.r.assign(cands.size(), 0.0);
  st.q.assign(cands.size(), 0.0);
  std::vector<StrikeNote> all = allIn;
  std::stable_sort(all.begin(), all.end(), [](const StrikeNote& a, const StrikeNote& b) { return a.on < b.on; });
  const double look = std::clamp(quarter, 0.4, 1.0);
  double cur[128];
  unsigned harmony[128];
  for (int k = 0; k < 128; ++k) cur[k] = keyBase(k), harmony[k] = 0;
  std::map<std::pair<int, long>, float> chosen;  // (this part's notes decided so far)
  int planned = 0, changed = 0, dissonant = 0;
  std::map<double, int> count;
  std::map<char, int> reasons;
  double cost = 0;
  for (size_t i = 0; i < all.size(); ++i) {
    const StrikeNote& me = all[i];
    if (me.part != part || pianoMidStrikeShare(me.key) <= 0) continue;
    ++planned;
    double n = cur[me.key];
    char why = style ? 'h' : 's';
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
          x = strikeX(o.key, c != chosen.end() ? c->second : keyBase(o.key));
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
        why = 'd';
      } else if (sound != harmony[me.key] || harmony[me.key] == 0) {
        // Each partial's roughness against the context, then each candidate's: its partials' amplitudes at that place.
        const Partials p0 = partials(me.key, 0.125);
        double R[24] = {};
        for (const Ctx& c : ctx) {
          const Partials o = partials(c.key, c.x);
          for (int a = 0; a < p0.n; ++a)
            for (int b = 0; b < o.n; ++b) R[a] += c.w * o.a[b] * rough(p0.f[a], o.f[b]);
        }
        // (the candidates' roughness over the piece's place's, r; their spectra's richness, q = ln (the effective number of
        // partials, e^ (their powers' entropy)) over the piece's place's; the score r (1 + prior) - w q)
        const size_t nc = cands.size();
        std::vector<double> raw(nc, 0.0), q(nc, 0.0), score(nc, 0.0);
        const int ci = int(std::find(cands.begin(), cands.end(), n) - cands.begin());
        const double bkey = keyBase(me.key);
        const int bc = int(std::find(cands.begin(), cands.end(), bkey) - cands.begin());
        // (the places this note may take: the range's, its key's own, the one it has)
        std::vector<char> ok(nc);
        for (size_t c = 0; c < nc; ++c)
          ok[c] = cands[c] == bkey || cands[c] == n || std::find(rangeSet.begin(), rangeSet.end(), cands[c]) != rangeSet.end();
        for (size_t c = 0; c < nc; ++c) {
          const Partials p = partials(me.key, strikeX(me.key, cands[c]));
          double h = 0;
          for (int a = 0; a < p.n; ++a) {
            raw[c] += p.a[a] * R[a];
            const double pw = p.a[a] * p.a[a];
            if (pw > 1e-300) h -= pw * std::log(pw);
          }
          q[c] = h;  // (ln of the effective number of partials)
        }
        double best = 1e30, now = 0;
        int bi = 0;
        why = 'z';
        if (raw[bc] > 0) {
          for (size_t c = 0; c < nc; ++c) {
            const double r = raw[c] / raw[bc];
            q[c] -= q[bc] * (c != size_t(bc));
            const double L = std::log2(cands[c] / centre);
            score[c] = r - kRich * (c == size_t(bc) ? 0 : q[c]) + kPrior * L * L;
            if (kStats && ok[c]) st.r[c] += r, st.q[c] += c == size_t(bc) ? 0 : q[c];
          }
          if (kStats) ++st.n;
          for (size_t c = 0; c < nc; ++c) {
            if (cands[c] == n) now = score[c];
            if (!ok[c]) continue;
            // (a step: with the old four the next place along them, with 1/5 .. 1/20 the reach in x)
            if (kStep && !oldSet && std::fabs(std::log(cands[c] / n)) > std::log(kStepRatio) + 1e-9) continue;
            if (score[c] < best) best = score[c], bi = int(c);
          }
          why = cands[bi] == n ? 'b' : 'y';
          if (best < now * (1 - kHyst)) {
            double to = cands[bi];
            if (kStep && oldSet) to = cands[ci + (bi > ci ? 1 : -1)];  // (one step along the candidates towards it)
            if (to != n) ++changed, why = 'c';
            n = to;
          }
          if (kStats) {  // (the place the note takes: its roughness and richness over the piece's place's)
            const int k = int(std::find(cands.begin(), cands.end(), n) - cands.begin());
            st.cr[k] += raw[k] / raw[bc];
            st.cq[k] += k == bc ? 0 : q[k];
            ++st.cn[k];
          }
        }
        cost += 1;
        harmony[me.key] = sound;
      }
    }
    cur[me.key] = n;
    chosen[{me.key, me.tick}] = float(n);
    out.why[{me.key, me.tick}] = why;
    ++count[n];
    ++reasons[why];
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
  // (why the notes have their places)
  {
    static const char* const kWhy[][2] = {{"c", "moved"}, {"b", "kept as the best"}, {"y", "kept within the hysteresis"},
                                          {"d", "kept in a dissonant setting"}, {"h", "kept, the harmony unchanged"},
                                          {"z", "kept, nothing sounding"}, {"s", "no choice by the style"}};
    out.summary += "\n    (why:";
    for (const auto& w : kWhy)
      if (reasons.count(w[0][0])) {
        std::snprintf(b, sizeof b, " %s %d,", w[1], reasons[w[0][0]]);
        out.summary += b;
      }
    out.summary.back() = ')';
  }
  if (kStats && st.n > 0) {
    std::snprintf(b, sizeof b, "\n    (over %d choices, each place's mean roughness / the piece's place's, and q:", st.n);
    out.summary += b;
    for (size_t c = 0; c < cands.size(); ++c) {
      std::snprintf(b, sizeof b, " 1/%g %.3f %+.2f", cands[c], st.r[c] / st.n, st.q[c] / st.n);
      out.summary += b;
    }
    out.summary += ")\n    (the places taken, how often and their mean roughness / the piece's place's and q:";
    for (size_t c = 0; c < cands.size(); ++c)
      if (st.cn[c]) {
        std::snprintf(b, sizeof b, " 1/%g %d %.3f %+.2f", cands[c], st.cn[c], st.cr[c] / st.cn[c], st.cq[c] / st.cn[c]);
        out.summary += b;
      }
    out.summary += ")";
  }
  (void)cost;
  return out;
}

}  // namespace pajupilli
