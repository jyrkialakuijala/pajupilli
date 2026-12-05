#include <cctype>
#include <cstdlib>
#include <cstring>
#include <tuple>
#include "director.h"
#include "bowing.h"
#include "velline.h"
#include "breathplan.h"
#include "volumeline.h"
#include "heard.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

#include "joins.h"
#include "knob.h"
#include "rng.h"
#include "stops.h"

namespace pajupilli {

namespace {

int gMode = 0;  // -1 off, 0 auto, 1 on
bool gFrench = false;  // -style french: Baroque with notes inégales
int gStyle = -1;  // -style: the reading's style forced (a Direction::Style; -1: read from the rhythm)

double median(std::vector<double> v) {
  if (v.empty()) return 0;
  std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
  return v[v.size() / 2];
}

// Seconds a quarter lasts at a beat (the file's own tempo map).
double lenAt(const std::vector<DirTempo>& tm, double beat) {
  double len = 0.5;
  for (const DirTempo& x : tm) {
    if (x.beat > beat + 1e-9) break;
    len = x.len;
  }
  return len;
}

// Seconds at a beat.
double secsAt(const std::vector<DirTempo>& tm, double beat) {
  if (tm.empty()) return 0.5 * beat;
  const DirTempo* y = &tm.front();
  for (const DirTempo& x : tm) {
    if (x.beat > beat + 1e-9) break;
    y = &x;
  }
  return y->t + (beat - y->beat) * y->len;
}

}  // namespace

bool setDirectorMode(const std::string& mode) {
  if (mode == "on") gMode = 1;
  else if (mode == "off") gMode = -1;
  else if (mode == "auto") gMode = 0;
  else return false;
  return true;
}

bool directorOff() { return gMode < 0; }

bool setDirectorStyle(const std::string& style) {
  gFrench = style == "french";
  if (style == "baroque" || style == "french") gStyle = Direction::kBaroque;
  else if (style == "classical") gStyle = Direction::kClassical;
  else if (style == "romantic") gStyle = Direction::kRomantic;
  else if (style == "auto") gStyle = -1;
  else return false;
  if (gStyle >= 0 && gMode == 0) gMode = 1;  // (a style given: the director acts, unless -director off)
  return true;
}

float levelAt(const std::vector<std::pair<long, float>>& c, long tick) {
  if (c.empty()) return 0.5f;
  if (tick <= c.front().first) return c.front().second;
  if (tick >= c.back().first) return c.back().second;
  auto hi = std::upper_bound(c.begin(), c.end(), std::make_pair(tick, 1e9f));
  auto lo = hi - 1;
  const double a = hi->first > lo->first ? double(tick - lo->first) / double(hi->first - lo->first) : 0.0;
  return float(lo->second + a * (hi->second - lo->second));
}

bool& jazzPiece() {
  static bool jazz = false;
  return jazz;
}

bool& ampedPiece() {
  static bool amped = false;
  return amped;
}

bool& rotaryRoom() {
  static bool room = false;
  return room;
}

// Jazz, from what a listener hears first (research/bass_amps.md 13.6): swung eighths (the off-beat
// at two thirds of the beat, not at half: in a file played or written with its swing), the time
// kept on the ride cymbal more than on the hi-hat, a walking bass (a line of quarter notes), the
// jazz band's instruments (a jazz guitar, saxophones, a vibraphone, a muted trumpet). Two of
// those, the swing counting twice, or src/midifile.cc's trio (a piano and an upright bass).
// PJ_DIRECTOR_JAZZ: 1 always, 0 never (-1: read).
static void readJazz(const DirInput& in, Direction& d) {
  const long div = std::max(1, in.div);
  int half = 0, twoThirds = 0;
  const auto offbeat = [&](long tick) {
    const double f = double(tick % div) / double(div);
    half += std::fabs(f - 0.5) < 0.06;
    twoThirds += std::fabs(f - 2.0 / 3) < 0.06;
  };
  for (const DirNote& x : in.notes) offbeat(x.tick);
  int ride = 0, hat = 0;
  for (const auto& [t, k] : in.drums) {
    offbeat(t);
    ride += k == 51 || k == 59 || k == 53;
    hat += k == 42 || k == 46;
  }
  const int offs = half + twoThirds;
  const double swing = offs ? double(twoThirds) / offs : 0;
  // The bass: the lowest channel with a line of its own; walking, if most of its steps are a beat.
  int chN[16] = {};
  double chKey[16] = {};
  for (const DirNote& x : in.notes) { ++chN[x.ch]; chKey[x.ch] += x.key; }
  int bass = -1;
  for (int c = 0; c < 16; ++c)
    if (chN[c] >= 16 && chKey[c] / chN[c] < 52 && (bass < 0 || chKey[c] / chN[c] < chKey[bass] / chN[bass])) bass = c;
  double walk = 0, eighths = 0;
  if (bass >= 0) {
    long last = -1;
    int steps = 0, beats = 0, halves = 0;
    for (const DirNote& x : in.notes) {
      if (x.ch != bass || x.tick == last) continue;
      if (last >= 0) {
        ++steps;
        beats += std::labs(x.tick - last - div) <= div / 8;
        halves += x.tick - last < div * 7 / 8;
      }
      last = x.tick;
    }
    walk = steps ? double(beats) / steps : 0;
    eighths = steps ? double(halves) / steps : 0;
  }
  const bool swung = offs >= 16 && swing >= 0.6, rides = ride >= 16 && ride >= 1.5 * hat, walks = walk >= 0.5;
  // (Rock, funk, blues: GM 30 / 31 overdriven and distorted guitars, 19 rock organ, 8 clavinet,
  // 37 / 38 slap basses; or a shuffle not read as jazz.)
  const bool rockBand = in.program[29] || in.program[30] || in.program[18] || in.program[7] || in.program[36] || in.program[37];
  const bool band = in.program[26] || in.program[64] || in.program[65] || in.program[66] || in.program[67] || in.program[11] || in.program[59];
  const int score = 2 * swung + rides + walks + band;
  d.jazz = in.jazzBand || score >= 2;
  static const int kForce = int(knob("PJ_DIRECTOR_JAZZ", -1));
  if (kForce >= 0) d.jazz = kForce > 0;
  d.amped = !d.jazz && (rockBand || swung);
  // The band's size: the parts (not the drums) that play at least 8 notes; the tempo: the quarter's
  // length over the piece, weighted by how long each tempo holds.
  int parts = 0;
  for (int c = 0; c < 16; ++c) parts += chN[c] >= 8;
  double quarter = 0;
  {
    long lastTick = 0;
    for (const DirNote& x : in.notes) lastTick = std::max(lastTick, x.tickOff);
    double beats = 0, secs = 0;
    for (size_t i = 0; i < in.tempo.size(); ++i) {
      const double b0 = in.tempo[i].beat, b1 = i + 1 < in.tempo.size() ? in.tempo[i + 1].beat : double(lastTick) / div;
      if (b1 > b0) { beats += b1 - b0; secs += (b1 - b0) * in.tempo[i].len; }
    }
    quarter = beats > 0 ? secs / beats : 0.5;
  }
  d.sparse = parts >= 1 && parts <= 3;
  d.ballad = quarter >= 0.75;
  static const int kAmped = int(knob("PJ_DIRECTOR_AMPED", -1));
  if (kAmped >= 0) d.amped = kAmped > 0;
  char why[400];
  std::snprintf(why, sizeof why, "%s%s%s%s: off-beats swung %.0f %% (of %d), ride %d against hi-hat %d, the bass (%s) in beats %.0f %%, quicker %.0f %%%s%s%s",
                d.jazz ? "jazz" : "not jazz", d.amped ? (rockBand ? " (rock, funk or blues: its instruments)" : " (a shuffle: blues)") : "",
                d.sparse ? strf(" (a small band: %d part%s)", parts, parts == 1 ? "" : "s").c_str() : "", d.ballad ? strf(" (a ballad: %.0f a minute)", 60 / quarter).c_str() : "", 100 * swing, offs, ride, hat, bass >= 0 ? strf("channel %d", bass + 1).c_str() : "none", 100 * walk, 100 * eighths, band ? ", a jazz band's instruments" : "",
                in.jazzBand ? ", a piano and an upright bass" : "", kForce >= 0 ? " (PJ_DIRECTOR_JAZZ)" : "");
  d.jazzWhy = why;
}

static Direction directOwn(const DirInput& in) {
  Direction d;
  readJazz(in, d);
  if (gMode >= 0) {
    MaqamInput mi = in.maqam;
    mi.drums = in.drums;
    mi.div = in.div;
    mi.jazz = d.jazz;
    std::string iqaWhy;
    mi.iqa = readIqa(in.drums, std::max(1, in.div), &iqaWhy);
    d.maqam = readMaqam(mi);
    if (d.maqam.eastern && knob("PJ_DIRECTOR_IQA", 1.0) > 0) { d.iqa = mi.iqa; d.iqaWhy = iqaWhy; }
  }
  const std::vector<DirNote>& nt = in.notes;
  const int n = int(nt.size());
  d.cues.assign(n, Cue{{0.5f, 0.5f, 0, 0.5f, 0, 1, 0, 1, 1, 0, 0, 0}});
  static const double kAll = knob("PJ_DIRECTOR", 1.0);
  static const double kDyn = kAll * knob("PJ_DIRECTOR_DYN", 1.0), kAcc = kAll * knob("PJ_DIRECTOR_ACCENT", 1.0);
  static const double kVib = knob("PJ_DIRECTOR_VIB", 1.0), kRit = kAll * knob("PJ_DIRECTOR_RIT", 1.0);
  static const double kHold = knob("PJ_DIRECTOR_FERMATA", 1.6), kQuant = knob("PJ_DIRECTOR_QUANT", 0.9);
  if (n < 8) {
    d.summary = "director: too few notes to read";
    return d;
  }
  const long div = std::max(1, in.div), bar = in.barTicks > 0 ? in.barTicks : 4 * div;
  long lastOff = 0, lastOn = 0;
  for (const DirNote& x : nt) { lastOff = std::max(lastOff, x.tickOff); lastOn = std::max(lastOn, x.tick); }
  const double bars = double(lastOff) / double(bar);

  // --- Does it act: a file with no performance of its own.
  int onGrid = 0;
  const long tol = std::max(1L, div / 50);
  for (const DirNote& x : nt) {
    bool g = false;
    for (long q : {div / 4, div / 3, div / 8})
      if (q > 0) { const long r = x.tick % q; g |= r <= tol || q - r <= tol; }
    onGrid += g;
  }
  const double quant = double(onGrid) / n;
  bool flat = true;
  int chNotes[16] = {};
  double chKey[16] = {};
  {
    std::map<int, int> vel[16];
    for (const DirNote& x : nt) { ++vel[x.ch][x.vel]; ++chNotes[x.ch]; chKey[x.ch] += x.key; }
    for (int c = 0; c < 16; ++c) {
      if (chNotes[c] < 8) continue;
      std::vector<int> cnt;
      for (auto& [v, k] : vel[c]) cnt.push_back(k);
      std::sort(cnt.rbegin(), cnt.rend());
      int top = 0;
      for (size_t i = 0; i < cnt.size() && i < 3; ++i) top += cnt[i];
      flat &= top >= 0.9 * chNotes[c];
    }
  }
  const bool fewTempo = in.ownTime || double(in.tempo.size()) <= 1 + bars / 4;  // (its beats found: the map its performance)
  d.acts = gMode > 0 || (gMode == 0 && (quant >= kQuant || in.ownTime) && flat && fewTempo);  // (its beats found: read on them)
  d.gridded = quant >= kQuant;
  char why[200];
  std::snprintf(why, sizeof why, "%.0f %% of the notes on the grid, velocities %s, %d tempo events in %.0f bars",
                100 * quant, flat ? "flat" : "varied", int(in.tempo.size()), bars);
  // Without the director (off, or out of a file with its own performance), the wind players still
  // read their own lines (PJ_WIND_SELF, 1): a wind part with no breath or expression of its own
  // (no CC 11, 1, 2 or pressure) is not blown like a machine. Its players say their notes, shape
  // their phrases to the line's high point and play with the piece's drama (below); the tempo,
  // the other parts and every other decision stay the file's (d.self, not d.acts).
  // The vibrato is planned for every part, whatever the file has of its own: a played file (its
  // velocities, its tempo, a channel's expression rides) keeps all of that, and its players
  // still get the director's vibrato for each note (its depth, delay and speed; each player
  // chooses how). Not with the director off. PJ_DIRECTOR_VIBALL (1; 0: as before, only where it
  // reads the part).
  d.vib = gMode >= 0 && knob("PJ_DIRECTOR_VIBALL", 1.0) > 0;
  const std::string outWhy = gMode < 0 ? "director: off" : std::string("director: stays out (the file has its own performance: ") + why + ")";
  if (!d.acts) {
    bool any = false;
    for (int c = 0; c < 16; ++c) any |= in.wind[c] && !in.ridden[c] && chNotes[c] > 0;
    if (!any || knob("PJ_WIND_SELF", 1.0) <= 0) {
      d.summary = outWhy;
      if (!d.vib) return d;
      d.vibOnly = true;  // (read on: only its vibrato is played)
    } else {
      d.self = true;
    }
  }
  const bool self = d.self || d.vibOnly;
  // --- What each part's velocities carry (Phrasing.md 2.0): judged for every part, believed by it.
  {
    std::vector<VelNote> part[16];
    std::vector<int> keys[16];
    for (const DirNote& x : nt) part[x.ch].push_back({x.tick, x.tickOff, x.vel}), keys[x.ch].push_back(x.key);
    for (int c = 0; c < 16; ++c) {
      if (part[c].size() < 8) continue;
      d.velInfo[c] = judgeVelocities(part[c], div, bar, keys[c]);
      const VelInfo& v = d.velInfo[c];
      if (std::getenv("PJ_VEL_LOG"))
        std::fprintf(stderr, "  velocities ch %2d: %-9s line %.2f accent %.2f (spread %.1f dB, slow %.2f, metric %.2f, lag1 %+.2f, same %.2f, pitch %+.2f, length %+.2f, ends %+.1f dB; %zu notes)\n",
                     c + 1, velKindName(v.kind), v.line, v.accent, v.spreadDb, v.slow, v.metric, v.lag1, v.same, v.pitch, v.length, v.ends, part[c].size());
    }
  }

  // --- The parts: which carries the melody (the highest), which the bass (the lowest).
  int melody = -1, bass = -1, channels = 0;
  for (int c = 0; c < 16; ++c) {
    if (chNotes[c] == 0) continue;
    ++channels;
    chKey[c] /= chNotes[c];
    if (chNotes[c] < 0.05 * n) continue;
    if (melody < 0 || chKey[c] > chKey[melody]) melody = c;
    if (bass < 0 || chKey[c] < chKey[bass]) bass = c;
  }
  if (melody < 0) melody = nt[0].ch;
  if (channels < 2) bass = -1;

  // --- The style, from the rhythm: a motor of even short notes with few long ones (Baroque);
  // long melodic notes (Romantic); else Classical.
  std::vector<long> onsets;
  for (const DirNote& x : nt)
    if (onsets.empty() || x.tick != onsets.back()) onsets.push_back(x.tick);
  std::map<long, int> ioi;
  for (size_t i = 1; i < onsets.size(); ++i) ++ioi[onsets[i] - onsets[i - 1]];
  long modeIoi = div;
  int modeN = 0;
  for (auto& [k, c] : ioi)
    if (c > modeN) { modeN = c; modeIoi = k; }
  const double motor = onsets.size() > 1 ? double(modeN) / double(onsets.size() - 1) : 0;
  int longN = 0, melN = 0, melLong = 0;
  std::vector<double> melDur;
  for (const DirNote& x : nt) {
    const long dur = x.tickOff - x.tick;
    longN += dur >= 2 * div;
    if (x.ch == melody) { ++melN; melLong += dur >= 3 * div / 2; melDur.push_back(double(dur)); }
  }
  const double longShare = double(longN) / n, melLongShare = melN ? double(melLong) / melN : 0;
  d.style = motor >= 0.55 && longShare < 0.08 && modeIoi <= div / 2 ? Direction::kBaroque
          : melLongShare >= 0.3 ? Direction::kRomantic : Direction::kClassical;
  if (gStyle >= 0) d.style = Direction::Style(gStyle);  // (-style)
  const bool baroque = d.style == Direction::kBaroque, romantic = d.style == Direction::kRomantic;
  // --- An orchestra (Phrasing.md 2.0a): its strings with winds, brass, harp or timpani (three of their
  // programs at least), or a string orchestra (three string programs, or a string ensemble's and four parts
  // that hold their tone); not jazz, not a band (a drum kit keeping time: its hi-hat or ride). There the
  // conductor shapes the phrases; elsewhere each player their own. PJ_CONDUCTOR, PJ_CONDUCTOR_SHARE.
  {
    int strings = 0, others = 0, ensemble = 0, held = 0, hats = 0;
    for (int p : {40, 41, 42, 43, 44, 45}) strings += in.program[p];
    for (int p : {48, 49, 50, 51}) ensemble += in.program[p];
    for (int p : {46, 47, 56, 57, 58, 60, 61, 68, 69, 70, 71, 72, 73}) others += in.program[p];
    for (int c = 0; c < 16; ++c) held += in.cont[c] && chNotes[c] >= 8;
    for (const auto& [t, k] : in.drums) hats += k == 42 || k == 44 || k == 46 || k == 51 || k == 59;
    int parts = 0;
    for (int c = 0; c < 16; ++c) parts += chNotes[c] >= 8;
    const bool kit = hats >= 16;
    // (five parts at least: a string quartet's or a wind quintet's players lead each other; a band's
    // instruments in a part that changes its program now and then (a continuo on a rock organ for a
    // while, a choir's line on saxophones: bwv0248a) do not make a band of an orchestra with four
    // orchestral programs or more)
    const int orchProgs = strings + ensemble + others;
    const bool strong = orchProgs >= 4 && strings + ensemble > 0 && others > 0;
    const bool orch = !d.jazz && (!d.amped || strong) && !kit && parts >= 5 &&
                      ((strings + ensemble > 0 && others > 0 && orchProgs >= 3) || strings >= 3 || (ensemble > 0 && held >= 4));
    static const int kCond = int(knob("PJ_CONDUCTOR", -1));
    static const double kCondShare = knob("PJ_CONDUCTOR_SHARE", 0.75);
    d.conducted = (kCond < 0 ? orch : kCond > 0) ? std::clamp(kCondShare, 0.0, 1.0) : 0.0;
    if (kCond < 0 && orch && d.amped) { d.amped = false; d.condWhy = " (not a band: its band instruments a part's for a while)"; d.jazzWhy += ": but an orchestra, not a band"; }
  }

  // --- Phrases: everyone rests together; or the melody rests on a long note; none longer than
  // eight bars (split in fours), none shorter than a bar (joined to the one before).
  std::set<long> cut;
  {
    long maxOff = 0;
    for (const DirNote& x : nt) {
      if (maxOff > 0 && x.tick - maxOff >= div / 2) cut.insert(x.tick);
      maxOff = std::max(maxOff, x.tickOff);
    }
    const double md = median(melDur);
    long prevOff = -1;
    bool prevLong = false;
    for (const DirNote& x : nt) {
      if (x.ch != melody) continue;
      if (prevLong && x.tick >= prevOff - div / 8) cut.insert(x.tick);
      const long dur = x.tickOff - x.tick;
      prevLong = dur >= std::max(2.0 * md, 1.5 * div) && dur >= 2 * div;
      prevOff = x.tickOff;
    }
  }
  {
    std::vector<long> b = {nt[0].tick};
    for (long c : cut)
      if (c - b.back() >= bar) b.push_back(c);
    b.push_back(lastOff);
    for (size_t i = 0; i + 1 < b.size(); ++i) {
      long s = b[i];
      const long e = b[i + 1];
      while (e - s > 8 * bar) {
        d.phrases.push_back({s, s + 4 * bar});
        s += 4 * bar;
      }
      if (e > s) d.phrases.push_back({s, e});
    }
  }
  // (PJ_LINES: the melody's phrases found together, not each long note an end: of all ways to cut its
  // line, the one with the strongest cuts (a rest, a note long for the line, a leap after, a bar line or
  // the upbeat to one) whose phrases are near four bars, or two or eight.)
  static const bool kLinePhrases = knob("PJ_LINES", 1) > 0 && knob("PJ_LINE_PHRASES", 1) > 0;
  if (kLinePhrases) {
    std::vector<int> ln;  // (its top line)
    for (int i = 0; i < n; ++i)
      if (nt[i].ch == melody) {
        if (!ln.empty() && nt[ln.back()].tick == nt[i].tick) { if (nt[i].key > nt[ln.back()].key) ln.back() = i; }
        else ln.push_back(i);
      }
    const size_t m = ln.size();
    if (m >= 8) {
      std::vector<double> ioi;
      for (size_t k = 1; k < m; ++k) ioi.push_back(double(nt[ln[k]].tick - nt[ln[k - 1]].tick));
      std::nth_element(ioi.begin(), ioi.begin() + ioi.size() / 2, ioi.end());
      const double md = std::max(1.0, ioi[ioi.size() / 2]);
      std::vector<double> cutv(m, 0), best(m + 1, -1e18);
      std::vector<size_t> from(m + 1, 0);
      for (size_t k = 1; k < m; ++k) {
        const DirNote &a = nt[ln[k - 1]], &b = nt[ln[k]];
        const double rest = double(std::max(0L, b.tick - a.tickOff)) / div, held = double(b.tick - a.tick);
        double v = 1.2 * std::min(2.5, rest) + 0.55 * std::clamp(std::log2(held / md), -1.0, 2.5) + 0.04 * std::min(12, std::abs(b.key - a.key));
        const long pos = b.tick % bar;
        v += pos == 0 ? 0.7 : pos >= bar - div ? 0.45 : pos == bar / 2 ? 0.1 : -0.3;
        v += (b.tick - nt[ln[0]].tick + div) / bar % 4 == 0 && (pos == 0 || pos >= bar - div) ? 0.5 : 0.0;
        cutv[k] = v;
      }
      best[0] = 0;
      for (size_t k = 1; k <= m; ++k)
        for (size_t j = k; j-- > 0;) {
          const long s0 = nt[ln[j]].tick, e0 = k < m ? nt[ln[k]].tick : nt[ln[m - 1]].tickOff;
          const double lb = double(e0 - s0) / bar;
          if (lb > 10 && j + 1 < k) break;
          const double off = std::min({std::fabs(std::log2(lb / 4)), 0.35 + std::fabs(std::log2(lb / 2)), 0.6 + std::fabs(std::log2(lb / 8))});
          const double sc = best[j] + (k < m ? cutv[k] : 0.0) - 1.1 * off * off - 1.0 - (lb < 1.4 ? 1.0 : 0.0);
          if (sc > best[k]) best[k] = sc, from[k] = j;
        }
      std::vector<long> b;
      for (size_t k = m; k > 0; k = from[k]) b.push_back(nt[ln[from[k]]].tick);
      std::reverse(b.begin(), b.end());
      b[0] = std::min(b[0], long(nt[0].tick));
      d.phrases.clear();
      for (size_t k = 0; k < b.size(); ++k) d.phrases.push_back({b[k], k + 1 < b.size() ? b[k + 1] : std::max(lastOff, b[k] + 1)});
    }
  }
  const int np = int(d.phrases.size());
  auto phraseOf = [&](long tick) {
    int lo = 0, hi = np - 1;
    while (lo < hi) {
      const int m = (lo + hi + 1) / 2;
      if (d.phrases[m].first <= tick) lo = m; else hi = m - 1;
    }
    return lo;
  };

  // --- Each phrase: how many parts play (the texture), its climax (the melody's highest note,
  // the one nearest two thirds of the way if several), whether it repeats the phrase before.
  std::vector<int> climax(np, -1);
  std::vector<double> texture(np, 0);
  std::vector<std::vector<int>> sig(np);
  {
    std::vector<std::set<int>> who(np);
    for (int i = 0; i < n; ++i) {
      const int p = phraseOf(nt[i].tick);
      who[p].insert(nt[i].ch);
      if (nt[i].ch != melody) continue;
      sig[p].push_back(nt[i].key);
      const long want = d.phrases[p].first + 2 * (d.phrases[p].second - d.phrases[p].first) / 3;
      const int c = climax[p];
      if (c < 0 || nt[i].key > nt[c].key ||
          (nt[i].key == nt[c].key && std::labs(nt[i].tick - want) < std::labs(nt[c].tick - want)))
        climax[p] = i;
    }
    for (int p = 0; p < np; ++p) texture[p] = double(who[p].size()) / std::max(1, channels);
  }
  int top = -1;  // the piece's climax
  for (int p = 0; p < np; ++p)
    if (climax[p] >= 0 && (top < 0 || nt[climax[p]].key > nt[climax[top]].key ||
                           (nt[climax[p]].key == nt[climax[top]].key && texture[p] >= texture[top])))
      top = p;
  auto echo = [&](int p) {
    if (p == 0 || sig[p].size() < 4 || sig[p].size() != sig[p - 1].size()) return false;
    for (size_t i = 1; i < sig[p].size(); ++i)
      if (sig[p][i] - sig[p][i - 1] != sig[p - 1][i] - sig[p - 1][i - 1]) return false;
    return true;
  };
  // A phrase said again: its keying a little different each time, for interest (the player's
  // touch, not the dynamics). Twice: long, then shorter; three times: mid, short, long; more:
  // long first and last, short and mid between. Found by bars, not by the phrases above (their
  // ends rarely fall on a repeat): four, two or one bars of the melody said again at once, the
  // same rhythm and the same steps within a semitone (a sequence a step higher or lower counts:
  // Bach's melodies are rarely said again exactly, but often so), at least four notes, the
  // longest first. The short notes (up to two beats) of each statement, not the
  // phrase's last (the breath), in every part; PJ_DIRECTOR_REPEAT (1) scales it.
  const long nbars = lastOff / bar + 1;
  std::vector<std::vector<std::pair<long, int>>> bsig(static_cast<size_t>(nbars));
  for (const DirNote& x : nt)
    if (x.ch == melody && x.tick / bar < nbars) bsig[size_t(x.tick / bar)].push_back({x.tick % bar, x.key});
  auto same = [&](long a, long b, int w) {
    if (b + w > nbars) return false;
    int count = 0, pa = -1, pb = -1;
    for (int k = 0; k < w; ++k) {
      const auto& A = bsig[size_t(a + k)];
      const auto& B = bsig[size_t(b + k)];
      if (A.size() != B.size()) return false;
      for (size_t q = 0; q < A.size(); ++q) {
        if (A[q].first != B[q].first) return false;
        // (each step within a semitone of the first statement's: a diatonic sequence's steps
        // turn major into minor and back)
        if (pa >= 0 && std::abs((B[q].second - pb) - (A[q].second - pa)) > 1) return false;
        pa = A[q].second;
        pb = B[q].second;
        ++count;
      }
    }
    return count >= 4;
  };
  std::vector<int> rep(static_cast<size_t>(nbars), 0), run(static_cast<size_t>(nbars), 1);
  int repeated = 0;
  for (int w : {4, 2, 1})
    for (long b = 0; b + w < nbars;) {
      long e = b + w;
      while (same(b, e, w)) e += w;
      bool free = e - b >= 2 * w;
      for (long k = b; k < e && free; ++k) free = run[size_t(k)] == 1;
      if (!free) { ++b; continue; }
      const int L = int((e - b) / w);
      for (long k = b; k < e; ++k) {
        rep[size_t(k)] = int((k - b) / w);
        run[size_t(k)] = L;
      }
      repeated += L - 1;
      b = e;
    }
  static const double kRep = kAll * knob("PJ_DIRECTOR_REPEAT", 1.0);
  auto keying = [&](long tick) {
    const size_t k = size_t(std::clamp(tick / bar, 0L, nbars - 1));
    const int L = run[k], r = rep[k];
    constexpr double kShort = 0.86, kMid = 0.93;
    const double f = L < 2 ? 1 : L == 2 ? (r == 0 ? 1 : kShort) : L == 3 ? (r == 0 ? kMid : r == 1 ? kShort : 1)
                   : (r == 0 || r == L - 1) ? 1 : (r % 2 ? kShort : kMid);
    return 1 + (f - 1) * kRep;
  };

  // --- The arc. Baroque: terraces (the full texture forte, the thin one piano, an echo softer,
  // a small swell into the cadence). Otherwise hairpins: up to each phrase's climax and down
  // again, the piece's climax the highest.
  std::vector<std::pair<long, float>> arc;  // (none for the winds' own reading: there is no conductor)
  double meanTex = 0;
  for (double t : texture) meanTex += t / np;
  int echoes = 0;
  for (int p = 0; p < np && !self; ++p) {
    const long s = d.phrases[p].first, e = d.phrases[p].second;
    if (baroque) {
      const bool ec = echo(p);
      echoes += ec;
      if (ec) d.echoes.push_back({s, e});
      const double l = 0.5 + kDyn * (0.25 * (texture[p] - meanTex) - (ec ? 0.10 : 0.0));
      arc.push_back({s, float(l)});
      arc.push_back({std::max(s, e - bar / 2), float(l)});
      arc.push_back({std::max(s + 1, e - 1), float(l + 0.03 * kDyn)});
    } else {
      const double a = (romantic ? 0.20 : 0.12) + (p == top ? 0.06 : 0.0);
      const long c = climax[p] >= 0 ? std::clamp(nt[climax[p]].tick, s + (e - s) / 4, e - (e - s) / 8) : s + 2 * (e - s) / 3;
      arc.push_back({s, float(0.5 - 0.04 * kDyn)});
      arc.push_back({c, float(0.5 + a * kDyn)});
      arc.push_back({std::max(c + 1, e - 1), float(0.5 - 0.08 * kDyn)});
    }
  }
  std::sort(arc.begin(), arc.end());
  // --- Mutes: on for the thin or echoing phrases of a slow piece (up to 76 quarters a minute),
  // not in the Baroque.
  static const double kMute = knob("PJ_DIRECTOR_MUTE", 1.0);
  std::vector<bool> muted(np, false);
  int mutedN = 0;
  {
    const bool slow = lenAt(in.tempo, 0) >= 60.0 / 76;
    bool was = false;
    for (int p = 0; p < np; ++p) {
      muted[p] = kMute >= 2 || (kMute > 0 && !baroque && slow && (texture[p] < meanTex - 0.01 || echo(p)));
      mutedN += muted[p];
      if (muted[p] != was) d.mutes.push_back({d.phrases[p].first, bool(muted[p])});
      was = muted[p];
    }
  }

  // --- Meter: each place in the bar has its weight.
  // A compound metre (6/8, 9/8, 12/8: the beat a dotted quarter): the onsets fall on the dotted
  // quarters far more than on the plain quarters between them (the file says only the bar's length).
  bool compound = false;
  if (div % 2 == 0 && bar % (3 * div / 2) == 0 && bar != 3 * div / 2) {
    int onDot = 0, onQuarter = 0;
    const long dq = 3 * div / 2;
    for (const DirNote& x : nt) {
      const long pos = x.tick % bar;
      if (pos == 0) continue;
      onDot += pos % dq == 0 && pos % div != 0;
      onQuarter += pos % div == 0 && pos % dq != 0;
    }
    compound = onDot >= n / 30 && onDot > 2 * onQuarter;
  }
  // The dance (PJ_DIRECTOR_DANCE, 1; Baroque only): its bar has its own weights (Mattheson 1739;
  // Little and Jenne, Dance and the Music of J. S. Bach):
  //   - sarabande (3/4, slow; long notes begun on the second beat): the second beat leaned on;
  //   - minuet (3/4, moving): felt in one, the second and third beats light;
  //   - gavotte (duple, its phrases from the half bar): the half bar nearly a downbeat;
  //   - bourrée (duple, quick, a quarter's upbeat): in two, the half bar strong;
  //   - gigue (compound, quick): the lilt of each dotted beat's first note.
  enum Dance { kNoDance, kSarabande, kMinuet, kGavotte, kBourree, kGigue };
  static const char* const kDanceName[] = {"", "sarabande", "minuet", "gavotte", "bourrée", "gigue"};
  Dance dance = kNoDance;
  if (baroque && knob("PJ_DIRECTOR_DANCE", 1.0) > 0 && bars >= 8) {
    const double q = lenAt(in.tempo, 0);  // (a quarter, s)
    if (compound) {
      if (1.5 * q < 0.6) dance = kGigue;
    } else if (bar == 3 * div) {
      int beat2Long = 0, beat1Long = 0;
      for (const DirNote& x : nt) {
        if (x.tickOff - x.tick < 3 * div / 2) continue;
        beat2Long += x.tick % bar == div;
        beat1Long += x.tick % bar == 0;
      }
      if (q >= 0.5 && beat2Long >= bars / 5 && beat2Long * 3 >= beat1Long) dance = kSarabande;
      else if (q < 0.5 && q >= 0.25) dance = kMinuet;
    } else if (bar == 4 * div) {
      // (the melody's first note, and its notes after each general rest: where its phrases begin)
      std::map<long, int> startAt;
      long prevOff = -1;
      for (const DirNote& x : nt) {
        if (x.ch == melody && (prevOff < 0 || x.tick - prevOff >= div)) ++startAt[x.tick % bar];
        if (x.ch == melody) prevOff = std::max(prevOff, x.tickOff);
      }
      int total = 0;
      for (auto& [p, c] : startAt) total += c;
      if (total >= 3 && startAt[bar / 2] * 2 >= total) dance = kGavotte;
      else if (total >= 3 && startAt[3 * div] * 2 >= total && q < 0.4) dance = kBourree;
    }
  }
  auto weight = [&](long tick) {
    if (d.iqa.n > 0) return d.iqa.weight(double(tick) / double(div));  // (the cycle's own strokes, not the bar's)
    const long pos = tick % bar;
    if (pos == 0) return 1.0;
    if (compound) {
      const long dq = 3 * div / 2;
      if (pos % dq == 0) return bar == 4 * dq && pos == 2 * dq ? 0.6 : dance == kGigue ? 0.45 : 0.35;
      if (div % 2 == 0 && pos % (div / 2) == 0) return dance == kGigue ? 0.05 : 0.1;
      return 0.0;
    }
    if (dance == kSarabande && pos == div) return 0.75;
    if (dance == kMinuet && pos % div == 0) return 0.2;
    if ((dance == kGavotte || dance == kBourree) && pos == bar / 2) return 0.8;
    if ((bar / div) % 2 == 0 && pos == bar / 2) return 0.6;
    if (pos % div == 0) return 0.35;
    if (div % 2 == 0 && pos % (div / 2) == 0) return 0.1;
    return 0.0;
  };

  // --- Each part's notes in order: what follows each, what came before.
  std::vector<int> nextIn(n, -1), prevIn(n, -1);
  {
    std::vector<int> of[16];
    for (int i = 0; i < n; ++i) of[nt[i].ch].push_back(i);
    for (const std::vector<int>& v : of)
      for (size_t a = 0; a < v.size();) {
        size_t b = a;  // (a chord's notes share what follows and what came before)
        while (b < v.size() && nt[v[b]].tick == nt[v[a]].tick) ++b;
        for (size_t q = a; q < b; ++q) {
          nextIn[v[q]] = b < v.size() ? v[b] : -1;
          prevIn[v[q]] = a > 0 ? v[a - 1] : -1;
        }
        a = b;
      }
  }

  // --- The cues, and each part's swells (long notes of a line: not the bass's pedal notes, not
  // a chord's).
  struct Swell { long on, peak, off; float depth; };
  std::vector<Swell> swells[16];
  // A Baroque wind line speaks (PJ_DIRECTOR_SPEECH, 1; Quantz, Versuch 1752, VII, VIII, XI and
  // XIV 41; Hotteterre, Principes 1707): not every note alike, as an organ's, but each said as
  // a syllable of a sentence.
  //   - Good and bad notes: the note on the beat a little louder and tongued harder ("ti"), the
  //     ones between softer and lighter ("di"): the bar's own stress, note by note.
  //   - Each note relaxes once it has spoken (a breath-borne tone falls a little after its
  //     start); a long note is begun softly, swells and fades (messa di voce), deeper than a
  //     string's.
  //   - The sigh: a stressed note that falls by a step onto a weaker one (an appoggiatura or a
  //     Seufzer) is leaned on and slurred into its resolution, which is softer and lifted.
  //   - Breaths: a line running on without a rest breathes after PJ_DIRECTOR_BREATHE seconds
  //     (5) where a flutist would, after a note on the beat before a leap or after a longer
  //     note, the note shortened by up to 0.15 s; past 1.8 x that, at the next note on a beat.
  // Points on the channel's level curve (tick, offset), added to it below.
  // (A Classical reading too, at 0.6: Quantz's rules are the galant style's, and a Bach movement of
  // long lines is read as Classical by its rhythm alone.)
  const double kSpeech = kAll * knob("PJ_DIRECTOR_SPEECH", 1.0) * (baroque ? 1.0 : romantic ? 0.0 : 0.6);
  static const double kBreathe = knob("PJ_DIRECTOR_BREATHE", 5.0);
  struct Spoken { long on, off; float at, end; };
  std::vector<Spoken> spoken[16];
  std::vector<char> sighFrom(n, 0), sighTo(n, 0);
  auto speaks = [&](int ch) { return in.wind[ch] && !in.ridden[ch]; };  // (its breaths; the rest x kSpeech)
  // A flute's register (PJ_WIND_LEAP, 1; with or without the speech): the higher notes speak with
  // faster air and come out louder by themselves; a flutist does not blow the highest note the
  // most, least of all in an inner or accompanying part. Under the part's median key, its notes
  // a little fuller; above, a little held back: -0.08 a unit of level an octave in a part under
  // the melody, -0.04 in the melody (to +-0.1). A note reached by a leap up of a third or more
  // is tongued softly and begun up to 0.06 below its level, grown into over the note.
  const double kLeap = kAll * knob("PJ_WIND_LEAP", 1.0);
  auto flutes = [&](int ch) { return kLeap > 0 && in.flute[ch] && !in.ridden[ch]; };
  int midKey[16];
  for (int ch = 0; ch < 16; ++ch) {
    std::vector<int> k;
    for (const DirNote& x : nt) if (x.ch == ch) k.push_back(x.key);
    midKey[ch] = k.empty() ? 60 : (std::nth_element(k.begin(), k.begin() + k.size() / 2, k.end()), k[k.size() / 2]);
  }
  auto register_ = [&](int ch, int key) {
    const double perOct = ch == melody ? 0.04 : 0.08;
    return kLeap * std::clamp(-perOct * (key - midKey[ch]) / 12.0, -0.1, 0.1);
  };
  for (int i = 0; i < n; ++i) {  // (the sighs, first: a note needs to know it resolves one)
    const DirNote& x = nt[i];
    const int nx = nextIn[i];
    if (kSpeech <= 0 || !speaks(x.ch) || nx < 0 || nt[nx].tick > x.tickOff + div / 16) continue;
    const int step = x.key - nt[nx].key;
    const long dur = x.tickOff - x.tick, ndur = nt[nx].tickOff - nt[nx].tick;
    if (step >= 1 && step <= 2 && weight(x.tick) >= 0.35 && weight(nt[nx].tick) < weight(x.tick) && ndur <= dur &&
        dur >= div && phraseOf(nt[nx].tick) == phraseOf(x.tick)) {  // (a quarter at least: not passagework)
      sighFrom[i] = 1;
      sighTo[nx] = 1;
    }
  }
  // A wind's trill: two keys a step apart, alternating at least four notes under 0.18 s each.
  //   - A flute's (PJ_FLUTE_TAKA, 1) double-tongued "ta-ka-ta-ka": every note tongued (not
  //     slurred), the "ta"s a little firmer, the "ka"s (the back of the tongue) softer and a
  //     shade shorter.
  //   - Any wind's played alive (PJ_TRILL_QUICKEN, 0.2; Baroque, a quantized file): begun slower
  //     and quickening to its end, its start and end kept (the rate from 1 - 0.2 to 1 + 0.2), as
  //     the organ's (PJ_ORGAN_TRILL). Begun on the upper note (the Baroque trill, from above, on
  //     the beat): that note leaned on, an appoggiatura's start.
  // (taka[i]: 1 a "ta", 2 a "ka", 0 not; trillAt[i]: its place in the trill from 1, 0 not in one)
  static const double kTaka = knob("PJ_FLUTE_TAKA", 1.0);
  const double kQuicken = kAll * knob("PJ_TRILL_QUICKEN", 0.2) * (baroque ? 1.0 : 0.5);
  std::vector<char> taka(n, 0);
  std::vector<int> trillAt(n, 0);
  std::vector<std::vector<int>> trillRuns;
  int takaTrills = 0;
  for (int i = 0; i < n; ++i) {
    if (trillAt[i] || !(speaks(nt[i].ch) || flutes(nt[i].ch) || (d.acts && in.pluck[nt[i].ch])) || (prevIn[i] >= 0 && trillAt[prevIn[i]])) continue;
    auto quick = [&](int q) {
      const long d = nt[q].tickOff - nt[q].tick;
      return d <= div / 2 && double(d) / div * lenAt(in.tempo, double(nt[q].tick) / div) < 0.18;
    };
    std::vector<int> run{i};
    for (int q = i; quick(q);) {
      const int nx = nextIn[q];
      if (nx < 0 || nt[nx].tick > nt[q].tickOff + div / 16) break;
      const int step = std::abs(nt[nx].key - nt[q].key);
      if (step < 1 || step > 2 || (run.size() >= 2 && nt[nx].key != nt[run[run.size() - 2]].key)) break;
      run.push_back(nx);
      q = nx;
    }
    if (run.size() >= 2 && !quick(run.back())) run.pop_back();  // (the trill's end note held: not tongued in it)
    if (run.size() < 4) continue;
    for (size_t k = 0; k < run.size(); ++k) trillAt[run[k]] = int(k) + 1;
    trillRuns.push_back(run);
    if (kTaka > 0 && flutes(nt[i].ch)) {
      ++takaTrills;
      for (size_t k = 0; k < run.size(); ++k) taka[run[k]] = k % 2 ? 2 : 1;
    }
  }
  // A flute's fast run (PJ_DIRECTOR_TONGUE, 1): three notes or more, each under 0.2 s and
  // joined (a gap under a 32nd), tongued double or triple: the note's place in its group of two
  // (ta-ka) or of three (a triplet's, a compound beat's eighths), counted from the beat's grid
  // (the run's own note value), so a pair's back note falls off the beat. The trills' ta-ka too.
  // (tongue[i]: kCueTongue's value)
  static const double kTongue = knob("PJ_DIRECTOR_TONGUE", 1.0);
  std::vector<char> tongue(n, 0);
  int tongueRuns = 0;
  if (kTongue > 0)
    for (int i = 0; i < n; ++i) {
      const int ch = nt[i].ch;
      if (!in.flute[ch] || tongue[i]) continue;
      auto ioi = [&](int q) { const int nx = nextIn[q]; return nx < 0 ? -1L : nt[nx].tick - nt[q].tick; };
      auto quick = [&](int q) {
        const long g = ioi(q);
        return g > 0 && g <= div / 2 && nt[nextIn[q]].tick <= nt[q].tickOff + div / 8 &&
               double(g) / div * lenAt(in.tempo, double(nt[q].tick) / div) < 0.2;
      };
      std::vector<int> run{i};
      for (int q = i; quick(q) && run.size() < 4096;) run.push_back(q = nextIn[q]);
      if (run.size() < 3) continue;
      std::vector<long> gs;
      for (size_t k = 0; k + 1 < run.size(); ++k) gs.push_back(ioi(run[k]));
      std::nth_element(gs.begin(), gs.begin() + gs.size() / 2, gs.end());
      const long g = std::max(1L, gs[gs.size() / 2]);
      const double per = double(div) / g;  // (notes a quarter)
      auto near = [&](double x) { return std::abs(per - x) < 0.12 * x; };
      const bool three = near(3) || near(6) || near(1.5) || (compound && (near(2) || near(4)));
      const long group = three ? 3 * g : 2 * g;
      ++tongueRuns;
      for (int q : run) {
        const int pos = int(std::lround(double(nt[q].tick % group) / g)) % (three ? 3 : 2);
        tongue[q] = char(three ? 3 + pos : 1 + pos);
      }
    }
  for (int i = 0; i < n; ++i)
    if (taka[i]) tongue[i] = taka[i];
  // (the time each trill's notes are moved by, onShift/offShift, filled in below with the
  // inequality's: per input note, in ticks)
  d.onShift.assign(n, 0);
  d.offShift.assign(n, 0);
  int quickened = 0;
  // The kinds of trill (PJ_TRILL_SHAPE, 1; the players rehearse each: tools/slurs.py trillways):
  //   - a short one (under 8 notes): steady in level, quickening from its start as above;
  //   - a long one: steady at first, then quickening towards its end; and in level
  //       linked on into a higher note: growing into it (a crescendo);
  //       linked on otherwise (a cadence's trill): an emphasis three quarters of the way in;
  //       the last of its phrase: dying away (a decrescendo);
  //       else: an emphasis half-way.
  // (trillDyn[i]: the note's level offset; the shapes ~ +-0.05 of the dynamics' 0..1)
  static const double kTrillShape = knob("PJ_TRILL_SHAPE", 1.0);
  std::vector<float> trillDyn(n, 0.0f);
  int trillKinds[5] = {};  // steady, growing, late emphasis, dying away, emphasis half-way
  for (const std::vector<int>& run : trillRuns) {
    const long t0 = nt[run.front()].tick, D = nt[run.back()].tickOff - t0;
    if (D <= 0) continue;
    const bool isLong = run.size() >= 8 && kTrillShape > 0;
    const int after = nextIn[run.back()];
    const bool linked = after >= 0 && nt[after].tick <= nt[run.back()].tickOff + div / 8;
    // (past the trill's held end note, if it has one: the note the phrase goes on to)
    const int main = std::min(nt[run[0]].key, nt[run[1]].key);
    int kind = 0;
    if (isLong) kind = linked ? (nt[after].key > main + 2 ? 1 : 2) : 3;
    if (isLong && !linked && after >= 0 && nt[after].tick <= nt[run.back()].tickOff + 2 * div) kind = 4;
    ++trillKinds[kind];
    if (kind > 0) {
      const double depth = 0.05 * kTrillShape * kAll;
      for (int q : run) {
        const double u = std::clamp(double(nt[q].tick - t0) / double(D), 0.0, 1.0);
        auto peak = [u](double at) { return std::max(0.0, 1 - std::fabs(u - at) / (u < at ? at : 1 - at)); };
        const double v = kind == 1 ? 2 * u - 1 : kind == 2 ? 1.5 * peak(0.75) - 0.5 : kind == 3 ? 0.6 - 1.6 * u : 1.5 * peak(0.5) - 0.5;
        trillDyn[q] = float(depth * v);
      }
    }
    if (!(kQuicken > 0 && (d.acts || d.gridded))) continue;
    // (a long one: the first 40 % steady, the slower rate; then quickening, more so)
    const double u0 = isLong ? 0.4 : 0.0, k = isLong ? 1.6 * kQuicken : kQuicken;
    auto g = [&](long t) {
      const double u = std::clamp(double(t - t0) / double(D), 0.0, 1.0);
      const double c1 = 1 + k * (1 - u0) * (1 - u0), v = std::max(0.0, u - u0);
      return t0 + long(std::lround(double(D) * (c1 * u - k * v * v)));
    };
    for (int q : run) {
      d.onShift[q] = g(nt[q].tick) - nt[q].tick;
      d.offShift[q] = g(nt[q].tickOff) - nt[q].tickOff;
    }
    ++quickened;
  }
  // --- Notes inégales (-style french, or PJ_INEGALES 1 in any Baroque reading; Hotteterre 1719,
  // Couperin, Quantz XI.12): in French music the running eighths by step are played unequal,
  // long-short, the first of each pair taking PJ_INEGALES_RATIO of the two (0.6; up to 2:1), every
  // part alike. Not in a compound metre, not across a leap, not a pair broken by a rest; the pair
  // on the beat, the second note the eighth after it.
  const bool inegal = baroque && !compound && (gFrench || knob("PJ_INEGALES", 0.0) > 0) && div % 2 == 0;
  int unequal = 0;
  if (inegal && (d.acts || d.gridded)) {
    const double r = std::clamp(knob("PJ_INEGALES_RATIO", 0.6), 0.5, 0.67);
    const long u = div / 2, sh = long(std::lround((2 * r - 1) * u));
    for (int i = 0; i < n; ++i) {
      const DirNote& x = nt[i];
      const int nx = nextIn[i];
      if (x.tick % div != 0 || nx < 0 || trillAt[i] || trillAt[nx]) continue;
      if (std::abs(x.tickOff - x.tick - u) > u / 8 || nt[nx].tick != x.tick + u || std::abs(nt[nx].tickOff - nt[nx].tick - u) > u / 8) continue;
      if (std::abs(nt[nx].key - x.key) > 2 || x.tickOff < nt[nx].tick - u / 8) continue;
      d.offShift[i] += sh;
      d.onShift[nx] += sh;
      ++unequal;
    }
  }
  // A flute's three repeated notes beginning an accompanying passage (PJ_FLUTE_REPEAT, 1; Baroque
  // x1, Classical x0.7, Romantic x0.3; Quantz's good and bad notes, the soft "di-ri" tonguing): a
  // part under the melody, after a rest or at a phrase's start, the same key three times, the
  // fourth another or none. Not three alike, but shaped by where the beat falls, portato (a hint
  // of air between them), the accompaniment kept under the soloist:
  //   - the first on the beat: DA-ra-da, leaned on, then lighter and lighter;
  //   - the third on the beat: ri-ti-DA, a pickup: light, warmer, arriving;
  //   - the second on the beat: da-DA-da;
  //   - none on a beat: ti-RI-ti, sneaking in feather-light (no new downbeat), a little warmth
  //     in the middle, released.
  // (repShape[i]: the note's accent, level and length; repAt[i]: its place in the three, 1..3)
  const double kRepN = kAll * knob("PJ_FLUTE_REPEAT", 1.0) * (baroque ? 1.0 : romantic ? 0.3 : 0.7);
  struct RepShape { float acc, lvl, len; };
  std::vector<RepShape> repShape(n, RepShape{0, 0, 1});
  std::vector<char> repAt(n, 0);
  int repeats = 0;
  if (kRepN > 0)
    for (int i = 0; i < n; ++i) {
      const int ch = nt[i].ch, pv = prevIn[i];
      if (!flutes(ch) || ch == melody || taka[i] || repAt[i]) continue;
      const bool starts = pv < 0 || nt[i].tick - nt[pv].tickOff >= div / 2 || phraseOf(nt[pv].tick) != phraseOf(nt[i].tick);
      if (!starts) continue;
      int r[3] = {i, nextIn[i], -1};
      if (r[1] < 0) continue;
      r[2] = nextIn[r[1]];
      if (r[2] < 0) continue;
      bool ok = true;
      for (int k = 1; k < 3 && ok; ++k)
        ok = nt[r[k]].key == nt[i].key && nt[r[k]].tick - nt[r[k - 1]].tickOff < div / 2 && nt[r[k]].tick - nt[r[k - 1]].tick <= 2 * div;
      const int r4 = nextIn[r[2]];
      if (!ok || (r4 >= 0 && nt[r4].key == nt[i].key && nt[r4].tick - nt[r[2]].tickOff < div / 2)) continue;
      const double w1 = weight(nt[r[0]].tick), w2 = weight(nt[r[1]].tick), w3 = weight(nt[r[2]].tick);
      static const RepShape kDown[3] = {{0.15f, 0.02f, 0.88f}, {-0.1f, -0.01f, 0.82f}, {-0.2f, -0.03f, 0.78f}};
      static const RepShape kUp[3] = {{-0.15f, -0.03f, 0.78f}, {-0.05f, -0.01f, 0.82f}, {0.15f, 0.02f, 0.9f}};
      static const RepShape kMid[3] = {{-0.1f, -0.02f, 0.8f}, {0.15f, 0.015f, 0.86f}, {-0.1f, -0.02f, 0.78f}};
      static const RepShape kOff[3] = {{-0.25f, -0.035f, 0.8f}, {0.05f, 0.0f, 0.85f}, {-0.12f, -0.02f, 0.76f}};
      const RepShape* sh = w1 >= 0.35 && w1 >= w2 && w1 >= w3 ? kDown
                           : w3 >= 0.35 && w3 > w1 && w3 >= w2 ? kUp
                           : w2 >= 0.35 && w2 > w1 && w2 > w3 ? kMid : kOff;
      ++repeats;
      for (int k = 0; k < 3; ++k) {
        repAt[r[k]] = char(k + 1);
        repShape[r[k]] = {float(kRepN * sh[k].acc), float(kRepN * sh[k].lvl), float(1 + kRepN * (sh[k].len - 1))};
      }
    }
  // --- Dissonance and resolution (PJ_DIRECTOR_HARMONY, 1; Quantz XVII.vi.12-14, C. P. E. Bach):
  // a dissonance struck on a beat (an appoggiatura, a suspension, a seventh against the bass) is
  // played a little louder and leaned on, the sharper the dissonance the more; its resolution, a
  // step down onto a consonance, is softer and lifted. Each note against the notes of the other
  // parts sounding when it begins (and against the lowest of them, the bass): a minor second or
  // major seventh 1, a tritone 0.8, a major second or minor seventh 0.6, a fourth over the bass
  // 0.4. Off the beat (passing notes) nothing. All the parts' accents; the speaking winds' level too.
  const double kHarm = kAll * knob("PJ_DIRECTOR_HARMONY", 1.0) * (baroque ? 1.0 : romantic ? 0.6 : 0.8);
  std::vector<float> diss(n, 0.0f);
  std::vector<char> resolves(n, 0);
  int dissonant = 0, resolved = 0;
  if (kHarm > 0) {
    long longest = 0;
    for (const DirNote& x : nt) longest = std::max(longest, x.tickOff - x.tick);
    auto score = [&](int i) {
      const DirNote& x = nt[i];
      int low = x.key;
      double sc = 0;
      std::vector<int> other;
      for (int j = i - 1; j >= 0 && x.tick - nt[j].tick <= longest; --j)
        if (nt[j].ch != x.ch && nt[j].tickOff > x.tick) other.push_back(nt[j].key);
      for (int j = i + 1; j < n && nt[j].tick == x.tick; ++j)
        if (nt[j].ch != x.ch) other.push_back(nt[j].key);
      for (int k : other) low = std::min(low, k);
      for (int k : other) {
        const int iv = ((x.key - k) % 12 + 12) % 12;
        sc = std::max(sc, iv == 1 || iv == 11 ? 1.0 : iv == 6 ? 0.8 : iv == 2 || iv == 10 ? 0.6 : 0.0);
      }
      if (low < x.key && (x.key - low) % 12 == 5) sc = std::max(sc, 0.4);
      return sc;
    };
    for (int i = 0; i < n; ++i) {
      if (weight(nt[i].tick) < 0.35) continue;
      const double sc = score(i);
      const int nx = nextIn[i];
      // (a dissonance that resolves: it falls by a step, soon, to something clearly less
      // dissonant; the note it clashes with, which does not, is not the dissonance)
      const bool res = nx >= 0 && nt[i].key - nt[nx].key >= 1 && nt[i].key - nt[nx].key <= 2 &&
                       nt[nx].tick - nt[i].tickOff < div / 2 && score(nx) < sc - 0.3;
      if (sc < 0.4 || !res) continue;
      diss[i] = float(kHarm * sc);
      ++dissonant;
      if (res) { resolves[nx] = 1; ++resolved; }
    }
  }
  // --- The harpsichord's chords rolled (PJ_HPSI_ROLL, 1; the director acting): a chord struck at
  // once on a plucked keyboard is a thud. Three notes or more begun together on its channels,
  // from the bass up:
  //   - in the music's flow, a quick roll (8 ms a note, to 40 ms) ending on the beat: the top note,
  //     the melody's, where it is written, the others just before it;
  //   - a chord that opens or closes a phrase, or is held two beats or more, broadly, from the
  //     beat (35 ms a note, to 180 ms; slower in a slow piece): the pillar arpeggio.
  static const double kRoll = knob("PJ_HPSI_ROLL", 1.0);
  int rolled = 0, broad = 0;
  if (d.acts && kRoll > 0 && baroque)
    for (int i = 0; i < n;) {
      int j = i;
      while (j < n && nt[j].tick == nt[i].tick) ++j;
      std::vector<int> ch;
      for (int q = i; q < j; ++q)
        if (in.pluck[nt[q].ch] && !trillAt[q]) ch.push_back(q);
      if (ch.size() >= 3) {
        std::sort(ch.begin(), ch.end(), [&](int a, int b) { return nt[a].key < nt[b].key; });
        const long t = nt[i].tick;
        long longest = 0;
        for (int q : ch) longest = std::max(longest, nt[q].tickOff - t);
        const double q1 = lenAt(in.tempo, double(t) / div);  // (a quarter, s)
        const int p = phraseOf(t);
        const bool pillar = t == d.phrases[p].first || longest >= 2 * div || t + longest >= d.phrases[p].second - div / 4;
        const double per = kRoll * (pillar ? std::min(0.035 * (q1 > 0.75 ? 1.4 : 1.0), 0.18 / (ch.size() - 1)) : std::min(0.008, 0.04 / (ch.size() - 1)));
        const long step = long(std::lround(per / q1 * div));
        for (size_t k = 0; k < ch.size(); ++k)
          d.onShift[ch[k]] += pillar ? long(k) * step : -long(ch.size() - 1 - k) * step;
        ++rolled;
        broad += pillar;
      }
      i = j;
    }
  int breaths = 0, leapsUp = 0, hpsiHeld = 0;
  std::vector<char> parts(n, 0);  // (a note that parts from the next: a phrase's end, a breath, a resolution, a portato)
  // Across the bar line (Phrasing.md 2.4; PJ_ONWARD, 1): a run of equal short notes (three or more, an eighth or
  // shorter, one at a time, each into the next) is not boxed by the bar: its notes' metric accents halved, they
  // lean onward, each a hair over the last (centred on the run: its average unchanged), into the longer note it
  // reaches, which takes the weight wherever in the bar it falls. Not in jazz (its lines keep planLineWeight).
  static const double kOnward = knob("PJ_ONWARD", 1.0);
  std::vector<float> runLean(n, 0.0f);   // (the onward lean of a run's note: -0.06 .. +0.06)
  std::vector<char> inRun(n, 0), runGoal(n, 0);
  int runs = 0;
  if (kOnward > 0 && !d.jazz) {
    // (each part's line: its onsets' top notes; a chord of the other hand under a run's note does not break it)
    for (int ch = 0; ch < 16; ++ch) {
      std::vector<int> top;
      for (int i = 0; i < n; ++i) {
        if (nt[i].ch != ch) continue;
        if (!top.empty() && nt[top.back()].tick == nt[i].tick) { if (nt[i].key > nt[top.back()].key) top.back() = i; }
        else top.push_back(i);
      }
      auto ioiAt = [&](size_t k) { return k + 1 < top.size() ? nt[top[k + 1]].tick - nt[top[k]].tick : 0L; };
      auto fits = [&](size_t k, long ioi) {  // (a note of the run: its value and its step the run's)
        return ioiAt(k) == ioi && std::labs(nt[top[k]].tickOff - nt[top[k]].tick - ioi) <= div / 8;
      };
      for (size_t k = 0; k < top.size();) {
        const long ioi = ioiAt(k);
        if (ioi <= 0 || ioi > div / 2 || !fits(k, ioi)) { ++k; continue; }
        size_t e = k;  // (the run: top[k] .. top[e])
        while (e + 1 < top.size() && fits(e + 1, ioi) && phraseOf(nt[top[e + 1]].tick) == phraseOf(nt[top[k]].tick)) ++e;
        // (its last short note, where a rest or another value follows it: its value the run's, its step not)
        if (e + 1 < top.size() && phraseOf(nt[top[e + 1]].tick) == phraseOf(nt[top[k]].tick) && nt[top[e + 1]].tick - nt[top[e]].tick == ioi &&
            std::labs(nt[top[e + 1]].tickOff - nt[top[e + 1]].tick - ioi) <= div / 8)
          ++e;
        const size_t len = e - k + 1;
        if (len >= 3) {
          ++runs;
          for (size_t r = 0; r < len; ++r) {
            inRun[top[k + r]] = 1;
            runLean[top[k + r]] = float(kOnward * (0.12 * double(r) / double(len - 1) - 0.06));
          }
          if (e + 1 < top.size()) {
            const int g = top[e + 1], l = top[e];
            if (nt[g].tick - nt[l].tickOff <= div / 16 && nt[g].tickOff - nt[g].tick >= 2 * ioi && phraseOf(nt[g].tick) == phraseOf(nt[l].tick))
              runGoal[g] = 1;
          }
        }
        k = e + 1;
      }
    }
  }

  long sinceBreath[16];
  std::fill(sinceBreath, sinceBreath + 16, -1L);
  // A trumpet's breaths, on the air it has (src/breathplan.h; PJ_TP_BREATH: with the volume lines, off without).
  std::vector<float> airLen(n, -1.0f), airDb(n, 0.0f);  // (a note's length as the plan has it, of its own; < 0: not planned)
  std::vector<char> airAfter(n, 0);                     // (a breath after this note)
  int airTaken = 0, airCut = 0, airNose = 0;
  double airLeast = 1, airMost = 0;
  static const bool kTpBreath = knob("PJ_TP_BREATH", knob("PJ_LINES", 1)) > 0;
  for (int ch = 0; ch < 16 && kTpBreath; ++ch) {
    if (!in.trumpet[ch] || in.ridden[ch]) continue;
    std::vector<int> idx;
    int chords = 0;
    for (int i = 0; i < n; ++i)
      if (nt[i].ch == ch) { chords += !idx.empty() && nt[idx.back()].tick == nt[i].tick; idx.push_back(i); }
    if (idx.empty() || chords > 0) continue;  // (a section's chords: not one player)
    std::vector<AirNote> ln;
    for (int i : idx) {
      const DirNote& x = nt[i];
      AirNote a{secsAt(in.tempo, double(x.tick) / div), secsAt(in.tempo, double(x.tickOff) / div), x.key, x.vel};
      a.quarter = lenAt(in.tempo, double(x.tickOff) / div);
      a.last = nextIn[i] < 0 || phraseOf(nt[nextIn[i]].tick) != phraseOf(x.tick);
      a.bound = sighFrom[i];
      ln.push_back(a);
    }
    const AirPlan ap = planTrumpetAir(ln, !d.gridded, in.airScale[ch]);
    if (d.inhale.empty()) d.inhale.assign(n, {});
    double sum = 0, secs = 0;
    std::vector<double> eff;
    size_t run = 0;
    auto settle = [&](size_t to) {  // (the effort about its breath's own average: Breathing.md 4.6)
      const double av = secs > 0 ? sum / secs : 0;
      for (size_t k = run; k < to; ++k) airDb[idx[k]] = float(-0.8 * (eff[k] - av) / 2);
      run = to;
      sum = secs = 0;
    };
    for (size_t k = 0; k < idx.size(); ++k) {
      if (ap.before[k].secs > 0) {
        settle(k);
        d.inhale[idx[k]] = {float(ap.before[k].secs), float(ap.before[k].litres), ap.before[k].nose};
        if (k > 0) airAfter[idx[k - 1]] = 1;
      }
      eff.push_back(-chestPressure(ap.fill[k]));
      const double s = std::max(0.01, ln[k].off - ln[k].on);
      sum += s * eff.back();
      secs += s;
      airLen[idx[k]] = float(std::clamp((ap.off[k] - ln[k].on) / s, 0.1, 1.0));
    }
    settle(idx.size());
    airTaken += ap.taken;
    airCut += ap.cut;
    airNose += ap.noses;
    airLeast = std::min(airLeast, ap.least);
    airMost = std::max(airMost, ap.most);
    if (std::getenv("PJ_LINE_LOG"))
      for (size_t k = 0; k < idx.size(); ++k)
        if (ap.before[k].secs > 0)
          std::fprintf(stderr, "   air: ch %d before beat %.2f: %.2f s, %.1f l, to %.0f %%%s (the note before x%.2f)\n", ch + 1, double(nt[idx[k]].tick) / div,
                       ap.before[k].secs, ap.before[k].litres, 100 * ap.before[k].depth, ap.before[k].nose ? ", the nose" : "", k ? airLen[idx[k - 1]] : 1.0f);
  }
  // --- The harpsichord's agogic accents (Phrasing.md 3.1 item 12; PJ_HPSI_AGOGIC, 1; the director acting, in any
  // style: a plucked keyboard's stress is time, not loudness, whatever the music's period). A note that matters comes
  // a little late, the time taken from the silence before it (Couperin's "suspension"; the note before keeps its
  // written end): a dissonance on a strong beat, the downbeat or the half bar (the appoggiatura leaned into: 25-35 ms
  // by its tension), the long note a run
  // goes to (25), a long note on the downbeat after shorter ones (15; a half bar's, 12), the phrase's crest (20: the
  // rubato lingers on it too). At most 40 ms, nor a quarter of the time from the note before (a quick passage keeps
  // its pulse), a chord moved whole; only where no other instrument strikes with it (an ensemble's beat is shared),
  // never under a drummer, not in a trill or its end. PJ_AGOGIC_LOG prints each.
  int agogics = 0;
  double agogicMs = 0;
  if (static const double kAgogic = knob("PJ_HPSI_AGOGIC", 1.0); kAgogic > 0 && d.acts && in.drums.empty()) {
    static const bool kLog = std::getenv("PJ_AGOGIC_LOG") != nullptr;
    std::vector<char> isClimax(n, 0);
    for (int p = 0; p < np; ++p)
      if (climax[p] >= 0) isClimax[climax[p]] = 1;
    // (a dissonance within the part itself too, both hands on one channel: the top note struck against the notes
    // sounding under it, as the harmony's score above, one that falls a step soon after onto something less sharp)
    long longest = 0;
    for (const DirNote& x : nt) longest = std::max(longest, x.tickOff - x.tick);
    auto under = [&](int i, long at) {
      const DirNote& x = nt[i];
      double sc = 0;
      int low = x.key;
      std::vector<int> other;
      for (int k = 0; k < n; ++k)
        if (k != i && nt[k].key < x.key && nt[k].tick <= at && nt[k].tickOff > at && at - nt[k].tick <= longest) other.push_back(nt[k].key);
      for (int k : other) low = std::min(low, k);
      for (int k : other) {
        const int iv = ((x.key - k) % 12 + 12) % 12;
        sc = std::max(sc, iv == 1 || iv == 11 ? 1.0 : iv == 6 ? 0.8 : iv == 2 || iv == 10 ? 0.6 : 0.0);
      }
      if (low < x.key && (x.key - low) % 12 == 5) sc = std::max(sc, 0.4);
      return sc;
    };
    auto ownDiss = [&](int q) {
      if (diss[q] > 0) return double(diss[q]);
      int nx = -1;  // (the part's next onset's top note: its line's next, a chord's other hand under it not)
      for (int k = q + 1; k < n; ++k) {
        if (nt[k].ch != nt[q].ch || nt[k].tick <= nt[q].tick) continue;
        if (nx >= 0 && nt[k].tick != nt[nx].tick) break;
        if (nx < 0 || nt[k].key > nt[nx].key) nx = k;
      }
      if (nx < 0 || nt[q].key - nt[nx].key < 1 || nt[q].key - nt[nx].key > 2 || nt[nx].tick - nt[q].tickOff >= div / 2) return 0.0;
      const double sc = under(q, nt[q].tick);
      // (a second, seventh or tritone: a fourth over a broken bass's one note is too often its chord's)
      return sc >= 0.6 && under(nx, nt[nx].tick) < sc - 0.3 ? sc : 0.0;
    };
    for (int i = 0; i < n;) {
      int j = i;
      while (j < n && nt[j].tick == nt[i].tick) ++j;
      bool alone = true, any = false;
      for (int q = i; q < j; ++q) {
        alone &= in.pluck[nt[q].ch] && !trillAt[q] && !(prevIn[q] >= 0 && trillAt[prevIn[q]]);
        any |= in.pluck[nt[q].ch];
      }
      if (!any || !alone) { i = j; continue; }
      const long t = nt[i].tick;
      const double w = weight(t);
      double ms = 0;
      long before = 0;  // (the time from the part's last onset)
      const char* why = "";
      for (int q = i; q < j; ++q) {
        const int pv = prevIn[q];
        if (pv < 0) continue;
        const long ioi = t - nt[pv].tick, dur = nt[q].tickOff - t;
        before = before ? std::min(before, ioi) : ioi;
        double m = 0;
        const char* r = "";
        if (const double ds = w >= 0.6 ? ownDiss(q) : 0.0; ds > 0) { m = 25 + 10 * std::min(1.0, ds); r = "a dissonance"; }
        else if (runGoal[q]) { m = 25; r = "a run's goal"; }
        else if (isClimax[q]) { m = 20; r = "the crest"; }
        else if (w >= 0.6 && dur >= 2 * ioi && ioi <= div) { m = t % bar == 0 ? 15 : 12; r = "a long note on the strong beat"; }
        if (m > ms) { ms = m; why = r; }
      }
      if (ms <= 0 || before <= 0) { i = j; continue; }
      const double q1 = lenAt(in.tempo, double(t) / div);
      const double room = 0.25 * double(before) / div * q1 * 1000;
      ms = std::min({kAgogic * ms, 40.0, room});
      const long sh = long(std::lround(ms / 1000 / q1 * div));
      if (ms < 8 || sh <= 0) { i = j; continue; }
      for (int q = i; q < j; ++q) d.onShift[q] += sh;
      ++agogics;
      agogicMs += ms;
      if (kLog)
        std::fprintf(stderr, "  (agogic beat %.2f key %d: %s, %.0f ms late)\n", double(t) / div, nt[i].key, why, ms);
      i = j;
    }
  }
  const double vibBase = baroque ? 0.5 : romantic ? 1.0 : 0.8;
  int keyLegatos = 0;
  for (int i = 0; i < n; ++i) {
    const DirNote& x = nt[i];
    Cue& c = d.cues[i];
    const long dur = std::max(1L, x.tickOff - x.tick);
    const double secs = double(dur) / div * lenAt(in.tempo, double(x.tick) / div);
    const int p = phraseOf(x.tick), nx = nextIn[i], pv = prevIn[i];
    const double w = weight(x.tick);
    bool chord = false;
    for (int q = i - 1; q >= 0 && nt[q].tick == x.tick && !chord; --q) chord = nt[q].ch == x.ch;
    for (int q = i + 1; q < n && nt[q].tick == x.tick && !chord; ++q) chord = nt[q].ch == x.ch;
    const bool gapless = nx >= 0 && nt[nx].tick <= x.tickOff + div / 16;
    const bool lastOfPhrase = nx < 0 || phraseOf(nt[nx].tick) != p;
    // Emphasis.
    double acc = (w - 0.3) * (baroque ? 0.25 : 0.15) * (inRun[i] ? 1 - 0.5 * kOnward : 1.0);
    acc += runLean[i];
    if (runGoal[i]) acc += std::max(0.0, kOnward * 0.15 - std::max(0.0, (w - 0.3) * (baroque ? 0.25 : 0.15)));  // (the run's goal)
    const long strong = (x.tick / div + 1) * div;
    if (w < 0.35 && strong < x.tickOff - div / 8 && weight(strong) > w + 0.2) acc += 0.3;  // a syncopation
    if (w >= 0.6 && (pv < 0 || x.tick - nt[pv].tickOff >= div / 2)) acc += 0.15;           // after a rest
    // (an upbeat: a short note after a rest, into a longer one on a stronger beat, is the springboard, not ghosted)
    if (kOnward > 0 && !d.jazz && !inRun[i] && w < 0.35 && (pv < 0 || x.tick - nt[pv].tickOff >= div / 4) && nx >= 0 &&
        nt[nx].tick <= x.tickOff + div / 16 && nt[nx].tickOff - nt[nx].tick > dur && weight(nt[nx].tick) >= w + 0.25)
      acc = std::max(acc, 0.0) + 0.05 * kOnward;
    if (i == climax[p]) acc += baroque ? 0.3 : 0.5;
    c.v[kCueAccent] = float(std::clamp(acc * kAcc, -1.0, 1.0));
    // Articulation.
    double len = 1;
    if (baroque && dur <= div && gapless && !lastOfPhrase)
      len = std::abs(nt[nx].key - x.key) > 2 || weight(nt[nx].tick) >= 0.6 ? 0.80 : 0.93;
    // (the volume lines: a bow, and lungs filled not long ago, go on over a join with no rest: no gap)
    const double ranOn = sinceBreath[x.ch] < 0 ? 0.0 : double(x.tickOff - sinceBreath[x.ch]) / div * lenAt(in.tempo, double(x.tick) / div);
    const bool onward = kLinePhrases && in.cont[x.ch] && lastOfPhrase && gapless && !baroque && (!in.wind[x.ch] || ranOn < 3.5);
    if (lastOfPhrase && gapless && !onward && airLen[i] < 0) {  // the breath: ~0.12 s, at most 17 % of the note
      const double breath = 0.12 / lenAt(in.tempo, double(x.tickOff) / div) * div;
      len = 1 - std::min(0.17 * dur, breath) / dur;
    }
    if (!lastOfPhrase && dur <= 2 * div) len *= keying(x.tick);
    // A finger legato (Phrasing.md 2.5; PJ_KEYLEGATO, 1): on a piano a line joined note to note is not let up at
    // the instant the next key goes down, as a quantized file writes it, but a moment after: the two sound together
    // ~12 % of the step, 8 to 40 ms (pianists' legato key overlaps grow with the time between the notes: Repp 1997,
    // "Acoustics, perception, and production of legato articulation on a computer-controlled grand piano", JASA
    // 102). Every voice that moves on at once; not a key struck again next (it must come up first), not at a
    // phrase's end (its breath), not in a repeated bar's keyed notes.
    static const double kKeyLegato = knob("PJ_KEYLEGATO", 1.0);
    if (d.acts && kKeyLegato > 0 && in.keyLegato[x.ch] && gapless && !lastOfPhrase && len >= 1 && nx >= 0) {
      bool again = false;
      for (int q = nx; q < n && nt[q].tick == nt[nx].tick; ++q) again |= nt[q].ch == x.ch && nt[q].key == x.key;
      if (!again && std::labs(nt[nx].tick - x.tickOff) <= div / 32) {
        const double step = double(nt[nx].tick - x.tick) / div * lenAt(in.tempo, double(x.tick) / div);
        const double ov = kKeyLegato * std::clamp(0.12 * step, 0.008, 0.040);
        len = 1 + ov / secs;
        ++keyLegatos;
      }
    }
    // (a wind line's speech: its sighs and its breaths)
    const bool speech = speaks(x.ch) && !chord;
    bool breathe = false;
    if (speech) {
      if (sighFrom[i]) { len = 1; acc += 0.25; }  // (leaned on, slurred into its resolution)
      if (sighTo[i]) { len = std::min(len, kLinePhrases && !baroque ? 1.0 : 0.75); acc -= 0.2; }  // (the resolution: softer, lifted)
      // The breath: the time since the line last had air (a rest, a phrase's end, a breath).
      if (sinceBreath[x.ch] < 0 || pv < 0 || x.tick - nt[pv].tickOff >= div / 8) sinceBreath[x.ch] = x.tick;
      const double ran = double(x.tickOff - sinceBreath[x.ch]) / div * lenAt(in.tempo, double(x.tick) / div);
      if ((lastOfPhrase && !onward) || !gapless) {
        sinceBreath[x.ch] = -1;
      } else if (airLen[i] < 0 && ran >= kBreathe && !sighFrom[i]) {
        const long ndur = nt[nx].tickOff - nt[nx].tick;
        const bool good = w >= 0.35 && (std::abs(nt[nx].key - x.key) > 2 || dur > ndur);
        breathe = good || (ran >= 1.8 * kBreathe && weight(nt[nx].tick) >= 0.35);
        if (breathe) {
          ++breaths;
          const double b = 0.15 / lenAt(in.tempo, double(x.tickOff) / div) * div;
          len = std::min(len, 1 - std::min(0.4 * dur, b) / dur);
          sinceBreath[x.ch] = -1;
        }
      }
    }
    if (airLen[i] >= 0) {  // (a trumpet's: the plan's)
      len = std::min(len, double(airLen[i]));
      breathe = airAfter[i];
    }
    // (a flute's leap up: tongued softly, "dah", not "tah": the top note eased into)
    const int leapUp = flutes(x.ch) && !chord && pv >= 0 && x.tick - nt[pv].tickOff < div / 2 ? x.key - nt[pv].key : 0;
    leapsUp += leapUp >= 3;
    if (leapUp >= 3) acc -= kLeap * std::min(0.25, 0.04 * (leapUp - 2));
    if (trillAt[i] == 1 && nextIn[i] >= 0 && nt[nextIn[i]].key < x.key) acc += 0.15 * kQuicken / 0.2;  // (from above: leaned on)
    if (taka[i]) {  // (ta-ka: tongued through, the ka softer and a shade shorter)
      acc += kTaka * (taka[i] == 1 ? 0.08 : -0.1);
      len = std::min(len, taka[i] == 1 ? 0.9 : 0.82);
    }
    // A repeated note ends the legato (PJ_DIRECTOR_REPEATLIFT, 1): a line that comes back to the
    // key it is on asks the slur to stop there. The note before the repeat is let go, not cut at
    // the last instant: a lift of 15 % of it, at most 70 ms, and never slurred into the next.
    static const double kRepLift = knob("PJ_DIRECTOR_REPEATLIFT", 1.0);
    const bool repeatNext = !chord && nx >= 0 && nt[nx].key == x.key && gapless && !trillAt[i];
    if (repeatNext && kRepLift > 0) {
      const double lift = std::min(0.15 * dur, 0.07 / std::max(1e-3, lenAt(in.tempo, double(x.tickOff) / div)) * div);
      len = std::min(len, 1 - kRepLift * lift / dur);
    }
    // The harpsichord's touch (PJ_HPSI_TOUCH, 1; Baroque, the director acting): its loudness is
    // time. A little daylight between notes (speech's consonants), the strong beats fuller and
    // held, the weak ones lighter and more detached; a dissonance held its whole value, its
    // resolution let go early; a broken chord's tones held on past their value (over-legato: the
    // harmony blooming in the case, the fingers its pedal), to the half bar, never past the same
    // key's next note.
    static const double kTouch = knob("PJ_HPSI_TOUCH", 1.0);
    if (d.acts && baroque && in.pluck[x.ch] && kTouch > 0 && !chord && !trillAt[i]) {
      if (gapless && !lastOfPhrase && dur <= 2 * div)
        len = std::min(len, 1 - kTouch * (w >= 0.6 ? 0.03 : w >= 0.35 ? 0.07 : 0.13));
      if (diss[i] > 0) len = std::max(len, 1.0);
      if (resolves[i]) len = std::min(len, 1 - kTouch * 0.15);
      const int nx2 = nextIn[i];
      if (nx2 >= 0 && dur <= div && gapless) {
        const int leap = std::abs(nt[nx2].key - x.key);
        if (leap >= 3 && leap <= 9 && leap != 6) {
          long until = (x.tick / (bar / 2) + 1) * (bar / 2);  // (to the half bar)
          for (int q = nx2; q >= 0 && nt[q].tick < until; q = nextIn[q])
            if (nt[q].key == x.key) { until = nt[q].tick - div / 32; break; }
          const double over = double(until - x.tick) / dur;
          if (over > 1.05) { len = 1 + kTouch * (std::min(over, 4.0) - 1); ++hpsiHeld; }
        }
      }
    }
    const bool harm = diss[i] > 0 || resolves[i];
    if (diss[i] > 0) acc += 0.3 * diss[i];  // (the dissonance leaned on; its resolution softer)
    if (resolves[i]) acc -= 0.2 * kHarm;
    if (repAt[i]) { acc += repShape[i].acc; len = std::min(len, double(repShape[i].len)); }  // (portato, shaped)
    if (speech || leapUp >= 3 || trillAt[i] || repAt[i] || harm) c.v[kCueAccent] = float(std::clamp(acc * kAcc, -1.0, 1.0));
    c.v[kCueLength] = float(1 + (len - 1) * std::min(1.0, kAll));
    static const bool kAccLog = std::getenv("PJ_ACCENT_LOG") != nullptr;
    if (kAccLog)
      std::fprintf(stderr, "  (accent ch %d beat %6.2f key %3d: %+.3f%s%s, length x%.3f)\n", x.ch + 1, double(x.tick) / div, x.key,
                   c.v[kCueAccent], inRun[i] ? " run" : "", runGoal[i] ? " goal" : "", c.v[kCueLength]);
    c.v[kCueLegato] = gapless && !lastOfPhrase && !breathe && !taka[i] && !repAt[i] && !repeatNext && len > 0.9 ? 1.0f : 0.0f;
    parts[i] = chord || lastOfPhrase || breathe || (sighTo[i] && !(kLinePhrases && !baroque)) || repAt[i] || taka[i] || repeatNext;
    c.v[kCuePhraseEnd] = lastOfPhrase ? (p == np - 1 ? 2.0f : 1.0f) : 0.0f;
    c.v[kCuePhraseStart] = pv < 0 || phraseOf(nt[pv].tick) != p ? 1.0f : 0.0f;
    c.v[kCueClimax] = i == climax[p] ? 1.0f : 0.0f;
    c.v[kCueMelody] = x.ch == melody ? 1.0f : 0.0f;
    c.v[kCueTongue] = float(tongue[i]);
    c.v[kCueMute] = muted[p] ? 1.0f : 0.0f;
    // Vibrato: none on Baroque passagework, an ornament on its long notes; light in the
    // Classical; always there in the Romantic; widest at the climax, wider when louder.
    // (near: a note too short for it, by how much: for the planner's want, src/midifile.cc)
    double vib = 0, delay = 0.2, near = 0;
    if (baroque) { vib = dur >= div && secs >= 0.5 ? vibBase : 0; delay = 0.35; near = std::min(double(dur) / div, secs / 0.5); }
    else if (romantic) { vib = secs >= 0.25 ? vibBase : 0.3; delay = 0.12; }
    else { vib = secs >= 0.3 ? vibBase : 0; delay = 0.2; near = secs / 0.3; }
    const double place = (i == climax[p] ? 1.3 : 1.0) * (lastOfPhrase ? 0.7 : 1.0);
    c.v[kCueVibNear] = vib == 0 ? float(std::min(near, 0.999)) : 0.0f;
    c.v[kCueVibWould] = float(1 + (vibBase * place - 1) * std::min(1.0, kAll * kVib));
    if (i == climax[p]) vib *= 1.3;
    if (lastOfPhrase) vib *= 0.7;
    c.v[kCueVibDepth] = float(1 + (vib - 1) * std::min(1.0, kAll * kVib));
    c.v[kCueVibDelay] = float(delay);
    c.v[kCueVibRate] = float(1 + (romantic ? 0.04 : 0.0) + 0.03 * c.v[kCueAccent]);
    // A long note of a line swells and fades.
    // (a wind line's notes: the bar's stress and each note's own shape)
    if (speech || flutes(x.ch)) {
      const double g = w >= 1 ? 0.05 : w >= 0.6 ? 0.035 : w >= 0.35 ? 0.01 : w >= 0.1 ? -0.03 : -0.045;
      const double lean = sighFrom[i] ? 0.05 : sighTo[i] ? -0.05 : 0.0;
      const double at = speech ? kSpeech * (g + lean) : 0.0;
      const double relax = speech && secs >= 0.2 ? kSpeech * std::min(0.05, 0.03 + 0.02 * secs) : 0.0;
      // (a flute's high notes not its loudest: blown under the register's own rise; the leap's
      // top note begun a little below and grown into)
      const double reg = flutes(x.ch) ? register_(x.ch, x.key) : 0.0;
      const double tk = taka[i] ? kTaka * (taka[i] == 1 ? 0.01 : -0.01) : 0.0;
      const double rp = repShape[i].lvl + 0.04 * diss[i] - (resolves[i] ? 0.03 * kHarm : 0.0);
      const double dip = leapUp >= 3 ? kLeap * std::min(0.06, 0.012 * (leapUp - 2)) : 0.0;
      spoken[x.ch].push_back({x.tick, x.tickOff, float(at + reg + tk + rp - dip), float(at - relax + reg + tk + rp)});
    }
    const bool longSpoken = speech && dur >= div && secs >= 0.6;
    if (!chord && x.ch != bass && (longSpoken || (dur >= 3 * div / 2 && secs >= 0.8)) && !in.ridden[x.ch]) {
      const float depth = float(kDyn * (longSpoken ? 0.12 * kSpeech : baroque ? 0.06 : romantic ? 0.16 : 0.10));
      const float peak = lastOfPhrase ? 0.35f : 0.55f;
      c.v[kCueSwell] = depth;
      c.v[kCueSwellPeak] = peak;
      swells[x.ch].push_back({x.tick, x.tick + long(peak * dur), x.tickOff, depth});
    }
  }

  // The flutes' joins: slurred, semi-slurred or tongued (src/joins.h; PJ_JOINS, 1; 0: the players' own).
  // Planned where the file's joins say nothing: a quantized file's, or a played part whose notes are
  // nearly all joined alike; a played part that joins some and parts others has said it itself.
  int joinN[4] = {}, joinParts = 0;
  bool joinsPlanned[16] = {};  // (and so its bowing, below)
  static const double kJoins = knob("PJ_JOINS", 1);
  for (int ch = 0; kJoins > 0 && ch < 16; ++ch) {
    if (!in.flute[ch] && !in.joins[ch]) continue;
    std::vector<int> ln;
    int stacked = 0;
    for (int i = 0; i < n; ++i) {
      if (nt[i].ch != ch) continue;
      if (ln.empty() || nt[ln.back()].tick != nt[i].tick) ln.push_back(i);
      else ++stacked;
    }
    if (!in.flute[ch] && stacked > 0.03 * ln.size()) continue;  // (chords: a section's, double stops)
    auto sec = [&](long ticks, int i) { return double(ticks) / div * lenAt(in.tempo, double(nt[i].tick) / div); };
    auto over = [&](int a, int b) { return sec(nt[a].tickOff - nt[b].tick, b); };  // (> 0: overlapped, < 0: a gap; s)
    int pairs = 0, overlapped = 0, touching = 0;
    for (size_t k = 1; k < ln.size(); ++k) {
      const double o = over(ln[k - 1], ln[k]);
      if (o < -0.25) continue;  // (a rest)
      ++pairs;
      overlapped += o > 0.003;
      touching += o >= -0.03;
    }
    if (pairs < 4 || (!d.gridded && overlapped > 0.1 * pairs && overlapped < 0.9 * pairs && touching < 0.97 * pairs)) continue;
    const JoinStyle js = d.jazz ? JoinStyle::kJazz : d.amped || (!in.drums.empty() && !baroque) ? JoinStyle::kPlain
                         : baroque ? JoinStyle::kBaroque : romantic ? JoinStyle::kRomantic : JoinStyle::kClassical;
    const long beatLen = compound ? 3 * div / 2 : div;
    std::vector<JoinNote> line(ln.size());
    for (size_t k = 0; k < ln.size(); ++k) {
      const int i = ln[k];
      const DirNote& x = nt[i];
      JoinNote& j = line[k];
      const long at = x.tick + div / 32;  // (a played note a little before its beat is on it)
      j.weight = weight(x.tick % beatLen < div / 16 ? x.tick - x.tick % beatLen : x.tick);
      j.bar = at % bar < div / 8;
      j.beat = at % beatLen < div / 8;
      j.offbeat = x.tick % div >= 45 * div / 100 && x.tick % div <= 72 * div / 100;
      j.trill = trillAt[i] > 0;
      j.repeat = repAt[i] > 0;
      j.sigh = sighTo[i] > 0;
      j.vel = x.vel;
      j.ioi = sec(k + 1 < ln.size() ? nt[ln[k + 1]].tick - x.tick : x.tickOff - x.tick, i);
      if (k == 0) continue;
      const int q = ln[k - 1];
      const double o = over(q, i);
      j.first = d.cues[i].v[kCuePhraseStart] > 0.5f;
      j.step = x.key - nt[q].key;
      j.velBefore = nt[q].vel;
      j.before = sec(x.tick - nt[q].tick, i);
      j.joined = o >= -0.03 && o <= 0.5 * j.before && !(parts[q] && !(d.cues[q].v[kCuePhraseEnd] > 0.5f && o > 0.003)) && nextIn[q] == i;
    }
    const std::vector<char> jn = planJoins(line, js);
    ++joinParts;
    joinsPlanned[ch] = true;
    for (size_t k = 1; k < ln.size(); ++k) {
      // (a bow: the brushed note a change of bow, a portato only where one key is said again)
      const bool turn = in.joins[ch] && !in.wind[ch] && jn[k] == kJoinSemi;
      d.cues[ln[k]].v[kCueJoin] = float(turn ? char(kJoinTongue) : jn[k]);
      ++joinN[int(jn[k])];
      if (jn[k] == kJoinSlur || (jn[k] == kJoinSemi && !turn)) {  // (the note before it sounds to its end)
        d.cues[ln[k - 1]].v[kCueLength] = std::max(d.cues[ln[k - 1]].v[kCueLength], 1.0f);
        d.cues[ln[k - 1]].v[kCueLegato] = 1;
      }
    }
  }
  if (joinParts)
    std::fprintf(stderr, "  the joins (%d parts): %d slurred, %d semi-slurred, %d tongued, %d their own\n", joinParts, joinN[kJoinSlur],
                 joinN[kJoinSemi], joinN[kJoinTongue], joinN[kJoinOwn]);

  // --- A wind line's own shape (PJ_WIND_ARC, 1; Baroque x0.5, Classical x0.8, Romantic x1): each
  // phrase rises to the line's highest note in it and falls after (the melody's own charge), and
  // the whole follows the piece's drama (PJ_WIND_DRAMA, 1): how busy all the parts are just now
  // (onsets a second, over a bar each side) against the piece's median: busier, fuller and more
  // urgent (up to +0.07); calmer, more intimate (down to -0.07).
  const double kArc = kAll * knob("PJ_WIND_ARC", 1.0) * (baroque ? 0.5 : romantic ? 1.0 : 0.8);
  const double kDrama = kAll * knob("PJ_WIND_DRAMA", 1.0);
  std::vector<long> allOn;
  for (const DirNote& x : nt) allOn.push_back(x.tick);  // (sorted: nt is)
  auto activity = [&](long t) {
    const long lo = t - bar, hi = t + bar;
    const long c = long(std::upper_bound(allOn.begin(), allOn.end(), hi) - std::lower_bound(allOn.begin(), allOn.end(), lo));
    return double(c) / std::max(1e-3, double(hi - lo) / div * lenAt(in.tempo, double(t) / div));
  };
  double medAct = 1;
  {
    std::vector<double> a;
    for (long b = 0; b < lastOff; b += bar) a.push_back(activity(b));
    if (!a.empty()) { std::nth_element(a.begin(), a.begin() + a.size() / 2, a.end()); medAct = std::max(0.1, a[a.size() / 2]); }
  }
  auto drama = [&](long t) {
    return float(kDrama * 0.07 * std::clamp(std::log2(std::max(1e-3, activity(t)) / medAct), -1.5, 1.5) / 1.5);
  };
  std::vector<long> peakOf[16];  // [ch][phrase]: its highest note's tick (-1: silent there)
  for (int ch = 0; ch < 16; ++ch) {
    if (!speaks(ch)) continue;
    peakOf[ch].assign(np, -1);
    std::vector<int> top(np, -1);
    for (int i = 0; i < n; ++i)
      if (nt[i].ch == ch) {
        const int p = phraseOf(nt[i].tick);
        if (top[p] < 0 || nt[i].key > top[p]) { top[p] = nt[i].key; peakOf[ch][p] = nt[i].tick; }
      }
    // (an orchestra's: the high point the conductor's, the melody's climax, by their share)
    if (d.conducted > 0)
      for (int p = 0; p < np; ++p)
        if (peakOf[ch][p] >= 0 && climax[p] >= 0)
          peakOf[ch][p] += long(std::lround(d.conducted * double(nt[climax[p]].tick - peakOf[ch][p])));
  }
  auto lineArc = [&](int ch, long t) {
    if (peakOf[ch].empty()) return 0.0f;
    const int p = phraseOf(t);
    const long s = d.phrases[p].first, e = d.phrases[p].second, pk = peakOf[ch][p];
    if (pk < 0) return 0.0f;
    double v;
    if (t <= pk) v = -0.03 + 0.09 * double(t - s) / double(std::max(1L, pk - s));
    else v = 0.06 - 0.11 * double(t - pk) / double(std::max(1L, e - pk));
    // (an accompanying flute part does not climb to its top note: a third of the arc)
    return float(kArc * (in.flute[ch] && ch != melody && kLeap > 0 ? 0.33 : 1.0) * std::clamp(v, -0.05, 0.06));
  };

  // --- A wind part's own velocities (a played file's; the owner: a higher velocity is "a stronger
  // note from the very beginning" or "belongs to a line of expansion"): read as a line and accents
  // (src/velline.h). The line goes into the part's level, gliding through the bound notes of a
  // crescendo (the breath, not a step and a harder tongue at each note); the key is played at
  // the part's usual velocity plus the note's accent. PJ_VELLINE (1; 0: the keys as written).
  // A unit of level is ~20 dB (the players' loudness, PJ_DIRECTOR_WINDDB 16, and their breath);
  // General MIDI's velocity curve is 33.3 dB a decade (tools/velcurve.py).
  struct LineNote { long on, off; float at, end; };
  std::vector<LineNote> velLine[16];
  static const double kVelLine = knob("PJ_VELLINE", 1.0);
  int lineParts = 0, lineGlides = 0, lineAccents = 0;
  static const bool kLines = knob("PJ_LINES", 1) > 0;
  auto lineOf = [&](int ch) { return kLines && in.cont[ch] && !in.rides[ch] && chNotes[ch] >= 3; };
  // (Believed by what they carry (Phrasing.md 2.0, d.velInfo; PJ_VELINFO 1, 0: all believed as before): the line
  // by its share, the accents by theirs, the rest the plan's; a jitter's noise and a sequencer's beat pattern
  // played flat. A part whose level the file rides itself (CC 11, CC 7) keeps the ride as its line, and its
  // velocities give only their accents (PJ_VELRIDE 1; 0: every key as written, each a fader step).)
  static const bool kVelInfo = knob("PJ_VELINFO", 1) > 0, kVelRide = knob("PJ_VELRIDE", 1) > 0;
  static const double kRideLine = knob("PJ_VELRIDE_LINE", 1.0);
  auto rideHeld = [&](int ch) { return kVelRide && kLines && in.cont[ch] && in.rides[ch] && chNotes[ch] >= 3; };
  // (Where the director reads the whole file (its velocities flat: three values at most), a held part's few values
  // are judged as well: a beat pattern's or a jitter's not played as a fader step at each key.)
  if ((self || (d.acts && kVelInfo)) && kVelLine > 0) {
    d.keyVel.assign(n, 0);
    d.bodyVel.assign(n, 0);
    for (int ch = 0; ch < 16; ++ch) {
      if ((!(self && speaks(ch)) && !lineOf(ch) && !rideHeld(ch)) || chNotes[ch] < 3) continue;
      const float wl = kVelInfo ? d.velInfo[ch].line : 1.0f, wa = kVelInfo ? d.velInfo[ch].accent : 1.0f;
      const bool ridden = in.rides[ch];
      std::vector<VelNote> part;
      std::vector<int> idx;
      for (int i = 0; i < n; ++i)
        if (nt[i].ch == ch) part.push_back({nt[i].tick, nt[i].tickOff, nt[i].vel}), idx.push_back(i);
      const std::vector<VelReading> rd = readVelocities(part, div);
      std::vector<float> lines;
      bool varied = false;
      for (const VelReading& r : rd) lines.push_back(r.line), varied |= r.accent != 0 || r.line != rd[0].line;
      if (!varied) continue;
      std::nth_element(lines.begin(), lines.begin() + lines.size() / 2, lines.end());
      const float ref = lines[lines.size() / 2];
      auto levelOf = [&](float v) { return float(wl * kVelLine * std::clamp(33.3 * std::log10(std::max(1.0f, v) / ref) / 20, -0.4, 0.4)); };
      ++lineParts;
      for (size_t k = 0; k < rd.size(); ++k) {
        if (!ridden) velLine[ch].push_back({part[k].tick, part[k].tickOff, levelOf(rd[k].line), levelOf(rd[k].lineEnd)});
        // (ridden: the velocities' own line kept in the keys as far as believed: a notation program's p and f
        // beside the ride, changing only at its sections; a jitter's or a beat pattern's not)
        const float own = ridden ? float(kRideLine) * wl * (rd[k].line - ref) : 0.0f;
        d.keyVel[idx[k]] = std::clamp(int(std::lround(ref + own + wa * rd[k].accent)), 1, 127);
        // (the body keeps PJ_VELBODY of the accent; a short note all of it: an eighth or less, from there less up to a quarter)
        static const double kBody = knob("PJ_VELBODY", 0.12);
        if (kBody >= 0 && kBody < 1) {
          const double len = double(part[k].tickOff - part[k].tick) / div;
          const double keep = kBody + (1 - kBody) * std::clamp((1.0 - len) / 0.5, 0.0, 1.0);
          d.bodyVel[idx[k]] = std::clamp(int(std::lround(ref + own + keep * wa * rd[k].accent)), 1, 127);
        }
        lineGlides += rd[k].lineEnd != rd[k].line;
        lineAccents += rd[k].accent > 0;
      }
    }
  }

  // --- Each part's level: the arc, the melody a little over the others, its swells.
  for (int ch = 0; ch < 16; ++ch) {
    if (chNotes[ch] == 0 || in.ridden[ch] || (self && !speaks(ch))) continue;
    const float off = float(kDyn * (channels < 2 ? 0.0 : ch == melody ? 0.05 : -0.02));
    std::vector<long> at;
    for (auto& a : arc) at.push_back(a.first);
    for (const Swell& s : swells[ch]) { at.push_back(s.on); at.push_back(s.peak); at.push_back(s.off); }
    for (const Spoken& s : spoken[ch]) { at.push_back(s.on); at.push_back(std::max(s.on + 1, s.off - 1)); }
    for (const LineNote& s : velLine[ch]) { at.push_back(s.on); at.push_back(std::max(s.on + 1, s.off - 1)); }
    std::sort(at.begin(), at.end());
    at.erase(std::unique(at.begin(), at.end()), at.end());
    size_t k = 0, q = 0;
    // (a spoken note's offset at t: from its start to its end, held over the gap after it)
    auto said = [&](long t) {
      const std::vector<Spoken>& v = spoken[ch];
      while (q + 1 < v.size() && v[q + 1].on <= t) ++q;
      if (v.empty() || v[q].on > t) return 0.0f;
      const Spoken& s = v[q];
      const long e = std::max(s.on + 1, s.off - 1);
      return t >= e ? s.end : s.at + (s.end - s.at) * float(t - s.on) / float(e - s.on);
    };
    // (the file's own line at t: through the note sounding, held over the gap after it)
    size_t lq = 0;
    auto fileLine = [&](long t) {
      const std::vector<LineNote>& v = velLine[ch];
      while (lq + 1 < v.size() && v[lq + 1].on <= t) ++lq;
      if (v.empty() || v[lq].on > t) return v.empty() ? 0.0f : v[0].at;
      const LineNote& s = v[lq];
      const long e = std::max(s.on + 1, s.off - 1);
      return t >= e ? s.end : s.at + (s.end - s.at) * float(t - s.on) / float(e - s.on);
    };
    for (long t : at) {
      while (k < swells[ch].size() && swells[ch][k].off < t) ++k;
      float bump = 0;
      if (k < swells[ch].size() && swells[ch][k].on <= t) {
        const Swell& s = swells[ch][k];
        bump = t <= s.peak ? s.depth * float(t - s.on) / float(std::max(1L, s.peak - s.on))
                           : s.depth * (1 - 1.3f * float(t - s.peak) / float(std::max(1L, s.off - s.peak)));
      }
      // (a spoken long note begins below its level: the swell rises from softer)
      float soft = 0;
      if (!spoken[ch].empty() && k < swells[ch].size() && swells[ch][k].on == t) soft = -0.04f * float(kSpeech);
      const float own = speaks(ch) ? lineArc(ch, t) + drama(t) + fileLine(t) : 0.0f;
      d.level[ch].push_back({t, std::clamp(levelAt(arc, t) + off + bump + soft + said(t) + own, 0.05f, 0.95f)});
    }
  }
  // --- The volume lines (PJ_LINES; VolumeLines.md): every continuous part's level as one curve.
  std::string lineWhy;
  if (airTaken > 0) {
    char b4[200];
    std::snprintf(b4, sizeof b4, "\n  the brass players' air: %d breaths (%d out of a note's end, %d through the nose), the deepest to %.0f %%, the least left %.0f %%", airTaken, airCut, airNose, 100 * airMost, 100 * airLeast);
    lineWhy = b4;
  }
  if (kLines && std::getenv("PJ_LINE_LOG")) {
    std::string z = "  phrases (beats):";
    for (auto& [a, b] : d.phrases) z += " " + std::to_string(double(a) / div).substr(0, 5) + "-" + std::to_string(double(b) / div).substr(0, 5);
    std::fprintf(stderr, "%s\n", z.c_str());
    for (int i = 0; i < n; ++i) if (d.cues[i].v[kCueLength] < 0.95) std::fprintf(stderr, "   short: ch %d beat %.2f x%.2f end %g\n", nt[i].ch + 1, double(nt[i].tick) / div, d.cues[i].v[kCueLength], d.cues[i].v[kCuePhraseEnd]);
  }
  if (kLines && !d.phrases.empty()) {
    LineSetting ls;
    ls.div = div;
    ls.bar = bar;
    ls.end = lastOff + bar;
    std::vector<double> q4;
    for (const DirTempo& x : in.tempo) q4.push_back(x.len);
    if (!q4.empty()) { std::nth_element(q4.begin(), q4.begin() + q4.size() / 2, q4.end()); ls.quarter = q4[q4.size() / 2]; }
    ls.style = d.jazz ? 3 : d.amped || (!in.drums.empty() && !baroque && d.conducted <= 0) ? 4 : baroque ? 0 : romantic ? 2 : 1;
    ls.phrases = d.phrases;
    // (the terraces; an orchestra's, the conductor's hairpins, each part's own shaping the less)
    if (baroque || d.conducted > 0)
      for (const auto& a : arc) ls.base.push_back({a.first, (baroque ? 1.0 : d.conducted) * 20 * (a.second - 0.5)});
    ls.conductor = d.conducted;
    for (int p = 0; p < np; ++p) ls.goals.push_back(climax[p] >= 0 ? nt[climax[p]].tick : -1);
    for (long t = 0; t < lastOff + bar; t += bar) ls.busy.push_back({t, std::log2(std::max(1e-3, activity(t)) / medAct)});
    std::vector<LinePart> lp;
    for (int ch = 0; ch < 16; ++ch) {
      if (!lineOf(ch)) continue;
      LinePart q;
      q.ch = ch;
      std::vector<int> idx;
      for (int i = 0; i < n; ++i) if (nt[i].ch == ch) idx.push_back(i);
      int chords = 0;
      size_t sp = 0;
      for (size_t k = 0; k < idx.size(); ++k) {
        const int i = idx[k];
        LineWish w{nt[i].tick, nt[i].tickOff, nt[i].key, nt[i].vel};
        w.weight = weight(nt[i].tick);
        w.diss = diss[i];
        w.resolves = resolves[i];
        w.chord = (k > 0 && nt[idx[k - 1]].tick == nt[i].tick) || (k + 1 < idx.size() && nt[idx[k + 1]].tick == nt[i].tick);
        w.first = d.cues[i].v[kCuePhraseStart] > 0.5f;
        w.last = d.cues[i].v[kCuePhraseEnd] > 0.5f;
        while (sp + 1 < spoken[ch].size() && spoken[ch][sp].on < nt[i].tick) ++sp;
        if (sp < spoken[ch].size() && spoken[ch][sp].on == nt[i].tick) { w.ownDb = 20 * spoken[ch][sp].at; w.ownEndDb = 20 * spoken[ch][sp].end; }
        if (k < velLine[ch].size() && velLine[ch].size() == idx.size()) { w.fileDb = 20 * velLine[ch][k].at; w.fileEndDb = 20 * velLine[ch][k].end; }
        w.ownDb += airDb[i];
        w.ownEndDb += airDb[i];
        chords += w.chord;
        q.notes.push_back(w);
      }
      q.slope = in.contSlope[ch];
      q.melodic = chords < int(idx.size()) / 2;
      // (a part that has its own velocities has said a share of it)
      if (!velLine[ch].empty()) q.size = float(1 - 0.4 * (kVelInfo ? d.velInfo[ch].line : 1.0f));
      // (an orchestra's: the conductor's arc carries the phrase, PJ_CONDUCTOR_OWN of the part's own left at the full share)
      static const double kCondOwn = knob("PJ_CONDUCTOR_OWN", 0.4);
      if (!baroque && !arc.empty()) q.size *= 1 - d.conducted * (1 - kCondOwn);
      lp.push_back(std::move(q));
    }
    const LinePlan pl = planVolumeLines(lp, ls);
    int goals = 0, shaped = 0;
    for (const PlannedLine& x : pl.parts) {
      d.level[x.ch].clear();
      d.lined[x.ch] = true;
      d.lines = true;
      for (const auto& [t, db] : x.db) d.level[x.ch].push_back({t, float(std::clamp(0.5 + kAll * knob("PJ_LINE_DB", 1.0) * db / 20, 0.05, 0.95))});
      goals += x.goals;
      shaped += x.shaped;
    }
    if (d.lines) {
      static const char* const kLs[] = {"Baroque", "Classical", "Romantic", "jazz", "pop"};
      char b3[200];
      std::snprintf(b3, sizeof b3, "\n  volume lines (%s): %d parts, %d phrases with a goal, %d long notes shaped, the foreground handed on %d times", kLs[ls.style], int(pl.parts.size()), goals, shaped, pl.handovers);
      lineWhy += b3;
      if (d.conducted > 0) {
        std::snprintf(b3, sizeof b3, "\n  an orchestra: the conductor shapes the phrases (%.0f %%: each part's goal at the climax, the accompaniment following the tune%s)%s",
                      100 * d.conducted, !baroque && !arc.empty() ? ", the arc under every line" : "", d.condWhy.c_str());
        lineWhy += b3;
      }
      if (const char* f = std::getenv("PJ_LINE_DUMP")) {
        if (FILE* o = std::fopen(f, "w")) {
          for (const PlannedLine& x : pl.parts) for (const auto& [t, db] : x.db) std::fprintf(o, "%d %.4f %.3f\n", x.ch + 1, double(t) / div, db);
          std::fclose(o);
        }
      }
    }
  }
  for (int i = 0; i < n; ++i) {
    d.cues[i].v[kCueLevel] = std::clamp(levelAt(d.level[nt[i].ch], nt[i].tick) + trillDyn[i], 0.05f, 0.95f);
    d.cues[i].v[kCueLevelEnd] = std::clamp(levelAt(d.level[nt[i].ch], nt[i].tickOff) + trillDyn[i], 0.05f, 0.95f);
  }

  // (the winds' own reading ends here: the time, the mutes and the other parts are the file's)
  if (d.vibOnly) {
    d.mutes.clear();
    d.echoes.clear();
    d.summary = outWhy + "\n  the vibrato planned for every part (only that: the rest is the file's)" + lineWhy;
    return d;
  }
  if (self) {
    d.mutes.clear();
    d.echoes.clear();
    int lines = 0, notes = 0, sighs = 0;
    for (int ch = 0; ch < 16; ++ch) { lines += !spoken[ch].empty(); notes += int(spoken[ch].size()); }
    for (char c : sighFrom) sighs += c;
    static const char* const kStyleS[] = {"unknown", "Baroque", "Classical", "Romantic"};
    char b2[300];
    std::snprintf(b2, sizeof b2, "\n  the winds read their own lines (%s%s): %d notes of %d lines, %d sighs, %d breaths, "
                  "each phrase to %s high point, with the piece's drama",
                  kStyleS[d.style], gStyle >= 0 ? ", -style" : "", notes, lines, sighs, breaths, d.conducted > 0 ? "the conductor's" : "its");
    d.summary = outWhy + b2 + lineWhy;
    if (quickened || dissonant || dance != kNoDance) {
      std::snprintf(b2, sizeof b2, "\n  %d trills played alive, %d dissonances leaned on, %d resolutions eased%s%s",
                    quickened, dissonant, resolved, dance != kNoDance ? ", a " : "", kDanceName[dance]);
      d.summary += b2;
    }
    if (trillKinds[1] + trillKinds[2] + trillKinds[3] + trillKinds[4] > 0) {
      std::snprintf(b2, sizeof b2, "\n  long trills: %d growing into the next note, %d with a late emphasis, %d dying away, %d with an "
                    "emphasis half-way (%d short ones steady)", trillKinds[1], trillKinds[2], trillKinds[3], trillKinds[4], trillKinds[0]);
      d.summary += b2;
    }
    if (takaTrills + leapsUp + repeats + tongueRuns > 0) {
      std::snprintf(b2, sizeof b2, "\n  flutes: %d leaps up eased into, %d trills tongued ta-ka, %d fast runs double- or triple-tongued, %d accompanying repeated-note starts shaped", leapsUp, takaTrills, tongueRuns, repeats);
      d.summary += b2;
    }
    if (lineParts > 0) {
      std::snprintf(b2, sizeof b2, "\n  their key velocities read as lines and accents (%d parts): %d notes growing or fading "
                    "through to the next, %d accents", lineParts, lineGlides, lineAccents);
      d.summary += b2;
    }
    return d;
  }

  // --- The time: fermatas (a long chord everyone begins together, then a general rest), the
  // breath before the piece's climax, the final ritardando and the last chord held.
  struct Stretch { double from, to, factor; };  // in quarters
  std::vector<Stretch> st;
  const double endBeat = double(lastOff) / div, lastBeat = double(lastOn) / div;
  // (a file whose beats were found from its notes (in.ownTime): its time is its performance's, none of this)
  if (!in.ownTime) {
    size_t i = 0;
    while (i < nt.size()) {
      size_t j = i;
      std::set<int> chs;
      long minOff = 1L << 60, maxOffC = 0;
      while (j < nt.size() && nt[j].tick == nt[i].tick) {
        chs.insert(nt[j].ch);
        minOff = std::min(minOff, nt[j].tickOff);
        maxOffC = std::max(maxOffC, nt[j].tickOff);
        ++j;
      }
      const long T = nt[i].tick;
      const bool together = int(chs.size()) >= std::max(1, (channels + 1) / 2) && (channels > 1 || j - i >= 2);
      if (together && T != lastOn && minOff - T >= 2 * div && minOff - T >= 2 * modeIoi && j < nt.size() &&
          nt[j].tick >= maxOffC + div / 2) {
        // (nothing else may sound through it)
        bool alone = true;
        for (size_t q = 0; q < i && alone; ++q) alone = nt[q].tickOff <= T + div / 8;
        if (alone) {
          const double b0 = double(T) / div, b1 = double(maxOffC) / div, b2 = double(nt[j].tick) / div;
          const double hold = 1 + (kHold * (baroque ? 0.94 : romantic ? 1.2 : 1.0) - 1) * kRit;
          st.push_back({b0 - 2, b0, 1 + 0.08 * kRit});
          st.push_back({b0, b1, hold});
          const double restSecs = (b2 - b1) * lenAt(in.tempo, b1);
          st.push_back({b1, b2, 1 + 0.35 * kRit / std::max(0.1, restSecs)});
          d.fermatas.push_back({T, hold});
        }
      }
      i = j;
    }
  }
  const std::vector<Stretch> fermataSt = st;
  if (top >= 0 && climax[top] >= 0 && !in.ownTime) {
    const double cb = double(nt[climax[top]].tick) / div;
    if (cb > 1 && cb < lastBeat - 1) st.push_back({cb - 0.5, cb, 1 + 0.08 * kRit});
  }
  const double barBeats = double(bar) / div;
  const double ritLen = std::max(2.0, std::min(lastBeat, bars >= 16 ? 2 * barBeats : barBeats));
  const double ritDepth = in.ownTime ? 0.0 : (baroque ? 0.14 : 0.22) * kRit;
  // A phrase's own time, given back (Phrasing.md 2.3; PJ_RUBATO, 1): a little forward into its crest (the
  // melody's highest note: -1.5 % Classical, -2.5 % Romantic, -0.8 % Baroque over up to two quarters before
  // it), a linger on the crest (+4, +6, +2 % over its note, half a quarter to a quarter: an agogic weight),
  // and the difference paid back over the rest of the phrase (at most 4 % quicker; less linger where the
  // rest is short), so the phrase ends on its written time and the beat after it is on time. Not under a
  // drummer (the groove is the time: Microtiming.md), not where the file has a tempo map of its own, not a
  // phrase with a fermata or the final ritardando in it. The piece's climax breath stays on top, not paid.
  int rubatos = 0;
  if (static const double kRubato = knob("PJ_RUBATO", 1.0); kRubato > 0 && in.drums.empty() && in.tempo.size() <= 1) {
    const double push = kRubato * (baroque ? 0.008 : romantic ? 0.025 : 0.015);
    const double lean = kRubato * (baroque ? 0.02 : romantic ? 0.06 : 0.04);
    for (int p = 0; p < np; ++p) {
      if (climax[p] < 0) continue;
      const double s = double(d.phrases[p].first) / div, e = double(d.phrases[p].second) / div;
      const double cb = double(nt[climax[p]].tick) / div;
      const double lc = std::clamp(double(nt[climax[p]].tickOff - nt[climax[p]].tick) / div, 0.5, 1.0);
      const double lf = std::min(2.0, cb - s), pay = e - (cb + lc);
      if (pay < 1 || e > lastBeat - ritLen) continue;
      bool clear = true;
      for (const Stretch& f : fermataSt) clear &= f.to <= s || f.from >= e;
      if (!clear) continue;
      double g = lean, x = (g * lc - push * lf) / pay;
      if (x > 0.04) { g = (0.04 * pay + push * lf) / lc; x = 0.04; }
      if (g <= 0 || x <= 0) continue;
      if (lf > 0) st.push_back({cb - lf, cb, 1 - push});
      st.push_back({cb, cb + lc, 1 + g});
      st.push_back({cb + lc, e, 1 - x});
      ++rubatos;
    }
  }
  std::vector<double> edge = {0.0, endBeat + 8};
  for (const DirTempo& x : in.tempo) edge.push_back(x.beat);
  for (const Stretch& s : st) { edge.push_back(std::max(0.0, s.from)); edge.push_back(s.to); }
  for (double b = lastBeat - ritLen; b < lastBeat; b += 0.5) edge.push_back(std::max(0.0, b));
  edge.push_back(lastBeat);
  std::sort(edge.begin(), edge.end());
  double t = 0;
  for (size_t i = 0; i + 1 < edge.size(); ++i) {
    const double b0 = edge[i], b1 = edge[i + 1];
    if (b1 - b0 < 1e-9) continue;
    const double mid = 0.5 * (b0 + b1);
    double f = 1;
    for (const Stretch& s : st)
      if (mid >= s.from && mid < s.to) f *= s.factor;
    if (mid >= lastBeat - ritLen && mid < lastBeat) {
      const double u = (mid - (lastBeat - ritLen)) / ritLen;
      f *= 1 + ritDepth * u * u;
    } else if (mid >= lastBeat && !in.ownTime) {
      f *= 1 + (0.3 + ritDepth) * std::min(1.0, kRit);
    }
    const double len = lenAt(in.tempo, b0) * f;
    if (d.tempo.empty() || std::fabs(d.tempo.back().len - len) > 1e-12) d.tempo.push_back({t, b0, len});
    t += (b1 - b0) * len;
  }
  if (in.ownTime) d.tempo = in.tempo;  // (exactly its own: its map may begin before 0 s, a pickup's bar)

  // --- What it decided.
  static const char* const kStyle[] = {"unknown", "Baroque", "Classical", "Romantic"};
  // (A string of any length: a long piece with every line below to say needs more than 800 bytes.)
  std::string sum = strf("director: %s%s, %s; %.0f bars of %g quarters; %d phrases%s; melody on channel %d%s\n",
                         kStyle[d.style], gStyle >= 0 ? " (-style)" : "", baroque ? "terraced dynamics" : "hairpins to each phrase's climax", bars, barBeats, np,
                         echoes ? (", " + std::to_string(echoes) + " echoes").c_str() : "", melody + 1,
                         bass >= 0 ? (", bass on " + std::to_string(bass + 1)).c_str() : "");
  if (rolled || hpsiHeld)
    sum += strf("  harpsichord: %d chords rolled (%d broadly, as pillars), %d broken-chord tones held on\n",
                        rolled, broad, hpsiHeld);
  if (agogics)
    sum += strf("  harpsichord: %d notes that matter come late (agogic accents), %.0f ms on average\n", agogics, agogicMs / agogics);
  if (quickened || unequal)
    sum += strf("  %d trills played alive (slower to quicker), %d eighth pairs unequal (notes inegales)\n",
                        quickened, unequal);
  if (trillKinds[1] + trillKinds[2] + trillKinds[3] + trillKinds[4] > 0)
    sum += strf("  long trills: %d growing into the next note, %d with a late emphasis, %d dying away, "
                        "%d with an emphasis half-way (%d short ones steady)\n",
                        trillKinds[1], trillKinds[2], trillKinds[3], trillKinds[4], trillKinds[0]);
  if (compound || dance != kNoDance || dissonant)
    sum += strf("  %s%s%s%s; %d dissonances leaned on, %d resolutions eased\n",
                        compound ? "compound metre" : "simple metre", dance != kNoDance ? ", a " : "", kDanceName[dance],
                        dance != kNoDance ? "'s weights" : "", dissonant, resolved);
  if (top >= 0 && climax[top] >= 0)
    sum += strf("  climax bar %ld; ", nt[climax[top]].tick / bar + 1);
  else
    sum += strf("  ");
  {
    const size_t kNamed = 12;  // the first ones by their bars, the rest counted
    size_t i = 0;
    for (auto& [tk, hold] : d.fermatas)
      if (i++ < kNamed) sum += strf("fermata bar %ld (x%.2f); ", tk / bar + 1, hold);
    if (i > kNamed) sum += strf("%zu more fermatas; ", i - kNamed);
  }
  if (keyLegatos) sum += strf("%d piano keys held a moment into the next (finger legato); ", keyLegatos);
  if (runs) sum += strf("%d runs leaning onward over the bar line into the notes they reach; ", runs);
  if (rubatos) sum += strf("%d phrases pressing into their crests and leaning on them, the time given back; ", rubatos);
  if (in.ownTime) sum += "the time the file's own (its beats found from its notes)\n";
  else sum += strf("final rit. over %g quarters (-%.0f %%), the last chord held\n", ritLen, 100 * ritDepth / (1 + ritDepth));
  if (mutedN) sum += strf("  mutes on in %d of the %d phrases\n", mutedN, np);
  {
    int lines = 0, notes = 0, sighs = 0;
    for (int ch = 0; ch < 16; ++ch) { lines += !spoken[ch].empty(); notes += int(spoken[ch].size()); }
    for (char c : sighFrom) sighs += c;
    if (notes)
      sum += strf("  winds speak: %d notes of %d lines, good and bad notes, %d sighs, %d breaths\n",
                          notes, lines, sighs, breaths);
    if (takaTrills + leapsUp + repeats + tongueRuns > 0)
      sum += strf("  flutes: %d leaps up eased into, %d trills tongued ta-ka, %d fast runs double- or triple-tongued, %d accompanying repeated-note starts shaped\n", leapsUp, takaTrills, tongueRuns, repeats);
  }
  if (repeated) sum += strf("  %d repeats (a bar or more said again at once): keyed long / mid / short in turn\n", repeated);
  sum += strf("  vibrato: %s; articulation: %s  (%s)",
                baroque ? "an ornament, long notes only" : romantic ? "always, widest at the climaxes" : "light, on the longer notes",
                baroque ? "detached, leaps and before strong beats more" : "legato, a breath at each phrase end", why);
  // The bowing (src/bowing.h; PJ_BOWING, 1): a bowed part whose joins are planned has its strokes' ways planned too,
  // the down-bow on the strong beats, the up-bow into a growth.
  static const bool kBowing = knob("PJ_BOWING", 1) > 0;
  BowingStats bowSt;
  int bowParts = 0;
  for (int ch = 0; kBowing && ch < 16; ++ch) {
    if (!joinsPlanned[ch] || !in.joins[ch] || in.wind[ch]) continue;
    std::vector<int> ln;
    for (int i = 0; i < n; ++i)
      if (nt[i].ch == ch && (ln.empty() || nt[ln.back()].tick != nt[i].tick)) ln.push_back(i);
    if (ln.size() < 4) continue;
    const long beatLen = compound ? 3 * div / 2 : div;
    auto sec = [&](long ticks, int i) { return double(ticks) / div * lenAt(in.tempo, double(nt[i].tick) / div); };
    std::vector<BowStroke> strokes;
    std::vector<size_t> first;  // (each stroke's first note, in ln)
    for (size_t k = 0; k < ln.size(); ++k) {
      const int i = ln[k];
      if (k > 0 && std::lround(d.cues[i].v[kCueJoin]) == kJoinSlur) continue;
      BowStroke b;
      const DirNote& x = nt[i];
      b.weight = weight(x.tick % beatLen < div / 16 ? x.tick - x.tick % beatLen : x.tick);
      b.gap = k == 0 ? 1.0 : sec(x.tick - nt[ln[k - 1]].tickOff, i);
      strokes.push_back(b);
      first.push_back(k);
    }
    for (size_t s = 0; s < strokes.size(); ++s) {
      const size_t a = first[s], e = s + 1 < first.size() ? first[s + 1] - 1 : ln.size() - 1;
      strokes[s].grow = d.cues[ln[e]].v[kCueLevelEnd] - d.cues[ln[a]].v[kCueLevel];
      strokes[s].taper = d.cues[ln[e]].v[kCuePhraseEnd] > 0.5f;
    }
    const std::vector<int> way = planBowing(strokes, &bowSt);
    ++bowParts;
    if (std::getenv("PJ_BOWING_LOG"))
      for (size_t s = 0; s < strokes.size(); ++s)
        std::fprintf(stderr, "  (bow ch %d beat %6.2f key %3d: %s, weight %.2f, gap %.2f s, grow %+.3f%s)\n", ch + 1,
                     double(nt[ln[first[s]]].tick) / div, nt[ln[first[s]]].key, way[s] > 0 ? "down" : "up  ", strokes[s].weight,
                     strokes[s].gap, strokes[s].grow, strokes[s].taper ? ", taper" : "");
    for (size_t s = 0; s < strokes.size(); ++s) {
      const size_t a = first[s], e = s + 1 < first.size() ? first[s + 1] : ln.size();
      long end = 0;  // (the stroke's end: its last note's)
      for (size_t k = a; k < e; ++k) end = std::max(end, nt[ln[k]].tickOff);
      for (size_t k = a; k < e; ++k)
        for (int i = ln[k]; i < n && nt[i].tick == nt[ln[k]].tick; ++i)
          if (nt[i].ch == ch) {
            d.cues[i].v[kCueBow] = float(way[s]);
            d.cues[i].v[kCueBowLeft] = float(std::max(1.0, double(end - nt[i].tick) / std::max(1L, nt[i].tickOff - nt[i].tick)));
          }
    }
  }
  if (bowParts)
    sum += strf("  the bowing (%d part%s): %d strokes, %d down-bows, %d retakes, %d downbeats taken up-bow\n", bowParts, bowParts == 1 ? "" : "s",
                bowSt.strokes, bowSt.down, bowSt.retakes, bowSt.againstBeat);
  d.summary = sum + lineWhy;
  return d;
}

BassVoices bassVoices(std::vector<BassNote> notes) {
  BassVoices v;
  for (BassNote& n : notes)
    if (n.off > 1e8) n.off = n.on + 0.2;  // (never released)
  std::sort(notes.begin(), notes.end(), [](const BassNote& a, const BassNote& b) { return a.on != b.on ? a.on < b.on : a.key < b.key; });
  std::vector<char> chord(notes.size(), 0);
  size_t held = 0;
  for (size_t i = 0; i < notes.size(); ++i) {
    const BassNote& a = notes[i];
    bool joined = false;
    for (size_t j = i + 1; j < notes.size() && (notes[j].on < a.off || notes[j].on - a.on < 0.03); ++j) {
      const BassNote& b = notes[j];
      if (b.key == a.key) continue;
      if (b.on - a.on < 0.03) chord[i] = chord[j] = 1;
      else if (std::min(a.off, b.off) - b.on > std::max(0.12, 0.5 * std::min(b.off - b.on, a.off - a.on))) joined = true;
    }
    held += joined;
  }
  const double n = std::max<size_t>(notes.size(), 1);
  v.chords = std::count(chord.begin(), chord.end(), 1) / n;
  v.held = held / n;
  const double force = knob("PJ_BASS_MONO", -1);
  v.mono = force >= 0 ? force > 0 : gMode >= 0 && v.chords <= 0.02 && v.held <= 0.02;
  char buf[160];
  std::snprintf(buf, sizeof buf, "%s (chords %.1f %%, held together %.1f %%)", v.mono ? "one line, monophonic" : "polyphonic", 100 * v.chords, 100 * v.held);
  v.why = buf;
  return v;
}

BassLine bassLine(std::vector<BassNote> notes) {
  BassLine l;
  std::sort(notes.begin(), notes.end(), [](const BassNote& a, const BassNote& b) { return a.on != b.on ? a.on < b.on : a.key < b.key; });
  std::vector<std::pair<double, int>> line;  // (of what is struck together the lowest)
  size_t low = 0;
  // (The clean voices' lowest key: 20 since 2026-12-04, as the full ones; PJ_SYNTHBASS_CLEANLOW=0: 28, as before.)
  static const int kCleanLo = knob("PJ_SYNTHBASS_CLEANLOW", 1) > 0 ? 20 : 28;
  for (const BassNote& n : notes) {
    low += n.key < kCleanLo;
    if (!line.empty() && n.on - line.back().first < 0.03) line.back().second = std::min(line.back().second, n.key);
    else line.push_back({n.on, n.key});
  }
  if (line.size() >= 24) {
    constexpr size_t kWin = 8;
    double time = 0, names = 0;
    size_t moved = 0;
    for (size_t i = 1; i < line.size(); ++i) {
      moved += (line[i].second - line[i - 1].second) % 12 != 0;
      time += std::min(2.0, line[i].first - line[i - 1].first);  // (a rest is not a slow line)
    }
    for (size_t i = 0; i + kWin <= line.size(); ++i) {
      bool in[12] = {};
      for (size_t j = i; j < i + kWin; ++j) in[line[j].second % 12] = true;
      names += std::count(in, in + 12, true);
    }
    l.moving = double(moved) / (line.size() - 1);
    l.names = names / (line.size() - kWin + 1);
    l.changes = moved / std::max(time, 1e-3);
    l.low = double(low) / notes.size();
  }
  static const double kScore = knob("PJ_BASS_CLEAN_AT", 3.5), kRate = knob("PJ_BASS_CLEAN_RATE", 1.2), force = knob("PJ_BASS_CLEAN", -1);
  // (Below the clean ones' lowest key a note would jump up an octave inside a phrase.)
  const bool busy = l.moving * l.names >= kScore && l.changes >= kRate, deep = l.low > 0.02;
  l.clean = force >= 0 ? force > 0 : gMode >= 0 && busy && !deep;
  char buf[200];
  std::snprintf(buf, sizeof buf, "%s (%.0f %% of the notes move, %.1f names in 8 notes, %.1f changes a second%s)",
                l.clean ? "a busy line, the clean voice" : busy && deep ? "a busy line, but too low for the clean voice" : "the full voice",
                100 * l.moving, l.names, l.changes, deep ? ", low notes" : "");
  l.why = buf;
  return l;
}


// The director hears a recording of the piece (a cheat, to learn from: PJ_HEARD=FILE, written by
// tools/hearrec.py from the recording and the file the notes came from). Each line: channel,
// tick, key, the note's level at its start, middle and end (dB on the line's scale, 0: as
// written), its vibrato's depth and rate (x the director's own), and optionally how it joins the
// next note of its part (1 bound, 0 detached: 85 % of its length, -1 the director's own). The
// notes found there take those instead of the director's own reading: their level, the line
// through them, their vibrato, their joins. The rest stays the director's.
static void hearRecording(const DirInput& in, Direction& d) {
  const char* f = std::getenv("PJ_HEARD");
  if (!f || !*f) return;
  FILE* h = std::fopen(f, "r");
  if (!h) return;
  struct Heard { float a, m, e, vd, vr, join; };
  std::map<std::tuple<int, long, int>, Heard> heard;
  int ch, key;
  long tick;
  Heard x;
  char line[256];
  while (std::fgets(line, sizeof line, h)) {
    x.join = -1;
    if (std::sscanf(line, "%d %ld %d %f %f %f %f %f %f", &ch, &tick, &key, &x.a, &x.m, &x.e, &x.vd, &x.vr, &x.join) >= 8)
      heard[{ch, tick, key}] = x;
  }
  std::fclose(h);
  const std::vector<DirNote>& nt = in.notes;
  int found = 0;
  std::vector<std::pair<long, float>> level[16];
  auto lv = [](float db) { return std::clamp(0.5f + db / 20, 0.05f, 0.95f); };
  for (size_t i = 0; i < nt.size() && i < d.cues.size(); ++i) {
    const DirNote& q = nt[i];
    auto it = heard.end();
    for (long dt : {0L, -1L, 1L, -2L, 2L})
      if ((it = heard.find({q.ch, q.tick + dt, q.key})) != heard.end()) break;
    if (it == heard.end()) continue;
    const Heard& y = it->second;
    Cue& c = d.cues[i];
    c.v[kCueLevel] = lv(y.a);
    c.v[kCueLevelEnd] = lv(y.e);
    c.v[kCueSwell] = 0;  // (the line carries it)
    c.v[kCueVibDepth] *= y.vd;
    c.v[kCueVibRate] *= y.vr;
    if (y.join >= 0) {
      c.v[kCueLegato] = y.join > 0.5f ? 1.0f : 0.0f;
      c.v[kCueLength] = y.join > 0.5f ? 1.0f : 0.85f;
      if (y.join < 0.5f) {
        d.heardLen.resize(nt.size(), 0.0f);
        d.heardLen[i] = 0.85f;
      }
    }
    const long mid = (q.tick + q.tickOff) / 2;
    level[q.ch].push_back({q.tick, lv(y.a)});
    level[q.ch].push_back({mid, lv(y.m)});
    level[q.ch].push_back({std::max(mid + 1, q.tickOff - 1), lv(y.e)});
    ++found;
  }
  for (int k = 0; k < 16; ++k)
    if (!level[k].empty()) {
      std::stable_sort(level[k].begin(), level[k].end(), [](const auto& a, const auto& b) { return a.first < b.first; });
      d.level[k] = level[k];
    }
  char b[160];
  std::snprintf(b, sizeof b, "\n  heard from a recording (PJ_HEARD): %d of %zu notes' levels and vibrato", found, nt.size());
  d.summary += b;
}

Direction direct(const DirInput& in) {
  Direction d = directOwn(in);
  hearRecording(in, d);
  return d;
}


// ---------------------------------------------------------------- a solo bowed part: one, a few, a section

namespace {

// The track's name read (lower case, in words): +1 one player's ("solo", "fiddle"), -1 a section's
// (a plural, "strings", "section", "tutti", "divisi", the Italian plurals), 0 neither; `word`: the word.
// numbered: an orchestral desk numbering ("Violin I", "Vln 2", "1st violins"), a string quartet's too.
int nameSays(const std::string& name, std::string* word, bool* numbered) {
  std::vector<std::string> w;
  std::string cur;
  for (char c : name + " ") {
    if (std::isalnum(static_cast<unsigned char>(c))) cur += char(std::tolower(static_cast<unsigned char>(c)));
    else if (!cur.empty()) { w.push_back(cur); cur.clear(); }
  }
  static const std::set<std::string> kOne = {"solo", "soloist", "fiddle", "fiddler"};
  static const std::set<std::string> kMany = {"violins", "violas", "cellos", "celli", "violoncelli", "basses", "contrabasses",
                                              "contrabassi", "doublebasses", "vlns", "vlas", "vcs", "vns", "strings", "string",
                                              "section", "tutti", "divisi", "div", "archi", "violini", "viole", "ensemble"};
  static const std::set<std::string> kInst = {"violin", "vln", "vn", "vl", "violino", "viola", "vla", "va", "cello", "vc",
                                              "violoncello", "bass", "contrabass", "cb", "fiddle"};
  *numbered = false;
  int says = 0;
  for (size_t i = 0; i < w.size(); ++i) {
    if (kOne.count(w[i]) && says == 0) { says = 1; *word = w[i]; }
    if (kMany.count(w[i])) { says = -1; *word = w[i]; }
    if (w[i] == "1st" || w[i] == "2nd" || w[i] == "first" || w[i] == "second") *numbered = true;
    if (kInst.count(w[i]) && i + 1 < w.size() && (w[i + 1] == "i" || w[i + 1] == "ii" || w[i + 1] == "1" || w[i + 1] == "2"))
      *numbered = true;
    // ("vln1", "vn2", "violin1")
    for (const char* stem : {"violin", "vln", "vn", "vl"})
      if (w[i].size() == std::strlen(stem) + 1 && w[i].compare(0, std::strlen(stem), stem) == 0 && (w[i].back() == '1' || w[i].back() == '2'))
        *numbered = true;
  }
  return says;
}

const char* plural(const char* inst) {
  const std::string n = inst;
  return n == "viola" ? "violas" : n == "cello" ? "cellos" : n == "contrabass" ? "double basses" : n == "fiddle" ? "fiddles" : "violins";
}

}  // namespace

BowedChoice bowedVoices(const std::vector<BowedNote>& in, const BowedSetup& s) {
  BowedChoice c;
  const StopHand hand = stopHand(s.inst);
  std::vector<BowedNote> notes = in;
  for (BowedNote& n : notes)
    if (n.off > 1e8 || n.off <= n.on) n.off = n.on + 0.3;
  std::sort(notes.begin(), notes.end(), [](const BowedNote& a, const BowedNote& b) { return a.on != b.on ? a.on < b.on : a.key < b.key; });
  const size_t N = notes.size();
  // The onsets (notes within 30 ms one), and what sounds with each: the notes struck, and those held
  // from before as voices of their own (on for longer than a slur's overlap: 0.12 s and half the
  // shorter note: bassVoices' measure).
  size_t groups = 0, two = 0, three = 0, stopped = 0, lined = 0, linedStopped = 0, unison = 0;
  std::vector<int> together;
  std::vector<double> chordLen;
  double phrased = 0;
  size_t steps = 0;
  for (size_t i = 0; i < N;) {
    size_t j = i;
    double end = notes[i].on;
    std::vector<int> keys;
    while (j < N && notes[j].on - notes[i].on < 0.03) {
      if (std::find(keys.begin(), keys.end(), notes[j].key) != keys.end()) ++unison;
      else keys.push_back(notes[j].key);
      end = std::max(end, notes[j].off);
      ++j;
    }
    const double t = notes[i].on, dur = end - t;
    const size_t struck = keys.size();
    std::vector<int> held;
    for (size_t k = 0; k < i; ++k) {
      const BowedNote& h = notes[k];
      if (h.on >= t - 0.03 || h.off <= t + 0.03) continue;
      if (std::min(h.off, end) - t <= std::max(0.12, 0.5 * std::min(h.off - h.on, dur))) continue;
      if (std::find(keys.begin(), keys.end(), h.key) != keys.end()) { ++unison; continue; }
      if (std::find(held.begin(), held.end(), h.key) == held.end()) held.push_back(h.key);
    }
    const int m = int(struck + held.size());
    ++groups;
    if (j < N && notes[j].on - t < 2) { phrased += notes[j].on - t; ++steps; }
    c.most = std::max(c.most, m);
    if (m >= 2) {
      ++two;
      together.push_back(m);
      three += m >= 3;
      std::vector<int> all = keys;
      all.insert(all.end(), held.begin(), held.end());
      int st[4];
      // (one hand stops it: two notes, or a chord struck together on neighbouring strings (it is
      // broken as players break it); three voices held over one another: no bow holds them)
      const bool ok = int(all.size()) <= 4 && (held.empty() || m == 2) && fingerChord(hand, all.data(), int(all.size()), st);
      stopped += ok;
      if (!held.empty()) { ++lined; linedStopped += ok; }
      if (struck >= 3) chordLen.push_back(dur);
    }
    i = j;
  }
  c.chords = two > 0 || unison > 0;
  c.together = groups ? double(two) / groups : 0;
  c.three = groups ? double(three) / groups : 0;
  c.stoppable = two ? double(stopped) / two : 1;
  c.lines = groups ? double(lined) / groups : 0;
  c.unisons = N ? double(unison) / N : 0;
  c.held = median(chordLen);
  std::sort(together.begin(), together.end());
  const int n95 = together.empty() ? 1 : together[size_t(0.95 * (together.size() - 1))];
  const double rate = phrased > 0 ? steps / phrased : 0;
  // What else says how it is meant: the name, the style, the company.
  std::string word;
  bool numbered = false;
  const int named = nameSays(s.name, &word, &numbered);
  const bool fiddle = std::strcmp(s.inst, "fiddle") == 0;
  const bool quartet = s.bowedParts >= 2 && s.bowedParts <= 5 && s.otherParts == 0;
  const bool soloish = named > 0 || fiddle || s.folk || s.jazz || quartet || (s.ensemblePart && named >= 0);
  const bool sectionish = named < 0 || (s.orchestral && !soloish && (numbered || s.bowedParts >= 3));
  const int few = std::clamp(n95, 2, 4);
  std::string why;
  auto pick = [&](BowedChoice::Kind k, int players, const std::string& w) { c.kind = k; c.players = players; why = w; };
  // A solo piece (the owner, 2026-12-05: "if it is a solo violin piece, then likely double stops
  // should be chosen"): the one bowed part, alone or over a keyboard or guitar (at most two other
  // parts), no string ensemble, no orchestra. Its soloist plays its chords and its voices with one
  // bow, as double stops, unless no hand stops most of them (PJ_SOLO_DOUBLESTOPS=0: as before).
  static const bool kSoloStops = knob("PJ_SOLO_DOUBLESTOPS", 1) > 0;
  const bool soloPiece = kSoloStops && s.bowedParts == 1 && !s.ensemblePart && !s.orchestral && s.otherParts <= 2;
  if (!c.chords) pick(BowedChoice::kOne, 1, "one line");
  else if (c.most >= 5) pick(BowedChoice::kSection, 0, strf("%d notes at once: no hand, no desk of players", c.most));
  else if (c.three >= 0.15 && c.held >= 0.8)
    pick(soloish ? BowedChoice::kFew : BowedChoice::kSection, soloish ? few : 0,
         strf("chords of three or four held (%.0f %% of the onsets, %.1f s): a pad", 100 * c.three, c.held));
  // (the solo piece after the held chords, which no one bow holds, and before the voices: a solo
  // violinist's fugue is two or three lines on one instrument, unless one hand cannot stop them)
  else if (soloPiece && c.stoppable >= 0.5 && !(c.lines >= 0.05 && lined && double(linedStopped) / lined < 0.8))
    pick(BowedChoice::kOne, 1, strf("its chords as double stops: a solo piece (%.0f %% stopped)", 100 * c.stoppable));
  else if (c.unisons >= 0.02) pick(BowedChoice::kFew, few, strf("unisons (%.0f %% of the notes): two players on one note", 100 * c.unisons));
  else if (c.lines >= 0.05 && lined && double(linedStopped) / lined < 0.8)
    pick(BowedChoice::kFew, few, strf("lines moving on their own (%.0f %% of the onsets), one hand cannot hold them", 100 * c.lines));
  else if (c.lines >= (named > 0 || fiddle ? 0.3 : 0.15))
    // (a soloist's second voice is now and then, a drone, a held note under a turn; lines that go
    // their own ways through a sixth of the part or more are a divided part: divisi, desks)
    pick(BowedChoice::kFew, few, strf("two lines moving on their own through %.0f %% of the onsets: divisi", 100 * c.lines));
  else if (c.stoppable < 0.75)
    pick(sectionish && c.three >= 0.1 ? BowedChoice::kSection : BowedChoice::kFew, sectionish && c.three >= 0.1 ? 0 : few,
         strf("chords no hand stops (%.0f %% stopped)", 100 * c.stoppable));
  else if (sectionish && !soloish && c.together >= 0.05)
    pick(s.orchestral && c.three >= 0.1 ? BowedChoice::kSection : BowedChoice::kFew, s.orchestral && c.three >= 0.1 ? 0 : few,
         named < 0 ? strf("a section's part by its name (\"%s\")", word.c_str()) : std::string("an orchestra's part, chords in it"));
  else pick(BowedChoice::kOne, 1, "its chords as double stops, broken as players break them");
  // (forced: PJ_SOLO_STRINGS)
  const char* force = std::getenv("PJ_SOLO_STRINGS");
  const std::string f = force ? force : "auto";
  bool forced = true;
  if (f == "one") c.kind = BowedChoice::kOne, c.players = 1, why = "PJ_SOLO_STRINGS=one";
  else if (f == "few") c.kind = BowedChoice::kFew, c.players = few, why = "PJ_SOLO_STRINGS=few";
  else if (f == "section") c.kind = BowedChoice::kSection, c.players = 0, why = "PJ_SOLO_STRINGS=section";
  else if (f == "old") c.kind = BowedChoice::kOne, c.players = 1, c.chords = false, why = "PJ_SOLO_STRINGS=old: one, every key as before";
  else if (gMode < 0) c.kind = BowedChoice::kOne, c.players = 1, c.chords = false, why = "the director off: one, every key as before";
  else forced = false;
  (void)forced;
  const std::string head = c.kind == BowedChoice::kOne ? std::string("one ") + s.inst
                         : c.kind == BowedChoice::kFew ? strf("%d %s, dividing the part", c.players, plural(s.inst))
                                                       : strf("a section of %s", plural(s.inst));
  std::string facts = c.chords ? strf("together %.1f %% of the onsets, three or more %.1f %%, at most %d; one hand stops %.0f %%; lines %.1f %%; unisons %.1f %%",
                                      100 * c.together, 100 * c.three, c.most, 100 * c.stoppable, 100 * c.lines, 100 * c.unisons)
                               : std::string("no notes together");
  facts += strf("; %.1f notes a second", rate);
  if (!s.name.empty()) facts += strf("; named \"%s\"", s.name.c_str());
  std::string style = s.folk ? "a string band" : s.jazz ? "jazz" : s.pop ? "pop" : s.orchestral ? "an orchestra's" : quartet ? "a string ensemble's" : "";
  if (s.ensemblePart) style += std::string(style.empty() ? "" : ", ") + "a string section playing too";
  if (!style.empty()) facts += "; " + style;
  c.why = head + ": " + why + " (" + facts + ")";
  return c;
}

BowedPlan planBowedChords(const std::vector<BowedNote>& in, const char* inst, uint64_t seed) {
  BowedPlan p;
  const StopHand hand = stopHand(inst);
  const int N = int(in.size());
  p.edit.resize(N);
  for (int i = 0; i < N; ++i) p.edit[i] = {in[i].key, in[i].on, in[i].off > 1e8 || in[i].off <= in[i].on ? in[i].on + 0.3 : in[i].off};
  std::vector<int> ord(N);
  for (int i = 0; i < N; ++i) ord[i] = i;
  std::sort(ord.begin(), ord.end(), [&](int a, int b) { return in[a].on != in[b].on ? in[a].on < in[b].on : in[a].key < in[b].key; });
  Rng rng(seed);
  static const double kLowFf = knob("PJ_CHORD_LOW_FF", 0.07), kLowMf = knob("PJ_CHORD_LOW", 0.09), kLowP = knob("PJ_CHORD_LOW_P", 0.12),
                      kRoll = knob("PJ_CHORD_ROLL", 0.05), kOver = 0.012;
  auto fits = [&](const std::vector<int>& k, int* st) {
    return int(k.size()) <= 4 && fingerChord(hand, k.data(), int(k.size()), st);
  };
  for (int gi = 0; gi < N;) {
    int gj = gi;
    const double t0 = in[ord[gi]].on;
    while (gj < N && in[ord[gj]].on - t0 < 0.03) ++gj;
    // The notes struck (one key once: a second one on it is no instrument's), and the voices held.
    std::vector<int> g;
    for (int q = gi; q < gj; ++q) {
      const int i = ord[q];
      bool dup = false;
      for (int x : g) dup |= p.edit[x].key == p.edit[i].key;
      if (dup || p.edit[i].key < 0) {
        if (dup) { p.edit[i].key = -1; ++p.dropped; }
        continue;
      }
      g.push_back(i);
    }
    double end = t0;
    for (int i : g) end = std::max(end, p.edit[i].off);
    const double dur = end - t0;
    std::vector<int> held, overlap;
    for (int q = 0; q < gi; ++q) {
      const int k = ord[q];
      if (p.edit[k].key < 0 || p.edit[k].on >= t0 - 0.03 || p.edit[k].off <= t0) continue;
      const double len = p.edit[k].off - p.edit[k].on;
      if (std::min(p.edit[k].off, end) - t0 > std::max(0.12, 0.5 * std::min(len, dur))) held.push_back(k);
      else overlap.push_back(k);
    }
    gi = gj;
    if (g.size() == 1) {
      // Another voice against a held note: under the bow with it, if one hand stops both.
      if (held.size() == 1 && p.edit[g[0]].key <= hand.top && p.edit[held[0]].key <= hand.top) {
        int k[2] = {p.edit[held[0]].key, p.edit[g[0]].key}, st[2];
        if (fingerChord(hand, k, 2, st)) { p.edit[g[0]].join = true; ++p.joined; }
      }
      continue;
    }
    if (g.empty()) continue;
    // A chord: a fresh stroke. What sounds on from before is let go (a voice held: counted).
    for (int k : overlap) p.edit[k].off = std::min(p.edit[k].off, t0 - 0.001);
    for (int k : held) { p.edit[k].off = std::min(p.edit[k].off, t0 - 0.001); ++p.letGo; }
    std::sort(g.begin(), g.end(), [&](int a, int b) { return p.edit[a].key < p.edit[b].key; });
    // More than four: the inner notes whose name another note has go first, then the inner ones.
    auto dropInner = [&]() {
      int best = -1;
      for (size_t a = 1; a + 1 < g.size(); ++a) {
        bool doubled = false;
        for (size_t b = 0; b < g.size(); ++b) doubled |= b != a && p.edit[g[b]].key % 12 == p.edit[g[a]].key % 12;
        if (doubled) { best = int(a); break; }
      }
      if (best < 0) best = int(g.size()) / 2;
      p.edit[g[best]].key = -1;
      ++p.dropped;
      g.erase(g.begin() + best);
    };
    while (g.size() > 4) dropInner();
    auto keysOf = [&]() {
      std::vector<int> k;
      for (int i : g) k.push_back(p.edit[i].key);
      return k;
    };
    int st[4];
    bool ok = fits(keysOf(), st);
    // Not stopped together: a note moved by an octave (the top one, the tune, last), else one left out.
    while (!ok && g.size() >= 2) {
      for (size_t a = 0; a < g.size() && !ok; ++a) {
        const size_t i = a;  // (the lowest first, the top last)
        for (int d : {12, -12}) {
          const int to = p.edit[g[i]].key + d;
          if (to < hand.open[0] || to > hand.top) continue;
          bool clash = false;
          for (int x : g) clash |= p.edit[x].key == to;
          if (clash) continue;
          std::vector<int> k = keysOf();
          k[i] = to;
          if (fits(k, st)) {
            p.edit[g[i]].key = to;
            ++p.moved;
            ok = true;
            break;
          }
        }
      }
      if (ok) break;
      if (g.size() > 2) dropInner();
      else {
        p.edit[g[0]].key = -1;
        ++p.dropped;
        g.erase(g.begin());
      }
      if (g.size() >= 2) ok = fits(keysOf(), st);
    }
    if (g.size() < 2) continue;
    std::sort(g.begin(), g.end(), [&](int a, int b) { return p.edit[a].key < p.edit[b].key; });
    {
      std::vector<int> k = keysOf();
      fingerChord(hand, k.data(), int(k.size()), st);
    }
    for (size_t a = 0; a < g.size(); ++a) p.edit[g[a]].string = st[a];
    if (g.size() == 2) { ++p.stops; continue; }
    // Three or four: broken.
    double vel = 0;
    for (int i : g) vel += in[i].vel;
    vel /= double(g.size());
    const double low = std::min(0.4 * dur, (vel >= 96 ? kLowFf : vel < 64 ? kLowP : kLowMf) * (1 + 0.15 * rng.sym()));
    if (g.size() == 3 && vel >= 96 && dur <= 0.5) {
      // Loud and short: the three at once, pressed through, the lowest let go.
      p.edit[g[0]].off = std::min(p.edit[g[0]].off, t0 + low);
      ++p.crushed;
    } else if (g.size() == 4 && vel < 64 && dur >= 0.6) {
      // Soft and long: rolled from the bottom, each note joining the last, the top two held.
      const double r = kRoll * (1 + 0.15 * rng.sym());
      for (size_t a = 1; a < 4; ++a) {
        p.edit[g[a]].on = t0 + a * r;
        p.edit[g[a]].join = true;
      }
      p.edit[g[0]].off = std::min(p.edit[g[0]].off, t0 + 2 * r + kOver);
      p.edit[g[1]].off = std::min(p.edit[g[1]].off, t0 + 3 * r + kOver);
      ++p.rolled;
    } else {
      // The lower two, a moment, then the upper two (of three: the middle one held through).
      const size_t up = 2, keep = g.size() == 4 ? 2 : 1;
      for (size_t a = up; a < g.size(); ++a) {
        p.edit[g[a]].on = t0 + low;
        p.edit[g[a]].join = true;
      }
      for (size_t a = 0; a < keep; ++a) p.edit[g[a]].off = std::min(p.edit[g[a]].off, t0 + low + kOver);
      ++p.broken;
    }
    for (int i : g) p.edit[i].off = std::max(p.edit[i].off, p.edit[i].on + 0.03);
  }
  p.summary = strf("%d double stops, %d chords broken two and two, %d pressed through, %d rolled; %d notes with a held one",
                   p.stops, p.broken, p.crushed, p.rolled, p.joined);
  if (p.letGo) p.summary += strf("; %d held notes let go for a chord", p.letGo);
  if (p.moved || p.dropped) p.summary += strf("; not stopped as written: %d moved an octave, %d left out", p.moved, p.dropped);
  return p;
}

}  // namespace pajupilli
