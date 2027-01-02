// Playing a file (src/midifile.cc): the file read into a Song, which instrument plays a program, the options
// (-reinstrument, -only, -pianist ...), and what several of the steps ask of a part or a song (src/playsong.h).
#include "playsong.h"
#include "midifile.h"

#include <algorithm>
#include <cctype>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <unistd.h>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "bassinst.h"
#include "beatgrid.h"
#include "brasssect.h"
#include "controlline.h"
#include "director.h"
#include "drumkit.h"
#include "electricgrand.h"
#include "harpsichord.h"
#include "heard.h"
#include "instrument.h"
#include "jazzsinger.h"
#include "keysout.h"
#include "knob.h"
#include "lyrics.h"
#include "lyrics_zh.h"
#include "musicxml.h"
#include "organplan.h"
#include "pianoinst.h"
#include "pianoplan.h"
#include "rng.h"
#include "volumeline.h"

namespace pajupilli {

using namespace playsong;

namespace playsong {

// A name's Latin letters without their accents (UTF-8 U+00C0 .. U+00FF), for the word tests: "Baião" is baiao.
std::string unaccented(const std::string& s) {
  static const char kBase[65] = "AAAAAAACEEEEIIIIDNOOOOO*OUUUUYTsaaaaaaaceeeeiiiidnooooo/ouuuuyty";
  std::string o;
  for (size_t i = 0; i < s.size(); ++i) {
    const unsigned char a = s[i], b = i + 1 < s.size() ? (unsigned char)s[i + 1] : 0;
    if (a == 0xC3 && b >= 0x80 && b <= 0xBF) o += kBase[b - 0x80], ++i;
    else if (a >= 0xC0 && (b < 0x80 || b > 0xBF)) o += kBase[a - 0xC0];  // (a Latin-1 file)
    else o += char(a);
  }
  return o;
}



// The volume lines (VolumeLines.md; PJ_LINES, 1): which instruments' level goes on being played
// through the note.
bool linesOn() {
  static const bool on = knob("PJ_LINES", 1) > 0;
  return on;
}
// (a synthesizer that holds its tone as a keyboardist's expression pedal rides it: the pads but the metallic one's
// struck pipes, the synth strings, brass and voice, the leads but the bass-and-lead riffs, which keep a steady level and
// ride their knobs instead, src/knobride.h. PJ_LINE_SYNTHS (1; 0: as before 2026-12-05, the synth strings alone))
bool synthHolds(const Instrument& w) {
  static const bool kOn = knob("PJ_LINE_SYNTHS", 1) > 0;
  if (!kOn || !w.circuit()) return false;
  if (std::strcmp(w.name, "pad-metallic") == 0 || std::strncmp(w.name, "lead-bass+lead", 14) == 0 || std::strncmp(w.name, "lead-fusion", 11) == 0)
    return false;
  for (const char* f : {"pad", "strings", "brass", "voice", "lead"})
    if (std::strcmp(w.family, f) == 0) return true;
  return false;
}
bool holdsTone(const Instrument& w) {
  if (synthHolds(w)) return true;
  if (std::strcmp(w.family, "bagpipe") == 0 || std::strcmp(w.family, "organ") == 0 || std::strcmp(w.family, "tonewheel") == 0) return false;
  if (w.kind == Kind::kFlute || w.kind == Kind::kDuct || w.kind == Kind::kEndBlown || w.reed() || w.lip()) return true;
  if (bowedBass(w) || brassSectionInstrument(w)) return true;
  for (const char* n : {"strings", "choir", "fiddle", "harmonica", "accordion", "bandoneon", "orchestra"})
    if (std::strncmp(w.name, n, std::strlen(n)) == 0 || std::strcmp(w.family, n) == 0) return true;
  return false;
}
// Whose joins are planned as the flutes' are (src/joins.h; with the volume lines; PJ_LINE_JOINS, 1): the solo
// reeds, the brass players and the bows, and a string section's line.
bool planJoinsFor(const Instrument& w) {
  static const bool kOn = linesOn() && knob("PJ_LINE_JOINS", 1) > 0;
  if (!kOn || !holdsTone(w)) return false;
  return (w.reed() && std::strcmp(w.family, "accordion") != 0) || (w.lip() && !brassSectionInstrument(w)) || bowedBass(w) || std::strcmp(w.family, "strings") == 0;
}
// How a level (0..1) is made by an instrument: the breath or the bow's share of it, and the gain
// that brings the whole to 20 dB a unit, from what the share is practised to give. key: -1 unknown.
// dB an octave a wind grows by itself going up (a chromatic scale at one level, K-weighted).
double lineSlope(const Instrument& w) {
  static const struct { const char* n; double s; } k[] = {
      {"trumpet", 5.0}, {"rotary-trumpet", 5.0}, {"rotary-trumpet-c", 5.0}, {"muted-trumpet", 5.0}, {"trombone", 5.8}, {"german-trombone", 5.8}, {"tuba", 5.4}, {"f-tuba", 5.4}, {"horn", 2.8}, {"double-horn", 2.8}, {"wiener-horn", 2.8}, {"brass-section", 6.9}, {"soprano-sax", 1.5},
      {"alto-sax", 3.6}, {"tenor-sax", 1.7}, {"baritone-sax", 2.6}, {"oboe", 2.7}, {"wiener-oboe", 2.7}, {"baroque-oboe", 2.7}, {"english-horn", 2.2},
      {"clarinet", 1.7}, {"clarinet-a", 1.7}, {"oehler-clarinet", 1.7}, {"classical-clarinet", 1.7}, {"eb-clarinet", 1.7}, {"bass-clarinet", 1.7}, {"piccolo", 2.9},
      {"flute", 2.8}, {"baroque-flute", 2.8}, {"panflute", 3.8}, {"shakuhachi", 3.2},
      {"whistle", 2.8}, {"whistle-c", 2.8}, {"low-whistle", 2.8}, {"ocarina", 4.4}, {"soprano-ocarina", 4.4}, {"bass-ocarina", 4.4}};
  for (const auto& x : k) if (std::strcmp(x.n, w.name) == 0) return x.s;
  return 0;
}
LineMeans lineMeans(const Instrument& w, double lv, int key) {
  static const double kDb = knob("PJ_LINE_UNITDB", 20), kEven = knob("PJ_LINE_EVEN", 0.5);
  const double x = lv - 0.5;
  // (The horn as the other winds: its bell and breath alone gave 20 dB a unit up to G4, but 33 from C5 up,
  // the climax of a tune it led 5 dB over the line: 2026-12-02.)
  // (what gives its level by itself, measured: the choir's lungs, the free reeds' wind)
  for (const char* n : {"choir", "harmonica", "accordion", "bandoneon"})
    if (std::strncmp(w.name, n, std::strlen(n)) == 0 || std::strcmp(w.family, n) == 0) return {x * 0.9, 0};
  if (std::strcmp(w.name, "fiddle-waveguide") == 0) return {x, kDb * x};
  // (a synthesizer: its dynamics knob ~7.4 dB a unit about the middle (src/lead.cc, the voice's peak 0.4 + 0.6 x), and
  // its filter opening with it (PJ_LINE_SYNTHCUT, ~1 dB a unit louder, K-weighted, at 10 semitones); the rest a gain.
  // The warm pad on a Romantic chorale's line: 7.8 dB from its least to its crest, 8.7 with the filter, before this 1)
  if (synthHolds(w)) return {x, (kDb - 8.4) * x};
  if (bowedBass(w) || std::strncmp(w.family, "strings", 7) == 0 || std::strncmp(w.name, "strings", 7) == 0 || std::strncmp(w.family, "orchestra", 9) == 0)
    return {x, (kDb - 9) * x};  // (the bow's own ~9 dB a unit: src/bassinst.cc bowSwell)
  // (a loud key alone climbs 50 dB a unit of breath, its players going brassy, a chord 25, a soft one 6: 2026-12-02.
  // With this share 26, 20 and 17 dB a unit; 0.35 gave 33, 22 and 16.)
  if (brassSectionInstrument(w)) return {0.2 * x, (kDb - 4.5) * x};
  // The winds: more breath than a fader's player, for the colour; the rest as their loudness.
  static const struct { const char* n; double share, even; } kW[] = {
      {"trumpet", 0.45, 1}, {"rotary-trumpet", 0.45, 1}, {"rotary-trumpet-c", 0.45, 1}, {"trombone", 0.45, 1}, {"german-trombone", 0.45, 1}, {"muted-trumpet", 0.8, 1}, {"clarinet", 0.45, 1}, {"clarinet-a", 0.45, 1}, {"oehler-clarinet", 0.45, 1}, {"eb-clarinet", 0.45, 1}, {"bass-clarinet", 0.45, 1}, {"shakuhachi", 1, 0.5},
      // (the recorders: their breath does not move their level (their maps flat, 2026-12-03), so the line is
      // their gain; their keys kept as they are, every note equally loud as heard (approved 2026-12-02), not
      // evened by the K-weighted map)
      {"soprano-recorder", 1, 0}, {"alto-recorder", 1, 0}, {"recorder", 1, 0}, {"tenor-recorder", 1, 0}, {"bass-recorder", 1, 0},
      // (the bag's and the pirouette's: their breath moves them by a dB or none; the shehnai's and the duduk's
      // maps scatter 5 dB from key to key: their keys not evened by them either)
      {"bagpipe", 1, 0}, {"shawm", 1, 0}, {"shehnai", 1, 0}, {"duduk", 1, 0}};
  double share = 1, even = kEven;
  for (const auto& k : kW) if (std::strcmp(k.n, w.name) == 0) { share = k.share; even *= k.even; }
  static const double kShare = knob("PJ_LINE_COLOUR", 1);
  share = std::min(1.0, share * kShare);
  const double breath = share * x;
  double db = 3 * breath, mid = 0, db0 = 0, m0 = 0;
  if (key >= 0 && windLoudness(w.name, key, 0.5 + breath, db, mid) && windLoudness(w.name, key, 0.5, db0, m0))
    return {breath, kDb * x - std::clamp(db - mid, -8.0, 8.0) - std::clamp(even * mid, -4.0, 4.0)};
  return {breath, kDb * x - 3 * breath};
}

// --- The file.

// The director's level as a wind's breath: what share of it. A unit of level is ~20 dB, 16 of them
// the player's loudness (PJ_DIRECTOR_WINDDB) and the rest the breath's own, as the flute's ~4 dB a
// unit. But the trumpet's and the trombone's loudness climbs steeply with the breath just over the
// middle of their dynamics (-note -dyn, 2026-11-28: 37 and 42 dB a unit from 0.5 to 0.7, 11 below:
// the lips going into their brassy regime), where a v100 note's own breath and the director's
// hairpins put them: the whole of the level as breath swung a held note by 10-20 dB, on top of the
// gain. Each wind's share brings its breath to ~4 dB a unit (min(1, 4 / its slope)); the horn turns
// its bell instead (src/hornplayer.cc), the brass section's players are trumpets and trombones.
// PJ_WIND_BREATH_SHARE=1: the whole level as breath, as before.
double windBreathShare(const char* inst) {
  static const double kAll = knob("PJ_WIND_BREATH_SHARE", -1);
  if (kAll >= 0) return kAll;
  struct S { const char* n; double slope; };  // dB a unit of breath, dyn 0.5 .. 0.7, at the middle of the range
  static const S k[] = {{"trumpet", 36.9}, {"trombone", 42.0}, {"brass-section", 36.9}, {"muted-trumpet", 8.1},
                        {"clarinet", 13.8}, {"oboe", 9.2}, {"soprano-sax", 7.7}, {"alto-sax", 6.2}, {"tenor-sax", 5.1},
                        {"baritone-sax", 4.6}};
  for (const S& x : k)
    if (std::strcmp(x.n, inst) == 0) return std::min(1.0, 4.0 / x.slope);
  return 1;
}

// Who falls (or doits) all the way at a phrase's end where the wheel does: the brass section, the saxophones and the synth brass.
bool fallsTogether(const Instrument& in) {
  return brassSectionInstrument(in) || std::strcmp(in.family, "sax") == 0 || std::strncmp(in.name, "synth-brass", 11) == 0;
}

// How long the fall the wheel begins inside the note begun by ev[i] may take, from where it leaves the note to the key's release
// (s), 0.05 to 0.6; 0: none. (To the wheel's bottom only, the players were down in 0.07 s and held the lower note: heard as a
// new note, not as a fall.) A fall: down by 1.5 semitones or more (range: the wheel's, cents) and not back before the key goes up.
// The same way up, a doit: its time below 0.
// (lead: how long before they sound the part's keys come, the brass section's: the wheel comes as it sounds.)
double fallTime(const std::vector<Event>& ev, size_t i, double range, double lead) {
  const int ch = ev[i].status & 15;
  double left[2] = {0, 0}, far[2] = {0, 0}, end = -1, last = 0;  // (last: the wheel as it stands)
  for (size_t j = i + 1; j < ev.size() && end < 0; ++j) {
    const Event& e = ev[j];
    if ((e.status == (0x80 | ch) || (e.status == (0x90 | ch) && e.b == 0)) && e.a == ev[i].a) end = e.t + lead;
  }
  for (const Event& e : ev) {
    if (e.t >= end) break;
    if (e.status != (0xe0 | ch)) continue;
    const double w = ((e.b << 7 | e.a) - 8192) / 8192.0;
    for (int up = 0; up < 2; ++up) {
      const double v = up ? w : -w, was = up ? last : -last;
      if (was < 0.02 && v >= 0.02) left[up] = e.t, far[up] = 0;
      far[up] = std::max(far[up], v);
    }
    last = w;
  }
  const int up = last > 0;
  return left[up] >= ev[i].t + lead && far[up] * range >= 150 && std::fabs(last) >= 0.5 * far[up]
             ? (up ? -1 : 1) * std::clamp(end - left[up], 0.05, 0.6) : 0.0;
}

// How far a doit goes, the director's word to all who play it (semitones; the owner, 2026-12-28: mostly a fifth to an octave,
// sometimes a small lift, rarely a third or a fourth; "all do it the same amount", so by its tick, not by the player). Louder
// notes and the piece's end reach further. PJ_DOIT_TO: this one always (0: as far as the wheel).
int doitHeight(const Cue& c, uint64_t tick, double secs) {
  static const int kTo = int(std::lround(std::clamp(knob("PJ_DOIT_TO", -1), -1.0, 12.0)));
  if (kTo >= 0) return kTo;
  Rng rng(streamSeed(Stream::kDoit, uint32_t(tick)));
  rng.alike();  // (every part at this tick the same)
  const double effort = c.v[kCueOnly] > 0 ? 0.0 : c.v[kCueLevel] - 0.5 + (c.v[kCuePhraseEnd] > 1.5f ? 0.3 : 0.0), q = rng.unit() + 0.4 * effort;
  static const struct { double to; int semis; } kHeights[] = {{0.05, 1}, {0.15, 2}, {0.19, 3}, {0.23, 4}, {0.28, 5}, {0.47, 7}, {0.58, 8}, {0.78, 9}, {0.88, 10}};
  int h = 12;
  for (const auto& k : kHeights)
    if (q < k.to) { h = k.semis; break; }
  return secs < 0.2 ? std::min(h, 7) : h;  // (no time for more)
}

// Whether the director would have a big band's trumpets rip up into this note, if it is high and loud after a rest
// (Ensemble::brassAssign): now and then. PJ_BRASS_RIP: how often (0: never .. 1: at every such note).
bool ripsInto(uint64_t tick) {
  static const double kShare = std::clamp(knob("PJ_BRASS_RIP", 0.3), 0.0, 1.0);
  Rng rng(streamSeed(Stream::kBrassRip, uint32_t(tick)));
  rng.alike();  // (every part at this tick the same)
  return rng.unit() < kShare;
}

// A large change that no sounding note is held through belongs to the note that follows: taken at once, its new value there with
// the attack (ControlLine's break). Every other one is moved to.
ControlLine::Manner wheelManner() {
  static const double kTau = knob("PJ_WHEEL_TAU", 0.005);
  return {0.06, 0.08, 30, 0.008, kTau};
}
double wheelCents(const BendRanges& r, int ch) { return r.cents[ch] > 0 ? r.cents[ch] : 200.0; }


void controlLines(const Song& song, ControlLines* lines) {
  auto& [vol, expr, wheel, mod, press, arm, cut, res] = *lines;
  static const double kTau = knob("PJ_FADER_TAU", 0.012);
  const auto db = [](double a, double b) { return 40 * std::log10(std::max(b, 0.5 / 127) / std::max(a, 0.5 / 127)); };
  // (each channel's notes by their beginnings, with the latest end of all up to each: one held through t?)
  std::vector<std::pair<double, double>> notes[16];
  std::map<int, size_t> open;
  for (const Event& e : song.ev) {
    const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
    if (kind != 0x80 && kind != 0x90) continue;
    if (auto o = open.find(id); o != open.end()) notes[ch][o->second].second = e.t, open.erase(o);
    if (kind == 0x90 && e.b > 0) open[id] = notes[ch].size(), notes[ch].push_back({e.t, 1e9});
  }
  for (auto& v : notes) {
    std::sort(v.begin(), v.end());
    for (size_t i = 1; i < v.size(); ++i) v[i].second = std::max(v[i].second, v[i - 1].second);
  }
  const auto through = [&](int ch, double t) {
    const auto it = std::lower_bound(notes[ch].begin(), notes[ch].end(), std::make_pair(t - 0.003, -1e9));
    return it != notes[ch].begin() && std::prev(it)->second > t + 0.012;
  };
  double wasVol[16], wasExpr[16], was[16] = {}, range[16], wasPress[16] = {}, wasArm[16], firstArm[16], wasCut[16], wasRes[16];
  std::fill(wasArm, wasArm + 16, -1.0);
  std::fill(wasCut, wasCut + 16, 64.0);
  std::fill(wasRes, wasRes + 16, 64.0);
  // (the pressure: half the dynamics' range, about 10 dB; the filter: 24 semitones in 64)
  const auto pressDb = [](double a, double b) { return 10 * (b - a); };
  const auto semis = [](double a, double b) { return 0.375 * (b - a); };
  std::fill(wasVol, wasVol + 16, 100 / 127.0);
  std::fill(wasExpr, wasExpr + 16, 1.0);
  std::fill(range, range + 16, 200.0);
  BendRanges ranges;
  for (const Event& e : song.ev) {
    const int ch = e.status & 15, kind = e.status & 0xf0;
    if (kind == 0xb0) {
      ranges.see(e);
      range[ch] = std::max(range[ch], wheelCents(ranges, ch));
      const double v = e.b / 127.0;
      if (e.a == 7) vol[ch].add(e.t, v, std::fabs(db(wasVol[ch], v)) > 3 && !through(ch, e.t)), wasVol[ch] = v;
      if (e.a == 11) expr[ch].add(e.t, v, std::fabs(db(wasExpr[ch], v)) > 3 && !through(ch, e.t)), wasExpr[ch] = v;
      if (e.a == 1) mod[ch].add(e.t, v);
      if (e.a == 2) {
        if (wasArm[ch] < 0) firstArm[ch] = wasArm[ch] = v;
        arm[ch].add(e.t, v, std::fabs(db(wasArm[ch], v)) > 3 && !through(ch, e.t)), wasArm[ch] = v;
      }
      if (e.a == 74) cut[ch].add(e.t, e.b, std::fabs(semis(wasCut[ch], e.b)) > 3 && !through(ch, e.t)), wasCut[ch] = e.b;
      if (e.a == 71) res[ch].add(e.t, e.b, std::fabs(semis(wasRes[ch], e.b)) > 3 && !through(ch, e.t)), wasRes[ch] = e.b;
    } else if (kind == 0xd0) {
      const double v = e.a / 127.0;
      press[ch].add(e.t, v, std::fabs(pressDb(wasPress[ch], v)) > 3 && !through(ch, e.t)), wasPress[ch] = v;
    } else if (kind == 0xe0) {
      const double v = ((e.b << 7 | e.a) - 8192) / 8192.0;
      wheel[ch].add(e.t, v, std::fabs(v - was[ch]) * wheelCents(ranges, ch) > 40 && !through(ch, e.t));
      was[ch] = v;
    }
  }
  for (int ch = 0; ch < 16; ++ch) {
    // (a rhythmic gate drawn in the fader, open and shut by turns: its edges quick, 12 dB or more; PJ_GATE_EDGES=0: ramps, as before)
    static const double kGate = knob("PJ_GATE_EDGES", 1) > 0 ? 12 : 1e9;
    vol[ch].build(100 / 127.0, {0.06, 0.25, 3, 0.01, kTau, kGate}, db);
    expr[ch].build(1.0, {0.06, 0.25, 3, 0.01, kTau, kGate}, db);
    wheel[ch].build(0.0, wheelManner(), [&](double a, double b) { return range[ch] * (b - a); });
    mod[ch].build(0.0, {0.06, 0.15, 10, 0.01, kTau}, [](double a, double b) { return 100 * (b - a); });
    press[ch].build(0.0, {0.06, 0.15, 3, 0.01, kTau}, pressDb);
    arm[ch].build(wasArm[ch] < 0 ? 0.0 : firstArm[ch], {0.06, 0.25, 3, 0.01, kTau}, db);
    cut[ch].build(64.0, {0.06, 0.15, 3, 0.01, kTau}, semis);
    res[ch].build(64.0, {0.06, 0.15, 3, 0.01, kTau}, semis);
  }
}

uint32_t be(const uint8_t* p, int n) {
  uint32_t v = 0;
  for (int i = 0; i < n; ++i) v = v << 8 | p[i];
  return v;
}

// A file's tempo checked against the composer's or an edition's (the owner, 2026-12-13: check a file's tempo with
// online sources, trust them over the file, override and document it): tempos.tsv beside the program (else in
// the current folder), a line a file: its name, its bytes, the scale, the reference, the source (tab-separated; #
// a comment). The file's whole tempo map is scaled, its rubato kept. PJ_TEMPOS=0: as the file has it;
// PJ_TEMPO_SCALE: a further scale of any file's tempo (1).
static double tempoScaleFor(const std::string& path, size_t bytes) {
  double scale = knob("PJ_TEMPO_SCALE", 1);
  if (knob("PJ_TEMPOS", 1) <= 0) return scale;
  std::string table;
  char self[4096];
  const ssize_t n = readlink("/proc/self/exe", self, sizeof self - 1);
  if (n > 0) { table.assign(self, n); table.resize(table.rfind('/') + 1); table += "tempos.tsv"; }
  std::ifstream f(table);
  if (!f) f.open("tempos.tsv");
  if (!f) return scale;
  const std::string base = path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1);
  std::string line;
  while (std::getline(f, line)) {
    if (line.empty() || line[0] == '#') continue;
    std::vector<std::string> col;
    for (size_t a = 0, b; a <= line.size(); a = b + 1) {
      b = line.find('\t', a);
      if (b == std::string::npos) b = line.size();
      col.push_back(line.substr(a, b - a));
    }
    if (col.size() < 3 || col[0] != base || std::strtoull(col[1].c_str(), nullptr, 10) != bytes) continue;
    const double s = std::strtod(col[2].c_str(), nullptr);
    if (!(s > 0.2 && s < 5)) continue;
    std::fprintf(stderr, "  (the tempo x%.3f by tempos.tsv: %s)\n", s, col.size() > 3 ? col[3].c_str() : "");
    return scale * s;
  }
  return scale;
}


bool readSong(const std::string& path, Song* song, std::string* err) {
  std::vector<uint8_t> d;
  setLatinComposer("");  // (a MIDI file names no composer; a score's reader gives its own: src/lyrics.h)
  setMandarinScoreHint("", "");  // (nor a language or a title for the Chinese manner: src/lyrics_zh.h)
  if (isMusicXml(path)) {  // (a score: performed as written into a MIDI file, read as any other: src/musicxml.h)
    std::string log, era;
    if (!musicXmlToMidi(path, &d, err, &log, &era)) return false;
    song->score = true;
    std::fprintf(stderr, "%s: %s\n", path.c_str(), log.c_str());
    // (its composer's era, the director's style unless -style gave one: the notes alone read a song's even
    // accompaniment as a Baroque motor; PJ_MXL_ERA=0: from the notes)
    if (!era.empty() && knob("PJ_MXL_ERA", 1) > 0 && hintDirectorStyle(era)) std::fprintf(stderr, "  (the score's era: %s, by its composer)\n", era.c_str());
  } else {
    std::ifstream f(path, std::ios::binary);
    if (!f) { *err = "cannot open " + path; return false; }
    d.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    std::fprintf(stderr, "%s: %zu bytes\n", path.c_str(), d.size());
  }
  if (d.size() < 14 || std::string(d.begin(), d.begin() + 4) != "MThd") { *err = "not a MIDI file"; return false; }
  const int ntrk = int(be(&d[10], 2)), div = int(be(&d[12], 2));
  if (div & 0x8000) { *err = "SMPTE time division is not supported"; return false; }
  if (div == 0) { *err = "invalid MIDI time division"; return false; }
  const double tempoScale = song->score ? knob("PJ_TEMPO_SCALE", 1) : tempoScaleFor(path, d.size());
  song->div = div;
  // Which channels the file makes drum channels, and which it makes melodic (-1: as General MIDI has it).
  int drumMode[16], rhythmBank[16] = {};
  std::fill(drumMode, drumMode + 16, -1);
  bool gm2 = false;
  // Every track's events in ticks; the tempo map from all of them.
  struct Raw { uint64_t tick; int order; uint8_t s, a, b; int track; };
  std::vector<Raw> raw;
  std::vector<std::pair<uint64_t, double>> tempo;  // tick, seconds per tick from there
  size_t pos = 8 + be(&d[4], 4);
  int order = 0;
  for (int tr = 0; tr < ntrk && pos + 8 <= d.size(); ++tr) {
    const size_t len = be(&d[pos + 4], 4), end = std::min(d.size(), pos + 8 + len);
    const bool isTrk = std::string(d.begin() + pos, d.begin() + pos + 4) == "MTrk";
    size_t p = pos + 8;
    pos = end;
    if (!isTrk) continue;
    uint64_t tick = 0;
    uint8_t run = 0;
    auto var = [&]() {
      uint32_t v = 0;
      while (p < end) {
        const uint8_t c = d[p++];
        v = v << 7 | (c & 0x7f);
        if (!(c & 0x80)) break;
      }
      return v;
    };
    while (p < end) {
      tick += var();
      if (p >= end) break;
      uint8_t s = d[p];
      if (s & 0x80) ++p;
      else s = run;  // running status
      if (s == 0xff) {
        if (p >= end) break;
        const uint8_t type = d[p++];
        const uint32_t n = var();
        if (p > end) break;
        if (type == 0x51 && n == 3 && p + 3 <= end) {
          const uint32_t us = be(&d[p], 3);
          if (us > 0) tempo.push_back({tick, us * 1e-6 / div / tempoScale});
        }
        if (type == 0x59 && n == 2 && p + 2 <= end && song->tonic < 0) {  // the key signature: sharps (flats: negative), minor
          const int sf = int8_t(d[p]);
          song->minor = d[p + 1] == 1;
          song->tonic = ((sf * 7 + (song->minor ? 9 : 0)) % 12 + 12) % 12;
          song->keySigned = true;
        }
        if ((type == 0x03 || type == 0x01) && n < 200 && song->names.size() < 4000)
          song->names += " | " + std::string(d.begin() + p, d.begin() + std::min(end, p + n));
        if (type == 0x03 && song->title.empty() && tr <= 1) song->title.assign(d.begin() + p, d.begin() + std::min(end, p + n));
        if (type == 0x01 && song->score && tr == 0 && song->composer.empty() && n < 200) song->composer.assign(d.begin() + p, d.begin() + std::min(end, p + n));
        if (type == 0x03 && n < 200 && tr < 256) {
          if (int(song->trackName.size()) <= tr) song->trackName.resize(tr + 1);
          if (song->trackName[tr].empty()) song->trackName[tr].assign(d.begin() + p, d.begin() + std::min(end, p + n));
        }
        if (type == 0x05 && n > 0 && p + n <= end) {
          std::string text(d.begin() + long(p), d.begin() + long(p + n));
          const bool lent = text[0] == '\x01';  // (src/musicxml.cc: words lent to a line without its own)
          if (lent) text.erase(0, 1);
          song->lyrics.push_back({tick, tr, text, lent});
        }
        if (type == 0x01 && n > 19 && p + n <= end && std::string(d.begin() + long(p), d.begin() + long(p + 19)) == "pajupilli hairpin: ")
          song->hairpinEnd[{tr, tick}] = std::atoi(std::string(d.begin() + long(p + 19), d.begin() + long(p + n)).c_str());
        if (type == 0x01 && n == 23 && p + n <= end && std::string(d.begin() + long(p), d.begin() + long(p + 23)) == "pajupilli choir section")
          song->voiceHint[tr].choirSection = true;
        if (type == 0x03 && n > 0 && p + n <= end) {
          std::string tn(d.begin() + long(p), d.begin() + long(p + n));
          for (char& c : tn) c = std::isalpha(uint8_t(c)) ? char(std::tolower(uint8_t(c))) : ' ';
          tn = " " + tn + " ";
          static const bool kChoirNamesExt = knob("PJ_CHOIR_NAMES_EXT", 1) > 0;
          for (const char* w : {"choir", "chorus", "satb", "chor", "coro"})
            if (tn.find(std::string(" ") + w + " ") != std::string::npos) song->voiceHint[tr].choirSection = true;
          if (kChoirNamesExt)
            for (const char* w : {"choral", "choeur", "voices", "singers", "koor", "kuoro"})
              if (tn.find(std::string(" ") + w + " ") != std::string::npos) song->voiceHint[tr].choirSection = true;
        }
        if (type == 0x01 && n > 17 && p + n <= end && std::string(d.begin() + long(p), d.begin() + long(p + 17)) == "pajupilli voice: ") {
          const std::string v(d.begin() + long(p + 17), d.begin() + long(p + n));
          Song::VoiceHint& h = song->voiceHint[tr];
          h.voice = v.substr(0, v.find(';'));
          if (h.voice == "any") h.voice.clear();
          h.octaveDown = v.find("octave down") != std::string::npos;
        }
        if (type == 0x58 && n >= 2 && p + 2 <= end) song->meters.push_back({tick, std::max(1L, long(d[p]) * div * 4 / (1L << std::min<int>(d[p + 1], 6)))});
        if (type == 0x58 && n >= 2 && p + 2 <= end && song->barTicks == 0) {  // the time signature: a bar's ticks
          song->barTicks = long(d[p]) * div * 4 / (1L << std::min<int>(d[p + 1], 6));
          song->compoundSig = d[p] >= 6 && d[p] % 3 == 0 && d[p + 1] >= 3 ? 1 : 0;  // (its beat a dotted note)
        }
        p += n;
        continue;
      }
      if (s == 0xf0 || s == 0xf7) {
        const uint32_t n = var();
        // A GS reset or a General MIDI 2 system-on: the drum keys below 35 are theirs.
        static const uint8_t kGs[] = {0x41, 0x10, 0x42, 0x12, 0x40, 0x00, 0x7f, 0x00, 0x41}, kGm2[] = {0x7e, 0x7f, 0x09, 0x03};
        if (s == 0xf0 && p + n <= end) {
          if (n >= sizeof kGs && d[p] == 0x41 && std::equal(kGs + 2, kGs + 9, d.begin() + p + 2)) song->gs = true;  // (any device number)
          if (n >= sizeof kGm2 && d[p] == 0x7e && d[p + 2] == 0x09 && d[p + 3] == 0x03) song->gs = gm2 = true;
          // (XG's system-on; the drum part elsewhere: GS "use for rhythm part" (40 1x 15: part x's map, 0 none),
          // XG's part mode (08 pp 07: 2 .. 5 a drum setup; 0 normal, 1 single: not drums))
          if (n >= 7 && d[p] == 0x43 && (d[p + 1] & 0xf0) == 0x10 && d[p + 2] == 0x4c && d[p + 3] == 0 && d[p + 4] == 0 && d[p + 5] == 0x7e) song->xg = true;
          if (n >= 8 && d[p] == 0x41 && d[p + 2] == 0x42 && d[p + 3] == 0x12 && d[p + 4] == 0x40 && (d[p + 5] & 0xf0) == 0x10 && d[p + 6] == 0x15) {
            const int x = d[p + 5] & 15, ch = x == 0 ? 9 : x <= 9 ? x - 1 : x;  // (the parts' order: 10, 1 .. 9, 11 .. 16)
            drumMode[ch] = d[p + 7] ? 1 : 0;
          }
          if (n >= 7 && d[p] == 0x43 && (d[p + 1] & 0xf0) == 0x10 && d[p + 2] == 0x4c && d[p + 3] == 0x08 && d[p + 4] < 16 && d[p + 5] == 0x07)
            drumMode[d[p + 4]] = d[p + 6] >= 2 ? 1 : 0;
        }
        p += n;
        continue;
      }
      if (s < 0x80) break;  // corrupt
      run = s;
      const int kind = s & 0xf0;
      const int nb = kind == 0xc0 || kind == 0xd0 ? 1 : 2;
      if (p + nb > end) break;
      raw.push_back({tick, order++, s, uint8_t(d[p] & 0x7f), uint8_t(nb == 2 ? (d[p + 1] & 0x7f) : 0), tr});
      // (a bank select to XG's (127) or General MIDI 2's (120) rhythm bank: that channel's drums, if the
      // file says it is XG or General MIDI 2: on a GS device both are melodic maps, MT-32's and others')
      if (kind == 0xb0 && d[p] == 0 && (s & 15) != 9 && (d[p + 1] == 127 || d[p + 1] == 120)) rhythmBank[s & 15] = d[p + 1];
      p += nb;
    }
  }
  std::stable_sort(tempo.begin(), tempo.end(), [](auto& x, auto& y) { return x.first < y.first; });
  if (tempo.empty() || tempo[0].first > 0) tempo.insert(tempo.begin(), {0, 0.5 / div / tempoScale});
  std::sort(raw.begin(), raw.end(), [](const Raw& x, const Raw& y) { return x.tick != y.tick ? x.tick < y.tick : x.order < y.order; });
  // The drums played on channel 10, where every part of the player looks for them. PJ_DRUM_CH: more
  // drum channels (1 .. 16, a list: "11,16"), as a file's own setup can say (above). A drum channel's
  // notes and its kit join channel 10 (its controllers stay its own: they would move channel 10's
  // volume); a channel 10 the file made melodic changes places with a free channel first (or, with
  // drums elsewhere, with that channel).
  {
    for (int c = 0; c < 16; ++c)
      if ((rhythmBank[c] == 127 && song->xg) || (rhythmBank[c] == 120 && gm2)) drumMode[c] = 1;
    if (const char* e = std::getenv("PJ_DRUM_CH"))
      for (const char* q = e; *q;) {
        char* nx;
        const long c = std::strtol(q, &nx, 10);
        if (nx == q) { ++q; continue; }
        if (c >= 1 && c <= 16 && c != 10) drumMode[c - 1] = 1;
        q = nx;
      }
    // A part named for what it is (PJ_TRACK_NAMES, 1; 0: the programs alone; the review of 2026-12-11 on bwv0248a,
    // the Christmas Oratorio's first part, whose timpani were played as a kit's toms, its Evangelist on a trombone,
    // its soprano and bass arias on saxophones, its continuo on a rock organ):
    //   - channel 10's notes all a track's named for the timpani (Timpani, Timpano, Pauken, Pauke, Timbales,
    //     Kettledrums): the kettledrums' pitches (bwv0248a's D3 and A2, General MIDI's toms there): the Orchestra
    //     kit's timpani, or the channel melodic on the timpani's program (GM 48);
    //   - a track named for a singer (Evangelist, Coro, Chorus, Choir, Chor, Voice; or Soprano, Alto, Tenor, Bass,
    //     Baritone ... where the track also chooses a voice's program, General MIDI 53-55, 86 or 92: an alto
    //     saxophone's track may be called Alto): a program it changes its channel to that is no voice's is the
    //     arranger's colour for a solo; the channel keeps the voice it had (the choir, GM 53, before any);
    //   - a track named for the organ (Organo, Organ, Orgel) that also plays on a church or reed organ (GM 20, 21), or
    //     in a file with a Baroque catalogue's number: a Hammond or rock organ it changes to (GM 17-19) is the
    //     church organ (a registration's colour, not a band's organ).
    if (static const bool kNames = knob("PJ_TRACK_NAMES", 1) > 0; kNames && !song->trackName.empty()) {
      auto words = [](const std::string& name) {
        std::vector<std::string> w;
        std::string cur;
        for (char ch : name + " ") {
          if (std::isalpha((unsigned char)ch)) cur += char(std::tolower((unsigned char)ch));
          else if (!cur.empty()) { w.push_back(cur); cur.clear(); }
        }
        return w;
      };
      auto named = [&](int tr, std::initializer_list<const char*> list) {
        if (tr < 0 || tr >= int(song->trackName.size())) return false;
        for (const std::string& w : words(song->trackName[tr]))
          for (const char* x : list)
            if (w == x) return true;
        return false;
      };
      const int ntr = int(song->trackName.size());
      std::vector<char> voiceProg(size_t(ntr), 0), churchProg(size_t(ntr), 0);
      for (const Raw& r : raw)
        if ((r.s & 0xf0) == 0xc0 && r.track >= 0 && r.track < ntr) {
          voiceProg[size_t(r.track)] |= (r.a >= 52 && r.a <= 54) || r.a == 85 || r.a == 91;
          churchProg[size_t(r.track)] |= r.a == 19 || r.a == 20;
        }
      // (the timpani: channel 10 melodic, on GM 48, so that the director's hand is on them as on any part; until 2026-12-31 on the
      // Orchestra kit where it has their keys, some 3 dB louder and every stroke as written)
      bool timp = false, other = false;
      for (const Raw& r : raw)
        if ((r.s & 0xf0) == 0x90 && (r.s & 15) == 9 && r.b > 0) {
          (named(r.track, {"timpani", "timpano", "pauken", "pauke", "timbales", "kettledrum", "kettledrums"}) ? timp : other) = true;
        }
      if (drumMode[9] != 0 && timp && !other) {
        drumMode[9] = 0;
        bool set = false;
        for (Raw& r : raw)
          if ((r.s & 0xf0) == 0xc0 && (r.s & 15) == 9) r.a = 47, set = true;
        if (!set) raw.insert(raw.begin(), Raw{0, -1, uint8_t(0xc9), uint8_t(47), 0, -1});
        std::fprintf(stderr, "  (channel 10 named the timpani: its notes the kettledrums' pitches, the channel melodic, on the timpani)\n");
      }
      // (instruments with no General MIDI program, named by their track: a track named "Duduk" is the duduk,
      // whatever program the file gave it (an oboe's or an English horn's, as sequenced): its notes put on a
      // program the file does not use, as the recorders' are (gRecorderSlot). The panel, 2026-12-11: "an
      // instrument that cannot be named from a file does not exist for users". PJ_NAMED_INST=0: not.)
      if (knob("PJ_NAMED_INST", 1) > 0) {
        static const struct { const char* inst; std::initializer_list<const char*> words; std::initializer_list<const char*> phrases; } kNamed[] = {
            {"duduk", {"duduk", "dudukh", "tsiranapogh", "balaban", "mey"}, {}},
            {"clarinet-a", {}, {"clarinet in a", "a clarinet", "klarinette in a"}},
            {"oehler-clarinet", {"oehler"}, {"german clarinet", "oehler clarinet"}},
            {"classical-clarinet", {}, {"classical clarinet", "boxwood clarinet", "mozart clarinet", "5-key clarinet"}},
            {"eb-clarinet", {"requinto"}, {"eb clarinet", "e-flat clarinet", "es-klarinette", "piccolo clarinet"}},
            {"bass-clarinet", {"bassklarinette"}, {"bass clarinet", "clarinette basse", "clarinetto basso"}},
            {"wiener-oboe", {}, {"wiener oboe", "viennese oboe"}},
            {"baroque-oboe", {}, {"baroque oboe", "oboe da caccia", "oboe d'amore"}},
            {"french-bassoon", {"basson"}, {"french bassoon"}},
            {"contrabassoon", {"contrabassoon", "kontrafagott", "contrebasson", "controfagotto"}, {"contra bassoon"}},
            {"rotary-trumpet", {}, {"rotary trumpet", "german trumpet", "bb rotary"}},
            {"rotary-trumpet-c", {}, {"c trumpet", "trumpet in c", "trompete in c"}},
            {"double-horn", {}, {"double horn", "f/bb horn", "alexander horn"}},
            {"wiener-horn", {}, {"wiener horn", "viennese horn", "vienna horn"}},
            {"german-trombone", {"konzertposaune"}, {"german trombone", "deutsche posaune"}},
            {"f-tuba", {}, {"f tuba", "tuba in f", "bass tuba"}},
            {"mbira", {"mbira", "dzavadzimu"}, {"mbira dzavadzimu"}},
            {"flamenco-guitar", {}, {"flamenco guitar", "guitarra flamenca"}},
            {"slide-guitar", {"bottleneck", "dobro"}, {"slide guitar", "resonator guitar"}},
            {"whistle-c", {}, {"whistle in c", "c whistle", "tin whistle in c"}},
            {"low-whistle", {}, {"low whistle", "low d whistle"}},
            {"lead-sync", {"synclead"}, {"sync lead", "lead sync", "hard sync", "osc sync", "sync sweep"}},
            {"acid-bass", {"303", "tb303", "acidbass"}, {"tb-303", "acid bass"}},
            {"kontra", {"kontra", "bracsa", "br\xc3\xa1" "csa"}, {"three-string viola", "flat-bridge viola"}},
            {"classical-viola", {}, {"classical viola", "baroque viola", "real viola"}},
            {"small-triangle", {}, {"small triangle", "6-inch triangle", "piccolo triangle"}},
            {"large-triangle", {}, {"large triangle", "10-inch triangle", "bass triangle"}},
            {"soprano-ocarina", {}, {"soprano ocarina", "high ocarina"}},
            {"bass-ocarina", {}, {"bass ocarina", "low ocarina"}},
        };
        auto hasPhrase = [&](int tr, std::initializer_list<const char*> list) {
          if (tr < 0 || tr >= int(song->trackName.size())) return false;
          std::string lo;
          for (unsigned char c : song->trackName[tr]) lo.push_back(char(std::tolower(c)));
          for (const char* p : list) {
            const size_t len = std::strlen(p);
            for (size_t pos = lo.find(p); pos != std::string::npos; pos = lo.find(p, pos + 1)) {
              const bool leftOk = pos == 0 || !std::isalpha(static_cast<unsigned char>(lo[pos - 1]));
              const bool rightOk = pos + len == lo.size() || !std::isalpha(static_cast<unsigned char>(lo[pos + len]));
              if (leftOk && rightOk) return true;
            }
          }
          return false;
        };
        bool used[128] = {};
        for (const Raw& r : raw)
          if ((r.s & 0xf0) == 0xc0) used[r.a & 127] = true;
        for (const auto& nm : kNamed) {
          const Instrument* in = findInstrument(nm.inst);
          if (!in) continue;
          for (int tr = 0; tr < ntr; ++tr) {
            if (!named(tr, nm.words) && !hasPhrase(tr, nm.phrases)) continue;
            int ch = -1;
            for (const Raw& r : raw)
              if (r.track == tr && (r.s & 0xf0) == 0x90 && r.b > 0 && (r.s & 15) != 9) { ch = r.s & 15; break; }
            if (ch < 0) continue;
            int slot = -1;
            for (int pg = 127; pg > 0 && slot < 0; --pg)
              if (!used[pg] && !gRecorderSlot[pg]) slot = pg;
            if (slot < 0) continue;
            used[slot] = true;
            gRecorderSlot[slot] = in;
            bool set = false;
            for (Raw& r : raw)
              if ((r.s & 0xf0) == 0xc0 && (r.s & 15) == ch) r.a = uint8_t(slot), set = true;
            if (!set) raw.insert(raw.begin(), Raw{0, -1, uint8_t(0xc0 | ch), uint8_t(slot), 0, tr});
            std::fprintf(stderr, "  (channel %d named \"%s\": played on the %s)\n", ch + 1, song->trackName[size_t(tr)].c_str(), nm.inst);
          }
        }
      }
      // (the voices and the organ)
      const bool catalogue = baroqueCatalogue(path);
      int keptVoice = 0, keptOrgan = 0;
      int voiceNow[16];
      std::fill(voiceNow, voiceNow + 16, 52);
      for (Raw& r : raw) {
        if ((r.s & 0xf0) != 0xc0 || r.track < 0) continue;
        const int c = r.s & 15;
        const bool voice = (r.a >= 52 && r.a <= 54) || r.a == 85 || r.a == 91;
        if (voice) { voiceNow[c] = r.a; continue; }
        const bool singer = !named(r.track, {"continuo"}) &&
                            (named(r.track, {"evangelist", "evangelista", "coro", "chorus", "choir", "chor", "voice", "vox"}) ||
                             (voiceProg[size_t(r.track)] && named(r.track, {"soprano", "sopran", "alto", "alt", "tenor", "tenore", "bass",
                                                                             "basso", "baritone", "bariton", "mezzo", "contralto"})));
        if (singer) { r.a = uint8_t(voiceNow[c]); ++keptVoice; continue; }
        if (r.a >= 16 && r.a <= 18 && named(r.track, {"organo", "organ", "orgel", "organum"}) && (churchProg[size_t(r.track)] || catalogue)) {
          r.a = 19;
          ++keptOrgan;
        }
      }
      if (keptVoice || keptOrgan)
        std::fprintf(stderr, "  (the parts by their tracks' names: %d program changes of the singers' tracks kept on their voice, %d of the organ's on the church organ)\n",
                     keptVoice, keptOrgan);
    }
    if (drumMode[9] != 0 && !song->xg) {
      // (the Orchestra kit's kettledrums among its other percussion, keys 41 .. 53: the same player, on a free channel, with channel 10's faders)
      bool kettles = false, only = false, used[16] = {};
      for (const Raw& r : raw) {
        if ((r.s & 0xf0) == 0x90 && r.b > 0) used[r.s & 15] = true, kettles |= (r.s & 15) == 9 && r.a >= 41 && r.a <= 53;
        if (r.s == 0xc9) only = r.a == 48 && (only || !used[9]);
      }
      int to = 15;
      while (to >= 0 && (to == 9 || used[to] || drumMode[to] == 1)) --to;
      if (kettles && only && to >= 0) {
        std::vector<Raw> all;
        int moved = 0;
        for (Raw r : raw) {
          if ((r.s & 15) == to && r.s < 0xf0) continue;  // (nothing sounds there: its faders are not these drums')
          const int kind = r.s & 0xf0;
          if ((r.s & 15) == 9 && (kind == 0x90 || kind == 0x80) && r.a >= 41 && r.a <= 53) r.s = uint8_t(kind | to), ++moved;
          all.push_back(r);
          if (r.s == 0xc9 || r.s == 0xb9) {
            r.s = uint8_t(kind | to);
            if (kind == 0xc0) r.a = 47;
            all.push_back(r);
          }
        }
        raw = std::move(all);
        std::fprintf(stderr, "  (the Orchestra kit's kettledrums, %d notes: on the timpani, channel %d)\n", moved / 2, to + 1);
      }
    }
    // A drum key's own level (GS and XG NRPN 1Ah, the key in the LSB: 0 .. 127, 127 the instrument's
    // full level, the file's mixer for that drum): its notes' velocities scaled by it, which on the
    // kit's square-law level curve is that level (an 86 is -6.8 dB), read before the planners see
    // them. 24 files of ~/midifiles set it (97 of 109 settings 127). PJ_DRUM_NRPN=0: not read. (The
    // keys' pan, reverb and chorus, 1Ch..1Eh, and the acoustic kits' pitch, 18h: not read; the drums sit and are tuned as
    // the kit has them. The drum machines' pitch: DrumMachinePlayer::soundController.)
    static const bool kDrumNrpn = knob("PJ_DRUM_NRPN", 1) > 0;
    if (kDrumNrpn) {
      int nm[16], nl[16], scaled = 0;
      uint8_t lvl[16][128];
      std::fill(nm, nm + 16, -1);
      std::fill(nl, nl + 16, -1);
      std::memset(lvl, 127, sizeof lvl);
      for (Raw& r : raw) {
        const int c = r.s & 15, kind = r.s & 0xf0;
        if (kind == 0xf0 || !(c == 9 ? drumMode[9] != 0 : drumMode[c] == 1)) continue;
        if (kind == 0xb0) {
          if (r.a == 99) nm[c] = r.b;
          else if (r.a == 98) nl[c] = r.b;
          else if (r.a == 101 || r.a == 100) nm[c] = nl[c] = -1;  // (an RPN chosen: the data is not ours)
          else if (r.a == 6 && nm[c] == 0x1a && nl[c] >= 0 && nl[c] < 128) lvl[c][nl[c]] = r.b;
        } else if (kind == 0x90 && r.b > 0 && lvl[c][r.a] < 127) {
          r.b = uint8_t(std::clamp(int(std::lround(r.b * lvl[c][r.a] / 127.0)), 1, 127));
          ++scaled;
        }
      }
      if (scaled) std::fprintf(stderr, "  (the drums: %d notes at their key's own level, NRPN 1Ah)\n", scaled);
    }
    // A channel's coarse tuning (RPN 0, 2: CC 101 0, CC 100 2, the semitones in CC 6 from 64), General MIDI's
    // transposition of a part: its keys moved by it from where it is set, each note-off as its note-on was,
    // before any planner reads them. A sound module plays the part so: 5 files of ~/midifiles write their
    // bass (Beat It, California Girls, Don't You Want Me, Girls Just Want to Have Fun) or tenor sax an octave
    // up and tune the channel -12; read as written the bass sounded an octave high. Its range is the GS
    // modules' (+-24); a value past it is left unread and said. Not on the drums. PJ_COARSE_TUNE=0: unread, as
    // before 2026-12-05.
    static const bool kCoarse = knob("PJ_COARSE_TUNE", 1) > 0;
    if (kCoarse) {
      int sel[16], shift[16] = {}, moved = 0, odd = 0;
      int8_t was[16][128] = {};
      std::fill(sel, sel + 16, 0x3fff);
      bool chMoved[16] = {};
      for (Raw& r : raw) {
        const int c = r.s & 15, kind = r.s & 0xf0;
        if (kind == 0xf0 || (c == 9 ? drumMode[9] != 0 : drumMode[c] == 1)) continue;
        if (kind == 0xb0) {
          if (r.a == 101) sel[c] = (sel[c] & 0x7f) | r.b << 7;
          else if (r.a == 100) sel[c] = (sel[c] & 0x3f80) | r.b;
          else if (r.a == 99 || r.a == 98) sel[c] = 0x3fff;
          else if (r.a == 6 && sel[c] == 2) {
            const int s = int(r.b) - 64;
            if (std::abs(s) <= 24) shift[c] = s;
            else ++odd;
          }
        } else if (kind == 0x90 && r.b > 0) {
          if (!shift[c]) { was[c][r.a] = 0; continue; }
          int k = r.a + shift[c];
          while (k < 0) k += 12;
          while (k > 127) k -= 12;
          was[c][r.a] = int8_t(k - r.a);
          r.a = uint8_t(k);
          ++moved;
          chMoved[c] = true;
        } else if (kind == 0x80 || kind == 0x90 || kind == 0xa0) {
          r.a = uint8_t(std::clamp(r.a + was[c][r.a], 0, 127));
        }
      }
      std::string chs;
      for (int c = 0; c < 16; ++c)
        if (chMoved[c]) chs += strf(" %d (%+d)", c + 1, shift[c]);
      if (moved) std::fprintf(stderr, "  (coarse tuning, RPN 2: %d notes moved, channel%s%s)\n", moved, chs.size() > 9 ? "s" : "", chs.c_str());
      if (odd) std::fprintf(stderr, "  (coarse tuning past +-24 semitones left unread: %d)\n", odd);
    }
    // GS's SFX kit (program 57; not XG's, whose effect kits are banks): its keys are effects, not drums,
    // so its notes go to the keys the drum map gives the effects built (sfxKitKey: the clicks, scratches,
    // sticks and metronome of perc-extras, applause, helicopter, seashore), the others (footsteps, rain,
    // thunder, cars, ...) left out rather than struck on the drum the key would be in another kit; done
    // here so that no drummer's plan reads them as its cowbell, hi-hat or toms. PJ_SFX_KIT=0: the
    // Standard kit's drums, as before.
    static const bool kSfxKit = knob("PJ_SFX_KIT", 1) > 0;
    if (kSfxKit && !song->xg) {
      int prog[16] = {}, moved = 0, dropped = 0;
      for (Raw& r : raw) {
        const int c = r.s & 15, kind = r.s & 0xf0;
        if (kind == 0xf0 || !(c == 9 ? drumMode[9] != 0 : drumMode[c] == 1)) continue;
        if (kind == 0xc0) prog[c] = r.a;
        if ((kind != 0x90 && kind != 0x80) || prog[c] != 56) continue;
        const int k = sfxKitKey(r.a);
        if (k >= 0) {
          moved += kind == 0x90 && r.b > 0;
          r.a = uint8_t(k);
        } else {
          dropped += kind == 0x90 && r.b > 0;
          r.s = uint8_t(0xb0 | c);  // (made a harmless controller: CC 3 is undefined)
          r.a = 3;
          r.b = 0;
        }
      }
      if (moved + dropped)
        std::fprintf(stderr, "  (the drums: GS's SFX kit: %d notes on the effects built, %d on effects not built left out)\n", moved, dropped);
    }
    bool used[16] = {};
    for (const Raw& r : raw)
      if ((r.s & 0xf0) != 0xf0) used[r.s & 15] = true;
    auto drumsAt = [&](int c) { return c != 9 && drumMode[c] == 1 && used[c]; };
    std::string why;
    if (drumMode[9] == 0 && used[9]) {
      // Channel 10 melodic: it changes places with the first drum channel, or else with a free one.
      int to = -1;
      for (int c = 0; c < 16 && to < 0; ++c)
        if (drumsAt(c)) to = c;
      const bool drums = to >= 0;
      for (int c = 15; c >= 0 && to < 0; --c)
        if (c != 9 && !used[c]) to = c;
      if (to >= 0) {
        for (Raw& r : raw)
          if ((r.s & 0xf0) != 0xf0 && ((r.s & 15) == 9 || (r.s & 15) == to)) r.s = uint8_t((r.s & 0xf0) | ((r.s & 15) == 9 ? to : 9));
        why = "channel 10 made melodic by the file: played as channel " + std::to_string(to + 1) + (drums ? ", its drums from there" : "");
        drumMode[to] = 0;
        used[to] = true;
      }
    }
    int moved = 0;
    std::string from;
    for (int c = 0; c < 16; ++c)
      if (drumsAt(c)) from += " " + std::to_string(c + 1);
    for (Raw& r : raw) {
      const int c = r.s & 15, kind = r.s & 0xf0;
      if (kind == 0xf0 || !drumsAt(c)) continue;
      // (its notes, key pressure and kit; its controllers, pitch bend and channel pressure stay on its own channel)
      if (kind == 0x80 || kind == 0x90 || kind == 0xa0 || (kind == 0xc0 && !used[9])) {
        r.s = uint8_t(kind | 9);
        moved += kind == 0x90 && r.b > 0;
      }
    }
    if (!from.empty()) why += (why.empty() ? "" : "; ") + std::string("the drums of channel") + (from.size() > 3 ? "s" : "") + from + " played on channel 10 (" + std::to_string(moved) + " notes)";
    song->drumWhy = why;
  }
  {
    double t = 0;
    for (size_t i = 0; i < tempo.size(); ++i) {
      if (i > 0) t += (tempo[i].first - tempo[i - 1].first) * tempo[i - 1].second;
      song->tempo.push_back({t, double(tempo[i].first) / div, tempo[i].second * div});
    }
  }
  size_t k = 0;
  double t0 = 0;  // seconds at tempo[k].first
  std::map<std::pair<int, uint64_t>, int> lyricAt;  // (track, tick) -> its lyric
  for (size_t i = 0; i < song->lyrics.size(); ++i) lyricAt.emplace(std::make_pair(song->lyrics[i].track, song->lyrics[i].tick), int(i));
  for (const Raw& r : raw) {
    while (k + 1 < tempo.size() && tempo[k + 1].first <= r.tick) {
      t0 += (tempo[k + 1].first - tempo[k].first) * tempo[k].second;
      ++k;
    }
    song->ev.push_back({t0 + (r.tick - tempo[k].first) * tempo[k].second, r.order, r.s, r.a, r.b, r.track, r.tick});
    if (!lyricAt.empty() && (r.s & 0xf0) == 0x90 && r.b > 0)
      if (auto l = lyricAt.find({r.track, r.tick}); l != lyricAt.end()) song->ev.back().lyric = l->second;
  }
  // Hymn syllable lending for raw MIDI files (PJ_HYMN_MIDI_LEND=1, OrchestraReview Voices #2):
  // when lower vocal/choral tracks have no lyrics of their own but share >= 70% of their note-on
  // ticks (within div/16) with a lyrical track, lend those syllables so all four hymn parts sing words.
  static const bool kHymnLend = knob("PJ_HYMN_MIDI_LEND", 1) > 0;
  if (kHymnLend && !song->score && !song->lyrics.empty()) {
    std::map<int, int> trProg;
    std::map<int, std::vector<size_t>> trNotes;
    std::map<int, int> trLyricCnt;
    for (size_t i = 0; i < song->ev.size(); ++i) {
      const Event& e = song->ev[i];
      if ((e.status & 0xf0) == 0xc0) trProg[e.track] = e.a;
      if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) != 9) {
        trNotes[e.track].push_back(i);
        if (e.lyric >= 0) ++trLyricCnt[e.track];
      }
    }
    int donor = -1, donorN = 0;
    for (const auto& [tr, cnt] : trLyricCnt)
      if (cnt > donorN) donor = tr, donorN = cnt;
    if (donor >= 0 && donorN >= 4) {
      std::vector<std::pair<uint64_t, int>> donorSyl;
      for (size_t i : trNotes[donor])
        if (song->ev[i].lyric >= 0) donorSyl.push_back({song->ev[i].tick, song->ev[i].lyric});
      std::sort(donorSyl.begin(), donorSyl.end());
      const uint64_t tol = uint64_t(std::max(1, div / 16));
      for (const auto& [tr, idx] : trNotes) {
        if (tr == donor || trLyricCnt[tr] > 0 || idx.size() < 4) continue;
        const int pr = trProg.count(tr) ? trProg[tr] : -1;
        bool vocal = (pr >= 52 && pr <= 54) || (song->voiceHint.count(tr) && (song->voiceHint[tr].choirSection || !song->voiceHint[tr].voice.empty()));
        if (!vocal && tr >= 0 && tr < int(song->trackName.size())) {
          std::string tn = song->trackName[tr];
          for (char& c : tn) c = char(std::tolower(uint8_t(c)));
          for (const char* w : {"soprano", "alto", "tenor", "bass", "basso", "choir", "chor", "coro", "voice", "vocal"})
            if (tn.find(w) != std::string::npos) { vocal = true; break; }
        }
        if (!vocal) continue;
        int matched = 0;
        std::vector<std::pair<size_t, int>> assign;
        for (size_t i : idx) {
          const uint64_t tk = song->ev[i].tick;
          auto it = std::lower_bound(donorSyl.begin(), donorSyl.end(), std::make_pair(tk > tol ? tk - tol : uint64_t(0), -1));
          int bestL = -1;
          uint64_t bestD = tol + 1;
          for (; it != donorSyl.end() && it->first <= tk + tol; ++it) {
            const uint64_t d = it->first > tk ? it->first - tk : tk - it->first;
            if (d < bestD) bestD = d, bestL = it->second;
          }
          if (bestL >= 0) { ++matched; assign.push_back({i, bestL}); }
        }
        if (double(matched) / idx.size() >= 0.70) {
          for (const auto& [i, li] : assign) {
            const int newIdx = int(song->lyrics.size());
            song->lyrics.push_back({song->ev[i].tick, tr, song->lyrics[size_t(li)].text, true});
            song->ev[i].lyric = newIdx;
          }
        }
      }
    }
  }
  return true;
}

// --- General MIDI programs to the instruments built.

// Per program (1..128): the instruments to try, the first built one plays.
const char* const kGm[128][3] = {
    {"grand-piano"}, {"bright-piano", "grand-piano"}, {"electric-grand", "grand-piano"}, {"honky-tonk", "upright-piano", "grand-piano"},
    {"electric-piano-1", "electric-grand", "grand-piano"}, {"electric-piano-2", "electric-grand", "grand-piano"},
    {"harpsichord", "upright-piano", "grand-piano"}, {"clavi", "electric-grand", "grand-piano"},
    // Chromatic percussion.
    {"celesta", "vibraphone", "tinkle-bell"}, {"glockenspiel", "vibraphone", "tinkle-bell"},
    {"music-box", "kalimba", "vibraphone"}, {"vibraphone"}, {"marimba", "vibraphone"}, {"xylophone", "vibraphone"},
    {"tubular-bells", "tinkle-bell", "vibraphone"}, {"dulcimer", "koto"},
    // Organs, accordions, harmonica: the church organ (all its stops), the reed organ, the accordion,
    // the harmonica and the bandoneón (the tango accordion) are their own, as are the drawbar organs
    // (the tonewheel organ); should one not be built, the calliope's pipes stand in.
    {"drawbar-organ", "lead-calliope"}, {"percussive-organ", "lead-calliope"}, {"rock-organ", "lead-calliope"},
    {"organ-plan", "organ", "lead-calliope"}, {"reed-organ", "lead-square"}, {"accordion", "lead-square"},
    {"harmonica", "lead-square"}, {"bandoneon", "accordion", "lead-square"},
    // Guitars.
    {"nylon-guitar", "koto"}, {"steel-guitar", "banjo", "koto"}, {"jazz-guitar", "koto"}, {"clean-guitar", "koto"},
    {"muted-guitar", "shamisen", "koto"}, {"overdriven-guitar", "lead-charang", "lead-saw"},
    {"distortion-guitar", "lead-charang", "lead-saw"}, {"guitar-harmonics", "kalimba"},
    // Basses.
    {"double-bass"}, {"electric-bass", "double-bass"}, {"pick-bass", "double-bass"}, {"fretless-bass", "double-bass"},
    {"slap-bass-1"}, {"slap-bass-2"}, {"synth-bass-1"}, {"synth-bass-2"},
    // Strings.
    {"violin", "fiddle"}, {"viola", "fiddle"}, {"cello", "contrabass"}, {"contrabass"},
    {"tremolo-strings", "synth-strings-1"}, {"pizzicato-strings", "double-bass"}, {"harp", "koto"}, {"timpani", "taiko"},
    // Ensembles.
    {"strings", "synth-strings-1"}, {"slow-strings", "synth-strings-2"}, {"synth-strings-1"}, {"synth-strings-2"},
    {"choir", "pad-choir"}, {"voice-oohs", "synth-voice"}, {"synth-voice"}, {"orchestra-hit", "synth-brass-1"},
    // Brass.
    {"trumpet"}, {"trombone"}, {"tuba"}, {"muted-trumpet"}, {"horn"}, {"brass-section", "horn", "trumpet"},
    {"synth-brass-1"}, {"synth-brass-2"},
    // Reeds.
    {"soprano-sax"}, {"alto-sax"}, {"tenor-sax"}, {"baritone-sax"}, {"oboe"}, {"english-horn"}, {"bassoon"}, {"clarinet"},
    // Pipes.
    {"piccolo"}, {"flute"}, {"recorder"}, {"panflute"}, {"bottle"}, {"shakuhachi"}, {"whistle"}, {"ocarina"},
    // Synth leads and pads.
    {"lead-square"}, {"lead-saw"}, {"lead-calliope"}, {"lead-chiff"}, {"lead-charang"}, {"voice-lead", "lead-voice"}, {"lead-fifths"},
    {"lead-bass+lead"}, {"pad-new-age"}, {"pad-warm"}, {"pad-polysynth"}, {"choir-pad", "pad-choir"}, {"pad-bowed"},
    {"pad-metallic"}, {"pad-halo"}, {"pad-sweep"},
    // Synth effects.
    {"fx-rain", "pad-new-age"}, {"fx-soundtrack", "pad-warm"}, {"fx-crystal"}, {"fx-atmosphere", "pad-halo"},
    {"fx-brightness", "pad-metallic"}, {"fx-goblins", "pad-sweep"}, {"fx-echoes", "pad-halo"}, {"fx-sci-fi"},
    // Ethnic.
    {"sitar"}, {"banjo"}, {"shamisen"}, {"koto"}, {"kalimba"}, {"bagpipe"}, {"fiddle"}, {"shehnai"},
    // Percussive.
    {"tinkle-bell"}, {"agogo"}, {"steel-drums"}, {"woodblock"}, {"taiko"}, {"melodic-tom"}, {"synth-drum"},
    {"reverse-cymbal"},
    // Sound effects.
    {"fret-noise"}, {"breath-noise"}, {"seashore"}, {"bird-tweet"}, {"telephone"}, {"helicopter"}, {"applause"},
    {"gunshot"},
};

// -reinstrument's rules: (from, to).
std::vector<std::pair<std::string, const Instrument*>> gReinstrument;
// (a rule's transposition, TO:N semitones, for the lead singer: "flute=voice-lead:-12"; kNoShift: the singer's own choice)
std::vector<int> gReinstrumentShift;
std::vector<std::string> gReinstrumentVoice;  // (... and its voice, TO:soprano; empty: the singer's own choice)
// (a jazz trio's file, a piano and an upright bass: its GM 36 is the upright, not a fretless:
// research/fretless_bass.md 5, 8.4; the user's decision of 2026-11-16)
bool gJazzUpright = false;
// (an orchestra's file: its winds, brass, timpani or harp (two parts or more) with bowed strings, not jazz or pop:
// PJ_ORCH_FLUTE_DB)
bool gOrchestraFile = false;
bool gOrchestralPiece = false;  // (an orchestra's winds, brass, timpani or harp, two parts of them or more; not jazz, not pop)
// (each channel whose level the file rides with its expression, CC 11, while its notes sound: PJ_EXPR_PLAYED)
bool gExprRides[16] = {};
// (a jazz trio's file: pianos, an upright bass and the drums, nothing else)
bool gJazzTrio = false;

// (the director's choice for a Baroque piece: the flute is the one-keyed Baroque flute)
const Instrument* gBaroqueFlute = nullptr;

// The recorder player's instruments (src/recorders.h): once chosen, the part's notes are put on
// programs the file does not use, one for each of the recorders.
const Instrument* gRecorderSlot[128] = {};

const Instrument* forProgram(int prog) {
  if (const Instrument* rec = gRecorderSlot[prog & 127]) return rec;
  const Instrument* in = nullptr;
  for (const char* nm : kGm[prog & 127])
    if (nm && !in) in = findInstrument(nm);
  if (gBaroqueFlute && in && std::strcmp(in->name, "flute") == 0) in = gBaroqueFlute;
  if (gJazzUpright && (prog & 127) == 35)
    if (const Instrument* db = findInstrument("double-bass")) in = db;
  for (const auto& [from, to] : gReinstrument)
    if (from == "*" || (in && (from == in->name || from == in->family))) return to;
  return in;
}

// The transposition -reinstrument gave the part of program prog (kNoShift: none given), and the voice.
int reinstrumentShift(int prog, std::string* voice) {
  const Instrument* in = nullptr;
  for (const char* nm : kGm[prog & 127])
    if (nm && !in) in = findInstrument(nm);
  for (size_t i = 0; i < gReinstrument.size(); ++i) {
    const std::string& from = gReinstrument[i].first;
    if (from == "*" || (in && (from == in->name || from == in->family))) {
      *voice = gReinstrumentVoice[i];
      return gReinstrumentShift[i];
    }
  }
  return kNoShift;
}

// (an instrument of the Tonewheel family: all of a file's join one organ)
bool isTonewheel(const Instrument* in) { return in && std::strcmp(in->family, "tonewheel") == 0; }

// Whether -reinstrument put `now` in the place of program prog's own instrument.
bool reinstrumented(int prog, const Instrument* now) {
  if (gRecorderSlot[prog & 127]) return false;
  const Instrument* in = nullptr;
  for (const char* nm : kGm[prog & 127])
    if (nm && !in) in = findInstrument(nm);
  return in && std::strcmp(in->name, now->name) != 0;
}

// (the file's own program a Tonewheel, before -reinstrument: its sustain pedal and mod wheel are the
// Rotary's switch; a piano's or a lead's reinstrumented onto the organ are its damper and its
// vibrato, nothing on a Tonewheel)
bool fileTonewheel(int prog) {
  for (const char* nm : kGm[prog & 127])
    if (nm)
      if (const Instrument* in = findInstrument(nm)) return isTonewheel(in);
  return false;
}

}  // namespace playsong

// -inst's list: the instruments in General MIDI's order, in its groups of eight programs, each
// with its program number; then those no program reaches.
std::string instrumentList() {
  static const char* const kGroups[16] = {
      "Piano", "Chromatic percussion", "Organ", "Guitar", "Bass", "Strings", "Ensemble", "Brass",
      "Reed", "Pipe", "Synth lead", "Synth pad", "Synth effects", "Ethnic", "Percussive", "Sound effects"};
  std::string out = "General MIDI programs (-play's; a program not built: who plays it instead)\n";
  std::set<std::string> listed;
  auto wrap = [&](const std::vector<std::string>& items) {
    std::string line = "   ";
    for (size_t i = 0; i < items.size(); ++i) {
      const std::string it = items[i] + (i + 1 < items.size() ? "," : "");
      if (line.size() + 1 + it.size() > 100) { out += line + "\n"; line = "   "; }
      line += " " + it;
    }
    out += line + "\n";
  };
  for (int g = 0; g < 16; ++g) {
    out += std::string("  ") + kGroups[g] + " (" + std::to_string(8 * g + 1) + "-" + std::to_string(8 * g + 8) + ")\n";
    std::vector<std::string> items;
    for (int p = 8 * g; p < 8 * g + 8; ++p) {
      std::string it = std::to_string(p + 1) + " " + kGm[p][0];
      const Instrument* in = nullptr;
      for (const char* nm : kGm[p])
        if (nm && !in) in = findInstrument(nm);
      if (in) listed.insert(in->name);
      if (!in) it += " (not built)";
      else if (std::strcmp(in->name, kGm[p][0]) != 0) it += std::string(" (not built: ") + in->name + ")";
      else if (p > 0 && std::strcmp(kGm[p][0], kGm[p - 1][0]) == 0) it = std::to_string(p + 1) + " (" + kGm[p][0] + " again)";
      items.push_back(it);
    }
    wrap(items);
  }
  // The rest, by family, in the order they were built.
  const std::string all = instrumentNames();
  std::vector<std::pair<std::string, std::vector<std::string>>> fams;
  for (size_t at = 0; at < all.size();) {
    const size_t e = std::min(all.find(", ", at), all.size());
    const std::string nm = all.substr(at, e - at);
    at = e + 2;
    if (listed.count(nm)) continue;
    const Instrument* in = findInstrument(nm);
    const std::string fam = in && in->family && *in->family ? in->family : "other";
    auto it = std::find_if(fams.begin(), fams.end(), [&](const auto& f) { return f.first == fam; });
    if (it == fams.end()) { fams.push_back({fam, {}}); it = fams.end() - 1; }
    it->second.push_back(nm);
  }
  out += "Not a General MIDI program of their own (the drum kit's on channel 10, variants, single stops)\n";
  for (const auto& f : fams) {
    out += "  " + f.first + "\n";
    wrap(f.second);
  }
  return out;
}

int playsong::gPlayTranspose = 0;
void setPlayTranspose(int semitones) { gPlayTranspose = semitones; }

std::vector<std::string> playsong::gOnly;  // (-only: the instruments heard)
bool playsong::gOnlySkip = false;          // (-onlyskip: ... from just before the first of their notes)
void setOnly(const std::string& list, bool skip) {
  gOnlySkip = skip;
  gOnly.clear();
  for (size_t at = 0; at <= list.size();) {
    const size_t e = std::min(list.find(',', at), list.size());
    if (e > at) gOnly.push_back(list.substr(at, e - at));
    at = e + 1;
  }
}
bool playsong::gPianist = false;
void setPianist(bool on) { gPianist = on; }
double playsong::gPlayVolumeDb = 0;
void setPlayVolume(double dB) { gPlayVolumeDb = dB; }
double playsong::gPlayStart = 0;
void setPlayStart(double seconds) { gPlayStart = std::max(seconds, 0.0); }

namespace playsong {

// -pianist: each channel played wholly by a piano with dampers (the grand, the bright, the upright,
// the honky-tonk, the electric grand (Phrasing.md 3.1 item 11; PJ_PIANIST_EGRAND, 1): not the dulcimer, the
// harpsichord, the tine and reed electric pianos) pedalled by a plan from
// its notes (src/pianoplan.h); the file's own sustain pedal on that channel set aside, the plan's
// put among the events, to go the same way.
void planPianists(Song& song, bool baroque, bool keepMarked) {
  int prog[16] = {}, pianoN[16] = {}, otherN[16] = {};
  const Instrument* inst[16] = {};
  for (const Event& e : song.ev) {
    const int ch = e.status & 15, kind = e.status & 0xf0;
    if (kind == 0xc0) prog[ch] = e.a;
    if (kind != 0x90 || e.b == 0 || ch == 9) continue;
    const Instrument* in = forProgram(prog[ch]);
    static const bool kEgrand = knob("PJ_PIANIST_EGRAND", 1) > 0;
    if (in && ((grandPiano(*in) && std::strcmp(in->name, "dulcimer") != 0) || (kEgrand && electricGrand(*in)))) {
      ++pianoN[ch];
      inst[ch] = in;
    } else ++otherN[ch];
  }
  const double qpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
  // Where the band's bass walks, by the four-bar section: a note on most beats, few between them, moving (planPedal's own test of
  // a left hand). PJ_PIANIST_BAND 0: the pianist does not hear it, as before.
  static const bool kBand = knob("PJ_PIANIST_BAND", 1) > 0;
  std::vector<char> walked;
  if (kBand) {
    struct Low { int n = 0, beats = 0, moves = 0; };
    std::vector<Low> low;
    int pg[16] = {}, key = -1;
    long last = -1;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || e.skip || ch == 9 || pg[ch] < 32 || pg[ch] > 39) continue;
      const double b = double(e.tick) / song.div;
      const size_t s = size_t(b / (4 * qpb));
      if (s > 100000) break;
      if (low.size() <= s) low.resize(s + 1);
      const long q = long(std::floor(b + 0.2));
      ++low[s].n;
      low[s].beats += q != last;
      low[s].moves += key >= 0 && key != e.a;
      last = q;
      key = e.a;
    }
    for (const Low& l : low) walked.push_back(l.beats >= 0.6 * 4 * qpb && l.n - l.beats <= 0.4 * l.n && l.moves >= 0.6 * l.n);
  }
  std::vector<Event> add;
  bool any = false;
  for (int ch = 0; ch < 16; ++ch) {
    if (!pianoN[ch] || otherN[ch]) continue;
    std::vector<PianoNote> notes;
    std::map<int, std::vector<size_t>> open;  // key -> its notes held (in notes)
    int own = 0;
    for (const Event& e : song.ev) {
      if ((e.status & 15) != ch) continue;
      const int kind = e.status & 0xf0;
      if (kind == 0xb0 && e.a == 64) ++own;
      if (kind == 0x90 && e.b > 0) {
        open[e.a].push_back(notes.size());
        notes.push_back({e.t, e.t, double(e.tick) / song.div, long(e.tick), e.a, e.b});
      } else if ((kind == 0x80 || kind == 0x90) && !open[e.a].empty()) {
        notes[open[e.a].front()].off = e.t;
        open[e.a].erase(open[e.a].begin());
      }
    }
    for (auto& [k, v] : open)
      for (size_t i : v) notes[i].off = song.ev.back().t;
    if (keepMarked && own) {  // (a score's own pedal marks: played as written)
      std::fprintf(stderr, "  (channel %d: the score's own %d pedal marks played)\n", ch + 1, own);
      continue;
    }
    char who[64];
    std::snprintf(who, sizeof who, "channel %d (%s)", ch + 1, inst[ch]->name);
    // (the electric grand's dampers on its short strings, the wound bass's lossy (src/electricgrand.cc): a bass
    // under C3 cleared in the middle's 60 ms, -13..-20 dB by 120 ms as the middle's, where the grand's needs 120)
    static const double kEgrandClear = knob("PJ_PIANIST_EGRANDCLEAR", 0.06);
    const PianoPedalPlan plan = planPedal(notes, qpb, baroque, 1 + ch, who, electricGrand(*inst[ch]) ? kEgrandClear : 0.12, &walked);
    std::fprintf(stderr, "%s", plan.summary.c_str());
    if (own) std::fprintf(stderr, "  (the file's own %d sustain-pedal events on it set aside)\n", own);
    const int logLevel = std::getenv("PJ_PIANIST_LOG") ? std::atoi(std::getenv("PJ_PIANIST_LOG")) : 0;
    if (logLevel > 0)
      for (const std::string& l : plan.log) std::fprintf(stderr, "  pianist ch %d: %s\n", ch + 1, l.c_str());
    if (logLevel > 1)  // (2: every pedal event, for a comparison with a pianist's)
      for (const PedalChange& c : plan.changes) std::fprintf(stderr, "  pianist ch %d: pedal %.4f %s\n", ch + 1, c.t, c.down ? "down" : "up");
    song.ev.erase(std::remove_if(song.ev.begin(), song.ev.end(),
                                 [&](const Event& e) { return (e.status & 15) == ch && (e.status & 0xf0) == 0xb0 && e.a == 64; }),
                  song.ev.end());
    for (const PedalChange& c : plan.changes) {
      Event e{std::max(0.0, c.t), 0, uint8_t(0xb0 | ch), 64, uint8_t(c.down ? 127 : 0)};
      e.tick = uint64_t(c.tick);
      add.push_back(e);
    }
    any = true;
  }
  if (!any) {
    if (!keepMarked) std::fprintf(stderr, "pianist: no part played by a piano with dampers\n");
    return;
  }
  song.ev.insert(song.ev.end(), add.begin(), add.end());
  std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
}

// A score's pianist's hands (the owner, 2026-12-06, of Faure's Vocalise-etude: "a real pianist wouldn't play like the
// notes are played ... like a machine"): a chord's notes as written fall together to the microsecond, a pianist's do
// not. The melody's note, the chord's top where it is played louder than the rest (the voicing), sounds ahead of the
// others: the "melody lead", 20 to 30 ms in Palmer's and Repp's pianists and growing with how much louder it is
// played (most of it the louder hammer's quicker flight, which the grand does not model): here 5 ms + 1 ms a velocity step over the rest's mean, at
// most PJ_HANDS_LEAD (25 ms). Every other note of a chord a few ms early or late (the fingers' scatter: "tens of ms",
// less in a professional's: sd PJ_HANDS_SCATTER, 5 ms, at most 12). Only on a score's piano channels (a played
// file has its own); the note-offs stay. PJ_HANDS=0: as written.
// A harpsichordist's hands on the two manuals (the owner, 2026-12-18: "hands (or accompaniment / melody) to be separated
// and accompaniment to be played on lower manual and melody on higher, or solos on higher"): each harpsichord note-on
// told to the melody's hand (1) or the accompaniment's (0). By the file's tracks where the part has two of fair size
// (each 15 % of its notes or more: the higher in the mean the melody's); else by the skyline: the top note of each
// onset the melody's, the rest the accompaniment's, and a lone note an octave or more under the melody as it has gone
// lately (a leaky mean, 2 s) the accompaniment's too. A part that is one line (under 10 % accompaniment) keeps -1.
// HarpsichordPlayer::setHand takes it; PJ_HPSI_HANDS=0: none.
void harpsichordHands(Song& song) {
  if (knob("PJ_HPSI_HANDS", 1) == 0) return;
  int prog[16] = {};
  std::vector<size_t> on[16];
  for (size_t i = 0; i < song.ev.size(); ++i) {
    const Event& e = song.ev[i];
    const int ch = e.status & 15, k = e.status & 0xf0;
    if (k == 0xc0) prog[ch] = e.a;
    if (k != 0x90 || e.b == 0 || ch == 9 || e.skip) continue;
    const Instrument* in = forProgram(prog[ch]);
    if (in && harpsichord(*in)) on[ch].push_back(i);
  }
  for (int ch = 0; ch < 16; ++ch) {
    std::vector<size_t>& v = on[ch];
    if (v.size() < 8) continue;
    std::map<int, std::pair<size_t, double>> tracks;  // track -> notes, pitch sum
    for (size_t i : v) { auto& t = tracks[song.ev[i].track]; ++t.first; t.second += song.ev[i].a; }
    std::vector<std::pair<double, int>> fair;  // (mean pitch, track)
    for (const auto& [tr, t] : tracks)
      if (t.first >= 0.15 * double(v.size())) fair.push_back({t.second / double(t.first), tr});
    std::vector<int8_t> hand(v.size(), 0);
    if (fair.size() >= 2) {
      const int top = std::max_element(fair.begin(), fair.end())->second;
      for (size_t j = 0; j < v.size(); ++j) hand[j] = song.ev[v[j]].track == top ? 1 : 0;
    } else {
      double mel = -1, lastT = 0;
      for (size_t j = 0; j < v.size();) {
        size_t e = j;
        while (e < v.size() && song.ev[v[e]].tick == song.ev[v[j]].tick) ++e;
        size_t top = j;
        for (size_t q = j; q < e; ++q)
          if (song.ev[v[q]].a > song.ev[v[top]].a) top = q;
        const double t = song.ev[v[j]].t, p = song.ev[v[top]].a;
        const bool lone = e - j == 1 && mel >= 0 && p <= mel - 12;
        for (size_t q = j; q < e; ++q) hand[q] = (q == top && !lone) ? 1 : 0;
        if (!lone) mel = mel < 0 ? p : mel + (1 - std::exp(-(t - lastT) / 2.0)) * (p - mel), lastT = t;
        j = e;
      }
    }
    size_t acc = 0;
    for (int8_t h : hand) acc += h == 0;
    if (acc < 0.10 * double(v.size())) continue;
    for (size_t j = 0; j < v.size(); ++j) song.ev[v[j]].hand = hand[j];
    std::fprintf(stderr, "  (the harpsichord, channel %d: its hands on two manuals, %zu notes the melody's, %zu the accompaniment's, by %s)\n",
                 ch + 1, v.size() - acc, acc, fair.size() >= 2 ? "its tracks" : "the skyline");
  }
}

void pianoHands(Song& song) {
  static const bool kOn = knob("PJ_HANDS", 1) > 0;
  static const double kLead = knob("PJ_HANDS_LEAD", 25) * 1e-3, kScatter = knob("PJ_HANDS_SCATTER", 5) * 1e-3;
  if (!kOn) return;
  int prog[16] = {};
  std::map<std::pair<int, uint64_t>, std::vector<size_t>> at;  // (channel, tick) -> its note-ons
  for (size_t i = 0; i < song.ev.size(); ++i) {
    const Event& e = song.ev[i];
    const int ch = e.status & 15, k = e.status & 0xf0;
    if (k == 0xc0) prog[ch] = e.a;
    if (k != 0x90 || e.b == 0 || ch == 9 || e.skip) continue;
    const Instrument* in = forProgram(prog[ch]);
    if (!in || !grandPiano(*in)) continue;
    at[{ch, e.tick}].push_back(i);
  }
  Rng rng[16];
  for (int ch = 0; ch < 16; ++ch) rng[ch] = Rng(streamSeed(Stream::kPianoHands, uint32_t(ch)));
  int led = 0, spread = 0;
  double leadSum = 0;
  for (auto& [key, v] : at) {
    if (v.size() < 2) continue;
    Rng& r = rng[key.first];
    size_t top = v[0];
    double mean = 0;
    for (size_t i : v) {
      if (song.ev[i].a > song.ev[top].a) top = i;
      mean += song.ev[i].b;
    }
    mean = (mean - song.ev[top].b) / double(v.size() - 1);
    const double over = song.ev[top].b - mean;
    for (size_t i : v) {
      double d;
      if (i == top && over > 0.5) {
        d = -std::min(kLead, 5e-3 + 1e-3 * over);
        ++led;
        leadSum += d;
      } else {
        const double g = std::sqrt(-2 * std::log(std::max(1e-12, r.unit()))) * std::cos(2 * M_PI * r.unit());
        d = std::clamp(kScatter * g, -12e-3, 12e-3);
        ++spread;
      }
      const double was = song.ev[i].t, now = std::max(0.0, was + d);
      // (the key's note-off before it as written, held to this beat (legato, a repeated note): kept before it)
      if (now < was)
        for (size_t j = i; j-- > 0 && song.ev[j].t >= now - 0.05;) {
          const Event& o = song.ev[j];
          if ((o.status & 15) == key.first && o.a == song.ev[i].a && ((o.status & 0xf0) == 0x80 || ((o.status & 0xf0) == 0x90 && o.b == 0)) && o.t >= now)
            song.ev[j].t = std::max(0.0, now - 1e-3);
        }
      song.ev[i].t = now;
    }
  }
  if (led + spread)
    std::fprintf(stderr, "  (the pianist's hands: %d chords' melody notes ahead, %.1f ms on average; %d other notes scattered, sd %.0f ms)\n", led,
                 led ? -1e3 * leadSum / led : 0.0, spread, kScatter * 1e3);
  std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
}

// The vibraphone's pedal, planned from its notes (Phrasing.md 3.1 item 9; PJ_VIB_PEDAL, 1) where the file has none of
// its own on the channel: without it every bar let go is damped at once (dry). The pianist's plan (src/pianoplan.h)
// gives the times, as a vibist pedals much as a pianist does: down through a harmony, up and down again where it
// changes (legato changes), up over the rests and the end. Each span the pedal is down is pressed fully where its
// notes are the harmony's, and half (CC 64 at 64: the bar's felt touching, a let-go bar ringing ~1 s instead of
// several) where a quarter or more of its notes are passing tones: short (under 0.3 s) and not among the span's
// long notes' pitch classes (a run over a held chord would smear).
// A part's median key (its channel's notes while the channel's program is `prog`; -1: none): GM 88, the bass and
// lead, is a lead where it plays above the bass's register (Money for Nothing's intro: median C5).
int partMedianKey(const Song& song, int ch, int prog) {
  int prg[16] = {};
  std::vector<int> keys;
  for (const Event& e : song.ev) {
    const int k = e.status & 0xf0, c = e.status & 15;
    if (k == 0xc0) prg[c] = e.a;
    if (c == ch && prg[c] == prog && k == 0x90 && e.b > 0) keys.push_back(e.a);
  }
  if (keys.empty()) return -1;
  std::nth_element(keys.begin(), keys.begin() + keys.size() / 2, keys.end());
  return keys[keys.size() / 2];
}

// The median velocity of a part's keys (its channel's, while the channel's program is the part's).
int partMedianVel(const Song& song, int ch, int prog) {
  int prg[16] = {};
  std::vector<int> v;
  for (const Event& e : song.ev) {
    const int k = e.status & 0xf0, c = e.status & 15;
    if (k == 0xc0) prg[c] = e.a;
    if (c == ch && prg[c] == prog && k == 0x90 && e.b > 0) v.push_back(e.b);
  }
  if (v.empty()) return 0;
  std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
  return v[v.size() / 2];
}

// A part sung or played one note at a time (at most a tenth of its onsets chords, 40 ms together): a soloist's.
bool partIsLine(const Song& song, int ch, int prog, double most) {  // (most: notes an onset)
  int prg[16] = {}, notes = 0, onsets = 0;
  double last = -1;
  for (const Event& e : song.ev) {
    const int k = e.status & 0xf0, c = e.status & 15;
    if (k == 0xc0) prg[c] = e.a;
    if (c != ch || prg[c] != prog || k != 0x90 || e.b == 0) continue;
    ++notes;
    if (last < 0 || e.t - last > 0.04) ++onsets;
    last = e.t;
  }
  return notes > 0 && notes <= most * onsets;
}
// A synth lead's program that plays chords, mostly three keys or more at an onset (a line in two voices or in octaves still a
// soloist's): in the floating parts' room, not turned as a singer. PJ_LEAD_CHORDS=0: a soloist by its program alone, as before.
bool leadPlaysChords(const Song& song, int ch, int prog) {
  static const bool kChords = knob("PJ_LEAD_CHORDS", 1) > 0;
  return kChords && !partIsLine(song, ch, prog, 2.2);
}

// An instrument's own release, heard dry (s for 60 dB: from 6 dB under its level at the key's release to 36 under,
// x 2): a G4 at 90 held 0.6 s, let go, followed 2.5 s. A synthesizer's release may outlast a small room's
// reverberation and hide it (the saw lead's ~1.1 s against the 2.5-times room's 0.76 s: the owner, 2026-12-05,
// "lead saw feels like it doesn't get the reverb"). Once per instrument; 2.5 s and more: never falls that far.
double ownReleaseT60(const Instrument& inst) {
  static std::map<std::string, double> seen;
  if (auto it = seen.find(inst.name); it != seen.end()) return it->second;
  Voice v(inst);
  v.seed(Ensemble::takeVoices(1));  // (a voice of this render's own)
  constexpr int kFs = 48000, kB = 64;
  std::vector<float> x(size_t(kFs * 31 / 10));
  v.player().noteOn(67, 90);
  const int off = kFs * 6 / 10;
  for (int j = 0; j < int(x.size()); j += kB) {
    if (j == off) v.player().noteOff(67);
    v.render(x.data() + j, std::min(kB, int(x.size()) - j));
  }
  auto level = [&](int at) {  // (dB over 20 ms)
    double e = 0;
    for (int i = at; i < at + kFs / 50 && i < int(x.size()); ++i) e += double(x[i]) * x[i];
    return 10 * std::log10(e / (kFs / 50) + 1e-30);
  };
  const double l0 = level(off - kFs / 50);
  int a = -1, b = -1;
  for (int at = off; at + kFs / 50 <= int(x.size()); at += kFs / 200) {
    const double l = level(at);
    if (a < 0 && l < l0 - 6) a = at;
    if (a >= 0 && l < l0 - 36) { b = at; break; }
  }
  const double t60 = a < 0 ? 0.0 : b < 0 ? 2.5 : std::min(2.5, 2.0 * (b - a) / double(kFs));
  seen[inst.name] = t60;
  return t60;
}

void planVibes(Song& song) {
  static const bool kOn = knob("PJ_VIB_PEDAL", 1) > 0;
  if (!kOn) return;
  int prog[16] = {}, n[16] = {}, own[16] = {}, other[16] = {};
  for (const Event& e : song.ev) {
    const int ch = e.status & 15, kind = e.status & 0xf0;
    if (kind == 0xc0) prog[ch] = e.a;
    if (ch == 9) continue;
    if (kind == 0xb0 && e.a == 64) ++own[ch];
    if (kind != 0x90 || e.b == 0) continue;
    const Instrument* in = forProgram(prog[ch]);
    if (in && std::strncmp(in->name, "vibraphone", 10) == 0) ++n[ch];
    else ++other[ch];
  }
  const double qpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
  std::vector<Event> add;
  for (int ch = 0; ch < 16; ++ch) {
    if (n[ch] < 4 || other[ch] || own[ch]) continue;
    std::vector<PianoNote> notes;
    std::map<int, std::vector<size_t>> open;
    for (const Event& e : song.ev) {
      if ((e.status & 15) != ch || e.skip) continue;
      const int kind = e.status & 0xf0;
      if (kind == 0x90 && e.b > 0) {
        open[e.a].push_back(notes.size());
        notes.push_back({e.t, e.t, double(e.tick) / song.div, long(e.tick), e.a, e.b});
      } else if ((kind == 0x80 || kind == 0x90) && !open[e.a].empty()) {
        notes[open[e.a].front()].off = e.t;
        open[e.a].erase(open[e.a].begin());
      }
    }
    for (auto& [k, v] : open)
      for (size_t i : v) notes[i].off = song.ev.back().t;
    char who[64];
    std::snprintf(who, sizeof who, "channel %d (vibraphone)", ch + 1);
    // (never read as Baroque: the vibraphone is a 20th-century instrument, its players pedal by the harmony)
    const PianoPedalPlan plan = planPedal(notes, qpb, false, 101 + ch, who);
    int full = 0, half = 0;
    for (size_t c = 0; c < plan.changes.size(); ++c) {
      const PedalChange& pc = plan.changes[c];
      int value = 0;
      if (pc.down) {
        const double to = c + 1 < plan.changes.size() ? plan.changes[c + 1].t : 1e30;
        bool longPc[12] = {};
        int in = 0, passing = 0;
        for (const PianoNote& x : notes)
          if (x.on >= pc.t - 0.05 && x.on < to && x.off - x.on >= 0.3) longPc[x.pitch % 12] = true;
        for (const PianoNote& x : notes)
          if (x.on >= pc.t - 0.05 && x.on < to) {
            ++in;
            passing += x.off - x.on < 0.3 && !longPc[x.pitch % 12];
          }
        value = in > 0 && passing >= 0.25 * in ? 64 : 127;
        (value == 127 ? full : half) += 1;
      }
      Event e{std::max(0.0, pc.t), 0, uint8_t(0xb0 | ch), 64, uint8_t(value)};
      e.tick = uint64_t(pc.tick);
      add.push_back(e);
    }
    std::fprintf(stderr, "  (the vibraphone on channel %d pedalled from its notes: %d legato changes, %d lifts; %d spans fully down, %d half over passing tones; the pedal down %.0f %% of the time)\n",
                 ch + 1, plan.legato, plan.lifts, full, half, 100 * plan.downShare);
    if (std::getenv("PJ_VIB_PEDAL_LOG")) {
      std::fprintf(stderr, "%s", plan.summary.c_str());
      for (const std::string& l : plan.log) std::fprintf(stderr, "  vibist ch %d: %s\n", ch + 1, l.c_str());
    }
    if (std::getenv("PJ_VIB_PEDAL_LOG"))
      for (const Event& e : add)
        if ((e.status & 15) == ch) std::fprintf(stderr, "  vibpedal %.4f %d\n", e.t, e.b);
  }
  if (add.empty()) return;
  song.ev.insert(song.ev.end(), add.begin(), add.end());
  std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
}

}  // namespace playsong

bool setReinstrument(const std::string& spec) {
  gReinstrument.clear();
  gReinstrumentShift.clear();
  gReinstrumentVoice.clear();
  for (size_t at = 0; at <= spec.size();) {
    const size_t e = std::min(spec.find(',', at), spec.size());
    const std::string rule = spec.substr(at, e - at);
    at = e + 1;
    if (rule.empty()) continue;
    const size_t eq = rule.find('=');
    if (eq == std::string::npos) {
      std::fprintf(stderr, "-reinstrument: %s: want FROM=TO\n", rule.c_str());
      return false;
    }
    const std::string from = rule.substr(0, eq);
    std::string to = rule.substr(eq + 1);
    // (TO:N: transposed N semitones; TO:VOICE: the lead singer's voice; both: voice-lead:tenor:-12)
    int shift = kNoShift;
    std::string voiceName, outName;  // (outName: an electric piano's output, electric-piano-1:leslie)
    for (size_t colon = to.rfind(':'); colon != std::string::npos; colon = to.rfind(':')) {
      const std::string part = to.substr(colon + 1);
      char* endp = nullptr;
      const long v = std::strtol(part.c_str(), &endp, 10);
      if (!part.empty() && !*endp) {
        if (v < -60 || v > 60) {
          std::fprintf(stderr, "-reinstrument: %s: a transposition of -60 .. 60 semitones\n", rule.c_str());
          return false;
        }
        shift = int(v);
      } else if (isKeysOutput(part)) {
        outName = part;
      } else {
        JazzSinger probe;
        if (!probe.setVoice(part)) {
          std::fprintf(stderr, "-reinstrument: %s: want TO:SEMITONES, TO:VOICE or an electric piano's TO:OUTPUT (preamp, suitcase, di, combo, leslie; voices: profondo, bass, baritone, tenor, countertenor, contralto, mezzo, soprano, coloratura)\n",
                       rule.c_str());
          return false;
        }
        voiceName = part;
      }
      to = to.substr(0, colon);
    }
    if (to == "organ") to = "organ-plan";  // (the church organ by its plan)
    const Instrument* in = findInstrument(to.c_str());
    if (!in) {
      std::fprintf(stderr, "-reinstrument: no instrument %s\n", to.c_str());
      return false;
    }
    if ((shift != kNoShift || !voiceName.empty()) && std::strcmp(in->name, "voice-lead") != 0) {
      std::fprintf(stderr, "-reinstrument: %s: only voice-lead takes a transposition or a voice so far\n", rule.c_str());
      return false;
    }
    if (!outName.empty()) {
      if (!setKeysOutput(*in, outName)) {
        std::fprintf(stderr, "-reinstrument: %s: %s\n", rule.c_str(), keysOutputHelp());
        return false;
      }
      std::fprintf(stderr, "  reinstrumented: %s's output: %s\n", in->name, outName.c_str());
    }
    gReinstrument.push_back({from, in});
    gReinstrumentShift.push_back(shift);
    gReinstrumentVoice.push_back(voiceName);
    if (shift != kNoShift) std::fprintf(stderr, "  reinstrumented: %s on %s, %+d semitones\n", from.c_str(), in->name, shift);
    else std::fprintf(stderr, "  reinstrumented: %s on %s\n", from.c_str(), in->name);
  }
  return true;
}

// The lines playing with the church organ (src/organplan.h: is it their continuo, and how large are they).
OrganCompany playsong::organCompany(const Song& song) {
  OrganCompany c;
  std::map<int, std::pair<int, uint64_t>> on;  // channel * 128 + key -> (kind, tick)
  int progs[16] = {};
  for (const Event& e : song.ev) {
    const int ech = e.status & 15, kind = e.status & 0xf0;
    if (kind == 0xc0) progs[ech] = e.a;
    if (kind != 0x90 && kind != 0x80) continue;
    if (ech != 9) {
      const Instrument* in = forProgram(progs[ech]);
      if (in && std::strcmp(in->name, "organ-plan") == 0) continue;
    }
    if (kind == 0x90 && e.b > 0) {
      const int pg = progs[ech];
      on[ech * 128 + e.a] = {ech == 9 || pg == 47 ? 2 : pg >= 56 && pg <= 63 ? 1 : pg >= 52 && pg <= 54 ? 3 : 0, e.tick};
    } else {
      auto it = on.find(ech * 128 + e.a);
      if (it == on.end()) continue;
      c.notes.push_back({long(it->second.second), long(e.tick), ech * 1000 + e.track, it->second.first});
      on.erase(it);
    }
  }
  return c;
}

// A piano part written twice, on the bright piano and on the grand (or on two grands): doubled for a richer sound than the
// synthesizer's one piano had. Ours is rich enough: the grand alone plays it (the owner, 2026-12-01), each note at the velocity
// that gives the level of the two together: their powers added on General MIDI's curve (33.3 log10 v) with the channels' volume and
// expression then; where too many notes would pass 127, the larger velocity and 0.05 of the smaller (the owner's). A note is the
// same if its key is and it begins within 45 ms (an echo comes later). The part is doubled if 80 % of the notes of one channel are
// the other's too, and at least half of those of the channel dropped. The few notes of its own go on, on the grand, from its own
// channel. PJ_PLAY_PIANODOUBLE: 0 plays the file as it is, 2 the simple velocity always. Returns the channels folded and kept (bits).
// (room: the velocities' limit, 127 over the scaling of a hot file to come.)
unsigned playsong::foldDoubledPiano(Song* song, double room, unsigned* keptOut) {
  static const int kOn = int(knob("PJ_PLAY_PIANODOUBLE", 1));
  static const double kWin = knob("PJ_PLAY_PIANODOUBLE_MS", 45) / 1000, kShare = knob("PJ_PLAY_PIANODOUBLE_SHARE", 0.8);
  if (kOn == 0) return 0;
  for (int g : {0, 1}) {  // (the listener's own choice of pianos: -reinstrument)
    const Instrument* in = forProgram(g);
    if (!in || std::strcmp(in->name, g ? "bright-piano" : "grand-piano") != 0) return 0;
  }
  struct N { size_t on, off; double t; int key, vel, prog; double fader; };
  std::vector<N> notes[16];
  int prog[16] = {};
  double vol[16], expr[16];
  std::fill(vol, vol + 16, 100.0);
  std::fill(expr, expr + 16, 127.0);
  std::map<int, std::vector<size_t>> held;  // channel * 128 + key -> its notes sounding
  for (size_t i = 0; i < song->ev.size(); ++i) {
    const Event& e = song->ev[i];
    const int ch = e.status & 15, kind = e.status & 0xf0;
    if (ch == 9) continue;
    if (kind == 0xc0) prog[ch] = e.a;
    if (kind == 0xb0 && e.a == 7) vol[ch] = e.b;
    if (kind == 0xb0 && e.a == 11) expr[ch] = e.b;
    if (kind == 0x90 && e.b > 0) {
      held[ch * 128 + e.a].push_back(notes[ch].size());
      notes[ch].push_back({i, SIZE_MAX, e.t, e.a, e.b, prog[ch], vol[ch] * expr[ch]});
    } else if (kind == 0x80 || kind == 0x90) {
      auto& h = held[ch * 128 + e.a];
      if (!h.empty()) { notes[ch][h.front()].off = i; h.erase(h.begin()); }
    }
  }
  // Each channel's piano notes, and the piano most of them are on (0 the grand, 1 the bright; -1: not a piano's part).
  std::vector<size_t> part[16];
  int piano[16];
  for (int c = 0; c < 16; ++c) {
    int n[2] = {};
    for (size_t k = 0; k < notes[c].size(); ++k)
      if (notes[c][k].prog <= 1) { part[c].push_back(k); ++n[notes[c][k].prog]; }
    piano[c] = part[c].size() < 16 ? -1 : n[1] > n[0];
  }
  // The pairs of notes: each with the nearest not yet taken.
  auto match = [&](int keep, int drop) {
    std::vector<std::pair<size_t, size_t>> m;
    std::vector<size_t> by[128], from(128, 0);
    for (size_t k : part[keep]) by[notes[keep][k].key].push_back(k);
    for (size_t d : part[drop]) {
      const N& x = notes[drop][d];
      const auto& b = by[x.key];
      size_t& f = from[x.key];
      while (f < b.size() && notes[keep][b[f]].t < x.t - kWin) ++f;
      size_t best = SIZE_MAX;
      for (size_t j = f; j < b.size() && notes[keep][b[j]].t <= x.t + kWin; ++j)
        if (best == SIZE_MAX || std::fabs(notes[keep][b[j]].t - x.t) < std::fabs(notes[keep][b[best]].t - x.t)) best = j;
      if (best == SIZE_MAX) continue;
      m.push_back({b[best], d});
      f = best + 1;
    }
    return m;
  };
  struct Pair { int keep, drop; std::vector<std::pair<size_t, size_t>> m; };
  std::vector<Pair> pairs;
  for (int a = 0; a < 16; ++a)
    for (int b = a + 1; b < 16; ++b) {
      if (piano[a] < 0 || piano[b] < 0 || (piano[a] == 1 && piano[b] == 1)) continue;
      int keep = a, drop = b;
      if (piano[a] != piano[b] ? piano[a] == 1 : part[b].size() > part[a].size()) std::swap(keep, drop);
      auto m = match(keep, drop);
      const double inDrop = double(m.size()) / part[drop].size(), inKeep = double(m.size()) / part[keep].size();
      if (m.size() >= 16 && std::max(inDrop, inKeep) >= kShare && inDrop >= 0.5) pairs.push_back({keep, drop, std::move(m)});
    }
  std::stable_sort(pairs.begin(), pairs.end(), [](const Pair& x, const Pair& y) { return x.m.size() > y.m.size(); });
  unsigned folded = 0, kept = 0;
  std::vector<char> gone(song->ev.size(), 0);
  for (const Pair& pr : pairs) {
    if (((folded | kept) >> pr.drop & 1) || (folded >> pr.keep & 1)) continue;
    folded |= 1u << pr.drop;
    kept |= 1u << pr.keep;
    // The dropped one's fader the higher: the grand at it (its velocities are for the tone, not for what the fader lacks).
    std::vector<double> ratio;
    for (const auto& [k, d] : pr.m)
      if (notes[pr.keep][k].fader > 0) ratio.push_back(notes[pr.drop][d].fader / notes[pr.keep][k].fader);
    double up = 1;
    if (!ratio.empty() && part[pr.keep].size() == notes[pr.keep].size()) {
      std::nth_element(ratio.begin(), ratio.begin() + ratio.size() / 2, ratio.end());
      up = ratio[ratio.size() / 2];
    }
    const bool itsFader = up > 1.05;
    if (itsFader) {
      const double g = std::pow(1 / up, 40 / 33.3);
      std::vector<char> matched(notes[pr.keep].size(), 0);
      for (const auto& [k, d] : pr.m) matched[k] = 1;
      for (size_t k = 0; k < notes[pr.keep].size(); ++k)
        if (!matched[k]) {  // (its own notes as loud as they were)
          Event& e = song->ev[notes[pr.keep][k].on];
          e.b = uint8_t(std::clamp(int(std::lround(e.b * g)), 1, 127));
        }
      const size_t n0 = song->ev.size();
      for (size_t i = 0; i < n0; ++i) {
        Event c = song->ev[i];
        if ((c.status & 0xf0) != 0xb0 || (c.a != 7 && c.a != 11)) continue;
        if ((c.status & 15) == pr.keep) gone[i] = 1;
        if ((c.status & 15) != pr.drop) continue;
        c.status = uint8_t(0xb0 | pr.keep);
        song->ev.push_back(c);
        gone.push_back(0);
      }
    }
    std::vector<double> want;
    int over = 0;
    for (const auto& [k, d] : pr.m) {
      const N &x = notes[pr.keep][k], &y = notes[pr.drop][d];
      // (the other's velocity, as it would sound at the kept one's fader: 40 log10 of it)
      const double f = itsFader ? 1 : x.fader > 0 ? std::pow(y.fader / x.fader, 40 / 33.3) : 0, p = 3.33;
      const double own = itsFader && y.fader > 0 ? std::pow(x.fader / y.fader, 40 / 33.3) : 1;
      want.push_back(std::pow(std::pow(x.vel * own, p) + std::pow(y.vel * f, p), 1 / p));
      over += want.back() > room + 0.5;
    }
    const bool simple = kOn == 2 || over > 0.05 * pr.m.size();
    double was = 0, is = 0;
    for (size_t j = 0; j < pr.m.size(); ++j) {
      const auto& [k, d] = pr.m[j];
      const N &x = notes[pr.keep][k], &y = notes[pr.drop][d];
      const double v = simple ? std::max(x.vel, y.vel) + 0.05 * std::min(x.vel, y.vel) : want[j];
      was += x.vel;
      Event& on = song->ev[x.on];
      on.b = uint8_t(std::clamp(int(std::lround(v)), 1, int(room)));
      is += on.b;
      gone[y.on] = 1;
      if (y.off == SIZE_MAX) continue;
      gone[y.off] = 1;
      // (as long as the longer of the two, to the key's next stroke)
      if (x.off == SIZE_MAX || song->ev[y.off].t <= song->ev[x.off].t) continue;
      bool again = false;
      for (size_t q = k + 1; q < notes[pr.keep].size() && notes[pr.keep][q].t <= song->ev[y.off].t && !again; ++q)
        again = notes[pr.keep][q].key == x.key;
      if (again) continue;
      song->ev[x.off].t = song->ev[y.off].t;
      song->ev[x.off].tick = song->ev[y.off].tick;
    }
    // The pedal, if only the dropped one had it; the place between the two, if each had one place.
    bool pedal = false;
    int pan[2] = {64, 64}, pans[2] = {};
    for (const Event& e : song->ev) {
      const int ch = e.status & 15;
      if ((e.status & 0xf0) != 0xb0 || (ch != pr.keep && ch != pr.drop)) continue;
      if (e.a == 64 && ch == pr.keep) pedal |= e.b >= 64;
      if (e.a == 10 && (pans[ch == pr.drop] == 0 || pan[ch == pr.drop] != e.b)) { pan[ch == pr.drop] = e.b; ++pans[ch == pr.drop]; }
    }
    const bool between = pan[0] != pan[1] && pans[0] <= 1 && pans[1] <= 1 && pans[0] == 1;
    const size_t n0 = song->ev.size();
    for (size_t i = 0; i < n0; ++i) {
      const Event e = song->ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xb0 && e.a == 64 && ch == pr.drop && !pedal) {
        Event c = e;
        c.status = uint8_t(0xb0 | pr.keep);
        song->ev.push_back(c);
        gone.push_back(0);
      }
      if (between && kind == 0xb0 && e.a == 10 && ch == pr.keep) song->ev[i].b = uint8_t((pan[0] + pan[1]) / 2);
      if (kind == 0xc0 && e.a == 1 && ch == pr.drop) song->ev[i].a = 0;  // (its own notes: on the grand)
    }
    std::fprintf(stderr, "  (the piano doubled: channel %d plays %zu of its %zu notes with channel %d, the grand alone plays them: velocity %.0f, was %.0f%s%s)\n",
                 pr.drop + 1, pr.m.size(), part[pr.drop].size(), pr.keep + 1, is / pr.m.size(), was / pr.m.size(),
                 simple ? ", the larger and 0.05 of the smaller" : itsFader ? ", at the other's fader" : "", between ? ", placed between the two" : "");
  }
  *keptOut = kept;
  if (!folded) return 0;
  std::vector<Event> left;
  for (size_t i = 0; i < song->ev.size(); ++i)
    if (!gone[i]) left.push_back(song->ev[i]);
  song->ev.swap(left);
  std::stable_sort(song->ev.begin(), song->ev.end(), [](const Event& a, const Event& b) { return a.tick < b.tick; });
  return folded;
}

// A file whose notes keep their own time off its grid, under one tempo that is not its beat (a
// score played with its rubato in the ticks), and whose velocities say nothing (flat): its beats
// found from its notes (src/beatgrid.h) and every event's tick written again on them, its second
// kept; the tempo map follows the beat, the metre and downbeat found too. Then the director reads
// it as a quantized file and shapes it, the time staying the file's (Phrasing.md 2.5a). PJ_REGRID
// (1; 0: off). Only where the beats explain the notes: two thirds of the starts on a beat or a half,
// third or quarter of one, within 6 % of a beat (a chord spread, a note a little early or late: a
// played file's; PJ_REGRID_FIT 0.65). A start off them keeps its own place between its beats.
void playsong::regridSong(Song& song) {
  if (knob("PJ_REGRID", 1) <= 0 || song.div < 48 || directorOff()) return;  // (-director off: as written)
  const long div = song.div;
  // (the director's own test: the notes on the grid, the velocities, the tempo events)
  std::map<std::pair<int, int>, size_t> open;
  std::vector<GridNote> notes;
  std::vector<uint64_t> ticks;
  std::map<int, int> vel[16];
  int chN[16] = {};
  uint64_t lastTick = 0;
  for (size_t i = 0; i < song.ev.size(); ++i) {
    const Event& e = song.ev[i];
    lastTick = std::max(lastTick, e.tick);
    const int ch = e.status & 15, kind = e.status & 0xf0;
    if (ch == 9 || (kind != 0x80 && kind != 0x90)) continue;
    auto it = open.find({ch, e.a});
    if (it != open.end()) { notes[it->second].dur = e.t - notes[it->second].t; open.erase(it); }
    if (kind == 0x90 && e.b > 0) {
      open[{ch, e.a}] = notes.size();
      notes.push_back({e.t, 0.1, e.a});
      ticks.push_back(e.tick);
      ++vel[ch][e.b];
      ++chN[ch];
    }
  }
  if (notes.size() < 32) return;
  const long tol = std::max(1L, div / 50);
  int onGrid = 0;
  for (uint64_t t : ticks) {
    bool g = false;
    for (long q : {div / 4, div / 3, div / 8}) { const long r = long(t % uint64_t(q)); g |= r <= tol || q - r <= tol; }
    onGrid += g;
  }
  const double quant = double(onGrid) / double(ticks.size());
  bool flat = true;
  for (int c = 0; c < 16; ++c) {
    if (chN[c] < 8) continue;
    std::vector<int> cnt;
    for (auto& [v, k] : vel[c]) cnt.push_back(k);
    std::sort(cnt.rbegin(), cnt.rend());
    int top = 0;
    for (size_t i = 0; i < cnt.size() && i < 3; ++i) top += cnt[i];
    flat &= top >= 0.9 * chN[c];
  }
  const double bars = double(lastTick) / double(song.barTicks > 0 ? song.barTicks : 4 * div);
  if (quant >= 0.9 || !flat || double(song.tempo.size()) > 1 + bars / 4 || song.meters.size() > 1) return;
  double endT = 0;
  for (const Event& e : song.ev) endT = std::max(endT, e.t);
  const int given = song.barTicks > 0 && song.barTicks % div == 0 ? int(song.barTicks / div) : 0;
  const BeatGrid g = findBeats(notes, endT, given);
  static const double kFit = knob("PJ_REGRID_FIT", 0.65);
  if (!g.ok || g.fit < kFit) {
    if (g.ok) std::fprintf(stderr, "  (its beats: not found, %.0f %% of the starts on them)\n", 100 * g.fit);
    return;
  }
  const std::vector<double>& b = g.beats;
  const int m = g.meter;
  // (the first beat's tick: a whole bar's ticks before the first downbeat, a pickup's part of one)
  int shift = ((m - g.first % m) % m);
  if (shift == 0 && b[0] > 0.002) shift = m;
  // The knots (second, tick): every beat, every note start on its division of its beat.
  std::vector<std::pair<double, long>> knot;
  for (size_t k = 0; k < b.size(); ++k) knot.push_back({b[k], long(k + shift) * div});
  std::vector<double> starts;
  for (const GridNote& x : notes) starts.push_back(x.t);
  std::sort(starts.begin(), starts.end());
  starts.erase(std::unique(starts.begin(), starts.end(), [](double a, double c) { return c - a < 1e-6; }), starts.end());
  int snapped = 0;
  {
    size_t k = 0;
    for (double t : starts) {
      while (k + 1 < b.size() && b[k + 1] <= t + 1e-9) ++k;
      if (k + 1 >= b.size()) continue;
      const double len = b[k + 1] - b[k], f = (t - b[k]) / len;
      if (f < 1e-6) continue;  // (a beat: a knot already)
      double s = -1;
      beatgrid::divisionCost(f, &s);
      const long base = long(k + shift) * div;
      long tk = s >= 0 ? base + std::lround(s * div) : base + std::lround(f * div);
      snapped += s >= 0;
      if (s >= 1 - 1e-9) continue;  // (on the next beat: its knot)
      knot.push_back({t, tk});
    }
  }
  std::sort(knot.begin(), knot.end());
  // (strictly onward in both: a start that met another's tick, or a beat's, from where it is)
  std::vector<std::pair<double, long>> kn;
  for (const auto& p : knot) {
    if (!kn.empty() && p.first - kn.back().first < 1e-6) continue;
    if (!kn.empty() && p.second <= kn.back().second) continue;  // (dropped: the line between its neighbours carries it)
    kn.push_back(p);
  }
  if (kn.size() < 4) return;
  // The tempo map through the knots; every event's tick from its second.
  std::vector<Song::Tempo> tm;
  auto lenOf = [&](size_t i) { return (kn[i + 1].first - kn[i].first) * double(div) / double(kn[i + 1].second - kn[i].second); };
  {
    const double l0 = lenOf(0);
    tm.push_back({kn[0].first - double(kn[0].second) / div * l0, 0.0, l0});
    for (size_t i = 1; i + 1 < kn.size(); ++i) {
      const double l = lenOf(i);
      if (std::fabs(l - tm.back().len) > 1e-9) tm.push_back({kn[i].first, double(kn[i].second) / div, l});
    }
  }
  auto tickAt = [&](double t) {
    size_t i = size_t(std::upper_bound(kn.begin(), kn.end(), std::make_pair(t, LONG_MAX)) - kn.begin());
    i = i == 0 ? 0 : i - 1;
    const size_t j = std::min(i, kn.size() - 2);
    const double l = lenOf(j);
    return uint64_t(std::max(0L, kn[j].second + std::lround((t - kn[j].first) / l * div)));
  };
  // (every event's second through the new map: exact at the knots, within a tick elsewhere)
  std::vector<uint64_t> nt(song.ev.size());
  for (size_t i = 0; i < song.ev.size(); ++i) nt[i] = tickAt(song.ev[i].t);
  double moved = 0;  // (the most an event's second through the new map is off its own: a rounded tick's)
  for (size_t i = 0; i < song.ev.size(); ++i) {
    const Event& e = song.ev[i];
    const double bt = double(nt[i]) / div;
    size_t k = 0;
    while (k + 1 < tm.size() && tm[k + 1].beat <= bt) ++k;
    moved = std::max(moved, std::fabs(tm[k].t + (bt - tm[k].beat) * tm[k].len - e.t));
  }
  if (moved > 0.002) {
    std::fprintf(stderr, "  (its beats found, but its events would move %.1f ms: left as written)\n", 1000 * moved);
    return;
  }
  for (size_t i = 0; i < song.ev.size(); ++i) song.ev[i].tick = nt[i];
  song.tempo = tm;
  song.barTicks = long(m) * div;
  song.meters.assign(1, {0, song.barTicks});
  song.compoundSig = -1;  // (its bar found, not written: the director reads the metre from the notes)
  song.regridded = true;
  int onNew = 0;
  for (const Event& e : song.ev) {
    if ((e.status & 0xf0) != 0x90 || e.b == 0 || (e.status & 15) == 9) continue;
    bool gq = false;
    for (long q : {div / 4, div / 3, div / 8}) { const long r = long(e.tick % uint64_t(q)); gq |= r <= tol || q - r <= tol; }
    onNew += gq;
  }
  std::fprintf(stderr, "  its beats found from its notes (Phrasing.md 2.5a): %zu beats, %.0f a minute (from %.0f to %.0f), %d to a bar from %.2f s; "
               "%.0f %% of the starts on a beat or a division of one, %.0f %% on the grid now (%.0f %% before), every event within %.1f ms of its time\n",
               b.size(), 60 / g.period, 60 / [&] { double mx = 0; for (size_t i = 1; i < b.size(); ++i) mx = std::max(mx, b[i] - b[i - 1]); return mx; }(),
               60 / [&] { double mn = 1e9; for (size_t i = 1; i < b.size(); ++i) mn = std::min(mn, b[i] - b[i - 1]); return mn; }(), m, b[size_t(g.first)],
               100 * g.fit, 100.0 * onNew / std::max<size_t>(1, ticks.size()), 100 * quant, 1000 * moved);
  (void)snapped;
}

}  // namespace pajupilli
