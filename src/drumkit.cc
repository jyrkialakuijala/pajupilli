#include <set>
#include <map>
#include "drumkit.h"

#include "iqa.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "band.h"
#include "cowbellplan.h"
#include "director.h"
#include "drummachine.h"
#include "drumcal_data.h"
#include "drumcal_old_data.h"
#include "drumcal_gm2_data.h"
#include "kittune.h"
#include "metalperc.h"
#include "handdrum.h"
#include "scrapers.h"
#include "woodperc.h"
#include "knob.h"
#include "rng.h"

namespace pajupilli {

bool brushKitWanted() {
  const char* k = std::getenv("PJ_KIT");
  return k && std::strcmp(k, "brush") == 0;
}

// The live kit (-inst drums, -pads drums): PJ_KIT names it: brush (the default), standard or sticks, jazz,
// orchestra, power, room, electronic, analog, tr909 or techno; or a kit program's number, 0 .. 127 as sent.
// (The names in lower case, as written here.)
void liveKit(Kit* kit, int* program) {
  *kit = Kit::kBrush;
  *program = 40;
  const char* k = std::getenv("PJ_KIT");
  if (!k || !*k) return;
  static const struct { const char* name; int program; } kNames[] = {
      {"standard", 0}, {"sticks", 0}, {"room", 8}, {"power", 16}, {"electronic", 24}, {"analog", 25}, {"tr909", 26}, {"techno", 26}, {"jazz", 32}, {"brush", 40}, {"orchestra", 48}};
  int p = -1;
  for (const auto& n : kNames)
    if (std::strcmp(k, n.name) == 0) p = n.program;
  // (a number: digits alone and 0 .. 127; "130" was taken as 127 and "24x" as 24 without a word)
  if (p < 0 && std::strspn(k, "0123456789") == std::strlen(k) && std::strlen(k) <= 3 && std::atoi(k) <= 127) p = std::atoi(k);
  if (p < 0) { std::fprintf(stderr, "PJ_KIT=%s: not a kit (standard, sticks, jazz, brush, orchestra, power, room, electronic, analog, tr909, techno, or 0 .. 127)\n", k); return; }
  *program = p;
  *kit = kitFor(p) == Kit::kBrush ? Kit::kBrush : kitFor(p) == Kit::kJazz ? Kit::kJazz : Kit::kStandard;
}

bool& caxixiPlays() {
  static bool on = false;
  return on;
}

bool& charrascaPlays() {
  static bool on = false;
  return on;
}

// Arabic and Middle Eastern pieces (src/iqa.h): the hand drum a file types on congas or bongos is a
// darbuka (src/handdrum.cc, research/darbuka.md); with both, the congas. PJ_DARBUKA=0: as written.
static bool darbukaPlays() {
  static const bool k = knob("PJ_DARBUKA", 1) > 0;
  return k && iqaPiece().on;
}

bool orchestraKit(int program) { return program == 48; }

// GS's SFX kit: its key (39 .. 84) -> a free key under 13 (not 2, 3: the caxixi's), and what plays there.
namespace {
struct SfxKey { int gs, key; const char* inst; int note; };
constexpr SfxKey kSfx[] = {
    {39, 0, "perc-extras", 27},  {40, 1, "perc-extras", 28},  {41, 4, "perc-extras", 29},  // High Q, slap, scratch push
    {42, 5, "perc-extras", 30},  {43, 6, "perc-extras", 31},  {44, 7, "perc-extras", 32},  // scratch pull, sticks, square click
    {45, 8, "perc-extras", 33},  {46, 9, "perc-extras", 34},                               // metronome click and bell
    {58, 10, "applause", 60},    {70, 11, "helicopter", 60}, {82, 12, "seashore", 60}};
}  // namespace
int sfxKitKey(int gsKey) {
  for (const SfxKey& s : kSfx)
    if (s.gs == gsKey) return s.key;
  return -1;
}

Drum drumFor(int k, Kit kit, bool gs, int program) {
  // The Orchestra kit (GS and General MIDI 2: program 49 counted from 1, 48 here and in a file): keys 41 .. 53 thirteen timpani, F2 .. F3, at
  // their pitch; the concert bass drum (35, 36: the piece's kick, the big damped one, chooseKick), the
  // concert snare under sticks (38, 40) and its side stick, the castanets (39), the suspended cymbal (55), the
  // pair of cymbals clashed by hand (57, 59) and the tam-tam (88, GS's applause key) with PJ_ORCH_CYMBALS (1, the
  // default; 0: the kit's crashes, and 55 and 88 as the Standard kit), its own hi-hat and ride below 35 (27 .. 30)
  // and GS's sticks and clicks (31 .. 34); the rest as the Standard kit.
  // The Electronic (24) and Analog (25) kits: the drum machines' circuits (src/drummachine.cc) on the keys
  // they define; the rest from the Standard kit, as the sets fall back.
  if (program == 56) {  // (GS's SFX kit: its keys moved under 13 as the file is read, src/midifile.cc)
    for (const SfxKey& s : kSfx)
      if (s.key == k) return {s.inst, s.note};
    // (2 and 3 are the caxixi's, as the table above leaves them free: they go on to it when it plays)
    if (k < 13 && !(caxixiPlays() && (k == kKeyCaxixi || k == kKeyCaxixi + 1))) return {nullptr, -1};
  }
  // GS Program 26 TR-909 kit (PJ_TR909_KIT=1, OrchestraReview Drums #12; 0 routes program 26 to analog-kit as before).
  static const bool kTr909 = knob("PJ_TR909_KIT", 1) > 0;
  if ((program == 24 || program == 25 || program == 26) && drumMachineKey(program >= 25, k))
    return {program == 26 && kTr909 ? "tr-909" : program >= 25 ? "analog-kit" : "electronic-kit", k};
  if (program == 24 || program == 25 || program == 26) kit = Kit::kStandard;
  if (orchestraKit(program)) {
    if (k >= 41 && k <= 53) return {"timpani", k};
    if (k >= 27 && k <= 29) return {"hi-hat", k == 27 ? 42 : k == 28 ? 44 : 46};
    if (k == 30) return {"ride-cymbal", 51};
    if (k >= 31 && k <= 34) return {"perc-extras", k};
    if (k == 39) return {"perc-extras", 21};
    // (PJ_ORCH_CYMBALS, 1: Orchestra kit 55 -> 18" suspended cymbal, 57/59 -> 18" orchestral clash
    // cymbals, 88 -> 36" tam-tam; 0: kit crashes as before. OrchestraReview Percussion #6.)
    static const bool kOrchCym = knob("PJ_ORCH_CYMBALS", 1) > 0;
    if (kOrchCym && k == 55) return {"suspended-cymbal", 55};
    if (k == 57) return {kOrchCym ? "clash-cymbals" : "crash-cymbal", 49};
    if (k == 59) return {kOrchCym ? "clash-cymbals" : "crash-cymbal-2", 57};
    if (kOrchCym && k == 88) return {"tam-tam", 52};
    // (PJ_CONCERT_SNARE, 1: the Orchestra kit's snare is the 14" x 6.5" concert snare with cable/gut
    // wires and held closed roll on GS/GM2 key 25; 0: stick-snare as before. OrchestraReview Percussion #8.)
    static const bool kConcertSnare = knob("PJ_CONCERT_SNARE", 1) > 0;
    const char* orchSnare = kConcertSnare ? "concert-snare" : "stick-snare";
    if (k == 37 || k == 38 || k == 40) return {orchSnare, k};
    if (gs && k == 25 && kConcertSnare) return {"concert-snare", 36};
    kit = Kit::kStandard;
  }
  if (caxixiPlays() && (k == kKeyCaxixi || k == kKeyCaxixi + 1)) return {"caxixi", 60 + k - kKeyCaxixi};
  const bool brush = kit == Kit::kBrush;
  // (The brush player's own swirl on a cymbal: -play's keys, not General MIDI's.)
  if (kit != Kit::kStandard) {
    if (k == kKeyRightHandAway) return {"brush-snare", 42};
    if (k == kKeySwirlRide) return {"ride-cymbal", 84};
    if (k == kKeySwirlCrash2) return {"crash-cymbal-2", 84};
    if (k == kKeySwirlCrash) return {"crash-cymbal", 84};
  }
  // (The cowbell player's chosen strokes: -play's keys, src/cowbellplan.h.)
  if (k >= kKeyCowbellStroke0 && k < kKeyCowbellStroke0 + 16) return {"cowbell", kCowbellStroke0 + k - kKeyCowbellStroke0};
  if (k >= kKeyCowbellMounted0 && k < kKeyCowbellMounted0 + 16) return {"cowbell", kCowbellMounted0 + k - kKeyCowbellMounted0};
  // The usual snare is played with sticks (src/sticksnare.cc: the same drum
  // under sticks, with its rim shot and roll). A jazz group's (Kit::kJazz: a
  // file with a piano and an upright bass) and a Brush kit's is the brushed
  // snare.
  const bool sticks = kit == Kit::kStandard;
  if (sticks) {
    if (k == 37) return {"stick-snare", 37};                  // the cross-stick
    if (k == 38 || k == 40) return {"stick-snare", k};
    if (!gs && k == 34) return {"stick-snare", 41};           // XG open rim shot
    if (!gs && k == 29) return {"stick-snare", 36};           // XG snare roll (held)
    if (gs && k == 25) return {"stick-snare", 36};            // GS / GM2 snare roll (held)
    if (!gs && k == 31) return {"stick-snare", 38};           // XG low snare
  }
  // Otherwise the snare is the brushed snare. The Brush kit: 38 a tap, 39 a
  // slap, 40 the swirl, held. The Jazz kit, where 40 is a second snare and
  // not a held sound: 38 a tap, 40 a tap nearer the edge, 39 (the clap) a
  // slap. 37: the cross-stick, on the same drum.
  if (k == 39 && kit != Kit::kBrush) return {"hand-clap", 39};  // (the Brush kit's 39 is the slap)
  if (k == 37) return {"brush-snare", 37};
  if (k >= 38 && k <= 40) return {"brush-snare", brush || k != 40 ? k : 41};
  // (PJ_HAT_KITBRUSH=1: the Brush kit strikes it with the brush, the hi-hat's keys 43 and 47: 15-25 dB
  // under the stick as the model stands, so not the default; the Brush kit's stick is a light one: drumVelocity)
  static const bool kHatBrush = knob("PJ_HAT_KITBRUSH", 0) > 0;
  if (k == 42 || k == 44 || k == 46) return {"hi-hat", brush && kHatBrush && k != 44 ? k + 1 : k};  // closed, the foot, open
  // Below 35 General MIDI 1 defines nothing. Files that play there are
  // XG's (its brush strokes and extra snares live there) unless they
  // say they are GS or General MIDI 2 (clicks, scratches, sticks).
  if (k < 35) {
    static const bool kBrushExtras = knob("PJ_BRUSH_EXTRAS", 1) > 0;
    if (gs) {
      if (k == 25) return {"brush-snare", kBrushExtras ? 43 : 38};  // snare roll (PJ_BRUSH_EXTRAS=1: held alternating brush roll)
      if (k >= 26 && k <= 34) return {"perc-extras", k};
      return {nullptr, -1};
    }
    switch (k) {
      case 15: return {"perc-extras", 27};
      case 16: return {"perc-extras", 28};
      case 17: return {"perc-extras", 29};
      case 18: return {"perc-extras", 30};
      case 19: return {"perc-extras", 26};
      case 20: return {"perc-extras", 20};
      case 21: return {"perc-extras", 33};
      case 22: return {"perc-extras", 34};
      case 23: return {"perc-extras", 23};
      case 24: return {"perc-extras", 24};
      case 30: return {"perc-extras", 21};                     // castanets
      case 32: return {"perc-extras", 31};                     // sticks
      case 25: return {"brush-snare", 38};                     // brush tap
      case 26: return {"brush-snare", 40};                     // brush swirl
      case 27: return {"brush-snare", 39};                     // brush slap
      case 28: return {"brush-snare", 40};                     // brush swirl, the lighter one
      case 29: return {"brush-snare", kBrushExtras ? 43 : 38};  // snare roll (PJ_BRUSH_EXTRAS=1: held alternating brush roll)
      case 31: return {"brush-snare", 38};                      // low snare
      case 34: return {"brush-snare", kBrushExtras ? 44 : 37};  // open rim shot (PJ_BRUSH_EXTRAS=1: brush rim-edge accent keeping swirl)
      case 33: return {"jazz-kick-20", 36};                    // low bass drum
      case 13: return {"surdo", 86};                           // surdo, mute
      case 14: return {"surdo", 87};                           // surdo, open
      default: return {nullptr, -1};
    }
  }
  if (k == 85) return {"perc-extras", 21};                     // castanets (General MIDI 2)
  switch (k) {
    case 35: case 36: return {chosenKick() ? chosenKick() : "jazz-kick", k};  // bass drum (35: lower on the head, 36: nearer its middle; the piece's kick)
    case 75: return {"claves", 75};
    case 76: case 77: return {"wood-blocks", k};                             // high, low
    case 84: return {"bell-tree", 84};                                       // General MIDI 2
    case 86: case 87: return {"surdo", k};                                   // General MIDI 2: mute, open
    // The toms (src/tom.cc): six drums; a key of 60 up there is a brush stroke, below a stick.
    case 41: return {"tom-16-low", brush ? 65 : 41};  // low floor tom
    case 43: return {"tom-16", brush ? 67 : 43};      // high floor tom
    case 45: return {"tom-14", brush ? 69 : 45};      // low tom
    case 47: return {"tom-13", brush ? 71 : 47};      // low-mid tom
    case 48: return {"tom-12", brush ? 72 : 48};      // hi-mid tom
    case 50: return {"tom-10", brush ? 74 : 50};      // high tom
    case 56: return {"cowbell", 56};                                          // cowbell
    case 67: case 68: return {"agogo", k == 68 ? 83 : 90};                    // agogo, low / high
    case 60: case 61: return {!iqaPiece().congas && darbukaPlays() ? "darbuka" : "bongo", k};                                   // bongos: macho, hembra
    case 62: case 63: case 64: return {darbukaPlays() ? "darbuka" : "conga", k};                          // mute hi, open hi, low conga
    case 65: case 66: return {"timbale", k};                                 // high, low timbal
    case 58: return {"vibraslap", 58};
    case 71: case 72: return {"pea-whistle", k};                             // 71 short, 72 long
    case kKeyCharrasca: case kKeyCharrasca + 1: case kKeyCharrasca + 2: case kKeyCharrasca + 3:  // (the file player's own, for a Latin piece's triangle)
      return {charrascaPlays() ? "charrasca" : nullptr, charrascaPlays() ? k - kKeyCharrasca + 73 : -1};
    case 73: case 74: return {"guiro", k};                                   // 73 short, 74 long
    case 78: case 79: return {"cuica", k};                                   // 78 mute, 79 open
    case 80: case 81: return {"triangle", k};                                // mute, open triangle
    // The cymbals (src/cymbal.cc): a brushed stroke is the same key + 24.
    case 51: return {"ride-cymbal", brush ? 75 : 51};                        // ride: the bow
    case 53: return {"ride-cymbal", brush ? 77 : 53};                        // the same ride's bell
    case 59: return {"ride-cymbal-2", brush ? 83 : 59};                      // the second ride
    case 49: return {"crash-cymbal", brush ? 73 : 49};                       // 16" crash
    case 57: return {"crash-cymbal-2", brush ? 81 : 57};                     // 18" crash
    case 55: return {"splash-cymbal", brush ? 79 : 55};                      // 10" splash
    case 52: return {"china-cymbal", brush ? 76 : 52};                       // 18" china
    case 54: return {"tambourine", 54};
    case 69: return {"cabasa", 69};                                          // (twists while held)
    case 70: return {"maracas", 70};
    case 82: return {"shaker", 82};                                          // General MIDI 2
    case 83: return {"jingle-bell", 83};                                     // General MIDI 2
    default: return {nullptr, -1};                                           // not built
  }
}

const char* drumName(int k) {
  static const char* const kNames[] = {
      "bass drum 2", "bass drum 1", "side stick", "snare 1", "hand clap", "snare 2", "low tom 2", "closed hi-hat",
      "low tom 1", "pedal hi-hat", "mid tom 2", "open hi-hat", "mid tom 1", "high tom 2", "crash 1", "high tom 1",
      "ride 1", "china", "ride bell", "tambourine", "splash", "cowbell", "crash 2", "vibraslap", "ride 2",
      "high bongo", "low bongo", "mute high conga", "open high conga", "low conga", "high timbale", "low timbale",
      "high agogo", "low agogo", "cabasa", "maracas", "short whistle", "long whistle", "short guiro", "long guiro",
      "claves", "high wood block", "low wood block", "mute cuica", "open cuica", "mute triangle", "open triangle"};
  static_assert(sizeof(kNames) / sizeof(kNames[0]) == 81 - 35 + 1, "drumName: one name for each key 35 .. 81");
  if (k == 82) return "shaker";
  if (k == 83) return "jingle bell";
  if (k == 84) return "bell tree";
  if (k == 85) return "castanets";
  if (k == 86) return "mute surdo";
  if (k == 87) return "open surdo";
  return k >= 35 && k <= 81 ? kNames[k - 35] : "";
}

std::vector<float> melodyActivity(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo) {
  std::set<long> on;  // (quarters of a beat)
  double end = 0;
  for (const DrumPlanNote& n : notes) {
    const DrumTempo* m = nullptr;
    for (const DrumTempo& x : tempo)
      if (x.t <= n.t) m = &x;
    // (a tempo entry of no length, two marks at one time in a broken file: its own beat, nothing divided by 0)
    const double b = m ? m->beat + (m->len > 0 ? (n.t - m->t) / m->len : 0.0) : n.t / 0.5;
    end = std::max(end, b);
    if (!n.drum && n.key >= 60) on.insert(std::lround(4 * b));
  }
  std::vector<float> out(size_t(end) + 2, 0.0f);
  for (size_t q = 0; q < out.size(); ++q) {
    const auto a = on.lower_bound(4 * long(q) - 4), z = on.lower_bound(4 * long(q) + 12);
    out[q] = float(std::clamp((std::distance(a, z) / 4.0 - 0.4) / 1.6, 0.0, 1.0));
  }
  return out;
}

std::vector<CymbalSwirl> planCymbalSwirls(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo, bool gs, double bpb) {
  std::vector<CymbalSwirl> out;
  if (knob("PJ_SWIRL", 1) <= 0 || notes.empty()) return out;
  // The tempo map both ways (none: 120 to the minute).
  auto beatAt = [&](double t) {
    const DrumTempo* m = nullptr;
    for (const DrumTempo& x : tempo)
      if (x.t <= t) m = &x;
    return m ? m->beat + (m->len > 0 ? (t - m->t) / m->len : 0.0) : t / 0.5;
  };
  auto timeAt = [&](double b) {
    const DrumTempo* m = nullptr;
    for (const DrumTempo& x : tempo)
      if (x.beat <= b) m = &x;
    return m ? m->t + (b - m->beat) * m->len : b * 0.5;
  };
  // Bar by bar (from the song's start): how many notes, how
  // loud, the brushed snare's strokes; and when each cymbal is struck.
  const int nBars = int(beatAt(notes.back().t) / bpb) + 1;
  if (nBars < 8) return out;
  static const char* const kCym[3] = {"ride-cymbal", "crash-cymbal-2", "crash-cymbal"};
  static const int kKey[3] = {kKeySwirlRide, kKeySwirlCrash2, kKeySwirlCrash};
  std::vector<int> count(nBars, 0), drumN(nBars, 0);
  std::vector<double> vel(nBars, 0), drumVel(nBars, 0);
  std::vector<double> struck[3];
  int first = -1;
  // (the notes folded into the seed, each through the generator's own seeding: the same file,
  // the same swirls)
  uint64_t seed = 1;
  for (const DrumPlanNote& n : notes) {
    const int bar = std::clamp(int(beatAt(n.t) / bpb), 0, nBars - 1);
    ++count[bar];
    vel[bar] += n.velocity;
    for (uint32_t v : {uint32_t(std::lround(n.t * 1000)), uint32_t(n.key), uint32_t(n.velocity), uint32_t(n.drum)}) {
      seed = Rng(seed ^ v).next();
    }
    if (!n.drum) continue;
    ++drumN[bar];
    drumVel[bar] += n.velocity;
    const Drum d = drumFor(n.key, n.kit, gs);
    if (!d.inst) continue;
    if (n.kit != Kit::kStandard && std::strcmp(d.inst, "brush-snare") == 0 && first < 0) first = bar;
    for (int c = 0; c < 3; ++c)
      if (std::strcmp(d.inst, kCym[c]) == 0) struck[c].push_back(n.t);
  }
  if (first < 0) return out;  // (no brushed snare)
  Rng rng(seed);
  auto ur = [&]() { return rng.unit(); };
  // A ballad (a slow beat: 75 to the minute or slower): longer swirls.
  std::vector<double> lens;
  for (const DrumTempo& x : tempo) lens.push_back(x.len);
  std::sort(lens.begin(), lens.end());
  const double beatLen = lens.empty() ? 0.5 : lens[lens.size() / 2];
  const bool ballad = beatLen >= 0.8;
  // How quiet and how sparse each bar is (0 .. 1): the band's mean
  // velocity, and its notes a beat.
  std::vector<double> calm(nBars, 0);
  for (int b = 0; b < nBars; ++b) {
    if (count[b] == 0) continue;
    const double quiet = std::clamp((105 - vel[b] / count[b]) / 60, 0.0, 1.0);
    const double sparse = 1 / (1 + count[b] / bpb / 3);
    calm[b] = std::sqrt(quiet * sparse);
  }
  auto busy = [&](int b0, int b1) {  // notes a beat over bars b0 .. b1 - 1, and their mean velocity
    int n = 0;
    double v = 0;
    for (int b = std::max(b0, 0); b < std::min(b1, nBars); ++b) { n += count[b]; v += vel[b]; }
    return std::make_pair(n / (bpb * std::max(1, b1 - b0)), n ? v / n : 0.0);
  };
  const int last = nBars - 1;
  // The moments to switch at, by bar line: how good (0 .. 1), and why.
  static const double kMoments = knob("PJ_SWIRL_MOMENTS", 1);
  std::vector<double> moment(nBars + 1, 0.0);
  std::vector<char> why(nBars + 1, '-');
  bool melodic = false;
  {
    auto better = [&](int b, double v, char c) {
      if (b > 0 && b < nBars && v > moment[b]) { moment[b] = v; why[b] = c; }
    };
    // The melody: the highest key sounding first in each eighth, from middle C up.
    std::map<long, int> top;
    for (const DrumPlanNote& n : notes)
      if (!n.drum && n.key >= 60) {
        int& k = top[std::lround(2 * beatAt(n.t))];
        k = std::max(k, n.key);
      }
    melodic = top.size() >= 16;
    const long e8 = std::lround(2 * bpb);
    // (the share of four bars' melody that is the same there: at most as many as either has)
    auto same = [&](int p, int q) {
      int np = 0, nq = 0, eq = 0;
      for (auto it = top.lower_bound(p * e8); it != top.end() && it->first < (p + 4) * e8; ++it) {
        ++np;
        for (long d : {0L, 1L, -1L}) {  // (an eighth early or late, as it is played)
          const auto o = top.find(it->first + (q - p) * e8 + d);
          if (o != top.end() && o->second % 12 == it->second % 12) { ++eq; break; }
        }
      }
      for (auto it = top.lower_bound(q * e8); it != top.end() && it->first < (q + 4) * e8; ++it) ++nq;
      return np >= 6 && nq >= 6 ? double(eq) / std::max(np, nq) : 0.0;
    };
    if (melodic) {
      for (int b = 4; b + 4 <= nBars; b += 1) {
        double most = 0;
        for (int d = 4; d <= b; d += 4) most = std::max(most, same(b - d, b));
        // (where it begins to come again, not in the middle of it)
        double mid = 0;
        for (int d = 4; d <= b - 2; d += 4) mid = std::max(mid, same(b - 2 - d, b - 2));
        if (most >= 0.55) better(b, std::min(1.0, 0.4 + most) * (b % 4 == 0 ? 1.0 : mid < most - 0.15 ? 0.8 : 0.3), 'm');
      }
      // The melody rests: no note of it begun from a beat and a half before the bar line to half a beat after, better the longer.
      for (int b = 1; b < nBars; ++b) {
        const long at = b * e8;
        auto next = top.lower_bound(at - 2);
        if (next == top.begin()) continue;
        const long prev = std::prev(next)->first, nx = next == top.end() ? at + 99 : next->first;
        if (nx <= at + 1 || prev > at - 3) continue;
        better(b, std::clamp((nx - prev - 4) / 6.0, 0.4, 1.0), 'r');
      }
    }
    // A rare crash: none other within eight bars, under one for every eight bars in all: the bar after it.
    std::vector<int> crash;
    for (const DrumPlanNote& n : notes)
      if (n.drum && (n.key == 49 || n.key == 57 || n.key == 52 || n.key == 55)) {
        const int bar = int((beatAt(n.t) + 0.3) / bpb);
        if (crash.empty() || crash.back() != bar) crash.push_back(bar);
      }
    if (8 * int(crash.size()) <= nBars + 8)
      for (size_t k = 0; k < crash.size(); ++k)
        if ((k == 0 || crash[k] - crash[k - 1] >= 8) && (k + 1 == crash.size() || crash[k + 1] - crash[k] >= 8)) better(crash[k] + 1, 1.0, 'c');
  }
  const bool ask = kMoments > 0 && melodic;
  static const double kRoom = knob("PJ_SWIRL_ROOM", 0.5);
  const std::vector<float> active = melodyActivity(notes, tempo);
  struct Cand { double score; int s, e, c; };
  std::vector<Cand> cand;
  for (int e = first + 3; e <= last + 1; ++e) {
    // Where it ends: a phrase's end (every fourth bar), a section's (the
    // eighth, or where the band changes: busier or sparser, louder or
    // softer after it), the song's end.
    double end = e % 8 == 0 ? 0.3 : e % 4 == 0 ? 0.15 : e % 2 == 0 ? 0.0 : -0.2;
    if (e <= last) {
      const auto a = busy(e - 4, e), b = busy(e, e + 4);
      if (std::fabs(std::log((b.first + 0.1) / (a.first + 0.1))) > 0.45 || std::fabs(b.second - a.second) > 15) end += 0.35;
    } else {
      end += 0.2;
    }
    for (int L : {2, 3, 4, 6, 8}) {
      const int s0 = e - L;
      if (s0 <= first) continue;  // (the brushing has begun, a bar before)
      bool playing = true;
      double c = 0;
      for (int b = s0; b < e; ++b) { playing &= count[b] > 0; c += calm[b]; }
      if (!playing) continue;  // (a general pause: the brushes rest too)
      c /= L;
      // Which cymbal: the ride, else a crash, the first the file does not
      // strike from a beat before the swirl to its end. A stroke on it just
      // after: the swirl leads into it (and lifts first).
      const double on = timeAt(bpb * s0), off = timeAt(bpb * e);
      int pick = -1;
      double into = 0;
      for (int k = 0; k < 3 && pick < 0; ++k) {
        bool free = true;
        for (double t : struck[k]) free &= t < on - beatLen || t >= off - 0.06;
        if (!free) continue;
        pick = k;
        for (double t : struck[k]) into = std::max(into, t >= off - 0.06 && t < off + beatLen ? 0.2 : 0.0);
      }
      if (pick < 0) continue;
      const double fit = ballad ? (L >= 4 ? 0.1 : 0.0) : (L <= 4 ? 0.1 : -0.05);
      // (to the cymbal, and back, at their moments; neither: rather not)
      double turn = 0;
      if (ask) turn = kMoments * (0.45 * moment[s0] + (e <= last ? 0.35 * moment[e] : 0.2) - (moment[s0] < 0.3 ? 0.35 : 0.0));
      else if (kMoments > 0) turn = kMoments * 0.2 * (moment[s0] + (e <= last ? moment[e] : 0.0));
      double kept = 0;  // (the ride or the hi-hat keeping the time: no hand is free)
      for (const DrumPlanNote& n : notes)
        if (n.drum && n.t >= on - 0.5 * beatLen && n.t < off && (n.key == 51 || n.key == 59 || n.key == 53 || n.key == 42 || n.key == 46)) kept += 1.0 / L;
      if (kept >= 1.5) continue;
      double act = 0;
      for (int q = int(bpb * s0); q < int(bpb * e) && q < int(active.size()); ++q) act += active[q] / (bpb * L);
      if (act > kRoom) continue;  // (the melody has the room)
      turn += 0.5 * (0.3 - act);
      cand.push_back({turn + 1.5 * c + end + into + fit + (ballad ? 0.15 : 0) + 0.15 * ur(), s0, e, pick});
      if (c < 0.45) cand.back().score = -1;  // (not in a loud, busy passage)
    }
  }
  std::stable_sort(cand.begin(), cand.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; });
  const int most = int(knob("PJ_SWIRL_MAX", std::clamp(1 + nBars / 40, 1, 3)));
  for (const Cand& k : cand) {
    if (int(out.size()) >= most || k.score < 0.9) break;
    bool apart = true;  // (eight bars at least between two)
    for (const CymbalSwirl& o : out) apart &= k.e + 8 <= o.bar0 || k.s >= o.bar0 + o.bars + 8;
    if (!apart) continue;
    double v = 0;
    int n = 0;
    for (int b = k.s; b < k.e; ++b) { v += drumN[b] ? drumVel[b] : vel[b]; n += drumN[b] ? drumN[b] : count[b]; }
    const int velocity = int(std::clamp(v / std::max(n, 1), 45.0, 90.0));
    out.push_back({timeAt(bpb * k.s), timeAt(bpb * k.e) - 0.06, kKey[k.c], velocity, k.s, k.e - k.s, why[k.s], k.e <= last ? why[k.e] : '-'});
  }
  std::sort(out.begin(), out.end(), [](const CymbalSwirl& a, const CymbalSwirl& b) { return a.on < b.on; });
  return out;
}

// Each drum at the SoundFonts' level (tools/gmcompare.py kits --emit: drumcal_data.h). The table
// holds, for a kit's key, how loud the fonts' average stroke is at four velocities and how loud
// pajupilli's own is at ten (kDrumCalGrid, kDrumCalGridN; both against a piano's note in the same file, dB). An instrument
// rings all its keys in one voice, so its level is one gain (drumGainDb, drumTrimDb: enough for its key that
// needs the most at velocity 127) and each key's the stroke's strength (drumVelocity: the velocity
// at which its own curve reaches the fonts' level). PJ_NODRUMCAL: neither.
namespace {
// The kit's key the drum's gain is not set by: what the model cannot reach at the fonts' level, given up
// evenly over the dynamics (as the key tables do, velocityRemap), so the drum's own strokes keep their top:
// the hi-hat's foot (it set the gain: a file's closed hat at 127 was struck at 98, the open at 53).
// With the table of 2026-12-04 the stick snare's side stick too: measured anew, its blow (PJ_SSNARE_XSTICK_DB)
// reaches 2.4 dB over the old row, not 6, and setting the drum's gain it held the snare's 127 to a stroke of 85
// (of 127); it gives up 4.8 dB at the top instead (it played 3.7 dB under the fonts before the table moved).
bool newDrumTable();
bool drumCalGm2() {
  static const bool k = knob("PJ_DRUMCAL_GM2", 1) > 0;
  return k;
}
bool givesUp(const char* inst, int key) {
  return (key == 44 && std::strcmp(inst, "hi-hat") == 0) ||
         (key == 37 && newDrumTable() && (std::strcmp(inst, "stick-snare") == 0 || std::strcmp(inst, "concert-snare") == 0));
}
// The table: re-emitted 2026-12-04 (each drum as loud against the band as the SoundFonts' is against theirs, its own
// curve measured anew: the cymbals had risen 7-9 dB against the band since 2026-11-21, the hi-hat fallen 3-6;
// tools/gmcompare.py KIT_PIANO_AS_SET); PJ_DRUMCAL_TABLE=0: the table of 2026-11-21.
bool newDrumTable() {
  static const bool k = knob("PJ_DRUMCAL_TABLE", 1) > 0;
  return k;
}
// A key whose model was made louder since the table was measured: its own row moved by as much (dB). The
// stick snare's side stick, PJ_SSNARE_XSTICK_DB (src/sticksnare.cc; measured +5.9 .. +6.8 dB at velocities
// 16 .. 127 for 6): the old table was measured at 0, the new one at 6. (The brushed snare's side stick is the
// same table row's drum but its own blow: unmoved.)
// The hand drums' open tones under the player's ear (PJ_HD_AIM, src/handdrum.cc: the place's scatter and half
// a rebound stroke's taken back by the stroke's speed): measured 80 strokes at velocity 100, dry, K-weighted,
// against PJ_HD_AIM=0: the bongos -0.9 and -1.0 dB, the open high conga -0.8, the low -0.8 (the closed tone
// unmoved); with the conga's rebound taken back whole (PJ_HD_REBOUNDW 1) -1.65 (160 strokes).
double ownShift(const char* inst, int key) {
  static const double x = knob("PJ_SSNARE_XSTICK_DB", 6.0) - (newDrumTable() ? 6.0 : 0.0);
  static const bool aim = handDrumAim() > 0;
  if (aim && std::strcmp(inst, "bongo") == 0) return key == 60 ? -0.9 : key == 61 ? -1.0 : 0.0;
  // (the conga's rebound stroke taken back whole, PJ_HD_REBOUNDW 1: its open tones' mean 0.85 dB further down)
  if (aim && std::strcmp(inst, "conga") == 0) return key == 63 || key == 64 ? (knob("PJ_HD_REBOUNDW", 1.0) >= 1 ? -1.65 : -0.8) : 0.0;
  if (std::strcmp(inst, "wood-blocks") == 0) return 20 * std::log10(blocksGain() / 0.18);  // (woodperc.cc)
  return key == 37 && (std::strcmp(inst, "stick-snare") == 0 || std::strcmp(inst, "concert-snare") == 0) ? x : 0.0;
}
struct DrumCalState {
  bool on = false;
  // (per kit, 0 Standard, 1 Jazz, 2 Brush: the drum's gain, set by that kit's keys; PJ_DRUMCAL_KIT=0: as
  // before, one gain for the drum in every kit, its neediest key's)
  std::vector<std::pair<std::string, double>> gain[3];
  unsigned char map[3][3][128][128];  // (the gain's kit, the stroke's kit, key, velocity)
  bool has[3][128] = {};
  double own(const DrumCal& c, double u) const {  // the key's own level at velocity u, never falling as u rises
    double m = c.own[0];
    if (u <= kDrumCalGrid[0]) return m + 33.3 * std::log10(std::max(u, 1.0) / kDrumCalGrid[0]);
    for (int i = 1; i < kDrumCalGridN; ++i) {
      const double at = m;
      m = std::max(m, double(c.own[i]));
      if (u <= kDrumCalGrid[i]) return at + (u - kDrumCalGrid[i - 1]) / double(kDrumCalGrid[i] - kDrumCalGrid[i - 1]) * (m - at);
    }
    return m;
  }
  static double target(const DrumCal& c, double v) {
    if (v <= kDrumCalVels[0]) return c.target[0] + 33.3 * std::log10(std::max(v, 1.0) / kDrumCalVels[0]);
    int i = 0;
    while (i + 2 < 4 && kDrumCalVels[i + 1] < v) ++i;
    const double a = (v - kDrumCalVels[i]) / double(kDrumCalVels[i + 1] - kDrumCalVels[i]);
    return c.target[i] + a * (c.target[i + 1] - c.target[i]);
  }
  // (the bass drums all as the 18" jazz kick's calibration: one key map, one gain; their own levels
  // the level trims', src/levels_data.h)
  static const char* canon(const char* inst) {
    // (the gran cassa only when the kit plays it, PJ_ORCH_KICK: the orchestra hit's own is as built)
    static const bool kGranCassa = knob("PJ_ORCH_KICK", 0) > 0;
    if (std::strcmp(inst, "concert-snare") == 0) return "stick-snare";
    if (std::strcmp(inst, "tam-tam") == 0 || std::strcmp(inst, "suspended-cymbal") == 0 || std::strcmp(inst, "clash-cymbals") == 0)
      return "crash-cymbal-2";
    return std::strncmp(inst, "jazz-kick", 9) == 0 || std::strcmp(inst, "studio-kick") == 0 ||
                   (kGranCassa && std::strcmp(inst, "concert-bass-drum") == 0)
               ? "jazz-kick"
               : inst;
  }
  double gainOf(const char* inst, int kit) const {
    inst = canon(inst);
    for (const auto& g : gain[kit])
      if (g.first == inst) return g.second;
    return 0;
  }
  static void raise(std::vector<std::pair<std::string, double>>& v, const char* inst, double need) {
    for (auto& g : v)
      if (g.first == inst) { g.second = std::max(g.second, need); return; }
    v.push_back({inst, need});
  }
  DrumCalState() {
    int nRows = 0;
    const DrumCal* const table = drumCalRows(&nRows);
    if (std::getenv("PJ_NODRUMCAL") || nRows == 0 || table[0].kit < 0) return;
    on = true;
    static const bool kByKit = knob("PJ_DRUMCAL_KIT", 1) > 0;
    static const Kit kKits[3] = {Kit::kStandard, Kit::kJazz, Kit::kBrush};
    auto needOf = [&](const DrumCal& c, const char* inst) {
      double need = std::clamp(double(c.target[3]) - own(c, 127), -15.0, 15.0);
      // (an instrument that is a General MIDI program too keeps its level there: its drum keys by the stroke alone)
      if (std::strcmp(inst, "agogo") == 0) need = 0;  // (GM 114)
      return need;
    };
    // The old gain, one for every kit (the brushed snare keeps it: its levels and strokes are the owner's, by ear,
    // 2026-11-30); then each kit's own.
    static std::vector<DrumCal> rows(table, table + nRows);
    // (General MIDI 2's keys over 81, the shaker, jingle bell, bell tree and surdo, by the same measure:
    // tools/kitgm2.py, src/drumcal_gm2_data.h. Until 2026-12-05 they had no row and played at their stand-alone
    // trim: the jingle bell 5-7 dB over the fonts' level, 7-11 dB over the tambourine. PJ_DRUMCAL_GM2=0: as before.)
    if (newDrumTable() && drumCalGm2())
      for (const DrumCal& c : kDrumCalGm2) rows.push_back(c);
    // (every row's kit and key index the tables below: one outside them is left out and named)
    for (size_t i = rows.size(); i-- > 0;)
      if (rows[i].kit < 0 || rows[i].kit > 2 || rows[i].key < 0 || rows[i].key > 127) {
        std::fprintf(stderr, "drum calibration: row %zu (kit %d, key %d) is outside kits 0 .. 2, keys 0 .. 127: left out\n", i, int(rows[i].kit), int(rows[i].key));
        rows.erase(rows.begin() + long(i));
      }
    for (DrumCal& c : rows)
      if (const Drum d = drumFor(c.key, kKits[c.kit], false); d.inst)
        for (float& o : c.own) o += float(ownShift(d.inst, c.key));
    // (the stick snare's strokes with the film's dent round the tip, PJ_SSNARE_DENT, src/sticksnare.cc: a ghost
    // note's contact longer, so softer and darker; measured dry, six strokes a point, K-weighted, against
    // PJ_SSNARE_DENT=0, at the grid's velocities: its rows moved by as much, so a file's stroke keeps its level)
    if (knob("PJ_SSNARE_DENT", 1) > 0)
      for (DrumCal& c : rows)
        if (const Drum d = drumFor(c.key, kKits[c.kit], false); d.inst && std::strcmp(d.inst, "stick-snare") == 0 && (c.key == 38 || c.key == 40)) {
          static const float k38[kDrumCalGridN] = {-9.8f, -4.7f, -4.5f, -3.0f, -2.8f, -2.3f, -1.8f, -1.3f, -0.9f, -0.6f},
                             k40[kDrumCalGridN] = {-11.1f, -6.2f, -3.8f, -2.9f, -2.2f, -1.8f, -1.2f, -1.0f, -0.7f, -0.5f};
          for (int i = 0; i < kDrumCalGridN; ++i) c.own[i] += c.key == 38 ? k38[i] : k40[i];
        }
    // (the guiro under its speed cap, guiroSpeedCap: the rows were single strokes, the long one's 112 the gourd's
    // resonance (15.5 dB, 13 over 96) and both keys' 48 3.6 and 4.4 dB over what the strokes give on the average.
    // Measured dry, 16 strokes a point, K-weighted, against velocity 96, with the cap: the rows from velocity 32
    // up by those, their 96 kept; under 32 as they were)
    for (DrumCal& c : rows)
      if (const Drum d = drumFor(c.key, kKits[c.kit], false); d.inst && std::strcmp(d.inst, "guiro") == 0 && (c.key == 73 || c.key == 74))
        if (guiroSpeedCap(c.key == 74) > 0) {
          static const float kShort[6] = {-9.9f, -3.7f, -3.2f, -2.5f, 4.0f, 5.4f}, kLong[6] = {-6.2f, -3.8f, -2.2f, -1.9f, 5.8f, 5.7f};
          const float* rel = c.key == 73 ? kShort : kLong;
          const float at96 = c.own[7];
          for (int i : {3, 4, 5, 6}) c.own[i] = at96 + rel[i - 3];
          c.own[8] = at96 + rel[4];
          c.own[9] = at96 + rel[5];
        }
    std::vector<std::pair<std::string, double>> all;
    for (const DrumCal& c : rows)
      if (const Drum d = drumFor(c.key, kKits[c.kit], false); d.inst && !(newDrumTable() && givesUp(d.inst, c.key)))
        raise(all, canon(d.inst), needOf(c, d.inst));
    for (int g = 0; g < 3; ++g) {
      for (const DrumCal& c : rows) {
        const Drum d = drumFor(c.key, kKits[c.kit], false);
        if (!d.inst || !kByKit || std::strcmp(d.inst, "brush-snare") == 0) continue;
        if (c.kit == g && !givesUp(d.inst, c.key)) raise(gain[g], canon(d.inst), needOf(c, d.inst));
      }
      for (const auto& a : all) {
        bool found = false;
        for (const auto& x : gain[g]) found |= x.first == a.first;
        if (!found) gain[g].push_back(a);  // (a drum with no key of this kit but those that give up, or not by kit)
      }
    }
    for (const DrumCal& c : rows) {
      const Drum d = drumFor(c.key, kKits[c.kit], false);
      if (!d.inst) continue;
      has[c.kit][c.key] = true;
      for (int gk = 0; gk < 3; ++gk) {
        const double g = gainOf(d.inst, gk);
        // (what the hardest stroke cannot reach, given up evenly in dB over the fonts' dynamics)
        const double over = target(c, 127) - g - own(c, 127), range = target(c, 127) - target(c, 1);
        int u = 1;
        for (int v = 1; v < 128; ++v) {
          double want = target(c, v) - g;
          if (over > 0 && range > 1) want -= std::min(over, 0.9 * range) * (target(c, v) - target(c, 1)) / range;
          while (u < 127 && own(c, u) < want) ++u;
          map[gk][c.kit][c.key][v] = (unsigned char)u;
        }
      }
    }
  }
};
}  // namespace

const DrumCal* drumCalRows(int* n) {
  if (newDrumTable()) {
    *n = int(std::size(kDrumCal));
    return kDrumCal;
  }
  *n = int(std::size(kDrumCalOld));
  return kDrumCalOld;
}

namespace {
const DrumCalState& drumCal() {
  static const DrumCalState s;
  static const bool dbg = [] {
    if (std::getenv("PJ_DRUMCALDBG"))
      for (int k = 0; k < 3; ++k)
        for (const auto& g : s.gain[k]) std::fprintf(stderr, "drumcal: kit %d %s %+.1f dB\n", k, g.first.c_str(), g.second);
    if (std::getenv("PJ_DRUMCALDBG") && s.on)  // (each kit's strokes for its own keys: file velocity 40, 64, 96, 112, 127)
      for (int k = 0; k < 3; ++k)
        for (int key = 35; key < 128; ++key)
          if (s.has[k][key])
            std::fprintf(stderr, "drumcal: kit %d key %d: %d %d %d %d %d\n", k, key, s.map[k][k][key][40], s.map[k][k][key][64],
                         s.map[k][k][key][96], s.map[k][k][key][112], s.map[k][k][key][127]);
    return true;
  }();
  (void)dbg;
  return s;
}
int kitIndex(Kit k) { return k == Kit::kStandard ? 0 : k == Kit::kJazz ? 1 : 2; }
}  // namespace

Kit& drumKitNow() {
  static Kit k = brushKitWanted() ? Kit::kBrush : Kit::kStandard;
  return k;
}

// (The gain is the player's, as velocity's is: the room hears it too (ensemble.cc: vg). The level
// trim is not: it moves the direct sound alone, and a kick trimmed 5 dB down in a hall came out
// 1-2 dB softer and further away. As velocity's, at most +6 dB into the room; what is over goes to the trim.)
// The toms over the SoundFonts' level by PJ_TOM_DB (2 dB, the owner's ear, 2026-11-29), after the velocity
// map: the same strokes, louder.
// The güiro likewise by PJ_GUIRO_DB (the owner's ear, 2026-11-30, of a Latin jazz piece: "guiro doesn't seem loud
// enough"; its soft scrapes are lifted more: drumVelocity).
static double jazzRideDb() {
  static const double k = knob("PJ_JAZZ_RIDE_DB", -1.0);
  return k;
}
static double drumLevelDb(const char* inst) {
  static const double tom = knob("PJ_TOM_DB", 2.0), guiro = knob("PJ_GUIRO_DB", 3.0);
  // (PJ_ORCH_KICK: the gran cassa at the 22"'s loudness, PJ_ORCH_KICK_DB over the jazz kicks' gain)
  static const double cassa = knob("PJ_ORCH_KICK", 0) > 0 ? knob("PJ_ORCH_KICK_DB", 0.0) : 0.0;
  return drumCal().gainOf(inst, kitIndex(drumKitNow())) + (std::strncmp(inst, "tom-", 4) == 0 ? tom : 0.0) + (std::strcmp(inst, "guiro") == 0 ? guiro : 0.0) +
         (cassa != 0 && std::strcmp(inst, "concert-bass-drum") == 0 ? cassa : 0.0) +
         // (the ride in a jazz piece: the owner 2026-12-12, "ride symbal could be 1 db lower"; PJ_JAZZ_RIDE_DB)
         (std::strncmp(inst, "ride-cymbal", 11) == 0 && (jazzBandFile() || jazzPiece()) ? jazzRideDb() : 0.0);
}
double drumGainDb(const char* inst) { return drumCal().on ? std::min(drumLevelDb(inst), 6.0) : 0; }
double drumTrimDb(const char* inst) { return drumCal().on ? std::max(drumLevelDb(inst) - 6.0, 0.0) : 0; }

const char*& chosenKick() {
  // (PJ_KICK_KIND: one of the kicks below; another name would play no bass drum at all, so it is refused with a
  // message and the piece's own choice kept)
  static const char* k = []() -> const char* {
    const char* e = std::getenv("PJ_KICK_KIND");
    if (!e || !*e) return nullptr;
    static const char* const kKinds[] = {"jazz-kick", "jazz-kick-16", "jazz-kick-20", "jazz-kick-22", "studio-kick", "concert-bass-drum"};
    for (const char* kind : kKinds)
      if (std::strcmp(e, kind) == 0) return e;
    std::fprintf(stderr, "PJ_KICK_KIND=%s: not a kick (jazz-kick, jazz-kick-16, jazz-kick-20, jazz-kick-22, studio-kick, concert-bass-drum): ignored\n", e);
    return nullptr;
  }();
  return k;
}

// Which bass drum for the piece (research/jazz_kick_sound.md, research/kick.md; the drummer's
// choice by the band and the room it plays in). The file's Orchestra kit takes the 22", its Power kit the
// studio kick. Otherwise, in order:
//   - Not jazz:
//       - an orchestra (the director's classical reading, orchestral instruments half the parts or
//         more, no electric bass, the bass drum sparse: under 0.3 strokes a beat, no groove's kick):
//         the 22" with its felt strips (the nearest to an orchestra's
//         bass drum: big, low, its ring held short);
//       - pop, rock, funk, disco, soul (an electric bass, an amped band, or a hard four on the
//         floor: a stroke on nearly every beat, on the beat, at velocity 100 or over): the
//         studio kick, ported and damped;
//       - otherwise, acoustic (bossa, folk, a singer's ballad): the 20", open and soft.
//   - Jazz:
//       - a big band (a brass section, or four or more horns): the 22" (the
//         section's hits and the bombs under them); at 240 a minute or faster the 20" (the 22"'s
//         note too long for the time);
//       - an electric bass, or an organ trio: the 20" (the bass's and the organ's low end round it);
//       - a trio or smaller with brushes, or a ballad: the 16" (a small room's drum, high and
//         short under a soft bass);
//       - two or more horns in front at under 200 a minute: the 20" (hard bop, post-bop);
//       - otherwise: the 18", the bebop kick.
const char* chooseKick(const KickSetup& s, std::string* why) {
  char b[300];
  auto say = [&](const char* k, const char* r) {
    if (why) {
      std::snprintf(b, sizeof b, "%s: %s (%d parts, %d horns, %d orchestral; %s bass; %.0f a minute; the kick %.2f a beat, "
                    "%.0f %% on it, velocity %.0f)", k, r, s.parts, s.horns, s.orchestral,
                    s.electricBass ? "an electric" : s.uprightBass ? "an upright" : "no named", s.bpm, s.kicksPerBeat,
                    100 * s.kickOnBeat, s.kickVel);
      *why = b;
    }
    return k;
  };
  // (The file's own kit, where it names a drum: the Orchestra kit's concert bass drum, the Power kit's big one.)
  // (PJ_ORCH_KICK=1: the Orchestra kit's 35 and 36 on the gran cassa, the 34" concert bass drum of the
  // orchestra hit, at the 22"'s level; 0, as heard: the 22" with its felt strips. An owner's choice.)
  static const bool kGranCassa = knob("PJ_ORCH_KICK", 0) > 0;
  if (orchestraKit(s.kitProgram) && kGranCassa) return say("concert-bass-drum", "the Orchestra kit: the gran cassa, 34\", open (PJ_ORCH_KICK)");
  if (orchestraKit(s.kitProgram)) return say("jazz-kick-22", "the Orchestra kit: its concert bass drum, the big drum, damped");
  if (s.kitProgram == 16) return say("studio-kick", "the Power kit: the ported, damped studio kick");
  if (!s.jazz) {
    if (s.classical && !s.electricBass && !s.amped && s.orchestral >= std::max(2, (s.parts + 1) / 2) && s.kicksPerBeat < 0.3)
      return kGranCassa ? say("concert-bass-drum", "an orchestra: the gran cassa, 34\", open (PJ_ORCH_KICK)")
                        : say("jazz-kick-22", "an orchestra: the big drum, damped");
    const bool floor4 = s.kicksPerBeat >= 0.85 && s.kickOnBeat >= 0.85 && s.kickVel >= 100;
    if (s.electricBass || s.amped || floor4) return say("studio-kick", "pop, rock, funk or disco: the ported, damped studio kick");
    return say("jazz-kick-20", "acoustic, not jazz (bossa, folk, a ballad): the open 20\"");
  }
  if (s.brassSection || s.horns >= 4)
    return s.bpm >= 240 ? say("jazz-kick-20", "a big band, fast: the 20\"") : say("jazz-kick-22", "a big band: the 22\"");
  if (s.electricBass || (s.organ && !s.uprightBass)) return say("jazz-kick-20", "an electric bass or an organ trio: the 20\"");
  if (s.parts <= 3 && (s.brushes || s.ballad)) return say("jazz-kick-16", "a trio or smaller, brushes or a ballad: the 16\"");
  if (s.horns >= 2 && s.bpm < 200) return say("jazz-kick-20", "horns in front: the 20\"");
  return say("jazz-kick", "a small group: the 18\" bebop kick");
}

KitTuning& kitTuning() {
  static KitTuning t;
  return t;
}

// Each setup's tuning (the drummer's; the owner's for the bop kit). Notes as MIDI keys: the kick's
// note, its towel; the toms tom-10, 12, 13, 14, 16, 16-low; the snare's top and bottom heads.
//   The bop kit (12-14-18; the 16" kick's trio too): the 18" high with a towel up against it, so it
//     does not muddy the acoustic bass; the rack tom F, the floor tom C (a fourth), the rest of the
//     toms on the chain of fourths (D2 G2 C3 F3 Bb3, the 13" on D3); the snare's top head Eb, its
//     bottom head Ab (a fourth higher).
//   The 20" (post-bop, organ trios): a tone under the bop kit throughout, the kick C2, open.
//   The 22" (big band): the kick A1 with its felt strips; the toms B1 E2 A2 B2 D3 G3 (the 12" D3); the
//     snare C4 over F4.
//   The studio kit (pop, rock, funk): the kick G1, the pillow its own; the toms low (rock: a 12"
//     near A2, a 14" near E2); the snare as built (Bb3 over E4).
namespace {
struct KitPlan { const char* kick; int kickKey; double towel; int tom[6]; int snareTop, snareBottom; const char* what; };
constexpr KitPlan kPlans[] = {
    {"jazz-kick", 41, 2.5, {58, 53, 50, 48, 43, 38}, 63, 68, "the bop kit, 12-14-18"},
    {"jazz-kick-16", 43, 2.5, {58, 53, 50, 48, 43, 38}, 63, 68, "the bop kit with the 16\" kick"},
    {"jazz-kick-20", 36, 1.0, {56, 51, 48, 46, 41, 36}, 62, 67, "the 20\" kit, a tone under the bop kit"},
    {"jazz-kick-22", 33, 1.0, {55, 50, 47, 45, 40, 35}, 60, 65, "the big band's kit"},
    {"studio-kick", 31, 1.0, {50, 45, 43, 40, 36, 33}, 58, 64, "the studio kit"},
};
double hzOf(double key) { return 440 * std::exp2((key - 69) / 12); }
// How well an interval (semitones, mod 12) sits: unison and the fifth best, the thirds and sixths
// well, the seconds and sevenths poorly, the semitone and the tritone worst.
double fit(int iv) {
  static const double k[12] = {1.0, -0.8, -0.2, 0.4, 0.4, 0.7, -0.5, 0.8, 0.3, 0.35, -0.1, -0.6};
  return k[((iv % 12) + 12) % 12];
}
}  // namespace

void planKit(const char* kick, const double pc[12], const double bass[12], std::string* why) {
  static const double kOn = knob("PJ_KIT_TUNE", 1);
  const KitPlan* p = nullptr;
  // (the gran cassa keeps its own pitch; the rest of the kit as the 22"'s)
  const char* plan = std::strcmp(kick, "concert-bass-drum") == 0 ? "jazz-kick-22" : kick;
  for (const KitPlan& q : kPlans)
    if (std::strcmp(q.kick, plan) == 0) p = &q;
  if (!p) {  // (a kick with no plan of its own: the bop kit's, and said so)
    std::fprintf(stderr, "kit tuning: no plan for the kick '%s': the kit tuned as the bop kit's (%s)\n", kick, kPlans[0].kick);
    p = &kPlans[0];
  }
  KitTuning& t = kitTuning();
  // The shift: the whole kit together, -2 .. +2 semitones, its notes against the piece's (the bass's
  // twice; the kick and the two common toms weighed most), a small cost for each semitone moved.
  double tot = 0, totB = 0;
  for (int i = 0; i < 12; ++i) { tot += pc[i]; totB += bass[i]; }
  struct D { int key; double w; };
  const D drums[] = {{p->kickKey, 3.0}, {p->tom[1], 1.5}, {p->tom[3], 1.5}, {p->tom[0], 0.5}, {p->tom[2], 0.5},
                     {p->tom[4], 0.5}, {p->tom[5], 0.5}, {p->snareTop, 0.5}, {p->snareBottom, 0.5}};
  int shift = 0;
  double best = -1e9, at0 = 0;
  if (kOn > 0 && tot + totB > 0) {
    for (int sh = -2; sh <= 2; ++sh) {
      double score = 0;
      for (const D& d : drums)
        for (int i = 0; i < 12; ++i)
          score += d.w * fit(d.key + sh - i) * (pc[i] / std::max(1e-9, tot) + 2 * bass[i] / std::max(1e-9, totB));
      score -= 0.15 * std::abs(sh);
      if (sh == 0) at0 = score;
      if (score > best + 1e-9 || (std::abs(score - best) < 1e-9 && std::abs(sh) < std::abs(shift))) { best = score; shift = sh; }
    }
  }
  t = KitTuning();
  t.set = kOn > 0;
  t.kick = p->kick;
  t.kickHz = hzOf(p->kickKey + shift);
  t.kickDamp = p->towel;
  for (int i = 0; i < 6; ++i) t.tomHz[i] = hzOf(p->tom[i] + shift);
  t.snareTopHz = hzOf(p->snareTop + shift);
  t.snareBottomHz = hzOf(p->snareBottom + shift);
  if (why) {
    static const char* const kN[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
    auto nm = [&](int key) { return std::string(kN[((key % 12) + 12) % 12]) + std::to_string(key / 12 - 1); };
    char b[400];
    std::string w = p->what;
    if (shift) w += std::string(", ") + (shift > 0 ? "+" : "") + std::to_string(shift) + " semitone" + (std::abs(shift) > 1 ? "s" : "") + " for the harmony";
    w += ": the kick " + nm(p->kickKey + shift) + (p->towel > 1 ? " (a towel against it)" : "");
    w += ", the toms";
    for (int i = 5; i >= 0; --i) w += " " + nm(p->tom[i] + shift);
    w += ", the snare " + nm(p->snareTop + shift) + " over " + nm(p->snareBottom + shift);
    std::snprintf(b, sizeof b, " (fit %+.2f, as tuned %+.2f)", best, at0);
    if (kOn > 0 && tot + totB > 0) w += b;
    if (kOn <= 0) w = "each drum its own (PJ_KIT_TUNE=0)";
    *why = w;
  }
}

// A key under 35 that plays a snare (XG's brush tap, swirl, slap, roll, low snare, open rim shot; GS's roll) has
// no row in the table (the fonts' keys 35 .. 81): it was struck at the file's velocity under the gain the drum's
// neediest key set, the brushed snare's +10 dB of the held swirl. A file's XG brush slap (27) at velocity 100
// peaked at 3.3 in every kit, the Brush kit's roll (29) and low snare (31) at 2.6 and 2.9, where the same strokes
// on 38 and 39 peak under 0.4. Such a key takes the map of the kit's key that plays the same stroke of the same
// drum (the Brush kit's 38, 39, 40, 37; the Standard kit's 38), or that drum's ordinary stroke (38) where none
// does (the stick snare's roll and open rim shot). PJ_DRUM_LOWKEYS=0: as before.
static int lowKeyRow(int gmKey, Kit kit, bool gs, int program, int* rowKit) {
  static const bool kOn = knob("PJ_DRUM_LOWKEYS", 1) > 0;
  if (!kOn || gmKey >= 35 || gmKey < 0 || orchestraKit(program) || program == 56) return -1;
  const Drum d = drumFor(gmKey, kit, gs, program);
  if (!d.inst || (std::strcmp(d.inst, "brush-snare") != 0 && std::strcmp(d.inst, "stick-snare") != 0)) return -1;
  const DrumCalState& s = drumCal();
  static const Kit kKits[3] = {Kit::kStandard, Kit::kJazz, Kit::kBrush};
  const int k = kitIndex(kit), order[3] = {k, k == 2 ? 1 : 2, k == 0 ? 1 : 0};
  for (int pass = 0; pass < 2; ++pass)  // (the same stroke; then the drum's ordinary one)
    for (int rk : order)
      for (int j = 35; j < 82; ++j) {
        if (!s.has[rk][j] || (pass == 1 && j != 38)) continue;
        const Drum e = drumFor(j, kKits[rk], false);
        if (e.inst && std::strcmp(e.inst, d.inst) == 0 && (pass == 1 || e.key == d.key)) { *rowKit = rk; return j; }
      }
  return -1;
}

int drumVelocity(int gmKey, Kit kit, int velocity, int program, bool gs) {
  const DrumCalState& s = drumCal();
  const int k = kitIndex(kit);
  if (s.on && velocity >= 1) {
    int rk = 0;
    if (const int j = lowKeyRow(gmKey, kit, gs, program, &rk); j >= 0) return s.map[kitIndex(drumKitNow())][rk][j][std::min(velocity, 127)];
  }
  if ((program == 24 || program == 25 || program == 26) && drumMachineKey(program >= 25, gmKey)) return velocity;  // (a machine's own accent and level)
  if (orchestraKit(program) && gs && gmKey == 25) gmKey = 38;  // (GS/GM2 concert snare roll: as the snare's key)
  if (orchestraKit(program) && gmKey >= 27 && gmKey <= 59) {
    if (gmKey >= 41 && gmKey <= 53) return velocity;  // (the timpani: a General MIDI program's own level)
    if (gmKey >= 27 && gmKey <= 29) gmKey = gmKey == 27 ? 42 : gmKey == 28 ? 44 : 46;
    if (gmKey == 30) gmKey = 51;
    // (each key moved once, as drumFor routes it: 59 to the second cymbal's row, 57, not on through 57 to 49)
    if (gmKey == 59) gmKey = 57;
    else if (gmKey == 57) gmKey = 49;
    // (39 plays the castanets, drumFor: struck at the file's velocity as General MIDI 2's own castanets key, 85,
    // which has no row; until 2026-12-18 by the hand clap's row, 39, which softened them by up to 7 velocity steps.
    // 55, the suspended cymbal, keeps the splash's row: a cymbal's, no row of its own measured; 31 .. 34 and 88
    // have none.)
    if (gmKey == 39) gmKey = 85;
  }
  if ((gmKey >= kKeyCowbellStroke0 && gmKey < kKeyCowbellStroke0 + 16) || (gmKey >= kKeyCowbellMounted0 && gmKey < kKeyCowbellMounted0 + 16)) gmKey = 56;  // (a cowbell stroke: as the cowbell's key)
  // (The güiro's soft scrapes come nearer its firm ones: a velocity under 96 is moved PJ_GUIRO_SOFT (0.5) of
  // the way to 96. In the piece the owner named, the long scrape, the pattern's accent, is written at
  // velocity 45 against the short strokes' 86, and by the fonts' curve came out 8 dB under them: 6.5 dB
  // of that is given back, the short strokes hardly moved. 0: the fonts' curve.)
  if ((gmKey == 73 || gmKey == 74) && velocity >= 1 && velocity < 96) {
    static const double soft = std::clamp(knob("PJ_GUIRO_SOFT", 0.5), 0.0, 1.0);
    velocity = int(std::lround(velocity + soft * (96 - velocity)));
  }
  if (!gs && (gmKey == 13 || gmKey == 14) && drumCalGm2()) gmKey += 73;  // (XG's surdo keys: as GM2's 86, 87)
  if (!s.on || gmKey < 0 || gmKey > 127 || velocity < 1 || !s.has[k][gmKey]) return velocity;
  return s.map[kitIndex(drumKitNow())][k][gmKey][std::min(velocity, 127)];
}

DrumKit::DrumKit(const RoomSpec* room, bool verbose, int voices, Kit kit, int program) {
  kit_ = kit;
  program_ = program;
  drumKitNow() = kit;
  for (int k = 0; k < 128; ++k) {
    part_[k] = key_[k] = -1;
    const Drum d = drumFor(k, kit, false, program);
    const Instrument* in = d.inst ? findInstrument(d.inst) : nullptr;
    if (!in) continue;
    int p = 0;
    while (p < int(parts_.size()) && parts_[p].inst != in) ++p;
    if (p == int(parts_.size())) {
      Part np;
      np.inst = in;
      np.cal.reset(new Calibration(knob("PJ_NOCAL", 0) ? Calibration() : calibrate(*in, 440, nullptr)));
      np.ens.reset(new Ensemble(*in, *np.cal, voices, verbose, room));
      np.ens->setKeepTails(1.5);  // (a stroke rings on past its key's release)
      parts_.push_back(std::move(np));
    }
    part_[k] = p;
    key_[k] = d.key + in->transpose;
  }
}

bool DrumKit::noteOn(int k, int velocity) {
  if (k < 0 || k > 127 || part_[k] < 0) return false;
  parts_[part_[k]].ens->noteOn(key_[k], drumVelocity(k, kit_, velocity, program_));
  held_[k] = true;
  return true;
}

void DrumKit::noteOff(int k) {
  if (k < 0 || k > 127 || !held_[k]) return;
  parts_[part_[k]].ens->noteOff(key_[k]);
  held_[k] = false;
}

void DrumKit::allOff() {
  for (int k = 0; k < 128; ++k) noteOff(k);
}

void DrumKit::renderAdd(float* left, float* right, int n) {
  l_.resize(n);
  r_.resize(n);
  for (Part& p : parts_) {
    p.ens->render(l_.data(), r_.data(), n);
    for (int i = 0; i < n; ++i) { left[i] += l_[i]; right[i] += r_[i]; }
  }
}

int DrumKit::resets() const {
  int n = 0;
  for (const Part& p : parts_) n += p.ens->resets();
  return n;
}

std::string DrumKit::describe() const {
  std::string s;
  for (int p = 0; p < int(parts_.size()); ++p) {
    s += std::string("  ") + parts_[p].inst->name + ":";
    // (every key: the effects kit and the General MIDI 2 keys lie under 35. A part without a key keeps its colon.)
    for (int k = 0; k < 128; ++k)
      if (part_[k] == p) s += std::string(" ") + std::to_string(k) + " " + drumName(k) + ",";
    if (s.back() == ',') s.back() = '\n'; else s += '\n';
  }
  s += "  silent (not built):";
  for (int k = 0; k < 128; ++k)
    if (part_[k] < 0 && *drumName(k)) s += std::string(" ") + std::to_string(k) + " " + drumName(k) + ",";
  if (s.back() == ',') s.back() = '\n'; else s += '\n';
  return s;
}

}  // namespace pajupilli
