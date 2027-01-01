// A lead synth's echo, the studio's (research/synth_leads.md): one delay as long as a note of the song
// (a dotted eighth or so), its repeats darker each time and from side to side, kept down while the lead
// plays and let up in its pauses: the line stays clear and its phrase ends are answered. (The return is
// ducked, not the send or the regeneration: what comes up in a pause is the phrase just played.)
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "rng.h"
#include "vibwheel.h"

namespace pajupilli {

// The echo's length (s) at a quarter's: of the dotted eighth, the eighth and the quarter (and, at slow
// tempos, the sixteenth's multiples below them) the one nearest to 0.35 s by ratio.
inline double echoBeats(double quarter) {
  double best = 0.75, d = 1e9;
  for (double b : {0.75, 0.5, 1.0, 0.25, 0.375}) {
    const double x = std::fabs(std::log(b * quarter / 0.35)) + (b == 0.75 ? 0 : 0.15);  // (the dotted eighth first)
    if (x < d) { d = x; best = b; }
  }
  return best;
}

class LeadEcho {
 public:
  struct Spec { double fs = 48000, sendDb = -6, feedback = 0.38, lowHz = 250, highHz = 3200, duckDb = 11, across = 0.45, vibCents = 0, vibPerQuarter = 2, wander = 0.05, wanderSec = 0.4; unsigned seed = 1;
                // Two lines feeding each other, one to each side (0.6 over): every repeat has its own side for all its length. False:
                // one line, its whole return swung from side to side by a clock, whenever the note was played (until 2026-12-31).
                bool sides = true; double sidesAcross = 0.6; };
  explicit LeadEcho(const Spec& s) : s_(s) {
    // The wheel (src/vibwheel.h) with a motor's body: its speed wandering, 40 ms of inertia; drawn by the
    // error itself, at once. It counts in the song's time: its rate 1 is vibPerQuarter turns a quarter, rolled
    // by a sample's share of them in add(), so at a tempo change it follows at once.
    vib_.seed(streamSeed(Stream::kLeadEchoVibrato, s.seed));
    vib_.body = WheelBody::motor(s.wander, s.wanderSec, 0.04);
    vib_.sync.straight = true;
    vib_.sync.ease = vib_.sync.forget = 0;
    vib_.setSpeed(1);
    line_.assign(size_t(2.0 * s.fs) + 1, 0.0f);
    if (s.sides) line2_.assign(line_.size(), 0.0f), shortR_.assign(kShort, 0.0f);
    send_ = float(std::pow(10.0, s.sendDb / 20));
    lp_ = float(1 - std::exp(-2 * M_PI * s.highHz / s.fs));
    hp_ = float(1 - std::exp(-2 * M_PI * s.lowHz / s.fs));
    up_ = float(1 - std::exp(-1 / (0.008 * s.fs)));    // (the dry sound's level: up in 8 ms,
    down_ = float(1 - std::exp(-1 / (0.06 * s.fs)));   // down in 60 ms: the hall's tail is not playing)
    fall_ = float(std::exp(-1 / (6.0 * s.fs)));        // (its usual loudest: falls over 6 s)
    gUp_ = float(1 - std::exp(-1 / (0.15 * s.fs)));
    gDown_ = float(1 - std::exp(-1 / (0.02 * s.fs)));
    fade_ = float(1 / (0.05 * s.fs));
    short_.assign(kShort, 0.0f);
    gVib_ = float(1 - std::exp(-1 / (0.08 * s.fs)));
  }
  // The time it is to have (s): a change is crossfaded over 50 ms, no pitch glide.
  void setTime(double sec) {
    const size_t d = std::clamp(size_t(std::lround(sec * s_.fs)) - (s_.vibCents > 0 ? kShort / 2 : 0), size_t(64), line_.size() - 1);
    if (now_ == 0) now_ = old_ = d;
    if (x_ >= 1 && (d > now_ ? d - now_ : now_ - d) > 48) { old_ = now_; now_ = d; x_ = 0; }
  }
  // Where the song is (quarters; the quarter's length, s): the vibrato's phase is the song's. The pitch is
  // true on its cycle's start (on the beat, and the half cycle), sharpest and flattest between; the two
  // sides are opposite, so the pair's middle keeps the pitch. It is on the return, not in the loop:
  // every repeat has the same. Full in the pauses, a third under the playing.
  // How the note now in the first repeat is to be shaken: 0 .. 1.
  void setVibrato(double x) { want_ = float(x); }
  // The vibrato is a wheel of fixed radius turning: `speed` x the eighths' rate, and, at
  // full speed, drawn to the song's phase (a third of a turn's error gone in about two turns, never a jump). Slower, its pitch
  // swings less (the swing is the radius times the speed), and it stops where it is.
  void setBeat(double beat, double quarter, double speed = 1, bool locked = true) {
    perSample_ = 1 / (quarter * s_.fs);
    const double want = beat * s_.vibPerQuarter;
    if (turn0_) { vib_.setAngle(want); vib_.setSpeed(1); turn0_ = false; }
    // (Its speed wanders: a first-order noise of `wander` rms, remembered for `wanderSec`; the drawing to the
    // song's phase keeps its mean. A block's step.)
    vib_.rateMul = speed;
    vib_.sync.pull = locked ? 0.6 : 0.0;
    vib_.steer(64 / s_.fs, 1, 1, want);
  }
  void add(float* l, float* r, int n) {
    if (now_ == 0) return;
    const size_t size = line_.size();
    const float fb = float(s_.feedback), across = float(s_.across);
    for (int i = 0; i < n; ++i) {
      const float in = 0.5f * (l[i] + r[i]), a = std::fabs(in);
      env_ += (a > env_ ? up_ : down_) * (a - env_);
      top_ = std::max(env_, top_ * fall_);
      // How much it plays: full from 6 dB under its usual loudest, none from 18 dB under.
      float play = 0;
      if (env_ > 1e-5f) play = std::clamp((20 * std::log10(env_ / top_) + 18) / 12, 0.0f, 1.0f);
      duck_ += (play > duck_ ? gDown_ : gUp_) * (play - duck_);
      const float g = std::pow(10.0f, float(-s_.duckDb / 20) * duck_);
      x_ = std::min(1.0f, x_ + fade_);
      auto tap = [&](size_t d) { return line_[(at_ + size - d) % size]; };
      float e = x_ < 1 ? (1 - x_) * tap(old_) + x_ * tap(now_) : tap(now_);
      lpA_ += lp_ * (e - lpA_);  // (darker, and thinner, each time round)
      lpB_ += lp_ * (lpA_ - lpB_);
      hpA_ += hp_ * (lpB_ - hpA_);
      e = lpB_ - hpA_;
      if (s_.sides) {
        // (the second line's return, through filters of its own: the first repeat is the first line's, the second this one's)
        auto tap2 = [&](size_t d) { return line2_[(at_ + size - d) % size]; };
        float e2 = x_ < 1 ? (1 - x_) * tap2(old_) + x_ * tap2(now_) : tap2(now_);
        lpA2_ += lp_ * (e2 - lpA2_);
        lpB2_ += lp_ * (lpA2_ - lpB2_);
        hpA2_ += hp_ * (lpB2_ - hpA2_);
        e2 = lpB2_ - hpA2_;
        line_[at_] = in + fb * e2;
        line2_[at_] = fb * e;
        if (++at_ == size) at_ = 0;
        const float ac = float(s_.sidesAcross), w = send_ * g;
        float wl = w * (e * (1 + ac) + e2 * (1 - ac)), wr = w * (e * (1 - ac) + e2 * (1 + ac));
        if (s_.vibCents > 0) {
          short_[sAt_] = wl, shortR_[sAt_] = wr;
          const float m = swing();
          wl = read(short_, float(kShort / 2) + m);
          wr = read(shortR_, float(kShort / 2) - m);
          if (++sAt_ == kShort) sAt_ = 0;
        }
        vib_.roll(s_.vibPerQuarter * perSample_);
        l[i] += wl;
        r[i] += wr;
        continue;
      }
      line_[at_] = in + fb * e;
      if (++at_ == size) at_ = 0;
      // (The sides: over to the other every echo time.)
      if (++turn_ >= now_) { turn_ = 0; side_ = -side_; }
      pan_ += gUp_ * (side_ - pan_);
      const float w = send_ * g * e;
      float wl = w, wr = w;
      if (s_.vibCents > 0) {
        short_[sAt_] = w;
        const float m = swing(), mid = float(kShort / 2);
        wl = read(short_, mid + m);
        wr = read(short_, mid - m);
        if (++sAt_ == kShort) sAt_ = 0;
      }
      vib_.roll(s_.vibPerQuarter * perSample_);
      l[i] += wl * (1 - across * pan_);
      r[i] += wr * (1 + across * pan_);
    }
  }

 private:
  static constexpr int kShort = 256;
  // (the vibrato's place now, samples of delay about the middle)
  float swing() {
    const double cyc = s_.vibPerQuarter * perSample_, amp = s_.vibCents * 5.7762e-4 / (2 * M_PI * cyc);
    const float depth = float(std::min(amp, double(kShort / 2 - 8))) * (1 - 0.67f * duck_) * (have_ += gVib_ * (want_ - have_));
    return depth * float(vib_.re());
  }
  // (`back` samples ago, between samples by a four-point Hermite)
  float read(const std::vector<float>& of, float back) const {
    const int k = int(back);
    const float f = back - float(k);
    auto at = [&](int j) { return of[size_t((sAt_ - j + 2 * kShort) % kShort)]; };
    const float a = at(k - 1), b = at(k), c = at(k + 1), d = at(k + 2);
    const float c1 = 0.5f * (c - a), c2 = a - 2.5f * b + 2 * c - 0.5f * d, c3 = 0.5f * (d - a) + 1.5f * (b - c);
    return ((c3 * f + c2) * f + c1) * f + b;
  }
  std::vector<float> short_, shortR_, line2_;  // (the last two: Spec::sides)
  float lpA2_ = 0, lpB2_ = 0, hpA2_ = 0;
  int sAt_ = 0;
  float want_ = 1, have_ = 1, gVib_ = 0;
  double perSample_ = 1e-5;
  bool turn0_ = true;
  VibWheel vib_;
  Spec s_;
  std::vector<float> line_;
  size_t at_ = 0, now_ = 0, old_ = 0, turn_ = 0;
  float send_, lp_, hp_, up_, down_, fall_, gUp_, gDown_, fade_, x_ = 1;
  float env_ = 0, top_ = 1e-3f, duck_ = 0, lpA_ = 0, lpB_ = 0, hpA_ = 0, side_ = 1, pan_ = 1;
};

}  // namespace pajupilli
