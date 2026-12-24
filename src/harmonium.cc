#include "harmonium.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <utility>

#include "knob.h"
#include "plate.h"
#include "detune.h"
#include "rng.h"
#include "vmath.h"
#include "maqam.h"

namespace pajupilli {

bool harmoniumInstrument(const Instrument& inst) { return std::strcmp(inst.name, "reed-organ") == 0; }

namespace {

constexpr double kRho = 1.2;
// The hammer's thump's peak at full velocity, in the model's units before the output gain (set so that at v80 on
// C4 it stands 30 dB under the note's steady peak, stops 1 + 4: 0.0031 against 0.101; v30 -19 dB, the
// percussion's "dry, short, brittle" start at a soft wind).
double tickPa() { static const double v = knob("PJ_HARM_TICKPA", 0.05); return v; }

// A row's voicing: broad (the front rows' dark, round tone), plain, narrow (the back rows' thin,
// string-like reeds). The reeds' scale is the accordion's (src/freereed.h) at its width x this.
enum Voicing { kBroad, kPlain, kNarrow, kVoicings };
constexpr double kWidth[kVoicings] = {1.25, 1.0, 0.8};

FreeReedBuild harmoniumReed(double hz, Voicing v) {
  FreeReedBuild b = accordionReed(hz);
  b.width = std::clamp(b.width * kWidth[v], 1.2e-3, 5e-3);
  // The bass and the top tongues voiced softer (thinner, the bass ones weighted): they still speak
  // at a pianissimo's wind.
  // Voiced close and stiff (the tip's set half the accordion's, the tongue twice as stiff): the
  // pitch moves only a few cents from a soft to a hard wind (reed-organ reeds: Cottingham), where
  // the accordion's voicing fell 30-60 c.
  b.set *= knob("PJ_HARM_SET", 0.5);
  b.closeP = knob("PJ_HARM_STIFF", 3000);
  static const double kSoft = knob("PJ_HARM_SOFTEND", 0.5);
  // (PJ_HARM_TOPSTIFF=1: only soften the weighted bass reeds below A4, and gently stiffen the top
  // octave above ~1.5 kHz so 4' Clairon reeds up to C8 do not choke silent at ff / high wind while
  // still speaking at pp; 0: symmetric softening of both ends as before.)
  static const bool kTopStiff = knob("PJ_HARM_TOPSTIFF", 1) > 0;
  if (kTopStiff) {
    if (hz < 440) b.closeP *= 1 - kSoft * std::clamp((std::log2(440 / hz) - 1) / 1.5, 0.0, 1.0);
    else b.closeP *= 1 + 0.15 * std::clamp(std::log2(hz / 1500) / 1.5, 0.0, 1.0);
  } else {
    b.closeP *= 1 - kSoft * std::clamp((std::fabs(std::log2(hz / 440)) - 1) / 1.5, 0.0, 1.0);
  }
  // The reed's cell (research/reed_organ.md §4.4): its Helmholtz resonance with the pallet's
  // opening ~1.2-3 kHz.
  b.cell = 1.5e-6 * std::pow(b.len / 13e-3, 1.5);
  return b;
}

double palletArea(const FreeReedBuild& b) { return 30e-6 * std::sqrt(b.len / 13e-3); }

bool kRowPallet() { static const bool v = knob("PJ_HARM_ROWPALLET", 1) > 0; return v; }

// The pallet's felt: the cell's resonance at Q ~2 (no peak standing over the fundamental); the
// top reeds, their harmonics above it, less damped (they would not speak).
double palletQ(double hz) {
  static const double q = knob("PJ_HARM_PALLETQ", 2), top = knob("PJ_HARM_PALLETQTOP", 6);
  return q + (top - q) * std::clamp(std::log2(hz / 1000) / 1.1, 0.0, 1.0);
}

// The reed's speaking pitch in its cell, the pallet open, at a mezzo-forte chest (800 Pa).
double speakingHz(FreeReed r, double fs, double area) {
  r.reset();
  const double hz = r.hz(), q = palletQ(hz);
  const int warm = int(std::max(0.25, 30 / hz) * fs), len = int(std::max(0.15, 20 / hz) * fs);
  const int per = int(fs / hz) * 4;
  double mean = 0;
  for (int n = 0; n < warm; ++n) {
    r.sampleDown(800, area, 5e-3, q);
    if (n >= warm - per) mean += r.tip();
  }
  mean /= per;
  double prev = r.tip() - mean, first = -1, last = 0;
  double tipMin = prev, tipMax = prev;
  int count = 0;
  for (int n = 1; n < len; ++n) {
    r.sampleDown(800, area, 5e-3, q);
    const double y = r.tip() - mean;
    if (y < tipMin) tipMin = y;
    if (y > tipMax) tipMax = y;
    if (prev < 0 && y >= 0) {
      const double t = n - 1 + prev / (prev - y);
      if (first < 0) first = t;
      last = t;
      ++count;
    }
    prev = y;
  }
  if (tipMax - tipMin < 1e-6 || count <= 2 || last <= first) return 0;
  return (count - 1) * fs / (last - first);
}

// The tuner's table by pitch (MIDI 12 .. 120) for one voicing, once per (fs, voicing) per process.
struct TuneTable {
  double r[121] = {};
  bool build(double fs, Voicing v) {
    bool allOk = true;
    for (int m = 12; m <= 120; ++m) {
      const double hz = 440 * std::exp2((m - 69) / 12.0);
      const FreeReedBuild b = harmoniumReed(hz, v);
      FreeReed reed;
      reed.setup(fs, b);
      double ratio = 1;
      bool tuned = false;
      for (int it = 0; it < 2; ++it) {
        const double got = speakingHz(reed, fs, palletArea(b));
        if (std::isfinite(got) && got > 0.5 * hz && got < 2.0 * hz) {
          const double next = ratio * hz / got;
          if (std::isfinite(next) && next >= 0.5 && next <= 2.0) {
            ratio = next;
            reed.tune(ratio);
            tuned = true;
            continue;
          }
        }
        allOk = false;
        std::fprintf(stderr, "harmonium: voicing %d MIDI %d (%.1f Hz) failed tuner pass %d (got %.1f Hz), %s\n",
                     int(v), m, hz, it + 1, got, tuned ? "kept pass-1 ratio" : "left untuned");
        break;
      }
      r[m] = ratio;
    }
    return allOk;
  }
  double at(double hz) const {
    const double m = std::clamp(69 + 12 * std::log2(hz / 440), 12.0, 119.999);
    const int i = int(m);
    return r[i] + (r[i + 1] - r[i]) * (m - i);
  }
};

bool validTuneTable(const TuneTable& tt) {
  for (int m = 12; m <= 120; ++m)
    if (!std::isfinite(tt.r[m]) || tt.r[m] < 0.5 || tt.r[m] > 2.0) return false;
  return true;
}

const TuneTable& tuneTable(double fs, Voicing v) {
  static std::mutex mu;
  static std::map<std::pair<int, int>, std::unique_ptr<TuneTable>> cache;
  const std::pair<int, int> mk{int(std::lround(fs)), int(v)};
  std::lock_guard<std::mutex> lock(mu);
  auto& entry = cache[mk];
  if (!entry) {
    entry.reset(new TuneTable());
    // (kept for the next run, src/plate.h's build cache: the table is 109 reeds each blown and timed twice, 0.6-0.9 s
    // of every start; keyed on this binary, the rate and every knob set)
    char head[64];
    std::snprintf(head, sizeof head, "%a %d\n", fs, int(v));
    const std::string key = head + knobsKey();
    std::string blob;
    TuneTable& tt = *entry;
    bool loaded = false;
    if (loadBuildCache("harmoniumtune", key, &blob) && blob.size() == sizeof tt.r) {
      std::memcpy(tt.r, blob.data(), sizeof tt.r);
      if (validTuneTable(tt)) {
        loaded = true;
      } else {
        std::fprintf(stderr, "harmonium: ignoring invalid cached tuning table (fs=%.0f, voicing=%d), rebuilding\n", fs, int(v));
      }
    }
    if (!loaded) {
      const bool ok = tt.build(fs, v);
      if (ok && validTuneTable(tt))
        storeBuildCache("harmoniumtune", key, std::string(reinterpret_cast<const char*>(tt.r), sizeof tt.r));
    }
  }
  return *entry;
}

// The stops (research/reed_organ.md §3.1): its pitch (x the key's), front or back, voicing, the
// céleste's beats a second at A4 (0: in tune), treble only, the Percussion hammer.
struct Row { double foot; bool back; Voicing voicing; double beats; bool trebleOnly; bool percussion; bool bassOnly = false; };
constexpr Row kCorAnglais = {1, false, kBroad, 0, false, true};   // 1: Cor anglais / Flûte 8'
constexpr Row kBourdon = {0.5, false, kBroad, 0, false, false};   // 2: Bourdon / Clarinette 16'
constexpr Row kClairon = {2, true, kPlain, 0, false, false};      // 3: Clairon / Fifre 4'
constexpr Row kBasson = {1, true, kNarrow, 0, false, false};      // 4: Basson / Hautbois 8'
constexpr Row kBassonBass = {1, true, kNarrow, 0, false, false, true};  // (4, in the bass half alone: the céleste's partner there)
constexpr Row kCeleste = {1, true, kNarrow, 1.5, true, false};    // Voix céleste (8')

std::string& nextRegistration() {
  static std::string r;
  return r;
}

std::string registrationName() {
  const char* e = std::getenv("PJ_HARM_REG");
  return e ? e : !nextRegistration().empty() ? nextRegistration() : "default";
}

std::vector<Row> registration() {
  const std::string reg = registrationName();
  if (reg == "flute") return {kCorAnglais};
  // (the Voix céleste is the treble's: the bass half keeps its Basson. PJ_HARM_CELESTEBASS 0: one bare row there, as before)
  static const bool kBass = knob("PJ_HARM_CELESTEBASS", 1) > 0;
  if (reg == "celeste") return kBass ? std::vector<Row>{kCorAnglais, kCeleste, kBassonBass} : std::vector<Row>{kCorAnglais, kCeleste};
  if (reg == "grandjeu") return {kCorAnglais, kBourdon, kClairon, kBasson};
  return {kCorAnglais, kBasson};
}

}  // namespace

void harmoniumNextRegistration(const char* reg) { nextRegistration() = reg ? reg : ""; }

HarmoniumModel::HarmoniumModel(const Instrument& inst)
    : Tube(inst), fs2_(2 * inst.fs), expression_(knob("PJ_HARM_EXPR", 1) > 0) {
  const std::vector<Row> rows = registration();
  // The Percussion is a drawstop: with the slow registrations (the céleste, the flute alone) it is not drawn.
  // PJ_HARM_PERC 0: never, 2: always, as before.
  const int perc = int(knob("PJ_HARM_PERC", 1));
  const std::string regName = registrationName();
  const bool percussion = perc >= 2 || (perc == 1 && regName != "celeste" && regName != "flute");
  Rng rng(0x4a3b2c1du);
  auto urand = [&rng] { return rng.sym(); };  // -1 .. 1
  keys_.resize(kHi - kLo + 1);
  for (int m = kLo; m <= kHi; ++m) {
    Key& k = keys_[m - kLo];
    double scraped = 0;  // (the key's first row's own error)
    const double hz = tunedHz(m);
    const bool treble = m >= 65;  // the split: E4 | F4
    for (const Row& row : rows) {
      if ((row.trebleOnly && !treble) || (row.bassOnly && treble)) continue;
      double f = hz * row.foot;
      if (row.beats > 0) f += apartHz(Apart::kBeats, row.beats * detuneAll(), f);  // the céleste: its beats rise slowly with pitch
      // The tuner's last scrape, ~1 c. The céleste is tuned by its beats against the first row: it takes that row's error,
      // so the beats keep their slow rise with pitch (two errors of their own: +-2 c, most of the beat at the top).
      const double own = urand();
      if (k.reeds.empty()) scraped = own;
      f *= std::exp2((row.beats > 0 ? scraped : own) / 1200);
      FreeReedBuild b = harmoniumReed(f, row.voicing);
      b.set *= 1 + 0.05 * urand();
      FreeReed r;
      r.setup(fs2_, b);
      r.tune(tuneTable(fs2_, row.voicing).at(f));
      k.reeds.push_back(r);
      k.back.push_back(row.back);
      k.q.push_back(palletQ(f));
      // The hammer starts the tongue at ~20 % of its full swing (§4.3).
      k.kick.push_back(percussion && row.percussion ? 0.2 * 2 * M_PI * f * 0.12 * b.len : 0);
      // Each row's cell its own pallet, sized by its own reed (as the tuner's table tuned it); PJ_HARM_ROWPALLET 0:
      // every row on the front 8' reed's pallet, as before 2026-12-05.
      k.area.push_back(palletArea(b));
    }
    if (!kRowPallet()) {
      double a8 = k.area.empty() ? 30e-6 : k.area[0];
      for (size_t i = 0; i < rows.size() && i < k.area.size(); ++i)
        if (rows[i].foot == 1 && !rows[i].back) a8 = k.area[i];
      for (double& a : k.area) a = a8;
    }
    k.half = treble ? 1 : 0;
    // The cells lie along the chest under the keys (~0.8 m, C2 at the left): the place moves with the key, the
    // ends at -0.3 and +0.3 (PJ_HARM_PANLINE 0: -0.3 below the split, +0.3 from F4, as before 2026-12-05).
    static const bool kPanLine = knob("PJ_HARM_PANLINE", 1) > 0;
    k.pan = kPanLine ? float(-0.3 + 0.6 * (m - kLo) / double(kHi - kLo)) : treble ? 0.3f : -0.3f;
    // The hammer's felt thump: longer for the bass's heavier hammers, 2 ms at C2 to 1 ms at C7.
    k.tickLen = fs2_ * (2e-3 - 1e-3 * (m - kLo) / double(kHi - kLo));
  }
  auto pole = [&](double hz) { return 1 - std::exp(-2 * M_PI * hz / fs2_); };
  aFront_ = pole(knob("PJ_HARM_FRONT", 2500));
  aBack_ = pole(knob("PJ_HARM_LID", 1400));  // the closed forte lids over the back rows
  // The forte lids (research/reed_organ.md 2.2 item 7, 3.4): Forte fixe holds them open, Forte expressif lets the
  // wind lift them (small bellows: shut at ~300 Pa, wide at 1.5 kHz, g = (p - 300) / 1200, the lid's weight
  // following in ~60 ms); open, the back rows sound as the front ones do (the case's cloth, no lid: +6 dB, the
  // lid's two poles at 1.4 kHz gone). The Grand Jeu draws Forte expressif with it (T05); the other registrations
  // keep the lids shut. PJ_HARM_FORTE: -1 by the registration, 0 shut, 1 expressif, 2 fixe. The Métaphone
  // (PJ_HARM_METAPHONE 1): the shutters under the lids closed, the back rows veiled, a pole at ~1 kHz and -4 dB.
  const int forte = int(knob("PJ_HARM_FORTE", -1));
  forte_ = forte >= 0 ? forte : registrationName() == "grandjeu" ? 1 : 0;
  metaphone_ = knob("PJ_HARM_METAPHONE", 0) > 0;
  aMeta_ = pole(1000);
  aLid_ = 1 - std::exp(-1 / (0.06 * fs2_));
}

// The Percussion's hammer on a key's tongues, and its own thump.
void HarmoniumModel::hammer(Key& k, int velocity) {
  const double v = std::clamp(velocity / 127.0, 0.0, 1.0);
  bool struck = false;
  for (size_t i = 0; i < k.reeds.size(); ++i)
    if (k.kick[i] > 0) {
      k.reeds[i].kick(k.kick[i] * (0.4 + 0.6 * v));
      struck = true;
    }
  // The hammer's own felt thump on the tongue and its rail (research/reed_organ.md 8.1 item 6: "a 1-2 ms
  // raised-cosine of the hammer's own thump, -30 dB"): its strength the hammer's, as the kick's. PJ_HARM_TICK x
  // (0: none, as before 2026-12-05).
  static const double kTick = knob("PJ_HARM_TICK", 1.0);
  if (struck && kTick > 0) {
    k.tickAmp = kTick * tickPa() * (0.4 + 0.6 * v);
    k.tickPos = 0;
  }
}

void HarmoniumModel::press(int midi, int velocity) {
  while (midi < kLo) midi += 12;
  while (midi > kHi) midi -= 12;
  Key& k = keys_[midi - kLo];
  // A key struck again while its pallet is open (kept by the pedal, or let go and struck at one instant) is shut first
  // (~5 ms, 10 ms at rest) and struck then: the reed starts anew, the hammer with it. PJ_HARM_RESTRIKE 0: no new start
  // for a key kept by the pedal, a hammer on the sounding reed else, as before.
  static const bool kAgain = knob("PJ_HARM_RESTRIKE", 1) > 0;
  if (kAgain && k.open > 0.3) k.again = 0.015, k.againVel = velocity;
  else if (!k.down) hammer(k, velocity);
  k.down = true;
  k.speed = 1 / (0.006 - 0.003 * std::clamp(velocity / 127.0, 0.0, 1.0));
  if (std::find(active_.begin(), active_.end(), midi - kLo) == active_.end()) active_.push_back(midi - kLo);
}

void HarmoniumModel::voiceKey(int midi, double db) {
  while (midi < kLo) midi += 12;
  while (midi > kHi) midi -= 12;
  keys_[midi - kLo].voice = float(fastPow(10.0, db / 20));
}

void HarmoniumModel::release(int midi) {
  while (midi < kLo) midi += 12;
  while (midi > kHi) midi -= 12;
  keys_[midi - kLo].down = false;
  keys_[midi - kLo].again = 0;
}

void HarmoniumModel::resetAir() {
  Tube::resetAir();
  for (Key& k : keys_) {
    for (FreeReed& r : k.reeds) r.reset();
    k.open = 0;
    k.down = false;
    k.again = 0;
  }
  active_.clear();
  pL_ = use_ = useAvg_ = tremNow_ = front_ = front2_ = back1_ = back2_ = 0;
  pH_[0] = pH_[1] = 0;
  sFront_ = sFront2_ = sBack1_ = sBack2_ = sMeta_[0] = sMeta_[1] = 0;
  meta_[0] = meta_[1] = lid_[0] = lid_[1] = 0;
  for (Key& k : keys_) k.tickPos = 1e9;
  downM_.reset();
  downS_.reset();
  last_ = 0;
  side_.clear();
}

float HarmoniumModel::sample() {
  static const double kOut = knob("PJ_HARM_OUT", 1.0);
  static const double kSag = knob("PJ_HARM_SAG", 3e4);  // the feeders' limit: Pa lost per m^3/s drawn
  const double dt = 1 / fs2_;
  // The feet: with Expression their pressure, each stroke's changeover (~0.3 s, the two feet in
  // turn) a few % dip; else the reservoir's spring, steady.
  // (tread_ moves one 96 kHz step per output sample: a cycle of the two feet takes 1.2 s, each foot's
  // stroke 0.6 s, a changeover's dip 1.7 times a second, as research/reed_organ.md 8.3's 0.4-0.8 s strokes.)
  // The mod wheel's tremolo: the strokes quicken (to 3 dips a second, strokes of 0.33 s, as fast as feet
  // pump) and deepen (+-3 % -> +-11 % of the pressure: 1.9 -> ~3.5 dB from top to bottom on a held C4 and a
  // few cents on the reeds); the feet ease into it over ~0.3 s. Without Expression the reservoir's spring
  // smooths it as it smooths the treading. (PJ_HARM_TREMOLO x.)
  static const double kTrem = knob("PJ_HARM_TREMOLO", 1.0);
  tremNow_ += std::min(1.0, dt / 0.3) * (std::clamp(kTrem * tremW_, 0.0, 1.5) - tremNow_);
  // The feet tread as fast as the air is used (research/reed_organ.md 8.1 item 1; ResonanceBody.md): each
  // feeder holds a stroke's worth, so a chord of many rows takes quicker strokes and a single soft reed slow
  // ones. The strokes' rate goes as the square root of the air drawn (a foot lengthens its stroke as well as
  // quickening it), the usual 0.6 s at a three-note chord of 1 + 4 at mezzo-forte (~0.9 L/s, the pallets' mean flow; one C4 0.33,
  // one at v30 0.15, Grand Jeu five notes at v110 4.7), from 0.5x to 1.6x
  // (strokes of 1.2 s down to 0.37 s); the changeover's dip the deeper the more air is drawn while one feeder
  // hands over to the other, as the square root too, from 0.6x to 1.5x. Averaged over ~0.3 s (a stroke's own
  // adjusting). PJ_HARM_TREADAIR 0: a free-running 0.6 s and 3 %, as before 2026-12-05.
  static const bool kTreadAir = knob("PJ_HARM_TREADAIR", 1) > 0;
  static const double kUseRef = knob("PJ_HARM_USEREF", 0.9e-3);
  useAvg_ += std::min(1.0, 2 * dt / 0.3) * (use_ - useAvg_);  // (once per output sample)
  static const bool kDbg = std::getenv("PJ_HARM_DEBUG") != nullptr;
  if (kDbg && ++dbgN_ % 4800 == 0) std::fprintf(stderr, "harm: feet %.0f Pa, bass %.0f, treble %.0f, air %.2f L/s\n", pL_, pH_[0], pH_[1], useAvg_ * 1e3);
  const double air = kTreadAir && expression_ ? std::sqrt(std::max(useAvg_, 1e-9) / kUseRef) : 1.0;
  const double rate = std::clamp(air, 0.5, 1.6), depth = std::clamp(air, 0.6, 1.5);
  // (the wheel's tremolo at its own rate, whatever the air drawn: 1.8 x the usual stroke's, 3 dips a second)
  // Each stroke its own length (x1 +-8 %) and changeover's depth (x1 +-25 %), wandering slowly over the strokes
  // (two leaky integrators, ~2 and ~8 strokes, about 1/f), the left foot 5 % longer than the right.
  // PJ_HARM_UNEVEN x (0: two equal feet, every stroke alike, as before).
  static const double kUneven = knob("PJ_HARM_UNEVEN", 1.0);
  if (const bool left = tread_ >= 0.5; left != leftFoot_) {
    leftFoot_ = left;
    double w[2];
    for (int q = 0; q < 2; ++q) {
      strokeW_[q][0] = 0.6 * strokeW_[q][0] + 0.8 * feet_.sym();
      strokeW_[q][1] = 0.88 * strokeW_[q][1] + 0.475 * feet_.sym();
      w[q] = std::clamp(0.707 * 1.73 * (strokeW_[q][0] + strokeW_[q][1]), -2.0, 2.0);  // (rms ~1)
    }
    strokeLen_ = 1 + kUneven * (0.04 * w[0] + (left ? 0.025 : -0.025));
    strokeDepth_ = 1 + kUneven * 0.125 * w[1];
  }
  tread_ += dt / 0.6 / strokeLen_ * (rate + std::min(1.0, tremNow_) * (1.8 - rate));
  // (feet easing slowly to a softer chord (easeWind, 0.15 s) come back to their own quickness, or the tremolo on it is
  // smoothed to a third)
  if (tremNow_ > 0.01 && feetTau_ > 0.05) feetTau_ += std::min(1.0, dt / 0.3) * (0.05 - feetTau_);
  if (tread_ > 1) tread_ -= 1;
  const double ripple = (expression_ ? 0.03 * depth + 0.08 * tremNow_ : 0.003 + 0.008 * tremNow_) * strokeDepth_ * std::cos(4 * M_PI * tread_);
  const double want = (expression_ ? feetP_ : (feetP_ > 0 || !active_.empty() ? 800.0 : 0.0)) * (1 + ripple) - kSag * use_;
  const double aFeet = std::min(1.0, dt / std::max(expression_ ? feetTau_ : 0.05, 1e-3));
  // The two chambers' inlet valves: open (filling from the air space in ~2 ms), regulating down to the knee's
  // pressure as the reeds use the air (~10 ms).
  const bool dbl = doubleExpression();
  const double aUp = std::min(1.0, dt / 2e-3), aDown = std::min(1.0, dt / 10e-3);
  const double g = kRho / (4 * M_PI) * kOut;
  float mid[2], side[2];
  for (int sub = 0; sub < 2; ++sub) {
    pL_ += aFeet * (std::max(want, 0.0) - pL_);
    for (int h = 0; h < 2; ++h) {
      if (!dbl) { pH_[h] = pL_; continue; }
      const double t = std::min(pL_, set_[h]);
      pH_[h] += (t > pH_[h] ? aUp : aDown) * (t - pH_[h]);
    }
    double front = 0, backH[2] = {0, 0}, use = 0;
    double sFront = 0, sBackH[2] = {0, 0};  // (the same, by the keys' places along the chest)
    for (size_t a = 0; a < active_.size(); ++a) {
      Key& k = keys_[active_[a]];
      if (k.again > 0) {  // (struck again: shut, then the new stroke)
        k.open = std::max(0.0, k.open - dt / 5e-3);
        if ((k.again -= dt) <= 0) hammer(k, k.againVel);
      } else {
        k.open = std::clamp(k.open + (k.down ? 1 : -0.7) * k.speed * dt, 0.0, 1.0);
      }
      bool sounding = k.open > 0;
      const double chest = pH_[k.half];
      for (size_t i = 0; i < k.reeds.size(); ++i) {
        FreeReed& r = k.reeds[i];
        const double area = k.area[i] * k.open;
        if (area == 0 && r.quiet()) continue;
        sounding = true;
        const double y = k.voice * r.sampleDown(chest, area, 5e-3, k.q[i]);
        (k.back[i] ? backH[k.half] : front) += y;
        (k.back[i] ? sBackH[k.half] : sFront) += k.pan * y;
        use += std::fabs(r.palletFlow());
      }
      if (k.tickPos < k.tickLen) {  // (one sine period: the hammer's push and its return; no net air moved)
        const double y = k.tickAmp * std::sin(2 * M_PI * k.tickPos / k.tickLen);
        k.tickPos += 1;
        front += y;
        sFront += k.pan * y;
        sounding = true;
      }
      if (!sounding && !k.down) {
        active_[a] = active_.back();
        active_.pop_back();
        --a;
      }
    }
    use_ = use;
    // The back rows: through the Métaphone's shutters if drawn, then under each half's lid, shut or lifted.
    double back = 0, sBack = 0;
    for (int h = 0; h < 2; ++h) {
      double b = backH[h];
      if (metaphone_) {
        meta_[h] += aMeta_ * (b - meta_[h]);
        b = 0.63 * meta_[h];
        sMeta_[h] += aMeta_ * (sBackH[h] - sMeta_[h]);
        sBackH[h] = 0.63 * sMeta_[h];
      }
      const double gl = forte_ == 2 ? 1.0 : forte_ == 1 ? std::clamp((pH_[h] - 300) / 1200, 0.0, 1.0) : 0.0;
      lid_[h] += aLid_ * (gl - lid_[h]);
      back += (1 - lid_[h]) * b;
      sBack += (1 - lid_[h]) * sBackH[h];
      sFront += lid_[h] * sBackH[h];
      front += lid_[h] * b;  // (open: as loud as a front row, 1 against the closed path's 0.5)
    }
    // The front rows through the case's cloth and grille; the back rows under the closed lids.
    front_ += aFront_ * (front - front_);
    front2_ += aFront_ * (front_ - front2_);
    back1_ += aBack_ * (back - back1_);
    back2_ += aBack_ * (back1_ - back2_);
    mid[sub] = float(g * (front2_ + 0.5 * back2_));
    // (the side the same way out: the cloth, the lids; it was the pallets' bare flow, the raw buzz in opposite phase left
    // and right. PJ_HARM_SIDEBARE 1: so, as before. The bass to the left: left is the middle plus the side)
    sFront_ += aFront_ * (sFront - sFront_);
    sFront2_ += aFront_ * (sFront_ - sFront2_);
    sBack1_ += aBack_ * (sBack - sBack1_);
    sBack2_ += aBack_ * (sBack1_ - sBack2_);
    static const bool kBare = knob("PJ_HARM_SIDEBARE", 0) > 0;
    static const double kHand = knob("PJ_HARM_MIRROR", 0) > 0 ? 1 : -1;  // (1: the bass to the right, as before)
    side[sub] = float(kHand * g * 0.5 * (kBare ? sFront + sBack : sFront2_ + 0.5 * sBack2_));
  }
  last_ = downM_.process(mid[0], mid[1]);
  side_.push_back(float(outScale()) * downS_.process(side[0], side[1]));
  return finish(last_);
}

const float* HarmoniumModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

HarmoniumPlayer::HarmoniumPlayer(HarmoniumModel& m) : Performer(m), m_(m) {}

bool HarmoniumPlayer::breathController(double x) {
  static const bool kCc2 = knob("PJ_HARM_CC2", 1) > 0;
  if (!kCc2) return false;
  feetCtl_ = std::clamp(x, 0.0, 1.0);
  return true;
}

// The feet's pressure for a velocity (Pa): ~300 at the softest (the reeds, felt-damped in their
// cells, just speak) to ~2.2 kPa fortissimo (§8.3).
double HarmoniumPlayer::pressure(int velocity) const {
  if (feetCtl_ >= 0) {
    const double x = feetCtl_ * swell_;
    return x >= 0.1 ? 300 * fastPow(7.3, x) : 300 * fastPow(7.3, 0.1) * x / 0.1;
  }
  const double v = std::clamp(velocity / 127.0 + breathCtl_, 0.0, 1.2);
  // (CC 11: a share of the exponent, so that every part of the pedal's way moves a soft key's wind as a loud one's; under
  // a tenth on down to none)
  if (swell_ >= 1) return 300 * fastPow(7.3, v);
  return 300 * fastPow(7.3, v * fastPow(std::max(swell_, 0.1), 0.7)) * std::min(1.0, swell_ / 0.1);
}

bool HarmoniumModel::doubleExpression() {
  static const bool v = knob("PJ_HARM_DOUBLE", 1) > 0;
  return v;
}

int HarmoniumModel::halfOf(int midi) {
  while (midi < kLo) midi += 12;
  while (midi > kHi) midi -= 12;
  return midi >= 65 ? 1 : 0;  // (the split: E4 | F4)
}

// The double expression (research/reed_organ.md 2.2 item 4; 8.3 "double expression automatic"): the player's
// knees give each half of the keyboard its own wind, so a tune in one half sounds over a softer accompaniment in
// the other, and a soft key in one half no longer takes the other half's chord down or up. Within a half the
// feet's rule below (the tune leads, a soft inner key joining does not take the wind down). The feet tread for the
// louder half; the softer half's inlet valve regulates it down to its own. PJ_HARM_DOUBLE 0: one wind for both
// halves (both knee levers latched), as before 2026-12-05.
int HarmoniumPlayer::half(int midi) const { return HarmoniumModel::doubleExpression() ? HarmoniumModel::halfOf(midi) : 0; }

bool HarmoniumPlayer::sounds(int h) {
  for (int k = 0; k < 128; ++k)
    if ((down_[k] || sustained_[k]) && half(k) == h) return true;
  return false;
}

// A half's knee: out (its valve wide, the half on the feet's wind, their treading with it) when it is the louder
// half, else its regulator holding it at its own pressure.
// (and while the feet's wind is still over what its keys ask, after a louder note: the regulator brings it down at once.
// With Expression off the reservoir's wind is every key's. PJ_HARM_KNEEDOWN 0: only the feet, slowly, as before)
double HarmoniumPlayer::knee(int h) const {
  static const bool kDown = knob("PJ_HARM_KNEEDOWN", 1) > 0;
  const double p = pressure(vel_[h]);
  return vel_[h] >= feetVel_ && !(kDown && m_.expression() && m_.wind() > 1.2 * p) ? 1e9 : p;
}

void HarmoniumPlayer::noteOn(int midi, int velocity) {
  const bool chord = now_ - lastOnAt_ < 0.03;  // (keys struck together: one chord, its loudest the wind)
  articulate(midi, velocity, held_ > 0);
  note_ = midi;
  blowing_ = true;
  // One wind for every reed of a half (the chamber). The feet shape the tune: a key at or above the top one
  // sounding in its half leads the wind, softer or louder; an inner or bass key joining moves it only if louder (a
  // soft one sounds in the chord's wind and does not take it down). (PJ_HARMONIUM_LASTKEY=1: the last key decides
  // it for all, as before.)
  static const bool kLast = knob("PJ_HARMONIUM_LASTKEY", 0) > 0;
  const int h = half(midi);
  const bool was = sounds(h);
  int top = -1;
  for (int k = 0; k < 128; ++k)
    if (k != (midi & 127) && (down_[k] || sustained_[k]) && half(k) == h) top = k;
  const int before = kLast || !was || (midi >= top && !chord) ? 0 : vel_[h];  // (the wind now: the last that led it)
  if (!down_[midi & 127]) ++held_;
  down_[midi & 127] = true;
  sustained_[midi & 127] = false;
  keyVel_[midi & 127] = velocity;
  if (velocity >= before) {
    vel_[h] = velocity;
    const double v = std::clamp(velocity / 127.0, 0.0, 1.0);
    const double tau = 0.06 - 0.045 * v;
    if (!HarmoniumModel::doubleExpression()) {
      feetVel_ = velocity;
      m_.setFeet(pressure(velocity), tau);
    } else {
      // (the feet for the louder half: up at once to a louder key, down only when no other half wants more)
      int v2 = velocity;
      if (sounds(1 - h)) v2 = std::max(v2, vel_[1 - h]);
      if (v2 != feetVel_ || velocity == v2) m_.setFeet(pressure(v2), tau);
      feetVel_ = v2;
      m_.setHalf(h, knee(h));
      m_.setHalf(1 - h, knee(1 - h));
    }
  }
  m_.press(midi, velocity);
}

bool HarmoniumPlayer::voicesKeys() const {
  static const bool on = knob("PJ_HARMONIUM_VOICEKEYS", 1) > 0;
  return on;
}

int HarmoniumPlayer::windVel(int h) {
  int v = 0;
  for (int k = 0; k < 128; ++k)
    if ((down_[k] || sustained_[k]) && half(k) == h) v = std::max(v, keyVel_[k]);
  return v;
}

// (The keys that made the wind let go, the feet ease to the loudest left if that is softer, in ~0.15 s: a tread's
// length. A wind the tune took down stays down under a louder chord.)
void HarmoniumPlayer::easeWind() {
  static const bool kLast = knob("PJ_HARMONIUM_LASTKEY", 0) > 0;
  if (kLast) return;
  for (int h = 0; h < (HarmoniumModel::doubleExpression() ? 2 : 1); ++h) {
    const int w = windVel(h);
    if (w > 0 && w < vel_[h]) vel_[h] = w;
  }
  int v = 0;
  for (int h = 0; h < 2; ++h)
    if (sounds(h)) v = std::max(v, vel_[h]);
  if (v > 0 && v < feetVel_) {
    feetVel_ = v;
    m_.setFeet(pressure(v), 0.15);
  }
}

void HarmoniumPlayer::noteOff(int midi) {
  if (!down_[midi & 127]) return;
  down_[midi & 127] = false;
  --held_;
  if (hold_) {
    sustained_[midi & 127] = true;
    return;
  }
  m_.release(midi);
  easeWind();
}

void HarmoniumPlayer::setHold(bool h) {
  hold_ = h;
  if (h) return;
  for (int m = 0; m < 128; ++m)
    if (sustained_[m]) {
      sustained_[m] = false;
      m_.release(m);
    }
  easeWind();
}

void HarmoniumPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    bool any = held_ > 0;
    for (int k = 0; k < 128 && !any; ++k) any = sustained_[k];
    // The feet keep treading while keys sound (CC2 / channel pressure moves them); at rest they ease off.
    if (any) {
      m_.setFeetPressure(pressure(feetVel_));
      // (each half's knee: its own wind, CC 2 / CC 11 moving both; a half with no key keeps its last)
      if (HarmoniumModel::doubleExpression())
        for (int h = 0; h < 2; ++h) m_.setHalf(h, knee(h));
      rest_ = 0;
    } else {
      // (the pallets shut, no air goes: the wind stands between the notes of a phrase, a player's feet resting on it;
      // after 1.5 s it leaks away. PJ_HARM_STAND 0: it falls at once, as before)
      static const double kStand = knob("PJ_HARM_STAND", 1.5);
      rest_ += m / fs_;
      if (rest_ < kStand) m_.setFeet(std::max(std::min(300.0, pressure(feetVel_)), 0.8 * pressure(feetVel_)), 0.2);
      else m_.setFeet(0, kStand > 0 ? 0.5 : 0.2);
    }
    static const bool kWheel = knob("PJ_HARM_WHEEL", 1) > 0;
    m_.setTremolo(std::max(modWheel_, kWheel ? flutter_ : 0.0));
    m_.process(out + i, m);
  }
  blowing_ = !m_.asleep();
}

}  // namespace pajupilli
