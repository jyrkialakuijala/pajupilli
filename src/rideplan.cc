#include "rideplan.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <set>

#include "drumcal_data.h"
#include "knob.h"
#include "rng.h"

namespace pajupilli {

namespace {
// The swing ratio by the tempo, an S-curve (logistic): near `top` at slow tempi, through the
// triplet's 2.0 at medium ones, towards straight at fast ones; the short note at least 100 ms.
double swingCurve(double bpm, double top, double mid, double steep) {
  static const double kScale = knob("PJ_SWING", 1.0);
  double r = 1 + (top - 1) / (1 + std::exp(steep * (bpm - mid)));
  r = 1 + (r - 1) * kScale;
  const double beat = 60 / std::max(20.0, bpm);
  return std::clamp(r, 1.0, std::max(1.0, beat / 0.1 - 1));
}
}  // namespace

double drummerSwing(double bpm) {
  static const double kTop = knob("PJ_SWING_TOP", 2.6), kMid = knob("PJ_SWING_MID", 175), kSteep = knob("PJ_SWING_STEEP", 0.025);
  return swingCurve(bpm, kTop, kMid, kSteep);
}

double partSwing(double bpm) {
  static const double kTop = knob("PJ_SWING_SOLO_TOP", 2.0), kMid = knob("PJ_SWING_SOLO_MID", 130);
  return swingCurve(bpm, kTop, kMid, 0.025);
}

namespace {
// A keyboard's two hands: the low (comping) ceiling, the high (melody) one, the split key and its
// steepness (per key).
struct KeysSwing { double low, high, split, width; };
const KeysSwing* keysSwing(int program) {
  static const KeysSwing kPiano = {2.40, 1.75, 60, 0.25}, kOrgan = {2.50, 1.60, 58, 0.35},
                         kVibes = {2.30, 1.70, 62, 0.22}, kCelesta = {2.00, 1.45, 60, 0.30};
  if (program >= 0 && program <= 7) return &kPiano;  // (the pianos, electric ones too)
  if (program == 8) return &kCelesta;
  if (program == 11) return &kVibes;
  if (program >= 16 && program <= 18) return &kOrgan;  // (the drawbar organs)
  return nullptr;
}
}  // namespace

double instrumentSwing(double bpm, int program, int key) {
  if (const KeysSwing* k = keysSwing(program)) {
    const double low = swingCurve(bpm, k->low, 175, 0.025), high = swingCurve(bpm, k->high, 155, 0.028);
    const double w = 1 / (1 + std::exp(-k->width * (key - k->split)));
    return (1 - w) * low + w * high;
  }
  if (program >= 56 && program <= 79) {  // (the brass and the reeds, the flutes: tongued lines)
    static const double kTop = knob("PJ_SWING_HORN_TOP", 1.7);
    return swingCurve(bpm, kTop, 130, 0.025);
  }
  return partSwing(bpm);
}

std::vector<double> swingCourse(const std::vector<double>& target, const std::vector<double>& beatSec) {
  static const double kFlat = knob("PJ_SWING_TAU_FLAT", 0.06), kSwing = knob("PJ_SWING_TAU_SWING", 0.30);
  std::vector<double> x(target.size());
  double v = target.empty() ? 1 : target[0];
  for (size_t q = 0; q < target.size(); ++q) {
    // (a beat's step of dx/dt = (T - x) / tau, solved exactly: the depth at the beat's start, its
    // target taken from the beat before's end)
    if (q > 0) {
      const double T = target[q], tau = T < v ? kFlat : kSwing;
      const double dt = q - 1 < beatSec.size() ? beatSec[q - 1] : 0.5;
      v = T + (v - T) * std::exp(-dt / tau);
    }
    x[q] = v;
  }
  return x;
}

double swingWarp(double p, double r) {
  const double s = r / (1 + r);
  return p < 0.5 ? p * 2 * s : s + (p - 0.5) * 2 * (1 - s);
}

namespace {

// A drum key's level (dB) at a velocity, and back: the calibration's targets (the SoundFonts'
// level, src/drumcal_data.h), the Jazz kit's, straight between them; below velocity 40 as from 40 to 64.
struct Curve {
  float db[4] = {-22, -13, -7.5f, -3.4f};
  double at(double v) const {
    const int* vv = kDrumCalVels;
    int i = v < vv[1] ? 0 : v < vv[2] ? 1 : 2;
    return db[i] + (db[i + 1] - db[i]) * (v - vv[i]) / double(vv[i + 1] - vv[i]);
  }
  int vel(double d) const {
    double lo = 1, hi = 127;
    for (int k = 0; k < 30; ++k) {
      const double m = 0.5 * (lo + hi);
      (at(m) < d ? lo : hi) = m;
    }
    return std::clamp(int(std::lround(0.5 * (lo + hi))), 1, 127);
  }
};
Curve curveFor(int key) {
  Curve c;
  for (const DrumCal& d : kDrumCal)
    if (d.kit == 1 && d.key == key) std::copy(d.target, d.target + 4, c.db);
  return c;
}

}  // namespace

std::vector<Groove> planGrooves(const std::vector<GroovePhrase>& ph, std::string* summary) {
  std::vector<Groove> g(ph.size());
  static const double kOn = knob("PJ_GROOVES", 1);
  std::vector<double> lv;
  for (const GroovePhrase& p : ph)
    if (p.level >= 0) lv.push_back(p.level);
  if (kOn <= 0 || lv.size() < 2) return g;
  std::sort(lv.begin(), lv.end());
  const double med = lv[lv.size() / 2], p75 = lv[lv.size() * 3 / 4];
  // (two-feel and dense lines against the piece's own norm: a piece all in two, or all runs, is in
  // its pocket there)
  std::vector<double> bs, rs;
  for (const GroovePhrase& p : ph)
    if (p.level >= 0) { bs.push_back(p.bassPerBar); rs.push_back(p.runShare); }
  std::sort(bs.begin(), bs.end());
  std::sort(rs.begin(), rs.end());
  const double bassMed = bs[bs.size() / 2], runMed = rs[rs.size() / 2];
  std::string seq;
  for (size_t i = 0; i < ph.size(); ++i) {
    const GroovePhrase& p = ph[i];
    Groove& o = g[i];
    const bool quiet = p.level >= 0 && p.level <= med;
    if (i > 0 && p.level >= p75 && p.level >= med + 6) o.kind = 's';
    else if ((p.bassPerBar > 0 && p.bassPerBar <= 2.6 && bassMed >= 1.3 * p.bassPerBar) || p.runShare >= std::max(0.25, 2 * runMed) || (i == 0 && quiet) ||
             (i > 0 && g[i - 1].kind == 's' && quiet))
      o.kind = 'g';
    if (o.kind == 's') { o.lean = 2; }  // (its wider swing: from the loudness, src/midifile.cc)
    else if (o.kind == 'g') { o.lean = -0.6; o.swing = 0.5; }
    else if (p.level >= 0) o.lean = 1 + std::clamp((p.level - med) / 10, -0.5, 0.5);
    seq += o.kind;
  }
  if (summary) *summary = "the grooves by 8 bars (g grounded on 1 and 3, p the pocket, s shout): " + seq;
  return g;
}

std::vector<RideStroke> planRide(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo,
                                 double beatsPerBar, bool quantized, const std::vector<Groove>& grooves,
                                 std::string* summary) {
  auto isRide = [](int k) { return k == 51 || k == 59; };
  auto mine = [](int k) { return k == 51 || k == 59 || k == 53 || k == 42 || k == 44 || k == 46; };
  std::vector<size_t> idx;
  for (size_t i = 0; i < notes.size(); ++i)
    if (notes[i].drum && mine(notes[i].key)) idx.push_back(i);
  std::vector<RideStroke> out(idx.size());
  for (size_t j = 0; j < idx.size(); ++j) out[j].velocity = notes[idx[j]].velocity;
  static const double kOn = knob("PJ_RIDE_PLAN", 1);
  if (kOn <= 0 || idx.empty()) return out;
  auto beatAt = [&](double t) {
    if (tempo.empty()) return t / 0.5;
    const DrumTempo* x = &tempo.front();
    for (const DrumTempo& y : tempo)
      if (y.t <= t) x = &y;
    return x->beat + (t - x->t) / x->len;
  };
  // The ride: flat (the file's velocities one to three, or spread under 4) or played in.
  std::vector<int> rv;
  for (size_t i : idx)
    if (isRide(notes[i].key)) rv.push_back(notes[i].velocity);
  if (rv.size() < 16) return out;  // (the ride doesn't keep the time)
  double mean = 0, var = 0;
  for (int v : rv) mean += v;
  mean /= rv.size();
  for (int v : rv) var += (v - mean) * (v - mean);
  const double sd = std::sqrt(var / rv.size());
  const bool flat = std::set<int>(rv.begin(), rv.end()).size() <= 3 || sd < 4;
  std::vector<int> sorted = rv;
  std::sort(sorted.begin(), sorted.end());
  const int median = sorted[sorted.size() / 2];
  // Where a stroke is: its bar, its beat (0 ..), on the beat or off it.
  struct Place { long bar; int beat; bool on; };
  auto placeOf = [&](double t) {
    const double b = beatAt(t) + 1e-6;
    const long bar = long(std::floor((b + 0.12) / beatsPerBar));
    const double in = b - bar * beatsPerBar;
    const int beat = int(std::floor(in + 0.12));
    const double frac = in - beat;
    return Place{bar, std::clamp(beat, 0, int(beatsPerBar) - 1), frac < 0.12 || frac > 0.88};
  };
  // A played-in ride whose beats are even (2 and 4 within 3 velocity of 1 and 3): the lean added.
  double odd = 0, even = 0;
  int no = 0, ne = 0;
  for (size_t i : idx) {
    if (!isRide(notes[i].key)) continue;
    const Place p = placeOf(notes[i].t);
    if (!p.on) continue;
    if (p.beat % 2) { even += notes[i].velocity; ++ne; }
    else { odd += notes[i].velocity; ++no; }
  }
  const bool evenBeats = no && ne && std::fabs(even / ne - odd / no) < 3;
  // The band's level: the pitched parts' mean velocity over the last bar, against its median over
  // the piece.
  std::vector<double> pb;  // (the pitched notes' beats, in order, and the running sum of their velocities)
  std::vector<double> sum = {0};
  for (const DrumPlanNote& n : notes)
    if (!n.drum) {
      pb.push_back(beatAt(n.t));
      sum.push_back(sum.back() + n.velocity);
    }
  auto bandAt = [&](double t) {
    const double b = beatAt(t);
    const size_t a = std::lower_bound(pb.begin(), pb.end(), b - beatsPerBar) - pb.begin();
    const size_t e = std::lower_bound(pb.begin(), pb.end(), b + 0.1) - pb.begin();
    return e >= a + 3 ? (sum[e] - sum[a]) / double(e - a) : -1.0;
  };
  std::vector<double> bl;
  for (size_t i : idx) {
    const double b = bandAt(notes[i].t);
    if (b >= 0) bl.push_back(b);
  }
  std::sort(bl.begin(), bl.end());
  const double bandRef = bl.empty() ? -1 : bl[bl.size() / 2];
  static const double kLean = knob("PJ_RIDE_LEAN", 1.0), kSkip = knob("PJ_RIDE_SKIP", 6.0), kFollow = knob("PJ_RIDE_FOLLOW", 4.0);
  Rng rng(0x51de);
  auto gauss = [&] { float a, b; rng.pair(a, b); float c, d; rng.pair(c, d); return (a + b + c + d) * 0.866; };  // (sd ~1)
  const Curve ride = curveFor(51);
  int dropped = 0, moved = 0, footAhead = 0;
  long dropBar = -1;
  bool dropThis = false;
  double lo = 1e9, hi = -1e9;
  for (size_t j = 0; j < idx.size(); ++j) {
    const DrumPlanNote& n = notes[idx[j]];
    RideStroke& o = out[j];
    const Place p = placeOf(n.t);
    const Curve c = isRide(n.key) || n.key == 53 ? ride : curveFor(n.key);
    double db = c.at(n.velocity);
    const double band = bandAt(n.t);
    const double follow = bandRef > 0 && band >= 0 ? std::clamp(0.12 * (band - bandRef), -kFollow, kFollow) : 0;
    const bool pattern = isRide(n.key) || n.key == 42;  // (the time-keeping strokes)
    const size_t gp = size_t(std::max(0L, p.bar / 8));
    const Groove gr = gp < grooves.size() ? grooves[gp] : Groove{};
    const double lean = kLean * gr.lean;
    if (pattern && flat) {
      // The stroke's place: 1 and 3 half a lean down, 2 and 4 half up, the skip under 1 and 3.
      const double base = c.at(std::min(median, 118));
      db = base + (p.on ? (p.beat % 2 ? 0.5 : -0.5) * lean : -0.5 * std::fabs(lean) - kSkip);
      if (p.on && p.beat == 0) db += p.bar % 8 == 0 ? 1.5 : p.bar % 4 == 0 ? 1.0 : 0.0;
      if (p.bar % 8 == 7) db += 1.0 * (p.beat + 1) / beatsPerBar;  // (growing into the 8 bars' top)
      db += follow;
      db += 0.5 * gauss();  // (the hand)
      // The skip before 1 or 3 (in beats 2 and 4, counted 1, 3 from 0) left out in a bar of ten.
      if (p.bar != dropBar) {
        dropBar = p.bar;
        dropThis = rng.uniform() < -0.8;
      }
      if (!p.on && dropThis && p.beat % 2 == 1 && n.key != 42) {
        o.drop = true;
        ++dropped;
      }
      if (quantized) {
        o.dt = (p.on && p.beat % 2 ? 0.003 : 0.006) * gauss();
        ++moved;
      }
    } else if (pattern) {
      // Played in: its own accents; the lean if its beats are even; half the following.
      if (evenBeats && p.on) db += (p.beat % 2 ? 0.5 : -0.5) * lean;
      db += 0.5 * follow;
    } else if (n.key == 44) {
      db += flat ? follow : 0.5 * follow;
      db += gr.kind == 's' ? 1.0 : gr.kind == 'g' ? -1.6 : 0.0;  // (the foot with the groove)
      if (quantized && p.on && p.beat % 2 == 1) {
        o.dt = -0.012 + 0.002 * gauss();
        ++footAhead;
      }
    } else {
      db += flat ? follow : 0.5 * follow;  // (the bell, the open hat: only the band's level)
    }
    o.velocity = c.vel(db);
    if (isRide(n.key) && !o.drop) { lo = std::min(lo, db); hi = std::max(hi, db); }
  }
  if (summary) {
    char buf[400];
    std::snprintf(buf, sizeof buf,
                  "the drummer's ride: %s (%zu strokes%s); 2 and 4 +%.1f dB, the skip -%.0f dB under 1 and 3; following the band +-%.0f dB; "
                  "%d skips left out, %d strokes loosened, the foot ahead on %d; the ride %.1f .. %.1f dB",
                  flat ? "flat in the file, played as the drummer's" : "played in, its accents kept", rv.size(),
                  !flat && evenBeats ? ", its even beats leaned" : "", kLean, kSkip, kFollow, dropped, moved, footAhead, lo, hi);
    *summary = buf;
  }
  return out;
}

}  // namespace pajupilli
