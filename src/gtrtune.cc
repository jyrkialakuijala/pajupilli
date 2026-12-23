#include "gtrtune.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>

#include "knob.h"

namespace pajupilli {

namespace {
constexpr int kStd[6] = {40, 45, 50, 55, 59, 64};
// The catalogue (research/guitar_tuning_capo.md 1-4). Nashville tuning is left out: it is not a retuning but another set of
// strings (the 12-string set's octave strings).
// A row: the tuning, its name in print, and what it costs to retune to it (prior()'s units).
struct TuningRow {
  GuitarTuning t;
  const char* nice;
  double effort;
};
const TuningRow kTunings[] = {
    {{"standard", {40, 45, 50, 55, 59, 64}, 0}, "standard", 0},
    {{"halfdown", {39, 44, 49, 54, 58, 63}, 0}, "half a step down", 0.5},
    {{"dropd", {38, 45, 50, 55, 59, 64}, 0}, "drop D", 0.35},
    {{"dropcs", {37, 44, 49, 54, 58, 63}, 0}, "drop C#", 0.8},
    {{"dadgad", {38, 45, 50, 55, 57, 62}, 0}, "DADGAD", 0.9},
    {{"openg", {38, 43, 50, 55, 59, 62}, 0}, "open G", 1.0},
    {{"opend", {38, 45, 50, 54, 57, 62}, 0}, "open D", 1.0},
    {{"opene", {40, 47, 52, 56, 59, 64}, 0}, "open E", 1.3},
};
const TuningRow* rowOf(const char* name) {
  for (const TuningRow& r : kTunings)
    if (std::strcmp(r.t.name, name) == 0) return &r;
  return nullptr;
}
// Each change of tuning is some trouble; a capo is a little, more the higher it goes (the strings' tone thins).
double tuningEffort(const GuitarTuning& t) {
  const TuningRow* r = rowOf(t.name);
  return (r ? r->effort : 0) + (t.capo ? 0.3 + 0.04 * t.capo + 0.3 * std::max(0, t.capo - 5) : 0);
}
const char* const kNote[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
const char* niceName(const char* n) {
  const TuningRow* r = rowOf(n);
  return r ? r->nice : n;
}
int pcOf(int k) { return ((k % 12) + 12) % 12; }
}  // namespace

bool GuitarTuning::standard() const { return capo == 0 && std::equal(open, open + 6, kStd); }

bool GuitarTuning::operator==(const GuitarTuning& o) const { return capo == o.capo && std::equal(open, open + 6, o.open); }

std::string GuitarTuning::label() const {
  std::string s = niceName(name);
  if (capo) s += (std::strcmp(name, "standard") == 0 ? std::string("") : std::string(", ")) + "capo " + std::to_string(capo);
  if (capo && std::strcmp(name, "standard") == 0) s = "capo " + std::to_string(capo);
  return s;
}

const GuitarTuning* findTuning(const char* name) {
  const TuningRow* r = rowOf(name);
  return r ? &r->t : nullptr;
}

GuitarSpec retuned(const GuitarSpec& spec, const GuitarTuning& t) {
  if (t.standard()) return spec;
  GuitarSpec g = spec;
  for (int s = 0; s < 6; ++s) {
    // The string at its new pitch: its tension with the square of it, B (~ 1 / T) the other way, its losses above the
    // fundamental where they were in frequency (loss1 k^e at the old f0 is loss1 r^e (k')^e at the new one); its own air
    // losses (loss0) as they were. The hand: a slacker string swings sqrt(T0 / T) wider (its energy the same).
    const double r = std::exp2((t.open[s] - kStd[s]) / 12.0);
    GuitarString& st = g.str[s];
    st.f0 *= r;
    st.tension *= r * r;
    st.B /= r * r;
    st.loss1 *= std::pow(r, g.lossExp[s]);
    g.give[s] = 1 / r;
  }
  if (t.capo > 0) {
    // The capo: the strings from its fret on, the open pitch raised, the tension and B as the frets have them in the model
    // (a fretted string keeps its open B there); its padded bar a little lossier than a fret with a finger behind it
    // (PJ_GTR_CAPOLOSS x the fret's 1.15).
    const double c = std::exp2(t.capo / 12.0);
    for (GuitarString& st : g.str) st.f0 *= c;
    g.scale /= c;
    g.frets -= t.capo;
    g.capo = t.capo;
    g.nutLoss = 1.15 * knob("PJ_GTR_CAPOLOSS", 1.1);
  }
  return g;
}

GuitarTuning forcedTuning(bool* ft, bool* fc) {
  GuitarTuning t;
  *ft = *fc = false;
  const char* e = std::getenv("PJ_GTR_TUNING");
  if (e && *e && std::strcmp(e, "auto") != 0) {
    if (const GuitarTuning* f = findTuning(e)) { t = *f; *ft = true; }
    else {
      std::string all;
      for (const TuningRow& r : kTunings) all += std::string(all.empty() ? "" : " ") + r.t.name;
      std::fprintf(stderr, "PJ_GTR_TUNING=%s: no such tuning (%s)\n", e, all.c_str());
    }
  }
  const char* c = std::getenv("PJ_GTR_CAPO");
  if (c && *c && std::strcmp(c, "auto") != 0) {
    char* end = nullptr;
    const long n = std::strtol(c, &end, 10);
    if (end != c && !*end && n >= 0 && n <= 7) { t.capo = int(n); *fc = true; }
    else std::fprintf(stderr, "PJ_GTR_CAPO=%s: no fret for a capo (0 .. 7, or auto): as the piece asks\n", c);
  }
  return t;
}

GuitarTuning& planTuning() {
  static thread_local GuitarTuning t;
  return t;
}

namespace {

// ---- The part on the strings: how it lies under the hands in a tuning ----
struct Play {
  double openShare = 0, foldShare = 0, slurShare = 0, reach = 0, shift = 0, high = 0;
  double dur = 0;
  double variety = 0;  // (how much the part says: its distinct keys, 1 from eight on)
};

Play playOf(const std::vector<TuneNote>& part, const GuitarTuning& t, int frets) {
  Play p;
  if (part.empty()) return p;
  int nut[6];
  for (int s = 0; s < 6; ++s) nut[s] = t.nut(s);
  const int F = frets - t.capo;
  double openD = 0, foldD = 0, all = 0, reach = 0, shift = 0, high = 0;
  int groups = 0, pairs = 0, slurs = 0;
  double hand = 2;
  int lastKey = -1;
  double lastOff = -1e9, lastT = -1e9;
  bool lastSingle = false;
  for (size_t i = 0; i < part.size();) {
    size_t j = i;
    while (j < part.size() && part[j].t - part[i].t < 0.03) ++j;
    std::vector<std::pair<int, double>> keys;  // (key, weight: its length x velocity)
    for (size_t k = i; k < j; ++k) keys.push_back({part[k].key, std::clamp(part[k].off - part[k].t, 0.05, 4.0) * (0.3 + part[k].vel / 127.0)});
    std::sort(keys.begin(), keys.end());
    keys.erase(std::unique(keys.begin(), keys.end(), [](const auto& a, const auto& b) { return a.first == b.first; }), keys.end());
    if (keys.size() > 6) keys.erase(keys.begin() + 1, keys.begin() + 1 + (keys.size() - 6));
    // Folded: a key under the lowest string, or over the top fret, moved by octaves.
    for (auto& k : keys) {
      all += k.second;
      if (k.first < nut[0] || k.first > nut[5] + F) foldD += k.second;
      while (k.first < nut[0]) k.first += 12;
      while (k.first > nut[5] + F) k.first -= 12;
    }
    // (In order again: a note folded up may lie over another now, or on it: one string for both. Until 2026-12-20 searched as
    // they were, the folded chord had no fingering or a stretched one, and standard, which folds the most, paid for it.)
    std::sort(keys.begin(), keys.end(), [](const auto& a, const auto& b) { return a.first != b.first ? a.first < b.first : a.second > b.second; });
    keys.erase(std::unique(keys.begin(), keys.end(), [](const auto& a, const auto& b) { return a.first == b.first; }), keys.end());
    // The strings: every increasing assignment of the notes (low to high) to strings, the best by the hand.
    const int n = int(keys.size());
    double best = 1e9, bestPos = hand, bestOpen = 0, bestReach = 0;
    std::function<void(int, int)> go;
    int fr[6];
    go = [&](int at, int from) {
      if (at == n) {
        int lo = 99, hi = -1, open = 0;
        double openW = 0;
        for (int q = 0; q < n; ++q) {
          if (fr[q] == 0) { ++open; openW += keys[q].second; }
          else { lo = std::min(lo, fr[q]); hi = std::max(hi, fr[q]); }
        }
        const double span = hi >= 0 ? hi - lo : 0, pos = hi >= 0 ? lo : hand;
        double c = std::max(0.0, span - 3) * 2 + 0.12 * (hi >= 0 ? lo : 0) - 0.6 * open + 0.3 * std::fabs(pos - hand) * (hi >= 0);
        if (hi >= 0 && open && lo > 5) c += 1.5;  // (an open string under a hand far up the neck)
        if (c < best) { best = c; bestPos = pos; bestOpen = openW; bestReach = std::max(0.0, span - 3); }
        return;
      }
      for (int s = from; s < 6 - (n - 1 - at); ++s) {
        const int f = keys[at].first - nut[s];
        if (f < 0 || f > F) continue;
        fr[at] = f;
        go(at + 1, s + 1);
      }
    };
    go(0, 0);
    if (best < 1e8) {
      openD += bestOpen;
      reach += bestReach;
      shift += std::fabs(bestPos - hand) > 4 ? 1 : 0;
      high += bestPos;
      hand = bestPos;
    } else {
      reach += 3;  // (no place for the chord: some note left out)
    }
    ++groups;
    // A join within the hand: two single notes close together, 1-4 semitones apart, on one string in a position (to or
    // from an open string the easiest: a pull-off or a hammer from the nut).
    const bool single = n == 1;
    if (single && lastSingle && part[i].t - lastOff < 0.12 && part[i].t - lastT < 0.5) {
      const int a = lastKey, b = keys[0].first, d = std::abs(a - b);
      if (d >= 1 && d <= 4) {
        ++pairs;
        double w = 0;
        for (int s = 0; s < 6; ++s) {
          const int fa = a - nut[s], fb = b - nut[s];
          if (fa < 0 || fb < 0 || fa > F || fb > F) continue;
          if (std::max(fa, fb) <= 7) w = std::max(w, std::min(fa, fb) == 0 ? 1.0 : 0.8);
          else w = std::max(w, 0.5);
        }
        slurs += w >= 0.8;
      }
    }
    lastSingle = single;
    if (single) { lastKey = keys[0].first; lastOff = part[i].off; lastT = part[i].t; }
    i = j;
  }
  p.dur = all;
  {
    std::vector<int> ks;
    for (const TuneNote& x : part) ks.push_back(x.key);
    std::sort(ks.begin(), ks.end());
    p.variety = std::min(1.0, double(std::unique(ks.begin(), ks.end()) - ks.begin()) / 8);
  }
  p.openShare = all > 0 ? openD / all : 0;
  p.foldShare = all > 0 ? foldD / all : 0;
  // (by how many pairs there are to join: one among hundreds of notes would have swung the choice by twice its margin)
  p.slurShare = double(slurs) / (pairs + 8);
  p.reach = groups ? reach / groups : 0;
  p.shift = groups ? shift / groups : 0;
  p.high = groups ? high / groups : 0;
  return p;
}

// ---- The piece's sound against the open strings ----
// How much of a note's sound an open string answers (its pitch class d over the string's): the unison and octaves, the
// string's 3rd partial (the note a fifth up), the note's 3rd on the string (a fourth up), the 5ths (thirds).
double answer(int d) {
  static const double k[12] = {1.0, 0, 0, 0.08, 0.2, 0.33, 0, 0.5, 0.2, 0.08, 0, 0};
  return k[pcOf(d)];
}
// How much an open string ringing on clashes with a sounding pitch class: the semitones, the tritone.
double clash(int d) {
  static const double k[12] = {0, 1.0, 0.15, 0, 0, 0, 0.6, 0, 0, 0, 0.15, 1.0};
  return k[pcOf(d)];
}
const double kStringW[6] = {1.4, 1.25, 1.1, 1.0, 0.9, 0.8};  // (the low strings ring longest, with the most partials)

double spectralFit(const double h[12], const double hb[12], int tonic, const GuitarTuning& t) {
  double fit = 0, w = 0;
  for (int s = 0; s < 6; ++s) {
    const int o = pcOf(t.nut(s));
    double ring = 0, bad = 0;
    for (int pc = 0; pc < 12; ++pc) {
      ring += h[pc] * answer(pc - o);
      bad += h[pc] * clash(pc - o);
      if (s < 2) ring += 0.5 * hb[pc] * answer(pc - o);  // (the bass's notes against the low strings)
    }
    if (tonic >= 0) bad += 0.25 * clash(tonic - o);  // (against the tonic, wherever it sounds)
    fit += kStringW[s] * (ring - 1.2 * bad);
    w += kStringW[s];
  }
  return fit / w;
}

struct Piece {
  double h[12] = {}, hb[12] = {};
  double chroma = 0;  // the share of the sound off the key's scale
  int keyChanges = 0, windows = 0;
};

Piece readPiece(const TuneInput& in) {
  Piece p;
  double tot = 0, totB = 0;
  for (const TuneNote& n : in.all) {
    const double w = std::clamp(n.off - n.t, 0.0, 8.0) * (0.2 + n.vel / 127.0);
    p.h[pcOf(n.key)] += w;
    tot += w;
    if (n.key < 48) { p.hb[pcOf(n.key)] += w; totB += w; }
  }
  for (int i = 0; i < 12; ++i) { p.h[i] /= std::max(1e-9, tot); p.hb[i] /= std::max(1e-9, totB); }
  if (in.tonic >= 0) {
    static const int kMaj[7] = {0, 2, 4, 5, 7, 9, 11}, kMin[8] = {0, 2, 3, 5, 7, 8, 10, 11};
    bool in_[12] = {};
    if (in.minor) for (int d : kMin) in_[(in.tonic + d) % 12] = true;
    else for (int d : kMaj) in_[(in.tonic + d) % 12] = true;
    for (int i = 0; i < 12; ++i) if (!in_[i]) p.chroma += p.h[i];
  } else if (tot > 0) {  // (no key known: what lies off the scale that holds the most of it; until 2026-12-20 none at all)
    static const int kMaj[7] = {0, 2, 4, 5, 7, 9, 11};
    double most = 0;
    for (int k = 0; k < 12; ++k) {
      double v = 0;
      for (int d : kMaj) v += p.h[(k + d) % 12];
      most = std::max(most, v);
    }
    p.chroma = std::max(0.0, 1 - most);
  }
  // The key window by window (16 quarters): the major or minor scale that holds most of its sound; a change counted where
  // a window's differs from the one before and holds clearly more.
  if (!in.all.empty()) {
    double end = 0;
    for (const TuneNote& n : in.all) end = std::max(end, n.off);
    // (a quarter that is no time, or next to none: the piece in a thousand windows at most)
    const double quarter = std::isfinite(in.quarter) && in.quarter > 0 ? in.quarter : 0.5, win = std::max(16 * quarter, end / 1000);
    int last = -1;
    for (double a = 0; a < end; a += win) {
      double w[12] = {}, sum = 0;
      for (const TuneNote& n : in.all) {
        const double o = std::min(n.off, a + win) - std::max(n.t, a);
        if (o > 0) { w[pcOf(n.key)] += o; sum += o; }
      }
      if (sum < 2 * quarter) continue;
      int best = -1;
      double bv = -1, second = -1;
      static const int kMaj[7] = {0, 2, 4, 5, 7, 9, 11};
      for (int k = 0; k < 12; ++k) {  // (a major scale and its relative minor are one set: the key signature)
        double v = 0;
        for (int d : kMaj) v += w[(k + d) % 12];
        if (v > bv) { second = bv; bv = v; best = k; }
        else if (v > second) second = v;
      }
      ++p.windows;
      if (last >= 0 && best != last && bv > 1.04 * second) ++p.keyChanges;
      if (bv > 1.04 * second) last = best;
    }
  }
  return p;
}

// The priors: what the hands of such a guitarist in such a piece would most likely do (costs; standard without a capo 0).
double prior(const TuneInput& in, const Piece& pc, const GuitarTuning& t, std::string* why) {
  if (t.standard()) return 0;
  const char* n = t.name;
  const bool nylon = !std::strcmp(in.inst, "nylon-guitar"), steel = !std::strcmp(in.inst, "steel-guitar"),
             jazzGtr = !std::strcmp(in.inst, "jazz-guitar"), driven = !std::strcmp(in.inst, "overdriven-guitar") || !std::strcmp(in.inst, "distortion-guitar");
  const bool open = !std::strncmp(n, "open", 4), dadgad = !std::strcmp(n, "dadgad"), dropd = !std::strcmp(n, "dropd"),
             dropcs = !std::strcmp(n, "dropcs"), half = !std::strcmp(n, "halfdown"), std0 = !std::strcmp(n, "standard");
  double c = 0;
  std::string w;
  auto say = [&](const char* s) { if (why && w.find(s) == std::string::npos) w += std::string(w.empty() ? "" : ", ") + s; };
  c += tuningEffort(t);
  // (why: what speaks for the tuning; what speaks against it only costs)
  // The instrument.
  if (jazzGtr) { c += (std0 ? 0 : 4.0) + (t.capo ? 4.0 : 0); }  // (an archtop is rarely retuned)
  if (nylon) { c += half || dropcs ? 0.8 : open ? 3.0 : dadgad ? 0.6 : 0; c += t.capo ? (in.latin ? 0.15 : 0.3) : 0; }  // (the classical player rarely capos; the flamenco player nearly always)
  if (driven) { c += open || dadgad ? 2.0 : 0; c += t.capo ? 1.5 : 0; }  // (rock barres; it tunes down, not up)
  if (!steel && !nylon && !driven && !jazzGtr && t.capo) c += !std::strcmp(in.inst, "muted-guitar") ? 0.8 : 0.5;  // (an electric, less often capoed; a funk player's hardly)
  // The style.
  if (in.jazz) { c += (std0 ? 0 : 2.0) + (t.capo ? 1.2 : 0); }  // (jazz keeps standard tuning)
  if (driven || in.riff) {
    if (dropd || dropcs) { c -= 0.2; say("drop tunings are rock's"); }
    if (half) { c -= 0.15; say("half a step down: the 80s rock and blues sound"); }
  } else if (in.amped && (dropd || half)) c -= 0.1;
  if ((in.pop || in.stringBand || in.bluegrass) && t.capo) { c -= 0.25; say("folk, pop and bluegrass players capo to the key"); }
  if ((in.stringBand || in.bluegrass) && (open || dadgad || half || dropcs)) c += 0.5;
  if (in.latin && !std0) c += 0.4;
  if (in.amped && !in.minor && open && !driven) { c -= 0.3; say("open tunings for slide and blues"); }
  // The key and its mode: each tuning's home.
  if (in.tonic >= 0) {
    const int k = pcOf(in.tonic - t.capo);
    if (std0 || half) {
      const int kk = half ? pcOf(k + 1) : k;
      static const bool kMajShape[12] = {1, 0, 1, 0, 1, 0, 0, 1, 0, 1, 0, 0};  // C D E G A
      static const bool kMinShape[12] = {0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0};  // Dm Em Am
      if (t.capo && (in.minor ? kMinShape : kMajShape)[kk]) {
        c -= 0.5;
        if (why) { char b[96]; std::snprintf(b, sizeof b, "the %s%s shapes", kNote[kk], in.minor ? "m" : ""); say(b); }
      }
    }
    // Half a step down without a capo: standard's open-chord keys a semitone lower, the flat (horn) keys. Major: Eb Ab Db Gb
    // (the E, A, D, G shapes), Bb a little (its B shape is barred); minor: Eb C F Bb (Em, C#m, F#m, Bm shapes), G a little.
    if (half && !t.capo) {
      const int s = pcOf(k + 1);  // (the standard shape's key)
      const double m = in.minor ? (s == 4 || s == 1 || s == 6 || s == 11 ? 0.3 : s == 8 ? 0.1 : 0)
                                : (s == 4 || s == 9 || s == 2 || s == 7 ? 0.3 : s == 11 ? 0.1 : 0);
      if (m > 0) {
        c -= m;
        if (why && m >= 0.3) { char b[96]; std::snprintf(b, sizeof b, "%s%s: open shapes a step down", kNote[k], in.minor ? "m" : ""); say(b); }
      }
    }
    // Drop D (drop C# a semitone lower): the low string's octave on the tonic; A over the open fifth with the low D a heavy IV,
    // G under one finger at the 5th fret; B minor, D major's relative, between the B on the 5th string and the low D pedal.
    if (dropd || dropcs) {
      const int home = dropd ? 2 : 1, r = pcOf(k - home);
      if (r == 0) { c -= 0.4; say("the low string on the tonic"); }
      else if (r == 7) c -= in.minor ? 0.15 : 0.1;
      else if (r == 5) c -= 0.1;
      else if (r == 9 && in.minor) { c -= 0.15; say("the relative minor over the low pedal"); }
      else if ((r == 3 || r == 10) && (driven || in.riff)) c -= 0.05;  // (F and C as one-finger power chords on the low string)
    }
    if (dadgad) {
      if (k == 2) {  // (its sus4 drones: modal and minor more than a major key's thirds)
        c -= in.minor ? 0.7 : 0.2;
        if (why) { char b[96]; std::snprintf(b, sizeof b, "DADGAD's drones on %s", kNote[pcOf(in.tonic)]); say(b); }
      }
      else if (k == 7) c -= 0.2;
      if (pc.chroma < 0.08 && (nylon || steel)) c -= 0.15;  // (modal and diatonic, the Celtic way)
    }
    if (open) {
      const int home = n[4] == 'g' ? 7 : n[4] == 'd' ? 2 : 4;
      if (k == home && !in.minor) { c -= 0.3; say("the open chord on the tonic"); }
      else c += 0.5;
      if (!in.amped && !driven) c += 0.6;  // (no blues or slide in the band: an open tuning is the rare folk player's)
      if (in.minor) c += 0.6;
    }
  }
  // The mood: slow, sad or dark pieces lower and slacker; bright and quick ones a capo up for the brightness.
  const bool dark = in.minor && (in.ballad || in.quarter > 0.6), bright = !in.minor && in.quarter < 0.5;
  if (dark && (half || dropd || dropcs)) { c -= 0.15; say("a dark piece: lower, slacker strings"); }
  if (dark && t.capo) c += 0.03 * t.capo;
  if (bright && t.capo) { c -= 0.03 * std::min(t.capo, 5); say("a bright piece: a capo up"); }
  // The complexity: chromatic or key-changing music is played in standard tuning, without a capo.
  const double cx = std::clamp(std::max(0.0, pc.chroma - 0.08) / 0.15 + 0.3 * pc.keyChanges / std::max(1.0, 0.25 * pc.windows), 0.0, 1.5);
  if (cx > 0.05) c += 1.2 * cx;
  if (why) *why = w;
  return c;
}

}  // namespace

TuneChoice chooseGuitarTuning(const TuneInput& in) {
  TuneChoice out;
  bool ft, fc;
  const GuitarTuning forced = forcedTuning(&ft, &fc);
  const std::string ruleS = [] {
    const char* e = std::getenv("PJ_GTR_RULE");
    const std::string r = e && *e ? e : "both";
    if (r == "both" || r == "spectral" || r == "heuristic") return r;
    static const bool said = [&] { std::fprintf(stderr, "PJ_GTR_RULE=%s: no such rule (both spectral heuristic): both\n", r.c_str()); return true; }();
    (void)said;
    return std::string("both");
  }();
  const Piece pc = readPiece(in);
  const bool harmonics = !std::strcmp(in.inst, "guitar-harmonics");
  // The candidates: every tuning with every capo the instrument takes.
  std::vector<GuitarTuning> every, cands;  // (cands: those a forced tuning or capo leaves)
  for (const TuningRow& row : kTunings)
    for (int capo = 0; capo <= 7; ++capo) {
      GuitarTuning t = row.t;
      t.capo = capo;
      if (harmonics && !t.standard()) continue;
      every.push_back(t);
      if (ft && std::strcmp(t.name, forced.name) != 0) continue;
      if (fc && capo != forced.capo) continue;
      cands.push_back(t);
    }
  const bool refused = (ft || fc) && cands.empty();  // (guitar-harmonics: its player's places are standard tuning's)
  const GuitarTuning stdT;
  const Play p0 = playOf(in.part, stdT, in.frets);
  const double s0 = spectralFit(pc.h, pc.hb, in.tonic, stdT);
  // (the part laid out once in each tuning, whichever rule asks)
  std::vector<std::pair<GuitarTuning, Play>> plays;
  auto laid = [&](const GuitarTuning& t) -> Play {
    for (const auto& x : plays)
      if (x.first == t && !std::strcmp(x.first.name, t.name)) return x.second;
    plays.push_back({t, playOf(in.part, t, in.frets)});
    return plays.back().second;
  };
  auto score = [&](const GuitarTuning& t, int rule) {  // (rule: 0 both, 1 spectral, 2 heuristic)
    TuneScore r;
    r.t = t;
    const Play p = laid(t);
    r.openShare = p.openShare;
    r.foldShare = p.foldShare;
    r.slurShare = p.slurShare;
    std::string pw;
    const double pr = prior(in, pc, t, &pw);
    // The effort alone, for the spectral rule (no style, key, mood or complexity).
    double effort = 0;
    if (!t.standard()) {
      effort = tuningEffort(t);
      if (!std::strcmp(in.inst, "jazz-guitar")) effort += 2.5;
    }
    // A note folded an octave is a wrong note: whatever the rule.
    const double fold = 12 * (p.foldShare - p0.foldShare);
    // The evidence: the part on the strings (open strings, joins, reach, shifts, height) and the piece's sound on them.
    const double play = -p0.variety * (3.0 * (p.openShare - p0.openShare) + 0.8 * (p.slurShare - p0.slurShare) - 0.5 * (p.reach - p0.reach) -
                          0.8 * (p.shift - p0.shift) - 0.03 * (p.high - p0.high));
    const double spec = -3.5 * (spectralFit(pc.h, pc.hb, in.tonic, t) - s0);
    r.prior = rule == 1 ? effort : pr;
    r.play = fold + (rule == 2 ? 0.0 : play);
    r.spectral = rule == 2 ? 0.0 : spec;
    // (A change is made for a clear gain only: PJ_GTR_MARGIN.)
    static const double kMargin = knob("PJ_GTR_MARGIN", 0.4);
    r.total = r.prior + r.play + r.spectral + (t.standard() ? 0.0 : kMargin);
    if (t.standard()) r.total = 0;
    r.why = rule == 1 ? "" : pw;  // (the spectral rule has none of the prior's reasons)
    return r;
  };
  auto best = [&](int rule, const std::vector<GuitarTuning>& of) {
    TuneScore b = score(of.empty() ? stdT : of[0], rule);
    for (const GuitarTuning& t : of) {
      TuneScore s = score(t, rule);
      if (s.total < b.total - 1e-9) b = s;
    }
    return b;
  };
  const int rule = ruleS == "spectral" ? 1 : ruleS == "heuristic" ? 2 : 0;
  if (knob("PJ_GTR_DEBUG", 0) > 0) {  // (the best ten, each term)
    std::vector<TuneScore> all;
    for (const GuitarTuning& t : cands) all.push_back(score(t, rule));
    std::sort(all.begin(), all.end(), [](const TuneScore& a, const TuneScore& b) { return a.total < b.total; });
    std::fprintf(stderr, "    (%s: chroma %.2f, key changes %d of %d windows)\n", in.inst, pc.chroma, pc.keyChanges, pc.windows);
    for (size_t i = 0; i < all.size() && i < 10; ++i)
      std::fprintf(stderr, "    %-22s total %+.2f prior %+.2f play %+.2f spectral %+.2f open %.0f %% fold %.0f %% slur %.0f %%\n", all[i].t.label().c_str(), all[i].total,
                   all[i].prior, all[i].play, all[i].spectral, 100 * all[i].openShare, 100 * all[i].foldShare, 100 * all[i].slurShare);
  }
  const TuneScore bb = best(rule, cands);
  out.spectral = best(1, every).t;
  out.heuristic = best(2, every).t;
  out.t = bb.t;
  out.chosen = bb;
  out.standard = score(stdT, rule);
  out.standard.openShare = p0.openShare;
  out.rule = refused ? "the harmonics' guitar stays in standard tuning: PJ_GTR_TUNING/CAPO not followed" : ft || fc ? "PJ_GTR_TUNING/CAPO" : ruleS;
  char b[512];
  std::string reason = bb.why;
  if (bb.foldShare + 1e-9 < p0.foldShare) reason = std::string("the low notes in their octave") + (reason.empty() ? "" : ", ") + reason;
  if (out.t.standard())
    std::snprintf(b, sizeof b, "standard tuning, no capo; %.0f %% of the sound on open strings%s", 100 * p0.openShare,
                  p0.foldShare > 0.005 ? (" (" + std::to_string(int(std::lround(100 * p0.foldShare))) + " % moved by octaves into the compass)").c_str() : "");
  else
    std::snprintf(b, sizeof b, "%s%s%s; %.0f %% of the sound on open strings, was %.0f %%%s", out.t.label().c_str(), reason.empty() ? "" : ", ",
                  reason.c_str(), 100 * bb.openShare, 100 * p0.openShare,
                  p0.foldShare > 0.005 ? (", moved by octaves " + std::to_string(int(std::lround(100 * bb.foldShare))) + " %, was " + std::to_string(int(std::lround(100 * p0.foldShare))) + " %").c_str() : "");
  out.summary = b;
  out.summary += " [" + out.rule + ": " + out.t.label() + " | spectral: " + out.spectral.label() + " | heuristic: " + out.heuristic.label() + "]";
  return out;
}

}  // namespace pajupilli
