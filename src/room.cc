#include "room.h"
#include "kerneltime.h"

#include "knob.h"
#include "rng.h"
#include "vmath.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#ifdef __AVX512F__
#include <immintrin.h>
#endif

namespace pajupilli {

namespace {

constexpr RoomSpec kRooms[] = {
    {"dry", 0, 0, 2},
    {"booth", 40, 0.3, 1.5},      // a small, dead room (a drum booth)
    {"studio", 150, 0.5, 2},      // a small studio, damped
    // (a small hall: the geometric middle of the studio and the hall in volume and decay; a house's reception hall,
    // a takht's place; the microphones as near as keeps the hall's share of direct sound, the critical
    // distance being 1.5 m here against 2.1)
    {"smallhall", 600, 0.95, 2},
    {"hall", 2500, 1.8, 3},       // a chamber-music hall
    {"concert", 18000, 2.0, 8},   // a symphony hall: where the timpani belong (research/timpani.md 12.8b)
    {"vineyard", 18000, 2.0, 8},  // Berlin Philharmonie vineyard terrace variant (OrchestraReview Together #8)
    {"church", 15000, 4.0, 6},    // a stone church
    {"gated", 3000, 4.0, 3, 0.5},  // a big live room, its ambience compressed and gated (80s snare, toms)
};
constexpr double kC = 343;

bool isPrime(int n) {
  if (n < 2) return false;
  for (int d = 2; d * d <= n; ++d)
    if (n % d == 0) return false;
  return true;
}

}  // namespace

const RoomSpec* findRoom(const std::string& name) {
  for (const RoomSpec& r : kRooms)
    if (name == r.name) return &r;
  return nullptr;
}

void Room::setGate(const DrumGate& s) {
  Gate& g = gate_;
  g.on = s.on;
  g.close = s.close;
  // The key's band: a second-order band-pass, its -3 dB points at lo and hi.
  const double f0 = std::sqrt(s.lo * s.hi), w = 2 * M_PI * f0 / fs_, al = std::sin(w) * (s.hi - s.lo) / (2 * f0);
  g.b0 = float(al / (1 + al));
  g.a1 = float(-2 * std::cos(w) / (1 + al));
  g.a2 = float((1 - al) / (1 + al));
  g.kFast = float(std::exp(-1 / (s.decay * fs_)));
  g.kSlow = float(1 - std::exp(-1 / (0.05 * fs_)));
  g.kPeak = float(std::exp(-1 / (6.0 * fs_)));
  g.kOpen = float(1 - std::exp(-1 / (0.0005 * fs_)));
  g.kShut = float(1 - std::exp(-1 / (std::max(0.003, s.release) / 3 * fs_)));
  g.open = s.close ? 1.0f : float(std::pow(10, s.body / 20));
  g.shut = float(std::pow(10, -s.range / 20));
  g.thresh = float(std::pow(10, -s.thresh / 20));
  g.stay = float(std::pow(10, -(s.thresh + 4) / 20));  // (the hysteresis)
  g.drop = float(std::pow(10, -s.drop / 20));
  g.hold = int(s.hold * fs_);
  g.gain = g.shut;
}

// One sample of the key. A stroke (the fast level jumping over the slow one, within the threshold
// of the recent loudest) opens it at once; the hold is counted from where the key has fallen
// `drop` under the stroke's peak or under the closing threshold; then it shuts.
float Room::Gate::step(float in) {
  const float y = b0 * (in - x2) - a1 * y1 - a2 * y2;
  x2 = x1; x1 = in;
  y2 = y1; y1 = std::fabs(y) > 1e-15f ? y : 0.0f;
  const float a = std::fabs(y);
  fast = std::max(a, fast * kFast);
  slow += (fast - slow) * kSlow;
  peak = std::max(fast, peak * kPeak);
  if (fast > 1.7f * slow && fast > std::max(1e-5f, thresh * peak)) {
    if (left == 0) stroke = 0;  // (a new stroke's own peak)
    left = hold + 1;
  }
  if (left > 0) {
    stroke = std::max(stroke, fast);
    if (fast > stay * peak && fast > drop * stroke) left = hold + 1;
    else --left;
  }
  gain += left > 0 ? (open - gain) * kOpen : (shut - gain) * kShut;
  return gain;
}

Room::Room(const RoomSpec& spec, const std::vector<double>& x, double fs) : spec_(spec), x_(x), fs_(fs) {
  const int ns = int(x.size());
  // A shoebox 2.604 : 2.134 : 1 (length, width, height), its surface and mean free path. No two sides in a small
  // integer ratio (the owner, 2026-11-30: their reflections and modes would fall together; before, 2 : 1.4 : 0.7,
  // the width twice the height): of the shapes with that one's surface within 1 %, the farthest from every
  // ratio p/q up to 9 (log distance x sqrt(pq)), then the evenest first 400 modes; 0.5 % of those within 0.02 of
  // their mean spacing of the next, 28 % before. PJ_ROOM_SHAPE=0: as before.
  const bool shape = knob("PJ_ROOM_SHAPE", 1) > 0;
  // (PJ_CONCERT_NARROW, 1: a narrower shoebox for the 18 000 m^3 symphony hall, 2.771 : 1.347 : 1 ->
  // 46.8 x 22.8 x 16.9 m (Musikverein/Boston width), 0.0 % clustered modes in the first 400 and first
  // side-wall reflections at 44-50 ms instead of 69-74 ms on the 31.6 m box. 0: the old 2.604:2.134:1.)
  const bool narrowConcert = (std::strcmp(spec.name, "concert") == 0 || std::strcmp(spec.name, "vineyard") == 0) &&
                             knob("PJ_CONCERT_NARROW", 1) > 0;
  const double rl = narrowConcert ? 2.771 : shape ? 2.1340 * 1.2200 : 2;
  const double rw = narrowConcert ? 1.347 : shape ? 2.1340 : 1.4;
  const double rh = narrowConcert ? 1.0 : shape ? 1 : 0.7;
  const double v = std::max(spec.volume, 1.0), a = std::cbrt(v / (rl * rw * rh));
  const double len = rl * a, wid = rw * a, hei = rh * a;
  const double surface = 2 * (len * wid + len * hei + wid * hei);
  const double mfp = 4 * v / surface;
  // (PJ_ROOM_RT60: the middle's reverberation time in s instead of the room's own, a measured room rendered in the
  // named one's walls; 0: the room's. PJ_ROOM_RTHIGH: the middle's time over the top's, walls and air taking the
  // highs; 3: as before. nuotintaja reads both from the recording's fastest falls, 2026-12-11.)
  const double rtKnob = knob("PJ_ROOM_RT60", 0.0);
  const double rt = std::max(rtKnob > 0 ? rtKnob : spec.rt60, 0.05), rtHigh = rt / std::max(1.0, knob("PJ_ROOM_RTHIGH", 3.0));
  // (PJ_CONCERT_BASSRT: the symphony hall's reverberation time in the bass, x the middle's; 1: as the middle)
  const double bassRt = std::strcmp(spec.name, "concert") == 0 ? std::max(1.0, knob("PJ_CONCERT_BASSRT", 1.0)) : 1.0;
  bassA_ = float(1 - std::exp(-2 * M_PI * knob("PJ_ROOM_BASSHZ", 200) / fs));
  // The deep bass of the early sound one signal at both microphones (PJ_ROOM_BASSMONO, Hz: the side's high-pass,
  // fourth-order Butterworth; 0: as before). The pair is 2 m wide: a player 4-5 m to one side, as a string
  // orchestra's basses sit, reaches the far microphone 5 ms after the near one, a half period at 80-120 Hz, so its
  // direct sound and its first reflections came out of phase in the two channels (a GM 49 section's E1: the
  // channels' correlation -0.6 in 30-120 Hz, the side 6 dB over the mid, the mono sum 7-9 dB down). Under a hall's
  // bass a real pair's paths are many and the main system's centre holds the low end together; the side is kept
  // above the corner (the stage's width) and in the late reverberation (the hall's envelopment).
  // The late field's deep bass likewise (PJ_ROOM_BASSMONO_LATE, Hz; 0: as before): the network's two taps are
  // orthogonal, its left and right uncorrelated at every frequency, where a diffuse field at two microphones 2 m apart
  // is coherent as sin(kd)/kd: over 0.6 under 50 Hz, its first zero at 86 Hz. So its side is high-passed there too,
  // lower down; the hall's envelopment, its uncorrelated sides, stays above.
  auto sideHp = [&](double fc, double (&B)[2][3], double (&A)[2][2]) {
    const double k = std::tan(M_PI * fc / fs);
    for (int j = 0; j < 2; ++j) {
      const double q = 1 / (2 * std::cos(M_PI * (2 * j + 1) / 8)), nrm = 1 / (1 + k / q + k * k);
      B[j][0] = nrm, B[j][1] = -2 * nrm, B[j][2] = nrm;
      A[j][0] = 2 * (k * k - 1) * nrm, A[j][1] = (1 - k / q + k * k) * nrm;
    }
  };
  if (const double fc = knob("PJ_ROOM_BASSMONO", 160); fc > 0 && fc < 0.4 * fs) sideHp_ = true, sideHp(fc, sideB_, sideA_);
  if (const double fc = knob("PJ_ROOM_BASSMONO_LATE", 90); fc > 0 && fc < 0.4 * fs) lateHp_ = true, sideHp(fc, lateB_, lateA_);
  // (PJ_ROOM_DENSE: 32 lines, twice the modes; 0: 16, as before. Above ~1 kHz a hall's modes overlap by thousands, and
  // a pure tone's level at the two microphones comes and goes independently, Rayleigh-like; with 16 lines of the
  // mean free path the network had 0.4 modes per Hz in the hall, about one in a mode's width: its peaks and dips
  // stood out (the level's scatter 6.6 dB against 5.6 for a diffuse field) and, its poles being the same for every
  // tap, fell on the same keys in both channels (their levels' correlation 0.25 against 0): the grand's treble
  // jumped by 4.5 dB a semitone in the late sound alone against 3.0 for a diffuse field.)
  static const bool kDense = knob("PJ_ROOM_DENSE", 1) > 0;
  // (PJ_ROOM_LOW_EVEN=1, OrchestraReview Cello/Bass #4: widen prime FDN delay spread (0.42..1.85 mfp)
  // with golden-ratio fractional dispersion in concert/vineyard halls to break up low-frequency mode
  // clustering under 150 Hz; 0 restores uniform 0.5..1.6 mfp.)
  static const bool kLowEven = knob("PJ_ROOM_LOW_EVEN", 1) > 0;
  const bool hallLowEven = kLowEven && kDense && (std::strcmp(spec.name, "concert") == 0 || std::strcmp(spec.name, "vineyard") == 0);
  nl_ = kDense ? kLines : kLines / 2;
  double g2 = 0;
  for (int k = 0; k < nl_; ++k) {
    // Spread 0.5 .. 1.6 mean free paths, prime lengths (no common echoes).
    const double frac = double(k) / (nl_ - 1);
    const double gr = hallLowEven ? 0.03 * (std::fmod(k * 0.61803398875, 1.0) - 0.5) : 0.0;
    const double span = hallLowEven ? (0.42 + 1.43 * frac + gr) : (0.5 + 1.1 * frac);
    int n = int(mfp / kC * fs * span);
    n = std::max(n, 2 * kBlock + 1);
    if (kDense && k > 0) n = std::max(n, len_[k - 1] + 1);  // (no two alike)
    while (!isPrime(n)) ++n;
    n = std::min(n, kLineRing - 1);
    len_[k] = n;
    const double gl = fastPow(10.0, -3.0 * n / (fs * rt));  // per pass, low
    const double gh = fastPow(10.0, -3.0 * n / (fs * rtHigh));
    // One pole: DC gain gl, Nyquist gain gh.
    a1_[k] = float((gl - gh) / (gl + gh));
    b0_[k] = float(gl * (1 - a1_[k]));
    // (the bass rings longer in a large hall, its warmth: under PJ_ROOM_BASSHZ the decay time x bassRt)
    bassC_[k] = float(fastPow(10.0, -3.0 * n / (fs * rt * bassRt)) / gl - 1);
    g2 += gl * gl;
  }
  g2 /= nl_;
  line_.assign(size_t(nl_) * kLineRing, 0.0f);
  // Diffuse field: p_rev^2 = 16 pi / A p(1 m)^2. An input of unit energy
  // circulates as 1 / (1 - g^2) over the lines; a unit tap sees 1/lines of it.
  const double absorption = 0.161 * v / rt;
  inGain_ = spec.volume > 0 ? float(std::sqrt(double(nl_)) * std::sqrt(16 * M_PI / absorption * (1 - g2))) : 0.0f;
  // Random unit directions over the lines (fixed seed): no source or listener
  // is aligned with the mixing matrix's own rows (a Hadamard row folds back
  // into a single line after one pass).
  Rng seed(kDense ? streamSeed(Stream::kRoomDenseLines) : 12345);  // (kept: src/rng.h)
  auto gauss = [&]() {
    double t = 0;
    for (int j = 0; j < 4; ++j) t += 0.5 * seed.sym();  // (each in -0.5 .. 0.5)
    return t;
  };
  auto unitRows = [&](std::vector<float>& m, int rows) {
    m.assign(size_t(rows) * kLines, 0.0f);
    for (int r = 0; r < rows; ++r) {
      double nn = 0;
      for (int k = 0; k < nl_; ++k) { const double g = gauss(); m[r * kLines + k] = float(g); nn += g * g; }
      for (int k = 0; k < nl_; ++k) m[r * kLines + k] = float(m[r * kLines + k] / std::sqrt(nn));
    }
  };
  unitRows(inDir_, ns);
  unitRows(outDir_, ns + 2);
  {  // The two microphones: orthogonal taps (an uncorrelated reverberant field).
    float* l = &outDir_[ns * kLines];
    float* r = &outDir_[(ns + 1) * kLines];
    double d = 0, nn = 0;
    for (int k = 0; k < nl_; ++k) d += l[k] * r[k];
    for (int k = 0; k < nl_; ++k) { r[k] = float(r[k] - d * l[k]); nn += r[k] * r[k]; }
    for (int k = 0; k < nl_; ++k) r[k] = float(r[k] / std::sqrt(nn));
  }
  // Diffusers: 0.11, 0.23, 0.37 mean free paths (prime).
  const double df[kDiff] = {0.11, 0.23, 0.37};
  for (int j = 0; j < kDiff; ++j) {
    int n = std::clamp(int(mfp / kC * fs * df[j]), 17, kDiffRing - 1);
    while (!isPrime(n)) ++n;
    diffLen_[j] = n;
  }
  diff_.assign(size_t(ns) * kDiff * kDiffRing, 0.0f);
  ring_.assign(size_t(ns) * kSpan, 0.0f);
  eRing_.assign(2 * size_t(kSpan), 0.0f);
  // Between players: direct sound.
  dDelay_.assign(ns * ns, 0);
  dGain_.assign(ns * ns, 0.0f);
  for (int to = 0; to < ns; ++to)
    for (int from = 0; from < ns; ++from) {
      if (to == from) continue;  // its own sound is in its own model
      const double r = std::max(0.6, std::fabs(x[to] - x[from]));
      // Players hear one block late: shorten their paths by a block.
      dDelay_[to * ns + from] = std::clamp(int(std::lround(r / kC * fs)) - kBlock, 0, kRing - kBlock - 1);
      dGain_[to * ns + from] = float(1 / r);
    }
  // To the microphones: image sources up to second order. Stage: the players
  // 3 m from the front wall (at most a fifth of the length), 1.2 m high; the
  // microphones 1.5 m high, the listener distance further, 2 m apart, aimed
  // 55 degrees out to their sides (a + (1 - a) cos: a reflection off the right
  // wall is louder in the right channel, the left wall's in the left: the
  // early sound mirrors the stage). Walls absorb differently: hard side walls
  // (0.4 x the mean), front, back and ceiling 0.8 x, the audience floor 2.5 x.
  if (spec.volume > 0) {
    // (PJ_CONCERT_LISTENER: the symphony hall's main microphones, m from the players; further back,
    // less of the direct sound against the reflections and the reverberation. -seat stalls / PJ_SEAT_POS=stalls:
    // a concertgoer's seat at 2.6x critical distance, +8..+12 dB room over direct.)
    const char* seatEnv = std::getenv("PJ_SEAT_POS");
    const bool stalls = seatEnv && std::strcmp(seatEnv, "stalls") == 0;
    const double rc = std::sqrt(absorption / (16 * M_PI));
    const double listenerBase = (std::strcmp(spec.name, "concert") == 0 || std::strcmp(spec.name, "vineyard") == 0)
                                    ? knob("PJ_CONCERT_LISTENER", spec.listener) : spec.listener;
    const double listener = stalls ? std::max(listenerBase, 2.6 * rc) : listenerBase;
    const double ys = std::min(3.0, 0.2 * len), ym = std::min(ys + listener, len - 1);
    // (further back than the stage's line, RoomSpec::back: towards the front wall, 0.6 m from it at
    // the least; every path that much sooner, so that a kit back there still plays with the band)
    const double yb = spec.back > 0 ? std::min(ys, std::max(0.6, ys - spec.back)) : ys, far = listener + (ys - yb);
    const int lead = int(std::lround((ys - yb) / kC * fs));
    const double alpha = std::min(0.9, absorption / surface);
    wid_ = wid, len_m_ = len, hei_ = hei, ys_ = ys, alpha_ = alpha, yb_ = yb, lead_ = lead;
    auto refl = [&](double k) { return std::sqrt(1 - std::min(0.95, k * alpha)); };
    const double bSide = refl(0.4), bEnd = refl(0.8), bCeil = refl(0.8), bFloor = refl(2.5);
    auto image = [](int u, double c, double d) { return u % 2 == 0 ? u * d + c : (u + 1) * d - c; };
    for (int s = 0; s < ns; ++s)
      for (int mic = 0; mic < 2; ++mic) {
        const double sx = std::clamp(wid / 2 + x[s] + spec.stageX, 0.3, wid - 0.3), sy = yb, sz = std::min(1.2, hei / 2);
        const double mx = wid / 2 + (mic ? 1.0 : -1.0), my = ym, mz = std::min(1.5, hei / 2);
        const double ax = std::sin(kMicAngle) * (mic ? 1 : -1), ay = -std::cos(kMicAngle);  // towards the stage
        // (PJ_ROOM_ORDER: how many bounces the paths are followed for, 2 .. 5.)
        static const int kOrder = std::clamp(int(knob("PJ_ROOM_ORDER", 2)), 2, 5);
        for (int u = -kOrder; u <= kOrder; ++u)
          for (int w = -kOrder; w <= kOrder; ++w)
            for (int z = -kOrder; z <= kOrder; ++z) {
              const int order = std::abs(u) + std::abs(w) + std::abs(z);
              if (order > kOrder) continue;
              const double dx = image(u, sx, wid) - mx, dy = image(w, sy, len) - my, dz = image(z, sz, hei) - mz;
              const double r = std::sqrt(dx * dx + dy * dy + dz * dz);
              const int d = std::max(0, int(std::lround(r / kC * fs)) - lead);
              if (d >= kRing - kBlock) continue;
              double g = fastPow(bSide, std::abs(u)) * fastPow(bEnd, std::abs(w));
              // (the height's bounces alternate: an image above met the ceiling first, one below the floor)
              const int hits = std::abs(z), first = (hits + 1) / 2, second = hits / 2;
              g *= fastPow(bFloor, z < 0 ? first : second);
              g *= fastPow(bCeil, z > 0 ? first : second);
              // (PJ_ROOM_SEAT_AVG=1, OrchestraReview Cello/Bass #4: soften hard 2nd-order vertical
              // floor/ceiling comb dips in concert/vineyard halls for smoother low-register response; 0: prior.)
              static const bool kSeatAvg = knob("PJ_ROOM_SEAT_AVG", 1) > 0;
              if (kSeatAvg && z != 0 && order >= 2 && (std::strcmp(spec.name, "concert") == 0 || std::strcmp(spec.name, "vineyard") == 0))
                g *= 0.85;
              const double cosT = (dx * ax + dy * ay) / std::max(r, 1e-9);
              g *= kMicPattern + (1 - kMicPattern) * cosT;
              Tap tp{s, mic, d, float(g / std::max(r, 0.5)), u, w, z};
              // (The image is the source mirrored: the path leaves the source itself in the
              // image's direction with each hit wall's component turned round.)
              tp.n[0] = float(-dx / std::max(r, 1e-9)) * (u & 1 ? -1 : 1);
              tp.n[1] = float(-dy / std::max(r, 1e-9)) * (w & 1 ? -1 : 1);
              tp.n[2] = float(-dz / std::max(r, 1e-9)) * (z & 1 ? -1 : 1);
              // A large hall's walls are not mirrors: balcony fronts, boxes and panels throw part
              // of each first and second reflection back a little later and from nearby, a cluster
              // around the mirror path. Half of its energy (PJ_ROOM_SCATTER) goes there, the side
              // walls' into six arrivals, the others' into three, each up to 0.6 mean free paths
              // later, its own for each microphone: the sound mixes before the reverberation.
              static const double kScatter = std::clamp(knob("PJ_ROOM_SCATTER", 0.5), 0.0, 0.95);
              const int nScat = spec.volume >= 1000 && spec.gate == 0 && kScatter > 0 && order >= 1 && order <= 2 ? (u != 0 ? 6 : 3) : 0;
              const float whole = tp.gain;
              if (nScat) tp.gain = float(whole * std::sqrt(1 - kScatter));
              early_.push_back(tp);
              // (the draws from the source, the microphone and the image's indices)
              Rng h((uint64_t(uint16_t(s)) << 48) | (uint64_t(uint16_t(mic)) << 32) | (uint64_t(uint8_t(u + 128)) << 16) |  // (kept: src/rng.h)
                    (uint64_t(uint8_t(w + 128)) << 8) | uint64_t(uint8_t(z + 128)));
              for (int q = 0; q < nScat; ++q) {
                const double extra = mfp * (0.08 + 0.52 * h.unit());
                const int ds = std::max(0, int(std::lround((r + extra) / kC * fs)) - lead);
                if (ds >= kRing - kBlock) continue;
                Tap sc = tp;
                sc.delay = ds;
                sc.gain = float(whole * std::sqrt(kScatter / nScat) * r / (r + extra));
                sc.scattered = true;
                early_.push_back(sc);
              }
            }
        // Vineyard hall early lateral terrace reflections (30-60 ms after direct sound, OrchestraReview
        // Together #8): active for -room vineyard or PJ_CONCERT_VINEYARD=1 on concert, T20 unchanged.
        const bool vineyard = std::strcmp(spec.name, "vineyard") == 0 ||
                              (std::strcmp(spec.name, "concert") == 0 && knob("PJ_CONCERT_VINEYARD", 0) > 0);
        if (vineyard) {
          const double halfW = 8.75;  // 17.5 m terrace span -> lateral arrivals ~31-42 ms after direct
          for (int side : {-1, 1}) {
            const double wallX = wid / 2 + side * halfW;
            const double dx = (2 * wallX - sx) - mx, dy = sy - my, dz = sz - mz;
            const double r = std::sqrt(dx * dx + dy * dy + dz * dz);
            const int d = std::max(0, int(std::lround(r / kC * fs)) - lead);
            if (d >= kRing - kBlock) continue;
            const double cosT = (dx * ax + dy * ay) / std::max(r, 1e-9);
            const double g = 0.62 * bSide * (kMicPattern + (1 - kMicPattern) * cosT);
            Tap tp{s, mic, d, float(g / std::max(r, 0.5)), side, 0, 0};
            tp.n[0] = float(dx / std::max(r, 1e-9));
            tp.n[1] = float(-dy / std::max(r, 1e-9));
            tp.n[2] = float(-dz / std::max(r, 1e-9));
            early_.push_back(tp);
          }
        }
      }
    // The reverberant field reaches a directional microphone weaker than an
    // omni: energy a^2 + (1 - a)^2 / 3.
    micDiffuse_ = float(std::sqrt(kMicPattern * kMicPattern + (1 - kMicPattern) * (1 - kMicPattern) / 3));
    const double on = kMicPattern + (1 - kMicPattern) * std::cos(kMicAngle);  // the stage's centre, about
    micGain_ = float(far /
                     std::sqrt(on * on + 16 * M_PI / absorption * far * far * micDiffuse_ * micDiffuse_));
    directShare_ = on * on / (on * on + 16 * M_PI / absorption * far * far * micDiffuse_ * micDiffuse_);
    if (spec.wetRatio > 0 && std::abs(spec.wetRatio - 1) > 1e-6) {
      // (the direct paths as they were, the reflections and the reverberation x sqrt(wetRatio): the owner heard the
      // power kept as "still it is not wet, just less loud")
      const double d = directShare_, a = 1.0, b = std::sqrt(spec.wetRatio);
      for (Tap& tp : early_) tp.gain *= float(tp.u == 0 && tp.w == 0 && tp.z == 0 ? a : b);
      wetGain_ = float(b);
      directShare_ = d * a * a;
    }
  }
}

bool Room::ambienceArray(int count, double near, double far, bool say) {
  const int ns = int(x_.size());
  if (count <= 0 || spec_.volume <= 0 || ambMics_) return false;
  const double margin = 0.5, cx = wid_ / 2, cy = ys_;
  auto inside = [&](double x, double y) { return x > margin && x < wid_ - margin && y > margin && y < len_m_ - margin; };
  // (the farthest any angle reaches within the walls: the room must hold the near distance somewhere)
  if (!inside(cx, cy + far) || !inside(cx + near, cy) || !inside(cx - near, cy)) return false;
  const double golden = M_PI * (3 - std::sqrt(5.0)), mz = std::min(2.5, hei_ - 0.5);
  const double sz = std::min(1.2, hei_ / 2);
  auto refl = [&](double k) { return std::sqrt(1 - std::min(0.95, k * alpha_)); };
  const double bSide = refl(0.4), bEnd = refl(0.8), bCeil = refl(0.8), bFloor = refl(2.5);
  auto image = [](int u, double c, double d) { return u % 2 == 0 ? u * d + c : (u + 1) * d - c; };
  struct Mic { double x, y, wl, wr; };
  std::vector<Mic> mics;
  double nearest = 1e9, farthest = 0;
  for (int i = 0; i < count; ++i) {
    // (the distance: van der Corput in base 2 over near .. far; the angle: the golden angle's)
    double vdc = 0, f = 0.5;
    for (int b = i + 1; b; b >>= 1, f *= 0.5) vdc += (b & 1) * f;
    double d = near + (far - near) * vdc;
    const double a0 = std::fmod(i * golden, 2 * M_PI);
    double mx = 0, my = 0;
    bool placed = false;
    for (; !placed && d >= near * 0.5; d *= 0.97)  // (a small room: in, a little at a time)
      for (int step = 0; step <= 180 && !placed; ++step)
        for (int sgn : {1, -1}) {
          const double a = a0 + sgn * step * M_PI / 180;
          // (angle 0: straight into the hall, away from the stage's wall; positive: towards the right)
          const double x = cx + d * std::sin(a), y = cy + d * std::cos(a);
          if (inside(x, y)) { mx = x; my = y; placed = true; break; }
        }
    if (!placed) continue;
    const double r = std::hypot(mx - cx, my - cy), lat = std::clamp((mx - cx) / far, -1.0, 1.0);
    nearest = std::min(nearest, r);
    farthest = std::max(farthest, r);
    mics.push_back({mx, my, 0.5 * (1 - lat), 0.5 * (1 + lat)});
  }
  if (mics.empty()) return false;
  double sl = 0, sr = 0;
  for (const Mic& m : mics) { sl += m.wl; sr += m.wr; }
  // (a channel the mics' weighted mean: their direct sounds add up in step in the deep bass,
  // which so stays at one mic's level; higher up they arrive apart and add as power, quieter)
  const double nl = 1 / std::max(sl, 1e-9), nr = 1 / std::max(sr, 1e-9);
  // (the array mixed in under the main pair: PJ_ROOM_AMB_DB on all of it, -10; PJ_ROOM_AMB_EARLY_DB
  // more on its direct sound and reflections alone)
  // (in the symphony hall -5: the owner's ear on a concerto, 2026-11-25, more of the room)
  const double level = fastPow(10.0, knob("PJ_ROOM_AMB_DB", std::strcmp(spec_.name, "concert") == 0 ? -5.0 : -10.0) / 20);
  const double early = level * fastPow(10.0, knob("PJ_ROOM_AMB_EARLY_DB", 0.0) / 20);
  amb_.clear();
  ambFrom_.assign(ns + 1, 0);
  for (int s = 0; s < ns; ++s) {
    ambFrom_[s] = int(amb_.size());
    const double sx = std::clamp(wid_ / 2 + x_[s], 0.3, wid_ - 0.3), sy = yb_;
    for (const Mic& m : mics)
      for (int u = -1; u <= 1; ++u)
        for (int w = -1; w <= 1; ++w)
          for (int z = -1; z <= 1; ++z) {
            if (std::abs(u) + std::abs(w) + std::abs(z) > 1) continue;  // (the direct sound and the six walls once)
            const double dx = image(u, sx, wid_) - m.x, dy = image(w, sy, len_m_) - m.y, dz = image(z, sz, hei_) - mz;
            const double r = std::sqrt(dx * dx + dy * dy + dz * dz);
            const int dl = std::max(0, int(std::lround(r / kC * fs_)) - lead_);
            if (dl >= kRing - kBlock) continue;
            double g = (u ? bSide : 1) * (w ? bEnd : 1) * (z < 0 ? bFloor : z > 0 ? bCeil : 1) / std::max(r, 0.5);
            g *= early;
            amb_.push_back({s, dl, float(g * m.wl * nl), float(g * m.wr * nr)});
          }
  }
  ambFrom_[ns] = int(amb_.size());
  // The reverberant field: each mic its own random tap; a channel's is their weighted sum, as
  // long as one tap (an omni's level); left and right as alike as the weights make them.
  Rng seed(nl_ == kLines ? streamSeed(Stream::kRoomDenseAmb) : 777);  // (kept: src/rng.h)
  auto gauss = [&]() {
    double t = 0;
    for (int j = 0; j < 4; ++j) t += 0.5 * seed.sym();  // (each in -0.5 .. 0.5)
    return t;
  };
  double L[kLines] = {}, R[kLines] = {};
  for (const Mic& m : mics) {
    double row[kLines] = {}, nn = 0;
    for (int k = 0; k < nl_; ++k) { row[k] = gauss(); nn += row[k] * row[k]; }
    for (int k = 0; k < nl_; ++k) {
      L[k] += m.wl * row[k] / std::sqrt(nn);
      R[k] += m.wr * row[k] / std::sqrt(nn);
    }
  }
  double ll = 0, rr = 0, lr = 0;
  for (int k = 0; k < nl_; ++k) { ll += L[k] * L[k]; rr += R[k] * R[k]; lr += L[k] * R[k]; }
  for (int k = 0; k < nl_; ++k) {
    ambDir_[k] = float(level * L[k] / std::sqrt(ll));
    ambDir_[kLines + k] = float(level * R[k] / std::sqrt(rr));
  }
  ambMics_ = int(mics.size());
  // (the kit that stands further back, RoomSpec::back: the array adds to its loudness by its
  // reverberant field, as much as the main pair's, level^2 (1 - directShare) / micDiffuse^2; taken
  // off again)
  if (spec_.ambience)
    micGain_ /= float(std::sqrt(1 + level * level * (1 - directShare_) / (micDiffuse_ * micDiffuse_)));
  if (say) std::fprintf(stderr, "  room mics: %d mono omnis %.1f .. %.1f m from the stage, %.1f .. %.1f m across; their reverb's left-right correlation %.2f\n",
               ambMics_, nearest, farthest,
               std::min_element(mics.begin(), mics.end(), [](const Mic& a, const Mic& b) { return a.x < b.x; })->x - cx,
               std::max_element(mics.begin(), mics.end(), [](const Mic& a, const Mic& b) { return a.x < b.x; })->x - cx,
               lr / std::sqrt(ll * rr));
  return true;
}

void Room::setAxes(int s, const float* axes, int parts, const float* beam) {
  const int ns = int(x_.size());
  if (hasDip_.empty()) {
    hasDip_.assign(ns, 0);
    beamOrd_.assign(size_t(2) * ns, 0.0f);
    beamMove_.assign(ns, 0);
    beamAxis_.assign(size_t(3) * ns, -1e30f);
    dring_.assign(size_t(kDirParts) * ns * kSpan, 0.0f);
    // (their own random directions into the network, apart from the sources' own; the first three of each source
    // drawn as before, in the order before: [3 * source + k], the second order's after all of them, the beams' last)
    Rng seed(streamSeed(Stream::kRoomScatter));
    inDirDip_.assign(size_t(kDirParts) * ns * kLines, 0.0f);
    for (int q = 0; q < kDirParts * ns; ++q) {
      const int r = q < 3 * ns   ? kDirParts * (q / 3) + q % 3
                    : q < 8 * ns ? kDirParts * ((q - 3 * ns) / 5) + 3 + (q - 3 * ns) % 5
                                 : kDirParts * ((q - 8 * ns) / 2) + 8 + (q - 8 * ns) % 2;
      double nn = 0;
      for (int k = 0; k < nl_; ++k) {
        double t = 0;
        for (int j = 0; j < 4; ++j) t += 0.5 * seed.sym();  // (each in -0.5 .. 0.5)
        inDirDip_[r * kLines + k] = float(t);
        nn += t * t;
      }
      for (int k = 0; k < nl_; ++k) inDirDip_[r * kLines + k] = float(inDirDip_[r * kLines + k] / std::sqrt(nn));
    }
  }
  hasDip_[s] = char(parts >= kDirParts && beam ? kDirParts : parts >= 8 ? 8 : 3);
  for (Tap& tp : early_)
    if (tp.src == s) {
      float u[3];
      for (int k = 0; k < 3; ++k) {
        u[k] = axes[3 * k] * tp.n[0] + axes[3 * k + 1] * tp.n[1] + axes[3 * k + 2] * tp.n[2];
        tp.dg[k] = tp.gain * u[k];
      }
      if (hasDip_[s] >= 8) {
        float q[5];
        lobes2(u, q);
        for (int k = 0; k < 5; ++k) tp.dg[3 + k] = tp.gain * q[k];
      }
    }
  if (hasDip_[s] == kDirParts) {
    beamOrd_[size_t(2 * s)] = beam[0];
    beamOrd_[size_t(2 * s + 1)] = beam[1];
    beamGains(s, beam + 2);
    for (Tap& tp : early_)
      if (tp.src == s) tp.dgFrom[0] = tp.dg[8], tp.dgFrom[1] = tp.dg[9];
  }
}

void Room::beamGains(int s, const float* axis) {
  // (the orders are whole (the top's beam's 2 and 6): x^n by squaring, not pow's thirty cycles a tap;
  // the sqrt goes with the order, not the tap)
  // (its paths lie one after another in early_ (tapFrom_, as block() reads them); before the first
  // block has laid them out, all of early_ is searched for them as before)
  double sb[2], sn[2];
  bool whole[2];
  for (int b = 0; b < 2; ++b) {
    const double n = beamOrd_[size_t(2 * s + b)];
    sb[b] = std::sqrt(2 * n + 1);
    sn[b] = n;
    whole[b] = n == std::floor(n) && n >= 0 && n < 64;
  }
  auto ipow = [](double x, long n) {
    double r = 1;
    while (n > 0) {
      if (n & 1) r *= x;
      x *= x;
      n >>= 1;
    }
    return r;
  };
  if (!tapFrom_.empty() && int(tapFrom_.size()) == int(x_.size()) + 1) {
    for (int k = tapFrom_[s]; k < tapFrom_[s + 1]; ++k) {
      Tap& tp = early_[size_t(k)];
      const double c = std::clamp(double(axis[0] * tp.n[0] + axis[1] * tp.n[1] + axis[2] * tp.n[2]), -1.0, 1.0);
      const double h = 0.5 * (1 + c);
      for (int b = 0; b < 2; ++b) {
        const double p = whole[b] ? ipow(h, long(sn[b])) : std::pow(h, sn[b]);
        tp.dg[8 + b] = float(tp.gain * sb[b] * p);
      }
    }
    return;
  }
  for (Tap& tp : early_)
    if (tp.src == s) {
      const double c = std::clamp(double(axis[0] * tp.n[0] + axis[1] * tp.n[1] + axis[2] * tp.n[2]), -1.0, 1.0);
      const double h = 0.5 * (1 + c);
      for (int b = 0; b < 2; ++b) {
        const double p = whole[b] ? ipow(h, long(sn[b])) : std::pow(h, sn[b]);
        tp.dg[8 + b] = float(tp.gain * sb[b] * p);
      }
    }
}

void Room::setBeamAxis(int s, const float* axis) {
  if (hasDip_.empty() || hasDip_[s] != kDirParts) return;
  // (the beam where it was already: the gains are the same, and beamGains' two pow's per tap over every
  // block of a held bow cost more than the block itself)
  if (axis[0] == beamAxis_[size_t(3) * s] && axis[1] == beamAxis_[size_t(3) * s + 1] &&
      axis[2] == beamAxis_[size_t(3) * s + 2])
    return;
  beamAxis_[size_t(3) * s] = axis[0];
  beamAxis_[size_t(3) * s + 1] = axis[1];
  beamAxis_[size_t(3) * s + 2] = axis[2];
  if (beamMove_[s] == 0) {  // (from where the beam was at the end of the last call)
    if (!tapFrom_.empty() && int(tapFrom_.size()) == int(x_.size()) + 1)
      for (int k = tapFrom_[s]; k < tapFrom_[s + 1]; ++k)
        early_[size_t(k)].dgFrom[0] = early_[size_t(k)].dg[8], early_[size_t(k)].dgFrom[1] = early_[size_t(k)].dg[9];
    else
      for (Tap& tp : early_)
        if (tp.src == s) tp.dgFrom[0] = tp.dg[8], tp.dgFrom[1] = tp.dg[9];
  }
  beamGains(s, axis);
  beamMove_[s] = 1;
}

void Room::setSway(int s, const float* w, int np) {
  const int ns = int(x_.size());
  np = std::min({np, kSway, nl_});
  if (swN_.empty()) {
    swN_.assign(ns, 0);
    swE_.assign(size_t(ns) * kSway * kLines, 0.0f);
    swDir_.assign(size_t(ns) * kLines, 0.0f);
    swLp_.assign(size_t(ns), 0.0f);
    swA_ = float(1 - std::exp(-2 * M_PI * 1000 / fs_));
  }
  if (swN_[s] != np) {  // (its parts' directions: random, at right angles to each other; their shares of the field)
    swN_[s] = np;
    Rng seed(streamSeed(Stream::kRoomSway, uint64_t(s)));
    double sum = 0;
    for (int j = 0; j < np; ++j) {
      double v[kLines] = {}, nn;
      for (int k = 0; k < nl_; ++k) { v[k] = 0; for (int q = 0; q < 4; ++q) v[k] += 0.5 * seed.sym(); }
      for (int i = 0; i < j; ++i) {
        const float* e = &swE_[(size_t(s) * kSway + i) * kLines];
        double d = 0, ee = 0;
        for (int k = 0; k < nl_; ++k) { d += v[k] * e[k]; ee += double(e[k]) * e[k]; }
        for (int k = 0; k < nl_; ++k) v[k] -= d / ee * e[k];
      }
      nn = 0;
      for (int k = 0; k < nl_; ++k) nn += v[k] * v[k];
      const double out = std::max(0.0, std::sin(2 * M_PI * j / np));  // (towards the audience)
      const double share = 1 - 0.5 * out;
      sum += share;
      for (int k = 0; k < nl_; ++k) swE_[(size_t(s) * kSway + j) * kLines + k] = float(std::sqrt(share / nn) * v[k]);
    }
    for (int j = 0; j < np; ++j)
      for (int k = 0; k < nl_; ++k) swE_[(size_t(s) * kSway + j) * kLines + k] /= float(std::sqrt(sum));
  }
  float* dir = &swDir_[size_t(s) * kLines];
  for (int k = 0; k < nl_; ++k) dir[k] = 0;
  for (int j = 0; j < np; ++j) {
    const float* e = &swE_[(size_t(s) * kSway + j) * kLines];
    for (int k = 0; k < nl_; ++k) dir[k] += w[j] * e[k];
  }
}

void Room::setUpDown(int s, const float* axis, double floor, double fc) {
  const size_t ns = x_.size();
  if (upA_.empty()) {
    upA_.assign(ns, 0.0f);
    upLp_.assign(ns, 0.0f);
    upRing_.assign(ns * kSpan, 0.0f);
  }
  upA_[s] = float(1 - std::exp(-2 * M_PI * fc / fs_));
  for (Tap& tp : early_)
    if (tp.src == s && !tp.scattered) tp.up = float(upDown(double(axis[0] * tp.n[0] + axis[1] * tp.n[1] + axis[2] * tp.n[2]), floor) - 1);
}

// Each of source s's np parts' delay and gain on each of its taps (part by part, in early_'s order).
void Room::partPaths(int s, int np, const float* places, const float* lobes, std::vector<int>& dl,
                     std::vector<float>& gn, std::vector<float>& exact) const {
  for (int j = 0; j < np; ++j) {
    const float* o = places + 3 * j;
    for (const Tap& tp : early_) {
      if (tp.src != s) continue;
      const double r = tp.delay * kC / fs_;  // (the path's length)
      const double along = tp.n[0] * o[0] + tp.n[1] * o[1] + tp.n[2] * o[2];  // (shorter by this)
      double rp = std::max(0.3, r - along);
      if (size_t(s) < far_.size() && far_[size_t(s)]) rp = std::max(0.3, std::sqrt(std::max(0.0, r * r - 2 * r * along + o[0] * o[0] + o[1] * o[1] + o[2] * o[2])));
      dl.push_back(std::clamp(int(std::lround(rp / kC * fs_)), 1, kRing - kBlock - 1));
      exact.push_back(float(std::clamp(rp / kC * fs_, 3.0, double(kRing - 2 * kBlock))));
      double lobe = 1;
      if (lobes) {
        const float* L = lobes + 4 * j;
        const double c = double(tp.n[0] * L[0] + tp.n[1] * L[1] + tp.n[2] * L[2]);
        lobe = L[3] >= 10 ? upDown(c, L[3] - 10.0) : L[3] >= 0 ? std::max(0.0, 1.0 + L[3] * c) : std::pow(std::max(0.0, 0.5 * (1 + c)), double(-L[3]));
      }
      if (size_t(s) < far_.size() && far_[size_t(s)] == 2) {
        // (the image from the microphone, over the floor: as the path leaves the source, mirrored back; the part's offset mirrored alike)
        const double mu = tp.u & 1 ? -1 : 1, mw = tp.w & 1 ? -1 : 1, ax = std::sin(kMicAngle) * (tp.mic ? 1 : -1), ay = -std::cos(kMicAngle);
        const double x0 = -tp.n[0] * mu * r, y0 = -tp.n[1] * mw * r, x1 = x0 + mu * o[0], y1 = y0 + mw * o[1];
        auto pattern = [&](double x, double y, double l) { return kMicPattern + (1 - kMicPattern) * (x * ax + y * ay) / std::max(l, 1e-9); };
        lobe *= pattern(x1, y1, rp) / pattern(x0, y0, r);  // (never 0: the pattern is 0.2 or more)
      }
      gn.push_back(float(lobe * tp.gain * std::max(r, 0.5) / std::max(rp, 0.5)));
    }
  }
}

// A beamed part's share in the reverberant field (a lobe below 0: Tube::beamOn): what its beam
// throws into the hall ahead is taken by the audience (0.8 of it), what goes into the stage's
// floor, its ceiling and its walls stays in the room; as at its first pose, 1. Others: 1.
void Room::partRev(int s, const float* lobes, bool first) {
  const int j0 = partFrom_[s], np = partFrom_[s + 1] - j0;
  if (int(pRev_.size()) < partFrom_.back()) {
    pRev_.resize(size_t(partFrom_.back()), 1.0f);
    pRevRef_.resize(pRev_.size(), 0.0f);
    pRevG_.resize(pRev_.size(), 1.0f);
  }
  for (int j = 0; j < np; ++j) {
    float& w = pRev_[size_t(j0 + j)];
    if (!lobes || lobes[4 * j + 3] >= 0) { w = 1; continue; }
    const double ahead = std::max(0.0f, lobes[4 * j + 1]), f = 0.8 * ahead * ahead;
    // (its first pose: the reference, heard straight ahead as the instrument's sound itself
    // (beamOn's gain undone here: x its lobe straight ahead then, ((1 + y) / 2)^n))
    if (first) {
      pRevRef_[size_t(j0 + j)] = float(f);
      pRevG_[size_t(j0 + j)] = float(std::pow(0.5 * (1 + double(lobes[4 * j + 1])), double(-lobes[4 * j + 3])));
    }
    w = float((1 - f) / std::max(0.05, 1 - double(pRevRef_[size_t(j0 + j)])));
  }
}

// Where source s's parts' paths start in pDelay_ / pGain_.
size_t Room::partTapAt(int s) const {
  size_t tapAt = 0;
  for (int q = 0; q < s; ++q) {
    int nt = 0;
    for (const Tap& tp : early_) nt += tp.src == q;
    tapAt += size_t(partFrom_[q + 1] - partFrom_[q]) * nt;
  }
  return tapAt;
}

void Room::setParts(int s, int np, const float* places, const float* lobes) {
  const int ns = int(x_.size());
  if (partFrom_.empty()) partFrom_.assign(ns + 1, 0);
  // (parts are added source by source in order: those of later sources move up)
  const int old = partFrom_[s + 1] - partFrom_[s];
  if (old != 0 || np <= 0) return;
  std::vector<int> dl;
  std::vector<float> gn, exact;
  partPaths(s, np, places, lobes, dl, gn, exact);
  // (a beamed part, as first posed: its early sound's energy at the microphones as the same sound
  // sent all round would give, pRevG_'s reference; kept as it turns)
  std::vector<float> norm(size_t(np), 1.0f);
  if (lobes) {
    std::vector<double> omni;
    for (const Tap& tp : early_)
      if (tp.src == s) omni.push_back(tp.gain);
    const size_t nt = omni.size();
    for (int j = 0; j < np; ++j) {
      if (lobes[4 * j + 3] >= 0 || nt == 0) continue;
      const double g0 = std::pow(0.5 * (1 + double(lobes[4 * j + 1])), double(-lobes[4 * j + 3]));
      double eo = 0, eb = 0;
      for (size_t t = 0; t < nt; ++t) {
        eo += g0 * g0 * omni[t] * omni[t];
        eb += double(gn[size_t(j) * nt + t]) * gn[size_t(j) * nt + t];
      }
      if (eb > 0) norm[size_t(j)] = float(std::sqrt(eo / eb));
      for (size_t t = 0; t < nt; ++t) gn[size_t(j) * nt + t] *= norm[size_t(j)];
    }
  }
  // Insert after the parts of the sources before s.
  const int at = partFrom_[s];
  const size_t tapAt = partTapAt(s);
  pDelay_.insert(pDelay_.begin() + long(tapAt), dl.begin(), dl.end());
  pGain_.insert(pGain_.begin() + long(tapAt), gn.begin(), gn.end());
  pExact_.insert(pExact_.begin() + long(tapAt), exact.begin(), exact.end());
  if (!pDelayFrom_.empty()) {  // (a source already moving: its ramps move up with the rest)
    pDelayFrom_.insert(pDelayFrom_.begin() + long(tapAt), dl.begin(), dl.end());
    pGainFrom_.insert(pGainFrom_.begin() + long(tapAt), gn.begin(), gn.end());
    pDelayNext_.insert(pDelayNext_.begin() + long(tapAt), dl.begin(), dl.end());
    pGainNext_.insert(pGainNext_.begin() + long(tapAt), gn.begin(), gn.end());
    pExactFrom_.insert(pExactFrom_.begin() + long(tapAt), exact.begin(), exact.end());
    pExactNext_.insert(pExactNext_.begin() + long(tapAt), exact.begin(), exact.end());
  }
  pring_.insert(pring_.begin() + long(size_t(at) * kSpan), size_t(np) * kSpan, 0.0f);
  pquiet_.insert(pquiet_.begin() + at, np, 1 << 30);
  if (pNorm_.size() < size_t(partFrom_.back())) pNorm_.resize(size_t(partFrom_.back()), 1.0f);
  pNorm_.insert(pNorm_.begin() + at, norm.begin(), norm.end());
  if (!pRev_.empty()) {
    pRev_.insert(pRev_.begin() + at, np, 1.0f);
    pRevRef_.insert(pRevRef_.begin() + at, np, 0.0f);
    pRevG_.insert(pRevG_.begin() + at, np, 1.0f);
  }
  for (int q = s + 1; q <= ns; ++q) partFrom_[q] += np;
  partRev(s, lobes, true);
}

void Room::moveParts(int s, const float* places, const float* lobes) {
  if (partFrom_.empty()) return;
  const int np = partFrom_[s + 1] - partFrom_[s];
  if (np <= 0) return;
  if (pDelayFrom_.empty()) {
    pDelayFrom_ = pDelayNext_ = pDelay_;
    pGainFrom_ = pGainNext_ = pGain_;
    pExactFrom_ = pExactNext_ = pExact_;
    pMove_.assign(x_.size(), 0);
  }
  std::vector<int> dl;
  std::vector<float> gn, exact;
  partPaths(s, np, places, lobes, dl, gn, exact);
  if (!gn.empty() && !pNorm_.empty()) {
    const size_t nt = gn.size() / size_t(np);
    for (int j = 0; j < np; ++j)
      for (size_t t = 0; t < nt; ++t) gn[size_t(j) * nt + t] *= pNorm_[size_t(partFrom_[s] + j)];
  }
  const size_t tapAt = partTapAt(s);
  std::copy(dl.begin(), dl.end(), pDelayNext_.begin() + long(tapAt));
  std::copy(gn.begin(), gn.end(), pGainNext_.begin() + long(tapAt));
  std::copy(exact.begin(), exact.end(), pExactNext_.begin() + long(tapAt));
  pMove_[s] = 1;
  partRev(s, lobes, false);
}

void Room::setFar(int s, bool heard) {
  far_.resize(x_.size(), 0);
  far_[size_t(s)] = heard ? 2 : 1;
}

bool Room::moveSource(int s, const float* at) {
  if (tapFrom_.empty() || int(tapFrom_.size()) != int(x_.size()) + 1) return false;
  if (went_.empty()) {
    went_.assign(x_.size(), 0);
    wGain_.assign(early_.size(), 1.0f);
    for (const Tap& tp : early_) wDelay_.push_back(tp.delay);
    wDelayFrom_ = wDelay_, wGainFrom_ = wGain_;
  }
  for (int k = tapFrom_[s]; k < tapFrom_[s + 1]; ++k) {
    const Tap& tp = early_[size_t(k)];
    if (went_[s] != 2) wDelayFrom_[size_t(k)] = wDelay_[size_t(k)], wGainFrom_[size_t(k)] = wGain_[size_t(k)];
    const double r = (tp.delay + lead_) * kC / fs_, along = double(tp.n[0]) * at[0] + double(tp.n[1]) * at[1] + double(tp.n[2]) * at[2];
    const double off2 = double(at[0]) * at[0] + double(at[1]) * at[1] + double(at[2]) * at[2];
    const double rp = std::max(0.3, std::sqrt(std::max(0.0, r * r - 2 * r * along + off2)));
    wDelay_[size_t(k)] = std::clamp(tp.delay + int(std::lround((rp - r) / kC * fs_)), 0, kRing - kBlock - 1);
    wGain_[size_t(k)] = float(std::max(r, 0.5) / std::max(rp, 0.5));
  }
  went_[s] = 2;
  return true;
}

std::string Room::lateral(int s) const {
  std::string out;
  for (int u : {-1, 1}) {
    double t = 0, g[2] = {0, 0};
    for (const Tap& tp : early_)
      if (tp.src == s && !tp.scattered && tp.u == u && tp.w == 0 && tp.z == 0) {
        g[tp.mic] = tp.gain;
        if (tp.mic == (u > 0)) t = tp.delay * 1000.0 / fs_;  // at the microphone on its side
      }
    char b[128];
    std::snprintf(b, sizeof b, "%s%s wall %.0f ms, right - left %+.1f dB", out.empty() ? "" : "; ",
                  u < 0 ? "left" : "right", t, 20 * std::log10(g[1] / g[0]));
    out += b;
  }
  return out;
}

// A block at a time (kBlock samples or the shortest diffuser, whichever is less: within one, no
// delay reads what the block itself writes), each part a plain loop over the block's samples:
// the players' rings, the diffusers, the delay network, then every path (player to player, the
// images to the microphones) a run of consecutive samples out of a ring. A player silent for
// longer than its rings and diffusers remember costs nothing but its own ear.
void Room::process(const float* const* src, int n, float* const* atSource, float* left, float* right,
                   const float* listenGain) {
  if (gate_.on && gateBuf_.size() < size_t(n)) gateBuf_.resize(size_t(n), 1.0f);
  const int step = std::min(kBlock, std::min(diffLen_[0], std::min(diffLen_[1], diffLen_[2])));
  // (a source's paths lie one after another in early_ once block() has made tapFrom_)
  const bool byFrom = !tapFrom_.empty() && int(tapFrom_.size()) == int(x_.size()) + 1;
  // (parts moved since the last call: from where they were to where they are now, across this one)
  for (size_t s = 0; s < pMove_.size(); ++s) {
    if (pMove_[s] == 1) {
      const int nt = byFrom ? tapFrom_[s + 1] - tapFrom_[s]
                            : int(std::count_if(early_.begin(), early_.end(), [&](const Tap& tp) { return tp.src == int(s); }));
      const size_t a = partTapAt(int(s)), b = a + size_t(partFrom_[s + 1] - partFrom_[s]) * nt;
      std::copy(pDelay_.begin() + long(a), pDelay_.begin() + long(b), pDelayFrom_.begin() + long(a));
      std::copy(pGain_.begin() + long(a), pGain_.begin() + long(b), pGainFrom_.begin() + long(a));
      std::copy(pDelayNext_.begin() + long(a), pDelayNext_.begin() + long(b), pDelay_.begin() + long(a));
      std::copy(pGainNext_.begin() + long(a), pGainNext_.begin() + long(b), pGain_.begin() + long(a));
      std::copy(pExact_.begin() + long(a), pExact_.begin() + long(b), pExactFrom_.begin() + long(a));
      std::copy(pExactNext_.begin() + long(a), pExactNext_.begin() + long(b), pExact_.begin() + long(a));
      pMove_[s] = 2;
    }
  }
  for (char& m : beamMove_) if (m == 1) m = 2;
  for (char& m : went_) if (m == 2) m = 3;
  rampN_ = n;
  for (int o = 0; o < n; o += step)
    if (nl_ == kLines) block<kLines>(src, o, std::min(step, n - o), atSource, left, right, listenGain);
    else block<kLines / 2>(src, o, std::min(step, n - o), atSource, left, right, listenGain);
  for (char& m : pMove_) if (m == 2) m = 0;
  for (char& m : went_) if (m == 3) m = 1;
  for (size_t s = 0; s < beamMove_.size(); ++s)
    if (beamMove_[s] == 2) {
      beamMove_[s] = 0;
      // (its own paths by tapFrom_: a scan of every source's paths for each turning source, each call, was 5 % of
      // a twenty-seat string section's render)
      if (byFrom) {
        for (int k = tapFrom_[s]; k < tapFrom_[s + 1]; ++k) early_[size_t(k)].dgFrom[0] = early_[size_t(k)].dg[8], early_[size_t(k)].dgFrom[1] = early_[size_t(k)].dg[9];
      } else {
        for (Tap& tp : early_)
          if (tp.src == int(s)) tp.dgFrom[0] = tp.dg[8], tp.dgFrom[1] = tp.dg[9];
      }
    }
}

namespace {
// out[i] += g * ring[at + i], i < n (the ring's first block stands again past its end: no wrap).
// A whole block is two vectors' work.
inline void addRun(float* __restrict out, const float* __restrict ring, int at, int n, float g) {
  const float* __restrict r = ring + at;
  if (n == Room::kBlock) {
    for (int i = 0; i < Room::kBlock; ++i) out[i] += g * r[i];
  } else {
#ifdef __AVX512F__
    if (n > 0) {
      const __mmask16 m0 = n >= 16 ? 0xffff : __mmask16((1U << n) - 1);
      const __m512 gv = _mm512_set1_ps(g);
      __m512 o0 = _mm512_maskz_loadu_ps(m0, out);
      o0 = _mm512_fmadd_ps(gv, _mm512_maskz_loadu_ps(m0, r), o0);
      _mm512_mask_storeu_ps(out, m0, o0);
      if (n > 16) {
        const __mmask16 m1 = __mmask16((1U << (n - 16)) - 1);
        __m512 o1 = _mm512_maskz_loadu_ps(m1, out + 16);
        o1 = _mm512_fmadd_ps(gv, _mm512_maskz_loadu_ps(m1, r + 16), o1);
        _mm512_mask_storeu_ps(out + 16, m1, o1);
      }
    }
#else
    for (int i = 0; i < n; ++i) out[i] += g * r[i];
#endif
  }
}
#ifdef __AVX512F__
// A microphone's block of early sound in registers: four chains of two vectors each (EXP12, EXP20: one
// accumulator a microphone made every path's and every directional part's multiply-add wait for the one
// before it, 4 cycles each where two a cycle can start; four chains let the taps overlap). Summed into the
// block once, after all the sources.
struct MicAcc {
  __m512 c[4][2];
};
template <int J>
[[gnu::always_inline]] inline void accAdd(MicAcc& A, __m512 g0, __m512 g1, const float* p) {
  A.c[J][0] = _mm512_fmadd_ps(g0, _mm512_loadu_ps(p), A.c[J][0]);
  A.c[J][1] = _mm512_fmadd_ps(g1, _mm512_loadu_ps(p + 16), A.c[J][1]);
}
// (the chain by the tap's number: a source of plain paths spreads them over the four)
[[gnu::always_inline]] inline void accAddRot(MicAcc& A, int k, __m512 g0, __m512 g1, const float* p) {
  switch (k & 3) {
    case 0: accAdd<0>(A, g0, g1, p); break;
    case 1: accAdd<1>(A, g0, g1, p); break;
    case 2: accAdd<2>(A, g0, g1, p); break;
    default: accAdd<3>(A, g0, g1, p); break;
  }
}
// The fast Hadamard transform of sixteen values in a register: each stage's pairs h apart, the lower of a pair
// their sum, the upper the lower less the upper, as the loop's butterflies.
[[gnu::always_inline]] inline __m512 hadamard16(__m512 v) {
  __m512 s = _mm512_permute_ps(v, _MM_SHUFFLE(2, 3, 0, 1));
  v = _mm512_mask_sub_ps(_mm512_add_ps(v, s), 0xAAAA, s, v);
  s = _mm512_permute_ps(v, _MM_SHUFFLE(1, 0, 3, 2));
  v = _mm512_mask_sub_ps(_mm512_add_ps(v, s), 0xCCCC, s, v);
  s = _mm512_shuffle_f32x4(v, v, _MM_SHUFFLE(2, 3, 0, 1));
  v = _mm512_mask_sub_ps(_mm512_add_ps(v, s), 0xF0F0, s, v);
  s = _mm512_shuffle_f32x4(v, v, _MM_SHUFFLE(1, 0, 3, 2));
  return _mm512_mask_sub_ps(_mm512_add_ps(v, s), 0xFF00, s, v);
}
[[gnu::always_inline]] inline void accZero(MicAcc& A) {
  for (int j = 0; j < 4; ++j) A.c[j][0] = A.c[j][1] = _mm512_setzero_ps();
}
[[gnu::always_inline]] inline void accFlush(const MicAcc& A, float* e) {
  for (int h = 0; h < 2; ++h)
    _mm512_store_ps(e + 16 * h, _mm512_add_ps(_mm512_load_ps(e + 16 * h),
                                              _mm512_add_ps(_mm512_add_ps(A.c[0][h], A.c[1][h]), _mm512_add_ps(A.c[2][h], A.c[3][h]))));
}
#endif
// out[i] += g(i) * ring[at + i], the gain going from g0 towards g1 (reached one sample past the run).
struct RampTable {
  alignas(64) float t[Room::kBlock]{};
  constexpr RampTable() { for (int i = 0; i < Room::kBlock; ++i) t[i] = float(i) / Room::kBlock; }
};
constexpr RampTable kRamp;
inline void addRamp(float* __restrict out, const float* __restrict ring, int at, int n, float g0, float g1) {
  const float* __restrict r = ring + at;
  if (n == Room::kBlock) {
    const float d = g1 - g0;
    for (int i = 0; i < Room::kBlock; ++i) out[i] += (g0 + d * kRamp.t[i]) * r[i];
  } else {
#ifdef __AVX512F__
    if (n > 0) {
      const float d = (g1 - g0) / float(n);
      const __m512 idx = _mm512_set_ps(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0);
      const __m512 g0v = _mm512_set1_ps(g0), dv = _mm512_set1_ps(d);
      const __mmask16 m0 = n >= 16 ? 0xffff : __mmask16((1U << n) - 1);
      const __m512 gv0 = _mm512_fmadd_ps(dv, idx, g0v);
      __m512 o0 = _mm512_maskz_loadu_ps(m0, out);
      o0 = _mm512_fmadd_ps(gv0, _mm512_maskz_loadu_ps(m0, r), o0);
      _mm512_mask_storeu_ps(out, m0, o0);
      if (n > 16) {
        const __mmask16 m1 = __mmask16((1U << (n - 16)) - 1);
        const __m512 gv1 = _mm512_fmadd_ps(dv, _mm512_add_ps(idx, _mm512_set1_ps(16)), g0v);
        __m512 o1 = _mm512_maskz_loadu_ps(m1, out + 16);
        o1 = _mm512_fmadd_ps(gv1, _mm512_maskz_loadu_ps(m1, r + 16), o1);
        _mm512_mask_storeu_ps(out + 16, m1, o1);
      }
    }
#else
    const float d = (g1 - g0) / float(n);
    for (int i = 0; i < n; ++i) out[i] += (g0 + d * float(i)) * r[i];
#endif
  }
}
// x sent `d` samples ahead, d going from d0 to d1 across the block (not whole samples: a source moving metres a second is heard
// through a length that glides, by a six-point Lagrange; from whole delay to whole delay, crossfaded, a long bell's tone rasped,
// 50 dB down), its gain from g0 to g1. ring: a microphone's (kRing), its place now `at`.
inline void sendGlide(float* __restrict ring, int at, const float* __restrict x, int n, double d0, double d1, float g0, float g1) {
  const double lo = std::min(d0, d1), step = (d1 - d0) / n;
  const int D = int(std::floor(lo)) - 2, span = int(std::floor(std::max(d0, d1))) - int(std::floor(lo)) + 6;
  alignas(64) float out[2 * Room::kBlock + 16] = {};
  if (n + span > int(sizeof out / sizeof out[0])) return;  // (never: sendFar's limit)
  const float dg = (g1 - g0) / float(n);
  for (int i = 0; i < n;) {
    // (the samples whose delay has the same whole part)
    const int whole = int(std::floor(d0 + step * i));
    int e = i + 1;
    while (e < n && int(std::floor(d0 + step * e)) == whole) ++e;
    float* const o = out + (whole - 2 - D);
    const float f0 = float(d0 - whole), fs = float(step);
    alignas(64) float w[6][Room::kBlock];
    for (int k = i; k < e; ++k) {
      const float f = f0 + fs * float(k), v = x[k] * (g0 + dg * float(k));
      const float a = f + 2, b = f + 1, c = f - 1, d = f - 2, h = f - 3;
      w[0][k] = v * b * f * c * d * h * (-1.0f / 120);
      w[1][k] = v * a * f * c * d * h * (1.0f / 24);
      w[2][k] = v * a * b * c * d * h * (-1.0f / 12);
      w[3][k] = v * a * b * f * d * h * (1.0f / 12);
      w[4][k] = v * a * b * f * c * h * (-1.0f / 24);
      w[5][k] = v * a * b * f * c * d * (1.0f / 120);
    }
    for (int m = 0; m < 6; ++m)
      for (int k = i; k < e; ++k) o[m + k] += w[m][k];
    i = e;
  }
  for (int k = 0; k < n + span; ++k) ring[(at + D + k) & (Room::kRing - 1)] += out[k];
}
// ... faster than a tenth of sound's speed (a jump: another perch), it does not glide: the old place fades into the new.
inline void sendFar(float* ring, int at, const float* x, int n, float d0, float d1, float g0, float g1, float r0, float r1, int call) {
  if (std::fabs(d1 - d0) > 0.1f * float(call)) {
    sendGlide(ring, at, x, n, d0, d0, g0 * (1 - r0), g0 * (1 - r1));
    sendGlide(ring, at, x, n, d1, d1, g1 * r0, g1 * r1);
  } else {
    sendGlide(ring, at, x, n, d0 + (double(d1) - d0) * r0, d0 + (double(d1) - d0) * r1, g0 + (g1 - g0) * r0, g0 + (g1 - g0) * r1);
  }
}
// The same run into left and right at once (one read of the ring for both).
inline void addRun2(float* __restrict l, float* __restrict r, const float* __restrict ring, int at, int n, float gl, float gr) {
  const float* __restrict s = ring + at;
  if (n == Room::kBlock) {
    for (int i = 0; i < Room::kBlock; ++i) { l[i] += gl * s[i]; r[i] += gr * s[i]; }
  } else {
#ifdef __AVX512F__
    if (n > 0) {
      const __mmask16 m0 = n >= 16 ? 0xffff : __mmask16((1U << n) - 1);
      const __m512 glv = _mm512_set1_ps(gl), grv = _mm512_set1_ps(gr);
      const __m512 s0 = _mm512_maskz_loadu_ps(m0, s);
      _mm512_mask_storeu_ps(l, m0, _mm512_fmadd_ps(glv, s0, _mm512_maskz_loadu_ps(m0, l)));
      _mm512_mask_storeu_ps(r, m0, _mm512_fmadd_ps(grv, s0, _mm512_maskz_loadu_ps(m0, r)));
      if (n > 16) {
        const __mmask16 m1 = __mmask16((1U << (n - 16)) - 1);
        const __m512 s1 = _mm512_maskz_loadu_ps(m1, s + 16);
        _mm512_mask_storeu_ps(l + 16, m1, _mm512_fmadd_ps(glv, s1, _mm512_maskz_loadu_ps(m1, l + 16)));
        _mm512_mask_storeu_ps(r + 16, m1, _mm512_fmadd_ps(grv, s1, _mm512_maskz_loadu_ps(m1, r + 16)));
      }
    }
#else
    for (int i = 0; i < n; ++i) { l[i] += gl * s[i]; r[i] += gr * s[i]; }
#endif
  }
}
// (the sum of |x| over n floats, sixteen at a time: the quiet counters ask only whether it is zero,
//  and no order of adding non-negatives changes that)
#ifdef __AVX512F__
inline float fabsSum(const float* __restrict x, int n) {
  const __m512 sign = _mm512_castsi512_ps(_mm512_set1_epi32(0x7fffffff));
  __m512 a0 = _mm512_setzero_ps(), a1 = _mm512_setzero_ps();
  int i = 0;
  for (; i + 32 <= n; i += 32) {
    a0 = _mm512_add_ps(a0, _mm512_and_ps(_mm512_loadu_ps(x + i), sign));
    a1 = _mm512_add_ps(a1, _mm512_and_ps(_mm512_loadu_ps(x + i + 16), sign));
  }
  for (; i + 16 <= n; i += 16) a0 = _mm512_add_ps(a0, _mm512_and_ps(_mm512_loadu_ps(x + i), sign));
  float s = _mm512_reduce_add_ps(_mm512_add_ps(a0, a1));
  if (i < n) {
    const __mmask16 m = __mmask16((1U << (n - i)) - 1);
    s += _mm512_reduce_add_ps(_mm512_and_ps(_mm512_maskz_loadu_ps(m, x + i), sign));
  }
  return s;
}
#else
inline float fabsSum(const float* __restrict x, int n) {
  float s = 0;
  for (int i = 0; i < n; ++i) s += std::fabs(x[i]);
  return s;
}
#endif
}  // namespace

template <int NL>
void Room::block(const float* const* src, int o, int n, float* const* atSource, float* left, float* right,
                 const float* listenGain) {
  PJ_KERNEL_TIME("Room::block");
  const int ns = int(x_.size());
  const float lg = micGain_;
  const bool dips = !hasDip_.empty();
  static const float kNorm = float(1 / std::sqrt(double(NL)));  // (the Hadamard's: orthogonal)
  if (int(quiet_.size()) != ns) {
    quiet_.assign(ns, 0);
    // (a diffuser's state has left the floats after 171 passes at 0.6; the rings after kRing)
    // (PJ_ROOM_SKIP=0: none forgotten, to check that forgetting changes nothing)
    forget_ = knob("PJ_ROOM_SKIP", 1) != 0 ? kRing + 200 * std::max(diffLen_[0], std::max(diffLen_[1], diffLen_[2])) : 1 << 30;
    din_.assign(size_t(ns) * kBlock, 0.0f);
    // (each player's paths to the microphones: one after another in early_, as they were made)
    tapFrom_.assign(ns + 1, int(early_.size()));
    for (int k = int(early_.size()) - 1; k >= 0; --k) tapFrom_[early_[k].src] = k;
    for (int q = ns - 1; q >= 0; --q) tapFrom_[q] = std::min(tapFrom_[q], tapFrom_[q + 1]);
    pTap_.assign(ns + 1, 0);
    for (int q = 0; q < ns; ++q)
      pTap_[q + 1] = pTap_[q] + (partFrom_.empty() ? 0 : (partFrom_[q + 1] - partFrom_[q]) * (tapFrom_[q + 1] - tapFrom_[q]));
  }
  // The players' sound into their rings; who is still heard.
  const int r0 = rpos_ & (kRing - 1);
  const bool fastRing = r0 + n <= kRing;
  for (int s = 0; s < ns; ++s) {
    const float* in = src[s] + o;
    float* ring = &ring_[size_t(s) * kSpan];
    float any = 0;
    if (fastRing) {
      std::memcpy(ring + r0, in, size_t(n) * sizeof(float));
      if (r0 < kBlock) {
        const int tail = std::min(n, kBlock - r0);
        std::memcpy(ring + kRing + r0, in, size_t(tail) * sizeof(float));
      }
      for (int i = 0; i < n; ++i) any += std::fabs(in[i]);
    } else {
      for (int i = 0; i < n; ++i) {
        const int at = (rpos_ + i) & (kRing - 1);
        ring[at] = in[i];
        if (at < kBlock) ring[kRing + at] = in[i];  // (the ring's start again past its end: a run never wraps)
        any += std::fabs(in[i]);
      }
    }
    if (!upA_.empty() && upA_[s] > 0) {  // (its highs, for the paths that take them by their angle)
      float* ur = &upRing_[size_t(s) * kSpan];
      float lp = upLp_[s];
#ifdef __AVX512F__
      if (fastRing) {  // (the one pole sample by sample, its highs out by the block's width, the mirror with them)
        alignas(64) float hi[kBlock];
        for (int i = 0; i < n; ++i) {
          lp += upA_[s] * (in[i] - lp);
          hi[i] = in[i] - lp;
        }
        std::memcpy(ur + r0, hi, size_t(n) * sizeof(float));
        if (r0 < kBlock) {
          const int tail = std::min(n, kBlock - r0);
          std::memcpy(ur + kRing + r0, hi, size_t(tail) * sizeof(float));
        }
      } else
#endif
        for (int i = 0; i < n; ++i) {
          lp += upA_[s] * (in[i] - lp);
          const int at = (rpos_ + i) & (kRing - 1);
          ur[at] = in[i] - lp;
          if (at < kBlock) ur[kRing + at] = in[i] - lp;
        }
      upLp_[s] = lp;
    }
    if (dips && hasDip_[s])
      for (int k = 0; k < hasDip_[s]; ++k) {
        const float* d = dip_ ? dip_[kDirParts * s + k] : nullptr;
        float* dr = &dring_[size_t(kDirParts * s + k) * kSpan];
#ifdef __AVX512F__
        if (d && fastRing) {  // (the part's sound in by the block's width, its |.| summed with it)
          std::memcpy(dr + r0, d + o, size_t(n) * sizeof(float));
          if (r0 < kBlock) {
            const int tail = std::min(n, kBlock - r0);
            std::memcpy(dr + kRing + r0, d + o, size_t(tail) * sizeof(float));
          }
          any += fabsSum(d + o, n);
          continue;
        }
#endif
        for (int i = 0; i < n; ++i) {
          const float v = d ? d[o + i] : 0.0f;
          const int at = (rpos_ + i) & (kRing - 1);
          dr[at] = v;
          if (at < kBlock) dr[kRing + at] = v;
          any += std::fabs(v);
        }
      }
    if (!partFrom_.empty())
      for (int j = partFrom_[s]; j < partFrom_[s + 1]; ++j) {
        const float* p = part_ ? part_[j] : nullptr;
        float* pr = &pring_[size_t(j) * kSpan];
        float pa = 0;
#ifdef __AVX512F__
        if (p && fastRing) {
          std::memcpy(pr + r0, p + o, size_t(n) * sizeof(float));
          if (r0 < kBlock) {
            const int tail = std::min(n, kBlock - r0);
            std::memcpy(pr + kRing + r0, p + o, size_t(tail) * sizeof(float));
          }
          pa = fabsSum(p + o, n);
        } else if (!p && fastRing) {
          // (a part not sounding: its block of zeros by the block's width too; a sample at a time, with the
          // wrap's tests, the silent parts of a wind's many were a fifth of the room's block)
          std::memset(pr + r0, 0, size_t(n) * sizeof(float));
          if (r0 < kBlock) std::memset(pr + kRing + r0, 0, size_t(std::min(n, kBlock - r0)) * sizeof(float));
        } else
#endif
          for (int i = 0; i < n; ++i) {
            const float v = p ? p[o + i] : 0.0f;
            const int at = (rpos_ + i) & (kRing - 1);
            pr[at] = v;
            if (at < kBlock) pr[kRing + at] = v;
            pa += std::fabs(v);
          }
        if (pa != 0) pquiet_[j] = 0;
        else if (pquiet_[j] < kRing + kBlock) pquiet_[j] += n;
      }
    if (any != 0) {
      quiet_[s] = 0;
    } else if (quiet_[s] < forget_) {
      quiet_[s] += n;
      if (quiet_[s] >= forget_)
        std::fill_n(&diff_[size_t(s) * kDiff * kDiffRing], size_t(kDiff) * kDiffRing, 0.0f);
    }
  }
  auto heard = [&](int s) { return quiet_[s] < forget_; };
  // The players' sound through the diffusers (Schroeder allpasses, 0.6).
  for (int s = 0; s < ns; ++s) {
    if (!heard(s)) continue;
    float* in = &din_[size_t(s) * kBlock];
    for (int i = 0; i < n; ++i) in[i] = inGain_ * src[s][o + i];
    if (!pRev_.empty() && part_)  // (a beamed part's highs: more or less of them into the field, as aimed)
      for (int j = partFrom_[s]; j < partFrom_[s + 1]; ++j) {
        const float e = inGain_ * (pRev_[size_t(j)] - 1) * pRevG_[size_t(j)];
        if (e == 0) continue;
        const float* pr = &pring_[size_t(j) * kSpan];
        for (int i = 0; i < n; ++i) in[i] += e * pr[(rpos_ + i) & (kRing - 1)];
      }
    for (int j = 0; j < kDiff; ++j) {
      float* buf = &diff_[(size_t(s) * kDiff + j) * kDiffRing];
      for (int i = 0; i < n;) {
        const int wi = (rpos_ + i) & (kDiffRing - 1), ri = (wi - diffLen_[j]) & (kDiffRing - 1);
        const int run = std::min(n - i, kDiffRing - std::max(wi, ri));
        float* w = buf + wi;
        const float* r = buf + ri;
        float* x = in + i;
#pragma GCC ivdep
        for (int q = 0; q < run; ++q) {
          const float dl = r[q];
          const float v = x[q] + 0.6f * dl;
          w[q] = v;
          x[q] = dl - 0.6f * v;
        }
        i += run;
      }
    }
  }
  // The delay network, sample by sample.
  // (The lines' ends for the whole block first, a row a sample: every line is longer than a block, so what the
  // block reads none of its own samples wrote. Read one line after another inside the sample's loop, each at its
  // own place in its own ring, the lines' filters stayed a scalar loop of 32 turns a sample, a third of the
  // block's time under a single instrument; from the row they go sixteen lines abreast, with the same arithmetic.)
  alignas(64) float rawT[kBlock][NL];
  bool rows = true;
  for (int k = 0; k < NL; ++k) rows = rows && len_[k] >= n;
  if (rows)
    for (int k = 0; k < NL; ++k) {
      const float* ln = &line_[size_t(k) * kLineRing];
      const int at = (pos_ - len_[k]) & (kLineRing - 1);
      for (int i = 0; i < n; ++i) rawT[i][k] = ln[(at + i) & (kLineRing - 1)];
    }
  for (int i = 0; i < n; ++i) {
    const int now = (rpos_ + i) & (kRing - 1);
    alignas(64) float x[NL], y[NL];
    if (rows) {
      const float* __restrict raw = rawT[i];
      for (int k = 0; k < NL; ++k) {
        lp_[k] = b0_[k] * raw[k] + a1_[k] * lp_[k];
        bass_[k] += bassA_ * (lp_[k] - bass_[k]);
        x[k] = lp_[k] + bassC_[k] * bass_[k];
      }
    } else {
      for (int k = 0; k < NL; ++k) {
        const float raw = line_[k * kLineRing + ((pos_ - len_[k]) & (kLineRing - 1))];
        lp_[k] = b0_[k] * raw + a1_[k] * lp_[k];
        bass_[k] += bassA_ * (lp_[k] - bass_[k]);
        x[k] = lp_[k] + bassC_[k] * bass_[k];
      }
    }
    // The gate's side chain, keyed by the dry sound: a hit (its fast level
    // jumping over its slow one, within 20 dB of the recent peaks) opens it
    // for spec.gate seconds; then it shuts in ~10 ms, whatever still rings.
    float g = 1;
    if (spec_.gate > 0) {
      float in = 0;
      for (int s = 0; s < ns; ++s) in += std::fabs(src[s][o + i]);
      gateFast_ = std::max(in, gateFast_ * float(std::exp(-1 / (0.002 * fs_))));
      gateSlow_ += (gateFast_ - gateSlow_) * float(1 - std::exp(-1 / (0.05 * fs_)));
      gatePeak_ = std::max(gateFast_, gatePeak_ * float(std::exp(-1 / (3.0 * fs_))));
      if (gateFast_ > 2 * gateSlow_ && gateFast_ > std::max(1e-5f, 0.1f * gatePeak_)) gateHold_ = float(spec_.gate);
      else gateHold_ = std::max(0.0f, gateHold_ - float(1 / fs_));
      const float target = gateHold_ > 0 ? 1.0f : 0.0f;
      gateGain_ += (target - gateGain_) * float(1 - std::exp(-1 / ((target > gateGain_ ? 0.0005 : 0.010) * fs_)));
      g = gateGain_;
    }
    // The reverberant field at each listener: the players, then the microphones.
    float amb[2] = {0, 0};
    for (int t = 0; t < ns + 2; ++t) {
      const float* dir = &outDir_[t * kLines];
      float acc = 0;
      for (int k = 0; k < NL; ++k) acc += dir[k] * x[k];
      if (t < ns) atSource[t][o + i] = acc;
      else amb[t - ns] = lg * micDiffuse_ * acc;
    }
    if (ambMics_)  // (the room microphones' reverberant field, under the pair's)
      for (int c = 0; c < 2; ++c) {
        float acc = 0;
        for (int k = 0; k < NL; ++k) acc += ambDir_[c * kLines + k] * x[k];
        amb[c] += lg * acc;
      }
    if (spec_.gate > 0) {
      // The ambience compressed hard (8:1 over 20 dB under its recent peak,
      // 2 ms attack, 150 ms release; made up 3x): the body holds up while
      // the gate is open, as from squashed room mics.
      const float lvl = std::max(std::fabs(amb[0]), std::fabs(amb[1]));
      compEnv_ += (lvl - compEnv_) * float(1 - std::exp(-1 / ((lvl > compEnv_ ? 0.002 : 0.15) * fs_)));
      compPeak_ = std::max(compEnv_, compPeak_ * float(std::exp(-1 / (3.0 * fs_))));
      const float th = std::max(1e-9f, 0.1f * compPeak_);
      const float cg = compEnv_ > th ? fastPow(compEnv_ / th, 1.0f / 8 - 1) : 1.0f;
      g *= 3 * cg;
    }
    if (gate_.on) {
      float in = 0;
      for (int s = 0; s < ns; ++s) in += src[s][o + i];
      const float gg = gate_.step(in);
      if (gate_.close) gateBuf_[size_t(o + i)] = gg;
      else { amb[0] *= gg; amb[1] *= gg; }
    }
    static const bool kLate = knob("PJ_ROOM_OUT", 0) != 1 && knob("PJ_ROOM_OUT", 0) != 3;  // (PJ_ROOM_OUT: below)
    if (lateHp_) {
      const double m = 0.5 * (double(amb[0]) + amb[1]);
      double sd = 0.5 * (double(amb[0]) - amb[1]);
      for (int j = 0; j < 2; ++j) {
        const double yv = lateB_[j][0] * sd + lateZ_[j][0];
        lateZ_[j][0] = lateB_[j][1] * sd - lateA_[j][0] * yv + lateZ_[j][1];
        lateZ_[j][1] = lateB_[j][2] * sd - lateA_[j][1] * yv;
        sd = yv;
      }
      amb[0] = float(m + sd);
      amb[1] = float(m - sd);
    }
    if (kLate) {
      left[o + i] += g * wetGain_ * amb[0];
      right[o + i] += g * wetGain_ * amb[1];
    }
    // Mixing: fast Hadamard transform, / sqrt(lines) (orthogonal).
#ifdef __AVX512F__
    // (EXP69-1: the butterflies in registers, the same sums and differences in the same order, so the same bits;
    // as loops over the lines they were two fifths of the block's time under a single instrument)
    if (NL == 32) {
      const __m512 lo = _mm512_load_ps(x), hi = _mm512_load_ps(x + 16);
      const __m512 a = hadamard16(lo), b = hadamard16(hi), kn = _mm512_set1_ps(kNorm);
      _mm512_store_ps(y, _mm512_mul_ps(_mm512_add_ps(a, b), kn));
      _mm512_store_ps(y + 16, _mm512_mul_ps(_mm512_sub_ps(a, b), kn));
    } else if (NL == 16) {
      _mm512_store_ps(y, _mm512_mul_ps(hadamard16(_mm512_load_ps(x)), _mm512_set1_ps(kNorm)));
    } else
#endif
    {
      for (int k = 0; k < NL; ++k) y[k] = x[k];
      for (int h = 1; h < NL; h <<= 1)
        for (int k = 0; k < NL; k += 2 * h)
          for (int j = k; j < k + h; ++j) {
            const float p = y[j], q = y[j + h];
            y[j] = p + q;
            y[j + h] = p - q;
          }
      for (int k = 0; k < NL; ++k) y[k] *= kNorm;
    }
    // The players' diffused sound in.
    for (int s = 0; s < ns; ++s) {
      if (!heard(s)) continue;
      const float in = din_[size_t(s) * kBlock + i];
      const float* dir = &inDir_[s * kLines];
      if (!swN_.empty() && swN_[s] > 0) {
        swLp_[s] += swA_ * (in - swLp_[s]);
        const float lo = swLp_[s], hi = in - lo;
        const float* sd = &swDir_[size_t(s) * kLines];
        for (int k = 0; k < NL; ++k) y[k] += dir[k] * lo + sd[k] * hi;
      } else {
        for (int k = 0; k < NL; ++k) y[k] += dir[k] * in;
      }
      // (The directional parts' power into the reverberant field: each a third of what the
      // same sound sent all round would give; a second order's a fifth.)
      if (dips && hasDip_[s])
        for (int c = 0; c < hasDip_[s]; ++c) {
          const float d = (c < 3 ? 0.57735f : c < 8 ? 0.44721f : 1.0f) * inGain_ * dring_[size_t(kDirParts * s + c) * kSpan + now];
          const float* dd = &inDirDip_[size_t(kDirParts * s + c) * kLines];
          for (int k = 0; k < NL; ++k) y[k] += dd[k] * d;
        }
    }
    for (int k = 0; k < NL; ++k) line_[k * kLineRing + (pos_ & (kLineRing - 1))] = y[k];
    pos_ = (pos_ + 1) & (kLineRing - 1);
  }
  // The others' direct sound at each player.
  for (int s = 0; s < ns; ++s) {
    if (!heard(s)) continue;
    const float* ring = &ring_[size_t(s) * kSpan];
    for (int t = 0; t < ns; ++t) {
      const float g = dGain_[t * ns + s];
      if (g != 0) addRun(atSource[t] + o, ring, (rpos_ - dDelay_[t * ns + s]) & (kRing - 1), n, g);
    }
  }
  // Early sound at the microphones.
  alignas(64) float e[2][kBlock] = {};
  // (PJ_ROOM_OUT: 0 the whole room at the microphones; 1 the direct paths alone, 2 all but them, 3 all but the late
  // reverberation (the direct paths, the walls' reflections and their scattered clusters, the room microphones'
  // early sound): the room still runs and the players still hear it, only what reaches the output is chosen, so that
  // the renders are one performance; nuotintaja/kaiuton's truths, 2026-12-11)
  static const int kOut = int(knob("PJ_ROOM_OUT", 0));
  auto pass = [&](const Tap& t) {
    const bool direct = !t.scattered && t.u == 0 && t.w == 0 && t.z == 0;
    return kOut == 0 || kOut == 3 || (kOut == 1) == direct;
  };
  // (the call's ramp fractions: the same for every tap and part of every source)
  const float kRo0 = float(o) / float(rampN_), kRo1 = float(o + n) / float(rampN_);
#ifdef __AVX512F__
  const bool wholeBlock = n == Room::kBlock;
  MicAcc A0, A1;
  accZero(A0);
  accZero(A1);
  // (a block's ramp, i / kBlock, in its two halves; a path's run or ramp into its microphone's chains)
  const __m512 rampT0 = _mm512_load_ps(kRamp.t), rampT1 = _mm512_load_ps(kRamp.t + 16);
  auto accRun = [&](int mic, int k, const float* p, float g) __attribute__((always_inline)) {
    const __m512 gv = _mm512_set1_ps(g);
    if (mic == 0) accAddRot(A0, k, gv, gv, p);
    else accAddRot(A1, k, gv, gv, p);
  };
  auto accRamp = [&](int mic, int k, const float* p, float g0, float g1) __attribute__((always_inline)) {
    const __m512 dv = _mm512_set1_ps(g1 - g0), gv = _mm512_set1_ps(g0);
    const __m512 gv0 = _mm512_fmadd_ps(dv, rampT0, gv), gv1 = _mm512_fmadd_ps(dv, rampT1, gv);
    if (mic == 0) accAddRot(A0, k, gv0, gv1, p);
    else accAddRot(A1, k, gv0, gv1, p);
  };
#endif
  // The early sound sent, not fetched (PJ_ROOM_EMIT, 1; 0: as before 2026-12-14, each path reading its source's
  // rings at its delay). A path's sound is its source's sound now, arriving its delay later: each source's fresh
  // block (the whole sound, its highs, its directional parts: 32 samples each, all in the nearest cache) is
  // weighted for the path and added into the microphone's own ring at the path's delay ahead. Fetching, every path
  // read up to twelve rings of 64 kB at its own delay: a twenty-seat string section touched megabytes of delay
  // memory a block, 30 000 cache lines from the third-level cache, and the room's block held 57 % of the render's
  // cache misses. Sending, the memory touched is the two microphones' rings. The same sum where the gains stand
  // still; a gain that moves (the listening gain, a turning beam, a part on its way) is now the path's as the sound
  // leaves the source instead of as it arrives, the path's delay earlier, which is where the source is turned.
  static const bool kEmit = knob("PJ_ROOM_EMIT", 1) > 0;
  if (kEmit) {
    const int r0e = rpos_ & (kRing - 1);
    float* const er[2] = {eRing_.data(), eRing_.data() + kSpan};
    const bool hasUp = !upRing_.empty();
    // (a source's highs' one-pole dies away within this of its last sound; its paths have nothing to carry after)
    constexpr int kEmitTail = 16384;
#ifdef __AVX512F__
    const __mmask16 k0 = n >= 16 ? __mmask16(0xffff) : __mmask16((1U << n) - 1);
    const __mmask16 k1 = n >= 32 ? __mmask16(0xffff) : n > 16 ? __mmask16((1U << (n - 16)) - 1) : __mmask16(0);
    const __m512 rampI0 = _mm512_mul_ps(_mm512_set_ps(15, 14, 13, 12, 11, 10, 9, 8, 7, 6, 5, 4, 3, 2, 1, 0), _mm512_set1_ps(1.0f / float(n)));
    const __m512 rampI1 = _mm512_add_ps(rampI0, _mm512_set1_ps(16.0f / float(n)));
    auto put = [&](int mic, int delay, __m512 v0, __m512 v1) __attribute__((always_inline)) {
      float* p = er[mic] + ((rpos_ + delay) & (kRing - 1));
      if (n == Room::kBlock) {
        _mm512_storeu_ps(p, _mm512_add_ps(_mm512_loadu_ps(p), v0));
        _mm512_storeu_ps(p + 16, _mm512_add_ps(_mm512_loadu_ps(p + 16), v1));
      } else {
        _mm512_mask_storeu_ps(p, k0, _mm512_add_ps(_mm512_maskz_loadu_ps(k0, p), v0));
        if (k1) _mm512_mask_storeu_ps(p + 16, k1, _mm512_add_ps(_mm512_maskz_loadu_ps(k1, p + 16), v1));
      }
    };
    // (a gain going from g0 to g1 across the block's n samples)
    auto ramp0 = [&](float g0, float g1) __attribute__((always_inline)) { return _mm512_fmadd_ps(_mm512_set1_ps(g1 - g0), rampI0, _mm512_set1_ps(g0)); };
    auto ramp1 = [&](float g0, float g1) __attribute__((always_inline)) { return _mm512_fmadd_ps(_mm512_set1_ps(g1 - g0), rampI1, _mm512_set1_ps(g0)); };
    for (int s = 0; s < ns; ++s) {
      const float gl = listenGain[s];
      if (gl == 0) continue;
      const float* ring = &ring_[size_t(s) * kSpan] + r0e;
      if (!partFrom_.empty() && partFrom_[s + 1] > partFrom_[s]) {
        const int nt = tapFrom_[s + 1] - tapFrom_[s];
        const Tap* tap = &early_[tapFrom_[s]];
        const bool moving = !pMove_.empty() && pMove_[s] == 2;
        // (the mirror paths, the parts' own, listed once for the source: each part went through all of the
        // source's paths, the scattered clusters' with them, five in six of them skipped, a quarter of the block)
        emitPlain_.clear();
        for (int k = 0; k < nt; ++k)
          if (!tap[k].scattered && pass(tap[k])) emitPlain_.push_back(k);
        const int np = int(emitPlain_.size());
        const int* plain = emitPlain_.data();
        for (int j = partFrom_[s]; j < partFrom_[s + 1]; ++j) {
          if (pquiet_[j] > 0) continue;  // (this block of it silent)
          const float* pr = &pring_[size_t(j) * kSpan] + r0e;
          const __m512 x0 = _mm512_loadu_ps(pr), x1 = _mm512_loadu_ps(pr + 16);
          const size_t q = size_t(pTap_[s] + (j - partFrom_[s]) * nt);
          const int* dl = &pDelay_[q];
          const float* gn = &pGain_[q];
          if (glides(s)) {
            const float* x1e = &pExact_[q];
            const float *x0e = moving ? &pExactFrom_[q] : x1e, *g0 = moving ? &pGainFrom_[q] : gn;
            for (int kk = 0; kk < np; ++kk)
              if (const int k = plain[kk]; g0[k] != 0 || gn[k] != 0) sendFar(er[tap[k].mic], r0e, pr, n, x0e[k], x1e[k], gl * g0[k], gl * gn[k], kRo0, kRo1, rampN_);
            continue;
          }
          if (moving) {
            const int* d0 = &pDelayFrom_[q];
            const float* g0 = &pGainFrom_[q];
            const float r0 = kRo0, r1 = kRo1;
            for (int kk = 0; kk < np; ++kk) {
              const int k = plain[kk];
              const int mic = tap[k].mic;
              const float a = gl * g0[k], b = gl * gn[k];
              if (d0[k] == dl[k] && a == b) {
                const __m512 gv = _mm512_set1_ps(b);
                put(mic, dl[k], _mm512_mul_ps(gv, x0), _mm512_mul_ps(gv, x1));
              } else if (d0[k] == dl[k]) {
                const float ga = a + (b - a) * r0, gb = a + (b - a) * r1;
                put(mic, dl[k], _mm512_mul_ps(ramp0(ga, gb), x0), _mm512_mul_ps(ramp1(ga, gb), x1));
              } else {  // (a path whose length changed: its old delay fading into its new one)
                put(mic, d0[k], _mm512_mul_ps(ramp0(a * (1 - r0), a * (1 - r1)), x0), _mm512_mul_ps(ramp1(a * (1 - r0), a * (1 - r1)), x1));
                put(mic, dl[k], _mm512_mul_ps(ramp0(b * r0, b * r1), x0), _mm512_mul_ps(ramp1(b * r0, b * r1), x1));
              }
            }
            continue;
          }
          for (int kk = 0; kk < np; ++kk) {
            const int k = plain[kk];
            const __m512 gv = _mm512_set1_ps(gl * gn[k]);
            put(tap[k].mic, dl[k], _mm512_mul_ps(gv, x0), _mm512_mul_ps(gv, x1));
          }
        }
        if (quiet_[s] == 0) {  // (the walls' scattered clusters: diffuse, they take the whole source's sound, once)
          const __m512 x0 = _mm512_loadu_ps(ring), x1 = _mm512_loadu_ps(ring + 16);
          for (int k = 0; k < nt; ++k)
            if (tap[k].scattered && pass(tap[k])) {
              const __m512 gv = _mm512_set1_ps(gl * tap[k].gain);
              put(tap[k].mic, tap[k].delay, _mm512_mul_ps(gv, x0), _mm512_mul_ps(gv, x1));
            }
        }
        continue;
      }
      if (quiet_[s] > kEmitTail) continue;
      const int nd = dips ? int(hasDip_[s]) : 0;
      const float* dr = nd ? &dring_[size_t(kDirParts * s) * kSpan] + r0e : nullptr;
      const float* ur = hasUp ? &upRing_[size_t(s) * kSpan] + r0e : nullptr;
      const bool turning = nd == kDirParts && beamMove_[s] == 2;
      const __m512 x0 = _mm512_loadu_ps(ring), x1 = _mm512_loadu_ps(ring + 16);
      // (A wall's scattered cluster leaves the source as its mirror path does, in the same direction: all its
      // gains, the directional parts' too, are the mirror path's by the two paths' gains' ratio (setAxes,
      // beamGains: each the path's gain by the direction's), so its sound is the mirror path's weighted block
      // by that ratio, not the twelve rings weighted again; four in five of a hall's paths are such. The highs
      // by the angle (up) are the mirror path's alone.)
      __m512 base0 = _mm512_setzero_ps(), base1 = _mm512_setzero_ps();
      // (a path's sound to its microphone, by where the source has gone: moveSource)
      const int gone = went_.empty() ? 0 : went_[s];
      auto send = [&](int k, const Tap& t, __m512 v0, __m512 v1) __attribute__((always_inline)) {
        if (!gone) return put(t.mic, t.delay, v0, v1);
        const int d1 = wDelay_[size_t(k)], d0 = gone == 3 ? wDelayFrom_[size_t(k)] : d1;
        const float b = wGain_[size_t(k)], a = gone == 3 ? wGainFrom_[size_t(k)] : b;
        if (d0 == d1) {
          const float ga = a + (b - a) * kRo0, gb = a + (b - a) * kRo1;
          put(t.mic, d1, _mm512_mul_ps(ramp0(ga, gb), v0), _mm512_mul_ps(ramp1(ga, gb), v1));
        } else {  // (its old delay fading into its new one)
          put(t.mic, d0, _mm512_mul_ps(ramp0(a * (1 - kRo0), a * (1 - kRo1)), v0), _mm512_mul_ps(ramp1(a * (1 - kRo0), a * (1 - kRo1)), v1));
          put(t.mic, d1, _mm512_mul_ps(ramp0(b * kRo0, b * kRo1), v0), _mm512_mul_ps(ramp1(b * kRo0, b * kRo1), v1));
        }
      };
      const Tap* baseTap = nullptr;
      for (int k = tapFrom_[s]; k < tapFrom_[s + 1]; ++k) {
        const Tap& tp = early_[k];
        if (!pass(tp)) {
          if (!tp.scattered) baseTap = nullptr;
          continue;
        }
        if (tp.scattered && baseTap && tp.mic == baseTap->mic && tp.u == baseTap->u && tp.w == baseTap->w && tp.z == baseTap->z &&
            tp.up == 0) {
          const __m512 rho = _mm512_set1_ps(tp.gain / baseTap->gain);
          send(k, tp, _mm512_mul_ps(rho, base0), _mm512_mul_ps(rho, base1));
          continue;
        }
        const float g = gl * tp.gain;
        const __m512 gv = _mm512_set1_ps(g);
        // (two chains a half: the parts' multiply-adds overlap)
        __m512 a0 = _mm512_mul_ps(gv, x0), a1 = _mm512_mul_ps(gv, x1), b0 = _mm512_setzero_ps(), b1 = _mm512_setzero_ps();
        __m512 u0 = _mm512_setzero_ps(), u1 = _mm512_setzero_ps();
        if (tp.up != 0 && ur) {
          const __m512 gu = _mm512_set1_ps(g * tp.up);
          u0 = _mm512_mul_ps(gu, _mm512_loadu_ps(ur));
          u1 = _mm512_mul_ps(gu, _mm512_loadu_ps(ur + 16));
        }
        const int nc = std::min(8, nd);
        for (int c = 0; c + 1 < nc; c += 2) {
          const float* p = dr + size_t(c) * kSpan;
          const __m512 gc = _mm512_set1_ps(gl * tp.dg[c]), gd = _mm512_set1_ps(gl * tp.dg[c + 1]);
          a0 = _mm512_fmadd_ps(gc, _mm512_loadu_ps(p), a0);
          a1 = _mm512_fmadd_ps(gc, _mm512_loadu_ps(p + 16), a1);
          b0 = _mm512_fmadd_ps(gd, _mm512_loadu_ps(p + kSpan), b0);
          b1 = _mm512_fmadd_ps(gd, _mm512_loadu_ps(p + kSpan + 16), b1);
        }
        if (nc & 1) {
          const float* p = dr + size_t(nc - 1) * kSpan;
          const __m512 gc = _mm512_set1_ps(gl * tp.dg[nc - 1]);
          a0 = _mm512_fmadd_ps(gc, _mm512_loadu_ps(p), a0);
          a1 = _mm512_fmadd_ps(gc, _mm512_loadu_ps(p + 16), a1);
        }
        if (nd == kDirParts) {
          const float* p8 = dr + size_t(8) * kSpan;
          const float* p9 = dr + size_t(9) * kSpan;
          if (turning) {  // (the player turning the beam: from where it was to where it is, across the call)
            const float f8 = gl * tp.dgFrom[0], t8 = gl * tp.dg[8], f9 = gl * tp.dgFrom[1], t9 = gl * tp.dg[9];
            const float g80 = f8 + (t8 - f8) * kRo0, g81 = f8 + (t8 - f8) * kRo1, g90 = f9 + (t9 - f9) * kRo0, g91 = f9 + (t9 - f9) * kRo1;
            a0 = _mm512_fmadd_ps(ramp0(g80, g81), _mm512_loadu_ps(p8), a0);
            a1 = _mm512_fmadd_ps(ramp1(g80, g81), _mm512_loadu_ps(p8 + 16), a1);
            b0 = _mm512_fmadd_ps(ramp0(g90, g91), _mm512_loadu_ps(p9), b0);
            b1 = _mm512_fmadd_ps(ramp1(g90, g91), _mm512_loadu_ps(p9 + 16), b1);
          } else {
            const __m512 g8 = _mm512_set1_ps(gl * tp.dg[8]), g9 = _mm512_set1_ps(gl * tp.dg[9]);
            a0 = _mm512_fmadd_ps(g8, _mm512_loadu_ps(p8), a0);
            a1 = _mm512_fmadd_ps(g8, _mm512_loadu_ps(p8 + 16), a1);
            b0 = _mm512_fmadd_ps(g9, _mm512_loadu_ps(p9), b0);
            b1 = _mm512_fmadd_ps(g9, _mm512_loadu_ps(p9 + 16), b1);
          }
        }
        a0 = _mm512_add_ps(a0, b0);
        a1 = _mm512_add_ps(a1, b1);
        if (!tp.scattered) {
          base0 = a0;
          base1 = a1;
          baseTap = tp.gain != 0 ? &tp : nullptr;
        }
        send(k, tp, _mm512_add_ps(a0, u0), _mm512_add_ps(a1, u1));
      }
    }
#else
    // (the same, a sample at a time)
    auto put = [&](int mic, int delay, const float* x, float g0, float g1) {
      float* p = er[mic] + ((rpos_ + delay) & (kRing - 1));
      const float d = (g1 - g0) / float(n);
      for (int i = 0; i < n; ++i) p[i] += (g0 + d * float(i)) * x[i];
    };
    for (int s = 0; s < ns; ++s) {
      const float gl = listenGain[s];
      if (gl == 0) continue;
      const float* ring = &ring_[size_t(s) * kSpan] + r0e;
      if (!partFrom_.empty() && partFrom_[s + 1] > partFrom_[s]) {
        const int nt = tapFrom_[s + 1] - tapFrom_[s];
        const Tap* tap = &early_[tapFrom_[s]];
        const bool moving = !pMove_.empty() && pMove_[s] == 2;
        for (int j = partFrom_[s]; j < partFrom_[s + 1]; ++j) {
          if (pquiet_[j] > 0) continue;
          const float* pr = &pring_[size_t(j) * kSpan] + r0e;
          const size_t q = size_t(pTap_[s] + (j - partFrom_[s]) * nt);
          const int* dl = &pDelay_[q];
          const float* gn = &pGain_[q];
          for (int k = 0; k < nt; ++k) {
            if (tap[k].scattered || !pass(tap[k])) continue;
            const float b = gl * gn[k];
            if (glides(s)) {
              const size_t qk = q + size_t(k);
              sendFar(er[tap[k].mic], r0e, pr, n, moving ? pExactFrom_[qk] : pExact_[qk], pExact_[qk], moving ? gl * pGainFrom_[qk] : b, b, kRo0, kRo1, rampN_);
              continue;
            }
            if (!moving) {
              put(tap[k].mic, dl[k], pr, b, b);
              continue;
            }
            const int d0 = pDelayFrom_[q + size_t(k)];
            const float a = gl * pGainFrom_[q + size_t(k)];
            if (d0 == dl[k]) {
              put(tap[k].mic, dl[k], pr, a + (b - a) * kRo0, a + (b - a) * kRo1);
            } else {
              put(tap[k].mic, d0, pr, a * (1 - kRo0), a * (1 - kRo1));
              put(tap[k].mic, dl[k], pr, b * kRo0, b * kRo1);
            }
          }
        }
        if (quiet_[s] == 0)
          for (int k = 0; k < nt; ++k)
            if (tap[k].scattered && pass(tap[k])) put(tap[k].mic, tap[k].delay, ring, gl * tap[k].gain, gl * tap[k].gain);
        continue;
      }
      if (quiet_[s] > kEmitTail) continue;
      const int nd = dips ? int(hasDip_[s]) : 0;
      const float* dr = nd ? &dring_[size_t(kDirParts * s) * kSpan] + r0e : nullptr;
      const float* ur = hasUp ? &upRing_[size_t(s) * kSpan] + r0e : nullptr;
      const bool turning = nd == kDirParts && beamMove_[s] == 2;
      const int gone = went_.empty() ? 0 : went_[s];
      auto send = [&](int k, const Tap& t, const float* x, float g0, float g1) {
        if (!gone) return put(t.mic, t.delay, x, g0, g1);
        const int d1 = wDelay_[size_t(k)], d0 = gone == 3 ? wDelayFrom_[size_t(k)] : d1;
        const float b = wGain_[size_t(k)], a = gone == 3 ? wGainFrom_[size_t(k)] : b;
        if (d0 == d1) return put(t.mic, d1, x, g0 * (a + (b - a) * kRo0), g1 * (a + (b - a) * kRo1));
        put(t.mic, d0, x, g0 * a * (1 - kRo0), g1 * a * (1 - kRo1));
        put(t.mic, d1, x, g0 * b * kRo0, g1 * b * kRo1);
      };
      for (int k = tapFrom_[s]; k < tapFrom_[s + 1]; ++k) {
        const Tap& tp = early_[k];
        if (!pass(tp)) continue;
        const float g = gl * tp.gain;
        send(k, tp, ring, g, g);
        if (tp.up != 0 && ur) send(k, tp, ur, g * tp.up, g * tp.up);
        for (int c = 0; c < nd; ++c) {
          const float t = gl * tp.dg[c];
          if (c >= 8 && turning) {
            const float f = gl * tp.dgFrom[c - 8];
            send(k, tp, dr + size_t(c) * kSpan, f + (t - f) * kRo0, f + (t - f) * kRo1);
          } else {
            send(k, tp, dr + size_t(c) * kSpan, t, t);
          }
        }
      }
    }
#endif
    // (what arrives now: out of the microphones' rings, the places cleared for the next turn of the ring)
    for (int m = 0; m < 2; ++m)
      for (int i = 0; i < n; ++i) {
        const int at = (r0e + i) & (kRing - 1);
        float v = er[m][at];
        er[m][at] = 0;
        if (at < kBlock) {
          v += er[m][kRing + at];
          er[m][kRing + at] = 0;
        }
        e[m][i] += v;
      }
  } else {
  for (int s = 0; s < ns; ++s) {
    const float gl = listenGain[s];
    if (!heard(s) || gl == 0) continue;
    if (!partFrom_.empty() && partFrom_[s + 1] > partFrom_[s]) {
#ifdef __AVX512F__
      if (wholeBlock) {  // (as below, into the chains)
        const int nt = tapFrom_[s + 1] - tapFrom_[s];
        const Tap* tap = &early_[tapFrom_[s]];
        const bool moving = !pMove_.empty() && pMove_[s] == 2;
        for (int j = partFrom_[s]; j < partFrom_[s + 1]; ++j) {
          if (pquiet_[j] >= kRing) continue;
          const float* pr = &pring_[size_t(j) * kSpan];
          const size_t q = size_t(pTap_[s] + (j - partFrom_[s]) * nt);
          const int* dl = &pDelay_[q];
          const float* gn = &pGain_[q];
          if (moving) {
            const int* d0 = &pDelayFrom_[q];
            const float* g0 = &pGainFrom_[q];
            const float r0 = kRo0, r1 = kRo1;
            for (int k = 0; k < nt; ++k) {
              if (tap[k].scattered || !pass(tap[k])) continue;
              const int mic = tap[k].mic;
              const float a = gl * g0[k], b = gl * gn[k];
              const float* pn = pr + ((rpos_ - dl[k]) & (kRing - 1));
              if (d0[k] == dl[k] && a == b) {
                accRun(mic, k, pn, b);
              } else if (d0[k] == dl[k]) {
                accRamp(mic, k, pn, a + (b - a) * r0, a + (b - a) * r1);
              } else {
                accRamp(mic, k, pr + ((rpos_ - d0[k]) & (kRing - 1)), a * (1 - r0), a * (1 - r1));
                accRamp(mic, k + 1, pn, b * r0, b * r1);
              }
            }
            continue;
          }
          for (int k = 0; k < nt; ++k)
            if (!tap[k].scattered && pass(tap[k])) accRun(tap[k].mic, k, pr + ((rpos_ - dl[k]) & (kRing - 1)), gl * gn[k]);
        }
        const float* whole = &ring_[size_t(s) * kSpan];
        for (int k = 0; k < nt; ++k)
          if (tap[k].scattered && pass(tap[k])) accRun(tap[k].mic, k, whole + ((rpos_ - tap[k].delay) & (kRing - 1)), gl * tap[k].gain);
        continue;
      }
#endif
      // (its parts, each by its own paths; a part silent longer than its ring holds: nothing)
      const int nt = tapFrom_[s + 1] - tapFrom_[s];
      for (int j = partFrom_[s]; j < partFrom_[s + 1]; ++j) {
        if (pquiet_[j] >= kRing) continue;
        const float* pr = &pring_[size_t(j) * kSpan];
        const int* dl = &pDelay_[size_t(pTap_[s] + (j - partFrom_[s]) * nt)];
        const float* gn = &pGain_[size_t(pTap_[s] + (j - partFrom_[s]) * nt)];
        if (!pMove_.empty() && pMove_[s] == 2) {
          // (moving: each path's gain from where the part was to where it is, across the call; a
          // path whose length changed crossfades its old delay into its new one)
          const size_t q = size_t(pTap_[s] + (j - partFrom_[s]) * nt);
          const int* d0 = &pDelayFrom_[q];
          const float* g0 = &pGainFrom_[q];
          const float r0 = kRo0, r1 = kRo1;
          for (int k = 0; k < nt; ++k) {
            if (early_[tapFrom_[s] + k].scattered || !pass(early_[tapFrom_[s] + k])) continue;
            float* ek = e[early_[tapFrom_[s] + k].mic];
            const float a = gl * g0[k], b = gl * gn[k];
            if (d0[k] == dl[k] && a == b) {
              addRun(ek, pr, (rpos_ - dl[k]) & (kRing - 1), n, b);
            } else if (d0[k] == dl[k]) {
              addRamp(ek, pr, (rpos_ - dl[k]) & (kRing - 1), n, a + (b - a) * r0, a + (b - a) * r1);
            } else {
              addRamp(ek, pr, (rpos_ - d0[k]) & (kRing - 1), n, a * (1 - r0), a * (1 - r1));
              addRamp(ek, pr, (rpos_ - dl[k]) & (kRing - 1), n, b * r0, b * r1);
            }
          }
          continue;
        }
        for (int k = 0; k < nt; ++k)
          if (!early_[tapFrom_[s] + k].scattered && pass(early_[tapFrom_[s] + k]))
            addRun(e[early_[tapFrom_[s] + k].mic], pr, (rpos_ - dl[k]) & (kRing - 1), n, gl * gn[k]);
      }
      // (the walls' scattered clusters: diffuse, they take the whole source's sound, once)
      {
        const float* whole = &ring_[size_t(s) * kSpan];
        for (int k = tapFrom_[s]; k < tapFrom_[s + 1]; ++k)
          if (early_[k].scattered && pass(early_[k]))
            addRun(e[early_[k].mic], whole, (rpos_ - early_[k].delay) & (kRing - 1), n, gl * early_[k].gain);
      }
      continue;
    }
    const float* ring = &ring_[size_t(s) * kSpan];
    const bool dip = dips && hasDip_[s];
#ifdef __AVX512F__
    // (the microphones' accumulators kept in registers across the sources' taps: every tap's addRun was a
    // read-modify-write of the same 32 floats, a store-to-load chain over all the taps and their dipoles; in
    // four chains a microphone, the directional parts dealt over them, so that the multiply-adds overlap)
    if (wholeBlock) {
      const int nd = dip ? int(hasDip_[s]) : 0;
      const float* dr = dip ? &dring_[size_t(kDirParts * s) * kSpan] : nullptr;
      const float* ur = !upRing_.empty() ? &upRing_[size_t(s) * kSpan] : nullptr;
      const bool turning = nd == kDirParts && beamMove_[s] == 2;
      auto tapInto = [&](MicAcc& A, const Tap& tp, int k) __attribute__((always_inline)) {
        const int at = (rpos_ - tp.delay) & (kRing - 1);
        const float g = gl * tp.gain;
        const __m512 gv = _mm512_set1_ps(g);
        accAddRot(A, k, gv, gv, ring + at);
        if (tp.up != 0) {
          const __m512 gu = _mm512_set1_ps(g * tp.up);
          accAddRot(A, k + 1, gu, gu, ur + at);
        }
        if (nd == 0) return;
#define PJ_DIP(c, J)                                              \
  if (c < nd) {                                                   \
    const __m512 gd = _mm512_set1_ps(gl * tp.dg[c]);              \
    accAdd<J>(A, gd, gd, dr + size_t(c) * kSpan + at);            \
  }
        PJ_DIP(0, 2) PJ_DIP(1, 3) PJ_DIP(2, 0)
        if (nd > 3) {
          PJ_DIP(3, 1) PJ_DIP(4, 2) PJ_DIP(5, 3) PJ_DIP(6, 0) PJ_DIP(7, 1)
          if (turning) {  // (the player turning the beam: from where it was to where it is, across the call)
            for (int c = 8; c < 10; ++c) {
              const float a = gl * tp.dgFrom[c - 8], b = gl * tp.dg[c];
              const float g0 = a + (b - a) * kRo0, g1 = a + (b - a) * kRo1;
              const __m512 dv = _mm512_set1_ps(g1 - g0), g0v = _mm512_set1_ps(g0);
              const __m512 gv0 = _mm512_fmadd_ps(dv, rampT0, g0v), gv1 = _mm512_fmadd_ps(dv, rampT1, g0v);
              if (c == 8) accAdd<2>(A, gv0, gv1, dr + size_t(c) * kSpan + at);
              else accAdd<3>(A, gv0, gv1, dr + size_t(c) * kSpan + at);
            }
          } else {
            PJ_DIP(8, 2) PJ_DIP(9, 3)
          }
        }
#undef PJ_DIP
      };
      for (int k = tapFrom_[s]; k < tapFrom_[s + 1]; ++k) {
        const Tap& tp = early_[k];
        if (!pass(tp)) continue;
        if (tp.mic == 0) tapInto(A0, tp, k);
        else tapInto(A1, tp, k);
      }
      continue;
    }
#endif
    for (int k = tapFrom_[s]; k < tapFrom_[s + 1]; ++k) {
      const Tap& tp = early_[k];
      if (!pass(tp)) continue;
      const int at = (rpos_ - tp.delay) & (kRing - 1);
      addRun(e[tp.mic], ring, at, n, gl * tp.gain);
      if (tp.up != 0) addRun(e[tp.mic], &upRing_[size_t(s) * kSpan], at, n, gl * tp.gain * tp.up);
      if (dip) {
        const int nc = std::min(8, int(hasDip_[s]));
        for (int c = 0; c < nc; ++c) addRun(e[tp.mic], &dring_[size_t(kDirParts * s + c) * kSpan], at, n, gl * tp.dg[c]);
        if (hasDip_[s] == kDirParts)
          for (int c = 8; c < 10; ++c) {
            const float* rg = &dring_[size_t(kDirParts * s + c) * kSpan];
            if (beamMove_[s] == 2) {  // (the player turning it: from where it was to where it is, across the call)
              const float a = gl * tp.dgFrom[c - 8], b = gl * tp.dg[c];
              const float r0 = kRo0, r1 = kRo1;
              addRamp(e[tp.mic], rg, at, n, a + (b - a) * r0, a + (b - a) * r1);
            } else {
              addRun(e[tp.mic], rg, at, n, gl * tp.dg[c]);
            }
          }
      }
    }
  }
#ifdef __AVX512F__
  if (wholeBlock) {
    accFlush(A0, e[0]);
    accFlush(A1, e[1]);
  }
#endif
  }  // (PJ_ROOM_EMIT 0)
  // The room microphones' direct sound and first reflections, already mixed to left and right.
  if (ambMics_ && kOut != 1)
    for (int s = 0; s < ns; ++s) {
      const float gl = listenGain[s];
      if (!heard(s) || gl == 0) continue;
      const float* ring = &ring_[size_t(s) * kSpan];
      for (int k = ambFrom_[s]; k < ambFrom_[s + 1]; ++k) {
        const AmbTap& t = amb_[k];
        const int at = (rpos_ - t.delay) & (kRing - 1);
        addRun2(e[0], e[1], ring, at, n, gl * t.gl, gl * t.gr);
      }
    }
  if (sideHp_)
    for (int i = 0; i < n; ++i) {
      const double m = 0.5 * (double(e[0][i]) + e[1][i]);
      double sd = 0.5 * (double(e[0][i]) - e[1][i]);
      for (int j = 0; j < 2; ++j) {  // (transposed direct form II)
        const double y = sideB_[j][0] * sd + sideZ_[j][0];
        sideZ_[j][0] = sideB_[j][1] * sd - sideA_[j][0] * y + sideZ_[j][1];
        sideZ_[j][1] = sideB_[j][2] * sd - sideA_[j][1] * y;
        sd = y;
      }
      e[0][i] = float(m + sd);
      e[1][i] = float(m - sd);
    }
  if (gate_.on && gate_.close)
    for (int i = 0; i < n; ++i) { e[0][i] *= gateBuf_[size_t(o + i)]; e[1][i] *= gateBuf_[size_t(o + i)]; }
  for (int i = 0; i < n; ++i) {
    left[o + i] += lg * e[0][i];
    right[o + i] += lg * e[1][i];
  }
  rpos_ = (rpos_ + n) & (kRing - 1);
}

}  // namespace pajupilli
