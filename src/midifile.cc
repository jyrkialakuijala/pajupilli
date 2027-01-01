#include "midifile.h"
#include "keysvideo.h"

#include <array>

#include "organ.h"
#include "organplan.h"
#include "heard.h"
#include "tonewheel.h"
#include "tonewheelplan.h"
#include "handdrum.h"
#include "harpinst.h"
#include "movers.h"
#include "bellmoves.h"
#include "drummoves.h"
#include "harpsichord.h"
#include "accordion.h"
#include "harmonium.h"
#include "electricgrand.h"
#include "pianoinst.h"
#include "pianoplan.h"
#include "pianostrike.h"

#include <alsa/asoundlib.h>

#include <algorithm>
#include <functional>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <memory>
#include <thread>
#include <tuple>
#include <vector>

#include "analysis.h"
#include "brasssect.h"
#include "calibrate.h"
#include "bandroom.h"
#include "bassinst.h"
#include "bassplan.h"
#include "beatgrid.h"
#include <climits>
#include "cowbellplan.h"
#include "recorders.h"
#include "rideplan.h"
#include "hatplan.h"
#include "hihatinst.h"
#include "clap.h"
#include "zahfa.h"
#include "scrapers.h"
#include "kicklength.h"
#include "snaregate.h"
#include "sonplan.h"
#include "popmode.h"
#include "longnote.h"
#include "controlline.h"
#include "masterlimit.h"
#include "rng.h"
#include "tambplan.h"
#include "keysout.h"
#include "director.h"
#include "fingering.h"
#include "cymbal.h"
#include "drumkit.h"
#include "bars.h"
#include "player.h"
#include "drummachine.h"
#include "harmonica.h"
#include "implplan.h"
#include "band.h"
#include "ensemble.h"
#include "fretless.h"
#include "guitarinst.h"
#include "bandlife.h"
#include "ebass.h"
#include "basstune.h"
#include "banjoplan.h"
#include "freeplan.h"
#include "handplan.h"
#include "barsinst.h"
#include "guitarfit.h"
#include "jazzguitar.h"
#include "leadecho.h"
#include "steelplate.h"
#include "knobride.h"
#include "lead.h"
#include "instrument.h"
#include "parallel.h"
#include "performer.h"
#include "modalinst.h"
#include "choir.h"
#include "jazzsinger.h"
#include "singerstyle_data.h"
#include <cctype>
#include "sing_tarab.h"
#include "lyrics_iberian.h"
#include "sing_iberia.h"
#include "sing_soul.h"
#include "lyrics.h"
#include "sing_russian.h"
#include "sing_hindustani.h"
#include "lyrics_zh.h"
#include "singwords.h"
#include "sing_japan.h"
#include "musicxml.h"
#include "knob.h"
#include "songclock.h"
#include "vmath.h"
#include "hornplayer.h"
#include "volumeline.h"
#include "voicing.h"
#include "tails.h"
#include "bodycourse.h"
#include "busylight.h"

namespace pajupilli {

namespace {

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


constexpr int kRate = 48000, kBlock = 64;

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
struct LineMeans { double breath, gainDb; };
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

struct Event {
  double t;      // seconds
  int order;     // (ties: in the file's order)
  uint8_t status, a, b;
  int track = 0;       // (the file's track: an organ part's manuals)
  uint64_t tick = 0;
  float touch = 0;     // (an organ note-on's finger: 0 normal .. 1 the softest, a long high note)
  bool trill = false;  // (an organ note-on in a trill: kept legato, not articulated)
  int cue = -1;        // (a note-on: the director's cue for it, an index into Direction::cues)
  bool skip = false;   // (-start_time: a note over before the start)
  uint8_t foot = 0;    // (the pianist's body: the foot 1 a tap, 2 a stamp, 3 a ball, 4 a heel; a breath 5 in, 6 out, a its length / 20 ms; status 0xa0, b the strength; a trumpeter's 7, 8 the nose: a / 100 s, b / 25 l)
  uint8_t body = 0;    // (a held part's note-on: the velocity its body keeps, Direction::bodyVel; 0: the key's)
  int8_t hand = -1;    // (a harpsichord's note-on: 1 the melody's hand, 0 the accompaniment's; -1 one line: harpsichordHands)
  BodyCourse course{};  // (... and its course over the note, from it: src/bodycourse.h, the busy texture's bell shapes)
  uint8_t air = 0, airLitres = 0;  // (a trumpet's note-on: the breath before it, / 100 s (128: the nose), / 25 l: src/breathplan.h)
  float tight = 0;     // (a hand drum's stroke held tighter: the second closing dum)
  bool dead = false;   // (a bass's dead note: planBassChoices)
  bool cymRoll = false;  // (a crash's stroke in a written-out swell: a mallet's)
  int8_t slap = 0;     // (a conga's stroke: 1 the tumbao's slap, -1 no slap: planHandAccents)
  bool thump = false;  // (a bass's dead note that is a thump on its body)
  bool addedDead = false;  // (a dead note the bassist put in)
  bool shout = false;  // (a brass section's note, or one of three horns' together, written at velocity 100 or over, before the director's hand on its keys)
  float gather = 0;    // (a hand clap with a snare's stroke: s it comes early, the last hands on the snare; tight: how together)
  float ahead = 0;     // (a note-on: s it was moved early to be heard on the beat: noteAhead)
  float hat = -1;      // (a hi-hat stroke: the drummer's foot for it, src/hatplan.h; -1: as written)
  bool stop = false;   // (a tubular bell's note-off: the felt fully down, a clashing harmony comes)
  int lyric = -1;      // (a note-on: its lyric syllable, an index into Song::lyrics; -1: none)
  float sfzLift = 0, sfzHold = 0, sfzTau = 0;  // (a note-on: the conductor's sforzando, dB over its body, s, s: src/sforzando.h)
  bool sfzBite = false;  // (... a bowed part's, its level the ride's: the stroke bites, Performer::sforzandoBite)
};

// The pitch wheel's range as a file sets it, channel by channel (RPN 0, 0: CC 101 and 100 select it,
// CC 6 its semitones, CC 38 its cents; an NRPN's selection or a reset of the controllers takes the
// data entry away from it); -1 until it does: each instrument's own (Performer::bendCents).
// With it the channel's fine tuning (RPN 0, 1: CC 6 and 38 a 14-bit value, 8192 none, +-100 c at its
// ends): the part tuned so many cents off the others, as a sound module tunes it, a constant under the
// wheel (wheel() adds it). 17 files of ~/midifiles set it; past none, Iggy Pop's In the Deathcar detunes
// its parts +1.6 .. +12.5 c against each other, the Beatles' I Will two by -6 c. PJ_FINE_TUNE=0: unread, as
// before 2026-12-05.
struct BendRanges {
  double cents[16];
  double fine[16] = {};
  int fineRaw[16];
  int rpn[16];
  BendRanges() {
    std::fill(cents, cents + 16, -1.0);
    std::fill(rpn, rpn + 16, 0x3fff);
    std::fill(fineRaw, fineRaw + 16, 8192);
  }
  // True if the event changed the channel's fine tuning.
  bool see(const Event& e) {
    if ((e.status & 0xf0) != 0xb0) return false;
    const int ch = e.status & 15;
    if (e.a == 101) rpn[ch] = (rpn[ch] & 0x7f) | e.b << 7;
    else if (e.a == 100) rpn[ch] = (rpn[ch] & 0x3f80) | e.b;
    else if (e.a == 99 || e.a == 98 || e.a == 121) rpn[ch] = 0x3fff;
    else if ((e.a == 6 || e.a == 38) && rpn[ch] == 0) {
      const double c = std::max(0.0, cents[ch]);
      cents[ch] = e.a == 6 ? 100.0 * e.b + std::fmod(c, 100.0) : 100.0 * std::floor(c / 100) + std::min(int(e.b), 99);
    } else if ((e.a == 6 || e.a == 38) && rpn[ch] == 1 && ch != 9) {
      static const bool kFine = knob("PJ_FINE_TUNE", 1) > 0;
      if (!kFine) return false;
      // (the MSB alone sets the coarse half and clears the fine, as the modules take it; the LSB the fine)
      fineRaw[ch] = e.a == 6 ? e.b << 7 : (fineRaw[ch] & 0x3f80) | e.b;
      const double was = fine[ch];
      fine[ch] = (fineRaw[ch] - 8192) * 100.0 / 8192;
      return fine[ch] != was;
    }
    return false;
  }
  // The channel's wheel (-1 .. 1 as the file's 14 bits) in cents, its fine tuning added (range: the
  // wheel's when the file set none).
  double wheel(int ch, double b, double range) const { return b * range + fine[ch]; }
};

// Who falls (or doits) all the way at a phrase's end where the wheel does: the brass section and the saxophones.
bool fallsTogether(const Instrument& in) { return brassSectionInstrument(in) || std::strcmp(in.family, "sax") == 0; }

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

struct Song {
  std::vector<Event> ev;
  std::string title;
  std::string composer;  // a score's (its first text in the first track; -out_mp4's title card)
  std::string names;   // every track name and text (for the director: what the piece is called)
  std::vector<std::string> trackName;  // each track's own name (meta event 3; "": none)
  int tonic = -1;      // the key's tonic, a pitch class (-1: not known)
  bool minor = false, keySigned = false;
  int notesTonic = -1;  // the key its notes fit best, whatever its signature: the fit and how far before the next
  bool notesMinor = false;
  double notesFit = 0, notesLead = 0;
  bool gs = false;  // a GS or General MIDI 2 file (else the drum keys below 35 are XG's)
  bool xg = false;  // an XG system-on (the keys below 35 XG's, said)
  std::string drumWhy;  // (how the drum channel was found, when not as written: printed)
  // The tempo map: from `t` seconds on (at `beat` quarter notes), a quarter lasts `len` s.
  struct Tempo { double t, beat, len; };
  std::vector<Tempo> tempo;
  int div = 480;       // ticks a quarter
  long barTicks = 0;   // a bar (the first time signature; 0: none given, 4/4 taken)
  int compoundSig = -1;  // (the first time signature: 1 compound (6/8, 9/8, 12/8, 6/16 ...), 0 simple, -1 none given)
  std::vector<std::pair<uint64_t, long>> meters;  // every time signature: its tick, a bar's ticks (readers sort it)
  bool regridded = false;  // (its beats found from its notes and its ticks written on them: regridSong; the time its own)
  // The lyrics (meta event 5: a syllable at its note, "-" after it when the word goes on), each on its track.
  struct Lyric { uint64_t tick; int track; std::string text; bool lent = false; };  // (lent: a score's line singing another's words, src/musicxml.cc)
  std::vector<Lyric> lyrics;
  bool score = false;  // (read from a MusicXML score: src/musicxml.h)
  // Who sings a track's part, as the score says (src/musicxml.h: "pajupilli voice: baritone; octave down"): the voice
  // ("": the singer's choice) and an octave under the written notes.
  struct VoiceHint { std::string voice; bool octaveDown = false; bool choirSection = false; };
  std::map<std::pair<int, uint64_t>, int> hairpinEnd;  // (track, tick) -> the velocity a hairpin reaches at a sung note's end (src/musicxml.cc)
  std::map<int, VoiceHint> voiceHint;
};

// A large change that no sounding note is held through belongs to the note that follows: taken at once, its new value there with
// the attack (ControlLine's break). Every other one is moved to.
ControlLine::Manner wheelManner() {
  static const double kTau = knob("PJ_WHEEL_TAU", 0.005);
  return {0.06, 0.08, 30, 0.008, kTau};
}
double wheelCents(const BendRanges& r, int ch) { return r.cents[ch] > 0 ? r.cents[ch] : 200.0; }

// A singer's bends (their times, cents; held each until the next by the voice) along the line without steps, every 4 ms where
// it moves. Notes: the part's, with their on and off.
template <class Notes>
std::vector<std::pair<double, float>> bendPoints(const std::vector<std::pair<double, float>>& b, const Notes& notes) {
  static const bool kOn = knob("PJ_CONTROL_LINES", 1) > 0;
  if (!kOn || b.empty()) return b;
  ControlLine line;
  double was = 0;
  for (const auto& [t, c] : b) {
    bool through = false;
    for (const auto& n : notes) through |= n.on < t - 0.003 && n.off > t + 0.012;
    line.add(t, c, !through && std::fabs(c - was) > 40);
    was = c;
  }
  line.build(0.0, wheelManner(), [](double x, double y) { return y - x; });
  std::vector<std::pair<double, float>> out;
  for (double t = std::max(0.0, line.begins()); t < line.ends() + 0.004; t += 0.004) {
    const float c = float(line.at(t));
    if (out.empty() ? c != 0 : c != out.back().second) out.push_back({t, c});
  }
  return out;
}

// Each channel's volume (CC 7), expression (CC 11), wheel (-1 .. 1), mod wheel (CC 1), key pressure, breath controller (CC 2) and
// a synthesizer's cutoff and resonance (CC 74, 71: 0 .. 127) as lines without steps.
struct ControlLines { ControlLine vol[16], expr[16], wheel[16], mod[16], press[16], arm[16], cut[16], res[16]; };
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

extern const Instrument* gRecorderSlot[128];  // (below: the parts put on programs the file does not use)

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
constexpr int kNoShift = 1000;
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

}  // namespace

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

static int gPlayTranspose = 0;
void setPlayTranspose(int semitones) { gPlayTranspose = semitones; }

static std::vector<std::string> gOnly;  // (-only: the instruments heard)
static bool gOnlySkip = false;          // (-onlyskip: ... from just before the first of their notes)
void setOnly(const std::string& list, bool skip) {
  gOnlySkip = skip;
  gOnly.clear();
  for (size_t at = 0; at <= list.size();) {
    const size_t e = std::min(list.find(',', at), list.size());
    if (e > at) gOnly.push_back(list.substr(at, e - at));
    at = e + 1;
  }
}
static bool gPianist = false;
void setPianist(bool on) { gPianist = on; }
static double gPlayVolumeDb = 0;
void setPlayVolume(double dB) { gPlayVolumeDb = dB; }
static double gPlayStart = 0;
void setPlayStart(double seconds) { gPlayStart = std::max(seconds, 0.0); }

namespace {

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
static void harpsichordHands(Song& song) {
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

static void pianoHands(Song& song) {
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
bool partIsLine(const Song& song, int ch, int prog, double most = 1.1) {  // (most: notes an onset)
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

}  // namespace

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

namespace {

// One player of the song: a channel's instrument (or a drum's), as a pool.
struct Part {
  const Instrument* inst;
  std::unique_ptr<Ensemble> ens;
  std::unique_ptr<SteelPlate> plate, live;  // (the riff guitarist's)
  std::vector<RiffNear> nearer;             // (... and where it is exposed, heard nearer: src/riffplan.h)
  size_t nearNext = 0;
  float nearGain = -1, lowMix = -1;         // (its level; its low end's share, when alone)
  double lowX[2][2] = {}, lowY[2][2] = {};
  std::unique_ptr<LeadEcho> echo;           // (a lead synth's, if asked for: src/leadecho.h)
  double echoBeats = 0;
  double under = -1;                        // (a bass under it: Performer::setBassUnder; < 0: not yet set)
  size_t underNext = 0;
  std::vector<SettledNote> settled;         // (its notes' vibrato by the harmony)
  size_t settledNext = 0;
  float gmGain = 1;  // the program's level at the fader (src/gmlevels_data.h)
  // (a floating part (the choir, the strings, the pads in a pop record's larger room): sung in hairpins, its keys at one
  // velocity, the part's median, by its share of the larger room; its line deeper; the file's fader rides eased)
  int hairpinVel = 0;
  double hairpinShare = 0, volS = -1;
  double lineA = -1e9, lineB = 0, lineGain = -1e9, lineAcc = 0, lineAccNow = 0;  // (the volume line: the body's lag, the gain now, dB)
  bool breathLed = false;  // (its breath given by a volume line, block by block)
  float dirGain = 1;  // (a wind: the director's level as the player's loudness, PJ_DIRECTOR_WINDDB)
  // The guard (PJ_PART_CEIL): the part blew up (its air to be reset; it stays silent until its
  // room is quiet, then fades back in), how often, its largest sample so far.
  bool blown = false, resetNow = false;
  int wantsAir = -1;  // (it has a piano the others' sound pushes: Ensemble::wantsOutside; -1 not asked yet)
  int blowups = 0;
  std::vector<std::pair<size_t, size_t>> blownSpans;  // (frames: each blow-up, from 250 ms before the guard caught it)
  float fadeIn = 1, maxPeak = 0;
  float faderG = -1;  // (the fader's gain at the end of the last block: it glides from there; -1 none yet)
  // An organ played by a plan (organ-plan: src/organplan.h): its tracks to
  // the Pedal and the manuals, its registration by the bar.
  std::unique_ptr<OrganPlan> plan;
  size_t planNext = 0;
  std::map<int, int> manualOf;               // track -> division
  std::map<int, std::pair<int, int>> organKey;  // channel * 128 + key -> (division, key)
  std::set<int> organExpr;                   // (the channels whose expression, CC 11, moves: the swell box follows it)
  std::map<int, int> pedalUp;                // track (channel * 1000 + track) -> octaves the Pedal raises it (once a piece)
  struct TremAt { long tick; double sw, pos; };
  std::vector<TremAt> trem;                  // (the tremulants' rates by the beat, from a tick on: PJ_TREM_SYNC)
  size_t tremNext = 0;
  // A Tonewheel by its plan (src/tonewheelplan.h): each note's division, the drawbars for the piece.
  std::unique_ptr<TonewheelPlan> hplan;
  // The brass section (src/brasssect.h): the section the part stands for, the song's harmony per onset.
  std::unique_ptr<BrassPlan> bplan;
  // The plucked double bass: the notes (key, tick) the bassist slaps (bassinst.h: planBassSlaps).
  std::set<std::pair<int, long>> slaps;
  // The grand's strike place per note (key, tick) -> 1/n (src/pianostrike.h, PJ_PIANO_STRIKENOTE).
  std::map<std::pair<int, long>, float> strikes;
  std::map<std::pair<int, long>, char> strikeWhy;  // (why each has its place: NoteStrikes::why, for the strike log)
  // A bass's left hand (bassplan.h): how it plays a note (key, tick).
  std::map<std::pair<int, long>, BassStroke> bassStrokes;
  // A solo bowed part (violin, viola, cello, contrabass, fiddle) read by the director (src/director.h
  // bowedVoices): one instrument (its double stops planned: planBowedChords, each chord note's string
  // and its joining, by (key, tick)), a few players or a section (src/stringsect.cc initBowed).
  BowedChoice bowed;
  bool bowedRead = false;
  std::map<std::pair<int, long>, std::pair<int, bool>> bowHints;
  std::map<std::pair<int, long>, std::pair<int, float>> bowSul;  // (one string for a phrase: src/fingering.h; the string, the slide into it)
  std::set<std::pair<int, long>> bowBent;  // (its notes the file bends while they sound, by (key, tick): BowPlayer::bentNext)
  int bowMoved = 0, bowDropped = 0;
  // The lead voice's singer, who reads the part ahead and sings it (src/jazzsinger.h): the part's
  // keys do not go to its ensemble, the singer's sound is heard from a place in it.
  std::unique_ptr<JazzSinger> singer;
  // ... and its harmony singers: the part's chords' lower voices, one singer a line (PJ_SINGER_HARMONY).
  std::vector<std::unique_ptr<JazzSinger>> harmony;
  float singerSide = 0;  // where it stands, -1 .. 1 of the stage's half width
  std::map<int, int> tonewheelDiv;             // channel * 128 + key -> division (held notes)
  size_t rotaryNext = 0;                     // the plan's next Rotary change
  size_t lvibNext = 0;                       // the plan's next lower vibrato tab switch
  size_t percNext = 0;                       // the plan's next percussion switch
  size_t regNext = 0;                        // the plan's next re-registration
  size_t boostNext = 0;                      // the plan's next Rotary nudge
  size_t thinNext = 0;                       // the plan's next trill thinning
  size_t runNext = 0, swellNext = 0;         // the plan's next run switch, expression shape point
  // The plan's added notes (a glissando's) as events (tick, on, pitch, velocity, division), and
  // the next of them; the notes let go early for the percussion (tick, channel * 128 + key).
  std::vector<std::tuple<long, int, int, int, int>> hx;
  size_t hxNext = 0;
  std::vector<std::pair<long, int>> hrel;
  std::map<int, int> tonewheelChans;           // channel -> its notes (a Tonewheel playing several)
  int maxPoly = 1, maxHeld = 1, played = 0;  // (voices: notes held at once, their tails counted)
  double vol = 100 / 127.0, expr = 1;
  std::vector<float> l, r;
};

}  // namespace

// The lines playing with the church organ (src/organplan.h: is it their continuo, and how large are they).
static OrganCompany organCompany(const Song& song) {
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
static unsigned foldDoubledPiano(Song* song, double room, unsigned* keptOut) {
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
static void regridSong(Song& song) {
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

// The pedal's value under which a part's dampers come down: the pianos' half pedal's top (76, PianoPlayer::halfPedal), else 64.
template <class Parts>
static int pedalLands(const Parts& parts, int ch) {
  static const bool kHalf = knob("PJ_PIANO_HALFPEDAL", 1) != 0;
  for (const auto& [id, p] : parts)
    if (kHalf && id / 128 == ch && id / 128 != 9 && p.ens && p.ens->size() > 0 && dynamic_cast<PianoPlayer*>(&p.ens->player(0)))
      for (int v = 64; v < 128; ++v)
        if (PianoPlayer::halfPedal().lifted(v)) return v;
  return 64;
}

int playMidiFile(const std::string& path, const char* outWav, const RoomSpec* room, const std::string& device,
                 bool verbose, bool roomGiven) {
  std::fill(gRecorderSlot, gRecorderSlot + 128, nullptr);
  Song song;
  std::string err;
  if (!readSong(path, &song, &err)) { std::fprintf(stderr, "-play: %s\n", err.c_str()); return 1; }
  if (song.ev.empty()) { std::fprintf(stderr, "-play: no events in %s\n", path.c_str()); return 1; }
  if (!song.drumWhy.empty()) std::fprintf(stderr, "  (drums: %s)\n", song.drumWhy.c_str());
  // A file that says neither GS nor XG, whose drum keys below 35 are only sticks, a metronome's click or
  // bell (31 .. 34) before the music begins: a count-in, GS's (as XG's they would be a low snare, the
  // sticks, a low bass drum and an open rim shot before the band). PJ_DRUM_GS: 1 GS, 0 XG, whatever the file.
  if (!song.gs && !song.xg) {
    double music = 1e30;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) != 9) { music = e.t; break; }
    int low = 0, count = 0;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) == 9 && e.a < 35) {
        ++low;
        count += e.a >= 31 && e.a <= 34 && e.t < music - 0.05;
      }
    if (low >= 2 && count == low) {
      song.gs = true;
      std::fprintf(stderr, "  (drums: the keys below 35 a count-in, %d strokes before the music: read as GS's)\n", count);
    }
  }
  if (const char* g = std::getenv("PJ_DRUM_GS")) song.gs = std::atoi(g) > 0;
  regridSong(song);
  if (gPlayTranspose != 0) {  // (every note but the drums', before anything plans on them)
    int clipped = 0;
    for (Event& e : song.ev) {
      const int kind = e.status & 0xf0;
      if ((e.status & 15) == 9 || (kind != 0x80 && kind != 0x90 && kind != 0xa0)) continue;
      const int k = e.a + gPlayTranspose;
      clipped += k < 0 || k > 127;
      e.a = uint8_t(std::clamp(k, 0, 127));
    }
    std::fprintf(stderr, "  transposed %+d semitones%s\n", gPlayTranspose, clipped ? " (some notes clamped to 0..127)" : "");
  }
  // (the file's median velocity as written: the scaling of a hot file, below, and the room it makes for a doubled piano)
  static const double kMedian = std::getenv("PJ_PLAY_VELMEDIAN") ? std::atof(std::getenv("PJ_PLAY_VELMEDIAN")) : 96;
  int med = 0;
  {
    std::vector<int> v;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0) v.push_back(e.b);
    if (!v.empty()) {
      std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
      med = v[v.size() / 2];
    }
  }
  unsigned keptPianos = 0;
  const unsigned foldedPianos = foldDoubledPiano(&song, med > kMedian && kMedian > 0 ? std::min(254.0, 127 * med / kMedian) : 127, &keptPianos);
  // Two channels (or more) on the grand piano: most likely two pianos, and no two grands are
  // alike: the first of those channels plays the bright piano (General MIDI 2, a grand too), the
  // others the grand. (The user's, 2026-11-24. PJ_PLAY_TWOGRANDS=0: all on the one grand's model.)
  if (knob("PJ_PLAY_TWOGRANDS", 1) != 0 && findInstrument("bright-piano")) {
    int prog[16] = {}, grandN[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (kind == 0x90 && e.b > 0 && ch != 9 && prog[ch] == 0 && !(foldedPianos >> ch & 1)) ++grandN[ch];
    }
    int first = -1, n = 0;
    for (int ch = 0; ch < 16; ++ch)
      if (grandN[ch]) { if (first < 0 && !(keptPianos >> ch & 1)) first = ch; ++n; }
    if (n >= 2 && first >= 0) {  // (a doubled part is the grand's: foldDoubledPiano)
      for (Event& e : song.ev)
        if (e.status == (0xc0 | first) && e.a == 0) e.a = 1;
      // (and from the start: a channel is on program 1 until told otherwise)
      Event pc{0.0, -1, uint8_t(0xc0 | first), uint8_t(1), uint8_t(0)};
      song.ev.insert(song.ev.begin(), pc);
      std::fprintf(stderr, "  (%d channels on the grand piano: channel %d plays the bright piano)\n", n, first + 1);
    }
  }
  // A bass line written on a guitar program goes to a bass (the owner's decision of 2026-11-16,
  // research/guitars.md 11.1 item 3; it was folded up an octave into the guitar's compass): a
  // channel with nine tenths of its notes (32 or more) on GM 25-32, one note at a time (under
  // 15 % of its onsets shared), half its notes or more under the guitar's low E (E2, under any
  // drop tuning's reach too: drop C# is the lowest), its median from B0 up (the lowest effects
  // keys stay). Its program changes become the fingered bass (GM 34; a part on the driven
  // guitars, GM 30-32, the picked bass, GM 35, a rock bass's). A file's own bass beside it does
  // not stop it: a guitar line doubling the bass under E2 is a second bass. Not with
  // -reinstrument (its rules say where every part goes). PJ_GUITAR_BASSLINE=0: folded as before.
  if (knob("PJ_GUITAR_BASSLINE", 1) != 0 && gReinstrument.empty()) {
    int prog[16] = {}, n[16] = {}, onGtr[16] = {}, under[16] = {}, shared[16] = {}, driven[16] = {};
    uint64_t lastTick[16];
    std::fill(lastTick, lastTick + 16, ~uint64_t(0));
    std::vector<int> keys[16];
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || ch == 9 || e.skip) continue;
      ++n[ch];
      keys[ch].push_back(e.a);
      shared[ch] += e.tick == lastTick[ch];
      lastTick[ch] = e.tick;
      if (prog[ch] >= 24 && prog[ch] <= 31) {
        ++onGtr[ch];
        under[ch] += e.a < 40;
        driven[ch] += prog[ch] >= 29;
      }
    }
    unsigned moved = 0;
    int to[16] = {};
    for (int ch = 0; ch < 16; ++ch) {
      if (n[ch] < 32 || onGtr[ch] < 0.9 * n[ch] || shared[ch] >= 0.15 * n[ch] || under[ch] < 0.5 * onGtr[ch]) continue;
      std::nth_element(keys[ch].begin(), keys[ch].begin() + keys[ch].size() / 2, keys[ch].end());
      if (keys[ch][keys[ch].size() / 2] < 23) continue;
      moved |= 1u << ch;
      to[ch] = driven[ch] >= 0.5 * onGtr[ch] ? 34 : 33;
    }
    if (moved) {
      int was[16] = {};
      for (Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) != 0xc0 || !(moved >> ch & 1) || e.a < 24 || e.a > 31) continue;
        if (!was[ch]) was[ch] = e.a + 1;
        e.a = uint8_t(to[ch]);
      }
      for (int ch = 0; ch < 16; ++ch)
        if (moved >> ch & 1) {
          const Instrument* g = forProgram(was[ch] - 1);
          const Instrument* b = forProgram(to[ch]);
          std::fprintf(stderr, "  (channel %d: a bass line on the %s's program, %d of its %d notes under E2: played by the %s)\n", ch + 1,
                       g ? g->name : "guitar", under[ch], onGtr[ch], b ? b->name : "bass");
        }
    }
  }
  // A file played hot throughout (every note near 127: a sequencer's default,
  // a keyboard with a hard curve) has no loudness to spare: its velocities
  // are scaled together until the median is 96 (PJ_PLAY_VELMEDIAN), keeping
  // their ratios (a constant few dB down on the GM curve, and softer strokes).
  // A file with real dynamics (a median of 40 .. 80) is played as it is.
  // (PJ_PLAY_VELMEDIAN_PERCH, 1: compute the median per channel (>= 4 notes) so a hot accompaniment
  // or drum channel does not pull down a dynamic solo channel; OrchestraReview Percussion #12. 0: global.)
  static const bool kPerCh = knob("PJ_PLAY_VELMEDIAN_PERCH", 1) > 0;
  // (a big band's shouts are told by the velocities written: horns that play little else are a hot channel, and scaled first they
  // never shouted. In a file hot throughout loud says nothing, and the scaled ones tell.)
  const auto tellShouts = [&] {
    for (Event& e : song.ev) e.shout = (e.status & 0xf0) == 0x90 && (e.status & 15) != 9 && e.b >= 100;
  };
  tellShouts();
  bool wroteAlike[16] = {};  // (a channel all but written at one velocity: the three commonest cover 80 % of its notes)
  {
    std::map<int, int> vel[16];
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0) ++vel[e.status & 15][e.b];
    for (int ch = 0; ch < 16; ++ch) {
      std::vector<int> c;
      int all = 0, top = 0;
      for (const auto& [v, k] : vel[ch]) { c.push_back(k); all += k; }
      std::sort(c.rbegin(), c.rend());
      for (size_t i = 0; i < c.size() && i < 3; ++i) top += c[i];
      wroteAlike[ch] = all > 0 && top >= 0.8 * all;
    }
  }
  if (kPerCh && kMedian > 0) {
    std::vector<int> vc[16];
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0) vc[e.status & 15].push_back(e.b);
    double sc[16];
    int nScaled = 0;
    for (int ch = 0; ch < 16; ++ch) {
      sc[ch] = 1.0;
      if (vc[ch].size() < 4) continue;
      std::nth_element(vc[ch].begin(), vc[ch].begin() + vc[ch].size() / 2, vc[ch].end());
      const int m = vc[ch][vc[ch].size() / 2];
      if (m > kMedian) { sc[ch] = kMedian / m; ++nScaled; }
    }
    // (The drums' median is the hi-hat's: what stands over it, the backbeat, the crashes, keeps its height, from the median's 96 to
    // 127 at 127. PJ_PLAY_VELMEDIAN_ACCENTS 0: scaled with the hi-hat, as before.)
    static const bool kAccents = knob("PJ_PLAY_VELMEDIAN_ACCENTS", 1) > 0;
    const auto bent = [&](int ch, int v) {
      const double m = kMedian / sc[ch];
      return ch == 9 && kAccents && v > m && kMedian < 127 ? kMedian + (127 - kMedian) * (v - m) / (127 - m) : v * sc[ch];
    };
    if (nScaled > 0) {
      for (Event& e : song.ev)
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && sc[e.status & 15] < 1.0)
          e.b = uint8_t(std::clamp(int(std::lround(bent(e.status & 15, e.b))), 1, 127));
      std::fprintf(stderr, "velocities: %d hot channel%s scaled to median %.0f\n", nScaled, nScaled == 1 ? "" : "s", kMedian);
    }
  } else if (med > kMedian && kMedian > 0) {
    const double k = kMedian / med;
    for (Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0) e.b = uint8_t(std::clamp(int(std::lround(e.b * k)), 1, 127));
    std::fprintf(stderr, "velocities: median %d, scaled by %.2f (%.1f dB)\n", med, k, 33.3 * std::log10(k));
  }
  // First pass: which parts there are, and how many notes each holds at once.
  std::map<int, Part> parts;  // key: channel * 128 + program (channel 9: 9 * 128 + drum instrument index)
  std::vector<std::string> drumNames;
  auto drumIndex = [&](const char* nm) {
    for (size_t i = 0; i < drumNames.size(); ++i)
      if (drumNames[i] == nm) return int(i);
    drumNames.push_back(nm);
    return int(drumNames.size() - 1);
  };
  // The song's key, for what is tuned to it. The file's key signature says
  // it; a file without one (or with the empty C major that many carry
  // whatever their key): the key whose scale fits the notes best, each
  // pitch class by how long it sounds (Krumhansl's profiles).
  {
    double hist[12] = {};
    std::map<int, double> onAt;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (ch == 9) continue;
      if (kind == 0x90 && e.b > 0) onAt[ch * 128 + e.a] = e.t;
      else if (kind == 0x80 || kind == 0x90) {
        auto it = onAt.find(ch * 128 + e.a);
        if (it != onAt.end()) { hist[e.a % 12] += std::min(e.t - it->second, 2.0); onAt.erase(it); }
      }
    }
    static const double maj[12] = {6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88};
    static const double min[12] = {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17};
    double best = -1e9, second = -1e9, total = 0;
    int bt = 0;
    bool bm = false;
    for (double h : hist) total += h;
    for (int t = 0; t < 12 && total > 0; ++t)
      for (int m = 0; m < 2; ++m) {
        double sxy = 0, sx = 0, sy = 0, sxx = 0, syy = 0;
        for (int i = 0; i < 12; ++i) {
          const double x = hist[(t + i) % 12], y = m ? min[i] : maj[i];
          sxy += x * y; sx += x; sy += y; sxx += x * x; syy += y * y;
        }
        const double r = (12 * sxy - sx * sy) / std::sqrt(std::max((12 * sxx - sx * sx) * (12 * syy - sy * sy), 1e-30));
        if (r > best) { second = best; best = r; bt = t; bm = m; }
        else second = std::max(second, r);
      }
    if (total > 0) { song.notesTonic = bt; song.notesMinor = bm; song.notesFit = best; song.notesLead = best - second; }
    if (!song.keySigned || (song.tonic == 0 && !song.minor)) { song.tonic = bt; song.minor = bm; }
    SongClock::get().tonic = song.tonic;
    SongClock::get().minor = song.minor;
  }
  // Which snare the drummer plays. The usual file: sticks. A file whose band
  // has a piano and an upright bass (General MIDI programs 1 .. 4, and 33 or
  // the fretless 36, with notes on them) is a jazz group: the brushed snare. A file that selects a
  // Brush kit gets the brushes whatever its band. A big band that shouts (a brass section, a tenth or more of its notes
  // at velocity 100 or over) gets sticks: under eight brass the brushes were not heard, and the band had no drummer. So does one
  // written a part to a horn: four horns' channels or more (56 .. 71), where three or more strike together, by the same rule.
  ScopedJazzBandFile scopedJazz(false, false);
  bool jazzBand = false, shouts = false, hornsShout = false;  // (hornsShout: told by single horns' parts, not a brass section's)
  if (med > kMedian && kMedian > 0) tellShouts();
  double breathAt = 1e18;  // (s: a jazz band's breath before its final note)
  float drumsGain = 1;  // the drums' fader: up in a big band that shouts
  {
    int pr[16] = {}, brass = 0, loud = 0;
    bool piano = false, upright = false, drums = false, other = false;
    std::vector<Event*> horns;  // (the single horns' notes, by time)
    std::set<int> hornParts;
    for (Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0 && ch != 9) {
        piano |= pr[ch] <= 3;
        upright |= pr[ch] == 32 || pr[ch] == 35;  // (acoustic; fretless too: what a sequenced upright is often set to)
        other |= pr[ch] > 3 && pr[ch] != 32 && pr[ch] != 35;
        if (pr[ch] == 61) ++brass, loud += e.shout;
        else if (pr[ch] >= 56 && pr[ch] <= 71) horns.push_back(&e), hornParts.insert(ch);
        else e.shout = false;
      } else if (kind == 0x90 && e.b > 0) {
        drums = true;
      }
    }
    jazzBand = piano && upright;
    shouts = loud >= 4 && 10 * loud >= brass;
    std::vector<Event*> up;
    if (hornParts.size() >= 4) {
      int tutti = 0, high = 0;
      for (size_t a = 0, z; a < horns.size(); a = z) {
        std::set<int> who, up3;
        for (z = a; z < horns.size() && horns[z]->t - horns[a]->t < 0.03; ++z) {
          who.insert(horns[z]->status & 15);
          if (horns[z]->shout) up3.insert(horns[z]->status & 15);
        }
        if (who.size() < 3) continue;
        ++tutti;
        if (up3.size() < 3) continue;
        ++high;
        up.insert(up.end(), horns.begin() + long(a), horns.begin() + long(z));
      }
      if (high >= 4 && 10 * high >= tutti) {
        hornsShout = !shouts;
        shouts = true;
      } else {
        up.clear();
      }
    }
    for (Event* e : horns) e->shout = false;
    for (Event* e : up) e->shout = true;
    gJazzTrio = jazzBand && drums && !other;  // (the piano, the upright bass and the drums alone: PJ_TRIO_BASS_DB)
    // Is it pop (src/popmode.h; PopDrums.md 8a)? Then a piano and an upright or fretless bass somewhere
    // in the band do not make it a jazz group.
    {
      PopInput in;
      int prg[16] = {}, kits[128] = {};
      bool has[16] = {};
      uint64_t t0 = ~uint64_t(0), t1 = 0;
      long thirds = 0, straight = 0, weak = 0, time = 0;
      std::map<uint64_t, int> kickBeats;  // bar -> the beats with a bass drum
      // Beat by beat: a beat with a stroke on its half is in sixteenths, straight or shuffled (a drum machine's 54 .. 72 %), however
      // near its off strokes come to a triplet's (PJ_POP_SHUFFLE16=0: as triplets, as before 2026-12-30).
      struct BeatHats { bool half = false; int shuffled = 0, weak = 0, thirds = 0, straight = 0; };
      std::map<uint64_t, BeatHats> beatHats;
      const uint64_t div = uint64_t(std::max(song.div, 1));
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) prg[ch] = e.a & 127;
        if (kind != 0x90 || e.b == 0) continue;
        if (ch != 9) {
          ++in.notes[prg[ch] & 127];
          has[ch] = true;
          continue;
        }
        ++in.drums[e.a & 127];
        ++kits[prg[9] & 127];
        t0 = std::min(t0, e.tick);
        t1 = std::max(t1, e.tick);
        const double pos = double(e.tick % div) / div;  // within the quarter
        auto near = [&](double x) { return std::fabs(pos - x) < 0.035; };
        if (e.a == 42 || e.a == 44 || e.a == 46 || e.a == 51 || e.a == 53 || e.a == 59) {
          ++time;
          BeatHats& h = beatHats[e.tick / div];
          h.half |= near(0.5);
          h.shuffled += (pos > 0.215 && pos < 0.365) || (pos > 0.715 && pos < 0.865);
          h.weak += near(0.25) || near(0.75);
          if (near(1.0 / 3) || near(2.0 / 3)) ++h.thirds;
          else if (near(0.25) || near(0.5) || near(0.75)) ++h.straight;
        }
        if ((e.a == 35 || e.a == 36) && (pos < 0.06 || pos > 0.94)) {
          const uint64_t beat = (e.tick + div / 16) / div;
          kickBeats[beat / 4] |= 1 << int(beat % 4);
        }
      }
      static const bool kShuffle16 = knob("PJ_POP_SHUFFLE16", 1) > 0;
      for (const auto& [b, h] : beatHats) {
        const bool sixteenths = kShuffle16 && h.half && h.shuffled > 0;
        weak += sixteenths ? h.shuffled : h.weak;
        straight += h.straight + (sixteenths ? h.thirds : 0);
        thirds += sixteenths ? 0 : h.thirds;
      }
      for (int ch = 0; ch < 16; ++ch) in.parts += ch != 9 && has[ch];
      in.kit = int(std::max_element(kits, kits + 128) - kits);
      in.beats = t1 > t0 ? double(t1 - t0) / div : 0;
      in.swung = thirds + straight > 0 ? double(thirds) / (thirds + straight) : 0;
      in.sixteenths = time > 0 ? double(weak) / time : 0;
      long four = 0;
      for (const auto& [bar, beats] : kickBeats) four += beats == 15;
      in.fourFloor = kickBeats.empty() ? 0 : double(four) / kickBeats.size();
      const PopVerdict pop = popVerdict(in);
      popPiece() = pop.pop;
      if (pop.beat || pop.pop)
        std::fprintf(stderr, "  (the director: %s (score %d%s%s)%s)\n", pop.pop ? "pop" : "not pop", pop.score, pop.why.empty() ? "" : ": ",
                     pop.why.c_str(), pop.pop && jazzBand ? "; its piano and upright bass are not a jazz group" : "");
      if (pop.pop) jazzBand = false;
    }
    // (PJ_JAZZ_UPRIGHT=0: GM 36 stays the fretless in a jazz group; tools/gmcompare.py measures each program as itself
    // so: its key files have a piano's notes in them, and the fretless's row was the double bass's)
    jazzBandFile() = jazzBand;
    jazzTrioFile() = gJazzTrio && jazzBand;
    gJazzUpright = jazzBand && knob("PJ_JAZZ_UPRIGHT", 1) > 0;
  }
  // The drummer: brushes for a Brush kit; the jazz drummer for a file's Jazz kit (believed, PopDrums.md 8:
  // PJ_KIT_JAZZ=0 as before, by the band alone) or a jazz group; sticks for the Orchestra kit and the rest.
  // (An XG file's program 48 is its own Symphony kit, not the timpani's: kitProg.)
  static const bool kJazzKit = knob("PJ_KIT_JAZZ", 1) > 0;
  auto kitProg = [&](int program) { return song.xg && orchestraKit(program) ? 0 : program; };
  auto kitOf = [&](int program) {
    if (orchestraKit(kitProg(program)) || machineKit(program)) return Kit::kStandard;  // (the Orchestra kit, the machines: sticks)
    if (brushKitWanted() || kitFor(program) == Kit::kBrush) return Kit::kBrush;
    if (kJazzKit && kitFor(program) == Kit::kJazz) return Kit::kJazz;
    return jazzBand && !shouts ? Kit::kJazz : Kit::kStandard;
  };
  {
    // The piece's kit: its drum channel's at the first stroke (the drums' gains are that kit's: drumkit.h).
    int pr9 = 0;
    for (const Event& e : song.ev) {
      if ((e.status & 15) != 9) continue;
      if ((e.status & 0xf0) == 0xc0) pr9 = e.a;
      if ((e.status & 0xf0) == 0x90 && e.b > 0) break;
    }
    setDrumKitNow(kitOf(pr9));
    // (the owner 2026-12-29, of a shouting band's sticks: "the drums are still quiet in B, could be 1.3 db higher";
    // PJ_SHOUT_DRUMS_DB; over single horns' parts "perhaps 1 db too loud", 2026-12-31: PJ_SHOUT_DRUMS_HORNS_DB)
    if (jazzBand && shouts && kitOf(pr9) == Kit::kStandard) drumsGain = float(fastPow(10.0, (hornsShout ? knob("PJ_SHOUT_DRUMS_HORNS_DB", 0.3) : knob("PJ_SHOUT_DRUMS_DB", 1.3)) / 20));
    if (kJazzKit && !jazzBand && kitFor(pr9) == Kit::kJazz && !brushKitWanted())
      std::fprintf(stderr, "  (drums: the file's Jazz kit: the jazz drummer, the brushed snare)\n");
    if (orchestraKit(kitProg(pr9))) std::fprintf(stderr, "  (drums: the file's Orchestra kit: timpani on 41 .. 53, the concert drums)\n");
    if (const int machine = machineKit(pr9)) std::fprintf(stderr, "  (drums: the file's %s kit: the drum machine's circuits, the rest from the Standard kit)\n", machine == 26 ? "TR-909" : machine == 25 ? "Analog" : "Electronic");
  }
  // With the brushed snare the drummer now and then swirls a brush on a cymbal
  // for a few bars (drumkit.h: planCymbalSwirls): its own held keys on the drum channel.
  {
    std::vector<DrumPlanNote> notes;
    int pr[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0) notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
    }
    std::vector<DrumTempo> tm;
    for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
    SongClock::get().melody = melodyActivity(notes, tm);
    std::vector<CymbalSwirl> sw = planCymbalSwirls(notes, tm, song.gs, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0);
    // The drummer listens (the author, 2026-11-26: "how loud is the dynamic at any given place and the
    // velocity may need to be interpreted within that context -- especially ... swooshing on the cymbal
    // can easily be too loud"): how hard the pitched parts play around a moment (their keys' mean
    // velocity from a second before to a second after; none there: the song's).
    auto bandVel = [&](double t0, double t1) {
      double sum = 0, all = 0;
      int n = 0, na = 0;
      for (const DrumPlanNote& nn : notes) {
        if (nn.drum) continue;
        all += nn.velocity; ++na;
        if (nn.t >= t0 - 1 && nn.t <= t1 + 1) { sum += nn.velocity; ++n; }
      }
      return n >= 3 ? sum / n : na ? all / na : 64.0;
    };
    // (a swirl is a decoration under the band: no louder than PJ_SWIRL_UNDER, 0.7, of what the band plays there)
    {
      static const double kUnder = knob("PJ_SWIRL_UNDER", 0.7);
      for (CymbalSwirl& q : sw) {
        const int cap = std::max(12, int(kUnder * bandVel(q.on, q.off)));
        if (q.velocity > cap) q.velocity = cap;
      }
    }
    // The brushes' tapping hand listens (the author, 2026-11-28: the taps "could thin out under a singer or a
    // bass solo and answer the soloist's phrase ends"; JazzDrumming.md 4). Read from the whole song, in beats:
    //   - the lead: the lead singers' parts; without one, the winds that play one note at a time;
    //   - under a singer's phrase (from half a beat before it to its end) the taps are thinned;
    //   - a phrase end (three notes or more, then two beats or more of the lead's silence): an answer, from
    //     half a beat after the last note (the last consonant is not covered) for at most two beats, over
    //     half a beat before the lead comes back;
    //   - a bass solo: two bars or more with no lead in them, in which the bass begins six notes or more a
    //     bar or plays a fourth or more above its usual place, and the others begin no more notes than it.
    // PJ_SNARE_TAPS_LISTEN=0: the figures as they come, whatever the band plays.
    SongClock::get().tapCues.clear();
    SongClock::get().swirlTurns.clear();
    SongClock::get().swirlLate.clear();
    SongClock::get().swirlDeep.clear();
    SongClock::get().pulses.clear();
    SongClock::get().handKept.clear();
    SongClock::get().rideKept.clear();
    SongClock::get().rideBrushed.clear();
    SongClock::get().figures.clear();
    SongClock::get().snareStrokes.clear();
    SongClock::get().jazz = false;
    SongClock::get().bandLate.clear();
    SongClock::get().beatsPerBar = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    if (knob("PJ_SNARE_TAPS_LISTEN", 1) > 0 && !song.tempo.empty()) {
      auto beatAt = [&](double t) {
        const Song::Tempo* x = &song.tempo.front();
        for (const Song::Tempo& y : song.tempo) if (y.t <= t) x = &y;
        return x->beat + (t - x->t) / x->len;
      };
      struct Sp { double on, off; int key; };
      std::map<int, std::vector<Sp>> byPart;  // channel * 128 + program
      {
        int pg[16] = {};
        std::map<int, std::pair<int, size_t>> open;  // channel * 128 + key -> (part, its span)
        for (const Event& e : song.ev) {
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) pg[ch] = e.a;
          if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
          auto it = open.find(ch * 128 + e.a);
          if (it != open.end()) { byPart[it->second.first][it->second.second].off = beatAt(e.t); open.erase(it); }
          if (kind == 0x90 && e.b > 0) {
            std::vector<Sp>& v = byPart[ch * 128 + pg[ch]];
            v.push_back({beatAt(e.t), beatAt(e.t) + 1, e.a});
            open[ch * 128 + e.a] = {ch * 128 + pg[ch], v.size() - 1};
          }
        }
      }
      std::vector<Sp> lead, bass, rest;
      bool sung = false;
      for (int pass = 0; pass < 2 && lead.empty(); ++pass)  // (the singers; without one, the single-line winds)
        for (const auto& [id, v] : byPart) {
          const Instrument* in = forProgram(id % 128);
          if (!in || v.size() < 8) continue;
          const bool singer = std::strcmp(in->name, "voice-lead") == 0 && knob("PJ_SINGER", 1) > 0;
          const int fam = bandFamily(in->family, in->name);
          bool wind = fam == kBandFlute || fam == kBandBrass || fam == kBandReed || fam == kBandClarinet;
          if (wind) {
            size_t chord = 0;
            for (size_t i = 1; i < v.size(); ++i) chord += v[i].on - v[i - 1].on < 0.05;
            wind = 10 * chord < v.size();
          }
          if (pass == 0 ? singer : wind) lead.insert(lead.end(), v.begin(), v.end()), sung = pass == 0;
        }
      for (const auto& [id, v] : byPart) {
        const Instrument* in = forProgram(id % 128);
        if (!in) continue;
        const bool isBass = bandFamily(in->family, in->name) == kBandBass && std::strcmp(in->name, "voice-lead") != 0;
        std::vector<Sp>& to = isBass ? bass : rest;
        to.insert(to.end(), v.begin(), v.end());
      }
      auto byOn = [](const Sp& a, const Sp& b) { return a.on < b.on; };
      std::sort(lead.begin(), lead.end(), byOn);
      std::sort(bass.begin(), bass.end(), byOn);
      std::vector<SongClock::TapCue> cues;
      int answers = 0, phrases = 0, soloBars = 0;
      // (the lead's phrases: notes with less than two beats of silence between them)
      for (size_t i = 0; i < lead.size();) {
        size_t j = i;
        double end = lead[i].off;
        while (j + 1 < lead.size() && lead[j + 1].on < end + 2) end = std::max(end, lead[++j].off);
        const double next = j + 1 < lead.size() ? lead[j + 1].on : 1e18;
        if (sung) cues.push_back({lead[i].on - 0.5, end + 0.5, SongClock::kTapThin}), ++phrases;
        const double a0 = end + 0.5, a1 = std::min(a0 + 2, next - 0.5);
        if (j - i + 1 >= 3 && a1 - a0 >= 0.6) cues.push_back({a0, a1, SongClock::kTapAnswer}), ++answers;
        i = j + 1;
      }
      // (the bass solo, by the bar)
      if (bass.size() >= 16) {
        std::vector<int> keys;
        for (const Sp& x : bass) keys.push_back(x.key);
        std::nth_element(keys.begin(), keys.begin() + keys.size() / 2, keys.end());
        const int usual = keys[keys.size() / 2];
        const int bars = int(bass.back().on / 4) + 1;
        std::vector<int> nb(bars, 0), nr(bars, 0), high(bars, 0);
        std::vector<char> led(bars, 0);
        for (const Sp& x : bass) { ++nb[int(x.on / 4)]; high[int(x.on / 4)] += x.key >= usual + 5; }
        for (const Sp& x : rest) if (x.on >= 0 && int(x.on / 4) < bars) ++nr[int(x.on / 4)];
        for (const Sp& x : lead)
          for (int b = std::max(0, int(x.on / 4)); b < bars && 4 * b < x.off; ++b) led[b] = 1;
        for (int b = 0; b < bars;) {
          auto solo = [&](int q) { return !led[q] && nb[q] >= 2 && (nb[q] >= 6 || 2 * high[q] >= nb[q]) && nr[q] <= nb[q]; };
          int e = b;
          while (e < bars && solo(e)) ++e;
          if (e - b >= 2) cues.push_back({4.0 * b, 4.0 * e, SongClock::kTapHush}), soloBars += e - b;
          b = std::max(e, b + 1);
        }
      }
      // (in order, none overlapping: a bass solo over everything, an answer over the thinning)
      auto rank = [](int k) { return k == SongClock::kTapHush ? 0 : k == SongClock::kTapAnswer ? 1 : 2; };
      std::sort(cues.begin(), cues.end(), [&](const SongClock::TapCue& a, const SongClock::TapCue& b) {
        return rank(a.kind) != rank(b.kind) ? rank(a.kind) < rank(b.kind) : a.b0 < b.b0;
      });
      std::vector<SongClock::TapCue>& out = SongClock::get().tapCues;
      for (SongClock::TapCue c : cues) {  // (each cut to what the earlier, stronger ones leave of it)
        std::vector<SongClock::TapCue> parts{c};
        for (const SongClock::TapCue& o : out) {
          std::vector<SongClock::TapCue> nx;
          for (const SongClock::TapCue& q : parts) {
            if (o.b1 <= q.b0 || o.b0 >= q.b1) { nx.push_back(q); continue; }
            if (q.kind == SongClock::kTapAnswer) continue;  // (an answer is whole or not played)
            if (o.b0 > q.b0) nx.push_back({q.b0, o.b0, q.kind});
            if (o.b1 < q.b1) nx.push_back({o.b1, q.b1, q.kind});
          }
          parts.swap(nx);
        }
        out.insert(out.end(), parts.begin(), parts.end());
      }
      std::sort(out.begin(), out.end(), [](const SongClock::TapCue& a, const SongClock::TapCue& b) { return a.b0 < b.b0; });
      if (!out.empty() && (jazzBand || brushKitWanted()))
        std::fprintf(stderr, "  (the brushes' taps listen: %s%d phrase ends answered, %d bars of bass solo with only the lightest taps)\n",
                     sung ? strf("thinned under the singer's %d phrases, ", phrases).c_str() : "", answers, soloBars);
    }
    // The ending (the author, 2026-11-26: "the swoosh has to stop before the final note, it cannot
    // continue over it, perhaps there can be a snare, kick and crash to indicate the end instead").
    // The final note: the last notes of the pitched parts, from the first of those begun within a
    // second of the very last. A swirl is over two bars before it (a swirl left under a second
    // long is not played at all), and with brushes the drummer marks the final note with the snare,
    // the bass drum and a crash, unless the file's own drums already strike there. PJ_SWIRL_END=0: as before.
    SongClock::get().brushEnd = 1e18;
    // A stroke the drummer adds, on the tick its time is on, and at that tick's time: the director moves the piece by its
    // ticks, and stays out of one whose times are not theirs (until 2026-12-30 it left every piece with an added ending).
    bool added = false;
    const auto onTick = [&](double& t) {  // (a time's tick; the time set to it)
      uint64_t tick = 0;
      if (!song.tempo.empty()) {
        size_t k = 0;
        while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
        const Song::Tempo& x = song.tempo[k];
        tick = uint64_t(std::max(0L, std::lround((x.beat + (t - x.t) / x.len) * song.div)));
        t = x.t + (double(tick) / song.div - x.beat) * x.len;
      }
      return tick;
    };
    auto stroke = [&](double t, int status, int key, int vel) {
      const uint64_t tick = onTick(t);
      song.ev.push_back({t, 0, uint8_t(status), uint8_t(key), uint8_t(vel)});
      song.ev.back().tick = tick;
      added = true;
    };
    if (knob("PJ_SWIRL_END", 1) > 0) {
      // (the final note: the last chord, three or more pitched notes begun together (each within 60 ms of
      // the one before) in the song's last three seconds, a pickup into it or a late grace note after it
      // not counted; no such chord: the first note begun within a second of the very last)
      double last = -1, final = -1;
      std::vector<double> ons;
      for (const DrumPlanNote& nn : notes)
        if (!nn.drum) ons.push_back(nn.t);
      std::sort(ons.begin(), ons.end());
      if (!ons.empty()) last = ons.back();
      for (size_t e = ons.size(); e > 0 && final < 0 && ons[e - 1] >= last - 3.0;) {
        size_t b = e - 1;
        while (b > 0 && ons[b] - ons[b - 1] <= 0.06) --b;
        if (e - b >= 3) final = ons[b];
        e = b;
      }
      for (const DrumPlanNote& nn : notes)
        if (final < 0 && !nn.drum && nn.t >= last - 1.0) final = nn.t;
      const bool drummer = jazzBand || brushKitWanted() || !sw.empty();
      // The ending sequence (the author, 2026-11-28: "if there is an ending sequence where the playing
      // gets more simple and less rhythmical, we don't want the jazz swoosh to be played in that ending
      // sequence"). In the files it is where the rhythm section stops keeping time: the bass stops
      // walking, the drums fall silent or nearly, the piano plays on alone (often more notes, not
      // fewer). Counted back from the final note a bar at a time: the rhythm section's notes (the
      // file's drums and its bass parts, programs 32-39) and the pitched parts' (chords counted once:
      // begun within 60 ms); a bar is the ending's when its rhythm section plays at most a third of the
      // body's median bar, or both it and the pitched parts at most half. The run of such bars just
      // before the final note (up to 32; the file's drums must play in its body; PJ_SWIRL_CODA=0: none,
      // =2: the counts) is the ending, and no swirl is played in it (on the bushgrafts files: 31 of
      // 169 with drums, mostly the band's last bars with the piano alone).
      double cut = -1;
      if (final > 0) {
        const double bar = 4 * (song.tempo.empty() ? 0.5 : song.tempo.back().len);
        cut = final - 2 * bar;
        if (knob("PJ_SWIRL_CODA", 1) > 0 && !song.tempo.empty()) {
          auto beatAt = [&](double t) {
            const Song::Tempo* x = &song.tempo.front();
            for (const Song::Tempo& y : song.tempo) if (y.t <= t) x = &y;
            return x->beat + (t - x->t) / x->len;
          };
          auto timeAt = [&](double b) {
            const Song::Tempo* x = &song.tempo.front();
            for (const Song::Tempo& y : song.tempo) if (y.beat <= b) x = &y;
            return x->t + (b - x->beat) * x->len;
          };
          const double fb = beatAt(final), bb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4;  // (beats a bar)
          std::vector<int> rhythm, pitched;  // ([k]: the bar [fb - bb (k + 1), fb - bb k))
          int prg[16] = {};
          double lastOn = -1;
          for (const Event& e : song.ev) {
            const int ch = e.status & 15, kind = e.status & 0xf0;
            if (kind == 0xc0) prg[ch] = e.a;
            if (kind != 0x90 || e.b == 0 || e.skip || e.t >= final - 0.03) continue;
            const int k = int((fb - beatAt(e.t)) / bb);
            if (k < 0) continue;
            if (int(rhythm.size()) <= k) rhythm.resize(k + 1, 0), pitched.resize(k + 1, 0);
            if (ch == 9 || (prg[ch] >= 32 && prg[ch] <= 39)) ++rhythm[k];
            if (ch != 9) {
              if (e.t - lastOn > 0.06) ++pitched[k];
              lastOn = e.t;
            }
          }
          bool drums = false;
          for (const Event& e : song.ev)
            if ((e.status & 0xf0) == 0x90 && (e.status & 15) == 9 && e.b > 0 && e.t < timeAt(fb - 8 * bb)) drums = true;
          if (rhythm.size() >= 12 && drums) {
            auto median = [](std::vector<int> v) {
              std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
              return v[v.size() / 2];
            };
            const int rm = median(std::vector<int>(rhythm.begin() + 8, rhythm.end()));
            const int pm = median(std::vector<int>(pitched.begin() + 8, pitched.end()));
            if (knob("PJ_SWIRL_CODA", 1) > 1) {
              std::string c;
              for (size_t k = 0; k < std::min<size_t>(rhythm.size(), 24); ++k) c += " " + std::to_string(rhythm[k]) + "/" + std::to_string(pitched[k]);
              std::fprintf(stderr, "  (the ending's bars, back from the final note, rhythm/pitched:%s; the body's median %d/%d)\n", c.c_str(), rm, pm);
            }
            int run = 0;
            while (rm >= 4 && run < 32 && run < int(rhythm.size()) &&
                   (3 * rhythm[run] <= rm || (2 * pitched[run] <= pm && 2 * rhythm[run] <= rm)))
              ++run;
            const double start = timeAt(fb - bb * run);
            if (start < cut) {
              std::fprintf(stderr, "  (the brushes: an ending sequence of %d bars from %.1f s, the rhythm section thinned: no swirls in it)\n", run, start);
              cut = start;
            }
          }
        }
        // (the snare's own circling brush, and a swirl the file holds, stop there too: any band, any kit)
        SongClock::get().brushEnd = cut;
        // (said only where a drum plays: an organ's or a choir's log has no brushes to stop; OrchestraReview, keyboards 13)
        if (std::any_of(notes.begin(), notes.end(), [](const DrumPlanNote& nn) { return nn.drum; }))
          std::fprintf(stderr, "  (the brushes: the final note at %.1f s; no brush swirls from %.1f s)\n", final, cut);
      }
      if (final > 0 && drummer) {
        const double bar = 4 * (song.tempo.empty() ? 0.5 : song.tempo.back().len);
        for (size_t q = 0; q < sw.size();) {
          if (sw[q].off > cut) sw[q].off = cut;
          if (sw[q].off - sw[q].on < 1.0) {
            std::fprintf(stderr, "  (the brushes: no swirl into the ending, from %.1f s)\n", sw[q].on);
            sw.erase(sw.begin() + q);
          } else ++q;
        }
        // A proper ending for the drummer of a jazz band (JazzDrumming.md): the file's time-keeping
        // does not run on over the final note (with brushes every such stroke is a sweep, a swoosh
        // under the last chord). Nothing of the drums after the final note; the beat before it left
        // open (the breath); before that a setup figure, three snare strokes in a triplet growing
        // into it, so that the final hit is no surprise.
        if (jazzBand || brushKitWanted()) {
          const double beat = bar / 4;
          int after = 0, open = 0, kept = 0;
          // (what the drummer plays with the held chord stays: a roll, six strokes or more on one drum each within 0.13 s of
          // the last (not a brushed snare's: sweeps), and the hit that ends the chord with the band)
          std::set<const Event*> keep;
          {
            std::map<int, std::vector<const Event*>> by;
            std::set<int> sounding;
            double end = -1;
            for (const Event& e : song.ev) {
              const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
              if (kind != 0x90 && kind != 0x80) continue;
              if (ch == 9) {
                if (kind == 0x90 && e.b > 0 && e.t > final + 0.03 && !(brushKitWanted() && (e.a == 38 || e.a == 40))) by[e.a].push_back(&e);
              } else if (kind == 0x90 && e.b > 0) {
                if (std::fabs(e.t - final) <= 0.06) sounding.insert(id);
              } else if (e.t > final && sounding.erase(id)) {
                end = std::max(end, e.t);
              }
            }
            for (const auto& [key, v] : by) {
              const bool timeKey = key == 42 || key == 44 || key == 46 || key == 51 || key == 53 || key == 59;
              for (size_t a = 0, b; a < v.size(); a = b) {
                for (b = a + 1; b < v.size() && v[b]->t - v[b - 1]->t < 0.13;) ++b;
                for (size_t k = a; k < b; ++k)
                  if ((b - a >= 6 && v[k]->t < end + 0.05) || (!timeKey && end > final + 1 && std::fabs(v[k]->t - end) < 0.05)) keep.insert(v[k]);
              }
            }
          }
          for (Event& e : song.ev) {
            if ((e.status & 15) != 9 || (e.status & 0xf0) != 0x90 || e.b == 0) continue;
            if (keep.count(&e)) { ++kept; continue; }
            if (e.t > final + 0.03) { e.skip = true; ++after; }
            else if (e.t > final - 0.95 * beat && e.t < final - 0.03) { e.skip = true; ++open; }
          }
          for (int q = 0; q < 3; ++q) {
            const double t = final - 2 * beat + q * beat / 3;
            stroke(t, 0x99, 38, std::clamp(int(bandVel(final - 1, final)) - 14 + 9 * q, 24, 100));
            stroke(t + 0.08, 0x89, 38, 0);
          }
          // The pianist and the bassist breathe with the drummer: what they hold into the final note is let go 0.35 of a beat before
          // it, the pedal too; not where one of them plays on in that last beat, a line into the chord. PJ_END_BREATH 0: as written.
          if (knob("PJ_END_BREATH", 1) > 0) {
            const double let = final - 0.35 * beat;
            int pg[16] = {};
            bool down[16] = {}, line = false;
            std::vector<Event*> offs;
            std::vector<uint8_t> pedals;
            const auto rhythm = [&](int ch) { return ch != 9 && (pg[ch] <= 5 || (pg[ch] >= 32 && pg[ch] <= 39)); };
            std::map<int, double> since;
            for (Event& e : song.ev) {
              const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
              if (kind == 0xc0) pg[ch] = e.a;
              if (e.t > final + 0.06 || !rhythm(ch)) continue;
              if (kind == 0xb0 && e.a == 64 && e.t < let) down[ch] = e.b >= 64;
              if (kind == 0x90 && e.b > 0 && !e.skip) {
                line |= e.t > final - 0.95 * beat && e.t < final - 0.06;
                since[id] = e.t;
              } else if (kind == 0x80 || kind == 0x90) {
                if (auto o = since.find(id); o != since.end()) {
                  if (e.t > let && o->second < let) offs.push_back(&e);
                  since.erase(o);
                }
              }
            }
            if (!line) {
              breathAt = let;
              for (Event* e : offs) e->t = let, e->tick = onTick(e->t);
              for (int ch = 0; ch < 16; ++ch)
                if (down[ch]) pedals.push_back(uint8_t(ch));
              added |= !offs.empty();
              for (uint8_t ch : pedals) stroke(let, 0xb0 | ch, 64, 0), stroke(final + 0.05, 0xb0 | ch, 64, 127);
              if (!offs.empty() || !pedals.empty())
                std::fprintf(stderr, "  (the ending: the piano and the bass breathe with the drummer, %d notes let go before the final one)\n", int(offs.size()));
            }
          }
          std::fprintf(stderr, "  (the ending: a triplet on the snare into the last beat, the beat before the final note left open (%d strokes), its time not run on after it (%d strokes)%s)\n",
                       open, after, kept ? strf("; %d kept: with the held chord", kept).c_str() : "");
        }
        bool struck = false;
        for (const DrumPlanNote& nn : notes)
          if (nn.drum && std::fabs(nn.t - final) < 0.05 && (nn.key == 35 || nn.key == 36 || nn.key == 38 || nn.key == 40 || nn.key == 49 || nn.key == 57)) struck = true;
        if (!struck && (jazzBand || brushKitWanted())) {
          // (as loud as the band's last notes ask: a little over them, the crash under them)
          const int lv = int(bandVel(final - 1, final));
          const int hit[3][2] = {{36, std::clamp(lv + 14, 40, 110)}, {38, std::clamp(lv + 8, 36, 104)}, {49, std::clamp(lv - 6, 28, 92)}};
          // (two hands in all: a ride or a hi-hat struck there becomes the crash, a tom stays and the snare is left out)
          int busy = 0;
          for (Event& e : song.ev) {
            if (e.status != 0x99 || e.b == 0 || e.skip || std::fabs(e.t - final) > 0.03) continue;
            if (e.a == 51 || e.a == 59 || e.a == 53 || e.a == 42 || e.a == 46) e.skip = true;
            else if (e.a > 36 && e.a != 44) ++busy;
          }
          for (const auto& h : hit) {
            if ((h[0] == 38 && busy > 0) || (h[0] == 49 && busy > 1)) continue;
            stroke(final, 0x99, h[0], h[1]);
            stroke(final + 0.25, 0x89, h[0], 0);
          }
          std::fprintf(stderr, "  (the ending: the snare, the bass drum and a crash on the final note, %.1f s)\n", final);
        }
      }
    }
    auto whyOf = [](char c) { return c == 'm' ? "as the melody comes again" : c == 'c' ? "the bar after a rare crash" : c == 'r' ? "as the melody rests" : "by the phrase"; };
    for (const CymbalSwirl& s : sw) {
      std::fprintf(stderr, "  (the brushes: a swirl on the %s, bars %d-%d, %.1f-%.1f s, velocity %d; to it %s, back %s)\n",
                   s.key == kKeySwirlRide ? "ride" : s.key == kKeySwirlCrash2 ? "crash (18\")" : "crash (16\")", s.bar0 + 1, s.bar0 + s.bars, s.on, s.off, s.velocity, whyOf(s.in), whyOf(s.back));
      for (int k : {s.key, kKeyRightHandAway}) stroke(s.on, 0x99, k, s.velocity), stroke(s.off, 0x89, k, 0);
    }
    if (added)
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // The cowbell player (cowbellplan.h): each key 56 a stroke it chooses, on the mouth or toward
  // the crown, open or muted by the hand, from the meter and the band; sent as its own keys.
  // (Not a drum machine's own cowbell, the Analog kit's key 56 (src/drummachine.cc): the machine
  // plays it; until 2026-12-11 the planner took it to the acoustic cowbell.)
  {
    std::vector<DrumPlanNote> notes;
    std::vector<size_t> bell;
    int pr[16] = {};
    auto machine = [](int program) { return (program >= 24 && program <= 26) && drumMachineKey(program >= 25, 56); };
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0 && !e.skip) {
        if (ch == 9 && e.a == 56) {
          if (machine(pr[9])) continue;  // (planCowbell counts the keys 56 among the notes: not this one)
          bell.push_back(i);
        }
        notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
      }
    }
    if (!bell.empty()) {
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      std::string said;
      const std::vector<CowbellStroke> st = planCowbell(notes, tm, &said, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, song.compoundSig == 1);
      int sent = 56, prog = 0;
      for (size_t i = 0, j = 0; i < song.ev.size(); ++i) {
        Event& e = song.ev[i];
        if (e.status == 0xc9) prog = e.a;
        if ((e.status & 15) != 9 || e.a != 56 || machine(prog)) continue;
        const int kind = e.status & 0xf0;
        if (j < bell.size() && i == bell[j]) {
          if (st[j].skip) e.skip = true;
          // (the Orchestra kit's key 88 is its tam-tam: the mounted bell's open mouth stroke is key 56's there)
          sent = e.a = uint8_t(prog == 48 && st[j].key == kKeyCowbellMounted0 ? 56 : st[j].key);
          e.b = uint8_t(st[j].velocity);
          ++j;
        } else if (kind == 0x80 || (kind == 0x90 && e.b == 0)) {
          e.a = uint8_t(sent);
        }
      }
      if (!said.empty()) std::fprintf(stderr, "%s\n", said.c_str());
    }
  }
  // The glockenspiel's and the xylophone's narrow compasses (G5 and F4 to C8, sounding): a part written
  // lower is moved up by whole octaves as one, the shift that leaves the fewest notes outside (the
  // smallest of equals), so a line keeps its shape; the keys still outside fold one by one as before.
  // Until 2026-12-03 each key folded alone: a line crossing G5 leapt an octave in the middle.
  // PJ_BARS_PARTSHIFT=0: as before.
  if (knob("PJ_BARS_PARTSHIFT", 1) > 0) {
    struct Narrow { const char* name; int lo, hi; };
    // (The music box's comb too, C4..C8 (src/bars.cc): a part written in C3..C5, as General MIDI files often
    // have it, folded each key below C4 alone, a scale B3-C4 leaping down an octave and 10 dB at every C.
    // PJ_MUSICBOX_PARTSHIFT=0: it folds alone, as before 2026-12-05.)
    static const Narrow kNarrow[] = {{"glockenspiel", 79, 108}, {"xylophone", 65, 108}, {"music-box", 60, 108}};
    static const bool kMusicBox = knob("PJ_MUSICBOX_PARTSHIFT", 1) > 0;
    auto narrow = [](const Instrument* in) -> const Narrow* {
      if (!in) return nullptr;
      for (const auto& k : kNarrow)
        if (!std::strcmp(k.name, in->name) && (kMusicBox || std::strcmp(k.name, "music-box") != 0)) return &k;
      return nullptr;
    };
    // (per channel and program: how many of its notes lie outside under each shift of 0..3 octaves)
    std::map<int, std::array<long, 4>> outside;
    std::map<int, long> count;
    int pr[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0) continue;
      const auto* k = narrow(forProgram(pr[ch]));
      if (!k) continue;
      auto& o = outside[ch * 128 + pr[ch]];
      for (int s = 0; s < 4; ++s) o[s] += e.a + 12 * s < k->lo || e.a + 12 * s > k->hi;
      ++count[ch * 128 + pr[ch]];
    }
    std::map<int, int> shift;
    for (const auto& [id, o] : outside) {
      int best = 0;
      for (int s = 1; s < 4; ++s)
        if (o[s] < o[best]) best = s;
      if (best > 0) {
        shift[id] = 12 * best;
        std::fprintf(stderr, "  %s on channel %d: the part moved up %d octave%s as one (%ld of %ld notes outside its compass, %ld so)\n",
                     forProgram(id % 128)->name, id / 128 + 1, best, best > 1 ? "s" : "", o[0], count[id], o[best]);
      }
    }
    if (!shift.empty()) {
      int pc[16] = {};
      int moved[16][128];  // (each sounding key's shift, for its note-off)
      for (auto& r : moved) std::fill(std::begin(r), std::end(r), 0);
      for (Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pc[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80 && kind != 0xa0)) continue;
        const int key = e.a;
        if (kind == 0x90 && e.b > 0) {
          const auto it = shift.find(ch * 128 + pc[ch]);
          moved[ch][key] = it == shift.end() ? 0 : it->second;
        }
        e.a = uint8_t(std::min(127, key + moved[ch][key]));
      }
    }
  }
  // The winds' compasses are narrow too (the ocarina's A4..F6, the piccolo's D5..B7, the shakuhachi's D4..A6, a reed's
  // two and a half octaves), and General MIDI files write them where the fonts play them: a piccolo or an ocarina part
  // an octave under the instrument (in 5683 files of ~/midifiles: 141 of 214 piccolo parts and 182 of 233 ocarina parts
  // cross the compass's edge, 32 % and 67 % of their notes outside). Each key outside folded alone, so a line crossing
  // the edge leapt an octave there and back. A part is moved by whole octaves as one (-1 .. +2) where that breaks fewer
  // of its steps (the intervals between successive notes that folding changes), then leaves fewer notes outside, the
  // nearer shift of near equals (within 15 %); only a part a tenth of whose notes or more lie outside (written for
  // another octave, as a player would read it) and 2 % of whose steps break: a few low notes still fold alone and
  // the part keeps its octave. The keys still outside fold one by one as before. Over the survey's parts: broken
  // steps piccolo 9124 -> 1162 (104 of 214 parts moved), shakuhachi 3285 -> 507 (20 of 70), ocarina 36069 -> 16637
  // (152 of 233: its compass narrower than most of its parts), flute 6418 -> 2199 (59 of 717); the reeds 1.5x (the
  // bassoon) .. 3.2x (the alto sax) fewer. The flutes PJ_WIND_PARTSHIFT, the reeds
  // PJ_REED_PARTSHIFT (0: each key folds alone, as before 2026-12-05). Not with -reinstrument (its own layout); not the
  // recorders (their player's), the whistle, the pan flute, the bagpipe (its drones) or the brass.
  {
    static const bool kFlutes = knob("PJ_WIND_PARTSHIFT", 1) > 0, kReeds = knob("PJ_REED_PARTSHIFT", 1) > 0;
    static const char* const kFluteNames[] = {"piccolo", "flute", "flute-c", "baroque-flute", "shakuhachi", "ocarina"};
    static const char* const kReedNames[] = {"oboe", "english-horn", "shehnai", "clarinet", "soprano-sax", "alto-sax",
                                             "tenor-sax", "baritone-sax", "bassoon"};
    static const bool kClavi = knob("PJ_CLAV_PARTSHIFT", 1) > 0;  // (F1 .. E6, a bass riff's keys under it)
    auto narrowWind = [&](const Instrument* in) {
      if (!in || !gReinstrument.empty()) return false;
      if (kClavi && !std::strncmp(in->name, "clavi", 5)) return true;
      for (const char* n : kFluteNames)
        if (kFlutes && !std::strcmp(in->name, n)) return true;
      for (const char* n : kReedNames)
        if (kReeds && !std::strcmp(in->name, n)) return true;
      return false;
    };
    // (per channel and program: its notes, by time and, in a chord, from the lowest up: two lines doubled or a
    // chord's notes in the file's order would read as leaps)
    std::map<int, std::vector<std::pair<long, int>>> notes;
    std::map<int, const Instrument*> instOf;
    int pr[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip) continue;
      const Instrument* in = forProgram(pr[ch]);
      if (!narrowWind(in)) continue;
      notes[ch * 128 + pr[ch]].push_back({long(e.tick), e.a});
      instOf[ch * 128 + pr[ch]] = in;
    }
    std::map<int, int> shift;
    for (auto& [id, ns] : notes) {
      std::stable_sort(ns.begin(), ns.end());
      std::vector<int> ks;
      for (const auto& n : ns) ks.push_back(n.second);
      const Instrument* in = instOf[id];
      const int lo = in->lo + in->transpose, hi = in->hi + in->transpose;
      if (ks.size() < 8 || hi - lo < 12) continue;
      auto fold = [&](int k) {
        while (k < lo) k += 12;
        while (k > hi) k -= 12;
        return k;
      };
      long broken[4] = {}, out[4] = {};  // (shifts -1 .. +2 octaves)
      for (int s = 0; s < 4; ++s) {
        const int d = 12 * (s - 1);
        for (size_t i = 0; i < ks.size(); ++i) {
          out[s] += ks[i] + d < lo || ks[i] + d > hi;
          if (i > 0) broken[s] += fold(ks[i] + d) - fold(ks[i - 1] + d) != ks[i] - ks[i - 1];
        }
      }
      // (the fewest broken, then the fewest outside; but the nearest shift whose broken steps are within 15 % (and
      // one) of the fewest: a part an octave up where two would break a little less, its register kept nearer)
      int least = 1;
      for (int s : {2, 0, 3})
        if (broken[s] < broken[least] || (broken[s] == broken[least] && out[s] < out[least])) least = s;
      int best = least;
      for (int s : {1, 2, 0, 3})
        if (broken[s] <= 1.15 * broken[least] + 1) { best = s; break; }
      if (best == 1 || 50 * broken[1] < long(ks.size() - 1) || 10 * out[1] < long(ks.size())) continue;
      shift[id] = 12 * (best - 1);
      std::fprintf(stderr, "  %s on channel %d: the part moved %s %d octave%s as one (%ld of %zu steps broken by folding, %ld so; "
                   "%ld notes outside its compass, %ld so)\n", in->name, id / 128 + 1, best > 1 ? "up" : "down",
                   std::abs(best - 1), std::abs(best - 1) > 1 ? "s" : "", broken[1], ks.size() - 1, broken[best], out[1], out[best]);
    }
    if (!shift.empty()) {
      int pc[16] = {};
      int moved[16][128];  // (each sounding key's shift, for its note-off)
      for (auto& r : moved) std::fill(std::begin(r), std::end(r), 0);
      for (Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pc[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80 && kind != 0xa0)) continue;
        const int key = e.a;
        if (kind == 0x90 && e.b > 0) {
          const auto it = shift.find(ch * 128 + pc[ch]);
          moved[ch][key] = it == shift.end() ? 0 : it->second;
        }
        e.a = uint8_t(std::clamp(key + moved[ch][key], 0, 127));
      }
    }
  }
  // A guitar part written mostly above the top fret (a third of its notes or more: WARM_2.MID's jazz guitar all of them,
  // KEEPTALK.MID's steel half) is played down by whole octaves as one, the least shift that leaves at most half as many
  // notes outside the neck (E2 to the top fret); a line keeps its shape where each key folding alone
  // leapt an octave in its middle. Sparser keys above stay at their pitch, as harmonics (PJ_GUITAR_HIGHHARM, guitarinst.cc).
  // Not with -reinstrument (its own layout). PJ_GUITAR_PARTSHIFT=0: as before (2026-12-05).
  if (knob("PJ_GUITAR_PARTSHIFT", 1) > 0 && gReinstrument.empty()) {
    auto topOf = [](const Instrument* in) -> int {
      if (!in) return -1;
      const size_t n = std::strlen(in->name);
      if (n < 7 || std::strcmp(in->name + n - 7, "-guitar") != 0) return -1;  // (guitar-harmonics: its own player and compass)
      return 64 + guitarSpec(*in).frets;
    };
    std::map<int, std::array<long, 3>> outside;
    std::map<int, long> count, over;
    int pr[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0) continue;
      const int top = topOf(forProgram(pr[ch]));
      if (top < 0) continue;
      const int id = ch * 128 + pr[ch];
      auto& o = outside[id];
      for (int s = 0; s < 3; ++s) o[s] += e.a - 12 * s < 40 || e.a - 12 * s > top;
      over[id] += e.a > top;
      ++count[id];
    }
    std::map<int, int> shift;
    for (const auto& [id, o] : outside) {
      if (3 * over[id] < count[id]) continue;
      int best = 0;
      for (int s = 1; s < 3 && !best; ++s)
        if (2 * o[s] <= o[0]) best = s;  // (the least shift that does: a second octave down only where one is not enough)
      if (best > 0) {
        shift[id] = -12 * best;
        std::fprintf(stderr, "  %s on channel %d: the part moved down %d octave%s as one (%ld of %ld notes above the top fret, %ld outside so)\n",
                     forProgram(id % 128)->name, id / 128 + 1, best, best > 1 ? "s" : "", over[id], count[id], o[best]);
      }
    }
    if (!shift.empty()) {
      int pc[16] = {};
      int moved[16][128];  // (each sounding key's shift, for its note-off)
      for (auto& r : moved) std::fill(std::begin(r), std::end(r), 0);
      for (Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pc[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80 && kind != 0xa0)) continue;
        const int key = e.a;
        if (kind == 0x90 && e.b > 0) {
          const auto it = shift.find(ch * 128 + pc[ch]);
          moved[ch][key] = it == shift.end() ? 0 : it->second;
        }
        e.a = uint8_t(std::max(0, key + moved[ch][key]));
      }
    }
  }
  // A bagpipe tune with no drones written (no key under the chanter's compass): the piper's drones
  // under it all the same, struck in half a beat before the tune and held to its end, as pipes are
  // played: the tenor an octave and the bass two under the chanter's low A (A3, A2). The file's own
  // low keys are its drones as before (PJ_BAGPIPE_DRONES 0: none added).
  if (knob("PJ_BAGPIPE_DRONES", 1) > 0) {
    int pr[16] = {};
    struct Part { long first = -1, last = -1; bool low = false; };
    Part part[16];
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      const Instrument* in = forProgram(pr[ch]);
      if (!in || std::strcmp(in->family, "bagpipe") != 0) continue;
      Part& q = part[ch];
      if (kind == 0x90 && e.b > 0) {
        if (q.first < 0) q.first = long(e.tick);
        if (e.a < in->lo + in->transpose) q.low = true;
      }
      q.last = std::max(q.last, long(e.tick));
    }
    auto secondsAt = [&song](long tick) {
      const double b = double(tick) / song.div;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    // (the chanter's level the bag's, not the file's velocities: a piper squeezes the bag to one steady pressure and
    // accents by gracenotes alone; the panel, 2026-12-11: a tune at v40 came out 10 dB under the same at v120.
    // PJ_BAGPIPE_VEL: every chanter note at this velocity (100; 0: as written))
    static const int kBagVel = int(knob("PJ_BAGPIPE_VEL", 100));
    if (kBagVel > 0) {
      int evened = 0;
      for (Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && ch != 9 && part[ch].first >= 0) e.b = uint8_t(std::clamp(kBagVel, 1, 127)), ++evened;
      }
      if (evened) std::fprintf(stderr, "  (the bagpipe: %d chanter notes at the bag's one pressure, velocity %d)\n", evened, kBagVel);
    }
    bool added = false;
    for (int ch = 0; ch < 16; ++ch) {
      const Part& q = part[ch];
      if (q.first < 0 || q.low) continue;
      const long on = std::max(0L, q.first - song.div / 2), off = q.last + song.div / 4;
      for (int key : {57, 45}) {
        Event e{secondsAt(on), -1, uint8_t(0x90 | ch), uint8_t(key), uint8_t(80)};
        e.tick = uint64_t(on);
        song.ev.push_back(e);
        e = Event{secondsAt(off), 1 << 30, uint8_t(0x80 | ch), uint8_t(key), uint8_t(0)};
        e.tick = uint64_t(off);
        song.ev.push_back(e);
      }
      std::fprintf(stderr, "  (the bagpipe %d: no drones written; its drones on A3 and A2 (%s), %.1f-%.1f s)\n", ch + 1,
                   knob("PJ_BAGPIPE_TENORS", 2) >= 2 ? "two tenors and the bass" : "a tenor and the bass", secondsAt(on), secondsAt(off));
      added = true;
    }
    if (added) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // The duduk's dam: a duduk playing alone has a second duduk under it, the dam, holding the mode's final by circular
  // breathing from before the tune to its end, as Armenian duduk music is played. A duduk part with no other pitched
  // part (drums may play) and a free channel: the dam on that channel, the same program, the melody's last note's
  // pitch class at or under its lowest note within the duduk's reach, at 0.7 of its median velocity. A file that
  // writes its own dam (a second duduk part, or any other pitched part) is played as written. PJ_DUDUK_DAM (1; 0: none).
  if (knob("PJ_DUDUK_DAM", 1) > 0) {
    auto secondsAt = [&song](long tick) {
      const double b = double(tick) / song.div;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    int pr[16] = {}, prog[16], lo[16], lastKey[16], n[16] = {};
    long first[16], last[16], lastOn[16];
    bool any[16] = {};
    std::vector<int> vel[16];
    for (int c = 0; c < 16; ++c) prog[c] = -1, lo[c] = 128, lastKey[c] = -1, first[c] = -1, last[c] = -1, lastOn[c] = -1;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      any[ch] = true;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      if (kind == 0x90 && e.b > 0) {
        if (prog[ch] < 0) prog[ch] = pr[ch];
        if (first[ch] < 0) first[ch] = long(e.tick);
        lo[ch] = std::min(lo[ch], int(e.a));
        if (long(e.tick) >= lastOn[ch]) lastOn[ch] = long(e.tick), lastKey[ch] = e.a;
        vel[ch].push_back(e.b);
        ++n[ch];
      }
      last[ch] = std::max(last[ch], long(e.tick));
    }
    int mel = -1, pitched = 0, freeCh = -1;
    for (int c = 0; c < 16; ++c) {
      if (c == 9 || !n[c]) continue;
      ++pitched;
      const Instrument* in = forProgram(prog[c]);
      if (in && std::strcmp(in->name, "duduk") == 0) mel = c;
    }
    for (int c = 0; c < 16 && freeCh < 0; ++c)
      if (c != 9 && !any[c]) freeCh = c;
    const Instrument* in = mel >= 0 ? forProgram(prog[mel]) : nullptr;
    if (in && pitched == 1 && freeCh >= 0 && n[mel] >= 8) {
      const int reach = in->lo + in->transpose;
      int key = -1;
      for (int k = lo[mel]; k >= reach && key < 0; --k)
        if (k % 12 == lastKey[mel] % 12) key = k;
      for (int k = reach; key < 0 && k < reach + 12; ++k)
        if (k % 12 == lastKey[mel] % 12) key = k;
      std::sort(vel[mel].begin(), vel[mel].end());
      const int v = std::clamp(int(std::lround(0.7 * vel[mel][vel[mel].size() / 2])), 1, 127);
      const long on = std::max(0L, first[mel] - song.div / 2), off = last[mel] + song.div / 4;
      Event e{secondsAt(0), -2, uint8_t(0xc0 | freeCh), uint8_t(prog[mel]), 0};
      e.tick = 0;
      song.ev.push_back(e);
      e = Event{secondsAt(on), -1, uint8_t(0x90 | freeCh), uint8_t(key), uint8_t(v)};
      e.tick = uint64_t(on);
      song.ev.push_back(e);
      e = Event{secondsAt(off), 1 << 30, uint8_t(0x80 | freeCh), uint8_t(key), uint8_t(0)};
      e.tick = uint64_t(off);
      song.ev.push_back(e);
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      static const char* kN[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
      std::fprintf(stderr, "  (the duduk %d alone: its dam on channel %d, %s%d held %.1f-%.1f s at velocity %d)\n", mel + 1, freeCh + 1,
                   kN[key % 12], key / 12 - 1, secondsAt(on), secondsAt(off), v);
    }
  }
  // The director (director.h, Director.md): one reading of the piece for every part. It works
  // on the raw song, before the leads and the plans: the tempo map is replaced by its own (the
  // ritardando, the fermatas) and every event's time found again from its tick; the notes'
  // releases are moved for the articulation; each note-on is given its cue; the instruments
  // whose loudness is their key velocity (a piano, a pluck) get the level and the emphasis there.
  Direction dir;
  int ownCueFrom = 1 << 30;  // (the cues the file player adds of its own, from here: applied whatever the director does)
  std::vector<std::pair<double, float>> dirLevel[16];  // each channel's level curve, in seconds
  std::vector<std::pair<double, float>> ownLevel[16];  // (a wind's or a string's long notes shaped by its player: added to it)
  {
    DirInput di;
    di.div = song.div;
    di.barTicks = song.barTicks;
    di.compoundSig = song.compoundSig;
    di.meters = song.meters;
    std::sort(di.meters.begin(), di.meters.end());
    di.ownTime = song.regridded;
    di.tonic = song.tonic;
    di.minor = song.minor;
    for (const Song::Tempo& x : song.tempo) di.tempo.push_back({x.t, x.beat, x.len});
    struct Span { size_t on, off; const Instrument* inst; int program, bend; bool moved = false; };
    int wheel[16] = {};
    std::vector<Span> spans;
    std::map<int, size_t> open;  // channel * 128 + key -> its span
    std::map<int, int> rideVal;
    int rideMoves[16] = {};
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind == 0xe0) {
        wheel[ch] = (e.b << 7 | e.a) - 8192;
        for (const auto& [id, k] : open)
          if (id / 128 == ch && song.ev[spans[k].on].tick < e.tick && wheel[ch] != spans[k].bend) spans[k].moved = true;
      }
      if ((kind == 0xb0 && (e.a == 11 || e.a == 1 || e.a == 2)) || kind == 0xd0) di.ridden[ch] = true;
      if (kind == 0xb0 && e.a == 11) di.expr[ch].push_back({long(e.tick), e.b});  // (the conductor's sforzandi: src/sforzando.h)
      // (a level really ridden: moved while the channel's notes sound, again and again)
      if (linesOn() && ((kind == 0xb0 && (e.a == 11 || e.a == 2)) || kind == 0xd0)) {
        const int val = kind == 0xd0 ? e.a : e.b, wh = kind == 0xd0 ? 0 : e.a;
        const bool sounding = std::any_of(open.begin(), open.end(), [&](const auto& o) { return o.first / 128 == ch; });
        const auto was = rideVal.find(ch * 128 + wh);
        if (sounding && was != rideVal.end() && std::abs(was->second - val) >= 2) ++rideMoves[ch];
        rideVal[ch * 128 + wh] = val;
      }
      if (kind == 0x90 && e.b > 0) {
        if (ch == 9) {
          // (the Orchestra kit's own keys, drumFor: its hi-hat and ride 27 .. 30, kettledrums 41 .. 53, the hand cymbals)
          const int k = e.a;
          di.drums.push_back({long(e.tick), !orchestraKit(kitProg(pr[9])) ? k : k == 30 ? 51 : k >= 27 && k <= 29 ? 42 + 2 * (k - 27)
                                            : k >= 41 && k <= 53 ? 0 : k == 59 ? 57 : k});
        }
        else di.program[pr[ch] & 127] = true;
      }
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      auto it = open.find(ch * 128 + e.a);
      if (it != open.end()) { spans[it->second].off = i; open.erase(it); }
      if (kind == 0x90 && e.b > 0) {
        open[ch * 128 + e.a] = spans.size();
        spans.push_back({i, i, forProgram(pr[ch]), pr[ch], wheel[ch]});
        // (a wind player's line: a flute, a recorder, a reed, a brass; not a bagpipe's drone-bound chanter)
        if (const Instrument* w = spans.back().inst)
          di.wind[ch] |= (w->kind == Kind::kFlute || w->kind == Kind::kDuct || w->kind == Kind::kEndBlown || w->reed() ||
                          w->lip()) && std::strcmp(w->family, "bagpipe") != 0;
        if (const Instrument* w = spans.back().inst) di.pluck[ch] |= harpsichord(*w), di.sings[ch] |= synthHolds(*w) && std::strcmp(w->family, "lead") == 0;
        if (const Instrument* w = spans.back().inst) di.joins[ch] |= planJoinsFor(*w);
        if (const Instrument* w = spans.back().inst) di.trumpet[ch] |= std::strcmp(w->name, "trumpet") == 0 || std::strcmp(w->name, "muted-trumpet") == 0;
        // (the low brass and the horn breathe by the same plan (Breathing.md 10), on the air their tones take at a
        // key against the trumpet's: Bouhuys 1964's flows, mezzo-forte in the middle of each, about 0.15-0.2 l/s
        // the horn's, 0.3 the trombone's, 0.5 the tuba's, the planner's own fall with the key taken out; PJ_BRASS_BREATHS 0: the trumpets only)
        if (static const bool kBrassBreaths = knob("PJ_BRASS_BREATHS", 1) > 0; kBrassBreaths)
          if (const Instrument* w = spans.back().inst) {
            static const struct { const char* n; float s; } kAir[] = {{"horn", 1.0f}, {"trombone", 1.5f}, {"tuba", 2.1f}};
            for (const auto& a : kAir)
              if (std::strcmp(w->name, a.n) == 0) { di.trumpet[ch] = true; di.airScale[ch] = a.s; }
          }
        // (the singer (voice-lead, src/jazzsinger.h) draws its own line from the marks, src/jazzsinger.cc sung():
        // lined here its keys were flattened to their accents and the line, given as a breath it does not take and a
        // gain its pre-rendered voice does not pass, was lost: a written crescendo, a subito forte not sung at all
        // (the owner, 2026-12-13: "singing could be still more about continuous lines of velocity").
        // PJ_LINE_SINGER=1: lined as before.)
        static const bool kLineSinger = knob("PJ_LINE_SINGER", 0) > 0;
        if (const Instrument* w = spans.back().inst)
          if (linesOn() && holdsTone(*w) && (kLineSinger || knob("PJ_SINGER", 1) <= 0 || std::strcmp(w->name, "voice-lead") != 0)) { di.cont[ch] = true; di.contSlope[ch] = float(lineSlope(*w)); }
        if (const Instrument* w = spans.back().inst)
          di.flute[ch] |= w->kind == Kind::kFlute || w->kind == Kind::kDuct || w->kind == Kind::kEndBlown;
        if (const Instrument* w = spans.back().inst)
          di.tuRu[ch] |= w->kind == Kind::kFlute || w->kind == Kind::kDuct || w->kind == Kind::kEndBlown || std::strcmp(w->name, "oboe") == 0 ||
                         (std::strcmp(w->name, "bassoon") == 0 && knob("PJ_BSN_TURU", 1) > 0);
        if (const Instrument* w = spans.back().inst)
          // (the bassoon's fast runs stay slurred, PJ_BSN_DOUBLE 0: by ear "fast bassoon - slurred better", the oboe's
          // du-gu "better", 2026-12-14; 1: the bassoon double-tongued too)
          di.dblTongue[ch] |= (std::strcmp(w->name, "oboe") == 0 || (std::strcmp(w->name, "bassoon") == 0 && knob("PJ_BSN_DOUBLE", 0) > 0)) &&
                              knob("PJ_REED_DOUBLE", 1) > 0;
        if (const Instrument* w = spans.back().inst) di.cuts[ch] |= std::strcmp(w->family, "whistle") == 0 && knob("PJ_WHISTLE_CUTS", 1) > 0;
        if (const Instrument* w = spans.back().inst)
          for (const char* nm : {"grand-piano", "bright-piano", "electric-grand", "honky-tonk", "upright-piano", "electric-piano-1",
                                 "electric-piano-reed", "electric-piano-2", "celesta", "reed-organ"})
            di.keyLegato[ch] |= std::strcmp(w->name, nm) == 0;
      }
    }
    std::vector<size_t> order;
    for (size_t k = 0; k < spans.size(); ++k)
      if (spans[k].off != spans[k].on && song.ev[spans[k].off].tick > song.ev[spans[k].on].tick) order.push_back(k);
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return song.ev[spans[a].on].tick < song.ev[spans[b].on].tick; });
    for (size_t k : order) {
      const Event& on = song.ev[spans[k].on];
      // (the note's own instrument: a trumpet's or a double reed's longer notes let go early in a Baroque tutti or solo)
      const Instrument* w = spans[k].inst;
      const int release = !w ? 0 : std::strcmp(w->name, "trumpet") == 0 ? 1
                        : std::strcmp(w->name, "oboe") == 0 || std::strcmp(w->name, "english-horn") == 0 || std::strcmp(w->name, "bassoon") == 0 ? 2 : 0;
      di.notes.push_back({long(on.tick), long(song.ev[spans[k].off].tick), on.status & 15, on.a, on.b, release});
      di.maqam.notes.push_back({long(on.tick), long(song.ev[spans[k].off].tick), on.status & 15, on.a, spans[k].program, spans[k].bend, spans[k].moved});
    }
    di.jazzBand = jazzBand;
    di.catalogue = baroqueCatalogue(path);
    {
      int nn[16] = {};
      for (const DirNote& x : di.notes) ++nn[x.ch];
      for (int c = 0; c < 16; ++c) gExprRides[c] = di.rides[c] = rideMoves[c] >= std::max(4, nn[c] / 10);
    }
    {  // (what it is called: the file's name, its folder's, its titles and tracks)
      std::string p = path;
      const size_t a = p.rfind('/'), b = a == std::string::npos || a == 0 ? std::string::npos : p.rfind('/', a - 1);
      di.maqam.text = (b == std::string::npos ? p : p.substr(b + 1)) + song.names;
    }
    if (linesOn() && std::getenv("PJ_LINE_LOG"))
      for (int c = 0; c < 16; ++c)
        if (di.cont[c]) std::fprintf(stderr, "  (channel %d holds its tone%s%s)\n", c + 1, di.rides[c] ? ", its level ridden in the file" : "", di.ridden[c] ? " (some controller)" : "");
    dir = direct(di);
    // (The conductor's sforzandi (src/sforzando.h): each one's lift and times on its note for its player, and the
    // expression the file draws it with held at the level it falls to: the fall is the player's now, not a fader's.)
    if (!dir.sfz.empty()) {
      std::vector<std::pair<long, std::pair<long, int>>> hold[16];  // (from, (to, level))
      for (size_t q = 0; q < order.size() && q < dir.sfz.size(); ++q) {
        const Direction::Sforzando& z = dir.sfz[q];
        if (z.liftDb > 0 && z.breath) song.ev[spans[order[q]].on].sfzBite = true;  // (a bow's: its bite; winds ignore it)
        if (z.liftDb <= 0 || z.breath) continue;  // (a wind's: its breath's, the expression drawn again below)
        Event& on = song.ev[spans[order[q]].on];
        on.sfzLift = z.liftDb, on.sfzHold = z.hold, on.sfzTau = z.tau;
        hold[on.status & 15].push_back({z.from, {z.to, z.floor}});
      }
      int held = 0;
      for (Event& e : song.ev) {
        if ((e.status & 0xf0) != 0xb0 || e.a != 11) continue;
        for (const auto& [from, w] : hold[e.status & 15])
          if (long(e.tick) >= from && long(e.tick) < w.first) { e.b = uint8_t(w.second); ++held; break; }
      }
      std::map<std::pair<int, long>, int> drawn;
      for (const Direction::SfzExpr& x : dir.sfzExpr) drawn[{x.ch, x.tick}] = x.value;
      for (Event& e : song.ev)
        if ((e.status & 0xf0) == 0xb0 && e.a == 11)
          if (auto it = drawn.find({e.status & 15, long(e.tick)}); it != drawn.end()) e.b = uint8_t(it->second), ++held;
      if (std::getenv("PJ_SFZ_LOG")) std::fprintf(stderr, "  (the sforzandi's expression: %d events held at the level they fall to or drawn again)\n", held);
    }
    // (each note's voicing, dB: again where the director gives a held part's keys their velocities anew)
    std::vector<double> voiceDb(order.size(), 0.0);
    auto takeKeyVel = [&](Event& on, size_t q) {
      on.b = uint8_t(dir.keyVel[q]);
      if (q < dir.bodyVel.size() && dir.bodyVel[q] > 0) on.body = uint8_t(dir.bodyVel[q]);
      if (const Instrument* in = spans[order[q]].inst; in && voiceDb[q] != 0) {
        on.b = uint8_t(voicedVelocity(in->name, on.b, voiceDb[q]));
        if (on.body) on.body = uint8_t(voicedVelocity(in->name, on.body, voiceDb[q]));
      }
    };
    {  // A chord's voicing: its top note leads, the inner ones lighter (src/voicing.h, Phrasing.md 2.1; PJ_VOICING)
      int nn[16] = {};
      double key[16] = {};
      std::map<const char*, int> names[16];
      for (size_t k : order) {
        const int ch = song.ev[spans[k].on].status & 15;
        ++nn[ch];
        key[ch] += song.ev[spans[k].on].a;
        if (spans[k].inst) ++names[ch][spans[k].inst->name];
      }
      int melody = -1;
      for (int c = 0; c < 16; ++c)
        if (nn[c] >= 0.05 * order.size() && (melody < 0 || key[c] / nn[c] > key[melody] / nn[melody])) melody = c;
      VoicedPart vp[16];
      for (int c = 0; c < 16; ++c) {
        int most = 0;
        for (auto& [nm, k] : names[c]) if (k > most) { most = k; vp[c].name = nm; }
        vp[c].melody = c == melody;
      }
      {  // (each channel's sustain pedal: down at 64 or more)
        double down[16];
        std::fill(down, down + 16, -1.0);
        for (const Event& e : song.ev) {
          if ((e.status & 0xf0) != 0xb0 || e.a != 64) continue;
          const int ch = e.status & 15;
          if (e.b >= 64 && down[ch] < 0) down[ch] = e.t;
          else if (e.b < 64 && down[ch] >= 0) { vp[ch].pedal.push_back({down[ch], e.t}); down[ch] = -1; }
        }
        for (int c = 0; c < 16; ++c)
          if (down[c] >= 0) vp[c].pedal.push_back({down[c], 1e9});
      }
      std::vector<VoiceNote> vn;
      for (size_t k : order) {
        const Event& on = song.ev[spans[k].on];
        vn.push_back({on.t, song.ev[spans[k].off].t, on.status & 15, on.a, on.b});
      }
      VoicingStats vs;
      const std::vector<double> v = planVoicing(vn, vp, &vs);
      int moved = 0;
      for (size_t q = 0; q < order.size(); ++q) {
        const Span& sp = spans[order[q]];
        if (v[q] == 0 || !sp.inst || vp[song.ev[sp.on].status & 15].name != sp.inst->name) continue;
        voiceDb[q] = v[q];
        song.ev[sp.on].b = uint8_t(voicedVelocity(sp.inst->name, song.ev[sp.on].b, v[q]));
        ++moved;
      }
      if (vs.parts)
        std::fprintf(stderr, "  the voicing: %d chords in %d part%s, their tops leading (%d notes)%s\n", vs.chords, vs.parts - vs.played,
                     vs.parts - vs.played == 1 ? "" : "s", moved, vs.played ? (", " + std::to_string(vs.played) + " voiced by the file").c_str() : "");
      if (vs.across || vs.acrossPlayed)
        std::fprintf(stderr, vs.acrossPlayed ? "  the voicing across the parts: balanced by the file\n"
                                             : "  the voicing across the parts: %d notes struck together balanced, the top leading\n", vs.across);
      // The tail and the start: a dying note's line struck against what is left of its last note (src/tails.h,
      // Phrasing.md 2.2; PJ_TAILS)
      TailPart tp[16];
      for (int c = 0; c < 16; ++c) tp[c].name = vp[c].name, tp[c].pedal = vp[c].pedal;
      std::vector<TailNote> tn;
      for (size_t k : order) {
        const Event& on = song.ev[spans[k].on];
        tn.push_back({on.t, song.ev[spans[k].off].t, long(on.tick), on.status & 15, on.a, on.b});
      }
      TailStats ts;
      const std::vector<int> tv = planTails(tn, tp, dir.phrases, !dir.gridded, &ts);  // (played: off the grid; a notation file with its dynamics is not)
      for (size_t q = 0; q < order.size(); ++q) {
        const Span& sp = spans[order[q]];
        if (tv[q] <= 0 || !sp.inst || tp[song.ev[sp.on].status & 15].name != sp.inst->name) continue;
        song.ev[sp.on].b = uint8_t(tv[q]);
      }
      if (ts.eased + ts.lifted)
        std::fprintf(stderr, "  the tails: of %d line notes %d eased (%.1f dB on average) and %d lifted (%+.1f dB) to the last one's tail%s\n",
                     ts.line, ts.eased, ts.eased ? ts.easedDb / ts.eased : 0.0, ts.lifted, ts.lifted ? ts.liftedDb / ts.lifted : 0.0,
                     dir.gridded ? "" : " (half: a played file)");
    }
    static const bool kRides = knob("PJ_LINE_RIDES", 1) > 0;
    for (int c = 0; c < 16; ++c) dir.rideLined[c] = linesOn() && kRides && di.rides[c] && di.cont[c];
    std::fprintf(stderr, "%s\n", dir.summary.c_str());
    jazzPiece() = dir.jazz;
    ampedPiece() = dir.amped;
    pieceEra() = dir.jazz || dir.amped ? 4 : dir.style == Direction::kBaroque ? 1 : dir.style == Direction::kRomantic ? 3 : dir.style == Direction::kClassical ? 2 : 0;
    rotaryRoom() = dir.sparse || dir.ballad;
    balladPiece() = dir.ballad;
    flamencoPiece() = dir.flamenco;
    tangoPiece() = dir.tango;
    folkPiece() = dir.folk;
    std::fprintf(stderr, "  (the director: %s)\n", dir.jazzWhy.c_str());
    // Director concert-pitch tradition option (PJ_PITCH_TRADITION=1|baroque|german, OrchestraReview Together #7):
    // off (0) by default to keep A=440 tests unchanged; when opted in and neither -pitch nor PJ_PITCH overrode
    // concertPitch(), sets Baroque readings to A=415 Hz and conducted German/Austrian orchestral readings to A=443 Hz.
    if (const char* pt = std::getenv("PJ_PITCH_TRADITION"); pt && *pt && std::strcmp(pt, "0") != 0 &&
        concertPitch() == 440.0 && !std::getenv("PJ_PITCH")) {
      const bool wantBaroque = std::strcmp(pt, "1") == 0 || std::strcmp(pt, "baroque") == 0 || std::strcmp(pt, "on") == 0;
      const bool wantGerman = std::strcmp(pt, "1") == 0 || std::strcmp(pt, "german") == 0 || std::strcmp(pt, "on") == 0;
      if (wantBaroque && dir.style == Direction::kBaroque && !dir.jazz && !dir.amped) {
        concertPitch() = 415.0;
        std::fprintf(stderr, "  (tradition pitch: Baroque A = 415 Hz; PJ_PITCH_TRADITION)\n");
      } else if (wantGerman && dir.conducted > 0 && (dir.style == Direction::kClassical || dir.style == Direction::kRomantic)) {
        concertPitch() = 443.0;
        std::fprintf(stderr, "  (tradition pitch: orchestral A = 443 Hz; PJ_PITCH_TRADITION)\n");
      }
    }
    // The maqam and the iqa' (src/maqam.h, src/iqa.h): the whole band's tuning, set before any
    // instrument is built or calibrated; its rhythm, for the players of the percussion.
    keyTuning() = dir.maqam.tuning;
    {  // (a raga, its tuning and its singer's gestures: src/sing_hindustani.h)
      std::vector<std::string> sung;
      for (const auto& l : song.lyrics) sung.push_back(l.text);
      const std::string raga = readRaga(di.maqam, sung, &keyTuning());
      if (!raga.empty()) std::fprintf(stderr, "  (%s)\n", raga.c_str());
    }
    iqaPiece() = dir.iqa;
    // (the file's own steady quarter tones, now the tuning's: the wheel lets go of them)
    if (dir.maqam.tuning.on && dir.maqam.ownTones) {
      int freed = 0, kept = 0;
      for (int ch = 0; ch < 16; ++ch) {
        if (ch == 9) continue;
        std::map<int, int> down;   // keys sounding
        size_t w = SIZE_MAX;       // the wheel event in force
        double wRange = 200;       // (its range: the file's, or General MIDI's)
        BendRanges br;
        bool mine = false, other = false;  // (notes under it: of those tones alone, of others)
        auto settle = [&] {
          if (w == SIZE_MAX) return;
          Event& e = song.ev[w];
          const double c = ((e.b << 7 | e.a) - 8192) * wRange / 8192;
          if (std::fabs(c) >= 35 && std::fabs(c) <= 65) {
            if (mine && !other) { e.a = 0; e.b = 64; ++freed; }
            else if (mine) ++kept;
          }
        };
        auto see = [&](int key) {
          const double c = w == SIZE_MAX ? 0 : ((song.ev[w].b << 7 | song.ev[w].a) - 8192) * wRange / 8192;
          (dir.maqam.absorbed[key % 12] && std::fabs(c - keyTuning().cents[key % 12]) < 15 ? mine : other) = true;
        };
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          if ((e.status & 15) != ch) continue;
          br.see(e);
          const int kind = e.status & 0xf0;
          if (kind == 0xe0) {
            settle();
            w = i;
            wRange = br.cents[ch] >= 0 ? br.cents[ch] : 200;
            mine = other = false;
            for (const auto& [k, v] : down) see(k);
          } else if (kind == 0x90 && e.b > 0) {
            down[e.a] = 1;
            see(e.a);
          } else if (kind == 0x80 || kind == 0x90) {
            down.erase(e.a);
          }
        }
        settle();
      }
      std::fprintf(stderr, "  (the file's own quarter tones: %d turns of the wheel now the tuning's%s)\n", freed, kept ? (", " + std::to_string(kept) + " kept (other notes under them)").c_str() : "");
    }
    // (An arranger gives a line's quarter tone a channel of its own, for its wheel. With the tone in the
    // band's table they are one player's again: a wind channel of at most two pitch classes, all of the
    // file's own tones, joins the one of the same program it takes turns with. PJ_MAQAM_JOIN=0: not.)
    if (dir.maqam.tuning.on && dir.maqam.ownTones && knob("PJ_MAQAM_JOIN", 1) > 0) {
      struct Ch { int prog = -1, n = 0; bool one = true, own = true, wheel = false; unsigned pcs = 0; int vol = 100, pan = 64; std::vector<std::pair<double, double>> t; } c[16];
      int pr16[16] = {};
      std::map<int, double> on;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        Ch& x = c[ch];
        if (kind == 0xc0) pr16[ch] = e.a;
        if (kind == 0xb0 && e.a == 7) x.vol = e.b;
        if (kind == 0xb0 && e.a == 10) x.pan = e.b;
        if (kind == 0xe0) x.wheel |= (e.b << 7 | e.a) != 8192;  // (one the tuning has not taken)
        if (kind == 0x90 && e.b > 0) {
          x.one &= x.prog < 0 || x.prog == pr16[ch];
          x.prog = pr16[ch];
          ++x.n;
          x.pcs |= 1u << e.a % 12;
          x.own &= dir.maqam.absorbed[e.a % 12];
          on[ch * 128 + e.a] = e.t;
        } else if (kind == 0x80 || kind == 0x90) {
          if (auto it = on.find(ch * 128 + e.a); it != on.end()) { x.t.push_back({it->second, e.t}); on.erase(it); }
        }
      }
      auto windProg = [&](int p) {
        const Instrument* w = p < 0 ? nullptr : forProgram(p);
        return w && (w->kind == Kind::kFlute || w->kind == Kind::kDuct || w->kind == Kind::kEndBlown || w->reed() || w->lip()) && std::strcmp(w->family, "bagpipe") != 0;
      };
      for (int a = 0; a < 16; ++a) {
        const Ch& x = c[a];
        if (a == 9 || x.n < 2 || !x.one || !x.own || x.wheel || __builtin_popcount(x.pcs) > 2 || !windProg(x.prog)) continue;
        int best = -1, bestNear = 0;
        for (int b = 0; b < 16; ++b) {
          const Ch& y = c[b];
          if (b == a || b == 9 || !y.one || y.wheel || y.prog != x.prog || y.n < x.n || std::abs(y.vol - x.vol) > 12 || std::abs(y.pan - x.pan) > 12) continue;
          int near = 0, over = 0;  // (its notes within 0.15 s of one of the other's end or start; over another's)
          for (const auto& [p, q] : x.t) {
            bool nr = false, ov = false;
            for (const auto& [u, v] : y.t) {
              nr |= std::fabs(u - q) < 0.15 || std::fabs(v - p) < 0.15;
              ov |= std::min(q, v) - std::max(p, u) > 0.06;
            }
            near += nr;
            over += ov;
          }
          if (over <= 0.05 * x.n && near >= 0.7 * x.n && near > bestNear) best = b, bestNear = near;
        }
        if (best < 0) continue;
        for (Event& e : song.ev) {
          const int kind = e.status & 0xf0;
          if ((e.status & 15) == a && (kind == 0x90 || kind == 0x80)) e.status = uint8_t(kind | best);
        }
        std::fprintf(stderr, "  (channel %d's %d notes, the line's own tones, joined to channel %d's: one player)\n", a + 1, x.n, best + 1);
      }
    }
    if (!dir.maqam.why.empty()) std::fprintf(stderr, "  (the director: %s)\n", dir.maqam.why.c_str());
    if (!dir.iqaWhy.empty()) std::fprintf(stderr, "  (%s)\n", dir.iqaWhy.c_str());
    // The bass drum the drummer brings for this band (src/drumkit.cc chooseKick; PJ_KICK_KIND: one named).
    {
      KickSetup ks;
      ks.jazz = dir.jazz;
      ks.amped = dir.amped;
      ks.ballad = dir.ballad;
      ks.classical = dir.style != Direction::kUnknown;
      std::vector<double> lens;
      for (const Song::Tempo& x : song.tempo) lens.push_back(x.len);
      if (!lens.empty()) {
        std::nth_element(lens.begin(), lens.begin() + lens.size() / 2, lens.end());
        ks.bpm = 60 / std::max(0.05, lens[lens.size() / 2]);
      }
      bool chan[16] = {}, horn[16] = {}, orch[16] = {};
      int pr16[16] = {}, drumProg = 0;
      long first = -1, last = 0;
      int kicks = 0, onBeat = 0;
      std::vector<int> kv;
      std::set<int> orchKinds;
      int clashes = 0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pr16[ch] = e.a;
        if (kind != 0x90 || e.b == 0) continue;
        if (ch == 9) {
          if (first < 0) { first = long(e.tick); drumProg = pr16[9]; }
          last = long(e.tick);
          clashes += orchestraKit(kitProg(pr16[9])) && (e.a == 57 || e.a == 59);
          if (e.a == 35 || e.a == 36) {
            ++kicks;
            kv.push_back(e.b);
            const long ph = long(e.tick) % song.div;
            onBeat += ph < song.div / 8 || ph > song.div * 7 / 8;
          }
          continue;
        }
        const int p = pr16[ch] & 127;
        chan[ch] = true;
        horn[ch] |= p >= 56 && p <= 71;
        orch[ch] |= (p >= 40 && p <= 60) || (p >= 68 && p <= 75);
        if ((p >= 40 && p <= 60) || (p >= 68 && p <= 75)) orchKinds.insert(p);
        ks.brassSection |= p == 61;
        // Resolve bass program via forProgram() (PJ_KICK_BASS_SYNC=1, OrchestraReview Guitars p.2082):
        // when jazzBand swaps GM 33/35 to double-bass (gJazzUpright), report upright bass rather than
        // electric bass to chooseKick so jazz ballads select the 16"/18" jazz kick; 0 restores raw GM check.
        static const bool kKickBassSync = knob("PJ_KICK_BASS_SYNC", 1) > 0;
        const Instrument* bi = kKickBassSync && p >= 32 && p <= 39 ? forProgram(p) : nullptr;
        if (bi && std::strcmp(bi->name, "double-bass") == 0) {
          ks.uprightBass = true;
        } else {
          ks.electricBass |= p >= 33 && p <= 39;
          ks.uprightBass |= p == 32;
        }
        ks.organ |= p >= 16 && p <= 18;
      }
      for (int c = 0; c < 16; ++c) { ks.parts += chan[c]; ks.horns += horn[c]; ks.orchestral += orch[c]; }
      ks.brushes = first >= 0 && kitOf(drumProg) == Kit::kBrush;
      ks.kitProgram = first >= 0 ? kitProg(drumProg) : -1;
      ks.jazz |= first >= 0 && kJazzKit && kitFor(drumProg) == Kit::kJazz;  // (the file's Jazz kit: a jazz drummer's kick)
      const double beats = first >= 0 ? std::max(1.0, double(last - first) / song.div) : 1;
      ks.kicksPerBeat = kicks / beats;
      if (!kv.empty()) {
        std::nth_element(kv.begin(), kv.begin() + kv.size() / 2, kv.end());
        ks.kickVel = kv[kv.size() / 2];
      }
      ks.kickOnBeat = kicks ? double(onBeat) / kicks : 0;
      clashSize() = clashSizeFor(int(orchKinds.size()));
      if (clashes > 0)
        std::fprintf(stderr, "  (the concert cymbals: %d cm, the clash's weight x%.1f: %zu orchestral instruments; PJ_CLASH_SIZE %.2f)\n", clashSize() >= 1 ? 51 : 46,
                     std::pow(6.0, std::max(0.0, clashSize() - 1)), orchKinds.size(), clashSize());
      if (first >= 0) {
        std::string why;
        if (!chosenKick()) chosenKick() = chooseKick(ks, &why);
        else why = std::string(chosenKick()) + ": PJ_KICK_KIND";
        if (kicks > 0) std::fprintf(stderr, "  (the bass drum: %s)\n", why.c_str());
        // The kit tuned for the piece (planKit): the pitch classes sounding, in seconds, all the
        // parts' and the bass's (a bass program, or under C3) apart.
        double pcs[12] = {}, bassPc[12] = {};
        std::map<int, double> onAt;
        int prg[16] = {};
        for (const Event& e : song.ev) {
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) prg[ch] = e.a;
          if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
          const int id = ch * 128 + e.a;
          auto it = onAt.find(id);
          if (it != onAt.end()) {
            const double d = std::clamp(e.t - it->second, 0.0, 8.0);
            pcs[e.a % 12] += d;
            if ((prg[ch] >= 32 && prg[ch] <= 39) || e.a < 48) bassPc[e.a % 12] += d;
            onAt.erase(it);
          }
          if (kind == 0x90 && e.b > 0) onAt[id] = e.t;
        }
        std::string plan;
        planKit(chosenKick(), pcs, bassPc, &plan);
        std::fprintf(stderr, "  (the kit tuned: %s)\n", plan.c_str());
        // The snare and the toms gated, by the rules (src/snaregate.h, PJ_SNARE_GATE, PJ_TOM_GATE).
        DrumGateInput sg;
        sg.jazz = ks.jazz;
        sg.amped = ks.amped;
        sg.ballad = ks.ballad;
        sg.electricBass = ks.electricBass;
        sg.classical = ks.classical && !ks.electricBass && !ks.amped && 2 * ks.orchestral >= ks.parts;
        sg.barBeats = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
        sg.power = ks.kitProgram == 16;
        int prs[16] = {};
        std::vector<double> quarter;  // (the tempo map's at each stroke)
        size_t tm = 0;
        for (const Event& e : song.ev) {
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) prs[ch] = e.a;
          if (kind != 0x90 || e.b == 0) continue;
          const double beat = double(e.tick) / song.div;
          if (ch != 9) { ++sg.notes[prs[ch] & 127]; continue; }
          const bool snare = e.a == 38 || e.a == 40;
          const bool tom = e.a == 41 || e.a == 43 || e.a == 45 || e.a == 47 || e.a == 48 || e.a == 50;
          if (e.a == 37) ++sg.crossSticks;
          if (e.a == (song.gs ? 25 : 29)) ++sg.rolls;
          if (!snare && !tom) continue;
          (snare ? sg.snare : sg.toms).push_back({beat, e.a, e.b});
          sg.brushes |= kitOf(prs[9]) != Kit::kStandard || orchestraKit(kitProg(prs[9]));
          while (tm + 1 < song.tempo.size() && song.tempo[tm + 1].beat <= beat) ++tm;
          if (!song.tempo.empty()) quarter.push_back(song.tempo[tm].len);
        }
        sg.bpm = ks.bpm;
        if (!quarter.empty()) {
          std::nth_element(quarter.begin(), quarter.begin() + quarter.size() / 2, quarter.end());
          sg.bpm = 60 / std::max(0.05, quarter[quarter.size() / 2]);
        }
        std::fputs(planDrumGates(sg).c_str(), stderr);
        // The kick's length tied to the rhythm (src/kicklength.h, PJ_KICK_LEN): what plays 35 and 36.
        {
          KickLengthInput kl;
          int pk = 0;
          for (const Event& e : song.ev) {
            const int ch = e.status & 15, kind = e.status & 0xf0;
            if (ch == 9 && kind == 0xc0) pk = e.a;
            if (ch != 9 || kind != 0x90 || e.b == 0 || (e.a != 35 && e.a != 36)) continue;
            kl.beats.push_back(double(e.tick) / song.div);
            kl.keys.push_back(e.a);
            if (!kl.inst) {
              const int kp = kitProg(pk);
              static const bool k909 = knob("PJ_909_KIT", 1) > 0;
              kl.inst = machineKit(kp) == 26 && k909 ? "PJ909" : machineKit(kp) >= 25 ? "analog-kit" : kp == 24 && e.a == 36 ? "electronic-kit" : chosenKick() ? chosenKick() : "jazz-kick";
            }
          }
          kl.jazz = ks.jazz;
          kl.ballad = ks.ballad;
          kl.classical = sg.classical;
          kl.brushes = ks.brushes;
          kl.bpm = sg.bpm;
          // A played record (the kick as it rings): folk, bluegrass or a string band, punk, a garage band. By the
          // file's name and its tracks' words; else by the band: the folk instruments' tune (the director's
          // folk idiom, or accordion, harmonica, banjo, fiddle, bagpipe, whistles a fifth of the notes with no
          // electric or synth sound); the banjo and fiddle a tenth with the acoustic guitars a quarter; overdriven
          // or distorted guitars a sixth, no synths, fast (150 a minute or more: punk) or a small band's (three
          // sounds at most, or a combo organ's: a garage band).
          {
            std::string text;
            const size_t sl = path.find_last_of('/');
            for (char c : (sl == std::string::npos ? path : path.substr(sl + 1)) + " " + song.names) text += char(std::tolower((unsigned char)c));
            for (const char* w : {"bluegrass", "folk", "punk", "garage"})
              if (!kl.played && text.find(w) != std::string::npos) kl.played = w;
            double all = 0, folkN = 0, picked = 0, acoustic = 0, dirt = 0, synth = 0, electric = 0, organ = 0;
            int sounds = 0;
            for (int pg = 0; pg < 128; ++pg) all += sg.notes[pg];
            for (int pg = 0; pg < 128; ++pg) {
              const double n = sg.notes[pg];
              if (n <= 0) continue;
              sounds += n >= 0.03 * all;
              if ((pg >= 104 && pg <= 111) || (pg >= 75 && pg <= 79 && pg != 76) || (pg >= 21 && pg <= 23)) folkN += n;
              if (pg == 105 || pg == 110) picked += n;
              if (pg == 24 || pg == 25) acoustic += n;
              if (pg == 29 || pg == 30) dirt += n;
              if ((pg >= 80 && pg <= 103) || pg == 38 || pg == 39) synth += n;
              if ((pg >= 26 && pg <= 31) || pg == 4 || pg == 5 || pg == 33 || pg == 34 || pg == 36 || pg == 37) electric += n;
              if (pg == 16 || pg == 17) organ += n;
            }
            if (!kl.played && all > 0) {
              if (dir.folk || (folkN >= 0.2 * all && synth == 0 && electric == 0)) kl.played = "folk";
              else if (picked >= 0.1 * all && picked + acoustic >= 0.25 * all && synth == 0 && dirt == 0) kl.played = "bluegrass or a string band";
              else if (dirt >= 0.16 * all && synth == 0 && sg.bpm >= 150) kl.played = "punk";
              else if (dirt >= 0.16 * all && synth == 0 && (sounds <= 3 || organ > 0)) kl.played = "a garage band";
            }
          }
          std::fputs(planKickLength(kl).c_str(), stderr);
        }
      }
    }
    // The flutes of a Baroque piece played on the Baroque flute (PJ_BAROQUE_FLUTE, 1; 0: never,
    // 2: always where it can): the director read the piece as Baroque, or the file is named by a
    // Baroque catalogue (BWV, HWV, TWV, BuxWV, RV: Bach, Handel, Telemann, Buxtehude, Vivaldi). Only
    // if every flute note is in its compass (D4 .. D6: it has no third octave, and a note folded
    // down is a wrong note), and not when -reinstrument says what the flute is.
    {
      static const double kBf = knob("PJ_BAROQUE_FLUTE", 1.0);
      const bool catalogue = baroqueCatalogue(path);
      bool ruled = false;
      for (const auto& [from, to] : gReinstrument) ruled |= from == "*" || from == "flute";
      const Instrument* bf = findInstrument("baroque-flute");
      if (kBf > 0 && bf && !ruled && (kBf >= 2 || dir.style == Direction::kBaroque || catalogue)) {
        int flutes = 0, lo = 127, hi = 0;
        for (const Span& sp : spans)
          if (sp.inst && std::strcmp(sp.inst->name, "flute") == 0) {
            ++flutes;
            lo = std::min(lo, int(song.ev[sp.on].a));
            hi = std::max(hi, int(song.ev[sp.on].a));
          }
        if (flutes > 0 && lo >= bf->lo && hi <= bf->hi) {
          gBaroqueFlute = bf;
          std::fprintf(stderr, "  the flutes on the Baroque flute (%s; their compass %d .. %d)\n",
                       dir.style == Direction::kBaroque ? "a Baroque reading" : catalogue ? "a Baroque catalogue's number" : "PJ_BAROQUE_FLUTE 2", lo, hi);
        } else if (flutes > 0) {
          std::fprintf(stderr, "  (the flutes stay modern: their notes %d .. %d beyond the Baroque flute's %d .. %d)\n", lo, hi, bf->lo, bf->hi);
        }
      }
    }
    // (the times must be the ticks' through the tempo map: so they are in a file as read)
    auto secAt = [](const std::vector<DirTempo>& tm, int div, uint64_t tick) {
      const double b = double(tick) / div;
      size_t k = 0;
      while (k + 1 < tm.size() && tm[k + 1].beat <= b) ++k;
      return tm.empty() ? b * 0.5 : tm[k].t + (b - tm[k].beat) * tm[k].len;
    };
    bool byTicks = true;
    for (const Event& e : song.ev) byTicks &= std::fabs(secAt(di.tempo, song.div, e.tick) - e.t) < 2e-3;
    if (dir.self && !byTicks) {
      std::fprintf(stderr, "  (the winds' own reading: the events' times are not their ticks': left out)\n");
      dir.self = false;
    }
    if (dir.acts && !byTicks) {
      std::fprintf(stderr, "  (director: the events' times are not their ticks': it stays out)\n");
      dir.acts = false;
    }
    // The vibrato for every note (Direction::vib): a cue of its own holding only the director's
    // vibrato, everything else as written; where the reading below gives a note its whole cue,
    // that replaces it. (Not the organs, with their own plans; not the drums.)
    if (dir.vib) {
      const size_t nq = std::min(order.size(), dir.cues.size());
      int planned = 0;
      for (size_t q = 0; q < nq; ++q) {
        const Span& sp = spans[order[q]];
        Event& on = song.ev[sp.on];
        if ((on.status & 15) == 9 || (sp.inst && (std::strcmp(sp.inst->family, "organ") == 0 || isTonewheel(sp.inst)))) continue;
        Cue v{};
        v.v[kCueLevel] = v.v[kCueLevelEnd] = 0.5f;
        v.v[kCueSwellPeak] = 0.5f;
        v.v[kCueLength] = 1;
        for (int k : {int(kCueVibDepth), int(kCueVibDelay), int(kCueVibRate), int(kCuePhraseEnd), int(kCueTongue), int(kCueJoin), int(kCuePhraseStart), int(kCueClimax), int(kCueMelody), int(kCueVibNear), int(kCueVibWould)})
          v.v[k] = dir.cues[q].v[k];
        v.v[kCueOnly] = 1;
        on.cue = int(dir.cues.size());
        dir.cues.push_back(v);
        ++planned;
      }
      if (planned > 0)  // (none planned, an organ's or a piano's piece: not said)
      std::fprintf(stderr, "  the director's vibrato and phrase ends: planned for every part's notes (%d)%s\n", planned,
                   dir.acts ? "" : dir.self ? ", the winds' read lines their whole reading" : ", only that");
    }
    if (dir.acts) {
      for (size_t q = 0; q < order.size(); ++q) {
        const Span& sp = spans[order[q]];
        const Cue& c = dir.cues[q];
        Event& on = song.ev[sp.on];
        Event& off = song.ev[sp.off];
        if (q < dir.onShift.size()) {  // (a trill played alive, the notes inégales: ticks moved; the organs too)
          on.tick = uint64_t(std::max(0L, long(on.tick) + dir.onShift[q]));
          off.tick = std::max(on.tick + 1, uint64_t(std::max(0L, long(off.tick) + dir.offShift[q])));
        }
        // (the organs articulate and balance by their own plans: they take the shared time only)
        if (sp.inst && (std::strcmp(sp.inst->family, "organ") == 0 || isTonewheel(sp.inst))) continue;
        if (q < dir.inhale.size() && dir.inhale[q].secs > 0) {  // (its breath goes where the note goes: below)
          on.air = uint8_t(std::clamp(int(std::lround(100 * dir.inhale[q].secs)), 1, 127) + (dir.inhale[q].nose ? 128 : 0));
          on.airLitres = uint8_t(std::clamp(int(std::lround(25 * dir.inhale[q].litres)), 1, 127));
        }
        on.cue = int(q);
        if (c.v[kCueLength] != 1) off.tick = on.tick + uint64_t(std::max(1.0, double(off.tick - on.tick) * c.v[kCueLength]));  // (over 1: a harpsichord's over-legato, the director's)
        // Key velocity: the emphasis for all; the level too where velocity is the loudness.
        const bool lined = dir.lined[on.status & 15];  // (its level is its line's: the key keeps a smaller accent)
        if ((lined || dir.rideLined[on.status & 15]) && q < dir.keyVel.size() && dir.keyVel[q] > 0) takeKeyVel(on, q);  // (as believed: Phrasing.md 2.0)
        double g = 1 + (lined ? 0.12 : 0.22) * c.v[kCueAccent];
        // (the reed organ's level is its feet's, the agogo's its stroke's, set each block: not in their keys as well)
        // (the fretless and the slap basses, though a gain follows their keys, have no breath to take it: in the keys too)
        if (sp.inst && (!velocityAsGain(*sp.inst) || std::strcmp(sp.inst->name, "fretless-bass") == 0 || slapBassInstrument(*sp.inst)) && !lined && !harmoniumInstrument(*sp.inst) && std::strcmp(sp.inst->name, "agogo") != 0) g *= 1 + 1.1 * (c.v[kCueLevel] - 0.5);
        on.b = uint8_t(std::clamp(int(std::lround(on.b * g)), 1, 127));
      }
      // The ornaments the player adds (Direction::orns, PJ_ORNAMENTS): each one's notes written in before the note it
      // graces, slurred to it and to each other (each a tick over into the next: the legato a player's fingers make),
      // its note begun where the ornament leaves it; each with a cue of its own from the note's (no vibrato, no phrase
      // end; the first keeps the note's way in and its weight, the others lighter), the note's own slurred into and
      // lighter (the resolution). Not the organs (their own plans) nor the drums.
      // (Nor in a piece sung in Japanese: its ornaments are the singer's own, the kobushi: src/sing_japan.h.)
      if (!dir.orns.empty() && ![&] { std::vector<std::string> t; for (const auto& l : song.lyrics) t.push_back(l.text); return hindustaniPiece().on /* (nor in a raga's piece: its ornaments are the singer's, src/sing_hindustani.h) */ || japanOrnamentsOut(t) || tarabOrnamentsOut(t) /* (nor under Arabic words: the singer's own 'urab in the maqam's steps, src/sing_tarab.h) */ || finnicOrnamentsOut(t) /* (nor in a runo song, a note a syllable: src/sing_finnic.h) */ || russianOrnamentsOut(t) /* (nor in a Church Slavonic chant: src/sing_russian.h) */
          || [&] {  // (nor under the words of the other traditions that have their singer's own ornaments: a trill was written into a jeli's praise line, the era's graces into a fado; PJ_ORNAMENTS_TRADITIONS=1: written in, as before)
               static const bool kIn = [] { const char* e = std::getenv("PJ_ORNAMENTS_TRADITIONS"); return e && std::atoi(e) > 0; }();
               if (kIn || t.empty()) return false;
               switch (guessLyricLanguage(t)) {
                 case LyricLang::kMandarin: case LyricLang::kZulu: case LyricLang::kXhosa: case LyricLang::kSotho: case LyricLang::kSwahili:
                 case LyricLang::kBambara: case LyricLang::kYoruba: case LyricLang::kWolof: return true;
                 default: break;
               }
               std::string about = lyricScoreAbout(), palo;
               for (char& ch : about) ch = char(std::tolower(static_cast<unsigned char>(ch)));
               if (iberiaCanteAbout(about, &palo)) return true;
               for (const char* w : {"fado", "bossa", "samba", "tango", "bolero", "ranchera", "huayno", "yarav", "blues", "gospel", "spiritual"})
                 if (about.find(w) != std::string::npos) return true;
               return false;
             }(); }()) {
        std::vector<Event> added;
        int done = 0;
        // The singer takes the director's ornaments by the licence of its style (SingerDesign.md 6.4, 6.5; 17 step 5):
        // a sung part's ornaments are asked of its ornament layer, not written in over it. As written (0): none;
        // conventions only (1, the classical file): the appoggiatura and the port de voix (a phrase end's, the
        // convention singers of the time took as written) and the cadential trill, no mordent nor turn; expected
        // variation (2, the baroque file): every kind; at 1 and 2 no more than the layer's density a phrase over the
        // part (rounded, at least one), taken one a phrase first, the appoggiaturas before the trills, then in time;
        // improvised (3): all the director's. The style is the singer's own (PJ_SINGER_STYLE, else a score's song with
        // words by the reading's era). PJ_SINGER_ORN_LICENCE=0: as before, every one written in.
        std::vector<char> keepOrn(dir.orns.size(), 1);
        if (static const bool kLic = knob("PJ_SINGER_ORN_LICENCE", 1) > 0; kLic) {
          auto sungAt = [&](size_t q) { return q < order.size() && spans[order[q]].inst && std::strcmp(spans[order[q]].inst->name, "voice-lead") == 0; };
          std::vector<size_t> sung;
          for (size_t k = 0; k < dir.orns.size(); ++k)
            if (sungAt(size_t(dir.orns[k].note))) sung.push_back(k);
          JazzSinger::Style st = JazzSinger::styleNamed(std::getenv("PJ_SINGER_STYLE"));
          if (st == JazzSinger::kAuto && song.score && std::any_of(song.lyrics.begin(), song.lyrics.end(), [](const auto& l) { return !l.text.empty(); }))
            st = dir.style == Direction::kBaroque ? JazzSinger::kBaroque : dir.style == Direction::kClassical ? JazzSinger::kClassical : JazzSinger::kRomantic;
          double dens = 0;
          const int lvl = JazzSinger::licenceOf(st, kLayerOrnament, &dens);
          if (!sung.empty() && lvl < 3) {
            for (size_t k : sung) keepOrn[k] = 0;
            auto phraseAt = [&](long tick) {
              for (size_t f = 0; f < dir.phrases.size(); ++f)
                if (tick >= dir.phrases[f].first && tick < dir.phrases[f].second) return int(f);
              return -1;
            };
            std::set<int> parts;  // (the sung part's phrases)
            for (const Span& sp : spans)
              if (sp.inst && std::strcmp(sp.inst->name, "voice-lead") == 0) parts.insert(phraseAt(long(song.ev[sp.on].tick)));
            const int cap = lvl == 0 ? 0 : std::max(1, int(std::lround(dens * double(parts.size()))));
            auto rank = [](const char* kind) {
              const std::string s = kind ? kind : "";
              return s == "appoggiatura" || s == "port de voix" ? 0 : s == "cadential trill" ? 1 : 2;
            };
            std::vector<size_t> cand;
            for (size_t k : sung)
              if (lvl >= 2 || rank(dir.orns[k].kind) < 2) cand.push_back(k);
            std::stable_sort(cand.begin(), cand.end(), [&](size_t x, size_t y) { return rank(dir.orns[x].kind) < rank(dir.orns[y].kind); });
            int took = 0;
            std::set<int> used;
            for (int pass = 0; pass < 2; ++pass)
              for (size_t k : cand) {
                if (took >= cap || keepOrn[k]) continue;
                const int f = phraseAt(long(song.ev[spans[order[size_t(dir.orns[k].note)]].on].tick));
                if (pass == 0 && used.count(f)) continue;
                keepOrn[k] = 1, used.insert(f), ++took;
              }
            std::fprintf(stderr, "  (the singer's ornament licence, %s: %d of the director's %zu ornaments on the sung part taken, %d at most over its %zu phrases)\n",
                         kSingerStyles[st >= 0 && st < JazzSinger::kAuto ? st : 0].name, took, sung.size(), cap, parts.size());
          }
        }
        for (size_t ko = 0; ko < dir.orns.size(); ++ko) {
          const Direction::Orn& o = dir.orns[ko];
          if (!keepOrn[ko]) continue;
          const size_t q = size_t(o.note);
          if (q >= order.size() || o.seg.empty()) continue;
          const Span& sp = spans[order[q]];
          if ((song.ev[sp.on].status & 15) == 9 || (sp.inst && (std::strcmp(sp.inst->family, "organ") == 0 || isTonewheel(sp.inst) || harmoniumInstrument(*sp.inst)))) continue;
          // (nor a bass line: nobody trills a walking bass; nor jazz parts unless jazz ornaments,
          // PJ_NO_JAZZ_ORN=1, OrchestraReview Guitars #2; nor the plucked instruments of other traditions,
          // whose graces are their own: the sitar's meend, the koto's oshi-de; the review of 2026-12-11)
          static const bool kNoJazzOrn = knob("PJ_NO_JAZZ_ORN", 1) > 0;
          if (dir.jazz && kNoJazzOrn) continue;
          if (sp.inst && (std::strcmp(sp.inst->family, "bass") == 0 || sp.inst->circuit()))
            continue;
          if (sp.inst && [&] {
                for (const char* nm : {"sitar", "shamisen", "koto", "kalimba", "banjo"})
                  if (std::strcmp(sp.inst->name, nm) == 0) return true;
                return false;
              }())
            continue;
          Event& on = song.ev[sp.on];
          Event& off = song.ev[sp.off];
          const long delta = q < dir.onShift.size() ? dir.onShift[q] : 0;
          const Cue base = dir.cues[q];
          for (size_t k = 0; k < o.seg.size(); ++k) {
            const long t0 = o.seg[k].first + delta, t1 = (k + 1 < o.seg.size() ? o.seg[k + 1].first : o.mainAt) + delta;
            Cue c = base;
            c.v[kCueVibDepth] = 0;
            c.v[kCuePhraseEnd] = 0;
            c.v[kCueClimax] = 0;
            c.v[kCueLegato] = 1;
            c.v[kCueLength] = 1;
            if (k > 0) {
              c.v[kCueJoin] = 1;
              c.v[kCuePhraseStart] = 0;
              c.v[kCueAccent] = std::max(-1.0f, base.v[kCueAccent] - 0.1f);
            }
            Event a = on, b = off;
            a.a = b.a = uint8_t(std::clamp(o.seg[k].second, 0, 127));
            a.tick = uint64_t(std::max(0L, t0));
            b.tick = uint64_t(std::max(t0 + 1, t1 + 1));
            if (k > 0) a.b = uint8_t(std::clamp(int(std::lround(on.b * 0.9)), 1, 127));
            a.cue = int(dir.cues.size());
            dir.cues.push_back(c);
            a.order = b.order = on.order;
            added.push_back(a);
            added.push_back(b);
          }
          on.tick = uint64_t(std::max(0L, o.mainAt + delta));
          if (off.tick <= on.tick) off.tick = on.tick + 1;
          Cue& m = dir.cues[q];
          m.v[kCueJoin] = 1;
          m.v[kCuePhraseStart] = 0;
          m.v[kCueAccent] = std::max(-1.0f, m.v[kCueAccent] - 0.1f);
          ++done;
        }
        song.ev.insert(song.ev.end(), added.begin(), added.end());
        if (done) std::fprintf(stderr, "  (the ornaments written in: %d, %zu notes)\n", done, added.size() / 2);
      }
      // The old-time fiddle's drones (PJ_FIDDLE_DRONE, 1; 0: none). The panel, 2026-12-11: "The fiddler drones because
      // the tune lives on it"; a reel had no open-string double stops and no cross-tuning. In a folk tune, a fiddle's
      // (or a violin's) note on a beat, an eighth or longer, takes the open string under the one it is stopped on
      // along with it, where the two sound well together (a third, fourth, fifth, sixth or octave), a little softer
      // and with no vibrato of its own; the open strings tuned by the tune's key as the fiddlers cross-tune (A: AEAE,
      // D: ADAE, G: GDGD; else GDAE). The fiddle's vibrato itself little: x0.3.
      if (dir.oldTime && knob("PJ_FIDDLE_DRONE", 1) > 0) {
        int open[4] = {55, 62, 69, 76};
        const char* tuning = "GDAE";
        if (song.tonic == 9) open[0] = 57, open[1] = 64, tuning = "AEAE";
        else if (song.tonic == 2) open[0] = 57, tuning = "ADAE";
        else if (song.tonic == 7) open[2] = 67, open[3] = 74, tuning = "GDGD";
        std::map<int, std::vector<size_t>> lines;  // (channel -> its fiddle notes, in time)
        for (size_t k = 0; k < spans.size(); ++k)
          if (spans[k].inst && (std::strcmp(spans[k].inst->name, "fiddle") == 0 || std::strcmp(spans[k].inst->name, "violin") == 0))
            lines[song.ev[spans[k].on].status & 15].push_back(k);
        std::vector<Event> added;
        int droned = 0, all = 0;
        const long e8 = std::max(1, song.div / 2), bar = song.barTicks > 0 ? long(song.barTicks) : 4L * song.div;
        for (auto& [ch, ln] : lines) {
          std::sort(ln.begin(), ln.end(), [&](size_t x, size_t y) { return song.ev[spans[x].on].tick < song.ev[spans[y].on].tick; });
          for (size_t j = 0; j < ln.size(); ++j) {
            Event& on = song.ev[spans[ln[j]].on];
            const Event& off = song.ev[spans[ln[j]].off];
            ++all;
            if (on.cue >= 0 && size_t(on.cue) < dir.cues.size()) dir.cues[size_t(on.cue)].v[kCueVibDepth] *= 0.3f, dir.cues[size_t(on.cue)].v[kCueVibWould] *= 0.3f;
            const long len = long(off.tick) - long(on.tick), pos = long(on.tick) % bar;
            if (len < e8 - e8 / 8 || (pos % (2 * e8) > e8 / 8 && len < 2 * e8)) continue;  // (an eighth on a beat, or a quarter anywhere)
            const int m = on.a;
            int s = -1;
            for (int q = 0; q < 4; ++q)
              if (m > open[q] && m - open[q] <= 7) s = q;  // (the string it is stopped on, in first position)
            if (s <= 0) continue;
            const int d = open[s - 1], iv = (m - d) % 12;
            if (!(iv == 0 || iv == 3 || iv == 4 || iv == 5 || iv == 7 || iv == 8 || iv == 9)) continue;
            // (not where the drone's key is a neighbour's melody note: their ends and starts would cross)
            if ((j > 0 && song.ev[spans[ln[j - 1]].on].a == d) || (j + 1 < ln.size() && song.ev[spans[ln[j + 1]].on].a == d)) continue;
            Event a = on, b = off;
            a.a = b.a = uint8_t(d);
            a.b = uint8_t(std::clamp(int(std::lround(on.b * 0.72)), 1, 127));
            b.tick = std::max(a.tick + 1, off.tick > 0 ? off.tick - 1 : off.tick);
            if (on.cue >= 0 && size_t(on.cue) < dir.cues.size()) {
              Cue c = dir.cues[size_t(on.cue)];
              // (one player, one cue: the tune's vibrato and its part stay, an open string has no use for them)
              c.v[kCueAccent] = std::max(-1.0f, c.v[kCueAccent] - 0.3f);
              a.cue = int(dir.cues.size());
              dir.cues.push_back(c);
            }
            added.push_back(a);
            added.push_back(b);
            ++droned;
          }
        }
        song.ev.insert(song.ev.end(), added.begin(), added.end());
        if (all) std::fprintf(stderr, "  (the fiddle's old-time manner: tuned %s, %d of its %d notes with an open string droned along, its vibrato x0.3)\n", tuning, droned, all);
      }
      // The piper's gracing (PJ_BAGPIPE_GRACE, 1; 0: as written). The bag never stops and the chanter has no tongue:
      // a note said again, a phrase's start and a beat's weight are made by gracenotes, ~30 ms each, on the beat (the
      // panel, 2026-12-11: no doublings, throws or grips; the College of Piping's rudiments): a repeated note split
      // by a high-G gracenote (by a high A on high G), a phrase's first note opened by one, and a strong beat's note
      // reached from another note doubled (high G, the note, the gracenote above it: low G..C a D, D an E, E an F#,
      // F# a high G). A file that writes its own (a tenth of its notes 60 ms or shorter) is left as written.
      if (knob("PJ_BAGPIPE_GRACE", 1) > 0) {
        std::map<int, std::vector<size_t>> pipes;
        for (size_t k = 0; k < spans.size(); ++k)
          if (spans[k].inst && std::strcmp(spans[k].inst->family, "bagpipe") == 0 && song.ev[spans[k].on].a >= 67) pipes[song.ev[spans[k].on].status & 15].push_back(k);
        auto lenAtTick = [&song](long tick) {  // (seconds a tick)
          const double b = double(tick) / song.div;
          size_t k = 0;
          while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
          return (song.tempo.empty() ? 0.5 : song.tempo[k].len) / song.div;
        };
        std::vector<Event> added;
        int reps = 0, starts = 0, doublings = 0;
        const long bar = song.barTicks > 0 ? long(song.barTicks) : 4L * song.div;
        for (auto& [ch, ln] : pipes) {
          std::sort(ln.begin(), ln.end(), [&](size_t x, size_t y) { return song.ev[spans[x].on].tick < song.ev[spans[y].on].tick; });
          int own = 0;
          for (size_t k : ln) own += double(song.ev[spans[k].off].tick - song.ev[spans[k].on].tick) * lenAtTick(long(song.ev[spans[k].on].tick)) <= 0.06;
          if (10 * own >= int(ln.size())) continue;
          for (size_t j = 0; j < ln.size(); ++j) {
            Event& on = song.ev[spans[ln[j]].on];
            Event& off = song.ev[spans[ln[j]].off];
            const long t = long(on.tick), len = long(off.tick) - t;
            const double spt = lenAtTick(t);
            const long g = std::max(1L, std::lround(0.030 / spt));  // (a gracenote's ticks)
            const int m = on.a;
            const Event* prev = j > 0 ? &song.ev[spans[ln[j - 1]].off] : nullptr;
            const bool start = !prev || double(t - long(prev->tick)) * spt > 0.12;
            const bool repeat = !start && song.ev[spans[ln[j - 1]].on].a == m;
            const bool strong = (t % bar) == 0 || (bar >= 4 * song.div && (t % bar) == bar / 2);
            std::vector<int> graces;
            if (repeat || start) graces = {m == 79 ? 81 : 79};
            else if (strong && m <= 78 && len * spt >= 0.18) graces = {79, m, m <= 73 ? 74 : m == 74 ? 76 : m == 76 ? 78 : 79};
            if (graces.empty() || len <= long(graces.size() + 2) * g) continue;
            if (graces.size() == 3) ++doublings; else if (repeat) ++reps; else ++starts;
            for (size_t k = 0; k < graces.size(); ++k) {
              Event a = on, b = off;
              a.a = b.a = uint8_t(graces[k]);
              a.tick = uint64_t(t + long(k) * g);
              b.tick = uint64_t(t + long(k + 1) * g);
              a.b = uint8_t(std::max(1, int(on.b)));
              if (on.cue >= 0 && size_t(on.cue) < dir.cues.size()) {
                Cue c = dir.cues[size_t(on.cue)];
                c.v[kCueVibDepth] = 0;
                c.v[kCueLegato] = 1;
                c.v[kCueJoin] = 1;
                c.v[kCuePhraseEnd] = 0;
                a.cue = int(dir.cues.size());
                dir.cues.push_back(c);
              }
              added.push_back(a);
              added.push_back(b);
            }
            on.tick = uint64_t(t + long(graces.size()) * g);
          }
        }
        song.ev.insert(song.ev.end(), added.begin(), added.end());
        if (!added.empty())
          std::fprintf(stderr, "  (the piper's gracing: %d repeated notes split, %d phrase starts, %d doublings; %zu gracenotes)\n", reps, starts, doublings, added.size() / 2);
      }
      // The Irish whistle's ornaments in a folk tune (PJ_WHISTLE_ORN, 1; 0: as written; the panel, 2026-12-11: "no cuts,
      // no taps, no rolls"). The whistle has no tongue to spare in a reel: a note said again is split by a cut, a quick
      // upper note (~22 ms, a finger lifted: the tune's own note a third or so above), and a bar's first note reached
      // from another is opened by one; a long note on a strong beat (a quarter or longer, at least 0.25 s) is rolled:
      // the note, a cut, the note, a tap (a finger striking the hole below: the tune's note a step under), the note,
      // in three even parts. Not on the whistle's lowest note (nothing to tap under it: there it stays plain). A file
      // that writes its own (a tenth of its notes 60 ms or shorter) is left as written.
      if (dir.folk && knob("PJ_WHISTLE_ORN", 1) > 0) {
        std::map<int, std::vector<size_t>> wh;
        for (size_t k = 0; k < spans.size(); ++k)
          if (spans[k].inst && std::strcmp(spans[k].inst->name, "whistle") == 0) wh[song.ev[spans[k].on].status & 15].push_back(k);
        auto lenAtTick = [&song](long tick) {  // (seconds a tick)
          const double b = double(tick) / song.div;
          size_t k = 0;
          while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
          return (song.tempo.empty() ? 0.5 : song.tempo[k].len) / song.div;
        };
        std::vector<Event> added;
        int cuts = 0, rolls = 0;
        const long bar = song.barTicks > 0 ? long(song.barTicks) : 4L * song.div;
        for (auto& [ch, ln] : wh) {
          std::sort(ln.begin(), ln.end(), [&](size_t x, size_t y) { return song.ev[spans[x].on].tick < song.ev[spans[y].on].tick; });
          int own = 0, lowest = 128;
          std::map<int, int> used;  // (the tune's keys and how often)
          for (size_t k : ln) {
            own += double(song.ev[spans[k].off].tick - song.ev[spans[k].on].tick) * lenAtTick(long(song.ev[spans[k].on].tick)) <= 0.06;
            ++used[song.ev[spans[k].on].a];
            lowest = std::min(lowest, int(song.ev[spans[k].on].a));
          }
          if (10 * own >= int(ln.size()) || ln.size() < 8) continue;
          const Instrument* in = spans[ln[0]].inst;
          const int bottom = in->lo + in->transpose;
          auto above = [&](int m) {  // (the cut: the tune's lowest key a third or more above, else a third)
            for (auto& [k, n] : used)
              if (k >= m + 3 && k <= m + 5) return k;
            return m + 4;
          };
          auto below = [&](int m) {  // (the tap: the tune's key a step under)
            for (int k = m - 1; k >= m - 2; --k)
              if (used.count(k)) return k;
            return m - 2;
          };
          for (size_t j = 0; j < ln.size(); ++j) {
            Event& on = song.ev[spans[ln[j]].on];
            Event& off = song.ev[spans[ln[j]].off];
            const long t = long(on.tick), len = long(off.tick) - t;
            const double spt = lenAtTick(t);
            const long g = std::max(1L, std::lround(0.022 / spt));
            const int m = on.a;
            const Event* prev = j > 0 ? &song.ev[spans[ln[j - 1]].off] : nullptr;
            const bool joined = prev && double(t - long(prev->tick)) * spt <= 0.08;
            const bool repeat = joined && song.ev[spans[ln[j - 1]].on].a == m;
            const bool barStart = joined && (t % bar) == 0;
            const bool strong = (t % bar) == 0 || (bar >= 4 * song.div && (t % bar) == bar / 2);
            // (graces: {key, start tick, end tick}; the note's own pieces between them)
            struct G { int key; long a, b; };
            std::vector<G> gr;
            std::vector<std::pair<long, long>> pieces;
            if (strong && len >= song.div - song.div / 8 && len * spt >= 0.25 && m - 1 > bottom && below(m) >= bottom) {
              const long p3 = len / 3;
              if (p3 <= 2 * g) continue;
              gr = {{above(m), t + p3, t + p3 + g}, {below(m), t + 2 * p3, t + 2 * p3 + g}};
              pieces = {{t, t + p3}, {t + p3 + g, t + 2 * p3}, {t + 2 * p3 + g, t + len}};
              ++rolls;
            } else if ((repeat || barStart) && len > 3 * g) {
              gr = {{above(m), t, t + g}};
              ++cuts;
            } else {
              continue;
            }
            auto cueOf = [&](bool grace) {
              if (on.cue < 0 || size_t(on.cue) >= dir.cues.size()) return on.cue;
              Cue c = dir.cues[size_t(on.cue)];
              c.v[kCueLegato] = 1;
              c.v[kCueJoin] = 1;
              if (grace) c.v[kCueVibDepth] = 0, c.v[kCuePhraseEnd] = 0;
              dir.cues.push_back(c);
              return int(dir.cues.size()) - 1;
            };
            for (const G& x : gr) {
              Event a = on, b = off;
              a.a = b.a = uint8_t(std::clamp(x.key, 0, 127));
              a.tick = uint64_t(x.a);
              b.tick = uint64_t(x.b);
              a.cue = cueOf(true);
              added.push_back(a);
              added.push_back(b);
            }
            if (pieces.empty()) {
              on.tick = uint64_t(t + g);
            } else {  // (a roll: the note in three pieces, slurred through its cut and its tap)
              on.tick = uint64_t(pieces[0].first);
              const uint64_t end = off.tick;
              off.tick = uint64_t(pieces[0].second);
              for (size_t q = 1; q < pieces.size(); ++q) {
                Event a = on, b = off;
                a.tick = uint64_t(pieces[q].first);
                b.tick = q + 1 == pieces.size() ? end : uint64_t(pieces[q].second);
                a.cue = cueOf(false);
                added.push_back(a);
                added.push_back(b);
              }
            }
          }
        }
        song.ev.insert(song.ev.end(), added.begin(), added.end());
        if (cuts + rolls)
          std::fprintf(stderr, "  (the whistle's ornaments: %d cuts on repeated notes and bars' first notes, %d rolls on long strong notes)\n", cuts, rolls);
      }
      // Mutes: a muted trumpet is another instrument (General MIDI 60): the trumpets' channels
      // change program where the mutes go on and come off. (The strings take theirs from the cue.)
      {
        std::set<int> trumpets;
        for (const Span& sp : spans)
          if (sp.inst && std::strcmp(sp.inst->name, "trumpet") == 0) trumpets.insert(song.ev[sp.on].status & 15);
        std::vector<Event> pc;
        for (int ch : trumpets)
          for (auto& [tick, on] : dir.mutes) {
            Event e{0, 0, uint8_t(0xc0 | ch), uint8_t(on ? 59 : 56), 0};
            e.tick = uint64_t(tick);
            pc.push_back(e);
          }
        song.ev.insert(song.ev.begin(), pc.begin(), pc.end());
      }
      song.tempo.clear();
      for (const DirTempo& x : dir.tempo) song.tempo.push_back({x.t, x.beat, x.len});
      for (Event& e : song.ev) e.t = secAt(dir.tempo, song.div, e.tick);
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      for (int ch = 0; ch < 16; ++ch)
        for (auto& [tick, lv] : dir.level[ch]) dirLevel[ch].push_back({secAt(dir.tempo, song.div, uint64_t(tick)), lv});
    }
    if (!dir.acts && dir.lines) {
      // (the volume lines of a file with its own performance: the strings' and the others' keys read as a
      // line and accents too; the winds' below)
      for (size_t q = 0; q < order.size(); ++q) {
        Event& on = song.ev[spans[order[q]].on];
        const int ch = on.status & 15;
        if (dir.lined[ch] && !(dir.self && di.wind[ch]) && q < dir.keyVel.size() && dir.keyVel[q] > 0) takeKeyVel(on, q);
      }
      if (!dir.self)
        for (int ch = 0; ch < 16; ++ch)
          for (auto& [tick, lv] : dir.level[ch]) if (dir.lined[ch]) dirLevel[ch].push_back({secAt(di.tempo, song.div, uint64_t(tick)), lv});
    }
    if (!dir.acts && !dir.keyVel.empty()) {
      // (a part whose level the file rides itself (CC 11, CC 7) and that holds its tone: the ride is its line, its
      // keys only their accents, not each a fader step on top of it: Phrasing.md 2.0, PJ_VELRIDE)
      for (size_t q = 0; q < order.size() && q < dir.keyVel.size(); ++q) {
        Event& on = song.ev[spans[order[q]].on];
        const int ch = on.status & 15;
        if (dir.rideLined[ch] && !dir.lined[ch] && dir.keyVel[q] > 0) takeKeyVel(on, q);
      }
    }
    if (!dir.acts && !dir.heardLen.empty()) {  // (the joins heard from a recording: a detached note's key let go sooner)
      bool moved = false;
      for (size_t q = 0; q < order.size() && q < dir.heardLen.size(); ++q) {
        const float len = dir.heardLen[q];
        if (len <= 0 || len >= 1) continue;
        Event& on = song.ev[spans[order[q]].on];
        Event& off = song.ev[spans[order[q]].off];
        if (off.t <= on.t) continue;
        off.t = on.t + (off.t - on.t) * len;
        off.tick = on.tick + uint64_t(std::max(1.0, double(off.tick - on.tick) * len));
        moved = true;
      }
      if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
    if (!dir.acts && dir.self) {
      // The winds' own reading: their notes' cues (the emphasis, the vibrato; a quantized file's
      // lengths, its breaths and sighs: a played one keeps its own but for the breaths) and their
      // levels, at the file's own times.
      bool moved = false;
      for (size_t q = 0; q < order.size(); ++q) {
        const Span& sp = spans[order[q]];
        const Event& on0 = song.ev[sp.on];
        const int ch = on0.status & 15;
        if (dir.level[ch].empty() || !di.wind[ch]) continue;  // (not a wind line of its own)
        const Cue& c = dir.cues[q];
        Event& on = song.ev[sp.on];
        Event& off = song.ev[sp.off];
        if (q < dir.inhale.size() && dir.inhale[q].secs > 0) {  // (its breath goes where the note goes: below)
          on.air = uint8_t(std::clamp(int(std::lround(100 * dir.inhale[q].secs)), 1, 127) + (dir.inhale[q].nose ? 128 : 0));
          on.airLitres = uint8_t(std::clamp(int(std::lround(25 * dir.inhale[q].litres)), 1, 127));
        }
        on.cue = int(q);
        if (dir.gridded && q < dir.onShift.size() && (dir.onShift[q] || dir.offShift[q])) {
          on.tick = uint64_t(std::max(0L, long(on.tick) + dir.onShift[q]));
          off.tick = std::max(on.tick + 1, uint64_t(std::max(0L, long(off.tick) + dir.offShift[q])));
          on.t = secAt(di.tempo, song.div, on.tick);
          off.t = secAt(di.tempo, song.div, off.tick);
          moved = true;
        }
        const bool aired = di.trumpet[ch] && !dir.inhale.empty();  // (its breaths are planned: src/breathplan.h)
        const float len = dir.gridded || (aired && c.v[kCueLegato] == 0) ? c.v[kCueLength] : std::min(1.0f, std::max(c.v[kCueLength], c.v[kCueLegato] > 0 ? 1.0f : 0.83f));
        if (len < 1 && off.t > on.t) {
          off.t = on.t + (off.t - on.t) * len;
          off.tick = on.tick + uint64_t(std::max(1.0, double(off.tick - on.tick) * len));
          moved = true;
        }
        if (q < dir.keyVel.size() && dir.keyVel[q] > 0) takeKeyVel(on, q);  // (its line is in the level: src/velline.h)
        on.b = uint8_t(std::clamp(int(std::lround(on.b * (1 + (dir.lined[ch] ? 0.12 : 0.22) * c.v[kCueAccent]))), 1, 127));
      }
      if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      for (int ch = 0; ch < 16; ++ch)
        for (auto& [tick, lv] : dir.level[ch]) dirLevel[ch].push_back({secAt(di.tempo, song.div, uint64_t(tick)), lv});
    }
  }
  // A straight-written jazz file swung (the owner, 2026-11-28: "all straight written jazz should
  // swung, particularly drums and bass togther"; src/rideplan.h, Hihat.md). A jazz reading whose
  // off-beat eighths are written straight (at least 16, and three times as many at the half
  // beat as at two thirds), on a grid, and not a Latin piece (bongos, congas, timbales, claves,
  // guiro, cabasa or maracas; a cross-stick bossa pattern; or bossa, samba, latin, mambo, rumba,
  // salsa, beguine, bolero in its name). Every beat's second half moved to the swing's point: the
  // drums and the bass at the drummer's ratio for the tempo (drummerSwing), the other parts at a
  // soloist's (partSwing). PJ_SWING=0: as written.
  // Then the drummer's ride and hi-hat (planRide): accents, the band's level, variation.
  // The bars of a file that changes its time signature, for these players, who count from beat 0 in bars of one length: that of most of
  // the piece; after a bar of another length the count goes on at the next whole bar, so that 1 is 1 again and a lone odd bar is one bar
  // of its phrase (a pick-up bar too). Until the end of their plans song.tempo has these beats. PJ_BAR_MAP 0: bars of the first signature.
  std::vector<std::pair<double, double>> barJumps;  // (a beat so counted, how far it is ahead of the file's)
  const std::vector<Song::Tempo> fileTempo = song.tempo;
  const long fileBar = song.barTicks;
  const auto fileBeat = [&](double b) {
    double by = 0;
    for (const auto& [from, x] : barJumps) by = from <= b + 1e-9 ? x : by;
    return b - by;
  };
  const auto barBeat = [&](double b) {
    double by = 0;
    for (const auto& [from, x] : barJumps) by = from - x <= b + 1e-9 ? x : by;
    return b + by;
  };
  if (song.meters.size() > 1 && !song.tempo.empty() && song.div > 0 && knob("PJ_BAR_MAP", 1) > 0) {
    std::vector<std::pair<uint64_t, long>> mt = song.meters;
    std::stable_sort(mt.begin(), mt.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
    uint64_t end = 0;
    for (const Event& e : song.ev) end = std::max(end, uint64_t(e.tick));
    if (mt.front().first > 0) mt.insert(mt.begin(), {0, 4L * song.div});
    std::map<long, uint64_t> lasts;
    for (size_t i = 0; i < mt.size(); ++i)
      if (const uint64_t z = i + 1 < mt.size() ? std::min(end, mt[i + 1].first) : end; z > mt[i].first) lasts[mt[i].second] += z - mt[i].first;
    long most = song.barTicks;
    for (const auto& [len, ticks] : lasts)
      if (!lasts.count(most) || ticks > lasts[most]) most = len;
    const double bar = double(most) / song.div;
    double by = 0;
    for (size_t i = 0; i < mt.size() && double(end) / song.div < kMaxPlanBeats; ++i) {
      const uint64_t z = i + 1 < mt.size() ? std::min(end, mt[i + 1].first) : end;
      for (uint64_t t = mt[i].first; t < z; t += uint64_t(std::max(1L, mt[i].second))) {
        const double b = double(t) / song.div, want = bar * std::ceil((b + by) / bar - 1e-6);
        if (want > b + by + 1e-6) by = want - b, barJumps.push_back({want, by});
      }
    }
    if (!barJumps.empty()) {
      song.barTicks = most;
      std::vector<Song::Tempo> tm;
      size_t j = 0;
      for (size_t i = 0; i < fileTempo.size(); ++i) {
        const Song::Tempo& x = fileTempo[i];
        const double next = i + 1 < fileTempo.size() ? fileTempo[i + 1].beat : 1e18;
        tm.push_back(x);
        tm.back().beat = barBeat(x.beat);
        for (; j < barJumps.size() && barJumps[j].first - barJumps[j].second < next - 1e-9; ++j) {
          const double b = barJumps[j].first - barJumps[j].second;
          if (b <= x.beat + 1e-9) continue;
          tm.push_back(x);
          tm.back().t = x.t + (b - x.beat) * x.len - 1e-6;
          tm.back().beat = barJumps[j].first;
        }
      }
      song.tempo = std::move(tm);
      std::fprintf(stderr, "  (time signatures change: the rhythm section's bars of %g beats, the count set right at %d places)\n", bar, int(barJumps.size()));
    }
  }
  bool drumsGridded = false, jazzTime = false, straightTime = false;  // (straightTime: a pop, rock or soul backbeat on the grid)
  BandBeat bandOff;  // (where the band's beat is against the tempo map)
  Grooves grooves;  // (a jazz piece's, by the phrase: planGrooves; and the tune's form: findForm)
  grooves.form.bar = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
  std::string groovesSaid;
  BandLevel bandLoud;  // (a jazz piece's: how loud the band is, by the beat; the drummer and the bassist go with it)
  std::vector<double> swingDepth;  // (the rhythm section's swing course by the beat, where it is swung)
  JazzTime jazzClock;              // (what the jazz guitarist's time leans on: the pocket's course)
  std::map<std::pair<int, uint64_t>, double> jazzLag;  // (a jazz guitar's note: how far behind it the drummer's swing would put it, s)
  int bassChannel = -1;
  bool latinPiece = false;
  bool bassPocketed = false, bassMannered = false;  // (the bass's lean, its quarters' lengths already planned: planPocket, chooseBassManner)
  {
    auto beatAt = [&](double t) {
      if (song.tempo.empty()) return t / 0.5;
      const Song::Tempo* x = &song.tempo.front();
      for (const Song::Tempo& y : song.tempo)
        if (y.t <= t) x = &y;
      return x->beat + (t - x->t) / x->len;
    };
    auto lenAt = [&](double t) {
      if (song.tempo.empty()) return 0.5;
      const Song::Tempo* x = &song.tempo.front();
      for (const Song::Tempo& y : song.tempo)
        if (y.t <= t) x = &y;
      return x->len;
    };
    int half = 0, third = 0, grid = 0, ons = 0, latin = 0, cross = 0, drumOn = 0, drumGrid = 0;
    for (const Event& e : song.ev) {
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
      const double b = beatAt(e.t), f = b - std::floor(b);
      const double g = double(e.tick % uint64_t(song.div)) * 12 / song.div;  // (the file's own ticks: on a 12th of a beat exactly)
      const bool onGrid = std::fabs(g - std::round(g)) * song.div / 12 < 0.5;
      ++ons;
      grid += onGrid;
      half += std::fabs(f - 0.5) < 0.03;
      third += std::fabs(f - 2.0 / 3) < 0.04;
      if ((e.status & 15) == 9) {
        ++drumOn;
        drumGrid += onGrid;
        latin += (e.a >= 60 && e.a <= 66) || e.a == 75 || e.a == 73 || e.a == 74 || e.a == 69 || e.a == 70;
        cross += e.a == 37;
      }
    }
    drumsGridded = drumOn > 0 && drumGrid >= 0.9 * drumOn;
    std::string name = path + " " + song.title;
    for (char& c : name) c = char(std::tolower((unsigned char)c));
    bool latinName = false;
    for (const char* w : {"bossa", "samba", "latin", "mambo", "rumba", "salsa", "beguine", "bolero"})
      latinName |= name.find(w) != std::string::npos;
    // Jazz time, not only a jazz band's instruments (a piano and a GM upright bass are in many pop
    // files: 81 of the collection's were swung by that reading, Creep and Hero among them). A
    // walking bass (a third or more of its steps a quarter to another pitch, 45 % or less quicker),
    // no rock backbeat (the snare on both 2 and 4 in under 40 % of the drummed bars), the ride
    // keeping the time (3 strokes a bar or more). research/gm_compare/work/swing/jazzgate.py.
    // The bass: the lowest line (a tuba's as well: the Flintstones), as the director takes it.
    bool walking = false, backbeat = false;
    int bassCh = -1;
    {
      std::map<int, std::vector<std::pair<long, int>>> bassLine;
      std::map<int, std::pair<double, int>> low;  // (a channel's keys' sum, notes)
      std::map<long, int> snare;
      std::set<long> drumBars;
      int rideOn = 0;
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
        const double q = barBeat(double(e.tick) / song.div);
        if (ch == 9) {
          const long bar = long(std::floor(q / bpb));
          drumBars.insert(bar);
          rideOn += e.a == 51 || e.a == 59 || e.a == 53;
          const double in = q - bar * bpb;
          if (e.a >= 37 && e.a <= 40) snare[bar] |= (std::fabs(in - 1) < 0.1 ? 1 : 0) | (std::fabs(in - 3) < 0.1 ? 2 : 0) | (std::fabs(in - 2) < 0.1 ? 4 : 0);
        } else {
          low[ch].first += e.a;
          ++low[ch].second;
          auto& l = bassLine[ch];
          if (l.empty() || long(e.tick) != l.back().first) l.push_back({long(e.tick), e.a});
        }
      }
      int struck = 0;  // (bars with the snare on 2 and 4, or on 3 alone)
      for (const auto& [bar, m] : snare) struck += (m & 3) == 3 || m == 4;
      backbeat = drumBars.size() >= 8 && bpb == 4 && struck >= 0.4 * drumBars.size();
      const std::vector<std::pair<long, int>>* line = nullptr;
      double lowest = 52;
      for (auto& [ch, l] : bassLine)
        if (const double m = low[ch].first / low[ch].second; low[ch].second >= 16 && m < lowest) { lowest = m; line = &l; bassCh = ch; }
      if (line && line->size() > 16 && !drumBars.empty()) {
        int move = 0, quick = 0, back = 0;
        for (size_t i = 1; i < line->size(); ++i) {
          const long d = (*line)[i].first - (*line)[i - 1].first;
          move += std::labs(d - song.div) <= song.div / 8 && (*line)[i].second != (*line)[i - 1].second;
          quick += d < song.div * 7 / 8;
        }
        for (auto& [bar, m] : snare) back += (m & 3) == 3;
        const double steps = double(line->size() - 1);
        walking = move >= 0.33 * steps && quick <= 0.45 * steps && back < 0.4 * drumBars.size() && rideOn >= 3.0 * drumBars.size();
      }
    }
    const bool jazz = (jazzPiece() || jazzBand) && walking;
    jazzTime = (jazzPiece() || jazzBand) && (walking || (half + third >= 16 && third >= 0.6 * (half + third)));
    // (A drum machine's own shuffle is not a jazz drummer's: a machine kit (808, 909, electronic) with its drums on the grid and
    // no walking bass keeps the time the file gives it, no ghosts, no ride, no lean. PJ_MACHINE_TIME=0: read as jazz, as before.)
    if (jazzTime && !walking && !jazzBand && drumsGridded && knob("PJ_MACHINE_TIME", 1) > 0 && knob("PJ_DIRECTOR_JAZZ", -1) < 1) {
      int kit = 0;
      for (const Event& e : song.ev) {
        if ((e.status & 15) != 9) continue;
        if ((e.status & 0xf0) == 0xc0) kit = e.a;
        if ((e.status & 0xf0) == 0x90 && e.b > 0) break;
      }
      if (machineKit(kit)) {
        jazzTime = jazzPiece() = dir.jazz = false;
        std::fprintf(stderr, "  (a drum machine's shuffle: its steps as set, not a jazz drummer's)\n");
      }
    }
    const bool straight = half >= 16 && half >= 3 * third && grid >= 0.7 * ons;
    const bool isLatin = latin >= 16 || cross >= 32 || latinName;
    latinPiece = isLatin;
    // (straight eighths, a Latin groove in them, or the director's count: under 30 % of the off-beats swung; not a swung one)
    SongClock::get().straight = straight || (isLatin && half >= 2 * third) || (dir.swingShare >= 0 && dir.swingShare < 0.3);
    if (SongClock::get().straight && (jazzBand || brushKitWanted()) && knob("PJ_SNARE_STRAIGHT", 1) > 0)
      std::fprintf(stderr, "  (the brushes: %s (eighths %ld straight, %ld swung), the left hand in lines, not circles)\n", isLatin ? "a Latin groove" : "straight eighths", long(half), long(third));
    bassChannel = bassCh;
    // (a part put on a grid, whichever, shuffled or a tick off, stands on a few places of the beat; one played in on many)
    const auto machineMade = [&](int ch) {
      std::map<uint64_t, int> place;
      int all = 0, most = 0;
      for (const Event& e : song.ev)
        if (e.status == (0x90 | ch) && e.b > 0) ++place[e.tick % uint64_t(song.div)], ++all;
      std::vector<int> n;
      for (const auto& [p, k] : place) n.push_back(k);
      std::sort(n.rbegin(), n.rend());
      for (size_t i = 0; i < n.size() && i < 12; ++i) most += n[i];
      return all > 0 && most >= 0.9 * all;
    };
    {
      int pr9 = 0;
      for (const Event& e : song.ev)
        if (e.status == 0xc9) pr9 = e.a;
      straightTime = backbeat && machineMade(9) && !jazzTime && !latinName && !tunedToMaqam() && !brushKitWanted() && kitFor(pr9) == Kit::kStandard && machineKit(pr9) == 0 &&
                     pr9 != 48 && knob("PJ_STRAIGHT", 1) > 0;
    }
    if (jazzTime || straightTime) {  // (the band's level, the tune's form)
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      // The band as it will be heard: each note's velocity, its part's faders (CC 7, CC 11) and, where the director took a
      // crescendo out of the keys into the part's line, the line (20 dB a unit).
      const auto holds = [](int p) { return (p >= 16 && p <= 23) || (p >= 40 && p <= 44) || (p >= 48 && p <= 54) || (p >= 56 && p <= 95) || p == 110; };
      const auto isBassPart = [&](int ch, int p) { return ch == bassCh || (bassCh < 0 && p >= 32 && p <= 39); };
      std::vector<std::pair<double, double>> fader[16];  // (s, dB)
      int cc[16][2];
      for (auto& c : cc) c[0] = 100, c[1] = 127;
      for (const Event& e : song.ev)
        if ((e.status & 0xf0) == 0xb0 && (e.a == 7 || e.a == 11)) {
          int* c = cc[e.status & 15];
          c[e.a == 11] = e.b;
          fader[e.status & 15].push_back({e.t, 40 * std::log10(std::max(1, c[0]) / 100.0 * std::max(1, c[1]) / 127.0)});
        }
      const auto partDb = [&](int ch, int p, double t) {
        double db = 0;
        const auto& f = fader[ch];
        if (auto it = std::upper_bound(f.begin(), f.end(), std::make_pair(t + 1e-6, 1e9)); it != f.begin()) db = std::prev(it)->second;
        const auto& l = dirLevel[ch];
        if (l.empty() || dir.rideLined[ch] || !(dir.lined[ch] || (dir.acts && holds(p)))) return db;
        auto it = std::upper_bound(l.begin(), l.end(), t, [](double x, const std::pair<double, float>& y) { return x < y.first; });
        double lv = it == l.begin() ? l.front().second : std::prev(it)->second;
        if (it != l.begin() && it != l.end()) lv += (it->second - lv) * (t - std::prev(it)->first) / std::max(1e-9, it->first - std::prev(it)->first);
        return db + 20 * (lv - 0.5);
      };
      std::vector<BandSound> sounds;
      struct Held { double t; int vel, prog; };
      std::map<int, Held> held;
      int prog[16] = {};
      const auto close = [&](int id, const Held& h, double off) {
        const double b0 = beatAt(h.t), b1 = std::max(b0 + 0.5, beatAt(off)), own = 33.3 * std::log10(h.vel / 127.0);
        for (double b = b0; b < b1 - 1e-9;) {  // (a beat at a time: a held note swells, a struck one dies away, 10 dB a second)
          const double z = std::min(b1, std::floor(b + 1e-9) + 1), t = h.t + (0.5 * (b + z) - b0) * lenAt(h.t);
          const double db = own + partDb(id / 128, h.prog, t) - (holds(h.prog) ? 0 : 10 * (t - h.t));
          if (db < -80) break;
          sounds.push_back({b, z, db});
          b = z;
        }
      };
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
        if (kind == 0xc0) prog[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
        if (auto h = held.find(id); h != held.end()) { close(id, h->second, e.t); held.erase(h); }
        if (kind == 0x90 && e.b > 0 && !e.skip && !isBassPart(ch, prog[ch])) held[id] = {e.t, e.b, prog[ch]};
      }
      for (const auto& [id, h] : held) close(id, h, h.t);
      // The tune's form (findForm): from the bass, the director's phrases (1 in all), the crashes (1), the players' entries (0.5).
      std::vector<std::pair<double, int>> bassLow;
      std::vector<std::pair<double, double>> cues, crashes, entries;
      for (const auto& [a, b] : dir.phrases) cues.push_back({barBeat(double(a) / song.div), 1.0 / dir.phrases.size()});
      std::set<int> in;
      std::fill(prog, prog + 16, 0);
      for (const Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) prog[ch] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
        if (ch == 9 && (e.a == 49 || e.a == 57 || e.a == 55 || e.a == 52)) crashes.push_back({beatAt(e.t), 0});
        if (ch != 9 && in.insert(ch).second) entries.push_back({beatAt(e.t), 0});
        if (ch != 9 && isBassPart(ch, prog[ch])) bassLow.push_back({beatAt(e.t), e.a});
      }
      for (const auto& [b, w] : crashes) cues.push_back({b, 1.0 / std::max<size_t>(3, crashes.size())});
      for (const auto& [b, w] : entries) cues.push_back({b, 0.5 / entries.size()});
      grooves.form = findForm(bassLow, cues, bpb);
      bandLoud = bandLevel(sounds, grooves.form);
      if (const char* f = std::getenv("PJ_BAND_DUMP"))  // ("beat, dB against the usual over the last bar, dB the players go")
        if (std::FILE* o = std::fopen(f, "w")) {
          for (size_t q = 0; q < bandLoud.go.size(); ++q) std::fprintf(o, "%zu %.2f %.2f\n", q, bandLoud.level(double(q) - bpb, double(q)), bandLoud.go[q]);
          std::fclose(o);
        }
    }
    std::map<std::pair<uint64_t, int>, double> fillDb;  // (tick, key: dB)
    if (jazzTime || straightTime) {  // (a fill typed at one velocity: planFills. Found as it is typed, shaped after planStraight)
      std::vector<DrumPlanNote> dn;
      std::vector<size_t> at;
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        if (e.status != 0x99 || e.b == 0 || e.skip) continue;
        dn.push_back({e.t, e.a, e.b, true, Kit::kStandard});
        at.push_back(i);
      }
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      std::string said;
      const std::vector<double> v = planFills(dn, tm, grooves.form, bandLoud, &said);
      for (size_t k = 0; k < at.size(); ++k)
        if (v[k] != 0) fillDb[{song.ev[at[k]].tick, song.ev[at[k]].a}] = v[k];
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
    if (straightTime) {  // (the drummer and the bassist outside jazz: planStraight)
      std::vector<StraightNote> sn;
      std::vector<std::pair<size_t, size_t>> at;  // (its note-on, its note-off)
      std::map<int, size_t> open;
      int pg[16] = {};
      bool machine[16];
      for (int ch = 0; ch < 16; ++ch) machine[ch] = machineMade(ch);
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
        if (kind == 0xc0) pg[ch] = e.a;
        const bool bass = ch != 9 && (ch == bassCh ? pg[ch] > 5 : pg[ch] >= 32 && pg[ch] <= 39) && machine[ch];
        if ((!bass && ch != 9) || (kind != 0x90 && kind != 0x80)) continue;
        if (auto o = open.find(id); o != open.end()) {
          sn[o->second].off = e.t;
          at[o->second].second = kind == 0x80 || e.b == 0 ? i : size_t(-1);
          open.erase(o);
        }
        if (kind == 0x80 || e.b == 0 || e.skip) continue;
        open[id] = sn.size();
        sn.push_back({e.t, e.t + 0.1, e.a, e.b, bass});
        at.push_back({i, size_t(-1)});
      }
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      std::string said;
      const std::vector<StraightMove> mv = planStraight(sn, tm, grooves.form, bandLoud, &said);
      std::map<int, size_t> last;  // (a key struck again is let go before it)
      for (size_t k = 0; k < sn.size(); ++k) {
        Event& on = song.ev[at[k].first];
        const int id = (on.status & 15) * 128 + on.a;
        on.t = std::max(0.0, sn[k].t + mv[k].dt);
        on.b = uint8_t(std::clamp(mv[k].velocity, 1, 127));
        if (auto l = last.find(id); l != last.end())
          if (const size_t off = at[l->second].second; off != size_t(-1) && sn[l->second].off <= sn[k].t) song.ev[off].t = std::min(song.ev[off].t, std::max(0.0, on.t - 0.001));
        if (at[k].second != size_t(-1)) song.ev[at[k].second].t = std::max(on.t + 0.005, mv[k].off + mv[k].dt);
        last[id] = k;
      }
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
      // The clap that doubles the snare gathers into it: the last hands land with the stick, the first up to PJ_CLAP_GATHER s before
      // it (0.010; 0: the first on its note, the others after the snare), the more together the louder the band plays.
      static const double kGather = std::clamp(knob("PJ_CLAP_GATHER", 0.010), 0.0, 0.018);
      std::vector<double> snare;
      for (const Event& e : song.ev)
        if (e.status == 0x99 && e.b > 0 && !e.skip && (e.a == 38 || e.a == 40)) snare.push_back(e.t);
      int gathered = 0;
      for (Event& e : song.ev) {
        if (kGather <= 0 || e.status != 0x99 || e.b == 0 || e.skip || e.a != 39) continue;
        const auto s = std::lower_bound(snare.begin(), snare.end(), e.t - 0.035);
        if (s == snare.end() || *s > e.t + 0.035 || *s < kGather) continue;
        const double q = beatAt(e.t);
        e.tight = float(std::clamp(0.7 + 0.06 * bandLoud.level(q - 4, q), 0.4, 1.0));
        e.gather = float(kGather);
        e.t = *s - kGather;
        ++gathered;
      }
      if (gathered > 0) {
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        std::fprintf(stderr, "  (%d claps gather into the snare)\n", gathered);
      }
      grooves.form = SongForm{};  // (the phrases and the level by the beat are the jazz players': nobody else reads them)
      grooves.form.bar = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      bandLoud = BandLevel{};
    }
    for (Event& e : song.ev)
      if (e.status == 0x99 && e.b > 0 && !e.skip)
        if (const auto f = fillDb.find({e.tick, e.a}); f != fillDb.end()) e.b = uint8_t(drumVelocity(e.a, e.b, f->second));
    if (jazzTime && !latinPiece) {  // (the foot the file left out: planFeet; here, before the ride goes to the snare in the quiet phrases)
      int pr9 = 0;
      std::vector<DrumPlanNote> dn;
      for (const Event& e : song.ev) {
        if (e.status == 0xc9) pr9 = e.a;
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && !e.skip) dn.push_back({e.t, e.a, e.b, (e.status & 15) == 9, brushKitWanted() ? Kit::kBrush : kitFor(pr9)});
      }
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      const std::vector<AddedFoot> ft = planFeet(dn, tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0);
      for (const AddedFoot& f : ft) {
        Event e{f.t, 0, uint8_t(0x99), uint8_t(44), uint8_t(f.velocity)};
        e.tick = uint64_t(std::max(0.0, fileBeat(f.beat) * song.div));
        song.ev.push_back(e);
        e.t = f.t + 0.06; e.status = 0x89; e.b = 0;
        song.ev.push_back(e);
      }
      if (!ft.empty()) {
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        std::fprintf(stderr, "  (the hi-hat's foot, none in the file: %d strokes on 2 and 4 under the ride)\n", int(ft.size()));
      }
    }
    if (jazzTime) {  // (the grooves by phrase: the band's level, the bass's notes a bar, the sixteenth runs)
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      const SongForm form = grooves.form;
      struct Acc { double vel = 0; int n = 0, bass = 0; std::set<long> runBeats; double pc[12] = {}; };
      std::vector<Acc> acc;
      std::map<std::pair<int, long>, int> six;
      int pp[16] = {};
      for (const Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pp[ch] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || ch == 9) continue;
        const double b = beatAt(e.t), f = b - std::floor(b);
        const size_t ph = size_t(form.at(b));
        if (acc.size() <= ph) acc.resize(ph + 1);
        if (ch == bassCh || (bassCh < 0 && pp[ch] >= 32 && pp[ch] <= 39)) ++acc[ph].bass;
        acc[ph].vel += e.b;
        ++acc[ph].n;
        if (std::fabs(f - 0.25) < 0.03 || std::fabs(f - 0.75) < 0.03) ++six[{ch, long(std::floor(b))}];
      }
      {
        std::map<int, double> since;  // (channel, key: from which beat it sounds)
        for (const Event& e : song.ev) {
          const int kind = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
          if ((e.status & 15) == 9 || (kind != 0x90 && kind != 0x80)) continue;
          const double b = beatAt(e.t);
          if (auto o = since.find(id); o != since.end()) {
            if (const size_t ph = size_t(form.at(o->second)); ph < acc.size()) acc[ph].pc[e.a % 12] += std::min(b - o->second, 4.0);
            since.erase(o);
          }
          if (kind == 0x90 && e.b > 0) since[id] = b;
        }
      }
      for (auto& [k, c] : six) {
        auto at = [&](long q) { auto it = six.find({k.first, q}); return it == six.end() ? 0 : it->second; };
        if (at(k.second - 1) + c + at(k.second + 1) >= 3) {
          const size_t ph = size_t(form.at(double(k.second)));
          if (ph < acc.size()) acc[ph].runBeats.insert(k.second);
        }
      }
      std::vector<GroovePhrase> gp(acc.size());
      double tunePc[12] = {};
      for (const Acc& a : acc)
        for (int c = 0; c < 12; ++c) tunePc[c] += a.pc[c] / double(acc.size());
      for (size_t i = 0; i < acc.size(); ++i) {
        const double span = form.top(i + 1) - form.top(i);
        {  // (a phrase's mode is heard in its surroundings: half of each neighbour's notes and a phrase's worth of the whole tune's with its own)
          double pc[12];
          for (int c = 0; c < 12; ++c) pc[c] = acc[i].pc[c] + tunePc[c] + 0.5 * ((i > 0 ? acc[i - 1].pc[c] : 0.0) + (i + 1 < acc.size() ? acc[i + 1].pc[c] : 0.0));
          gp[i].bright = brightness(pc);
        }
        for (const Song::Tempo& x : song.tempo)
          if (x.beat <= form.top(i) + 4 * bpb) gp[i].bpm = 60 / x.len;
        if (acc[i].n > 0) gp[i].level = bandLoud.level(form.top(i), form.top(i + 1));
        gp[i].bassPerBar = acc[i].bass / (span / bpb);
        gp[i].runShare = acc[i].runBeats.size() / span;
      }
      grooves = planGrooves(gp, form, &groovesSaid);
      // The ride's pattern on the snare (the owner 2026-12-12, after a pasted guide: "Right Hand (The Ride Cymbal Pattern): Your right
      // hand plays the classic swing ride rhythm (1, 2-and, 3, 4-and) on the right side of the head ... tapping lightly on the beats
      // and sweeping the 'and' of 2 and 4", over the left hand's sweep, "build the right hand playing the ride pattern on the snare").
      // With the brushed snare (the Brush kit, the Jazz kit), from 90 a minute up (slower: the ballad's own right hand), in the 8 bars whose
      // band plays at most as loud as the piece's middle phrase (the heads, the quiet solos; the louder ones keep the ride): the
      // ride's strokes (51, 59) go to the snare, a tap (38) on the beats, x PJ_SNARE_RIDEON_VEL (0.55) of their velocity, a lighter one
      // (x 0.8 of that) on the skip, drawn on as each brush tap is. The left hand's sweep goes on under them (no ride to trade with).
      // PJ_SNARE_RIDEON 0: the ride as written.
      if (knob("PJ_SNARE_RIDEON", 1) > 0 && !gp.empty()) {
        std::vector<double> lv;
        for (const GroovePhrase& g : gp)
          if (g.level > -99) lv.push_back(g.level);
        std::sort(lv.begin(), lv.end());
        const double mid = lv.empty() ? 0 : lv[lv.size() / 2];
        const double kVel = knob("PJ_SNARE_RIDEON_VEL", 0.55);
        std::vector<char> on(gp.size(), 0);
        for (size_t i = 0; i < gp.size(); ++i) {
          double len = 0.5;
          for (const Song::Tempo& x : song.tempo)
            if (x.beat <= form.top(i) + 4 * bpb) len = x.len;
          on[i] = gp[i].level > -99 && gp[i].level <= mid && 60 / len >= 90;
        }
        int prog9 = 0, moved = 0;
        std::map<int, int> open;  // (a ride key's held note: its count moved)
        std::string said;
        for (size_t i = 0; i < gp.size(); ++i) said += on[i] ? 's' : '-';
        for (Event& e : song.ev) {
          if ((e.status & 15) != 9) continue;
          const int kind = e.status & 0xf0;
          if (kind == 0xc0) { prog9 = e.a; continue; }
          if (e.a != 51 && e.a != 59) continue;
          if (kind == 0x90 && e.b > 0) {
            const double b = beatAt(e.t), f = b - std::floor(b);
            const size_t ph = size_t(form.at(b + 0.1));
            if (ph >= on.size() || !on[ph] || (kitOf(prog9) != Kit::kBrush && kitOf(prog9) != Kit::kJazz)) continue;
            const bool skip = f > 0.4 && f < 0.9;
            e.b = uint8_t(std::clamp<int>(int(std::lround(e.b * kVel * (skip ? 0.8 : 1.0))), 1, 127));
            ++open[e.a];
            e.a = 38;
            ++moved;
          } else if ((kind == 0x80 || kind == 0x90) && open[e.a] > 0) {
            --open[e.a];
            e.a = 38;
          }
        }
        if (moved > 0) std::fprintf(stderr, "  (the ride's pattern on the snare, the right brush: %d strokes, by the phrase (s the snare, - the ride): %s)\n", moved, said.c_str());
      }
      // (the brushes' swirl: how long a turn is, by the phrase)
      {
        std::vector<std::set<long>> on(gp.size());
        std::vector<int> bassN(gp.size(), 0), bassHalf(gp.size(), 0);
        std::fill(pp, pp + 16, 0);
        for (const Event& e : song.ev) {
          const int ch = e.status & 15;
          if ((e.status & 0xf0) == 0xc0) pp[ch] = e.a;
          if ((e.status & 0xf0) != 0x90 || e.b == 0 || ch == 9) continue;
          const double b = beatAt(e.t);
          const size_t ph = size_t(form.at(b + 0.1));
          if (ph >= gp.size()) continue;
          on[ph].insert(std::lround(b * 12));
          if (ch == bassCh || (bassCh < 0 && pp[ch] >= 32 && pp[ch] <= 39)) {
            ++bassN[ph];
            const double h = std::fmod(b + 0.15, 2.0);
            bassHalf[ph] += h < 0.3;
          }
        }
        std::vector<std::pair<double, double>>& out = SongClock::get().swirlTurns;
        double before = 0;
        std::string said;
        for (size_t i = 0; i < gp.size(); ++i) {
          SwirlPhrase p;
          const double b0 = form.top(i);
          double len = 0.5;
          for (const Song::Tempo& x : song.tempo)
            if (x.beat <= b0 + 4 * bpb) len = x.len;
          p.bpm = 60 / len;
          p.onsets = on[i].size() / (form.top(i + 1) - b0);
          p.beatsPerBar = bpb;
          p.twoFeel = bpb == 4 && gp[i].bassPerBar >= 1.4 && gp[i].bassPerBar <= 2.5 && bassHalf[i] >= 0.7 * bassN[i];
          const double turn = swirlTurn(p, before);
          if (turn != before) out.push_back({b0, turn});
          before = turn;
          said += turn == 0.5 ? 'e' : turn == 1 ? 'q' : turn == 2 ? 'h' : 'b';
        }
        if (!said.empty()) std::fprintf(stderr, "  (the brushes' swirl, a turn by the phrase (e a swung eighth, q a quarter note, h a half note, b a bar): %s)\n", said.c_str());
      }
    }
    // A skip written in triplets (a note at 2/3 of the beat, none at 1/3 or 1/2) is the same swung eighth as one
    // written at the half: it goes to the tempo's ratio too, and so does a file written wholly so, on the grid; a full
    // triplet stays as written. PJ_SWING_WRITTEN 0: every triplet beat at its written 2 : 1.
    static const bool kWritten = knob("PJ_SWING_WRITTEN", 1) > 0;
    const bool tripled = kWritten && drumsGridded && third >= 16 && third >= 3 * half && grid >= 0.7 * ons;
    if (jazz && (straight || tripled) && !isLatin && knob("PJ_SWING", 1.0) > 0) {
      // Where the band plays straight inside the swing (the owner, 2026-11-28: a classic device for
      // 2, 4 or 8 bars; Hihat.md 3.3), per beat, with a beat's ramp into it (back to the swing on
      // the beat itself):
      //   - a part's runs, found from their spacing (the owner: "could the system self decide about
      //     quintolas and similar?"): three or more of its notes in a row evenly spaced (each gap
      //     within 15 % of their mean) and quicker than a triplet's quaver (a mean gap 0.3 beats or
      //     less: sixteenths, quintolas, sextuplets, septuplets): their beats even, as played, and
      //     each beat's first note of the run a little accented (x 1.08, the rest x 0.97: the
      //     classical grouping, against the band's own 2 and 4);
      //   - an ensemble break (two bars or more without drums and bass, the others playing): all
      //     straight, the unison lines locked together;
      //   - the drummer's float: the two bars before a chorus's top, the drums and bass straight, in
      //     about one chorus of three (PJ_SWING_FLOAT), never in the first 64 bars or the last 8, nor
      //     where no chorus comes round.
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      std::map<long, int> rhythmBar, otherBar;
      std::map<int, std::vector<std::pair<double, size_t>>> lines;  // (a part's onsets: beat, event)
      double lastBeat = 0;
      std::set<std::pair<int, long>> tripletBeat, halfBeat, fullTriplet, offBeat;
      std::set<long> marked;  // (beats whose skip the drummer marks: a crash, a strong bass drum or snare)
      {
        int pp[16] = {};
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          const int ch = e.status & 15;
          if ((e.status & 0xf0) == 0xc0) pp[ch] = e.a;
          if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
          const double b = beatAt(e.t);
          lastBeat = std::max(lastBeat, b);
          const long bar = long(std::floor(b / bpb));
          const double f = b - std::floor(b);
          if (std::fabs(f - 1 / 3.0) < 0.02 || std::fabs(f - 2 / 3.0) < 0.02) tripletBeat.insert({ch, long(std::floor(b))});
          if (std::fabs(f - 1 / 3.0) < 0.02) fullTriplet.insert({ch, long(std::floor(b))});
          if (std::fabs(f - 0.5) < 0.02) halfBeat.insert({ch, long(std::floor(b))});
          if (std::fabs(f - 0.5) < 0.02 || std::fabs(f - 2 / 3.0) < 0.02) {
            if (ch != 9) offBeat.insert({ch, long(std::floor(b))});
            else if (e.a == 49 || e.a == 57 || (e.b >= 96 && (e.a == 35 || e.a == 36 || e.a == 38 || e.a == 40))) marked.insert(long(std::floor(b)));
          }
          const bool rh = ch == 9 || ch == bassCh || (pp[ch] >= 32 && pp[ch] <= 39);
          ++(rh ? rhythmBar : otherBar)[bar];
          if (!rh) {
            auto& l = lines[ch];
            if (l.empty() || b - l.back().first > 0.04) l.push_back({b, i});  // (a chord's notes: one onset)
          }
        }
      }
      // A hit off the beat, two other parts or more with the drummer's mark: struck as one, at the drummer's ratio
      // (each at its own, the horns were 52 ms before the drums at 100 a minute). PJ_SWING_HITS 0: each at its own.
      static const bool kHits = knob("PJ_SWING_HITS", 1) > 0;
      std::map<long, int> struckBy;
      for (const auto& [ch, q] : offBeat) struckBy[q] += kHits && marked.count(q);
      std::set<long> allStraight, rhythmStraight;  // (beats)
      std::set<std::pair<int, long>> partStraight;
      std::set<size_t> runHeads, runRest;
      for (auto& [ch, l] : lines) {
        for (size_t a = 0; a + 2 < l.size();) {
          // the longest even run from a: each gap within 15 % of the running mean
          size_t z = a + 1;
          double sum = l[a + 1].first - l[a].first;
          while (z + 1 < l.size()) {
            const double g = l[z + 1].first - l[z].first, m = sum / (z - a);
            if (std::fabs(g - m) > 0.15 * m) break;
            sum += g;
            ++z;
          }
          const double mean = sum / (z - a);
          bool even = z - a >= 2 && mean <= 0.3 && mean >= 0.05;
          for (size_t k = a + 1; even && k <= z; ++k)
            even = std::fabs((l[k].first - l[k - 1].first) - mean) <= 0.15 * mean;
          if (!even) { ++a; continue; }
          long lastHead = -1;
          for (size_t k = a; k <= z; ++k) {
            const long q = long(std::floor(l[k].first + 0.5 * mean));  // (a note just before the beat: of the beat)
            partStraight.insert({ch, long(std::floor(l[k].first))});
            if (q != lastHead) { runHeads.insert(l[k].second); lastHead = q; }
            else runRest.insert(l[k].second);
          }
          a = z;
        }
      }
      for (size_t i : runHeads) song.ev[i].b = uint8_t(std::clamp(int(std::lround(song.ev[i].b * 1.08)), 1, 127));
      for (size_t i : runRest) song.ev[i].b = uint8_t(std::clamp(int(std::lround(song.ev[i].b * 0.97)), 1, 127));
      const long lastBar = long(std::floor(lastBeat / bpb));
      int breaks = 0, floats = 0;
      std::vector<long> breaths;  // (the downbeats the band comes back in on: bars)
      for (long bar = 0; bar <= lastBar;) {
        long e = bar;
        while (e <= lastBar && !rhythmBar.count(e) && otherBar.count(e)) ++e;
        if (e - bar >= 2) {
          for (long q = long(std::ceil(bar * bpb)); q < long(std::ceil(e * bpb)); ++q) allStraight.insert(q);
          ++breaks;
          if (e <= lastBar) breaths.push_back(e);
        }
        bar = std::max(e, bar + 1);
      }
      {
        static const double kFloat = knob("PJ_SWING_FLOAT", 0.33);
        Rng rf(0xf10a7);
        const SongForm& f = grooves.form;
        const int round = f.chorus == 12 ? 36 : 32;  // (whole choruses)
        static const bool kForm = knob("PJ_FORM", 1) > 0;
        for (long top = kForm ? f.first + (63 + round) / round * round : 64; (f.chorus || !kForm) && top <= lastBar - 8; top += round)
          if (rf.unit() < kFloat && rhythmBar.count(top - 2) && rhythmBar.count(top - 1)) {
            for (long q = long(std::ceil((top - 2) * bpb)); q < long(std::ceil(top * bpb)); ++q) rhythmStraight.insert(q);
            ++floats;
            breaths.push_back(top);
          }
      }
      // The dynamics in the swing (the owner, 2026-11-28): louder wider, softer straighter. The
      // band's level over the bar before (bandLoud) against the piece's median; a sudden drop
      // flattens at once. The horns' lay-back with it (none when soft).
      // The director's course of the swing through the piece (swingCourse: dx/dt = (T - x) / tau,
      // src/rideplan.h). The target T by the beat: the phrase's groove x the dynamics, 0 in a break
      // and in the last two beats into the final note (the band lands together, unswung); the
      // rhythm section's also 0 in its float. The dynamics (the owner's model): the band's level
      // against the piece's own mezzo forte (its median), d = dB over it / 8 in -1 .. 1, the
      // swing x (1 + 0.25 d) (PJ_SWING_DYN: the 0.25).
      // The tempo it swings to is anticipated (the owner's model): the tempo 0.35 s ahead
      // (PJ_SWING_ANTICIPATE), so an accelerando straightens and a ritardando widens before they
      // arrive; the equation's tau is the lag of the hands.
      static const double kDyn = knob("PJ_SWING_DYN", 0.25), kAhead = knob("PJ_SWING_ANTICIPATE", 0.35);
      const long beats = long(std::ceil(lastBeat)) + 2;
      for (long q = std::max(0L, long(std::floor(lastBeat)) - 2); q < long(std::floor(lastBeat)); ++q) allStraight.insert(q);
      auto timeAtBeat = [&](double q) {
        if (song.tempo.empty()) return q * 0.5;
        const Song::Tempo* x = &song.tempo.front();
        for (const Song::Tempo& y : song.tempo)
          if (y.beat <= q) x = &y;
        return x->t + (q - x->beat) * x->len;
      };
      std::vector<double> dynAt(beats, 1.0), bpmAt(beats), tAll(beats), tRh(beats);
      double bpmLo = 1e9, bpmHi = 0;
      for (long q = 0; q < beats; ++q) {
        bpmAt[q] = 60 / lenAt(timeAtBeat(double(q)) + kAhead);
        bpmLo = std::min(bpmLo, bpmAt[q]); bpmHi = std::max(bpmHi, bpmAt[q]);
        const size_t gq = size_t(grooves.form.at(double(q)));
        const double gs = gq < grooves.size() ? grooves[gq].swing : 1.0;
        const double lv = bandLoud.level(q - bpb, double(q));
        dynAt[q] = lv > -99 ? 1 + kDyn * std::clamp(lv / 8, -1.0, 1.0) : 1.0;
        const Feel feel = grooves.feelAt(double(q));
        tAll[q] = allStraight.count(q) ? 0.0 : gs * dynAt[q] * (1 - 0.15 * feel.sorrow + 0.06 * feel.joy);
        tRh[q] = rhythmStraight.count(q) ? 0.0 : tAll[q];
      }
      for (long q = 0; q + 1 < beats; ++q) {  // (into a straight passage over the beat before: half way)
        if (allStraight.count(q + 1) && !allStraight.count(q)) tAll[q] *= 0.5;
        if (rhythmStraight.count(q + 1) && !rhythmStraight.count(q)) tRh[q] = std::min(tRh[q], 0.5 * tAll[q]);
      }
      std::vector<double> beatSec(beats);
      for (long q = 0; q < beats; ++q) beatSec[q] = timeAtBeat(q + 1.0) - timeAtBeat(double(q));
      const std::vector<double> xAll = swingCourse(tAll, beatSec), xRh = swingCourse(tRh, beatSec);
      swingDepth = xRh;
      double xlo = 9, xhi = 0;
      int pg[16] = {};
      double rd = 0, rp = 0, n = 0, np = 0;
      // (A jazz guitar's comping, two notes or more struck together, goes with the ride's skip: Pocket.md 1.9.)
      std::set<std::pair<int, uint64_t>> compTick;
      std::map<int, bool> compOpen;
      {
        std::map<std::pair<int, uint64_t>, int> struck;
        int pp[16] = {};
        for (const Event& e : song.ev) {
          const int ch = e.status & 15;
          if ((e.status & 0xf0) == 0xc0) pp[ch] = e.a;
          if ((e.status & 0xf0) == 0x90 && e.b > 0 && ch != 9 && pp[ch] == 26) ++struck[{ch, e.tick}];
        }
        static const double kTime = knob("PJ_JAZZ_TIME", 1);
        if (kTime > 0)
          for (auto& [k, c] : struck)
            if (c >= 2) compTick.insert(k);
      }
      for (Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
        const double len = lenAt(e.t), b = beatAt(e.t), f = b - std::floor(b);
        const long q = std::clamp(long(std::floor(b)), 0L, beats - 1);  // (all by the beat: a note and its end within it alike)
        const double r = drummerSwing(bpmAt[q]);
        const bool rhythm = ch == 9 || ch == bassCh || (pg[ch] >= 32 && pg[ch] <= 39);
        const bool note = (e.status & 0xe0) == 0x80;  // (a note-on or a note-off: their key)
        const bool strikes = (e.status & 0xf0) == 0x90 && e.b > 0;
        bool comps = false;
        if (note && pg[ch] == 26 && !rhythm) {
          bool& o = compOpen[ch * 128 + e.a];
          if (strikes) o = compTick.count({ch, e.tick}) > 0;
          comps = o;
        }
        const auto by = struckBy.find(q);
        const bool hit = by != struckBy.end() && by->second >= 2 && offBeat.count({ch, q});
        const double rr = rhythm || comps || hit ? r : instrumentSwing(bpmAt[q], pg[ch], note ? e.a : 60);
        // (a part's own sixteenth runs: even, with a beat's ramp into them)
        auto run = [&](long k) { return !rhythm && partStraight.count({ch, k}) ? 1.0 : 0.0; };
        // (a beat the part writes in triplets, with nothing at the half, is already swung: left whole,
        // so a note never ends before it begins)
        const bool thirds = tripletBeat.count({ch, q}) && !halfBeat.count({ch, q});
        const bool skip = kWritten && !fullTriplet.count({ch, q}) && (thirds || (tripled && !halfBeat.count({ch, q})));
        const double at = skip ? 2.0 / 3 : 0.5;
        const double mix = thirds && !skip ? 1.0 : std::max(run(q), 0.5 * run(q + 1));
        const double x = (rhythm || hit ? xRh : xAll)[q], dyn = dynAt[q];
        xlo = std::min(xlo, x); xhi = std::max(xhi, x);
        if (strikes && pg[ch] == 26 && !rhythm && mix == 0)
          jazzLag[{ch, e.tick}] = (swingWarp(f, 1 + (r - 1) * xRh[q], at) - swingWarp(f, 1 + (rr - 1) * x, at)) * len;
        if (!thirds || skip) e.t += (swingWarp(f, 1 + (rr - 1) * x * (1 - mix), at) - f) * len;
        // The horns lay back behind the rhythm section (their swing is in the phrasing, not the gap);
        // soft, they sit on the beat; loud, up to twice as far back.
        static const double kLayback = knob("PJ_SWING_LAYBACK_MS", 8) * 1e-3;
        if (e.status < 0xf0 && !rhythm && !hit && pg[ch] >= 56 && pg[ch] <= 79) e.t += kLayback * std::clamp((dyn - 0.75) / 0.25, 0.0, 2.0);
        if (note && (e.status & 0xf0) == 0x90 && e.b > 0) {  // (as played: the tempo's ratio through the course)
          const double played = 1 + (rr - 1) * x * (1 - mix);
          if (rhythm) { rd += played; ++n; }
          else { rp += played; ++np; }
        }
      }
      // The breath (Luftpause; the owner, 2026-11-28): the downbeat the band comes back in on after
      // a break or the drummer's float lands late, the whole band together: from it the time is
      // moved by d = min(140 ms, 0.18 beat) x PJ_SWING_BREATH, the shift dying away over the next
      // beats (tau 0.75 beat: the band catches up to the pulse). The notes before keep their times
      // (an end on the downbeat too: the breath is a silence).
      static const double kBreath = knob("PJ_SWING_BREATH", 1.0);
      double breathMs = 0;
      if (kBreath > 0)
        for (long bar : breaths) {
          const double tA = timeAtBeat(bar * bpb), beat = lenAt(tA);
          const double d = std::min(0.14, 0.18 * beat) * kBreath, tau = 0.75 * beat;
          breathMs = std::max(breathMs, d * 1e3);
          std::set<std::pair<int, int>> late;  // (the notes begun on the late downbeat: their ends go with them)
          for (Event& e : song.ev) {
            const bool off = (e.status & 0xf0) == 0x80 || ((e.status & 0xf0) == 0x90 && e.b == 0);
            const std::pair<int, int> key{e.status & 15, e.a};
            if (e.t < tA - 0.02 || (off && e.t < tA + 0.02 && !late.count(key))) continue;
            if ((e.status & 0xf0) == 0x90 && e.b > 0) late.insert(key);
            e.t += d * std::exp(-std::max(0.0, e.t - tA) / tau);
          }
        }
      // (a check: the notes the moves turned around, an end before its start)
      int turned = 0;
      {
        std::map<std::pair<int, int>, std::vector<double>> open;
        for (const Event& e : song.ev) {
          const std::pair<int, int> key{e.status & 15, e.a};
          const bool on = (e.status & 0xf0) == 0x90 && e.b > 0, off = (e.status & 0xf0) == 0x80 || ((e.status & 0xf0) == 0x90 && e.b == 0);
          auto& v = open[key];
          if (on) v.push_back(e.t);
          else if (off && !v.empty()) { turned += e.t < v.front() - 1e-9; v.erase(v.begin()); }
        }
      }
      if (turned) std::fprintf(stderr, "  (the swing: %d notes end before they begin!)\n", turned);
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::fprintf(stderr, "  (swung: the file's eighths written %s (%d at the half beat, %d at two thirds); as played, on average: the drums and bass at %.2f : 1, the others' notes at %.2f (the keyboards by hand, the horns straightest and laid back))\n",
                   tripled ? "in triplets" : "straight", half, third, rd / std::max(1.0, n), rp / std::max(1.0, np));
      std::fprintf(stderr, "  (played straight inside the swing: %zu beats of a part's even runs (sixteenths, quintolas, septuplets ..; their heads accented), %d ensemble breaks, the drummer's float before %d chorus tops; a breath of %.0f ms before the band comes back in, %zu times)\n",
                   partStraight.size(), breaks, floats, breathMs, breaths.size());
      std::fprintf(stderr, "  (the director's swing course (dx/dt = (T - x) / tau, 60 ms flattening, 300 ms deepening: the groove, the dynamics, the straight passages, the last beats unswung): its depth %.2f .. %.2f; the tempo anticipated %.2f s, %.0f .. %.0f bpm)\n",
                   xlo, xhi, kAhead, bpmLo, bpmHi);
    } else if (jazz && straight && isLatin) {
      std::fprintf(stderr, "  (not swung: straight eighths in a Latin piece)\n");
    }
  }
  // A pianist's decorative scale run (the owner, 2026-11-29: "exponentially slowed down about 45 %, compressed early
  // and then slowed down, especially if going up the scale"): notes in one direction by steps
  // (three semitones at most), even (within a quarter) and quick (a 32nd of a whole note, 0.15 of a beat, or
  // quicker), at most three beats of them. Its gaps grow exponentially, the last 1 / (1 - 0.45) = 1.82 of the first going
  // up (PJ_RUN_SLOW 0.45), half of the slowing going down (PJ_RUN_DOWN 0.5); its start, and the note it
  // arrives on, keep their times. That is the least; the more the place means, the stronger, the exponent up to 1.75 times
  // (PJ_RUN_MORE 0.75; the last gap 2.9 times the first, 3.0 in a true extreme: "as far as we want to go, or 5 % more in a true
  // extreme", the owner; the first never under 18 ms): by the level
  // there over the piece's (0.4), the rise into it (0.2), its goal the highest for four bars round (0.35), held a beat or
  // followed by air (0.2), on a bar's first beat (0.1), a slow piece (0.15 under 80 a minute). Decorative: a channel with a third or more of its notes in such runs is a texture, left as it is, and
  // a Baroque piece's are its figures.
  // (The owner on an earlier rule, which had bent a slow arpeggio in the middle of a human's line: "stuttered", the
  // unbent "much better".) So: six notes or more; 85 ms a note or quicker; steps, at most a quarter of them three semitones; an
  // arrival: the line's next note after its last comes no sooner than the last gap, and 1.5 of the run's usual at least;
  // and a part on the grid (PJ_RUN_PLAYED 1: one played in too: its player has shaped it).
  if (static const double kSlow = std::clamp(knob("PJ_RUN_SLOW", 0.45), 0.0, 0.9); kSlow > 0 && !(dir.acts && dir.style == Direction::kBaroque)) {
    static const double kDownX = knob("PJ_RUN_DOWN", 0.5);
    static const double kMore = std::max(0.0, knob("PJ_RUN_MORE", 0.75));
    struct On { double t; int key; size_t i; };
    std::map<int, std::vector<On>> line;
    std::map<int, int> total, gridded;
    static const bool kPlayed = knob("PJ_RUN_PLAYED", 0) > 0;
    int pg[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip || pg[ch] > 5) continue;
      line[ch].push_back({e.t, e.a, i});
      ++total[ch];
      const long dv = std::max(24, int(song.div)), tk = long(e.tick) % dv;
      gridded[ch] += (tk * 16) % dv == 0 || (tk * 24) % dv == 0;  // (to 64ths: they are its notes)
    }
    auto lenAtT = [&](double t) {
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= t || &x == &song.tempo.front()) len = x.len;
      return len;
    };
    int runs = 0, up = 0, moved = 0;
    double xLo = 9, xHi = 0;
    std::map<char, int> arcs;
    std::vector<std::pair<double, int>> loud;  // (the pitched notes: time, velocity)
    std::vector<int> vels;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0 && !e.skip && (e.status & 15) != 9) { loud.push_back({e.t, e.b}); vels.push_back(e.b); }
    std::sort(loud.begin(), loud.end());
    std::nth_element(vels.begin(), vels.begin() + vels.size() / 2, vels.end());
    const double velMed = vels.empty() ? 64 : vels[vels.size() / 2];
    auto levelIn = [&](double a, double z) {  // (-1: too few notes)
      double s = 0;
      int c = 0;
      for (auto it = std::lower_bound(loud.begin(), loud.end(), std::make_pair(a, 0)); it != loud.end() && it->first < z; ++it) { s += it->second; ++c; }
      return c >= 3 ? s / c : -1.0;
    };
    const double runBpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto beatAtT = [&](double t) {
      double b = t / 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= t || &x == &song.tempo.front()) b = x.beat + (t - x.t) / x.len;
      return b;
    };
    for (auto& [ch, l] : line) {
      if (!kPlayed && gridded[ch] < 0.9 * total[ch]) continue;
      struct Run { std::vector<size_t> at; bool up; };
      std::vector<Run> found;
      std::vector<char> used(l.size(), 0);
      int inRuns = 0;
      for (size_t a = 0; a < l.size(); ++a) {
        if (used[a]) continue;
        for (int dirn : {1, -1}) {
          std::vector<size_t> r{a};
          double mean = 0;
          for (size_t k = a + 1; k < l.size(); ++k) {  // (the other hand's notes passed over)
            const On &p = l[r.back()], &x = l[k];
            const double g = x.t - p.t, len = lenAtT(p.t);
            if (g > std::min(0.15 * len, 0.085) || (mean > 0 && g > 1.25 * mean)) break;
            const int d = (x.key - p.key) * dirn;
            if (used[k] || d < 1 || d > 3 || g < 0.008 || (mean > 0 && g < 0.75 * mean)) continue;
            mean = (mean * (r.size() - 1) + g) / r.size();
            r.push_back(k);
          }
          int thirds = 0;
          for (size_t k = 1; k < r.size(); ++k) thirds += std::abs(l[r[k]].key - l[r[k - 1]].key) == 3;
          if (r.size() >= 6 && 4 * thirds <= int(r.size()) && l[r.back()].t - l[a].t <= 3 * lenAtT(l[a].t)) {
            for (size_t k : r) used[k] = 1;
            inRuns += int(r.size());
            found.push_back({r, dirn > 0});
            break;
          }
        }
      }
      if (inRuns * 3 >= total[ch]) continue;
      // (the hands together, or a glissando read as two: runs overlapping by half bend as one)
      std::sort(found.begin(), found.end(), [&](const Run& a, const Run& b) { return l[a.at[0]].t < l[b.at[0]].t; });
      for (size_t a = 0; a < found.size(); ++a)
        for (size_t b = a + 1; b < found.size();) {
          const double a0 = l[found[a].at.front()].t, a1 = l[found[a].at.back()].t, b0 = l[found[b].at.front()].t, b1 = l[found[b].at.back()].t;
          const double both = std::min(a1, b1) - std::max(a0, b0);
          if (found[a].up == found[b].up && both > 0.5 * std::min(a1 - a0, b1 - b0)) {
            found[a].at.insert(found[a].at.end(), found[b].at.begin(), found[b].at.end());
            std::sort(found[a].at.begin(), found[a].at.end(), [&](size_t x, size_t y) { return l[x].t < l[y].t; });
            found.erase(found.begin() + b);
          } else {
            ++b;
          }
        }
      // (the owner: "when there are many ... they should be less exponentially accelerated, and if they are repeated, there
      // should be a progression ..., first the least acceleration, and the last one the most") Many: the exponent x 1 / (1 + 0.08 a run
      // over three in the part), 0.5 at the least. Repeated: runs of one direction and about one length (three in
      // ten) within four bars of each other: from 0.35 of its own for the first up to all of it for the last.
      // PJ_RUN_MANY, PJ_RUN_FIRST.
      static const double kMany = knob("PJ_RUN_MANY", 0.08), kFirst = knob("PJ_RUN_FIRST", 0.35);
      std::sort(found.begin(), found.end(), [&](const Run& a, const Run& b) { return l[a.at[0]].t < l[b.at[0]].t; });
      std::vector<double> share(found.size(), 1.0);
      const double many = std::max(0.5, 1 / (1 + kMany * std::max(0.0, double(found.size()) - 3)));
      for (size_t a = 0; a < found.size();) {
        size_t z = a;
        auto alike = [&](const Run& x, const Run& y) {
          const double p = double(x.at.size()), q = double(y.at.size());
          return x.up == y.up && std::fabs(p - q) <= 0.3 * std::max(p, q) && l[y.at[0]].t - l[x.at.back()].t < 4 * runBpb * lenAtT(l[x.at[0]].t);
        };
        while (z + 1 < found.size() && alike(found[z], found[z + 1])) ++z;
        for (size_t k = a; k <= z; ++k) share[k] = many * (z > a ? kFirst + (1 - kFirst) * double(k - a) / double(z - a) : 1.0);
        a = z + 1;
      }
      for (size_t ri = 0; ri < found.size(); ++ri) {
        const Run& r = found[ri];
        size_t n = 0;  // (gaps: notes struck together one)
        for (size_t k = 1; k < r.at.size(); ++k) n += l[r.at[k]].t - l[r.at[k - 1]].t > 0.008;
        n = std::max<size_t>(n, 2);
        const double t0 = l[r.at.front()].t, t1 = l[r.at.back()].t, slow = kSlow * (r.up ? 1.0 : kDownX);
        // (how much the place means: 0 .. 1)
        const double len = lenAtT(t1);
        double e = 0;
        if (const double lv = levelIn(t0 - 2 * len, t1 + 2 * len); lv >= 0) e += 0.4 * std::clamp((lv - velMed) / 14, -0.5, 1.0);
        if (const double b0 = levelIn(t0 - 8 * len, t0 - 4 * len), b1 = levelIn(t0 - 2 * len, t1 + len); b0 >= 0 && b1 >= 0) e += 0.2 * std::clamp((b1 - b0) / 10, -0.5, 1.0);
        const int goal = std::max(l[r.at.back()].key, l[r.at.front()].key);
        bool top = true;
        double nextOn = 1e9;
        for (const On& x : l) {
          if (std::fabs(x.t - t1) < 2 * runBpb * len && x.key > goal) top = false;
          if (x.t > t1 + 0.02 && x.key >= 55) nextOn = std::min(nextOn, x.t);
        }
        if (top) e += 0.35;
        if (nextOn - t1 < 1.5 * (t1 - t0) / n) continue;  // (the line runs on: no goal here)
        if (nextOn - t1 > 0.9 * len) e += 0.2;
        if (const double b = beatAtT(t1) / runBpb; std::fabs(b - std::round(b)) * runBpb < 0.12) e += 0.1;
        if (60 / len < 80) e += 0.15;
        double x = 1 + kMore * std::clamp(0.2 + e, 0.0, 1.0);  // (an ordinary place: 1.15; the most 1.75)
        if (kMore > 0) x += 0.09 * std::clamp((e - 0.85) / 0.25, 0.0, 1.0);  // (a true extreme: 5 % more)
        x *= share[ri];
        double ratio = std::pow(1 / (1 - slow), x);
        auto qOf = [&](double ra) { return std::pow(ra, 1.0 / std::max<size_t>(1, n - 1)); };
        auto g0Of = [&](double qq) { return (t1 - t0) * (qq <= 1 + 1e-9 ? 1.0 / n : (qq - 1) / (std::pow(qq, double(n)) - 1)); };
        while (ratio > 1.2 && g0Of(qOf(ratio)) < 0.018) ratio *= 0.97;
        // (the last gap no longer than the goal is held: else the line would lurch on)
        while (ratio > 1.001 && g0Of(qOf(ratio)) * ratio > nextOn - t1) ratio = std::max(1.0, 0.97 * ratio);
        const double q = qOf(ratio);
        x = std::log(ratio) / std::max(1e-9, -std::log(1 - slow));
        xLo = std::min(xLo, x);
        xHi = std::max(xHi, x);
        // (the time bent as a whole: t0 + T (R^u - 1) / (R - 1), u the share of the run gone: the gaps
        // of an even one grow by q each)
        const double R = std::pow(q, double(n));
        // Its arc: the slowing by default; another where the director's reading asks for it (readIntent, src/rideplan.h).
        ArcContext ctx;
        ctx.quiet = levelIn(t0, t1 + 0.01) >= 0 && levelIn(t0, t1 + 0.01) <= velMed - 4;
        ctx.ballad = dir.ballad;
        ctx.romantic = dir.acts && dir.style == Direction::kRomantic;
        ctx.beats = (t1 - t0) / len;
        ctx.bpm = 60 / len;
        ctx.held = nextOn - t1 > 0.8 * len;
        ctx.up = r.up;
        if (const double b0 = levelIn(t0 - 8 * len, t0), b1 = levelIn(t1, t1 + 8 * len); b0 >= 0 && b1 >= 0) ctx.rise = std::clamp((b1 - b0) / 10, -1.0, 1.0);
        int runV = 0, landV = 0;
        for (size_t k : r.at) runV = std::max(runV, int(song.ev[l[k].i].b));
        for (const On& y : l)
          if (y.t > t1 - 0.015 && y.t < t1 + 0.015) landV = std::max(landV, int(song.ev[y.i].b));
        if (const double b = beatAtT(t1); std::fabs(b - std::round(b)) < 0.1) ctx.lands = landV >= runV + 8;
        const char kind8 = grooves.kindAt(beatAtT(t0));
        ctx.drive = kind8 == 's' ? 1.0 : kind8 == 'g' ? 0.0 : 0.5;
        static Rng arcRng(0xa4c5);
        const char arc = knob("PJ_RUN_ARCS", 1) > 0 ? arcFor(readIntent(ctx, arcRng)) : 'e';
        ++arcs[arc];
        std::vector<double> acc{0.0};
        if (arc != 'e')
          for (double g : arcGaps(arc, n, std::max(0.4, share[ri]), arcRng)) acc.push_back(acc.back() + g);
        auto warp = [&](double w) {
          const double u = std::clamp((w - t0) / std::max(1e-9, t1 - t0), 0.0, 1.0);
          if (arc != 'e') {
            const size_t k = std::min(n - 1, size_t(u * double(n)));
            return t0 + (t1 - t0) * (acc[k] + (u * double(n) - double(k)) * (acc[k + 1] - acc[k]));
          }
          return R <= 1 + 1e-9 ? w : t0 + (t1 - t0) * (std::pow(R, u) - 1) / (R - 1);
        };
        for (size_t k = 0; k < r.at.size(); ++k) {
          Event& on = song.ev[l[r.at[k]].i];
          for (size_t j = l[r.at[k]].i + 1; j < song.ev.size(); ++j) {  // (its release with it, within the run)
            Event& off = song.ev[j];
            const int kind = off.status & 0xf0;
            if ((off.status & 15) != ch || off.a != on.a || !(kind == 0x80 || (kind == 0x90 && off.b == 0))) continue;
            if (off.t < t1) off.t = warp(off.t);
            break;
          }
          on.t = warp(on.t);
          ++moved;
        }
        ++runs;
        up += r.up;
      }
    }
    if (runs) {
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::fprintf(stderr, "  (the pianist's decorative runs: %d (%d up), %d notes: quick at first, slowing by %.0f %% up, %.0f %% down at the least; by their place %.1f .. %.1f times that exponent; their arcs: %d slowing, %d quickening, %d arched, %d hesitating, %d broadening, %d feathered, %d even)\n",
                   runs, up, moved, 100 * kSlow, 100 * kSlow * kDownX, xLo, xHi, arcs['e'], arcs['q'], arcs['a'], arcs['v'], arcs['b'], arcs['w'] + arcs['r'], arcs['=']);
    }
  }
  // A pianist's tremolos, shaped (planTremolos): a part on the grid, in jazz one played in too (PJ_TREMOLO_PLAYED), not a Baroque piece's.
  if (!(dir.acts && dir.style == Direction::kBaroque) && knob("PJ_TREMOLO", 1) > 0) {
    std::map<int, std::vector<BassPlayed>> line;
    std::map<int, std::vector<std::pair<size_t, size_t>>> where;  // (the note-on, the note-off)
    std::map<int, size_t> open;
    std::map<int, int> total, gridded;
    int pg[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (ch == 9 || e.skip || (kind != 0x90 && kind != 0x80)) continue;
      if (kind == 0x80 || e.b == 0) {
        if (auto o = open.find(ch * 128 + e.a); o != open.end()) { line[ch][o->second].off = e.t; where[ch][o->second].second = i; open.erase(o); }
        continue;
      }
      if (pg[ch] > 5) continue;
      open[ch * 128 + e.a] = line[ch].size();
      line[ch].push_back({e.t, e.t + 0.1, e.a, e.b});
      where[ch].push_back({i, size_t(-1)});
      const long dv = std::max(24, int(song.div)), tk = long(e.tick) % dv;
      ++total[ch];
      gridded[ch] += (tk * 16) % dv == 0 || (tk * 24) % dv == 0;  // (to 64ths: they are its notes)
    }
    const bool kPlayed = knob("PJ_TREMOLO_PLAYED", jazzPiece() || jazzTime ? 1 : 0) > 0;  // (in jazz by default: the owner)
    std::vector<DrumTempo> tm;
    for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
    bool moved = false;
    for (auto& [ch, l] : line) {
      if (!kPlayed && gridded[ch] < 0.9 * total[ch]) continue;
      std::string said;
      for (const Tremolo& x : planTremolos(l, tm, {dir.ballad, dir.acts && dir.style == Direction::kRomantic, &grooves, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0}, &said))
        for (size_t j = 0; j < x.note.size(); ++j) {
          const auto [on, off] = where[ch][x.note[j]];
          song.ev[on].t = x.t[j];
          song.ev[on].b = uint8_t(x.velocity[j]);
          if (off != size_t(-1)) song.ev[off].t = std::max(x.off[j], x.t[j] + 0.005);
          moved = true;
        }
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  if (jazzTime) {
    std::vector<DrumPlanNote> notes;
    std::vector<size_t> mine;
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || e.skip) continue;
      notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
      if (ch == 9 && (e.a == 51 || e.a == 59 || e.a == 53 || e.a == 42 || e.a == 44 || e.a == 46)) mine.push_back(i);
    }
    std::vector<DrumTempo> tm;
    for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
    std::string said;
    auto keepsTime = [&](const Event& e, const int* pg) -> BandStroke {  // (who keeps the time: the ride, the foot, the bass, the bass drum)
      const int ch = e.status & 15;
      if (ch == 9) {
        if (e.a == 51 || e.a == 59 || e.a == 53) return {e.t, 0, 1.0};
        if (e.a == 44) return {e.t, 1, 0.9};
        if (e.a == 35 || e.a == 36) return {e.t + e.ahead, 3, 0.25};
        return {0, -1, 0};
      }
      if (ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39)) return {e.t + e.ahead, 2, 0.5};
      return {0, -1, 0};
    };
    BandBeat band;
    {
      std::vector<BandStroke> st;
      int pg[16] = {};
      for (const Event& e : song.ev) {
        if ((e.status & 0xf0) == 0xc0) pg[e.status & 15] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        if (const BandStroke b = keepsTime(e, pg); b.who >= 0) st.push_back(b);
      }
      band = bandBeat(st, tm);
      bandOff = band;
    }
    const std::vector<RideStroke> rs = planRide(notes, tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, drumsGridded, grooves, &said, bandLoud, &band);
    bool moved = false;
    for (size_t j = 0; j < mine.size() && j < rs.size(); ++j) {
      Event& e = song.ev[mine[j]];
      e.b = uint8_t(std::clamp(rs[j].velocity, 1, 127));
      if (rs[j].drop) e.skip = true;
      if (rs[j].dt != 0) { e.t = std::max(0.0, e.t + rs[j].dt); moved = true; }
    }
    {
      // The drummer's other limbs and the bassist go with the band too: the snare and the toms as the ride (half of it where played
      // in), the bass drum, the crashes and the bass (never over 2.5 dB; a bass with dynamics of its own a third) half as far.
      const double hand = drumsGridded ? 1.0 : 0.5;
      static const double kBass = knob("PJ_BASS_FOLLOW", 0.5);
      std::map<int, std::set<int>> vels;
      int pg[16] = {};
      const auto isBass = [&](int ch) { return ch != 9 && (ch == bassChannel || (bassChannel < 0 && pg[ch] >= 32 && pg[ch] <= 39)); };
      for (const Event& e : song.ev) {
        if ((e.status & 0xf0) == 0xc0) pg[e.status & 15] = e.a;
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && isBass(e.status & 15)) vels[e.status & 15].insert(e.b);
      }
      std::fill(pg, pg + 16, 0);
      double lo = 0, hi = 0;
      for (Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        const double go = bandLoud.follow(drumBeatAt(tm, e.t));
        if (ch == 9) {
          const bool comping = (e.a >= 37 && e.a <= 40) || e.a == 41 || e.a == 43 || e.a == 45 || e.a == 47 || e.a == 48 || e.a == 50;
          const bool under = e.a == 35 || e.a == 36 || e.a == 49 || e.a == 57 || e.a == 52 || e.a == 55;
          if (comping || under) e.b = uint8_t(drumVelocity(e.a, e.b, go * hand * (under ? 0.5 : 1.0) + (e.a == 35 || e.a == 36 ? grooves.feelAt(drumBeatAt(tm, e.t)).menace : 0.0)));
        } else if (isBass(ch)) {
          const double db = std::clamp(kBass * (vels[ch].size() <= 3 ? 1.0 : 0.67) * go, -2.5, 2.5);
          e.b = uint8_t(std::clamp(int(std::lround(e.b * std::pow(10.0, db / 33.3))), 1, 127));
          lo = std::min(lo, db); hi = std::max(hi, db);
        }
      }
      if (hi > lo) std::fprintf(stderr, "  (the bassist goes with the band's level too: %+.1f .. %+.1f dB)\n", lo, hi);
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    if (!groovesSaid.empty()) std::fprintf(stderr, "  (%s)\n", groovesSaid.c_str());
    if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    std::vector<long> holes;  // (the beats the bassist leaves out: the drummer's feathered bass drum there 6 dB softer, a ghost after every other one)
    std::set<std::tuple<int, long, int>> addedDead;  // (channel, tick, key: the dead notes added)
    // Who lies on the grid: nine of ten of a channel's notes on a beat's 8ths or 12ths.
    int gridN[16] = {}, allN[16] = {};
    for (const Event& e : song.ev) {
      if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
      const long d = std::max(24, int(song.div)), k = long(e.tick) % d;
      ++allN[e.status & 15];
      gridN[e.status & 15] += (k * 8) % d == 0 || (k * 12) % d == 0;
    }
    // The bassist's choices: dead notes, notes left out (a plucked double bass's; planBassChoices).
    {
      std::vector<BassPlayed> bn;
      std::vector<size_t> at, offAt;
      std::map<int, size_t> open;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x80 || e.b == 0) {
          if (auto o = open.find(ch * 128 + e.a); o != open.end()) { bn[o->second].off = e.t; offAt[o->second] = i; open.erase(o); }
          continue;
        }
        const Instrument* in = e.skip ? nullptr : forProgram(pg[ch]);
        if (!in || std::strcmp(in->name, "double-bass") != 0 || (bassChannel >= 0 && ch != bassChannel)) continue;
        open[ch * 128 + e.a] = bn.size();
        bn.push_back({e.t, e.t + 0.3, e.a, e.b});
        at.push_back(i);
        offAt.push_back(size_t(-1));
      }
      if (!bn.empty()) {
        const int bch = song.ev[at[0]].status & 15;
        std::string said;
        std::vector<double> rides;
        double bandNotes = 0;
        for (const Event& e : song.ev)
          bandNotes += (e.status & 0xf0) == 0x90 && e.b > 0 && !e.skip && (e.status & 15) != 9 && (e.status & 15) != bch;
        const double playedBeats = (bn.back().t - bn.front().t) / (tm.empty() ? 0.5 : tm.front().len);
        const double activity = bandNotes / std::max(8.0, playedBeats);
        for (const Event& e : song.ev)
          if ((e.status & 0xff) == 0x99 && e.b > 0 && !e.skip && (e.a == 51 || e.a == 59)) rides.push_back(e.t);
        static const bool kHear = knob("PJ_BASS_HOLES", 1) > 0;  // (0: neither player hears the other there)
        std::vector<int> kicks, snares;
        for (const Event& e : song.ev)
          if (e.status == 0x99 && e.b > 0 && !e.skip) {
            if (e.a == 35 || e.a == 36) kicks.push_back(e.b);
            if (e.a == 38 || e.a == 40) snares.push_back(e.b);
          }
        const auto middle = [](std::vector<int>& v) {
          if (v.empty()) return 127;
          std::nth_element(v.begin(), v.begin() + long(v.size() / 2), v.end());
          return v[v.size() / 2];
        };
        const int kick = middle(kicks), snare = middle(snares);
        std::vector<double> strong;
        for (const Event& e : song.ev)
          if (kHear && e.status == 0x99 && e.b > 0 && !e.skip &&
              (((e.a == 35 || e.a == 36) && e.b >= kick + 12) || ((e.a == 38 || e.a == 40) && e.b >= snare + 18) || e.a == 41 || e.a == 43 || e.a == 45 || e.a == 47 || e.a == 48 || e.a == 50))
            strong.push_back(e.t);
        const std::vector<BassChoice> choices = planBassChoices(bn, rides, activity, gridN[bch] >= 0.9 * allN[bch], tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0,
                                                                grooves, swingDepth, strong, &said);
        for (const BassChoice& x : choices)
          if (kHear && x.kind == BassChoice::kOmit) {
            holes.push_back(std::lround(drumBeatAt(tm, bn[x.note].t)));
            for (Event& e : song.ev)
              if (e.status == 0x99 && (e.a == 35 || e.a == 36) && e.b > 0 && !e.skip && std::fabs(e.t - bn[x.note].t) < 0.04) e.b = uint8_t(drumVelocity(e.a, e.b, -6));
          }
        std::sort(holes.begin(), holes.end());
        std::vector<Event> add;
        for (const BassChoice& x : choices) {
          Event& to = song.ev[at[x.note]];
          if (x.kind == BassChoice::kOmit) { to.skip = true; if (offAt[x.note] != size_t(-1)) song.ev[offAt[x.note]].skip = true; continue; }
          if (x.kind == BassChoice::kDead) { to.dead = true; continue; }
          // (the note before is let go for it: the fingers lift and lie on the string)
          if (x.note > 0 && offAt[x.note - 1] != size_t(-1)) {
            double& off = song.ev[offAt[x.note - 1]].t;
            off = std::min(off, x.t - 0.025);
          }
          Event on = to;
          on.t = x.t;
          on.b = uint8_t(x.velocity);
          if (x.note > 0) on.a = uint8_t(bn[x.note - 1].key);  // (on the string just played)
          on.dead = on.addedDead = x.kind == BassChoice::kAdd;
          on.thump = x.kind == BassChoice::kThump;
          on.cue = -1;
          on.tick = to.tick > uint64_t(song.div) / 3 ? to.tick - uint64_t(song.div) / 3 : 0;
          addedDead.insert({on.status & 15, long(on.tick), on.a});
          add.push_back(on);
          on.status = uint8_t(0x80 | (to.status & 15));
          on.b = 0;
          on.dead = on.thump = on.addedDead = false;
          on.t = std::min(x.t + 0.07, to.t - 0.025);
          add.push_back(on);
        }
        song.ev.insert(song.ev.end(), add.begin(), add.end());
        if (!choices.empty()) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
      }
    }
    // The horns' and the voices' weight: the off-beats accented, the downbeats ghosted (planLineWeight).
    if (!latinPiece) {
      std::map<int, std::vector<BassPlayed>> lines;  // (by channel)
      std::map<int, std::vector<size_t>> at;
      std::map<int, size_t> open;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (ch == 9 || e.skip || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x80 || e.b == 0) {
          if (auto o = open.find(ch * 128 + e.a); o != open.end()) { lines[ch][o->second].off = e.t; open.erase(o); }
          continue;
        }
        if (!((pg[ch] >= 56 && pg[ch] <= 79) || (pg[ch] >= 52 && pg[ch] <= 54) || pg[ch] == 85) || ch == bassChannel) continue;
        open[ch * 128 + e.a] = lines[ch].size();
        lines[ch].push_back({e.t, e.t + 0.3, e.a, e.b});
        at[ch].push_back(i);
      }
      int accented = 0, ghosted = 0;
      for (auto& [ch, l] : lines) {
        const std::vector<int> v = planLineWeight(l, tm, swingDepth, &accented, &ghosted);
        for (size_t j = 0; j < v.size(); ++j) song.ev[at[ch][j]].b = uint8_t(v[j]);
      }
      if (accented + ghosted) std::fprintf(stderr, "  (the horns' and voices' eighths: %d off-beats accented, %d downbeats ghosted)\n", accented, ghosted);
    }
    // The comping chords on the third partial cut short (the owner, 2026-11-29; Pocket.md 1.3): a piano's
    // or a guitar's, three notes or more from C3 up struck together there and held into the next beat, over
    // 90 a minute, the pedal up: to a quarter of a beat (0.22 .. 0.30), nine in ten in a shout, three in four
    // in the pocket, four in ten in a grounded phrase. A part on the grid only (PJ_COMP_CUT 1; 2: one played in
    // too; 0: none).
    static const double kCut = knob("PJ_COMP_CUT", 1);
    if (kCut > 0) {
      struct Held { size_t on, off; };
      std::vector<Held> held;
      std::map<int, size_t> open;
      std::vector<std::pair<double, bool>> pedal[16];
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind == 0xb0 && e.a == 64) pedal[ch].push_back({e.t, e.b >= 40});
        if (ch == 9 || e.skip || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x90 && e.b > 0) {
          const bool comps = pg[ch] <= 5 || (pg[ch] >= 24 && pg[ch] <= 28);
          if (comps && e.a >= 48 && (kCut > 1.5 || gridN[ch] >= 0.9 * allN[ch])) open[ch * 128 + e.a] = i;
        } else if (auto o = open.find(ch * 128 + e.a); o != open.end()) {
          held.push_back({o->second, i});
          open.erase(o);
        }
      }
      std::sort(held.begin(), held.end(), [](const Held& a, const Held& b) { return a.on < b.on; });
      Rng rng(0xc0c7);
      int cut = 0, chords = 0;
      bool felt = false;
      for (size_t a = 0; a < held.size();) {
        const Event& f = song.ev[held[a].on];
        std::vector<size_t> chord;
        size_t z = a;
        for (; z < held.size() && song.ev[held[z].on].t - f.t < 0.035; ++z)
          if ((song.ev[held[z].on].status & 15) == (f.status & 15)) chord.push_back(z);
        const int ch = f.status & 15;
        double len = 0.5, b = f.t / 0.5;
        for (const DrumTempo& x : tm)
          if (x.t <= f.t || &x == &tm.front()) { len = x.len; b = x.beat + (f.t - x.t) / x.len; }
        const double fr = b - std::floor(b);
        bool down = false;
        for (auto& [t, d] : pedal[ch])
          if (t <= f.t + 0.3 * len) down = d;
        const Feel feel = grooves.feelAt(b);
        if (chord.size() >= 3) {
          // (what the band feels: the chords softer and held on towards the next in sorrow, firmer in menace)
          const double db = feel.menace - 1.5 * feel.sorrow - 0.7 * feel.tender, next = z < held.size() ? song.ev[held[z].on].t - 0.02 : f.t;
          for (size_t q : chord) {
            Event &on = song.ev[held[q].on], &off = song.ev[held[q].off];
            on.b = uint8_t(std::clamp(int(std::lround(on.b * std::pow(10.0, db / 33.3))), 1, 127));
            const double t = std::min(off.t + 0.5 * len * feel.sorrow, next);
            if (feel.sorrow > 0 && t > off.t && t < breathAt) off.t = t, felt = true;
          }
        }
        if (chord.size() >= 3 && fr > 0.55 && fr < 0.8 && 60 / len >= 90 && !down) {
          const char kind = grooves.kindAt(b);
          bool into = true;
          for (size_t q : chord) into &= song.ev[held[q].off].t - song.ev[held[q].on].t > (1.1 - fr) * len;
          if (into) {
            ++chords;
            if (rng.unit() < (kind == 's' ? 0.9 : kind == 'g' ? 0.4 : 0.75) * (1 - 0.7 * feel.sorrow) + 0.25 * feel.menace) {
              const double d = (0.26 + 0.04 * rng.sym()) * len;
              for (size_t q : chord) song.ev[held[q].off].t = song.ev[held[q].on].t + d;
              ++cut;
            }
          }
        }
        a = std::max(a + 1, z);
      }
      if (cut || felt) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (cut) {
        std::fprintf(stderr, "  (the comping chords on the third partial: %d of %d cut short)\n", cut, chords);
      }
    }
    // The set-ups before the brass's figures, where the file has none.
    if (shouts && !latinPiece) {
      std::vector<HornNote> horns;
      std::vector<DrumPlanNote> drums;
      std::map<int, size_t> open;
      int pg[16] = {};
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a, p = pg[ch];
        if (kind == 0xc0) pg[ch] = e.a;
        if ((kind != 0x90 && kind != 0x80) || e.skip) continue;
        const bool on = kind == 0x90 && e.b > 0;
        if (ch == 9) { if (on) drums.push_back({e.t, e.a, e.b}); continue; }
        if (auto o = open.find(id); o != open.end()) { horns[o->second].off = e.t; open.erase(o); }
        const bool lead = (p >= 24 && p <= 31) || p == 11 || p == 40 || (p >= 52 && p <= 79) || p == 85;
        if (on && lead && ch != bassChannel) { open[id] = horns.size(); horns.push_back({e.t, e.t + 0.1, e.b, e.shout}); }
      }
      std::string setups;
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      const std::vector<SetupStroke> st = planSetups(horns, drums, tm, bpb, swingDepth, &setups);
      const size_t n = song.ev.size();
      for (const SetupStroke& x : st) {
        if (x.velocity == 0) {
          for (size_t i = 0; i < n; ++i)
            if (Event& e = song.ev[i]; e.status == 0x99 && e.b > 0 && std::fabs(e.t - x.t) < 0.04 && (e.a == 35 || e.a == 36 || e.a == 38 || e.a == 40))
              e.b = uint8_t(drumVelocity(e.a, e.b, 2.5));
          continue;
        }
        Event e{x.t, 0, uint8_t(0x99), uint8_t(x.key), uint8_t(x.velocity)};
        e.tick = uint64_t(std::max(0.0, fileBeat(x.beat) * song.div));
        song.ev.push_back(e);
        e.t = x.t + 0.06; e.status = 0x89; e.b = 0;
        song.ev.push_back(e);
      }
      if (!st.empty()) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (!setups.empty()) std::fprintf(stderr, "  (%s)\n", setups.c_str());
    }
    // The snare's ghosts on the middle partial, where the file has none.
    if (!latinPiece) {
      std::vector<PocketNote> pn;
      std::vector<std::pair<double, double>> sung;
      std::map<int, double> open;
      int pg[16] = {};
      uint8_t kit = 0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) { pg[ch] = e.a; if (ch == 9) kit = e.a; }
        const bool voice = ch != 9 && ((pg[ch] >= 52 && pg[ch] <= 54) || pg[ch] == 85);
        const bool on = kind == 0x90 && e.b > 0;
        if (voice && on) open[ch * 128 + e.a] = e.t;
        if (voice && (kind == 0x80 || (kind == 0x90 && e.b == 0)))
          if (auto o = open.find(ch * 128 + e.a); o != open.end()) { sung.push_back({o->second, e.t}); open.erase(o); }
        if (on && !e.skip) pn.push_back({e.t, e.a, e.b, ch == 9 ? PocketNote::kDrum : PocketNote::kOther, ch == 9 && kit == 40, false});
      }
      if (static const bool kHushed = knob("PJ_GHOST_HUSH", 1) > 0; kHushed)  // (nor under a bass solo)
        for (const SongClock::TapCue& c : SongClock::get().tapCues)
          if (c.kind == SongClock::kTapHush) sung.push_back({drumTimeAt(tm, c.b0), drumTimeAt(tm, c.b1)});
      std::string ghosts;
      const std::vector<SnareGhost> gh = planSnareGhosts(pn, sung, tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, grooves, swingDepth, holes, &ghosts);
      for (const SnareGhost& g : gh) {
        Event e{g.t, 0, uint8_t(0x99), uint8_t(38), uint8_t(g.velocity)};
        e.tick = uint64_t(std::max(0.0, fileBeat(g.beat + 1 / 3.0) * song.div));
        song.ev.push_back(e);
        e.t = g.t + 0.06; e.status = 0x89; e.b = 0;
        song.ev.push_back(e);
      }
      if (!gh.empty()) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (!ghosts.empty()) std::fprintf(stderr, "  (%s)\n", ghosts.c_str());
    }
    std::vector<double> pianoLean;  // (the pianist's course, by the beat)
    // The pocket: who of the drummer and the bassist is ahead (planPocket, src/rideplan.h). The
    // releases of the bass go with it, so that its line keeps its joins.
    {
      std::vector<PocketNote> pn;
      std::vector<size_t> at;
      int pg[16] = {};
      // (the lowest line may be a piano's: its left hand then, by planPocket)
      auto isBass = [&](int ch) { return ch != 9 && pg[ch] > 5 && (ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39)); };
      auto isPiano = [&](int ch) { return ch != 9 && pg[ch] <= 5 && !isBass(ch) && gridN[ch] >= 0.9 * allN[ch]; };
      auto isLead = [&](int ch) { const int p = pg[ch]; return ch != 9 && ((p >= 24 && p <= 31) || p == 40 || (p >= 52 && p <= 54) || (p >= 56 && p <= 79) || p == 85); };
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind != 0x90 || e.b == 0 || e.skip) continue;
        pn.push_back({e.t, e.a, e.b, ch == 9 ? PocketNote::kDrum : isBass(ch) ? PocketNote::kBass : isPiano(ch) ? PocketNote::kPiano :
                      isLead(ch) ? PocketNote::kLead : PocketNote::kOther, ch == 9 && pg[9] == 40, ch != 9 && pg[ch] <= 5, (e.dead || e.thump) && addedDead.count({ch, long(e.tick), e.a}) > 0});
        at.push_back(i);
      }
      std::string pocket;
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      // The bassist's manner for the piece (Pocket.md 1.8): its lean goes into the equations, its lengths below.
      const BassManner manner = chooseBassManner(pn, tm, bpb, grooves, latinPiece);
      const PocketPlan plan = planPocket(pn, tm, bpb, grooves, swingDepth, latinPiece, bandLoud, &pocket, &manner);
      if (!plan.bass.empty()) {
        bassPocketed = true;
        bassMannered = manner.kind != BassManner::kNone;
        jazzClock.ride = plan.ride;
        jazzClock.bass = plan.heard;
        jazzClock.drive = plan.drive;
        jazzClock.free = plan.free;
        std::fill(pg, pg + 16, 0);
        std::vector<double> dt(song.ev.size(), 0.0);
        for (size_t j = 0; j < at.size(); ++j) dt[at[j]] = plan.dt[j];
        std::map<int, double> own;  // (a piano's channel * 128 + key -> its note's move)
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) pg[ch] = e.a;
          const bool off = kind == 0x80 || (kind == 0x90 && e.b == 0), pedal = kind == 0xb0 && e.a == 64;
          const bool bass = isBass(ch) && off, piano = !plan.piano.empty() && isPiano(ch);
          if (piano && kind == 0x90 && e.b > 0) own[ch * 128 + e.a] = dt[i];
          if (piano && off) { if (auto o = own.find(ch * 128 + e.a); o != own.end()) dt[i] = o->second; }
          if (!bass && !(piano && pedal)) continue;
          const std::vector<double>& v = bass ? plan.bass : plan.piano;
          double b = e.t / 0.5;
          for (const DrumTempo& x : tm)
            if (x.t <= e.t || &x == &tm.front()) b = x.beat + (e.t - x.t) / x.len;
          const double q = std::clamp(b, 0.0, double(v.size() - 1));
          const size_t k = std::min(v.size() - 2, size_t(q));
          dt[i] = v[k] + (q - k) * (v[k + 1] - v[k]);
        }
        // (a piano's key struck again is let go before it, whatever the two notes' moves)
        std::map<int, size_t> last;
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          const int kind = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
          if (!own.count(id)) continue;
          if (kind == 0x80 || (kind == 0x90 && e.b == 0)) last[id] = i;
          else if (kind == 0x90)
            if (auto l = last.find(id); l != last.end()) dt[l->second] = std::min(dt[l->second], e.t + dt[i] - 0.001 - song.ev[l->second].t);
        }
        // (the lengths and 4's weight: a walking part on the grid; a note let go never after its next)
        int shaped = 0;
        if (manner.kind != BassManner::kNone) {
          std::fill(pg, pg + 16, 0);
          std::map<int, size_t> open;
          struct Line { size_t on, off; };
          std::map<int, std::vector<Line>> lines;
          for (size_t i = 0; i < song.ev.size(); ++i) {
            const Event& e = song.ev[i];
            const int ch = e.status & 15, kind = e.status & 0xf0;
            if (kind == 0xc0) pg[ch] = e.a;
            if (!isBass(ch) || e.skip || e.dead || e.thump || gridN[ch] < 0.9 * allN[ch]) continue;
            if (kind == 0x90 && e.b > 0) { open[ch * 128 + e.a] = lines[ch].size(); lines[ch].push_back({i, size_t(-1)}); }
            else if (kind == 0x80 || kind == 0x90)
              if (auto o = open.find(ch * 128 + e.a); o != open.end()) { lines[ch][o->second].off = i; open.erase(o); }
          }
          for (auto& [ch, l] : lines)
            for (size_t k = 0; k + 1 < l.size(); ++k) {
              Event &on = song.ev[l[k].on], &nx = song.ev[l[k + 1].on];
              if (l[k].off == size_t(-1)) continue;
              bool deadBetween = false;  // (its gap is a dead note's: left as let go for it)
              for (size_t j = l[k].on; j < l[k + 1].on; ++j) deadBetween |= (song.ev[j].dead || song.ev[j].thump) && (song.ev[j].status & 15) == (on.status & 15);
              if (deadBetween) continue;
              double b = on.t / 0.5, len = 0.5;
              for (const DrumTempo& x : tm)
                if (x.t <= on.t || &x == &tm.front()) { b = x.beat + (on.t - x.t) / x.len; len = x.len; }
              if (on.t < breathAt && nx.t > breathAt) continue;  // (let go for the breath before the final note)
              const double gap = (nx.t - on.t) / len;
              if (gap < 0.8 || gap > 1.2 || std::fabs(b - std::round(b)) > 0.15) continue;
              const int in = int(std::lround(b - bpb * std::floor((b + 0.2) / bpb)));
              const Feel feel = grooves.feelAt(b);
              const double share = std::min(0.99, (in % 2 == 1 ? manner.back : manner.front) * (1 + 0.05 * feel.sorrow - 0.1 * feel.menace));
              Event& off = song.ev[l[k].off];
              const double held = (off.t - on.t) / std::max(1e-6, nx.t - on.t);
              if (share > 0 && held > 0.5) { off.t = std::min(on.t + share * (nx.t - on.t), nx.t - 0.002); ++shaped; }
              if (in == int(bpb) - 1 && manner.launch > 0) on.b = uint8_t(std::clamp(int(std::lround(on.b * (1 + 0.05 * manner.launch))), 1, 127));
            }
        }
        std::fprintf(stderr, "  (the bassist's manner: %s; %d quarters' lengths shaped)\n", manner.why.c_str(), shaped);
        for (size_t i = 0; i < song.ev.size(); ++i)
          if (dt[i] != 0) song.ev[i].t = std::max(0.0, song.ev[i].t + dt[i]);
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        std::fprintf(stderr, "  (%s)\n", pocket.c_str());
        pianoLean = plan.piano;
      }
    }
    // The brushes' lag through the song (planSwirlLag), from the drummer's own place.
    {
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      std::vector<SwirlLagBeat> q;
      std::vector<int> n;
      int pg[16] = {};
      auto beatOf = [&](double t) {
        DrumTempo x = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= t) x = y;
        return x.beat + (t - x.t) / x.len;
      };
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind != 0x90 || e.b == 0 || e.skip || ch == 9) continue;
        const size_t k = size_t(std::max(0.0, std::floor(beatOf(e.t) + 0.15)));
        if (q.size() <= k) { q.resize(k + 1); n.resize(k + 1, 0); }
        const bool bass = ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39);
        q[k].bass += bass && !e.dead && !e.thump;
        q[k].others |= !bass;
        q[k].level = (std::max(0.0, q[k].level) * n[k] + e.b) / (n[k] + 1);
        ++n[k];
      }
      SongClock& sc = SongClock::get();
      for (size_t k = 0; k < q.size(); ++k)
        if (k < sc.melody.size()) q[k].melody = sc.melody[k];
      std::string said;
      const std::vector<double> y = planSwirlLag(q, bpb, grooves, &said);
      for (size_t k = 0; k < y.size(); ++k) {
        double len = 0.5;
        for (const DrumTempo& x : tm)
          if (x.beat <= k) len = x.len;
        sc.swirlDeep.push_back(float(y[k]));
        sc.swirlLate.push_back(float(std::min(0.002 + 0.016 * y[k], 0.04 * len)));
      }
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
    // The pianist's parallel movements and the way out of them (planParallels), against the pocket's course: a part on the
    // grid or played in (the owner: "I like the PARALLEL_PLAYED heuristics"; PJ_PARALLEL_PLAYED 0: only on the grid).
    {
      static const bool kPlayed = knob("PJ_PARALLEL_PLAYED", 1) > 0;
      std::map<int, std::vector<BassPlayed>> line;
      std::map<int, std::vector<std::pair<size_t, size_t>>> where;
      std::map<int, size_t> open;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x80 || e.b == 0) {
          if (auto o = open.find(ch * 128 + e.a); o != open.end()) { line[ch][o->second].off = e.t; where[ch][o->second].second = i; open.erase(o); }
          continue;
        }
        if (pg[ch] > 5 || e.skip || (!kPlayed && gridN[ch] < 0.9 * allN[ch])) continue;
        open[ch * 128 + e.a] = line[ch].size();
        line[ch].push_back({e.t, e.t + 0.1, e.a, e.b});
        where[ch].push_back({i, size_t(-1)});
      }
      std::vector<Event> add;
      bool moved = false;
      std::vector<BassPlayed> bassLine;
      std::fill(pg, pg + 16, 0);
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind == 0x90 && e.b > 0 && !e.skip && !e.dead && !e.thump && ch != 9 && (ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39))) bassLine.push_back({e.t, e.t + 0.1, e.a, e.b});
      }
      for (auto& [ch, l] : line) {
        std::string said;
        const bool grid = gridN[ch] >= 0.9 * allN[ch];  // (one played in has its own lean: not the pocket's)
        const ParallelPlan p = planParallels(l, bassLine, tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, dir.ballad, grooves, jazzClock.ride, jazzClock.bass,
                                             grid ? pianoLean : std::vector<double>{}, &said);
        for (const auto& g : p.graces) {
          Event e = song.ev[where[ch][g.of].first];
          e.t = std::max(0.0, g.t);
          e.a = uint8_t(g.key);
          e.b = uint8_t(g.velocity);
          e.cue = -1;
          add.push_back(e);
          e.t = g.off;
          e.status = uint8_t(0x80 | ch);
          e.b = 0;
          add.push_back(e);
        }
        for (auto& [a, z] : p.bloom) {
          int held = 0;
          bool own = false;
          for (const Event& e : song.ev) {
            if ((e.status & 0xf0) != 0xb0 || (e.status & 15) != ch || e.a != 64) continue;
            if (e.t <= a) held = e.b;
            own |= e.t > a && e.t < z + 0.1;
          }
          if (held >= 64 || own) continue;
          Event e{a, 0, uint8_t(0xb0 | ch), 64, 127};
          add.push_back(e);
          e.t = z;
          e.b = 0;
          add.push_back(e);
        }
        // (the pedal, held over a landing and not lifted there in the file: up as it sounds, down again after)
        for (double t : p.clear) {
          int held = 0;
          bool own = false;
          for (const Event& e : song.ev) {
            if ((e.status & 0xf0) != 0xb0 || (e.status & 15) != ch || e.a != 64) continue;
            if (e.t <= t) held = e.b;
            own |= e.t > t - 0.25 && e.t < t + 0.25 && e.b < 64;
          }
          if (held < 64 || own) continue;
          Event e{t, 0, uint8_t(0xb0 | ch), 64, 0};
          add.push_back(e);
          e.t = t + 0.11;
          e.b = uint8_t(held);
          add.push_back(e);
        }
        for (const auto& m : p.moves) {
          const auto [on, off] = where[ch][m.note];
          song.ev[on].t = std::max(0.0, l[m.note].t + m.dt);
          song.ev[on].b = uint8_t(m.velocity);
          if (off != size_t(-1)) song.ev[off].t = std::max(m.off >= 0 ? m.off : l[m.note].off + m.dt, song.ev[on].t + 0.005);
          moved = true;
        }
        // (a key struck again is let go before it)
        std::map<int, size_t> last;
        for (size_t k = 0; k < l.size(); ++k) {
          if (auto q = last.find(l[k].key); q != last.end()) {
            const auto [on, off] = where[ch][q->second];
            if (off != size_t(-1) && l[q->second].off <= l[k].t) song.ev[off].t = std::max(std::min(song.ev[off].t, song.ev[where[ch][k].first].t - 0.001), song.ev[on].t + 0.0005);
          }
          last[l[k].key] = k;
        }
        if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
      }
      song.ev.insert(song.ev.end(), add.begin(), add.end());
      if (moved || !add.empty()) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
  }
  if (!barJumps.empty()) {  // (from here on the file's beats again)
    song.tempo = fileTempo;
    song.barTicks = fileBar;
    for (std::vector<double>* v : {&bandOff.off, &bandLoud.go, &jazzClock.ride, &jazzClock.bass, &jazzClock.drive, &jazzClock.free}) {
      std::vector<double> w;
      for (size_t q = 0; size_t(barBeat(double(q))) < v->size(); ++q) w.push_back((*v)[size_t(barBeat(double(q)))]);
      *v = std::move(w);
    }
  }
  // A busy texture lightens its held notes' bodies (src/busylight.h, the owner's 2026-12-06; PJ_BUSY_LIGHTEN): the
  // body velocity under the key's, through the instrument's own curve; a note slurred into, its key too.
  {
    std::vector<LightNote> ln;
    std::vector<size_t> at;              // (each note's note-on event)
    std::vector<const Instrument*> ins;
    std::vector<int> prog;               // (its program)
    std::map<int, size_t> open;          // (ch * 128 + key -> its note)
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 && kind != 0x80) continue;
      if (kind == 0x90 && e.b > 0) {
        if (e.skip) continue;
        const Instrument* in = ch == 9 ? nullptr : forProgram(pr[ch]);
        LightNote n{e.t, e.t + 0.05, ch, e.a};
        n.drum = ch == 9;
        n.holds = in && holdsTone(*in) && !synthHolds(*in) && std::strcmp(in->name, "voice-lead") != 0;
        if (e.cue >= 0 && e.cue < int(dir.cues.size())) {
          n.melody = dir.cues[size_t(e.cue)].v[kCueMelody] > 0.5f;
          n.climax = dir.cues[size_t(e.cue)].v[kCueClimax] > 0.5f;
        }
        if (ch != 9) open[ch * 128 + e.a] = ln.size();
        ln.push_back(n);
        at.push_back(i);
        ins.push_back(in);
        prog.push_back(pr[ch]);
      } else if (ch != 9) {
        auto it = open.find(ch * 128 + e.a);
        if (it != open.end()) { ln[it->second].off = std::max(ln[it->second].on + 0.01, e.t); open.erase(it); }
      }
    }
    LightStats ls;
    const std::vector<double> db = planBusyLight(ln, &ls);
    // (slurred into: the part's note before it ends within 30 ms of its start, or overlaps it, joined to it by a slur
    // or a semi-slur (kCueJoin 1, 2) or, a bow's, in the same planned stroke (kCueBow), and no other note of the part
    // begins with it: a line's, not a chord's. A tongued or rebowed note keeps its attack.)
    std::vector<int> prevOn(16, -1), prevOf(ln.size(), -1);
    std::vector<char> slur(ln.size(), 0), bell(ln.size(), 0);
    const int kBell = bellShape();
    // (the meter's and the roles' hierarchy: each note's place in the bar and the part's role then, src/busylight.h
    // MeterShape, Phrasing.md 2.5d)
    std::vector<double> wgt(ln.size(), 0.55);
    std::vector<char> upb(ln.size(), 0);
    std::vector<MeterPlace> place(ln.size());
    const std::vector<double> role = planRoles(ln);
    {
      std::vector<std::pair<uint64_t, long>> mt = song.meters;
      std::sort(mt.begin(), mt.end());
      for (size_t k = 0; k < ln.size(); ++k) {
        bool u = false;
        if (meterOn()) wgt[k] = meterWeight(song.ev[at[k]].tick, song.div, mt, song.barTicks, &u, &place[k]);
        upb[k] = u;
      }
    }
    auto secOfTick = [&](uint64_t tick) {
      const double b = double(tick) / std::max(1, song.div);
      size_t q = 0;
      while (q + 1 < song.tempo.size() && song.tempo[q + 1].beat <= b) ++q;
      return song.tempo.empty() ? b * 0.5 : song.tempo[q].t + (b - song.tempo[q].beat) * song.tempo[q].len;
    };
    // (an off-beat phrase beginning's case, src/busylight.h MeterStart: after 0.2 s of the part's silence, off the
    // bar's 1 and its half-bar anchor)
    int startCount[5] = {};
    std::vector<char> startOf(ln.size(), char(kOnBeat));
    auto startCase = [&](size_t k) -> int {
      if (!meterOn()) return kOnBeat;
      const MeterPlace& mp = place[k];
      if (mp.bar <= 0 || mp.pos == 0 || (mp.bar >= 4L * song.div && mp.pos == mp.bar / 2)) return kOnBeat;
      const int pv = prevOf[k];
      const double rest = pv >= 0 ? ln[k].on - ln[size_t(pv)].off : 1e9;
      if (rest < 0.2) return kOnBeat;
      // (the next strong beat: the next bar's 1, or a long bar's half-bar anchor before it)
      uint64_t strong = mp.barStart + uint64_t(mp.bar);
      if (mp.bar >= 4L * song.div && mp.pos < mp.bar / 2) strong = mp.barStart + uint64_t(mp.bar / 2);
      const double ts = secOfTick(strong), tb = secOfTick(strong) - secOfTick(strong - uint64_t(std::max(1L, mp.beat)));
      if (ln[k].off > ts + 0.06) return kSyncope;
      const Event& e = song.ev[at[k]];
      const bool cued = e.cue >= 0 && e.cue < int(dir.cues.size());
      if ((pv >= 0 && rest < 0.8 && std::abs(ln[k].key - ln[size_t(pv)].key) >= 7) || (cued && dir.cues[size_t(e.cue)].v[kCueAccent] > 0.5f)) return kRhetoric;
      if (ts - ln[k].on <= tb + 0.02) return kPickup;
      return kAnswer;
    };
    auto rising = [&](size_t k) {  // (a rising line: the two steps before it up, by a tone or two at most)
      const int a = prevOf[k], b = a >= 0 ? prevOf[size_t(a)] : -1;
      if (a < 0 || b < 0) return false;
      const int d1 = ln[k].key - ln[size_t(a)].key, d2 = ln[size_t(a)].key - ln[size_t(b)].key;
      return d1 >= 1 && d1 <= 4 && d2 >= 1 && d2 <= 4;
    };
    auto shapeOf = [&](size_t k) {
      startOf[k] = char(startCase(k));
      return meterShape(wgt[k], role[k], rising(k), upb[k], startOf[k]);
    };
    double sumW[3] = {}, nW[3] = {};  // (the stats: the keys' accents by the role: carrying, between, accompanying)
    int keys = 0;
    for (size_t k = 0; k < ln.size(); ++k) {
      const LightNote& n = ln[k];
      const int pv = n.drum ? -1 : prevOn[n.ch];
      if (!n.drum) prevOn[n.ch] = int(k);
      if (n.drum || !ins[k]) continue;
      Event& e = song.ev[at[k]];
      bool slurred = false;
      if (pv >= 0 && ln[size_t(pv)].on < n.on - 0.03 && ln[size_t(pv)].off > n.on - 0.03) {
        const Event& p = song.ev[at[size_t(pv)]];
        const bool cued = e.cue >= 0 && e.cue < int(dir.cues.size()), pcued = p.cue >= 0 && p.cue < int(dir.cues.size());
        const long join = cued ? std::lround(dir.cues[size_t(e.cue)].v[kCueJoin]) : 0;
        const float bow = cued ? dir.cues[size_t(e.cue)].v[kCueBow] : 0.0f, pbow = pcued ? dir.cues[size_t(p.cue)].v[kCueBow] : 0.0f;
        const bool bound = join == 1 || join == 2 || (join == 0 && bow != 0 && bow == pbow);
        slurred = bound && (k + 1 >= ln.size() || ln[k + 1].ch != n.ch || ln[k + 1].on > n.on + 0.02);
      }
      prevOf[k] = pv, slur[k] = slurred;
      // (the double reeds', the clarinets' and the choir's: their bell shapes, below)
      bell[k] = kBell > 0 && n.holds && bellProgram(prog[k]);
      if (db[k] >= 0 || bell[k]) continue;
      const MeterShape ms = shapeOf(k);
      ++startCount[int(startOf[k])];
      const double ldb = db[k] * ms.body;
      const int base = e.body > 0 ? e.body : e.b;
      const int body = voicedVelocity(ins[k]->name, base, ldb);
      if (body < 1 || body >= base) continue;
      e.body = uint8_t(body);
      if (slurred) {
        e.b = uint8_t(std::max(1, voicedVelocity(ins[k]->name, e.b, ldb)));
        ++keys;
      } else if (ms.keyDb != 0) {  // (its attack by its place and role: the bow's, the breath's)
        e.b = uint8_t(std::max(1, voicedVelocity(ins[k]->name, e.b, ms.keyDb)));
        e.body = uint8_t(std::min<int>(e.body, e.b));
        const int rc = role[k] > 0.75 ? 0 : role[k] > 0.25 ? 1 : 2;
        sumW[rc] += std::abs(ms.keyDb), ++nW[rc];
      }
      if (std::getenv("PJ_BUSY_LIGHTEN_LOG")) std::fprintf(stderr, "  light %.3f %.3f ch %d key %d %+.2f dB%s w %.2f r %.2f start %d\n", n.on, n.off, n.ch + 1, n.key, db[k], slurred ? " slurred" : "", wgt[k], role[k], int(startOf[k]));
    }
    if (ls.lightened)
      std::fprintf(stderr, "  the busy texture lightens: %d of %d held notes' bodies, %.1f dB on average (at most %.1f), %d slurred into whole; busy %.0f %% of the time\n",
                   ls.lightened, ls.notes, ls.sumDb / ls.lightened, ls.most, keys, 100 * ls.busyShare);
    if (meterOn() && nW[0] + nW[1] + nW[2] > 0)
      std::fprintf(stderr, "  ... by the meter and the roles (Phrasing.md 2.5d): the attacks moved by their place, on average %.2f dB carrying the line (%.0f), %.2f between (%.0f), %.2f accompanying (%.0f)\n",
                   nW[0] ? sumW[0] / nW[0] : 0.0, nW[0], nW[1] ? sumW[1] / nW[1] : 0.0, nW[1], nW[2] ? sumW[2] / nW[2] : 0.0, nW[2]);
    // The bell shapes (src/busylight.h bellDb, PJ_BELL_SHAPE): a double reed's, a clarinet's or a choir's slur group --
    // its attacked note and the notes slurred on from it -- one course of the body over the group's time, drawn by
    // the group's lightening (its notes' by their lengths). Each note carries its own stretch of it (Event::course);
    // a slurred note's key goes on where the course is (no attack of its own, no bump), the first note's key speaks.
    if (kBell > 0) {
      std::vector<int> groupOf(ln.size(), -1);
      std::vector<std::vector<size_t>> groups;
      for (size_t k = 0; k < ln.size(); ++k) {
        if (!bell[k]) continue;
        const int pv = prevOf[k];
        if (slur[k] && pv >= 0 && groupOf[size_t(pv)] >= 0 && groups[size_t(groupOf[size_t(pv)])].back() == size_t(pv)) {
          groupOf[k] = groupOf[size_t(pv)];
        } else {
          groupOf[k] = int(groups.size());
          groups.emplace_back();
        }
        groups[size_t(groupOf[k])].push_back(k);
      }
      int shaped = 0, notes = 0, kinds[2] = {}, reedKinds[2] = {};
      std::vector<float> impulses;
      double sumDb = 0, sumEnd = 0, sumLen = 0;
      for (const auto& g : groups) {
        const double on0 = ln[g.front()].on, len = std::max(0.02, ln[g.back()].off - on0);
        double w = 0, sum = 0;
        for (size_t k : g) w += ln[k].off - ln[k].on, sum += (ln[k].off - ln[k].on) * db[k];
        double gdb = w > 0 ? sum / w : 0;
        if (gdb > -0.05) continue;
        // (which shape: the director's, by the group, src/busylight.h bellChoose)
        BellGroup bg;
        bg.len = len, bg.meanNote = w / double(g.size());
        if (!song.tempo.empty()) {
          size_t q = 0;
          while (q + 1 < song.tempo.size() && song.tempo[q + 1].t <= on0) ++q;
          bg.beat = song.tempo[q].len;  // (s a quarter)
        }
        for (size_t k : g) bg.climax |= ln[k].climax;
        {
          const Event& le = song.ev[at[g.back()]];
          bg.cadence = le.cue >= 0 && le.cue < int(dir.cues.size()) && dir.cues[size_t(le.cue)].v[kCuePhraseEnd] > 0.5f;
        }
        bg.repeated = g.size() == 1 && prevOf[g[0]] >= 0 && ln[size_t(prevOf[g[0]])].key == ln[g[0]].key && ln[g[0]].on - ln[size_t(prevOf[g[0]])].on < 1.0;
        bg.choir = prog[g[0]] >= 52 && prog[g[0]] <= 54;
        bg.sigh = g.size() == 2 && ln[g[1]].key < ln[g[0]].key;
        int kind = bellChoose(bg);
        if (kind <= 0) continue;
        const MeterShape ms = shapeOf(g[0]);
        if (ms.swell && bellShape() == 3) kind = 2;  // (an off-beat tied over a strong beat: its bloom there)
        ++startCount[int(startOf[g[0]])];
        gdb *= ms.body;
        ++shaped, ++kinds[kind == 2];
        if (!bg.choir) ++reedKinds[kind == 2];
        sumDb += gdb, sumEnd += bellDb(gdb, len, 1, kind, ms.depth, ms.curve), sumLen += len;
        for (size_t j = 0; j < g.size(); ++j) {
          const size_t k = g[j];
          Event& e = song.ev[at[k]];
          const char* name = ins[k]->name;
          const int base = e.body > 0 ? e.body : e.b;
          const double u0 = (ln[k].on - on0) / len, u1 = (ln[k].off - on0) / len, vdb = velocityDb(name, base);
          BodyCourse c;
          c.len = float(std::max(0.02, ln[k].off - ln[k].on));
          for (int q = 0; q < BodyCourse::kPoints; ++q)
            c.d[q] = float(std::clamp(velocityForDb(name, vdb + bellDb(gdb, len, u0 + (u1 - u0) * q / (BodyCourse::kPoints - 1), kind, ms.depth, ms.curve)), 1.0, 127.0) - base);
          c.depth = float(-gdb), c.speaks = j == 0, c.onset = float(bellOnset(gdb, kind));
          if (j == 0 && kind == 1 && bg.choir) {  // (the start's impulse, planned by what kind of start it is)
            const int pv = prevOf[k];
            const double rest = pv >= 0 ? ln[k].on - ln[size_t(pv)].off : 1e9;
            double s = 0;
            s += rest >= 0.4 ? 1 : 0;                                          // (a phrase's first note)
            s += rest >= 2.0 ? 1 : 0;                                          // (a new entry)
            if (song.barTicks > 0 && song.div > 0 && long(e.tick % uint64_t(song.barTicks)) < song.div / 16) s += 0.5;  // (a downbeat)
            if (pv >= 0 && ln[k].key - ln[size_t(pv)].key >= 5) s += 0.5;     // (a leap up)
            const bool cued = e.cue >= 0 && e.cue < int(dir.cues.size());
            if (e.b >= base + 8 || (cued && dir.cues[size_t(e.cue)].v[kCueAccent] > 0.3f)) s += 0.5;  // (an accent)
            double str = 1 + 0.4 * s;
            if (pv >= 0 && ln[size_t(pv)].key == ln[k].key && rest < 0.4) str *= 0.5;  // (a repeated figure's)
            c.impulse = float(bellImpulse(kind, true, str * ms.impulse));
            impulses.push_back(c.impulse);
          }
          e.body = uint8_t(base);
          e.course = c;
          // (the swell's first key half way down to where its course begins: softer, but not so soft that the reed's or the
          // voice's start changes its kind: the whole way, the oboe's first 30 ms 9.6 dB under the note unlightened)
          if (j > 0 || kind == 2)
            e.b = uint8_t(std::clamp(int(std::lround(velocityForDb(name, velocityDb(name, e.b) + (j > 0 ? 1.0 : 0.5) * bellDb(gdb, len, u0, kind, ms.depth, ms.curve)))), 1, 127));
          if (j == 0 && ms.keyDb != 0) {  // (the group's attack by its place and role)
            e.b = uint8_t(std::clamp(int(std::lround(velocityForDb(name, velocityDb(name, e.b) + ms.keyDb))), 1, 127));
            const int rc = role[k] > 0.75 ? 0 : role[k] > 0.25 ? 1 : 2;
            sumW[rc] += std::abs(ms.keyDb), ++nW[rc];
          }
          ++notes;
          if (std::getenv("PJ_BUSY_LIGHTEN_LOG"))
            std::fprintf(stderr, "  bell%s %.3f %.3f ch %d key %d: start %d w %.2f r %.2f group %.2f s %+.2f dB, %+.2f .. %+.2f dB, velocity %d%+.1f .. %+.1f\n", kind == 2 ? "(swell)" : "", ln[k].on, ln[k].off, ln[k].ch + 1,
                         ln[k].key, int(startOf[g[0]]), wgt[g[0]], role[g[0]], len, gdb, bellDb(gdb, len, u0, kind, ms.depth, ms.curve), bellDb(gdb, len, u1, kind, ms.depth, ms.curve), base, c.d[0], c.d[BodyCourse::kPoints - 1]);
        }
      }
      if (shaped)
        std::fprintf(stderr, "  ... the reeds' and the choir's shaped: %d groups (%d bells, %d swells; the reeds' %d and %d) of %d notes (%.2f s long on average), %.1f dB on average, %.1f at their ends\n",
                     shaped, kinds[0], kinds[1], reedKinds[0], reedKinds[1], notes, sumLen / shaped, sumDb / shaped, sumEnd / shaped);
      if (!impulses.empty()) {
        std::sort(impulses.begin(), impulses.end());
        auto pc = [&](double q) { return 100 * impulses[size_t(q * double(impulses.size() - 1))]; };
        std::fprintf(stderr, "  ... the choir's bells' starts with an impulse: %zu, of the pressure %.1f %% (10th) %.1f (median) %.1f (90th) %.1f (most)\n",
                     impulses.size(), pc(0.1), pc(0.5), pc(0.9), pc(1));
      }
    }
    // The string section's place in a tutti (the owner on the chorus: "the strings are usually much less prominent, like
    // 4 db less at least in the first minute"; Phrasing.md 2.5e): the section (General MIDI 48-51) accompanying the parts
    // that carry (planRoles) in a busy texture plays PJ_STRINGS_BACK (4) dB under, through its velocity (the bows'
    // speed and weight, the section's drive) on its keys and its bodies alike: all of it below a role of 0.3, none
    // from 0.8 (a motif's entry, the strings carrying), by the busy line (none under 0.1, all from 0.5).
    {
      // (asked as heard against the band: the section's own level moves ~0.7 dB a dB of its velocity's curve, and the
      // band with it; PJ_STRINGS_BACK_VEL the velocity's dB a dB asked, measured on the chorus's first minute)
      static const double kBack = knob("PJ_STRINGS_BACK", 4), kVel = knob("PJ_STRINGS_BACK_VEL", 1.8);
      int backed = 0;
      double sumBack = 0;
      // (only under a carrier that is not a string: the trumpets, the choir, the winds; in a string-led texture the
      // strings are the band and their balance their own. Each 0.5 s: the part carrying most, a bowed string's or not)
      auto bowed = [](int p) { return p >= 40 && p <= 51; };
      const double kBin = 0.5;
      double tEnd = 0;
      for (const LightNote& n : ln) tEnd = std::max(tEnd, n.on);
      std::vector<double> topRole(size_t(tEnd / kBin) + 2, -1.0);
      std::vector<char> topString(topRole.size(), 0);
      for (size_t k = 0; k < ln.size(); ++k) {
        if (!ln[k].holds || ln[k].drum) continue;
        const size_t b = size_t(ln[k].on / kBin);
        if (role[k] > topRole[b] + 1e-9 || (std::abs(role[k] - topRole[b]) <= 1e-9 && !bowed(prog[k]))) topRole[b] = role[k], topString[b] = bowed(prog[k]);
      }
      auto stringLed = [&](double t) {  // (the bin and its neighbours: a string carrying most there)
        const long b = long(t / kBin);
        double best = -1;
        bool str = false;
        for (long v = b - 1; v <= b + 1; ++v)
          if (v >= 0 && v < long(topRole.size()) && topRole[size_t(v)] > best) best = topRole[size_t(v)], str = topString[size_t(v)];
        return str;
      };
      for (size_t k = 0; kBack > 0 && meterOn() && k < ln.size(); ++k) {
        if (!ins[k] || !ln[k].holds || ln[k].drum || prog[k] < 48 || prog[k] > 51 || stringLed(ln[k].on)) continue;
        const double t = ln[k].on + 0.5 * std::min(ln[k].off - ln[k].on, 2.0);
        const size_t i = std::min(ls.line.empty() ? 0 : ls.line.size() - 1, size_t(std::max(0.0, t / ls.step)));
        const double busy = ls.line.empty() ? 0.0 : std::clamp((ls.line[i] - 0.1) / 0.4, 0.0, 1.0);
        const double back = kBack * busy * std::clamp((0.8 - role[k]) / 0.5, 0.0, 1.0);
        if (back < 0.05) continue;
        Event& e = song.ev[at[k]];
        if (e.body > 0) e.body = uint8_t(std::max(1, voicedVelocity(ins[k]->name, e.body, -kVel * back)));
        e.b = uint8_t(std::max(1, voicedVelocity(ins[k]->name, e.b, -kVel * back)));
        ++backed, sumBack += back;
      }
      if (backed) std::fprintf(stderr, "  ... the string section accompanying in the tutti: %d notes %.1f dB under on average\n", backed, sumBack / backed);
    }
    if (startCount[1] + startCount[2] + startCount[3] + startCount[4])
      std::fprintf(stderr, "  ... off-beat phrase beginnings (lightened notes and bell groups): %d pickups, %d answers after a rest on the beat, %d syncopes over a strong beat, %d rhetorical\n",
                   startCount[kPickup], startCount[kAnswer], startCount[kSyncope], startCount[kRhetoric]);
  }
  // What each cued note's player hears around it (director.h, kCueOwn*), for its own shaping
  // where the cue gives none: the note's length, the band's activity while it sounds (the other
  // parts' note-ons per second, a drum stroke counting half), and whether it leads up into the
  // part's next note (higher, harder, the band busier after it).
  // (A pan flute's notes, the bottles', get a cue of that alone where the director gives none, even
  // with -director off: the shaping is the musician's own; no vibrato or level in it.)
  {
    ownCueFrom = int(dir.cues.size());
    struct N { double on, off; int ch, key, vel, cue; const Instrument* inst; };
    std::vector<N> ns;
    std::vector<std::pair<double, int>> ons;  // (time, channel)
    std::vector<double> metal;  // (when the kit's and the hand percussion's metal is struck or shaken)
    std::map<int, size_t> open;
    int pr[16] = {};
    for (Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 && kind != 0x80) continue;
      const bool on = kind == 0x90 && e.b > 0;
      if (on && e.skip) continue;
      if (on && ch != 9 && e.cue < 0) {
        const Instrument* in = forProgram(pr[ch]);
        // (and the marimba's and the xylophone's: the note's length, for its roll, src/barsinst.cc)
        if (in && ((in->design && in->design->pipes) || std::strcmp(in->name, "marimba") == 0 || std::strcmp(in->name, "xylophone") == 0)) {
          Cue v{};
          v.v[kCueLevel] = v.v[kCueLevelEnd] = v.v[kCueSwellPeak] = 0.5f;
          v.v[kCueLength] = v.v[kCueVibRate] = 1;
          v.v[kCueOnly] = 1;
          e.cue = int(dir.cues.size());
          dir.cues.push_back(v);
        }
      }
      if (on) {
        ons.push_back({e.t, ch});
        if (ch == 9) {
          // (metal and other shimmer above a melody: hi-hats, cymbals, the tambourine, cowbell, cabasa, maracas, triangles, shaker, bells)
          for (int m : {42, 44, 46, 49, 51, 52, 53, 54, 55, 56, 57, 59, 69, 70, 80, 81, 82, 83, 84})
            if (e.a == m) metal.push_back(e.t);
          if (e.a >= kKeyCowbellMounted0 && e.a < kKeyCowbellStroke0 + 16) metal.push_back(e.t);  // (the cowbell's planned strokes)
          continue;
        }
        open[ch * 128 + e.a] = ns.size();
        ns.push_back({e.t, e.t + 1, ch, e.a, e.b, e.cue, forProgram(pr[ch])});
      } else if (ch != 9) {
        auto it = open.find(ch * 128 + e.a);
        if (it != open.end()) { ns[it->second].off = std::max(ns[it->second].on, e.t); open.erase(it); }
      }
    }
    std::sort(ons.begin(), ons.end());
    std::sort(metal.begin(), metal.end());
    auto busy = [&](double t0, double t1, int ch) {
      double c = 0;
      for (auto it = std::lower_bound(ons.begin(), ons.end(), std::make_pair(t0, -1)); it != ons.end() && it->first < t1; ++it)
        if (it->second != ch) c += it->second == 9 ? 0.5 : 1;
      return c / std::max(0.25, t1 - t0);
    };
    std::vector<int> nextOf(ns.size(), -1), last(16, -1);
    int held = 0, shaped = 0;
    // (a part that plays chords: no note of it shaped; one that plays a line, its notes overlapping
    // under 15 % of the time by more than 50 ms)
    int chN[16] = {}, chOver[16] = {};
    {
      double end[16];
      std::fill(end, end + 16, -1e9);
      for (const N& x : ns) {
        ++chN[x.ch];
        chOver[x.ch] += x.on < end[x.ch] - 0.05;
        end[x.ch] = std::max(end[x.ch], x.off);
      }
    }
    int run[16] = {};
    double runEnd[16];
    std::fill(runEnd, runEnd + 16, -1e9);
    static const double kOwnExp = knob("PJ_OWN_EXPAND", 0.08), kOwnCresc = knob("PJ_OWN_CRESC", 0.12), kOwnDecr = knob("PJ_OWN_DECR", 0.06);
    Rng ownRng(streamSeed(Stream::kFileOwnWays));
    std::vector<int> prevOf(ns.size(), -1);
    for (int k = int(ns.size()) - 1; k >= 0; --k) {
      nextOf[k] = last[ns[k].ch];
      if (last[ns[k].ch] >= 0) prevOf[size_t(last[ns[k].ch])] = k;
      last[ns[k].ch] = k;
    }
    // (which bar a time falls in, by the song's tempo map and its first time signature)
    const double vibBpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto barOf = [&](double t) {
      if (song.tempo.empty()) return long(std::floor(t / (0.5 * vibBpb) + 0.02));
      size_t q = 0;
      while (q + 1 < song.tempo.size() && song.tempo[q + 1].t <= t) ++q;
      return long(std::floor((song.tempo[q].beat + (t - song.tempo[q].t) / song.tempo[q].len) / vibBpb + 0.02));
    };
    auto barPos = [&](double t) {  // (quarters into its bar)
      double beat = t / 0.5;
      if (!song.tempo.empty()) {
        size_t q = 0;
        while (q + 1 < song.tempo.size() && song.tempo[q + 1].t <= t) ++q;
        beat = song.tempo[q].beat + (t - song.tempo[q].t) / song.tempo[q].len;
      }
      return beat - vibBpb * std::floor(beat / vibBpb);
    };
    int vibSlur[3] = {};
    // (a long note's vibrato placed, below)
    Rng vibRng(streamSeed(Stream::kFileVibPlace));  // (was a bare 4243)
    // (the bowed ensemble, for its vibratos' blend below: its parts, and its top voice, by where its notes lie)
    bool bowCh[16] = {};
    int bowParts = 0, bowTop = -1, vibBlended = 0;
    {
      double sum[16] = {}, w[16] = {};
      for (const N& y : ns)
        if (y.cue >= 0 && y.inst && bowedBass(*y.inst)) bowCh[y.ch] = true, sum[y.ch] += y.key * (y.off - y.on), w[y.ch] += y.off - y.on;
      double topKey = -1;
      for (int ch = 0; ch < 16; ++ch)
        if (bowCh[ch]) {
          ++bowParts;
          if (w[ch] > 0 && sum[ch] / w[ch] > topKey) topKey = sum[ch] / w[ch], bowTop = ch;
        }
    }
    // (a cello's or a bowed double bass's exposure and feeling, below: by the part, leaky means and a 1/f drift of three
    // leaky integrators, 1, 4 and 16 s)
    struct Exposure {
      double on = -1e9, e = 0, vel = 0, key = 0, drift[3] = {};
      Rng rng;
    };
    std::vector<Exposure> exposure;
    for (int ch = 0; ch < 16; ++ch) exposure.push_back({-1e9, 0, 0, 0, {}, Rng(streamSeed(Stream::kExposedVibrato, ch))});
    int vibExposed = 0;
    int prevOfCh[16], vibHalf = 0, vibEarly = 0, vibPlain = 0, vibBegun = 0, vibAcc = 0, vibAccPlain = 0, vibSurfaced = 0, vibSaved = 0;
    std::fill(prevOfCh, prevOfCh + 16, -1);
    double vibDry[16] = {}, vibDryEnd[16];  // (how long each part has sounded without vibrato, s; to where that is counted)
    std::fill(vibDryEnd, vibDryEnd + 16, -1e9);
    for (size_t k = 0; k < ns.size(); ++k) {
      const N& x = ns[k];
      const int pvk = prevOfCh[x.ch];  // (the part's note before this one)
      prevOfCh[x.ch] = int(k);
      // (a wind's or a string's note the director left uncued is still shaped by its player: a
      // cue of the context alone, for that, not given to the player)
      const Instrument* xi = x.inst;
      const bool singing = xi && (((xi->kind == Kind::kFlute || xi->kind == Kind::kDuct || xi->kind == Kind::kEndBlown || xi->reed() || xi->lip()) &&
                                   std::strcmp(xi->family, "bagpipe") != 0) || bowedBass(*xi));
      Cue scratch{};
      scratch.v[kCueLevel] = scratch.v[kCueLevelEnd] = scratch.v[kCueSwellPeak] = 0.5f;
      scratch.v[kCueLength] = scratch.v[kCueVibRate] = scratch.v[kCueOnly] = 1;
      const bool cued = x.cue >= 0 && x.cue < int(dir.cues.size());
      if (!cued && !singing) continue;
      Cue& c = cued ? dir.cues[x.cue] : scratch;
      const double len = x.off - x.on, b = busy(x.on + 0.02, x.off, x.ch);
      const double vibDelay0 = c.v[kCueVibDelay];  // (the director's own)
      double ramp = 0;
      // (the part's next note: the first begun after this one, within 0.6 s of its end)
      int nx = nextOf[k];
      while (nx >= 0 && ns[nx].on <= x.on + 0.02) nx = nextOf[nx];
      if (nx >= 0 && ns[nx].on - x.off < 0.6) {
        const N& y = ns[nx];
        const bool up = y.key - x.key >= 2, harder = y.vel - x.vel >= 6;
        const double after = busy(y.on, y.on + std::max(1.0, std::min(len, 3.0)), x.ch);
        if (up || harder) ramp = 0.4 * up + 0.3 * harder + 0.3 * (after > 1.3 * b + 0.5);
      }
      // Considerate, so that a long note never turns comical: only a line's notes (none of a part
      // that plays chords); no growing for a pad's note (two parts or more beginning long notes with
      // it: a chord held), nor expanding under a busy melody above it (it accompanies), and a crescendo
      // only into a clear rise; in a run of long notes close together each next one shaped less.
      const bool line = chN[x.ch] > 0 && chOver[x.ch] < 0.15 * chN[x.ch];
      int pad = 0;
      bool padCh[16] = {};
      double above = 0, higher = 0;  // higher: the other parts' voices sounding above it, on average over its length
      for (size_t j = 0; j < ns.size(); ++j) {
        const N& y = ns[j];
        if (y.ch == x.ch) continue;
        if (y.key > x.key) higher += std::max(0.0, std::min(x.off, y.off) - std::max(x.on, y.on));
        if (!padCh[y.ch] && std::fabs(y.on - x.on) < 0.15 && y.off - y.on >= 0.6 * len) { padCh[y.ch] = true; ++pad; }
        if (y.on > x.on + 0.02 && y.on < x.off && y.key > x.key + 2) above += 1;
      }
      above /= std::max(0.25, len);
      higher /= std::max(0.05, len);
      if (above >= 1.5) ramp *= 0.5;
      if (ramp < 0.6) ramp = 0;
      run[x.ch] = len >= 1.2 && x.on - runEnd[x.ch] < 1.0 ? run[x.ch] + 1 : 0;
      if (len >= 1.2) runEnd[x.ch] = x.off;
      const double grow = pad >= 2 ? 0.0 : run[x.ch] == 0 ? 1.0 : run[x.ch] == 1 ? 0.7 : 0.5;
      const bool rolls = xi && (std::strcmp(xi->name, "marimba") == 0 || std::strcmp(xi->name, "xylophone") == 0);  // (a chord's notes roll too)
      c.v[kCueOwnLen] = float(line || rolls ? len : 0.0);
      c.v[kCueNoteLen] = float(len);
      c.v[kCueOwnBusy] = float(above >= 1.5 ? 0.0 : b);
      c.v[kCueOwnRamp] = float(ramp);
      c.v[kCueOwnSize] = float(grow * (run[x.ch] >= 2 ? 0.7 : 1.0));
      // A long last note of a solo line (a phrase's, or the part's last) while the band plays on
      // (the others begin notes under it, or sound through its end) does not fade away: no taper,
      // its level kept to the end, and a wind's or a string's vibrato comes in over its later part.
      const Instrument* in = x.inst;
      const bool sings = in && (((in->kind == Kind::kFlute || in->kind == Kind::kDuct || in->kind == Kind::kEndBlown || in->reed() || in->lip()) &&
                                 std::strcmp(in->family, "bagpipe") != 0) || bowedBass(*in));
      static const bool kHoldLast = knob("PJ_HOLD_LAST", 1) > 0;
      bool hold = kHoldLast && sings && len >= 1.2 && (c.v[kCuePhraseEnd] > 0.5f || nx < 0 || ns[nx].on - x.off > 1.0);
      if (hold) {
        bool solo = true, under = b >= 1;
        for (size_t j = 0; j < ns.size() && (solo || !under); ++j) {
          if (j == k || ns[j].on >= x.off || ns[j].off <= x.on + 0.05) continue;
          if (ns[j].ch == x.ch) solo = false;
          else if (ns[j].on < x.off - 0.1 && ns[j].off > x.off - 0.05) under = true;
        }
        hold = solo && under;
      }
      if (hold) {
        if (fallsTogether(*x.inst)) c.v[kCueFall] = 1;  // (an end all the same, for its fall: fallTime)
        c.v[kCuePhraseEnd] = 0;
        c.v[kCueLevelEnd] = std::max(c.v[kCueLevelEnd], c.v[kCueLevel]);
        // (an old-time fiddle's last note too keeps its little vibrato: x0.3 above)
        const bool oldTime = dir.oldTime && x.inst && (std::strcmp(x.inst->name, "fiddle") == 0 || std::strcmp(x.inst->name, "violin") == 0);
        if (c.v[kCueVibDepth] < 0.8f) {
          c.v[kCueVibDepth] = oldTime ? 0.3f : 1.0f;
          c.v[kCueVibDelay] = float(std::max(double(c.v[kCueVibDelay]), std::min(0.45 * len, 1.5)));
          if (c.v[kCueVibRate] <= 0) c.v[kCueVibRate] = 1;
        } else {
          c.v[kCueVibDelay] = float(std::min(double(c.v[kCueVibDelay]), 0.5 * len));
        }
        // (the director's level curve kept from sinking under the note's start while it sounds)
        auto& lc = dirLevel[x.ch];
        if (!lc.empty() && !dir.lined[x.ch]) {
          size_t q = 0;
          while (q + 1 < lc.size() && lc[q + 1].first <= x.on) ++q;
          float at = lc[q].second;
          if (q + 1 < lc.size() && x.on > lc[q].first)
            at += float((lc[q + 1].second - at) * (x.on - lc[q].first) / std::max(1e-9, lc[q + 1].first - lc[q].first));
          for (auto& pt : lc)
            if (pt.first > x.on && pt.first <= x.off + 0.05) pt.second = std::max(pt.second, at);
        }
        ++held;
      }
      // Where a long note's vibrato begins, by its place in the phrase and by what sounds above it; and
      // less vibrato in what accompanies (the owner, 2026-12-01; VibratoWheel.md 5.3). PJ_VIB_PLACE=0: as
      // the director gave it.
      //   - It accompanies: narrower (PJ_VIB_ACC, to x0.65), and up to one note in three plain
      //     (PJ_VIB_ACC_NONE). By degrees, 0 .. 1: never the melody's part or the lead singer; else as
      //     far as other parts sound above it (a voice above it throughout: 1; a part that plays a
      //     line, six tenths of that: it may be a solo under figures), and 0.4 more for a note of a
      //     chord held by several parts.
      //   - A line's note of 1.5 s or more that leads (under half accompanying), at a phrase's end, its climax or a turn of the
      //     line (both neighbours lower, or both higher): exposed, the vibrato begins about half way
      //     (at most 3 s in). With a lot above it already (a voice above it throughout, or three
      //     cymbal, hi-hat or shaker strokes a second, count as one): earlier, at the director's
      //     delay, or one in three plain. Between: between.
      //   - Such a note beginning a phrase: late (two thirds in), with vibrato from its start, or plain.
      //   - The want (the owner, 2026-12-01: "after the vibrato has been suppressed too long, it wants to
      //     surface more easily"): the longer a part has sounded without vibrato, the lower everything
      //     that holds it back: by up to PJ_VIB_URGE (30 %), half of that after PJ_VIB_URGE_HALF (8 s).
      //     The delays, the chances of a plain note, and the director's shortest note that gets one.
      //     A note whose vibrato comes in sets the count back.
      //   - Saved for the higher note (the owner, 2026-12-01: "save the vibrato amplitude or cut amplitude to
      //     half if there is a higher (equally long or longer) note in the same or next bar"): a line's note of
      //     PJ_VIB_SAVE_FROM (1 s) or more with such a note of its part in its bar or the next: x PJ_VIB_SAVE (0.5).
      {
        static const bool kPlace = knob("PJ_VIB_PLACE", 1) > 0;
        static const double kAcc = knob("PJ_VIB_ACC", 0.65), kAccNone = knob("PJ_VIB_ACC_NONE", 0.33);
        static const bool kSay = knob("PJ_VIB_PLACE_LOG", 0) > 0;  // (every long note placed, to stderr)
        auto told = [&](const char* what) {
          if (kSay) std::fprintf(stderr, "  vibrato: %7.2f s  %-14s ch %2d  %4.1f s long: %s (from %.2f s)\n", x.on, x.inst ? x.inst->name : "?", x.ch + 1, len, what,
                                 double(c.v[kCueVibDelay]));
        };
        static const double kUrge = std::clamp(knob("PJ_VIB_URGE", 0.3), 0.0, 0.9), kUrgeHalf = std::max(0.1, knob("PJ_VIB_URGE_HALF", 8));
        const double ease = kPlace ? 1 - kUrge * (1 - std::exp2(-vibDry[x.ch] / kUrgeHalf)) : 1.0;  // (what holds it back, x this: 1 .. 0.7)
        if (kPlace && cued && c.v[kCueVibDepth] <= 0 && c.v[kCueVibNear] > 0 && c.v[kCueVibNear] >= ease) {
          c.v[kCueVibDepth] = c.v[kCueVibWould];  // (short, but long enough by now)
          ++vibSurfaced;
        }
        if (kPlace && cued && c.v[kCueVibDepth] > 0) {
          const double u = vibRng.unit() / ease, u2 = vibRng.sym(), ua = vibRng.unit() / ease;  // (a plain note's chance x ease)
          c.v[kCueVibDelay] = float(c.v[kCueVibDelay] * ease);
          const bool soloist = c.v[kCueMelody] > 0.5f || (x.inst && std::strcmp(x.inst->name, "voice-lead") == 0);
          const double acc = soloist ? 0.0 : std::min(1.0, std::min(1.0, higher) * (line ? 0.6 : 1.0) + (pad >= 2 ? 0.4 : 0.0));
          if (acc > 0.05) {
            ++vibAcc;
            if (ua < kAccNone * acc) { c.v[kCueVibDepth] = 0; ++vibAccPlain; }
            else c.v[kCueVibDepth] = float(c.v[kCueVibDepth] * (1 - (1 - kAcc) * acc));
          }
          if (c.v[kCueVibDepth] > 0 && acc < 0.5 && line && len >= 1.5) {
            const double strokes = double(std::lower_bound(metal.begin(), metal.end(), x.off) - std::lower_bound(metal.begin(), metal.end(), x.on - 0.5)) / (len + 0.5);
            const double cover = higher + strokes / 3;
            bool turn = false;
            if (pvk >= 0 && nx >= 0 && x.on - ns[pvk].off < 0.6 && ns[nx].on - x.off < 0.6) {
              const int a = ns[pvk].key - x.key, d = ns[nx].key - x.key;
              turn = (a < 0 && d < 0) || (a > 0 && d > 0);
            }
            if (c.v[kCuePhraseEnd] > 0.5f || c.v[kCueClimax] > 0.5f || turn) {
              if (cover >= 1 && u < 1.0 / 3) { c.v[kCueVibDepth] = 0; ++vibPlain; told("plain under what sounds above"); }
              else {
                const double half = ease * std::min((0.5 + 0.08 * u2) * len, 3.0), early = std::min(ease * (vibDelay0 > 0 ? vibDelay0 : 0.2), half);
                const double w = std::clamp((cover - 0.25) / 0.75, 0.0, 1.0);
                c.v[kCueVibDelay] = float(half + (early - half) * w);
                ++(w < 0.5 ? vibHalf : vibEarly);
                told(w < 0.5 ? (c.v[kCuePhraseEnd] > 0.5f ? "a phrase's end, about half way" : c.v[kCueClimax] > 0.5f ? "a climax, about half way" : "a turn, about half way")
                             : "earlier under what sounds above");
              }
            } else if (c.v[kCuePhraseStart] > 0.5f) {
              if (u < 0.25) c.v[kCueVibDepth] = 0;
              else if (u < 0.6) c.v[kCueVibDelay] = 0.02f;
              else c.v[kCueVibDelay] = float(ease * std::min((0.65 + 0.1 * u2) * len, 3.5));
              ++vibBegun;
              told(c.v[kCueVibDepth] <= 0 ? "begins a phrase, plain" : c.v[kCueVibDelay] < 0.05f ? "begins a phrase, with vibrato from its start" : "begins a phrase, late");
            }
          }
        }
      }
      // A bowed ensemble's vibratos blend (the singers' quartet rule, the owner's of 2026-12-08: "excellent"; PJ_STRINGS_BLEND_VIB
      // 0.8, PJ_STRINGS_BLEND_VIB_TOP 0.95; 0: as placed): a note of 0.4 s or more that every other bowed part sounds with for 70 %
      // of it or more is shaken x0.8, the top voice's x0.95; and every bowed note learns how much the others hold with it
      // (kCueTogether): their rates then listen to each other (src/bassinst.cc).
      if (cued && bowParts >= 2 && xi && bowedBass(*xi)) {
        static const double kBlend = knob("PJ_STRINGS_BLEND_VIB", 0.8), kBlendTop = knob("PJ_STRINGS_BLEND_VIB_TOP", 0.95);
        // (the parts that play: one resting, or sounding under a fifth of the note, neither blends nor keeps the others
        // from it. PJ_STRINGS_BLEND_REST 1: every part counted, as before)
        static const bool kRest = knob("PJ_STRINGS_BLEND_REST", 0) > 0;
        double least = 1;
        int withIt = 0;
        for (int ch = 0; ch < 16; ++ch) {
          if (!bowCh[ch] || ch == x.ch) continue;
          double with = 0;
          for (const N& y : ns) {
            if (y.on >= x.off) break;
            if (y.ch == ch) with += std::max(0.0, std::min(x.off, y.off) - std::max(x.on, y.on));
          }
          if (!kRest && with < 0.2 * len) continue;
          ++withIt;
          least = std::min(least, with / std::max(1e-3, len));
        }
        if (withIt == 0) least = 0;
        c.v[kCueTogether] = float(std::clamp(least, 0.0, 1.0));
        if (kBlend > 0 && len >= 0.4 && least >= 0.7 && c.v[kCueVibDepth] > 0) {
          c.v[kCueVibDepth] = float(c.v[kCueVibDepth] * (x.ch == bowTop ? kBlendTop : kBlend));
          ++vibBlended;
        }
      }
      // How much a cello or a bowed double bass is heard alone, and how intense its line is: the player's hand answers
      // (BowPlayer::vibNatural, PJ_VIB_EXPOSED). Exposure: 1 / (1 + c^2), c the other parts sounding with the note, each by
      // the share of its length; the melody's part at least 0.6; Baroque a third; followed over 2 s. Feeling: the climax, the
      // level, a note higher or louder than the part's recent ones up; a phrase's end and beginning down; and a slow drift.
      if (cued && xi && (std::strcmp(xi->name, "cello") == 0 || std::strcmp(xi->name, "contrabass") == 0)) {
        double with[16] = {}, others = 0;
        for (const N& y : ns) {
          if (y.on >= x.off) break;
          if (y.ch != x.ch) with[y.ch & 15] += std::max(0.0, std::min(x.off, y.off) - std::max(x.on, y.on));
        }
        for (double w : with) others += std::min(1.0, w / std::max(1e-3, len));
        double e = 1 / (1 + others * others);
        if (c.v[kCueMelody] > 0.5f) e = std::max(e, 0.6);
        if (c.v[kCueEra] == 1) e /= 3;
        Exposure& p = exposure[x.ch & 15];
        const bool first = p.on < -1e8;
        const double dt = first ? 0.0 : std::max(0.0, x.on - p.on);
        if (first) p.e = e, p.vel = x.vel, p.key = x.key;
        p.e += (e - p.e) * (1 - std::exp(-dt / 2.0));
        const double louder = std::tanh((x.vel - p.vel) / 16.0), upper = std::tanh((x.key - p.key) / 7.0), k = 1 - std::exp(-(dt + 0.1) / 6.0);
        p.vel += (x.vel - p.vel) * k, p.key += (x.key - p.key) * k;
        double drift = 0;
        const double tau[3] = {1, 4, 16};
        for (int q = 0; q < 3; ++q) {
          const double a = first ? 0.0 : std::exp(-dt / tau[q]);
          p.drift[q] = a * p.drift[q] + std::sqrt(1 - a * a) * p.rng.sym();  // (each of variance 1/3, their sum of 1)
          drift += p.drift[q];
        }
        p.on = x.on;
        const double f = 0.6 * (c.v[kCueClimax] > 0.5f) - 0.5 * (c.v[kCuePhraseEnd] > 0.5f) - 0.2 * (c.v[kCuePhraseStart] > 0.5f) +
                         (c.v[kCueLevel] - 0.5) + 0.4 * louder + 0.4 * upper + 0.35 * drift;
        c.v[kCueExposed] = float(p.e);
        c.v[kCueFeeling] = float(1.2 * std::tanh(f / 1.2));
        static const bool kSayExposed = knob("PJ_VIB_EXPOSED_LOG", 0) > 0;
        if (kSayExposed) std::fprintf(stderr, "  exposed: %7.2f s  %-10s ch %2d key %3d  %4.1f s long: %.2f, feeling %+.2f\n", x.on, xi->name, x.ch + 1, x.key, len, p.e, c.v[kCueFeeling]);
        if (p.e > 0.5) ++vibExposed;
      }
      // A slur's longer, high note on a flute (the owner, 2026-12-01: its vibrato begins an eighth of the way
      // into the note if it begins on the bar's first beat, else three or five eighths in, the later the lower
      // it lies under the recent top). In a slur: slurred or semi-slurred
      // into, or begun with the tongue and slurred on. Longer: 0.5 s, and 1.5 x the shorter neighbour it is bound to; high: within
      // an octave under the part's highest note of the last PJ_VIB_SLUR_BACK bars (4), and at or above the
      // middle of that time's range. Three eighths to within PJ_VIB_SLUR_NEAR semitones (3) of that top, else five.
      // PJ_VIB_SLUR=0: not.
      {
        static const bool kSlurVib = knob("PJ_VIB_SLUR", 1) > 0;
        static const double kBack = knob("PJ_VIB_SLUR_BACK", 4), kNear = knob("PJ_VIB_SLUR_NEAR", 3);
        auto bound = [&](int q) {  // (slurred or semi-slurred from the note before it)
          if (q < 0 || ns[q].cue < 0 || ns[q].cue >= int(dir.cues.size())) return false;
          const int j = int(std::lround(dir.cues[ns[q].cue].v[kCueJoin]));
          return j == 1 || j == 2;
        };
        // (in a slur: led into, or leading on; longer than the note it is slurred to, on either side)
        const bool in = pvk >= 0 && bound(int(k)), on2 = nx >= 0 && bound(nx);
        const double other = std::max(in ? x.on - ns[pvk].on : 0.0, on2 ? ns[nx].off - ns[nx].on : 0.0);
        const bool flute = xi && (xi->kind == Kind::kFlute || xi->kind == Kind::kDuct || xi->kind == Kind::kEndBlown);
        if (kSlurVib && cued && flute && line && (in || on2) && len >= 0.5 && len >= 1.5 * (in && on2 ? std::min(x.on - ns[pvk].on, ns[nx].off - ns[nx].on) : other) &&
            (c.v[kCueVibDepth] > 0 || c.v[kCueVibNear] > 0)) {
          const long bar = barOf(x.on);
          int top = x.key, low = x.key;
          for (int q = prevOf[k]; q >= 0 && barOf(ns[q].on) > bar - long(kBack); q = prevOf[q]) {
            top = std::max(top, ns[q].key);
            low = std::min(low, ns[q].key);
          }
          if (top - x.key < 12 && 2 * x.key >= top + low) {
            const double pos = barPos(x.on);  // (quarters into its bar)
            const bool first = pos < 0.15 || pos > vibBpb - 0.06;
            const double part = first ? 0.125 : top - x.key <= kNear ? 0.375 : 0.625;
            if (c.v[kCueVibDepth] <= 0) c.v[kCueVibDepth] = c.v[kCueVibWould];
            c.v[kCueVibDelay] = float(part * len);
            ++vibSlur[first ? 0 : part < 0.5 ? 1 : 2];
            static const bool kSay3 = knob("PJ_VIB_PLACE_LOG", 0) > 0;
            if (kSay3) std::fprintf(stderr, "  vibrato: %7.2f s  %-14s ch %2d  %4.1f s long: a slur's long high note (key %d, the recent top %d, beat %.2f): from %.3f of it\n",
                                    x.on, xi->name, x.ch + 1, len, x.key, top, pos + 1, part);
          }
        }
      }
      {
        static const bool kPlace2 = knob("PJ_VIB_PLACE", 1) > 0;
        static const double kSave = std::clamp(knob("PJ_VIB_SAVE", 0.5), 0.0, 1.0), kSaveFrom = knob("PJ_VIB_SAVE_FROM", 1.0);
        if (kPlace2 && cued && c.v[kCueVibDepth] > 0 && line && len >= kSaveFrom && kSave < 1) {
          const long bar = barOf(x.on);
          auto tops = [&](int q) { return ns[q].key > x.key && ns[q].off - ns[q].on >= 0.95 * len; };
          bool higher2 = false;
          for (int q = prevOf[k]; q >= 0 && !higher2 && barOf(ns[q].on) == bar; q = prevOf[q]) higher2 = tops(q);
          for (int q = nextOf[k]; q >= 0 && !higher2 && barOf(ns[q].on) <= bar + 1; q = nextOf[q]) higher2 = tops(q);
          if (higher2) {
            c.v[kCueVibDepth] = float(c.v[kCueVibDepth] * kSave);
            ++vibSaved;
            static const bool kSay2 = knob("PJ_VIB_PLACE_LOG", 0) > 0;
            if (kSay2) std::fprintf(stderr, "  vibrato: %7.2f s  %-14s ch %2d  %4.1f s long: saved for a higher note near it\n", x.on, x.inst ? x.inst->name : "?", x.ch + 1, len);
          }
        }
      }
      // (the part's time without vibrato: this note's, unless its vibrato comes in: 0.2 s past its beginning)
      if (cued) {
        if (c.v[kCueVibDepth] > 0 && len > c.v[kCueVibDelay] + 0.2) vibDry[x.ch] = 0;
        else vibDry[x.ch] += std::max(0.0, x.off - std::max(x.on, vibDryEnd[x.ch]));
        vibDryEnd[x.ch] = std::max(vibDryEnd[x.ch], x.off);
      }
      // The other winds' and the strings' long notes (not the pan flute's, the bottles': their player
      // shapes its own), through the part's level, as the director's swells come (src/longnote.h).
      {
        const Instrument* wi = x.inst;
        const bool wind = wi && (wi->kind == Kind::kFlute || wi->kind == Kind::kDuct || wi->kind == Kind::kEndBlown || wi->reed() || wi->lip()) &&
                          std::strcmp(wi->family, "bagpipe") != 0 && !(wi->design && wi->design->pipes);
        if (wind || (wi && bowedBass(*wi))) {
          const LongShape sh = longShape(c, kOwnExp, kOwnCresc, kOwnDecr, 0.9, c.v[kCuePhraseEnd] > 0.5f && c.v[kCuePhraseEnd] < 1.5f, ownRng.uniform());
          if (!dir.lined[x.ch] && sh.on && (sh.exp > 0.005 || sh.cresc > 0.005 || sh.decr > 0.005)) {
            auto& oc = ownLevel[x.ch];
            const double vd = c.v[kCueVibDepth] > 0 ? c.v[kCueVibDelay] : 1e9;  // (the vibrato's coming in: eases the sinking)
            double sink = 0;
            oc.push_back({x.on, 0.0f});
            for (double t = 0.05; t < len; t += 0.05) oc.push_back({x.on + t, float(longShapeAt(sh, t, 0.05, longSmooth(vd, vd + 0.4, t), sink))});
            oc.push_back({x.off + 0.06, 0.0f});
            ++shaped;
          }
        }
      }
    }
    if (held) std::fprintf(stderr, "  (long last notes of a solo line, the band playing on: %d held to their end, with vibrato)\n", held);
    if (shaped) std::fprintf(stderr, "  (long notes of the winds' and strings' lines shaped by their players: %d)\n", shaped);
    if (vibHalf + vibEarly + vibPlain + vibBegun + vibAcc + vibSurfaced + vibSaved)
      std::fprintf(stderr, "  (vibrato placed: long notes at a phrase's end, climax or turn: %d from half way, %d earlier under what sounds above, %d plain; "
                   "%d beginning a phrase; accompanying notes narrower: %d, of them plain %d; short notes given it after a long time without: %d; "
                   "saved for a higher note near them: %d)\n",
                   vibHalf, vibEarly, vibPlain, vibBegun, vibAcc, vibAccPlain, vibSurfaced, vibSaved);
    if (vibExposed > 0) std::fprintf(stderr, "  (%d cello or double bass notes heard more alone than not: a soloist's vibrato wider and more varied)\n", vibExposed);
    if (bowParts >= 2) std::fprintf(stderr, "  (the bowed ensemble's vibratos blended: %d long notes held together eased)\n", vibBlended);
    if (vibSlur[0] + vibSlur[1] + vibSlur[2])
      std::fprintf(stderr, "  (a slur's long high note: the vibrato from 1/8 of it on a first beat: %d, from 3/8: %d, from 5/8: %d)\n", vibSlur[0], vibSlur[1], vibSlur[2]);
    for (auto& oc : ownLevel) std::stable_sort(oc.begin(), oc.end());
    if (dir.lines) {  // (no sinking while a vibrato waits or comes in: Lines.md 5.2)
      std::vector<VibHold> vh[16];
      std::map<int, size_t> down;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (ch == 9 || (kind != 0x90 && kind != 0x80) || !dir.lined[ch]) continue;
        auto it = down.find(ch * 128 + e.a);
        if (it != down.end()) { vh[ch][it->second].off = e.t; down.erase(it); }
        if (kind == 0x90 && e.b > 0 && e.cue >= 0 && e.cue < int(dir.cues.size())) {
          const float* v = dir.cues[e.cue].v;
          down[ch * 128 + e.a] = vh[ch].size();
          vh[ch].push_back({e.t, e.t, v[kCueVibDepth] > 0.05f ? double(v[kCueVibDelay]) : -1.0, 5.0 * std::max(0.5f, v[kCueVibRate])});
        }
      }
      if (std::getenv("PJ_LINE_LOG")) for (int ch = 0; ch < 16; ++ch) if (dir.lined[ch]) { int vb = 0; for (const VibHold& v : vh[ch]) vb += v.delay >= 0; std::fprintf(stderr, "  (line ch %d: %zu points, %zu notes, %d with vibrato)\n", ch + 1, dirLevel[ch].size(), vh[ch].size(), vb); }
      int held = 0;
      for (int ch = 0; ch < 16; ++ch)
        if (dir.lined[ch] && dirLevel[ch].size() > 2) held += holdUnderVibrato(dirLevel[ch], vh[ch], 0.02);
      std::fprintf(stderr, "  (volume lines: %d notes' level kept from sinking while their vibrato came in)\n", held);
      if (std::getenv("PJ_LINE_PLANONLY")) {
        std::exit(0);
      }
    }
  }
  // The zahfa (src/zahfa.h): in a maqam, the slides of the parts that play a line on what can slide. A
  // bowed string's, a voice's, a synth's are the wheel's turns (a channel with its own is left
  // alone); a wind's a cue to its player, and the note before held into it. The note a slide
  // settles on: the hazzah.
  if (tunedToMaqam() && dir.maqam.tonic >= 0 && !dir.maqam.maqam.empty()) {
    struct Ln { SlideNote n; size_t on, off; double range = -1; };  // (range: the file's wheel's at the note, cents)
    std::vector<Ln> line[16];
    std::map<int, std::pair<size_t, int>> open;  // channel * 128 + key -> its on (event), its place in the line
    bool wheel[16] = {};
    int pr[16] = {}, over[16] = {};
    BendRanges br;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      br.see(e);
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind == 0xe0) wheel[ch] = true;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      auto it = open.find(ch * 128 + e.a);
      if (it != open.end()) {
        Ln& l = line[ch][it->second.second];
        l.off = i;
        l.n.off = e.t;
        open.erase(it);
      }
      if (kind == 0x90 && e.b > 0 && !e.skip) {
        Ln l{{e.t, e.t + 0.1, e.a, {}}, i, i, br.cents[ch]};
        if (const Instrument* in = forProgram(pr[ch]))
          l.n.means = slideMeans(in->name, (in->kind == Kind::kFlute || in->kind == Kind::kDuct || in->kind == Kind::kEndBlown || in->reed() || in->lip()) &&
                                               in->design && !in->design->pipes && std::strcmp(in->family, "bagpipe") != 0, in->circuit());
        open[ch * 128 + e.a] = {i, int(line[ch].size())};
        line[ch].push_back(l);
      }
    }
    int zahfas = 0, tawirs = 0, cadences = 0;
    std::vector<Event> turns;
    for (int ch = 0; ch < 16; ++ch) {
      std::vector<SlideNote> ln;
      double end = -1e9, keys = 0;
      for (const Ln& l : line[ch]) {
        ln.push_back(l.n);
        over[ch] += l.n.on < end - 0.05;
        end = std::max(end, l.n.off);
        keys += l.n.key;
      }
      if (ln.size() < 8 || over[ch] > 0.15 * double(ln.size()) || keys / double(ln.size()) < 45) continue;
      for (const Slide& s : planSlides(ln, dir.maqam.tonic, unsigned(ch))) {
        const Ln& a = line[ch][s.note];
        Event& on = song.ev[a.on];
        if (s.kind == Slide::kTawir) {
          if (wheel[ch]) continue;
          ++tawirs;
        } else {
          const Ln& b = line[ch][s.note + 1];
          Event& to = song.ev[b.on];
          const bool own = to.cue >= 0 && to.cue < int(dir.cues.size());
          if (a.n.means.wind) {
            if (!own || a.off == a.on) continue;
            dir.cues[to.cue].v[kCueSlide] = float(s.t1 - s.t0);
            song.ev[a.off].t = std::max(song.ev[a.off].t, to.t + 0.03);
          } else if (wheel[ch]) {
            continue;
          }
          if (own) {
            float* v = dir.cues[to.cue].v;
            v[kCueVibDepth] = std::max(1.0f, v[kCueVibDepth]) * 1.3f;
            v[kCueVibDelay] = 0.12f;
            v[kCueVibRate] *= 0.85f;
          }
          ++zahfas;
          cadences += s.cadence;
          if (a.n.means.wind) continue;
        }
        // (the wheel's full turn: the file's range where it set one, the instrument's own otherwise)
        const double own = s.cents > 0 ? a.n.means.up : a.n.means.down;
        const double full = own > 0 && a.range > 0 ? a.range : own;
        auto turn = [&](double t, double share) {
          const int w = std::clamp(8192 + int(std::lround(8192 * share * s.cents / full)), 0, 16383);
          Event e = on;
          e.t = t;
          e.status = uint8_t(0xe0 | ch);
          e.a = uint8_t(w & 127);
          e.b = uint8_t(w >> 7);
          e.cue = -1;
          e.skip = false;
          turns.push_back(e);
        };
        for (double t = s.t0; t < s.t1; t += 0.008) turn(t, s.at(t));
        turn(s.t1, s.at(s.t1));
        if (s.kind == Slide::kZahfa) turn(std::max(s.t1 + 0.0005, line[ch][s.note + 1].n.on - 0.0005), 0);  // (let go as the next note takes the pitch)
      }
    }
    song.ev.insert(song.ev.end(), turns.begin(), turns.end());
    std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
    std::fprintf(stderr, "  (the maqam's slides: %d zahfa, %d of them down into the tonic at a phrase's end; %d ta'wir)\n", zahfas, cadences, tawirs);
  }
  // A raga's sitar (PJ_SITAR_RAGA, 1; 0: every note a plain stroke): its left hand (sitarStrokes, src/sing_hindustani.h).
  // The notes one stroke carries are one note-on at the fret, the wheel the string's pull. A channel with its own
  // wheel, or one that is no line, is left alone.
  if (static const bool kHand = knob("PJ_SITAR_RAGA", 1) > 0; kHand && hindustaniPiece().on) {
    std::vector<SungNote> line[16];
    std::vector<std::pair<size_t, size_t>> at[16];  // (its on, its off; events)
    std::map<int, size_t> open;                     // channel * 128 + key -> its place in the line
    bool wheel[16] = {};
    int pr[16] = {};
    BendRanges br;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      br.see(e);
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind == 0xe0) wheel[ch] |= (e.b << 7 | e.a) != 8192;
      if (ch == 9 || e.skip || (kind != 0x90 && kind != 0x80)) continue;
      if (auto it = open.find(ch * 128 + e.a); it != open.end()) {
        line[ch][it->second].off = e.t;
        at[ch][it->second].second = i;
        open.erase(it);
      }
      if (kind != 0x90 || e.b == 0) continue;
      const Instrument* in = forProgram(pr[ch]);
      if (!in || std::strcmp(in->name, "sitar") != 0) continue;
      SungNote n;
      n.on = n.off = e.t, n.key = e.a, n.vel = e.b;
      open[ch * 128 + e.a] = line[ch].size();
      line[ch].push_back(n);
      at[ch].push_back({i, i});
    }
    std::vector<Event> turns;
    for (int ch = 0; ch < 16; ++ch) {
      std::vector<SungNote>& ln = line[ch];
      if (ln.empty() || wheel[ch]) continue;
      size_t over = 0;
      for (size_t k = 0; k + 1 < ln.size(); ++k) over += ln[k].off > ln[k + 1].on + 0.05;
      if (double(over) > 0.15 * double(ln.size())) continue;
      // (one line: a note is let go as the next begins; a short gap is the next stroke's, the string sounds through it)
      for (size_t k = 0; k + 1 < ln.size(); ++k)
        if (ln[k].off > ln[k + 1].on - 0.15) ln[k].off = ln[k + 1].on;
      const double full = br.cents[ch] > 0 ? br.cents[ch] : 500.0;
      const std::vector<SitarStroke> strokes = sitarStrokes(ln, 37 + sitarTuning().shift, std::min(full, 500.0), uint32_t(ch));
      int pulled = 0;
      for (const SitarStroke& s : strokes) {
        const auto [on, off] = at[ch][size_t(s.first)];
        const auto [lastOn, lastOff] = at[ch][size_t(s.last)];
        if (off == on || lastOff == lastOn) continue;  // (never let go)
        const bool more = size_t(s.last) + 1 < ln.size();
        const double end = more ? std::min(std::max(song.ev[lastOff].t, song.ev[on].t + 0.01), ln[size_t(s.last) + 1].on - 0.001) : song.ev[lastOff].t;
        for (int k = s.first + 1; k <= s.last; ++k) song.ev[at[ch][size_t(k)].first].skip = song.ev[at[ch][size_t(k)].second].skip = true;
        song.ev[on].a = song.ev[off].a = uint8_t(s.fret);
        song.ev[off].t = std::max(end, song.ev[on].t + 0.001);
        auto turn = [&](double t, double cents) {
          const int w = std::clamp(8192 + int(std::lround(8192 * cents / full)), 0, 16383);
          Event e = song.ev[on];
          e.t = t, e.status = uint8_t(0xe0 | ch), e.a = uint8_t(w & 127), e.b = uint8_t(w >> 7);
          e.cue = e.lyric = -1;
          turns.push_back(e);
        };
        pulled += !s.pull.empty();
        turn(song.ev[on].t, s.pull.empty() ? 0.0 : s.pull.front().second);
        for (size_t k = 1; k < s.pull.size(); ++k) turn(s.pull[k].first, s.pull[k].second);
      }
      if (!strokes.empty())
        std::fprintf(stderr, "  (the sitar's left hand, channel %d: %zu notes on %zu strokes, %d of them pulled)\n", ch + 1, ln.size(), strokes.size(), pulled);
    }
    if (!turns.empty()) {  // (a stroke's own pull before its note-on)
      turns.insert(turns.end(), song.ev.begin(), song.ev.end());
      song.ev = std::move(turns);
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
    }
  }
  // The vibrato in Arabic and Middle Eastern music (the owner's notes, 2026-11-29): an ornament for chosen notes, not a
  // colour on every one. A line's note has it at a phrase's end, on a peak (the highest note of the
  // two seconds about it), the longest within three seconds, or where a slide settled (the hazzah, above): slower and wider on
  // strings and voices, coming in after a third of the note; on a neutral degree half as wide (a
  // wide one blurs which degree it is). Every other note plain, but the very long (1.2 s), a trace at their end.
  if (static const double kVib = knob("PJ_MAQAM_VIB", 1); dir.iqa.on && kVib > 0) {
    struct Vn { size_t on; double t0, t1; int key, ch; };
    std::vector<Vn> vn;
    std::map<int, size_t> open;
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      if (auto it = open.find(ch * 128 + e.a); it != open.end()) { vn[it->second].t1 = e.t; open.erase(it); }
      if (kind == 0x90 && e.b > 0 && !e.skip) {
        const Instrument* in = forProgram(pr[ch]);
        const bool sings = in && (in->kind == Kind::kFlute || in->kind == Kind::kDuct || in->kind == Kind::kEndBlown || in->reed() || in->lip() ||
                                  bowedBass(*in) || choirInstrument(*in));
        if (!sings || e.cue < 0 || e.cue >= int(dir.cues.size())) continue;
        open[ch * 128 + e.a] = vn.size();
        vn.push_back({i, e.t, e.t + 0.1, e.a, ch});
      }
    }
    int chosen = 0, plain = 0;
    std::vector<std::vector<size_t>> by(16);
    for (size_t k = 0; k < vn.size(); ++k) by[vn[k].ch].push_back(k);
    for (const std::vector<size_t>& l : by)
      for (size_t q = 0; q < l.size(); ++q) {
        const Vn& x = vn[l[q]];
        const double len = x.t1 - x.t0;
        bool peak = true, longest = true;
        for (size_t j = q; j-- > 0 && vn[l[j]].t0 > x.t0 - 3;) {
          if (vn[l[j]].t0 > x.t0 - 2) peak &= vn[l[j]].key < x.key;
          longest &= vn[l[j]].t1 - vn[l[j]].t0 < len;
        }
        for (size_t j = q + 1; j < l.size() && vn[l[j]].t0 < x.t0 + 3; ++j) {
          if (vn[l[j]].t0 < x.t0 + 2) peak &= vn[l[j]].key <= x.key;
          longest &= vn[l[j]].t1 - vn[l[j]].t0 <= len;
        }
        float* v = dir.cues[song.ev[x.on].cue].v;
        if (v[kCueVibDepth] > 1 && v[kCueVibDelay] == 0.12f) { ++chosen; continue; }  // (the hazzah)
        const bool end = v[kCuePhraseEnd] > 0.5f;
        const double neutral = std::fabs(keyCents(x.key)) >= 35 ? 0.5 : 1.0;
        if (len >= 0.4 && (end || peak || longest)) {
          v[kCueVibDepth] = float(std::max(1.0f, v[kCueVibDepth]) * (1 + 0.25 * kVib) * neutral);
          v[kCueVibDelay] = float(std::max(0.15, 0.33 * len));
          v[kCueVibRate] = float((v[kCueVibRate] > 0 ? v[kCueVibRate] : 1) * (1 - 0.12 * kVib));
          ++chosen;
        } else if (len >= 1.2) {
          v[kCueVibDepth] = float(0.35 * neutral);
          v[kCueVibDelay] = float(0.6 * len);
          ++chosen;
        } else {
          v[kCueVibDepth] = 0;
          ++plain;
        }
      }
    if (chosen + plain) std::fprintf(stderr, "  (the vibrato an ornament: on %d notes, %d plain)\n", chosen, plain);
  }
  // The iqa's strokes brought out (src/iqa.h) on what has no stroke of its own for them: the clap, the
  // kick, the surdo, the toms, the snare, the hi-hat, the shakers, the bells, the triangle,
  // the castanets: the first dum 3 dB up, a dum 2, a tek 1.5 (a low drum's dums, a high voice's
  // teks; a time-keeper leans on both by half), what falls between 3 dB down. A part
  // whose own velocities vary keeps its accents, with 40 % of this. (The hand drums and the riqq choose strokes.)
  if (dir.iqa.n > 0 && knob("PJ_IQA_LEAN", 1) > 0) {
    std::map<int, std::map<int, int>> vel;
    bool congas = false;
    for (const Event& e : song.ev)
      if (e.status == 0x99 && e.b > 0) { ++vel[e.a][e.b]; congas |= e.a >= 62 && e.a <= 64; }
    const double kLean = knob("PJ_IQA_LEAN", 1);
    int leaned = 0;
    // (the hand drums' ghosts into a tek or a dum a few ms early, a forward-leaning dum too and lighter: Iqa::lean)
    for (Event& e : song.ev) {
      if (e.status != 0x99 || e.b == 0 || e.skip || e.a < 60 || e.a > 64) continue;
      const double q = double(e.tick) / song.div, ln = dir.iqa.lean(q);
      if (ln == 0) continue;
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= e.t) len = x.len;
      e.t = std::max(0.0, e.t - kLean * ln * len);
      if (dir.iqa.stroke(q) == 'd') e.b = uint8_t(std::max(1.0, e.b * (1 - 0.14 * std::min(1.0, kLean))));
    }
    std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
    for (Event& e : song.ev) {
      if (e.status != 0x99 || e.b == 0 || e.skip || e.a == 54 || (e.a >= 60 && e.a <= 64) || e.a == 69) continue;
      if (e.a == 49 || e.a == 52 || e.a == 55 || e.a == 57) continue;  // (a crash is where it is)
      std::vector<int> c;
      int all = 0, top = 0;
      for (const auto& [v, k] : vel[e.a]) { c.push_back(k); all += k; }
      std::sort(c.rbegin(), c.rend());
      for (size_t i = 0; i < c.size() && i < 3; ++i) top += c[i];
      const double own = top >= 0.8 * all ? 1.0 : 0.4;
      bool first = false;
      const Iqa::Role role = dir.iqa.at(double(e.tick) / song.div, &first);
      const int side = iqaSide(e.a, congas);
      double db = role == Iqa::kDum ? (first ? 3 : 2) : role == Iqa::kTek ? 1.5 : -3;
      if (role == Iqa::kDum && side <= 0) db *= 0.5;
      if (role == Iqa::kTek && side >= 0) db *= 0.5;
      e.b = uint8_t(std::clamp(int(std::lround(e.b * std::pow(10.0, kLean * own * db / 33.3))), 1, 127));
      ++leaned;
    }
    // (an additive bar's bassist agrees with the drummer where the groups begin: 1.5 dB up on the first, 1 on the others, 1.5 down between)
    int pgB[16] = {};
    for (Event& e : song.ev) {
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) pgB[ch] = e.a;
      if (!dir.iqa.metre || (e.status & 0xf0) != 0x90 || e.b == 0 || e.skip || ch == 9 || pgB[ch] < 32 || pgB[ch] > 39) continue;
      bool first = false;
      const Iqa::Role role = dir.iqa.at(double(e.tick) / song.div, &first);
      const double db = (role == Iqa::kBetween ? -1.5 : first ? 1.5 : 1.0) * (wroteAlike[ch] ? 1.0 : 0.4);
      e.b = uint8_t(std::clamp(int(std::lround(e.b * std::pow(10.0, kLean * db / 33.3))), 1, 127));
      ++leaned;
    }
    std::fprintf(stderr, dir.iqa.metre ? "  (%s's groups brought out on %d strokes)\n" : "  (%s's dums and teks brought out on %d strokes)\n", dir.iqa.name, leaned);
  }
  // A conga's or a bongo's part written all at one velocity: the bar's accents and the tumbao's slap (planHandAccents; PJ_HAND_ACCENTS).
  if (static const double kHands = std::clamp(knob("PJ_HAND_ACCENTS", 1), 0.0, 1.5); kHands > 0 && dir.iqa.n <= 0 && !dir.iqa.on) {
    std::vector<CongaStroke> st;
    std::vector<size_t> at;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      if (e.status != 0x99 || e.b == 0 || e.skip || e.a < 60 || e.a > 64) continue;
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= e.t || &x == &song.tempo.front()) len = x.len;
      st.push_back({double(e.tick) / song.div, 60 / std::max(len, 1e-3), e.a, e.b});
      at.push_back(i);
    }
    std::string said;
    const std::vector<CongaAccent> ac = planHandAccents(st, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, kHands, &said);
    for (size_t j = 0; j < ac.size(); ++j) song.ev[at[j]].b = uint8_t(ac[j].velocity), song.ev[at[j]].slap = int8_t(ac[j].slap);
    if (!ac.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
  }
  // The two dums that close a cycle or a phrase (the owner's notes, 2026-11-29; research/maqam.md): the first the anchor, open, 3 ms
  // behind; the second the pickup into the next first beat, 22 % softer (PJ_IQA_PICKUP, 0.78), 2 % of a quarter early
  // (5 .. 15 ms; PJ_IQA_PUSH), held tighter. Before a stop (nothing for a bar after) both full and in
  // time, the second choked. Two low strokes a quarter apart or less, no third beside them, the next low
  // stroke the cycle's first (a bar's, if no cycle was made out). A part with velocities of its own has 40 % of it, one
  // off the grid its own times.
  if (static const double kPick = knob("PJ_IQA_PICKUP", 0.78), kPush = knob("PJ_IQA_PUSH", 1); dir.iqa.on && kPick < 1) {
    bool congas = false;
    std::map<int, std::map<int, int>> vel;
    int grid = 0, all = 0;
    for (const Event& e : song.ev)
      if (e.status == 0x99 && e.b > 0) {
        congas |= e.a >= 62 && e.a <= 64;
        ++vel[e.a][e.b];
        const long d = std::max(24, int(song.div)), k = long(e.tick) % d;
        ++all;
        grid += (k * 8) % d == 0 || (k * 12) % d == 0;
      }
    std::vector<size_t> low;  // (the low strokes: a moment's first)
    std::vector<double> any;  // (everybody's onsets)
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
      any.push_back(e.t);
      if (e.status == 0x99 && iqaSide(e.a, congas) == 1) low.push_back(i);
    }
    std::vector<std::pair<double, std::vector<size_t>>> at;  // (beat, its strokes)
    for (size_t i : low) {
      const double b = double(song.ev[i].tick) / song.div;
      if (at.empty() || b - at.back().first > 0.06) at.push_back({b, {}});
      at.back().second.push_back(i);
    }
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto firstOf = [&](double b) {
      if (dir.iqa.n > 0) { bool f = false; return dir.iqa.at(b, &f) == Iqa::kDum && f; }
      const double x = b / bpb;
      return std::fabs(x - std::round(x)) * bpb < 0.06;
    };
    int pairs = 0, stops = 0;
    for (size_t k = 0; k + 1 < at.size(); ++k) {
      const double a0 = at[k].first, b0 = at[k + 1].first, gap = b0 - a0;
      if (gap < 0.2 || gap > 1.05) continue;
      if (k > 0 && a0 - at[k - 1].first < 1.2 * gap) continue;  // (a row of them)
      const bool end = k + 2 >= at.size();
      const double next = end ? b0 + 99 : at[k + 2].first;
      const double tB = song.ev[at[k + 1].second[0]].t;
      const auto nx = std::upper_bound(any.begin(), any.end(), tB + 0.03);
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= tB || &x == &song.tempo.front()) len = x.len;
      const bool stop = nx == any.end() || *nx - tB > bpb * len;
      if (!stop && (next - b0 < 0.9 * gap || next - b0 > 2.1 || !firstOf(next) || firstOf(a0) || firstOf(b0))) continue;
      const bool onGrid = grid >= 0.9 * all;
      int vA = 0;
      for (size_t i : at[k].second) vA = std::max(vA, int(song.ev[i].b));
      if (!stop)
        for (size_t i : at[k].second)
          if (onGrid) song.ev[i].t += 0.003 * kPush;
      for (size_t i : at[k + 1].second) {
        Event& e = song.ev[i];
        std::vector<int> c;
        int n = 0, top = 0;
        for (const auto& [v, m] : vel[e.a]) { c.push_back(m); n += m; }
        std::sort(c.rbegin(), c.rend());
        for (size_t q = 0; q < c.size() && q < 3; ++q) top += c[q];
        const double own = top >= 0.8 * n ? 1.0 : 0.4;
        if (stop) e.b = uint8_t(std::max(int(e.b), int(std::lround(e.b + own * (vA - e.b)))));
        else e.b = uint8_t(std::clamp(int(std::lround(e.b * (1 - own * (1 - kPick)))), 1, 127));
        if (!stop && onGrid) e.t = std::max(0.0, e.t - kPush * std::clamp(0.02 * len, 0.005, 0.015));
        e.tight = stop ? 1.0f : 0.35f;
      }
      ++(stop ? stops : pairs);
    }
    if (pairs || stops) {
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
      std::fprintf(stderr, "  (the closing dums: %d pairs, the second softer, early and tighter; %d stops, both full, the second choked)\n", pairs, stops);
    }
  }
  // A cymbal's swell written out as fast strokes on a crash: six or more under 0.13 s apart, rising or soft, are a roll with two yarn
  // mallets, its level a line (each stroke the mean of five). Hard and even they stay the sticks'. PJ_CYM_ROLLS 0: always the sticks'.
  if (static const bool kRolls = knob("PJ_CYM_ROLLS", 1) > 0; kRolls && kitOf(0) != Kit::kBrush) {
    int swells = 0;
    for (int key : {49, 55, 57}) {
      std::vector<size_t> run;
      const auto close = [&] {
        const size_t n = run.size();
        if (n >= 6) {
          std::vector<int> v;
          double mean = 0;
          for (size_t i : run) v.push_back(song.ev[i].b), mean += double(song.ev[i].b) / n;
          const double from = (v[0] + v[1]) / 2.0, to = (v[n - 2] + v[n - 1]) / 2.0;
          if (to >= from + 10 || mean < 80) {
            for (size_t j = 0; j < n; ++j) {
              const size_t w = std::min({size_t(2), j, n - 1 - j});
              double sum = 0;
              for (size_t k = j - w; k <= j + w; ++k) sum += v[k];
              song.ev[run[j]].b = uint8_t(std::clamp(int(std::lround(sum / double(2 * w + 1))), 1, 127));
              song.ev[run[j]].cymRoll = true;
            }
            ++swells;
          }
        }
        run.clear();
      };
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        if (e.status != 0x99 || e.b == 0 || e.skip || e.a != key) continue;
        if (!run.empty() && e.t - song.ev[run.back()].t > 0.13) close();
        // (the crash the swell leads to is the stick's: far over the stroke before it)
        if (run.size() >= 6 && e.b >= song.ev[run.back()].b + 12) { close(); continue; }
        run.push_back(i);
      }
      close();
    }
    if (swells > 0) std::fprintf(stderr, "  (%d swell%s on the cymbals with two mallets)\n", swells, swells == 1 ? "" : "s");
  }
  // The hi-hat's foot (src/hatplan.h, Hihat.md 7): the file's open strokes opened as far as the foot has time
  // for, less under a quiet band; the closed ones looser in a rock or pop piece's loud bars. A file that
  // moves the foot itself (CC 4 on the drum channel) as it says. PJ_HH_HALF=0: as written.
  {
    bool fileFoot = false;
    for (const Event& e : song.ev) fileFoot |= e.status == 0xb9 && e.a == 4;
    if (!fileFoot) {
      std::vector<DrumPlanNote> notes;
      std::vector<size_t> at;
      int pr[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pr[ch] = e.a;
        if (kind != 0x90 || e.b == 0 || e.skip) continue;
        notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
        if (ch == 9 && (e.a == 42 || e.a == 46)) at.push_back(i);
      }
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      HatSetup hs;
      hs.jazz = jazzTime || dir.jazz;
      hs.rock = ampedPiece();
      hs.pop = popPiece();
      hs.brushes = kitOf(pr[9]) == Kit::kBrush;
      hs.bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      std::string said;
      const std::vector<double> foot = planHats(notes, tm, hs, &said);
      setHatAccentShoulder(hs.rock);  // (rock, funk, blues: the hat's accents on the stick's shoulder: src/hihatinst.h)
      for (size_t j = 0; j < at.size() && j < foot.size(); ++j) song.ev[at[j]].hat = float(foot[j]);
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
  }
  // The charrasca (the owner, 2026-11-30: a file types a scraper on the triangle, GM having no metal one; "the triangle
  // could be removed when charrasca is playing"): a Latin piece, by a word in its name or by all six kinds of Latin
  // percussion in its drum part, whose triangle keeps a pattern (32 strokes or more, two or more in 70 % of the
  // bars it plays in). Every triangle stroke becomes a scrape of a metal scraper in the hand's cycle of three
  // (up, down, down winding down); in a bar with the file's own guiro the triangle stays. PJ_CHARRASCA 1, 2: both in parallel, 0: not.
  // The charleo (src/bars.cc): a Guatemalan or Mexican piece's marimba buzzes, its membranes on (the marimba
  // de chonta, a concert marimba, a Latin-jazz vibes-and-marimba line: clean). By a word in its name or its parts'.
  {
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    const char* named = nullptr;
    for (const char* w : {"guatemal", "chapin", "chiapa", "quetzal", "zapateado", "tehuan", "sandunga", "huapango", "mexic",
                          "jarabe", "llorona", "tecomate", "la negra"})
      if (words.find(std::string(" ") + w) != std::string::npos) named = w;
    charleoPlays() = named != nullptr;
    if (named && knob("PJ_CHARLEO", -1) != 0)
      std::fprintf(stderr, "  (the marimba's charleo: \"%s\" in its name)\n", named);
    // The siku (OrchestraReview, the siku player: "where is my partner?"): an Andean piece's pan flute is two
    // rows, ira and arca, the scale's steps alternating between them, so that two players hocket one melody, each
    // breathing between its own notes. By a word in its name or its parts' (PJ_SIKU 1: always, 0: never). Each pan
    // flute channel's notes on every other step of the scale (the relative major's, counted up from its tonic
    // without a break: 7 steps an octave, so the rows alternate over the octaves too; a note off the row goes
    // with the pipe it is tilted on, the step above) move to a free channel, the arca's, with the channel's
    // controllers, program and bends copied; the director's cues ride with the notes (one melody, two mouths).
    {
      const char* andean = nullptr;
      for (const char* w : {"siku", "sikuri", "zampo", "huayno", "wayno", "altiplano", "andes", "andean", "andin", "bolivia", "peru",
                            "puno", "titicaca", "carnavalito", "kantu", "condor pasa", "aymara", "quechua", "tinku", "saya "})
        if (words.find(std::string(" ") + w) != std::string::npos) andean = w;
      const double kSiku = knob("PJ_SIKU", -1);
      sikuPlays() = kSiku > 0 || (kSiku < 0 && andean);
      if (sikuPlays()) {
        int prog[16];
        bool used[16] = {};
        std::fill(prog, prog + 16, -1);
        for (const Event& e : song.ev) {
          const int st = e.status & 0xf0, ch = e.status & 15;
          if (st >= 0x80 && st <= 0xe0) used[ch] = true;
          if (st == 0xc0 && prog[ch] < 0) prog[ch] = e.a;
        }
        static const int kStep[12] = {0, 1, 1, 2, 2, 3, 4, 4, 5, 5, 6, 6};  // (pitch class over the row's tonic -> its step, an off-row note the step above)
        const int row = song.tonic < 0 ? 0 : song.minor ? (song.tonic + 3) % 12 : song.tonic;
        for (int ch = 0; ch < 16; ++ch) {
          if (prog[ch] != 75 || ch == 9) continue;
          int to = -1;
          for (int c = 0; c < 16 && to < 0; ++c) if (!used[c] && c != 9) to = c;
          if (to < 0) { std::fprintf(stderr, "  (the siku: no free channel for channel %d's arca, one row plays it all)\n", ch + 1); continue; }
          used[to] = true;
          std::vector<Event> out;
          out.reserve(song.ev.size() + 64);
          int sounding[128];
          std::fill(sounding, sounding + 128, -1);
          int n[2] = {};
          for (const Event& e : song.ev) {
            const int st = e.status & 0xf0;
            if ((e.status & 15) != ch) { out.push_back(e); continue; }
            if (st == 0x90 && e.b > 0) {
              const int k = e.a - row, step = (k >= 0 ? k / 12 : -((11 - k) / 12)) * 7 + kStep[((k % 12) + 12) % 12];
              const int arca = step % 2 == 0 ? 1 : 0;
              sounding[e.a] = arca;
              ++n[arca];
              Event c = e;
              if (arca) c.status = uint8_t(0x90 | to);
              out.push_back(c);
            } else if (st == 0x80 || (st == 0x90 && e.b == 0)) {
              Event c = e;
              if (sounding[e.a] == 1) c.status = uint8_t((e.status & 0xf0) | to);
              sounding[e.a] = -1;
              out.push_back(c);
            } else if (st == 0xa0) {
              out.push_back(e);
            } else {  // (the channel's controllers, program, pressure and bends: both rows)
              out.push_back(e);
              Event c = e;
              c.status = uint8_t(st | to);
              out.push_back(c);
            }
          }
          song.ev.swap(out);
          std::fprintf(stderr, "  (the siku: \"%s\" in its name; channel %d's pan flute is two rows in hocket, ira %d notes, arca %d on channel %d)\n",
                       andean ? andean : "PJ_SIKU", ch + 1, n[0], n[1], to + 1);
        }
      }
    }
  }
  charrascaPlays() = false;
  charrascaTune() = 0;
  if (const double kCh = knob("PJ_CHARRASCA", 1); kCh > 0) {
    std::vector<size_t> tri;
    std::map<long, int> bars;
    std::set<long> guiroBars;
    int kinds[6] = {};
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto barOf = [&](const Event& e) { return long(std::floor(double(e.tick) / song.div / bpb)); };
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      if (e.status != 0x99 || e.b == 0 || e.skip) continue;
      const int k = e.a;
      const int kind = k >= 60 && k <= 64 ? 0 : k == 65 || k == 66 ? 1 : k == 75 ? 2 : k == 73 || k == 74 ? 3
                       : k == 56 || (k >= kKeyCowbellStroke0 && k < kKeyCowbellStroke0 + 16) || (k >= kKeyCowbellMounted0 && k < kKeyCowbellMounted0 + 16) ? 4
                       : k == 69 || k == 70 ? 5 : -1;
      if (kind >= 0) ++kinds[kind];
      if (kind == 3) guiroBars.insert(barOf(e));
      if (k == 80 || k == 81) { tri.push_back(i); ++bars[barOf(e)]; }
    }
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    const char* named = nullptr;
    for (const char* w : {"cumbia", "porro", "vallenato", "manisero", "peanut vendor", "mariachi", "ranchera", "sonidera", "tejano", "norteno", "merengue", "mexican", "mexico"})
      if (words.find(std::string(" ") + w) != std::string::npos) named = w;
    const int six = int(std::count_if(kinds, kinds + 6, [](int n) { return n >= 16; }));
    const int dense = int(std::count_if(bars.begin(), bars.end(), [](const auto& b) { return b.second >= 2; }));
    if (tri.size() >= 32 && dense >= 0.7 * bars.size() && (named || six == 6)) {
      // The hand's cycle (the owner's recordings): up, longer; down; down winding down; and again. Where the cycle is
      // at each stroke: the cheapest path, an open triangle stroke most likely the up, a muted one the winding
      // down (a file may type the downs open or muted: Omm, OOm); a wait of two strokes' time is the long stroke.
      std::vector<double> gaps;  // (in the score's quarters: a ritardando's waits are not longer strokes)
      for (size_t q = 0; q + 1 < tri.size(); ++q) gaps.push_back((double(song.ev[tri[q + 1]].tick) - double(song.ev[tri[q]].tick)) / song.div);
      std::vector<double> sorted = gaps;
      std::nth_element(sorted.begin(), sorted.begin() + sorted.size() / 2, sorted.end());
      const double unit = std::max(0.05, sorted[sorted.size() / 2]);
      gaps.push_back(4 * unit);
      const size_t n = tri.size();
      auto wait = [&](size_t q) { return q + 1 < n ? song.ev[tri[q + 1]].t - song.ev[tri[q]].t : 1.0; };  // (s)
      std::vector<std::array<double, 3>> cost(n);
      std::vector<std::array<int, 3>> from(n);
      for (size_t q = 0; q < n; ++q) {
        const bool open = song.ev[tri[q]].a == 81;
        const double here[3] = {open ? 0.0 : 2.0, open ? 0.5 : 0.4, open ? 1.0 : 0.0};
        const int step = q == 0 ? 1 : std::clamp(int(std::lround(gaps[q - 1] / unit)), 1, 12);
        for (int r = 0; r < 3; ++r) {
          cost[q][r] = q == 0 ? here[r] + (r ? 0.5 : 0) : 1e9;
          from[q][r] = r;
          if (q > 0)
            for (int p = 0; p < 3; ++p) {
              const bool next = (p + 1) % 3 == r, skipped = step > 1 && (p + step) % 3 == r, fresh = step >= 4 && r == 0;
              const double c = cost[q - 1][p] + here[r] + (next || skipped || fresh ? 0.0 : 1.2);
              if (c < cost[q][r]) { cost[q][r] = c; from[q][r] = p; }
            }
        }
      }
      std::vector<int> role(n);
      role[n - 1] = int(std::min_element(cost[n - 1].begin(), cost[n - 1].end()) - cost[n - 1].begin());
      for (size_t q = n - 1; q > 0; --q) role[q - 1] = from[q][role[q]];
      // (a muted triangle stroke is a soft note, a scrape of the cycle is not: half way to the strokes round it)
      std::vector<Event> add;
      int shorts = 0, longs = 0;
      for (size_t q = 0; q < n; ++q) {
        const Event& e = song.ev[tri[q]];
        if (guiroBars.count(barOf(e))) continue;
        int top = 0;
        for (size_t w = q >= 3 ? q - 3 : 0; w <= std::min(n - 1, q + 3); ++w) top = std::max(top, int(song.ev[tri[w]].b));
        const bool lng = gaps[q] > 1.5 * unit && gaps[q] < 3.5 * unit && wait(q) > 0.26 && wait(q) < 0.8;
        static const int kKey[3] = {1, 0, 2};
        Event x = e;
        x.a = uint8_t(kKeyCharrasca + (lng ? 3 : kKey[role[q]]));
        x.b = uint8_t(std::clamp((int(e.b) + top) / 2, 1, 127));
        x.cue = -1;
        add.push_back(x);
        shorts += role[q] == 2;
        longs += lng;
        x.status = 0x89;
        x.b = 0;
        x.t = e.t + std::min(0.2, 0.9 * wait(q));
        x.tick = e.tick + 1;
        add.push_back(x);
      }
      if (kCh < 2)
        for (size_t i : tri)
          if (!guiroBars.count(barOf(song.ev[i]))) song.ev[i].skip = true;
      if (!add.empty()) {
        charrascaPlays() = true;
        // Its ring tuned to the key the notes are in (a tube of another size): the G of the recordings on one of the degrees
        // the owner heard and liked (2026-12-01; research/scrapers_friction.md 6), the nearest with his order weighed.
        // Not if the key is not clear. PJ_CHARRASCA_TUNE 1, 0: as recorded; PJ_CHARRASCA_DEGREE: semitones over the
        // tonic (any distance, fractions too); PJ_CHARRASCA_SEMIS: by hand.
        static const double kTune = knob("PJ_CHARRASCA_TUNE", 1), kDegree = knob("PJ_CHARRASCA_DEGREE", -1);
        if (kTune > 0 && song.notesTonic >= 0 && song.notesFit >= 0.75 && song.notesLead >= 0.08) {
          const double ring = 69 + 12 * std::log2(kCharrascaRing / 440);
          double to = 99;
          double deg = 0;
          // (the least change of size, with what each degree is worse than the best, in semitones: the owner's order; the
          // tritone as 17/12 in major; in minor 7/5 ("great!"), 9/5, the sixth, 11/5)
          struct Degree { double st, worse; };
          const double t1712 = 12 * std::log2(17.0 / 12), t75 = 12 * std::log2(7.0 / 5), t95 = 12 * std::log2(9.0 / 5);
          std::vector<Degree> degrees = {{9, 0}, {11, 0.5}, {10, 0.5}, {5, 1}, {t1712, 1.5}, {2, 2}};
          if (song.notesMinor) degrees = {{t75, 0}, {t95, 0.75}, {9, 1.5}, {12 * std::log2(11.0 / 10), 1.5}};
          if (kDegree >= 0) degrees = {{kDegree, 0}};
          double least = 1e9;
          for (const Degree& d : degrees) {
            const double st = std::remainder(song.notesTonic + d.st - ring, 12.0), c = std::fabs(st) + d.worse;
            if (c < least) { least = c; to = st; deg = d.st; }
          }
          static const char* kNames[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
          static const char* kDegrees[12] = {"root", "minor second", "second", "minor third", "third", "fourth", "tritone", "fifth", "minor sixth", "sixth", "minor seventh", "seventh"};
          if (kDegree >= 0 || std::fabs(to) <= (song.notesMinor ? 5.1 : 3.5)) {
            charrascaTune() = to;
            std::fprintf(stderr, "  (the charrasca %+.2f semitones: its ring on %s, the %s (%+.0f cents) of %s%s)\n", to, kNames[(song.notesTonic + int(std::lround(deg))) % 12],
                         kDegrees[int(std::lround(deg)) % 12], 100 * (deg - std::lround(deg)), kNames[song.notesTonic], song.notesMinor ? " minor" : "");
          }
        }
        charrascaTune() = knob("PJ_CHARRASCA_SEMIS", charrascaTune());
        song.ev.insert(song.ev.end(), add.begin(), add.end());
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
        std::fprintf(stderr, "  (a charrasca %s the triangle: %zu scrapes, %d winding down, %d long; %s%s)\n", kCh < 2 ? "for" : "along with", add.size() / 2, shorts, longs, named ? "named " : "six kinds of Latin percussion", named ? named : "");
      }
    }
  }
  // A Brazilian piece's triangle that keeps a pattern (EthnicBeats.md): a ganza (the shaker) or a caxixi may be meant, General
  // MIDI having neither. Not the northeast's (baiao, forro, xote, xaxado): there it is a triangle. An open stroke is the
  // push or the gourd, a muted one the pull or the woven side; the hand's way back between two strokes an eighth's
  // pattern apart is heard softly. The ganza, or where metal rings through the piece already (cymbals, hi-hat, bells, vibes: two
  // strokes or more in half of the triangle's bars) the duller caxixi (the owner, 2026-12-01: the ganza liked with the piano alone,
  // the caxixi perhaps in a richer texture with metal in it; the ganza gentler, so for ballads). PJ_BRAZIL_TRIANGLE 3: so; 0: as written; 1 the ganza, 2 the caxixi.
  caxixiPlays() = false;
  if (int kBr = int(knob("PJ_BRAZIL_TRIANGLE", 3)); kBr > 0 && !charrascaPlays()) {
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    auto has = [&](std::initializer_list<const char*> ws) {
      for (const char* w : ws)
        if (words.find(std::string(" ") + w) != std::string::npos) return true;
      return false;
    };
    const bool brazil = has({"bossa", "samba", "jobim", "ipanema", "gilberto", "brazil", "brasil", "choro"});
    const bool northeast = has({"baiao", "forro", "xote", "xaxado"});
    std::vector<size_t> tri;
    std::map<long, int> bars;
    std::map<long, int> ownBars;  // (a bar's maraca, cabasa and shaker strokes of the file's own)
    std::map<long, int> metalBars;  // (a bar's strokes of ringing metal, the triangle's own not counted)
    int prog[16] = {};
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    auto barOf = [&](const Event& e) { return long(std::floor(double(e.tick) / song.div / bpb)); };
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) prog[ch] = e.a;
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
      if (ch != 9) {
        const int p = prog[ch];  // (celesta, glockenspiel, music box, vibraphone; tubular bells; tinkle bell, agogo, steel drums)
        if ((p >= 8 && p <= 11) || p == 14 || (p >= 112 && p <= 114)) ++metalBars[barOf(e)];
        continue;
      }
      // (hi-hats, cymbals, tambourine, cowbell, agogos, jingle and bell)
      for (int k : {42, 44, 46, 49, 51, 52, 53, 54, 55, 56, 57, 59, 67, 68, 83, 84})
        if (e.a == k) ++metalBars[barOf(e)];
      if (e.a >= kKeyCowbellMounted0 && e.a < kKeyCowbellStroke0 + 16) ++metalBars[barOf(e)];
      if (e.a == 69 || e.a == 70 || e.a == 82) ++ownBars[barOf(e)];
      if (e.a == 80 || e.a == 81) { tri.push_back(i); ++bars[barOf(e)]; }
    }
    const int dense = int(std::count_if(bars.begin(), bars.end(), [](const auto& b) { return b.second >= 2; }));
    if (brazil && !northeast && tri.size() >= 32 && dense >= 0.7 * bars.size()) {
      int metal = 0;
      for (const auto& b : bars)
        if (auto m = metalBars.find(b.first); m != metalBars.end() && m->second >= 2) ++metal;
      if (kBr >= 3) kBr = !dir.ballad && 2 * metal >= int(bars.size()) ? 2 : 1;
      std::vector<Event> add;
      int strokes = 0, backs = 0;
      auto put = [&](const Event& from, double t, uint64_t tick, bool open, int velocity, double len) {
        Event x = from;
        x.t = t;
        x.tick = decltype(x.tick)(tick);
        x.a = uint8_t(kBr == 1 ? 82 : kKeyCaxixi + (open ? 0 : 1));
        x.b = uint8_t(std::clamp(velocity, 1, 127));
        x.cue = -1;
        add.push_back(x);
        x.status = 0x89;
        x.b = 0;
        x.t = t + len;
        x.tick = decltype(x.tick)(tick + 1);
        add.push_back(x);
      };
      for (size_t q = 0; q < tri.size(); ++q) {
        Event& e = song.ev[tri[q]];
        if (ownBars[barOf(e)] >= 3) continue;
        put(e, e.t, e.tick, e.a == 81, e.b, 0.08);
        ++strokes;
        if (q + 1 < tri.size()) {  // (a beat's wait: the hand back, on the eighth between)
          const Event& nx = song.ev[tri[q + 1]];
          const double gap = (double(nx.tick) - double(e.tick)) / song.div;
          if (gap > 0.8 && gap < 1.25) {
            put(e, 0.5 * (e.t + nx.t), (uint64_t(e.tick) + uint64_t(nx.tick)) / 2, false, int(std::lround(0.3 * (int(e.b) + int(nx.b)))), 0.06);
            ++backs;
          }
        }
        e.skip = true;
      }
      if (!add.empty()) {
        caxixiPlays() = kBr >= 2;
        song.ev.insert(song.ev.end(), add.begin(), add.end());
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
        std::fprintf(stderr, "  (a %s for the triangle: %d strokes, %d of the hand's way back; ringing metal in %d of its %zu bars%s)\n", kBr == 1 ? "ganza" : "caxixi", strokes, backs, metal, bars.size(), dir.ballad ? ", a ballad" : "");
      }
    }
  }
  // The Cuban son's lanes (sonplan.h, Microtiming.md 4.1): a Cuban piece by a word in its name, or all six kinds of Latin
  // percussion, whose drums stand on the grid. PJ_SON: the depth, 1; 0: as written.
  if (static const double kSon = knob("PJ_SON", 1); kSon > 0) {
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    bool cuban = false;
    for (const char* w : {"manisero", "peanut vendor", "guaracha", "guajira", "son cubano", "montuno", "mambo", "salsa", "cha cha", "chachacha", "rumba"})
      cuban |= words.find(std::string(" ") + w) != std::string::npos;
    int kinds[6] = {}, pg[16] = {};
    std::vector<SonNote> notes;
    std::vector<size_t> at;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0, k = e.a;
      if (kind == 0xc0) pg[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || e.skip) continue;
      double len = 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= e.t || &x == &song.tempo.front()) len = x.len;
      notes.push_back({double(e.tick) / song.div, e.t, len, k, e.b, ch == 9, ch != 9 && pg[ch] >= 32 && pg[ch] <= 39 && !e.dead && !e.thump,
                       ch != 9 && (pg[ch] <= 7 || (pg[ch] >= 24 && pg[ch] <= 28)) ? ch : -1});
      at.push_back(i);
      if (ch == 9) {
        const int q = k >= 60 && k <= 64 ? 0 : k == 65 || k == 66 ? 1 : k == 75 ? 2 : k == 73 || k == 74 ? 3 : k == 56 || (k >= 88 && k < 120) ? 4 : k == 69 || k == 70 ? 5 : -1;
        if (q >= 0) ++kinds[q];
      }
    }
    cubanPiece() = cuban || std::count_if(kinds, kinds + 6, [](int c) { return c >= 16; }) == 6;  // (the timbalero's cascara: handdrum.h)
    // (or a samba or a bossa by a word in its name, not the northeast's: its sixteenths. PJ_SAMBA: the depth, 1; 0: as written)
    static const double kSamba = std::clamp(knob("PJ_SAMBA", 1), 0.0, 2.0);
    auto word = [&](std::initializer_list<const char*> ws) {
      return std::any_of(ws.begin(), ws.end(), [&](const char* w) { return words.find(std::string(" ") + w) != std::string::npos; });
    };
    const bool samba = word({"samba", "batucada", "pagode", "choro"}), bossa = word({"bossa", "jobim", "ipanema", "gilberto", "brazil", "brasil"});
    const double sambaDepth = cubanPiece() || word({"baiao", "forro", "xote", "xaxado", "disco"}) ? 0 : samba ? kSamba : bossa ? 0.5 * kSamba : 0;
    if (cubanPiece() || sambaDepth > 0) {
      std::string said;
      const std::vector<SonMove> mv = cubanPiece() ? planSon(notes, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, kSon, &said) : planSamba(notes, sambaDepth, &said);
      if (!mv.empty()) {
        std::map<int, double> own;   // (a release goes with its note)
        std::map<int, size_t> gone;  // (... and comes before its key's next stroke)
        size_t j = 0;
        for (size_t i = 0; i < song.ev.size(); ++i) {
          Event& e = song.ev[i];
          const int kind = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
          if (j < at.size() && at[j] == i) {
            own[id] = mv[j].dt;
            e.t = std::max(0.0, e.t + mv[j].dt);
            if (auto g = gone.find(id); g != gone.end() && song.ev[g->second].t >= e.t) song.ev[g->second].t = std::max(0.0, e.t - 0.001);
            if (mv[j].weight != 1) {
              // (a cabasa's and a maraca's velocity also chooses the stroke, src/shaker.cc (the plan is of the knobs'
              // defaults): the weight stays within the stroke written)
              int least = 1, most = 127;
              if (e.a == 69 || e.a == 70)
                for (int edge : {e.a == 69 ? 45 : 50, e.a == 69 ? 80 : 99, e.a == 69 ? 105 : 110}) {
                  if (e.b > edge) least = edge + 1;
                  else { most = edge; break; }
                }
              e.b = uint8_t(std::clamp(int(std::lround(e.b * mv[j].weight)), least, most));
            }
            ++j;
          } else if (kind == 0x80 || (kind == 0x90 && e.b == 0)) {
            if (auto o = own.find(id); o != own.end()) { e.t = std::max(0.0, e.t + o->second); own.erase(o); gone[id] = i; }
          }
        }
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
      }
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    }
  }
  // The tambourine player (tambplan.h, research/tambourine.md): each key 54 a hint that the
  // tambourine does something there; the player chooses what from the meter, the band and the
  // director's reading (after it: its tempo map and times), and may add a lead-in shake.
  {
    std::vector<DrumPlanNote> notes;
    std::vector<size_t> tamb;
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0 && !e.skip) {
        if (ch == 9 && e.a == 54) tamb.push_back(i);
        notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
      }
    }
    tambourinePlan().clear();
    if (!tamb.empty()) {
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      TambDirection td;
      td.jazz = dir.jazz;
      td.amped = dir.amped;
      td.riqq = dir.iqa.on;
      bool kit = false;  // (no kit: the tambourine of an orchestra, a concert player's)
      for (const DrumPlanNote& nn : notes)
        kit |= nn.drum && (nn.key == 35 || nn.key == 36 || nn.key == 38 || nn.key == 40 || nn.key == 42 || nn.key == 44 || nn.key == 46);
      td.classical = !kit && !dir.jazz && !dir.amped;
      std::string said;
      std::vector<TambPlanned> pl = planTambourine(notes, tm, td, &said);
      for (size_t j = 0; j < tamb.size(); ++j) {
        Event& e = song.ev[tamb[j]];
        if (pl[j].skip) e.skip = true;
        else e.b = uint8_t(std::clamp(pl[j].velocity, 1, 127));
      }
      bool add = false;
      for (size_t j = tamb.size(); j < pl.size(); ++j) {
        uint64_t tick = 0;
        for (const Event& e : song.ev)
          if (e.t <= pl[j].t) tick = e.tick;
        song.ev.push_back({pl[j].t, 0, uint8_t(0x99), uint8_t(54), uint8_t(std::clamp(pl[j].velocity, 1, 127))});
        song.ev.back().tick = tick;
        song.ev.push_back({pl[j].t + 0.05, 0, uint8_t(0x89), uint8_t(54), uint8_t(0)});
        song.ev.back().tick = tick;
        add = true;
      }
      if (add) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::sort(pl.begin(), pl.end(), [](const TambPlanned& a, const TambPlanned& b) { return a.t < b.t; });
      tambourinePlan() = pl;
      std::fprintf(stderr, "%s\n", said.c_str());
    }
  }
  // A trumpeter's breaths (src/breathplan.h): each ends at its note, where the note now is, and does
  // not begin before the tone before it has stopped.
  {
    std::vector<Event> in;
    double lastOff[16];
    std::fill(lastOff, lastOff + 16, -1e9);
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0x80 || (kind == 0x90 && e.b == 0)) lastOff[ch] = e.t;
      if (kind != 0x90 || e.b == 0 || e.air == 0 || e.skip) continue;
      const double want = 0.01 * (e.air & 127), secs = std::min(want, e.t - (lastOff[ch] + 0.06));  // (the tone's end and the lips' corners opening)
      if (secs < 0.06) continue;
      Event x{e.t - secs, 0, uint8_t(0xa0 | ch), uint8_t(std::clamp(int(std::lround(100 * secs)), 1, 127)), e.airLitres};
      x.foot = e.air & 128 ? 8 : 7;
      if (x.t >= 0) in.push_back(x);
    }
    if (!in.empty()) {
      song.ev.insert(song.ev.end(), in.begin(), in.end());
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
  }
  // The rhythm section answers the director's mutes too: in a hushed phrase the drums (x 0.85, the ride's strokes between the beats
  // x 0.75) and the plucked bass (x 0.9) play softer, over a beat in and a beat out, and the bass drum and the toms are half damped.
  // Only parts written all at one velocity; half as much in jazz, whose drummer already plays with the band's level. PJ_HUSH: how much (1).
  if (static const double kHush = std::clamp(knob("PJ_HUSH", 1), 0.0, 2.0); kHush > 0 && dir.acts && !dir.mutes.empty()) {
    std::vector<std::pair<double, double>> spans;  // (beats)
    for (size_t i = 0; i < dir.mutes.size(); ++i)
      if (dir.mutes[i].second) spans.push_back({double(dir.mutes[i].first) / song.div, i + 1 < dir.mutes.size() ? double(dir.mutes[i + 1].first) / song.div : 1e9});
    auto hushAt = [&](double q) {
      double h = 0;
      for (const auto& [a, z] : spans) h = std::max(h, std::min(std::clamp(q - a + 0.25, 0.0, 1.0), std::clamp(z - q, 0.0, 1.0)));
      return h;
    };
    const double share = kHush * (jazzTime ? 0.5 : 1.0);
    int pg[16] = {}, hushed = 0;
    bool own67 = false;
    for (Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      own67 |= e.status == 0xb9 && e.a == 67;
      if (kind != 0x90 || e.b == 0 || e.skip || !wroteAlike[ch] || !(ch == 9 || (pg[ch] >= 32 && pg[ch] <= 37))) continue;
      const double q = double(e.tick) / song.div, h = hushAt(q);
      if (h <= 0) continue;
      const bool skip = ch == 9 && (e.a == 51 || e.a == 59) && std::fabs(q - std::round(q)) > 0.15;
      e.b = uint8_t(std::clamp(int(std::lround(e.b * (1 - share * h * (ch != 9 ? 0.10 : skip ? 0.25 : 0.15)))), 1, 127));
      ++hushed;
    }
    if (hushed > 0 && !own67) {
      for (const auto& [a, z] : spans)
        for (int on = 1; on >= 0; --on) {
          const double q = on ? a : z;
          if (q > 1e8) continue;
          const uint64_t tk = uint64_t(std::max(0.0, q * song.div));
          const auto at = std::find_if(song.ev.begin(), song.ev.end(), [&](const Event& e) { return e.tick >= tk && (e.status & 0xf0) == 0x90 && e.b > 0; });
          if (at == song.ev.end()) continue;
          Event x{std::max(0.0, at->t - 0.02), 0, uint8_t(0xb9), uint8_t(67), uint8_t(on ? std::min(127.0, 64 * kHush) : 0)};
          x.tick = tk;
          song.ev.push_back(x);
          std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& u, const Event& v) { return u.t < v.t; });
        }
    }
    if (hushed > 0) std::fprintf(stderr, "  (the drums and the bass hushed with the mutes: %d strokes in %d stretches)\n", hushed, int(spans.size()));
  }
  // The pianist's soft pedal (planSoftPedal; on since the owner heard it "ok") and breath (planBreath; off till heard).
  if (static const double kUna = knob("PJ_UNACORDA", 1), kBr = knob("PJ_PIANO_BREATH", 0); kUna > 0 || kBr > 0) {
    std::map<int, std::vector<BassPlayed>> by;
    std::vector<BassPlayed> lead;
    int pg[16] = {};
    bool own[16] = {};  // (a piano's own soft pedal in the file: another part's mute is not this one's)
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      own[ch] |= kind == 0xb0 && e.a == 67 && e.b > 0;
      if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip) continue;
      const Instrument* in = forProgram(pg[ch]);
      if (in && grandPiano(*in)) by[ch].push_back({e.t, e.t + 0.2, e.a, e.b});
      else if ((pg[ch] >= 24 && pg[ch] <= 31) || pg[ch] == 40 || (pg[ch] >= 52 && pg[ch] <= 54) || (pg[ch] >= 56 && pg[ch] <= 79) || pg[ch] == 85 ||
               (pg[ch] >= 21 && pg[ch] <= 23) || (pg[ch] >= 41 && pg[ch] <= 43))  // (accordion, harmonica, bandoneon; viola, cello, contrabass)
        lead.push_back({e.t, e.t + 0.2, e.a, e.b});
    }
    std::vector<DrumTempo> tm;
    for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    for (auto& [ch, p] : by) {
      std::string said;
      if (kUna > 0 && !own[ch]) {  // (a file's own soft pedal is kept)
        // The director's mutes, the pianist's to answer (in beats); its echoes in a Baroque piece, as a harpsichord's other manual
        // (PJ_UNACORDA_ECHO, 0: none).
        static const double kEcho = knob("PJ_UNACORDA_ECHO", 0);
        std::vector<Veil> veils;
        if (dir.acts) {
          for (size_t i = 0; i < dir.mutes.size(); ++i)
            if (dir.mutes[i].second)
              veils.push_back({double(dir.mutes[i].first) / song.div, i + 1 < dir.mutes.size() ? double(dir.mutes[i + 1].first) / song.div : 1e9, 1.0});
          if (kEcho > 0)
            for (auto& [x, y] : dir.echoes) veils.push_back({double(x) / song.div, double(y) / song.div, 0.5});
        }
        for (const SoftPedal& x : planSoftPedal(p, lead, veils, kUna > 1.5 || jazzPiece() || jazzTime, tm, bpb, &said))
          song.ev.push_back({x.t, 0, uint8_t(0xb0 | ch), 67, uint8_t(std::lround(127 * x.depth))});
        if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
      }
      said.clear();
      if (kBr > 0 && ch == by.begin()->first) {
        for (const Breath& x : planBreath(p, &said)) {
          Event e{std::max(0.0, x.t), 0, uint8_t(0xa0 | ch), uint8_t(std::clamp(int(x.secs * 50), 5, 127)), uint8_t(std::clamp(int(127 * x.strength), 1, 127))};
          e.foot = x.in ? 5 : 6;
          song.ev.push_back(e);
        }
        if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
        // The breath in the body: drawn in it holds the body taut, let out slack: dw/dt = -w / 3 s from 1 at each
        // breath's end. The touch +-0.8 dB (PJ_BREATH_TOUCH) and the time 3 ms before to 3 after (PJ_BREATH_TIME) with it; the first note
        // after a breath just waits for it. A part on the grid only: who played it in breathed already.
        static const double kTouch = knob("PJ_BREATH_TOUCH", 0.8), kTime = knob("PJ_BREATH_TIME", 3);
        int grid = 0, all = 0;
        for (const Event& e : song.ev) {
          if ((e.status & 0xff) != (0x90 | ch) || e.b == 0) continue;
          const long d = std::max(24, int(song.div)), k = long(e.tick) % d;
          ++all;
          grid += (k * 8) % d == 0 || (k * 12) % d == 0;
        }
        std::vector<double> drawn;
        for (const Breath& x : planBreath(p, nullptr))
          if (x.in) drawn.push_back(x.t + x.secs + 0.06);
        if (grid >= 0.9 * all && !drawn.empty()) {
          std::map<int, double> moved;
          for (Event& e : song.ev) {
            if ((e.status & 15) != ch || ((e.status & 0xf0) != 0x90 && (e.status & 0xf0) != 0x80)) continue;
            if ((e.status & 0xf0) == 0x80 || e.b == 0) { if (auto o = moved.find(e.a); o != moved.end()) e.t += o->second; continue; }
            const auto it = std::upper_bound(drawn.begin(), drawn.end(), e.t + 0.005);
            if (it == drawn.begin()) continue;
            const double since = std::max(0.0, e.t - *(it - 1)), w = std::exp(-since / 3);
            e.b = uint8_t(std::clamp(int(std::lround(e.b * std::pow(10.0, kTouch * (2 * w - 1) / 33.3))), 1, 127));
            const double dt = 1e-3 * kTime * (since < 0.03 ? 1.0 : 1 - 2 * w);
            e.t += dt;
            moved[e.a] = dt;
          }
        }
      }
    }
    std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // The pianist's foot (planFoot): a jazz piano's, alone, with a bass (in the drummer's place) or in a trio.
  // PJ_FOOT 1 (the default): where the piece is jazz and its off-beats swing; 2: any such band; 0: none.
  if (static const double kFoot = knob("PJ_FOOT", 1); kFoot > 0) {
    std::vector<BassPlayed> piano;
    std::vector<std::pair<double, bool>> softPedal, damper;
    std::vector<BassPlayed> bass;
    std::vector<double> hats;
    auto brushSnare = [&](int program) {
      const Drum d = drumFor(38, kitOf(program), song.gs, kitProg(program));
      return d.inst && std::strcmp(d.inst, "brush-snare") == 0;
    };
    std::vector<std::pair<double, double>> swoosh;  // (the brushes circling: from the first brush stroke on the snare, with the brush kit on)
    bool circling = false;
    int drums = 0;
    int pg[16] = {}, first = -1, others = 0, off = 0, swung = 0;
    const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (circling && ch == 9 && kind == 0xc0 && !brushSnare(e.a)) circling = false;
      if (circling) swoosh.back().second = e.t;
      if (kind == 0xb0 && e.a == 67) softPedal.push_back({e.t, e.b >= 64});
      if (kind == 0xb0 && e.a == 64) damper.push_back({e.t, e.b >= 64});
      if (kind != 0x90 || e.b == 0 || e.skip) continue;
      if (ch == 9) {
        ++drums;
        if (!circling && brushSnare(pg[9]) && e.a >= 38 && e.a <= 40) { circling = true; swoosh.push_back({e.t, e.t}); }
        if (e.a == 42 || e.a == 44 || e.a == 46) hats.push_back(e.t);
        continue;
      }
      const Instrument* in = forProgram(pg[ch]);
      if (pg[ch] >= 32 && pg[ch] <= 39) { bass.push_back({e.t, e.t + 0.2, e.a, e.b}); continue; }
      if (!in || !grandPiano(*in)) { ++others; continue; }
      if (first < 0) first = ch;
      piano.push_back({e.t, e.t + 0.2, e.a, e.b});
      double b = e.t / 0.5;
      for (const Song::Tempo& x : song.tempo)
        if (x.t <= e.t || &x == &song.tempo.front()) b = x.beat + (e.t - x.t) / x.len;
      const double f = b - std::floor(b);
      off += f > 0.4 && f < 0.85;
      swung += f > 0.56 && f < 0.8;
    }
    const bool jazzSolo = (jazzPiece() || jazzTime) && off >= 16 && swung >= 0.5 * off;
    const bool duo = bass.size() >= 32 && drums < 16, trio = bass.size() >= 32 && drums >= 16;
    const bool alone = bass.empty() && drums < 16;
    if (first >= 0 && others == 0 && (alone || duo || trio) && (kFoot > 1.5 || (jazzSolo && !latinPiece))) {
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      std::string said;
      for (const FootStroke& f : planFoot(piano, bass, hats, swoosh, duo ? FootBand::kDuo : trio ? FootBand::kTrio : FootBand::kSolo, softPedal, damper, tm, bpb, &said)) {
        Event e{std::max(0.0, f.t), 0, uint8_t(0xa0 | first), 0, uint8_t(std::clamp(int(std::lround(127 * f.strength)), 1, 127))};
        e.foot = uint8_t(f.kind);
        song.ev.push_back(e);
      }
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
    } else if (kFoot > 1.5) {
      std::fprintf(stderr, "  (the pianist's foot: none (%s))\n", others ? "others play" : first < 0 ? "no piano" : "not a band for it");
    }
  }
  // An instrument may want its note early: what its player does before the
  // sound falls on the beat (a maraca's seeds sliding before the slap) takes
  // time. Its notes' events are moved that much earlier (noteLead), and the
  // player lands the note that much after it is told. A double bassist plays
  // a little ahead of the beat, the sound early too, and a pianist's low notes and the bass drum (noteAhead).
  // (-pianist: the pedalling planned first, from the chords as written: a low note's advance would
  // take it out of its chord)
  // (a score: a piano part with no pedal marks pedalled by the pianist's plan, as a pianist pedals what the composer
  // left to them (the owner, 2026-12-06, of Faure's Vocalise-etude played dry: "a real pianist wouldn't play like the
  // notes are played ... like a machine"); a part with its own marks as written. PJ_MXL_PEDAL=0: as written.)
  static const bool kScorePedal = knob("PJ_MXL_PEDAL", 1) > 0;
  if (song.score) pianoHands(song);
  harpsichordHands(song);
  {  // (the harpsichord's registration plan by the piece's style: its composer, its title)
    const int st = harpsichordStyleOf(song.composer, song.title);
    setHarpsichordStyle(st);
    bool any = false;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0xc0 && (e.status & 15) != 9)
        if (const Instrument* in = forProgram(e.a); in && harpsichord(*in)) any = true;
    if (any && knob("PJ_HPSI_PLAN", 1) != 0)
      std::fprintf(stderr, "  (the harpsichord's registration planned in the %s manner)\n", st == 1 ? "French" : st == 2 ? "Italian" : "German");
  }
  if (gPianist || (song.score && kScorePedal)) planPianists(song, dir.acts && dir.style == Direction::kBaroque, !gPianist);
  planVibes(song);
  // A held synth's common tones tied: a key let go and struck again within 40 ms while another key of the chord changes is a
  // finger kept down (pads, synth strings; not the new-age and metallic pads, whose strokes are meant). Not a chord repeated
  // whole, a note under 0.5 s, or a new key 20 or more harder. PJ_PAD_TIE=0: as written, each swelling in from silence.
  if (static const bool kTie = knob("PJ_PAD_TIE", 1) > 0; kTie) {
    struct Held { size_t on, off; double t, end; int key, vel; };
    std::vector<Held> held[16];
    int open[16][128], prog[16] = {};
    for (auto& c : open) std::fill(c, c + 128, -1);
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80) || e.a > 127 || e.skip) continue;  // (a note a planner took out ties nothing)
      int& o = open[ch][e.a];
      if (kind == 0x90 && e.b > 0) {
        const Instrument* in = forProgram(prog[ch]);
        const bool ties = in && in->circuit() && synthHolds(*in) && (std::strcmp(in->family, "pad") == 0 || std::strcmp(in->family, "strings") == 0) &&
                          std::strcmp(in->name, "pad-new-age") != 0;
        o = ties ? int(held[ch].size()) : -1;
        if (ties) held[ch].push_back({i, 0, e.t, -1, e.a, e.b});
      } else if (o >= 0) {
        held[ch][size_t(o)].off = i, held[ch][size_t(o)].end = e.t;
        o = -1;
      }
    }
    std::vector<char> gone(song.ev.size(), 0);
    int tied = 0;
    for (auto& h : held) {
      std::vector<int> root(h.size());
      for (size_t k = 0; k < h.size(); ++k) root[k] = int(k);
      for (size_t k = 0; k < h.size(); ++k) {
        const Held& y = h[k];
        if (y.end < 0) continue;
        int from = -1;
        bool changes = false;
        for (size_t j = k; j-- > 0 && h[j].t > y.t - 60 && k - j < 64;)
          if (h[j].key == y.key) {
            if (h[j].end >= 0 && y.t - h[j].end >= -1e-6 && y.t - h[j].end <= 0.04 && h[j].end - h[j].t >= 0.5 && y.vel - h[j].vel < 20) from = int(j);
            break;
          }
        if (from < 0) continue;
        // (another key struck with it that was not down before it)
        const auto near = [&](size_t j) { return std::fabs(h[j].t - y.t) <= 0.03; };
        size_t lo = k, hi = k;
        while (lo > 0 && near(lo - 1)) --lo;
        while (hi + 1 < h.size() && near(hi + 1)) ++hi;
        for (size_t j = lo; j <= hi && !changes; ++j) {
          if (h[j].key == y.key) continue;
          bool before = false;
          for (size_t q = lo; q-- > 0 && lo - q < 64;) before |= h[q].key == h[j].key && h[q].end >= y.t - 0.05;
          changes = !before;
        }
        if (!changes) continue;
        gone[h[size_t(from)].off] = gone[y.on] = 1;
        root[k] = root[size_t(from)];
        if (const int c = song.ev[h[size_t(root[k])].on].cue; c >= 0 && c < int(dir.cues.size())) dir.cues[size_t(c)].v[kCueNoteLen] += float(y.end - y.t);
        ++tied;
      }
    }
    if (tied) {
      size_t w = 0;
      for (size_t i = 0; i < song.ev.size(); ++i)
        if (!gone[i]) { if (w != i) song.ev[w] = song.ev[i]; ++w; }
      song.ev.resize(w);
      std::fprintf(stderr, "  (the held synths' chords: %d common tones kept down, not struck again)\n", tied);
    }
  }
  // An electronic piece left as set: its synths' held notes plain, no vibrato of a player's on each (a different one every note);
  // only the melody's phrase ends of 2 beats and more have it, coming in one beat after the note. The file's own wheel (CC 1) and
  // bends play as written. PJ_MACHINE_VIB=1: a player's on every note, as before.
  if (dir.machine && !dir.acts && knob("PJ_MACHINE_VIB", 0) <= 0) {
    int prog[16] = {}, plain = 0, kept = 0;
    size_t at = 0;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip || e.cue < 0 || e.cue >= int(dir.cues.size())) continue;
      if (const Instrument* in = forProgram(prog[ch]); !in || !in->circuit()) continue;
      while (at + 1 < song.tempo.size() && song.tempo[at + 1].t <= e.t) ++at;
      const double beat = song.tempo.empty() ? 0.5 : song.tempo[at].len;
      auto& v = dir.cues[size_t(e.cue)].v;
      if (v[kCueMelody] > 0 && v[kCuePhraseEnd] > 0 && v[kCueNoteLen] >= 2 * beat - 0.05 && v[kCueVibDepth] > 0) { v[kCueVibDelay] = float(beat); ++kept; continue; }
      if (v[kCueVibDepth] > 0) ++plain;
      v[kCueVibDepth] = v[kCueVibWould] = v[kCueVibNear] = 0;
    }
    if (plain + kept > 0) std::fprintf(stderr, "  (an electronic piece: the synths' vibrato left out of %d notes, kept at %d phrase ends)\n", plain, kept);
  }
  // (PJ_PLAY_DUMP=FILE: every note as planned, "on off channel key velocity", and the pedal, for a look at the performance)
  if (const char* dump = std::getenv("PJ_PLAY_DUMP")) {
    if (FILE* f = std::fopen(dump, "w")) {
      std::vector<std::pair<const Event*, double>> out;
      std::map<int, std::vector<size_t>> openAt;
      for (const Event& e : song.ev) {
        const int k = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
        if (k == 0x90 && e.b > 0 && !e.skip) { openAt[id].push_back(out.size()); out.push_back({&e, -1}); }
        else if ((k == 0x80 || k == 0x90) && !openAt[id].empty()) { out[openAt[id].front()].second = e.t; openAt[id].erase(openAt[id].begin()); }
        else if (k == 0xb0 && e.a == 64) std::fprintf(f, "%.4f pedal %d %d\n", e.t, (e.status & 15) + 1, e.b);
      }
      for (auto& [e, off] : out) std::fprintf(f, "%.4f %.4f %d %d %d\n", e->t, off, (e->status & 15) + 1, e->a, e->b);
      std::fclose(f);
    }
  }
  {
    int pr[16] = {};
    bool moved = false;
    // (a note-off is not played ahead; only, as written before the next note-on (a piano's: of its key;
    // a bass's: of any key, one line), it still falls before it: the owner, 2026-11-29. A bass's key
    // held on a little over the next keeps its overlap: a slide, a legato, is heard by it.)
    struct Off { size_t i; double was; };
    std::map<int, std::vector<Off>> offs;  // a piano's channel * 128 + key, a bass's channel * 128
    struct On { double was = -1, ahead = 0; int key = -1; } lastOn[16];
    // (a solo brass player starts a note after a rest by its speaking time ahead (brassSpeakAhead), at most
    // the rest less 30 ms; a slur or a note tongued straight out of the last as written: by the channel's
    // keys as written, held and let go)
    int brassHeld[16] = {};
    double brassFree[16];
    for (double& f : brassFree) f = -1e9;
    // (a slow pad's or slow strings' entry after a rest: early by its build time (padSpeakAhead), at most the rest
    // less 30 ms; the chord's other keys, within 30 ms of its first, as much; a chord changed with no rest as written:
    // the old sound's tail is the new one's start)
    int padHeld[16] = {};
    double padFree[16], padStart[16], padAhead[16] = {};
    for (double& f : padFree) f = -1e9;
    for (double& f : padStart) f = -1e9;
    int padEntries = 0;
    // (a violinist's, a violist's, a cellist's note early by its speaking time (bowSpeakAhead): whole after a rest (at most
    // the rest less 30 ms), PJ_BOW_AHEAD_LINE of it on a new stroke straight out of the last note (the string still
    // sounding speaks sooner), none on a slur (the bow goes on: the finger changes the note at once); a chord's keys within
    // 30 ms of its first as much. The earlier note let go before it, as a bass's. So a quartet's cello, slower to speak
    // soft, sounds with the violins.)
    static const double kBowLine = knob("PJ_BOW_AHEAD_LINE", 0.5);
    static const bool kOrchAnsatz = knob("PJ_ORCH_ANSATZ", 1) > 0;
    int bowHeld[16] = {}, bowEntries = 0;
    double bowFree[16], bowStart[16], bowAhead[16] = {};
    int windHeld[16] = {}, windEntries = 0;
    double windFree[16], windStart[16], windAhead[16] = {};
    for (double& f : bowFree) f = -1e9;
    for (double& f : bowStart) f = -1e9;
    for (double& f : windFree) f = -1e9;
    for (double& f : windStart) f = -1e9;
    for (size_t ei = 0; ei < song.ev.size(); ++ei) {
      Event& e = song.ev[ei];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 && kind != 0x80) continue;
      const Instrument* in = nullptr;
      if (ch == 9) {
        const Drum dr = drumFor(e.a, kitOf(pr[ch]), song.gs, kitProg(pr[ch]));
        in = dr.inst ? findInstrument(dr.inst) : nullptr;
      } else {
        in = forProgram(pr[ch]);
      }
      if (!in) continue;
      const bool on = kind == 0x90 && e.b > 0;
      const bool bass = ch != 9 && std::strcmp(in->family, "bass") == 0;
      const bool piano = ch != 9 && std::strcmp(in->family, "piano") == 0;
      double ahead = !on || e.thump ? 0 : e.dead ? std::min(notePull(*in), noteAhead(*in, e.a, e.b)) : noteAhead(*in, e.a, e.b);
      const double wait = noteLead(*in);
      const double was = e.t;  // (as written)
      if (ch != 9 && brassSpeakAhead(*in, 60, 80) > 0) {
        if (on) {
          if (brassHeld[ch] == 0) ahead = std::max(ahead, std::min(brassSpeakAhead(*in, e.a, e.b), std::max(0.0, was - brassFree[ch] - 0.03)));
          ++brassHeld[ch];
        } else if (brassHeld[ch] > 0 && --brassHeld[ch] == 0) {
          brassFree[ch] = was;
        }
      }
      if (ch != 9 && padSpeakAhead(*in, 80) > 0) {
        if (on) {
          if (padHeld[ch] == 0 && was - padFree[ch] > 0.03) {
            padStart[ch] = was;
            // (the chord is heard by its loudest key: a voiced chord's softer inner keys build slower, src/voicing.h)
            int loud = e.b;
            for (size_t j = ei + 1; j < song.ev.size() && song.ev[j].t - was <= 0.03; ++j)
              if ((song.ev[j].status & 0xf0) == 0x90 && (song.ev[j].status & 15) == ch && song.ev[j].b > loud) loud = song.ev[j].b;
            padAhead[ch] = std::min(padSpeakAhead(*in, loud), was - padFree[ch] - 0.03);
            // (a short stab speaks at once (src/lead.cc, PJ_PAD_STAB): not early; by the chord's first key let go)
            static const double kStab = knob("PJ_PAD_STAB", 1);
            if (kStab > 0 && in->circuit() && (std::strcmp(in->family, "pad") == 0 || std::strcmp(in->family, "strings") == 0)) {
              double len = 1;
              for (size_t j = ei + 1; j < song.ev.size() && song.ev[j].t - was < 0.8; ++j) {
                const Event& o = song.ev[j];
                if ((o.status & 15) == ch && ((o.status & 0xf0) == 0x80 || ((o.status & 0xf0) == 0x90 && o.b == 0)) && o.t - was > 0.02) { len = o.t - was; break; }
              }
              const double u = std::clamp((len - 0.2) / 0.6, 0.0, 1.0);
              padAhead[ch] *= 1 - kStab * (1 - u * u * (3 - 2 * u));
            }
            padEntries += padAhead[ch] > 0;
          } else if (was - padStart[ch] > 0.03) {
            padAhead[ch] = 0;
          }
          if (was - padStart[ch] <= 0.03) ahead = std::max(ahead, padAhead[ch]);
          ++padHeld[ch];
        } else if (padHeld[ch] > 0 && --padHeld[ch] == 0) {
          padFree[ch] = was;
        }
      }
      const bool bowed = ch != 9 && !bass && bowSpeakAhead(*in, 60, 80) > 0;
      if (bowed) {
        if (on) {
          if (was - bowStart[ch] > 0.03) {
            const bool slur = e.cue >= 0 && e.cue < int(dir.cues.size()) && std::lround(dir.cues[size_t(e.cue)].v[kCueJoin]) == 1;
            const double sp = bowSpeakAhead(*in, e.a, e.b);
            bowAhead[ch] = bowHeld[ch] > 0 ? 0.0
                           : was - bowFree[ch] > 0.03 ? std::min(sp, was - bowFree[ch] - 0.03)
                           : slur ? 0.0 : kBowLine * sp;
            bowStart[ch] = was;
            bowEntries += bowAhead[ch] > 0;
          }
          ahead = std::max(ahead, bowAhead[ch]);
          ++bowHeld[ch];
        } else if (bowHeld[ch] > 0 && --bowHeld[ch] == 0) {
          bowFree[ch] = was;
        }
      }
      // (PJ_ORCH_ANSATZ=1, OrchestraReview Together #9: align orchestral woodwind and string-section
      // perceived -10 dB onsets to the same beat target as solo strings and brass during conducted
      // renders, preserving the director's human per-beat spread; 0 restores prior.)
      bool windLead = false;
      if (kOrchAnsatz && dir.acts && ch != 9 && !bowed && !bass) {
        const double uv = std::clamp((e.b - 40) / 80.0, 0.0, 1.0);
        double wsp = 0;
        if (std::strcmp(in->family, "flute") == 0) wsp = (0.042 - 0.020 * uv);
        else if (std::strcmp(in->family, "oboe") == 0) wsp = (0.040 - 0.020 * uv);
        else if (std::strcmp(in->family, "clarinet") == 0) wsp = (0.038 - 0.020 * uv);
        else if (std::strcmp(in->family, "bassoon") == 0) wsp = (0.054 - 0.024 * uv);
        else if (std::strcmp(in->name, "strings") == 0 || std::strcmp(in->name, "tremolo-strings") == 0) wsp = (0.048 - 0.022 * uv);
        else if (std::strcmp(in->name, "brass-section") == 0) wsp = (0.065 - 0.025 * uv);
        if (wsp > 0) {
          windLead = true;
          if (on) {
            if (was - windStart[ch] > 0.03) {
              const bool slur = e.cue >= 0 && e.cue < int(dir.cues.size()) && std::lround(dir.cues[size_t(e.cue)].v[kCueJoin]) == 1;
              windAhead[ch] = windHeld[ch] > 0 ? 0.0
                              : was - windFree[ch] > 0.03 ? std::min(wsp, was - windFree[ch] - 0.03)
                              : slur ? 0.0 : 0.4 * wsp;
              windStart[ch] = was;
              windEntries += windAhead[ch] > 0;
            }
            ahead = std::max(ahead, windAhead[ch]);
            ++windHeld[ch];
          } else if (windHeld[ch] > 0 && --windHeld[ch] == 0) {
            windFree[ch] = was;
          }
        }
      }
      double lead = wait + ahead;
      const int id = ch * 128 + (piano ? e.a : 0);
      if (on) {
        if (ahead > 0 && (piano || bass || bowed || windLead))
          for (const Off& o : offs[id])
            if (o.was <= was) song.ev[o.i].t = std::min(song.ev[o.i].t, std::max(0.0, was - lead - 0.001));
        if (piano) offs[id].clear();
        else if (offs[id].size() > 16) offs[id].erase(offs[id].begin(), offs[id].end() - 16);
        if (bass) lastOn[ch] = {was, ahead, e.a};
      } else if (piano || bass || bowed || windLead) {
        if (bass && lastOn[ch].key >= 0 && lastOn[ch].key != e.a && was - lastOn[ch].was < 0.1) lead += lastOn[ch].ahead;
        offs[id].push_back({size_t(&e - song.ev.data()), was});
      }
      if (lead <= 0) continue;
      e.t = std::max(0.0, was - lead);
      e.ahead = float(ahead);
      moved = true;
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    if (padEntries) std::fprintf(stderr, "  the slow pads' entries after a rest: %d early by their build time\n", padEntries);
    if (bowEntries) std::fprintf(stderr, "  the bowed strings: %d notes early by their speaking time\n", bowEntries);
    if (windEntries) std::fprintf(stderr, "  the orchestral winds/sections: %d notes early by their speaking time\n", windEntries);
    // What drives the swirl's wheel (snareinst.h): the strokes of those who keep the time, as they are played and heard.
    {
      SongClock& sc = SongClock::get();
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      int pg[16] = {};
      for (const Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip || e.dead || e.thump) continue;
        int who = -1;
        double w = 0, t = e.t;
        if (ch == 9) {
          if (e.a == 51 || e.a == 59 || e.a == 53) who = 0, w = 1;
          else if (e.a == 44) who = 1, w = 0.9;
          else if (e.a == 35 || e.a == 36) who = 3, w = 0.25, t += e.ahead;
        } else if (ch == bassChannel || (pg[ch] >= 32 && pg[ch] <= 39)) who = 2, w = 0.5, t += e.ahead;
        if (who < 0) continue;
        DrumTempo m = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= t) m = y;
        const double b = m.beat + (t - m.t) / m.len, at = b - (bandOff.at(b) + bandOff.place[who]) / m.len, k = std::round(at);
        if (std::fabs(at - k) < 0.16) sc.pulses.push_back({t - bandOff.place[who], k, float(w)});
      }
      std::stable_sort(sc.pulses.begin(), sc.pulses.end(), [](const SongClock::Pulse& a, const SongClock::Pulse& b) { return a.t < b.t; });
      // Where the right hand keeps the time: three strokes of it on the ride or its bell, or seven on the hi-hat (two a bar are the foot's), in the
      // two bars around the beat.
      sc.jazz = jazzPiece() || jazzTime || jazzBandFile();
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        if ((e.status & 0xff) != 0x99 || e.b == 0 || e.skip || e.a < 37 || e.a > 40) continue;
        if (e.a == 40) {  // (a swirl held two beats or more is the sweep, not a stroke)
          size_t j = i + 1;
          while (j < song.ev.size() && !(((song.ev[j].status & 0xff) == 0x89 || (song.ev[j].status & 0xff) == 0x99) && song.ev[j].a == 40)) ++j;
          if (j < song.ev.size() && long(song.ev[j].tick) - long(e.tick) >= 2L * song.div) continue;
        }
        DrumTempo m = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= e.t) m = y;
        const double b = m.beat + (e.t - m.t) / m.len;
        sc.snareStrokes.push_back(b - bandOff.at(b) / m.len);
      }
      std::sort(sc.snareStrokes.begin(), sc.snareStrokes.end());
      std::vector<double> ride, hat, figure;
      double end = 0;
      for (const Event& e : song.ev) {
        if ((e.status & 0xff) != 0x99 || e.b == 0 || e.skip) continue;
        const bool r = e.a == 51 || e.a == 59 || e.a == 53, h = e.a == 42 || e.a == 46;
        if (!r && !h) continue;
        DrumTempo m = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= e.t) m = y;
        (r ? ride : hat).push_back(m.beat + (e.t - m.t) / m.len);
        if (r) figure.push_back(ride.back() - (bandOff.at(ride.back()) + bandOff.place[0]) / m.len);
        end = std::max(end, (r ? ride : hat).back());
      }
      std::sort(ride.begin(), ride.end());
      std::sort(hat.begin(), hat.end());
      sc.handKept.assign(size_t(end) + 8, 0);
      sc.rideKept.assign(size_t(end) + 8, 0);
      sc.rideBrushed.assign(size_t(end) + 8, brushKitWanted());
      for (const Event& e : song.ev) {  // (from each change of kit on; in order)
        if ((e.status & 0xff) != 0xc9 || brushKitWanted()) continue;
        DrumTempo m = tm.empty() ? DrumTempo{0, 0, 0.5} : tm.front();
        for (const DrumTempo& y : tm)
          if (y.t <= e.t) m = y;
        // (a change a hair before a beat is that beat's)
        const long k = long(std::floor(m.beat + (e.t - m.t) / m.len + 0.1));
        std::fill(sc.rideBrushed.begin() + std::clamp<long>(k, 0, long(sc.rideBrushed.size())), sc.rideBrushed.end(), char(kitFor(e.a) == Kit::kBrush));
      }
      sc.bandLate.assign(size_t(end) + 8, 0.0f);
      const double bars = sc.beatsPerBar;
      for (size_t k = 0; k < sc.handKept.size(); ++k) {
        auto count = [&](const std::vector<double>& v) {
          return std::lower_bound(v.begin(), v.end(), k + 0.5 + bars) - std::lower_bound(v.begin(), v.end(), k + 0.5 - bars);
        };
        sc.rideKept[k] = count(ride) >= 3;
        sc.handKept[k] = count(ride) >= 3 || count(hat) >= 7;
        sc.bandLate[k] = float(bandOff.at(double(k)));
      }
      // What the drummer holds through the piece, brushes or sticks (src/implplan.h): printed, no sound moved by it.
      if (const int say = int(knob("PJ_DRUM_HANDS", 1)); say > 0 && !tm.empty() && (jazzBandFile() || brushKitWanted() || std::any_of(song.ev.begin(), song.ev.end(), [](const Event& e) { return (e.status & 0xff) == 0xc9 && kitFor(e.a) == Kit::kBrush; }))) {  // (where the snare is the brushed one)
        std::vector<ImplBar> ib;
        auto barOf = [&](double t) {
          DrumTempo m = tm.front();
          for (const DrumTempo& y : tm)
            if (y.t <= t) m = y;
          return std::max(0.0, (m.beat + (t - m.t) / m.len + 0.1) / std::max(1.0, sc.beatsPerBar));
        };
        ImplSetup is;
        int prog[16] = {}, kitNow = -1;
        std::vector<double> sum;
        for (const Event& e : song.ev) {
          const int ch = e.status & 15, kind = e.status & 0xf0;
          if (kind != 0xc0 && (kind != 0x90 || e.b == 0)) continue;
          const size_t k = size_t(barOf(e.t));
          if (k > 4000) continue;
          if (ib.size() <= k) ib.resize(k + 1), sum.resize(k + 1, 0.0);
          if (kind == 0xc0) {
            prog[ch] = e.a;
            if (ch == 9) {
              const int brushes = kitFor(e.a) == Kit::kBrush;
              if (kitNow >= 0 && brushes != kitNow) ib[k].kit = brushes;
              else if (kitNow < 0) is.brushKit = brushes;
              kitNow = brushes;
            }
            continue;
          }
          if (e.skip) continue;
          if (ch == 9) {
            ib[k].ride += e.a == 51 || e.a == 53 || e.a == 59;
            ib[k].snare += e.a >= 38 && e.a <= 40;
            ib[k].crash += e.a == 49 || e.a == 57 || e.a == 52 || e.a == 55;
            continue;
          }
          const bool isBass = ch == bassChannel || (prog[ch] >= 32 && prog[ch] <= 39);
          ib[k].bass += isBass;
          ib[k].onsets += !isBass;
          if (!isBass) sum[k] += e.b;
        }
        for (size_t k = 0; k < ib.size(); ++k) {
          if (ib[k].onsets > 0) ib[k].level = sum[k] / ib[k].onsets;
          for (int b = 0; b < 4; ++b) {
            const size_t q = size_t((double(k) + b / 4.0) * sc.beatsPerBar);
            if (q < jazzClock.drive.size()) ib[k].drive += jazzClock.drive[q] / 4;
          }
        }
        is.haveDrive = !jazzClock.drive.empty();
        {  // (the piece's tempo: over all its beats)
          const DrumTempo& z = tm.back();
          const double lastT = song.ev.back().t, all = z.beat + (lastT - z.t) / z.len - tm.front().beat;
          is.ballad = all > 1 && 60 * all / std::max(1.0, lastT - tm.front().t) < 85;
        }
        std::string said;
        const ImplPlan ip = planImplements(ib, is, &said);
        if (ip.any) std::fprintf(stderr, "  (%s)\n", said.c_str());
        if (ip.any && say > 1)
          for (size_t k = 0; k < ib.size(); ++k)
            std::fprintf(stderr, "  hands bar %zu ride %.0f snare %.0f level %.0f kit %d: E %+.0f x %+.2f n %.2f s %+.2f\n", k + 1, ib[k].ride, ib[k].snare, ib[k].level, ib[k].kit, ip.evidence[k],
                         ip.drama[k], ip.novelty[k], ip.state[k]);
      }
      if (knob("PJ_SNARE_FIGURE", 1) > 0) {
        double beatsIn = 0;
        for (const RideFigure& f : planRidePatterns(figure, sc.beatsPerBar)) {
          sc.figures.push_back({f.b0, f.b1, f.len, f.phase, f.skip});
          beatsIn += f.b1 - f.b0;
        }
        if (!sc.figures.empty())
          std::fprintf(stderr, "  (the ride's figure r---r-r-, the swirl with it: %d places, %.0f beats; its skip at %.2f of it)\n", int(sc.figures.size()), beatsIn, sc.figures.front().skip);
      }
    }
  }
  // (The keys above were sent early by their players' leads: from here to the end of the play the
  // players are built and render with that so. ScopedNoteLeads at this scope, not in the block
  // above: the ensembles are only made further down, and a guard that ends there leaves every
  // player built as if live (the slap basses' pops then land a hook late, 2026-12-21).)
  ScopedNoteLeads noteLeadsGuard(true);
  // -only: the notes of the other instruments left out, after the director has read the whole
  // piece (its tempo, phrasing and dynamics as with every part). A note-on decides; its note-off
  // and aftertouch follow it.
  // (The drummer's snare and hi-hat, for the riff guitarist (src/riffplan.h): also when -only leaves them out.)
  std::vector<RiffHit> riffHits;
  // (... and what every channel plays, for its ear for the harmony.)
  struct RiffHeard { int ch; RiffBand n; };
  std::vector<RiffHeard> riffHeard;
  {
    std::map<int, size_t> down;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80)) continue;
      if (auto it = down.find(id); it != down.end()) { riffHeard[it->second].n.off = e.t; down.erase(it); }
      if (kind == 0x90 && e.b > 0) {
        down[id] = riffHeard.size();
        riffHeard.push_back({ch, {e.t, e.t + 0.3, e.a, e.b}});
      }
    }
  }
  for (const Event& e : song.ev)
    if ((e.status & 0xff) == 0x99 && e.b > 0) {
      const bool snare = e.a >= 37 && e.a <= 40;
      if (snare || e.a == 42 || e.a == 44 || e.a == 46) riffHits.push_back({e.t, snare});
    }
  if (!gOnly.empty()) {
    int pg[16] = {}, kept = 0, dropped = 0;
    double first = -1;  // (the first heard note's time)
    bool keep[16 * 128] = {};
    std::set<std::string> heard, left;
    auto wanted = [&](int ch, const Instrument* in) {
      for (const std::string& w : gOnly) {
        if (w == std::to_string(ch + 1) || w == "ch" + std::to_string(ch + 1)) return true;
        if (ch == 9 ? (w == "drums" || w == "drum") : in && (w == in->name || w == in->family)) return true;
      }
      return false;
    };
    std::vector<Event> out;
    out.reserve(song.ev.size());
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (kind == 0x90 && e.b > 0) {
        const Instrument* in = ch == 9 ? nullptr : forProgram(pg[ch]);
        const std::string nm = ch == 9 ? "drums" : in ? in->name : "?";
        keep[ch * 128 + e.a] = wanted(ch, in);
        (keep[ch * 128 + e.a] ? heard : left).insert(nm);
        if (!keep[ch * 128 + e.a]) { ++dropped; continue; }
        if (!kept++) first = e.t;
      } else if ((kind == 0x80 || kind == 0x90 || kind == 0xa0) && !e.foot && !keep[ch * 128 + e.a]) {
        continue;
      }
      out.push_back(e);
    }
    song.ev.swap(out);
    auto join = [](const std::set<std::string>& v) {
      std::string r;
      for (const std::string& x : v) r += (r.empty() ? "" : ", ") + x;
      return r.empty() ? std::string("nothing") : r;
    };
    std::fprintf(stderr, "  -only: %s heard (%d notes); %s left out (%d notes)\n", join(heard).c_str(), kept,
                 join(left).c_str(), dropped);
    if (!kept) { std::fprintf(stderr, "-only: no notes left to play\n"); return 1; }
    // -onlyskip: the song from PJ_ONLYSKIP_LEAD (0.5 s) before their first note (or -start_time, if later).
    if (gOnlySkip) {
      const double at = std::max(0.0, first - knob("PJ_ONLYSKIP_LEAD", 0.5));
      if (at > gPlayStart) gPlayStart = at;
      std::fprintf(stderr, "  -onlyskip: their first note at %d:%04.1f\n", int(first) / 60, std::fmod(first, 60.0));
    }
  }
  // The tubular bells' short notes: how long the player lets them ring (the owner, 2026-11-28:
  // "sometimes it is good, sometimes it is too much ... if the piece is busy or there is an
  // incompatible harmonic change, then dampen them earlier"). A note shorter than its ring is held
  // on (its key down: the damper off, the next stroke does not clear it) to on + R, where R =
  // PJ_BELLS_RING (3 s; a ballad x1.4) x the quiet of the band around it (onsets a second over
  // [on - 1, on + 2] s, the drums at half: 1 at 2 a second or fewer, 0 at 8 or more). It is cut
  // earlier, at the first harmonic change that clashes with it: a group of onsets (any part, its
  // own included) whose notes against the bell's pitch class score 1 or more (a semitone or a
  // major seventh 1, the tritone 0.6, a tone 0.35; each note weighed by its length, min(1, d/0.5),
  // the bass, under C3, x1.5). Let go, the note dies on the half pedal as before. 0: as written.
  if (const double kRing = knob("PJ_BELLS_RING", 3.0) * (dir.ballad ? 1.4 : 1.0); kRing > 0) {
    struct N { double on, off; int ch, key; size_t offIx; };
    std::vector<N> all;  // (pitched notes, every part)
    std::vector<double> onsets;  // (weighted: drums 0.5)
    std::vector<std::pair<double, double>> drumOn;
    int pg[16] = {};
    std::map<int, size_t> open;  // ch * 128 + key -> index in all
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (e.skip) continue;
      if (kind == 0x90 && e.b > 0) {
        if (ch == 9) { drumOn.push_back({e.t, 0.5}); continue; }
        open[ch * 128 + e.a] = all.size();
        all.push_back({e.t, -1, ch, e.a, size_t(-1)});
      } else if (ch != 9 && (kind == 0x80 || kind == 0x90)) {
        auto it = open.find(ch * 128 + e.a);
        if (it == open.end()) continue;
        all[it->second].off = e.t;
        all[it->second].offIx = i;
        open.erase(it);
      }
    }
    std::vector<std::pair<double, double>> dens = drumOn;  // (time, weight)
    for (const N& n : all) dens.push_back({n.on, 1.0});
    std::sort(dens.begin(), dens.end());
    auto busy = [&](double t) {  // onsets a second over [t - 1, t + 2]
      double s = 0;
      for (auto it = std::lower_bound(dens.begin(), dens.end(), std::make_pair(t - 1, -1.0)); it != dens.end() && it->first <= t + 2; ++it)
        s += it->second;
      return s / 3;
    };
    std::vector<size_t> byOn(all.size());
    for (size_t i = 0; i < all.size(); ++i) byOn[i] = i;
    std::sort(byOn.begin(), byOn.end(), [&](size_t a, size_t b) { return all[a].on < all[b].on; });
    std::fill(pg, pg + 16, 0);
    std::set<int> bellCh;
    for (const Event& e : song.ev) {
      if ((e.status & 0xf0) == 0xc0) pg[e.status & 15] = e.a;
      if ((e.status & 0xf0) == 0x90 && (e.status & 15) != 9 && !std::strcmp(forProgram(pg[e.status & 15])->name, "tubular-bells"))
        bellCh.insert(e.status & 15);
    }
    int held = 0, cut = 0;
    double rung = 0;
    bool moved = false;
    for (N& b : all) {
      if (!bellCh.count(b.ch) || b.off < 0 || b.offIx == size_t(-1)) continue;
      const double quiet = std::clamp((8 - busy(b.on)) / 6, 0.0, 1.0);
      double end = b.on + kRing * quiet;
      if (end <= b.off + 0.05) continue;
      // (the same key struck again on its channel: let go just before)
      for (const N& o : all)
        if (o.ch == b.ch && o.key == b.key && o.on > b.on + 1e-6 && o.on < end) end = o.on - 0.002;
      // (the first clashing change after the written end)
      const int pc = b.key % 12;
      bool clash = false;
      for (size_t a = 0; a < byOn.size() && !clash;) {
        const double u = all[byOn[a]].on;
        size_t z = a;
        double s = 0;
        while (z < byOn.size() && all[byOn[z]].on < u + 0.04) {
          const N& o = all[byOn[z]];
          if (&o != &b && u > b.off - 1e-6 && u < end) {
            static const double kDis[12] = {0, 1, 0.35, 0, 0, 0, 0.6, 0, 0, 0, 0.35, 1};
            const double d = o.off > o.on ? o.off - o.on : 0.5;
            s += kDis[(o.key % 12 - pc + 12) % 12] * std::min(1.0, d / 0.5) * (o.key < 48 ? 1.5 : 1.0);
          }
          ++z;
        }
        if (s >= 1) {
          end = std::max(b.off, u - 0.002);
          clash = true;
        }
        a = z;
      }
      // (cut by a clash, the player stops it: the felt fully down, not the half pedal's slow dying
      // out over the clashing chord; PJ_BELLS_CLASHDAMP 0: the half pedal as any release)
      static const bool kStop = knob("PJ_BELLS_CLASHDAMP", 1) > 0;
      if (clash && kStop) song.ev[b.offIx].stop = true;
      if (end <= b.off + 0.05) {
        cut += clash;
        continue;
      }
      song.ev[b.offIx].t = end;
      rung += end - b.on;
      ++held;
      cut += clash;
      moved = true;
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    if (held || cut)
      std::fprintf(stderr, "  (the bells: %d short notes let ring, %.1f s on average; %d cut by a clashing change)\n", held,
                   held ? rung / held : 0.0, cut);
  }
  // The director listens to the last chord (the owner, 2026-11-28: "the director may choose to
  // listen to the last accord a bit longer than prescribed in the music -- especially if it is a
  // middle/low register chord on grand piano, or tubular bells"). The last chord: the pitched
  // notes begun within 60 ms of one another, the last such group. Its notes on the grand piano
  // and the tubular bells, if they lie in the middle or low register (their median key at G4 or
  // under), are held on: x 1.5 and 1.5 s more at G4, x 2 and 3.5 s more two octaves lower (by
  // their median), to at most 7 s more. The sustain pedal on their channel is let go with them.
  // The other parts end as written (a piano left ringing after the band). PJ_FINAL_LISTEN scales
  // the time added (0: as written).
  if (const double kListen = knob("PJ_FINAL_LISTEN", 1); kListen > 0) {
    int pg[16] = {};
    double lastOn = -1;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (kind == 0x90 && e.b > 0 && ch != 9 && !e.skip) lastOn = e.t;
    }
    double from = lastOn;  // (back through notes 60 ms apart)
    for (bool more = lastOn >= 0; more;) {
      more = false;
      for (const Event& e : song.ev)
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) != 9 && !e.skip && e.t < from && e.t >= from - 0.06) {
          from = e.t;
          more = true;
        }
    }
    std::fill(pg, pg + 16, 0);
    std::vector<size_t> ring;  // (its note-ons on the ringing instruments)
    std::vector<int> keys;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || ch == 9 || e.skip || e.t < from - 1e-9) continue;
      const char* nm = forProgram(pg[ch])->name;
      if (std::strcmp(nm, "grand-piano") && std::strcmp(nm, "tubular-bells")) continue;
      ring.push_back(i);
      keys.push_back(e.a);
    }
    if (!ring.empty()) {
      std::sort(keys.begin(), keys.end());
      const int med = keys[keys.size() / 2];
      if (med <= 67) {
        const double low = std::clamp((67 - med) / 24.0, 0.0, 1.0);
        const double factor = 1 + (0.5 + 0.5 * low) * kListen, more = (1.5 + 2.0 * low) * kListen;
        double end = 0;
        int held = 0;
        std::set<int> chans;
        for (size_t i : ring) {
          const Event& on = song.ev[i];
          const int ch = on.status & 15;
          for (size_t q = i + 1; q < song.ev.size(); ++q) {
            Event& off = song.ev[q];
            const int k = off.status & 0xf0;
            if ((off.status & 15) != ch || off.a != on.a || !(k == 0x80 || (k == 0x90 && off.b == 0))) continue;
            const double dur = off.t - on.t;
            off.t = on.t + std::min(dur + 7.0, std::max(dur * factor, dur + more));
            end = std::max(end, off.t);
            ++held;
            chans.insert(ch);
            break;
          }
        }
        // (the pedal let go after the chord, not under it)
        for (Event& e : song.ev)
          if ((e.status & 0xf0) == 0xb0 && e.a == 64 && e.b < 64 && e.t > from && chans.count(e.status & 15) && e.t < end)
            e.t = end;
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        static const char* const kPc[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};
        std::fprintf(stderr, "  (the director listens to the last chord: %d notes of the piano or bells, around %s%d, held to %.1f s)\n",
                     held, kPc[med % 12], med / 12 - 1, end);
      }
    }
  }
  int prog[16] = {};
  std::map<int, int> sounding;  // part -> notes down now
  // The recorders (src/recorders.h): a recorder part on the soprano, alto, tenor or bass, a channel
  // of several by its whole compass, one alone phrase by phrase. Each has a program of its own from
  // here on, one the file does not use (PJ_RECORDERS=0: the alto for everything, folded by octaves).
  if (knob("PJ_RECORDERS", 1) > 0 && findInstrument(kRecorderNames[0])) {
    auto generic = [](const Instrument* in) { return in && std::strcmp(in->name, "recorder") == 0; };
    std::map<int, std::vector<RecorderNote>> lines;  // channel -> its notes
    std::map<int, std::vector<size_t>> at;           // ... and their events
    bool used[128] = {};
    {
      int pr[16] = {};
      std::map<int, size_t> open;  // channel * 128 + key -> its note
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (ch == 9) continue;
        if (kind == 0xc0) pr[ch] = e.a & 127;
        if (kind == 0xc0 || kind == 0x90) used[pr[ch]] = true;
        if (kind != 0x90 && kind != 0x80) continue;
        if (auto it = open.find(ch * 128 + e.a); it != open.end()) { lines[ch][it->second].off = e.t; open.erase(it); }
        if (kind != 0x90 || e.b == 0 || !generic(forProgram(pr[ch]))) continue;
        open[ch * 128 + e.a] = lines[ch].size();
        const bool last = e.cue >= 0 && size_t(e.cue) < dir.cues.size() && dir.cues[e.cue].v[kCuePhraseEnd] > 0.5f;
        lines[ch].push_back({e.t, song.ev.back().t, e.a, last});
        at[ch].push_back(i);
      }
    }
    int slot[kRecorders];
    std::fill(slot, slot + kRecorders, -1);
    std::map<size_t, int> choice;  // a note-on -> its recorder
    for (auto& [ch, ns] : lines) {
      const int phrases = chooseRecorders(&ns, lines.size() > 1, dir.style == Direction::kBaroque);
      int count[kRecorders] = {};
      for (size_t k = 0; k < ns.size(); ++k) {
        choice[at[ch][k]] = ns[k].which;
        ++count[ns[k].which];
      }
      std::string said;
      for (int r = 0; r < kRecorders; ++r) {
        if (!count[r]) continue;
        said += strf("%s%s %d", said.empty() ? "" : ", ", kRecorderNames[r], count[r]);
        // (a program of the pipes first, so that whatever goes by the groups takes it for one)
        static const int kPipes[] = {74, 75, 77, 78, 79, 76, 72, 73};
        for (int q = 0; slot[r] < 0 && q < 8 + 127; ++q) {
          const int pg = q < 8 ? kPipes[q] : 127 - (q - 8);
          if (pg > 0 && !used[pg] && !gRecorderSlot[pg]) slot[r] = pg;
        }
        if (slot[r] >= 0) gRecorderSlot[slot[r]] = findInstrument(kRecorderNames[r]);
      }
      std::fprintf(stderr, "  recorder %2d: %s notes (%s)\n", ch + 1, said.c_str(),
                   lines.size() > 1 && phrases == 1 ? "its channel's whole compass" : strf("%d phrases, each by its compass", phrases).c_str());
    }
    if (!choice.empty()) {
      std::vector<Event> out;
      int now[16], own[16] = {};  // (the program in force; the file's)
      std::fill(now, now + 16, 0);
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) now[ch] = own[ch] = e.a & 127;
        if (kind == 0x90 && e.b > 0 && ch != 9) {
          const auto it = choice.find(i);
          const int want = it != choice.end() && slot[it->second] >= 0 ? slot[it->second] : own[ch];
          if (want != now[ch]) {
            Event pc = e;
            pc.status = uint8_t(0xc0 | ch);
            pc.a = uint8_t(want);
            pc.b = 0;
            pc.cue = -1;
            pc.skip = false;
            out.push_back(pc);
            now[ch] = want;
          }
        }
        out.push_back(e);
      }
      song.ev.swap(out);
    }
  }
  // The flutes' joins (src/joins.h): the key before a slurred or a semi-slurred note held into it, so
  // that its player keeps the air on. Only on one part's line: across two recorders there is no slur.
  {
    struct Held { size_t on, off; int key; bool more; };
    std::map<int, Held> before;  // part -> its last note
    std::map<int, size_t> open;  // channel * 128 + key -> the event that began it
    std::vector<size_t> offOf(song.ev.size(), size_t(-1));
    for (size_t k = 0; k < song.ev.size(); ++k) {
      const Event& e = song.ev[k];
      const int kind = e.status & 0xf0, ck = (e.status & 15) * 128 + e.a;
      if (kind != 0x90 && kind != 0x80) continue;
      if (auto it = open.find(ck); it != open.end()) { offOf[it->second] = k; open.erase(it); }
      if (kind == 0x90 && e.b > 0) open[ck] = k;
    }
    int pr[16] = {}, n = 0;
    std::vector<std::pair<size_t, double>> move;
    for (size_t k = 0; k < song.ev.size(); ++k) {
      const Event& e = song.ev[k];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 || e.b == 0 || ch == 9 || e.skip) continue;
      const Instrument* w = forProgram(pr[ch]);
      if (!w || (w->kind != Kind::kFlute && w->kind != Kind::kDuct && w->kind != Kind::kEndBlown && !planJoinsFor(*w)) || std::strcmp(w->family, "bagpipe") == 0) continue;
      const int id = ch * 128 + pr[ch];
      auto b = before.find(id);
      const bool pan = w->design && w->design->pipes;
      if (b != before.end() && e.cue >= 0 && e.cue < int(dir.cues.size()) && offOf[b->second.on] != size_t(-1)) {
        const Event& on = song.ev[b->second.on];
        const Event& off = song.ev[offOf[b->second.on]];
        const int join = int(std::lround(dir.cues[e.cue].v[kCueJoin]));
        const double gap = e.t - off.t;
        if ((join == 1 || join == 2) && !(pan && dir.cues[e.cue].v[kCueTongue] > 0.5f) && b->second.key != e.a && e.t > on.t + 0.03 && gap > -0.012 && gap < 0.045) {
          move.push_back({offOf[b->second.on], e.t + 0.012});
          ++n;
        }
      }
      before[id] = {k, 0, e.a, false};
    }
    for (const auto& [k, t] : move) {
      song.ev[k].t = t;
    }
    if (n) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  std::map<int, int> noteOwner;  // channel * 128 + key -> part
  // Each note keeps its voice past its key's release while it dies away:
  // the voices a part needs are the notes sounding at once with their tails.
  static const double kTail = std::getenv("PJ_PLAY_TAIL") ? std::atof(std::getenv("PJ_PLAY_TAIL")) : 1.5;  // s
  // (A pad's or a synth effect's release is long, x 2-3 its envelope's, and halo's echo regenerates: at 1.5 s
  // their tails were still -22 .. -48 dB under the held note, cut to nothing by the voice's next note
  // (review/pads.md 4). Their voices are kept PJ_PLAY_PADTAIL s, 4 by default (2026-12-04; 1.5 as before).)
  static const double kPadTail = std::max(kTail, knob("PJ_PLAY_PADTAIL", 4.0));
  auto tailOf = [&](int id) {
    auto pi = parts.find(id);
    if (pi == parts.end() || !pi->second.inst) return kTail;
    const char* fam = pi->second.inst->family;
    return std::strcmp(fam, "pad") == 0 || std::strcmp(fam, "fx") == 0 ? kPadTail : kTail;
  };
  std::map<int, std::vector<BassNote>> bassPart;  // (a synth bass's notes, for the director)
  std::map<int, std::vector<BassNote>> windPart;  // (... a wind's)
  std::map<int, std::vector<BassNote>> synthPart;  // (... a synth lead's, brass's or voice's: one line, one seat?)
  auto synthSeated = [](const Instrument& in) {
    return in.circuit() && (std::strcmp(in.family, "lead") == 0 || std::strcmp(in.family, "brass") == 0 || std::strcmp(in.family, "voice") == 0);
  };
  std::map<int, std::vector<std::pair<double, int>>> busy;  // part -> (time, +1 on / -1 tail's end)
  int skipped = 0, unbuilt = 0;
  // (every channel played on the organ by a plan joins one organ part: its
  // lines are the channels' tracks, the plan gives them their manuals)
  int organPart = -1;
  // (and every channel on one Tonewheel program joins one Tonewheel: both hands and the pedals on one
  // organ through one Rotary, the channels its lines)
  int tonewheelPart = -1;  // (one organ: every channel of the Tonewheel family, whatever its program or remap)
  auto partOf = [&](int ch, int key, int* playKey) -> int {
    if (ch != 9) {
      const Instrument* in = forProgram(prog[ch]);
      if (in && std::strcmp(in->name, "organ-plan") == 0) {
        *playKey = key;
        if (organPart < 0) organPart = ch * 128 + prog[ch];
        return organPart;
      }
      if (in && std::strcmp(in->family, "tonewheel") == 0) {
        *playKey = key;
        if (tonewheelPart < 0) tonewheelPart = ch * 128 + prog[ch];
        return tonewheelPart;
      }
    }
    if (ch == 9) {
      const Drum dr = drumFor(key, kitOf(prog[ch]), song.gs, kitProg(prog[ch]));
      if (!dr.inst || !findInstrument(dr.inst)) return -1;
      *playKey = dr.key;
      return 9 * 128 + drumIndex(dr.inst);
    }
    *playKey = key;
    return ch * 128 + prog[ch];
  };
  for (const Event& e : song.ev) {
    const int ch = e.status & 15, kind = e.status & 0xf0;
    if (kind == 0xc0) prog[ch] = e.a;
    if (kind == 0x90 && e.b > 0) {
      int pk;
      const int id = partOf(ch, e.a, &pk);
      if (id < 0) { ++skipped; continue; }
      if (!parts.count(id)) {
        const Instrument* in = ch == 9 ? findInstrument(drumNames[id - 9 * 128]) : forProgram(prog[ch]);
        if (!in) { ++unbuilt; continue; }
        parts[id].inst = in;
      }
      noteOwner[ch * 128 + e.a] = id;
      parts[id].maxHeld = std::max(parts[id].maxHeld, ++sounding[id]);
      busy[id].push_back({e.t, +1});
      const Instrument& pin = *parts[id].inst;
      if (std::strncmp(pin.name, "synth-bass", 10) == 0) bassPart[id].push_back({e.t, 1e9, e.a});
      // (a wind's part: one player's line, or several's?)
      if (ch != 9 && (pin.kind == Kind::kFlute || pin.kind == Kind::kDuct || pin.kind == Kind::kEndBlown || pin.reed() || pin.lip()) &&
          std::strcmp(pin.family, "bagpipe") != 0 && std::strcmp(pin.family, "brass-section") != 0)
        windPart[id].push_back({e.t, 1e9, e.a});
      if (ch != 9 && synthSeated(pin)) synthPart[id].push_back({e.t, 1e9, e.a});
    } else if (kind == 0x80 || (kind == 0x90 && e.b == 0)) {
      auto it = noteOwner.find(ch * 128 + e.a);
      if (it != noteOwner.end()) {
        --sounding[it->second];
        busy[it->second].push_back({e.t + tailOf(it->second), -1});
        if (auto wp = windPart.find(it->second); wp != windPart.end())
          for (auto n = wp->second.rbegin(); n != wp->second.rend(); ++n)
            if (n->key == e.a && n->off > 1e8) { n->off = e.t; break; }
        if (auto sp = synthPart.find(it->second); sp != synthPart.end())
          for (auto n = sp->second.rbegin(); n != sp->second.rend(); ++n)
            if (n->key == e.a && n->off > 1e8) { n->off = e.t; break; }
        if (auto bp = bassPart.find(it->second); bp != bassPart.end())
          for (auto n = bp->second.rbegin(); n != bp->second.rend(); ++n)
            if (n->key == e.a && n->off > 1e8) { n->off = e.t; break; }
        noteOwner.erase(it);
      }
    }
  }
  for (auto& [k, id] : noteOwner) busy[id].push_back({song.ev.back().t + tailOf(id), -1});  // (never released)
  for (auto& [id, notes] : bassPart) {  // (a synth bass: the full voice, or the clean one under a busy line)
    Part& p = parts.at(id);
    const BassLine bl = bassLine(notes);
    std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, id / 128 + 1, bl.why.c_str());
    if (!bl.clean || std::strstr(p.inst->name, "-clean")) continue;
    if (const Instrument* c = findInstrument((std::string(p.inst->name) + "-clean").c_str())) p.inst = c;
  }
  for (auto& [id, marks] : busy) {
    std::sort(marks.begin(), marks.end(), [](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : a.second < b.second; });
    int now = 0, most = 1;
    for (auto& [t, d] : marks) most = std::max(most, now += d);
    if (parts.count(id)) parts[id].maxPoly = most;
    // (Tines and drums a voice each, with the low keys' second strokes: kTrick below.)
    if (parts.count(id) && id / 128 != 9 && !gReinstrument.empty() && reinstrumented(id % 128, parts[id].inst) &&
        (std::strcmp(parts[id].inst->name, "kalimba") == 0 || std::strcmp(parts[id].inst->name, "steel-drums") == 0)) {
      parts[id].maxPoly = 2 * most;
      parts[id].maxHeld = 2 * parts[id].maxHeld;
    }
  }
  if (!song.title.empty()) std::fprintf(stderr, "%s\n", song.title.c_str());
  std::fprintf(stderr, "%.1f s, %zu parts%s:\n", song.ev.back().t, parts.size(),
               !jazzBand ? "" : shouts ? " (a big band that shouts: the drummer with sticks)" : " (a piano and an upright bass: the snare with brushes)");
  for (auto& [id, p] : parts)
    if (std::strncmp(p.inst->name, "harpsichord", 11) == 0 && !std::getenv("PJ_HPSI_TUNING")) {
      static const char* const kNames[12] = {"C", "C#", "D", "E-flat", "E", "F", "F#", "G", "A-flat", "A", "B-flat", "B"};
      std::fprintf(stderr, "  (the harpsichord tuned just, on %s%s: %s)\n", kNames[song.tonic], song.minor ? " minor" : "",
                   song.keySigned ? "the file's key signature" : "the key its notes fit best");
      break;
    }
  for (auto& [id, p] : parts)
    if (std::strcmp(p.inst->name, "sitar") == 0 && (song.tonic >= 0 || hindustaniPiece().sa >= 0) && knob("PJ_SITAR_SA", 1) > 0) {
      static const char* const kNames[12] = {"C", "C#", "D", "E-flat", "E", "F", "F#", "G", "A-flat", "A", "B-flat", "B"};
      const SitarTuning t = sitarTuning();
      const int sa = (t.shift + 13) % 12;
      const HindustaniPiece& hp = hindustaniPiece();
      if (hp.on && hp.sa >= 0)
        std::fprintf(stderr, "  (the sitar's Sa on %s, the raga's%s)\n", kNames[hp.sa], t.sa == 5 ? ": its open main string" : t.sa ? ": its pancham string and its chikari" : "");
      else
        std::fprintf(stderr, "  (the sitar's Sa on %s, the piece's %s%s %s; its tarafs on the scale)\n", kNames[sa], kNames[song.tonic],
                     song.minor ? " minor" : "", sa == song.tonic ? "the Sa" : "its Pa");
      break;
    }
  // A string band (country, bluegrass): the banjo and the fiddle at least a tenth of the notes, with the acoustic
  // guitars a quarter, and hardly any of an orchestra, brass or distortion guitars. Without drums: bluegrass.
  bool stringBand = false, bluegrass = false;
  double bandPicked = 0;
  {
    int pg[16] = {};
    double all = 0, picked = 0, guitars = 0, others = 0, drums = 0;
    std::map<int, double> byProgram;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
      if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
      ++all;
      if (ch == 9) { ++drums; continue; }
      const int p = pg[ch];
      if (p == 105 || p == 110) ++picked;
      if (p == 24 || p == 25) ++guitars;
      ++byProgram[p];
      if (p == 29 || p == 30 || (p >= 40 && p <= 43) || (p >= 48 && p <= 51) || (p >= 56 && p <= 63) ||
          (p >= 68 && p <= 71) || (p >= 80 && p <= 103))
        ++others;
    }
    int band = 0;  // (a banjo alone is no band)
    for (const auto& [p, c] : byProgram) band += c >= 0.03 * all;
    stringBand = band >= 2 && all >= 100 && picked >= 0.1 * all && picked + guitars >= 0.25 * all && others <= 0.1 * all;
    bluegrass = stringBand && drums < 0.02 * all;
    bandPicked = all > 0 ? 100 * picked / all : 0;
  }
  // The director's share of free playing (src/freeplan.h): a half in bluegrass, for its tradition; all of it elsewhere.
  FreePlan freePlan;
  double tuneFrom = -1;
  if (song.div > 0) {
    const double share = std::clamp(knob("PJ_DIRECTOR_FREE", bluegrass ? 0.5 : 1.0), 0.0, 1.0);
    const double bar = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    double from = -1, end = 0;
    int pg[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
      if ((e.status & 0xf0) != 0x90 || e.b == 0) continue;
      const double b = double(e.tick) / song.div;
      end = std::max(end, b);
      // (the tune begins with the first picker, its pickup before the bar)
      if (from < 0 && ch != 9 && ((pg[ch] >= 24 && pg[ch] <= 31) || pg[ch] == 105)) from = std::ceil(b / bar - 0.01) * bar;
    }
    tuneFrom = from;
    if (from >= 0) freePlan = planFree(share, from, end + 0.01, bar);
    if (!freePlan.on.empty())
      std::fprintf(stderr, "  (the director asks for free playing in %d of %zu fours of bars, the rest picked normally%s)\n", freePlan.count(), freePlan.on.size(),
                   bluegrass ? ", for the tradition" : "");
  }
  // An organ plays in a church, unless -room said otherwise. The timpani belong to a symphony hall
  // (research/timpani.md 12.8b): a piece with timpani plays there, and its organ is then a concert
  // hall's organ, not the timpani brought into a church.
  BandRoom recordRoom;  // (a rock, pop or electronic piece's room)
  RoomSpec jazzRoom;  // (a room between two, by a jazz piece's or a ballad's tempo; below)
  if (!roomGiven) {
    bool organ = false, timpani = false;
    for (auto& [id, p] : parts) {
      if (std::strcmp(p.inst->family, "organ") == 0) organ = true;
      if (id / 128 != 9 && id % 128 == 47) timpani = true;  // (General MIDI program 48, counted from 0)
      // (or a part the track names made timpani: the Christmas Oratorio's "Timpani" track on a
      // drum channel. Its quick, many-voiced choruses under the church's 4 s were messy, the owner
      // 2026-12-12; the concert hall's 2 s keeps them clear. PJ_ROOM_NAMED_TIMP=0: by program only.)
      if (knob("PJ_ROOM_NAMED_TIMP", 1) > 0 && std::strcmp(p.inst->name, "timpani") == 0) timpani = true;
    }
    // Electronic music, pop and rock: a record, mixed in the studio, a ballad's room larger (src/bandroom.h). Before
    // the timpani and the organ: a pop song's one timpani roll does not take it to the concert hall, nor
    // its organ to church. Arabic pop keeps its small hall, a string band its own.
    if (knob("PJ_BAND_ROOM", 1) > 0 && !(tunedToMaqam() && knob("PJ_MAQAM_ROOM", 1) > 0) && !stringBand && room && std::strcmp(room->name, "hall") == 0) {
      BandRoomInput in;
      int prg[16] = {}, kits[128] = {};
      double t0 = -1, t1 = 0, tEnd = 0, beats = 0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) prg[ch] = e.a & 127;
        if (kind != 0x90 || e.b == 0) continue;
        tEnd = std::max(tEnd, e.t);
        if (ch != 9) { ++in.notes[prg[ch]]; continue; }
        ++in.drums[e.a & 127];
        ++kits[prg[9]];
        if (t0 < 0) t0 = e.t;
        t1 = std::max(t1, e.t);
        if (e.a >= 37 && e.a <= 40) in.backs.push_back({e.t, e.b});
      }
      for (size_t i = 0; i < song.tempo.size(); ++i) {
        const double a = song.tempo[i].t, b = i + 1 < song.tempo.size() ? std::min(song.tempo[i + 1].t, tEnd) : tEnd;
        if (b > a) beats += (b - a) / song.tempo[i].len;
      }
      if (beats > 0) in.quarter = tEnd / beats;
      in.kit = int(std::max_element(kits, kits + 128) - kits);
      in.drumSecs = t0 >= 0 ? t1 - t0 : 0;
      in.pop = popPiece() && knob("PJ_POP_ROOM", 1) > 0;
      in.jazz = jazzPiece() || jazzBand;
      recordRoom = bandRoom(in);
    }
    if (recordRoom.studio) {
      jazzRoom = recordRoom.room;
      room = &jazzRoom;
      std::fprintf(stderr, "  (%s)\n", recordRoom.why.c_str());
    } else if (timpani) {
      room = findRoom("concert");
      std::fprintf(stderr, organ ? "  (timpani and an organ: in the concert hall)\n" : "  (timpani: in the concert hall)\n");
    } else if (organ) {
      // (chamber music with an organ under it, a handful of lines: a room, and a positive organ)
      std::vector<OrganNote> on;
      int pg[16] = {};
      for (const Event& e : song.ev) {
        if ((e.status & 0xf0) == 0xc0) pg[e.status & 15] = e.a;
        const Instrument* in = (e.status & 15) == 9 ? nullptr : forProgram(pg[e.status & 15]);
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && in && std::strcmp(in->name, "organ-plan") == 0)
          on.push_back({e.track, long(e.tick), long(e.tick) + song.div, e.a});
      }
      const OrganCompany company = organCompany(song);
      // (A dense piece, or a dense passage anywhere in it: the organ is a concert hall's, not a
      // church's. The owner, 2026-12-12: the Christmas Oratorio's quick, many-voiced choruses
      // were messy under the church's 4 s. The most notes begun in any 4 s, the church's
      // reverberation time, over 4: the oratorio's six parts 41-62 a second, the Passacaglia
      // BWV 582's last variations 52; every other organ piece of the collection 33 or fewer, its
      // trio sonatas 13-18. PJ_ORGAN_DENSE: the threshold in notes a second, 0: always the church.)
      // (An organ alone stays in the church however dense, the owner 2026-12-12: its music is
      // written for the church's room, the Passacaglia's last variations too.)
      const double denseAt = knob("PJ_ORGAN_DENSE", 36.0);
      bool organOnly = true;
      for (auto& [pid, pp] : parts)
        if (std::strcmp(pp.inst->family, "organ") != 0) organOnly = false;
      double densest = 0;
      if (denseAt > 0) {
        std::vector<double> ts;
        for (const Event& e : song.ev)
          if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) != 9) ts.push_back(e.t);
        std::sort(ts.begin(), ts.end());
        for (size_t i = 0, j = 0; i < ts.size(); ++i) {
          while (ts[i] - ts[j] > 4.0) ++j;
          densest = std::max(densest, (i - j + 1) / 4.0);
        }
      }
      if (!on.empty() && organIsContinuo(on, company) && organCompanyIsChamber(company)) {
        room = findRoom("hall");
        std::fprintf(stderr, "  (chamber music over an organ's continuo: in the hall, on a positive organ)\n");
      } else if (!organOnly && dir.style == Direction::kBaroque && knob("PJ_CANTATA_ROOM", 1) > 0) {
        // Baroque cantata/oratorio with organ + orchestra/choir (OrchestraReview Together p.1535):
        // Bach's occupied Thomaskirche sat near 1.8-2.0 s, not a 4.0 s stone cathedral that smears 3/8 runs.
        room = findRoom("concert");
        std::fprintf(stderr, "  (Baroque cantata/oratorio with organ: in the concert/Thomaskirche acoustic)\n");
      } else if (denseAt > 0 && densest >= denseAt && !organOnly) {
        room = findRoom("concert");
        std::fprintf(stderr, "  (an organ, but dense: %.0f notes a second at the most: in the concert hall, on its organ)\n", densest);
      } else {
        room = findRoom("church");
        std::fprintf(stderr, "  (an organ: in the church)\n");
      }
    } else if (tunedToMaqam() && knob("PJ_MAQAM_ROOM", 1) > 0) {
      // (Arabic and Middle Eastern music: a smaller hall, the owner 2026-11-30: a house's, not a concert's.
      // Arabic pop too. PJ_MAQAM_ROOM=0: the hall, or pop's studio, as before.)
      room = findRoom("smallhall");
      std::fprintf(stderr, "  (Arabic or Middle Eastern music: in the small hall)\n");
    } else if (popPiece() && knob("PJ_POP_ROOM", 1) > 0) {
      // (Pop is a studio's sound, its reverberation modest for every instrument (the owner,
      // 2026-11-29); PopDrums.md 0. PJ_POP_ROOM=0: the hall as before.)
      room = findRoom("studio");
      std::fprintf(stderr, "  (pop: in the studio, the reverberation kept modest)\n");
    } else if ((jazzPiece() || jazzBand) && room && std::strcmp(room->name, "hall") == 0 && knob("PJ_JAZZ_ROOM", 1) > 0) {
      // (Jazz by its tempo, the owner 2026-11-30: "fast jazz should use small hall, ballads can still
      // use the hall"; and of a piece at 190 a minute: "better with small hall". The hall's 1.8 s
      // runs fast notes together. A ballad (the director's: under PJ_JAZZ_ROOM_SLOW 80 a minute)
      // keeps the hall; from PJ_JAZZ_ROOM_FAST 160 a minute up the small hall; between them a
      // room between the two, its volume, decay and microphone distance their geometric means
      // by the tempo's logarithm. The tempo: the quarter's length over the piece, as the director
      // takes it. PJ_JAZZ_ROOM=0: the hall as before.)
      double tEnd = 0;
      for (const Event& e : song.ev)
        if ((e.status & 0xf0) == 0x90 && e.b > 0) tEnd = std::max(tEnd, e.t);
      double beats = 0;
      for (size_t i = 0; i < song.tempo.size(); ++i) {
        const double t0 = song.tempo[i].t, t1 = i + 1 < song.tempo.size() ? std::min(song.tempo[i + 1].t, tEnd) : tEnd;
        if (t1 > t0) beats += (t1 - t0) / song.tempo[i].len;
      }
      const double bpm = tEnd > 0 && beats > 0 ? 60 * beats / tEnd : 120;
      const double slow = knob("PJ_JAZZ_ROOM_SLOW", 80), fast = std::max(knob("PJ_JAZZ_ROOM_FAST", 160), slow + 1);
      const double f = std::clamp(std::log(bpm / slow) / std::log(fast / slow), 0.0, 1.0);
      if (f > 0) {
        const RoomSpec& a = *room;
        const RoomSpec& b = *findRoom("smallhall");
        jazzRoom = f >= 1 ? b : a;
        if (f < 1) {
          jazzRoom.volume = a.volume * std::pow(b.volume / a.volume, f);
          jazzRoom.rt60 = a.rt60 * std::pow(b.rt60 / a.rt60, f);
          jazzRoom.listener = a.listener * std::pow(b.listener / a.listener, f);
        }
        room = &jazzRoom;
        std::fprintf(stderr, f >= 1 ? "  (fast jazz, %.0f a minute: in the small hall (%.0f m3, %.2f s))\n"
                                    : "  (jazz at %.0f a minute: in a room between the hall and the small hall (%.0f m3, %.2f s))\n",
                     bpm, jazzRoom.volume, jazzRoom.rt60);
      } else {
        std::fprintf(stderr, "  (a jazz ballad, %.0f a minute: in the hall)\n", bpm);
      }
    } else if (room && std::strcmp(room->name, "hall") == 0 && knob("PJ_STRINGBAND_ROOM", 1) > 0) {
      // (Country and bluegrass, a string band, read above. The owner,
      // 2026-12-01, of Wabash: "should be played in a smaller hall or studio". PJ_STRINGBAND_ROOM=0: the
      // hall as before; 2: the studio.)
      if (stringBand) {
        const bool studio = knob("PJ_STRINGBAND_ROOM", 1) >= 2;
        room = findRoom(studio ? "studio" : "smallhall");
        std::fprintf(stderr, "  (a string band, the banjo and the fiddle %.0f %% of the notes: in the %s)\n", bandPicked,
                     studio ? "studio" : "small hall");
      }
    }
  }
  // The guitars' tunings and capos, once a part for the piece (src/gtrtune.h, research/guitar_tuning_capo.md): the director's
  // choice from the style, the key and its mode, the mood, the complexity (the priors) and the notes (the open strings against
  // the piece's sound, the part on the strings). PJ_GTR_TUNING, PJ_GTR_CAPO, PJ_GTR_RULE. Standard without a capo: nothing changes.
  std::map<int, GuitarTuning> guitarTunings;
  // The electric basses' tunings, once a part for the piece (src/basstune.h): standard, drop D, or the five-string, from the part's
  // notes under E1 and the style. PJ_EBASS_TUNING. Standard: nothing changes.
  std::map<int, BassTuning> bassTunings;
  {
    std::vector<TuneNote> all;
    std::map<int, std::vector<TuneNote>> byPart;
    std::map<int, std::pair<size_t, int>> on;  // (channel * 128 + key -> the note, its part)
    int prg[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (e.status >= 0xf0) continue;
      if (kind == 0xc0) prg[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80) || e.skip) continue;
      const int k = ch * 128 + e.a;
      if (auto it = on.find(k); it != on.end()) {
        all[it->second.first].off = e.t;
        on.erase(it);
      }
      if (kind == 0x90 && e.b > 0) {
        on[k] = {all.size(), ch * 128 + prg[ch]};
        all.push_back({e.t, e.t + 0.25, e.a, e.b});
      }
    }
    std::vector<int> partOf(all.size(), -1);
    {
      // (each note's part, by the program in force at its start)
      int pr[16] = {};
      size_t n = 0;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (e.status >= 0xf0) continue;
        if (kind == 0xc0) pr[ch] = e.a;
        if (ch == 9 || kind != 0x90 || e.b == 0 || e.skip) continue;
        if (n < all.size()) partOf[n++] = ch * 128 + pr[ch];
      }
    }
    for (size_t i = 0; i < all.size(); ++i) byPart[partOf[i]].push_back(all[i]);
    std::vector<double> qs;
    for (const Song::Tempo& x : song.tempo) qs.push_back(x.len);
    std::sort(qs.begin(), qs.end());
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || byPart[id].empty()) continue;
      TuneInput in;
      in.inst = p.inst->name;
      in.part = byPart[id];
      in.all = all;
      in.tonic = song.tonic;
      in.minor = song.minor;
      in.quarter = qs.empty() ? 0.5 : qs[qs.size() / 2];
      in.jazz = jazzPiece();
      in.amped = ampedPiece();
      in.pop = popPiece();
      in.latin = latinPiece;
      in.stringBand = stringBand;
      in.bluegrass = bluegrass;
      in.ballad = dir.ballad;
      in.frets = guitarSpec(*p.inst).frets;
      const TuneChoice c = chooseGuitarTuning(in);
      std::fprintf(stderr, "  guitar  %2d: %s tuned: %s\n", id / 128 + 1, p.inst->name, c.summary.c_str());
      if (!c.t.standard()) guitarTunings[id] = c.t;
    }
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !(electricBassInstrument(*p.inst) || fretlessBassInstrument(*p.inst)) || byPart[id].empty()) continue;
      BassTuneInput in;
      in.inst = p.inst->name;
      in.part = byPart[id];
      in.jazz = jazzPiece();
      in.amped = ampedPiece();
      in.pop = popPiece();
      in.latin = latinPiece;
      in.ballad = dir.ballad;
      const BassTuneChoice c = chooseBassTuning(in);
      std::fprintf(stderr, "  bass    %2d: %s tuned: %s\n", id / 128 + 1, p.inst->name, c.summary.c_str());
      if (!c.t.standard()) bassTunings[id] = c.t;
    }
    if (knob("PJ_GTR_CHOOSEONLY", 0) > 0) std::exit(0);  // (the choice alone, for surveys: tools/gtrtune_survey.py)
  }
  auto bassTuningOf = [&](int id) { auto it = bassTunings.find(id); return it == bassTunings.end() ? BassTuning() : it->second; };
  auto tuningOf = [&](int id) { auto it = guitarTunings.find(id); return it == guitarTunings.end() ? GuitarTuning() : it->second; };
  // The grand's strike place in its middle register (src/pianostrike.h, GrandPiano.md 10): the director's, once for the piece by
  // its key and mode (PJ_PIANO_STRIKEMODE), or note by note by the roughness (PJ_PIANO_STRIKENOTE); both off: as before.
  {
    static const bool kMode = knob("PJ_PIANO_STRIKEMODE", 0) != 0, kNote = knob("PJ_PIANO_STRIKENOTE", 0) != 0;
    bool grand = false;
    for (auto& [id, p] : parts) grand = grand || (id / 128 != 9 && std::strcmp(p.inst->name, "grand-piano") == 0);
    if (grand && (kMode || kNote)) {
      std::vector<StrikeNote> all;
      std::map<int, size_t> on;
      int pr[16] = {};
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (e.status >= 0xf0) continue;
        if (kind == 0xc0) pr[ch] = e.a;
        if (ch == 9 || (kind != 0x90 && kind != 0x80) || e.skip) continue;
        if (auto it = on.find(ch * 128 + e.a); it != on.end()) {
          all[it->second].off = e.t;
          on.erase(it);
        }
        if (kind == 0x90 && e.b > 0) {
          on[ch * 128 + e.a] = all.size();
          all.push_back({e.t, e.t + 0.25, long(e.tick), e.a, e.b, ch * 128 + pr[ch]});
        }
      }
      double base = strikeMidOwn() > 0 ? strikeMidOwn() : 8;  // (PJ_PIANO_MIDSTRIKE or 1/8, held to the range)
      if (kMode) {
        const PieceStrike ps = choosePieceStrike(all);
        std::fprintf(stderr, "  grand piano's strike place (by the key): %s\n", ps.why.c_str());
        // (1/8 by the key is "the grand's own": with the Steinway D's places, PJ_PIANO_STRIKETABLE, those stay)
        if (ps.n > 0 && !(ps.n == 8 && strikeTableOn() && strikeClamp(8) == 8)) setPianoPieceStrike(base = strikeClamp(ps.n));
      }
      if (kNote) {
        std::vector<double> qs;
        for (const Song::Tempo& x : song.tempo) qs.push_back(x.len);
        std::sort(qs.begin(), qs.end());
        const bool style = !jazzPiece() && !ampedPiece();
        const auto t0 = std::chrono::steady_clock::now();
        for (auto& [id, p] : parts) {
          if (id / 128 == 9 || std::strcmp(p.inst->name, "grand-piano") != 0) continue;
          NoteStrikes ns = planNoteStrikes(all, id, base, style, qs.empty() ? 0.5 : qs[qs.size() / 2]);
          std::fprintf(stderr, "  piano   %2d: the strike place note by note: %s\n", id / 128 + 1, ns.summary.c_str());
          p.strikes = std::move(ns.at);
          p.strikeWhy = std::move(ns.why);
        }
        std::fprintf(stderr, "  (the strike places planned in %.0f ms)\n", 1e3 * std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count());
      }
    }
    if (knob("PJ_PIANO_STRIKECHOOSEONLY", 0) > 0) std::exit(0);  // (the choice alone, for surveys)
  }
  // An overdriven or distortion guitar's part read for a riff (src/riffplan.h): bare fingers into the
  // cocked wah, or the pick and the stack.
  std::map<int, RiffPlan> riffPlans;
  for (auto& [id, p] : parts) {
    const PlanTuning tunedRiff(tuningOf(id));
    const bool od = std::strcmp(p.inst->name, "overdriven-guitar") == 0, dist = std::strcmp(p.inst->name, "distortion-guitar") == 0;
    if ((!od && !dist) || id / 128 == 9) continue;
    const int ch = id / 128, prog = id % 128;
    auto beatAt = [&](double t) {
      if (song.tempo.empty()) return t / 0.5;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    int pr = 0;
    std::vector<RiffNote> notes;
    std::vector<double> quarters;
    std::map<int, size_t> on;
    for (const Event& e : song.ev) {
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog) continue;
        on[e.a] = notes.size();
        const double b = beatAt(e.t);
        notes.push_back({e.t, e.t + 0.2, b, b + 0.4, e.a, e.b});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          notes[it->second].offBeat = beatAt(e.t);
          on.erase(it);
        }
      }
    }
    for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
    if (notes.empty() || quarters.empty()) continue;
    std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
    std::vector<RiffBand> band;
    // (A channel doubling the part, most of its notes the part's own at its own time, is not the band.)
    int all[16] = {}, same[16] = {};
    for (const RiffHeard& h : riffHeard) {
      if (h.ch == ch) continue;
      ++all[h.ch];
      auto it = std::lower_bound(notes.begin(), notes.end(), h.n.t - 0.03, [](const RiffNote& n, double v) { return n.t < v; });
      for (; it != notes.end() && it->t < h.n.t + 0.03; ++it)
        if (it->key == h.n.key) { ++same[h.ch]; break; }
    }
    for (const RiffHeard& h : riffHeard)
      if (h.ch != ch && 2 * same[h.ch] < all[h.ch]) band.push_back(h.n);
    RiffPlan plan = planRiff(notes, riffHits, quarters[quarters.size() / 2], jazzPiece(), song.tonic, band);
    if (!plan.summary.empty()) std::fprintf(stderr, "  guitar  %2d: %s\n", ch + 1, plan.summary.c_str());
    if (plan.riff) riffPlans[id] = std::move(plan);
  }
  // A part written for another instrument, laid out on a guitar (src/guitarfit.h): what is left out, what is let go early.
  std::map<int, std::vector<FitPlace>> guitarPlaces;
  for (auto& [id, p] : parts) {
    const PlanTuning tunedFit(tuningOf(id));
    static const bool kFit = knob("PJ_FIT", 1) > 0;
    if (!kFit || gReinstrument.empty() || id / 128 == 9 || !guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || !reinstrumented(id % 128, p.inst)) continue;
    const int ch = id / 128, prog = id % 128;
    int pr = 0;
    std::vector<FitNote> notes;
    std::vector<std::pair<size_t, size_t>> where;
    std::map<int, size_t> on;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog || e.skip) continue;
        on[e.a] = notes.size();
        notes.push_back({e.t, e.t + 0.2, e.a, e.b});
        where.push_back({i, size_t(-1)});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          where[it->second].second = i;
          on.erase(it);
        }
      }
    }
    if (notes.empty()) continue;
    // (White-key glissandi: gone over to one finger's glide; their other keys left out.)
    struct Added { double t, off; int key, vel; };
    std::vector<Added> added;
    std::vector<std::pair<double, std::pair<int, std::pair<double, double>>>> glides;  // (t, key, to, secs)
    bool moved = false;
    {
      const GuitarSpec spec = retuned(guitarSpec(*p.inst), tuningOf(id));
      const OpenStrings kOpenKey;
      const std::vector<FitGliss> gl = findGlissandi(notes, spec);
      std::vector<char> gone(notes.size(), 0);
      std::vector<FitNote> more;
      for (const FitGliss& g : gl) {
        for (size_t k = 1; k + 1 < g.notes.size(); ++k) gone[size_t(g.notes[k])] = 1;
        const int a = g.notes.front(), b = g.notes.back();
        // (A first key over the top fret rings until the glide begins.)
        if (!g.first) {
          notes[a].off = std::max(notes[a].off, g.parts[0].t);
          if (where[a].second != size_t(-1)) { song.ev[where[a].second].t = notes[a].off; moved = true; }
        }
        const double endOff = notes[b].off;
        const int lastString = g.parts.back().string;
        // (The last key: picked again if it is held, else only arrived at.)
        const bool land = g.last && endOff - notes[b].t <= 0.3;
        if (land) gone[size_t(b)] = 1;
        else if (g.last) notes[b].string = lastString;
        for (size_t k = 0; k < g.parts.size(); ++k) {
          const FitGliss::Part& q = g.parts[k];
          const double off = k + 1 == g.parts.size() && land ? std::max(endOff, q.off + 0.05) : q.off;
          if (k == 0 && g.first) {
            notes[a].off = off;
            notes[a].string = q.string;
            if (where[a].second != size_t(-1)) { song.ev[where[a].second].t = off; moved = true; }
          } else {
            more.push_back({q.t, off, q.from, q.vel, q.string});
            added.push_back({q.t, off, q.from, k ? std::max(1, int(0.8 * q.vel)) : q.vel});
          }
          glides.push_back({q.t, {q.from, {double(q.to - kOpenKey[q.string]), std::max(0.04, q.off - q.t)}}});
        }
      }
      if (!gl.empty()) {
        std::fprintf(stderr, "  %s %2d: %zu white-key glissandi glided down the neck\n", p.inst->name, ch + 1, gl.size());
        std::vector<std::pair<FitNote, std::pair<size_t, size_t>>> all;
        for (size_t j = 0; j < notes.size(); ++j) {
          if (gone[j]) {
            song.ev[where[j].first].skip = true;
            if (where[j].second != size_t(-1)) song.ev[where[j].second].skip = true;
          } else all.push_back({notes[j], where[j]});
        }
        for (const FitNote& n : more) all.push_back({n, {size_t(-1), size_t(-1)}});
        std::stable_sort(all.begin(), all.end(), [](const auto& x, const auto& y) { return x.first.t < y.first.t; });
        notes.clear();
        where.clear();
        for (const auto& x : all) { notes.push_back(x.first); where.push_back(x.second); }
      }
    }
    std::string said;
    std::vector<FitPlace> places = fitGuitar(notes, retuned(guitarSpec(*p.inst), tuningOf(id)), &said);
    for (const auto& g : glides)
      for (FitPlace& q : places)
        if (q.key == g.second.first && std::fabs(q.t - g.first) < 1e-6 && q.string >= 0) { q.glideTo = g.second.second.first; q.glideSecs = g.second.second.second; }
    for (size_t j = 0; j < places.size(); ++j) {
      if (where[j].first == size_t(-1)) continue;  // (a glide's own note)
      if (places[j].string < 0) song.ev[where[j].first].skip = true;
      else if (places[j].cut > 0 && where[j].second != size_t(-1) && places[j].cut < song.ev[where[j].second].t) {
        song.ev[where[j].second].t = std::max(places[j].cut - 0.005, notes[j].t + 0.02);
        moved = true;
      }
    }
    for (const Added& x : added) {
      Event e{x.t, 0, uint8_t(0x90 | ch), uint8_t(x.key), uint8_t(x.vel)};
      song.ev.push_back(e);
      e.t = x.off;
      e.status = uint8_t(0x80 | ch);
      e.b = 0;
      song.ev.push_back(e);
      moved = true;
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, said.c_str());
    guitarPlaces[id] = std::move(places);
  }
  // The jazz guitarist's reading of its part (src/jazzplan.h): its moves and added notes into the events,
  // its touch to the player.
  std::map<int, JazzPlan> jazzPlans;
  for (auto& [id, p] : parts) {
    // (The other guitarists: the joins and the pick's way alone, lineManner(); not the riff's, which has its own plan.)
    const bool jazzGuitar = std::strcmp(p.inst->name, "jazz-guitar") == 0;
    if ((!jazzGuitar && (!guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || riffPlans.count(id) || knob("PJ_GUITAR_JOINS", 1) <= 0)) || id / 128 == 9 || song.tempo.empty()) continue;
    const int ch = id / 128, prog = id % 128;
    auto beatAt = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    int pr = 0;
    std::vector<JazzNote> notes;
    std::vector<std::pair<size_t, size_t>> where;  // (each note's events: on, off)
    std::map<int, size_t> on;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog || e.skip) continue;
        on[e.a] = notes.size();
        // (The beat as written: what the swing and the pocket moved is still on the grid.)
        const double b = e.tick > 0 && song.div > 0 ? double(e.tick) / song.div : beatAt(e.t);
        const auto lag = jazzLag.find({ch, e.tick});
        notes.push_back({e.t, e.t + 0.2, b, b + 0.4, e.a, e.b, lag != jazzLag.end() ? lag->second : 0.0});
        where.push_back({i, size_t(-1)});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          notes[it->second].offBeat = beatAt(e.t);
          where[it->second].second = i;
          on.erase(it);
        }
      }
    }
    if (notes.empty()) continue;
    std::vector<double> quarters;
    for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
    std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
    std::vector<RiffBand> band;
    for (const RiffHeard& h : riffHeard)
      if (h.ch != ch) band.push_back(h.n);
    const double barBeats = song.barTicks > 0 && song.div > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    JazzTime clock = jazzClock;
    clock.scale = latinPiece ? 0.3 : 1.0;
    {
      int pp[16] = {};
      for (const Event& e : song.ev) {
        const int c = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pp[c] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        const double b = beatAt(e.t);
        if (c == 9) clock.drums.push_back({e.t, b, e.a, e.b});
        else if (c != ch && (c == bassChannel || (pp[c] >= 32 && pp[c] <= 39)) && !e.dead && !e.thump) clock.basses.push_back({e.t, b, e.a, e.b});
      }
    }
    JazzManner manner = jazzGuitar ? JazzManner{} : lineManner(p.inst->name);
    if (!jazzGuitar) manner.free = freePlan;
    const PlanTuning tunedJazz(tuningOf(id));
    const JazzPlan plan = planJazzGuitar(notes, band, quarters[quarters.size() / 2], barBeats, song.tonic, !jazzGuitar || jazzPiece() || jazzTime || jazzBand, 20 - tuningOf(id).capo, clock,
                                          manner);
    if (!plan.on) continue;
    std::fprintf(stderr, "  guitar  %2d: %s: %s\n", ch + 1, jazzGuitar ? "the jazz guitarist" : p.inst->name, plan.summary.c_str());
    for (const JazzMove& m : plan.moves)
      for (size_t j = 0; j < notes.size(); ++j)
        if (notes[j].key == m.key && notes[j].t == m.t) {
          // (A key struck again: never before it was let go, never past its own release.)
          const double off = where[j].second == size_t(-1) ? 1e18 : notes[j].off;
          if (off > notes[j].t + 0.005) song.ev[where[j].first].t = std::clamp(m.t + m.dt, 0.0, std::max(notes[j].t, off - 0.02));
          if (m.len > 0 && where[j].second != size_t(-1)) {
            Event& o = song.ev[where[j].second];
            o.t = std::clamp(song.ev[where[j].first].t + m.len, song.ev[where[j].first].t + 0.03, o.t);
          }
          for (size_t k = j; k-- > 0 && notes[j].t - notes[k].t < 4;)
            if (notes[k].key == m.key) {
              if (where[k].second != size_t(-1)) song.ev[where[k].second].t = std::min(song.ev[where[k].second].t, song.ev[where[j].first].t - 0.002);
              break;
            }
        }
    for (const JazzDrop& d : plan.drops)
      for (size_t j = 0; j < notes.size(); ++j)
        if (notes[j].key == d.key && notes[j].t == d.t) song.ev[where[j].first].skip = true;
    for (const JazzAdd& a : plan.adds) {
      Event e{a.t, 0, uint8_t(0x90 | ch), uint8_t(a.key), uint8_t(a.vel)};
      if (a.t < 0) continue;
      song.ev.push_back(e);
      e.t = a.off;
      e.status = uint8_t(0x80 | ch);
      e.b = 0;
      song.ev.push_back(e);
    }
    if (!plan.moves.empty() || !plan.adds.empty())
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    jazzPlans[id] = plan;
  }
  // The banjo's phrases, freer at their extremes (the owner, 2026-12-01: "the last note of the phrase could be delayed
  // more by 5-10 ms, and the first 10 ms earlier"). A phrase: four strokes or more, up to a silence of half a
  // beat, or, after two bars, a stroke half as long again as its usual ones. The first stroke PJ_BANJO_EARLY ms
  // early, the last PJ_BANJO_LATE .. twice that late (the most before a silence); their neighbours lean 0.3 as far.
  // A part on the grid only: one played in has its own phrasing. PJ_BANJO_PHRASE scales it (0: none).
  std::map<int, std::vector<BanjoSlur>> banjoSlurs;
  const double banjoPhrase = knob("PJ_BANJO_PHRASE", 1);
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || (popPiece() && !stringBand) || (banjoPhrase <= 0 && knob("PJ_BANJO_TIME", 1) <= 0 && knob("PJ_BANJO_SLUR", 1) <= 0) || song.div <= 0 || std::strcmp(p.inst->name, "banjo") != 0) continue;
    const int ch = id / 128, prog = id % 128;
    struct Stroke { double b, end; std::vector<std::pair<size_t, size_t>> ev; };
    std::vector<Stroke> st;
    std::map<int, std::pair<size_t, size_t>> on;  // (key -> the stroke, its note)
    int pr = 0, grid = 0, notes = 0;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if (e.status >= 0xf0 || (e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog || e.skip) continue;
        const double b = double(e.tick) / song.div;
        ++notes;
        grid += std::fabs(b * 12 - std::round(b * 12)) < 0.13 || std::fabs(b * 16 - std::round(b * 16)) < 0.17;
        if (st.empty() || b - st.back().b > 0.06) st.push_back({b, b, {}});
        st.back().ev.push_back({i, size_t(-1)});
        on[e.a] = {st.size() - 1, st.back().ev.size() - 1};
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it == on.end()) continue;
        Stroke& x = st[it->second.first];
        x.ev[it->second.second].second = i;
        x.end = std::max(x.end, double(e.tick) / song.div);
        on.erase(it);
      }
    }
    if (st.size() < 4 || grid < 0.8 * notes) continue;
    const double bar = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    std::vector<BanjoStroke> bs;
    for (const Stroke& x : st) {
      BanjoStroke y{x.b, x.end, 0.5, {}};
      size_t q = 0;
      while (q + 1 < song.tempo.size() && song.tempo[q + 1].beat <= x.b) ++q;
      if (!song.tempo.empty()) y.spb = song.tempo[q].len;
      for (const auto& nv : x.ev) y.keys.push_back(song.ev[nv.first].a);
      std::sort(y.keys.begin(), y.keys.end());
      y.vel = 0;
      for (const auto& nv : x.ev) y.vel = std::max(y.vel, int(song.ev[nv.first].b));
      bs.push_back(y);
    }
    const BanjoPlan bplan = planBanjo(bs, bar, freePlan, ch, stringBand && !jazzPiece(), stringBand);
    const std::vector<double>& dt = bplan.dt;
    const int phrases = bplan.phrases;
    for (size_t k = 0; k < st.size(); ++k) {
      if (dt[k] == 0) continue;
      for (auto& [n, o] : st[k].ev) {
        Event& e = song.ev[n];
        const double was = e.t;
        e.t = std::max(0.0, was + dt[k]);
        if (o == size_t(-1)) continue;
        // (A later last stroke is as long as it was, but a key struck again at once is let go first.)
        if (dt[k] > 0) song.ev[o].t += dt[k];
        song.ev[o].t = std::max(song.ev[o].t, e.t + 0.02);
      }
    }
    // (A key struck again: let go before it.)
    for (size_t k = 0; k < st.size(); ++k)
      for (auto& [n, o] : st[k].ev) {
        if (o == size_t(-1)) continue;
        for (size_t q = k + 1; q < st.size() && st[q].b < st[k].end + 0.2; ++q)
          for (auto& [n2, o2] : st[q].ev)
            if (song.ev[n2].a == song.ev[n].a && song.ev[o].t > song.ev[n2].t - 0.002)
              song.ev[o].t = std::max(song.ev[n].t + 0.005, song.ev[n2].t - 0.002);
      }
    for (size_t k = 0; k < st.size(); ++k) {
      BanjoSlur q = bplan.slurs.empty() ? BanjoSlur{} : bplan.slurs[k];
      if (q.string < 0 || st[k].ev.size() != 1) continue;
      q.t = song.ev[st[k].ev[0].first].t;
      banjoSlurs[id].push_back(q);
    }
    if (phrases > 0 || !banjoSlurs[id].empty() || std::any_of(dt.begin(), dt.end(), [](double x) { return x != 0; })) {
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::fprintf(stderr, "  banjo   %2d: %s\n", ch + 1, bplan.summary.c_str());
    }
  }
  // The clavi's key repeated with no gap: let go 15 ms before its next stroke (30 % of the time between them at most), the
  // tangent off the string as the new one comes, which so sounds on its beat (src/clavi.cc noteOn).
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || std::strncmp(p.inst->name, "clavi", 5) != 0) continue;
    std::map<int, std::pair<size_t, size_t>> last;  // (a key's last note-on and its end)
    bool moved = false;
    int pg = 0;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if (e.status >= 0xf0 || (e.status & 15) != id / 128) continue;
      if (kind == 0xc0) pg = e.a;
      if (pg != id % 128 || (kind != 0x90 && kind != 0x80)) continue;
      auto l = last.find(e.a);
      if (kind == 0x90 && e.b > 0) {
        if (e.skip) continue;
        if (l != last.end() && l->second.second != size_t(-1)) {
          const double from = song.ev[l->second.first].t, latest = e.t - std::min(0.015, 0.3 * (e.t - from));
          if (Event& off = song.ev[l->second.second]; off.t > latest) off.t = latest, moved = true;
        }
        last[e.a] = {i, size_t(-1)};
      } else if (l != last.end()) {
        l->second.second = i;
      }
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // The bassist's left hand (src/bassplan.h): jazz or a blues, by the piece.
  std::map<int, std::vector<BassOrn>> bassOrns;
  std::vector<std::pair<int, std::vector<BassOrnNote>>> bassLines;  // (the lines planned, by channel)
  bool bluesRead = false;  // (the bass's blues reading: the guitars' blue third, their slide)
  if (knob("PJ_BASS_ORN", 1) > 0 && song.div > 0 && !song.tempo.empty())
    for (auto& [id, p] : parts) {
      const bool upright = std::strcmp(p.inst->name, "double-bass") == 0, electric = std::strcmp(p.inst->name, "electric-bass") == 0 || std::strcmp(p.inst->name, "pick-bass") == 0;
      // (a fretless or a slap bass: heard for the blues, its left hand its own)
      const bool readOnly = std::strcmp(p.inst->name, "fretless-bass") == 0 || slapBassInstrument(*p.inst) > 0;
      if (id / 128 == 9 || (!upright && !electric && !readOnly)) continue;
      const int ch = id / 128, prog = id % 128;
      std::vector<BassOrnNote> bn;
      std::vector<std::pair<size_t, size_t>> at;
      std::vector<BassOrnBand> band;
      std::map<int, size_t> on, bandOn;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int c = e.status & 15, kind = e.status & 0xf0;
        if (e.status >= 0xf0) continue;
        if (kind == 0xc0) pg[c] = e.a;
        if (c == 9 || (kind != 0x90 && kind != 0x80)) continue;
        if (c == ch && pg[c] == prog) {
          if (kind == 0x90 && e.b > 0 && !e.skip) {
            on[e.a] = bn.size();
            bn.push_back({e.t, e.t + 0.3, double(e.tick) / song.div, e.a, e.b, e.dead || e.thump});
            at.push_back({i, size_t(-1)});
          } else if (auto o = on.find(e.a); o != on.end() && (kind == 0x80 || e.b == 0)) {
            bn[o->second].off = e.t;
            at[o->second].second = i;
            on.erase(o);
          }
        } else if (c != ch) {
          if (kind == 0x90 && e.b > 0 && !e.skip) {
            bandOn[c * 128 + e.a] = band.size();
            band.push_back({e.t, e.t + 0.3, e.a});
          } else if (auto o = bandOn.find(c * 128 + e.a); o != bandOn.end() && (kind == 0x80 || e.b == 0)) {
            band[o->second].off = e.t;
            bandOn.erase(o);
          }
        }
      }
      if (bn.size() < 8) continue;
      std::vector<double> quarters;
      for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
      std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
      const double q = quarters[quarters.size() / 2], bar = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
      std::string why;
      const bool blues = readsBlues(bn, band, bar, &why);
      bluesRead = bluesRead || blues;
      static const bool kLatinOrn = knob("PJ_BASS_ORN_LATIN", 0) > 0;  // (1: the swing school's left hand in Latin jazz too, as before)
      const int style = knob("PJ_BASS_ORN_STYLE", -1) >= 0 ? int(knob("PJ_BASS_ORN_STYLE", -1)) : blues ? 2 : (jazzPiece() || jazzBand) && !(latinPiece && !kLatinOrn) ? 1 : 0;  // (PJ_BASS_ORN_STYLE: tests, 0 .. 2)
      if (style == 0 || readOnly) continue;
      const PlanBassTuning tuned(electric ? bassTuningOf(id) : BassTuning());
      // (a second bass doubling a line already planned: the same draws, the same ornaments)
      int seed = ch;
      for (const auto& [ch2, line] : bassLines) {
        size_t same = 0, k2 = 0;
        for (const BassOrnNote& x : bn) {
          while (k2 < line.size() && line[k2].beat < x.beat - 0.02) ++k2;
          same += k2 < line.size() && std::fabs(line[k2].beat - x.beat) <= 0.02 && (line[k2].key - x.key) % 12 == 0;
        }
        if (same >= 0.9 * std::max(bn.size(), line.size())) { seed = ch2; break; }
      }
      if (seed == ch) bassLines.push_back({ch, bn});
      BassOrnPlan plan = planBassOrn(bn, band, q, bar, style, electric, seed);
      // (its lean and its lengths where the pocket and the manner have not set them already. PJ_BASS_BLUESBACK 1: on top, as before)
      static const bool kOnTop = knob("PJ_BASS_BLUESBACK", 0) > 0;
      if (bassPocketed && !kOnTop) plan.back = 0;
      if (bassMannered && !kOnTop) std::fill(plan.shorten.begin(), plan.shorten.end(), 1.0);
      if (plan.orn.empty() && !plan.blues) continue;
      if (plan.summary.empty()) continue;
      std::fprintf(stderr, "  bass    %2d: %s (%s)\n", ch + 1, plan.summary.c_str(), why.c_str());
      bool moved = false;
      for (size_t k = 0; k < bn.size(); ++k) {
        Event& on2 = song.ev[at[k].first];
        if (plan.back > 0 && !bn[k].dead) { on2.t += plan.back; moved = true; }
        if (at[k].second == size_t(-1)) continue;
        Event& off = song.ev[at[k].second];
        if (plan.shorten[k] < 1) { off.t = bn[k].t + plan.back + plan.shorten[k] * (bn[k].off - bn[k].t); moved = true; }
        else if (plan.back > 0 && !bn[k].dead) off.t += plan.back;
      }
      // (a slur: the note before sounds on until the finger has moved)
      for (const BassOrn& o : plan.orn)
        if (o.kind == BassOrn::kSlur)
          for (size_t k = 1; k < bn.size(); ++k)
            if (bn[k].t == o.t && bn[k].key == o.key && at[k - 1].second != size_t(-1)) {
              Event& off = song.ev[at[k - 1].second];
              if (off.t < o.t + plan.back + 0.004) { off.t = o.t + plan.back + 0.004; moved = true; }
            }
      for (BassOrn o : plan.orn) { o.t += plan.back; bassOrns[id].push_back(o); }
      if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
  // A solo bowed program's part (violin, viola, cello, contrabass, fiddle): one instrument, a few
  // players or a section, the director's decision from the part (src/director.h bowedVoices;
  // research/solo_or_section.md); one instrument's chords played as its player plays them
  // (planBowedChords: double stops, broken chords, notes moved or left out). A part with no notes
  // together is played as before.
  {
    auto bowedSolo = [](const Instrument* in) {
      const std::string n = in->name;
      return n == "violin" || n == "viola" || n == "cello" || n == "contrabass" || n == "fiddle";
    };
    int bowedParts = 0, otherParts = 0, orchWinds = 0, violinParts = 0;
    bool ensemblePart = false, heavy = false;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9) continue;
      const std::string n = p.inst->name;
      if (bowedSolo(p.inst)) ++bowedParts;
      else ++otherParts;
      violinParts += n == "violin";
      if (n == "strings" || n == "slow-strings" || n == "tremolo-strings" || n == "pizzicato-strings") ensemblePart = true;
      if (p.inst->kind == Kind::kFlute || p.inst->reed() || p.inst->lip() || n == "timpani" || n == "harp") ++orchWinds;
      heavy |= n == "timpani" || n == "trumpet" || n == "muted-trumpet" || n == "trombone" || n == "tuba";
    }
    gOrchestralPiece = orchWinds >= 2 && !jazzPiece() && !jazzBand && !popPiece();
    gOrchestraFile = orchWinds >= 2 && (bowedParts >= 2 || ensemblePart) && !jazzPiece() && !jazzBand && !popPiece();
    // (each bowed part's track name and notes, for its siblings on the same instrument: bowedVoices's soloist)
    std::map<int, std::pair<std::string, int>> bowedNames;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !bowedSolo(p.inst)) continue;
      int pg[16] = {}, n = 0;
      std::map<int, int> tracks;
      for (const Event& e : song.ev) {
        if (e.status >= 0xf0) continue;
        const int c = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[c] = e.a;
        if (c == id / 128 && pg[c] == id % 128 && kind == 0x90 && e.b > 0 && !e.skip) ++n, ++tracks[e.track];
      }
      int tr = -1, most = 0;
      for (auto& [t, k] : tracks)
        if (k > most) { most = k; tr = t; }
      bowedNames[id] = {tr >= 0 && tr < int(song.trackName.size()) ? song.trackName[tr] : std::string(), n};
    }
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !bowedSolo(p.inst)) continue;
      const int ch = id / 128, prog = id % 128;
      std::vector<BowedNote> notes;
      std::vector<std::pair<size_t, size_t>> at;  // (each note's on and off events)
      std::map<int, size_t> on;
      std::map<int, int> tracks;
      int pg[16] = {};
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int c = e.status & 15, kind = e.status & 0xf0;
        if (e.status >= 0xf0) continue;
        if (kind == 0xc0) pg[c] = e.a;
        if (c != ch || pg[c] != prog || (kind != 0x90 && kind != 0x80)) continue;
        if (kind == 0x90 && e.b > 0 && !e.skip) {
          if (auto o = on.find(e.a); o != on.end()) on.erase(o);  // (struck again while sounding: a unison, its own note)
          on[e.a] = notes.size();
          notes.push_back({e.t, 1e9, e.a, e.b});
          at.push_back({i, size_t(-1)});
          ++tracks[e.track];
        } else if (auto o = on.find(e.a); o != on.end() && (kind == 0x80 || e.b == 0)) {
          notes[o->second].off = e.t;
          at[o->second].second = i;
          on.erase(o);
        }
      }
      if (notes.empty()) continue;
      BowedSetup bs;
      bs.inst = p.inst->name;
      int tr = -1, most = 0;
      for (auto& [t, k] : tracks)
        if (k > most) { most = k; tr = t; }
      if (tr >= 0 && tr < int(song.trackName.size())) bs.name = song.trackName[tr];
      bs.jazz = jazzPiece() || jazzBand;
      bs.pop = popPiece();
      bs.folk = stringBand || bluegrass;
      bs.orchestral = orchWinds >= 2 && !bs.jazz && !bs.pop;  // (an orchestra's winds, brass, timpani or harp around it)
      bs.ensemblePart = ensemblePart;
      bs.bowedParts = bowedParts;
      bs.otherParts = otherParts;
      bs.fullBand = heavy || (orchWinds >= 4 && violinParts >= 2);
      bs.era = dir.style == Direction::kBaroque ? 0 : dir.style == Direction::kRomantic ? 2 : 1;
      bs.notes = int(notes.size());
      for (auto& [oid, q] : parts)
        if (oid != id && oid / 128 != 9 && std::strcmp(q.inst->name, p.inst->name) == 0 && bowedNames.count(oid)) bs.siblings.push_back({bowedNames[oid].first, bowedNames[oid].second});
      p.bowed = bowedVoices(notes, bs);
      p.bowedRead = true;
      std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, p.bowed.why.c_str());
      // The notes the file's wheel bends while they sound (off its middle by more than ~3 c of
      // General MIDI's 2 semitones at the key or before the note ends): the player stops them, an
      // open string's note on the next string down (BowPlayer::bentNext, PJ_BOW_STOPOPEN).
      std::vector<char> bent(notes.size(), 0);
      {
        std::vector<std::pair<double, double>> wheel;  // (time, the wheel -1 .. 1)
        for (const Event& e : song.ev)
          if (e.status < 0xf0 && (e.status & 0xf0) == 0xe0 && (e.status & 15) == ch) wheel.push_back({e.t, ((e.b << 7 | e.a) - 8192) / 8192.0});
        if (!wheel.empty())
          for (size_t k = 0; k < notes.size(); ++k) {
            const double t0 = notes[k].on, t1 = notes[k].off > 1e8 ? t0 + 2 : notes[k].off;
            auto it = std::upper_bound(wheel.begin(), wheel.end(), std::make_pair(t0, 1e9));
            bool b = it != wheel.begin() && std::fabs(std::prev(it)->second) > 0.015;
            for (; it != wheel.end() && it->first < t1 && !b; ++it) b = std::fabs(it->second) > 0.015;
            if (b) {
              bent[k] = 1;
              p.bowBent.insert({notes[k].key, long(song.ev[at[k].first].tick)});
            }
          }
      }
      bool moved = false;
      std::vector<char> gone(notes.size(), 0);
      if (p.bowed.kind == BowedChoice::kOne && p.bowed.chords) {
        const BowedPlan plan = planBowedChords(notes, p.inst->name, streamSeed(Stream::kBowedChordPlan, uint32_t(id)));  // (was a hand-composed (4127 << 32) | id)
        std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, plan.summary.c_str());
        p.bowMoved = plan.moved;
        p.bowDropped = plan.dropped;
        for (size_t k = 0; k < notes.size(); ++k) {
          const BowedEdit& ed = plan.edit[k];
          Event& eon = song.ev[at[k].first];
          Event* eoff = at[k].second != size_t(-1) ? &song.ev[at[k].second] : nullptr;
          if (ed.key < 0) {
            eon.skip = true;
            if (eoff) eoff->skip = true;
            gone[k] = 1;
            continue;
          }
          if (ed.key != notes[k].key) {
            eon.a = uint8_t(ed.key);
            if (eoff) eoff->a = uint8_t(ed.key);
            if (bent[k]) {
              p.bowBent.erase({notes[k].key, long(eon.tick)});
              p.bowBent.insert({ed.key, long(eon.tick)});
            }
          }
          if (ed.on != notes[k].on) { eon.t = ed.on; moved = true; }
          if (eoff && ed.off != notes[k].off) { eoff->t = ed.off; moved = true; }
          if (ed.string >= 0 || ed.join) p.bowHints[{ed.key, long(eon.tick)}] = {ed.string, ed.join};
          notes[k].key = ed.key, notes[k].on = ed.on, notes[k].off = ed.off;
        }
      }
      // One string for a singing phrase (sul G, sul D ...: src/fingering.h), the director's by the era or the score's
      // (CC 82 on the channel): each such note's string and its slide, for every player of the part (BowPlayer::sulNext).
      {
        // (the score's marks by the score's place, its ticks: the director's timing moves a note and not the mark with it)
        std::vector<std::pair<long, int>> marks;
        for (const Event& e : song.ev)
          if (e.status < 0xf0 && (e.status & 0xf0) == 0xb0 && (e.status & 15) == ch && e.a == 82) marks.push_back({long(e.tick), e.b});
        std::stable_sort(marks.begin(), marks.end(), [](const auto& x, const auto& y) { return x.first < y.first; });
        std::vector<BowedNote> kept;
        std::vector<size_t> back;
        for (size_t k = 0; k < notes.size(); ++k)
          if (!gone[k]) kept.push_back(notes[k]), back.push_back(k);
        std::stable_sort(back.begin(), back.end(), [&](size_t x, size_t y) { return notes[x].on < notes[y].on; });
        std::vector<int> noteMark(back.size(), -1);
        for (size_t i = 0; i < back.size(); ++i) {
          kept[i] = notes[back[i]];
          const long tk = long(song.ev[at[back[i]].first].tick);
          for (const auto& [mt, v] : marks)
            if (mt <= tk) noteMark[i] = v;
        }
        const int era = dir.jazz || dir.amped ? 3 : dir.style == Direction::kBaroque ? 0 : dir.style == Direction::kRomantic ? 2 : 1;
        const OneStringPlan sul = planOneString(kept, p.inst->name, era, noteMark);
        if (!sul.summary.empty()) std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, sul.summary.c_str());
        for (size_t i = 0; i < kept.size(); ++i) {
          const size_t k = back[i];
          if (sul.string[i] < 0) continue;
          Event& eon = song.ev[at[k].first];
          p.bowSul[{kept[i].key, long(eon.tick)}] = {sul.string[i], sul.slide[i]};
          if (sul.early[i] > 0) { eon.t -= sul.early[i]; moved = true; }
          if (sul.cut[i] > 0 && at[k].second != size_t(-1)) { song.ev[at[k].second].t -= sul.cut[i]; moved = true; }
        }
      }
      if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    }
  }
  // The right hand of the other guitarists (src/handplan.h): strumming, the fingers, or a pick.
  // (Bluegrass keeps the plain picking from before the hand: the owner, 2026-12-01, of Wabash, "the more usual
  // picking that we had before can be more authentic". PJ_GUITAR_BLUEGRASS=0: the hand there too.)
  const bool plainPicking = bluegrass && knob("PJ_GUITAR_BLUEGRASS", 1) > 0;
  std::map<int, HandPlan> handPlans;
  for (auto& [id, p] : parts) {
    if (plainPicking || id / 128 == 9 || song.tempo.empty() || !guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || riffPlans.count(id) || std::strcmp(p.inst->name, "jazz-guitar") == 0) continue;
    const int ch = id / 128, prog = id % 128;
    auto beatAt = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    int pr = 0;
    std::vector<HandNote> notes;
    std::vector<size_t> noteEv;  // (each note's event)
    std::map<int, size_t> on;
    for (const Event& e : song.ev) {
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != ch) continue;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog || e.skip) continue;
        on[e.a] = notes.size();
        noteEv.push_back(size_t(&e - song.ev.data()));
        notes.push_back({e.t, e.t + 0.2, e.tick > 0 && song.div > 0 ? double(e.tick) / song.div : beatAt(e.t), e.a, e.b});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          on.erase(it);
        }
      }
    }
    if (notes.empty()) continue;
    std::vector<double> quarters;
    for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
    std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
    std::vector<RiffBand> band;
    for (const RiffHeard& h : riffHeard)
      if (h.ch != ch) band.push_back(h.n);
    const double barBeats = song.barTicks > 0 && song.div > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    HandPlan plan = planHand(notes, band, quarters[quarters.size() / 2], barBeats, p.inst->name);
    if (plan.strokes.empty()) continue;
    // Which string lies on the beat (Strumming.md 11; PJ_GUITAR_STRUMANCHOR, on since 2026-12-06; 0: the first string, as before). A strummed
    // stroke's keys (or a pick's sweep over a chord) come early by strumAhead, so that the hand, which then waits as much
    // as it needs (GuitarPlayer::anchor), can land the stroke's centre on the written time; a key of the channel let go
    // within that time before is let go just before it, as written before it.
    if (strumAnchor() > 0) {
      size_t k = 0, moved = 0;
      double most = 0;
      for (HandStroke& st : plan.strokes) {
        while (k < notes.size() && notes[k].t < st.t - 1e-9) ++k;
        size_t k1 = k;
        while (k1 < notes.size() && notes[k1].t <= st.last + 1e-9) ++k1;
        const int strings = std::min(6, int(k1 - k)) - st.skip;
        if (!(st.strum || st.way != 0) || strings < 2) continue;
        const double ahead = strumAhead(*p.inst, strings, st.bare, st.strum, st.way, st.speed);
        if (ahead <= 0) continue;
        for (size_t j = k; j < k1; ++j) {
          const size_t at = noteEv[j];
          const double was = song.ev[at].t, t = std::max(0.0, was - ahead);
          for (size_t i = at; i-- > 0 && song.ev[i].t >= t - 0.001;) {
            Event& o = song.ev[i];
            if ((o.status & 15) == ch && o.a == notes[j].key && ((o.status & 0xf0) == 0x80 || ((o.status & 0xf0) == 0x90 && o.b == 0)))
              o.t = std::max(0.0, t - 0.001);
          }
          song.ev[at].ahead += float(was - t);
          song.ev[at].t = t;
        }
        st.t -= ahead;
        st.last -= ahead;
        st.ahead = ahead;
        most = std::max(most, ahead);
        ++moved;
      }
      if (moved) {
        std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        std::fprintf(stderr, "    (the strum's centre on the beat: %zu strokes' keys early by up to %.1f ms)\n", moved, 1e3 * most);
      }
    }
    std::fprintf(stderr, "  guitar  %2d: %s: %s\n", ch + 1, p.inst->name, plan.summary.c_str());
    handPlans[id] = std::move(plan);
  }
  // Tango's arrastre (OrchestraReview, keyboards 5): the bandoneón drags into a bar's first beat, its chord begun half a
  // beat early (0.1 .. 0.2 s) soft and swelled into the beat by the bellows (AccordionPlayer), on every other bar's
  // downbeat chord of three keys or more; a key of the channel let go within that time before is let go just before
  // it. PJ_TANGO_DRAG=0: not.
  tangoDrags().clear();
  if (tangoPiece() && knob("PJ_TANGO_DRAG", 1) > 0 && !song.tempo.empty() && song.div > 0) {
    const double barBeats = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    int moved = 0;
    for (auto& [id, p] : parts) {
      if (id % 128 != 23 || id / 128 == 9) continue;
      const int ch = id / 128;
      // (the channel's chords: note-ons within 30 ms of each other)
      std::vector<std::vector<size_t>> chords;
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        if ((e.status & 15) != ch || (e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        if (!chords.empty() && e.t - song.ev[chords.back()[0]].t < 0.03) chords.back().push_back(i);
        else chords.push_back({i});
      }
      int lastBar = -1000, dragged = -1000;
      for (const std::vector<size_t>& c : chords) {
        const Event& e0 = song.ev[c[0]];
        const double b = double(e0.tick) / song.div, inBar = b - barBeats * std::floor(b / barBeats + 1e-6);
        const int bar = int(std::floor(b / barBeats + 1e-6));
        if (c.size() < 3 || inBar > 0.02 || bar == lastBar) continue;
        lastBar = bar;
        if (bar - dragged < 2) continue;
        size_t k = 0;
        while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= e0.t) ++k;
        const double d = std::clamp(0.5 * song.tempo[k].len, 0.1, 0.2), was = e0.t, t = was - d;
        if (t < 0.05) continue;
        dragged = bar;
        for (size_t at : c) {
          for (size_t i = at; i-- > 0 && song.ev[i].t >= t - 0.001;) {
            Event& o = song.ev[i];
            if ((o.status & 15) == ch && o.a == song.ev[at].a && ((o.status & 0xf0) == 0x80 || ((o.status & 0xf0) == 0x90 && o.b == 0)))
              o.t = std::max(0.0, t - 0.001);
          }
          song.ev[at].t = t;
        }
        tangoDrags().push_back({t, d});
        ++moved;
      }
    }
    if (moved) {
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
      std::sort(tangoDrags().begin(), tangoDrags().end());
      std::fprintf(stderr, "  (tango: %d arrastres, the chords swelled into the bar's first beat)\n", moved);
    }
  }
  // The drums of a jazz set (a brush or jazz kit, jazz, a piano and an upright bass) with a grand
  // in the room (the owner, 2026-11-29: "the drums are too closely mic'ed in comparison to the
  // piano which is already a bit distanced"): the kit stands PJ_DRUM_BACK m behind the band's line,
  // its share of direct sound down with the distance, its loudness kept, and the grand's room
  // microphones (PJ_ROOM_AMB) hear it. Other kits stay close. PJ_DRUM_BACK=0: as before.
  RoomSpec drumRoom;
  bool drumsBack = false;
  if (room && room->volume >= 500 && room->gate == 0 && knob("PJ_DRUM_BACK", 1.5) > 0) {  // (500: the small hall too)
    bool grand = false, brushed = false;
    for (auto& [id, p] : parts) {
      grand = grand || (id / 128 != 9 && std::strcmp(p.inst->name, "grand-piano") == 0);
      brushed = brushed || (id / 128 == 9 && std::strcmp(p.inst->name, "brush-snare") == 0);
    }
    if (grand && (jazzPiece() || jazzBand || brushed)) {
      drumRoom = *room;
      drumRoom.back = knob("PJ_DRUM_BACK", 1.5);
      drumRoom.ambience = true;
      drumsBack = true;
    }
  }
  std::map<const Instrument*, std::unique_ptr<Calibration>> cals;
  bool saidBack = false;
  // The file's own wet and dry staging of its synthesizers (CC 91; PJ_CC91, 1; 0: not read): each channel's send, the median over
  // its notes, about General MIDI's 40, half its dB (-4.5 .. +3), on the part's room beside its direct sound. A file whose
  // channels all say one value says nothing.
  std::map<int, double> fileWet;
  if (knob("PJ_CC91", 1) > 0) {
    int send[16];
    std::fill(send, send + 16, -1);
    std::vector<int> at[16];
    for (const Event& e : song.ev) {
      const int c = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xb0 && e.a == 91) send[c] = e.b;
      if (kind == 0x90 && e.b > 0 && c != 9) at[c].push_back(send[c] < 0 ? 40 : send[c]);
    }
    int lo = 128, hi = -1;
    double med[16];
    for (int c = 0; c < 16; ++c) {
      if (at[c].empty()) continue;
      std::nth_element(at[c].begin(), at[c].begin() + at[c].size() / 2, at[c].end());
      const int m = at[c][at[c].size() / 2];
      med[c] = m;
      lo = std::min(lo, m), hi = std::max(hi, m);
    }
    for (int c = 0; c < 16 && hi > lo; ++c)
      if (!at[c].empty()) fileWet[c] = 0.5 * std::clamp(20 * std::log10(std::max(med[c], 1.0) / 40), -9.0, 6.0);
  }
  // ... and its chorus send (CC 93; PJ_CC93, 1; 0: not read): the median over the channel's notes, on the synth circuits but
  // the basses and drums. (102 of 250 of the owner's files with synths send above 0, 2026-12-30.)
  std::map<int, double> fileChorus;
  if (knob("PJ_CC93", 1) > 0) {
    int send[16] = {};
    std::vector<int> at[16];
    for (const Event& e : song.ev) {
      const int c = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xb0 && e.a == 93) send[c] = e.b;
      if (kind == 0x90 && e.b > 0 && c != 9) at[c].push_back(send[c]);
    }
    for (int c = 0; c < 16; ++c) {
      if (at[c].empty()) continue;
      std::nth_element(at[c].begin(), at[c].begin() + at[c].size() / 2, at[c].end());
      if (const int m = at[c][at[c].size() / 2]; m > 0) fileChorus[c] = std::min(1.0, knob("PJ_CC93", 1)) * m;
    }
  }
  for (auto& [id, p] : parts) {
    if (!cals.count(p.inst)) {
      std::fprintf(stderr, "  calibrating the %s...\n", p.inst->name);
      cals[p.inst].reset(new Calibration(knob("PJ_NOCAL", 0) != 0 ? Calibration() : calibrate(*p.inst, 440, nullptr)));
    }
    static const int kMaxVoices = std::getenv("PJ_PLAY_VOICES") ? std::atoi(std::getenv("PJ_PLAY_VOICES")) : 32;
    const int poly = std::min(p.maxPoly, kMaxVoices);
    Ensemble::shareStrings(true);  // (a file's string parts: one string orchestra, src/stringsect.cc)
    // (The riff guitarist dry and close: the cabinet's microphone, no hall (PJ_RIFF_ROOM=0: the band's
    // room). Behind it a plate (PJ_RIFF_PLATE dB, _PLATE_T60 s,
    // _PLATE_PRE ms) and one tap (PJ_RIFF_SLAP dB, _SLAPMS); a short live room (PJ_RIFF_LIVE dB, off). -99: none.)
    const bool closeUp = riffPlans.count(id) && room && (recordRoom.studio ? !popPiece() : room->volume > 150) && knob("PJ_RIFF_ROOM", 1) > 0;
    bool windLine = false;
    if (auto wp = windPart.find(id); wp != windPart.end() && knob("PJ_WIND_ONE", 1) > 0) {
      const BassVoices wv = bassVoices(wp->second);
      windLine = wv.chords <= 0.02 && wv.held <= 0.02;
      if (poly > 1 && p.maxHeld > 1)
        std::fprintf(stderr, "  %s %2d: %s (chords %.1f %%, held together %.1f %%)\n", p.inst->name, id / 128 + 1,
                     windLine ? "one player's line, its overlaps slurred" : "several players", 100 * wv.chords, 100 * wv.held);
    }
    // A synthesizer's one line comes from one place: its voices (a new one a note, the tails ringing in the others) had a seat
    // each, and a melody walked across the stage. Its overlaps are a keyboard's legato and count for nothing; a part with chords
    // keeps its voices' places (PJ_SYNTH_SEAT=0: every part, as before 2026-12-30).
    bool synthLine = false;
    if (auto sp = synthPart.find(id); sp != synthPart.end() && knob("PJ_SYNTH_SEAT", 1) > 0) {
      const BassVoices sv = bassVoices(sp->second);
      synthLine = sv.chords <= 0.02;
      if (poly > 1)
        std::fprintf(stderr, "  %s %2d: %s (chords %.1f %%)\n", p.inst->name, id / 128 + 1, synthLine ? "one line, from one place" : "chords, its voices spread", 100 * sv.chords);
    }
    // The lead singer in a room up to twice the band's (src/bandroom.h; PJ_SINGER_ROOM).
    RoomSpec sungRoom;
    bool sung = false;
    if (recordRoom.studio && id / 128 != 9 && std::strcmp(p.inst->name, "voice-lead") == 0 && knob("PJ_SINGER_ROOM", 2.0) > 1) {
      int prog[16] = {};
      std::vector<double> on;
      for (const Event& e : song.ev) {
        if ((e.status & 0xf0) == 0xc0) prog[e.status & 15] = e.a;
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) == id / 128 && prog[e.status & 15] == id % 128) on.push_back(e.t);
      }
      std::sort(on.begin(), on.end());
      double secs = 0;
      int steps = 0;  // (within phrases; notes sung together are one)
      for (size_t i = 1; i < on.size(); ++i)
        if (on[i] - on[i - 1] > 0.04 && on[i] - on[i - 1] < 2) { secs += on[i] - on[i - 1]; ++steps; }
      double times = 1;
      sungRoom = singerRoom(recordRoom, secs > 0 ? steps / secs : 0, &times);
      sung = times > 1.01;
      if (sung)
        std::fprintf(stderr, "  (the lead singer, %.1f notes a second: in a room %.2f times the band's (%.0f m3, %.2f s))\n", secs > 0 ? steps / secs : 0.0, times, sungRoom.volume, sungRoom.rt60);
    }
    // The floating parts of a pop or rock record in a room up to 2.5 times the band's (the owner, 2026-12-05: "pads and
    // lead instruments for pop and rock ... about 2.5x larger space to reverberate (while bass/drums benefit from the
    // smaller hall)"; "they can have a bias to go to the reverby state, but if they are punchy, short, and
    // arpeggio-like, tied to the rhythm section, then perhaps they belong to the band room -- if they are floaty,
    // then to the longer reverb"; src/bandroom.h widerRoom; PJ_PADLEAD_ROOM, 2.5; 1: the band's). Who may float: the
    // strings and ensembles, choirs and synth voices, brass, reeds and pipes, the synth leads, pads and effects (not
    // the basses, the bass and lead (88), drums, keyboards, guitars, the struck and ethnic). Each part is read by
    // the director: short (the note heard at a typical moment, its length-weighted median: whole under 0.25 s,
    // none from 0.9 s), on the drums (its onsets within 30 ms of a drum stroke: none under 30 %, whole from 70 %),
    // busy (its onsets a second while it sounds: none under 2, whole from 5): the band's share short x (the larger
    // of on-the-drums and busy); the rest of the way to 2.5, by degrees (a room between: no switch).
    RoomSpec padRoom;
    bool padWide = false, padHairpin = false;
    double padShare = 0;
    if (static const double kPadLead = std::clamp(knob("PJ_PADLEAD_ROOM", 2.5), 1.0, 4.0);
        kPadLead > 1.01 && recordRoom.studio && room && id / 128 != 9 && !sung && !closeUp) {
      const int prog = id % 128;
      // (GM 88, the bass and lead, as a lead where it plays one: its median key C4 or higher)
      const bool highBassLead = prog == 87 && partMedianKey(song, id / 128, prog) >= 60;
      const bool may = (prog >= 40 && prog <= 54 && prog != 45 && prog != 46 && prog != 47) || (prog >= 56 && prog <= 86) ||
                       (prog >= 88 && prog <= 103) || highBassLead;
      if (may) {
        int prg[16] = {};
        std::vector<double> drums, on;
        std::vector<std::pair<double, double>> notes;  // (onset, length)
        std::map<int, double> open;
        for (const Event& e : song.ev) {
          const int k = e.status & 0xf0, c = e.status & 15;
          if (k == 0xc0) prg[c] = e.a;
          if (c == 9) { if (k == 0x90 && e.b > 0) drums.push_back(e.t); continue; }
          if (c != id / 128 || prg[c] != prog || (k != 0x90 && k != 0x80)) continue;
          if (k == 0x90 && e.b > 0) {
            open[e.a] = e.t;
            if (on.empty() || e.t - on.back() > 0.04) on.push_back(e.t);
          } else if (auto o = open.find(e.a); o != open.end()) {
            notes.push_back({o->second, e.t - o->second});
            open.erase(o);
          }
        }
        std::sort(drums.begin(), drums.end());
        std::sort(on.begin(), on.end());
        // (the note heard at a typical moment: the length-weighted median)
        std::vector<double> len;
        double total = 0;
        for (auto& [t, l] : notes) { len.push_back(l); total += l; }
        std::sort(len.begin(), len.end());
        double heard = 0, acc = 0;
        for (double l : len)
          if ((acc += l) >= total / 2) { heard = l; break; }
        // (the time it sounds: its notes' spans joined; its onsets on a drum stroke)
        std::sort(notes.begin(), notes.end());
        double sounding = 0, until = -1;
        for (auto& [t, l] : notes) {
          const double e = t + std::max(l, 0.1);
          if (t >= until) sounding += e - t;
          else if (e > until) sounding += e - until;
          until = std::max(until, e);
        }
        int hit = 0;
        for (double t : on) {
          auto it = std::lower_bound(drums.begin(), drums.end(), t - 0.03);
          hit += it != drums.end() && *it <= t + 0.03;
        }
        const double onDrums = on.empty() ? 0 : double(hit) / on.size();
        const double busy = sounding > 0 ? on.size() / sounding : 0;
        auto rampv = [](double x, double a, double b) { return std::clamp((x - a) / (b - a), 0.0, 1.0); };
        // (a choir or a voice (GM 53-55, the choir pad 92) always floats, whatever its rhythm, very reverberant: the
        // owner, 2026-12-06, "the choir sound (female voice sound) should be very reverberant")
        static const bool kChoirWet = knob("PJ_CHOIR_WET", 1) > 0;
        // (and a wind singing a line, as the voice does: a flute, an oboe, a trumpet, a saxophone... (GM 57-61, 65-80), one
        // note at a time (at most a tenth of its onsets chords): "it could also be a flute, oboe, trumpet, saxophone or
        // similar in rock/pop music and have similar exception to reverberation"; a section's chords read as the rest)
        const bool windLine = ((prog >= 56 && prog <= 60) || (prog >= 64 && prog <= 79)) && !on.empty() &&
                              notes.size() <= 1.1 * on.size();
        const bool voices = kChoirWet && ((prog >= 52 && prog <= 54) || prog == 91 || windLine);
        const double band = voices ? 0.0 : (1 - rampv(heard, 0.25, 0.9)) * std::max(rampv(onDrums, 0.3, 0.7), rampv(busy, 2, 5));
        const double times = std::pow(kPadLead, 1 - band);
        double wetDb = 0, ownT60 = 0, roomTimes = 1;
        if (times > 1.01) {
          // (the synth leads (GM 81-87) in a room PJ_LEAD_ROOM (2) times larger again, PJ_LEAD_WETDB (3) dB wetter: the
          // owner, 2026-12-05, "make the room twice as big for the saw lead and make it more wet again"; by the same share)
          const double share = std::log(times) / std::log(kPadLead);
          padShare = share;
          padHairpin = !(prog >= 80 && prog <= 87) && !windLine;  // (the choir, the strings, the pads: not a lead's or a wind's line)
          const bool synthLead = ((prog >= 80 && prog <= 86) || highBassLead) && !leadPlaysChords(song, id / 128, prog);
          static const double kLeadRoom = std::clamp(knob("PJ_LEAD_ROOM", 2.0), 1.0, 4.0), kLeadWet = knob("PJ_LEAD_WETDB", 3.0);
          roomTimes = times;
          padRoom = widerRoom(recordRoom, roomTimes);
          // (its reverberation louder with its size: the part further from the microphones, the direct sound against
          // the room PJ_PADLEAD_WETDB dB lower at the full 2.5, by the log of the size, the part's level kept (the
          // room's microphone gain holds the sum); the owner, 2026-12-05: "the level of the reverb could also be 3 db
          // higher for the larger space", "you can just move those instruments further away from the listener")
          static const double kWetDb = knob("PJ_PADLEAD_WETDB", 3.0);
          wetDb = kWetDb * share;
          padRoom.listener *= std::pow(10.0, wetDb / 20);
          // (and PJ_PADLEAD_FARTHER m further at the full 2.5, by the same share: the owner, 2026-12-05, "move the
          // microphones another 1.5 meters further away for this use", then "still, make them 3 meters further away")
          static const double kFarther = knob("PJ_PADLEAD_FARTHER", 3.0);
          padRoom.listener += kFarther * share;
          // (the floating parts but the synth leads: their microphones PJ_FLOAT_MICS (7) m away at the full share, the
          // owner, 2026-12-06: "go back to 2.5x room for choir and pads and bring microphones to 7 meters")
          static const double kMics = knob("PJ_FLOAT_MICS", 7.0);
          if (!synthLead && kMics > 0) padRoom.listener = widerRoom(recordRoom, times).listener + share * (kMics - widerRoom(recordRoom, times).listener);
          // (within the room: the microphones at most 1 m from its far wall, the stage's line 3 m or a fifth of its length
          // from the front: src/room.cc's shoebox, 2.604 : 2.134 : 1)
          const double len = 2.134 * 1.22 * std::cbrt(padRoom.volume / (2.134 * 1.22 * 2.134));
          padRoom.listener = std::min(padRoom.listener, len - 1.1 - std::min(3.0, 0.2 * len));
          // (a choir, a voice, a wind's line: PJ_CHOIR_MICS (9) m from the microphones at the full share, past what the
          // room's length allows on the stage's depth behind its line (RoomSpec::back); the owner, 2026-12-06: "let's try
          // without making it more wet, but moving microphones 9 meters away")
          static const double kChoirMics = knob("PJ_CHOIR_MICS", 9.0);
          if (voices && kChoirMics > 0) {
            const double base = widerRoom(recordRoom, times).listener, want = base + share * (kChoirMics - base);
            const double ys = std::min(3.0, 0.2 * len);
            padRoom.listener = std::min(want, len - 1.1 - ys);
            padRoom.back = std::clamp(want - padRoom.listener, 0.0, ys - 0.6);
          }
          // (its reverberation outlasting its own release, to be heard over it: x PJ_PADLEAD_OVER (2) its own 60 dB,
          // at most 2.2 s, by the same share; the room as large, its surfaces harder. The owner: "lead saw feels like
          // it doesn't get the reverb": its release ~1.1 s against the room's 0.76 s)
          static const double kOver = knob("PJ_PADLEAD_OVER", 2.0);
          if (kOver > 0) {
            ownT60 = ownReleaseT60(*p.inst);
            const double want = std::min(2.2, kOver * ownT60);
            if (want > padRoom.rt60) padRoom.rt60 += share * (want - padRoom.rt60);
          }
          if (synthLead && kLeadRoom > 1) {
            // (a synth lead: the room x PJ_LEAD_ROOM again, its decay by the rooms' law of volume (x 2^0.455), and the
            // part so far that its direct sound against the room is PJ_LEAD_WETDB lower than in the room before: the
            // direct over the reverberant ~ V / (T r^2), so a room twice as large at one distance is no wetter. The
            // distance from the microphones as far as the room allows, the rest the stage's depth behind its line
            // (RoomSpec::back, to 0.6 m from the front wall).)
            const double x = std::pow(kLeadRoom, share), v0 = padRoom.volume, t0 = padRoom.rt60;
            const double r0 = padRoom.listener;
            padRoom.volume *= x;
            padRoom.rt60 *= std::pow(x, 0.455);
            roomTimes *= x;
            const double r1 = r0 * std::sqrt(padRoom.volume * t0 / (v0 * padRoom.rt60) * std::pow(10.0, kLeadWet * share / 10));
            const double ln = 2.134 * 1.22 * std::cbrt(padRoom.volume / (2.134 * 1.22 * 2.134)), ys = std::min(3.0, 0.2 * ln);
            padRoom.listener = std::min(r1, ln - 1.1 - ys);
            padRoom.back = std::clamp(r1 - padRoom.listener, 0.0, ys - 0.6);
            wetDb += 10 * std::log10(v0 * padRoom.rt60 * std::pow(padRoom.listener + padRoom.back, 2) / (padRoom.volume * t0 * r0 * r0));
          }
          // (and wetter than its distance can make it: the room's reflections and reverberation PJ_LEAD_WETX (7) times
          // the power against its direct sound, the direct as it was; the owner, 2026-12-05, of the intro's lead: "its release
          // is still not reverberating enough, perhaps just 7x the wet sound in relation to the dry sound")
          // (the choir's and the voices': first asked of the intro's lead, meant for the choir: "ah, perhaps it is the
          // choir sound that I am thinking of"; PJ_LEAD_WETX for the synth leads too, 1: not)
          static const double kChoirWetX = std::max(1.0, knob("PJ_CHOIR_WETX", 1.0)), kLeadWetX = std::max(1.0, knob("PJ_LEAD_WETX", 1.0));
          padRoom.wetRatio = std::pow(voices ? kChoirWetX : kLeadWetX, share);
          // (its decay at least PJ_LEAD_RT (2.5 s), by the same share: a short release's room (the intro's bass and lead,
          // 0.42 s: 1.15 s) heard as distance, not as reverberation)
          static const double kChoirRt = knob("PJ_CHOIR_RT", 2.5), kLeadRt = knob("PJ_LEAD_RT", 2.5);
          const double rtLeast = voices ? kChoirRt : kLeadRt;
          if (rtLeast > padRoom.rt60) padRoom.rt60 += share * (rtLeast - padRoom.rt60);
          padWide = true;
          padRoom.floating = true;
        }
        std::fprintf(stderr, "  (%s %d: notes heard %.2f s, %.0f %% on the drums, %.1f a second: %s (%.2f times the band's room, %.0f m3, %.2f s (its own release %.2f s), %.1f m from the microphones: the direct sound against the room %+.1f dB from the band's))\n",
                     p.inst->name, id / 128 + 1, heard, 100 * onDrums, busy,
                     band > 0.8 ? "with the band" : band > 0.2 ? "between the band and the floating parts" : "floating",
                     roomTimes, padWide ? padRoom.volume : recordRoom.room.volume, padWide ? padRoom.rt60 : recordRoom.room.rt60,
                     ownT60,
                     padWide ? padRoom.listener + padRoom.back : recordRoom.room.listener,
                     padWide ? [&] {  // (the direct sound over the reverberant, ~ V / (T r^2), against the band's room's)
                       const RoomSpec& b = recordRoom.room;
                       const double r = padRoom.listener + padRoom.back;
                       return 10 * std::log10(padRoom.volume / (padRoom.rt60 * r * r) / (b.volume / (b.rt60 * b.listener * b.listener)) / padRoom.wetRatio);
                     }() : 0.0);
      }
    }
    // (a solo bowed part the director gives to a few players or a section: src/stringsect.cc initBowed)
    if (p.bowedRead && p.bowed.kind != BowedChoice::kOne) {
      const std::string n = p.inst->name;
      Ensemble::BowedSeats seats;
      const int prefer = n == "viola" ? 0 : n == "cello" || n == "contrabass" ? -1 : 1;
      if (p.bowed.kind == BowedChoice::kFew) {
        seats.players = std::max(2, p.bowed.players);
        seats.maxDiv = seats.players;
        seats.fixedMix = true;
        seats.gain = 1;
        seats.gap = 0.8;
      } else {
        // (a section: the string orchestra's violins and violas (src/stringsect.cc), a chamber
        // orchestra's four cellos, three double basses; dividing as the orchestra's sections do)
        seats.players = p.bowed.players > 1 ? p.bowed.players : n == "viola" ? 6 : n == "cello" ? 4 : n == "contrabass" ? 3 : 12;
        seats.maxDiv = n == "viola" || n == "cello" ? 3 : n == "contrabass" ? 2 : 4;
        seats.fixedMix = false;
        seats.gain = float(knob("PJ_SOLO_SECTION_GAIN", 1.41));
        // (an orchestra's section by its size, the gain's 1.41 being four players': x (players / 4)^PJ_ORCH_SECTION_POW
        // (0.25: twelve violins 2.4 dB over four, half of the 4.8 dB their powers add); the section evened to one
        // player's level otherwise)
        if (p.bowed.orchestra) seats.gain *= float(std::pow(seats.players / 4.0, knob("PJ_ORCH_SECTION_POW", 0.25)));
        seats.gap = 0.45;
      }
      seats.prefer = prefer;
      Ensemble::bowedNext(seats);
    }
    // The reed organ's registration by the piece (Vibrato.md: "the céleste drawn by plan in slow pieces"): a
    // slow part of held notes (at most 1.5 begun a second, half its notes 0.9 s or longer) draws the Voix
    // céleste over the Cor anglais, its rows beating slowly; the rest the default 8' + 8' (PJ_HARM_PLAN 0: always).
    if (harmoniumInstrument(*p.inst) && knob("PJ_HARM_PLAN", 1) > 0 && !std::getenv("PJ_HARM_REG")) {
      int prog[16] = {};
      std::vector<double> on, len;
      double start[128];
      std::fill(start, start + 128, -1.0);
      for (const Event& e : song.ev) {
        const int k = e.status & 0xf0, c = e.status & 15;
        if (k == 0xc0) prog[c] = e.a;
        if (c != id / 128 || prog[c] != id % 128 || (k != 0x90 && k != 0x80)) continue;
        if (k == 0x90 && e.b > 0) {
          if (on.empty() || e.t - on.back() > 0.04) on.push_back(e.t);
          start[e.a] = e.t;
        } else if (start[e.a] >= 0) {
          len.push_back(e.t - start[e.a]);
          start[e.a] = -1;
        }
      }
      const double span = on.size() > 1 ? on.back() - on.front() : 0;
      const double rate = span > 0 ? (on.size() - 1) / span : 0;
      double median = 0;
      if (!len.empty()) {
        std::nth_element(len.begin(), len.begin() + len.size() / 2, len.end());
        median = len[len.size() / 2];
      }
      const bool celeste = !len.empty() && rate <= 1.5 && median >= 0.9;
      harmoniumNextRegistration(celeste ? "celeste" : "default");
      std::fprintf(stderr, "  (the reed organ %d: %.1f chords a second, half its notes %.1f s or longer: %s)\n", id / 128 + 1, rate, median,
                   celeste ? "the Voix celeste drawn" : "Cor anglais and Basson, 8' + 8'");
    }
    // The accordion's register by the piece (Vibrato.md: "the musette by style (dry for jazz and classical)"): jazz,
    // an orchestra, a Baroque piece without drums draw it dry (8' in the cassotto + 4', no beating); the rest the
    // musette (PJ_ACC_PLAN 0: always the musette; PJ_ACC_REG wins).
    if (std::strcmp(p.inst->name, "accordion") == 0 && knob("PJ_ACC_PLAN", 1) > 0 && !std::getenv("PJ_ACC_REG")) {
      bool hasDrums = false;
      for (auto& [pid, pp] : parts) hasDrums = hasDrums || pid / 128 == 9;
      const bool baroque = dir.acts && dir.style == Direction::kBaroque && !hasDrums;
      const bool dry = jazzPiece() || dir.conducted > 0 || baroque;
      accordionNextRegister(dry ? "dry" : "musette");
      std::fprintf(stderr, "  (the accordion %d: %s)\n", id / 128 + 1,
                   dry ? (jazzPiece() ? "jazz: dry, 8' + 4'" : dir.conducted > 0 ? "an orchestra: dry, 8' + 4'" : "Baroque: dry, 8' + 4'") : "the musette");
    }
    const RoomSpec* baseRoom = closeUp ? findRoom("dry") : drumsBack && id / 128 == 9 ? &drumRoom : sung ? &sungRoom : padWide ? &padRoom : room;
    RoomSpec seatedRoom = baseRoom ? *baseRoom : RoomSpec{};
    if (baseRoom && baseRoom->volume > 0 && knob("PJ_STAGE_SEATS", 1) > 0 && id / 128 != 9) {
      int melodic = 0, violins = 0, vlnBefore = 0;
      for (const auto& [pid, pp] : parts) {
        if (pid / 128 == 9) continue;
        ++melodic;
        if (std::strcmp(pp.inst->name, "violin") == 0) {
          ++violins;
          if (pid < id) ++vlnBefore;
        }
      }
      if (melodic >= 2) {
        // (PJ_STAGE_SEATS, 1: OrchestraConfiguration.md seating across the stage: European antiphonal
        // layout for Classical/Romantic orchestras with Violin I & II, American/quartet layout otherwise;
        // harp left behind violins, woodwinds centre, horns left, heavy brass right, timpani centre-left.
        // 0: all parts at centre x = 0 as before.)
        const bool euro = violins >= 2 && (pieceEra() == 2 || pieceEra() == 3) && melodic >= 5;
        const double half = baseRoom->volume >= 8000 ? 4.0 : 2.6;
        const std::string nm = p.inst->name;
        // (a jazz band's rhythm section as a combo stands, not an orchestra: the bass beside the bass drum, the piano across from it.
        // PJ_COMBO_SEATS 0: the bass out at the contrabasses' place, the piano in the middle)
        static const bool kCombo = knob("PJ_COMBO_SEATS", 1) > 0;
        const bool combo = kCombo && jazzBandFile() && !gOrchestraFile;
        double sx = 0.0;
        if (combo && nm == "double-bass") sx = knob("PJ_COMBO_BASS_X", 0.6);
        else if (combo && nm.find("-piano") != std::string::npos) sx = knob("PJ_COMBO_PIANO_X", -0.5);
        else if (nm == "violin") sx = vlnBefore == 0 ? -0.85 * half : (euro ? 0.85 : -0.35) * half;
        else if (nm == "viola") sx = (euro ? -0.20 : 0.25) * half;
        else if (nm == "cello") sx = (euro ? 0.50 : 0.80) * half;
        else if (nm == "contrabass" || nm == "double-bass") sx = (euro ? -0.95 : 0.95) * half;
        else if (nm == "harp") sx = -0.70 * half;
        else if (nm == "flute" || nm == "piccolo" || nm == "alto-flute" || nm == "baroque-flute") sx = -0.22 * half;
        else if (nm == "oboe" || nm == "english-horn") sx = 0.18 * half;
        else if (nm == "clarinet" || nm == "bass-clarinet") sx = -0.14 * half;
        else if (nm == "bassoon" || nm == "contrabassoon") sx = 0.24 * half;
        else if (nm == "horn") sx = -0.60 * half;
        else if (nm == "trumpet" || nm == "muted-trumpet") sx = 0.50 * half;
        else if (nm == "trombone") sx = 0.65 * half;
        else if (nm == "tuba") sx = 0.78 * half;
        else if (nm == "timpani") sx = -0.15 * half;
        else if (nm == "celesta" || nm == "glockenspiel" || nm == "xylophone" || nm == "marimba" || nm == "tubular-bells") sx = -0.50 * half;
        seatedRoom.stageX = sx;
      }
    }
    if (const auto w = fileWet.find(id / 128); w != fileWet.end() && baseRoom && baseRoom->volume > 0 && p.inst->circuit() && w->second != 0) {
      seatedRoom.wetRatio *= std::pow(10.0, w->second / 10);
      std::fprintf(stderr, "  (%s %d: the file's reverb send: its room %+.1f dB)\n", p.inst->name, id / 128 + 1, w->second);
    }
    p.ens.reset(new Ensemble(*p.inst, *cals[p.inst], poly, verbose, baseRoom ? &seatedRoom : nullptr, windLine || synthLine ? 1 : 0));
    if (const auto w = fileChorus.find(id / 128); w != fileChorus.end() && p.inst->circuit() && std::strcmp(p.inst->family, "bass") != 0 &&
        std::strcmp(p.inst->family, "drum") != 0 && std::strcmp(p.inst->family, "tom") != 0) {
      p.ens->eachPlayer([&](Performer& pf) { pf.soundController(93, w->second); });
      std::fprintf(stderr, "  (%s %d: the file's chorus send %.0f)\n", p.inst->name, id / 128 + 1, w->second);
    }
    // (a floating part sings in hairpins, not note by note: the owner, 2026-12-06, "in this mode the choir and strings
    // should sing with hairpins instead of 'midi notes' with sudden velocity changes making the amplitude 'jerky', more
    // more more phrasing and continuity and continued lines"; PJ_HAIRPIN 1, 0: the keys as written)
    if (static const bool kHairpin = knob("PJ_HAIRPIN", 1) > 0; kHairpin && padWide && padHairpin && padShare > 0 && id / 128 != 9) {
      p.hairpinVel = partMedianVel(song, id / 128, id % 128);
      p.hairpinShare = padShare;
      std::fprintf(stderr, "  (%s %d: sung in hairpins: its keys at %d (%.0f %%), its line %.2f times as deep, the file's fader eased)\n", p.inst->name,
                   id / 128 + 1, p.hairpinVel, 100 * padShare, 1 + (knob("PJ_HAIRPIN_DEPTH", 1.5) - 1) * padShare);
    }
    Ensemble::bowedNext(Ensemble::BowedSeats());
    harmoniumNextRegistration("");
    accordionNextRegister("");
    if (p.bowedRead && p.bowed.kind == BowedChoice::kOne && p.ens->size() > 0)
      if (auto* bp = dynamic_cast<BowPlayer*>(&p.ens->player(0))) {
        // (no notes together: every key as before; chords: the director's plan alone)
        bp->setDoubleStops(p.bowed.chords ? 1 : 0);
        p.ens->compass().chordMoved += p.bowMoved;
        p.ens->compass().chordDropped += p.bowDropped;
      }
    // (a wind player's line: its overlaps slurs, its tails in its own seat; a chord's notes still get players of their own)
    if (windLine) p.ens->setMono(true);
    if (auto gt = guitarTunings.find(id); gt != guitarTunings.end())  // (the director's tuning and capo: the strings rebuilt)
      for (int q = 0; q < p.ens->size(); ++q) {
        if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(q))) gp->setTuning(gt->second);
        else if (auto* jp = dynamic_cast<JazzGuitarPlayer*>(&p.ens->player(q))) jp->setTuning(gt->second);
      }
    if (auto bt = bassTunings.find(id); bt != bassTunings.end()) {  // (the director's bass tuning: the strings rebuilt, the low B reached)
      for (int q = 0; q < p.ens->size(); ++q) {
        if (auto* bp = dynamic_cast<BassLinePlayer*>(&p.ens->player(q))) bp->setBassTuning(bt->second);
        else if (auto* fp = dynamic_cast<FretlessBassPlayer*>(&p.ens->player(q))) fp->setBassTuning(bt->second);
      }
      p.ens->setReach(bt->second.open[0], p.inst->hi + p.inst->transpose);
    }
    if (auto bp = bassPart.find(id); bp != bassPart.end()) {
      const BassVoices bv = bassVoices(bp->second);
      p.ens->setMono(bv.mono);
      std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, id / 128 + 1, bv.why.c_str());
    }
    if (drumsBack && id / 128 == 9 && !saidBack && p.ens->mainRoom()) {
      saidBack = true;
      const int direct = int(std::lround(100 * p.ens->mainRoom()->directShare()));
      std::fprintf(stderr, "  the drums: %.1f m behind the band: direct %d %%, reverberant %d %% (a drum of level trim 1; a trimmed-up one less reverberant); the grand's room mics hear them\n", drumRoom.back, direct, 100 - direct);
    }
    if (closeUp) {
      SteelPlate::Spec ps;
      ps.fs = kRate;
      ps.t60 = knob("PJ_RIFF_PLATE_T60", 0.8);
      ps.preDelay = 1e-3 * knob("PJ_RIFF_PLATE_PRE", 32);
      // (The owner: 12 % to an 800 ms reverb, 5 % to a tap delay; its time the song's sixteenth, brought within
      // 80 .. 160 ms: a repeat on the grid of the dead hits.)
      ps.sendDb = knob("PJ_RIFF_PLATE", -18.4);
      ps.slapDb = knob("PJ_RIFF_SLAP", -26);
      {
        std::vector<double> len;
        for (const Song::Tempo& x : song.tempo) len.push_back(x.len);
        double tap = 0.1;
        if (!len.empty()) {
          std::nth_element(len.begin(), len.begin() + len.size() / 2, len.end());
          tap = len[len.size() / 2] / 4;
          while (tap > 0.16) tap /= 2;
          while (tap < 0.08) tap *= 2;
        }
        ps.slap = 1e-3 * knob("PJ_RIFF_SLAPMS", 1e3 * tap);
      }
      if (ps.sendDb > -90 || ps.slapDb > -90) p.plate.reset(new SteelPlate(ps));
      SteelPlate::Spec lr;
      lr.fs = kRate;
      lr.t60 = 0.35;
      lr.preDelay = 0.008;
      lr.lowHz = 200;
      lr.highHz = 4000;
      lr.sendDb = knob("PJ_RIFF_LIVE", -99);
      if (lr.sendDb > -90) p.live.reset(new SteelPlate(lr));
    }
    p.ens->setKeepTails(std::strcmp(p.inst->family, "pad") == 0 || std::strcmp(p.inst->family, "fx") == 0 ? kPadTail : kTail);
    p.ens->setVelocityGain(true);
    p.gmGain = float(fastPow(10.0, gmLevelDb(p.inst->name) / 20));
    // (a jazz trio's double bass, PJ_TRIO_BASS_DB: the owner 2026-12-11, "make the double bass in jazz trio (piano, drums,
    // upright bass) -- 3 db louder". A jazz file whose parts are pianos, the double bass and the drums, all three there)
    // (gJazzTrio, from the whole file: a part left out by -only still makes the band)
    if (std::strcmp(p.inst->name, "double-bass") == 0 && gJazzTrio && jazzBandFile()) {
      static const double kTrioBass = knob("PJ_TRIO_BASS_DB", 3);
      if (kTrioBass != 0) {
        p.gmGain *= float(fastPow(10.0, kTrioBass / 20));
        std::fprintf(stderr, "  (a jazz trio: its double bass %+.1f dB)\n", kTrioBass);
      }
    }
    // (the woodwinds in an orchestra: the owner 2026-12-13 on Beethoven's First, II, "in relation to others, I'm thinking
    // flute is 2 db too silent", then "clarinets and oboe also could get 2 db more each"; one player a line, as written:
    // PJ_ORCH_FLUTE_DB, PJ_ORCH_OBOE_DB, PJ_ORCH_CLARINET_DB)
    if (gOrchestraFile) {
      const std::string wn = p.inst->name;
      static const double kOrchFlute = knob("PJ_ORCH_FLUTE_DB", 2), kOrchOboe = knob("PJ_ORCH_OBOE_DB", 2),
                          kOrchClarinet = knob("PJ_ORCH_CLARINET_DB", 2);
      const double wdb = wn == "flute" ? kOrchFlute : wn == "oboe" ? kOrchOboe : wn == "clarinet" ? kOrchClarinet : 0;
      if (wdb != 0) {
        p.gmGain *= float(fastPow(10.0, wdb / 20));
        std::fprintf(stderr, "  (an orchestra: its %s %+.1f dB)\n", wn.c_str(), wdb);
      }
    }
    // (the upright in a jazz band, the trio's too: the owner 2026-12-12, "upright bass can be 0.5 db lower in volume";
    // 2026-12-13, "make jazz upright 0.5 db less loud": -1; PJ_JAZZ_BASS_DB)
    if (std::strcmp(p.inst->name, "double-bass") == 0 && jazzBandFile()) {
      static const double kJazzBass = knob("PJ_JAZZ_BASS_DB", -1.0);
      if (kJazzBass != 0) p.gmGain *= float(fastPow(10.0, kJazzBass / 20));
    }
    if (p.bowedRead && p.bowed.kind != BowedChoice::kOne)
      std::fprintf(stderr, "  channel %2d: %s (%d at once; %s)\n", id / 128 + 1, p.inst->name, p.maxHeld,
                   p.bowed.kind == BowedChoice::kFew ? strf("%d players", p.bowed.players).c_str() : "its section");
    else if (p.inst->oneVoice() && p.maxHeld > 1 && id / 128 != 9 && std::strcmp(p.inst->name, "voice-lead") == 0 &&
             knob("PJ_SINGER", 1) > 0 && knob("PJ_SINGER_HARMONY", 3) > 0)
      std::fprintf(stderr, "  channel %2d: %s (%d at once: one singer; the lower notes of what begins together, harmony singers)\n", id / 128 + 1, p.inst->name, p.maxHeld);
    else if (p.inst->oneVoice())
      std::fprintf(stderr, "  %s %2d: %s (%d at once, one voice)\n", id / 128 == 9 ? "drums  " : "channel", id / 128 + 1,
                   p.inst->name, p.maxHeld);
    else
      std::fprintf(stderr, "  %s %2d: %s (%d held at once; %d voices for their tails)\n", id / 128 == 9 ? "drums  " : "channel",
                   id / 128 + 1, p.inst->name, p.maxHeld, poly);
  }
  // A part-song's choir (PJ_CHOIR_SECTIONS, on): the choir channels that each sing one line (at
  // most two notes at once) are its voice parts. Each is named by its median pitch, the nearest of
  // the soprano's (A4), the alto's (D4), the tenor's (G3) and the bass's (C3): two lines on one
  // name a divided part (SSAATTBB: the second sopranos the mezzos, the first basses the
  // baritones). Each sings with its own section alone, standing in its own block, from the left
  // the highest line to the right the lowest: the harmony laid out across the stage.
  if (knob("PJ_CHOIR_SECTIONS", 1) > 0) {
    std::vector<std::pair<double, int>> lines;  // (median key, part id)
    std::map<int, std::vector<int>> keysOf;
    int pg[16] = {};
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ech] = e.a;
      if (kind == 0x90 && e.b > 0) keysOf[ech * 128 + pg[ech]].push_back(e.a);
    }
    for (auto& [id, p] : parts) {
      // (not the lead voice: a few singers of the choir, not a section of it)
      if (id / 128 == 9 || std::strcmp(p.inst->family, "choir") != 0 || p.maxHeld > 2 || choirVariant(*p.inst).singers > 0) continue;
      std::vector<int>& k = keysOf[id];
      if (k.empty()) continue;
      std::nth_element(k.begin(), k.begin() + k.size() / 2, k.end());
      lines.push_back({double(k[k.size() / 2]), id});
    }
    if (lines.size() >= 2) {
      std::stable_sort(lines.begin(), lines.end(), [](auto& a, auto& b) { return a.first > b.first; });
      static const int kCentre[4] = {69, 62, 55, 48};  // S A T B
      const int n = int(lines.size());
      std::vector<int> group(n);
      for (int i = 0; i < n; ++i) {
        int g = 0;
        for (int j = 1; j < 4; ++j)
          if (std::fabs(lines[i].first - kCentre[j]) < std::fabs(lines[i].first - kCentre[g])) g = j;
        group[i] = i ? std::max(g, group[i - 1]) : g;  // (never above the line over it)
      }
      // (four lines are SATB, eight SSAATTBB, however they are voiced)
      if (n == 4 || n == 8)
        for (int i = 0; i < n; ++i) group[i] = i * 4 / n;
      std::string named = "  (the choir in sections, from the left:";
      for (int i = 0; i < n; ++i) {
        const bool upper = i + 1 < n && group[i + 1] == group[i], lower = i > 0 && group[i - 1] == group[i];
        int part = group[i] == 0 ? (lower ? kChoirMezzo : kChoirSoprano)
                 : group[i] == 1 ? kChoirAlto
                 : group[i] == 2 ? kChoirTenor
                 : (upper ? kChoirBaritone : kChoirBass);
        parts[lines[i].second].ens->setChoirRole(part, i, n);
        named += strf(" channel %d %s%s", lines[i].second / 128 + 1, kChoirPart[part].name, i + 1 < n ? "," : ")\n");
      }
      std::fprintf(stderr, "%s", named.c_str());
    }
  }
  // The choir parts that do not sing in sections are one choir (PJ_CHOIR_SHARED, 1; src/choir.cc
  // joinChoir): the aahs, the oohs, the choir pad and the lead voice's few, the same singers.
  // Choir tradition by director style & piece title/names (OrchestraReview Voices #5 & #9):
  // 1 Baroque/Lutheran, 2 Gospel/spiritual, 3 Bulgarian/Balkan, 4 Georgian (non-JI scale).
  {
    int cStyle = dir.style == 1 ? 1 : 0;
    std::string lo;
    const std::string meta = path + " " + song.title + " " + song.names;
    lo.reserve(meta.size());
    for (char c : unaccented(meta)) lo += std::isalpha(uint8_t(c)) ? char(std::tolower(uint8_t(c))) : ' ';
    lo = " " + lo + " ";
    auto hasCh = [&](std::initializer_list<const char*> ws) {
      for (const char* w : ws) if (lo.find(std::string(" ") + w + " ") != std::string::npos) return true;
      return false;
    };
    if (hasCh({"georgian", "kartuli", "krimanchuli", "chakrulo", "shen khar", "tsintskaro"})) cStyle = 4;
    else if (hasCh({"bulgarian", "bulgaria", "bulgares", "bulgare", "balkan", "mystere", "kaval sviri", "polegnala"})) cStyle = 3;
    // (a spiritual, and the hymn "Amazing Grace", are a gospel choir's only with a rhythm section: the concert spiritual
    // and the plain hymn are other schools. PJ_CHOIR_SPIRITUAL 1: always, as before)
    else if (hasCh({"gospel", "oh happy day", "mahalia"}) ||
             (hasCh({"spiritual", "spirituals", "amazing grace"}) &&
              (knob("PJ_CHOIR_SPIRITUAL", 0) > 0 || std::any_of(parts.begin(), parts.end(), [](const auto& q) { return q.first / 128 == 9; })))) cStyle = 2;
    // (the polyphony of the Renaissance: the straighter tone of the Baroque choir)
    else if (hasCh({"palestrina", "tallis", "byrd", "victoria", "lassus", "josquin", "ockeghem", "gesualdo", "sheppard", "taverner", "dufay", "gregorian"})) cStyle = 1;
    {  // (0 too: not the last file's)
      for (auto& [id, p] : parts)
        if (id / 128 != 9 && std::strcmp(p.inst->family, "choir") == 0) p.ens->setChoirStyle(cStyle);
    }
  }
  if (knob("PJ_CHOIR_SHARED", 1) > 0) {
    Ensemble* host = nullptr;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || std::strcmp(p.inst->family, "choir") != 0 || !p.ens->wholeChoir()) continue;
      // (the lead voice sung by its own singer, PJ_SINGER 1: not the choir's few)
      if (std::strcmp(p.inst->name, "voice-lead") == 0 && knob("PJ_SINGER", 1) > 0) continue;
      if (!host) host = p.ens.get();
      else p.ens->joinChoir(*host);
    }
  }
  // The brass section: the part read once with the rest of the song (src/brasssect.h): which
  // section it stands for, and under each onset the song's chord, to voice a sparse part by.
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || !brassSectionInstrument(*p.inst)) continue;
    std::vector<BrassNoteIn> notes;
    std::map<int, std::pair<size_t, int>> on;  // channel * 128 + key -> (its event, the program then)
    int pg[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ech] = e.a;
      if (kind == 0x90 && e.b > 0) {
        on[ech * 128 + e.a] = {i, pg[ech]};
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(ech * 128 + e.a);
        if (it == on.end()) continue;
        const Event& o = song.ev[it->second.first];
        notes.push_back({o.t, e.t, long(o.tick), ech, o.a, o.b, it->second.second,
                         ech == id / 128 && it->second.second == id % 128, o.shout});
        on.erase(it);
      }
    }
    p.bplan.reset(new BrassPlan(planBrassSection(notes, song.div, dir.style)));
    p.ens->setBrassMode(p.bplan->mode);
    std::fprintf(stderr, "    (%s)\n", p.bplan->summary.c_str());
  }
  // The plucked double bass: where the bassist slaps (bassinst.h: planBassSlaps).
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || !p.ens || p.ens->size() == 0) continue;
    auto* bp = dynamic_cast<BassPlayer*>(&p.ens->player(0));
    if (!bp || dynamic_cast<BowPlayer*>(bp)) continue;
    std::vector<BassSlapNote> notes;
    int pg[16] = {};
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pg[ech] = e.a;
      if (kind == 0x90 && e.b > 0 && !e.skip && ech == id / 128 && pg[ech] == id % 128 && !e.dead && !e.thump) notes.push_back({long(e.tick), e.a, e.b});
    }
    // The occasions: a crash cymbal (49, 57; the china, 52) within a 32nd of the note, and the
    // other pitched parts' notes from a beat before to a 32nd after it at forte or more (their
    // median velocity 84 as they arrive here, about a file's 96; two notes at least).
    {
      std::vector<long> crash;
      std::vector<std::pair<long, int>> band;  // (tick, velocity)
      for (const Event& e : song.ev) {
        const int ech = e.status & 15;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
        if (ech == 9 && (e.a == 49 || e.a == 57 || e.a == 52)) crash.push_back(long(e.tick));
        else if (ech != 9 && ech != id / 128) band.push_back({long(e.tick), e.b});
      }
      const long near = song.div / 8;
      for (BassSlapNote& n : notes) {
        for (const Song::Tempo& x : song.tempo)
          if (x.beat <= double(n.tick) / song.div + 1e-6) n.bpm = 60 / x.len;
        bool c = false;
        for (long t : crash) c |= std::labs(t - n.tick) <= near;
        if (!c) continue;
        std::vector<int> v;
        for (auto& [t, vel] : band)
          if (t >= n.tick - song.div && t <= n.tick + near) v.push_back(vel);
        if (v.size() < 2) continue;
        std::sort(v.begin(), v.end());
        n.crashForte = v[v.size() / 2] >= 84;
      }
    }
    const std::vector<bool> sl = planBassSlaps(notes, song.div, song.barTicks, streamSeed(Stream::kBassSlapPlan, uint32_t(id)));
    std::string at;
    const long barT = song.barTicks ? song.barTicks : 4L * song.div;
    for (size_t i = 0; i < notes.size(); ++i)
      if (sl[i] && p.slaps.insert({notes[i].key, notes[i].tick}).second)
        at += (at.empty() ? " in bars " : ", ") + std::to_string(notes[i].tick / barT + 1);
    // (A slap's snap is heard at once: of the advance it keeps its finger's pull, as long as any
    // other's, and a quarter of the rest (the owner, 2026-11-29; PJ_BASS_SLAP_AHEAD).)
    static const double kSlapAhead = knob("PJ_BASS_SLAP_AHEAD", 0.25);
    bool later = false;
    for (Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) == id / 128 && e.ahead > 0 && p.slaps.count({e.a, long(e.tick)})) {
        const double less = (1 - kSlapAhead) * std::max(0.0, e.ahead - notePull(*p.inst));
        e.t += less;
        e.ahead -= float(less);
        later = true;
      }
    if (later) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    if (!notes.empty()) std::fprintf(stderr, "    (the bassist slaps %zu of %zu notes%s)\n", p.slaps.size(), notes.size(), at.c_str());
  }
  // The basses' left hands: slurs, slides, scoops (src/bassplan.h).
  for (auto& [id, p] : parts) {
    if (id / 128 == 9 || !p.ens || p.ens->size() == 0 || song.div <= 0 || song.tempo.empty()) continue;
    const BassHand hand = bassHand(p.inst->name);
    static const double kDig = knob("PJ_BASS_SLUR_DIG", 1.08);
    if (!hand.any() || !dynamic_cast<SlurringBass*>(&p.ens->player(0))) continue;
    // (The ornaments of a jazz or blues part on the grid (src/bassplan.h) are that part's left hand; in a jazz band's file GM 36 is an upright's
    // line, whose walk does not slide on a fretless.)
    if (bassOrns.count(id) || (hand.fretless && jazzBandFile())) continue;
    std::vector<BassSlurNote> notes;
    std::vector<std::pair<size_t, size_t>> where;  // (each note's events: on, off)
    std::map<int, size_t> on;
    int pg = -1;
    std::vector<RiffBand> band;
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int kind = e.status & 0xf0;
      if ((e.status & 15) != id / 128) continue;
      if (kind == 0xc0) pg = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (e.skip || e.thump || (pg >= 0 ? pg : 0) != id % 128) continue;
        on[e.a] = notes.size();
        notes.push_back({e.t + e.ahead, e.t + e.ahead + 0.2, double(e.tick) / song.div, e.a, e.b, e.dead, e.addedDead, p.slaps.count({e.a, long(e.tick)}) > 0});
        where.push_back({i, size_t(-1)});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it == on.end()) continue;
        notes[it->second].off = e.t + song.ev[where[it->second].first].ahead;
        where[it->second].second = i;
        on.erase(it);
      }
    }
    if (notes.size() < 2) continue;
    for (const RiffHeard& h : riffHeard)
      if (h.ch != id / 128 && h.ch != 9) band.push_back(h.n);
    std::vector<double> quarters;
    for (const Song::Tempo& x : song.tempo) quarters.push_back(x.len);
    std::nth_element(quarters.begin(), quarters.begin() + quarters.size() / 2, quarters.end());
    const double barBeats = song.barTicks > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    const PlanBassTuning tuned(hand.upright ? BassTuning() : bassTuningOf(id));
    BassPlan bp = planBassSlurs(notes, band, quarters[quarters.size() / 2], barBeats, hand, freePlan);
    if (bp.summary.empty()) continue;
    std::fprintf(stderr, "    (the bassist's left hand: %s)\n", bp.summary.c_str());
    // Their events: a join is heard as the finger moves, not a pull and a bloom after it.
    for (size_t j = 0; j < notes.size(); ++j) {
      const BassStroke& s = bp.strokes[j];
      Event& e = song.ev[where[j].first];
      if (s.how == BassStroke::kSlur || s.how == BassStroke::kSlide) {
        double t = std::max(0.0, notes[j].t - s.lead);
        if (where[j].second != size_t(-1)) t = std::min(t, std::max(e.t, song.ev[where[j].second].t - 0.02));
        e.ahead = float(std::max(0.0, notes[j].t - t));
        e.t = t;
      } else if (s.how == BassStroke::kScoop) {
        const double room = j ? 0.4 * (notes[j].t - notes[j - 1].t) : s.lead;
        const double by = std::min({s.lead, room, e.t});
        e.t -= by;
        e.ahead += float(by);
      }
    }
    for (size_t j = 0; j < notes.size(); ++j) {
      BassStroke s = bp.strokes[j];
      Event& e = song.ev[where[j].first];
      if (s.key >= 0) {  // (a slurred skip: the dead note's key and touch; its finger's pull as any other's)
        e.a = uint8_t(s.key);
        e.dead = e.addedDead = false;
        e.b = uint8_t(std::clamp(int(0.8 * notes[j + 1].vel), 1, 127));
        if (where[j].second != size_t(-1)) song.ev[where[j].second].a = e.a;
      }
      // (The stroke that carries two notes or more is dug in a little.)
      if (s.joins && s.shift == 0 && s.how == BassStroke::kPluck && s.key < 0) e.b = uint8_t(std::clamp(int(std::lround(e.b * kDig)), 1, std::max(int(e.b), 122)));
      if (s.shift != 0 && j + 1 < notes.size()) s.shiftIn = std::max(0.02, song.ev[where[j + 1].first].t - e.t + s.shiftIn);
      if (s.planned()) p.bassStrokes[{e.a, long(e.tick)}] = s;
    }
    std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // A Tonewheel: its notes by track, its pedals and manuals and drawbars planned (src/tonewheelplan.h).
  for (auto& [id, p] : parts) {
    if (std::strcmp(p.inst->family, "tonewheel") != 0 || id / 128 == 9) continue;
    std::vector<TonewheelNote> notes;
    std::map<int, std::pair<uint64_t, int>> on;  // channel * 128 + key -> (tick, velocity)
    int progs[16] = {}, cc11[16];
    std::fill(cc11, cc11 + 16, 127);
    std::map<int, int> onExpr;  // channel * 128 + key -> its channel's expression then
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) progs[ech] = e.a;
      if (kind == 0xb0 && e.a == 11) cc11[ech] = e.b;
      if (ech == 9 || !isTonewheel(forProgram(progs[ech]))) continue;
      if (kind == 0x90 && e.b > 0) {
        on[ech * 128 + e.a] = {e.tick, e.b};
        onExpr[ech * 128 + e.a] = cc11[ech];
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(ech * 128 + e.a);
        if (it == on.end()) continue;
        // (an instrument routing to one division: tonewheel-upper-manual, -lower-manual, -pedal)
        const std::string nm = forProgram(progs[ech])->name;
        const int forced = nm == "tonewheel-upper-manual" ? TonewheelModel::kUpper : nm == "tonewheel-lower-manual" ? TonewheelModel::kLower
                         : nm == "tonewheel-pedal" ? TonewheelModel::kPedal : -1;
        notes.push_back({ech * 1000 + e.track, long(it->second.first), long(e.tick), e.a, it->second.second, ech, onExpr[ech * 128 + e.a], forced});
        on.erase(it);
      }
    }
    // Does the file set the Rotary itself (the mod wheel, CC82)? Its sustain pedal holds the notes, as General MIDI's
    // does: until 2026-12-20 it was the Rotary's switch, any of it stopped the plan's, and what the file held by the
    // pedal stopped with the keys. (PJ_TONEWHEEL_PEDALHOLD=0: so)
    static const bool kPedalHolds = knob("PJ_TONEWHEEL_PEDALHOLD", 1) > 0;
    bool fileRotary = false, fileExpr = false;
    {
      int pg[16] = {};
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ech] = e.a;
        if (kind == 0xb0 && ech != 9 && isTonewheel(forProgram(pg[ech])) && (e.a == 82 || ((e.a == 1 || (e.a == 64 && !kPedalHolds)) && fileTonewheel(pg[ech]))))
          fileRotary = true;
        if (kind == 0xb0 && ech != 9 && isTonewheel(forProgram(pg[ech])) && e.a == 11) fileExpr = true;
      }
    }
    for (const TonewheelNote& n : notes) ++p.tonewheelChans[n.ch];
    const double bpm = song.tempo.empty() ? 120 : 60 / song.tempo[0].len;
    auto secondsAt = [&song](long tick) {
      const double b = double(tick) / song.div;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    std::vector<std::pair<long, long>> meters;  // (none in the file: the bar it was found to have, or 4/4)
    for (const auto& [t, len] : song.meters) meters.push_back({long(t), len});
    if (meters.empty() && song.barTicks > 0) meters.push_back({0, long(song.barTicks)});
    p.hplan.reset(new TonewheelPlan(planTonewheel(notes, song.div, bpm, p.inst->name, fileRotary, fileExpr, secondsAt, meters)));
    for (const TonewheelPlan::Extra& x : p.hplan->extra) {
      p.hx.push_back({x.on, 1, x.pitch, x.vel, x.div});
      p.hx.push_back({x.off, 0, x.pitch, 0, x.div});
    }
    std::sort(p.hx.begin(), p.hx.end());  // (at one tick, a release before a press)
    std::string sum = p.hplan->summary;
    for (size_t at = 0; (at = sum.find('\n', at)) != std::string::npos && at + 1 < sum.size(); at += 5) sum.insert(at + 1, "    ");
    std::fprintf(stderr, "    %s", sum.c_str());
    if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) {
      hp->setRegistration(p.hplan->reg);
      hp->setPedalHolds(kPedalHolds);
      hp->setRotaryExternal();  // (the file's controls or the plan: the player does not ride it)
    }
  }
  // A piano among an orchestra is not miked: it is heard through the hall, as the players around
  // it are. An orchestra here: bowed strings with at least two kinds of wind or brass, and next to
  // no drum kit (a band with a string pad keeps its close-miked piano). PJ_PIANO_HALL: 0 never,
  // 1 always.
  {
    const double hall = knob("PJ_PIANO_HALL", -1);
    int prog[16] = {};
    size_t notes = 0, kit = 0, bowed = 0;
    std::set<int> blown;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (kind != 0x90 || e.b == 0) continue;
      ++notes;
      if (ch == 9) { ++kit; continue; }
      const int g = prog[ch];
      if ((g >= 40 && g <= 45) || (g >= 48 && g <= 49)) ++bowed;
      if ((g >= 56 && g <= 61) || (g >= 64 && g <= 75)) blown.insert(g);
    }
    const bool orchestra = bowed > 0 && blown.size() >= 2 && kit * 10 < notes;
    if (hall > 0 || (hall < 0 && orchestra))
      for (auto& [id, p] : parts)
        for (int q = 0; q < p.ens->size(); ++q)
          if (auto* pm = dynamic_cast<PianoModel*>(&p.ens->model(q))) pm->concertHall(true);
    // (the plan says how each piano is heard: what feeds the room, and what the audience's
    // microphones then take of it, as energy)
    const bool wanted = hall > 0 || (hall < 0 && orchestra);
    for (auto& [id, p] : parts) {
      if (p.ens->size() < 1) continue;
      const auto* pm = dynamic_cast<PianoModel*>(&p.ens->model(0));
      if (!pm) continue;
      const int board = int(std::lround(100 * pm->boardShare()));
      const char* why = !pm->inConcertHall() && board ? "-piano_close"
                        : board ? (hall > 0 ? "PJ_PIANO_HALL=1" : "with an orchestra")
                        : wanted ? "this piano has no board regions to send"
                        : hall == 0 ? "PJ_PIANO_HALL=0" : "no orchestra";
      if (std::strcmp(p.inst->name, "grand-piano") == 0) std::fprintf(stderr, "  piano   %2d: tuning: %s\n", id / 128 + 1, pianoTuningName());
      std::fprintf(stderr, "  piano   %2d: %s: close mics %d %%, board into the room %d %%, hammers' direct sound %d %% (%s)", id / 128 + 1, p.inst->name, 100 - board, board, int(std::lround(100 * pm->actionShare())), why);
      if (const Room* rm = p.ens->mainRoom()) {
        const int direct = int(std::lround(100 * rm->directShare()));
        std::fprintf(stderr, "; audience mics in the %s: direct %d %%, reverberant %d %%", rm->spec().name, direct, 100 - direct);
      } else {
        std::fprintf(stderr, "; no room");
      }
      std::fprintf(stderr, "\n");
    }
  }
  // The drums spread over their rims (Tube::spreadOn): each a place in the room, not a point,
  // every stroke thrown a little differently. (Not those with their own: the cymbals' plate
  // groups, the snare's directional parts.) PJ_DRUM_SPREAD=0: points.
  if (knob("PJ_DRUM_SPREAD", 1) != 0)
    for (auto& [id, p] : parts) {
      if (id / 128 != 9) continue;
      const std::string nm = p.inst->name;
      auto has = [&](const char* w) { return nm.find(w) != std::string::npos; };
      const double radius = has("kick") ? 0.25 : has("bongo") ? 0.09 : has("darbuka") ? 0.11
                          : (has("tom") || has("conga") || has("timbale") || has("surdo") || has("taiko") || has("tabla")) ? 0.15
                          : 0.06;
      for (int q = 0; q < p.ens->size(); ++q) {
        Tube& t = p.ens->model(q);
        if (t.parts() > 0 || t.dipoleAxes()) continue;
        // (the owner, 2026-11-29: "the woosh and other drums should send majority of their sound upwards (and downwards) into
        // the space ... the high frequencies are practically directed": the lying heads' and the hi-hat's highs up and
        // down, the bass drum's, whose head stands, ahead and back; the hand-held things as before)
        const double upDb = knob("PJ_DRUM_UPDOWN", -10);
        const bool flat = has("tom") || has("conga") || has("bongo") || has("timbale") || has("surdo") || has("taiko") || has("tabla") || has("snare") || has("hat") || has("cymbal");
        // (the castanets' two shells send their highs from their faces, ahead and back as they are held, and less from their edges:
        // they turn, CastanetTurn. PJ_CAST_EDGE: the edges against the faces, dB; 0: alike all round)
        static const double castEdge = std::clamp(knob("PJ_CAST_EDGE", -10), -40.0, 0.0);
        if (nm == "castanets" && castEdge < 0) {
          t.spreadOn(0.035, streamSeed(Stream::kDrumSpread, uint32_t(id), uint32_t(q)), 2, std::pow(10.0, castEdge / 20));
          continue;
        }
        t.spreadOn(radius, streamSeed(Stream::kDrumSpread, uint32_t(id), uint32_t(q)), upDb >= 0 ? 0 : has("kick") || has("darbuka") ? 2 : flat ? 1 : 0,
                   std::pow(10.0, upDb / 20));
      }
      static const bool kDrumMoves = knob("PJ_DRUM_MOVE", 1) > 0;
      const bool pair = kDrumMoves && std::strcmp(p.inst->name, "clash-cymbals") == 0 && p.ens->mainRoom();
      if (pair)
        for (int q = 0; q < p.ens->size(); ++q) p.ens->model(q).setFar();
      // (those in the hands and the lap through delays that glide too: over whole delays the highs of a drum's parts step against
      // each other. Before placeParts, which tells the room. PJ_DRUM_GLIDE=0: whole delays)
      static const bool kGlide = knob("PJ_DRUM_GLIDE", 1) > 0;
      if (const DrumMove* m = kGlide && kDrumMoves && p.ens->mainRoom() ? drumMove(p.inst->name) : nullptr; m && m->reach > 0)
        for (int q = 0; q < p.ens->size(); ++q) p.ens->model(q).setFar();
      p.ens->placeParts();
      if (pair && p.ens->size() > 0 && p.ens->model(0).parts() == 18) {  // (an orchestra's cymbals, clashed and opened to the audience)
        std::vector<double> strokes;
        int pr = 0;
        for (const Event& e : song.ev) {
          if ((e.status & 15) != 9 || e.status >= 0xf0) continue;
          if ((e.status & 0xf0) == 0xc0) pr = e.a;
          if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
          const Drum d = drumFor(e.a, kitOf(pr), song.gs, kitProg(pr));
          if (d.inst && std::strcmp(d.inst, p.inst->name) == 0) strokes.push_back(e.t);
        }
        if (knob("PJ_MOVE_LOG", 0) > 0) std::fprintf(stderr, "  (clash-cymbals: %zu clashes, each opened to the audience)\n", strokes.size());
        p.ens->moveTogether(std::make_unique<ClashPair>(std::move(strokes)), 0);
      }
      // (the hung ones swinging after each stroke, those in the hands moving with the beat: src/drummoves.h. PJ_DRUM_MOVE=0: in place)
      const DrumMove* dm = kDrumMoves && p.ens->mainRoom() ? drumMove(p.inst->name) : nullptr;
      if (dm && std::strcmp(p.inst->name, "castanets") == 0 && p.ens->size() > 0 && p.ens->model(0).parts() > 0) {
        std::vector<CastanetTurn::Stroke> strokes;
        int pr = 0;
        for (const Event& e : song.ev) {
          if ((e.status & 15) != 9 || e.status >= 0xf0) continue;
          if ((e.status & 0xf0) == 0xc0) pr = e.a;
          if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
          const Drum d = drumFor(e.a, kitOf(pr), song.gs, kitProg(pr));
          if (d.inst && std::strcmp(d.inst, "castanets") == 0) strokes.push_back({e.t, e.b / 127.0});
        }
        p.ens->moveTogether(std::make_unique<CastanetTurn>(*dm, std::move(strokes), streamSeed(Stream::kDrumMove, uint32_t(id)),
                                                           streamSeed(Stream::kCastanetTurn, uint32_t(id))), 0);
      } else if (dm && p.ens->size() > 0 && p.ens->model(0).parts() > 0) {
        p.ens->moveTogether(std::make_unique<DrumBody>(*dm, streamSeed(Stream::kDrumMove, uint32_t(id))), 0);
        if (knob("PJ_MOVE_LOG", 0) > 0) std::fprintf(stderr, "  (%s: %s)\n", p.inst->name, dm->reach > 0 ? "moving in the hands" : "swinging on its stand");
      }
    }
  // The shakuhachi held in the hands (Tube::aimOn): each opening its own place in the room, as
  // the player aims the instrument (src/player.cc, src/reedplayer.cc). PJ_SHAKU_AIM=0: a point, as before.
  if (knob("PJ_SHAKU_AIM", 1) != 0)
    for (auto& [id, p] : parts) {
      // (and, the owner 2026-11-28, the winds whose players move them as they play: the clarinet,
      // the oboe, the cor anglais and the recorder circling a little, the flutes swayed; heldaim.h;
      // PJ_HELD_AIM=0: the shakuhachi alone)
      static const bool kHeldAim = knob("PJ_HELD_AIM", 1) > 0;
      static const char* const kHeld[] = {"clarinet", "oboe", "english-horn", "flute", "flute-c", "piccolo", "baroque-flute",
                                                  "alto", "bass"};  // (the alto and bass flutes, 2026-12-03)
      const bool recorder = std::strcmp(p.inst->family, "recorder") == 0;
      bool held = std::strcmp(p.inst->name, "shakuhachi") == 0 || (kHeldAim && recorder);
      // (the Wiener and the Baroque oboe, the Oehler and the classical clarinet as their parent: calibName. Until 2026-12-20
      // they stood in the room as points. PJ_HELD_KIN=0: as then)
      static const bool kHeldKin = knob("PJ_HELD_KIN", 1) > 0;
      const bool reedKin = kHeldKin && (std::strcmp(p.inst->family, "oboe") == 0 || std::strcmp(p.inst->family, "clarinet") == 0);
      const char* const heldAs = reedKin ? calibName(p.inst->name) : p.inst->name;
      for (const char* nm : kHeld) held = held || (kHeldAim && std::strcmp(heldAs, nm) == 0);
      // (the bassoons on their seat strap, the owner 2026-12-23: the bell +-10 cm, HeldAim::kSeated; not the contrabassoon, on
      // its peg and folded otherwise. PJ_BASSOON_MOVE=0: a point, as before)
      static const bool kBassoonMove = knob("PJ_BASSOON_MOVE", 1) > 0;
      const bool seated = kHeldAim && kBassoonMove && std::strcmp(p.inst->family, "bassoon") == 0 && std::strcmp(p.inst->name, "contrabassoon") != 0;
      held = held || seated;
      // (the bells that beam their highs, the owner 2026-11-28: "clarinet and oboe as well as
      // trumpet are very directional", the whole space to react as they move; Tube::beamOn.
      // PJ_BELL_BEAM scales the beams' orders, 0: none)
      static const double kBeam = knob("PJ_BELL_BEAM", 1);
      struct Beam { const char* name; int bands; double fc1, n1, fc2, n2, low, refDeg; };
      static const Beam kBeams[] = {
          {"clarinet", 2, 1200, 3, 3000, 7, 0, 40}, {"oboe", 2, 1400, 3, 3200, 7, 0, 40},
          {"english-horn", 2, 1000, 3, 2600, 6, 0, 40}, {"trumpet", 2, 900, 4, 2500, 12, 0.3, 15},
          // (the trombone's, 2026-12-24: the trumpet's by the bells' radii, 107 mm to 62)
          {"trombone", 2, 520, 4, 1440, 12, 0.3, 12}, {"german-trombone", 2, 520, 4, 1440, 12, 0.3, 12},
          {"horn", 2, 480, 4, 1380, 12, 0.3, 30},  // (the horn's: its bell turned by the dynamics, src/hornplayer.cc kHornBeam_)
          // (the tuba's, the owner 2026-12-06: "the tuba should project its sound high up into the room, less forward
          // sounding than ... trumpet". Its bell, 470 mm, points up: ka = 1 at 237 Hz, below ~250 Hz all ways, above it
          // "very strongly concentrated on the axis of the bell", the main lobe ~90 degrees at 1 kHz (Pätynen & Lokki
          // 2010, Meyer; research/tuba.md 6): orders 2 from 250 Hz and 4.5 from 900 Hz (-3 dB 45 degrees off). Its
          // reference the bell at the listener (0 degrees: the sound before, the tuba's own), posed up (kTubaUp below), so
          // the hall hears its highs off the ceiling, the listener straight 8 / 18 dB under in the two bands. PJ_TUBA_BEAM=0:
          // none, as before.)
          {"tuba", 2, 250, 2, 900, 4.5, 0.3, 0}};
      const Beam* beam = nullptr;
      for (const Beam& b : kBeams)
        if (kBeam > 0 && std::strcmp(heldAs, b.name) == 0) beam = &b;
      static const bool kHornBeam = knob("PJ_HORN_BEAM", 1) > 0 && knob("PJ_BELLTURN", 1) > 0;
      static const bool kTubaBeam = knob("PJ_TUBA_BEAM", 1) > 0;
      // (the owner, 2026-12-24: "trombone could move a little, +-10 cm": src/hornplayer.h sway_. 0: a point, as before)
      static const bool kTromboneMove = kHeldAim && knob("PJ_TROMBONE_MOVE", 1) > 0;
      // (the tuba's bell up, 75 degrees over the horizontal, leaning a little to the player's right: the listener's left)
      static const double kTubaUp = knob("PJ_TUBA_UP", 75) * M_PI / 180, kTubaSide = knob("PJ_TUBA_SIDE", -15) * M_PI / 180;
      const bool aimIt = held, beamIt = beam && p.ens->mainRoom() &&
                                        (aimIt || std::strcmp(p.inst->name, "trumpet") == 0 || (kHornBeam && std::strcmp(p.inst->name, "horn") == 0) ||
                                         (kTromboneMove && std::strcmp(p.inst->family, "trombone") == 0) ||
                                         (kTubaBeam && std::strcmp(p.inst->name, "tuba") == 0));
      if (!aimIt && !beamIt) continue;
      const int back = std::strcmp(p.inst->name, "shakuhachi") == 0 || recorder ? 0 : -1;  // (hole 1, the thumb's: behind)
      for (int q = 0; q < p.ens->size(); ++q) {
        if (aimIt) p.ens->model(q).aimOn(back);
        if (seated) p.ens->model(q).foldOn();
        if (beamIt && (aimIt || p.ens->model(q).instrument().lip()))  // (unaimed: a horn's player hands its sound over)
        {
          // (a resampled model, the tuba's 20 kHz: its beam fed at the output's rate, Voice::core, Performer::project)
          const double feed = std::abs(p.ens->model(q).fs() - 48000) > 1 ? 48000.0 : 0.0;
          p.ens->model(q).beamOn(beam->bands, beam->fc1, kBeam * beam->n1, beam->fc2, kBeam * beam->n2, beam->low, beam->refDeg * M_PI / 180,
                                 feed);
          if (std::strcmp(p.inst->name, "tuba") == 0) p.ens->model(q).setBellPose(-kTubaUp, kTubaSide);  // (no player turns it)
        }
      }
      p.ens->placeParts();
    }
  // The acoustic guitars and the banjo moving in their players' laps (src/lapsway.h; the owner, 2026-12-24: "can all the
  // acoustic guitars (nylon + steel) and banjo move in space"): the lows nearly all round, the highs beamed from the top
  // (a guitar's broadly, a banjo's head's more), at rest as loud as before. PJ_GUITAR_MOVE=0: a point, as before.
  if (knob("PJ_GUITAR_MOVE", 1) > 0)
    for (auto& [id, p] : parts) {
      const std::string nm = p.inst->name;
      const bool banjo = nm == "banjo", nylon = nm == "nylon-guitar" || nm == "flamenco-guitar", steel = nm == "steel-guitar" || nm == "slide-guitar";
      if (id / 128 == 9 || !(banjo || nylon || steel) || !p.ens->mainRoom()) continue;
      int n = 0;
      for (int q = 0; q < p.ens->size(); ++q) {
        Tube& m = p.ens->model(q);
        if (m.parts() > 0 || m.dipoleAxes()) continue;
        const double feed = std::abs(m.fs() - 48000) > 1 ? 48000.0 : 0.0;
        if (banjo) m.beamOn(2, 900, 1.5, 3000, 4, 0.2, Performer::kLapRest, feed);
        else m.beamOn(2, 700, 1, 2500, 2.5, 0.15, Performer::kLapRest, feed);
        if (m.beamBands() <= 0) continue;
        m.keepSide();
        p.ens->player(q).swayOn(banjo ? LapSway::kBanjo : nylon ? LapSway::kNylon : LapSway::kSteel, streamSeed(Stream::kLapSway, uint32_t(id), uint32_t(q)));
        ++n;
      }
      if (n) p.ens->placeParts();
    }
  // The harp tipping on its player's shoulder with the phrases (src/harplean.h; the owner, 2026-12-24). PJ_HARP_MOVE=0: a point,
  // as before.
  if (knob("PJ_HARP_MOVE", 1) > 0)
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || std::strcmp(p.inst->name, "harp") != 0 || !p.ens->mainRoom()) continue;
      std::vector<HarpLean::Note> notes;
      int pg = 0;
      size_t open[128];
      std::fill(open, open + 128, size_t(-1));
      for (const Event& e : song.ev) {
        const int kind = e.status & 0xf0;
        if (e.status >= 0xf0 || (e.status & 15) != id / 128) continue;
        if (kind == 0xc0) pg = e.a;
        if (kind == 0x90 && e.b > 0) {
          if (pg != id % 128 || e.skip) continue;
          const Cue* c = e.cue >= 0 && size_t(e.cue) < dir.cues.size() ? &dir.cues[size_t(e.cue)] : nullptr;
          open[e.a & 127] = notes.size();
          notes.push_back({e.t, e.t + 0.1, c && c->v[kCuePhraseStart] > 0.5f, c && c->v[kCuePhraseEnd] > 0.5f});
        } else if ((kind == 0x80 || kind == 0x90) && open[e.a & 127] != size_t(-1)) {
          notes[open[e.a & 127]].off = std::max(e.t, notes[open[e.a & 127]].on);
          open[e.a & 127] = size_t(-1);
        }
      }
      const auto phrases = HarpLean::phrases(std::move(notes));
      int n = 0;
      for (int q = 0; q < p.ens->size(); ++q)
        if (auto* hp = dynamic_cast<HarpPlayer*>(&p.ens->player(q)); hp && p.ens->model(q).parts() == 0 && !p.ens->model(q).dipoleAxes())
          hp->leanOn(phrases, streamSeed(Stream::kHarpLean, uint32_t(id), uint32_t(q))), ++n;
      if (n) {
        p.ens->placeParts();
        std::fprintf(stderr, "  (harp %d: tipping with its player over %zu phrases)\n", id / 128 + 1, phrases.size());
      }
    }
  // The church bells and the handbells, each moving by itself (src/bellmoves.h; the owner, 2026-12-24). A song without them:
  // nothing changed. PJ_BELL_MOVE=0: as before.
  static const bool kBellMove = knob("PJ_BELL_MOVE", 1) > 0;
  static const int kChimes = int(knob("PJ_BELLS_ORCH_OCT", 1));
  const bool chimes = kChimes >= 2 || (kChimes > 0 && gOrchestralPiece);  // (C3 .. B3 on the tubes: BarsPlayer::keyOf)
  for (auto& [id, p] : parts)
    if (id / 128 != 9 && std::strcmp(p.inst->name, "tubular-bells") == 0)
      for (int q = 0; q < p.ens->size(); ++q)
        if (auto* bp = dynamic_cast<BarsPlayer*>(&p.ens->player(q))) bp->setChimes(chimes);
  if (kBellMove)
    for (auto& [id, p] : parts) {
      const bool tubes = std::strcmp(p.inst->name, "tubular-bells") == 0, tinkle = std::strcmp(p.inst->name, "tinkle-bell") == 0;
      if (id / 128 == 9 || !(tubes || tinkle) || !p.ens->mainRoom()) continue;
      const int lo = tubes ? 36 : 48, hi = 108, church = !tubes ? 72 : chimes ? 48 : 60;  // (the compass, keys outside folded in; the church bells below this)
      std::vector<BellRinging::Stroke> strokes;
      std::set<int> low, high;
      int pg = 0;
      for (const Event& e : song.ev) {
        if (e.status >= 0xf0 || (e.status & 15) != id / 128) continue;
        if ((e.status & 0xf0) == 0xc0) pg = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip || pg != id % 128) continue;
        int k = e.a;
        while (k < lo) k += 12;
        while (k > hi) k -= 12;
        if (k >= church && tubes) continue;
        (k < church ? low : high).insert(k);
        strokes.push_back({e.t, k, k < church, e.b / 127.0});
      }
      const BellSeats seats = BellSeats::deal({low.begin(), low.end()}, {high.begin(), high.end()});
      int n = 0;
      for (int q = 0; q < p.ens->size(); ++q) {
        Tube& m = p.ens->model(q);
        if (seats.n == 0 || m.parts() > 0 || m.dipoleAxes() || std::abs(m.fs() - 48000) > 1) continue;
        if (auto* bm = dynamic_cast<BarsModel*>(&m)) bm->placeBells(seats);
        else if (auto* mm = dynamic_cast<ModalModel*>(&m)) mm->placeBells(seats);
        if (m.parts() > 0) m.setFar(), ++n;
      }
      if (n == 0) continue;
      p.ens->moveTogether(std::make_unique<BellRinging>(seats, strokes, streamSeed(Stream::kBellMove, uint32_t(id))), 0);
      p.ens->placeParts();
      std::fprintf(stderr, "  (%s %d: %zu church bells swinging, %zu handbells rung)\n", p.inst->name, id / 128 + 1, low.size(), high.size());
    }
  // The other instruments that move with their players, the bird, the helicopter and the gun (src/movers.h; the owner,
  // 2026-12-24). PJ_BODY_MOVE=0: as before.
  static const bool kMoveLog = knob("PJ_MOVE_LOG", 0) > 0;
  if (bodiesMove())
    for (auto& [id, p] : parts) {
      if (id / 128 == 9) continue;
      const std::string nm = p.inst->name;
      const PlayerMove* w = kBellMove && nm == "tinkle-bell" ? nullptr : playerMove(p.inst->name);
      const bool bird = nm == "bird-tweet", heli = nm == "helicopter", gun = nm == "gunshot", pan = nm == "steel-drums";
      int n = 0;
      if (p.ens->mainRoom() && (w || bird || heli || gun || pan)) {
        // (one instrument whatever its voices: moved as one, not each on its own; a synth's strings or brass a section of players)
        const bool one = p.ens->size() > 1 && (w || pan) && nm.compare(0, 6, "synth-") != 0;
        if (one && pan) p.ens->moveTogether(std::make_unique<DrumBody>(*drumMove("steel-drums"), streamSeed(Stream::kBodyMove, uint32_t(id), 0)), 0);
        else if (one) p.ens->moveTogether(std::make_unique<LapSway>(w->way, streamSeed(Stream::kBodyMove, uint32_t(id), 0)), 0);
        for (int q = 0; q < p.ens->size(); ++q) {
          Tube& m = p.ens->model(q);
          if (m.parts() > 0 || m.dipoleAxes()) continue;
          const double feed = one || std::abs(m.fs() - 48000) > 1 ? 48000.0 : 0.0;
          const uint64_t seed = streamSeed(Stream::kBodyMove, uint32_t(id), uint32_t(q));
          if (w) m.beamOn(2, w->fc1, w->n1, w->fc2, w->n2, w->low, 0, feed);
          else if (pan) m.beamOn(2, 800, 1, 2500, 2, 0.1, 0, feed);
          else if (bird) m.beamOn(2, 2500, 1, 5000, 2, 0, 0, feed);
          else if (heli) m.beamOn(1, 300, 0.5, 0, 0, 0, 0, feed);  // (nearly round: it is far)
          else m.beamOn(2, 600, 1, 2500, 2.5, 0.2, 0, feed);
          if (m.beamBands() <= 0) continue;
          m.keepSide();
          if (one) { ++n; continue; }
          std::unique_ptr<Mover> how;
          if (w) how = std::make_unique<LapSway>(w->way, seed);
          else if (pan) how = std::make_unique<DrumBody>(*drumMove("steel-drums"), seed);
          else if (bird) how = std::make_unique<BirdHops>(seed);
          else if (gun) how = std::make_unique<GunStance>(seed);
          else if (auto* mm = dynamic_cast<ModalModel*>(&m); mm && mm->sfx) how = std::make_unique<HelicopterFlight>([fx = mm->sfx.get()](double* x, double* z) { return fx->flightAt(x, z); });
          if (!how) continue;
          if (!w && !pan) m.setFar();
          p.ens->player(q).moveWith(std::move(how), 0);
          ++n;
        }
        if (n) p.ens->placeParts();
      }
      // (the brass, a section's own players too: the bell already beamed above is only given its sway; the rest beamed so)
      int horns = 0;
      p.ens->eachEnsemble([&](Ensemble& e) {
        if (!e.mainRoom()) return;
        bool more = false;
        for (int q = 0; q < e.size(); ++q) {
          auto* hp = dynamic_cast<HornPlayer*>(&e.player(q));
          if (!hp) continue;
          Tube& m = e.model(q);
          const std::string who = m.instrument().name, kin = m.instrument().family;
          const bool tuba = who == "tuba", trumpet = kin == "trumpet" || who.find("trumpet") != std::string::npos, trombone = kin == "trombone", horn = kin == "horn";
          if (!(tuba || trumpet || trombone || horn)) continue;
          const bool muted = who == "muted-trumpet";
          const double feed = std::abs(m.fs() - 48000) > 1 ? 48000.0 : 0.0, deg = M_PI / 180;
          if (m.beamBands() <= 0 && m.parts() == 0) {
            if (trombone) m.beamOn(2, 520, 4, 1440, 12, 0.3, 12 * deg, feed);
            else if (horn) m.beamOn(2, 480, 4, 1380, 12, 0.3, 30 * deg, feed);
            else if (tuba) m.beamOn(2, 250, 2, 900, 4.5, 0.3, 0, feed), m.setBellPose(-75 * deg, -15 * deg);
            else m.beamOn(2, 900, muted ? 2 : 4, 2500, muted ? 6 : 12, 0.3, 15 * deg, feed);  // (a mute's gap a smaller, wider source)
            more = m.beamBands() > 0 || more;
          }
          if (m.beamBands() <= 0) continue;
          hp->standOn(horn ? 0.04 : tuba ? 0.03 : 0.07, tuba || muted, tuba ? -75 * deg : 15 * deg, tuba ? -15 * deg : 0);
          ++horns;
        }
        if (more) e.placeParts();
      });
      if (n + horns > 0) std::fprintf(stderr, "  (%s %d: moving in the room; %d voices)\n", p.inst->name, id / 128 + 1, n + horns);
    }
  // The synth leads (GM 81-87, and the bass and lead, 88, where it plays a lead: its median key C4 or higher) turned into the room as singers turn, phrase by phrase (the
  // owner, 2026-12-05: "make the saw-lead and similar like singers who change their orientation slightly and project
  // differently into the space they are in with 'phrasing'"; Performer::projectOn; PJ_LEAD_PROJECT, 1; 0: a point,
  // as before): the highs beamed as a voice's (over 1.5 kHz order 1.5, over 4 kHz order 4, the lows nearly round),
  // calibrated facing the microphones. In a room, the model at the room's rate.
  if (static const double kProject = knob("PJ_LEAD_PROJECT", 1.0); kProject > 0)
    for (auto& [id, p] : parts) {
      const int prog = id % 128;
      const bool leadLike = ((prog >= 80 && prog <= 86) || (prog == 87 && partMedianKey(song, id / 128, prog) >= 60)) && !leadPlaysChords(song, id / 128, prog);
      // (and, the owner 2026-12-06, "if there is a female choir solist (of the choir), she should project their sound
      // with phrasing in different areas of the reverberant space ... the same for saxophone, flute, panflute, bottle,
      // lead saw tooth etc.": a choir's or a voice's single line (GM 53-55), the saxophones (65-68), the pan flute,
      // the blown bottle, the whistle and the ocarina (76, 77, 79, 80); the flutes, recorders, oboe, clarinet and
      // trumpet move and beam by their own players already)
      const bool voiceLine = prog >= 52 && prog <= 54 && (bodiesMove() || partIsLine(song, id / 128, prog));
      const bool sax = prog >= 64 && prog <= 67, pipe = prog == 75 || prog == 76 || prog == 78 || prog == 79;
      if (p.ens->choirSings()) continue;  // (its singers are turned below, once the lead singer has a seat)
      if (id / 128 == 9 || !(leadLike || voiceLine || sax || pipe) || !p.ens->mainRoom()) continue;
      int n = 0;
      for (int q = 0; q < p.ens->size(); ++q) {
        Tube& m = p.ens->model(q);
        if (m.aimed() || m.beamBands() > 0) continue;
        const double feed = std::abs(m.fs() - 48000) > 1 ? 48000.0 : 0.0;  // (a resampled model: its beam at the output's rate)
        // (the beams: a voice's and a speaker's highs over 1.5 kHz order 1.5, over 4 kHz order 4; a saxophone's bell,
        // its highs through the bell and the open keys, over 1.2 kHz order 2, over 3.5 kHz order 5; an open pipe's
        // edge, broader, over 2 kHz order 1, over 5 kHz order 2)
        if (sax) m.beamOn(2, 1200, 2, 3500, 5, 0.2, 0, feed);
        else if (pipe) m.beamOn(2, 2000, 1, 5000, 2, 0.3, 0, feed);
        else m.beamOn(2, 1500, 1.5, 4000, 4, 0.15, 0, feed);
        if (m.beamBands() <= 0) continue;
        p.ens->player(q).projectOn(streamSeed(Stream::kLeadProject, uint32_t(id), uint32_t(q)),
                                 !bodiesMove() ? 0 : sax ? 0.07 : pipe ? 0.05 : voiceLine ? 0.04 : 0);
        ++n;
      }
      if (n) {
        p.ens->placeParts();
        std::fprintf(stderr, "  (%s %d: turned into the room by its phrases, as a singer; %d voices)\n", p.inst->name, id / 128 + 1, n);
      }
    }
  // The koto's ji, set for the piece as a player sets them (src/kotoplan.h): its part's notes read
  // first (its channel's, while the channel's program is the koto's).
  for (auto& [id, p] : parts) {
    if (std::strcmp(p.inst->name, "koto") != 0 || p.ens->size() < 1) continue;
    auto* mp = dynamic_cast<ModalPlayer*>(&p.ens->player(0));
    if (!mp) continue;
    const int ch = id / 128, prog = id % 128;
    int pr = 0;
    std::vector<KotoNote> notes;
    std::map<int, size_t> on;
    for (const Event& e : song.ev) {
      if ((e.status & 15) != ch) continue;
      const int kind = e.status & 0xf0;
      if (kind == 0xc0) pr = e.a;
      if (kind == 0x90 && e.b > 0) {
        if (pr != prog) continue;
        on[e.a] = notes.size();
        notes.push_back({e.t, e.t + 0.3, e.a, e.b});
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(e.a);
        if (it != on.end()) {
          notes[it->second].off = e.t;
          on.erase(it);
        }
      }
    }
    if (notes.empty()) continue;
    const KotoPlan plan = planKoto(notes);
    if (plan.steps.empty()) continue;
    mp->setKotoPlan(plan);
    std::fprintf(stderr, "  koto    %2d: %s\n", ch + 1, plan.summary.c_str());
  }
  for (auto& [id, orns] : bassOrns) {
    Part& p = parts.at(id);
    for (int v = 0; v < p.ens->size(); ++v)
      if (auto* bp = dynamic_cast<BowPlayer*>(&p.ens->player(v))) (void)bp;
      else if (auto* bs = dynamic_cast<BassPlayer*>(&p.ens->player(v))) bs->setOrnaments(orns);
      else if (auto* bl = dynamic_cast<BassLinePlayer*>(&p.ens->player(v))) bl->setOrnaments(orns);
  }
  for (auto& [id, slurs] : banjoSlurs) {
    Part& p = parts.at(id);
    std::stable_sort(slurs.begin(), slurs.end(), [](const BanjoSlur& a, const BanjoSlur& b) { return a.t < b.t; });
    for (int v = 0; v < p.ens->size(); ++v)
      if (auto* mp = dynamic_cast<ModalPlayer*>(&p.ens->player(v))) mp->setBanjoPlan(slurs);
  }
  for (auto& [id, plan] : jazzPlans) {
    Part& p = parts.at(id);
    for (int v = 0; v < p.ens->size(); ++v)
      if (auto* jp = dynamic_cast<JazzGuitarPlayer*>(&p.ens->player(v))) jp->setPlan(plan);
      else if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) gp->setPlan(plan);
  }
  {
    // The bottleneck slide and the blue third (GuitarPlayer::setSlide, setBlues). A blues: the bass's reading, or the
    // file's name. The slide: named (slide, bottleneck, Delta, dobro, a resonator), or a blues the director tuned a
    // steel or electric guitar open for (open G, D, E: half of Delta blues is played so). PJ_GUITAR_SLIDE -1 auto, 1, 0.
    std::string words = " ";
    for (char ch : unaccented(path.substr(path.rfind('/') == std::string::npos ? 0 : path.rfind('/') + 1) + " " + song.names))
      words += std::isalpha((unsigned char)ch) ? char(std::tolower((unsigned char)ch)) : ' ';
    auto has = [&](const char* w) { return words.find(std::string(" ") + w) != std::string::npos; };
    const bool named = has("slide") || has("bottleneck") || has("delta") || has("dobro") || has("resonator");
    const bool blues = bluesRead || has("blues") || has("boogie") || named;
    const double kSlide = knob("PJ_GUITAR_SLIDE", -1);
    int slid = 0, blued = 0;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !p.ens || !guitarInstrument(*p.inst) || guitarHarmonics(*p.inst) || std::strcmp(p.inst->name, "jazz-guitar") == 0) continue;
      const GuitarTuning t = tuningOf(id);
      const bool open = std::strncmp(t.name, "open", 4) == 0;
      const bool nylon = std::strstr(p.inst->name, "nylon") != nullptr;
      const bool slide = kSlide > 0 || (kSlide < 0 && !nylon && (named || (blues && open)));
      for (int v = 0; v < p.ens->size(); ++v)
        if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) {
          gp->setBlues(blues);
          gp->setSlide(slide);
          blued += blues;
          slid += slide;
        }
      if (slide) std::fprintf(stderr, "  guitar  %2d: %s played with a bottleneck slide (%s)\n", id / 128 + 1, p.inst->name, named ? "named" : t.name);
    }
    if (blued && !slid) std::fprintf(stderr, "  (blues: the guitars' major chords not pushed round the sharp third)\n");
    // In a blues file, GM 23 (harmonica) plays the 10-hole Richter diatonic blues harp in second position
    // (cross harp, OrchestraReview Keyboards #11; PJ_HARP_BLUES_AUTO=0: chromatic as before).
    if (blues && knob("PJ_HARP_BLUES_AUTO", 1) > 0) {
      const SongClock& sc = SongClock::get();
      int harpShift = 0;
      if (sc.tonic >= 0) {
        const int k = (sc.tonic + 5) % 12;
        harpShift = k > 5 ? k - 12 : k;
      }
      for (auto& [id, p] : parts) {
        if (id / 128 == 9 || !p.ens || !harmonicaInstrument(*p.inst) || bluesHarmonicaInstrument(*p.inst)) continue;
        for (int v = 0; v < p.ens->size(); ++v)
          if (auto* hp = dynamic_cast<HarmonicaPlayer*>(&p.ens->player(v))) hp->setBlues(true, harpShift);
        static const char* kKeyNm[12] = {"C", "Db", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
        std::fprintf(stderr, "  harp    %2d: 10-hole diatonic blues harmonica in %s (2nd position, bullet mic)\n",
                     id / 128 + 1, kKeyNm[(harpShift + 12) % 12]);
      }
    }
  }
  if (plainPicking) {
    bool any = false;
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !p.ens) continue;
      for (int v = 0; v < p.ens->size(); ++v)
        if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) { gp->plainPicking(); any = true; }
    }
    if (any) std::fprintf(stderr, "  (bluegrass: the guitars picked plainly)\n");
  }
  for (auto& [id, plan] : handPlans) {
    Part& p = parts.at(id);
    for (int v = 0; v < p.ens->size(); ++v)
      if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) gp->setHand(plan);
  }
  // The notes a guitar part's wheel bends (moved past a tenth of its throw while the note sounds, or already
  // there at its key): the guitarist, reading ahead, frets them, as an open string cannot be pushed
  // (GuitarPlayer::setBent; PJ_GUITAR_BENTFRET 0: as before, an open string's note left straight).
  if (knob("PJ_GUITAR_BENTFRET", 1) > 0) {
    std::map<int, std::vector<std::pair<double, int>>> bent;  // (by part id: onset, key)
    std::set<int> guitarParts;
    for (auto& [id, p] : parts)
      if (id / 128 != 9 && p.ens && p.ens->size() > 0 && dynamic_cast<GuitarPlayer*>(&p.ens->player(0))) guitarParts.insert(id);
    if (!guitarParts.empty()) {
      int pg[16] = {};
      double wheel[16] = {};
      struct Sounding { double t; int key, id; bool bent; };
      std::vector<Sounding> sounding[16];
      auto close = [&](int ch, size_t i) {
        if (sounding[ch][i].bent) bent[sounding[ch][i].id].push_back({sounding[ch][i].t, sounding[ch][i].key});
        sounding[ch].erase(sounding[ch].begin() + i);
      };
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (ch == 9) continue;
        if (kind == 0xc0) pg[ch] = e.a;
        if (kind == 0xe0) {
          wheel[ch] = ((e.b << 7 | e.a) - 8192) / 8192.0;
          if (std::fabs(wheel[ch]) > 0.1)
            for (Sounding& n : sounding[ch]) n.bent = true;
        }
        if ((kind == 0x90 || kind == 0x80) && !e.skip) {
          for (size_t i = 0; i < sounding[ch].size(); ++i)
            if (sounding[ch][i].key == e.a) { close(ch, i); break; }
          if (kind == 0x90 && e.b > 0 && guitarParts.count(ch * 128 + pg[ch]))
            sounding[ch].push_back({e.t, e.a, ch * 128 + pg[ch], std::fabs(wheel[ch]) > 0.1});
        }
      }
      for (int ch = 0; ch < 16; ++ch)
        while (!sounding[ch].empty()) close(ch, 0);
    }
    for (auto& [id, b] : bent) {
      std::sort(b.begin(), b.end());
      Part& p = parts.at(id);
      for (int v = 0; v < p.ens->size(); ++v)
        if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) gp->setBent(b);
      std::fprintf(stderr, "  (channel %d: %zu notes bent by the wheel: none left on an open string)\n", id / 128 + 1, b.size());
    }
  }
  // The hand on a lead-bass synth's knobs (src/knobride.h).
  for (auto& [id, p] : parts) {
    static const char* const kRidden[] = {"lead-fusion", "lead-fusion-hot", "lead-bass+lead", "lead-bass+lead-nolfo", "synth-bass-1", "synth-bass-2", "synth-bass-1-clean", "synth-bass-2-clean"};
    // (the held synthesizers' filters too, a section's breathing over the bars: the cutoff and the detune, the
    // resonance a third, no drive (a pad's emphasis and grit are not its tension). PJ_KNOBRIDE_PADS (1; 0: none))
    static const char* const kHeldRidden[] = {"synth-strings-1", "synth-strings-2", "synth-brass-1", "synth-brass-2", "lead-saw",
                                              "pad-polysynth", "pad-warm", "pad-new-age"};
    static const bool kPads = knob("PJ_KNOBRIDE_PADS", 1) > 0;
    bool rides = false, held = false;
    for (const char* nm : kRidden) rides = rides || std::strcmp(p.inst->name, nm) == 0;
    for (const char* nm : kHeldRidden) held = held || (kPads && std::strcmp(p.inst->name, nm) == 0);
    rides = rides || held;
    const int ch = id / 128;
    if (!rides || ch == 9 || song.tempo.empty()) continue;
    bool own = false;  // (the file turns them itself)
    for (const Event& e : song.ev) own = own || (e.status == (0xb0 | ch) && (e.a == 71 || e.a == 74));
    if (own) continue;
    auto beatAt = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    auto timeAt = [&](double b) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    const double barBeats = song.barTicks > 0 && song.div > 0 ? std::max(1.0, double(song.barTicks) / song.div) : 4.0;
    std::vector<RideNote> part;
    double end = 0;
    for (const RiffHeard& h : riffHeard) {
      end = std::max(end, h.n.t);
      if (h.ch == ch) part.push_back({h.n.t, beatAt(h.n.t), h.n.key});
    }
    const int bars = int(beatAt(end) / barBeats) + 1;
    std::vector<double> full(size_t(bars), 0.0), barTime;
    for (int b = 0; b <= bars; ++b) barTime.push_back(timeAt(b * barBeats));
    auto bump = [&](double t, double w) {
      const int b = int((beatAt(t) + 0.06) / barBeats);
      if (b >= 0 && b < bars) full[size_t(b)] += w;
    };
    for (const RiffHeard& h : riffHeard) bump(h.n.t, 1.0);
    for (const RiffHit& h : riffHits) bump(h.t, h.snare ? 1.0 : 0.5);
    KnobRide ride = planKnobRide(part, full, barTime, barBeats);
    if (ride.points.empty()) continue;
    if (held)
      for (KnobRide::Point& q : ride.points) q.k.res /= 3, q.k.drive = 1;
    bool probed = false;
    for (int q = 0; q < p.ens->size(); ++q)
      if (auto* lp = dynamic_cast<LeadPlayer*>(&p.ens->player(q))) {
        lp->setRide(ride);
        if (!probed) { ride = lp->ride(); ride.probe.clear(); probed = true; }  // (the others take its levels)
      }
    std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, ride.summary.c_str());
  }
  const bool leadEcho = knob("PJ_LEAD_ECHO", 1) >= 2 ||
                        (knob("PJ_LEAD_ECHO", 1) > 0 && !jazzPiece() && !(dir.acts && dir.style == Direction::kBaroque));
  // A synth lead's vibrato on the chord's root or fifth: sometimes none, sometimes a quarter later
  // (planSettled, src/riffplan.h). PJ_SETTLED (1): for its echo's vibrato; PJ_LEAD_SETTLED (0): for its own too.
  if (!song.tempo.empty())
    for (auto& [id, p] : parts) {
      const bool echo = leadEcho && knob("PJ_LEAD_ECHO_VIB", 15) > 0, own = knob("PJ_LEAD_SETTLED", 0) > 0;
      const int ch = id / 128;
      if (ch == 9 || std::strncmp(p.inst->name, "lead-", 5) != 0 || (!echo && !own)) continue;
      std::vector<RiffBand> line, band;
      for (const RiffHeard& h : riffHeard) (h.ch == ch ? line : band).push_back(h.n);
      std::vector<double> len;
      for (const Song::Tempo& x : song.tempo) len.push_back(x.len);
      std::nth_element(len.begin(), len.begin() + len.size() / 2, len.end());
      const double quarter = len[len.size() / 2];
      std::string say;
      p.settled = planSettled(line, band, quarter, song.tonic, &say);
      if (knob("PJ_SETTLED", 1) <= 0)
        for (SettledNote& n : p.settled) n.vib = 0;
      std::fprintf(stderr, "  %s %2d: %s\n", p.inst->name, ch + 1, say.c_str());
      if (own)
        for (int q = 0; q < p.ens->size(); ++q)
          if (auto* lp = dynamic_cast<LeadPlayer*>(&p.ens->player(q))) lp->setSettled(p.settled, quarter);
    }
  // A lead synth's echo in the song's time, ducked under the playing (src/leadecho.h): a synth lead with a
  // line of its own (from G3 up, few chords). PJ_LEAD_ECHO=0: none; 1: not in jazz nor a Baroque piece; 2: there too. _DB: the first repeat's level, _FB, _DUCK (dB),
  // _BEATS (quarters; 0: by the tempo).
  if (leadEcho && !song.tempo.empty())
    for (auto& [id, p] : parts) {
      const int ch = id / 128, prog = id % 128;
      if (ch == 9 || std::strncmp(p.inst->name, "lead-", 5) != 0) continue;
      std::vector<int> keys;
      double last = -1, chords = 0;
      int pr = 0;
      for (const Event& e : song.ev) {
        if ((e.status & 15) != ch) continue;
        if ((e.status & 0xf0) == 0xc0) pr = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || pr != prog) continue;
        chords += e.t - last < 0.025;
        last = e.t;
        keys.push_back(e.a);
      }
      if (keys.empty()) continue;
      std::nth_element(keys.begin(), keys.begin() + keys.size() / 2, keys.end());
      const int mid = keys[keys.size() / 2];
      if (mid < 55 || chords > 0.25 * keys.size()) {
        std::fprintf(stderr, "  %s %2d: no echo (%s)\n", p.inst->name, ch + 1, mid < 55 ? "a bass line" : "chords");
        continue;
      }
      std::vector<double> len;
      for (const Song::Tempo& x : song.tempo) len.push_back(x.len);
      std::nth_element(len.begin(), len.begin() + len.size() / 2, len.end());
      const double quarter = len[len.size() / 2], asked = knob("PJ_LEAD_ECHO_BEATS", 0);
      LeadEcho::Spec es;
      es.fs = kRate;
      es.sendDb = knob("PJ_LEAD_ECHO_DB", es.sendDb);
      es.feedback = std::clamp(knob("PJ_LEAD_ECHO_FB", es.feedback), 0.0, 0.9);
      es.duckDb = knob("PJ_LEAD_ECHO_DUCK", es.duckDb);
      es.vibCents = std::max(0.0, knob("PJ_LEAD_ECHO_VIB", 15));
      es.vibPerQuarter = std::max(0.05, knob("PJ_LEAD_ECHO_VIBBEATS", 2));
      es.wander = std::max(0.0, knob("PJ_LEAD_ECHO_WANDER", es.wander));
      es.seed = unsigned(ch + 1);
      p.echoBeats = asked > 0 ? asked : echoBeats(quarter);
      es.sides = knob("PJ_LEAD_ECHO_SIDES", 1) > 0;
      p.echo.reset(new LeadEcho(es));
      std::fprintf(stderr, "  %s %2d: an echo of %.3g quarters (%.0f ms), ducked %.0f dB under the playing, vibrato %.0f c at %.3g a quarter (%.1f Hz)\n", p.inst->name, ch + 1, p.echoBeats, 1e3 * p.echoBeats * quarter, es.duckDb, es.vibCents, es.vibPerQuarter, es.vibPerQuarter / quarter);
    }
  // A guitar standing in for another instrument (-reinstrument): keys under its low E as octave and twelfth, over its top fret as
  // harmonics (PJ_BEYOND 0: folded by octaves, as before).
  if (!gReinstrument.empty() && knob("PJ_BEYOND", 1) > 0)
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || !guitarInstrument(*p.inst) || !reinstrumented(id % 128, p.inst) || guitarHarmonics(*p.inst)) continue;
      p.ens->setReach(kGuitarReachLo, kGuitarReachHi);
      for (int v = 0; v < p.ens->size(); ++v) {
        if (auto* jp = dynamic_cast<JazzGuitarPlayer*>(&p.ens->player(v))) { jp->setBeyond(true); jp->setPlaces(guitarPlaces[id]); }
        else if (auto* gp = dynamic_cast<GuitarPlayer*>(&p.ens->player(v))) { gp->setBeyond(true); gp->setPlaces(guitarPlaces[id]); }
      }
      std::fprintf(stderr, "  %s %2d: keys under E2 as octave and twelfth, over the top fret as harmonics\n", p.inst->name, id / 128 + 1);
    }
  // Bars, tines and the like standing in for another instrument: the first octave under their compass by two strokes together.
  if (!gReinstrument.empty() && knob("PJ_BEYOND", 1) > 0) {
    // (The lowest key, 0: the bars' own; the twelfth's velocity for 60 % of the octave's amplitude, -4.4 dB, by each one's curve:
    // what 0.71 of a velocity takes, dB; the steel drums' and the dulcimer's fitted to their 3rd partial against the 2nd.)
    static const struct { const char* name; int lowest; double at71; } kTrick[] = {
        {"vibraphone", 53, 4.0}, {"vibraphone-25r", 53, 4.0}, {"marimba", 0, 3.8}, {"xylophone", 0, 3.5}, {"celesta", 0, 5.2}, {"glockenspiel", 0, 6.0},
        {"music-box", 0, 1.9}, {"kalimba", 48, 5.6}, {"steel-drums", 52, 22.0}, {"dulcimer", 43, 2.05}};
    for (auto& [id, p] : parts)
      for (const auto& k : kTrick) {
        if (id / 128 == 9 || std::strcmp(k.name, p.inst->name) != 0 || !reinstrumented(id % 128, p.inst)) continue;
        int lowest = k.lowest;
        if (auto* bp = p.ens->size() ? dynamic_cast<BarsPlayer*>(&p.ens->player(0)) : nullptr) lowest = bp->lowest();
        if (lowest < 13) continue;
        p.ens->setTrick(lowest, std::pow(0.71, 4.4 / k.at71));
        std::fprintf(stderr, "  %s %2d: keys %d .. %d (under its compass) as octave and twelfth\n", p.inst->name, id / 128 + 1, lowest - 12, lowest - 1);
      }
  }
  // The riff guitarists take their plans (read above).
  for (auto& [id, plan] : riffPlans)
    if (auto* gp = dynamic_cast<GuitarPlayer*>(&parts.at(id).ens->player(0))) {
      gp->setRiff(plan);
      parts.at(id).nearer = plan.nearer;
    }
  // The reverse cymbal's swells timed (Phrasing.md 3.1 item 10; PJ_REVCYM_PLAN, 1): a swell is written to lead into
  // something, and as built it peaked 2.2 s after its key (faster for higher keys, as the fonts' sample) wherever
  // that fell. Each note's target: its own end where that falls on a beat from 0.8 to 5 s after it (as written: -3 s,
  // always taken); else a bar line or the half bar in that span, the one nearest that 2.2 s, drawn to where the band
  // strikes together (an accent: two other parts' onsets within 30 ms, or a crash; -0.5 s); the swell then
  // begins further back in the crash (or waits, beyond its 3 s) so that it peaks and is cut there, the key let go
  // earlier not cutting it. PJ_REVCYM_LOG prints each.
  if (knob("PJ_REVCYM_PLAN", 1) > 0)
    for (auto& [id, p] : parts) {
      if (std::strcmp(p.inst->name, "reverse-cymbal") != 0) continue;
      const int ch = id / 128;
      std::vector<ModalPlayer*> players;
      for (int q = 0; q < p.ens->size(); ++q)
        if (auto* mp = dynamic_cast<ModalPlayer*>(&p.ens->player(q))) players.push_back(mp);
      if (players.empty()) continue;
      auto timeAt = [&](double beat) {
        size_t k = 0;
        while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= beat) ++k;
        return song.tempo.empty() ? beat * 0.5 : song.tempo[k].t + (beat - song.tempo[k].beat) * song.tempo[k].len;
      };
      struct RN { double on, off; long tick, offTick; int key; };
      std::vector<RN> notes;
      std::vector<double> others;  // (the other parts' onsets, s; a crash counted twice)
      std::map<int, size_t> open;
      for (const Event& e : song.ev) {
        if (e.skip) continue;
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0x90 && e.b > 0) {
          if (ech != ch) {
            others.push_back(e.t);
            if (ech == 9 && (e.a == 49 || e.a == 57)) others.push_back(e.t);
            continue;
          }
          open[e.a] = notes.size();
          notes.push_back({e.t, -1, long(e.tick), -1, e.a});
        } else if (ech == ch && (kind == 0x80 || kind == 0x90)) {
          auto it = open.find(e.a);
          if (it == open.end()) continue;
          notes[it->second].off = e.t;
          notes[it->second].offTick = long(e.tick);
          open.erase(it);
        }
      }
      std::sort(others.begin(), others.end());
      auto accent = [&](double t) {
        auto a = std::lower_bound(others.begin(), others.end(), t - 0.03), b = std::upper_bound(others.begin(), others.end(), t + 0.03);
        return b - a >= 2;
      };
      const long bar = song.barTicks > 0 ? song.barTicks : 4L * song.div;
      std::vector<ModalPlayer::RevSwell> plan;
      int toEnd = 0, toAccent = 0;
      static const bool kLog = std::getenv("PJ_REVCYM_LOG") != nullptr;
      for (const RN& x : notes) {
        const double nominal = x.on + 2.2 / std::exp2((x.key - 60) / 24.0);
        double best = 1e9, target = -1;
        bool bestEnd = false, bestAcc = false;
        auto consider = [&](long tick, bool isEnd) {
          const double t = timeAt(double(tick) / song.div);
          if (t < x.on + 0.8 || t > x.on + 5.0) return;
          const bool acc = accent(t);
          const bool atEnd = isEnd || (x.offTick >= 0 && std::labs(x.offTick - tick) <= song.div / 8);
          const double cost = std::fabs(t - nominal) - (atEnd ? 3.0 : 0) - (acc ? 0.5 : 0);
          if (cost < best) best = cost, target = t, bestEnd = atEnd, bestAcc = acc;
        };
        for (long b = (x.tick / (bar / 2) + 1) * (bar / 2); timeAt(double(b) / song.div) <= x.on + 5.0; b += bar / 2) consider(b, false);
        if (x.offTick >= 0 && x.offTick % song.div <= song.div / 16) consider(x.offTick - x.offTick % song.div, true);
        if (target < 0) continue;
        plan.push_back({x.on, target - x.on});
        toEnd += bestEnd;
        toAccent += bestAcc;
        if (kLog)
          std::fprintf(stderr, "  revcym %.3f key %d: the swell %.2f s (was %.2f) to %.3f%s%s\n", x.on, x.key, target - x.on, nominal - x.on, target,
                       bestEnd ? ", the note's end" : "", bestAcc ? ", the band's accent" : "");
      }
      for (ModalPlayer* mp : players) mp->setRevPlan(plan);
      if (!plan.empty())
        std::fprintf(stderr, "    reverse-cymbal %2d: %zu swells timed to their targets (%d at the note's end, %d onto the band's accent)\n", ch + 1,
                     plan.size(), toEnd, toAccent);
    }
  // A vibraphone's motor, set as a vibist sets it (between sections, not ridden), bar by bar by
  // how exposed the part is: among many instruments the openings on the eighth notes (by the
  // song's clock: the vibraphone stands out); alone (a solo piece, or a solo passage in a slow
  // song) or very gentle, a slow shimmer of 0.7 - 1.3 Hz (the gentler, the slower). A change
  // lasts four bars at least. A file riding the mod wheel on the channel keeps the motor.
  for (auto& [id, p] : parts) {
    if (std::strncmp(p.inst->name, "vibraphone", 10) != 0) continue;
    auto* mp = dynamic_cast<ModalPlayer*>(&p.ens->player(0));
    if (!mp) continue;
    const int ch = id / 128;
    auto tempoAt = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return k;
    };
    auto beatAt = [&](double t) {
      if (song.tempo.empty()) return t / 0.5;
      const size_t k = tempoAt(t);
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    auto timeAt = [&](double beat) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= beat) ++k;
      return song.tempo.empty() ? beat * 0.5 : song.tempo[k].t + (beat - song.tempo[k].beat) * song.tempo[k].len;
    };
    struct On { double t; int ch, vel; };
    std::vector<On> mine, others;
    bool wheel = false;
    for (const Event& e : song.ev) {
      const int ech = e.status & 15;
      if (ech == ch && (e.status & 0xf0) == 0xb0 && e.a == 1 && e.b > 0) wheel = true;
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || ech == 9) continue;
      (ech == ch ? mine : others).push_back({e.t, ech, e.b});
    }
    if (wheel || mine.empty()) continue;
    // The part's mood (the tempo, how busy, how loud).
    std::vector<double> q;
    double vel = 0, playing = 0;
    for (size_t i = 0; i < mine.size(); ++i) {
      q.push_back(song.tempo.empty() ? 0.5 : song.tempo[tempoAt(mine[i].t)].len);
      vel += mine[i].vel;
      if (i) playing += std::min(2.0, mine[i].t - mine[i - 1].t);
    }
    std::nth_element(q.begin(), q.begin() + long(q.size() / 2), q.end());
    const double quarter = q[q.size() / 2], bpm = 60 / quarter;
    vel /= double(mine.size());
    const double busy = mine.size() > 1 ? double(mine.size() - 1) / std::max(0.5, playing) : 0;
    const double mood = std::clamp(0.45 * (bpm - 60) / 100 + 0.35 * std::min(1.0, busy / 6) + 0.2 * (vel - 40) / 70, 0.0, 1.0);
    const bool slow = bpm < 100;
    // How many others play around each of its onsets (within two beats), bar by bar (4 quarters).
    std::vector<double> crowdSum, crowdN;
    double crowdAll = 0;
    size_t lo = 0;
    for (const On& n : mine) {
      const double w = 2 * (song.tempo.empty() ? 0.5 : song.tempo[tempoAt(n.t)].len);
      while (lo < others.size() && others[lo].t < n.t - w) ++lo;
      bool seen[16] = {};
      int c = 0;
      for (size_t j = lo; j < others.size() && others[j].t <= n.t + w; ++j)
        if (!seen[others[j].ch]) seen[others[j].ch] = true, ++c;
      const int bar = int(beatAt(n.t) / 4);
      if (bar >= int(crowdSum.size())) crowdSum.resize(bar + 1, 0), crowdN.resize(bar + 1, 0);
      crowdSum[bar] += c;
      crowdN[bar] += 1;
      crowdAll += c;
    }
    crowdAll /= double(mine.size());
    // The harmony and the rhythm, bar by bar: how many pitch classes sound together at each onset
    // (all parts but the drums: a triad 3, sevenths 4, the extended chords 5 and more), and the
    // drums' hits a beat.
    const size_t nBars = crowdSum.size();
    std::vector<double> pcSum(nBars, 0), pcN(nBars, 0), drumHits(nBars, 0);
    {
      int held[16][128] = {};
      int pcOn[12] = {};
      // (counted once a moment's notes are all down: a struck chord at its full size)
      double pendT = -1;
      int pendBar = -1;
      auto settle = [&]() {
        if (pendBar < 0) return;
        int n = 0;
        for (int k = 0; k < 12; ++k) n += pcOn[k] > 0;
        pcSum[pendBar] += n;
        pcN[pendBar] += 1;
        pendBar = -1;
      };
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        const bool noteOn = kind == 0x90 && e.b > 0, noteOff = kind == 0x80 || (kind == 0x90 && e.b == 0);
        if (!noteOn && !noteOff) continue;
        if (e.t > pendT + 0.03) settle();  // (within 30 ms: one chord, rolled or not)
        const int bar = int(beatAt(e.t) / 4);
        if (ech == 9) {
          if (noteOn && bar < int(nBars)) drumHits[bar] += 1;
          continue;
        }
        if (noteOff) {
          if (held[ech][e.a] > 0) --held[ech][e.a], --pcOn[e.a % 12];
          continue;
        }
        ++held[ech][e.a];
        ++pcOn[e.a % 12];
        if (bar < int(nBars) && pendBar < 0) pendT = e.t, pendBar = bar;
      }
      settle();
    }
    // Each bar's choice (a bar without the vibraphone keeps the last), then runs under four bars
    // merged into the one before. A shimmer: a solo piece, a solo passage in a slow song, a very
    // gentle part, or rich harmony with little rhythm under it; else the eighth notes.
    const bool soloPiece = crowdAll < 0.5;
    std::vector<int> shimmer(nBars, -1);
    int nRich = 0, nDriven = 0;
    for (size_t b = 0; b < nBars; ++b) {
      if (crowdN[b] == 0) continue;
      const double crowd = crowdSum[b] / crowdN[b];
      const bool rich = pcN[b] > 0 && pcSum[b] / pcN[b] >= 4.5, driven = drumHits[b] / 4 >= 1.0;
      nRich += rich;
      nDriven += driven;
      shimmer[b] = mood < 0.2 || soloPiece || (slow && crowd < 0.75) || (rich && !driven);
    }
    int last = -1;
    for (int& v : shimmer) last = v = v >= 0 ? v : last;
    for (int& v : shimmer) if (v < 0) v = shimmer.empty() ? 0 : shimmer.back();
    for (size_t b = 0; b < shimmer.size();) {
      size_t e = b;
      while (e < shimmer.size() && shimmer[e] == shimmer[b]) ++e;
      if (e - b < 4 && b > 0) std::fill(shimmer.begin() + long(b), shimmer.begin() + long(e), shimmer[b - 1]);
      b = e;
    }
    // The rates: the shimmer by the mood; the eighth notes by the tempo there (quarters past 5 Hz;
    // triplets or sixteenths under 0.7 Hz).
    const double shimmerHz = 0.7 + 0.6 * std::min(1.0, mood / 0.5);
    auto lockHz = [](double qlen, const char** name) {
      static const struct { double perQuarter; const char* name; } kValues[] = {
          {2, "the eighth notes"}, {1, "the quarter notes"}, {3, "the eighth triplets"}, {4, "the sixteenth notes"}};
      for (const auto& v : kValues)
        if (v.perQuarter / qlen >= 0.7 && v.perQuarter / qlen <= 5) {
          *name = v.name;
          return v.perQuarter / qlen;
        }
      *name = "near the eighth notes";
      return std::clamp(2 / qlen, 0.7, 5.0);
    };
    std::vector<ModalPlayer::MotorStep> plan;
    std::string said;
    int nShimmer = 0, nLock = 0;
    for (size_t b = 0; b < shimmer.size(); ++b) {
      const double t = b == 0 ? 0.0 : timeAt(4.0 * b);
      const char* name = "a slow shimmer";
      const double hz = shimmer[b] ? shimmerHz : lockHz(song.tempo.empty() ? 0.5 : song.tempo[tempoAt(t)].len, &name);
      (shimmer[b] ? nShimmer : nLock)++;
      if (!plan.empty() && std::fabs(plan.back().hz - hz) < 1e-6) continue;
      plan.push_back({t, hz, !shimmer[b]});
      if (said.size() < 300) {
        char buf[96];
        std::snprintf(buf, sizeof buf, "%s%s %.2f Hz from bar %zu", said.empty() ? "" : "; ", shimmer[b] ? "shimmer" : name, hz, b + 1);
        said += buf;
      }
    }
    mp->setMotorPlan(plan);
    int withVib = 0;
    for (double n : crowdN) withVib += n > 0;
    std::fprintf(stderr, "    %s: the motor %s (%.0f bpm, %s, %.1f others around it%s; of its %d bars %d rich in harmony, %d driven by drums)\n",
                 p.inst->name, said.c_str(), bpm, mood < 0.4 ? "gentle" : mood < 0.7 ? "moderate" : "lively", crowdAll,
                 soloPiece ? ": a solo" : "", withVib, nRich, nDriven);
    (void)nShimmer, (void)nLock;
  }
  // An organ played by a plan: its notes by track, planned (src/organplan.h).
  for (auto& [id, p] : parts) {
    if (std::strcmp(p.inst->name, "organ-plan") != 0) continue;
    // (its lines: each channel's tracks on the organ, channel * 1000 + track)
    std::vector<OrganNote> notes;
    std::map<int, std::pair<int, uint64_t>> on;  // channel * 128 + key -> (line, tick)
    int progs[16] = {};
    // (each channel's expression, CC 11: the values it takes, how often it changes)
    int exprLo[16], exprHi[16], exprMoves[16] = {}, exprLast[16];
    bool organCh[16] = {};
    std::fill(std::begin(exprLo), std::end(exprLo), 128);
    std::fill(std::begin(exprHi), std::end(exprHi), -1);
    std::fill(std::begin(exprLast), std::end(exprLast), -1);
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) progs[ech] = e.a;
      if (ech == 9) continue;
      if (kind == 0xb0 && e.a == 11) {
        exprLo[ech] = std::min(exprLo[ech], int(e.b));
        exprHi[ech] = std::max(exprHi[ech], int(e.b));
        exprMoves[ech] += exprLast[ech] >= 0 && e.b != exprLast[ech];
        exprLast[ech] = e.b;
      }
      const Instrument* in = forProgram(progs[ech]);
      if (!in || std::strcmp(in->name, "organ-plan") != 0) continue;
      organCh[ech] = true;
      if (kind == 0x90 && e.b > 0) {
        on[ech * 128 + e.a] = {ech * 1000 + e.track, e.tick};
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(ech * 128 + e.a);
        if (it == on.end()) continue;
        notes.push_back({it->second.first, long(it->second.second), long(e.tick), e.a});
        on.erase(it);
      }
    }
    // A file that plays its organ's swell (research/church_organ.md §6.2: "CC11 ... open and close the swell
    // box"): its expression moving (changed twice or more, over 16 steps or more) on an organ channel; the
    // swell box then follows it, and the plan's openings give way. (A value set once is a mixer's level;
    // PJ_ORGAN_FILESWELL 0: the plan's swell always, a file's expression swallowed, as before 2026-12-04.)
    static const bool kFileSwell = knob("PJ_ORGAN_FILESWELL", 1) != 0;
    for (int c = 0; c < 16; ++c)
      if (kFileSwell && organCh[c] && exprMoves[c] >= 2 && exprHi[c] - exprLo[c] >= 16) p.organExpr.insert(c);
    std::vector<long> starts;
    std::vector<std::pair<long, double>> bpm;
    for (size_t i = 0; i < song.tempo.size(); ++i) {
      const long tk = long(std::lround(song.tempo[i].beat * song.div));
      if (i > 0) starts.push_back(tk);
      bpm.push_back({tk, 60 / song.tempo[i].len});
    }
    OrganCompany company = organCompany(song);
    company.stage = room ? room->name : "dry";
    // (its bar: the meter that holds the most of the piece, not the first one's alone: BWV 582's file opens with a
    // 1/4 upbeat bar, and the plan's 8-bar phrases were 8 quarters; an opening bar shorter than the next meter's,
    // written as its own, is the upbeat, its ticks passed on)
    long planBar = song.barTicks ? song.barTicks : 4L * song.div, upbeat = 0;
    {
      std::vector<std::pair<uint64_t, long>> mt = song.meters;
      std::sort(mt.begin(), mt.end());
      uint64_t endTick = 0;
      for (const Event& e : song.ev) endTick = std::max(endTick, e.tick);
      std::map<long, uint64_t> held;  // (a bar's ticks -> the ticks it holds)
      for (size_t i = 0; i < mt.size(); ++i) {
        const uint64_t to = i + 1 < mt.size() ? mt[i + 1].first : endTick;
        if (to > mt[i].first) held[mt[i].second] += to - mt[i].first;
      }
      uint64_t most = 0;
      for (auto& [len, n] : held)
        if (n > most) most = n, planBar = len;
      if (mt.size() > 1 && mt[0].first == 0 && mt[1].first == uint64_t(mt[0].second) && mt[1].second > mt[0].second) upbeat = mt[0].second;
    }
    p.plan.reset(new OrganPlan(planOrgan(notes, song.div, planBar, starts, bpm, &company, upbeat)));
    // The tremulants' speed by the beat (PJ_TREM_SYNC; 0: their own rate always). An organist with a
    // tremulant's speed knob sets it once for the piece: to the subdivision of the beat (eighths, triplet
    // eighths, sixteenths, sextuplets) nearest the motor's own rate, if one lies within PJ_TREM_SYNCTOL
    // (10 %) of it, else the motor's own. The rate only: the motor's phase stays free (its vent fills and
    // empties by the wind, a sagging chord slowing it), so it drifts against the beat as a real one does.
    // Set again only at a real change of tempo: the tempo smoothed over 8 s, a new rate taken when it
    // holds for PJ_TREM_SYNCHOLD (8 s) and differs by over 2 % (a ritardando or rubato leaves it).
    // PJ_TREM_SYNCLOAD (1.017): the motor's rate asked for over the rate wanted (under a hymn's
    // chords it ran 1.6-1.8 % slower than asked: 5.90 Hz for 6.00, 5.25 for 5.33, 4.92 for 5.00). A
    // change needs its 8 s before the piece ends: the closing ritardando keeps the rate it has.
    static const bool kTremSync = knob("PJ_TREM_SYNC", 1) > 0;
    bool tremDrawn = std::getenv("PJ_ORGAN_TREM") != nullptr;  // (only where a tremulant is drawn: by the plan or PJ_ORGAN_TREM)
    for (const OrganPlanChange& c : p.plan->changes) tremDrawn |= c.registration.find("trem") != std::string::npos;
    if (kTremSync && tremDrawn && !notes.empty() && !song.tempo.empty()) {
      static const double kNat = knob("PJ_TREM_RATE", 5.5), kTol = knob("PJ_TREM_SYNCTOL", 0.10),
                          kLoad = knob("PJ_TREM_SYNCLOAD", 1.017), kHold = knob("PJ_TREM_SYNCHOLD", 8.0);
      const auto& tm = song.tempo;
      auto kAtSec = [&](double t) {
        size_t k = std::upper_bound(tm.begin(), tm.end(), t, [](double x, const auto& q) { return x < q.t; }) - tm.begin();
        return k > 0 ? k - 1 : 0;
      };
      auto secAtBeat = [&](double b) {
        size_t k = std::upper_bound(tm.begin(), tm.end(), b, [](double x, const auto& q) { return x < q.beat; }) - tm.begin();
        k = k > 0 ? k - 1 : 0;
        return tm[k].t + (b - tm[k].beat) * tm[k].len;
      };
      auto tickAtSec = [&](double t) {
        const auto& q = tm[kAtSec(t)];
        return long(std::lround((q.beat + (t - q.t) / q.len) * song.div));
      };
      double T = 0;
      for (const auto& n : notes) T = std::max(T, secAtBeat(double(n.off) / song.div));
      // (the tempo at t: the time-weighted median over t +- 4 s, in 0.1 s samples)
      auto bpmNear = [&](double t) {
        double v[81];
        int m = 0;
        for (double u = std::max(0.0, t - 4); u <= std::min(T, t + 4) + 1e-9 && m < 81; u += 0.1) v[m++] = 60 / tm[kAtSec(u)].len;
        std::nth_element(v, v + m / 2, v + m);
        return v[m / 2];
      };
      static const int kSubs[] = {2, 3, 4, 6};
      // (the rate wanted at a tempo by a motor of its own rate nat, and its subdivision; 0: its own)
      auto choose = [&](double b, double nat, int* sub) {
        double best = 0, err = 1e9;
        for (int n : kSubs) {
          const double hz = b / 60 * n, e = std::fabs(std::log(hz / nat));
          if (e < err) err = e, best = hz, *sub = n;
        }
        if (err > std::log(1 + kTol)) { *sub = 0; return 0.0; }
        return best;
      };
      auto same = [](double a, double b) { return a == b || (a > 0 && b > 0 && std::fabs(a / b - 1) <= 0.02); };
      const double natSw = kNat, natPos = kNat * 1.05;
      auto at = [&](double t, int* subSw, double* b) {
        *b = bpmNear(t);
        int sp;
        const double sw = choose(*b, natSw, subSw), pos = choose(*b, natPos, &sp);
        return std::pair<double, double>(sw, pos);
      };
      auto say = [&](double t, std::pair<double, double> r, int sub, double b) {
        static const char* kName[7] = {"", "", "eighths", "triplet eighths", "sixteenths", "", "sextuplets"};
        char from[32] = "";
        if (t > 0) std::snprintf(from, sizeof from, " from %.1f s", t);
        if (r.first > 0)
          std::fprintf(stderr, "    the tremulants%s by the beat: %.2f Hz, %s at %.0f bpm (the Positiv's %.2f Hz)\n",
                       from, r.first, kName[sub], b, r.second > 0 ? r.second : natPos);
        else
          std::fprintf(stderr, "    the tremulants%s at their own rate (%.0f bpm: no subdivision within %.0f %% of %.2f Hz)\n",
                       from, b, kTol * 100, natSw);
      };
      int sub = 0;
      double b;
      auto cur = at(0, &sub, &b);
      p.trem.push_back({0, cur.first * kLoad, cur.second * kLoad});
      say(0, cur, sub, b);
      int said = 0;
      for (double t = 0.25; t + kHold <= T; t += 0.25) {
        auto c = at(t, &sub, &b);
        if (same(c.first, cur.first) && same(c.second, cur.second)) continue;
        bool holds = true;
        for (double u = t; u <= t + kHold && holds; u += 0.25) {
          int s2;
          double b2;
          auto d = at(u, &s2, &b2);
          holds = same(d.first, c.first) && same(d.second, c.second);
        }
        if (!holds) continue;
        cur = c;
        p.trem.push_back({tickAtSec(t), c.first * kLoad, c.second * kLoad});
        if (++said <= 6) say(t, c, sub, b);
      }
    }
    {
      int stops, ranks, pipes;
      organSize(stops, ranks, pipes);
      std::fprintf(stderr, "  the organ (%s, a' = %.1f Hz; tuning: %s): %d stops, %d ranks, %d pipes\n",
                   organDispositionName(), concertPitch(), organTuningName(), stops, ranks, pipes);
    }
    std::string sum = p.plan->summary;
    for (size_t at = 0; (at = sum.find('\n', at)) != std::string::npos && at + 1 < sum.size(); at += 5) sum.insert(at + 1, "    ");
    std::fprintf(stderr, "    %s", sum.c_str());
    for (int c : p.organExpr) std::fprintf(stderr, "    the swell box follows the file's expression (CC 11, channel %d)\n", c + 1);
    bool pedal = false;
    for (const OrganPlanChange& c : p.plan->changes)
      for (auto& [t, d] : c.manuals) pedal |= d == 3;
    if (auto* op = dynamic_cast<OrganPlayer*>(&p.ens->player(0))) op->setAutoPedal(!pedal);
    // The articulation: the organ has no touch dynamics, so the notes'
    // lengths are its expression. In the Baroque styles (toucher ordinaire)
    // every note a little detached (a manual's ~12 %, 25 .. 90 ms; the pedal's
    // a quarter, 60 .. 180 ms: its low notes clearing in the church), more
    // before a strong beat (the silence before it: an agogic accent); in the
    // romantic ones (legato absolu) held. A note struck again at once (the
    // same key: its pipe would only sound on) halved in the Baroque, a short
    // break in the romantic, so that the repeat is heard.
    // Trills played alive: a line alternating two keys a step apart (8 notes
    // or more, each under 180 ms) in a perfectly even rhythm (its onsets within
    // 3 ms of even: a quantized file) has its time warped within its span:
    // relaxed at its start (the repercussions ~25 % slower), quickening to its
    // end (~25 % faster), its start and its end kept (PJ_ORGAN_TRILL, 0.25).
    {
      static const double kTrill = std::getenv("PJ_ORGAN_TRILL") ? std::atof(std::getenv("PJ_ORGAN_TRILL")) : 0.25;
      int progs3[16] = {};
      std::map<int, std::vector<std::pair<size_t, size_t>>> lineNotes;  // line -> (note-on, note-off) indices
      std::map<int, size_t> open3;
      for (size_t i = 0; i < song.ev.size(); ++i) {
        const Event& e = song.ev[i];
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) progs3[ech] = e.a;
        const Instrument* in = ech == 9 ? nullptr : forProgram(progs3[ech]);
        if (!in || std::strcmp(in->name, "organ-plan") != 0) continue;
        const int k = (ech * 1000 + e.track) * 128 + e.a;
        if (kind == 0x90 && e.b > 0) {
          open3[k] = i;
        } else if (kind == 0x80 || kind == 0x90) {
          auto it = open3.find(k);
          if (it == open3.end()) continue;
          lineNotes[ech * 1000 + e.track].push_back({it->second, i});
          open3.erase(it);
        }
      }
      int trills = 0, trillsFound = 0;
      for (auto& [line, ns] : lineNotes) {
        std::sort(ns.begin(), ns.end(), [&](auto& x, auto& y) { return song.ev[x.first].t < song.ev[y.first].t; });
        size_t a = 0;
        while (a + 8 <= ns.size()) {
          auto key = [&](size_t q) { return int(song.ev[ns[q].first].a); };
          auto at = [&](size_t q) { return song.ev[ns[q].first].t; };
          const int k0 = key(a), k1 = a + 1 < ns.size() ? key(a + 1) : -1;
          const double ioi = a + 1 < ns.size() ? at(a + 1) - at(a) : 1;
          // (a trill: the two keys alternating, each step under 180 ms and
          // within 30 % of the first; even within 3 ms throughout: quantized)
          size_t b = a + 1;
          bool even = true;
          if (std::abs(k1 - k0) >= 1 && std::abs(k1 - k0) <= 2 && ioi > 0.02 && ioi < 0.18)
            while (b < ns.size() && key(b) == ((b - a) % 2 ? k1 : k0) && std::fabs(at(b) - at(b - 1) - ioi) < 0.3 * ioi) {
              even = even && std::fabs(at(b) - at(b - 1) - ioi) < 0.003;
              ++b;
            }
          if (b - a >= 8) {
            for (size_t q = a; q < b; ++q) song.ev[ns[q].first].trill = true;
            ++trillsFound;
          }
          if (kTrill > 0 && b - a >= 8 && even) {
            const double t0 = at(a), t1 = song.ev[ns[b - 1].second].t, D = t1 - t0;
            auto warp = [&](double t) {
              const double u = std::clamp((t - t0) / D, 0.0, 1.0);
              return t0 + D * ((1 + kTrill) * u - kTrill * u * u);  // (its rate from 1 - kTrill .. 1 + kTrill)
            };
            for (size_t q = a; q < b; ++q) {
              song.ev[ns[q].first].t = warp(song.ev[ns[q].first].t);
              song.ev[ns[q].second].t = warp(song.ev[ns[q].second].t);
            }
            ++trills;
            a = b;
          } else if (b - a >= 8) {
            a = b;
          } else {
            ++a;
          }
        }
      }
      if (trills) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
      if (trillsFound)
        std::fprintf(stderr, "    (%d trills, legato; %d of them quantized, played alive: relaxed at their start, quickening)\n",
                     trillsFound, trills);
    }
    std::set<int> pedalLines;
    for (const OrganPlanChange& c : p.plan->changes)
      for (auto& [t, d] : c.manuals)
        if (d == 3) pedalLines.insert(t);
    {
      const long bar = song.barTicks ? song.barTicks : 4L * song.div;
      std::map<int, size_t> onAt;  // channel * 128 + key -> the note-on's index
      std::map<int, std::vector<double>> starts;  // channel * 128 + key -> its note-ons' times
      std::map<int, std::vector<double>> lineStarts;  // line -> its note-ons' times (a phrase's end: a rest after it)
      std::map<int, std::vector<long>> lineTicks;     // ... and their ticks
      std::set<int> hwLines;  // (the lines on the Hauptwerk: the melody's)
      for (const OrganPlanChange& c : p.plan->changes)
        for (auto& [t, d] : c.manuals)
          if (d == 0) hwLines.insert(t);
      int progs2[16] = {};
      auto onOrgan = [&](int ech) {
        if (ech == 9) return false;
        const Instrument* in = forProgram(progs2[ech]);
        return in && std::strcmp(in->name, "organ-plan") == 0;
      };
      // (a deep note sounding alone, G2 or under, as written, right after the other parts: the end of an
      // intro, of a verse, of the piece, the Toccata's low D under its opening run; the organist holds it a
      // little longer and lets the church ring before going on (the owner, 2026-12-17: "it is customary to
      // elongate it a bit and make a short pause before continuing"). Its lone stretch: from the other
      // parts' last release (another track or channel sounding up to 1.5 s before it: the Toccata's run ends 0.75 s
      // before its low D) to the next entry or
      // its own end, 0.8 s or more (not a pedal solo's own notes, the Passacaglia's theme). That stretch
      // longer by PJ_ORGAN_LONE_HOLD (0.15) of it, 0.15 .. 0.6 s, and the next entry PJ_ORGAN_LONE_PAUSE
      // (0.3) s later still: ended there, the note's release held and a silence; going on under the next
      // entry, the note sounding on alone. 0, 0: as before.)
      {
        static const double kHold = knob("PJ_ORGAN_LONE_HOLD", 0.15), kPause = knob("PJ_ORGAN_LONE_PAUSE", 0.3);
        struct N { double on, off; int key, ch, track, rawCh; size_t offIdx; };
        std::vector<N> ns;
        std::map<int, size_t> open;
        int pg[16] = {};
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          const int ech = e.status & 15, kind = e.status & 0xf0;
          if (kind == 0xc0) pg[ech] = e.a;
          if (ech == 9) continue;
          if (kind == 0x90 && e.b > 0) {
            open[ech * 128 + e.a] = ns.size();
            const Instrument* in = forProgram(pg[ech]);
            ns.push_back({e.t, -1, e.a, (in && std::strcmp(in->name, "organ-plan") == 0) ? ech : -1, e.track, ech, 0});
          } else if (kind == 0x80 || kind == 0x90) {
            auto it = open.find(ech * 128 + e.a);
            if (it == open.end()) continue;
            ns[it->second].off = e.t, ns[it->second].offIdx = i;
            open.erase(it);
          }
        }
        struct Lone { double from, to; size_t k; };
        std::vector<Lone> lone;
        if (kHold > 0 || kPause > 0)
          for (size_t k = 0; k < ns.size(); ++k) {
            const N& n = ns[k];
            if (n.ch < 0 || n.off < 0 || n.key > 43 || n.off - n.on < 0.8) continue;
            double from = n.on, to = n.off;
            bool other = false;
            for (size_t q = 0; q < ns.size(); ++q) {
              const N& o = ns[q];
              if (q == k || o.off < 0 || o.on >= n.off - 0.05 || o.off <= n.on - 1.5) continue;
              if (o.on <= n.on + 0.05) {  // (sounding as it began, or just before: its release)
                from = std::max(from, std::min(o.off, n.off));
                other |= o.track != n.track || o.rawCh != n.rawCh;
              } else {
                to = std::min(to, o.on);  // (the next entry)
              }
            }
            if (std::getenv("PJ_ORGAN_LONE_TRACE"))
              std::fprintf(stderr, "    (deep note %d at %.2f-%.2f s: alone %.2f-%.2f, after another part %d)\n", n.key, n.on, n.off, from, to, int(other));
            if (other && to - from >= 0.8) lone.push_back({from, to, k});
          }
        for (size_t r = lone.size(); r-- > 0;) {  // (the last first: each one's later time moves the ones after it)
          const Lone& L = lone[r];
          const N& n = ns[L.k];
          const double hold = std::clamp(kHold * (L.to - L.from), 0.15, 0.6) * (kHold > 0), after = hold + kPause;
          const bool ends = L.to >= n.off - 1e-6;
          for (size_t i = 0; i < song.ev.size(); ++i)
            if (ends && i == n.offIdx) song.ev[i].t += hold;
            else if (song.ev[i].t >= L.to - 1e-6) song.ev[i].t += after;
        }
        if (!lone.empty()) {
          std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
          std::fprintf(stderr, "    (%zu deep notes sounding alone after the other parts, held on and a pause after them, the church ringing)\n", lone.size());
        }
      }
      std::vector<double> allStarts;  // (every organ note-on's time: the harmony moving over a pedal point)
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) progs2[ech] = e.a;
        if (kind == 0x90 && e.b > 0 && onOrgan(ech)) {
          allStarts.push_back(e.t);
          starts[ech * 128 + e.a].push_back(e.t);
          lineStarts[ech * 1000 + e.track].push_back(e.t);
          lineTicks[ech * 1000 + e.track].push_back(e.tick);
        }
      }
      std::fill(progs2, progs2 + 16, 0);
      std::sort(allStarts.begin(), allStarts.end());
      std::vector<std::pair<uint64_t, long>> meterList = song.meters;  // (a bar's ticks where the note is: the
      std::sort(meterList.begin(), meterList.end());                   // Passacaglia's file opens with a 1/4 bar)
      auto barAt = [&](uint64_t tick) {
        long b = bar;
        for (const auto& [t, len] : meterList)
          if (t <= tick) b = len;
          else break;
        return b;
      };
      int shortened = 0, repeats = 0, softened = 0, phraseEnds = 0, led = 0, breaths = 0, pedalPoints = 0, pedalHeld = 0;
      std::map<int, double> lastOff;  // (channel * 128 + key: its last note's release, articulated)
      int held = 0;                   // (organ notes held now, as written)
      double lastAnyOff = -1;         // (the last release, as written)
      std::set<size_t> fromSilence;   // (note-ons into a silent church: half the bass's lead)
      const bool baroque = p.plan->pedalDetached;
      for (size_t i = 0; i < song.ev.size(); ++i) {
        Event& e = song.ev[i];
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) progs2[ech] = e.a;
        if (!onOrgan(ech)) continue;
        if (kind == 0x90 && e.b > 0) {
          onAt[ech * 128 + e.a] = i;
          // (from silence: nothing held, nothing released within 1.5 s)
          if (held == 0 && (lastAnyOff < 0 || e.t - lastAnyOff > 1.5)) fromSilence.insert(i);
          ++held;
        } else if (kind == 0x80 || kind == 0x90) {
          auto it = onAt.find(ech * 128 + e.a);
          if (it == onAt.end()) continue;
          held = std::max(0, held - 1);
          lastAnyOff = std::max(lastAnyOff, e.t);
          const double on = song.ev[it->second].t, dur = e.t - on;
          const bool pedalNote = pedalLines.count(ech * 1000 + e.track) > 0;
          if (song.ev[it->second].trill) {  // (a trill's notes legato: unshortened)
            lastOff[ech * 128 + e.a] = e.t;
            onAt.erase(it);
            continue;
          }
          // (a long high note played with a softer finger: from G4 to C6, held
          // from 0.5 s to 2 s; its pallet slower, its attack gentler)
          // (the bass played ahead: its big pipes speak slowly, ~75 ms at middle
          // C, ~ (262 / f)^0.6 longer below, to ~200 ms at 16' C; an organist
          // anticipates part of it, the pedal half the difference, a manual's
          // bass less, at most 60 ms: PJ_PLAY_BASS_LEAD scales it)
          double speech = 0, ledBy = 0;  // (its pipes' speech, s; how far it was played ahead)
          {
            static const double kLead = std::getenv("PJ_PLAY_BASS_LEAD") ? std::atof(std::getenv("PJ_PLAY_BASS_LEAD")) : 1.0;
            const double f = 440 * std::exp2((e.a - 69) / 12.0) * (pedalNote ? 0.5 : 1.0);  // (its sounding pitch: the pedal's 16')
            speech = 0.075 * fastPow(262 / f, 0.6);
            // (into silence half of it: no pulse to keep ahead of, nothing to sound with)
            const double lead = std::min(0.06, kLead * (pedalNote ? 0.5 : 0.3) * std::max(0.0, speech - 0.075)) *
                                (fromSilence.count(it->second) ? 0.5 : 1.0);
            // (never ahead of the same key's last release: its late note-off
            // would end this note)
            const auto lo = lastOff.find(ech * 128 + e.a);
            const double room = lo == lastOff.end() ? lead : std::max(0.0, on - lo->second - 0.005);
            if (std::min(lead, room) > 0.002) {
              song.ev[it->second].t = std::max(0.0, on - std::min(lead, room));
              ledBy = on - song.ev[it->second].t;
              ++led;
            }
          }
          // (a phrase's end: a rest of 250 ms or more after it in its line. Not the line's last
          // note, the piece's end, nor one before a new part (a section of the plan begins between
          // it and its line's next note): those are held to their length)
          bool phraseEnd = false, lineEnd = false, restAfter = false;
          {
            const int ln = ech * 1000 + e.track;
            const auto& ls = lineStarts[ln];
            const auto nl = std::upper_bound(ls.begin(), ls.end(), on + 1e-6);
            lineEnd = nl == ls.end();
            restAfter = !lineEnd && *nl - e.t >= 0.25;
            if (restAfter) {
              const long onTick = song.ev[it->second].tick, nextTick = lineTicks[ln][nl - ls.begin()];
              const auto& ps = p.plan->partStarts;
              const auto pb = std::upper_bound(ps.begin(), ps.end(), onTick);
              phraseEnd = pb == ps.end() || *pb > nextTick;
            }
          }
          if (!pedalNote) {
            float touch = float(std::clamp((e.a - 67) / 17.0, 0.0, 1.0) * std::clamp((dur - 0.5) / 1.5, 0.0, 1.0));
            // (a phrase's last note, a rest of 250 ms or more after it in its
            // line, or the line's last: softer too, the melody's on the
            // Hauptwerk the most)
            if (lineEnd || restAfter) {
              touch = std::max(touch, hwLines.count(ech * 1000 + e.track) ? 0.6f : 0.35f);
              ++phraseEnds;
            }
            song.ev[it->second].touch = touch;
            softened += touch > 0.2;
          }
          // (the next strong beat: a bar's start, or its middle in an even metre)
          // (counted in the meter in force there, from the bar where it began: a file opening with a 1/4
          // bar, the Passacaglia's, made every beat strong)
          bool strong;
          {
            uint64_t t0 = 0;
            long b = bar;
            for (const auto& [t, len] : meterList)
              if (t <= e.tick) t0 = t, b = len;
              else break;
            const uint64_t at = e.tick - t0;
            strong = at % b == 0 || (b % (2 * song.div) == 0 && at % (b / 2) == 0);
          }
          double gap = !baroque ? (pedalNote ? 0.03 : 0.0)
                       : (pedalNote ? std::clamp(0.25 * dur, 0.06, 0.18) : std::clamp(0.12 * dur, 0.025, 0.09)) * (strong ? 1.6 : 1.0);
          // (the same key again at once: its pipe would only sound on)
          const auto& st = starts[ech * 128 + e.a];
          const auto nx = std::upper_bound(st.begin(), st.end(), on + 1e-6);
          if (nx != st.end() && *nx - e.t < 0.03) {
            gap = std::max(gap, baroque ? 0.5 * dur : std::min(0.5 * dur, 0.06));
            ++repeats;
          }
          // (a phrase's end lifted early, the organist's breath before the next phrase: 80 .. 250 ms
          // (the romantic's legato a little less), so the church hears the line close, and a
          // phrase's last note never loses over 17 % of its length; PJ_ORGAN_BREATH scales it)
          if (phraseEnd) {
            static const double kBreath = std::getenv("PJ_ORGAN_BREATH") ? std::atof(std::getenv("PJ_ORGAN_BREATH")) : 1.0;
            const double b = kBreath * std::clamp(0.2 * dur, 0.08, 0.25) * (baroque ? 1.0 : 0.7);
            if (b > gap) {
              gap = b;
              ++breaths;
            }
          }
          gap = std::min(gap, (phraseEnd || lineEnd || restAfter ? 0.17 : 0.6) * dur);
          // (a pedal point, an Orgelpunkt: a deep note (G2 or under, or the pedal's) held two bars or more, or
          // 3 s, while the harmony moves over it, other notes struck at 3 or more moments in it (not a
          // Passacaglia theme's bar-long notes, nor a bass walking down in whole bars: those keep their detached
          // articulation); held to its written end,
          // not detached nor lifted for a breath (the owner, 2026-12-17: "if the low pedal sound is
          // 'orgelpunkt' then it shouldn't be stopped before its time"). Only a repeat of its key at once
          // keeps the release its pipe needs to speak again. PJ_ORGAN_PEDAL_POINT 0: as before.)
          {
            static const bool kPoint = knob("PJ_ORGAN_PEDAL_POINT", 1) > 0;
            if (kPoint && gap > 0 && (pedalNote || e.a <= 43) &&
                (e.tick - song.ev[it->second].tick >= 2 * barAt(song.ev[it->second].tick) || dur >= 3.0)) {
              int moments = 0;
              double last = -1;
              for (auto q = std::upper_bound(allStarts.begin(), allStarts.end(), on + 0.05);
                   q != allStarts.end() && *q < e.t - 0.05; ++q)
                if (*q - last > 0.05) ++moments, last = *q;
              if (moments >= 3) {
                if (std::getenv("PJ_ORGAN_POINT_TRACE"))
                  std::fprintf(stderr, "    (pedal point %d at %.2f-%.2f s, %d moments over it: %.2f s not cut)\n", e.a, on, e.t, moments, gap);
                gap = (nx != st.end() && *nx - e.t < 0.03) ? std::min(gap, 0.03) : 0.0;
                ++pedalPoints;
              }
            }
          }
          // (a pedal note sounds at least its big pipes' speech and 0.1 s more, or, written shorter,
          // all but 25 ms: a 16' Principal's fundamental takes ~0.2 s to reach -6 dB, so a fast line
          // detached by a quarter would speak or not by a few ms, its notes struck cold nearly
          // without their fundamental, those struck again while their pipe still rang with it: the
          // organist detaches the pedal less in quick passages. Not for a repeated note.)
          if (pedalNote && baroque && !(nx != st.end() && *nx - e.t < 0.03)) {
            const double need = std::min(dur + ledBy - 0.025, speech + 0.1);
            gap = std::max(0.0, std::min(gap, dur + ledBy - need));
          }
          // (a pedal note is held to its written end unless its next note is the same key again at once: then
          // only the release its pipe needs to speak again. Not detached, nor lifted for a phrase's breath (the
          // owner, 2026-12-17: "the bass notes from pedal should not be shortened when the next note is not the
          // same note again"). PJ_ORGAN_PEDAL_LEGATO 0: as before, the Baroque pedal detached by a quarter.)
          {
            static const bool kPedalLegato = knob("PJ_ORGAN_PEDAL_LEGATO", 1) > 0;
            if (kPedalLegato && pedalNote && !(nx != st.end() && *nx - e.t < 0.03)) {
              pedalHeld += gap > 0;
              gap = 0;
            }
          }
          if (gap > 0) {
            e.t -= gap;
            ++shortened;
          }
          lastOff[ech * 128 + e.a] = e.t;
          onAt.erase(it);
        }
      }
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
      if (pedalHeld) std::fprintf(stderr, "    (%d pedal notes held to their written end: not the same key next)\n", pedalHeld);
      if (pedalPoints) std::fprintf(stderr, "    (%d pedal points, the harmony moving over a held deep note: held to their written end)\n", pedalPoints);
      std::fprintf(stderr, "    (%s: %d notes shortened, %d of them repeated notes, %d phrase ends lifted early; %d notes with a softer finger, %d of them phrase ends; %d bass notes played ahead)\n",
                   baroque ? "toucher ordinaire, the Baroque's articulate legato on the manuals"
                           : "legato absolu, the romantic's: held", shortened, repeats, breaths, softened, phraseEnds, led);
    }
  }
  if (skipped) std::fprintf(stderr, "  (%d drum notes on keys with nothing built: silent)\n", skipped);
  if (unbuilt) std::fprintf(stderr, "  (%d notes on programs with nothing near built: silent)\n", unbuilt);
  // Compensate players with a fixed gesture-gathering window (e.g. jazz-guitar's 8 ms gather_,
  // OrchestraReview Guitars p.2150; PJ_JAZZ_LEAD=1; 0: leave 8 ms late as before).
  if (knob("PJ_JAZZ_LEAD", 1) > 0) {
    bool shifted = false;
    int pr[16] = {};
    for (Event& e : song.ev) {
      const int kind = e.status & 0xf0, ch = e.status & 15;
      if (kind == 0xc0) { pr[ch] = e.a; continue; }
      if (ch == 9 || (kind != 0x80 && kind != 0x90)) continue;
      const auto it = parts.find(ch * 128 + pr[ch]);
      if (it == parts.end() || !it->second.ens || it->second.ens->size() == 0) continue;
      const double lat = it->second.ens->player(0).latency();
      if (lat > 0) {
        const double nt = std::max(0.0, e.t - lat);
        e.ahead += e.t - nt;
        e.t = nt;
        shifted = true;
      }
    }
    if (shifted) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& x, const Event& y) { return x.t < y.t; });
  }
  // Second pass: play.
  std::fill(prog, prog + 16, 0);
  noteOwner.clear();
  std::map<int, int> heldKey;  // channel * 128 + key -> the key the part plays
  // (a part that counts its keys, Ensemble::countsKeys: the file's notes on one key struck again
  // before their off, beyond the first; each off goes to the part, the key's owner kept for the
  // next. Without it the first off took the owner away and the last note's off was dropped: two
  // overlapping D5s in Bach's trumpet, the second's off lost, held the key down for good and the
  // G5 after it did not speak.)
  std::map<int, int> extraOns;
  double chVol[16], chExpr[16];
  bool chArm[16] = {};  // (CC 2 taken as an instrument's own level: the accordion's arm; the lines leave it be)
  std::fill(chVol, chVol + 16, 100 / 127.0);
  std::fill(chExpr, chExpr + 16, 1.0);
  BendRanges bendRange;  // (the file's wheel ranges; none: each instrument's own, as before)
  double wheelNow[16] = {};  // (each channel's wheel, -1 .. 1)
  // The channel's wheel to its parts' lips: in the instrument's unit (a brass section's is General MIDI's;
  // an instrument whose wheel is not a bend in cents keeps its own, and no fine tuning), the file's range
  // and fine tuning in it.
  auto sendWheel = [&](int ch) {
    const double b = wheelNow[ch];
    for (auto& [id, p] : parts)
      if (id / 128 == ch) {
        double x = b;
        if ((bendRange.cents[ch] >= 0 || bendRange.fine[ch] != 0) && (p.ens->size() > 0 || choirInstrument(*p.inst))) {  // (a choir's singers are its section's)
          const double unit = brassSectionInstrument(*p.inst) || choirInstrument(*p.inst) ? 200.0 : p.ens->player(0).bendCents();
          if (unit > 0) x = bendRange.wheel(ch, b, bendRange.cents[ch] >= 0 ? bendRange.cents[ch] : unit) / unit;
        }
        p.ens->all(&Performer::setLipRoll, x);
      }
  };
  // The file's faders, wheels and mod wheels as lines without steps (src/controlline.h; PJ_CONTROL_LINES 0: each point held
  // until the next, as before 2026-12-25). The levels in dB of the square law; the wheel in its own unit.
  static const bool kLinesOn = knob("PJ_CONTROL_LINES", 1) > 0;
  ControlLines lines;
  auto& [volLine, exprLine, wheelLine, modLine, pressLine, armLine, cutLine, resLine] = lines;
  bool exprSwell[16] = {};  // (the expression taken by an organ's swell or feet: not the fader's)
  bool exprBlown[16] = {}, armSeen[16] = {};  // (a brass section's breath moved by it too; a breath controller begun)
  if (kLinesOn) controlLines(song, &lines);
  double lineNow = 0, modNow[16] = {}, swellNow[16], pressNow[16] = {}, armNow[16], cutNow[16], resNow[16];
  std::fill(swellNow, swellNow + 16, -1.0);
  std::fill(armNow, armNow + 16, -1.0);
  std::fill(cutNow, cutNow + 16, 64.0);
  std::fill(resNow, resNow + 16, 64.0);
  const auto volAt = [&](int ch) { return kLinesOn && !volLine[ch].empty() ? volLine[ch].at(lineNow) : chVol[ch]; };
  const auto exprAt = [&](int ch) { return kLinesOn && !exprLine[ch].empty() && !exprSwell[ch] ? exprLine[ch].at(lineNow) : chExpr[ch]; };
  // (and the rooms' tails; PJ_PLAY_UNTIL > 0: only the first so many seconds, as for a timing)
  const double until = std::getenv("PJ_PLAY_UNTIL") ? std::atof(std::getenv("PJ_PLAY_UNTIL")) : 0.0;
  // (a file's mod wheel as the vibrato where the instrument has no other use for it, PJ_MODWHEEL, 0:
  // ignored as before; heard on Doug McKenzie's trios, which ride it on the double bass, and kept,
  // 2026-12-03; its sound controllers, CC 71-74, on the synthesizers, PJ_SOUNDCTL, 0: ignored as before)
  static const bool kModWheel = knob("PJ_MODWHEEL", 1) != 0, kSoundCtl = knob("PJ_SOUNDCTL", 1) != 0;
  // (a Tonewheel's part hears the controllers of every channel it plays; its Rotary only a channel written for one)
  const auto partHears = [&](int ch, int id, const Part& p) {
    return id / 128 == ch || (ch != 9 && std::strcmp(p.inst->family, "tonewheel") == 0 && isTonewheel(forProgram(prog[ch])));
  };
  // The mod wheel: the harmonica's hand tremolo; the Tonewheel's Rotary (fast from 64); the timpani's roll;
  // the electric piano's Leslies (fast from 64); shakuhachi tamane/koro-koro, sax growl/flutter, flute flutter
  // (PJ_WIND_CC1_FLUTTER=1, OrchestraReview Saxophones #4 / Shakuhachi; 0 restores prior dispatch).
  const auto sendMod = [&](int ch, double w) {
    for (auto& [id, p] : parts) {
      static const bool kWindCC1 = knob("PJ_WIND_CC1_FLUTTER", 1) > 0;
      const bool windFlutter = kWindCC1 && (std::strcmp(p.inst->name, "shakuhachi") == 0 ||
                                            std::strcmp(p.inst->family, "sax") == 0 ||
                                            std::strcmp(p.inst->name, "flute") == 0 ||
                                            std::strcmp(p.inst->name, "piccolo") == 0);
      if (partHears(ch, id, p) && (harmonicaInstrument(*p.inst) || std::strcmp(p.inst->name, "timpani") == 0 ||
                           std::strcmp(p.inst->name, "electric-piano-1") == 0 ||
                           std::strcmp(p.inst->name, "electric-piano-reed") == 0 ||
                           std::strcmp(p.inst->name, "electric-piano-2") == 0 ||
                           std::strcmp(p.inst->name, "fretless-bass") == 0 || std::strncmp(p.inst->name, "vibraphone", 10) == 0 ||
                           (std::strcmp(p.inst->family, "tonewheel") == 0 && fileTonewheel(prog[ch])) || windFlutter))
        p.ens->all(&Performer::setFlutter, w);
      else if (partHears(ch, id, p) && kModWheel && std::strcmp(p.inst->family, "tonewheel") != 0)
        p.ens->all(&Performer::setModWheel, w);  // (the rest: the vibrato, as General MIDI's)
    }
  };
  // An organ's swell pedal, a Tonewheel's expression pedal (not a plan's: its own swell wins, but the file's where it plays one).
  // The reed organ's feet: expression 127 treads as the keys ask, less eases them, at 0 to the softest pressure the reeds speak at
  // (300 Pa), as a player's feet on a harmonium with Expression; PJ_HARMONIUM_CC11 0: the mixer's fader, as before 2026-12-03.
  // The brass section: its players' breath.
  static const bool kHarmCC11 = knob("PJ_HARMONIUM_CC11", 1) > 0;
  const auto sendSwell = [&](int ch, double x) {
    for (auto& [id, p] : parts)
      if (partHears(ch, id, p) && (std::strcmp(p.inst->family, "organ") == 0 || std::strcmp(p.inst->family, "tonewheel") == 0)) {
        if (!p.plan && !(p.hplan && !p.hplan->exprChannels.count(ch))) p.ens->all(&Performer::setBreath, x - 0.5);
        if (p.plan && p.organExpr.count(ch))
          if (auto* op = dynamic_cast<OrganPlayer*>(&p.ens->player(0))) op->setFileSwell(x);
      } else if (id / 128 == ch && brassSectionInstrument(*p.inst)) {
        p.ens->brassExpression(x);  // (a swell moves its players' breath too)
      } else if (kHarmCC11 && partHears(ch, id, p) && harmoniumInstrument(*p.inst)) {
        // (PJ_HARMONIUM_CC11 2: taken from the velocity's exponent, soft keys at the reeds' floor halfway down, as before)
        static const bool kLess = knob("PJ_HARMONIUM_CC11", 1) >= 2;
        if (kLess) p.ens->all(&Performer::setBreath, x - 1);
        else
          for (int q = 0; q < p.ens->size(); ++q)
            if (auto* hp = dynamic_cast<HarmoniumPlayer*>(&p.ens->player(q))) hp->setSwell(x);
      }
  };
  // Channel pressure: the breath (a Clavi: its keys pressed harder). Not a Tonewheel's: it has no aftertouch, and its player took
  // any breath as the file's own expression pedal, the velocity rider off for the rest of the piece (PJ_TONEWHEEL_PRESSURE=1: as
  // before). Where a volume line gives the breath, block by block, the pressure is added to it (pressed): sent over it, it lasted
  // one block, a jolt of 1.3 ms.
  const auto pressed = [&](int ch) { return kLinesOn && !pressLine[ch].empty() ? 0.5 * pressLine[ch].at(lineNow) : 0.0; };
  const auto sendPressure = [&](int ch, double x) {
    static const bool kTwPressure = knob("PJ_TONEWHEEL_PRESSURE", 0) > 0;
    for (auto& [id, p] : parts)
      if (id / 128 == ch && !(kLinesOn && p.breathLed) && (kTwPressure || !isTonewheel(p.inst))) p.ens->all(&Performer::setBreath, 0.5 * x);
  };
  // The breath controller (CC 2): the reed organ's feet, the accordion's arm, the harmonica's breath.
  // (PJ_HARM_CC2 0: more wind over the reed organ's keys', as before)
  const auto sendArm = [&](int ch, double x) {
    static const bool kFeet = knob("PJ_HARM_CC2", 1) > 0;
    for (auto& [id, p] : parts)
      if (!partHears(ch, id, p)) continue;
      else if (!kFeet && harmoniumInstrument(*p.inst)) p.ens->all(&Performer::setBreath, 0.5 * x);
      else
        for (int q = 0; q < p.ens->size(); ++q) chArm[ch] |= p.ens->player(q).breathController(x);
  };
  // A synthesizer's (a drum machine's, a choir's) sound controller, 0 .. 127, between its steps too.
  const auto sendSound = [&](int ch, int cc, double v) {
    for (auto& [id, p] : parts)
      if (id / 128 == ch && p.ens) p.ens->eachPlayer([&](Performer& pf) { pf.soundController(cc, v); });
  };
  const double end = until > 0 ? std::min(until, song.ev.back().t + 3.0) : song.ev.back().t + 3.0;
  // -start_time: the song from there. Everything before it still happens (programs, controllers, the
  // plans' registrations), at once in the first block, but only the notes still sounding then are
  // played; they begin at the start. (The whole piece is planned as usual, so nothing else moves.)
  const double startT = gPlayStart;
  if (startT >= song.ev.back().t) {
    std::fprintf(stderr, "-start_time: the song ends at %d:%04.1f\n", int(song.ev.back().t) / 60, std::fmod(song.ev.back().t, 60.0));
    return 1;
  }
  if (startT > 0) {
    // (of the sustain pedal's moves before the start only the last counts: no flurry of dampers)
    std::map<int, size_t> lastPedal;
    for (size_t i = 0; i < song.ev.size() && song.ev[i].t <= startT; ++i)
      if ((song.ev[i].status & 0xf0) == 0xb0 && song.ev[i].a == 64) {
        const auto it = lastPedal.find(song.ev[i].status & 15);
        if (it != lastPedal.end()) song.ev[it->second].skip = true;
        lastPedal[song.ev[i].status & 15] = i;
      }
    std::map<int, std::vector<size_t>> open;
    for (size_t i = 0; i < song.ev.size() && song.ev[i].t <= startT; ++i) {
      Event& ev = song.ev[i];
      const int kind = ev.status & 0xf0, c = ev.status & 15;
      if (kind != 0x80 && kind != 0x90) continue;
      if (c == 9) {  // (a drum's stroke is over at once)
        ev.skip = true;
        continue;
      }
      auto& o = open[c * 128 + ev.a];
      if (kind == 0x90 && ev.b > 0) {
        o.push_back(i);
      } else if (!o.empty()) {
        song.ev[o.front()].skip = true;
        ev.skip = true;
        o.erase(o.begin());
      }
    }
    std::fprintf(stderr, "  starting at %d:%04.1f\n", int(startT) / 60, std::fmod(startT, 60.0));
  }
  SongClock::get().start = startT;  // (what is printed tells the song's time)
  keysVideoBegin(song.title, song.composer, song.score);
  // The file's ticks as played (PJ_TICKMAP=FILE: "tick seconds" a line, a note-on's beat as rendered, its
  // ahead put back; the score video's playhead follows the director's rubato by it: tools/scorevideo.py).
  if (const char* tm = std::getenv("PJ_TICKMAP"); tm && *tm) {
    if (FILE* f = std::fopen(tm, "w")) {
      std::fprintf(f, "# division %d start %.6f\n", song.div, startT);
      for (const Event& e : song.ev)
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 0x0f) != 9 && !e.skip && !e.dead)
          std::fprintf(f, "%llu %.6f\n", (unsigned long long)e.tick, e.t + e.ahead - startT);
      std::fclose(f);
    }
  }
  PluckingHands::recording = StrikingHands::recording = keysVideoEnabled();
  SlurringBass::recording = keysVideoEnabled();  // (-out_mp4's falling notes: src/keysvideo.h)
  const size_t frames = (size_t(std::max(end - startT, 0.1) * kRate) / kBlock + 1) * kBlock;
  // The song is rendered on its own thread into this buffer; the player (or
  // the file) takes what is ready: playing starts once 10 s are ahead, and
  // waits for 10 s again should the rendering fall behind.
  const bool streaming = outWav == nullptr;
  // (A file rings out: past the 3 s after the last event it is rendered on until half a second of the
  // mix is under -90 dBFS, or under -70 and no longer falling (by under 1 dB in the half second: a
  // circuit's floor, a closed amplifier's bleed of its oscillators), at most PJ_PLAY_RINGOUT s more
  // (20; 0: ends as before). Cut at 3 s, the
  // pads' releases ended at -34 to -57 dB under their notes, a hall's and the crash's tails likewise:
  // review/pads.md 4.)
  static const double kRingOut = knob("PJ_PLAY_RINGOUT", 20);
  const size_t framesMax = streaming || until > 0 ? frames : frames + size_t(std::max(0.0, kRingOut) * kRate) / kBlock * kBlock;
  std::atomic<size_t> total{framesMax};
  std::vector<float> all(2 * framesMax, 0.0f);
  std::atomic<size_t> ready{0};
  // Rendering on the shared pool (PJ_THREADS, default the cores up to 32): one job a part, the
  // heaviest first (the most voices); the synth circuits all in one job, in their order (one
  // board couples them, sample by sample). Each part's voices go on the same pool in turn
  // (Ensemble::block), so one big part no longer holds back the rest on one thread.
  // The band's sounding notes (src/band.h), kept by the loop below between blocks; every part
  // may listen (the fretless bass does; the brass and the reeds, Ensemble::windEar), each told its
  // own channel. A part that tunes by ear marks its notes so (the order of hearing, src/band.h).
  SoundingSet band;
  static const bool kBandLog = std::getenv("PJ_BAND_LOG") != nullptr;
  unsigned bandSeen = ~0u;
  for (auto& [id, p] : parts)
    if (id / 128 != 9) {
      for (int i = 0; i < p.ens->size(); ++i) p.ens->player(i).setBand(&band, id / 128);
      const int ear = Ensemble::windEar(*p.inst);
      if (ear >= 0) p.ens->setBand(&band, id / 128, ear);
    }
  auto byEar = [&](const Part& p) {
    return p.ens->listens() ? 2 : fretlessBassInstrument(*p.inst) || std::strcmp(p.inst->name, "koto") == 0 ? 1 : 0;
  };
  std::vector<std::vector<Part*>> jobs;
  {
    std::vector<Part*> circuits, others;
    for (auto& [id, p] : parts) {
      p.l.resize(kBlock);
      p.r.resize(kBlock);
      (p.inst->circuit() ? circuits : others).push_back(&p);
    }
    std::stable_sort(others.begin(), others.end(), [](Part* a, Part* b) { return a->ens->size() > b->ens->size(); });
    if (!circuits.empty()) jobs.push_back(circuits);
    for (Part* p : others) jobs.push_back({p});
  }
  TaskPool& pool = TaskPool::shared();
  if (verbose) std::fprintf(stderr, "  rendering on %d threads (%zu parts)\n", pool.threads(), jobs.size());
  // A piano's on/off pedal let up (the file's own, or the planned pianist's): how hard the foot
  // lets go, chosen for the music. In a rhythmic piece (half a drum hit a beat or more) a release
  // on the beat goes at full force (0.15 m/s at the dampers: their landing and the rail's knock as
  // loud as they come), off it gentler (0.10); in a calm one gentler still (0.10 on the beat,
  // 0.08 off). Into a quiet passage (no note begun within two beats, 1.5 s at least) or at the
  // end, it is let up carefully (0.035: ~13 dB softer, the landings smeared). Each its own
  // (x 0.85 .. 1.15). A pedal sending the values between keeps the speed its controller shows.
  std::map<std::pair<int, long long>, double> releaseSpeed;  // (channel, t in 0.1 ms) -> m/s
  // (The gentlest releases of the pedal: each channel's last one, whatever the music, and any after
  // which the pianist's own part holds nothing and begins nothing for PJ_PIANO_SILENCE seconds,
  // 1.5, whatever the others play: free to let the foot up calmly, no rhythmic thump. Channel, t
  // in 0.1 ms.)
  std::set<std::pair<int, long long>> gentleUp;
  {
    static const double kSilence = knob("PJ_PIANO_SILENCE", 1.5);
    std::map<int, std::vector<double>> onsOf, offsOf;
    std::map<int, int> open;
    for (const Event& e : song.ev) {
      const int kind = e.status & 0xf0, id = (e.status & 15) * 128 + e.a;
      if (kind == 0x90 && e.b > 0) {
        onsOf[e.status & 15].push_back(e.t);
        ++open[id];
      } else if ((kind == 0x80 || kind == 0x90) && open[id] > 0) {
        --open[id];
        offsOf[e.status & 15].push_back(e.t);
      }
    }
    for (auto& [c, v] : onsOf) std::sort(v.begin(), v.end());
    for (auto& [c, v] : offsOf) std::sort(v.begin(), v.end());
    std::map<int, bool> pedalIsDown;
    std::map<int, double> lastUp;
    const auto landsAt = [&](int c) { return pedalLands(parts, c); };
    for (const Event& e : song.ev) {
      if ((e.status & 0xf0) != 0xb0 || e.a != 64) continue;
      const int c = e.status & 15;
      if (pedalIsDown[c] && e.b < landsAt(c)) {
        lastUp[c] = e.t;
        const std::vector<double>& ons = onsOf[c], &offs = offsOf[c];
        const auto next = std::upper_bound(ons.begin(), ons.end(), e.t);
        // (a note let go with the foot, within 20 ms, is not held on)
        const long held = long(next - ons.begin()) - long(std::upper_bound(offs.begin(), offs.end(), e.t + 0.02) - offs.begin());
        if (held <= 0 && (next == ons.end() || *next >= e.t + kSilence)) gentleUp.insert({c, std::llround(e.t * 1e4)});
      }
      pedalIsDown[c] = e.b >= landsAt(c);
    }
    for (const auto& [c, t] : lastUp) gentleUp.insert({c, std::llround(t * 1e4)});
  }
  {
    std::vector<double> onsets;
    double drumHits = 0;
    bool between[16] = {};
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0x90 && e.b > 0) {
        if (ech == 9) drumHits += 1;
        else onsets.push_back(e.t);
      }
      if (kind == 0xb0 && e.a == 64 && e.b > 15 && e.b < 112) between[ech] = true;
    }
    std::sort(onsets.begin(), onsets.end());
    const double beats = song.ev.empty() ? 0 : (song.tempo.empty() ? song.ev.back().t / 0.5 : [&] {
      const auto& k = song.tempo.back();
      return k.beat + (song.ev.back().t - k.t) / k.len;
    }());
    const bool rhythmic = beats > 0 && drumHits / beats >= 0.5;
    Rng rng(streamSeed(Stream::kFileDraw777));
    int nFull = 0, nGentle = 0, nCareful = 0;
    for (const Event& e : song.ev) {
      const int ech = e.status & 15;
      if ((e.status & 0xf0) != 0xb0 || e.a != 64 || e.b >= 64 || ech == 9 || between[ech]) continue;
      bool piano = false;
      for (auto& [id, p] : parts)
        if (id / 128 == ech && p.ens->size() > 0 && dynamic_cast<PianoPlayer*>(&p.ens->player(0))) piano = true;
      if (!piano) continue;
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= e.t) ++k;
      const double qlen = song.tempo.empty() ? 0.5 : song.tempo[k].len;
      const double beat = song.tempo.empty() ? e.t / 0.5 : song.tempo[k].beat + (e.t - song.tempo[k].t) / qlen;
      const bool onBeat = std::fabs(beat - std::round(beat)) < 0.08;
      const auto next = std::upper_bound(onsets.begin(), onsets.end(), e.t + 0.02);
      const bool quiet = next == onsets.end() || *next - e.t > std::max(1.5, 2 * qlen);
      double v;
      if (quiet) v = 0.035, ++nCareful;
      else if (rhythmic && onBeat) v = 0.15, ++nFull;
      else v = (rhythmic || onBeat) ? 0.10 : 0.08, ++nGentle;
      v *= 0.85 + 0.3 * rng.unit();
      releaseSpeed[{ech, std::llround(e.t * 1e4)}] = v;
    }
    if (nFull + nGentle + nCareful)
      std::fprintf(stderr, "  the piano's pedal let up: %d at full force, %d gently, %d carefully (%s)\n", nFull, nGentle, nCareful,
                   rhythmic ? "a rhythmic piece" : "a calm piece");
  }
  const float masterGain = float(fastPow(10.0, gPlayVolumeDb / 20));
  float mixPeak = 0;  // (the mix's highest sample, and how many the output's limit had to bend)
  size_t kneeSamples = 0;
  // (played live: the automatic volume ramp-down at the limit; autoLevel the -volume value it has come to, dB)
  static const bool kAutoVol = knob("PJ_AUTO_VOLUME", 1) > 0;
  static const float kAutoRamp = float(1 - std::exp(-1 / (std::max(1.0, knob("PJ_AUTO_VOLUME_MS", 30)) * 1e-3 * kRate)));
  float autoG = 1, autoTarget = 1;
  int autoLevel = int(std::floor(gPlayVolumeDb)) + 1;
  int autoSaid = autoLevel;
  size_t autoSaidAt = 0;
  // The lead voice (General MIDI "Lead 6 (voice)"): a jazz singer on puhuja's voice, who reads the
  // whole part now, with the director's accents and phrase ends and when the other parts' notes
  // begin, and sings it in syllables (src/jazzsinger.h). PJ_SINGER=0: the choir's few singers.
  if (knob("PJ_SINGER", 1) > 0) africanChoirScan(song, parts, startT);  // (an African choir's manner, by the sung lines together: src/sing_african.h)
  if (knob("PJ_SINGER", 1) > 0)
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || std::strcmp(p.inst->name, "voice-lead") != 0) continue;
      std::vector<SungNote> notes;
      int partTrack = -1;  // (the track its notes are on: who sings it, as a score says)
      std::vector<double> others;
      std::vector<HeardNote> heard;         // the other parts' notes, for the singer's tuning
      std::map<int, size_t> heardOpen;      // channel x 128 + key -> its note
      std::map<int, size_t> open;  // key -> its note
      double singerKeySum = 0;  // the other lead singers' notes
      int singerKeyN = 0;
      int pg[16] = {};
      // (the part's pitch wheel, in cents: the file's range, else General MIDI's two semitones; PJ_SINGER_BEND)
      static const bool kBend = knob("PJ_SINGER_BEND", 1) > 0;
      std::vector<std::pair<double, float>> bends;
      BendRanges bendRanges;
      double singerWheel = 0;
      // (a lyric taken by a note: a later note with the same one, the director's ornament made of a written note,
      // sings on in it as a melisma instead of saying the syllable again; notes beginning with it share it, a harmony)
      int lyricTaken = -1;
      double lyricTakenT = 0;
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ech] = e.a;
        const bool fineMoved = bendRanges.see(e);
        if (kBend && (kind == 0xe0 || fineMoved) && ech * 128 + pg[ech] == id) {
          const double range = bendRanges.cents[ech] >= 0 ? bendRanges.cents[ech] : 200.0;
          if (kind == 0xe0) singerWheel = ((e.b << 7 | e.a) - 8192) / 8192.0;
          const float c = float(bendRanges.wheel(ech, singerWheel, range));
          if (!bends.empty() || c != 0) bends.push_back({std::max(0.0, e.t - startT), c});
        }
        if (kind != 0x80 && kind != 0x90) continue;
        const bool on = kind == 0x90 && e.b > 0;
        if (ech * 128 + pg[ech] != id) {
          if (on && ech != 9 && !e.skip) others.push_back(e.t - startT);
          if (ech != 9) {
            auto ho = heardOpen.find(ech * 128 + e.a);
            if (ho != heardOpen.end()) {
              heard[ho->second].off = e.t - startT;
              heardOpen.erase(ho);
            }
            auto hp = parts.find(ech * 128 + pg[ech]);
            const int fam = hp == parts.end() ? kBandNone : bandFamily(hp->second.inst->family, hp->second.inst->name);
            if (on && !e.skip && hp != parts.end() && std::strcmp(hp->second.inst->name, "voice-lead") == 0) { singerKeySum += e.a; ++singerKeyN; }
            if (on && !e.skip && fam != kBandNone && !hp->second.singer && std::strcmp(hp->second.inst->name, "voice-lead") != 0) {
              HeardNote h;
              h.on = e.t - startT;
              h.off = h.on + 0.25;
              h.ch = ech; h.pitch = e.a; h.vel = e.b; h.fam = fam;
              heardOpen[ech * 128 + e.a] = heard.size();
              heard.push_back(h);
            }
          }
          continue;
        }
        auto o = open.find(e.a);
        if (o != open.end()) {
          notes[o->second].off = e.t - startT;
          open.erase(o);
        }
        if (!on || e.skip) continue;
        SungNote s;
        s.on = e.t - startT;
        s.off = s.on + 0.25;
        s.key = e.a;
        s.vel = e.b;
        if (e.lyric >= 0 && !(e.lyric == lyricTaken && e.t - lyricTakenT > 1e-3)) {
          s.lyric = song.lyrics[size_t(e.lyric)].text;
          s.lent = song.lyrics[size_t(e.lyric)].lent;
          if (e.lyric != lyricTaken) lyricTaken = e.lyric, lyricTakenT = e.t;
        }
        {  // (where in the bar: the weighted syllables)
          const long bar = song.barTicks ? song.barTicks : 4L * song.div;
          const long tk = long(e.tick);
          s.beat = tk % bar == 0 ? 1.0f : (bar % (2 * song.div) == 0 && tk % (bar / 2) == 0) ? 0.75f : tk % song.div == 0 ? 0.5f : 0.2f;
          s.inBar = float(tk % bar) / song.div;
          for (const auto& tp : song.tempo)  // (the tempo there: where the singer breathes in, a beat before the bar)
            if (tp.t <= e.t || s.beatLen == 0) s.beatLen = float(tp.len);
        }
        if ((dir.acts || dir.self || dir.vib) && e.cue >= 0) {
          s.accent = dir.cues[e.cue].v[kCueAccent];
          s.phraseEnd = dir.cues[e.cue].v[kCuePhraseEnd] > 0.5f && dir.cues[e.cue].v[kCueOnly] < 0.5f;  // (the singer's ends: the reading's)
          // (the drama, the hairpins and the vibrato are the director's for the singer too)
          const float* cv = dir.cues[e.cue].v;
          s.cued = true;
          s.level = cv[kCueLevel]; s.levelEnd = cv[kCueLevelEnd];
          s.swell = cv[kCueSwell]; s.swellPeak = cv[kCueSwellPeak];
          s.vibDepth = cv[kCueVibDepth]; s.vibDelay = cv[kCueVibDelay]; s.vibRate = cv[kCueVibRate];
        }
        // (a hairpin through the note, from the score (src/musicxml.cc): the mark it reaches by the note's end, for the
        // singer's dynamics (JazzSinger, sung()); the director's level held through it, no swell of its own)
        if (auto hp = song.hairpinEnd.find({e.track, e.tick}); hp != song.hairpinEnd.end()) s.velEnd = hp->second, s.swell = 0, s.levelEnd = s.level;
        open[e.a] = notes.size();
        notes.push_back(s);
        partTrack = e.track;
      }
      if (notes.empty()) continue;
      p.singer.reset(new JazzSinger());
      // (its transposition: -reinstrument's TO:N, else PJ_SINGER_SHIFT, else the singer's own choice)
      {
        std::string voice;
        int shift = reinstrumentShift(id % 128, &voice);
        if (shift == kNoShift && std::getenv("PJ_SINGER_SHIFT")) shift = std::atoi(std::getenv("PJ_SINGER_SHIFT"));
        if (shift != kNoShift) p.singer->setShift(shift);
        if (voice.empty() && std::getenv("PJ_SINGER_VOICE")) voice = std::getenv("PJ_SINGER_VOICE");
        // (a score's word on who sings: its voice; a man's part in the treble clef an octave under the written notes,
        // the singer choosing among the men's voices when none is named; PJ_MXL_VOICE=0: the range alone)
        if (auto h = song.voiceHint.find(partTrack); h != song.voiceHint.end() && knob("PJ_MXL_VOICE", 1) > 0) {
          if (voice.empty() && !h->second.voice.empty()) voice = h->second.voice;
          if (shift == kNoShift && h->second.octaveDown) {
            p.singer->setShift(-12);
            if (voice.empty()) voice = "baritone";
          }
        }
        if (!voice.empty() && !p.singer->setVoice(voice)) std::fprintf(stderr, "  (no voice %s: the singer chooses)\n", voice.c_str());
      }
      // (the singer's place in the band: a part written for a bass instrument; a solo line above it, which is
      // another singer, or an instrument that plays a note at a time, an octave or more higher on average)
      {
        bool bassPart = false, soloAbove = false;
        for (const char* nm : kGm[id % 128]) bassPart = bassPart || (nm && std::strstr(nm, "bass"));
        double mine = 0;
        for (const SungNote& s : notes) mine += s.key;
        mine /= notes.size();
        if (singerKeyN > 0 && singerKeySum / singerKeyN >= mine + 7) soloAbove = true;
        struct Line { int n = 0, chord = 0; double sum = 0, lastOn = -1e9, lastOff = -1e9; };
        std::map<int, Line> line;
        for (const HeardNote& h : heard) {
          Line& l = line[h.ch];
          if (h.on < l.lastOn + 0.03 || h.on < l.lastOff - 0.08) ++l.chord;
          ++l.n; l.sum += h.pitch; l.lastOn = h.on; l.lastOff = std::max(l.lastOff, h.off);
        }
        for (const auto& [ch, l] : line)
          if (l.n >= 12 && l.chord < 0.2 * l.n && l.sum / l.n >= mine + 12) soloAbove = true;
        p.singer->setBassPlace(bassPart, soloAbove);
      }
      {
        int k = 0;
        for (auto& [id2, p2] : parts) {
          if (id2 == id) break;
          if (id2 / 128 != 9 && std::strcmp(p2.inst->name, "voice-lead") == 0) ++k;
        }
        p.singer->setSinger(k);
      }
      p.singer->setBend(bendPoints(bends, notes));
      // (a score's song with its words: sung in the score's style, the director's reading of it, a Romantic one when it
      // has none; operatic composers/titles select the opera school under PJ_SINGER_OPERA=1; PJ_SINGER_STYLE still chooses)
      JazzSinger::Style singStyle = JazzSinger::kAuto;
      const std::string aboutStr = path + " " + song.title + " " + song.names;
      if (song.score && !std::getenv("PJ_SINGER_STYLE") && std::any_of(notes.begin(), notes.end(), [](const SungNote& s) { return !s.lyric.empty(); })) {
        singStyle = dir.style == Direction::kBaroque ? JazzSinger::kBaroque : dir.style == Direction::kClassical ? JazzSinger::kClassical : JazzSinger::kRomantic;
        if (singStyle == JazzSinger::kRomantic && knob("PJ_SINGER_OPERA", 1) > 0) {
          std::string lo;
          lo.reserve(aboutStr.size());
          for (char c : aboutStr) lo += std::isalpha((unsigned char)c) ? char(std::tolower((unsigned char)c)) : ' ';
          lo = " " + lo + " ";
          for (const char* w : {"verdi", "puccini", "rossini", "bellini", "donizetti", "bizet", "wagner",
                                "mascagni", "leoncavallo", "gounod", "ponchielli", "giordano",
                                "tosca", "boheme", "traviata", "rigoletto", "carmen", "aida", "turandot", "butterfly"})
            if (lo.find(std::string(" ") + w + " ") != std::string::npos) { singStyle = JazzSinger::kOpera; break; }
        }
      }
      // (a Latin American manner by the piece's name: src/sing_latam.h; a yodel by it without the folders, where a
      // collection's "yodel" would make one of every song in it)
      p.singer->setAbout(aboutStr, path.substr(path.rfind('/') + 1) + " " + song.title + " " + song.names);
      // (how many lead singers the piece has, for a gospel choir's lead and response: src/sing_soul.h)
      soulSingers() = int(std::count_if(parts.begin(), parts.end(), [](const auto& q) { return q.first / 128 != 9 && std::strcmp(q.second.inst->name, "voice-lead") == 0; }));
      p.singer->setManner(africanChoirManner(id, &notes));  // (its share of an African choir's manner: src/sing_african.h)
      // (singers of several parts keep one clock, the first part's: JazzSinger::shareClock. PJ_SINGER_SHARED_CLOCK=0: each its own)
      static const bool kSharedClock = knob("PJ_SINGER_SHARED_CLOCK", 1) > 0;
      if (kSharedClock)
        for (auto& [id2, p2] : parts)
          if (id2 != id && p2.singer && p2.singer.get() != p.singer.get()) { p.singer->shareClock(p2.singer.get()); break; }
      p.singer->setScore(notes, others, heard, singStyle);
      JazzSinger* js = p.singer.get();
      // (one singer at the centre; two a tenth of the stage either side; more spread a little wider)
      int nLead = 0, kLead = 0;
      for (auto& [id2, p2] : parts)
        if (id2 / 128 != 9 && std::strcmp(p2.inst->name, "voice-lead") == 0) {
          if (id2 == id) kLead = nLead;
          ++nLead;
        }
      p.singerSide = nLead < 2 ? 0.0f : float(-0.1 * (nLead - 1) + 0.2 * kLead);
      js->setEnsemble(nLead);
      // The part's chords (research/solo_or_section.md, "Winds and choir"): the lead keeps its one voice, the top
      // of the notes begun together; each lower note of a chord goes to a harmony singer, one a line (the second
      // highest to the first, ...), up to PJ_SINGER_HARMONY (3; 0: the top only, as before) singers. Each sings
      // its line at the lead's transposition and the written interval under the lead's sung note, in the voice
      // that holds it best, the lead's syllables and play on the notes begun with the lead (JazzSinger::follow),
      // tuned by ear against the lead's notes and the band, and stands at the lead's microphone
      // PJ_SINGER_HARMONY_DB (-3) under it, each further line 1.5 dB less.
      std::vector<JazzSinger*> harm;
      std::vector<float> harmGain;
      {
        static const int kHarm = std::clamp(int(knob("PJ_SINGER_HARMONY", 3)), 0, 8);
        static const double kHarmDb = knob("PJ_SINGER_HARMONY_DB", -3);
        std::vector<SungNote> sorted;
        for (const SungNote& s : notes)
          if (s.off > s.on) sorted.push_back(s);
        std::stable_sort(sorted.begin(), sorted.end(), [](const SungNote& a, const SungNote& b) { return a.on < b.on; });
        // (the lead's sung notes, for the interval under each)
        const std::vector<SungNote>& leadSung = js->sung();
        std::vector<std::vector<SungNote>> lines(static_cast<size_t>(kHarm));
        size_t li = 0;
        for (size_t a = 0; a < sorted.size() && kHarm > 0;) {
          size_t b = a + 1;
          while (b < sorted.size() && sorted[b].on - sorted[a].on < 0.02) ++b;
          if (b - a >= 2) {
            std::vector<SungNote> g(sorted.begin() + long(a), sorted.begin() + long(b));
            std::stable_sort(g.begin(), g.end(), [](const SungNote& x, const SungNote& y) { return x.key > y.key; });
            while (li < leadSung.size() && leadSung[li].on < g[0].on - 0.02) ++li;
            // (the lead's note here as sung, moved by its octaves; written: the chord's top)
            const int leadKey = li < leadSung.size() && std::fabs(leadSung[li].on - g[0].on) < 0.02 ? leadSung[li].key - js->transposed() : g[0].key;
            int r = 0, last = g[0].key;
            for (size_t q = 1; q < g.size() && r < kHarm; ++q) {
              if (g[q].key == last) continue;  // (a unison doubled: one singer)
              last = g[q].key;
              SungNote h = g[q];
              h.key = leadKey - (g[0].key - g[q].key);
              lines[size_t(r++)].push_back(h);
            }
          }
          a = b;
        }
        std::vector<HeardNote> heardH = heard;
        for (const SungNote& s : leadSung) {
          HeardNote h;
          h.on = s.on; h.off = s.off; h.ch = id / 128; h.pitch = s.key - js->transposed(); h.vel = s.vel; h.fam = kBandChoir; h.voice = true;
          heardH.push_back(h);
        }
        for (int r = 0; r < kHarm; ++r) {
          if (lines[size_t(r)].empty()) continue;
          auto h = std::make_unique<JazzSinger>();
          h->setShift(js->transposed());
          h->setBassPlace(false, false);
          h->setSinger(128 + 8 * (kLead % 16) + r);
          h->follow(js);
          h->setBend(bendPoints(bends, notes));
          h->setScore(lines[size_t(r)], others, heardH, singStyle);
          if (!h->hasScore()) continue;
          harm.push_back(h.get());
          harmGain.push_back(float(std::pow(10.0, (kHarmDb - 1.5 * r) / 20)));
          say(stderr, "  (channel %d: harmony %d sung by a %s, %d notes)\n", id / 128 + 1, r + 1, h->voiceName(), int(lines[size_t(r)].size()));
          p.harmony.push_back(std::move(h));
        }
      }
      // (intimacy by our own means: the singer in the hall everyone shares, with a microphone close
      // to the voice blended in, PJ_SINGER_NEAR_DB: its direct and early sound that much over what
      // the hall's main microphones have of it, the reverberation as it was)
      bool choirSec = false;
      if (auto h = song.voiceHint.find(partTrack); h != song.voiceHint.end()) choirSec = h->second.choirSection;
      const int secN = choirSec ? std::max(1, int(knob("PJ_CHOIR_SECTION_N", 4))) : 1;
      if (secN > 1 && harm.empty()) {
        const std::vector<SungNote>& leadSung = js->sung();
        for (int r = 1; r < secN; ++r) {
          std::vector<SungNote> secNotes = notes;
          Rng rPitch(streamSeed(Stream::kChoirSectionScatter, id, r));
          Rng rOnset(streamSeed(Stream::kChoirSectionOnset, id, r));
          const double pitchOffC = rPitch.sym() * 6.0;  // +-6 c spread between singers
          const double onsetOffS = rOnset.unit() * 0.080;  // 0..80 ms onset scatter
          for (SungNote& sn : secNotes) {
            sn.cents += float(pitchOffC);
            sn.on += onsetOffS;
            if (sn.off > sn.on + 0.04) sn.off = std::max(sn.on + 0.04, sn.off + onsetOffS * 0.5);
          }
          auto h = std::make_unique<JazzSinger>();
          h->setShift(js->transposed());
          h->setBassPlace(false, false);
          h->setSinger(1000 + (id / 128) * 16 + r);
          h->follow(js);
          h->setBend(bendPoints(bends, notes));
          h->setScore(secNotes, others, heard, singStyle);
          if (!h->hasScore()) continue;
          harm.push_back(h.get());
          harmGain.push_back(1.0f);
          p.harmony.push_back(std::move(h));
        }
        (void)leadSung;
      }
      const float secScale = harm.empty() || secN <= 1 ? 1.0f : float(1.0 / std::sqrt(double(1 + harm.size())));
      if (harm.empty())
        p.ens->setLeadFeed([js](float* out, int n) { js->render(out, n); }, p.singerSide, float(std::pow(10.0, (knob("PJ_SINGER_NEAR_DB", 6) + knob("PJ_LATAM_NEAR", 1) * js->latam().m.nearDb) / 20)),
                           [js](double* down, double* side) { return js->pose(down, side); },
                           JazzSinger::chestOn() ? std::function<const float*()>([js] { return js->chestBlock(); }) : std::function<const float*()>());
      else {
        // (the chests of all who sing here, summed as their voices are: JazzSinger::chestBlock)
        auto chest = std::make_shared<std::vector<float>>();
        p.ens->setLeadFeed(
            [js, harm, harmGain, secScale, chest, buf = std::vector<float>()](float* out, int n) mutable {
              js->render(out, n);
              if (secScale != 1.0f) for (int i = 0; i < n; ++i) out[i] *= secScale;
              const bool withChest = JazzSinger::chestOn();
              if (withChest) {
                chest->assign(size_t(n), 0.0f);
                if (const float* c = js->chestBlock())
                  for (int i = 0; i < n; ++i) (*chest)[size_t(i)] += secScale * c[i];
              }
              buf.resize(size_t(n));
              for (size_t r = 0; r < harm.size(); ++r) {
                harm[r]->render(buf.data(), n);
                const float g = harmGain[r] * secScale;
                for (int i = 0; i < n; ++i) out[i] += g * buf[size_t(i)];
                if (const float* c = withChest ? harm[r]->chestBlock() : nullptr)
                  for (int i = 0; i < n; ++i) (*chest)[size_t(i)] += g * c[i];
              }
            },
            p.singerSide, float(std::pow(10.0, (knob("PJ_SINGER_NEAR_DB", 6) + knob("PJ_LATAM_NEAR", 1) * js->latam().m.nearDb) / 20)),
            [js](double* down, double* side) { return js->pose(down, side); },
            JazzSinger::chestOn() ? std::function<const float*()>([chest] { return chest->empty() ? nullptr : chest->data(); }) : std::function<const float*()>());
      }
      if (secN > 1)
        say(stderr, "  (channel %d: choir section (%d %ss)%s%s, moved %+d semitones%s; %d of its %d notes outside the voice's range %s; it begins: %s)\n",
            id / 128 + 1, int(1 + harm.size()), js->voiceName(), js->singsWords() ? " in its words, " : "", js->singsWords() ? js->language() : "",
            js->transposed(), js->shiftAsked() ? " as asked" : "", js->outside(), int(notes.size()), js->range().c_str(),
            js->weighted().substr(0, tarabTextCut(js->weighted(), std::min<size_t>(js->weighted().find('\n'), 90))).c_str());
      else
        say(stderr, "  (channel %d: the lead voice sung by a %s%s%s%s, moved %+d semitones%s; %d of its %d notes outside the voice's range %s; it begins: %s)\n",
          id / 128 + 1, js->voiceName(), js->singsBass() ? " as a plucked bass" : "", js->singsWords() ? " in its words, " : "", js->singsWords() ? js->language() : "",
          js->transposed(), js->shiftAsked() ? " as asked" : "", js->outside(), int(notes.size()), js->range().c_str(),
          js->weighted().substr(0, tarabTextCut(js->weighted(), std::min<size_t>(js->weighted().find('\n'), 90))).c_str());  // (cut between letters, not inside one: src/sing_tarab.h)
      if (js->latam().on())  // (src/sing_latam.h)
        say(stderr, "  (channel %d: the singer's manner: %s, by %s; %+.1f dB and %.2f of the dynamics' range, the microphone %+.0f dB nearer; %s)\n", id / 128 + 1,
            js->latam().m.name, js->latam().why.c_str(), js->latam().m.levelDb, js->latam().m.range, js->latam().m.nearDb, js->latam().said.c_str());
    }
  // A choir's singers turned into the room, each on their own (Ensemble::projectChoir): after the lead singer has taken a seat
  // among them (setLeadFeed), which has its own turn, ring and chest and is passed over. Before it, since every seat turns
  // (2026-12-24), the lead's seat had a choir singer's beam and the room kept that: no turn, no ring upwards, no chest.
  if (static const double kProject = knob("PJ_LEAD_PROJECT", 1.0); kProject > 0)
    for (auto& [id, p] : parts)
      if (const int n = id / 128 == 9 ? 0 : p.ens->projectChoir(uint32_t(id)); n > 0)
        std::fprintf(stderr, "  (%s %d: the choir's %d singers turned into the room by their phrases, each on their own)\n", p.inst->name, id / 128 + 1, n);
  if (kMoveLog)  // (PJ_MOVE_LOG=1: how each part's players stand in the room)
    for (auto& [id, p] : parts)
      p.ens->eachEnsemble([&, id = id](Ensemble& e) {
        for (int q = 0; q < e.size(); ++q) {
          Tube& m = e.model(q);
          std::fprintf(stderr, "  move %d %s: %d/%d %s fs %.0f parts %d beams %d axes %d goes %d room %d\n", id % 128, p.inst->name, q, e.size(), m.instrument().name, m.fs(), m.parts(),
                       m.beamBands(), m.dipoleAxes() != nullptr, m.wentTo() != nullptr, e.mainRoom() != nullptr);
        }
      });
  // Two lead singers' vibratos find each other on some of the notes they hold together (JazzSinger::meet,
  // VibratoWheel.md 7).
  {
    std::vector<JazzSinger*> leads;
    for (auto& [id, p] : parts)
    {
      if (p.singer) leads.push_back(p.singer.get());
      for (auto& h : p.harmony) leads.push_back(h.get());  // (a harmony singer's with the lead's: held together)
    }
    // (the singers hear each other: the balance, the roles, the tuning from the lowest voice up: JazzSinger::together)
    if (const int tunedNow = JazzSinger::together(leads)) say(stderr, "  (%zu singers hear each other: %d notes tuned to the voices under them)\n", leads.size(), tunedNow);
    int met = 0;
    for (size_t a = 0; a < leads.size(); ++a)
      for (size_t b = a + 1; b < leads.size(); ++b) met += JazzSinger::meet(*leads[a], *leads[b], streamSeed(Stream::kLeadsMeet, uint32_t(a), uint32_t(b)));
    if (met) say(stderr, "  (the lead singers' vibratos meet on %d of the notes they hold together)\n", met);
    // (a quartet's vibrato eased on the notes it holds together: JazzSinger::blend)
    if (const int eased = JazzSinger::blend(leads)) say(stderr, "  (%zu singers in harmony: the vibrato eased on %d notes they hold together, the top voice's least)\n", leads.size(), eased);
  }
  // The band's own noise on its stage (src/bandlife.h): bluegrass.
  struct LifeSeat { std::unique_ptr<BandPerson> who; std::unique_ptr<Calibration> cal; std::unique_ptr<Ensemble> ens; std::vector<float> l, r; };
  std::vector<LifeSeat> life;
  const double kLife = knob("PJ_BAND_LIFE", 1);
  if (bluegrass && kLife > 0 && !song.tempo.empty() && song.div > 0) {
    std::vector<LifeNote> ln;
    int pg[16] = {}, vol[16];
    std::fill(vol, vol + 16, 100);
    double lastBeat = 0;
    auto beatOf = [&](double t) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= t) ++k;
      return song.tempo[k].beat + (t - song.tempo[k].t) / song.tempo[k].len;
    };
    auto timeOf = [&](double b) {
      size_t k = 0;
      while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
      return song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
    };
    for (const Event& e : song.ev) {
      const int ch = e.status & 15;
      if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
      if ((e.status & 0xf0) == 0xb0 && e.a == 7) vol[ch] = e.b;
      if ((e.status & 0xf0) != 0x90 || e.b == 0 || e.skip) continue;
      const double b = e.tick > 0 ? double(e.tick) / song.div : beatOf(e.t);
      ln.push_back({e.t, b, ch, e.a, pg[ch], float(e.b * vol[ch])});
      lastBeat = std::max(lastBeat, b);
    }
    std::vector<double> bt;
    for (int b = 0; b <= int(lastBeat) + 8; ++b) bt.push_back(timeOf(b));
    std::vector<double> bars;  // where each bar begins, the file's changes of meter followed
    {
      std::vector<std::pair<uint64_t, long>> mt = song.meters;
      std::stable_sort(mt.begin(), mt.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
      size_t k = 0;
      double len = 4;
      for (double b = 0; b <= lastBeat + 1e-6; b += len) {
        while (k < mt.size() && double(mt[k].first) / song.div <= b + 1e-6) len = std::max(0.25, double(mt[k++].second) / song.div);
        bars.push_back(b);
      }
      bars.push_back(bars.back() + len);
    }
    const LifePlan lp = planBandLife(ln, bt, bars, tuneFrom >= 0 ? tuneFrom : 0, freePlan);
    if (!lp.summary.empty()) std::fprintf(stderr, "  (the band on its stage: %s)\n", lp.summary.c_str());
    if (!lp.ev.empty()) {
      static const double kPlace[4] = {-0.9, 0.9, -0.3, 0.4};  // (m across the stage)
      const Instrument* stand = findInstrument("woodblock");
      for (int w = 0; stand && w < 4; ++w) {
        LifeSeat q;
        q.who.reset(new BandPerson(w, lp.ev, kRate, startT));
        q.cal.reset(new Calibration());
        q.ens.reset(new Ensemble({{stand, q.cal.get(), kPlace[w]}}, false, room));
        BandPerson* bp = q.who.get();
        q.ens->setFeed(0, [bp](float* out, int n) { bp->render(out, n); });
        q.l.assign(kBlock, 0.0f);
        q.r.assign(kBlock, 0.0f);
        life.push_back(std::move(q));
      }
    }
  }
  // Pads and synth strings give their low end to a bass sounding under them, as an arranger or a mixer has them: where a bass part
  // (GM 33-40, the contrabass, the bass lead) has a note under the lowest key held, and in its rests shorter than a bar. In an
  // exposed place the whole of it is there again within about a second. PJ_PAD_UNDER=0: always the whole, as before.
  std::vector<std::pair<double, double>> bassUnder[16];
  if (static const double kUnder = knob("PJ_PAD_UNDER", 1); kUnder > 0) {
    struct Sound { double t, end; int key; };
    std::vector<Sound> pads[16], bass;
    int prog[16] = {};
    std::map<int, Sound> open;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (ch == 9 || (kind != 0x90 && kind != 0x80) || e.skip) continue;
      const int pg = prog[ch], id = ch * 128 + e.a;
      if (auto it = open.find(id); it != open.end()) {
        it->second.end = e.t;
        const bool low = (pg >= 32 && pg <= 39) || pg == 43 || pg == 87;
        (low ? bass : pads[ch]).push_back(it->second);
        open.erase(it);
      }
      const bool low = (pg >= 32 && pg <= 39) || pg == 43 || pg == 87;
      const bool held = pg == 50 || pg == 51 || pg == 88 || pg == 89 || pg == 90 || pg == 95;
      if (kind == 0x90 && e.b > 0 && (low || held)) open[id] = {e.t, e.t, e.a};
    }
    const double quarter = song.tempo.empty() ? 0.5 : song.tempo[song.tempo.size() / 2].len;
    const double bar = quarter * (song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0);
    std::sort(bass.begin(), bass.end(), [](const Sound& a, const Sound& b) { return a.t < b.t; });
    for (int ch = 0; ch < 16; ++ch) {
      if (pads[ch].empty()) continue;
      std::sort(pads[ch].begin(), pads[ch].end(), [](const Sound& a, const Sound& b) { return a.t < b.t; });
      double longest = 0;
      for (const Sound& p : pads[ch]) longest = std::max(longest, p.end - p.t);
      size_t from = 0;
      for (const Sound& b : bass) {
        while (from < pads[ch].size() && pads[ch][from].t < b.t - longest) ++from;
        int lowest = 128;
        for (size_t k = from; k < pads[ch].size() && pads[ch][k].t < b.end; ++k)
          if (pads[ch][k].end > b.t) lowest = std::min(lowest, pads[ch][k].key);
        if (lowest == 128 || b.key >= lowest) continue;
        auto& u = bassUnder[ch];
        if (!u.empty() && b.t - u.back().second < bar) u.back().second = std::max(u.back().second, b.end);
        else u.push_back({b.t, b.end});
      }
      if (!bassUnder[ch].empty()) std::fprintf(stderr, "  (channel %d: its low end left to the bass under it, %zu stretches)\n", ch + 1, bassUnder[ch].size());
    }
  }
  // (PJ_LINE_FILE: every line "channel(1..16) seconds level": the parts' levels given by hand, in
  // place of the director's; to measure how a part follows a line, and to draw one)
  bool lineGiven[16] = {};
  if (const char* lf = std::getenv("PJ_LINE_FILE")) {
    if (FILE* f = std::fopen(lf, "r")) {
      int ch;
      double t, lv;
      while (std::fscanf(f, "%d %lf %lf", &ch, &t, &lv) == 3)
        if (ch >= 1 && ch <= 16) {
          if (!lineGiven[ch - 1]) dirLevel[ch - 1].clear();
          lineGiven[ch - 1] = true;
          dirLevel[ch - 1].push_back({t, float(lv)});
        }
      std::fclose(f);
    }
  }
  if (const char* lf = std::getenv("PJ_LINE_SECS"))  // (every level in force, by the second)
    if (FILE* f = std::fopen(lf, "w")) {
      for (int ch = 0; ch < 16; ++ch)
        for (const auto& [t, lv] : dirLevel[ch]) std::fprintf(f, "%d %.3f %.4f\n", ch + 1, t, lv);
      std::fclose(f);
    }
  auto renderSong = [&]() {
    std::vector<float> l(kBlock), r(kBlock);
    size_t next = 0, tk = 0, ahead = 0;
    int heldAll = 0;
    double lastOn = -1e9;
    std::map<int, int> heldNote;  // channel * 128 + key -> times down (not the drums)
    size_t dirAt[16] = {};       // where each channel's level curve is
    size_t ownAt[16] = {};       // ... and its players' own long-note shapes
    int lineKey[16];             // (the volume lines: the last key struck on each channel)
    std::fill(lineKey, lineKey + 16, -1);
    const size_t winBlocks = size_t(0.5 * kRate) / kBlock;
    size_t winAt = 0;
    double winE = 0, lastWinE = -1;
    bool rungOut = false;
    double shoutLift = 0;  // (0 .. 1: how far the drummer has leaned in)
    std::vector<std::pair<double, double>> hornShouts;  // (s: where single horns shout together)
    if (drumsGain != 1) {
      int prog[16] = {};
      std::map<int, double> open;
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0, id = ch * 128 + e.a;
        if (kind == 0xc0) prog[ch] = e.a;
        if (kind == 0x90 && e.b > 0 && e.shout && prog[ch] != 61) open[id] = e.t;
        else if (kind == 0x80 || (kind == 0x90 && e.b == 0))
          if (auto o = open.find(id); o != open.end()) {
            if (!hornShouts.empty() && o->second < hornShouts.back().second + 0.1) hornShouts.back().second = std::max(hornShouts.back().second, e.t);
            else hornShouts.push_back({o->second, e.t});
            open.erase(o);
          }
      }
    }
    for (size_t n = 0; n < framesMax; n += kBlock) {
      if (n >= frames && rungOut) {
        total.store(n, std::memory_order_release);
        break;
      }
      const double now = (n + kBlock) / double(kRate) + startT;
      lineNow = now;
      {  // the beat, for those who keep time with it
        while (tk + 1 < song.tempo.size() && song.tempo[tk + 1].t <= now) ++tk;
        SongClock& c = SongClock::get();
        c.valid = !song.tempo.empty();
        c.now = now;
        c.playing = true;
        if (c.valid) {
          c.beatLen = song.tempo[tk].len;
          c.beat = song.tempo[tk].beat + (now - song.tempo[tk].t) / song.tempo[tk].len;
        }
        // The band's silences: what sounds now, what was last begun, what comes next.
        while (ahead < song.ev.size() && (song.ev[ahead].t < now || (song.ev[ahead].status & 0xf0) != 0x90 || song.ev[ahead].b == 0)) ++ahead;
        const double toNext = ahead < song.ev.size() ? song.ev[ahead].t - now : 1e9;
        c.pause = heldAll <= 0 && now - lastOn > 2 * c.beatLen && toNext > c.beatLen;
      }
      // The director's level for each part, block by block (as a file's own expression would
      // come: the breath, the bow's speed); the organs keep their plans' own.
      // (and the winds' and strings' players' own long-note shapes added: ownLevel)
      for (auto& [id, p] : parts) {
          const int ch = id / 128;
          p.breathLed = false;
          const bool lvOn = (dir.acts || dir.self || dir.lines || lineGiven[ch]) && !dirLevel[ch].empty(), ownOn = !ownLevel[ch].empty();
          if (chArm[ch]) {  // (CC 2 the arm itself: the file's line, as played; no director's on top)
            p.dirGain = 1;
            continue;
          }
          // (The ride's rise is taken at once, its fall through the body: a player gives a sforzando's or an accent's
          // air or bite with the attack itself, the tongue's release, the bow's catch, and lets it go through the body.
          // A rise through the same lag as a fall (PJ_LINE_BODY, 50 ms) reached the breath's peak 40-60 ms after the
          // note had begun, the flute's 20 ms; PJ_LINE_RISE (0.01 s) the rise's own. Sforzando.md, step 2.)
          static const double kRise = knob("PJ_LINE_RISE", 0.01);
          const auto rideK = [](bool up, double dt, double body) {
            return 1 - std::exp(-2 * dt / std::max(1e-3, up ? std::min(body, kRise) : body));
          };
          if (dir.rideLined[ch] && holdsTone(*p.inst) && !p.plan && !p.hplan && !brassSectionInstrument(*p.inst)) {
            // (the file's own ride, a fader until now: its slow part in the breath or the bow as well, the fader's
            // own gain unchanged: only the colour is new; about 100, the usual)
            static const double kBody = knob("PJ_LINE_BODY", 0.05);
            // (a bowed part plays the ride itself (BowPlayer::setLevelRide, PJ_BOW_RIDE): its keys at the ridden level, its bow
            // following it through a held note, its own change of level given back; the fader as it was. Not the breath's
            // small share below: that left a pianissimo bowed as a forte, turned down)
            static const bool kBowRide = knob("PJ_BOW_RIDE", 0.6) > 0;
            const std::string nm = p.inst->name;
            if (kBowRide && (bowedBass(*p.inst) || nm == "strings" || nm == "slow-strings" || nm == "tremolo-strings" || nm == "pizzicato-strings")) {
              const double dt = double(kBlock) / kRate, want = std::clamp(40 * std::log10(std::max(0.02, exprAt(ch) * 127 / 100.0)), -40.0, 6.0) / 20;
              if (p.lineA < -1e8) p.lineA = p.lineB = want;
              const double k = rideK(want > p.lineA, dt, kBody);
              p.lineA += k * (want - p.lineA);
              p.lineB += k * (p.lineA - p.lineB);
              // (the bow's support at piano, as a wind's: under the usual level the bow plays PJ_BOW_SUPPORT (0.85) of
              // the ride's fall, its own change of level given back by the model's gain (BowPlayer::setLevelRide):
              // "it could also be needed for strings to have more support" (the owner, 2026-12-14))
              static const double kBowSupport = knob("PJ_BOW_SUPPORT", 0.85);
              p.ens->all(&Performer::setLevelRide, 20 * (p.lineB < 0 ? kBowSupport * p.lineB : p.lineB));
              p.ens->all(&Performer::setBreath, pressed(ch)), p.breathLed = true;
              p.dirGain = 1;
              continue;
            }
            const double dt = double(kBlock) / kRate, want = 0.5 + std::clamp(40 * std::log10(std::max(0.02, exprAt(ch) * 127 / 100.0)) / 20, -0.4, 0.3);
            if (p.lineA < -1e8) p.lineA = p.lineB = want;
            const double k = rideK(want > p.lineA, dt, kBody);
            p.lineA += k * (want - p.lineA);
            p.lineB += k * (p.lineA - p.lineB);
            // (A player's support at piano: under the middle the breath follows the ride's fall by PJ_LINE_SUPPORT (0.6)
            // of it, the gain giving the rest, the level as the fader's. The whole fall in the breath played the file's
            // piano (CC 11 at 47: the breath's floor) starved, "low on air" (the owner, 2026-12-14, Beethoven's First,
            // II, its sforzandi falling there at once).)
            // (The flutes' less, PJ_LINE_SUPPORT_FLUTE (0.85): an edge tone's jet, a duct's, a rim's; with 0.6 the
            // flute alone went 1.2 dB louder at the same ride, its gain not giving back all its breath's level, and
            // heard: "it feels like flute is getting a lot more volume" (the owner, 2026-12-14); the piccolo's
            // sforzando is jet speed, not volume (Sforzando.md).)
            // (The reeds' more, single and double (clarinets, saxophones, oboes, bassoons), PJ_LINE_SUPPORT_REED (0.5):
            // the owner, 2026-12-14.)
            static const double kSupport = knob("PJ_LINE_SUPPORT", 0.6), kSupportFlute = knob("PJ_LINE_SUPPORT_FLUTE", 0.85),
                                kSupportReed = knob("PJ_LINE_SUPPORT_REED", 0.5);
            const Kind fk = p.inst->kind;
            const bool reed = fk == Kind::kDoubleReed || fk == Kind::kReed;
            const double sup = fk == Kind::kFlute || fk == Kind::kDuct || fk == Kind::kEndBlown ? kSupportFlute : reed ? kSupportReed : kSupport;
            const double lvB = p.lineB < 0.5 ? 0.5 + sup * (p.lineB - 0.5) : p.lineB;
            const LineMeans m = lineMeans(*p.inst, lvB, lineKey[ch]);
            if (synthHolds(*p.inst))  // (its filter by the whole ride: src/lead.cc, PJ_RIDE_CUT)
              p.ens->all(&Performer::setLevelRide, std::clamp(40 * std::log10(std::max(0.02, exprAt(ch) * 127 / 100.0)), -40.0, 6.0));
            static const double kDb = knob("PJ_LINE_UNITDB", 20);
            p.ens->all(&Performer::setBreath, m.breath + pressed(ch)), p.breathLed = true;
            const double g = m.gainDb - kDb * (lvB - 0.5);
            p.lineGain += (g - p.lineGain) * (p.lineGain < -1e8 ? 1 : 1 - std::exp(-dt / 0.012));
            p.dirGain = float(fastPow(10.0, p.lineGain / 20));
            continue;
          }
          if (ch == 9 || p.plan || p.hplan || (!lvOn && !ownOn)) continue;
          double lv = 0.5;
          if (lvOn) {
            static const double kLead = linesOn() ? knob("PJ_LINE_BODY", 0.05) : 0.0;
            const double at = now + (dir.lined[ch] || lineGiven[ch] ? kLead : 0.0);
            const auto& c = dirLevel[ch];
            size_t& k = dirAt[ch];
            while (k + 1 < c.size() && c[k + 1].first <= at) ++k;
            lv = c[k].second;
            if (k + 1 < c.size() && at > c[k].first)
              lv += (c[k + 1].second - lv) * (at - c[k].first) / std::max(1e-9, c[k + 1].first - c[k].first);
          }
          double own = 0;
          if (ownOn) {
            const auto& c = ownLevel[ch];
            size_t& k = ownAt[ch];
            while (k + 1 < c.size() && c[k + 1].first <= now) ++k;
            double d = now < c[0].first ? 0.0 : c[k].second;
            if (now >= c[0].first && k + 1 < c.size() && now > c[k].first)
              d += (c[k + 1].second - d) * (now - c[k].first) / std::max(1e-9, c[k + 1].first - c[k].first);
            own = d;
          }
          if (linesOn() && (dir.lined[ch] || lineGiven[ch]) && holdsTone(*p.inst)) {
            // The volume line through a body: the level cannot jump (a critically damped lag, PJ_LINE_BODY
            // s, led by as much: it arrives on time), then the instrument's own means.
            static const double kBody = knob("PJ_LINE_BODY", 0.05);
            // (a floating part's hairpins deeper: PJ_HAIRPIN_DEPTH x the line's swing at the full share)
            static const double kHairDepth = knob("PJ_HAIRPIN_DEPTH", 1.5);
            const double deep = 1 + (kHairDepth - 1) * p.hairpinShare;
            const double dt = double(kBlock) / kRate, want = 0.5 + deep * (lv - 0.5) + own;
            if (p.lineA < -1e8) p.lineA = p.lineB = want;
            const double k = 1 - std::exp(-2 * dt / std::max(1e-3, kBody));
            p.lineA += k * (want - p.lineA);
            p.lineB += k * (p.lineA - p.lineB);
            const LineMeans m = lineMeans(*p.inst, p.lineB, lineKey[ch]);
            p.ens->all(&Performer::setBreath, m.breath + pressed(ch)), p.breathLed = true;
            p.lineGain += (m.gainDb - p.lineGain) * (p.lineGain < -1e8 ? 1 : 1 - std::exp(-dt / 0.012));
            // (an accent is an attack: it dies on the line inside the note)
            p.lineAcc *= std::exp(-dt / 0.15);
            p.lineAccNow += (1 - std::exp(-dt / 0.008)) * (p.lineAcc - p.lineAccNow);
            p.dirGain = float(fastPow(10.0, (p.lineGain + p.lineAccNow) / 20));
            continue;
          }
          // (the player's own shape moves the breath a little, PJ_OWN_BREATH 0.4 of it: a reed's or a
          // brass player's level follows the breath strongly; the rest is heard as its loudness)
          static const double kOwnBreath = knob("PJ_OWN_BREATH", 0.4);
          // (not a clavi's: its breath is the fingers' pressing, which bends its strings)
          if (std::strncmp(p.inst->name, "clavi", 5) != 0)
            p.ens->all(&Performer::setBreath, windBreathShare(p.inst->name) * (lv - 0.5 + kOwnBreath * own) + pressed(ch)), p.breathLed = true;
          lv += own;
          // (A wind's breath moves its level only a little (the flute: ~4 dB over its whole
          // range, the tone changing more); the director's dynamics and its note-by-note speech
          // are heard as the player's loudness too: PJ_DIRECTOR_WINDDB (16) dB per unit of level.)
          static const double kWindDb = knob("PJ_DIRECTOR_WINDDB", 16);
          const Instrument& wi = *p.inst;
          if ((wi.kind == Kind::kFlute || wi.kind == Kind::kDuct || wi.kind == Kind::kEndBlown || wi.reed() || wi.lip()) &&
              std::strcmp(wi.family, "bagpipe") != 0)
            // (the horn turns its bell with the dynamics, src/hornplayer.cc: ~20 dB per unit of
            // level by itself, measured pp .. ff 16 dB; no gain on top, or its line doubles)
            p.dirGain = std::strcmp(wi.name, "horn") == 0 && knob("PJ_BELLTURN", 1) > 0 ? 1.0f : float(fastPow(10.0, kWindDb * (lv - 0.5) / 20));
        }
      // A Tonewheel's planned Rotary nudges: in the middle of a long note, where no event comes, so
      // by the clock (their ticks turned to seconds by the tempo map).
      for (auto& [id, p] : parts) {
        if (!p.hplan) continue;
          while (p.boostNext < p.hplan->rotaryBoost.size()) {
            const double b = double(p.hplan->rotaryBoost[p.boostNext].first) / song.div;
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
            const double at = song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
            if (at > now) break;
            if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setRotaryBoost(p.hplan->rotaryBoost[p.boostNext].second);
            ++p.boostNext;
          }
          while (p.thinNext < p.hplan->thin.size()) {  // (a trill's thinned registration, by the clock)
            const double b = double(p.hplan->thin[p.thinNext].first) / song.div;
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
            const double at = song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
            if (at > now) break;
            if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setThin(p.hplan->thin[p.thinNext].second);
            ++p.thinNext;
          }
          // (the tick's time by the tempo map)
          auto when = [&](long tick) {
            const double b = double(tick) / song.div;
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
            return song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
          };
          auto* hpl = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0));
          // The re-registrations (inside a held final chord too, no event to carry them).
          while (p.regNext < p.hplan->upperChanges.size() && when(p.hplan->upperChanges[p.regNext].first) <= now) {
            if (hpl)
              hpl->setUpper(p.hplan->upperChanges[p.regNext].second, p.hplan->lowerExtra, p.hplan->clarity,
                            p.regNext < p.hplan->upperInstant.size() && p.hplan->upperInstant[p.regNext], p.hplan->lowerShape);
            ++p.regNext;
          }
          // The run switch.
          while (p.runNext < p.hplan->run.size() && when(p.hplan->run[p.runNext].first) <= now) {
            if (hpl) hpl->setRun(p.hplan->run[p.runNext].second);
            ++p.runNext;
          }
          // The expression pedal's planned shape: linear between its points (1 before the first).
          if (hpl && !p.hplan->swell.empty()) {
            const auto& sw = p.hplan->swell;
            while (p.swellNext < sw.size() && when(sw[p.swellNext].first) <= now) ++p.swellNext;
            double f = 1;
            if (p.swellNext >= sw.size()) f = sw.back().second;
            else if (p.swellNext > 0) {
              const double a = when(sw[p.swellNext - 1].first), b = when(sw[p.swellNext].first);
              const double x = b > a ? (now - a) / (b - a) : 1;
              f = sw[p.swellNext - 1].second + (sw[p.swellNext].second - sw[p.swellNext - 1].second) * std::clamp(x, 0.0, 1.0);
            }
            hpl->setExprShape(f);
          }
          // Notes let go early (the percussion re-armed for the next).
          for (size_t r = 0; r < p.hrel.size();) {
            if (when(p.hrel[r].first) > now) { ++r; continue; }
            auto k = p.tonewheelDiv.find(p.hrel[r].second);
            if (k != p.tonewheelDiv.end()) {
              if (hpl) hpl->noteOffManual(k->second, p.hrel[r].second & 127);
              p.tonewheelDiv.erase(k);
            }
            p.hrel.erase(p.hrel.begin() + r);
          }
          // The glissandos' keys.
          while (p.hxNext < p.hx.size() && when(std::get<0>(p.hx[p.hxNext])) <= now) {
            const auto& [tk, on, key, vel, div] = p.hx[p.hxNext];
            if (hpl) {
              CompassScope compassScope(&p.ens->compass());
              if (on) hpl->noteOnManual(div, key, vel), p.ens->keyed_ = true;  // (its leak and hum from here on: src/instrument.h silentBeforeKey)
              else hpl->noteOffManual(div, key);
            }
            ++p.hxNext;
          }
          // (... and its speed changes by the clock too: a flick ends inside a held chord, with no
          // event to carry it)
          while (p.rotaryNext < p.hplan->rotary.size()) {
            const double b = double(p.hplan->rotary[p.rotaryNext].first) / song.div;
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].beat <= b) ++k;
            const double at = song.tempo.empty() ? b * 0.5 : song.tempo[k].t + (b - song.tempo[k].beat) * song.tempo[k].len;
            if (at > now) break;
            if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setRotary(p.hplan->rotary[p.rotaryNext].second ? 2 : 1);
            ++p.rotaryNext;
          }
      }
      // The wheels and mod wheels where their lines are now (before the block's notes: a bend set for a note is there with it).
      if (kLinesOn)
        for (int ch = 0; ch < 16; ++ch) {
          if (!wheelLine[ch].empty())
            if (const double w = wheelLine[ch].at(now); w != wheelNow[ch]) wheelNow[ch] = w, sendWheel(ch);
          if (!modLine[ch].empty())
            if (const double w = modLine[ch].at(now); w != modNow[ch]) modNow[ch] = w, sendMod(ch, w);
          if ((exprSwell[ch] || exprBlown[ch]) && !exprLine[ch].empty())
            if (const double x = exprLine[ch].at(now); x != swellNow[ch]) swellNow[ch] = x, sendSwell(ch, x);
          if (!pressLine[ch].empty())
            if (const double x = pressLine[ch].at(now); x != pressNow[ch]) pressNow[ch] = x, sendPressure(ch, x);
          if (armSeen[ch])
            if (const double x = armLine[ch].at(now); x != armNow[ch]) armNow[ch] = x, sendArm(ch, x);
          if (kSoundCtl && !cutLine[ch].empty())
            if (const double x = cutLine[ch].at(now); x != cutNow[ch]) cutNow[ch] = x, sendSound(ch, 74, x);
          if (kSoundCtl && !resLine[ch].empty())
            if (const double x = resLine[ch].at(now); x != resNow[ch]) resNow[ch] = x, sendSound(ch, 71, x);
        }
      for (; next < song.ev.size() && song.ev[next].t < now; ++next) {
        const Event& e = song.ev[next];
        const int ch = e.status & 15, kind = e.status & 0xf0;
        // A Tonewheel's planned Rotary: its speed changes from their tick on.
        for (auto& [id, p] : parts)
          if (p.hplan)
            while (p.rotaryNext < p.hplan->rotary.size() && p.hplan->rotary[p.rotaryNext].first <= long(e.tick)) {
              if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setRotary(p.hplan->rotary[p.rotaryNext].second ? 2 : 1);
              ++p.rotaryNext;
            }
        for (auto& [id, p] : parts)
          if (p.hplan)
            while (p.percNext < p.hplan->percussion.size() && p.hplan->percussion[p.percNext].first <= long(e.tick)) {
              if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setPercussion(p.hplan->percussion[p.percNext].second);
              ++p.percNext;
            }
        for (auto& [id, p] : parts)
          if (p.hplan)
            while (p.lvibNext < p.hplan->lowerVib.size() && p.hplan->lowerVib[p.lvibNext].first <= long(e.tick)) {
              if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setLowerVibrato(p.hplan->lowerVib[p.lvibNext].second);
              ++p.lvibNext;
            }
        for (auto& [id, p] : parts)
          if (p.hplan)
            while (p.regNext < p.hplan->upperChanges.size() && p.hplan->upperChanges[p.regNext].first <= long(e.tick)) {
              if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0)))
                hp->setUpper(p.hplan->upperChanges[p.regNext].second, p.hplan->lowerExtra, p.hplan->clarity,
                             p.regNext < p.hplan->upperInstant.size() && p.hplan->upperInstant[p.regNext], p.hplan->lowerShape);
              ++p.regNext;
            }
        // An organ's plan: its registrations and manuals from their bar on (before a note at the same tick).
        for (auto& [id, p] : parts)
          if (p.plan)
            while (p.planNext < p.plan->changes.size() && p.plan->changes[p.planNext].tick <= long(e.tick)) {
              const OrganPlanChange& c = p.plan->changes[p.planNext++];
              if (auto* op = dynamic_cast<OrganPlayer*>(&p.ens->player(0))) {
                // (PJ_ORGAN_TREM: the tremulants drawn with every registration of the plan: sw, pos or both;
                // the plan itself draws none)
                static const std::string kTrem = std::getenv("PJ_ORGAN_TREM") ? std::getenv("PJ_ORGAN_TREM") : "";
                std::string reg = c.registration;
                if (kTrem == "sw" || kTrem == "both" || kTrem == "1") reg += ",tremsw";
                if (kTrem == "pos" || kTrem == "both") reg += ",trempos";
                op->setRegistration(reg);
                op->setSwellOpening(c.swell);
                keysVideoRegistration(e.t - startT, reg), keysVideoSwell(e.t - startT, c.swell);  // (-out_mp4's console)
              }
              for (auto& [t, d] : c.manuals) p.manualOf[t] = d;
            }
        for (auto& [id, p] : parts)
          while (p.tremNext < p.trem.size() && p.trem[p.tremNext].tick <= long(e.tick)) {
            if (auto* op = dynamic_cast<OrganPlayer*>(&p.ens->player(0))) op->setTremRates(p.trem[p.tremNext].sw, p.trem[p.tremNext].pos);
            ++p.tremNext;
          }
        if (e.skip) continue;
        if (kind == 0x90 && e.b > 0) {
          lastOn = e.t;
          if (ch != 9) SongClock::get().lastOn[e.a & 127] = e.t;
          if (ch != 9) { ++heldNote[ch * 128 + e.a]; ++heldAll; }
        } else if ((kind == 0x80 || kind == 0x90) && ch != 9) {
          auto h = heldNote.find(ch * 128 + e.a);
          if (h != heldNote.end() && h->second > 0) { --h->second; --heldAll; }
        }
        if (kind == 0xc0) prog[ch] = e.a;
        else if (kind == 0x90 && e.b > 0) {
          int pk;
          const int id = partOf(ch, e.a, &pk);
          auto it = parts.find(id);
          if (id < 0 || it == parts.end()) continue;
          {
            auto o = noteOwner.find(ch * 128 + e.a);
            if (o != noteOwner.end() && o->second == id && it->second.ens && it->second.ens->countsKeys()) ++extraOns[ch * 128 + e.a];
            else extraOns.erase(ch * 128 + e.a);
          }
          noteOwner[ch * 128 + e.a] = id;
          // (the file's keys are sounding pitches, and so are the ensemble's: a transposing
          // instrument's `transpose` is between its written notes and these, not added here)
          heldKey[ch * 128 + e.a] = pk;
          lineKey[ch] = pk;
          if (ch != 9)
            band.on(ch, e.a, heldKey[ch * 128 + e.a], e.b, bandFamily(it->second.inst->family, it->second.inst->name), byEar(it->second),
                    std::strcmp(it->second.inst->name, "koto") == 0, pianoKeyCents(*it->second.inst, heldKey[ch * 128 + e.a]), it->second.inst->name);
          if (it->second.plan) {  // (an organ by its plan: the note on its track's division)
            Part& op = it->second;
            const int line = ch * 1000 + e.track;
            const int div = op.manualOf.count(line) ? op.manualOf[line] : 0;
            // (A manual's key beyond its C2..C7 is played octaves in, as every other instrument's.
            // PJ_ORGAN_FOLD 0: silent, as before.)
            static const bool kFold = knob("PJ_ORGAN_FOLD", 1) > 0;
            int key = pk;
            if (kFold && div != 3) {
              while (key < OrganModel::kLo) key += 12;
              while (key > OrganModel::kHi) key -= 12;
            }
            // The Pedal's octave (the owner, 2026-12-04: "raise if needed"): a pedal track written under the
            // Pedal's C2 (BWV 549's spans 24..48) is the 16' stops' sounding pitch, so the whole track is
            // raised an octave, once for the piece; a track that fits stays. A key still over G4 after it
            // plays an octave down (reported). PJ_ORGAN_PEDALUP 0: as before (the keys under C2 silent).
            static const bool kPedalUp = knob("PJ_ORGAN_PEDALUP", 1) > 0;
            int asked = pk;  // (the key as the piece means it: the pedal track's raise is no fold)
            if (kPedalUp && div == 3) {
              auto pu = op.pedalUp.find(line);
              if (pu == op.pedalUp.end()) {
                int lo = 128;
                for (const Event& f : song.ev) {
                  if (f.skip || (f.status & 0xf0) != 0x90 || f.b == 0 || (f.status & 15) != ch || f.track != e.track) continue;
                  int fp = f.a;
                  if (partOf(ch, f.a, &fp) == id) lo = std::min(lo, fp);
                }
                pu = op.pedalUp.emplace(line, lo < OrganModel::kLo ? 12 : 0).first;
                if (pu->second) std::fprintf(stderr, "  organ: the pedal track (channel %d) raised an octave: its lowest key %d under the Pedal's C2\n", ch + 1, lo);
              }
              key += pu->second;
              while (key > OrganModel::kPedalHi && key - 12 >= OrganModel::kLo) key -= 12;
              asked += pu->second;
            }
            if (auto* pl = dynamic_cast<OrganPlayer*>(&op.ens->player(0))) {
              auto old = op.organKey.find(ch * 128 + e.a);
              if (old != op.organKey.end()) pl->noteOffManual(old->second.first, old->second.second);
              // (jyrki-heuristic: what the score has sounding a moment after this key)
              if (const double ahead = organTuningLookAhead(); ahead > 0) {
                bool on[128] = {};
                for (const auto& [k, dk] : op.organKey) on[dk.second & 127] = true;
                on[key & 127] = true;
                for (size_t q = next + 1; q < song.ev.size() && song.ev[q].t <= e.t + ahead; ++q) {
                  const Event& f = song.ev[q];
                  const int fk = f.status & 0xf0, fc = f.status & 15;
                  if (f.skip || (fk != 0x80 && fk != 0x90)) continue;
                  int fp = f.a;
                  if (fc == 9 || partOf(fc, f.a, &fp) != id) continue;
                  on[fp & 127] = fk == 0x90 && f.b > 0;
                }
                int keys[64], nk = 0;
                for (int m = 0; m < 128 && nk < 64; ++m)
                  if (on[m]) keys[nk++] = m;
                pl->lookAhead(keys, nk);
              }
              CompassScope compassScope(&op.ens->compass());
              if (key != asked) compassNote(Compass::kFolded, asked, OrganModel::kLo, div == 3 ? OrganModel::kPedalHi : OrganModel::kHi, key);
              pl->noteOnManual(div, key, e.touch);
              op.organKey[ch * 128 + e.a] = {div, key};
              keysVideoOrganNote(e.t - startT, ch, e.a, key, e.b, e.track, div);
            }
            ++op.played;
            continue;
          }
          if (it->second.hplan) {  // (a Tonewheel by its plan: the note on its division)
            Part& hp = it->second;
            auto d = hp.hplan->division.find({ch * 128 + e.a, long(e.tick)});
            const int div = d != hp.hplan->division.end() ? d->second : TonewheelModel::kUpper;
            if (auto* pl = dynamic_cast<TonewheelPlayer*>(&hp.ens->player(0))) {
              auto old = hp.tonewheelDiv.find(ch * 128 + e.a);
              if (old != hp.tonewheelDiv.end()) pl->noteOffManual(old->second, e.a);
              auto tv = hp.hplan->velocity.find({ch * 128 + e.a, long(e.tick)});  // (a trill's rising touch)
              CompassScope compassScope(&hp.ens->compass());
              pl->noteOnManual(div, e.a, tv != hp.hplan->velocity.end() ? tv->second : e.b);
              keysVideoNoteOn(e.t - startT, ch, e.a, e.a, e.b, e.track, div == TonewheelModel::kPedal ? 1 : div == TonewheelModel::kLower ? 2 : 0, false);
              keysVideoHeldNote(e.t - startT, it->first, e.a, e.a + 256 * (div == TonewheelModel::kPedal ? 2 : div == TonewheelModel::kLower ? 1 : 0), e.b);  // (its console: src/leslietile.cc)
              hp.ens->keyed_ = true;  // (its leak and hum from here on: src/instrument.h silentBeforeKey)
              hp.tonewheelDiv[ch * 128 + e.a] = div;
              auto rl = hp.hplan->release.find({ch * 128 + e.a, long(e.tick)});  // (to be let go early)
              if (rl != hp.hplan->release.end()) hp.hrel.push_back({rl->second, ch * 128 + e.a});
            }
            ++hp.played;
            continue;
          }
          if (it->second.singer) { ++it->second.played; continue; }  // (sung from the part read ahead)
          if (e.cue >= 0 && e.cue < int(dir.cues.size()) && (dir.acts || dir.self || dir.vib || e.cue >= ownCueFrom))
          {
            Cue& dc = dir.cues[e.cue];
            if (fallsTogether(*it->second.inst))  // (its fall at a phrase's end, timed: Ensemble::brassRender, ReedPlayer::render)
              dc.v[kCueFall] = dc.v[kCuePhraseEnd] > 0.5f || dc.v[kCueFall] > 0
                                   ? float(fallTime(song.ev, size_t(&e - song.ev.data()), bendRange.cents[ch] >= 0 ? bendRange.cents[ch] : 200.0,
                                                    brassSectionInstrument(*it->second.inst) && noteLeadsApplied() ? noteLead(*it->second.inst) : 0.0))
                                   : 0.0f;
            dc.v[kCueDoit] = dc.v[kCueFall] < 0 ? float(doitHeight(dc, e.tick, -dc.v[kCueFall])) : 0.0f;
            dc.v[kCueFall] = std::fabs(dc.v[kCueFall]);
            if (brassSectionInstrument(*it->second.inst)) dc.v[kCueSlide] = ripsInto(e.tick) ? 0.15f : 0.0f;
            it->second.ens->direct(dc);
            // (the accent's own level, PJ_LINE_ACCENT dB for a whole one; a slurred note leans by half)
            static const double kAcc = knob("PJ_LINE_ACCENT", 3.0);
            const Cue& c = dir.cues[e.cue];
            it->second.lineAcc = kAcc * std::max(0.0f, c.v[kCueAccent]) * (c.v[kCueJoin] == 1 ? 0.5 : 1.0);
          }
          if (it->second.bplan)  // (the brass section: what the song says about this key)
            if (const BrassHint* bh = it->second.bplan->find(e.a, e.t)) it->second.ens->brassHint(*bh);
          if (!it->second.bowBent.empty() && it->second.ens->size() == 1 && it->second.bowBent.count({e.a, long(e.tick)}))  // (a bowed note the wheel bends)
            if (auto* bp = dynamic_cast<BowPlayer*>(&it->second.ens->player(0))) bp->bentNext();
          if (!it->second.bowHints.empty() && it->second.ens->size() > 0)  // (a bowed part's chord: src/director.h planBowedChords)
            if (auto bh = it->second.bowHints.find({e.a, long(e.tick)}); bh != it->second.bowHints.end())
              if (auto* bp = dynamic_cast<BowPlayer*>(&it->second.ens->player(0))) bp->planNext(bh->second.first, bh->second.second);
          if (!it->second.bowSul.empty())  // (one string for a phrase: every player of the part, by the key; src/fingering.h)
            if (auto bs = it->second.bowSul.find({e.a, long(e.tick)}); bs != it->second.bowSul.end())
              it->second.ens->eachPlayer([&](Performer& pf) {
                if (auto* bp = dynamic_cast<BowPlayer*>(&pf)) bp->sulNext(e.a, bs->second.first, bs->second.second);
              });
          if (!it->second.strikes.empty())  // (the grand's strike place for this note: src/pianostrike.h)
            if (auto st = it->second.strikes.find({e.a, long(e.tick)}); st != it->second.strikes.end())
              for (int q = 0; q < it->second.ens->size(); ++q)
                if (auto* pp = dynamic_cast<PianoPlayer*>(&it->second.ens->player(q))) {
                  const auto w = it->second.strikeWhy.find(st->first);
                  pp->strikeNext(st->second, w != it->second.strikeWhy.end() ? w->second : 0);
                }
          if (!it->second.slaps.empty() && it->second.ens->size() > 0 && it->second.slaps.count({e.a, long(e.tick)}))
            if (auto* bp = dynamic_cast<BassPlayer*>(&it->second.ens->player(0))) bp->slapNext();
          if (!it->second.bassStrokes.empty() && it->second.ens->size() > 0 && !e.thump)
            if (auto bs = it->second.bassStrokes.find({e.a, long(e.tick)}); bs != it->second.bassStrokes.end())
              if (auto* sb = dynamic_cast<SlurringBass*>(&it->second.ens->player(0))) sb->strokeNext(bs->second);
          if (e.thump && it->second.ens->size() > 0)
            if (auto* bp = dynamic_cast<BassPlayer*>(&it->second.ens->player(0))) bp->thumpNext();
          if (e.dead && it->second.ens->size() > 0)
            if (auto* bp = dynamic_cast<BassPlayer*>(&it->second.ens->player(0))) bp->deadNext();
          static const bool kHatWritten = knob("PJ_HIHAT_WRITTEN", 1) > 0;
          if (kHatWritten && ch == 9 && (e.a == 42 || e.a == 46) && it->second.ens->size() > 0)
            if (auto* hp = dynamic_cast<HiHatPlayer*>(&it->second.ens->player(0))) hp->writtenNext(e.b);
          if (e.hat >= 0 && ch == 9 && it->second.ens->size() > 0)
            if (auto* hp = dynamic_cast<HiHatPlayer*>(&it->second.ens->player(0))) hp->footNext(e.hat);
          if (e.gather > 0 && it->second.ens->size() > 0)
            if (auto* cp = dynamic_cast<ClapPlayer*>(&it->second.ens->player(0))) cp->gatherNext(e.tight, e.gather);
          if (e.cymRoll && it->second.ens->size() > 0)
            if (auto* cp = dynamic_cast<CymbalPlayer*>(&it->second.ens->player(0))) cp->rollNext();
          if (e.slap != 0 && it->second.ens->size() > 0)
            if (auto* hp = dynamic_cast<HandDrumPlayer*>(&it->second.ens->player(0))) hp->slapNext(e.slap);
          if (e.tight > 0 && it->second.ens->size() > 0)
            if (auto* hp = dynamic_cast<HandDrumPlayer*>(&it->second.ens->player(0))) hp->tightNext(e.tight);
          // (a drum: the stroke that sounds it at the SoundFonts' level: drumkit.h)
          int vel = e.b;
          if (const Part& hp = it->second; hp.hairpinVel > 0 && ch != 9)  // (a floating part: its keys at one velocity, by its share)
            vel = std::clamp(int(std::lround(hp.hairpinVel + (1 - hp.hairpinShare) * (e.b - hp.hairpinVel))), 1, 127);
          else if (e.sfzBite && ch != 9) {
            // (A bowed sforzando under the ride: the key's level is the ride's, the bow's lagging behind it at the note's
            // start (a sforzando's keys at 68 played at ~40, eased in); the stroke bites whatever the level (martele, the
            // bow's own bite: BowPlayer::strike), its level the ride's. Sforzando.md, step 3. PJ_SFZ_BITE 0: as before.)
            static const bool kSfzBite = knob("PJ_SFZ_BITE", 1) > 0;
            if (kSfzBite) it->second.ens->all(&Performer::sforzandoBite, 0.5);
          }
          else if (e.sfzLift > 0 && ch != 9) {
            // (A sforzando, the conductor's (src/sforzando.h), the player's to make: the key struck the lift over the
            // note's own velocity, as far as the instrument's velocity goes (its gain table, or General MIDI's 33.3 dB a
            // decade), the rest a gain on the attack alone; its body the note's own (or lighter, the busy texture's), no
            // bell or swell over it; let go after the conductor's times x the player's: a bow's bite shorter (x
            // PJ_SFZ_BOW, 0.8), brass's air longer (x PJ_SFZ_BRASS, 1.15), a low note slower by its wave's length
            // ((262 Hz / f)^0.25 within 0.8 .. 1.5). PJ_SFZ_LIFT x the lift (1).)
            static const double kLift = knob("PJ_SFZ_LIFT", 1), kBow = knob("PJ_SFZ_BOW", 0.8), kBrass = knob("PJ_SFZ_BRASS", 1.15);
            const Instrument& si = *it->second.inst;
            const int body = e.body > 0 ? std::min<int>(e.body, vel) : vel;
            const double lift = kLift * e.sfzLift;
            // (where the velocity is no gain, a piano's, the table is what is left of General MIDI's curve over its own: no curve to
            // climb. PJ_SFZ_TABLE 1: climbed, every sforzando at 127, as before)
            static const bool kAnyTable = knob("PJ_SFZ_TABLE", 0) > 0;
            const bool table = (kAnyTable || velocityAsGain(si)) && velocityGainDb(si, 127, pk) != velocityGainDb(si, 1, pk);
            int va = body;
            double got = 0;
            if (table) {
              const double g0 = velocityGainDb(si, body, pk);
              while (va < 127 && velocityGainDb(si, va, pk) - g0 < lift) ++va;
              got = velocityGainDb(si, va, pk) - g0;
            } else {
              va = std::clamp(int(std::lround(body * std::pow(10.0, lift / 33.3))), body, 127);
              got = 33.3 * std::log10(double(va) / body);
            }
            bool bow = bowedBass(si);
            for (const char* nm : {"strings", "slow-strings", "tremolo-strings"}) bow |= std::strcmp(si.name, nm) == 0;
            const double f = 440 * std::pow(2.0, (pk - 69) / 12.0), x = (bow ? kBow : si.lip() ? kBrass : 1.0) * std::clamp(std::pow(262 / f, 0.25), 0.8, 1.5);
            // (A part whose note rings away from its stroke (a piano, a harp, timpani, the plucked and struck): the
            // sforzando is the stroke alone, the key at the lift as far as its velocity goes; no gain over the attack
            // falling to a body, which shaped the ringing note's decay as a fader would, and no player can. Its drop is
            // the ringing's own. Sforzando.md, step 5. PJ_SFZ_STROKE 0: the gain and the body as for a held tone.)
            static const bool kStroke = knob("PJ_SFZ_STROKE", 1) > 0;
            const bool sustains = std::strcmp(si.family, "bagpipe") == 0 || std::strcmp(si.family, "organ") == 0 || std::strcmp(si.family, "tonewheel") == 0;
            const bool stroke = kStroke && !holdsTone(si) && !sustains;  // (an organ's, a bagpipe's tone does not ring away)
            static const bool kSfzLog = std::getenv("PJ_SFZ_LOG") != nullptr;
            if (kSfzLog) std::fprintf(stderr, "  sfz play ch %2d key %3d: body %d key %d -> %d, lift %.1f dB, by the key %.1f, table %d%s\n", ch, pk, body, vel, va, lift, got, int(table), stroke ? ", the stroke alone" : "");
            if (!stroke) {
              it->second.ens->sforzandoNext(std::pow(10.0, std::max(0.0, lift - got) / 20), e.sfzHold * x, e.sfzTau * x);
              it->second.ens->bodyNext(body);
            }
            vel = va;
          } else if (e.body > 0 && ch != 9) {  // (a held note's body: Direction::bodyVel; its course)
            if (e.course.on()) it->second.ens->bodyCourseNext(e.course);
            it->second.ens->bodyNext(e.body);
          }
          // (A brass instrument's note where the file rides the level with its expression: the player tongues it at the
          // dynamic the expression stands at, not at the key's flat velocity faded down after (its body's gain the key's, as
          // before: bodyNext). Faded, each p note carried
          // an f note's tongued attack, 7-10 dB over its own body: accents nowhere in the music (the owner 2026-12-13 on
          // Beethoven's First, II, 3:32-3:43, "unnatural accents on some of the notes"). The body's level stays the
          // fader's; a sforzando the file draws as a fall of the expression keeps its attack at the height it falls from.
          // PJ_EXPR_PLAYED: the velocity x expression^this (0.7; 0: the fader alone, as before).)
          static const double kExprPlayed = knob("PJ_EXPR_PLAYED", 0.7);
          if (ch != 9 && kExprPlayed > 0 && gExprRides[ch] && chExpr[ch] < 1 && it->second.hairpinVel <= 0 && e.sfzLift <= 0) {  // (a sforzando: its own, above)
            const Instrument& wi = *it->second.inst;
            // (the brass only: a flute's or a clarinet's attacks were found no lower, their spikes the file's own
            // sforzandi, and the flute's body 2 dB softer, its breath following the key)
            if (wi.lip()) {
              const int played = std::clamp(int(std::lround(vel * std::pow(std::max(chExpr[ch], 1e-3), kExprPlayed))), 1, 127);
              if (played < vel && e.body <= 0) it->second.ens->bodyNext(vel);  // (the body at the key's level, as before)
              vel = played;
            }
          }
          if (e.hand >= 0 && !std::strcmp(it->second.inst->family, "harpsichord") && it->second.ens->size() > 0)  // (its hand: harpsichordHands)
            if (auto* hp = dynamic_cast<HarpsichordPlayer*>(&it->second.ens->player(0))) hp->setHand(e.hand);
          if (ch != 9 && std::strcmp(it->second.inst->name, "orchestra-hit") == 0) {
            // (the keys that make the chord as this one lands: src/hitchord.cc)
            const double land = e.t + noteLead(*it->second.inst);
            std::vector<int> down, group{e.a};
            for (const auto& o : noteOwner)
              if (o.first >> 7 == ch && (o.first & 127) != e.a) down.push_back(o.first & 127);
            const bool held = !down.empty();
            double lastOff = -1, change = 1e9;
            for (size_t j = next + 1; j < song.ev.size() && change > 1e8; ++j) {
              const Event& f = song.ev[j];
              if (f.skip || (f.status & 15) != ch || ((f.status & 0xf0) != 0x90 && (f.status & 0xf0) != 0x80)) continue;
              if ((f.status & 0xf0) == 0x90 && f.b > 0) {
                if (f.t <= e.t + 0.03) group.push_back(f.a);
                else change = f.t - e.t;
              } else if (f.t <= land + 0.05) {
                if (const auto at = std::find(down.begin(), down.end(), int(f.a)); at != down.end()) down.erase(at), lastOff = std::max(lastOff, f.t);
              } else if (std::find(group.begin(), group.end(), int(f.a)) != group.end()) {
                change = f.t - land;
              }
            }
            const double gap = held && down.empty() ? std::max(0.0, land - lastOff) : 0.0;
            for (int g : group)
              if (std::find(down.begin(), down.end(), g) == down.end()) down.push_back(g);
            for (int& k : down) k += pk - e.a;
            it->second.ens->chordNext(std::move(down), gap, change);
          }
          it->second.ens->noteOn(pk, ch == 9 ? drumVelocity(e.a, kitOf(prog[ch]), e.b, kitProg(prog[ch]), song.gs) : vel);
          ++it->second.played;
          if (ch == 9 && keysVideoEnabled()) keysVideoDrum(e.t - startT, e.a, e.b, it->second.inst->name);  // (-out_mp4: the kit)
          if (ch != 9 && keysVideoEnabled()) {  // (-out_mp4: a keyboard's key, src/keysvideo.h)
            keysVideoHeldNote(e.t - startT, it->first, e.a, pk, e.b);
            const char* fam = it->second.inst->family;
            if (!std::strcmp(fam, "bass") && std::strcmp(it->second.inst->name, "contrabass") != 0 && it->second.ens->size() > 0) {  // (a bass on its fingerboard: its key, and what the hands did)
              keysVideoBassNote(e.t - startT, ch, e.a, pk, e.b, it->second.inst->name);
              if (auto* sb = dynamic_cast<SlurringBass*>(&it->second.ens->player(0)))
                for (const BassTouch& bt : sb->takeTouches()) keysVideoBassTouch(ch, bt);
            }
            const bool piano = !std::strcmp(fam, "piano");
            if (!std::strcmp(fam, "harpsichord")) keysVideoHarpsichord(ch);
            if (piano || !std::strcmp(fam, "organ") || !std::strcmp(fam, "harpsichord") || !std::strcmp(fam, "clavi") || !std::strcmp(fam, "tonewheel") || !std::strcmp(fam, "celesta"))
              keysVideoNoteOn(e.t - startT, ch, e.a, pk, e.b, e.track, -1, piano, song.score ? scoreStaff(ch, e.tick, e.a) : 0);
            if (!std::strcmp(fam, "harpsichord") && it->second.ens->size() > 0)  // (the manual it was played on)
              if (auto* hp = dynamic_cast<HarpsichordPlayer*>(&it->second.ens->player(0))) keysVideoManual(ch, e.a, hp->lastManual());
          }
        } else if (kind == 0x80 || kind == 0x90) {
          auto it = noteOwner.find(ch * 128 + e.a);
          if (it == noteOwner.end()) continue;
          if (ch != 9) band.off(ch, e.a);
          if (ch != 9) keysVideoNoteOff(e.t - startT, ch, e.a), keysVideoHeldNoteOff(e.t - startT, ch, e.a);
          Part& np = parts[it->second];
          if (ch != 9 && keysVideoEnabled() && np.ens && np.ens->size() > 0)  // (a bass's hands, played since its key: the fingerboard's)
            if (auto* sb = dynamic_cast<SlurringBass*>(&np.ens->player(0)))
              for (const BassTouch& bt : sb->takeTouches()) keysVideoBassTouch(ch, bt);
          if (np.plan) {
            auto k = np.organKey.find(ch * 128 + e.a);
            if (k != np.organKey.end()) {
              if (auto* pl = dynamic_cast<OrganPlayer*>(&np.ens->player(0))) pl->noteOffManual(k->second.first, k->second.second);
              np.organKey.erase(k);
            }
            noteOwner.erase(it);
            continue;
          }
          if (np.hplan) {
            auto k = np.tonewheelDiv.find(ch * 128 + e.a);
            if (k != np.tonewheelDiv.end()) {
              if (auto* pl = dynamic_cast<TonewheelPlayer*>(&np.ens->player(0))) pl->noteOffManual(k->second, e.a);
              np.tonewheelDiv.erase(k);
            }
            noteOwner.erase(it);
            continue;
          }
          if (e.stop)  // (a tubular bell stopped by its player: src/barsinst.h stopNext)
            for (int q = 0; q < np.ens->size(); ++q)
              if (auto* bp = dynamic_cast<BarsPlayer*>(&np.ens->player(q))) bp->stopNext(heldKey[ch * 128 + e.a]);
          if (ch != 9 && !np.singer && std::strcmp(np.inst->name, "orchestra-hit") == 0)  // (the next hit at once: src/hitchord.cc)
            for (size_t j = next + 1; j < song.ev.size() && song.ev[j].t <= e.t + 0.001; ++j)
              if (const Event& f = song.ev[j]; !f.skip && f.status == (0x90 | ch) && f.b > 0) {
                np.ens->hitLinger();
                break;
              }
          if (!np.singer) np.ens->noteOff(heldKey[ch * 128 + e.a]);
          if (auto x = extraOns.find(ch * 128 + e.a); x != extraOns.end()) {  // (another of its notes still down)
            if (--x->second <= 0) extraOns.erase(x);
            continue;
          }
          noteOwner.erase(it);
        } else if (e.foot) {
          for (auto& [id, p] : parts)
            if (id / 128 == ch && p.ens && p.ens->size() > 0 && e.foot >= 7) {
              if (auto* hp = dynamic_cast<HornPlayer*>(&p.ens->player(0))) hp->inhale(0.01 * e.a, e.b / 25.0, e.foot == 8);
            } else if (id / 128 == ch && p.ens && p.ens->size() > 0)
              if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(0))) e.foot <= 4 ? pp->foot(e.foot, e.b / 127.0) : pp->breath(e.foot == 5, e.a * 0.02, e.b / 127.0);
        } else if (kind == 0xb0) {
          // (a Tonewheel's part hears the controllers of every channel it plays)
          auto hears = [&](int id, const Part& p) {
            return id / 128 == ch || (ch != 9 && std::strcmp(p.inst->family, "tonewheel") == 0 && isTonewheel(forProgram(prog[ch])));
          };
          // (a Tonewheel takes the sustain pedal and the mod wheel as its Rotary's switch only from a
          // channel the file wrote for a Tonewheel: a reinstrumented piano's pedalling is not the
          // Rotary's, and would throw it, its relay clicking, at every pedal change)
          auto rotaryFrom = [&](const Part& p) { return std::strcmp(p.inst->family, "tonewheel") != 0 || fileTonewheel(prog[ch]); };
          if (e.a == 4 && ch == 9)  // the foot controller: the hi-hat's pedal (0 up .. 127 down)
            for (auto& [id, p] : parts)
              if (id / 128 == 9 && p.ens && std::strcmp(p.inst->name, "hi-hat") == 0) p.ens->all(&Performer::footController, e.b / 127.0);
          if (e.a == 66)  // the sostenuto
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens)
                for (int q = 0; q < p.ens->size(); ++q)
                  if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(q))) pp->sostenuto(e.b);
          if (e.a == 67)  // the soft pedal (pianos: una corda; brass/strings/clavinet: mute)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens) {
                bool isPiano = false;
                for (int q = 0; q < p.ens->size(); ++q)
                  if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(q))) { pp->softPedal(e.b); isPiano = true; }
                static const bool kMuteAll = knob("PJ_CC67_MUTE_ALL", 1) > 0;
                if (p.inst && (p.inst->lip() || (kMuteAll && !isPiano))) p.ens->all(&Performer::setMute, e.b / 127.0);
              }
          if (e.a == 64) band.pedal(ch, e.b >= 64);
          if (e.a == 64) keysVideoPedal(e.t - startT, ch, e.b);
          if (e.a == 64)  // the sustain pedal
            for (auto& [id, p] : parts)
              if (hears(id, p) && rotaryFrom(p)) {
                if (e.b < pedalLands(parts, ch)) {
                  const auto it = releaseSpeed.find({ch, std::llround(e.t * 1e4)});
                  if (it != releaseSpeed.end())
                    for (int q = 0; q < p.ens->size(); ++q)
                      if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(q))) pp->planRelease(it->second);
                  if (gentleUp.count({ch, std::llround(e.t * 1e4)}))
                    for (int q = 0; q < p.ens->size(); ++q)
                      if (auto* pp = dynamic_cast<PianoPlayer*>(&p.ens->player(q))) pp->planGentleRelease();
                }
                p.ens->sustainPedal(e.b);
              }
          if (bendRange.see(e)) sendWheel(ch);  // (its fine tuning moved)
          if (e.a == 7) chVol[ch] = e.b / 127.0;
          if (e.a == 11) {  // expression: the mixer's fader; the church organ's swell pedal, the Tonewheel's expression pedal instead
            bool swell = false;
            const double x = kLinesOn ? exprLine[ch].at(lineNow) : e.b / 127.0;
            for (auto& [id, p] : parts)
              if (hears(id, p) && (std::strcmp(p.inst->family, "organ") == 0 || std::strcmp(p.inst->family, "tonewheel") == 0)) {
                // (a plan's swell wins; a Tonewheel's pedal follows its tune's channels only, the
                // accompaniment's loudness being in its registration)
                // (a planned organ: the file's own swell, where it plays one, over the plan's openings)
                if (p.plan && p.organExpr.count(ch) && dynamic_cast<OrganPlayer*>(&p.ens->player(0))) keysVideoSwell(e.t - startT, e.b / 127.0);
                swell = true;
              }
            for (auto& [id, p] : parts) {
              swell |= kHarmCC11 && hears(id, p) && harmoniumInstrument(*p.inst);
              exprBlown[ch] |= id / 128 == ch && brassSectionInstrument(*p.inst);
            }
            sendSwell(ch, x);
            if (!swell) chExpr[ch] = e.b / 127.0;
            exprSwell[ch] |= swell;
          }
          if (e.a == 1) sendMod(ch, kLinesOn ? modLine[ch].at(lineNow) : e.b / 127.0);
          if (e.a == 2) armSeen[ch] = true, sendArm(ch, kLinesOn ? armLine[ch].at(lineNow) : e.b / 127.0);
          if (e.a == 6 || (e.a >= 98 && e.a <= 101))  // a drum machine's key tuned by the file (NRPN 18h)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens && p.inst && drumMachine(*p.inst))
                p.ens->eachPlayer([&](Performer& pf) { pf.soundController(e.a, e.b); });
          if (e.a >= 71 && e.a <= 76 && kSoundCtl)  // the sound controllers: the synthesizers' and drum machines' (a choir's singers too)
            sendSound(ch, e.a, kLinesOn && e.a == 74 ? cutLine[ch].at(lineNow) : kLinesOn && e.a == 71 ? resLine[ch].at(lineNow) : e.b);
          if (e.a == 65 || e.a == 5 || e.a == 84 || e.a == 121)  // the portamento: switch, time, source key (Ensemble::setPortamento)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens) p.ens->setPortamento(e.a, e.b);
          if (e.a == 80)  // the pizzicato switch (General Purpose 5, on from 64): a bowed string's keys plucked (Performer::setPizzicato)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens) p.ens->all(&Performer::setPizzicato, e.b >= 64 ? 1.0 : 0.0);
          if (e.a == 81)  // col legno (General Purpose 6): under 43 off, under 86 tratto (the wood drawn), else battuto (struck)
            for (auto& [id, p] : parts)
              if (id / 128 == ch && p.ens) p.ens->all(&Performer::setColLegno, e.b < 43 ? 0.0 : e.b < 86 ? 1.0 : 2.0);
          if (e.a == 82)  // the Rotary's switch (as the digital rotary speaker's default): stop, slow, fast
            for (auto& [id, p] : parts)
              if (hears(id, p) && std::strcmp(p.inst->family, "tonewheel") == 0)
                if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setRotary(e.b < 43 ? 0 : e.b < 86 ? 1 : 2);
          if (e.a == 123 || e.a == 120) keysVideoAllOff(e.t - startT, ch);
          if (e.a == 123 || e.a == 120)  // all notes off
            for (auto& [k, id] : noteOwner)
              if (k / 128 == ch) {
                parts[id].ens->noteOff(heldKey[k]);
                if (auto x = extraOns.find(k); x != extraOns.end()) {  // (each of its counted notes let go)
                  for (int n = 0; n < x->second; ++n) parts[id].ens->noteOff(heldKey[k]);
                  extraOns.erase(x);
                }
                band.off(ch, k % 128);
              }
        } else if (kind == 0xd0) {
          sendPressure(ch, kLinesOn ? pressLine[ch].at(lineNow) : e.a / 127.0);
        } else if (kind == 0xe0) {  // pitch bend: the lips (a Clavi: the wah)
          if (!kLinesOn) wheelNow[ch] = ((e.b << 7 | e.a) - 8192) / 8192.0;  // (else where its line is, by now in the file's range)
          sendWheel(ch);
        }
      }
      // A harmonica hears how much the others play in its register (C3..D7): its hands' drama.
      for (auto& [id, p] : parts)
        if (harmonicaInstrument(*p.inst)) {
          double busy = 0;
          for (const auto& [k, c] : heldNote)
            if (c > 0 && k / 128 != id / 128 && k % 128 >= 48 && k % 128 <= 98) busy += 0.25 * c;
          p.ens->all(&Performer::setAccompaniment, busy);
        }
      // What the band sounds (src/band.h): the ringing notes fall; a part that tunes its keys by ear
      // (the fretless, the winds) writes back where it has them.
      band.step(double(kBlock) / kRate);
      if (kBandLog && band.version() != bandSeen) {  // (PJ_BAND_LOG: the set whenever it changes)
        bandSeen = band.version();
        std::string d = strf("band %.3f:", now);
        for (const BandNote& bn : band.notes()) d += strf(" %d:%d%s(%.2f)", bn.ch, bn.pitch, bn.down ? "" : "~", bn.level);
        say(stderr, "%s\n", d.c_str());
      }
      for (const BandNote& bn : band.notes()) {
        auto o = noteOwner.find(bn.ch * 128 + bn.key);
        if (o == noteOwner.end()) continue;
        auto pt = parts.find(o->second);
        if (pt == parts.end()) continue;
        if (pt->second.ens->listens()) {  // (a wind by ear)
          band.setCents(bn.ch, bn.key, pt->second.ens->keyCents(bn.pitch));
          band.setEarShare(bn.ch, bn.key, pt->second.ens->keyShare(bn.pitch));
        }
        else if (pt->second.ens->size() == 1 && bn.fam != kBandPiano) band.setCents(bn.ch, bn.key, pt->second.ens->player(0).tuning(bn.pitch));
      }
      std::fill(l.begin(), l.end(), 0.0f);
      std::fill(r.begin(), r.end(), 0.0f);
      // The parts side by side on the pool's threads (the circuits as one
      // job: they share a board); then mixed in their order, as on one thread.
      // (a part of the shared string orchestra: its fader is its players' own level there, set
      // before they play the block; its output, the orchestra's or silence, is mixed as it is)
      for (auto& [id, p] : parts) {
        if (!p.ens->sharedPart()) continue;
        const int ch = id / 128;
        p.ens->setShareGain(float(std::pow((p.hairpinVel > 0 && p.volS >= 0 ? p.volS : volAt(ch)) * 127 / 100.0, 2) * std::pow(exprAt(ch), 2)) * (ch != 9 ? p.gmGain * p.dirGain : 1.0f));
      }
      static const double kUnderMost = std::clamp(knob("PJ_PAD_UNDER", 1), 0.0, 1.0);
      for (auto& [id, p] : parts) {
        const auto& spans = bassUnder[id / 128];
        const int pg = id % 128;
        if (spans.empty() || !(pg == 50 || pg == 51 || pg == 88 || pg == 89 || pg == 90 || pg == 95)) continue;
        while (p.underNext < spans.size() && spans[p.underNext].second <= now) ++p.underNext;
        const double to = p.underNext < spans.size() && spans[p.underNext].first <= now ? kUnderMost : 0.0;
        p.under = p.under < 0 ? to : p.under + (1 - std::exp(-double(kBlock) / kRate / 0.35)) * (to - p.under);
        p.ens->all(&Performer::setBassUnder, p.under);
      }
      pool.run(int(jobs.size()), [&](int i) {
        for (Part* p : jobs[i]) {
          p->ens->render(p->l.data(), p->r.data(), kBlock);
          {
            // The guard: a part whose sound goes far past anything an instrument plays (10 agogos at
            // once, the loudest chord known, reach 17; PJ_PART_CEIL, +40 dB) has blown up: its air
            // is reset and it is silent until its room's sound of it is under full scale, then it
            // fades back in over 50 ms. The rest of the song plays on at its level.
            static const float kCeil = float(knob("PJ_PART_CEIL", 100)), kFade = 1.0f / (0.05f * float(kRate));
            float pk = 0;
            bool finite = true;
            for (int i = 0; i < kBlock; ++i) {
              finite &= std::isfinite(p->l[size_t(i)]) && std::isfinite(p->r[size_t(i)]);
              pk = std::max(pk, std::max(std::fabs(p->l[size_t(i)]), std::fabs(p->r[size_t(i)])));
            }
            if (finite) p->maxPeak = std::max(p->maxPeak, pk);
            if (!finite || pk > kCeil) {
              if (!p->blown) {
                ++p->blowups;
                p->blownSpans.push_back({n > size_t(kRate / 4) ? n - size_t(kRate / 4) : 0, n + kBlock});
                const int s = int(now);
                std::fprintf(stderr, "  (%s blew up at %d:%04.1f: its air reset, silent until its room is quiet)\n", p->inst->name,
                             s / 60, now - 60 * (s / 60));
              }
              p->blown = p->resetNow = true;
              p->blownSpans.back().second = n + kBlock;
            } else if (p->blown && pk < 1) {
              p->blown = false;
              p->fadeIn = 0;
            }
            if (p->blown) {
              std::fill(p->l.begin(), p->l.begin() + kBlock, 0.0f);
              std::fill(p->r.begin(), p->r.begin() + kBlock, 0.0f);
            } else if (p->fadeIn < 1) {
              for (int i = 0; i < kBlock; ++i) {
                p->fadeIn = std::min(1.0f, p->fadeIn + kFade);
                p->l[size_t(i)] *= p->fadeIn;
                p->r[size_t(i)] *= p->fadeIn;
              }
            }
          }
          // (the lead singer's own plate, behind the voice: src/jazzsinger.h)
          if (p->singer) p->singer->halo(p->l.data(), p->r.data(), kBlock, p->singerSide);
          for (auto& h : p->harmony) h->halo(p->l.data(), p->r.data(), kBlock, p->singerSide);
          std::array<float, kBlock> dl, dr;
          if (p->plate || p->live) {
            // (Both fed the close microphone's sound, not each other's.)
            std::copy(p->l.begin(), p->l.begin() + kBlock, dl.begin());
            std::copy(p->r.begin(), p->r.begin() + kBlock, dr.begin());
          }
          if (p->echo) {
            size_t k = 0;
            while (k + 1 < song.tempo.size() && song.tempo[k + 1].t <= now) ++k;
            p->echo->setTime(p->echoBeats * song.tempo[k].len);
            if (!p->settled.empty()) {
              // (the note in the first repeat: the last begun an echo's time ago; a later vibrato a quarter later, over an eighth)
              const double len = song.tempo[k].len, then = now - p->echoBeats * len;
              while (p->settledNext < p->settled.size() && p->settled[p->settledNext].t <= then) ++p->settledNext;
              const SettledNote* s = p->settledNext ? &p->settled[p->settledNext - 1] : nullptr;
              // (by the velocity: from PJ_LEAD_ECHO_VIBLO cents at the softest to PJ_LEAD_ECHO_VIB at the hardest)
              static const double knobVib = std::max(0.05, knob("PJ_LEAD_ECHO_VIBBEATS", 2));
              static const double hi = knob("PJ_LEAD_ECHO_VIB", 15), lo = knob("PJ_LEAD_ECHO_VIBLO", 5);
              const double loud = s ? (lo + (hi - lo) * std::clamp((s->vel - 1) / 126.0, 0.0, 1.0)) / std::max(hi, 1e-6) : 1.0;
              // (The wheel: on the eighths; a tired note's after some ten turns slows by PJ_LEAD_ECHO_TIRED, 0.1, over a few;
              // the key up, it runs down: PJ_LEAD_ECHO_RUNDOWN s, 0.6, to 1/e.)
              static const double tired = knob("PJ_LEAD_ECHO_TIRED", 0.1), down = knob("PJ_LEAD_ECHO_RUNDOWN", 0.6);
              double speed = 1;
              if (s) {
                auto turns = [&](double t) { return (t - s->t - (s->vib == 1 ? len : 0.0)) * knobVib / len; };
                const double held = turns(std::min(then, s->off));
                if (s->tires > 0 && held > s->tires) speed -= tired * (1 - std::exp(-(held - s->tires) / 3));
                if (then > s->off && down > 0) speed *= std::exp(-(then - s->off) / down);
              }
              p->echo->setBeat(song.tempo[k].beat + (now - song.tempo[k].t) / len, len, speed, speed >= 1);
              p->echo->setVibrato(loud * (!s || s->vib == 0 ? 1.0 : s->vib == 2 ? 0.0 : std::clamp((then - s->t - len) / (0.5 * len), 0.0, 1.0)));
            }
            p->echo->add(p->l.data(), p->r.data(), kBlock);
          }
          if (!p->nearer.empty()) {
            // (Nearer: the direct sound, not its plate; moved over about half a second.)
            while (p->nearNext < p->nearer.size() && p->nearer[p->nearNext].t <= now) ++p->nearNext;
            const double db = p->nearNext ? p->nearer[p->nearNext - 1].db : 0;
            const float to = float(std::pow(10.0, db / 20));
            if (p->nearGain < 0) p->nearGain = to;
            static const float a = 1 - std::exp(-1.0f / (0.2f * float(kRate)));
            // (Alone, its low end: a low shelf, mixed in as the level moves.)
            struct Shelf { double b0, b1, b2, a1, a2; bool on; };
            static const Shelf sh = [] {
              const double dB = knob("PJ_RIFF_LOW", 5), A = std::pow(10.0, dB / 40), w = 2 * M_PI * knob("PJ_RIFF_LOWHZ", 275) / kRate;
              const double c = std::cos(w), al = std::sin(w) / 2 * std::sqrt(2.0), q = 2 * std::sqrt(A) * al, a0 = (A + 1) + (A - 1) * c + q;
              return Shelf{A * ((A + 1) - (A - 1) * c + q) / a0, 2 * A * ((A - 1) - (A + 1) * c) / a0, A * ((A + 1) - (A - 1) * c - q) / a0,
                           -2 * ((A - 1) + (A + 1) * c) / a0, ((A + 1) + (A - 1) * c - q) / a0, dB != 0};
            }();
            const float toLow = sh.on && p->nearNext && p->nearer[p->nearNext - 1].alone ? 1.0f : 0.0f;
            if (p->lowMix < 0) p->lowMix = toLow;
            if (sh.on)
              for (int i = 0; i < kBlock; ++i) {
                p->lowMix += a * (toLow - p->lowMix);
                for (int c = 0; c < 2; ++c) {
                  float& s = (c ? p->r : p->l)[size_t(i)];
                  double* x = p->lowX[c];
                  double* y = p->lowY[c];
                  const double v = sh.b0 * s + sh.b1 * x[0] + sh.b2 * x[1] - sh.a1 * y[0] - sh.a2 * y[1];
                  x[1] = x[0];
                  x[0] = s;
                  y[1] = y[0];
                  y[0] = std::fabs(v) > 1e-15 ? v : 0;
                  s += p->lowMix * float(v - s);
                }
              }
            for (int i = 0; i < kBlock; ++i) {
              p->nearGain += a * (to - p->nearGain);
              p->l[size_t(i)] *= p->nearGain;
              p->r[size_t(i)] *= p->nearGain;
            }
          }
          if (p->plate || p->live) {
            for (SteelPlate* s : {p->plate.get(), p->live.get()})
              if (s) s->add(dl.data(), dr.data(), p->l.data(), p->r.data(), kBlock);
          }
        }
      });
      if (keysVideoEnabled() && (n / kBlock) % 4 == 0)  // (-out_mp4: the woodwinds' keys, breath and pose, each 5.3 ms)
        for (auto& [id, p] : parts)
          if (keysVideoHeld((n + kBlock) / double(kRate), id, *p.ens); id / 128 != 9) keysVideoWind((n + kBlock) / double(kRate), id, *p.ens), keysVideoString((n + kBlock) / double(kRate), id, *p.ens), keysVideoPlucked((n + kBlock) / double(kRate), id, *p.ens), keysVideoStruck((n + kBlock) / double(kRate), id, *p.ens);
      // The other parts' sound at the pianos (PianoModel, PJ_PIANO_AIR): each part's sound as its listener had it (its
      // fader as last set, Pa at the listener / PJ_OUT), brought back to 1 m by the listener's distance and out to the
      // piano by 1 / PJ_PIANO_AIR_R (1.5 m: a singer, a saxophone beside the piano), into the piano's room for its next
      // block. Rough on purpose: the sources' rooms are each part's own, their reverberation comes along.
      {
        static const bool kAirOn = knob("PJ_PIANO_AIR", 1.0) != 0;
        static const float kAirR = float(knob("PJ_PIANO_AIR_R", 1.5)), kOutS = float(knob("PJ_OUT", 0.3));
        if (kAirOn && parts.size() > 1) {
          bool any = false;
          for (auto& [id, p] : parts) {
            if (p.wantsAir < 0) p.wantsAir = p.ens->wantsOutside() ? 1 : 0;
            any |= p.wantsAir == 1;
          }
          if (any) {
            std::vector<float> all(kBlock, 0.0f), own;
            std::vector<std::vector<float>> each;
            for (auto& [id, p] : parts) {
              const Room* rm = p.ens->mainRoom();
              const float dl = rm ? float(rm->spec().listener) : 3.0f;
              const float g = (p.faderG < 0 ? 1.0f : p.faderG) * dl / (kOutS * kAirR);
              each.emplace_back(kBlock);
              for (int j = 0; j < kBlock; ++j) {
                each.back()[size_t(j)] = 0.5f * g * (p.l[j] + p.r[j]);
                all[size_t(j)] += each.back()[size_t(j)];
              }
            }
            size_t q = 0;
            for (auto& [id, p] : parts) {
              if (p.wantsAir == 1) {
                own.resize(kBlock);
                for (int j = 0; j < kBlock; ++j) own[size_t(j)] = all[size_t(j)] - each[q][size_t(j)];
                p.ens->addOutside(own.data(), kBlock);
              }
              ++q;
            }
          }
        }
      }
      // (where the brass shouts the drummer leans in, PJ_SHOUT_DRUMS_LIFT dB more, from a little before it: the owner
      // 2026-12-30, "the drum energy could raise 2 db when the brass 'shouts'")
      float shoutGain = 1;
      if (drumsGain != 1) {
        static const double kLift = knob("PJ_SHOUT_DRUMS_LIFT", 2.0);
        bool on = false;
        for (auto& [id, p] : parts)
          if (p.bplan)
            for (const auto& [a, b] : p.bplan->shouts) on |= now > a - 0.3 && now < b;
        for (const auto& [a, b] : hornShouts) on |= now > a - 0.3 && now < b;
        shoutLift += (1 - std::exp(-double(kBlock) / kRate / (on ? 0.12 : 0.6))) * ((on ? 1.0 : 0.0) - shoutLift);
        // (what the drummer already plays louder with the band counts: the lift is the whole of it)
        double gone = 0;
        if (shoutLift > 1e-4) {
          const Song::Tempo* x = song.tempo.empty() ? nullptr : &song.tempo.front();
          for (const Song::Tempo& y : song.tempo) if (y.t <= now) x = &y;
          gone = std::clamp((drumsGridded ? 1.0 : 0.5) * bandLoud.follow(x ? x->beat + (now - x->t) / x->len : now / 0.5), 0.0, kLift);
        }
        shoutGain = float(fastPow(10.0, (kLift - gone) * shoutLift / 20));
      }
      for (auto& [id, p] : parts) {
        if (p.resetNow) {  // (the guard's reset, here, out of the render threads: a shared part is another's too)
          p.ens->resetAir();
          p.resetNow = false;
        }
        // Volume and expression: as a mixing desk's fader, on the square law
        // (100 the usual: unity).
        const int ch = id / 128;
        // (a floating part's fader eased: the file's sudden steps of it a swell of PJ_HAIRPIN_FADER s)
        double vol = volAt(ch);
        if (p.hairpinVel > 0 && !(kLinesOn && volLine[ch].gated())) {  // (a rhythmic gate is not a step to ease)
          static const double kFader = knob("PJ_HAIRPIN_FADER", 0.3);
          p.volS = p.volS < 0 ? vol : p.volS + (1 - std::exp(-double(kBlock) / kRate / std::max(1e-3, kFader))) * (vol - p.volS);
          vol = p.volS;
        }
        float g = float(std::pow(vol * 127 / 100.0, 2) * std::pow(exprAt(ch), 2));
        // (and the program's level: where the SoundFonts put it against their piano, src/gmlevels_data.h;
        // the drums have theirs key by key, src/drumcal_data.h)
        if (ch != 9 || std::strcmp(p.inst->name, "timpani") == 0) g *= p.gmGain * p.dirGain;  // (the Orchestra kit's kettledrums at the timpani's level)
        else g *= drumsGain * shoutGain;
        if (p.ens->sharedPart()) g = 1;
        // (one Tonewheel playing several channels: one fader, the channels' own by how many of its
        // notes each plays)
        if (!p.tonewheelChans.empty()) {
          double sum = 0, w = 0;
          for (auto& [c, n] : p.tonewheelChans) {
            sum += n * std::pow(volAt(c) * 127 / 100.0, 2) * std::pow(exprAt(c), 2);
            w += n;
          }
          // (and its program's level, src/gmlevels_data.h, as every other part's: it was dropped here,
          // the rock organ's -9.4 dB never applied; PJ_TONEWHEEL_GMLEVEL=0: as before)
          static const bool kTwGm = knob("PJ_TONEWHEEL_GMLEVEL", 1) > 0;
          if (w > 0) g = float(sum / w) * (kTwGm && !p.ens->sharedPart() ? p.gmGain : 1.0f);
        }
        // (a fader moved, CC7 / CC11, the gain glides over the block from where it was: stepped at
        // once, a sounding note jumped in one sample, a click)
        const float g0 = p.faderG < 0 ? g : p.faderG, dg = (g - g0) / kBlock;
        for (int j = 0; j < kBlock; ++j) {
          const float gj = g0 + dg * float(j + 1);
          l[j] += gj * p.l[j];
          r[j] += gj * p.r[j];
        }
        p.faderG = g;
      }
      if (kLife >= 2) { std::fill(l.begin(), l.end(), 0.0f); std::fill(r.begin(), r.end(), 0.0f); }
      for (LifeSeat& q : life) {
        q.ens->render(q.l.data(), q.r.data(), kBlock);
        for (int j = 0; j < kBlock; ++j) { l[j] += q.l[size_t(j)]; r[j] += q.r[size_t(j)]; }
      }
      float* o = &all[2 * n];
      // (played live: when the mix reaches the limit, the volume ramps down to the whole -volume step that clears this
      // block's peak, and stays there (never back up); the new level is printed as -volume's value. PJ_AUTO_VOLUME=0:
      // only the soft knee, as before)
      if (streaming && kAutoVol) {
        float pk = 0;
        for (int j = 0; j < kBlock; ++j) pk = std::max({pk, std::fabs(masterGain * l[j]), std::fabs(masterGain * r[j])});
        if (pk * autoTarget > 0.9f) {
          const int level = int(std::floor(gPlayVolumeDb + 20 * std::log10(0.9 / pk)));
          if (level < autoLevel) {
            autoLevel = level;
            autoTarget = float(fastPow(10.0, (level - gPlayVolumeDb) / 20));
            autoSaidAt = n;  // (said once it settles: a loud entry rises over a few blocks, each a step down)
          }
        }
        if (autoSaid != autoLevel && n >= autoSaidAt + size_t(kRate / 2)) {
          autoSaid = autoLevel;
          std::fprintf(stderr, "  volume level %d\n", autoLevel);
        }
      }
      for (int j = 0; j < kBlock; ++j) {
        autoG += (autoTarget - autoG) * kAutoRamp;
        o[2 * j] = autoG * masterGain * l[j];
        o[2 * j + 1] = autoG * masterGain * r[j];
      }
      for (int j = 0; j < 2 * kBlock; ++j) {
        const float m = std::fabs(o[j]);
        if (m > mixPeak) mixPeak = m;
        if (streaming && m > 0.9f) {  // (no second look at the whole: a soft knee over 0.9 instead of scaling it down)
          ++kneeSamples;
          o[j] = std::copysign(0.9f + 0.1f * std::tanh((m - 0.9f) / 0.1f), o[j]);
        }
      }
      {  // (each half second's mean square)
        for (int j = 0; j < 2 * kBlock; ++j) winE += double(o[j]) * o[j];
        if (++winAt == winBlocks) {
          const double e = winE / (2.0 * kBlock * winBlocks);
          rungOut = e < 1e-9 || (e < 1e-7 && lastWinE > 0 && e > 0.79 * lastWinE);
          lastWinE = e;
          winAt = 0;
          winE = 0;
        }
      }
      ready.store(n + kBlock, std::memory_order_release);
    }
  };
  // Where the song is, as a bar of the score and its minutes and seconds: the song's clock (seconds, the
  // articulation's and the director's timing in it) mapped to the file's ticks by the events themselves, between
  // two of them linearly, then counted in bars through the time signatures (a first bar shorter than the next
  // meter's, written as its own meter, is the upbeat: bar 0, as a score numbers it).
  std::vector<std::pair<double, double>> clockTicks;  // (seconds, ticks: both rising)
  for (const Event& e : song.ev)
    if (clockTicks.empty() || (e.t > clockTicks.back().first && double(e.tick) >= clockTicks.back().second))
      clockTicks.push_back({e.t, double(e.tick)});
  std::vector<std::pair<uint64_t, long>> barMeters = song.meters;
  std::sort(barMeters.begin(), barMeters.end());
  if (barMeters.empty() || barMeters.front().first > 0)
    barMeters.insert(barMeters.begin(), {0, song.barTicks > 0 ? song.barTicks : 4L * song.div});
  const bool upbeat = barMeters.size() > 1 && barMeters[1].first == uint64_t(barMeters[0].second) &&
                      barMeters[1].second > barMeters[0].second;
  auto whereAt = [&](double secs) {
    double tick = 0;
    if (!clockTicks.empty()) {
      const auto it = std::upper_bound(clockTicks.begin(), clockTicks.end(), std::make_pair(secs, 1e300));
      if (it == clockTicks.begin()) tick = clockTicks.front().second;
      else if (it == clockTicks.end()) tick = clockTicks.back().second;
      else {
        const auto& a = *(it - 1);
        const auto& b = *it;
        tick = a.second + (b.second - a.second) * (secs - a.first) / std::max(1e-9, b.first - a.first);
      }
    }
    double bars = 0;
    for (size_t i = 0; i < barMeters.size(); ++i) {
      const double from = double(barMeters[i].first), to = i + 1 < barMeters.size() ? double(barMeters[i + 1].first) : 1e300;
      if (tick < from) break;
      bars += (std::min(tick, to) - from) / double(std::max(1L, barMeters[i].second));
    }
    const int bar = int(std::floor(bars + 1e-6)) + (upbeat ? 0 : 1), s = int(std::max(0.0, secs) + 0.5);
    char out[48];
    std::snprintf(out, sizeof out, "bar %d, %d:%02d", bar, s / 60, s % 60);
    return std::string(out);
  };
  // (an organ's registration changes, as they come: the stops put in (+) and taken off (-) at the bar and the
  // time of the first event of their tick; the registration in force where the playing starts, whole)
  struct StopChange { double t; std::string text; };
  std::vector<StopChange> stopChanges;
  for (auto& [id, p] : parts) {
    if (!p.plan) continue;
    auto join = [](const std::vector<std::string>& v) {
      std::string out;
      for (const std::string& t : v) out += (out.empty() ? "" : ", ") + t;
      return out;
    };
    std::vector<std::string> was;
    bool first = true;
    for (size_t i = 0; i < p.plan->changes.size(); ++i) {
      const OrganPlanChange& c = p.plan->changes[i];
      std::vector<std::string> now;
      for (size_t at = 0; at <= c.registration.size();) {
        const size_t e = std::min(c.registration.find(',', at), c.registration.size());
        if (e > at) now.push_back(c.registration.substr(at, e - at));
        at = e + 1;
      }
      const auto ev = std::find_if(song.ev.begin(), song.ev.end(), [&](const Event& x) { return long(x.tick) >= c.tick; });
      const double t = ev == song.ev.end() ? song.ev.back().t : ev->t;
      const bool nextBeforeStart = i + 1 < p.plan->changes.size() && [&] {
        const auto en = std::find_if(song.ev.begin(), song.ev.end(), [&](const Event& x) { return long(x.tick) >= p.plan->changes[i + 1].tick; });
        return (en == song.ev.end() ? song.ev.back().t : en->t) <= startT + 1e-6;
      }();
      if (nextBeforeStart) { was = now; continue; }  // (over before the start: the next one in force there)
      if (first) {
        stopChanges.push_back({std::max(t, startT), "organ: " + join(now)});
        first = false;
      } else {
        std::vector<std::string> added, removed;
        for (const std::string& x : now)
          if (std::find(was.begin(), was.end(), x) == was.end()) added.push_back(x);
        for (const std::string& x : was)
          if (std::find(now.begin(), now.end(), x) == now.end()) removed.push_back(x);
        if (!added.empty() || !removed.empty())
          stopChanges.push_back({t, "organ:" + (added.empty() ? std::string() : " + " + join(added)) +
                                        (removed.empty() ? std::string() : (added.empty() ? " - " : "; - ") + join(removed))});
      }
      was = now;
    }
  }
  std::stable_sort(stopChanges.begin(), stopChanges.end(), [](const StopChange& a, const StopChange& b) { return a.t < b.t; });
  size_t stopNext = 0;
  const auto t0 = std::chrono::steady_clock::now();
  if (streaming) heardLive(true);  // (to the device: the players' timed messages wait for their moment, src/heard.h)
  std::thread renderer(renderSong);
  int lastPct = -1;
  auto progress = [&](size_t at, const char* what) {
    const int pct = int(100.0 * at / frames);
    if (pct / 10 != lastPct / 10) {
      std::fprintf(stderr, "\r  %s %3d %% (%s)", what, pct, whereAt(double(at) / kRate + startT).c_str());
      lastPct = pct;
    }
  };
  if (!streaming) {
    while (ready.load(std::memory_order_acquire) < total.load(std::memory_order_acquire)) {
      for (const double at = double(ready.load()) / kRate + startT; stopNext < stopChanges.size() && at >= stopChanges[stopNext].t; ++stopNext) {
        std::fprintf(stderr, "\r  %s  %s%16s\n", whereAt(stopChanges[stopNext].t).c_str(), stopChanges[stopNext].text.c_str(), "");
        lastPct = -1;
      }
      progress(ready.load(), "rendering");
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    renderer.join();
    for (; stopNext < stopChanges.size() && stopChanges[stopNext].t <= double(total.load()) / kRate + startT; ++stopNext)
      std::fprintf(stderr, "\r  %s  %s%16s\n", whereAt(stopChanges[stopNext].t).c_str(), stopChanges[stopNext].text.c_str(), "");
    all.resize(2 * total.load());
    std::fprintf(stderr, "\r  rendered %.1f s%24s\n", total.load() / double(kRate), "");
  } else {
    snd_pcm_t* pcm = nullptr;
    if (snd_pcm_open(&pcm, device.c_str(), SND_PCM_STREAM_PLAYBACK, 0) < 0 ||
        snd_pcm_set_params(pcm, SND_PCM_FORMAT_FLOAT_LE, SND_PCM_ACCESS_RW_INTERLEAVED, 2, kRate, 1, 200000) < 0) {
      std::fprintf(stderr, "-play: cannot open the audio device %s (write a file with -o)\n", device.c_str());
      renderer.join();
      heardLive(false);
      return 1;
    }
    // Playing starts once 10 s are ready (PJ_PLAY_LEAD, s; or the whole song,
    // if shorter), and should the rendering fall behind, it waits for 10 s
    // again: never longer.
    static const double kLead = std::getenv("PJ_PLAY_LEAD") ? std::atof(std::getenv("PJ_PLAY_LEAD")) : 10.0;
    const size_t lead = size_t(std::max(0.1, kLead) * kRate);
    int waits = 0;
    static const double kTick = std::getenv("PJ_PLAY_TICK") ? std::atof(std::getenv("PJ_PLAY_TICK")) : 5.0;
    double nextTick = kTick > 0 ? (std::floor(startT / kTick + 1e-9) + 1) * kTick : 0;  // (on the song's clock)
    // The singers' words, a line at a time (src/singwords.h), printed PJ_PLAY_WORDS s (3; 0: none) before they are heard.
    static const double kWordsAhead = std::clamp(knob("PJ_PLAY_WORDS", 3), 0.0, 60.0);
    std::vector<SungLine> words;
    if (kWordsAhead > 0) {
      std::vector<std::pair<std::string, std::vector<SungLine>>> singers;
      for (auto& [id, p] : parts)
        if (p.singer && p.singer->singsWords()) singers.push_back({p.singer->voiceName(), sungLines(p.singer->sung())});
      words = joinSungLines(singers);
    }
    size_t wordsNext = 0;
    auto sayWords = [&](double heard) {
      for (; wordsNext < words.size() && heard >= words[wordsNext].on + startT - kWordsAhead; ++wordsNext) {
        const SungLine& w = words[wordsNext];
        std::fprintf(stderr, "  Singing%s%s%s: %s\n", w.voices.empty() ? "" : " (", w.voices.c_str(), w.voices.empty() ? "" : ")", w.text.c_str());
      }
    };
    for (size_t i = 0; i < frames;) {
      size_t have = ready.load(std::memory_order_acquire);
      if (have <= i) {
        ++waits;
        const size_t need = std::min(frames, i + lead);
        if (i > 0) {
          const double secs = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
          const double speed = have / std::max(secs, 1e-3) / kRate;  // x real time
          std::fprintf(stderr, "\r  (rendering at %.2f x real time: waiting %.0f s)\n", speed,
                       (need - have) / std::max(speed, 0.05) / kRate);
        }
        while ((have = ready.load(std::memory_order_acquire)) < need)
          std::this_thread::sleep_for(std::chrono::milliseconds(20));
        if (i == 0) std::fprintf(stderr, "playing...\n"), sayWords(startT);
      }
      const snd_pcm_uframes_t want = std::min<size_t>(2048, have - i);
      snd_pcm_sframes_t w = snd_pcm_writei(pcm, all.data() + 2 * i, want);
      if (w < 0) w = snd_pcm_recover(pcm, int(w), 0);
      if (w < 0) break;
      i += size_t(w);
      // The time every 5 s, as it is heard (what the device still holds taken off), so a muddy or
      // otherwise bad moment can be named (PJ_PLAY_TICK, s; 0: none).
      snd_pcm_sframes_t queued = 0;
      if (snd_pcm_delay(pcm, &queued) < 0) queued = 0;
      const double heard = (double(i) - std::max<snd_pcm_sframes_t>(queued, 0)) / kRate + startT;
      while (kTick > 0 && heard >= nextTick) {
        std::fprintf(stderr, "  %s\n", whereAt(nextTick).c_str());
        nextTick += kTick;
      }
      for (; stopNext < stopChanges.size() && heard >= stopChanges[stopNext].t; ++stopNext)
        std::fprintf(stderr, "  %s  %s\n", whereAt(stopChanges[stopNext].t).c_str(), stopChanges[stopNext].text.c_str());
      sayWords(heard);
      heardUntil(heard);
    }
    snd_pcm_drain(pcm);
    heardLive(false);
    snd_pcm_close(pcm);
    renderer.join();
    if (waits > 1) std::fprintf(stderr, "  (the rendering fell behind: %d pauses)\n", waits - 1);
    if (kneeSamples)
      std::fprintf(stderr, "  (the mix peaked at %.1f dBFS: %zu samples limited; -volume %.0f would clear them)\n",
                   20 * std::log10(mixPeak), kneeSamples,
                   std::floor(gPlayVolumeDb + 20 * std::log10(autoTarget) + 20 * std::log10(0.9f / mixPeak)));
    if (autoTarget < 1) std::fprintf(stderr, "  (the volume ramped down to level %d: -volume %d starts there)\n", autoLevel, autoLevel);
  }
  int resets = 0;
  for (auto& [id, p] : parts) {
    resets += p.ens->resets();
    if (verbose) std::fprintf(stderr, "  %s: %d notes\n", p.inst->name, p.played);
    // (the file's notes it could not play as written, and what it did with them: src/compass.h)
    if (p.ens->compass().any()) std::fprintf(stderr, "  (%s %d: %s)\n", p.inst->name, id / 128 + 1, p.ens->compass().say(p.played).c_str());
    if (p.blowups) std::fprintf(stderr, "  (%s blew up %d time%s: silenced by the guard, PJ_PART_CEIL)\n", p.inst->name, p.blowups, p.blowups > 1 ? "s" : "");
    if (std::getenv("PJ_PART_PEAKS")) std::fprintf(stderr, "  %s: largest sample %.2f (before its fader)\n", p.inst->name, p.maxPeak);
  }
  if (resets) std::fprintf(stderr, "  (state resets: %d)\n", resets);
  if (!streaming) {
    // (the song's level, by its loud passages, and a limiter for the few peaks over them: src/masterlimit.h)
    std::vector<std::pair<size_t, size_t>> blownSpans;  // (not the song's level: the limiter takes them)
    for (auto& [id, p] : parts) blownSpans.insert(blownSpans.end(), p.blownSpans.begin(), p.blownSpans.end());
    const MasterLimitReport lim = masterLimit(all, kRate, blownSpans);
    if (lim.peak > 0.98 && !lim.limiter)
      std::fprintf(stderr, "  (peak %.2f: the whole song %.1f dB down)\n", lim.peak, lim.gainDb);
    else if (lim.peak > 0.98)
      std::fprintf(stderr, "  (peak %.2f: the whole song %.1f dB down, the limiter on for %.0f ms, %.1f dB at its deepest at %d:%04.1f)\n",
                   lim.peak, lim.gainDb, lim.limitedMs, lim.deepestDb, int(lim.deepestT / 60), std::fmod(lim.deepestT, 60.0));
    if (!writeWav(outWav, all, kRate, 2)) { std::fprintf(stderr, "cannot write %s\n", outWav); return 1; }
    std::fprintf(stderr, "wrote %s\n", outWav);
  }
  return 0;
}

}  // namespace pajupilli
