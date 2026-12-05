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
//   - Moved, if asked (0: still), by LFOs of the voice's own, free, none synced to anything (PJ_OSC_PWM, _SHAPE,
//     _SHAPEMOD, _WARP add to every patch's):
//       pwm: the square's edge, moved by a sine, up to this share of the period either way (0.2: the width
//       0.3 .. 0.7 about a half), anywhere, not only at a step; at most 0.2, and never past 4 % from an end.
//       Its average stays at zero: as the up part narrows its level rises and the down part's comes nearer zero;
//       shape: the triangle's "width": -1 a saw, 0 the triangle, 1 a square. Interpolated along time, not between
//       levels: towards the saw its peak moves to the period's end, towards the square its flanks steepen about
//       their middle and the tops flatten. Its fundamental is held, so the sweep changes its colour only;
//       shapeMod: that, swept;
//       warp: the same edge moved by 32 triangle LFOs of its own instead, summed (0.45 Hz x 0.25 .. 4, uniform, each its own): a wandering
//       that never repeats, its reach (smoothly limited) this share of the period.
//       triWarp: the triangle walks the ladder's 32 levels up and down, 62 steps, each step's length moved by a
//       triangle LFO of its own (its speed as warp's), at most this share (0.5) either way: triLfos 32, one to a level, the
//       same going up and down; 62, each step its own (in place of shape). The 62 are brought back to a
//       period's length, the average to zero (PJ_OSC_TRIWARP, PJ_OSC_TRILFOS).
//     All latched once a period.
//   Whatever moves the steps, the period keeps its length (every plan is scaled to 32 ticks) and its mean is zero: what is done
//   to the wave within a period is for its overtones, never a subharmonic or a pitch.
//   - The attack (setAttack): the LFOs reach further at a hard key's start: each step's length also x exp(a x its LFO), a
//     falling as the note goes on; more overtones for the moment, the fundamental's phase and size held (no scoop of the
//     pitch, no thump). In proportion to the LFOs' depth: none without them. PJ_OSC_ATTACK (1.5: a at the hardest key).
//   - The twin (Osc::twin): the moved triangle twice on one counter, in step: the same clock, phase and knobs, each with 62
//     LFOs at its own speeds, one for the left ear (sample()), one for the right (right()); everything else the same in
//     both. PJ_OSC_TWIN=0: one.
//   - The shape (setShape, the knobs; research/wave_morph.md; null: none of this): the triangle as 62 step lengths set by how
//     the time is shared between rise and fall and between the levels (a Beta law), its fundamental's phase held, a
//     noise with memory, the Ah's source; the tract that follows is in shape().
//   - The fusion is the caller's: the three summed at the mixer, hot into the transistor ladder.
//
// Band-limited: each step a polyBLEP at 4 x the sample rate (31 and 33 x a high note would fold back
// otherwise), a 64-tap low-pass down.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "knob.h"
#include "detune.h"
#include "rng.h"

namespace pajupilli {

class ClockOscBank {
 public:
  static constexpr int kTri = 62, kBlock = 16 /* samples a control block */, kSegs = 32 + 62 + 6;
  static constexpr int kOsc = 3, kSteps = 32, kOver = 4, kTaps = 64;
  // Each oscillator: its interval (semitones from the note), the detune set by ear (cents), and its
  // waves' shares (the saw +-1; the pulse's width from the key), whether it runs on the instrument's clock,
  // and (the first's, for all) the pulse's width under a soft key and a hard one. All shares 0: absent.
  struct Osc {
    double semis, cents, saw, tri, pulse;
    bool shared = false;
    double wSoft = 0.5, wHard = 0.2;
    double pwm = 0, shape = 0, shapeMod = 0, warp = 0, triWarp = 0, triLfos = 62;  // (see above)
    bool twin = false;  // (its triangle twice, on one counter: the left's LFOs, the right's; needs a shared clock)
    double atKey = -1;  // (at an attack its counter stands here, a share of the period: the same punch each time; below 0: it runs free)
  };

  // Where the knobs stand: rise's share of the time (0 a falling saw, 1 a rising), the dwell's exponent (1 a triangle, 1/2 a
  // sine, 0 a square), the LFOs' depth (below 0: the patch's), the noise (0..1) and the vowels' amounts (0..1 each: Ah, Eh, Oh).
  struct Shape {
    double rise = 0.5, dwell = 1, lfos = -1, noise = 0, ah = 0, eh = 0, oh = 0;
    bool operator==(const Shape& o) const { return rise == o.rise && dwell == o.dwell && lfos == o.lfos && noise == o.noise && ah == o.ah && eh == o.eh && oh == o.oh; }
  };
  // How far past their depth the LFOs reach now (the exponent; 0: not).
  void setAttack(double a) { attack_ = a; }
  // Every knob off its rest until the first turn: the oscillator is the patch's own, untouched.
  void setShape(const Shape& s) {
    want_ = s;
    if (shaped_) return;
    shaped_ = true;
    now_ = Shape();
    for (int k = 0; k < kOsc; ++k)
      if (osc_[k].tri != 0) { now_.lfos = osc_[k].triWarp; startShape(k); }
    refit(60);
    gain_ = gainTo_;
  }
  // The knobs' travels (0..1) to the two exponents, spaced by the ear's distance (research/wave_morph.md 4).
  static double riseOf(double x) {
    static const double kMap[17] = {0, 0.105, 0.243, 0.362, 0.473, 0.575, 0.659, 0.726, 0.78, 0.824, 0.859, 0.889, 0.913, 0.933, 0.955, 0.968, 1};
    double d = 2 * std::clamp(x, 0.0, 1.0) - 1;
    d = std::copysign(std::max(0.0, std::fabs(d) - 0.04) / 0.96, d);  // (a detent at the triangle)
    return 0.5 + 0.5 * std::copysign(mapped(kMap, std::fabs(d)), d);
  }
  static double dwellOf(double x) {
    static const double kMap[17] = {0, 0.214, 0.324, 0.421, 0.483, 0.514, 0.561, 0.645, 0.722, 0.785, 0.851, 0.901, 0.934, 0.957, 0.973, 0.985, 1};
    return 1 - mapped(kMap, std::clamp(x, 0.0, 1.0));
  }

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
    seed_ = seed;
    twinOf_ = -1;
    for (Osc& o : osc_) {
      o.cents *= knob("PJ_FUSION_DETUNE", 1.0) * detuneAll();  // (and every unison's scale: src/detune.h)
      o.pwm += knob("PJ_OSC_PWM", 0.0);
      o.shape += knob("PJ_OSC_SHAPE", 0.0);
      o.shapeMod += knob("PJ_OSC_SHAPEMOD", 0.0);
      o.warp += knob("PJ_OSC_WARP", 0.0);
      o.triWarp = std::clamp(o.triWarp + knob("PJ_OSC_TRIWARP", 0.0), 0.0, 0.5);
      o.triLfos = knob("PJ_OSC_TRILFOS", o.triLfos);
    }
    for (int n = 0; n < kSteps; ++n) {
      cos_[n] = std::cos(2 * M_PI * (n + 0.5) / kSteps);
      sin_[n] = std::sin(2 * M_PI * (n + 0.5) / kSteps);
    }
    grid_ = knob("PJ_FUSION_GRID", 0) > 0;
    for (int k = 0; k < kOsc; ++k) {
      Run& r = run_[k];
      r = Run();
      r.on = osc_[k].saw != 0 || osc_[k].tri != 0 || osc_[k].pulse != 0;
      r.wander = osc_[k].shared ? 0.0 : analog_;
      r.rng.reseed(streamSeed(Stream::kClockOsc, uint32_t(seed), uint32_t(k)));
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
      const Osc& o = osc_[k];
      r.live = (o.pulse != 0 && o.pwm != 0) || (o.tri != 0 && (o.shape != 0 || o.shapeMod != 0 || o.triWarp != 0)) || (o.pulse != 0 && o.warp != 0);
      if (r.live) {
        // The LFOs: anywhere at power-on; the sweeps' rates within 15 %, the steps' each x 0.5 .. 2.
        r.pwmPh = r.rng.unit();
        r.pwmHz = 0.7 * (1 + 0.15 * r.rng.sym());
        r.shapePh = r.rng.unit();
        r.shapeHz = 0.45 * (1 + 0.15 * r.rng.sym());
        static const double kLfoHz = knob("PJ_OSC_LFO", 0.45);  // (each x its own speed: lfoSpeed)
        auto lfo = [&](uint32_t& ph, uint32_t& inc) {
          ph = uint32_t(r.rng.next() >> 32);
          inc = uint32_t(kLfoHz * lfoSpeed(r.rng) * kBlock / fs_ * 4294967296.0);
        };
        if (o.warp != 0)
          for (int n = 0; n < kSteps; ++n) lfo(r.stepPh[n], r.stepInc[n]);
        if (o.triWarp != 0)
          for (int n = 0; n < kTri; ++n) lfo(r.triPh[n], r.triInc[n]);
        plan(k, r);
      } else {
        wave(k);
      }
      if (shaped_ && osc_[k].tri != 0) startShape(k);
      else if (osc_[k].triWarp != 0) startTwin(k);
    }
    reset();
  }
  void reset() {
    std::fill(line_, line_ + kTaps, 0.0);
    std::fill(part_, part_ + kTaps, 0.0);
    for (Peak& p : tract_) p.s1 = p.s2 = 0;
    at_ = 0;
    for (Run& r : run_) { r.prev = r.table[r.count]; r.prevS = r.form[r.count]; r.corr = 0; }
    if (twinOf_ >= 0) { twin_ = twinAt(twinOf_); twin_.prev = run_[twinOf_].prev; twin_.prevS = run_[twinOf_].prevS; }
    std::fill(lineR_, lineR_ + kTaps, 0.0);
    std::fill(partR_, partR_ + kTaps, 0.0);
    for (Peak& p : tractR_) p.s1 = p.s2 = 0;
  }
  // An attack: the oscillators that start with the key begin a period (a step's worth of edge, band-limited as the others).
  void strike() {
    static const bool kAtKey = knob("PJ_OSC_ATKEY", 1.0) > 0;  // (0: every one free)
    for (int k = 0; k < kOsc; ++k)
      if (kAtKey && osc_[k].atKey >= 0 && run_[k].on) {
        startPeriod(k, run_[k]);
        if (twinOf_ == k) startPeriod(k, twin_);
      }
  }
  // Once a control block (dt s): the note (fractional MIDI), the key's speed (0..1: harder, a narrower pulse).
  void control(double note, double vel, double dt, double detune = 1) {
    if (shaped_) follow(note, dt);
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
      if (r.live) {
        r.pwmPh += r.pwmHz * dt;
        r.pwmPh -= std::floor(r.pwmPh);
        r.shapePh += r.shapeHz * dt;
        r.shapePh -= std::floor(r.shapePh);
        if (osc_[k].warp != 0)
          for (int n = 0; n < kSteps; ++n) r.stepPh[n] += r.stepInc[n];
        if (osc_[k].triWarp != 0 || (shaped_ && osc_[k].tri != 0))
          for (int n = 0; n < kTri; ++n) r.triPh[n] += r.triInc[n];
      }
      r.inc = std::min(f, 0.2 * fs_) * kSteps / (fs_ * kOver);  // clock ticks per fine sample
      if (twinOf_ == k) {
        twin_.inc = r.inc;
        for (int n = 0; n < kTri; ++n) twin_.triPh[n] += twin_.triInc[n];
      }
    }
    const double width = osc_[0].wSoft - (osc_[0].wSoft - osc_[0].wHard) * std::clamp(vel, 0.0, 1.0);  // (the fusion: a square when soft, 20 % at the hardest)
    if (std::fabs(width - width_) > 0.5 / kSteps) {
      width_ = width;
      for (int k = 0; k < kOsc; ++k)
        if (!run_[k].live) wave(k);
    }
  }
  // One sample: the three summed (the left's, where there is a twin).
  double sample() {
    for (int i = 0; i < kOver; ++i) {
      double s = 0, sh = 0, other = 0, otherS = 0;
      for (int k = 0; k < kOsc; ++k) {
        if (!run_[k].on) continue;
        double v = 0, vS = 0;
        tick(k, run_[k], v, vS);
        s += v;
        sh += vS;
        if (k == twinOf_) {  // (planned after the first's: its noise is the first's)
          double w = 0, wS = 0;
          tick(k, twin_, w, wS);
          other = w - v;
          otherS = wS - vS;
        }
      }
      line_[at_] = s;
      part_[at_] = sh;
      if (twinOf_ >= 0) {
        lineR_[at_] = s + other;
        partR_[at_] = sh + otherS;
      }
      at_ = (at_ + 1) & (kTaps - 1);
    }
    const double y = heard(line_, part_, tract_);
    right_ = twinOf_ >= 0 ? heard(lineR_, partR_, tractR_) : y;
    return y;
  }
  bool twins() const { return twinOf_ >= 0; }
  double right() const { return right_; }
  double frequency(int k) const { return run_[k].inc * fs_ * kOver / kSteps; }

 private:
  struct Run {
    Run() { std::fill(len, len + kSegs, 1.0); }
    // The period: its segments' levels and lengths (ticks): 32; moved, the saw's steps, the triangle's and the
    // pulse's edge cut it.
    // (form: the shape's share of `table`, for the tract; 0 without the knobs.)
    double saw[kSteps] = {}, table[kSegs] = {}, form[kSegs] = {}, len[kSegs];
    double fund[2] = {0, 0};  // (this period's fundamental, where there is a twin)
    double hold[kSteps] = {};  // (the noise's levels, a memory per tick)
    int n = kSteps;
    bool live = false;
    double pwmPh = 0, pwmHz = 0.7, shapePh = 0, shapeHz = 0.45;
    // The steps' LFOs: a 32-bit phase each, advanced by one addition a control block; it wraps by itself.
    uint32_t triPh[kTri] = {}, triInc[kTri] = {}, stepPh[kSteps] = {}, stepInc[kSteps] = {};
    double fold = 0, tune = 0, master = 1, warm = 0, flick = 0, phase = 0, inc = 0, prev = 0, prevS = 0, corr = 0;
    int count = 0;
    bool on = true;
    double wander = 1;  // (the clock's imperfections; 0 on the instrument's)
    Rng rng{streamSeed(Stream::kClockOscRun)};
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
  // One fine sample of an oscillator: its sum, and its shape's share.
  void tick(int k, Run& r, double& out, double& outS) {
    double back = 0, ahead = 0, backS = 0, aheadS = 0;
    r.phase += r.inc;
    while (r.phase >= r.len[r.count]) {
      // A tick `d` of this fine sample before its end. (The counter's wrap: a period, with its jitter.)
      r.phase -= r.len[r.count];
      const double d = std::min(r.phase / r.inc, 1.0), from = r.table[r.count], fromS = r.form[r.count];
      if (++r.count == r.n) {
        r.count = 0;
        if (r.live) plan(k, r);
        r.phase += 1.5e-3 * kSteps * 0.1 * r.wander * r.rng.sym();
        r.phase = std::max(r.phase, 0.0);
      }
      const double h = r.table[r.count] - from;
      back += h * d * d / 2;
      ahead -= h * (1 - d) * (1 - d) / 2;
      const double hS = r.form[r.count] - fromS;
      backS += hS * d * d / 2;
      aheadS -= hS * (1 - d) * (1 - d) / 2;
    }
    out = r.prev + back;
    r.prev = r.table[r.count] + ahead;
    outS = r.prevS + backS;
    r.prevS = r.form[r.count] + aheadS;
  }
  // The right's oscillator: the first's, as it is now, with LFOs of its own from the next period on.
  Run twinAt(int k) {
    Run t = run_[k];
    t.rng.reseed(streamSeed(Stream::kClockOscTwin, uint32_t(seed_), uint32_t(k)));
    startLfos(t);
    return t;
  }
  // An LFO's own speed, x the base: uniform over 0.25 .. 4 (PJ_OSC_LFOLOG=1: uniform over the octaves).
  static double lfoSpeed(Rng& g) {
    static const bool kLog = knob("PJ_OSC_LFOLOG", 0.0) > 0;
    const double u = g.unit();
    return kLog ? 0.25 * std::exp2(4 * u) : 0.25 + 3.75 * u;
  }
  void startLfos(Run& r) {
    static const double kLfoHz = knob("PJ_OSC_LFO", 0.45);
    for (int n = 0; n < kTri; ++n) {
      r.triPh[n] = uint32_t(r.rng.next() >> 32);
      r.triInc[n] = uint32_t(kLfoHz * lfoSpeed(r.rng) * kBlock / fs_ * 4294967296.0);
    }
  }
  void startTwin(int k) {
    static const bool kTwin = knob("PJ_OSC_TWIN", 1.0) > 0;
    if (!kTwin || !osc_[k].twin || !osc_[k].shared || grid_ || twinOf_ >= 0) return;
    twinOf_ = k;
    twin_ = twinAt(k);
    std::copy(line_, line_ + kTaps, lineR_);
    std::copy(part_, part_ + kTaps, partR_);
  }
  // A phase as a triangle wave, -1 .. 1: read as a signed number, its size is the triangle.
  static double triangle(uint32_t ph) { return std::fabs(double(int32_t(ph))) * (1 / 1073741824.0) - 1; }
  // The fundamental of steps that end at `end` (ticks): the jumps' sum, a factor common to all left out.
  static void fundamental(const double* end, double* out) {
    out[0] = out[1] = 0;
    for (int n = 0; n < kTri; ++n) {
      const double jump = rung((n + 1) % kTri) - rung(n), p = 2 * M_PI * end[n] / kSteps;
      out[0] += jump * std::cos(p);
      out[1] -= jump * std::sin(p);
    }
  }
  // The counter to its start: the jump halved over the next fine sample (the edge's middle).
  void startPeriod(int k, Run& r) {
    const double from = r.table[r.count], fromS = r.form[r.count];
    r.count = 0;
    r.phase = 0;
    if (r.live) plan(k, r);
    for (r.phase = osc_[k].atKey * kSteps; r.phase >= r.len[r.count] && r.count < r.n - 1; ++r.count) r.phase -= r.len[r.count];
    r.prev = 0.5 * (from + r.table[r.count]);
    r.prevS = 0.5 * (fromS + r.form[r.count]);
  }
  // A moved oscillator's next period.
  void plan(int k, Run& r) {
    if ((shaped_ && osc_[k].tri != 0) || &r == &twin_ || (attack_ > 0 && osc_[k].tri != 0 && osc_[k].triWarp != 0)) { planShape(k, r); return; }
    const Osc& o = osc_[k];
    double t[kSteps] = {};
    if (o.tri != 0 && o.triWarp == 0) {
      const double s = std::clamp(o.shape + o.shapeMod * std::sin(2 * M_PI * r.shapePh), -1.0, 1.0);
      const double peak = 0.5 + 0.48 * std::max(-s, 0.0), steep = 1 / (1 - 0.96 * std::max(s, 0.0));
      double a = 0, b = 0;
      for (int n = 0; n < kSteps; ++n) {
        const double u = std::clamp(0.5 + 0.5 * (r.saw[n] - r.fold), 0.0, 1.0);
        t[n] = std::clamp(steep * (u < peak ? 2 * u / peak - 1 : 1 - 2 * (u - peak) / (1 - peak)), -1.0, 1.0);
        a += t[n] * cos_[n];
        b += t[n] * sin_[n];
      }
      const double g = o.tri * 8 / (M_PI * M_PI) * (kSteps / 2) / std::max(std::hypot(a, b), 1.0);  // (the triangle's fundamental)
      for (double& v : t) v *= g;
    }
    // (The reach: no further than leaves 4 % at either end, so the sweep is never cut flat.)
    const double room = std::max(0.0, std::min(width_, 1 - width_) - 0.04);
    double wander = 0;
    if (o.warp != 0)
      for (int n = 0; n < kSteps; ++n) wander += triangle(r.stepPh[n]);  // (its rms 3.3)
    const double reach = std::min({std::fabs(o.pwm) + std::fabs(o.warp), 0.2, room});
    const double share = std::fabs(o.pwm) + std::fabs(o.warp);
    const double move = share > 0 ? (std::fabs(o.pwm) * std::sin(2 * M_PI * r.pwmPh) + std::fabs(o.warp) * std::tanh(wander / 3.3)) / share : 0;
    // (Both edges, about the middle of the part that is up: the fundamental's phase stands still, so a moving edge is no pitch.
    // Past the period's end the part that is up wraps to its beginning.)
    const double wide = 0.5 * reach * move, edge = (1 - width_ - wide) * kSteps, wrap = std::max(0.0, wide) * kSteps, cut = (1 + std::min(0.0, wide)) * kSteps;
    // The triangle's own steps: where each ends (ticks).
    double end[kTri];
    const bool walks = o.tri != 0 && o.triWarp != 0;
    auto level = [](int n) { return n < kSteps ? n : kTri - n; };  // (0 .. 31 .. 1)
    if (walks) {
      double sum = 0;
      for (int n = 0; n < kTri; ++n) end[n] = sum += 1 + o.triWarp * triangle(r.triPh[o.triLfos > 32 ? n : level(n)]);
      for (double& v : end) v *= kSteps / sum;
      if (k == twinOf_) fundamental(end, r.fund);
    }
    // The period cut at every boundary, in order.
    int m = 0, sn = 0, tn = 0;
    double mean = 0, at = 0;
    while (at < kSteps - 1e-9 && m < kSegs) {
      double to = std::min(double(sn + 1), double(kSteps));
      if (walks) to = std::min(to, end[tn]);
      const bool up = at < wrap - 1e-9 || (at >= edge - 1e-9 && at < cut - 1e-9);
      if (o.pulse != 0) {
        if (at < wrap - 1e-9) to = std::min(to, wrap);
        else if (at < edge - 1e-9) to = std::min(to, edge);
        else if (at < cut - 1e-9) to = std::min(to, cut);
      }
      if (to > at + 1e-9) {
        r.table[m] = o.saw * r.saw[sn] + (walks ? o.tri * r.saw[level(tn)] : t[sn]) + (up ? o.pulse : -o.pulse);
        r.len[m] = to - at;
        mean += r.table[m] * r.len[m] / kSteps;
        ++m;
        at = to;
      }
      if (sn < kSteps - 1 && at >= sn + 1 - 1e-9) ++sn;
      if (walks && tn < kTri - 1 && at >= end[tn] - 1e-9) ++tn;
    }
    r.n = m;
    for (int i = 0; i < m; ++i) r.table[i] -= mean;
  }
  // A parametric peak (Simper's state-variable form: its gain may move while it sounds).
  struct Peak {
    double s1 = 0, s2 = 0, a1 = 1, a2 = 0, a3 = 0, m = 0;
    void set(double hz, double bw, double db, double fs) {
      const double A = std::pow(10, db / 40), g = std::tan(M_PI * std::min(hz, 0.45 * fs) / fs), k = bw / hz / A;
      a1 = 1 / (1 + g * (g + k));
      a2 = g * a1;
      a3 = g * a2;
      m = k * (A * A - 1);
    }
    double run(double x) {
      const double v3 = x - s2, v1 = a1 * s1 + a2 * v3, v2 = s2 + a2 * s1 + a3 * v3;
      s1 = 2 * v1 - s1;
      s2 = 2 * v2 - s2;
      return x + m * v1;
    }
  };
  static constexpr int kPeaks = 4;
  // An adult's "ah", "eh" and "oh": Hz, width, the peak's height (dB) at the knob's end.
  static constexpr int kVowels = 3;
  static constexpr double kVowel[kVowels][kPeaks][3] = {
      {{730, 90, 20}, {1090, 110, 17}, {2440, 160, 14}, {3400, 250, 10}},
      {{530, 80, 20}, {1840, 120, 15}, {2480, 160, 14}, {3500, 250, 10}},
      {{500, 80, 20}, {850, 100, 17}, {2500, 160, 9}, {3400, 250, 6}}};
  // One tract, never several mixed: the vowels' amounts give how far it is from none (the union: 1 - the product of what
  // each leaves) and, by their shares, where it stands between them: its formants and widths on a log scale, its heights in dB.
  void tractNow() {
    const double w[kVowels] = {now_.ah, now_.eh, now_.oh};
    double sum = 0, left = 1;
    for (double v : w) { sum += v; left *= 1 - v; }
    voice_ = 1 - left;
    for (int i = 0; i < kPeaks; ++i) {
      double hz = 0, bw = 0, db = 0;
      for (int v = 0; v < kVowels; ++v) {
        const double s = sum > 0 ? w[v] / sum : (v == 0);
        hz += s * std::log(kVowel[v][i][0]);
        bw += s * std::log(kVowel[v][i][1]);
        db += s * kVowel[v][i][2];
      }
      form_[i][0] = std::exp(hz);
      form_[i][1] = std::exp(bw);
      form_[i][2] = voice_ * db;
    }
  }

  static double mapped(const double* map, double x) {
    const double u = 16 * x;
    const int i = std::min(int(u), 15);
    return map[i] + (u - i) * (map[i + 1] - map[i]);
  }
  static int rung(int n) { return n < kSteps ? n : kTri - n; }
  // The regularised incomplete beta I_x(a, a) (its continued fraction: Lentz).
  static double beta(double a, double x) {
    if (x <= 0) return 0;
    if (x >= 1) return 1;
    if (a < 1e-6) return 0.5;
    if (x > 0.5) return 1 - beta(a, 1 - x);
    const double front = std::exp(std::lgamma(2 * a) - 2 * std::lgamma(a) + a * std::log(x * (1 - x))) / a;
    double c = 1, d = 1 / std::max(1 - 2 * a * x / (a + 1), 1e-30), h = d;
    for (int m = 1; m < 60; ++m) {
      double e = m * (a - m) * x / ((a + 2 * m - 1) * (a + 2 * m));
      d = 1 / (1 + e * d);
      c = 1 + e / c;
      h *= d * c;
      e = -(a + m) * (2 * a + m) * x / ((a + 2 * m) * (a + 2 * m + 1));
      d = 1 / (1 + e * d);
      c = 1 + e / c;
      const double t = d * c;
      h *= t;
      if (std::fabs(t - 1) < 1e-10) break;
    }
    return front * h;
  }
  // K-weighting (BS.1770: the high pass and the shelf), the power's factor.
  static double kWeight(double f) {
    const double r = f / 38, s = f / 1500, r2 = r * r, s4 = s * s * s * s;
    return r2 * r2 / ((1 - r2) * (1 - r2) + 4 * r2) * (1 + 2.51 * s4) / (1 + s4);
  }
  // The knobs' smoothing (30 ms), then the lengths, phase and gains that go with where they now are.
  void follow(double note, double dt) {
    const double g = 1 - std::exp(-dt / 0.03);
    auto to = [&](double& v, double t) { v += g * (t - v); if (std::fabs(v - t) < 1e-4) v = t; };
    const Shape was = now_;
    to(now_.rise, want_.rise);
    to(now_.dwell, want_.dwell);
    to(now_.lfos, want_.lfos >= 0 ? want_.lfos : lfosPatch());
    to(now_.noise, want_.noise);
    to(now_.ah, want_.ah);
    to(now_.eh, want_.eh);
    to(now_.oh, want_.oh);
    if (!(was == now_) || std::fabs(note - fitNote_) > 0.5) refit(note);
    gain_ += (1 - std::exp(-dt / 0.005)) * (gainTo_ - gain_);
    noiseGain_ += (1 - std::exp(-dt / 0.005)) * (noiseTo_ - noiseGain_);
  }
  double lfosPatch() const {
    for (const Osc& o : osc_)
      if (o.tri != 0) return o.triWarp;
    return 0;
  }
  void refit(double note) {
    fitNote_ = note;
    tractNow();
    // The lengths (shares of a period), the glottal one mixed in by the Ah.
    double cdf[kSteps + 1];
    for (int n = 0; n <= kSteps; ++n) cdf[n] = beta(now_.dwell, std::clamp((n - 0.5) / 31, 0.0, 1.0));
    std::fill(share_, share_ + kTri, 0.0);
    for (int n = 0; n < kSteps; ++n) {
      const double d = cdf[n + 1] - cdf[n];
      share_[n] += now_.rise * d;
      share_[(kTri - n) % kTri] += (1 - now_.rise) * d;
    }
    double src[kTri] = {};  // (a rise over 0.6, its fall at once, closed for 0.4)
    for (int n = 0; n < kSteps; ++n) src[n] = 0.6 / kSteps;
    src[0] += 0.4;
    for (int n = 0; n < kTri; ++n) share_[n] += voice_ * (src[n] - share_[n]);
    // Its spectrum: the phase to hold, and the loudness against a triangle's on the same key.
    const double f0 = 440 * std::exp2((note - 69) / 12);
    static const double kTriShare = 1.0 / kTri;
    double flat[kTri];
    std::fill(flat, flat + kTri, kTriShare);
    double c1r = 0, c1i = 0, t1r = 0, t1i = 0;
    for (int i = 0; i < kPeaks; ++i) {
      tract_[i].set(form_[i][0], form_[i][1], form_[i][2], fs_);
      tractR_[i].set(form_[i][0], form_[i][1], form_[i][2], fs_);
    }
    const double is = power(share_, f0, &c1r, &c1i, true), ref = power(flat, f0, &t1r, &t1i, false);
    delta_ = (std::atan2(c1i, c1r) - std::atan2(t1i, t1r)) / (2 * M_PI);
    delta_ -= std::round(delta_);
    gainTo_ = std::sqrt(ref / std::max(is, 1e-12));
    // The noise's: 32 levels a period held, their power spread over the sinc's lobe; as loud as the triangle.
    double np = 0;
    for (int j = 1; j <= 128; ++j) {
      const double f = (j - 0.5) * f0 * 0.5, u = M_PI * f / (kSteps * f0);
      const double s = std::sin(u) / u;
      np += s * s * kWeight(f) * tractPower(f) * (2.0 * 0.5 / kSteps);
    }
    noiseTo_ = std::sqrt(ref / std::max(np, 1e-12));
  }
  // The tract's power response: each peak's analog prototype, as the sections are.
  double tractPower(double f) const {
    double p = 1;
    for (int i = 0; i < kPeaks; ++i) {
      const double A = std::pow(10, form_[i][2] / 40), u = f / form_[i][0], b = form_[i][1] / form_[i][0];
      const double num = (1 - u * u) * (1 - u * u) + u * u * b * b * A * A, den = (1 - u * u) * (1 - u * u) + u * u * b * b / (A * A);
      p *= num / den;
    }
    return p;
  }
  // K-weighted power of a wave of these step shares (rms^2; the mean out), and its fundamental.
  double power(const double* L, double f0, double* re, double* im, bool voiced) const {
    double zr[kTri], zi[kTri], wr[kTri], wi[kTri], jump[kTri], at = 0;
    for (int n = 0; n < kTri; ++n) {
      at += L[n];
      zr[n] = std::cos(2 * M_PI * at);
      zi[n] = -std::sin(2 * M_PI * at);
      wr[n] = zr[n];
      wi[n] = zi[n];
      jump[n] = (rung((n + 1) % kTri) - rung(n)) / 15.5;
    }
    double sum = 0;
    for (int k = 1; k <= 48 && k * f0 < 0.45 * fs_; ++k) {
      double a = 0, b = 0;
      for (int n = 0; n < kTri; ++n) {
        a += jump[n] * wr[n];
        b += jump[n] * wi[n];
        const double t = wr[n] * zr[n] - wi[n] * zi[n];
        wi[n] = wr[n] * zi[n] + wi[n] * zr[n];
        wr[n] = t;
      }
      // (c_k = the jumps' sum / (i pi k), a peak amplitude.)
      a /= M_PI * k;
      b /= M_PI * k;
      if (k == 1) { *re = b; *im = -a; }
      sum += 0.5 * (a * a + b * b) * kWeight(k * f0) * (voiced ? tractPower(k * f0) : 1);
    }
    return sum;
  }
  // An oscillator taken over by the knobs: its LFOs start (the patch's own go on).
  void startShape(int k) {
    Run& r = run_[k];
    for (double& v : r.hold) v = r.rng.sym();
    if (osc_[k].triWarp == 0) startLfos(r);
    r.live = true;  // (its next period by planShape)
    if (twinOf_ < 0) startTwin(k);
  }
  // The next period by the knobs.
  void planShape(int k, Run& r) {
    const Osc& o = osc_[k];
    double len[kTri], sum = 0;
    for (int n = 0; n < kTri; ++n) sum += len[n] = (shaped_ ? share_[n] : 1.0) * (1 + (shaped_ ? now_.lfos : o.triWarp) * triangle(r.triPh[o.triLfos > 32 ? n : rung(n)]));
    for (double& v : len) v *= kSteps / sum;
    // (The bass is one: the fundamental of these lengths, before the attack's reach; the twin's is the first's, its phase
    // and size, this period.)
    double turn = shaped_ ? delta_ : 0, same = 1;
    const double depth = shaped_ ? now_.lfos : o.triWarp, a = attack_ * depth / 0.5;
    if (k == twinOf_ || a > 0) {
      auto base = [&](double* out) {
        double end[kTri], at = 0;
        for (int n = 0; n < kTri; ++n) end[n] = at += len[n];
        fundamental(end, out);
      };
      double now[2];
      base(now);
      const bool second = &r == &twin_;
      static const bool hold = knob("PJ_OSC_HOLD", 1.0) > 0;  // (0: only the length and the mean normalised, not the fundamental)
      const double* want = second ? run_[k].fund : r.fund;
      if (!second) { r.fund[0] = now[0]; r.fund[1] = now[1]; }
      if (a > 0) {
        sum = 0;
        for (int n = 0; n < kTri; ++n) sum += len[n] *= std::exp(a * triangle(r.triPh[o.triLfos > 32 ? n : rung(n)]));
        for (double& v : len) v *= kSteps / sum;
        base(now);
      }
      const double m = std::hypot(want[0], want[1]), b = std::hypot(now[0], now[1]);
      if (m > 1e-9 && b > 1e-9 && (second || (a > 0 && hold))) {
        same = std::clamp(m / b, 0.5, 2.0);
        turn += (std::atan2(now[1], now[0]) - std::atan2(want[1], want[0])) / (2 * M_PI);
        turn -= std::round(turn);
      }
    }
    const double t = now_.noise * M_PI / 2, c = std::cos(t), s = std::sin(t);
    const double* hold = run_[k].hold;
    if (now_.noise > 0 && &r != &twin_) {  // (what each level remembers of the last period; the same power whatever it is)
      const double fresh = std::sqrt(1 - c * c);
      for (double& v : r.hold) v = c * v + fresh * 1.7320508 * r.rng.sym();
    }
    // Where in the steps the period starts: the fundamental's phase held.
    double before = (turn > 0 ? 1 - turn : -turn) * kSteps;  // (along the wave, from its first step)
    int tn = 0;
    while (before >= len[tn] && tn < kTri - 1) before -= len[tn++];
    double tEnd = len[tn] - before;
    const double edge = (1 - width_) * kSteps;
    int m = 0, sn = 0, guard = 0;
    double mean = 0, meanS = 0, at = 0;
    while (at < kSteps - 1e-9 && m < kSegs) {
      while (tEnd <= at + 1e-9 && ++guard < 4 * kTri) { tn = (tn + 1) % kTri; tEnd += len[tn]; }
      double to = std::min({double(sn + 1), tEnd > at + 1e-9 ? tEnd : double(kSteps), double(kSteps)});
      const bool up = at >= edge - 1e-9;
      if (o.pulse != 0 && !up) to = std::min(to, edge);
      if (to > at + 1e-9) {
        const double v = o.tri * (c * gain_ * same * r.saw[rung(tn)] + s * noiseGain_ * hold[sn]);
        r.table[m] = o.saw * r.saw[sn] + v + (up ? o.pulse : -o.pulse);
        r.form[m] = v;
        r.len[m] = to - at;
        mean += r.table[m] * r.len[m] / kSteps;
        meanS += v * r.len[m] / kSteps;
        ++m;
        at = to;
      }
      if (sn < kSteps - 1 && at >= sn + 1 - 1e-9) ++sn;
    }
    r.n = m;
    for (int i = 0; i < m; ++i) { r.table[i] -= mean; r.form[i] -= meanS; }
  }
  // The knobs' state: asked for, where they are, the wave's shares, its turn, and the gains that hold the loudness.
  double attack_ = 0;
  bool shaped_ = false;
  Shape want_, now_;
  double share_[kTri] = {}, delta_ = 0, gain_ = 1, gainTo_ = 1, noiseGain_ = 0, noiseTo_ = 0, fitNote_ = -999;
  double form_[kPeaks][3] = {}, voice_ = 0;  // the tract now: Hz, width, dB; how far from none
  Peak tract_[kPeaks], tractR_[kPeaks];
  double part_[kTaps] = {};
  // The twin: the right's oscillator, which one it is of (-1: none), its lines.
  Run twin_;
  int twinOf_ = -1;
  unsigned seed_ = 0;
  double lineR_[kTaps] = {}, partR_[kTaps] = {}, right_ = 0;
  double heard(const double* line, const double* part, Peak* tract) const {
    double y = 0;
    for (int i = 0; i < kTaps; ++i) y += h_[i] * line[(at_ + i) & (kTaps - 1)];
    if (!shaped_) return y;
    // The tract, on the shape's share only (its gains 0: that share unchanged).
    double v = 0;
    for (int i = 0; i < kTaps; ++i) v += h_[i] * part[(at_ + i) & (kTaps - 1)];
    double w = v;
    for (int i = 0; i < kPeaks; ++i) w = tract[i].run(w);
    return y - v + w;
  }
  double cos_[kSteps] = {}, sin_[kSteps] = {};
  double fs_ = 48000, analog_ = 1, width_ = 0.5;
  bool grid_ = false;
  Osc osc_[kOsc] = {};
  Run run_[kOsc];
  double h_[kTaps], line_[kTaps] = {};
  int at_ = 0;
};

}  // namespace pajupilli
