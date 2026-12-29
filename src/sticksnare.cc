#include "sticksnare.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "knob.h"
#include "snaregate.h"
#include "vmath.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRho = 1.2;
}  // namespace

bool stickSnare(const Instrument& inst) {
  return std::strcmp(inst.name, "stick-snare") == 0 || std::strcmp(inst.name, "concert-snare") == 0;
}

StickSnare::StickSnare(double fs, const SnareSpec& spec) : snare_(fs, spec), fs_(fs), dt_(1 / fs) {
  R_ = snare_.batter().radius();
  K_ = knob("PJ_SSNARE_K", 2e8);  // hickory on the coated film (N/m^1.5), as the toms'
  for (Stick& s : st_) s.phi.assign(snare_.batter().modes(), 0.0f);
  auto make = [&](double f, double t60, double g, double pan) {
    const double w = 2 * kPi * f, a = 6.91 / t60, gd = std::exp(-a * dt_), c = std::cos(w * dt_), sn = std::sin(w * dt_);
    Ring r;
    r.a11 = float(gd * c); r.a12 = float(gd * sn / w); r.a21 = float(-gd * w * sn); r.a22 = float(gd * c);
    r.gain = float(g);
    r.pan = float(pan);
    return r;
  };
  // The stick, free at both ends (40 cm hickory): 324, 892, 1749 Hz, the
  // hand on it (dead in 40 .. 30 ms).
  const double sf[3] = {324, 892, 1749}, st[3] = {0.040, 0.035, 0.030}, sg[3] = {0.5, 1.0, 0.8};
  for (int i = 0; i < 3; ++i) stickRing_.push_back(make(sf[i], st[i], sg[i], 0.1));
  // The hoop, a steel ring bending out of its plane (n = 2 .. 6), held by
  // the lugs and the head.
  // n (n^2 - 1) / sqrt(n^2 + 1) x 137 Hz for n = 2 .. 10: the steel's crack
  // reaches far up (the shaft on the hoop: a contact of a few tens of us).
  const double hf[9] = {368, 1040, 1995, 3226, 4730, 6512, 8566, 10887, 13496},
               ht[9] = {0.060, 0.055, 0.045, 0.035, 0.025, 0.020, 0.016, 0.012, 0.010},
               hg[9] = {0.35, 0.8, 1.0, 0.9, 0.8, 0.7, 0.6, 0.5, 0.4};
  for (int i = 0; i < 9; ++i) hoop_.push_back(make(hf[i], ht[i], hg[i], i % 2 ? 0.25 : -0.25));
}

static double strokeMass() {
  static const double k = knobFrom("PJ_SSNARE_MASS", 0.6, 0, true, "a mass, x every stroke's");  // (9 g at the tip)
  return k;
}

void StickSnare::stick(int hand, double speed, double r, double theta, double mass) {
  mass *= strokeMass();
  // Two sticks: a stroke while this hand's stick is still down on the head (or on its way) is the
  // other's when that one is free; with both down it waits until this one is off the head, lifted
  // at 0.5 m/s (PJ_SSNARE_STICKS 0: the stick thrown again at once from over the head, its force
  // gone in one sample: a click).
  static const bool kSticks = knob("PJ_SSNARE_STICKS", 1) > 0;
  if (kSticks) {
    int k = hand & 1;
    if (busy(st_[k]) && !busy(st_[k ^ 1])) k ^= 1;
    Stick& s = st_[k];
    if (busy(s)) {
      s.pend = true;
      s.pSpeed = speed; s.pR = r; s.pTheta = theta; s.pMass = mass;
      snare_.wake();
      quiet_ = 0;
      return;
    }
    throwStick(s, speed, r, theta, mass);
    return;
  }
  throwStick(st_[hand & 1], speed, r, theta, mass);
}

void StickSnare::throwStick(Stick& s, double speed, double r, double theta, double mass) {
  lastSpeed_ = speed;
  lastRim_ = mass > 0.02 * strokeMass();  // (rimShot's 0.03 kg against a stroke's 0.015, both x strokeMass; until 2026-12-20 against 0.02 as it is: never)
  // (the wires' brightness: a harder stroke's at once; a softer one's blended from what the last left ringing, gone with
  // the rattle, ~0.12 s)
  const double left = speed < wireSpeed_ ? std::exp(-strokeAge_ / 0.12) : 1.0;
  wireSpeed_ = speed + (wireSpeed_ - speed) * left;
  strokeAge_ = 0;
  Membrane& b = snare_.batter();
  b.shape(std::min(r, 0.95) * R_, theta, s.phi.data());
  double g = 0;
  for (int k = 0; k < b.modes(); ++k) g += double(s.phi[k]) * s.phi[k];
  s.G = dt_ * dt_ * g;  // (unit-mass modes: one sample's give per unit force)
  // The film's dent round the tip (PJ_SSNARE_DENT). A membrane under a load spread over a radius r0 gives
  // F / (2 pi T) ln(a (1 - rho^2) / r0) at the load (the disc's Green's function, rho = r / a); its modes to
  // PJ_SNARE_TOP carry that give only down to a radius rt of a few mm: Sum phi^2 / w^2 = ln(a (1 - rho^2) / rt) /
  // (2 pi T). Under the stick the film wraps the tip (radius PJ_SSNARE_TIPR) out to where its slope F / (2 pi T r)
  // is the tip's r / R_tip: r0 = sqrt(F R_tip / (2 pi T)), under a millimetre for a ghost note's newton or two,
  // the modes' few mm by a forte's tens of newtons. The give below rt the modes leave out is a spring in series
  // with them, soft for a soft stroke and stiff for a hard one: a ghost note's stick held longer than an accent's.
  // Wagner (KTH 2006, an instrumented stick on a snare drum: research/stick_snare.md 1.2) measured 3-7.5 ms of
  // contact, falling 25-35 % from piano to forte at every place, longer towards the middle (6.6 -> 4.6 ms a
  // little off the centre, 5.9 -> 4.0 at two thirds out, 4.3 -> 3.0 at the rim); without it the model's was 4.0
  // -> 3.8 at every velocity. 0: the old contact.
  static const bool kDent = knob("PJ_SSNARE_DENT", 1) > 0;
  s.rt = 0;
  if (kDent) {
    double gs = 0;
    for (int k = 0; k < b.modes(); ++k) {
      const double w = 2 * kPi * b.frequency(k);
      gs += double(s.phi[k]) * s.phi[k] / (w * w);
    }
    const double rr = std::min(r, 0.95);
    s.twoPiT = 2 * kPi * b.tension();
    s.rt = std::clamp(R_ * (1 - rr * rr) * std::exp(-s.twoPiT * gs), 0.0, 0.02);
    static const bool kDbg = std::getenv("PJ_SSNARE_DENTDBG") != nullptr;
    if (kDbg) std::fprintf(stderr, "ssnare dent: r %.3f rt %.2f mm T %.0f N/m\n", rr, 1e3 * s.rt, b.tension());
  }
  // Thrown from just over the head where it is now: the stroke meets its swing.
  s.z = b.height(s.phi.data()) + 0.05e-3;
  s.v = -std::fabs(speed);
  s.m = mass;
  s.on = true;
  s.age = 0;
  s.x = 0;
  s.hit = s.pend = false;
  snare_.wake();
  quiet_ = 0;
}

// The dent's give under force f (m): f / (2 pi T) ln(rt / r0(f)); past the force where r0 reaches rt e^-1/2
// (its give no longer grows: there the dent's share is all the modes') held, so the give never falls as f rises.
double StickSnare::dent(const Stick& s, double f) const {
  if (s.rt <= 0 || f <= 0) return 0;
  static const double kTip = knob("PJ_SSNARE_TIPR", 0.005);  // (m: a 5A/7A tip's curvature)
  const double fMax = s.twoPiT * s.rt * s.rt * std::exp(-1.0) / kTip;
  if (f >= fMax) return 0.5 * fMax / s.twoPiT;
  const double r0 = std::sqrt(f * kTip / s.twoPiT);
  return f / s.twoPiT * std::log(s.rt / r0);
}

void StickSnare::rimShot(int hand, double speed, double theta) {
  // The tip 2-3 cm inside the rim, with more of the stick behind it (the
  // shaft is stopped by the hoop: the wrist's weight in it), and the hoop
  // and the stick struck at once by the shaft.
  static const double kHoop = knob("PJ_SSNARE_HOOP", 18.0);
  stick(hand, speed, 0.86, theta, 0.03);
  // Each mode set going at its own phase (the shaft lands along the hoop, not
  // at one point: the modes do not all start together, and the crack has no
  // needle of a peak), the same energy as a single kick.
  auto kick = [&](Ring& r, double a) {
    const double ph = 2 * kPi * rng_.unit();
    const double w = std::sqrt(std::max(1e-9, -double(r.a21) / std::max(1e-9, double(r.a12))));  // its pulsatance
    r.v += float(a * std::cos(ph));
    r.x += float(a * std::sin(ph) / w);
  };
  for (Ring& h : hoop_) kick(h, kHoop * speed);
  for (Ring& s : stickRing_) kick(s, kHoop * 0.6 * speed);
}

void StickSnare::reset() {
  snare_.reset();
  for (Stick& s : st_) {
    s.on = s.pend = s.hit = false;
    s.z = 1; s.v = 0; s.x = 0; s.age = 0;
  }
  for (Ring& r : stickRing_) r.x = r.v = 0;
  for (Ring& r : hoop_) r.x = r.v = 0;
  hpC_ = lastC_ = hpW_ = lastW_ = side_ = 0;
  lastSpeed_ = wireSpeed_ = 1;
  strokeAge_ = 1e9;
  lastF_ = 0;
  lastRim_ = false;
  quiet_ = 0;
}

bool StickSnare::asleep() const { return snare_.asleep() && !st_[0].on && !st_[1].on && quiet_ > int(0.3 * fs_); }

float StickSnare::sample() {
  Membrane& b = snare_.batter();
  // The sticks: each tip against the batter where it is, the force found for
  // the end of the sample as the head gives under it (as the hi-hat's and
  // the toms'); pushed into the head before the drum's own sample takes it.
  double F = 0;
  for (Stick& s : st_) {
    if (!s.on) continue;
    const double h = b.height(s.phi.data()), hv = b.speed(s.phi.data());
    const double free = (h - s.z) + dt_ * (hv - s.v), G = s.G + dt_ * dt_ / s.m;
    double f = 0, xd = 0;
    if (free > 0) {
      double lo = 0, hi = free;  // the dent left once the force has pushed both apart
      for (int it = 0; it < 30; ++it) {
        const double x = 0.5 * (lo + hi);
        const double fx = K_ * x * std::sqrt(x);
        if (x + dent(s, fx) + G * fx > free) hi = x; else lo = x;
      }
      const double x = 0.5 * (lo + hi);
      f = K_ * x * std::sqrt(x);
      xd = x + dent(s, f);
    }
    s.v += dt_ * f / s.m;
    s.z += dt_ * s.v;
    if (f > 0) b.push(s.phi.data(), float(-f));
    F += f;
    static const bool kSticks = knob("PJ_SSNARE_STICKS", 1) > 0;
    if (kSticks) {
      s.x = xd;
      if (f > 0) s.hit = true;
      // Off the head and on its way up: the stroke is over. After 30 ms the hand takes the stick
      // away; one still pressed into the head is lifted off at 0.5 m/s, not taken out of it in one
      // sample. A stroke waiting for this stick: it is lifted off at once, and thrown when clear.
      const bool late = ++s.age > int(0.03 * fs_);
      if ((late || s.pend) && f > 0) s.v = std::max(s.v, 0.5);
      if (s.pend && f == 0 && (s.hit || late)) throwStick(s, s.pSpeed, s.pR, s.pTheta, s.pMass);
      else if (f == 0 && (late || s.v > 0)) s.on = false;
    } else {
      // Off the head and on its way up (or after 30 ms in any case): the
      // stroke is over; the hand takes the stick away.
      if (++s.age > int(0.03 * fs_) || (f == 0 && s.v > 0)) s.on = false;
    }
    snare_.wake();
  }
  lastF_ = F;
  static FILE* trace = std::getenv("PJ_SSNARE_TRACE") ? std::fopen(std::getenv("PJ_SSNARE_TRACE"), "wb") : nullptr;
  if (trace) { const float ff = float(F); std::fwrite(&ff, 4, 1, trace); }
  float y = snare_.sample();
  float sd = snare_.side();
  // The stick's own ring, driven by the contact force (N -> its swing).
  static const float kRing = float(knob("PJ_SSNARE_RING", 1.0));
  const float push = float(F * dt_ * 8.0);
  float rn = 0, rnSide = 0;
  for (Ring& r : stickRing_) {
    r.v += push;
    const float x = r.a11 * r.x + r.a12 * r.v, v = r.a21 * r.x + r.a22 * r.v;
    r.x = x; r.v = v;
    rn += kRing * 0.3f * r.gain * v;
  }
  for (Ring& r : hoop_) {
    const float x = r.a11 * r.x + r.a12 * r.v, v = r.a21 * r.x + r.a22 * r.v;
    r.x = x; r.v = v;
    rn += 0.3f * r.gain * v;
    rnSide += 0.3f * r.gain * r.pan * v;
  }
  // The contact's click above the batter's top: a force on a light film
  // moves the air at once (rho F / (2 pi sigma r)), heard at the microphones.
  static const float kClick = float(knob("PJ_SSNARE_CLICK", 4.0));
  const double top = 2500;
  const float aC = float(std::exp(-2 * kPi * top * dt_));
  hpC_ = aC * (hpC_ + float(F) - lastC_);
  lastC_ = float(F);
  // (with PJ_SSNARE_VELBRIGHT 1, the default, the click brightens up to 3.5 x 1.8 = 6.3 m/s, the rim shot's up to 3.4; with 0
  // as before it: up to 3.5 m/s, not past it (PJ_SSNARE_SPMAX, 1; 2 as on 2026-12-12: the open rim shot
  // at v127 6.7 dB over its 2026-12-11 level, the snare itself unchanged))
  static const double kSpMax = knob("PJ_SSNARE_SPMAX", 1.0);
  // Hertz contact stiffening & wire crispness rising with stick speed (PJ_SSNARE_VELBRIGHT=1,
  // OrchestraReview Drums #2): harder strokes shorten contact time (tc ~ v^-1/5) and slap the snare wires
  // harder, lifting 2-8 kHz share monotonically from v24 to v127; 0: prior flat cap.
  static const bool kBright = knob("PJ_SSNARE_VELBRIGHT", 1) > 0;
  const bool kVelBright = kBright && !plainClick_;
  const float spMul = kVelBright
                          ? float(std::pow(std::clamp(lastSpeed_ / 1.8, 0.08, lastRim_ ? 1.9 : 3.5), 1.35))
                          : float(std::clamp(lastSpeed_ / 3.5, 0.1, kSpMax));
  const float click = kClick * (kVelBright ? spMul : spMul * spMul) * float(kRho / (2 * kPi * 0.26 * 0.5)) * hpC_;
  float wireSnap = 0;
  if (kVelBright) {
    const float wf = float(snare_.wireForce());
    const float aW = float(std::exp(-2 * kPi * 3200.0 * dt_));
    hpW_ = aW * (hpW_ + wf - lastW_);
    lastW_ = wf;
    static const float kWireBright = float(knob("PJ_SSNARE_WIREBRIGHT", 2.2));
    // (up with a harder stroke within a millisecond, down over 60 ms: a ghost note does not cut what an accent left
    // ringing; until 2026-12-20 the gain jumped with every stroke)
    static const double kUp = 1 - std::exp(-1 / (0.0005 * fs_)), kDown = 1 - std::exp(-1 / (0.06 * fs_));
    strokeAge_ += dt_;
    wireSpeed_ += (lastSpeed_ - wireSpeed_) * (lastSpeed_ > wireSpeed_ ? kUp : kDown);
    // (the wires' force already grows with the stroke: past 2.2 m/s, about velocity 72, the brightness rises on top of it
    // only as v^PJ_SSNARE_WIREEXP, 0.3; 1.25 as before 2026-12-28: a snare 44 dB from velocity 16 to 127, General MIDI's
    // being ~30, and the open rim shot lost under a stroke of its own velocity)
    static const double kHardExp = knob("PJ_SSNARE_WIREEXP", 0.3);
    const double wRel = std::clamp(wireSpeed_ / 2.2, 0.05, 2.8);
    const float wSp = float(std::pow(wRel, wRel > 1 ? kHardExp : 1.25));
    wireSnap = kWireBright * wSp * float(kRho / (2 * kPi * 0.10 * 0.75)) * hpW_;
  }
  y += rn + click + wireSnap;
  side_ = sd + rnSide;
  if (!std::isfinite(y)) { reset(); return 0; }
  if (std::fabs(y) < 1e-6f && !touching()) ++quiet_; else quiet_ = 0;
  return y;
}

StickSnareModel::StickSnareModel(const Instrument& inst)
    : Tube(inst), d_(inst.fs, std::strcmp(inst.name, "concert-snare") == 0 ? concertSnareSpec() : snareSpec()) {
  // (gated, src/snaregate.h: the plain click and wires, in the big room the hard strokes' brighter ones were heard as a
  // rim shot's; the owner, 2026-12-23. PJ_SNARE_GATE_CLICK 0: as every snare's)
  static const bool kPlain = knob("PJ_SNARE_GATE_CLICK", 1) > 0;
  d_.setPlainClick(kPlain && drumGate(inst.name) != nullptr);
}

void StickSnareModel::resetAir() {
  Tube::resetAir();
  d_.reset();
  last_ = 0;
  side_.clear();
}

const float* StickSnareModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

float StickSnareModel::sample() {
  // (As the brushed snare's: the microphones' pressure, scaled.)
  static const float g = float(knob("PJ_SSNARE_OUT", 1.0 / 8));
  last_ = g * d_.sample();
  if (side_.size() > 1 << 15) side_.clear();  // (nobody takes it: no room)
  side_.push_back(g * float(outScale()) * d_.side());
  return finish(last_);
}

StickSnarePlayer::StickSnarePlayer(StickSnareModel& m) : Performer(m), m_(m) {}

double StickSnarePlayer::ur() { return rng_.unit(); }

void StickSnarePlayer::seed(unsigned s) {
  rng_.reseed(streamSeed(Stream::kStickSnarePlayer, s));
  m_.drum().reseed(s);
  m_.drum().snare().hand(0).reseed(s, 0);
  m_.drum().snare().hand(1).reseed(s, 1);
}

double StickSnarePlayer::stickSpeed(int velocity, double dynamics) {
  // ~ velocity^1.75 (General MIDI's ~30 dB from 16 to 127; the drum gives a
  // little less than linear): ghost notes (velocity 20 .. 40) 0.24 .. 0.8
  // m/s, accents (90 .. 127) 3.3 .. 6, at the middle dynamics.
  static const double top = knob("PJ_SSNARE_VMAX", 6.0), ex = knob("PJ_SSNARE_VEXP", 1.75);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return top * fastPow(v, ex) * (0.75 + 0.5 * std::clamp(dynamics, 0.0, 1.0));
}

void StickSnarePlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  StickSnare& d = m_.drum();
  const double speed = stickSpeed(velocity, dyn_) * (1 + 0.05 * (ur() - 0.5));
  // The hands in turn; each stroke a little elsewhere (the right hand's
  // side, the left's). A stroke alone (PJ_SSNARE_LEADGAP 0.2 s or more since the last: a backbeat,
  // an accent between the hats) is the left hand's, the one a kit drummer plays the snare with while
  // the right keeps time on the hats or the ride; only runs (fills, ruffs, sixteenths) go hand to hand.
  // (Was hand to hand on every key: a two-and-four's backbeats fell on the head's two sides in turn.
  // PJ_SSNARE_LEADGAP 0: so again.)
  static const double kLeadGap = knob("PJ_SSNARE_LEADGAP", 0.2);
  if (kLeadGap > 0 && since_ >= kLeadGap) hand_ = 1;
  else hand_ ^= 1;
  since_ = 0;
  const double th = (hand_ ? -0.5 : 0.4) + 0.4 * (ur() - 0.5);
  switch (midi) {
    case 36:
      rolling_ = rollKey_ = true;
      rollVel_ = velocity;
      rollT_ = 0;
      nextStroke_ = 0;
      bounces_.clear();
      break;
    case 37: {
      // (The side stick's blow PJ_SSNARE_XSTICK_DB harder than the stroke's speed: at the SoundFonts' level it
      // needed 6 dB more than the snare could give it and set the drum's one gain, so that a file's hardest
      // snare stroke was struck at 84 of 127 (weaknesses.md 2.1). The brushed snare's is its own, by ear.)
      static const double kX = std::pow(10.0, knob("PJ_SSNARE_XSTICK_DB", 6.0) / 20);
      d.crossStick(speed * kX);
      break;
    }
    case 39:
    case 41:
      d.rimShot(hand_, std::min(1.25 * speed, 8.0), th);
      break;
    case 40:
      d.stick(hand_, speed, 0.5 + 0.06 * (ur() - 0.5), th);
      break;
    case 42:
      d.stick(hand_, speed, 0.75 + 0.06 * (ur() - 0.5), th);
      break;
    default:
      d.stick(hand_, speed, 0.25 + 0.12 * ur(), th);
      break;
  }
}

void StickSnarePlayer::noteOff(int midi) {
  if (midi == 36) rollKey_ = false;
  if (midi == 36 && !hold_) rolling_ = false;
}

void StickSnarePlayer::setHold(bool h) {
  hold_ = h;
  // A roll held on by the sustain pedal ends as the pedal comes up, its key already let go
  // (PJ_SSNARE_ROLLPEDAL 0: it rolled on until the key was struck and let go again).
  static const bool kPedal = knob("PJ_SSNARE_ROLLPEDAL", 1) > 0;
  if (kPedal && !h && rolling_ && !rollKey_) rolling_ = false;
}

// The buzz roll: the hands in turn, 6 .. 9 strokes a second each (faster
// when louder); each stroke pressed into the head, bouncing 3 .. 5 times,
// each bounce ~0.75 x sooner and ~0.55 x weaker than the last.
void StickSnarePlayer::rollStep(double dt) {
  StickSnare& d = m_.drum();
  if (rolling_) {
    rollT_ += dt;
    if (rollT_ >= nextStroke_) {
      const double w = std::clamp(rollVel_ / 127.0, 0.0, 1.0);
      const double rate = 2 * (6 + 3 * w);  // both hands
      const int h = (hand_ ^= 1);
      since_ = 0;
      // Expression/pressure swells concert & kit buzz rolls (PJ_SSNARE_ROLLEXPR=1; 0: dyn_ only).
      static const bool kRollExpr = knob("PJ_SSNARE_ROLLEXPR", 1) > 0;
      const double rollDyn = std::clamp(dyn_ + (kRollExpr ? breathCtl_ : 0.0), 0.0, 1.0);
      const double v0 = 0.7 * stickSpeed(rollVel_, rollDyn) * (1 + 0.08 * (ur() - 0.5));
      const int n = 3 + int(2 * w + ur());
      double t = 0, gap = (0.030 - 0.008 * w) * (1 + 0.1 * (ur() - 0.5)), v = v0;
      bounces_.push_back({rollT_, h, v});
      for (int i = 1; i <= n; ++i) {
        t += gap;
        v *= 0.55 * (1 + 0.1 * (ur() - 0.5));
        bounces_.push_back({rollT_ + t, h, v});
        gap *= 0.75;
      }
      nextStroke_ = rollT_ + (1 / rate) * (1 + 0.06 * (ur() - 0.5));
    }
  } else if (!bounces_.empty()) {
    rollT_ += dt;  // (the last stroke's bounces finish)
  }
  for (size_t i = 0; i < bounces_.size();) {
    if (bounces_[i].t <= rollT_) {
      const double th = (bounces_[i].hand ? -0.5 : 0.4) + 0.3 * (ur() - 0.5);
      d.stick(bounces_[i].hand, bounces_[i].speed, 0.28 + 0.08 * ur(), th);
      bounces_.erase(bounces_.begin() + long(i));
    } else {
      ++i;
    }
  }
}

void StickSnarePlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    since_ += m / fs_;
    rollStep(m / fs_);
    m_.process(out + i, m);
  }
  blowing_ = rolling_ || !bounces_.empty() || !m_.drum().asleep();
}

}  // namespace pajupilli
