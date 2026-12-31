// The singer's resonance aims: src/sing_formant.h.
#include "sing_formant.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <thread>

#include "jazzsinger.h"
#include "lyrics.h"
#include "singerformant_data.h"

namespace pajupilli {

namespace {

// (a knob of the environment, read by its user once)
double knobD(const char* name, double def) {
  const char* e = std::getenv(name);
  return e && *e ? std::atof(e) : def;
}

constexpr int kN = kSingerFormantSteps;
constexpr double kFs = 48000;

bool throatOn(const std::string&) { return singerThroatOn(); }  // (the classical schools': JazzSinger::throat)

// (a table's value at the shape s, between its steps)
float at(const float* v, float s) {
  if (s <= kSingerFormantS[0]) return v[0];
  for (int j = 1; j < kN; ++j)
    if (s <= kSingerFormantS[j]) {
      const float u = (s - kSingerFormantS[j - 1]) / (kSingerFormantS[j] - kSingerFormantS[j - 1]);
      return v[j - 1] + u * (v[j] - v[j - 1]);
    }
  return v[kN - 1];
}

// A man's passaggio begins here (the key from which the second partial's crossing of the first resonance is taken
// from above: the cover): basses about A3, baritones B3, tenors D4. A woman's voice: none (-1).
int passaggioOf(const std::string& voice) {
  if (voice == "profondo") return 55;
  if (voice == "bass") return 57;
  if (voice == "baritone") return 59;
  if (voice == "tenor") return 62;
  return -1;
}

// One voice's plan: for each vowel and key the mouth's shape (in kSingerFormantS's unit), or none: the singer's own.
// A vowel: the sound as the vowels' practice numbers it (puhuja's sound, + 100: nasal); a note with no word's
// sound (a vocalise, a syllable of the singer's own) goes by its vowel's letter, to the first sound of that letter.
struct Plan {
  static constexpr float kOwn = -9;  // (no shape of the plan's: as the singer has it)
  bool have = false;
  int lo = 0, hi = -1;
  std::map<int, std::vector<float>> shape, step;
  // (the evenness's second lever: where no shape of the mouth takes a key's ring down to its neighbours', the
  // source darkened by this much (dB of Expr::tilt, the shelf over 1.2 kHz): the breath and the folds' closure
  // eased on that note, as a singer takes the edge off a note that rings out of the line)
  std::map<int, std::vector<float>> dark;
  std::map<int, std::vector<const float*>> first;  // (each key's first resonance over the shapes: SingerFormantRow::f1)
  std::map<char, int> byCode;
  // The shape for a vowel on a key, given the singer's own at this moment: the plan's outright where it lies well
  // off the singer's practised own; where it is a small step from it, that step from the singer's own now (a short
  // note's mouth is less open than a long note's middle, which the practice sang).
  float shapeAt(int sig, char code, double key, float own) const {
    if (!have) return own;
    auto it = shape.find(sig);
    if (it == shape.end() && sig < 0) {
      auto c = byCode.find(code);
      if (c != byCode.end()) it = shape.find(c->second);
    }
    if (it == shape.end() || it->second.empty()) return own;
    const size_t k = size_t(std::clamp(int(std::lround(key)), lo, hi) - lo);  // (the nearest key's: a note's own, not a glide's)
    const float v = it->second[k];
    return v == kOwn ? own + step.find(it->first)->second[k] : v;
  }
  float darkAt(int sig, char code, double key) const {
    if (!have) return 0;
    auto it = dark.find(sig);
    if (it == dark.end() && sig < 0) {
      auto c = byCode.find(code);
      if (c != byCode.end()) it = dark.find(c->second);
    }
    if (it == dark.end() || it->second.empty()) return 0;
    return it->second[size_t(std::clamp(int(std::lround(key)), lo, hi) - lo)];
  }
};

Plan makePlan(const std::string& voice) {
  static const double kKeep = knobD("PJ_SINGER_FTUNE_KEEP", 1.0), kRange = knobD("PJ_SINGER_FTUNE_RANGE", 0.10);
  static const double kEven = knobD("PJ_SINGER_FTUNE_EVEN", 0.5), kRing = knobD("PJ_SINGER_FTUNE_RING", 0.1);
  static const double kVowel = knobD("PJ_SINGER_FTUNE_VOWEL", 0.0), kLevel = knobD("PJ_SINGER_FTUNE_LEVEL", 0.05);
  static const double kOver = knobD("PJ_SINGER_FTUNE_OVER", 1.03), kRule = knobD("PJ_SINGER_FTUNE_RULE", 4.0);
  static const double kSmooth = knobD("PJ_SINGER_FTUNE_SMOOTH", 2.0), kMove = knobD("PJ_SINGER_FTUNE_MOVE", 0.5);
  static const double kPitch = knobD("PJ_SINGER_FTUNE_PITCH", 1.0), kZone = knobD("PJ_SINGER_FTUNE_ZONE", 2.0);
  static const bool kLog = knobD("PJ_SINGER_FTUNE_LOG", 0) > 0;
  Plan pl;
  const int throat = throatOn(voice) ? 1 : 0, pass = passaggioOf(voice);
  int moved = 0, stepped = 0, keys = 0, other = 0, darkened = 0;
  double most = 0;
  std::vector<int> sigs;  // (the table's vowels, in its order)
  for (const SingerFormantRow& r : kSingerFormant) {
    if (!r.voice[0]) break;
    if (voice != r.voice) continue;
    if (r.throat != throat) { ++other; continue; }
    if (std::find(sigs.begin(), sigs.end(), r.sig) == sigs.end()) {
      sigs.push_back(r.sig);
      if (r.code && !pl.byCode.count(r.code)) pl.byCode[r.code] = r.sig;
    }
  }
  for (int sig : sigs) {
    std::vector<const SingerFormantRow*> rows;
    for (const SingerFormantRow& r : kSingerFormant) {
      if (!r.voice[0]) break;
      if (voice == r.voice && r.sig == sig && r.throat == throat) rows.push_back(&r);
    }
    if (rows.empty()) continue;
    std::sort(rows.begin(), rows.end(), [](const SingerFormantRow* a, const SingerFormantRow* b) { return a->key < b->key; });
    const int n = int(rows.size());
    if (!pl.have) pl.have = true, pl.lo = rows.front()->key, pl.hi = rows.back()->key;
    if (rows.front()->key != pl.lo || rows.back()->key != pl.hi || n != pl.hi - pl.lo + 1) continue;  // (a broken table: this vowel as it is)
    for (const SingerFormantRow* r : rows) pl.first[sig].push_back(r->f1);
    // (the level the row runs at: the median of the singer's own shape's over the keys)
    std::vector<float> own(size_t(n), 0.0f);
    for (int k = 0; k < n; ++k) own[size_t(k)] = at(rows[size_t(k)]->db, rows[size_t(k)]->open);
    std::vector<float> sorted = own;
    std::sort(sorted.begin(), sorted.end());
    const double ref = sorted[size_t(n / 2)];
    // (the evenness (PJ_SINGER_EVEN, the plan when the aims are off): each key's own level and ring against
    // their trends over the keys, a running median of five keys and then a mean of three: a key that blooms over
    // its neighbours is the one the singer sings otherwise)
    const bool evenMode = evenOn() && !(knobD("PJ_SINGER_FTUNE", 0) > 0);
    std::vector<double> ringTrend(size_t(n), 0.0), levelTrend(size_t(n), 0.0);
    if (evenMode) {
      std::vector<double> ownRing(static_cast<size_t>(n)), medR(static_cast<size_t>(n)), medL(static_cast<size_t>(n));
      for (int k = 0; k < n; ++k) ownRing[size_t(k)] = at(rows[size_t(k)]->ring, rows[size_t(k)]->open);
      for (int k = 0; k < n; ++k) {
        std::vector<double> wr, wl;
        for (int q = std::max(0, k - 2); q <= std::min(n - 1, k + 2); ++q) wr.push_back(ownRing[size_t(q)]), wl.push_back(own[size_t(q)]);
        std::sort(wr.begin(), wr.end()), std::sort(wl.begin(), wl.end());
        medR[size_t(k)] = wr[wr.size() / 2], medL[size_t(k)] = wl[wl.size() / 2];
      }
      for (int k = 0; k < n; ++k) {
        double r = 0, l = 0;
        int c = 0;
        for (int q = std::max(0, k - 1); q <= std::min(n - 1, k + 1); ++q) r += medR[size_t(q)], l += medL[size_t(q)], ++c;
        ringTrend[size_t(k)] = r / c, levelTrend[size_t(k)] = l / c;
      }
    }
    static const double kEvenRing = knobD("PJ_SINGER_EVEN_RING", 0.15), kEvenDark = knobD("PJ_SINGER_EVEN_DARK", 1.0);
    static const double kEvenLevel = knobD("PJ_SINGER_EVEN_LEVEL", 0.04);
    // (each key's steps' own cost)
    std::vector<double> node(size_t(n * kN), 1e9), goal(size_t(n), 0.0);
    for (int k = 0; k < n; ++k) {
      const SingerFormantRow& r = *rows[size_t(k)];
      const double f0 = 440 * std::exp2((r.key - 69) / 12.0);
      const double fOwn = at(r.f1, r.open), fVowel = r.f1[3], ringOwn = at(r.ring, r.open);
      // (the vowel's own first resonance: the singer's shape's, PJ_SINGER_FTUNE_VOWEL of the way to the vowel's
      // with the mouth not opened towards "ah" at all)
      const double g = fOwn > 0 && fVowel > 0 ? fOwn * std::pow(fVowel / fOwn, kVowel) : fOwn;
      goal[size_t(k)] = g;
      for (int j = 0; j < kN; ++j) {
        const double f1 = r.f1[j];
        if (f1 <= 0 || g <= 0 || r.db[j] < -150) continue;
        const double d = std::log(f1 / g) / kRange;
        double cost = kKeep * d * d - kRing * (r.ring[j] - ringOwn) + kLevel * (r.db[j] - ref) * (r.db[j] - ref);
        if (evenMode) {
          // (no ring sought: the ring over its trend costs (PJ_SINGER_EVEN_RING a dB squared), under it
          // PJ_SINGER_EVEN_DARK of that; the level off its trend PJ_SINGER_EVEN_LEVEL. 0.15 and 1.0 (darker as dear
          // as brighter: a key darkened cheaply leaves the next one standing out) scored best over the nine voices,
          // 2026-12-13, VocalResonance.md)
          const double over = r.ring[j] - ringTrend[size_t(k)], lv = r.db[j] - levelTrend[size_t(k)];
          cost = kKeep * d * d + kEvenRing * (over > 0 ? 1.0 : kEvenDark) * over * over + kEvenLevel * lv * lv;
        }
        // (the first resonance not under the pitch: R1:f0, the women's upper notes)
        if (f1 < kOver * f0) cost += kRule * std::pow(std::log(kOver * f0 / f1) / 0.1, 2);
        // (... and the pitch not just under it, where this voice's folds are pulled flat and the fundamental drowns
        // the rest, unless the practice heard the note hold there: the cents below)
        if (f1 > 0.97 * f0 && f1 < 1.15 * f0) cost += kZone;
        // (the pitch held: a note that came out off its key in the practice, 8 cents a unit, or with no clear pitch)
        cost += kPitch * std::min(25.0, std::pow(r.cents[j] / 8.0, 2));
        // (a shape left as the singer has it costs nothing; one moved, a little: no fiddling for a tenth of a dB)
        if (std::fabs(kSingerFormantS[j] - r.open) > 0.1f) cost += kMove;
        // (a man's passaggio: once the second partial has come to within a sixth under the vowel's first resonance,
        // the resonance is not kept at it or over it up to the next partial's reach: it falls under, the cover)
        if (pass >= 0 && r.key >= pass && 2 * f0 > 0.84 * g && f1 > 0.96 * 2 * f0 && f1 < 1.3 * 2 * f0) cost += kRule;
        node[size_t(k * kN + j)] = cost;
      }
    }
    // (the path: a key's level against its neighbour's, the shape not jumping about)
    std::vector<double> best(size_t(n * kN), 1e18);
    std::vector<int> from(size_t(n * kN), 0);
    for (int j = 0; j < kN; ++j) best[size_t(j)] = node[size_t(j)];
    for (int k = 1; k < n; ++k)
      for (int j = 0; j < kN; ++j) {
        if (node[size_t(k * kN + j)] >= 1e9) continue;
        for (int i = 0; i < kN; ++i) {
          if (best[size_t((k - 1) * kN + i)] >= 1e17) continue;
          const double dl = rows[size_t(k)]->db[j] - rows[size_t(k - 1)]->db[i], ds = kSingerFormantS[j] - kSingerFormantS[i];
          const double v = best[size_t((k - 1) * kN + i)] + kEven * dl * dl + kSmooth * ds * ds + node[size_t(k * kN + j)];
          if (v < best[size_t(k * kN + j)]) best[size_t(k * kN + j)] = v, from[size_t(k * kN + j)] = i;
        }
      }
    int j = 0;
    for (int i = 1; i < kN; ++i)
      if (best[size_t((n - 1) * kN + i)] < best[size_t((n - 1) * kN + j)]) j = i;
    if (best[size_t((n - 1) * kN + j)] >= 1e17) continue;
    std::vector<float>& out = pl.shape[sig];
    std::vector<float>& small = pl.step[sig];
    out.assign(size_t(n), Plan::kOwn);
    small.assign(size_t(n), 0.0f);
    std::vector<double> chosenRing(size_t(n), 0.0);
    for (int k = n - 1; k >= 0; --k) {
      const SingerFormantRow& r = *rows[size_t(k)];
      // (well off the singer's own shape: the plan's outright; a step beside it: that step. But the singer opens
      // the mouth through a long note, from a quarter less at its ends to the practised middle: where a shape on
      // that way pulls the pitch off or has the pitch just under the first resonance, the plan's outright as well,
      // so that the note does not pass through it)
      const float d = kSingerFormantS[j] - r.open;
      const bool mv = std::fabs(d) > 0.02f;
      bool hazard = false;
      {
        const double f0 = 440 * std::exp2((r.key - 69) / 12.0);
        for (int q = 0; q < kN; ++q)
          if (kSingerFormantS[q] >= r.open - 0.3f && kSingerFormantS[q] <= r.open + 0.02f)
            hazard = hazard || std::fabs(r.cents[q]) > 12 || (r.f1[q] > 0.97 * f0 && r.f1[q] < 1.15 * f0);
      }
      chosenRing[size_t(k)] = r.ring[j];
      if (std::fabs(d) > 0.1f || hazard) out[size_t(k)] = kSingerFormantS[j];
      else if (mv) small[size_t(k)] = d, ++stepped, --moved;
      ++keys;
      if (mv || hazard) ++moved, most = std::max(most, double(std::fabs(std::log(r.f1[j] / std::max(1.0f, at(r.f1, r.open))))));
      if (kLog)
        std::fprintf(stderr, "ftune: %s %d %c key %d f0 %.0f: own shape %.2f F1 %.0f level %.1f ring %.1f; the vowel's aim %.0f; chosen %.2f F1 %.0f F2 %.0f level %.1f ring %.1f\n",
                     voice.c_str(), sig, r.code ? r.code : '?', r.key, 440 * std::exp2((r.key - 69) / 12.0), r.open, at(r.f1, r.open), own[size_t(k)], at(r.ring, r.open), goal[size_t(k)],
                     kSingerFormantS[j], r.f1[j], r.f2[j], r.db[j], r.ring[j]);
      j = from[size_t(k * kN + j)];
    }
    if (evenMode) {
      // (the ring left over the chosen shapes' own trend (a running median of five keys, then a mean of three, as
      // tools/evenness.py judges it) by more than PJ_SINGER_EVEN_TILT_SLACK, 1 dB: that much taken off with the
      // source's tilt, PJ_SINGER_EVEN_TILT_RING, 0.8, dB of ring a dB of tilt, at most PJ_SINGER_EVEN_TILT_MOST, 6 dB)
      static const double kSlack = knobD("PJ_SINGER_EVEN_TILT_SLACK", 1.0), kPer = knobD("PJ_SINGER_EVEN_TILT_RING", 0.8);
      static const double kMost = knobD("PJ_SINGER_EVEN_TILT_MOST", 6.0);
      std::vector<double> med(static_cast<size_t>(n), 0.0), trend(static_cast<size_t>(n), 0.0);
      for (int k = 0; k < n; ++k) {
        std::vector<double> w;
        for (int q = std::max(0, k - 2); q <= std::min(n - 1, k + 2); ++q) w.push_back(chosenRing[size_t(q)]);
        std::sort(w.begin(), w.end());
        med[size_t(k)] = w[w.size() / 2];
      }
      for (int k = 0; k < n; ++k) {
        double t = 0;
        int c = 0;
        for (int q = std::max(0, k - 1); q <= std::min(n - 1, k + 1); ++q) t += med[size_t(q)], ++c;
        trend[size_t(k)] = t / c;
      }
      std::vector<float>& dk = pl.dark[sig];
      dk.assign(size_t(n), 0.0f);
      for (int k = 0; k < n; ++k) {
        const double over = chosenRing[size_t(k)] - trend[size_t(k)] - kSlack;
        if (over > 0) dk[size_t(k)] = float(std::min(kMost, over / kPer)), ++darkened;
      }
    }
  }
  if (pl.have)
    std::fprintf(stderr, "  (the resonance %s: %s's first resonance placed against the partials by the practised table: the mouth's shape moved on %d of %d vowels and keys and a small step on %d more, the resonance by %.0f %% at most; the source darkened on %d)\n",
                 knobD("PJ_SINGER_FTUNE", 0) > 0 ? "aims, PJ_SINGER_FTUNE" : "kept even, PJ_SINGER_EVEN", voice.c_str(), moved, keys, stepped, 100 * (std::exp(most) - 1), darkened);
  else
    std::fprintf(stderr, "  (the resonance aims, PJ_SINGER_FTUNE: none for %s: not practised with the throat %s%s; ./pajupilli -singer-formants)\n", voice.c_str(), throat ? "on" : "off",
                 other ? ", only with the other" : "");
  return pl;
}

const Plan& planOf(const char* voice) {
  static std::mutex m;
  static std::map<std::string, Plan> plans;
  std::lock_guard<std::mutex> lock(m);
  auto it = plans.find(voice);
  if (it == plans.end()) it = plans.emplace(voice, makePlan(voice)).first;
  return it->second;
}

// (a two-pole low or high pass, for the practice's bands)
struct Pole2 {
  double b0, b1, b2, a1, a2, z1 = 0, z2 = 0;
  Pole2(double fc, bool high) {
    const double w = 2 * M_PI * fc / kFs, c = std::cos(w), al = std::sin(w) / std::sqrt(2.0), a0 = 1 + al;
    b0 = (high ? (1 + c) / 2 : (1 - c) / 2) / a0, b1 = (high ? -(1 + c) : (1 - c)) / a0, b2 = b0;
    a1 = -2 * c / a0, a2 = (1 - al) / a0;
  }
  double run(double x) {
    const double y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2, z2 = b2 * x - a2 * y;
    return y;
  }
};

// A sung note's level (dB) and ring (the sound of 2-4 kHz against that under 2 kHz, dB) over i0 .. i1.
bool levelAndRing(const std::vector<float>& pcm, size_t i0, size_t i1, float* db, float* ringDb) {
  if (i1 > pcm.size() || i1 < i0 + 9600) return false;
  Pole2 lowA(2000, false), lowB(2000, false), hiA(2000, true), hiB(2000, true), topA(4000, false), topB(4000, false);
  double all = 0, low = 0, ring = 0;
  const size_t warm = std::min<size_t>(i0, 2400);
  for (size_t i = i0 - warm; i < i1; ++i) {
    const double x = pcm[i], l = lowB.run(lowA.run(x)), h = topB.run(topA.run(hiB.run(hiA.run(x))));
    if (i >= i0) all += x * x, low += l * l, ring += h * h;
  }
  *db = float(10 * std::log10(all / double(i1 - i0) + 1e-20));
  *ringDb = float(10 * std::log10((ring + 1e-20) / (low + 1e-20)));
  return true;
}

// How far off its key a sung note is over i0 .. i1 (cents): the lag at which the sound agrees best with itself.
bool centsOff(const std::vector<float>& pcm, size_t i0, size_t i1, int key, float* off) {
  const double period = kFs / (440 * std::exp2((key - 69) / 12.0));
  const int l0 = int(period * 0.74), l1 = int(period * 1.35) + 1;
  if (i1 > pcm.size() || i1 < i0 + size_t(3 * l1)) return false;
  std::vector<double> r(size_t(l1 - l0 + 1), 0.0);
  for (int lag = l0; lag <= l1; ++lag) {
    double sum = 0, e1 = 0, e2 = 0;
    for (size_t i = i0; i + size_t(lag) < i1; ++i) sum += double(pcm[i]) * pcm[i + size_t(lag)], e1 += double(pcm[i]) * pcm[i], e2 += double(pcm[i + size_t(lag)]) * pcm[i + size_t(lag)];
    r[size_t(lag - l0)] = sum / std::sqrt(e1 * e2 + 1e-30);
  }
  int best = 1;
  for (int q = 1; q + 1 < int(r.size()); ++q)
    if (r[size_t(q)] > r[size_t(best)]) best = q;
  if (best <= 1 || best + 2 >= int(r.size()) || r[size_t(best)] < 0.5) return false;
  const double den = r[size_t(best - 1)] - 2 * r[size_t(best)] + r[size_t(best + 1)];
  const double lag = l0 + best + (std::fabs(den) > 1e-12 ? 0.5 * (r[size_t(best - 1)] - r[size_t(best + 1)]) / den : 0.0);
  *off = float(1200 * std::log2(period / lag));
  return true;
}

}  // namespace

bool evenOn() {
  static const bool on = knobD("PJ_SINGER_EVEN", 1) > 0;
  return on;
}

bool formantTuneOn() {
  // (the aims off by default since 2026-12-13: the owner, Après un rêve's mezzo, the voice alone with and without:
  // "B better" (without); its tests expected it off. PJ_SINGER_FTUNE=1: on. The evenness, PJ_SINGER_EVEN, plans
  // through the same table when the aims are off)
  static const bool on = knobD("PJ_SINGER_FTUNE", 0) > 0 || evenOn();
  return on;
}

void formantFrame(FormantAim* a, const char* voice, double key, int sig, char nucleus, double prevKey, int prevSig, char prevNucleus, double tin, bool classical, puhuja::Synth::Expr* e, double loudDb) {
  if (a && a->force) {
    e->open = std::max(a->s, 0.0f), e->cover = std::max(-a->s, 0.0f);
    return;
  }
  if (a && a->record) {
    if (tin >= 0.3 && tin <= 0.8) a->seenSum += e->open, ++a->seenN, a->seenOpen = a->seenSum / float(a->seenN);  // (over the stretch the practice measures)
    return;
  }
  if (!formantTuneOn() || !classical) return;
  static const bool kAims = knobD("PJ_SINGER_FTUNE", 0) > 0;
  float kAmount = kAims ? float(std::min(1.0, knobD("PJ_SINGER_FTUNE", 0))) : float(std::min(1.0, knobD("PJ_SINGER_EVEN", 1)));
  // (the evenness let go at a fortissimo: from PJ_SINGER_EVEN_FFF, 8, dB over the voice's mezzo forte to 6 dB
  // more the bloom is the sound wanted (a choir's fff), not the beginner's)
  if (!kAims) {
    static const double kFff = knobD("PJ_SINGER_EVEN_FFF", 8);
    kAmount *= float(std::clamp(1 - (loudDb - kFff) / 6, 0.0, 1.0));
    if (kAmount <= 0) return;
  }
  static const double kEase = knobD("PJ_SINGER_FTUNE_EASE_MS", 90) * 1e-3;
  const Plan& pl = planOf(voice);
  if (!pl.have) return;
  // (the shape: the plan's for this vowel and key where it has one, else the singer's own; from the note before's
  // over the first PJ_SINGER_FTUNE_EASE_MS, 90: the jaw and the lips take their time. The plan's shape stands for
  // the whole note: the opening the singer gives a long note's middle is in the practised shape already.)
  const float own = e->open;
  {
    // (the source's darkening for this key, eased in from the note before's as the shape is)
    float dk = pl.darkAt(sig, nucleus, key);
    if (prevKey >= 0 && tin < kEase) {
      const float before = pl.darkAt(prevSig, prevNucleus, prevKey), u = float(std::max(0.0, tin) / kEase);
      dk = before + (dk - before) * u * u * (3 - 2 * u);
    }
    e->tilt -= kAmount * dk;
  }
  float cur = pl.shapeAt(sig, nucleus, key, own);
  if (prevKey >= 0 && tin < kEase) {
    const float before = pl.shapeAt(prevSig, prevNucleus, prevKey, own), u = float(std::max(0.0, tin) / kEase);
    cur = before + (cur - before) * u * u * (3 - 2 * u);
  }
  if (cur == own) return;
  const float s = std::clamp(own + kAmount * (cur - own), -1.0f, 1.0f);
  e->open = std::max(s, 0.0f), e->cover = std::max(-s, 0.0f);
}

float firstResonance(const char* voice, double key, int sig, char nucleus, float s) {
  const Plan& pl = planOf(voice);
  auto it = pl.first.find(sig);
  if (it == pl.first.end() && sig < 0)
    if (auto c = pl.byCode.find(nucleus); c != pl.byCode.end()) it = pl.first.find(c->second);
  if (!pl.have || it == pl.first.end()) return 0;
  return at(it->second[size_t(std::clamp(int(std::lround(key)), pl.lo, pl.hi) - pl.lo)], s);
}

int tractResonances(const std::vector<float>& areas, double lengthCm, double* hz, int most) {
  // (as the coach's transfer function: series loss by viscosity x 1.6 for the heat's, the walls a mass, a
  // resistance and a spring per area (Ishizaka et al. 1975's order), a piston in a baffle at the lips)
  const double rho = 0.00113, c = 35000.0;
  const int n = int(areas.size());
  if (n < 2 || lengthCm <= 0) return 0;
  const double dx = lengthCm / n;
  typedef std::complex<double> cd;
  std::vector<double> db;
  const double f0 = 50, df = 5;
  for (double f = f0; f < 5500; f += df) {
    const double w = 2 * M_PI * f;
    cd A = 1, B = 0, C = 0, D = 1;
    for (int k = 0; k < n; ++k) {
      const double a = std::max(double(areas[size_t(k)]), 1e-3), r = std::sqrt(a / M_PI), S = 2 * M_PI * r;
      const double R = 1.6 * S / (a * a) * std::sqrt(w * rho * 1.86e-4 / 2);
      const cd Yw = S / cd(1600.0, w * 1.5 - 3.0e5 / w);
      const cd Z(R, w * rho / a), Y = cd(0, w * a / (rho * c * c)) + Yw;
      const cd g = std::sqrt(Z * Y), Z0 = std::sqrt(Z / Y), ch = std::cosh(g * dx), sh = std::sinh(g * dx);
      const cd a12 = Z0 * sh, a21 = sh / Z0;
      const cd nA = A * ch + B * a21, nB = A * a12 + B * ch, nC = C * ch + D * a21, nD = C * a12 + D * ch;
      A = nA, B = nB, C = nC, D = nD;
    }
    const double aL = std::max(double(areas.back()), 1e-3), ka = w * std::sqrt(aL / M_PI) / c;
    const cd Zr = rho * c / aL * cd(ka * ka / 2, 8 * ka / (3 * M_PI));
    db.push_back(-20 * std::log10(std::abs(C * Zr + D) + 1e-30));
  }
  int found = 0;
  // (from 150 Hz: under it the yielding walls' own resonance with the air's mass makes a peak that is no formant)
  for (size_t i = size_t((150 - f0) / df); i + 1 < db.size() && found < most; ++i)
    if (db[i] > db[i - 1] && db[i] >= db[i + 1]) {
      const double den = db[i - 1] - 2 * db[i] + db[i + 1];
      hz[found++] = f0 + df * (double(i) + (std::fabs(den) > 1e-9 ? 0.5 * (db[i - 1] - db[i + 1]) / den : 0.0));
    }
  return found;
}

int practiseFormants(const char* outPath) {
  const char* only = std::getenv("PJ_SINGER_PRACTICE_VOICE");
  std::vector<std::string> voices;
  if (only) {
    for (const char* p = only; *p;) {
      const char* q = std::strchr(p, ',');
      voices.push_back(q ? std::string(p, q) : std::string(p));
      p = q ? q + 1 : p + std::strlen(p);
    }
  } else {
    voices = {"mezzo", "baritone"};
  }
  // (the breath: the dynamics ladder's step nearest the usual, as the vowels' practice takes it)
  const float press = float(0.105 * std::pow(2.6 / 0.105, 7 / 10.0));
  // (the words: the vowels' practice's (JazzSinger::practiseVowels), Latin's five first, so that a vowel's bare
  // letter goes to Latin's; a sound two languages share is practised once, in the first that has it.
  // PJ_SINGER_FORMANT_LANGS=la: Latin's five only.)
  struct Word { LyricLang lang; const char* text; };
  static const Word kWords[] = {
      {LyricLang::kLatin, "la"}, {LyricLang::kLatin, "le"}, {LyricLang::kLatin, "li"}, {LyricLang::kLatin, "lo"}, {LyricLang::kLatin, "lu"},
      {LyricLang::kFrench, "la"}, {LyricLang::kFrench, "les"}, {LyricLang::kFrench, "lait"}, {LyricLang::kFrench, "lit"}, {LyricLang::kFrench, "lot"},
      {LyricLang::kFrench, "lors"}, {LyricLang::kFrench, "loup"}, {LyricLang::kFrench, "lu"}, {LyricLang::kFrench, "leu"}, {LyricLang::kFrench, "leur"},
      {LyricLang::kFrench, "le"}, {LyricLang::kFrench, "lin"}, {LyricLang::kFrench, "lon"}, {LyricLang::kFrench, "lan"}, {LyricLang::kFrench, "lun"},
      {LyricLang::kGerman, "la"}, {LyricLang::kGerman, "leh"}, {LyricLang::kGerman, "lie"}, {LyricLang::kGerman, "loh"}, {LyricLang::kGerman, "luh"},
      {LyricLang::kGerman, "lüh"}, {LyricLang::kGerman, "löh"}, {LyricLang::kGerman, "lett"}, {LyricLang::kGerman, "litt"}, {LyricLang::kGerman, "lott"},
      {LyricLang::kGerman, "lutt"}, {LyricLang::kGerman, "lütt"}, {LyricLang::kGerman, "lött"}, {LyricLang::kGerman, "latt"}, {LyricLang::kGerman, "le"},
      {LyricLang::kItalian, "la"}, {LyricLang::kItalian, "le"}, {LyricLang::kItalian, "li"}, {LyricLang::kItalian, "lo"}, {LyricLang::kItalian, "lu"},
      {LyricLang::kEnglish, "la"}, {LyricLang::kEnglish, "lee"}, {LyricLang::kEnglish, "lit"}, {LyricLang::kEnglish, "let"}, {LyricLang::kEnglish, "lad"},
      {LyricLang::kEnglish, "lot"}, {LyricLang::kEnglish, "law"}, {LyricLang::kEnglish, "look"}, {LyricLang::kEnglish, "loo"}, {LyricLang::kEnglish, "luck"},
      {LyricLang::kEnglish, "lurk"}, {LyricLang::kEnglish, "the"}};
  const char* langs = std::getenv("PJ_SINGER_FORMANT_LANGS");
  struct Row { std::string voice; int sig; char code; Word word; int key; float open; float f1[kN], f2[kN], db[kN], ring[kN], cents[kN]; };
  std::vector<Row> rows;
  for (const std::string& name : voices) {
    int lo = 0, hi = -1;
    std::vector<int> had;
    for (const Word& w : kWords) {
      if (langs && !std::strcmp(langs, "la") && w.lang != LyricLang::kLatin) continue;
      int sig = -1;
      char code = 0;
      JazzSinger::heldNote(name, 60, 'a', press, 0.1, nullptr, nullptr, &lo, &hi, nullptr, w.text, int(w.lang), &sig, &code);
      if (hi < lo) {
        std::fprintf(stderr, "-singer-formants: no voice %s\n", name.c_str());
        return 1;
      }
      if (sig < 0 || std::find(had.begin(), had.end(), sig) != had.end()) continue;
      had.push_back(sig);
      for (int key = lo; key <= hi; ++key) rows.push_back(Row{name, sig, code, w, key, 0, {}, {}, {}, {}, {}});
    }
  }
  const double kJobs = knobD("PJ_SINGER_FORMANT_JOBS", 0);
  const int jobs = std::max(1, kJobs > 0 ? int(kJobs) : int(std::thread::hardware_concurrency()));
  std::mutex said;
  std::atomic<size_t> nextRow{0};
  // (PJ_SINGER_FORMANT_CHECK=1: no practice: every key held as the singer sings it, with the aims if they are on
  // (PJ_SINGER_FTUNE), at the practice's breath; the level, the ring and the pitch's miss printed, and each
  // vowel's row summed up: how even the keys are)
  const bool checking = std::getenv("PJ_SINGER_FORMANT_CHECK") != nullptr;
  struct Sung { float db = -200, ring = -200, cents = 0; bool ok = false; };
  std::vector<Sung> sung(rows.size());
  auto work = [&] {
    for (;;) {
      const size_t ri = nextRow.fetch_add(1);
      if (ri >= rows.size()) return;
      Row& row = rows[ri];
      if (checking) {
        double vowelAt = 0;
        const std::vector<float> pcm = JazzSinger::heldNote(row.voice, row.key, 'a', press, 0.95, nullptr, &vowelAt, nullptr, nullptr, nullptr, row.word.text, int(row.word.lang));
        const size_t i0 = std::min(pcm.size(), size_t((vowelAt + 0.3) * kFs)), i1 = std::min(pcm.size(), size_t((vowelAt + 0.8) * kFs));
        Sung& s = sung[ri];
        s.ok = levelAndRing(pcm, i0, i1, &s.db, &s.ring) && centsOff(pcm, i0, i1, row.key, &s.cents);
        // (PJ_SINGER_FORMANT_WAV=DIR: each held note's measured stretch kept, raw 32-bit float, mono, kFs, as
        // DIR/voice_vowel_key.f32, to look into a note's spectrum)
        if (const char* dir = std::getenv("PJ_SINGER_FORMANT_WAV")) {
          const std::string path = std::string(dir) + "/" + row.voice + "_" + row.word.text + "_" + std::to_string(row.key) + ".f32";
          if (std::FILE* w = std::fopen(path.c_str(), "wb")) {
            if (i1 > i0) std::fwrite(pcm.data() + i0, sizeof(float), i1 - i0, w);
            std::fclose(w);
          }
        }
        continue;
      }
      double firstAt = -1;  // (where the vowel comes: learnt on the row's first note)
      for (int j = -1; j < kN; ++j) {  // (-1: the singer's own shape, noted)
        FormantAim aim;
        aim.force = j >= 0, aim.record = j < 0;
        if (j >= 0) aim.s = kSingerFormantS[j];
        double vowelAt = 0;
        const std::vector<float> pcm = JazzSinger::heldNote(row.voice, row.key, 'a', press, 0.95, &aim, &vowelAt, nullptr, nullptr, &firstAt, row.word.text, int(row.word.lang));
        if (j < 0) {
          row.open = std::max(aim.seenOpen, 0.0f);
          continue;
        }
        row.f1[j] = row.f2[j] = 0, row.db[j] = row.ring[j] = -200, row.cents[j] = 999;
        if (!aim.probe.areas.empty()) {
          // (the shape at 0.55 s into the vowel, or the last one taken)
          size_t at = aim.probe.t.size() - 1;
          for (size_t i = 0; i < aim.probe.t.size(); ++i)
            if (aim.probe.t[i] >= vowelAt + 0.55) { at = i; break; }
          double hz[3] = {0, 0, 0};
          tractResonances(aim.probe.areas[at], aim.probe.len[at], hz, 3);
          row.f1[j] = float(hz[0]), row.f2[j] = float(hz[1]);
        }
        const size_t i0 = std::min(pcm.size(), size_t((vowelAt + 0.3) * kFs)), i1 = std::min(pcm.size(), size_t((vowelAt + 0.8) * kFs));
        levelAndRing(pcm, i0, i1, &row.db[j], &row.ring[j]);
        if (!centsOff(pcm, i0, i1, row.key, &row.cents[j])) row.cents[j] = 999;  // (no clear pitch)
      }
      std::lock_guard<std::mutex> lock(said);
      std::string line;
      for (int j = 0; j < kN; ++j) { char b[64]; std::snprintf(b, sizeof b, " %.0f/%.1f/%.0f/%.0f", row.f1[j], row.db[j], row.ring[j], row.cents[j]); line += b; }
      std::fprintf(stderr, "-singer-formants: %s %d(%c:%s) key %d, own %.2f; F1 Hz/level dB/ring dB/cents off by shape:%s\n", row.voice.c_str(), row.sig, row.code ? row.code : '?', row.word.text, row.key, row.open, line.c_str());
    }
  };
  {
    std::vector<std::thread> pool;
    for (int t = 0; t < jobs; ++t) pool.emplace_back(work);
    for (std::thread& t : pool) t.join();
  }
  if (checking) {
    for (size_t a = 0; a < rows.size();) {
      size_t b = a;
      while (b < rows.size() && rows[b].voice == rows[a].voice && rows[b].sig == rows[a].sig) ++b;
      std::string keys, lev, ring, cents, tLev, tRing;
      std::vector<double> l, r, c, offL, offR;
      // (the table against the voice: what the practised table says the note gives, at the shape it is sung with
      // (the plan's, or the singer's own as the table noted it), and how far the sung note is off that. Far off
      // (over 2 dB): the voice has changed since the practice, and the table is to be practised again)
      const Plan& pl = planOf(rows[a].voice.c_str());
      const int thr = throatOn(rows[a].voice) ? 1 : 0;
      const bool planned = formantTuneOn();
      for (size_t i = a; i < b; ++i) {
        char buf[32];
        const SingerFormantRow* t = nullptr;
        for (const SingerFormantRow& q : kSingerFormant) {
          if (!q.voice[0]) break;
          if (rows[a].voice == q.voice && q.throat == thr && q.sig == rows[i].sig && q.key == rows[i].key) { t = &q; break; }
        }
        float pL = -200, pR = -200;
        if (t) {
          const float s = planned ? pl.shapeAt(t->sig, t->code, t->key, t->open) : t->open;
          pL = at(t->db, s), pR = at(t->ring, s);
          if (sung[i].db > -150 && pL > -150) offL.push_back(std::fabs(sung[i].db - pL)), offR.push_back(std::fabs(sung[i].ring - pR));
        }
        std::snprintf(buf, sizeof buf, " %5.1f", pL), tLev += buf;
        std::snprintf(buf, sizeof buf, " %5.1f", pR), tRing += buf;
        std::snprintf(buf, sizeof buf, " %5d", rows[i].key), keys += buf;
        std::snprintf(buf, sizeof buf, " %5.1f", sung[i].db), lev += buf;
        std::snprintf(buf, sizeof buf, " %5.1f", sung[i].ring), ring += buf;
        std::snprintf(buf, sizeof buf, " %5.0f", sung[i].ok ? sung[i].cents : 999.0f), cents += buf;
        if (sung[i].db > -150) l.push_back(sung[i].db), r.push_back(sung[i].ring);
        if (sung[i].ok) c.push_back(sung[i].cents);
      }
      double mean = 0, sd = 0, step = 0, worst = 0;
      for (double v : l) mean += v / std::max<size_t>(1, l.size());
      for (double v : l) sd += (v - mean) * (v - mean) / std::max<size_t>(1, l.size());
      for (size_t i = 1; i < l.size(); ++i) step += std::fabs(l[i] - l[i - 1]) / double(l.size() - 1), worst = std::max(worst, std::fabs(l[i] - l[i - 1]));
      std::sort(r.begin(), r.end());
      std::vector<double> miss;
      std::sort(c.begin(), c.end());
      for (double v : c) miss.push_back(std::fabs(v - c[c.size() / 2]));
      std::sort(miss.begin(), miss.end());
      std::printf("%s %s (%d), keys %d .. %d\n  key:  %s\n  level:%s\n  ring: %s\n  cents:%s\n  table level:%s\n  table ring: %s\n", rows[a].voice.c_str(), rows[a].word.text, rows[a].sig, rows[a].key, rows[b - 1].key, keys.c_str(), lev.c_str(), ring.c_str(), cents.c_str(), tLev.c_str(), tRing.c_str());
      std::sort(offL.begin(), offL.end()), std::sort(offR.begin(), offR.end());
      const double mL = offL.empty() ? 0 : offL[offL.size() / 2], mR = offR.empty() ? 0 : offR[offR.size() / 2];
      std::printf("  %s %s: the table off the sung note: level median %.1f dB, ring median %.1f dB%s\n", rows[a].voice.c_str(), rows[a].word.text, mL, mR,
                  offL.empty() ? " (no rows in the table)" : mL > 2 || mR > 2 ? ": STALE, practise the table again (-singer-formants)" : "");
      std::printf("  %s %s: level range %.1f dB, sd %.1f, mean step between neighbours %.2f dB, worst step %.1f | ring median %.1f, lowest %.1f | pitch: median miss %.1f c, worst %.0f c, not clear on %zu\n",
                  rows[a].voice.c_str(), rows[a].word.text, l.empty() ? 0.0 : *std::max_element(l.begin(), l.end()) - *std::min_element(l.begin(), l.end()), std::sqrt(sd), step, worst,
                  r.empty() ? 0.0 : r[r.size() / 2], r.empty() ? 0.0 : r.front(), miss.empty() ? 0.0 : miss[miss.size() / 2], miss.empty() ? 0.0 : miss.back(), (b - a) - c.size());
      a = b;
    }
    return 0;
  }
  if (std::getenv("PJ_SINGER_FORMANT_PROBE")) return 0;
  if (const char* o = std::getenv("PJ_SINGER_PRACTICE_OUT")) outPath = o;
  std::FILE* f = std::fopen(outPath, "w");
  if (!f) {
    std::fprintf(stderr, "-singer-formants: cannot write %s\n", outPath);
    return 1;
  }
  std::fprintf(f, "// GENERATED by `./pajupilli -singer-formants` (src/sing_formant.cc practiseFormants). Do not edit.\n"
                  "// The lead singer's resonances as practised: for a voice, a vowel (sig: puhuja's sound number, + 100: nasal, as\n"
                  "// src/singervowel_data.h numbers them; code: its letter a e i o u @) and a key, a held note sung with the mouth's\n"
                  "// shape set to each step of kSingerFormantS (under 0: covered, Expr::cover that far; from 0 up: opened towards\n"
                  "// \"ah\", Expr::open): the tract's first and second resonance there (Hz, from its area function), the level (dB) and\n"
                  "// the ring (the sound of 2-4 kHz against that under 2 kHz, dB) and how far off the key the note came out (cents;\n"
                  "// 999: no clear pitch). open: what the singer does by itself in the note's middle.\n"
                  "// throat: practised with the classical schools' trained throat on (1) or off (0: PJ_SINGER_THROAT=0); the singer reads the rows of its own throat.\n"
                  "// Practise again (with the singer's knobs as they will be sung) after the throat, the folds, the vowels or the singer's own practice (src/singer_data.h) change: the check\n"
                  "// (PJ_SINGER_FORMANT_CHECK=1) says STALE where the sung notes have moved off the table.\n"
                  "#ifndef PAJUPILLI_SINGERFORMANT_DATA_H_\n#define PAJUPILLI_SINGERFORMANT_DATA_H_\n\n"
                  "constexpr int kSingerFormantSteps = %d;\nstatic const float kSingerFormantS[kSingerFormantSteps] = {", kN);
  for (int j = 0; j < kN; ++j) std::fprintf(f, "%s%.2ff", j ? ", " : "", kSingerFormantS[j]);
  std::fprintf(f, "};\nstruct SingerFormantRow { const char* voice; int throat; int sig; char code; int key; float open; float f1[kSingerFormantSteps], f2[kSingerFormantSteps], db[kSingerFormantSteps], ring[kSingerFormantSteps], cents[kSingerFormantSteps]; };\n"
                  "static const SingerFormantRow kSingerFormant[] = {\n");
  auto put = [&](const char* voice, int thr, int sig, char code, int key, float open, const float* f1, const float* f2, const float* db, const float* ring, const float* cents) {
    std::fprintf(f, "    {\"%s\", %d, %d, '%c', %d, %.3ff, {", voice, thr, sig, code ? code : '@', key, open);
    for (int j = 0; j < kN; ++j) std::fprintf(f, "%s%.0f", j ? ", " : "", f1[j]);
    std::fprintf(f, "}, {");
    for (int j = 0; j < kN; ++j) std::fprintf(f, "%s%.0f", j ? ", " : "", f2[j]);
    std::fprintf(f, "}, {");
    for (int j = 0; j < kN; ++j) std::fprintf(f, "%s%.1ff", j ? ", " : "", db[j]);
    std::fprintf(f, "}, {");
    for (int j = 0; j < kN; ++j) std::fprintf(f, "%s%.1ff", j ? ", " : "", ring[j]);
    std::fprintf(f, "}, {");
    for (int j = 0; j < kN; ++j) std::fprintf(f, "%s%.0f", j ? ", " : "", cents[j]);
    std::fprintf(f, "}},\n");
  };
  // (the rows already there of the voices and vowels not practised now (PJ_SINGER_FORMANT_LANGS=la practises
  // Latin's five: a voice's other vowels stay as they were), and of the other throat)
  for (const SingerFormantRow& r : kSingerFormant) {
    if (!r.voice[0]) break;
    const bool now = std::any_of(rows.begin(), rows.end(), [&](const Row& q) { return q.voice == r.voice && q.sig == r.sig; });
    if (r.throat == (throatOn(r.voice) ? 1 : 0) && now) continue;
    put(r.voice, r.throat, r.sig, r.code, r.key, r.open, r.f1, r.f2, r.db, r.ring, r.cents);
  }
  for (const Row& r : rows) put(r.voice.c_str(), throatOn(r.voice) ? 1 : 0, r.sig, r.code, r.key, r.open, r.f1, r.f2, r.db, r.ring, r.cents);
  std::fprintf(f, "    {\"\", 0, 0, 0, 0, 0, {}, {}, {}, {}, {}},\n};\n\n#endif  // PAJUPILLI_SINGERFORMANT_DATA_H_\n");
  std::fclose(f);
  return 0;
}

}  // namespace pajupilli
