#include "scrapers.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "knob.h"
#include "vmath.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRho = 1.2;

// The guiro (research/scrapers_friction.md 1): notches 4 mm apart, 0.8 mm
// deep, each a gentle climb over three quarters of the spacing and a steep
// face; the tip (2 g) on the stick held by the hand's spring.
constexpr double kNotch = 0.004, kDepth = 0.0008, kClimb = 0.75;
// The notched length (m), x from the wide bottom (0) to the narrow top; the
// notches 5 mm apart at the bottom, 3 mm at the top (a linear taper).
constexpr double kGuiroL = 0.20, kS0 = 0.005, kS1 = 0.003;
constexpr double kTipM = 0.002, kHandK = 400, kTipDamp = 450;  // (the grip damps the stick: near critical)
constexpr double kContactK = 3e6, kContactLoss = 1.0;

// The surface's height at x and its slope: notches whose spacing tapers from
// kS0 to kS1 along the length (the count of notches below x is
// L / (kS1 - kS0) ln(s(x) / kS0)); idx: which notch.
double notch(double x, double* slope, int* idx = nullptr) {
  x = std::clamp(x, 0.0, kGuiroL);
  const double sp = kS0 + (kS1 - kS0) * x / kGuiroL;
  const double n = kGuiroL / (kS1 - kS0) * std::log(sp / kS0);
  double u = n - std::floor(n);
  if (idx) *idx = int(std::floor(n));
  if (u < kClimb) {
    *slope = kDepth / (kClimb * sp);
    return kDepth * u / kClimb;
  }
  *slope = -kDepth / ((1 - kClimb) * sp);
  return kDepth * (1 - (u - kClimb) / (1 - kClimb));
}

// The charrasca (research/scrapers_friction.md 6): a steel tube, notches 1.5 mm apart and 0.3 mm deep, a
// fork of three stiff wires (0.3 g each).
constexpr double kChS = 0.0015, kChDepth = 0.0003, kChClimb = 0.6;
constexpr double kWireM = 0.0003, kWireK = 350, kWireDamp = 450, kWireContactK = 1.2e7, kWireLoss = 0.5;
double chNotch(double x, double* slope) {
  double u = x / kChS;
  u -= std::floor(u);
  if (u < kChClimb) { *slope = kChDepth / (kChClimb * kChS); return kChDepth * u / kChClimb; }
  *slope = -kChDepth / ((1 - kChClimb) * kChS);
  return kChDepth * (1 - (u - kChClimb) / (1 - kChClimb));
}

// The charrasca's four strokes, as the owner's recordings play them: the way (m) and time (s), the speed's
// fall (1 - u)^fall, the press's swells (how many over the stroke, how deep), how late the second and the third
// wire land (s), the landing's and the press's share, the direction (up 1, down -1).
struct ChStroke {
  double len, dur, fall, swells, deep, late1, late2, land, press, dir;
};
constexpr ChStroke kChStroke[4] = {
    {0.026, 0.040, 1.2, 0.5, 0.6, 0.0001, 0.0003, 18, 0.5, -1},  // 0 down, short
    {0.300, 0.212, 0.0, 2.2, 0.3, 0.0003, 0.0008, 22, 1.9, 1},  // 1 the long one, two beats of the others
    {0.054, 0.098, 0.45, 1.05, 0.85, 0.0001, 0.0002, 24, 0.6, 1},  // 2 up, longer
    {0.038, 0.064, 1.2, 0.5, 0.5, 0.002, 0.011, 20, 0.6, -1},  // 3 down, winding down
};

// Its modes (Hz, the 60 dB decay in s, the gain), measured.
#include "charrasca_modes.inc"

// The cuica's head (2): goat skin 0.3 mm (0.39 kg/m^2), 4470 N/m (Statsenko
// et al.'s model), 18 cm across, the stick (4 g) at its centre. Its (0,n)
// modes at the centre, each with the stick's mass on it.
constexpr double kCuicaR = 0.09, kCuicaSigma = 0.39, kCuicaT = 4470, kStickM = 0.004;
constexpr double kJ0[6] = {2.4048, 5.5201, 8.6537, 11.7915, 14.9309, 18.0711};
constexpr double kJ1at[6] = {0.5191, -0.3403, 0.2715, -0.2325, 0.2065, -0.1877};  // J1(j0n)
constexpr double kHeadT60[6] = {0.45, 0.2, 0.14, 0.1, 0.08, 0.06};
constexpr double kMuS = 0.6, kMuD = 0.3, kMuV = 0.05;  // a damp cloth on bamboo
}  // namespace

// (0.8 m/s for the long stroke: its click rate meets the gourd's 330 Hz air at ~0.84 m/s on the average, the
// raised cosine's top 1.3 m/s over 4 mm notches; there the long stroke at velocity 112 stood 6-9 dB over its
// neighbours, and 127, faster still, fell 4 dB under it. The short stroke, over the upper notches and too
// short to build the air up as far, has no such peak; it fell 1.7 dB from velocity 120 to 127, at 0.94 m/s
// no more: 16 strokes a point)
double guiroSpeedCap(bool lng) {
  static const double kLong = knob("PJ_GUIRO_VCAP", 0.8), kShort = knob("PJ_GUIRO_VCAPSHORT", 0.94);
  return lng ? kLong : kShort;
}

double& charrascaTune() {
  static double st = 0;
  return st;
}

bool scraper(const Instrument& inst) {
  return std::strcmp(inst.name, "guiro") == 0 || std::strcmp(inst.name, "charrasca") == 0 || std::strcmp(inst.name, "cuica") == 0 ||
         std::strcmp(inst.name, "vibraslap") == 0 || std::strcmp(inst.name, "pea-whistle") == 0;
}

void Ring::set(double fs, double hz, double q, double gain) {
  const double r = std::exp(-kPi * hz / (q * fs)), w = 2 * kPi * hz / fs;
  cr = float(r * std::cos(w));
  ci = float(r * std::sin(w));
  g = float(gain);
  re = im = 0;
}

ScraperModel::ScraperModel(const Instrument& inst) : Tube(inst), dt_(1 / inst.fs) {
  const char* n = inst.name;
  kind_ = std::strcmp(n, "guiro") == 0 ? Kind::kGuiro
          : std::strcmp(n, "charrasca") == 0 ? Kind::kCharrasca
          : std::strcmp(n, "cuica") == 0 ? Kind::kCuica
          : std::strcmp(n, "vibraslap") == 0 ? Kind::kVibraslap
                                             : Kind::kWhistle;
  const double fs = inst.fs;
  // (the build's draws: each kind its own stream, the guiro's and the cuica's no longer one literal seed, 7771,
  // which the seed audit found alive twice in "Babalu")
  rng_.reseed(streamSeed(Stream::kScraperModel, uint64_t(kind_)));
  // The gourd: its cavity (a Helmholtz resonance) and the shell's few
  // resonances (thin, lossy); the tip's own click above them.
  const double body[6][3] = {{330, 12, 1.0}, {1150, 10, 0.55}, {1850, 12, 0.6}, {2600, 14, 0.7}, {3700, 16, 0.5}, {5200, 18, 0.35}};
  for (const auto& b : body) {
    gBody_.emplace_back();
    gBody_.back().set(fs, b[0], b[1], b[2]);
  }
  gClick_.set(fs, 6000, 2, 1);
  // The charrasca's sheet: the modes of the owner's recordings (steel, held in a hand).
  const double qx = knobFrom("PJ_CHARRASCA_Q", 1.0, 0, true, "a resonance's Q, x its own");
  const double size = std::pow(2.0, charrascaTune() / 12);  // (a smaller or larger tube of the same build: the same Q)
  for (const auto& b : kChModes) {
    mBody_.emplace_back();
    mBody_.back().set(fs, std::min(b[0] * size, 0.46 * fs), qx * kPi * b[0] * b[1] / 6.91, b[2]);
  }
  for (int i = 0; i < kTines; ++i) {
    tOff_[i] = 0.0061 * i + 0.0006 * (ur() - 0.5);
    tPress_[i] = 0.85 + 0.3 * ur();
  }
  // Each notch's ring: from ~0.9 kHz at the wide bottom to ~2.4 kHz at the
  // narrow top, each a little apart (a gourd is not even).
  {
    double sl;
    int nTop = 0;
    notch(kGuiroL, &sl, &nTop);
    Rng r(streamSeed(Stream::kScraperBuild));
    for (int i = 0; i <= nTop + 1; ++i) {
      const double a = std::min(1.0, double(i) / std::max(1, nTop));
      gNotchHz_.push_back(900 * fastPow(2400.0 / 900, a) * (1 + 0.06 * (r.unit() - 0.5)));
    }
  }
  // The cuica's head.
  for (int k = 0; k < kHead; ++k) {
    const double J1 = kJ1at[k];
    const double mh = kCuicaSigma * kPi * kCuicaR * kCuicaR * J1 * J1;  // its mass at the centre
    const double f0 = kJ0[k] / (2 * kPi * kCuicaR) * std::sqrt(kCuicaT / kCuicaSigma);
    hm_[k] = mh + kStickM;
    hw0_[k] = 2 * kPi * f0 * std::sqrt(mh / hm_[k]);  // the stick's mass lowers it
    hg_[k] = 6.91 / kHeadT60[k];
    hvol_[k] = 2 * kPi * kCuicaR * kCuicaR * J1 / kJ0[k];  // the volume it sweeps per m at the centre
  }
  // The vibraslap's box (wood) and pins (steel).
  const double box[3][3] = {{650, 8, 1.0}, {1350, 10, 0.8}, {2300, 12, 0.6}};
  for (const auto& b : box) {
    sBox_.emplace_back();
    sBox_.back().set(fs, b[0], b[1], b[2]);
  }
  const double pin[3][3] = {{3800, 40, 0.5}, {5100, 45, 0.4}, {6900, 50, 0.3}};
  for (const auto& p : pin) {
    sPin_.emplace_back();
    sPin_.back().set(fs, p[0], p[1], p[2]);
  }
  static constexpr double kPinSpread[kPins] = {0.87, 0.93, 0.98, 1.03, 1.08, 1.15};
  for (int i = 0; i < kPins; ++i) {
    for (int k = 0; k < 3; ++k) sPinEach_[i][k].set(fs, pin[k][0] * kPinSpread[i], pin[k][1], pin[k][2]);
    pGap_[i] = 1.0e-3 + 0.8e-3 * ur();
    pM_[i] = 0.4e-3 + 0.3e-3 * ur();
    px_[i] = (ur() - 0.5) * pGap_[i];
  }
  wNoise_.set(fs, 3200, 4, 1);
}

// (a blow-up reset: the first and the hundredth, as Voice::sayNotFinite)
void ScraperModel::sayReset() {
  if (++resets_ == 1 || resets_ == 100)
    std::fprintf(stderr, "%s: its state ran away and was reset%s\n", instrument().name, resets_ == 100 ? " (100 times by now)" : "");
}

double ScraperModel::ur() {
  return rng_.unit();
}

void ScraperModel::resetAir() {
  Tube::resetAir();
  for (Ring& r : gBody_) r.re = r.im = 0;
  for (Ring& r : mBody_) r.re = r.im = 0;
  for (int i = 0; i < kTines; ++i) tv_[i] = 0, ty_[i] = 1, tTouch_[i] = false;
  for (Ring& r : sBox_) r.re = r.im = 0;
  for (Ring& r : sPin_) r.re = r.im = 0;
  for (int i = 0; i < kPins; ++i)
    for (int k = 0; k < 3; ++k) sPinEach_[i][k].re = sPinEach_[i][k].im = 0;
  for (Ring& r : gRidge_) r.re = r.im = 0;
  gClick_.re = gClick_.im = wNoise_.re = wNoise_.im = 0;
  gLastF_ = mLast_ = 0;
  prevA_ = 0;
  gOn_ = gTouch_ = cOn_ = gRest_ = false;
  gHeld_ = 0;
  for (int k = 0; k < kHead; ++k) hx_[k] = hv_[k] = 0;
  sx_ = sv_ = 0;
  for (int i = 0; i < kPins; ++i) pv_[i] = 0;
  wp_ = wq_ = wBreath_ = wTarget_ = wt_ = wDur_ = 0;
  quiet_ = 0;
  last_ = 0;
  asleep_ = true;
}

void ScraperModel::scrape(double len, double dur, double press, bool connected) {
  // A new stroke the other way along the notches (up, then down), in pairs
  // over the lower notches, then the upper ones: low-low, high-high.
  gDir_ = -gDir_;
  len = std::min(len, 0.9 * kGuiroL);
  const bool high = (gCount_ / 2) % 2 == 1;
  ++gCount_;
  // Where it runs: around the low or the high third's middle (a long stroke
  // over most of it, wherever); connected, it goes on from where the stick
  // is (unless that would run off the end: then it is lifted and set there).
  const double mid = len > 0.5 * kGuiroL ? 0.5 * kGuiroL : (high ? 0.68 : 0.32) * kGuiroL;
  double x0 = mid - gDir_ * 0.5 * len;
  // (by the hand, which rests the stick on the notches after a joined stroke: the tip itself may hang just over one)
  bool stay = connected && gConnected_ && !gOn_ && gRest_;
  if (stay) {
    const double end = gx_ + gDir_ * len;
    if (end >= 0 && end <= kGuiroL && std::fabs(gx_ - x0) < 0.5 * kGuiroL) x0 = gx_;
    else stay = false;  // (set down anew, at the new place's height)
  }
  const bool moved = std::fabs(x0 - gx_) > 1e-4;
  gx_ = std::clamp(x0, 0.0, kGuiroL);
  gConnected_ = connected;
  gLen_ = len;
  gDur_ = std::max(dur, 0.01);
  gt_ = 0;
  gPress_ = press;
  if (moved) gOn_ = false;  // (set down anew where the stroke starts)
  // The hand holds the stick so that its tip, free, would sit press / k
  // below the ridges' tops: pressed lightly it skims them (and barely drops
  // into each notch), pressed hard it falls to the bottoms and beyond.
  gHand_ = kDepth - press / kHandK;
  double sl;
  if (stay) {
    // Joined: the tip is on the notches already and only turns round.
  } else if (connected) {
    gy_ = notch(gx_, &sl) + 2e-4;  // set down gently, just over the surface
    gvy_ = 0;
  } else {
    // Separate: the stick comes back down out of the air onto the notches,
    // landing with its own blow (harder strokes from higher and faster:
    // ~0.1 .. 0.6 m/s), then scrapes on.
    static const double kLand = knob("PJ_GUIRO_LAND", 1.0);
    const double v = kLand * (0.1 + 0.25 * std::sqrt(press));
    gy_ = notch(gx_, &sl) + 2e-3;
    gvy_ = -v;
  }
  gOn_ = true;
  gRest_ = false;
  gHeld_ = press;
  asleep_ = false;
  quiet_ = 0;
}

// The charrasca: the fork set down on the notches already moving, its wires one after another, and drawn along.
void ScraperModel::rake(int stroke, double press, double speed, double force, double soft) {
  const ChStroke& k = kChStroke[stroke];
  chKind_ = stroke;
  gDir_ = k.dir;
  gDur_ = k.dur / speed;
  gLen_ = k.len * (0.6 + 0.4 * force);
  gPress_ = press * k.press;
  gt_ = 0;
  gOn_ = true;
  gConnected_ = false;
  const double late[kTines] = {0, k.late1, k.late2};
  for (int i = 0; i < kTines; ++i) {
    const double w = late[i] * (0.7 + 0.6 * ur());
    tLate_[i] = w;
    tLand_[i] = k.land * force * (0.12 * soft + 0.3 * std::sqrt(press)) * (0.8 + 0.4 * ur());
  }
  gx_ = 0.2 + kChS * ur();
  asleep_ = false;
  quiet_ = 0;
}

void ScraperModel::rub(double speed, double grip, double dur, double thumb0, double thumb1, double damp) {
  cSpeed_ = speed;
  cGrip_ = grip;
  cDur_ = std::max(dur, 0.02);
  ct_ = 0;
  thumb0_ = thumb0;
  thumb1_ = thumb1;
  thumb_ = thumb0;
  cDamp_ = damp;
  cOn_ = true;
  asleep_ = false;
  quiet_ = 0;
}

void ScraperModel::slap(double speed) {
  // The palm slaps the ball: the wire swings the box (its speed added to
  // whatever swing is left); the slap's own knock on the box.
  // (The palm meets the swing that is left and takes most of it: a second
  // slap restarts the swing rather than piling onto it.)
  const double before = sv_;
  sv_ = speed + 0.3 * sv_;
  for (int i = 0; i < kPins; ++i) pv_[i] -= sv_ - before;  // (the pins stay behind: the box moves off them)
  for (Ring& r : sBox_) r.step(float(0.02 * speed));
  asleep_ = false;
  quiet_ = 0;
}

void ScraperModel::blow(double breath, double dur) {
  wTarget_ = std::clamp(breath, 0.0, 1.0);
  wDur_ = dur;
  wt_ = 0;
  if (std::fabs(wp_) < 1e-6 && std::fabs(wq_) < 1e-6) wp_ = 1e-4;  // the jet's first wobble
  asleep_ = false;
  quiet_ = 0;
}

float ScraperModel::guiro() {
  float F = 0;
  if (gOn_ || gTouch_ || std::fabs(gvy_) > 1e-4) {
    // The hand's stroke: a raised cosine of position over the stroke's time.
    double v = 0;
    if (gOn_) {
      v = gDir_ * kPi * gLen_ / (2 * gDur_) * std::sin(kPi * std::min(gt_ / gDur_, 1.0));
      gt_ += dt_;
      if (gt_ >= gDur_) {  // done: the stick lifts away, or (connected) rests on the notches
        gOn_ = false;
        if (!gConnected_) gHand_ = 0.01;
        else gRest_ = true;
      }
    }
    // The tip against the notches, four steps a sample (the contact is stiff).
    constexpr int kSub = 4;
    const double h = dt_ / kSub;
    double Fs = 0;
    for (int s = 0; s < kSub; ++s) {
      gx_ += v * h;
      double slope;
      int idx = 0;
      gx_ = std::clamp(gx_, 0.0, kGuiroL);
      const double sx = notch(gx_, &slope, &idx), pen = sx - gy_;
      double Fc = 0;
      if (pen > 0) {
        const double rate = slope * v - gvy_;  // the surface rising under the tip
        Fc = std::max(0.0, kContactK * std::pow(pen, 1.5) * (1 + kContactLoss * rate));
      }
      if (Fc > 0 && !gTouch_) {
        ++impacts_;
        // A new notch: its own ring takes the blows (the next of a few, so
        // the last ones ring on).
        if (idx != gNotch_ && !gNotchHz_.empty()) {
          gNotch_ = idx;
          gRing_ = (gRing_ + 1) & 3;
          static const double kQ = knobFrom("PJ_GUIRO_RIDGEQ", 18, 0, true, "a resonance's Q"), kG = knob("PJ_GUIRO_RIDGE", 0.8);
          gRidge_[gRing_].set(1 / dt_, gNotchHz_[std::clamp(idx, 0, int(gNotchHz_.size()) - 1)], kQ, kG);
        }
      }
      gTouch_ = Fc > 0;
      const double a = (-kHandK * (gy_ - gHand_) + Fc) / kTipM - kTipDamp * gvy_;
      gvy_ += a * h;
      gy_ += gvy_ * h;
      Fs += Fc;
    }
    F = float(Fs / kSub);
    if (!gOn_ && gy_ > kDepth + 2e-3) { gTouch_ = false; gvy_ = 0; }  // the stick is off
  }
  // The force on the gourd (less the hand's steady press) into its cavity and
  // shell; the tip's click (the force's change) above.
  static const float kOut = float(knob("PJ_GUIRO_OUT", 0.0013));
  // (resting on the notches the press is whatever the notch gives: let go into silence within ~20 ms, no step as the
  // stroke ends and no steady push after it)
  static const double kLetGo = 1 - std::exp(-dt_ / 0.005);
  if (gRest_) gHeld_ += (F - gHeld_) * kLetGo;
  const float f = F - float(gOn_ ? gPress_ : gRest_ ? gHeld_ : 0.0);
  float y = 0;
  for (Ring& r : gBody_) y += r.step(f);
  for (int k = 0; k < 4; ++k) y += gRidge_[k].step(k == gRing_ ? f : 0.0f);
  y += 0.15f * gClick_.step(F - gLastF_);
  gLastF_ = F;
  return kOut * y;
}

// The fork over the tube's notches: three wires, each climbing and dropping by itself, so the train is
// three interleaved, the buzz rougher and brighter than the stick's.
float ScraperModel::charrasca() {
  double F = 0;
  bool any = gOn_;
  for (int i = 0; i < kTines; ++i) any |= tTouch_[i] || std::fabs(tv_[i]) > 1e-4;
  if (any) {
    const ChStroke& k = kChStroke[chKind_];
    double v = 0;
    if (gOn_) {
      const double u = std::min(gt_ / gDur_, 1.0);
      v = gDir_ * gLen_ / gDur_ * (k.fall + 1) * std::pow(1 - u, k.fall);
      gHand_ = kChDepth - gPress_ / kWireK * (1 + k.deep * std::cos(2 * kPi * k.swells * u)) * (1 - 0.6 * u * u * u * u);
      gt_ += dt_;
      if (gt_ >= gDur_) gOn_ = false;
    }
    if (!gOn_) gHand_ = 0.01;
    constexpr int kSub = 8;
    const double h = dt_ / kSub;
    for (int i = 0; i < kTines; ++i)
      if (gOn_ && tLate_[i] >= 0) {
        // (still in the air: it comes down when its time is, faster than it would fall)
        tLate_[i] -= dt_;
        double sl;
        if (tLate_[i] < 0) { ty_[i] = chNotch(gx_ + tOff_[i], &sl) + 5e-5; tv_[i] = -tLand_[i]; tTouch_[i] = false; }
      }
    for (int s = 0; s < kSub; ++s) {
      gx_ += v * h;
      for (int i = 0; i < kTines; ++i) {
        if (gOn_ && tLate_[i] >= 0) continue;
        double slope;
        const double pen = chNotch(gx_ + tOff_[i], &slope) - ty_[i];
        double Fc = 0;
        if (pen > 0) Fc = std::max(0.0, kWireContactK * pen * std::sqrt(pen) * (1 + kWireLoss * (slope * v - tv_[i])));
        if (Fc > 0 && !tTouch_[i]) ++impacts_;
        tTouch_[i] = Fc > 0;
        tv_[i] += ((-kWireK * tPress_[i] * (ty_[i] - gHand_) + Fc) / kWireM - kWireDamp * tv_[i]) * h;
        ty_[i] += tv_[i] * h;
        F += Fc;
      }
    }
    F /= kSub;
    if (!gOn_)
      for (int i = 0; i < kTines; ++i)
        if (ty_[i] > kChDepth + 2e-3) { tTouch_[i] = false; tv_[i] = 0; }
  }
  // (the sheet radiates as its acceleration: driven by the force's change)
  static const float kOut = float(knob("PJ_CHARRASCA_OUT", 0.0021)), kSheet = float(knob("PJ_CHARRASCA_SHEET", 4.0));
  const float f = float(F), df = kSheet * (f - mLast_);
  float y = 0;
  for (Ring& r : mBody_) y += r.step(df);
  y += kChClick * gClick_.step(df);
  mLast_ = f;
  return kOut * y;
}

float ScraperModel::cuica() {
  // The thumb: the pitch's ratio along the stroke (smoothly), and after it
  // held where it ended.
  double u = 0, Fn = 0;
  if (cOn_) {
    const double s = std::min(ct_ / cDur_, 1.0);
    const double e = s * s * (3 - 2 * s);
    thumb_ = thumb0_ + (thumb1_ - thumb0_) * e;
    // Open: push in and pull out (one full swing of the cloth); mute: one pull.
    u = cSpeed_ * (thumb0_ > 1.5 ? std::sin(kPi * s) : std::sin(2 * kPi * s));
    Fn = cGrip_ * std::min(1.0, 5 * std::sin(kPi * s));  // the grip: on at once, eased at the ends
    ct_ += dt_;
    if (ct_ >= cDur_) cOn_ = false;
  }
  // The head's free step, then the friction solved against it (as a bow: the
  // force that keeps the stick with the cloth if static friction can, else the
  // sliding friction at the speed it leaves).
  double vf[kHead], vc = 0, Y = 0;
  for (int k = 0; k < kHead; ++k) {
    const double w = hw0_[k] * thumb_ * thumbBend_, g = hg_[k] * cDamp_;
    vf[k] = hv_[k] + dt_ * (-w * w * hx_[k] - 2 * g * hv_[k]);
    vc += vf[k];
    Y += dt_ / hm_[k];
  }
  double F = 0;
  if (Fn > 0) {
    const double Fstick = (u - vc) / Y;
    if (std::fabs(Fstick) <= kMuS * Fn) {
      F = Fstick;
    } else {
      const double sg = Fstick > 0 ? 1 : -1;
      double lo = 0, hi = kMuS * Fn;
      for (int it = 0; it < 24; ++it) {
        const double m = 0.5 * (lo + hi);
        const double dv = std::fabs(u - vc - Y * sg * m);
        const double mu = kMuD + (kMuS - kMuD) / (1 + dv / kMuV);
        if (m < Fn * mu) lo = m; else hi = m;
      }
      F = sg * 0.5 * (lo + hi);
    }
  }
  double acc = 0;
  for (int k = 0; k < kHead; ++k) {
    const double v1 = vf[k] + dt_ * F / hm_[k];
    acc += hvol_[k] * (v1 - hv_[k]) / dt_;
    hv_[k] = v1;
    hx_[k] += dt_ * v1;
  }
  // The head's volume acceleration, radiated from the open drum: Pa at 1 m.
  const double p = kRho / (4 * kPi) * acc;
  const double y = 0.5 * (p + prevA_);  // (a half-sample smoothing of the acceleration)
  prevA_ = p;
  return float(y);
}

float ScraperModel::vibraslap() {
  // The wire's swing (22 Hz, 30 dB down in 1.4 s, 60 in 2.8), the box on it.
  static const double w = 2 * kPi * 22, g = 6.91 / 1.4 / 2;
  const double a = -w * w * sx_ - 2 * g * sv_;
  sv_ += a * dt_;
  sx_ += sv_ * dt_;
  // The pins fly free inside; the box's walls catch them (restitution 0.45).
  // (PJ_VIBRASLAP_PINS=1: each pin excites its own detuned 3-mode metallic ring bank so the six
  // teeth clatter at distinct pitches rather than sharing one identical 3-mode chord; 0: shared sPin_.)
  static const bool kPerPin = knob("PJ_VIBRASLAP_PINS", 1) > 0;
  float in = 0, pin = 0, pinEach[kPins] = {};
  for (int i = 0; i < kPins; ++i) {
    pv_[i] -= a * dt_;  // (in the box's frame the box's acceleration acts on them)
    px_[i] += pv_[i] * dt_;
    const double half = 0.5 * pGap_[i];
    if (std::fabs(px_[i]) > half && px_[i] * pv_[i] > 0) {
      const double J = pM_[i] * 1.45 * std::fabs(pv_[i]);
      pv_[i] = -0.45 * pv_[i];
      px_[i] = px_[i] > 0 ? half : -half;
      ++impacts_;
      in += float(J);
      const float pj = float(J * (0.6 + 0.8 * ur()));
      pin += pj;
      pinEach[i] = pj;
    }
  }
  static const float kOut = float(knob("PJ_VIBRASLAP_OUT", 25));
  float y = 0;
  for (Ring& r : sBox_) y += r.step(in);
  if (kPerPin) {
    for (int i = 0; i < kPins; ++i)
      for (int k = 0; k < 3; ++k) y += sPinEach_[i][k].step(pinEach[i]);
  } else {
    for (Ring& r : sPin_) y += r.step(pin);
  }
  return kOut * y;
}

float ScraperModel::whistle() {
  // The breath: up in 8 ms, held, away in 15 ms.
  wt_ += dt_;
  const double target = wt_ < wDur_ ? wTarget_ : 0.0;
  wBreath_ += (target - wBreath_) * (1 - std::exp(-dt_ / (target > wBreath_ ? 0.008 : 0.015)));
  const double b = wBreath_;
  // The pea: blown round the chamber, faster with more breath, unevenly.
  peaRate_ += (22 + 18 * b - peaRate_) * 0.001 + 0.3 * (ur() - 0.5);
  peaPh_ += 2 * kPi * peaRate_ * dt_;
  const double fm = 1 + 0.025 * std::sin(peaPh_), am = 1 + 0.25 * std::sin(peaPh_ + 1);
  // The cavity driven by the jet (a self-sustained oscillator: the jet gives
  // energy while the swing is small, saturates as it grows), two steps a
  // sample. Its pressure in Pa at 1 m: ~2 Pa rms blown hard (100 dB).
  // (The jet's turbulence drives the cavity too: there is always a little
  // to grow from, and the saturation never chokes the start.)
  const double A0 = std::max(1.0 * std::pow(b, 2.5), 1e-3);
  // Breath-driven pitch rise (PJ_WHISTLE_PITCH=1): harder blowing sharpens the jet-edge tone
  // (~+55 c from soft release to full blast, anchored at mf b=0.65); 0: fixed 3200 Hz as before.
  static const double kPitchRise = knob("PJ_WHISTLE_PITCH", 1.0);
  const double breathPitch = kPitchRise > 0 ? std::exp2(0.55 * kPitchRise * (b - 0.65) / 12.0) : 1.0;
  const double w = 2 * kPi * 3200 * breathPitch * fm, Q = 25, kappa = 0.2;
  const double h = dt_ / 2;
  for (int s = 0; s < 2; ++s) {
    const double drive = kappa * w * (b * am - std::min(wp_ * wp_ / (A0 * A0), 4.0));
    const double acc = -w * w * wp_ - (w / Q - drive) * wq_ + 30.0 * w * b * A0 * (2 * ur() - 1);
    wq_ += acc * h;
    wp_ += wq_ * h;
  }
  if (!std::isfinite(wp_) || std::fabs(wp_) > 50) { wp_ = wq_ = 0; sayReset(); }
  const float noise = wNoise_.step(float(0.004 * b * (2 * ur() - 1)));
  // (The cavity's mouth is not symmetric: a little second harmonic.)
  return float(wp_ + 0.3 * wp_ * wp_ / A0 * (b > 0.05 ? 1 : 0)) + noise;
}

float ScraperModel::sample() {
  if (asleep_) return finish(0);
  float y = 0;
  switch (kind_) {
    case Kind::kGuiro: y = guiro(); break;
    case Kind::kCuica: y = cuica(); break;
    case Kind::kVibraslap: y = vibraslap(); break;
    case Kind::kWhistle: y = whistle(); break;
    case Kind::kCharrasca: y = charrasca(); break;
  }
  if (!std::isfinite(y)) { resetAir(); y = 0; sayReset(); }
  last_ = y;
  const bool busy = gOn_ || cOn_ || (kind_ == Kind::kWhistle && wt_ < wDur_);
  if (std::fabs(y) < 1e-5f && !busy) {
    if (++quiet_ > int(0.3 / dt_)) asleep_ = true;
  } else {
    quiet_ = 0;
  }
  return finish(y);
}

ScraperPlayer::ScraperPlayer(ScraperModel& m) : Performer(m), m_(m) {}

double ScraperPlayer::ur() {
  return rng_.unit();
}

void ScraperPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  const double v = std::clamp(velocity, 1, 127) / 127.0, j = 1 + 0.08 * (ur() - 0.5);
  switch (m_.kind()) {
    case ScraperModel::Kind::kGuiro: {
      // 74 the long stroke, 73 the short one; harder: faster and pressed
      // harder (deeper drops).
      const bool lng = midi == 74 || (midi != 73 && midi % 2 == 0);
      // (The short stroke 80 % longer than first set, at the same speed: the
      // same click rate over more notches.)
      const double len = (lng ? 0.15 : 0.063) * j;
      double dur = (lng ? 0.24 : 0.099) * (1.8 - 1.2 * v) * j;
      // (guiroSpeedCap, PJ_GUIRO_VCAP m/s: the stroke no faster on the average than this, so the click rate
      // of the long one stays under the gourd's air's 330 Hz; past it a harder stroke came out softer (the long one at
      // velocity 127 4 dB under 112). The short one's, PJ_GUIRO_VCAPSHORT, by its level alone. Above it (velocity ~108
      // up the long, ~119 the short) a harder stroke is a deeper press alone. 0: as before)
      if (const double cap = guiroSpeedCap(lng); cap > 0) dur = std::max(dur, len / cap);
      // Soft strokes are joined (the stick stays on, the next goes on from
      // where it is); harder ones are separate, the stick lifted between them.
      static const double kJoin = knob("PJ_GUIRO_JOIN", 50);
      // (for measuring the stroke's level over its press and time: PJ_GUIRO_TPRESS N, PJ_GUIRO_TDUR s)
      static const double kTPress = knob("PJ_GUIRO_TPRESS", 0), kTDur = knob("PJ_GUIRO_TDUR", 0);
      m_.scrape(len, kTDur > 0 ? kTDur * j : dur, kTPress > 0 ? kTPress * j : (0.005 + 4.0 * fastPow(v, 2.3)) * j, velocity <= kJoin);
      break;
    }
    case ScraperModel::Kind::kCharrasca: {
      // 73 down, 74 up, 75 down winding down, 76 the long one (of two strokes' time).
      static const int kOf[4] = {0, 2, 3, 1};
      // (Soft strokes barely touch: under PJ_CHARRASCA_SOFTV (0.6, velocity 76) the press and the fork's
      // landing fall by (v / that)^PJ_CHARRASCA_SOFTEXP (2) besides. Above it as before: there the wires,
      // pressed, follow the notches' falling ramps and land on each bottom at the ramp's own speed, so the
      // press hardly matters and the drawing's speed sets the level; with the press's floor (0.1) and the
      // landing's (0.12 of its blow) the softest stroke was only 17 dB (up) and 12 dB (long) under the
      // hardest, where the other scrapers span ~30. 2026-12-05; PJ_CHARRASCA_SOFTEXP=0: as before.)
      static const double kSoftV = knob("PJ_CHARRASCA_SOFTV", 0.6), kSoftExp = knob("PJ_CHARRASCA_SOFTEXP", 2.0);
      const double q = std::pow(std::min(1.0, v / kSoftV), kSoftExp);
      m_.rake(kOf[std::clamp(midi - 73, 0, 3)], (0.1 + 1.5 * fastPow(v, 1.7)) * q * j, 0.92 + 0.1 * v + 0.08 * (ur() - 0.5), (0.25 + 0.95 * v) * j, q);
      break;
    }
    case ScraperModel::Kind::kCuica: {
      // 79 open: a push-pull, the thumb easing up about five semitones at the
      // end ("oo-wah"); 78 mute: a short pull, the thumb pressing (an octave
      // up, damped).
      const bool open = midi != 78;
      // (The grip grows with the cloth's speed, as a bow's force must with its
      // speed: too light for the speed, the stick slips twice a period, an
      // octave up, or slides without catching.)
      const double speed = (0.01 + 0.32 * fastPow(v, 1.8)) * j, grip = (0.6 + 24 * speed) * j;
      if (open) m_.rub(speed, grip, 0.34 * j, 1.0, 1.33, 1.0);
      else m_.rub(speed, grip, 0.13 * j, 1.9, 2.0, 3.0);
      break;
    }
    case ScraperModel::Kind::kVibraslap:
      m_.slap((0.08 + 2.1 * std::pow(v, 2.0)) * j);
      break;
    case ScraperModel::Kind::kWhistle: {
      // 72 long, 71 short; the breath from the velocity. The long one is blown as long as the key is
      // held (a samba apito's held call, a referee's long blast), at least its 0.45 s, at most 6 s
      // (PJ_WHISTLE_HOLD 0: always 0.45 s, as before).
      static const bool kHold = knob("PJ_WHISTLE_HOLD", 1) > 0;
      m_.blow((0.27 + 0.73 * v) * std::min(j, 1.0), midi == 71 ? 0.11 : kHold ? 6.0 : 0.45);
      break;
    }
  }
}

void ScraperPlayer::noteOff(int midi) {
  static const bool kHold = knob("PJ_WHISTLE_HOLD", 1) > 0;
  if (kHold && midi == 72 && note_ == 72 && m_.kind() == ScraperModel::Kind::kWhistle) m_.unblow(0.45);
}

void ScraperPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  static const bool kCuicaBend = knob("PJ_CUICA_BEND", 1) > 0;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    if (kCuicaBend && m_.kind() == ScraperModel::Kind::kCuica)
      m_.setThumbBend(std::exp2((2.0 * roll_ + 5.0 * std::max(0.0, breathCtl_)) / 12.0));
    m_.process(out + i, m);
  }
  blowing_ = !m_.asleep();
}

}  // namespace pajupilli
