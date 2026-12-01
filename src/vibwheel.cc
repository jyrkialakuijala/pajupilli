#include "vibwheel.h"

#include <algorithm>

#include "knob.h"
#include "vmath.h"

namespace pajupilli {

WheelBody::WheelBody() {
  static const double kRateTau = knob("PJ_VIBRATETAU", 0.15);
  rateTau = kRateTau;
}

WheelBody WheelBody::keepingTime() {
  WheelBody b;
  b.rateWander = 0.05;
  return b;
}

WheelBody WheelBody::circuit() {
  WheelBody b;
  b.rateWander = 0.10;
  b.rateTau = 0.6;
  b.supportRate = 0;
  return b;
}

WheelBody WheelBody::motor(double wander, double wanderSec, double inertia) {
  WheelBody b;
  b.rateWander = wander;
  b.rateTau = wanderSec;
  b.stages = 1;
  b.depthWander = 0;
  b.supportRate = 0;
  b.inertia = inertia;
  return b;
}

void WheelBloom::draw(Rng& rng, double from0, double rise0, bool planned) {
  const double u = rng.sym();
  from = planned ? from0 + std::min(0.3 * from0, 0.09) * u : from0 * (1 + 0.3 * u);
  rise = rise0 * (1 + 0.3 * rng.sym());
  curve = std::exp2(0.6 * rng.sym());
  startRate = rng.sym() < -0.8 ? 0.675 + 0.125 * rng.sym() : 1.0;
  quickenS = 1.5 * rise;
  byRatio = false;
}

static double smoothstep(double x) {
  x = std::clamp(x, 0.0, 1.0);
  return x * x * (3 - 2 * x);
}

double WheelBloom::envAt(double sinceOn) const { return fastPow(smoothstep((sinceOn - from) / rise), curve); }

double WheelBloom::quickAt(double sinceOn) const {
  const double q = smoothstep((sinceOn - from) / quickenS);
  return byRatio ? std::pow(startRate, 1 - q) : startRate + (1 - startRate) * q;
}

double WheelBloom::heard(double plannedDelay) {
  static const double kOn = knob("PJ_VIB_CUEDELAY", 1);
  return kOn > 0 && plannedDelay > 0 ? plannedDelay : 0.0;
}

// The breathing: low-passed noises of unit deviation, the speed's (through two stages, or a
// motor's one) and the depth's (none drawn where the depth does not wander).
void VibWheel::breathe(double dt, double wander, Rng& from) {
  static const double kNoise = knob("PJ_VIBNOISE", 1);
  const double rt = body.rateTau, dtau = body.depthTau;
  if (body.stages == 1) {
    n1_ += std::sqrt(6 * dt / rt) * kNoise * wander * from.sym() - dt / rt * n1_;
    rateN_ = n1_;
  } else {
    const double kr = std::sqrt(6 * dt / rt) * std::sqrt(2.0) * kNoise * wander;
    n1_ += kr * from.sym() - dt / rt * n1_;
    rateN_ += (n1_ - rateN_) * dt / rt;
  }
  if (body.depthWander != 0) {
    const double k = std::sqrt(6 * dt / dtau) * std::sqrt(2.0) * kNoise * wander;
    d1_ += k * from.sym() - dt / dtau * d1_;
    depthN_ += (d1_ - depthN_) * dt / dtau;
  }
}

double VibWheel::step(double dt, double rate, double sinceOn, double support, double wander, double target) {
  if (sinceOn < last_) {  // an attack: this note's own onset
    // The wheel's own draw: none at first; after ~0.3 s (or the plan's delay) the depth comes in
    // over ~0.4 s.
    if (!given_) bloom_.draw(rng_, from_ > 0 ? from_ : 0.3, 0.4, from_ > 0);
    in_ = -1;
  }
  last_ = sinceOn;
  breathe(dt, wander, rng_);
  env_ = bloom_.envAt(sinceOn);
  if (in_ < 0 && env_ >= 0.5) in_ = turns_;
  const double quick = bloom_.quickAt(sinceOn);
  double speed = rate * rateMul * quick * std::max(0.3, 1 + body.rateWander * rateN_) * (1 + body.supportRate * (support - 0.5));
  advance(dt, speed, rate * rateMul, target);
  depthNow_ = std::max(0.0, 1 + body.depthWander * depthN_);
  return re_ * depthNow_;
}

void VibWheel::steer(double dt, double rate, double wander, double target, Rng* from) {
  breathe(dt, wander, from ? *from : rng_);
  env_ = 1;
  depthNow_ = std::max(0.0, 1 + body.depthWander * depthN_);
  draw(dt, rate * rateMul * std::max(0.3, 1 + body.rateWander * rateN_), rate * rateMul, target);
}

// The speed drawn to the target (when the sync is on) and followed with the body's inertia.
// own: the wheel's own rate, by which its lean grows.
void VibWheel::draw(double dt, double speed, double own, double target) {
  if (sync.on()) {
    pullNow_ += (sync.ease > 0 ? std::min(1.0, dt / sync.ease) : 1.0) * (sync.pull - pullNow_);  // the pull comes in, not on
    double err = target + sync.offset - turns_;
    err -= std::floor(err + 0.5);
    const double s = sync.straight ? err : std::sin(2 * M_PI * err) / (2 * M_PI);
    lean_ = std::clamp(lean_ + sync.learn * s * own * dt, -sync.learnMax, sync.learnMax);
    drew_ = pullNow_ * s;
    speed *= 1 + lean_ + drew_;
    err_ = err;
  } else if (lean_ != 0 || drew_ != 0) {
    // Let go (the target no longer given): what drew it last joins the lean and eases out with
    // it, so the speed does not jump.
    lean_ += drew_;
    drew_ = pullNow_ = 0;
    lean_ -= lean_ * (sync.forget > 0 ? std::min(1.0, dt / sync.forget) : 1.0);
    if (std::fabs(lean_) < 1e-9) lean_ = 0;
    speed *= 1 + lean_;
  }
  if (body.inertia > 0) {
    if (have_ < 0) have_ = speed;  // (never turned yet: at its speed, not run up from rest)
    have_ += std::min(1.0, dt / body.inertia) * (speed - have_);
    speed = have_;
  }
  speed_ = speed;
}

// The rim point and the odometer turned at the speed it has. (The turn's cosine and sine are
// kept while the angle a step stays the same: a machine rolled a sample at a time.)
void VibWheel::roll(double dt) {
  const double a = 2 * M_PI * speed_ * dt;
  if (a != rollA_) { rollA_ = a; rollC_ = std::cos(a); rollS_ = std::sin(a); }
  const double c = rollC_, s = rollS_;
  const double re = re_ * c - im_ * s;
  im_ = re_ * s + im_ * c;
  re_ = re;
  const double m = 1.5 - 0.5 * (re_ * re_ + im_ * im_);  // its length back to one
  re_ *= m;
  im_ *= m;
  turns_ += speed_ * dt;
}

double VibWheel::turn(double dt, double hz, double target) {
  env_ = depthNow_ = 1;
  advance(dt, hz, hz, target);
  return re_;
}

double VibWheel::tap(const WheelCam& cam, double lag) const {
  const double y = cam.plain() && lag == 0 ? re_ : cam.at(turns_ - lag);
  return y * depthNow_ * env_;
}

// Plain: cos. The skew bends the angle by its own cosine (a quicker rise, a slower fall: no mean
// by symmetry); the dwell adds a long stay above and a short deeper visit below, whose mean
// prepare() takes out.
double WheelCam::raw(double turns) const {
  const double th = 2 * M_PI * turns, c = std::cos(th);
  return std::cos(th + skew * c) + (dwell != 0 ? std::sin(th) - std::sin(th + dwell * c) : 0.0);
}

void WheelCam::prepare() {
  mean_ = 0;
  if (dwell == 0) return;
  const int n = 4096;
  double sum = 0;
  for (int i = 0; i < n; ++i) sum += raw(double(i) / n);
  mean_ = sum / n;
}

double WheelCam::at(double turns) const { return raw(turns) - mean_ + centre; }

double nearestSubdivision(double hz, double beatLen, double* offBy) {
  double best = 1, bestD = 1e9;
  for (double n : {1.0, 1.5, 2.0, 3.0, 4.0, 6.0, 8.0}) {
    const double d = std::fabs(std::log(n / beatLen / hz));
    if (d < bestD) { bestD = d; best = n; }
  }
  if (offBy) *offBy = best / beatLen / hz - 1;
  return best;
}

}  // namespace pajupilli
