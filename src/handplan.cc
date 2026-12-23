#include "handplan.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>

#include "director.h"
#include "knob.h"
#include "rng.h"

namespace pajupilli {

namespace {
struct Group {
  std::vector<size_t> n;  // by key
  double t = 0, last = 0, beat = 0;
  int bar = 0;
  double in = 0;          // its beat in the bar
  bool strum = false, pinch = false, over = false;
};
enum Kind { kPlain, kSkank, kFour, kBassChord, kWaltz, kSixteen, kBallad, kFolk, kDrive };
const char* const kKind[] = {"as it comes", "skank", "four to the bar", "bass and chord", "waltz", "sixteenths", "ballad", "folk strum", "all down"};
}  // namespace

HandPlan planHand(const std::vector<HandNote>& notes, const std::vector<RiffBand>& band, double quarter, double barBeats,
                  const char* instrument) {
  HandPlan plan;
  static const double kPattern = knob("PJ_GUITAR_PATTERN", 1), kThumb = knob("PJ_GUITAR_THUMB", 1), kGhost = knob("PJ_GUITAR_GHOST", 1);
  static const bool kDebug = knob("PJ_GUITAR_HANDSDEBUG", 0) > 0;
  if (notes.empty() || knob("PJ_GUITAR_HANDS", 1) <= 0) return plan;
  const std::string in = instrument;
  const bool nylon = in == "nylon-guitar" || in == "flamenco-guitar", steel = in == "steel-guitar" || in == "slide-guitar", clean = in == "clean-guitar", muted = in == "muted-guitar";
  const bool driven = in == "overdriven-guitar" || in == "distortion-guitar";  // (a power chord's hand)
  const double q = std::clamp(quarter, 0.2, 2.0), bb = std::max(1.0, barBeats);

  // What comes together: each onset within 25 ms of the one before and 70 ms in all (a chord written spread).
  std::vector<Group> g;
  for (size_t i = 0; i < notes.size(); ++i) {
    const HandNote& x = notes[i];
    if (!g.empty() && x.t - g.back().last < 0.025 && x.t - g.back().t < 0.07) {
      g.back().n.push_back(i);
      g.back().last = x.t;
    } else {
      Group y;
      y.n = {i};
      y.t = y.last = x.t;
      y.beat = x.beat;
      g.push_back(y);
    }
  }
  const size_t G = g.size();
  int grid = 0, all = 0;
  double vm = 0, vv = 0;
  for (const HandNote& x : notes) vm += x.vel / double(notes.size());
  for (const HandNote& x : notes) vv += (x.vel - vm) * (x.vel - vm) / double(notes.size());
  // (Its own dynamics: a third of the plan's; one velocity throughout: all of it.)
  const double flat = std::clamp(1.3 - std::sqrt(vv) / 8, 0.33, 1.0);
  for (size_t i = 0; i < G; ++i) {
    Group& x = g[i];
    std::sort(x.n.begin(), x.n.end(), [&](size_t a, size_t b) { return notes[a].key < notes[b].key; });
    x.bar = int(std::floor((x.beat + 0.06) / bb));
    x.in = std::max(0.0, x.beat - x.bar * bb);
    const double f = x.beat * 4 - std::round(x.beat * 4), f3 = x.beat * 3 - std::round(x.beat * 3);
    ++all;
    grid += std::fabs(f) < 0.16 || std::fabs(f3) < 0.14;
  }
  const bool onGrid = grid > 0.75 * all;
  std::vector<double> chordy(G), strummy(G);
  for (size_t i = 0; i < G; ++i) {
    size_t n = 0, c3 = 0, c4 = 0;
    for (size_t j = i; j-- > 0 && g[i].beat - g[j].beat <= 4 && i - j < 24;) { ++n; c3 += g[j].n.size() >= 3; c4 += g[j].n.size() >= 4; }
    for (size_t j = i; j < G && g[j].beat - g[i].beat <= 4 && j - i < 24; ++j) { ++n; c3 += g[j].n.size() >= 3; c4 += g[j].n.size() >= 4; }
    chordy[i] = c3 / double(n);
    strummy[i] = c4 / double(n);
    const std::vector<size_t>& v = g[i].n;
    if (v.size() >= 2 && v.size() <= 4 && g[i].last - g[i].t < 0.012)
      for (size_t k = 0; k + 1 < v.size(); ++k) g[i].pinch = g[i].pinch || notes[v[k + 1]].key - notes[v[k]].key >= 10;
    if (v.size() == 1 && i + 2 < G && g[i + 1].n.size() <= 2 && notes[v[0]].off > g[i + 2].t + 0.03 && notes[g[i + 1].n[0]].key > notes[v[0]].key) g[i].over = true;
  }
  for (size_t i = 0; i < G; ++i) {
    const size_t n = g[i].n.size();
    // (Three notes where most are chords; four unless it is a picked texture; a bare hand has no more than five fingers to pluck with.)
    g[i].strum = n >= 5 || (n == 4 && (strummy[i] >= 0.3 || chordy[i] >= 0.5)) || (n == 3 && (strummy[i] >= 0.35 || chordy[i] >= 0.6) && !g[i].pinch);
    if (n == 4 && g[i].pinch && strummy[i] < 0.6 && !steel) g[i].strum = false;
    if (driven && n <= 3) g[i].strum = false;
  }
  // A fingerstyle block (bossa nova, choro, a classical accompaniment): on the nylon guitar a chord of three or four
  // notes over a bass the thumb plays on its own (single low notes between the chords, within the 4 beats round) is
  // plucked by i-m-a together, a pinch of the fingers, not strummed: no up strokes. (The bossa review: a
  // three-note chord over a thumb bass came out as a folk strum, 24 down and 8 up. PJ_GUITAR_BLOCK=0: as before.)
  // The owner (2026-12-14, f14): the strum "more modest and more interesting in the long run", the block "more energetic and
  // joyful but can become boring sooner": the block only in the loudest third of the four-bar phrases (by their notes' mean
  // velocity, at least one phrase), the strum elsewhere. PJ_GUITAR_BLOCK: 1 by the phrase (the default), 2 always, 0 never.
  static const int kBlock = int(knob("PJ_GUITAR_BLOCK", 1));
  std::map<int, std::pair<double, int>> phraseVel;  // (a four-bar phrase: its notes' summed velocity, how many)
  for (size_t i = 0; i < G; ++i)
    for (size_t k : g[i].n) { auto& pv = phraseVel[g[i].bar / 4]; pv.first += notes[k].vel; ++pv.second; }
  std::vector<std::pair<double, int>> byLevel;
  for (const auto& [ph, pv] : phraseVel) byLevel.push_back({pv.first / pv.second, ph});
  std::sort(byLevel.rbegin(), byLevel.rend());
  std::set<int> hot;
  for (size_t k = 0; k < std::max<size_t>(1, (byLevel.size() + 2) / 3) && k < byLevel.size(); ++k) hot.insert(byLevel[k].second);
  auto blockPhrase = [&](int bar) { return kBlock >= 2 || hot.count(bar / 4) > 0; };
  if (kBlock > 0 && nylon) {
    // (From 2026-12-17 to 2026-12-20 a second knob plucked every phrase where 40 % of the chords lie over a thumb bass, which is
    // every bossa, over the owner's rule above: PJ_GUITAR_BLOCK=2 is that.)
    std::vector<char> hasThumb(G, 0);
    for (size_t i = 0; i < G; ++i) {
      const std::vector<size_t>& v = g[i].n;
      if (!g[i].strum || v.size() < 3 || v.size() > 4 || notes[v.back()].key - notes[v.front()].key > 12 || notes[v.front()].key < 52) continue;
      int thumb = 0;
      auto bass = [&](size_t j) { return g[j].n.size() == 1 && notes[g[j].n[0]].key < notes[v.front()].key - 4; };
      for (size_t j = i; j-- > 0 && thumb < 2 && g[i].beat - g[j].beat <= 4;) thumb += bass(j);
      for (size_t j = i + 1; j < G && thumb < 2 && g[j].beat - g[i].beat <= 4; ++j) thumb += bass(j);
      if (thumb >= 2) hasThumb[i] = 1;
    }
    for (size_t i = 0; i < G; ++i) {
      if (!hasThumb[i]) continue;
      if (blockPhrase(g[i].bar)) g[i].strum = false;
    }
  }

  // The tool, bar by bar: the cost of each over the bars, a change costing 6 (2 where there is a second's rest before).
  const int b0 = g.front().bar, B = g.back().bar - b0 + 1;
  std::vector<std::array<double, 2>> cost(B, std::array<double, 2>{0, 0});  // (0 the pick, 1 bare)
  std::vector<double> rest(B, 10.0);
  std::vector<char> seen(B, 0);
  double until = -10;
  for (size_t i = 0; i < G; ++i) {
    auto& c = cost[g[i].bar - b0];
    if (!seen[g[i].bar - b0]) { seen[g[i].bar - b0] = 1; rest[g[i].bar - b0] = g[i].t - until; c[1] += steel ? 0.5 : 1.0; }
    for (size_t k : g[i].n) until = std::max(until, notes[k].off);
    if (g[i].pinch) c[0] += clean ? 1.0 : 1.5;
    if (g[i].over) c[0] += clean ? 0.1 : 0.35;
    if (g[i].strum) c[1] += steel ? 0.3 : 0.6;
    if (g[i].n.size() == 1 && !g[i].over) {
      const double ioi = i ? g[i].t - g[i - 1].t : 1.0;
      const bool near = i && notes[g[i].n[0]].t > notes[g[i - 1].n[0]].off - 0.06;
      c[1] += near ? (ioi < 0.14 ? 0.4 : 0.12) : 0.0;
    }
  }
  std::vector<char> bare(B, nylon);
  if (steel || clean) {
    double a = 0, b = 0;
    std::vector<std::array<char, 2>> from(B);
    for (int k = 0; k < B; ++k) {
      const double sw = rest[k] > 1.0 && seen[k] ? 2.0 : 6.0;
      from[k] = {char(b + sw < a), char(a + sw < b ? 0 : 1)};
      const double na = std::min(a, b + sw) + cost[k][0], nb = std::min(b, a + sw) + cost[k][1];
      a = na;
      b = nb;
    }
    char s = b < a;
    for (int k = B; k-- > 0;) { bare[k] = s; s = from[k][s]; }
  }

  const double force = knob("PJ_GUITAR_HANDS", 1);
  if (!nylon && !muted && !driven && force >= 2) std::fill(bare.begin(), bare.end(), char(force < 3));

  // The bass player, if any: how much of the part's time something of the band's sounds below C3.
  auto bassAt = [&](double t) {
    size_t i = std::lower_bound(band.begin(), band.end(), t - 2.0 * q, [](const RiffBand& x, double v) { return x.t < v; }) - band.begin();
    for (; i < band.size() && band[i].t < t + 0.1; ++i)
      if (band[i].key < 48 && band[i].off > t - 1.0 * q) return true;
    return false;
  };

  // The pattern, four bars at a time.
  std::map<int, int> kinds;
  std::vector<int> unitOf(B, 2), kindOf(B, kPlain);
  const bool three = std::fabs(bb - 3) < 0.1, compound = std::fabs(bb - 6) < 0.1 || std::fabs(bb - 1.5) < 0.1 || std::fabs(bb - 4.5) < 0.1;
  size_t from = 0;  // (the window's first group: they lie in the bars' order)
  for (int w = 0; w < B; w += 4) {
    const int e = std::min(B, w + 4);
    int n = 0, on = 0, half = 0, quarterOff = 0, trip = 0, back = 0, lowSingles = 0, bars = 0, prev = -1;
    while (from < G && g[from].bar - b0 < w) ++from;
    for (size_t i = from; i < G && g[i].bar - b0 < e; ++i) {
      const int b = g[i].bar - b0;
      const bool str = g[i].strum || (driven && g[i].n.size() >= 2);
      const double f = g[i].beat + 0.06 - std::floor(g[i].beat + 0.06) - 0.06;
      if (!str) {
        if (g[i].n.size() == 1 && notes[g[i].n[0]].key < 57 && f < 0.1) ++lowSingles;
        continue;
      }
      if (b != prev) { ++bars; prev = b; }
      ++n;
      const int at = int(std::floor(g[i].in + 0.06));
      if (f < 0.1) { ++on; back += at == 1 || at == 3; }
      else if (std::fabs(f - 0.5) < 0.07) ++half;
      else if (std::fabs(f - 1.0 / 3) < 0.05) ++trip;
      else if (f > 0.57 && f < 0.72) ++half;
      else ++quarterOff;
    }
    if (!n) continue;
    int unit = 1;
    if (trip > 0.12 * n) unit = 3;
    else if (quarterOff > 0.08 * n && quarterOff > 1) unit = 4;
    else if (half > 0) unit = 2;
    int kind = kFolk;
    const double perBar = n / double(std::max(1, bars));
    if (driven) kind = kDrive;
    else if (half > 0.75 * n && on < 0.15 * n && n >= 4) kind = kSkank;
    else if (three && lowSingles >= 0.6 * bars) kind = kWaltz;
    else if (lowSingles >= 0.9 * bars && back + half + quarterOff > 0.5 * n && on - back < 0.35 * n) kind = kBassChord;
    else if (three) kind = kWaltz;
    else if (unit == 1 && perBar >= 2.6) kind = kFour;
    else if (unit == 4) kind = kSixteen;
    else if (q > 0.78 && perBar < 4.5) kind = kBallad;
    else if (compound || !onGrid) kind = kPlain;
    for (int b = w; b < e; ++b) { unitOf[b] = unit; kindOf[b] = kind; }
  }

  // The strokes.
  int rasgs = 0, golpes = 0, rollAt = 0;
  const bool flamenco = flamencoPiece();
  int strums = 0, chops = 0, downs = 0, ups = 0, plucked = 0, pinches = 0, fingerBars = 0, alternating = 0, lastBass = -1;
  double lastBassBeat = -10;
  for (int b = 0; b < B; ++b) fingerBars += bare[b] && seen[b];
  for (size_t i = 0; i < G; ++i) {
    const Group& x = g[i];
    const int b = x.bar - b0;
    HandStroke s;
    s.t = x.t;
    s.last = x.last;
    s.bare = bare[b];
    s.strum = x.strum;
    double end = 0;
    for (size_t k : x.n) end = std::max(end, notes[k].off);
    const double next = i + 1 < G ? g[i + 1].t - x.t : 10.0, before = i ? x.t - g[i - 1].t : 10.0, sound = end - x.t;
    Rng r(streamSeed(Stream::kHandBeat, uint32_t(i), uint32_t(int(x.beat * 16))));
    if (x.n.size() >= 2 && (x.strum || (driven && !x.strum))) {
      const double f = x.beat + 0.06 - std::floor(x.beat + 0.06) - 0.06;
      const int at = int(std::floor(x.in + 0.06)), unit = unitOf[b], kind = kindOf[b];
      const bool beat = f < 0.1, off = !beat && f > 0.43 && f < 0.72;
      const bool first = x.in < 0.1, backbeat = beat && !three && (at == 1 || at == 3);
      if (onGrid) {
        // The way, by its place.
        if (unit == 1) s.way = 1;
        else if (unit == 2) s.way = beat ? 1 : -1;
        else if (unit == 3) s.way = f > 0.2 && f < 0.5 ? -1 : 1;
        else { const int six = int(std::lround(f * 4)) & 3; s.way = six & 1 ? -1 : 1; }
        // (Two strokes a triplet apart and the hand would have to come back empty: it goes the other way.)
        if (unit == 3 && f > 0.6 && before < 0.45 * q && i && !plan.strokes.empty() && plan.strokes.back().way > 0) s.way = -1;
        const double rate = q / unit;
        if (kind == kDrive && rate > 0.165) s.way = 1;
        if (kind == kBallad && unit == 2 && q > 0.95) s.way = 1;
        if (kind == kSkank) s.way = q > 0.62 ? 1 : off ? -1 : 1;  // (reggae's chop down, ska's up)
        if (kind == kBassChord && beat) s.way = 1;
        double db = 0;
        const bool push = !beat && x.in > bb - 0.6 && sound > 0.6 * q;  // (held over the bar line)
        switch (kind) {
          case kSkank: db = r.sym() * 0.2; s.speed = 1.2; break;
          case kFour: db = backbeat ? 1.0 : 0.0; s.speed = backbeat ? 1.1 : 1.0; break;
          case kBassChord: db = beat ? -0.3 : -1.0; s.speed = 1.1; break;
          case kWaltz: db = first ? 0.8 : -0.6; s.speed = first ? 1.0 : 1.08; break;
          case kSixteen: db = backbeat ? 1.2 : beat ? 0.3 : off ? -0.2 : -0.9; s.speed = backbeat ? 1.15 : 1.05; break;
          case kBallad: db = first ? 0.6 : beat ? 0.0 : -0.9; s.speed = first && sound > 1.4 * q ? 0.6 : beat ? 0.9 : 0.85; break;
          case kFolk: db = first ? 0.4 : backbeat ? 1.1 : beat ? 0.0 : -0.9; s.speed = backbeat ? 1.1 : beat ? 1.0 : 0.92; break;
          case kDrive: db = beat ? 0.4 : 0.0; break;
          default: db = first ? 0.5 : beat ? 0.0 : -0.6;
        }
        if (push) { db = std::max(db, 0.0) + 0.8; s.speed = 1.08; }
        // Where the music goes: into a new four bars the last two beats grow; a phrase's first stroke leans in.
        if ((b + 1) % 4 == 0 && x.in > bb - 2.1 && kind != kBallad) db += 0.5 * (x.in - (bb - 2.1)) / 2.1;
        if (before > 1.4 * q && i) db += 0.4;
        db += 0.25 * r.sym();
        s.weight = db * flat * kPattern;
        // An up stroke's time; a light one leaves the lowest strings to ring.
        if (s.way < 0 && !driven) s.late = 0.004 * std::clamp(q / 0.5, 0.4, 1.3) * (0.7 + 0.6 * r.unit());
        if (s.way < 0 && db < -0.3 && kPattern > 0) s.skip = x.n.size() >= 5 ? (r.unit() < 0.5 ? 2 : 1) : x.n.size() == 4 ? 1 : 0;
        if (i + 1 == G && sound > 1.2 * q && x.n.size() >= 4) { s.speed = 0.4; s.way = 1; s.skip = 0; }  // (the last chord, let roll)
        // The chop (Strumming.md 5, 6.7): a backbeat's down stroke whose keys the file lets go early (sounding under half the
        // way to the next stroke and under 0.6 of a quarter) is stopped by the palm in the folk strum and in sixteenths, a
        // snare of the guitarist's own; four to the bar and the skank stop theirs by the left hand, as before.
        static const bool kChop = knob("PJ_GUITAR_CHOP", 1) > 0;  // (on since 2026-12-06: "guitar strumming got better"; 0 off)
        if (kChop && s.way > 0 && backbeat && (kind == kFolk || kind == kSixteen) && sound < 0.5 * next && sound < 0.6 * q && i + 1 < G) s.chop = true;
        s.speed = 1 + (s.speed - 1) * std::min(1.0, kPattern);
      }
      // Flamenco's rasgueado (OrchestraReview, guitars 7; Strumming.md 2.3): a run of strokes closer than ~0.15 s is one
      // continuous roll, the fingers flicking out one after another, e-a-m-i down and the i back up, each flick a fast
      // stroke over the strings (~10 ms, x3 a pick's sweep), the roll's accent where the beat falls; a stroke on its own
      // is the index down (or up between two). Its keys come early only by its own short sweep (strumAhead by speed). The
      // golpe: the ring finger's tap on the top with an accented down stroke on the beat (its notes over the part's mean
      // velocity by 6, or a roll's first on a bar's first beat). PJ_GUITAR_RASGUEADO=0: strummed as any other.
      static const bool kRasg = knob("PJ_GUITAR_RASGUEADO", 1) > 0;
      if (kRasg && flamenco && nylon && x.strum) {
        const bool inRoll = i && before < 0.15, rollOn = i + 1 < G && next < 0.15;
        if (inRoll && !plan.strokes.empty() && plan.strokes.back().rasg > 0) rollAt = rollAt % 5 + 1;
        else rollAt = rollOn ? 1 : 0;
        const double f = x.beat + 0.06 - std::floor(x.beat + 0.06) - 0.06;
        const bool onBeat = f < 0.1;
        if (rollAt > 0) {
          s.rasg = rollAt;
          s.way = rollAt == 5 ? -1 : 1;
          s.speed = rollAt == 5 ? 2.5 : 3.0;
          s.weight = (onBeat ? 1.0 : 0.0) + (rollAt == 1 ? -0.8 : rollAt == 2 ? -0.4 : rollAt == 5 ? -0.6 : 0.0) + 0.3 * r.sym();
        } else {
          s.rasg = 4;
          s.way = onBeat || before > 0.4 ? 1 : -1;
          s.speed = 2.2;
          s.weight = (onBeat ? 0.6 : -0.3) + 0.2 * r.sym();
        }
        s.weight *= kPattern;  // (the flick's speed is the technique's own; the weight whole, the rasgueado's accents whatever the part's own dynamics)
        s.late = 0;
        s.skip = 0;
        s.chop = false;
        double vmax = 0;
        for (size_t k : x.n) vmax = std::max(vmax, double(notes[k].vel));
        if (s.way > 0 && onBeat && (vmax >= vm + 6 || (x.in < 0.1 && rollAt <= 1))) s.golpe = (vmax - vm) / 4 + 0.5 * r.sym();
        ++rasgs;
        golpes += s.golpe > -50;
      }
      ++strums;
      chops += s.chop;
      downs += s.way > 0;
      ups += s.way < 0;
      if (x.strum || driven) ++kinds[onGrid ? kind : kPlain];
    } else {
      // The fingers (or the pick's single notes). The thumb's force, the melody's.
      const HandNote& low = notes[x.n[0]];
      const bool bassNote = low.key < 55 && (x.n.size() == 1 || x.pinch || x.n.size() >= 3);
      if (bare[b]) {
        ++plucked;
        pinches += x.pinch;
        if (bassNote) {
          double db = bassAt(x.t) ? -1.0 : 0.5;
          const double f = x.beat + 0.06 - std::floor(x.beat + 0.06) - 0.06;
          if (onGrid && f < 0.1) {
            const bool alt = lastBass >= 0 && std::fabs(x.beat - lastBassBeat - 1) < 0.1;
            if (alt) { db += (int(std::floor(x.in + 0.06)) & 1) ? -0.4 : 0.6; ++alternating; }
            lastBass = low.key;
            lastBassBeat = x.beat;
          }
          s.thumb = (db + 0.2 * r.sym()) * flat * kThumb;
        }
        // The melody: the highest of the beat around it, held.
        bool top = true;
        const int high = notes[x.n.back()].key;
        for (size_t j = i; top && j-- > 0 && g[i].beat - g[j].beat < 1.1;) top = notes[g[j].n.back()].key <= high;
        for (size_t j = i + 1; top && j < G && g[j].beat - g[i].beat < 1.1; ++j) top = notes[g[j].n.back()].key <= high;
        if (top && high >= 59 && (x.n.size() >= 2 || sound > 1.5 * std::min(next, q))) s.melody = 0.8 * flat * kThumb;
      }
    }
    plan.strokes.push_back(s);
  }

  // Ghosts: the pendulum's empty swings in sixteenths (and the skank's beats), where nothing sounds.
  int ghosts = 0;
  if (kGhost > 0 && onGrid && !driven)
    for (size_t i = 0; i + 1 < G; ++i) {
      const int b = g[i].bar - b0;
      if (!g[i].strum || !g[i + 1].strum || (kindOf[b] != kSixteen && kindOf[b] != kSkank) || g[i + 1].beat - g[i].beat > 2.1) continue;
      double end = 0;
      for (size_t k : g[i].n) end = std::max(end, notes[k].off);
      const double unit = kindOf[b] == kSkank ? 2 : 4, len = (g[i + 1].t - g[i].t) / std::max(1e-6, g[i + 1].beat - g[i].beat);
      for (double at = std::ceil(g[i].beat * unit + 0.3) / unit; at < g[i + 1].beat - 0.2 / unit * 2; at += 1 / unit) {
        const double t = g[i].t + (at - g[i].beat) * len;
        if (t < end + 0.05 || t > g[i + 1].t - 0.09) continue;
        const double f = at - std::floor(at + 0.01), inBar = at - std::floor(at / bb) * bb;
        const int slot = int(std::lround(inBar * 4));
        Rng r(streamSeed(Stream::kHandPattern, uint32_t(slot), uint32_t(int(std::floor(at / bb)) & 1)));  // (a two-bar pattern)
        const double back = !three && f < 0.1 && (int(inBar + 0.05) == 1 || int(inBar + 0.05) == 3) ? 1 : 0;
        if (r.unit() > kGhost * (back ? 0.75 : 0.45)) continue;
        Rng r2(streamSeed(Stream::kHandPatternAt, uint32_t(int(at * 4))));
        if (r2.unit() < 0.12) continue;  // (now and then not)
        plan.ghosts.push_back({t, (back ? 0.5 : 0.28) * (0.85 + 0.3 * r2.unit())});
        ++ghosts;
      }
    }

  const int barsIn = int(std::count(seen.begin(), seen.end(), 1));
  char say[300];
  std::snprintf(say, sizeof say, "the hand: %s", nylon ? "bare" : fingerBars == 0 ? "the pick" : "");
  plan.summary = say;
  if (!nylon && fingerBars) {
    std::snprintf(say, sizeof say, fingerBars == barsIn ? "bare" : "bare in %d of %d bars, else the pick", fingerBars, barsIn);
    plan.summary += say;
  }
  if (plucked) { std::snprintf(say, sizeof say, "; %d plucked (%d pinches, %d of an alternating bass)", plucked, pinches, alternating); plan.summary += say; }
  if (strums) {
    std::snprintf(say, sizeof say, "; %d %s%s: %d down, %d up", strums, driven ? "chords" : "strums", onGrid ? "" : " off the grid", downs, ups);
    plan.summary += say;
    for (const auto& [k, n] : kinds) if (n >= 0.1 * strums) { std::snprintf(say, sizeof say, ", %s %.0f %%", kKind[k], 100.0 * n / strums); plan.summary += say; }
    if (ghosts) { std::snprintf(say, sizeof say, ", %d ghosts", ghosts); plan.summary += say; }
    if (rasgs) { std::snprintf(say, sizeof say, "; flamenco: %d strokes in rasgueado, %d golpes", rasgs, golpes); plan.summary += say; }
    if (chops) { std::snprintf(say, sizeof say, ", %d chopped by the palm", chops); plan.summary += say; }
  }
  if (kDebug)
    for (int b = 0; b < B; ++b) {
      if (!seen[b]) continue;
      std::string row;
      for (size_t i = 0; i < G; ++i)
        if (g[i].bar - b0 == b) {
          const HandStroke& s = plan.strokes[i];
          const bool c = g[i].n.size() >= 2 && (g[i].strum || driven);
          std::snprintf(say, sizeof say, " %.2f%s", g[i].in, c ? (s.way > 0 ? (s.weight > 0.4 ? "D" : "d") : s.way < 0 ? (s.weight > 0.4 ? "U" : "u") : "?") : g[i].pinch ? "p" : g[i].n.size() > 1 ? "c" : ".");
          row += say;
          if (s.skip) row += "^";
          if (s.chop) row += ".";
        }
      std::fprintf(stderr, "    bar %3d %s %-14s 1/%d%s\n", b + b0, bare[b] ? "bare" : "pick", kKind[kindOf[b]], unitOf[b] * 4, row.c_str());
    }
  return plan;
}

}  // namespace pajupilli
