#include <algorithm>
#include <map>
#include <memory>
#include <mutex>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "gmkeys_data.h"
#include "gmlevels_data.h"
#include "levels_data.h"
#include "velgain_data.h"
#include "velgain_contact.h"
#include "lipcontact.h"
#include "instrument.h"
#include "knob.h"
#include "vmath.h"

namespace pajupilli {

bool silentBeforeKey(const Instrument& in) {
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
    {"xxoxxxxxxxxxxooo", 2},  // 75 D#5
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
extern const int kNumDesigned;
void checkDesignRanges();  // (src/designs.cc)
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

// The instruments at a common loudness: each one's trim (tools/levels.py),
// as a factor. PJ_NOLEVELS: none (the tool measures the untrimmed levels).
double drumTrimDb(const char* inst);  // (drumkit.cc: a drum at the SoundFonts' level, what its gain leaves over)
// Where the SoundFonts put the instrument's General MIDI program against their piano, over the
// common loudness (tools/gmcompare.py levels --emit): -play's channel fader (src/midifile.cc), so the
// room's sound follows it as the direct sound does. PJ_NOGMLEVELS: none.
// The fiddle on the violin's construction (Violin.md, Step 2): the violin's rows until its own are
// measured again (gmcompare.py levels and keys, velcurve.py, the slurs' practice; its level trim is
// its own, src/levels_data.h).
// The SoundFonts' Fiddle sits 0.2 dB under their Violin against their piano (research/gm_levels.md:
// +5.3 against +5.5 dB at velocity 96).
const char* calibName(const char* inst) {
  if (std::strcmp(inst, "fiddle") == 0 || std::strcmp(inst, "kontra") == 0) return "violin";
  if (std::strcmp(inst, "oehler-clarinet") == 0 || std::strcmp(inst, "classical-clarinet") == 0) return "clarinet";
  if (std::strcmp(inst, "wiener-oboe") == 0 || std::strcmp(inst, "baroque-oboe") == 0) return "oboe";
  if (std::strcmp(inst, "french-bassoon") == 0) return "bassoon";
  if (std::strcmp(inst, "rotary-trumpet") == 0) return "trumpet";
  if (std::strcmp(inst, "double-horn") == 0 || std::strcmp(inst, "wiener-horn") == 0) return "horn";
  if (std::strcmp(inst, "german-trombone") == 0) return "trombone";
  return inst;
}

double gmLevelDb(const char* inst) {
  // (PJ_NOGMLEVELS as the others since this run: 0, "off" or empty leaves the rows on; a raw getenv != nullptr
  // took any value, 0 too, for off, lens review Ted9e3ca4.)
  static const bool off = knob("PJ_NOGMLEVELS", 0) > 0;
  if (off) return 0;
  // (PJ_PIZZ_OLD=1: the bowed pizzicato section at its old level, -3.7 dB: the row's 10.6 is the plucked one's)
  static const bool pizzOld = knob("PJ_PIZZ_OLD", 0) > 0;
  const double own = std::strcmp(inst, "fiddle") == 0 || std::strcmp(inst, "kontra") == 0 ? -0.2 : pizzOld && std::strcmp(inst, "pizzicato-strings") == 0 ? -14.3 : 0;
  inst = calibName(inst);
  for (const GmLevel& t : kGmLevels)
    if (std::strcmp(t.name, inst) == 0) return t.db + own;
  return 0;
}
namespace {
double levelTrimByName(const char* name) {
  const double drum = drumTrimDb(name);
  for (const LevelTrim& t : kLevelTrims)
    if (std::strcmp(t.name, name) == 0) return fastPow(10.0, (t.db + drum) / 20);
  return fastPow(10.0, drum / 20);
}
}  // namespace
// (Asked for every voice every block: the last answers kept, by the instrument's address, each
// thread its own.)
double levelTrim(const Instrument& inst) {
  // (PJ_NOLEVELS as the others: 0, "off" or empty leaves the trims on, lens review Ted9e3ca4.)
  static const bool off = knob("PJ_NOLEVELS", 0) > 0;
  if (off) return 1;
  // (by the instrument's address, not its name's: a brass section's seat shares the name with its
  // own lips, Instrument::plainLips)
  struct Kept { const Instrument* inst = nullptr; double trim = 1; };
  thread_local Kept kept[64];
  Kept& k = kept[(reinterpret_cast<std::uintptr_t>(&inst) >> 3) & 63];
  if (k.inst != &inst) {
    double t = levelTrimByName(inst.name);
    if (lipContactOn(inst))  // (the lips' soft contact: its level against HEAD's, velgain_contact.h)
      for (const LevelContact& c : kLevelContact)
        if (std::strcmp(c.name, inst.name) == 0) t *= fastPow(10.0, c.db / 20);
    // (A brass ff form, lipcontact.h brassFF: its own velocity row puts 0 dB at velocity 90, where it plays
    // louder than HEAD's; the part's level kept HEAD's, tools/velcurve.py part_level, PJ_FF_DB: the
    // trumpet's at 24..127 +4.4..+5.7 dB over it, mean 5.0.)
    if (const FFForm* ff = brassFF(inst)) t *= fastPow(10.0, lipContactKnob(inst.name, "PJ_FF_DB", ff->db, false) / 20);
    k = {&inst, t};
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
  if (lipContactOn(inst))  // (the lips' soft contact on: its own rows, lipcontact.h)
    for (const VelGain& t : kVelGainsContact)
      if (t.name && std::strcmp(t.name, inst.name) == 0) return &t;
  if (brassFF(inst)) {  // (its ff form: its own row, the level per velocity measured with it)
    const std::string ff = std::string(inst.name) + "+ff";
    for (const VelGain& t : kVelGains)
      if (ff == t.name) return &t;
  }
  for (const VelGain& t : kVelGains)
    if (std::strcmp(t.name, calibName(inst.name)) == 0) return &t;
  return nullptr;
}
// (tableDb divides by the steps between the table's velocities: checked as the file is built, lens review T2159f7b9)
constexpr bool velocitiesRise() {
  for (int i = 0; i + 1 < kVelGainN; ++i)
    if (kVelGainVels[i] >= kVelGainVels[i + 1]) return false;
  return kVelGainVels[0] >= 1 && kVelGainVels[kVelGainN - 1] == 127;
}
static_assert(velocitiesRise(), "velgain_data.h: kVelGainVels must rise from 1 or more to 127");
double tableDb(const VelGain& t, double v) {
  v = std::clamp(v, double(kVelGainVels[0]), 127.0);
  int i = 0;
  while (i + 2 < kVelGainN && kVelGainVels[i + 1] < v) ++i;
  const double a = (v - kVelGainVels[i]) / double(kVelGainVels[i + 1] - kVelGainVels[i]);
  return t.db[i] + a * (t.db[i + 1] - t.db[i]);
}
double gmDb(double v) { return 33.3 * std::log10(v / 90); }
}  // namespace

int velocityByDb(int velocity, double db) {
  if (db == 0) return velocity;
  // (a velocity under 1 has no level to move: taken as 1, the softest stroke)
  return std::clamp(int(std::lround(90 * std::pow(10.0, (gmDb(std::max(velocity, 1)) + db) / 33.3))), 1, 127);
}

double gmKeyDb(const Instrument& inst, int key) {
  // (PJ_NOGMKEYS=1: no rows. A knob as the others since 2026-12-18: 0, "off" or empty leaves the rows on; until
  // then any value, 0 too, turned them off.)
  static const bool off = knob("PJ_NOGMKEYS", 0) > 0;
  if (off || key < 0) return 0;
  // (the rows are counted by hand, src/gmkeys_data.h: n within the lists, the keys ascending, nothing listed past n;
  // a slip there would level every key after it one off, or read 0 dB, without a word)
  // (A row found wrong is named and not used: its instrument plays every key at 0 dB, as one with no row. The
  // lists' lengths against n are checked as the file is built, src/gmkeys_data.h.)
  static const std::vector<const GmKeys*> kBadRows = [] {
    std::vector<const GmKeys*> bad;
    for (const GmKeys& t : kGmKeys) {
      bool ok = t.n >= 0 && t.n <= 88 && (t.n == 88 || t.key[t.n] == 0);
      for (int i = 0; ok && i + 1 < t.n; ++i) ok = t.key[i] < t.key[i + 1];
      if (!ok) {
        std::fprintf(stderr, "gmkeys_data.h: the row %s has its count or its keys' order wrong: not used\n", t.name);
        bad.push_back(&t);
      }
    }
    return bad;
  }();
  // (asked at every note: the instrument's row kept, by the name's address)
  thread_local const char* name = nullptr;
  thread_local const GmKeys* row = nullptr;
  // (The glockenspiel and the xylophone fold a key outside their compass by octaves into it, src/barsinst.cc
  // keyOf, after -play may have moved the part up whole: their rows are by the key that sounds, G5..C8 and
  // F4..C8, so a key reads the level of the bar it strikes. Until 2026-12-05 by the key asked, 48..96: 31 and 17
  // of the 49 keys were folded, and a part moved by another octave read another octave's level. PJ_BARS_ROWFOLD.)
  thread_local int foldLo = 0, foldHi = 127;
  if (name != inst.name) {
    name = inst.name;
    row = nullptr;
    foldLo = 0, foldHi = 127;
    static const bool fold = knob("PJ_BARS_ROWFOLD", 1) > 0;
    if (fold && std::strcmp(inst.name, "glockenspiel") == 0) foldLo = 79, foldHi = 108;
    if (fold && std::strcmp(inst.name, "xylophone") == 0) foldLo = 65, foldHi = 108;
    // (PJ_FRETLESS_KEYROW=0: the fretless's row as it was until 2026-12-04, src/gmkeys_data.h)
    const char* want = std::strcmp(inst.name, "fretless-bass") == 0 && knob("PJ_FRETLESS_KEYROW", 1) <= 0 ? "fretless-bass-row1203" : calibName(inst.name);
    // (PJ_TUNEDPERC_KEYROW=0: the struck instruments' rows as they were until 2026-12-05, NAME-row1204; the
    // new ones fitted by tools/keytrend.py against the models as they now play and the fonts' trend)
    static const bool oldPerc = knob("PJ_TUNEDPERC_KEYROW", 1) <= 0;
    std::string old;
    if (oldPerc) {
      old = std::string(want) + "-row1204";
      for (const GmKeys& t : kGmKeys)
        if (old == t.name) want = t.name;
    }
    // (PJ_SYNTH_KEYROW=0: the synth leads', pads' and effects' rows as they were until 2026-12-05, NAME-row1205s:
    // they copied the fonts' sample zones, steps of 3-7 dB between neighbours the models do not have; now the
    // fonts' cubic trend less the model's own keys, as tools/keytrend.py fits the struck instruments)
    static const bool oldSynth = knob("PJ_SYNTH_KEYROW", 1) <= 0;
    std::string olds;
    if (oldSynth) {
      olds = std::string(want) + "-row1205s";
      for (const GmKeys& t : kGmKeys)
        if (olds == t.name) want = t.name;
    }
    // (PJ_KEYROW_TREND=0: the rows as they were until 2026-12-05 for the strings, guitars, basses, ethnic
    // instruments, percussion and sound effects refitted that day, and for every other instrument that has a
    // NAME-row1205k row (the clarinet among them), NAME-row1205k: they copied the fonts' sample
    // zones; now the fonts' cubic trend less the model's own keys, tools/keytrend.py --suffix -row1205k)
    static const bool oldTrend = knob("PJ_KEYROW_TREND", 1) <= 0;
    std::string oldk;
    if (oldTrend) {
      oldk = std::string(want) + "-row1205k";
      for (const GmKeys& t : kGmKeys)
        if (oldk == t.name) want = t.name;
    }
    // (PJ_HARP_POWER=0: the harp's board heard through its two microphones alone, src/harp.cc, and its row as
    // fitted to that, harp-row1205h)
    // (PJ_CLARINET_KEYROW=0: the clarinet's row as it was until 2026-12-11, clarinet-row1211: fitted to an
    // older build, it asked the throat G#4 for +8.2 dB, and that note now speaks 8 dB over its neighbours)
    // (both asked of the instrument's plain name, not of `want`: PJ_KEYROW_TREND=0 has by now renamed it to
    // NAME-row1205k, and these two knobs' own rows could not be reached together with it)
    const char* const plain = calibName(inst.name);
    if (std::strcmp(plain, "clarinet") == 0 && knob("PJ_CLARINET_KEYROW", 1) <= 0)
      for (const GmKeys& t : kGmKeys)
        if (std::strcmp(t.name, "clarinet-row1211") == 0) want = t.name;
    if (std::strcmp(plain, "harp") == 0 && knob("PJ_HARP_POWER", 1) <= 0)
      for (const GmKeys& t : kGmKeys)
        if (std::strcmp(t.name, "harp-row1205h") == 0) want = t.name;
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
            if (oldp == t.name) want = t.name, pianoNone = false;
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
        if (olde == t.name) want = t.name;
    }
    for (const GmKeys& t : kGmKeys)
      if (!pianoNone && std::strcmp(t.name, want) == 0) row = &t;
    if (row && row->n > 0 && row->key[0] < foldLo) foldLo = 0, foldHi = 127;  // (a row by the key asked: the old ones)
  }
  if (!row || row->n == 0) return 0;
  if (!kBadRows.empty() && std::find(kBadRows.begin(), kBadRows.end(), row) != kBadRows.end()) return 0;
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
  while (key < foldLo) key += 12;
  while (key > foldHi) key -= 12;
  // (PJ_BASS_KEYSMOOTH=1, OrchestraReview Cello/Contrabass #3: smooth the stale +-6..8 dB
  // semitone dips on contrabass E1/A1/E2/E3/F#3 and spikes on G2/C3 with a 5-point triangular
  // trend, bringing step SD from 3.6 dB to 1.4 dB while keeping mean level unchanged; 0: raw row.)
  static const bool kBassSmooth = knob("PJ_BASS_KEYSMOOTH", 1) > 0;
  auto rowVal = [&](int idx) -> double {
    if (!kBassSmooth || std::strcmp(row->name, "contrabass") != 0) return row->db[idx];
    static constexpr double kW[5] = {1, 2, 3, 2, 1};
    double num = 0;
    for (int j = 0; j < 5; ++j) num += kW[j] * row->db[std::clamp(idx + j - 2, 0, row->n - 1)];
    return 0.15 * row->db[idx] + 0.85 * (num / 9.0);
  };
  if (key <= row->key[0]) return rowVal(0);  // (the first key and under it: the same smoothed value the keys over it start from)
  for (int i = 1; i < row->n; ++i)
    if (key <= row->key[i])
      return rowVal(i - 1) + (key - row->key[i - 1]) * (rowVal(i) - rowVal(i - 1)) / double(row->key[i] - row->key[i - 1]);
  return rowVal(row->n - 1);
}

double velocityGainDb(const Instrument& inst, int velocity, int key) {
  const VelGain* t = velGainOf(inst);
  // (PJ_BAGPIPE_FLAT_VEL, 1: a bagpipe chanter runs at one steady bag pressure, so its velocity
  // gain is held at its nominal v100 level (matching -play's PJ_BAGPIPE_VEL=100) rather than
  // riding a 40 dB MIDI fader in -seq or when PJ_BAGPIPE_VEL=0. OrchestraReview Round 2 #1.)
  static const bool kBagFlat = knob("PJ_BAGPIPE_FLAT_VEL", 1) > 0;
  const int v = kBagFlat && std::strcmp(inst.family, "bagpipe") == 0 ? 100 : velocity;
  double vdb = t ? tableDb(*t, v) : 0;
  // (GM 39/40/81/82: keep ~10-12 dB of level span from v20 to v127; the rest moves into velCut.)
  if (std::strncmp(inst.name, "synth-bass-1", 12) == 0 || std::strncmp(inst.name, "synth-bass-2", 12) == 0 ||
      std::strcmp(inst.name, "lead-square") == 0 || std::strcmp(inst.name, "lead-saw") == 0)
    vdb *= 0.35;
  // (The gain is at most +6 dB, the velocity's and the key's together: a key row asks up to +10 dB (the top keys of
  // the trumpet, horn, clarinet, flute and piccolo), and what is over 6 dB is not given as gain. Where the instrument
  // plays the key's level by its stroke instead, velocityRemap, there is no such cap: there what the hardest stroke
  // cannot reach is spread over the dynamics. The room is fed with this gain too, src/ensemble.cc.)
  return std::min(6.0, vdb + gmKeyDb(inst, key));
}

double noteLead(const Instrument& inst) {
  static const double kMaracas = knob("PJ_MARACA_LEAD", 0.12);
  static const double kHit = knob("PJ_HIT_LEAD", 0.12);  // (the orchestra hit's run-ups: src/orchhit.cc)
  if (std::strcmp(inst.name, "orchestra-hit") == 0) return kHit;
  // (PJ_PIZZ_FILE=1: the cello's keys sound 100 ms late, for its timed pizzicato, and come that much
  // early: src/bassinst.cc; by default none: fileBowsShortKeys)
  static const double kPizz = fileBowsShortKeys() ? 0.0 : knob("PJ_PIZZ_MS", 100) / 1000;
  if (std::strcmp(inst.name, "cello") == 0 || std::strcmp(inst.name, "viola") == 0 || std::strcmp(inst.name, "violin") == 0) return kPizz;
  // (the string ensembles' players are those: src/stringsect.cc)
  if (std::strcmp(inst.name, "strings") == 0 || std::strcmp(inst.name, "slow-strings") == 0 ||
      std::strcmp(inst.name, "tremolo-strings") == 0)
    return kPizz;
  // (pizzicato-strings: no wait, every key plucked at once: the keys come as early as the finger's pull takes before the
  // string leaves it, Bass::pluck's 12 ms rise and 3 ms hold and ~2 ms off the pad: src/bassinst.cc pizzKey.
  // PJ_PIZZ_OLD=1: none, as before)
  static const double kPizzPull = knob("PJ_PIZZ_OLD", 0) > 0 ? 0.0 : knob("PJ_PIZZ_LEAD", 0.017);
  if (std::strcmp(inst.name, "pizzicato-strings") == 0) return kPizzPull;
  // (the slap basses: a pop's hook before its snap, and a look at the short notes: src/ebass.cc)
  // (the fretless: a look at whether the last key is held on over the next, a slide: src/fretless.cc)
  static const double kFretless = knob("PJ_FRETLESS_LEAD", 0.06);
  if (std::strcmp(inst.name, "fretless-bass") == 0) return kFretless;
  static const double kSlap = knob("PJ_SLAP_LEAD", 0.09);
  if (std::strcmp(inst.name, "slap-bass-1") == 0 || std::strcmp(inst.name, "slap-bass-2") == 0) return kSlap;
  // (the brass section's players start each by its instrument's speaking time ahead of the beat,
  // as section players do: the horns' long bores up to 85 ms: src/brasssect.cc)
  static const double kBrass = knob("PJ_BRASS_LEAD", 0.09);
  if (std::strcmp(inst.name, "brass-section") == 0) return kBrass;
  // (the tambourine's motion before its stroke, the lift's small jingle: src/shaker.cc, research/tambourine.md 2.6)
  static const double kTamb = knob("PJ_TAMB_LEAD", 0.10);
  if (std::strcmp(inst.name, "tambourine") == 0 && knob("PJ_TAMB_PLAN", 1) > 0) return kTamb;
  // (the harp: a rolled chord is begun before the beat, its middle on it, not the bass with the top 90-150 ms late:
  // src/harpinst.cc play(); the rest of its notes wait that much. PJ_HARP_LEAD, s; 0: rolled from the beat, as before)
  static const double kHarp = knob("PJ_HARP_LEAD", 0.06);
  if (std::strcmp(inst.name, "harp") == 0) return std::max(0.0, kHarp);
  return std::strcmp(inst.name, "maracas") == 0 ? kMaracas : 0.0;
}

double padSpeakAhead(const Instrument& inst, int velocity) {
  // (measured 2026-12-04 as a file plays them: -play, the director off, dry, a C-E-G chord after silence: the time
  // to within 10 dB of its loudest 10 ms over 3.5 s, at velocities 50, 80 and 100; between and beyond them by velocity
  // in a straight line. Alone through -seq they speak otherwise (the slow strings 0.36 s for one key): the file's
  // is what is played. Under 0.1 s: not slow (the string section, the synth strings 2, the halo, new-age,
  // metallic and polysynth pads, the atmosphere). The choir's singers speak by their own onsets.)
  struct Row { const char* name; float at[3]; };  // (at velocities 50, 80, 100)
  static const Row kRows[] = {{"slow-strings", {0.18f, 0.14f, 0.10f}}, {"synth-strings-1", {0.20f, 0.20f, 0.20f}},
                              {"pad-warm", {0.12f, 0.18f, 0.21f}},     {"pad-bowed", {0.15f, 0.15f, 0.15f}},
                              {"pad-sweep", {0.44f, 0.23f, 0.22f}},    {"choir-pad", {0.66f, 0.64f, 0.42f}},
                              {"fx-soundtrack", {0.56f, 0.59f, 0.66f}}, {"fx-goblins", {0.91f, 0.78f, 0.73f}}};
  static const double kScale = knob("PJ_PAD_AHEAD", 1.0), kMax = knob("PJ_PAD_AHEAD_MAX", 0.7);
  if (kScale <= 0 || kMax <= 0) return 0;
  for (const Row& r : kRows)
    if (std::strcmp(inst.name, r.name) == 0) {
      const double v = std::clamp(velocity, 1, 127);
      const double s = v < 80 ? r.at[0] + (r.at[1] - r.at[0]) * (v - 50) / 30 : r.at[1] + (r.at[2] - r.at[1]) * (v - 80) / 20;
      return std::clamp(kScale * s, 0.0, kMax);  // (the most after the scale: it bounds what is returned)
    }
  return 0;
}

double brassSpeakAhead(const Instrument& inst, int key, int velocity) {
  // (measured 2026-12-03 on the players here, -inst, a key after silence: the key to its sound within
  // 10 dB of its level 0.6-0.95 s in, every third key at velocities 40, 80, 120, each a median of three
  // neighbouring keys: a player anticipates the instrument's way, not one note's. The horn's long bore
  // and its practised starts 85-150 ms; the trumpet ~30, the trombone 30-45, the tuba 40-60; soft
  // slower. PJ_BRASS_SOLO_AHEAD scales it (1; 0: none, as before).)
  struct Row { const char* name; int lo, n; float ms[3][14]; };
  static const Row kRows[] = {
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
  static const double kScale = knob("PJ_BRASS_SOLO_AHEAD", 1);
  if (kScale <= 0) return 0;
  // (PJ_ORCH_ANSATZ=1, OrchestraReview Together #9: orchestral brass variants — rotary/C trumpet,
  // double/Wiener horn, German trombone, F tuba — inherit their family's -10 dB speaking-time table.)
  static const bool kOrchAnsatz = knob("PJ_ORCH_ANSATZ", 1) > 0;
  const char* match = inst.name;
  if (kOrchAnsatz && std::strcmp(inst.name, "muted-trumpet") != 0 &&
      (std::strcmp(inst.family, "trumpet") == 0 || std::strcmp(inst.family, "horn") == 0 ||
       std::strcmp(inst.family, "trombone") == 0 || std::strcmp(inst.family, "tuba") == 0))
    match = inst.family;
  for (const Row& r : kRows) {
    if (std::strcmp(match, r.name) != 0) continue;
    const double x = std::clamp((key - r.lo) / 3.0, 0.0, r.n - 1.0), y = std::clamp((velocity - 40) / 40.0, 0.0, 2.0);
    const int i = std::min(int(x), r.n - 2), j = std::min(int(y), 1);
    const double fx = x - i, fy = y - j;
    auto at = [&](int jj) { return r.ms[jj][i] + fx * (r.ms[jj][i + 1] - r.ms[jj][i]); };
    return kScale * (at(j) + fy * (at(j + 1) - at(j))) / 1000;
  }
  return 0;
}

double bowSpeakAhead(const Instrument& inst, int key, int velocity) {
  // (measured 2026-12-09 by tools/bowahead.py: every key at velocities 50, 80, 110, every third key's the median of five
  // neighbours; the violin's C#5 at 80 (55 ms) and the cello's F#4 at 50 (100 ms) are lone slow notes, set to their
  // neighbours': a player anticipates the instrument's way, not one note's. In a quartet the cello's soft entries came
  // 30 .. 40 ms after the violins'.)
  struct Row { const char* name; int lo, n; float ms[3][14]; };
  static const Row kRows[] = {
      {"violin", 55, 13, {{15, 15, 18, 17, 15, 18, 20, 15, 18, 17, 13, 25, 22}, {10, 12, 15, 13, 15, 15, 17, 15, 15, 15, 15, 27, 20},
                          {15, 15, 18, 17, 17, 18, 20, 17, 17, 12, 15, 22, 27}}},
      {"viola", 48, 13, {{22, 20, 15, 15, 15, 15, 15, 15, 20, 25, 22, 17, 15}, {22, 25, 15, 15, 15, 15, 15, 12, 12, 20, 20, 15, 15},
                         {20, 20, 18, 17, 17, 17, 17, 15, 15, 17, 17, 15, 15}}},
      {"cello", 36, 14, {{50, 50, 53, 47, 47, 48, 60, 50, 50, 62, 58, 55, 50, 45}, {30, 32, 35, 35, 37, 37, 42, 38, 32, 42, 45, 38, 35, 38},
                         {25, 25, 23, 20, 17, 20, 20, 17, 17, 20, 20, 17, 15, 14}}}};
  static const double kScale = knob("PJ_BOW_AHEAD", 1);
  if (kScale <= 0) return 0;
  const char* name = std::strcmp(inst.name, "fiddle") == 0 || std::strcmp(inst.name, "kontra") == 0 ? "violin" : inst.name;
  for (const Row& r : kRows) {
    if (std::strcmp(name, r.name) != 0) continue;
    const double x = std::clamp((key - r.lo) / 3.0, 0.0, r.n - 1.0), y = std::clamp((velocity - 50) / 30.0, 0.0, 2.0);
    const int i = std::min(int(x), r.n - 2), j = std::min(int(y), 1);
    const double fx = x - i, fy = y - j;
    auto at = [&](int jj) { return r.ms[jj][i] + fx * (r.ms[jj][i + 1] - r.ms[jj][i]); };
    return kScale * (at(j) + fy * (at(j + 1) - at(j))) / 1000;
  }
  return 0;
}

double notePull(const Instrument& inst) {
  static const double kPull = std::max(0.0, knob("PJ_BASS_PULL_MS", 15)) * std::max(0.0, knob("PJ_BASS_AHEAD", 1)) / 1000;  // (s, never negative)
  return std::strcmp(inst.name, "double-bass") == 0 ? kPull : 0.0;
}

double strokeHold(const Instrument& inst) {
  // (A piano's key is at its bed as the hammer strikes, and has to rise half its dip, some 5 mm, before the damper is down again:
  // 25 ms by the quickest finger. A plucked string is first drawn aside and let go: the double bass's pull is 15 ms, then the stopping
  // finger lifts. A plectrum, a jack's quill, a tine's hammer, a mallet: ~15-20 ms. The pizzicato section's players pluck up to ~40 ms
  // apart. PJ_STROKE_HOLD scales it (1; 0: none).)
  static const double kOn = std::max(0.0, knob("PJ_STROKE_HOLD", 1));  // (never negative: a hold is a time)
  struct Hold { const char* name; double ms; };
  static const Hold kHolds[] = {
      {"grand-piano", 25}, {"bright-piano", 25}, {"upright-piano", 25}, {"honky-tonk", 25}, {"electric-grand", 25},
      {"electric-piano-1", 20}, {"electric-piano-reed", 20}, {"electric-piano-2", 20}, {"harpsichord", 20}, {"harpsichord-8", 20}, {"harpsichord-full", 20}, {"clavi", 20}, {"clavi-late", 20}, {"clavi-early", 20}, {"celesta", 20}, {"glockenspiel", 20},
      {"vibraphone", 30}, {"marimba", 20}, {"dulcimer", 20}, {"double-bass", 35}, {"pizzicato-strings", 60},
      {"nylon-guitar", 20}, {"steel-guitar", 20}, {"jazz-guitar", 25}, {"clean-guitar", 20}, {"muted-guitar", 20}, {"overdriven-guitar", 20},
      {"distortion-guitar", 20}, {"guitar-harmonics", 20}, {"electric-bass", 25}, {"pick-bass", 20}, {"fretless-bass", 25},
      {"slap-bass-1", 20}, {"slap-bass-2", 20}, {"sitar", 20}, {"banjo", 20}, {"shamisen", 20}, {"koto", 20}, {"kalimba", 15},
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
      {"double-bass", knob("PJ_BASS_PULL_MS", 15), 27.5, 0.25, 54}, {"contrabass", 0, 92, 0.11, 39},
      {"electric-bass", -3.6, 14.2, 0, 40},  {"pick-bass", -3.2, 25.3, 0.17, 48},
      {"fretless-bass", -4.5, 16.7, 0, 77},  {"slap-bass-1", -5.6, 7.6, 0.66, 116},
      {"slap-bass-2", -4.6, 5.3, 0.39, 200}};
  static const double kBass = std::max(0.0, knob("PJ_BASS_AHEAD", 1)), kBow = knob("PJ_BASS_BOW_MAX", 30);
  for (const BassAhead& b : kBasses)
    if (std::strcmp(inst.name, b.name) == 0) {
      double ms = b.D + b.A * std::exp2(-b.p * (key - 28) / 12.0 - std::clamp(velocity, 1, 127) / b.V);
      if (std::strcmp(b.name, "contrabass") == 0) ms = std::min(ms, kBow);
      return kBass * std::max(0.0, ms) / 1000;
    }
  // (the bass drum (the author, 2026-12-01: 6 ms): its sound starts with the stroke but is heard 3-6 ms after it, its lows
  // 5-10, more the bigger the drum, the same at every velocity. PJ_KICK_AHEAD_MS; 0: as written.)
  static const double kKick = knob("PJ_KICK_AHEAD_MS", 6) / 1000;
  if (std::strncmp(inst.name, "jazz-kick", 9) == 0 || std::strcmp(inst.name, "studio-kick") == 0 ||
      std::strcmp(inst.name, "concert-bass-drum") == 0)
    return std::max(0.0, kKick);
  // (the pianist's (the author, 2026-11-29): the bassist's rule by the key and, as a hard blow's
  // overtones ring and are heard sooner, shorter by the velocity: a half at 64, a quarter at 127:
  //     A sqrt((1 + c^2) / (r^2 + c^2)) 2^(-v / 64),  r = f / f(E1),
  // A = PJ_PIANO_AHEAD_MS (26), E1's at the softest, c = PJ_PIANO_AHEAD_LOW (0.6): up the keyboard
  // halved an octave, under E1 growing less (those notes are heard by their overtones, not their
  // fundamental; 0: by the wave). Against our grand's own sound through an ear's filter bank
  // (research/gm_compare/work/pianoahead): how late a note is heard (to a fixed loudness, for the
  // keys up to C6, velocities 32-127), and how late in the bands a low note shares with the chord
  // over it: their mean 7.4 ms rms with none, 1.3 with this (9.9 without the velocity).
  // PJ_PIANO_AHEAD_VEL (64): the velocity that halves it (0: none).)
  // (floored at 0, as the bass's and the kick's leads are: a negative PJ_PIANO_AHEAD_MS would play the
  // pianos late instead of being refused, lens review T02a63fa2)
  static const double kPiano = std::max(0.0, knob("PJ_PIANO_AHEAD_MS", 26)) / 1000,
                      kLow = knob("PJ_PIANO_AHEAD_LOW", 0.6), kVel = knob("PJ_PIANO_AHEAD_VEL", 64);
  for (const char* n : {"grand-piano", "bright-piano", "upright-piano", "honky-tonk"})
    if (std::strcmp(inst.name, n) == 0) {
      const double r = std::exp2((key - 28) / 12.0);
      return kPiano * std::sqrt((1 + kLow * kLow) / (r * r + kLow * kLow)) *
             (kVel > 0 ? std::exp2(-std::clamp(velocity, 1, 127) / kVel) : 1.0);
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

bool& noteLeadsApplied() {
  static bool applied = false;
  return applied;
}

bool velocityAsGain(const Instrument& inst) {
  return !inst.oneVoice() || std::strcmp(inst.name, "fiddle") == 0 || std::strcmp(inst.name, "kontra") == 0 || std::strcmp(inst.name, "contrabass") == 0 ||
         std::strcmp(inst.name, "cello") == 0 || std::strcmp(inst.name, "viola") == 0 ||
         std::strcmp(inst.name, "violin") == 0 ||
         // (the slap basses: one line, its velocity the player's (thumb or pop, ghost, how hard);
         // the frets cap how loud a slap rings, so the GM curve's level is a gain: src/ebass.cc)
         std::strcmp(inst.name, "slap-bass-1") == 0 || std::strcmp(inst.name, "slap-bass-2") == 0 ||
         // (the fretless likewise: through its amplifier a softer stroke hardly lowers it, and its keys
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
  const double kdb = gmKeyDb(inst, key) + extraDb;
  if (!t && kdb == 0) return velocity;
  velocity = std::clamp(velocity, 1, 127);  // (0 or less has no level in dB: the softest stroke, not the hardest)
  // (What the hardest stroke cannot reach is given up evenly over the dynamics, in dB, so every
  // velocity keeps its own stroke: asked straight, nylon guitar's C4 (+4.2 dB) struck 127 from
  // velocity 88 up, and the top third of a file's dynamics played one stroke.)
  const double top = gmDb(127) - (t ? tableDb(*t, 127) : 0), over = gmDb(127) + kdb - top, range = gmDb(127) - gmDb(1);
  double want = gmDb(velocity) + kdb;
  if (over > 0) want -= std::min(over, 0.9 * range) * (gmDb(velocity) - gmDb(1)) / range;
  for (int u = 1; u < 127; ++u)
    if (gmDb(u) - (t ? tableDb(*t, u) : 0) >= want) return u;
  return 127;
}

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

const Instrument* findInstrument(const std::string& name) {
  static const bool checked = (checkDesignRanges(), true);
  (void)checked;
  for (const Instrument& i : kFlutes)
    if (name == i.name) return &i;
  for (int k = 0; k < kNumDesigned; ++k)
    if (name == kDesigned[k].name) return &kDesigned[k];
  for (int k = 0; k < kNumBrass; ++k)
    if (name == kBrass[k].name) return &kBrass[k];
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

const NoteInfo* noteInfo(const Instrument& inst, int midi) {
  const int w = midi - inst.transpose;
  if (w < inst.lo || w > inst.hi) return nullptr;
  // (A trial: PJ_TRYFINGER="77=xxxhoooo" or "77=xxxhoooo:2" (its resonance) plays that key so, to
  // look for a fingering without a build.)
  static const struct Try { int midi = -1, harmonic = 0; std::string holes; } kTry = [] {
    Try t;
    if (const char* e = std::getenv("PJ_TRYFINGER")) {
      const std::string s = e;
      const size_t eq = s.find('='), co = s.find(':');
      if (eq != std::string::npos && (co == std::string::npos || co > eq)) {
        t.midi = std::atoi(s.c_str());
        t.holes = s.substr(eq + 1, co == std::string::npos ? std::string::npos : co - eq - 1);
        t.harmonic = co == std::string::npos ? 0 : std::atoi(s.c_str() + co + 1);
      }
      // (the holes by their alphabet, instrument.h: o open, x closed, h half-holed, 1 .. 9 tenths; the key a MIDI key)
      const bool holesOk = t.holes.find_first_not_of("oxh123456789") == std::string::npos;
      // (the resonance one digit, the key three at most: atoi on a longer run overflows; lens review Tc71f79b2)
      const bool tooLong = eq > 3 || (co != std::string::npos && s.size() - co - 1 > 1);
      // (the key and the resonance digits alone: atoi reads "abc" and "7x" as 0 and 7 without a word)
      const bool digits = eq != std::string::npos && eq > 0 && s.find_first_not_of("0123456789") == eq &&
                          (co == std::string::npos || (co + 1 < s.size() && s.find_first_not_of("0123456789", co + 1) == std::string::npos));
      if (!digits || eq == std::string::npos || eq == 0 || (co != std::string::npos && co < eq) || t.holes.empty() || !holesOk || t.midi < 0 || t.midi > 127 || t.harmonic < 0 || t.harmonic > 9 || tooLong) {
        std::fprintf(stderr, "PJ_TRYFINGER=%s not understood (MIDI=HOLES or MIDI=HOLES:HARMONIC, as 77=xxxhoooo:2, the harmonic 1 .. 9; the holes of o, x, h and 1 .. 9): ignored\n", e);
        t = Try();
      }
    }
    return t;
  }();
  if (midi == kTry.midi && (inst.design || (inst.kind == Kind::kFlute && noteInfo(w)))) {  // (the Boehm flutes too)
    static thread_local NoteInfo n;
    n = inst.design ? inst.design->notes[w - inst.lo] : *noteInfo(w);
    n.holes = kTry.holes.c_str();
    if (kTry.harmonic > 0) n.harmonic = kTry.harmonic;
    return &n;
  }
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
  // On its own bore (PJ_PICC_CONE) its written D6 (its D7): the flute's vented fingering calibrates
  // there, but a slur up from its second octave (C6, D6) from dynamics 0.8 stays in the wrong
  // register; with the 2nd key open and the 12th closed (xooxxxxxxooxoooo) +1 c, soft from 0.05,
  // and every slur from C6, D6 and G6 soft to loud holds, within 3 c (the best of every one and two
  // keys changed, 2026-12-04).
  // The bassoon's Bb3 on the upper vent, as B3 to F4 are (oxxxxxxxxooxoxooxoxoo): on the lower one its
  // calibration stood on a knife's edge, the lips at the top of their range (x2.0) and -22..-27 c, and a
  // change of the noise's draws (2026-12-05) tipped it: dynamics 0.5 alone, -26 c plain, its practised
  // start an octave low at every velocity. On the upper vent: lips x1.78, +0 c, dynamics 0.25..0.50, no
  // wandering player breaks it, every velocity and every slur into it within 9 c with its practised start
  // (found among every key one away, 2026-12-05). Its A3 beside it the same way (lips x2.0, held -30 c from
  // v90 up and in every slur into it): both vents open (ooxxxxxxxxoxoxooxoxoo), lips x1.86, -6..+1 c at every
  // velocity and slur, dynamics 0.20..0.50 (were 0.35..0.60); the upper vent alone reached 1.0 but sat -22..-30 c
  // loud. PJ_BASSOON_BB3=0: both on the lower vent, as before.
  // (the French bassoon too: the same design and the bassoon's calibration, calibName, which was practised on these)
  if (inst.design && (w == 57 || w == 58) && std::strcmp(calibName(inst.name), "bassoon") == 0) {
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
  if (!inst.design && w == 75 && inst.kind == Kind::kFlute) {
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
    // (an empty string is no fingering: taken as unset, as knob() takes it, lens review Tac489992)
    static const std::string kF4 = [] { const char* e = std::getenv("PJ_DUDUK_F4"); return std::string(e && *e ? e : "xxxx5oooo"); }();
    static const std::string kG4 = [] { const char* e = std::getenv("PJ_DUDUK_G4"); return std::string(e && *e ? e : "xxx3ooooo"); }();
    static const NoteInfo kF4n = [&inst] { NoteInfo n = inst.design->notes[65 - inst.lo]; n.holes = kF4.c_str(); return n; }();
    static const NoteInfo kG4n = [&inst] { NoteInfo n = inst.design->notes[67 - inst.lo]; n.holes = kG4.c_str(); return n; }();
    const std::string& f = w == 65 ? kF4 : kG4;
    // (a fingering by the holes' alphabet, instrument.h; anything else, said once, is the design's half hole, as "0")
    static const bool kF4ok = kF4.find_first_not_of("oxh123456789") == std::string::npos, kG4ok = kG4.find_first_not_of("oxh123456789") == std::string::npos;
    static const bool said = [] {
      if (!kF4ok && kF4 != "0") std::fprintf(stderr, "PJ_DUDUK_F4=%s is not a fingering (o, x, h, 1 .. 9; 0: the design's): the design's used\n", kF4.c_str());
      if (!kG4ok && kG4 != "0") std::fprintf(stderr, "PJ_DUDUK_G4=%s is not a fingering (o, x, h, 1 .. 9; 0: the design's): the design's used\n", kG4.c_str());
      return true;
    }();
    (void)said;
    if (f != "0" && (w == 65 ? kF4ok : kG4ok)) return w == 65 ? &kF4n : &kG4n;
  }
  if (!inst.design && w == 86 && std::strcmp(inst.name, "piccolo") == 0 && knob("PJ_PICC_CONE", 1) > 0) {
    static const NoteInfo kD6c = [] { NoteInfo n = kNotes[86 - 59]; n.holes = "xooxxxxxxooxoooo"; return n; }();
    return &kD6c;
  }
  // On its own bore (PJ_PICC_CONE, src/flute.cc) its written B6 (its B7) is neither: the old one
  // below holds in no register there; with the left thumb's key down, the 11th down and the 13th up
  // from the flute's C7 (xxxxooxoxxoooxoo) +1 c at x1.25 breath, soft from 0.05 (the best of every
  // one and two keys changed from it, 2026-12-04).
  if (!inst.design && w == 95 && std::strcmp(inst.name, "piccolo") == 0 && knob("PJ_PICC_CONE", 1) > 0) {
    static const NoteInfo kB6c = [] { NoteInfo n = kNotes[95 - 59]; n.holes = "xxxxooxoxxoooxoo"; return n; }();
    return &kB6c;
  }
  // And its written B6 (its B7): the flute's new B6 (2026-12-03, the 11th key down) does not sound
  // in its register on the piccolo's bore; the old one (xoxxooxxxooooxoo) calibrated 0 c there.
  if (!inst.design && w == 95 && std::strcmp(inst.name, "piccolo") == 0) {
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
  static const bool kOboeTop = knob("PJ_OBOE_TOP", 1) > 0;
  // (the Wiener and the Baroque oboe too: the same design and the oboe's calibration, calibName)
  if (kOboeTop && inst.design && (w == 83 || w == 84) && std::strcmp(calibName(inst.name), "oboe") == 0) {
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
  // And its written C#6, the top (its F#5): on C#5's fingering with the upper octave vent (oxoooxoxooxoxoxoo) the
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
  return inst.design ? &inst.design->notes[w - inst.lo] : noteInfo(w);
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
