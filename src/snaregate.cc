#include "snaregate.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "drumkit.h"  // (kMaxPlanBeats)
#include "knob.h"

namespace pajupilli {

namespace {

// The toms (src/tom.cc): the key's band, the hold, the release (the owner's: racks 50 .. 100 ms and
// 200 .. 400, floors 80 .. 150 and 400 .. 800; a ballad's a third longer within these).
struct TomSet { const char* inst; double lo, hi, hold, release; bool floor; };
constexpr TomSet kToms[6] = {
    {"tom-10", 100, 350, 0.060, 0.22, false}, {"tom-12", 100, 320, 0.070, 0.26, false}, {"tom-13", 90, 300, 0.080, 0.30, false},
    {"tom-14", 75, 250, 0.090, 0.40, true},   {"tom-16", 60, 200, 0.110, 0.50, true},   {"tom-16-low", 50, 200, 0.130, 0.60, true},
};
struct Gates { DrumGate snare, tom[6]; bool close = false; } gGates;

double median(std::vector<double> v) {
  if (v.empty()) return 0;
  std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
  return v[v.size() / 2];
}

// What the snare plays, read without the bar lines (a pickup or a bar of 2/4 shifts them): in each
// window of 16 quarters, on which two of every four quarters its strokes fall (or the third alone,
// half time), and whether it plays there throughout.
struct Reading {
  int strokes = 0, active = 0, backbeat = 0;  // strokes (a flam one); windows with strokes; ... with the backbeat
  double vel = 0, spread = 0;                 // the backbeat strokes' median velocity, and their median deviation
  double onBeat = 0, quiet = 0, drags = 0;    // shares of the strokes: on the backbeat; ghosts; under 70 ms after another
};

Reading read(const DrumGateInput& in) {
  Reading r;
  // (two keys at once, a flam: one stroke, the louder)
  std::vector<DrumStroke> s;
  const double sec = 60 / std::max(20.0, in.bpm);
  for (const DrumStroke& x : in.snare) {
    if (!s.empty() && (x.beat - s.back().beat) * sec < 0.025) {
      s.back().velocity = std::max(s.back().velocity, x.velocity);
      continue;
    }
    s.push_back(x);
  }
  r.strokes = int(s.size());
  if (s.empty()) return r;
  std::vector<double> all, loud;
  for (const DrumStroke& x : s) all.push_back(x.velocity);
  // (the loud strokes: the upper quartile and what is within a third of it)
  std::vector<double> sorted = all;
  std::sort(sorted.begin(), sorted.end());
  const double top = sorted[size_t(0.75 * (sorted.size() - 1))];
  const double strong = top * 0.72, ghost = top * 0.62;
  int on = 0, quiet = 0, drag = 0;
  for (size_t i = 0; i < s.size(); ++i) {
    quiet += s[i].velocity < ghost;
    drag += i > 0 && (s[i].beat - s[i - 1].beat) * sec < 0.070;
  }
  // The windows begin with the snare, at the start of its first group of four quarters, and a stroke a little early on a
  // window's first quarter is that window's. PJ_SNARE_GATE_GRID 1: from the piece's start, such a stroke lost, a
  // window the snare enters or leaves in counted against it, as before.
  static const bool kGrid = knob("PJ_SNARE_GATE_GRID", 0) > 0;
  constexpr double kNear = 0.13;  // (this near a quarter: on it)
  const double base = kGrid ? 0 : 4 * std::floor((s.front().beat + kNear) / 4);
  const auto windowOf = [&](double beat) { return std::max(0, kGrid ? int(beat / 16) : int(std::floor((beat - base + kNear) / 16))); };
  const int nw = windowOf(s.back().beat) + 1;
  std::vector<std::vector<size_t>> win(nw);
  for (size_t i = 0; i < s.size(); ++i) win[size_t(windowOf(s[i].beat))].push_back(i);
  for (int w = 0; w < nw; ++w) {
    if (win[w].empty()) continue;
    const double start = base + 16.0 * w;
    // (where the snare stops, the window ends with its last group of four; under eight quarters it says nothing)
    int len = 16;
    if (!kGrid && (w + 1 == nw || win[w + 1].empty())) {
      len = std::clamp(4 * (int(std::floor((s[win[w].back()].beat - start + kNear) / 4)) + 1), 4, 16);
      if (len < 8 && r.active > 0) continue;
    }
    ++r.active;  // (every window with a stroke: one of one or two is no backbeat, and counts against it)
    if (win[w].size() < 3) continue;
    int bestCover = 0, bestClass = 0, bestMod = 2;
    for (int mod : {2, 4}) {
      if (!kGrid && mod == 4 && bestCover >= 70) break;  // (two of every four already: two strokes missing do not make it half time)
      for (int c = 0; c < mod; ++c) {
        bool hit[16] = {};
        for (size_t i : win[w]) {
          const double b = s[i].beat - start;
          const int q = int(std::lround(b));
          if (q >= 0 && q < len && std::fabs(b - q) < kNear && q % mod == c && s[i].velocity >= strong) hit[q] = true;
        }
        // (... less the share of the window's other quarters struck as hard: a snare on every quarter is no backbeat)
        bool other[16] = {};
        for (size_t i : win[w]) {
          const double b = s[i].beat - start;
          const int q = int(std::lround(b));
          if (q >= 0 && q < len && std::fabs(b - q) < kNear && q % mod != c && s[i].velocity >= strong) other[q] = true;
        }
        int cover = 0, off = 0;
        for (bool h : hit) cover += h;
        for (bool h : other) off += h;
        const int slots = len / mod;
        const int pc = 100 * cover / slots - (2 * off > len - slots ? 100 * off / (len - slots) : 0);  // (half of them or fewer: fills)
        if (pc > bestCover + (mod == 4 ? 20 : 0)) { bestCover = pc; bestClass = c; bestMod = mod; }
      }
    }
    if (bestCover < 70) continue;
    ++r.backbeat;
    for (size_t i : win[w]) {
      const double b = s[i].beat - start;
      const int q = int(std::lround(b));
      if (std::fabs(b - q) < kNear && q % bestMod == bestClass) { ++on; loud.push_back(s[i].velocity); }
    }
  }
  r.vel = median(loud);
  std::vector<double> dev;
  for (double v : loud) dev.push_back(std::fabs(v - r.vel));
  r.spread = median(dev);
  r.onBeat = double(on) / s.size();
  r.quiet = double(quiet) / s.size();
  r.drags = double(drag) / s.size();
  return r;
}

}  // namespace

// The rule. All of:
//   - not jazz, not an orchestra's or a classical reading, sticks throughout, no held rolls, few
//     cross-sticks (under a fifth of the strokes), two or four quarters to the bar;
//   - the band is rock, metal or pop: the overdriven and distorted guitars (GM 30, 31) a tenth of
//     the notes or more, or at 105 .. 170 a minute the synths' (synth bass, synth strings, synth brass, leads,
//     pads) a quarter; and not funk's, R&B's or folk's: no slapped bass or clavinet, brass
//     and saxes under a tenth, the electric pianos under a sixth, the acoustic guitars under a half of
//     the guitars where there are distorted ones, under a tenth where there are none;
//   - the 1980s: the synths 13 % of the notes or more also where the guitars are distorted (the
//     owner of the heavy gated reverb: "nice 1980s sound"; an older rock band's snare stays open, or with
//     PJ_SNARE_GATE_OTHER=1 gets the plain expander);
//   - the snare plays a backbeat: in seven tenths of its 16-quarter windows on two of four
//     quarters (or on the third) throughout, half its strokes on it, at a median velocity of 90
//     or over, even (median deviation 10 or under);
//   - few quiet strokes (a twelfth under 62 % of its loud ones), few drags (under a sixteenth).
// The toms', apart from the snare's (a tom is gated where the snare is left open too). All of:
//   - not jazz, not a classical reading, sticks; a band (an electric bass, an amped reading or distorted
//     guitars; at least 200 melodic notes: not a drum solo);
//   - at least 8 strokes, their median velocity 80 or over, and not a groove on them, quiet and
//     intricate: not in over half of the windows with toms ten strokes or more, nor over a quarter of them quiet.
std::string planDrumGates(const DrumGateInput& in) {
  static const int kMode = int(knob("PJ_SNARE_GATE", 1)), kTomMode = int(knob("PJ_TOM_GATE", 0));
  gGates = Gates();
  DrumGate& g = gGates.snare;
  // (a broken file's delta times: no tables so long, no cast out of range)
  for (const std::vector<DrumStroke>* v : {&in.snare, &in.toms})
    for (const DrumStroke& x : *v)
      if (!(std::fabs(x.beat) < kMaxPlanBeats)) return "  (the drums' gates: not planned, a stroke at a beat past any piece's)\n";
  g.range = knob("PJ_SNARE_GATE_RANGE", g.range);
  g.body = knob("PJ_SNARE_GATE_BODY", g.body);
  g.thresh = knob("PJ_SNARE_GATE_THRESH", g.thresh);
  g.lo = knob("PJ_SNARE_GATE_LO", g.lo);
  g.hi = knob("PJ_SNARE_GATE_HI", g.hi);
  g.hold = knob("PJ_SNARE_GATE_HOLD", g.hold);
  g.release = knob("PJ_SNARE_GATE_RELEASE", g.release);
  const double eighth = 30 / std::max(20.0, in.bpm);
  g.hold = std::min(g.hold, std::max(0.02, eighth - 0.08));
  g.release = std::clamp(g.release, std::min(0.08, g.release), std::max(0.08, 0.98 * eighth - g.hold));
  const Reading r = read(in);
  double total = 0, dist = 0, acou = 0, synth = 0, horns = 0, ep = 0, slap = 0, clav = 0;
  for (int p = 0; p < 128; ++p) {
    const double n = in.notes[p];
    total += n;
    if (p == 29 || p == 30) dist += n;
    if (p == 24 || p == 25) acou += n;
    if (p == 38 || p == 39 || p == 50 || p == 51 || p == 62 || p == 63 || (p >= 80 && p <= 95)) synth += n;
    if ((p >= 56 && p <= 61) || (p >= 64 && p <= 67)) horns += n;
    if (p == 4 || p == 5) ep += n;
    if (p == 36 || p == 37) slap += n;
    if (p == 7) clav += n;
  }
  const double t = std::max(1.0, total);
  std::string no;
  auto reject = [&](bool bad, const char* what) { if (bad && no.empty()) no = what; };
  reject(in.jazz, "jazz");
  reject(in.classical, "a classical reading");
  reject(in.brushes, "brushes or a jazz kit");
  reject(in.rolls > 0, "held rolls");
  reject(r.strokes < 24, "few snare strokes");
  reject(in.barBeats != 4 && in.barBeats != 2, "not in four");
  reject(in.crossSticks > 0.2 * (r.strokes + in.crossSticks), "cross-sticks");
  const bool rock = dist >= 0.10 * t, pop = synth >= 0.25 * t && in.bpm >= 105 && in.bpm <= 170;
  // (The Power kit is the band's own word for the 1980s' big drums: the band's make-up is not asked.)
  if (!in.power) {
    reject(!rock && !pop, "no rock or synth-pop band");
    reject(slap >= 0.02 * t || clav >= 0.02 * t, "funk: a slapped bass or a clavinet");
    reject(horns >= 0.10 * t, "horns");
    reject(ep >= t / 6, "an electric piano");
    reject(rock ? acou > dist : acou >= 0.10 * t, "acoustic guitars");
  }
  reject(r.backbeat < 0.7 * r.active || r.active < 4, "no steady backbeat");
  reject(r.onBeat < 0.5, "more off the backbeat than on it");
  reject(r.vel < 90, "a soft backbeat");
  reject(r.spread > 10, "an uneven backbeat");
  reject(r.quiet > 1.0 / 12, "ghost notes");
  reject(r.drags > 1.0 / 16, "drags or rolls");
  // (The 1980s' gated reverb, or another era's plain expander, an option: PJ_SNARE_GATE_OTHER.)
  static const int kOther = int(knob("PJ_SNARE_GATE_OTHER", 0));
  const bool eighties = synth >= 0.13 * t || kMode >= 2 || in.power, mild = kOther >= 2 || (kOther == 1 && !eighties);
  if (mild) {
    g.range = knob("PJ_SNARE_GATE_RANGE", 8);
    g.body = knob("PJ_SNARE_GATE_BODY", 0);
    g.hold = std::min(knob("PJ_SNARE_GATE_HOLD", 0.06), std::max(0.02, eighth - 0.08));
    g.release = knob("PJ_SNARE_GATE_RELEASE", 0.18);
    g.release = std::clamp(g.release, std::min(0.08, g.release), std::max(0.08, 0.98 * eighth - g.hold));
  }
  reject(!eighties && !mild, "another era's band, few synths");
  g.on = kMode >= 2 ? r.strokes > 0 && !in.brushes : kMode == 1 && no.empty();
  char b[600];
  std::string say;
  if (r.strokes > 0) {
    std::snprintf(b, sizeof b,
                  "  (the snare's room: %s%s%s (%s%.0f a minute; %d strokes, the backbeat in %d of %d windows, %.0f %% of the strokes on it, "
                  "velocity %.0f +- %.0f; %.0f %% quiet, %.0f %% drags; notes: distorted guitars %.0f %%, synths %.0f %%)",
                  no.empty() ? "gated" : "open: ", no.c_str(),
                  kMode <= 0 ? ", PJ_SNARE_GATE=0: left open" : g.on && !no.empty() ? ", PJ_SNARE_GATE=2: gated" : "",
                  no.empty() ? (in.power ? "the Power kit, " : rock ? "rock, " : "synth pop, ") : "", in.bpm, r.strokes, r.backbeat, r.active,
                  100 * r.onBeat, r.vel, r.spread, 100 * r.quiet, 100 * r.drags, 100 * dist / t, 100 * synth / t);
    say += b;
    if (g.on) {
      std::snprintf(b, sizeof b, "; its late field -%.0f dB, hold %.0f ms, release %.0f ms%s", g.range, 1000 * g.hold,
                    1000 * g.release, g.body != 0 ? ", turned up while open" : "");
      say += b;
    }
    say += ")\n";
  }
  // The toms.
  const int nt = int(in.toms.size());
  if (nt == 0) return say;
  std::string tno;
  auto tomNo = [&](bool bad, const char* what) { if (bad && tno.empty()) tno = what; };
  std::vector<double> tv;
  std::vector<int> perWin(size_t(std::max(0.0, in.toms.back().beat) / 16) + 1, 0);
  for (const DrumStroke& x : in.toms) {
    tv.push_back(x.velocity);
    ++perWin[size_t(std::max(0.0, x.beat) / 16)];
  }
  const double tMed = median(tv);
  std::sort(tv.begin(), tv.end());
  const double tTop = tv[size_t(0.75 * (tv.size() - 1))];
  int tQuiet = 0, with = 0, busy = 0;
  for (double v : tv) tQuiet += v < 0.62 * tTop;
  for (int c : perWin) { with += c > 0; busy += c >= 10; }
  tomNo(in.jazz, "jazz");
  tomNo(in.classical, "a classical reading");
  tomNo(in.brushes, "brushes, mallets or a jazz kit");
  tomNo(total < 200, "drums alone");
  tomNo(!in.electricBass && !in.amped && dist < 0.05 * t, "not an amplified band");
  tomNo(nt < 8, "few tom strokes");
  tomNo(tMed < 80, "soft");
  tomNo(2 * busy > with && with >= 4, "a groove on the toms");
  tomNo(tQuiet > 0.25 * nt, "quiet strokes among them");
  const bool tOn = kTomMode >= 2 ? !in.brushes : kTomMode == 1 && tno.empty();
  static const int kClose = int(knob("PJ_TOM_CLOSE", 1));
  gGates.close = !tOn && (kClose >= 2 ? !in.brushes : kClose == 1 && tno.empty());  // (one or the other: a gated tom is not voiced close too)
  const double longer = in.ballad || in.bpm < 80 ? 1.33 : 1.0;
  for (int i = 0; i < 6; ++i) {
    DrumGate& q = gGates.tom[i];
    const TomSet& s = kToms[i];
    q.on = tOn;
    q.close = true;
    q.range = knob("PJ_TOM_GATE_RANGE", 25);
    q.drop = knob("PJ_TOM_GATE_DROP", 10);
    q.thresh = knob("PJ_TOM_GATE_THRESH", 20);
    q.hold = std::min(s.hold * longer, s.floor ? 0.15 : 0.10) * knob("PJ_TOM_GATE_HOLD", 1);
    q.release = std::min(s.release * longer, s.floor ? 0.80 : 0.40) * knob("PJ_TOM_GATE_RELEASE", 1);
    q.lo = s.lo;
    q.hi = s.hi;
    q.decay = 0.025;
    if (gGates.close) {  // (close-miked: little of the room, and that shut soon)
      q.on = true;
      q.close = false;
      q.body = knob("PJ_TOM_CLOSE_ROOM", -9);
      q.range = -q.body + knob("PJ_TOM_CLOSE_RANGE", 14);
      q.release = 0.25;
      q.hold = 0.06;
    }
  }
  std::snprintf(b, sizeof b, "  (the toms: %s%s%s (%d strokes, median velocity %.0f, %.0f %% quiet, busy in %d of %d windows with them)",
                tno.empty() ? (tOn ? "gated" : gGates.close ? "close-miked" : "open") : "open: ", tno.c_str(),
                tOn && !tno.empty() ? ", PJ_TOM_GATE=2: gated" : gGates.close && !tno.empty() ? ", PJ_TOM_CLOSE=2: close-miked" : "", nt, tMed,
                100.0 * tQuiet / nt, busy, with);
  say += b;
  if (tOn) {
    std::snprintf(b, sizeof b, "; their close sound -%.0f dB, hold and release %.0f / %.0f ms (10\") .. %.0f / %.0f (low 16\")",
                  gGates.tom[0].range, 1000 * gGates.tom[0].hold, 1000 * gGates.tom[0].release, 1000 * gGates.tom[5].hold,
                  1000 * gGates.tom[5].release);
    say += b;
  }
  if (gGates.close) say += "; little of the room, shut after each";
  say += ")\n";
  return say;
}

bool tomsClose() { return gGates.close; }

const DrumGate* drumGate(const char* inst) {
  if (gGates.snare.on && (std::strcmp(inst, "stick-snare") == 0 || std::strcmp(inst, "concert-snare") == 0)) return &gGates.snare;
  for (int i = 0; i < 6; ++i)
    if (gGates.tom[i].on && std::strcmp(inst, kToms[i].inst) == 0) return &gGates.tom[i];
  return nullptr;
}

}  // namespace pajupilli
