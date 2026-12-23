#include "shaker.h"
#include "iqa.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "instrument.h"
#include "knob.h"
#include "songclock.h"
#include "tambplan.h"
#include "vmath.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;

Shaker::Type typeOf(const Instrument& inst) {
  if (std::strcmp(inst.name, "shaker") == 0) return Shaker::Type::kShaker;
  if (std::strcmp(inst.name, "cabasa") == 0) return Shaker::Type::kCabasa;
  if (std::strcmp(inst.name, "tambourine") == 0) return Shaker::Type::kTambourine;
  if (std::strcmp(inst.name, "jingle-bell") == 0) return Shaker::Type::kJingleBell;
  if (std::strcmp(inst.name, "caxixi") == 0) return Shaker::Type::kCaxixi;
  return Shaker::Type::kMaracas;
}
}  // namespace

// Each kind's own seed (Rng mixes it). The maracas', shaker's, tambourine's and jingle bell's are
// the numbers they had (as calibrated and heard: the same particles); the cabasa and the caxixi
// had the shaker's (their seeds came from the length of the name), now their own.
static uint32_t shakerSeed(Shaker::Type t) {
  switch (t) {
    case Shaker::Type::kShaker: return 47527;
    case Shaker::Type::kCabasa: return 47528;
    case Shaker::Type::kCaxixi: return 47529;
    case Shaker::Type::kTambourine: return 79203;
    case Shaker::Type::kJingleBell: return 87122;
    default: return 55446;  // (the maracas)
  }
}

bool shakerInstrument(const Instrument& inst) {
  for (const char* n : {"maracas", "shaker", "cabasa", "tambourine", "jingle-bell", "caxixi"})
    if (std::strcmp(inst.name, n) == 0) return true;
  return false;
}

float Shaker::ur() { return 0.5f * (rng_.uniform() + 1); }

float Shaker::un() { return (ur() + ur() + ur() + ur() - 2.0f) * 1.7320508f; }

// A resonance by its frequency and its ring time (T60, s).
void Shaker::addMode(std::vector<Mode>& v, double hz, double t60, double gain) {
  Mode m;
  const double r = std::exp(-6.9078 / (t60 * fs_)), w = 2 * kPi * hz / fs_;
  m.pr = float(r * std::cos(w));
  m.pi = float(r * std::sin(w));
  m.g = float(gain);
  m.hz = float(hz);
  v.push_back(m);
}

// An impulse into modes [from, from + n), each by a random share (where on
// the body the hit lands).
void Shaker::excite(std::vector<Mode>& v, int from, int n, float J) {
  for (int k = from; k < from + n; ++k) v[k].re += J * (0.5f + 0.5f * ur());
}

// The tambourine's head struck at `place` (0 the rim, 1 the centre): the
// centre sounds its lowest mode, toward the rim the higher ones; `slap` the
// skin's click to the body. PJ_TAMB_HEAD its level.
void Shaker::exciteHead(float J, double place, float slap) {
  static const float kHead = float(knob("PJ_TAMB_HEAD", 10.0));
  J *= kHead;
  for (int k = 0; k < headBody_; ++k) {
    const float w = k == 0 ? float(0.3 + 0.7 * place) : float(1 - 0.5 * place);
    head_[k].re += J * w * (0.7f + 0.6f * ur());
  }
  for (int k = headBody_; k < int(head_.size()); ++k) head_[k].re += J * slap * (0.5f + ur()) * (ur() < 0.5f ? -1 : 1);
}

// A jingle disc (a bell) struck at a random place on its rim: each of its
// modes (two, three, four nodal diameters: its first three) driven by its
// shape there, |cos m phi|: every collision a different mix of the same ring
// (a fourth mode, the tambourine's highest: five diameters). A hard meeting is
// brief and reaches the high modes; a gentle one, longer, only the low ones.
void Shaker::exciteRim(std::vector<Mode>& v, int from, int n, float J, float speed) {
  const float phi = float(2 * M_PI) * ur();
  const float fc = hard_ > 0 ? hardHz_ * fastPow(std::max(std::fabs(speed), 0.05f), hard_) : 0;
  for (int i = 0; i < n; ++i) {
    const int m = 2 + i;
    float w = J * 1.571f * std::fabs(std::cos(m * phi)) * (0.8f + 0.4f * ur());
    if (fc > 0) {  // (relative to the disc's main mode, its second: darker, not quieter)
      const float x = v[from + i].hz / fc, x1 = v[from + 1].hz / fc;
      w *= std::sqrt((1 + x1 * x1 * x1 * x1) / (1 + x * x * x * x));
    }
    v[from + i].re += w;
  }
}

float Shaker::ring(std::vector<Mode>& v, int from, int n) {
  float y = 0;
  for (int k = from; k < from + n; ++k) {
    Mode& m = v[k];
    const float re = m.re * m.pr - m.im * m.pi, im = m.re * m.pi + m.im * m.pr;
    m.re = re;
    m.im = im;
    y += m.g * im;
  }
  return y;
}

Shaker::Shaker(double fs, Type type, uint32_t seed) : type_(type), fs_(fs), dt_(1 / fs) {
  this->seed(seed);
  contactA_ = float(std::exp(-dt_ / 80e-6));  // a seed on a gourd (~80 us)
  scrapeA_ = float(std::pow(0.59, 48000 / fs));  // (exactly 0.59 and 0.9952 at 48 kHz, as written before)
  chokeK_ = float(std::pow(0.9952, 48000 / fs));
  auto shell = [&](int n, double mass, double e, double L, double pan) {
    Shell s;
    s.L = float(L);
    s.pan = float(pan);
    s.p.resize(n);
    for (Particle& p : s.p) {
      p.m = float(mass * (0.7 + 0.6 * ur()));
      p.e = float(std::clamp(e + 0.2 * (ur() - 0.5), 0.1, 0.9));
      p.x = float(L * ur());
    }
    shells_.push_back(s);
    return &shells_.back();
  };
  switch (type) {
    case Type::kMaracas: {
      // Two maracas, one a hand, a little apart: a gourd's broad resonances
      // (STK: 3.2 kHz, Q ~6), a low body.
      for (int h = 0; h < 2; ++h) {
        Shell* s = shell(60, 0.15e-3, 0.4, h ? 0.024 : 0.026, h ? 0.3 : -0.3);  // (the free path: the pile fills half the shell)
        const double k = h ? 1.09 : 1.0;
        addMode(s->modes, 3100 * k, 0.0045, 1.0);
        addMode(s->modes, 5200 * k, 0.0025, 0.6);
        addMode(s->modes, 950 * k, 0.006, 0.25);
      }
      gain_ = float(knob("PJ_SHAKER_GAIN", 1.0) * 1.0e4);
      break;
    }
    case Type::kShaker: {
      // A tube of grains: a longer flight, lighter and more particles, a
      // higher tube.
      Shell* s = shell(80, 0.05e-3, 0.35, 0.07, 0);
      addMode(s->modes, 4400, 0.0035, 1.0);
      addMode(s->modes, 7200, 0.0020, 0.7);
      addMode(s->modes, 1800, 0.004, 0.2);
      gain_ = float(knob("PJ_SHAKER_GAIN", 1.0) * 2.0e4);
      break;
    }
    case Type::kCaxixi: {
      // A basket of seeds with a gourd disc for a bottom (the design's numbers, no recording measured): the disc hard
      // and bright, the woven side broad, soft (a longer contact) and duller.
      Shell* s = shell(45, 0.12e-3, 0.38, 0.045, 0);
      addMode(s->modes, 2700, 0.006, 1.0);
      addMode(s->modes, 4900, 0.0035, 0.8);
      addMode(s->modes, 7900, 0.0022, 0.5);
      s->basket = int(s->modes.size());
      addMode(s->modes, 1500, 0.0030, 1.4);
      addMode(s->modes, 2900, 0.0016, 1.5);
      addMode(s->modes, 5600, 0.0010, 1.4);
      contactA_ = float(std::exp(-dt_ / 50e-6));
      basketA_ = float(std::exp(-dt_ / 110e-6));
      gain_ = float(knob("PJ_SHAKER_GAIN", 1.0) * knob("PJ_CAXIXI_GAIN", 1.0) * 1.0e4);
      break;
    }
    case Type::kCabasa: {
      // The corrugated steel cylinder: broad metal resonances (STK: one very
      // broad 3 kHz pole); and the chains' swing at the twist's end.
      addMode(metal_, 3000, 0.0012, 1.0);
      addMode(metal_, 6500, 0.0010, 0.8);
      addMode(metal_, 9500, 0.0008, 0.6);
      Shell* s = shell(14, 0.5e-3, 0.5, 0.012, 0);
      addMode(s->modes, 3200, 0.0015, 1.0);
      addMode(s->modes, 7000, 0.0010, 0.7);
      // Struck against the palm: the wooden handle and the cylinder's body,
      // the palm damping them at once (tens of ms).
      addMode(thump_, 190, 0.030, 1.0);
      addMode(thump_, 430, 0.020, 0.6);
      addMode(thump_, 950, 0.012, 0.35);
      gain_ = float(knob("PJ_SHAKER_GAIN", 1.0) * 120);
      break;
    }
    case Type::kTambourine: {
      // The frame's knock (wood, the hand on it), and six pairs of jingles,
      // each disc its own modes a few % off its neighbours'. Measured against
      // two recordings of headless tambourines (research/tambourine.md §3.1):
      // little at 3 kHz (−30 dB of the energy there), most at 6–9 kHz, and a
      // second cluster at 11–15 kHz.
      addMode(frame_, 250, 0.05, 1.0);
      addMode(frame_, 520, 0.035, 0.7);
      addMode(frame_, 1100, 0.02, 0.5);
      // The head (calf or plastic, glued on, the holding hand damping it): its
      // first two modes, heard as the pop of a fist in the centre or the thigh
      // against it (a 10-inch frame drum's (0,1), (1,1); research/tambourine.md 3.4).
      // Its body: a 10-inch membrane's first modes, (0,1) (1,1) (2,1) (0,2)
      // (3,1) at 1, 1.59, 2.14, 2.30, 2.65 times the lowest; and the skin's
      // slap, brief modes at 1-3 kHz (a hard, small striker's click on it).
      // A riqq in a Middle Eastern piece (PJ_RIQQ 1; 2: always, 0: never): a tight thin skin on an 8.5-inch
      // frame, nothing lying on it: its dum rings on (research/maqam.md, "The riqq").
      static const int kRiqq = int(knob("PJ_RIQQ", 1));
      riqq_ = kRiqq > 1 || (kRiqq > 0 && iqaPiece().on);
      static const double kDumHz = knob("PJ_RIQQ_HZ", 240), kDumT = knob("PJ_RIQQ_T60", 0.28);
      const double hk = riqq_ ? kDumHz / 230 : 1, tk = riqq_ ? kDumT / 0.07 : 1, tk2 = riqq_ ? 0.6 * tk : 1;
      addMode(head_, 230 * hk, 0.07 * tk, 1.0);
      addMode(head_, 366 * hk, 0.05 * tk2, 0.7);
      addMode(head_, 492 * hk, 0.045 * tk2, 0.55);
      addMode(head_, 529 * hk, 0.04 * tk2, 0.45);
      addMode(head_, 610 * hk, 0.035 * tk2, 0.35);
      headBody_ = int(head_.size());
      for (double hz : {1100.0, 1420.0, 1830.0, 2350.0, 2950.0}) addMode(head_, hz * (0.97 + 0.06 * ur()), 0.010, 0.5);
      hLpA_ = float(1 - std::exp(-2 * kPi * 4000 * dt_));
      static const double kLow = knob("PJ_TAMB_LOW", 0.3), kHigh = knob("PJ_TAMB_HIGH", 0.6);
      hardHz_ = float(knob("PJ_TAMB_HARDHZ", 9000));
      hard_ = float(knob("PJ_TAMB_HARD", 0.7));
      const int per = kHigh > 0 ? 4 : 3;
      // (the riqq's: five double rows of brass, heavier and lower than the tambourine's, ringing longer)
      const int pairs = riqq_ ? 10 : 6;
      const double fK = riqq_ ? knob("PJ_RIQQ_JINGLE", 0.78) : 1, rK = riqq_ ? 1.3 : 1, jK = riqq_ ? 0.7 : 1;
      for (int j = 0; j < pairs; ++j) {
        Rattler r;
        r.masses = 2;
        r.gap = float(2e-3 * (0.8 + 0.4 * ur()));
        r.m = 6e-3f;
        r.e = 0.6f;
        r.mode0 = int(rattleModes_.size());
        r.perDisc = per;
        for (int d = 0; d < 2; ++d) {
          const double k = fK * (1 + 0.12 * (ur() - 0.5));
          addMode(rattleModes_, 3200 * k, 0.30 * rK * (0.7 + 0.6 * ur()), 0.6 * kLow * jK);
          addMode(rattleModes_, 5600 * k * (1 + 0.04 * (ur() - 0.5)), 0.22 * rK * (0.7 + 0.6 * ur()), 1.0 * jK);
          addMode(rattleModes_, 8100 * k * (1 + 0.04 * (ur() - 0.5)), 0.15 * rK * (0.7 + 0.6 * ur()), 0.9 * jK);
          if (per == 4) addMode(rattleModes_, 12500 * k * (1 + 0.08 * (ur() - 0.5)), 0.10 * rK * (0.7 + 0.6 * ur()), kHigh * jK);
        }
        r.nmode = 2 * per;
        r.z[0] = -r.gap;
        r.z[1] = -r.gap;
        rat_.push_back(r);
      }
      gain_ = float(knob("PJ_SHAKER_GAIN", 1.0) * 20);
      break;
    }
    case Type::kJingleBell: {
      // Sleigh bells: a ball in each, each bell its few modes (STK: 2.5, 5.3,
      // 6.5, 8.3, 9.8 kHz). (All five since 2026-12-05, PJ_JINGLE_MODES 5; 3, the 2.5, 5.3 and 8.3 kHz, as
      // before. The two added between their neighbours in level and ring; a ball's blow drives each by the
      // bell's shape where it lands, as the three.)
      static const int kModes5 = int(knob("PJ_JINGLE_MODES", 5));
      static const double kJ65 = knob("PJ_JINGLE_G65", 0.8), kJ98 = knob("PJ_JINGLE_G98", 0.45);
      static const double kJ5Gain = knob("PJ_JINGLE_5GAIN", 0.841);  // (the five at the three's A-weighted level: they were 1.5 dB over at velocities 30-120)
      for (int j = 0; j < 10; ++j) {
        Rattler r;
        r.masses = 1;
        r.gap = float(3e-3 * (0.8 + 0.4 * ur()));
        r.m = 2e-3f;
        r.e = 0.5f;
        r.mode0 = int(rattleModes_.size());
        const double k = 1 + 0.10 * (ur() - 0.5);
        if (kModes5 >= 5) {
          addMode(rattleModes_, 2500 * k, 0.40 * (0.7 + 0.6 * ur()), 0.8);
          addMode(rattleModes_, 5300 * k, 0.30 * (0.7 + 0.6 * ur()), 1.0);
          addMode(rattleModes_, 6500 * k, 0.25 * (0.7 + 0.6 * ur()), kJ65);
          addMode(rattleModes_, 8300 * k, 0.20 * (0.7 + 0.6 * ur()), 0.6);
          addMode(rattleModes_, 9800 * k, 0.15 * (0.7 + 0.6 * ur()), kJ98);
          r.nmode = r.perDisc = 5;
        } else {
          addMode(rattleModes_, 2500 * k, 0.40 * (0.7 + 0.6 * ur()), 0.8);
          addMode(rattleModes_, 5300 * k, 0.30 * (0.7 + 0.6 * ur()), 1.0);
          addMode(rattleModes_, 8300 * k, 0.20 * (0.7 + 0.6 * ur()), 0.6);
          r.nmode = 3;
        }
        r.z[0] = -r.gap;
        rat_.push_back(r);
      }
      gain_ = float(knob("PJ_SHAKER_GAIN", 1.0) * 85 * (kModes5 >= 5 ? kJ5Gain : 1.0));
      break;
    }
  }
}

void Shaker::reset() {
  for (Shell& s : shells_) {
    for (Particle& p : s.p) { p.u = 0; p.moving = false; }
    for (Mode& m : s.modes) m.re = m.im = 0;
    for (int k = 0; k < 6; ++k) s.in[k] = s.lp[k] = 0;
    s.tick = s.tickLp = 0;
    s.moving = 0;
  }
  for (Rattler& r : rat_) {
    r.u[0] = r.u[1] = 0;
    r.z[0] = r.z[1] = -r.gap;
    r.moving = false;
  }
  // (Everything that rings or is under way: the tambourine's head and the cabasa's thump too, the
  // height shelf's state, the pending gestures, the roll, the choke; was the rattle, frame and metal
  // only, so a non-finite sample in the others reset every sample after it and stayed silent.)
  for (auto* v : {&rattleModes_, &frame_, &metal_, &head_, &thump_})
    for (Mode& m : *v) m.re = m.im = 0;
  hiLp_ = 0;
  pend_.clear();
  roll_.on = false;
  for (Gest& g : gest_) g.on = g.rolling = false;
  for (auto& w : slaps_) w.clear();
  choke_ = 0;
  twistOn_ = releasing_ = twistHeld_ = false;
  twistS_ = twistFrom_ = 0;
  side_ = prevY_ = prevS_ = 0;
  scrapeLp_ = scrapeHp_ = scrapeX_ = 0;
  asleep_ = true;
  quiet_ = 0;
}

// The hand stops: the particles fly on towards the front wall (dir +1: the
// far end, -1: the near one), the flight already under way (a MIDI note is
// the chick, not the start of the motion: research/shakers.md 3.1). A soft
// stroke throws fewer of them, spread wider. What still moves keeps a part of
// its motion.
void Shaker::throwShell(Shell& s, double speed, double dir, double spreadK, double frac) {
  const double f = frac >= 0 ? frac : std::clamp(0.2 + 0.8 * speed / 1.2, 0.2, 1.0);
  const double spreadT = spreadK * (0.004 + 0.012 * (1 - std::min(speed / 2.5, 1.0)));
  for (Particle& p : s.p) {
    if (ur() > f) continue;
    const double u = dir * speed * (0.85 + 0.3 * ur()) + 0.3 * p.u;
    // (Arrivals trail off: most land at once, the pile's last ones later.)
    const double d = std::min(double(s.L), std::fabs(u) * spreadT * 0.5 * -std::log(1e-3 + ur()));
    p.x = float(dir > 0 ? s.L - d : d);
    p.u = float(u);
    if (!p.moving) { p.moving = true; ++s.moving; }
  }
}

// A hit on the shell's wall: its main mode (the first listed) the same
// way wherever it lands, the others by their shapes there (any sign).
void Shaker::hit(Shell& s, float J) {
  const int nm = std::min(4, int(s.modes.size()));
  s.in[0] += J * (0.6f + 0.4f * ur());
  for (int k = 1; k < nm; ++k) s.in[k] += J * 0.8f * un();
}

// A caxixi's: the modes of the wall that is hit.
void Shaker::hitWall(Shell& s, float J, bool far) {
  const int from = far ? 0 : s.basket, to = far ? s.basket : int(s.modes.size());
  s.in[from] += J * (0.6f + 0.4f * ur());
  for (int k = from + 1; k < to; ++k) s.in[k] += J * 0.8f * un();
}

float Shaker::stepShell(Shell& s) {
  if (s.moving > 0) {
    const int n = int(s.p.size());
    // (The seeds roll and rub on the pile: they settle in ~0.15 s.)
    const float drag = float(1 - dt_ / 0.07);
    for (Particle& p : s.p) {
      if (!p.moving) continue;
      p.u *= drag;
      p.x += p.u * float(dt_);
      if (p.x > s.L || p.x < 0) {
        const float J = p.m * (1 + p.e) * std::fabs(p.u);
        if (s.basket > 0) hitWall(s, p.x > s.L ? J : -J, p.x > s.L);
        else hit(s, p.x > s.L ? J : -J);
        p.x = p.x > s.L ? 2 * s.L - p.x : -p.x;
        p.u = -p.u * p.e * (0.85f + 0.3f * ur());
        p.x = std::clamp(p.x, 0.0f, s.L);
      }
      if (std::fabs(p.u) < 0.03f) { p.u = 0; p.moving = false; --s.moving; }
    }
    // Particles meet each other: by chance, as many meetings as there are
    // particles moving (two of them exchange their motion, with a loss, and
    // click).
    if (s.moving > 1 && ur() < float(8000 * dt_ * s.moving / n)) {
      Particle& a = s.p[size_t(ur() * n) % n];
      Particle& b = s.p[size_t(ur() * n) % n];
      if (&a != &b && a.moving && b.moving) {
        const float um = 0.5f * (a.u + b.u), e = 0.5f;
        const float ua = um - e * (a.u - um), ub = um - e * (b.u - um);
        if (s.basket > 0) hitWall(s, 0.6f * a.m * (a.u - b.u), false);
        else hit(s, 0.6f * a.m * (a.u - b.u));
        a.u = ua;
        b.u = ub;
      }
    }
  }
  // The contact rounds each impulse.
  float y = 0;
  const int nm = std::min(6, int(s.modes.size()));
  for (int k = 0; k < nm; ++k) {
    Mode& m = s.modes[k];
    const float a = s.basket > 0 && k >= s.basket ? basketA_ : contactA_;
    s.lp[k] = a * s.lp[k] + (1 - a) * s.in[k];
    s.in[k] = 0;
    const float re = m.re * m.pr - m.im * m.pi + s.lp[k], im = m.re * m.pi + m.im * m.pr;
    m.re = re;
    m.im = im;
    y += m.g * im;
  }
  return y;
}

// The frame stops (the hand slaps it): the jingles (balls) fly on.
void Shaker::hitRattlers(double speed) {
  // A soft stroke leaves some at rest (they need more than gravity's pull to
  // leave their stops).
  // Every stroke finds them otherwise arranged: the frame held at its own
  // tilt (gravity along the pins), rocking on the blow (the pairs on one side
  // thrown harder than the other's), the discs at rest leaning on their pins
  // anywhere in their slots, some still trembling.
  const double f = std::clamp(0.25 + 0.75 * speed / 1.2, 0.25, 1.0);
  gEff_ = float(9.81 * (0.6 + 0.4 * ur()));
  const double rock = 0.6 * ur(), psi = 2 * M_PI * ur();
  throwRattlers(speed, f, rock, psi, 0.008, false, 1.0);
  if (!frame_.empty()) excite(frame_, 0, int(frame_.size()), float(0.02 * speed));
}

void Shaker::throwRattlers(double speed, double frac, double rock, double psi, double spread, bool twist, double eK) {
  const int n = int(rat_.size());
  for (int j = 0; j < n; ++j) {
    Rattler& r = rat_[j];
    if (!r.moving)
      for (int i = 0; i < r.masses; ++i) {
        r.z[i] = float(-r.gap + 0.4 * r.gap * ur());
        r.u[i] = float(0.05 * (ur() - 0.5));
      }
    if (ur() > frac) continue;
    // The kick reaches the pairs over a few ms (the frame flexing under the
    // hand), each tilted on its pin its own way: its bounce and its free
    // travel differ from stroke to stroke. A twist of the wrist throws them
    // in turn round the ring, the far side from the hand (the larger radius)
    // hardest.
    double k = 1 + rock * std::cos(2 * M_PI * j / n - psi);
    if (twist) k *= 0.45 + 0.75 * std::sin(M_PI * (j + 0.5) / n);
    const float kick = float(speed * k * (0.75 + 0.5 * ur()));
    const int d = twist ? int((j + 0.3 * ur()) / n * spread / dt_) : int(ur() * spread / dt_);
    r.kick = kick;
    r.delay = d;
    r.eS = float(r.e * eK * (0.65 + 0.6 * ur()));
    r.gapS = float(r.gap * (0.6 + 0.4 * ur()));
    r.moving = true;
  }
}

// The tambourine played by a gesture. Its parts in time: the lift (a small
// jingle as the motion begins), the stroke `lead` s later, a choke after it.
void Shaker::tambourine(const TambGesture& g) {
  static const float kTrim = float(std::exp(0.11513 * knob("PJ_TAMB_GTRIM", -7.5)));
  static const float kRiqqTrim = float(std::exp(0.11513 * knob("PJ_RIQQ_TRIM", -2.0)));
  gTrim_ = riqq_ ? kTrim * kRiqqTrim : kTrim;
  asleep_ = false;
  quiet_ = 0;
  auto at = [&](double t, int what, const TambGesture& x) {
    TPend p{tNow_ + t, what, x};
    auto it = std::upper_bound(pend_.begin(), pend_.end(), p.at, [](double a, const TPend& b) { return a < b.at; });
    pend_.insert(it, p);
  };
  if (g.drive == TambGesture::kRash) {
    // The riqq's finger roll: no attack of its own, grown out of the groove, and the next stroke ends it.
    roll_.on = true;
    roll_.rash = true;
    roll_.finger = 0;
    roll_.thumb = false;
    roll_.t0 = roll_.next = tNow_ + g.lead;
    roll_.end = tNow_ + g.lead + std::max(0.02f, g.dur);
    roll_.s0 = g.speed;
    roll_.s1 = g.speed2;
    roll_.tilt = g.tilt;
    roll_.dir = 1;
    roll_.endStroke = false;
    heightT_ = g.height;
    damp_ = g.damp;
    return;
  }
  if (g.drive == TambGesture::kShakeRoll || g.drive == TambGesture::kThumbRoll) {
    // A roll: a sustained sound, not a rhythm. It begins with an attack (a
    // shake roll: the instrument pushed upright with a stroke; a thumb roll:
    // the thumb set on the head) and goes on to its end or the key's release.
    TambGesture a = g;
    a.drive = TambGesture::kHead;
    a.striker = g.drive == TambGesture::kThumbRoll ? TambGesture::kFingertips : TambGesture::kFingers;
    a.fingers = 1;
    a.place = 0.2f;
    a.speed = g.speed * (g.drive == TambGesture::kThumbRoll ? 0.5f : 0.8f);
    a.follow = TambGesture::kRing;
    at(g.lead, 0, a);
    roll_.on = true;
    roll_.thumb = g.drive == TambGesture::kThumbRoll;
    roll_.rash = false;
    roll_.t0 = tNow_ + g.lead + 0.03;
    roll_.end = g.dur > 0 ? tNow_ + g.lead + g.dur : 1e18;
    roll_.next = roll_.t0;
    roll_.s0 = g.speed;
    roll_.s1 = g.speed2;
    roll_.tilt = g.tilt;
    roll_.dir = 1;
    roll_.endStroke = g.follow != TambGesture::kHold;
    heightT_ = g.height;
    return;
  }
  if (g.drive == TambGesture::kChoke) {
    at(g.lead, 2, g);
    return;
  }
  if (g.lift > 0 && g.lead > 0.02) {
    TambGesture l = g;
    l.speed = g.speed * 0.3f * g.lift;
    at(0, 1, l);
  }
  at(g.lead, 0, g);
  if (g.follow == TambGesture::kStop) at(g.lead + g.stopAfter, 2, g);
}

void Shaker::tambourineRollEnd() {
  if (!roll_.on) return;
  if (roll_.end > tNow_ + 0.02) roll_.end = tNow_ + 0.02;
}

// The stroke itself, now.
void Shaker::tambStroke(const TambGesture& g) {
  asleep_ = false;
  quiet_ = 0;
  // Held flat the pins stand upright: gravity draws the discs onto each other
  // and they rest together, short and dry; upright they hang free and ring.
  const double tilt = std::clamp(g.tilt + 0.06 * (ur() - 0.5), 0.0, 1.0);
  gEff_ = float(9.81 * (0.15 + 0.85 * std::cos(0.5 * M_PI * tilt)) * (0.9 + 0.2 * ur()));
  const double eK = (0.75 + 0.5 * tilt) * (g.height < 0.25 ? 0.85 : 1.0);  // (low: on the leg, damped by it)
  heightT_ = g.height;
  damp_ = g.damp;
  const double v = g.speed, psi = 2 * M_PI * ur();
  const double frac = std::clamp(0.25 + 0.75 * v / 1.2, 0.25, 1.0);
  const double dK = eK * (1 - 0.5 * g.damp);  // (the fingers on the jingles: they bounce the less)
  float headJ = 0, frameJ = 0, slap = 0.3f;
  double place = 0.5;
  switch (g.drive) {
    case TambGesture::kAgainst: {
      // The frame stops on the other hand, the thigh or the knee: every pair
      // thrown at once, hard; the leg's dull pop through the head.
      const bool leg = g.striker == TambGesture::kThigh || g.striker == TambGesture::kKnee;
      throwRattlers(1.15 * v, 1.0, 0.2 * ur(), psi, 0.0015, false, eK);
      frameJ = float(0.025 * v);
      headJ = float((leg ? 0.06 : 0.02) * v);
      place = leg ? 0.7 : 0.3;
      slap = leg ? 0.1f : 0.3f;
      break;
    }
    case TambGesture::kAir:
      // A turn in the air: the frame slows and reverses, the pairs fly on;
      // spread out a little in time, the up stroke the weaker (against the
      // arm's weight).
      throwRattlers((g.dir > 0 ? 0.85 : 0.65) * v, frac, 0.3 + 0.3 * ur(), psi + (g.dir > 0 ? 0 : M_PI), 0.010, false, eK);
      break;
    case TambGesture::kTwist:
      throwRattlers(0.95 * v, 1.0, 0.0, psi, 0.005, true, eK);
      frameJ = float(0.005 * v);
      break;
    case TambGesture::kHead: {
      // On the head: a light striker at the rim kicks the pairs nearest it
      // and hardly the head; a heavy one in the centre sounds the head and
      // throws all the pairs alike.
      static const float kK[] = {0.55f, 0.8f, 1.0f, 1.1f, 0.9f, 1.0f, 1.0f};
      static const float kH[] = {0.004f, 0.012f, 0.03f, 0.04f, 0.02f, 0.05f, 0.05f};
      float k = kK[g.striker], hj = kH[g.striker];
      if (g.striker == TambGesture::kFingertips) k *= 0.75f + 0.15f * float(std::clamp(g.fingers, 1, 3));
      place = std::clamp(g.place + 0.08 * (ur() - 0.5), 0.0, 1.0);
      // The skin's slap: the small hard striker's (fingertips, fingers), the
      // fist's and the palm's hardly (soft, broad); a harder stroke the more.
      static const float kS[] = {1.0f, 0.7f, 0.25f, 0.4f, 0.3f, 0.15f, 0.15f};
      slap = kS[g.striker] * float(std::clamp(0.5 + 0.5 * v, 0.3, 1.3));
      throwRattlers(k * v, g.striker == TambGesture::kFingertips ? frac * (0.5 + 0.5 * place) : frac,
                    0.15 + 0.8 * (1 - place), psi, 0.003, false, eK);
      headJ = float(hj * v * (0.3 + 0.7 * place));
      frameJ = float(0.012 * v * (1 - place));  // (at the rim: the frame's knock)
      break;
    }
    // The riqq (research/maqam.md): two fingers' places on one small drum.
    case TambGesture::kDum:
      place = std::clamp(0.8 + 0.1 * (ur() - 0.5), 0.0, 1.0);
      throwRattlers((0.35 - 0.15 * g.damp) * v, 0.6 * frac, 0.3 * ur(), psi, 0.004, false, dK);
      headJ = float(0.10 * v);
      slap = 0.12f;
      break;
    case TambGesture::kTek:
      place = 0.1 * ur();
      throwRattlers((0.9 - 0.25 * g.damp) * v, std::max(0.5, frac), 0.6 + 0.2 * ur(), 0.4 * (ur() - 0.5), 0.0015, false, dK);
      headJ = float(0.016 * v);
      frameJ = float(0.014 * v);
      slap = float(1.3 * std::clamp(0.5 + 0.5 * v, 0.3, 1.3));
      break;
    case TambGesture::kKa:  // (the holding hand's side of the ring; dir -1: the other hand's, as light)
      place = 0.1 * ur();
      throwRattlers((0.8 - 0.25 * g.damp) * v, 0.6 * frac, 0.8, (g.dir > 0 ? M_PI : 0) + 0.6 * (ur() - 0.5), 0.0015, false, dK);
      headJ = float(0.010 * v);
      frameJ = float(0.010 * v);
      slap = float(1.0 * std::clamp(0.5 + 0.5 * v, 0.3, 1.3));
      break;
    case TambGesture::kSaj:
      throwRattlers(0.9 * v, 0.7 * frac, 0.9, psi, 0.002, false, dK);
      break;
    default:
      break;
  }
  if (frameJ > 0 && !frame_.empty()) excite(frame_, 0, int(frame_.size()), frameJ);
  if (headJ > 0 && !head_.empty()) exciteHead(headJ, place, slap);
}

// The hand stops the jingles: the instrument laid flat, the palm on the head.
// What still rings dies in ~30 ms; the discs come to rest at once.
void Shaker::tambChoke() {
  for (Rattler& r : rat_) {
    r.moving = false;
    r.kick = 0;
    r.delay = 0;
    for (int i = 0; i < r.masses; ++i) { r.u[i] = 0; r.z[i] = -r.gap; }
  }
  if (!rattleModes_.empty()) excite(rattleModes_, 0, int(rattleModes_.size()), 2e-4f);  // (the discs meeting the hand)
  choke_ = int(0.03 / dt_);
  roll_.on = false;
}

// A roll in progress. A shake roll: the wrist turning and the forearm
// shaking together (Stiers: a sustained sound, not a rhythm), each reversal
// a throw of the jingles, 9 to 14 a second, irregular, with smaller shakes of
// the other motion between. A thumb roll: the thumb running along the head in
// small jerks (stick and slip), each a weak kick of the head and of the pairs
// near it, 35 to 70 a second. Its end: an attack (a shake roll: the stroke as
// the instrument returns to 45 degrees; a thumb roll: the thumb dropped on the
// head).
void Shaker::stepRoll() {
  if (tNow_ < roll_.next) return;
  const double span = roll_.end < 1e17 ? std::max(roll_.end - roll_.t0, 1e-3) : 1.0;
  const double a = roll_.end < 1e17 ? std::clamp((tNow_ - roll_.t0) / span, 0.0, 1.0) : 0.0;
  const float s = float(roll_.s0 + (roll_.s1 - roll_.s0) * a);
  if (tNow_ >= roll_.end) {
    roll_.on = false;
    if (!roll_.endStroke) return;
    TambGesture e;
    e.drive = roll_.thumb ? TambGesture::kHead : TambGesture::kAgainst;
    e.striker = roll_.thumb ? TambGesture::kFingers : TambGesture::kHeel;
    e.place = 0.6f;
    e.tilt = 0.5f;
    e.height = heightT_;
    e.speed = s * (roll_.thumb ? 0.7f : 0.9f);
    tambStroke(e);
    return;
  }
  gEff_ = float(9.81 * (0.15 + 0.85 * std::cos(0.5 * M_PI * roll_.tilt)));
  if (roll_.rash) {
    // Four fingers in turn at one place on the rim (the strong hand's ring finger, the holding
    // hand's, the strong one's index, the holding one's middle), 16-20 a second; near alike, the
    // holding hand a little lighter and later.
    static const float kFinger[] = {1.0f, 0.90f, 0.95f, 0.87f};
    const int f = roll_.finger++ & 3;
    const float k = 0.85f * kFinger[f] * (0.94f + 0.12f * ur());
    throwRattlers((0.8 - 0.25 * damp_) * s * k, 0.6, 0.7, (f & 1 ? M_PI : 0) + 0.5 * (ur() - 0.5), 0.002, false,
                  (0.75 + 0.5 * roll_.tilt) * (1 - 0.5 * damp_));
    if (!head_.empty()) exciteHead(float(0.006 * s * k), 0.08, 0.8f);
    roll_.next = tNow_ + ((f & 1 ? 0.96 : 1.04) + 0.06 * (ur() - 0.5)) / (16 + 4 * a);
  } else if (roll_.thumb) {
    const double rate = 35 + 35 * std::clamp(s / 1.0, 0.0, 1.0);
    throwRattlers(0.45 * s * (0.6 + 0.8 * ur()), 0.3, 0.7, 2 * M_PI * ur(), 0.001, false, 1.0);
    if (!head_.empty()) exciteHead(float(0.003 * s), 0.1, 0.8f);
    roll_.next = tNow_ + (0.6 + 0.8 * ur()) / rate;
  } else {
    const double rate = 9 + 5 * ur();
    roll_.dir = -roll_.dir;
    throwRattlers((roll_.dir > 0 ? 0.75 : 0.6) * s * (0.8 + 0.4 * ur()), 0.8, 0.5 * ur(), 2 * M_PI * ur(), 0.012, false, 1.0);
    // (the other motion, between: a smaller shake)
    TPend p{tNow_ + (0.35 + 0.3 * ur()) / rate, 1, TambGesture{}};
    p.g.drive = TambGesture::kAir;
    p.g.speed = 0.35f * s;
    p.g.tilt = roll_.tilt;
    p.g.height = heightT_;
    auto it = std::upper_bound(pend_.begin(), pend_.end(), p.at, [](double x, const TPend& b) { return x < b.at; });
    pend_.insert(it, p);
    roll_.next = tNow_ + (0.8 + 0.4 * ur()) / rate;
  }
}

float Shaker::stepRattlers() {
  const float dt = float(dt_);
  for (Rattler& r : rat_) {
    if (!r.moving) continue;
    if (r.delay > 0 && --r.delay == 0) {
      for (int i = 0; i < r.masses; ++i) r.u[i] += r.kick * float(0.9 + 0.2 * ur());
      r.kick = 0;
    } else if (r.kick != 0 && r.delay == 0) {  // (no delay: at once)
      for (int i = 0; i < r.masses; ++i) r.u[i] += r.kick * float(0.9 + 0.2 * ur());
      r.kick = 0;
    }
    const int nm = r.masses;
    const float gap = r.gapS, e0 = r.eS;
    for (int i = 0; i < nm; ++i) {
      r.u[i] -= gEff_ * dt;          // gravity draws them back to rest (along the pins: the tilt)
      r.u[i] *= 1 - 2.0f * dt;       // the pin's friction, the air
      r.z[i] += r.u[i] * dt;
    }
    const int top = nm - 1;
    // The stops: the top mass against the slot's top, the bottom one its floor.
    if (r.z[top] > gap && r.u[top] > 0) {
      const float J = r.m * (1 + e0) * r.u[top];
      exciteRim(rattleModes_, r.mode0 + r.perDisc * top, r.perDisc, J, r.u[top]);
      r.u[top] = -e0 * r.u[top] * (0.7f + 0.6f * ur());
      r.z[top] = gap;
    }
    if (r.z[0] < -gap && r.u[0] < 0) {
      const float J = -r.m * (1 + e0) * r.u[0];
      if (J > 1e-6f) exciteRim(rattleModes_, r.mode0, r.perDisc, J, r.u[0]);
      r.u[0] = -e0 * r.u[0] * (0.6f + 0.5f * ur());
      r.z[0] = -gap;
    }
    // The two discs against each other: equal masses, with a loss.
    if (nm == 2 && r.z[0] > r.z[1] && r.u[0] > r.u[1]) {
      const float um = 0.5f * (r.u[0] + r.u[1]), dv = r.u[0] - r.u[1];
      const float J = r.m * 0.5f * (1 + e0) * dv;
      exciteRim(rattleModes_, r.mode0, r.perDisc, J, dv);  // each disc where it was met
      exciteRim(rattleModes_, r.mode0 + r.perDisc, r.perDisc, J, dv);
      const float e = e0 * (0.7f + 0.6f * ur());  // tilted on the pin: how squarely they meet
      r.u[0] = um - e * (r.u[0] - um);
      r.u[1] = um - e * (r.u[1] - um);
      r.z[0] = r.z[1] = 0.5f * (r.z[0] + r.z[1]);
    }
    bool rest = true;
    for (int i = 0; i < nm; ++i) rest &= std::fabs(r.u[i]) < 0.02f && r.z[i] < -gap + 1e-4f && r.kick == 0;
    if (rest) {
      r.moving = false;
      for (int i = 0; i < nm; ++i) { r.u[i] = 0; r.z[i] = -r.gap; }
    }
  }
  float y = ring(rattleModes_, 0, int(rattleModes_.size()));
  if (!frame_.empty()) y += ring(frame_, 0, int(frame_.size()));
  if (!head_.empty()) y += ring(head_, 0, int(head_.size()));
  return y;
}

// The cabasa's twist: the bead chains over the cylinder's ridges (2 mm
// apart), 80 beads touching. The clicks come at speed x 80 / 2 mm a second,
// each as hard as the speed: a dense scrape (its mean and, now and then, a
// bead jumping a ridge harder), into the cylinder's broad resonances and
// straight out (the beads' own clicks).
float Shaker::stepScraper() {
  if (twistOn_) {
    twistT_ += dt_;
    const double half = 0.5 * twistDur_;
    if (releasing_) {
      const double a = std::clamp((twistT_ - releaseT_) / 0.04, 0.0, 1.0);
      twistS_ = releaseFrom_ * 0.5 * (1 + std::cos(kPi * a));
      if (a >= 1) { twistOn_ = false; twistS_ = 0; }
    } else if (twistT_ < half) {
      twistS_ = twistFrom_ + (twistPeak_ - twistFrom_) * std::sin(0.5 * kPi * twistT_ / half);
    } else if (twistHeld_) {
      // Held: the twist eases to a slower turn and keeps going.
      const double a = std::min(1.0, (twistT_ - half) / 0.1);
      twistS_ = twistPeak_ * (1 - 0.55 * a);
    } else {
      const double a = std::clamp((twistT_ - half) / half, 0.0, 1.0);
      twistS_ = twistPeak_ * std::cos(0.5 * kPi * a);
      if (a >= 1) { twistOn_ = false; twistS_ = 0; }
    }
    if (!twistOn_ && !shells_.empty()) throwShell(shells_[0], 0.5 * twistPeak_, ur() < 0.5f ? 1 : -1);
  }
  float in = 0;
  if (twistS_ > 1e-4) {
    const float n = float(twistS_ * 80 / 2e-3 * dt_);  // clicks this sample
    in = float(twistS_) * std::sqrt(n) * un() * 2e-3f;
    if (ur() < 0.03f * n) in += float(twistS_) * 6e-3f * (ur() < 0.5f ? 1 : -1);
  }
  // Into the cylinder, and the clicks' own sound above 4 kHz.
  float y = 0;
  for (Mode& m : metal_) {
    const float re = m.re * m.pr - m.im * m.pi + in, im = m.re * m.pi + m.im * m.pr;
    m.re = re;
    m.im = im;
    y += m.g * im;
  }
  const float a = scrapeA_;  // 4 kHz one-pole high-pass
  scrapeHp_ = a * (scrapeHp_ + in - scrapeX_);
  scrapeX_ = in;
  return y + 0.1f * scrapeHp_;
}

void Shaker::stroke(double speed, int hand) {
  asleep_ = false;
  quiet_ = 0;
  switch (type_) {
    case Type::kMaracas:
      throwShell(shells_[hand & 1], speed, 1);
      break;
    case Type::kShaker:
      throwShell(shells_[0], speed, hand & 1 ? -1 : 1);
      break;
    case Type::kCaxixi:  // (hand 0: down on the gourd; 1: turned, the seeds on the woven side, spread along it)
      if (hand & 1) throwShell(shells_[0], 0.9 * speed, -1, 1.8);
      else throwShell(shells_[0], speed, 1);
      break;
    case Type::kCabasa:
      twistOn_ = true;
      twistHeld_ = true;
      releasing_ = false;
      twistT_ = twistFrom_ = 0;
      twistPeak_ = 0.45 * speed;  // the cylinder's surface speed (m/s)
      twistDur_ = 0.15 - 0.035 * std::min(speed, 2.5);  // a harder twist is quicker
      break;
    case Type::kTambourine:
    case Type::kJingleBell:
      hitRattlers(speed);
      break;
  }
}

void Shaker::cabasa(double speed, Cabasa how, int dir) {
  asleep_ = false;
  quiet_ = 0;
  Shell& chains = shells_[0];
  switch (how) {
    case Cabasa::kTurn:
      // On the same way: still turning, the twist picks up from its speed now
      // (no fresh start, no reversal: the chains keep leaning and sliding).
      // (from the speed it has to this note's own; until 2026-12-20 it jumped to 0.7 of the peak, and never to a softer one)
      twistFrom_ = twistOn_ ? twistS_ : 0;
      twistPeak_ = 0.45 * speed;
      twistT_ = 0;
      twistDur_ = 0.15 - 0.035 * std::min(speed, 2.5);
      twistOn_ = twistHeld_ = true;
      releasing_ = false;
      break;
    case Cabasa::kTwist:
      // Back and forth: the reversal throws the chains over the cylinder
      // (their "chk"), then they scrape the other way.
      if (dir != twistDir_ || !twistOn_) throwShell(chains, 0.6 * speed, dir);
      twistOn_ = twistHeld_ = true;
      releasing_ = false;
      twistT_ = twistFrom_ = 0;
      twistPeak_ = 0.45 * speed;
      twistDur_ = 0.15 - 0.035 * std::min(speed, 2.5);
      break;
    case Cabasa::kShake:
      // Shaken in the air: the chains thrown along the cylinder, a short
      // scrape as they settle; no turn.
      throwShell(chains, 1.1 * speed, dir);
      twistOn_ = true;
      twistHeld_ = false;
      releasing_ = false;
      twistT_ = 0;
      twistPeak_ = knob("PJ_CABASA_SHAKEK", 0.7) * speed;
      twistDur_ = 0.06;
      break;
    case Cabasa::kSlap:
      // Against the other hand: the palm's thump on the handle and cylinder,
      // every chain thrown (the swish), the beads sliding on the steel.
      excite(thump_, 0, int(thump_.size()), float(knob("PJ_CABASA_THUMP", 0.075) * speed));
      throwShell(chains, 1.6 * speed, dir);
      twistOn_ = true;
      twistHeld_ = false;
      releasing_ = false;
      twistT_ = 0;
      twistPeak_ = knob("PJ_CABASA_SLAPK", 0.6) * speed;
      twistDur_ = 0.08;
      break;
  }
  twistDir_ = dir;
}

// A maraca's flick: tighter than a slap, as hard (PJ_MARACA_FLICK: how tight).
static double flickTight() {
  static const double k = knob("PJ_MARACA_FLICK", 0.45);
  return k;
}
static double flickSpeed(double speed) {
  static const double k = knob("PJ_MARACA_FLICKV", 0.85);
  return k * speed;
}

void Shaker::maraca(int h, double speed, Maraca how, double lead, double gap) {
  asleep_ = false;
  quiet_ = 0;
  Gest& g = gest_[h & 1];
  const bool rolling = g.rolling;
  // (a slap still to come, the last note's own or its double's second, is not lost to this one: it keeps its moment)
  if (g.on && !g.thrown) slaps_[h & 1].push_back({g.lead - g.t, g.how == Maraca::kFlick ? flickSpeed(g.speed) : g.speed, g.dir, g.how == Maraca::kFlick ? flickTight() : 0});
  if (g.on && g.how == Maraca::kDouble && !g.second) slaps_[h & 1].push_back({g.lead + g.gap - g.t, 0.55 * g.speed, -g.dir, 0});
  g = Gest();
  g.rolling = rolling && how == Maraca::kSlap;
  g.on = true;
  g.how = how;
  g.lead = lead;
  g.gap = gap;
  g.speed = speed;
  g.dir = 1;
  if (lead <= 0) stepGesture(h & 1);  // at once
}

void Shaker::maracaRoll(int h, double speed) {
  asleep_ = false;
  quiet_ = 0;
  Gest& g = gest_[h & 1];
  g.rolling = true;
  g.rollSpeed = speed;
}

void Shaker::maracaStop(int h) { gest_[h & 1].rolling = false; }

// One sample of a maraca's gesture: the woosh before a chest stroke, the
// slap when it is due, a double's second slap, the loops' rolling.
void Shaker::stepGesture(int h) {
  Gest& g = gest_[h];
  if (h >= int(shells_.size())) return;
  Shell& s = shells_[h];
  const int n = int(s.p.size());
  auto nudge = [&](double u, int dir) {  // a seed set sliding
    Particle& p = s.p[size_t(ur() * n) % n];
    p.u = float(dir * u * (0.5 + ur()));
    if (!p.moving) { p.moving = true; ++s.moving; }
  };
  for (size_t k = 0; k < slaps_[h].size();) {
    Slap& w = slaps_[h][k];
    if ((w.in -= dt_) > 0) { ++k; continue; }
    if (w.tight > 0) throwShell(s, w.speed, w.dir, w.tight, 1.0);
    else throwShell(s, w.speed, w.dir);
    slaps_[h].erase(slaps_[h].begin() + long(k));
  }
  if (g.on) {
    if (!g.thrown && g.t < g.lead) {
      if (g.how == Maraca::kChest) {
        // Moving off from the chest: the seeds begin to slide along the
        // gourd, more and faster as the hand speeds up (a soft rising woosh).
        const double a = g.t / g.lead;
        if (ur() < float(2500 * dt_ * a * a)) nudge(0.08 + 0.35 * a * g.speed, g.dir);
      }
    } else if (!g.thrown) {
      g.thrown = true;
      switch (g.how) {
        case Maraca::kFlick: throwShell(s, flickSpeed(g.speed), g.dir, flickTight(), 1.0); break;
        case Maraca::kDouble: throwShell(s, g.speed, g.dir); break;
        default: throwShell(s, g.speed, g.dir); break;
      }
    } else if (g.how == Maraca::kDouble && !g.second && g.t >= g.lead + g.gap) {
      g.second = true;  // the hand comes back: the seeds slap the other wall
      throwShell(s, 0.55 * g.speed, -g.dir);
    }
    g.t += dt_;
    if (g.thrown && (g.how != Maraca::kDouble || g.second)) g.on = false;
  }
  if (g.rolling) {
    // Turned in loops (~4.5 a second): the seeds roll round the wall, most
    // of them going one way as the gourd turns, now one wall, now the other.
    static const double kLoop = 4.5;
    rollT_[h] += dt_;
    const double ph = std::sin(2 * M_PI * kLoop * rollT_[h]);
    static const double kRoll = knob("PJ_MARACA_ROLL", 0.35);
    if (ur() < float(1200 * dt_ * (1 + 0.6 * ph))) nudge(kRoll * (0.3 + 0.5 * g.rollSpeed), ph > 0 ? 1 : -1);
  }
}

void Shaker::release() {
  if (type_ != Type::kCabasa || !twistOn_) return;
  twistHeld_ = false;
  // Past its first half the twist eases off now; before, it finishes as
  // a short twist would.
  if (twistT_ >= 0.5 * twistDur_ && !releasing_) {
    releasing_ = true;
    releaseT_ = twistT_;
    releaseFrom_ = twistS_;
  }
}

float Shaker::sample() {
  if (type_ == Type::kTambourine) {
    tNow_ += dt_;
    while (!pend_.empty() && pend_.front().at <= tNow_) {
      const TPend p = pend_.front();
      pend_.erase(pend_.begin());
      if (p.what == 2) {
        tambChoke();
      } else if (p.what == 1) {
        // The lift (and a roll's in-between shakes): the frame starting to
        // move, a soft smear of the pairs that leave their rest.
        const float g = gEff_;
        throwRattlers(p.g.speed, 0.5, 0.3, 2 * M_PI * ur(), 0.02, false, 1.0);
        gEff_ = g;
        asleep_ = false;
        quiet_ = 0;
      } else {
        tambStroke(p.g);
      }
    }
    if (roll_.on) stepRoll();
  }
  if (asleep_) { side_ = 0; return 0; }
  float y = 0, s = 0;
  if (type_ == Type::kMaracas)
    for (int h = 0; h < 2; ++h)
      if (gest_[h].on || gest_[h].rolling || !slaps_[h].empty()) stepGesture(h);
  for (Shell& sh : shells_) {
    const float v = stepShell(sh);
    y += v;
    s += sh.pan * v;
  }
  if (!rat_.empty()) y += stepRattlers();
  if (type_ == Type::kCabasa) y += stepScraper() + (thump_.empty() ? 0.0f : ring(thump_, 0, int(thump_.size())));
  // A small closed body radiates no steady push: its sound rises with
  // frequency (a zero at DC; the hits all push one way during a chick, and a
  // broad resonance would pass their mean).
  if (choke_ > 0) {  // (the hand on the jingles: what rings dies, ~60 dB in 30 ms)
    --choke_;
    for (std::vector<Mode>* v : {&rattleModes_, &frame_, &head_})
      for (Mode& m : *v) { m.re *= chokeK_; m.im *= chokeK_; }
  }
  if (damp_ > 0) {  // (the riqq's soft position: the fingers on the jingles, a ring of ~120 ms at 1)
    static const float kSoft = float(knob("PJ_RIQQ_SOFT", 0.12));
    const float q = 1 - float(6.9078 * dt_) * damp_ / kSoft;
    for (Mode& m : rattleModes_) { m.re *= q; m.im *= q; }
  }
  const float perS = float(fs_ / 48000);  // (the difference a second: at 48 kHz as it is)
  const float dy = perS * (y - prevY_), ds = perS * (s - prevS_);
  prevY_ = y;
  prevS_ = s;
  y = dy * gain_;
  if (type_ == Type::kTambourine) {
    // Where it is held: high in the air, clear of the body and turned out,
    // a little louder and brighter; low against the thigh, shadowed by the
    // body: darker above ~4 kHz and quieter (a shelf; the height glides,
    // 20 ms).
    height_ += 0.0010f * (heightT_ - height_) * float(48000 * dt_);
    const float h = height_;
    if (std::fabs(h - hAt_) > 0.002f) {
      hAt_ = h;
      const float hiDb = h < 0.5f ? -10 * (0.5f - h) : 3 * (h - 0.5f);   // (-5 .. +1.5 dB above it)
      const float allDb = h < 0.5f ? -6 * (0.5f - h) : 4 * (h - 0.5f);   // (-3 .. +2 dB in all)
      hHi_ = std::exp(0.11513f * hiDb);
      hAll_ = std::exp(0.11513f * allDb);
    }
    if (std::isfinite(y)) {  // (a bad sample is not let into the shelf's state: reset() below)
      hiLp_ += hLpA_ * (y - hiLp_);
      y = (hiLp_ + (y - hiLp_) * hHi_) * hAll_ * gTrim_;
    }
  }
  side_ = ds * gain_;
  if (!std::isfinite(y)) {  // (the first and the hundredth said, as Voice::sayNotFinite)
    reset();
    if (++resets_ == 1 || resets_ == 100) std::fprintf(stderr, "a shaker (kind %d): its state ran away and was reset%s\n", int(type_), resets_ == 100 ? " (100 times by now)" : "");
    return 0;
  }
  bool moving = twistOn_ || gest_[0].on || gest_[1].on || gest_[0].rolling || gest_[1].rolling || !slaps_[0].empty() || !slaps_[1].empty() || !pend_.empty() || roll_.on || choke_ > 0;
  for (const Shell& sh : shells_) moving |= sh.moving > 0;
  for (const Rattler& r : rat_) moving |= r.moving;
  if (!moving && std::fabs(y) < 1e-7f) {
    if (++quiet_ > int(0.5 * fs_)) asleep_ = true;
  } else {
    quiet_ = 0;
  }
  return y;
}

ShakerModel::ShakerModel(const Instrument& inst)
    : Tube(inst), sh_(inst.fs, typeOf(inst), shakerSeed(typeOf(inst))) {}

void ShakerModel::resetAir() {
  Tube::resetAir();
  sh_.reset();
  last_ = 0;
  side_.clear();
}

const float* ShakerModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

float ShakerModel::sample() {
  last_ = sh_.sample();
  side_.push_back(float(outScale()) * sh_.side());
  return finish(last_);
}

ShakerPlayer::ShakerPlayer(ShakerModel& m) : Performer(m), m_(m) {}

double ShakerPlayer::handSpeed(int velocity, double dynamics, double ex) {
  static const double top = knob("PJ_SHAKER_VMAX", 2.5);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return top * fastPow(v, ex) * (0.75 + 0.5 * std::clamp(dynamics, 0.0, 1.0));
}

// The shaker's push lands where the music leans (PJ_SHAKER_BEAT, 1; 0: push and pull by count, as
// before): of two strokes the one on the stronger place in the beat (the beat over its half, the half
// over what lies between); but a written accent (12 velocity steps over the last stroke) is a push
// wherever it falls, and a stroke as much under the last a pull; otherwise they take turns. Eighths:
// pushes on the beats; sixteenths: on the eighths; accents on the offbeats: pushes there.
int ShakerPlayer::pushOrPull(int velocity) {
  static const bool kBeat = knob("PJ_SHAKER_BEAT", 1) > 0;
  const int turn = hand_;  // (already turned after the last stroke)
  if (!kBeat) return turn;
  const SongClock& clk = SongClock::get();
  int w = -1;
  if (clk.valid && clk.playing) {
    const double lead = noteLeadsApplied() ? noteLead(m_.instrument()) / std::max(clk.beatLen, 1e-3) : 0;
    const double b = clk.beat + lead, f2 = 2 * b - std::floor(2 * b + 0.5);  // (from the nearest half beat)
    const double f1 = b - std::floor(b + 0.5);
    w = std::fabs(f1) < 0.07 ? 2 : std::fabs(f2) < 0.07 ? 1 : 0;
  }
  int h = turn;
  if (velocity >= lastVel_ + 12) h = 0;
  else if (velocity + 12 <= lastVel_) h = 1;
  else if (w >= 0 && lastWeight_ >= 0 && w != lastWeight_) h = w > lastWeight_ ? 0 : 1;
  // (two pushes in a row: the hand's way back between them is the pull, unheard, as a player does)
  lastWeight_ = w;
  lastVel_ = velocity;
  return h;
}

void ShakerPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  // The speed's law by instrument, for General MIDI's ~30 dB from 16 to 127:
  // a maraca's hits grow with the speed and with the seeds thrown; the
  // shaker's lighter grains, the jingles and bells need a steeper hand.
  const Shaker::Type t = m_.shaker().type();
  // (the jingle bell 1.2: at the tambourine's 1.4 it spanned 38 dB, its soft shakes 8 dB under the curve)
  const double ex = t == Shaker::Type::kMaracas ? 1.4 : t == Shaker::Type::kShaker ? 1.35 : t == Shaker::Type::kCabasa ? 1.2 :
                    t == Shaker::Type::kJingleBell ? 1.2 : 1.4;
  double v = handSpeed(velocity, dyn_, ex);
  // The shaker's pull is the weaker half of its stroke.
  if (m_.shaker().type() == Shaker::Type::kShaker) {
    hand_ = pushOrPull(velocity);
    if (hand_ & 1) v *= 0.7;
  }
  if (t == Shaker::Type::kMaracas) {
    // The maracas' ways, by velocity (PJ_MARACA_CHEST/SLAP/DOUBLE: where each
    // ends): the softest from the chest (a small woosh, then the slap), then
    // the plain slap, then two slaps in one movement (a sixteenth apart), the
    // hardest a flick. In a song whose player sends these notes early
    // (noteLead()), every slap lands that much after its note, on the beat,
    // and the chest's woosh fills the time before it; live there is no time
    // before a note: the chest stroke is a soft slap.
    static const double kChest = knob("PJ_MARACA_CHEST", 50), kSlap = knob("PJ_MARACA_SLAP", 99),
                        kDouble = knob("PJ_MARACA_DOUBLE", 110);
    const SongClock& clk = SongClock::get();
    static const double kLiveLead = knob("PJ_MARACA_LIVELEAD", 0);  // (to hear the woosh live: the slaps that late)
    const double lead = clk.valid && noteLeadsApplied() ? noteLead(m_.instrument()) : kLiveLead;
    const Shaker::Maraca how = velocity <= kChest ? Shaker::Maraca::kChest
                               : velocity <= kSlap ? Shaker::Maraca::kSlap
                               : velocity <= kDouble ? Shaker::Maraca::kDouble
                                                     : Shaker::Maraca::kFlick;
    const double gap = clk.valid ? 0.25 * clk.beatLen : 0.09;
    // (the other hand's maraca, still turning for the key before: let go, as nothing would stop it later)
    if (marHand_ >= 0 && marRolling_) m_.shaker().maracaStop(marHand_);
    m_.shaker().maraca(hand_, v, how, lead, gap);
    marHand_ = hand_;
    marHeld_ = 0;
    marSpeed_ = v;
    marRolling_ = false;
    hand_ ^= 1;
    return;
  }
  if (t == Shaker::Type::kCabasa) {
    // The cabasa's ways, by velocity (PJ_CABASA_TURN/TWIST/SHAKE: where each
    // ends): the softest turned on one way, then twisted back and forth, then
    // shaken in the air (a 1-2-3-4 in the bar: 1 the strongest, 3 a little
    // under it, 2 under 3, 4 the weakest; in a song from its beat, live by
    // counting the notes), the hardest struck against the other hand.
    static const double kTurn = knob("PJ_CABASA_TURN", 45), kTwist = knob("PJ_CABASA_TWIST", 80),
                        kShake = knob("PJ_CABASA_SHAKE", 105);
    Shaker::Cabasa how = velocity <= kTurn ? Shaker::Cabasa::kTurn
                         : velocity <= kTwist ? Shaker::Cabasa::kTwist
                         : velocity <= kShake ? Shaker::Cabasa::kShake
                                              : Shaker::Cabasa::kSlap;
    if (how != Shaker::Cabasa::kTurn) cabDir_ = -cabDir_;
    if (how == Shaker::Cabasa::kShake) {
      static const bool kCabRest = knob("PJ_CABASA_REST", 1) > 0;
      if (kCabRest && clock_ - lastCab_ > 0.6) cabCount_ = 0;
      const SongClock& clk = SongClock::get();
      // (by the bar's own beats: a waltz's 1 the strongest, 3 a little over 2; a bar of five and more: its 1 alone)
      const int bar = clk.valid ? std::max(1, int(std::lround(clk.beatsPerBar))) : 4;
      const int beat = clk.valid ? ((int(std::floor(clk.beat + 0.25)) % bar) + bar) % bar : cabCount_ & 3;
      static const double kFour[4] = {1.0, 0.8, 0.9, 0.7}, kThree[3] = {1.0, 0.75, 0.8};
      const double accent = bar == 3 ? kThree[beat] : bar <= 4 ? kFour[beat] : beat == 0 ? 1.0 : 0.8;
      const Iqa& iq = iqaPiece();
      if (iq.n > 0 && clk.valid) v *= 0.75 + 0.35 * std::min(1.0, 1.5 * iq.weight(clk.beat));  // (the cycle's strokes: src/iqa.h)
      else v *= accent;
    }
    lastCab_ = clock_;
    ++cabCount_;
    m_.shaker().cabasa(v, how, cabDir_);
    hand_ ^= 1;
    return;
  }
  static const bool kTambPlan = knob("PJ_TAMB_PLAN", 1) > 0;
  if (t == Shaker::Type::kTambourine && kTambPlan) {
    tambourineOn(velocity);
    return;
  }
  m_.shaker().stroke(v, t == Shaker::Type::kCaxixi ? midi & 1 : hand_);  // (a caxixi's keys: even the gourd, odd the basket)
  if (t == Shaker::Type::kJingleBell) {
    jingleHeld_ = true;
    jingleHeldT_ = 0;
    jingleNext_ = 0;
    jingleSpeed_ = v;
  }
  hand_ ^= 1;
}

// The tambourine's gesture for a key. In a song: the planned one (when, what,
// how hard: src/tambplan.cc), landing noteLead after the key as the file
// player sends these keys that early, the lift filling the time before. Live:
// from the velocity (the fingertips at the rim .. the fingers .. the fist in
// the centre .. the other hand's heel), a quick repeat a turn in the air (down,
// up, in turn), a key held on a roll. Every gesture with the hand's own
// inexactness in its strength.
void ShakerPlayer::tambourineOn(int velocity) {
  Shaker& sh = m_.shaker();
  const SongClock& clk = SongClock::get();
  const double lead = clk.valid && noteLeadsApplied() ? noteLead(m_.instrument()) : 0;
  TambGesture g;
  int vel = velocity;
  tambPlanned_ = false;
  if (clk.playing && !tambourinePlan().empty()) {
    if (const TambPlanned* p = plannedTambourine(clk.now + lead)) {
      if (p->skip) {  // (a planned key too: its release ends no roll of the plan's)
        tambPlanned_ = true;
        tambHeld_ = false;
        return;
      }
      g = p->g;
      vel = p->velocity;
      tambPlanned_ = true;
    }
  }
  if (!tambPlanned_) {
    const double since = clock_ - lastTamb_;
    if (since < 0.11) {
      g.drive = TambGesture::kAir;
      tambDir_ = -tambDir_;
      g.dir = tambDir_;
      g.tilt = 0.65f;
    } else {
      tambDir_ = 1;
      g.drive = TambGesture::kHead;
      if (vel <= 45) { g.striker = TambGesture::kFingertips; g.fingers = vel <= 30 ? 1 : 2; g.place = 0.1f; g.tilt = 0.45f; }
      else if (vel <= 75) { g.striker = TambGesture::kFingers; g.place = 0.5f; }
      else if (vel <= 105) { g.striker = TambGesture::kFist; g.place = 0.8f; }
      else { g.drive = TambGesture::kAgainst; g.striker = TambGesture::kHeel; }
    }
    g.height = float(std::clamp(0.3 + 0.5 * vel / 127.0, 0.2, 0.85));
  }
  lastTamb_ = clock_;
  // (the striker's ladder carries part of the dynamic, fingertips to the heel ~11 dB: the hand's
  // speed spans less than for the one stroke, the whole on General MIDI's curve)
  static const double kExp = knob("PJ_TAMB_VEXP", 1.0);
  const double base = handSpeed(vel, dyn_, kExp) * (1 + 0.05 * hand_rng_.uniform());
  g.speed = float(g.speed * base);
  g.speed2 = float(g.speed2 * base);
  g.lead = float(lead > 0 ? std::max(0.0, lead - g.push) : 0.0);
  if (lead <= 0) g.lift = 0;
  sh.tambourine(g);
  tambHeld_ = !tambPlanned_;
  tambHeldT_ = 0;
  tambVel_ = vel;
}

void ShakerPlayer::noteOff(int midi) {
  if (midi != note_) return;  // (an older key let go: the newer one's hold, roll or twist goes on)
  jingleHeld_ = false;
  if (m_.shaker().type() == Shaker::Type::kTambourine) {
    tambHeld_ = false;
    if (!tambPlanned_) m_.shaker().tambourineRollEnd();
  }
  m_.shaker().release();
  if (marHand_ >= 0) {
    if (marRolling_) m_.shaker().maracaStop(marHand_);
    marHand_ = -1;
    marRolling_ = false;
  }
}

void ShakerPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    clock_ += m / fs_;
    // A tambourine's key held on (live, or a file's long note the plan did not
    // make a roll of: 3/4 of a beat, live 0.4 s): a roll until it is let go,
    // a thumb roll when soft, else shaken.
    if (tambHeld_) {
      tambHeldT_ += m / fs_;
      const SongClock& clk = SongClock::get();
      if (tambHeldT_ > (clk.valid ? 0.75 * clk.beatLen : 0.4) && !m_.shaker().tambourineRolling()) {
        TambGesture g;
        g.drive = tambVel_ <= 50 ? TambGesture::kThumbRoll : TambGesture::kShakeRoll;
        g.dur = 0;
        g.tilt = 0.9f;
        g.height = float(std::clamp(0.3 + 0.5 * tambVel_ / 127.0, 0.2, 0.85));
        g.speed = g.speed2 = float(handSpeed(tambVel_, dyn_, knob("PJ_TAMB_VEXP", 1.0)));
        m_.shaker().tambourine(g);
        tambHeld_ = false;
      }
    }
    // A maraca's key held on past a note's length (0.4 s; in a song 3/4 of a
    // beat): the maraca turned in loops until the key is let go.
    if (marHand_ >= 0 && !marRolling_) {
      marHeld_ += m / fs_;
      const SongClock& clk = SongClock::get();
      if (marHeld_ > (clk.valid ? 0.75 * clk.beatLen : 0.4)) {
        marRolling_ = true;
        m_.shaker().maracaRoll(marHand_, marSpeed_);
      }
    }
    // A jingle-bell key held past a single stroke (~0.35 s; in a song 3/4 of a beat): continuous
    // rhythmic sleigh-bell shaking (~6.5 Hz) until released (PJ_JINGLE_HOLD=0: single hit only).
    static const bool kJingleHold = knob("PJ_JINGLE_HOLD", 1) > 0;
    if (kJingleHold && jingleHeld_) {
      const double dt = m / fs_;
      jingleHeldT_ += dt;
      const SongClock& clk = SongClock::get();
      const double thresh = clk.valid ? 0.75 * clk.beatLen : 0.35;
      if (jingleHeldT_ > thresh) {
        jingleNext_ -= dt;
        if (jingleNext_ <= 0) {
          m_.shaker().stroke(jingleSpeed_ * (0.65 + 0.14 * (0.5 + 0.5 * hand_rng_.uniform())), hand_);
          hand_ ^= 1;
          jingleNext_ = 0.15 * (0.85 + 0.3 * (0.5 + 0.5 * hand_rng_.uniform()));
        }
      }
    }
    m_.process(out + i, m);
  }
  blowing_ = !m_.shaker().asleep();
}

}  // namespace pajupilli
