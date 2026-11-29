#include "midifile.h"

#include <array>

#include "organ.h"
#include "organplan.h"
#include "heard.h"
#include "tonewheel.h"
#include "tonewheelplan.h"
#include "harpsichord.h"
#include "pianoinst.h"
#include "pianoplan.h"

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
#include "bassinst.h"
#include "cowbellplan.h"
#include "rideplan.h"
#include "zahfa.h"
#include "snaregate.h"
#include "longnote.h"
#include "rng.h"
#include "tambplan.h"
#include "keysout.h"
#include "director.h"
#include "drumkit.h"
#include "band.h"
#include "ensemble.h"
#include "fretless.h"
#include "guitarinst.h"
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
#include "knob.h"
#include "songclock.h"
#include "vmath.h"

namespace pajupilli {

namespace {

constexpr int kRate = 48000, kBlock = 64;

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
};

struct Song {
  std::vector<Event> ev;
  std::string title;
  std::string names;   // every track name and text (for the director: what the piece is called)
  int tonic = -1;      // the key's tonic, a pitch class (-1: not known)
  bool minor = false, keySigned = false;
  bool gs = false;  // a GS or General MIDI 2 file (else the drum keys below 35 are XG's)
  // The tempo map: from `t` seconds on (at `beat` quarter notes), a quarter lasts `len` s.
  struct Tempo { double t, beat, len; };
  std::vector<Tempo> tempo;
  int div = 480;       // ticks a quarter
  long barTicks = 0;   // a bar (the first time signature; 0: none given, 4/4 taken)
};

uint32_t be(const uint8_t* p, int n) {
  uint32_t v = 0;
  for (int i = 0; i < n; ++i) v = v << 8 | p[i];
  return v;
}

bool readSong(const std::string& path, Song* song, std::string* err) {
  std::ifstream f(path, std::ios::binary);
  if (!f) { *err = "cannot open " + path; return false; }
  std::vector<uint8_t> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
  std::fprintf(stderr, "%s: %zu bytes\n", path.c_str(), d.size());
  if (d.size() < 14 || std::string(d.begin(), d.begin() + 4) != "MThd") { *err = "not a MIDI file"; return false; }
  const int ntrk = int(be(&d[10], 2)), div = int(be(&d[12], 2));
  if (div & 0x8000) { *err = "SMPTE time division is not supported"; return false; }
  song->div = div;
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
        const uint8_t type = d[p++];
        const uint32_t n = var();
        if (type == 0x51 && n == 3 && p + 3 <= end) tempo.push_back({tick, be(&d[p], 3) * 1e-6 / div});
        if (type == 0x59 && n == 2 && p + 2 <= end && song->tonic < 0) {  // the key signature: sharps (flats: negative), minor
          const int sf = int8_t(d[p]);
          song->minor = d[p + 1] == 1;
          song->tonic = ((sf * 7 + (song->minor ? 9 : 0)) % 12 + 12) % 12;
          song->keySigned = true;
        }
        if ((type == 0x03 || type == 0x01) && n < 200 && song->names.size() < 4000)
          song->names += " | " + std::string(d.begin() + p, d.begin() + std::min(end, p + n));
        if (type == 0x03 && song->title.empty() && tr <= 1) song->title.assign(d.begin() + p, d.begin() + std::min(end, p + n));
        if (type == 0x58 && n >= 2 && p + 2 <= end && song->barTicks == 0)  // the time signature: a bar's ticks
          song->barTicks = long(d[p]) * div * 4 / (1L << std::min<int>(d[p + 1], 6));
        p += n;
        continue;
      }
      if (s == 0xf0 || s == 0xf7) {
        const uint32_t n = var();
        // A GS reset or a General MIDI 2 system-on: the drum keys below 35 are theirs.
        static const uint8_t kGs[] = {0x41, 0x10, 0x42, 0x12, 0x40, 0x00, 0x7f, 0x00, 0x41}, kGm2[] = {0x7e, 0x7f, 0x09, 0x03};
        if (s == 0xf0 && p + n <= end) {
          if (n >= sizeof kGs && d[p] == 0x41 && std::equal(kGs + 2, kGs + 9, d.begin() + p + 2)) song->gs = true;  // (any device number)
          if (n >= sizeof kGm2 && d[p] == 0x7e && d[p + 2] == 0x09 && d[p + 3] == 0x03) song->gs = true;
        }
        p += n;
        continue;
      }
      if (s < 0x80) break;  // corrupt
      run = s;
      const int kind = s & 0xf0;
      const int nb = kind == 0xc0 || kind == 0xd0 ? 1 : 2;
      if (p + nb > end) break;
      raw.push_back({tick, order++, s, d[p], uint8_t(nb == 2 ? d[p + 1] : 0), tr});
      p += nb;
    }
  }
  std::stable_sort(tempo.begin(), tempo.end(), [](auto& x, auto& y) { return x.first < y.first; });
  if (tempo.empty() || tempo[0].first > 0) tempo.insert(tempo.begin(), {0, 0.5 / div});
  std::sort(raw.begin(), raw.end(), [](const Raw& x, const Raw& y) { return x.tick != y.tick ? x.tick < y.tick : x.order < y.order; });
  {
    double t = 0;
    for (size_t i = 0; i < tempo.size(); ++i) {
      if (i > 0) t += (tempo[i].first - tempo[i - 1].first) * tempo[i - 1].second;
      song->tempo.push_back({t, double(tempo[i].first) / div, tempo[i].second * div});
    }
  }
  size_t k = 0;
  double t0 = 0;  // seconds at tempo[k].first
  for (const Raw& r : raw) {
    while (k + 1 < tempo.size() && tempo[k + 1].first <= r.tick) {
      t0 += (tempo[k + 1].first - tempo[k].first) * tempo[k].second;
      ++k;
    }
    song->ev.push_back({t0 + (r.tick - tempo[k].first) * tempo[k].second, r.order, r.s, r.a, r.b, r.track, r.tick});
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
    // the harmonica and the bandoneón (the tango accordion) are their own; the drawbar organs fall
    // back to the calliope's pipes.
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

// (the director's choice for a Baroque piece: the flute is the one-keyed Baroque flute)
const Instrument* gBaroqueFlute = nullptr;

const Instrument* forProgram(int prog) {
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
// the honky-tonk: not the dulcimer, the harpsichord, the electric pianos) pedalled by a plan from
// its notes (src/pianoplan.h); the file's own sustain pedal on that channel set aside, the plan's
// put among the events, to go the same way.
void planPianists(Song& song, bool baroque) {
  int prog[16] = {}, pianoN[16] = {}, otherN[16] = {};
  const Instrument* inst[16] = {};
  for (const Event& e : song.ev) {
    const int ch = e.status & 15, kind = e.status & 0xf0;
    if (kind == 0xc0) prog[ch] = e.a;
    if (kind != 0x90 || e.b == 0 || ch == 9) continue;
    const Instrument* in = forProgram(prog[ch]);
    if (in && grandPiano(*in) && std::strcmp(in->name, "dulcimer") != 0) { ++pianoN[ch]; inst[ch] = in; }
    else ++otherN[ch];
  }
  const double qpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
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
    char who[64];
    std::snprintf(who, sizeof who, "channel %d (%s)", ch + 1, inst[ch]->name);
    const PianoPedalPlan plan = planPedal(notes, qpb, baroque, 1 + ch, who);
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
    std::fprintf(stderr, "pianist: no part played by a piano with dampers\n");
    return;
  }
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
  std::vector<SettledNote> settled;         // (its notes' vibrato by the harmony)
  size_t settledNext = 0;
  float gmGain = 1;  // the program's level at the fader (src/gmlevels_data.h)
  float dirGain = 1;  // (a wind: the director's level as the player's loudness, PJ_DIRECTOR_WINDDB)
  // An organ played by a plan (organ-plan: src/organplan.h): its tracks to
  // the Pedal and the manuals, its registration by the bar.
  std::unique_ptr<OrganPlan> plan;
  size_t planNext = 0;
  std::map<int, int> manualOf;               // track -> division
  std::map<int, std::pair<int, int>> organKey;  // channel * 128 + key -> (division, key)
  // A Tonewheel by its plan (src/tonewheelplan.h): each note's division, the drawbars for the piece.
  std::unique_ptr<TonewheelPlan> hplan;
  // The brass section (src/brasssect.h): the section the part stands for, the song's harmony per onset.
  std::unique_ptr<BrassPlan> bplan;
  // The plucked double bass: the notes (key, tick) the bassist slaps (bassinst.h: planBassSlaps).
  std::set<std::pair<int, long>> slaps;
  // The lead voice's singer, who reads the part ahead and sings it (src/jazzsinger.h): the part's
  // keys do not go to its ensemble, the singer's sound is heard from a place in it.
  std::unique_ptr<JazzSinger> singer;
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

int playMidiFile(const std::string& path, const char* outWav, const RoomSpec* room, const std::string& device,
                 bool verbose, bool roomGiven) {
  Song song;
  std::string err;
  if (!readSong(path, &song, &err)) { std::fprintf(stderr, "-play: %s\n", err.c_str()); return 1; }
  if (song.ev.empty()) { std::fprintf(stderr, "-play: no events in %s\n", path.c_str()); return 1; }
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
  // Two channels (or more) on the grand piano: most likely two pianos, and no two grands are
  // alike: the first of those channels plays the bright piano (General MIDI 2, a grand too), the
  // others the grand. (The user's, 2026-11-24. PJ_PLAY_TWOGRANDS=0: all on the one grand's model.)
  if (knob("PJ_PLAY_TWOGRANDS", 1) != 0 && findInstrument("bright-piano")) {
    int prog[16] = {}, grandN[16] = {};
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) prog[ch] = e.a;
      if (kind == 0x90 && e.b > 0 && ch != 9 && prog[ch] == 0) ++grandN[ch];
    }
    int first = -1, n = 0;
    for (int ch = 0; ch < 16; ++ch)
      if (grandN[ch]) { if (first < 0) first = ch; ++n; }
    if (n >= 2) {
      for (Event& e : song.ev)
        if (e.status == (0xc0 | first) && e.a == 0) e.a = 1;
      // (and from the start: a channel is on program 1 until told otherwise)
      Event pc{0.0, -1, uint8_t(0xc0 | first), uint8_t(1), uint8_t(0)};
      song.ev.insert(song.ev.begin(), pc);
      std::fprintf(stderr, "  (%d channels on the grand piano: channel %d plays the bright piano)\n", n, first + 1);
    }
  }
  // A file played hot throughout (every note near 127: a sequencer's default,
  // a keyboard with a hard curve) has no loudness to spare: its velocities
  // are scaled together until the median is 96 (PJ_PLAY_VELMEDIAN), keeping
  // their ratios (a constant few dB down on the GM curve, and softer strokes).
  // A file with real dynamics (a median of 40 .. 80) is played as it is.
  {
    static const double kMedian = std::getenv("PJ_PLAY_VELMEDIAN") ? std::atof(std::getenv("PJ_PLAY_VELMEDIAN")) : 96;
    std::vector<int> v;
    for (const Event& e : song.ev)
      if ((e.status & 0xf0) == 0x90 && e.b > 0) v.push_back(e.b);
    if (!v.empty()) {
      std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
      const int med = v[v.size() / 2];
      if (med > kMedian) {
        const double k = kMedian / med;
        for (Event& e : song.ev)
          if ((e.status & 0xf0) == 0x90 && e.b > 0) e.b = uint8_t(std::clamp(int(std::lround(e.b * k)), 1, 127));
        std::fprintf(stderr, "velocities: median %d, scaled by %.2f (%.1f dB)\n", med, k, 33.3 * std::log10(k));
      }
    }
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
    double best = -1e9, total = 0;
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
        if (r > best) { best = r; bt = t; bm = m; }
      }
    if (!song.keySigned || (song.tonic == 0 && !song.minor)) { song.tonic = bt; song.minor = bm; }
    SongClock::get().tonic = song.tonic;
    SongClock::get().minor = song.minor;
  }
  // Which snare the drummer plays. The usual file: sticks. A file whose band
  // has a piano and an upright bass (General MIDI programs 1 .. 4, and 33 or
  // the fretless 36, with notes on them) is a jazz group: the brushed snare. A file that selects a
  // Brush kit gets the brushes whatever its band.
  bool jazzBand = false;
  {
    int pr[16] = {};
    bool piano = false, upright = false;
    for (const Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0 && ch != 9) {
        piano |= pr[ch] <= 3;
        upright |= pr[ch] == 32 || pr[ch] == 35;  // (acoustic; fretless too: what a sequenced upright is often set to)
      }
    }
    jazzBand = piano && upright;
    gJazzUpright = jazzBandFile() = jazzBand;
  }
  auto kitOf = [&](int program) {
    if (brushKitWanted() || kitFor(program) == Kit::kBrush) return Kit::kBrush;
    return jazzBand ? Kit::kJazz : Kit::kStandard;
  };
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
    std::vector<CymbalSwirl> sw = planCymbalSwirls(notes, tm, song.gs);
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
          int after = 0, open = 0;
          for (Event& e : song.ev) {
            if ((e.status & 15) != 9 || (e.status & 0xf0) != 0x90 || e.b == 0) continue;
            if (e.t > final + 0.03) { e.skip = true; ++after; }
            else if (e.t > final - 0.95 * beat && e.t < final - 0.03) { e.skip = true; ++open; }
          }
          uint64_t tick = 0;
          for (const Event& e : song.ev)
            if (e.t <= final - 2 * beat) tick = e.tick;
          for (int q = 0; q < 3; ++q) {
            const double t = final - 2 * beat + q * beat / 3;
            song.ev.push_back({t, 0, uint8_t(0x99), uint8_t(38), uint8_t(std::clamp(int(bandVel(final - 1, final)) - 14 + 9 * q, 24, 100))});
            song.ev.back().tick = tick;
            song.ev.push_back({t + 0.08, 0, uint8_t(0x89), uint8_t(38), uint8_t(0)});
            song.ev.back().tick = tick;
          }
          std::fprintf(stderr, "  (the ending: a triplet on the snare into the last beat, the beat before the final note left open (%d strokes), nothing after it (%d strokes))\n",
                       open, after);
        }
        bool struck = false;
        for (const DrumPlanNote& nn : notes)
          if (nn.drum && std::fabs(nn.t - final) < 0.05 && (nn.key == 35 || nn.key == 36 || nn.key == 38 || nn.key == 40 || nn.key == 49 || nn.key == 57)) struck = true;
        if (!struck && (jazzBand || brushKitWanted())) {
          uint64_t tick = 0;
          for (const Event& e : song.ev)
            if (e.t <= final) tick = e.tick;
          // (as loud as the band's last notes ask: a little over them, the crash under them)
          const int lv = int(bandVel(final - 1, final));
          const int hit[3][2] = {{36, std::clamp(lv + 14, 40, 110)}, {38, std::clamp(lv + 8, 36, 104)}, {49, std::clamp(lv - 6, 28, 92)}};
          for (const auto& h : hit) {
            song.ev.push_back({final, 0, uint8_t(0x99), uint8_t(h[0]), uint8_t(h[1])});
            song.ev.back().tick = tick;
            song.ev.push_back({final + 0.25, 0, uint8_t(0x89), uint8_t(h[0]), uint8_t(0)});
            song.ev.back().tick = tick;
          }
          std::fprintf(stderr, "  (the ending: the snare, the bass drum and a crash on the final note, %.1f s)\n", final);
          std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
        }
      }
    }
    for (const CymbalSwirl& s : sw) {
      std::fprintf(stderr, "  (the brushes: a swirl on the %s, bars %d-%d, %.1f-%.1f s, velocity %d)\n",
                   s.key == kKeySwirlRide ? "ride" : s.key == kKeySwirlCrash2 ? "crash (18\")" : "crash (16\")", s.bar0 + 1, s.bar0 + s.bars, s.on, s.off, s.velocity);
      uint64_t tick = 0;
      for (const Event& e : song.ev)
        if (e.t <= s.on) tick = e.tick;
      for (int k : {s.key, kKeyRightHandAway}) {
        song.ev.push_back({s.on, 0, uint8_t(0x99), uint8_t(k), uint8_t(s.velocity)});
        song.ev.back().tick = tick;
        song.ev.push_back({s.off, 0, uint8_t(0x89), uint8_t(k), uint8_t(0)});
        song.ev.back().tick = tick;
      }
    }
    if (!sw.empty())
      std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
  }
  // The cowbell player (cowbellplan.h): each key 56 a stroke it chooses, on the mouth or toward
  // the crown, open or muted by the hand, from the meter and the band; sent as its own keys.
  {
    std::vector<DrumPlanNote> notes;
    std::vector<size_t> bell;
    int pr[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      else if (kind == 0x90 && e.b > 0 && !e.skip) {
        if (ch == 9 && e.a == 56) bell.push_back(i);
        notes.push_back({e.t, e.a, e.b, ch == 9, kitOf(pr[9])});
      }
    }
    if (!bell.empty()) {
      std::vector<DrumTempo> tm;
      for (const Song::Tempo& x : song.tempo) tm.push_back({x.t, x.beat, x.len});
      std::string said;
      const std::vector<CowbellStroke> st = planCowbell(notes, tm, &said);
      int sent = 56;
      for (size_t i = 0, j = 0; i < song.ev.size(); ++i) {
        Event& e = song.ev[i];
        if ((e.status & 15) != 9 || e.a != 56) continue;
        const int kind = e.status & 0xf0;
        if (j < bell.size() && i == bell[j]) {
          if (st[j].skip) e.skip = true;
          sent = e.a = uint8_t(st[j].key);
          e.b = uint8_t(st[j].velocity);
          ++j;
        } else if (kind == 0x80 || (kind == 0x90 && e.b == 0)) {
          e.a = uint8_t(sent);
        }
      }
      if (!said.empty()) std::fprintf(stderr, "%s\n", said.c_str());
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
    di.tonic = song.tonic;
    di.minor = song.minor;
    for (const Song::Tempo& x : song.tempo) di.tempo.push_back({x.t, x.beat, x.len});
    struct Span { size_t on, off; const Instrument* inst; int program, bend; bool moved = false; };
    int wheel[16] = {};
    std::vector<Span> spans;
    std::map<int, size_t> open;  // channel * 128 + key -> its span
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
      if (kind == 0x90 && e.b > 0) {
        if (ch == 9) di.drums.push_back({long(e.tick), e.a});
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
        if (const Instrument* w = spans.back().inst) di.pluck[ch] |= harpsichord(*w);
        if (const Instrument* w = spans.back().inst)
          di.flute[ch] |= w->kind == Kind::kFlute || w->kind == Kind::kDuct || w->kind == Kind::kEndBlown;
      }
    }
    std::vector<size_t> order;
    for (size_t k = 0; k < spans.size(); ++k)
      if (spans[k].off != spans[k].on && song.ev[spans[k].off].tick > song.ev[spans[k].on].tick) order.push_back(k);
    std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return song.ev[spans[a].on].tick < song.ev[spans[b].on].tick; });
    for (size_t k : order) {
      const Event& on = song.ev[spans[k].on];
      di.notes.push_back({long(on.tick), long(song.ev[spans[k].off].tick), on.status & 15, on.a, on.b});
      di.maqam.notes.push_back({long(on.tick), long(song.ev[spans[k].off].tick), on.status & 15, on.a, spans[k].program, spans[k].bend, spans[k].moved});
    }
    di.jazzBand = jazzBand;
    {  // (what it is called: the file's name, its folder's, its titles and tracks)
      std::string p = path;
      const size_t a = p.rfind('/'), b = a == std::string::npos || a == 0 ? std::string::npos : p.rfind('/', a - 1);
      di.maqam.text = (b == std::string::npos ? p : p.substr(b + 1)) + song.names;
    }
    dir = direct(di);
    std::fprintf(stderr, "%s\n", dir.summary.c_str());
    jazzPiece() = dir.jazz;
    ampedPiece() = dir.amped;
    rotaryRoom() = dir.sparse || dir.ballad;
    std::fprintf(stderr, "  (the director: %s)\n", dir.jazzWhy.c_str());
    // The maqam and the iqa' (src/maqam.h, src/iqa.h): the whole band's tuning, set before any
    // instrument is built or calibrated; its rhythm, for the players of the percussion.
    keyTuning() = dir.maqam.tuning;
    iqaPiece() = dir.iqa;
    // (the file's own steady quarter tones, now the tuning's: the wheel lets go of them)
    if (dir.maqam.tuning.on && dir.maqam.ownTones) {
      int freed = 0, kept = 0;
      for (int ch = 0; ch < 16; ++ch) {
        if (ch == 9) continue;
        std::map<int, int> down;   // keys sounding
        size_t w = SIZE_MAX;       // the wheel event in force
        bool mine = false, other = false;  // (notes under it: of those tones alone, of others)
        auto settle = [&] {
          if (w == SIZE_MAX) return;
          Event& e = song.ev[w];
          const double c = ((e.b << 7 | e.a) - 8192) * 200.0 / 8192;
          if (std::fabs(c) >= 35 && std::fabs(c) <= 65) {
            if (mine && !other) { e.a = 0; e.b = 64; ++freed; }
            else if (mine) ++kept;
          }
        };
        auto see = [&](int key) {
          const double c = w == SIZE_MAX ? 0 : ((song.ev[w].b << 7 | song.ev[w].a) - 8192) * 200.0 / 8192;
          (dir.maqam.absorbed[key % 12] && std::fabs(c - keyTuning().cents[key % 12]) < 15 ? mine : other) = true;
        };
        for (size_t i = 0; i < song.ev.size(); ++i) {
          const Event& e = song.ev[i];
          if ((e.status & 15) != ch) continue;
          const int kind = e.status & 0xf0;
          if (kind == 0xe0) {
            settle();
            w = i;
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
      for (const Event& e : song.ev) {
        const int ch = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pr16[ch] = e.a;
        if (kind != 0x90 || e.b == 0) continue;
        if (ch == 9) {
          if (first < 0) { first = long(e.tick); drumProg = pr16[9]; }
          last = long(e.tick);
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
        ks.brassSection |= p == 61;
        ks.electricBass |= p >= 33 && p <= 39;
        ks.uprightBass |= p == 32;
        ks.organ |= p >= 16 && p <= 18;
      }
      for (int c = 0; c < 16; ++c) { ks.parts += chan[c]; ks.horns += horn[c]; ks.orchestral += orch[c]; }
      ks.brushes = first >= 0 && kitOf(drumProg) == Kit::kBrush;
      const double beats = first >= 0 ? std::max(1.0, double(last - first) / song.div) : 1;
      ks.kicksPerBeat = kicks / beats;
      if (!kv.empty()) {
        std::nth_element(kv.begin(), kv.begin() + kv.size() / 2, kv.end());
        ks.kickVel = kv[kv.size() / 2];
      }
      ks.kickOnBeat = kicks ? double(onBeat) / kicks : 0;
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
          sg.brushes |= kitOf(prs[9]) != Kit::kStandard || prs[9] == 48;
          while (tm + 1 < song.tempo.size() && song.tempo[tm + 1].beat <= beat) ++tm;
          if (!song.tempo.empty()) quarter.push_back(song.tempo[tm].len);
        }
        sg.bpm = ks.bpm;
        if (!quarter.empty()) {
          std::nth_element(quarter.begin(), quarter.begin() + quarter.size() / 2, quarter.end());
          sg.bpm = 60 / std::max(0.05, quarter[quarter.size() / 2]);
        }
        std::fputs(planDrumGates(sg).c_str(), stderr);
      }
    }
    // The flutes of a Baroque piece played on the Baroque flute (PJ_BAROQUE_FLUTE, 1; 0: never,
    // 2: always where it can): the director read the piece as Baroque, or the file is named by a
    // Baroque catalogue (BWV, HWV, TWV, BuxWV, RV: Bach, Handel, Telemann, Buxtehude, Vivaldi). Only
    // if every flute note is in its compass (D4 .. D6: it has no third octave, and a note folded
    // down is a wrong note), and not when -reinstrument says what the flute is.
    {
      static const double kBf = knob("PJ_BAROQUE_FLUTE", 1.0);
      std::string base = path.substr(path.find_last_of('/') + 1);
      for (char& ch : base) ch = char(std::tolower((unsigned char)ch));
      bool catalogue = false;
      for (const char* cat : {"bwv", "hwv", "twv", "buxwv", "rv"})
        for (size_t at = base.find(cat); at != std::string::npos && !catalogue; at = base.find(cat, at + 1)) {
          size_t k = at + std::strlen(cat);
          while (k < base.size() && (base[k] == ' ' || base[k] == '_' || base[k] == '-' || base[k] == '.')) ++k;
          catalogue = k < base.size() && std::isdigit((unsigned char)base[k]) && (at == 0 || !std::isalpha((unsigned char)base[at - 1]));
        }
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
        for (int k : {int(kCueVibDepth), int(kCueVibDelay), int(kCueVibRate), int(kCuePhraseEnd), int(kCueTongue)}) v.v[k] = dir.cues[q].v[k];
        v.v[kCueOnly] = 1;
        on.cue = int(dir.cues.size());
        dir.cues.push_back(v);
        ++planned;
      }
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
        on.cue = int(q);
        if (c.v[kCueLength] != 1) off.tick = on.tick + uint64_t(std::max(1.0, double(off.tick - on.tick) * c.v[kCueLength]));  // (over 1: a harpsichord's over-legato, the director's)
        // Key velocity: the emphasis for all; the level too where velocity is the loudness.
        double g = 1 + 0.22 * c.v[kCueAccent];
        if (sp.inst && !velocityAsGain(*sp.inst)) g *= 1 + 1.1 * (c.v[kCueLevel] - 0.5);
        on.b = uint8_t(std::clamp(int(std::lround(on.b * g)), 1, 127));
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
    } else if (dir.self) {
      // The winds' own reading: their notes' cues (the emphasis, the vibrato; a quantized file's
      // lengths, its breaths and sighs: a played one keeps its own but for the breaths) and their
      // levels, at the file's own times.
      bool moved = false;
      for (size_t q = 0; q < order.size(); ++q) {
        const Span& sp = spans[order[q]];
        const Event& on0 = song.ev[sp.on];
        const int ch = on0.status & 15;
        if (dir.level[ch].empty()) continue;  // (not a wind line of its own)
        const Cue& c = dir.cues[q];
        Event& on = song.ev[sp.on];
        Event& off = song.ev[sp.off];
        on.cue = int(q);
        if (dir.gridded && q < dir.onShift.size() && (dir.onShift[q] || dir.offShift[q])) {
          on.tick = uint64_t(std::max(0L, long(on.tick) + dir.onShift[q]));
          off.tick = std::max(on.tick + 1, uint64_t(std::max(0L, long(off.tick) + dir.offShift[q])));
          on.t = secAt(di.tempo, song.div, on.tick);
          off.t = secAt(di.tempo, song.div, off.tick);
          moved = true;
        }
        const float len = dir.gridded ? c.v[kCueLength] : std::min(1.0f, std::max(c.v[kCueLength], c.v[kCueLegato] > 0 ? 1.0f : 0.83f));
        if (len < 1 && off.t > on.t) {
          off.t = on.t + (off.t - on.t) * len;
          off.tick = on.tick + uint64_t(std::max(1.0, double(off.tick - on.tick) * len));
          moved = true;
        }
        if (q < dir.keyVel.size() && dir.keyVel[q] > 0) on.b = uint8_t(dir.keyVel[q]);  // (its line is in the level: src/velline.h)
        on.b = uint8_t(std::clamp(int(std::lround(on.b * (1 + 0.22 * c.v[kCueAccent]))), 1, 127));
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
  bool drumsGridded = false, jazzTime = false;
  std::vector<Groove> grooves;  // (a jazz piece's, by 8 bars: planGrooves)
  std::string groovesSaid;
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
    bool walking = false;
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
        const double q = double(e.tick) / song.div;
        if (ch == 9) {
          const long bar = long(std::floor(q / bpb));
          drumBars.insert(bar);
          rideOn += e.a == 51 || e.a == 59 || e.a == 53;
          const double in = q - bar * bpb;
          if (e.a >= 37 && e.a <= 40) snare[bar] |= (std::fabs(in - 1) < 0.1 ? 1 : 0) | (std::fabs(in - 3) < 0.1 ? 2 : 0);
        } else {
          low[ch].first += e.a;
          ++low[ch].second;
          auto& l = bassLine[ch];
          if (l.empty() || long(e.tick) != l.back().first) l.push_back({long(e.tick), e.a});
        }
      }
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
        for (auto& [bar, m] : snare) back += m == 3;
        const double steps = double(line->size() - 1);
        walking = move >= 0.33 * steps && quick <= 0.45 * steps && back < 0.4 * drumBars.size() && rideOn >= 3.0 * drumBars.size();
      }
    }
    const bool jazz = (jazzPiece() || jazzBand) && walking;
    jazzTime = (jazzPiece() || jazzBand) && (walking || (half + third >= 16 && third >= 0.6 * (half + third)));
    const bool straight = half >= 16 && half >= 3 * third && grid >= 0.7 * ons;
    const bool isLatin = latin >= 16 || cross >= 32 || latinName;
    if (jazzTime) {  // (the grooves by phrase: the band's level, the bass's notes a bar, the sixteenth runs)
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      struct Acc { double vel = 0; int n = 0, bass = 0; std::set<long> runBeats; };
      std::vector<Acc> acc;
      std::map<std::pair<int, long>, int> six;
      int pp[16] = {};
      for (const Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pp[ch] = e.a;
        if ((e.status & 0xf0) != 0x90 || e.b == 0 || ch == 9) continue;
        const double b = beatAt(e.t), f = b - std::floor(b);
        const size_t ph = size_t(std::max(0.0, std::floor(b / bpb / 8)));
        if (acc.size() <= ph) acc.resize(ph + 1);
        if (ch == bassCh || (bassCh < 0 && pp[ch] >= 32 && pp[ch] <= 39)) ++acc[ph].bass;
        acc[ph].vel += e.b;
        ++acc[ph].n;
        if (std::fabs(f - 0.25) < 0.03 || std::fabs(f - 0.75) < 0.03) ++six[{ch, long(std::floor(b))}];
      }
      for (auto& [k, c] : six) {
        auto at = [&](long q) { auto it = six.find({k.first, q}); return it == six.end() ? 0 : it->second; };
        if (at(k.second - 1) + c + at(k.second + 1) >= 3) {
          const size_t ph = size_t(std::max(0.0, std::floor(k.second / bpb / 8)));
          if (ph < acc.size()) acc[ph].runBeats.insert(k.second);
        }
      }
      std::vector<GroovePhrase> gp(acc.size());
      for (size_t i = 0; i < acc.size(); ++i) {
        if (acc[i].n > 0) gp[i].level = acc[i].vel / acc[i].n;
        gp[i].bassPerBar = acc[i].bass / 8.0;
        gp[i].runShare = acc[i].runBeats.size() / (8 * bpb);
      }
      grooves = planGrooves(gp, &groovesSaid);
    }
    if (jazz && straight && !isLatin && knob("PJ_SWING", 1.0) > 0) {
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
      //   - the drummer's float: the two bars before a 32-bar top, the drums and bass straight, in
      //     about one chorus of three (PJ_SWING_FLOAT), never in the first chorus or the last 8 bars.
      const double bpb = song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0;
      std::map<long, int> rhythmBar, otherBar;
      std::map<int, std::vector<std::pair<double, size_t>>> lines;  // (a part's onsets: beat, event)
      double lastBeat = 0;
      std::set<std::pair<int, long>> tripletBeat, halfBeat;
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
          if (std::fabs(f - 0.5) < 0.02) halfBeat.insert({ch, long(std::floor(b))});
          const bool rh = ch == 9 || ch == bassCh || (pp[ch] >= 32 && pp[ch] <= 39);
          ++(rh ? rhythmBar : otherBar)[bar];
          if (!rh) {
            auto& l = lines[ch];
            if (l.empty() || b - l.back().first > 0.04) l.push_back({b, i});  // (a chord's notes: one onset)
          }
        }
      }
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
        for (long top = 64; top <= lastBar - 8; top += 32)
          if (rf.unit() < kFloat && rhythmBar.count(top - 2) && rhythmBar.count(top - 1)) {
            for (long q = long(std::ceil((top - 2) * bpb)); q < long(std::ceil(top * bpb)); ++q) rhythmStraight.insert(q);
            ++floats;
            breaths.push_back(top);
          }
      }
      // The dynamics in the swing (the owner, 2026-11-28): louder wider, softer straighter. The
      // band's level over the bar before (the pitched parts' mean velocity) against the piece's
      // median: the ratio x (1 + 0.012 per velocity), 0.75 .. 1.2 (PJ_SWING_DYN scales the slope);
      // a sudden drop flattens at once. The horns' lay-back with it (none when soft).
      std::vector<double> pbeat, psum = {0};
      for (const Event& e : song.ev)
        if ((e.status & 0xf0) == 0x90 && e.b > 0 && (e.status & 15) != 9) {
          pbeat.push_back(beatAt(e.t));
          psum.push_back(psum.back() + e.b);
        }
      auto levelAt = [&](double b) {
        const size_t a = std::lower_bound(pbeat.begin(), pbeat.end(), b - bpb) - pbeat.begin();
        const size_t z = std::lower_bound(pbeat.begin(), pbeat.end(), b + 0.01) - pbeat.begin();
        return z >= a + 3 ? (psum[z] - psum[a]) / double(z - a) : -1.0;
      };
      double levelMed = -1;
      {
        std::vector<double> l;
        for (double b : pbeat)
          if (const double x = levelAt(b); x >= 0) l.push_back(x);
        if (!l.empty()) { std::nth_element(l.begin(), l.begin() + l.size() / 2, l.end()); levelMed = l[l.size() / 2]; }
      }
      // The director's course of the swing through the piece (swingCourse: dx/dt = (T - x) / tau,
      // src/rideplan.h). The target T by the beat: the phrase's groove x the dynamics, 0 in a break
      // and in the last two beats into the final note (the band lands together, unswung); the
      // rhythm section's also 0 in its float. The dynamics (the owner's model): the band's level
      // against the piece's own mezzo forte (its median), d = (level - median) / 24 in -1 .. 1, the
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
        const size_t gq = size_t(std::floor(q / bpb / 8));
        const double gs = gq < grooves.size() ? grooves[gq].swing : 1.0;
        const double lv = levelMed > 0 ? levelAt(double(q)) : -1.0;
        dynAt[q] = lv >= 0 ? 1 + kDyn * std::clamp((lv - levelMed) / 24, -1.0, 1.0) : 1.0;
        tAll[q] = allStraight.count(q) ? 0.0 : gs * dynAt[q];
        tRh[q] = rhythmStraight.count(q) ? 0.0 : tAll[q];
      }
      for (long q = 0; q + 1 < beats; ++q) {  // (into a straight passage over the beat before: half way)
        if (allStraight.count(q + 1) && !allStraight.count(q)) tAll[q] *= 0.5;
        if (rhythmStraight.count(q + 1) && !rhythmStraight.count(q)) tRh[q] = std::min(tRh[q], 0.5 * tAll[q]);
      }
      std::vector<double> beatSec(beats);
      for (long q = 0; q < beats; ++q) beatSec[q] = timeAtBeat(q + 1.0) - timeAtBeat(double(q));
      const std::vector<double> xAll = swingCourse(tAll, beatSec), xRh = swingCourse(tRh, beatSec);
      double xlo = 9, xhi = 0;
      int pg[16] = {};
      double rd = 0, rp = 0, n = 0, np = 0;
      for (Event& e : song.ev) {
        const int ch = e.status & 15;
        if ((e.status & 0xf0) == 0xc0) pg[ch] = e.a;
        const double len = lenAt(e.t), b = beatAt(e.t), f = b - std::floor(b);
        const long q = std::clamp(long(std::floor(b)), 0L, beats - 1);  // (all by the beat: a note and its end within it alike)
        const double r = drummerSwing(bpmAt[q]);
        const bool rhythm = ch == 9 || ch == bassCh || (pg[ch] >= 32 && pg[ch] <= 39);
        const bool note = (e.status & 0xe0) == 0x80;  // (a note-on or a note-off: their key)
        const double rr = rhythm ? r : instrumentSwing(bpmAt[q], pg[ch], note ? e.a : 60);
        // (a part's own sixteenth runs: even, with a beat's ramp into them)
        auto run = [&](long k) { return !rhythm && partStraight.count({ch, k}) ? 1.0 : 0.0; };
        // (a beat the part writes in triplets, with nothing at the half, is already swung: left whole,
        // so a note never ends before it begins)
        const double mix = tripletBeat.count({ch, q}) && !halfBeat.count({ch, q}) ? 1.0 : std::max(run(q), 0.5 * run(q + 1));
        const double x = (rhythm ? xRh : xAll)[q], dyn = dynAt[q];
        xlo = std::min(xlo, x); xhi = std::max(xhi, x);
        e.t += (swingWarp(f, 1 + (rr - 1) * x * (1 - mix)) - f) * len;
        // The horns lay back behind the rhythm section (their swing is in the phrasing, not the gap);
        // soft, they sit on the beat; loud, up to twice as far back.
        static const double kLayback = knob("PJ_SWING_LAYBACK_MS", 8) * 1e-3;
        if (e.status < 0xf0 && !rhythm && pg[ch] >= 56 && pg[ch] <= 79) e.t += kLayback * std::clamp((dyn - 0.75) / 0.25, 0.0, 2.0);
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
      std::fprintf(stderr, "  (swung: the file's eighths written straight (%d at the half beat, %d at two thirds); as played, on average: the drums and bass at %.2f : 1, the others' notes at %.2f (the keyboards by hand, the horns straightest and laid back))\n",
                   half, third, rd / std::max(1.0, n), rp / std::max(1.0, np));
      std::fprintf(stderr, "  (played straight inside the swing: %zu beats of a part's even runs (sixteenths, quintolas, septuplets ..; their heads accented), %d ensemble breaks, the drummer's float before %d chorus tops; a breath of %.0f ms before the band comes back in, %zu times)\n",
                   partStraight.size(), breaks, floats, breathMs, breaths.size());
      std::fprintf(stderr, "  (the director's swing course (dx/dt = (T - x) / tau, 60 ms flattening, 300 ms deepening: the groove, the dynamics, the straight passages, the last beats unswung): its depth %.2f .. %.2f; the tempo anticipated %.2f s, %.0f .. %.0f bpm)\n",
                   xlo, xhi, kAhead, bpmLo, bpmHi);
    } else if (jazz && straight && isLatin) {
      std::fprintf(stderr, "  (not swung: straight eighths in a Latin piece)\n");
    }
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
    const std::vector<RideStroke> rs = planRide(notes, tm, song.barTicks > 0 ? double(song.barTicks) / song.div : 4.0, drumsGridded, grooves, &said);
    bool moved = false;
    for (size_t j = 0; j < mine.size() && j < rs.size(); ++j) {
      Event& e = song.ev[mine[j]];
      e.b = uint8_t(std::clamp(rs[j].velocity, 1, 127));
      if (rs[j].drop) e.skip = true;
      if (rs[j].dt != 0) { e.t = std::max(0.0, e.t + rs[j].dt); moved = true; }
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    if (!groovesSaid.empty()) std::fprintf(stderr, "  (%s)\n", groovesSaid.c_str());
    if (!said.empty()) std::fprintf(stderr, "  (%s)\n", said.c_str());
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
        if (in && in->design && in->design->pipes) {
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
        if (ch == 9) continue;
        open[ch * 128 + e.a] = ns.size();
        ns.push_back({e.t, e.t + 1, ch, e.a, e.b, e.cue, forProgram(pr[ch])});
      } else if (ch != 9) {
        auto it = open.find(ch * 128 + e.a);
        if (it != open.end()) { ns[it->second].off = std::max(ns[it->second].on, e.t); open.erase(it); }
      }
    }
    std::sort(ons.begin(), ons.end());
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
    Rng ownRng(4242);
    for (int k = int(ns.size()) - 1; k >= 0; --k) {
      nextOf[k] = last[ns[k].ch];
      last[ns[k].ch] = k;
    }
    for (size_t k = 0; k < ns.size(); ++k) {
      const N& x = ns[k];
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
      double above = 0;
      for (size_t j = 0; j < ns.size(); ++j) {
        const N& y = ns[j];
        if (y.ch == x.ch) continue;
        if (!padCh[y.ch] && std::fabs(y.on - x.on) < 0.15 && y.off - y.on >= 0.6 * len) { padCh[y.ch] = true; ++pad; }
        if (y.on > x.on + 0.02 && y.on < x.off && y.key > x.key + 2) above += 1;
      }
      above /= std::max(0.25, len);
      if (above >= 1.5) ramp *= 0.5;
      if (ramp < 0.6) ramp = 0;
      run[x.ch] = len >= 1.2 && x.on - runEnd[x.ch] < 1.0 ? run[x.ch] + 1 : 0;
      if (len >= 1.2) runEnd[x.ch] = x.off;
      const double grow = pad >= 2 ? 0.0 : run[x.ch] == 0 ? 1.0 : run[x.ch] == 1 ? 0.7 : 0.5;
      c.v[kCueOwnLen] = float(line ? len : 0.0);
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
        c.v[kCuePhraseEnd] = 0;
        c.v[kCueLevelEnd] = std::max(c.v[kCueLevelEnd], c.v[kCueLevel]);
        if (c.v[kCueVibDepth] < 0.8f) {
          c.v[kCueVibDepth] = 1;
          c.v[kCueVibDelay] = float(std::max(double(c.v[kCueVibDelay]), std::min(0.45 * len, 1.5)));
          if (c.v[kCueVibRate] <= 0) c.v[kCueVibRate] = 1;
        } else {
          c.v[kCueVibDelay] = float(std::min(double(c.v[kCueVibDelay]), 0.5 * len));
        }
        // (the director's level curve kept from sinking under the note's start while it sounds)
        auto& lc = dirLevel[x.ch];
        if (!lc.empty()) {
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
      // The other winds' and the strings' long notes (not the pan flute's, the bottles': their player
      // shapes its own), through the part's level, as the director's swells come (src/longnote.h).
      {
        const Instrument* wi = x.inst;
        const bool wind = wi && (wi->kind == Kind::kFlute || wi->kind == Kind::kDuct || wi->kind == Kind::kEndBlown || wi->reed() || wi->lip()) &&
                          std::strcmp(wi->family, "bagpipe") != 0 && !(wi->design && wi->design->pipes);
        if (wind || (wi && bowedBass(*wi))) {
          const LongShape sh = longShape(c, kOwnExp, kOwnCresc, kOwnDecr, 0.9, c.v[kCuePhraseEnd] > 0.5f && c.v[kCuePhraseEnd] < 1.5f, ownRng.uniform());
          if (sh.on && (sh.exp > 0.005 || sh.cresc > 0.005 || sh.decr > 0.005)) {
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
    for (auto& oc : ownLevel) std::stable_sort(oc.begin(), oc.end());
  }
  // The zahfa (src/zahfa.h): in a maqam, the slides of the parts that play a line on what can slide. A
  // bowed string's, a voice's, a synth's are the wheel's turns (a channel with its own is left
  // alone); a wind's a cue to its player, and the note before held into it. The note a slide
  // settles on: the hazzah.
  if (tunedToMaqam() && dir.maqam.tonic >= 0 && !dir.maqam.maqam.empty()) {
    struct Ln { SlideNote n; size_t on, off; };
    std::vector<Ln> line[16];
    std::map<int, std::pair<size_t, int>> open;  // channel * 128 + key -> its on (event), its place in the line
    bool wheel[16] = {};
    int pr[16] = {}, over[16] = {};
    for (size_t i = 0; i < song.ev.size(); ++i) {
      const Event& e = song.ev[i];
      const int ch = e.status & 15, kind = e.status & 0xf0;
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
        Ln l{{e.t, e.t + 0.1, e.a, {}}, i, i};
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
        const double full = s.cents > 0 ? a.n.means.up : a.n.means.down;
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
    std::fprintf(stderr, "  (%s's dums and teks brought out on %d strokes)\n", dir.iqa.name, leaned);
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
  // An instrument may want its note early: what its player does before the
  // sound falls on the beat (a maraca's seeds sliding before the slap) takes
  // time. Its notes' events are moved that much earlier (noteLead), and the
  // player lands the note that much after it is told. A double bassist plays
  // a little ahead of the beat, the sound early too (noteAhead).
  {
    int pr[16] = {};
    bool moved = false;
    for (Event& e : song.ev) {
      const int ch = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) pr[ch] = e.a;
      if (kind != 0x90 && kind != 0x80) continue;
      const Instrument* in = nullptr;
      if (ch == 9) {
        const Drum dr = drumFor(e.a, kitOf(pr[ch]), song.gs);
        in = dr.inst ? findInstrument(dr.inst) : nullptr;
      } else {
        in = forProgram(pr[ch]);
      }
      const double lead = in ? noteLead(*in) + noteAhead(*in, e.a) : 0;  // (noteAhead: played early, not waited out)
      if (lead > 0) { e.t = std::max(0.0, e.t - lead); moved = true; }
    }
    if (moved) std::stable_sort(song.ev.begin(), song.ev.end(), [](const Event& a, const Event& b) { return a.t < b.t; });
    noteLeadsApplied() = true;
  }
  if (gPianist) planPianists(song, dir.acts && dir.style == Direction::kBaroque);  // (-pianist: the pedalling planned)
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
      } else if ((kind == 0x80 || kind == 0x90 || kind == 0xa0) && !keep[ch * 128 + e.a]) {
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
  std::map<int, int> noteOwner;  // channel * 128 + key -> part
  // Each note keeps its voice past its key's release while it dies away:
  // the voices a part needs are the notes sounding at once with their tails.
  static const double kTail = std::getenv("PJ_PLAY_TAIL") ? std::atof(std::getenv("PJ_PLAY_TAIL")) : 1.5;  // s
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
      const Drum dr = drumFor(key, kitOf(prog[ch]), song.gs);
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
    } else if (kind == 0x80 || (kind == 0x90 && e.b == 0)) {
      auto it = noteOwner.find(ch * 128 + e.a);
      if (it != noteOwner.end()) {
        --sounding[it->second];
        busy[it->second].push_back({e.t + kTail, -1});
        noteOwner.erase(it);
      }
    }
  }
  for (auto& [k, id] : noteOwner) busy[id].push_back({song.ev.back().t + kTail, -1});  // (never released)
  for (auto& [id, marks] : busy) {
    std::sort(marks.begin(), marks.end(), [](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : a.second < b.second; });
    int now = 0, most = 1;
    for (auto& [t, d] : marks) most = std::max(most, now += d);
    if (parts.count(id)) parts[id].maxPoly = most;
  }
  if (!song.title.empty()) std::fprintf(stderr, "%s\n", song.title.c_str());
  std::fprintf(stderr, "%.1f s, %zu parts%s:\n", song.ev.back().t, parts.size(),
               jazzBand ? " (a piano and an upright bass: the snare with brushes)" : "");
  for (auto& [id, p] : parts)
    if (std::strncmp(p.inst->name, "harpsichord", 11) == 0 && !std::getenv("PJ_HPSI_TUNING")) {
      static const char* const kNames[12] = {"C", "C#", "D", "E-flat", "E", "F", "F#", "G", "A-flat", "A", "B-flat", "B"};
      std::fprintf(stderr, "  (the harpsichord tuned just, on %s%s: %s)\n", kNames[song.tonic], song.minor ? " minor" : "",
                   song.keySigned ? "the file's key signature" : "the key its notes fit best");
      break;
    }
  // An organ plays in a church, unless -room said otherwise. The timpani belong to a symphony hall
  // (research/timpani.md 12.8b): a piece with timpani plays there, and its organ is then a concert
  // hall's organ, not the timpani brought into a church.
  if (!roomGiven) {
    bool organ = false, timpani = false;
    for (auto& [id, p] : parts) {
      if (std::strcmp(p.inst->family, "organ") == 0) organ = true;
      if (id / 128 != 9 && id % 128 == 47) timpani = true;  // (General MIDI program 48, counted from 0)
    }
    if (timpani) {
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
      if (!on.empty() && organIsContinuo(on, company) && organCompanyIsChamber(company)) {
        room = findRoom("hall");
        std::fprintf(stderr, "  (chamber music over an organ's continuo: in the hall, on a positive organ)\n");
      } else {
        room = findRoom("church");
        std::fprintf(stderr, "  (an organ: in the church)\n");
      }
    }
  }
  // An overdriven or distortion guitar's part read for a riff (src/riffplan.h): bare fingers into the
  // cocked wah, or the pick and the stack.
  std::map<int, RiffPlan> riffPlans;
  for (auto& [id, p] : parts) {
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
  // The drums of a jazz set (a brush or jazz kit, jazz, a piano and an upright bass) with a grand
  // in the room (the owner, 2026-11-29: "the drums are too closely mic'ed in comparison to the
  // piano which is already a bit distanced"): the kit stands PJ_DRUM_BACK m behind the band's line,
  // its share of direct sound down with the distance, its loudness kept, and the grand's room
  // microphones (PJ_ROOM_AMB) hear it. Other kits stay close. PJ_DRUM_BACK=0: as before.
  RoomSpec drumRoom;
  bool drumsBack = false;
  if (room && room->volume >= 1000 && room->gate == 0 && knob("PJ_DRUM_BACK", 1.5) > 0) {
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
  for (auto& [id, p] : parts) {
    if (!cals.count(p.inst)) {
      std::fprintf(stderr, "  calibrating the %s...\n", p.inst->name);
      cals[p.inst].reset(new Calibration(std::getenv("PJ_NOCAL") ? Calibration() : calibrate(*p.inst, 440, nullptr)));
    }
    static const int kMaxVoices = std::getenv("PJ_PLAY_VOICES") ? std::atoi(std::getenv("PJ_PLAY_VOICES")) : 32;
    const int poly = std::min(p.maxPoly, kMaxVoices);
    Ensemble::shareStrings(true);  // (a file's string parts: one string orchestra, src/stringsect.cc)
    // (The riff guitarist dry and close: the cabinet's microphone, no hall (PJ_RIFF_ROOM=0: the band's
    // room). Behind it a plate (PJ_RIFF_PLATE dB, _PLATE_T60 s,
    // _PLATE_PRE ms) and one tap (PJ_RIFF_SLAP dB, _SLAPMS); a short live room (PJ_RIFF_LIVE dB, off). -99: none.)
    const bool closeUp = riffPlans.count(id) && room && room->volume > 150 && knob("PJ_RIFF_ROOM", 1) > 0;
    p.ens.reset(new Ensemble(*p.inst, *cals[p.inst], poly, verbose, closeUp ? findRoom("dry") : drumsBack && id / 128 == 9 ? &drumRoom : room));
    if (drumsBack && id / 128 == 9 && !saidBack && p.ens->mainRoom()) {
      saidBack = true;
      const int direct = int(std::lround(100 * p.ens->mainRoom()->directShare()));
      std::fprintf(stderr, "  the drums: %.1f m behind the band: direct %d %%, reverberant %d %%; the grand's room mics hear them\n", drumRoom.back, direct, 100 - direct);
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
    p.ens->setKeepTails(kTail);
    p.ens->setVelocityGain(true);
    p.gmGain = float(fastPow(10.0, gmLevelDb(p.inst->name) / 20));
    if (p.inst->oneVoice())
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
                         ech == id / 128 && it->second.second == id % 128});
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
      if (kind == 0x90 && e.b > 0 && !e.skip && ech == id / 128 && pg[ech] == id % 128) notes.push_back({long(e.tick), e.a, e.b});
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
    const std::vector<bool> sl = planBassSlaps(notes, song.div, song.barTicks, 0x51a9u + uint64_t(id));
    std::string at;
    const long barT = song.barTicks ? song.barTicks : 4L * song.div;
    for (size_t i = 0; i < notes.size(); ++i)
      if (sl[i] && p.slaps.insert({notes[i].key, notes[i].tick}).second)
        at += (at.empty() ? " in bars " : ", ") + std::to_string(notes[i].tick / barT + 1);
    if (!notes.empty()) std::fprintf(stderr, "    (the bassist slaps %zu of %zu notes%s)\n", p.slaps.size(), notes.size(), at.c_str());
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
    // Does the file set the Rotary itself (the mod wheel, the sustain pedal, CC82)?
    bool fileRotary = false, fileExpr = false;
    {
      int pg[16] = {};
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ech] = e.a;
        if (kind == 0xb0 && ech != 9 && isTonewheel(forProgram(pg[ech])) && (e.a == 82 || ((e.a == 1 || e.a == 64) && fileTonewheel(pg[ech]))))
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
    p.hplan.reset(new TonewheelPlan(planTonewheel(notes, song.div, bpm, p.inst->name, fileRotary, fileExpr, secondsAt)));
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
      const double radius = has("kick") ? 0.25 : has("bongo") ? 0.09
                          : (has("tom") || has("conga") || has("timbale") || has("surdo") || has("taiko") || has("tabla")) ? 0.15
                          : 0.06;
      for (int q = 0; q < p.ens->size(); ++q) {
        Tube& t = p.ens->model(q);
        if (t.parts() > 0 || t.dipoleAxes()) continue;
        t.spreadOn(radius, unsigned(std::hash<std::string>()(nm)) + 977u * unsigned(q));
      }
      p.ens->placeParts();
    }
  // The shakuhachi held in the hands (Tube::aimOn): each opening its own place in the room, as
  // the player aims the instrument (src/player.cc, src/reedplayer.cc). PJ_SHAKU_AIM=0: a point, as before.
  if (knob("PJ_SHAKU_AIM", 1) != 0)
    for (auto& [id, p] : parts) {
      // (and, the owner 2026-11-28, the winds whose players move them as they play: the clarinet,
      // the oboe, the cor anglais and the recorder circling a little, the flutes swayed; heldaim.h;
      // PJ_HELD_AIM=0: the shakuhachi alone)
      static const bool kHeldAim = knob("PJ_HELD_AIM", 1) > 0;
      static const char* const kHeld[] = {"clarinet", "oboe", "english-horn", "recorder", "flute", "flute-c", "piccolo", "baroque-flute"};
      bool held = std::strcmp(p.inst->name, "shakuhachi") == 0;
      for (const char* nm : kHeld) held = held || (kHeldAim && std::strcmp(p.inst->name, nm) == 0);
      // (the bells that beam their highs, the owner 2026-11-28: "clarinet and oboe as well as
      // trumpet are very directional", the whole space to react as they move; Tube::beamOn.
      // PJ_BELL_BEAM scales the beams' orders, 0: none)
      static const double kBeam = knob("PJ_BELL_BEAM", 1);
      struct Beam { const char* name; int bands; double fc1, n1, fc2, n2, low, refDeg; };
      static const Beam kBeams[] = {
          {"clarinet", 2, 1200, 3, 3000, 7, 0, 40}, {"oboe", 2, 1400, 3, 3200, 7, 0, 40},
          {"english-horn", 2, 1000, 3, 2600, 6, 0, 40}, {"trumpet", 2, 900, 4, 2500, 12, 0.3, 15}};
      const Beam* beam = nullptr;
      for (const Beam& b : kBeams)
        if (kBeam > 0 && std::strcmp(p.inst->name, b.name) == 0) beam = &b;
      const bool aimIt = held, beamIt = beam && p.ens->mainRoom() && (aimIt || std::strcmp(p.inst->name, "trumpet") == 0);
      if (!aimIt && !beamIt) continue;
      const int back = std::strcmp(p.inst->name, "shakuhachi") == 0 || std::strcmp(p.inst->name, "recorder") == 0 ? 0 : -1;  // (hole 1, the thumb's: behind)
      for (int q = 0; q < p.ens->size(); ++q) {
        if (aimIt) p.ens->model(q).aimOn(back);
        if (beamIt && (aimIt || p.ens->model(q).instrument().lip()))  // (unaimed: a horn's player hands its sound over)
          p.ens->model(q).beamOn(beam->bands, beam->fc1, kBeam * beam->n1, beam->fc2, kBeam * beam->n2, beam->low, beam->refDeg * M_PI / 180);
      }
      p.ens->placeParts();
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
  // The hand on a lead-bass synth's knobs (src/knobride.h).
  for (auto& [id, p] : parts) {
    static const char* const kRidden[] = {"lead-fusion", "lead-fusion-hot", "lead-bass+lead", "synth-bass-1", "synth-bass-2"};
    bool rides = false;
    for (const char* nm : kRidden) rides = rides || std::strcmp(p.inst->name, nm) == 0;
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
      p.echo.reset(new LeadEcho(es));
      std::fprintf(stderr, "  %s %2d: an echo of %.3g quarters (%.0f ms), ducked %.0f dB under the playing, vibrato %.0f c at %.3g a quarter (%.1f Hz)\n", p.inst->name, ch + 1, p.echoBeats, 1e3 * p.echoBeats * quarter, es.duckDb, es.vibCents, es.vibPerQuarter, es.vibPerQuarter / quarter);
    }
  // The riff guitarists take their plans (read above).
  for (auto& [id, plan] : riffPlans)
    if (auto* gp = dynamic_cast<GuitarPlayer*>(&parts.at(id).ens->player(0))) {
      gp->setRiff(plan);
      parts.at(id).nearer = plan.nearer;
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
    for (const Event& e : song.ev) {
      const int ech = e.status & 15, kind = e.status & 0xf0;
      if (kind == 0xc0) progs[ech] = e.a;
      if (ech == 9) continue;
      const Instrument* in = forProgram(progs[ech]);
      if (!in || std::strcmp(in->name, "organ-plan") != 0) continue;
      if (kind == 0x90 && e.b > 0) {
        on[ech * 128 + e.a] = {ech * 1000 + e.track, e.tick};
      } else if (kind == 0x80 || kind == 0x90) {
        auto it = on.find(ech * 128 + e.a);
        if (it == on.end()) continue;
        notes.push_back({it->second.first, long(it->second.second), long(e.tick), e.a});
        on.erase(it);
      }
    }
    std::vector<long> starts;
    std::vector<std::pair<long, double>> bpm;
    for (size_t i = 0; i < song.tempo.size(); ++i) {
      const long tk = long(std::lround(song.tempo[i].beat * song.div));
      if (i > 0) starts.push_back(tk);
      bpm.push_back({tk, 60 / song.tempo[i].len});
    }
    OrganCompany company = organCompany(song);
    company.stage = room ? room->name : "dry";
    p.plan.reset(new OrganPlan(planOrgan(notes, song.div, song.barTicks ? song.barTicks : 4L * song.div, starts, bpm, &company)));
    {
      int stops, ranks, pipes;
      organSize(stops, ranks, pipes);
      std::fprintf(stderr, "  the organ (%s; tuning: %s): %d stops, %d ranks, %d pipes\n", organDispositionName(), organTuningName(), stops, ranks, pipes);
    }
    std::string sum = p.plan->summary;
    for (size_t at = 0; (at = sum.find('\n', at)) != std::string::npos && at + 1 < sum.size(); at += 5) sum.insert(at + 1, "    ");
    std::fprintf(stderr, "    %s", sum.c_str());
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
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) progs2[ech] = e.a;
        if (kind == 0x90 && e.b > 0 && onOrgan(ech)) {
          starts[ech * 128 + e.a].push_back(e.t);
          lineStarts[ech * 1000 + e.track].push_back(e.t);
          lineTicks[ech * 1000 + e.track].push_back(e.tick);
        }
      }
      std::fill(progs2, progs2 + 16, 0);
      int shortened = 0, repeats = 0, softened = 0, phraseEnds = 0, led = 0, breaths = 0;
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
          const bool strong = e.tick % bar == 0 || (bar % (2 * song.div) == 0 && e.tick % (bar / 2) == 0);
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
          // (a pedal note sounds at least its big pipes' speech and 0.1 s more, or, written shorter,
          // all but 25 ms: a 16' Principal's fundamental takes ~0.2 s to reach -6 dB, so a fast line
          // detached by a quarter would speak or not by a few ms, its notes struck cold nearly
          // without their fundamental, those struck again while their pipe still rang with it: the
          // organist detaches the pedal less in quick passages. Not for a repeated note.)
          if (pedalNote && baroque && !(nx != st.end() && *nx - e.t < 0.03)) {
            const double need = std::min(dur + ledBy - 0.025, speech + 0.1);
            gap = std::max(0.0, std::min(gap, dur + ledBy - need));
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
      std::fprintf(stderr, "    (%s: %d notes shortened, %d of them repeated notes, %d phrase ends lifted early; %d notes with a softer finger, %d of them phrase ends; %d bass notes played ahead)\n",
                   baroque ? "toucher ordinaire, the Baroque's articulate legato; the pedal detached"
                           : "legato absolu, the romantic's: held", shortened, repeats, breaths, softened, phraseEnds, led);
    }
  }
  if (skipped) std::fprintf(stderr, "  (%d drum notes on keys with nothing built: silent)\n", skipped);
  if (unbuilt) std::fprintf(stderr, "  (%d notes on programs with nothing near built: silent)\n", unbuilt);
  // Second pass: play.
  std::fill(prog, prog + 16, 0);
  noteOwner.clear();
  std::map<int, int> heldKey;  // channel * 128 + key -> the key the part plays
  double chVol[16], chExpr[16];
  std::fill(chVol, chVol + 16, 100 / 127.0);
  std::fill(chExpr, chExpr + 16, 1.0);
  // (and the rooms' tails; PJ_PLAY_UNTIL > 0: only the first so many seconds, as for a timing)
  const double until = std::getenv("PJ_PLAY_UNTIL") ? std::atof(std::getenv("PJ_PLAY_UNTIL")) : 0.0;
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
  const size_t frames = (size_t(std::max(end - startT, 0.1) * kRate) / kBlock + 1) * kBlock;
  // The song is rendered on its own thread into this buffer; the player (or
  // the file) takes what is ready: playing starts once 10 s are ahead, and
  // waits for 10 s again should the rendering fall behind.
  std::vector<float> all(2 * frames, 0.0f);
  std::atomic<size_t> ready{0};
  const bool streaming = outWav == nullptr;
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
    for (const Event& e : song.ev) {
      if ((e.status & 0xf0) != 0xb0 || e.a != 64) continue;
      const int c = e.status & 15;
      if (pedalIsDown[c] && e.b < 64) {
        lastUp[c] = e.t;
        const std::vector<double>& ons = onsOf[c], &offs = offsOf[c];
        const auto next = std::upper_bound(ons.begin(), ons.end(), e.t);
        // (a note let go with the foot, within 20 ms, is not held on)
        const long held = long(next - ons.begin()) - long(std::upper_bound(offs.begin(), offs.end(), e.t + 0.02) - offs.begin());
        if (held <= 0 && (next == ons.end() || *next >= e.t + kSilence)) gentleUp.insert({c, std::llround(e.t * 1e4)});
      }
      pedalIsDown[c] = e.b >= 64;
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
    Rng rng(777);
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
  // The lead voice (General MIDI "Lead 6 (voice)"): a jazz singer on puhuja's voice, who reads the
  // whole part now, with the director's accents and phrase ends and when the other parts' notes
  // begin, and sings it in syllables (src/jazzsinger.h). PJ_SINGER=0: the choir's few singers.
  if (knob("PJ_SINGER", 1) > 0)
    for (auto& [id, p] : parts) {
      if (id / 128 == 9 || std::strcmp(p.inst->name, "voice-lead") != 0) continue;
      std::vector<SungNote> notes;
      std::vector<double> others;
      std::vector<HeardNote> heard;         // the other parts' notes, for the singer's tuning
      std::map<int, size_t> heardOpen;      // channel x 128 + key -> its note
      std::map<int, size_t> open;  // key -> its note
      double singerKeySum = 0;  // the other lead singers' notes
      int singerKeyN = 0;
      int pg[16] = {};
      for (const Event& e : song.ev) {
        const int ech = e.status & 15, kind = e.status & 0xf0;
        if (kind == 0xc0) pg[ech] = e.a;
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
        open[e.a] = notes.size();
        notes.push_back(s);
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
      p.singer->setScore(notes, others, heard);
      JazzSinger* js = p.singer.get();
      // (one singer at the centre; two a tenth of the stage either side; more spread a little wider)
      int nLead = 0, kLead = 0;
      for (auto& [id2, p2] : parts)
        if (id2 / 128 != 9 && std::strcmp(p2.inst->name, "voice-lead") == 0) {
          if (id2 == id) kLead = nLead;
          ++nLead;
        }
      p.singerSide = nLead < 2 ? 0.0f : float(-0.1 * (nLead - 1) + 0.2 * kLead);
      // (intimacy by our own means: the singer in the hall everyone shares, with a microphone close
      // to the voice blended in, PJ_SINGER_NEAR_DB: its direct and early sound that much over what
      // the hall's main microphones have of it, the reverberation as it was)
      p.ens->setLeadFeed([js](float* out, int n) { js->render(out, n); }, p.singerSide, float(std::pow(10.0, knob("PJ_SINGER_NEAR_DB", 6) / 20)));
      say(stderr, "  (channel %d: the lead voice sung by a %s%s, moved %+d semitones%s; %d of its %d notes outside the voice's range %s; it begins: %s)\n",
          id / 128 + 1, js->voiceName(), js->singsBass() ? " as a plucked bass" : "", js->transposed(), js->shiftAsked() ? " as asked" : "", js->outside(), int(notes.size()), js->range().c_str(),
          js->weighted().substr(0, std::min<size_t>(js->weighted().find('\n'), 90)).c_str());
    }
  auto renderSong = [&]() {
    std::vector<float> l(kBlock), r(kBlock);
    size_t next = 0, tk = 0, ahead = 0;
    int heldAll = 0;
    double lastOn = -1e9;
    std::map<int, int> heldNote;  // channel * 128 + key -> times down (not the drums)
    size_t dirAt[16] = {};       // where each channel's level curve is
    size_t ownAt[16] = {};       // ... and its players' own long-note shapes
    for (size_t n = 0; n < frames; n += kBlock) {
      const double now = (n + kBlock) / double(kRate) + startT;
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
          const bool lvOn = (dir.acts || dir.self) && !dirLevel[ch].empty(), ownOn = !ownLevel[ch].empty();
          if (ch == 9 || p.plan || p.hplan || (!lvOn && !ownOn)) continue;
          double lv = 0.5;
          if (lvOn) {
            const auto& c = dirLevel[ch];
            size_t& k = dirAt[ch];
            while (k + 1 < c.size() && c[k + 1].first <= now) ++k;
            lv = c[k].second;
            if (k + 1 < c.size() && now > c[k].first)
              lv += (c[k + 1].second - lv) * (now - c[k].first) / std::max(1e-9, c[k + 1].first - c[k].first);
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
          // (the player's own shape moves the breath a little, PJ_OWN_BREATH 0.4 of it: a reed's or a
          // brass player's level follows the breath strongly; the rest is heard as its loudness)
          static const double kOwnBreath = knob("PJ_OWN_BREATH", 0.4);
          p.ens->all(&Performer::setBreath, windBreathShare(p.inst->name) * (lv - 0.5 + kOwnBreath * own));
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
              if (on) hpl->noteOnManual(div, key, vel);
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
                op->setRegistration(c.registration);
                op->setSwellOpening(c.swell);
              }
              for (auto& [t, d] : c.manuals) p.manualOf[t] = d;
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
          noteOwner[ch * 128 + e.a] = id;
          // (the file's keys are sounding pitches, and so are the ensemble's: a transposing
          // instrument's `transpose` is between its written notes and these, not added here)
          heldKey[ch * 128 + e.a] = pk;
          if (ch != 9)
            band.on(ch, e.a, heldKey[ch * 128 + e.a], e.b, bandFamily(it->second.inst->family, it->second.inst->name), byEar(it->second),
                    std::strcmp(it->second.inst->name, "koto") == 0);
          if (it->second.plan) {  // (an organ by its plan: the note on its track's division)
            Part& op = it->second;
            const int line = ch * 1000 + e.track;
            const int div = op.manualOf.count(line) ? op.manualOf[line] : 0;
            const int key = pk;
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
              pl->noteOnManual(div, key, e.touch);
              op.organKey[ch * 128 + e.a] = {div, key};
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
              pl->noteOnManual(div, e.a, tv != hp.hplan->velocity.end() ? tv->second : e.b);
              hp.tonewheelDiv[ch * 128 + e.a] = div;
              auto rl = hp.hplan->release.find({ch * 128 + e.a, long(e.tick)});  // (to be let go early)
              if (rl != hp.hplan->release.end()) hp.hrel.push_back({rl->second, ch * 128 + e.a});
            }
            ++hp.played;
            continue;
          }
          if (it->second.singer) { ++it->second.played; continue; }  // (sung from the part read ahead)
          if (e.cue >= 0 && e.cue < int(dir.cues.size()) && (dir.acts || dir.self || dir.vib || e.cue >= ownCueFrom))
            it->second.ens->direct(dir.cues[e.cue]);
          if (it->second.bplan)  // (the brass section: what the song says about this key)
            if (const BrassHint* bh = it->second.bplan->find(e.a, e.t)) it->second.ens->brassHint(*bh);
          if (!it->second.slaps.empty() && it->second.ens->size() > 0 && it->second.slaps.count({e.a, long(e.tick)}))
            if (auto* bp = dynamic_cast<BassPlayer*>(&it->second.ens->player(0))) bp->slapNext();
          // (a drum: the stroke that sounds it at the SoundFonts' level: drumkit.h)
          it->second.ens->noteOn(pk, ch == 9 ? drumVelocity(e.a, kitOf(prog[ch]), e.b) : e.b);
          ++it->second.played;
        } else if (kind == 0x80 || kind == 0x90) {
          auto it = noteOwner.find(ch * 128 + e.a);
          if (it == noteOwner.end()) continue;
          if (ch != 9) band.off(ch, e.a);
          Part& np = parts[it->second];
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
          if (!np.singer) np.ens->noteOff(heldKey[ch * 128 + e.a]);
          noteOwner.erase(it);
        } else if (kind == 0xb0) {
          // (a Tonewheel's part hears the controllers of every channel it plays)
          auto hears = [&](int id, const Part& p) {
            return id / 128 == ch || (ch != 9 && std::strcmp(p.inst->family, "tonewheel") == 0 && isTonewheel(forProgram(prog[ch])));
          };
          // (a Tonewheel takes the sustain pedal and the mod wheel as its Rotary's switch only from a
          // channel the file wrote for a Tonewheel: a reinstrumented piano's pedalling is not the
          // Rotary's, and would throw it, its relay clicking, at every pedal change)
          auto rotaryFrom = [&](const Part& p) { return std::strcmp(p.inst->family, "tonewheel") != 0 || fileTonewheel(prog[ch]); };
          if (e.a == 64) band.pedal(ch, e.b >= 64);
          if (e.a == 64)  // the sustain pedal
            for (auto& [id, p] : parts)
              if (hears(id, p) && rotaryFrom(p)) {
                if (e.b < 64) {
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
          if (e.a == 7) chVol[ch] = e.b / 127.0;
          if (e.a == 11) {  // expression: the mixer's fader; the church organ's swell pedal, the Tonewheel's expression pedal instead
            bool swell = false;
            for (auto& [id, p] : parts)
              if (hears(id, p) && (std::strcmp(p.inst->family, "organ") == 0 || std::strcmp(p.inst->family, "tonewheel") == 0)) {
                // (a plan's swell wins; a Tonewheel's pedal follows its tune's channels only, the
                // accompaniment's loudness being in its registration)
                if (!p.plan && !(p.hplan && !p.hplan->exprChannels.count(ch))) p.ens->all(&Performer::setBreath, e.b / 127.0 - 0.5);
                swell = true;
              }
            if (!swell) chExpr[ch] = e.b / 127.0;
            for (auto& [id, p] : parts)  // (the brass section: a swell moves its players' breath too)
              if (id / 128 == ch && brassSectionInstrument(*p.inst)) p.ens->brassExpression(e.b / 127.0);
          }
          if (e.a == 1)  // the mod wheel: the harmonica's hand tremolo; the Tonewheel's Rotary (fast from 64); the timpani's roll;
                         // the electric piano's Leslies (fast from 64)
            for (auto& [id, p] : parts)
              if (hears(id, p) && (std::strcmp(p.inst->name, "harmonica") == 0 || std::strcmp(p.inst->name, "timpani") == 0 ||
                                   std::strcmp(p.inst->name, "electric-piano-1") == 0 ||
                                   std::strcmp(p.inst->name, "electric-piano-2") == 0 ||
                                   std::strcmp(p.inst->name, "fretless-bass") == 0 || std::strncmp(p.inst->name, "vibraphone", 10) == 0 ||
                                   (std::strcmp(p.inst->family, "tonewheel") == 0 && rotaryFrom(p))))
                p.ens->all(&Performer::setFlutter, e.b / 127.0);
          if (e.a == 82)  // the Rotary's switch (as the digital rotary speaker's default): stop, slow, fast
            for (auto& [id, p] : parts)
              if (hears(id, p) && std::strcmp(p.inst->family, "tonewheel") == 0)
                if (auto* hp = dynamic_cast<TonewheelPlayer*>(&p.ens->player(0))) hp->setRotary(e.b < 43 ? 0 : e.b < 86 ? 1 : 2);
          if (e.a == 123 || e.a == 120)  // all notes off
            for (auto& [k, id] : noteOwner)
              if (k / 128 == ch) { parts[id].ens->noteOff(heldKey[k]); band.off(ch, k % 128); }
        } else if (kind == 0xd0) {  // channel pressure: the breath (a Clavi: its keys pressed harder)
          for (auto& [id, p] : parts)
            if (id / 128 == ch) p.ens->all(&Performer::setBreath, 0.5 * e.a / 127.0);
        } else if (kind == 0xe0) {  // pitch bend: the lips (a Clavi: the wah)
          const double b = ((e.b << 7 | e.a) - 8192) / 8192.0;
          for (auto& [id, p] : parts)
            if (id / 128 == ch) p.ens->all(&Performer::setLipRoll, b);
        }
      }
      // A harmonica hears how much the others play in its register (C3..D7): its hands' drama.
      for (auto& [id, p] : parts)
        if (std::strcmp(p.inst->name, "harmonica") == 0) {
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
        else if (pt->second.ens->size() == 1) band.setCents(bn.ch, bn.key, pt->second.ens->player(0).tuning(bn.pitch));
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
        p.ens->setShareGain(float(std::pow(chVol[ch] * 127 / 100.0, 2) * std::pow(chExpr[ch], 2)) * (ch != 9 ? p.gmGain * p.dirGain : 1.0f));
      }
      pool.run(int(jobs.size()), [&](int i) {
        for (Part* p : jobs[i]) {
          p->ens->render(p->l.data(), p->r.data(), kBlock);
          // (the lead singer's own plate, behind the voice: src/jazzsinger.h)
          if (p->singer) p->singer->halo(p->l.data(), p->r.data(), kBlock, p->singerSide);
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
      for (auto& [id, p] : parts) {
        // Volume and expression: as a mixing desk's fader, on the square law
        // (100 the usual: unity).
        const int ch = id / 128;
        float g = float(std::pow(chVol[ch] * 127 / 100.0, 2) * std::pow(chExpr[ch], 2));
        // (and the program's level: where the SoundFonts put it against their piano, src/gmlevels_data.h;
        // the drums have theirs key by key, src/drumcal_data.h)
        if (ch != 9) g *= p.gmGain * p.dirGain;
        if (p.ens->sharedPart()) g = 1;
        // (one Tonewheel playing several channels: one fader, the channels' own by how many of its
        // notes each plays)
        if (!p.tonewheelChans.empty()) {
          double sum = 0, w = 0;
          for (auto& [c, n] : p.tonewheelChans) {
            sum += n * std::pow(chVol[c] * 127 / 100.0, 2) * std::pow(chExpr[c], 2);
            w += n;
          }
          if (w > 0) g = float(sum / w);
        }
        for (int j = 0; j < kBlock; ++j) { l[j] += g * p.l[j]; r[j] += g * p.r[j]; }
      }
      float* o = &all[2 * n];
      for (int j = 0; j < kBlock; ++j) {
        o[2 * j] = masterGain * l[j];
        o[2 * j + 1] = masterGain * r[j];
      }
      for (int j = 0; j < 2 * kBlock; ++j) {
        const float m = std::fabs(o[j]);
        if (m > mixPeak) mixPeak = m;
        if (streaming && m > 0.9f) {  // (no second look at the whole: a soft knee over 0.9 instead of scaling it down)
          ++kneeSamples;
          o[j] = std::copysign(0.9f + 0.1f * std::tanh((m - 0.9f) / 0.1f), o[j]);
        }
      }
      ready.store(n + kBlock, std::memory_order_release);
    }
  };
  const auto t0 = std::chrono::steady_clock::now();
  if (streaming) heardLive(true);  // (to the device: the players' timed messages wait for their moment, src/heard.h)
  std::thread renderer(renderSong);
  int lastPct = -1;
  auto progress = [&](size_t at, const char* what) {
    const int pct = int(100.0 * at / frames);
    if (pct / 10 != lastPct / 10) { std::fprintf(stderr, "\r  %s %3d %%", what, pct); lastPct = pct; }
  };
  if (!streaming) {
    while (ready.load(std::memory_order_acquire) < frames) {
      progress(ready.load(), "rendering");
      std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    renderer.join();
    std::fprintf(stderr, "\r  rendered %.1f s\n", frames / double(kRate));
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
        if (i == 0) std::fprintf(stderr, "playing...\n");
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
        const int s = int(nextTick + 0.5);
        std::fprintf(stderr, "  %d:%02d\n", s / 60, s % 60);
        nextTick += kTick;
      }
      heardUntil(heard);
    }
    snd_pcm_drain(pcm);
    heardLive(false);
    snd_pcm_close(pcm);
    renderer.join();
    if (waits > 1) std::fprintf(stderr, "  (the rendering fell behind: %d pauses)\n", waits - 1);
    if (kneeSamples)
      std::fprintf(stderr, "  (the mix peaked at %.1f dBFS: %zu samples limited; -volume %.0f would clear them)\n",
                   20 * std::log10(mixPeak), kneeSamples, std::floor(gPlayVolumeDb + 20 * std::log10(0.9f / mixPeak)));
  }
  int resets = 0;
  for (auto& [id, p] : parts) {
    resets += p.ens->resets();
    if (verbose) std::fprintf(stderr, "  %s: %d notes\n", p.inst->name, p.played);
  }
  if (resets) std::fprintf(stderr, "  (state resets: %d)\n", resets);
  if (!streaming) {
    float peak = 0;
    for (float v : all) peak = std::max(peak, std::fabs(v));
    if (peak > 0.99f) {  // the whole song down to fit, as a mastering engineer would
      std::fprintf(stderr, "  (peak %.2f: the whole song %.1f dB down)\n", peak, 20 * std::log10(0.98 / peak));
      for (float& v : all) v *= 0.98f / peak;
    }
    if (!writeWav(outWav, all, kRate, 2)) { std::fprintf(stderr, "cannot write %s\n", outWav); return 1; }
    std::fprintf(stderr, "wrote %s\n", outWav);
  }
  return 0;
}

}  // namespace pajupilli
