#include "metalperc.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>

#include "instrument.h"
#include "knob.h"
#include "vmath.h"

namespace pajupilli {

namespace {

constexpr double kPi = 3.14159265358979323846;

// The free-free beam's roots (cos b cosh b = 1), then (n + 1/2) pi.
double freeRoot(int n) {
  static const double r[] = {4.7300407449, 7.8532046241, 10.9956078380, 14.1371654913, 17.2787596574};
  return n <= 5 ? r[n - 1] : (n + 0.5) * kPi;
}

// Its shape at u = x / L (0 .. 1), without cancelling for large b:
// cosh + cos - s (sinh + sin), s = (cosh b - cos b) / (sinh b - sin b); with
// 1 - s = (cos b - sin b - e^-b) / (sinh b - sin b).
double freeShape(double b, double u) {
  const double den = 1 - std::exp(-2 * b) - 2 * std::sin(b) * std::exp(-b);  // (2 (sinh b - sin b)) e^-b
  const double oneMinusS = (std::cos(b) - std::sin(b) - std::exp(-b)) * 2 * std::exp(-b) / den;
  const double s = 1 - oneMinusS;
  // cosh(bu) - s sinh(bu) = e^bu (1 - s) / 2 + e^-bu (1 + s) / 2; e^bu (1 - s) / 2 =
  // (cos b - sin b - e^-b) e^(b (u - 1)) / den.
  const double grow = (std::cos(b) - std::sin(b) - std::exp(-b)) * std::exp(b * (u - 1)) / den;
  return grow + std::exp(-b * u) * (1 + s) / 2 + std::cos(b * u) - s * std::sin(b * u);
}

// A cowbell, measured on a recorded one (FluidR3's General MIDI cowbell, key
// 56: research/triangle_cowbell.md 2.2): the partials against the lowest
// (472 Hz), their levels (dB) and T60s (s). The lowest four: the mouth's
// breathing and its neighbours (a rough cluster); 4-8 x: the box's walls.
const double kBellRatio[] = {1, 1.072, 1.142, 1.229, 4.20, 4.74, 5.28, 5.35, 5.42, 5.52, 5.61, 6.60, 7.14, 7.79};
const double kBellDb[] = {0, -13, -24, -30, -27, -30, -20, -31, -28, -32, -29, -29, -28, -32};
const double kBellT60[] = {0.75, 0.7, 0.74, 0.66, 0.67, 0.4, 0.73, 0.6, 0.4, 0.75, 0.67, 0.65, 0.35, 0.68};
constexpr int kBellN = int(sizeof kBellRatio / sizeof kBellRatio[0]);
// Above them, the walls' higher plate modes near the closed end, which the
// shaft on the mouth's edge (a long contact, far from them) hardly reaches and
// the stick's tip on the crown does: what makes the crown's stroke a "ping"
// (research/triangle_cowbell.md 2.4; a design, no recording of a crown stroke).
const double kBellHiRatio[] = {8.9, 10.3, 11.8, 13.6};
const double kBellHiDb[] = {-30, -32, -34, -36};
const double kBellHiT60[] = {0.35, 0.3, 0.25, 0.2};
constexpr int kBellHiN = int(sizeof kBellHiRatio / sizeof kBellHiRatio[0]);

}  // namespace

bool metalPerc(const Instrument& inst) {
  return std::strcmp(inst.name, "triangle") == 0 || std::strcmp(inst.name, "small-triangle") == 0 ||
         std::strcmp(inst.name, "large-triangle") == 0 || std::strcmp(inst.name, "cowbell") == 0;
}

MetalPercModel::MetalPercModel(const Instrument& inst)
    : Tube(inst), kind_(std::strcmp(inst.name, "cowbell") == 0 ? kCowbell : kTriangle), set_(inst.fs) {
  if (kind_ == kTriangle) {
    // Steel: E 200 GPa, 7850 kg/m^3. A 10 mm rod, 0.57 m (three 19 cm sides).
    // PJ_TRI_SIZE: small (0.45 m, 6" bright orchestral), medium (0.57 m, 8" default), large (0.66 m, 9").
    const double d = knob("PJ_TRI_D", 0.010);
    const double defL = [&] {
      if (std::strcmp(inst.name, "small-triangle") == 0) return 0.45;
      if (std::strcmp(inst.name, "large-triangle") == 0) return 0.66;
      const char* s = std::getenv("PJ_TRI_SIZE");
      if (!s || !*s) return 0.57;
      if (std::strcmp(s, "small") == 0) return 0.45;
      if (std::strcmp(s, "large") == 0) return 0.66;
      if (std::strcmp(s, "medium") != 0) {
        static const bool said = (std::fprintf(stderr, "PJ_TRI_SIZE=%s: not small, medium or large: medium (PJ_TRI_L: its rod's length in m)\n", s), true);
        (void)said;
      }
      return 0.57;
    }();
    L_ = knob("PJ_TRI_L", defL);
    const double c = std::sqrt(2e11 / 7850), kappa = d / 4 * c;  // sqrt(EI / rho A) = r_g c
    const double mass = 7850 * kPi * d * d / 4 * L_;
    const double top = 17000;
    // (PJ_TRI_SINGLECONTACT=1: pack both bending families and the longitudinal modes into one
    // ModalSet vibrator so a single 20 g steel beater drives all modes through one coupled Hertz
    // contact at the physical 25-degree slant ratio (-6.6 dB out-of-plane), instead of striking
    // each family with an independent full-mass beater; 0: two separate vibrators as before.)
    static const bool kSingleContact = knob("PJ_TRI_SINGLECONTACT", 1) > 0;
    nVib_ = kSingleContact ? 1 : 2;
    nLong_ = 0;
    auto fillProps = [&](ModalSet::Def& def, int from, int to, Rng& r) {
      static const bool kUncut = knob("PJ_TRI_UNCUT", 1) > 0;
      for (int k = from; k < to; ++k) {
        const double f = def.freq[k];
        const double t = kUncut
                             ? (f < 6000 ? std::min(9.5, 7.2 * std::pow(2000 / f, 0.22)) : 5.65 * fastPow(6000 / f, 1.3))
                             : (f < 6000 ? std::min(5.0, 3.0 * std::pow(2000 / f, 0.25)) : 2.28 * fastPow(6000 / f, 1.3));
        def.t60[k] = float(t * knob("PJ_TRI_T60", 1.0));
        // A thin rod radiates its low modes poorly (a line dipole, ka << 1).
        def.rad[k] = float(std::min(2.0, std::pow(f / 2000, 0.5)));
        def.side[k] = float(0.5 * def.rad[k] * ((r.next() >> 63) ? 1 : -1));
      }
    };
    if (kSingleContact) {
      ModalSet::Def def;
      def.one = true;
      def.modalMass = float(mass);  // (shapes of mean square 1)
      def.zShare = 0;
      int n = 0;
      for (int fam = 0; fam < 2; ++fam) {
        const int start = n;
        int nb = 0;
        Rng r(streamSeed(Stream::kMetalPercFamily, uint32_t(fam)));  // (each family its own draws)
        for (int m = 1; nb < 28 && n < ModalSet::kModes - (fam == 0 ? 3 : 0); ++m) {
          const double b = freeRoot(m);
          const double up = fam == 0 ? 1.0 : 1 + std::min(0.12, 0.04 + 0.027 * (m - 1)) + 0.03 * (r.unit() - 0.5);
          const double f = b * b / (2 * kPi * L_ * L_) * kappa * up;
          if (f > top) break;
          def.freq[n++] = float(f);
          beta_[fam][nb++] = b;
        }
        nBend_[fam] = nb;
        if (fam == 0) {
          for (int k = 1; k <= 3 && n < ModalSet::kModes; ++k) {
            def.freq[n++] = float(k * c / (2 * L_));
            ++nLong_;
          }
        }
        fillProps(def, start, n, r);
      }
      def.n = n;
      set_.setVib(0, def);
    } else {
      for (int fam = 0; fam < 2; ++fam) {
        ModalSet::Def def;
        def.one = true;
        def.modalMass = float(mass);  // (shapes of mean square 1)
        def.zShare = 0;
        int n = 0;
        Rng r(streamSeed(Stream::kMetalPercFamily, uint32_t(fam)));  // (each family its own draws)
        for (int m = 1; n < 40; ++m) {
          const double b = freeRoot(m);
          // Across the plane the corners stiffen the bending: 4 % at the first
          // mode (156 / 162 Hz measured), about 12 % from the fourth up (the
          // recorded triangle's second family), each a little apart.
          const double up = fam == 0 ? 1.0 : 1 + std::min(0.12, 0.04 + 0.027 * (m - 1)) + 0.03 * (r.unit() - 0.5);
          const double f = b * b / (2 * kPi * L_ * L_) * kappa * up;
          if (f > top) break;
          def.freq[n] = float(f);
          beta_[fam][n] = b;
          ++n;
        }
        nBend_[fam] = n;
        // In the plane, the rod's first longitudinal modes (c / 2L, the corners
        // turning a stroke across a side into a push along the next).
        if (fam == 0) {
          for (int k = 1; k <= 3 && n < ModalSet::kModes; ++k) {
            def.freq[n++] = float(k * c / (2 * L_));
            ++nLong_;
          }
        }
        def.n = n;
        fillProps(def, 0, n, r);
        set_.setVib(fam, def);
      }
    }
    gain_ = knob("PJ_TRI_GAIN", 0.025);  // (to the program's scale: a peak ~0.3 at velocity 100)
  } else {
    nVib_ = 1;
    ModalSet::Def def;
    def.one = true;
    def.modalMass = float(knob("PJ_COWBELL_MASS", 0.08));
    def.zShare = 0;
    const double f0 = knob("PJ_COWBELL_HZ", 472);
    def.n = kBellN + kBellHiN;
    Rng sides(streamSeed(Stream::kMetalPercSides));
    for (int k = 0; k < def.n; ++k) {
      const bool hi = k >= kBellN;
      const double ratio = hi ? kBellHiRatio[k - kBellN] : kBellRatio[k], db = hi ? kBellHiDb[k - kBellN] : kBellDb[k];
      def.freq[k] = float(f0 * ratio);
      def.t60[k] = float((hi ? kBellHiT60[k - kBellN] : kBellT60[k]) * knob("PJ_COWBELL_T60", 1.0));
      def.exc[k] = 1;
      // The sound ~ f x rad x the shape at the stroke: rad to the recorded
      // levels.
      // (The walls' modes 12 dB up: what the stick's ~0.1 ms contact gives
      // them less than the recording's harder or sharper stroke, fitted.)
      def.rad[k] = float(fastPow(10.0, db / 20) / ratio * (k >= 4 ? 4.0 : 1.0));
      def.side[k] = float(0.4 * def.rad[k] * (sides.uniform() >= 0 ? 1 : -1));
    }
    set_.setVib(0, def);
    gain_ = knob("PJ_COWBELL_GAIN", 0.53);  // (a peak ~0.3 at velocity 100; the trim then small)
    // (the crossover: a 2nd-order Butterworth low-pass at 1.1 kHz; the high band is what is left)
    const double w = std::tan(kPi * knob("PJ_COWBELL_XOVER", 1100) / inst.fs), q = std::sqrt(2.0), nrm = 1 / (1 + q * w + w * w);
    xb_[0] = w * w * nrm; xb_[1] = 2 * xb_[0]; xb_[2] = xb_[0];
    xa_[0] = 2 * (w * w - 1) * nrm; xa_[1] = (1 - q * w + w * w) * nrm;
    swayW_ = 2 * kPi * 0.6 / inst.fs;
  }
  excite(0.5);
}

void MetalPercModel::excite(double where, double place) {
  if (kind_ == kTriangle) {
    // A stroke across the bottom side (the middle third of the rod) at a
    // slant: in the plane mostly, a little across it (cos / sin of 25 deg);
    // the longitudinal modes through the corners (a fifth).
    const double u = std::clamp(where, 0.02, 0.98);
    const double w0 = std::cos(25 * kPi / 180), w1 = std::sin(25 * kPi / 180);
    if (nVib_ == 1) {
      float shape[ModalSet::kModes] = {};
      int idx = 0;
      for (int k = 0; k < nBend_[0]; ++k) shape[idx++] = float(w0 * freeShape(beta_[0][k], u));
      for (int j = 1; j <= nLong_; ++j) shape[idx++] = float(0.2 * std::sqrt(2.0) * std::cos(j * kPi * u));
      for (int k = 0; k < nBend_[1]; ++k) shape[idx++] = float(w1 * freeShape(beta_[1][k], u));
      set_.setExcitation(0, shape);
    } else {
      for (int fam = 0; fam < 2; ++fam) {
        float shape[ModalSet::kModes] = {};
        const double w = fam == 0 ? w0 : w1;
        for (int k = 0; k < nBend_[fam]; ++k) shape[k] = float(w * freeShape(beta_[fam][k], u));
        if (fam == 0)
          for (int k = nBend_[0], j = 1; k < set_.def(0).n; ++k, ++j) shape[k] = float(0.2 * std::sqrt(2.0) * std::cos(j * kPi * u));
        set_.setExcitation(fam, shape);
      }
    }
  } else {
    // Two zones. The mouth (place < 0.5: the side of the stick on the open
    // edge): the walls' modes change most with where along the edge, the
    // mouth's breathing little, a little less a little further in. The top
    // (place >= 0.5: the tip on the body, toward the closed end): the
    // mouth's breathing fades (its motion is greatest at the open end, least
    // where the top holds the walls: ~-8 dB on the body, ~-14 dB at the
    // crown), and the walls' high modes near the closed end come in. (A larger
    // shape is also a lighter bell under the stick, which then takes less:
    // these are kept near 1, the level comes from the stroke.)
    float shape[ModalSet::kModes] = {};
    const ModalSet::Def& d = set_.def(0);
    const double p = std::clamp(place, 0.0, 1.0);
    const bool top = p >= 0.5;
    const double u = top ? (p - 0.5) * 2 : p * 2;  // where within the zone, 0 .. 1
    // (PJ_COWBELL_EVEN=1, OrchestraReview Drums #8: keep mouth/body/crown within ~4-5 dB at equal
    // velocity while preserving top strokes' drier, brighter tonal contrast over the mouth; 0: as before.
    // 2026-12-27: by a faster swing of the light tip alone. The 11 g tip and the larger shapes of 2026-12-16 made the top
    // 1 - 2 dB louder than the open mouth, the accent, and took 3 - 4 dB of their contrast in colour.)
    static const bool kEven = knob("PJ_COWBELL_EVEN", 1) > 0;
    static const double kLowBody = knob("PJ_COWBELL_BODY_LOW", kEven ? 0.33 : 0.4),
                        kLowCrown = knob("PJ_COWBELL_CROWN_LOW", 0.2),
                        kHiTop = knob("PJ_COWBELL_TOP_HI", 1.0);
    const double low = top ? kLowBody + (kLowCrown - kLowBody) * u : 1 - 0.2 * u;
    for (int k = 0; k < d.n; ++k) {
      if (k >= kBellN) {
        shape[k] = float(top ? kHiTop * (0.5 + 0.5 * u) * (0.7 + 0.6 * std::fabs(std::cos((k - kBellN + 2) * kPi * where))) : 0.0);
        continue;
      }
      const double m = 1 + std::floor(kBellRatio[k] * 1.3);
      // (The stick's shaft lies across a few cm of the edge: no wall mode is
      // ever wholly at a node; the tip is a point, so a little more varied.)
      const double wall = top ? 0.4 + 1.0 * std::fabs(std::cos(m * kPi * where)) : 0.6 + 0.8 * std::fabs(std::cos(m * kPi * where));
      shape[k] = float(k < 4 ? low : wall);
    }
    set_.setExcitation(0, shape);
  }
}

void MetalPercModel::strike(double speed, double where) {
  excite(where);
  if (kind_ == kTriangle) {
    // A steel beater (20 g at its tip): steel on steel, crossed rods (Hertz,
    // K = 4/3 E* sqrt(R), R ~ 4 mm: ~9e9 N/m^1.5): over in tens of us.
    for (int fam = 0; fam < nVib_; ++fam)
      set_.strike(fam, 0.02, speed, 9e9, 1.5);
  } else {
    // A wooden stick's shaft on the iron edge (20 g at the shaft; hickory on
    // iron, stiff: K ~2e9 N/m^1.5, a contact of ~0.1 ms that reaches the
    // walls' modes at 2 - 4 kHz).
    set_.strike(0, knob("PJ_COWBELL_STICK", 0.02), speed, knob("PJ_COWBELL_K", 2e9), 1.5);
  }
}

void MetalPercModel::strikeBell(double speed, double where, double place, double mute) {
  const double p = std::clamp(place, 0.0, 1.0), mu = std::clamp(mute, 0.0, 1.0);
  // The hand: a finger on the broad face damps the mouth's breathing most
  // (the face moves most in it), the walls' modes less. Fully pressed: T60
  // ~0.1 s on the lowest four, ~0.25 s above; a kit's bell with tape inside
  // is about a third of that.
  static const double kLowT = knob("PJ_COWBELL_MUTE_LOW_T60", 0.1), kHiT = knob("PJ_COWBELL_MUTE_HI_T60", 0.25);
  float rate[ModalSet::kModes] = {};
  // (a light touch takes little: the loss grows as the pressure^1.5)
  const double press = mu * std::sqrt(mu);
  for (int k = 0; k < set_.def(0).n; ++k) rate[k] = float(press * 6.91 / (k < 4 ? kLowT : kHiT));
  set_.dampModes(0, mu > 0 ? rate : nullptr);
  excite(where, p);
  // The side of the stick (20 g at the edge, a ~0.1 ms contact) or the tip (lighter, ~7
  // g, and a stiffer local contact: a shorter one that reaches the walls'
  // high modes). The tip is further out on the stick than the shoulder: it
  // moves faster for the same swing (x 1.4).
  static const bool kEven = knob("PJ_COWBELL_EVEN", 1) > 0;
  static const double kTipSpeed = knob("PJ_COWBELL_TIP_SPEED", kEven ? 2.3 : 1.9),
                      kTipMass = knob("PJ_COWBELL_TIP", 0.007);
  const bool top = p >= 0.5;
  const double mass = top ? kTipMass : knob("PJ_COWBELL_STICK", 0.02), K = knob("PJ_COWBELL_K", 2e9) * (top ? 2 : 1);
  set_.strike(0, mass, speed * (top ? kTipSpeed : 1), K, 1.5);
}

void MetalPercModel::turn(double degrees, double seconds, bool held) {
  angTo_ = held ? degrees : 0;
  // (the hand turns it as the stick comes in: most of the way there at the stroke, the rest through the ring)
  static const double kAhead = knob("PJ_COWBELL_TURN_AHEAD", 0.9);
  if (held) ang_ += kAhead * (angTo_ - ang_);
  angA_ = held ? 1 - std::exp(-1 / (std::max(0.01, seconds) * fs())) : 1;
  swayAmp_ = held ? knob("PJ_COWBELL_SWAY", 4.0) : 0;
  if (!held) ang_ = 0;
}

void MetalPercModel::setHandDegree(double degree) {
  const double deg = std::clamp(degree, 0.0, 1.0);
  if (std::fabs(deg - handDeg_) < 1e-4) return;
  handDeg_ = deg;
  hand_ = deg >= 0.5;
  // The hand clasps the triangle: every mode dies within ~0.4 s (T60) at full clasp,
  // scaling smoothly as deg^2 for partial finger-damping (OrchestraReview Percussion #6).
  static const double rate = 6.91 / knobFrom("PJ_TRI_MUTE_T60", 0.4, 0, true, "a mute's T60, s");
  for (int i = 0; i < nVib_; ++i) set_.damp(i, deg * deg * rate);
}

void MetalPercModel::setHand(bool on) { setHandDegree(on ? 1.0 : 0.0); }

float MetalPercModel::sample() {
  float y = float(gain_) * set_.sample();
  float sideX = 0;
  if (kind_ == kCowbell) {
    // The crossover (direct form II transposed), then the upper band beamed:
    // along the mouth's axis full, off it down by PJ_COWBELL_BEAM (12) dB x
    // (1 - cos): -6 dB tipped up 60 degrees; turned, a little of it to the side.
    const double lo = xb_[0] * y + lp1_;
    lp1_ = xb_[1] * y - xa_[0] * lo + lp2_;
    lp2_ = xb_[2] * y - xa_[1] * lo;
    const double hi = y - lo;
    ang_ += (angTo_ - ang_) * angA_;
    sway_ += swayW_;
    if (sway_ > 2 * kPi) sway_ -= 2 * kPi;
    const double a = (ang_ + swayAmp_ * std::sin(sway_)) * (kPi / 180);
    static const double kBeam = knob("PJ_COWBELL_BEAM", 12.0) / 20 * std::log(10.0);
    const double g = std::exp(-kBeam * (1 - std::cos(a)));
    y = float(lo + g * hi);
    sideX = float(0.3 * sideDir_ * std::sin(a) * hi);
  }
  side_.push_back(float(gain_ * outScale()) * set_.side() + float(outScale()) * sideX);
  last_ = y;
  return finish(y);
}

void MetalPercModel::resetAir() {
  Tube::resetAir();
  set_.reset();
  hand_ = false;
  handDeg_ = 0;
  lp1_ = lp2_ = ang_ = angTo_ = 0;
  last_ = sd_ = 0;
  side_.clear();
}

const float* MetalPercModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

MetalPercPlayer::MetalPercPlayer(MetalPercModel& m) : Performer(m), m_(m) {}

double MetalPercPlayer::ur() { return 0.5 * (rng_.uniform() + 1); }

double MetalPercPlayer::speed(int velocity, double dynamics) {
  // ~ velocity^1.65: General MIDI's ~30 dB from 16 to 127 (a steel or hickory
  // contact this stiff hardly brightens with speed: the level alone carries it).
  static const double top = knob("PJ_MP_VMAX", 3.0), ex = knob("PJ_MP_VEXP", 1.65);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return top * fastPow(v, ex) * (0.75 + 0.5 * std::clamp(dynamics, 0.0, 1.0));
}

static bool kModRoll() {
  static const bool k = knob("PJ_TRI_MODROLL", 1) > 0;
  return k;
}

void MetalPercPlayer::hand() {
  if (m_.kind() == MetalPercModel::kTriangle) m_.setHandDegree(hold_ || clasped_ ? 1.0 : std::max(muteDeg_, mute_));
}

void MetalPercPlayer::rollStroke() {
  const double v = std::clamp(rollVel_, 1, 127) / 127.0;
  const double rate = 16.0 + 4.0 * v;  // 16..20 alternations/s
  rollSide_ ^= 1;
  // (adjacent inner faces near the top corner: u = 0.29 and 0.36, slight scatter, evened velocity)
  const double where = (rollSide_ ? 0.36 : 0.29) + 0.015 * (ur() - 0.5);
  // (a roll the wheel began: its depth the roll's level, about 11 dB from its start to the top. PJ_TRI_ROLLDEPTH 0: one level)
  static const bool kDepth = knob("PJ_TRI_ROLLDEPTH", 1) > 0;
  const double depth = kDepth && rollKey_ == 81 ? 0.3 + 0.8 * std::max(modWheel_, flutter_) : 1.0;
  m_.strike(depth * 0.72 * speed(rollVel_, std::clamp(dyn_ + breathCtl_, 0.0, 1.0)) * (1 + 0.04 * (ur() - 0.5)), where);
  rollNext_ = (1.0 / rate) * (1 + 0.06 * (ur() - 0.5));
}

void MetalPercPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  if (m_.kind() == MetalPercModel::kTriangle) {
    // (PJ_TRI_MUTE_DEGREE=1, OrchestraReview Percussion #6: CC 74 brightness below neutral 1.0
    // smoothly presses fingers onto the triangle from open (1.0 -> 0) to full clasp (0.5 -> 1); 0: off.)
    static const bool kDeg = knob("PJ_TRI_MUTE_DEGREE", 1) > 0;
    muteDeg_ = kDeg ? std::clamp((1.0 - brightness_) / 0.5, 0.0, 1.0) : 0.0;
    // 80: the hand clasps it (and chokes what rings); 82: held corner roll (16-20 alternations/s
    // between the two inner sides near the top corner, evened within +-1.5 dB; PJ_TRI_ROLL 1);
    // 81 (or any other key): open single stroke on the bottom side.
    static const bool kRoll = knob("PJ_TRI_ROLL", 1) > 0;
    const bool wheelRoll = kModRoll() && midi == 81 && std::max(modWheel_, flutter_) > 0.05;
    clasped_ = midi == 80;
    if (midi == 81) openKey_ = midi, openVel_ = velocity;
    hand();
    if ((kRoll && midi == 82) || wheelRoll) {
      rolling_ = true;
      rollKey_ = midi;
      rollVel_ = velocity;
      rollStroke();  // (its first here: a key let go before the next block is heard too)
      return;
    }
    if (midi == 80) { rolling_ = false; rollKey_ = -1; }
    // The bottom side: the middle third of the rod, a little elsewhere each time.
    m_.strike(speed(velocity, std::clamp(dyn_ + breathCtl_, 0.0, 1.0)) * (1 + 0.04 * (ur() - 0.5)), 0.42 + 0.12 * ur());
  } else {
    // Key 56 (and any key outside the player's strokes): the open mouth
    // stroke, General MIDI's one cowbell. Keys 60 .. 75: a stroke chosen by
    // the player (src/cowbellplan.h): 4 places x 4 mutes. The hand is never
    // exact: the place and the finger's pressure scatter a little.
    double place = 0.08 * ur(), mute = 0;
    const bool held = midi >= kCowbellStroke0 && midi < kCowbellStroke0 + 16, mounted = midi >= kCowbellMounted0 && midi < kCowbellMounted0 + 16;
    if (held || mounted) {
      const int c = midi - (held ? kCowbellStroke0 : kCowbellMounted0);
      // (0, 1: the mouth, at the edge's middle or further along it; 2, 3: the
      // top, on the body or at the crown; the scatter stays in its zone)
      static const double kPlace[4] = {0.06, 0.36, 0.62, 0.92};
      const int z = c / 4;
      place = std::clamp(kPlace[z] + 0.12 * (ur() - 0.5), z < 2 ? 0.0 : 0.5, z < 2 ? 0.49 : 1.0);
      mute = (c % 4) == 0 ? 0 : std::clamp((c % 4) / 3.0 + 0.1 * (ur() - 0.5), 0.0, 1.0);
    }
    // Held, the bell turns with the stroke: the top struck with the mouth
    // toward the listener, the mouth with it tipped up ~60 degrees; it is
    // nearly there as the stick lands and turns on through the ring (~70 ms), its partials projecting
    // differently as it goes.
    if (held) m_.turn(place < 0.5 ? 60 + 10 * (ur() - 0.5) : 8 * (ur() - 0.5), 0.07 * (0.7 + 0.6 * ur()), true);
    else m_.turn(0, 0.07, false);
    m_.strikeBell(speed(velocity, std::clamp(dyn_ + breathCtl_, 0.0, 1.0)) * 1.5 * (1 + 0.04 * (ur() - 0.5)), 0.2 + 0.6 * ur(), place, mute);
  }
}

void MetalPercPlayer::noteOff(int midi) {
  if (midi == openKey_) openKey_ = -1;
  if (m_.kind() == MetalPercModel::kTriangle && midi == rollKey_) {  // (82 let go under a roll that 81 has taken over: it goes on)
    rolling_ = false;
    rollKey_ = -1;
  }
}

void MetalPercPlayer::setHold(bool h) {
  hold_ = h;
  static const bool kHoldRel = knob("PJ_TRI_HOLD_REL", 1) > 0;
  if (h || kHoldRel) hand();
}

// (CC 64: until 2026-12-20 it clasped the triangle, which a player who wants it to ring presses it for.
// PJ_TRI_PEDAL_MUTE=1: as then.)
void MetalPercPlayer::sustainPedal(int cc) {
  static const bool kMute = knob("PJ_TRI_PEDAL_MUTE", 0) > 0;
  if (kMute || m_.kind() != MetalPercModel::kTriangle) setHold(cc >= 64);
}

// (CC 74 on the triangle: from 64 down the fingers press onto it by degrees, at 0 the full clasp; 64 and over: open)
void MetalPercPlayer::soundController(int cc, double v) {
  if (cc == 74 && m_.kind() == MetalPercModel::kTriangle) setBrightness(0.5 + 0.5 * std::min(1.0, v / 64.0));
}

void MetalPercPlayer::setMute(double x) {
  mute_ = std::clamp(x, 0.0, 1.0);
  hand();
}

void MetalPercPlayer::render(float* out, int n) {
  static const bool kDeg = knob("PJ_TRI_MUTE_DEGREE", 1) > 0;
  if (kDeg && m_.kind() == MetalPercModel::kTriangle) {
    const double d = std::clamp((1.0 - brightness_) / 0.5, 0.0, 1.0);
    if (std::fabs(d - muteDeg_) > 1e-4) {
      muteDeg_ = d;
      hand();
    }
  }
  if (m_.kind() == MetalPercModel::kTriangle && kModRoll() && openKey_ >= 0) {
    // (the wheel while key 81 is held: up over 0.05 the roll begins, down under 0.03 it ends)
    const double w = std::max(modWheel_, flutter_);
    if (!rolling_ && w > 0.05) rolling_ = true, rollKey_ = openKey_, rollVel_ = openVel_, rollNext_ = 0;
    else if (rolling_ && rollKey_ == openKey_ && w < 0.03) rolling_ = false, rollKey_ = -1;
  }
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double dt = m / fs_;
    tick(dt);
    if (rolling_ && m_.kind() == MetalPercModel::kTriangle) {
      rollNext_ -= dt;
      if (rollNext_ <= 0) rollStroke();
    }
    m_.process(out + i, m);
  }
  blowing_ = rolling_ || !m_.asleep();
}

}  // namespace pajupilli
