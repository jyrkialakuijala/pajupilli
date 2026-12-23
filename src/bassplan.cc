#include "bassplan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <tuple>

#include "basstune.h"
#include "director.h"
#include "knob.h"
#include "rng.h"

namespace pajupilli {

namespace {
// (the open strings: the part's tuning, src/basstune.h planBassTuning(); standard but for an electric bass the director retuned)
struct OpenNow {
  int operator[](int s) const { return planBassTuning().open[s]; }
};
constexpr OpenNow kOpen{};
int stringsNow() { return planBassTuning().strings; }
// The place in its beat: 0 on it, 1 the eighth off it (swung too), 2 elsewhere.
int placeOf(double beat) {
  const double f = beat - std::floor(beat + 0.14);
  return f < 0.14 ? 0 : f > 0.4 && f < 0.78 ? 1 : 2;
}
}  // namespace

BassHand bassHand(const char* instrument) {
  const std::string in = instrument;
  BassHand h;
  struct { const char* name; double slur, slide, scoop, shift, skip; int reach, top, run; bool upright, fretless, third; } const k[] = {
      {"double-bass", 0.7, 1, 1, 1, 1, 2, 67, 2, true, false, false},
      {"electric-bass", 0.9, 0.7, 0.6, 0, 0, 4, 63, 3, false, false, true},
      {"pick-bass", 0.55, 0.7, 0.4, 0, 0, 3, 63, 2, false, false, false},
      {"fretless-bass", 0.9, 1, 0, 0, 0, 4, 62, 2, false, true, false},  // (its scoops are its own)
      {"slap-bass-1", 0.8, 0.4, 0.5, 0, 0, 3, 63, 2, false, false, true},
      {"slap-bass-2", 0.8, 0.4, 0.5, 0, 0, 3, 63, 2, false, false, true}};
  const double all = knob("PJ_BASS_SLUR", 1);
  if (all <= 0) return h;
  for (const auto& x : k)
    if (in == x.name) {
      h.slur = all * x.slur;
      h.slide = knob("PJ_BASS_SLUR_SLIDE", 1) * x.slide;
      h.scoop = knob("PJ_BASS_SLUR_SCOOP", 1) * x.scoop;
      h.shift = knob("PJ_BASS_SLUR_SHIFT", 1) * x.shift;
      h.skip = knob("PJ_BASS_SLUR_SKIP", 1) * x.skip;
      h.reach = x.reach;
      h.top = x.top;
      h.run = x.run;
      h.upright = x.upright;
      h.fretless = x.fretless;
      h.third = x.third;
    }
  return h;
}

BassPlan planBassSlurs(const std::vector<BassSlurNote>& notes, const std::vector<RiffBand>& band, double quarter, double barBeats,
                       const BassHand& hand, const FreePlan& free) {
  BassPlan plan;
  plan.strokes.resize(notes.size());
  if (!hand.any() || notes.size() < 2) return plan;
  static const bool kDebug = knob("PJ_BASS_SLUR_DEBUG", 0) > 0;
  const double q = std::max(0.1, quarter);
  const size_t n = notes.size();
  auto& st = plan.strokes;
  // What it is: on the grid or played in; the loudness as it goes.
  size_t grid = 0;
  for (const BassSlurNote& x : notes) {
    const double b = x.beat * 12;
    grid += std::fabs(b - std::round(b)) < 0.06;
  }
  const bool onGrid = grid >= 0.9 * n;
  const double steps = onGrid ? 12 : 4;
  std::vector<double> ioi(n, 10.0), mean(n, 0.0);
  std::vector<char> chord(n, 0), want(n, 0);  // want: 1 slur, 2 slide
  double m = notes[0].vel;
  for (size_t j = 0; j < n; ++j) {
    if (j) ioi[j] = notes[j].t - notes[j - 1].t;
    if (!notes[j].dead) m += 0.12 * (notes[j].vel - m);
    mean[j] = m;
    if (j && ioi[j] < 0.03) chord[j] = chord[j - 1] = 1;
  }
  auto plain = [&](size_t j) { return !chord[j] && !notes[j].dead && notes[j].key >= kOpen[0] && notes[j].key <= hand.top; };
  // A figure: the place in the bar, the intervals into and before the note, the rhythm; the fourth bar of four its own.
  std::map<std::tuple<int, int, int, int, int>, int> figures;
  auto figure = [&](size_t j) {
    const int bar = int(std::floor((notes[j].beat + 0.1) / barBeats));
    const int place = int(std::lround((notes[j].beat - bar * barBeats) * steps));
    const int iv = j ? notes[j].key - notes[j - 1].key : 0, iv0 = j > 1 ? notes[j - 1].key - notes[j - 2].key : 0;
    const int rhythm = j ? int(std::lround((notes[j].beat - notes[j - 1].beat) * steps)) : 0;
    auto it = figures.insert({{place, iv, iv0, rhythm, bar % 4 == 3}, int(figures.size()) + 1}).first;
    return it->second;
  };
  auto bass1 = [&](double beat) { const double x = beat + 0.1 - barBeats * std::floor((beat + 0.1) / barBeats); return x < 0.25; };
  auto fourth = [&](double beat) { return int(std::floor((beat + 0.1) / barBeats)) % 4 == 3; };
  int slurs = 0, slides = 0, runs = 0, shifts = 0, scoops = 0, skips = 0, thirds = 0;

  // 1. The joins wished for.
  auto joinable = [&](size_t j) {
    if (j == 0 || !plain(j) || !plain(j - 1) || notes[j].slap) return false;
    const int iv = std::abs(notes[j].key - notes[j - 1].key);
    if (iv == 0 || iv > hand.reach || !free.at(notes[j].beat) || ioi[j] < 0.055) return false;
    return notes[j].t - notes[j - 1].off < 0.35 * ioi[j] + 0.02;
  };
  auto accent = [&](size_t j) { return notes[j].vel > mean[j] + 12 || notes[j].vel > notes[j - 1].vel + 14; };
  // The chromatic runs first.
  std::vector<char> run(n, 0);
  for (size_t j = 1; j + 1 < n;) {
    const int way = notes[j].key - notes[j - 1].key;
    size_t e = j;
    while (std::abs(way) == 1 && e < n && joinable(e) && notes[e].key - notes[e - 1].key == way && ioi[e] <= 0.22) ++e;
    if (e - j < 2) { ++j; continue; }
    if (Rng(streamSeed(Stream::kBassSlur, uint32_t(figure(j)))).unit() < 0.75 * hand.slur) {
      int since = 0;
      for (size_t k = j; k < e; ++k) {
        // (Picked again after so many, on a beat where there is one, or leant on.)
        if (since >= hand.run || accent(k) || (since >= 2 && placeOf(notes[k].beat) == 0)) { since = 0; continue; }
        want[k] = hand.upright || hand.fretless ? 2 : 1;
        ++since;
      }
      ++runs;
    }
    for (size_t k = j; k < e; ++k) run[k] = 1;
    j = e;
  }
  for (size_t j = 1; j < n; ++j) {
    if (run[j] || !joinable(j)) continue;
    const BassSlurNote &x = notes[j], &b = notes[j - 1];
    const int iv = x.key - b.key, a = placeOf(x.beat);
    Rng r(streamSeed(Stream::kBassHalfStep, uint32_t(figure(j))));
    const double u = r.unit(), u2 = r.unit(), u3 = r.unit();
    const double len = std::max(x.off - x.t, j + 1 < n ? std::min(ioi[j + 1], 4.0) : 0.0);
    const double said = b.off > x.t + 0.015 ? 1.35 : 1.0;
    if (ioi[j] < 0.42) {
      double pr = a == 0 ? (bass1(x.beat) ? 0.12 : 0.5) : a == 1 ? 0.28 : 0.42;
      if (ioi[j] < 0.12) pr += 0.12;
      pr *= std::abs(iv) == 1 ? 1.15 : std::abs(iv) == 2 ? 1.0 : std::abs(iv) == 3 ? 0.5 : 0.25;
      if (accent(j)) pr *= 0.12;
      else if (x.vel < b.vel - 6) pr *= 1.4;
      if (fourth(x.beat)) pr *= 1.25;
      // (An upright's left hand: low on the neck a whole tone is hard to hammer.)
      if (hand.upright && std::abs(iv) == 2 && std::min(x.key, b.key) < 41) pr *= 0.45;
      // (E2 and E3 lie on the body's resonance near 165 Hz and are gone soon: plucked.)
      if (hand.upright && (x.key == 40 || x.key == 52)) pr *= 0.35;
      // (Eighths of a line at leisure are said one by one.)
      pr *= std::clamp((0.5 - ioi[j]) / 0.22, 0.35, 1.0);
      // Upright walking-bass hammer/pull style gate (PJ_BASS_WALK_HAMMER: auto (default: bebop/jazz
      // articulates cleanly with right-hand fingers x0.25, village/folk keeps full), 1 always, 0 never;
      // OrchestraReview Guitars p.2146).
      if (hand.upright) {
        static const int kWalkHam = [] {
          const char* s = std::getenv("PJ_BASS_WALK_HAMMER");
          if (!s || !*s || std::strcmp(s, "auto") == 0) return -1;
          // (the words the other knobs know: off, false, no, 0; on, true, yes, a number over 0)
          return knob("PJ_BASS_WALK_HAMMER", -1) < 0 ? -1 : knob("PJ_BASS_WALK_HAMMER", -1) > 0 ? 1 : 0;
        }();
        if (kWalkHam == 0) pr = 0.0;
        else if (kWalkHam < 0 && jazzPiece()) pr *= 0.25;
      }
      if (u < hand.slur * said * pr) {
        want[j] = 1;
        if (std::abs(iv) == 1 && ioi[j] >= 0.1) want[j] = u2 < (hand.upright ? 0.8 : 0.3 * hand.slide) ? 2 : 1;
        if (hand.fretless) want[j] = 2;
        // (An upright's string has lost 10 dB in a third of a second: a slower half step onto a beat is plucked, shifted into.)
        if (hand.upright && ioi[j] > 0.26 && a == 0) want[j] = 0;
      }
    }
    if (!want[j] && std::abs(iv) <= 2 && ioi[j] > 0.14 && ioi[j] < 0.8 && len > 1.6 * std::min(ioi[j], 0.4) && !accent(j) &&
        u3 < hand.slide * said * 0.16 * (bass1(x.beat) ? 0.4 : 1.0))
      want[j] = 2;
    // Pairs: no more than one in a row outside a run (two among sixteenths, now and then).
    if (want[j] && want[j - 1] && (ioi[j] > 0.16 || r.unit() > 0.35)) want[j] = 0;
    if (want[j] && j > 1 && want[j - 1] && want[j - 2]) want[j] = 0;
  }

  // 2. The skips: a dead note put in, live and slid into its beat, every four bars at most.
  double lastSkip = -1e9;
  for (size_t j = 0; j + 1 < n && hand.skip > 0; ++j) {
    const BassSlurNote &x = notes[j], &y = notes[j + 1];
    if (!x.added || !plain(j + 1) || y.slap || accent(j + 1) || !free.at(y.beat)) continue;
    if (bass1(y.beat) || y.t - x.t > 0.3 || y.t - x.t < 0.07 || y.beat - lastSkip < 4 * barBeats || y.key - 1 < kOpen[0] + 1) continue;
    Rng r(streamSeed(Stream::kBassBlueThird, uint32_t(j)));
    if (r.unit() > 0.4 * hand.skip) continue;
    const bool down = j > 0 && notes[j - 1].key > y.key;
    const int from = down && r.unit() < 0.6 ? 1 : -1;
    st[j].key = y.key + from;
    want[j + 1] = 2;
    lastSkip = y.beat;
    ++skips;
  }
  auto keyOf = [&](size_t j) { return st[j].key >= 0 ? st[j].key : notes[j].key; };

  // 3. The strings: a chain of joined notes on one, where the hand is.
  double at = 3;
  for (size_t j = 0; j < n;) {
    size_t e = j + 1;
    while (e < n && want[e]) ++e;
    if (e - j < 2) {
      if (plain(j)) {
        double best = 1e9, f = 0;
        for (int s = 0; s < stringsNow(); ++s) {
          const int p = notes[j].key - kOpen[s];
          if (p >= 0 && p <= 20 && std::fabs(p - at) + 0.3 * p < best) { best = std::fabs(p - at) + 0.3 * p; f = p; }
        }
        if (f > 0) at += 0.4 * (f - at);
      }
      j = e;
      continue;
    }
    int lo = 127, hi = 0;
    for (size_t k = j; k < e; ++k) { lo = std::min(lo, keyOf(k)); hi = std::max(hi, keyOf(k)); }
    int best = -1;
    double cost = 1e9;
    bool open = false;
    for (int s = 0; s < stringsNow(); ++s) {
      const int f0 = lo - kOpen[s], f1 = hi - kOpen[s];
      if (f0 < 0 || f1 > (hand.upright ? 22 : 20)) continue;
      // (An open string is hammered from and pulled off to, not slid to.)
      bool ok = true;
      if (f0 == 0)
        for (size_t k = j; k < e; ++k)
          if (keyOf(k) == lo && ((want[k] == 2 && k > j) || (k + 1 < e && want[k + 1] == 2) || hand.fretless)) ok = false;
      if (!ok) continue;
      // (Not where the neck takes the G string's sound, the dead spot: research/bass_section.md 2.2.)
      const double c = (f0 == 0 ? 0.6 : std::fabs(0.5 * (f0 + f1) - at) + 0.3 * f0) + (!hand.upright && kOpen[s] == 43 && f1 >= 5 && f0 <= 7 ? 20.0 : 0.0);
      if (c < cost) { cost = c; best = s; open = f0 == 0; }
    }
    if (best < 0 || cost > 9) {
      for (size_t k = j + 1; k < e; ++k) want[k] = 0;
      for (size_t k = j; k < e; ++k)
        if (st[k].key >= 0) { st[k].key = -1; --skips; }
      j = e;
      continue;
    }
    if (!open) at += 0.6 * (0.5 * (lo + hi) - kOpen[best] - at);
    for (size_t k = j; k < e; ++k) {
      st[k].string = best;
      st[k].joins = k + 1 < e;
      if (k == j) continue;
      Rng r(streamSeed(Stream::kBassFigure4, uint32_t(figure(k))));
      const int iv = keyOf(k) - keyOf(k - 1);
      const double gap = notes[k].t - notes[k - 1].t;
      if (want[k] == 1) {
        st[k].how = BassStroke::kSlur;
        st[k].secs = hand.upright ? 0.012 : 0.004;
        st[k].lead = hand.upright ? 0.011 : 0.004;
        ++slurs;
      } else {
        st[k].how = BassStroke::kSlide;
        st[k].from = -iv;
        const double base = hand.fretless ? 0.028 + 0.012 * std::abs(iv) : 0.03 + 0.016 * std::abs(iv);
        st[k].secs = std::clamp((base + 0.02 * r.unit()) * (1 + std::clamp((gap - 0.25) / 0.4, 0.0, 1.0)), 0.02, std::max(0.02, 0.3 * gap));
        st[k].lead = 0.55 * st[k].secs;
        ++slides;
      }
    }
    j = e;
  }

  // 4. The shifts: a walk's half step, the finger under way before the next is plucked (hardly a whole one).
  if (hand.shift > 0)
    for (size_t j = 1; j < n; ++j) {
      if (want[j] || st[j].string >= 0 || st[j - 1].how != BassStroke::kPluck || st[j - 1].key >= 0 || !joinable(j) || ioi[j] < 0.24 || ioi[j] > 0.9) continue;
      const int iv = notes[j].key - notes[j - 1].key, lo = std::min(notes[j].key, notes[j - 1].key);
      Rng r(streamSeed(Stream::kBassFigure5, uint32_t(figure(j))));
      const double pr = (std::abs(iv) == 1 ? 0.35 : 0.08) * (bass1(notes[j].beat) ? 1.0 : placeOf(notes[j].beat) == 0 ? 0.6 : 0.2);
      const double u = r.unit(), u2 = r.unit();
      if (u > hand.shift * pr) continue;
      int s = st[j - 1].string;
      if (s < 0) {
        double cost = 1e9;
        for (int k = 0; k < stringsNow(); ++k)
          if (lo - kOpen[k] >= 1 && lo - kOpen[k] <= 12 && 0.5 * (lo - kOpen[k]) < cost) { cost = 0.5 * (lo - kOpen[k]); s = k; }
      }
      if (s < 0 || lo - kOpen[s] < 1 || notes[j - 1].slap) continue;
      st[j - 1].string = st[j].string = s;
      st[j - 1].joins = true;
      st[j - 1].shift = iv;
      st[j - 1].shiftSecs = std::clamp(0.05 + 0.04 * u2, 0.03, 0.3 * ioi[j]);
      st[j - 1].shiftIn = -st[j - 1].shiftSecs;  // (against the next's event: midifile.cc)
      ++shifts;
    }

  // 5. The scoops; an electric's major third from the minor.
  size_t bi = 0;
  double bandBack = 8;  // (the band's longest note, s: how far back one still sounding can have begun)
  for (const auto& b : band) bandBack = std::max(bandBack, std::min(b.off - b.t, 60.0));
  for (size_t j = 0; j < n && hand.scoop > 0; ++j) {
    if (!plain(j) || want[j] || st[j].string >= 0 || (j && st[j - 1].joins) || notes[j].slap || !free.at(notes[j].beat)) continue;
    const double sound = notes[j].off - notes[j].t, before = j ? notes[j].t - notes[j - 1].off : 10;
    Rng r(streamSeed(Stream::kBassFigure6, uint32_t(figure(j))));
    const double u = r.unit(), u2 = r.unit(), u3 = r.unit();
    int s = -1;
    double cost = 1e9;
    for (int k = 0; k < stringsNow(); ++k) {
      const int f = notes[j].key - kOpen[k];
      if (f >= 2 && f <= 14 && 0.5 * f + 0.3 * std::fabs(f - 4) < cost) { cost = 0.5 * f + 0.3 * std::fabs(f - 4); s = k; }
    }
    if (s < 0) continue;
    bool third = false;
    if (hand.third && sound > 0.14 && placeOf(notes[j].beat) != 2) {
      // (Over the bar's first bass note: a major third the band has too, without the minor.)
      size_t k = j;
      while (k > 0 && notes[k - 1].beat > std::floor((notes[j].beat + 0.1) / barBeats) * barBeats - 0.1) --k;
      while (bi < band.size() && band[bi].t < notes[j].t - bandBack) ++bi;
      double maj = 0, mnr = 0;
      for (size_t i = bi; i < band.size() && band[i].t < notes[j].t + 0.5 * q; ++i) {
        const double over = std::min(band[i].off, notes[j].t + 0.5 * q) - std::max(band[i].t, notes[j].t - 0.02);
        if (over <= 0.02) continue;
        if (band[i].key % 12 == notes[j].key % 12) maj += over;
        if ((band[i].key + 1) % 12 == notes[j].key % 12) mnr += over;
      }
      third = k < j && (notes[j].key - notes[k].key + 120) % 12 == 4 && maj > 0.05 && mnr == 0;
    }
    if (third && u < 0.45 * hand.scoop) {
      st[j].how = BassStroke::kScoop;
      st[j].hammer = true;
      st[j].secs = std::clamp(0.045 + 0.03 * u2, 0.03, 0.4 * sound);
      ++thirds;
    } else if (sound > 0.4 && sound > 0.8 * q && u < hand.scoop * (before > 0.25 * q ? 0.2 : 0.1)) {
      st[j].how = BassStroke::kScoop;
      st[j].secs = 0.05 + 0.04 * u2;
    } else {
      continue;
    }
    (void)u3;
    st[j].string = s;
    st[j].from = -1;
    st[j].lead = 0.5 * st[j].secs;
    scoops += !st[j].hammer;
  }

  if (kDebug) {
    static const char* const kHow[] = {"pluck", "slur", "slide", "scoop"};
    for (size_t j = 0; j < n; ++j)
      if (st[j].planned())
        std::fprintf(stderr, "    bass %8.3f beat %7.2f key %d v%d s%d f%d %s%s %.0f ms%s%s\n", notes[j].t, notes[j].beat, keyOf(j), notes[j].vel, stringsNow() - st[j].string,
                     keyOf(j) - kOpen[std::max(0, st[j].string)], kHow[st[j].how], st[j].hammer ? " (hammered)" : "", 1e3 * st[j].secs, st[j].joins ? " joins" : "",
                     st[j].shift ? " shifts" : "");
  }
  if (slurs + slides + shifts + scoops + thirds > 0) {
    char say[300];
    std::snprintf(say, sizeof say, "%d hammered or pulled, %d slid by a finger (%d chromatic runs, %d slurred skips), %d shifts, %d scoops, %d thirds from the minor, of %zu notes",
                  slurs, slides, runs, skips, shifts, scoops, thirds, n);
    plan.summary = say;
  }
  return plan;
}

// The jazz and blues ornaments (bassplan.h, 2).
namespace {

// What sounds of the band in (t, t + d): weights by pitch class.
// (longest: the band's longest note, longestOf: how far back one still sounding can have begun)
double longestOf(const std::vector<BassOrnBand>& band) {
  double m = 4;
  for (const BassOrnBand& b : band) m = std::max(m, b.off - b.t);
  return std::min(m, 60.0);
}

void heard(const std::vector<BassOrnBand>& band, double longest, double t, double d, double (&w)[12]) {
  std::fill(w, w + 12, 0.0);
  auto it = std::lower_bound(band.begin(), band.end(), t - longest, [](const BassOrnBand& b, double v) { return b.t < v; });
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
  static const bool kSolo = knob("PJ_BLUES_SOLO", 1) > 0;
  const double longest = longestOf(band);
  int chords = 0, bassBars = 0, sevenths = 0;
  int root[12] = {}, bassRoot[12] = {};
  double pcCount[12] = {}, pcAll = 0;
  for (std::size_t i = 0; i < bass.size(); ++i) {
    const int pc = ((bass[i].key % 12) + 12) % 12;
    pcCount[pc] += 1;
    pcAll += 1;
    const double pos = bass[i].beat - bar * std::floor(bass[i].beat / bar + 1e-6);
    if (pos > 0.1) continue;
    ++bassBars;
    ++bassRoot[pc];
    double w[12];
    heard(band, longest, bass[i].t, std::max(0.8, bass[i].off - bass[i].t), w);
    double all = 0;
    for (double x : w) all += x;
    if (all <= 0) continue;
    ++chords;
    ++root[pc];
    sevenths += w[(pc + 10) % 12] > 0.06 * all && w[(pc + 11) % 12] < 0.5 * w[(pc + 10) % 12] && w[(pc + 4) % 12] > 0.04 * all;
  }
  for (const BassOrnBand& b : band) { pcCount[((b.key % 12) + 12) % 12] += 0.5; pcAll += 0.5; }
  const int* useRoot = chords > 0 ? root : bassRoot;
  const int useBars = chords > 0 ? chords : bassBars;
  int best = 0;
  double bestShare = 0;
  for (int t = 0; t < 12; ++t) {
    const double s = useRoot[t] + useRoot[(t + 5) % 12] + useRoot[(t + 7) % 12];
    // (as many for two tonics, a piece on one chord: the one the bass stands on most)
    if (s > bestShare || (s == bestShare && useRoot[t] > useRoot[best])) { bestShare = s; best = t; }
  }
  const double sh = useBars ? bestShare / useBars : 0, sv = chords ? double(sevenths) / chords : 0;
  // Blues colour over the tonic (b3, b5/#4, b7): catches sparse-comping blues (e.g. 100 % I-IV-V with
  // 15 % downbeat b7s) and solo/one-chord Delta boogies where `band` is empty (OrchestraReview Guitars #11).
  const double blueShare = pcAll > 0 ? (pcCount[(best + 3) % 12] + pcCount[(best + 6) % 12] + pcCount[(best + 10) % 12]) / pcAll : 0;
  // (those three are the natural minor's own notes too, all but the b5: they are blue only against a major third, or with
  // the b5 among them. Until 2026-12-20 a plain minor i-iv-v was read as a blues. PJ_BLUES_MINOR=1: so)
  static const bool kMinorToo = knob("PJ_BLUES_MINOR", 0) > 0;
  const bool blue = kMinorToo || pcCount[(best + 4) % 12] >= 0.3 * pcCount[(best + 3) % 12] || pcCount[(best + 6) % 12] >= 0.03 * pcAll;
  const bool yes = (chords >= 12 && sh >= 0.85 && sv >= 0.45) ||
                   (kSolo && bassBars >= 8 && sh >= 0.90 && (sv >= 0.12 || (blueShare >= 0.10 && blue)));
  if (why) {
    char s[160];
    std::snprintf(s, sizeof s, "%s: %d %% of the bars on I, IV and V, the flat seventh in %d %%%s",
                  yes ? "blues" : "not blues", int(100 * sh), int(100 * sv),
                  (yes && !(chords >= 12 && sh >= 0.85 && sv >= 0.45)) ? " (blues colour/boogie)" : "");
    *why = s;
  }
  return yes;
}

BassOrnPlan planBassOrn(const std::vector<BassOrnNote>& notes, const std::vector<BassOrnBand>& band, double beatLen, double bar, int style, bool electric, int seed) {
  BassOrnPlan plan;
  plan.shorten.assign(notes.size(), 1.0);
  const double orn = knob("PJ_BASS_ORN", 1), slurs = knob("PJ_BASS_SLURS", 1) * std::max(0.0, knob("PJ_BASS_SLUR", 1)) * (orn > 0 ? 1.0 : 0.0);
  if (orn <= 0 || notes.size() < 8 || style == 0) return plan;
  // On the grid, or played?
  int grid = 0;
  for (const BassOrnNote& n : notes) grid += std::fabs(n.beat * 12 - std::round(n.beat * 12)) < 0.14 || std::fabs(n.beat * 16 - std::round(n.beat * 16)) < 0.18;
  if (grid < int(0.85 * double(notes.size()))) return plan;
  const bool blues = style == 2;
  const double longest = longestOf(band);
  plan.blues = blues;
  Rng rng(streamSeed(Stream::kBassPlan, seed));
  int graces = 0, rubs = 0, joined = 0, falls = 0, hiccups = 0, shorts = 0;
  double lastOrn = -1e9;
  const double gapMin = 1.9 * beatLen;
  const BassTuning tuned = electric ? planBassTuning() : BassTuning();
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
      for (int si = 0; si < tuned.strings; ++si) onOne |= lo >= tuned.open[si] && std::max(n.key, notes[i - 1].key) - tuned.open[si] <= 8;  // (one string, in the low positions)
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
    if (root >= 0) heard(band, longest, n.t, std::max(0.4, len), w);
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
