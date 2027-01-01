#include <cctype>
#include <cstdlib>
#include <cstring>
#include <tuple>
#include "director.h"
#include "sforzando.h"
#include "bowing.h"
#include "velline.h"
#include "breathplan.h"
#include "volumeline.h"
#include "heard.h"
#include "sing_iberia.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

#include "busylight.h"
#include "joins.h"
#include "knob.h"
#include "rng.h"
#include "stops.h"
#include "streams.h"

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

// Where the drum channel keeps the time: the bars with a stroke for every other beat or more, whatever the drum (a kit, a
// conga, a tambourine). Not the strokes that colour a moment: a kettledrum's, a crash, a gong, those within a roll. (Until
// 2026-12-30 any stroke at all made a drummer: one note of a triangle took a string quartet's rubato from it.)
struct TimeKeeping {
  std::vector<long> strokes;  // (ticks, in order)
  std::vector<char> bars;     // (which bars are kept)
  long bar = 1;
  bool kit = false;           // a quarter of the bars or more: a piece with a drummer
  // Whether the drums keep the time in [from, to) (ticks): in a quarter of its bars or more.
  bool in(long from, long to) const {
    long all = 0, kept = 0;
    for (long b = std::max(0L, from / bar); b * bar < to; ++b) ++all, kept += b < long(bars.size()) && bars[size_t(b)];
    return kept > 0 && 4 * kept >= all;
  }
};
// The notes as they are heard: a roll written out in strokes (four or more on one key, each within 0.14 s of the last: a
// kettledrum's under a chord) one note, from its first stroke to its end. (By its strokes the last chord began at the roll's
// last one, and slowed and held only that.) `rolled`: which are such.
std::vector<DirNote> heardNotes(const DirInput& in, std::vector<char>* rolled) {
  std::map<int, std::vector<size_t>> by;
  for (size_t i = 0; i < in.notes.size(); ++i) by[in.notes[i].ch * 128 + in.notes[i].key].push_back(i);
  std::vector<char> gone(in.notes.size(), 0), roll(in.notes.size(), 0);
  std::vector<DirNote> all = in.notes, out;
  for (const auto& [id, v] : by)
    for (size_t a = 0, b; a < v.size(); a = b) {
      const double near = 0.14 / lenAt(in.tempo, double(all[v[a]].tick) / std::max(1, in.div)) * in.div;
      for (b = a + 1; b < v.size() && all[v[b]].tick - all[v[b - 1]].tick < near;) ++b;
      if (b - a < 4) continue;
      for (size_t k = a + 1; k < b; ++k) gone[v[k]] = 1, all[v[a]].tickOff = std::max(all[v[a]].tickOff, all[v[k]].tickOff);
      roll[v[a]] = 1;
    }
  rolled->clear();
  for (size_t i = 0; i < all.size(); ++i)
    if (!gone[i]) out.push_back(all[i]), rolled->push_back(roll[i]);
  return out;
}

TimeKeeping timeKeeping(const DirInput& in) {
  TimeKeeping k;
  const long div = std::max(1, in.div);
  k.bar = std::max(1L, in.barTicks > 0 ? in.barTicks : 4 * div);
  std::map<int, std::vector<long>> by;
  long end = 0;
  for (const DirNote& x : in.notes) end = std::max(end, x.tickOff);
  for (const auto& [t, key] : in.drums)
    if (key != 0 && key != 49 && key != 52 && key != 55 && key != 57) by[key].push_back(t);
  for (auto& [key, v] : by) {
    std::sort(v.begin(), v.end());
    for (size_t i = 0; i < v.size(); ++i) {
      const double near = 0.1 / lenAt(in.tempo, double(v[i]) / div) * div;  // (0.1 s)
      if (i > 0 && i + 1 < v.size() && v[i] - v[i - 1] < near && v[i + 1] - v[i] < near) continue;  // (within a roll)
      k.strokes.push_back(v[i]);
    }
  }
  std::sort(k.strokes.begin(), k.strokes.end());
  k.strokes.erase(std::unique(k.strokes.begin(), k.strokes.end()), k.strokes.end());
  k.bars.assign(size_t(end / k.bar + 1), 0);
  std::vector<int> here(k.bars.size(), 0);
  for (long t : k.strokes)
    if (t >= 0 && size_t(t / k.bar) < here.size()) ++here[size_t(t / k.bar)];
  long kept = 0;
  for (size_t b = 0; b < here.size(); ++b) kept += k.bars[b] = 2 * here[b] * div >= k.bar;
  k.kit = kept > 0 && 4 * kept >= long(k.bars.size());
  return k;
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

// -rubato: the soloist's own time (gFreeTime; the owner, 2026-12-06: "allowing the director to give full freedom for
// solist to define the tempo and tempo changes as part of the phrasing"): the tempo map is the phrasing's.
bool gFreeTime = false;
void setDirectorRubato(bool on) {
  gFreeTime = on;
  if (on && gMode == 0) gMode = 1;  // (the director acts, unless -director off)
}

bool hintDirectorStyle(const std::string& style) {
  if (gMode == 0) gMode = 1;
  if (gStyle >= 0) return true;
  if (style == "baroque") gStyle = Direction::kBaroque;
  else if (style == "classical") gStyle = Direction::kClassical;
  else if (style == "romantic") gStyle = Direction::kRomantic;
  else return false;
  return true;
}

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

bool baroqueCatalogue(const std::string& path) {
  std::string base = path.substr(path.find_last_of('/') == std::string::npos ? 0 : path.find_last_of('/') + 1);
  for (char& ch : base) ch = char(std::tolower((unsigned char)ch));
  for (const char* cat : {"bwv", "hwv", "twv", "buxwv", "rv"})
    for (size_t at = base.find(cat); at != std::string::npos; at = base.find(cat, at + 1)) {
      size_t k = at + std::strlen(cat);
      while (k < base.size() && (base[k] == ' ' || base[k] == '_' || base[k] == '-' || base[k] == '.')) ++k;
      // (rv not inside a word; the others are no word's ending: "jsbwv532")
      if (k < base.size() && std::isdigit((unsigned char)base[k]) && (std::strcmp(cat, "rv") != 0 || at == 0 || !std::isalpha((unsigned char)base[at - 1])))
        return true;
    }
  return false;
}

bool& jazzPiece() {
  static bool jazz = false;
  return bareOr(jazz);
}

bool& ampedPiece() {
  static bool amped = false;
  return bareOr(amped);
}

bool& rotaryRoom() {
  static bool room = false;
  return room;
}
bool& flamencoPiece() {
  static bool flamenco = false;
  return bareOr(flamenco);
}
bool& folkPiece() {
  static bool folk = false;
  return bareOr(folk);
}

bool& tangoPiece() {
  static bool tango = false;
  return bareOr(tango);
}
std::vector<std::pair<double, double>>& tangoDrags() {
  static std::vector<std::pair<double, double>> drags;
  return drags;
}

int& pieceEra() {
  static int era = 0;
  return bareOr(era);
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
  d.swingShare = offs >= 16 ? swing : -1;
  const bool swung = offs >= 16 && swing >= 0.6, rides = ride >= 16 && ride >= 1.5 * hat, walks = walk >= 0.5;
  // (Rock, funk, blues: GM 30 / 31 overdriven and distorted guitars, 19 rock organ, 8 clavinet,
  // 37 / 38 slap basses; or a shuffle not read as jazz.)
  const bool rockBand = in.program[29] || in.program[30] || in.program[18] || in.program[36] || in.program[37] ||
                        // (a clavinet with a kit keeping time, an electric bass or guitar: alone or among strings and winds it may be
                        // a home keyboard's part)
                        (in.program[7] && (ride + hat >= 16 || in.program[33] || in.program[34] || in.program[27] || in.program[28]));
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
  // (a Baroque catalogue's number names the piece: not a band's, whatever its programs; bwv0248a's choir on saxophones
  // and its continuo on a rock organ read it as rock until 2026-12-11)
  const bool named = in.catalogue && knob("PJ_DIRECTOR_IDIOM", 1) > 0;
  if (named && kForce < 0) d.jazz = false;
  if (named) d.amped = false;
  static const int kAmped = int(knob("PJ_DIRECTOR_AMPED", -1));
  if (kAmped >= 0) d.amped = kAmped > 0;
  char why[400];
  std::snprintf(why, sizeof why, "%s%s%s%s: off-beats swung %.0f %% (of %d), ride %d against hi-hat %d, the bass (%s) in beats %.0f %%, quicker %.0f %%%s%s%s",
                d.jazz ? "jazz" : "not jazz", d.amped ? (rockBand ? " (rock, funk or blues: its instruments)" : " (a shuffle: blues)") : "",
                d.sparse ? strf(" (a small band: %d part%s)", parts, parts == 1 ? "" : "s").c_str() : "", d.ballad ? strf(" (a ballad: %.0f a minute)", 60 / quarter).c_str() : "", 100 * swing, offs, ride, hat, bass >= 0 ? strf("channel %d", bass + 1).c_str() : "none", 100 * walk, 100 * eighths, band ? ", a jazz band's instruments" : "",
                in.jazzBand ? ", a piano and an upright bass" : "", kForce >= 0 ? " (PJ_DIRECTOR_JAZZ)" : "");
  d.jazzWhy = why;
  if (named) d.jazzWhy += ", but a Baroque catalogue's number";
}

// The idiom (Direction::idiom; PJ_DIRECTOR_IDIOM, 1): what kind of music the piece is when it is not the concert's,
// from its instruments and its name; the rhythm alone (a motor of even eighths) cannot tell a reel, a step sequencer
// or a strummed compas from a Baroque allegro, and the classical reading gave each of them terraces, echoes, hairpins
// and cadential trills (the review of 2026-12-11). Each part's program the one most of its notes have.
//   - Electronic: every part (8 notes or more) a synthesizer's (a synth bass, lead (not the singer's), pad, effect or
//     synth brass), one of them a sequencer's steps (16 notes or more, 80 % of them of one length, an eighth or
//     shorter). Left as set: the director stays out (the sequencer musician: "recognised and left mechanical"). Held
//     synths alone (a pad's chorale) keep the phrase line the owner approved (2026-12-05).
//   - Jazz, a band: the jazz reading or the amped one (readJazz), a drum kit keeping time (16 strokes or more of its
//     hi-hat or ride), a Hammond (drawbar or percussive organ) carrying a part, an electric guitar's part.
//   - Folk: the melody (the highest part) on a fiddle, a whistle, a sitar, a banjo, a shamisen, a koto, a kalimba, a
//     bagpipe, a shehnai, a shakuhachi, an ocarina, a pan flute, an accordion, a harmonica or a bandoneon; or the name
//     says a reel, a jig, a hornpipe, a polka, a strathspey or a raga (a guitar strumming under it too).
//   - A nylon guitar strumming (four notes or more struck together in a quarter of its onsets or more: a flamenco
//     rasgueado): only not the Baroque (readIdiom's answer); its reading otherwise as before. (Not yet the steel
//     guitar's folk strum: its palm chop was set by ear and by test on the Baroque reading it has had, -4.7 dB; read
//     Classical it measures -3.8, against the test's 4.)
//   - Eastern: the maqam's reading (src/maqam.h).
// Not with a Baroque catalogue's number (in.catalogue), nor where a score's era or -style says the style.
static bool readIdiom(const DirInput& in, Direction& d) {
  if (knob("PJ_DIRECTOR_IDIOM", 1) <= 0 || in.catalogue || gStyle >= 0) return false;
  int chN[16] = {};
  double chKey[16] = {};
  std::map<int, int> progs[16];
  for (size_t k = 0; k < in.notes.size(); ++k) {
    const DirNote& x = in.notes[k];
    ++chN[x.ch];
    chKey[x.ch] += x.key;
    if (k < in.maqam.notes.size()) ++progs[x.ch][in.maqam.notes[k].program & 127];
  }
  int prog[16], melody = -1, parts = 0;
  for (int c = 0; c < 16; ++c) {
    prog[c] = -1;
    int most = 0;
    for (auto& [p, k] : progs[c]) if (k > most) { most = k; prog[c] = p; }
    if (chN[c] < 8) continue;
    ++parts;
    if (melody < 0 || chKey[c] / chN[c] > chKey[melody] / chN[melody]) melody = c;
  }
  if (parts == 0) return false;
  // (House and techno, PJ_DIRECTOR_FLOOR, 1: the synth strings a synthesizer's too; and beside a sequencer's steps on a synthesizer
  // a piano, an electric piano or an organ may play, where the bass drum keeps all four beats in half the bars or more.)
  static const bool kFloor = knob("PJ_DIRECTOR_FLOOR", 1) > 0;
  auto synth = [](int p) { return p == 38 || p == 39 || p == 62 || p == 63 || (kFloor && (p == 50 || p == 51)) || (p >= 80 && p <= 103 && p != 85); };
  auto folkProg = [](int p) { return (p >= 104 && p <= 111) || (p >= 75 && p <= 79 && p != 76) || (p >= 21 && p <= 23); };
  bool allSynth = true, allFloor = kFloor, synthSteps = false, steps = false, hammond = false, electric = false, strum = false;
  static const bool kSoulGuard = knob("PJ_DIRECTOR_SOUL_GUARD", 1) > 0;
  const bool cantataLike = !timeKeeping(in).kit && (in.program[40] + in.program[41] + in.program[42] + in.program[52] + in.program[53] > 0);
  for (int c = 0; c < 16; ++c) {
    if (chN[c] < 8) continue;
    allSynth &= synth(prog[c]);
    allFloor &= synth(prog[c]) || (prog[c] >= 0 && prog[c] <= 7) || (prog[c] >= 16 && prog[c] <= 18);
    if (chN[c] >= (kSoulGuard && allSynth ? 8 : 16)) {  // (a sequencer's steps: one short length)
      std::map<long, int> len;
      int vLo = 127, vHi = 0;
      for (const DirNote& x : in.notes)
        if (x.ch == c) {
          ++len[x.tickOff - x.tick];
          vLo = std::min(vLo, x.vel);
          vHi = std::max(vHi, x.vel);
        }
      int most = 0;
      long at = 0;
      for (auto& [l, k] : len) if (k > most) { most = k; at = l; }
      const bool flatShort = kSoulGuard && allSynth && chN[c] < 16 && (vHi - vLo) <= 4;
      const bool stepped = (chN[c] >= 16 || flatShort) && most >= 0.8 * chN[c] && at <= in.div / 2;
      steps |= stepped;
      synthSteps |= stepped && synth(prog[c]);
    }
    // Soul/gospel Hammond organ guard (PJ_DIRECTOR_SOUL_GUARD=1, OrchestraReview Electric #4): include GM 19
    // Rock Organ (prog 18) when not a Baroque string/choral cantata so soul organ vamps suppress classical hairpins.
    hammond |= prog[c] == 16 || prog[c] == 17 || (kSoulGuard && prog[c] == 18 && !cantataLike);
    electric |= prog[c] >= 26 && prog[c] <= 31;
    if (prog[c] == 24) {  // (a nylon guitar strummed, a rasgueado: its chords struck whole)
      int onsets = 0, full = 0;
      for (size_t k = 0; k < in.notes.size();) {
        size_t e = k;
        int here = 0;
        while (e < in.notes.size() && in.notes[e].tick - in.notes[k].tick <= in.div / 16) here += in.notes[e++].ch == c;
        if (here > 0) { ++onsets; full += here >= 4; }
        k = e;
      }
      strum |= onsets >= 8 && full >= 0.25 * onsets;
    }
  }
  int hats = 0;
  for (const auto& [t, k] : in.drums) hats += k == 42 || k == 44 || k == 46 || k == 51 || k == 59;
  std::string text;
  for (char ch : in.maqam.text) text += char(std::tolower((unsigned char)ch));
  const char* word = nullptr;
  for (size_t a = 0; a < text.size() && !word;) {
    while (a < text.size() && !std::isalpha((unsigned char)text[a])) ++a;
    size_t b = a;
    while (b < text.size() && std::isalpha((unsigned char)text[b])) ++b;
    const std::string w = text.substr(a, b - a);
    for (const char* f : {"reel", "reels", "jig", "jigs", "hornpipe", "polka", "strathspey", "raga"})
      if (w == f) word = f;
    a = b;
  }
  // Flamenco: a nylon guitar, and the names say a palo or flamenco (sing_iberia.h's list, and the guitar's own forms).
  {
    bool nylon = false;
    for (int c = 0; c < 16; ++c) nylon |= chN[c] >= 8 && prog[c] == 24;
    std::string palo;
    bool named = iberiaCanteAbout(text, &palo);
    if (!named) {
      std::string w = " ";
      for (char ch : text) w += std::isalpha((unsigned char)ch) || (unsigned char)ch >= 0x80 ? ch : ' ';
      for (const char* f : {"rumba", "sevillanas", "farruca", "guajira", "zapateado", "rondeña", "rondena", "minera", "petenera", "garrotín",
                            "garrotin", "colombiana", "falseta", "rasgueado", "cantiñas", "cantinas"})
        if (w.find(std::string(" ") + f) != std::string::npos) { named = true; palo = f; break; }
    }
    static const double kFlamenco = knob("PJ_FLAMENCO", -1);
    if (kFlamenco > 0.5 || (kFlamenco < 0 && nylon && named)) {
      d.flamenco = true;
      d.idiom = "Flamenco";
      d.idiomWhy = palo.empty() ? "PJ_FLAMENCO" : strf("a nylon guitar's %s", palo.c_str());
      return true;  // (its chords strummed: never a Baroque reading)
    }
  }
  // Tango: a bandoneón (GM 24, the tango accordion), and the names say tango, milonga or one of its masters.
  {
    bool bandoneon = false;
    for (int c = 0; c < 16; ++c) bandoneon |= chN[c] >= 8 && prog[c] == 23;
    std::string w = " ";
    for (char ch : text) w += std::isalpha((unsigned char)ch) ? ch : ' ';
    const char* named = nullptr;
    for (const char* f : {"tango", "milonga", "piazzolla", "libertango", "pugliese", "troilo", "gardel", "cumparsita", "canyengue"})
      if (!named && w.find(std::string(" ") + f) != std::string::npos && w.find(" tangos") == std::string::npos) named = f;
    static const double kTango = knob("PJ_TANGO", -1);
    if (kTango > 0.5 || (kTango < 0 && bandoneon && named)) {
      d.tango = true;
      d.idiom = "Tango";
      d.idiomWhy = named ? strf("a bandoneón's piece named %s", named) : "PJ_TANGO";
      return true;  // (its chords struck together on the beats: never a Baroque reading)
    }
  }
  bool floor = false;
  if (allFloor && !allSynth && synthSteps) {
    std::map<long, int> kicks;  // bar -> its beats with a bass drum
    for (const auto& [t, k] : in.drums)
      if (const long beat = (t + in.div / 16) / in.div; (k == 35 || k == 36) && std::labs(t - beat * in.div) <= in.div / 16) kicks[beat / 4] |= 1 << int(beat & 3);
    const auto full = std::count_if(kicks.begin(), kicks.end(), [](const auto& b) { return b.second == 15; });
    floor = kicks.size() >= 8 && 2 * size_t(full) >= kicks.size();
  }
  if ((allSynth && steps) || floor) {
    d.machine = true;
    d.idiom = "Electronic";
    d.idiomWhy = floor ? "synthesizers and keyboards over a bass drum on every beat" : "every part a synthesizer's";
  } else if (d.jazz || d.amped || hats >= 16 || hammond || electric) {
    d.idiom = d.jazz ? "Jazz" : "Band";
    d.idiomWhy = d.jazz ? "the jazz reading" : d.amped ? "rock, funk or blues" : hats >= 16 ? "a drum kit keeping time"
               : hammond ? "a Hammond organ" : "an electric guitar";
  } else if ((melody >= 0 && folkProg(prog[melody])) || word) {  // (a reel's guitar strumming under it: still the tune's)
    d.folk = true;
    // (the fiddle's drones, shuffle and small vibrato: American and Irish ways, not every tradition's)
    auto elsewhere = [](int p) { return p == 75 || p == 77 || p == 104 || (p >= 106 && p <= 108) || p == 111; };  // (pan flute, shakuhachi, sitar, shamisen, koto, kalimba, shehnai)
    const std::string named = word ? word : "";
    d.oldTime = named != "raga" && named != "polka" && named != "strathspey" && !(melody >= 0 && elsewhere(prog[melody]));
    d.idiom = "Folk";
    d.idiomWhy = word ? strf("named a %s", word) : strf("its tune on GM program %d", prog[melody] + 1);
  } else if (d.maqam.eastern) {
    d.idiom = "Eastern";
    d.idiomWhy = "a maqam";
  }
  return strum;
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
    // A bar of sevens or the like outside that music: where its twos and threes begin (PJ_METRE 0: counted in quarters, as before).
    static const bool kMetre = knob("PJ_METRE", 1) > 0;
    const bool oneBar = std::all_of(in.meters.begin(), in.meters.end(), [&](const auto& m) { return m.second == in.barTicks; });
    if (kMetre && !d.maqam.eastern && in.barTicks > 0 && oneBar) {
      std::vector<MetreOnset> on;
      for (const auto& [t, k] : in.drums)
        if (k == 35 || k == 36 || k == 41 || k == 43 || k == 38 || k == 40) on.push_back({t, k == 38 || k == 40 ? 1.0 : 2.0});
      for (size_t i = 0; i < in.notes.size();) {
        size_t j = i;
        int low = 127, chord[16] = {}, most = 0;
        for (; j < in.notes.size() && in.notes[j].tick == in.notes[i].tick; ++j) low = std::min(low, in.notes[j].key), most = std::max(most, ++chord[in.notes[j].ch & 15]);
        if (low < 52) on.push_back({in.notes[i].tick, 1.5});
        if (most >= 3) on.push_back({in.notes[i].tick, 1.0});
        i = j;
      }
      std::string why;
      if (const Iqa m = readMetre(on, std::max(1, in.div), in.barTicks, in.compoundSig == 1, &why); m.n > 0) d.iqa = m, d.iqaWhy = why;
    }
  }
  const bool strummed = readIdiom(in, d);
  const TimeKeeping keeps = timeKeeping(in);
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
  std::vector<char> inRoll;
  const std::vector<DirNote> heard = heardNotes(in, &inRoll);
  for (const DirNote& x : heard) { lastOff = std::max(lastOff, x.tickOff); lastOn = std::max(lastOn, x.tick); }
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
  if (d.machine && gMode == 0) d.acts = false;  // (an electronic piece: its steps as set)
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
  const std::string outWhy = gMode < 0 ? "director: off"
                           : d.machine && (quant >= kQuant || in.ownTime) && flat && fewTempo ? "director: stays out (an electronic piece: " + d.idiomWhy + ", its steps played as set)"
                           : std::string("director: stays out (the file has its own performance: ") + why + ")";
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
  // (counterpoint (PJ_STYLE_COUNTER, 0.85): the parts together running one unbroken motor of eighths or quicker, each
  // line holding long notes of its own against it (a fugue's subject in halves, its countersubject running), is the
  // Baroque's too; the Classical quartets' motor is 0.38-0.59 (Haydn op. 74/1, Mozart K. 80 and 458, Beethoven op.
  // 18/1), Contrapunctus I's 0.95 with 20 % long notes, which read it Romantic until 2026-12-09)
  static const double kCounter = knob("PJ_STYLE_COUNTER", 0.85);
  const bool counter = kCounter > 0 && motor >= kCounter && modeIoi <= div / 2 && channels >= 2 && !keeps.kit;  // (no kit: a hi-hat's eighths over a pad are no fugue)
  d.style = (motor >= 0.55 && longShare < 0.08 && modeIoi <= div / 2) || counter ? Direction::kBaroque
          : melLongShare >= 0.3 ? Direction::kRomantic : Direction::kClassical;
  if (std::getenv("PJ_STYLE_LOG"))
    std::fprintf(stderr, "  (style: motor %.2f at ioi %.2f quarters, long notes %.3f, melody's long %.3f)\n", motor, double(modeIoi) / div, longShare, melLongShare);
  // (the idiom's motor, a reel's eighths, a sequencer's steps, a strum, is not a Baroque one; a Baroque catalogue's
  // number is the Baroque, its long melodic notes too: Bach's Christmas Oratorio was read Classical and muted)
  if ((!d.idiom.empty() || strummed) && d.style == Direction::kBaroque) d.style = Direction::kClassical;
  if (in.catalogue && knob("PJ_DIRECTOR_IDIOM", 1) > 0) d.style = Direction::kBaroque;
  if (gStyle >= 0) d.style = Direction::Style(gStyle);  // (-style)
  const bool baroque = d.style == Direction::kBaroque, romantic = d.style == Direction::kRomantic;
  // A Baroque solo on a bow (PJ_BAROQUE_BOW, 1; the owner, 2026-12-06, on the first cello suite: "cello should
  // have more lines of continuity and much better phrasing"): the rules above the wind player's and the
  // harpsichordist's (every passing note said, detached), not the solo string player's. One bowed part alone in a
  // Baroque piece is played as the suites are: the quick notes of a beat under one bow, the string crossings of
  // a broken chord slurred (bariolage), the separate strokes on the string to their ends (legato detache: the
  // change of bow is the articulation), the line carried over a phrase's join, each phrase a hairpin to its
  // crest and the piece one arc to its climax (a solo has no texture to terrace), a soloist's time.
  static const double kBaroqueBow = knob("PJ_BAROQUE_BOW", 1.0);
  int playingParts = 0;
  for (int c = 0; c < 16; ++c) playingParts += chNotes[c] >= 8;
  auto bowSolo = [&](int ch) { return kBaroqueBow > 0 && baroque && playingParts == 1 && in.joins[ch] && !in.wind[ch] && in.cont[ch]; };
  bool soloBow = false;
  for (int c = 0; c < 16; ++c) soloBow |= chNotes[c] >= 8 && bowSolo(c);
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
  // (each statement said again: its bars, the statement's length in bars, how far it moved from the one before
  // (semitones, the first note's), its place in the run)
  struct Said { long from, to; int w, moved, r; };
  std::vector<Said> said;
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
      // (what the saying again does: below)
      for (int r = 1; r < L; ++r) {
        const long a0 = b + long(r - 1) * w, a1 = b + long(r) * w;
        int ka = -1, kb = -1;
        for (int k = 0; k < w && ka < 0; ++k) if (!bsig[size_t(a0 + k)].empty()) ka = bsig[size_t(a0 + k)][0].second;
        for (int k = 0; k < w && kb < 0; ++k) if (!bsig[size_t(a1 + k)].empty()) kb = bsig[size_t(a1 + k)][0].second;
        if (ka >= 0 && kb >= 0) said.push_back({a1, a1 + w, w, kb - ka, r});
      }
      b = e;
    }
  // A larger section said again whole (a binary dance's repeat written out): 4 bars or more, up to half the piece,
  // the same notes at the same pitch; the longest found first, not inside one found.
  for (long L = nbars / 2; L >= 4; --L)
    for (long b = 0; b + 2 * L <= nbars; ++b) {
      bool inside = false;
      for (const Said& q : said) inside |= q.w >= 4 && b < q.to && b + 2 * L > q.from - q.w;
      if (inside) continue;
      bool eq = true;
      for (long k = 0; k < L && eq; ++k) eq = bsig[size_t(b + k)] == bsig[size_t(b + L + k)] && (k > 0 || !bsig[size_t(b)].empty());
      if (eq) { said.push_back({b + L, b + 2 * L, int(L), 0, 1}); b += 2 * L - 1; }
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
  int loKey = 127, hiKey = 0;  // (a bowed solo's: its phrases' crests, for the arc over the piece)
  for (int p = 0; p < np; ++p)
    if (climax[p] >= 0) { loKey = std::min(loKey, nt[climax[p]].key); hiKey = std::max(hiKey, nt[climax[p]].key); }
  // (not in an idiom's piece, Direction::idiom: a band, a folk tune or a maqam keeps its level; its beats' accents
  // and each player's own shaping are its dynamics)
  for (int p = 0; p < np && !self && d.idiom.empty(); ++p) {
    const long s = d.phrases[p].first, e = d.phrases[p].second;
    if (soloBow) {
      // (a hairpin to the phrase's crest, the higher crests the larger: 0.08 .. 0.16, the piece's +0.04; the
      // start and the close a little under the middle)
      const double hi = climax[p] >= 0 && hiKey > loKey ? double(nt[climax[p]].key - loKey) / (hiKey - loKey) : 0.5;
      const double a = (0.08 + 0.08 * hi + (p == top ? 0.04 : 0.0)) * std::min(2.0, kBaroqueBow);
      const long c = climax[p] >= 0 ? std::clamp(nt[climax[p]].tick, s + (e - s) / 4, e - (e - s) / 8) : s + 2 * (e - s) / 3;
      arc.push_back({s, float(0.5 - 0.03 * kDyn)});
      arc.push_back({c, float(0.5 + a * kDyn)});
      arc.push_back({std::max(c + 1, e - 1), float(0.5 - 0.06 * kDyn)});
    } else if (baroque) {
      const bool ec = echo(p);
      echoes += ec;
      if (ec) d.echoes.push_back({s, e});
      const double l = 0.5 + kDyn * (0.25 * (texture[p] - meanTex) - (ec ? 0.10 : 0.0));
      arc.push_back({s, float(l)});
      arc.push_back({std::max(s, e - bar / 2), float(l)});
      arc.push_back({std::max(s + 1, e - 1), float(l + 0.03 * kDyn)});
    } else {
      // Isolated soft long notes (1-2 note phrases, OrchestraReview Flute/Clarinet p.599, PJ_NO_ISO_SWELL=1):
      // damp the automatic Romantic swell hairpin so isolated soft whole notes hold poised instead of
      // swelling +6 dB and sagging on every note (0: full hairpin on every phrase as before).
      static const bool kNoIsoSwell = knob("PJ_NO_ISO_SWELL", 1) > 0;
      int pNotes = 0;
      if (kNoIsoSwell)
        for (const DirNote& x : nt)
          if (x.tick >= s && x.tick < e && ++pNotes > 2) break;
      const double isoK = kNoIsoSwell && pNotes <= 2 ? 0.25 : 1.0;
      const double a = ((romantic ? 0.20 : 0.12) + (p == top ? 0.06 : 0.0)) * isoK;
      const long c = climax[p] >= 0 ? std::clamp(nt[climax[p]].tick, s + (e - s) / 4, e - (e - s) / 8) : s + 2 * (e - s) / 3;
      arc.push_back({s, float(0.5 - 0.04 * isoK * kDyn)});
      arc.push_back({c, float(0.5 + a * kDyn)});
      arc.push_back({std::max(c + 1, e - 1), float(0.5 - 0.08 * isoK * kDyn)});
    }
  }
  std::sort(arc.begin(), arc.end());
  // --- What a repetition does (PJ_DIRECTOR_REPSHADE, 1; Baroque; the owner's paste of 2026-12-06: no rule makes the
  // second statement softer, "the choice depends on the rhetorical function of the repetition"):
  //   - an echo: a motif of a bar or two said again at once on the same notes or an octave down (a cadence's tail
  //     winding down): softer (-0.12, ~2.4 dB) and inward, towards the fingerboard (colour -0.6);
  //   - a rising sequence (gradatio): each step up a little more (+0.05, colour +0.25 a step, to 0.15 and 0.6);
  //   - a falling one: each step a little less (-0.03 a step, to -0.09), its colour as is;
  //   - a larger section said again whole (a binary repeat written out): the second pass the insistence (+0.06,
  //     nearer the bridge +0.3), not a deflation.
  // The level onto the arc (a step at each statement's edges, eased over an eighth), the colour onto each note's cue
  // (the bowed player moves its contact and its weight by it: src/bassinst.cc).
  struct Shade { long from, to; double level, colour; };
  std::vector<Shade> shades;
  int echoesSaid = 0, rising = 0, falling = 0, sections = 0;
  if (static const double kShade = kAll * knob("PJ_DIRECTOR_REPSHADE", 1.0); kShade > 0 && baroque && !self) {
    for (const Said& q : said) {
      double lv = 0, col = 0;
      if (q.w >= 4 && q.moved == 0) { lv = 0.06; col = 0.3; ++sections; }
      else if (q.w <= 2 && (q.moved == 0 || q.moved == -12)) { lv = -0.12; col = -0.6; ++echoesSaid; }
      else if (q.moved > 0) { lv = std::min(0.15, 0.05 * q.r); col = std::min(0.6, 0.25 * q.r); ++rising; }
      else if (q.moved < 0) { lv = -std::min(0.09, 0.03 * q.r); ++falling; }
      else continue;
      shades.push_back({q.from * bar, q.to * bar, kShade * lv, kShade * col});
    }
    if (!shades.empty() && !arc.empty()) {
      const long ease = std::max(1L, div / 2);
      auto shadeAt = [&](long t) {
        double v = 0;
        for (const Shade& h : shades) {
          if (t < h.from - ease || t >= h.to) continue;
          const double u = t >= h.from ? (t >= h.to - ease ? double(h.to - t) / ease : 1.0) : double(t - (h.from - ease)) / ease;
          v += h.level * std::clamp(u, 0.0, 1.0);
        }
        return v;
      };
      std::vector<long> at;
      for (const auto& a : arc) at.push_back(a.first);
      for (const Shade& h : shades) for (long t : {h.from - ease, h.from, h.to - ease, h.to}) at.push_back(std::max(0L, t));
      std::sort(at.begin(), at.end());
      at.erase(std::unique(at.begin(), at.end()), at.end());
      std::vector<std::pair<long, float>> shaded;
      for (long t : at) shaded.push_back({t, float(levelAt(arc, t) + shadeAt(t))});
      arc = shaded;
    }
  }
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
    // (a written 6/8 says so: running eighths fall on the dotted quarters and the quarters between alike, so the count
    // above cannot tell a gigue in 6/8 from a 3/4 -- the critic heard BWV 1007's Gigue "in 3/4", 2026-12-07)
    if (in.compoundSig >= 0) compound = in.compoundSig == 1;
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
      // (a dotted beat under 0.8 s: a gigue (BWV 1007's, as filed, 0.75 s; it was 0.6 until 2026-12-09, when a written 6/8
      // was first read as compound); slower, a siciliano's or a pastorale's, not danced so)
      if (1.5 * q < 0.8) dance = kGigue;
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
  // An oboe's or a bassoon's run (PJ_REED_DOUBLE, src/midifile.cc) the same way, "tu-ku" / "du-gu", but only where one
  // tongue cannot keep up: notes quicker than PJ_REED_DOUBLE_RATE a second (8.5: a reed player single-tongues
  // semiquavers at 120, 8 a second, the owner's "du-du" for most runs, and doubles past it).
  static const double kTongue = knob("PJ_DIRECTOR_TONGUE", 1.0);
  static const double kReedRate = std::max(1.0, knob("PJ_REED_DOUBLE_RATE", 8.5));
  std::vector<char> tongue(n, 0);
  int tongueRuns = 0, reedRuns = 0;
  if (kTongue > 0)
    for (int i = 0; i < n; ++i) {
      const int ch = nt[i].ch;
      // (a bowed part's fast run too, its groups for the ricochet: PJ_BOW_RICOCHET, BowPlayer::strike)
      static const bool kBowGroups = knob("PJ_BOW_RICOCHET", 1) > 0;
      const bool reed = in.dblTongue[ch] && !in.flute[ch];
      if (!(in.flute[ch] || reed || (kBowGroups && in.joins[ch] && !in.wind[ch])) || tongue[i]) continue;
      auto ioi = [&](int q) { const int nx = nextIn[q]; return nx < 0 ? -1L : nt[nx].tick - nt[q].tick; };
      auto quick = [&](int q) {
        const long g = ioi(q);
        return g > 0 && g <= div / 2 && nt[nextIn[q]].tick <= nt[q].tickOff + div / 8 &&
               double(g) / div * lenAt(in.tempo, double(nt[q].tick) / div) < (reed ? 1 / kReedRate : 0.2);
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
      ++(reed ? reedRuns : tongueRuns);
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
  // --- Over-dotting (PJ_OVERDOT, 0.4; Baroque x1, Classical x PJ_OVERDOT_CLASSICAL 0.25; Quantz 1752 V.21, Leopold
  // Mozart 1756 I.3.11, the owner's paste of 2026-12-09: "hold the dotted note slightly longer than written and play the
  // following short note as late and crisp as possible without sounding jerky"): a dotted note (three units) and its
  // short note (one unit, an eighth or shorter) into a note on the next unit's end: the short note begins that share of
  // its value later and ends where written (a dotted eighth and sixteenth near a double-dotted one). Every part alike;
  // not where another part's note begins inside the short one's written time and is not itself so dotted (running
  // notes against it: the two would part), not a trill's.
  int overdotted = 0;
  const double kOverdot = kAll * knob("PJ_OVERDOT", 0.4) * (baroque ? 1.0 : d.style == Direction::kClassical ? knob("PJ_OVERDOT_CLASSICAL", 0.25) : 0.0);
  if (kOverdot > 0 && !d.jazz && !d.amped && d.idiom.empty() && (d.acts || d.gridded)) {
    std::vector<char> dot(n, 0);  // (1: the short note of a dotted pair)
    for (int i = 0; i < n; ++i) {
      const DirNote& x = nt[i];
      const int nx = nextIn[i];
      if (x.ch == 9 || nx < 0 || trillAt[i] || trillAt[nx]) continue;
      const long u = nt[nx].tickOff - nt[nx].tick, d3 = nt[nx].tick - x.tick;
      if (u <= 0 || u > div / 2 || std::labs(d3 - 3 * u) > u / 8 || x.tickOff < nt[nx].tick - u / 4) continue;
      const int nn = nextIn[nx];
      if (nn >= 0 && std::labs(nt[nn].tick - nt[nx].tickOff) > u / 8) continue;
      if (weight(nt[nx].tickOff) < weight(nt[nx].tick) + 0.1) continue;  // (the short note leads into a stronger place)
      dot[nx] = 1;
    }
    for (int i = 0; i < n; ++i) {
      if (!dot[i]) continue;
      const long u = nt[i].tickOff - nt[i].tick;
      bool clash = false;
      for (int q = 0; q < n && !clash; ++q)
        clash = nt[q].ch != nt[i].ch && nt[q].ch != 9 && nt[q].tick > nt[i].tick - u / 8 && nt[q].tick < nt[i].tickOff - u / 8 && !dot[q];
      if (clash) continue;
      const long sh = long(std::lround(kOverdot * u));
      d.onShift[i] += sh;
      if (prevIn[i] >= 0) d.offShift[prevIn[i]] += sh;
      ++overdotted;
    }
    if (overdotted) std::fprintf(stderr, "  over-dotted: %d short notes after a dot played %.0f %% of their value later\n", overdotted, 100 * kOverdot);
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
  if (static const double kAgogic = knob("PJ_HPSI_AGOGIC", 1.0); kAgogic > 0 && d.acts && !keeps.kit) {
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
        alone &= (in.pluck[nt[q].ch] || bowSolo(nt[q].ch)) && !trillAt[q] && !(prevIn[q] >= 0 && trillAt[prevIn[q]]);
        any |= in.pluck[nt[q].ch] || bowSolo(nt[q].ch);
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
      // (a bowed Baroque solo, PJ_BAROQUE_BOW: the same places, 0.6 of the time, the bow's weight saying the rest;
      // the note before held on to it, the bow drawn on: no hole in the line)
      const bool bowed = bowSolo(nt[i].ch);
      ms = std::min({kAgogic * ms * (bowed ? 0.6 : 1.0), 40.0, room});
      const long sh = long(std::lround(ms / 1000 / q1 * div));
      if (ms < 8 || sh <= 0) { i = j; continue; }
      for (int q = i; q < j; ++q) d.onShift[q] += sh;
      if (bowed)
        for (int q = i; q < j; ++q)
          if (const int pv = prevIn[q]; pv >= 0 && nt[pv].tickOff >= t - div / 16) d.offShift[pv] = std::max(d.offShift[pv], sh);
      ++agogics;
      agogicMs += ms;
      if (kLog)
        std::fprintf(stderr, "  (agogic beat %.2f key %d: %s, %.0f ms late)\n", double(t) / div, nt[i].key, why, ms);
      i = j;
    }
  }
  const double vibBase = baroque ? 0.5 : romantic ? 1.0 : 0.8;
  int keyLegatos = 0, tpReleased = 0, obReleased = 0, obLong = 0, soloLong = 0, soloReleased[2] = {}, soloKept[3] = {};
  double obShare = 0, soloShare = 0;
  // (the parts' roles, for the trumpets' and the double reeds' releases: who carries, who accompanies, who plays a
  // solo; src/busylight.h's planRoles)
  std::vector<double> roleOf;
  if (baroque && std::any_of(nt.begin(), nt.end(), [](const DirNote& q) { return q.release != 0; })) {
    std::vector<LightNote> rl;
    for (const DirNote& x : nt) {
      LightNote l{secsAt(in.tempo, double(x.tick) / div), secsAt(in.tempo, double(x.tickOff) / div), x.ch, x.key};
      l.holds = x.ch != 9 && (in.cont[x.ch] || in.wind[x.ch]);
      l.drum = x.ch == 9;
      l.melody = x.ch == melody;
      rl.push_back(l);
    }
    roleOf = planRoles(rl);
  }
  // The bowed strokes by the era's practice (PJ_DIRECTOR_STROKES, 1; the owner, 2026-12-07: "can the director study
  // when to ask for different ways to play, which ones are default or very common, which ones are suitable for baroque";
  // research/bow_strokes_practice.md): each phrase of each part draws once which strokes its bowing may use, a stroke
  // allowed with the share a player of the era would mark it in such a phrase; the player's own rules (BowPlayer::strike)
  // then find where each fits (a dotted rhythm hooked, a fast group thrown, a hard chord at the frog...). One draw a
  // phrase: a bowing is marked for a passage, not note by note; one cue a channel: a section bows alike.
  //   share of phrases          lance porte hooked Viotti ricochet talon gettato fing.trem bariolage bite spiccato
  //   Baroque                    0.90  0.15  0.90    0      0        0     0       1        0.90     0.25  0.15
  //   Classical                  0.70  0.45  0.70   0.50   0.15     0.25  0.10     1        0.60     0.60  0.50
  //   Romantic                   0.45  0.80  0.50   0.35   0.60     0.75  0.45     1        0.50     0.75  0.85
  //   jazz, a band               0.50  0.60  0.40   0.10   0.20     0.40  0.20     1        0.40     0.50  0.50
  static const bool kStrokes = knob("PJ_DIRECTOR_STROKES", 1) > 0;
  static const double kPalette[4][11] = {{0.90, 0.15, 0.90, 0, 0, 0, 0, 1, 0.90, 0.25, 0.15},
                                         {0.70, 0.45, 0.70, 0.50, 0.15, 0.25, 0.10, 1, 0.60, 0.60, 0.50},
                                         {0.45, 0.80, 0.50, 0.35, 0.60, 0.75, 0.45, 1, 0.50, 0.75, 0.85},
                                         {0.50, 0.60, 0.40, 0.10, 0.20, 0.40, 0.20, 1, 0.40, 0.50, 0.50}};
  const int era = d.jazz || d.amped || !d.idiom.empty() ? 3 : d.style == Direction::kBaroque ? 0 : d.style == Direction::kRomantic ? 2 : 1;
  std::map<std::pair<int, int>, int> palette;
  auto strokePalette = [&](int ch, int p) {
    if (!kStrokes) return 0;
    auto it = palette.find({ch, p});
    if (it != palette.end()) return it->second;
    Rng r(streamSeed(Stream::kDirectorBowStrokes, uint64_t(ch), uint64_t(std::max(0, p))));
    int m = 1 << 15;
    for (int k = 0; k < 11; ++k)
      if (r.unit() < kPalette[era][k]) m |= 1 << k;
    return palette[{ch, p}] = m;
  };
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
      len = bowSolo(x.ch) ? (std::abs(nt[nx].key - x.key) > 4 || weight(nt[nx].tick) >= 0.6 ? 0.97 : 1.0)  // (on the string)
          : std::abs(nt[nx].key - x.key) > 2 || weight(nt[nx].tick) >= 0.6 ? 0.80 : 0.93;
    // (the volume lines: a bow, and lungs filled not long ago, go on over a join with no rest: no gap)
    // (a held synth lead's line breathes too: at a phrase's end once it has run PJ_LEAD_BREATH s (4; 0: never, as before
    // 2026-12-31) since it last had air. Its release fills a wind's 0.12 s, so its gap is longer.)
    static const double kLeadBreath = knob("PJ_LEAD_BREATH", 4);
    const bool sings = kLeadBreath > 0 && !baroque && in.sings[x.ch] && !chord;
    if (sings && (sinceBreath[x.ch] < 0 || pv < 0 || x.tick - nt[pv].tickOff >= div / 8)) sinceBreath[x.ch] = x.tick;
    const double ranOn = sinceBreath[x.ch] < 0 ? 0.0 : double(x.tickOff - sinceBreath[x.ch]) / div * lenAt(in.tempo, double(x.tick) / div);
    const bool onward = kLinePhrases && in.cont[x.ch] && lastOfPhrase && gapless && (!baroque || (bowSolo(x.ch) && dur < div)) && (!in.wind[x.ch] || ranOn < 3.5) && (!sings || ranOn < kLeadBreath);
    // (a bowed solo: the line goes on over a join in the running notes; a cadence's note, a quarter or longer, still
    // has its lift, the bow's breath)
    if (lastOfPhrase && gapless && !onward && airLen[i] < 0) {  // the breath: ~0.12 s, at most 17 % of the note
      const double breath = (sings ? 0.22 : 0.12) / lenAt(in.tempo, double(x.tickOff) / div) * div;
      len = 1 - std::min((sings ? 0.25 : 0.17) * dur, breath) / dur;
      if (sings) sinceBreath[x.ch] = -1;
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
    // (a tin whistle's repeat is cut, its air kept on: the note before it sounds to it, or the cut finds no air (the
    // player keeps it 40 ms) and the repeat is tongued; a reel lost 3 of its 3 cuts to the lift until 2026-12-11)
    // (a piano's repeated chord: each of its keys struck again at the next onset let go in time for its damper to reach
    // the strings, 30 .. 70 ms; the moving keys keep their legato. PJ_DIRECTOR_CHORDLIFT 0: held to the restrike, as before)
    static const bool kChordLift = knob("PJ_DIRECTOR_CHORDLIFT", 1) > 0;
    if (kChordLift && d.acts && in.keyLegato[x.ch] && (chord || nx < 0 || nt[nx].key != x.key) && dur > 0) {
      for (size_t j = i + 1; j < nt.size() && nt[j].tick <= x.tickOff + div / 16; ++j) {
        if (nt[j].ch != x.ch || nt[j].key != x.key || nt[j].tick <= x.tick || nt[j].tick < x.tickOff - div / 16) continue;
        const double msTick = div / std::max(1e-3, lenAt(in.tempo, double(x.tickOff) / div)) * 1e-3;  // (ticks in 1 ms)
        const double lift = std::min(0.4 * dur, std::clamp(0.15 * dur, 30 * msTick, 70 * msTick));
        len = std::min(len, 1 - lift / dur);
        break;
      }
    }
    const bool cutNext = repeatNext && in.cuts[x.ch] && !lastOfPhrase;
    if (repeatNext && kRepLift > 0 && !cutNext) {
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
    // A natural trumpet's release in a Baroque tutti (PJ_TP_RELEASE, 1: the share of it; the owner on the Christmas
    // Oratorio's opening chorus, 2026-12-07: "probably some longer trumpet notes could be shortened"; Phrasing.md 2.5f):
    // the trumpeter speaks a longer note (a dotted eighth or more) and lets it go early, air between it and the next,
    // the lips' and the breath's release (the trumpet's own tail), not a cut. The note's sounding share of its
    // written length: one filling its bar from the downbeat 0.88, a shorter one on the downbeat 0.8, on a weaker
    // place 0.68; a note before a rest x0.9, before the same key again x0.92, in a fanfare (a leap of a third to a
    // sixth from a chord's tone to the next) x0.95; the gap at most 0.35 s, at least 0.12 s sounding. Kept whole (but
    // for their breath or lift as before): a suspension and its resolution, a phrase's last note a bar or longer (a cadence's),
    // its crest, a note tied over the bar from a weaker place (a syncope; one held on from the downbeat over the bar
    // is let go as one filling its bar), one slurred into the next (the file's overlap). Not in a thin texture
    // (fewer than three other parts moving within four quarters), not a trumpet in another style.
    // A double reed's air in a Baroque tutti (PJ_OB_RELEASE, 1; the owner, 2026-12-07: "oboes also, sometimes could
    // have long notes played as 75 % of their specified length to create breathing room for the ears"; Phrasing.md
    // 2.5f): an oboe's longer note (a quarter or more) let go at about 75 % where the texture asks for air, the
    // player's breath and lips (its bell's decay running into the end): before its rest, before another part's new
    // entry (after a beat or more of its silence), on a weak beat, before the same key again, at the start of a new
    // phrase after its cadence. Where the oboe accompanies (its role under 0.5 while another part carries) one reason
    // is enough, 0.75; where it carries two are needed, 0.85. A note filling its bar from the downbeat keeps more
    // (0.85, 0.9). Kept whole: a suspension and its resolution, a sigh, a cadence's note (a bar or longer), its
    // phrase's crest, a note tied over the bar from a weaker place (a syncope), one slurred into the next. The gap at
    // most 0.4 s.
    // A Baroque solo (PJ_SOLO_RELEASE, 1; the owner, 2026-12-07: "baroque solo: shorten the long notes by 75 % or at
    // most one beat if they are followed with another note (for trumpets and oboe here)"): where the trumpet or the
    // double reed carries the line alone or over a thin accompaniment, its long note (a quarter or longer, and 0.35 s
    // or longer as played) followed by another of its notes (no rest between) sounds max(0.75 x written, written - a
    // beat): the air the owner asks for, the release the instrument's own. Kept: a slur into the next (no air inside
    // a slur), a syncope tied over the bar, a suspension. Solo (PJ_SOLO_PARTS, 6): three or fewer other parts moving
    // within four quarters, or six or fewer with this part carrying (planRoles 0.5 or more); the tutti rules above elsewhere.
    static const double kTpRelease = knob("PJ_TP_RELEASE", 1.0), kObRelease = knob("PJ_OB_RELEASE", 1.0);
    static const double kSoloRelease = knob("PJ_SOLO_RELEASE", 1.0), kSoloParts = knob("PJ_SOLO_PARTS", 6);
    if (baroque && x.release && dur >= 3 * div / 4) {
      long barStart = 0, barLen = bar;  // (the bar it is in, by the file's meters)
      for (const auto& [mt, mb] : in.meters)
        if (long(mt) <= x.tick && mb > 0) {
          barStart = long(mt) + (x.tick - long(mt)) / mb * mb;
          barLen = mb;
        }
      if (in.meters.empty()) barStart = x.tick / bar * bar;
      const long pos = x.tick - barStart, beat = barLen % div == 0 ? div : div / 2;
      // (slurred: the next note of the part begins under this one, a step away; a section's chord on one channel moves
      // its voices at once, not one into another)
      const bool slurred = nx >= 0 && nt[nx].tick < x.tickOff - div / 32 && std::abs(nt[nx].key - x.key) <= 2;
      const bool cadence = lastOfPhrase && dur >= barLen - div / 32;  // (a phrase's end a bar or longer; a fanfare's quarter is let go)
      const bool syncope = pos != 0 && pos + dur > barLen + div / 32;
      const bool keep = diss[i] > 0 || resolves[i] || sighFrom[i] || cadence || i == climax[p] || syncope || slurred;
      bool others[16] = {};
      for (int q = i - 1; q >= 0 && nt[q].tick >= x.tick - 4 * div; --q) others[nt[q].ch] = nt[q].ch != x.ch;
      for (int q = i + 1; q < n && nt[q].tick <= x.tick + 4 * div; ++q) others[nt[q].ch] |= nt[q].ch != x.ch;
      const int tutti = int(std::count(others, others + 16, true));
      const double role = roleOf.empty() ? 0.0 : roleOf[size_t(i)];
      const bool solo = tutti <= 3 || (tutti <= kSoloParts && role >= 0.5);
      const double q1 = lenAt(in.tempo, double(x.tick) / div), wrote = double(dur) / div * q1;
      const double was = len;
      const char* soloWhy = "";
      if (solo) {
        const bool followed = nx >= 0 && nt[nx].tick <= x.tickOff + div / 8;
        if (dur >= div - div / 16 && wrote >= 0.35 && followed) {
          ++soloLong;
          soloWhy = " long";
          if (slurred) ++soloKept[0], soloWhy = " kept:slur";
          else if (syncope) ++soloKept[1], soloWhy = " kept:syncope";
          else if (diss[i] > 0) ++soloKept[2], soloWhy = " kept:suspension";
          else if (kSoloRelease > 0) {
            const double sound = std::max(0.75, 1 - double(beat) / dur);
            len = std::min(len, 1 - kSoloRelease * (1 - sound));
            if (len < was - 1e-6) ++soloReleased[x.release - 1], soloShare += len;
          }
        }
      } else if (x.release == 1 && kTpRelease > 0) {
        if (!keep && tutti >= 3) {
          double share = pos == 0 ? (pos + dur >= barLen - div / 32 ? 0.88 : 0.8) : 0.68;
          const long gap = nx >= 0 ? nt[nx].tick - x.tickOff : barLen;
          if (gap >= div / 4) share *= 0.9;
          else if (nx >= 0 && nt[nx].key == x.key) share *= 0.92;
          else if (nx >= 0 && std::abs(nt[nx].key - x.key) >= 3 && std::abs(nt[nx].key - x.key) <= 9 && std::abs(nt[nx].key - x.key) != 6) share *= 0.95;
          const double sound = std::max({1 - std::min(0.35, (1 - share) * wrote) / wrote, 0.12 / wrote});
          len = std::min(len, 1 - kTpRelease * (1 - std::min(1.0, sound)));
          tpReleased += len < was - 1e-6;
        }
      } else if (x.release == 2 && kObRelease > 0 && !chord) {
        ++obLong;
        if (!keep && tutti >= 3) {
          const long gap = nx >= 0 ? nt[nx].tick - x.tickOff : barLen;
          bool entry = false;  // (another part comes in as this one ends, after a beat or more of its silence)
          for (int q = i + 1; q < n && nt[q].tick <= x.tickOff + div / 4 && !entry; ++q)
            entry = nt[q].ch != x.ch && nt[q].ch != 9 && nt[q].tick >= x.tick + dur / 2 && (prevIn[q] < 0 || nt[q].tick - nt[prevIn[q]].tickOff >= div);
          const bool newPhrase = pv >= 0 && phraseOf(nt[pv].tick) != p;
          const int why = (gap >= div / 4) + entry + (pos != 0) + (nx >= 0 && nt[nx].key == x.key && gap < div / 4) + newPhrase;
          const bool accomp = role < 0.5;
          if (why >= (accomp ? 1 : 2)) {
            const bool full = pos == 0 && pos + dur >= barLen - div / 32;
            const double share = accomp ? (full ? 0.85 : 0.75) : (full ? 0.9 : 0.85);
            const double sound = 1 - std::min(0.4, (1 - share) * wrote) / wrote;
            len = std::min(len, 1 - kObRelease * (1 - sound));
            if (len < was - 1e-6) ++obReleased, obShare += len;
          }
        }
      }
      if (std::getenv("PJ_TP_RELEASE_LOG"))
        std::fprintf(stderr, "  (tp ch %d beat %.3f pos %ld dur %ld x%.3f %s tutti %d role %.2f was %.3f%s%s)\n", x.ch + 1, double(x.tick) / div, pos, dur, len,
                     solo ? "solo" : "tutti", tutti, role, was, chord ? " chord" : "", soloWhy);
    }
    if (cutNext && !breathe) len = std::max(len, 1.0);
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
    for (const Shade& h : shades)
      if (x.tick >= h.from && x.tick < h.to) c.v[kCueColour] = float(std::clamp(c.v[kCueColour] + h.colour, -1.0, 1.0));
    c.v[kCueMelody] = x.ch == melody ? 1.0f : 0.0f;
    c.v[kCueTongue] = float(tongue[i]);
    c.v[kCueStrokes] = float(strokePalette(x.ch, p));
    c.v[kCueEra] = float(era + 1);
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
    // Expressive intonation (PJ_STRING_LEAN, 1; 0: none): the melody on a bow leans its semitones toward where they go,
    // as Casals taught it and string players do -- a note rising a semitone into the next (a leading note) PJ_STRING_LEAN_UP
    // (8) cents high, one falling a semitone PJ_STRING_LEAN_DOWN (4) low; the next note within an eighth of its end. The
    // melody only: the inner parts stay in tune with the chord, by ear (src/windear.cc). The Baroque x0.5 (its sharps were
    // not raised: the comma sat the other way), the Romantic x1.25.
    if (in.joins[x.ch] && !in.wind[x.ch] && in.cont[x.ch] && x.ch == melody && nextIn[i] >= 0) {
      static const double kLean = kAll * knob("PJ_STRING_LEAN", 1.0), kUp = knob("PJ_STRING_LEAN_UP", 8), kDown = knob("PJ_STRING_LEAN_DOWN", 4);
      const DirNote& y = nt[nextIn[i]];
      const int step = y.key - x.key;
      if (y.tick - x.tickOff <= div / 2 && (step == 1 || step == -1))
        c.v[kCueIntone] = float(kLean * (baroque ? 0.5 : romantic ? 1.25 : 1.0) * (step > 0 ? kUp : -kDown));
    }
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
  // (the channels a fiddle plays, GM 111, or a violin in a folk tune: most of their notes on it)
  int folkShuffle = 0;
  auto fiddleCh = [&](int c) {
    int f = 0, all = 0;
    for (const auto& m : in.maqam.notes)
      if ((m.ch & 15) == c) ++all, f += m.program == 110 || m.program == 40;
    return all > 0 && 2 * f > all;
  };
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
    const JoinStyle js = d.jazz ? JoinStyle::kJazz : d.amped || (keeps.kit && !baroque) ? JoinStyle::kPlain
                         : baroque ? (bowSolo(ch) ? JoinStyle::kBaroqueBow : JoinStyle::kBaroque) : romantic ? JoinStyle::kRomantic : JoinStyle::kClassical;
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
      j.dbl = in.dblTongue[ch] && tongue[i] > 0;
      j.sigh = sighTo[i] > 0;
      j.vel = x.vel;
      j.ioi = sec(k + 1 < ln.size() ? nt[ln[k + 1]].tick - x.tick : x.tickOff - x.tick, i);
      if (js == JoinStyle::kBaroqueBow) {  // (the phrase's bowing of its quick notes: one draw a phrase, PJ_BAROQUE_SLURS)
        static const bool kVary = knob("PJ_BAROQUE_SLURS", 1) > 0;
        const int p = phraseOf(x.tick);
        Rng r(streamSeed(Stream::kDirectorBowSlurs, uint32_t(ch), uint32_t(p)));
        const double u = r.unit();  // (pairs 0.4, each its own 0.25, three and one 0.15, the beat's in one bow 0.2)
        j.bowPattern = !kVary ? 0 : u < 0.4 ? 1 : u < 0.65 ? 2 : u < 0.8 ? 3 : 0;
      }
      if (k == 0) continue;
      const int q = ln[k - 1];
      const double o = over(q, i);
      j.first = d.cues[i].v[kCuePhraseStart] > 0.5f;
      j.step = x.key - nt[q].key;
      j.velBefore = nt[q].vel;
      j.before = sec(x.tick - nt[q].tick, i);
      j.joined = o >= -0.03 && o <= 0.5 * j.before && !(parts[q] && !(d.cues[q].v[kCuePhraseEnd] > 0.5f && o > 0.003)) && nextIn[q] == i;
    }
    // The bowing by the figure (PJ_BACH_BOWING, 0: the phrase's draw alone; the owner's paste of 2026-12-10 on the
    // Prelude's bowings): each half bar of a bowed Baroque solo read as a broken chord, a scale (5 of its 7 steps a
    // tone or less) or a pedal (every other note one open string's, the others moving: the bariolage), and the
    // phrase's draw read by it, the same draw for the same character (low: the slurred bowings). A broken chord:
    // 3+1+2+2 0.35 (the editions' standard: Becker, Fournier), 3+3+2 0.15, the beat's in one bow 0.15, pairs 0.15,
    // each its own 0.2 (not 3+1 a beat: no edition's). A scale: the beat's in one bow 0.4, the half bar's 0.2 (the sweep to a climax), pairs 0.15, each its
    // own 0.25. A pedal: pairs 0.5 (the stopped note slurred to the open one: the shimmer), the beat's in one bow 0.15,
    // each its own 0.35 (crisp).
    static const bool kFigBow = knob("PJ_BACH_BOWING", 1) > 0;
    if (js == JoinStyle::kBaroqueBow && kFigBow && knob("PJ_BAROQUE_SLURS", 1) > 0)
      for (size_t a0 = 0; a0 < ln.size();) {
        size_t b0 = a0 + 1;
        while (b0 < ln.size() && !(line[b0].beat && line[b0].weight >= 0.55)) ++b0;
        int steps = 0, moves = 0, pedal = 0, alts = 0;
        for (size_t k = a0 + 1; k < b0; ++k) {
          const int st = std::abs(nt[ln[k]].key - nt[ln[k - 1]].key);
          ++moves;
          steps += st >= 1 && st <= 2;
        }
        int open = -1;  // (the pedal: the key on every other note, an open string's on the cello's, viola's or violin's)
        for (int ph = 0; ph < 2 && open < 0; ++ph) {
          const size_t f = a0 + ph;
          if (f >= b0) break;
          const int key = nt[ln[f]].key;
          pedal = alts = 0;
          for (size_t k = f; k < b0; k += 2) { pedal += nt[ln[k]].key == key; ++alts; }
          bool openKey = false;
          for (int o : {28, 33, 36, 38, 43, 45, 50, 55, 57, 62, 64, 69, 76})  // (C2 G2 D3 A3 / G3 D4 A4 E5 / E1 A1 D2 G2)
            openKey |= key == o;
          if (alts >= 3 && pedal == alts && openKey) open = key;
        }
        const int fig = open >= 0 ? 2 : moves >= 3 && steps * 7 >= 5 * moves ? 1 : 0;
        for (size_t k = a0; k < b0; ++k) {
          const double u = [&] { Rng r(streamSeed(Stream::kDirectorBowSlurs, uint32_t(ch), uint32_t(phraseOf(nt[ln[k]].tick)))); return r.unit(); }();
          line[k].bowPattern = fig == 0 ? (u < 0.35 ? 4 : u < 0.5 ? 6 : u < 0.65 ? 0 : u < 0.8 ? 1 : 2)
                             : fig == 1 ? (u < 0.4 ? 0 : u < 0.6 ? 5 : u < 0.75 ? 1 : 2)
                                        : (u < 0.5 ? 1 : u < 0.65 ? 0 : 2);
        }
        a0 = b0;
      }
    std::vector<char> jn = planJoins(line, js, in.tuRu[ch]);
    // The old-time and Irish fiddle's bowing in a folk tune (PJ_FIDDLE_SHUFFLE, 1; 0: the reading's own). The
    // panel, 2026-12-11, on a reel: "That's not a reel, that's Corelli." The shuffle: a bar's eighths in bows of
    // 3 + 3 + 2 (the Georgia shuffle: the bows change on the beat, on the "and" of 2 and on 4, the off-beat
    // bow change the swing of it); a note a quarter or longer, a rest or a leap over an octave starts its own bow.
    if (d.oldTime && fiddleCh(ch) && knob("PJ_FIDDLE_SHUFFLE", 1) > 0) {
      const long e8 = div / 2;
      int slurred = 0;
      for (size_t k = 0; k < ln.size(); ++k) {
        const DirNote& x = nt[ln[k]];
        const long pos = ((x.tick % bar) + e8 / 4) / e8;  // (the eighth it starts on)
        const bool onGrid = std::labs(x.tick % e8 - (x.tick % e8 > e8 / 2 ? e8 : 0)) <= e8 / 8;
        bool bowStart = k == 0 || !onGrid || pos == 0 || pos == 3 || pos == 6 || pos >= 8 || x.tickOff - x.tick >= div;
        if (!bowStart) {
          const DirNote& p = nt[ln[k - 1]];
          bowStart = x.tick - p.tickOff > e8 / 4 || p.tickOff - p.tick >= div || std::abs(x.key - p.key) > 12;
        }
        jn[k] = char(bowStart ? (k == 0 ? kJoinOwn : kJoinTongue) : kJoinSlur);
        slurred += !bowStart;
      }
      folkShuffle += slurred;
    }
    static const bool kShow = knob("PJ_JOINS_SHOW", 0) > 0;
    if (kShow) {  // (each bar's bows: | a new bar, a space a new bow, - a slur, . a brushed note)
      std::string o;
      for (size_t k = 0; k < ln.size(); ++k) {
        if (line[k].bar) o += "\n  |";
        o += k == 0 || jn[k] == kJoinOwn || jn[k] == kJoinTongue ? " " : jn[k] == kJoinSlur ? "-" : ".";
        o += std::to_string(nt[ln[k]].key);
        if (js == JoinStyle::kBaroqueBow && line[k].bar) o += "(" + std::to_string(line[k].bowPattern) + ")";
      }
      std::fprintf(stderr, "  the joins of channel %d:%s\n", ch, o.c_str());
    }
    ++joinParts;
    joinsPlanned[ch] = true;
    // (a bowed Baroque solo: the weight on a slur's first note, the notes after it under the same bow tapering, so a
    // slur is said as one gesture, not as equal notes: +0.06, then -0.04 a note, at most -0.12)
    // The upper voice lit (the owner's paste of 2026-12-06 on fingers and wrist inside a slur: "lightly illuminate the
    // upper melodic notes while letting the bass note resonate underneath", "the top of an arpeggio"): in a slur of a
    // broken chord (its notes spanning a fifth or more), its highest note, not its first, a lift of its own (+0.05,
    // over its place's taper) -- the key velocity's brief burst of bow speed relaxing to the note's body (PJ_VELBODY),
    // the finger's micro-impulse on the arm's steady stroke. Two voices heard: the bass on the bow's start, the
    // tune on the top.
    if (js == JoinStyle::kBaroqueBow)
      for (size_t a0 = 0; a0 < ln.size();) {
        size_t b0 = a0 + 1;
        while (b0 < ln.size() && jn[b0] == kJoinSlur) ++b0;
        if (b0 - a0 >= 2) {
          size_t hi = a0;
          int lo = nt[ln[a0]].key;
          for (size_t k = a0; k < b0; ++k) {
            if (nt[ln[k]].key > nt[ln[hi]].key) hi = k;
            lo = std::min(lo, nt[ln[k]].key);
          }
          const bool lit = hi != a0 && nt[ln[hi]].key - lo >= 7;
          for (size_t k = a0; k < b0; ++k) {
            const size_t m = k - a0;
            double add = m == 0 ? 0.06 : -0.04 * std::min<size_t>(m, 3);
            if (lit && k == hi) add = 0.05 - 0.02 * std::min<size_t>(m, 3);
            float& a = d.cues[ln[k]].v[kCueAccent];
            a = float(std::clamp(a + add * kBaroqueBow, -1.0, 1.0));
          }
        }
        a0 = b0;
      }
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
  if (folkShuffle) std::fprintf(stderr, "  the fiddle's shuffle: the eighths bowed 3 + 3 + 2 to the bar, %d notes slurred\n", folkShuffle);
  // The bell's articulation (PJ_STRINGS_BELL, 1; 0: as before; the owner on the quartet, 2026-12-09: "many notes should
  // be 'bell like', shortened, lightened", with notes on period practice): a bowed ensemble part of the Baroque (x1) or
  // the Classical (x PJ_STRINGS_BELL_CLASSICAL, 0.3: the owner liked the full bell on the quartet, "bell2_strong sounds rather good", but "there are other classical pieces with different kinds of bowing, this is more for baroque") shapes its notes as a period player does (Leopold Mozart 1756,
  // Quantz 1752 XVII, Geminiani 1751): not a modern even legato but each separate stroke let go before the next, its
  // string ringing on out of the lifted bow (the bell's tail; the stroke's own fall is the player's, BowPlayer):
  //   - the slower notes (an eighth or longer, 0.2 s or more) detached, the strong beats fuller (0.16 of the note let
  //     go) than the weak (0.26); a leap (over a whole tone) set apart more (+0.07), a step joined more (-0.06); an
  //     accompanying part (planRoles under 0.5) lighter still (+0.05); a long note (two beats or more) x0.6, its own
  //     fall saying the rest;
  //   - the running notes (quicker) connected, a leap of over a third among them lifted a little (0.12);
  //   - a two-note slur leaned into (+0.06) and its second note released early (0.3) and softer (-0.08);
  //   - a phrase's last note let go more (0.25): the punctuation, the pulse kept;
  //   - the gap at most 0.22 s (a phrase's end 0.3 s); inside a slur nothing (one bow). Not a chord's (a section's,
  //     double stops), nor a bowed Baroque solo's (its own: bowSolo), nor where a rest follows anyway.
  int bellN[4] = {}, bellSwells = 0, bellWalk = 0;  // (detached, runs' leaps lifted, two-note slurs tapered, phrase ends; suspensions swelled, walking notes)
  static const double kBell = knob("PJ_STRINGS_BELL", 1.0);
  const double bellAmt = kBell * std::min(1.0, kAll) * (baroque ? 1.0 : era == 1 ? knob("PJ_STRINGS_BELL_CLASSICAL", 0.3) : 0.0);
  for (int i = 0; bellAmt > 0 && i < n; ++i) {
    const DirNote& x = nt[i];
    const int ch = x.ch, nx = nextIn[i], pv = prevIn[i];
    if (!joinsPlanned[ch] || !in.joins[ch] || in.wind[ch] || !in.cont[ch] || bowSolo(ch) || nx < 0) continue;
    bool chord = false;
    for (int q = i - 1; q >= 0 && nt[q].tick == x.tick && !chord; --q) chord = nt[q].ch == ch;
    for (int q = i + 1; q < n && nt[q].tick == x.tick && !chord; ++q) chord = nt[q].ch == ch;
    if (chord || nt[nx].tick - x.tickOff > div / 16) continue;
    Cue& c = d.cues[i];
    const long dur = std::max(1L, x.tickOff - x.tick);
    const double wrote = double(dur) / div * lenAt(in.tempo, double(x.tick) / div);
    auto slurAt = [&](int j) { return j >= 0 && std::lround(d.cues[j].v[kCueJoin]) == kJoinSlur; };
    const bool slurIn = slurAt(i), slurOn = slurAt(nx);
    // (a suspension held on a bow: the player swells into the clash, messa di voce, peaking late, the others' moving
    // voices under it (the owner's paste of 2026-12-09: "the player holding the suspended note swells subtly into the
    // clash ... once the suspension resolves downward, the resolving bow tapers rapidly"): PJ_BELL_SUSPEND (0.08) of
    // level at 0.6 of the note, where no longer swell is planned)
    static const double kSuspend = knob("PJ_BELL_SUSPEND", 0.08);
    if (diss[i] > 0 && dur >= div && wrote >= 0.4 && c.v[kCueSwell] <= 0 && kSuspend > 0) {
      const float depth = float(kSuspend * bellAmt * std::min(1.0, double(diss[i]) / 0.5));
      c.v[kCueSwell] = depth;
      c.v[kCueSwellPeak] = 0.6f;
      swells[ch].push_back({x.tick, x.tick + long(0.6 * dur), x.tickOff, depth});
      ++bellSwells;
    }
    if (slurOn) {  // (under one bow on: connected; a two-note slur's first leaned into)
      if (!slurIn && !(nextIn[nx] >= 0 && slurAt(nextIn[nx]))) c.v[kCueAccent] = float(std::clamp(c.v[kCueAccent] + 0.06 * bellAmt, -1.0, 1.0));
      continue;
    }
    const int leap = std::abs(nt[nx].key - x.key);
    const double w = weight(x.tick), role = roleOf.empty() ? 0.0 : roleOf[size_t(i)];
    const bool end = c.v[kCuePhraseEnd] > 0.5f;
    double share = 0, most = 0.22;
    int kind = -1;
    if (slurIn && !slurAt(pv)) {  // (a two-note slur's second: released early and softer)
      share = 0.3, kind = 2;
      c.v[kCueAccent] = float(std::clamp(c.v[kCueAccent] - 0.08 * bellAmt, -1.0, 1.0));
    } else if (slurIn) {
      share = 0.1, kind = 0;  // (a longer slur's last note: the bow lifts, not cut)
    } else if (dur < div / 2 || wrote < 0.2) {
      if (leap > 4) share = 0.12, kind = 1;
    } else {
      share = (w >= 0.6 ? 0.16 : 0.26) + (leap > 2 ? 0.07 : leap > 0 ? -0.06 : 0.0) + (role < 0.5 ? 0.05 : 0.0);
      if (dur >= 2 * div) share *= 0.6;
      kind = 0;
    }
    // (the walking bass, a bass's run of beat-long notes: the bell-tone, a clear start and the bow's weight let go so the
    // string rings (the paste: "quarter-note walking basses typically receive a resonant 'bell-tone' envelope"): 0.34;
    // a resolution, the bow tapering rapidly: 0.3)
    const bool beatLong = std::labs(dur - div) <= div / 8;
    if (ch == bass && beatLong && !slurIn && std::labs(nt[nx].tickOff - nt[nx].tick - div) <= div / 8 && (pv < 0 || std::labs(nt[pv].tickOff - nt[pv].tick - div) <= div / 8))
      share = std::max(share, 0.34), kind = std::max(kind, 0), ++bellWalk;
    if (resolves[i] && kind != 2) share = std::max(share, 0.3), kind = std::max(kind, 0);
    if (end) share = std::max(share, 0.25), most = 0.3, kind = 3;
    if (kind < 0 || share <= 0) continue;
    const double gap = std::min(share * wrote, most) * bellAmt;
    const float len = float(1 - gap / wrote);
    if (std::getenv("PJ_BELL_LOG"))
      std::fprintf(stderr, "  (bell ch %d beat %6.2f key %3d dur %.2f s kind %d slur %d/%d: x%.3f, was x%.3f)\n", ch + 1, double(x.tick) / div, x.key, wrote, kind,
                   int(slurIn), int(slurOn), double(len), double(c.v[kCueLength]));
    if (len < c.v[kCueLength] - 1e-4f) {
      c.v[kCueLength] = len;
      c.v[kCueLegato] = 0;
      ++bellN[kind];
    }
  }
  static const bool kOrganCleanLog = knob("PJ_ORGAN_CLEAN_LOG", 1) > 0;
  bool anyNonKey = false;
  for (int p = 21; p < 128; ++p) anyNonKey |= in.program[p] > 0;
  const bool organOnlyLog = kOrganCleanLog && !anyNonKey && in.drums.empty();
  if (bellAmt > 0 && !organOnlyLog && bellN[0] + bellN[1] + bellN[2] + bellN[3] + bellSwells)
    std::fprintf(stderr, "  the strings' bell articulation (x%.2f): %d notes detached, %d running leaps lifted, %d two-note slurs tapered, %d phrase ends let go; %d walking-bass bell-tones, %d suspensions swelled into\n",
                 bellAmt, bellN[0], bellN[1], bellN[2], bellN[3], bellWalk, bellSwells);
  // The ensemble's bowings agreed (PJ_ENSEMBLE_BOWING, 1; 0: each part its own): string players who play together mark
  // their parts alike, the leader's way (the melody's, else the first violin's: the lowest channel). Where two bowed
  // parts move in the same rhythm (a note on the same tick, the note before on the same tick and the next too), the
  // follower takes the leader's join into it (its slur, its change of bow) and the leader's length on the note before
  // and on this one: the same strokes, the same short notes, so their bowing (below) goes the same way too.
  int agreed = 0;
  if (knob("PJ_ENSEMBLE_BOWING", 1) > 0) {
    std::vector<int> bowCh;
    for (int ch = 0; ch < 16; ++ch)
      if (joinsPlanned[ch] && in.joins[ch] && !in.wind[ch]) bowCh.push_back(ch);
    if (bowCh.size() >= 2) {
      // (per channel: its onsets, one note each (the first at a tick), in order)
      std::vector<std::vector<int>> on(16);
      for (int i = 0; i < n; ++i)
        if (on[nt[i].ch].empty() || nt[on[nt[i].ch].back()].tick != nt[i].tick) on[nt[i].ch].push_back(i);
      auto find = [&](int ch, long t) -> int {  // (its index in on[ch], -1: none)
        const auto& v = on[ch];
        auto it = std::lower_bound(v.begin(), v.end(), t, [&](int i, long tt) { return nt[i].tick < tt; });
        return it != v.end() && nt[*it].tick == t ? int(it - v.begin()) : -1;
      };
      std::vector<int> leaderAt;
      for (int lead : bowCh) {
        const auto& lv = on[lead];
        for (size_t k = 1; k < lv.size(); ++k) {
          const int i = lv[k], q = lv[k - 1];
          const long nextT = k + 1 < lv.size() ? nt[lv[k + 1]].tick : -1;
          for (int f : bowCh) {
            if (f == lead) continue;
            const int kf = find(f, nt[i].tick);
            if (kf < 1) continue;
            const auto& fv = on[f];
            const int j = fv[size_t(kf)], pq = fv[size_t(kf - 1)];
            if (nt[pq].tick != nt[q].tick || nt[pq].tickOff != nt[q].tickOff) continue;
            if ((size_t(kf) + 1 < fv.size() ? nt[fv[size_t(kf) + 1]].tick : -1) != nextT) continue;
            // (who leads here: the melody's part, else the lower channel)
            const bool lm = d.cues[i].v[kCueMelody] > 0.5f, fm = d.cues[j].v[kCueMelody] > 0.5f;
            if (fm && !lm) continue;
            if (lm == fm && f < lead) continue;
            bool changed = false;
            for (int dim : {int(kCueJoin)})
              if (d.cues[j].v[dim] != d.cues[i].v[dim]) d.cues[j].v[dim] = d.cues[i].v[dim], changed = true;
            for (int dim : {int(kCueLength), int(kCueLegato)}) {
              if (d.cues[pq].v[dim] != d.cues[q].v[dim]) d.cues[pq].v[dim] = d.cues[q].v[dim], changed = true;
              if (d.cues[j].v[dim] != d.cues[i].v[dim]) d.cues[j].v[dim] = d.cues[i].v[dim], changed = true;
            }
            agreed += changed;
          }
        }
      }
      std::fprintf(stderr, "  the ensemble's bowings agreed (%zu bowed parts): %d notes took the leader's join or length\n", bowCh.size(), agreed);
    }
  }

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
      // (PJ_TUTTI_DYNSPAN=1.65, OrchestraReview Together #10: in conducted orchestral pieces,
      // expand the piece-relative dynamic span around the median mark so mf (v80) -> f (v96)
      // moves 4-6 dB(A) instead of ~2.6 dB while v == ref stays unchanged and non-orchestral
      // pieces are bit-identical; 1.0: prior span.)
      static const double kTuttiSpan = knob("PJ_TUTTI_DYNSPAN", 1.65);
      const double spanMul = d.conducted > 0 ? kTuttiSpan : 1.0;
      const double spanCap = d.conducted > 0 && kTuttiSpan > 1.0 ? 0.45 : 0.4;
      auto levelOf = [&](float v) { return float(wl * kVelLine * std::clamp(spanMul * 33.3 * std::log10(std::max(1.0f, v) / ref) / 20, -spanCap, spanCap)); };
      ++lineParts;
      for (size_t k = 0; k < rd.size(); ++k) {
        if (!ridden) velLine[ch].push_back({part[k].tick, part[k].tickOff, levelOf(rd[k].line), levelOf(rd[k].lineEnd)});
        // (ridden: the velocities' own line kept in the keys as far as believed: a notation program's p and f
        // beside the ride, changing only at its sections; a jitter's or a beat pattern's not)
        const float own = ridden ? float(kRideLine) * wl * (rd[k].line - ref) : 0.0f;
        d.keyVel[idx[k]] = std::clamp(int(std::lround(ref + own + wa * rd[k].accent)), 1, 127);
        // (the body keeps PJ_VELBODY of the accent; a short note all of it: an eighth or less, from there less up to a quarter.
        // PJ_VELBODY_LONG, 1: a whole note (len >= 3.5 beats, ramping from 2.5) is a sustained dynamic level, not an accent
        // whose body drops back down, leaving half-note accents at len = 2 untouched. OrchestraReview Flute #6; 0: as before.)
        static const double kBody = knob("PJ_VELBODY", 0.12);
        static const bool kBodyLong = knob("PJ_VELBODY_LONG", 1) > 0;
        if (kBody >= 0 && kBody < 1) {
          const double len = double(part[k].tickOff - part[k].tick) / div;
          double keep = kBody + (1 - kBody) * std::clamp((1.0 - len) / 0.5, 0.0, 1.0);
          if (kBodyLong) keep = std::max(keep, kBody + (1 - kBody) * std::clamp((len - 2.5) / 1.0, 0.0, 1.0));
          d.bodyVel[idx[k]] = std::clamp(int(std::lround(ref + own + keep * wa * rd[k].accent)), 1, 127);
        }
        lineGlides += rd[k].lineEnd != rd[k].line;
        lineAccents += rd[k].accent > 0;
      }
    }
  }

  // --- Each part's level: the arc, the melody a little over the others, its swells.
  static const bool kUnisonEven = knob("PJ_DIRECTOR_UNISON_EVEN", 1) > 0;
  std::vector<std::pair<long, int>> melTicks;
  if (kUnisonEven && channels >= 2 && melody >= 0) {
    for (int i = 0; i < n; ++i)
      if (nt[i].ch == melody) melTicks.push_back({nt[i].tick, nt[i].key % 12});
    std::sort(melTicks.begin(), melTicks.end());
  }
  for (int ch = 0; ch < 16; ++ch) {
    // (a part that does not hold its tone, a piano's: skipped only where the file really rides it; one setting at its start is
    // no ride. PJ_DIRECTOR_RIDDENANY 1: any such controller, as before)
    static const bool kAnyRide = knob("PJ_DIRECTOR_RIDDENANY", 0) > 0;
    const bool rode = kAnyRide || in.cont[ch] || in.wind[ch] ? in.ridden[ch] : in.rides[ch];
    if (chNotes[ch] == 0 || rode || (self && !speaks(ch))) continue;
    // Unison/octave-doubled part balance (PJ_DIRECTOR_UNISON_EVEN=1, OrchestraReview Together #5):
    // if a non-melody channel doubles the melody in unison/octave on >= 40% of its notes, don't duck it -0.02.
    bool doublesMelody = false;
    if (!melTicks.empty() && ch != melody) {
      int matched = 0, total = 0;
      const long coWin = std::max(1L, long(div / 4));
      for (int i = 0; i < n; ++i) {
        if (nt[i].ch != ch) continue;
        ++total;
        const int pc = nt[i].key % 12;
        auto it = std::lower_bound(melTicks.begin(), melTicks.end(), std::make_pair(nt[i].tick - coWin, -1));
        for (; it != melTicks.end() && it->first <= nt[i].tick + coWin; ++it)
          if (it->second == pc) { ++matched; break; }
      }
      doublesMelody = total > 0 && 5 * matched >= 2 * total;
    }
    const float off = float(kDyn * (channels < 2 ? 0.0 : (ch == melody || doublesMelody) ? 0.05 : -0.02));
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
  if (kLines && !d.phrases.empty() && !(d.machine && !d.acts)) {  // (an electronic piece left as set: no line drawn over its steps)
    LineSetting ls;
    ls.div = div;
    ls.bar = bar;
    ls.end = lastOff + bar;
    std::vector<double> q4;
    for (const DirTempo& x : in.tempo) q4.push_back(x.len);
    if (!q4.empty()) { std::nth_element(q4.begin(), q4.begin() + q4.size() / 2, q4.end()); ls.quarter = q4[q4.size() / 2]; }
    ls.style = d.jazz ? 3 : d.amped || (keeps.kit && !baroque && d.conducted <= 0) ? 4 : soloBow ? 5 : baroque ? 0 : romantic ? 2 : 1;
    ls.phrases = d.phrases;
    // (the terraces; an orchestra's, the conductor's hairpins, each part's own shaping the less)
    if (baroque || d.conducted > 0)
      for (const auto& a : arc) ls.base.push_back({a.first, (baroque ? 1.0 : d.conducted) * 20 * (a.second - 0.5)});
    ls.conductor = d.conducted;
    {  // (a string ensemble alone: its tune stands out more over the others, LineSetting::under)
      int bowedN = 0, otherN = 0;
      for (int c = 0; c < 16; ++c)
        if (chNotes[c] >= 8) (in.joins[c] && !in.wind[c] && in.cont[c] ? bowedN : otherN) += 1;
      static const double kUnderStrings = knob("PJ_LINE_UNDER_STRINGS", 2.5);
      if (bowedN >= 2 && otherN == 0 && !keeps.kit) ls.under = kUnderStrings;
    }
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
      static const char* const kLs[] = {"Baroque", "Classical", "Romantic", "jazz", "pop", "Baroque solo bow"};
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
    // (not said where no part has a player's vibrato: the keyboards, the mallets and the organs, GM 0-20 (OrchestraReview,
    // keyboards 13))
    bool vibrating = false;
    for (int p = 21; p < 128; ++p) vibrating |= in.program[p] > 0;
    d.summary = outWhy + (vibrating ? "\n  the vibrato planned for every part (only that: the rest is the file's)" : "") + lineWhy;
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
    if (reedRuns > 0) {
      std::snprintf(b2, sizeof b2, "\n  oboe, bassoon: %d fast runs double-tongued (tu-ku, du-gu)", reedRuns);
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
  int breaks = 0;
  const double endBeat = double(lastOff) / div, lastBeat = double(lastOn) / div;
  // (a file whose beats were found from its notes (in.ownTime): its time is its performance's, none of this)
  if (!in.ownTime) {
    size_t i = 0;
    while (i < heard.size()) {
      size_t j = i;
      std::set<int> chs;
      long minOff = 1L << 60, maxOffC = 0;
      while (j < heard.size() && heard[j].tick == heard[i].tick) {
        chs.insert(heard[j].ch);
        minOff = std::min(minOff, heard[j].tickOff);
        maxOffC = std::max(maxOffC, heard[j].tickOff);
        ++j;
      }
      const long T = heard[i].tick;
      const bool together = int(chs.size()) >= std::max(1, (channels + 1) / 2) && (channels > 1 || j - i >= 2);
      if (together && T != lastOn && minOff - T >= 2 * div && minOff - T >= 2 * modeIoi && j < heard.size() &&
          heard[j].tick >= maxOffC + div / 2) {
        // (nothing else may sound through it)
        bool alone = true;
        for (size_t q = 0; q < i && alone; ++q) alone = inRoll[q] || heard[q].tickOff <= T + div / 8;  // (a roll into the chord goes on)
        // (a drummer who plays on alone, two strokes or more: a break, in time, not a fermata)
        const auto a = std::upper_bound(keeps.strokes.begin(), keeps.strokes.end(), T + div / 8);
        const auto b = std::lower_bound(keeps.strokes.begin(), keeps.strokes.end(), heard[j].tick - div / 8);
        if (alone && b - a >= 2) ++breaks;
        else if (alone) {
          const double b0 = double(T) / div, b1 = double(maxOffC) / div, b2 = double(heard[j].tick) / div;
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
    if (cb > 1 && cb < lastBeat - 1) st.push_back({cb - 0.5, cb, 1 + (gFreeTime && !keeps.kit ? 0.12 : 0.08) * kRit});
  }
  const double barBeats = double(bar) / div;
  const double ritLen = std::max(2.0, std::min(lastBeat, bars >= 16 ? 2 * barBeats : barBeats));
  // (a dance tune ends in time; a jazz drummer's piece the more so the faster it goes: whole to 100 a minute, none from 170)
  const double jazzRit = d.jazz && keeps.kit ? std::clamp((170 - 60 / std::max(0.05, lenAt(in.tempo, lastBeat))) / 70, 0.0, 1.0) : 1.0;
  const double ritDepth = in.ownTime || d.folk || d.machine ? 0.0 : (baroque ? 0.14 : 0.22) * kRit * jazzRit;
  // (whether the groove is the time in phrase p: everywhere in a band's piece with a drummer; in an orchestra's where the
  // drums keep it, a march, and not in the song after it)
  auto drummed = [&](int p) { return (keeps.kit && d.conducted <= 0) || keeps.in(d.phrases[p].first, d.phrases[p].second); };
  // A phrase's own time, given back (Phrasing.md 2.3; PJ_RUBATO, 1): a little forward into its crest (the
  // melody's highest note: -1.5 % Classical, -2.5 % Romantic, -0.8 % Baroque over up to two quarters before
  // it), a linger on the crest (+4, +6, +2 % over its note, half a quarter to a quarter: an agogic weight),
  // and the difference paid back over the rest of the phrase (at most 4 % quicker; less linger where the
  // rest is short), so the phrase ends on its written time and the beat after it is on time. Not under a
  // drummer (the groove is the time: Microtiming.md), not where the file has a tempo map of its own, not a
  // phrase with a fermata or the final ritardando in it. The piece's climax breath stays on top, not paid.
  int rubatos = 0;
  if (static const double kRubato = knob("PJ_RUBATO", 1.0); kRubato > 0 && in.tempo.size() <= 1) {
    // (a Baroque soloist on a bow: the Classical player's, a solo's own time)
    // (-rubato: the linger twice as much, the time not paid back: below)
    const double kFree = gFreeTime ? 2.0 : 1.0, payMax = 0.04 * kFree;
    const double push = kFree * kRubato * (baroque && !soloBow ? 0.008 : romantic ? 0.025 : 0.015);
    const double lean = kFree * kRubato * (baroque && !soloBow ? 0.02 : romantic ? 0.06 : 0.04);
    for (int p = 0; p < np; ++p) {
      if (climax[p] < 0 || drummed(p)) continue;
      const double s = double(d.phrases[p].first) / div, e = double(d.phrases[p].second) / div;
      const double cb = double(nt[climax[p]].tick) / div;
      // (a bowed solo's running notes: the crest a sixteenth among many; its beat leaned on, a beat pressed into it,
      // else the push outweighs the linger and no phrase has any)
      const double lc = soloBow ? 1.0 : std::clamp(double(nt[climax[p]].tickOff - nt[climax[p]].tick) / div, 0.5, 1.0);
      const double lf = std::min(soloBow ? 1.0 : 2.0, cb - s), pay = e - (cb + lc);
      if (e > lastBeat - ritLen) continue;
      bool clear = true;
      for (const Stretch& f : fermataSt) clear &= f.to <= s || f.from >= e;
      if (!clear) continue;
      if (gFreeTime) {  // (-rubato: the crest lingered on, nothing pressed, nothing paid back)
        st.push_back({cb, cb + lc, 1 + lean});
        ++rubatos;
        continue;
      }
      if (pay < 1) continue;
      double g = lean, x = (g * lc - push * lf) / pay;
      if (x > payMax) { g = (payMax * pay + push * lf) / lc; x = payMax; }
      if (g <= 0 || x <= 0) continue;
      if (lf > 0) st.push_back({cb - lf, cb, 1 - push});
      st.push_back({cb, cb + lc, 1 + g});
      st.push_back({cb + lc, e, 1 - x});
      ++rubatos;
    }
  }
  // Phrase-final tempo lengthening for Classical and Romantic ensembles (OrchestraReview Together #6;
  // PJ_PHRASE_FINAL_SLOW, 1): lengthen the last 1.5 beats of each phrase by 4-8 % scaled by cadence
  // weight, keeping mean tempo within 1-2 %, with no catch-up needed at a breath. 0: off.
  if (static const double kFinalSlow = knob("PJ_PHRASE_FINAL_SLOW", 1.0);
      kFinalSlow > 0 && channels >= 2 && !gFreeTime && !baroque && !in.ownTime && !d.folk && !d.machine && in.tempo.size() <= 1 && np > 0) {
    const double baseSlow = kFinalSlow * kRit * (romantic ? 0.08 : 0.055);
    for (int p = 0; p < np; ++p) {
      const double s = double(d.phrases[p].first) / div, e = double(d.phrases[p].second) / div;
      if (e - s < 4.0 || e > lastBeat - ritLen || drummed(p)) continue;
      bool clear = true;
      for (const Stretch& f : fermataSt) clear &= f.to <= s || f.from >= e;
      if (!clear) continue;
      // (cadence weight: stronger when the phrase is >= 8 beats or closes with a longer note/breath)
      double cad = e - s >= 8.0 ? 1.0 : 0.72;
      double endLen = 0;
      for (size_t i = 0; i < nt.size(); ++i) {
        const double off = double(nt[i].tickOff) / div;
        if (off > e - 1.5 && off <= e + 0.05) endLen = std::max(endLen, double(nt[i].tickOff - nt[i].tick) / div);
      }
      if (endLen >= 1.5) cad = std::min(1.15, cad * 1.15);
      const double span = std::min(1.5, 0.25 * (e - s));
      st.push_back({e - span, e, 1 + baseSlow * cad});
    }
  }
  // The soloist's own time (-rubato, gFreeTime): the tempo map is the phrasing's, as performers' timing is measured
  // (Todd 1992, "The dynamics of dynamics: a model of musical expression", JASA 91; Repp 1992, 28 pianists'
  // Traumerei; Friberg, Bresin and Sundberg 2006, the KTH rules: phrase arch, punctuation, harmonic charge, final
  // ritard). Each level of the phrasing an arch, the written time ~40 % in, broadening to its end and a little at its
  // start, never quicker than written (rubato broadens where it matters; no time paid back): the phrase A (Baroque 10 %, Classical 12 %,
  // Romantic 18 %: soloists' local tempo in the suites, and Repp's Traumerei, move this much and more), its halves A / 3, the piece one arch A / 3 to its climax and broadening after; a breath between
  // phrases (a caesura, 80 / 100 / 150 ms on the phrase's last half beat); the time before a dissonance on a beat in
  // the tune taken (A / 2 over the quarter before it: a lean); the crest lingered on twice as long, nothing pressed
  // into it nor paid back after (above), the final ritardando 1.5 x, the climax's breath 1.5 x. Not
  // under a drummer (the groove keeps the time), not a file with its own time.
  int freeArches = 0, freeBreaths = 0, freeLeans = 0;
  double freeTime = 0;
  if (gFreeTime && !keeps.kit && !in.ownTime && in.tempo.size() <= 1 && np > 0) {
    const double A = baroque ? 0.10 : romantic ? 0.18 : 0.12;
    const double until = lastBeat - ritLen;  // (the final ritardando's own from there)
    // (an arch over [a, b): its slowness by place u, none at c (the written time), all of amp at the end, 0.4 of it
    // at the start; never quicker than written: the owner, 2026-12-06, "rubato mostly opts for making things slower
    // where it makes sense")
    auto arch = [&](double a, double b, double amp, double c) {
      b = std::min(b, until);
      if (b - a < 1) return;
      const double step = std::min(0.25, (b - a) / 16);
      for (double x = a; x < b - 1e-9; x += step) {
        const double u = (std::min(b, x + step) - a - 0.5 * step) / (b - a);
        const double g = u < c ? 0.4 * (c - u) * (c - u) / (c * c) : (u - c) * (u - c) / ((1 - c) * (1 - c));
        st.push_back({x, std::min(b, x + step), 1 + amp * g});
      }
      ++freeArches;
    };
    for (int p = 0; p < np; ++p) {
      const double s0 = double(d.phrases[p].first) / div, e0 = double(d.phrases[p].second) / div;
      arch(s0, e0, A, 0.4);
      arch(s0, 0.5 * (s0 + e0), A / 3, 0.4);
      arch(0.5 * (s0 + e0), e0, A / 3, 0.4);
      if (p + 1 < np && e0 < until && e0 - s0 >= 2) {  // (the caesura)
        const double breath = baroque ? 0.08 : romantic ? 0.15 : 0.10, q = lenAt(in.tempo, e0 - 0.5);
        st.push_back({e0 - 0.5, e0, 1 + breath / (0.5 * q)});
        ++freeBreaths;
        freeTime += breath;
      }
    }
    const double cTop = top >= 0 && climax[top] >= 0 && lastBeat > 0 ? std::clamp(double(nt[climax[top]].tick) / div / lastBeat, 0.3, 0.8) : 0.6;
    arch(0, lastBeat, A / 3, cTop);
    for (int i = 0; i < n; ++i) {  // (the lean before a dissonance in the tune, and on through its resolution)
      if (nt[i].ch != melody || diss[i] <= 0 || weight(nt[i].tick) < 0.35) continue;
      const double b = double(nt[i].tick) / div;
      if (b < 1 || b > until - 1) continue;
      st.push_back({b - 1, b, 1 + 0.5 * A * std::min(1.0, double(diss[i]))});
      ++freeLeans;
    }
  }
  const double ritFree = gFreeTime && !keeps.kit && !in.ownTime ? 1.5 : 1.0;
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
      f *= 1 + ritFree * ritDepth * u * u;
    } else if (mid >= lastBeat && !in.ownTime) {
      f *= 1 + (0.3 + ritDepth) * std::min(1.0, kRit);
    }
    const double len = lenAt(in.tempo, b0) * f;
    if (d.tempo.empty() || std::fabs(d.tempo.back().len - len) > 1e-12) d.tempo.push_back({t, b0, len});
    t += (b1 - b0) * len;
  }
  if (in.ownTime) d.tempo = in.tempo;  // (exactly its own: its map may begin before 0 s, a pickup's bar)
  if (const char* f = std::getenv("PJ_TEMPO_DUMP"))  // (the tempo map planned: beat, seconds a quarter)
    if (FILE* o = std::fopen(f, "w")) {
      for (const DirTempo& x : d.tempo) std::fprintf(o, "%.4f %.6f\n", x.beat, x.len);
      std::fclose(o);
    }

  // --- What it decided.
  static const char* const kStyle[] = {"unknown", "Baroque", "Classical", "Romantic"};
  // (A string of any length: a long piece with every line below to say needs more than 800 bytes.)
  std::string sum = strf("director: %s%s, %s; %.0f bars of %g quarters; %d phrases%s; melody on channel %d%s\n",
                         d.idiom.empty() ? kStyle[d.style] : d.idiom.c_str(), gStyle >= 0 ? " (-style)" : "",
                         !d.idiom.empty() ? strf("%s: the beats' accents, no arc, no ornaments%s", d.idiomWhy.c_str(), d.folk ? ", no final rit." : "").c_str() :
                         in.catalogue && knob("PJ_DIRECTOR_IDIOM", 1) > 0 && baroque && !soloBow ? "a Baroque catalogue's number: terraced dynamics" :
                         baroque && !soloBow ? "terraced dynamics" : soloBow ? "a bowed solo: hairpins to each phrase's crest, one arc to the climax" : "hairpins to each phrase's climax", bars, barBeats, np,
                         echoes ? (", " + std::to_string(echoes) + " echoes").c_str() : "", melody + 1,
                         bass >= 0 ? (", bass on " + std::to_string(bass + 1)).c_str() : "");
  if (rolled || hpsiHeld)
    sum += strf("  harpsichord: %d chords rolled (%d broadly, as pillars), %d broken-chord tones held on\n",
                        rolled, broad, hpsiHeld);
  if (agogics)
    sum += strf("  %s: %d notes that matter come late (agogic accents), %.0f ms on average\n", soloBow ? "the bowed solo" : "harpsichord", agogics, agogicMs / agogics);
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
  if (tpReleased) sum += strf("%d longer trumpet notes released early in the tutti (a natural trumpet's); ", tpReleased);
  if (obReleased) sum += strf("%d of %d longer double-reed notes given air in the tutti (x%.2f on average); ", obReleased, obLong, obShare / obReleased);
  if (soloLong)
    sum += strf("Baroque solos: %d long notes followed by another, %d trumpet and %d double-reed notes given air (x%.2f on average), "
                "kept %d slurred, %d syncopes over the bar, %d suspensions; ", soloLong, soloReleased[0], soloReleased[1],
                soloReleased[0] + soloReleased[1] ? soloShare / (soloReleased[0] + soloReleased[1]) : 1.0, soloKept[0], soloKept[1], soloKept[2]);
  if (breaks) sum += strf("%d breaks: the drummer keeps the time; ", breaks);
  if (runs) sum += strf("%d runs leaning onward over the bar line into the notes they reach; ", runs);
  if (rubatos) sum += strf("%d phrases pressing into their crests and leaning on them, the time given back; ", rubatos);
  if (freeArches)
    sum += strf("the soloist's own time (-rubato): %d arches (phrases, their halves, the piece), %d breaths between phrases "
                "(%.1f s), %d leans before dissonances, the final rit. x1.5; ", freeArches, freeBreaths, freeTime, freeLeans);
  else if (gFreeTime)
    sum += strf("-rubato: not taken (%s); ", keeps.kit ? "a drummer keeps the time" : in.ownTime ? "the file's own time" : "the file's tempo map");
  if (in.ownTime) sum += "the time the file's own (its beats found from its notes)\n";
  else if (ritDepth <= 0) sum += "no final rit. (a dance tune's or a sequencer's time), the last chord held\n";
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
    if (reedRuns > 0) sum += strf("  oboe, bassoon: %d fast runs double-tongued (tu-ku, du-gu)\n", reedRuns);
  }
  if (repeated) sum += strf("  %d repeats (a bar or more said again at once): keyed long / mid / short in turn\n", repeated);
  if (!shades.empty())
    sum += strf("  repetitions by what they do: %d echoes (softer, towards the fingerboard), %d steps of rising sequences (more, "
                "nearer the bridge), %d of falling ones (less), %d sections said again (the second pass more)\n",
                echoesSaid, rising, falling, sections);
  sum += strf("  vibrato: %s; articulation: %s  (%s)",
                baroque ? "an ornament, long notes only" : romantic ? "always, widest at the climaxes" : "light, on the longer notes",
                soloBow ? "the beats' quick notes bowed by the phrase (in one bow, in pairs, each its own, three and one), the separate strokes on the string, the line carried over the joins"
                : baroque ? "detached, leaps and before strong beats more" : "legato, a breath at each phrase end", why);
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
      // (a bowed solo's: its growth the phrase's hairpin, not a broken chord's rise in level as it climbs, which
      // would take every downbeat's bass note up-bow)
      if (bowSolo(ch) && !arc.empty()) {
        auto arcAt = [&](long t) {
          auto hi = std::lower_bound(arc.begin(), arc.end(), std::make_pair(t, -1e9f));
          if (hi == arc.begin()) return double(arc.front().second);
          if (hi == arc.end()) return double(arc.back().second);
          auto lo = hi - 1;
          return lo->second + (hi->second - lo->second) * double(t - lo->first) / std::max(1.0, double(hi->first - lo->first));
        };
        strokes[s].grow = arcAt(nt[ln[e]].tickOff) - arcAt(nt[ln[a]].tick);
      }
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
  // --- The ornaments a player adds (PJ_ORNAMENTS, 1; 0: none. The owner, 2026-12-06: "figure out how to do
  // ornamentations"; heard on BWV 1007's Sarabande and Menuet I: "the ornamented ... 'after' sounded ok", on). Not written in the file, as the music was not: the player's graces (C. P. E. Bach's Versuch
  // 1753, Quantz 1752, Tartini's Traite des agremens, Geminiani 1751; Neumann, Ornamentation in Baroque and
  // Post-Baroque Music): where the line asks, by the style.
  //   - The cadential trill (tremblement appuye): the note before a phrase's arrival that falls a step onto it, an
  //     eighth or longer: begun on the note above and leaned on (its first quarter, the appui), then alternating,
  //     quicker as it goes (6 to 11 notes a second), stopping on the main note a fifth of it before the arrival
  //     (the point d'arret). Baroque and Classical.
  //   - The appoggiatura: a long note on a beat (a quarter or longer, half a second or more) reached by a fall, or a
  //     phrase's last note reached from above by a step: the note above it leaned on for a third of it (half in a
  //     Classical slow movement), the main note after it the resolution. Reached from below by a step at a phrase's
  //     end: the port de voix, the note below.
  //   - The mordent (pince): a note on a beat, an eighth or longer, reached by a step up: main, the note below, main,
  //     each of the first two ~1/14 s. Baroque.
  //   - The turn (doublé) on a long note (a half or longer, not a phrase's end) going on a step up: half of it held,
  //     then above, main, below, main into the next. Baroque.
  // The neighbours from what sounds round it (the pitches of every part within a beat: the harmony's, not a scale's),
  // a semitone or a tone. Never in running notes (under an eighth), a chord or double stop, a written trill, a note
  // the line leaves before its time; only the tune (the melody's channel) and a bowed solo. How many of the places
  // take one (Rng by the channel): the cadential trill 0.85, the appoggiatura 0.5, the mordent 0.3, the turn 0.3,
  // x1.6 in a section said again (its second pass: "repeats ... are occasions to vary ... ornamentation") and x0.5
  // in an echo; a slow piece (a quarter of 0.75 s or more) x1.3, a quick one (under 0.45 s) x0.5 but its trills.
  // PJ_ORNAMENTS scales the chances (1: these); PJ_ORNAMENT_LOG prints each.
  int ornN[4] = {};
  if (static const double kOrn = knob("PJ_ORNAMENTS", 1.0); kOrn > 0 && d.acts && !romantic && d.idiom.empty() && n > 0) {
    static const bool kLog = std::getenv("PJ_ORNAMENT_LOG") != nullptr;
    const double q0 = lenAt(in.tempo, 0);
    const double pace = q0 >= 0.75 ? 1.3 : q0 < 0.45 ? 0.5 : 1.0;
    std::vector<Rng> rng;
    for (int c = 0; c < 16; ++c) rng.emplace_back(streamSeed(Stream::kOrnament, uint32_t(c)));
    // (the pitches sounding within a beat of t, every part: a pitch class's weight)
    auto near = [&](long t) {
      std::array<double, 12> pc{};
      for (const DirNote& y : nt)
        if (y.tickOff > t - div && y.tick < t + div) pc[size_t(y.key % 12)] += 1;
      return pc;
    };
    auto neighbour = [&](int key, int dirn, long t) {  // (+1 above, -1 below: a semitone or a tone, the one that sounds)
      const std::array<double, 12> pc = near(t);
      const int a = key + dirn, b = key + 2 * dirn;
      const double wa = pc[size_t(((a % 12) + 12) % 12)], wb = pc[size_t(((b % 12) + 12) % 12)];
      return wa > wb ? a : wb > wa ? b : (dirn > 0 ? b : a);  // (none heard: a tone above, a semitone below)
    };
    auto shadeAtTick = [&](long t) {
      double v = 1;
      for (const Shade& h : shades)
        if (t >= h.from && t < h.to) v *= h.level > 0.05 && h.colour > 0.25 ? 1.6 : h.level < -0.1 ? 0.5 : 1.0;
      return v;
    };
    for (int i = 0; i < n; ++i) {
      const DirNote& x = nt[i];
      if (!(x.ch == melody || bowSolo(x.ch)) || trillAt[i] || (prevIn[i] >= 0 && trillAt[prevIn[i]])) continue;
      bool chord = false;
      for (int q = i - 1; q >= 0 && nt[q].tick == x.tick && !chord; --q) chord = nt[q].ch == x.ch;
      for (int q = i + 1; q < n && nt[q].tick == x.tick && !chord; ++q) chord = nt[q].ch == x.ch;
      if (chord) continue;
      // (the upper voice of a line that implies two: not a note well under the part's others within a bar of it)
      {
        std::vector<int> around;
        for (int q = std::max(0, i - 24); q < std::min(n, i + 24); ++q)
          if (nt[q].ch == x.ch && std::labs(nt[q].tick - x.tick) <= bar) around.push_back(nt[q].key);
        std::nth_element(around.begin(), around.begin() + around.size() / 2, around.end());
        if (!around.empty() && x.key < around[around.size() / 2] - 4) continue;
      }
      const int nx = nextIn[i], pv = prevIn[i];
      const long dur = (nx >= 0 ? std::min(nt[nx].tick, x.tickOff) : x.tickOff) - x.tick;
      const double secs = double(dur) / div * lenAt(in.tempo, double(x.tick) / div);
      if (dur < div / 2 || secs < 0.18) continue;
      const int p = phraseOf(x.tick);
      const bool last = nx < 0 || phraseOf(nt[nx].tick) != p;
      const double w = weight(x.tick);
      const int from = pv >= 0 && x.tick - nt[pv].tickOff < div / 4 ? x.key - nt[pv].key : 0;  // (+: reached from below)
      const int to = nx >= 0 ? nt[nx].key - x.key : 0;
      const double sh = shadeAtTick(x.tick);
      Rng& r = rng[size_t(x.ch)];
      Direction::Orn o{i, {}, x.tick, ""};
      // (the cadential trill: falls a step onto the next phrase's first note, or onto a strong beat that ends this one)
      // (an arrival: a step down onto a stronger beat, the note there as long as this one or longer (an eighth at least), or
      // a phrase's end)
      const long nxDur = nx >= 0 ? (nextIn[nx] >= 0 ? std::min(nt[nextIn[nx]].tick, nt[nx].tickOff) : nt[nx].tickOff) - nt[nx].tick : 0;
      const bool cadence = nx >= 0 && (to == -1 || to == -2) && weight(nt[nx].tick) >= 0.6 && w < weight(nt[nx].tick) &&
                           (nxDur >= std::max(dur, long(div / 2)) || phraseOf(nt[nx].tick) != p || d.cues[nx].v[kCuePhraseEnd] > 0.5f);
      if (cadence && r.unit() < std::min(1.0, kOrn * 0.85 * sh * std::max(1.0, pace))) {
        const int up = neighbour(x.key, +1, x.tick);
        const long appui = dur / 4, stop = x.tick + dur - dur / 5;  // (stop: the point d'arret, a tick)
        long t = x.tick;
        o.seg.push_back({t, up});
        t += appui;
        bool high = false;
        while (true) {
          const double u = double(t - x.tick) / dur;
          const double rate = 6 + 5 * std::clamp((u - 0.25) / 0.55, 0.0, 1.0);  // (notes a second)
          // (a short note's trill quicker, four notes at least in it, never over 14 a second: the short tremblement)
          const double qn = lenAt(in.tempo, double(t) / div);
          const long fastest = std::max(1L, long(div / (14 * qn)));
          const long step = std::max(fastest, std::min(long(div / (rate * qn)), (stop - x.tick - appui) / 4));  // (four changes at least)
          if (t + step > stop) break;
          o.seg.push_back({t, high ? up : x.key});
          high = !high;
          t += step;
        }
        if (o.seg.size() >= 3) {
          if (o.seg.back().second == x.key) o.seg.pop_back();  // (its last change onto the note above: the main note follows)
          // (the main note from the last change on: the point d'arret)
          long lastAt = x.tick;
          for (auto& sg : o.seg) lastAt = sg.first;
          const long step = o.seg.size() >= 2 ? o.seg.back().first - o.seg[o.seg.size() - 2].first : dur / 8;
          o.mainAt = std::min(stop, lastAt + std::max(1L, step));
          o.kind = "cadential trill";
          ++ornN[0];
        } else o.seg.clear();
      }
      // (the appoggiatura, from above after a fall or at a phrase's end from a step above; the port de voix from below)
      if (o.seg.empty() && w >= 0.35 && dur >= div && secs >= 0.5) {
        const bool fall = (from <= -3 && from >= -7) || (last && from == -1) || (last && from == -2);
        const bool rise = last && (from == 1 || from == 2);
        if ((fall || rise) && r.unit() < std::min(1.0, kOrn * 0.5 * sh * pace)) {
          const int g = fall ? neighbour(x.key, +1, x.tick) : neighbour(x.key, -1, x.tick);
          const double share = baroque ? 1.0 / 3 : (q0 >= 0.75 ? 0.5 : 1.0 / 3);
          o.seg.push_back({x.tick, g});
          o.mainAt = x.tick + std::max(long(div / 8), long(share * dur));
          o.kind = fall ? "appoggiatura" : "port de voix";
          ++ornN[1];
        }
      }
      // (the mordent: on a beat, reached by a step up)
      if (o.seg.empty() && baroque && w >= 0.35 && (from == 1 || from == 2) && !last && r.unit() < std::min(1.0, kOrn * 0.3 * sh * pace)) {
        const long q = std::max(1L, std::min(dur / 6, long(div / (14 * lenAt(in.tempo, double(x.tick) / div)))));
        o.seg.push_back({x.tick, x.key});
        o.seg.push_back({x.tick + q, neighbour(x.key, -1, x.tick)});
        o.mainAt = x.tick + 2 * q;
        o.kind = "mordent";
        ++ornN[2];
      }
      // (the turn after a long note going on a step up: the main note's first half its own, the turn into the next)
      if (o.seg.empty() && baroque && dur >= 2 * div && !last && (to == 1 || to == 2) && r.unit() < std::min(1.0, kOrn * 0.3 * sh * pace)) {
        const long half = dur / 2, q = std::max(1L, std::min(dur / 8, long(div / (10 * lenAt(in.tempo, double(x.tick) / div)))));
        const long at = x.tick + dur - 4 * q;
        if (at > x.tick + half / 2) {
          o.seg.push_back({x.tick, x.key});
          o.seg.push_back({at, neighbour(x.key, +1, at)});
          o.seg.push_back({at + q, x.key});
          o.seg.push_back({at + 2 * q, neighbour(x.key, -1, at)});
          o.mainAt = at + 3 * q;
          o.kind = "turn";
          ++ornN[3];
        }
      }
      if (o.seg.empty()) continue;
      if (kLog)
        std::fprintf(stderr, "  (ornament ch %d beat %.2f key %d: %s, %zu notes before its own at beat %.2f)\n", x.ch + 1,
                     double(x.tick) / div, x.key, o.kind, o.seg.size(), double(o.mainAt) / div);
      d.orns.push_back(std::move(o));
    }
    if (!d.orns.empty())
      sum += strf("  ornaments (the player's own, PJ_ORNAMENTS): %d cadential trills, %d appoggiaturas, %d mordents, %d turns\n",
                  ornN[0], ornN[1], ornN[2], ornN[3]);
  }
  // A sequencer's row keeps one gate length (PJ_STEP_GATE, 1): in a piece with a kit keeping time, a synthesizer's part of 16
  // notes or more, 80 % of them of one length, an eighth or shorter, is not keyed anew at each repetition as a player's is.
  static const bool kStepGate = knob("PJ_STEP_GATE", 1) > 0;
  if (kStepGate && !d.cues.empty() && d.cues.size() == in.notes.size() && in.maqam.notes.size() >= in.notes.size() && !in.catalogue && timeKeeping(in).kit) {
    std::map<long, int> len[16];
    int synths[16] = {}, count[16] = {};
    for (size_t k = 0; k < in.notes.size(); ++k) {
      const DirNote& x = in.notes[k];
      const int p = in.maqam.notes[k].program & 127;
      ++count[x.ch], ++len[x.ch][x.tickOff - x.tick];
      synths[x.ch] += p == 38 || p == 39 || p == 50 || p == 51 || p == 62 || p == 63 || (p >= 80 && p <= 103 && p != 85);
    }
    for (int c = 0; c < 16; ++c) {
      if (count[c] < 16 || synths[c] < 0.8 * count[c]) continue;
      const auto most = std::max_element(len[c].begin(), len[c].end(), [](const auto& a, const auto& b) { return a.second < b.second; });
      if (most->second < 0.8 * count[c] || most->first > in.div / 2) continue;
      for (size_t k = 0; k < in.notes.size(); ++k)
        if (in.notes[k].ch == c) d.cues[k].v[kCueLength] = 1;
      sum += strf("  ch %d: a sequencer's steps, their gate as written (PJ_STEP_GATE)\n", c + 1);
    }
  }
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
      // (a grace: a note under 40 ms let go as the next one comes, a whistle's cut, a piper's gracenote: one line's,
      // not a chord's, however close the two onsets)
      if (a.off - a.on < 0.04 && a.off <= b.on + 0.005) continue;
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

// A piece that begins with an upbeat (PJ_DIRECTOR_PICKUP, 1; the owner's paste of 2026-12-06 on Baroque phrases that
// start on a backbeat: "if you treat that backbeat like a heavy downbeat ... you invert the meter"): a file that writes
// its pickup from tick 0 (Mutopia's LilyPond cello suites: the Allemande's sixteenth before the bar) puts its bar
// lines a pickup's length before the music's, and the director read the pickup as the downbeat and every beat a
// sixteenth off. Its bar's phase found from the notes: each onset scores the metric weight it would have (the
// downbeat 1, the half bar 0.6, a beat 0.35, an eighth 0.1) by how strong it is (its notes struck together, its
// longest note in quarters, up to 2, half; a low note, a fifth under the onsets' middle key, 0.5); a phase in
// sixteenths with notes before it, its score 15 % and 0.03 over the bar from tick 0, is the bar's. The director then
// reads the notes moved by the rest of that bar (the downbeat on a bar line), and its ticks are given back moved
// back: the music's time is the file's, only the reading's bars move. Not with drums (their grid, an iqa') nor a
// file with its own time (the beat grid found its bars). PJ_DIRECTOR_PICKUP_LOG: each phase's score.
static long pickupShift(const DirInput& in) {
  static const bool kPickup = knob("PJ_DIRECTOR_PICKUP", 1) > 0;
  const long div = std::max(1, in.div), bar = in.barTicks > 0 ? in.barTicks : 4 * div;
  if (!kPickup || in.ownTime || timeKeeping(in).kit || in.notes.size() < 32 || div % 4 != 0) return 0;
  std::map<long, std::vector<const DirNote*>> on;
  for (const DirNote& x : in.notes) on[x.tick].push_back(&x);
  std::vector<int> keys;
  for (const DirNote& x : in.notes) keys.push_back(x.key);
  std::nth_element(keys.begin(), keys.begin() + keys.size() / 2, keys.end());
  const int mid = keys[keys.size() / 2];
  auto w = [&](long pos) {
    if (pos == 0) return 1.0;
    if ((bar / div) % 2 == 0 && pos == bar / 2) return 0.6;
    if (pos % div == 0) return 0.35;
    if (pos % (div / 2) == 0) return 0.1;
    return 0.0;
  };
  auto score = [&](long ph) {
    double sc = 0, all = 0;
    for (auto& [t, v] : on) {
      long longest = 0;
      int low = 127;
      for (const DirNote* x : v) { longest = std::max(longest, x->tickOff - x->tick); low = std::min(low, x->key); }
      const double strength = double(v.size()) + 0.5 * std::min(2.0, double(longest) / div) + (low <= mid - 7 ? 0.5 : 0.0);
      sc += strength * w(((t - ph) % bar + bar) % bar);
      all += strength;
    }
    return sc / std::max(1e-9, all);
  };
  const long first = on.begin()->first;
  const double s0 = score(0);
  long best = 0;
  double bs = s0;
  static const bool kLog = std::getenv("PJ_DIRECTOR_PICKUP_LOG") != nullptr;
  for (long ph = div / 4; ph < bar; ph += div / 4) {
    const double sc = score(ph);
    if (kLog) std::fprintf(stderr, "  (pickup phase %.2f quarters: %.3f)\n", double(ph) / div, sc);
    if (first < ph && sc > bs) { bs = sc; best = ph; }
  }
  if (best == 0 || bs < 1.15 * s0 || bs - s0 < 0.03) return 0;
  std::fprintf(stderr, "  (the director: an upbeat of %.2f quarters before the first bar: its bars read from there, %.3f against %.3f)\n",
               double(best) / div, bs, s0);
  return bar - best;
}

Direction direct(const DirInput& in) {
  const long D = pickupShift(in);
  if (D == 0) {
    Direction d = directOwn(in);
    hearRecording(in, d);
    if (gMode >= 0) readSforzandi(in, d);  // (the conductor's: src/sforzando.h)
    return d;
  }
  // (the reading with the bars where the music has them: the notes, the tempo map moved by D ticks)
  const double div = std::max(1, in.div), Db = double(D) / div;
  DirInput moved = in;
  for (DirNote& x : moved.notes) { x.tick += D; x.tickOff += D; }
  const double len0 = in.tempo.empty() ? 0.5 : in.tempo.front().len;
  moved.tempo.clear();
  moved.tempo.push_back({0, 0, len0});
  // (an entry going on at the tempo before it is no change: left out, so a file with one tempo still has one and keeps
  // its rubato, which the gates below give only to a file without a tempo map of its own)
  for (const DirTempo& x : in.tempo)
    if (x.len != moved.tempo.back().len) moved.tempo.push_back({x.t + Db * len0, x.beat + Db, x.len});
  Direction d = directOwn(moved);
  // (and its ticks given back: the tempo map from the moved beat D on, the curves, the phrases)
  if (!d.tempo.empty()) {
    double T0 = 0;
    size_t k = 0;
    while (k + 1 < d.tempo.size() && d.tempo[k + 1].beat <= Db) ++k;
    T0 = d.tempo[k].t + (Db - d.tempo[k].beat) * d.tempo[k].len;
    std::vector<DirTempo> back = {{0, 0, d.tempo[k].len}};
    for (size_t i = k + 1; i < d.tempo.size(); ++i) back.push_back({d.tempo[i].t - T0, d.tempo[i].beat - Db, d.tempo[i].len});
    d.tempo = back;
  }
  auto un = [&](long t) { return std::max(0L, t - D); };
  for (auto& c : d.level)
    for (auto& [t, v] : c) t = un(t);
  for (auto& [a, b] : d.phrases) a = un(a), b = un(b);
  for (auto& [a, b] : d.echoes) a = un(a), b = un(b);
  for (auto& [t, h] : d.fermatas) t = un(t);
  for (auto& [t, m] : d.mutes) t = un(t);
  hearRecording(in, d);
  if (gMode >= 0) readSforzandi(in, d);  // (the conductor's: src/sforzando.h, on the file's own ticks)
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
  static const std::set<std::string> kOne = {"solo", "soloist", "fiddle", "fiddler", "principale", "principal", "concertino",
                                             "obbligato", "obligato", "concertante"};
  static const std::set<std::string> kMany = {"violins", "violas", "cellos", "celli", "violoncelli", "basses", "contrabasses",
                                              "contrabassi", "doublebasses", "vlns", "vlas", "vcs", "vns", "strings", "string",
                                              "section", "tutti", "divisi", "div", "archi", "violini", "viole", "ensemble", "ripieno", "ripieni"};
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
  // A part its name calls a section ("Violins", "Cellos", "Double basses", "tutti", "divisi"), in an orchestra
  // or a string ensemble, is the section: in unison on one line, divided on its chords and voices.
  // An orchestra's string part is its section, named in the singular as the scores name them ("Violin I", "Viola",
  // "Violoncello", "Contrabass"), unless it is the concerto's soloist: named so ("Solo", "Violino principale",
  // "concertino"), or the one part of its instrument with no desk number where the others have one ("Violin" over
  // "Violin I" and "Violin II"), or of two unnumbered ones the busier by half again ("Cello" over "Violoncello").
  // Only with the full band round it (fullBand): a septet's, an octet's or a nonet's strings stay players; a string
  // section (GM 49-52) in the file leaves the part a soloist over it, as before. PJ_ORCH_SECTIONS=0: as before
  // (one player a line: one flute 6.6 dB(A) over the whole first violins, the basses 13.5 dB under it).
  static const bool kOrchSections = knob("PJ_ORCH_SECTIONS", 1) > 0;
  bool soloist = named > 0;
  if (!numbered)
    for (const BowedSetup::Sibling& o : s.siblings) {
      std::string ow;
      bool on = false;
      const int os = nameSays(o.name, &ow, &on);
      if (on || os < 0 || (os == 0 && s.notes >= 1.5 * o.notes && s.notes >= o.notes + 8)) soloist = true;
    }
  const bool orchSection = kOrchSections && s.orchestral && s.fullBand && !s.ensemblePart && !soloist && !s.folk;
  if (named < 0 && (s.orchestral || s.bowedParts >= 3)) pick(BowedChoice::kSection, 0, strf("a section by its name (\"%s\")", word.c_str()));
  else if (orchSection) {
    // (its size by the era: a Baroque band's 5-3-3-2 a part, a Classical orchestra's 8-5-4-3, a Romantic one's
    // 12 (the seconds 10)-8-6-4; PJ_ORCH_SECTION_X scales them)
    static const double kSize = knob("PJ_ORCH_SECTION_X", 1.0);
    const std::string in = s.inst;
    const int e = std::clamp(s.era, 0, 2);
    std::string lw;
    for (char ch : " " + s.name + " ") lw += std::isalnum(static_cast<unsigned char>(ch)) ? char(std::tolower(static_cast<unsigned char>(ch))) : ' ';
    const bool seconds = lw.find(" ii ") != std::string::npos || lw.find(" 2 ") != std::string::npos || lw.find("2nd") != std::string::npos ||
                         lw.find("second") != std::string::npos || lw.find("vn2") != std::string::npos || lw.find("vln2") != std::string::npos ||
                         lw.find("violin2") != std::string::npos || lw.find("vl2") != std::string::npos;
    static const int kSizes[3][4] = {{5, 3, 3, 2}, {8, 5, 4, 3}, {12, 8, 6, 4}};
    const int k = in == "viola" ? 1 : in == "cello" ? 2 : in == "contrabass" ? 3 : 0;
    int n = kSizes[e][k];
    if (k == 0 && seconds && e == 2) n = 10;
    n = std::max(2, int(std::lround(n * kSize)));
    pick(BowedChoice::kSection, n, strf("an orchestra's part, its section of %d (%s)", n, e == 0 ? "Baroque" : e == 1 ? "Classical" : "Romantic"));
    c.orchestra = true;
  }
  else if (!c.chords) pick(BowedChoice::kOne, 1, "one line");
  else if (c.most >= 5) pick(BowedChoice::kSection, 0, strf("%d notes at once: no hand, no desk of players", c.most));
  else if (c.three >= 0.15 && c.held >= 0.8)
    pick(soloish ? BowedChoice::kFew : BowedChoice::kSection, soloish ? few : 0,
         strf("chords of three or four held (%.0f %% of the onsets, %.1f s): a pad", 100 * c.three, c.held));
  // (the solo piece after the held chords, which no one bow holds, and before the voices: a solo
  // violinist's fugue is two or three lines on one instrument, unless one hand cannot stop them)
  // (a solo piece's few voices no hand holds, a twentieth of its onsets, are the soloist's to let go, the held note lifted:
  // only through a sixth of the part or more are they lines a second player is wanted for. Was 0.05: BWV 1007's Sarabande
  // went to three cellos at 5.2 % and back to one at 4.9 % when three ornaments were added.)
  else if (soloPiece && c.stoppable >= 0.5 && !(c.lines >= 0.15 && lined && double(linedStopped) / lined < 0.8))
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
  if (forced) c.orchestra = false;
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
