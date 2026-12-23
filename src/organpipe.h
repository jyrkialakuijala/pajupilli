// One organ flue pipe (research/church_organ.md §2, §7c-d): an air jet across
// the mouth driving the air column's resonances, which in turn deflect the jet.
//
//   - The jet leaves the flue at a speed set by the foot's wind (v ~
//     sqrt(p)), crosses the mouth in tau (~ cut-up / v: a fraction of the
//     period) and is deflected by the acoustic flow there tau ago; the share
//     of it that goes into the pipe is a tanh of that deflection (it swings
//     in and out over the upper lip), its bias the lip's offset.
//   - The air column as its modes, each a damped rotation (the coupled form,
//     exact in float32 at 48 kHz: §7c): a stopped pipe (Gedackt, Bourdon,
//     Subbass) the odd ones only (its closed end: 1, 3, 5 ... x the
//     fundamental, the upper ones a little off), an open pipe all of them.
//     The jet's flow drives them; their sum is the mouth's acoustic flow.
//   - The pallet opens over a few ms (the key's travel), the foot's pressure
//     rises behind it, the jet's turbulence adds its breath; closed, the
//     wind falls and the column rings out.
//   - The sound: the mouth radiates (the flow's rate of change) and, for an
//     open pipe, its top too.
// float32, one pipe per object; a rank is many.
#pragma once

#include <algorithm>
#include <cmath>
#include <complex>
#include <cstdint>
#include <map>
#include <mutex>
#include <utility>
#include <vector>

#include "knob.h"
#include "rng.h"
#include "vmath.h"

namespace pajupilli {

// tanh by its [7/6] Padé approximant (|error| < 1e-6 within +-4.97, held at
// +-1 beyond): the jet's every sample; libm's tanhf was a quarter of a
// pipe's cost.
inline float fastTanh(float x) {
  if (x > 4.97f) return 1.0f;
  if (x < -4.97f) return -1.0f;
  const float x2 = x * x;
  return x * (135135.0f + x2 * (17325.0f + x2 * (378.0f + x2))) /
         (135135.0f + x2 * (62370.0f + x2 * (3150.0f + 28.0f * x2)));
}

struct PipeVoicing {
  bool stopped = true;      // a stopped pipe: odd modes only
  int maxModes = 12;        // modes kept (below 0.4 fs)
  double q1 = 30;           // the fundamental's Q (radiation and wall losses)
  double qRise = 0.6;       // Q ~ q1 * k^qRise, until the mouth's losses cap it
  double qCap = 120;
  double stretch = -0.0015; // each mode k off k x f by stretch x (k - 1) (end correction)
  // The loop (scanned: research/church_organ.md §8 step 2): the jet's flow
  // drives the modes' real parts, their imaginary parts are the mouth's flow
  // that deflects it, inverted; the jet's travel a quarter period puts the
  // loop's phase on the fundamental (on pitch within ~2 c, before the
  // calibration). A higher gain speaks faster (65 Hz: 214 ms at 16, 344 at 8;
  // 262 Hz: 74 ms; 1 kHz: 24 ms) and a little brighter (the 3rd -20 dB).
  double harmFeed = 1;      // how much of the harmonics' flow the jet hears (it amplifies best near the
                            // fundamental: below 1 they are driven by its flipping alone, not fought by it)
  double chiff = 0;         // the attack's chiff: the first overtone (an open pipe's octave, a stopped
  double chiffTime = 0.03;  // one's twelfth) driven (1 + chiff) x, fading over chiffTime: it leads, then
                            // settles (the recorded pipes' octave 5-10 dB over its steady level at first)
  double chiffFoot = 0;     // 0..1: the chiff's fading clocked by the foot's pressure (1: it fades over chiffTime
                            // once the wind is in the foot, as the jet forms; 0: from the key, as before)
  double chiffVar = 0;      // this pipe's own chiff, x exp(chiffVar u) (u in -1..1, seeded: the voicer's cut-up
                            // and nicking never quite alike pipe to pipe), its time x (1 + chiffVar u / 2)
  double chiffEven = 0;     // 0..1: an open pipe's chiff on its octave driven as if unweighted by the voicer's octave
                            // (openEven: the languid's offset sets the steady octave; the jet's first, unsteady
                            // breaths across the mouth drive the octave as they find it: a flute's chiff too)
  double chiffPress = 0;    // each attack's, x (1 + chiffPress u) (the jet's first breath turbulent), and a pallet
                            // opened faster than the voicing's up to (1 + chiffPress) x
  // The jet's own attack (2026-12-04, PJ_ORGAN_JETCHIFF; all 0: as before, the drawn chiff above).
  //   - The edge tone: the jet striking the upper lip sheds a field (the lip's hydrodynamic dipole) that
  //     deflects the jet at the flue at once and is carried back to the lip with the jet. Alone (no
  //     resonator) that loop flips the jet at its own stage's frequency, Powell's (n + p) / tau: here
  //     edgeRatio v x the pitch (v the jet's speed, 1 voiced), sweeping up as the foot fills, its odd
  //     overtones with it, ringing each mode of the column it passes (the mouth tones: an open pipe's octave
  //     as 3 v passes 2 at two thirds of the speed, a stopped pipe's twelfth as 3 x 2 v passes 3 at half).
  //     Once the column's flow swings the jet hard, the jet is saturated most of each period and the
  //     loop's small gain falls away by itself: no envelope, nothing drawn.
  //     edge: its small-signal loop gain at the voiced speed (> 1: it self-oscillates while the jet is
  //     free; the nicks and a low cut-up voice it down), edgeVar: each pipe's own, x exp(edgeVar u) (its
  //     cut-up and nicks), edgeSlow: the slow jet's gain (below) on it too, edgeDrive: a narrower mouth's
  //     (drive < 1) field x drive^(edgeDrive (1 - driveNorm)), as its flow.
  //   - The slow jet: deflected by the acoustic velocity against its own speed (~ v^-slowGain) and
  //     growing along the cut-up over more of its wavelengths (exp(slowGrow (1 / v - 1))): the loop's
  //     gain while the foot fills, the same at the voiced speed.
  double edge = 0, edgeVar = 0;
  double edgeRatio = 2;
  double edgeSlow = 1;
  double edgeDrive = 0;
  double slowGain = 0, slowGrow = 0;
  double noiseLp = 0;       // the breath's and the puff's low-pass (Hz; 0: none): a pipe behind a wall or a case
  double sympDrive = 0;     // the field at the mouth driving its modes at the start (sympathetic resonance:
  double sympTime = 0.05;   // a partial already in the air builds up faster), fading over sympTime
  double harmLead = 0;      // and, at the attack (the jet slow), up to all of it (0 .. 1)
  double tauFrac = 0.25;    // the jet's travel across the mouth, a share of the period
  double gain = 16.0;       // the jet's deflection per unit mouth flow
  double bias = 0.3;
  double biasFrac = 0;      // and an offset by the jet's swing (its envelope): the languid set against the
                            // swing, the jet in the pipe ~2/3 of each period at 0.5 (the octave ~-6 dB)        // the lip's offset (asymmetry: the even harmonics, the drive)
  double drive = 1.0;
  double driveNorm = 0;     // 1: the jet deflected by the flow / drive (the acoustic velocity across a wider
                            // mouth: its swing then independent of the mouth's width; 0: by the flow)       // the jet's flow into the column
  double noise = 0.01;      // the jet's turbulence (relative)
  double startTurb = 0;     // the toe's turbulence while the foot fills: the pallet's air rushes through the
                            // toe hole (a turbulent orifice jet, its eddies ~1.5 kHz) and the foot's inflow
                            // flickers by +-startTurb (rms, relative) while it fills; at the steady pressure
                            // nothing is left of it (the drop across the toe gone). Each attack's foot rises
                            // its own way, so each press's jet and edge tone start their own way
                            // (PJ_ORGAN_STARTTURB; 0: a smooth rise, no draws)
  double modeTilt = 1.0;    // mode k driven ~ k^-modeTilt (the jet's spectrum)
  double jetRad = 0.02;     // the jet's own flow radiated at the mouth (its asymmetric swing: the even
                            // harmonics), low-passed (4 poles) at jetLp x the pitch (0: not: its saturated,
                            // square-ish edge then radiates every harmonic, a buzz)
  double jetLp = 0;
  double breath = 0;        // the jet's turbulence radiated (a soft hiss above ~1 kHz), ~ its speed
  double puff = 0;          // the onset's puff: the wind rushing through the opening pallet and the jet
  double puffTime = 0.06;   // turbulent until the tone locks (its level, its decay in s)
  double puffHz = 0;        // the puff's low-pass corner (Hz; 0: ~3.06 kHz, a one-pole of 0.33 at the output's rate)
  // A chimney (Rohrflöte, Rohrgedackt): the stopper's tube half-opens the
  // top, so the even modes speak too (weakly: evenLevel x their weight), and
  // its own resonance lifts the harmonics around chimneyK (by chimneyBoost x,
  // over +-chimneyWidth harmonics).
  double evenLevel = 0;
  double openEven = 1;      // (x (2 / k)^evenTilt: mostly the octave)
  double evenTilt = 0;      // an open pipe's even modes' drive (the voicer's octave: languid, ears, nicking)
  double chimneyK = 5, chimneyBoost = 0, chimneyWidth = 1.5;
  // The chimney as a tube (2026-12-04, PJ_ROHR_TUBE; 0: the drawn lift above): a stopped body with an
  // open tube through its stopper, chimneyDia x the body's diameter, its length set by the voicer so that
  // one of the pipe's resonances falls on harmonic chimneyK. The body and the chimney as two lossless
  // lines (the body's mouth end open, the chimney's top open): their resonances, each one's share of the
  // mouth's admittance (its modal mass there against a plain stopped pipe's), its flow out of the chimney's
  // top, and that top's radiation loss (the body's diameter: bodyDia x the pitch's wavelength) from the
  // lines (chimneyModes below). The column's modes are then those: inharmonic, the chimney's inertance
  // raising the fundamental more than the upper ones; the one on chimneyK stands out, its neighbours
  // detuned and weaker; the even harmonics no longer at an antiresonance. The chimney's top radiates.
  double chimneyDia = 0;    // (0: no tube)
  bool chimneyTop = true;   // its top radiating (a source of its own)
  double bodyDia = 0.03;    // the body's diameter over the speaking wavelength (its radiation at the chimney)
  double rollK = 0;        // and ~ exp(-((k - 1) / rollK)^2) on top (0: none): the upper harmonics'
                            // steep fall (a real Bourdon: the 5th ~-40, the 7th ~-60, the 9th ~-70 dB)
  double windTau = 0;       // the jet's travel lengthened further by a sagging chest, (1 + windTau (1 - wind)):
                            // its disturbances' convection (~0.4-0.5 its speed) and its profile thickening
                            // at lower pressure; the foot's own rise at the attack unchanged
  // A frein harmonique (a string's beard, roller or cross-bar before its
  // mouth): the mouth's acoustic flow squeezed past it loses energy there, a
  // resistance at the column's open end, adding the same bandwidth (Hz) to
  // every mode: the fundamental's Q falls most, so it rings up (speaks) in
  // ~1 / (pi (f / q1 + freinHz)) instead of its narrow pipe's q1 / (pi f).
  double freinHz = 0;
  double valve = 0.024;     // the pallet's opening (s)
  double footRise = 0.006;  // the foot's pressure rising behind it (s)
  double release = 0.03;   // the wind falling when it closes (s)
};

// A chimney pipe's resonator (PipeVoicing::chimneyDia): a stopped body of length L (its mouth's end
// open) and a chimney of area sigma x the body's, its effective length rho L (its ends' corrections in),
// open at its top. With the body's phase th = k L, the mouth sees
//   Z = j Zb (T + tan th) / (1 - T tan th),  T = tan(rho th) / sigma,
// zero (a resonance of the flue) where sigma sin th cos(rho th) + cos th sin(rho th) = 0. Each resonance's
// share of the mouth's admittance against a plain stopped pipe's (its modal mass, 1 / dX/dth there):
//   P = cos^2(rho th) / (cos^2(rho th) + (rho / sigma) cos^2 th),
// its flow out of the chimney's top over the mouth's: cos th cos(rho th) - sigma sin th sin(rho th).
// The chimney's length found so that a resonance lies on harmonic n of the fundamental (the strongest
// such, P largest). Per (sigma, n, modes) once: every key of a rank alike in these shares.
struct ChimneyModes {
  double rho = 0, th1 = 0;                 // the chimney's length over the body's; the fundamental's th
  std::vector<double> r, P, top;           // each resonance: its frequency over the fundamental, share, top
};
inline std::vector<double> chimneyRoots(double rho, double sigma, double thMax) {
  auto F = [&](double th) { return sigma * std::sin(th) * std::cos(rho * th) + std::cos(th) * std::sin(rho * th); };
  std::vector<double> out;
  const double h = 0.004;
  double a = 0.05, fa = F(a);
  for (double b = a + h; b < thMax; b += h) {
    const double fb = F(b);
    if ((fa < 0) != (fb < 0)) {
      double lo = a, hi = b, flo = fa;
      for (int it = 0; it < 50; ++it) {
        const double m = 0.5 * (lo + hi), fm = F(m);
        if ((fm < 0) == (flo < 0)) { lo = m; flo = fm; } else { hi = m; }
      }
      out.push_back(0.5 * (lo + hi));
    }
    a = b;
    fa = fb;
  }
  return out;
}
inline ChimneyModes chimneyModesFor(double sigma, double kChimney, int count) {
  ChimneyModes c;
  // (the chimney's own half-wave at kChimney x the fundamental, the fundamental itself moved by it)
  double th1 = M_PI / 2, rho = 0;
  for (int it = 0; it < 40; ++it) {
    rho = M_PI / (kChimney * th1);
    const std::vector<double> r = chimneyRoots(rho, sigma, 3.2);
    if (r.empty()) break;
    th1 = r[0];
  }
  c.rho = rho;
  c.th1 = th1;
  for (double th : chimneyRoots(rho, sigma, th1 * (2.0 * count + 3))) {
    const double cr = std::cos(rho * th), cb = std::cos(th);
    c.r.push_back(th / th1);
    c.P.push_back(cr * cr / (cr * cr + rho / sigma * cb * cb));
    c.top.push_back(cb * cr - sigma * std::sin(th) * std::sin(rho * th));
  }
  return c;
}
inline const ChimneyModes& chimneyModes(double dia, double n, int count) {
  static std::mutex mu;
  static std::map<std::pair<std::pair<double, double>, int>, ChimneyModes> cache;
  std::lock_guard<std::mutex> lock(mu);
  const auto key = std::make_pair(std::make_pair(dia, n), count);
  auto it = cache.find(key);
  if (it != cache.end()) return it->second;
  const double sigma = dia * dia;
  // (the chimney's own resonance just below harmonic n: scanned, the crossing of a resonance with n bisected)
  double bestK = n, bestP = -1;
  auto near = [&](double K, double& P) {  // (the resonance nearest n: its offset from n)
    const ChimneyModes m = chimneyModesFor(sigma, K, count);
    double off = 1e9;
    for (size_t i = 1; i < m.r.size(); ++i)
      if (std::fabs(m.r[i] - n) < std::fabs(off)) { off = m.r[i] - n; P = m.P[i]; }
    return off;
  };
  double Pa = 0, prevK = n - 1.0, prev = near(prevK, Pa);
  for (double K = n - 1.0 + 0.02; K <= n + 0.5; K += 0.02) {
    double P = 0;
    const double off = near(K, P);
    if (std::fabs(off) < 0.25 && std::fabs(prev) < 0.25 && (off < 0) != (prev < 0)) {
      double lo = prevK, hi = K, flo = prev, Pm = P;
      for (int it = 0; it < 40; ++it) {
        const double m = 0.5 * (lo + hi), fm = near(m, Pm);
        if ((fm < 0) == (flo < 0)) { lo = m; flo = fm; } else { hi = m; }
      }
      if (Pm > bestP) { bestP = Pm; bestK = 0.5 * (lo + hi); }
    }
    prevK = K;
    prev = off;
  }
  return cache[key] = chimneyModesFor(sigma, bestK, count);
}

class FluePipe {
 public:
  // os: the pipe run at fs = os x the output's rate (the smallest pipes, src/organ.cc).
  void setup(double fs, double hz, const PipeVoicing& v, uint64_t seed, int os = 1) {
    fs_ = fs;
    // (its breath's and puff's filters and noise as at the output's rate, whatever its own: the same corners in
    // Hz, the same noise per Hz, the differencing's slope; PJ_ORGAN_OSNOISE=0: the per-sample coefficients as
    // before 2026-12-04, which put a 2x pipe's breath and puff an octave higher than its neighbours', a 4x two,
    // and 3-6 dB softer)
    static const bool kOsNoise = knob("PJ_ORGAN_OSNOISE", 1) != 0;
    // (how slow the jet may go, for the loop's delay. At the attack its floor is the speech's
    // own (0.35: the slow jet the chiff lives in). At the release the loop must not follow
    // the slowing jet down (its delay grows and the loop glides down a quarter-tone and more
    // over the pallet's fall, at a level still heard): there the floor is graded by pitch
    // (the same delay error is four times the cents at a 2' pipe's pitch), 0.85 two octaves
    // over C6. PJ_JET_VMIN over both.)
    static const double kVMinKnob = knob("PJ_JET_VMIN", 0);
    static const double kTauMinKnob = knob("PJ_JET_TAUMIN", 0);
    vMin_ = float(kVMinKnob > 0 ? kVMinKnob : 0.35);
    tauMin_ = float(kTauMinKnob > 0 ? kTauMinKnob : (kVMinKnob > 0 ? kVMinKnob : 0.35));
    closeVMin_ = float(kVMinKnob > 0 ? kVMinKnob : 0.35 + 0.5 * std::clamp(std::log2(hz / 1046.0) / 2.0, 0.0, 1.0));
    // (a small pipe's own answer to its pallet: its foot is short and its toe hole small, so
    // its wind is up well before a big pipe's on the same pallet (the pallet itself, shared
    // with the reeds on the key, keeps its 24 ms). The scale grades with the square root of
    // the pitch ratio over C6, times PJ_SMALL_PALLET (1 = the plain grading).)
    static const double kSmallPallet = knob("PJ_SMALL_PALLET", 0.8);
    palletScale_ = hz > 1046 ? float(std::min(1.0, kSmallPallet * std::sqrt(1046.0 / hz))) : 1.0f;
    const double r = kOsNoise ? std::max(1, os) : 1.0;
    breathA_ = float(1 - std::pow(1 - 0.41, 1 / r));
    puffA_ = float(1 - std::pow(v.puffHz > 0 ? std::exp(-2 * M_PI * v.puffHz * std::max(1, os) / fs) : 1 - 0.33, 1 / r));
    toeA_ = float(1 - std::exp(-2 * M_PI * 1500.0 / fs));
    toeG_ = float(std::sqrt(3.0 * (2 - toeA_) / toeA_));  // (a one-pole's uniform noise to unit rms)
    noiseG_ = float(std::sqrt(r));
    diffG_ = float(r);
    v_ = v;
    hz_ = hz;
    rng_.reseed(seed);
    if (v_.chiffVar > 0) {  // (drawn only when asked: the other pipes' noise streams as they were)
      const double u = rng_.uniform(), u2 = rng_.uniform();
      v_.chiff *= std::exp(v_.chiffVar * u);
      v_.chiffTime *= 1 + 0.5 * v_.chiffVar * u2;
    }
    if (v_.edge > 0 && v_.edgeVar > 0) v_.edge *= std::exp(v_.edgeVar * rng_.uniform());  // (its cut-up and nicks)
    // (PJ_ORGAN_NOISE_SKIP n: its noise drawn n steps further along its own stream, its build as it was: two
    // renders differing only in their air, whose difference is the air alone (tools/test.py organ_air_speech))
    static const long kSkip = long(knob("PJ_ORGAN_NOISE_SKIP", 0));
    for (long i = 0; i < kSkip; ++i) rng_.next();
    slow_ = v_.slowGain != 0 || v_.slowGrow != 0;
    gsV_ = -1;
    gs_ = 1;
    k_.clear();
    kr_.clear();
    tube_ = v.chimneyDia > 0;
    if (tube_) {  // (a chimney's tube: its resonances from the lines, src: chimneyModes)
      const ChimneyModes& cm = chimneyModes(v.chimneyDia, v.chimneyK, v.maxModes);
      const double aOverL = M_PI * v.bodyDia / cm.th1;  // (the body's radius over its length)
      pw_.clear();
      qRad_.clear();
      topK_.clear();
      for (size_t i = 0; i < cm.r.size() && int(k_.size()) < v.maxModes; ++i) {
        const double rm = cm.r[i], f = hz * rm * (1 + v.stretch * (rm - 1));
        if (f > 0.4 * fs) break;
        k_.push_back(int(std::lround(rm)));
        kr_.push_back(rm);
        pw_.push_back(cm.P[i] / cm.P[0]);  // (the fundamental's drive as a plain pipe's: the regulation's level)
        qRad_.push_back(rm * cm.th1 * aOverL * aOverL * cm.top[i] * cm.top[i] * cm.P[i] / 2);
        topK_.push_back(float(-cm.top[i]));
      }
      topRise_ = (1 + cm.rho) * cm.th1 * 343 / (2 * M_PI * hz);
    } else {
      for (int k = 1; int(k_.size()) < v.maxModes; k += v.stopped && v.evenLevel <= 0 ? 2 : 1) {
        const double f = hz * k * (1 + v.stretch * (k - 1));
        if (f > 0.4 * fs) break;
        k_.push_back(k);
      }
      topRise_ = 0.95 * 343 / (2 * hz);
    }
    const int n = int(k_.size());
    re_.assign(n, 0.0f);
    im_.assign(n, 0.0f);
    c_.resize(n);
    s_.resize(n);
    in_.resize(n);
    // An open pipe's top: mode k's flow out of it against the mouth's, in
    // phase for the odd modes (both ends breathe out together: the pressure
    // antinode in the middle), opposite for the even ones.
    top_.resize(n);
    for (int i = 0; i < n; ++i) top_[i] = tube_ ? (v.chimneyTop ? topK_[i] : 0.0f) : v.stopped ? 0.0f : (k_[i] % 2 ? 1.0f : -1.0f);
    ratio_ = 1;
    tune(1.0);
    // The jet's delay line: the mouth flow's history. Long enough for the
    // longest delay asked of it: the slow jet's tau / 0.35 with the foot nearly
    // empty, x (1 + windTau) under a wind sagged to nothing, the pitch tuned
    // down to x0.9 (PJ_ORGAN_JETLINE=0: 2.5 tau as before 2026-12-04; then the
    // delay outgrew the line under ~13 % of the chest's pressure, at the
    // release's tail and the attack's first ms, and read a few samples back:
    // the Principal's C2..C4 swung ~50 c in its release, its tail sharp)
    jetLine_ = knob("PJ_ORGAN_JETLINE", 1) != 0;
    const double longest = jetLine_ ? v.tauFrac * fs / hz / 0.35 * (1 + std::max(0.0, v.windTau)) / 0.9 : v.tauFrac * fs / hz * 2.5;
    int len = 1;
    while (len < int(longest) + 8) len <<= 1;
    hist_.assign(len, 0.0f);
    if (v_.edge > 0) eh_.assign(len, 0.0f);
    mask_ = len - 1;
    w_ = 0;
  }
  // The speaking pitch's ratio to the design (a calibration's correction, a
  // just tuning's retune, the temperature): every mode turned by it.
  void tune(double ratio) {
    ratio_ = ratio;
    for (size_t i = 0; i < k_.size() && tube_; ++i) {  // (a chimney's tube: its own resonances)
      const double k = kr_[i], f = hz_ * ratio * k * (1 + v_.stretch * (k - 1));
      const double q0 = std::min(v_.qCap, v_.q1 * fastPow(k, v_.qRise));
      const double q = 1 / (1 / q0 + v_.freinHz / f + qRad_[i]), qOpen = 1 / (1 / q0 + v_.freinHz / f);
      const double r = std::exp(-M_PI * f / (q * fs_)), w = 2 * M_PI * f / fs_;
      c_[i] = float(r * std::cos(w));
      s_[i] = float(r * std::sin(w));
      const double roll = v_.rollK > 0 ? std::exp(-((k - 1) / v_.rollK) * ((k - 1) / v_.rollK)) : 1.0;
      // (the jet's spectrum at its frequency, its share of the mouth's admittance, the chimney's radiation
      // lowering its peak as its Q)
      in_[i] = float((1 - r) * fastPow(k, -v_.modeTilt) * roll * pw_[i] * q / qOpen);
    }
    for (size_t i = 0; i < k_.size() && !tube_; ++i) {
      const int k = k_[i];
      const double f = hz_ * ratio * k * (1 + v_.stretch * (k - 1));
      const double q0 = std::min(v_.qCap, v_.q1 * fastPow(double(k), v_.qRise));
      const double q = 1 / (1 / q0 + v_.freinHz / f);
      const double r = std::exp(-M_PI * f / (q * fs_)), w = 2 * M_PI * f / fs_;
      c_[i] = float(r * std::cos(w));
      s_[i] = float(r * std::sin(w));
      const double roll = v_.rollK > 0 ? std::exp(-((k - 1) / v_.rollK) * ((k - 1) / v_.rollK)) : 1.0;
      const double even = k % 2 ? 1.0 : v_.stopped ? v_.evenLevel : v_.openEven * fastPow(2.0 / k, v_.evenTilt);
      const double cz = (k - v_.chimneyK) / v_.chimneyWidth;
      const double chimney = 1 + v_.chimneyBoost * std::exp(-cz * cz);
      in_[i] = float((1 - r) * fastPow(double(k), -v_.modeTilt) * roll * even * chimney);  // (each mode's resonance gain ~ its weight)
      if (i == 1) chiffScale_ = v_.chiffEven > 0 && even > 0 ? float(fastPow(1 / even, v_.chiffEven)) : 1.0f;
    }
    tau_ = v_.tauFrac * fs_ / (hz_ * ratio);
    uScale_ = float(fastPow(std::max(v_.drive, 1e-3), -v_.driveNorm));
    if (v_.edge > 0) {  // (in the mouth flow's units: its loop gain edge at the voiced speed, the jet unsaturated)
      const double sech2 = 1 - std::tanh(v_.bias) * std::tanh(v_.bias);
      // (the lip's field ~ the jet's flow, heard at the flue as the mouth's flow is: a narrower mouth's
      // (drive < 1, the treble's) x its drive as the acoustic deflection scales with it; edgeDrive 0: not)
      edgeC_ = float(-v_.edge / sech2 * fastPow(std::clamp(v_.drive, 1e-3, 1.0), v_.edgeDrive * (1 - v_.driveNorm)));
      edgeT_ = float(fs_ / (hz_ * ratio) / (2 * v_.edgeRatio));
      edgeA_ = float(1 - std::exp(-2 * M_PI * 0.25 * hz_ * ratio / fs_));  // (its mean followed below a quarter of the pitch)
    }
    const double per = fs_ / (hz_ * ratio);
    swingUp_ = float(1 - std::exp(-1 / (0.5 * per)));
    swingDown_ = float(1 - std::exp(-1 / (4 * per)));
    puffDecay_ = float(std::exp(-1 / (v_.puffTime * fs_)));
    chiffDecay_ = float(std::exp(-1 / (v_.chiffTime * fs_)));
    sympDecay_ = float(std::exp(-1 / (v_.sympTime * fs_)));
    noiseA_ = v_.noiseLp > 0 ? float(1 - std::exp(-2 * M_PI * v_.noiseLp / fs_)) : 1.0f;
    jetA_ = v_.jetLp > 0 ? float(1 - std::exp(-2 * M_PI * std::min(v_.jetLp * hz_ * ratio, 0.4 * fs_) / fs_)) : 1.0f;
  }
  double ratio() const { return ratio_; }
  // secs > 0: this opening's or closing's own time (a slider drawn under a
  // held key: slower than the pallet).
  void open(double secs = 0) {
    if (!on_) {
      // (the attack's puff and chiff as far as the pallet had closed: a key
      // struck again 5 ms after its release finds its pipe still speaking, and
      // re-articulates it a little, not with a fresh attack: else every
      // repeated note pinged)
      // A pallet opened slower (a softer finger) gentler still: the puff and
      // the chiff ~ the square root of its speed against the voicing's.
      const float soft = secs > v_.valve ? float(std::clamp(std::sqrt(v_.valve / secs), 0.35, 1.0)) : 1.0f;
      const float closed = 1 - std::clamp(valvePos_, 0.0f, 1.0f);
      puffEnv_ = std::max(puffEnv_, closed * soft);
      float press = soft;
      if (v_.chiffPress > 0) {  // (a quicker pallet a little more; each breath its own)
        if (secs > 0 && secs < v_.valve) press = float(std::min(std::sqrt(v_.valve / secs), 1 + v_.chiffPress));
        press *= float(1 + v_.chiffPress * rng_.uniform());
      }
      // (a jet still flowing barely re-forms: a small pipe's chiff, clocked by
      // its foot, ~ the square of how far the pallet had closed; else a key
      // struck again at once found its pipe speaking and boosted its octave
      // at full strength, more than a fresh attack's)
      chiffEnv_ = std::max(chiffEnv_, float(fastPow(closed, 1 + v_.chiffFoot)) * press);
      sympEnv_ = std::max(sympEnv_, closed);
    }
    on_ = true;
    awake_ = true;
    moveTime_ = (secs > 0 ? secs : v_.valve) * palletScale_;
  }
  void close(double secs = 0) {
    on_ = false;
    moveTime_ = (secs > 0 ? secs : v_.release) * palletScale_;  // (as at the open: else the pitch glides down a quarter-tone and more over the pallet's 30 ms while the tail is still loud)
  }
  bool awake() const { return awake_; }
  // One sample: the wind's pressure at the chest (1 = the voicing's), the
  // room's pressure at the mouth (acting on the jet), out: the sound at 1 m.
  float sample(float wind, float room = 0) {
    if (!awake_) return 0;
    // The pallet and the foot: the key opens the valve over valve s; the
    // foot's pressure follows it (footRise); closed, it falls (release).
    valvePos_ += float(((on_ ? 1.0 : 0.0) - valvePos_) / (moveTime_ * fs_));
    valvePos_ = std::clamp(valvePos_, 0.0f, 1.0f);
    if (v_.startTurb > 0 && valvePos_ * wind > foot_) {  // (filling: the toe's eddies, normalised to unit rms)
      toeLp_ += toeA_ * (rng_.uniform() - toeLp_);
      foot_ += float((valvePos_ * wind - foot_) / (v_.footRise * fs_)) * std::max(1 + float(v_.startTurb) * toeLp_ * toeG_, 0.0f);
    } else {
      foot_ += float((valvePos_ * wind - foot_) / (v_.footRise * fs_));
    }
    const float p = std::max(foot_, 0.0f);
    const float v = std::sqrt(p);  // the jet's speed
    // The mouth flow tau ago (tau ~ 1 / v: a slower jet takes longer: the
    // pipe goes flat as the wind sags); linear interpolation.
    const float tau = float(tau_) / std::max(v, on_ ? tauMin_ : closeVMin_) * (1 + float(v_.windTau) * (1 - wind));  // the loop's pitch floor: the speech (gain, edge) keeps its own slow jet below
    float u;
    if (jetLine_) {  // (never past the line's end; the fraction from tau itself, not from the read position:
                     // the same in a line of any length)
      const float t = std::min(tau, float(mask_ - 1));
      const int ti = int(t);
      const float fr = t - float(ti);
      u = hist_[(w_ - ti - 1) & mask_] * fr + hist_[(w_ - ti) & mask_] * (1 - fr);
    } else {
      float rp = float(w_) - tau;
      while (rp < 0) rp += float(mask_ + 1);
      const int i0 = int(rp) & mask_, i1 = (i0 + 1) & mask_;
      const float a = rp - std::floor(rp);
      u = hist_[i0] * (1 - a) + hist_[i1] * a;
    }
    // The jet: its deflection by the flow (and the room's pressure there),
    // its turbulence; the share that enters the pipe.
    float white, hiss;  // (two independent noises from one step: the jet's, the radiated)
    rng_.pair(white, hiss);
    white *= noiseG_;
    hiss *= noiseG_;
    const float n = float(v_.noise) * white;
    float x = float(v_.gain) * (u * uScale_ + 0.05f * room);
    if (slow_) {  // (the slow jet's receptivity and growth: recomputed as its speed moves)
      const float vs = std::max(v, vMin_);
      if (std::fabs(vs - gsV_) > 2e-4f) {
        gsV_ = vs;
        gs_ = float(std::exp(-v_.slowGain * std::log(double(vs)) + v_.slowGrow * (1 / double(vs) - 1)));
      }
      x *= gs_;
    }
    if (edgeC_ != 0) {  // (the lip's field from the jet's swing a travel ago, at the flue at once)
      const float t = std::min(edgeT_ / std::max(v, vMin_), float(mask_ - 1));
      const int ti = int(t);
      const float fr = t - float(ti);
      const float e = eh_[(w_ - ti - 1) & mask_] * fr + eh_[(w_ - ti) & mask_] * (1 - fr);
      x += edgeC_ * e * (v_.edgeSlow > 0 ? gs_ : 1.0f);
    }
    const float ax = std::fabs(x);
    swing_ += (ax > swing_ ? swingUp_ : swingDown_) * (ax - swing_);  // (its peak: up in ~1/2 period, down in ~4)
    const float j = fastTanh(x + float(v_.bias) + float(v_.biasFrac) * swing_ + n);
    if (edgeC_ != 0) {
      jm_ += edgeA_ * (j - jm_);
      eh_[w_] = j - jm_;
    }
    const float d = -float(v_.drive) * v * j;
    lastD_ = d;
    float mouth = 0, top = 0;
    const int K = int(k_.size());
    // (sympathetic resonance at the start: the field at the mouth drives the
    // column's modes, each resonator taking what matches it, fading as the
    // jet takes over; continuous: nothing set, nothing to click)
    float sym = 0;
    if (sympEnv_ > 1e-4f) {
      sym = float(v_.sympDrive) * sympEnv_ * room;
      sympEnv_ *= sympDecay_;
    }
    if (chiffEnv_ > 1e-4f) {  // (the chiff: mode 1 of the list is the first overtone)
      chiffBoost_ = 1 + float(v_.chiff) * chiffScale_ * chiffEnv_;
      if (v_.chiffFoot > 0)  // (clocked by the foot's pressure: the jet's forming, not the key's fall)
        chiffEnv_ *= 1 - (1 - chiffDecay_) * (1 - float(v_.chiffFoot) + float(v_.chiffFoot) * std::min(p, 1.0f));
      else
        chiffEnv_ *= chiffDecay_;
    } else {
      chiffBoost_ = 1;
    }
    for (int i = 0; i < K; ++i) {
      const float drive = i == 1 ? in_[i] * chiffBoost_ : in_[i];
      const float r = c_[i] * re_[i] - s_[i] * im_[i] + drive * d + (1 - c_[i]) * sym, im = s_[i] * re_[i] + c_[i] * im_[i];
      re_[i] = r;
      im_[i] = im;
      mouth += im;
      top += top_[i] * im;
    }
    // (the top's sound: its flow's rate of change, as the mouth's)
    topOut_ = (top - prevTop_) * float(fs_) * 1e-3f;
    prevTop_ = top;
    // (the jet hears the harmonics more while it is slow, its foot filling: a
    // slow jet's instability amplifies the shorter wavelengths; with
    // harmLead, the octave can speak first, as a principal's does)
    const float hf = float(v_.harmFeed) + float(1 - v_.harmFeed) * float(v_.harmLead) * std::clamp((0.9f - v) * 2.5f, 0.0f, 1.0f);
    hist_[w_] = im_[0] + hf * (mouth - im_[0]);
    w_ = (w_ + 1) & mask_;
    // The mouth radiates the flow's rate of change (a small source); the
    // jet's own flow adds its breath and its edge tone a little.
    jl1_ += jetA_ * (d - jl1_);
    jl2_ += jetA_ * (jl1_ - jl2_);
    jl3_ += jetA_ * (jl2_ - jl3_);
    jl4_ += jetA_ * (jl3_ - jl4_);
    // (differenced, then low-passed twice at ~4 kHz: a hiss around 1-5 kHz,
    // not a fizz rising to the Nyquist: the recorded Bourdon has its energy
    // above 8 kHz ~60 dB down)
    bl1_ += breathA_ * ((hiss - prevHiss_) * diffG_ - bl1_);
    bl2_ += breathA_ * (bl1_ - bl2_);
    const float b = float(v_.breath) * v * bl2_;
    prevHiss_ = hiss;
    // The puff: the same turbulence, broader (low-passed at ~3 kHz, not
    // differenced), fading as the tone takes over.
    puffLp_ += puffA_ * (hiss - puffLp_);
    const float pf = float(v_.puff) * puffEnv_ * v * puffLp_;
    puffEnv_ *= puffDecay_;
    float noise = b + pf;
    puffOut_ = pf;
    if (noiseA_ < 1) {  // (behind a wall: its breath and puff dark)
      nl1_ += noiseA_ * (noise - nl1_);
      nl2_ += noiseA_ * (nl1_ - nl2_);
      noise = nl2_;
      pl1_ += noiseA_ * (pf - pl1_);  // (the puff's own share of that)
      pl2_ += noiseA_ * (pl1_ - pl2_);
      puffOut_ = pl2_;
    }
    const float y = (mouth - prev_) * float(fs_) * 1e-3f + float(v_.jetRad) * (jl4_ - prevD_) * float(fs_) * 1e-3f + noise;
    prev_ = mouth;
    prevD_ = jl4_;
    // Asleep when closed and quiet.
    if (!on_ && p < 1e-5f && std::fabs(mouth) < 1e-6f) {
      if (++quiet_ > int(0.05 * fs_)) { awake_ = false; reset(); }
    } else {
      quiet_ = 0;
    }
    return y;
  }
  float puffOut() const { return puffOut_; }  // (the last sample's puff, within its output)
  void reset() {
    puffOut_ = pl1_ = pl2_ = 0;
    std::fill(re_.begin(), re_.end(), 0.0f);
    std::fill(im_.begin(), im_.end(), 0.0f);
    std::fill(hist_.begin(), hist_.end(), 0.0f);
    std::fill(eh_.begin(), eh_.end(), 0.0f);
    valvePos_ = foot_ = prev_ = prevD_ = jl1_ = jl2_ = jl3_ = jl4_ = prevHiss_ = puffLp_ = puffEnv_ = bl1_ = bl2_ = prevTop_ = topOut_ = swing_ = chiffEnv_ = sympEnv_ = nl1_ = nl2_ = 0;
    jm_ = toeLp_ = 0;
  }
  double hz() const { return hz_; }
  static double im0of(const std::vector<std::complex<double>>& m) { return m.empty() ? 0 : m[0].imag(); }
  double harmFeedOf(double mouth, const std::vector<std::complex<double>>& m) const {
    return float(v_.harmFeed) * (mouth - im0of(m));
  }
  // Its modes' frequencies now (Hz), and a head start: each mode set
  // vibrating as the field at the mouth already drives it there (field[i]:
  // the field's complex amplitude at mode i's frequency, its phase now), a
  // resonator's gathered response (the drive's amplitude x gain, lagging it a
  // quarter turn), before its own wind arrives.
  double modeHz(int i) const { return tube_ ? hz_ * ratio_ * kr_[i] * (1 + v_.stretch * (kr_[i] - 1)) : hz_ * ratio_ * k_[i] * (1 + v_.stretch * (k_[i] - 1)); }
  void preExcite(const std::complex<double>* field, double gain) {
    std::vector<std::complex<double>> z(k_.size());
    for (size_t i = 0; i < k_.size(); ++i) {
      z[i] = gain * field[i] * std::complex<double>(0, -1);
      re_[i] = float(z[i].real());
      im_[i] = float(z[i].imag());
    }
    // As if it had been vibrating so all along: its flows' last values (else
    // the sound, their rate of change, jumped: a click on every note that
    // found its partials in the air), the jet's memory of the mouth's flow
    // (the modes' recent past, each turned back by its own frequency).
    float mouth = 0, top = 0;
    for (size_t i = 0; i < k_.size(); ++i) {
      mouth += im_[i];
      top += top_[i] * im_[i];
    }
    prev_ = mouth;
    prevTop_ = top;
    const int n = mask_ + 1;
    std::vector<std::complex<double>> back(k_.size()), step(k_.size());
    for (size_t i = 0; i < k_.size(); ++i) {
      step[i] = std::complex<double>(c_[i], -s_[i]) / std::norm(std::complex<double>(c_[i], s_[i]));  // (one sample back)
      back[i] = z[i];
    }
    for (int t = 1; t <= n; ++t) {
      double u = 0;
      for (size_t i = 0; i < k_.size(); ++i) {
        back[i] *= step[i];
        u += back[i].imag();
      }
      hist_[(w_ - t + n) & mask_] = float(im0of(back) + harmFeedOf(u, back));
    }
  }
  // An open pipe's top: its sound this sample (0 for a stopped pipe), at
  // the top of its body, ~ half a wavelength above the mouth.
  float top() const { return topOut_; }
  float foot() const { return foot_; }  // its foot's pressure (relative to the chest's working pressure)
  bool openPipe() const { return !v_.stopped || (tube_ && v_.chimneyTop); }  // (a top that radiates: an open pipe's, a chimney's)
  double topRise() const { return topRise_; }  // (that top's height over the mouth, m)
  bool tube() const { return tube_; }
  float lastD() const { return lastD_; }  // (diagnostics: the jet flow)
  float modeAmp(int i) const { return std::hypot(re_[i], im_[i]); }
  int modeK(int i) const { return k_[i]; }
  int modes() const { return int(k_.size()); }

 private:
  double fs_ = 48000, hz_ = 440, tau_ = 0, ratio_ = 1;
  PipeVoicing v_;
  std::vector<int> k_;
  std::vector<double> kr_, pw_, qRad_;  // (a chimney's tube: each resonance's frequency ratio, share, radiation 1 / Q)
  std::vector<float> topK_;
  bool tube_ = false;
  double topRise_ = 0;
  std::vector<float> re_, im_, c_, s_, in_, hist_, top_;
  int mask_ = 0, w_ = 0, quiet_ = 0;
  float valvePos_ = 0, foot_ = 0, prev_ = 0, prevD_ = 0, jl1_ = 0, jl2_ = 0, jl3_ = 0, jl4_ = 0, prevHiss_ = 0, jetA_ = 1, puffLp_ = 0, puffEnv_ = 0, puffDecay_ = 0, bl1_ = 0, bl2_ = 0, prevTop_ = 0, topOut_ = 0, swing_ = 0;
  float puffOut_ = 0, pl1_ = 0, pl2_ = 0;
  bool on_ = false, awake_ = false, jetLine_ = true;
  Rng rng_;
  float chiffEnv_ = 0, chiffDecay_ = 0, chiffBoost_ = 1, chiffScale_ = 1, sympEnv_ = 0, sympDecay_ = 0;
  float noiseA_ = 1, nl1_ = 0, nl2_ = 0;
  float breathA_ = 0.41f, puffA_ = 0.33f, noiseG_ = 1, diffG_ = 1, toeA_ = 0.18f, toeG_ = 1, toeLp_ = 0;
  double moveTime_ = 0.012;
  float lastD_ = 0, uScale_ = 1, swingUp_ = 0.01f, swingDown_ = 0.0003f, vMin_ = 0.35f, tauMin_ = 0.35f, closeVMin_ = 0.35f, palletScale_ = 1;
  float edgeC_ = 0, edgeA_ = 0, edgeT_ = 0, jm_ = 0, gsV_ = -1, gs_ = 1;  // (the edge tone; the slow jet's gain)
  std::vector<float> eh_;  // (the jet's swing at the lip, its history)
  bool slow_ = false;
};

}  // namespace pajupilli
