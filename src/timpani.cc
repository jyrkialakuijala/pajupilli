#include "timpani.h"

#include <algorithm>
#include <atomic>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

#include "director.h"
#include "knob.h"
#include "rng.h"
#include "vmath.h"
#include "maqam.h"
#include "band.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRho = 1.2, kC = 343.0;
constexpr double kSigma = 0.26;  // the Mylar film, 0.19 mm (kg/m^2)

// The drums (research/timpani.md 12.2): head radius (m), the keys they take.
struct Size { double inch, radius; int lo, hi; };
constexpr Size kSizes[] = {
    {32, 0.406, 36, 44}, {29, 0.368, 45, 49}, {26, 0.330, 50, 54}, {23, 0.292, 55, 58}, {20, 0.254, 59, 64},
};
// (PJ_TIMP_WINDOWS, 1: F3 and F#3 move to the 23 in. drum and Bb3 to the 20 in. so each key sits
// in its kettle's sweet spot (research/timpani.md 1.1) instead of over-stretching the 26 and 23,
// and the (1,1) dipole decay saturates smoothly above ka = 0.95 instead of hitting a 0.6 s cliff
// across F3-D4. 0: the old windows and ka^8 with 0.6 s floor.)
bool timpWindows() {
  static const bool k = knob("PJ_TIMP_WINDOWS", 1) > 0;
  return k;
}
const Size& drumSize(int index) {
  static constexpr Size kSweet[] = {
      {32, 0.406, 36, 44}, {29, 0.368, 45, 49}, {26, 0.330, 50, 52}, {23, 0.292, 53, 57}, {20, 0.254, 58, 64},
  };
  const int i = std::clamp(index, 0, 4);
  return timpWindows() ? kSweet[i] : kSizes[i];
}
double mainT60(double ka) {
  if (!timpWindows()) return std::max(0.6, 1 / (0.25 + 0.83 * std::pow(ka, 8)));
  constexpr double ka0 = 0.95;
  if (ka <= ka0) return 1 / (0.25 + 0.83 * std::pow(ka, 8));
  static const double r0 = 0.83 * std::pow(ka0, 8), s0 = 8 * 0.83 * std::pow(ka0, 7);
  constexpr double kCap = 0.95;
  return 1 / (0.25 + r0 + kCap * (1 - std::exp(-s0 * (ka - ka0) / kCap)));
}

// Head material (research/timpani.md 12.3; OrchestraReview Percussion #5; PJ_TIMP_HEAD):
// 0 / "mylar" (default in modern/dry -seq), 1 / "calf" (even 2-3 s decays, stronger high-mode film loss, gentler stretch),
// 2 / "goat" (Viennese: even 2-3 s decays, stronger (1,1), cleaner inharmonics).
// Under PJ_TIMP_ERA_HEAD=1, unset PJ_TIMP_HEAD auto-selects goat in Baroque/Classical (pieceEra 1..2),
// calf in Romantic (pieceEra 3), and mylar in modern/dry -seq (pieceEra 0); 0 restores mylar always.
int timpHeadKind() {
  static const int kExplicit = [] {
    const std::string w = knobWord("PJ_TIMP_HEAD");
    if (w.empty() || w == "auto") return -1;
    if (w == "mylar" || w == "0") return 0;
    if (w == "calf" || w == "1") return 1;
    if (w == "goat" || w == "2") return 2;
    std::fprintf(stderr, "PJ_TIMP_HEAD=%s: not auto, mylar (0), calf (1) or goat (2): auto used\n", w.c_str());
    return -1;
  }();
  if (kExplicit >= 0) return kExplicit;
  static const bool kEraHead = knob("PJ_TIMP_ERA_HEAD", 1) > 0;
  if (!kEraHead) return 0;
  const int era = pieceEra();
  return (era == 1 || era == 2) ? 2 : era == 3 ? 1 : 0;
}

// The pitched family's measured ratios, (1,1) .. (6,1) [T] (2.3).
constexpr double kFamily[] = {1.0, 1.50, 1.98, 2.44, 2.90, 3.37};

// A mode's ratio to the (1,1) on the drum, from its ideal-membrane ratio: measured where there is
// a measurement (2.1, 2.2), otherwise the ideal one stretched by the air riding on the head, whose
// load falls with frequency (the effective density 0.26 + 0.09 (4 / r)^2 against the (1,1)'s
// 0.61: 12.1, a fixed point).
double ratioOf(int m, int n, double ideal) {
  if (n == 1 && m >= 1 && m <= 6) return kFamily[m - 1];
  struct Fixed { int m, n; double r; };
  static constexpr Fixed kFixed[] = {{0, 2, 1.65}, {0, 3, 2.70}, {1, 2, 2.05}, {2, 2, 2.80}, {3, 2, 3.27}, {1, 3, 3.38}, {4, 2, 3.80}};
  for (const Fixed& f : kFixed)
    if (f.m == m && f.n == n) return f.r;
  double r = ideal * 1.3;
  for (int it = 0; it < 8; ++it) r = ideal * std::sqrt(0.61 / (0.26 + 0.09 * (4 / r) * (4 / r)));
  return r;
}

double midiHz(double midi) { return tunedHz(midi); }
}  // namespace

bool timpaniInstrument(const Instrument& inst) { return std::strcmp(inst.name, "timpani") == 0; }

Kettle::Kettle(double fs, int index) : fs_(fs), dt_(1 / fs) {
  const Size& z = drumSize(index);
  radius_ = z.radius;
  lo_ = z.lo;
  hi_ = z.hi;
  pan_ = 0.12 * (index - 2);  // (the low drums on the left, as the audience sees an American setup's mirror)
  // The head's tension: the bare film's (1,1) where the loaded one is at the middle of the drum's
  // range (only the modes' count and the stretch depend on it: their frequencies are set below).
  const double fMid = midiHz(0.5 * (z.lo + z.hi));
  const int headKind = timpHeadKind();
  const double sigma = headKind == 1 ? 0.30 : headKind == 2 ? 0.28 : kSigma;
  const double sig11 = sigma + 0.35 * radius_ / 0.33;
  const double fBare = fMid * std::sqrt(sig11 / sigma);
  HeadSpec h;
  h.radius = radius_;
  h.sigma = sigma;
  const double c = 2 * kPi * radius_ * fBare / 3.832;
  h.tension = sigma * c * c;
  static const double kModes = knob("PJ_TIMP_MODES", 500);
  h.top = std::clamp(std::sqrt(kModes) * c / (kPi * radius_), 600.0, 4000.0);
  h.airMass = 0;
  h.split = headKind == 2 ? 0.0025 : 0.004;  // (a well-cleared head: 12.1; Viennese goat cleaner)
  h.stretch = knob("PJ_TIMP_STRETCH", 9e5) * (headKind == 1 ? 0.5 : headKind == 2 ? 0.7 : 1.0);
  // Route kettle head mode-split seed through streamSeed (PJ_TIMP_STREAMSEED=1, OrchestraReview Percussion #12; 0 restores 61 + index).
  static const bool kTimpSeed = knob("PJ_TIMP_STREAMSEED", 1) > 0;
  h.seed = kTimpSeed ? streamSeed(Stream::kTimpaniHead, uint32_t(index)) : 61 + uint32_t(index);
  head_.reset(new Membrane(fs, h));
  const int n = head_->modes();
  // Localized 3-fingertip hand-damping pad at the playing spot (0.75 R, pi) so hand muting damps
  // antinodal modes rapidly while letting nodal modes decay naturally (PJ_TIMP_PATCH=1).
  static const bool kTimpPatch = knob("PJ_TIMP_PATCH", 1) > 0;
  if (kTimpPatch && n > 0) {
    const double rPad = 0.75 * radius_, dTh = 0.035 / std::max(rPad, 0.05);
    std::vector<float> tmp(n), sum2(n, 0.0f);
    for (int f = -1; f <= 1; ++f) {
      head_->shape(rPad, kPi + f * dTh, tmp.data());
      for (int k = 0; k < n; ++k) sum2[k] += tmp[k] * tmp[k];
    }
    double p11 = 0;
    int n11 = 0;
    for (int k = 0; k < n; ++k)
      if (head_->diameters(k) == 1 && head_->circles(k) == 1) { p11 += sum2[k]; ++n11; }
    p11 = n11 > 0 ? p11 / n11 : 1.0;
    if (p11 > 1e-12) {
      std::vector<float> padW(n);
      for (int k = 0; k < n; ++k) padW[k] = float(std::clamp(0.18 + 0.82 * (sum2[k] / p11), 0.18, 2.5));
      head_->setPadWeights(padW.data());
    }
  }
  ideal_.resize(n);
  for (int k = 0; k < n; ++k) ideal_[k] = head_->frequency(k) / head_->split(k) / fBare;
  for (Mallet& ml : mallet_) ml.phi.assign(n, 0.0f);
  hzTo_.assign(n, 0.0);
  tTo_.assign(n, 0.0);
  mass_.assign(n, 1.0);
  for (int e = 0; e < 2; ++e) {
    wRe_[e].assign((n + 15) / 16 * 16, 0.0f);
    wIm_[e].assign((n + 15) / 16 * 16, 0.0f);
  }
  tune(fMid);
}

void Kettle::tune(double f11, int every, double glide) {
  if (f11 == f11_) return;
  glideEvery_ = std::max(1, every);
  glideSec_ = glide;
  f11_ = f11;
  retune();
}

void Kettle::retune() {
  Membrane& h = *head_;
  const int n = h.modes();
  static const double kDecay = knob("PJ_TIMP_DECAY", 1.0);
  const double air = radius_ / 0.33;  // (the air's share scales with the head)
  // The main tone's decay first: the fifth and the octave are held at least 1.5 and 2.1 times it
  // (the fits below were made at ka under ~1.6: at a small drum's top, beyond their data, they
  // fell under the main tone; 12.3's table for B3 and F#3 keeps them ~1.5 and ~2.1 times).
  const double ka11 = 2 * kPi * f11_ * radius_ / kC;
  const double tMain = mainT60(ka11);
  for (int k = 0; k < n; ++k) {
    const int m = h.diameters(k), c = h.circles(k);
    double hz, sigRef;
    if (m == 0 && c == 1) {  // the kettle's air spring holds it: it hardly follows the tuning
      hz = 65 * 0.35 / radius_ + 0.46 * f11_;
      sigRef = 0.31;
    } else {
      const double r = ratioOf(m, c, ideal_[k]);
      hz = r * f11_;
      sigRef = 0.61 * (ideal_[k] / r) * (ideal_[k] / r);
    }
    const double sig = std::max(kSigma, kSigma + (sigRef - kSigma) * air);
    // Its decay (3.1, 12.3): ka the mode's wavenumber times the radius.
    const double ka = 2 * kPi * hz * radius_ / kC;
    const double t31 = 1 / (0.085 + 0.0045 * std::pow(ka, 6));
    double t;
    if (m == 0) {
      t = (c == 1 && f11_ < 80) ? 0.7 : 0.3;
    } else if (c == 1) {
      const double t3 = std::max(t31, 2.1 * tMain);
      if (m == 1) t = mainT60(ka);
      else if (m == 2) t = std::max(1.5 * tMain, 1 / (0.083 + 0.036 * std::pow(ka, 6)));
      else if (m == 3) t = t3;
      else t = std::clamp(std::min(t3, 4.5) * 0.9 * fastPow(0.85, m - 4), 0.8, 4.5);
    } else {
      t = m == 1 && c == 2 ? 1.2 : m == 2 && c == 2 ? 0.7 : 0.5;
      // (The (1,2) as it radiates (PJ_TIMP_12DECAY, 1; 0: 1.2 s at every pitch, as before 2026-12-11):
      // Christian's 26 in. drum held it 2.5 s at ka 1.82 (the 145 Hz tuning) and 0.5 s at ka 2.07
      // (172 Hz), 12.3's 0.5-1 s; between them log-linear, 1.2 s at most, 0.5 at least. At a small
      // drum's top the fixed 1.2 s outlasted the main tone (0.6 s) twice over: C4 and D4's (1,2), a
      // 3.5 % stretched octave, rang 29-31 dB over it, clanging.)
      static const bool k12 = knob("PJ_TIMP_12DECAY", 1) > 0;
      if (k12 && m == 1 && c == 2) t = std::clamp(2.5 * std::pow(0.2, (ka - 1.82) / 0.25), 0.5, 1.2);
    }
    const int headKind = timpHeadKind();
    if (headKind > 0) {
      if (c == 1 && m >= 1 && m <= 3) {
        const double base = t * (m == 1 ? 1.25 : 1.0);
        const double add = headKind == 1 ? 0.08 + 0.00035 * hz : 0.06 + 0.00028 * hz;
        t = std::min(headKind == 1 ? 2.8 : 3.0, 1 / (1 / std::max(base, 0.1) + add));
      } else if (c > 1) {
        t *= headKind == 2 ? 0.65 : 0.75;  // (skin heads damp inharmonic partials faster, goat most cleanly)
      } else if (m >= 4) {
        t = 1 / (1 / std::max(t, 0.1) + (headKind == 1 ? 0.0006 : 0.00045) * hz);
      }
    }
    if (hz > 600) t = std::min(t, std::max(0.15, 600 / hz));
    if (m == 1 && c == 1) t11_ = t * kDecay;
    hzTo_[k] = hz;
    tTo_[k] = t * kDecay;
    mass_[k] = sig / kSigma;
    h.setMode(k, hz, tTo_[k], mass_[k]);
  }
  h.update();
  // The far field toward the hall (+x: the player stands at -x and strikes the near side), at
  // 1 m: a baffled head's p = rho / (2 pi) d/dt of its surface's speed, each patch's phase by its
  // place along the direction; the two channels 12 degrees either side, 10 degrees up.
  static const double kThump = knob("PJ_TIMP_THUMP", 1.0);
  const int kR = 12, kT = 32;
  std::vector<float> ph(n);
  std::vector<std::complex<double>> g[2] = {std::vector<std::complex<double>>(n), std::vector<std::complex<double>>(n)};
  const double el = 10 * kPi / 180, az[2] = {12 * kPi / 180, -12 * kPi / 180};
  for (int ir = 0; ir < kR; ++ir)
    for (int it = 0; it < kT; ++it) {
      const double r = radius_ * (ir + 0.5) / kR, th = 2 * kPi * (it + 0.5) / kT;
      const double dA = 2 * kPi * r * (radius_ / kR) / kT;
      h.shape(r, th, ph.data());
      const double x = r * std::cos(th), y = r * std::sin(th);
      for (int e = 0; e < 2; ++e) {
        const double along = std::cos(el) * (x * std::cos(az[e]) + y * std::sin(az[e]));
        for (int k = 0; k < n; ++k) {
          const double kk = 2 * kPi * h.frequency(k) / kC;
          g[e][k] += double(ph[k]) * dA * std::polar(1.0, kk * along);
        }
      }
    }
  for (int e = 0; e < 2; ++e) {
    wReTo_[e].assign((n + 15) / 16 * 16, 0.0f);
    wImTo_[e].assign((n + 15) / 16 * 16, 0.0f);
    const int headKind = timpHeadKind();
    for (int k = 0; k < n; ++k) {
      const double goat11 = headKind == 2 && h.diameters(k) == 1 && h.circles(k) == 1 ? 1.25 : 1.0;
      const double s = kRho / (2 * kPi) * (h.diameters(k) == 0 ? kThump : goat11), w = 2 * kPi * h.frequency(k);
      // (the term g v: Re g times the speed, and Im g times the speed a quarter period on, w q)
      wReTo_[e][k] = float(s * g[e][k].real());
      wImTo_[e][k] = float(-s * g[e][k].imag() * w);
    }
  }
  // (Sympathetic coupling: modal effective area of the pitched (1,1)..(3,1) modes by acoustic reciprocity.)
  symp_.clear();
  for (int k = 0; k < n; ++k) {
    const int m = h.diameters(k), c = h.circles(k);
    if (c == 1 && m >= 1 && m <= 3) {
      const double wr = 0.5 * (wReTo_[0][k] + wReTo_[1][k]);
      const double wi = 0.5 * (wImTo_[0][k] + wImTo_[1][k]);
      const double w = std::max(1.0, 2 * kPi * hzTo_[k]);
      symp_.push_back({k, float((2 * kPi / kRho) * std::hypot(wr, wi / w))});
    }
  }
  // The pedal on a ringing head: every mode glides to its new frequency and decay, and the weights
  // to the new ones, in a few ms (at once, the modes' acceleration and the sound's slope would
  // jump: a click). A still head takes the new tuning at once.
  static const double kPedal = knob("PJ_TIMP_PEDAL", 5) * 1e-3;
  glideLen_ = asleep_ || hzCur_.empty() ? 0 : std::max(0, int((glideSec_ >= 0 ? glideSec_ : kPedal) * fs_));
  if (glideLen_ > 0) {
    hzFrom_ = hzCur_;
    tFrom_ = tCur_;
    hzLog_.resize(size_t(n));
    tLog_.resize(size_t(n));
    for (int k = 0; k < n; ++k) {
      hzLog_[k] = std::log(hzTo_[k] / hzFrom_[k]);
      tLog_[k] = std::log(tTo_[k] / tFrom_[k]);
    }
    for (int e = 0; e < 2; ++e) {
      wReFrom_[e] = wRe_[e];
      wImFrom_[e] = wIm_[e];
    }
    glideAt_ = glideTick_ = 0;
    for (int k = 0; k < n; ++k) h.setMode(k, hzCur_[k], tCur_[k], mass_[k]);
    h.update();
  } else {
    hzCur_ = hzTo_;
    tCur_ = tTo_;
    for (int e = 0; e < 2; ++e) {
      wRe_[e] = wReTo_[e];
      wIm_[e] = wImTo_[e];
    }
    rebase();
  }
}

// One step of the pedal's glide (every 4 samples): a raised-cosine path, each mode's frequency and
// decay geometrically, the weights linearly; the last sum taken again with the new weights.
void Kettle::glide() {
  Membrane& h = *head_;
  const int n = h.modes();
  glideAt_ = std::min(glideLen_, glideAt_ + glideEvery_);
  const double u = 0.5 - 0.5 * std::cos(kPi * glideAt_ / glideLen_);
  for (int k = 0; k < n; ++k) {
    hzCur_[k] = hzFrom_[k] * std::exp(u * hzLog_[k]);
    tCur_[k] = tFrom_[k] * std::exp(u * tLog_[k]);
    h.setMode(k, hzCur_[k], tCur_[k], mass_[k]);
  }
  h.update();
  const float fu = float(u);
  for (int e = 0; e < 2; ++e)
    for (int k = 0; k < n; ++k) {
      wRe_[e][k] = wReFrom_[e][k] + fu * (wReTo_[e][k] - wReFrom_[e][k]);
      wIm_[e][k] = wImFrom_[e][k] + fu * (wImTo_[e][k] - wImFrom_[e][k]);
    }
  rebase();
  if (glideAt_ >= glideLen_) glideLen_ = 0;
}

// The sound is the difference of the weighted sum from one sample to the next: after new weights
// (a retune on a ringing head) or a cleared head, the last sum is taken again with what is now,
// or the change of the weights themselves would sound as a one-sample click.
void Kettle::rebase() {
  const Membrane& h = *head_;
  const int n = h.modes();
  const float *q = h.q(), *v = h.v();
  for (int e = 0; e < 2; ++e) {
    const float *a = wRe_[e].data(), *b = wIm_[e].data();
    float s = 0;
    for (int k = 0; k < n; ++k) s += a[k] * v[k] + b[k] * q[k];
    prev_[e] = s;
  }
}

void Kettle::reset() {
  head_->reset();
  for (Mallet& ml : mallet_) {
    ml.on = false;
    ml.lastX = 0;
  }
  if (glideLen_ > 0) {  // (the pedal on its way: it arrives. Left between, the next stroke at that pitch found it "tuned")
    hzCur_ = hzTo_;
    tCur_ = tTo_;
    for (int e = 0; e < 2; ++e) {
      wRe_[e] = wReTo_[e];
      wIm_[e] = wImTo_[e];
    }
    for (int k = 0; k < head_->modes(); ++k) head_->setMode(k, hzCur_[k], tCur_[k], mass_[k]);
    head_->update();
  }
  glideLen_ = 0;
  quiet_ = 0;
  rebase();
}

void Kettle::stroke(double speed, double r, double theta, double hard) {
  if (mallet_[lastMallet_].on && mallet_[lastMallet_].lastX > 0) lastMallet_ ^= 1;
  Mallet& ml = mallet_[lastMallet_];
  ml.hard = hard;
  Membrane& h = *head_;
  static const bool kTimpPatch = knob("PJ_TIMP_PATCH", 1) > 0;
  const double r0 = std::clamp(r, 0.0, 0.95) * radius_;
  if (kTimpPatch) {
    // 2.5 cm circular felt contact patch (5-point disk quadrature): spatially averages short-wavelength
    // modes (k * patchR > 1) that a felt timpani ball cannot excite as a mathematical point.
    const double pr = 0.0125, rMax = 0.96 * radius_;
    const double dTh = pr / std::max(r0, 0.03);
    const double pts[5][3] = {
        {r0, theta, 0.40},
        {std::clamp(r0 - pr, 0.0, rMax), theta, 0.15},
        {std::clamp(r0 + pr, 0.0, rMax), theta, 0.15},
        {r0, theta - dTh, 0.15},
        {r0, theta + dTh, 0.15},
    };
    const int nm = h.modes();
    std::vector<float> tmp(nm);
    std::fill(ml.phi.begin(), ml.phi.end(), 0.0f);
    for (const auto& pt : pts) {
      h.shape(pt[0], pt[1], tmp.data());
      const float w = float(pt[2]);
      for (int k = 0; k < nm; ++k) ml.phi[k] += w * tmp[k];
    }
  } else {
    h.shape(r0, theta, ml.phi.data());
  }
  double g = 0;
  for (int k = 0; k < h.modes(); ++k) g += double(ml.phi[k]) * ml.phi[k];
  ml.sG = dt_ * dt_ * g;
  ml.zs = h.height(ml.phi.data()) + 0.05e-3;  // (thrown from just over the head where it is now)
  ml.vs = -std::fabs(speed);
  // The felt's loss (Hunt-Crossley): ~15 % of the stroke's energy, a restitution of ~0.92.
  ml.lambda = 0.12 / std::max(0.05, std::fabs(speed));
  ml.lastX = 0;
  ml.on = true;
  ml.age = 0;
  asleep_ = false;
  quiet_ = 0;
}

void Kettle::damp(bool on) {
  if (on) {
    // Three fingertips on the playing spot: the main tone down 60 dB in ~0.12 s, over 40 ms.
    handTo_ = std::max(1.0, t11_ / 0.12);
    handCount_ = 0;
  } else if (handTo_ != 1 || handX_ != 1) {
    handTo_ = handX_ = 1;
    head_->setDamping(1);
  }
}

void Kettle::sympathize(float pressure) {
  if (handTo_ > 1.5 || std::fabs(pressure) < 1e-5f || symp_.empty()) return;
  const float p = std::clamp(pressure, -20.0f, 20.0f);
  if (asleep_) { asleep_ = false; quiet_ = 0; }
  float* f = head_->force();
  for (const SympMode& sm : symp_) f[sm.idx] += sm.gain * p;
}

float Kettle::sample(float& side) {
  side = 0;
  if (asleep_) return 0;
  Membrane& h = *head_;
  if (glideLen_ > 0 && (glideTick_++ % glideEvery_) == 0) glide();
  if (handX_ != handTo_ && ++handCount_ % 64 == 0) {
    const double step = fastPow(handTo_, 64.0 / (0.04 * fs_));
    handX_ = std::min(handTo_, handX_ * step);
    h.setDamping(handX_);
  }
  for (Mallet& ml : mallet_) {
    if (!ml.on) continue;
    // Mallet hardness preset (PJ_TIMP_MALLET: auto/medium, soft, hard, wood/leather, or numeric
    // stiffness scale; OrchestraReview Percussion #9): varies felt stiffness, exponent and mass
    // while keeping default medium identical to the calibrated 28 g felt.
    struct MalletSpec { double kScale, mScale; };
    static const MalletSpec kMal = []() -> MalletSpec {
      const std::string m = knobWord("PJ_TIMP_MALLET");
      if (m.empty() || m == "auto" || m == "medium") return {1.0, 1.0};
      if (m == "soft" || m == "flannel") return {0.35, 1.18};
      if (m == "hard" || m == "staccato") return {4.0, 0.85};
      if (m == "wood" || m == "leather" || m == "hip") return {25.0, 0.68};
      const char* end = nullptr;
      double s = 0;
      if (parseDoubleC(m.c_str(), &end, &s) && !*end && std::isfinite(s)) return {std::clamp(s, 0.1, 40.0), 1.0};
      std::fprintf(stderr, "PJ_TIMP_MALLET=%s: not auto, medium, soft, hard, wood or a stiffness 0.1 .. 40: medium used\n", m.c_str());
      return {1.0, 1.0};
    }();
    static const double kK = knob("PJ_TIMP_K", 1.6e8) * kMal.kScale;
    static const double kA = knob("PJ_TIMP_ALPHA", 2.54);
    static const double kM = knob("PJ_TIMP_MASS", 0.028) * kMal.mScale;
    const double hh = h.height(ml.phi.data()), hv = h.speed(ml.phi.data());
    const double free = (hh - ml.zs) + dt_ * (hv - ml.vs), G = ml.sG + dt_ * dt_ / kM;
    double f = 0, x = 0;
    if (free > 0) {
      auto force = [&](double xx) {
        const double rate = (xx - ml.lastX) / dt_;
        return kK * ml.hard * fastPow(xx, kA) * std::max(0.0, 1 + ml.lambda * rate);
      };
      double lo = 0, hi = free;
      for (int it = 0; it < 30; ++it) {
        const double mid = 0.5 * (lo + hi);
        if (mid + G * force(mid) > free) hi = mid; else lo = mid;
      }
      x = 0.5 * (lo + hi);
      f = force(x);
    }
    ml.lastX = x;
    ml.vs += dt_ * f / kM;
    ml.zs += dt_ * ml.vs;
    if (f > 0) h.push(ml.phi.data(), float(-f));
    // The quick rebound: gone. After 30 ms the hand takes the mallet away; one still pressed into
    // the head (a slow stroke on a head swinging up under it) is lifted off at 0.5 m/s, not
    // taken out of it in one sample (its force would stop at once: a click).
    const bool late = ++ml.age > int(0.03 * fs_);
    if (late && f > 0) ml.vs = std::max(ml.vs, 0.5);
    if (f == 0 && (late || ml.vs > 0)) ml.on = false;
  }
  h.step();
  const int n = h.modes();
  const float *q = h.q(), *v = h.v();
  float y[2];
  for (int e = 0; e < 2; ++e) {
    const float *a = wRe_[e].data(), *b = wIm_[e].data();
    float s = 0;
    for (int k = 0; k < n; ++k) s += a[k] * v[k] + b[k] * q[k];
    y[e] = (s - prev_[e]) * float(fs_);
    prev_[e] = s;
  }
  const float mono = 0.5f * (y[0] + y[1]);
  side = 0.5f * (y[0] - y[1]) + float(pan_) * mono;
  if (!std::isfinite(mono)) {
    static std::atomic<long> lost{0};  // (silenced here, so the voice never sees it: said here, the first and the hundredth)
    const long l = ++lost;
    if (l == 1 || l == 100)
      std::fprintf(stderr, "a kettledrum's model ran out of numbers (at %.1f Hz): set still (%ld by now)\n", f11_, l);
    reset();
    asleep_ = true;
    side = 0;
    return 0;
  }
  if (std::fabs(mono) < 1e-7f && !stickOn()) {
    if (++quiet_ > int(0.3 * fs_)) {
      asleep_ = true;
      reset();
      damp(false);
    }
  } else {
    quiet_ = 0;
  }
  return mono;
}

TimpaniModel::TimpaniModel(const Instrument& inst) : Tube(inst) {
  for (int i = 0; i < 5; ++i) k_.push_back(std::make_unique<Kettle>(inst.fs, i));
}

void TimpaniModel::resetAir() {
  Tube::resetAir();
  for (auto& k : k_) {
    k->reset();
    k->damp(false);
  }
}

bool TimpaniModel::asleep() const {
  for (const auto& k : k_)
    if (!k->asleep()) return false;
  return true;
}

const float* TimpaniModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

float TimpaniModel::sample() {
  static const float g = float(knob("PJ_TIMP_OUT", 1.0 / 16));
  // (PJ_TIMP_SYMP, 1: weak acoustic/stand sympathetic coupling between undamped kettles' (1,1)..(3,1)
  // modes; scale 0.10 keeps round-trip loop gain < -18 dB at exact unison and puts A2 (2,1) -> D3 (1,1)
  // near -38 dB; off when a kettle is damped. OrchestraReview Percussion #11. 0: independent kettles.)
  static const float kSymp = float(knob("PJ_TIMP_SYMP", 1.0)) * 0.10f;
  float y = 0, s = 0, out[8] = {};
  const int nk = std::min(int(k_.size()), 8);
  for (int i = 0; i < nk; ++i) {
    float side = 0;
    out[i] = k_[i]->sample(side);
    y += out[i];
    s += side;
  }
  if (kSymp > 0) {
    for (int i = 0; i < nk; ++i) {
      float inc = 0;
      for (int j = 0; j < nk; ++j)
        if (j != i && out[j] != 0) inc += out[j] / float(0.8 + 0.5 * std::abs(i - j));
      if (inc != 0) k_[i]->sympathize(kSymp * inc);
    }
  }
  last_ = g * y;
  side_.push_back(g * float(outScale()) * s);
  return finish(last_);
}

TimpaniPlayer::TimpaniPlayer(TimpaniModel& m) : Performer(m), m_(m) {
  std::fill(drumOf_, drumOf_ + 128, -1);
  std::fill(dampAt_, dampAt_ + 8, -1.0);
  std::fill(lastStroke_, lastStroke_ + 8, -1.0);
  std::fill(rollKey_, rollKey_ + 8, -1);
  std::fill(heldKey_, heldKey_ + 8, -1);
  std::fill(ownerKey_, ownerKey_ + 8, -1);
}

bool TimpaniPlayer::struckShape(StruckShape* s) const {
  s->name = m_.instrument().name, s->pieces = m_.kettles();
  for (int i = 0; i < m_.kettles(); ++i) s->size.push_back(float(m_.kettle(i).lo())), s->size.push_back(float(m_.kettle(i).hi()));
  return m_.kettles() == 5;
}

void TimpaniPlayer::struckNow(StruckFrame* f) const {
  f->ring.resize(size_t(m_.kettles()));
  for (int i = 0; i < std::min(7, m_.kettles()); ++i) {
    f->ring[size_t(i)] = float(m_.kettle(i).t60Main()), f->hand[i] = handOn_[i];
    f->tune[i] = float(69 + 12 * std::log2(std::max(20.0, m_.kettle(i).pitch()) / 440));
  }
}

double TimpaniPlayer::ur() { return rng_.unit(); }

int TimpaniPlayer::drumFor(int midi) {
  for (int i = 0; i < 5; ++i)
    if (midi <= drumSize(i).hi) return i;
  return 4;
}

// What each drum's pedal reaches: the usual compass (32 in. D2-A2, 29 F2-C3, 26 Bb2-F3, 23 D3-A3,
// 20 F3-C4), with its own keys above (C2 on the 32, the 20's top to E4).
static constexpr int kReach[5][2] = {{36, 45}, {41, 49}, {46, 54}, {50, 58}, {53, 64}};

// The drum for a key as the timpanist chooses: its own (the table above) when tuned to it; a drum
// whose pedal reaches the key and is tuned to it already; its own when that one is quiet; while it
// still rings at another pitch (struck within half its main tone's T60, no hand on it), a quiet
// drum whose pedal reaches the key, the nearest in size; else its own, retuned under its ring. So two pitches in one drum's keys (C2 and F2, the tonic and the
// dominant) ring on two drums (PJ_TIMP_SPREAD 0: always the key's own drum).
int TimpaniPlayer::chooseDrum(int midi) {
  const int home = drumFor(midi);
  static const bool kSpread = knob("PJ_TIMP_SPREAD", 1) > 0;
  const double f = midiHz(midi);
  auto tunedTo = [&](int d) { return std::fabs(std::log2(unbent(d) / f)) * 1200 < 20; };  // (by ear: within 20 c)
  auto ringing = [&](int d) {
    const Kettle& k = m_.kettle(d);
    return !k.asleep() && !handOn_[d] && lastStroke_[d] >= 0 && now_ - lastStroke_[d] < 0.5 * k.t60Main();
  };
  if (!kSpread || tunedTo(home)) return home;
  // (A key once moved stays where it went while that drum keeps its tuning, as a player keeps a
  // note on one kettle through a passage.)
  int best = -1;
  for (int d = 0; d < 5; ++d)
    if (d != home && midi >= kReach[d][0] && midi <= kReach[d][1] && tunedTo(d) && (best < 0 || std::abs(d - home) < std::abs(best - home))) best = d;
  if (best >= 0) return best;
  if (!ringing(home)) return home;
  for (int d = 0; d < 5; ++d)
    if (d != home && midi >= kReach[d][0] && midi <= kReach[d][1] && !ringing(d) && (best < 0 || std::abs(d - home) < std::abs(best - home))) best = d;
  return best >= 0 ? best : home;
}

double TimpaniPlayer::malletSpeed(int velocity) {
  // research/timpani.md 12.5: pp 0.3-0.7 m/s .. fff 8-11, between the bands' ends in the log.
  static const double kV = knob("PJ_TIMP_VMAX", 1.0);
  static constexpr double kVel[] = {1, 24, 44, 62, 80, 100, 118, 127};
  static constexpr double kSpd[] = {0.3, 0.7, 1.3, 2.2, 3.5, 5.5, 8.0, 11.0};
  const double v = std::clamp(double(velocity), 1.0, 127.0);
  int i = 0;
  while (i < 6 && v > kVel[i + 1]) ++i;
  const double u = (v - kVel[i]) / (kVel[i + 1] - kVel[i]);
  return kV * std::exp(std::log(kSpd[i]) + u * (std::log(kSpd[i + 1]) - std::log(kSpd[i])));
}

// The two hands' differences x (timpani.h).
static const double kHands = knob("PJ_TIMP_HANDS", 1.0);

double TimpaniPlayer::rollRate(int d) const {
  const double level = std::clamp(dyn_ + breathCtl_, 0.0, 1.0);
  return 10 * fastPow(m_.kettle(d).pitch() / 110, 0.4) * (0.85 + 0.35 * level);
}

void TimpaniPlayer::strike(int d, double speed, double r, double theta, double hard) {
  Kettle& k = m_.kettle(d);
  k.damp(false);
  handOn_[d] = false;
  holdDamp_[d] = false;
  dampAt_[d] = -1;
  k.stroke(speed, r, theta, hard);
  struck(d, std::min(1.0, speed / malletSpeed(127)), r);
  lastStroke_[d] = now_;
}

// The drum's pitch by ear (the owner, 2026-11-26: struck pitched instruments "should tune with
// jyrki-spectral usually"): the head's pitched family, the (m,1) modes at their measured ratios
// 1 : 1.50 : 1.98 : 2.44 : 2.90 : 3.37 (research/timpani.md), the principal strongest, pulled to the
// band's partials, within PJ_TIMP_TUNE_LIM cents (15; PJ_BARS_TUNE 0: none).
double TimpaniPlayer::earCents(int midi) const {
  static const bool kTune = knob("PJ_BARS_TUNE", 1) > 0;
  static const double kLim = knob("PJ_TIMP_TUNE_LIM", 15);
  if (!kTune || !band_ || tunedToMaqam()) return 0;
  static const double kR[6] = {1.0, 1.50, 1.98, 2.44, 2.90, 3.37}, kW[6] = {1.0, 0.8, 0.55, 0.35, 0.22, 0.14};
  double pl[6], pw[6], pk[6];
  for (int i = 0; i < 6; ++i) pl[i] = std::log2(kR[i]), pw[i] = kW[i], pk[i] = kR[i];
  BandListener me;
  me.self = self_;
  me.f0 = midiHz(midi);
  me.pl = pl;
  me.pw = pw;
  me.pk = pk;
  me.np = 6;
  if (const BandNote* own = band_->find(self_, midi)) {
    me.at = own->at;
    me.pitch = own->pitch;
  } else {
    me.at = band_->now();
    me.pitch = midi;
  }
  double w = 0;
  const double c = bandPull(*band_, me, &w);
  return w > 0 ? std::clamp(c, -kLim, kLim) : 0.0;
}

// The pitch a drum is tuned to with the wheel at rest: what the wheel has bent it by, taken off.
double TimpaniPlayer::unbent(int d) const { return bent_[d] != 0 ? m_.kettle(d).pitch() * std::exp2(-bent_[d] / 1200) : m_.kettle(d).pitch(); }

void TimpaniPlayer::noteOn(int midi, int velocity) {
  if (midi < 0 || midi > 127) return;  // (no such key: the lists below are a key each)
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  const int d = chooseDrum(midi);
  Kettle& k = m_.kettle(d);
  const double f0 = midiHz(midi);
  // (the same key again on a drum already tuned to it, by ear or not: the pedal left where it is,
  // a roll's strokes on one head; a new key: the pedal set by ear)
  const bool same = std::fabs(std::log2(unbent(d) / f0)) * 1200 < 20;
  const double f = same ? unbent(d) : f0 * std::exp2(earCents(midi) / 1200);
  cents_[midi & 127] = 1200 * std::log2(f / f0);
  static const bool kBend = knob("PJ_TIMP_BEND", 1) > 0;
  if (kBend) {
    bendDrum_ = d;
    bendBase_ = f;
    if (!same || bent_[d] != bendNow_) k.tune(bendBase_ * std::exp2(bendNow_ / 1200));
    bent_[d] = bendNow_;
  } else {
    k.tune(f);
  }
  if (pend_[d].due >= 0) {  // (a written roll's stroke still waiting: it goes now)
    strike(d, pend_[d].speed, pend_[d].r, pend_[d].th, pend_[d].hard);
    pend_[d].due = -1;
  }
  // The spot (12.5): r/a 0.80 at pp to 0.69 at fff, +-1 cm; the two hands a little apart.
  static const double kSpot = knob("PJ_TIMP_SPOT", 1.0);
  const double a = kSizes[d].radius, gap = now_ - lastStroke_[d];
  const bool rolled = same && lastStroke_[d] >= 0 && gap < 0.14;  // (a written-out roll)
  const double r = kSpot * (0.80 - 0.11 * std::clamp((velocity - 12) / 111.0, 0.0, 1.0)) + (rolled ? 0.03 : 0.02) * (ur() - 0.5) / a;
  // (the same key again: the other hand; another key: the leading hand)
  if (midi != lastKey_) hand_ = 0;
  lastKey_ = midi;
  // The hands: a little apart for single strokes; in a roll 12 cm apart round the ring.
  const double half = rolled ? 0.06 / (r * a) : 0.12;
  const double th = kPi + (hand_ ? half : -half) + (rolled ? 0.1 : 0.06) * (ur() - 0.5);
  // The two hands are not alike (timpani.h): the spot, the speed, the mallet. The same key again:
  // the other hand; another key: the leading hand. In quiet rolls (PJ_TIMP_PP_ROLL=1,
  // OrchestraReview Percussion #16), ease hand asymmetry down toward Viennese pp evenness while
  // keeping full lively alternation from mf up (0: fixed kHands at all dynamics).
  static const bool kPpRoll = knob("PJ_TIMP_PP_ROLL", 1) > 0;
  double hEff = kHands;
  if (rolled && kPpRoll) {
    const double u = std::clamp((velocity - 18.0) / 54.0, 0.0, 1.0);
    hEff *= 0.20 + 0.80 * u * u * (3.0 - 2.0 * u);
  }
  const double hs = hand_ ? 1 : -1;
  const double r2 = r + 0.02 * hEff * hs, hard = fastPow(1.3, -hEff * hs), handSpeed = 1 - 0.04 * hEff * hs;
  hand_ ^= 1;
  const double level = 0.85 + 0.3 * std::clamp(dyn_, 0.0, 1.0);
  double speed = malletSpeed(velocity) * (1 + 0.04 * (ur() - 0.5)) * level;
  if (rolled) {
    // Evened (the file's velocities followed slowly, +-6 % at random: ~+-0.5 dB), and each
    // stroke a few ms late (up to 8 % of the spacing, at most 8 ms).
    evenSpeed_[d] = evenSpeed_[d] > 0 ? 0.6 * evenSpeed_[d] + 0.4 * speed : speed;
    speed = evenSpeed_[d] * (1 + 0.12 * (ur() - 0.5));
    pend_[d] = {now_ + std::min(0.008, 0.08 * gap) * ur(), speed * handSpeed, r2, th, hard};
  } else {
    evenSpeed_[d] = speed;
    strike(d, speed * handSpeed, r2, th, hard);
  }
  lastStroke_[d] = now_;
  onAt_[midi] = now_;
  drumOf_[midi] = d;
  ownerKey_[d] = midi;
  for (int o = 0; o < m_.kettles(); ++o)  // (the key moved to another drum: its roll on the old one is over)
    if (o != d && heldKey_[o] == midi) heldKey_[o] = rollKey_[o] = -1;
  // Clashing-kettle automatic muffling (PJ_TIMP_MUFFLE_CLASH=1, OrchestraReview Percussion #11):
  // when striking kettle d, damp any other unrolled kettle tuned a semitone or tritone away so
  // sympathetic ring never muddies the new harmony (0: leave neighbouring kettles open).
  static const bool kMuffleClash = knob("PJ_TIMP_MUFFLE_CLASH", 1) > 0;
  if (kMuffleClash) {
    for (int o = 0; o < m_.kettles(); ++o) {
      if (o == d || handOn_[o] || rollKey_[o] >= 0) continue;
      const double op = m_.kettle(o).pitch();
      if (op <= 0) continue;
      // (drum against drum: at another concert pitch than 440 Hz, both are off the keys alike)
      const int apart = int(std::lround(12.0 * std::log2(k.pitch() / op)));
      const int pc = (apart % 12 + 12) % 12;
      if (pc == 1 || pc == 6 || pc == 11) {
        if (pend_[o].due >= 0) {  // (a written roll's stroke still waiting there: it goes before the hand, not after)
          strike(o, pend_[o].speed, pend_[o].r, pend_[o].th, pend_[o].hard);
          pend_[o].due = -1;
        }
        m_.kettle(o).damp(true);
        handOn_[o] = true;
        dampAt_[o] = -1;
      }
    }
  }
  // A held key's roll: with the mod wheel (CC 1) or flutter up at once; or, with PJ_TIMP_ROLL, after 0.6 s held.
  // (PJ_TIMP_MODROLL=1: answer MIDI CC 1 modWheel_ as well as flutter_; 0: flutter_ only, as before.)
  // (begun and ended while the key is held: heldRoll)
  heldKey_[d] = midi;
  rollKey_[d] = -1;
  rollVel_[d] = velocity;
  heldRoll(d);
}

// Whether the key held on this drum rolls now: begun when the wheel comes up under it (or its time has come), ended when
// the wheel goes down. (Until 2026-12-22 only the wheel at the key's stroke was read.)
void TimpaniPlayer::heldRoll(int d) {
  static const bool kHeldRoll = knob("PJ_TIMP_ROLL", 0) > 0, kModRoll = knob("PJ_TIMP_MODROLL", 1) > 0;
  const int key = heldKey_[d];
  if (key < 0) return;
  const bool wheel = std::max(flutter_, kModRoll ? modWheel_ : 0.0) > 0.05;
  if (!wheel && !(kHeldRoll && now_ - onAt_[key] >= 0.6 - 1e-6)) {
    rollKey_[d] = -1;
  } else if (rollKey_[d] < 0) {
    rollKey_[d] = key;
    rollNext_[d] = std::max(now_, wheel ? lastStroke_[d] + 1 / rollRate(d) : now_);
  }
}

void TimpaniPlayer::setHold(bool h) {
  hold_ = h;
  if (h) return;
  static const bool kHoldDamp = knob("PJ_TIMP_HOLD_DAMP", 1) > 0;
  if (!kHoldDamp) return;
  for (int d = 0; d < m_.kettles(); ++d) {
    if (holdDamp_[d]) {
      holdDamp_[d] = false;
      dampFrom_[d] = now_;
      dampAt_[d] = now_ + 0.15;
    }
  }
}

void TimpaniPlayer::noteOff(int midi) {
  if (midi < 0 || midi > 127) return;
  const int d = drumOf_[midi];
  if (d < 0) return;
  drumOf_[midi] = -1;  // (let go once: a second note-off has nothing to damp)
  if (rollKey_[d] == midi) rollKey_[d] = -1;
  if (heldKey_[d] == midi) heldKey_[d] = -1;
  // (the drum is still this key's: no other key struck on it since. Its own later strokes, a roll's, do not keep the hand
  // off it; PJ_TIMP_ROLLDAMP=0: they do, as before 2026-12-22, so a roll rang on)
  static const bool kRollDamp = knob("PJ_TIMP_ROLLDAMP", 1) > 0;
  const bool mine = ownerKey_[d] == midi && (kRollDamp || lastStroke_[d] <= onAt_[midi] + 1e-9);
  static const bool kNoteLen = knob("PJ_TIMP_NOTELEN", 1) > 0;
  const double dur = now_ - onAt_[midi];
  const double minDur = kNoteLen ? 0.14 : 0.22;
  if (hold_) {
    if (dur >= minDur - 1e-6 && mine) holdDamp_[d] = true;
    return;
  }
  // A note held long enough for the hand to get there is damped, unless the drum is struck
  // again first; a short one rings on (fast passages are not damped stroke by stroke).
  // Under PJ_TIMP_NOTELEN=1 (OrchestraReview Percussion #17), medium notes (0.14..0.22 s) ring
  // briefly before damping (0.24..0.18 s) and long held notes damp promptly (0.15..0.09 s).
  // (the times to a microsecond: now_ is a sum of blocks, and a note of just 0.14 s fell on either side of it)
  if (dur >= minDur - 1e-6 && mine) {
    const double wait = !kNoteLen   ? 0.15
                        : dur < 0.22 - 1e-6 ? 0.24 - 0.75 * (dur - 0.14)
                                     : std::clamp(0.15 - 0.12 * (dur - 0.22), 0.09, 0.15);
    dampFrom_[d] = now_;
    dampAt_[d] = now_ + wait;
  }
}

void TimpaniPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    for (int d = 0; d < m_.kettles(); ++d) {
      if (pend_[d].due >= 0 && now_ >= pend_[d].due) {
        strike(d, pend_[d].speed, pend_[d].r, pend_[d].th, pend_[d].hard);
        pend_[d].due = -1;
      }
      heldRoll(d);
      if (rollKey_[d] >= 0 && now_ >= rollNext_[d]) {
        // The roll's next stroke: the hands alternating 12 cm apart, a little softer than the
        // first, at the level now (the expression; the mod wheel's depth when it rolls).
        const double a = kSizes[d].radius;
        const double r = 0.76 + 0.03 * (ur() - 0.5) / a, half = 0.06 / (r * a);
        const double th = kPi + (hand_ ? half : -half) + 0.1 * (ur() - 0.5);
        const double hs = hand_ ? 1 : -1;
        hand_ ^= 1;
        static const bool kModRoll = knob("PJ_TIMP_MODROLL", 1) > 0;
        static const bool kPpRoll = knob("PJ_TIMP_PP_ROLL", 1) > 0;
        const double wheelCtl = std::max(flutter_, kModRoll ? modWheel_ : 0.0);
        const double level = 0.85 + 0.3 * std::clamp(dyn_ + breathCtl_, 0.0, 1.0);
        const double wheel = wheelCtl > 0.05 ? 0.4 + 0.75 * wheelCtl : 1.0;
        double hEff = kHands;
        if (kPpRoll) {
          const double effVel = std::clamp(rollVel_[d] * level * wheel, 0.0, 127.0);
          const double u = std::clamp((effVel - 18.0) / 54.0, 0.0, 1.0);
          hEff *= 0.20 + 0.80 * u * u * (3.0 - 2.0 * u);
        }
        strike(d, 0.85 * malletSpeed(rollVel_[d]) * level * wheel * (1 + 0.12 * (ur() - 0.5)) * (1 - 0.04 * hEff * hs),
               r + 0.02 * hEff * hs, th, fastPow(1.3, -hEff * hs));
        // (from the time it was due, not the block it fell in: the blocks' rounding does not add up along the roll)
        rollNext_[d] = std::max(now_, rollNext_[d] + (1 + 0.1 * (ur() - 0.5)) / rollRate(d));
      }
      if (dampAt_[d] >= 0 && now_ >= dampAt_[d]) {
        if (lastStroke_[d] <= dampFrom_[d] + 1e-9) {
          m_.kettle(d).damp(true);
          handOn_[d] = true;
        }
        dampAt_[d] = -1;
      }
    }
    // The pedal under the wheel: the drum struck last retuned, its ringing head gliding (a retune at
    // most every PJ_TIMP_BENDSTEP ms, 20, each a glide as long, so a sweep is one chain of them; each
    // retune's far field is the cost: ~0.2 of a core while the wheel moves). A pedal reaches about a
    // fifth either way: +-700 c.
    static const bool kBend = knob("PJ_TIMP_BEND", 1) > 0;
    static const double kStep = knob("PJ_TIMP_BENDSTEP", 20) * 1e-3;
    if (kBend) {
      const double want = std::clamp(bendCents() * roll_, -700.0, 700.0);
      if (std::fabs(want - bendNow_) > 0.5 && now_ >= bendNext_) {
        bendNow_ = want;
        if (bendDrum_ >= 0) {
          m_.kettle(bendDrum_).tune(bendBase_ * std::exp2(want / 1200), 16, kStep);
          bent_[bendDrum_] = want;
        }
        bendNext_ = now_ + kStep;
      }
    }
    tick(m / fs_);
    m_.process(out + i, m);
    now_ += m / fs_;
  }
  bool busy = !m_.asleep();
  for (int d = 0; d < m_.kettles(); ++d) busy = busy || rollKey_[d] >= 0 || pend_[d].due >= 0;
  blowing_ = busy;
}

}  // namespace pajupilli
