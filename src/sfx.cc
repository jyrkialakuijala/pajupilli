#if defined(__FINITE_MATH_ONLY__) && __FINITE_MATH_ONLY__
#error "src/sfx.cc needs NaN and infinity as they are (std::isfinite): not -ffinite-math-only, not -ffast-math"
#endif
#include "sfx.h"
#include "vmath.h"
#include "knob.h"
#include "maqam.h"

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <utility>

namespace pajupilli {

namespace {
bool kBreathVel() {
  static const bool v = knob("PJ_BREATH_VEL", 1) > 0;
  return v;
}
double hz(double midi) {
  static const bool kPitch = knob("PJ_SFX_PITCH", 1) > 0;
  return 440 * std::exp2((midi - 69 + (kPitch ? concertPitchCents() / 100.0 : 0.0)) / 12);
}

// The ringer's two gongs (stamped steel bowls, ~70 and ~60 mm, on a centre
// stud), 16 modes each: {frequency (Hz), t60 (s), the mode's shape where the
// ball strikes (per unit modal mass), its radiation}. Eight families (m
// nodal diameters, n nodal circles), as a bowl's: (2,0) 1, (3,0) 2.74,
// (2,1) 3.92, (3,1) 4.61, (4,0) 5.18, (4,1) 6.62, (5,0) 8.46, (5,1) 9.90
// (between Rayleigh's ring, 1 : 2.83 : 5.42 : 8.77, and a handbell's
// measured, untuned); each a doublet (a stamped bowl is not round: 0.4 to
// 1.8 % apart), the ball striking at 20 deg (big) or 35 deg (small) from
// the pair's axes (cos m phi, sin m phi); radiation as a multipole of order
// m-1 at ka (a = 35, 30 mm) its efficiency (ka)^(m-1) / (1 + (ka)^(m-1)).
// Q ~1000 (the steel's, the stud's). The small gong tuned a minor third over
// the big one with one key (Sfx::ringSet; each gong's table scaled to its key).
const float kGong[2][16][4] = {
    {{1177.6f, 2.266f, 0.766f, 0.430f}, {1182.4f, 2.134f, 0.643f, 0.431f},
     {3223.5f, 0.978f, 0.375f, 0.810f}, {3242.9f, 0.921f, 0.650f, 0.812f},
     {4604.8f, 0.567f, 0.230f, 0.747f}, {4646.4f, 0.533f, 0.193f, 0.749f},
     {5420.8f, 0.515f, 0.200f, 0.924f}, {5458.8f, 0.485f, 0.346f, 0.925f},
     {6081.8f, 0.464f, 0.096f, 0.983f}, {6143.0f, 0.436f, 0.542f, 0.984f},
     {7764.7f, 0.330f, 0.052f, 0.992f}, {7858.5f, 0.310f, 0.295f, 0.992f},
     {9912.9f, 0.258f, -0.061f, 0.999f}, {10052.7f, 0.242f, 0.345f, 0.999f},
     {11588.5f, 0.206f, -0.035f, 1.000f}, {11775.5f, 0.194f, 0.197f, 1.000f}},
    {{1400.7f, 2.266f, 0.342f, 0.435f}, {1407.7f, 2.134f, 0.940f, 0.436f},
     {3839.8f, 0.978f, -0.194f, 0.817f}, {3855.2f, 0.921f, 0.724f, 0.818f},
     {5474.2f, 0.567f, 0.103f, 0.751f}, {5534.7f, 0.533f, 0.282f, 0.753f},
     {6447.5f, 0.515f, -0.104f, 0.926f}, {6499.3f, 0.485f, 0.386f, 0.927f},
     {7241.0f, 0.464f, -0.421f, 0.984f}, {7306.5f, 0.436f, 0.354f, 0.985f},
     {9235.4f, 0.330f, -0.230f, 0.992f}, {9356.2f, 0.310f, 0.193f, 0.993f},
     {11808.3f, 0.258f, -0.349f, 0.999f}, {11950.8f, 0.242f, 0.031f, 0.999f},
     {13776.5f, 0.206f, -0.199f, 1.000f}, {14026.7f, 0.194f, 0.017f, 1.000f}}};

// The ringer's armature and its arm: the solenoid's armature (its inertia
// at the ball, 20 g) on its spring (~19 Hz, near the ring current's 20: a
// ringer is built to swing with it), lightly damped (zeta 0.03: it takes
// some cycles to build up); the long, thin arm a spring of its own (the ball,
// 4 g, on it ~60 Hz against the armature, zeta 0.02), so the ball bounces off
// one gong and flies to the other as it will, now and then striking twice.
// The ball rests 1.5 mm from the gongs on average, nearer the big one (a 30 %
// asymmetry: the first strokes, before the swing is built, only reach it);
// each gong's modal mass at the rim (8 g); steel ball (6 mm) on steel: Hertz
// K = 4/3 E* sqrt(R) ~ 8e9.
constexpr double kArmM = 0.020, kArmF0 = 19, kArmZeta = 0.03, kBallM = 0.004, kBallF0 = 60, kBallZeta = 0.02;
constexpr double kGap = 1.5e-3, kGapAsym = 0.3, kGongM = 0.008, kBallK = 8e9;
// The gongs ring longer than the table's Q ~1000: hard steel, loosely held
// on their studs (Q ~1500: their sustain 50 % longer).
constexpr double kGongRing = 1.5;
// The ball at rest on the big gong's rim: its damping (1/s) of a mode that
// swings fully there (the (2,0) pair: its t60 ~3.6 s down to ~2 s).
constexpr double kRestDamp = 3.0;

// F = K (c0 - G F)^1.5 (the contact's force through this step: c0 the
// overlap without it, G how far a unit force moves the two apart).
double hertz(double c0, double G, double K) {
  if (c0 <= 0) return 0;
  double lo = 0, hi = c0 / G, F = 0.5 * hi;
  for (int it = 0; it < 40; ++it) {
    const double c = std::max(c0 - G * F, 0.0);
    const double r = F - K * c * std::sqrt(c);
    if (r > 0) hi = F; else lo = F;
    const double dr = 1 + 1.5 * K * std::sqrt(std::max(c, 1e-15)) * G;
    double Fn = F - r / dr;
    if (Fn <= lo || Fn >= hi) Fn = 0.5 * (lo + hi);
    if (std::fabs(Fn - F) < 1e-10 * (1 + F)) return Fn;
    F = Fn;
  }
  return F;
}
}  // namespace

// A gong at `pitch` (its (2,0) at the key two octaves up: C4 rings 1047 Hz),
// from one of the two stamped bowls' tables; its swing kept (a gliding gong
// is retuned as it rings). Its place across: low left, high right (the side signal's plus is left; the other way
// round until 2026-12-22).
void Sfx::tuneGong(Gong& G, double pitch, int table) {
  const double scale = hz(pitch + 24) / kGong[table][0][0];
  G.pitch = pitch;
  G.table = table;
  G.pan = float(-0.15 * std::clamp((pitch - 66) / 18, -1.0, 1.0));
  for (int k = 0; k < Gong::kN; ++k) {
    const double f = kGong[table][k][0] * scale, t60 = kGongRing * kGong[table][k][1] / std::sqrt(scale);
    const double w = 2 * math::kPi * std::min(f, 0.45 * fs_), s = 6.907755 / t60;
    const double wd = std::sqrt(std::max(w * w - s * s, 1e-6)), e = std::exp(-s * dt_);
    const double c = std::cos(wd * dt_), sn = std::sin(wd * dt_);
    G.c00[k] = float(e * (c + s / wd * sn));
    G.c01[k] = float(e * sn / wd);
    G.c10[k] = float(-e * w * w * sn / wd);
    G.c11[k] = float(e * (c - s / wd * sn));
    G.exc[k] = kGong[table][k][2];
    // (the resting ball's damping: e^(-s t), s = kRestDamp shape^2)
    G.rest[k] = float(1 - std::exp(-kRestDamp * G.exc[k] * G.exc[k] * dt_));
    G.rad[k] = f < 0.45 * fs_ ? kGong[table][k][3] : 0;
  }
}

// A new gong at `pitch`, silent: the quietest of those not busy[0..nBusy).
int Sfx::newGong(double pitch, int table, const int* busy, int nBusy) {
  int best = -1;
  double be = 1e300;
  for (int i = 0; i < kGongs; ++i) {
    if (std::find(busy, busy + nBusy, i) != busy + nBusy) continue;
    double e = 0;
    if (gong_[i].pitch >= 0)
      for (int k = 0; k < Gong::kN; ++k) e += gong_[i].v[k] * double(gong_[i].v[k]);
    if (e < be) { be = e; best = i; }
  }
  Gong& G = gong_[best];
  std::fill(G.q, G.q + Gong::kN, 0.0f);
  std::fill(G.v, G.v + Gong::kN, 0.0f);
  tuneGong(G, pitch, table);
  G.target = pitch;
  return best;
}

// The gongs the ball goes round, from the held keys (by pitch): one key, its
// gong and one a minor third over it (the smaller bowl); more, a gong each.
// The first keys' gongs are there at once; after, the gongs the ball went
// round move to the keys, in pitch order, the least sliding in all, sliding
// there as it rings (Sfx::sample); one more key, a new gong at once at its
// key; one fewer, a gong left out, ringing out where it is. The ball goes on from the gong it struck last, if it is
// still among them.
void Sfx::ringSet() {
  if (nHeld_ == 0) return;  // (let go: the arm coasts down on the last ones, as they are)
  double p[kGongs];
  int n = std::min(nHeld_, int(kGongs));
  for (int i = 0; i < n; ++i) {  // (by pitch)
    int j = i;
    for (; j > 0 && p[j - 1] > held_keys_[i]; --j) p[j] = p[j - 1];
    p[j] = held_keys_[i];
  }
  if (n == 1) {
    p[1] = p[0] + 3;
    n = 2;
  }
  const int last = nRing_ > 0 ? ring_[cur_] : -1;
  // (the ones gone round, by their pitch now)
  int old[kGongs], m = std::min(nRing_, int(kGongs));
  for (int i = 0; i < m; ++i) {
    int j = i;
    for (; j > 0 && gong_[old[j - 1]].pitch > gong_[ring_[i]].pitch; --j) old[j] = old[j - 1];
    old[j] = ring_[i];
  }
  // (Old gongs to keys in pitch order, the least sliding in all: the
  // shorter list matched into the longer, each in turn to a later place.)
  auto match = [](const double* a, int na, const double* b, int nb, int* to) {
    double c[kGongs + 1][kGongs + 1];
    for (int i = 0; i <= na; ++i)
      for (int j = 0; j <= nb; ++j)
        c[i][j] = i == 0 ? 0 : j < i ? 1e300 : std::min(c[i][j - 1], c[i - 1][j - 1] + std::fabs(a[i - 1] - b[j - 1]));
    for (int i = na, j = nb; i > 0; --j)
      if (j == i || c[i - 1][j - 1] + std::fabs(a[i - 1] - b[j - 1]) <= c[i][j - 1]) to[--i] = j - 1;
  };
  double op[kGongs];
  for (int i = 0; i < m; ++i) op[i] = gong_[old[i]].pitch;
  int r[kGongs], nb = 0, busy[kGongs], to[kGongs];
  if (m == 0) {
    for (int i = 0; i < n; ++i) {
      r[i] = newGong(p[i], i & 1, busy, nb);
      busy[nb++] = r[i];
    }
  } else if (n >= m) {
    std::fill(r, r + n, -1);
    match(op, m, p, n, to);
    for (int j = 0; j < m; ++j) busy[nb++] = r[to[j]] = old[j];
    for (int i = 0; i < n; ++i) {
      if (r[i] >= 0) continue;
      int nearI = -1;  // (the nearest of the old ones: the other bowl's table)
      for (int d = 1; nearI < 0; ++d) {
        if (i - d >= 0 && r[i - d] >= 0 && std::find(old, old + m, r[i - d]) != old + m) nearI = i - d;
        else if (i + d < n && r[i + d] >= 0 && std::find(old, old + m, r[i + d]) != old + m) nearI = i + d;
      }
      r[i] = newGong(p[i], 1 - gong_[r[nearI]].table, busy, nb);
      busy[nb++] = r[i];
    }
  } else {
    match(p, n, op, m, to);
    for (int i = 0; i < n; ++i) r[i] = old[to[i]];
  }
  for (int i = 0; i < m; ++i) gong_[old[i]].target = gong_[old[i]].pitch;  // (left out: as they are)
  for (int i = 0; i < n; ++i) gong_[r[i]].target = p[i];
  std::copy(r, r + n, ring_);
  nRing_ = n;
  cur_ = n - 1;
  lastSide_ = 1;
  for (int i = 0; i < n; ++i)
    if (r[i] == last) cur_ = i;
}

// A bird of its own for each key: its repertoire drawn from the key (Rng seeded by it), so the same key
// is the same bird. Its range by the key as before; three songs, each an opening phrase, a middle and
// sometimes an ending, each phrase of one syllable kind: 0 a falling sweep with a hook (the old one),
// 1 a rising sweep, 2 a whistle (held, a little falling), 3 a trill (quick short falls). Lengths and
// gaps [est] from a small songbird's: syllables 20-120 ms, trill notes 15-30 ms, 1-1.5 s a song.
void Sfx::birdOf(int midi) {
  if (midi == birdKey_) return;
  birdKey_ = midi;
  Rng r(streamSeed(Stream::kSfxKey, uint32_t(midi)));
  auto u = [&r] { return r.unit(); };
  const double hi = std::clamp(hz(midi + 36) * 2, 1500.0, 10000.0);
  for (BirdSong& s : songs_) {
    s.n = 2 + int(2 * u());
    for (int i = 0; i < s.n; ++i) {
      BirdPhrase& p = s.ph[i];
      p.kind = i == 1 && u() < 0.6 ? 3 : int(4 * u()) % 4;
      p.n = p.kind == 3 ? 5 + int(8 * u()) : p.kind == 2 ? 1 + int(3 * u()) : 2 + int(4 * u());
      p.dur = p.kind == 3 ? 0.015 + 0.015 * u() : p.kind == 2 ? 0.08 + 0.12 * u() : 0.04 + 0.05 * u();
      p.gap = p.kind == 3 ? 0.008 + 0.012 * u() : 0.03 + 0.05 * u();
      p.hi = hi * (0.75 + 0.3 * u());
      p.lo = p.hi * (p.kind == 2 ? 0.93 + 0.05 * u() : p.kind == 3 ? 0.7 + 0.15 * u() : 0.45 + 0.2 * u());
    }
  }
}

// One of a guitar's three wound strings on its top (the air and plate modes at the bridge): the
// low E (82.4 Hz, ~70 N, its winding wire ~0.25 mm), the A (110 Hz, ~75 N, ~0.22 mm) or the D
// (146.8 Hz, ~78 N, ~0.18 mm), 0.65 m each [est: a light set's figures, not measured]. A finger
// sliding on it knocks each turn of the winding: the finer the wire, the higher the squeak.
// (Built once each, each its own vibrator in the set: a slide on another string leaves the last one ringing.)
void Sfx::fretStringOn(int s) {
  static const double kF[3] = {82.4, 110.0, 146.8}, kT[3] = {70, 75, 78}, kWire[3] = {0.00025, 0.00022, 0.00018};
  fretString_ = s;
  winding_ = kWire[s];
  if (built_ & (1 << s)) return;
  built_ |= 1 << s;
  ModalSet::Def d;
  const double f0 = kF[s], L = 0.65, T = kT[s], mu = T / (4 * L * L * f0 * f0);
  d.n = 64;
  d.modalMass = float(mu * L / 2);
  d.split = 0.002f;
  for (int k = 1; k <= d.n; ++k) {
    const double f = k * f0 * std::sqrt(1 + 1e-4 * k * k);
    d.freq[k - 1] = float(f);
    d.t60[k - 1] = float(3 / (1 + (f / 3000) * (f / 3000)));
    d.exc[k - 1] = float(stringShape(k, 0.4 * L, L));
    d.bridge[k - 1] = float(k * math::kPi * T / L);
    d.back[k - 1] = float(-2 / (k * math::kPi));
  }
  set_.setVib(s, d);
  if (!bodySet_) {
    const float f[6] = {100, 200, 230, 400, 550, 800}, t60[6] = {0.4f, 0.3f, 0.3f, 0.2f, 0.15f, 0.1f},
                m[6] = {0.3f, 0.2f, 0.2f, 0.15f, 0.15f, 0.12f}, r[6] = {1, 1, 0.8f, 0.8f, 0.7f, 0.6f},
                sd[6] = {0.2f, -0.3f, 0.3f, -0.2f, 0.2f, -0.2f};
    if (!bodySet_) set_.setBody(6, f, t60, m, r, sd);
    bodySet_ = true;
  }
}

Sfx::Sfx(Type t, double fs) : t_(t), fs_(fs), dt_(1 / fs), set_(fs) {
  breathOnA_ = 1 - std::exp(-dt_ / 0.08);
  breathOffA_ = 1 - std::exp(-dt_ / 0.15);
  phoneOnA_ = 1 - std::exp(-dt_ / ringRise_);
  phoneOffA_ = 1 - std::exp(-dt_ / 0.03);
  restOnA_ = 1 - std::exp(-dt_ / 0.01);
  restOffA_ = 1 - std::exp(-dt_ / 0.3);
  heliOnA_ = 1 - std::exp(-dt_ / 1.5);
  heliOffA_ = 1 - std::exp(-dt_ / 3.0);
  // Sample-rate scaled one-pole coefficients (exact 0.6, 0.05, 0.45, 0.85 at 48 kHz).
  auto srAlpha = [&](double a48) { return fs == 48000.0 ? a48 : 1 - std::pow(1 - a48, 48000.0 / fs); };
  hissLpA_ = srAlpha(0.6);
  hissHpA_ = srAlpha(0.05);
  heliLpBase_ = srAlpha(0.45);
  gunLpA_ = srAlpha(0.85);
  switch (t_) {
    case kFret:
      fretStringOn(0);
      break;
    case kBreath:
      singer_.init(fs, streamSeed(Stream::kSfxBreathSinger), 0);
      singer_.setWhisper(1);
      break;
    case kSea:
      bub_.resize(384);
      for (Bubble& b : bub_) b.on = false;
      bubDcA_ = 1 - std::exp(-2 * math::kPi * 5 * dt_);
      break;
    case kPhone:
      break;
    case kApplause: {
      // 40 rows of 24 seats (0.5 m apart, rows 0.9 m), ordered nearest the
      // front centre first (a small crowd sits close).
      constexpr int kRows = 40, kSeats = 24;
      std::vector<std::pair<double, std::pair<float, float>>> seat;
      for (int r = 0; r < kRows; ++r)
        for (int s = 0; s < kSeats; ++s) {
          const float x = 0.5f * (s - (kSeats - 1) / 2.0f), y = 2 + 0.9f * r;
          seat.push_back({std::hypot(x, y), {x, y}});
        }
      std::sort(seat.begin(), seat.end());
      cl_.resize(seat.size());
      for (size_t i = 0; i < cl_.size(); ++i) {
        Clapper& c = cl_[i];
        const float x = seat[i].second.first, y = seat[i].second.second;
        // Hands: the cupped palms' air (0.7..2.5 kHz, Q 3..10), each clapper's own.
        const double f = 700 * fastPow(2500.0 / 700, u01()), Q = 3 + 7 * u01();
        const double r = std::exp(-math::kPi * f / Q / fs);
        c.a1 = float(2 * r * std::cos(2 * math::kPi * f / fs));
        c.a2 = float(-r * r);
        c.b0 = float(1 - r);
        c.soft = 1;
        c.y1 = c.y2 = 0;
        // ~40 % seek the beat (each as keenly as he will), the rest keep
        // their own: faster, uncoupled.
        if (u01() < 0.4) {
          c.k = 2 + 6 * u01();  // rad/s per unit phase difference
          c.rate = 2.0 + 0.6 * u01();
        } else {
          c.k = 0;
          c.rate = 3.5 + 2.5 * u01();
        }
        c.beat = c.rate;
        c.ph = u01();
        // Farther: quieter (1/r), panned by where they sit.
        c.amp = float(std::exp(0.6 * urand()) * 3 / std::hypot(x, y));
        c.pan = 0.9f * x / std::hypot(x, y);
        c.on = false;
        c.t = 1e9;
        c.x = 0;
        c.stopAt = 1e9;
      }
      // Each seeker's six nearest seekers (whom he follows; the others'
      // claps are noise to him).
      for (size_t i = 0; i < cl_.size(); ++i) {
        const float xi = seat[i].second.first, yi = seat[i].second.second;
        std::pair<float, int> best[6];
        for (auto& b : best) b = {1e9f, int(i)};
        if (cl_[i].k == 0) {
          for (int k = 0; k < 6; ++k) cl_[i].nb[k] = int(i);
          continue;
        }
        for (size_t j = 0; j < cl_.size(); ++j) {
          if (j == i || cl_[j].k == 0) continue;
          const float d = std::hypot(seat[j].second.first - xi, seat[j].second.second - yi);
          if (d < best[5].first) {
            best[5] = {d, int(j)};
            std::sort(best, best + 6);
          }
        }
        for (int k = 0; k < 6; ++k) cl_[i].nb[k] = best[k].second;
      }
      break;
    }
    default:
      break;
  }
}

void Sfx::reset() {
  set_.reset();
  singer_.reset();
  for (Bubble& b : bub_) b.on = false;
  bubDc_ = bubSdDc_ = hissLp_ = hissHp_ = 0;
  for (Clapper& c : cl_) { c.y1 = c.y2 = 0; c.on = false; c.t = 1e9; }
  ringing_.clear();
  birdF_ = 0;
  for (Gong& g : gong_) g.still = true;
  for (Shout& s : shout_) {
    s.v.reset();
    s.t = 1e9;
  }
  bx_ = by_ = tract1_ = tract2_ = 0;
  sylT_ = 1e9;
  slideT_ = 1e9;
  windPh_ = 0;
  shotT_ = 1e9;
  gunLp_ = 0;
  env_ = spin_ = heliLp_ = 0;
  rotPh_ = tailPh_ = whinePh_ = 0;
  std::fill(std::begin(pulseAmp_), std::end(pulseAmp_), 0.0f);
  held_ = false;
  ctl_ = clapCtl_ = shoutCtl_ = glideCtl_ = 0;
  for (Gong& g : gong_) {
    std::fill(g.q, g.q + Gong::kN, 0.0f);
    std::fill(g.v, g.v + Gong::kN, 0.0f);
    g.pitch = -1;
  }
  nHeld_ = nRing_ = cur_ = nDefer_ = 0;
  phoneT_ = ringPh_ = 0;
  lastSide_ = 1;
  armX_ = armV_ = ballX_ = ballV_ = ringEnv_ = restEnv_ = 0;
}

bool Sfx::applauding() const {
  if (t_ != kApplause) return false;
  for (const Clapper& c : cl_)
    if (c.on) return true;
  return false;
}

void Sfx::bravo(double strength) {
  const Rng keep = rng_;
  rng_ = shoutRng_;
  const int n = strength > 0.95 ? 3 : strength > 0.85 ? 2 : 1;
  for (int i = 0; i < n; ++i) {
    Shout& s = shout_[nextShout_];
    nextShout_ = (nextShout_ + 1) % 3;
    // Most of the shouters men (shouting ~150-190 Hz, an 18 cm tract), some
    // women (~260-330 Hz, 15 cm); each from his own seat, a little later than
    // the first.
    const bool woman = u01() < 0.3;
    s.v.init(fs_, streamSeed(Stream::kSfxCrowdSinger, uint32_t(rng_.next() >> 40), uint32_t(i)), 5 + i);
    s.note = woman ? 70 : 45;
    s.f = woman ? 260 + 70 * u01() : 150 + 40 * u01();
    s.lung = 1300 + 900 * strength * (0.8 + 0.2 * u01());
    s.t = -(i == 0 ? 0.0 : 0.08 + 0.25 * u01());
    s.pan = 0.8f * urand();
    s.gain = float(i == 0 ? 1.0 : 0.5 + 0.4 * u01());
  }
  shoutRng_ = rng_;
  rng_ = keep;
}

static double applauseTail() {
  static const double t = std::clamp(knob("PJ_APPLAUSE_TAIL", 2.0), 0.1, 10.0);
  return t;
}

void Sfx::noteOn(int midi, double vel, double keyVel) {
  if (t_ == kPhone) {
    // The key's velocity: how fast the ring current comes up (0.3 s soft ..
    // 15 ms hard), so how soon the arm swings fully; not how loud. (The
    // first key's: the others only add gongs.)
    if (nHeld_ == 0) {
      ringRise_ = 0.3 * std::pow(0.05, std::clamp(vel, 0.02, 1.0));
      phoneOnA_ = 1 - std::exp(-dt_ / ringRise_);
      phoneT_ = 0;  // (the ring starts: the relay's hold from here)
    }
    {
      int* d = std::remove(phoneDefer_, phoneDefer_ + nDefer_, midi);  // (struck again: held on)
      nDefer_ = int(d - phoneDefer_);
    }
    if (std::find(held_keys_, held_keys_ + nHeld_, midi) == held_keys_ + nHeld_ && nHeld_ < kGongs)
      held_keys_[nHeld_++] = midi;
    held_ = true;
    ringSet();
    return;
  }
  key_ = midi;
  vel_ = std::clamp(vel, 0.02, 1.0);
  keyVel_ = keyVel < 0 ? vel_ : keyVel;
  held_ = true;
  clock_ = 0;
  switch (t_) {
    case kFret:
      // A slide: up or down the string, faster for higher keys; the key's third of the range its string (to C3
      // the low E, to C4 the A, then the D; PJ_FRET_STRINGS=0: the low E always, as before 2026-12-03).
      {
        static const bool kStrings = knob("PJ_FRET_STRINGS", 1) > 0;
        fretStringOn(kStrings ? (midi < 48 ? 0 : midi < 60 ? 1 : 2) : 0);
      }
      slideT_ = 0;
      slideDur_ = 0.12 + 0.25 * (1 - vel_);
      vMax_ = 0.25 + 1.2 * std::clamp((midi - 36) / 48.0, 0.0, 1.0);
      break;
    case kSea:
      waveT_ = 0;
      wavePeriod_ = 7 + 4 * u01();
      waveSize_ = 0.7 + 0.5 * u01();
      break;
    case kBird: {
      syl_ = 0;
      sylN_ = 3 + int(5 * vel_);
      sylT_ = 0;
      fHi_ = std::clamp(hz(midi + 36) * 2, 1500.0, 10000.0);  // (middle C: ~4 kHz down to ~2: a small songbird)
      fLo_ = fHi_ * (0.45 + 0.15 * u01());
      sylDur_ = 0.045 + 0.04 * u01();
      gap_ = 0.03 + 0.03 * u01();
      static const bool kSongs = knob("PJ_BIRD_SONGS", 1) > 0;
      if (kSongs) {
        birdOf(midi);
        phrase_ = 0;
        song_ = (song_ + 1 + int(2 * u01())) % 3;  // (the next song: not the one just sung)
      }
      break;
    }
    case kHeli:
      rotHz_ = 4 + 2 * std::clamp((midi - 36) / 48.0, 0.0, 1.0);
      if (spin_ < 0.05) {  // (a new flight, from somewhere on its circle; one still in the air flies on)
        orbAng_ = 2 * math::kPi * u01();
        orbDir_ = u01() < 0.5 ? -1 : 1;
        orbBear_ = 0.6 * urand();
      }
      break;
    case kApplause: {
      // The key: the crowd's size (C2 80 hands' worth .. C6 all 960).
      const int n = std::clamp(80 + (midi - 36) * 22, 80, int(cl_.size()));
      for (int i = 0; i < int(cl_.size()); ++i) {
        Clapper& c = cl_[i];
        c.on = i < n;
        c.soft = 1;
        c.stopAt = 1e9;
        // They join one after another, each at his own moment: exponential, PJ_APPLAUSE_JOIN s the mean, the last within four
        // times it (0: all within 0.125 s, as before 2026-12-25: a first clap of the whole hall together).
        static const double kJoin = std::clamp(knob("PJ_APPLAUSE_JOIN", 0.35), 0.0, 3.0);
        const double u = u01();
        c.ph = 1 - c.rate * (kJoin > 0 ? kJoin * std::min(-std::log(std::max(u, 1e-9)), 4.0) : 0.125 * u);
        c.beat = c.rate;
      }
      break;
    }
    case kGun:
      shotT_ = 0;
      shotT0_ = std::clamp(0.0015 + 0.0025 * (72 - midi) / 36.0, 0.0012, 0.0045);
      shotP_ = vel_;
      {
        // Where this shot is heard from (PJ_GUN_PLACES=0: one place, as before 2026-12-03): 4-12 m from the
        // muzzle (log-uniform), the gun 1.3-1.7 m above the ground and the ear 1.5-1.9: the ground's
        // reflection the path difference later (1-3 ms) and 0.4-0.7 as strong (grass to packed earth); the
        // bullet's crack before the blast by the distance at 343 against ~850 m/s; the blast 1/d, re 6 m.
        static const bool kPlaces = knob("PJ_GUN_PLACES", 1) > 0;
        if (kPlaces) {
          const double d = 4 * std::exp(std::log(3.0) * u01()), h1 = 1.3 + 0.4 * u01(), h2 = 1.5 + 0.4 * u01();
          shotRefl_ = (std::hypot(d, h1 + h2) - std::hypot(d, h2 - h1)) / 343.0;
          shotReflG_ = 0.4 + 0.3 * u01();
          shotLead_ = d * (1 / 343.0 - 1 / 850.0);
          shotAmp_ = 6 / d;
        } else {
          shotLead_ = 0.004, shotRefl_ = 0.0025, shotReflG_ = 0.5, shotAmp_ = 1;
        }
      }
      break;
    default:
      break;
  }
}

void Sfx::noteOff(int midi) {
  if (t_ == kPhone) {
    // A key let go before the ring relay's hold is out: the current stays on to its end (a 60 ms key
    // rang nothing, its first stroke ~0.1 s in: 80 dB under a held key; PJ_PHONE_MINRING=0 as before).
    static const double kMinRing = std::max(0.0, knob("PJ_PHONE_MINRING", 0.25));
    if (phoneT_ < kMinRing && std::find(held_keys_, held_keys_ + nHeld_, midi) != held_keys_ + nHeld_) {
      if (std::find(phoneDefer_, phoneDefer_ + nDefer_, midi) == phoneDefer_ + nDefer_ && nDefer_ < kGongs)
        phoneDefer_[nDefer_++] = midi;
      return;
    }
    int* e = std::remove(held_keys_, held_keys_ + nHeld_, midi);
    if (e == held_keys_ + nHeld_) return;
    nHeld_ = int(e - held_keys_);
    held_ = nHeld_ > 0;
    ringSet();
    return;
  }
  if (midi != key_) return;
  held_ = false;
  if (t_ == kApplause) {
    // The end (the owner, 2026-12-25: "no one should stand out, all of them should stop more or less the same time, better a fade
    // out"): everyone claps on while the hall fades, over PJ_APPLAUSE_TAIL s, and all stop together.
    letGo_ = clock_;
    double sum = 0;
    int n = 0;
    for (Clapper& c : cl_)
      if (c.on) c.stopAt = clock_ + applauseTail(), sum += c.amp, ++n;
    clapMean_ = n ? sum / n : 1;
  }
}

bool Sfx::flightAt(double* x, double* z) const {
  if (t_ != kHeli || spin_ < 1e-4) return false;
  *x = 100 * std::sin(orbBear_) + 60 * std::cos(orbAng_), *z = 100 * std::cos(orbBear_) + 60 * std::sin(orbAng_);  // (its D and R below)
  return true;
}

float Sfx::sample(float* side) {
  clock_ += dt_;
  float y = 0, sd = 0;
  switch (t_) {
    case kFret: {
      // The finger's speed along the string: up and down a sine over the slide.
      if (slideT_ < slideDur_) {
        const double v = vMax_ * std::sin(math::kPi * slideT_ / slideDur_);
        windPh_ += v / winding_ * dt_ * (1 + 0.1 * urand());
        if (windPh_ >= 1) {  // a winding knocks the fingertip and the string
          windPh_ -= 1;
          set_.pluck(fretString_, 0.08 * (0.4 + vel_) * (1 + 0.3 * urand()), dt_, 0, dt_, 1.2);
        }
        if (++ctl_ >= 64) {  // the finger moves along: where it touches
          ctl_ = 0;
          float sh[ModalSet::kModes];
          const double x = 0.3 + 0.2 * slideT_ / slideDur_;
          for (int k = 0; k < ModalSet::kModes; ++k) sh[k] = float(stringShape(k + 1, x, 1));
          set_.setExcitation(fretString_, sh);
        }
      }
      slideT_ += dt_;
      y = set_.sample();
      sd = set_.side();
      break;
    }
    case kBreath: {
      env_ += (held_ ? breathOnA_ : breathOffA_) * ((held_ ? 1.0 : 0.0) - env_);
      if (++ctl_ >= 16) {
        ctl_ = 0;
        const double vowel = std::clamp((key_ - 40) / 10.0, 0.0, 4.0);
        // The lungs' pressure. The open glottis's turbulence saturates (the singer's cap on Re^2 / Rc^2, 30)
        // a little past its onset, and where the two lie depends on the vowel's load (~100-400 Pa on the open
        // vowels, ~500-2400 on keys 57-63's): 300 + 900 v Pa (PJ_BREATH_VEL=0, as before 2026-12-04) was past
        // the cap on every vowel but those, so there the velocity moved nothing (C3, C5: 0.3 dB from 16 to 127,
        // C4 20 dB). Now the tract blows at 2500 Pa x the envelope, past the cap on every vowel (the whisper's
        // colour the same at every strength), and the strength is the uncapped law's: the noise's pressure as
        // the flow's square, as the lungs' pressure, the velocity's.
        static const bool kVel = knob("PJ_BREATH_VEL", 1) > 0;
        singer_.control(110, vowel, env_ * (kVel ? 2500 : 300 + 900 * vel_), 1, 0, 5, key_, 16 * dt_);
      }
      // (x 2.5 with the velocity: the hard key as loud as the capped whisper was on most vowels, -40 dB at 88)
      y = float(singer_.sample() * 2e-3 * (kBreathVel() ? 2.5 * vel_ : 1.0));
      break;
    }
    case kSea: {
      // The wave's cycle: the crash (a fast rise), the wash (a slow fall), the backwash.
      if (held_ || env_ > 1e-3) {
        waveT_ += dt_;
        if (waveT_ > wavePeriod_ && held_) {
          waveT_ = 0;
          wavePeriod_ = 7 + 4 * u01();
          waveSize_ = 0.7 + 0.5 * u01();
        }
      }
      const double w = waveT_ < 0.4 ? waveT_ / 0.4 : std::exp(-(waveT_ - 0.4) / 1.4) + 0.08 * std::exp(-(waveT_ - 3) * (waveT_ - 3));
      env_ = held_ ? w * waveSize_ : env_ * (1 - dt_ / 2);
      // New bubbles at a rate following the wave (up to ~4000/s at the crash).
      double expect = 4000 * vel_ * env_ * dt_;
      while (expect > 0 && u01() < expect) {
        expect -= 1;
        for (Bubble& b : bub_) {
          if (b.on) continue;
          const double rmin = 0.3e-3, rmax = 8e-3, a = 1.5;
          const double R = fastPow(fastPow(rmin, -a) - u01() * (fastPow(rmin, -a) - fastPow(rmax, -a)), -1 / a) *
                           std::exp2((60 - key_) / 24.0);
          const double f = 3.26 / R, d = 0.043 * f + 0.0014 * std::pow(f, 1.5);
          if (f > 0.45 * fs_) break;
          b.re = 0;
          b.im = 1;
          b.w = float(2 * math::kPi * f * dt_);
          b.c = float(std::cos(b.w));
          b.s = float(std::sin(b.w));
          b.decay = float(std::exp(-d * dt_));
          b.chirp = float(1 + 0.1 * d * dt_);  // the radius shrinking: the pitch rises
          b.amp = float(R / 1e-3 * (0.5 + u01()));
          b.pan = 0.9f * urand();
          b.on = true;
          break;
        }
      }
      float by = 0, bsd = 0;
      for (Bubble& b : bub_) {
        if (!b.on) continue;
        const float re = b.re * b.c - b.im * b.s, im = b.re * b.s + b.im * b.c;
        b.re = re * b.decay;
        b.im = im * b.decay;
        // (chirp: the rotation's angle grows a little each sample: the rotation turned by that growth, d, small
        // enough for cos d = 1 - d^2/2, sin d = d. Its sine scaled and the cosine taken back from it, before
        // 2026-12-03, kept the cosine positive: no bubble turned past 9.57 kHz and one asked at 20 kHz sounded near 4.8.
        // A bubble whose pitch would pass 0.45 fs stays there and rings out: let go, until 2026-12-22, one that began
        // near it was cut at nearly its full swing.)
        const float d = b.w * (b.chirp - 1), cd = 1 - 0.5f * d * d;
        const float c2 = b.c * cd - b.s * d, s2 = b.s * cd + b.c * d;
        b.c = c2;
        b.s = s2;
        b.w += d;
        if (b.w > float(2 * math::kPi * 0.45)) b.chirp = 1;  // (it rings out there)
        const float o = b.amp * b.re;
        by += o;
        bsd += b.pan * o;
        if (b.re * b.re + b.im * b.im < 1e-8f) b.on = false;
      }
      // Each bubble rings from its sine phase (no click), so its decaying wave has a net area,
      // ~1/w of its swing, on the side its first swing takes: thousands a second at the crash add
      // up to an offset swelling and ebbing with the wave. A bubble's pressure at the microphone
      // has none (it follows the bubble's volume accelerating, which starts and ends at rest):
      // taken off below the bubbles (a first-order high-pass at 5 Hz; the largest bubbles ring at
      // ~150 Hz and more, untouched).
      {
        bubDc_ += bubDcA_ * (by - bubDc_);
        bubSdDc_ += bubDcA_ * (bsd - bubSdDc_);
        y += float(by - bubDc_);
        sd += float(bsd - bubSdDc_);
      }
      // The froth: bubbles too small and many to follow, a hiss.
      const float n = urand();
      hissLp_ += hissLpA_ * (n - hissLp_);
      hissHp_ += hissHpA_ * (hissLp_ - hissHp_);
      y += float(0.15 * std::sqrt(vel_ * env_) * (hissLp_ - hissHp_));
      y *= 0.38f;
      sd *= 0.38f;
      break;
    }
    case kBird: {
      // The gestures: syllables (a pressure pulse with a falling tension sweep), gaps.
      // (between two syllables the throat stays at the last one's pitch: until 2026-12-22 it sprang to the old
      // song's low note, fLo_, and the labia, still swinging, with it. PJ_BIRD_HOLD=0: so.)
      static const bool kHoldF = knob("PJ_BIRD_HOLD", 1) > 0;
      double p = -0.5, f = kHoldF && birdF_ > 0 ? birdF_ : fLo_;
      static const bool kSongs = knob("PJ_BIRD_SONGS", 1) > 0;
      if (kSongs && birdKey_ >= 0) {
        const BirdSong& sg = songs_[song_];
        if (phrase_ < sg.n) {
          const BirdPhrase& ph = sg.ph[phrase_];
          // (a soft key: fewer syllables in each phrase, as the old song's 3 .. 8)
          const int n = std::max(1, int(std::lround(ph.n * (0.5 + 0.7 * vel_))));
          if (sylT_ >= 0 && sylT_ < ph.dur) {
            const double u = sylT_ / ph.dur;
            p = std::sin(math::kPi * u);
            const double hi = ph.hi * fHiWobble_, lo = ph.lo * fHiWobble_;
            switch (ph.kind) {
              case 0: f = hi * fastPow(lo / hi, u) * (1 + 0.15 * std::exp(-u / 0.08)); break;  // (the hook)
              case 1: f = lo * fastPow(hi / lo, u); break;
              case 2: f = hi * fastPow(lo / hi, u); p = std::min(1.0, 4 * std::sin(math::kPi * u)); break;
              default: f = hi * fastPow(lo / hi, u); break;
            }
          }
          sylT_ += dt_;
          if (sylT_ > ph.dur + ph.gap) {
            sylT_ = 0;
            fHiWobble_ = 1 + 0.02 * urand();
            if (++syl_ >= n) { syl_ = 0; ++phrase_; sylT_ = -0.02 - 0.04 * u01(); }  // (a breath between phrases)
          }
        } else if (held_) {  // held: another song after a pause
          sylT_ += dt_;
          if (sylT_ > songGap_) {
            sylT_ = 0; syl_ = 0; phrase_ = 0;
            song_ = (song_ + 1 + int(2 * u01())) % 3;
            songGap_ = 0.6 + 1.0 * u01();
          }
        }
      } else if (syl_ < sylN_) {
        if (sylT_ < sylDur_) {
          const double u = sylT_ / sylDur_;
          p = std::sin(math::kPi * u);
          f = fHi_ * fastPow(fLo_ / fHi_, u) * (1 + 0.15 * std::exp(-u / 0.08));  // a little hook up at the start
        }
        sylT_ += dt_;
        if (sylT_ > sylDur_ + gap_) {
          sylT_ = 0;
          ++syl_;
          fHi_ *= 1 + 0.03 * urand();
        }
      } else if (held_) {  // held: the phrase again after a breath
        sylT_ += dt_;
        if (sylT_ > 0.4) { syl_ = 0; sylT_ = 0; }
      }
      birdF_ = f;
      // The labia: van der Pol, 8 substeps.
      const double w = 2 * math::kPi * f, mu = 0.25 * w, h = dt_ / 8;
      by_ += 1e-3 * w * urand() * h;  // (the air's turbulence: what starts the labia)
      for (int s = 0; s < 8; ++s) {
        by_ += h * (mu * (p - bx_ * bx_) * by_ - w * w * bx_);
        bx_ += h * by_;
      }
      if (!std::isfinite(bx_) || std::fabs(bx_) > 10) bx_ = by_ = 0;
      // The tract (the beak's opening follows the note): a resonance at f, Q 4.
      const double r = std::exp(-math::kPi * f / 4 / fs_), a1 = 2 * r * std::cos(w * dt_), a2 = -r * r;
      const double o = (1 - r) * bx_ + a1 * tract1_ + a2 * tract2_;
      tract2_ = tract1_;
      tract1_ = o;
      y = float(0.3 * vel_ * o);
      break;
    }
    case kPhone: {
      // The ring current: 20 Hz while the key is held, through the ringer's
      // capacitor and coils; it comes up as fast as the key was struck and
      // dies in ~30 ms when let go; its force on the armature (a polarised
      // ringer: as the current), the same full swing for every key. Coming
      // up, the first strokes reach only the nearer gong, unevenly, before
      // the swing locks in; let go, the arm coasts down through a few last,
      // uneven strokes.
      phoneT_ += dt_;
      if (nDefer_ > 0) {
        static const double kMinRing = std::max(0.0, knob("PJ_PHONE_MINRING", 0.25));
        if (phoneT_ >= kMinRing) {
          const int n = nDefer_;
          int keys[kGongs];
          std::copy(phoneDefer_, phoneDefer_ + n, keys);
          nDefer_ = 0;
          for (int i = 0; i < n; ++i) noteOff(keys[i]);
        }
      }
      ringEnv_ += (held_ ? phoneOnA_ : phoneOffA_) * ((held_ ? 1.0 : 0.0) - ringEnv_);
      // At rest (~0.3 s after the keys are let go, the swing gone) the ball
      // lies against the rim of the gong on its nearer side (with one key the
      // key's own, the bigger) and damps it, each mode by how much it swings
      // there: some of its partials, its fundamental too, die sooner; the
      // others ring on.
      restEnv_ += (held_ ? restOnA_ : restOffA_) * ((held_ ? 0.0 : 1.0) - restEnv_);
      ringPh_ = std::fmod(ringPh_ + 20 * dt_, 1.0);
      // The gongs slide toward their keys while keys are held (in pitch,
      // 0.4 s; retuned every 64 samples, ringing on); let go, they stay.
      if (held_ && (++glideCtl_ & 63) == 0)
        for (int i = 0; i < nRing_; ++i) {
          Gong& G = gong_[ring_[i]];
          const double d = G.target - G.pitch;
          if (std::fabs(d) < 1e-4) continue;
          tuneGong(G, std::fabs(d) < 2e-3 ? G.target : G.pitch + d * (1 - std::exp(-64 * dt_ / 0.4)), G.table);
        }
      const double Fd = 0.2 * ringEnv_ * std::sin(2 * math::kPi * ringPh_);
      const double wa = 2 * math::kPi * kArmF0, wb = 2 * math::kPi * kBallF0;
      // The arm's spring between the armature and the ball.
      const double Fs = kBallM * wb * wb * (ballX_ - armX_) + 2 * kBallZeta * kBallM * wb * (ballV_ - armV_);
      armV_ += (Fd - kArmM * wa * wa * armX_ - 2 * kArmZeta * kArmM * wa * armV_ + Fs) / kArmM * dt_;
      armX_ += armV_ * dt_;
      // The ball through this step without the gongs, the gong it would
      // strike on either side (the one it struck last, on the side it struck
      // it; on the other side the next one round: with two gongs, each its
      // side) where the ball strikes it without the ball; the contacts solved
      // with the step (a steel ball on a steel rim: ~0.1 ms).
      const double v1 = ballV_ - Fs / kBallM * dt_, x1 = ballX_ + v1 * dt_;
      double F[2] = {0, 0};
      int tg[2] = {-1, -1};
      if (nRing_ >= 2)
        for (int sd2 = 0; sd2 < 2; ++sd2) {
          tg[sd2] = ring_[sd2 == lastSide_ ? cur_ : (cur_ + 1) % nRing_];
          const Gong& G = gong_[tg[sd2]];
          double yg = 0, cg = 0;
          for (int k = 0; k < Gong::kN; ++k) {
            yg += G.exc[k] * (G.c00[k] * G.q[k] + G.c01[k] * G.v[k]);
            cg += G.exc[k] * G.exc[k] * G.c01[k];
          }
          const double gap = kGap * (sd2 == 0 ? 1 - kGapAsym : 1 + kGapAsym);
          const double over = (sd2 == 0 ? x1 : -x1) - (gap + yg);
          F[sd2] = hertz(over, cg * dt_ / kGongM + dt_ * dt_ / kBallM, kBallK);
        }
      ballV_ = v1 - (F[0] - F[1]) / kBallM * dt_;
      ballX_ += ballV_ * dt_;
      for (int sd2 = 0; sd2 < 2; ++sd2)
        if (F[sd2] > 0 && sd2 != lastSide_) {  // (a stroke from the other side: on round)
          lastSide_ = sd2;
          cur_ = (cur_ + 1) % nRing_;
        }
      for (int g = 0; g < kGongs; ++g) {
        Gong& G = gong_[g];
        if (G.pitch < 0) continue;
        if (G.still && g != tg[0] && g != tg[1]) continue;
        const float imp = float(((g == tg[0] ? F[0] : 0) + (g == tg[1] ? F[1] : 0)) * dt_ / kGongM);
        if (imp != 0) G.still = false;
        if (G.still) continue;
        float o = 0, most = 0;
        if (g == tg[0] && restEnv_ > 1e-3)  // (the ball at rest: on side 0's)
          for (int k = 0; k < Gong::kN; ++k) {
            const float r = 1 - float(restEnv_) * G.rest[k];
            G.q[k] *= r;
            G.v[k] *= r;
          }
        for (int k = 0; k < Gong::kN; ++k) {
          const float v0 = G.v[k] + imp * G.exc[k];
          const float q = G.c00[k] * G.q[k] + G.c01[k] * v0;
          G.v[k] = G.c10[k] * G.q[k] + G.c11[k] * v0;
          G.q[k] = q;
          o += G.rad[k] * G.v[k];
          most = std::max(most, std::fabs(G.v[k]));
        }
        if (most < 1e-15f && imp == 0) {  // (rung out, 300 dB and more under a stroke: at rest, before the floats go subnormal)
          std::fill(G.q, G.q + Gong::kN, 0.0f);
          std::fill(G.v, G.v + Gong::kN, 0.0f);
          G.still = true;
        }
        // (the low ones a little left, the high ones right)
        y += 0.5f * o;
        sd += G.pan * o;
      }
      y *= 0.83f;
      sd *= 0.83f;
      break;
    }
    case kHeli: {
      spin_ += (held_ ? heliOnA_ : heliOffA_) * ((held_ ? 1.0 : 0.0) - spin_);
      if (spin_ < 1e-4) break;
      // Its flight (PJ_HELI_FLY; 0: one place, as before 2026-12-03): circling 60 m round a point 100 m
      // off (its bearing within +-34 deg of ahead), 30 m up, at 35 m/s (a 10.8 s turn): 45 .. 163 m away.
      // Heard: the level 1/r (re 80 m, so the mean stays as before), the air taking more of the highs
      // the farther (the one-pole's corner ~ 1/r), Doppler on the rotors' and the turbine's rates
      // (1 / (1 + v_r / c): +-10 %), and its direction (the side signal, the bearing's sine).
      static const bool kFly = knob("PJ_HELI_FLY", 1) > 0;
      double dop = 1, gain = 1, lp = heliLpBase_, pan = 0;
      if (kFly) {
        constexpr double R = 60, D = 100, H = 30, V = 35, C = 343, Ref = 80;
        auto at = [&](double a, double* x, double* z) {
          *x = D * std::sin(orbBear_) + R * std::cos(a);
          *z = D * std::cos(orbBear_) + R * std::sin(a);
        };
        double x, z, x2, z2;
        at(orbAng_, &x, &z);
        const double dA = orbDir_ * V / R * dt_;
        at(orbAng_ + dA, &x2, &z2);
        const double r = std::sqrt(x * x + z * z + H * H), r2 = std::sqrt(x2 * x2 + z2 * z2 + H * H);
        dop = 1 / (1 + (r2 - r) / dt_ / C);
        gain = Ref / r;
        lp = std::min(0.9, heliLpBase_ * Ref / r);
        pan = 0.8 * x / std::hypot(x, z);
        orbAng_ += dA;
        if (orbAng_ > 2 * math::kPi) orbAng_ -= 2 * math::kPi;
        if (orbAng_ < 0) orbAng_ += 2 * math::kPi;
      }
      const double rot = rotHz_ * spin_ * dop;
      // Four blades: a passage each quarter turn.
      const double prev = rotPh_;
      rotPh_ += 4 * rot * dt_;
      if (std::floor(rotPh_) != std::floor(prev)) {  // a blade meets its predecessor's vortex
        for (int i = 7; i > 0; --i) pulseAmp_[i] = pulseAmp_[i - 1];
        pulseAmp_[0] = float(spin_ * spin_ * (0.85 + 0.3 * u01()));
      }
      const double tp = (rotPh_ - std::floor(rotPh_)) / (4 * std::max(rot, 0.1));  // s since the passage
      const double tau = 0.0012, t0 = 3 * tau, z = (tp - t0) / tau;
      double o = pulseAmp_[0] * z * std::exp(-z * z);                          // the slap (BVI)
      const double tz = (tp - 0.012) / 0.006;
      // thickness noise, a negative pulse; its mean over the passage (its area 0.006 sqrt(pi) over
      // the passage's length) given back, so each passage's wave has no offset
      o -= 0.35 * pulseAmp_[0] * (std::exp(-tz * tz) - 0.006 * std::sqrt(math::kPi) * 4 * std::max(rot, 0.1));
      tailPh_ += 2 * 6.5 * rot * dt_;                                           // the tail rotor (2 blades)
      const double tt = (tailPh_ - std::floor(tailPh_)) / (2 * 6.5 * std::max(rot, 0.1)), zt = (tt - 0.002) / 0.0006;
      o += 0.25 * spin_ * zt * std::exp(-zt * zt);
      whinePh_ += 6800 * spin_ * dop * dt_;
      o += 0.015 * spin_ * std::sin(2 * math::kPi * whinePh_) * (1 + 0.3 * urand());  // the turbine
      heliLp_ += lp * (o - heliLp_);  // (the air between: the highs go)
      y = float(0.5 * vel_ * gain * heliLp_);
      sd += float(pan * y);
      break;
    }
    case kApplause: {
      // Every 32 samples the clappers move on: each one's phase through the
      // block (the beat seekers pulled toward their neighbours' claps, dphi
      // = k / 2 pi sum sin(2 pi (phi_j - phi_i)) / n, and the hall's beat
      // as a whole: the seekers' mean phase, weaker); a clap within it is
      // put at its sample.
      constexpr int kBlk = 32;
      if (clapCtl_-- <= 0) {
        clapCtl_ = kBlk - 1;
        double zr = 0, zi = 0;
        int nz = 0;
        // How keenly the beat is sought: PJ_APPLAUSE_SYNC (0: each in his own time; 1, with PJ_APPLAUSE_JOIN 0: before 2026-12-25), and
        // in a long applause of at least a moderate velocity (from 57, wholly from 70) up to PJ_APPLAUSE_SYNC_LATE from the 15th second
        // on, over 10 s more: a part of the hall finds a common beat, the rest go on in their own time.
        static const double kSync = std::clamp(knob("PJ_APPLAUSE_SYNC", 0.0), 0.0, 2.0), kLate = std::clamp(knob("PJ_APPLAUSE_SYNC_LATE", 0.45), 0.0, 2.0);
        const double sync = std::max(kSync, kLate * std::clamp((clock_ - 15) / 10, 0.0, 1.0) * std::clamp((keyVel_ - 0.45) / 0.1, 0.0, 1.0));
        // (the fast ones tire: a quarter slower in the end, by a 20 s time constant)
        static const double kTire = std::clamp(knob("PJ_APPLAUSE_TIRE", 0.25), 0.0, 0.6);
        const double tired = 1 - kTire * (1 - std::exp(-clock_ / 20));
        for (Clapper& c : cl_)
          if (c.on && c.k > 0) {
            c.cph = std::cos(2 * math::kPi * c.ph);
            c.sph = std::sin(2 * math::kPi * c.ph);
            zr += c.cph;
            zi += c.sph;
            ++nz;
          }
        if (nz) zr /= nz, zi /= nz;
        for (size_t i = 0; i < cl_.size(); ++i) {
          Clapper& c = cl_[i];
          if (!c.on) continue;
          double dph = c.beat * kBlk * dt_;
          if (c.k > 0) {
            double pull = 0;
            int n = 0;
            // (sin(b - a) = sin b cos a - cos b sin a: this block's cosines and sines.)
            for (int j : c.nb)
              if (cl_[j].on && j != int(i)) {
                pull += cl_[j].sph * c.cph - cl_[j].cph * c.sph;
                ++n;
              }
            if (n) pull /= n;
            pull += 0.5 * (zi * c.cph - zr * c.sph);  // |Z| sin(arg Z - a)
            dph = std::max(dph + sync * c.k / (2 * math::kPi) * pull * kBlk * dt_, 0.0);
          }
          if (c.ph + dph >= 1) {
            if (clock_ >= c.stopAt) {
              c.on = false;
              continue;
            }
            // (Its sample within the block: t counts up from minus that.)
            if (c.t > 0.015) ringing_.push_back(int(i));
            c.t = -(1 - c.ph) / dph * kBlk * dt_;
            // (The fade: by the cube of the time left, -18 dB half way; who claps louder than most, near the front, comes down to
            // the others' mean in the first third of it, so that nobody is heard alone.)
            c.soft = 1;
            if (c.stopAt < 1e8) {
              const double u = std::clamp((clock_ - letGo_) / applauseTail(), 0.0, 1.0);
              c.soft = float((1 - u) * (1 - u) * (1 - u) * std::pow(std::min(1.0, clapMean_ / c.amp), std::min(1.0, 3 * u)));
            }
            c.ph += dph - 1;
            c.beat = c.rate * (c.k > 0 ? 1.0 : tired) * (1 + 0.08 * urand()) * (0.9 + 0.2 * vel_);  // the next beat's jitter
          } else {
            c.ph += dph;
          }
        }
      }
      // The impact: a ~0.6 ms burst into the palms' air, which rings
      // ~15 ms; only those ringing are stepped.
      for (size_t r = 0; r < ringing_.size();) {
        Clapper& c = cl_[ringing_[r]];
        float x = 0;
        if (c.t >= 0 && c.t < 0.0006) x = c.amp * c.soft * urand() * float(1 - c.t / 0.0006);
        c.t += dt_;
        const float o = c.b0 * x + c.a1 * c.y1 + c.a2 * c.y2;
        c.y2 = c.y1;
        c.y1 = o;
        y += o;
        sd += c.pan * o;
        if (c.t > 0.015) {
          c.y1 = c.y2 = 0;
          ringing_[r] = ringing_.back();
          ringing_.pop_back();
        } else {
          ++r;
        }
      }
      y *= float(0.3 * vel_);
      sd *= float(0.3 * vel_);
      // The shouts: "BRA-vo", ~0.65 s: the lips closed (b: the voice
      // under them), released; the tongue tip's tap (r, ~18 ms); a long
      // stressed a, its pitch rising and falling; the lower lip to the teeth
      // (v: a slit, voiced and hissing); o, falling, the breath let go.
      const bool ctl = ++shoutCtl_ >= 32;
      if (ctl) shoutCtl_ = 0;
      for (Shout& s : shout_) {
        if (s.t > 0.8) continue;
        if (s.t < 0) {
          s.t += dt_;
          continue;
        }
        if (ctl || s.t < dt_ * 1.5) {
          const double t = s.t;
          double f0 = t < 0.15 ? 0.95 + 0.25 * t / 0.15 : t < 0.3 ? 1.2 - 0.15 * (t - 0.15) / 0.15
                                                                    : 1.05 - 0.25 * std::min((t - 0.3) / 0.32, 1.0);
          const double lung = s.lung * std::clamp(t / 0.02, 0.0, 1.0) * std::clamp((0.65 - t) / 0.1, 0.0, 1.0);
          if (t < 0.035) s.v.setConstriction(1.0, 0.002);          // b
          else if (t < 0.05) s.v.setConstriction(1.0, 0);
          else if (t < 0.068) s.v.setConstriction(0.88, 0.01);     // r: the tap on the ridge
          else if (t < 0.30) s.v.setConstriction(0.88, 0);
          else if (t < 0.37) s.v.setConstriction(1.0, 0.08);      // v: lip and teeth
          else s.v.setConstriction(1.0, 0);
          s.v.control(s.f * f0, t < 0.31 ? 2.0 : 1.0, lung, 0.1, 0, 5, s.note, 32 * dt_);
        }
        const float o = float(s.v.sample() * 4e-3) * s.gain;
        y += o;
        sd += s.pan * o;
        s.t += dt_;
      }
      break;
    }
    case kGun: {
      if (shotT_ > 0.3 + shotLead_) break;
      const double t = shotT_, T = shotT0_;
      // The bullet's N-wave, then the blast (Friedlander) and its ground reflection.
      const double tn = 0.0003;
      double o = t < tn ? 0.4 * (1 - 2 * t / tn) : 0;
      // (Friedlander's form with its decay equal to the positive phase, (1 - t/T) exp(-t/T): its
      // negative phase as large as its positive one, as a far-field pressure must be; with exp(-1.8 t/T)
      // it had 0.25 T of net area, an offset under every shot)
      auto blast = [&](double tb) { return tb >= 0 ? (1 - tb / T) * std::exp(-tb / T) : 0.0; };
      o += shotAmp_ * (blast(t - shotLead_) + shotReflG_ * blast(t - shotLead_ - shotRefl_));
      gunLp_ += gunLpA_ * (o - gunLp_);  // (a little band limit)
      y = float(shotP_ * gunLp_);
      shotT_ += dt_;
      break;
    }
  }
  *side = sd;
  return y;
}

}  // namespace pajupilli
