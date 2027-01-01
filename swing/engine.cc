// Pajupilli swing: a dance band's reed section over its rhythm section, all pajupilli's own players, in a ballroom, as heard there or as
// a record of about 1940 kept it. One instance, called through the sw_ functions at the end (a page's worker, or render.cc).
//
// A bar is written down when the one before it is nearly over: the voicing (reeds.h), who comes when, how loud. So a change of the voicing or of
// the time is heard from the next bar on; the levels, the section's swell and the record at once.
//
// The page has three of these, each on a processor core of its own: the reeds and voices, the rhythm section, the brass (sw_init's part). All write down the
// whole band from the same seed, so they agree on every moment; the settings must reach both before the same sw_render. The room is linear:
// its parts are added (sw_in), and then the record is cut of the sum (sw_finish).
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>

#include "../src/bassinst.h"
#include "../src/guitarinst.h"
#include "../src/hihatinst.h"
#include "../src/horn.h"
#include "../src/hornplayer.h"
#include "../src/jazzguitar.h"
#include "../src/kick.h"
#include "../src/reed.h"
#include "../src/reedplayer.h"
#include "../src/rng.h"
#include "../src/room.h"
#include "../src/songclock.h"
#include "barbershop.h"
#include "brass.h"
#include "dances.h"
#include "endings.h"
#include "moves.h"
#include "phrasing.h"
#include "reeds.h"
#include "registry.h"
#include "scenes.h"
#include "solo.h"
#include "song.h"
#include "traps.h"
#include "snap.h"
#include "sayings.h"
#include "shout.h"
#include "tune.h"
#include "voices.h"
#include "vary.h"

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#define API extern "C" EMSCRIPTEN_KEEPALIVE
#else
#define API extern "C"
#endif

using namespace pajupilli;
using namespace swing;

namespace {
constexpr double kFs = 48000;
constexpr int kBlock = 32, kMost = 4096;    // (samples at once inside, and the most asked for from outside)
constexpr double kAhead = 0.08;             // s: every player is told this much early, less what each needs to speak
enum Seat { kBass = kReeds, kGuitar, kHat, kKick, kWhistle, kMezzo, kTenorMan, kMainMan, kBaritoneMan, kBassMan, kTrumpet, kTrapSeat = kTrumpet + kBrassMen, kSeats };  // (from kTrumpet on the brass, as brass.h has them)
constexpr int kHeard = kTrapSeat;  // (the seats with a place of their own in the room: the traps stand by the bass drum, and are heard from there)
constexpr int kPlayers = kWhistle;  // (the seats from here on have mouths, not instruments: voices.h; then the brass: brass.h, whose first trumpet has a ballad's last word too: endings.h; the last is the drummer's traps: traps.h)
constexpr double kRings = 0.45;  // s: so long a horn is computed after its note (0.3 s after it is 88 dB under the note, 0.4 s 110)
enum Front { kReedsLead, kWhistled, kDuet, kInTurn, kFronts, kImproviser };  // (who has the tune; in turn: a chorus each, the reeds the whistler's bridge; kImproviser: nobody, the clarinet plays his own, solo.h)

enum Param { kTempo, kSwing, kLate, kLoose, kVibrato, kSwell, kRecord, kRoom, kVoicing, kPhrasing, kBounce, kFront, kMove, kConnect, kEnergy, kHumour, kScene, kIntro, kDance, kHowEnds, kBrassPlays, kDrummer, kPunch, kSnaps, kShouts, kParams };
// Quarter notes a minute; the first eighth's share of a beat; s the reeds are behind the rhythm; 0 .. 1 how far the section is from
// one player; x the vibrato; 0 .. 1; 0 the ballroom .. 1 the record; 0 near the band .. 1 far in the room; reeds.h Voicing; phrasing.h: 0 every note alike
// and held, as an organ's .. 1 as written there .. 1.5 more; 0 the notes' full length .. 1 .. 1.5 short; Front;
// 0 the reeds sit still .. 1 they move as moves.h has it .. 1.5; 0 every note alone .. 1 joined into words where they belong together (phrasing.h).
// The song (song.h): 0 a ballad .. 1 fast and 0 serious .. 1 joking, either of which sets the tempo, the swing and the other manners above anew;
// the scene; 1 with its opening, its returns between the choruses and its glimpses in the tune, 0 the tune alone; the dance (dances.h), which sets the manners anew too;
// how it ends when it is told to (sw_end): endings.h, 0 as suits the song;
// the brass, 0 none .. 1 (brass.h); the drummer, 0 the same bar round and round .. 1 listening, with set-ups, fills and a lean (brass.h);
// the drums' and the brass's compressors, 0 none, a village band .. 1 a studio's (Punch, Evener, below; COMPRESSION.md);
// the singers' finger snaps on two and four, 0 none .. 1 (snap.h, snapping); the band's shouts, 0 none .. 1, as amplitude (shout.h, shoutsIn).
constexpr float kLow[kParams] = {50, 0.5f, -0.02f, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, kHigh[kParams] = {240, 0.75f, 0.06f, 1, 2, 1, 1, 1, kVoicings - 1, 1.5f, 1.5f, kFronts - 1, 1.5f, 1, 1, 1, kScenes - 1, 1, kDances - 1, kEndings - 1, 1, 1, 1, 1, 1};
float gParam[kParams] = {92, 0.64f, 0.012f, 0.35f, 1, 0.5f, 0.8f, 0.5f, kMiller, 1, 1, kInTurn, 1, 1, 0.34f, 0.5f, kTrainRide, 1, kSwingDance, kBySong, 0.6f, 0.6f, 0.5f, 0, 0};
float gLevel[kSeats] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
Character character() { return {gParam[kEnergy], gParam[kHumour], Scene(std::clamp(int(std::lround(gParam[kScene])), 0, int(kScenes) - 1)), Dance(std::clamp(int(std::lround(gParam[kDance])), 0, int(kDances) - 1))}; }

// The settings energy and humour decide (song.h), and what they make of them.
void setManner() {
  const Manner m = mannerOf(character());
  const std::pair<Param, double> to[] = {{kTempo, m.tempo}, {kSwing, m.swing}, {kLate, m.late}, {kLoose, m.loose}, {kVibrato, m.vibrato}, {kSwell, m.swell}, {kPhrasing, m.phrasing}, {kBounce, m.bounce}, {kMove, m.move}, {kConnect, m.connect}};
  for (const auto& [k, v] : to) gParam[k] = std::clamp(float(v), kLow[k], kHigh[k]);
}
float gOut[2 * kMost], gIn[2 * kMost];
float gPose[3 * kReeds];  // (rad to the listener's right, rad down, m up: the reeds, for the page)
int gKeys[kSeats];  // (the keys sounding, for the page: -1 none)

// A model's rate to 48 kHz where they stand as M to L (the tenor's 36 kHz, 3 to 4; the baritone's 24 kHz, 1 to 2; a trombone's 32 kHz, 2 to 3): a windowed
// sinc. A block of 32 is no whole number of a trombone's samples: at_ is how far into the next one the last block came (in 1 / L), and all of it is a sample late.
class Upsampler {
 public:
  explicit Upsampler(int rate) : L_(rate == 48000 ? 1 : rate == 36000 ? 4 : rate == 32000 ? 3 : 2), M_(rate == 36000 ? 3 : rate == 32000 ? 2 : 1), late_(rate == 32000) {
    const int n = L_ * kLong;
    h_.resize(size_t(n));
    for (int i = 0; i < n; ++i) {
      const double x = (i - 0.5 * (n - 1)) / L_, w = 2 * M_PI * (i + 0.5) / n;
      const double sinc = std::fabs(x) < 1e-9 ? 0.9 : std::sin(M_PI * 0.9 * x) / (M_PI * x);
      h_[size_t(i)] = float(sinc * (0.42 - 0.5 * std::cos(w) + 0.08 * std::cos(2 * w)));
    }
    past_.assign(kTaps + 1 + kBlock, 0.0f);
  }
  bool same() const { return L_ == 1; }
  int needed(int n) const { return (at_ + n * M_) / L_; }
  float* in() { return past_.data() + kTaps; }
  void out(float* y, int n) {
    for (int k = 0; k < n; ++k) {
      const int at = (at_ + k * M_) / L_, phase = (at_ + k * M_) % L_;
      const float* x = past_.data() + kTaps + at - late_;
      float s = 0;
      for (int t = 0; t < kLong; ++t) s += h_[size_t(t * L_ + phase)] * x[-t];
      y[k] = s;
    }
    const int m = needed(n);
    std::copy(past_.begin() + m, past_.begin() + m + kTaps, past_.begin());
    at_ = (at_ + n * M_) % L_;
  }

 private:
  static constexpr int kLong = 32, kTaps = kLong + 1;  // (the sinc's length; the past kept, one more for the late)
  int L_, M_, late_, at_ = 0;
  std::vector<float> h_, past_;
};

constexpr float kLeansIn = 1.5f;  // (a shouting singer's own sound to the room's: x 2.5, as from 0.4 of the way)
constexpr float kShoutGain = 0.014f;  // (at 1 the shout is about 4 dB over the band before it)
constexpr float kSnapGain = 0.45f;  // (a firm snap a metre away, Pa, to the band's level)
struct Player {
  std::unique_ptr<Tube> model;
  std::unique_ptr<Performer> hands;
  std::unique_ptr<Upsampler> up;
  std::unique_ptr<Mouth> mouth;
  std::unique_ptr<Fingers> fingers;  // (a singer's, whose mouth and hand are two places in the room)
  std::unique_ptr<Shouter> shouter;  // (who has a mouth free for it)
  float said[kBlock], snapped[kBlock];
  float gain = 1;
  double speaks = 0;  // s from being told to being heard
  bool reed = false, blown = false;  // (blown: a reed or a brass player)
  long long since = 0;               // (when it was last told a note)
  long long until = 0;               // (the brass: the tube still rings, and is worth computing)
  int key = -1;
  double detune = 0, late = 0, shake = 1;  // -1 .. 1, this player's own ways: the tuning, the time; x the vibrato's rate
  double size = 0;  // (-1 .. 1: how largely this player moves)
  BellMover mover;
  float arc = 0;                           // (the breath's swell now)
  float shouts = 1;                        // (how loud this one's line is)
  // The note's weight and how it gets lighter (phrasing.h): half of it the breath's, which darkens the tone with it (bodyCourseNext), and the breath's
  // reach is short on some notes: the other half this level's, through a leaky integrator.
  float weight = 0, taper = 0, grow = 0, len = 0, age = 0, air = 1;
  float even = 0;   // (dB: this key's own, where the instrument's keys are not equally loud)
  float scoop = 0;  // (cents the note is begun under its pitch: the lips come up to it)
  HornPlayer* horn = nullptr;  // (a brass player's hands, whose tongue can end a note)
  bool stab = false;
  bool joined = false;  // (from the last note on one breath: the level goes over to this note's in its own time, not at once)
  float x[kBlock];

  double level() const { return levelAt(weight, taper, grow, len > 0 ? age / len : 0); }
  // (3.2 dB back for what the notes give away by getting lighter: phrased or not, the section is as loud, by A-weighted power)
  void phrase(int n) {
    const float to = float(std::pow(10.0, (0.5 * level() + even + 3.2 * std::min(1.0f, gParam[kPhrasing])) / 20));
    static const float kSoon[2] = {float(1 - std::exp(-1 / (0.012 * kFs))), float(1 - std::exp(-1 / (0.045 * kFs)))};
    for (int k = 0; k < n; ++k) air += (to - air) * kSoon[joined], x[k] *= air;
    age += float(n / kFs);
  }
  void render(int n) {
    if (mouth) {
      mouth->render(x, n);
      for (int k = 0; k < n; ++k) x[k] = std::fabs(x[k]) < 1e6f ? x[k] * gain : 0;
      return;
    }
    if (!hands) { std::fill(x, x + n, 0.0f); return; }  // (the other part's, or idle)
    if (up->same()) hands->render(x, n);
    else hands->render(up->in(), up->needed(n)), up->out(x, n);
    for (int k = 0; k < n; ++k) {
      if (!(std::fabs(x[k]) < 1e6f)) x[k] = 0;
      x[k] *= gain;
    }
  }
};

// The bass drum, felt more than heard: seven soft strokes of the model, played once at the beginning, one a velocity, and two harder ones for the accents. (Two membranes and the
// air between them cost as much as the five reeds, for a sound 25 dB under them.)
class SoftKick {
 public:
  static constexpr int kSoftest = 27, kStrokes = 7, kHard[2] = {50, 66};
  explicit SoftKick(const Instrument& in, unsigned voice) {
    KickModel m(in);
    KickPlayer p(m);
    m.seed(voice), p.seed(voice);
    for (auto& s : strokes_) {
      s.resize(kLong);
      const int k = int(&s - strokes_.data());
      p.noteOn(36, k < kStrokes ? kSoftest + k : kHard[k - kStrokes]);
      for (int at = 0; at < kLong; at += kBlock) p.render(s.data() + at, kBlock);
      for (int k = 0; k < kFade; ++k) s[size_t(kLong - 1 - k)] *= 0.5f - 0.5f * float(std::cos(M_PI * k / kFade));
    }
  }
  void strike(int velocity) { next_ = (next_ + 1) & 3, on_[next_] = {&strokes_[size_t(velocity >= 58 ? kStrokes + 1 : velocity >= 42 ? kStrokes : std::clamp(velocity - kSoftest, 0, kStrokes - 1))], 0}; }
  void render(float* x, int n, float gain) {
    std::fill(x, x + n, 0.0f);
    for (auto& [s, at] : on_)
      if (s) {
        for (int k = 0; k < n && at < kLong; ++k, ++at) x[k] += gain * (*s)[size_t(at)];
        if (at >= kLong) s = nullptr;
      }
  }

 private:
  static constexpr int kLong = 28800, kFade = 9600;  // (0.6 s)
  std::array<std::vector<float>, kStrokes + 2> strokes_;
  std::array<std::pair<const std::vector<float>*, int>, 4> on_{};
  int next_ = 0;
};

// One second-order filter section (R. Bristow-Johnson's formulas), two channels.
struct Section2 {
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z[2][2] = {};
  void lowpass(double hz, double q) { set(hz, q, false); }
  void highpass(double hz, double q) { set(hz, q, true); }
  void set(double hz, double q, bool high) {
    const double w = 2 * M_PI * std::min(hz, 0.45 * kFs) / kFs, c = std::cos(w), al = std::sin(w) / (2 * q), a0 = 1 + al;
    b1 = float((high ? -(1 + c) : 1 - c) / a0), b0 = b2 = high ? -b1 / 2 : b1 / 2;
    a1 = float(-2 * c / a0), a2 = float((1 - al) / a0);
  }
  float run(float x, int ch) {
    float* s = z[ch];
    const float y = b0 * x + s[0];
    s[0] = b1 * x - a1 * y + s[1], s[1] = b2 * x - a2 * y;
    return y;
  }
};

// The hi-hat and the bass drum as one kit (COMPRESSION.md): one gain for both, 2.5 : 1, which lets the front of a stroke pass and is back when the next one
// comes (stroke), and under them the same drums crushed, 6 : 1, without their lows. In dB; the gains are found once a block and go there in a straight line.
inline float leakOf(int n, double tau) { return float(1 - std::exp(-n / (tau * kFs))); }  // (a leaky integrator's step over n samples)
inline float overBy(float x) { return x < -3 ? 0 : x > 3 ? x : (x + 3) * (x + 3) / 12; }    // (dB over a threshold, with a knee of 6 dB)
inline float gainOf(float db) { return std::pow(10.0f, -db / 20); }
struct Taken {  // dB taken, in two leaky integrators: `share` of it slow, which holds the loudness, the rest quick
  float quick = 0, slow = 0;
  float to(float want, float share, int n, double attack, double release) {
    slow += leakOf(n, share * want > slow ? 0.35 : 1.4) * (share * want - slow);
    quick += leakOf(n, want - slow > quick ? attack : release) * (want - slow - quick);
    return std::max(quick + slow, 0.0f);
  }
};
class Punch {
 public:
  void stroke(double next) { back_ = std::clamp((next - 0.03) / 3, 0.035, 0.30); }  // (s to the next stroke)
  void run(float* hat, float* kick, int n, float want) {
    if (want <= 0 && amount_ < 1e-3f) { *this = Punch{}; return; }
    float power = 0;
    for (int k = 0; k < n; ++k) power += (hat[k] + kick[k]) * (hat[k] + kick[k]);
    power /= float(n), level_ = std::max(power, level_ + leakOf(n, 0.008) * (power - level_));
    const float db = 10 * std::log10(level_ + 1e-12f), bus = overBy(db - (kLoud - 5)) * (1 - 1 / 2.5f), crush = overBy(db - (kLoud - 14)) * (1 - 1 / 6.0f);
    crushed_ += leakOf(n, crush > crushed_ ? 0.002 : 0.09) * (crush - crushed_);
    amount_ += leakOf(n, 0.01) * (want - amount_);
    const float gain = 1 + amount_ * (kMakeUp * gainOf(bus_.to(bus, kSlowly, n, 0.015, back_)) - 1), under = amount_ * kMakeUp * gainOf(crushed_);
    const float g0 = gain_, u0 = under_;
    for (int k = 0; k < n; ++k) {
      const float t = float(k + 1) / float(n), g = g0 + t * (gain - g0), u = u0 + t * (under - u0);
      hat[k] = g * hat[k] + u * high_.run(hat[k], 0), kick[k] = g * kick[k] + u * high_.run(kick[k], 1);
    }
    gain_ = gain, under_ = under;
  }

 private:
  static constexpr float kLoud = -23, kSlowly = 0.25f, kMakeUp = 0.933f;  // (the drums' loud moments here, dB; the slow integrator's share; so that they are as loud with it)
  static Section2 above() { Section2 s; s.highpass(130, M_SQRT1_2); return s; }
  Section2 high_ = above();
  double back_ = 0.1;
  Taken bus_;
  float level_ = 0, crushed_ = 0, amount_ = 0, gain_ = 1, under_ = 0;
};

// Three brass players as one: one gain for all, 2 : 1, so that their lead stays on top. The threshold is fixed: a shout stays louder than a background.
class Evener {
 public:
  explicit Evener(float loud, float makeUp) : loud_(loud), makeUp_(makeUp) {}
  void run(float* const* x, int n, float want) {
    if (want <= 0 && amount_ < 1e-3f) { *this = Evener(loud_, makeUp_); return; }
    float power = 0;
    for (int k = 0; k < n; ++k) { const float y = x[0][k] + x[1][k] + x[2][k]; power += y * y; }
    power /= float(n), level_ = std::max(power, level_ + leakOf(n, 0.020) * (power - level_));
    amount_ += leakOf(n, 0.01) * (want - amount_);
    const float took = took_.to(overBy(10 * std::log10(level_ + 1e-12f) - (loud_ - 5)) * 0.5f, 0.4f, n, 0.025, 0.12);
    const float gain = 1 + amount_ * (makeUp_ * gainOf(took) - 1), g0 = gain_;
    for (int p = 0; p < 3; ++p) for (int k = 0; k < n; ++k) x[p][k] *= g0 + float(k + 1) / float(n) * (gain - g0);
    gain_ = gain;
  }

 private:
  float loud_, makeUp_;  // (dB: the section's loud moments here; so that it is as loud with it)
  Taken took_;
  float level_ = 0, amount_ = 0, gain_ = 1;
};

// The record: one ribbon microphone (one channel), a cutter that reaches from about 90 Hz to 5.5 kHz and gives way when it is loud, and the
// shellac's own noise, pink, with a tick now and then. `amount` opens it up to the room as it is: the ends of the range move, not a mix of
// two sounds, which would comb.
class Record {
 public:
  explicit Record(uint64_t seed) : rng_(seed) {}
  void block(float* l, float* r, int n, float amount) {
    now_ += (amount - now_) * float(1 - std::exp(-n / (0.05 * kFs)));
    const double a = now_;
    const double lo = 15 * std::pow(6.0, a), hi = 20000 * std::pow(0.275, a);
    low_[0].highpass(lo, 0.541), low_[1].highpass(lo, 1.307), high_[0].lowpass(hi, 0.541), high_[1].lowpass(hi, 1.307);
    const float mono = float(a), hiss = 0.0011f * float(a), drive = 1.6f * float(a);
    for (int k = 0; k < n; ++k) {
      const float mid = 0.5f * (l[k] + r[k]);
      float y[2] = {l[k] + mono * (mid - l[k]), r[k] + mono * (mid - r[k])};
      // Pink noise: white through one-pole filters an octave or two apart (P. Kellet's).
      const float w = float(rng_.sym());
      p_[0] = 0.99765f * p_[0] + w * 0.0990460f, p_[1] = 0.96300f * p_[1] + w * 0.2965164f, p_[2] = 0.57000f * p_[2] + w * 1.0526913f;
      if (rng_.unit() < 5.0 / kFs) tick_ = float(0.02 * rng_.sym() / std::sqrt(0.02 + rng_.unit()));
      const float noise = hiss * (p_[0] + p_[1] + p_[2] + w * 0.1848f) + float(a) * tick_;
      tick_ *= 0.80f;
      for (int c = 0; c < 2; ++c) {
        float v = low_[1].run(low_[0].run(y[c], c), c);
        if (drive > 1e-3f) v = std::tanh(drive * v) / drive;
        y[c] = high_[1].run(high_[0].run(v + noise, c), c);
      }
      l[k] = y[0], r[k] = y[1];
    }
  }

 private:
  Rng rng_;
  float now_ = 0, p_[3] = {}, tick_ = 0;
  Section2 low_[2], high_[2];
};

// The last thing before the ear: nothing goes over 0.95, whoever comes in together. It looks 2 ms ahead (all of it is that much later), so the level is down
// when the peak arrives, and lets go through a leaky integrator. Under 0.95 the sound is as it came.
class Limiter {
 public:
  void block(float* l, float* r, int n) {
    static const float kBack = float(1 - std::exp(-1 / (0.08 * kFs)));
    for (int k = 0; k < n; ++k) {
      const float most = std::max(std::fabs(l[k]), std::fabs(r[k])), to = most > 0.95f ? 0.95f / most : 1.0f;
      if (to <= held_) held_ = to, wait_ = kAhead;
      else if (wait_ > 0) --wait_;
      else held_ += (1 - held_) * kBack;
      sum_ += double(held_) - gain_[size_t(at_)], gain_[size_t(at_)] = held_;
      std::swap(l[k], past_[0][size_t(at_)]), std::swap(r[k], past_[1][size_t(at_)]);
      at_ = (at_ + 1) % kAhead;
      const float g = float(std::min(1.0, sum_ / kAhead));
      l[k] *= g, r[k] *= g;
    }
  }

 private:
  static constexpr int kAhead = 96;
  std::array<float, kAhead> gain_ = [] { std::array<float, kAhead> a; a.fill(1); return a; }(), past_[2] = {};
  float held_ = 1;
  double sum_ = kAhead;
  int wait_ = 0, at_ = 0;
};

RoomSpec ballroom() { return {"ballroom", 5200, 1.35, 6.5}; }  // (m^3, s, m)
// Where they sit (m, left to right, from the middle): the reeds in the front row, the rhythm section to the left behind it; the singers a metre
// apart, the two who have solos in the middle: bass, tenor, lead, mezzo, baritone.
std::vector<double> places() { return {0.0, 0.0, 0.9, -0.95, 1.85, -1.9, -2.7, -3.4, 2.6, 2.95, 0.3, 1.0, -1.0, 0.0, 2.0, -2.0, 1.3, 0.7, 1.9, -0.2, 0.4, -0.8}; }

struct Shape { float weight = 0, taper = 0, len = 0; bool stab = false; float grow = 0, scoop = 0, even = 0; };  // (dB, dB, s: phrasing.h; stopped by the tongue)
struct Event { long long at; int seat, key, vel; Cue cue; double cents; Shape shape; Sung sung; Sound sound; };  // (vel 0: let go)

class Band {
 public:
  Band(uint64_t seed, int part) : part_(part), room_(ballroom(), places(), kFs), tune_(chorus()) {
    Rng root(seed);  // (one seed from outside; each stream's own is drawn from it)
    feel_.reseed(root.next()), walk_.reseed(root.next());
    record_ = std::make_unique<Record>(root.next());
    static const char* const kNames[kSeats] = {"clarinet", "alto-sax", "alto-sax", "tenor-sax", "tenor-sax", "baritone-sax", "double-bass", "jazz-guitar", "hi-hat", "jazz-kick-22"};
    for (int s = 0; s < kPlayers; ++s) {
      Player& p = band_[s];
      const Instrument& in = *bandInstrument(kNames[s]);
      p.reed = p.blown = s < kReeds;
      p.gain = float(in.gain * levelTrim(in)) * kBalance[s];
      p.speaks = p.reed ? 0.030 : s == kBass ? 0.035 : s == kGuitar ? 0.012 : s == kHat ? 0.002 : 0.006;
      p.detune = feel_.sym(), p.late = feel_.sym(), p.shake = 1 + 0.06 * feel_.sym();
      gKeys[s] = -1;
      if (!(part_ & (p.reed ? 1 : 2))) continue;
      if (p.reed) {
        auto* m = new Reed(in);
        p.model.reset(m), p.hands.reset(new ReedPlayer(*m));
        p.hands->setCalibration(reedCalibration(in));
        p.hands->setEar(true);
        m->beamOn(2, 1200, 2, 3500, 5, 0.2, 0, 48000);  // (as pajupilli's own turning saxophones)
        room_.setParts(s, m->parts(), m->partPlaces(), m->partLobes());
      } else if (s == kBass) {
        auto* m = new BassModel(in);
        p.model.reset(m), p.hands.reset(new BassPlayer(*m));
      } else if (s == kGuitar) {
        auto* m = new GuitarModel(in);
        p.model.reset(m), p.hands.reset(new JazzGuitarPlayer(*m));
      } else if (s == kHat) {
        auto* m = new HiHatModel(in);
        p.model.reset(m), p.hands.reset(hat_ = new HiHatPlayer(*m));
      } else {
        kick_ = std::make_unique<SoftKick>(in, unsigned(s + 1));
        continue;
      }
      p.up = std::make_unique<Upsampler>(int(in.fs));
      p.model->seed(unsigned(s + 1)), p.hands->seed(unsigned(s + 1));  // (each voice its own number: src/rng.h)
    }
    mind_.reseed(root.next());
    for (int s = 0; s < kReeds; ++s) band_[s].size = mind_.sym();
    parts_.assign(size_t(room_.partCount()), nullptr);
    static constexpr Voice kVoice[] = {{15.2, true, 64, 0.22, 34, 5.7}, {16.3, false, 64, 0.20, 9, 5.6}, {17.0, false, 60, 0.14, 24, 5.5}, {17.3, false, 57, 0.16, 8, 5.4}, {18.0, false, 48, 0.14, 7, 5.1}};
    for (int s = kPlayers; s < kTrumpet; ++s) {
      Player& p = band_[s];
      p.gain = kBalance[s], p.speaks = 0.035, p.late = mind_.sym(), gKeys[s] = -1;
      const uint64_t a = root.next(), b = root.next();
      if (!(part_ & 1)) continue;
      if (s == kWhistle) p.mouth = std::make_unique<Whistler>(a);
      else p.mouth = std::make_unique<Vocalist>(a, b, kVoice[s - kMezzo]);
    }
    const uint64_t traps = root.next();
    if (part_ & 2) traps_ = std::make_unique<TrapTable>(traps);
    gKeys[kTrapSeat] = -1;
    luck_.reseed(root.next());
    brass_.reseed(root.next()), drum_.reseed(root.next());
    for (int s = kTrumpet; s < kTrapSeat; ++s) {
      Player& p = band_[s];
      const bool slide = s >= kTrumpet + kTromboneOne;
      const Instrument& in = *bandInstrument(slide ? "trombone" : "trumpet");
      p.blown = true, p.gain = float(in.gain * levelTrim(in)) * kBalance[s], p.speaks = slide ? 0.060 : 0.040;
      p.late = brass_.sym(), p.detune = brass_.sym(), gKeys[s] = -1;
      if (!(part_ & 4)) continue;
      auto* m = new Horn(in);
      p.model.reset(m), p.hands.reset(p.horn = new HornPlayer(*m));
      p.hands->setCalibration(reedCalibration(in)), p.hands->setEar(true);
      p.up = std::make_unique<Upsampler>(int(in.fs));
      p.model->seed(unsigned(s + 1)), p.hands->seed(unsigned(s + 1));
      if (s != kTrumpet) p.model->vary(unsigned(s + 1)), p.hands->vary(unsigned(s + 1));  // (each an instrument and lips of their own)
    }
    snap_.reseed(root.next()), die_.reseed(root.next());
    static constexpr double kSmallHand[] = {1, 0.45, 0.35, 0.3, 0};  // (the mezzo's, the tenor's, the lead's, the baritone's, the bass's)
    for (int s = kMezzo; s < kTrumpet; ++s) {
      band_[s].fingers = std::make_unique<Fingers>(root.next(), kSmallHand[s - kMezzo]);
      if (part_ & 1) placeHand(s, true);
    }
    shout_.reseed(root.next());
    ways_.reseed(root.next());
    static constexpr struct { int seat; double cm; bool woman; double hz; } kShouters[] = {  // (the singers, the rhythm section, the trombones: the reeds have the next pickup, the trumpets rest their lips)
        {kMezzo, 15.2, true, 370}, {kTenorMan, 16.3, false, 240}, {kMainMan, 17.0, false, 215}, {kBaritoneMan, 17.3, false, 190}, {kBassMan, 18.0, false, 165},
        {kBass, 17.5, false, 180}, {kGuitar, 16.9, false, 205}, {kKick, 17.2, false, 225}, {kTrumpet + kTromboneOne, 17.1, false, 210}, {kTrumpet + kTromboneTwo, 16.6, false, 230}, {kTrumpet + kTromboneThree, 17.8, false, 175}};
    for (const auto& w : kShouters) {
      const uint64_t a = root.next(), b = root.next();
      band_[w.seat].shouter = std::make_unique<Shouter>(a, b, w.cm, w.woman, w.hz);
    }
    parts_.assign(size_t(room_.partCount()), nullptr);
  }

  void play(bool on) {
    if (on == playing_) return;
    playing_ = on, ends_ = ends_ && on, over_ = false;
    if (on) {
      nextBar_ = now_ + (long long)(0.15 * kFs);
      if (fresh_) begin();
      return;
    }
    fresh_ = true;
    due_.clear();
    if (traps_) traps_->stop();
    trapEnds_ = 0;
    for (int s = 0; s < kHeard; ++s) release(s);
  }
  // The next bar is this one of the chorus; under 0: the song from its opening.
  void from(int bar) {
    if (over_) nextBar_ = now_ + (long long)(0.15 * kFs), heard_ = 0;
    ends_ = over_ = false;
    if (bar < 0) return begin();
    if (bar >= kBars) chorus_ = bar / kBars % kRound;
    bar_ = bar % kBars, passage_ = Passage{}, passageAt_ = 0, fresh_ = false;
  }
  int barNow() const { return heard_; }
  // The lines the band would like to shout next (shout, below): what: serial, saying, the beat in millionths of a second, a seed in two halves. The sound of one of its voices goes to where
  // cry says (null: another part's voice, or no longer wanted); after the last of them, cried.
  void ask(int slot, int32_t* what) const {
    const Asked& a = asked_[size_t(slot & 1)];
    what[0] = a.there ? 0 : a.serial, what[1] = a.saying, what[2] = int32_t(std::lround(a.beat * 1e6)), what[3] = int32_t(uint32_t(a.seed >> 32)), what[4] = int32_t(uint32_t(a.seed));
  }
  float* cry(int serial, int who, int length) {
    for (Asked& a : asked_)
      if (serial > 0 && a.serial == serial && who >= 0 && who < 8 && heardBy(kCrierSeats[who]) && length > 0 && length < 10 * kFs) return (a.said[size_t(who)] = std::make_shared<std::vector<float>>(size_t(length)))->data();
    return nullptr;
  }
  void cried(int serial) { for (Asked& a : asked_) if (serial > 0 && a.serial == serial) a.there = true; }
  // The song comes to its end (endings.h): after the next A part, or the one it is in. Then the band rests. off: it goes on after all.
  void end(bool on) { if (!passage_.closes) ends_ = on && !over_; }

  // The parts made one, the record, and the limiter.
  void finish(int n) {
    for (int k = 0; k < n; ++k) gOut[k] += gIn[k], gOut[kMost + k] += gIn[kMost + k];
    for (int at = 0; at < n; at += kBlock) record_->block(gOut + at, gOut + kMost + at, std::min(kBlock, n - at), gParam[kRecord]);
    limiter_.block(gOut, gOut + kMost, n);
    std::fill(gIn, gIn + 2 * kMost, 0.0f);
  }
  void render(int n) {
    for (int at = 0; at < n; at += kBlock) block(gOut + at, gOut + kMost + at, std::min(kBlock, n - at));
  }

 private:
  int part_;  // (1 the reeds and voices, 2 the rhythm section, 4 the brass, or their sum)
  // By the meter: how loud each is in the room, over its level in pajupilli: the clarinet 3 dB down into the section, the rhythm up under it.
  static constexpr float kBalance[kSeats] = {0.71f, 1, 1, 0.94f, 1, 0.84f, 1.8f, 1.5f, 1.25f, 1.6f, 0.155f, 0.085f, 0.036f, 0.080f, 0.062f, 0.090f, 0.7f, 0.7f, 0.7f, 0.8f, 0.8f, 0.8f, 1};
  Room room_;
  std::vector<Note> tune_;
  std::array<Player, kSeats> band_;
  HiHatPlayer* hat_ = nullptr;
  std::unique_ptr<SoftKick> kick_;
  Punch punch_;
  Evener trumpets_{-10, 1.16f}, trombones_{-5.5f, 1.09f};
  std::unique_ptr<Record> record_;
  Limiter limiter_;
  Rng snap_;  // (the snaps' timing and touch)
  Rng shout_;  // (which line, and the shouters' timing)
  Rng feel_, walk_, mind_, luck_, brass_, drum_;  // (the last two the brass's timing and touch, and the drummer's choices; the players' timing and touch; the bass's line; the singers' timing; what the trumpet thinks of)
  std::vector<Event> due_;
  bool playing_ = false;
  long long now_ = 0, nextBar_ = 0;
  int bar_ = 0, chorus_ = 0, heard_ = 0, walkAt_ = 36, padAt_ = 67, lowAt_ = 46;
  static constexpr int kReturns = 64, kCloses = 96, kOver = 128;
  struct Written { long long at; int bar, chorus; bool stands; double beat; };  // (bar: from kBars on the opening's, from kReturns on a return's, from kCloses on the ending's; kOver: the song is over; beat: s)
  std::vector<Written> bars_;  // (when each written bar begins)
  int heardChorus_ = 0;
  bool heardStands_ = false, fresh_ = true;  // (fresh_: Play begins the song, with its opening)
  double heardBeat_ = 60.0 / 92;
  Passage passage_;    // what is played before the chorus's bar 1 (bars 0: nothing), and its next bar
  int passageAt_ = 0;
  bool ends_ = false, over_ = false;  // (told to end; has ended)
  Front lastFront_ = kReedsLead;      // (whose the tune was, and so the ending's calls)
  double lo_ = 0, hi_ = 0;  // (the beats of the chorus this bar takes the tune's notes from)
  std::unique_ptr<TrapTable> traps_;
  long long trapEnds_ = 0;
  std::vector<const float*> parts_;  // (the bells' sound by its bands: room.h)
  long long heardFrom_ = 0;
  int turn_ = 0;
  float arcTo_ = 0, near_ = 0.5f;

  void release(int s) {
    Player& p = band_[s];
    if (s == kGuitar && p.hands) for (int k : chord_) p.hands->noteOff(k);
    if (s == kGuitar) chord_.clear();
    if (p.key >= 0 && p.hands) p.hands->noteOff(p.key), p.until = now_ + (long long)(kRings * kFs);
    if (p.mouth) p.mouth->stop();
    if (p.shouter) p.shouter->stop();
    p.key = gKeys[s] = -1;
  }
  std::vector<int> chord_;  // (the guitar's keys down)
  void placeHand(int s, bool first) {
    const auto& a = band_[s].fingers->at();
    const auto& f = band_[s].fingers->faces();
    const float places[6] = {0, 0, 0, a[0], a[1], a[2]}, lobes[8] = {0, 1, 0, 0, f[0], f[1], f[2], f[3]};
    if (first) room_.setParts(s, 2, places, lobes);
    else room_.moveParts(s, places, lobes);
  }

  void put(double t, int seat, int key, int vel, const Cue& cue = {}, double cents = 0, Shape shape = {}, const Sung& sung = {}) {
    const long long at = std::max(now_, (long long)((t + kAhead - band_[seat].speaks) * kFs));
    const Event e{at, seat, key, vel, cue, cents, shape, sung, {}};
    due_.insert(std::upper_bound(due_.begin(), due_.end(), e, [](const Event& a, const Event& b) { return a.at < b.at; }), e);
  }

  void put(double t, const Sound& s) {
    const Event e{std::max(now_, (long long)((t + kAhead) * kFs)), kTrapSeat, 0, 1, {}, 0, {}, {}, s};
    due_.insert(std::upper_bound(due_.begin(), due_.end(), e, [](const Event& a, const Event& b) { return a.at < b.at; }), e);
  }

  // The bar's place in time: a beat's off-beat eighth is moved to where the swing has it.
  static double swung(double beat, double share) {
    const double whole = std::floor(beat), part = beat - whole;
    return whole + (part < 0.5 ? part * 2 * share : share + (part - 0.5) * 2 * (1 - share));
  }

  bool scenes() const { return gParam[kIntro] >= 0.5f; }
  void begin() {
    bar_ = 0, chorus_ = 0, passageAt_ = 0, fresh_ = false;
    passage_ = scenes() ? compose(character(), gParam[kTempo], 0, true) : Passage{};
  }

  // One bar: a passage's while there is one, else the chorus's. A passage's last bar hands over: its last two beats are the tune's own pickup.
  void write() {
    if (passageAt_ >= passage_.bars && ends_ && (bar_ & 7) == 7 && bar_ != 23) {
      lastFront_ = frontAt(4.0 * bar_ - 4);
      passage_ = ending(character(), gParam[kTempo], chorus_ % 3, Ending(std::clamp(int(std::lround(gParam[kHowEnds])), 0, int(kEndings) - 1)), luck_.next()), passageAt_ = 0, ends_ = false;
    }
    const bool between = passageAt_ < passage_.bars, closes = between && passage_.closes;
    softer_ = closes ? passage_.down * (passageAt_ + 2) / (passage_.bars + 1) : 0;  // (an ending: they go down with the others)
    const double beat = 60.0 / gParam[kTempo] * (between ? passage_.stretch[size_t(passageAt_)] : 1), start = double(nextBar_) / kFs, share = between && passageAt_ < passage_.even ? 0.5 : gParam[kSwing];
    const auto time = [&](double b) { return start + beat * swung(b, share); };  // (b: beats into this bar)
    int bar = bar_;
    patternAt_ = between ? passageAt_ + closes : bar_;  // (a dance's two bars go with the tune's; an ending begins in an odd bar's place)
    if (between) {
      const double from = 4.0 * passageAt_;
      perform(time, passage_, from, closes ? int(lastFront_) : chorus_, closes);
      const Groove& g = passage_.groove[size_t(passageAt_)];
      const BassBar bass = passage_.bass.empty() ? kWalking : passage_.bass[size_t(passageAt_)];
      rhythm(time, beat, g, [&](double b) { return closes || from + b < 4 * passage_.bars ? passage_.at(from + b) : chordAt(from + b - 4 * passage_.bars); },
             bass == kFigure ? &passage_.figure.bar : bass == kRelease ? &passage_.figure.release : nullptr);
      bar = (closes ? kCloses : passage_.opens ? kBars : kReturns) + passageAt_;
      if (++passageAt_ == passage_.bars && closes) {
        // The last chord dies away in the room, and then the song is over.
        const long long end = nextBar_ + (long long)(std::llround(4 * beat * kFs));
        bars_.push_back({nextBar_ + (long long)(kAhead * kFs), bar, chorus_, false, beat}), bars_.push_back({end + (long long)(1.5 * kFs), kOver, chorus_, false, beat});
        passage_ = Passage{}, passageAt_ = 0, bar_ = 0, chorus_ = 0, nextBar_ = end, over_ = fresh_ = true;
        return;
      }
      if (passageAt_ == passage_.bars) {
        const int now = chorus_;
        bar_ = kBars - 1, chorus_ = (now + kRound - 1) % kRound, lo_ = 4 * kBars - 2, hi_ = 4 * kBars;
        melody(time);
        bar_ = 0, chorus_ = now, passage_.bars = passageAt_ = 0;
      }
    } else {
      const bool last = bar_ == kBars - 1, returns = last && scenes();
      if (returns) passage_ = compose(character(), gParam[kTempo], chorus_ % 3 + 1, false), passageAt_ = 0;
      lo_ = 4 * bar_, hi_ = lo_ + (returns ? 2 : 4);
      const bool breaks = shoutsIn(bar_);
      if (!breaks) askAhead(beat);
      if (breaks) shout(time, beat), lo_ = 4 * bar_ + 2;  // (nobody holds a chord under it)
      const bool looks = !breaks && scenes() && (bar_ & 7) == 7 && bar_ != 23 && glimpsed(character(), bar_ >> 3);
      if (looks) {
        // (whoever does not have the tune answers: the quartet the reeds, the reeds everyone else)
        glimpse_ = glimpse(character(), gParam[kTempo], chorus_ % 3);
        perform(time, glimpse_, 0, frontAt(4 * bar_ - 2) == kReedsLead ? int(kDuet) : int(kReedsLead), true);
        lo_ = 4 * bar_ + 2;  // (nobody holds chords under it)
      }
      melody(time);
      brass(time);
      const double from = 4.0 * bar_;
      rhythm(time, beat, {kAllPlay, 4}, [&](double b) { return returns && b >= 4 ? passage_.at(b - 4) : chordAt(from + b); }, nullptr, bar_, breaks);
    }
    const bool stands = between || frontAt(4.0 * bar_) == kReedsLead;
    bars_.push_back({nextBar_ + (long long)(kAhead * kFs), bar, chorus_, stands, beat});
    nextBar_ += (long long)(std::llround(4 * beat * kFs));
    if (between) return;
    bar_ = (bar_ + 1) % kBars;
    if (bar_ == 0) chorus_ = (chorus_ + 1) % kRound;
  }
  Passage glimpse_;

  // The tune's notes from beat lo_ to hi_, and the chords behind them.
  template <class Time> void melody(const Time& time) {
    if (own_.empty() || bar_ == 0) own_ = varied(tune_, chorus_ > 0, [&](double at) { return alone(at); }, ways_);
    reeds(time), solo(time), whistle(time), sing(time);
  }
  std::vector<Note> own_;  // (the tune as the whistler and the mezzo say it in this chorus: vary.h)
  Rng ways_;
  const std::vector<Note>& heardTune(double beat) const {
    return frontAt(beat) == kImproviser ? solo_ : alone(beat) ? own_ : tune_;
  }
  bool alone(double beat) const { const Front f = frontAt(beat); return f == kWhistled || (f == kDuet && hers(beat)); }
  static int turnAt(double beat) { return int((beat + 2) / 16) & 7; }  // (the singers' four bars, each with its pickup)
  static bool hers(double beat) { return turnAt(beat) < 6 && (turnAt(beat) & 1); }  // (the mezzo's)

  // The band shouts in the last bar of the first A and of the last, where the tune rests: everybody hits its first beat and stops, the line is heard alone, and the
  // rhythm section and the snapping fingers are back on three and four. (The second A's last bar is the place's, and the bar before the last A is
  // left empty.) Not in a ballad, not in the other dances, not into the clarinet's solo.
  bool shoutsIn(int bar) const { return gParam[kShouts] > 0 && (bar == 7 || bar == kBars - 1) && character().dance == kSwingDance && !isBallad(character()) && frontAt(4 * bar) != kImproviser; }
  template <class Time> void shout(const Time& time, double beat) {
    // The first A's is one word or two, not the same twice running; the last A's hands over to whoever is next, unless it would have to be gabbled, or the singers
    // are next, who need their breath: then it is the short one again.
    if (bar_ == 7) hook_ = hook_ < 0 ? int(2 * shout_.unit()) : 1 - hook_;
    const int line = bar_ == 7 ? hook_ : beat / 3 > 0.13 && frontAt(4 * bar_ + 2) != kDuet ? int(kTakeItAway) : int(kOhYeah);
    const int slot = bar_ == 7 ? 0 : 1;
    if (ready(slot, beat)) {
      Asked& a = asked_[size_t(slot)];
      for (size_t k = 0; k < a.said.size(); ++k) {
        const int s = kCrierSeats[k];
        const double off = 0.012 + (0.4 + gParam[kLoose]) * (0.010 * band_[s].shouter->habit() + 0.006 * shout_.sym());
        Shape shape;
        shape.weight = float(1 + 0.15 * shout_.sym());
        put(time(0) + off - 0.1 + band_[s].speaks, s, kShout, 100 + slot, {}, 0, shape);  // (0.1: crier.h kLead)
        said_[size_t(slot)][k] = a.said[k];
      }
      a = Asked{};
      return;
    }
    for (int s = 0; s < kTrapSeat; ++s) {
      if (!band_[s].shouter) continue;
      const double off = 0.012 + (0.4 + gParam[kLoose]) * (0.016 * band_[s].shouter->habit() + 0.010 * shout_.sym());
      Shape shape;  // (weight: x the level; len: the beat)
      shape.weight = float(1 + 0.15 * shout_.sym()), shape.len = float(beat);
      put(time(0) + off + band_[s].speaks, s, kShout, line, {}, 0, shape);
    }
  }
  int hook_ = -1;
  // The next saying for the first A's end and for the last's, asked for as soon as the one before it is over: a chorus ahead, or nearly. Someone (cry.cc, in a worker of the
  // page's; render.cc itself) gets it ready and gives it back (cry, cried). Not there in time, or the tempo or who is next has changed since: then the band has
  // the short words of shout.h. All the parts decide alike: they write the same bars, and are given the lines at the same moment.
  struct Asked { int serial = 0, saying = -1; double beat = 0; uint64_t seed = 0; bool there = false; std::array<std::shared_ptr<std::vector<float>>, 8> said; };
  std::array<Asked, 2> asked_;
  std::vector<int> bag_;  // (the sayings, those longest unheard first)
  int serial_ = 0;
  static bool fits(int saying, double beat, bool sung) { return beat >= leastBeat(kSayings[saying]) && !(sung && kSayings[saying].ends > 2.2); }  // (sung: the singers have the pickup)
  bool sungAfter(int slot) const { return slot == 0 ? frontAt(30, chorus_) == kDuet : frontAt(4 * kBars - 2, chorus_) == kDuet; }
  bool ready(int slot, double beat) const { const Asked& a = asked_[size_t(slot)]; return a.there && std::fabs(a.beat / beat - 1) < 0.04 && fits(a.saying, beat, sungAfter(slot)); }
  void askAhead(double beat) {
    if (gParam[kShouts] <= 0 || character().dance != kSwingDance || isBallad(character())) return;
    if (bag_.empty()) {
      for (int k = 0; k < kSaid; ++k) bag_.push_back(k);
      for (int k = kSaid - 1; k > 0; --k) std::swap(bag_[size_t(k)], bag_[size_t(shout_.unit() * (k + 1))]);
    }
    for (int slot = 0; slot < 2; ++slot) {
      Asked& a = asked_[size_t(slot)];
      if (a.serial && std::fabs(a.beat / beat - 1) < 0.04 && fits(a.saying, beat, sungAfter(slot))) continue;
      const auto next = std::find_if(bag_.begin(), bag_.end(), [&](int k) { return fits(k, beat, sungAfter(slot)); });
      if (next == bag_.end()) continue;
      const int saying = *next;
      bag_.erase(next);
      bag_.insert(bag_.end() - long(shout_.unit() * 5), saying);  // (round again, in another order)
      a = Asked{}, a.serial = ++serial_, a.saying = saying, a.beat = beat, a.seed = shout_.next();
    }
  }
  static constexpr int kCrierSeats[8] = {kMezzo, kTenorMan, kMainMan, kBaritoneMan, kBassMan, kGuitar, kKick, kTrumpet + kTromboneOne};  // (crier.h kThroats)
  static constexpr int kShout = -3;  // (a key that is no note: a line, which is the velocity)

  // The last A's seventh bar when the song is to end after it: the reeds arrive alone, and what has grown goes down.
  bool comesHome(int bar) const { return ends_ && bar == kBars - 2; }

  // The brass's part of this bar of the chorus (brass.h).
  bool brassHeard() const { return gParam[kBrassPlays] >= 0.02f && character().dance == kSwingDance && !isBallad(character()); }
  template <class Time> void brass(const Time& time) {
    if (gParam[kBrassPlays] < 0.02f || character().dance != kSwingDance) return;
    if (comesHome(bar_)) return;
    const int eight = bar_ >> 3, bar = bar_ & 7;
    const double from = 4.0 * bar_, level = 20 * std::log10(gParam[kBrassPlays]);
    const bool behind = frontAt(from) != kReedsLead;
    if (eight == 2) {
      if (behind) return;  // (the reeds have the chords there: pads)
      const auto same = [](Chord a, Chord b) { return a.root == b.root && a.quality == b.quality; };
      const bool whole = same(chordAt(from), chordAt(from + 2)), lifts = bar == 7;
      for (int b = 0; b < (whole || lifts ? 2 : 4); b += 2) {
        const Six s = held(chordAt(from + b), slides_);
        const double on = time(b), end = time(b + (whole && !lifts ? 3.6 : 1.8));
        for (int p = kTromboneOne; p < kBrassMen; ++p) blow(p, on, end, s[size_t(p)], level - 3.5 + songAt(from + b) + kGivesWay * (roomIn(heardTune(from + b), from + b, from + b + (whole && !lifts ? 3.6 : 1.8)) - 0.5), 3, false, 6, false, bar == 7 ? 5 : 3);  // (each into the next, the last into everyone)
      }
      return;
    }
    if (!brassHeard()) return;
    const std::vector<Say>& says = sayingOf(eight, behind, chartOf(chorus_));
    for (size_t i = 0; i < says.size(); ++i) {
      const Say& y = says[i];
      if (y.at < 4 * bar || y.at >= 4 * bar + 4) continue;
      if (frontAt(from) == kImproviser && roomIn(solo_, 32 * eight + y.at, 32 * eight + y.at + y.len) < 0.3) continue;  // (he is speaking)
      const double b = y.at - 4 * bar, on = time(b), full = time(b + y.len) - on;
      const bool leads = i + 1 < says.size() && says[i + 1].at < y.at + y.len + 0.01;  // ("du", which leans into its "dat")
      const double end = leads ? on + full : isStab(y) ? on + std::max(0.11, kDat * (time(4) - time(0)) / 4) : on + 0.92 * full;
      const Chord c = chordAt(4 * (bar_ - bar) + y.at);
      Six s = tutti(y.key + kKey, c);
      if (behind) { const auto v = closeUnder(y.key + kKey - 12, c); s = {-1, -1, -1, v[0], v[1], v[2]}; }
      for (int p = 0; p < kBrassMen; ++p)
        if (s[size_t(p)] >= 0) blow(p, on, end, s[size_t(p)], level + (behind ? std::min(y.weight, 1.0) - 6 : y.weight), leads ? 0 : isStab(y) ? 2 : 8, isStab(y) && !leads, 0, leads, leads ? std::max(0.0, 1.5 * (says[i + 1].weight - y.weight)) : 0);
    }
  }
  std::array<int, 3> slides_{60, 56, 51};  // (where the trombones' held notes were)

  // (Six of them, each 9.5 dB under the trumpet alone, by half of the 19 here: in the last A their loud notes are about 1 dB over the reeds', by the meter.)
  // One brass player's note; lift: dB louder and no brighter. The first of them is on the beat, the others a few thousandths of a second after.
  void blow(int p, double on, double end, int key, double weight, double taper, bool stab, double lift = 0, bool leads = false, double grow = 0) {
    const int s = kTrumpet + p;
    const double ms = (p == kTrumpetOne ? 0 : 0.003 + 0.004 * brass_.sym() + 0.003 * band_[s].late), len = end - on, longer = std::clamp(len - 0.5, 0.0, 1.0);
    Cue c{};
    c.v[kCueLength] = 1, c.v[kCueLevel] = c.v[kCueLevelEnd] = c.v[kCueSwellPeak] = 0.5f;
    c.v[kCueVibRate] = 1, c.v[kCueVibDepth] = float(p == kTrumpetOne ? 0.6 * gParam[kVibrato] * longer : 0), c.v[kCueVibDelay] = 0.3f;
    c.v[kCueEra] = 4, c.v[kCueMelody] = p == kTrumpetOne, c.v[kCuePhraseStart] = c.v[kCuePhraseEnd] = 1, c.v[kCueOwnLen] = float(len);
    c.v[kCueAccent] = float(std::clamp(weight / 8, -0.6, 0.8));
    const int vel = int(std::lround(std::clamp(72 + 2.6 * weight + 2.5 * brass_.sym() - (p == kTrumpetOne ? 0 : 3), 30.0, 112.0)));
    put(on + ms, s, key, vel, c, 4 * band_[s].detune, {float(weight - 19 + 2 * lift), float(taper), float(len), stab, float(grow * gParam[kPhrasing])});
    // (told when it is to stop, not `speaks` before as its beginning is; just before another note, when that is told; held chords follow each other closely, and stop early)
    put(end + (leads ? -0.004 : lift > 0 ? ms : ms + band_[s].speaks), s, key, 0);
  }


  // A passage's bar that begins at its beat `from`. next: the chorus that follows (whose front takes the calls), or, exactly, the front itself.
  template <class Time> void perform(const Time& time, const Passage& p, double from, int next, bool exactly = false) {
    const Front f = exactly ? Front(next) : frontAt(4 * kBars - 2, (next + kRound - 1) % kRound);
    const Voicing how = voicing();
    for (const Line& l : p.lines)
      for (size_t i = 0; i < l.notes.size(); ++i) {
        const Note& n = l.notes[i];
        if (n.at < from - 1e-6 || n.at >= from + 4 - 1e-6) continue;
        if (l.who == kCall && f == kDuet) { quartet(time, l.notes, i, from, p.at(n.at), n.len > 0.5 ? kWah : kOoh, l.weight); continue; }
        if (l.who == kCall && f == kWhistled && p.closes) say(time, l.notes, i, from, kWhistle, n.key + 12, 0.6 + 0.02 * l.weight, 0, 1, kDoo);  // (over the reeds' chord)
        if (l.who == kHorn) { horn(time, l.notes, i, from, l.weight); continue; }
        Section s;
        s.fill(-1);
        if (l.who == kCall) s = voiced(n.key, p.at(n.at), how);
        else if (l.who == kRiff) s = voiced(n.key, p.at(n.at), kUnison);
        else if (l.who == kLows) s[kTenor2] = n.key, s[kBaritone] = n.key - 12;
        else if (l.who == kHighs) { const auto v = closeUnder(n.key, p.at(n.at)); s[kAlto1] = v[0], s[kAlto2] = v[1], s[kTenor1] = v[2]; }
        else if (l.who == kSolo) s[size_t(l.seat)] = n.key;
        else if (l.who == kFloat) s[kClarinet] = n.key;
        else s[kTenor2] = n.key - 12;
        reed(time, l.notes, i, from, s, l.who == kSolo ? l.seat : l.who == kFloat ? kClarinet : l.who == kLatecomer || l.who == kLows ? kTenor2 : how == kMiller && l.who == kCall ? kClarinet : kAlto1, l.weight);
      }
    for (int b : p.stacks) if (4 * b == int(from)) stack(time, p, from, f == kDuet);
    for (const Sound& x : p.sounds)
      if (x.at >= from - 1e-6 && x.at < from + 4 - 1e-6) {
        Sound y = x;
        y.len = time(x.at - from + x.len) - time(x.at - from);
        put(time(x.at - from), y);
      }
  }

  // One note of the trumpet's: alone, soft, at ease behind the beat, slurred where the line is; a long note's vibrato comes late.
  template <class Time> void horn(const Time& time, const std::vector<Note>& line, size_t i, double from, double weight) {
    const Note& n = line[i];
    const bool joined = i + 1 < line.size() && !line[i + 1].first;
    const double on = time(n.at - from) + 0.025 + 0.010 * mind_.sym(), end = time(n.at - from + n.len) + 0.025, len = end - on, longer = std::clamp(len - 0.5, 0.0, 1.0);
    Cue c{};
    c.v[kCueLength] = 1, c.v[kCueLevel] = c.v[kCueLevelEnd] = c.v[kCueSwellPeak] = 0.5f;
    c.v[kCueVibRate] = 1, c.v[kCueVibDepth] = float(gParam[kVibrato] * longer), c.v[kCueVibDelay] = 0.35f;
    c.v[kCueJoin] = n.first ? 0 : 1, c.v[kCueEra] = 4, c.v[kCueMelody] = 1, c.v[kCuePhraseStart] = n.first, c.v[kCuePhraseEnd] = !joined, c.v[kCueOwnLen] = float(len);
    put(on, kTrumpet, n.key, int(std::lround(60 + 0.8 * (n.key - 72) + 3 * mind_.sym())), c, 0, {float(weight), float(12 * longer), float(len)});
    put(end + (joined ? 0.012 : 0), kTrumpet, n.key, 0);
  }

  // Four voices build a chord from the bottom, a beat apart, and swell on it for two bars (as far as the chords stay): the quartet, or the low reeds in its place.
  template <class Time> void stack(const Time& time, const Passage& p, double from, bool sung) {
    static constexpr int kUp[kMen] = {kLowMan, kFillMan, kLeadMan, kTopTenor}, kMouths[kMen] = {kBassMan, kBaritoneMan, kMainMan, kTenorMan}, kReedsUp[kMen] = {kBaritone, kTenor2, kTenor1, kAlto2};
    const bool ends = from + 8 >= 4 * p.bars && !p.closes;
    for (int half = 0; half < 2; ++half) {
      const Chord c = p.at(from + 4 * half);
      const Ring q = barbershop(leadOf(c), c, lowAt_);
      lowAt_ = q.key[kLowMan];
      for (int m = 0; m < kMen; ++m) {
        const double on = time(4 * half + (half ? 0 : 0.75 * m)) + 0.010 * mind_.unit(), end = time(4 * half + (half && ends ? 1.25 : 3.95));
        const int key = q.key[size_t(kUp[m])];
        if (sung) hum(on, end, kMouths[m], key, q.cents[size_t(kUp[m])], 0.34, 0);
        else hold(on, end, kReedsUp[m], key, -5, half ? 5 : -4);
      }
    }
  }
  // The chord's note nearest to the last one hummed.
  int leadOf(Chord c) {
    int lead = 60;
    for (int k = 57; k <= 63; ++k) for (int d : tonesOf(c.quality)) if ((k - c.root - d) % 12 == 0 && std::abs(k - humAt_) < std::abs(lead - humAt_) + ((lead - c.root) % 12 && lead == 60 ? 9 : 0)) lead = k;
    return humAt_ = lead;
  }
  void hum(double on, double end, int seat, int key, double cents, double level, double taper) {
    Sung s;
    s.key = key, s.level = float(level), s.len = float(end - on), s.cents = float(cents), s.taper = float(taper * gParam[kPhrasing]), s.say = kOoh;
    put(on, seat, key, 64, {}, 0, {}, s);
    put(end, seat, key, 0);
  }
  // One reed's long soft note behind the others. taper under 0: it grows.
  void hold(double on, double end, int p, int key, float weight, float taper, float grow = 0) {
    Cue u{};
    u.v[kCueLength] = 1, u.v[kCueLevel] = u.v[kCueLevelEnd] = u.v[kCueSwellPeak] = 0.4f;
    u.v[kCueVibRate] = 1, u.v[kCueVibDepth] = 0.6f * gParam[kVibrato], u.v[kCueVibDelay] = 0.3f, u.v[kCueEra] = 4, u.v[kCuePhraseStart] = u.v[kCuePhraseEnd] = 1;
    u.v[kCueOwnLen] = float(end - on), u.v[kCueAccent] = -0.5f;
    put(on, p, key, 48, u, gParam[kLoose] * 7 * band_[p].detune, {weight, taper, float(end - on), false, grow});
    put(end, p, key, 0);
  }
  Voicing voicing() const { return Voicing(std::clamp(int(std::lround(gParam[kVoicing])), 0, int(kVoicings) - 1)); }

  // Whose the phrase is that begins at this beat of the chorus (its pickup goes with it).
  static constexpr int kRound = 6;  // (choruses till everything has been round; the places' stories go by three)
  Front frontAt(double beat) const { return frontAt(beat, chorus_); }
  Front frontAt(double beat, int chorus) const {
    const Front f = Front(std::clamp(int(std::lround(gParam[kFront])), 0, int(kFronts) - 1));
    const int now = (chorus + (beat + 2 >= 4 * kBars)) % kRound;
    if (int((beat + 2) / 32) % 4 < 2 && (f == kReedsLead ? now & 1 : f == kInTurn && now == 3)) return kImproviser;  // (every second time the reeds have a chorus)
    if (f != kInTurn) return f;
    const int c = now % 3, eight = int((beat + 2) / 32) & 3;
    return c == 1 && eight == 2 ? kReedsLead : Front(c);
  }
  static bool leads(int seat, Front f) { return f == kReedsLead || (f == kImproviser && seat == kClarinet); }  // (who stands up)
  static double phraseOf(const std::vector<Note>& line, size_t i) { while (i > 0 && !line[i].first) --i; return line[i].at; }
  double phraseOf(size_t i) const { return phraseOf(tune_, i); }

  // Behind someone else's tune the reeds hold soft chords, their top note moving as little as it can, and lift before the next.
  template <class Time> void pads(const Time& time) {
    const double from = 4.0 * bar_, loose = gParam[kLoose];
    const Voicing how = voicing();
    const auto same = [](Chord a, Chord b) { return a.root == b.root && a.quality == b.quality; };
    const bool whole = same(chordAt(from), chordAt(from + 2)), lifts = (bar_ & 7) == 7;  // (the next phrase's pickup)
    for (int b = 0; b < (whole || lifts ? 2 : 4); b += 2) {
      if (from + b < lo_) continue;
      const Front f = frontAt(from + b - 1.99);
      if (f == kReedsLead || (f == kDuet && bar_ < 16)) continue;  // (the first two eights are the singers' own)
      const Chord c = chordAt(from + b);
      const auto t = tonesOf(c.quality);
      int top = padAt_;
      double least = 1e9;
      for (int k = 64; k <= 71; ++k)
        for (int d : t) if ((k - c.root - d) % 12 == 0 && std::abs(k - padAt_) + 0.2 * std::abs(k - 67) < least) least = std::abs(k - padAt_) + 0.2 * std::abs(k - 67), top = k;
      padAt_ = top;
      Section s = voiced(top, c, how);
      if (f == kImproviser) {  // (the clarinet's player has the solo, and the lead alto listens: four low saxes, under him)
        const auto v = closeUnder(top > 66 ? closeUnder(top, c)[1] : top, c);
        s.fill(-1), s[kAlto2] = v[0], s[kTenor1] = v[1], s[kTenor2] = v[2], s[kBaritone] = v[3];
      }
      const double on = time(b) + gParam[kLate], end = time(b + (whole && !lifts ? 3.5 : 1.75)) + gParam[kLate];
      for (int p = 0; p < kReeds; ++p) {
        if (s[p] < 0) continue;
        const double ms = loose * (0.012 * band_[p].late + 0.010 * feel_.sym() + 0.006);
        hold(on + ms, end + ms, p, s[p], float(-13 + songAt(from + b) + kGivesWay * (roomIn(heardTune(from + b), from + b, from + b + (whole && !lifts ? 3.5 : 1.75)) - 0.5) - (f == kImproviser ? 2 : 0)), 5, float(3 * gParam[kPhrasing]));  // (towards the next chord)
      }
    }
  }

  template <class Time> void whistle(const Time& time) {
    const double from = 4.0 * bar_;
    for (size_t i = 0; i < own_.size(); ++i) {
      const Note& n = own_[i];
      if (n.at < lo_ || n.at >= hi_ || frontAt(phraseOf(own_, i)) != kWhistled) continue;
      say(time, own_, i, from, kWhistle, n.key + 12, 0.75, 0, 1, kDoo);
    }
  }

  // One note of a call for the four men: the lead has it an octave down.
  template <class Time> void quartet(const Time& time, const std::vector<Note>& line, size_t i, double from, Chord c, Syllable how, double weight) {
    static constexpr int kSeat[kMen] = {kTenorMan, kMainMan, kBaritoneMan, kBassMan};
    const bool tied = !line[i].first && i > 0 && touchOf(line, i - 1, 0.5 * gParam[kBounce], gParam[kConnect]).keep > 0.97;
    const Ring q = barbershop(line[i].key - 12, c, lowAt_);
    lowAt_ = q.key[kLowMan];
    for (int m = 0; m < kMen; ++m) say(time, line, i, from, kSeat[m], q.key[size_t(m)], (m == kLeadMan ? 0.52 : 0.42) + 0.02 * weight, q.cents[size_t(m)], 0.8, tied && how != kWah ? kGoesOn : how);
  }

  // One note of the tune for someone's mouth: the reeds' weights, a little longer notes, a time of its own.
  template <class Time> void say(const Time& time, const std::vector<Note>& tune, size_t i, double from, int seat, int key, double level, double cents, double vibrato, Syllable how) {
    const Note& n = tune[i];
    const double bounce = 0.5 * gParam[kBounce], phrased = gParam[kPhrasing];
    const Touch t = planned(tune, i, bounce);
    const bool alone = seat == kWhistle || seat == kMezzo || seat == kMainMan, off = n.at - std::floor(n.at) > 0.25;
    const double own = alone ? 0.020 : 0.012 + gParam[kLoose] * (0.010 * band_[seat].late + 0.006 * mind_.sym());  // (alone: at ease behind the beat)
    const double on = time(n.at - from) + own, end = time(n.at - from) + (time(n.at - from + n.len) - time(n.at - from)) * t.keep + own;
    Sung s;
    s.key = key, s.level = float(level), s.len = float(end - on), s.cents = float(cents), s.vibrato = float(vibrato * gParam[kVibrato] / (0.6 + 0.4 * gParam[kLoose]));
    s.weight = float(phrased * t.weight), s.taper = float(phrased * 0.7 * t.taper), s.grow = float(phrased * 0.7 * t.grow), s.scoop = alone && n.len > 1 && off ? 70 : 0, s.say = how;
    put(on, seat, key, 64, {}, 0, {}, s);
    put(end + (t.keep > 0.97 ? 0.012 : 0), seat, key, 0);
  }

  // The duet. The quartet's lead is the main singer; he and the mezzo have the tune four bars each in turn; the three others sing with him, and all four
  // hum behind her. In the last eight they sing together: he the tune, she the note over it, the three behind them.
  template <class Time> void sing(const Time& time) {
    const double from = 4.0 * bar_;
    static constexpr int kSeat[kMen] = {kTenorMan, kMainMan, kBaritoneMan, kBassMan};
    const auto howOf = [&](const std::vector<Note>& line, size_t i) {
      const Note& n = line[i];
      const bool off = n.at - std::floor(n.at) > 0.25, tied = !n.first && i > 0 && touchOf(line, i - 1, 0.5 * gParam[kBounce], gParam[kConnect]).keep > 0.97;
      return n.len > 1 ? kWah : tied ? kGoesOn : n.len > 0.5 || off ? kBah : kDoo;
    };
    for (size_t i = 0; i < own_.size(); ++i) {
      const double at = own_[i].at, begins = phraseOf(own_, i);
      if (at >= lo_ && at < hi_ && frontAt(begins) == kDuet && hers(begins)) say(time, own_, i, from, kMezzo, own_[i].key - 12, 0.55, 0, 1, howOf(own_, i));
    }
    for (size_t i = 0; i < tune_.size(); ++i) {
      const Note& n = tune_[i];
      const double begins = phraseOf(i);
      if (n.at < lo_ || n.at >= hi_ || frontAt(begins) != kDuet || hers(begins)) continue;
      const Syllable how = howOf(tune_, i);
      const Ring q = barbershop(n.key - 12, chordAt(n.at), lowAt_);
      if (turnAt(begins) >= 6) say(time, tune_, i, from, kMainMan, n.key - 12, 0.55, 0, 1, how), say(time, tune_, i, from, kMezzo, q.key[kTopTenor], 0.42, 0, 0.8, how);
      else {
        lowAt_ = q.key[kLowMan];
        for (int m = 0; m < kMen; ++m) say(time, tune_, i, from, kSeat[m], q.key[size_t(m)], m == kLeadMan ? 0.55 : 0.42, q.cents[size_t(m)], m == kLeadMan ? 0.8 : 1, how);
      }
    }
    // Humming: a chord every half bar, or a whole one.
    const Chord a = chordAt(from), z = chordAt(from + 2);
    const bool whole = a.root == z.root && a.quality == z.quality, lifts = (bar_ & 7) == 7;
    for (int b = 0; b < (whole || lifts ? 2 : 4); b += 2) {
      const int turn = bar_ / 4;
      if (from + b < lo_ || frontAt(from + b - 1.99) != kDuet || (turn < 6 && !(turn & 1))) continue;
      const Chord c = chordAt(from + b);
      const int lead = leadOf(c);
      const Ring q = barbershop(lead, c, lowAt_);
      lowAt_ = q.key[kLowMan];
      const double on = time(b) + 0.02, end = time(b + (whole && !lifts ? 3.6 : 1.8)) + 0.02;
      for (int m = 0; m < kMen; ++m) {
        if (m == kLeadMan && turn >= 6) continue;
        const double own = 0.012 * mind_.unit();
        hum(on + own, end + own, kSeat[m], q.key[size_t(m)], q.cents[size_t(m)], 0.28, 3);
      }
    }
  }
  int humAt_ = 60;

  static constexpr double kForVoice = 20;  // (steps of the velocity: how much softer the rhythm section plays behind one voice than behind five reeds)
  static constexpr double kGivesWay = 4;  // (dB: how much softer a chord behind the tune is where the tune moves than where it rests)
  // The note as the whole line plans it (phrasing.h). The chorus follows the song's plan (brass.h), and its own pushes are heavier where the brass is on them.
  Touch planned(const std::vector<Note>& line, size_t i, double bounce) const {
    const bool chorus = &line == &tune_ || &line == &own_;
    return plannedOf(line, i, bounce, gParam[kConnect], [&](double at) {
      if (&line == &solo_) return songAt(at + 128);
      if (!chorus) return 0.0;
      double db = songAt(at);
      if (brassHeard() && frontAt(at) == kReedsLead)
        for (const Say& s : sayingOf(int(at) / 32, false, chartOf(chorus_))) if (s.weight >= 5 && std::abs(s.at - std::fmod(at, 32)) < 0.01) db += gParam[kBrassPlays];
      return db;
    });
  }

  static constexpr double kDbAStep = 0.16;  // (what a step of the velocity is in a reed's breath, about)
  template <class Time> void reeds(const Time& time) {
    const double from = 4.0 * bar_;
    const Voicing how = voicing();
    pads(time);
    for (size_t i = 0; i < tune_.size(); ++i) {
      const Note& n = tune_[i];
      if (n.at < lo_ || n.at >= hi_ || frontAt(phraseOf(i)) != kReedsLead) continue;
      reed(time, tune_, i, from, voiced(n.key, chordAt(n.at), how), how == kMiller ? kClarinet : kAlto1, 0);
    }
  }

  // The clarinet's sixteen bars: improvised when they come (the same for all the page's parts: each writes everything), and never the same again.
  std::vector<Note> solo_;
  Rng die_;
  template <class Time> void solo(const Time& time) {
    const double from = 4.0 * bar_;
    if (frontAt(hi_ - 0.5) != kImproviser) return;
    if (solo_.empty() || bar_ == kBars - 1) solo_ = soloOver(tune_, die_);
    Section s;
    s.fill(-1);
    for (size_t i = 0; i < solo_.size(); ++i) {
      const double at = solo_[i].at + (bar_ == kBars - 1 ? 4 * kBars : 0);
      if (at < lo_ || at >= hi_) continue;
      s[kClarinet] = solo_[i].key;
      reed(time, solo_, i, from - (bar_ == kBars - 1 ? 4 * kBars : 0), s, kClarinet, kSoloOver, true);
    }
  }
  // By the meter (A-weighted, 12 solos): what makes the clarinet's keys rise evenly by 6 dB from its 70 to its 87; its 83 alone is 13 dB too loud. (dB, from kSoloLeast)
  static constexpr float kEvened[kSoloMost - kSoloLeast + 1] = {3, 3, 3, 3, 3, 3, 5, 4, 3, -4, -2, 0, 0, 2, 2, 3.5f, 1, 5, -1.5f, 5, -3, -13, -4, -5, -2, -4, -4, -4};
  static constexpr double kSoloOver = 3;  // (dB over what the clarinet has in the section)

  // One note of a line for the section, or for those of it who have a key in s. first: whose it is; more: dB over the line's own weight.
  template <class Time> void reed(const Time& time, const std::vector<Note>& tune, size_t i, double from, const Section& s, int first, double more, bool alone = false) {
    const double loose = gParam[kLoose], phrased = gParam[kPhrasing];
    const Note& n = tune[i];
    const Note* next = i + 1 < tune.size() ? &tune[i + 1] : nullptr;
    const Touch t = planned(tune, i, gParam[kBounce]), before = i > 0 ? touchOf(tune, i - 1, gParam[kBounce], gParam[kConnect]) : Touch{};
    const bool joined = next && !next->first && t.keep > 0.97, tied = !n.first && before.keep > 0.97, off = n.at - std::floor(n.at) > 0.25;
    const double on = time(n.at - from), full = time(n.at - from + n.len), end = on + (full - on) * t.keep;
    const float together = float(0.004 * feel_.sym());  // (the section's own moment)
    for (int p = 0; p < kReeds; ++p) {
      if (s[p] < 0) continue;
      const bool lead = p == kClarinet || p == first;
      const double ms = alone ? (off ? 0.006 : 0.024) + 0.006 * feel_.sym() : lead ? 0 : loose * (0.012 * band_[p].late + 0.007 * feel_.sym() + 0.004);
      Cue c{};
      c.v[kCueLength] = 1, c.v[kCueLevel] = c.v[kCueLevelEnd] = c.v[kCueSwellPeak] = 0.5f;
      c.v[kCueVibRate] = float(1 + loose * (band_[p].shake - 1));
      c.v[kCueVibDepth] = float(gParam[kVibrato] * std::clamp((end - on) / 0.6, 0.0, 1.0) * (lead ? 1.1 : 0.9));
      c.v[kCueVibDelay] = float(0.10 + 0.08 * loose * feel_.unit());
      c.v[kCueJoin] = !tied ? 0 : off && gParam[kConnect] * bondOf(tune, i - 1) < 0.75 ? 2 : 1;  // (the off-beats tongued lightly, slurred from there onto the beat)
      c.v[kCueEra] = 4, c.v[kCueMelody] = lead, c.v[kCuePhraseStart] = n.first;  // (no kCuePhraseEnd: a saxophone would fall three semitones there)
      c.v[kCueOwnLen] = float(end - on);
      // (each player has his own idea of it, the more the looser the section)
      const double own = phrased * (1 + 0.25 * loose * feel_.sym());
      const Shape shape{float(own * t.weight + more), float(own * t.taper), float(end - on), false, float(own * t.grow), alone && n.len >= 1 && (off || n.first) ? -50.0f : 0.0f, alone ? kEvened[std::clamp(s[p], kSoloLeast, kSoloMost) - kSoloLeast] : 0.0f};
      c.v[kCueAccent] = float(std::clamp(shape.weight / 6, -0.8f, 0.8f));
      const int vel = int(std::lround(std::clamp(76 + (alone ? 0.3 : 0.9) * (n.key - 76) + (off && n.len >= 1 ? 6 : 0) * (1 - std::min(phrased, 1.0)) + 0.5 * shape.weight / kDbAStep - (lead ? 0 : 4) + 3 * loose * feel_.sym(), 30.0, 120.0)));
      const double at = on + gParam[kLate] + together + ms;
      put(at, p, s[p], vel, c, loose * 7 * band_[p].detune, shape);
      put(end + gParam[kLate] + ms + (joined ? 0.012 : t.keep < 0.97 || phrased <= 0 ? 0 : -0.05), p, s[p], 0);
    }
  }

  // g: who plays, until which beat; chord(b): the harmony b beats into this bar. A ballad's bass goes in two and its hi-hat is only touched.
  // own: the bass's own bar, instead of walking (bassfigures.h). bar: the chorus's, -1 in a passage. breaks: all hit the first beat, short, and are back on the third.
  template <class Time, class Harmony> void rhythm(const Time& time, double beat, const Groove& g, const Harmony& chord, const std::vector<Pluck>* own = nullptr, int bar = -1, bool breaks = false) {
    const bool ballad = isBallad(character());
    if (character().dance != kSwingDance) return dancing(time, g, chord, patternOf(character().dance));
    const int usual = int(std::lround(14 * std::max(0.0f, gParam[kEnergy] - 0.34f))) - softer_;
    // The drummer who listens (brass.h): what he hits in this bar of the chorus, and by how much he and the bass lean on the beat.
    const double listens = ballad ? 0 : gParam[kDrummer];
    const double choice = drum_.unit();
    std::vector<Hit> hits;
    if (bar >= 0 && listens > 0) hits = hitsOf(bar, brassHeard() && !comesHome(bar) && frontAt(4.0 * bar) == kReedsLead, choice, chartOf(chorus_));
    const Lean lean = bar >= 0 ? leanOf(bar >> 3, gParam[kEnergy]) : Lean{0, 0};
    // The drummer swings wider than the reeds, whose eights lie against his: by up to 0.025 s, less in a fast song; none where they are even.
    const double share = (time(0.5) - time(0)) / beat, most = std::max(share, 0.86 - 0.00125 * 60 / beat);
    const double wider = beat * (std::min(share + 0.025 / beat * std::clamp((share - 0.5) / 0.05, 0.0, 1.0), most) - share);
    const auto near = [&](int pc) {  // (the bass's nearest place for it)
      int best = -1;
      for (int k = 28; k <= 47; ++k)
        if (k % 12 == pc && (best < 0 || std::abs(k - walkAt_) + 0.15 * std::abs(k - 37) < std::abs(best - walkAt_) + 0.15 * std::abs(best - 37))) best = k;
      return walkAt_ = best;
    };
    if (own && (g.who & kBassPlays)) {
      const std::vector<int> keys = keysOf(*own, chord(0), chord(4));
      for (size_t i = 0; i < own->size(); ++i) {
        const Pluck& p = (*own)[i];
        if (p.at >= g.until) continue;
        put(time(p.at) + 0.002 * feel_.sym(), kBass, keys[i], std::clamp(int(80 * p.level + 3 * feel_.sym()) + usual, softer_ ? 12 : 30, 118));
        put(time(std::min(p.at + p.len, g.until)), kBass, keys[i], 0);
      }
    }
    for (int b = 0; b < 4; ++b) {
      const int harder = usual + (bar >= 0 ? int(std::lround(listens * growth(4 * bar + b) * (comesHome(bar) ? 0.75 - 0.25 * b : 1) - (frontAt(4 * bar + b) == kReedsLead ? 0 : frontAt(4 * bar + b) == kImproviser ? 0.6 * kForVoice * listens : kForVoice * listens))) : 0);
      bassLean_ += 0.25 * (listens * lean.bass - bassLean_), drumLean_ += 0.25 * (listens * lean.drums - drumLean_);
      const Chord c = chord(b), after = chord(b + 1);
      const auto t = tonesOf(c.quality);
      const bool turns = after.root != c.root || after.quality != c.quality, begins = b == 0 || (b == 2 && [&] { const Chord o = chord(1); return o.root != c.root || o.quality != c.quality; }());
      // The bass walks: the root where a chord begins, a step into the next root before it changes, chord notes between.
      int key;
      const int was = walkAt_;
      const auto same = [&](int beats) { const Chord o = chord(beats); return o.root == c.root && o.quality == c.quality; };
      if (b == 0) shape_ = same(1) && same(2) ? shapeAfter(shape_, walk_.unit()) : -1;
      if (begins) key = near(c.root);
      else if (shape_ >= 0 && b < 3 && !turns) {
        const int up = kShapes[shape_][b - 1];
        key = up < 4 ? near((c.root + t[size_t(up)]) % 12) : walkAt_ = std::abs(was - 12 - 37) < std::abs(was + 12 - 37) ? was - 12 : was + 12;
        if (key < 28 || key > 47) key = near((c.root + t[1]) % 12);  // (no octave in reach)
      }
      else if (turns || b == 3) {
        const double d = walk_.unit();
        key = near((after.root + (d < 0.4 ? 1 : d < 0.75 ? 11 : 7)) % 12);
        if (key == was) key = near((after.root + (d < 0.4 ? 11 : 1)) % 12);
      } else key = near((c.root + t[b == 1 ? (walk_.unit() < 0.5 ? 1 : 2) : 2]) % 12);
      const double on = time(b) + 0.002 * feel_.sym();
      const bool now = b < g.until && !(breaks && b == 1), hit = breaks && b == 0;
      if (now && !own && (g.who & kBassPlays) && (!ballad || !(b & 1))) {
        put(on + bassLean_, kBass, key, 74 + int(4 * feel_.sym()) + (b & 1 ? 3 : 0) + harder + (hit ? 8 : 0) - (ballad ? 6 : 0));
        put(on + bassLean_ + (ballad ? 1.8 : hit ? 0.35 : 0.88) * beat, kBass, key, 0);
      }
      // The guitar, four to the bar: root, seventh (or sixth) and third, short.
      int root = c.root + 36;
      while (root < 41) root += 12;
      const int keys[3] = {root, root + t[3], root + 12 + t[1]};
      if (now && (g.who & kGuitarPlays)) {
        for (int k : keys) put(on + 0.003 + 0.002 * feel_.sym(), kGuitar, k, (b & 1 ? 66 : 56) + int(3 * feel_.sym()) + harder + (hit ? 14 : 0) - (ballad ? 8 : 0));
        for (int k : keys) put(on + (hit ? 0.25 : b & 1 ? 0.42 : 0.55) * beat * (ballad ? 1.4 : 1), kGuitar, k, 0);
      }
      // The hi-hat: let open on one and three, closed on two and four, the skip note before the next.
      if (now && (g.who & kHatPlays) && (!ballad || (b & 1))) {
        const auto accented = [&](double at) { return std::any_of(hits.begin(), hits.end(), [&](const Hit& h) { return h.hat > 0 && std::fabs(h.at - at) < 0.1; }); };
        const int firm = (b & 1 ? 66 : 54) + int(5 * feel_.sym()) + harder - (ballad ? 16 : 0);
        if (!accented(b)) put(on + drumLean_, kHat, b & 1 || hit ? 42 : 46, firm + (hit ? 14 : 0));
        // (the skip note: never the same twice for a drummer who listens; now and then none, now and then one more, and none where an accent is)
        const double skips = drum_.unit(), touch = drum_.sym();
        const bool skip = b & 1 ? skips >= 0.12 * listens : skips < 0.10 * listens;
        const int soft = b & 1 ? 40 + int(5 * feel_.sym()) : 34;
        if (skip && !ballad && !hit && !accented(b + 0.5)) put(time(b + 0.5) + wider + drumLean_, kHat, 46, std::max(20, soft + int(listens * (6 * touch + 0.5 * (harder - usual)))));
      }
      if (now && (b & 1)) snapping(on + drumLean_, b, bar, g, beat);
      if (now && (g.who & kKickPlays)) put(on + drumLean_, kKick, 36, (hit ? 50 : 30) + int(3 * feel_.sym()));  // (felt more than heard)
    }
    for (const Hit& h : hits) {
      const double at = time(h.at) + drumLean_ + 0.003 * drum_.sym(), own = 1 + 0.10 * drum_.sym();
      if (h.at >= g.until || (breaks && h.at < 2)) continue;
      if (h.snare > 0) put(at, Sound{kSnare, 0, 0.05, 2.5 * listens * own * h.snare, 0.9});
      if (h.hat > 0) put(at, kHat, 46, std::clamp(int(60 + 48 * listens * own * h.hat), 40, 118));
      if (h.kick > 0) put(at, kKick, 36, int(34 + 45 * listens * h.kick));
    }
  }

  // The singers snap their fingers with the hi-hat's closing on two and four (at: when it does), as one sound, not five: within a few thousandths of a second,
  // a little behind it in a slow song and before it in a fast one. An arrangement, not a habit: behind one singer's solo everyone but the soloist; else all of
  // them in the first A and the last, and one, another each time, in the second and the bridge; nobody in the bar before the last A, so that the brass comes
  // in out of nothing. In an opening or a return only where the bass is without the drummer; none once the song is on its way home, nor in the other dances.
  // Their hands sway, all or none for eight bars at a time: nearly always in a slow song, seldom in a fast one, where they snap in place.
  void snapping(double at, int b, int bar, const Groove& g, double beat) {
    if (gParam[kSnaps] <= 0) return;
    const int eight = bar >> 3, part = bar < 0 ? -1 : 4 * chorus_ + eight;
    if (bar < 0 ? passage_.closes || !(g.who & kBassPlays) || (g.who & kHatPlays) : bar == 23 || (ends_ && bar >= kBars - 2)) return;
    if (part != snapPart_) {
      snapPart_ = part, sways_ = snap_.unit() < 0.95 - 0.85 * std::clamp((60 / beat - 100) / 80, 0.0, 1.0);
      const int other = int(4 * snap_.unit());  // (never the same one twice in a row)
      snapper_ = kMezzo + other + (kMezzo + other >= snapper_);
    }
    const bool everyone = bar < 0 || eight == 0 || eight == 3, solo = bar >= 0 && eight < 3 && frontAt(4 * bar + b) == kDuet;
    const int soloist = int((4 * bar + b + 2) / 16) & 1 ? kMezzo : kMainMan;  // (as sing has them)
    const double pocket = std::clamp(0.008 * (140 - 60 / beat) / 50, -0.004, 0.008), apart = 0.0015 + 0.005 * gParam[kLoose];
    const double firm = (eight == 3 && bar >= 0 ? 1.15 : bar >= 0 && eight == 2 ? 0.8 : 1) * (b == 1 ? 1 : 1.1);  // (four a little more than two)
    for (int s = kMezzo; s < kTrumpet; ++s) {
      const double off = apart * (0.6 * band_[s].fingers->habit() + 0.4 * snap_.sym()), touch = 1 + 0.12 * snap_.sym();
      Shape shape;  // (weight: how firm; grow: 1 the hand sways, 0 it stays)
      shape.weight = float(gParam[kSnaps] * firm * touch), shape.grow = sways_;
      if (solo ? s != soloist : everyone || s == snapper_) put(at + pocket + off + band_[s].speaks - Fingers::kThrown, s, kSnap, b, {}, 0, shape);
    }
  }
  int snapPart_ = -2, snapper_ = kMainMan;
  bool sways_ = true;
  static constexpr int kSnap = -2;  // (a key that is no note: the singer's fingers)

  // The bass's second and third beats where a chord has the bar, as the chord's notes (0 root, 1 third, 2 fifth, 3 sixth or seventh; 4 the root's octave):
  // never the same twice in a row, and no note twice.
  static constexpr int kShapes[5][2] = {{1, 2}, {2, 1}, {2, 3}, {1, 3}, {2, 4}};
  static int shapeAfter(int last, double u) { const int k = int(u * (last < 0 ? 5 : 4)); return last >= 0 && k >= last ? k + 1 : k; }
  int shape_ = -1;

  // Another dance's bar: its pattern's first or second (dances.h). g's hi-hat is there the hands' percussion, its bass drum nothing of its own.
  template <class Time, class Harmony> void dancing(const Time& time, const Groove& g, const Harmony& chord, const Pattern& p) {
    const double from = 4 * (patternAt_ & 1), harder = 1 + 0.3 * (gParam[kEnergy] - 0.34) - softer_ / 60.0;
    const auto mine = [&](const Stroke& s, Rhythm who) { return (g.who & who) && s.at >= from && s.at < from + 4 && s.at - from < g.until; };
    for (const Stroke& s : p.bass) {
      if (!mine(s, kBassPlays)) continue;
      const double b = s.at - from, on = time(b) + 0.002 * feel_.sym();
      const Chord c = chord(b);
      const int pc = (c.root + (s.what == 1 ? tonesOf(c.quality)[2] : 0)) % 12;
      int key = -1;
      for (int k = 28; k <= 47; ++k) if (k % 12 == pc && (key < 0 || std::abs(k - 36 - 6 * (s.what == 2)) < std::abs(key - 36 - 6 * (s.what == 2)))) key = k;
      walkAt_ = key;
      put(on, kBass, key, std::clamp(int(80 * s.level * harder + 4 * feel_.sym()), 30, 118));
      put(time(b + 0.94 * s.len), kBass, key, 0);
    }
    for (const Stroke& s : p.guitar) {
      if (!mine(s, kGuitarPlays)) continue;
      const double b = s.at - from, on = time(b);
      const Chord c = chord(b);
      const auto t = tonesOf(c.quality);
      int root = c.root + 36;
      while (root < 41) root += 12;
      for (int k : {root, root + t[3], root + 12 + t[1]}) put(on + 0.003 + 0.002 * feel_.sym(), kGuitar, k, std::clamp(int(68 * s.level * harder + 3 * feel_.sym()), 30, 110)), put(time(b + s.len), kGuitar, k, 0);
    }
    for (const Stroke& s : p.hands)
      if (mine(s, kHatPlays)) {
        const double b = s.at - from;
        put(time(b) + 0.003 * feel_.sym(), Sound{Trap(s.what), 0, time(b + s.len) - time(b), s.level * harder * (1 + 0.08 * feel_.sym()), 0.9});
      }
  }
  double bassLean_ = 0, drumLean_ = 0;  // (s: brass.h leanOf, through a leaky integrator)
  int patternAt_ = 0, softer_ = 0;  // (softer_: how much less the rhythm section plays, in steps of the velocity)

  std::array<std::array<std::shared_ptr<const std::vector<float>>, 8>, 2> said_;
  bool heardBy(int seat) const { return part_ & (seat < kReeds || (seat >= kWhistle && seat < kTrumpet) ? 1 : seat < kWhistle ? 2 : 4); }  // (whose seat it is)
  void tell(const Event& e) {
    if (e.seat == kTrapSeat) {  // (the key: which of them, for the page; both halves know it, one plays it)
      if (e.sound.what < kClave) gKeys[kTrapSeat] = e.sound.what, trapEnds_ = e.at + (long long)(std::max(0.2f, float(e.sound.len)) * kFs);
      if (traps_) traps_->start(e.sound);
      return;
    }
    Player& p = band_[e.seat];
    if (e.key == kSnap) {  // (vel: its beat. The hand is where it lands while it is still silent)
      p.fingers->sway(e.vel, e.shape.grow), p.fingers->snap(e.shape.weight);
      if (part_ & 1) placeHand(e.seat, false);
      return;
    }
    if (e.key == kShout) {
      p.shouts = e.shape.weight;
      if (e.vel >= 100) {
        const auto k = size_t(std::find(std::begin(kCrierSeats), std::end(kCrierSeats), e.seat) - std::begin(kCrierSeats));
        if (auto& said = said_[size_t(e.vel - 100)][k]) p.shouter->start(std::move(said)), said = nullptr;
      } else if (heardBy(e.seat)) p.shouter->start(e.vel, e.shape.len);
      return;
    }
    if (e.vel == 0) {
      if ((p.blown || p.mouth) && p.key == e.key && e.at - p.since < (long long)(0.03 * kFs)) return;  // (a joined note's late end, and the next has its key)
      if (p.horn && p.stab && p.key == e.key) p.horn->endWithTongue();
      if (p.hands) p.hands->noteOff(e.key);
      if (p.key == e.key) p.until = e.at + (long long)(kRings * kFs);  // (not a slur's last key)
      if (p.mouth) p.mouth->stop(e.key);
      if (e.seat == kGuitar) chord_.erase(std::remove(chord_.begin(), chord_.end(), e.key), chord_.end());
      if (p.key == e.key) p.key = gKeys[e.seat] = -1;
      return;
    }
    p.until = 1ll << 62, p.since = e.at;
    if (p.blown && p.hands) {
      if (p.key == e.key) p.hands->noteOff(e.key);  // (the same note again: tongued)
      p.hands->direct(e.cue);
      p.hands->setTuning(e.cents);
      p.weight = e.shape.weight, p.taper = e.shape.taper, p.grow = e.shape.grow, p.scoop = e.shape.scoop, p.even = e.shape.even, p.len = e.shape.len, p.age = 0, p.stab = e.shape.stab, p.joined = e.cue.v[kCueJoin] == 1;
      if ((e.shape.taper > 0 || e.shape.grow > 0) && p.reed) {  // (a trumpet's lips would stop: its level alone goes down)
        BodyCourse c;
        c.len = e.shape.len;
        for (int k = 0; k < BodyCourse::kPoints; ++k) c.d[k] = float(0.5 * levelAt(0, std::max(0.0f, e.shape.taper), e.shape.grow, double(k) / (BodyCourse::kPoints - 1)) / kDbAStep);
        p.hands->bodyCourseNext(c), p.hands->bodyNext(e.vel);
      }
      if (e.seat == kClarinet) p.hands->setModWheel(0.35 * e.cue.v[kCueVibDepth]);  // (clarinettists play straight, but these did not)
    }
    if (e.seat == kGuitar) chord_.push_back(e.key);
    if (e.seat == kHat || e.seat == kKick) {  // (the drums' next stroke, or the next bar)
      const long long soon = e.at + (long long)(0.03 * kFs);
      const auto next = std::find_if(due_.begin(), due_.end(), [&](const Event& d) { return (d.seat == kHat || d.seat == kKick) && d.vel > 0 && d.at > soon; });
      punch_.stroke(double((next != due_.end() ? next->at : nextBar_ + (long long)(kAhead * kFs)) - e.at) / kFs);
    }
    if (e.seat == kHat && e.key == 46 && hat_) hat_->footNext(e.vel > 74 ? 0.7 : 0.3);  // (an accent rings)
    if (p.hands) p.hands->noteOn(e.key, e.vel);
    if (p.mouth) p.mouth->start(e.sung);
    if (e.seat == kKick && kick_) kick_->strike(e.vel);
    p.key = gKeys[e.seat] = e.key;
  }

  void block(float* l, float* r, int n) {
    while (playing_ && !over_ && double(nextBar_ - now_) < 0.12 * kFs) write();
    while (!due_.empty() && due_.front().at < now_ + n) tell(due_.front()), due_.erase(due_.begin());
    while (!bars_.empty() && bars_.front().at <= now_) heard_ = bars_.front().bar, heardFrom_ = bars_.front().at, heardChorus_ = bars_.front().chorus, heardStands_ = bars_.front().stands, heardBeat_ = bars_.front().beat, bars_.erase(bars_.begin());
    if (gKeys[kTrapSeat] >= 0 && now_ >= trapEnds_) gKeys[kTrapSeat] = -1;
    SongClock& clock = SongClock::get();
    clock.valid = playing_, clock.beatLen = heardBeat_, clock.now = double(now_) / kFs;
    // The section breathes as one: its swell follows the lead's height and the note's age, through a leaky integrator.
    const int lead = band_[kClarinet].key >= 0 ? band_[kClarinet].key : band_[kAlto1].key;
    arcTo_ = lead < 0 ? -0.10f : float(0.012 * (lead - 75));
    static const float kSlow = float(1 - std::exp(-kBlock / (0.35 * kFs)));
    const float* src[kHeard];
    float ear[kHeard][kBlock], *ears[kHeard], early[kHeard];
    near_ += (gParam[kRoom] - near_) * float(1 - std::exp(-n / (0.1 * kFs)));
    const float direct = std::exp2(2.0f - 4.0f * near_);  // (near the band: its own sound x 4, far: x 1/4)
    // The brass by its sections, before each has a level of its own.
    for (int s = kTrumpet; s < kTrapSeat; ++s) {
      Player& p = band_[s];
      if (now_ >= p.until) std::fill(p.x, p.x + n, 0.0f);
      else p.render(n);
      if (p.hands) p.phrase(n);
    }
    if (part_ & 4)
      for (Evener* e : {&trumpets_, &trombones_}) {
        Player* const p = &band_[kTrumpet + (e == &trumpets_ ? 0 : kTromboneOne)];
        float* const three[3] = {p[0].x, p[1].x, p[2].x};
        e->run(three, n, gParam[kPunch]);
      }
    for (int s = 0; s < kHeard; ++s) {
      Player& p = band_[s];
      if (p.reed && p.hands) p.arc += (arcTo_ * gParam[kSwell] - p.arc) * kSlow, p.hands->setBreath(p.arc), p.hands->setLipRoll(p.scoop / 200 * std::exp(-std::max(0.0, p.age - 0.07) / 0.07));
      if (s < kTrumpet && !(s == kKick && kick_)) p.render(n);  // (the kick with the hi-hat)
      if (s == kHat && kick_) kick_->render(band_[kKick].x, n, band_[kKick].gain), punch_.run(p.x, band_[kKick].x, n, gParam[kPunch]);
      if (p.reed && p.hands) p.phrase(n);
      if (p.shouter && p.shouter->heard()) p.shouter->add(p.x, n, kShoutGain * p.shouts * gParam[kShouts]);
      level_[s] += (gLevel[s] - level_[s]) * float(1 - std::exp(-n / (0.01 * kFs)));
      for (int k = 0; k < n; ++k) p.x[k] *= level_[s];
      if (s == kKick && traps_) {
        float* t = band_[kTrapSeat].x;
        traps_->render(t, n);
        level_[kTrapSeat] += (gLevel[kTrapSeat] - level_[kTrapSeat]) * float(1 - std::exp(-n / (0.01 * kFs)));
        for (int k = 0; k < n; ++k) p.x[k] += level_[kTrapSeat] * (std::fabs(t[k]) < 1e6f ? t[k] : 0);
      }
      if (p.reed && p.hands) {
        const double bar = double(now_ - heardFrom_) / kFs / heardBeat_;
        p.mover.step(n / kFs, kSaxMoves, bar, p.key >= 0, playing_ && (heard_ >= kBars ? heardStands_ : leads(s, frontAt(4 * heard_ + std::min(3.9, bar), heardChorus_))), p.level(), playing_ ? gParam[kMove] : 0, gParam[kLoose], p.late, p.size);
        gPose[3 * s] = float(p.mover.side()), gPose[3 * s + 1] = float(p.mover.down()), gPose[3 * s + 2] = float(p.mover.rise());
        if (((turn_ + s) & 7) == 0 && p.mover.went()) {  // (each in its turn, every 5 ms)
          p.model->setBellPose(p.mover.down(), p.mover.side(), p.mover.at());
          room_.moveParts(s, p.model->partPlaces(), p.model->partLobes());
        }
        p.model->feedBeam(p.x, n);
        for (int j = 0; j < p.model->parts(); ++j) parts_[size_t(room_.partFrom(s) + j)] = p.model->takePart(n, j);
      }
      if (p.fingers && (part_ & 1)) {
        std::copy(p.x, p.x + n, p.said), std::fill(p.snapped, p.snapped + n, 0.0f);
        p.fingers->add(p.snapped, n, kSnapGain * level_[s]);
        for (int k = 0; k < n; ++k) p.x[k] += p.snapped[k];
        parts_[size_t(room_.partFrom(s))] = p.said, parts_[size_t(room_.partFrom(s) + 1)] = p.snapped;
      }
      src[s] = p.x, ears[s] = ear[s], early[s] = direct * (p.mouth && p.shouter ? 1 + kLeansIn * float(p.shouter->leans(n / kFs)) : 1);
    }
    std::fill(l, l + n, 0.0f), std::fill(r, r + n, 0.0f);
    ++turn_;
    room_.setPartSignals(parts_.empty() ? nullptr : parts_.data());
    room_.process(src, n, ears, l, r, early);
    const float even = kMaster / std::sqrt(0.3f + 0.7f * direct * direct);
    for (int k = 0; k < n; ++k) l[k] *= even, r[k] *= even;
    now_ += n;
  }
  float level_[kSeats] = {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1};
  static constexpr float kMaster = 1;
};
constexpr float Band::kBalance[kSeats];
std::unique_ptr<Band> gBand;
}  // namespace

API void sw_init(uint32_t a, uint32_t b, int part) { gBand.reset(), gBand.reset(new Band(uint64_t(a) << 32 | b, part & 7)); }  // (part: 1 the reeds and voices, 2 the rhythm section, 4 the brass, or their sum: 7 all)
API void sw_set(int p, float v) { if (p >= 0 && p < kParams && std::isfinite(v)) gParam[p] = std::clamp(v, kLow[p], kHigh[p]), p == kEnergy || p == kHumour || p == kDance ? setManner() : void(); }
API float sw_get(int p) { return p >= 0 && p < kParams ? gParam[p] : 0; }
API void sw_level(int seat, float g) { if (seat >= 0 && seat < kSeats && std::isfinite(g)) gLevel[seat] = std::clamp(g, 0.0f, 4.0f); }
API void sw_play(int on) { gBand->play(on != 0); }
API void sw_from(int bar) { gBand->from(bar); }  // (the next bar written is this one; -1: the song from its opening)
API void sw_end(int on) { gBand->end(on != 0); }  // (the song ends after its next A part)
API int32_t* sw_ask(int slot) { static int32_t what[5]; gBand->ask(slot, what); return what; }  // (what[0] 0: nothing)
API float* sw_cry(int serial, int who, int length) { return gBand->cry(serial, who, length); }
API void sw_cried(int serial) { gBand->cried(serial); }
API int sw_bar() { return gBand->barNow(); }  // (0 .. 31; from 32 on: in the opening; from 64 on: in a return; from 96 on: in the ending; 128: the song is over)
API float sw_manner(int p, float energy, float humour) {  // (what they would make of a setting; needs no sw_init)
  const std::array<float, kParams> had = [] { std::array<float, kParams> a; std::copy(gParam, gParam + kParams, a.begin()); return a; }();
  gParam[kEnergy] = energy, gParam[kHumour] = humour, setManner();
  const float v = sw_get(p);
  std::copy(had.begin(), had.end(), gParam);
  return v;
}
API float* sw_poses() { return gPose; }  // (three floats a reed)
API int* sw_keys() { return gKeys; }
API float* sw_out() { return gOut; }  // (left, and right 4096 floats further)
API float* sw_in() { return gIn; }    // (what the other parts made, added up, as sw_out has it; taken by sw_finish)
API void sw_render(int n) { gBand->render(std::clamp(n, 0, kMost)); }
API void sw_finish(int n) { gBand->finish(std::clamp(n, 0, kMost)); }
