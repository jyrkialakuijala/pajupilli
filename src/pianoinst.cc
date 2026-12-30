#include "pianoinst.h"
#include "pianotrim_data.h"
#include "brighttrim_data.h"
#include "uprighttrim_data.h"
#include "pianomidtrim_data.h"
#include "uprightmidtrim_data.h"
#include "pianostriketrim_data.h"
#include "pianostrike.h"
#include "pianostriketable.h"
#include "organ.h"
#include "songclock.h"

#include "heard.h"

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "knob.h"
#include "detune.h"
#include "brightgrand.h"
#include "upright.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

namespace {
constexpr double kPi = math::kPi, kSqrt2 = math::kSqrt2;
constexpr int kLowest = 21;  // A0
}

static bool honkyTonk(const Instrument& inst) { return std::strcmp(inst.name, "honky-tonk") == 0; }
static bool upright(const Instrument& inst) { return std::strcmp(inst.name, "upright-piano") == 0 || honkyTonk(inst); }

static bool dulcimer(const Instrument& inst) { return std::strcmp(inst.name, "dulcimer") == 0; }

// The bright piano (General MIDI 2): a semi-concert grand (src/brightgrand.cc).
static bool brightPiano(const Instrument& inst) { return std::strcmp(inst.name, "bright-piano") == 0; }

bool grandPiano(const Instrument& inst) {
  return std::strcmp(inst.name, "grand-piano") == 0 || brightPiano(inst) || upright(inst) || dulcimer(inst);
}

// The honky-tonk (General MIDI 4; research/piano_variants.md section 3.3-3.4): the upright, every
// string of a key its own ~1 Hz off (the outer ones of three either side, the middle one a
// little; both of a bichord; x 0.6-1.4 each, capped at 20 c; PJ_HONKY_HZ; the cents recipe
// PJ_HONKY_CENTS instead), some strings ~3 Hz flat (15 %, x 0.7-1.3, capped at 25 c: a neglected
// piano's; PJ_HONKY_FLAT, _FLATHZ, _FLATMAX), its hammers worn (the strings' grooves harden the felt: K x 8,
// with PJ_HONKY_VELBRIGHT=1 keeping felt exponent kHard=0 and a thin surface nap kNap=0.18 so soft strokes stay
// warmer, each key's hardness varied by PJ_HONKY_WEAR = 0.3): every blow bright with overtones.
static PianoDesign honkyTonkDesign(PianoDesign d) {
  d.name = "honky-tonk";
  d.honkyCents = knob("PJ_HONKY_CENTS", 0.0) * detuneAll();  // (the cents recipe: off)
  d.honkyHz = knob("PJ_HONKY_HZ", 1.0) * detuneAll();        // (each string of a key its own ~1 Hz off)
  d.flatShare = knob("PJ_HONKY_FLAT", 0.15);
  d.flatMax = knob("PJ_HONKY_FLATMAX", 25.0) * detuneAll();
  d.flatHz = knob("PJ_HONKY_FLATHZ", 3.0) * detuneAll();     // (those strings ~3 Hz flat)
  d.tackHard = knob("PJ_HONKY_TACK", 5.0);    // (one or two strings of a key met first by metal: N per m/s)
  d.tackTime = knobFrom("PJ_HONKY_TACKTIME", 3e-4, 0, true, "a positive tack contact time (s)");
  d.tackGap = knob("PJ_HONKY_TACKGAP", 0.3e-3);  // (the face uneven by up to 0.3 mm)
  d.seed = 1923;
  Rng rng(streamSeed(Stream::kPianoDesign));
  rng.alike();
  auto normal = [&rng] {
    const double a = std::max(rng.unit(), 1e-12);
    return std::sqrt(-2 * std::log(a)) * std::cos(2 * kPi * rng.unit());
  };
  const double kWorn = knobFrom("PJ_HONKY_WORN", 8.0, 0, true, "a positive felt stiffness scale");
  // (a bar-room upright's bright, metallic voice: the hammers hard and narrow, the strings' highs
  // ringing longer; PJ_HONKY_VELBRIGHT=1, OrchestraReview Keyboards #6: keep a thin compressed
  // surface nap and non-flattening felt exponent so soft strokes stay warmer and brightness rises to ff)
  const bool kHonkyVb = knob("PJ_HONKY_VELBRIGHT", 1) > 0;
  const double kHard = knob("PJ_HONKY_HARD", kHonkyVb ? 0.0 : -0.3);
  const double kNarrow = knobFrom("PJ_HONKY_NARROW", 1.0, 0, true, "a positive hammer width scale");
  const double kRing = knobFrom("PJ_HONKY_RING", 1.0, 0, false, "a non-negative damping scale");
  const double kNap = knobFrom("PJ_HONKY_NAP", kHonkyVb ? 0.18 : 0.0, 0, false, "a non-negative nap scale");
  const double kWear = knobFrom("PJ_HONKY_WEAR", 0.3, 0, false, "a non-negative wear spread");
  d.hammerWidth *= kNarrow;
  // (no hiss over the top: the strings' modes kept to ~9 kHz, the hard hammers exciting nothing
  // above; PJ_HONKY_TOP; 0/off leaves upright ceiling untouched, < 0 warns and uses 9000)
  double kTop = knob("PJ_HONKY_TOP", 9000);
  if (kTop < 0) {
    static bool saidTop = false;
    if (!saidTop) {
      saidTop = true;
      std::fprintf(stderr, "PJ_HONKY_TOP=%g: negative mode ceiling: the default 9000 used\n", kTop);
    }
    kTop = 9000;
  }
  if (kTop > 0) {
    d.top = std::min(d.top, kTop);
    d.topTreble = std::min(d.topTreble, kTop);
    for (int k = 0; k < d.keys; ++k) d.key[k].top = d.key[k].top > 0 ? std::min(d.key[k].top, kTop) : kTop;
  }
  bool warnedP = false;
  for (int k = 0; k < d.keys; ++k) {
    PianoKey& s = d.key[k];
    if (s.K <= 0) continue;
    const double wear = kWear > 0 ? std::exp(kWear * normal()) : 1.0;
    s.K *= kWorn * wear;
    if (s.p + kHard <= 1.05) {
      if (!warnedP) {
        warnedP = true;
        std::fprintf(stderr, "PJ_HONKY_HARD=%g: felt exponent would drop below 1.05 (unstable): clamped\n", kHard);
      }
      s.p = 1.05;
    } else {
      s.p += kHard;
    }
    s.b2 *= kRing;
    s.b3 *= kRing;
    s.nap *= kNap;  // (the felt's loose outer layer pressed flat by years of playing)
  }
  return d;
}

namespace {
std::string gPianoTuning = "grand-piano-stretch";
// Cents against equal temperament, A0 to C8. Precision Strobe's published stretch table for a concert grand,
// as copied on 2026-11-23 (`-tuning grand-piano-stretch-1123`): two of its blocks restart lower, A3 2.5 -> 0
// (the twelve values of A2..G#3 again) and C5 3.5 -> 0.8, so the semitones G#3-A3 and B4-C5 were 97.5 and
// 97.3 cents and C5 stood 2.2 cents under A4.
const double kConcertStretch1123[88] = {
    -17, -16.8, -16.7, -13.1, -12.5, -9.4, -9.2, -8.4, -6, -4, -3.6, -3.4, -3.2, -3, -2.8, -2.4, -2.2, -2.1, -1.9, -1.7, -1.2, -1, -0.8, -0.5,
    0, 0.1, 0.2, 0.4, 0.6, 0.8, 1, 1.2, 1.5, 1.8, 2.1, 2.5, 0, 0.1, 0.2, 0.4, 0.6, 0.8, 1, 1.2, 1.5, 1.8, 2.1, 2.5,
    3, 3.2, 3.5, 0.8, 1.1, 1.4, 1.7, 2, 2.3, 2.7, 3, 3.4, 3.8, 4.2, 4.6, 4.9, 5.7, 6.2, 6.9, 7.5, 8.1, 8.7, 9.4, 10,
    11.2, 12, 13, 14.5, 15.7, 16.8, 18, 19.6, 22, 24.5, 26.2, 28.5, 31, 33.8, 36.8, 40.1};
// The same made continuous (2026-12-03): each block that restarted lower carries on from the note before it
// by 0.3 cents (the table's own step there), its shape kept; against A4 the bottom 2.8 cents lower (-22.8)
// and the top 3 higher (+40.1), every semitone 100.1 to 103.6 cents.
const double kConcertStretch[88] = {
    -17, -16.8, -16.7, -13.1, -12.5, -9.4, -9.2, -8.4, -6, -4, -3.6, -3.4, -3.2, -3, -2.8, -2.4, -2.2, -2.1, -1.9, -1.7, -1.2, -1, -0.8, -0.5,
    0, 0.1, 0.2, 0.4, 0.6, 0.8, 1, 1.2, 1.5, 1.8, 2.1, 2.5, 2.8, 2.9, 3.0, 3.2, 3.4, 3.6, 3.8, 4.0, 4.3, 4.6, 4.9, 5.3,
    5.8, 6.0, 6.3, 6.6, 6.9, 7.2, 7.5, 7.8, 8.1, 8.5, 8.8, 9.2, 9.6, 10.0, 10.4, 10.7, 11.5, 12.0, 12.7, 13.3, 13.9, 14.5, 15.2, 15.8,
    17.0, 17.8, 18.8, 20.3, 21.5, 22.6, 23.8, 25.4, 27.8, 30.3, 32.0, 34.3, 36.8, 39.6, 42.6, 45.9};
// A piano-modelling forum study (viewtopic.php?id=12942): its physics-constrained curve and its 4:2.
const double kVariable[88] = {
    -22, -22, -21, -21, -20, -20, -19, -18, -18, -17, -16, -16, -15, -14, -14, -13, -12, -12, -11, -10, -10, -9, -8, -8, -7, -6, -6, -5, -5, -4,
    -4, -3, -3, -3, -2, -2, -2, -1, -1, -1, 0, 0, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1, 1, 1, 2, 2, 2, 3, 3, 4, 4, 5, 5, 6, 7, 8, 9, 10, 11, 12, 14, 15,
    17, 19, 21, 23, 25, 28, 31, 34, 36, 38, 40, 42, 43, 44, 45, 46};
const double kRailsback42[88] = {
    -18, -18, -17, -17, -17, -16, -16, -15, -15, -14, -14, -13, -13, -12, -12, -11, -11, -10, -10, -9, -9, -8, -8, -7, -7, -6, -6, -5, -5, -4,
    -4, -4, -3, -3, -3, -2, -2, -2, -2, -1, -1, -1, -1, -1, -2, -1, -1, 0, 0, 0, 1, 1, 2, 2, 3, 4, 4, 5, 6, 7, 8, 9, 10, 11, 13, 14, 16, 17, 19,
    21, 23, 25, 27, 29, 32, 34, 37, 39, 42, 45, 48, 51, 54, 57, 60, 63, 66, 70};

// The tunings that are tables, and those that are worked out (tuneTheGrand).
const struct { const char* name; const double* cents; } kTunings[] = {
    {"grand-piano-stretch", kConcertStretch}, {"grand-piano-stretch-1123", kConcertStretch1123}, {"stretch-variable", kVariable}, {"railsback-4-2", kRailsback42},
    {"octaves-by-register", nullptr}, {"partials", nullptr}, {"tet12", nullptr},
    {"meantone", nullptr}, {"kirnberger3", nullptr}, {"neidhardt", nullptr}, {"lehman", nullptr}};
const double* stretchTable() {
  for (const auto& t : kTunings)
    if (gPianoTuning == t.name) return t.cents;
  return nullptr;
}

void tuneTheGrand(PianoDesign* d) {
  const double* table = stretchTable();
  if (table || gPianoTuning == "tet12") {
    const double a4 = table ? table[48] : 0;  // (A4 stays 440 Hz: the orchestra's)
    for (int key = 1; key <= 88; ++key)
      d->key[key - 1].f1 = 440 * std::exp2((key - 49 + ((table ? table[key - 1] : 0) - a4) / 100) / 12);
  } else if (gPianoTuning == "octaves-by-register") {
    tuneByPartials(d, 43, 54, true);
  } else if (gPianoTuning != "partials") {
    OrganTemperament t;
    if (!tunedToMaqam() && organTuningByName(gPianoTuning, t))
      for (int key = 1; key <= 88; ++key) d->key[key - 1].f1 *= std::exp2((temperamentCentsOf(t, key + 20) - concertPitchCents()) / 1200);  // (the concert pitch is piano.cc's to add)
  }
}
}  // namespace

static double gHammerPos = -1;
void setPianoHammerPos(double share) { gHammerPos = share; }
static double gPieceStrike = 0;
void setPianoPieceStrike(double n) { gPieceStrike = n; }
double pianoPieceStrike() { return gPieceStrike; }
// (the grand's common strike place: -hammer_pos, or PJ_PIANO_STRIKE)
// (the strike log: a ring the note-ons write a slot of (fetch_add on the head, the slot's ticket stored last) and the
// printer reads in order; when it falls a ring behind, lines are dropped rather than the audio thread waiting)
namespace {
struct StrikeLine { int midi, vel; float played, x, want, share; char src, why; };
constexpr unsigned kStrikeLogN = 512;
StrikeLine gStrikeLine[kStrikeLogN];
std::atomic<unsigned> gStrikeTicket[kStrikeLogN];
std::atomic<unsigned> gStrikeHead{0}, gStrikeTail{0};
std::atomic<bool> gStrikeLive{false};
void printStrikeLine(const StrikeLine& l) {
  static const char* kName[12] = {"C", "C#", "D", "Eb", "E", "F", "F#", "G", "Ab", "A", "Bb", "B"};
  const char* why = l.why == 'c' ? "chosen, moved (the least rough, richness weighed)" : l.why == 'b' ? "kept: still the best"
                    : l.why == 'y' ? "kept: a better place within the hysteresis" : l.why == 'd' ? "kept: dissonant setting"
                    : l.why == 'h' ? "kept: harmony unchanged" : l.why == 'z' ? "kept: nothing sounding with it"
                    : l.why == 's' ? "kept: jazz, blues or rock, no choice" : "planned";
  // (a kept note at the range's end, where the grand's own 1/8 lies outside PJ_PIANO_STRIKEMIN .. _STRIKEMAX)
  const bool ranged = strikeClamp(8) != 8 && l.want == float(strikeClamp(8)) && l.why && l.why != 'c';
  const char* src = l.src == 'n' ? why : l.src == 'p' ? "the piece's (by its key)" : l.src == 'k' ? "PJ_PIANO_MIDSTRIKE"
                    : l.src == 'r' ? "kept (range): the grand's own 1/8 outside PJ_PIANO_STRIKEMIN .. _STRIKEMAX"
                    : "the grand's own (nothing planned)";
  char b[200];
  int k = std::snprintf(b, sizeof b, "grand %s%d v%d strike 1/%.3g %s%s", kName[l.midi % 12], l.midi / 12 - 1, l.vel, 1 / l.x, src,
                        ranged ? " (range)" : "");
  k = std::clamp(k, 0, int(sizeof b) - 1);
  if (l.want > 0 && l.want != 8 && l.share < 0.999f) {  // (a key at the middle's edge: the place blended towards the chosen one by its share)
    k += std::snprintf(b + k, sizeof b - k, " (1/%.3g at share %.2f)", l.want, l.share);
    k = std::clamp(k, 0, int(sizeof b) - 1);
  }
  if (std::fabs(l.played - l.vel) >= 0.05f) std::snprintf(b + k, sizeof b - k, ", played v%.1f", l.played);
  std::fprintf(stderr, "%s\n", b);
}
}  // namespace

namespace {
void drainStrikeLog() {
  unsigned t = gStrikeTail.load(std::memory_order_relaxed);
  while (gStrikeTicket[t % kStrikeLogN].load(std::memory_order_acquire) == t + 1) {
    printStrikeLine(gStrikeLine[t % kStrikeLogN]);
    gStrikeTail.store(++t, std::memory_order_release);
  }
}

struct StrikeLogOwner {
  std::mutex mu;
  std::atomic<bool> stop{false};
  std::thread worker;
  void start() {
    std::lock_guard<std::mutex> lock(mu);
    if (worker.joinable()) return;
    stop.store(false, std::memory_order_relaxed);
    std::thread th([this] {
      while (!stop.load(std::memory_order_acquire)) {
        drainStrikeLog();
        std::this_thread::sleep_for(std::chrono::milliseconds(10));
      }
      drainStrikeLog();
    });
    worker = std::move(th);
    gStrikeLive.store(true, std::memory_order_release);
  }
  ~StrikeLogOwner() {
    stop.store(true, std::memory_order_release);
    if (worker.joinable()) worker.join();
    gStrikeLive.store(false, std::memory_order_release);
  }
};
}  // namespace

void startPianoStrikeLog() {
  if (knob("PJ_PIANO_STRIKELOG", 1) == 0 || gStrikeLive.load(std::memory_order_acquire)) return;
  static StrikeLogOwner owner;
  owner.start();
}

static void logStrike(const StrikeLine& l) {
  static const double kLog = knob("PJ_PIANO_STRIKELOG", -1);
  const bool live = gStrikeLive.load(std::memory_order_acquire);
  if (kLog == 0 || (kLog < 0 && !live)) return;
  if (!live) { printStrikeLine(l); return; }  // (a render: printed at once, nothing real-time waits on it)
  unsigned t = gStrikeHead.load(std::memory_order_relaxed);
  for (;;) {
    if (t - gStrikeTail.load(std::memory_order_acquire) >= kStrikeLogN) return;  // (the printer a ring behind: dropped)
    if (gStrikeHead.compare_exchange_weak(t, t + 1, std::memory_order_relaxed)) break;
  }
  gStrikeLine[t % kStrikeLogN] = l;
  gStrikeTicket[t % kStrikeLogN].store(t + 1, std::memory_order_release);
}

static bool explicitCommonStrike() {
  if (gHammerPos > 0) return true;
  const char* e = std::getenv("PJ_PIANO_STRIKE");
  return e && *e;
}

static double pianoCommonStrike() {
  if (gHammerPos > 0) return std::clamp(gHammerPos, 0.01, 0.99);
  double s = knob("PJ_PIANO_STRIKE", 0.125);
  if (!(s > 0 && s < 1)) {
    static bool saidStrike = false;
    if (!saidStrike) {
      saidStrike = true;
      std::fprintf(stderr, "PJ_PIANO_STRIKE=%g: must lie strictly in (0, 1): the default 0.125 used\n", s);
    }
    s = 0.125;
  }
  return s;
}

bool setPianoTuning(const std::string& name) {
  for (const auto& t : kTunings)
    if (name == t.name) {
      gPianoTuning = t.name;
      return true;
    }
  return false;
}
const char* pianoTuningName() { return gPianoTuning.c_str(); }
double pianoTuningCents(int midi) {
  const double* table = stretchTable();
  if (!table) return 0;
  return table[std::clamp(midi - 21, 0, 87)] - table[48];  // (as tuneTheGrand: A4 at 440 Hz)
}

// The grand's later work on the upright and the honky-tonk (GrandPiano.md 8; PJ_UP_GRANDWORK=0: as before,
// byte-identical), what of it is the strings', the felt's and the hammers', not the concert grand's own board:
// the bass's bloom, the upper partials' shorter sustain from the mid-bass up, the pitch's rise at a loud blow, a
// hammer on a ringing string stopping part of its swing, the long strings louder by their length (the grand's
// knobs: PJ_PIANO_BLOOM, _HIDECAY, _GLIDE, _RESTRIKE; the length's own, PJ_UP_BASSLEN), the nap packing down (_NAPPACK); the owner's
// voicing of 2026-12-02 on the upright's own break (its wound strings A0 .. B2, 27 keys, where the grand's are
// 20): the wound keys' felt x 0.9506, the plain keys' x 1.01, their hammers x 0.98; the hereditary felt
// (PJ_UP_RELAXMIX, 1); the treble's hammers half as heavy (PJ_UP_TREBLEMH, 0.5) and the upright's felt steeper
// (PJ_UP_TREBLECOL, 3; the honky-tonk's worn, grooved felt 0, PJ_HONKY_TREBLECOL), each treble key played by the
// stroke that keeps its level (PJ_UP_TREBLETRIM, uprighttrim_data.h). Not taken: the concert grand's treble
// bridge, its bridge and board's sustain, its strings behind the bridge (an upright's are muted with cloth), its
// scale and stretch, the blow's vowels (never heard against none).
// The strings' seats at their ends (PianoDesign::seatGive; research/piano.md 14): the owner 2026-12-04, "middle
// frequencies (overtones 3 and above) decay a little too slow in mid register ... perhaps some slight non-ideality
// how the ends of the strings connect", and "the frequency-related loss could ... relate to the thickness of the
// string". The wire held nearly clamped at the agraffe and the bridge; the two seats' give to its turning
// PJ_PIANO_SEAT (1.8e-3 rad / N m together: ~550 N m / rad, some 200 times the wire's own sqrt(EI T)), its
// contact's loss rising to PJ_PIANO_SEATHZ (2500 Hz); from PJ_PIANO_SEATCAPO (MIDI 73, C#5) up the capo bar's
// iron instead of an agraffe, the give x PJ_PIANO_SEATCAPOX (0.5: the bridge's seat alone). PJ_PIANO_SEAT=0: as before.
static void seatsOf(PianoDesign* d) {
  d->seatGive = knob("PJ_PIANO_SEAT", 1.8e-3);
  d->seatHz = knob("PJ_PIANO_SEATHZ", 2500);
  d->seatCapo = int(knob("PJ_PIANO_SEATCAPO", 73));
  d->seatCapoGive = knob("PJ_PIANO_SEATCAPOX", 0.5);
}

// The middle hammers harder (the concert grand's PJ_PIANO_MIDHARD, GrandPiano.md 9; designFor below): the felt x
// PJ_PIANO_MIDHARDK ^ e and its loose nap x PJ_PIANO_MIDHARDK ^ (-e PJ_PIANO_MIDHARDNAP), e = s x the key's share (fully
// G3 .. A4, in from A#2, out by F5: pianoMidHardShare). A property of the felt's table (grandDesign's, which every piano
// built on it inherits by key: the compression under 10 N rising from D3 to A4, where a voiced set hardens all the way up).
static void midHardOf(PianoDesign* d, double s) {
  static const double kMidHardK = knob("PJ_PIANO_MIDHARDK", 2), kMidHardNap = knob("PJ_PIANO_MIDHARDNAP", 0.5);
  for (int midi = 47; midi < 77; ++midi) {
    const double e = s * pianoMidHardShare(midi);
    d->key[midi - 21].K *= fastPow(kMidHardK, e);
    d->key[midi - 21].nap *= fastPow(kMidHardK, -e * kMidHardNap);
  }
}

// The middle hammers' firm core under a soft crown (PJ_PIANO_MIDCORE s, GrandPiano.md 12; 0: none, byte-identical): the
// voicer's answer to a "plasticky" middle with no body -- a hard crust over soft shoulders -- is to soften the crown and
// firm up the felt under it, not to harden the whole head. On top of midHardOf (whose felt x2 also thinned the nap by
// x0.71): the felt x PJ_PIANO_MIDCOREK ^ e (1.5) and the loose nap x PJ_PIANO_MIDCORENAP ^ e (sqrt 2), e = s x the key's
// share (pianoMidHardShare). s = 1: the felt x3 and the nap as before the hardening (the owner's "core3" of 2026-12-07,
// "more of the kind of sound that I'm looking for"); s = 2: the felt x4.5, the nap 1.41 x as deep as before. Each key
// played by the stroke that keeps its level (kPianoMidCoreVel, kPianoMidCore2Vel).
// (s by the key, linearly between: PJ_PIANO_MIDCORE at C4 and below, PJ_PIANO_MIDCORETOP at C5 (unset: as at C4),
// PJ_PIANO_MIDCOREHIGH at G5 and above (unset: as at C5); the owner 2026-12-08: "core1.5 at c4 and core0.8 at c5", then
// "the higher notes could go to lower core number, let's try to 0.3 for G5". In from A#2 as the hardening (fully from
// G3); from there up to C8 by the curve alone.)
static double midCoreAt(int midi) {
  // (by default since 2026-12-08, the owner: "let's make this default for now": 1.8 at C4, 0.55 at G5 and above, one
  // straight line between (C5 1.0105 on it). When PJ_PIANO_MIDCORE is explicitly set, unset TOP/HIGH follow it.)
  const char* const loEnv = std::getenv("PJ_PIANO_MIDCORE");
  const char* const topEnv = std::getenv("PJ_PIANO_MIDCORETOP");
  const bool loSet = loEnv && *loEnv;
  const bool topSet = topEnv && *topEnv;
  const double kLo = knobFrom("PJ_PIANO_MIDCORE", kPianoMidCoreDefault, 0.0, false, "a non-negative core factor");
  const double kTop = knobFrom("PJ_PIANO_MIDCORETOP", !loSet ? kPianoMidCoreTopDefault : kLo, 0.0, false, "a non-negative core factor");
  const double kHigh = knobFrom("PJ_PIANO_MIDCOREHIGH", !loSet && !topSet ? kPianoMidCoreHighDefault : kTop, 0.0, false, "a non-negative core factor");
  const double s = midi <= 72 ? kLo + (kTop - kLo) * std::clamp((midi - 60) / 12.0, 0.0, 1.0)
                              : kTop + (kHigh - kTop) * std::clamp((midi - 72) / 7.0, 0.0, 1.0);
  return s * (midi <= 69 ? pianoMidHardShare(midi) : 1.0);
}

static void midCoreOf(PianoDesign* d) {
  static const double kCoreK = knob("PJ_PIANO_MIDCOREK", 1.5), kCoreNap = knob("PJ_PIANO_MIDCORENAP", kSqrt2);
  for (int midi = 47; midi <= 108; ++midi) {
    const double e = midCoreAt(midi);
    d->key[midi - 21].K *= fastPow(kCoreK, e);
    d->key[midi - 21].nap *= fastPow(kCoreNap, e);
  }
}

// The physics review of 2026-12-18 (GrandPiano.md 14), the concert grand's pairs each heard B better, the owner then asking
// the same of the bright piano and the upright: the blow 0.1 off the vertical (PJ_PIANO_TILT; 0.4 before, set so high to make
// an aftersound the locked unisons did not), the unisons 12 x the old spread (PJ_PIANO_MISTUNE: ~1 c in the bass, 0.36 c at
// the top; 0.08 .. 0.03 c before), each string met a little unevenly (uneven: the grand's is set with its level rows,
// PJ_PIANO_UNEVEN; the others here, 0.1 mm and +-8 %), and three corrections (PianoDesign::levelOut, glideStiff, gripOff).
// The honky-tonk keeps its own mistuning and stays as it was.
static void reviewPhysics(PianoDesign* d, bool uneven) {
  d->tilt = knob("PJ_PIANO_TILT", 0.1);
  const double mistune = knob("PJ_PIANO_MISTUNE", 12.0) * detuneAll();
  d->unisonCents[0] = mistune * 0.08;
  d->unisonCents[1] = mistune * 0.03;
  if (uneven) {
    static const double kUneven = knob("PJ_PIANO_UNEVEN", 1);
    d->unevenGap = kUneven * knob("PJ_PIANO_UNEVENGAP", 1e-4);
    d->unevenHard = kUneven * knob("PJ_PIANO_UNEVENHARD", 0.08);
  }
  d->levelOut = knob("PJ_PIANO_LEVELOUT", 1) != 0;
  d->glideStiff = knob("PJ_PIANO_GLIDESTIFF", 1) != 0;
  d->gripOff = knob("PJ_PIANO_GRIPOFF", 1) != 0;
  // (the pedal's landing and knock: set 4 dB over their physics by ear (pedalUp 1.6, 2026-11-22) on a board whose lowest
  // resonances were damped 10-14 x too much; on the board as computed they ring through it more (the grand's landing
  // -19.7 dB under a chord's peak at 1.6, -26.5 on the old board). 1.3: -21.3, and a slow release still 3.4 dB softer
  // than a quick one (1.0: -22.7, but the slow release only 2.5 dB softer))
  d->pedalUp = knob("PJ_PIANO_PEDALUP", 1.3);
}

static PianoDesign uprightGrandWork(PianoDesign d, bool honky) {
  static const bool kOn = knob("PJ_UP_GRANDWORK", 1) != 0;
  if (!kOn) return d;
  seatsOf(&d);  // (the strings' seats: a property of a piano wire's ends, the upright's agraffes and pressure bar too)
  d.napPack = knob("PJ_PIANO_NAPPACK", 1.0);
  d.bloom = knob("PJ_PIANO_BLOOM", 1);
  d.hiDecay = knob("PJ_PIANO_HIDECAY", 0.5);
  d.glide = knob("PJ_PIANO_GLIDE", 1);
  d.restrike = knob("PJ_PIANO_RESTRIKE", 0.6);
  d.bassLength = knob("PJ_UP_BASSLEN", 1);  // (its own knob: the upright's bass the most changed, +2-4 dB against the middle)
  constexpr int kWound = 27;  // (src/upright.cc: A0 .. B2 on the bass bridge)
  static const double kPlainMh = knob("PJ_PIANO_PLAINMH", 0.98);
  static const double kLowFelt = knob("PJ_PIANO_LOWFELT", 0.9506), kHiFelt = knob("PJ_PIANO_HIFELT", 1.01);
  for (int key = 1; key <= 88; ++key) {
    PianoKey& s = d.key[key - 1];
    if (key > kWound) s.mh *= kPlainMh;
    s.K *= key <= kWound ? kLowFelt : kHiFelt;
  }
  // (the wound strings' softer hammers, grandDesign's on keys 1-20 back by 25, carried to the upright's own
  // wound keys: 1-27, back by 32; the honky-tonk's worn hammers on top)
  {
    const double kK = knob("PJ_PIANO_KWOUND", 0.6), kC = knob("PJ_PIANO_COLOURWOUND", 2.0), kP = knob("PJ_PIANO_PIVOTWOUND", 12.0);
    for (int key = 21; key <= kWound + 5; ++key) {
      PianoKey& s = d.key[key - 1];
      const double wg = std::clamp((25 - key) / 5.0, 0.0, 1.0), wu = std::clamp((kWound + 5 - key) / 5.0, 0.0, 1.0);
      if (wu <= wg) continue;
      s.K *= fastPow(kK, wu - wg);
      s.colour *= (1 + (kC - 1) * wu) / (1 + (kC - 1) * wg);
      s.pivot *= fastPow(kP, wu - wg);
    }
  }
  // (the concert grand's middle hammers harder, 2026-12-04 (midHardOf): the upright stands on grandDesign's felt and sags
  // where it does (10 N pressing 0.36 mm at G3, 0.40 at C4, 0.58 at A4). PJ_UP_MIDHARD s, 1: as the grand's (the felt x2,
  // the nap x0.71); 0: as before. Each key played by the stroke that keeps its level, its own rows (PJ_UP_MIDTRIM,
  // uprightmidtrim_data.h). The honky-tonk's worn, flattened felt (K x8, no nap) is its point: PJ_HONKY_MIDHARD, 0.)
  const double midHard = honky ? knob("PJ_HONKY_MIDHARD", 0) : knob("PJ_UP_MIDHARD", 1);
  if (midHard != 0) midHardOf(&d, midHard);
  d.relaxMix = knob("PJ_UP_RELAXMIX", 1);
  d.trebleMh = knob("PJ_UP_TREBLEMH", 0.5);
  d.trebleCol = honky ? knob("PJ_HONKY_TREBLECOL", 0) : knob("PJ_UP_TREBLECOL", 3);
  // (the honky-tonk's tacks heard as before over the brighter blow: their knock x PJ_HONKY_TACKWORK, 1.15; the attacks'
  // 2-6 kHz +1.2 dB over the tackless, as it was, where at x 1 it fell to +0.5: tools/test.py honky_tonk)
  if (honky) d.tackHard *= knob("PJ_HONKY_TACKWORK", 1.15);
  // (the review's physics, PJ_UP_REVIEW 1; 0: as before 2026-12-18)
  if (!honky && knob("PJ_UP_REVIEW", 1) != 0) reviewPhysics(&d, true);
  return d;
}

static PianoDesign designOf(const Instrument& inst) {
  if (dulcimer(inst)) return dulcimerDesign();
  if (std::strncmp(inst.name, "harpsichord", 11) == 0) return harpsichordDesign(inst.name);
  if (honkyTonk(inst)) return uprightGrandWork(honkyTonkDesign(uprightDesign()), true);
  if (upright(inst)) return uprightGrandWork(uprightDesign(), false);
  // The grands: the concert grand, and the bright piano's semi-concert grand, which keeps its own
  // scale (lengths, wire, stiffness), felt, board and microphones (src/brightgrand.cc) and takes
  // the rest of the grand's voicing.
  const bool bright = brightPiano(inst);
  PianoDesign d = bright ? brightGrandDesign() : grandDesign();
  d.topBridge = knob("PJ_PIANO_TOPBRIDGE", 4.8);
  // (the semi-concert grand's shorter board already moves more at the top keys' bridge points: with
  // the concert grand's 4.8 its top two octaves died in half the grand's time, plinking)
  if (bright) d.topBridge = knob("PJ_BRIGHTGRAND_TOPBRIDGE", 1.5);
  d.topUp = knob("PJ_PIANO_TOPUP", 1.5);
  d.topF0 = knob("PJ_PIANO_TOPF0", 1.0);
  d.napPack = knob("PJ_PIANO_NAPPACK", 1.0);
  // (the blow's vowels, y u o a e i: 0 none; none since 2026-12-18, the owner of the grand's pair: "vowel_b is better"
  // (2-5 dB less 4-8 kHz with them); the bright piano too unless PJ_BRIGHT_REVIEW=0, then 12 as before)
  static const bool kBrightReview = knob("PJ_BRIGHT_REVIEW", 1) != 0;  // (the review's physics on the bright piano too; 0: as before)
  d.vowelDb = knob("PJ_PIANO_VOWEL", bright && !kBrightReview ? 12 : 0);
  d.softFew = true;  // (the soft blows' few overtones, kept whatever the vowels)
  d.bloom = knob("PJ_PIANO_BLOOM", 1);  // (the bass's partials coming out one after another, as a bell's: 0 none)
  d.hiDecay = knob("PJ_PIANO_HIDECAY", 0.5);  // (the upper partials' sustain, from the mid-bass up: more, shorter)
  seatsOf(&d);
  d.glide = knob("PJ_PIANO_GLIDE", 1);  // (the pitch's rise at a loud blow: 0 none)
  // (the strings with no damper ringing in sympathy by their length: tried 2026-12-04, the owner then
  // "the length scaling must be removed"; off)
  d.openSym = knob("PJ_PIANO_OPENSYM", 0);
  d.openSymDb = knob("PJ_PIANO_OPENSYMDB", 0);
  if (bright) {
    // (its strings behind the bridge at the concert grand's shares of the speaking lengths: it
    // has a rear duplex too, its lengths not published)
    static const bool kGrandVoice = knob("PJ_BRIGHTGRAND_GRANDVOICE", 1) != 0;  // (0: as before it took the grand's voicing)
    if (!kGrandVoice) {
      PianoDesign plain = brightGrandDesign();
      plain.napPack = d.napPack;
      return plain;
    }
    PianoDesign g = grandDesign();
    concertScale(&g);
    for (int key = 0; key < 88; ++key) d.key[key].rear = g.key[key].rear;
  } else if (knob("PJ_PIANO_SCALE", 1) != 0) {
    concertScale(&d);  // (the concert grand's lengths; 0: the earlier scale)
  }
  tuneTheGrand(&d);
  {  // (the hammers strike every string at an eighth of its length, from its far end from the bridge; the concert grand by
     // the Steinway D's places key by key, PJ_PIANO_STRIKETABLE (pianostriketable.h), its dampers moved with them)
    const double strike = pianoCommonStrike();
    for (int key = 0; key < 88; ++key) d.key[key].strike = strike;
    if (!bright && !explicitCommonStrike() && strikeTableOn())
      for (int key = 0; key < 88; ++key) {
        d.key[key].damper += kSteinwayDStrike[key] - strike;
        d.key[key].strike = kSteinwayDStrike[key];
      }
    // (either side of the break: PJ_PIANO_STRIKE20, the top wound key's (E2), back to the common
    // place by key 8; PJ_PIANO_STRIKE21, the lowest plain key's (F2), back to it by key 36; 0: as the rest)
    static const double kS20 = knob("PJ_PIANO_STRIKE20", 0), kS21 = knob("PJ_PIANO_STRIKE21", 0);
    for (int key = 8; key < 36 && !bright; ++key) {
      const double to = key <= 20 ? kS20 : kS21, w = key <= 20 ? (key - 8) / 12.0 : (36 - key) / 15.0;
      if (to > 0) d.key[key - 1].damper += (to - strike) * w, d.key[key - 1].strike = strike + (to - strike) * w;
    }
  }
  // (the concert grand's hammers on the plain strings, F2 up, x PJ_PIANO_PLAINMH: 2 % lighter, the owner 2026-12-02;
  // the copper-wound strings' (A0 .. E2) as they were)
  static const double kPlainMh = knob("PJ_PIANO_PLAINMH", 0.98);
  for (int key = 21; key <= 88 && !bright; ++key) d.key[key - 1].mh *= kPlainMh;
  // (... and the felt's stiffness K on the lowest 20 keys (A0 .. E2) x PJ_PIANO_LOWFELT: 3 % softer, then 2 % more
  // (0.97 x 0.98), and above them x PJ_PIANO_HIFELT, 1 % harder: the owner 2026-12-02)
  static const double kLowFelt = knob("PJ_PIANO_LOWFELT", 0.9506), kHiFelt = knob("PJ_PIANO_HIFELT", 1.01);
  for (int key = 1; key <= 88 && !bright; ++key) d.key[key - 1].K *= key <= 20 ? kLowFelt : kHiFelt;
  // (the concert grand's middle hammers harder, D3 .. A4: the owner 2026-12-04, "the grand-piano hammers somewhere
  // around D3 to A4 are likely too soft, the sound is a bit 'plastic' like, leaky, and not enough substance ... let's
  // try a bit harder hammers first". There the felt sagged: the compression a 10 N push takes rose from 0.32 mm at D3
  // to 0.58 mm at A4 and fell again to 0.41 mm at C6, where a voiced set (Stulov's Abel set; Chaigne and Askenfelt's
  // C2, C4, C7) hardens all the way up; and the nap, 1.4 mm deep up to C4, kept partials 2-4 of a soft blow 20-25 dB
  // under the fundamental from A3 to A4 (C3: -3 dB). The felt x PJ_PIANO_MIDHARDK ^ s and its loose nap thinner,
  // x PJ_PIANO_MIDHARDK ^ (-s PJ_PIANO_MIDHARDNAP), s = PJ_PIANO_MIDHARD (1: "a bit harder", the felt x 2, the nap
  // x 0.71; 2: clearly harder, x 4 and x 0.5; 0: as before), fully from G3 (MIDI 55) to A4 (69), in from A#2 (46),
  // out by F5 (77); each key played by the stroke that keeps its level (PJ_PIANO_MIDTRIM, pianomidtrim_data.h))
  static const double kMidHard = knob("PJ_PIANO_MIDHARD", 1);
  // (the bright piano with the grand's later voicing, PJ_BRIGHT_GRANDWORK=1, below, takes them too: its own felt sags
  // the same way, 0.30 mm at D3 to 0.52 at A4; played by the grand's rows. Without it, as it was.)
  if (kMidHard != 0 && (!bright || knob("PJ_BRIGHT_GRANDWORK", 1) != 0)) midHardOf(&d, kMidHard);
  if (!bright && (midCoreAt(60) != 0 || midCoreAt(72) != 0 || midCoreAt(79) != 0)) midCoreOf(&d);
  // (the concert grand's middle attack, the owner 2026-12-04: the soft and medium blows of the middle "plastic", with little
  // body or cohesion; he likes the strike at 1/10, "it fits the minor chords" (GrandPiano.md 10). Each over the middle,
  // fully D3 .. A4, in from A2, out by F5 (pianoMidStrikeShare), its keys played by the stroke that keeps their level
  // (PJ_PIANO_ATTACKTRIM, pianostriketrim_data.h); 0 / 1: as before, byte-identical.
  // PJ_PIANO_MIDSTRIKE n: the hammers strike there at 1/n of the speaking length (7, 8, 9, 10, 12; 0: the common place, 1/8).
  // PJ_PIANO_NAPGRADE g: the nap graded, its deepest layer g x the surface's (0: one loose layer).
  // PJ_PIANO_NAPCENTRE c: where the one layer's stiffness lies among the graded ones' (0.5: the middle; 1: the deepest).
  // PJ_PIANO_MIDMH m: the middle hammers m x heavier, their felt x m ^ PJ_PIANO_MIDMHFELT. 1.1 and 0.2078 (felt x 1.02) by
  // default since 2026-12-07, the owner: "we need to get the C4 domain plastic hammers to sound more realistic, perhaps
  // with a bit more weight on them, let's add 10 % weight in that area, and 2 % harder hammers"; their keys played by
  // the stroke that keeps each its level (kPianoMidMhVel). 1: as before. (The trial of 2026-12-04: 1.1 with the felt
  // exponent 5, x 1.6, the blow as short as the lighter's.)
  // PJ_PIANO_UNEVEN u: a key's strings met unevenly, the face up to u x PJ_PIANO_UNEVENGAP (m) further at a string and its
  // felt x 1 +- u x PJ_PIANO_UNEVENHARD: the whole keyboard.)
  if (!bright) {
    static const double kMidStrike = strikeMidOwn(), kGrade = knob("PJ_PIANO_NAPGRADE", 0);  // (held to PJ_PIANO_STRIKEMIN/MAX)
    const double kMidMh = knobFrom("PJ_PIANO_MIDMH", kPianoMidMhDefault, 0, true, "a positive hammer mass scale");
    const double kMidMhK = fastPow(kMidMh, knob("PJ_PIANO_MIDMHFELT", kPianoMidMhFeltDefault));
    static const double kUneven = knob("PJ_PIANO_UNEVEN", 1);
    for (int midi = kPianoStrikeLo; midi <= kPianoStrikeHi; ++midi) {
      PianoKey& s = d.key[midi - 21];
      const double share = pianoMidStrikeShare(midi);
      if (share <= 0) continue;
      if (kMidStrike > 0) s.strike = pianoMidStrikeAt(midi, s.strike, kMidStrike);
      if (kGrade > 1) s.napGrade = 1 + (kGrade - 1) * share;
      if (kMidMh != 1) s.mh *= fastPow(kMidMh, share);
      if (kMidMhK != 1) s.K *= fastPow(kMidMhK, share);
    }
    // (PJ_PIANO_MIDADD kg: the hammers heavier by this much at C4, three quarters of it at C3, 1/27 at E5, none at E2 and below nor at
    // A5 and above; the owner 2026-12-24; pianoMidAddShare, its row kPianoMidAddVel)
    static const double kMidAdd = knob("PJ_PIANO_MIDADD", kPianoMidAddDefault);
    if (kMidAdd != 0)
      for (int midi = kPianoMidAddLo; midi <= kPianoMidAddHi; ++midi) d.key[midi - 21].mhAdd = kMidAdd * pianoMidAddShare(midi);
    // (PJ_PIANO_A3C5FELT: the felt from A3 to C5 x 1.02, faded in from E3 and out by E5; no row, the level unmoved)
    // (PJ_PIANO_SUBHAMMERS "2,4,10": sub-hammers at those 1/n, an experiment, off; PJ_PIANO_SUBHAMMER_MASS 0.25 of the main
    // hammer's, _SPEED x 1, _MS 0 later; Piano::subHammers)
    if (const char* sv = std::getenv("PJ_PIANO_SUBHAMMERS"); sv && *sv) {
      d.subN = 0;
      const char* p = sv;
      while (*p) {
        while (*p && (*p == ',' || std::isspace(static_cast<unsigned char>(*p)))) ++p;
        if (!*p) break;
        const char* start = p;
        while (*p && *p != ',' && !std::isspace(static_cast<unsigned char>(*p))) ++p;
        const std::string tok(start, p);
        const char* end = nullptr;
        double n = 0;
        if (parseDoubleC(tok.c_str(), &end, &n) && end == tok.c_str() + tok.size() && std::isfinite(n) && n >= 2.0 && n <= 100.0) {
          if (d.subN < PianoDesign::kMaxSub) d.subDen[d.subN++] = n;
          else std::fprintf(stderr, "PJ_PIANO_SUBHAMMERS: ignoring excess entry %s (at most %d)\n", tok.c_str(), PianoDesign::kMaxSub);
        } else {
          std::fprintf(stderr, "PJ_PIANO_SUBHAMMERS: ignoring invalid entry '%s' (expected finite numbers in 2..100)\n", tok.c_str());
        }
      }
      d.subMass = knob("PJ_PIANO_SUBHAMMER_MASS", 0.25);
      d.subSpeed = knob("PJ_PIANO_SUBHAMMER_SPEED", 1);
      d.subDelay = knob("PJ_PIANO_SUBHAMMER_MS", 0) * 1e-3;
    }
    static const double kA3C5 = knob("PJ_PIANO_A3C5FELT", kPianoA3C5FeltDefault);
    if (kA3C5 != 1)
      for (int midi = 52; midi <= 76; ++midi) d.key[midi - 21].K *= fastPow(kA3C5, pianoA3C5Share(midi));
    if (kUneven > 0) {
      d.unevenGap = kUneven * knob("PJ_PIANO_UNEVENGAP", 1e-4);
      d.unevenHard = kUneven * knob("PJ_PIANO_UNEVENHARD", 0.08);
    }
    const double napLayersD = knobFrom("PJ_PIANO_NAPLAYERS", 6, 1, false, "a layer count in 1..32");
    if (napLayersD > 32) {
      std::fprintf(stderr, "PJ_PIANO_NAPLAYERS=%g: clamped to 32\n", napLayersD);
      d.napLayers = 32;
    } else {
      d.napLayers = int(std::lround(napLayersD));
    }
    reviewPhysics(&d, false);
    d.napCentre = knob("PJ_PIANO_NAPCENTRE", 0.5);
  }
  // (the concert grand's felt the hereditary one, PJ_PIANO_RELAXMIX: its share, 0 .. 1; the owner 2026-12-02, after
  // hearing it against the wool's ("perhaps 70 % ... 30 %", then "100 %"); the other pianos keep the wool's)
  // (PJ_BRIGHT_GRANDWORK=1: the bright piano takes the grand's 2026-12-02 felt and treble hammers (below) too. Without
  // them, against today's grand, it stood darker, not the shade brighter the owner set on 2026-11-25 (bright_grand.md 11:
  // the share above max(1.5 kHz, 3.5 f0), G2-D6, at velocities 35/60/85/115: +1.2/+4.4/+3.3/+3.3 dB; on 2026-12-04 -1.9/
  // -2.7/-2.7/-2.1, the treble -9); with both -0.0/+4.3/+2.9/+2.8, G2-E3/F3-B4/C5-D6 at 60 +3.8/+5.9/+2.3; the felt alone
  // C4 +13, the hammers alone -6.1 at 35. On by default since 2026-12-04, heard and approved; PJ_BRIGHT_GRANDWORK=0: as before.)
  static const bool kBrightWork = knob("PJ_BRIGHT_GRANDWORK", 1) != 0;
  d.relaxMix = bright && !kBrightWork ? 0 : knob("PJ_PIANO_RELAXMIX", 1);
  // (the concert grand's treble hammers half as heavy, their felt steeper, PJ_PIANO_TREBLEMH / PJ_PIANO_TREBLECOL,
  // its keys played by the strokes that keep their levels (PJ_PIANO_TREBLETRIM, pianotrim_data.h): the owner
  // 2026-12-02, the level-matched pair "is ok"; the other pianos as they were)
  // (PJ_BRIGHT_GRANDWORK=1, above: the bright piano takes them too: its treble from E5 up was 5-18 dB duller than the
  // grand's above 2 kHz at velocity 100; weaknesses.md, bright-piano.)
  d.trebleMh = bright && !kBrightWork ? 1 : knob("PJ_PIANO_TREBLEMH", 0.5);
  d.trebleCol = bright && !kBrightWork ? 0 : knob("PJ_PIANO_TREBLECOL", 3);
  d.massPower = knob("PJ_PIANO_MASSPOWER", 1);  // (1: the blow is 1/2 m v^2, the same v curve on every key; over 1: the bass hammers more)
  d.restrike = knob("PJ_PIANO_RESTRIKE", 0.6);  // (a hammer on a ringing string stops part of its swing: 0 none)
  d.bassLength = knob("PJ_PIANO_BASSLEN", 1);  // (the long strings louder by their length: 1 as it, 0.5 as its root, 0 none)
  d.rearGain = knob("PJ_PIANO_REAR", 1);  // (the strings behind the bridge: their sound on it; 0 none)
  d.rearOwn = knob("PJ_PIANO_REAROWN", 0.02);    // (what their own key hands them; it feeds back through the bridge: unstable from ~0.07)
  d.rearBridge = knob("PJ_PIANO_REARBRIDGE", 1);  // (what the bridge's vibration gives them)
  d.rearQ = knob("PJ_PIANO_REARQ", 60);
  d.bridgeIn = knob("PJ_PIANO_BRIDGEIN", 0.5);  // (the strings' sustain: lower, longer)
  d.bridgeBass = knob("PJ_PIANO_BRIDGEBASS", 0.25);  // (... the wound and long strings' further, C3 and under)
  // (the exchange reciprocal: PianoDesign::bridgeRecip. On for the concert grand: the owner 2026-12-05, "I don't
  // hear a difference, but could be better". The bright piano's too since 2026-12-06 (PJ_BRIGHT_RECIP, 1; 0: the voiced
  // cut as before): its semi-concert grand's strings meet its own board at a bridge as the grand's do, so what a string
  // loses there and what its unisons and sympathy take is its board's admittance at its bridge point; weaknesses.md
  // bright-piano. Not heard)
  d.bridgeRecip = (bright ? knob("PJ_BRIGHT_RECIP", 1) : knob("PJ_PIANO_RECIP", 1)) != 0;
  if (bright && kBrightReview) reviewPhysics(&d, true);
  return d;
}

namespace {
struct KeyCentsTable {
  int low = kLowest;
  std::vector<float> cents;
};
std::mutex gKeyCentsMu;
std::map<std::string, KeyCentsTable> gKeyCents;  // (pianoKeyCents: by the instrument's name, from its lowest key)
}

double pianoKeyCents(const Instrument& inst, int midi) {
  std::lock_guard<std::mutex> lock(gKeyCentsMu);
  const auto it = gKeyCents.find(inst.name);
  if (it == gKeyCents.end()) return 0.0;
  const int k = midi - it->second.low;
  return k < 0 || k >= int(it->second.cents.size()) ? 0.0 : it->second.cents[size_t(k)];
}

// (a piano's own tuning, for those who listen to it: pianoKeyCents)
void pianoKeyTable(const Instrument& inst, const PianoDesign& d) {
  const bool hpsi = std::strncmp(inst.name, "harpsichord", 11) == 0;
  const int low = hpsi ? 29 : kLowest;        // HarpsichordPlayer::kLow = 29 (F1), choir 0 is 61 keys
  const int nKeys = hpsi ? std::min(61, d.keys) : d.keys;
  KeyCentsTable tab{low, {}};
  tab.cents.reserve(size_t(nKeys));
  for (int k = 0; k < nKeys; ++k)
    tab.cents.push_back(d.key[k].f1 > 0 ? float(1200 * std::log2(d.key[k].f1 / 440) - 100 * (k + low - 69)) : 0.0f);
  std::lock_guard<std::mutex> lock(gKeyCentsMu);
  gKeyCents[inst.name] = std::move(tab);
}

static PianoDesign designFor(const Instrument& inst) {
  const PianoDesign d = designOf(inst);
  pianoKeyTable(inst, d);
  // (a diagnostic, any piano's, the dulcimer's and the harpsichord's: 1 the keys' strings and hammers around the grand's
  // break, 2 every key's)
  if (const int dump = int(knob("PJ_PIANO_DUMPKEYS", 0)); dump != 0)
    for (int key = dump == 1 ? 15 : 1; key <= (dump == 1 ? std::min(27, d.keys) : d.keys); ++key) {
      const PianoKey& s = d.key[key - 1];
      std::fprintf(stderr, "%s key %d n %d len %.3f T %.0f mu %.5f B %.2e strike %.3f mh %.4f K %.3g p %.2f nap %.2e napK %.0f loss %.3f b2 %.2e lev %.1f pivot %.1f col %.2f\n",
                   inst.name, key, s.strings, s.len, s.tension, s.mu, s.B, s.strike, s.mh, s.K, s.p, s.nap, s.napK, s.loss, s.b2, s.levelDb, s.pivot, s.colour);
    }
  return d;
}

PianoModel::PianoModel(const Instrument& inst) : Tube(inst), piano_(inst.fs, designFor(inst)) {
  // (The concert grand's level through the physics review (2026-12-18): its board's lowest resonances as computed, the
  // reciprocal sympathy, the unisons and no vowels left it 1.3 .. 2.6 LU louder (+1.9 in the mean of three passages,
  // the bass the most), the pairs heard level-matched: its strings x PJ_PIANO_REVIEW_DB (-1.9) so that it stands in a
  // mix, and against its own action's knock, where it stood. 0: as they come.)
  if (std::strcmp(inst.name, "grand-piano") == 0) trim_ = float(std::pow(10.0, knob("PJ_PIANO_REVIEW_DB", -1.9) / 20));
  // (the upright the same way, +3.9 LU on the review's bass passage: x PJ_UP_REVIEW_DB (-3.9) when PJ_UP_REVIEW is on; the
  // bright piano came out as loud as before, its bass up as much as its treble down)
  if (std::strcmp(inst.name, "upright-piano") == 0 && knob("PJ_UP_REVIEW", 1) != 0 && knob("PJ_UP_GRANDWORK", 1) != 0)
    trim_ = float(std::pow(10.0, knob("PJ_UP_REVIEW_DB", -3.9) / 20));
  // (the harpsichord likewise, its board's lowest resonances as computed (+3.4 LU on a test passage): x PJ_HPSI_REVIEW_DB)
  // (the bright piano as the Yamaha C7 (its 23-key bass bridge, PJ_BRIGHT_C7) came out +4.5 LU on a bass passage, its middle as before (the doubled-piano test): its bass the heavier; x PJ_BRIGHT_C7_DB, 0)
  if (std::strcmp(inst.name, "bright-piano") == 0 && knob("PJ_BRIGHT_C7", 1) != 0)
    trim_ = float(std::pow(10.0, knob("PJ_BRIGHT_C7_DB", 0.0) / 20));
  if (std::strcmp(inst.name, "harpsichord") == 0 && knob("PJ_HPSI_GRANDBOARD", 0) == 0)
    trim_ = float(std::pow(10.0, knob("PJ_HPSI_REVIEW_DB", -3.4) / 20));
  airLpGain_ = float(knob("PJ_PIANO_AIR", 1.0));
  const double airHz = knobFrom("PJ_PIANO_AIR_HZ", 120, 0.0, true, "a positive frequency (Hz)");
  airLpA_ = inst.fs > 0 ? float(1 - std::exp(-2 * kPi * airHz / inst.fs)) : 0.0f;
  // (the dulcimer's courses: only those of its compass ring; the piano's other keys are never computed and
  // do not ring along: PJ_DULCIMER_ALLKEYS=1, all 88 as before)
  if (dulcimer(inst) && !knob("PJ_DULCIMER_ALLKEYS", 0))
    for (int k = 0; k < piano_.keys(); ++k)
      if (k + 21 < inst.lo || k + 21 > inst.hi) piano_.sympathetic(k, false);
  if (std::strncmp(inst.name, "harpsichord", 11) != 0) {
    double db[2] = {knob("PJ_PIANO_EQ1_DB", 1.0), knob("PJ_PIANO_EQ2_DB", 1.0)};
    double hz[2] = {knobFrom("PJ_PIANO_EQ1_HZ", 1000, 0.0, false, "a non-negative frequency (Hz)"),
                    knobFrom("PJ_PIANO_EQ2_HZ", 3000, 0.0, false, "a non-negative frequency (Hz)")};
    // (The bright piano kept a shade brighter than the grand (the owner, research/bright_grand.md 11) through the physics
    // review of 2026-12-18, which darkened it against the new grand by 2.5-4 dB: PJ_BRIGHT_LIFT_DB (1.125, by ear: 4.5 the
    // whole of it and 2.25 were heard, and less of it liked), half on each shelf, so the full lift above 3 kHz; only with PJ_BRIGHT_REVIEW on.)
    if (std::strcmp(inst.name, "bright-piano") == 0 && knob("PJ_BRIGHT_REVIEW", 1) != 0) {
      const double lift = knob("PJ_BRIGHT_LIFT_DB", 1.125);  // (2026-12-19: "b2 [2.25] is great, or perhaps an even mixture of B and B2")
      db[0] += lift / 2;
      db[1] += lift / 2;
    }
    for (int k = 0; k < 2; ++k) {
      eqG_[k] = float(std::pow(10.0, db[k] / 20) - 1);
      eqA_[k] = inst.fs > 0 ? float(1 - std::exp(-2 * kPi * hz[k] / inst.fs)) : 0.0f;
    }
  }
  // (the action's knock: the hammered pianos)
  // (the honky-tonk's too, with the grand's later work (uprightGrandWork): a worn upright's action knocks as any)
  if (std::strcmp(inst.name, "grand-piano") == 0 || std::strcmp(inst.name, "bright-piano") == 0 ||
      std::strcmp(inst.name, "upright-piano") == 0 || (honkyTonk(inst) && knob("PJ_UP_GRANDWORK", 1) != 0)) {
    actGain_ = float(knob("PJ_PIANO_ACTION", 3.0));  // (by ear: ~-26 dB under a middle C at its start, ~-15 dB in the top octave)
    actOn_ = actGain_ > 0;
    pearlGain_ = float(knob("PJ_PIANO_PEARL", 0.6));
    const double tickT60 = knobFrom("PJ_PIANO_TICKT60", 0.006, 0.0, true, "a positive decay time (s)");
    tickD_ = float(std::exp(-6.9078 / (tickT60 * inst.fs)));  // (-60 dB in ~6 ms)
    tickA_ = float(std::exp(-2 * kPi * 4000 / inst.fs));      // (its high-pass, ~4 kHz)
    static const double kF[kActModes] = {260, 640, 1150, 2300}, kT60[kActModes] = {0.03, 0.025, 0.02, 0.015};
    for (int b = 0; b < kActBands; ++b)
      for (int m = 0; m < kActModes; ++m) {
        const double f = kF[m] * (0.92 + 0.05 * b), g = std::exp(-6.9078 / (kT60[m] * inst.fs));
        actC_[b][m] = float(g * std::cos(2 * kPi * f / inst.fs));
        actS_[b][m] = float(g * std::sin(2 * kPi * f / inst.fs));
      }
  }
  // (the grands: the board's regions at their places in the room)
  if ((std::strcmp(inst.name, "grand-piano") == 0 || brightPiano(inst)) && knob("PJ_PIANO_PARTS", 1) != 0) {
    piano_.keepRegions(true);
    double cx = 0, cy = 0;
    for (int j = 0; j < Piano::kRegions; ++j) {
      double x, y;
      piano_.regionPlace(j, &x, &y);
      cx += x / Piano::kRegions;
      cy += y / Piano::kRegions;
    }
    for (int j = 0; j < Piano::kRegions; ++j) {
      double x, y;
      piano_.regionPlace(j, &x, &y);
      partPlace_.insert(partPlace_.end(), {float(y - cy), float(-(x - cx)), 0.0f});
    }
    partPlace_.insert(partPlace_.end(), {0.0f, 0.0f, 0.0f});
    part_.resize(Piano::kRegions + 1);
    // The close microphones down by PJ_PIANO_CLOSE_DB (-piano_close; 0: all close, as before), the
    // board's own sound into the room making up the rest of the power (-inf: as in the concert
    // hall); the hammers' direct sound as the two shares give it.
    const double db = std::min(0.0, knob("PJ_PIANO_CLOSE_DB", 0.0));
    const double close = fastPow(10.0, db / 20), hall = std::sqrt(std::max(0.0, 1 - close * close));
    piano_.micBlend(float(close), float(hall));
    hallShare_ = hall * hall;
    const double act = knob("PJ_PIANO_HALLACT", 0.5);
    blendAct_ = hallAct_ = float(std::sqrt(close * close + hall * hall * act * act));
  }
  if (honkyTonk(inst)) {
    treble_ = float(fastPow(10.0, knob("PJ_HONKY_TREBLE", 6.0) / 20) - 1);
    const double trHz = knobFrom("PJ_HONKY_TREBLEHZ", 2000, 0.0, false, "a non-negative frequency (Hz)");
    trebleA_ = float(1 - std::exp(-2 * kPi * trHz / inst.fs));
    air_ = float(fastPow(10.0, knob("PJ_HONKY_AIR", -6.0) / 20) - 1);  // (the top shelved down: no hiss)
    const double hAirHz = knobFrom("PJ_HONKY_AIRHZ", 6000, 0.0, false, "a non-negative frequency (Hz)");
    airA_ = float(1 - std::exp(-2 * kPi * hAirHz / inst.fs));
    box_ = float(knob("PJ_HONKY_BOX", 1.0));
    double fb = knob("PJ_HONKY_BOXFB", 0.65);
    if (!(fb > -1.0 && fb < 1.0)) {
      static bool saidFb = false;
      if (!saidFb) {
        saidFb = true;
        std::fprintf(stderr, "PJ_HONKY_BOXFB=%g: must lie strictly inside (-1, 1): the default 0.65 used\n", fb);
      }
      fb = 0.65;
    }
    boxFb_ = float(fb);
    const double boxHz = knobFrom("PJ_HONKY_BOXLP", 1500, 0.0, false, "a non-negative frequency (Hz)");
    boxLp_ = float(1 - std::exp(-2 * kPi * boxHz / inst.fs));
    const double dims[3] = {1.4, 1.2, 0.3};
    for (int i = 0; i < 3; ++i) boxLen_[i] = std::clamp(int(2 * dims[i] / 343 * inst.fs + 0.5), 2, Box::kMax);
    const double fc = knob("PJ_HONKY_LP", 7000);
    if (fc > 0 && fc < 0.45 * inst.fs) {
      const double w = 2 * kPi * fc / inst.fs, al = std::sin(w) / (2 * 0.707), a0 = 1 + al;
      lpB_[0] = lpB_[2] = float((1 - std::cos(w)) / 2 / a0);
      lpB_[1] = float((1 - std::cos(w)) / a0);
      lpA_[0] = float(-2 * std::cos(w) / a0);
      lpA_[1] = float((1 - al) / a0);
      lpOn_ = true;
    }
  }
}

void PianoModel::resetAir() {
  Tube::resetAir();
  piano_.reset();
  // (the honky-tonk's filters and case: a NaN held there would come back every block)
  trebleM_ = trebleS_ = airM_ = airS_ = 0;
  airLp_ = 0;  // (the room's pressure on the board, smoothed)
  lpZm_[0] = lpZm_[1] = lpZs_[0] = lpZs_[1] = 0;
  for (auto& r : eqR_) r[0] = r[1] = 0;
  eqM_[0] = eqM_[1] = eqS_[0] = eqS_[1] = 0;  // (the mild high lift's shelves, the same)
  for (Box* b : {&boxM_, &boxS_}) *b = Box();
  // (and every other resonance and follower the model carries: the action's knock, the floor under
  // the foot, the sole, the breath's filters, the hammer's tick, the pearls, the smoothed power the
  // foot is scaled to; any of them holding a NaN brought it back each block)
  for (int b = 0; b < kActBands; ++b)
    for (int m = 0; m < kActModes; ++m) actRe_[b][m] = actIm_[b][m] = 0;
  for (int m = 0; m < kFloorModes; ++m) flRe_[m] = flIm_[m] = 0;
  for (Contact& c : sole_) c = Contact();
  footOn_ = false;
  clickEnv_ = clickLo_ = clickHi_ = 0;
  soRe_ = soIm_ = 0;
  loud_ = 0;
  brT_ = 1e9;
  brLo_[0] = brLo_[1] = brHi_ = 0;
  for (int b = 0; b < kActBands; ++b) tick_[b] = tickHp_[b][0] = tickHp_[b][1] = 0;
  for (Pearl& p : pearl_) {
    p.on = false;
    for (int m = 0; m < kPearlModes; ++m) p.re[m] = p.im[m] = 0;
  }
  for (auto& p : part_) p.clear();
  last_ = 0;
  side_.clear();
}

void PianoModel::process(float* out, int n) {
  processLoop(out, n, [this] { return PianoModel::sample(); }, [] {}, [this] { Tube::settle(); });
}

float PianoModel::sample() {
  // (The microphones' pressure, Pa at 0.65 m over the strings: a mezzo-forte
  // middle C peaks near 1 Pa.)
  static const float g = float(knob("PJ_PIANO_GAIN", 1.0 / 6));
  // (The sound around the piano pushes its board (2026-12-18, the owner: "so that the singer's voice, if she sings close
  // to the piano, resonates in the piano and its strings too", more for a loud saxophone, fff singing, a flute's
  // focused partials): the room's pressure here (its reverberation and the other players' direct sound; between parts,
  // src/midifile.cc, PJ_PIANO_AIR_R) on the board, x PJ_PIANO_AIR (1: as physics has it roughly; 0: none). The board
  // feels the difference across it: a long wave reaches its underside round the rim, so a first-order high-pass at
  // PJ_PIANO_AIR_HZ (120 Hz, a wave twice the path round a grand's rim) stands for that.)
  if (airLpGain_ != 0 && room_ && roomPos_ < roomN_) {
    const float p = room_[roomPos_++];
    airLp_ += airLpA_ * (p - airLp_);
    piano_.air(airLpGain_ * (p - airLp_));
  }
  float y = g * trim_ * piano_.sample(float(testDp_));  // (tests: a force on the bridge at middle C)
  testDp_ = 0;
  float sd = g * trim_ * float(outScale()) * piano_.side();
  // (a mild lift of the highs, the author 2026-11-28: "perhaps piano would benefit from mild eq -- something like
  // adding highs: +1 db above 1 kHz and another +1 db above 3 kHz". Two first-order shelves, PJ_PIANO_EQ1_DB (1) from
  // PJ_PIANO_EQ1_HZ (1000) and PJ_PIANO_EQ2_DB (1) from PJ_PIANO_EQ2_HZ (3000); the pianos, not the harpsichord.)
  const bool board = !bodyOut();  // (PJ_BODY_OUT: no voicing of the board's sound, no honky-tonk case)
  for (int k = 0; k < 2; ++k)
    if (eqG_[k] != 0 && board) {
      eqM_[k] += eqA_[k] * (y - eqM_[k]);
      eqS_[k] += eqA_[k] * (sd - eqS_[k]);
      y += eqG_[k] * (y - eqM_[k]);
      sd += eqG_[k] * (sd - eqS_[k]);
    }
  if (treble_ != 0 && board) {
    // (the honky-tonk: the bar-room upright with its front off, miked close to the strings: its
    // highs lifted from ~2 kHz, the top above ~6 kHz shelved down again (a bright piano, no hiss))
    trebleM_ += trebleA_ * (y - trebleM_);
    trebleS_ += trebleA_ * (sd - trebleS_);
    y += treble_ * (y - trebleM_);
    sd += treble_ * (sd - trebleS_);
    airM_ += airA_ * (y - airM_);
    airS_ += airA_ * (sd - airS_);
    y += air_ * (y - airM_);
    sd += air_ * (sd - airS_);
    // (and a gentle 12 dB/octave roll-off from ~7 kHz: the wooden case, no hiss)
    auto lp = [&](float x, float* z) {
      const float o = lpB_[0] * x + z[0];
      z[0] = lpB_[1] * x - lpA_[0] * o + z[1];
      z[1] = lpB_[2] * x - lpA_[1] * o;
      return o;
    };
    if (lpOn_) {
      y = lp(y, lpZm_);
      sd = lp(sd, lpZs_);
    }
    // (the closed case: its air rings between the walls, ~1.4 x 1.2 x 0.3 m inside: three
    // round trips, each losing its highs to the wood and the felt, the boxy sound of an upright
    // with its lid down)
    if (box_ > 0) {
      auto box = [&](float x, Box& b) {
        float out = 0;
        for (int i = 0; i < 3; ++i) {
          const int n = boxLen_[i];
          float& lpS = b.lp[i];
          const float d = b.line[i][(b.pos[i] + 1) % n];
          lpS += boxLp_ * (d - lpS);
          b.line[i][b.pos[i]] = x + boxFb_ * lpS;
          b.pos[i] = (b.pos[i] + 1) % n;
          out += lpS;
        }
        return x + box_ * out / 3;
      };
      y = box(y, boxM_);
      sd = box(sd, boxS_);
    }
  }
  // The action's knock, in its quarters of the keyboard.
  float act[kActBands] = {};
  if (actOn_)
    for (int b = 0; b < kActBands; ++b)
      for (int m = 0; m < kActModes; ++m) {
        const float re = actRe_[b][m], im = actIm_[b][m];
        actRe_[b][m] = actC_[b][m] * re - actS_[b][m] * im;
        actIm_[b][m] = actS_[b][m] * re + actC_[b][m] * im;
        act[b] += actIm_[b][m];
      }
  if (actOn_)
    for (Pearl& p : pearl_) {
      if (!p.on) continue;
      float e = 0;
      for (int m = 0; m < kPearlModes; ++m) {
        const float re = p.re[m], im = p.im[m];
        p.re[m] = p.c[m] * re - p.s[m] * im;
        p.im[m] = p.s[m] * re + p.c[m] * im;
        act[p.band] += p.im[m];
        e += std::fabs(p.re[m]) + std::fabs(p.im[m]);
      }
      if (e < 1e-8f) p.on = false;
    }
  if (actOn_)
    for (int b = 0; b < kActBands; ++b) {
      if (tick_[b] < 1e-7f) continue;
      float w = tick_[b] * tickRng_.uniform();
      tick_[b] *= tickD_;
      for (float& z : tickHp_[b]) {  // (two one-pole high-passes)
        const float lo = z + (1 - tickA_) * (w - z);
        z = lo;
        w -= lo;
      }
      act[b] += w;
    }
  if (hallAct_ != 1)
    for (float& a : act) a *= hallAct_;
  static const float kLoud = float(1 - std::exp(-1 / (4.0 * fs_)));
  loud_ += kLoud * (y * y - loud_);
  if (footOn_) act[1] += footSample();
  if (brT_ < brLen_) act[2] += breathSample();
  for (int b = 0; b < kActBands; ++b) y += act[b];
  last_ = y;
  side_.push_back(sd);
  const float out = finish(last_);
  if (!part_.empty()) {
    if (part_[0].size() >= 1 << 15)  // (nobody takes them: played without a room)
      for (auto& p : part_) p.clear();
    const float gp = g * trim_ * float(outScale());
    float sum = 0;
    for (int j = 0; j < Piano::kRegions; ++j) {
      // (a band's knock from its front region: the board's regions are 2 x band + 0 at the front)
      float w = gp * piano_.region(j);
      for (int k = 0; k < 2; ++k)  // (the mild high lift as the whole's: until 2026-12-20 all of it came from the part over the middle)
        if (eqG_[k] != 0 && board) {
          eqR_[j][k] += eqA_[k] * (w - eqR_[j][k]);
          w += eqG_[k] * (w - eqR_[j][k]);
        }
      const float b = w + (j % 2 == 0 ? float(outScale()) * act[j / 2] : 0.0f);
      part_[j].push_back(b);
      sum += b;
    }
    part_[Piano::kRegions].push_back(out - sum);
  }
  return out;
}

void PianoModel::concertHall(bool on) {
  piano_.hallSound(on);
  hallAct_ = inConcertHall() ? float(knob("PJ_PIANO_HALLACT", 0.5)) : blendAct_;
}

void PianoModel::actionKnock(int key, double hammerSpeed) {
  if (!actOn_ || hammerSpeed <= 0) return;
  const int b = std::clamp(key * kActBands / std::max(1, piano_.keys()), 0, kActBands - 1);
  // (Pa at the microphones: a forte stroke's ~0.05 Pa; its four resonances by their share;
  // PJ_PIANO_PPREG=1, OrchestraReview Keyboards #7: taper the action-rail knock smoothly on soft
  // pp blows below 1.05 m/s so the wood knock does not outshine the string at v20; v >= 40 unchanged)
  static const bool kPpReg = knob("PJ_PIANO_PPREG", 1) > 0;
  double knockTaper = 1.0;
  if (kPpReg && hammerSpeed < 1.05) {
    const double t = std::clamp((hammerSpeed - 0.35) / 0.70, 0.0, 1.0);
    knockTaper = 0.2 + 0.8 * t * t * (3.0 - 2.0 * t);
  }
  static const float kAmp[kActModes] = {1.0f, 0.4f, 0.15f, 0.05f};  // the thump kept, the wood's click above ~600 Hz -5, -10, -16 dB under what it was (by ear)
  const float a = float(actGain_ * 0.004 * std::pow(hammerSpeed, 1.5) * knockTaper);
  const int midi = key + 21;
  // (up the keyboard the wood's upper resonances (640 Hz - 2.3 kHz), which sit on the upper
  // partials of the notes from C5 up and made their first 30 ms a bright honky burst over a
  // rounder tone, give way: from C4, nearly gone (x 0.1) by C6; the thump under 300 Hz stays, and
  // from C5 the pearls take over, fully from C6)
  const double up = std::clamp((midi - 60) / 24.0, 0.0, 1.0);
  const double top2 = std::clamp((midi - 72) / 12.0, 0.0, 1.0);
  // (each resonance struck into its sine phase: the output (im) starts from 0; set into the
  // cosine it stepped at once to its peak, a click of every frequency)
  for (int m = 0; m < kActModes; ++m) actRe_[b][m] += a * kAmp[m] * float(m == 0 ? 1.0 : 1.0 - 0.9 * up);
  if (top2 > 0 && pearlGain_ > 0) {
    Pearl& p = pearl_[pearlNext_];
    pearlNext_ = (pearlNext_ + 1) % kPearls;
    const double f0 = 440 * std::exp2((midi - 69) / 12.0);
    static const double kDiv[kPearlModes] = {2, 4, 8}, kT60[kPearlModes] = {0.035, 0.05, 0.06}, kA[kPearlModes] = {0.45, 0.8, 0.55};
    for (int m = 0; m < kPearlModes; ++m) {
      const double f = f0 / kDiv[m];
      const double g = f < 110 ? 0.0 : std::exp(-6.9078 / (kT60[m] * fs_));
      p.c[m] = float(g * std::cos(2 * kPi * f / fs_));
      p.s[m] = float(g * std::sin(2 * kPi * f / fs_));
      p.im[m] = 0;  // (into the sine phase, as the knock)
      p.re[m] = g > 0 ? float(pearlGain_ * top2 * kA[m]) * a : 0.0f;
    }
    p.band = b;
    p.on = true;
  }
  // The top keys' tick (from D6, fully from E7): faint, high and noisy, dying at once.
  static const double kTick = knob("PJ_PIANO_TICK", 0.5);
  const double top = std::clamp((key + 21 - 86) / 14.0, 0.0, 1.0);
  if (top > 0) tick_[b] += float(kTick * top) * a;
}

// (the floor's modes: Hz, the ring to -60 dB (s), how much a push there is heard)
// (a light stroke's own loudness by its roll, flat to its side in quarters: the toes', the ball's)
static double lightOwn(int kind, double side) {
  static const double kOwn[2][5] = {{0.0618, 0.0358, 0.0213, 0.0198, 0.0237}, {0.0935, 0.0534, 0.0276, 0.0205, 0.0243}};
  const double* o = kOwn[kind == 3];
  const double x = std::clamp(side, 0.0, 1.0) * 4;
  const int i = std::min(3, int(x));
  return o[i] + (x - i) * (o[i + 1] - o[i]);
}

void PianoModel::foot(int kind, double strength) {
  const bool stamp = kind == 2 || kind == 4;
  static const double kDb = knob("PJ_FOOT_DB", -15), kSole = knob("PJ_FOOT_SOLE", 1);
  strength = std::clamp(strength, 0.0, 1.0);
  if (kDb <= -100 || strength <= 0) return;
  static const double kF[kFloorModes] = {62, 88, 128, 212, 365, 640, 1180}, kT60[kFloorModes] = {0.30, 0.26, 0.20, 0.13, 0.09, 0.06, 0.04};
  for (int k = 0; k < kFloorModes; ++k) {
    const double g = std::exp(-6.9078 / (kT60[k] * fs_));
    flC_[k] = float(g * std::cos(2 * kPi * kF[k] / fs_));
    flS_[k] = float(g * std::sin(2 * kPi * kF[k] / fs_));
  }
  const bool heel = kind == 4;
  // The roll: a slow drift to its own side, a new posture one stroke in six, flatter when pressed harder.
  static const double kRoll = knob("PJ_FOOT_ROLL", 1);
  double side = 0;
  if (!stamp) {
    if (footRng_.unit() < 1 / 6.0) roll_ = footRng_.unit();
    else roll_ += 0.35 * (0.45 - roll_) + 0.28 * footRng_.sym();
    roll_ = std::clamp(roll_, 0.0, 1.0);
    side = std::clamp(0.5 + kRoll * (roll_ - 0.5) * 1.6 - 0.35 * (strength - 0.4), 0.0, 1.0);
  }
  const double flat = 1 - side;
  clickD_ = float(std::exp(-1 / ((stamp ? 0.0025 : 0.0012 + 0.0038 * flat) * fs_)));
  clickHiA_ = float(1 - std::exp(-2 * kPi * (stamp ? 1200 : 500 + 1500 * side) / fs_));  // (what is taken off below)
  clickLoA_ = float(1 - std::exp(-2 * kPi * (stamp ? 3800 : 5000 - 1800 * side) / fs_));
  if (side > 0.2) {
    const double f = 1100 + 1500 * footRng_.unit(), g = std::exp(-6.9078 / ((0.010 + 0.012 * side) * fs_));
    soC_ = float(g * std::cos(2 * kPi * f / fs_));
    soS_ = float(g * std::sin(2 * kPi * f / fs_));
  }
  // (each kind's own loudness for a = 1: its loudest 30 ms, or a third of its peak)
  const double own = heel ? 0.26 : stamp ? 0.27 : lightOwn(kind, side);
  // (the piano's level over the last seconds, so that the foot is even; strength: 1.5 dB either way)
  const double a = std::sqrt(double(loud_)) * std::pow(10.0, (std::min(kDb, -6.0) + 3 * (strength - 0.5)) / 20) / own * (1 + 0.04 * footRng_.sym());
  const double gap = (stamp ? 0.007 : 0.0015 + 0.0125 * side) * (1 + 0.25 * footRng_.sym()), len = (heel ? 0.005 : stamp ? 0.011 : (kind == 3 ? 0.0035 : 0.0022) * (0.8 + 0.7 * side)) * (1 + 0.1 * footRng_.sym());
  for (int k = 0; k < (heel ? 1 : 2); ++k) {
    Contact& q = sole_[soleNext_];
    soleNext_ = (soleNext_ + 1) % 4;
    q.t = 0;
    q.at = k * gap;
    q.len = len;
    q.tap = !stamp;
    // (flat: both contacts hard and together; on its side: the edge light, the rest soft)
    const double ball = k ? 0.45 + 0.5 * flat : 0.35 + 0.65 * flat;
    q.force = a * (heel ? 0.75 : stamp ? (k ? 0.7 : 1.0) : ball * (kind == 3 ? 0.6 : 0.28) * (0.6 + 0.8 * flat));
    q.click = a * kSole * (heel ? 1.1 : stamp ? 0.9 : (k ? 0.15 + 0.6 * flat : 0.35 + 0.9 * flat));
    q.edge = !stamp && k == 0 ? a * kSole * 0.9 * std::max(0.0, side - 0.2) : 0;
  }
  footOn_ = true;
}

void PianoModel::breath(bool in, double secs, double strength) {
  static const double kDb = knob("PJ_BREATH_DB", -60);
  brIn_ = in;
  brLen_ = std::clamp(secs, 0.1, 4.0);
  brT_ = 0;
  // (a forte's level here, 0.16 rms; the noise's own level after its filters 0.12 (in), 0.06 (out))
  brAmp_ = std::clamp(strength, 0.0, 1.0) * 0.16 * std::pow(10.0, kDb / 20) / (in ? 0.12 : 0.06);
}

float PianoModel::breathSample() {
  const double u = brT_ / brLen_;
  brT_ += 1.0 / fs_;
  // (in: swelling to three quarters and cut off as the glottis closes; out: a quick start, sighing away)
  const double env = brIn_ ? (u < 0.75 ? std::sin(0.5 * kPi * u / 0.75) : std::cos(0.5 * kPi * (u - 0.75) / 0.25))
                           : std::min(1.0, u / 0.08) * (1 - u) * (1 - u);
  // (in: 700 Hz .. 4 kHz, opening as the flow rises; out: 250 Hz .. 1.6 kHz)
  const float hi = float(1 - std::exp(-2 * kPi * (brIn_ ? 1800 + 2200 * env : 900 + 700 * env) / fs_));
  const float lo = float(1 - std::exp(-2 * kPi * (brIn_ ? 700 : 250) / fs_));
  const float w = breathRng_.uniform();
  brHi_ += hi * (w - brHi_);
  brLo_[0] += lo * (brHi_ - brLo_[0]);
  return float(brAmp_ * env) * (brHi_ - brLo_[0]);
}

float PianoModel::footSample() {
  const double dt = 1.0 / fs_;
  float force = 0, light = 0;  // (the leg's; the toes')
  bool busy = false;
  for (Contact& q : sole_) {
    if (q.t > 1) continue;
    busy = true;
    const double u = (q.t - q.at) / q.len;
    if (u >= 0 && u < 1) (q.tap ? light : force) += float(q.force * 0.5 * (1 - std::cos(2 * kPi * u)) * dt / q.len);  // (a push of one impulse)
    // (the taps' highs 8 dB further down than the heel's: the owner, "still less"; PJ_FOOT_TAPHIGHS dB)
    static const float kTapHi = float(std::pow(10.0, knob("PJ_FOOT_TAPHIGHS", -8) / 20));
    if (q.t <= q.at && q.t + dt > q.at) { clickEnv_ += float(q.click) * (q.tap ? kTapHi : 1.0f); soRe_ += float(q.edge) * kTapHi; }
    q.t += dt;
    if (u >= 1) q.t = 2;
  }
  // (the toes move the boards under them, hardly the floor: the heel stands on it)
  static const float kToes[kFloorModes] = {0.02f, 0.05f, 0.15f, 0.6f, 1.0f, 0.7f, 0.5f};
  // (the highs 12 dB down, from 365 Hz on by steps: the owner; PJ_FOOT_HIGHS dB)
  static const float kHi = float(std::pow(10.0, knob("PJ_FOOT_HIGHS", -12) / 20));
  static const float kShare[kFloorModes] = {0.8f, 1.0f, 0.75f, 0.5f, 0.4f * std::pow(kHi, 0.35f), 0.35f * std::pow(kHi, 0.75f), 0.3f * kHi};
  float out = 0, e = 0;
  for (int k = 0; k < kFloorModes; ++k) {
    const float re = flRe_[k] + force + kToes[k] * light, im = flIm_[k];
    flRe_[k] = flC_[k] * re - flS_[k] * im;
    flIm_[k] = flS_[k] * re + flC_[k] * im;
    out += kShare[k] * flIm_[k];
    e += std::fabs(flRe_[k]) + std::fabs(flIm_[k]);
  }
  if (clickEnv_ > 1e-7f) {  // (the sole's scrape and slap: noise, 1.2 .. 3.8 kHz)
    const float w = clickEnv_ * footRng_.uniform();
    clickEnv_ *= clickD_;
    clickHi_ += clickHiA_ * (w - clickHi_);
    clickLo_ += clickLoA_ * ((w - clickHi_) - clickLo_);
    out += kHi * clickLo_;
  }
  if (std::fabs(soRe_) + std::fabs(soIm_) > 1e-9f) {
    const float re = soRe_, im = soIm_;
    soRe_ = soC_ * re - soS_ * im;
    soIm_ = soS_ * re + soC_ * im;
    out += kHi * soIm_;
  }
  if (!busy && e < 1e-8f && clickEnv_ <= 1e-7f) footOn_ = false;
  return out;
}

const float* PianoModel::takePart(int n, int j) {
  if (j < 0 || j >= int(part_.size())) return nullptr;
  std::vector<float>& p = part_[j];
  partOut_.assign(n, 0.0f);
  const int have = int(p.size()), m = std::min(n, have);
  std::copy(p.end() - m, p.end(), partOut_.end() - m);
  p.clear();
  return partOut_.data();
}

PianoPlayer::PianoPlayer(PianoModel& m) : Performer(m), m_(m) {
  // (PJ_PIANO_PEDAL: the sustain pedal held from the start: every string free, the most work.)
  if (knob("PJ_PIANO_PEDAL", 0) > 0) {
    pedalDown_ = true;  // (lifted before the first note: no knock)
    setHold(true);
  }
  if (dulcimer(m.instrument())) { lo_ = m.instrument().lo; hi_ = m.instrument().hi; }  // (G2 .. A6: src/bassinst.cc)
  if (knob("PJ_PIANO_STRIKELIMITS", 0) != 0 && std::strcmp(m.instrument().name, "grand-piano") == 0)
    for (int k = 0; k < m_.piano().keys(); ++k)
      std::fprintf(stderr, "limit %d len %.4f patch %.4f nmax %.2f\n", k + kLowest, m_.piano().length(k), m_.piano().hammerPatch(k),
                   2 * m_.piano().length(k) / m_.piano().hammerPatch(k));
}

int PianoPlayer::fold(int midi) const {  // (an instrument of a smaller compass: by octaves into it)
  while (midi < lo_) midi += 12;
  while (midi > hi_) midi -= 12;
  return midi;
}

// (top: the hammer's speed at velocity 127 and dynamics 0.5, m/s; above 5.35 the extra comes in from
// velocity ~89 up, quadratically, the rest of the curve as it was)
double PianoPlayer::hammerSpeed(double velocity, double dynamics, double top) {
  static const bool kPpReg = knob("PJ_PIANO_PPREG", 1) > 0;
  const double vc = std::clamp(velocity, 1.0, 127.0);
  const double v = vc / 127.0;
  const double extra = top != 5.35 ? (top - 5.35) * std::pow(std::clamp((v - 0.7) / 0.3, 0.0, 1.0), 2) : 0.0;
  // (PJ_PIANO_PPREG=1, OrchestraReview Keyboards #7: ease the soft-end let-off curve below v40 so
  // v20 -> v40 stays within ~11 dB rather than a 16-21 dB drop; exact match at v40 and v >= 40 identical)
  double base = 5.0 * fastPow(v, 1.7);
  if (kPpReg && vc < 40.0) {
    static const double kBase40 = 5.0 * std::pow(40.0 / 127.0, 1.7);
    base = kBase40 * fastPow(vc / 40.0, 1.05);
  }
  return (0.35 + base + extra) * (0.7 + 0.6 * std::clamp(dynamics, 0.0, 1.0));
}

void PianoPlayer::noteOn(int midi, int velocity) {
  if (midi >= 0 && midi < 128) held2_[midi] = true;
  midi = fold(midi);
  const int key = midi - kLowest;
  if (key < 0 || key >= m_.piano().keys()) return;
  articulate(midi, velocity, false);
  down_[key] = true;
  note_ = midi;
  blowing_ = true;
  m_.piano().damper(key, false);
  // (the concert grand's top hammer speed 7 m/s, PJ_PIANO_TOPSPEED: the owner 2026-12-02, "topspeed sounded nicer
  // with B -- with A they were less harmonic, less musical" (5.35); the other pianos as they were)
  static const double kTop = knob("PJ_PIANO_TOPSPEED", 7);
  // (PJ_PIANO_TREBLETRIM 1: with the treble-hammer knobs (fitted for TREBLEMH 0.5, TREBLECOL 3) the grand's
  // treble keys played by the stroke that gives each the A-weighted level it had before at that velocity:
  // a velocity row per key, as the velocity rows choose the piano's stroke (pianotrim_data.h))
  static const bool kTrebleTrim = knob("PJ_PIANO_TREBLETRIM", 1) != 0;
  const bool grand = std::strcmp(m_.instrument().name, "grand-piano") == 0;
  // (the upright's and the honky-tonk's: the grand's later work, uprightGrandWork; their top speed PJ_UP_TOPSPEED,
  // 6.8 m/s: the grand's 7 over the upright's shorter blow, 44 against 47 mm, as the square root of the distance
  // the hammer is thrown over; their treble keys by their own trim rows, PJ_UP_TREBLETRIM)
  static const bool kUpWork = knob("PJ_UP_GRANDWORK", 1) != 0;
  static const double kUpTop = knob("PJ_UP_TOPSPEED", 6.8);
  static const bool kUpTrim = knob("PJ_UP_TREBLETRIM", 1) != 0;
  const bool up = kUpWork && upright(m_.instrument()), honky = up && honkyTonk(m_.instrument());
  // (the bright piano with the grand's felt and treble hammers, PJ_BRIGHT_GRANDWORK: its keys by their own trim rows,
  // PJ_BRIGHT_GRANDTRIM, brighttrim_data.h, tools/pianotrim.py --bright)
  static const bool kBrightWork = knob("PJ_BRIGHT_GRANDWORK", 1) != 0, kBrightTrim = knob("PJ_BRIGHT_GRANDTRIM", 1) != 0;
  // (PJ_BRIGHTGRAND_GRANDVOICE=0 builds it without them, designOf: then without the rows)
  static const bool kBrightVoice = knob("PJ_BRIGHTGRAND_GRANDVOICE", 1) != 0;
  const bool brightTrim = kBrightVoice && kBrightWork && kBrightTrim && std::strcmp(m_.instrument().name, "bright-piano") == 0;
  // (PJ_PIANO_MIDTRIM 1: with the middle's harder hammers (PJ_PIANO_MIDHARD) the grand's keys B2 .. E5 played by the
  // stroke that keeps each its level; then, from F#4 up, by the treble's row as before)
  static const double kMidHard = knob("PJ_PIANO_MIDHARD", 1);
  static const bool kMidTrim = knob("PJ_PIANO_MIDTRIM", 1) != 0;
  // (the middle's attack, PJ_PIANO_MIDSTRIKE / _STRIKEMODE / _STRIKENOTE, _NAPGRADE, _MIDMH, _UNEVEN: the key's strike place
  // set for this blow, and each change's row first, then the rows above as before)
  double vWant = velocity;
  char strikeSrc = 0, strikeWhyNow = 0;  // (for the strike log: 'n' planned for the note, 'p' the piece's, 'k' the knob's, 'o' the grand's own)
  double strikeWant = 0;
  if (grand) {
    static const double kMidStrike = strikeMidOwn(), kGrade = knob("PJ_PIANO_NAPGRADE", 0);  // (held to PJ_PIANO_STRIKEMIN/MAX)
    static const double kMidMh = knob("PJ_PIANO_MIDMH", kPianoMidMhDefault), kUneven = knob("PJ_PIANO_UNEVEN", 1);
    static const bool kAttackTrim = knob("PJ_PIANO_ATTACKTRIM", 1) != 0;
    const int midi = key + kLowest;
    strikeSrc = strikeNext_ > 0 ? 'n' : gPieceStrike > 0 ? 'p' : 'o';
    strikeWhyNow = strikeNext_ > 0 ? strikeWhy_ : 0;
    if ((strikeNext_ > 0 || gPieceStrike > 0) && pianoMidStrikeShare(midi) > 0) {
      const double want = strikeNext_ > 0 ? strikeNext_ : gPieceStrike;
      if (want != strikeN_[key]) {
        m_.piano().setStrike(key, pianoMidStrikeAt(midi, gHammerPos > 0 ? gHammerPos : strikeOwnX(midi), want));
        strikeN_[key] = want;
      }
    } else if (strikeN_[key] > 0) {  // (a place planned for another note of this key is not this one's: the key's as built)
      const double own = gHammerPos > 0 ? gHammerPos : strikeOwnX(midi);
      m_.piano().setStrike(key, kMidStrike > 0 ? pianoMidStrikeAt(midi, own, kMidStrike) : own);
      strikeN_[key] = 0;
    }
    strikeNext_ = 0;
    // (the hammers round C4 heavier, PJ_PIANO_MIDADD: its row before all, fitted against the grand with every other row on;
    // PJ_PIANO_MIDADDTRIM 0: none)
    static const double kMidAdd = knob("PJ_PIANO_MIDADD", kPianoMidAddDefault);
    static const bool kMidAddTrim = knob("PJ_PIANO_MIDADDTRIM", 1) != 0;
    if (kMidAddTrim && kMidAdd != 0) vWant = pianoMidAddVelocity(midi, vWant, kMidAdd);
    // (the middle's harder core reached sooner, PJ_PIANO_MIDREACH: its row next, fitted against the grand with all its
    // other rows on, which then play what it gives; PJ_PIANO_REACHTRIM 0: none)
    static const double kReach = knob("PJ_PIANO_MIDREACH", kPianoMidReachDefault);
    static const bool kReachTrim = knob("PJ_PIANO_REACHTRIM", 1) != 0;
    if (kReachTrim && kReach != 1) vWant = pianoMidReachVelocity(midi, vWant, kReach);
    const double n = strikeN_[key] > 0 ? strikeN_[key] : kMidStrike;
    if (strikeSrc == 'o' && kMidStrike > 0) strikeSrc = knob("PJ_PIANO_MIDSTRIKE", 0) > 0 ? 'k' : 'r';
    if (pianoMidStrikeShare(midi) <= 0) strikeSrc = 'o';
    strikeWant = strikeSrc == 'o' ? 0 : n;
    // (the Steinway D's place, the key's own: its row against the flat 1/8, PJ_PIANO_TABLETRIM; a place the director
    // chose instead, by its rows against 1/8)
    static const bool kTableTrim = knob("PJ_PIANO_TABLETRIM", 1) != 0 && !explicitCommonStrike() && strikeTableOn();
    if (kTableTrim && strikeN_[key] <= 0 && (kMidStrike <= 0 || pianoMidStrikeShare(midi) <= 0))
      vWant = pianoTrimVelocityD(kPianoTableVel[key], vWant);
    if (kAttackTrim) {
      vWant = pianoStrikeTrimVelocity(midi, vWant, n);
      if (kGrade > 1) {  // (the rows for the one layer's stiffness in the middle and the deepest; between, a blend)
        static const double kCentre = knob("PJ_PIANO_NAPCENTRE", 0.5);
        const double t = std::log(kGrade) / std::log(kPianoNapGradeFit), c = std::clamp(2 * kCentre - 1, 0.0, 1.0);
        const double a = pianoAttackRowVelocity(kPianoNapGradeVel, midi, vWant, t), b = pianoAttackRowVelocity(kPianoNapGrade1Vel, midi, vWant, t);
        vWant = a + c * (b - a);
      }
      if (kMidMh != 1) vWant = pianoAttackRowVelocity(kPianoMidMhVel, midi, vWant, std::log(kMidMh) / std::log(kPianoMidMhFit));
      if (kUneven > 0) vWant = pianoAttackRowVelocity(kPianoUnevenVel, midi, vWant, kUneven / kPianoUnevenFit);
      // (the key's row by its s; the row itself, fitted at s = 1 and 2, has the key's in-from-A#2 share in it)
      const double kMidCore = midCoreAt(midi) / std::max(1e-9, midi <= 69 ? pianoMidHardShare(midi) : 1.0);
      if (kMidCore > 0) {  // (the firm core's rows: s = 1 and 2, between linearly; under 1 the first by its share)
        if (kMidCore <= 1) {
          vWant = pianoMidCoreRowVelocity(kPianoMidCoreVel, midi, vWant, kMidCore);
        } else {
          const double a = pianoMidCoreRowVelocity(kPianoMidCoreVel, midi, vWant, 1), b = pianoMidCoreRowVelocity(kPianoMidCore2Vel, midi, vWant, 1);
          vWant = a + std::min(kMidCore - 1, 1.0) * (b - a);
        }
      }
    }
  }
  // (the upright's harder middle, PJ_UP_MIDHARD: its own rows, PJ_UP_MIDTRIM; then its treble rows as before)
  static const double kUpMidHard = knob("PJ_UP_MIDHARD", 1);
  static const bool kUpMidTrim = knob("PJ_UP_MIDTRIM", 1) != 0;
  const double vMid = kMidTrim && (grand || brightTrim) ? pianoMidTrimVelocity(key + kLowest, vWant, kMidHard)
                      : kUpMidTrim && up && !honky ? pianoMidTrimVelocityRows(kUprightMidVel1, kUprightMidVel2, key + kLowest, vWant, kUpMidHard)
                                                   : vWant;
  // Gate treble velocity-compensation tables on the treble physics knobs they compensate so ablating
  // *_TREBLEMH=1 *_TREBLECOL=0 does not leave unmatched treble velocity warps active.
  const bool grandTreblePhys = knob("PJ_PIANO_TREBLEMH", 0.5) != 1.0 || knob("PJ_PIANO_TREBLECOL", 3.0) != 0.0;
  const bool upTreblePhys = knob("PJ_UP_TREBLEMH", 0.5) != 1.0 || (honky ? knob("PJ_HONKY_TREBLECOL", 0.0) : knob("PJ_UP_TREBLECOL", 3.0)) != 0.0;
  const float* const row = kTrebleTrim && grand && grandTreblePhys ? kPianoTrebleVel[key]
                           : brightTrim && grandTreblePhys         ? kBrightTrebleVel[key]
                           : kUpTrim && up && upTreblePhys         ? (honky ? kHonkyTrebleVel[key] : kUprightTrebleVel[key])
                                                                   : nullptr;
  const double played = row ? pianoTrimVelocityD(row, vMid) : vMid;
  // (the bright piano's semi-concert grand action thrown by the same hand: the grand's top speed, PJ_BRIGHT_TOPSPEED, 7 m/s
  // since 2026-12-06; 5.35: as before. Its rows (brighttrim_data.h) choose the stroke below it, as the grand's do.)
  static const double kBrightTop = knob("PJ_BRIGHT_TOPSPEED", 7);
  const bool bright = std::strcmp(m_.instrument().name, "bright-piano") == 0;
  double hs = hammerSpeed(played, dyn_, grand ? kTop : up ? kUpTop : bright ? kBrightTop : 5.35);
  // (PJ_PIANO_TREBLE_EVEN=1, OrchestraReview Keyboards #6: smooth the grand's C6->D#6 step and
  // top-2.5-octave roll-off (D#6..C8) and the upright's 13 dB F#6->A6 drop without touching A0..C6;
  // 0: restores prior hammerSpeed bit-for-bit.)
  static const bool kTrebleEven = knob("PJ_PIANO_TREBLE_EVEN", 1) > 0;
  if (kTrebleEven) {
    if (grand && midi > 84) {
      const double u = std::clamp((midi - 84) / 24.0, 0.0, 1.0);
      const double dip = 0.16 * std::exp(-0.5 * std::pow((midi - 87.5) / 2.0, 2));
      hs = std::min(1.15 * kTop, hs * (1.0 + 0.42 * u + dip));
    } else if (up && !honky && midi > 90) {
      const double u = std::clamp((midi - 90) / 3.0, 0.0, 1.0);
      const double v = std::clamp((midi - 93) / 15.0, 0.0, 1.0);
      hs = std::min(1.18 * kUpTop, hs * (1.0 + 0.55 * u * u * (3 - 2 * u) + 0.18 * v));
    }
  }
  if (strikeSrc)
    logStrike({midi, velocity, float(played), float(m_.piano().strikeAt(key)), float(strikeWant), float(pianoMidStrikeShare(midi)), strikeSrc, strikeWhyNow});
  m_.piano().strike(key, hs * (1 - 0.25 * nearer_));
  m_.actionKnock(key, hs * (1 - 0.25 * nearer_));
  // The hammered dulcimer's tremolo (PJ_DULCIMER_ROLL, 1): a note the director says sounds 1 s or more (kCueOwnLen)
  // is sustained by the two hammers in turn, 9 strokes a second at G2 to 12 at A6, each a little lighter than the
  // first; a phrase's last note's tremolo slowing out (a cadence), its last stroke left to ring (src/roll.h).
  if (dulcimer(m_.instrument())) {
    static const bool kRoll = knob("PJ_DULCIMER_ROLL", 1) > 0, kEnd = knob("PJ_BAR_ROLL_END", 1) > 0;
    const double len = cued_ ? double(cue_.v[kCueOwnLen]) : 0;
    if (kRoll && len >= 1.0) {
      if (!roll2_.joins(t_)) rollVel_ = 0;
      const double u = std::clamp((midi - 43) / 50.0, 0.0, 1.0);
      roll2_.begin(t_, key, len, 9 + 3 * u, kEnd && cue_.v[kCuePhraseEnd] > 0.5f);
      rollVel_ = std::max(rollVel_, played);
    } else {
      roll2_.stop();
    }
  }
}

void PianoPlayer::softPedal(int cc) {
  const double d = std::clamp(cc, 0, 127) / 127.0;
  if (upright(m_.instrument())) nearer_ = d;
  else m_.piano().setUnaCorda(d);
}

void PianoPlayer::setMute(double x) {
  static const bool kMuteUna = knob("PJ_PIANO_MUTE_UNA", 1) > 0;
  if (kMuteUna) softPedal(int(std::lround(std::clamp(x, 0.0, 1.0) * 127)));
}

void PianoPlayer::noteOff(int midi) {
  if (midi >= 0 && midi < 128) held2_[midi] = false;
  midi = fold(midi);
  const int key = midi - kLowest;
  if (key < 0 || key >= m_.piano().keys()) return;
  for (int n = midi % 12; n < 128; n += 12)  // (another note on the same key still held: the key stays down)
    if (held2_[n] && fold(n) == midi) return;
  down_[key] = false;
  roll2_.release(key);
  if (!hold_ && !sost_[key]) m_.piano().damper(key, true);
}

// (the sostenuto lifts nothing itself: it only keeps the dampers of the keys down as it goes down from falling when
// those keys come up. A caught key's damper is lifted by the key (damper(), fully); the half pedal's rail
// (damperCarry, by damperHeight) still carries the rest, and a caught damper let go lands on it as any other.)
void PianoPlayer::sostenuto(int cc) {
  static const bool kOn = knob("PJ_PIANO_SOSTENUTO", 1) != 0;
  if (!kOn) return;
  const bool d = cc >= 64;
  if (d == sostDown_) return;
  sostDown_ = d;
  for (int k = 0; k < m_.piano().keys(); ++k) {
    // (caught: every damper that is up as it goes down, the held keys' and, with the sustain pedal down, all of them, as a
    // grand's rail does under the dampers' tabs)
    if (d) { sost_[k] = down_[k] || hold_; continue; }
    if (sost_[k] && !down_[k] && !hold_) m_.piano().damper(k, true);
    sost_[k] = false;
  }
}

void PianoPlayer::setHold(bool h) {
  if (h != held_) {
    static const bool kPedalLog = knob("PJ_PIANO_PEDAL_LOG", 0) > 0;
    if (kPedalLog) sayAt(t_ + SongClock::get().start, std::string(m_.instrument().name) + ": sustain pedal " + (h ? "down" : "up"));
    held_ = h;
  }
  hold_ = h;
  static const double kLast = knob("PJ_PIANO_LASTPEDAL", 1.5);
  const bool last = lastUp_ && !h && pedalDown_ && kLast > 0;
  if (!h) lastUp_ = false;
  if (last) nextSpeed_ = 0.01;  // (the rail comes down without a knock)
  const double speed = pedalMoved(h);
  for (int k = 0; k < m_.piano().keys(); ++k)
    if (h) m_.piano().damper(k, false);
    else if (!down_[k] && !sost_[k]) {
      m_.piano().damper(k, true, speed, m_.piano().design().pedalUp * landLoud_);
      if (last) m_.piano().softLand(k, kLast);
    }
}

const PianoPlayer::HalfPedal& PianoPlayer::halfPedal() {
  static const HalfPedal kLaw = [] {
    const HalfPedal l{knob("PJ_PIANO_HALFLO", 38), knob("PJ_PIANO_HALFHI", 76)};
    if (l.lo >= 0 && l.lo < l.hi && l.hi <= 127) return l;
    std::fprintf(stderr, "PJ_PIANO_HALFLO=%g, PJ_PIANO_HALFHI=%g: not 0 <= LO < HI <= 127: 38 and 76 used\n", l.lo, l.hi);
    return HalfPedal{38, 76};
  }();
  return kLaw;
}

// The pedal's speed. Its controller moving through the values between (a continuous pedal
// sensor): the foot's speed, from how far it moved since the last value, over the 6 mm the
// pedal lifts the dampers by; never more than they fall by themselves (~0.3 m/s: 5 mm under
// their weight, the underlevers' inertia with them). Only on and off (0 and 127, as most files
// and keyboards send): a release as a pianist's foot lets the pedal up, 0.15 m/s at the
// dampers (the pedal's 10 mm in some 40 ms), each its own (x 0.75 .. 1.25, seeded).
void PianoPlayer::sustainPedal(int cc) {
  cc = std::clamp(cc, 0, 127);
  nextSpeed_ = -1;
  // Half pedal: between kLo and kHi (30 % and 60 % of the travel) the dampers stay down, the rail carrying
  // more of their weight as the pedal goes down (Piano::damperCarry); all lifted from kHi. On since the owner
  // heard it, 2026-12-02 ("cheaper half pedaling ok": its contact every 3rd sample, on the modes under 7 kHz);
  // PJ_PIANO_HALFPEDAL=0: the pedal a switch at 64, as before. (The dampers then meet the strings at kHi: the
  // foot's speed is taken there, and they land as lightly as the rail still holds them.)
  static const bool kHalf = knob("PJ_PIANO_HALFPEDAL", 1) != 0;
  const HalfPedal& law = halfPedal();
  const double up = kHalf ? law.hi : 64;
  if ((cc >= up) != pedalDown_) {
    const bool between = (cc > 0 && cc < 127) || (pedalCC_ > 0 && pedalCC_ < 127);
    const double dt = now_ - pedalT_;
    if (between && pedalT_ >= 0 && dt > 0 && dt < 0.25)
      nextSpeed_ = std::min(0.3, std::abs(pedalCC_ - cc) / 127.0 / std::max(dt, 1e-3) * 0.006);
    // (an on/off release the player planned: its speed, when the controller gave none)
    if (nextSpeed_ < 0 && cc < up && plannedUp_ > 0) nextSpeed_ = plannedUp_;
  }
  if (cc < up) plannedUp_ = -1;
  pedalCC_ = cc;
  pedalT_ = now_;
  if (kHalf) {
    const double carry = law.carry(cc);
    landLoud_ = 1 - carry;
    setHold(law.lifted(cc));
    landLoud_ = 1;
    m_.piano().damperCarry(carry);
    return;
  }
  setHold(cc >= 64);
}

// The pedal pressed or let go (or neither: -1): the rail's knock (piano.h's pedal()), and the
// speed the dampers of the keys not held fall back onto their strings at.
double PianoPlayer::pedalMoved(bool h) {
  if (h == pedalDown_) return -1;
  pedalDown_ = h;
  double speed = nextSpeed_;
  nextSpeed_ = -1;
  if (speed <= 0) {
    speed = 0.15 * (0.75 + 0.5 * pedalRng_.unit());
  }
  m_.piano().pedal(h, speed);
  return speed;
}

void PianoPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    t_ += m / fs_;
    tick(m / fs_);
    if (roll2_.active()) {  // (the dulcimer's tremolo: its strokes due, x0.8 of the first's hammer speed, the line's level now)
      int from, to;
      double scale;
      static const bool kLog = std::getenv("PJ_ROLL_LOG") != nullptr;  // (each stroke, for the tests)
      while (roll2_.due(t_, rollRng_, &from, &to, &scale))
        for (int k = from; k < to; ++k) {
          const int key = roll2_.keys()[k];
          if (!down_[key]) continue;
          // Expression/breath swells hammered-dulcimer tremolo rolls (PJ_DULCIMER_ROLLEXPR=1; 0: dyn_ only).
          static const bool kRollExpr = knob("PJ_DULCIMER_ROLLEXPR", 1) > 0;
          const double rollDyn = std::clamp(dyn_ + (kRollExpr ? breathCtl_ : 0.0), 0.0, 1.0);
          const double hs = 0.8 * scale * hammerSpeed(rollVel_, rollDyn);
          m_.piano().strike(key, hs);
          m_.actionKnock(key, hs);
          if (kLog) std::fprintf(stderr, "dulcimerstroke %.4f key %d roll\n", t_, key + kLowest);
        }
    }
    m_.piano().setVoicing(fastPow(4.0, brightness_ - 1) * hardness_);
    m_.process(out + i, m);
  }
  blowing_ = !m_.piano().asleep();
}

}  // namespace pajupilli
