#include "accordion.h"
#include "songclock.h"
#include "director.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <cstring>
#include <map>
#include <utility>
#include <mutex>

#include "knob.h"
#include "rng.h"
#include "plate.h"
#include "detune.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

bool accordionInstrument(const Instrument& inst) {
  return std::strcmp(inst.name, "accordion") == 0 || std::strcmp(inst.name, "bandoneon") == 0;
}

namespace {

constexpr double kRho = 1.2;

// A reed of the instrument at hz: the accordion's steel on aluminium; the
// bandoneón's steel on zinc, the plates thicker and nailed (less of the
// wax's damping: a quicker start). The bandoneón's tongues are also voiced
// stiffer (a closing pressure of 2.5 kPa against the accordion's 1.5): the
// tango's fortissimo pushes the bellows to ~2.2 kPa, and a tongue held at
// 1.5 kPa is then pressed into its thicker plate's slot and stops (the keys
// above ~G#6 fell silent at velocity 127, the ones below swung about a new
// centre, their pitch ~10-20 c off); at 2.5 kPa every reed speaks to the top
// of the arm's range and its pitch falls only ~8 c (C2) to ~1 c (C7) from
// pianissimo to fortissimo, half the accordion reed's fall.
FreeReedBuild buildFor(double hz, bool bandoneon) {
  FreeReedBuild b = accordionReed(hz);
  if (bandoneon) {
    b.plate *= 1.3;
    b.q *= 1.25;
    b.closeP = 2500;
  } else {
    // (PJ_ACC_BRIGHT_P: raise accordion closeP from 1.5 to 2.4 kPa so fortissimo bellows (2.2-2.4 kPa)
    // do not press the reed tongue into choke-darkening; 0: 1.5 kPa as before.)
    static const bool kBrightP = knob("PJ_ACC_BRIGHT_P", 1) > 0;
    if (kBrightP) b.closeP = knob("PJ_ACC_CLOSEP", 2400);
    // The accordion's treble tongues stiffer with their pitch from ~1 kHz (a tongue's closing pressure goes as
    // (thickness / length)^3, and the short ones keep their steel's thickness), as the square root: x1.45 at
    // C7, x2 at C8. At the common 1.5 kPa the arm's fortissimo (2.2 kPa at velocity 127) pressed them into the
    // slot: from C7 up the musette's outer reeds stopped, from ~E7 every reed (silent; at 120 from ~A7); now
    // every key to C8 speaks at 127 (-20.5 .. -21.1 dB rms dry, C7..C8) and still at 20. (As the pitch itself,
    // x2 at 2 kHz, the top four keys no longer spoke at 20; x^0.7 C8 not.) (PJ_ACC_TOPSTIFF, the knee in Hz;
    // 0: as before; PJ_ACC_TOPSTIFFEXP.)
    static const double kKnee = knob("PJ_ACC_TOPSTIFF", 1000);
    static const double kExp = knob("PJ_ACC_TOPSTIFFEXP", 0.5);
    if (kKnee > 0 && hz > kKnee) b.closeP *= std::pow(hz / kKnee, kExp);
  }
  return b;
}

// The reed's speaking pitch at a mezzo-forte supply: the zero crossings of
// the tip's swing after it has settled.
double speakingHz(FreeReed r, double fs, double supply) {
  r.reset();
  const double hz = r.hz();
  const int warm = int(std::max(0.25, 30 / hz) * fs), len = int(std::max(0.15, 20 / hz) * fs);
  double mean = 0;
  for (int n = 0; n < warm; ++n) {
    r.sample(supply * std::min(1.0, n / (0.01 * fs)), 1e5);
    if (n >= warm - int(fs / hz) * 4) mean += r.tip();
  }
  mean /= int(fs / hz) * 4;
  double prev = r.tip() - mean, first = -1, last = 0;
  int count = 0;
  for (int n = 1; n < len; ++n) {
    r.sample(supply, 1e5);
    const double y = r.tip() - mean;
    if (prev < 0 && y >= 0) {
      const double t = n - 1 + prev / (prev - y);
      if (first < 0) first = t;
      last = t;
      ++count;
    }
    prev = y;
  }
  return count > 2 ? (count - 1) * fs / (last - first) : 0;
}

// The tuner's scraping, as a table by pitch (MIDI 12 .. 120): the ratio that
// brings each reed to its pitch at mezzo-forte. The reed's own pitch is a
// little above its sounding one (the duct's air and the pressure pull it
// down, ~25 c); measured once per instrument, interpolated between semitones.
// The bandoneón is tuned at ~1 kPa, the middle of tango's playing (velocity
// ~80): its 8' and 4' are a pure octave there, and drift apart by under
// ~1.3 c from pianissimo to fortissimo (beats of under ~0.5 Hz); tuned at
// 600 Pa they were ~1 c apart at velocity 96, the highest keys beating at
// ~1 Hz.
struct TuneTable {
  double r[121] = {};
  // Returns how many reeds did not speak in the tuner's window (their ratio left as it was: not to be kept on disk).
  int build(double fs, bool bandoneon) {
    int failed = 0;
    for (int m = 12; m <= 120; ++m) {
      const double hz = 440 * std::exp2((m - 69) / 12.0);
      FreeReed reed;
      reed.setup(fs, buildFor(hz, bandoneon));
      double ratio = 1;
      // (the accordion's reeds tuned at 800 Pa, velocity ~71 by the arm's map, the middle of what files play
      // (64-100): their pitch falls with the pressure, C2 ~15 c from velocity 40 to 115, and tuned at 600 Pa
      // (velocity ~55) every ordinary note was flat, C2 -7 c at velocity 90; PJ_ACC_TUNEPA=600: as before.
      // The bandoneon's at 1000 Pa, velocity ~84.)
      static const double kTuneP = knob("PJ_ACC_TUNEPA", 800);  // (also the ear's, AccordionModel)
      for (int it = 0; it < 2; ++it) {
        const double got = speakingHz(reed, fs, bandoneon ? 1000 : kTuneP);
        if (got > 0) {
          ratio *= hz / got;
        } else if (it == 1) {
          ++failed;
          std::fprintf(stderr, "accordion: the %s reed of key %d (%.1f Hz) did not speak at the tuner's %g Pa, left untuned\n",
                       bandoneon ? "bandoneon's" : "accordion's", m, hz, bandoneon ? 1000 : kTuneP);
        }
        reed.tune(ratio);
      }
      r[m] = ratio;
    }
    return failed;
  }
  double at(double hz) const {
    const double m = std::clamp(69 + 12 * std::log2(hz / 440), 12.0, 119.999);
    const int i = int(m);
    return r[i] + (r[i + 1] - r[i]) * (m - i);
  }
};

const TuneTable& tuneTable(double fs, bool bandoneon) {
  // (one table for each rate and kind, as the disk cache's key has it: a second rate in the same process builds its own)
  static std::mutex mu;
  static std::map<std::pair<double, bool>, TuneTable> tables;
  std::lock_guard<std::mutex> lock(mu);
  const auto at = tables.find({fs, bandoneon});
  if (at != tables.end()) return at->second;
  TuneTable& tt = tables[{fs, bandoneon}];
  // (kept for the next run, src/plate.h's build cache: the table is 109 reeds each blown and timed twice, 0.6-0.9 s
  // of every start; keyed on this binary, the rate and every knob set)
  char head[64];
  std::snprintf(head, sizeof head, "%a %d\n", fs, int(bandoneon));
  const std::string key = head + knobsKey();
  std::string blob;
  if (loadBuildCache("accordiontune", key, &blob) && blob.size() == sizeof tt.r) {
    std::memcpy(tt.r, blob.data(), sizeof tt.r);
  } else if (tt.build(fs, bandoneon) == 0) {  // (a table with a reed that did not speak is not kept: measured again next run)
    storeBuildCache("accordiontune", key, std::string(reinterpret_cast<const char*>(tt.r), sizeof tt.r));
  }
  return tt;
}

std::string& nextRegister() {
  static std::string r;
  return r;
}

// Stradella left hand (OrchestraReview Keyboards #12):
// PJ_ACC_STRADELLA unset, empty or "auto" (mode 1): engages on accordion oom-pah accompaniment (bass < C3 + chords
// in C3..E4),
// PJ_ACC_STRADELLA="1", "on", "true" or "always" (mode 2): always active for bass < C3 and chords < C4,
// PJ_ACC_STRADELLA="0", "off" or "false" (mode 0): off, plain 16'+8' bass as before.
// Any other value: a warning, and auto.
int stradellaMode() {
  static const int mode = [] {
    const char* e = std::getenv("PJ_ACC_STRADELLA");
    if (!e || !*e || std::strcmp(e, "auto") == 0) return 1;
    if (std::strcmp(e, "0") == 0 || std::strcmp(e, "off") == 0 || std::strcmp(e, "false") == 0) return 0;
    if (std::strcmp(e, "1") == 0 || std::strcmp(e, "on") == 0 || std::strcmp(e, "true") == 0 || std::strcmp(e, "always") == 0) return 2;
    std::fprintf(stderr, "PJ_ACC_STRADELLA=%s not understood (auto, 0/off/false, 1/on/true/always): auto\n", e);
    return 1;
  }();
  return mode;
}

}  // namespace

void accordionNextRegister(const char* reg) { nextRegister() = reg ? reg : ""; }

AccordionModel::AccordionModel(const Instrument& inst)
    : Tube(inst), bandoneon_(std::strcmp(inst.name, "bandoneon") == 0), fs2_(2 * inst.fs) {
  const TuneTable& tt = tuneTable(fs2_, bandoneon_);
  // The musette: the two outer 8' sets this many beats a second apart from
  // the middle at A4, rising slowly with the pitch (tuned in beats, not
  // cents: the low notes wider in cents, ~25 c at most).
  const double beat = knob("PJ_ACC_BEAT", 3.5) * detuneAll();
  // The right hand's register (accordionNextRegister, PJ_ACC_REG): the musette, or dry (the 8' in the cassotto and
  // a 4' outside it, tuned to it by ear: no beating).
  {
    const char* env = std::getenv("PJ_ACC_REG");
    const std::string reg = env ? env : nextRegister();
    dry_ = !bandoneon_ && reg == "dry";
  }
  // (PJ_ACC_STREAMSEED=1, OrchestraReview Round 2 #8: route reed scatter through streamSeed; 0: bare 0x5eed1234u)
  static const bool kAccSeed = knob("PJ_ACC_STREAMSEED", 1) > 0;
  Rng rng(kAccSeed ? streamSeed(Stream::kAccordionReed) : uint64_t(0x5eed1234u));
  auto urand = [&rng] { return rng.sym(); };
  // The octave pairs (the bandoneón's 8' + 4', the accordion's bass 16' + 8', its dry 8' + 4') tuned as built, by
  // ear: the table's ratio is a nominal reed's, and each tongue's own set and clearance (the scatter below) moved
  // its speaking pitch by up to ~1 c, so that the bandoneón's 4' stood ~0.8 c from the octave of its 8' everywhere
  // (E5: 0.6 Hz beats, a 5.8 dB swell over the held note at 90). The lower set scraped to its pitch as it speaks
  // at the tuning pressure (within the tuner's ~1 c of the fork, as before), the other to its octave by the beats,
  // within ~0.1 a second (PJ_ACC_EARBEAT): E5's beat 0.6 -> ~0.2 Hz, C4's 0.8 -> 0.2, A5's 0.15. What is left is
  // the reeds' own: an 8' and a 4' fall apart with the pressure, ~0.3-0.7 c from pianissimo to fortissimo
  // (PJ_ACC_EARTUNE / PJ_BN_EARTUNE; 0: the table alone, as before).
  static const bool kEarBn = knob("PJ_BN_EARTUNE", 1) > 0, kEarAcc = knob("PJ_ACC_EARTUNE", 1) > 0;
  const bool ear = bandoneon_ ? kEarBn : kEarAcc;
  static const double kBeatEar = knob("PJ_ACC_EARBEAT", 0.1);
  static const double kTuneP = knob("PJ_ACC_TUNEPA", 800);
  const double tuneP = bandoneon_ ? 1000 : kTuneP;
  // (every instrument of a kind and register is built from the same draws: tuned once, the ratios kept)
  static std::mutex earMu;
  static std::vector<double> earKept[3];
  static double earFs[3] = {};
  const int kind = bandoneon_ ? 0 : dry_ ? 2 : 1;
  std::unique_lock<std::mutex> earLock(earMu, std::defer_lock);
  if (ear) {
    earLock.lock();
    if (earFs[kind] != fs2_) earKept[kind].clear(), earFs[kind] = fs2_;
  }
  // (and kept for the next run, src/plate.h's build cache: the bandoneon's pairs took 0.4 s of every start)
  bool earNew = false, earFailed = false;
  std::string earKey;
  if (ear) {
    char head[64];
    std::snprintf(head, sizeof head, "%a %d\n", fs2_, kind);
    earKey = head + knobsKey();
    std::string blob;
    if (earKept[kind].empty() && loadBuildCache("accordionear", earKey, &blob)) {
      BlobIn in{blob};
      in.get(earKept[kind]);
      if (!in.ok) earKept[kind].clear();
    }
  }
  keys_.resize(kHi - kLo + 1);
  for (int m = kLo; m <= kHi; ++m) {
    Key& k = keys_[m - kLo];
    const double hz = tunedHz(m);
    struct Set { double hz; bool cass; };
    std::vector<Set> sets;
    bool pair = false;  // (sets 0 and 1 an octave pair)
    if (bandoneon_) {
      sets.push_back({hz, false});
      if (m + 12 <= kHi) sets.push_back({2 * hz, false});  // (the 4' to the top: its highest reeds C8, 2026-12-03; was to key 105, the top three keys without it)
      pair = true;
    } else if (m < 48) {  // the bass: 16' + 8', both in the cassotto
      sets.push_back({hz, true});
      sets.push_back(m - 12 >= 28 ? Set{hz / 2, true} : Set{2 * hz, true});
      pair = true;
    } else if (dry_) {  // dry: the 8' in the cassotto, a 4' outside it (to C8's reed, as the bandoneón's)
      sets.push_back({hz, true});
      if (m + 12 <= kHi) sets.push_back({2 * hz, false});
      pair = true;
    } else {  // the musette: 8' in tune (the cassotto), one flat, one sharp
      const double c = std::min(25.0, apartCents(Apart::kBeats, beat, hz));
      sets.push_back({hz, true});
      if (c > 0.05) {
        sets.push_back({hz * centsRatio(-c), false});
        sets.push_back({hz * centsRatio(c), false});
      }
    }
    double first[2] = {};  // (each direction's set 0 reed as tuned)
    double firstSet[2] = {}, firstClear[2] = {};
    // Accordion musette pressure-tracking stability (PJ_ACC_MUSETTE_EVEN=1, OrchestraReview
    // Keyboards p.1877): keep the flat/sharp musette outer reeds matched in tongue set/clearance
    // to the centre reed (+-1 % vs +-5/10 %) so the tuner's beat rate stays steady from p to ff.
    static const bool kMusEven = knob("PJ_ACC_MUSETTE_EVEN", 1) > 0;
    const bool musette = !bandoneon_ && !dry_ && m >= 48 && sets.size() == 3;
    for (size_t si = 0; si < sets.size(); ++si)
      for (int dir = 0; dir < 2; ++dir) {
        const Set& s = sets[si];
        // Each reed its own: the tuner's last scrape within ~1 c, the set and the plate a little different. (The
        // bandoneón's 4' by ear to its 8', a pure octave: research/free_reeds.md §4, "no beating when well tuned".)
        const bool upper = pair && si == 1;
        const double oct = upper ? sets[1].hz / sets[0].hz : 1;
        const double hzR = upper && bandoneon_ ? first[dir] * oct * (ear ? 1.0 : std::exp2(0.2 * urand() / 1200))
                         : upper && ear ? first[dir] * oct
                                        : s.hz * std::exp2(1.0 * urand() / 1200);
        if (si == 0) first[dir] = hzR;
        FreeReedBuild b = buildFor(hzR, bandoneon_);
        if (kMusEven && musette && si > 0) {
          b.set = firstSet[dir] * (1 + 0.01 * urand());
          b.clear = firstClear[dir] * (1 + 0.015 * urand());
        } else {
          b.set *= 1 + 0.05 * urand();
          b.clear *= 1 + 0.1 * urand();
        }
        if (si == 0) { firstSet[dir] = b.set; firstClear[dir] = b.clear; }
        FreeReed r;
        r.setup(fs2_, b);
        r.tune(tt.at(hzR));
        if (ear && pair) {
          // (the octave's beat at the higher reed's fundamental: the 4' a little off 2 x the 8', the 16' off half)
          const double want = !upper ? hzR : oct > 1 ? first[dir] * oct + kBeatEar * urand() : (first[dir] + kBeatEar * urand()) * oct;
          std::vector<double>& kept = earKept[kind];
          const size_t at = (m - kLo) * 8 + si * 2 + dir;
          if (kept.size() <= at) kept.resize(at + 1, 0);
          if (kept[at] == 0) {
            const double got = speakingHz(r, fs2_, tuneP);
            kept[at] = got > 0 ? r.ratio() * want / got : r.ratio();
            if (got <= 0) {  // (not kept on disk as if it were tuned: measured again next run)
              earFailed = true;
              std::fprintf(stderr, "accordion: a reed of key %d (%.1f Hz) did not speak for the tuner's ear, left at the table's pitch\n", m, hzR);
            }
            earNew = true;
          }
          r.tune(kept[at]);
          if (si == 0) first[dir] = want;
        }
        k.reeds.push_back(r);
        k.group.push_back(s.cass ? 1 : 0);
      }
    k.pan = m < 48 && !bandoneon_ ? -0.5f : bandoneon_ ? float(std::clamp((m - 66) / 30.0, -0.5, 0.5)) : 0.3f;
  }
  if (earNew && !earFailed) {
    BlobOut o;
    o.put(earKept[kind]);
    storeBuildCache("accordionear", earKey, o.s);
  }
  // Stradella left hand (OrchestraReview Keyboards #12): 12 narrow-octave three-reed chord buttons folded into
  // F3..E4 (MIDI 53..64: 8' cassotto + 8' outside + 4' outside, pan -0.5) and 12 bass/counterbass octave punch
  // reeds (4' in cassotto, C3..B3, pan -0.5) coupled to bass keys < C3. Built after the manual keys so the
  // existing keys' RNG and ear cache stay untouched when PJ_ACC_STRADELLA=0.
  stradella_ = !bandoneon_ && stradellaMode() > 0;
  if (stradella_) {
    keys_.resize(kBaseKeys + 24);
    for (int pc = 0; pc < 12; ++pc) {
      // Narrow-octave Stradella chord button: fold pitch class into F3..E4 (53..64), three reeds (8'+8'+4').
      const int chordMidi = 53 + ((pc - 5 + 12) % 12);
      const double chz = tunedHz(chordMidi);
      Key& ck = keys_[kStradChord0 + pc];
      const struct { double hz; bool cass; } csets[3] = {
          {chz, true}, {chz * centsRatio(0.6), false}, {2 * chz, false}};
      for (const auto& s : csets)
        for (int dir = 0; dir < 2; ++dir) {
          FreeReedBuild b = buildFor(s.hz, false);
          b.set *= 1 + 0.04 * urand();
          b.clear *= 1 + 0.08 * urand();
          FreeReed r;
          r.setup(fs2_, b);
          r.tune(tt.at(s.hz));
          ck.reeds.push_back(r);
          ck.group.push_back(s.cass ? 1 : 0);
        }
      ck.pan = -0.5f;
      ck.voice = 0.72f;
      // Stradella bass counterbass/octave punch reed (4' in cassotto, C3..B3): adds bite to the 16'+8' fundamental.
      const int bassMidi = 48 + pc;
      const double bhz = tunedHz(bassMidi);
      Key& bk = keys_[kStradBass0 + pc];
      for (int dir = 0; dir < 2; ++dir) {
        FreeReedBuild b = buildFor(bhz, false);
        b.set *= 1 + 0.04 * urand();
        b.clear *= 1 + 0.08 * urand();
        FreeReed r;
        r.setup(fs2_, b);
        r.tune(tt.at(bhz));
        bk.reeds.push_back(r);
        bk.group.push_back(1);
      }
      bk.pan = -0.5f;
      bk.voice = 0.55f;
    }
  }
  // The radiation (research/free_reeds.md §3.2): the cassotto lowers the
  // highs (two poles at ~1.4 kHz), the grille and the box the very top; on
  // the pull the reeds sound into the bellows, a little duller. The
  // bandoneón has no cassotto, but every reed of it sounds into a chamber of
  // its wooden reed block, out through a leather-valved hole and the
  // fretwork of the wooden end-plate: one pole at ~500 Hz for that (the
  // highs falling 6 dB an octave above it; PJ_BN_BLOCK) [design: fitted to
  // the SoundFonts' bandoneóns, research/gm_compare.md "24 Tango Accordion",
  // and research/free_reeds.md §4's "a large, deep sound", "sweet and
  // somewhat dull"]. With the grille alone (3.5 kHz) its spectral centroid
  // at velocity 96 was ~2 kHz (19.7 on the ERB scale) against the fonts'
  // 0.9-1.3 kHz (14.3-15.6), 6-17 dB short below 400 Hz; with the blocks
  // 1.08 kHz (15.3), 2-9 dB short below 150 Hz, 0-8 dB over from 150 Hz to
  // 6 kHz, 5-10 dB under above it (level removed). Two poles at ~1.6 kHz (a
  // cassotto) reached the same centroid but left a hump at 0.4-2.5 kHz,
  // 5-11 dB over the fonts, and 11-17 dB less above 6 kHz.
  auto pole = [&](double hz) { return 1 - std::exp(-2 * M_PI * hz / fs2_); };
  aCass_ = pole(knob("PJ_ACC_CASS", 1400));
  if (bandoneon_) aBlock_ = pole(knob("PJ_BN_BLOCK", 500));
  aGrille_ = pole(knob("PJ_ACC_GRILLE", bandoneon_ ? 3500 : 5000));
  aPull_ = pole(knob("PJ_ACC_PULL", 3500));
  // The half-band filter (2x down): a Kaiser-windowed sinc, cut at 21 kHz.
  {
    const double fc = 21000 / fs2_, beta = 8, c = 0.5 * (kHalf - 1);
    auto i0 = [](double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; };
    double sum = 0;
    for (int i = 0; i < kHalf; ++i) {
      const double t = i - c, r = t / c;
      const double sinc = t == 0 ? 2 * fc : std::sin(2 * M_PI * fc * t) / (M_PI * t);
      hb_[i] = float(sinc * i0(beta * std::sqrt(std::max(0.0, 1 - r * r))) / i0(beta));
      sum += hb_[i];
    }
    for (float& h : hb_) h = float(h / sum);
  }
}

void AccordionModel::press(int midi, int velocity) {
  while (midi < kLo) midi += 12;
  while (midi > kHi) midi -= 12;
  Key& k = keys_[midi - kLo];
  // The bandoneón's two boxes (PJ_BN_BOXES): the left hand's C2..A4 at the player's left, the right's A3..A6 at
  // his right, half a metre apart. Under A3 the left, over A4 the right; between, where both reach, a voice under
  // a key held higher is the left's, else the line keeps its hand. (0: placed by pitch, (m - 66) / 30, as before.)
  static const bool kBoxes = knob("PJ_BN_BOXES", 1) > 0;
  if (bandoneon_ && kBoxes) {
    bool left = lastLeft_;
    if (midi < 57) {
      left = true;
    } else if (midi > 69) {
      left = false;
    } else {
      int top = -1;
      for (int i : active_)
        if (keys_[i].down) top = std::max(top, i + kLo);
      if (top > midi) left = true;
    }
    lastLeft_ = left;
    k.pan = left ? -0.45f : 0.45f;
  }
  k.down = true;
  // The key's stroke: ~6 ms soft, ~2 ms struck.
  k.speed = 1 / (0.006 - 0.004 * std::clamp(velocity / 127.0, 0.0, 1.0));
  if (std::find(active_.begin(), active_.end(), midi - kLo) == active_.end()) active_.push_back(midi - kLo);
  // The key reaching its stop: the bandoneón's button and lever on their felt (its clatter, close to the
  // player), the accordion's key on the keybed's felt, softer; as hard as the key is struck.
  static const double kAction = knob("PJ_ACC_ACTION", 1);
  if (kAction > 0) {
    const double v = std::clamp(velocity / 127.0, 0.0, 1.0);
    knock(kAction * (bandoneon_ ? 2.0 : 1.5) * v * v, bandoneon_ ? 2600 : 1900, 2.5, 1.2, k.pan);
  }
}

void AccordionModel::pressStradella(int midi, int velocity, bool chord, bool silentKnock) {
  if (!stradella_) { press(midi, velocity); return; }
  const int pc = ((midi % 12) + 12) % 12;
  const int slot = (chord ? 0 : 12) + pc;
  const int idx = (chord ? kStradChord0 : kStradBass0) + pc;
  ++stradHold_[slot];
  Key& k = keys_[idx];
  k.down = true;
  k.speed = 1 / (0.006 - 0.004 * std::clamp(velocity / 127.0, 0.0, 1.0));
  if (std::find(active_.begin(), active_.end(), idx) == active_.end()) active_.push_back(idx);
  static const double kAction = knob("PJ_ACC_ACTION", 1);
  if (!silentKnock && kAction > 0 && stradHold_[slot] == 1) {
    const double v = std::clamp(velocity / 127.0, 0.0, 1.0);
    knock(kAction * 1.4 * v * v, 1750, 2.2, 1.3, k.pan);
  }
}

void AccordionModel::releaseStradella(int midi, bool chord, bool silentKnock) {
  if (!stradella_) { release(midi, silentKnock); return; }
  const int pc = ((midi % 12) + 12) % 12;
  const int slot = (chord ? 0 : 12) + pc;
  const int idx = (chord ? kStradChord0 : kStradBass0) + pc;
  if (stradHold_[slot] > 0) --stradHold_[slot];
  if (stradHold_[slot] > 0) return;
  Key& k = keys_[idx];
  k.down = false;
  static const double kAction = knob("PJ_ACC_ACTION", 1);
  if (!silentKnock && kAction > 0 && k.open > 0.3) knock(kAction * 1.3, 500, 1.5, 3.0, k.pan);
}

void AccordionModel::voiceKey(int midi, double db) {
  while (midi < kLo) midi += 12;
  while (midi > kHi) midi -= 12;
  keys_[midi - kLo].voice = float(fastPow(10.0, db / 20));
}

void AccordionModel::release(int midi, bool silentKnock) {
  while (midi < kLo) midi += 12;
  while (midi > kHi) midi -= 12;
  Key& k = keys_[midi - kLo];
  k.down = false;
  // The pallet shut by its spring onto the leather: a dull knock, the same however the key is let go.
  static const double kAction = knob("PJ_ACC_ACTION", 1);
  if (!silentKnock && kAction > 0 && k.open > 0.3) knock(kAction * (bandoneon_ ? 1.3 : 1.0) * 1.4, bandoneon_ ? 700 : 520, 1.5, 3.0, k.pan);
}

void AccordionModel::knock(double amp, double hz, double q, double ms, float pan) {
  if (knocks_.size() >= 24) knocks_.erase(knocks_.begin());
  Knock n;
  n.amp = amp;
  n.decay = std::exp(-1 / (ms * 1e-3 * fs2_));
  // A two-pole band-pass (RBJ's, its peak gain 1): no DC.
  const double w = 2 * M_PI * hz / fs2_, al = std::sin(w) / (2 * q), a0 = 1 + al;
  n.b0 = al / a0;
  n.a1 = -2 * std::cos(w) / a0;
  n.a2 = (1 - al) / a0;
  n.pan = pan;
  knocks_.push_back(n);
}

bool AccordionModel::anyKey() const {
  for (int i : active_)
    if (keys_[i].down) return true;
  return false;
}

bool AccordionModel::asleep() const { return active_.empty() && knocks_.empty(); }

void AccordionModel::resetAir() {
  Tube::resetAir();
  for (Key& k : keys_) {
    for (FreeReed& r : k.reeds) r.reset();
    k.open = 0;
    k.down = false;
  }
  active_.clear();
  std::fill(stradHold_, stradHold_ + 24, 0);
  pb_ = 0;
  flow_ = 0;
  knocks_.clear();
  cass1_ = cass2_ = grille_ = pull_ = pullS_ = block_ = valve_ = 0;
  std::fill(std::begin(histM_), std::end(histM_), 0.0f);
  std::fill(std::begin(histS_), std::end(histS_), 0.0f);
  posM_ = posS_ = 0;
  last_ = 0;
  side_.clear();
}

float AccordionModel::half(float* hist, int& pos, float x0, float x1) {
  for (float x : {x0, x1}) {
    pos = (pos + 1) % kHalf;
    hist[pos] = hist[pos + kHalf] = x;
  }
  const float* h = hist + pos + 1;  // the last kHalf inputs (the filter is symmetric)
  float s = 0;
  for (int i = 0; i < kHalf; ++i) s += hb_[i] * h[i];
  return s;
}

float AccordionModel::sample() {
  static const double kSag = knob("PJ_ACC_SAG", 2e4);    // the bellows' give under the reeds' air (Pa per m^3/s)
  static const double kOut = knob("PJ_ACC_OUT", 1.0);
  // The bend: the pallet this much shut, the duct's air this much heavier, at a full bend. (x0.6: a full bend's A4
  // -31 c, C3 -47, inside research/free_reeds.md 2.3's measured 10-35 in the middle; x1.0 bent A4 -49, before 2026-12-03.)
  static const double kChoke = knob("PJ_ACC_CHOKE", 0.7), kBendDuct = knob("PJ_ACC_BENDDUCT", 0.6);
  // (The bandoneón's stiffer tongues, buildFor(), are pulled down less by the same air: x1 bent
  // its A4 -12 c and 1.8 dB louder at half a bend, x2 -23 c and 3.5 dB quieter, as before them.)
  static const double kBendDuctBn = knob("PJ_BN_BENDDUCT", 2.0);
  const double bendDuct = bandoneon_ ? kBendDuctBn : kBendDuct;
  // (The bandoneón's arm pushes less into a bend: x1.2 at a full bend, the accordion's x1.6. Its stiffer tongues
  // take the extra pressure as level, and at x1.6 a half bend came out as loud or louder than unbent (A4: +1.4 dB
  // over 2.5 s; the 0.8 s windows had hidden it in the octave's beat), where EMS21 has the level falling. At x1.2,
  // A4 at a quarter / half / full bend +0.2 / -1.4 / -3.8 dB, A3 -2.4 / -2.0 / -6.8, A5 -2.1 / -2.6 / -5.2; the
  // pitch -10 / -20 / -40 c (x1.6: -10 / -21 / -44: the duct bends it, not the push). PJ_BN_BENDPUSH=0.6: as
  // before.)
  static const double kChokeBn = knob("PJ_BN_CHOKE", 0.7), kPushBn = knob("PJ_BN_BENDPUSH", 0.2);
  const double choke = bandoneon_ ? kChokeBn : kChoke, bendPush = bandoneon_ ? kPushBn : 0.6;
  static const double kPallet = 1e5;                       // the open pallet's resistance (Pa s/m^3)
  const double dt = 1 / fs2_;
  const double bend = std::clamp(-bend_, 0.0, 1.0);
  const double target = dir_ * (armP_ * (1 + bendPush * bend) - kSag * flow_);
  const double aArm = 1 - std::exp(-dt / std::max(armTau_, 1e-3));
  // The radiated pressure at 1 m from the flow's rate of change: rho / (4 pi r).
  // (The bandoneón x2.97: its reed blocks' pole took 9.5 dB of its loudness
  // (tools/levels.py: -28.2 to -37.7 LUFS), given back here so that
  // src/levels_data.h's trim, measured before it, still holds.)
  double g = kRho / (4 * M_PI) * kOut;
  if (bandoneon_) g *= 2.97;
  float mid[2], side[2];
  for (int sub = 0; sub < 2; ++sub) {
    pb_ += aArm * (target - pb_);
    const double push = std::max(pb_, 0.0), pull = std::max(-pb_, 0.0);
    double sum[2][2] = {};  // [cassotto][pull]
    double sideSum = 0, flow = 0;
    for (size_t a = 0; a < active_.size(); ++a) {
      Key& k = keys_[active_[a]];
      k.open = std::clamp(k.open + (k.down ? 1 : -0.7) * k.speed * dt, 0.0, 1.0);
      const double open = k.open * (1 - choke * bend);
      // (research/free_reeds.md 2.3: a bend is "impossible above C6; the 4' register bends badly": each reed's
      // reach by its own pitch, whole to G5 (784 Hz), none from C6 (1047 Hz), between by the octave's log;
      // PJ_ACC_BENDTOP=0: every reed alike, as before)
      if (k.reach.size() != k.reeds.size()) {
        static const bool kTop = knob("PJ_ACC_BENDTOP", 1) > 0;
        k.reach.resize(k.reeds.size());
        for (size_t i = 0; i < k.reeds.size(); ++i)
          k.reach[i] = kTop ? float(std::clamp(std::log2(1046.5 / k.reeds[i].hz()) / std::log2(1046.5 / 784.0), 0.0, 1.0)) : 1.0f;
      }
      const double r = kPallet / std::max(open * open, 1e-6);
      // The bandoneón's two reeds of a tone sound through one pallet: the part `share` of its loss is the
      // common throat, carrying both reeds' air, the rest each reed's own way into its chamber (the steady
      // drop as before). Through it each reed feels the other's puffs: the 4' pulled to the 8' reed's
      // second partial, into lock, as reeds nearly in tune on one wind are (PJ_BN_SHARE; 0: each reed its
      // own pallet, as before).
      // [trial, off: at 0.6 most keys E5..F6 lock, but near antiphase (Rayleigh's two pipes): the 4' cancels the
      // 8' reed's second partial, -10 dB, the octave's colour gone and the keys' levels scattered by their lock
      // phase; whether a bandoneón's octave reeds share a chamber at all was not found]
      static const double kShare = std::clamp(knob("PJ_BN_SHARE", 0), 0.0, 0.95);
      double node[2] = {push, pull}, rOwn = r;
      if (bandoneon_ && kShare > 0) {
        const double rC = kShare * r / 2;  // (two reeds a direction: the common part at half each one's)
        rOwn = (1 - kShare) * r;
        for (int d = 0; d < 2; ++d) {
          double gs = 1 / rC, ps = node[d] / rC;
          for (size_t i = d; i < k.reeds.size(); i += 2) {
            gs += 1 / rOwn;
            ps += k.reeds[i].cellPressure() / rOwn;
          }
          node[d] = ps / gs;
        }
      }
      double keySum = 0;
      bool sounding = k.open > 0;
      for (size_t i = 0; i < k.reeds.size(); ++i) {
        FreeReed& reed = k.reeds[i];
        const double s = node[i & 1];
        if ((i & 1 ? pull : push) == 0 && reed.quiet()) continue;
        sounding = true;
        reed.setDuct(1 + bendDuct * bend * k.reach[i]);
        const double y = k.voice * reed.sample(s, rOwn);
        sum[k.group[i]][i & 1] += y;
        keySum += y;
        flow += std::fabs(reed.flow());
      }
      sideSum += k.pan * keySum;
      if (!sounding && !k.down) {
        active_[a] = active_.back();
        active_.pop_back();
        --a;
      }
    }
    flow_ = flow;
    // The pull side duller, the cassotto's highs lowered, then the grille.
    pull_ += aPull_ * (sum[1][1] - pull_);
    pullS_ += aPull_ * (sum[0][1] - pullS_);
    const double cIn = sum[1][0] + pull_;
    cass1_ += aCass_ * (cIn - cass1_);
    cass2_ += aCass_ * (cass1_ - cass2_);
    double y = 1.4 * cass2_ + sum[0][0] + pullS_;
    // The leather valve (ventile) and reed-block aperture open with bellows pressure (PJ_ACC_BRIGHT_P=1,
    // OrchestraReview Keyboards #4): at pp the barely-lifted valve softens highs, at ff it stands wide open
    // so energy above 2.5 kHz rises monotonically with pressure instead of darkening; 0: static block/grille.
    static const bool kBrightP = knob("PJ_ACC_BRIGHT_P", 1) > 0;
    const double uP = std::clamp((std::max(std::fabs(pb_), 0.70 * armP_) - 180.0) / 2100.0, 0.0, 1.0);
    if (bandoneon_) {
      const double aBlk = kBrightP ? 1 - std::exp(-2 * M_PI * (280.0 * fastPow(1350.0 / 280.0, uP)) / fs2_) : aBlock_;
      block_ += aBlk * (y - block_);
      y = block_;
    } else if (kBrightP) {
      const double aVlv = 1 - std::exp(-2 * M_PI * (950.0 * fastPow(14000.0 / 950.0, fastPow(uP, 0.85))) / fs2_);
      valve_ += aVlv * (y - valve_);
      y = valve_;
    }
    grille_ += aGrille_ * (y - grille_);
    // The valves turning over as the bellows pass through zero: each sounding key's flaps let go of their
    // seats, a soft flutter, more of it the more keys are open.
    if (int d = pb_ > 0 ? 1 : pb_ < 0 ? -1 : lastDir_; d != lastDir_) {
      lastDir_ = d;
      static const double kAction = knob("PJ_ACC_ACTION", 1);
      int open = 0;
      for (int i : active_) open += keys_[i].open > 0.5;
      if (kAction > 0 && open > 0) knock(kAction * 0.8 * std::sqrt(double(open)), 380, 1.2, 6.0, 0);
    }
    double act = 0, actS = 0;
    for (size_t i = 0; i < knocks_.size(); ++i) {
      Knock& n = knocks_[i];
      const double x = n.amp * act_.sym();
      n.amp *= n.decay;
      // (the band-pass in its direct form II: y = b0 (x - x[-2]) - a1 y[-1] - a2 y[-2])
      const double y = n.b0 * x + n.z1;
      n.z1 = -n.a1 * y + n.z2;
      n.z2 = -n.b0 * x - n.a2 * y;
      act += y;
      actS += n.pan * y;
      if (n.amp < 1e-4 && std::fabs(y) < 1e-6) {
        knocks_[i] = knocks_.back();
        knocks_.pop_back();
        --i;
      }
    }
    // [design: no recording to fit; their peaks against a held A4's rms at velocity 80: the accordion's key
    // -38 dB, its pallet -32, the bandoneón's button -32, its pallet -27; heard alone only where the reeds stop]
    static const double kActLevel = knob("PJ_ACC_ACTLEVEL", 0.036);
    mid[sub] = float(g * grille_ + kActLevel * act);
    side[sub] = float(g * sideSum * 0.6 + kActLevel * actS * 0.6);
  }
  last_ = half(histM_, posM_, mid[0], mid[1]);
  const float s = half(histS_, posS_, side[0], side[1]);
  side_.push_back(float(outScale()) * s);
  return finish(last_);
}

const float* AccordionModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

AccordionPlayer::AccordionPlayer(AccordionModel& m)
    : Performer(m), m_(m), bandoneon_(std::strcmp(m.instrument().name, "bandoneon") == 0) {}

// The arm's push for a key's velocity (Pa): ~220 Pa pianissimo (the reeds
// just speak) to ~2.2 kPa fortissimo [design; research/free_reeds.md §2.3].
double AccordionPlayer::pressure(int velocity) const {
  if (bellowsCtl_ >= 0) {
    // The breath controller as the arm (General MIDI's CC 2, 0..127): 127 the key's 127 (~2.2 kPa),
    // down to the reeds' speaking 280 Pa at 0.1; under it on to rest at 0 (a straight line: the
    // reeds fall silent, the bellows standing still), not a key's floor.
    const double x = bellowsCtl_;
    return x >= 0.1 ? 220 * fastPow(10.0, x) : 2200 * fastPow(10.0, 0.1 - 1) * x / 0.1;
  }
  const double v = std::clamp(velocity / 127.0 + breathCtl_, 0.0, 1.2);
  // (PJ_ACC_DYN_WIDE=1: 130..2405 Pa gives >= 18 dB dynamic range from v30 to v127 while keeping mf near
  // ~750-850 Pa; 0: 220..2200 Pa, ~11-12 dB range as before.)
  static const bool kWide = knob("PJ_ACC_DYN_WIDE", 1) > 0;
  return kWide ? 145 * fastPow(16.6, v) : 220 * fastPow(10.0, v);
}

bool AccordionPlayer::voicesKeys() const {
  static const bool on = knob("PJ_ACC_VOICEKEYS", 1) > 0;
  return on;
}

void AccordionPlayer::noteOn(int midi, int velocity) {
  const bool chord = now_ - lastOnAt_ < 0.03;  // (keys struck together: one chord, its loudest the arm's)
  if (now_ - marcatoAt_ > 0.03 && marcatoIn_ < 0 && dragLeft_ <= 0) armX_ = 1;  // (a note after a marcato's: the arm as the keys ask)
  articulate(midi, velocity, held_ > 0);
  if (airBellows()) {
    const bool past = m_.direction() < 0 ? pos_ >= turnAt_ : pos_ <= 1 - turnAt_;
    static const double kRest = knob("PJ_BN_VALVEREST", 0.15);  // (a rest long enough to open the valve)
    if (held_ == 0 && bandoneon_ && now_ - lastOff_ > kRest) {
      // A phrase begins. In the rest the bandoneonist, the bellows more than half open, let the air valve close
      // them silently (a full stroke in ~0.8 s; "the Valve is very useful to manage the air while playing and to reach the desired
      // position", Shalev, Bandoneon Technique), so a phrase opens from near closed: abriendo, where an accent is
      // easy and "the most effective sound effects are obtained" (Caccia); far open, with no rest to close it, it
      // closes.
      static const double kValve = knob("PJ_BN_VALVE", 0.8);
      // (only past half way: from nearer closed the phrase opens as it is)
      if (pos_ >= 0.5) pos_ = std::max(0.0, pos_ - (now_ - lastOff_ - kRest) / kValve);
      const int want = pos_ < 0.5 ? -1 : 1;
      if (want != m_.direction()) turnBellows();
      static const bool kTrace = knob("PJ_ACC_TRACE", 0) > 0;
      if (kTrace) std::fprintf(stderr, "bellows %.3f s: phrase %s at %.2f\n", now_, want < 0 ? "opening" : "closing", pos_);
    } else if (past && (held_ == 0 || bandoneon_)) {
      // Turned between notes: the accordion in a gap; the bandoneón at any new key, its buttons bisonoric (the
      // next note fingered on the other direction).
      turnBellows();
    }
  } else if (held_ == 0 && travel_ > travelMax_) {
    // The bellows run out: turned between notes once they have travelled a
    // few seconds one way.
    m_.reverse();
    travel_ = 0;
    travelMax_ = 2.5 + 2.5 * urand();
  }
  note_ = midi;
  blowing_ = true;
  // One bellows for every reed, and the arm shapes the tune: a key at or above the top one held leads it, softer or
  // louder; an inner or bass key joining moves it only if louder (a soft one sounds in the chord's bellows and does
  // not take it down); keys struck together take their loudest. (PJ_ACC_LASTKEY=1: the last key for all, as before.)
  static const bool kLast = knob("PJ_ACC_LASTKEY", 0) > 0;
  int top = -1;
  for (int k = 0; k < 128; ++k)
    if (k != (midi & 127) && down_[k]) top = k;
  const int before = kLast || (midi >= top && !chord) ? 0 : vel_;
  // (a key struck again while it is still down, or kept by the pedal: its first press is let go below, without a
  // knock, before the new one, so that the Stradella buttons' hold counts and the manual key follow one press)
  const bool again = down_[midi & 127] || sustained_[midi & 127];
  if (!again) ++held_;
  down_[midi & 127] = true;
  sustained_[midi & 127] = false;
  keyVel_[midi & 127] = velocity;
  if (velocity >= before) {
    vel_ = velocity;
    // The arm: a harder key, a quicker push (the bandoneón's marcato quicker still).
    const double v = std::clamp(velocity / 127.0, 0.0, 1.0);
    // Bandoneon ff immediate marcato pre-load (PJ_BN_FF_MARCATO=1, OrchestraReview Keyboards #5):
    // on strong attacks (vel >= 100) outside tango chord drags, give the bellows a brief 40 ms 1.45x
    // arm push so C6/A4 at v127 reaches -3 dB under 60 ms instead of swelling over 400 ms; 0 restores prior.
    static const bool kBnMarc = knob("PJ_BN_FF_MARCATO", 1) > 0;
    if (bandoneon_ && kBnMarc && velocity >= 100 && !tangoPiece() && dragLeft_ <= 0) {
      const double u = std::clamp((velocity - 99.0) / 28.0, 0.0, 1.0);
      armX_ = 1.0 + 0.45 * u;
      marcatoAt_ = now_;
      marcatoIn_ = 0.04;
      marcatoTau_ = 0.03;
      marcatoP_ = 1.0;
      marcatoOff_ = -1;
      m_.setArm(pressure(velocity) * armX_, 0.002);
    } else {
      m_.setArm(pressure(velocity), (bandoneon_ ? 0.03 : 0.045) * (1 - 0.8 * v) + 0.003);
    }
    static const double kBodyHold = knob("PJ_VELBODY_HOLD", 0.04);
    bodyIn_ = nextBody_ > 0 && nextBody_ < velocity ? kBodyHold + (bandoneon_ ? 0.03 : 0.045) * (1 - 0.8 * v) : -1;
    bodyVel_ = nextBody_;
  }
  // Tango's marcato en cuatro (OrchestraReview, keyboards 5): a bandoneón's chord on the beat let go after
  // PJ_TANGO_SHORT (0.5) of a beat if the file holds it longer: short and hard, the beat of the orchestra típica
  // (1: as written), and struck by the arm: x PJ_TANGO_PUSH (1.5) of the key's pressure for PJ_TANGO_PUSH_MS (50) ms,
  // then x 0.85 for its body (1: no push), through armX_, which render()'s every block keeps on the keys' pressure.
  if (bandoneon_ && tangoPiece()) {
    const SongClock& sc = SongClock::get();
    const double f = sc.beat - std::floor(sc.beat + 0.08);
    static const double kPush = knob("PJ_TANGO_PUSH", 1.5), kPushMs = knob("PJ_TANGO_PUSH_MS", 50) * 1e-3, kShort = knob("PJ_TANGO_SHORT", 0.5);
    // (a chord: another key struck within 30 ms, both on the beat; a melody note held from before is not of it)
    int with = 0;
    for (int k = 0; k < 128; ++k) with += k != (midi & 127) && down_[k] && now_ - keyAt_[k] < 0.03;
    // (an arrastre, midifile.cc: the chord begun early, soft, the arm swelling into the beat over 0.45 of the drag; its
    // keys let go half a beat after the beat)
    const auto& drags = tangoDrags();
    const auto dr = std::lower_bound(drags.begin(), drags.end(), std::make_pair(sc.now - 0.03, 0.0));
    if (dr != drags.end() && std::fabs(dr->first - sc.now) < 0.03) {
      if (now_ - marcatoAt_ > 0.03) {
        marcatoAt_ = now_;
        std::fill(marcatoKeys_, marcatoKeys_ + 128, false);
        marcatoOff_ = dr->second + (kShort < 1 ? kShort * sc.beatLen : 1e9);
      }
      // (the drag from x PJ_TANGO_DRAG_FROM (0.35) of the chord's pressure, swelled as the square of the time to the
      // whole of it at the beat, where the marcato's push lands: render())
      static const double kDragFrom = knob("PJ_TANGO_DRAG_FROM", 0.35);
      dragFrom_ = kDragFrom;
      dragLen_ = dragLeft_ = dr->second;
      pushX_ = kPush;
      pushS_ = kPushMs;
      marcatoIn_ = -1;
      m_.setArm(pressure(vel_) * (armX_ = kDragFrom), 0.003);  // (quickly: the bellows let down from the chord before)
      for (int k = 0; k < 128; ++k) marcatoKeys_[k] = marcatoKeys_[k] || (down_[k] && now_ - keyAt_[k] < 0.03);
      marcatoKeys_[midi & 127] = true;
    } else if (sc.valid && std::fabs(f) < 0.08 && with > 0) {
      if (now_ - marcatoAt_ > 0.03) {
        marcatoAt_ = now_;
        marcatoIn_ = kPushMs;
        marcatoTau_ = 0.04;
        std::fill(marcatoKeys_, marcatoKeys_ + 128, false);
        marcatoOff_ = kShort < 1 ? kShort * sc.beatLen : -1;
      }
      // (at every key of the chord: each one has set the arm to its own pressure above)
      m_.setArm(pressure(vel_) * (armX_ = kPush), 0.003);
      marcatoP_ = kPush > 1 ? 0.85 : 1;
      for (int k = 0; k < 128; ++k) marcatoKeys_[k] = marcatoKeys_[k] || (down_[k] && now_ - keyAt_[k] < 0.03);
      marcatoKeys_[midi & 127] = true;
    }
  }
  keyAt_[midi & 127] = now_;
  // Stradella left-hand routing (OrchestraReview Keyboards #12):
  // In auto mode (PJ_ACC_STRADELLA=auto), a bass key < C3 followed within 2 s by a simultaneous chord in C3..E4
  // engages the Stradella left hand: the chord notes fold onto the narrow-octave three-reed chord buttons (F3..E4)
  // and bass notes < C3 add the 4' counterbass/octave punch reed. PJ_ACC_STRADELLA=1 forces Stradella on every
  // bass key < C3 and left-hand chord < C4; 0 leaves the plain 16'+8' bass untouched.
  // Auto mode lets go again (2026-12-18, lens review T361f1bc0: it held for the rest of the piece): a bass key that
  // comes kStradellaHold seconds after the last Stradella chord is a plain bass line, not the oom of an oom-pah, and
  // plays without the punch reed until a chord answers a bass again. 8 s: four bars of a quick waltz, two of a slow
  // tango, so a bass run inside an accompaniment keeps its sound. PJ_ACC_STRADELLA_HOLD (seconds; 0: held for good).
  static const double kStradellaHold = knob("PJ_ACC_STRADELLA_HOLD", 8.0);
  const int sm = bandoneon_ ? 0 : stradellaMode();
  const int mk = midi & 127;
  uint8_t mode = 0;
  if (sm > 0) {
    if (midi < 48) {
      lastBassAt_ = now_;
      if (sm == 1 && stradellaSeen_ && kStradellaHold > 0 && now_ - lastStradellaChordAt_ > kStradellaHold) stradellaSeen_ = false;
      if (sm == 2 || stradellaSeen_) mode = 2;
    } else if (midi <= 64 && chord && (sm == 2 ? midi < 60 : (now_ - lastBassAt_ < 2.0))) {
      mode = 1;
      stradellaSeen_ = true;
      lastStradellaChordAt_ = now_;
      // Promote the chord's first key (struck < 30 ms earlier) into the Stradella chord bank too.
      if (lastOnKey_ >= 48 && lastOnKey_ <= (sm == 2 ? 59 : 64) && down_[lastOnKey_] && keyMode_[lastOnKey_] == 0) {
        m_.release(lastOnKey_, true);
        m_.pressStradella(lastOnKey_, lastOnVel_, true, true);
        keyMode_[lastOnKey_] = 1;
      }
    }
  }
  if (again) {
    if (keyMode_[mk] == 1) {
      m_.releaseStradella(midi, true, true);
    } else {
      m_.release(midi, true);
      if (keyMode_[mk] == 2) m_.releaseStradella(midi, false, true);
    }
  }
  keyMode_[mk] = mode;
  if (mode == 1) {
    m_.pressStradella(midi, velocity, true);
  } else {
    m_.press(midi, velocity);
    if (mode == 2) m_.pressStradella(midi, velocity, false, true);
  }
  lastOnKey_ = mk;
  lastOnVel_ = velocity;
  nextBody_ = 0;
}

void AccordionPlayer::noteOff(int midi) {
  const int mk = midi & 127;
  if (!down_[mk]) return;
  down_[mk] = false;
  marcatoKeys_[mk] = false;  // (let go by the file: the marcato's timer no longer cuts a later note on this key)
  static const bool kHold = knob("PJ_ACC_HOLD", 1) > 0;
  if (kHold && hold_) {
    sustained_[mk] = true;
    return;
  }
  --held_;
  if (keyMode_[mk] == 1) {
    m_.releaseStradella(midi, true);
  } else {
    m_.release(midi);
    if (keyMode_[mk] == 2) m_.releaseStradella(midi, false, true);
  }
  keyMode_[mk] = 0;
  if (held_ == 0) {
    static const bool kTrace = knob("PJ_ACC_TRACE", 0) > 0;
    if (kTrace) std::fprintf(stderr, "bellows %.3f s: rest, at %.3f\n", now_, pos_);
    lastOff_ = now_;
    m_.setArm(0, 0.06);  // the arm rests
    armX_ = 1;
    marcatoIn_ = dragLeft_ = marcatoOff_ = -1;
  } else {
    easeArm();
  }
}

void AccordionPlayer::setHold(bool h) {
  hold_ = h;
  static const bool kHold = knob("PJ_ACC_HOLD", 1) > 0;
  if (!kHold || h) return;
  bool any = false;
  for (int mk = 0; mk < 128; ++mk) {
    if (!sustained_[mk]) continue;
    sustained_[mk] = false;
    any = true;
    if (held_ > 0) --held_;
    if (keyMode_[mk] == 1) {
      m_.releaseStradella(mk, true);
    } else {
      m_.release(mk);
      if (keyMode_[mk] == 2) m_.releaseStradella(mk, false, true);
    }
    keyMode_[mk] = 0;
  }
  if (!any) return;
  if (held_ == 0) {
    lastOff_ = now_;
    m_.setArm(0, 0.06);
    armX_ = 1;
    marcatoIn_ = dragLeft_ = marcatoOff_ = -1;
  } else {
    easeArm();
  }
}

bool AccordionPlayer::airBellows() const {
  static const bool on = knob("PJ_ACC_BELLOWS", 1) > 0;
  return on;
}

void AccordionPlayer::turnBellows() {
  static const bool kTrace = knob("PJ_ACC_TRACE", 0) > 0;
  if (kTrace) std::fprintf(stderr, "bellows %.3f s: %s at %.2f, held %d\n", now_, m_.direction() < 0 ? "opening->closing" : "closing->opening", pos_, held_);
  m_.reverse();
  // (the arm turned: it drives the pressure through zero at its own pace, not the note's
  // (PJ_ACC_TURNTAU, s; 0: the tau the last key set). 0.012: the gap under a held chord
  // 49 ms under -10 dB (was 97 with the note's 25 ms: the pressure took its time through
  // zero and the other reeds of each pair spoke late); 0.006: 39 ms, 0.02: 81.)
  static const double kTurnTau = knob("PJ_ACC_TURNTAU", 0.012);
  if (kTurnTau > 0) m_.setArm(pressure(vel_) * armX_, kTurnTau);
  turnAt_ = 0.75 + 0.2 * urand();  // (the player turns short of the end, where the phrase lets him)
}

// (The keys that made the bellows' pressure let go, the arm eases to the loudest left if that is softer, in ~0.12 s.)
void AccordionPlayer::easeArm() {
  static const bool kLast = knob("PJ_ACC_LASTKEY", 0) > 0;
  if (kLast) return;
  int w = 0;
  for (int k = 0; k < 128; ++k)
    if (down_[k] || sustained_[k]) w = std::max(w, keyVel_[k]);
  if (w > 0 && w < vel_) {
    vel_ = w;
    m_.setArm(pressure(w), 0.12);
  }
}

void AccordionPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double dt = m / fs_;
    tick(dt);
    if (airBellows()) {
      // The bellows move with the air the reeds pass: a soft note lasts, a loud chord runs them out. At the
      // end of the stroke turned under the notes.
      // (The volume in the units of air(): the reeds' flows summed as magnitudes, their swing's to and fro
      // counted too, so not litres; fitted so that a mezzo-forte four-key chord on the accordion (C3 C4 E4 G4 at
      // 80, ~0.004 a second) turns at ~4 s, the middle of the clock's 2.5-5 s before. The same chord
      // at 40 now lasts ~2.3x as long, at 120 ~0.5x; A4 alone at 80 ~4x; the bandoneón's 8' + 4' takes
      // ~0.6x the musette's air. No figure for a real bellows' volume or a reed's air was found.)
      static const double kVol = knob("PJ_ACC_BELLOWSV", 0.019);
      pos_ = std::clamp(pos_ - m_.direction() * m_.air() * dt / kVol, 0.0, 1.0);
      if (held_ > 0 && (m_.direction() < 0 ? pos_ >= 1 : pos_ <= 0)) turnBellows();
    }
    if (dragLeft_ > 0 && held_ > 0) {  // (an arrastre: swelled into the beat, the push on it)
      if ((dragLeft_ -= dt) > 0) {
        const double u = 1 - dragLeft_ / dragLen_;
        armX_ = dragFrom_ + (1 - dragFrom_) * u * u;
      } else {
        m_.setArm(pressure(vel_) * (armX_ = pushX_), 0.003);
        marcatoIn_ = pushS_;
        marcatoP_ = pushX_ > 1 ? 0.85 : 1;
        marcatoTau_ = 0.04;
      }
    }
    if (marcatoIn_ >= 0 && (marcatoIn_ -= dt) < 0 && held_ > 0) m_.setArm(pressure(vel_) * (armX_ = marcatoP_), marcatoTau_);  // (the marcato's push let down)
    if (marcatoOff_ >= 0 && (marcatoOff_ -= dt) < 0)  // (... and its chord let go, short)
      for (int k = 0; k < 128; ++k)
        if (marcatoKeys_[k] && down_[k]) noteOff(k);
    if (held_ > 0) {
      travel_ += dt;
      // Out of bellows in the middle of a phrase: turned under the notes.
      if (!airBellows() && travel_ > 1.7 * travelMax_) {
        m_.reverse();
        travel_ = 0;
        travelMax_ = 2.5 + 2.5 * urand();
      }
      if (bodyIn_ >= 0 && (bodyIn_ -= dt) < 0 && bodyVel_ > 0 && bodyVel_ < vel_) {  // (the accent let go: the body's arm)
        static const double kBodyTau = knob("PJ_VELBODY_TAU", 0.1);
        vel_ = bodyVel_;
        m_.setArm(pressure(vel_), kBodyTau);
      }
      // Bellows vibrato / bandoneón knee shake on mod wheel (CC 1, PJ_ACC_BELLOWS_VIB): modulates
      // arm pressure up to +-16 % at ~5.2 Hz (bandoneón) / ~6.0 Hz (accordion) with organic wander.
      static const double kBelVib = knob("PJ_ACC_BELLOWS_VIB", 1.0);
      double vibMul = 1.0;
      if (kBelVib > 0) {
        const double wheel = std::max(modWheel_, flutter_);
        vibNow_ += std::min(1.0, dt / 0.15) * (wheel - vibNow_);
        if (vibNow_ > 1e-4) {
          vibT_ += dt;
          const double rate = bandoneon_ ? 5.2 : 6.0;
          const double wave = vib_.step(dt, rate, vibT_, std::clamp(vel_ / 127.0, 0.0, 1.0), wander_);
          vibMul = 1.0 + 0.16 * kBelVib * vibNow_ * wave;
        }
      }
      m_.setArmPressure(pressure(vel_) * armX_ * vibMul);  // (the breath controller, on a held note; x tango's marcato)
    } else {
      vibNow_ += std::min(1.0, dt / 0.15) * (0.0 - vibNow_);
    }
    m_.setBend(std::min(roll_, 0.0));
    m_.process(out + i, m);
  }
  blowing_ = !m_.asleep();
}

}  // namespace pajupilli
