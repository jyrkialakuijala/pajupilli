// One organ reed pipe (research/church_organ.md §2.2): a brass tongue beating
// against the shallot's opening, closed by the wind's pressure in the boot,
// the resonator above it reinforcing it.
//
//   - The tongue: a damped mass-spring, tuned near the pipe's pitch (an organ
//     reed's tongue is heavy and stiff: it sets the pitch, the resonator
//     pulls it a little; the tuning wire sets both together here). The
//     pressure across it (the boot's against the shallot's) closes it; the
//     gap h = max(0, 1 - y), the tongue's travel past the shallot stopped
//     (it beats: its impact the reed's brassy edge).
//   - The flow through the gap: ~ h sqrt(|dp|), into the resonator.
//   - The resonator: its input impedance as a sum of band-pass modes (a cone
//     - Trompete, Oboe, Fagott, Posaune - every harmonic; a cylinder half as
//     long - Cromorne - the odd ones), their pressure at the shallot acting on
//     the tongue.
//   - The sound: the resonator's open top, its flow's rate of change (the
//     bell a high-pass: the reed's upper harmonics strong).
// Run 2x oversampled (the tongue's impact and the loop without delay are
// coarse at 48 kHz for a bright reed). Same interface as FluePipe.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "knob.h"
#include "rng.h"
#include "vmath.h"

namespace pajupilli {

struct ReedVoicing {
  bool cylinder = false;    // a Cromorne's half-length cylinder: odd modes only
  int maxModes = 16;
  double tongueRatio = 1.03;  // the tongue's own frequency against the pitch
  double tongueQ = 12;      // its damping
  double pressure = 1.3;    // the wind's pressure against the tongue's closing pressure (beating above ~1)
  double zeta = 0.35;       // the gap's flow against the resonator's impedance (the coupling)
  double q1 = 25, qRise = 0.3, qCap = 60;
  double modeTilt = 0.3;    // mode k's impedance ~ k^-modeTilt (a cone's peaks fall slowly)
  double bright = 1.0;      // the bell's radiation: mode k ~ k^bright in the sound
  double rollHz = 9000;     // the resonator's top: the highs above it lost
  double formantHz = 0;     // the resonator's radiation concentrated around a band (its flared or capped
  double formantGain = 0;   // top: the trumpet's ~1.5 kHz, the oboe's ~1.3: harmonics there louder than the
  double formantOct = 1;    // fundamental, whatever the pitch), its gain (x) and width (octaves)
  double valve = 0.02, footRise = 0.008, release = 0.035;
  double noise = 0.002;     // the air's turbulence through the gap
  double viscous = 0.1;     // the pressure difference below which the gap's flow turns viscous (linear)
  double level = 1.0;       // its output (the voicer's regulation along the compass: the model's flow is
                            // per unit of the pipe's scale, a treble pipe's shallot and resonator smaller)
};

class ReedPipe {
 public:
  static constexpr int kOs = 2;
  void setup(double fs, double hz, const ReedVoicing& v, uint64_t seed) {
    fs_ = fs * kOs;
    v_ = v;
    hz_ = hz;
    rng_.reseed(seed);
    static const long kSkip = long(knob("PJ_ORGAN_NOISE_SKIP", 0));  // (its air alone moved: ReedPipe's as FluePipe's)
    for (long i = 0; i < kSkip; ++i) rng_.next();
    k_.clear();
    for (int k = 1; int(k_.size()) < v.maxModes; k += v.cylinder ? 2 : 1) {
      if (hz * k > std::min(0.4 * fs, v.rollHz * 1.5)) break;
      k_.push_back(k);
    }
    const int n = int(k_.size());
    a1_.assign(n, 0);
    a2_.assign(n, 0);
    b0_.assign(n, 0);
    z_.assign(n, 0);
    w_.assign(n, 0);
    y1_.assign(n, 0);
    y2_.assign(n, 0);
    // (a bass reed's resonator in double: at 96 kHz a low mode's pole lies within 1e-4 of the unit
    // circle, and in float its a1 = 2 r cos w ~ 2 - w^2 keeps w^2 to a few ulps: the lowest mode's
    // frequency moved in steps of ~10 % at 16 Hz, ~3 % at 32, ~0.7 % at 65 (it goes as 1 / f^2), so
    // the pitch sat on plateaus and jumped, and the calibration left the Contra Posaune 32' at
    // +5..+12 c, the 16's basses at +2..+5. PJ_ORGAN_REEDDBL_HZ, 80: the pipes below it (every
    // reed pipe then within 1 c); 0: all in float, as before 2026-12-04)
    static const double kDblHz = knob("PJ_ORGAN_REEDDBL_HZ", 80);
    dbl_ = hz < kDblHz;
    a1d_.assign(dbl_ ? n : 0, 0);
    a2d_.assign(dbl_ ? n : 0, 0);
    y1d_.assign(dbl_ ? n : 0, 0);
    y2d_.assign(dbl_ ? n : 0, 0);
    tune(1.0);
    reset();
  }
  void tune(double ratio) {
    ratio_ = ratio;
    const double f = hz_ * ratio;
    for (size_t i = 0; i < k_.size(); ++i) {
      const int k = k_[i];
      const double fk = f * (1 + resDetune_) * k * (1 + stretch_ * (k - 1));
      const double q = std::min(v_.qCap, v_.q1 * fastPow(double(k), v_.qRise)) * qScale_ / (1 + leak_ / k);
      const double r = std::exp(-M_PI * fk / (q * fs_)), w = 2 * M_PI * fk / fs_;
      a1_[i] = float(2 * r * std::cos(w));
      a2_[i] = float(-r * r);
      if (dbl_) a1d_[i] = 2 * r * std::cos(w), a2d_[i] = -r * r;
      b0_[i] = float((1 - r * r) / 2);  // (a constant-peak band-pass: its gain 1 at its centre)
      z_[i] = float(v_.zeta * fastPow(double(k), -v_.modeTilt));
      const double fo = v_.formantHz > 0 ? std::log2(fk / v_.formantHz) / v_.formantOct : 0;
      const double formant = 1 + v_.formantGain * std::exp(-fo * fo);
      // (k^bright as voiced up to the 16th mode (a Cromorne's 31st), the count it was voiced with; above,
      // falling from there as (16 / k)^PJ_ORGAN_REEDFALL: grown on with k, the bass's k^2.2 put a
      // Trompete's C2 9 dB over its 0-500 Hz band at 4-8 kHz)
      static const double kFall = knob("PJ_ORGAN_REEDFALL", 1.0);
      const int kv = v_.cylinder ? 31 : 16;
      const double kw = k <= kv ? fastPow(double(k), v_.bright) : fastPow(double(kv), v_.bright) * fastPow(double(kv) / k, kFall);
      w_[i] = float(kw * (fk > v_.rollHz ? std::pow(v_.rollHz / fk, 2) : 1.0) * formant);
    }
    // (the topmost modes' radiation faded out, a raised cosine over the last
    // six: cut off hard, the last one rang the harmonic above it, a narrow
    // spike 6-12 dB over its neighbours at ~17 x the pitch: the Posaune's
    // pipes from B1 up penetrating, where it fell in 1-3 kHz)
    const int nk = int(k_.size()), taper = std::min(6, nk - 1);
    for (int j = 0; j < taper; ++j) w_[nk - 1 - j] *= float(0.5 - 0.5 * std::cos(M_PI * (j + 0.5) / (taper + 0.5)));
    inst_ = 0;
    for (size_t i = 0; i < k_.size(); ++i) inst_ += z_[i] * b0_[i];
    const double wt = 2 * M_PI * f * v_.tongueRatio / fs_;
    wt2_ = float(wt * wt);
    damp_ = float(wt / v_.tongueQ);
  }
  double ratio() const { return ratio_; }
  void open(double secs = 0) {
    on_ = true;
    awake_ = true;
    moveTime_ = (secs > 0 ? secs : v_.valve) * valveScale_;
  }
  void close(double secs = 0) {
    on_ = false;
    moveTime_ = (secs > 0 ? secs : v_.release) * closeScale_;
  }
  // The wind behind the pallet as a damped Helmholtz system: the air slug through the pallet and the
  // toe (its flow q, its inertance) fills the groove and the foot (their compliance; their pressure
  // foot_), which the pipe bleeds (bleed sqrt(p)). The pallet's opening a sets the turbulent loss,
  // turb |q| q / a^2; resist is the toe's linear loss. So the overshoot is the response to the valve:
  // a quicker pallet or a more open toe overshoots more. The drive is raised by the steady losses, so
  // that the settled foot pressure is the chest's, and the tone unchanged. hz: the system's frequency.
  void setReleaseDamp(double x) { releaseDamp_ = float(x); }
  void setReleaseNoise(double x) { releaseNoise_ = float(x); }
  void scaleNoise(double x) { v_.noise *= x; }  // (the turbulence through the gap x this: a stop's own air)
  // A wooden resonator's own build (each Posaune box of its own tree, dried its own way, perhaps leaking at a
  // joint): its modes' frequencies x (1 + detune) (its effective length), their stretch a mode (0.002 by
  // default: its taper and joints), their losses' Q x qScale (the wall's density, grain and finish), a leak's
  // further loss, the most at the lowest modes (Q / (1 + leak / k)), and its output x level. The tongue as tuned.
  void individualize(double detune, double stretch, double qScale, double leak, double level) {
    resDetune_ = detune, stretch_ = stretch, qScale_ = qScale, leak_ = leak;
    v_.level *= level;
    tune(ratio_);
  }
  void setCloseScale(double x) { closeScale_ = x; }  // (the airflow's closing time x this)
  void setValveScale(double x) { valveScale_ = x; }  // (the pallet's opening time x this: a snappier one)
  void setGroove(double hz, double resist, double turb, double bleed) {
    grooveW_ = float(2 * M_PI * hz / fs_);
    grooveR_ = float(resist), grooveK_ = float(turb), grooveB_ = float(bleed);
    grooveDrive_ = float(1 + resist * bleed + turb * bleed * bleed);
    grooveOn_ = true;
  }
  bool awake() const { return awake_; }
  bool openPipe() const { return false; }
  float top() const { return 0; }
  float foot() const { return foot_; }
  double hz() const { return hz_; }
  // One sample at the output rate: the chest's wind, the room's pressure at
  // the resonator's top; out: the sound at 1 m.
  float sample(float wind, float room = 0) {
    if (!awake_) return 0;
    float out = 0;
    if (dbl_)
      for (int s = 0; s < kOs; ++s) out += step<true>(wind, room);
    else
      for (int s = 0; s < kOs; ++s) out += step<false>(wind, room);
    out *= float(v_.level) / kOs;
    if (!on_ && foot_ < 1e-4f && std::fabs(out) < 1e-6f) {
      if (++quiet_ > int(0.05 * fs_)) { awake_ = false; reset(); }
    } else {
      quiet_ = 0;
    }
    return out;
  }
  void reset() {
    std::fill(y1_.begin(), y1_.end(), 0.0f);
    std::fill(y2_.begin(), y2_.end(), 0.0f);
    std::fill(y1d_.begin(), y1d_.end(), 0.0);
    std::fill(y2d_.begin(), y2d_.end(), 0.0);
    valvePos_ = foot_ = y_ = yv_ = u1_ = u2_ = pr_ = prev_ = lp_ = grooveQ_ = 0;
    turbState_ = 1;
  }

 private:
  template <bool Dbl>
  float step(float wind, float room) {
    valvePos_ += float(((on_ ? 1.0 : 0.0) - valvePos_) / (moveTime_ * fs_));
    valvePos_ = std::clamp(valvePos_, 0.0f, 1.0f);
    if (grooveOn_) {
      const float loss = grooveR_ + grooveK_ * std::fabs(grooveQ_) / (valvePos_ * valvePos_ + 1e-3f);
      grooveQ_ = (grooveQ_ + grooveW_ * (wind * grooveDrive_ * std::min(valvePos_ * 1e3f, 1.0f) - foot_)) / (1 + grooveW_ * loss);
      foot_ += grooveW_ * (grooveQ_ - grooveB_ * std::sqrt(std::max(foot_, 0.0f)));
      foot_ = std::max(foot_, 0.0f);
    } else {
      foot_ += float((valvePos_ * wind - foot_) / (v_.footRise * fs_));
    }
    const float pf = std::max(foot_, 0.0f) * float(v_.pressure);
    // The tongue: closed by the pressure across it (semi-implicit Euler).
    const float dp = pf - pr_;
    // (as the wind falls at a release, the tongue's swing dies instead of blatting: its damping
    // grows as the pallet closes, releaseDamp times at the pallet shut)
    const float damp = on_ || releaseDamp_ <= 0 ? damp_ : std::min(0.5f, damp_ * (1 + releaseDamp_ * (1 - valvePos_)));
    yv_ += wt2_ * (dp - y_) - damp * yv_;
    y_ += yv_;
    if (y_ > 1) {  // it beats on the shallot: stopped, a little bounce
      y_ = 1;
      yv_ = -0.2f * yv_;
    } else if (y_ < -0.5f) {  // (pushed open by the resonator's pressure: its curve stops it, the gap at
      y_ = -0.5f;             // most 1.5 x its rest; unbounded, the wider gap's flow fed the resonator
      yv_ = 0;                // without limit as the wind fell at the key's release)
    }
    const float h = 1 - y_;
    float white, n2;
    rng_.pair(white, n2);
    // The resonator's pressure at the shallot: its modes' past (all but this
    // sample's flow) plus the flow times their instantaneous impedance; the
    // flow through the gap depends on it: solved together (Newton: the loop
    // without a sample's delay, which at a low reed's many modes ran away).
    // The flow: Bernoulli's sqrt for a real pressure difference, viscous
    // (linear) near none.
    const int K = int(k_.size());
    float rest = -inst_ * u2_;
    if constexpr (Dbl)
      for (int i = 0; i < K; ++i) rest += z_[i] * float(a1d_[i] * y1d_[i] + a2d_[i] * y2d_[i]);
    else
      for (int i = 0; i < K; ++i) rest += z_[i] * (a1_[i] * y1_[i] + a2_[i] * y2_[i]);
    const float inst = inst_;
    rest += 0.02f * room;
    // (order to chaos has hysteresis: at a release the flow stays organised while the wind dies, its
    // turbulence following the foot's pressure x down as x^releaseNoise and never back up, so that
    // the gap the stopped tongue leaves open does not hiss; a new press rebuilds it over ~20 ms)
    float turb = float(v_.noise);
    if (releaseNoise_ > 0) {
      if (!on_) turbState_ = std::min(turbState_, fastPow(std::clamp(foot_ / std::max(wind, 1e-3f), 0.0f, 1.0f), releaseNoise_));
      else if (turbState_ < 1) turbState_ = std::min(1.0f, turbState_ + (1 - turbState_) * float(1 / (0.02 * fs_)) + 1e-6f);
      turb *= turbState_;
    }
    const float ev = float(v_.viscous), gain = h * (1 + turb * white);
    float u = u1_;
    for (int it = 0; it < 2; ++it) {  // (from the last sample's flow: two steps converge)
      const float d = pf - rest - inst * u;
      const float sq = std::sqrt(std::fabs(d) + ev);
      const float g = d / sq;                                   // the flow law
      const float dg = (std::fabs(d) / 2 + ev) / (sq * sq * sq);  // its slope in d
      const float f = u - gain * g, df = 1 + gain * dg * inst;
      u -= f / df;
    }
    float pr = 0, rad = 0;
    if constexpr (Dbl) {
      for (int i = 0; i < K; ++i) {
        const double yd = b0_[i] * double(u - u2_) + a1d_[i] * y1d_[i] + a2d_[i] * y2d_[i];
        y2d_[i] = y1d_[i];
        y1d_[i] = yd;
        const float y = float(yd);
        pr += z_[i] * y;
        rad += w_[i] * z_[i] * y;
      }
    } else {
      for (int i = 0; i < K; ++i) {
        const float y = b0_[i] * (u - u2_) + a1_[i] * y1_[i] + a2_[i] * y2_[i];
        y2_[i] = y1_[i];
        y1_[i] = y;
        pr += z_[i] * y;
        rad += w_[i] * z_[i] * y;
      }
    }
    u2_ = u1_;
    u1_ = u;
    pr_ = pr + 0.02f * room;
    // The top: its flow's rate of change, the very highs softened.
    const float d = (rad - prev_) * float(fs_) * 1e-3f;
    prev_ = rad;
    lp_ += 0.6f * (d - lp_);
    return lp_;
  }
  double fs_ = 96000, hz_ = 440, ratio_ = 1;
  ReedVoicing v_;
  Rng rng_;
  std::vector<int> k_;
  std::vector<float> a1_, a2_, b0_, z_, w_, y1_, y2_;
  bool dbl_ = false;  // (the resonator's modes in double: a1d_ .. y2d_)
  std::vector<double> a1d_, a2d_, y1d_, y2d_;
  float wt2_ = 0, damp_ = 0, inst_ = 0;
  double moveTime_ = 0.01;
  bool grooveOn_ = false;
  float releaseDamp_ = 0, releaseNoise_ = 0, turbState_ = 1;
  double resDetune_ = 0, stretch_ = 0.002, qScale_ = 1, leak_ = 0;  // (its resonator's own build: individualize)
  double closeScale_ = 1;
  double valveScale_ = 1;
  float grooveW_ = 0, grooveR_ = 0, grooveK_ = 0, grooveB_ = 0, grooveDrive_ = 1, grooveQ_ = 0;
  float valvePos_ = 0, foot_ = 0, y_ = 0, yv_ = 0, u1_ = 0, u2_ = 0, pr_ = 0, prev_ = 0, lp_ = 0;
  int quiet_ = 0;
  bool on_ = false, awake_ = false;
};

}  // namespace pajupilli
