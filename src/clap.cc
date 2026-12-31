#include "clap.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "instrument.h"
#include "knob.h"
#include "vmath.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
}

bool handClap(const Instrument& inst) { return std::strcmp(inst.name, "hand-clap") == 0; }

ClapModel::ClapModel(const Instrument& inst, uint64_t seed, int people) : Tube(inst), rng_(seed), asked_(people) {
  gain_ = knob("PJ_CLAP_GAIN", 10.0);  // (by its peak: ~0.6 at velocity 100; a clap is short, its loudness over a second low)
  hits_.reserve(32);
  hgain_ = knob("PJ_CLAP_HGAIN", 0.04);
  if (knob("PJ_CLAP_HANDS", 1) != 0) {
    // Three people: flat and angled, palm on palm, cupped (their pockets' pitches about 1.5, 1.0
    // and 0.7 kHz, then x PJ_CLAP_PITCH: the measured hand shapes' 0.5 .. 1.6 kHz, research/pop_drums.md C.3).
    const int n = std::clamp(people > 0 ? people : int(knob("PJ_CLAP_PEOPLE", 3)), 1, kMaxPeople);
    for (int i = 0; i < n; ++i) {
      Person h;
      const double cup = n == 1 ? 0.5 : (i + 0.3 * un()) / (n - 1.0);  // 0 flat .. 1 cupped
      const double c = std::clamp(cup, 0.0, 1.0);
      h.palm = (55 + 15 * ur()) * 1e-4;
      h.rim = 0.28 + 0.06 * ur();
      h.pocket = (12 + 43 * c) * 1e-6 * (0.9 + 0.2 * ur());
      h.leak = (1.5 + 0.5 * c) * 1e-4 * (0.85 + 0.3 * ur());
      h.neck = 0.012 + 0.006 * ur();
      h.mass = 0.25 + 0.15 * ur();
      h.stiff = 7e6 * (0.7 + 0.6 * ur());
      h.Q = 3 + 2.5 * ur();
      h.fleshHz = 120 + 110 * ur();   // (the palms and the forearms' flesh)
      h.fleshQ = 4 + 3 * ur();
      h.boneHz = 450 + 450 * ur();    // (the fingers, the hands' bones)
      h.boneQ = 5 + 3 * ur();
      h.habit = n == 1 ? 0 : 2.0 * i / (n - 1.0) - 1 + 0.3 * un();
      h.pan = n == 1 ? 0 : 0.7 * (i / (n - 1.0) - 0.5);
      people_.push_back(h);
    }
    // (who is early and who cupped are not tied: the habits shuffled)
    for (int i = n - 1; i > 0; --i) std::swap(people_[i].habit, people_[int(ur() * (i + 1)) % (i + 1)].habit);
  }
}

double ClapModel::ur() {
  return rng_.unit();
}

double ClapModel::un() {  // about normal: the sum of four uniforms
  return (ur() + ur() + ur() + ur() - 2) * 1.7320508;
}

void ClapModel::clap(double speed, double angle, double tight, double gather) {
  if (!people_.empty()) {
    static const double kTight = knob("PJ_CLAP_TIGHT", 0.0025), kLoose = knob("PJ_CLAP_LOOSE", 0.012);
    static const double kPair = knob("PJ_CLAP_PAIR", 0.4), kAngle = knob("PJ_CLAP_ANGLE", 0.45), kSecond = knob("PJ_CLAP_SECOND", 0.1);
    if (angle < 0) angle = sinceClap_ < long(kPair * fs_) ? kSecond : kAngle;
    // A clap straight after another (under 150 ms): the hands have hardly parted. Less way to gather
    // speed, the pocket not formed again (smaller: a higher pitch), less roll from one end to the other.
    const double part = std::clamp((sinceClap_ / fs_ - 0.030) / 0.120, 0.0, 1.0);
    speed *= 0.35 + 0.65 * part;
    sinceClap_ = 0;
    // When each lands: their habit and the moment's chance, by how together they are; the first on the note.
    const double sigma = kLoose + (kTight - kLoose) * std::clamp(tight, 0.0, 1.0);
    double at[kMaxPeople], first = 1e9;
    const int n = int(people_.size());
    for (int i = 0; i < n; ++i) first = std::min(first, at[i] = sigma * (0.7 * people_[i].habit + 0.7 * un()));
    int loudest = 0;
    if (gather > 0) {
      for (int i = 1; i < n; ++i) loudest = at[i] > at[loudest] ? i : loudest;
      const double last = at[loudest], reach = std::max(0.0, gather - 0.0015);  // (1.5 ms: the hands' way until they meet)
      const double fit = std::min(1.0, reach / std::max(1e-6, last - first));    // (spread wider than that: drawn in, not cut off)
      for (int i = 0; i < n; ++i) at[i] = std::max(0.0, reach - fit * (last - at[i]));
      first = 0;
    }
    for (int i = 0; i < n; ++i) {
      Person& h = people_[i];
      const double a = std::clamp(angle + 0.12 * un(), 0.0, 1.0);
      const bool ringing = h.on;
      if (ringing) say(h, true);
      h.wait = int((at[i] - first) * fs_);
      h.t = 0;
      h.v = -speed * (i == loudest ? 1.0 : (gather > 0 ? 0.55 : 0.8) + 0.2 * ur());
      // (the last stretch only: the hands are let go a moment before they meet)
      h.x = std::clamp(-h.v * 0.0015, 0.3e-3, 6e-3);
      h.tilt = (0.4e-3 + 4.6e-3 * a) * (0.8 + 0.4 * ur()) * (0.4 + 0.6 * part);
      // (the owner, 2026-11-29: "there should be some more highs, too perhaps 30 % higher Hz": the
      // pockets smaller by the pitch's square, the hiss's band up with them)
      static const double kPitch = knob("PJ_CLAP_PITCH", 1.3);
      h.V0 = h.pocket * (1.15 - 0.55 * a) * (0.95 + 0.1 * ur()) * (0.6 + 0.4 * part) / (kPitch * kPitch);   // angled: the fingers on the palm, a small pocket
      h.Al = h.leak * (0.9 + 0.5 * a) * (0.9 + 0.2 * ur());
      // (the air already leaving as fast as the hands close: no start to hear)
      // (A pocket still ringing from the clap before keeps its ring.)
      if (!ringing) h.p = h.n1 = h.n2 = h.t1 = h.t2 = h.b1 = h.b2 = 0;
      h.on = true;
      h.Fprev = 0;
      h.pmax = h.pmin = 0;
      h.v0 = -h.v;
      h.U = -h.palm * h.v;
      h.Uprev = 0;
      h.Vprev = -1;
      h.ng = std::tan(kPi * std::min(kPitch * (2500 + 3000 * ur()), 0.4 * fs_) / fs_);
      static const double kRing = knob("PJ_CLAP_RING", 1.0);  // (how long the hands ring: x their Q; 0.3: hardly)
      h.tg = std::tan(kPi * h.fleshHz * (0.94 + 0.12 * ur()) / fs_);
      h.tk = 1 / std::max(0.7, h.fleshQ * kRing);
      h.bg = std::tan(kPi * h.boneHz * (0.94 + 0.12 * ur()) / fs_);
      h.bk = 1 / std::max(0.7, h.boneQ * kRing);
    }
    return;
  }
  static const int kPeople = int(knob("PJ_CLAP_PEOPLE", 4));
  const int people = asked_ > 0 ? asked_ : kPeople;  // (a band's one clapper stays one)
  static const double spread = knob("PJ_CLAP_SPREAD", 0.020);
  const double fs = fs_;
  // (Hits long done make room.)
  hits_.erase(std::remove_if(hits_.begin(), hits_.end(), [](const Hit& h) { return !h.on; }), hits_.end());
  for (int p = 0; p < people; ++p) {
    // Each person: their own hands (the cavity's pitch, how well damped),
    // how hard (the first is the loudest), when (spread over ~20 ms), where.
    const double cup = ur();                                  // 0 flat .. 1 cupped
    const double f = 2200 * fastPow(0.33, cup) * (1 + 0.06 * un());  // 2.2 kHz flat .. 0.75 kHz cupped
    const double Q = 3 + 3 * ur();
    const double v = speed * (p == 0 ? 1.0 : 0.55 + 0.4 * ur());
    const int at = p == 0 ? 0 : int(spread * fs * ur());
    const double pan = 0.8 * (ur() - 0.5);
    // Two contacts: the fingers (weaker, the cavity not yet shut), then the
    // palms 1-3 ms later.
    for (int c = 0; c < 2; ++c) {
      Hit h;
      h.on = true;
      h.wait = at + (c == 0 ? 0 : int((0.001 + 0.002 * ur()) * fs));
      // The squeeze: the hands closing the last few mm at v (0.5 .. 1.5 ms;
      // a faster clap is quicker).
      const double tau = std::clamp(1.2e-3 * std::sqrt(1.5 / std::max(v, 0.2)), 0.4e-3, 2.0e-3) * (0.8 + 0.4 * ur());
      h.len = std::max(4, int(tau * fs));
      // The volume pushed out: ~ the speed (the cavity's few cm^3 in the
      // closing time); its pressure at the listener ~ its rate.
      h.amp = v * (c == 0 ? 0.35 + 0.3 * ur() : 1.0) / tau;
      const double fc = f * (c == 0 ? 1.25 : 1.0);        // (the fingers' pocket a little smaller)
      h.g = std::tan(kPi * std::min(fc, 0.45 * fs) / fs);
      h.k = 1 / Q;
      // The hiss: the air jetting out of the gaps (2 - 6 kHz, broad).
      const double fn = 2500 + 3000 * ur();
      h.ng = std::tan(kPi * fn / fs);
      h.nk = 1.4;
      h.noise = 0.5 + 0.4 * ur();
      // The palms' thud: 100 - 300 Hz, gone in a few ms (the soft tissue).
      const double ft = 100 + 200 * ur();
      h.thudW = 2 * kPi * ft / fs;
      h.thudR = std::exp(-1 / (0.004 * fs));
      h.thud = (c == 1 ? 0.25 : 0.08) * (0.6 + 0.8 * ur());
      h.pan = pan;
      hits_.push_back(h);
    }
  }
}

// (PJ_CLAP_SAY, a diagnostic: how far each pocket was squeezed, as its clap ends or the next one cuts it short)
void ClapModel::say(const Person& h, bool cut) const {
  static const bool kSay = knob("PJ_CLAP_SAY", 0) != 0;
  if (!kSay) return;
  constexpr double kP0 = 101325.0;
  std::fprintf(stderr, "  clap: person %d of %d, closing %.2f m/s, the pocket %.1f cm3, +%.2f / %.2f kPa, the air +%.1f K%s\n", int(&h - people_.data()) + 1,
               int(people_.size()), h.v0, h.V0 * 1e6, h.pmax * 1e-3, h.pmin * 1e-3, 293 * (std::pow((kP0 + h.pmax) / kP0, 0.4 / 1.4) - 1),
               cut ? " (cut short by the next)" : "");
}

// One person's hands and the air between them, one sample (two steps of the air and the hands).
double ClapModel::hands(Person& h) {
  constexpr double kRho0 = 1.2, kP0 = 101325.0;
  // The pocket's air as it is squeezed (the owner, 2026-11-29: "the temperature of the air raises as
  // the pressure increases/volume decreases ... this can change the speed of sound and mess up things
  // perhaps in a non-linear manner"): its spring from the pressure it has (gamma P: stiffer squeezed
  // than stretched, which is the warmer air's faster sound), its density with it, and the flow through
  // the opening no faster than sound. PJ_CLAP_GAS=0: the air as at rest (small squeezes only).
  static const bool kGas = knob("PJ_CLAP_GAS", 1) != 0;
  const double Pabs = kP0 + (kGas ? h.p : 0.0);
  const double kGammaP = 1.4 * Pabs;
  const double kRho = kGas ? kRho0 * std::pow(Pabs / kP0, 1 / 1.4) : kRho0;
  static const double kHiss = knob("PJ_CLAP_HISS", 0.08), kThud = knob("PJ_CLAP_THUD", 0.1);  // (the owner, 2026-11-29: "there is quite a bit more 'bass' in a hand clap")
  const double dt = 0.5 / fs_;
  double out = 0;
  for (int sub = 0; sub < 2; ++sub) {
    // The rim's gap runs from x at the end that meets first to x + tilt at the far end.
    const double lo = h.x, hi = h.x + h.tilt;
    double open, pen;  // the mean gap where open, the mean squeeze where shut
    if (lo >= 0) { open = lo + 0.5 * h.tilt; pen = 0; }
    else if (hi <= 0) { open = 0; pen = -(lo + 0.5 * h.tilt); }
    else { open = hi * hi / (2 * h.tilt); pen = lo * lo / (2 * h.tilt); }
    const double A = std::min(h.Al + h.rim * open, 80e-4);
    const double V = std::max(h.V0 + h.palm * open - 0.5 * h.palm * pen, 0.3 * h.V0);
    const double dV = h.Vprev < 0 ? h.palm * h.v : (V - h.Vprev) / dt;
    h.Vprev = V;
    // The air: the flow out through the opening (its inertia, the jet's loss, the tissue's), then the pocket's pressure.
    const double L = h.neck + 0.6 * std::sqrt(A);
    const double M = kRho * L / A;
    const double R = M * std::sqrt(kGammaP * A / (V * kRho * L)) / h.Q + 0.5 * kRho * std::fabs(h.U) / (A * A);
    h.U = (h.U + dt * h.p / M) / (1 + dt * R / M);
    if (kGas) {  // (choked: the jet at the speed of sound of the pocket's air)
      const double cs = std::sqrt(kGammaP / kRho);
      h.U = std::clamp(h.U, -A * cs, A * cs);
    }
    h.p = std::clamp(h.p + dt * kGammaP / V * (-dV - h.U), -0.6 * kP0, 2.0 * kP0);
    h.pmax = std::max(h.pmax, h.p);
    h.pmin = std::min(h.pmin, h.p);
    // The hands: the tissue where they meet (stiffening, and losing most of what it takes), the air's
    // push, the arms holding them shut afterwards.
    double F = 0;
    if (pen > 0) F = std::max(0.0, h.stiff * pen * std::sqrt(pen) * (1 - 4.0 * h.v));
    h.v += dt * (F + h.p * h.palm - (pen > 0 ? 8.0 : 0.0)) / h.mass;
    if (pen > 0 && h.v > 0) h.v *= 1 - dt * 3000;  // (they do not bounce apart)
    h.x += dt * h.v;
    // The sound at a metre: the flow's rate; the jet's hiss (its dynamic pressure on the opening); the thud.
    // (Of the flow, only what the pocket's air gives by being squeezed: the rest is the air the
    // closing hands push aside, which the air filling in behind them takes back.)
    const double q = h.U + dV;
    const double src = kRho0 / (4 * kPi) * (q - h.Uprev) / dt;
    h.Uprev = q;
    const double u = h.U / A;
    const double w = un() * 0.5 * kRho * u * u * std::sqrt(A) * kHiss;
    const double b1 = 1 / (1 + h.ng * (h.ng + 1.4)), b2 = h.ng * b1, b3 = h.ng * b2;
    const double u3 = w - h.n2, u1 = b1 * h.n1 + b2 * u3, u2 = h.n2 + b2 * h.n1 + b3 * u3;
    h.n1 = 2 * u1 - h.n1;
    h.n2 = 2 * u2 - h.n2;
    const double dF = (F - h.Fprev) * kThud;
    h.Fprev = F;
    // The hands themselves ring a little after they meet (the owner, 2026-11-29: "the hands will
    // resonate a bit making the sound longer even if it is without reflections"): the palms'
    // flesh, low, and the fingers and bones, higher and weaker; both set going by the contact's force.
    const double c1 = 1 / (1 + h.tg * (h.tg + h.tk)), c2 = h.tg * c1, c3 = h.tg * c2;
    const double q3 = dF - h.t2, q1 = c1 * h.t1 + c2 * q3, q2 = h.t2 + c2 * h.t1 + c3 * q3;
    h.t1 = 2 * q1 - h.t1;
    h.t2 = 2 * q2 - h.t2;
    const double e1 = 1 / (1 + h.bg * (h.bg + h.bk)), e2 = h.bg * e1, e3 = h.bg * e2;
    const double r3 = dF - h.b2, r1 = e1 * h.b1 + e2 * r3, r2 = h.b2 + e2 * h.b1 + e3 * r3;
    h.b1 = 2 * r1 - h.b1;
    h.b2 = 2 * r2 - h.b2;
    out += 0.5 * (src + u1 * 1.4 + q1 * h.tk + 0.5 * r1 * h.bk);
  }
  if (++h.t > int(0.16 * fs_)) {
    h.on = false;
    say(h, false);
  }
  // (the last 10 ms faded: the hands part again without a sound)
  const int left = int(0.16 * fs_) - h.t, fade = int(0.01 * fs_);
  return left < fade ? out * left / fade : out;
}

float ClapModel::sample() {
  double y = 0, s = 0;
  if (sinceClap_ < (1 << 30)) ++sinceClap_;
  for (Person& h : people_) {
    if (!h.on) continue;
    if (h.wait > 0) { --h.wait; continue; }
    const double o = hgain_ * hands(h);
    y += o;
    s += o * h.pan;
  }
  for (Hit& h : hits_) {
    if (!h.on) continue;
    if (h.wait > 0) { --h.wait; continue; }
    // The squeeze: a half-sine of volume flow out of the cavity, into the
    // resonator (its band-pass: the neck's flow).
    double in = 0;
    if (h.t < h.len) {
      in = h.amp * std::sin(kPi * (h.t + 0.5) / h.len);
      // The hiss, while the air rushes out.
    }
    const double a1 = 1 / (1 + h.g * (h.g + h.k)), a2 = h.g * a1, a3 = h.g * a2;
    const double v3 = in - h.ic2, v1 = a1 * h.ic1 + a2 * v3, v2 = h.ic2 + a2 * h.ic1 + a3 * v3;
    h.ic1 = 2 * v1 - h.ic1;
    h.ic2 = 2 * v2 - h.ic2;
    const double flow = v1 * h.k;  // (the band-pass, unit gain at its peak)
    // The sound: the flow's rate (a small source in the open: p ~ dq/dt).
    double out = (flow - h.prev) * 1e-3;
    h.prev = flow;
    if (h.t < 2 * h.len) {
      const double env = std::sin(kPi * std::min(1.0, (h.t + 0.5) / (2.0 * h.len)));
      const double w = un() * env * h.noise * h.amp * 5e-5;
      const double b1 = 1 / (1 + h.ng * (h.ng + h.nk)), b2 = h.ng * b1, b3 = h.ng * b2;
      const double u3 = w - h.n2, u1 = b1 * h.n1 + b2 * u3, u2 = h.n2 + b2 * h.n1 + b3 * u3;
      h.n1 = 2 * u1 - h.n1;
      h.n2 = 2 * u2 - h.n2;
      out += u1 * h.nk;
    }
    // The thud: a decaying sine set going by the squeeze.
    if (h.t == 0) h.tim += h.thud * h.amp * 1e-4;
    {
      const double c = std::cos(h.thudW) * h.thudR, sn = std::sin(h.thudW) * h.thudR;
      const double re = h.tre * c - h.tim * sn, im = h.tre * sn + h.tim * c;
      h.tre = re;
      h.tim = im;
      out += im;
    }
    ++h.t;
    if (h.t > 3 * h.len + int(0.06 * fs_)) h.on = false;
    y += out;
    s += out * h.pan;
  }
  const float g = float(gain_);
  last_ = g * float(y);
  sd_ = g * float(s);
  side_.push_back(float(outScale()) * sd_);
  return finish(last_);
}

bool ClapModel::asleep() const {
  for (const Person& h : people_)
    if (h.on) return false;
  for (const Hit& h : hits_)
    if (h.on) return false;
  return true;
}

void ClapModel::resetAir() {
  Tube::resetAir();
  hits_.clear();
  for (Person& h : people_) {
    h.on = false;
    h.p = h.U = h.Uprev = h.Fprev = 0;
    h.n1 = h.n2 = h.t1 = h.t2 = h.b1 = h.b2 = 0;
  }
  sinceClap_ = 1 << 30;
  last_ = sd_ = 0;
  side_.clear();
}

const float* ClapModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

ClapPlayer::ClapPlayer(ClapModel& m) : Performer(m), m_(m) {}

double ClapPlayer::speed(int velocity, double dynamics) {
  // The hands' closing speed: ~ velocity^1.4 (the clap's level ~ its speed
  // over the squeeze's time, ~ speed^1.5: about General MIDI's 30 dB, 16 to 127).
  static const double top = knob("PJ_CLAP_VMAX", 3.0), ex = knob("PJ_CLAP_VEXP", 1.4);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return top * fastPow(v, ex) * (0.75 + 0.5 * std::clamp(dynamics, 0.0, 1.0));
}

void ClapPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  // Struck hard, the group is together; softly, laid back (velocity 40 .. 110). PJ_CLAP_FEEL (0 .. 1) sets it outright.
  static const double kFeel = knob("PJ_CLAP_FEEL", -1);
  const double tight = kFeel >= 0 ? kFeel : std::clamp((velocity - 40) / 70.0, 0.0, 1.0);
  m_.clap(speed(velocity, dyn_), midi == 38 ? 0.75 : midi == 40 ? 0.08 : -1.0, lead_ > 0 && kFeel < 0 ? tight_ : tight, lead_);
  lead_ = 0;
}

void ClapPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    m_.process(out + i, m);
  }
  blowing_ = !m_.asleep();
}

}  // namespace pajupilli
