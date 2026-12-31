#include "hihatinst.h"

#include <cmath>
#include <cstring>
#include <cstdio>

#include "knob.h"
#include "vmath.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

bool hiHat(const Instrument& inst) { return std::strcmp(inst.name, "hi-hat") == 0; }

HiHatModel::HiHatModel(const Instrument& inst) : Tube(inst), hat_(inst.fs) {
  shelfA_ = float(1 - std::exp(-2 * M_PI * 3000 / fs_));
}

void HiHatModel::resetAir() {
  Tube::resetAir();
  hat_.reset();
  shelfM_ = shelfS_ = 0;
  last_ = 0;
  side_.clear();
}

float HiHatModel::sample() {
  static const float g = float(knob("PJ_HAT_OUT", 1.0 / 3));
  // The highs 3 dB down, as the cymbals' (src/cymbal.cc: heard from a little further off).
  static const float kHi = float(fastPow(10.0, knob("PJ_CYM_HIGHS", -4.3) / 20) - 1);
  const float x = hat_.sample(), sd = hat_.side();
  shelfM_ += shelfA_ * (x - shelfM_);
  shelfS_ += shelfA_ * (sd - shelfS_);
  last_ = g * (x + kHi * (x - shelfM_));
  side_.push_back(g * float(outScale()) * (sd + kHi * (sd - shelfS_)));
  return finish(last_);
}

HiHatPlayer::HiHatPlayer(HiHatModel& m) : Performer(m), m_(m) {
  brush_ = knob("PJ_HAT_BRUSH", 0) > 0;   // strokes with a brush, not a stick
  flat_ = knob("PJ_HAT_FLAT", 0.35);      // the share of closings that land flat
}

double HiHatPlayer::ur() {
  return rng_.unit();
}

void HiHatPlayer::lean() {
  const double tilt = hiHatSpec().tilt;
  if (ur() < flat_) {  // near the lower plate's own tilt: it will land flat
    leanX_ = tilt * (1 + 0.15 * (ur() - 0.5));
    leanY_ = tilt * 0.15 * (ur() - 0.5);
  } else {             // anywhere: one edge will meet first
    const double a = 2 * kPi * ur(), r = tilt * (0.4 + 1.0 * ur());
    leanX_ = r * std::cos(a);
    leanY_ = r * std::sin(a);
  }
}

namespace {
bool& hatAccentShoulderFlag() {
  static bool on = false;
  return on;
}
bool hatAccentShoulder() {
  static const int k = int(knob("PJ_HH_SHOULDER", -1));  // (-1: by the piece; 0 never; 1 always)
  return k >= 0 ? k > 0 : hatAccentShoulderFlag();
}
}  // namespace

void setHatAccentShoulder(bool on) { hatAccentShoulderFlag() = on; }

void HiHatPlayer::stroke(int velocity) {
  HiHat& h = m_.hat();
  const double v = std::clamp(velocity, 1, 127) / 127.0, R = h.top().radius();
  const double speed = (0.25 + 4.5 * fastPow(v, 1.6)) * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0));
  const double th = 0.4 + 0.5 * (ur() - 0.5);
  if (brush_ || brushKey_) {
    const double r = (0.75 + 0.1 * (ur() - 0.5)) * R;
    h.brush().jump(r * std::cos(th), r * std::sin(th), th + 0.3);
    // (The fan comes down at a slant and is let through: its wire ends
    // arrive one after another over several milliseconds, a scatter of
    // small touches, not one blow.)
    h.brush().strike(0.6 * speed, (6 + 3 * ur()) * 1e-3, (4 + 2 * v) * 1e-3, 0.0);
    h.wake();
  // (PJ_HIHAT_RELACC=1, OrchestraReview Drums #1: engage relative-median accent detection from
  // bar 1 (velN_ >= 2, +12 margin) so early accents speak immediately at any groove dynamic;
  // 0 restores velN_ >= 4, +15.)
  } else if ([&] {
    static const bool kRelAcc = knob("PJ_HIHAT_RELACC", 1) > 0;
    const int minN = kRelAcc ? 2 : 4, margin = kRelAcc ? 12 : 15;
    if (velN_ < minN) return false;
    int k = std::min(velN_, 16), b[16];
    std::copy(velHist_, velHist_ + k, b);
    std::nth_element(b, b + k / 2, b + k);
    // (as written: 2.5 dB over the usual, 90 to 107 or 64 to 76. By the calibrated velocities, 12 more were over 20 written in a loud
    // pattern and under 8 in a soft one: accents missed there, chance ones here; until 2026-12-31. PJ_HIHAT_WRITTEN 0: so again)
    if (written_ > 0) return 33.3 * std::log10(double(written_) / std::max(1, b[k / 2])) >= 2.5;
    return velocity >= b[k / 2] + margin;
  }()) {
    if (hatAccentShoulder()) h.stick(0.8 * speed, 0.85 * R, th, true);  // (the shoulder near the edge)
    else h.stick(1.2 * speed, (0.72 + 0.06 * (ur() - 0.5)) * R, th, false);   // (the tip, harder, a little further out)
  } else {
    h.stick(speed, (0.68 + 0.12 * (ur() - 0.5)) * R, th, false);  // the tip on the bow
  }
}

namespace {
// The pedal's travel: below kRest of it the plates touch, the upper resting on the lower with
// kLight N at kRest and pressed harder the further down (PJ_HH_REST, PJ_HH_LIGHT); a 46 under a
// foot held all the way down still lets the plates loose to half of that (a "loose closed" hat).
double restShare() { static const double k = std::clamp(knob("PJ_HH_REST", 0.12), 0.01, 0.9); return k; }
double lightForce() { static const double k = std::max(knob("PJ_HH_LIGHT", 2.0), 0.2); return k; }
}  // namespace

double HiHatPlayer::landSpeed(int velocity) {
  // (the softest landing PJ_HH_LANDMIN, 0.03 m/s, a foot let down; rising as velocity^PJ_HH_LANDEXP,
  // 1.3, to the hardest 1.25 m/s: velocity 40 lands at 0.30 and sounds 17-19 dB under 127, the
  // sampled sets 24 (2.6 put the whole soft half under the lift's own sound); 0: no easing)
  static const bool on = knob("PJ_HH_SOFTFOOT", 1) > 0;
  if (!on) return 0;
  static const double lo = knob("PJ_HH_LANDMIN", 0.03), ex = knob("PJ_HH_LANDEXP", 1.3);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return lo + (1.25 - lo) * fastPow(v, ex);
}

void HiHatPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  HiHat& h = m_.hat();
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  // (The Brush kit's hi-hat: 43 the closed, 47 the open, struck with the brush; the foot's 44 is the same.)
  if (midi == 42 || midi == 46) brushKey_ = false;
  if (midi == 43 || midi == 47) { brushKey_ = true; --midi; }
  if (midi == 46) {
    // (as far as the foot lets it: all the way, unless the foot controller holds it lower: half open)
    const double up = std::max(std::min(next_ >= 0 ? next_ : foot46(), openCap_), 0.5 * restShare());
    if (!hadStroke_) {
      foot_ = kOpen;
      height_ = up;
      h.snapPedal(up);
      strokeIn_ = 0;
    } else {
      if (foot_ != kOpen) lean();
      if (foot_ != kOpen || std::fabs(up - height_) > 1e-3) hold(up, 0.5);
      strokeIn_ = foot_ == kDown ? 0.004 : 0;  // (from closed: as the rims part)
      foot_ = kOpen;
    }
    strokeVel_ = velocity;
    liftIn_ = closeIn_ = splashIn_ = -1;
  } else if (midi == 42) {
    closeForce_ = 25 + 35 * v;
    // (the foot down, or only resting on the pedal: the plates touching, pressed lightly: loose, washy)
    const double loose = std::clamp((next_ >= 0 ? next_ : loose_) * restShare(), 0.0, restShare());
    if (foot_ != kDown) {
      const double gap = std::max(h.gap(), 0.0);
      hold(loose, 1.2);
      strokeIn_ = std::min(gap / 1.2, 0.008) + 0.002;
    } else {
      hold(loose, 1.2);
      strokeIn_ = 0;
    }
    strokeVel_ = velocity;
    foot_ = kDown;
    since42_ = 0;
    liftIn_ = closeIn_ = splashIn_ = -1;
  } else if (midi == 44) {
    closeSpeed_ = 0.25 + 1.0 * v;
    closeForce_ = 20 + 60 * v;
    // The foot's speed as the plates meet (PJ_HH_SOFTFOOT, 1; 0: they meet at the foot's travel speed,
    // 0.25 m/s at the least, as before 2026-12-04): the foot comes down at its travel speed and eases
    // off over the last 1.5 mm, landing the upper plate at landSpeed(): 1.25 m/s at velocity 127
    // as before, 0.30 at 40, 0.03 at the least; once the rims touch its weight settles onto them
    // over 6 ms (HiHat::pedal). The chick's level follows the landing (the rims' knocks and the air's
    // rush), and a soft one is a soft one. (Before, every chick met at 0.25 m/s or more: 12.4 dB
    // from velocity 4 to 127, research/cymbals_built.md 6.)
    closeLand_ = landSpeed(velocity);
    h.holdNear(true);
    if (foot_ == kDown) {  // the foot was resting: up a little first, then down
      lean();
      // (a soft chick from rest lifts the plate more gently too: the plates' parting, its knock and
      // the air drawn in, would otherwise be louder than the chick: 0.6 m/s at the hardest as
      // before, down to what lets the clutch's spring off and parts the plates by PJ_HH_LIFTMM
      // more within the 12 ms. Letting the press off fast and parting slowly was tried: the fast
      // unloading rattles the pair, 6 dB louder.)
      double lift = 0.6;
      if (closeLand_ > 0) {
        static const double liftMm = knob("PJ_HH_LIFTMM", 0.5) * 1e-3;
        lift = std::min(0.6, std::max((std::max(0.0, -h.rod()) + liftMm) / 0.012, 0.6 * closeLand_ / 1.25));
      }
      h.pedal(0.5, lift, closeForce_, leanX_, leanY_);
      closeIn_ = 0.012;
    } else {
      h.pedal(0, closeSpeed_, closeForce_, leanX_, leanY_, closeLand_, kEase);
      closeIn_ = -1;
    }
    foot_ = kDown;
    height_ = 0;
    strokeIn_ = -1;
    // Keeping time with the foot: it comes up again, ready for the next.
    liftIn_ = since42_ > 1.5 ? 0.18 : -1;
    splashIn_ = -1;
  } else if (midi == 48 && knob("PJ_HH_SPLASH", 1) > 0) {
    // Jazz foot splash (key 48, PJ_HH_SPLASH): quick heel-toe pedal clash that snaps back open
    // ~14 ms later so both plates ring freely without choking.
    closeSpeed_ = 0.5 + 0.9 * v;
    closeForce_ = 12 + 28 * v;
    closeLand_ = 0;
    lean();
    h.holdNear(false);
    if (foot_ == kDown) {
      h.pedal(0.7, 0.7, closeForce_, leanX_, leanY_);
      closeIn_ = 0.012;
      splashIn_ = 0.026;
    } else {
      h.pedal(0, closeSpeed_, closeForce_, leanX_, leanY_);
      closeIn_ = -1;
      splashIn_ = 0.014;
    }
    foot_ = kOpen;
    height_ = 0.7;
    strokeIn_ = liftIn_ = -1;
  }
  // Only track stick strokes (42/46) in the running accent median so soft pedal chicks (44)
  // do not pull the median down and trigger false accented shoulder hits (PJ_HH_VELHIST_STICK=1).
  static const bool kStickHist = knob("PJ_HH_VELHIST_STICK", 1) > 0;
  if (!kStickHist || midi == 42 || midi == 46) velHist_[velN_++ % 16] = written_ > 0 ? written_ : velocity;
  hadStroke_ = true;
  next_ = -1;
}

bool HiHatPlayer::setKnob(int k, double x) {
  if (k == 0) { loose_ = std::clamp(x, 0.0, 1.0); return true; }
  if (k == 1) { openCap_ = std::clamp(x, 0.0, 1.0); return true; }
  return false;
}

void HiHatPlayer::hold(double up, double speed) {
  HiHat& h = m_.hat();
  const double r = restShare(), f0 = lightForce();
  up = std::clamp(up, 0.0, 1.0);
  height_ = up;
  h.holdNear(up < 1, up > 0 && up < 1);
  if (up >= 1) {
    h.pedal(1, speed, closeForce_, leanX_, leanY_);  // (all the way: as the open hat always was)
  } else if (up <= r) {
    const double d = 1 - up / r;
    h.pedal(0, speed, f0 + (std::max(closeForce_, f0) - f0) * d * d, leanX_, leanY_);
  } else {
    h.pedal((up - r) / (1 - r), speed, closeForce_, leanX_, leanY_);
  }
}

double HiHatPlayer::foot46() const {
  if (cc4_ < 0) return 1;
  return std::max(heightOf(cc4_), 0.5 * restShare());
}

void HiHatPlayer::footController(double x) {
  cc4_ = std::clamp(x, 0.0, 1.0);
  if (foot_ != kOpen) return;  // (closed or resting: it waits for the next 46)
  closeIn_ = splashIn_ = -1;
  if (cc4_ >= 1) {             // all the way down: the open hat closed by the foot (the chick on the ringing pair)
    hold(0, closeSpeed_);
    foot_ = kDown;
    return;
  }
  hold(foot46(), 0.3);
}

void HiHatPlayer::control(double dt) {
  HiHat& h = m_.hat();
  since42_ += dt;
  if (closeIn_ >= 0 && (closeIn_ -= dt) < 0) h.pedal(0, closeSpeed_, closeForce_, leanX_, leanY_, closeLand_, kEase);
  if (splashIn_ >= 0 && (splashIn_ -= dt) < 0) {
    h.holdNear(false);
    h.pedal(0.8, 0.9, closeForce_, leanX_, leanY_);
    height_ = 0.8;
    foot_ = kOpen;
  }
  if (strokeIn_ >= 0 && (strokeIn_ -= dt) < 0) stroke(strokeVel_);
  if (liftIn_ >= 0 && (liftIn_ -= dt) < 0 && foot_ == kDown) {
    lean();
    h.pedal(0.6, 0.08, closeForce_, leanX_, leanY_);
    height_ = 0.6;
    foot_ = kReady;
  }
}

void HiHatPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    control(m / fs_);
    m_.process(out + i, m);
    // (PJ_HAT_TRACE=1: every 5 ms the rim points touching, the knocks so far, the gap, the upper plate's tilt; tools/test.py)
    static const bool trace = knob("PJ_HAT_TRACE", 0) > 0;
    if (trace && (++traced_ % 15) == 0)
      std::fprintf(stderr, "hat %.4f s touching %d knocks %ld gap %.3f mm tilt %.4f press %.3f N swing %.4f mm\n", traced_ * 16 / fs_, m_.hat().touching(),
                   m_.hat().knocks(), m_.hat().gap() * 1e3, m_.hat().tiltOfTop(), m_.hat().press(), m_.hat().rimSwing() * 1e3);
  }
  blowing_ = !m_.hat().asleep();
}

}  // namespace pajupilli
