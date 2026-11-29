// Three staircase oscillators, each on an analog clock of its own (research/clock_fusion.md): the 1985
// Italian DCO's way of making a wave, without its shared clocks, fused as the 1970 three-oscillator
// monosynth fuses its own.
//
//   - A wave: a counter walks a resistor ladder (24.9 / 49.9 / 100 / 200 k, the fifth bit through 402 k) up in 32
//     steps: a saw; a transistor with equal collector and emitter resistors folds it into a triangle; a
//     comparator cuts it into a pulse. Switched together, not faded: here a table of 32 levels per
//     oscillator. Each ladder's resistors and each fold are its own (1 %): no two staircases alike.
//   - A clock: there two one-shot pairs for the whole instrument, divided down by whole numbers to a tuning
//     grid, every voice beating alike. Here an RC oscillator per oscillator and per voice, its frequency
//     a control voltage's exponential, 32 x the note: tuned by ear at power-on (a cent or two off), wandering
//     with its own temperature (a cent or two over tens of seconds), its threshold's noise jittering
//     each period a little. Nothing divides, nothing locks: the beats never repeat.
//     (PJ_FUSION_GRID=1: whole divisors of a 2 MHz clock each, for the tuning grid's sound.)
//     Or, as there, a clock the voices share (Osc::shared; lead-bass+lead): no tuning error, wander or jitter
//     of the voice's own, so every voice's oscillators stand exactly `cents` apart; only where the counters
//     happen to be differs.
//   - The fusion is the caller's: the three summed at the mixer, hot into the transistor ladder.
//
// Band-limited: each step a polyBLEP at 4 x the sample rate (31 and 33 x a high note would fold back
// otherwise), a 64-tap low-pass down.
#pragma once

#include <algorithm>
#include <cmath>
#include <vector>

#include "knob.h"
#include "rng.h"

namespace pajupilli {

class ClockOscBank {
 public:
  static constexpr int kOsc = 3, kSteps = 32, kOver = 4, kTaps = 64;
  // Each oscillator: its interval (semitones from the note), the detune set by ear (cents), and its
  // waves' shares (the saw +-1; the pulse's width from the key), whether it runs on the instrument's clock,
  // and (the first's, for all) the pulse's width under a soft key and a hard one. All shares 0: absent.
  struct Osc {
    double semis, cents, saw, tri, pulse;
    bool shared = false;
    double wSoft = 0.5, wHard = 0.2;
  };

  ClockOscBank() {
    // The low-pass down: a windowed sinc at 0.42 of the output's rate.
    double sum = 0;
    for (int i = 0; i < kTaps; ++i) {
      const double x = i - 0.5 * (kTaps - 1), fc = 0.42 / kOver, u = 2 * M_PI * i / (kTaps - 1);
      const double w = 0.35875 - 0.48829 * std::cos(u) + 0.14128 * std::cos(2 * u) - 0.01168 * std::cos(3 * u);
      h_[i] = std::sin(2 * M_PI * fc * x) / (M_PI * x) * w;
      sum += h_[i];
    }
    for (double& v : h_) v /= sum;
  }
  void init(double fs, const Osc (&osc)[kOsc], unsigned seed, double analog) {
    fs_ = fs;
    analog_ = analog;
    std::copy(osc, osc + kOsc, osc_);
    for (Osc& o : osc_) o.cents *= knob("PJ_FUSION_DETUNE", 1.0);
    grid_ = knob("PJ_FUSION_GRID", 0) > 0;
    for (int k = 0; k < kOsc; ++k) {
      Run& r = run_[k];
      r = Run();
      r.on = osc_[k].saw != 0 || osc_[k].tri != 0 || osc_[k].pulse != 0;
      r.wander = osc_[k].shared ? 0.0 : analog_;
      r.rng.reseed((uint64_t(0xC10C) << 40) | (uint64_t(seed) << 8) | uint64_t(k));
      // The ladder: five bits' weights, each resistor within 1 %.
      static const double kOhm[5] = {24.9, 49.9, 100, 200, 402};
      double g[5], total = 0;
      for (int b = 0; b < 5; ++b) total += g[b] = 1 / (kOhm[b] * (1 + 0.01 * analog_ * r.rng.sym()));
      for (int n = 0; n < kSteps; ++n) {
        double v = 0;
        for (int b = 0; b < 5; ++b)
          if (n & (16 >> b)) v += g[b];
        r.saw[n] = 2 * v / total - 1;
      }
      r.fold = 0.02 * analog_ * r.rng.sym();                 // (the fold's trimmer, off its middle)
      r.tune = 1.0 * r.wander * r.rng.sym();                  // cents: tuned by ear
      r.master = 1 + 2e-3 * r.rng.sym();                     // (the grid's own master clock)
      r.phase = r.rng.unit();
      r.count = int(r.rng.unit() * kSteps);
      r.warm = 1.0 * r.wander * r.rng.sym();
      wave(k);
    }
    reset();
  }
  void reset() {
    std::fill(line_, line_ + kTaps, 0.0);
    at_ = 0;
    for (Run& r : run_) { r.prev = r.table[r.count]; r.corr = 0; }
  }
  // Once a control block (dt s): the note (fractional MIDI), the key's speed (0..1: harder, a narrower pulse).
  void control(double note, double vel, double dt, double detune = 1) {
    for (int k = 0; k < kOsc; ++k) {
      Run& r = run_[k];
      // (The clock's own temperature: 1.5 c rms over ~20 s; and its supply's flicker, 0.4 c rms over ~0.3 s.)
      r.warm += -dt / 20 * r.warm + r.wander * 1.5 * std::sqrt(2 * dt / 20) * 1.732 * r.rng.sym();
      r.flick += -dt / 0.3 * r.flick + r.wander * 0.4 * std::sqrt(2 * dt / 0.3) * 1.732 * r.rng.sym();
      double f = 440 * std::exp2((note + osc_[k].semis - 69 + (detune * osc_[k].cents + r.tune + r.warm + r.flick) / 100) / 12);
      if (grid_) {
        const double clock = 2e6 * r.master * std::exp2((detune * osc_[k].cents + r.warm + r.flick) / 1200);
        f = clock / (16 * std::max(1.0, std::round(2e6 * r.master / (16 * 440 * std::exp2((note + osc_[k].semis - 69) / 12)))));
      }
      r.inc = std::min(f, 0.2 * fs_) * kSteps / (fs_ * kOver);  // clock ticks per fine sample
    }
    const double width = osc_[0].wSoft - (osc_[0].wSoft - osc_[0].wHard) * std::clamp(vel, 0.0, 1.0);  // (the fusion: a square when soft, 20 % at the hardest)
    if (std::fabs(width - width_) > 0.5 / kSteps) {
      width_ = width;
      for (int k = 0; k < kOsc; ++k) wave(k);
    }
  }
  // One sample: the three summed.
  double sample() {
    for (int i = 0; i < kOver; ++i) {
      double s = 0;
      for (int k = 0; k < kOsc; ++k) {
        Run& r = run_[k];
        if (!r.on) continue;
        double back = 0, ahead = 0;
        r.phase += r.inc;
        while (r.phase >= 1) {
          // A tick `d` of this fine sample before its end. (The counter's wrap: a period, with its jitter.)
          r.phase -= 1;
          const double d = std::min(r.phase / r.inc, 1.0), from = r.table[r.count];
          if (++r.count == kSteps) {
            r.count = 0;
            r.phase += 1.5e-3 * kSteps * 0.1 * r.wander * r.rng.sym();
            r.phase = std::max(r.phase, 0.0);
          }
          const double h = r.table[r.count] - from;
          back += h * d * d / 2;
          ahead -= h * (1 - d) * (1 - d) / 2;
        }
        s += r.prev + back;
        r.prev = r.table[r.count] + ahead;
      }
      line_[at_] = s;
      at_ = (at_ + 1) & (kTaps - 1);
    }
    double y = 0;
    for (int i = 0; i < kTaps; ++i) y += h_[i] * line_[(at_ + i) & (kTaps - 1)];
    return y;
  }
  double frequency(int k) const { return run_[k].inc * fs_ * kOver / kSteps; }

 private:
  struct Run {
    double saw[kSteps] = {}, table[kSteps] = {};
    double fold = 0, tune = 0, master = 1, warm = 0, flick = 0, phase = 0, inc = 0, prev = 0, corr = 0;
    int count = 0;
    bool on = true;
    double wander = 1;  // (the clock's imperfections; 0 on the instrument's)
    Rng rng{1};
  };
  void wave(int k) {
    Run& r = run_[k];
    const Osc& o = osc_[k];
    double mean = 0;
    for (int n = 0; n < kSteps; ++n) {
      const double tri = 1 - 2 * std::fabs(r.saw[n] - r.fold), pulse = r.saw[n] > 1 - 2 * width_ ? 1.0 : -1.0;
      r.table[n] = o.saw * r.saw[n] + o.tri * tri + o.pulse * pulse;
      mean += r.table[n] / kSteps;
    }
    for (double& v : r.table) v -= mean;  // (the mixer is AC coupled)
  }
  double fs_ = 48000, analog_ = 1, width_ = 0.5;
  bool grid_ = false;
  Osc osc_[kOsc] = {};
  Run run_[kOsc];
  double h_[kTaps], line_[kTaps] = {};
  int at_ = 0;
};

}  // namespace pajupilli
