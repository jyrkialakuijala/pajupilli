// The vibrato wheel's checks (src/vibwheel.h; VibratoWheel.md section 3 and 7.3), run by
// tools/test.py vib_wheel:
//   g++ -O2 -std=c++17 -Isrc tools/vibwheeltest.cc src/vibwheel.cc -o vibwheeltest && ./vibwheeltest
// Prints a line a check ("ok" or "FAIL"); its exit status is the number failed.
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <vector>

#include "knob.h"
#include "vibwheel.h"
#include "vmath.h"

using namespace pajupilli;

static int failed = 0;
static void check(const char* name, bool ok, const char* fmt, double a = 0, double b = 0, double c = 0, double d = 0) {
  char buf[256];
  std::snprintf(buf, sizeof buf, fmt, a, b, c, d);
  std::printf("%s  %s: %s\n", ok ? "ok  " : "FAIL", name, buf);
  failed += !ok;
}
static double wrap(double x) { return x - std::floor(x + 0.5); }

// The players' shared vibrato as it was before the wheel (src/performer.cc, to 2026-11-30), kept
// here as the law the free wheel must give number for number.
struct Former {
  double re_ = 1, im_ = 0, n1_ = 0, rateN_ = 0, d1_ = 0, depthN_ = 0, env_ = 0, last_ = 1e9;
  double delay_ = 0.3, fade_ = 0.4, curve_ = 1, start_ = 1, rateMul = 1;
  Rng rng_{31337};
  double urand() { return rng_.sym(); }
  double step(double dt, double rate, double sinceOn, double support, double wander) {
    static const double kNoise = knob("PJ_VIBNOISE", 1);
    auto smooth = [](double x) { x = std::clamp(x, 0.0, 1.0); return x * x * (3 - 2 * x); };
    if (sinceOn < last_) {
      delay_ = 0.3 * (1 + 0.3 * urand());
      fade_ = 0.4 * (1 + 0.3 * urand());
      curve_ = std::exp2(0.6 * urand());
      start_ = urand() < -0.8 ? 0.675 + 0.125 * urand() : 1.0;
    }
    last_ = sinceOn;
    static const double kRateTau = knob("PJ_VIBRATETAU", 0.15);
    constexpr double kTau = 0.6;
    const double kr = std::sqrt(6 * dt / kRateTau) * std::sqrt(2.0) * kNoise * wander;
    const double k = std::sqrt(6 * dt / kTau) * std::sqrt(2.0) * kNoise * wander;
    n1_ += kr * urand() - dt / kRateTau * n1_;
    rateN_ += (n1_ - rateN_) * dt / kRateTau;
    d1_ += k * urand() - dt / kTau * d1_;
    depthN_ += (d1_ - depthN_) * dt / kTau;
    const double t = sinceOn - delay_;
    env_ = fastPow(smooth(t / fade_), curve_);
    const double speed = rate * rateMul * (start_ + (1 - start_) * smooth(t / (1.5 * fade_))) *
                         std::max(0.3, 1 + 0.15 * rateN_) * (1 + 0.06 * (support - 0.5));
    const double a = 2 * M_PI * speed * dt, c = std::cos(a), s = std::sin(a);
    const double re = re_ * c - im_ * s;
    im_ = re_ * s + im_ * c;
    re_ = re;
    const double m = 1.5 - 0.5 * (re_ * re_ + im_ * im_);
    re_ *= m;
    im_ *= m;
    return re_ * std::max(0.0, 1 + 0.20 * depthN_);
  }
};

// The synth voice's oscillator as it was (src/lead.cc, to 2026-12-01): its noise from the voice's
// one generator.
struct FormerLfo {
  double re_ = 1, im_ = 0, wander_ = 0, n1_ = 0, d1_ = 0, depthNow_ = 0;
  double step(Rng& rng, double rate, double dt, double analog) {
    static const double kNoise = knob("PJ_VIBNOISE", 1);
    constexpr double kTau = 0.6, kRate = 0.10, kDepth = 0.20;
    const double k = std::sqrt(2 * dt / kTau) * std::sqrt(3.0) * std::sqrt(2.0) * analog * kNoise;
    n1_ += k * rng.sym() - dt / kTau * n1_;
    wander_ += (n1_ - wander_) * dt / kTau;
    d1_ += k * rng.sym() - dt / kTau * d1_;
    depthNow_ += (d1_ - depthNow_) * dt / kTau;
    const double a = 2 * M_PI * rate * std::max(0.3, 1 + kRate * wander_) * dt;
    const double c = std::cos(a), s = std::sin(a);
    const double re = re_ * c - im_ * s;
    im_ = re_ * s + im_ * c;
    re_ = re;
    const double m = 1.5 - 0.5 * (re_ * re_ + im_ * im_);
    re_ *= m;
    im_ *= m;
    return re_ * std::max(0.0, 1 + kDepth * depthNow_);
  }
};

// The lead echo's wheel as it was (src/leadecho.h, to 2026-12-01): a phase stepped every sample,
// its speed found every 64.
struct FormerEcho {
  double fs = 48000, vibPerQuarter = 2, wander = 0.05, wanderSec = 0.4;
  double phase_ = 0, rate_ = 1, perSample_ = 1e-5, drift_ = 0;
  bool turn0_ = true;
  Rng rng_{streamSeed(Stream::kLeadEchoVibrato, 1)};  // (as src/leadecho.h seeds its wheel)
  void setBeat(double beat, double quarter, double speed, bool locked) {
    perSample_ = 1 / (quarter * fs);
    const double want = beat * vibPerQuarter;
    if (turn0_) { phase_ = want; rate_ = 1; turn0_ = false; }
    double err = want - phase_;
    err -= std::floor(err + 0.5);
    const double to = speed + (locked ? std::clamp(0.6 * err, -0.3, 0.3) : 0.0);
    const double dt = 64 / fs / wanderSec;
    drift_ += -dt * drift_ + wander * std::sqrt(2 * dt) * std::sqrt(3.0) * rng_.sym();
    rate_ += std::min(1.0, 64 / (0.04 * fs)) * (to * (1 + drift_) - rate_);
  }
  double sample() {
    const double y = std::cos(2 * M_PI * phase_);
    phase_ += vibPerQuarter * perSample_ * rate_;
    return y;
  }
};

static const double dt = 64.0 / 48000;

static WheelBloom atOnce() {
  WheelBloom b;
  b.from = 0;
  b.rise = 0.01;
  return b;
}

// Forty wheels started at every angle, drawn to a target turning at fT: how many come within a
// twentieth of a turn for a second, and how far off they are over the second half of 20 s.
static void lock(const WheelBody& body, double wander, double fT, double pull, double learn, int* locked, double* rms) {
  double sumsq = 0;
  long n = 0;
  *locked = 0;
  for (int r = 0; r < 40; ++r) {
    VibWheel w;
    w.seed(1000 + r);
    w.body = body;
    w.setBloom(atOnce());
    w.sync.pull = pull;
    w.sync.learn = learn;
    w.setAngle(r / 40.0);
    double inside = 0;
    bool in = false;
    for (double t = 0; t < 20; t += dt) {
      w.step(dt, 5.4, t, 0.5, wander, fT * t);
      const double e = w.err();
      if (std::fabs(e) < 0.05) { inside += dt; in = in || inside > 1.0; } else inside = 0;
      if (t > 10) { sumsq += e * e; ++n; }
    }
    *locked += in;
  }
  *rms = std::sqrt(sumsq / n);
}

int main() {
  {  // Free, with its own bloom: the former vibrato, number for number.
    Former o;
    VibWheel w;
    o.rng_.reseed((uint64_t(7) << 32) | 31337);
    w.seed((uint64_t(7) << 32) | 31337);
    o.re_ = std::cos(2.5), o.im_ = std::sin(2.5);
    w.setAngleRad(2.5);
    o.rateMul = w.rateMul = 1.04;
    long diff = 0, n = 0;
    for (int note = 0; note < 40; ++note)
      for (double t = 0; t < 3; t += dt, ++n) {
        const double sup = 0.3 + 0.01 * note, wan = note % 3 == 0 ? 0.5 : 1.0;
        const double a = o.step(dt, 5.0, t, sup, wan), b = w.step(dt, 5.0, t, sup, wan);
        diff += a != b || o.env_ != w.env();
      }
    check("free: the former vibrato to the bit", diff == 0, "%.0f steps, %.0f differ", double(n), double(diff));
  }
  {  // The odometer and the rim point stay together; a plain tap is the step's own value.
    VibWheel w;
    w.seed(3);
    WheelCam plain;
    double worstTap = 0, worstHalf = 0;
    for (double t = 0; t < 600; t += dt) {
      const double y = w.step(dt, 5.4, t, 0.5, 1);
      worstTap = std::max(worstTap, std::fabs(w.tap(plain) - y * w.env()));
      if (w.env() > 0.99) worstHalf = std::max(worstHalf, std::fabs(w.tap(plain, 0.5) + w.tap(plain)));
    }
    const double d = wrap(w.turns() - std::atan2(w.im(), w.re()) / (2 * M_PI));
    check("odometer and rim after 10 minutes", std::fabs(d) < 1e-9, "%.0f turns, %.2g of a turn apart", w.turns(), d);
    check("a plain tap is the step's value; half a turn on, its opposite", worstTap == 0 && worstHalf < 1e-8, "worst %.2g, %.2g", worstTap, worstHalf);
  }
  {  // The plain turn against a sine of a phase, as the fingers' and the choir's vibratos were made.
    VibWheel w;
    w.setAngleRad(0.7);
    double ph = 0.7, worst = 0;
    for (double t = 0; t < 600; t += dt) {
      const double hz = 5.2 + 0.4 * std::sin(0.3 * t);
      w.turn(dt, hz);
      ph += 2 * M_PI * hz * dt;
      worst = std::max({worst, std::fabs(w.im() - std::sin(ph)), std::fabs(w.re() - std::cos(ph))});
    }
    check("the plain turn is a sine of a phase", worst < 1e-9 && w.env() == 1, "after 10 minutes within %.1g", worst);
  }
  {  // Locking to a target of its own rate.
    int n;
    double rms;
    lock(WheelBody(), 0, 5.4, 0.6, 0, &n, &rms);
    check("a machine, pull 0.6: all lock", n == 40 && rms < 0.02, "%.0f of 40, then %.3f of a turn off (rms)", n, rms);
    lock(WheelBody::keepingTime(), 1, 5.4, 1.5, 0, &n, &rms);
    check("keeping time, pull 1.5: all lock", n == 40 && rms < 0.05, "%.0f of 40, %.3f", n, rms);
    lock(WheelBody::keepingTime(), 1, 5.4, 3.0, 0, &n, &rms);
    check("keeping time, pull 3: within a fortieth of a turn", n == 40 && rms < 0.025, "%.0f of 40, %.3f", n, rms);
    lock(WheelBody(), 1, 5.4, 0.6, 0, &n, &rms);
    check("a free person is not held by a light pull", n <= 15, "%.0f of 40, %.3f", n, rms);
    // ... and of a rate 12 % off: only with learning.
    lock(WheelBody::keepingTime(), 1, 5.4 * 1.12, 0.6, 0, &n, &rms);
    check("12 % off without learning: slips", n <= 5, "%.0f of 40", n);
    lock(WheelBody::keepingTime(), 1, 5.4 * 1.12, 0.6, 0.5, &n, &rms);
    check("12 % off with learning: all lock", n == 40 && rms < 0.1, "%.0f of 40, %.3f", n, rms);
  }
  {  // A ritardando, 100 to 70 a minute over 4 s, the wheel on the triplets.
    VibWheel w;
    w.seed(5);
    w.body = WheelBody::keepingTime();
    w.setBloom(atOnce());
    w.sync.pull = 1.5, w.sync.learn = 0.5, w.sync.learnMax = 0.4;
    SongClock c;
    double worst = 0;
    for (double t = 0; t < 12; t += dt) {
      const double bpm = t < 4 ? 100 : t < 8 ? 100 - 30 * (t - 4) / 4 : 70;
      c.beat += bpm / 60 * dt;
      w.step(dt, 5.0, t, 0.5, 1, beatTarget(c, 3));
      if (t > 3) worst = std::max(worst, std::fabs(w.err()));
    }
    check("follows a ritardando", worst < 0.12 && std::fabs(w.speed() - 3.5) < 0.25, "never more than %.3f of a turn off; %.2f Hz at the end (the triplets 3.50)", worst, w.speed());
  }
  {  // Four wheels drawn to their middle.
    double r[2];
    int i = 0;
    for (double pull : {0.0, 0.3}) {
      VibWheel w[4];
      const double f[4] = {5.1, 5.3, 5.5, 5.7};
      for (int k = 0; k < 4; ++k) {
        w[k].seed(50 + k);
        w[k].body = WheelBody::keepingTime();
        w[k].setBloom(atOnce());
        w[k].setAngle(0.25 * k);
        w[k].sync.pull = pull, w[k].sync.learn = pull > 0 ? 0.5 : 0;
      }
      double sum = 0;
      long n = 0;
      for (double t = 0; t < 12; t += dt) {
        double cr = 0, ci = 0;
        for (auto& x : w) cr += x.re(), ci += x.im();
        const double mid = std::atan2(ci, cr) / (2 * M_PI);
        for (int k = 0; k < 4; ++k) w[k].step(dt, f[k], t, 0.5, 1, mid);
        if (t > 6) sum += std::hypot(cr, ci) / 4, ++n;
      }
      r[i++] = sum / n;
    }
    check("four voices to their middle", r[0] < 0.7 && r[1] > 0.88, "as one: %.2f free, %.2f at a pull of 0.3", r[0], r[1]);
  }
  {  // The wander does not depend on the step's length.
    double sd[4];
    int i = 0;
    for (double d : {16.0 / 48000, 64.0 / 48000, 256.0 / 48000, 1024.0 / 48000}) {
      VibWheel w;
      w.seed(9);
      double s = 0, s2 = 0;
      long n = 0;
      for (double t = 0; t < 2000; t += d, ++n) { w.step(d, 5.0, t, 0.5, 1); s += w.speed(); s2 += w.speed() * w.speed(); }
      const double m = s / n;
      sd[i++] = 100 * std::sqrt(s2 / n - m * m) / m;
    }
    check("the speed's wander at steps of 16 to 1024 samples", *std::min_element(sd, sd + 4) > 14 && *std::max_element(sd, sd + 4) < 16.5, "%.1f %.1f %.1f %.1f %%", sd[0], sd[1], sd[2], sd[3]);
  }
  {  // Cams: no mean, the turn's length untouched, the shapes as designed.
    auto measure = [](WheelCam c, double* mean, double* rising, double* above, double* lo, double* hi) {
      c.prepare();
      const int n = 100000;
      double sum = 0, up = 0, ab = 0, prev = c.at(-1.0 / n);
      *lo = 1e9, *hi = -1e9;
      for (int i = 0; i < n; ++i) {
        const double y = c.at(double(i) / n);
        sum += y, up += y > prev, ab += y > c.centre, prev = y;
        *lo = std::min(*lo, y), *hi = std::max(*hi, y);
      }
      *mean = sum / n, *rising = 100 * up / n, *above = 100 * ab / n;
    };
    double mean, rising, above, lo, hi, worstMean = 0, worstPeriod = 0;
    WheelCam c;
    for (double x = 0; x < 1; x += 0.01) worstPeriod = std::max(worstPeriod, std::fabs(c.at(x) - std::cos(2 * M_PI * x)));
    check("a plain cam is the cosine", worstPeriod < 1e-12, "%.2g", worstPeriod);
    c.skew = 0.3;
    measure(c, &mean, &rising, &above, &lo, &hi);
    worstMean = std::max(worstMean, std::fabs(mean));
    check("skew 0.3", std::fabs(rising - 41) < 1.5 && std::fabs(hi - 1) < 1e-3 && std::fabs(lo + 1) < 1e-3, "rising %.0f %% of the turn, from %.3f to %.3f", rising, lo, hi);
    c.skew = 0.6;
    measure(c, &mean, &rising, &above, &lo, &hi);
    worstMean = std::max(worstMean, std::fabs(mean));
    check("skew 0.6", std::fabs(rising - 33) < 1.5, "rising %.0f %% of the turn", rising);
    c.skew = 0, c.dwell = 0.3;
    measure(c, &mean, &rising, &above, &lo, &hi);
    worstMean = std::max(worstMean, std::fabs(mean));
    check("dwell 0.3", std::fabs(above - 55) < 1.5 && std::fabs(lo + 1.148) < 0.01 && std::fabs(hi - 0.855) < 0.01, "above its mean %.0f %% of the turn, from %.3f to %.3f", above, lo, hi);
    c.centre = 1;
    measure(c, &mean, &rising, &above, &lo, &hi);
    check("no mean but the centre", worstMean < 1e-4 && std::fabs(mean - 1) < 1e-4, "worst %.1g; with a centre of 1: %.5f", worstMean, mean);
    c.prepare();
    worstPeriod = 0;
    for (double x = 0; x < 1; x += 0.01) worstPeriod = std::max(worstPeriod, std::fabs(c.at(x) - c.at(x + 7)));
    check("a turn is a cycle whatever the shape", worstPeriod < 1e-9, "%.2g", worstPeriod);
  }
  {  // Cycles since the bloom, and the two ways of quickening.
    VibWheel w;
    w.seed(11);
    WheelBloom b;
    b.from = 0.8, b.rise = 0.4;
    w.setBloom(b);
    double t3 = -1;
    for (double t = 0; t < 4; t += dt) { w.step(dt, 5.5, t, 0.5, 1); if (t3 < 0 && w.cyclesIn() >= 3) t3 = t; }
    check("three cycles in", std::fabs(t3 - (0.8 + 0.2 + 3 / 5.5)) < 0.12, "at %.2f s (the plan's sum %.2f)", t3, 0.8 + 0.2 + 3 / 5.5);
    double len[2][5], worst = 0;
    for (int ratio = 0; ratio < 2; ++ratio) {
      VibWheel q;
      WheelBloom bq;
      bq.from = 0, bq.rise = 0.2, bq.startRate = 0.7, bq.quickenS = 0.6, bq.byRatio = ratio;
      q.setBloom(bq);
      double last = 0;
      int cyc = 0;
      for (double t = 0; t < 2 && cyc < 5; t += dt) { q.step(dt, 5.4, t, 0.5, 0); if (q.turns() >= cyc + 1) { len[ratio][cyc++] = 1e3 * (t - last); last = t; } }
    }
    for (int i = 0; i < 5; ++i) worst = std::max(worst, std::fabs(len[0][i] - len[1][i]));
    check("quickening by ratio against the smoothstep", worst < 4 && len[1][0] > 240 && len[1][4] < 187, "first cycle %.0f ms, fifth %.0f; the two laws within %.1f ms a cycle", len[1][0], len[1][4], worst);
  }
  {  // Two voices drawn to each other (VibratoWheel.md 7.3): finding each other, steadier as they do.
    const int runs = 200;
    int by2 = 0;
    double lockedT = 0, totT = 0, sa = 0, sb = 0, sw = 0;
    long n = 0;
    Rng ang(78);
    for (int k = 0; k < runs; ++k) {
      VibWheel a, b;
      a.seed(5000 + 2 * k), b.seed(5001 + 2 * k);
      a.setBloom(atOnce()), b.setBloom(atOnce());
      a.setAngle(ang.unit()), b.setAngle(ang.unit());
      for (VibWheel* w : {&a, &b}) w->sync.pull = 0.6, w->sync.learn = 0.5;
      double near = 0, first = -1, since = -1;
      for (double t = 0; t < 8; t += dt) {
        const double ta = a.turns(), tb = b.turns(), e = wrap(tb - ta);
        near += dt / 0.5 * (std::max(0.0, std::cos(2 * M_PI * e)) - near);
        const double wander = 1 - 2.0 / 3 * near * near;
        const double ya = a.step(dt, 5.4, t, 0.5, wander, tb), yb = b.step(dt, 5.7, t, 0.5, wander, ta);
        if (std::fabs(e) < 0.10) { if (since < 0) since = t; } else since = -1;
        const bool in = since >= 0 && t - since > 0.55;
        if (in && first < 0) first = since;
        if (t > 2) { lockedT += in ? dt : 0; totT += dt; sa += a.speed(); sb += b.speed(); sw += (ya - yb) * (ya - yb); ++n; }
      }
      by2 += first >= 0 && first < 2;
    }
    const double swing = std::sqrt(sw / n) / std::sqrt(0.5);
    check("two voices find each other", by2 >= 0.8 * runs && lockedT / totT > 0.7 && swing < 0.5, "%.0f %% in step within 2 s; then %.0f %% of the time; the interval's swing %.2f of a voice's (free: 1.4)", 100.0 * by2 / runs, 100 * lockedT / totT, swing);
    check("... and meet near the middle of their rates", std::fabs(sa / n - 5.55) < 0.06 && std::fabs(sa - sb) / n < 0.01, "%.2f and %.2f Hz (their own 5.4 and 5.7)", sa / n, sb / n);
  }
  {  // The pair's shared speed does not walk; letting go is not a jump.
    double m = 0, m2 = 0, worstJump = 0, left = 0;
    const int runs = 100;
    for (int k = 0; k < runs; ++k) {
      VibWheel a, b;
      a.seed(3000 + 2 * k), b.seed(3001 + 2 * k);
      a.setBloom(atOnce()), b.setBloom(atOnce());
      for (VibWheel* w : {&a, &b}) w->sync.pull = 0.6, w->sync.learn = 0.5;
      for (double t = 0; t < 30; t += dt) { const double ta = a.turns(), tb = b.turns(); a.step(dt, 5.4, t, 0.5, 0.6, tb); b.step(dt, 5.7, t, 0.5, 0.6, ta); }
      const double c = 0.5 * (a.lean() + b.lean());
      m += c, m2 += c * c;
      const double before = b.speed();
      a.sync.pull = a.sync.learn = b.sync.pull = b.sync.learn = 0;
      b.step(dt, 5.7, 30, 0.5, 0.6);  // (no target any more)
      worstJump = std::max(worstJump, std::fabs(b.speed() / before - 1));
      const double lean = b.lean();  // (what drew it last is in it now)
      for (double t = 30 + dt; t < 32; t += dt) b.step(dt, 5.7, t, 0.5, 0.6);
      if (std::fabs(lean) > 0.02) left = std::max(left, b.lean() / lean);
    }
    m /= runs;
    check("the pair's shared speed stays", std::fabs(m) < 0.005 && std::sqrt(m2 / runs - m * m) < 0.006, "the two leans' middle after 30 s: %+.4f, spread %.4f", m, std::sqrt(std::max(0.0, m2 / runs - m * m)));
    check("letting go", worstJump < 0.01 && left > 0.2 && left < 0.6, "the speed moves by %.1f %% at most at that step; 2 s later %.2f of what drew it is left", 100 * worstJump, left);
  }
  {  // The nearest subdivision.
    double off;
    const double n108 = nearestSubdivision(5.4, 60.0 / 108, &off);
    int in5 = 0, in8 = 0, all = 0;
    for (int bpm = 50; bpm <= 200; ++bpm, ++all) {
      double o;
      nearestSubdivision(5.4, 60.0 / bpm, &o);
      in5 += std::fabs(o) <= 0.05, in8 += std::fabs(o) <= 0.08;
    }
    check("the nearest subdivision", n108 == 3 && std::fabs(off) < 1e-12 && nearestSubdivision(5.4, 60.0 / 160) == 2 && nearestSubdivision(5.4, 60.0 / 80) == 4,
          "triplets at 108; of the tempos 50 to 200, %.0f %% have one within 5 %% of 5.4 Hz, %.0f %% within 8 %%", 100.0 * in5 / all, 100.0 * in8 / all);
  }
  {
    // A circuit (the synth voice): the wheel with a circuit's body, steered and rolled every 16
    // samples, its noise from a lent generator that something else draws from between its steps.
    Rng ra(4242), rb(4242);
    FormerLfo f;
    VibWheel w;
    w.body = WheelBody::circuit();
    w.setAngleRad(0.7);
    f.re_ = std::cos(0.7), f.im_ = std::sin(0.7);
    const double d16 = 16.0 / 48000;
    const int n = int(300 / d16);
    double worst = 0;
    for (int i = 0; i < n; ++i) {
      const double rate = 5.5 * (1 + 0.1 * std::sin(i * d16 * 0.9));  // (the player's: a note's own rate, a quickening)
      const double a = f.step(ra, rate, d16, 1.0);
      w.steer(d16, rate, 1.0, 0, &rb);
      w.roll(d16);
      worst = std::max(worst, std::fabs(a - w.re() * w.depth()));
      if (i % 7 == 0) ra.sym(), rb.sym();  // (the voice's other noises)
    }
    check("a circuit: the synth voice's oscillator as it was", worst < 1e-9 && ra.next() == rb.next(),
          "5 minutes of 16-sample steps within %.1g; the lent generator drawn in its turn", worst);
  }
  {
    // A motor (the lead echo): set up as src/leadecho.h does: the wheel counting in the song's
    // time, steered every 64 samples and rolled every sample. A tempo change, a note that tires
    // (unlocked, 10 % slower), a key up (running down), and locked again after each.
    FormerEcho f;
    VibWheel w;
    w.seed(streamSeed(Stream::kLeadEchoVibrato, 1));
    w.body = WheelBody::motor(0.05, 0.4, 0.04);
    w.sync.straight = true;
    w.sync.ease = w.sync.forget = 0;
    w.setSpeed(1);
    bool first = true;
    const double fs = 48000;
    double beat = 0, worst = 0, worstLocked = 0, slowest = 1;
    const int blocks = int(180 * fs / 64);
    for (int b = 0; b < blocks; ++b) {
      const double t = b * 64 / fs;
      const double quarter = t < 60 ? 0.5 : t < 120 ? 0.43 : 0.43 * (1 + 0.004 * (t - 120));
      double speed = 1;
      if (t > 20 && t < 26) speed -= 0.1 * (1 - std::exp(-(t - 20) * 4 / 3));
      if (t > 40 && t < 41.5) speed *= std::exp(-(t - 40) / 0.6);
      if (t > 100 && t < 103) speed *= std::exp(-(t - 100) / 0.6);
      f.setBeat(beat, quarter, speed, speed >= 1);
      const double want = beat * 2;
      if (first) { w.setAngle(want); w.setSpeed(1); first = false; }
      w.rateMul = speed;
      w.sync.pull = speed >= 1 ? 0.6 : 0.0;
      w.steer(64 / fs, 1, 1, want);
      slowest = std::min(slowest, w.speed());
      for (int i = 0; i < 64; ++i) {
        const double d = std::fabs(f.sample() - w.re());
        worst = std::max(worst, d);
        w.roll(2 * f.perSample_);
      }
      if (t > 150) worstLocked = std::max(worstLocked, std::fabs(w.err()));
      beat += 64 / fs / quarter;
    }
    check("a motor: the lead echo's wheel as it was", worst < 1e-7 && slowest < 0.02 && worstLocked < 0.3,
          "3 minutes of samples within %.1g; run down to %.3f of its speed; on the beat again, never more than %.2f of a turn off in the last 30 s (its 5 %% wander)", worst, slowest, worstLocked);
  }
  {
    // Steered once and rolled a sample at a time, or the block at once: the same place.
    VibWheel a, b;
    a.body = b.body = WheelBody::circuit();
    double worst = 0;
    for (int k = 0; k < 2000; ++k) {
      a.steer(dt, 5.5, 1);
      b.steer(dt, 5.5, 1);
      a.roll(dt);
      for (int i = 0; i < 64; ++i) b.roll(dt / 64);
      worst = std::max({worst, std::fabs(a.turns() - b.turns()), std::fabs(a.re() - b.re())});
    }
    check("rolled a sample at a time or a block at once", worst < 1e-10, "within %.1g of a turn", worst);
  }
  {
    // The delay given by a plan (the director's cue), the rest the wheel's own draw: when the
    // vibrato is half in, over 400 notes each.
    double mean[4], lo[4], hi[4];
    const double given[4] = {0, 0.2, 0.12, 1.2};
    for (int k = 0; k < 4; ++k) {
      VibWheel w;
      w.seed(77);
      w.cueFrom(WheelBloom::heard(given[k]));
      double sum = 0;
      lo[k] = 1e9, hi[k] = 0;
      for (int note = 0; note < 400; ++note) {
        double half = -1;
        for (double t = 0; t < 2.5; t += dt) {
          w.step(dt, 5.5, t, 0.5, 1);
          if (half < 0 && w.env() >= 0.5) half = t;
        }
        sum += half, lo[k] = std::min(lo[k], half), hi[k] = std::max(hi[k], half);
      }
      mean[k] = sum / 400;
    }
    check("the delay given by the plan", std::fabs(mean[0] - 0.5) < 0.02 && std::fabs(mean[1] - 0.4) < 0.02 && std::fabs(mean[2] - 0.32) < 0.02 &&
                                             lo[3] > 1.2 - 0.09 + 0.1 && hi[3] < 1.2 + 0.09 + 0.3 && hi[1] - lo[1] < hi[0] - lo[0],
          "half in at %.2f s by its own clock; at %.2f s for a cue of 0.2 s (0.12 s: 0.32 s); for 1.2 s between %.2f and %.2f s", mean[0], mean[1], lo[3], hi[3]);
  }
  {
    // Two lead singers meeting (src/jazzsinger.cc, VibratoWheel.md 7.4): no wander; each voice's angle is the
    // sum of its rate line, straight between points 20 ms apart; each wheel is set to that angle, drawn to one
    // shared wheel at the middle of the two rates, and its speed written into the line. From every pair of
    // starting angles: when the two are within a twentieth of a turn of each other for good.
    for (int kind = 0; kind < 2; ++kind) {
      const double pull = kind == 0 ? 0.6 : 1.5, own[2] = {5.4, 5.83}, shared = std::sqrt(own[0] * own[1]), h = 0.02;
      double worstT = 0, sumT = 0, worstEnd = 0;
      int runs = 0;
      for (int a = 0; a < 10; ++a)
        for (int b = 0; b < 10; ++b, ++runs) {
          VibWheel w[2];
          double angle[2] = {a / 10.0, b / 10.0}, last[2] = {own[0], own[1]}, lockedAt = 0;
          for (int i = 1; i <= int(5 / h); ++i) {
            for (int k = 0; k < 2; ++k) {
              w[k].sync.pull = pull;
              w[k].sync.learn = 0.5;
              w[k].setAngle(angle[k] + last[k] * h);
              w[k].steer(h, own[k], 0, shared * i * h);
              angle[k] += 0.5 * (last[k] + w[k].speed()) * h;
              last[k] = w[k].speed();
            }
            if (std::fabs(wrap(angle[0] - angle[1])) > 0.05) lockedAt = i * h;
          }
          worstT = std::max(worstT, lockedAt), sumT += lockedAt;
          worstEnd = std::max(worstEnd, std::fabs(wrap(angle[0] - angle[1])));
        }
      check(kind == 0 ? "two singers drawn lightly to one shared wheel" : "... and firmly", worstT < (kind == 0 ? 3.0 : 1.5) && worstEnd < 0.01,
            "in step (a twentieth of a turn) after %.2f s on average, %.2f s at the latest; %.3f of a turn apart after 5 s", sumT / runs, worstT, worstEnd);
    }
  }
  {
    // ... and as two singers are: each rate wandering 4 %, the pull 0.5. Loosely together, never exactly.
    const double own[2] = {5.4, 5.83}, shared = std::sqrt(own[0] * own[1]), h = 0.02;
    double in10[2] = {0, 0}, in20[2] = {0, 0}, n = 0;
    for (int kind = 0; kind < 2; ++kind) {
      n = 0;
      for (int run = 0; run < 100; ++run) {
        VibWheel w[2];
        double angle[2] = {(run % 10) / 10.0, (run / 10) / 10.0}, last[2] = {own[0], own[1]};
        for (int k = 0; k < 2; ++k) { w[k].body.rateWander = 0.04; w[k].body.depthWander = 0; w[k].seed(1000 + 37 * run + k); }
        for (int i = 1; i <= int(8 / h); ++i) {
          for (int k = 0; k < 2; ++k) {
            w[k].sync.pull = 0.5 * kind;
            w[k].sync.learn = kind ? 0.5 : 0.0;
            w[k].setAngle(angle[k] + last[k] * h);
            w[k].steer(h, own[k], 1, shared * i * h);
            angle[k] += 0.5 * (last[k] + w[k].speed()) * h;
            last[k] = w[k].speed();
          }
          const double d = std::fabs(wrap(angle[0] - angle[1]));
          if (i * h > 2) in10[kind] += d < 0.1, in20[kind] += d < 0.2, ++n;
        }
      }
    }
    check("two singers whose rates wander, drawn to one shared wheel", in10[1] / n > 0.7 && in10[1] / n < 0.95 && in20[1] / n > 0.95 && in10[0] / n < 0.3,
          "within a tenth of a turn of each other %.0f %% of the time, within a fifth %.0f %% (not drawn: %.0f and %.0f %%)", 100 * in10[1] / n, 100 * in20[1] / n,
          100 * in10[0] / n, 100 * in20[0] / n);
  }
  std::printf("%d failed\n", failed);
  return failed;
}
