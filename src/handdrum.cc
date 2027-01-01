#include "handdrum.h"
#include "iqa.h"

#include "songclock.h"

#include <algorithm>
#include <cmath>
#include <utility>
#include <complex>
#include <cstdio>
#include <cstring>

#include "knob.h"
#include "rng.h"
#include "vmath.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRho = 1.2, kC = 343.0;

// Tension for the drum's note on its (0,1) mode as the air loads it (the
// mode that radiates, struck anywhere: research/hand_drums.md 6). The air's
// share of the mass does not depend on the tension, so f goes as sqrt(T): one
// trial head gives it.
// A pipe under the head (pipeL > 0) moves the note: its (0,1) q and the
// pipe's modes p_n, q'' + w0^2 q = vol p, p_n'' + w_n^2 p_n = D vol q'', give
// at the note w: w0^2 = w^2 (1 + kappa sum 1 / (w_n^2 - w^2)), kappa = -D vol^2.
// The head alone is tuned to that w0.
double tensionFor(HeadSpec h, double f01, double pipeL = 0, double footA = 0, bool by11 = false) {
  const double fTarget = f01;
  if (by11) f01 /= 1.59336;
  const double c = 2 * kPi * h.radius * f01 / 2.4048;
  h.tension = h.sigma * c * c;
  h.top = by11 ? 1.5 * fTarget : 1.2 * f01;
  if (!by11) h.stretch = 0;
  const Membrane trial(48000, h);
  double want = f01;
  if (!by11 && pipeL > 0) {
    const double L = pipeL + 0.6 * footA, A = kPi * h.radius * h.radius;
    const double kappa = 2 * kRho * kC * kC / (A * L) * double(trial.volume()[0]) * trial.volume()[0];
    const double w = 2 * kPi * f01;
    double sum = 0;
    for (int n = 0; n < 3; ++n) {
      const double wn = (2 * n + 1) * kPi * kC / (2 * L);
      sum += 1 / (wn * wn - w * w);
    }
    const double r = 1 + kappa * sum;
    if (r > 0.25) want = f01 * std::sqrt(r);
  }
  const double f = trial.frequency(by11 ? 1 : 0);
  const double goal = by11 ? fTarget : want;
  return h.tension * (goal / f) * (goal / f);
}

// 0 conga, 1 bongo, 2 timbale; high: the drum of the pair (research/hand_drums.md 2, 3).
HandDrumSpec handSpec(int kind, bool high) {
  HandDrumSpec s;
  static const double tune = std::exp2(knob("PJ_HD_TUNE", 0) / 12);  // semitones, all drums
  static const bool kHdSeed = knob("PJ_HD_STREAMSEED", 1) > 0;  // (OrchestraReview Round 2 #8: route head seeds through streamSeed; 0: bare 21..27)
  if (kind == 0) {  // congas: rawhide over a 76 cm barrel, tuned by the (1,1) open tone (a fourth apart)
    s.head.radius = high ? 0.149 : 0.159;
    s.head.sigma = knob("PJ_CONGA_SIGMA", 1.6);
    const double f = (high ? knob("PJ_CONGA_HI", 392) : knob("PJ_CONGA_LO", 294)) * tune;
    s.head.top = knob("PJ_CONGA_TOP", 2200);
    s.head.zeta01 = 0.045; s.head.zeta0 = 0.008; s.head.zeta = knob("PJ_CONGA_ZETA", 0.004);
    s.head.lossKnee = knob("PJ_CONGA_KNEE", 1500);
    s.head.split = 0.012;
    s.head.stretch = knob("PJ_CONGA_STRETCH", 4.5e6);
    s.head.seed = kHdSeed ? streamSeed(Stream::kHandDrumHead, uint32_t(high ? 1 : 0)) : uint32_t(high ? 21 : 22);
    s.pipeL = knob("PJ_CONGA_PIPE", 0.76);
    s.footA = 0.115;
    s.head.tension = tensionFor(s.head, f, s.pipeL, s.footA, true);
    s.pipeQ = 10;
    s.mass = 0.03; s.K = 1e6; s.alpha = 1.5; s.loss = 2.0;
    s.where = 0.87; s.band = 0.035; s.returnHz = 12; s.vmax = 6;
    s.micZ = 0.4; s.micX = 0.15;
  } else if (kind == 1) {  // bongos: thin rawhide, short open shells
    s.head.radius = high ? 0.089 : 0.108;
    s.head.sigma = knob("PJ_BONGO_SIGMA", 1.0);
    const double f = (high ? knob("PJ_BONGO_HI", 523) : knob("PJ_BONGO_LO", 392)) * tune;
    s.head.tension = tensionFor(s.head, f);
    s.head.top = knob("PJ_BONGO_TOP", 3500);
    // (PJ_BONGO_RING=1, OrchestraReview Drums #7: lower bongo (0,1)/(1,1) damping so open-tone ring
    // lengthens from ~0.04 s toward ~0.08-0.11 s; 0 restores 0.008 / 0.004.)
    static const bool kBongoRing = knob("PJ_BONGO_RING", 1) > 0;
    s.head.zeta01 = kBongoRing ? 0.0045 : 0.008;
    s.head.zeta0 = kBongoRing ? 0.0022 : 0.004;
    s.head.zeta = knob("PJ_BONGO_ZETA", 0.0015);
    s.head.lossKnee = knob("PJ_BONGO_KNEE", 2000);
    s.head.split = 0.012;
    s.head.stretch = knob("PJ_BONGO_STRETCH", 2.8e6);
    s.head.seed = kHdSeed ? streamSeed(Stream::kHandDrumHead, uint32_t(high ? 3 : 2)) : uint32_t(high ? 23 : 24);
    s.pipeL = knob("PJ_BONGO_PIPE", 0);  // (15 cm deep, as wide: no pipe, as the timbale)
    s.footA = 0.045;
    s.pipeQ = 8;
    s.mass = 0.015; s.K = 1.5e6; s.alpha = 1.5; s.loss = 2.0;
    s.where = 0.85; s.band = 0.022; s.returnHz = 15; s.vmax = 5;
    s.micZ = 0.35; s.micX = 0.12;
    // (the click x0.4: 25, as set on 2026-12-12 under the click's new 2 kHz corner, put a bongo's mf stroke 25 dB over
    // the conga's and its slap 70 dB over (the owner: "explosions"); 0.4 gives each bongo stroke its 2026-12-11 level,
    // v127 peak 1.9 against 1.8)
    s.click = knob("PJ_BONGO_CLICK", 0.4);
  } else if (kind == 3) {  // darbuka (the Egyptian tabla): a plastic head over a cast goblet (research/darbuka.md)
    s.head.radius = 0.11;
    s.head.sigma = knob("PJ_DARB_SIGMA", 0.36);
    // (the head's own (0,1), the outside air on it, before the bowl's spring; that puts the tek's (1,1)
    // and up where the bright ones are and the bowl's air takes the (0,1) further up, the neck's low: the dum)
    s.head.tension = tensionFor(s.head, knob("PJ_DARB_HEAD", 330) * tune);
    s.head.top = knob("PJ_DARB_TOP", 7000);
    s.head.zeta01 = knob("PJ_DARB_Z01", 0.15); s.head.zeta0 = 0.002; s.head.zeta = knob("PJ_DARB_ZETA", 0.0002);
    s.head.lossKnee = knob("PJ_DARB_KNEE", 7000);
    s.head.split = 0.008;
    s.head.stretch = knob("PJ_DARB_STRETCH", 0.15e6)  /* (0.15e6: with the lighter damping of 2026-12-12, 0.3e6 took a v127 dum 8 dB over its 2026-12-11 level and up to 622 Hz, a crack and not a dum; at 0.15e6 its old 3.07 peak, 385 Hz; the teks unchanged) */  /* (stepped outright: a light head this tight blows up at 0.9e6) */;
    s.head.seed = kHdSeed ? streamSeed(Stream::kHandDrumHead, 6u) : 27u;
    s.bowlV = knob("PJ_DARB_BOWL", 0.0050);
    s.neckA = knob("PJ_DARB_NECK", 0.055);
    s.neckL = 0.20;
    s.footA = 0.095;
    s.pipeQ = knob("PJ_DARB_Q", 14);
    s.mass = 0.015; s.K = 2e6; s.alpha = 1.5; s.loss = 1.2;
    s.where = 0.9; s.band = 0.014; s.returnHz = 18; s.vmax = 6;
    s.micZ = 0.4; s.micX = 0.12;
    s.click = 2.0;
    s.gain = knob("PJ_DARB_GAIN", 3.7);
  } else {  // timbales: thin plastic heads, steel shells, sticks
    s.head.radius = high ? 0.178 : 0.190;
    s.head.sigma = 0.22;
    const double f = (high ? knob("PJ_TIMBAL_HI", 330) : knob("PJ_TIMBAL_LO", 247)) * tune;
    s.head.tension = tensionFor(s.head, f);
    s.head.top = knob("PJ_TIMBAL_TOP", 3500);
    s.head.zeta01 = 0.02; s.head.zeta0 = 0.01; s.head.zeta = knob("PJ_TIMBAL_ZETA", 0.006);
    s.head.lossKnee = 3000;
    s.head.split = 0.004;
    s.head.stretch = knob("PJ_TIMBAL_STRETCH", 0.9e6);
    s.head.seed = kHdSeed ? streamSeed(Stream::kHandDrumHead, uint32_t(high ? 5 : 4)) : uint32_t(high ? 25 : 26);
    // (A 16 cm shell 36 cm across is no pipe: its air is mostly a mass on the
    // head, which the head's own air loading stands for. With the pipe model
    // its "first mode" at 315 Hz pulled the 330 Hz note to 224 Hz.)
    s.pipeL = knob("PJ_TIMBAL_PIPE", 0);
    s.footA = high ? 0.178 : 0.19;
    s.pipeQ = 6;
    s.mass = 0.02; s.K = knob("PJ_TIMBAL_K", 3e8); s.alpha = 1.5; s.loss = 0.3;
    s.where = 0.75; s.band = 0; s.returnHz = 25; s.vmax = 8;
    // The steel shell's ring (research/hand_drums.md 3.4: to be tuned by ear).
    const double sc = high ? 1.0 : 0.93;
    const double F[4] = {1870, 2630, 3480, 4920}, T[4] = {1.4, 1.1, 0.8, 0.6};
    s.shellN = 4;
    for (int i = 0; i < 4; ++i) { s.shellF[i] = F[i] * sc; s.shellT60[i] = T[i]; }
    s.shellMass = 0.45; s.shellRad = 0.01;
    s.rimShare = knob("PJ_TIMBAL_RIM", 0.15);
    s.micZ = 0.5; s.micX = 0.2;
    // (1 as before 2026-12-12: 25 put the timbales 30 dB over the kit; at 1 their 2026-12-11 levels exactly)
    s.click = knob("PJ_TIMBAL_CLICK", 1.0);
  }
  return s;
}

int kindOf(const Instrument& inst) {
  if (std::strcmp(inst.name, "bongo") == 0) return 1;
  if (std::strcmp(inst.name, "timbale") == 0) return 2;
  if (std::strcmp(inst.name, "darbuka") == 0) return 3;
  return 0;
}
}  // namespace

double handDrumAim() {
  static const double k = knob("PJ_HD_AIM", 0.75);
  return k;
}

bool& cubanPiece() {
  static bool on = false;
  return on;
}

bool handDrum(const Instrument& inst) {
  return std::strcmp(inst.name, "conga") == 0 || std::strcmp(inst.name, "bongo") == 0 ||
         std::strcmp(inst.name, "timbale") == 0 || std::strcmp(inst.name, "darbuka") == 0;
}

HandDrum::HandDrum(double fs, const HandDrumSpec& spec) : s_(spec), fs_(fs), dt_(1 / fs), head_(fs, spec.head) {
  for (Striker& k : st_) shapeAt(s_.where, -kPi / 2, s_.band, k.phi, k.gPhi);
  // The pipe: quarter waves of the shell closed by the head, open at the foot.
  if (s_.pipeL > 0) {
    np_ = std::min(4, s_.pipeModes);
    const double L = s_.pipeL + 0.6 * s_.footA;
    for (int n = 0; n < np_; ++n) {
      pw_[n] = (2 * n + 1) * kPi * kC / (2 * L);
      pg_[n] = pw_[n] / s_.pipeQ;
      pmean_[n] = 2.0 * (n % 2 ? -1 : 1) / ((2 * n + 1) * kPi);
    }
    const double A = kPi * s_.head.radius * s_.head.radius;
    drive_ = -2 * kRho * kC * kC / (A * L);
    // The foot as a point source, rho / (4 pi d) dU/dt, a little later than the head.
    const double d0 = std::hypot(s_.micX, s_.micZ), df = std::hypot(s_.micX, s_.micZ + s_.pipeL);
    footK_ = kRho / (4 * kPi * df);
    footDelay_.assign(std::max(1, int(std::lround((df - d0) / kC * fs_))), 0.0f);
  }
  // The goblet's air: the bowl's pressure p'' + g p' + w^2 p = D U', D = -rho c^2 / V, as a pipe's one
  // mode; the neck's outflow what the head draws in less what the bowl's air takes.
  if (s_.bowlV > 0) {
    np_ = 1;
    const double A = kPi * s_.neckA * s_.neckA, L = s_.neckL + 0.3 * s_.neckA + 0.6 * s_.footA;
    pw_[0] = kC * std::sqrt(A / (s_.bowlV * L));
    pg_[0] = pw_[0] / s_.pipeQ;
    pmean_[0] = 1;
    drive_ = -kRho * kC * kC / s_.bowlV;
    const double d0 = std::hypot(s_.micX, s_.micZ), df = std::hypot(s_.micX, s_.micZ + 0.43);
    footK_ = kRho / (4 * kPi * df);
    footDelay_.assign(std::max(1, int(std::lround((df - d0) / kC * fs_))), 0.0f);
  }
  for (int i = 0; i < s_.shellN; ++i) {
    sw_[i] = 2 * kPi * s_.shellF[i];
    sg_[i] = 6.91 / s_.shellT60[i];
  }
  shellK_ = kRho * s_.shellRad / (4 * kPi * std::hypot(s_.micX, s_.micZ));
  // The microphone over the head: each mode by its shape, summed over the
  // head with each patch's distance and its delay at the mode's own pitch
  // (as kick.cc); the head radiates on its open side.
  const int kR = 10, kT = 24;
  std::vector<std::complex<double>> g(head_.modes());
  std::vector<float> ph(head_.modes());
  const double d0 = std::hypot(s_.micX, s_.micZ);
  for (int ir = 0; ir < kR; ++ir)
    for (int it = 0; it < kT; ++it) {
      const double r = head_.radius() * (ir + 0.5) / kR, th = 2 * kPi * (it + 0.5) / kT;
      const double dA = 2 * kPi * r * (head_.radius() / kR) / kT;
      head_.shape(r, th, ph.data());
      const double x = r * std::cos(th) - s_.micX, y = r * std::sin(th);
      const double d = std::sqrt(x * x + y * y + s_.micZ * s_.micZ);
      for (int k = 0; k < head_.modes(); ++k) {
        const double kk = 2 * kPi * head_.frequency(k) / kC;
        g[k] += double(ph[k]) * dA * std::exp(std::complex<double>(0, -kk * (d - d0))) / d;
      }
    }
  mic_.assign((head_.modes() + 15) / 16 * 16, 0.0f);
  const double k0 = kRho / (4 * kPi);  // (unbaffled: the shell's rim is a small baffle)
  for (int k = 0; k < head_.modes(); ++k) mic_[k] = float((g[k].real() < 0 ? -1 : 1) * std::abs(g[k]) * k0);
  // The contact's own sound above the head's modes: the force on the film
  // moves the air at once (rho F / (2 pi sigma d)).
  clickK_ = s_.click * 0.5 * kRho / (2 * kPi * s_.head.sigma * d0);
  static const double kClickCap = knob("PJ_HD_CLICKCAP", 2000);  // (0: the head's top, as before 2026-12-12)
  aC_ = float(std::exp(-2 * kPi * (kClickCap > 0 ? std::min(s_.head.top, kClickCap) : s_.head.top) * dt_));
}

void HandDrum::shapeAt(double r, double theta, double band, std::vector<float>& phi, double& g) {
  // The fingers across the rim (five points along the arc), or the stick's tip.
  phi.assign(head_.modes(), 0.0f);
  std::vector<float> ph(head_.modes());
  const double R = head_.radius(), rc = std::clamp(r, 0.0, 0.97) * R;
  const int n = band > 0 ? 5 : 1;
  for (int i = 0; i < n; ++i) {
    const double off = n > 1 ? band * (i - 2) / 2.0 : 0.0;
    head_.shape(rc, theta + off / std::max(rc, 1e-3), ph.data());
    for (int k = 0; k < head_.modes(); ++k) phi[k] += ph[k] / n;
  }
  double q = 0;
  for (int k = 0; k < head_.modes(); ++k) q += double(phi[k]) * phi[k];
  g = dt_ * dt_ * q;
}

void HandDrum::strike(double speed, double r, double theta, bool mute) {
  Gesture g;
  if (mute) { g.muteForce = 1; g.muteTime = 1; }
  strike(speed, r, theta, g);
}

void HandDrum::strike(double speed, double r, double theta, const Gesture& gs, int hand) {
  static const bool kHands = knob("PJ_HD_HANDS", 1) > 0;
  if (!kHands) { throwStriker(st_[0], speed, r, theta, gs); return; }
  int i = hand & 1;
  if (busy(st_[i]) && !busy(st_[i ^ 1])) i ^= 1;
  Striker& k = st_[i];
  // Fingers left on the head come off it over `fade` s, from where their lift is (no step in the
  // press or the flesh's damping).
  auto lift = [](Striker& s, double fade) {
    if (!s.mute || s.muteFade <= fade) return;
    const double lifting = std::min(1.0, s.muteLeft / s.muteFade);
    s.muteFade = fade;
    s.muteLeft = std::min(s.muteLeft, lifting * fade);
  };
  // The other hand's fingers, still on the head, leave it as this one lands (they did at once: the
  // press and the damping gone in one sample) over PJ_HD_LIFTMS.
  static const double kOther = knob("PJ_HD_LIFTMS", 10) * 1e-3;
  lift(st_[i ^ 1], kOther);
  if (busy(k)) {
    // Both down: this one's fingers come off over 4 ms, the arm takes the hand up, and the stroke is
    // thrown once it is off the head.
    lift(k, 0.004);
    k.pend = true;
    k.pSpeed = speed; k.pR = r; k.pTheta = theta; k.pG = gs;
    asleep_ = false;
    quiet_ = 0;
    return;
  }
  throwStriker(k, speed, r, theta, gs);
}

void HandDrum::throwStriker(Striker& k, double speed, double r, double theta, const Gesture& gs) {
  lastSpeed_ = std::fabs(speed);
  static const bool kVelBright = knob("PJ_HD_VELBRIGHT", 1) > 0;
  const double vShare = lastSpeed_ / std::max(0.5, s_.vmax);
  // (the same knob: every drum's and stroke's contact crack grows with the speed beside it)
  velClick_ = kVelBright ? std::pow(std::clamp(vShare / 0.45, 0.12, 2.5), 1.45) : 1.0;
  shapeAt(r, theta, s_.band * gs.band, k.phi, k.gPhi);
  k.r = r;
  k.mass = s_.mass * gs.mass;
  k.K = s_.K * gs.K;
  k.lift = s_.returnHz * gs.lift;
  clickG_ = gs.click;
  // Fingers left on the head after the blow: a closed tone's press (where the
  // hand struck), or a light touch of the fingertips at the edge.
  k.mute = gs.muteForce > 0;
  k.muteForce = s_.muteForce * gs.muteForce;
  k.muteLeft = s_.muteTime * gs.muteTime;
  k.muteDamp = s_.muteDamp * gs.muteDamp;
  head_.setDamping(std::max(gs.headDamp, muteDampMul_));
  k.muteFade = 0.03;
  k.pend = false;
  if (gs.muteR >= 0) shapeAt(gs.muteR, theta, s_.band * 0.6, k.phiMute, k.gMute);
  else { k.phiMute = k.phi; k.gMute = k.gPhi; }
  // Thrown from just over the head where it is now: the stroke meets its swing.
  k.zb = head_.height(k.phi.data()) + 2e-4;
  k.vb = -std::fabs(speed);
  k.active = true;
  k.hit = false;
  asleep_ = false;
  quiet_ = 0;
}

// The stick on the steel shell. Its place takes each ring mode by the mode's shape there: on the rim
// (the hoop over the head's edge) the modes as the head's rim drives them, all alike; on the wall below
// it (the cascara's place, half way down the shell) the lowest wall mode less and the upper ones more
// (a wall bends more than its stiffened edge; PJ_TIMBAL_SIDE: the shares there, a design). The stick
// lands with its own mass, a hard wooden contact (Hertz, 1.5) on steel.
void HandDrum::strikeShell(double speed, double m, bool side) {
  if (s_.shellN == 0) return;
  static const double kSide = knob("PJ_TIMBAL_SIDE", 1.0);
  static const double kRim[4] = {1, 1, 1, 1}, kWall[4] = {0.7, 1.0, 1.15, 1.25};
  for (int i = 0; i < 4; ++i) ss_.a[i] = side ? 1 + kSide * (kWall[i] - 1) : kRim[i];
  ss_.m = m;
  ss_.v = std::fabs(speed);
  double y = 0;
  for (int i = 0; i < s_.shellN; ++i) y += ss_.a[i] * sx_[i];
  ss_.z = y - 1e-5;  // (just short of it: the stroke meets the shell as it rings)
  ss_.active = true;
  ss_.hit = false;
  asleep_ = false;
  quiet_ = 0;
}

void HandDrum::damp(double r, double theta, double force, double hold) {
  static const double kMass = knob("PJ_TIMBAL_DAMPMASS", 0.1), kDampK = knob("PJ_TIMBAL_DAMPFLESH", 400);
  static const double kSpeed = knob("PJ_TIMBAL_DAMPV", 0.12);
  // (the fingers reach over the hoop: the shell's ring, which carries a rimshot's tail, damped there too)
  static const double kRim = knob("PJ_TIMBAL_DAMPRIM", 80);
  rimC_ = s_.shellN > 0 ? kRim : 0;
  Gesture g;
  g.mass = kMass / s_.mass;
  g.K = 1e6 / s_.K;  // (flesh, not the stick)
  g.lift = 0.5;
  g.muteForce = force / s_.muteForce;
  g.muteTime = hold / s_.muteTime;
  g.muteDamp = kDampK / s_.muteDamp;
  g.muteR = r;
  g.click = 0.1;
  strike(kSpeed, r, theta, g, 1);
}

void HandDrum::reset() {
  rimC_ = 0;
  ss_.active = false;
  ss_.lastF = 0;
  muteDampMul_ = 1.0;
  head_.setDamping(1.0);
  head_.reset();
  for (Striker& k : st_) {
    k.active = k.pend = k.hit = k.mute = false;
    k.zb = 1; k.vb = 0;
    k.lastF = 0;
  }
  for (int n = 0; n < 4; ++n) pp_[n] = pv_[n] = sx_[n] = sv_[n] = 0;
  pbar1_ = 0;
  prev_ = hpC_ = lastC_ = 0;
  clickG_ = 1;
  lastSpeed_ = 0.45 * std::max(0.5, s_.vmax);
  velClick_ = 1.0;
  footPrev_ = shellPrev_ = 0;
  std::fill(footDelay_.begin(), footDelay_.end(), 0.0f);
  footPos_ = 0;
  quiet_ = 0;
  asleep_ = true;
}

float HandDrum::sample() {
  if (asleep_) return 0;
  // The hands (or sticks) against the head: heights upward, the striker above.
  float F = 0;
  for (Striker& k : st_) {
    if (k.pend && !busy(k)) throwStriker(k, k.pSpeed, k.pR, k.pTheta, k.pG);  // (off the head: the waiting stroke)
    if (!k.active) continue;
    float Fk = 0;
    const double h = head_.height(k.phi.data()), vh = head_.speed(k.phi.data());
    // Implicit against the head's own give (as hihat.cc's stick): the dent x
    // with x + G F(x) = what the next sample would bring without the force,
    // G the head's and the striker's give per unit force in one sample.
    const double free = (h - k.zb) + dt_ * (vh - k.vb), G = k.gPhi + dt_ * dt_ / k.mass;
    if (free > 0) {
      const double lossF = std::max(0.0, 1 + s_.loss * (vh - k.vb));
      double lo = 0, hi = free;
      for (int it = 0; it < 30; ++it) {
        const double x = 0.5 * (lo + hi);
        if (x + G * k.K * fastPow(x, s_.alpha) * lossF > free) hi = x; else lo = x;
      }
      Fk = float(k.K * fastPow(0.5 * (lo + hi), s_.alpha) * lossF);
      if (!k.hit) k.hitAt = 0;
      k.hit = true;
    }
    double Fb = Fk;
    // (the fingers lift over their last 30 ms, the press and the flesh's damping alike: let go at once, the
    // press's release knocked the head, a closed conga 9 dB up again 0.16 s in)
    const double lifting = k.mute ? std::min(1.0, k.muteLeft / k.muteFade) : 0.0;
    // (PJ_HD_HOLD: the fingers press only once the hand has struck, and then hold it on the head: the hand
    // damped to the head's motion there (PJ_HD_HOLDHZ, a critically damped settling), so it neither
    // rebounds and is pulled back down for a second blow (~45 ms later at velocity 90, 22 N) nor is the
    // throw sped up by the press (which gave the soft closed tones a floor). 0: as before. On: velocity 127
    // 30-70 ms after the blow 13 dB quieter (the second blow gone), the levels within 0.3 dB from velocity 20 up.)
    static const bool kHold = knob("PJ_HD_HOLD", 1) > 0;
    static const double kHoldW = 2 * kPi * knob("PJ_HD_HOLDHZ", 60);
    if (k.mute && kHold && !k.hit) {
      if ((k.muteLeft -= dt_) <= 0) k.mute = false;  // (the press waits for the blow; its time runs)
    } else if (k.mute) {
      Fb -= k.muteForce * lifting;  // the fingers pressed on
      if (kHold && k.hitAt > 2e-3) Fb -= 2 * k.mass * kHoldW * (k.vb - vh) * lifting;  // (held to the head)
      if ((k.muteLeft -= dt_) <= 0) k.mute = false;
    } else if (k.hit) {
      // The arm takes it back up, towards 5 cm over the head.
      const double w = 2 * kPi * k.lift;
      Fb -= k.mass * w * w * (k.zb - (h + 0.05)) + 2 * k.mass * w * k.vb;
    }
    k.vb += Fb / k.mass * dt_;
    k.zb += k.vb * dt_;
    if (Fk > 0) head_.push(k.phi.data(), -Fk);
    // Fingers left on the head: once the blow is over (2 ms), they damp what
    // moves under them (the flesh, a damper to the arm), the force implicit
    // too: the head's speed there cannot be pushed past zero.
    if (k.mute && k.hit && (k.hitAt += dt_) > 2e-3) {
      const double vm = head_.speed(k.phiMute.data());
      // (they come to rest on it over PJ_HD_LANDMS: all the damping in one sample stopped the head dead there, a lone
      // sample of a click as loud as the slap, until 2026-12-26)
      static const double kLand = std::max(knob("PJ_HD_LANDMS", 3) * 1e-3, 1e-5);
      const double land = std::min(1.0, (k.hitAt - 2e-3) / kLand);
      const double c = k.muteDamp * lifting * land * land * land, fd = -c * vm / (1 + c * k.gMute * fs_);
      head_.push(k.phiMute.data(), float(fd));
    }
    if (!k.mute && k.hit && h - k.zb < -3e-3 && k.vb > 0) k.active = false;
    k.lastF = Fk;
    F += Fk;
  }
  // The rim carries a share of a stroke near the edge into the steel shell: by where this stroke landed
  // (PJ_TIMBAL_RIMAT, 1; 0: the drum's nominal place for every stroke, as before).
  double shellOut = 0, Fs = 0;
  if (s_.shellN > 0) {
    static const bool kAt = knob("PJ_TIMBAL_RIMAT", 1) > 0;
    auto edge = [](double r) { return std::clamp((r - 0.6) / 0.4, 0.0, 1.0); };
    double Fr = 0;
    if (kAt) {
      for (const Striker& k : st_) Fr += k.lastF * edge(k.r);
    } else {
      Fr = F * edge(s_.where);
    }
    Fr *= s_.rimShare;
    // The stick on the shell (strikeShell): its contact solved in four steps a sample (steel is stiff).
    // (the damping hand on the rim, while it is down, lifting with it)
    double cRim = 0;
    if (rimC_ > 0) {
      const Striker& k = st_[1];
      if (k.mute && k.hit) cRim = rimC_ * std::min(1.0, k.muteLeft / k.muteFade);
      else if (!k.active || !k.mute) rimC_ = 0;
    }
    double vRim = 0;
    for (int i = 0; i < s_.shellN; ++i) vRim += sv_[i];
    const int nSub = ss_.active ? 4 : 1;
    const double h = dt_ / nSub;
    static const double kK = knob("PJ_TIMBAL_SHELLK", 2e9);
    for (int q = 0; q < nSub; ++q) {
      double Fc = 0;
      if (ss_.active) {
        double y = 0, vy = 0;
        for (int i = 0; i < s_.shellN; ++i) { y += ss_.a[i] * sx_[i]; vy += ss_.a[i] * sv_[i]; }
        const double pen = ss_.z - y;
        if (pen > 0) {
          Fc = kK * pen * std::sqrt(pen) * std::max(0.0, 1 + 0.4 * (ss_.v - vy));
          ss_.hit = true;
        }
        ss_.v -= Fc / ss_.m * h;
        ss_.z += ss_.v * h;
        if (ss_.hit && Fc == 0 && ss_.v < vy) ss_.active = false;  // (bounced off: the stick goes up)
      }
      for (int i = 0; i < s_.shellN; ++i) {
        const double acc = -sw_[i] * sw_[i] * sx_[i] - 2 * sg_[i] * sv_[i] + (Fr + ss_.a[i] * Fc - cRim * vRim) / s_.shellMass;
        sv_[i] += acc * h;
        sx_[i] += sv_[i] * h;
      }
      Fs += Fc / nSub;
    }
    double a = 0;
    for (int i = 0; i < s_.shellN; ++i) a += sv_[i];
    shellOut = shellK_ * (a - shellPrev_) * fs_;
    shellPrev_ = a;
    ss_.lastF = float(Fs);
  }
  // The pipe's pressure at the head pushes it (as the air in a shell does).
  double U = 0;
  if (np_ > 0) {
    double p = 0;
    for (int n = 0; n < np_; ++n) p += pp_[n];
    float* f = head_.force();
    const float* vol = head_.volume();
    for (int k = 0, m = head_.modes(); k < m; ++k) f[k] += float(p) * vol[k];
  }
  head_.step();
  // The pipe's modes, driven by the volume the head sweeps per second (U,
  // exact from the modes' speeds): p'' + g p' + w^2 p = D U', as the first
  // order pair p' = r + D U, r' = -g p' - w^2 p (no differencing).
  double footOut = 0;
  if (np_ > 0) {
    const float *v = head_.v(), *vol = head_.volume();
    for (int k = 0, m = head_.modes(); k < m; ++k) U += double(vol[k]) * v[k];
    double pbar = 0;
    for (int n = 0; n < np_; ++n) {
      const double dp = pv_[n] + drive_ * U;
      pp_[n] += dt_ * dp;
      pv_[n] += dt_ * (-pg_[n] * dp - pw_[n] * pw_[n] * pp_[n]);
      pbar += pmean_[n] * pp_[n];
    }
    // Out of the foot: what the head draws in, less what the air in the pipe
    // took by its springiness.
    const double A = kPi * s_.head.radius * s_.head.radius, L = s_.pipeL + 0.6 * s_.footA;
    const double Uout = s_.bowlV > 0 ? -U - s_.bowlV / (kRho * kC * kC) * (pbar - pbar1_) * fs_
                                     : -U + A * L / (kRho * kC * kC) * (pbar - pbar1_) * fs_;
    pbar1_ = pbar;
    const double s = footK_ * Uout;
    const float y = float((s - footPrev_) * fs_);
    footPrev_ = s;
    footOut = footDelay_[footPos_];
    footDelay_[footPos_] = y;
    footPos_ = (footPos_ + 1) % int(footDelay_.size());
  }
  // The head, at the microphone.
  float sh = 0;
  const float* v = head_.v();
  for (int k = 0, m = head_.modes(); k < m; ++k) sh += mic_[k] * v[k];
  const float yHead = (sh - prev_) * float(fs_);
  prev_ = sh;
  // (with the stick's blow on the steel: the shell's higher modes, above the four, PJ_TIMBAL_SHELLCLICK)
  static const float kShellClick = float(knob("PJ_TIMBAL_SHELLCLICK", 0.03));
  const float Fall = F + kShellClick * ss_.lastF;
  hpC_ = aC_ * (hpC_ + Fall - lastC_);
  lastC_ = Fall;
  const float out = float(s_.gain * (yHead + footOut + shellOut + clickK_ * clickG_ * velClick_ * hpC_));
  if (!std::isfinite(out)) {  // (said at the first and the hundredth, as Voice's)
    if (++notFinite_ == 1 || notFinite_ == 100)
      std::fprintf(stderr, "a hand drum's model ran out of numbers: set still (%ld by now)\n", notFinite_);
    reset();
    return 0;
  }
  if (std::fabs(out) < 1e-6f && !st_[0].active && !st_[1].active && !st_[0].pend && !st_[1].pend && !ss_.active) {
    if (++quiet_ > int(0.3 * fs_)) asleep_ = true;
  } else {
    quiet_ = 0;
  }
  return out;
}

HandDrumModel::HandDrumModel(const Instrument& inst) : Tube(inst), kind_(kindOf(inst)) {
  drums_.emplace_back(new HandDrum(inst.fs, handSpec(kind_, true)));
  if (kind_ != 3) drums_.emplace_back(new HandDrum(inst.fs, handSpec(kind_, false)));
}

void HandDrumModel::resetAir() {
  Tube::resetAir();
  for (auto& d : drums_) d->reset();
  last_ = 0;
  side_.clear();
}

const float* HandDrumModel::takeSide(int n) {
  static const bool kStereo = knob("PJ_HD_STEREO", 1) > 0;
  if (!kStereo || kind_ == 3) return nullptr;
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

float HandDrumModel::sample() {
  static const float g = float(knob("PJ_HD_OUT", 1.0 / 8));
  static const bool kStereo = knob("PJ_HD_STEREO", 1) > 0;
  const float d0 = drums_[0]->sample();
  const float d1 = kind_ != 3 ? drums_[1]->sample() : 0.0f;
  last_ = g * (d0 + d1);
  if (kStereo && kind_ != 3) side_.push_back(g * float(outScale()) * 0.25f * (d0 - d1));
  return finish(last_);
}

HandDrumPlayer::HandDrumPlayer(HandDrumModel& m) : Performer(m), m_(m) {}

void HandDrumPlayer::setMute(double x) {
  static const bool kMute = knob("PJ_HD_MUTE", 1) > 0;
  if (!kMute) return;
  const double mul = 1.0 + 3.5 * std::clamp(x, 0.0, 1.0);
  m_.drum(0).setMuteDamp(mul);
  if (m_.kind() != 3) m_.drum(1).setMuteDamp(mul);
}

double HandDrumPlayer::ur() {
  return rng_.unit();
}

void HandDrumPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  if (m_.kind() == 3) { darbukaStroke(midi, velocity); return; }
  // Which drum, and how: General MIDI's keys; others alternate high and low.
  int drum = midi % 2 ? 1 : 0;
  bool mute = false;
  switch (m_.kind()) {
    case 0:  // 62 mute hi, 63 open hi, 64 low
      if (midi >= 62 && midi <= 64) { drum = midi == 64; mute = midi == 62; }
      break;
    case 1:  // 60 hi, 61 low
      if (midi == 60 || midi == 61) drum = midi == 61;
      break;
    default:  // 65 high, 66 low
      if (midi == 65 || midi == 66) drum = midi == 66;
      break;
  }
  HandDrum& d = m_.drum(drum);
  // Velocity ~ speed^1.25 (General MIDI's ~30 dB from 16 to 127); each stroke
  // a little elsewhere, a little harder or softer.
  static const double ex = knob("PJ_HD_VEXP", 1.25);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  const double speed = d.spec().vmax * fastPow(v, ex) * (0.75 + 0.5 * std::clamp(dyn_, 0.0, 1.0)) * (1 + 0.04 * (ur() - 0.5));
  // The stroke as played this time (a stick on the timbal: only its place).
  // The hand lands a little elsewhere each time, more open or more closed; on
  // open tones the fingertips sometimes stay a moment at the edge (a touch
  // of damping), and now and then the hand drops further in, heavier, and is
  // lifted at once: a rebound off the head, a bigger, rounder sound (more
  // often on accents). A closed tone presses a little harder or longer.
  // Which hand: in quick succession on one drum (under 0.25 s) the other one; after a pause the
  // lead (right) hand. Each its own side and weight.
  const double gap = now_ - lastT_[drum];
  const int hand = m_.kind() == 2 ? 0 : gap < 0.25 ? 1 - lastHand_[drum] : 0;
  const bool repeat = gap < 0.3 && std::abs(velocity - lastVel_[drum]) <= 8;
  lastT_[drum] = now_;
  lastHand_[drum] = hand;
  lastVel_[drum] = velocity;
  // Where it lands: on a bongo's small head ~1 cm either way already changes its overtones
  // (nearer the rim brighter and ringier, further in drier): +-0.1 of its radius there, +-0.04
  // on a conga's. The left hand a little further in.
  static const double kSpread = knob("PJ_HD_SPREAD", 1.0);  // (a factor on the place's scatter)
  const double spread = (m_.kind() == 1 ? 0.2 : 0.08) * kSpread;
  const double rHand = d.spec().where - (hand ? 0.04 : 0.0);
  double r = rHand + spread * (ur() - 0.5);
  // The player's ear (PJ_HD_AIM): where the hand lands moves the stroke's level, further in louder (the head's
  // modes larger there; measured, 120 strokes at velocity 100, the level against the place: bongo 29 dB, conga
  // 21-26 dB per radius), the bongo's +-0.1 alone +-3 dB. A player hears that and plays for the sound: the
  // stroke's speed takes back PJ_HD_AIM of the place's level (its scatter; a conga's rebound stroke's deeper
  // place PJ_HD_REBOUNDW of that, all of it). aimDr: what is taken back (a share of the radius), aimW its weight.
  double aimDr = r - rHand, aimW = 1;
  const double th = -kPi / 2 + (hand ? -0.35 : 0.35) + 0.4 * (ur() - 0.5);
  HandDrum::Gesture g;
  // Two strokes in a row on a drum, written the same: rarely played the same. The one off the
  // beat (-play: the song's clock) becomes the lighter partner, further in and drier, now and
  // then a heel's muted thud (heel-toe, the martillo's motion); the accent stays open.
  bool partner = false;
  double partnerSpeed = 1;
  if (repeat && m_.kind() != 2) {
    const SongClock& clk = SongClock::get();
    if (clk.valid && clk.playing) {
      const double f = clk.beat - std::floor(clk.beat);
      const bool onBeat = f < 0.08 || f > 0.92;
      if (!onBeat) {
        partner = true;
        partnerSpeed = 0.7 + 0.15 * ur();
      }
    }
  }
  // Two more strokes of the hands (research/hand_drums.md):
  //   - the slap: the fingers, loose, whipped onto the head just inside the rim, light and hard
  //     (bone under little flesh), narrow, lifted at once, while the base of the hand lands on
  //     the rim a moment and chokes the low modes: a high crack, the drum's own pitch held under;
  //   - the bass tone: the flat palm near the middle, heavy, soft and wide, lifted at once: the
  //     deep fundamental, few overtones.
  // General MIDI has no keys for them: in -play the player chooses them as a conguero would, an
  // accent on two or four (the tumbao's slap) mostly on the high drum, a soft stroke on one or
  // three on a conga now and then a bass tone. Measured (velocity 100, the first 30 ms): the slap's
  // centroid 780-1000 Hz against the open tone's 230-540, 8-14 % of it over 1.5 kHz against ~1 %;
  // the conga's bass tone darker than its open tone, nothing over 1.5 kHz; on a bongo the palm
  // gives no bass tone (brighter, if anything): not played there. (PJ_HD_STROKE: 1 every stroke a slap, 2 a bass tone, 0 none:
  // for tests.)
  enum { kTone, kSlap, kBass } stroke = kTone;
  const int slapAsked = std::exchange(slapNext_, 0);
  if (m_.kind() != 2) {
    static const double kForce = knob("PJ_HD_STROKE", -1);
    const double mean = velMean_[drum];
    velMean_[drum] += 0.15 * (velocity - velMean_[drum]);
    const SongClock& clk = SongClock::get();
    if (kForce >= 0) {
      if (!mute) stroke = kForce == 1 ? kSlap : kForce == 2 ? kBass : kTone;
    } else if (clk.valid && clk.playing) {
      const double b = clk.beat - 4 * std::floor(clk.beat / 4);  // (in the bar, 0 .. 4)
      const int on = int(std::floor(b + 0.08)) % 4;
      const bool onBeat = std::fabs(b - std::round(b)) < 0.08;
      if (m_.kind() == 0 && midi == 62) {
        // Key 62 (Mute High Conga): a hard 62 on 2 or 4 (or above the median) is a slap. Hard against 62's own
        // strokes (the velocity here is the kit's, scaled: a file's 105 may arrive as 60), not against the
        // drum's mean, which the open tones on 63 pull up so that a slap never stood out (the panel, 2026-12-11:
        // latin100's 62 at 105 on 2 played a closed tone, its centroid ~420 Hz): 8 over its mean, or on 2 or 4 at
        // 2 over it (a part all at one velocity stays closed tones).
        const double m62 = mute62Mean_ < 0 ? velocity : mute62Mean_;
        mute62Mean_ = m62 + 0.2 * (velocity - m62);
        if (velocity >= m62 + 8 || (onBeat && (on == 1 || on == 3) && velocity >= m62 + 2) || slapAsked > 0) {
          stroke = kSlap;
          mute = false;
        }
      } else if (!mute) {
        const bool accent = slapAsked >= 0 && (velocity >= mean + 12 || velocity >= 105);
        const bool soft = velocity <= mean - 10;
        const double slapP = (m_.kind() == 0 ? 0.6 : 0.35) * (drum == 0 ? 1.0 : 0.4);
        if (accent && onBeat && (on == 1 || on == 3) && ur() < slapP) stroke = kSlap;
        else if (m_.kind() == 0 && soft && onBeat && (on == 0 || on == 2) && ur() < 0.4) stroke = kBass;  // (not on a bongo: its small head has no bass tone under the palm)
      }
    }
  }
  // Arabic and Middle Eastern (src/iqa.h): no tumbao. The low strokes are dums (the palm near the
  // middle, a bass tone; on a bongo's small head the fingers further in), the high ones teks (the
  // fingers at the rim, thin and ringing; an accented tek of the cycle now and then a sakka, the
  // slap), what falls between the cycle's strokes a light ka (the other hand's ring finger, at the
  // rim, softer). The file's muted conga stays muted.
  const Iqa& iq = iqaPiece();
  bool tek = false, ka = false;
  if (m_.kind() != 2 && iq.on && !mute && knob("PJ_HD_STROKE", -1) < 0) {
    stroke = kTone;
    const SongClock& clk = SongClock::get();
    const Iqa::Role role = clk.valid && clk.playing ? iq.at(clk.beat) : Iqa::kNone;
    // (bongos beside congas: their low drum is a high voice, as the cycle's reader counts it, and no second dum. PJ_BONGO_HIGH 0: a dum)
    static const bool kHigh = knob("PJ_BONGO_HIGH", 1) > 0;
    const bool dum = drum == 1 && role != Iqa::kTek && !(kHigh && m_.kind() == 1 && iq.congas);
    partner = false;
    partnerSpeed = 1;
    if (dum && role != Iqa::kBetween) {
      if (m_.kind() == 0) stroke = kBass;
      else {
        r -= 0.22 + 0.08 * ur();
        if (kHigh) aimDr = r - rHand, aimW = 0.5;  // (the louder head nearer the middle taken back)
      }
    } else if (role == Iqa::kBetween && !(velocity >= 105 && velocity >= velMean_[drum] + 12)) {
      ka = true;
    } else if (role == Iqa::kTek && velocity >= velMean_[drum] - 6 && ur() < 0.2) {
      stroke = kSlap;
    } else if (drum == 0 || role == Iqa::kTek) {
      tek = true;
    }
    if (tek || ka) {
      r = std::min(0.93, d.spec().where + 0.12 + 0.05 * ur());
      partnerSpeed = ka ? 2.0 + 0.15 * ur() : 3.2;
    }
  }
  // (the darbuka plays its own strokes, darbukaStroke: it does not come here)
  if (tek || ka) {
    g.band = 0.6;
    g.K = 1.7;
    g.mass = (ka ? 0.7 : 1.0) * (0.9 + 0.2 * ur());
    g.lift = 1.8;
  } else if (m_.kind() != 2 && stroke != kTone) {
    if (stroke == kSlap) {
      r = 0.93 + 0.03 * ur();
      g.mass = 0.12 * (0.9 + 0.2 * ur());
      g.K = 14.0;
      g.band = 0.35;
      g.lift = 2.0;  // (the fingertips snap off: a short, hard contact)
      // (4.5: a slap stands a little over the open tone, as measured on 2026-12-11 (v127 peak 2.4 against the tone's
      // 1.5), its first 30 ms centred at 812 Hz; 180, from 2026-12-12, put it 40 dB over the tone on a conga and
      // 80 dB over on a bongo, an explosion in every tumbao)
      static const double kSlapClick = knob("PJ_HD_SLAPCLICK", 4.5);
      // (a bongo's x1.5 (PJ_BONGO_SLAP): its slap 6 dB under its 2026-12-11 level without it, at it with this)
      static const double kBongoSlap = knob("PJ_BONGO_SLAP", 1.5);
      g.click = kSlapClick * (m_.kind() == 1 ? kBongoSlap : 1.0) * (0.8 + 0.4 * ur());  // (the crack: the cupped fingers' air squeezed out)
      partnerSpeed *= 1.1;
    } else {
      r = 0.08 + 0.12 * ur();
      g.mass = 2.6 * (0.9 + 0.2 * ur());
      g.K = 0.45;
      g.band = 2.2;
      g.lift = 1.8;
      partnerSpeed *= 0.9;
    }
  } else if (m_.kind() != 2) {
    static const double kRebound = knob("PJ_HD_REBOUND", 1.0);  // (a factor on the rebound stroke's chance)
    const double open = ur();  // 0 closed, cupped fingers .. 1 a flat open hand
    g.band = 0.6 + 0.8 * open;
    g.K = 1.5 - 0.8 * open;
    g.mass = 0.85 + 0.3 * ur();
    g.lift = 0.8 + 0.5 * ur();
    if (hand) g.mass *= 0.92;  // (the weaker hand)
    if (mute) {
      // (PJ_CONGA_MUTE_DEAD=1, OrchestraReview Drums #4: firmer, longer closed-conga mute brings
      // the 451 Hz partial T60 under 0.08 s; 0: prior closed-tone press.)
      static const bool kDeadMute = knob("PJ_CONGA_MUTE_DEAD", 1) > 0;
      const double fMul = (kDeadMute && m_.kind() == 0) ? 1.35 : 1.0;
      const double tMul = (kDeadMute && m_.kind() == 0) ? 1.25 : 1.0;
      const double dMul = (kDeadMute && m_.kind() == 0) ? 1.50 : 1.0;
      // (every closed tone's fingers lie across the whole head: asked by the force, over 1.5, it fell to a third of them
      // at random until 2026-12-20, lens review T9a28dffe)
      static const double kClosed = knob("PJ_CONGA_CLOSEDDAMP", 4);
      if (kDeadMute && m_.kind() == 0) g.headDamp = kClosed;
      g.muteForce = (0.6 + 0.8 * ur()) * fMul;
      g.muteTime = (0.6 + 0.7 * ur()) * tMul;
      g.muteDamp = (0.7 + 0.6 * ur()) * dMul;
      // (the closed tone's fingers lie in across the head, a quarter of its radius in from where the hand landed,
      // where the head's fundamental moves: at the stroke's own place by the rim they barely damped it, the closed
      // tone 2.9 dB under the open at 0.1 s; now 13. PJ_HD_MUTEIN: how far in, 0: where the hand landed)
      static const double kIn = knob("PJ_HD_MUTEIN", 0.25);
      if (kIn > 0) g.muteR = std::max(0.2, d.spec().where - kIn * (0.9 + 0.2 * ur()));
    } else if (partner && ur() < 0.35) {  // the heel: the hand's base dropped in, left a moment
      r = d.spec().where - 0.35 - 0.1 * ur();
      g.mass *= 1.8;
      g.K *= 0.6;
      g.band *= 1.4;
      g.muteForce = 0.4 + 0.3 * ur();
      g.muteTime = 0.2 + 0.2 * ur();
      g.muteDamp = 0.6 + 0.4 * ur();
      g.muteR = std::max(0.2, r);
      aimDr = r - rHand, aimW = 0.5;  // (half: its own press on the head takes the rest)
    } else if (partner) {  // a lighter tone, further in: drier
      r -= 0.08 + 0.08 * ur();
      aimDr = r - rHand;  // (both places' louder head taken back, as a rebound's: the partner's speed was made up for by it, as loud as the accent, until 2026-12-20)
    } else if (m_.kind() == 0 && ur() < (0.12 + 0.25 * v) * kRebound) {  // a rebound stroke into the head (conga)
      r = d.spec().where - 0.15 - 0.15 * ur();
      aimDr = r - rHand;
      // (how much of a rebound stroke's deeper place is taken back: on a conga all of it (PJ_HD_REBOUNDW, 1;
      // the owner, 2026-12-05: "perhaps 2 db better than 3 db"), so it stands +1.8 dB (high) and +2.2 (low) over
      // the other open tones, where at 0.5 it stood +4.1 and +4.6; on a bongo half (+1.1, +2.1 already))
      static const double kRebW = knob("PJ_HD_REBOUNDW", 1.0);
      aimW = m_.kind() == 0 ? kRebW : 0.5;
      g.mass *= 1.6 + 0.6 * ur();
      g.K *= 0.7;
      g.band *= 1.3;
      g.lift *= 1.6;
    } else if (ur() < 0.25) {  // fingertips left at the edge a moment
      g.muteForce = 0.15 + 0.2 * ur();
      g.muteTime = 0.15 + 0.35 * ur();
      g.muteDamp = 0.15 + 0.3 * ur();
      g.muteR = 0.92 + 0.04 * ur();
    }
  } else if (mute) {
    g.muteForce = 3.0; g.muteTime = 2.0; g.muteDamp = 6.0; g.muteR = 0.65; g.headDamp = 14;
  }
  // The timbalero's own strokes (PJ_TIMBAL_STROKES): the rimshot, the stick on the head by the rim and on
  // the rim at once (its share of the stick's mass on the steel, PJ_TIMBAL_RIMM kg); the cascara, the stick
  // on the shell's wall alone (PJ_TIMBAL_CASM kg, at PJ_TIMBAL_CASV of the stroke's speed: the pattern
  // is played lighter than a head stroke and the wall rings back harder than the head).
  if (m_.kind() == 2) {
    static const double kRimM = knob("PJ_TIMBAL_RIMM", 0.012), kCasM = knob("PJ_TIMBAL_CASM", 0.008);
    static const double kCasV = knob("PJ_TIMBAL_CASV", 0.65);
    // (a soft stroke on the steel is a wrist's flick, a loud one the arm's: the speed by velocity a
    // little steeper than on the head, PJ_TIMBAL_SHELLVX, equal at velocity 100. With it a shell
    // stroke's range from velocity 16 to 127 is near the head's ~30 dB, not 20)
    static const double kShellVx = knob("PJ_TIMBAL_SHELLVX", 0.45);
    const double shellV = speed * fastPow(v / (100.0 / 127), kShellVx);
    const TimbalStroke ts = timbalStroke(drum, velocity);
    static const bool kLog = knob("PJ_TIMBAL_LOG", 0) > 0;
    if (kLog) std::fprintf(stderr, "timbale %.2f key %d v%d: %s\n", SongClock::get().beat, midi, velocity, ts == kTRim ? "rimshot" : ts == kTCascara ? "cascara" : "head");
    // (the damping hand's check after a head stroke: half a beat on (at least 0.18 s), if nothing has
    // followed on either drum by then)
    if (ts != kTCascara) {
      ++dHeads_;
      const SongClock& clk = SongClock::get();
      const double bl = clk.valid ? clk.beatLen : 0.5;
      static const double kTest = knob("PJ_TIMBAL_DAMPTEST", 0);  // (s: every head stroke damped so long after, for tests)
      dAt_ = now_ + (kTest > 0 ? kTest : std::max(0.5 * bl, 0.18));
      dDrum_ = drum;
      dStrokeBeat_ = clk.beat;
      dScore_ = ts == kTRim ? 1.0 : velocity >= velMean_[0] + 8 ? 0.85 : 0.45;
    } else {
      dAt_ = -1;
    }
    switch (ts) {
      case kTRim:
        r = 0.9 + 0.04 * tRng_.unit();
        d.strikeShell(shellV, kRimM, false);
        break;
      case kTCascara:
        d.strikeShell(shellV * kCasV * (1 + 0.04 * (tRng_.unit() - 0.5)), kCasM, true);
        return;
      default:
        break;
    }
  }
  if (tight_ > 0) {  // (the fingers stay on the skin a little longer: shorter, a little higher)
    g.muteForce = std::max(g.muteForce, 0.25 + 1.0 * tight_);
    g.muteTime = std::max(g.muteTime, 0.2 + 1.2 * tight_);
    g.muteDamp = std::max(g.muteDamp, 0.25 + 1.0 * tight_);
    tight_ = 0;
  }
  const double kAim = handDrumAim();
  if (kAim > 0 && !(tek || ka) && stroke == kTone && m_.kind() != 2) {
    // (dB a radius, by the level against the speed: 1.33 dB a dB of speed, velocity 16 .. 127 ~30 dB)
    const double perR = m_.kind() == 1 ? 29.0 : 23.5;
    partnerSpeed *= std::pow(10.0, kAim * aimW * perR * aimDr / 1.33 / 20);
  }
  if ((m_.kind() == 1 || m_.kind() == 2) && stroke != kSlap) g.click *= (0.2 + 2.5 * v * v);  // (the tone's crack; a slap's own click is its own)
  // (PJ_HD_VELBRIGHT=1, OrchestraReview Drums #2: monotonic >2 kHz velocity brightness on bongos &
  // timbales via velocity-dependent contact stiffness K (0.55x at v24 -> 1.85x at v127) and footprint
  // band (1.15x -> 0.78x), shortening contact duration at higher velocities; 0 restores prior.)
  static const bool kHdVelBright = knob("PJ_HD_VELBRIGHT", 1) > 0;
  if (kHdVelBright && (m_.kind() == 1 || m_.kind() == 2)) {
    const double uv = std::clamp((v - 0.18) / 0.82, 0.0, 1.0);
    g.K *= 0.55 + 1.30 * uv * uv;
    g.band *= 1.15 - 0.37 * uv;
  }
  static const bool kLogHd = knob("PJ_HD_LOG", 0) > 0;
  if (kLogHd) std::fprintf(stderr, "handdrum %.3f key %d v%d r %.3f mass %.3f K %.3f band %.3f speed %.3f mute %.2f\n", now_, midi, velocity, r, g.mass, g.K, g.band, speed * partnerSpeed, g.muteForce);
  d.strike(speed * partnerSpeed, r, th, g, hand);
}

// Which stroke the timbalero plays for the file's note (-play: the song's clock). PJ_HD_STROKE 3: every
// stroke a rimshot, 4 the cascara (for tests). PJ_TIMBAL_STROKES=0: the head alone, as before.
//   - The cascara (in a Cuban piece, cubanPiece; PJ_TIMBAL_CASCARA 1: in any): while the part keeps time
//     (in its last four beats 4 to 14 strokes, none under 0.11 s apart, three in four of them within 12
//     of their median velocity, and so for three beats at least) the pattern is played on the shell, its
//     accents too; it stays there while the part goes on so (3 or more strokes in four beats, none under
//     0.09 s apart: a fill's sixteenths go back to the heads; a rest of a beat and a half ends it). A
//     stroke 20 over the pattern's median is the head's.
//   - The rimshot: an accent (12 over the recent mean, or 108 and over) on a beat, outside the cascara,
//     that stands out (6 over every stroke of the last four beats, or after a rest of a beat and a half),
//     at a chance of 0.6 on the high drum and 0.35 on the low.
HandDrumPlayer::TimbalStroke HandDrumPlayer::timbalStroke(int drum, int velocity) {
  static const double kForce = knob("PJ_HD_STROKE", -1);
  if (kForce == 3) return kTRim;
  if (kForce == 4) return kTCascara;
  static const bool kOn = knob("PJ_TIMBAL_STROKES", 1) > 0;
  const SongClock& clk = SongClock::get();
  if (!kOn || !clk.valid || !clk.playing) return kTHead;
  const double b = clk.beat, mean = velMean_[0];
  velMean_[0] += 0.15 * (velocity - velMean_[0]);
  tBeat_[tN_ % kTHist] = b;
  tAt_[tN_ % kTHist] = now_;
  tVel_[tN_ % kTHist] = velocity;
  ++tN_;
  int n = 0, vel[kTHist], before = 0;
  double first = b, minGap = 1e9;
  const double rest = tN_ > 1 ? b - tBeat_[(tN_ - 2) % kTHist] : 1e9;
  for (int i = 1; i <= std::min(tN_, kTHist); ++i) {
    const int k = (tN_ - i) % kTHist;
    if (b - tBeat_[k] > 4.0) break;
    vel[n++] = tVel_[k];
    if (i > 1) before = std::max(before, tVel_[k]);
    first = tBeat_[k];
    if (i > 1) minGap = std::min(minGap, tAt_[(k + 1) % kTHist] - tAt_[k]);
  }
  std::sort(vel, vel + n);
  const int median = n > 0 ? vel[n / 2] : velocity;
  int near = 0;
  for (int i = 0; i < n; ++i) near += std::abs(vel[i] - median) <= 12;
  static const double kCasc = knob("PJ_TIMBAL_CASCARA", -1);  // (1: in any piece; 0: never; -1: a Cuban piece's)
  if (kCasc == 0 || (kCasc < 0 && !cubanPiece()) || rest >= 1.5) cascara_ = false;
  else if (cascara_) cascara_ = n >= 3 && minGap >= 0.09;
  else cascara_ = n >= 4 && n <= 14 && minGap >= 0.11 && 4 * near >= 3 * n && b - first >= 3.0;
  if (cascara_ && velocity < median + 20) return kTCascara;
  // (an accent that stands out of what the part has just played, or a hit after a rest: not a pattern's
  // own accents, which come round every bar)
  const bool accent = (velocity >= mean + 12 || velocity >= 108) && (velocity >= before + 6 || rest >= 1.5);
  const bool onBeat = std::fabs(b - std::round(b)) < 0.08;
  if (accent && onBeat && tRng_.unit() < (drum == 0 ? 0.6 : 0.35)) return kTRim;
  return kTHead;
}

// The darbuka's strokes (research/darbuka.md). The right hand: the dum, the fingers flat a third of the way
// out, heavy, soft and lifted at once (the neck's air and the head's (0,1)); the tek, the ring
// finger's tip on the rim's edge, light and hard (the (1,1) up, the low left out). The left, resting
// over the rim: the ka, the tek's lighter answer. The sakka: the cupped palm pressed into the middle, a
// choked crack. Keys: 61 and 64 a dum, 60 and 63 a tek (or, between the cycle's strokes, a ka), 62 a ka, 65 a
// sakka. In quick succession the high strokes alternate the hands; under 0.14 s they lose speed.
void HandDrumPlayer::darbukaStroke(int midi, int velocity) {
  HandDrum& d = m_.drum(0);
  static const double ex = knob("PJ_HD_VEXP", 1.25);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  const double speed = d.spec().vmax * fastPow(v, ex) * (0.75 + 0.5 * std::clamp(dyn_, 0.0, 1.0)) * (1 + 0.04 * (ur() - 0.5));
  const int side = midi == 61 || midi == 64 ? 1 : 0;
  const Iqa& iq = iqaPiece();
  const SongClock& clk = SongClock::get();
  const Iqa::Role role = iq.on && clk.valid && clk.playing ? iq.at(clk.beat) : Iqa::kNone;
  const double mean = velMean_[side];
  velMean_[side] += 0.15 * (velocity - velMean_[side]);
  const double gap = now_ - lastT_[side], any = now_ - lastAny_;
  const int hand = gap < 0.25 ? 1 - lastHand_[side] : 0;
  lastT_[side] = lastAny_ = now_;
  lastHand_[side] = hand;
  lastVel_[side] = velocity;
  enum { kDum, kTek, kKa, kSakka } stroke = side ? kDum : kTek;
  const bool strong = role == Iqa::kTek || velocity >= mean + 12;
  if (midi == 62 && !(iq.tek62 && strong)) stroke = kKa;
  else if (midi == 65) stroke = kSakka;
  else if (!side && hand) stroke = kKa;
  else if (!side && role == Iqa::kBetween && !(velocity >= 105 && velocity >= mean + 12)) stroke = kKa;
  else if (!side && role == Iqa::kTek && velocity >= mean + 8 && ur() < 0.25) stroke = kSakka;
  static const double kDumMass = knob("PJ_DARB_DUMMASS", 3), kDumK = knob("PJ_DARB_DUMK", 0.04);
  static const double kTekK = knob("PJ_DARB_TEKK", 200), kTekV = knob("PJ_DARB_TEKV", 2.7), kTekM = knob("PJ_DARB_TEKM", 0.025);
  static const double kDumLift = knob("PJ_DARB_DUMLIFT", 0.45), kDumV = knob("PJ_DARB_DUMV", 1.25);
  const double roll = any < 0.14 && stroke != kDum ? 0.6 + 0.4 * std::clamp((any - 0.07) / 0.07, 0.0, 1.0) : 1.0;
  HandDrum::Gesture g;
  double r = 0, th = -kPi / 2 + 0.3 * (ur() - 0.5), k = 1;
  switch (stroke) {
    case kDum:
      r = 0.34 + 0.1 * ur();
      g.mass = kDumMass * (0.9 + 0.2 * ur());
      g.K = kDumK;
      g.band = 2.4;
      g.lift = kDumLift;
      g.click = 0.05;
      k = kDumV;
      break;
    case kTek:
      r = 0.95 + 0.02 * ur();
      th += 0.5;
      g.mass = kTekM * (0.9 + 0.2 * ur());
      g.K = kTekK;
      g.band = 0.15;
      g.lift = 1.6;
      g.click = 1.2;
      k = kTekV;
      break;
    case kKa:
      r = 0.92 + 0.03 * ur();
      th -= 1.9;  // (the other side: the left hand over the rim)
      g.mass = 0.8 * kTekM * (0.9 + 0.2 * ur());
      g.K = 0.6 * kTekK;
      g.band = 0.15;
      g.lift = 1.6;
      g.click = 1.8;
      k = kTekV * (hand || midi == 62 ? 0.55 : 0.45);
      break;
    case kSakka:
      r = 0.96 + 0.02 * ur();
      g.mass = 0.022;
      g.K = 350.0;
      g.band = 0.14;
      g.lift = 1.6;
      // (the crack: the click 0.7 (PJ_DARB_SAKCLICK): alone, its 2026-12-11 level at every velocity (v40/80/127 peaks
      // 0.72/1.69/3.02 against 0.62/1.6/3.09), its first 50 ms at 4.5 kHz against the tek's 3.9: brighter, not
      // louder. 35, from 2026-12-12 under the click's new 2 kHz corner, overdrove the head to a sample peak of 57,
      // 4 still 12 dB over; 2026-12-13)
      static const double kSakClick = knob("PJ_DARB_SAKCLICK", 0.7);
      g.click = kSakClick * (0.8 + 0.4 * ur());
      g.muteForce = 0.08; g.muteTime = 0.4; g.muteDamp = 0.08; g.muteR = 0.65;  // (beside the blow: the two not on one spot)
      k = 2.7;
      break;
  }
  if (tight_ > 0) {
    g.muteForce = std::max(g.muteForce, 0.25 + 1.0 * tight_);
    g.muteTime = std::max(g.muteTime, 0.2 + 1.2 * tight_);
    g.muteDamp = std::max(g.muteDamp, 0.06 + 0.14 * tight_);
    g.muteR = r < 0.6 ? 0.62 : 0.5;  // (beside the blow: two implicit forces on one spot of so light a head blow up)
    tight_ = 0;
  }
  d.strike(speed * k * roll, r, th, g, stroke == kKa ? 1 : 0);  // (the ka the left hand, the rest the right)
}

// The timbalero's damping hand (PJ_TIMBAL_DAMP, on; 0: none). At the check half a beat after a head stroke
// with nothing played since (a rest), the free hand may come down on the ringing head. Which: the stroke's
// own call (a rimshot 1, an accent 0.85, another 0.45), more where the rest falls at a phrase's end (over a
// bar line, x1.3; every fourth bar's, x1.6). How often: the piece's habit, a share of head strokes drawn once
// between PJ_TIMBAL_DAMPMIN and PJ_TIMBAL_DAMPMAX (5 % .. 30 %, the owner's), PJ_TIMBAL_DAMPSHARE to fix it;
// the eagerness rises while the share is under the habit and falls over it, and never past the maximum.
void HandDrumPlayer::dampCheck() {
  static const bool kOn = knob("PJ_TIMBAL_DAMP", 1) > 0;
  static const double kMin = knob("PJ_TIMBAL_DAMPMIN", 0.05), kMax = knob("PJ_TIMBAL_DAMPMAX", 0.30);
  static const double kShare = knob("PJ_TIMBAL_DAMPSHARE", -1);
  static const bool kLog = knob("PJ_TIMBAL_LOG", 0) > 0;
  dAt_ = -1;
  const SongClock& clk = SongClock::get();
  static const double kTest = knob("PJ_TIMBAL_DAMPTEST", 0);
  if (kTest > 0) {
    ++dDamped_;
    m_.drum(dDrum_).damp(0.5, -kPi / 2 - 0.25, 3, 0.5);
    return;
  }
  if (!kOn || m_.kind() != 2 || !clk.valid || !clk.playing) return;
  if (dHabit_ < 0) {
    dHabit_ = kShare >= 0 ? kShare : kMin + (kMax - kMin) * dRng_.unit();
    dEager_ = 3.3 * dHabit_;  // (a plain stroke before a rest then near the habit's own chance)
  }
  const double share = dHeads_ > 0 ? double(dDamped_) / dHeads_ : 0;
  double score = dScore_;
  const double b0 = dStrokeBeat_, b1 = clk.beat + 0.5;  // (the rest from the stroke on, half a beat at least)
  if (std::floor(b1 / 4) > std::floor(b0 / 4 + 1e-6)) score *= std::floor(b1 / 16) > std::floor(b0 / 16 + 1e-6) ? 1.6 : 1.3;
  const bool want = dRng_.unit() < std::min(1.0, score * dEager_ * 0.5);
  if (share < dHabit_) dEager_ = std::min(dEager_ * 1.06, 8.0);
  else dEager_ = std::max(dEager_ * 0.94, 0.1);
  const double cap = dHeads_ >= 10 ? std::min(kMax, 1.6 * dHabit_) : kMax;  // (not far over the habit)
  if (!want || double(dDamped_ + 1) / std::max(dHeads_, 1) > cap) return;
  ++dDamped_;
  // (the fingers and palm flat a little in from the middle of the stick's side, pressing 2-4 N, held until the
  // next stroke lifts them, or half a second)
  m_.drum(dDrum_).damp(0.45 + 0.15 * dRng_.unit(), -kPi / 2 - 0.4 + 0.3 * dRng_.unit(), 2 + 2 * dRng_.unit(), 0.5);
  if (kLog) std::fprintf(stderr, "timbale %.2f damped (drum %d; %d of %d head strokes, habit %.2f)\n", clk.beat, dDrum_, dDamped_, dHeads_, dHabit_);
}

void HandDrumPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  // Elbow / palm glissando on conga, bongo and darbuka (PJ_HD_BEND=1; 0: fixed tuning): pitch wheel
  // (+-200 c) plus aftertouch/pressure (up to +250 c upward palm press) bends the head tension live.
  static const bool kBend = knob("PJ_HD_BEND", 1) > 0;
  for (int i = 0; i < n; i += kBlock) {
    if (dAt_ >= 0 && now_ + i / fs_ >= dAt_) dampCheck();  // (in the block it falls in)
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    if (kBend && m_.kind() != 2) {
      const double cents = std::clamp(bendCents() * roll_ + 250.0 * std::max(0.0, breathCtl_), -600.0, 600.0);
      const double want = std::exp2(cents / 1200.0);
      if (std::fabs(want - bendRatio_) > 1e-4) {
        bendRatio_ = want;
        m_.drum(0).setPitch(want);
        if (m_.kind() != 3) m_.drum(1).setPitch(want);
      }
    }
    m_.process(out + i, m);
  }
  now_ += n / fs_;
  blowing_ = !(m_.drum(0).asleep() && m_.drum(1).asleep());
}

}  // namespace pajupilli
