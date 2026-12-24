#include "tom.h"

#include "snaregate.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstring>
#include <map>
#include <mutex>
#include <string>

#include "kittune.h"
#include "knob.h"
#include "maqam.h"
#include "vmath.h"

namespace pajupilli {

namespace {
constexpr double kPi = 3.14159265358979323846;
constexpr double kRho = 1.2, kC = 343.0;

// The drums: size (in), shell depth (in), note (Hz). Jazz tuning, high and
// open: the 12" near E3, the 14" floor tom near A2 (research/toms.md 2.1).
struct Size { const char* name; double inch, deep, note; };
constexpr Size kSizes[] = {
    {"tom-10", 10, 8, 196.0},  {"tom-12", 12, 8, 164.8},  {"tom-13", 13, 9, 146.8},
    {"tom-14", 14, 14, 110.0}, {"tom-16", 16, 16, 92.5}, {"tom-16-low", 16, 16, 73.4},
};

// Modes up to the frequency where a head has about `budget` of them (a
// membrane has ~ (pi R f / c)^2 below f).
double topFor(const HeadSpec& h, int budget) {
  const double c = std::sqrt(h.tension / h.sigma);
  return std::clamp(std::sqrt(double(budget)) * c / (kPi * h.radius), 600.0, 4000.0);
}

// Solve x + c * x^(3/2) = free for u = sqrt(x) > 0.
// f(u) = u^2 * (1 + c * u) - free is strictly increasing and strictly convex on u > 0, so
// starting from the upper bound min(sqrt(free), cbrt(free / c)) Newton converges monotonically in ~3-5 steps.
double solveHertzU(double free, double c) {
  const double hi = std::sqrt(free);
  if (c <= 0) return hi;
  double u = c * hi > 1.0 ? std::min(hi, std::cbrt(free / c)) : hi;
  for (int it = 0; it < 12; ++it) {
    const double u2 = u * u;
    const double f = u2 * (1.0 + c * u) - free;
    const double df = u * (2.0 + 3.0 * c * u);
    const double du = f / df;
    u -= du;
    if (u <= 0) return 0;
    if (std::fabs(du) <= 1e-13 * u) break;
  }
  return u;
}

// The drum's note as the model has it: the pair struck at the middle, the
// heads' motion together (both the same way: the in-phase member) listened
// to for half a second, its strongest frequency near the target.
double pairNote(double fs, const TomSpec& s) {
  const int n = int((s.frame ? 0.25 : 0.5) * fs);  // (the frame drums high: 4 Hz is close enough)
  // (The frame drums: every D-th sample, the modes simulated all below the rate that leaves;
  // windowed once.)
  const int D = s.frame ? std::clamp(int(fs / (2.4 * std::max(600.0, 2.5 * s.note))), 1, 16) : 1;
  const int nd = n / D;
  const double fsd = fs / D;
  std::vector<double> yw(nd);
  const double dt = 1 / fs;
  if (s.frame) {
    Membrane b(fs, s.batter);
    std::vector<float> phi(b.modes());
    b.shape(0, 0, phi.data());
    b.push(phi.data(), -1.0f);
    const int nb = b.modes();
    const float *qb = b.q(), *vb = b.volume();
    for (int i = 0; i < nd; ++i) {
      b.step();
      double sum = 0;
      for (int k = 0; k < nb; ++k) sum += double(vb[k]) * qb[k];
      yw[i] = float(sum) * (0.5 - 0.5 * std::cos(2 * kPi * i / (nd - 1)));
      if (i + 1 < nd)
        for (int j = 1; j < D; ++j) b.step();
    }
  } else {
    Membrane b(fs, s.batter), r(fs, s.reso);
    DrumAir air = s.air;
    std::vector<float> phi(b.modes());
    b.shape(0, 0, phi.data());
    b.push(phi.data(), -1.0f);
    const int nb = b.modes(), nr = r.modes();
    const float *qb = b.q(), *vb = b.volume(), *qr = r.q(), *vr = r.volume();
    for (int i = 0; i < nd; ++i) {
      air.couple(b, r, dt);
      b.step();
      r.step();
      double sum = 0;
      for (int k = 0; k < nb; ++k) sum += double(vb[k]) * qb[k];
      for (int k = 0; k < nr; ++k) sum += double(vr[k]) * qr[k];
      yw[i] = float(sum) * (0.5 - 0.5 * std::cos(2 * kPi * i / (nd - 1)));
    }
  }
  auto power = [&](double f) {  // Goertzel
    const double w = 2 * kPi * f / fsd, c = 2 * std::cos(w);
    double s0 = 0, s1 = 0, s2 = 0;
    for (int i = 0; i < nd; ++i) {
      s0 = yw[i] + c * s1 - s2;
      s2 = s1;
      s1 = s0;
    }
    return s1 * s1 + s2 * s2 - c * s1 * s2;
  };
  // (The frame drums, up to C6: a step in proportion to the note, well inside the window's 4 Hz.)
  const double step = s.frame ? std::max(0.5, s.note / 400) : 0.5;
  double best = s.note, bp = -1;
  for (double f = 0.55 * s.note; f < 1.45 * s.note; f += step) {
    const double p = power(f);
    if (p > bp) { bp = p; best = f; }
  }
  const double a = power(best - step), c = power(best + step), d = a - 2 * bp + c;
  return d < 0 ? best + 0.5 * step * (a - c) / d : best;
}

TomSpec tuned(double fs, TomSpec s) {
  // Both heads' tension scaled together until the note is the drum's (two
  // passes; remembered for the next drum of the same kind).
  static std::mutex mu;
  static std::map<std::string, double> memo;
  char key[160];
  std::snprintf(key, sizeof key, "%.0f %.6f %.6f %.3f %.6f %.3f %.1f %.4f%s", fs, s.batter.radius, s.batter.sigma,
                s.batter.tension, s.reso.sigma, s.reso.tension, s.note, s.depth, s.frame ? " frame" : "");
  double k = 1;
  bool found = false;
  {
    std::lock_guard<std::mutex> lk(mu);
    auto it = memo.find(key);
    if (it != memo.end()) { k = it->second; found = true; }
  }
  if (!found) {
    if (s.frame && s.batter.tension > 0) {
      // Exact analytical (0,1) air-load starting guess so pairNote converges in 1 pass instead of 2-3.
      constexpr double kJ01 = 2.4048255576957727, kJ1 = 0.5191474972894667;
      const double R = s.batter.radius;
      const double mass = s.batter.sigma * kPi * R * R * kJ1 * kJ1;
      const double share = 2.0 * kJ1 / kJ01;
      const double air = s.batter.airMass * (8.0 / 3) * kRho * R * R * R * share * share;
      const double cWant = 2 * kPi * R * s.note / kJ01;
      k = s.batter.sigma * cWant * cWant * (mass + air) / (mass * s.batter.tension);
    }
    // (The frame drum: passes until within 0.2 c.)
    for (int pass = 0; pass < (s.frame ? 8 : 2); ++pass) {
      TomSpec t = s;
      t.batter.tension *= k;
      t.reso.tension *= k;
      t.batter.top = std::max(600.0, 2.5 * s.note);  // (the low modes are what matter here: quick)
      t.reso.top = s.frame ? 1 : 600;
      const double f = pairNote(fs, t);
      k *= (s.note / f) * (s.note / f);
      if (s.frame && std::fabs(std::log2(f / s.note)) * 1200 < 0.2) break;
    }
    std::lock_guard<std::mutex> lk(mu);
    memo[key] = k;
  }
  s.batter.tension *= k;
  s.reso.tension *= k;
  if (s.frame) {
    // (A small, tight drum has few modes below 4 kHz: up to 8 kHz for it, within the same count.)
    const double c = std::sqrt(s.batter.tension / s.batter.sigma);
    static const double budget = knob("PJ_MTOM_MODES", 200);
    s.batter.top = std::clamp(std::sqrt(budget) * c / (kPi * s.batter.radius), 600.0, 8000.0);
    s.reso.top = 1;  // (unused)
    return s;
  }
  s.batter.top = topFor(s.batter, int(knob("PJ_TOM_MODES", 260)));
  s.reso.top = topFor(s.reso, int(knob("PJ_TOM_MODES2", 120)));
  return s;
}
}  // namespace

bool jazzTom(const Instrument& inst) { return std::strncmp(inst.name, "tom-", 4) == 0; }
bool melodicTom(const Instrument& inst) { return std::strcmp(inst.name, "melodic-tom") == 0; }

TomSpec concertTomSpec(int midi) {
  TomSpec s;
  s.frame = true;
  // Concert pitch (-pitch HZ) and maqam tuning on melodic-tom (PJ_MTOM_PITCH=1; 0: 440 Hz ET).
  const double cents = knob("PJ_MTOM_PITCH", 1) > 0 ? keyCents(midi) : 0.0;
  const double f = 440 * std::exp2((midi - 69 + cents / 100.0) / 12.0) * knob("PJ_MTOM_TUNE", 1.0);
  s.note = f;
  // The size by the note: 12 in. at C3, ~ f^-0.6 (16 in. near G#2, 8 in. near C4), 18 in. the
  // largest, 6 in. the smallest (from about A4 up the 6 in. head is drawn tighter): a roto-tom's
  // sizes.
  static const double big = knob("PJ_MTOM_BIG", 18), small = knob("PJ_MTOM_SMALL", 6);
  const double inch = std::clamp(12 * std::pow(130.81 / f, 0.6), small, big);
  const double R = inch * 0.0254 / 2;
  s.depth = 0.05;  // (the frame)
  s.batter.radius = s.reso.radius = R;
  s.batter.sigma = knob("PJ_MTOM_SIGMA", 0.26);  // coated single ply, 10 mil
  // The (0,1) at the note before the air's load (then solved for).
  const double c = 2 * kPi * R * f / 2.405;
  s.batter.tension = s.batter.sigma * c * c;
  // The loss: the film's own (polyester's loss factor 1-2 %: half of it), the air's along the
  // head, little to the room (a dipole); every mode alike (the kit's toms' 1 % has their shell's
  // air and second head in it). The C3 drum's note about 1.5 s, C5's 0.25 s.
  const double zeta = knob("PJ_MTOM_ZETA", 0.007);
  s.batter.zeta01 = s.batter.zeta0 = s.batter.zeta = zeta;
  s.batter.lossKnee = 2000;
  // The air on both faces (the back's let round the rim: a little less than the front's).
  s.batter.airMass = knob("PJ_MTOM_AIR", 1.7);
  s.batter.stretch = knob("PJ_MTOM_STRETCH", 1.1e6);
  s.batter.seed = 300 + uint32_t(midi);
  s.stickMass = knobFrom("PJ_MTOM_STICKMASS", 0.015, 0.0, true, "a stick's mass (kg)");
  s.stickK = knob("PJ_MTOM_STICKK", 2e8);
  s.micX = 0.2;
  s.micZ = knob("PJ_MTOM_MICZ", 0.5);
  s.under = 0;
  s.click = knob("PJ_MTOM_CLICK", 1);
  s.tss = 0;
  s.gain = 1;
  s.brush.tips = 1;
  return s;
}

TomSpec tomSpec(const char* name) {
  TomSpec s;
  Size z = kSizes[3];
  bool known = false;
  for (const Size& x : kSizes)
    if (std::strcmp(x.name, name) == 0) z = x, known = true;
  if (!known) std::fprintf(stderr, "%s: no such tom (src/tom.cc kSizes): the 14 inch one built\n", name);
  const double R = z.inch * 0.0254 / 2;
  // (the kit tuned for the piece, src/kittune.h: the drummer's note for this size)
  const KitTuning& kt = kitTuning();
  const int ti = tomIndex(z.name);
  s.note = (kt.set && ti >= 0 && kt.tomHz[ti] > 0 ? kt.tomHz[ti] : z.note) * knob("PJ_TOM_TUNE", 1.0);
  s.depth = z.deep * 0.0254;
  s.batter.radius = s.reso.radius = R;
  s.batter.sigma = knob("PJ_TOM_SIGMA", 0.26);   // coated single ply, 10 mil
  s.reso.sigma = knob("PJ_TOM_SIGMA2", 0.18);    // clear, 7 mil
  // (A rock record's: src/snaregate.h.)
  const bool close = tomsClose();
  // Both heads at the same lug pitch, 1.75 x the note (research/toms.md 2.2):
  // the lug pitch is a head's own (1,1). (The tension is then solved for.)
  const double lug = 1.75 * s.note;
  auto tension = [&](double sigma, double ratio) { const double c = 2 * kPi * R * lug * ratio / 3.832; return sigma * c * c; };
  s.batter.tension = tension(s.batter.sigma, 1.0);
  s.reso.tension = tension(s.reso.sigma, knob("PJ_TOM_RESO", 1.0));  // the resonant head's lug, against the batter's
  s.batter.zeta01 = s.reso.zeta01 = knob("PJ_TOM_ZETA01", 0.010);
  s.batter.zeta0 = s.reso.zeta0 = knob("PJ_TOM_ZETA0", 0.010);
  s.batter.zeta = knob("PJ_TOM_ZETA", 0.010);
  s.reso.zeta = knob("PJ_TOM_ZETA2", 0.008);
  s.batter.lossKnee = s.reso.lossKnee = 2000;
  s.batter.stretch = knob("PJ_TOM_STRETCH", 1.1e6);
  s.reso.stretch = knob("PJ_TOM_STRETCH2", 0.8e6);
  // (each drum's two heads their own: by the inches the two 16" floor toms had the same pair. PJ_TOM_STREAMSEED 0: so, as before)
  static const bool kOwnSeed = knob("PJ_TOM_STREAMSEED", 1) > 0;
  s.batter.seed = kOwnSeed && ti >= 0 ? streamSeed(Stream::kTomHead, uint64_t(ti), 0) : 21 + uint32_t(z.inch);
  s.reso.seed = kOwnSeed && ti >= 0 ? streamSeed(Stream::kTomHead, uint64_t(ti), 1) : 41 + uint32_t(z.inch);
  s.air.volume = kPi * R * R * s.depth;
  s.air.vent = knob("PJ_TOM_VENT", 6);
  s.stickMass = knobFrom("PJ_TOM_STICKMASS", 0.015, 0.0, true, "a stick's mass (kg)");
  s.stickK = knob("PJ_TOM_STICKK", 2e8);
  s.micZ = knob("PJ_TOM_MICZ", close ? knob("PJ_TOM_CLOSE_MICZ", 0.07) : 0.4);
  s.under = knob("PJ_TOM_UNDER", 0.5);
  s.click = knob("PJ_TOM_CLICK", close ? knob("PJ_TOM_CLOSE_CLICK", 3.7) : 1);
  s.tss = knob("PJ_TOM_TSS", 1);
  s.gain = knob("PJ_TOM_GAIN", close ? knob("PJ_TOM_CLOSE_GAIN", 0.47) : 1);
  // The brush: as the snare's (research/toms.md 4.5), held firmly (the
  // pull-out stroke).
  s.brush.tips = int(knob("PJ_BRUSH_TIPS", 24));
  s.brush.fan = knob("PJ_BRUSH_FAN", 400);
  s.brush.fanLoss = knob("PJ_BRUSH_FANLOSS", 2.0);
  s.brush.handle = knob("PJ_BRUSH_HANDLE", 0.020);
  s.brush.grip = knob("PJ_TOM_GRIP", 2000);
  s.brush.tipMass = knob("PJ_BRUSH_TIPMASS", 5e-5);
  s.brush.contact = knob("PJ_BRUSH_CONTACT", 2e4);
  s.brush.grain = knob("PJ_BRUSH_GRAIN", 0.18e-3);
  s.brush.rough = knob("PJ_BRUSH_ROUGH", 8e-6);
  s.brush.bite = knob("PJ_BRUSH_BITE", 0.15);
  s.brush.drag = knob("PJ_BRUSH_DRAG", 0.5);
  return s;
}

Tom::Tom(double fs, const TomSpec& spec)
    : s_(tuned(fs, spec)), fs_(fs), dt_(1 / fs), bat_(fs, s_.batter), res_(fs, s_.reso), air_(s_.air) {
  aC_ = float(std::exp(-2 * kPi * s_.batter.top * dt_));
  clickK_ = -float(kRho / (2 * kPi * s_.batter.sigma * std::hypot(s_.micX, s_.micZ)));
  if (!s_.frame) brush_.reset(new Brush(fs, bat_, s_.brush, uint32_t(s_.note)));
  for (Stick& s : st_) s.phi.assign(bat_.modes(), 0.0f);
  // The microphones over the batter: each mode of a head by its shape,
  // summed over the head with each patch's distance and its delay at the
  // mode's own pitch; the resonant head round the shell, weaker and the other
  // way round.
  constexpr int kR = 10, kT = 24;
  static const double kBack = knob("PJ_MTOM_BACK", 1.0);
  double cosTh[kT], sinTh[kT], ths[kT];
  for (int it = 0; it < kT; ++it) {
    ths[it] = 2 * kPi * (it + 0.5) / kT;
    cosTh[it] = std::cos(ths[it]);
    sinTh[it] = std::sin(ths[it]);
  }
  for (int head = 0; head < 2; ++head) {
    Membrane& h = head ? res_ : bat_;
    const int nm = h.modes();
    if (head && s_.frame) {
      for (int mic = 0; mic < 2; ++mic) micR_[mic].assign((nm + 15) / 16 * 16, 0.0f);
      continue;
    }
    std::vector<float> ph(nm);
    std::vector<double> kk(nm);
    for (int k = 0; k < nm; ++k) kk[k] = 2 * kPi * h.frequency(k) / kC;
    std::vector<double> gr[2], gi[2];
    for (int mic = 0; mic < 2; ++mic) { gr[mic].assign(nm, 0.0); gi[mic].assign(nm, 0.0); }
    const double R = h.radius(), mz = s_.micZ + (head ? s_.depth : 0.0);
    const double d0 = std::hypot(s_.micX, mz);
    for (int ir = 0; ir < kR; ++ir) {
      const double r = R * (ir + 0.5) / kR;
      const double dA = 2 * kPi * r * (R / kR) / kT;
      for (int it = 0; it < kT; ++it) {
        h.shape(r, ths[it], ph.data());
        const double px = r * cosTh[it], py = r * sinTh[it], yz2 = py * py + mz * mz;
        const double rxBase = R * cosTh[it], ry = R * sinTh[it], ryz2 = ry * ry + mz * mz;
        for (int mic = 0; mic < 2; ++mic) {
          const double mx = (mic ? 1 : -1) * s_.micX;
          const double x = px - mx;
          const double d = std::sqrt(x * x + yz2);
          const double a0 = -(d - d0), w0 = dA / d;
          double* __restrict grM = gr[mic].data();
          double* __restrict giM = gi[mic].data();
          if (s_.frame) {
            // (A frame drum's back face, the other way round: its sound out under the frame and round
            // the rim nearest the patch to the microphone. Front and back near each other: a dipole,
            // the lowest drums' thump partly cancelled.)
            const double rx = rxBase - mx;
            const double db = (R - r) + s_.depth + std::sqrt(rx * rx + ryz2);
            const double ab = -(db - d0), wb = -kBack * dA / db;
            for (int k = 0; k < nm; ++k) {
              const double p = double(ph[k]), t0 = kk[k] * a0, tb = kk[k] * ab;
              grM[k] += p * (w0 * std::cos(t0) + wb * std::cos(tb));
              giM[k] += p * (w0 * std::sin(t0) + wb * std::sin(tb));
            }
          } else {
            for (int k = 0; k < nm; ++k) {
              const double p = double(ph[k]) * w0, t0 = kk[k] * a0;
              grM[k] += p * std::cos(t0);
              giM[k] += p * std::sin(t0);
            }
          }
        }
      }
    }
    const double scale = kRho / (2 * kPi) * (head ? -s_.under : 1.0);
    for (int mic = 0; mic < 2; ++mic) {
      std::vector<float>& out = head ? micR_[mic] : micB_[mic];
      out.assign((nm + 15) / 16 * 16, 0.0f);
      for (int k = 0; k < nm; ++k)
        out[k] = float((gr[mic][k] < 0 ? -1 : 1) * std::hypot(gr[mic][k], gi[mic][k]) * scale);
    }
  }
}

// The frame drums' grip. A loose head holds the stick 4-8 ms, one or two of its periods, and lets
// it go only when it swings back up under it: where it comes back while the stick is still in it,
// the stick takes the note's swing back (a dead stroke: 10-13 dB down at F3 and F#4 with every
// drum held alike). The player feels it and holds that drum's stick firmer or looser (what of the
// stick is behind the blow): each drum struck once, forte, on its own head, by each grip; the head
// is near linear, so one grip serves every speed. What is left in its (0,1) (amplitude), per grip.
void Tom::gripYields(const double* grips, int n, double* out) {
  int k01 = 0;
  const int nm = bat_.modes();
  for (int k = 0; k < nm; ++k)
    if (bat_.diameters(k) == 0 && bat_.circles(k) == 1) { k01 = k; break; }
  const double w01 = 2 * kPi * bat_.frequency(k01);
  std::vector<float> phi(nm);
  bat_.shape(0.33 * bat_.radius(), -0.6, phi.data());
  double g = 0;
  for (int k = 0; k < nm; ++k) g += double(phi[k]) * phi[k];
  const double sG = dt_ * dt_ * g;
  const float *qb = bat_.q(), *vb = bat_.v(), *ph = phi.data();
  for (int j = 0; j < n; ++j) {
    const double mass = grips[j];
    bat_.reset();
    double zs = 0.05e-3, vs = -2.5;
    bool hit = false;
    const double G = sG + dt_ * dt_ / mass, c = G * s_.stickK;
    for (int i = 0; i < int(0.03 * fs_); ++i) {
      float hf = 0, hvf = 0;
      for (int k = 0; k < nm; ++k) { hf += ph[k] * qb[k]; hvf += ph[k] * vb[k]; }
      const double free = (double(hf) - zs) + dt_ * (double(hvf) - vs);
      double f = 0;
      if (free > 0) {
        const double u = solveHertzU(free, c);
        f = s_.stickK * u * u * u;
      }
      vs += dt_ * f / mass;
      zs += dt_ * vs;
      if (f > 0) { bat_.push(ph, float(-f)); hit = true; }
      bat_.step();
      if (hit && f == 0 && vs > 0) break;
    }
    const double q = qb[k01], v = vb[k01];
    out[j] = std::sqrt(v * v + w01 * w01 * q * q);
  }
  bat_.reset();
}

void Tom::stick(double speed, double r, double theta) {
  // Two sticks: a stroke while the last one is still down on the head (or on its way) is the other
  // hand's, on its own side of the spot (0.9 rad round, as the snare's hands); with both down it
  // waits until the last one is off the head, lifted at 0.5 m/s. PJ_TOM_STICKS 0: one stick, thrown
  // again at once from over the head, its force gone in one sample (a click).
  static const bool kSticks = knob("PJ_TOM_STICKS", 1) > 0;
  if (!kSticks) { throwStick(st_[0], speed, r, theta); return; }
  if (busy(st_[cur_]) && !busy(st_[cur_ ^ 1])) cur_ ^= 1;
  Stick& s = st_[cur_];
  const double th = cur_ ? theta + 0.9 : theta;
  if (busy(s)) {
    s.pend = true;
    s.pSpeed = speed; s.pR = r; s.pTheta = th;
    asleep_ = false;
    quiet_ = 0;
    return;
  }
  throwStick(s, speed, r, th);
}

void Tom::throwStick(Stick& s, double speed, double r, double theta) {
  lastSpeed_ = std::fabs(speed);
  static const bool kVelBright = knob("PJ_TOM_VELBRIGHT", 1) > 0;
  static const bool kVelK = knob("PJ_TOM_VELK", 1) > 0;
  spClick_ = kVelBright ? float(std::pow(std::clamp(lastSpeed_ / 1.5, 0.15, 4.5), 1.35)) : 1.0f;
  // (PJ_TOM_VELK=1, OrchestraReview Drums #2: stick-tip Hertz contact stiffness rises with impact
  // speed, ~0.36x at soft to ~2.0x at hard (1.0x at 1.5 m/s), shortening contact time and lifting
  // >2 kHz attack brightness monotonically across v24..v127; 0 restores fixed s_.stickK.)
  s.k = kVelK ? s_.stickK * std::pow(std::clamp(lastSpeed_ / 1.5, 0.20, 3.0), 0.70) : s_.stickK;
  bat_.shape(std::min(r, 0.95) * bat_.radius(), theta, s.phi.data());
  double g = 0;
  for (int k = 0; k < bat_.modes(); ++k) g += double(s.phi[k]) * s.phi[k];
  s.sG = dt_ * dt_ * g;  // (unit-mass modes: one sample's give per unit force)
  // Thrown from just over the head where it is now: the stroke meets its swing.
  s.zs = bat_.height(s.phi.data()) + 0.05e-3;
  s.vs = -std::fabs(speed);
  s.on = true;
  s.age = 0;
  s.x = 0;
  s.hit = s.pend = false;
  asleep_ = false;
  quiet_ = 0;
}

void Tom::brush(double speed, double r, double theta) {
  const double R = bat_.radius() * std::min(r, 0.85);
  Rng h(streamSeed(Stream::kTomFan, uint32_t(speed * 1e4), uint16_t(int16_t(std::lround(std::remainder(theta, 2 * M_PI) * 1e4)))));  // (the same stroke, the same fan)
  const double ang = theta + 1.2 + 0.3 * (h.unit() - 0.5);
  Brush& br = hand();
  br.jump(R * std::cos(theta), R * std::sin(theta), ang);
  // The pull-out: the fan tilted (its ends land over 1.5 .. 3 mm of height),
  // a hair further after the first touch, no dwell: the hand is already on
  // its way up.
  br.strike(speed, (1.5 + 1.5 * h.unit()) * 1e-3, 0.3e-3, 0.0);
  dT_ = -1;
  asleep_ = false;
  quiet_ = 0;
}

void Tom::drag(double load, double r, double theta, double dist, double dur) {
  const double R = bat_.radius() * std::min(r, 0.8);
  dX_ = R * std::cos(theta);
  dY_ = R * std::sin(theta);
  const double dir = theta + 1.4;
  dDx_ = dist * std::cos(dir);
  dDy_ = dist * std::sin(dir);
  dAng_ = theta + 1.2;
  dDur_ = std::max(dur, 0.01);
  dT_ = 0;
  Brush& br = hand();
  br.jump(dX_, dY_, dAng_);
  br.rest(load);
  asleep_ = false;
  quiet_ = 0;
}

void Tom::setOutside(float pBatter, float pReso) {
  pOutB_ = pBatter;
  pOutR_ = pReso;
  if (asleep_ && std::max(std::fabs(pBatter), std::fabs(pReso)) > 2e-3f) { asleep_ = false; quiet_ = 0; }
}

void Tom::reset() {
  bat_.setDamping(1);
  if (!s_.frame) res_.setDamping(1);
  bat_.setPitch(1);  // (the wheel's turn undone with the rest: MelodicTomModel turns it again)
  bat_.reset();
  res_.reset();
  air_.leak = 0;
  for (Stick& s : st_) {
    s.on = s.pend = s.hit = false;
    s.zs = 1; s.vs = 0; s.x = 0;
    s.age = 0;
  }
  dT_ = -1;
  if (brush_) brush_->rest(0);
  pOutB_ = pOutR_ = 0;
  prev_[0] = prev_[1] = 0;
  hpC_ = lastC_ = side_ = 0;
  lastF_ = 0;
  lastSpeed_ = 1.5;
  spClick_ = 1.0f;
  quiet_ = 0;
  asleep_ = true;
}

float Tom::sample() {
  if (asleep_) { side_ = 0; return 0; }
  // The drag: the brush drawn along its path, then lifted.
  if (brush_) {
    if (dT_ >= 0) {
      dT_ += dt_;
      const double u = std::min(1.0, dT_ / dDur_), d = u * (2 - u);  // (slowing)
      brush_->place(dX_ + dDx_ * d, dY_ + dDy_ * d, dAng_);
      if (dT_ >= dDur_) { brush_->rest(0); dT_ = -1; }
    }
    brush_->step();
  }
  // The stick: its tip against the batter where it is, the force found for
  // the end of the sample as the head gives under it (as the hi-hat's).
  float F = 0;
  static const bool kSticks = knob("PJ_TOM_STICKS", 1) > 0;
  double fSum = 0;
  const int nb = bat_.modes();
  const float *qb = bat_.q(), *vb = bat_.v();
  for (Stick& s : st_) {
    if (!s.on) continue;
    const float* ph = s.phi.data();
    float hf = 0, hvf = 0;
    for (int k = 0; k < nb; ++k) { hf += ph[k] * qb[k]; hvf += ph[k] * vb[k]; }
    const double free = (double(hf) - s.zs) + dt_ * (double(hvf) - s.vs);
    const double G = s.sG + dt_ * dt_ / s_.stickMass;
    double f = 0, xd = 0;
    if (free > 0) {
      const double sk = s.k > 0 ? s.k : s_.stickK;
      const double u = solveHertzU(free, G * sk);
      xd = u * u;
      f = sk * xd * u;
    }
    s.vs += dt_ * f / s_.stickMass;
    s.zs += dt_ * s.vs;
    if (f > 0) bat_.push(ph, float(-f));
    fSum += f;
    if (kSticks) {
      s.x = xd;
      if (f > 0) s.hit = true;
      // Off the head and on its way up: the stroke is over. After 30 ms the hand takes the stick
      // away; one still pressed into the head (a slow stroke on a head swinging up under it) is
      // lifted off at 0.5 m/s, not taken out of it in one sample. A stroke waiting for this stick:
      // it is lifted off at once, and thrown when clear.
      const bool late = ++s.age > int(0.03 * fs_);
      if ((late || s.pend) && f > 0) s.vs = std::max(s.vs, 0.5);
      if (s.pend && f == 0 && (s.hit || late)) throwStick(s, s.pSpeed, s.pR, s.pTheta);
      else if (f == 0 && (late || s.vs > 0)) s.on = false;
    } else {
      // Off the head and on its way up (or after 30 ms in any case): the
      // stroke is over; the hand takes the stick away.
      if (++s.age > int(0.03 * fs_) || (f == 0 && s.vs > 0)) s.on = false;
    }
  }
  F = float(fSum);
  lastF_ = F;
  // The room presses on both heads from outside (as on the kick).
  if (pOutB_ != 0 || pOutR_ != 0) {
    float *fb = bat_.force(), *fr = res_.force();
    const float *volB = bat_.volume(), *volR = res_.volume();
    for (int k = 0; k < nb; ++k) fb[k] -= pOutB_ * volB[k];
    for (int k = 0; k < res_.modes(); ++k) fr[k] += pOutR_ * volR[k];
  }
  if (s_.frame) {
    bat_.step();
  } else {
    air_.couple(bat_, res_, dt_);
    bat_.step();
    res_.step();
  }
  float s0 = 0, s1 = 0;
  {
    const float *mb0 = micB_[0].data(), *mb1 = micB_[1].data();
    for (int k = 0; k < nb; ++k) {
      const float vk = vb[k];
      s0 += mb0[k] * vk;
      s1 += mb1[k] * vk;
    }
    if (!s_.frame) {
      const int nr = res_.modes();
      const float *vr = res_.v(), *mr0 = micR_[0].data(), *mr1 = micR_[1].data();
      for (int k = 0; k < nr; ++k) {
        const float vk = vr[k];
        s0 += mr0[k] * vk;
        s1 += mr1[k] * vk;
      }
    }
  }
  const float y0 = (s0 - prev_[0]) * float(fs_), y1 = (s1 - prev_[1]) * float(fs_);
  prev_[0] = s0;
  prev_[1] = s1;
  // What the modes do not carry: the stick's click and the wire ends'
  // ticks, above the batter's top (a force on a light film moves the air at
  // once: rho F / (2 pi sigma r)). Under PJ_TOM_VELBRIGHT=1 (OrchestraReview Drums #2),
  // harder stick strokes shorten Hertz contact time (tc ~ v^-1/5) and lift the >2 kHz click
  // share monotonically with velocity (0: constant s_.click as before).
  const float Fc = float(s_.click) * spClick_ * F + (brush_ ? float(s_.tss) * brush_->force() : 0.0f);
  hpC_ = aC_ * (hpC_ + Fc - lastC_);
  lastC_ = Fc;
  const float click = clickK_ * hpC_;
  const float g = float(s_.gain);
  const float l = g * (y0 + click), r = g * (y1 + click);
  side_ = 0.5f * (l - r);
  const float mono = 0.5f * (l + r);
  if (!std::isfinite(mono)) {
    // (put right here, so Voice's own watch never sees it: said here, the first time, the hundredth, the ten thousandth ..)
    ++faults_;
    bool say = faults_ == 1;
    for (long long k = 100; k <= faults_; k *= 100) say |= k == faults_;
    if (say) std::fprintf(stderr, "tom (%.0f Hz): its sound not finite, the drum stopped (%lld times by now)\n", s_.note, faults_);
    reset();
    return 0;
  }
  if (std::fabs(mono) < 1e-6f && (!s_.frame || std::fabs(side_) < 1e-6f) && !stickOn() && (!brush_ || brush_->up()) && dT_ < 0) {
    if (++quiet_ > int(0.3 * fs_)) asleep_ = true;
  } else {
    quiet_ = 0;
  }
  return mono;
}

TomModel::TomModel(const Instrument& inst) : Tube(inst), tom_(inst.fs, tomSpec(inst.name)) {
  const double db = knob("PJ_TOM_CLOSE_EQ", 13), hz = knob("PJ_TOM_CLOSE_EQHZ", 2600), q = knob("PJ_TOM_CLOSE_EQQ", 0.55);
  if (!tomsClose() || db == 0) return;
  strip_ = true;
  const double A = std::pow(10.0, db / 40), w = 2 * kPi * hz / inst.fs, al = std::sin(w) / (2 * q), a0 = 1 + al / A;
  eb_[0] = (1 + al * A) / a0;
  eb_[1] = ea_[0] = -2 * std::cos(w) / a0;
  eb_[2] = (1 - al * A) / a0;
  ea_[1] = (1 - al / A) / a0;
}

float TomModel::strip(float x, int c) {
  const double y = eb_[0] * x + eb_[1] * ex_[c][0] + eb_[2] * ex_[c][1] - ea_[0] * ey_[c][0] - ea_[1] * ey_[c][1];
  ex_[c][1] = ex_[c][0];
  ex_[c][0] = x;
  ey_[c][1] = ey_[c][0];
  ey_[c][0] = std::fabs(y) > 1e-15 ? y : 0;
  return float(y);
}

void TomModel::resetAir() {
  Tube::resetAir();
  tom_.reset();
  std::fill(delay_.begin(), delay_.end(), 0.0f);
  delayPos_ = 0;
  for (int c = 0; c < 2; ++c) ex_[c][0] = ex_[c][1] = ey_[c][0] = ey_[c][1] = 0;
  last_ = 0;
  side_.clear();
}

const float* TomModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

float TomModel::sample() {
  static const float g = float(knob("PJ_TOM_OUT", 1.0 / 8));
  // The room's sound at the drum (as the kick's: the far head a shell's depth
  // later; 0.3 of it, PJ_TOM_ROOM: the room model is not passive at the low end).
  static const float kRoom = float(knob("PJ_TOM_ROOM", 0.3));
  if (roomPos_ < roomN_) {
    pRoom_ = room_[roomPos_++];
    if (delay_.empty()) delay_.assign(std::max(1, int(std::lround(tom_.spec().depth / kC * fs()))), 0.0f);
    const float far = delay_[delayPos_];
    delay_[delayPos_] = pRoom_;
    delayPos_ = (delayPos_ + 1) % int(delay_.size());
    tom_.setOutside(kRoom * pRoom_, kRoom * far);
  }
  last_ = g * tom_.sample();
  float sd = tom_.side();
  if (strip_) { last_ = strip(last_, 0); sd = strip(sd, 1); }
  side_.push_back(g * float(outScale()) * sd);
  return finish(last_);
}

TomPlayer::TomPlayer(TomModel& m) : Performer(m), m_(m) {}

double TomPlayer::ur() { return rng_.unit(); }

double TomPlayer::stickSpeed(int velocity, double dynamics) {
  // ~ velocity^1.5: General MIDI's ~30 dB from 16 to 127 (the drum is about
  // linear in the stick's speed; a harder stick is a little brighter).
  static const double top = knob("PJ_TOM_VMAX", 4.0), ex = knob("PJ_TOM_VEXP", 1.5);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return top * fastPow(v, ex) * (0.75 + 0.5 * std::clamp(dynamics, 0.0, 1.0));
}

double TomPlayer::brushSpeed(int velocity, double dynamics) {
  static const double ex = knob("PJ_TOM_BEXP", 1.5);
  const double v = std::clamp(velocity, 1, 127) / 127.0;
  return (0.12 + 2.6 * fastPow(v, ex)) * (0.7 + 0.6 * std::clamp(dynamics, 0.0, 1.0));
}

void TomPlayer::setMute(double x) {
  static const bool kMute = knob("PJ_TOM_MUTE", 1) > 0;
  if (!kMute) return;
  m_.tom().damp(1.0 + 3.5 * std::clamp(x, 0.0, 1.0));
}

void TomPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  Tom& t = m_.tom();
  // Between the middle and halfway out, each stroke a little elsewhere.
  const double r = 0.33 + 0.08 * (ur() - 0.5), th = -0.6 + 0.5 * (ur() - 0.5);
  static const int dragBelow = int(knob("PJ_TOM_DRAGVEL", 24));
  if (midi >= 60) {  // brushed
    if (velocity < dragBelow) {
      const double s = std::clamp(velocity, 1, 127) / double(dragBelow);
      t.drag(0.15 + 0.5 * s, r, th, (0.03 - 0.015 * s) * (0.8 + 0.4 * ur()), (0.15 - 0.10 * s) * (0.8 + 0.4 * ur()));
    } else {
      t.brush(brushSpeed(velocity, dyn_) * (1 + 0.06 * (ur() - 0.5)), r, th);
    }
  } else {
    t.stick(stickSpeed(velocity, dyn_) * (1 + 0.04 * (ur() - 0.5)), r, th);
  }
}

MelodicTomModel::MelodicTomModel(const Instrument& inst) : Tube(inst) {
  lo_ = inst.lo;
  const int hi = std::max(inst.lo, inst.hi);
  for (int k = lo_; k <= hi; ++k) {
    d_.emplace_back(new Tom(inst.fs, concertTomSpec(k)));
    pan_.push_back(float(0.2 * (2.0 * (k - lo_) / std::max(1, hi - lo_) - 1)));  // (low on the left)
  }
  // The grips (Tom::gripYields): the set's together, as a player settles them, from the drums'
  // own strokes: on every drum a grip that leaves its (0,1) at least 70 % of the best grip's
  // (PJ_MTOM_GRIPKEEP), near the usual 15 g, and as few and small changes from drum to drum as
  // can be (the colour changes with them). The dead stroke's valley sweeps from the heavy grips
  // to the light ones as the drums rise (F3: 15 g; A3: 9 g), and again from E4: the set lightens
  // through D#3, crosses the first once, to the heavy side, and lightens again from E4, keeping
  // ahead of the second (the small drums played lighter). (Remembered for the next set.)
  static const double kGrips[] = {0.006, 0.0075, 0.009, 0.0105, 0.012, 0.0135, 0.015, 0.0165, 0.018, 0.021, 0.024};
  constexpr int G = 11;
  static const double keep = knob("PJ_MTOM_GRIPKEEP", 0.7), usual = knob("PJ_MTOM_STICKMASS", 0.015);
  static std::mutex mu;
  static std::map<std::pair<long, int>, std::vector<double>> memo;
  const int nd = int(d_.size());
  const auto key = std::make_pair(std::lround(inst.fs), lo_);
  std::vector<double> pick;
  {
    std::lock_guard<std::mutex> lk(mu);
    auto it = memo.find(key);
    if (it != memo.end()) pick = it->second;
  }
  if (keep > 0 && int(pick.size()) != nd) {
    std::vector<std::array<double, G>> ok(nd);
    for (int i = 0; i < nd; ++i) {
      double y[G], best = 0;
      d_[i]->gripYields(kGrips, G, y);
      for (int j = 0; j < G; ++j) best = std::max(best, y[j]);
      for (int j = 0; j < G; ++j) ok[i][j] = y[j] >= keep * best ? 1 : 0;
    }
    // (Viterbi: each drum's cost its distance from the usual grip (log); a step to the next grip,
    // up to 1.17 x, is a drift the ear does not hear between two drums (2 x), a larger change a jump
    // (40 x).)
    std::vector<std::array<double, G>> cost(nd);
    std::vector<std::array<int, G>> from(nd);
    for (int i = 0; i < nd; ++i)
      for (int j = 0; j < G; ++j) {
        const double own = ok[i][j] ? std::fabs(std::log(kGrips[j] / usual)) : 1e9;
        if (i == 0) { cost[i][j] = own; from[i][j] = j; continue; }
        double b = 1e18;
        for (int l = 0; l < G; ++l) {
          const double dl = std::fabs(std::log(kGrips[j] / kGrips[l]));
          const double c = cost[i - 1][l] + (dl < 0.16 ? 2 : 40) * dl;
          if (c < b) { b = c; from[i][j] = l; }
        }
        cost[i][j] = b + own;
      }
    int j = 0;
    for (int l = 1; l < G; ++l)
      if (cost[nd - 1][l] < cost[nd - 1][j]) j = l;
    pick.assign(nd, usual);
    for (int i = nd - 1; i >= 0; --i) {
      pick[i] = kGrips[j];
      j = from[i][j];
    }
    std::lock_guard<std::mutex> lk(mu);
    memo[key] = pick;
  }
  for (int i = 0; i < nd && i < int(pick.size()); ++i) d_[i]->setStickMass(pick[i]);
}

Tom& MelodicTomModel::drum(int midi) {
  // (Outside the set: moved in by octaves.)
  const int hi = lo_ + int(d_.size()) - 1;
  while (midi < lo_) midi += 12;
  while (midi > hi) midi -= 12;
  return *d_[std::clamp(midi, lo_, hi) - lo_];
}

void MelodicTomModel::resetAir() {
  Tube::resetAir();
  for (auto& d : d_) d->reset();
  last_ = 0;
  side_.clear();
}

void MelodicTomModel::setMute(double x) {
  static const bool kMute = knob("PJ_TOM_MUTE", 1) > 0;
  if (!kMute) return;
  const double d = 1.0 + 3.5 * std::clamp(x, 0.0, 1.0);
  for (auto& drum : d_) drum->damp(d);
}

bool MelodicTomModel::asleep() const {
  for (const auto& d : d_)
    if (!d->asleep()) return false;
  return true;
}

const float* MelodicTomModel::takeSide(int n) {
  sideOut_.assign(n, 0.0f);
  const int have = int(side_.size()), m = std::min(n, have);
  std::copy(side_.end() - m, side_.end(), sideOut_.end() - m);
  side_.clear();
  return sideOut_.data();
}

float MelodicTomModel::sample() {
  static const float g = float(knob("PJ_MTOM_OUT", 1.0 / 8));
  float y = 0, sd = 0;
  for (size_t i = 0; i < d_.size(); ++i) {
    Tom& d = *d_[i];
    if (d.asleep()) continue;
    d.setPitch(bend_);  // (nothing where the head is there already: its own ratio, which a reset puts back to 1)
    const float m = d.sample();
    y += m;
    sd += d.side() + pan_[i] * m;
  }
  last_ = g * y;
  side_.push_back(g * float(outScale()) * sd);
  return finish(last_);
}

MelodicTomPlayer::MelodicTomPlayer(MelodicTomModel& m) : Performer(m), m_(m) {}

void MelodicTomPlayer::setMute(double x) { m_.setMute(x); }

void MelodicTomPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  // Between the middle and halfway out, each stroke a little elsewhere.
  const double r = 0.33 + 0.08 * (rng_.unit() - 0.5), th = -0.6 + 0.5 * (rng_.unit() - 0.5);
  Tom& d = m_.drum(midi);
  d.stick(TomPlayer::stickSpeed(velocity, dyn_) * (1 + 0.04 * (rng_.unit() - 0.5)), r, th);
}

void MelodicTomPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    m_.setBend(std::clamp(bendCents() * roll_, -2400.0, 2400.0));
    m_.process(out + i, m);
  }
  blowing_ = !m_.asleep();
}

void TomPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    tick(m / fs_);
    m_.process(out + i, m);
  }
  blowing_ = !m_.tom().asleep();
}

}  // namespace pajupilli
