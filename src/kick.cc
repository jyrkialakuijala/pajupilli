#include "kick.h"

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdio>
#include <cstring>
#include <map>
#include <mutex>
#include <string>
#include <vector>

#include "kittune.h"
#include "knob.h"
#include "rng.h"
#include "vmath.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRho = 1.2, kC = 343.0;
}  // namespace

bool jazzKick(const Instrument& inst) {
  return std::strncmp(inst.name, "jazz-kick", 9) == 0 || std::strcmp(inst.name, "studio-kick") == 0 ||
         std::strcmp(inst.name, "concert-bass-drum") == 0;
}

// The bass drums a drummer may bring (research/kick.md, research/jazz_kick_sound.md), each a size,
// a tuning and a damping; which one a piece gets: chooseKick (src/drumkit.cc).
//   jazz-kick-16  16" x 14": the small room, the trio with brushes; high, tight, open.
//   jazz-kick     18" x 14": the bebop kick; tuned high, both heads, no port, open.
//   jazz-kick-20  20" x 14": post-bop, organ trios, horns in front: a little lower and rounder.
//   jazz-kick-22  22" x 14": the big band; lower, a felt strip on each head (a shorter ring under
//                 the section's hits, the bombs still deep).
//   studio-kick   22" x 16": the pop, funk and disco kick: a looser batter, a ported resonant
//                 head (the air let out), a pillow inside, a hard felt beater at the middle, the
//                 microphone at the port: a short punch with the beater's click.
//   concert-bass-drum  34" x 18": the orchestra's gran cassa, on its stand, both heads open and
//                 undamped, the resonant head a little slacker than the batter (no clear pitch: the
//                 lowest pair near 45 Hz), struck by hand a third of the way in from the rim with a
//                 large felt mallet (~0.12 kg at the head, a 4 cm patch, 2.5x softer than a pedal's
//                 felt): a long boom (-20 dB in 1.45 s, -40 in 3 s), little click; heard 1.5 m out and
//                 1.5 m to the side, where the heads' asymmetric modes are not cancelled as on the axis.
//                 Fletcher & Rossing 18.4 (an 82 cm drum's lowest modes 39-44 Hz).
namespace {
struct KickKind {
  const char* name;
  double inch, deepInch, tension, reso;
  double zeta01, zeta0, zeta, zeta2;  // the felt strips' or pillow's damping, as the heads' zeta
  double vent, feltK, where, click, micZ;
  double mass = 0.07, feltR = 0.025;  // the beater's mass at the felt (kg; x PJ_KICK_MASS / 0.07) and its patch (m)
  double hz = 0;                      // the heads' in-phase pair tuned to this (Hz; 0: by the tension)
  double micX = 0.25;                 // the second microphone's offset from the axis (m)
};
constexpr KickKind kKicks[] = {
    {"jazz-kick-16", 16, 14, 760, 1.05, 0.018, 0.012, 0.012, 0.010, 4, 1.5e8, 0.12, 1.0, 0.6},
    {"jazz-kick", 18, 14, 690, 1.0, 0.018, 0.012, 0.012, 0.010, 4, 1.5e8, 0.12, 1.0, 0.6},
    {"jazz-kick-20", 20, 14, 640, 1.0, 0.018, 0.012, 0.012, 0.010, 4, 1.5e8, 0.12, 1.0, 0.6},
    {"jazz-kick-22", 22, 14, 600, 1.0, 0.030, 0.020, 0.020, 0.016, 4, 1.5e8, 0.12, 1.0, 0.6},
    {"studio-kick", 22, 16, 520, 1.0, 0.100, 0.080, 0.060, 0.080, 40, 4.0e8, 0.06, 2.0, 0.25},
    {"concert-bass-drum", 34, 18, 600, 0.88, 0.005, 0.004, 0.004, 0.0035, 4, 6.0e7, 0.62, 0.3, 1.5, 0.12, 0.04, 45, 1.5},
};
const KickKind& kickKind(const char* name) {
  for (const KickKind& k : kKicks)
    if (std::strcmp(k.name, name) == 0) return k;
  return kKicks[1];
}
}  // namespace

namespace {
// The note of the heads' in-phase pair (both moving together, carrying the air): struck at the
// middle, listened to for half a second, the strongest frequency near the target.
double kickPairNote(const KickSpec& s, double target) {
  const double fs = 48000;
  HeadSpec bs = s.batter, rs = s.reso;
  bs.top = rs.top = 400;  // (the low modes are what matter here: quick)
  Membrane b(fs, bs), r(fs, rs);
  DrumAir air = s.air;
  std::vector<float> phi(b.modes());
  b.shape(0, 0, phi.data());
  b.push(phi.data(), -1.0f);
  const int n = int(0.5 * fs);
  std::vector<float> y(n);
  for (int i = 0; i < n; ++i) {
    air.couple(b, r, 1 / fs);
    b.step();
    r.step();
    double sum = 0;
    const float *qb = b.q(), *vb = b.volume(), *qr = r.q(), *vr = r.volume();
    for (int k = 0; k < b.modes(); ++k) sum += double(vb[k]) * qb[k];
    for (int k = 0; k < r.modes(); ++k) sum += double(vr[k]) * qr[k];
    y[i] = float(sum);
  }
  std::vector<double> hann(static_cast<size_t>(n));  // (once for every frequency asked)
  for (int i = 0; i < n; ++i) hann[size_t(i)] = y[i] * (0.5 - 0.5 * std::cos(2 * kPi * i / (n - 1)));
  auto power = [&](double f) {  // Goertzel, Hann-windowed
    const double w = 2 * kPi * f / fs, c = 2 * std::cos(w);
    double s1 = 0, s2 = 0;
    for (int i = 0; i < n; ++i) {
      const double s0 = hann[size_t(i)] + c * s1 - s2;
      s2 = s1;
      s1 = s0;
    }
    return s1 * s1 + s2 * s2 - c * s1 * s2;
  };
  double best = target, bp = -1;
  for (double f = 0.55 * target; f < 1.45 * target; f += 0.25) {
    const double p = power(f);
    if (p > bp) { bp = p; best = f; }
  }
  return best;
}
// The factor on both heads' tension that puts the pair's note at f (three passes, to the scan's step, 0.25 Hz; remembered. Two
// threads asking for a new one at once each work it out, to the same answer).
double tensionForNote(const KickSpec& s, double f) {
  static std::mutex mu;
  static std::map<std::string, double> memo;
  char key[160];
  std::snprintf(key, sizeof key, "%.4f %.3f %.3f %.4f %.2f", s.batter.radius, s.batter.tension, s.reso.tension, s.depth, f);
  {
    std::lock_guard<std::mutex> lk(mu);
    auto it = memo.find(key);
    if (it != memo.end()) return it->second;
  }
  double k = 1;
  for (int pass = 0; pass < 3; ++pass) {
    KickSpec t = s;
    t.batter.tension *= k;
    t.reso.tension *= k;
    const double got = kickPairNote(t, f);
    k *= (f / got) * (f / got);
  }
  std::lock_guard<std::mutex> lk(mu);
  memo[key] = k;
  return k;
}
}  // namespace

KickSpec kickSpec(const char* name) {
  const KickKind& k = kickKind(name);
  KickSpec s;
  // A coated single-ply batter, a single-ply resonant head (research/kick.md 2); the size, tuning
  // and damping the kind's. The PJ_KICK_* knobs move every kind alike, as factors on its own; but a drum tuned by its
  // note (the gran cassa, PJ_GRANCASSA_HZ; the kit's drum by KitTuning) has both heads' tension scaled to that note after
  // them: there PJ_KICK_TENSION cancels and only the heads' ratio (PJ_KICK_TENSION2, PJ_KICK_RESO) is left.
  const double R = k.inch * 0.0254 / 2;
  s.batter.radius = s.reso.radius = R;
  s.batter.sigma = knobFrom("PJ_KICK_SIGMA", 0.26, 0, true, "a head's mass");
  s.reso.sigma = knobFrom("PJ_KICK_SIGMA2", 0.20, 0, true, "a head's mass");
  s.batter.tension = k.tension * knob("PJ_KICK_TENSION", 1.0);
  s.reso.tension = k.tension * knob("PJ_KICK_TENSION2", 1.0) * k.reso * knob("PJ_KICK_RESO", 1.0);
  s.batter.top = knob("PJ_KICK_TOP", 1400);
  s.reso.top = knob("PJ_KICK_TOP2", 700);
  const double damp = knob("PJ_KICK_DAMP", 1.0);
  s.batter.zeta01 = s.reso.zeta01 = k.zeta01 * damp;
  s.batter.zeta0 = s.reso.zeta0 = k.zeta0 * damp;
  s.batter.zeta = k.zeta * damp;
  s.reso.zeta = k.zeta2 * damp;
  s.batter.lossKnee = s.reso.lossKnee = 1500;
  s.batter.stretch = knob("PJ_KICK_STRETCH", 1.1e6);
  s.reso.stretch = knob("PJ_KICK_STRETCH2", 0.8e6);
  // (PJ_KICK_STREAMSEED=1, OrchestraReview Round 2 #8: route kick/gran-cassa head seeds through streamSeed; 0: bare 11/12, 131/132)
  static const bool kKickSeed = knob("PJ_KICK_STREAMSEED", 1) > 0;
  s.batter.seed = kKickSeed ? streamSeed(Stream::kKickHead, 0u) : 11u;
  s.reso.seed = kKickSeed ? streamSeed(Stream::kKickHead, 1u) : 12u;
  if (k.hz > 0) {  // (the gran cassa: heads of its own, apart from a kit's kick sounding with it)
    s.batter.seed = kKickSeed ? streamSeed(Stream::kKickHead, 2u) : 131u;
    s.reso.seed = kKickSeed ? streamSeed(Stream::kKickHead, 3u) : 132u;
  }
  s.depth = k.deepInch * 0.0254 * knob("PJ_KICK_DEPTH", 1.0);
  s.air.volume = kPi * R * R * s.depth;
  s.air.vent = k.vent * knob("PJ_KICK_VENT", 1.0);  // the shell's air hole; the studio kick's port
  s.beaterMass = k.mass * knobFrom("PJ_KICK_MASS", 0.07, 0, true, "a beater's mass") / 0.07;
  s.feltRadius = k.feltR;
  s.feltK = k.feltK * knob("PJ_KICK_FELTK", 1.0);
  s.feltAlpha = knob("PJ_KICK_FELTALPHA", 2.3);
  s.feltLoss = knob("PJ_KICK_FELTLOSS", 0.6);
  s.beaterR = k.where * knob("PJ_KICK_WHERE", 1.0);
  s.buryForce = knob("PJ_KICK_BURYF", 12);
  s.footDamp = knob("PJ_KICK_FOOTDAMP", 60);
  s.micZ = k.micZ * knob("PJ_KICK_MICZ", 1.0);
  s.micX = k.micX * knob("PJ_KICK_MICX", 1.0);
  s.click = k.click * knob("PJ_KICK_CLICK", 1);
  s.gain = knob("PJ_KICK_GAIN", 1);
  if (k.hz > 0) {  // (a drum tuned by its note: both heads' tension scaled together, as the kit's tuning does)
    const double f = tensionForNote(s, k.hz * knob("PJ_GRANCASSA_HZ", 45) / 45);
    s.batter.tension *= f;
    s.reso.tension *= f;
  }
  // The kit tuned for the piece (src/kittune.h): this drum's note, both heads' tension scaled
  // together until the heads' in-phase pair is there (as the toms', src/tom.cc tuned); and the
  // towel against the batter, its damping x kickDamp.
  const KitTuning& kt = kitTuning();
  if (kt.set && kt.kick && std::strcmp(kt.kick, name) == 0) {
    if (kt.kickHz > 0) {
      const double k = tensionForNote(s, kt.kickHz);
      s.batter.tension *= k;
      s.reso.tension *= k;
    }
    s.batter.zeta01 *= kt.kickDamp;
    s.batter.zeta0 *= kt.kickDamp;
    s.batter.zeta *= kt.kickDamp;
    s.reso.zeta01 *= std::sqrt(kt.kickDamp);  // (the air couples the towel's loss into the other head's mode too)
  }
  return s;
}

Kick::Kick(double fs, const KickSpec& spec)
    : s_(spec), fs_(fs), dt_(1 / fs), bat_(fs, spec.batter), res_(fs, spec.reso), air_(spec.air) {
  phi_.assign(bat_.modes(), 0.0f);
  aC_ = float(std::exp(-2 * kPi * s_.batter.top * dt_));
  home_ = s_.beaterR;
  handAlpha_ = 1e9;
  for (const Membrane* h : {&bat_, &res_})
    for (int k = 0; k < h->modes(); ++k)
      if (h->frequency(k) < 150) handAlpha_ = std::min(handAlpha_, h->loss(k));
  if (handAlpha_ > 1e8) handAlpha_ = 10;
  place(s_.beaterR);
  // The microphones in front of the resonant head: each mode of a head by its
  // shape, summed over the head with each patch's distance and its delay at
  // the mode's own pitch. The resonant head faces them (moving towards them is
  // q < 0: the heads' q are both towards the drummer); the batter is heard
  // round the shell, as a source in the open on the far side.
  const int kR = 10, kT = 24;
  for (int head = 0; head < 2; ++head) {
    Membrane& h = head ? res_ : bat_;
    std::vector<float> ph(h.modes());
    for (int mic = 0; mic < 2; ++mic) {
      std::vector<std::complex<double>> g(h.modes());
      const double mx = mic ? s_.micX : 0.0, mz = s_.micZ + (head ? 0.0 : s_.depth);
      const double d0 = std::hypot(mx, s_.micZ);
      for (int ir = 0; ir < kR; ++ir)
        for (int it = 0; it < kT; ++it) {
          const double r = h.radius() * (ir + 0.5) / kR, th = 2 * kPi * (it + 0.5) / kT;
          const double dA = 2 * kPi * r * (h.radius() / kR) / kT;
          h.shape(r, th, ph.data());
          const double x = r * std::cos(th) - mx, y = r * std::sin(th);
          const double d = std::sqrt(x * x + y * y + mz * mz);
          for (int k = 0; k < h.modes(); ++k) {
            const double kk = 2 * kPi * h.frequency(k) / kC;
            g[k] += double(ph[k]) * dA * std::exp(std::complex<double>(0, -kk * (d - d0))) / d;
          }
        }
      std::vector<float>& out = head ? micR_[mic] : micB_[mic];
      out.assign((h.modes() + 15) / 16 * 16, 0.0f);
      // (Baffled by the drum, the resonant head radiates rho / 2 pi; the
      // batter, round the shell into the open, about half that.)
      const double k0 = head ? -kRho / (2 * kPi) : 0.5 * kRho / (2 * kPi);
      for (int k = 0; k < h.modes(); ++k) out[k] = float((g[k].real() < 0 ? -1 : 1) * std::abs(g[k]) * k0);
    }
  }
}

void Kick::place(double r) {
  // The felt's patch: its middle and six points round it, the shapes averaged
  // (the felt's width takes the edge off the highest modes).
  std::fill(phi_.begin(), phi_.end(), 0.0f);
  std::vector<float> ph(bat_.modes());
  const double R = bat_.radius(), rc = r * R, a = s_.feltRadius;
  const double th0 = acrossNow_ ? kPi / 2 : -kPi / 2;  // below the middle (a roll's other mallet above it)
  const double x0 = rc * std::cos(th0), y0 = rc * std::sin(th0);
  for (int i = 0; i < 7; ++i) {
    const double x = x0 + (i ? 0.6 * a * std::cos(2 * kPi * i / 6) : 0), y = y0 + (i ? 0.6 * a * std::sin(2 * kPi * i / 6) : 0);
    bat_.shape(std::hypot(x, y), std::atan2(y, x), ph.data());
    for (int k = 0; k < bat_.modes(); ++k) phi_[k] += ph[k] / 7;
  }
}

// The foot's lift of a beater still in the head when the next stroke comes (m/s; 0: none).
static double liftV() {
  static const double v = knob("PJ_KICK_LIFT", 0.5);
  return v;
}

void Kick::strike(double speed, double r, bool bury) {
  // One beater, and a stroke while its felt is still in the head (PJ_KICK_LIFT 0: thrown again at once
  // from over the head, its force gone in one sample: a click):
  if (liftV() > 0 && active_ && touch_) {
    // - still going in: the foot is in this stroke yet; the note is the same stroke (two notes within
    //   a few ms, a doubled part; buried, the felt then creeps on into the head, slower than 0.2 m/s);
    if (vb_ < (bury_ ? -0.2 : -0.05)) return;
    // - on the head with the heel down: the foot lifts it and strikes again, the felt's press
    //   let go over the stroke's first 2 ms (PJ_KICK_HANDOVER ms; the lift itself comes before
    //   the note, unseen), the stroke on time;
    static const double kHand = knob("PJ_KICK_HANDOVER", 2.0) * 1e-3;
    if (bury_) {
      gPhi_ = phi_;
      gF_ = lastF_;
      gLen_ = gN_ = std::max(1, int(std::lround(kHand / dt_)));
      throwBeater(speed, r, bury);
      return;
    }
    // - on its way back: it is helped off the head, its speed eased up to at least PJ_KICK_LIFT m/s
    //   over a millisecond, and thrown when clear.
    pend_ = true;
    pSpeed_ = speed;
    pR_ = r;
    pBury_ = bury;
    asleep_ = false;
    quiet_ = 0;
    return;
  }
  throwBeater(speed, r, bury);
}

void Kick::throwBeater(double speed, double r, bool bury) {
  pend_ = false;
  feltNow_ = felt_;
  if (std::fabs(r - s_.beaterR) > 1e-9 || across_ != acrossNow_) { s_.beaterR = r; acrossNow_ = across_; place(r); }
  // Thrown from just over the head where it is now: the stroke meets its swing.
  const double h = bat_.height(phi_.data());
  zb_ = h + 2e-4;
  vb_ = -std::fabs(speed);
  rest_ = 0.05;  // the pedal's rest, 5 cm off the head
  active_ = true;
  left_ = false;
  hit_ = false;
  bury_ = bury;
  asleep_ = false;
  quiet_ = 0;
}

void Kick::hand(double len) {
  dampN_ = 0;
  hand_.plan(len, handAlpha_, fs_);
  // (lifted as the foot strikes: the body held from now, if the hand is to come)
  double x = 1, xl = 1;
  if (hand_.on()) hand_.step(&x, &xl, 0);
  bat_.setStretch(hand_.relax);
  res_.setStretch(hand_.relax);
  // (a hand lifted off a head still sounding: its loss gone in one sample is a step in the sound. The stroke is to have the
  // whole head, so the old ring's wave goes on from where it was, and what is missing dies over PJ_KICK_JOINMS)
  static const double kJoin = knob("PJ_KICK_JOINMS", 2) * 1e-3;
  if (!asleep_ && (x != handX_ || xl != handXl_)) for (WaveJoin& j : join_) j.mark(int(kJoin * fs_));
  handX_ = x;
  handXl_ = xl;
  bat_.setDamping(x, xl, hand_.holdHz);
  res_.setDamping(x, xl, hand_.holdHz);
}

// (A hand or knee comes to rest on a sounding head over 10 ms, PJ_CASSA_LANDMS: all its damping in one sample, until
// 2026-12-26, was a step in the sound.)
void Kick::damp(double x) {
  static const double kLand = knob("PJ_CASSA_LANDMS", 10) * 1e-3;
  hand_.t = -1;
  dampFrom_ = handX_;
  dampTo_ = x;
  dampN_ = asleep_ || x == handX_ ? 0 : int(kLand * fs_);
  dampAt_ = 0;
  if (dampN_ > 0) return;
  handX_ = handXl_ = x;
  bat_.setDamping(x);
  res_.setDamping(x);
}

void Kick::reset() {
  dampN_ = 0;
  for (WaveJoin& j : join_) j.reset();
  hand_.t = -1;
  handX_ = handXl_ = 1;
  bat_.setDamping(1);
  res_.setDamping(1);
  bat_.reset();
  res_.reset();
  air_.leak = 0;
  active_ = false;
  pend_ = false;
  touch_ = hit_ = left_ = false;
  lastF_ = 0;
  pOutB_ = pOutR_ = 0;
  gN_ = 0;
  zb_ = 1; vb_ = 0;
  prev_[0] = prev_[1] = 0;
  hpC_ = lastC_ = side_ = 0;
  quiet_ = 0;
  asleep_ = true;
}

void Kick::setOutside(float pBatter, float pReso) {
  pOutB_ = pBatter;
  pOutR_ = pReso;
  // (Asleep, the drum wakes for a room loud enough to move it audibly.)
  if (asleep_ && std::max(std::fabs(pBatter), std::fabs(pReso)) > 2e-3f) { asleep_ = false; quiet_ = 0; }
}

float Kick::sample() {
  if (asleep_) { side_ = 0; return 0; }
  // The beater against the batter (heights towards the drummer; the felt
  // pushes the head in, the head pushes the felt back).
  float F = 0;
  if (pend_ && !touch_) throwBeater(pSpeed_, pR_, pBury_);  // (off the head: the waiting stroke)
  if (active_) {
    const double h = bat_.height(phi_.data()), vh = bat_.speed(phi_.data());
    const double pen = h - zb_;
    if (pen > 0) {
      const double rate = vh - vb_;
      F = float(std::max(0.0, s_.feltK * feltNow_ * fastPow(pen, s_.feltAlpha) * (1 + s_.feltLoss * rate)));
      touch_ = true;
      hit_ = true;
    } else {
      touch_ = false;
    }
    // The pedal's spring pulls the beater back to its rest; the foot, if it
    // stays on, leans it into the head.
    const double w = 2 * kPi * s_.returnHz;
    // (Until it lands the foot drives it: no spring on the way in.)
    const bool spring = hit_ && !bury_;
    double Fb = F - (spring ? s_.beaterMass * w * w * (zb_ - (h + rest_)) : 0.0);
    // Buried, the foot holds the beater against the head: its weight, and the
    // leg's damping (a leg does not bounce on the felt).
    if (bury_) Fb -= s_.buryForce + (hit_ ? s_.footDamp * vb_ : 0.0);
    const double ab = Fb / s_.beaterMass;
    const double v0 = vb_;
    vb_ += ab * dt_;
    // (A stroke waiting: the beater taken off the head, its speed eased up over a millisecond, so that
    // the felt's loss term (x the closing speed) does not step either.)
    if (pend_) vb_ = std::max(vb_, std::min(liftV(), v0 + liftV() * 1e3 * dt_));
    zb_ += vb_ * dt_;
    if (F > 0) bat_.push(phi_.data(), -F);
    // Off the head by more than a few mm, going back: the stroke is over (the
    // beater never comes down again by itself).
    if (!bury_ && pen < -3e-3 && vb_ > 0) { left_ = true; active_ = false; }
  }
  lastF_ = F;
  // (the press let go of a buried beater struck again: a half cosine from where it was)
  if (gN_ > 0) {
    const float fg = float(gF_ * 0.5 * (1 + std::cos(kPi * (1 - double(gN_) / gLen_))));
    --gN_;
    bat_.push(gPhi_.data(), -fg);
    F += fg;
  }
  // The room presses on both heads from outside, against the cavity's push
  // (DrumAir: the inside pushes the batter by +p vol, the resonant head by
  // -p vol). The same pressure on both squeezes the air inside; their
  // difference (the far head hears it later) moves the pair together, the
  // drum's note.
  if (pOutB_ != 0 || pOutR_ != 0) {
    float *fb = bat_.force(), *fr = res_.force();
    const float *vb = bat_.volume(), *vr = res_.volume();
    for (int k = 0; k < bat_.modes(); ++k) fb[k] -= pOutB_ * vb[k];
    for (int k = 0; k < res_.modes(); ++k) fr[k] += pOutR_ * vr[k];
  }
  // The magical hand coming down (src/kicklength.h): both heads' loss, every fourth sample while it moves.
  if (hand_.on() && hand_.t <= hand_.to) {
    double x, xl;
    hand_.step(&x, &xl);
    bat_.setStretch(hand_.relax);
    res_.setStretch(hand_.relax);
    if ((x != handX_ || xl != handXl_) && ((hand_.t & 3) == 0 || hand_.t >= hand_.to)) {
      handX_ = x;
      handXl_ = xl;
      bat_.setDamping(x, xl, hand_.holdHz);
      res_.setDamping(x, xl, hand_.holdHz);
    }
  }
  if (dampN_ > 0 && ((++dampAt_ & 3) == 0 || dampAt_ >= dampN_)) {
    const double u = std::min(1.0, double(dampAt_) / dampN_);
    handX_ = handXl_ = dampFrom_ + (dampTo_ - dampFrom_) * u * u * (3 - 2 * u);
    bat_.setDamping(handX_);
    res_.setDamping(handX_);
    if (dampAt_ >= dampN_) dampN_ = 0;
  }
  air_.couple(bat_, res_, dt_);
  bat_.step();
  res_.step();
  float y[2];
  for (int mic = 0; mic < 2; ++mic) {
    float s = 0;
    const float *vb = bat_.v(), *mb = micB_[mic].data();
    for (int k = 0; k < bat_.modes(); ++k) s += mb[k] * vb[k];
    const float *vr = res_.v(), *mr = micR_[mic].data();
    for (int k = 0; k < res_.modes(); ++k) s += mr[k] * vr[k];
    y[mic] = (s - prev_[mic]) * float(fs_);
    prev_[mic] = s;
    y[mic] = join_[mic](y[mic]);
  }
  // The felt's thump above what the modes carry: the contact force on the
  // light film moves the air at once (rho F / (2 pi sigma r)), heard round the
  // shell; only its part above the batter's top.
  hpC_ = aC_ * (hpC_ + F - lastC_);
  lastC_ = F;
  const float rMic = float(s_.micZ + s_.depth);
  const float click = float(s_.click * 0.5 * kRho / (2 * kPi * s_.batter.sigma * rMic)) * hpC_;
  const float g = float(s_.gain);
  const float l = g * (y[0] + click), r = g * (y[1] + click);
  side_ = 0.5f * (r - l);
  const float mono = 0.5f * (l + r);
  if (!std::isfinite(mono)) { reset(); ++resets_; return 0; }
  // (a buried beater stays on the head until the foot lifts it: the drum sleeps under it once both are still)
  const bool still = !active_ || (bury_ && hit_ && std::fabs(vb_) < 1e-3);
  if (std::fabs(mono) < 1e-6f && still && !pend_ && gN_ == 0) {
    if (++quiet_ > int(0.3 * fs_)) asleep_ = true;
  } else {
    quiet_ = 0;
  }
  return mono;
}

KickModel::KickModel(const Instrument& inst)
    : Tube(inst), kick_(inst.fs, kickSpec(inst.name)) {}

void KickModel::resetAir() {
  Tube::resetAir();
  kick_.reset();
  std::fill(delay_.begin(), delay_.end(), 0.0f);
  delayPos_ = 0;
  last_ = 0;
  side_.clear();
}

const float* KickModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

float KickModel::sample() {
  static const float g = float(knob("PJ_KICK_OUT", 1.0 / 8));
  // The room's sound here (Pa; none without a room): the resonant head faces
  // the band, the batter the drummer, a shell's depth later (sound along the
  // drum's axis: the most its two heads can differ). PJ_KICK_ROOM scales it:
  // 0.3, as the room model is a reverberator, not a passive room at 70 Hz on
  // two 18" heads. At full strength a studio returns the drum's own ring
  // about as loud as the drum (loop gain near 1). At 0.3 it is 18 dB under it
  // in the studio and 37-39 dB in the hall and church.
  static const float kRoom = float(knob("PJ_KICK_ROOM", 0.3));
  if (roomPos_ < roomN_) {
    pRoom_ = room_[roomPos_++];
    if (delay_.empty()) delay_.assign(std::max(1, int(std::lround(kick_.spec().depth / 343.0 * fs()))), 0.0f);
    const float far = delay_[delayPos_];
    delay_[delayPos_] = pRoom_;
    delayPos_ = (delayPos_ + 1) % int(delay_.size());
    kick_.setOutside(kRoom * far, kRoom * pRoom_);
  }
  last_ = g * kick_.sample();
  if (kick_.resets() != kickResets_) {  // (said as Tube says it: the sound given on is finite, so nobody after this sees it)
    kickResets_ = kick_.resets();
    if (++resets_ == 1 || resets_ == 100)
      std::fprintf(stderr, "%s: its model ran out of numbers and was begun anew%s\n", instrument().name, resets_ == 100 ? " (100 times by now)" : "");
  }
  if (side_.size() >= 1 << 16) side_.erase(side_.begin(), side_.begin() + (1 << 15));  // (nobody takes it: not kept for ever)
  side_.push_back(g * float(outScale()) * kick_.side());
  return finish(last_);
}

KickPlayer::KickPlayer(KickModel& m) : Performer(m), m_(m), cassa_(std::strcmp(m_.instrument().name, "concert-bass-drum") == 0) {
  m_.kick().setBury(buries());
}

namespace {
constexpr double kRollGap = 0.16;  // (s; a roll on so big a drum is 8 to 14 strokes a second)
bool cassaRolls() {
  static const bool k = knob("PJ_CASSA_ROLL", 1) > 0;
  return k;
}
}  // namespace

double KickPlayer::ur() { return 0.5 * (rng_.uniform() + 1); }

double KickPlayer::beaterSpeed(int velocity, double dynamics) {
  // ~ velocity^1.25 (22.5 dB of speed from 16 to 127; the drum is linear
  // in the beater's speed, but for its stretch and the felt), at the default dynamics 0.5: feathered keys
  // (20 .. 70) 0.45 .. 2.1 m/s, a bomb (127) 4.5 m/s.
  static const double top = knob("PJ_KICK_VMAX", 4.5), ex = knob("PJ_KICK_VEXP", 1.25);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return top * fastPow(v, ex) * (0.75 + 0.5 * std::clamp(dynamics, 0.0, 1.0));
}

// The beater left in the head: the foot's, by the hold, a mute or PJ_KICK_BURY. The gran cassa has no pedal: its mallet
// always comes back, and a hold lets it ring (noteOff damps no stroke under it; buried by the hold until 2026-12-20).
bool KickPlayer::buries() const {
  static const bool always = knob("PJ_KICK_BURY", 0) > 0;
  static const bool kMute = knob("PJ_KICK_MUTE", 1) > 0;
  return !cassa_ && (hold_ || always || (kMute && mute_ > 0.5));
}

void KickPlayer::setHold(bool h) {
  hold_ = h;
  m_.kick().setBury(buries());
}

void KickPlayer::setMute(double x) {
  static const bool kMute = knob("PJ_KICK_MUTE", 1) > 0;
  if (!kMute) return;
  mute_ = std::clamp(x, 0.0, 1.0);
  if (cassa_) m_.kick().damp(1.0 + 4.0 * mute_);
  else m_.kick().setBury(buries());
}

void KickPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  static const bool kMute = knob("PJ_KICK_MUTE", 1) > 0;
  // 35 a little lower on the head (more ring), 36 nearer the middle; each
  // stroke a little elsewhere (the foot is not a machine).
  // (from the kind's own place: the jazz kicks 0.12 R, the studio kick 0.06, at the middle; was
  // 0.12 for every kind, the table's place unread)
  const double r = m_.kick().home() + (midi == 35 ? 0.10 : 0.0) + 0.03 * (ur() - 0.5);
  // (the gran cassa's roll: strokes within kRollGap of each other are two softer mallets', on opposite sides of the head, and
  // the hand stays off it until the last has sounded. PJ_CASSA_ROLL=0: one mallet, the hand down after every short note, as
  // before 2026-12-26: each stroke choked the one before it)
  if (cassa_ && cassaRolls()) {
    static const double kFelt = knobFrom("PJ_CASSA_ROLL_FELT", 0.35, 0, true, "a felt's stiffness");
    const bool roll = onAt_ >= 0 && now_ - onAt_ < kRollGap;
    across_ = roll && !across_;
    dampAt_ = -1;
    if (due_.at >= 0) land();
    // (two hands are not a clock: each stroke of a roll up to PJ_CASSA_ROLL_LATE s late, or strokes at an even pace fall in
    // step with the drum's own 45 Hz and pump it up by 10 dB and more)
    static const double kLate = std::min(0.05, knobFrom("PJ_CASSA_ROLL_LATE", 0.014, 0, false, "a time (s)"));
    due_ = {now_ + (roll ? kLate * ur() : 0.0), beaterSpeed(velocity, dyn_) * (1 + (roll ? 0.12 : 0.04) * (ur() - 0.5)), r, roll ? kFelt : 1.0, across_};
    if (kMute && mute_ > 0) m_.kick().damp(1.0 + 4.0 * mute_);
    else m_.kick().hand(0);
    onAt_ = now_;
    if (due_.at <= now_) land();
    return;
  }
  m_.kick().strike(beaterSpeed(velocity, dyn_) * (1 + 0.04 * (ur() - 0.5)), r, buries());
  m_.kick().hand(kickLengthNow(m_.instrument().name));
  if (kMute && cassa_ && mute_ > 0) m_.kick().damp(1.0 + 4.0 * mute_);
  onAt_ = now_;
}

void KickPlayer::land() {
  due_.at = -1;
  m_.kick().mallet(due_.felt, due_.across);
  m_.kick().strike(due_.speed, due_.r, false);
}

void KickPlayer::noteOff(int midi) {
  // (PJ_CASSA_DAMP, 1: on the gran cassa (concert-bass-drum), a short note (< 0.8 s) is damped by
  // the player's hand/knee at note-off (within ~0.2 s), while long/open strokes ring out freely;
  // OrchestraReview Percussion #1. 0: never damped at note-off.)
  static const bool kCassaDamp = knob("PJ_CASSA_DAMP", 1) > 0;
  if (kCassaDamp && midi == note_ && !hold_ && onAt_ >= 0 && now_ - onAt_ < 0.8 && cassa_) {
    if (cassaRolls() && now_ - onAt_ < kRollGap) dampAt_ = onAt_ + kRollGap;  // (unless another stroke comes first: a roll)
    else m_.kick().damp(12.0);
  }
}

void KickPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    if (due_.at >= 0 && now_ + 0.5 * m / fs_ >= due_.at) land();
    if (dampAt_ >= 0 && now_ >= dampAt_) {
      dampAt_ = -1;
      if (!hold_) m_.kick().damp(12.0);
    }
    m_.process(out + i, m);
    now_ += m / fs_;
  }
  blowing_ = due_.at >= 0 || !m_.kick().asleep();
}

}  // namespace pajupilli
