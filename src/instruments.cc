#include <algorithm>
#include <array>
#include <atomic>
#include <map>
#include <memory>
#include <mutex>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "gmkeys_data.h"
#include "gmlevels_data.h"
#include "levels_data.h"
#include "velgain_data.h"
#include "velgain_contact.h"
#include "lipcontact.h"
#include "instrument.h"
#include "percextras.h"
#include "knob.h"
#include "vmath.h"

namespace pajupilli {

bool silentBeforeKey(const Instrument& in) {
  static const bool kSynthPreKey = knob("PJ_SYNTH_PREKEY", 0) > 0;
  if (kSynthPreKey) return false;
  static const bool kOrganPreKey = knob("PJ_ORGAN_PREKEY", 0) > 0;
  return in.circuit() || (!kOrganPreKey && std::strcmp(in.family, "tonewheel") == 0);
}
namespace {

// Standard Boehm fingerings, C foot (research/keywork.md section 5).
// Holes 1..16: D#tr Dtr C# C B Bb A G# G#' G F# F E D# D C#; a 17th character
// is the B foot's C hole (left out: open; a C foot has no such hole).
constexpr NoteInfo kNotes[38] = {
    {"xxxxxxxxxxxxxxxxx", 1},  // 59 B3 (B foot)
    {"xxxxxxxxxxxxxxxx", 1},  // 60 C4
    {"xxxxxxxxxxxxxxxo", 1},  // 61 C#4
    {"xxxxxxxxxxxxxxoo", 1},  // 62 D4
    {"xxxxxxxxxxxxxooo", 1},  // 63 D#4
    {"xxxxxxxxxxxxoooo", 1},  // 64 E4
    {"xxxxxxxxxxxooooo", 1},  // 65 F4
    {"xxxxxxxxxxooxooo", 1},  // 66 F#4
    {"xxxxxxxxxooooooo", 1},  // 67 G4
    {"xxxxxxxoxooooooo", 1},  // 68 G#4
    {"xxxxxxoxoooooooo", 1},  // 69 A4
    {"xxxxxooxoooooooo", 1},  // 70 Bb4 (thumb)
    {"xxxxoooxoooooooo", 1},  // 71 B4
    {"xxxooooxoooooooo", 1},  // 72 C5
    {"xxoooooxoooooooo", 1},  // 73 C#5
    {"xxoxxxxxxxxxxxoo", 2},  // 74 D5 (C# hole vents)
    {"xxoxxxxxxxxxxooo", 2},  // 75 D#5 (the flutes play it by PJ_FLUTE_DS5's, noteInfo(inst, midi) below; there too the piccolo's E6, D6, A#6, B6 and the alto's E6)
    {"xxxxxxxxxxxxoooo", 2},  // 76 E5
    {"xxxxxxxxxxxooooo", 2},  // 77 F5
    {"xxxxxxxxxxoxoooo", 2},  // 78 F#5 (middle finger: the ring-finger F# barely holds its register)
    {"xxxxxxxxxooooooo", 2},  // 79 G5
    {"xxxxxxxoxooooooo", 2},  // 80 G#5
    {"xxxxxxoxoooooooo", 2},  // 81 A5
    {"xxxxxooxoooooooo", 2},  // 82 Bb5
    {"xxxxoooxoooooooo", 2},  // 83 B5
    {"xxxooooxoooooooo", 2},  // 84 C6
    {"xxoooooxoooooooo", 2},  // 85 C#6
    {"xxoxxxxxxooooooo", 3},  // 86 D6 (G4 fingering, vented)
    {"xxxxxxxoxxxxxooo", 3},  // 87 D#6
    {"xxxxxxoxoxxxoooo", 3},  // 88 E6
    {"xxxxxoxxxxxooooo", 3},  // 89 F6
    {"xxxxooxxxxooxooo", 3},  // 90 F#6
    {"xxxoxxxxxooooooo", 3},  // 91 G6
    {"xxooxxxoxooooooo", 3},  // 92 G#6
    {"xxoxxxoxoxxxoooo", 3},  // 93 A6 (hole 12 closed, 2026-12-03: the old xxoxxxoxoxxooooo 10-14 dB under its neighbours, its next resonance 184 c away; now 410)
    {"xooxxooxoxxooxoo", 3},  // 94 Bb6
    {"xoxxooxxxoxooxoo", 3},  // 95 B6 (D trill key as the vent; the 11th key down, 2026-12-03: the old xoxxooxxxooooxoo
                              // "+1 c" was a mixture of two states the calibration read between them, played +8..+15 c;
                              // now 0..+1 c at v40..v120; with the D# trill key +21)
    {"xxxoooxoxxxooxoo", 4},  // 96 C7 (2026-12-03: the 5th and 6th keys up, of all one or two keys from the old
                              // xxxoxxxoxxxooxoo, +28..+39 c in -play at the lips' limit: 0 c at v40..v120 by breath x1.45,
                              // clarity 0.99; no gizmo: with it the B foot's C7 was +50 c)
};

// Piccolo (C, D foot), alto (G) and bass (C) flutes: Boehm system, the same
// fingerings. Bores: piccolo ~10.5 mm (its own since 2026-12-04: a cylindrical head and a
// body narrowing to the foot, src/flute.cc; PJ_PICC_CONE=0 the flute's x0.55 with its head
// taper), alto 26 mm, bass 35 mm. A D foot ends where an open
// end sounds the flute's D4 fingering (fitted with -imp).
const Instrument kFlutes[] = {
    {"flute", 0, 59, 96, 1.0, 1.0, 1.0, 48000, 633.3, false, true, 0, 1.0},
    {"flute-c", 0, 60, 96, 1.0, 1.0, 1.0, 48000, 600.4, false, false, 0, 1.0},
    {"piccolo", 12, 62, 95, 0.5, 0.55, 0.7071, 96000, 528.0, true, false, -5, 0.7},
    {"alto", -5, 60, 93, 1.3348, 1.37, 1.1553, 36000, 600.4, false, false, 15, 1.4},
    {"bass", -12, 60, 86, 2.0, 1.84, 1.4142, 24000, 600.4, false, false, 30, 3.0},
};

}  // namespace

// The designed instruments (src/designs.cc).
extern const Instrument kDesigned[];
double bassoonFs();
double tubaFs(double def);
extern const int kNumDesigned;
void checkDesignRanges();  // (src/designs.cc)
static bool& checkingDesigns() { static thread_local bool on = false; return on; }  // (while it runs)
// The brass (src/brass.cc).
extern const Instrument kBrass[];
extern const int kNumBrass;
extern const Instrument kLeads[];
extern const int kNumLeads;
extern const Instrument kPlucked[];
extern const int kNumPlucked;
extern const Instrument kModals[];
extern const int kNumModals;
extern const Instrument kOrchestraHit;  // (src/orchhit.cc)
extern const Instrument kStringEnsemble1, kStringEnsemble2, kStringTremolo, kStringPizzicato;  // (src/orchhit.cc, src/stringsect.cc)
extern const Instrument kChoirInstruments[];  // (src/choir.cc)
extern const Instrument kBrassSection;  // (src/brasssect.cc)
extern const int kNumChoirInstruments;

double drumTrimDb(const char* inst);  // (drumkit.cc: a drum at the SoundFonts' level, what its gain leaves over)
std::uint64_t drumTrimEpoch();
// The rows an instrument plays by: its own, or another's it is made as.
// The fiddle on the violin's construction (Violin.md, Step 2): the violin's rows until its own are
// measured again (gmcompare.py levels and keys, velcurve.py, the slurs' practice; its level trim is
// its own, src/levels_data.h).
// (The Wiener and the Baroque oboe, the Oehler and the classical clarinet, the French bassoon: their parent's bore,
// keys and compass with a reed or a voicing of their own, not period or national instruments' bores. The rotary C
// trumpet and the F tuba have bores of their own but no rows measured: they play by the trumpet's and the tuba's since
// 2026-12-20; the C trumpet stood 8 dB over the B flat one without them. The clarinets in A and E flat and the bass have levels
// and velocity rows of their own, but no key row: every key as the model plays it.)
// Measured rows alone: which fingerings an instrument plays goes by its design (noteInfo), the speaking times, the leads and
// the holds by their own lists (brassSpeakAhead, leadOf, strokeHold, noteAhead); a new variant is put in each that it needs.
const char* calibName(const char* inst) {
  if (std::strcmp(inst, "fiddle") == 0 || std::strcmp(inst, "kontra") == 0) return "violin";
  if (std::strcmp(inst, "oehler-clarinet") == 0 || std::strcmp(inst, "classical-clarinet") == 0) return "clarinet";
  if (std::strcmp(inst, "wiener-oboe") == 0 || std::strcmp(inst, "baroque-oboe") == 0) return "oboe";
  if (std::strcmp(inst, "french-bassoon") == 0) return "bassoon";
  if (std::strcmp(inst, "rotary-trumpet") == 0 || std::strcmp(inst, "rotary-trumpet-c") == 0) return "trumpet";
  if (std::strcmp(inst, "f-tuba") == 0) return "tuba";
  if (std::strcmp(inst, "double-horn") == 0 || std::strcmp(inst, "wiener-horn") == 0) return "horn";
  if (std::strcmp(inst, "german-trombone") == 0) return "trombone";
  if (std::strcmp(inst, "alto-recorder") == 0) return "recorder";  // (one instrument under two names)
  if (std::strcmp(inst, "mbira") == 0) return "kalimba";
  if (std::strcmp(inst, "vibraphone-25r") == 0) return "vibraphone";
  if (std::strcmp(inst, "classical-viola") == 0) return "viola";
  if (std::strcmp(inst, "slide-guitar") == 0) return "steel-guitar";  // (these two 2026-12-20: the guitar 7 dB over the steel guitar it is, the viola as first built; without a row 3 dB under it until 2026-12-20)
  if (percExtrasName(inst)) return "perc-extras";  // (the castanets, the finger snap, the slapstick, the sticks: the same model)
  return inst;
}

// Where the SoundFonts put the instrument's General MIDI program against their piano, over the
// common loudness (tools/gmcompare.py levels --emit): -play's channel fader (src/midifile.cc), so the
// room's sound follows it as the direct sound does. PJ_NOGMLEVELS: none.
double gmLevelDb(const char* inst) {
  // (PJ_NOGMLEVELS as the others since this run: 0, "off" or empty leaves the rows on; a raw getenv != nullptr
  // took any value, 0 too, for off, lens review Ted9e3ca4.)
  static const bool off = knob("PJ_NOGMLEVELS", 0) > 0, noKeys = knob("PJ_NOGMKEYS", 0) > 0;
  if (off) return 0;
  // (PJ_PIZZ_OLD=1: the bowed pizzicato section at its old level; the row is the plucked one's)
  static const bool pizzOld = knob("PJ_PIZZ_OLD", 0) > 0;
  if (pizzOld && std::strcmp(inst, "pizzicato-strings") == 0) return -3.7;
  // (the SoundFonts' Fiddle sits 0.2 dB under their Violin against their piano, research/gm_levels.md: +5.3 against +5.5 dB
  // at velocity 96)
  const double own = std::strcmp(inst, "fiddle") == 0 || std::strcmp(inst, "kontra") == 0 ? -0.2 : 0;
  // vibraphone-25r has its own measured GM level row (-3.3 dB) while inheriting vibraphone's velocity/key/decay rows.
  if (std::strcmp(inst, "vibraphone-25r") != 0) inst = calibName(inst);
  for (const GmLevel& t : kGmLevels)
    if (std::strcmp(t.name, inst) == 0) return noKeys && isGmMakeUp(t.name) ? 0 : t.db + own;
  return 0;
}
namespace {
// (the paired make-up rows: each instrument in kGmMakeUpNames carries a make-up gain in gmlevels_data.h paired with
// an all-negative key curve in gmkeys_data.h, toggled together by PJ_NOGMLEVELS / PJ_NOGMKEYS)
constexpr bool makeUpsPaired() {
  for (const char* name : kGmMakeUpNames) {
    bool hasLevel = false;
    for (const GmLevel& l : kGmLevels)
      if (gmSameName(l.name, name)) hasLevel |= (l.db > 0);
    bool low = false;
    for (const GmKeys& k : kGmKeys)
      if (gmSameName(k.name, name))
        for (int i = 0; i < k.n; ++i) {
          low |= k.db[i] < -15;
          if (k.db[i] > 2) return false;  // (all but level or under, as the reverse check has it)
        }
    if (!hasLevel || !low) return false;
  }
  // Reverse check: any high make-up gain (> 12 dB) paired with a deeply negative all-<=2 dB key curve
  // must be registered in kGmMakeUpNames so PJ_NOGMKEYS / PJ_NOGMLEVELS toggle them together.
  for (const GmLevel& l : kGmLevels) {
    if (!(l.db > 12.0f)) continue;
    bool hasDeepNeg = false, hasHighPos = false;
    for (const GmKeys& k : kGmKeys)
      if (gmSameName(k.name, l.name))
        for (int i = 0; i < k.n; ++i) {
          if (k.db[i] < -15.0f) hasDeepNeg = true;
          if (k.db[i] > 2.0f) hasHighPos = true;
        }
    if (hasDeepNeg && !hasHighPos && !isGmMakeUp(l.name)) return false;
  }
  return true;
}
static_assert(makeUpsPaired(), "gmlevels_data.h: kGmMakeUpNames entry missing a gmlevels_data.h row or a negative gmkeys_data.h curve, or a level over 12 dB with a deep negative curve not in kGmMakeUpNames");
constexpr bool levelsStand() {
  for (const GmLevel& l : kGmLevels) {
    int n = 0;
    for (const GmLevel& m : kGmLevels) n += gmSameName(l.name, m.name);
    if (n != 1 || !(l.db > -30 && l.db < 45)) return false;
  }
  return true;
}
static_assert(levelsStand(), "gmlevels_data.h: a name twice, or a level outside -30 .. 45 dB");
constexpr bool levelTrimsStand() {
  constexpr size_t n = sizeof(kLevelTrims) / sizeof(kLevelTrims[0]);
  for (size_t i = 0; i < n; ++i) {
    if (!kLevelTrims[i].name || !kLevelTrims[i].name[0]) return false;
    if (!(kLevelTrims[i].db >= -60.0f && kLevelTrims[i].db <= 60.0f)) return false;
    for (size_t j = 0; j < i; ++j)
      if (gmSameName(kLevelTrims[i].name, kLevelTrims[j].name)) return false;
  }
  return true;
}
static_assert(levelTrimsStand(), "levels_data.h: kLevelTrims entries must have non-empty unique names and finite dB in [-60, 60]");
double levelTrimByName(const char* name) {
  const double drum = drumTrimDb(name);
  for (const LevelTrim& t : kLevelTrims)
    if (std::strcmp(t.name, name) == 0) return fastPow(10.0, (t.db + drum) / 20);
  return fastPow(10.0, drum / 20);
}
}  // namespace
// The instruments at a common loudness: each one's trim (tools/levels.py),
// as a factor. PJ_NOLEVELS: none (the tool measures the untrimmed levels).
// (Asked for every voice every block: the last answers kept, by the instrument's address, each
// thread its own, until drumTrimEpoch moves: every change of the kit, whose gain a drum's trim holds, must move it.)
double levelTrim(const Instrument& inst) {
  // (PJ_NOLEVELS as the others: 0, "off" or empty leaves the trims on, lens review Ted9e3ca4.)
  static const bool off = knob("PJ_NOLEVELS", 0) > 0;
  if (off) return 1;
  // (keyed by address, name, plainLips, and drumTrimEpoch so stack copies, toggled plainLips,
  // and in-process drumKitNow() changes never read a stale cached trim)
  struct Kept {
    const Instrument* inst = nullptr;
    char name[64] = {};
    bool plainLips = false;
    double trim = 1;
    std::uint64_t epoch = 0;
  };
  thread_local Kept kept[64];
  const std::uint64_t ep = drumTrimEpoch();
  const char* const nm = inst.name ? inst.name : "";
  Kept& k = kept[(reinterpret_cast<std::uintptr_t>(&inst) >> 3) & 63];
  if (k.inst != &inst || k.plainLips != inst.plainLips || k.epoch != ep || std::strcmp(k.name, nm) != 0) {
    double t = levelTrimByName(nm);
    if (inst.lip() && lipContactOn(inst)) {  // (the lips' soft contact: its level against HEAD's, velgain_contact.h)
      const char* const base = lipBaseName(nm);
      for (const LevelContact& c : kLevelContact)
        if (std::strcmp(c.name, base) == 0) { t *= fastPow(10.0, c.db / 20); break; }
    }
    // (A brass ff form, lipcontact.h brassFF: its own velocity row puts 0 dB at velocity 90, where it plays
    // louder than HEAD's; the part's level kept HEAD's, tools/velcurve.py part_level, PJ_FF_DB: the
    // trumpet's at 24..127 +4.4..+5.7 dB over it, mean 5.0.)
    if (const FFForm* ff = brassFF(inst)) t *= fastPow(10.0, lipContactKnob(nm, "PJ_FF_DB", ff->db, false) / 20);
    k.inst = &inst;
    std::snprintf(k.name, sizeof k.name, "%s", nm);
    k.plainLips = inst.plainLips;
    k.trim = t;
    k.epoch = ep;
  }
  return k.trim;
}

// The sample players' curve (TiMidity++ with FluidR3, its median over every
// GM program and drum: 33 log10(v / 127) dB, v^(5/3) in amplitude) less this
// instrument's own (its physics: the hammer, the breath), both from velocity
// 90; measured by tools/velcurve.py -emit. PJ_NOVELGAIN: none.
namespace {
const VelGain* velGainOf(const Instrument& inst) {
  // (PJ_NOVELGAIN as the others: 0, "off" or empty leaves the rows on, lens review Ted9e3ca4.)
  static const bool off = knob("PJ_NOVELGAIN", 0) > 0;
  if (off) return nullptr;
  struct Kept {
    const Instrument* inst = nullptr;
    char name[64] = {};
    bool plainLips = false;
    const VelGain* row = nullptr;
  };
  thread_local Kept kept[64];
  const char* const nm = inst.name ? inst.name : "";
  Kept& k = kept[(reinterpret_cast<std::uintptr_t>(&inst) >> 3) & 63];
  if (k.inst == &inst && k.plainLips == inst.plainLips && std::strcmp(k.name, nm) == 0) return k.row;
  const VelGain* found = nullptr;
  if (inst.lip()) {
    if (lipContactOn(inst)) {  // (the lips' soft contact on: its own rows, lipcontact.h)
      const char* const base = lipBaseName(nm);
      for (const VelGain& t : kVelGainsContact)
        if (t.name && std::strcmp(t.name, base) == 0) { found = &t; break; }
    }
    if (!found) {
      if (const FFForm* ff = brassFF(inst)) {  // (its ff form: its own row, the level per velocity measured with it)
        char ffName[64];
        std::snprintf(ffName, sizeof ffName, "%s+ff", ff->inst);
        for (const VelGain& t : kVelGains)
          if (std::strcmp(t.name, ffName) == 0) { found = &t; break; }
      }
    }
  }
  if (!found) {
    const char* const want = calibName(nm);
    for (const VelGain& t : kVelGains)
      if (std::strcmp(t.name, want) == 0) { found = &t; break; }
  }
  k.inst = &inst;
  std::snprintf(k.name, sizeof k.name, "%s", nm);
  k.plainLips = inst.plainLips;
  k.row = found;
  return found;
}
// (tableDb divides by the steps between the table's velocities: checked as the file is built, lens review T2159f7b9 / T49269f2a)
constexpr bool velocitiesRise() {
  if (kVelGainN < 2) return false;
  for (int i = 0; i + 1 < kVelGainN; ++i)
    if (kVelGainVels[i] >= kVelGainVels[i + 1]) return false;
  return kVelGainVels[0] >= 1 && kVelGainVels[kVelGainN - 1] == 127;
}
static_assert(velocitiesRise(), "velgain_data.h: kVelGainVels must have at least 2 entries rising from 1 or more to 127");
template <size_t N>
constexpr bool velGainsStand(const VelGain (&rows)[N]) {
  auto eq = [](const char* a, const char* b) {
    while (*a && *a == *b) ++a, ++b;
    return *a == *b;
  };
  for (size_t i = 0; i < N; ++i) {
    if (!rows[i].name || !rows[i].name[0]) return false;
    for (int j = 0; j < kVelGainN; ++j)
      if (!(rows[i].db[j] >= -80.0f && rows[i].db[j] <= 40.0f)) return false;
    for (size_t k = 0; k < i; ++k)
      if (eq(rows[i].name, rows[k].name)) return false;
  }
  return true;
}
static_assert(velGainsStand(kVelGains), "velgain_data.h: kVelGains entries must have non-empty unique names and finite dB in [-80, 40]");
static_assert(velGainsStand(kVelGainsContact), "velgain_contact.h: kVelGainsContact entries must have non-empty unique names and finite dB in [-80, 40]");
double gmDb(double v) { return 33.3 * std::log10(v / 90); }
const double* gmDbTable() {
  static const std::array<double, 128> t = [] {
    std::array<double, 128> a{};
    a[0] = gmDb(1.0);
    for (int v = 1; v < 128; ++v) a[v] = gmDb(double(v));
    return a;
  }();
  return t.data();
}
// extrapolateLow: true for velocityGainDb (gain-shaped instruments assume flat physical loudness below
// kVelGainVels[0] = 8 so v=1..7 keep following gmDb down to ~-65 dB instead of freezing at v=8);
// false for velocityRemap (struck/plucked instruments keep t.db[0] constant so u=1..8 stay monotonic).
double tableDb(const VelGain& t, double v, bool extrapolateLow = false) {
  if (extrapolateLow && v < kVelGainVels[0])
    return t.db[0] + gmDb(std::max(v, 1.0)) - gmDb(kVelGainVels[0]);
  v = std::clamp(v, double(kVelGainVels[0]), 127.0);
  int i = 0;
  while (i + 2 < kVelGainN && kVelGainVels[i + 1] < v) ++i;
  const double a = (v - kVelGainVels[i]) / double(kVelGainVels[i + 1] - kVelGainVels[i]);
  return t.db[i] + a * (t.db[i + 1] - t.db[i]);
}
}  // namespace

int velocityByDb(int velocity, double db) {
  const int v = std::clamp(velocity, 1, 127);
  if (!std::isfinite(db)) return std::isnan(db) ? v : (db > 0 ? 127 : 1);
  if (db == 0) return v;
  // Clamp in double before std::lround / int cast so huge positive dB never overflows signed int.
  const double target = 90.0 * std::pow(10.0, (gmDb(v) + db) / 33.3);
  if (!std::isfinite(target)) return db > 0 ? 127 : 1;
  return int(std::lround(std::clamp(target, 1.0, 127.0)));
}

static double gmRowDb(const Instrument& inst, int key);

double gmKeyDb(const Instrument& inst, int key) {
  const double db = gmRowDb(inst, key);
  // (The Baroque oboe plays by the oboe's row, and its softer reed speaks C#4 and A#5 4.0 and 3.3 dB over the oboe's,
  // its other keys within about 2: those two brought back. PJ_BAROQUE_OBOE_KEYS=0: not)
  if (key != 61 && key != 82) return db;
  static const bool kKeys = knob("PJ_BAROQUE_OBOE_KEYS", 1) > 0 && knob("PJ_BAROQUE_OBOE", 1) > 0 && knob("PJ_NOGMKEYS", 0) <= 0;
  return kKeys && std::strcmp(inst.name, "baroque-oboe") == 0 ? db - (key == 61 ? 4.0 : 3.3) : db;
}

namespace {
void logLevelDbg(const Instrument& inst, const GmKeys* row, int foldHi, bool bagFlat) {
  static const bool kSay = knob("PJ_LEVELDBG", 0) > 0;
  if (!kSay) return;
  // Fast per-thread seen cache avoids acquiring the global mutex on steady-state alternating lookups.
  struct Seen { const char* name = nullptr; bool plainLips = false; };
  thread_local Seen tlSeen[32];
  const size_t slot = (reinterpret_cast<std::uintptr_t>(inst.name) >> 2 ^ size_t(inst.plainLips)) & 31;
  if (tlSeen[slot].name == inst.name && tlSeen[slot].plainLips == inst.plainLips) return;
  tlSeen[slot] = {inst.name, inst.plainLips};
  static std::mutex mu;
  static std::set<std::pair<std::string, bool>> said;
  std::lock_guard<std::mutex> lock(mu);
  if (!said.insert({inst.name, inst.plainLips}).second) return;
  const VelGain* const v = velGainOf(inst);
  static const bool noLevels = knob("PJ_NOGMLEVELS", 0) > 0, noKeys = knob("PJ_NOGMKEYS", 0) > 0;
  static const bool pizzOld = knob("PJ_PIZZ_OLD", 0) > 0;
  const char* level = "none";
  if (!noLevels) {
    if (pizzOld && std::strcmp(inst.name, "pizzicato-strings") == 0) {
      level = "PJ_PIZZ_OLD";
    } else {
      const char* cn = std::strcmp(inst.name, "vibraphone-25r") == 0 ? inst.name : calibName(inst.name);
      for (const GmLevel& l : kGmLevels)
        if (std::strcmp(l.name, cn) == 0) {
          level = noKeys && isGmMakeUp(l.name) ? "none" : l.name;
          break;
        }
    }
  }
  const char* keyRow = row ? row->name : "none";
  const char* note = bagFlat ? " (flattened mean)" : foldHi < 127 ? " (by the key that sounds)" : "";
  std::fprintf(stderr, "level: %s%s: trim %+.1f dB, General MIDI level %+.1f dB (row %s), velocity row %s, key row %s%s\n",
               inst.name, inst.plainLips ? " (plainLips)" : "", 20 * std::log10(levelTrim(inst)),
               gmLevelDb(inst.name), level, v ? v->name : "none", keyRow, note);
}
}  // namespace

static double gmRowDb(const Instrument& inst, int key) {
  // (PJ_NOGMKEYS=1: no rows. A knob as the others since 2026-12-18: 0, "off" or empty leaves the rows on; until
  // then any value, 0 too, turned them off.)
  // (The paired make-up rows in gmlevels_data.h and their negative curves in gmkeys_data.h are one fit:
  // off with PJ_NOGMLEVELS=1 too, as the gain is with PJ_NOGMKEYS=1.)
  static const bool off = knob("PJ_NOGMKEYS", 0) > 0, noLevels = knob("PJ_NOGMLEVELS", 0) > 0;
  if (off || (noLevels && isGmMakeUp(calibName(inst.name)))) {
    logLevelDbg(inst, nullptr, 127, false);
    return 0;
  }
  // (asked at every note: per-thread 32-slot direct-mapped cache by instrument name address avoids thrashing on multi-instrument threads)
  struct RowCache { const char* name = nullptr; const GmKeys* row = nullptr; int foldLo = 0, foldHi = 127; };
  thread_local RowCache cache[32];
  RowCache& rc = cache[(reinterpret_cast<std::uintptr_t>(inst.name) >> 2) & 31];
  if (rc.name != inst.name) {
    rc.name = inst.name;
    rc.row = nullptr;
    rc.foldLo = 0, rc.foldHi = 127;
    static const bool fold = knob("PJ_BARS_ROWFOLD", 1) > 0;
    bool inFolds = false;
    // (the marimba's, the music box's, the dulcimer's, the taiko's, and the octave-folding recorders'/ocarinas': kGmFolds)
    const char* const plainName = calibName(inst.name);
    for (const GmFold& f : kGmFolds)
      if (std::strcmp(inst.name, f.name) == 0 || std::strcmp(plainName, f.name) == 0) {
        inFolds = true;
        if (fold) rc.foldLo = f.lo, rc.foldHi = f.hi;
        // (the ducts' compasses are written twice, in src/designs.cc and there)
        if (inst.design && std::strcmp(inst.name, f.name) == 0 && (inst.lo + inst.transpose != f.lo || inst.hi + inst.transpose != f.hi))
          std::fprintf(stderr, "%s: sounds %d .. %d, but its level row folds at %d .. %d (kGmFolds, src/gmkeys_data.h)\n", inst.name,
                       inst.lo + inst.transpose, inst.hi + inst.transpose, f.lo, f.hi);
      }
    // (PJ_FRETLESS_KEYROW=0: the fretless's row as it was until 2026-12-04, src/gmkeys_data.h;
    // empty, "auto", or invalid values count as unset so PJ_KEYROW_TREND=0 still takes effect.)
    static const double fretlessKnob = knob("PJ_FRETLESS_KEYROW", -1.0);
    static const bool oldFretless = fretlessKnob >= 0.0 && fretlessKnob <= 0.0;
    static const bool fretlessEnvSet = fretlessKnob >= 0.0;
    const char* want = std::strcmp(inst.name, "fretless-bass") == 0 && oldFretless ? "fretless-bass-row1203" : calibName(inst.name);
    // (the same instrument under another name: the flute with the C foot, the bass + lead without its filter's wandering.
    // Their rows elsewhere are their own; a key row they had not until 2026-12-20)
    if (std::strcmp(inst.name, "flute-c") == 0) want = "flute";
    if (std::strcmp(inst.name, "lead-bass+lead-nolfo") == 0) want = "lead-bass+lead";
    // (PJ_TUNEDPERC_KEYROW=0: the struck instruments' rows, and the tuba's, as they were until 2026-12-05, NAME-row1204; the
    // new ones fitted by tools/keytrend.py against the models as they now play and the fonts' trend)
    static const bool oldPerc = knob("PJ_TUNEDPERC_KEYROW", 1) <= 0;
    std::string old;
    if (oldPerc || (!fold && inFolds)) {
      old = std::string(want) + "-row1204";
      for (const GmKeys& t : kGmKeys)
        if (old == t.name) { want = t.name; break; }
    }
    // (PJ_SYNTH_KEYROW=0: the synth leads', pads' and effects' rows as they were until 2026-12-05, NAME-row1205s:
    // they copied the fonts' sample zones, steps of 3-7 dB between neighbours the models do not have; now the
    // fonts' cubic trend less the model's own keys, as tools/keytrend.py fits the struck instruments)
    static const bool oldSynth = knob("PJ_SYNTH_KEYROW", 1) <= 0;
    std::string olds;
    if (oldSynth) {
      olds = std::string(want) + "-row1205s";
      for (const GmKeys& t : kGmKeys)
        if (olds == t.name) { want = t.name; break; }
    }
    // (PJ_KEYROW_TREND=0: the rows as they were until 2026-12-05 for the strings, guitars, basses, ethnic
    // instruments, percussion and sound effects refitted that day, and for every other instrument that has a
    // NAME-row1205k row (the clarinet among them), NAME-row1205k: they copied the fonts' sample
    // zones; now the fonts' cubic trend less the model's own keys, tools/keytrend.py --suffix -row1205k)
    static const bool oldTrend = knob("PJ_KEYROW_TREND", 1) <= 0;  // (of the basses the fretless alone: the electric, pick and slap basses were not refitted)
    std::string oldk;
    if (oldTrend || (!fold && inFolds)) {
      oldk = std::string(want) + "-row1205k";
      for (const GmKeys& t : kGmKeys)
        if (oldk == t.name) { want = t.name; break; }
    }
    if (oldTrend && std::strcmp(want, "fretless-bass") == 0 && !fretlessEnvSet)
      want = "fretless-bass-row1203";
    // (PJ_HARP_POWER=0: the harp's board heard through its two microphones alone, src/harp.cc, and its row as
    // fitted to that, harp-row1205h)
    // (PJ_CLARINET_KEYROW=0: the clarinet's row as it was until 2026-12-11, clarinet-row1211: fitted to an
    // older build, it asked the throat G#4 for +8.2 dB, and that note now speaks 8 dB over its neighbours)
    // (both asked of the instrument's plain name, not of `want`: PJ_KEYROW_TREND=0 has by now renamed it to
    // NAME-row1205k, and these two knobs' own rows could not be reached together with it)
    static const bool oldClar = knob("PJ_CLARINET_KEYROW", 1) <= 0;
    static const bool oldHarp = knob("PJ_HARP_POWER", 1) <= 0;
    const char* const plain = calibName(inst.name);
    if (std::strcmp(plain, "clarinet") == 0 && oldClar)
      for (const GmKeys& t : kGmKeys)
        if (std::strcmp(t.name, "clarinet-row1211") == 0) { want = t.name; break; }
    if (std::strcmp(plain, "harp") == 0 && oldHarp)
      for (const GmKeys& t : kGmKeys)
        if (std::strcmp(t.name, "harp-row1205h") == 0) { want = t.name; break; }
    // (PJ_PIANO_KEYROW=0: the pianos' rows as they were until 2026-12-05, NAME-row1205p, or none: the grand, the
    // bright piano and the upright had none. Now each evens its keys about its own trend, tools/pianoeven.py)
    static const bool oldPiano = knob("PJ_PIANO_KEYROW", 1) <= 0;
    bool pianoNone = false;
    if (oldPiano) {
      static const char* const kPianos[] = {"grand-piano", "bright-piano", "electric-grand", "honky-tonk", "upright-piano"};
      for (const char* p : kPianos)
        if (std::strcmp(want, p) == 0) {
          pianoNone = true;
          const std::string oldp = std::string(want) + "-row1205p";
          for (const GmKeys& t : kGmKeys)
            if (oldp == t.name) { want = t.name, pianoNone = false; break; }
          break;
        }
    }
    // (PJ_PIANO_LOUDROW=0: the grand's, the bright piano's and the upright's rows by evenness alone, NAME-row1205e:
    // their treble from C6 now goes toward a line in perceived loudness, tools/pianoloud.py: heard, the keys
    // around C7 were quieter than the top)
    // (the honky-tonk's and the electric grand's treble refitted the same way on 2026-12-06: PJ_HONKY_LOUDROW=0,
    // PJ_CP_LOUDROW=0 each its row by evenness alone, NAME-row1205e, as PJ_PIANO_LOUDROW=0 does for all five)
    static const bool oldLoud = knob("PJ_PIANO_LOUDROW", 1) <= 0;
    static const bool oldHonky = knob("PJ_HONKY_LOUDROW", 1) <= 0, oldCp = knob("PJ_CP_LOUDROW", 1) <= 0;
    if ((oldLoud || (oldHonky && std::strcmp(want, "honky-tonk") == 0) || (oldCp && std::strcmp(want, "electric-grand") == 0)) && !oldPiano) {
      const std::string olde = std::string(want) + "-row1205e";
      for (const GmKeys& t : kGmKeys)
        if (olde == t.name) { want = t.name; break; }
    }
    if (!pianoNone) {
      for (const GmKeys& t : kGmKeys)
        if (std::strcmp(t.name, want) == 0) { rc.row = &t; break; }
    }
    if (rc.row && (std::strstr(rc.row->name, "-row") || (rc.row->n > 0 && rc.row->key[0] < rc.foldLo))) rc.foldLo = 0, rc.foldHi = 127;  // (a row by the key asked: the old ones)
  }
  const GmKeys* const row = rc.row;
  const int foldLo = rc.foldLo, foldHi = rc.foldHi;
  static const bool kBagKeyRow = knob("PJ_BAGPIPE_KEYROW", 0) > 0;
  const bool bagFlat = row && std::strcmp(inst.family, "bagpipe") == 0 && !kBagKeyRow;
  if (key >= 0) logLevelDbg(inst, row, foldHi, bagFlat);  // (asked for no key, it finds no row, and would be told so for good)
  if (key < 0 || !row || row->n == 0) return 0;
  // The bagpipe's chanter at one level from low G to high A: the bag is squeezed to a single pressure, and on a
  // good chanter high A is as strong as the rest. Its row (a font's trend, 2 dB over at low G, 4 dB under at high
  // A) was applied to the whole voice, the drones with it: they dipped under every high note. Now its mean over
  // the chanter's compass for every key (PJ_BAGPIPE_KEYROW 0; 1: the row, as before 2026-12-13).
  // (kept by the row and the instrument: the mean is over this instrument's compass, and another instrument on the
  // same row keeps the row)
  thread_local const GmKeys* flatRow = nullptr;
  thread_local const Instrument* flatInst = nullptr;
  thread_local double flatDb = 0;
  if ((row != flatRow || &inst != flatInst) && std::strcmp(inst.family, "bagpipe") == 0) {
    static const bool kRow = knob("PJ_BAGPIPE_KEYROW", 0) > 0;
    if (!kRow) {
      double sum = 0;
      int n = 0;
      for (int i = 0; i < row->n; ++i)
        if (row->key[i] >= inst.lo + inst.transpose && row->key[i] <= inst.hi + inst.transpose) sum += row->db[i], ++n;
      flatRow = row;
      flatInst = &inst;
      flatDb = n ? sum / n : 0;
    }
  }
  if (row == flatRow && &inst == flatInst) return flatDb;
  if (foldLo > 0 || foldHi < 127) {
    long long k = key;
    if (k < foldLo) k += ((foldLo - k + 11) / 12) * 12;
    else if (k > foldHi) k -= ((k - foldHi + 11) / 12) * 12;
    key = int(std::clamp(k, static_cast<long long>(foldLo), static_cast<long long>(foldHi)));
  } else {
    key = std::clamp(key, 0, 127);
  }
  if (key <= row->key[0]) return row->db[0];
  for (int i = 1; i < row->n; ++i)
    if (key <= row->key[i])
      return row->db[i - 1] + (key - row->key[i - 1]) * (row->db[i] - row->db[i - 1]) / double(row->key[i] - row->key[i - 1]);
  return row->db[row->n - 1];
}

double velocityGainDb(const Instrument& inst, int velocity, int key) {
  const VelGain* t = velGainOf(inst);
  // (PJ_BAGPIPE_FLAT_VEL, 1: a bagpipe chanter runs at one steady bag pressure, so its velocity
  // gain is held at its nominal v100 level (matching -play's PJ_BAGPIPE_VEL=100) rather than
  // riding a 40 dB MIDI fader in -seq or when PJ_BAGPIPE_VEL=0. OrchestraReview Round 2 #1.)
  static const bool kBagFlat = knob("PJ_BAGPIPE_FLAT_VEL", 1) > 0;
  const int v = kBagFlat && std::strcmp(inst.family, "bagpipe") == 0 ? 100 : velocity;
  double vdb = t ? tableDb(*t, v, true) : 0;
  // (GM 39/40/81/82: keep ~10-12 dB of level span from v20 to v127; the rest moves into velCut.
  // Gated on PJ_SYNTH_VELBAL so PJ_SYNTH_VELBAL=0 restores the full pre-change baseline consistently.)
  static const bool kVelBal = knob("PJ_SYNTH_VELBAL", 1) > 0;
  if (kVelBal && (std::strncmp(inst.name, "synth-bass-1", 12) == 0 || std::strncmp(inst.name, "synth-bass-2", 12) == 0 ||
                  std::strcmp(inst.name, "lead-square") == 0 || std::strcmp(inst.name, "lead-saw") == 0))
    vdb *= 0.35;
  // (The gain is at most +6 dB, the velocity's and the key's together, so that a soft model's note is not brought up by more
  // than twice, its breath and the room's feed with it: a choice, not a measurement. A key row asks up to +10 dB, the trumpet's,
  // horn's, flute's and piccolo's at their lowest keys and the clarinet's at F4 and G4, and what is over 6 dB is not given as gain. Where the instrument
  // plays the key's level by its stroke instead, velocityRemap, there is no such cap: there what the hardest stroke
  // cannot reach is spread over the dynamics. The room is fed with this gain too, src/ensemble.cc.)
  return std::min(6.0, vdb + gmKeyDb(inst, key));
}

double seatVelocityGainDb(const Instrument& seat, const Instrument& section, int velocity, int key) {
  const FFForm* const ff = brassFF(seat);
  if (!ff || !velGainOf(section)) return velocityGainDb(section, velocity, key);
  char name[64];
  std::snprintf(name, sizeof name, "%s+seat", ff->inst);
  for (const VelGain& t : kVelGains)
    if (std::strcmp(t.name, name) == 0) return std::min(6.0, tableDb(t, velocity, true) + gmKeyDb(section, key));
  return velocityGainDb(section, velocity, key);
}

static double leadOf(const Instrument& inst);
double noteLead(const Instrument& inst) { return std::max(0.0, leadOf(inst)); }  // (a lead: never after its note, whatever a knob says)
static double leadOf(const Instrument& inst) {
  static const double kMaracas = knob("PJ_MARACA_LEAD", 0.12);
  static const double kHit = knob("PJ_HIT_LEAD", 0.12);  // (the orchestra hit's run-ups: src/orchhit.cc)
  if (std::strcmp(inst.name, "orchestra-hit") == 0) return kHit;
  // (PJ_PIZZ_FILE=1: the cello's keys sound 100 ms late, for its timed pizzicato, and come that much
  // early: src/bassinst.cc; by default none: fileBowsShortKeys)
  static const double kPizz = fileBowsShortKeys() ? 0.0 : knob("PJ_PIZZ_MS", 100) / 1000;
  if (std::strcmp(inst.name, "cello") == 0 || std::strcmp(inst.name, "viola") == 0 || std::strcmp(inst.name, "classical-viola") == 0 ||
      std::strcmp(inst.name, "violin") == 0 || std::strcmp(inst.name, "fiddle") == 0 || std::strcmp(inst.name, "kontra") == 0)
    return kPizz;
  // (the string ensembles' players are those: src/stringsect.cc)
  if (std::strcmp(inst.name, "strings") == 0 || std::strcmp(inst.name, "slow-strings") == 0 ||
      std::strcmp(inst.name, "tremolo-strings") == 0)
    return kPizz;
  // (pizzicato-strings: no wait, every key plucked at once: the keys come as early as the finger's pull takes before the
  // string leaves it, Bass::pluck's 12 ms rise and 3 ms hold and ~2 ms off the pad: src/bassinst.cc pizzKey.
  // PJ_PIZZ_OLD=1: none, as before, or the late keys' own under PJ_PIZZ_FILE=1)
  static const double kPizzPull = knob("PJ_PIZZ_OLD", 0) > 0 ? kPizz : knob("PJ_PIZZ_LEAD", 0.017);
  if (std::strcmp(inst.name, "pizzicato-strings") == 0) return kPizzPull;
  // (the slap basses: a pop's hook before its snap, and a look at the short notes: src/ebass.cc)
  // (the fretless: a look at whether the last key is held on over the next, a slide: src/fretless.cc)
  static const double kFretless = knob("PJ_FRETLESS_LEAD", 0.06);
  if (std::strcmp(inst.name, "fretless-bass") == 0) return kFretless;
  static const double kSlap = knob("PJ_SLAP_LEAD", 0.09);
  if (std::strcmp(inst.name, "slap-bass-1") == 0 || std::strcmp(inst.name, "slap-bass-2") == 0) return kSlap;
  // (the brass section's players start each by its instrument's speaking time ahead of the beat,
  // as section players do: the horns' long bores up to 168 ms, soft and high: src/brasssect.cc)
  static const double kBrass = knob("PJ_BRASS_LEAD", 0.17);
  if (std::strcmp(inst.name, "brass-section") == 0) return kBrass;
  // (the tambourine's motion before its stroke, the lift's small jingle: src/shaker.cc, research/tambourine.md 2.6)
  static const double kTamb = knob("PJ_TAMB_LEAD", 0.10);
  static const bool kTambPlan = knob("PJ_TAMB_PLAN", 1) > 0;
  if (std::strcmp(inst.name, "tambourine") == 0 && kTambPlan) return kTamb;
  // (the harp: a rolled chord is begun before the beat, its middle on it, not the bass with the top 90-150 ms late:
  // src/harpinst.cc play(); the rest of its notes wait that much. PJ_HARP_LEAD, s; 0: rolled from the beat, as before)
  static const double kHarp = knob("PJ_HARP_LEAD", 0.06);
  if (std::strcmp(inst.name, "harp") == 0) return std::max(0.0, kHarp);
  return std::strcmp(inst.name, "maracas") == 0 ? kMaracas : 0.0;
}

double padSpeakAhead(const Instrument& inst, int velocity) {
  // (measured 2026-12-04 as a file plays them: -play, the director off, dry, a C-E-G chord after silence: the time
  // to within 10 dB of its loudest 10 ms over 3.5 s, at velocities 50, 80 and 100; between them by velocity in a
  // straight line, beyond them the nearest's (until 2026-12-20 the lines ran on: the choir pad's 0.42 s at 100 to 0.12 at 127). Alone through -seq they speak otherwise (the slow strings 0.36 s for one key): the file's
  // is what is played. Under 0.1 s: not slow (the string section, the synth strings 2, the halo, new-age,
  // metallic and polysynth pads, the atmosphere). The choir's singers speak by their own onsets.)
  struct PadAheadRow { const char* name; float at[3]; };  // (at velocities 50, 80, 100)
  static constexpr PadAheadRow kRows[] = {{"slow-strings", {0.18f, 0.14f, 0.10f}}, {"synth-strings-1", {0.20f, 0.20f, 0.20f}},
                                          {"pad-warm", {0.12f, 0.18f, 0.21f}},     {"pad-bowed", {0.15f, 0.15f, 0.15f}},
                                          {"pad-sweep", {0.44f, 0.23f, 0.22f}},    {"choir-pad", {0.66f, 0.64f, 0.42f}},
                                          {"fx-soundtrack", {0.56f, 0.59f, 0.66f}}, {"fx-goblins", {0.91f, 0.78f, 0.73f}}};
  constexpr auto padRowsStand = []() {
    constexpr int N = int(sizeof(kRows) / sizeof(kRows[0]));
    for (int i = 0; i < N; ++i) {
      if (!kRows[i].name || !kRows[i].name[0]) return false;
      for (int j = i + 1; j < N; ++j)
        if (gmSameName(kRows[i].name, kRows[j].name)) return false;
      for (int k = 0; k < 3; ++k)
        if (!(kRows[i].at[k] > 0.0f && kRows[i].at[k] <= 2.0f)) return false;
    }
    return true;
  };
  static_assert(padRowsStand(), "padSpeakAhead: duplicate/empty name or time outside (0, 2] s");
  static const double kScale = knobFrom("PJ_PAD_AHEAD", 1.0, 0.0, false, "a pad anticipation scale");
  static const double kMax = knobFrom("PJ_PAD_AHEAD_MAX", 0.7, 0.0, false, "a pad anticipation cap (s)");
  if (kScale <= 0 || kMax <= 0) return 0;
  for (const PadAheadRow& r : kRows)
    if (std::strcmp(inst.name, r.name) == 0) {
      const double v = std::clamp(velocity, 50, 100);
      const double s = v < 80 ? r.at[0] + (r.at[1] - r.at[0]) * (v - 50) / 30 : r.at[1] + (r.at[2] - r.at[1]) * (v - 80) / 20;
      return std::clamp(kScale * s, 0.0, kMax);  // (the most after the scale: it bounds what is returned)
    }
  return 0;
}

namespace {
// Speaking times (ms) at three velocities, every third key from lo, n of them.
struct SpeakRow { const char* name; int lo, n; float ms[3][14]; };
template <int R>
constexpr bool speakRowsStand(const SpeakRow (&rows)[R], float most) {  // (a list shorter than n would read as 0 ms at the top; a slip of the point)
  for (int a = 0; a < R; ++a) {
    const SpeakRow& r = rows[a];
    if (!r.name || !r.name[0] || r.n < 2 || r.n > 14 || r.lo < 0 || r.lo + 3 * (r.n - 1) > 127) return false;
    for (int b = a + 1; b < R; ++b)
      if (gmSameName(r.name, rows[b].name)) return false;
    for (int j = 0; j < 3; ++j)
      for (int i = 0; i < 14; ++i) {
        const float v = r.ms[j][i];
        if (i < r.n ? !(v > 0.0f && v <= most) : !(v == 0.0f)) return false;
      }
  }
  return true;
}
template <int R>
double speakAheadLookup(const SpeakRow (&rows)[R], const char* match, int key, int velocity, int velLo, double velStep,
                        double scale) {
  for (const SpeakRow& r : rows) {
    if (std::strcmp(match, r.name) != 0) continue;
    const double x = std::clamp((key - r.lo) / 3.0, 0.0, r.n - 1.0);
    const double y = std::clamp((velocity - velLo) / velStep, 0.0, 2.0);
    const int i = std::min(int(x), r.n - 2), j = std::min(int(y), 1);
    const double fx = x - i, fy = y - j;
    auto at = [&](int jj) { return r.ms[jj][i] + fx * (r.ms[jj][i + 1] - r.ms[jj][i]); };
    return scale * (at(j) + fy * (at(j + 1) - at(j))) / 1000.0;
  }
  return 0.0;
}
double bassPullMs() {
  static const double k = knobFrom("PJ_BASS_PULL_MS", 15.0, 0.0, false, "a bass finger pull (ms)");
  return k;
}
}  // namespace

double brassSpeakAhead(const Instrument& inst, int key, int velocity) {
  // (measured 2026-12-03 on the players here, -inst, a key after silence: the key to its sound within
  // 10 dB of its level 0.6-0.95 s in, every third key at velocities 40, 80, 120, each a median of three
  // neighbouring keys: a player anticipates the instrument's way, not one note's. Soft mostly slower,
  // the horn's long bore slowest, the trumpet's lowest soft key 119 ms. PJ_BRASS_SOLO_AHEAD scales it (1; 0: none, as before).)
  static constexpr SpeakRow kRows[] = {
      {"trumpet", 52, 12, {{119, 54, 36, 36, 34, 39, 39, 39, 34, 33, 30, 30}, {20, 20, 29, 30, 30, 29, 29, 29, 29, 28, 28, 27},
                           {18, 19, 30, 31, 30, 26, 26, 26, 26, 25, 24, 24}}},
      {"muted-trumpet", 52, 11, {{43, 40, 38, 38, 66, 66, 65, 38, 38, 39, 39}, {40, 32, 31, 31, 29, 22, 22, 30, 30, 30, 30},
                                 {40, 24, 21, 24, 22, 22, 22, 22, 23, 25, 25}}},
      {"trombone", 36, 14, {{31, 31, 31, 63, 63, 53, 49, 49, 45, 45, 47, 63, 63, 50}, {31, 29, 28, 28, 31, 38, 42, 42, 42, 36, 36, 34, 32, 31},
                            {23, 23, 27, 27, 31, 31, 41, 40, 40, 33, 32, 30, 29, 29}}},
      {"horn", 41, 13, {{132, 128, 128, 91, 94, 94, 111, 113, 111, 110, 99, 110, 168}, {143, 137, 137, 87, 89, 88, 89, 109, 109, 85, 85, 85, 130},
                        {154, 147, 147, 95, 94, 93, 94, 109, 109, 75, 66, 75, 81}}},
      {"tuba", 28, 13, {{49, 43, 43, 44, 46, 69, 76, 95, 95, 62, 54, 52, 52}, {48, 43, 43, 42, 42, 42, 57, 57, 56, 47, 46, 47, 47},
                        {40, 40, 43, 41, 41, 41, 62, 62, 49, 46, 44, 45, 45}}}};
  static_assert(speakRowsStand(kRows, 200), "brassSpeakAhead: a row's times are not as many as its n, or one over 200 ms");
  static const double kScale = knob("PJ_BRASS_SOLO_AHEAD", 1);
  if (kScale <= 0) return 0;
  // (PJ_ORCH_ANSATZ=1, OrchestraReview Together #9: orchestral brass variants — rotary/C trumpet,
  // double/Wiener horn, German trombone, F tuba — inherit their family's -10 dB speaking-time table:
  // borrowed, not measured on them: the C trumpet's and the F tuba's bores are their own.)
  static const bool kOrchAnsatz = knob("PJ_ORCH_ANSATZ", 1) > 0;
  const char* match = inst.name;
  int keyShift = 0;
  double timeScale = 1.0;
  if (kOrchAnsatz && std::strcmp(inst.name, "muted-trumpet") != 0 &&
      (std::strcmp(inst.family, "trumpet") == 0 || std::strcmp(inst.family, "horn") == 0 ||
       std::strcmp(inst.family, "trombone") == 0 || std::strcmp(inst.family, "tuba") == 0)) {
    match = inst.family;
    if (std::strcmp(inst.name, match) != 0 && inst.scale > 0 && inst.scale != 1.0) {
      const int parentTranspose = std::strcmp(match, "trumpet") == 0 ? -2
                                  : std::strcmp(match, "horn") == 0 ? -7 : 0;
      keyShift = inst.transpose - parentTranspose;
      timeScale = inst.scale;
    }
  }
  return speakAheadLookup(kRows, match, key - keyShift, velocity, 40, 40.0, kScale * timeScale);
}

double bowSpeakAhead(const Instrument& inst, int key, int velocity) {
  // (measured 2026-12-09 by tools/bowahead.py: every key at velocities 50, 80, 110, every third key's the median of five
  // neighbours; the violin's C#5 at 80 (55 ms) and the cello's F#4 at 50 (100 ms) are lone slow notes, set to their
  // neighbours': a player anticipates the instrument's way, not one note's. In a quartet the cello's soft entries came
  // 30 .. 40 ms after the violins'.)
  static constexpr SpeakRow kRows[] = {
      {"violin", 55, 13, {{15, 15, 18, 17, 15, 18, 20, 15, 18, 17, 13, 25, 22}, {10, 12, 15, 13, 15, 15, 17, 15, 15, 15, 15, 27, 20},
                          {15, 15, 18, 17, 17, 18, 20, 17, 17, 12, 15, 22, 27}}},
      {"viola", 48, 13, {{22, 20, 15, 15, 15, 15, 15, 15, 20, 25, 22, 17, 15}, {22, 25, 15, 15, 15, 15, 15, 12, 12, 20, 20, 15, 15},
                         {20, 20, 18, 17, 17, 17, 17, 15, 15, 17, 17, 15, 15}}},
      {"cello", 36, 14, {{50, 50, 53, 47, 47, 48, 60, 50, 50, 62, 58, 55, 50, 45}, {30, 32, 35, 35, 37, 37, 42, 38, 32, 42, 45, 38, 35, 38},
                         {25, 25, 23, 20, 17, 20, 20, 17, 17, 20, 20, 17, 15, 14}}}};
  static_assert(speakRowsStand(kRows, 80), "bowSpeakAhead: a row's times are not as many as its n, or one over 80 ms");
  static const double kScale = knobFrom("PJ_BOW_AHEAD", 1.0, 0.0, false, "a bow anticipation scale");
  if (kScale <= 0) return 0;
  return speakAheadLookup(kRows, calibName(inst.name), key, velocity, 50, 30.0, kScale);
}

double notePull(const Instrument& inst) {
  static const double kPull = bassPullMs() * knobFrom("PJ_BASS_AHEAD", 1.0, 0.0, false, "a bass anticipation scale") / 1000;
  return std::strcmp(inst.name, "double-bass") == 0 ? kPull : 0.0;
}

double strokeHold(const Instrument& inst) {
  // (A piano's key is at its bed as the hammer strikes, and has to rise half its dip, some 5 mm, before the damper is down again:
  // 25 ms by the quickest finger. A plucked string is first drawn aside and let go: the double bass's pull is 15 ms, then the stopping
  // finger lifts. A plectrum, a jack's quill, a tine's hammer, a mallet: ~15-20 ms. The pizzicato section's players pluck up to ~40 ms
  // apart. PJ_STROKE_HOLD scales it (1; 0: none).)
  static const double kOn = knobFrom("PJ_STROKE_HOLD", 1.0, 0.0, false, "a stroke hold scale");
  struct Hold { const char* name; double ms; };
  static const Hold kHolds[] = {
      {"grand-piano", 25}, {"bright-piano", 25}, {"upright-piano", 25}, {"honky-tonk", 25}, {"electric-grand", 25},
      {"electric-piano-1", 20}, {"electric-piano-reed", 20}, {"electric-piano-2", 20}, {"harpsichord", 20}, {"harpsichord-8", 20}, {"harpsichord-full", 20}, {"clavi", 20}, {"clavi-late", 20}, {"clavi-early", 20}, {"celesta", 20}, {"glockenspiel", 20},
      {"vibraphone", 30}, {"vibraphone-25r", 30}, {"marimba", 20}, {"dulcimer", 20}, {"double-bass", 35}, {"pizzicato-strings", 60},
      {"nylon-guitar", 20}, {"steel-guitar", 20}, {"flamenco-guitar", 20}, {"slide-guitar", 20}, {"jazz-guitar", 25}, {"clean-guitar", 20}, {"muted-guitar", 20}, {"overdriven-guitar", 20},
      {"distortion-guitar", 20}, {"guitar-harmonics", 20}, {"electric-bass", 25}, {"pick-bass", 20}, {"fretless-bass", 25},
      {"slap-bass-1", 20}, {"slap-bass-2", 20}, {"sitar", 20}, {"banjo", 20}, {"shamisen", 20}, {"koto", 20}, {"kalimba", 15}, {"mbira", 15},
      {"timpani", 20}, {"steel-drums", 20}, {"taiko", 20}, {"melodic-tom", 20}, {"melodic-tom-circuit", 20}, {"synth-drum", 20}};
  for (const Hold& h : kHolds)
    if (std::strcmp(inst.name, h.name) == 0) return kOn * h.ms / 1000;
  return 0;
}

double noteAhead(const Instrument& inst, int key, int velocity) {
  // (the basses (the author, 2026-11-28: the double bass ahead, "much better"; 2026-11-29: each by
  // its own equation, with the velocity): measured as the piano's below (research/gm_compare/work/
  // pianoahead: perb.py, fitb.py; E1 .. G3, velocities 32-127; how late a note is heard and how late
  // in the bands it shares with a chord over it, their mean), ms:
  //     max(0, D + A r^-p 2^(-v / V)),  r = f / f(E1)
  // The double bass's D is its finger's pull, 15 ms on every key and at every velocity before the
  // string is let go (PJ_BASS_PULL_MS); the error 24.7 ms rms with none, 12.7 by the wave's length
  // as before, 3.1 with this. Bowed: the tone's growth alone, under 30 ms (PJ_BASS_BOW_MAX; soft
  // strokes swell for longer, but the bows beside it do not play ahead). The electric ones speak at
  // once, the same by the amplifier and the DI; the slap basses' snap lands before the beat's
  // loudness, hardly ahead. PJ_BASS_AHEAD scales all (1; 0: none).)
  struct BassAhead { const char* name; double D, A, p, V; };
  static const BassAhead kBasses[] = {
      {"double-bass", bassPullMs(), 27.5, 0.25, 54}, {"contrabass", 0, 92, 0.11, 39},
      {"electric-bass", -3.6, 14.2, 0, 40},  {"pick-bass", -3.2, 25.3, 0.17, 48},
      {"fretless-bass", -4.5, 16.7, 0, 77}};
  static const double kBass = knobFrom("PJ_BASS_AHEAD", 1.0, 0.0, false, "a bass anticipation scale"),
                      kBow = knobFrom("PJ_BASS_BOW_MAX", 30.0, 0.0, false, "a contrabass anticipation cap (ms)");
  for (const BassAhead& b : kBasses)
    if (std::strcmp(inst.name, b.name) == 0) {
      double ms = b.D + b.A * std::exp2(-b.p * (key - 28) / 12.0 - std::clamp(velocity, 32, 127) / b.V);
      if (std::strcmp(b.name, "contrabass") == 0) ms = std::min(ms, kBow);
      return kBass * std::max(0.0, ms) / 1000;
    }
  // (the bass drum (the author, 2026-12-01: 6 ms): its sound starts with the stroke but is heard 3-6 ms after it, its lows
  // 5-10, more the bigger the drum, the same at every velocity. PJ_KICK_AHEAD_MS; 0: as written.)
  static const double kKick = knobFrom("PJ_KICK_AHEAD_MS", 6.0, 0.0, false, "a bass drum anticipation (ms)") / 1000;
  if (std::strncmp(inst.name, "jazz-kick", 9) == 0 || std::strcmp(inst.name, "studio-kick") == 0 ||
      std::strcmp(inst.name, "concert-bass-drum") == 0)
    return kKick;
  // (the pianist's (the author, 2026-11-29): the bassist's rule by the key and, as a hard blow's
  // overtones ring and are heard sooner, shorter by the velocity: a half at 64, a quarter at 127:
  //     A sqrt((1 + c^2) / (r^2 + c^2)) 2^(-v / 64),  r = f / f(E1),
  // A = PJ_PIANO_AHEAD_MS (26), E1's at the softest, c = PJ_PIANO_AHEAD_LOW (0.6): up the keyboard
  // halved an octave, under E1 growing less (those notes are heard by their overtones, not their
  // fundamental; 0: by the wave). Against our grand's own sound through an ear's filter bank
  // (research/gm_compare/work/pianoahead): how late a note is heard (to a fixed loudness, for the
  // keys up to C6, velocities 32-127), and how late in the bands a low note shares with the chord
  // over it: their mean 7.4 ms rms with none, 1.3 with this (9.9 without the velocity): what the fit leaves on the grand's
  // own measurements, not a trial on others; the other three pianos take it unmeasured.
  // PJ_PIANO_AHEAD_VEL (64): the velocity that halves it (0: none).)
  // (floored at 0 via knobFrom; std::hypot avoids kLow*kLow overflow to Inf/Inf = NaN at huge finite values)
  static const double kPiano = knobFrom("PJ_PIANO_AHEAD_MS", 26.0, 0.0, false, "a piano anticipation (ms)") / 1000,
                      kLow = knobFrom("PJ_PIANO_AHEAD_LOW", 0.6, 0.0, false, "a piano low-key corner"),
                      kVel = knobFrom("PJ_PIANO_AHEAD_VEL", 64.0, 0.0, false, "a piano velocity halving");
  // (the electric grand by the same rule, unmeasured: PJ_CP_AHEAD x; 0: as written, as before)
  static const double kCp = knobFrom("PJ_CP_AHEAD", 1.0, 0.0, false, "an electric grand anticipation scale");
  for (const char* n : {"grand-piano", "bright-piano", "upright-piano", "honky-tonk", "electric-grand"})
    if (std::strcmp(inst.name, n) == 0) {
      const double own = std::strcmp(n, "electric-grand") == 0 ? kCp : 1.0;
      const double r = std::exp2((key - 28) / 12.0);
      const double den = std::hypot(r, kLow);
      const double ratio = den > 0 ? std::hypot(1.0, kLow) / den : 1.0;
      return own * kPiano * ratio * (kVel > 0 ? std::exp2(-std::clamp(velocity, 1, 127) / kVel) : 1.0);
    }
  return 0;
}

bool fileBowsShortKeys() {
  static const bool k = knob("PJ_PIZZ_FILE", 0) <= 0;
  return k;
}

bool liveBowsShortKeys() {
  static const bool k = knob("PJ_PIZZ_LIVE", 0) <= 0;
  return k;
}

bool bowsShortKeys() { return noteLeadsApplied() ? fileBowsShortKeys() : liveBowsShortKeys(); }

namespace {
std::atomic<bool> gNoteLeadsApplied{false};
}  // namespace

bool noteLeadsApplied() { return gNoteLeadsApplied.load(std::memory_order_acquire); }
void setNoteLeadsApplied(bool on) { gNoteLeadsApplied.store(on, std::memory_order_release); }

bool velocityAsGain(const Instrument& inst) {
  return !inst.oneVoice() || std::strcmp(inst.name, "fiddle") == 0 || std::strcmp(inst.name, "kontra") == 0 || std::strcmp(inst.name, "contrabass") == 0 ||
         std::strcmp(inst.name, "cello") == 0 || std::strcmp(inst.name, "viola") == 0 ||
         std::strcmp(inst.name, "classical-viola") == 0 || std::strcmp(inst.name, "violin") == 0 ||
         // (the slap basses: one line, its velocity the player's (thumb or pop, ghost, how hard);
         // the frets cap how loud a slap rings, so the GM curve's level is a gain: src/ebass.cc)
         std::strcmp(inst.name, "slap-bass-1") == 0 || std::strcmp(inst.name, "slap-bass-2") == 0 ||
         // (the fretless likewise, though it has no velocity row: its velocity plays the stroke alone and is given no gain,
         // only its key row is: through its amplifier a softer stroke hardly lowers it, and its keys
         // asked 5 dB less at the bottom moved 0.7)
         std::strcmp(inst.name, "fretless-bass") == 0 ||
         std::strcmp(inst.name, "brass-section") == 0;  // (its players' gains: src/brasssect.cc)
}

// The instrument's own loudness at velocity u is the GM curve's less the
// table's gain: the softest u whose loudness reaches the GM curve at v.
// (A key's level, gmKeyDb, is asked of the stroke too: the player evening the scale. Without
// the instrument's own curve, General MIDI's is taken for it.)
int velocityRemap(const Instrument& inst, int velocity, int key, double extraDb) {
  const VelGain* t = velGainOf(inst);
  velocity = std::clamp(velocity, 1, 127);  // (0 or less has no level in dB: the softest stroke, not the hardest)
  if (!std::isfinite(extraDb)) return std::isnan(extraDb) ? velocity : (extraDb > 0 ? 127 : 1);
  const double kdb = gmKeyDb(inst, key) + extraDb;
  if (!t && kdb == 0) return velocity;
  const double* const gd = gmDbTable();
  // (What the hardest stroke cannot reach is given up evenly over the dynamics, in dB, so every
  // velocity keeps its own stroke: asked straight, nylon guitar's C4 (+4.2 dB) struck 127 from
  // velocity 88 up, and the top third of a file's dynamics played one stroke.)
  const double top = gd[127] - (t ? tableDb(*t, 127) : 0), over = gd[127] + kdb - top, range = gd[127] - gd[1];
  double want = gd[velocity] + kdb;
  if (over > 0) want -= std::min(over, 0.9 * range) * (gd[velocity] - gd[1]) / range;
  for (int u = 1; u < 127; ++u)
    if (gd[u] - (t ? tableDb(*t, u) : 0) >= want) return u;
  return 127;
}

// (kept by the address: inst is one of the tables' own, which last as long as the program, never a copy)
const Instrument& plainLips(const Instrument& inst) {
  if (inst.plainLips) return inst;
  static std::mutex m;
  static std::map<const Instrument*, std::unique_ptr<Instrument>> copies;
  std::lock_guard<std::mutex> lock(m);
  std::unique_ptr<Instrument>& c = copies[&inst];
  if (!c) {
    c.reset(new Instrument(inst));
    c->plainLips = true;
  }
  return *c;
}

// The Boehm flutes' fingerings as checkDesignRanges has the designs': both the base kNotes table and what noteInfo gives.
static void checkFlutes() {
  const auto checkOne = [](const char* who, int w, const NoteInfo* n) {
    const int want = w == 59 ? 17 : 16;
    const int len = n && n->holes ? int(std::strlen(n->holes)) : 0;
    if (len == want && !n->holes[std::strspn(n->holes, "oxh123456789")] && n->harmonic >= 1 && n->harmonic <= 9) return;
    std::fprintf(stderr, "%s: written key %d: %s (%d letters) with the partial %d, is not %d of o, x, h, 1 .. 9 and a partial 1 .. 9 (src/instruments.cc)\n",
                 who, w, n && n->holes ? n->holes : "none", len, n ? n->harmonic : 0, want);
    std::abort();
  };
  for (int w = 59; w <= 96; ++w) checkOne("kNotes", w, noteInfo(w));
  for (const Instrument& in : kFlutes)
    for (int w = in.lo; w <= in.hi; ++w) checkOne(in.name, w, noteInfo(in, w + in.transpose));
}

const Instrument* findInstrument(const std::string& asked) {
  // (the checks run in this first call, and ask noteInfo for every key: nothing they reach may come back here)
  if (checkingDesigns()) {
    std::fprintf(stderr, "findInstrument(%s) asked from within its own tables' check (checkDesignRanges, noteInfo)\n", asked.c_str());
    std::abort();
  }
  static const bool checked = (checkingDesigns() = true, checkDesignRanges(), checkFlutes(), checkingDesigns() = false, true);
  (void)checked;
  // (the bare "alto" and "bass" are the flutes; by their whole names too)
  const std::string name = asked == "alto-flute" ? "alto" : asked == "bass-flute" ? "bass" : asked;
  for (const Instrument& i : kFlutes)
    if (name == i.name) return &i;
  for (int k = 0; k < kNumDesigned; ++k)
    if (name == kDesigned[k].name) {
      if (std::strcmp(kDesigned[k].name, "bassoon") == 0 || std::strcmp(kDesigned[k].name, "french-bassoon") == 0) {
        const double fs = bassoonFs();
        if (fs != kDesigned[k].fs) {
          static std::mutex m;
          static std::map<const Instrument*, std::unique_ptr<Instrument>> ov;
          std::lock_guard<std::mutex> lock(m);
          std::unique_ptr<Instrument>& c = ov[&kDesigned[k]];
          if (!c) {
            c.reset(new Instrument(kDesigned[k]));
            c->fs = fs;
          }
          return c.get();
        }
      }
      return &kDesigned[k];
    }
  for (int k = 0; k < kNumBrass; ++k)
    if (name == kBrass[k].name) {
      if (std::strcmp(kBrass[k].name, "tuba") == 0 || std::strcmp(kBrass[k].name, "f-tuba") == 0) {
        const double fs = tubaFs(kBrass[k].fs);
        if (fs != kBrass[k].fs) {
          static std::mutex m;
          static std::map<const Instrument*, std::unique_ptr<Instrument>> ov;
          std::lock_guard<std::mutex> lock(m);
          std::unique_ptr<Instrument>& c = ov[&kBrass[k]];
          if (!c) {
            c.reset(new Instrument(kBrass[k]));
            c->fs = fs;
          }
          return c.get();
        }
      }
      return &kBrass[k];
    }
  for (int k = 0; k < kNumLeads; ++k)
    if (name == kLeads[k].name) {
      // (PJ_SYNTHBASS_CLEANLOW=0: the clean synth basses' compass from key 28, as before 2026-12-04.)
      if (std::strncmp(kLeads[k].name, "synth-bass-", 11) == 0 && std::strstr(kLeads[k].name, "-clean") && knob("PJ_SYNTHBASS_CLEANLOW", 1) <= 0) {
        static std::mutex m;
        static std::map<const Instrument*, std::unique_ptr<Instrument>> old;
        std::lock_guard<std::mutex> lock(m);
        std::unique_ptr<Instrument>& c = old[&kLeads[k]];
        if (!c) {
          c.reset(new Instrument(kLeads[k]));
          c->lo = 28;
        }
        return c.get();
      }
      return &kLeads[k];
    }
  for (int k = 0; k < kNumPlucked; ++k)
    if (name == kPlucked[k].name) return &kPlucked[k];
  for (int k = 0; k < kNumModals; ++k)
    if (name == kModals[k].name) return &kModals[k];
  if (name == kOrchestraHit.name) return &kOrchestraHit;
  if (name == kStringEnsemble1.name) return &kStringEnsemble1;
  if (name == kStringEnsemble2.name) return &kStringEnsemble2;
  if (name == kStringTremolo.name) return &kStringTremolo;
  if (name == kStringPizzicato.name) return &kStringPizzicato;
  for (int k = 0; k < kNumChoirInstruments; ++k)
    if (name == kChoirInstruments[k].name) return &kChoirInstruments[k];
  if (name == kBrassSection.name) return &kBrassSection;
  return nullptr;
}

const Instrument& concertFlute() { return kFlutes[0]; }

std::string instrumentNames() {
  std::string s;
  for (const Instrument& i : kFlutes) s += (s.empty() ? "" : ", ") + std::string(i.name);
  for (int k = 0; k < kNumDesigned; ++k) s += ", " + std::string(kDesigned[k].name);
  for (int k = 0; k < kNumBrass; ++k) s += ", " + std::string(kBrass[k].name);
  for (int k = 0; k < kNumLeads; ++k) s += ", " + std::string(kLeads[k].name);
  for (int k = 0; k < kNumPlucked; ++k) s += ", " + std::string(kPlucked[k].name);
  for (int k = 0; k < kNumModals; ++k) s += ", " + std::string(kModals[k].name);
  s += ", " + std::string(kOrchestraHit.name);
  s += ", " + std::string(kStringEnsemble1.name) + ", " + std::string(kStringEnsemble2.name) + ", " + std::string(kStringTremolo.name) +
       ", " + std::string(kStringPizzicato.name);
  for (int k = 0; k < kNumChoirInstruments; ++k) s += ", " + std::string(kChoirInstruments[k].name);
  s += ", " + std::string(kBrassSection.name);
  return s;
}

const NoteInfo* noteInfo(int midi) {
  return midi >= 59 && midi <= 96 ? &kNotes[midi - 59] : nullptr;
}

// (a designed instrument's holes by its name: asked while checkDesignRanges runs inside findInstrument, so not through it)
static const Design* designOfNamed(const char* name) {
  for (int k = 0; k < kNumDesigned; ++k)
    if (std::strcmp(kDesigned[k].name, name) == 0) return kDesigned[k].design;
  return nullptr;
}

static const NoteInfo* playedNote(const Instrument& inst, int midi);

static bool isBoehmFlute(const Instrument& inst) {
  if (inst.design || inst.kind != Kind::kFlute) return false;
  for (const Instrument& f : kFlutes)
    if (std::strcmp(inst.name, f.name) == 0) return true;
  return false;
}

// The note as it is played: playedNote's, or a fingering on trial in its place.
const NoteInfo* noteInfo(const Instrument& inst, int midi) {
  const int w = midi - inst.transpose;
  const NoteInfo* const usual = playedNote(inst, midi);
  // (A trial: PJ_TRYFINGER="77=xxxhoooo" or "77=xxxhoooo:2" (its resonance) plays that sounding key
  // so, to look for a fingering without a build; said once for each instrument that takes it, or cannot.)
  static const struct Try { int midi = -1, harmonic = 0; std::string holes; } kTry = [] {
    Try t;
    if (const char* e = std::getenv("PJ_TRYFINGER"); e && *e) {
      const std::string s = e;
      const size_t eq = s.find('='), co = s.find(':'), none = std::string::npos;
      auto digits = [&](size_t at, size_t n, size_t most) {
        return n >= 1 && n <= most && at + n <= s.size() && s.find_first_not_of("0123456789", at) >= at + n;
      };
      // (read only once its form is known: key 1..3 digits, resonance 1..2 digits (1..9 woodwinds, 1..16 brass))
      const bool form = eq != none && (co == none || co > eq) && digits(0, eq, 3) && (co == none || digits(co + 1, s.size() - co - 1, 2));
      if (form) {
        t.midi = std::atoi(s.c_str());
        t.holes = s.substr(eq + 1, co == none ? none : co - eq - 1);
        t.harmonic = co == none ? 0 : std::atoi(s.c_str() + co + 1);
      }
      // (woodwind holes: o, x, h, 1..9; brass: slide 1..7 / A..G + valve o/x + optional pull +N/-N)
      if (!form || t.midi > 127 || t.holes.empty() || t.holes.find_first_not_of("oxh0123456789ABCDEFG+-") != none ||
          (co != none && (t.harmonic < 1 || t.harmonic > 16))) {
        std::fprintf(stderr, "PJ_TRYFINGER=%s not understood (the sounding key, MIDI=HOLES or MIDI=HOLES:HARMONIC, as 77=xxxhoooo:2): ignored\n", e);
        t = Try();
      }
    }
    return t;
  }();
  // (the table check at the start asks for the fingerings built in: the one tried is no row to check, nor is its warning spent there)
  if (kTry.midi < 0 || checkingDesigns()) return usual;
  // Check fingered-instrument and sounding-range guards before midi == kTry.midi so direct queries at kTry.midi cannot bypass them.
  const bool fingered = (inst.design && (inst.design->nHoles > 0 || inst.design->lip != nullptr)) || isBoehmFlute(inst);
  if (!fingered || kTry.midi < inst.lo + inst.transpose || kTry.midi > inst.hi + inst.transpose) {
    static std::mutex mu;
    static std::set<std::string> said;
    std::lock_guard<std::mutex> lock(mu);
    if (said.insert(inst.name).second) {
      if (fingered) std::fprintf(stderr, "PJ_TRYFINGER: key %d is outside %s's sounding keys %d .. %d: ignored\n", kTry.midi, inst.name, inst.lo + inst.transpose, inst.hi + inst.transpose);
      else std::fprintf(stderr, "PJ_TRYFINGER: %s has no fingerings: ignored\n", inst.name);
    }
    return usual;
  }
  // Validate fits eagerly against playedNote(inst, kTry.midi) even when querying another key (e.g. Boehm flutes).
  const NoteInfo* const targetUsual = midi == kTry.midi ? usual : playedNote(inst, kTry.midi);
  if (!targetUsual || !targetUsual->holes) return usual;
  // (woodwinds: exact hole count of o/x/h/1..9 and harmonic 1..9; brass: optional slide position 1..7 or A..G,
  // exact nValves of o/x, optional pull suffix +N/-N, and harmonic 1..16)
  bool fits = false;
  if (inst.lip() && inst.design && inst.design->lip) {
    const LipParams& lp = *inst.design->lip;
    const size_t first = lp.slide ? 1 : 0;
    const size_t baseLen = first + size_t(lp.nValves);
    const bool harmOk = kTry.harmonic == 0 || (kTry.harmonic >= 1 && kTry.harmonic <= 16);
    if (harmOk && kTry.holes.size() >= baseLen) {
      const bool slideOk = first == 0 || ((kTry.holes[0] >= '1' && kTry.holes[0] <= '7') || (kTry.holes[0] >= 'A' && kTry.holes[0] <= 'G'));
      bool valvesOk = true;
      for (size_t i = first; i < baseLen; ++i)
        if (kTry.holes[i] != 'o' && kTry.holes[i] != 'x') valvesOk = false;
      bool pullOk = kTry.holes.size() == baseLen;
      if (!pullOk && (kTry.holes[baseLen] == '+' || kTry.holes[baseLen] == '-') && baseLen + 1 < kTry.holes.size()) {
        pullOk = true;
        for (size_t i = baseLen + 1; i < kTry.holes.size(); ++i)
          if (kTry.holes[i] < '0' || kTry.holes[i] > '9') pullOk = false;
      }
      fits = slideOk && valvesOk && pullOk;
    }
  } else {
    const bool harmOk = kTry.harmonic == 0 || (kTry.harmonic >= 1 && kTry.harmonic <= 9);
    fits = harmOk && kTry.holes.size() == std::strlen(targetUsual->holes) &&
           kTry.holes.find_first_not_of("oxh123456789") == std::string::npos;
  }
  // (one for each key's own row, made once and kept: a note's fingering is held by its address)
  static std::mutex mu;
  static std::map<const NoteInfo*, NoteInfo> kept;
  static std::set<std::string> said;
  if (!fits) {
    std::lock_guard<std::mutex> lock(mu);
    if (said.insert(inst.name).second)
      std::fprintf(stderr, "PJ_TRYFINGER: %s is not a fingering of %s's (as %s): its usual one used\n", kTry.holes.c_str(), inst.name, targetUsual->holes);
    return usual;
  }
  if (midi != kTry.midi) return usual;
  std::lock_guard<std::mutex> lock(mu);
  const bool first = said.insert(inst.name).second;
  auto [it, made] = kept.emplace(usual, *usual);
  if (made) {
    it->second.holes = kTry.holes.c_str();
    if (kTry.harmonic > 0) it->second.harmonic = kTry.harmonic;
  }
  if (first)
    std::fprintf(stderr, "PJ_TRYFINGER: %s's sounding key %d (written %d) on %s, resonance %d (%s)\n", inst.name, midi, w, kTry.holes.c_str(), it->second.harmonic,
                 kTry.harmonic > 0 ? "as given" : "its usual fingering's");
  return &it->second;
}

static const NoteInfo* playedNote(const Instrument& inst, int midi) {
  const int w = midi - inst.transpose;
  if (w < inst.lo || w > inst.hi) return nullptr;
  // The piccolo's written E6 (its E7): the flute's fingering has two resonances 16 c under and 85 c over
  // the note on the piccolo's bore and wavered between them (held, +394 c; the family test's "88 silent/
  // wrong register"). With hole 9 closed and hole 11 open (xxxxxxoxxxoxoooo) one resonance at +28 c, the next 342 c away: calibrated -2 c, soft to loud
  // (found by -imp over every one and two holes changed, 2026-12-03). PJ_PICC_E6=0: the flute's.
  if (!inst.design && w == 88 && std::strcmp(inst.name, "piccolo") == 0) {
    static const bool kOwn = knob("PJ_PICC_E6", 1) > 0;
    static const NoteInfo kE6 = [] { NoteInfo n = kNotes[88 - 59]; n.holes = "xxxxxxoxxxoxoooo"; return n; }();
    if (kOwn) return &kE6;
  }
  // And its written A#6 (its A#7): the flute's fingering 10 dB under its neighbours and -16 c there; with
  // holes 7 and 9 closed (xooxxoxxxxxooxoo) level with them (-19 dB between -24 and -19), -2 c, soft from
  // 0.05. PJ_PICC_BB6=0: the flute's.
  if (!inst.design && w == 94 && std::strcmp(inst.name, "piccolo") == 0) {
    static const bool kOwn = knob("PJ_PICC_BB6", 1) > 0;
    static const NoteInfo kBb6 = [] { NoteInfo n = kNotes[94 - 59]; n.holes = "xooxxoxxxxxooxoo"; return n; }();
    if (kOwn) return &kBb6;
  }
  // The bassoon's Bb3 on the upper vent, as B3 to F4 are (oxxxxxxxxooxoxooxoxoo): on the lower one its
  // calibration stood on a knife's edge, the lips at the top of their range (x2.0) and -22..-27 c, and a
  // change of the noise's draws (2026-12-05) tipped it: dynamics 0.5 alone, -26 c plain, its practised
  // start an octave low at every velocity. On the upper vent: lips x1.78, +0 c, dynamics 0.25..0.50, no
  // wandering player breaks it, every velocity and every slur into it within 9 c with its practised start
  // (found among every key one away, 2026-12-05). Its A3 beside it the same way (lips x2.0, held -30 c from
  // v90 up and in every slur into it): both vents open (ooxxxxxxxxoxoxooxoxoo), lips x1.86, -6..+1 c at every
  // velocity and slur, dynamics 0.20..0.50 (were 0.35..0.60); the upper vent alone reached 1.0 but sat -22..-30 c
  // loud. PJ_BASSOON_BB3=0: both on the lower vent, as before.
  // (the French bassoon too, by the same design: its holes, not whose level rows it borrows. Chosen by trials on the bassoon)
  static const Design* const kBassoonDesign = designOfNamed("bassoon");
  if (inst.design && (w == 57 || w == 58) && inst.design == kBassoonDesign) {
    static const bool kUpper = knob("PJ_BASSOON_BB3", 1) > 0;
    static const NoteInfo kA3 = [&inst] { NoteInfo n = inst.design->notes[57 - inst.lo]; n.holes = "ooxxxxxxxxoxoxooxoxoo"; return n; }();
    static const NoteInfo kBb3 = [&inst] { NoteInfo n = inst.design->notes[58 - inst.lo]; n.holes = "oxxxxxxxxooxoxooxoxoo"; return n; }();
    if (kUpper) return w == 57 ? &kA3 : &kBb3;
  }
  // The Boehm flutes' D#5 (written) overblown from D#4's fingering, the C# hole closed: with it open as a vent
  // (the left index up, the chart's) the calibration found no soft side, softest dynamics 0.50 (0.45 the
  // piccolo's): below, one of the held trials fell 314 c and stayed, and every soft key was blown at
  // mezzo-forte and turned down. Unvented: softest 0.05 on the flute, flute-c, piccolo, alto and bass
  // flutes, -2..+1 c, no slur from a neighbour (+-1, 2, 7: tools/reedcheck.py) off by 20 c, its level
  // between D5's and E5's (2026-12-05). The vent's veil is lost, and a player's real D#5 has it: the model's
  // flutes have no nonlinear hole losses (src/tube.cc), what makes a vent work. PJ_FLUTE_DS5=0: the vented one.
  if (w == 75 && isBoehmFlute(inst)) {
    static const bool kOwn = knob("PJ_FLUTE_DS5", 1) > 0;
    static const NoteInfo kDs5 = [] { NoteInfo n = kNotes[75 - 59]; n.holes = "xxxxxxxxxxxxxooo"; return n; }();
    if (kOwn) return &kDs5;
  }
  // The duduk's Bb4: hole 2 shaded six tenths open (x6xoooooo) where the half hole left it a quarter open.
  // On the quarter the reed pulled the note ~120 c under its bore's peak (-10 c passive): the lips at
  // mezzo-forte had to bite x1.45 past what the calibration takes in (they stayed x1.89, the ear made up
  // the rest), so every start sat 100-125 c flat for 80-120 ms before the ear came in, and its dynamics
  // were mezzo-forte only (0.50..0.75). Shaded open as a duduk player shades it, the ear's trim x1.08:
  // lips x1.62, dynamics 0.35..1.00, from silence in tune by 30-40 ms at v30..v100, every slur into it
  // (tools/reedcheck.py) within 20 c (2026-12-05). PJ_DUDUK_BB4=0: the half hole, as before.
  if (inst.design && w == 70 && std::strcmp(inst.name, "duduk") == 0) {
    static const bool kOwn = knob("PJ_DUDUK_BB4", 1) > 0;
    static const NoteInfo kBb4 = [&inst] { NoteInfo n = inst.design->notes[70 - inst.lo]; n.holes = "x6xoooooo"; return n; }();
    if (kOwn) return &kBb4;
  }
  // Its F4 and G4 the same way (2026-12-05), each hole shaded where it was half-holed with a cross finger below.
  // F4 (xxxxhoxoo): the lips at mezzo-forte wanted the ear's trim x3.3 (left at x1.99, the breath x0.70, dynamics
  // 0.50 up), a soft start an octave off for 0.1-0.2 s and 7-10 dB under its neighbours; now hole 5 half open
  // (xxxx5oooo): lips x2.46, dynamics 0.40..1.00, its soft level with E4 and G4, a scale's soft and loud F4 going up
  // -7 c (were -1219, +57), going down +44, +70 (+621, +96). G4 (xxxhoxooo), tongued after A4 or B4, started
  // +109..+154 c for 0.1 s however long the rest (alone in tune): now hole 4 three tenths open (xxx3ooooo),
  // dynamics 0.35..0.50 as before (0.55), from silence in tune by 40 ms at any velocity, after A4 loud +35 c; soft
  // after A4 still +124 (a carried-over start, the player's, not this note's). Of the shadings xxx4ooooo reached
  // 1.00 but its loud side started 80 c flat from silence. PJ_DUDUK_F4, PJ_DUDUK_G4: the fingering (0: the
  // design's half hole, as before).
  if (inst.design && (w == 65 || w == 67) && std::strcmp(inst.name, "duduk") == 0) {
    if (checkingDesigns()) {
      static const NoteInfo kDefF4 = [&inst] { NoteInfo n = inst.design->notes[65 - inst.lo]; n.holes = "xxxx5oooo"; return n; }();
      static const NoteInfo kDefG4 = [&inst] { NoteInfo n = inst.design->notes[67 - inst.lo]; n.holes = "xxx3ooooo"; return n; }();
      return w == 65 ? &kDefF4 : &kDefG4;
    }
    // (an empty string is no fingering: taken as unset, as knob() takes it, lens review Tac489992)
    auto asked = [](const char* name, const char* ours) {  // (the words as knob() takes them: on, off, auto)
      const char* e = std::getenv(name);
      if (!e) return std::string(ours);
      while (*e && std::isspace(static_cast<unsigned char>(*e))) ++e;
      const char* end = e + std::strlen(e);
      while (end > e && std::isspace(static_cast<unsigned char>(end[-1]))) --end;
      std::string v(e, size_t(end - e));
      std::string low = v;
      for (char& ch : low) ch = char(std::tolower(static_cast<unsigned char>(ch)));
      if (low.empty() || low == "1" || low == "on" || low == "yes" || low == "true" || low == "auto") return std::string(ours);
      if (low == "0" || low == "0.0" || offWord(low.c_str())) return std::string("0");
      return v;
    };
    static const std::string kF4 = asked("PJ_DUDUK_F4", "xxxx5oooo"), kG4 = asked("PJ_DUDUK_G4", "xxx3ooooo");
    static const bool kF4ok = kF4.size() == 9 && kF4.find_first_not_of("oxh123456789") == std::string::npos,
                      kG4ok = kG4.size() == 9 && kG4.find_first_not_of("oxh123456789") == std::string::npos;
    static const NoteInfo kF4n = [&inst] { NoteInfo n = inst.design->notes[65 - inst.lo]; n.holes = kF4ok ? kF4.c_str() : "xxxx5oooo"; return n; }();
    static const NoteInfo kG4n = [&inst] { NoteInfo n = inst.design->notes[67 - inst.lo]; n.holes = kG4ok ? kG4.c_str() : "xxx3ooooo"; return n; }();
    const std::string& f = w == 65 ? kF4 : kG4;
    // (a fingering by the holes' alphabet, instrument.h; anything else, said once, is ours; "0" the design's half hole)
    static const bool said = [] {
      if (!kF4ok && kF4 != "0") std::fprintf(stderr, "PJ_DUDUK_F4=%s is not a fingering (nine of o, x, h, 1 .. 9; 0: the design's): ours, xxxx5oooo, used\n", kF4.c_str());
      if (!kG4ok && kG4 != "0") std::fprintf(stderr, "PJ_DUDUK_G4=%s is not a fingering (nine of o, x, h, 1 .. 9; 0: the design's): ours, xxx3ooooo, used\n", kG4.c_str());
      return true;
    }();
    (void)said;
    if (f != "0") return w == 65 ? &kF4n : &kG4n;
  }
  // On its own bore (PJ_PICC_CONE) its written D6 (its D7): the flute's vented fingering calibrates
  // there, but a slur up from its second octave (C6, D6) from dynamics 0.8 stays in the wrong
  // register; with the 2nd key open and the 12th closed (xooxxxxxxooxoooo) +1 c, soft from 0.05,
  // and every slur from C6, D6 and G6 soft to loud holds, within 3 c (the best of every one and two
  // keys changed, 2026-12-04).
  static const bool kPiccCone = knob("PJ_PICC_CONE", 1) > 0;
  if (!inst.design && w == 86 && kPiccCone && std::strcmp(inst.name, "piccolo") == 0) {
    static const NoteInfo kD6c = [] { NoteInfo n = kNotes[86 - 59]; n.holes = "xooxxxxxxooxoooo"; return n; }();
    return &kD6c;
  }
  // On its own bore (PJ_PICC_CONE, src/flute.cc) its written B6 (its B7) is neither: the old one
  // below holds in no register there; the flute's C7 with hole 4 closed and hole 11
  // open (xxxxooxoxxoooxoo) +1 c at x1.25 breath, soft from 0.05 (the best of every
  // one and two keys changed from it, 2026-12-04).
  if (!inst.design && w == 95 && std::strcmp(inst.name, "piccolo") == 0) {
    if (kPiccCone) {
      static const NoteInfo kB6c = [] { NoteInfo n = kNotes[95 - 59]; n.holes = "xxxxooxoxxoooxoo"; return n; }();
      return &kB6c;
    }
    static const NoteInfo kB6 = [] { NoteInfo n = kNotes[95 - 59]; n.holes = "xoxxooxxxooooxoo"; return n; }();
    return &kB6;
  }
  // The alto flute's written E6 the same way: the flute's fingering 14-20 c sharp at any cork, ordinary
  // breath out of reach; hole 9 closed (xxxxxxoxxxxxoooo) +2 c at x1.15, its lips as its neighbours'.
  // PJ_ALTO_E6=0: the flute's.
  if (!inst.design && w == 88 && std::strcmp(inst.name, "alto") == 0) {
    static const bool kOwn = knob("PJ_ALTO_E6", 1) > 0;
    static const NoteInfo kE6 = [] { NoteInfo n = kNotes[88 - 59]; n.holes = "xxxxxxoxxxxxoooo"; return n; }();
    if (kOwn) return &kE6;
  }
  // The tenor saxophone's written D#6 (its sounding C#5, the top): the generated palm-key fingering
  // (oxxxoxxoxoxoxoxooxoxoo) calibrated, but from the key its start fell into the low register by
  // the attack's phase (after 10 silences of 0.3 ms to 0.5 s, 3 of 10 at v64 and v90; in a phrase of
  // 17 notes around it 7 at v90 and v110) and stayed there, the next notes with it. With the A4 and
  // F4 holes closed under it (oxxxoxxoxoxxxoxxoxoxoo, a player's added fingers) 0 of 10 and 0 of
  // 10, the phrase 0 at every velocity, -1..+1 c, its level among its neighbours'. Found among every
  // fingering one or two keys away, by those starts and phrases (2026-12-04). PJ_TENOR_DS6=0: the old.
  static const bool kTenorTop = knob("PJ_TENOR_DS6", 1) > 0;
  if (kTenorTop && inst.design && w == 87 && std::strcmp(inst.name, "tenor-sax") == 0) {
    static const NoteInfo kDs6 = {"oxxxoxxoxoxxxoxxoxoxoo", 2};
    return &kDs6;
  }
  // The oboe's B5 and C6 (2026-12-04). B5 on the generated fingering (B4's with the upper vent,
  // oxxxoxoxooxoxoxoo) started in its low register for 0.2-0.35 s from every key, and soft (v50)
  // or after a quick repeat stayed there (a phrase of 15 notes around it: 8, 3, 4 of 15 broken at
  // v50, 90, 110). With the two little fingers' keys opened, Ab and Eb (oxxxoxooooxoooxoo), 0 at
  // v50, 64, 90 and 110 and with the gaps between the notes 0.07 and 0.13 beats as well, within
  // 4 c (a quick repeat +11 c), its level between A5's and A#5's (was 2-3 dB over). (The Bb key
  // opened and the low C hole closed, oxxxoooxooxoxoxxo, held at v90 but broke 5 of 15 at v50.)
  // C6 (oxxooxoxooxoxoxoo) sat
  // 8-10 dB under its neighbours and its quick repeats broke; with the B4 hole closed under the
  // open C5 hole and the Eb key opened (oxxoxxoxooxoooxoo, as an oboist steadies the top with the
  // pinky's Eb key) 0 of 15 broken at v90 and v110 (was 2-3), 5 dB louder, within 1 c. Found by
  // playing every fingering one or two keys away, then the best in phrases. PJ_OBOE_TOP=0: the old.
  static const bool kOboeTop = knob("PJ_OBOE_TOP", 1) > 0;
  // (the Wiener and the Baroque oboe too, by the same design: the oboe's holes. Chosen by trials on the oboe's reed, not
  // tried on theirs)
  static const Design* const kOboeDesign = designOfNamed("oboe");
  if (kOboeTop && inst.design && (w == 83 || w == 84) && inst.design == kOboeDesign) {
    static const NoteInfo kTop[2] = {{"oxxxoxooooxoooxoo", 2}, {"oxxoxxoxooxoooxoo", 2}};
    return &kTop[w - 83];
  }
  // The English horn's written C6 (its F5) had the oboe's old C6 fingering and the same weakness: from
  // silence at v30 and v50 it broke into its low register 10 of 10 times (v80 1 of 10); on the oboe's
  // new one 0 of 10 at v30, 50, 80, 110, its level the same (within 0.3 dB), a quick repeat -11..-4 c
  // where it was +17..+33. Its written B5 holds 10 of 10 on its own and keeps it. (PJ_OBOE_TOP too.)
  if (kOboeTop && inst.design && w == 84 && std::strcmp(inst.name, "english-horn") == 0) {
    static const NoteInfo kC6 = {"oxxoxxoxooxoooxoo", 2};
    return &kC6;
  }
  // And its written C#6 (its F#5; the top when this was chosen, with the figures below for F#4..F#5: D6, D#6 and E6 came
  // later, and the slurs to them are not among those 136): on C#5's fingering with the upper octave vent (oxoooxoxooxoxoxoo) the
  // first resonance, 426 Hz, stayed the stronger, and every start sat in the low register (~399 Hz, its third
  // partial loudest, -390 c) for 140-210 ms until the ear moved the lips, at every velocity; the calibration found
  // lips x0.84 (its neighbours x1.7-1.95) and dynamics 0.50 alone, so v1 and v127 sounded alike (-24 dB). The
  // long fingering with both octave vents and the first finger up, on its fourth resonance (ooxxoxxxxxxxxxxoo):
  // lips x1.76, breath x1.15 as C6's, dynamics 0.40..1.00, from silence in its register by 0-50 ms at v1..v127,
  // slurs into it from E4..F5 in by 0-70 ms (were 130-180), tools/reedcheck.py F#4..F#5 0 of 136 off (found by
  // -note and the attack over every vent and one hole changed, 2026-12-12). PJ_EHORN_CS6=0: the old one.
  if (inst.design && w == 85 && std::strcmp(inst.name, "english-horn") == 0) {
    static const bool kOwn = knob("PJ_EHORN_CS6", 1) > 0;
    static const NoteInfo kCs6 = {"ooxxoxxxxxxxxxxoo", 4};
    if (kOwn) return &kCs6;
  }
  return inst.design ? (inst.design->notes ? &inst.design->notes[w - inst.lo] : nullptr)
                     : (isBoehmFlute(inst) ? noteInfo(w) : nullptr);
}

const NoteInfo* noteInfo(const Instrument& inst, int midi, int k) {
  const NoteInfo* n = noteInfo(inst, midi);
  if (!n || k == 0) return n;
  if (k != 1 || !inst.design || !inst.design->alt) return nullptr;
  // (a key with a fingering of its own in noteInfo, PJ_TRYFINGER's or an instrument's mended one, plays that, not the
  // design's alternative)
  if (n != &inst.design->notes[midi - inst.transpose - inst.lo]) return n;
  const NoteInfo* a = &inst.design->alt[midi - inst.transpose - inst.lo];
  return a->holes ? a : nullptr;
}

double noteFrequency(int midi, double a4) { return a4 * std::exp2((midi - 69) / 12.0); }

}  // namespace pajupilli
