#include "reedpiano.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "knob.h"
#include "maqam.h"
#include "rng.h"
#include "streams.h"
#include "vmath.h"

namespace pajupilli {

bool reedpiano(const Instrument& inst) { return std::strcmp(inst.name, "electric-piano-reed") == 0; }

namespace {

constexpr int kSub = 8;

void setRot(double w, double sigma, double dt, double& c, double& s, double& d) {
  c = std::cos(w * dt);
  s = std::sin(w * dt);
  d = std::exp(-sigma * dt);
}

void rbj(double* b, double* a, int type, double f, double q, double gainDb, double fs) {
  const double w = 2 * M_PI * f / fs, cw = std::cos(w), sw = std::sin(w), al = sw / (2 * q);
  const double A = fastPow(10.0, gainDb / 40);
  double b0, b1, b2, a0, a1, a2;
  if (type == 0) {  // low-pass
    b0 = (1 - cw) / 2, b1 = 1 - cw, b2 = (1 - cw) / 2, a0 = 1 + al, a1 = -2 * cw, a2 = 1 - al;
  } else if (type == 1) {  // high-pass
    b0 = (1 + cw) / 2, b1 = -(1 + cw), b2 = (1 + cw) / 2, a0 = 1 + al, a1 = -2 * cw, a2 = 1 - al;
  } else {  // peak
    b0 = 1 + al * A, b1 = -2 * cw, b2 = 1 - al * A, a0 = 1 + al / A, a1 = -2 * cw, a2 = 1 - al / A;
  }
  b[0] = b0 / a0, b[1] = b1 / a0, b[2] = b2 / a0, a[0] = a1 / a0, a[1] = a2 / a0;
}

double reedSpeed(int velocity) {
  static const double kVmax = knob("PJ_REEDPIANO_VMAX", 3.5);
  static const double kExp = knob("PJ_REEDPIANO_VELEXP", 1.5);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return std::max(0.03, kVmax * fastPow(v, kExp));
}

}  // namespace

ReedPianoModel::ReedPianoModel(const Instrument& inst) : Tube(inst), dt_(1.0 / inst.fs) {
  static const double kWear = knob("PJ_REEDPIANO_WEAR", 0.5);
  static const double kVib = knob("PJ_REEDPIANO_VIB", 0.35);
  static const double kRate = knob("PJ_REEDPIANO_RATE", 5.7);
  static const bool kPickupNew = knob("PJ_REEDPIANO_PICKUP", 1) > 0;
  speaker_ = knob("PJ_REEDPIANO_SPEAKER", 1) > 0;
  tremRate_ = kRate;
  tremDepth_ = kVib;

  dampStep_ = 1 - std::exp(-dt_ / 0.004);
  // Reed bar node: C_b = 240 pF, R = 680 kOhm -> f_c ~ 975 Hz
  const double rc = 680e3 * 240e-12;
  barDecay_ = std::exp(-dt_ / rc);
  barScale_ = dt_ / 240e-12;
  // Built-in 200A twin oval speakers: 120 Hz baffle rolloff, 2.8 kHz cone presence, 5.8 kHz top rolloff.
  {
    double b[3], a[2];
    rbj(b, a, 1, 120, 0.72, 0, inst.fs);
    spk_[0] = {b[0], b[1], b[2], a[0], a[1]};
    rbj(b, a, 2, 2800, 1.1, 4.0, inst.fs);
    spk_[1] = {b[0], b[1], b[2], a[0], a[1]};
    rbj(b, a, 0, 5800, 0.7, 0, inst.fs);
    spk_[2] = {b[0], b[1], b[2], a[0], a[1]};
  }

  keys_.resize(kKeys);
  const double fs = inst.fs;
  const double dts = dt_ / kSub;
  for (int k = 0; k < kKeys; ++k) {
    const int midi = kLowest + k;
    Rng h(streamSeed(Stream::kReedPianoWear, k));
    Key& K = keys_[k];
    const double t = k / double(kKeys - 1);  // 0 at A1, 1 at C7
    const double f0 = tunedHz(midi) * std::exp2(kWear * 1.5 * h.sym() / 1200.0);

    // Effective modal mass at tip: ~1.5 g at A1 (reed + solder) down to ~0.18 g at C7.
    const double mass = 1.5e-3 * std::exp(-2.1 * t);
    // T60: ~5.5 s at A1 down to ~1.2 s at C7.
    const double t60_1 = 5.5 * std::exp(-1.5 * t);
    const double ratio2 = 11.5 + 1.5 * (1 - t);  // 10..14 x f0 (tip-mass loaded cantilever)

    K.nm = 1;
    {
      Mode& m = K.m[0];
      m.w = m.w0 = 2 * M_PI * f0;
      m.sigma = 6.91 / t60_1;
      m.phiS = 0.45;  // strike point ~0.55 L -> phi0 ~ 0.45
      m.mass = mass;
      setRot(m.w, m.sigma, dt_, m.c, m.s, m.d);
      setRot(m.w, m.sigma, dts, m.cs, m.ss, m.ds);
    }
    if (f0 * ratio2 < 0.42 * fs && f0 * ratio2 < 19000) {
      K.nm = 2;
      Mode& m = K.m[1];
      m.w = m.w0 = 2 * M_PI * f0 * ratio2;
      m.sigma = 6.91 / (0.02 + 0.02 * (1 - t));  // 20..40 ms fast decay
      m.phiS = -0.35;
      m.mass = mass;
      setRot(m.w, m.sigma, dt_, m.c, m.s, m.d);
      setRot(m.w, m.sigma, dts, m.cs, m.ss, m.ds);
    }

    // Electrostatic slot pickup: asymmetric bell C(x) = Cr / (1 + u^2 + asym * u).
    // (PJ_REEDPIANO_PICKUP 1: u = (x + x0) / w, x0 ~ 0.25 w off the slot's centre so pp stays
    // sweet and fundamental-led while hard blows cross the slot for asymmetric 200A bark;
    // 0: the earlier u = (x - x0) / w calibration.)
    K.w = 1.2e-3 * (1.2 - 0.4 * t);
    K.x0 = ((kPickupNew ? 0.25 : 0.28) + 0.05 * h.sym() * kWear) * K.w;
    K.asym = 0.28;
    K.sens = 1.0 + 0.08 * kWear * h.sym();

    // Damper: ~160 ms release in bass, ~50 ms in treble.
    K.damp = 6.91 / (0.16 - 0.11 * t);

    // Hammer: felt-tipped maple hammer, ~5 g -> ~3 g in treble.
    K.M = 5.0e-3 * (1 - 0.4 * t);
    K.alpha = 2.5;
    K.mu = 0.5;
    // Stiffness scaled with key so contact is a fraction of the fundamental period.
    K.k = 4.0e9 * std::exp(3.2 * t);

    // Calibrate action so a 1 m/s blow leaves tip velocity ~ 2.2 m/s (bass) .. 1.0 m/s (treble),
    // putting C3 (midi 48) near u ~ 1 at ff for strong asymmetric bark while staying sweet at pp.
    auto blow = [&](double v) {
      Key T = K;
      T.awake = true;
      T.hammer = true;
      T.xh = -1e-4;
      T.vh = v;
      for (int i = 0; i < int(0.03 / dts) && T.hammer; ++i) {
        double ys = 0, vs = 0;
        for (int n = 0; n < T.nm; ++n) {
          ys += T.m[n].phiS * T.m[n].re;
          vs -= T.m[n].phiS * T.m[n].w * T.m[n].im;
        }
        const double c = T.xh - ys;
        if (c > 0) {
          const double F = std::max(0.0, T.k * fastPow(c, T.alpha) * (1 + T.mu * (T.vh - vs)));
          for (int n = 0; n < T.nm; ++n) T.m[n].im -= F * T.m[n].phiS / T.m[n].mass * dts / T.m[n].w;
          T.vh -= F / T.M * dts;
        } else if (T.vh < 0) {
          T.hammer = false;
        }
        T.xh += T.vh * dts;
        for (int n = 0; n < T.nm; ++n) rotate(T.m[n], true);
      }
      return std::hypot(T.m[0].re, T.m[0].im);
    };
    const double targetTipV = (kPickupNew ? 0.45 : 1.0) * (1.1 - 0.45 * t);
    const double targetAmp = targetTipV / K.m[0].w0;
    const double got = blow(1.0);
    if (got > 0) K.action = targetAmp / got;
  }
}

void ReedPianoModel::resetAir() {
  Tube::resetAir();
  for (Key& K : keys_) {
    for (Mode& m : K.m) m.re = m.im = 0;
    K.hammer = false;
    K.awake = false;
    K.quiet = 0;
    K.dampOn = K.dampTarget = 1;
  }
  awake_ = 0;
  barV_ = hpX_ = hpY_ = dcX_ = dcY_ = 0;
  tremPh_ = 0;
  ldr_ = 1;
  last_ = 0;
  for (Biquad& b : spk_) b.reset();
}

void ReedPianoModel::strike(int key, double speed) {
  if (key < 0 || key >= kKeys) return;
  Key& K = keys_[key];
  double amp = 0;
  for (int n = 0; n < K.nm; ++n) amp += std::fabs(K.m[n].phiS) * std::hypot(K.m[n].re, K.m[n].im);
  K.hammer = true;
  K.vh = speed * K.action;
  const double gap = std::clamp(K.vh * 0.012, 1.0e-4, 1.0e-3);
  K.xh = -(amp + gap);
  K.hammerT = 0;
  K.dampTarget = 0;
  K.dampOn = 0;
  if (!K.awake) {
    K.awake = true;
    ++awake_;
  }
  K.quiet = 0;
}

void ReedPianoModel::damp(int key, bool on, double press) {
  if (key < 0 || key >= kKeys) return;
  keys_[key].dampTarget = on ? std::clamp(press, 0.0, 1.0) : 0;
}

void ReedPianoModel::retune(Key& K, double bend) {
  auto one = [&](Mode& m) {
    const double w = m.w0 * bend;
    if (m.w > 0) m.im *= m.w / w;
    m.w = w;
    setRot(w, m.sigma, dt_, m.c, m.s, m.d);
    setRot(w, m.sigma, dt_ / kSub, m.cs, m.ss, m.ds);
  };
  for (int n = 0; n < K.nm; ++n) one(K.m[n]);
  K.bent = bend;
}

inline void ReedPianoModel::rotate(Mode& m, bool sub) {
  const double c = sub ? m.cs : m.c, s = sub ? m.ss : m.s, d = sub ? m.ds : m.d;
  const double re = m.re, im = m.im;
  m.re = d * (c * re - s * im);
  m.im = d * (s * re + c * im);
}

float ReedPianoModel::sample() {
  const double dts = dt_ / kSub;
  double iSum = 0;
  for (Key& K : keys_) {
    if (!K.awake) continue;
    if (K.bent != bend_) retune(K, bend_);
    if (K.hammer) {
      for (int s = 0; s < kSub; ++s) {
        double ys = 0, vs = 0;
        for (int n = 0; n < K.nm; ++n) {
          ys += K.m[n].phiS * K.m[n].re;
          vs -= K.m[n].phiS * K.m[n].w * K.m[n].im;
        }
        const double c = K.xh - ys;
        if (c > 0) {
          const double F = std::max(0.0, K.k * fastPow(c, K.alpha) * (1 + K.mu * (K.vh - vs)));
          for (int n = 0; n < K.nm; ++n) {
            Mode& m = K.m[n];
            m.im -= F * m.phiS / m.mass * dts / m.w;
          }
          K.vh -= F / K.M * dts;
        } else if (K.vh < 0) {
          K.vh = std::min(K.vh, -1.0);
        }
        K.xh += K.vh * dts;
        for (int n = 0; n < K.nm; ++n) rotate(K.m[n], true);
      }
      if (++K.hammerT > int(0.08 / dt_) || (K.vh < 0 && K.xh < -6e-3)) K.hammer = false;
    } else {
      for (int n = 0; n < K.nm; ++n) rotate(K.m[n], false);
    }
    K.dampOn += (K.dampTarget - K.dampOn) * dampStep_;
    if (K.dampOn > 1e-3) {
      const double g = std::exp(-K.damp * K.dampOn * dt_);
      for (int n = 0; n < K.nm; ++n) K.m[n].re *= g, K.m[n].im *= g;
    }
    double x = 0, v = 0;
    for (int n = 0; n < K.nm; ++n) {
      x += K.m[n].re;
      v -= K.m[n].w * K.m[n].im;
    }
    // Electrostatic pickup: C(x) = Cr / (1 + u^2 + a*u), i = V0 * dC/dt
    static const bool kPickupNew = knob("PJ_REEDPIANO_PICKUP", 1) > 0;
    const double u = (kPickupNew ? x + K.x0 : x - K.x0) / K.w;
    const double q = std::max(0.25, 1 + u * u + K.asym * u);
    const double dCdx = -(2 * u + K.asym) / (K.w * q * q);
    iSum += K.sens * dCdx * v;

    const double e = std::fabs(K.m[0].re) + std::fabs(K.m[0].im);
    if (!K.hammer && e < 1e-8) {
      if (++K.quiet > 4800) {
        K.awake = false;
        --awake_;
        for (Mode& m : K.m) m.re = m.im = 0;
      }
    } else {
      K.quiet = 0;
    }
  }

  // Reed bar node (240 pF || 680 kOhm)
  static const double kGain = knob("PJ_REEDPIANO_GAIN", 8.0e-10);
  barV_ = barV_ * barDecay_ + kGain * iSum * barScale_;

  // DC block (~20 Hz)
  const double aHp = std::exp(-2 * M_PI * 20 * dt_);
  const double hp = aHp * (hpY_ + barV_ - hpX_);
  hpX_ = barV_;
  hpY_ = hp;

  // 200A LED/LDR tremolo at ~5.7 Hz (faster attack than release, as the CdS cell follows the LED)
  tremPh_ += tremRate_ * dt_;
  if (tremPh_ >= 1.0) tremPh_ -= 1.0;
  const double target = 1.0 - tremDepth_ * 0.5 * (1.0 - std::sin(2 * M_PI * tremPh_));
  const double tc = target < ldr_ ? 0.012 : 0.035;
  ldr_ += (target - ldr_) * (1 - std::exp(-dt_ / tc));

  double out = hp * ldr_;
  if (speaker_) {
    // Asymmetric BJT preamp soft-clip into the twin oval speakers (the 120 Hz HP removes any even-order DC).
    const double sat = 0.45 * fastTanh(2.2 * (out + 0.18 * out * out));
    const double dc = aHp * (dcY_ + sat - dcX_);
    dcX_ = sat;
    dcY_ = dc;
    out = spk_[2].run(spk_[1].run(spk_[0].run(dc)));
  }

  last_ = float(out);
  return finish(last_);
}

ReedPianoPlayer::ReedPianoPlayer(ReedPianoModel& m) : Performer(m), m_(m) {}

void ReedPianoPlayer::noteOn(int midi, int velocity) {
  if (midi < ReedPianoModel::kLowest || midi >= ReedPianoModel::kLowest + ReedPianoModel::kKeys) return;
  articulate(midi, velocity, false);
  keyDown_[midi] = true;
  note_ = midi;
  blowing_ = true;
  m_.strike(midi - ReedPianoModel::kLowest, std::max(0.03, reedSpeed(velocity) * hardness_));
}

void ReedPianoPlayer::noteOff(int midi) {
  if (midi < ReedPianoModel::kLowest || midi >= ReedPianoModel::kLowest + ReedPianoModel::kKeys) return;
  keyDown_[midi] = false;
  if (!hold_) m_.damp(midi - ReedPianoModel::kLowest, true, press_);
}

void ReedPianoPlayer::setHold(bool h) {
  hold_ = h;
  for (int k = ReedPianoModel::kLowest; k < ReedPianoModel::kLowest + ReedPianoModel::kKeys; ++k)
    if (!keyDown_[k]) m_.damp(k - ReedPianoModel::kLowest, !h, press_);
}

void ReedPianoPlayer::sustainPedal(int cc) {
  cc = std::clamp(cc, 0, 127);
  const bool full = cc >= 76;
  press_ = cc < 38 ? 1.0 : !full ? 0.55 - 0.45 * (cc - 38) / 38.0 : 1.0;
  setHold(full);
}

bool ReedPianoPlayer::setKnob(int k, double x) {
  if (k == 2) {  // K3: tremolo rate (3 .. 9 Hz, 200A ~5.7 Hz)
    rate_ = 3.0 + 6.0 * std::clamp(x, 0.0, 1.0);
    if (depth_ < 0) depth_ = 0.35;
    m_.setTremolo(rate_, depth_);
    return true;
  }
  if (k == 3) {  // K4: tremolo intensity
    depth_ = std::clamp(x, 0.0, 1.0);
    if (rate_ < 0) rate_ = 5.7;
    m_.setTremolo(rate_, depth_);
    return true;
  }
  return false;
}

void ReedPianoPlayer::render(float* out, int n) {
  static const double kRate = knob("PJ_REEDPIANO_RATE", 5.7), kDepth = knob("PJ_REEDPIANO_VIB", 0.35);
  constexpr int kBlock = 32;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    // Mod wheel (-seq modwheel or MIDI CC 1) and channel pressure deepen the 200A tremolo (PJ_REEDPIANO_CTL=1).
    static const bool kCtl = knob("PJ_REEDPIANO_CTL", 1) > 0;
    const double wheel = std::max(flutter_, kCtl ? modWheel_ : 0.0);
    double depth = depth_ >= 0 ? depth_ : kDepth;
    depth += (1 - depth) * std::clamp(wheel, 0.0, 1.0);
    if (kCtl) depth += 0.4 * std::clamp(breathCtl_, 0.0, 1.0);
    m_.setTremolo(rate_ > 0 ? rate_ : kRate, std::min(0.9, depth));
    m_.setBend(std::clamp(bendCents() * roll_, -2400.0, 2400.0));
    m_.process(out + i, m);
  }
  blowing_ = !m_.asleep();
}

}  // namespace pajupilli
