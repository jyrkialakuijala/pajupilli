#include "fmsynth.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "knob.h"
#include "detune.h"
#include "maqam.h"

namespace pajupilli {

bool fmBass(const Instrument& inst) { return std::strcmp(inst.name, "fm-bass") == 0; }
bool fmPiano(const Instrument& inst) { return std::strcmp(inst.name, "electric-piano-2") == 0 || fmBass(inst); }

int& fmPianoOut() {
  static int out = -1;
  return out;
}

namespace {

// The factory bank ROM1A (yamahablackboxes.com, rom1a.syx, its checksum good), voice 11
// "E.PIANO 1", in the bank's packed form (128 bytes: operator 6 first, 17 bytes each; then the
// pitch envelope, algorithm, feedback, LFO, transpose, name).
const uint8_t kEPiano1[128] = {
    95, 29, 20, 50, 99, 95, 0, 0, 41, 0, 19, 0, 115, 24, 79, 2,
    0, 95, 20, 20, 50, 99, 95, 0, 0, 0, 0, 0, 0, 3, 0, 99,
    2, 0, 95, 29, 20, 50, 99, 95, 0, 0, 0, 0, 0, 0, 59, 24,
    89, 2, 0, 95, 20, 20, 50, 99, 95, 0, 0, 0, 0, 0, 0, 59,
    8, 99, 2, 0, 95, 50, 35, 78, 99, 75, 0, 0, 0, 0, 0, 0,
    59, 28, 58, 28, 0, 96, 25, 25, 67, 99, 75, 0, 0, 0, 0, 0,
    0, 83, 8, 99, 2, 0, 94, 67, 95, 60, 50, 50, 50, 50, 4, 6,
    34, 33, 0, 0, 56, 24, 69, 46, 80, 73, 65, 78, 79, 32, 49, 32,
};

struct OpParams {
  int rates[4], levels[4];
  int bp, ld, rd, lc, rc, rs, det, ams, kvs, ol, mode, fc, ff;
};
struct Voice {
  OpParams op[6];  // op[0] = operator 6
  int alg, fb, oks;
};

Voice unpack(const uint8_t* b) {
  Voice v{};
  for (int i = 0; i < 6; ++i) {
    const uint8_t* o = b + 17 * i;
    OpParams& p = v.op[i];
    for (int k = 0; k < 4; ++k) p.rates[k] = o[k], p.levels[k] = o[4 + k];
    p.bp = o[8], p.ld = o[9], p.rd = o[10];
    p.lc = o[11] & 3, p.rc = (o[11] >> 2) & 3;
    p.rs = o[12] & 7, p.det = o[12] >> 3;
    p.ams = o[13] & 3, p.kvs = (o[13] >> 2) & 7;
    p.ol = o[14];
    p.mode = o[15] & 1, p.fc = (o[15] >> 1) & 31;
    p.ff = o[16];
  }
  v.alg = b[110] & 31;  // (0-based: 4 is algorithm 5)
  v.fb = b[111] & 7;
  v.oks = (b[111] >> 3) & 1;
  return v;
}

const Voice& voice() {
  // (The rendering is this voice's: algorithm 5, three pairs of a modulator on a carrier, no operator's level moved by the
  // LFO, no fixed frequency. Another voice's bytes would be unpacked and played as if they were so: refused.)
  static const Voice v = [] {
    const Voice u = unpack(kEPiano1);
    bool same = u.alg == 4;
    for (const OpParams& p : u.op) same = same && p.ams == 0 && p.mode == 0;
    if (!same) {
      std::fprintf(stderr, "fmsynth.cc: the voice is not one of algorithm 5 with ratio frequencies and no amplitude modulation\n");
      std::abort();
    }
    return u;
  }();
  return v;
}

// BASS 1 (research/bass_section.md 8.2, read from the factory bank): operator 6 first. Rates, levels; break point, left and
// right depth, left and right curve (0 -LIN, 3 +LIN); rate scaling, detune (7: none), amplitude modulation, velocity, level;
// ratio mode, coarse (0: x 0.5), fine.
const Voice& bassVoice() {
  static const Voice v = {{
      {{94, 56, 24, 55}, {93, 28, 0, 0}, 0, 0, 0, 0, 0, 1, 7, 0, 7, 85, 0, 9, 0},
      {{99, 0, 0, 0}, {99, 0, 0, 0}, 52, 75, 0, 0, 0, 7, 7, 0, 3, 62, 0, 0, 0},
      {{90, 42, 7, 55}, {90, 30, 0, 0}, 0, 0, 0, 0, 0, 5, 7, 0, 5, 93, 0, 5, 0},
      {{88, 96, 32, 30}, {79, 65, 0, 0}, 0, 0, 0, 0, 0, 6, 7, 0, 3, 99, 0, 0, 0},
      {{99, 20, 0, 0}, {99, 0, 0, 0}, 41, 0, 0, 0, 0, 7, 7, 0, 0, 80, 0, 0, 0},
      {{95, 62, 17, 58}, {99, 95, 32, 0}, 36, 57, 14, 3, 0, 7, 7, 0, 0, 99, 0, 0, 0},
  }, 15, 7, 1};
  return v;
}

// --- The FM synth's tables and scalings (MSFA: env.cc, fmsynthnote.cc).

int scaleOutLevel(int l) {
  static const int kLut[20] = {0, 5, 9, 13, 17, 20, 23, 25, 27, 29, 31, 33, 35, 37, 39, 41, 42, 43, 45, 46};
  return l >= 20 ? 28 + l : kLut[l];
}

int scaleVelocity(int velocity, int sensitivity) {
  static const uint8_t kVel[64] = {0,   70,  86,  97,  106, 114, 121, 126, 132, 138, 142, 148, 152, 156, 160, 163,
                                   166, 170, 173, 174, 178, 181, 184, 186, 189, 190, 194, 196, 198, 200, 202, 205,
                                   206, 209, 211, 214, 216, 218, 220, 222, 224, 225, 227, 229, 230, 232, 233, 235,
                                   237, 238, 240, 241, 242, 243, 244, 246, 246, 248, 249, 250, 251, 252, 253, 254};
  const int v = kVel[std::clamp(velocity, 0, 127) >> 1] - 239;
  return ((sensitivity * v + 7) >> 3) << 4;
}

int scaleRate(int midi, int sensitivity) {
  const int x = std::min(31, std::max(0, midi / 3 - 7));
  return (sensitivity * x) >> 3;
}

int scaleCurve(int group, int depth, int curve) {
  static const uint8_t kExp[33] = {0,  1,  2,  3,  4,  5,   6,   7,   8,   9,   11,  14,  16,  19,  23,  27, 33,
                                   39, 47, 56, 66, 80, 94, 110, 126, 142, 158, 174, 190, 206, 222, 238, 250};
  int scale;
  if (curve == 0 || curve == 3) scale = (group * depth * 329) >> 12;  // linear
  else scale = (kExp[std::min(group, 32)] * depth * 329) >> 15;       // exponential
  return curve < 2 ? -scale : scale;
}

int scaleLevel(int midi, int bp, int ld, int rd, int lc, int rc) {
  const int offset = midi - bp - 17;
  return offset >= 0 ? scaleCurve((offset + 1) / 3, rd, rc) : scaleCurve(-(offset - 1) / 3, ld, lc);
}

// log2 of a frequency, 2^24 an octave.
int32_t logOf(double hz) { return int32_t(std::lround(std::log2(hz) * (1 << 24))); }

// The operator's frequency (mode 0: a ratio). The detune as Dexed measured it on an FM synth.
int32_t oscFreq(double noteHz, const OpParams& p) {
  int32_t lf = logOf(noteHz);
  if (p.mode == 0) {
    const double ratio = 0.0209 * std::exp(-0.396 * (double(lf) / (1 << 24))) / 7;
    lf += int32_t(ratio * lf * (p.det - 7));
    lf += p.fc == 0 ? -(1 << 24) : logOf(p.fc);  // (coarse 0: x 0.5)
    if (p.ff) lf += int32_t(std::floor(24204406.323123 * std::log(1 + 0.01 * p.ff) + 0.5));
  } else {
    // fixed: 10^(coarse & 3) Hz, then the fine steps (not used by this voice)
    lf = int32_t((4458616LL * ((p.fc & 3) * 100 + p.ff)) >> 3);
    lf += p.det > 7 ? 13457 * (p.det - 7) : 0;
  }
  return lf;
}

int32_t exp2q24(int32_t x) { return int32_t(std::lround(std::exp2(double(x) / (1 << 24)) * (1 << 24))); }

constexpr int kSinBits = 12;
float sinTable[(1 << kSinBits) + 1];
const bool kSinInit = [] {
  for (int i = 0; i <= (1 << kSinBits); ++i) sinTable[i] = float(std::sin(2 * M_PI * i / (1 << kSinBits)));
  return true;
}();

// sin of a phase (2^24 a cycle), 2^24 = 1.
inline int32_t sinQ24(uint32_t phase) {
  const uint32_t p = phase & 0xffffff;
  const uint32_t i = p >> (24 - kSinBits);
  const float f = float(p & ((1 << (24 - kSinBits)) - 1)) * (1.0f / (1 << (24 - kSinBits)));
  return int32_t((sinTable[i] + f * (sinTable[i + 1] - sinTable[i])) * float(1 << 24));
}

constexpr int kLevelThresh = 1120;  // (MSFA: an operator below this gain, both ends of the block, is silent)

}  // namespace

// --- The envelope (MSFA's Env, its steps at 44.1 kHz rescaled to our rate).

void FmSynthModel::Env::init(const int r[4], const int l[4], int ol, int rs, double scale) {
  for (int i = 0; i < 4; ++i) rates[i] = r[i], levels[i] = l[i];
  outlevel = ol;
  rateScaling = rs;
  incScale = scale;
  level = 0;
  down = true;
  advance(0);
}

void FmSynthModel::Env::advance(int i) {
  ix = i;
  if (ix < 4) {
    int actual = scaleOutLevel(levels[ix]) >> 1;
    actual = (actual << 6) + outlevel - 4256;
    actual = std::max(actual, 16);
    target = actual << 16;
    rising = target > level;
    int qrate = (rates[ix] * 41) >> 6;
    qrate = std::min(qrate + rateScaling, 63);
    const int32_t raw = (4 + (qrate & 3)) << (2 + 6 + (qrate >> 2));
    inc = int32_t(raw * incScale);
  }
}

int32_t FmSynthModel::Env::step() {
  if (ix < 3 || (ix < 4 && !down)) {
    if (rising) {
      constexpr int32_t kJump = 1716;
      if (level < (kJump << 16)) level = kJump << 16;
      level += ((((17 << 24) - level) >> 24) * inc);
      if (level >= target) {
        level = target;
        advance(ix + 1);
      }
    } else {
      level -= inc;
      if (level <= target) {
        level = target;
        advance(ix + 1);
      }
    }
  }
  return level;
}

void FmSynthModel::Env::keyDown(bool d) {
  if (down != d) {
    down = d;
    advance(d ? 0 : 3);
  }
}

// --- The model.

FmSynthModel::FmSynthModel(const Instrument& inst) : Tube(inst) {
  (void)kSinInit;
  bass_ = fmBass(inst);
  // The line out's high-pass. Algorithm 5's pairs 6 -> 5 (detunes +7 and -7) and 2 -> 1 (+3) put a
  // sideband at their detunes' difference, ~1-3 Hz: a slow swing of the line, 15-27 dB under the note
  // (weaknesses.md 2.7). The FM synth's output capacitor and whatever it plays into (a desk's input, a
  // DI, an amplifier) take it: 12 Hz, 2nd order (PJ_FMPIANO_HP; 0: none, as before 2026-12-05).
  {
    const double fc = knob("PJ_FMPIANO_HP", 12);
    if (fc > 0) {
      const double w = 2 * M_PI * fc / inst.fs, cw = std::cos(w), al = std::sin(w) / (2 * M_SQRT1_2);
      const double a0 = 1 + al;
      hpB_[0] = (1 + cw) / 2 / a0, hpB_[1] = -(1 + cw) / a0, hpB_[2] = (1 + cw) / 2 / a0;
      hpA_[0] = -2 * cw / a0, hpA_[1] = (1 - al) / a0;
      hp_ = true;
    }
  }
  out_ = std::clamp(int(knob("PJ_FMPIANO_OUT", fmPianoOut() >= 0 ? fmPianoOut() : 2)), 2, 4);
  if (out_ == 3) {
    // The line out (low impedance, flat) into the clean combo, its DI 30 % under it, lined up with
    // the mic (as the tine piano's); the line's level x PJ_FMPIANO_AMPIN in volts: a fortissimo
    // chord near the combo's stages' knees.
    GuitarAmp::Preset p = GuitarAmp::cleanCombo();
    p.name = "fm-combo";
    p.blend = knob("PJ_FMPIANO_BLEND", 0.3);
    p.diAlign = true;
    p.hpOut = 10;
    amp_.reset(new GuitarAmp(inst.fs, p));
    amp_->connect({1e-3, 600, 10e-12, 1e6}, 100e-12);
    drive_ = knob("PJ_FMPIANO_AMPIN", 0.32);
    trim_ = std::pow(10.0, knob("PJ_FMPIANO_COMBO_DB", -0.4) / 20) / drive_;
  } else if (out_ == 4) {
    // The Leslies fed the line x PJ_FMPIANO_LESIN (a fortissimo chord into the amps' knees, as the
    // tine piano's), the two together as loud as one (0.54).
    les_.setup(inst.fs, Stream::kRotaryFmFlaws, Stream::kRotaryFmParts);  // (its own entries, apart from the tine piano's; the voice's pair: seed)
    drive_ = 0.54 * knob("PJ_FMPIANO_LESIN", 1.3);
    trim_ = std::pow(10.0, knob("PJ_FMPIANO_LESLIE_DB", 0.8) / 20);
  }
}

void FmSynthModel::resetAir() {
  Tube::resetAir();
  notes_.clear();
  pos_ = 64;
  hpZ_[0] = hpZ_[1] = 0;
  if (amp_) amp_->reset();
  les_.reset();
  last_ = 0;
  side_.clear();
}

const float* FmSynthModel::takeSide(int n) {
  if (out_ != 4) return nullptr;
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

void FmSynthModel::retune(Note& n) {
  const double k = std::exp2(bend_ / 12.0);
  for (Gen& g : n.gens)
    for (Op& o : g.op) o.freq = int32_t(std::lround(std::exp2(double(o.logfreq) / (1 << 24)) * k / instrument().fs * (1 << 24)));
}

void FmSynthModel::keyOn(int midi, int velocity) {
  // How many generators (the unison of a piano's strings): one in the bass, two low, three from
  // the middle up (PJ_DX_ONE, PJ_DX_TWO: the lowest key with two, with three); 1/7 Hz apart
  // (PJ_DX_SPREAD x); their output levels (+-half a step: 0.4 dB) and envelope speeds (+-3 %)
  // their own (PJ_DX_VARY x; the bass's one generator is the FM synth's own).
  // (PJ_DX_ONE: where one generator ends, PJ_DX_TWO: where two do)
  static const int kTwo = int(knob("PJ_DX_ONE", 36)), kThree = int(knob("PJ_DX_TWO", 48));
  static const double kSpread = knob("PJ_DX_SPREAD", 1.0) * detuneAll(), kVary = knob("PJ_DX_VARY", 1.0);
  static const int kMax = int(knob("PJ_DX_POLY", 32));  // notes at once (the FM synth's 16 voices; here more)
  const Voice& v = bass_ ? bassVoice() : voice();
  // (the bass: the note played two octaves up, the voice transposed one down for its scalings, its operators at half the key's)
  const int at = bass_ ? std::min(midi + 12, 127) : midi;
  const int ng = bass_ || midi < kTwo ? 1 : midi < kThree ? 2 : 3;
  // A key struck again: its sounding note goes on in its release, a new one starts (as on an FM synth).
  for (Note& n : notes_)
    if (n.midi == midi && n.down) {
      n.down = false;
      for (Gen& g : n.gens)
        for (Op& o : g.op) o.env.keyDown(false);
    }
  if (int(notes_.size()) >= kMax) {  // steal the quietest released note (else quietest held) to avoid clicks
    static const bool kQuietSteal = knob("PJ_DX_STEAL_QUIET", 1) > 0;
    if (kQuietSteal) {
      auto level = [](const Note& nt) {
        double s = 0;
        for (const Gen& g : nt.gens) s += double(g.op[1].gain) + double(g.op[3].gain) + double(g.op[5].gain);
        return s * nt.norm;
      };
      auto best = notes_.begin();
      bool bestRel = !best->down;
      double bestLvl = level(*best);
      for (auto it = notes_.begin() + 1; it != notes_.end(); ++it) {
        const bool rel = !it->down;
        const double lvl = level(*it);
        if ((rel && !bestRel) || (rel == bestRel && lvl < bestLvl)) {
          best = it;
          bestRel = rel;
          bestLvl = lvl;
        }
      }
      notes_.erase(best);
    } else {
      auto it = std::find_if(notes_.begin(), notes_.end(), [](const Note& n) { return !n.down; });
      notes_.erase(it != notes_.end() ? it : notes_.begin());
    }
  }
  // The generators struck together, as a piano's unison is (PJ_DX_INPHASE; 0: each generator's
  // operators at their own free-running phases, as before 2026-12-05): each operator's phase drawn
  // once for the key's generators, which then drift apart at their 1/7 Hz. With the phases apart the
  // three carriers' sum depended on the draw (the same key, the same velocity: -30 .. -24 dB, a slow
  // or cancelled start); together it is one voice's at first, the unison's beat over the seconds.
  // Their sum then coherent: each at 1 / n (the mean level kept; apart, 1 / sqrt(n)).
  static const bool kInPhase = knob("PJ_DX_INPHASE", 1) > 0;
  uint32_t phase0[6];
  for (uint32_t& p : phase0) p = uint32_t(rng_.next() >> 40);  // (24 bits)
  Note n;
  n.midi = midi;
  n.gens.resize(ng);
  n.norm = kInPhase ? 1.0 / ng : 1 / std::sqrt(double(ng));
  const double f0 = tunedHz(midi) * (bass_ ? 2 : 1);
  const double kRateScale = 44100.0 / instrument().fs;
  for (int gi = 0; gi < ng; ++gi) {
    Gen& g = n.gens[gi];
    // the generator's own ways: fixed per key and generator (a stream seeded by the two)
    Rng r(streamSeed(Stream::kFmGenerator, uint32_t(midi), uint32_t(gi)));
    auto u = [&r] { return r.sym(); };  // -1 .. 1
    // (in hertz: src/detune.h). Struck together, each key's generators drift apart each by its own
    // share, x 1 +- PJ_DX_SPREADVAR (0.35; 0 apart, as before): equal and opposite, the three summed to
    // nothing at 7/3 s on every key alike (-20 dB at 2-2.5 s, C5).
    static const double kSpreadVar = knob("PJ_DX_SPREADVAR", kInPhase ? 0.35 : 0.0);
    const double var = kSpreadVar > 0 ? 1 + kSpreadVar * Rng(streamSeed(Stream::kFmUnisonSpread, uint32_t(midi), uint32_t(gi))).sym() : 1.0;
    const double dHz = ng > 1 ? kSpread * eitherSide(gi, ng) / 7.0 * var : 0.0;
    const double vary = ng > 1 ? kVary : 0.0;
    for (int i = 0; i < 6; ++i) {
      const OpParams& p = v.op[i];
      Op& o = g.op[i];
      int ol = scaleOutLevel(p.ol);
      ol += scaleLevel(at, p.bp, p.ld, p.rd, p.lc, p.rc);
      ol = std::min(127, ol);
      ol = ol << 5;
      ol += scaleVelocity(velocity, p.kvs);
      ol += int(std::lround(vary * 16 * u()));
      ol = std::max(0, ol);
      o.env.init(p.rates, p.levels, ol, scaleRate(at, p.rs), kRateScale * std::exp(vary * 0.03 * u()));
      o.logfreq = oscFreq(f0 + dHz, p);
      // Key sync off: each operator's phase wherever its free-running oscillator is.
      o.phase = v.oks ? 0 : kInPhase ? phase0[i] : uint32_t(rng_.next() >> 40);  // (24 bits)
      o.gain = 0;
    }
  }
  retune(n);
  notes_.push_back(std::move(n));
}

void FmSynthModel::keyOff(int midi) {
  for (Note& n : notes_)
    if (n.midi == midi && n.down) {
      n.down = false;
      for (Gen& g : n.gens)
        for (Op& o : g.op) o.env.keyDown(false);
    }
}

void FmSynthModel::setBend(double semitones) {
  if (semitones == bend_) return;
  bend_ = semitones;
  for (Note& n : notes_) retune(n);
}

// One block of 64 samples (the envelopes step once a block, as the FM synth's do in MSFA's engine).
void FmSynthModel::block() {
  constexpr int N = 64;
  std::fill(buf_, buf_ + N, 0.0f);
  const Voice& v = bass_ ? bassVoice() : voice();
  const int fbShift = v.fb ? 8 - v.fb : 16;
  for (Note& n : notes_) {
    bool sounding = false;
    for (Gen& g : n.gens) {
      int32_t g1[6], dg[6];
      bool on[6];
      for (int i = 0; i < 6; ++i) {
        Op& o = g.op[i];
        const int32_t level = o.env.step();
        const int32_t g2 = exp2q24(level - (14 << 24));
        g1[i] = o.gain;
        dg[i] = (g2 - o.gain + (N >> 1)) >> 6;
        on[i] = o.gain >= kLevelThresh || g2 >= kLevelThresh;
        o.gain = g2;
      }
      if (on[5] || (!bass_ && (on[1] || on[3]))) sounding = true;
      // Algorithm 5: 6 (feedback) -> 5, 4 -> 3, 2 -> 1; carriers 1, 3, 5.
      Op* op = g.op;
      int32_t gg[6] = {g1[0], g1[1], g1[2], g1[3], g1[4], g1[5]};
      int32_t y0 = g.fb[0], y = g.fb[1];
      for (int s = 0; s < N; ++s) {
        for (int i = 0; i < 6; ++i) gg[i] += dg[i];
        // operator 6, on itself
        int32_t m6 = 0;
        if (on[0]) {
          const int32_t sfb = (y0 + y) >> (fbShift + 1);
          y0 = y;
          y = int32_t((int64_t(sinQ24(op[0].phase + sfb)) * gg[0]) >> 24);
          m6 = y;
        } else {
          y0 = y = 0;
        }
        int64_t out = 0;
        if (bass_) {  // algorithm 16: 6 (feedback) -> 5, 4 -> 3; 5, 3 and 2 -> 1, the carrier
          auto op1 = [&](int i, int32_t mod) { return on[i] ? int32_t((int64_t(sinQ24(op[i].phase + mod)) * gg[i]) >> 24) : 0; };
          const int32_t m5 = op1(1, m6), m3 = op1(3, op1(2, 0)), m2 = op1(4, 0);
          buf_[s] += float(double(op1(5, m5 + m3 + m2)) * n.norm * (1.0 / (1 << 24)));
          for (int i = 0; i < 6; ++i) op[i].phase += op[i].freq;
          continue;
        }
        if (on[1]) out += (int64_t(sinQ24(op[1].phase + m6)) * gg[1]) >> 24;
        const int32_t m4 = on[2] ? int32_t((int64_t(sinQ24(op[2].phase)) * gg[2]) >> 24) : 0;
        if (on[3]) out += (int64_t(sinQ24(op[3].phase + m4)) * gg[3]) >> 24;
        const int32_t m2 = on[4] ? int32_t((int64_t(sinQ24(op[4].phase)) * gg[4]) >> 24) : 0;
        if (on[5]) out += (int64_t(sinQ24(op[5].phase + m2)) * gg[5]) >> 24;
        for (int i = 0; i < 6; ++i) op[i].phase += op[i].freq;
        buf_[s] += float(double(out) * n.norm * (1.0 / (1 << 24)));
      }
      g.fb[0] = y0;
      g.fb[1] = y;
    }
    n.quiet = sounding ? 0 : n.quiet + 1;
  }
  // A note whose carriers are all silent (released, or decayed while held: E.PIANO 1's sustain
  // levels are 0) ends.
  notes_.erase(std::remove_if(notes_.begin(), notes_.end(), [](const Note& n) { return n.quiet > 4; }), notes_.end());
}

float FmSynthModel::sample() {
  if (pos_ >= 64) {
    block();
    pos_ = 0;
  }
  // (0.25: three carriers at full gain, x 2 each, sum to 6; levels.py sets the instrument's level)
  float x = 0.25f * buf_[pos_++];
  if (hp_) {  // (transposed direct form II)
    const double y = hpB_[0] * x + hpZ_[0];
    hpZ_[0] = hpB_[1] * x - hpA_[0] * y + hpZ_[1];
    hpZ_[1] = hpB_[2] * x - hpA_[1] * y;
    x = float(y);
  }
  if (out_ == 3) {
    last_ = float(trim_ * amp_->process(float(drive_ * x)));
  } else if (out_ == 4) {
    double l, r, sum;
    if (les_.process(float(drive_ * x), l, r, sum)) {
      // Into the room: the pair's early sound from the cabinets' paths; the late field the rays' mean.
      static const double kRoomDb = knob("PJ_FMPIANO_LESROOM_DB", 1.7);
      const double g = trim_ * std::pow(10.0, kRoomDb / 20);
      les_.queueEarly(float(g * l * outScale()), float(g * r * outScale()));
      last_ = float(g * sum / Rotary::kRays);
      side_.push_back(0);
      return finish(last_);
    }
    l *= trim_, r *= trim_;
    side_.push_back(float(outScale() * 0.5 * (l - r)));
    last_ = float(0.5 * (l + r));
  } else {
    last_ = x;
  }
  return finish(last_);
}

// --- The player.

FmSynthPlayer::FmSynthPlayer(FmSynthModel& m) : Performer(m), m_(m) {}

void FmSynthPlayer::noteOn(int midi, int velocity) {
  if (midi < 0 || midi > 127) return;
  articulate(midi, velocity, false);
  keyDown_[midi] = sounding_[midi] = true;
  note_ = midi;
  blowing_ = true;
  // (the director's accent: a harder touch)
  m_.keyOn(midi, std::clamp(int(std::lround(velocity * hardness_)), 1, 127));
}

void FmSynthPlayer::noteOff(int midi) {
  if (midi < 0 || midi > 127) return;
  keyDown_[midi] = false;
  if (!hold_) {
    m_.keyOff(midi);
    sounding_[midi] = false;
  }
}

void FmSynthPlayer::setHold(bool h) {
  hold_ = h;
  if (!h)
    for (int k = 0; k < 128; ++k)
      if (sounding_[k] && !keyDown_[k]) {
        m_.keyOff(k);
        sounding_[k] = false;
      }
}

// The voice's LFO (bytes 112-116: speed 34, sine, pitch sensitivity 3), its rate as the FM synth's
// (MSFA lfo.cc: speed 34, 5.6 Hz). The mod wheel brings it to the pitch as the FM synth's wheel assigned
// to pitch does, at once (the LFO's delay is its own depth's, 0 in this voice); full wheel +-50 c
// (PJ_FMPIANO_WHEEL_C: General MIDI's mod wheel, a wheel range of ~33 at this voice's sensitivity 3).
// 0: the wheel does nothing on di and combo (as before 2026-12-05).
static double fmLfoHz() {
  const int rate = kEPiano1[112];
  int sr = rate == 0 ? 1 : (165 * rate) >> 6;
  sr *= sr < 160 ? 11 : 11 + ((sr - 160) >> 4);
  return sr * 25190424.0 / 4294967296.0;
}

void FmSynthPlayer::render(float* out, int n) {
  constexpr int kBlock = 64;
  static const double kWheelC = knob("PJ_FMPIANO_WHEEL_C", 50), kLfoHz = fmLfoHz();
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    static const bool kMod = knob("PJ_FMPIANO_MODWHEEL", 1) > 0;
    const double wheel = std::max(flutter_, kMod ? modWheel_ : 0.0);
    double vib = 0;  // (cents)
    if (!m_.rotary() && kWheelC > 0) {
      lfoPh_ += kLfoHz * m / fs_;
      lfoPh_ -= std::floor(lfoPh_);
      vib = kWheelC * std::clamp(wheel, 0.0, 1.0) * std::sin(2 * M_PI * lfoPh_);
    }
    m_.setBend(2.0 * tailRoll(std::find(sounding_, sounding_ + 128, true) != sounding_ + 128) + vib / 100);
    m_.setRotaryFast(wheel >= 0.5);  // (the mod wheel: fast from 64, as the organ's)
    m_.process(out + i, m);
  }
  blowing_ = !m_.asleep();
}

}  // namespace pajupilli
