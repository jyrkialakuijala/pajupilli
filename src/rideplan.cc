#include "rideplan.h"

#include "knob.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <map>
#include <set>

#include "drumcal_data.h"
#include "drumkit.h"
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

double swingWarp(double p, double r, double at) {
  const double s = r / (1 + r);
  return p < at ? p * s / at : s + (p - at) * (1 - s) / (1 - at);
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
  int n = 0;
  const DrumCal* rows = drumCalRows(&n);
  for (int i = 0; i < n; ++i)
    if (rows[i].kit == 1 && rows[i].key == key) std::copy(rows[i].target, rows[i].target + 4, c.db);
  return c;
}

DrumTempo tempoAtTimeSafe(const std::vector<DrumTempo>& tempo, double t) {
  if (const DrumTempo* m = drumTempoAtTime(tempo, t)) return {m->t, m->beat, m->len > 0 ? m->len : 0.5};
  if (!tempo.empty() && tempo.front().beat == 0 && tempo.front().len > 0) return tempo.front();
  return {0, 0, 0.5};
}
DrumTempo tempoAtBeatSafe(const std::vector<DrumTempo>& tempo, double q) {
  if (const DrumTempo* m = drumTempoAtBeat(tempo, q)) return {m->t, m->beat, m->len > 0 ? m->len : 0.5};
  if (!tempo.empty() && tempo.front().beat == 0 && tempo.front().len > 0) return tempo.front();
  return {0, 0, 0.5};
}

}  // namespace

double BandLevel::level(double from, double to) const {
  if (sum.size() < 2) return -99;
  const double end = double(sum.size() - 1);
  auto at = [&](double q) {
    q = std::clamp(q, 0.0, end);
    const size_t k = std::min(sum.size() - 2, size_t(q));
    return sum[k] + (q - k) * (sum[k + 1] - sum[k]);
  };
  const double a = std::clamp(from, 0.0, end), b = std::clamp(to, 0.0, end);
  if (!(b > a)) return -99;
  const double db = 10 * std::log10((at(b) - at(a)) / (b - a) + 1e-12) - usual;
  return db > -25 ? db : -99;
}

double BandLevel::turn(double border, double bpb) const {
  const double before = level(border - 4 * bpb, border), next = level(border, border + 4 * bpb);
  return border > 0 && before > -99 && next > -99 ? std::clamp((next - before) / 5, -1.0, 1.0) : 0.0;
}

double BandLevel::follow(double beat) const {
  if (go.empty() || !std::isfinite(beat)) return 0;
  beat = std::clamp(beat, 0.0, double(go.size() - 1));
  const size_t k = size_t(beat);
  return k + 1 < go.size() ? go[k] + (beat - k) * (go[k + 1] - go[k]) : go[k];
}

SongForm findForm(const std::vector<std::pair<double, int>>& bass, const std::vector<std::pair<double, double>>& cues, double bpb) {
  SongForm f;
  if (!(bpb > 0 && std::isfinite(bpb))) return f;
  f.bar = bpb;
  static const double kOn = knob("PJ_FORM", 1);
  if (kOn <= 0) return f;
  const auto barAt = [&](double beat, double within) {  // (the bar line a beat is at; -1: at none)
    const double b = std::round(beat / bpb);
    return b >= 0 && b * bpb < kMaxPlanBeats && std::fabs(beat - b * bpb) <= within ? long(b) : -1L;
  };
  // The bass's pitch classes on the bar's first beat and its middle.
  std::vector<std::array<int, 2>> pc;
  for (const auto& [beat, key] : bass)
    for (int half = 0; half < 2; ++half)
      if (const long b = barAt(beat - half * bpb / 2, 0.3); b >= 0) {
        if (size_t(b) >= pc.size()) pc.resize(b + 1, {-1, -1});
        if (pc[b][half] < 0) pc[b][half] = key % 12;
      }
  const long bars = long(pc.size());
  // How much of it comes back p bars later (0 .. 1).
  const auto whole = [&](int p) {
    int same = 0, n = 0;
    for (long b = 0; 2 * bars >= 3 * p && b < bars - p; ++b)
      for (int half = 0; half < 2; ++half)
        if (pc[b][half] >= 0 && pc[b + p][half] >= 0) ++n, same += pc[b][half] == pc[b + p][half];
    return n >= 4 ? double(same) / n : 0.0;
  };
  // (a fifth clearer than the lengths that do not fit it; a vamp comes back at every length and has none)
  const double by12 = whole(12), by16 = whole(16), by24 = whole(24), by32 = whole(32);
  if (by12 >= 0.4 && by12 > 1.2 * std::max(by16, by32)) f.chorus = f.phrase = 12;
  else if (std::max(by16, by32) >= 0.4 && std::max(by16, by32) > 1.2 * std::max(by12, by24)) f.chorus = by16 >= 0.9 * by32 ? 16 : 32;
  // Where it begins: most of the cues on its phrases' tops, and before it the bass not yet what comes back: how far a bar is as in all
  // the later choruses (the first one's bass is often in two), the mean of a chorus from there less that of all before
  // (two bars of chance, 0.3, with it: a tune that begins at once has nothing before).
  const int span = f.chorus ? f.chorus : f.phrase;
  std::vector<double> later(1, 0.0);  // (the running sum by bar)
  for (long b = 0; f.chorus && b < 2 * span; ++b) {
    int same = 0, n = 0;
    for (long c = b + span; c < bars; c += span)
      for (int half = 0; half < 2; ++half)
        if (pc[b][half] >= 0 && pc[c][half] >= 0) ++n, same += pc[b][half] == pc[c][half];
    later.push_back(later.back() + (n ? double(same) / n : 0.0));
  }
  std::vector<double> score(span, 0.0);
  for (int o = 0; o < span; ++o) {
    for (const auto& [beat, weight] : cues)
      if (const long b = barAt(beat, 1.0); b >= 0 && (b - o) % f.phrase == 0) score[o] += weight;
    if (f.chorus) score[o] += (later[o + span] - later[o]) / span - (later[o] + 2 * 0.3) / (o + 2);
  }
  const int best = int(std::max_element(score.begin(), score.end()) - score.begin());
  if (score[best] > (f.chorus ? score[0] + 0.1 : 1.2 * score[0])) f.first = best;
  return f;
}

BandLevel bandLevel(const std::vector<BandSound>& sounds, const SongForm& form) {
  BandLevel out;
  const double bpb = form.bar;
  double end = 0;
  for (const BandSound& s : sounds)
    if (std::isfinite(s.beat) && std::isfinite(s.off) && s.off < kMaxPlanBeats) end = std::max(end, s.off);
  if (!(end > 0) || !(bpb > 0)) return out;
  const size_t beats = size_t(end) + 2;
  std::vector<double> p(beats, 0.0);
  for (const BandSound& s : sounds) {
    if (!std::isfinite(s.beat) || !(s.off < kMaxPlanBeats)) continue;
    const double e = std::pow(10.0, s.db / 10);
    for (double q = std::max(0.0, s.beat); q < s.off;) {
      const size_t k = std::min(beats - 1, size_t(q));
      const double z = std::min(s.off, double(k + 1));
      p[k] += e * (z - q);
      if (!(z > q)) break;
      q = z;
    }
  }
  out.sum.assign(beats + 1, 0.0);
  for (size_t k = 0; k < beats; ++k) out.sum[k + 1] = out.sum[k] + p[k];
  std::vector<double> lv;
  for (double q = 0; q < end; q += bpb)
    if (const double x = out.level(q, q + bpb); x > -99) lv.push_back(x);
  if (lv.empty()) return out;
  // (the usual: between the 30th and the 70th percentile, so that a piece half soft and half loud is under and over it)
  const auto middle = [](std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return 0.5 * (v[(v.size() - 1) * 3 / 10] + v[(v.size() - 1) * 7 / 10]);
  };
  out.usual = middle(lv);
  // What the players go with: 0.4 dB a dB of the power heard over the last bar (dP/dt = (p - P) / one bar); where the band rests, back
  // to their own.
  static const double kFollow = knob("PJ_RIDE_FOLLOW", 4.0), kShare = knob("PJ_BAND_FOLLOW", 0.4);
  const double in = 1 - std::exp(-1 / bpb), usualPower = std::pow(10.0, out.usual / 10);
  const double first = out.level(0, 2 * bpb);
  double P = first > -99 ? usualPower * std::pow(10.0, first / 10) : usualPower;
  std::vector<double> x;
  for (size_t k = 0; k <= beats; ++k) {  // (at beat k: what was heard up to it)
    // (they have read the chart: where the next phrase is plainly louder or softer, they are there with its first bar, from
    // two beats before it on, and not a bar late)
    static const double kAhead = knob("PJ_BAND_AHEAD", 2);
    const double border = form.top(form.at(double(k) + kAhead));
    const double to = kAhead > 0 && double(k) < border + bpb && std::fabs(out.turn(border, bpb)) > 0.5 ? out.level(border, border + bpb) : -99;
    if (to > -99) P += (1 - std::exp(-1 / 0.7)) * (usualPower * std::pow(10.0, to / 10) - P);
    else if (k > 0) P += in * ((out.level(double(k) - 1, double(k)) > -99 ? p[k - 1] : usualPower) - P);
    x.push_back(10 * std::log10(P + 1e-12) - out.usual);
  }
  const double own = middle(x);
  for (double d : x) out.go.push_back(std::clamp(kShare * (d - own), -kFollow, kFollow));
  return out;
}

int drumVelocity(int key, int velocity, double db) {
  if (std::fabs(db) < 0.05) return velocity;
  const Curve c = curveFor(key);
  return std::clamp(int(std::lround(c.vel(c.at(velocity) + db))), 1, 127);
}

std::vector<double> planSwirlLag(const std::vector<SwirlLagBeat>& q, double bpb, const Grooves& grooves, std::string* summary) {
  std::vector<double> y(q.size(), 0.42);
  if (!(bpb > 0 && std::isfinite(bpb))) return y;
  const double bars = q.size() / bpb;
  if (!(bars >= 8.0)) return y;
  auto over = [&](size_t a, size_t z, auto f) {
    double s = 0;
    int n = 0;
    for (size_t k = a; k < std::min(z, q.size()); ++k)
      if (const double v = f(q[k]); v >= 0) { s += v; ++n; }
    return n ? s / n : -1.0;
  };
  const double all = over(0, q.size(), [](const SwirlLagBeat& x) { return x.level; });
  const SongForm& form = grooves.form;
  const auto top = [&](size_t p) { return size_t(std::lround(form.top(long(p)))); };
  const size_t bar1 = std::max<size_t>(1, size_t(std::lround(bpb)));
  const size_t bar4 = std::max<size_t>(1, size_t(std::lround(4 * bpb)));
  auto level = [&](size_t p) { return over(top(p), top(p + 1), [](const SwirlLagBeat& x) { return x.level; }); };
  auto kind = [&](size_t p) { return p < grooves.size() ? grooves[p].kind : 'p'; };
  auto isSection = [&](size_t nextP) {
    if (nextP == 0 || top(nextP) >= q.size()) return false;
    if (kind(nextP) != kind(nextP - 1)) return true;
    const double lPrev = level(nextP - 1), lNext = level(nextP);
    return lPrev >= 0 && lNext >= 0 && lNext - lPrev > 5;
  };
  double now = 0.42, lo = 1, hi = 0, sum = 0;
  int snaps = 0, breaks = 0;
  // (breaks: the bass silent for one to four bars, and back — measured by silent beat count k - last - 1)
  std::vector<char> brk(q.size(), 0);
  for (size_t k = 0, last = size_t(-1); k < q.size(); ++k)
    if (q[k].bass > 0) {
      if (last != size_t(-1) && k > last + 1) {
        const size_t gap = k - last - 1;
        if (gap >= bar1 && gap <= bar4)
          for (size_t j = last + 1; j < k; ++j) brk[j] = 1;
      }
      last = k;
    }
  for (size_t k = 0; k < q.size(); ++k) {
    const size_t p = size_t(form.at(double(k)));
    const double bar = k / bpb;
    // (the bass's feel over two bars)
    int b2 = 0;
    for (size_t j = k >= bar1 ? k - bar1 : 0; j < std::min(q.size(), k + bar1); ++j) b2 += q[j].bass;
    const double mel = over(k >= 4 ? k - 4 : 0, k + 5, [](const SwirlLagBeat& x) { return x.melody; });
    const double lv = over(k >= 4 ? k - 4 : 0, k + 5, [](const SwirlLagBeat& x) { return x.level; });
    double T = 0.42;
    const double share = bar / bars;
    if (share > 0.14 && share < 0.4) T += 0.2;  // (the first solos)
    if (kind(p) == 's') T -= 0.35;
    const bool two = b2 >= 2 && b2 <= 5, walks = b2 >= 7;
    if (two) T += 0.25;
    T -= 0.3 * std::clamp((mel - 0.5) / 0.5, 0.0, 1.0);
    T += 0.2 * std::clamp((0.35 - mel) / 0.35, 0.0, 1.0);
    if (lv >= 0) T -= 0.15 * std::clamp((lv - all) / 12, -1.0, 1.0);
    if (walks) T = std::min(T, 0.55);
    const bool section = isSection(p + 1);
    if (section && top(p + 1) - k <= bar4) T += 0.3 * (1 - double(top(p + 1) - k) / double(bar4));
    if (brk[k]) { T = 1; ++breaks; }
    if (bars - bar < 8) T = std::max(T, T + (1 - T) * (1 - (bars - bar) / 8));
    T = std::clamp(T, 0.0, 1.0);
    if (k > 0 && k == top(p) && isSection(p) && bars - bar >= 8) { now = std::min(now, 0.25); ++snaps; }
    now += (T - now) * (1 - std::exp(-1 / 4.0));
    y[k] = now;
    lo = std::min(lo, now);
    hi = std::max(hi, now);
    sum += now;
  }
  if (summary) {
    char buf[300];
    std::string by;
    for (size_t p = 0; top(p) < q.size(); ++p) {
      double m = 0;
      int n = 0;
      for (size_t k = top(p); k < std::min(q.size(), top(p + 1)); ++k) { m += y[k]; ++n; }
      by += char('0' + std::clamp(int(10 * m / n), 0, 9));
    }
    std::snprintf(buf, sizeof buf, "the brushes' lag, %.2f .. %.2f (0 tight, 1 deep), mean %.2f; let go at %d sections, %d beats of breaks; by 8 bars in tenths: ", lo, hi, sum / q.size(), snaps, breaks);
    *summary = std::string(buf) + by;
  }
  return y;
}

double swirlTurn(const SwirlPhrase& p, double before) {
  const double dense = std::clamp((p.onsets - 2.2) / 1.8, -1.0, 1.0), k = 1 - 0.15 * dense;
  const bool waltz = p.beatsPerBar == 3;
  // (the borders' tempi: a ballad's half note | quarter | half | bar; each 10 % further from where it is now. A ballad, under
  // ~85 a minute, turns once in two beats, as its circle under the ride's figure (src/snareinst.cc, way 0), not a swung eighth:
  // the owner 2026-12-02, of Over the Rainbow at 61 turning an eighth (0.5 s), "way way too much for a ballad".)
  double b[3] = {p.twoFeel ? 60.0 : std::clamp(85 * k, 75.0, 90.0), p.twoFeel ? 150.0 : std::clamp(160 * k, 150.0, 185.0), 380};
  if (waltz) b[1] = 205, b[2] = 1e9;
  // (the circles, the owner's pasted notes 2026-12-12: a ballad's circle a bar, medium and up one "roughly every two beats", a
  // waltz's a bar at every tempo; PJ_SNARE_CIRCLES 0: as before, a quarter note from 85 a minute, a waltz's too)
  static const bool kCircles = knob("PJ_SNARE_CIRCLES", 1) > 0;
  const double kTurn[4] = {waltz ? 3.0 : kCircles ? 4.0 : 2.0, waltz && kCircles ? 3.0 : kCircles ? 2.0 : 1.0, waltz ? 3.0 : 2.0, waltz && kCircles ? 3.0 : 4.0};
  for (int i = 0; i < 3; ++i)
    if (before > 0 && kTurn[i] != kTurn[i + 1]) {
      if (std::fabs(before - kTurn[i]) < 1e-6) b[i] *= 1.1;       // currently below border i: require +10% to cross up
      else if (std::fabs(before - kTurn[i + 1]) < 1e-6) b[i] /= 1.1;  // currently above border i: require -10% to cross down
    }
  int i = 0;
  while (i < 3 && p.bpm >= b[i]) ++i;
  return kTurn[i];
}

double brightness(const double (&h)[12]) {
  // (Krumhansl and Kessler's profiles, as the song's key is found)
  static const double kKey[2][12] = {{6.35, 2.23, 3.48, 2.33, 4.38, 4.09, 2.52, 5.19, 2.39, 3.66, 2.29, 2.88},
                                     {6.33, 2.68, 3.52, 5.38, 2.60, 3.53, 2.54, 4.75, 3.98, 2.69, 3.34, 3.17}};
  double fit[2] = {-1, -1};
  for (int m = 0; m < 2; ++m)
    for (int t = 0; t < 12; ++t) {
      double sxy = 0, sx = 0, sy = 0, sxx = 0, syy = 0;
      for (int i = 0; i < 12; ++i) {
        const double x = h[(t + i) % 12], y = kKey[m][i];
        sxy += x * y; sx += x; sy += y; sxx += x * x; syy += y * y;
      }
      const double v = (12 * sxx - sx * sx) * (12 * syy - sy * sy);
      if (v > 1e-12) fit[m] = std::max(fit[m], (12 * sxy - sx * sy) / std::sqrt(v));
    }
  return std::tanh(6 * (fit[0] - fit[1]));
}

Feel feelOf(double bright, double energy) {
  static const double kOn = knob("PJ_FEEL", 1), kBright = knob("PJ_FEEL_BRIGHT", -9), kEnergy = knob("PJ_FEEL_ENERGY", -9);
  if (kBright >= -1) bright = kBright;
  if (kEnergy >= -1) energy = kEnergy;
  bright = std::clamp(bright, -1.0, 1.0);
  energy = std::clamp(energy, -1.0, 1.0);
  const double light = kOn * std::max(0.0, bright), dark = kOn * std::max(0.0, -bright), high = std::max(0.0, energy), low = std::max(0.0, -energy);
  return {dark * low, light * low, dark * high, light * high};
}

Feel Grooves::feelAt(double beat) const {
  if (empty()) return {};
  const long k = std::min(form.at(beat), long(size()) - 1);
  const auto middle = [&](long i) { return 0.5 * (form.top(i) + form.top(i + 1)); };
  const long a = beat < middle(k) ? std::max(0L, k - 1) : k, b = std::min(a + 1, long(size()) - 1);
  const double u = b > a ? std::clamp((beat - middle(a)) / std::max(1e-9, middle(b) - middle(a)), 0.0, 1.0) : 0.0;
  const Groove &x = (*this)[size_t(a)], &y = (*this)[size_t(b)];
  return feelOf(x.bright + u * (y.bright - x.bright), x.energy + u * (y.energy - x.energy));
}

Grooves planGrooves(const std::vector<GroovePhrase>& ph, const SongForm& form, std::string* summary) {
  Grooves g;
  g.form = form;
  g.resize(ph.size());
  std::string feel;
  for (size_t i = 0; i < ph.size(); ++i) {
    g[i].bright = std::clamp(ph[i].bright + std::clamp((ph[i].bpm - 130) / 70, -1.0, 1.0) / 6, -1.0, 1.0);
    g[i].energy = std::clamp(0.8 * std::clamp((ph[i].bpm - 140) / 60, -1.0, 1.0) + (ph[i].level > -99 ? 0.5 * std::clamp(ph[i].level / 6, -1.0, 1.0) : 0.0), -1.0, 1.0);
    const Feel f = feelOf(g[i].bright, g[i].energy);
    const double most = std::max({f.sorrow, f.tender, f.menace, f.joy});
    feel += most < 0.1 ? '.' : most == f.sorrow ? 's' : most == f.tender ? 't' : most == f.menace ? 'm' : 'j';
  }
  if (summary) *summary = "the feeling by the phrase (s sorrow, t tenderness, m menace, j joy, . neither): " + feel;
  static const double kOn = knob("PJ_GROOVES", 1);
  std::vector<double> lv;
  for (const GroovePhrase& p : ph)
    if (p.level > -99) lv.push_back(p.level);
  if (kOn <= 0 || lv.size() < 2) return g;
  std::sort(lv.begin(), lv.end());
  const double med = lv[lv.size() / 2], p75 = lv[lv.size() * 3 / 4];
  // (two-feel and dense lines against the piece's own norm: a piece all in two, or all runs, is in
  // its pocket there)
  std::vector<double> bs, rs;
  for (const GroovePhrase& p : ph)
    if (p.level > -99) { bs.push_back(p.bassPerBar); rs.push_back(p.runShare); }
  std::sort(bs.begin(), bs.end());
  std::sort(rs.begin(), rs.end());
  const double bassMed = bs[bs.size() / 2], runMed = rs[rs.size() / 2];
  std::string seq;
  for (size_t i = 0; i < ph.size(); ++i) {
    const GroovePhrase& p = ph[i];
    Groove& o = g[i];
    const bool quiet = p.level > -99 && p.level <= med;
    const bool begins = i == 0 || (i == 1 && form.lead() > 0);  // (the intro, the first chorus's first phrase)
    if (!begins && p.level >= p75 && p.level >= med + 3) o.kind = 's';
    else if ((p.bassPerBar > 0 && p.bassPerBar <= 2.6 && bassMed >= 1.3 * p.bassPerBar) || p.runShare >= std::max(0.25, 2 * runMed) || (begins && quiet) ||
             (i > 0 && g[i - 1].kind == 's' && quiet))
      o.kind = 'g';
    if (o.kind == 's') { o.lean = 2; }  // (its wider swing: from the loudness, src/midifile.cc)
    else if (o.kind == 'g') { o.lean = -0.6; o.swing = 0.5; }
    else if (p.level > -99) o.lean = 1 + std::clamp((p.level - med) / 6, -0.5, 0.5);
    seq += o.kind;
  }
  if (summary) *summary += "; the grooves by " + std::to_string(form.phrase) + " bars" + (form.first ? " from bar " + std::to_string(form.first + 1) : "") +
                          (form.chorus ? ", the chorus " + std::to_string(form.chorus) : "") + " (g grounded on 1 and 3, p the pocket, s shout): " + seq;
  return g;
}

BandBeat bandBeat(const std::vector<BandStroke>& strokes, const std::vector<DrumTempo>& tempo) {
  BandBeat out;
  if (strokes.size() < 32) return out;
  std::vector<BandStroke> s = strokes;
  std::stable_sort(s.begin(), s.end(), [](const BandStroke& a, const BandStroke& b) { return a.t < b.t; });
  // Followed: each stroke near the beat expected tells how late it is.
  struct Told { double beat, late, w; int who; };
  std::vector<Told> told;
  double now = 0, last = -1e9, end = 0;
  for (const BandStroke& x : s) {
    const DrumTempo* raw = drumTempoAtTime(tempo, x.t);
    if (raw && !(raw->len > 0)) continue;
    const DrumTempo m = tempoAtTimeSafe(tempo, x.t);
    if (!(m.len > 0)) continue;
    const double b = drumBeatAt(tempo, x.t);
    if (!std::isfinite(b) || !(std::fabs(b) < kMaxPlanBeats)) continue;
    if (b - last > 12) now *= 0.3;  // (nobody heard for three bars: the file's own clock again)
    const double e = b - now / m.len, k = std::round(e), d = (e - k) * m.len;
    if (std::fabs(e - k) > 0.2) continue;
    last = b;
    now = std::clamp(now + 0.12 * x.weight * d, -0.4 * m.len, 0.4 * m.len);
    end = std::max(end, k);
    told.push_back({k, (b - k) * m.len, x.weight, x.who});
  }
  if (told.size() < 32 || !std::isfinite(end) || !(end < kMaxPlanBeats)) return out;
  auto smooth = [&]() {
    out.off.assign(size_t(std::max(0.0, end)) + 2, 0.0);
    std::vector<double> wsum(out.off.size(), 0.0);
    for (const Told& x : told)
      for (long k = std::max(0L, long(x.beat) - 8); k <= std::min(long(out.off.size()) - 1, long(x.beat) + 8); ++k) {
        const double w = x.w * std::exp(-0.5 * (k - x.beat) * (k - x.beat) / 6.25);
        out.off[k] += w * (x.late - out.place[x.who]);
        wsum[k] += w;
      }
    double keep = 0;
    for (size_t k = 0; k < out.off.size(); ++k) keep = out.off[k] = wsum[k] > 0.05 ? out.off[k] / wsum[k] : 0.9 * keep;
  };
  for (int pass = 0; pass < 2; ++pass) {
    smooth();
    double med[4] = {0, 0, 0, 0};
    for (int w = 0; w < 4; ++w) {
      std::vector<double> r;
      for (const Told& x : told)
        if (x.who == w) r.push_back(x.late - out.at(x.beat));
      if (r.size() < 8) continue;
      std::nth_element(r.begin(), r.begin() + r.size() / 2, r.end());
      med[w] = r[r.size() / 2];
    }
    for (int w = 1; w < 4; ++w) out.place[w] = std::clamp(med[w] - med[0], -0.04, 0.04);
  }
  smooth();
  return out;
}

std::vector<RideFigure> planRidePatterns(std::vector<double> beats, double beatsPerBar) {
  std::vector<RideFigure> out;
  if (beats.size() < 12 || std::lround(beatsPerBar) % 2) return out;  // (a waltz has no such halves)
  std::sort(beats.begin(), beats.end());
  for (double len : {2.0, 1.0, 4.0}) {
    struct Run { double phase; std::vector<char> in; std::vector<double> skip; int n = 0; };
    Run best;
    best.phase = -1;
    const long cells = long(beats.back() / len) + 1;
    for (double phase = 0; phase < len; phase += 1) {
      Run r;
      r.phase = phase;
      std::vector<char> exact(cells, 0);
      std::vector<double> skip(cells, 0);
      for (long c = 0; c < cells; ++c) {
        const double b = phase + c * len, tol = 0.07 * std::min(len, 2.0);
        bool one = false, half = false, other = false;
        double sk = 0;
        for (auto it = std::lower_bound(beats.begin(), beats.end(), b - tol); it != beats.end() && *it < b + len - tol; ++it) {
          const double f = (*it - b) / len;
          if (std::fabs(f) * len < tol) one = true;
          else if (std::fabs(f - 0.5) * len < tol) half = true;
          else if (f > 0.7 && f < 0.94 && sk == 0) sk = f;
          else other = true;
        }
        exact[c] = one && half && sk > 0 && !other;
        skip[c] = sk;
      }
      r.in.assign(cells, 0);
      for (long c = 0; c < cells; ++c) {
        int n = 0;
        for (long k = c - 2; k <= c + 2; ++k) n += k >= 0 && k < cells && exact[k];
        if (n >= 3)
          for (long k = c - 2; k <= c + 2; ++k)
            if (k >= 0 && k < cells && exact[k]) r.in[c] = r.in[k] = 1;
      }
      for (long c = 1; c + 1 < cells; ++c)  // (one or two varied among them)
        if (!r.in[c] && r.in[c - 1] && (r.in[c + 1] || (c + 2 < cells && r.in[c + 2]))) r.in[c] = 1;
      r.skip = skip;
      for (long c = 0; c < cells; ++c) {
        if (!r.in[c]) continue;
        ++r.n;
        if (!exact[c]) r.skip[c] = 0;
      }
      if (r.n > best.n) best = r;
    }
    if (best.phase < 0) continue;
    for (long c = 0; c < cells;) {
      if (!best.in[c]) { ++c; continue; }
      long e = c;
      std::vector<double> sk;
      while (e < cells && best.in[e]) {
        if (best.skip[e] > 0) sk.push_back(best.skip[e]);
        ++e;
      }
      if (e - c >= 3 && sk.size() >= 2) {
        std::nth_element(sk.begin(), sk.begin() + sk.size() / 2, sk.end());
        RideFigure f{best.phase + c * len, best.phase + e * len, len, best.phase, sk[sk.size() / 2]};
        bool free = true;
        for (const RideFigure& o : out) free &= f.b1 <= o.b0 || f.b0 >= o.b1;
        if (free) out.push_back(f);
      }
      c = e;
    }
  }
  std::sort(out.begin(), out.end(), [](const RideFigure& a, const RideFigure& b) { return a.b0 < b.b0; });
  // (three bars or less of something else between two places: the hand keeps its sweep)
  std::vector<RideFigure> joined;
  for (const RideFigure& f : out) {
    if (!joined.empty() && joined.back().len == f.len && joined.back().phase == f.phase && f.b0 - joined.back().b1 <= 12) joined.back().b1 = f.b1;
    else joined.push_back(f);
  }
  return joined;
}

std::vector<RideStroke> planRide(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo,
                                 double beatsPerBar, bool quantized, const Grooves& grooves,
                                 std::string* summary, const BandLevel& loud, const BandBeat* bandNow) {
  auto isRide = [](int k) { return k == 51 || k == 59; };
  auto mine = [](int k) { return k == 51 || k == 59 || k == 53 || k == 42 || k == 44 || k == 46; };
  std::vector<size_t> idx;
  for (size_t i = 0; i < notes.size(); ++i)
    if (notes[i].drum && mine(notes[i].key)) idx.push_back(i);
  std::vector<RideStroke> out(idx.size());
  for (size_t j = 0; j < idx.size(); ++j) out[j].velocity = notes[idx[j]].velocity;
  static const double kOn = knob("PJ_RIDE_PLAN", 1);
  if (kOn <= 0 || idx.empty() || !(beatsPerBar > 0 && std::isfinite(beatsPerBar))) return out;
  auto beatAt = [&](double t) { return drumBeatAt(tempo, t); };
  // The ride (or hi-hat fallback when PJ_RIDE_HAT_TIME=1 and < 16 ride strokes): flat or played in.
  static const bool kHatTime = knob("PJ_RIDE_HAT_TIME", 1) > 0;
  std::vector<int> rv;
  for (size_t i : idx)
    if (isRide(notes[i].key)) rv.push_back(notes[i].velocity);
  bool hatTime = false;
  if (rv.size() < 16 && kHatTime) {
    rv.clear();
    for (size_t i : idx)
      if (notes[i].key == 42 || notes[i].key == 46) rv.push_back(notes[i].velocity);
    hatTime = true;
  }
  if (rv.size() < 16) return out;  // (neither ride nor hi-hat keeps the time)
  auto isTime = [&](int k) { return hatTime ? (k == 42 || k == 46) : isRide(k); };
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
  static const double kStraight = knob("PJ_RIDE_STRAIGHT", 0.85);
  auto lenAt = [&](double t) { return drumLenAt(tempo, t); };
  auto beatInBar = [&](double beat) {
    const double r = std::round(beat);
    return int(std::floor(r - beatsPerBar * std::floor(r / beatsPerBar) + 1e-6));
  };
  const bool straighten = kStraight > 0 && bandNow && !bandNow->off.empty() && !flat && !quantized;
  struct Place { long bar; int beat; bool on; };
  auto placeOf = [&](double t) {
    if (straighten) t -= bandNow->at(beatAt(t));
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
    if (!isTime(notes[i].key)) continue;
    const Place p = placeOf(notes[i].t);
    if (!p.on) continue;
    if (p.beat % 2) { even += notes[i].velocity; ++ne; }
    else { odd += notes[i].velocity; ++no; }
  }
  const bool evenBeats = no && ne && std::fabs(even / ne - odd / no) < 3;
  static const double kLean = knob("PJ_RIDE_LEAN", 1.0), kSkip = knob("PJ_RIDE_SKIP", 6.0);
  Rng rng(0x51de);
  auto gauss = [&] { float a, b; rng.pair(a, b); float c, d; rng.pair(c, d); return (a + b + c + d) * 0.866; };  // (sd ~1)
  const Curve ride = curveFor(51), timeCurve = hatTime ? curveFor(42) : ride;
  // Straight: each stroke's place on the band's beat, and which eights can be told.
  const SongForm& form = grooves.form;
  struct Slot { double beat = 0; int kind = -1; double dt = 0; };  // (kind: 0 a beat, 1 a skip, 2 a middle partial, -1 left)
  std::vector<Slot> slot(idx.size());
  int straightened = 0, joined = 0, asPlayed = 0;
  double spreadBefore = 0, spreadAfter = 0;
  // The player's own level about a beat, dB: the strokes on the beats about it, a Gaussian of sd 4 beats, an accent counted for 3 dB at
  // the most; -99: too few. (Until 2026-12-31 the 8 bars' median: a crescendo within them was taken for unevenness, two thirds of it lost,
  // and the level stepped at the next 8.)
  std::vector<std::pair<double, double>> onBeats;
  const auto course = [&](double b) {
    double mean = 1e9;
    for (int pass = 0; pass < 2; ++pass) {
      double sum = 0, weight = 0;
      int count = 0;
      for (auto it = std::lower_bound(onBeats.begin(), onBeats.end(), std::make_pair(b - 12, -1e9)); it != onBeats.end() && it->first < b + 12; ++it) {
        const double u = (it->first - b) / 4, w = std::exp(-0.5 * u * u);
        sum += w * std::min(it->second, mean + 3);
        weight += w;
        ++count;
      }
      if (count < 3) return -99.0;
      mean = sum / weight;
    }
    return mean;
  };
  if (straighten) {
    std::map<long, std::vector<double>> off;
    // The ride's own off-beat, by eight bars (a steady drummer's ratio is the drummer's own): under 0.57 of the beat, straight eighths.
    std::map<long, std::vector<double>> offBeat;
    std::vector<double> allOff;
    for (size_t i : idx) {
      const DrumPlanNote& n = notes[i];
      if (!isTime(n.key)) continue;
      const double b = beatAt(n.t - bandNow->at(beatAt(n.t))), f = b - std::floor(b);
      if (f > 0.42 && f < 0.82) { offBeat[form.at(b)].push_back(f); allOff.push_back(f); }
    }
    auto median = [](std::vector<double> v) {
      std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end());
      return v[v.size() / 2];
    };
    for (size_t j = 0; j < idx.size(); ++j) {
      const DrumPlanNote& n = notes[idx[j]];
      const double len = lenAt(n.t), b = beatAt(n.t - bandNow->at(beatAt(n.t))), f = b - std::floor(b);
      const bool r = isTime(n.key) || (!hatTime && n.key == 53);
      if (!r && n.key != 44) continue;
      const double ratio = drummerSwing(60 / len), skip0 = std::min(ratio / (1 + ratio), 1 - std::min(0.45, 0.1 / len));
      const auto own = offBeat.find(form.at(b));
      const double mine2 = own != offBeat.end() && own->second.size() >= 6 ? median(own->second) : allOff.size() >= 8 ? median(allOff) : skip0;
      const bool even8 = mine2 < 0.57;
      const double skip = even8 ? 0.5 : 0.6 * skip0 + 0.4 * std::clamp(mine2, 0.57, 0.8);
      Slot& x = slot[j];
      const double dBeat = std::min(f, 1 - f), dSkip = std::fabs(f - skip), dMid = std::fabs(f - 1 / 3.0);
      if (n.key == 44) {
        if (dBeat < 0.16) x = {std::round(b), 0, 0};
      } else if (dBeat <= dSkip && dBeat <= dMid) x = {std::round(b), 0, 0};
      else if (dSkip <= dMid) x = {std::floor(b) + skip, 1, 0};
      else x = {std::floor(b) + 1 / 3.0, 2, 0};
      if (n.key != 44 && even8) {  // (sixteenths)
        const double q4 = std::round(4 * b) / 4, in = q4 - std::floor(q4);
        x = {q4, in == 0 ? 0 : 1, 0};
      }
      if (x.kind < 0) continue;
      x.dt = (x.beat - b) * len;
      const long ph = form.at(x.beat);
      if (r) off[ph].push_back(x.dt);
      if (r && x.kind == 0) onBeats.push_back({x.beat, timeCurve.at(n.velocity)});
    }
    std::sort(onBeats.begin(), onBeats.end());
    for (size_t j = 0; j < idx.size(); ++j) {
      if (slot[j].kind < 0) continue;
      const long ph = form.at(slot[j].beat);
      auto it = off.find(ph);
      if ((it == off.end() || it->second.size() < 6) && std::fabs(slot[j].beat - form.top(ph)) < 1e-6)
        it = off.find(ph - 1);  // (lone ending downbeat on an 8-bar boundary: validate against preceding phrase)
      if (it == off.end() || it->second.size() < 6) { slot[j].kind = -1; ++asPlayed; continue; }
      const auto& v = it->second;
      double q = 0;
      for (double d : v) q += d * d / v.size();
      if (std::sqrt(q) > 0.06) { slot[j].kind = -1; ++asPlayed; }
    }
    // One stroke a place.
    for (size_t j = 0; j < idx.size(); ++j) {
      if (slot[j].kind < 0 || out[j].drop || notes[idx[j]].key == 44) continue;
      for (size_t k = j + 1; k < idx.size() && notes[idx[k]].t - notes[idx[j]].t < 0.25; ++k) {
        if (slot[k].kind < 0 || out[k].drop || notes[idx[k]].key == 44 || std::fabs(slot[k].beat - slot[j].beat) > 0.02) continue;
        if (notes[idx[k]].t - notes[idx[j]].t > 0.04) {  // (not a flam: the one farther from the place is played as it is)
          slot[std::fabs(slot[j].dt) <= std::fabs(slot[k].dt) ? k : j].kind = -1;
          ++asPlayed;
          if (slot[j].kind < 0) break;
          continue;
        }
        // (the bell where it is plainly the stronger; else the ride's; of two alike the one nearer its place)
        const int vj = notes[idx[j]].velocity + (notes[idx[j]].key == 53 ? -6 : 0), vk = notes[idx[k]].velocity + (notes[idx[k]].key == 53 ? -6 : 0);
        const bool keepJ = vj != vk ? vj > vk : std::fabs(slot[j].dt) <= std::fabs(slot[k].dt);
        out[keepJ ? k : j].drop = true;
        ++joined;
        if (!keepJ) break;
      }
    }
  }
  static const double kTouch = std::clamp(knob("PJ_RIDE_TOUCH", 1), 0.0, 1.0);
  const long lastBar = placeOf(notes[idx.back()].t).bar;
  int dropped = 0, moved = 0, footAhead = 0;
  long dropBar = -1;
  bool dropThis = false;
  double lo = 1e9, hi = -1e9, goLo = 0, goHi = 0;
  for (size_t j = 0; j < idx.size(); ++j) {
    const DrumPlanNote& n = notes[idx[j]];
    RideStroke& o = out[j];
    const Place p = placeOf(n.t);
    const Curve c = isRide(n.key) || n.key == 53 ? ride : curveFor(n.key);
    double db = c.at(n.velocity);
    const double follow = loud.follow(beatAt(n.t));
    goLo = std::min(goLo, follow); goHi = std::max(goHi, follow);
    const bool pattern = isTime(n.key);  // (the time-keeping strokes: ride 51/59, or hi-hat 42/46 under hatTime)
    const size_t gp = size_t(form.at(p.bar * beatsPerBar));
    const int inPhrase = form.in(std::max(0L, p.bar));
    const Groove gr = gp < grooves.size() ? grooves[gp] : Groove{};
    // The touch by the tempo (PJ_RIDE_TOUCH 1; 0: one for all tempos): a fast line flattens, the skip 6 dB under the beats to 140 a minute, 3 at
    // 220, 2 at 280, the lean with it to 0.6; and thins towards quarters, the skips left out in one bar of ten to 200, in six at 280.
    const double bpm = 60 / lenAt(n.t), touch = 1 - kTouch * (1 - (0.33 + 0.67 / (1 + std::exp((bpm - 198) / 20))));
    const double lean = kLean * gr.lean * (0.4 + 0.6 * touch);
    const Feel feel = grooves.feelAt(beatAt(n.t));
    const double skip = (kSkip + 2 * feel.sorrow + feel.tender - feel.joy) * touch;
    if (pattern && flat) {
      // The stroke's place: 1 and 3 half a lean down, 2 and 4 half up, the skip under 1 and 3.
      const double base = c.at(std::min(median, 118));
      db = base + (p.on ? (p.beat % 2 ? 0.5 : -0.5) * lean : -0.5 * std::fabs(lean) - skip);
      // (into the phrase's top: growing as what comes is louder, 0.5 dB into the same, up to 2; easing off by up to 1.5 into a
      // quiet entry, whose first beat is then no top)
      const double turn = loud.turn(form.top(form.at((p.bar + 4) * beatsPerBar)), beatsPerBar);
      if (p.on && p.beat == 0) db += inPhrase == 0 ? (turn < -0.3 ? 0.0 : 1.5) : inPhrase % 4 == 0 ? 1.0 : 0.0;
      if (inPhrase == form.phrase - 1) db += (0.5 + (turn > 0 ? 1.5 : 2.0) * turn) * (p.beat + 1) / beatsPerBar;
      db += follow;
      db += 0.5 * gauss();  // (the hand)
      // The skip before 1 or 3 (in beats 2 and 4, counted 1, 3 from 0) left out in a bar of ten (ride only, not hi-hat).
      if (p.bar != dropBar) {
        dropBar = p.bar;
        const double thin = 0.1 + (inPhrase == form.phrase - 1 ? 0.0 : 0.5 * kTouch * std::clamp((bpm - 200) / 80, 0.0, 1.0));
        dropThis = rng.uniform() < -1 + 2 * thin;
      }
      if (!hatTime && !p.on && dropThis && p.beat % 2 == 1) {
        o.drop = true;
        ++dropped;
      }
      if (quantized) {
        // (a share of the beat, 3 and 6 ms at the most: at 280 a minute half of that at 130; in the last two bars together with the band)
        const double share = kTouch > 0 ? std::min(1.0, lenAt(n.t) / 0.4) * (p.bar >= lastBar - 1 ? 0.3 : 1.0) : 1.0;
        o.dt = (p.on && p.beat % 2 ? 0.003 : 0.006) * share * gauss();
        ++moved;
      }
    } else if (pattern) {
      // Played in: its own accents; the lean if its beats are even; half the following.
      const double usual = straighten && isTime(n.key) && slot[j].kind >= 0 ? course(slot[j].beat) : -99.0;
      if (usual > -99) {
        const int beat = beatInBar(slot[j].beat);
        double want = usual + (slot[j].kind == 0 ? (beat % 2 ? 0.5 : -0.5) * lean : -0.5 * std::fabs(lean) - skip);
        const double own = db - want;  // (a third of its own; an accent, 5 dB and more over, two thirds)
        db = want + (own > 5 ? 0.35 * 5 + 0.67 * (own - 5) : std::max(-2.0, 0.35 * own)) + 0.5 * follow;
      } else {
        if (evenBeats && p.on) db += (p.beat % 2 ? 0.5 : -0.5) * lean;
        db += 0.5 * follow;
      }
    } else if (n.key == 44) {
      db += flat ? follow : 0.5 * follow;
      db += gr.kind == 's' ? 1.0 : gr.kind == 'g' ? -1.6 : 0.0;  // (the foot with the groove)
      if (quantized && p.on && p.beat % 2 == 1) {
        o.dt = (-0.012 + 0.002 * gauss()) * (kTouch > 0 ? std::clamp(lenAt(n.t) / 0.46, 0.75, 1.0) * (p.bar >= lastBar - 1 ? 0.3 : 1.0) : 1.0);
        ++footAhead;
      }
    } else {
      db += flat ? follow : 0.5 * follow;  // (the bell, stray ride under hatTime: only the band's level)
    }
    if (straighten && slot[j].kind >= 0 && !o.drop) {
      const int beat = beatInBar(slot[j].beat);
      if (n.key == 44) {
        o.dt += kStraight * (slot[j].dt + (beat % 2 ? -0.010 : 0.0));
      } else {
        o.dt += kStraight * slot[j].dt;
        ++straightened;
        spreadBefore += slot[j].dt * slot[j].dt;
        spreadAfter += (1 - kStraight) * (1 - kStraight) * slot[j].dt * slot[j].dt;
      }
    }
    o.velocity = c.vel(db);
    if (isTime(n.key) && !o.drop) { lo = std::min(lo, db); hi = std::max(hi, db); }
  }
  if (summary) {
    char buf[400];
    std::snprintf(buf, sizeof buf,
                  "the drummer's %s: %s (%zu strokes%s); 2 and 4 +%.1f dB, the skip -%.0f dB under 1 and 3; following the band %+.1f .. %+.1f dB; "
                  "%d skips left out, %d strokes loosened, the foot ahead on %d; the %s %.1f .. %.1f dB",
                  hatTime ? "hi-hat" : "ride",
                  flat ? "flat in the file, played as the drummer's" : straighten ? "played in, made straight" : "played in, its accents kept", rv.size(),
                  !flat && evenBeats ? ", its even beats leaned" : "", kLean, kSkip, goLo, goHi, dropped, moved, footAhead,
                  hatTime ? "hi-hat" : "ride", lo, hi);
    *summary = buf;
    if (straighten) {
      std::snprintf(buf, sizeof buf, "; straight on the band's beat: %d strokes, %.0f ms off it before, %.0f after (rms); %d doubles joined, %d strokes left as played",
                    straightened, 1000 * std::sqrt(spreadBefore / std::max(1, straightened)), 1000 * std::sqrt(spreadAfter / std::max(1, straightened)), joined, asPlayed);
      *summary += buf;
    }
  }
  return out;
}

PocketPlan planPocket(const std::vector<PocketNote>& written, const std::vector<DrumTempo>& tempo, double bpb,
                      const Grooves& grooves, const std::vector<double>& depth, bool latin,
                      const BandLevel& loud, std::string* summary, const BassManner* manner) {
  std::vector<PocketNote> notes = written;
  PocketPlan plan;
  plan.dt.assign(notes.size(), 0.0);
  const double kOn = knob("PJ_POCKET", 1);
  const double kTau = knobFrom("PJ_POCKET_TAU", 4, 0.25, false, "a time constant >= 0.25 beats");
  const double kKappaRaw = knobFrom("PJ_POCKET_KAPPA", 0.5, 0.0, false, "a non-negative coupling rate");
  const double kKappa = std::min(kKappaRaw, 4.0);
  if (kKappaRaw > 4.0) {
    static bool saidKappa = false;
    if (!saidKappa) {
      saidKappa = true;
      std::fprintf(stderr, "PJ_POCKET_KAPPA=%g: clamped to 4.0 for Euler stability\n", kKappaRaw);
    }
  }
  const double kSpread = knob("PJ_POCKET_SPREAD", 12), kCommon = knob("PJ_POCKET_COMMON", 6);
  if (kOn <= 0 || notes.empty() || !(bpb > 0 && std::isfinite(bpb))) return plan;
  auto tempoAt = [&](double t) { return tempoAtTimeSafe(tempo, t); };
  auto beatAt = [&](double t) { return drumBeatAt(tempo, t); };
  auto timeAt = [&](double q) { return drumTimeAt(tempo, q); };
  const size_t n = notes.size();
  std::vector<double> at(n);
  int nd = 0, nb = 0, np = 0;
  double last = 0;
  const SongForm& form = grooves.form;
  for (size_t i = 0; i < n; ++i) {
    const double b = beatAt(notes[i].t);
    if (!std::isfinite(b) || !(std::fabs(b) < kMaxPlanBeats)) return plan;
    at[i] = b;
    last = std::max(last, at[i]);
    np += notes[i].who == PocketNote::kPiano;
  }
  if (!(last >= 0 && last < kMaxPlanBeats)) return plan;
  // The pianist's left hand as the bass, by the phrase.
  std::vector<char> hand(size_t(form.at(last)) + 1, 0);  // (1 on the grid, 2 played in)
  std::vector<char> fixed(n, 0);
  for (size_t k = 0; k < hand.size(); ++k) {
    int bass = 0;
    std::vector<size_t> low;  // (a piano's notes, E3 or under, alone under C4 in their onset)
    std::set<long> bars, beatsLow, oneThree;
    for (size_t i = 0; i < n; ++i) {
      if (form.at(at[i]) != long(k)) continue;
      bass += notes[i].who == PocketNote::kBass;
      if (!notes[i].keys || notes[i].key > 52) continue;
      bool alone = true;
      for (int dir : {-1, 1})
        for (size_t j = i + dir; j < n && std::fabs(notes[j].t - notes[i].t) < 0.035; j += dir)
          if (notes[j].keys && notes[j].key < 60) alone = false;
      if (!alone) continue;
      low.push_back(i);
      const long r = std::lround(at[i]);
      if (std::fabs(at[i] - r) > 0.15) continue;
      beatsLow.insert(r);
      const double in = r - bpb * std::floor(r / bpb);
      if (in == 0 || in == 2) oneThree.insert(r);
    }
    const double span = std::min(form.top(k + 1), last + 1) - form.top(k);
    if (bass >= 8 || span < 2 * bpb) continue;
    if (beatsLow.size() < 0.7 * span && !(bpb == 4 && oneThree.size() >= 0.7 * span / 2)) continue;
    for (size_t i : low) {
      hand[k] = notes[i].who == PocketNote::kPiano ? 1 : 2;
      fixed[i] = notes[i].who != PocketNote::kPiano;
      notes[i].who = PocketNote::kBass;
    }
  }
  for (size_t i = 0; i < n; ++i) {
    nd += notes[i].who == PocketNote::kDrum;
    nb += notes[i].who == PocketNote::kBass;
  }
  if (nd < 32 || nb < 32) return plan;  // (no drummer or no bassist to agree with)
  const long beats = long(std::ceil(last)) + 2;
  // What a player leans in the file, by the phrase: the median of the strokes on the beat (the
  // bass's; the ride's, or the stick's hi-hat's), ms. A written grid has none.
  auto leans = [&](int who) {
    std::vector<std::vector<double>> o(size_t(form.at(double(beats))) + 1);
    for (size_t i = 0; i < n; ++i) {
      const PocketNote& p = notes[i];
      if (p.who != who) continue;
      if (who == PocketNote::kDrum && p.key != 51 && p.key != 59 && p.key != 53 && p.key != 42) continue;
      const double r = std::round(at[i]), off = (at[i] - r) * tempoAt(p.t).len * 1000;
      if (std::fabs(at[i] - r) < 0.15 && std::fabs(off) < 60) o[std::min(o.size() - 1, size_t(form.at(r)))].push_back(off);
    }
    std::vector<double> l(o.size(), 0.0);
    for (size_t k = 0; k < o.size(); ++k) {
      if (o[k].size() < 8) continue;
      std::nth_element(o[k].begin(), o[k].begin() + o[k].size() / 2, o[k].end());
      const double m = o[k][o[k].size() / 2];
      l[k] = m;
    }
    return l;
  };
  std::vector<double> leanB = leans(PocketNote::kBass), leanD = leans(PocketNote::kDrum);
  for (size_t k = 0; k < leanB.size(); ++k) {
    // (what the two share is the performance against its tempo map, not the pocket)
    const double drift = leanB[k] * leanD[k] > 0 ? (std::fabs(leanB[k]) < std::fabs(leanD[k]) ? leanB[k] : leanD[k]) : 0;
    for (double* l : {&leanB[k], &leanD[k]}) {
      *l -= drift;
      *l = std::fabs(*l) > 4 ? std::clamp(*l, -12.0, 12.0) : 0.0;
    }
    if (k < hand.size() && hand[k] == 2 && leanB[k] == 0) leanB[k] = 1e-6;  // (a played-in left hand: never moved)
  }
  // The pianist's role by the beat: who leads (a horn, a voice, a guitar within a bar), the line over C4.
  std::vector<int> leadN(beats + 1, 0), lineN(beats + 1, 0);
  for (size_t i = 0; i < n; ++i) {
    const long q = std::clamp(long(std::floor(at[i] + 0.1)), 0L, beats - 1);
    if (notes[i].who == PocketNote::kLead) ++leadN[q + 1];
    if (notes[i].who == PocketNote::kPiano) lineN[q + 1] += notes[i].key >= 60;
  }
  for (long q = 0; q < beats; ++q) { leadN[q + 1] += leadN[q]; lineN[q + 1] += lineN[q]; }
  auto count = [&](const std::vector<int>& v, double a, double b) { return v[std::clamp(long(b), 0L, beats)] - v[std::clamp(long(a), 0L, beats)]; };
  std::vector<double> Pq(beats);
  double P = 0, pLo = 99, pHi = -99;
  long solo = 0;
  // Interplay: how little the bassist walks and the ride keeps time, by the phrase.
  std::vector<double> inter(leanB.size(), 0.0);
  for (size_t k = 0; k < inter.size(); ++k) {
    std::set<long> bassBeats, rideBeats;
    int bassN = 0, bassOff = 0;
    for (size_t i = 0; i < n; ++i) {
      if (form.at(at[i]) != long(k)) continue;
      const long r = std::lround(at[i]);
      const bool on = std::fabs(at[i] - r) < 0.15;
      if (notes[i].who == PocketNote::kBass) { ++bassN; bassOff += !on; if (on) bassBeats.insert(r); }
      if (notes[i].who == PocketNote::kDrum && (notes[i].key == 51 || notes[i].key == 59 || notes[i].key == 42) && on) rideBeats.insert(r);
    }
    if (bassN < 8 || count(leadN, form.top(k), form.top(k + 1)) >= 8) continue;
    const double span = form.top(k + 1) - form.top(k);
    inter[k] = std::clamp((0.75 - bassBeats.size() / span) / 0.35, 0.0, 1.0) *
               std::clamp((double(bassOff) / bassN - 0.2) / 0.2, 0.0, 1.0) * std::clamp((0.9 - rideBeats.size() / span) / 0.4, 0.0, 1.0);
  }
  Rng rng(0x70c3e7);
  double wander[3] = {0, 0, 0};
  int holder = 0;
  // The course. B, D: what is added (ms); a leaning player's own offset stands in its place.
  std::vector<double> Bq(beats), Dq(beats), Uq(beats);
  for (auto* v : {&plan.ride, &plan.heard, &plan.drive, &plan.free}) v->assign(beats, 0.0);
  double B = 0, D = 0;
  std::string seq;
  int keptB = 0, keptD = 0;
  double bLo = 99, bHi = -99, dLo = 99, dHi = -99;
  for (long q = 0; q < beats; ++q) {
    const size_t ph = size_t(form.at(double(q)));
    const double ahead = timeAt(double(q)) + 0.35;  // (the tempo to come, as the swing's)
    const double len = tempoAt(ahead).len, bpm = 60 / len;
    const char kind = grooves.kindAt(double(q));
    const double four = std::fmod(q + form.lead() * bpb, 4 * bpb) / (4 * bpb);  // (through the 4 bars)
    const double here = loud.level(q - bpb, q + bpb), before = loud.level(q - 4 * bpb, q), next = loud.level(q, q + 4 * bpb);
    const double L = here > -99 ? std::clamp(here / 6, -1.0, 1.0) : 0;
    const double R = before > -99 && next > -99 ? std::clamp((next - before) / 5, -1.0, 1.0) : 0;
    const double u = std::clamp(0.8 * std::clamp((bpm - 165) / 70, -1.0, 1.0) + (kind == 'g' ? -0.6 : kind == 's' ? 0.5 : 0.0) +
                                    0.5 * L + 0.5 * R, -1.0, 1.0);
    const double climax = std::clamp((L - 0.5) / 0.4, 0.0, 1.0) * std::clamp((u - 0.5) / 0.4, 0.0, 1.0);
    const double ballad = std::clamp((85 - bpm) / 20, 0.0, 1.0);
    double s = -kSpread * u * (1 - 0.5 * climax) * (1 - 0.5 * ballad), m = kCommon * (ballad - climax);
    // (together: a straight passage, the last two bars; a Latin piece nearly)
    const double deep = size_t(q) < depth.size() ? std::clamp(depth[q], 0.0, 1.0) : 1.0;
    const double g = kOn * (latin ? 0.3 : 1.0) * (last - q < 2 * bpb ? 0.0 : 1.0) * std::min(1.0, 2 * deep);
    const Feel feel = grooves.feelAt(double(q));
    s *= g * (1 - 0.5 * feel.menace);
    m = (m + 3 * feel.sorrow) * g;
    const double lb = ph < leanB.size() ? leanB[ph] : 0, ld = ph < leanD.size() ? leanD[ph] : 0;
    const double in = ph < inter.size() ? inter[ph] : 0;
    s *= 1 - in;
    if (four * 4 * bpb < 1) holder = int(3 * rng.unit()) % 3;
    const double arc = in * 12 * g * std::sin(M_PI * four);
    double F[3];
    static const double kFree[3] = {0.5, 0.8, 1.2};
    for (int w = 0; w < 3; ++w) {  // (a slow wander, sd about 0.6, its time constant a bar)
      wander[w] += -wander[w] / bpb + 0.7 * rng.sym();
      F[w] = w == holder ? 0.0 : arc * kFree[w] * std::clamp(wander[w], -1.0, 1.0);
    }
    const double tB = m - 0.35 * s + F[0] + (manner ? g * (manner->lean - manner->follow * u) * (1 - in) : 0.0), tD = m + 0.65 * s + F[1];
    // (dx/dt over a beat, in eighths of it, tau and kappa in beats)
    for (int k = 0; k < 8; ++k) {
      const double b = lb != 0 ? lb : B, d = ld != 0 ? ld : D, c = kKappa * (b + d - 2 * m);
      B += ((lb != 0 ? 0.0 : tB) - B) / kTau / 8 - (lb != 0 ? 0.0 : c / 8);
      D += ((ld != 0 ? 0.0 : tD) - D) / kTau / 8 - (ld != 0 ? 0.0 : c / 8);
    }
    const double lim = 30 * len;  // (3 % of a beat)
    Bq[q] = std::clamp(B, -std::min(8.0, lim), std::min(8.0, lim));
    Dq[q] = std::clamp(D, -std::min(12.0, lim), std::min(12.0, lim));
    Uq[q] = u;
    const double fb = Bq[q] + lb, fd = Dq[q] + ld;
    if (np) {
      const bool leads = count(leadN, q - bpb, q + bpb) >= 2, soloing = !leads && count(lineN, q - 1, q + 3) >= 6;
      solo += soloing;
      const double tP = g * kCommon / 6 * (soloing ? 12 * (1 - four) - 8 * std::max(0.0, u) * four : leads ? -8 * u : -5 * u);
      const double tau = soloing ? 2 : 4, kp = soloing ? 0.1 : 0.4;
      for (int k = 0; k < 8; ++k) P += ((tP + m + F[2] - P) / tau - kp * (P - 0.5 * (fb + fd))) / 8;
      Pq[q] = std::clamp(P, -std::min(18.0, 1.5 * lim), std::min(18.0, 1.5 * lim));
      pLo = std::min(pLo, Pq[q]); pHi = std::max(pHi, Pq[q]);
    }
    plan.heard[q] = fb / 1000;
    plan.ride[q] = fd / 1000;
    plan.drive[q] = u;
    plan.free[q] = g;
    bLo = std::min(bLo, fb); bHi = std::max(bHi, fb); dLo = std::min(dLo, fd); dHi = std::max(dHi, fd);
    if (q == long(0.5 * (form.top(long(ph)) + form.top(long(ph) + 1)))) {  // (named by the phrase's middle)
      seq += in > 0.4 ? 'i' : fb < -2 && fd < -2 ? 'C' : fb > 2 && fd > 2 ? 'y' : fd - fb > 3 ? 'w' : fd - fb < -3 ? 'd' : '=';
      keptB += lb != 0;
      keptD += ld != 0;
    }
  }
  auto course = [&](const std::vector<double>& v, double q) {
    q = std::clamp(q, 0.0, double(beats - 1));
    const long k = std::min(beats - 2, long(q));
    return v[k] + (q - k) * (v[k + 1] - v[k]);
  };
  plan.bass.resize(beats);
  for (long q = 0; q < beats; ++q) plan.bass[q] = Bq[q] / 1000;
  if (np)
    for (double x : Pq) plan.piano.push_back(x / 1000);
  // The drummer's voices.
  auto medianOf = [&](std::initializer_list<int> keys) {
    std::vector<int> v;
    for (const PocketNote& p : notes)
      if (p.who == PocketNote::kDrum && std::find(keys.begin(), keys.end(), p.key) != keys.end()) v.push_back(p.velocity);
    std::sort(v.begin(), v.end());
    return v.empty() ? 64 : v[v.size() / 2];
  };
  const int snareMed = medianOf({37, 38, 39, 40}), kickMed = medianOf({35, 36});
  auto isTom = [](int k) { return k == 41 || k == 43 || k == 45 || k == 47 || k == 48 || k == 50; };
  auto near = [&](size_t i, double dist, auto&& f) {  // (how many notes within dist s of note i satisfy f; by time)
    int c = 0;
    for (size_t j = i; j-- > 0 && notes[i].t - notes[j].t <= dist;) c += f(notes[j]);
    for (size_t j = i + 1; j < n && notes[j].t - notes[i].t <= dist; ++j) c += f(notes[j]);
    return c;
  };
  auto bandHit = [&](size_t i) { return near(i, 0.025, [](const PocketNote& p) { return p.who != PocketNote::kDrum && p.who != PocketNote::kBass; }) >= 3; };
  auto isKick = [](const PocketNote& p) { return p.who == PocketNote::kDrum && (p.key == 35 || p.key == 36); };
  // Band beat-phase alignment for fast-tempo feathered kicks (PJ_POCKET_FAST_BOMB=1, OrchestraReview Drums #9):
  // when a file starts with a fixed lead-in (e.g. 0.5 s = 1.667 beats at 200 bpm), quarter-note walking bass
  // and feathered kicks cluster tightly around a constant fractional beat offset phase0; measure on-beat
  // alignment against phase0 (when circular concentration R >= 0.7) and allow 40 ms bass co-onset tolerance
  // so feathered quarters aren't misclassified as bombs while genuine off-beat bombs still fire. 0 restores raw grid.
  static const bool kFastBomb = knob("PJ_POCKET_FAST_BOMB", 1) > 0;
  double beatPhase0 = 0.0;
  if (kFastBomb) {
    // nb >= 32 is guaranteed above, so bass notes always populate pCnt >= 32.
    double cSum = 0.0, sSum = 0.0;
    int pCnt = 0;
    for (size_t i = 0; i < n; ++i)
      if (notes[i].who == PocketNote::kBass) {
        const double ang = 2.0 * M_PI * (at[i] - std::floor(at[i]));
        cSum += std::cos(ang);
        sSum += std::sin(ang);
        ++pCnt;
      }
    if (pCnt > 0 && std::hypot(cSum, sSum) / pCnt >= 0.70) {
      beatPhase0 = std::atan2(sSum, cSum) / (2.0 * M_PI);
      if (beatPhase0 < 0.0) beatPhase0 += 1.0;
    }
  }
  int feathers = 0, bombs = 0, comps = 0, accents = 0, fills = 0;
  std::vector<size_t> toms, strong;  // (strong: the snare's accents, the bass drum's bombs, the crashes with either or with the band)
  for (size_t i = 0; i < n; ++i) {
    const PocketNote& p = notes[i];
    if (p.who == PocketNote::kOther || p.who == PocketNote::kLead) continue;
    if (p.who == PocketNote::kPiano) {  // (locked on a hit of two others or more and a drum)
      const bool hit = near(i, 0.025, [](const PocketNote& x) { return x.who == PocketNote::kOther || x.who == PocketNote::kLead; }) >= 2 &&
                       near(i, 0.025, [](const PocketNote& x) { return x.who == PocketNote::kDrum && (x.key <= 40 || x.key == 49 || x.key == 57); }) >= 1;
      const long q = std::clamp(long(at[i]), 0L, beats - 1);
      const bool leads = count(leadN, q - bpb, q + bpb) >= 2, soloing = !leads && count(lineN, q - 1, q + 3) >= 6;
      plan.dt[i] = hit ? 0.0 : course(Pq, at[i]) / 1000 * (soloing && p.key < 60 ? 0.5 : 1.0);
      continue;
    }
    if (p.who == PocketNote::kBass) {
      double o = course(p.dead ? Dq : Bq, at[i]);
      if (manner && manner->four != 0 && !p.dead) {  // (4 another few ms)
        const double r = std::round(at[i]), in = r - bpb * std::floor(r / bpb);
        if (std::fabs(at[i] - r) < 0.15 && in == bpb - 1) o += kOn * manner->four;
      }
      plan.dt[i] = fixed[i] ? 0.0 : o / 1000;
      continue;
    }
    const double d = course(Dq, at[i]), b = course(Bq, at[i]);
    // (a limb's own place goes with how free the players are, none in the last two bars, a third in a Latin piece, and with the beat's
    // length: as it is at 130 a minute, half at 260 and over. PJ_POCKET_LIMBS 0: the same everywhere)
    static const bool kLimbs = knob("PJ_POCKET_LIMBS", 1) > 0;
    const double beatLen = tempoAt(p.t).len, limb = kOn * (kLimbs ? std::min(1.0, course(plan.free, at[i])) * std::clamp(beatLen / 0.46, 0.5, 1.2) : 1.0);
    double o = d;
    if (p.key == 44) {
      o = std::min(0.4 * d, 0.0);
    } else if (p.key >= 37 && p.key <= 40) {
      if (p.brush && p.key == 40) continue;  // (the held swirl)
      const bool accent = p.velocity >= snareMed + 18 || (p.velocity >= snareMed && bandHit(i));
      o = accent ? std::min(d, 0.0) - 2 * limb : d + 4 * limb;
      ++(accent ? accents : comps);
      if (accent) strong.push_back(i);
    } else if (isKick(p)) {
      const double shifted = at[i] - beatPhase0;
      const double f = shifted - std::floor(shifted);
      // (on the beat: on the file's/band's grid, or sounding with a bass note: a file whose grid is not the
      // music's (begun at 0.5 s, an unmarked pickup) still has its kicks with the walking bass, feathered)
      const double bassWin = kFastBomb ? 0.040 : 0.025;
      const bool on = f < 0.15 || f > 0.85 || near(i, bassWin, [](const PocketNote& x) { return x.who == PocketNote::kBass; }) >= 1;
      const bool bomb = p.velocity >= kickMed + 12 || (!on && p.velocity >= kickMed);
      if (bomb) { o = std::min(d, 0.0) - 5 * limb; ++bombs; strong.push_back(i); }
      else {  // (feathered: with the bassist, who may lean in the file)
        const size_t ph = size_t(form.at(at[i]));
        o = b + (ph < leanB.size() && ph < leanD.size() && leanD[ph] == 0 ? leanB[ph] : 0);
        ++feathers;
      }
    } else if (p.key == 49 || p.key == 57 || p.key == 52 || p.key == 55) {
      const bool hit = near(i, 0.025, isKick) || bandHit(i);
      o = hit ? std::min(d, 0.0) - 5 * limb : d;
      if (hit) strong.push_back(i);
    } else if (isTom(p.key)) {
      toms.push_back(i);
    }
    if (kLimbs) o = std::clamp(o, -std::min(12.0, 30 * beatLen), std::min(12.0, 30 * beatLen));  // (3 % of a beat)
    plan.dt[i] = o / 1000;
  }
  // The hits are met: where a strong stroke falls with a chord of the band's (three notes or more), or the bass drum's bomb on a beat
  // with a bass note, the drums, the pianist's chord and the bassist strike as one, at one offset: the drummer's, 2 ms ahead of the
  // beat; with two horns or more in it (who are not moved) no farther ahead than that. (Each by its own rule they were a flam of up to 17 ms.)
  static const double kMeet = std::clamp(knob("PJ_POCKET_MEET", 1), 0.0, 1.0);
  int met = 0;
  double metUntil = -1;
  if (kMeet > 0)
    for (size_t i : strong) {
      const bool band = bandHit(i);
      const auto low = [&](const PocketNote& x) { return x.who == PocketNote::kBass && !x.dead; };
      const double off = std::fabs(at[i] - beatPhase0 - std::round(at[i] - beatPhase0));
      if (!band && !(isKick(notes[i]) && off < 0.15 && near(i, 0.025, low) > 0)) continue;
      const bool horns = near(i, 0.025, [](const PocketNote& x) { return x.who == PocketNote::kOther || x.who == PocketNote::kLead; }) >= 2;
      const bool snare = notes[i].key >= 37 && notes[i].key <= 40;
      if (snare && !horns && notes[i].velocity < snareMed + 18) continue;  // (a comping stroke with a comping chord: each its own lean)
      const double to = (horns ? 0.0 : std::max(-6.0, std::min(course(Dq, at[i]), 0.0))) / 1000 - 0.002 * kOn;
      plan.dt[i] += kMeet * (to - plan.dt[i]);
      const auto meet = [&](size_t j) {
        if (fixed[j] || !((band && notes[j].who == PocketNote::kPiano) || low(notes[j]))) return;
        plan.dt[j] += kMeet * (to - plan.dt[j]);
      };
      for (size_t j = i; j-- > 0 && notes[i].t - notes[j].t <= 0.025;) meet(j);
      for (size_t j = i + 1; j < n && notes[j].t - notes[i].t <= 0.025; ++j) meet(j);
      if (notes[i].t > metUntil) { ++met; metUntil = notes[i].t + 0.05; }
    }
  for (size_t a = 0; a < toms.size();) {  // (a fill: three toms or more, under 0.4 s apart)
    size_t z = a;
    while (z + 1 < toms.size() && notes[toms[z + 1]].t - notes[toms[z]].t < 0.4) ++z;
    if (z - a >= 2) {
      ++fills;
      const double t0 = notes[toms[a]].t, t1 = notes[toms[z]].t;
      const double u = Uq[std::clamp(long(at[toms[z]]), 0L, beats - 1)];
      for (size_t k = a; k <= z; ++k)
        plan.dt[toms[k]] += kOn * 0.008 * (u >= 0 ? -1 : 1) * std::sin(M_PI * (notes[toms[k]].t - t0) / std::max(1e-6, t1 - t0));
    }
    a = z + 1;
  }
  if (summary) {
    char buf[512];
    *summary = "the pocket, agreed by the director, the drummer and the bassist, by 8 bars (w wide: the bass early, the drummer behind; d driven: "
               "the drummer early; C both early; y both behind; i interplay; = together): ";
    *summary += seq;
    std::snprintf(buf, sizeof buf,
                  "; the bass %+.1f .. %+.1f ms, the ride %+.1f .. %+.1f; "
                  "a lean of the file's own kept: the bass's in %d phrases, the drummer's in %d; the bass drum feathered with the bass %d times, %d bombs; "
                  "the snare comping behind %d times, %d accents; %d tom fills; %d hits met",
                  bLo, bHi, dLo, dHi, keptB, keptD, feathers, bombs, comps, accents, fills, met);
    *summary += buf;
    if (const int hands = int(std::count_if(hand.begin(), hand.end(), [](char x) { return x > 0; }))) {
      std::snprintf(buf, sizeof buf, "; the pianist's left hand is the bass in %d phrases%s", hands,
                    std::count(hand.begin(), hand.end(), 2) ? " (played in: kept, the drummer answers)" : "");
      *summary += buf;
    }
    if (np) {
      std::snprintf(buf, sizeof buf, "; the pianist %+.1f .. %+.1f ms, soloing in %.0f %% of the beats", pLo, pHi, 100.0 * solo / beats);
      *summary += buf;
    } else {
      *summary += "; no pianist on the grid (one who played it in keeps the file's times)";
    }
  }
  return plan;
}

std::vector<BassChoice> planBassChoices(const std::vector<BassPlayed>& bass, const std::vector<double>& ride, double activity, bool onGrid, const std::vector<DrumTempo>& tempo,
                                        double bpb, const Grooves& grooves, const std::vector<double>& depth,
                                        const std::vector<double>& strong, std::string* summary) {
  std::vector<BassChoice> out;
  static const double kAdd = knob("PJ_BASS_SKIPS", 1), kOwn = knob("PJ_BASS_OWNDEAD", 1), kDead = knob("PJ_BASS_DEADS", 1),
                      kOmit = knob("PJ_BASS_OMIT", 1);
  if (bass.size() < 32 || !(bpb > 0 && std::isfinite(bpb))) return out;
  auto tempoAt = [&](double t) { return tempoAtTimeSafe(tempo, t); };
  const size_t n = bass.size();
  std::vector<double> at(n);
  std::vector<int> vel;
  for (size_t i = 0; i < n; ++i) {
    const double b = drumBeatAt(tempo, bass[i].t);
    if (!std::isfinite(b) || !(std::fabs(b) < kMaxPlanBeats)) return out;
    at[i] = b;
    vel.push_back(bass[i].velocity);
  }
  std::sort(vel.begin(), vel.end());
  const int med = vel[vel.size() / 2];
  const double last = at.back();
  if (!(last >= 0 && last < kMaxPlanBeats)) return out;
  Rng rng(streamSeed(Stream::kBassChoices));  // (one plan a render; was the literal 0x5c1b: re-rolled)
  int added = 0, own = 0, muted = 0, omitted = 0, thumps = 0;
  double excite = 0, exciteAt = 0;
  // (decided before the piece: the share of the bars with a dead note)
  const double tempo0 = 60 / tempoAt(bass[n / 2].t).len;
  const double barShare = kAdd * std::clamp(0.37 * (tempo0 < 110 ? 0.85 : tempo0 > 180 ? 0.65 : 1.0) *
                                                std::clamp(1 + 0.35 * std::log2(std::max(0.2, activity) / 4.2), 0.75, 1.3), 0.15, 0.55);
  for (long k = 0; k <= grooves.form.at(last); ++k) {
    const double from = grooves.form.top(k), to = grooves.form.top(k + 1);
    const char kind = grooves.kindAt(from);
    std::set<long> beats;
    for (size_t i = 0; i < n; ++i)
      if (at[i] >= from && at[i] < to && std::fabs(at[i] - std::round(at[i])) < 0.15) beats.insert(std::lround(at[i]));
    if (beats.size() < 0.6 * (to - from)) continue;  // (not walking: the line is a melody, or in two)
    struct Cand { size_t i; double score; };
    std::vector<Cand> skips, weak, shifts;
    std::vector<size_t> his;
    for (size_t i = 1; i < n; ++i) {
      if (at[i] < from || at[i] >= to || last - at[i] < 2 * bpb) continue;
      const double f = at[i] - std::floor(at[i]), len = tempoAt(bass[i].t).len, bpm = 60 / len;
      if (bpm < 90 || bpm > 240) continue;
      const bool next = i + 1 < n && at[i + 1] - at[i] < 0.5 && std::fabs(at[i + 1] - std::round(at[i + 1])) < 0.15;
      if (f > 0.55 && f < 0.85 && next && (bass[i].velocity <= med - 6 || bass[i].off - bass[i].t < 0.22 * len)) his.push_back(i);
      if (f > 0.55 && f < 0.85 && !(next && his.size() && his.back() == i)) his.push_back(n);  // (his, but a full note)
      const double r = std::round(at[i]);
      if (std::fabs(at[i] - r) > 0.12) continue;
      const double gap = at[i] - at[i - 1], after = i + 1 < n ? at[i + 1] - at[i] : 9;
      static const double kInto = knob("PJ_BASS_SKIP_13", 1.25);
      const int step = std::abs(bass[i].key - bass[i - 1].key), away = i + 1 < n ? std::abs(bass[i + 1].key - bass[i].key) : 0;
      const long beat = long(r - bpb * std::floor(r / bpb));
      const bool plain = gap > 0.85 && gap < 1.15;
      if (plain && step > 0) skips.push_back({i, beat % 2 == 0 ? kInto : 1.0});  // (in order; its weight)
      if (plain && after > 0.85 && after < 1.15 && beat % 2 == 1 && r - from > bpb && to - r > 1.5) {
        weak.push_back({i, rng.unit() + (beat == bpb - 1 ? 0.15 : 0.0)});
        if (away >= 7) shifts.push_back({i, away + rng.unit()});
      }
    }
    std::vector<Cand> mine;  // (the softest three)
    for (size_t i : his)
      if (i < n) mine.push_back({i, double(bass[i].velocity) + rng.unit()});
    std::sort(mine.begin(), mine.end(), [](const Cand& a, const Cand& b) { return a.score < b.score; });
    for (size_t j = 0; j < mine.size() && j < size_t(std::lround(3 * kOwn)); ++j) { out.push_back({BassChoice::kDead, mine[j].i, 0, 0}); ++own; }
    auto best = [](std::vector<Cand>& v) { std::sort(v.begin(), v.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; }); };
    best(weak); best(shifts);
    std::vector<double> taken;
    auto near = [&](size_t i, double d) { for (double q : taken) if (std::fabs(q - at[i]) < d) return true; return false; };
    if (onGrid && !shifts.empty() && rng.unit() < 0.8 * kDead) {
      out.push_back({BassChoice::kDead, shifts[0].i, 0, 0});
      taken.push_back(at[shifts[0].i]);
      ++muted;
    }
    if (onGrid && kind != 's' && rng.unit() < 0.5 * kOmit)
      for (const Cand& x : weak)
        if (const double half = 0.5 * tempoAt(bass[x.i].t).len; !near(x.i, 4) && std::upper_bound(strong.begin(), strong.end(), bass[x.i].t + half) ==
                                                                                     std::lower_bound(strong.begin(), strong.end(), bass[x.i].t - half)) { out.push_back({BassChoice::kOmit, x.i, 0, 0}); taken.push_back(at[x.i]); ++omitted; break; }
    if (kind == 'g' || his.size() >= 3) continue;
    const double share = std::clamp(barShare * (kind == 's' ? 1.4 : 1.0), 0.0, 0.8);
    // (walked through in order: a beat's chance by the bars' share, its weight and what was just played)
    std::map<long, int> inBar;
    for (const Cand& x : skips) {
      const double beatAt = at[x.i] - 1;
      excite *= std::exp(-std::max(0.0, beatAt - exciteAt) / 4);
      exciteAt = std::max(exciteAt, beatAt);
      const long bar = long(std::floor((at[x.i] - 0.5) / bpb));
      const int had = inBar.count(bar) ? inBar[bar] : 0;
      if (had >= 2 || near(x.i, 0.5)) continue;
      // (a bar's first: share over its four chances, the clusters' mean taken out; its second: 0.3 over the rest)
      const double p = had ? 0.3 / 2 : 1 - std::pow(1 - share, x.score / (1.125 * bpb)) ;
      if (rng.unit() >= p * (0.8 + 0.8 * excite)) continue;
      excite = std::min(1.5, excite + 0.6);
      ++inBar[bar];
      taken.push_back(at[x.i]);
      ++added;
      const size_t q = size_t(std::max(0.0, beatAt));
      const double len = tempoAt(bass[x.i].t).len;
      const double r = depth.empty() ? 2.0 : 1 + (drummerSwing(60 / len) - 1) * (q < depth.size() ? depth[q] : 1.0);
      double t = bass[x.i].t - len / (1 + r);
      for (auto it = std::lower_bound(ride.begin(), ride.end(), t - 0.12 * len); it != ride.end() && *it < t + 0.12 * len; ++it) { t = *it; break; }
      static const double kThumps = knob("PJ_BASS_THUMPS", 1);
      const bool thump = rng.unit() < kThumps * (kind == 's' ? 1 / 3.0 : 1 / 12.0);
      thumps += thump;
      out.push_back({thump ? BassChoice::kThump : BassChoice::kAdd, x.i, t, std::clamp(int(0.45 * bass[x.i].velocity + 3 * rng.sym()), 12, 70)});
    }
  }
  if (summary && !out.empty()) {
    char buf[400];
    std::snprintf(buf, sizeof buf, "the bassist's choices: %d dead notes added on the third partial (%d of them thumps on the body; in %.0f %% of the walking bars by the director's plan), %d of the file's skip notes played dead, %d quarters muted before a shift, %d left out (%s)",
                  added, thumps, 100 * barShare, own, muted, omitted, onGrid ? "a part on the grid" : "played in: its notes kept");
    *summary = buf;
  }
  return out;
}

std::vector<int> planLineWeight(const std::vector<BassPlayed>& line, const std::vector<DrumTempo>& tempo, const std::vector<double>& depth,
                                int* accented, int* ghosted) {
  static const double kOn = knob("PJ_LINE_WEIGHT", 1), kUp = knob("PJ_LINE_OFF_DB", 1.5), kDown = knob("PJ_LINE_ON_DB", -2.5);
  const size_t n = line.size();
  std::vector<int> out(n);
  std::vector<double> at(n), ln(n);
  double sum = 0, sq = 0;
  for (size_t i = 0; i < n; ++i) {
    out[i] = line[i].velocity;
    const double b = drumBeatAt(tempo, line[i].t);
    if (!std::isfinite(b)) return out;
    at[i] = b;
    ln[i] = drumLenAt(tempo, line[i].t);
    sum += line[i].velocity;
    sq += line[i].velocity * line[i].velocity;
  }
  if (kOn <= 0 || n < 8) return out;
  auto place = [&](size_t i) {  // (0 on the beat, 1 the off-beat, -1 neither)
    const double f = at[i] - std::floor(at[i]);
    return f < 0.15 || f > 0.88 ? 0 : f > 0.45 && f < 0.82 ? 1 : -1;
  };
  auto joined = [&](size_t i) { const double d = at[i + 1] - at[i]; return d > 0.25 && d < 0.8; };
  // Exclude entire even runs (>= 2 consecutive gaps < 0.4 beats), including their first and last notes.
  std::vector<char> inRun(n, 0);
  for (size_t i = 0; i + 2 < n;) {
    if (at[i + 1] - at[i] < 0.4 && at[i + 2] - at[i + 1] < 0.4) {
      size_t j = i + 2;
      while (j + 1 < n && at[j + 1] - at[j] < 0.4) ++j;
      for (size_t k = i; k <= j; ++k) inRun[k] = 1;
      i = j + 1;
    } else {
      ++i;
    }
  }
  double von = 0, vof = 0;
  int non = 0, nof = 0;
  std::vector<char> in(n, 0);
  for (size_t i = 0; i < n; ++i) {
    const bool l = i > 0 && joined(i - 1), r = i + 1 < n && joined(i);
    if (!(l || r) || inRun[i] || place(i) < 0) continue;
    in[i] = 1;
    if (place(i)) { vof += line[i].velocity; ++nof; } else { von += line[i].velocity; ++non; }
  }
  if (non < 4 || nof < 4) return out;
  const double sd = std::sqrt(std::max(0.0, sq / n - sum / n * (sum / n)));
  const double share = sd < 8 ? 1.0 : vof / nof > von / non ? 0.0 : 0.5;
  for (size_t a = 0; a < n;) {  // (by phrase: a gap of a beat or more from a note's end)
    size_t z = a;
    while (z + 1 < n && line[z + 1].t - line[z].off < ln[z]) ++z;
    size_t top = a;
    for (size_t i = a; i <= z; ++i)
      if (line[i].key > line[top].key) top = i;
    for (size_t i = a; i <= z; ++i) {
      if (!in[i]) continue;
      const size_t q = size_t(std::max(0.0, at[i]));
      const double deep = q < depth.size() ? std::clamp(depth[q], 0.0, 1.0) : 1.0;
      if (deep < 0.3) continue;
      const bool off = place(i) == 1;
      if (!off && (i == a || i == z || i == top || line[i].off - line[i].t >= 0.9 * ln[i])) continue;
      const double db = (off ? kUp : kDown) * kOn * share * std::min(1.0, 2 * deep);
      const int v = std::clamp(int(std::lround(line[i].velocity * std::pow(10.0, db / 33.3))), 1, 127);
      if (v != out[i]) ++*(off ? accented : ghosted);
      out[i] = v;
    }
    a = z + 1;
  }
  return out;
}

std::vector<AddedFoot> planFeet(const std::vector<DrumPlanNote>& notes, const std::vector<DrumTempo>& tempo, double bpb) {
  std::vector<AddedFoot> out;
  static const double kOn = knob("PJ_HAT_FEET", 1);
  if (kOn <= 0 || !(bpb == 4)) return out;
  std::map<long, int> rides;  // (a bar's strokes)
  std::vector<double> level;
  const Curve ride = curveFor(51), foot = curveFor(44);
  double end = 0;
  bool brushes = false;
  for (const DrumPlanNote& n : notes) {
    const double b = drumBeatAt(tempo, n.t);
    if (!std::isfinite(b) || !(std::fabs(b) < kMaxPlanBeats)) return {};
    end = std::max(end, b);
    if (!n.drum) continue;
    brushes |= n.kit == Kit::kBrush;
    if (n.key == 42 || n.key == 44 || n.key == 46) return {};  // (the file has its hi-hat)
    if (n.key == 51 || n.key == 59) ++rides[long(std::floor((b + 0.12) / bpb))], level.push_back(ride.at(n.velocity));
  }
  if (level.size() < 16) return out;
  std::nth_element(level.begin(), level.begin() + long(level.size() / 2), level.end());
  const int velocity = foot.vel(level[level.size() / 2] - (brushes ? 9 : 4));
  const long last = long(std::floor((end + 0.12) / bpb));
  for (const auto& [bar, n] : rides)
    if (n >= 3 && bar >= 0 && bar < last)
      for (int q : {1, 3}) out.push_back({drumTimeAt(tempo, bar * bpb + q), bar * bpb + q, velocity});
  return out;
}

std::vector<double> planFills(const std::vector<DrumPlanNote>& drums, const std::vector<DrumTempo>& tempo, const SongForm& form, const BandLevel& loud,
                           std::string* summary) {
  std::vector<double> out(drums.size(), 0.0);
  static const double kShape = std::clamp(knob("PJ_FILL_SHAPE", 1), 0.0, 2.0);
  const double bpb = form.bar;
  if (kShape <= 0 || !(bpb > 0)) return out;
  const auto isTom = [](int k) { return k == 41 || k == 43 || k == 45 || k == 47 || k == 48 || k == 50; };
  std::vector<std::pair<double, size_t>> run;  // (beat, note)
  double end = 0;
  for (size_t i = 0; i < drums.size(); ++i) {
    const double b = drumBeatAt(tempo, drums[i].t);
    if (!std::isfinite(b) || !(std::fabs(b) < kMaxPlanBeats)) return out;
    end = std::max(end, b);
    if (drums[i].drum && drums[i].velocity > 0 && (isTom(drums[i].key) || drums[i].key == 38 || drums[i].key == 40)) run.push_back({b, i});
  }
  std::stable_sort(run.begin(), run.end(), [](const auto& a, const auto& b) { return a.first < b.first; });
  struct Fill { size_t a, z; double line; };
  std::vector<Fill> fills;
  std::set<long> tomBars;
  for (const auto& [b, i] : run)
    if (isTom(drums[i].key)) tomBars.insert(long(std::floor(b / bpb + 1e-6)));
  if (tomBars.size() > 2 && tomBars.size() * 3.0 >= end / bpb) return out;  // (the groove's own drums)
  for (size_t a = 0; a < run.size();) {
    size_t z = a;
    while (z + 1 < run.size() && run[z + 1].first - run[z].first < 0.55) ++z;
    int toms = 0, lo = 127, hi = 0, strokes = 1;
    for (size_t k = a; k <= z; ++k) {
      const DrumPlanNote& d = drums[run[k].second];
      toms += isTom(d.key);
      lo = std::min(lo, d.velocity), hi = std::max(hi, d.velocity);
      strokes += k > a && run[k].first - run[k - 1].first > 0.05;
    }
    const double line = std::ceil(run[z].first / bpb - 0.02) * bpb;  // (the bar line it leads to)
    if (strokes >= 3 && toms >= 2 && hi - lo <= 6 && run[z].first - run[a].first <= bpb + 0.1 && line - run[z].first <= 1.05) fills.push_back({a, z, line});
    a = z + 1;
  }
  int up = 0, down = 0;
  for (const Fill& f : fills) {
    const bool softer = loud.turn(f.line, bpb) < -0.3;
    ++(softer ? down : up);
    const double b0 = run[f.a].first, b1 = run[f.z].first;
    for (size_t k = f.a; k <= f.z; ++k) {
      const auto& [b, i] = run[k];
      const double u = (b - b0) / std::max(0.1, b1 - b0), beat = std::fabs(b - std::round(b)) < 0.06 ? 1.0 : -1.0;
      out[i] = kShape * ((softer ? -4 * u : 5 * u - 4) + beat);
    }
  }
  if (summary && up + down > 0) *summary = "tom fills shaped: " + std::to_string(up) + " grow into what follows, " + std::to_string(down) + " fall into it";
  return out;
}

std::vector<StraightMove> planStraight(const std::vector<StraightNote>& notes, const std::vector<DrumTempo>& tempo, const SongForm& form,
                                       const BandLevel& loud, std::string* summary) {
  std::vector<StraightMove> out(notes.size());
  for (size_t i = 0; i < notes.size(); ++i) out[i] = {0, notes[i].off, notes[i].velocity};
  static const double kOn = knob("PJ_STRAIGHT", 1), kAir = knob("PJ_BASS_AIR", 1);
  std::vector<double> at(notes.size());
  double end = 0;
  for (size_t i = 0; i < notes.size(); ++i) {
    at[i] = drumBeatAt(tempo, notes[i].t);
    if (!std::isfinite(at[i]) || std::fabs(at[i]) >= kMaxPlanBeats) return out;
    end = std::max(end, at[i]);
  }
  if (kOn <= 0 || notes.empty()) return out;
  const auto lenAt = [&](double b) { return drumTimeAt(tempo, b + 1) - drumTimeAt(tempo, b); };
  const auto isKick = [](int k) { return k == 35 || k == 36; };
  const auto isSnare = [](int k) { return k >= 37 && k <= 40; };
  // The phrases' levels, dB for the kit.
  std::vector<double> level(size_t(form.at(end)) + 2, 0.0);
  for (size_t k = 0; k < level.size(); ++k)
    if (const double lv = loud.level(form.top(long(k)), form.top(long(k) + 1)); lv > -99) level[k] = lv;
  const auto kitDb = [&](double b) {
    const size_t k = size_t(form.at(b));
    const auto db = [&](size_t j) { return std::clamp(0.4 * level[std::min(j, level.size() - 1)], -1.5, 1.5); };
    const double u = std::clamp((b - (form.top(long(k) + 1) - form.bar)) / form.bar, 0.0, 1.0);
    return db(k) + (db(k + 1) - db(k)) * u * u * (3 - 2 * u);
  };
  // The drift, by the beat: tied to 0 at each phrase's first beat.
  Rng rng(streamSeed(Stream::kStraightTime));
  const auto normal = [&] { return rng.sym() + rng.sym() + rng.sym(); };  // (SD 1, never over 3)
  std::vector<double> drift(size_t(end) + 2 + size_t(form.phrase * form.bar), 0.0);
  double fast = 0, slow = 0;
  for (size_t q = 0; q < drift.size(); ++q) {
    const double len = std::clamp(lenAt(double(q)), 0.1, 4.0), a = std::exp(-len / 5), b = std::exp(-len / 20);
    fast = a * fast + std::sqrt(1 - a * a) * normal();
    slow = b * slow + std::sqrt(1 - b * b) * normal();
    drift[q] = fast + slow;
  }
  double power = 0;
  for (long k = 0; form.top(k) < double(drift.size()); ++k) {
    const size_t a = size_t(form.top(k)), z = std::min(drift.size() - 1, size_t(form.top(k + 1)));
    const double d0 = drift[a], d1 = drift[z];
    for (size_t q = a; q < z; ++q) drift[q] -= d0 + (d1 - d0) * double(q - a) / double(z - a), power += drift[q] * drift[q];
    if (z + 1 == drift.size()) { drift[z] = 0; break; }
  }
  const double unit = power > 0 ? 0.003 / std::sqrt(power / drift.size()) : 0;
  const auto free = [&](double b) {  // (how much of the chance and the drift: by the tempo; tighter where the band is full)
    const double lv = level[std::min(level.size() - 1, size_t(form.at(b)))];
    return kOn * (1 - 0.25 * std::clamp((60 / lenAt(b) - 100) / 50, 0.0, 1.0)) * (1 - 0.3 * std::clamp(lv / 3, 0.0, 1.0));
  };
  const auto driftAt = [&](double b) {
    const double q = std::clamp(b, 0.0, double(drift.size() - 2));
    const size_t k = size_t(q);
    return std::clamp(unit * (drift[k] + (q - k) * (drift[k + 1] - drift[k])), -0.008, 0.008);
  };
  // The kit's strokes.
  std::map<int, std::map<int, int>> kinds;  // (a drum's velocities, each how often)
  std::vector<int> snares;
  for (const StraightNote& n : notes)
    if (!n.bass) {
      ++kinds[n.key][n.velocity];
      if (isSnare(n.key)) snares.push_back(n.velocity);
    }
  std::map<int, bool> flatKey;  // (three velocities make nine tenths of its strokes)
  for (const auto& [key, v] : kinds) {
    std::vector<int> c;
    int all = 0, most = 0;
    for (const auto& [vel, k] : v) c.push_back(k), all += k;
    std::sort(c.rbegin(), c.rend());
    for (size_t i = 0; i < c.size() && i < 3; ++i) most += c[i];
    flatKey[key] = most >= 0.9 * all;
  }
  if (!snares.empty()) std::nth_element(snares.begin(), snares.begin() + long(snares.size() / 2), snares.end());
  const double usual = snares.empty() ? 0 : snares[snares.size() / 2];
  std::vector<double> backbeats;  // (beats)
  double wander = 0, handAt = -1, hand = 0, lo = 0, hi = 0;
  for (size_t i = 0; i < notes.size(); ++i) {
    const StraightNote& n = notes[i];
    if (n.bass) continue;
    const double in = at[i] - form.bar * std::floor((at[i] + 0.06) / form.bar), sixteenth = in * 4 - std::floor(in + 0.06) * 4;
    const bool flat = flatKey[n.key], back = isSnare(n.key) && n.velocity >= 0.85 * usual && std::fabs(in - std::round(in)) < 0.06 && std::round(in) >= 1;
    double db = kitDb(at[i]);
    lo = std::min(lo, db), hi = std::max(hi, db);
    if (flat && isKick(n.key)) db += sixteenth > 2.3 || (sixteenth > 0.3 && sixteenth < 1.7) ? -1.5 : sixteenth > 1.7 ? -1.0 : in < 0.3 ? 0.5 : std::fabs(in - 2) < 0.3 ? 0.3 : 0.0;
    if (back) {
      if (backbeats.empty() || at[i] - backbeats.back() > 0.1) {
        backbeats.push_back(at[i]);
        wander = 0.8 * wander + 0.6 * normal();
      }
      if (flat) db += 0.35 * (wander + normal());
    }
    out[i].velocity = drumVelocity(n.key, n.velocity, kOn * db);
    // (what the hands strike at once has one chance, the feet their own)
    double own = 0.002 * std::clamp(normal(), -2.0, 2.0);
    if (!isKick(n.key) && n.key != 44) {
      if (std::fabs(n.t - handAt) < 0.002) own = hand;
      handAt = n.t, hand = own;
    }
    out[i].dt = free(at[i]) * (driftAt(at[i]) + own);
  }
  // The bass: the same drift, and air before the backbeat.
  int airs = 0;
  size_t next = 0;
  std::vector<size_t> bass;
  for (size_t i = 0; i < notes.size(); ++i)
    if (notes[i].bass) bass.push_back(i);
  for (size_t j = 0; j < bass.size(); ++j) {
    const size_t i = bass[j];
    out[i].dt = free(at[i]) * driftAt(at[i]);
    const double len = lenAt(at[i]), off = drumBeatAt(tempo, notes[i].off);
    while (next < backbeats.size() && backbeats[next] < at[i] + 0.25) ++next;
    if (kAir <= 0 || next == backbeats.size() || 60 / len < 80 || level[std::min(level.size() - 1, size_t(form.at(at[i])))] < -1) continue;
    const double gap = kAir * std::clamp(0.1 * len, 0.03, 0.06) / len, stroke = backbeats[next];
    if (off <= stroke - gap || off > stroke + 0.55 || off - at[i] >= form.bar - 0.1) continue;
    if (j + 1 < bass.size() && notes[bass[j + 1]].t < notes[i].off - 0.005) continue;  // (a slur, a double stop)
    out[i].off = std::max(notes[i].t + 0.03, drumTimeAt(tempo, stroke - gap));
    ++airs;
  }
  if (summary) {
    char buf[200];
    std::snprintf(buf, sizeof buf, "straight time: the kit %+.1f .. %+.1f dB by the phrase, its drift shared with the bass (%d notes), %d of them let go before the backbeat",
                  lo, hi, int(bass.size()), airs);
    *summary = buf;
  }
  return out;
}

std::vector<SetupStroke> planSetups(const std::vector<HornNote>& horns, const std::vector<DrumPlanNote>& drums, const std::vector<DrumTempo>& tempo,
                                    double bpb, const std::vector<double>& depth, std::string* summary) {
  std::vector<SetupStroke> out;
  static const double kOn = knob("PJ_SETUPS", 1);
  if (kOn <= 0 || !(bpb > 0 && std::isfinite(bpb))) return out;
  const auto beatAt = [&](double t) { return drumBeatAt(tempo, t); };
  const auto isKick = [](int k) { return k == 35 || k == 36; };
  const auto isSnare = [](int k) { return k == 38 || k == 40; };
  const auto fills = [&](const DrumPlanNote& d, double b) {  // (the snare, a tom, a bass drum off the beat; not a ghost)
    const bool tom = d.key == 41 || d.key == 43 || d.key == 45 || d.key == 47 || d.key == 48 || d.key == 50;
    return d.velocity >= 40 && (isSnare(d.key) || tom || (isKick(d.key) && std::fabs(b - std::round(b)) > 0.15));
  };
  Rng rng(streamSeed(Stream::kDrumSetup));
  int figures = 0, filled = 0, kicks = 0, raised = 0;
  double before = -1e9, quiet = -1e9;  // (the last set-up's beat; where the last note of all before this one ends, beats)
  std::string where;
  for (size_t a = 0, z; a < horns.size(); a = z) {
    // (from a to z: one figure's notes, or one other note)
    const double b0 = beatAt(horns[a].t);
    if (!std::isfinite(b0) || !(std::fabs(b0) < kMaxPlanBeats)) return out;
    double end = beatAt(horns[a].off), lastOn = b0;
    size_t last = a;
    int top = horns[a].velocity;
    for (z = a + 1; horns[a].loud && z < horns.size() && horns[z].loud; ++z) {
      const double b = beatAt(horns[z].t);
      if (b - lastOn >= 1) break;
      if (b - lastOn > 0.1) lastOn = b, last = z;
      end = std::max(end, beatAt(horns[z].off));
      top = std::max(top, horns[z].velocity);
    }
    const double rest = b0 - quiet;
    quiet = std::max(quiet, end);
    if (!horns[a].loud || rest < 2 || b0 < bpb) continue;
    ++figures;
    bool his = false;
    for (const DrumPlanNote& d : drums)
      if (const double b = beatAt(d.t); d.velocity > 0 && b > b0 - 1.6 && b < b0 - 0.1) his |= fills(d, b);
    if (his) { ++filled; continue; }
    if (b0 - before < 4 * bpb - 1 || rng.unit() >= kOn) continue;  // (a pushed one comes a little early)
    before = b0;
    const double r = std::round(b0), on = std::fabs(b0 - r) < 0.12 ? r : std::floor(b0);
    const auto put = [&](double q, int key, int velocity) { out.push_back({drumTimeAt(tempo, q), q, key, std::clamp(velocity, 30, 112)}); };
    if (on == r && std::fabs(b0 - r) < 0.12) {
      // (three on the triplet, or the last two; over 210 a minute, or where the band plays straight, the beat and its skip)
      const double len = drumTimeAt(tempo, r) - drumTimeAt(tempo, r - 1), deep = size_t(r - 1) < depth.size() ? depth[size_t(r - 1)] : 1.0;
      const double ratio = 1 + (drummerSwing(60 / len) - 1) * deep;
      if (len < 60 / 210.0 || deep < 0.3) {
        put(r - 1, 38, top - 24);
        put(r - 1 + ratio / (1 + ratio), 38, top - 15);
      } else {
        const bool three = rng.unit() < 0.6;
        if (three) put(r - 1, 38, top - 33);
        put(r - 2 / 3.0, 38, top - 24);
        put(r - 1 / 3.0, 38, top - 15);
      }
    } else {
      put(on, rng.unit() < 0.65 ? 38 : 36, top - 15);
    }
    for (size_t k : {a, last}) {
      const double t = horns[k].t;
      bool there = false;
      for (const DrumPlanNote& d : drums) there |= d.velocity > 0 && std::fabs(d.t - t) < 0.04 && (isKick(d.key) || isSnare(d.key));
      out.push_back({t, beatAt(t), 36, there ? 0 : std::clamp(horns[k].velocity - 15, 30, 112)});
      ++(there ? raised : kicks);
      if (last == a) break;
    }
    char buf[24];
    std::snprintf(buf, sizeof buf, " %ld", long(std::floor((b0 + 0.12) / bpb)) + 1);
    where += buf;
  }
  if (summary && figures > 0)
    *summary = "the brass's figures after a rest: " + std::to_string(figures) + "; the drummer sets up those in bars" + (where.empty() ? " (none)" : where) + "; " +
               std::to_string(kicks) + " bass drums under them, " + std::to_string(raised) + " of the file's strokes raised; " + std::to_string(filled) + " already filled into";
  return out;
}

std::vector<SnareGhost> planSnareGhosts(const std::vector<PocketNote>& notes, const std::vector<std::pair<double, double>>& sung,
                                        const std::vector<DrumTempo>& tempo, double bpb, const Grooves& grooves,
                                        const std::vector<double>& depth, const std::vector<long>& holes, std::string* summary) {
  std::vector<SnareGhost> out;
  static const double kOn = knob("PJ_SNARE_GHOSTS", 1);
  if (kOn <= 0 || !(bpb > 0 && std::isfinite(bpb))) return out;
  auto tempoAtBeat = [&](double q) { return tempoAtBeatSafe(tempo, q); };
  auto isTime = [](int k) { return k == 51 || k == 59 || k == 42; };
  std::vector<int> rv, sv;
  std::vector<double> snare, hands, band;  // (times; hands: a tom or a crash, which leaves none for a ghost)
  std::set<long> timeBeats;
  double last = 0;
  std::vector<std::pair<double, int>> soft;  // (a snare stroke's beat, its velocity)
  bool brush = false;
  std::vector<double> sweeps;
  for (const PocketNote& p : notes) {
    const double b = drumBeatAt(tempo, p.t);
    if (!std::isfinite(b) || !(std::fabs(b) < kMaxPlanBeats)) return out;
    last = std::max(last, b);
    if (p.who != PocketNote::kDrum) { band.push_back(p.t); continue; }
    if (isTime(p.key)) {
      rv.push_back(p.velocity);
      if (std::fabs(b - std::round(b)) < 0.15) timeBeats.insert(std::lround(b));
    }
    if (p.key >= 37 && p.key <= 40 && !(p.brush && p.key == 40)) {
      snare.push_back(p.t);
      sv.push_back(p.velocity);
      soft.push_back({b, p.velocity});
    }
    if (p.key == 41 || p.key == 43 || p.key == 45 || p.key == 47 || p.key == 48 || p.key == 50 || p.key == 49 || p.key == 52 || p.key == 55 || p.key == 57) hands.push_back(p.t);
    if (p.brush) brush = true;
  }
  if (rv.size() < 32 || (brush && snare.empty()) || !(last >= 0 && last < kMaxPlanBeats)) return out;  // (no snare in a brushes' file: its taps are the hands' own, snareinst.h)
  std::sort(rv.begin(), rv.end());
  std::sort(sv.begin(), sv.end());
  std::sort(band.begin(), band.end());
  std::sort(snare.begin(), snare.end());
  std::sort(hands.begin(), hands.end());
  const int rideMed = rv[rv.size() / 2], snareMed = sv.empty() ? 127 : sv[sv.size() / 2];
  const int softest = std::clamp(int(std::lround(0.5 * snareMed)), 30, 55);  // (~-10 dB below snare median)
  Rng rng(0x6057);
  int phrases = 0, own = 0;
  for (long k = 0; k <= grooves.form.at(last); ++k) {
    const double from = grooves.form.top(k), to = grooves.form.top(k + 1);
    int mine = 0;
    for (auto& [b, v] : soft) {
      const double f = b - std::floor(b);
      mine += b >= from && b < to && f > 0.24 && f < 0.45 && v <= softest;
    }
    if (mine >= 2) { ++own; continue; }
    struct Cand { double t; long q; double score; int hole; };  // (hole: beside a quarter the bassist leaves out, 1 to answer it, -2 to keep it clear)
    std::vector<Cand> cand;
    for (long q = long(from); q < long(to) && q < last - 2 * bpb; ++q) {
      const double deep = size_t(q) < depth.size() ? depth[q] : 1.0;
      const DrumTempo x = tempoAtBeat(q);
      const double bpm = 60 / x.len;
      if (deep < 0.3 || bpm < 70 || bpm > 220 || !timeBeats.count(q) || !timeBeats.count(q + 1)) continue;
      const double r = depth.empty() ? 2.0 : 1 + (drummerSwing(bpm) - 1) * deep;
      const double t = x.t + (q - x.beat + 0.5 * r / (1 + r)) * x.len;
      auto within = [&](const std::vector<double>& v, double d) {
        return std::upper_bound(v.begin(), v.end(), t + d) - std::lower_bound(v.begin(), v.end(), t - d);
      };
      if (within(snare, 0.3 * x.len) > 0 || within(hands, 0.3 * x.len) > 0 || within(band, 0.03) >= 3) continue;
      bool voice = false;
      for (auto& [a, z] : sung) voice |= t > a - 0.1 && t < z + 0.1;
      if (voice) continue;
      const long in = long(std::floor(q - bpb * std::floor(q / bpb) + 1e-6));
      const auto hole = std::find(holes.begin(), holes.end(), q);
      const int beside = hole != holes.end() ? ((hole - holes.begin()) & 1 ? -2 : 1) : 0;
      cand.push_back({t, q, rng.unit() + (in % 2 ? 0.0 : 0.4) + beside, beside});
    }
    if (cand.empty()) continue;
    const char kind = grooves.kindAt(from);
    const Feel feel = grooves.feelAt(0.5 * (from + to));
    const double some = std::max(0.0, 1 - feel.sorrow - 0.5 * feel.tender - 0.4 * feel.menace + 0.3 * feel.joy);
    const size_t want = size_t(std::max(0L, std::lround(some * kOn * (to - from) / (8 * bpb) * ((kind == 'p' ? 8 : 4) + 1.5 * rng.sym()))));
    // A figure, not places by lot: one or two places of a two-bar cell (those most often free), in the phrase's first two bars
    // and again in the next two, then more toward the next phrase's top, then the cell between. PJ_GHOST_FIGURE 0: by lot.
    static const bool kFigure = knob("PJ_GHOST_FIGURE", 1) > 0;
    const long cell = std::lround(2 * bpb), cells = cell > 0 ? std::lround((to - from) / (2 * bpb)) : 0;
    if (kFigure && cells >= 2) {
      const auto place = [&](const Cand& c) { return std::pair<long, long>((c.q - long(from)) / cell, (c.q - long(from)) % cell); };
      std::vector<double> often(size_t(cell), 0.0);
      Rng draw(streamSeed(Stream::kGhostFigure, uint64_t(k)));
      for (double& o : often) o = draw.unit();
      for (const Cand& c : cand)
        if (const auto [u, p] = place(c); u < cells - 1 || cells == 2) often[size_t(p)] += 1 + (u < 2) + (std::fmod(double(p), bpb) < 0.5 || std::fabs(std::fmod(double(p), bpb) - 2) < 0.5 ? 0.15 : 0.0);
      std::vector<long> order(size_t(cell), 0);
      for (size_t i = 0; i < order.size(); ++i) order[i] = long(i);
      std::sort(order.begin(), order.end(), [&](long a, long b) { return often[size_t(a)] > often[size_t(b)]; });
      // (two places where there are strokes for them, not the same beat of both bars: that is one tap a bar, no figure)
      const auto other = std::find_if(order.begin() + 1, order.end(), [&](long p) { return 2 * std::labs(p - order[0]) != cell; });
      const long second = want >= 6 && other != order.end() ? *other : -1;
      std::sort(cand.begin(), cand.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; });
      long late = std::lround(0.4 * want);  // (how many of them in the last two bars)
      for (Cand& c : cand) {
        const auto [u, p] = place(c);
        const bool in = p == order[0] || p == second;
        c.score = 0.3 * c.score + 5 * c.hole;  // (the bassist's holes, answered or kept clear, go before the figure)
        if (u >= cells - 1 && cells > 2) c.score += late-- > 0 ? 2 : 0;
        else if (in) c.score += u < 2 ? 3 : 1;
      }
    }
    std::sort(cand.begin(), cand.end(), [](const Cand& a, const Cand& b) { return a.score > b.score; });
    for (size_t j = 0; j < cand.size() && j < want; ++j)
      out.push_back({cand[j].t, cand[j].q, std::clamp(int(std::lround(0.35 * rideMed + 3 * rng.sym())), 14, 30)});
    phrases += want > 0;
  }
  std::sort(out.begin(), out.end(), [](const SnareGhost& a, const SnareGhost& b) { return a.t < b.t; });
  if (summary) {
    char buf[240];
    std::snprintf(buf, sizeof buf, "the snare's ghosts on the middle partial: %zu in %d phrases; %d phrases with the file's own left alone", out.size(), phrases, own);
    *summary = buf;
  }
  return out;
}

std::vector<FootStroke> planFoot(const std::vector<BassPlayed>& piano, const std::vector<BassPlayed>& bass, const std::vector<double>& hats,
                                 const std::vector<std::pair<double, double>>& swoosh, FootBand band, const std::vector<std::pair<double, bool>>& softPedal,
                                 const std::vector<std::pair<double, bool>>& damper, const std::vector<DrumTempo>& tempo, double bpb, std::string* summary) {
  static const bool kFlat = knob("PJ_FOOT_STAMP", 0) > 0;
  std::vector<FootStroke> out;
  if (piano.size() < 64 || bpb != 4) return out;
  auto at = [&](double t) { return drumBeatAt(tempo, t); };
  auto tempoAtBeat = [&](double q) { return tempoAtBeatSafe(tempo, q); };
  struct Q { double vel = 0; int n = 0, onsets = 0; };
  const double b0 = at(piano.front().t);
  double last = 0;
  for (const BassPlayed& p : piano) {
    const double b = at(p.t);
    if (!std::isfinite(b) || !(std::fabs(b) < kMaxPlanBeats)) return out;
    last = std::max(last, b);
  }
  if (!std::isfinite(b0) || !(last >= 0 && last < kMaxPlanBeats)) return out;
  std::vector<Q> beat(size_t(std::max(0.0, last)) + 3);
  std::vector<double> pos;
  std::vector<int> vels;
  double prev = -1;
  for (const BassPlayed& p : piano) {
    const double b = at(p.t);
    Q& q = beat[size_t(std::clamp(b + 0.1, 0.0, double(beat.size() - 1)))];
    q.vel += p.velocity;
    ++q.n;
    if (b - prev > 0.05) { ++q.onsets; pos.push_back(b); prev = b; }
    vels.push_back(p.velocity);
  }
  std::sort(vels.begin(), vels.end());
  const double med = vels[vels.size() / 2];
  auto level = [&](double a, double z) {
    double v = 0;
    int c = 0;
    for (long q = long(std::max(0.0, a)); q < long(std::min<double>(z, beat.size())); ++q) { v += beat[q].vel; c += beat[q].n; }
    return c >= 3 ? v / c : -1.0;
  };
  auto onsets = [&](double a, double z) {
    double c = 0;
    for (long q = long(std::max(0.0, a)); q < long(std::min<double>(z, beat.size())); ++q) c += beat[q].onsets;
    return c / std::max(1.0, z - a);
  };
  std::vector<double> hand;  // (the left hand's onsets, in beats)
  for (const BassPlayed& p : piano)
    if (p.key < 60) hand.push_back(at(p.t));
  std::sort(hand.begin(), hand.end());
  std::vector<double> bassAt, hatAt, softAt, dampAt;
  std::vector<char> softOn, dampOn;
  for (const BassPlayed& p : bass) bassAt.push_back(at(p.t));
  for (double t : hats) hatAt.push_back(at(t));
  for (auto& [t, d] : softPedal) { softAt.push_back(at(t)); softOn.push_back(d); }
  for (auto& [t, d] : damper) { dampAt.push_back(at(t)); dampOn.push_back(d); }
  auto pressed = [](const std::vector<double>& t, const std::vector<char>& on, double a, double z) {  // (at any time in a .. z)
    bool down = false, any = false;
    for (size_t i = 0; i < t.size() && t[i] < z; ++i) {
      if (t[i] <= a) down = on[i];
      else any |= on[i] || down;
    }
    return any || down;
  };
  const bool duo = band == FootBand::kDuo, trio = band == FootBand::kTrio;
  Rng rng(0xf007);
  // By four bars: may the foot be there at all, how the hands (with a bass, its line) lean on the beat, and how much
  // reason there is.
  struct Four { bool may = false, aligned = false; double share = 0, own = 0, score = 0, bpm = 120; };
  const size_t N = size_t(last / 16) + 1;
  std::vector<Four> ph(N);
  const std::vector<double>& pulse = bassAt.size() >= 32 ? bassAt : pos;
  for (size_t k = 0; k < N; ++k) {
    Four& f = ph[k];
    f.bpm = 60 / tempoAtBeat(16.0 * k).len;
    int on = 0, all = 0;
    std::vector<double> lean;
    for (double b : pulse) {
      if (b < 16.0 * k || b >= 16.0 * (k + 1)) continue;
      const double x = b - std::floor(b), d = x < 0.5 ? x : x - 1;
      ++all;
      on += std::fabs(d) < 0.14 || (x > 0.52 && x < 0.8);
      if (std::fabs(d) < 0.14) lean.push_back(d);
    }
    f.share = all >= 6 ? double(on) / all : 0;
    f.aligned = all >= 8 && f.share >= 0.7 && lean.size() >= 4;
    if (lean.size() >= 4) {
      std::nth_element(lean.begin(), lean.begin() + lean.size() / 2, lean.end());
      f.own = lean[lean.size() / 2];
    }
    const double pl = level(16.0 * k, 16.0 * (k + 1)), ob = onsets(16.0 * k, 16.0 * (k + 1));
    f.score = 0.2 * std::clamp((f.bpm - 120) / 60, -1.0, 1.0) + (pl >= 0 ? 0.5 * std::clamp((pl - med) / 8, -1.0, 1.0) : -0.8) +
              0.3 * std::clamp((ob - 1.5) / 1.5, -1.0, 1.0);
    int hat = 0;
    for (double b : hatAt) {
      const double r = std::round(b);
      const long in = long(r) - 4 * long(std::floor(r / 4));
      hat += b >= 16.0 * k && b < 16.0 * (k + 1) && std::fabs(b - r) < 0.15 && (in == 1 || in == 3);
    }
    // (the brushes circling through the most of it: the tap sits in their hiss)
    double hiss = 0;
    for (auto& [a, z] : swoosh) hiss += std::max(0.0, std::min(at(z), 16.0 * (k + 1)) - std::max(at(a), 16.0 * k));
    const bool brushed = hiss >= 12;
    static const double kSwoosh = knob("PJ_FOOT_SWOOSH", 0.4);
    if (brushed) f.score += kSwoosh;
    // (not the first eight bars nor the last eight; not a ballad, nor over 300 a minute; not under the soft pedal; a
    // trio's not where the hi-hat has 2 and 4)
    f.may = 16.0 * k >= b0 + 31 && 16.0 * (k + 1) <= last - 31 && f.bpm >= (duo ? 75 : 85) && f.bpm <= 300 && ob >= 0.5 &&
            !pressed(softAt, softOn, 16.0 * k, 16.0 * (k + 1)) && !(trio && hat >= 4 && !brushed);
  }
  int rubato = 0;
  for (size_t k = 0; k < N; ++k) {
    // (one phrase a little off between two on the beat is carried through)
    if (!ph[k].aligned && k > 0 && k + 1 < N && ph[k - 1].aligned && ph[k + 1].aligned && ph[k].share >= 0.5) {
      ph[k].aligned = true;
      ph[k].own = 0.5 * (ph[k - 1].own + ph[k + 1].own);
    }
    rubato += !ph[k].aligned;
    ph[k].may = ph[k].may && ph[k].aligned;
  }
  // The sections (the owner: "16 bars at minimum", "at minimum about 40 % of the bars of the piece, otherwise better
  // without"): four phrases or more together, those with the most reason first, as few as make 40 %; a piece that has not so
  // much of them, or needs phrases without any reason for it, has none.
  std::vector<char> tap(N, 0);
  {
    static const double kRefrain = knob("PJ_FOOT_REFRAIN", 0), kShare = knob("PJ_FOOT_SHARE", 0.4);
    const double most = (duo ? 0.8 : trio ? 0.25 : 0.45) - kRefrain;  // (how far the reason may be wanting)
    bool done = false;
    for (double give = -0.4; give <= most + 1e-9 && !done; give += 0.05) {
      std::vector<char> t(N, 0);
      for (size_t k = 0; k < N; ++k) {
        double sm = ph[k].score;  // (with its neighbours)
        int c = 1;
        for (int d : {-1, 1})
          if (long(k) + d >= 0 && k + d < N && ph[k + d].may) { sm += ph[k + d].score; ++c; }
        t[k] = ph[k].may && sm / c + give > 0;
      }
      for (size_t a = 0; a < N;) {  // (up to three phrases without reason between two with it: carried through)
        if (!t[a]) { ++a; continue; }
        size_t z = a, g = a + 1;
        while (g < N && ph[g].may && g - z <= 4) { if (t[g]) z = g; ++g; }
        for (size_t k = a; k <= z; ++k) t[k] = 1;
        a = z + 1;
      }
      size_t total = 0;
      for (size_t a = 0; a < N;) {
        if (!t[a]) { ++a; continue; }
        size_t z = a;
        while (z + 1 < N && t[z + 1]) ++z;
        if (z - a + 1 < 4) std::fill(t.begin() + a, t.begin() + z + 1, 0);
        else total += z - a + 1;
        a = z + 1;
      }
      if (double(total) >= kShare * double(N)) { tap = t; done = true; }
    }
  }
  // With the bass, in the drummer's place: wherever it may be, in 16 bars or more.
  if (duo) {
    std::vector<char> t(N, 0);
    size_t total = 0;
    for (size_t a = 0; a < N;) {
      if (!ph[a].may) { ++a; continue; }
      size_t z = a;
      while (z + 1 < N && ph[z + 1].may) ++z;
      if (z - a + 1 >= 4) { std::fill(t.begin() + a, t.begin() + z + 1, 1); total += z - a + 1; }
      a = z + 1;
    }
    if (double(total) >= 0.4 * double(N)) tap = t;
  }
  // A section begins and ends with the form: at 8 bars. Grown to there where it may, else cut to there, if 16 bars are left.
  for (size_t a = 0; a < N;) {
    if (!tap[a]) { ++a; continue; }
    size_t z = a;
    while (z + 1 < N && tap[z + 1]) ++z;
    size_t a2 = a, z2 = z;
    if (a % 2) { if (ph[a - 1].may && !tap[a - 1]) a2 = a - 1; else if (z - a >= 4) a2 = a + 1; }
    if (z % 2 == 0) { if (z + 1 < N && ph[z + 1].may) z2 = z + 1; else if (z2 - a2 >= 4) z2 = z - 1; }
    for (size_t k = std::min(a, a2); k <= std::max(z, z2); ++k) tap[k] = k >= a2 && k <= z2;
    a = std::max(z, z2) + 1;
  }
  int stamps = 0, taps = 0, sections = 0, bars = 0;
  for (size_t a = 0; a < N;) {
    if (!tap[a]) { ++a; continue; }
    size_t z = a;
    while (z + 1 < N && tap[z + 1]) ++z;
    ++sections;
    bars += 4 * int(z - a + 1);
    // One foot for the section: its energy, and whether the right one is free of the damper pedal (three beats in four).
    double u = 0, bpm = 0;
    int busy = 0, n = 0;
    for (size_t k = a; k <= z; ++k) { u += ph[k].score; bpm += ph[k].bpm; }
    u /= double(z - a + 1);
    bpm /= double(z - a + 1);
    u += 0.4 * std::clamp((bpm - 150) / 60, -1.0, 1.0);
    for (long q = long(16 * a); q < long(16 * (z + 1)); ++q) { busy += pressed(dampAt, dampOn, q - 0.2, q + 0.2); ++n; }
    const bool quick = bpm > 220, energetic = u > (duo ? 0.0 : 0.3) && bpm >= (duo ? 110 : 130) && !quick && !trio;
    const bool rock = energetic && !kFlat && 4 * busy <= n && (!duo || rng.unit() < 0.6), flat = energetic && kFlat;
    const int left = !quick && !trio && u > -0.1 ? 4 : 1;
    for (long q = long(16 * a); q < long(16 * (z + 1)); ++q) {
      const long in = q - 4 * long(std::floor(q / 4.0));
      const bool back = in == 1 || in == 3;
      if (!back && !rock) continue;
      if (bpm > 270 && in != 3) continue;
      // (kept up through the piano's own rests; only where the band is silent for two bars is the foot too)
      const auto pl = std::lower_bound(pulse.begin(), pulse.end(), double(q) - 4);
      if ((pl == pulse.end() || *pl > q + 4) && onsets(q - 4, q + 4) <= 0) continue;
      const double own = ph[size_t(std::clamp(q / 16, 0L, long(N) - 1))].own;
      const DrumTempo x = tempoAtBeat(q);
      const double t = x.t + (q + own - x.beat) * x.len;
      bool answer = false;  // (the left hand's chord on the off-beat after it bounces off this stroke: a little firmer)
      for (auto it = std::lower_bound(hand.begin(), hand.end(), double(q) + 0.45); it != hand.end() && *it < q + 0.86; ++it) answer = true;
      FootStroke f;
      f.kind = rock ? (back ? 4 : 3) : flat ? 2 : left;
      const double e = std::clamp(0.45 + 0.5 * u, 0.4, 1.0);
      f.strength = rock ? (back ? e : 0.5 * e) : flat ? e : quick ? 0.3 : std::clamp(0.5 + 0.3 * u, 0.3, 0.75);
      // (4 over 2: the push into the bar; nearly equal once the time walks)
      f.strength *= (in == 1 ? (bpm < 100 ? 0.8 : 0.95) : 1.0) * (answer && back ? 1.12 : 1.0) * (1 + 0.06 * rng.sym());
      f.strength = std::min(1.0, f.strength);
      f.t = t + (f.kind == 4 ? (rock ? 0.002 + 0.004 * e : 0.001) + 0.0015 * rng.sym() : flat ? 0.003 + 0.005 * e + 0.002 * rng.sym() :
                 f.kind == 3 ? 0.002 * rng.sym() : -0.003 + 0.0015 * rng.sym());
      out.push_back(f);
      ++(rock || flat ? stamps : taps);
    }
    a = z + 1;
  }
  if (summary) {
    char buf[400];
    std::snprintf(buf, sizeof buf, "the pianist's foot (%s): %d sections, %d bars of %d (%.0f %%): %d strokes of %s, %d of the left (toes, or the heel's drop); %d phrases of four bars in rubato",
                  duo ? "with the bass, in the drummer's place" : trio ? "in a trio" : "alone", sections, bars, int(4 * N), 100.0 * bars / (4.0 * N), stamps,
                  kFlat ? "the left's flat stamp" : "the right rocking (the ball on 1 and 3, the heel on 2 and 4)", taps, rubato);
    *summary = buf;
  }
  return out;
}

char arcFor(Intent x) {
  switch (x) {
    case Intent::kDrive: return 'q';
    case Intent::kBloom: return 'a';
    case Intent::kAsk: return 'v';
    case Intent::kSing: return 'b';
    case Intent::kFloat: return 'w';
    case Intent::kWeigh: return 'r';
    case Intent::kPlain: return '=';
    default: return 'e';
  }
}

Intent readIntent(const ArcContext& c, Rng& rng) {
  if (c.low && c.beats >= 1) return Intent::kWeigh;
  if (c.lands && c.beats <= 1.6 && c.bpm >= 90) return Intent::kDrive;
  if (c.drive > 0.7 && c.rise > 0.2 && c.bpm >= 140 && !c.held) return Intent::kDrive;
  if (c.high && c.quiet && c.beats >= 2) return Intent::kFloat;
  if ((c.ballad || c.romantic) && c.beats >= 1.5) return c.held && c.rise >= 0 ? Intent::kBloom : Intent::kArrive;
  if (c.held && c.rise > 0.5 && c.up) return Intent::kSing;
  if (!c.held && c.quiet && c.up && rng.unit() < 0.35) return Intent::kAsk;
  if (c.bpm >= 200 && !c.held) return Intent::kPlain;
  if (c.held && c.beats >= 1.5 && c.drive < 0.3) return Intent::kBloom;
  return Intent::kArrive;
}

std::vector<double> arcGaps(char kind, size_t n, double by, Rng& rng) {
  std::vector<double> g(n, 1.0);
  double noise = 0, sum = 0;
  for (size_t k = 0; k < n; ++k) {
    const double s = n > 1 ? double(k) / double(n - 1) : 0.0;
    switch (kind) {
      case 'e': g[k] = std::pow(2.0, s * by); break;
      case 'q': g[k] = std::pow(0.55, s * by); break;
      case 'a': g[k] = std::pow(1 / (0.62 + 0.7 * std::sin(M_PI * std::pow(s, 0.8))), by); break;
      case 'v': g[k] = std::pow(1 + 0.55 * std::sin(M_PI * s) * std::sin(M_PI * s), by); break;
      case 'b': g[k] = s < 0.6 ? 1.0 : std::pow(1.9, by * (s - 0.6) / 0.4); break;
      case 'w': noise += -0.5 * noise + 0.14 * by * rng.sym(); g[k] = std::max(0.6, 1 + 1.6 * noise); break;
      case 'r': g[k] = std::pow(0.83, s * by); break;
      default: break;
    }
    sum += g[k];
  }
  for (double& x : g) x /= std::max(1e-9, sum);
  return g;
}

std::vector<Tremolo> planTremolos(const std::vector<BassPlayed>& l, const std::vector<DrumTempo>& tempo, const DirectorSays& says, std::string* summary) {
  std::vector<Tremolo> out;
  static const double kAll = knob("PJ_TREMOLO", 1), kBallad = knob("PJ_TREMOLO_BALLAD", 0.7);
  static const double kMore = knob("PJ_TREMOLO_MORE", 1.7);  // (a chosen tremolo's margin for the notes about it; 1: none)
  const double kFull = kAll * (says.ballad ? kBallad : 1);  // (the departure from even: the owner, in a ballad "perhaps 30 % less", otherwise "ok")
  if (kFull <= 0 || l.size() < 12) return out;
  auto lenAt = [&](double t) { return drumLenAt(tempo, t); };
  auto beatAt = [&](double t) { return drumBeatAt(tempo, t); };
  std::vector<int> vel;
  for (const BassPlayed& p : l) vel.push_back(p.velocity);
  std::sort(vel.begin(), vel.end());
  const double med = vel[vel.size() / 2];
  std::vector<char> used(l.size(), 0);
  Rng rng(0x7e33);
  std::vector<Tremolo> found;
  struct Seg { std::vector<size_t> best, all; };
  std::vector<Seg> segs;
  for (size_t a = 0; a < l.size(); ++a) {
    if (used[a]) continue;
    std::vector<size_t> best;
    for (size_t b = a + 1; b < l.size() && l[b].t - l[a].t <= 0.11; ++b) {
      const int d = std::abs(l[b].key - l[a].key);
      if (used[b] || d < 3 || d > 24 || l[b].t - l[a].t < 0.02) continue;
      std::vector<size_t> r{a, b};
      double mean = l[b].t - l[a].t;
      for (size_t k = b + 1; k < l.size(); ++k) {
        const double g = l[k].t - l[r.back()].t;
        if (g > 0.11 || g > 1.25 * mean) break;
        if (used[k] || l[k].key != l[r[r.size() - 2]].key || g < 0.75 * mean) continue;
        mean += (g - mean) / double(r.size());
        r.push_back(k);
      }
      if (r.size() >= 6 && r.size() > best.size()) best = r;
    }
    if (best.empty()) continue;
    // Hysteresis (the owner): once six even notes say it is a tremolo, its own keys are taken before and after with far more
    // margin, each gap against the two beside it and not against the mean: the player may already slow a great deal in it. One
    // left out is passed over, if it goes on after it. A chord of both keys is where it lands, and not of it.
    const std::vector<size_t> sure = best;
    if (kMore > 1) {
      const double core = (l[best.back()].t - l[best.front()].t) / double(best.size() - 1);
      const double widest = std::min(0.24, 3.5 * core);
      const int ka = l[best[0]].key, kb = l[best[1]].key;
      for (int dir : {1, -1}) {
        std::vector<size_t> r = best;
        if (dir < 0) std::reverse(r.begin(), r.end());
        size_t firm = r.size();
        for (bool more = true; more;) {
          more = false;
          const size_t n = r.size();
          const double g = std::fabs(l[r[n - 1]].t - l[r[n - 3]].t) / 2;
          const int same = l[r[n - 1]].key, want = same == ka ? kb : ka;
          for (size_t k = r[n - 1] + dir; k < l.size(); k += dir) {
            const double d = std::fabs(l[k].t - l[r[n - 1]].t);
            if (d > std::max(kMore * g, 2.5 * g)) break;
            if (used[k] || (l[k].key != want && l[k].key != same)) continue;
            const bool next = l[k].key == want && d >= g / kMore && d <= kMore * g && d <= widest;
            const bool skip = l[k].key == same && d >= 1.6 * g && d <= 2.5 * g && d <= 1.5 * widest;
            if (!next && !skip) {
              if (d < g / kMore) continue;
              break;
            }
            bool both = false;
            for (int e : {-1, 1})
              for (size_t j = k + e; j < l.size() && std::fabs(l[j].t - l[k].t) < 0.025; j += e)
                both |= j != r[n - 1] && l[j].key == (l[k].key == ka ? kb : ka);
            if (both) break;
            r.push_back(k);
            if (next) firm = r.size();
            more = true;
            break;
          }
        }
        r.resize(firm);
        if (dir < 0) std::reverse(r.begin(), r.end());
        best = r;
      }
    }
    // The other notes of each half: struck with it, three times in five at least.
    std::map<std::pair<int, int>, std::vector<size_t>> with;  // (the line's key, its own)
    for (size_t q : sure)
      for (int dir : {-1, 1})
        for (size_t k = q + dir; k < l.size() && std::fabs(l[k].t - l[q].t) < 0.012; k += dir)
          if (!used[k] && std::find(best.begin(), best.end(), k) == best.end()) with[{l[q].key, l[k].key}].push_back(k);
    std::set<size_t> all(best.begin(), best.end());
    for (auto& [key, v] : with) {
      if (v.size() * 5 < sure.size() / 2 * 3) continue;
      all.insert(v.begin(), v.end());
      if (kMore > 1)  // (once of it, with more margin too)
        for (size_t q : best)
          for (int dir : {-1, 1})
            for (size_t k = q + dir; k < l.size() && std::fabs(l[k].t - l[q].t) < 0.025; k += dir)
              if (!used[k] && l[q].key == key.first && l[k].key == key.second) all.insert(k);
    }
    for (size_t k : all) used[k] = 1;
    segs.push_back({best, {all.begin(), all.end()}});
  }
  // Those that overlap (the hands together), or the same keys taken up again at once, are one tremolo with one arc.
  std::sort(segs.begin(), segs.end(), [&](const Seg& a, const Seg& b) { return l[a.best.front()].t < l[b.best.front()].t; });
  for (size_t a = 0; a < segs.size(); ++a) {
    std::vector<size_t> best = segs[a].best, all = segs[a].all;
    double t0 = l[best.front()].t, tl = l[best.back()].t;
    while (a + 1 < segs.size()) {
      const Seg& x = segs[a + 1];
      const double x0 = l[x.best.front()].t, x1 = l[x.best.back()].t, g = (l[best.back()].t - l[best.front()].t) / double(best.size() - 1);
      const double lastGap = kMore > 1 ? std::max(g, (l[best.back()].t - l[best[best.size() - 3]].t) / 2) : g;  // (slowing by now, perhaps)
      std::set<int> ka, kx;
      for (size_t k : all) ka.insert(l[k].key);
      for (size_t k : x.best) kx.insert(l[k].key);
      const bool over = std::min(tl, x1) - x0 > 0.3 * (x1 - x0);
      const bool again = x0 - tl < 1.8 * lastGap && std::includes(ka.begin(), ka.end(), kx.begin(), kx.end());
      if (!over && !again) break;
      if (x1 - x0 > l[best.back()].t - l[best.front()].t) best = x.best;  // (the longest line leads)
      all.insert(all.end(), x.all.begin(), x.all.end());
      tl = std::max(tl, x1);
      ++a;
    }
    std::sort(all.begin(), all.end());
    const double gap = (l[best.back()].t - l[best.front()].t) / double(best.size() - 1), T = tl - t0;
    const double len = lenAt(t0), lastGap = kMore > 1 ? std::max(gap, (l[best.back()].t - l[best[best.size() - 3]].t) / 2) : gap;
    double key = 0, v = 0;
    for (size_t k : all) v += l[k].velocity;
    for (size_t k : best) key += l[k].key;
    key /= double(best.size());
    v /= double(all.size());
    double land = 1e9;  // (the next onset after it, and how loud)
    int landV = 0;
    for (size_t k = all.back() + 1; k < l.size(); ++k)
      if (l[k].t > tl + 0.02 && !used[k]) {
        land = l[k].t;
        for (size_t j = k; j < l.size() && l[j].t < land + 0.015; ++j) landV = std::max(landV, l[j].velocity);
        break;
      }
    const double lb = land < 1e8 ? beatAt(land) : 0.5;
    const bool onBeat = land < 1e8 && land - tl < 1.6 * lastGap && std::fabs(lb - std::round(lb)) < 0.1;
    const double bpm = 60 / len;
    Tremolo x;
    ArcContext ctx;
    ctx.low = key < 52;
    ctx.high = key >= 72;
    ctx.quiet = v <= med;
    ctx.ballad = says.ballad;
    ctx.romantic = says.romantic;
    ctx.beats = (T + gap) / len;
    ctx.bpm = bpm;
    ctx.lands = onBeat && landV >= v + 6 && ctx.beats <= 1.6;
    ctx.held = land - tl > 0.8 * len;
    auto levelIn = [&](double p, double z) {
      double s = 0;
      int c = 0;
      for (const BassPlayed& y : l)
        if (y.t >= p && y.t < z) { s += y.velocity; ++c; }
      return c >= 3 ? s / c : -1.0;
    };
    const double lb0 = levelIn(t0 - 8 * len, t0), la = levelIn(tl, tl + 8 * len);
    ctx.rise = lb0 >= 0 && la >= 0 ? std::clamp((la - lb0) / 10, -1.0, 1.0) : 0;
    const char kind8 = says.grooves ? says.grooves->kindAt(beatAt(t0)) : 'p';
    ctx.drive = kind8 == 's' ? 1.0 : kind8 == 'g' ? 0.0 : 0.5;
    ctx.up = true;
    x.kind = arcFor(readIntent(ctx, rng));
    // The player's own slowing or quickening (octaves over the line, by the gaps two and two, for a hand may limp; less its
    // uncertainty): where it is plain, the arc adds only what is wanting, to the same one the rest of it, to another nothing.
    double kOn = kFull;
    if (kMore > 1) {
      std::vector<double> y;
      for (size_t k = 2; k < best.size(); ++k) y.push_back(std::log2(std::max(0.02, l[best[k]].t - l[best[k - 2]].t)));
      const double m = double(y.size());
      double my = 0, sxy = 0, sxx = 0, rest = 0;
      for (double v2 : y) my += v2 / m;
      for (size_t k = 0; k < y.size(); ++k) {
        const double s = double(k) / (m - 1) - 0.5;
        sxy += s * (y[k] - my);
        sxx += s * s;
      }
      const double slope = sxy / sxx;
      for (size_t k = 0; k < y.size(); ++k) rest += std::pow(y[k] - my - slope * (double(k) / (m - 1) - 0.5), 2);
      const double own = std::copysign(std::max(0.0, std::fabs(slope) - std::sqrt(rest / std::max(1.0, m - 2) / sxx)), slope);
      const double plain = std::clamp((std::fabs(own) - 0.15) / 0.5, 0.0, 1.0);
      const bool with = own > 0 ? x.kind == 'e' || x.kind == 'b' : x.kind == 'q' || x.kind == 'r';
      kOn *= 1 - plain * (with ? std::min(1.0, std::fabs(own)) : 1.0);
    }
    const size_t n = std::max<size_t>(4, size_t(std::lround(T / gap)));
    std::vector<double> at(n + 1, 0.0), gaps = arcGaps(x.kind, n, kOn, rng);
    for (double& g : gaps) g *= double(n);
    if (x.kind == 'q')
      for (size_t k = 0; k < n; ++k) gaps[k] *= (k + 1 < best.size() ? l[best[k]].key > l[best[k + 1]].key : k % 2 == 0) ? 1 + 0.2 * kOn : 1 - 0.2 * kOn;
    if (x.kind == 'a') gaps[0] += kOn * std::min(1.2, 0.07 / gap);  // (the chord first, then a wait)
    double sum = 0;
    for (double g : gaps) sum += g;
    for (size_t k = 0; k < n; ++k) at[k + 1] = at[k] + gaps[k] / sum;
    auto warp = [&](double t) {
      const double s = std::clamp((t - t0) / T, 0.0, 1.0) * double(n);
      const size_t k = std::min(n - 1, size_t(s));
      return t0 + T * (at[k] + (s - double(k)) * (at[k + 1] - at[k]));
    };
    for (size_t k : all) {
      const double s = std::clamp((l[k].t - t0) / T, 0.0, 1.0);
      double db = 0;
      if (x.kind == 'a') db = kOn * (s < 0.4 ? 1.5 * s / 0.4 - 0.5 : 1 - 8 * (s - 0.4) / 0.6);
      if (x.kind == 'w') db = kOn * (-0.8 + 1.0 * rng.sym());
      if (x.kind == 'r') db = kOn * (s < 1e-6 ? 2.0 : -0.7 + 1.2 * s);
      if (x.kind == 'q') db = kOn * (-1.0 + 1.5 * s);
      x.note.push_back(k);
      x.t.push_back(warp(l[k].t) + (x.kind == 'r' && s < 1e-6 ? 0.003 * kOn : 0));
      x.off.push_back(l[k].off < tl ? warp(l[k].off) : l[k].off);
      x.velocity.push_back(std::clamp(int(std::lround(l[k].velocity * std::pow(10.0, db / 33.3))), 1, 127));
    }
    found.push_back(x);
  }
  // (a texture, a third of the time or more: a piece of tremolos keeps its measure)
  double time = 0;
  for (const Tremolo& x : found) time += x.t.back() - x.t.front();
  if (3 * time >= l.back().t - l.front().t) return out;
  out = found;
  if (summary && !out.empty()) {
    std::map<char, int> n;
    for (const Tremolo& x : out) ++n[x.kind];
    char buf[300];
    std::snprintf(buf, sizeof buf, "the pianist's tremolos: %zu, their arcs by the place: %d slowing, %d quickening, %d arched, %d hesitating, %d broadening, %d feathered, %d rumbling, %d even", out.size(), n['e'], n['q'], n['a'], n['v'], n['b'], n['w'], n['r'], n['=']);
    *summary = buf;
  }
  return out;
}

ParallelPlan planParallels(const std::vector<BassPlayed>& l, const std::vector<BassPlayed>& bassLine, const std::vector<DrumTempo>& tempo, double bpb, bool ballad,
                           const Grooves& grooves, const std::vector<double>& ride, const std::vector<double>& bass,
                           const std::vector<double>& own, std::string* summary) {
  ParallelPlan out;
  static const double kOn = knob("PJ_PARALLEL", 1), kFloat = knob("PJ_PARALLEL_FLOAT", 8) / 1000, kSlip = knob("PJ_PARALLEL_SLIP", 0.25);
  if (kOn <= 0 || l.size() < 12) return out;
  auto lenAt = [&](double t) { return drumLenAt(tempo, t); };
  auto beatAt = [&](double t) { return drumBeatAt(tempo, t); };
  auto at = [](const std::vector<double>& v, double b) {
    if (v.size() < 2) return 0.0;
    const double q = std::clamp(b, 0.0, double(v.size() - 1));
    const size_t k = std::min(v.size() - 2, size_t(q));
    return v[k] + (q - k) * (v[k + 1] - v[k]);
  };
  // The onsets, each a group within 20 ms; its voicings: the clusters of three notes or more (no gap over 9 semitones), and
  // each without its top (a tune over it).
  struct Group { double t, b; std::vector<size_t> note; std::vector<std::vector<size_t>> shape; };
  std::vector<Group> g;
  for (size_t i = 0; i < l.size();) {
    Group x{l[i].t, beatAt(l[i].t), {}, {}};
    for (; i < l.size() && l[i].t - x.t < 0.02; ++i) x.note.push_back(i);
    std::sort(x.note.begin(), x.note.end(), [&](size_t p, size_t q) { return l[p].key < l[q].key; });
    for (size_t a = 0; a < x.note.size();) {
      size_t z = a + 1;
      while (z < x.note.size() && l[x.note[z]].key - l[x.note[z - 1]].key <= 9) ++z;
      std::vector<size_t> c(x.note.begin() + a, x.note.begin() + z);
      if (c.size() >= 3 && l[c.back()].key >= 52) {
        x.shape.push_back(c);
        if (c.size() >= 4) { c.pop_back(); x.shape.push_back(c); }
      }
      a = z;
    }
    g.push_back(x);
  }
  // (how b follows a: 0 not parallel, 1 parallel, 2 the same again)
  auto follows = [&](const std::vector<size_t>& a, const std::vector<size_t>& b) {
    if (a.size() != b.size()) return 0;
    int lo = 99, hi = -99;
    for (size_t k = 0; k < a.size(); ++k) {
      const int m = l[b[k]].key - l[a[k]].key;
      lo = std::min(lo, m);
      hi = std::max(hi, m);
    }
    if (lo == 0 && hi == 0) return 2;
    return hi - lo <= 1 && lo * hi > 0 && std::max(std::abs(lo), std::abs(hi)) <= 5 ? 1 : 0;
  };
  struct Run { std::vector<size_t> at; std::vector<size_t> last; };  // (the groups; the last one's voicing)
  std::vector<Run> runs;
  std::vector<char> used(g.size(), 0);
  int chords = 0, planed = 0;
  for (const Group& x : g) chords += !x.shape.empty();
  for (size_t a = 0; a < g.size(); ++a) {
    if (used[a]) continue;
    Run best;
    for (const auto& s0 : g[a].shape) {
      Run r{{a}, s0};
      int moves = 0;
      size_t whole = 1;  // (up to its last move: one restruck after it on a beat 1 is the way out, not of it)
      std::vector<size_t> wholeShape = s0;
      for (size_t k = a + 1; k < g.size() && g[k].b - g[r.at.back()].b <= 2.1; ++k) {
        if (g[k].shape.empty()) continue;
        int f = 0;
        for (const auto& s : g[k].shape)
          if (f = follows(r.last, s); f) { r.last = s; break; }
        if (!f || used[k]) break;
        r.at.push_back(k);
        if (f == 1) { ++moves; whole = r.at.size(); wholeShape = r.last; }
      }
      const double one = std::fmod(g[r.at.back()].b + 0.1, bpb);
      if (r.at.size() > whole && one < 0.2) { r.at.resize(whole); r.last = wholeShape; }
      if (moves >= 2 && r.at.size() > best.at.size()) best = r;
    }
    if (best.at.empty()) continue;
    for (size_t k : best.at) used[k] = 1;
    planed += int(best.at.size());
    runs.push_back(best);
  }
  if (3 * planed >= 2 * chords) runs.clear();  // (a texture: it keeps its measure)
  // The pianist's manner: three chords in ten stacked in fourths, modal; else linear.
  int stacked = 0;
  for (const Group& x : g) {
    if (x.shape.empty()) continue;
    int fourths = 0, n = int(x.shape.front().size()) - 1;
    for (int k = 0; k < n; ++k) {
      const int d = l[x.shape.front()[k + 1]].key - l[x.shape.front()[k]].key;
      fourths += d == 5 || d == 6;
    }
    stacked += fourths >= 2 && 3 * fourths >= 2 * n;
  }
  const bool modal = chords > 0 && 10 * stacked >= 3 * chords;
  // The Coltrane cycle: the half bars whose roots take turns, up a minor third, up a fourth.
  std::vector<std::pair<double, double>> cycles;
  std::set<long> tonics;  // (half bars arrived at by a fourth in one)
  if (bpb == 4 && !bassLine.empty()) {
    std::map<long, int> root;
    for (const BassPlayed& p : bassLine) {
      const double h = beatAt(p.t) / 2;
      const long k = std::lround(h);
      if (std::fabs(h - k) < 0.12 && (!root.count(k) || p.key < root[k])) root[k] = p.key;
    }
    long from = -1, prev = -99;
    int want = 0, moves = 0;
    auto close = [&]() {
      if (moves >= 4) {
        cycles.push_back({2.0 * from - 0.5, 2.0 * (from + moves) + 2});
        for (long h = from + 1; h <= from + moves; ++h)
          if (root.count(h) && root.count(h - 1) && ((root[h] - root[h - 1]) % 12 + 12) % 12 == 5) tonics.insert(h);
      }
      moves = 0;
    };
    for (auto it = root.begin(); it != root.end(); ++it) {
      if (it->first == prev + 1) {
        const int m = ((it->second - root[prev]) % 12 + 12) % 12;
        if (moves > 0 && m == want) { ++moves; want = 8 - m; }
        else {
          close();
          if (m == 3 || m == 5) { from = prev; moves = 1; want = 8 - m; }
        }
      } else close();
      prev = it->first;
    }
    close();
  }
  auto inCycle = [&](double b) {
    for (auto& [a, z] : cycles)
      if (b >= a && b < z) return true;
    return false;
  };
  static const double kEmph = knob("PJ_PARALLEL_EMPHASIS", 1), kCycle = knob("PJ_CYCLE", 1);
  std::map<size_t, ParallelPlan::Move> mv;
  auto move = [&](size_t n, double dt, int dv, double off) {
    ParallelPlan::Move& m = mv.emplace(n, ParallelPlan::Move{n, 0.0, l[n].velocity, -1}).first->second;
    m.dt = kOn * dt;
    m.velocity = std::clamp(m.velocity + int(std::lround(kOn * dv)), 1, 127);
    if (off >= 0) m.off = off;
  };
  auto dtOf = [&](size_t n) {
    const auto it = mv.find(n);
    return it == mv.end() ? 0.0 : it->second.dt;
  };
  // (a group to where it should be heard, against the band: `to` s from the mean of ride and bass, or the later of them)
  auto place = [&](const Group& x, double to, bool behind) {
    const double r = at(ride, x.b), b = at(bass, x.b), o = at(own, x.b);
    const double ref = behind ? std::max(r, b) : 0.5 * (r + b);
    return std::clamp(ref + to, -0.012, 0.022) - o;
  };
  Rng rng(0x9a11);
  std::map<char, int> exits, ornaments;
  static const double kOrn = knob("PJ_PARALLEL_ORNAMENT", 0.65);
  char lastOrn = 0;
  Rng ornRng(0x0712);
  auto keyFree = [&](int key, double a, double z) {
    for (const BassPlayed& p : l)
      if (p.key == key && p.t < z && p.off > a) return false;
    for (const auto& x : out.graces)
      if (x.key == key && x.t < z && x.off > a) return false;
    return key >= 21 && key <= 108;
  };
  double sumFloat = 0;
  int cycled = 0;
  if (kCycle > 0 && !cycles.empty()) {
    std::vector<char> taken(g.size(), 0);
    for (const Run& r : runs)
      for (size_t k : r.at) taken[k] = 1;
    for (size_t k = 0; k < g.size(); ++k) {
      const Group& x = g[k];
      if (taken[k] || !inCycle(x.b)) continue;
      const bool low = x.note.size() == 2 && l[x.note[1]].key < 60 && ((l[x.note[1]].key - l[x.note[0]].key) == 7 || (l[x.note[1]].key - l[x.note[0]].key) == 12);
      if (x.shape.empty() && !(modal && low)) continue;
      ++cycled;
      const double fr = x.b - std::floor(x.b + 0.1);
      const bool off = fr > 0.35, tonic = tonics.count(std::lround(x.b / 2)) && std::fabs(x.b / 2 - std::lround(x.b / 2)) < 0.4;
      const double dt = place(x, kCycle * (modal ? 0.007 : off ? -0.004 : 0.0), modal);
      const double bl = lenAt(x.t);
      for (size_t n : x.note) {
        double end = -1;
        if (!modal && off && l[n].off - l[n].t > 0.45 * bl && l[n].off - l[n].t < 1.2 * bl) end = l[n].t + dt + 0.4 * bl;  // (dry)
        move(n, dt, modal ? (low ? 4 : 0) : tonic ? 3 : 0, end);
      }
    }
  }
  int heavy = 0;
  for (const Run& r : runs) {
    const double len = lenAt(g[r.at.front()].t), fl = std::min(kFloat * std::clamp(std::sqrt(len / 0.4), 0.6, 1.4) * (ballad ? 1.2 : 1.0), 0.04 * len);
    for (size_t k = 0; k < r.at.size(); ++k) {
      const Group& x = g[r.at[k]];
      const double w = std::min(1.0, 0.6 + 0.4 * k) * (grooves.kindAt(x.b) == 's' ? 0.5 : 1.0);
      const double dt = place(x, w * fl, true);
      sumFloat += w * fl;
      const size_t n = x.note.size();
      double inner = 0;
      for (size_t j = 0; j + 1 < n; ++j) inner += l[x.note[j]].velocity / double(std::max<size_t>(1, n - 1));
      const bool voiced = l[x.note.back()].velocity > inner + 8;  // (the player's own voicing is kept)
      for (size_t j = 0; j < n; ++j) {
        const bool top = j + 1 == n, mid = j > 0 && !top;
        move(x.note[j], dt + (mid ? 0.0003 + 0.0005 * rng.unit() : 0.0), voiced ? 0 : top ? 3 : mid ? -5 : -2, -1);
      }
    }
    const Group& z = g[r.at.back()];
    const Group& y = g[r.at[r.at.size() - 2]];
    const size_t topN = r.last.back();
    const bool up = l[topN].key > l[g[r.at[r.at.size() - 2]].note.back()].key;
    // The way out: the next chord within two beats and a half, or a line.
    size_t xi = r.at.back() + 1;
    int singles = 0;
    while (xi < g.size() && g[xi].shape.empty() && g[xi].b - z.b <= 2.6) { singles += g[xi].note.size() == 1; ++xi; }
    const bool chord = xi < g.size() && !g[xi].shape.empty() && g[xi].b - z.b <= 2.6;
    auto all = [&](const Group& x, double to, int dv) {
      const double dt = place(x, to, false);
      for (size_t n : x.note) move(n, dt, dv, -1);
    };
    char kind = 0;
    if (chord && !used[xi]) {
      const Group& x = g[xi];
      std::set<int> pc, keys;
      for (size_t n : x.note) { pc.insert(l[n].key % 12); keys.insert(l[n].key); }
      bool dim = pc.size() == 4;
      for (int p : pc) dim &= (p - *pc.begin()) % 3 == 0;
      const double fr = x.b - std::floor(x.b), next = std::fmod(std::floor(x.b) + 1, bpb);
      const bool last = std::fabs(next) < 0.01 || (bpb >= 3.5 && std::fabs(next - 2) < 0.01);
      if (dim) {
        kind = 'd';
        all(x, 0.005, -6);
        size_t yi = xi + 1;
        while (yi < g.size() && g[yi].shape.empty() && g[yi].b - x.b <= 2.1) ++yi;
        if (yi < g.size() && !g[yi].shape.empty() && g[yi].b - x.b <= 2.1 && !used[yi]) all(g[yi], -0.005, 6);
      } else if (fr > 0.35 && fr < 0.82 && last) {
        kind = 'p';
        all(x, -0.006, 5);
      } else if (keys.count(l[topN].key) || l[topN].off > x.t + 0.05) {
        kind = 'o';
        all(x, 0, 3);
        // (held to the new chord if struck again there, over it if not)
        const double till = keys.count(l[topN].key) ? x.t - 0.012 : l[topN].off + 0.08 * len;
        if (till > l[topN].off) move(topN, dtOf(topN) / kOn, 0, till);
      } else {
        kind = 'c';
        all(x, 0, 3);
      }
    } else if (!chord && singles >= 3) {
      // (the line: single notes close together, to the first that lands on a beat 1)
      std::vector<size_t> s;
      for (size_t k = r.at.back() + 1; k < g.size() && g[k].note.size() == 1 && (s.empty() || g[k].b - g[s.back()].b < 0.7) && s.size() < 12; ++k) {
        s.push_back(k);
        const double in = std::fmod(g[k].b + 0.12, bpb);
        if (in < 0.24 && s.size() >= 4) {
          kind = 't';
          break;
        }
      }
      if (kind) {
        const double t0 = g[s.front()].t, t1 = g[s.back()].t, d0 = place(g[s.front()], 0.5 * fl, true), d1 = place(g[s.back()], 0, false);
        for (size_t k : s) {  // (late at first, the gaps 8 % shorter at the end, the last on time)
          const double u = (g[k].t - t0) / std::max(1e-6, t1 - t0);
          move(g[k].note[0], d0 + u * (d1 - d0) + std::min(0.012, 0.04 * (t1 - t0)) * (4 * u * (1 - u)) * 0.5, k == s.back() ? 4 : 0, -1);
        }
      }
    }
    ++exits[kind ? kind : '-'];
    // The simple landing: the chord of the way out, or the last of the planing itself where nothing follows.
    const size_t li = kind == 'c' || kind == 'o' || kind == 'p' ? xi : r.at.back();
    const Group& x = g[li];
    bool done = false;
    const int heavyBefore = heavy;
    if (kind != 'd' && kind != 't') {
      const double gap = li + 1 < g.size() ? g[li + 1].b - x.b : 8.0;
      const double step = (z.b - g[r.at.front()].b) / double(r.at.size() - 1), one = std::fmod(x.b + 0.1, bpb);
      const bool strong = one < 0.25 || (bpb >= 3.5 && one >= 2 && one < 2.25);
      double held = 0;  // (beats: how long its top sounds)
      const size_t top = x.note.back();
      held = (l[top].off - l[top].t) / lenAt(x.t);
      if (gap >= 0.9 && gap > 1.25 * step) {
        if (li == r.at.back()) all(x, 0, strong ? 4 : -4);  // (from the float to the anchor)
        else if (strong) all(x, kind == 'p' ? -0.006 : 0, 2);
        else if (kind != 'p') all(x, 0, -6);  // (an exhale)
        const double tAt = x.t + dtOf(top), taper = strong ? 1.0 : 0.75, bl = lenAt(x.t), bpm = 60 / bl;
        const bool cyc = inCycle(x.b);
        const bool grounded = grooves.kindAt(x.b) == 'g';
        // (the decoration as the point: where there is time for it)
        double em = 0;
        if (strong && held > 1.8 && gap > 1.8 && bpm <= 160 && kind != 'p' && (!cyc || modal))
          em = kEmph * std::min(0.75, 0.3 + 0.2 * (ballad || bpm < 90) + 0.2 * grounded + 0.2 * (l[z.note.back()].velocity > l[g[r.at.front()].note.back()].velocity + 4));
        if (ornRng.unit() < em * std::min(1.0, kOn)) {
          const int k0 = l[top].key;
          const std::vector<size_t>& sh = x.shape.front();
          std::vector<std::pair<char, double>> may;
          bool ok = true;
          for (size_t n : sh) ok &= keyFree(l[n].key + 1, x.t - 0.02, x.t + 0.65 * bl);
          if (ok && gap > 2) may.push_back({'W', 0.4});
          int hist[12] = {};
          for (const BassPlayed& p : l)
            if (std::fabs(p.t - x.t) < 8 * bl) ++hist[p.key % 12];
          const int above = k0 + (hist[(k0 + 1) % 12] > hist[(k0 + 2) % 12] ? 1 : 2);
          const double room = li > 0 ? (x.t - g[li - 1].t) / bl : 8;
          if (room > 1.5 && keyFree(k0, x.t - 1.2 * bl, x.t - 0.01) && keyFree(above, x.t - 1.2 * bl, x.t + 0.02)) may.push_back({'M', modal ? 0.4 : 0.2});
          if (x.note.size() >= 4 && k0 - l[x.note.front()].key >= 14) may.push_back({'S', modal ? 0.5 : 0.25});
          int third = -1;  // (a dominant's: its major third, with a seventh a tritone off and a root)
          std::set<int> pc;
          for (size_t n : x.note) pc.insert(l[n].key % 12);
          for (size_t n : sh)
            if (pc.count((l[n].key + 6) % 12) && pc.count((l[n].key + 8) % 12) && keyFree(l[n].key - 1, x.t - 0.05, x.t + 0.1)) third = l[n].key;
          if (third >= 0) may.push_back({'G', 0.4});
          double sum = 0;
          for (auto& [c, w] : may) sum += (w *= c == lastOrn ? 0.3 : 1.0);
          double d = ornRng.unit() * sum;
          char orn = 0;
          for (auto& [c, w] : may)
            if (!orn && (d -= w) <= 0) orn = c;
          const double v = l[top].velocity;
          auto add = [&](int key, double a, double b, double vel) { out.graces.push_back({top, a, b, key, std::clamp(int(std::lround(vel)), 8, 115)}); };
          double target = tAt;
          if (orn == 'W') {
            target = tAt + std::min(0.55 * bl, 0.4);
            for (size_t n : sh) add(l[n].key + 1, tAt + 0.003 + 0.0006 * ornRng.unit(), target + 0.006, (n == top ? 1.12 : 0.95) * v);
            for (size_t n : x.note) {  // (the voicing after it, at 0.6; what lies under it, the bass, stays on the beat)
              const bool of = std::find(sh.begin(), sh.end(), n) != sh.end();
              if (of) move(n, (target - l[n].t) / kOn, int(-0.4 * l[n].velocity), std::max(l[n].off, target + 0.3 * bl));
            }
            out.bloom.push_back({tAt + 0.02, target + 0.012});
          } else if (orn == 'M') {
            const size_t n = std::max<size_t>(6, 2 * size_t(std::lround(1.05 * bl / 0.17)));
            const double t0 = tAt - 1.1 * bl + 0.01, T = 1.1 * bl - 0.03;
            const std::vector<double> gaps = arcGaps('e', n, 0.8, ornRng);
            double a = t0;
            for (size_t j = 0; j < n; ++j) {
              const double u = double(j) / double(n - 1);
              add(j % 2 ? k0 : above, a, a + 0.97 * gaps[j] * T - 0.003, v * (0.6 + 0.4 * std::sin(M_PI * std::min(1.0, 0.75 * u))));
              a += gaps[j] * T;
            }
            for (size_t m : x.note) move(m, dtOf(m) / kOn, int(-0.28 * l[m].velocity), -1);
          } else if (orn == 'S') {
            double t = tAt + 0.006;
            const size_t n = x.note.size();
            for (size_t j = 0; j < n; ++j) {
              const double u = n > 1 ? double(j) / double(n - 1) : 1;
              move(x.note[j], (t - l[x.note[j]].t) / kOn, int(std::lround(-6 + 12 * u)), -1);
              t += (0.042 - 0.026 * u) * std::clamp(bl / 0.6, 0.6, 1.3);
            }
          } else if (orn == 'G') {
            for (size_t m : x.note)
              if (l[m].key == third) {
                add(third - 1, tAt - 0.004, tAt + 0.062, 0.95 * l[m].velocity);
                move(m, dtOf(m) / kOn, 6, -1);
              }
          }
          if (orn) {
            ++heavy;
            ++ornaments[orn];
            lastOrn = orn;
            done = true;
            for (size_t k = 0; k < r.at.size(); ++k)  // (grown into)
              for (size_t m : g[r.at[k]].note)
                if (r.at[k] != li && mv.count(m)) mv[m].velocity = std::clamp(mv[m].velocity + int(std::lround(5.0 * k / double(r.at.size() - 1))), 1, 127);
            for (size_t k = li + 1; k < g.size() && g[k].b - x.b < 2; ++k)  // (room for the band)
              if (l[g[k].note.back()].key < 57)
                for (size_t m : g[k].note) move(m, dtOf(m) / kOn, -6, -1);
            double soon = 1e9;
            for (size_t m : x.note) soon = std::min(soon, l[m].off);
            if (orn != 'W' && soon > x.t + 0.2) out.clear.push_back(target + 0.012);
          }
        }
        if (!done && ornRng.unit() < kOrn * std::min(1.0, kOn)) {
          // (its neighbours above and below, by what is played for eight beats round)
          int hist[12] = {};
          for (const BassPlayed& p : l)
            if (std::fabs(p.t - x.t) < 8 * bl) ++hist[p.key % 12];
          const int k0 = l[top].key, above = k0 + (hist[(k0 + 1) % 12] > hist[(k0 + 2) % 12] ? 1 : 2), below = k0 - 1;
          const double room = li > 0 ? (x.t - g[li - 1].t) / bl : 8;
          const bool slow = ballad || bpm < 90, quick = bpm > 200;
          std::vector<std::pair<char, double>> may;
          {
            bool ok = x.shape.size() > 0;
            if (ok)
              for (size_t n : x.shape.front()) ok &= keyFree(l[n].key + (up ? -1 : 1), x.t - 0.1, x.t + 0.02);
            if (ok && room > 0.4) may.push_back({'C', slow ? 0.15 : 0.35});
          }
          if (held > 1.2 && gap > 1.2 && !quick && keyFree(above, x.t, x.t + bl) && keyFree(below, x.t, x.t + bl)) may.push_back({'T', slow ? 0.3 : 0.18});
          if (room > 0.8 && li > 0 && keyFree(above, x.t - 0.5 * bl, x.t + 0.02) && keyFree(below, x.t - 0.5 * bl, x.t + 0.02)) may.push_back({'E', slow ? 0.15 : 0.35});
          if (x.note.size() >= 3 && held > 0.6 && !quick) may.push_back({'R', slow ? 0.4 : 0.15});
          // (in a cycle only the short ones; the modal pianist crushes and rolls, the linear one turns and encloses)
          for (auto& [c, w] : may) w *= cyc && (c == 'T' || c == 'R' || (c == 'C' && !modal)) ? 0.0 : modal ? (c == 'C' || c == 'R' ? 1.6 : 0.6) : 1.0;
          double sum = 0;
          for (auto& [c, w] : may) sum += (w *= c == lastOrn ? 0.3 : 1.0);
          double d = ornRng.unit() * sum;
          char orn = 0;
          for (auto& [c, w] : may)
            if (!orn && w > 0 && (d -= w) <= 0) orn = c;
          const double v = l[top].velocity * taper;
          auto add = [&](int key, double a, double b, double vel) { out.graces.push_back({top, a, b, key, std::clamp(int(std::lround(vel)), 8, 110)}); };
          if (orn == 'C') {  // (the whole voicing from a half step off, let go as the target sounds)
            const double lead = std::clamp(0.12 * bl, 0.035, 0.06) + 0.006 * ornRng.sym();
            for (size_t n : x.shape.front()) add(l[n].key + (up ? -1 : 1), tAt - lead + 0.0006 * ornRng.unit(), tAt + 0.006, 0.45 * v);
          } else if (orn == 'T') {  // (after the chord, the top voice alone, a little behind)
            const bool turn = held > 2.4 && ornRng.unit() < 0.5;
            const double s = std::clamp(0.17 * bl, 0.055, 0.1);
            double a = tAt + std::clamp(0.45 * bl, 0.16, 0.4) + 0.010;
            double end = l[top].off + dtOf(top);
            for (const BassPlayed& p : l)
              if (p.key == k0 && p.t > x.t + 0.05) end = std::min(end, p.t - 0.02);
            if (end > a + 4 * s + 0.1) {
              move(top, dtOf(top) / kOn, 0, a - 0.002);
              add(above, a, a + 1.1 * s, 0.55 * v);
              if (turn) {
                add(k0, a + s, a + 2 * s - 0.003, 0.5 * v);
                add(below, a + 2 * s, a + 3.1 * s, 0.48 * v);
                add(k0, a + 3.1 * s, end, 0.55 * v);
              } else {
                add(k0, a + s, end, 0.55 * v);
              }
            } else {
              orn = 0;
            }
          } else if (orn == 'E') {  // (above, below, the goal; the planing let go for them)
            const double s = std::min(0.19 * bl, 0.13), a = tAt - 2 * s - 0.004;
            for (size_t n : g[li - 1].note)
              if (l[n].off + dtOf(n) > a - 0.01 && l[n].off < x.t + 0.3 * bl) move(n, dtOf(n) / kOn, 0, std::max(l[n].t + dtOf(n) + 0.05, a - 0.015));
            add(above, a, a + 0.95 * s, 0.68 * v);
            add(below, a + s, tAt + 0.004, 0.74 * v);
            if (strong) move(top, dtOf(top) / kOn, 3, -1);
          } else if (orn == 'R') {  // (from the bottom, the top on the beat)
            const double per = std::clamp(0.045 * bl, 0.011, 0.028);
            for (size_t j = 0; j < x.note.size(); ++j)
              move(x.note[j], dtOf(x.note[j]) / kOn - per * double(x.note.size() - 1 - j) * (1 + 0.1 * ornRng.sym()), j + 1 == x.note.size() ? 2 : -3, -1);
          }
          if (orn) { ++ornaments[orn]; lastOrn = orn; done = true; }
        }
        double soon = 1e9;
        for (size_t n : x.note) soon = std::min(soon, l[n].off);
        if (heavyBefore == heavy && soon > x.t + 0.2) out.clear.push_back(tAt + 0.012);
      }
    }
    // A slip into the last of them, where it has room: crushed from the side it came from, unaccented, the target a little later.
    if (!done && rng.unit() < kSlip * kOn && z.b - y.b > 0.6 && l[topN].off - l[topN].t > 0.6 * len) {
      const int key = l[topN].key + (up ? -1 : 1);
      if (keyFree(key, z.t - 0.12, z.t + 0.06)) {
        for (size_t n : z.note) move(n, dtOf(n) / kOn + 0.003, 0, -1);
        const double t = z.t + dtOf(topN);
        out.graces.push_back({topN, t - std::min(0.055, 0.14 * len), t + 0.004, key, std::clamp(int(0.5 * l[topN].velocity), 8, 60)});
      }
    }
  }
  // The same chord again and again.
  static const double kRep = knob("PJ_REPEAT", 1), kRepOrn = knob("PJ_REPEAT_ORNAMENT", 0.5);
  int vamps = 0, hits = 0, repCrush = 0, repSlide = 0, repRoll = 0;
  if (kRep > 0) {
    Rng repRng(0x4e7e);
    for (size_t a = 0; a < g.size();) {
      if (g[a].shape.empty() || used[a]) { ++a; continue; }
      std::vector<size_t> r{a};
      size_t k = a + 1;
      std::vector<size_t> sh = g[a].shape.front();
      for (; k < g.size(); ++k) {
        if (g[k].shape.empty()) { if (g[k].b - g[r.back()].b > 1.25 * bpb) break; continue; }
        const auto& s2 = g[k].shape.front();
        bool same = !used[k] && s2.size() == sh.size() && g[k].b - g[r.back()].b <= 1.25 * bpb;
        for (size_t j = 0; same && j < sh.size(); ++j) same = l[s2[j]].key == l[sh[j]].key;
        if (!same) break;
        r.push_back(k);
      }
      const size_t after = k;
      if (r.size() >= 4) {
        ++vamps;
        hits += int(r.size());
        const double bar0 = std::floor((g[r.front()].b + 0.35) / bpb), bars = std::floor((g[r.back()].b + 0.35) / bpb) - bar0 + 1;
        double lastOrnBar = -9;
        for (size_t j = 0; j < r.size(); ++j) {
          const Group& x = g[r[j]];
          const double bar = std::floor((x.b + 0.35) / bpb) - bar0, bl = lenAt(x.t);
          int stage;  // (0 the anchor, 1 and 2 the drift, 3 the push)
          if (bars >= 4) stage = int(bar) % 4;
          else stage = j == 0 ? 0 : j + 1 == r.size() ? 3 : j * 2 < r.size() ? 1 : 2;
          const double to = kRep * (stage == 0 ? 0.0 : stage == 3 ? -0.005 : 0.005);
          const double dt = place(x, to, stage == 1 || stage == 2);
          const size_t n = x.note.size();
          for (size_t q = 0; q < n; ++q)
            move(x.note[q], dt, stage == 3 ? 3 : (stage == 1 || stage == 2) && q > 0 && q + 1 < n ? -4 : 0, -1);
          const size_t top = x.note.back();
          const auto& s2 = x.shape.front();
          if (stage == 0 || bar == lastOrnBar || 60 / bl > 220 || inCycle(x.b)) continue;
          const double loop = std::floor(bar / 4), p = kRepOrn * (loop > 0 ? 0.7 : 1.0);
          if (repRng.unit() > p) continue;
          const double gapAfter = (r[j] + 1 < g.size() ? g[r[j] + 1].b : x.b + 8) - x.b, room = r[j] > 0 ? x.b - g[r[j] - 1].b : 8;
          const double held = (l[top].off - l[top].t) / bl, tAt = x.t + dtOf(top), v = l[top].velocity;
          auto add = [&](int key, double a2, double z2, double vel) { out.graces.push_back({top, a2, z2, key, std::clamp(int(std::lround(vel)), 8, 110)}); };
          if (stage == 1 && room > 0.5) {
            bool ok = true;
            for (size_t m : s2) ok &= keyFree(l[m].key - 1, x.t - 0.1, x.t + 0.02);
            if (!ok) continue;
            const double lead = std::clamp(0.12 * bl, 0.035, 0.06);
            for (size_t m : s2) add(l[m].key - 1, tAt - lead + 0.0006 * repRng.unit(), tAt + 0.006, 0.42 * v);
            ++repCrush;
            lastOrnBar = bar;
          } else if (stage == 2 && held > 1.1 && gapAfter > 1.4) {
            // (the voicing over its lowest note: up a step of what is played here, and back, an eighth each)
            bool scale[12] = {};
            int hist[12] = {}, most = 0;
            for (const BassPlayed& y : l)
              if (std::fabs(y.t - x.t) < 16 * bl) most = std::max(most, ++hist[y.key % 12]);
            for (const BassPlayed& y : bassLine)
              if (std::fabs(y.t - x.t) < 16 * bl) ++hist[y.key % 12];
            for (int c = 0; c < 12; ++c) scale[c] = hist[c] >= std::max(1, most / 12);
            auto stepUp = [&](int key) {
              for (int d = 1; d <= 2; ++d)
                if (scale[(key + d) % 12] && (d == 2 || !scale[(key + 2) % 12])) return key + d;
              return key + 2;
            };
            const double e = 2.0 / 3 * bl * std::min(1.0, held / 1.6), t1 = tAt + e, t2 = t1 + std::max(0.09, bl / 3);
            bool ok = t2 + 0.1 < l[top].off + dt + 0.05;
            for (size_t m : s2) ok &= keyFree(stepUp(l[m].key), t1 - 0.02, t2 + 0.02) || std::any_of(s2.begin(), s2.end(), [&](size_t w) { return l[w].key == stepUp(l[m].key); });
            for (size_t m : s2) ok &= l[m].off + dt > t2 + 0.05;
            if (!ok) continue;
            for (size_t m : s2) {
              const double end = l[m].off + dt;
              add(stepUp(l[m].key), t1, t2 - 0.006, 0.66 * v);
              add(l[m].key, t2, end, 0.72 * v);
              move(m, dtOf(m) / kOn, 0, t1 - 0.004);
            }
            ++repSlide;
            lastOrnBar = bar;
          } else if (stage == 3 && held > 0.5) {
            const double per = std::clamp(0.04 * bl, 0.01, 0.024);
            for (size_t q = 0; q < n; ++q) move(x.note[q], dtOf(x.note[q]) / kOn - per * double(n - 1 - q), q + 1 == n ? 4 : -2, -1);
            ++repRoll;
            lastOrnBar = bar;
          }
        }
      }
      a = std::max(after, a + 1);
    }
  }
  for (const auto& [n, m] : mv) out.moves.push_back(m);
  if (summary && (!runs.empty() || cycled || vamps)) {
    char buf[1000];
    std::snprintf(buf, sizeof buf, "the pianist's parallel movements: %zu, %d chords floating %.1f ms behind; out of them: %d anticipated, %d a top note held, %d by a diminished chord, %d by a line, %d on the beat, %d into nothing; %zu notes added (%d landings crushed into, %d turned, %d enclosed, %d rolled; the decoration itself the point: %d leant on, %d trilled, %d swept, %d smeared); the pianist %s; %zu Coltrane cycles, %d chords in them; the same chord again in %d places, %d hits: %d crushed, %d slid and back, %d rolled",
                  runs.size(), planed, 1000 * sumFloat / std::max(1, planed), exits['p'], exits['o'], exits['d'], exits['t'], exits['c'], exits['-'], out.graces.size(), ornaments['C'], ornaments['T'], ornaments['E'], ornaments['R'], ornaments['W'], ornaments['M'], ornaments['S'], ornaments['G'], modal ? "modal" : "linear", cycles.size(), cycled, vamps, hits, repCrush, repSlide, repRoll);
    *summary = buf;
  }
  return out;
}

std::vector<SoftPedal> planSoftPedal(const std::vector<BassPlayed>& piano, const std::vector<BassPlayed>& lead, const std::vector<Veil>& veils,
                                     bool own, const std::vector<DrumTempo>& tempo, double bpb, std::string* summary) {
  std::vector<SoftPedal> out;
  if (piano.size() < 48 || (!own && veils.empty()) || !(bpb > 0 && std::isfinite(bpb))) return out;
  auto at = [&](double t) { return drumBeatAt(tempo, t); };
  auto tempoAtBeat = [&](double q) { return tempoAtBeatSafe(tempo, q); };
  const double last = at(piano.back().t);
  if (!std::isfinite(last) || !(last >= 0 && last < kMaxPlanBeats)) return out;
  const long beats = long(std::max(0.0, last)) + 2;
  std::vector<double> v(beats + 1, 0), n(beats + 1, 0), lv(beats + 1, 0), ln(beats + 1, 0);
  std::vector<double> right;                     // (the right hand's onsets, beats)
  std::vector<std::set<std::pair<int, int>>> tune(size_t(beats / (8 * bpb)) + 2);  // (by 8 bars: place in eighths, key)
  std::vector<int> vel, lvel;
  for (const BassPlayed& p : piano) {
    const double b = at(p.t);
    const long q = std::clamp(long(std::floor(b + 0.1)), 0L, beats - 1);
    v[q + 1] += p.velocity;
    n[q + 1] += 1;
    vel.push_back(p.velocity);
    if (p.key >= 60) {
      right.push_back(b);
      const size_t k = size_t(std::max(0.0, (b + 0.1) / (8 * bpb)));
      if (k < tune.size()) tune[k].insert({int(std::lround(2 * (b - 8 * bpb * k))), p.key});
    }
  }
  for (const BassPlayed& p : lead) {
    const long q = std::clamp(long(std::floor(at(p.t) + 0.1)), 0L, beats - 1);
    lv[q + 1] += p.velocity;
    ln[q + 1] += 1;
    lvel.push_back(p.velocity);
  }
  for (long q = 0; q < beats; ++q) { v[q + 1] += v[q]; n[q + 1] += n[q]; lv[q + 1] += lv[q]; ln[q + 1] += ln[q]; }
  auto mean = [&](const std::vector<double>& s, const std::vector<double>& c, double a, double z) {
    const long x = std::clamp(long(a), 0L, beats), y = std::clamp(long(z), 0L, beats);
    return c[y] - c[x] >= 3 ? (s[y] - s[x]) / (c[y] - c[x]) : -1.0;
  };
  std::sort(vel.begin(), vel.end());
  std::sort(lvel.begin(), lvel.end());
  std::sort(right.begin(), right.end());
  const double med = vel[vel.size() / 2], leadMed = lvel.empty() ? 0 : lvel[lvel.size() / 2];
  const double allN = n[beats] / std::max(1L, beats);
  double w = 0, depth = 0, since = -99;
  int full = 0, half = 0, told = 0, declined = 0;
  long down = 0;
  for (long q = 0; q < beats - 1; ++q) {
    down += depth > 0;
    const double len = tempoAtBeat(q).len, bpm = 60 / len;
    const double here = mean(v, n, q - bpb, q + 2 * bpb), next = mean(v, n, q + bpb, q + 5 * bpb), before = mean(v, n, q - 3 * bpb, q + bpb);
    const bool leads = ln[std::clamp(q + long(2 * bpb), 0L, beats)] - ln[std::clamp(q - long(bpb), 0L, beats)] >= 3;
    const double lh = leads ? mean(lv, ln, q - bpb, q + 2 * bpb) : -1;
    double said = 0;
    for (const Veil& x : veils)
      if (q >= x.from - 0.1 && q < x.to - 0.1) said = std::max(said, x.depth);
    double T = 0;
    if (own && here >= 0) {
      const double quiet = std::clamp((med - here) / 10, -1.0, 1.0), slow = std::clamp((100 - bpm) / 30, 0.0, 1.0);
      const double behind = lh >= 0 ? std::clamp((leadMed - lh) / 8, 0.0, 1.0) * (here <= med ? 1 : 0) : 0;
      const size_t k = size_t(q / (8 * bpb));
      double again = 0;
      if (!leads && k > 0 && k < tune.size() && tune[k].size() >= 8) {
        int same = 0;
        for (const auto& x : tune[k]) same += tune[k - 1].count(x) > 0;
        again = same >= 0.5 * tune[k].size() ? 1 : 0;
      }
      const double rise = next >= 0 && before >= 0 ? std::clamp((next - before) / 10, 0.0, 1.0) : 0;
      const double busy = std::clamp(((n[std::min(beats, q + long(bpb))] - n[std::max(0L, q - long(bpb))]) / (2 * bpb) / std::max(0.1, allN) - 1.3), 0.0, 1.0);
      T = 0.15 + 0.5 * quiet + 0.3 * slow + 0.4 * behind + 0.25 * again - 0.5 * rise - 0.4 * busy;
    }
    if (said > 0) {  // (told: the pianist agrees unless playing out)
      if (here >= 0 && here > med + 8) ++declined;
      else T = std::max(T, 0.9);
    }
    w += (std::clamp(T, 0.0, 1.0) - w) * (1 - std::exp(-1 / 4.0));
    // Only where the right hand rests (0.6 of a beat or more before the next note) or at a bar's start.
    const auto nx = std::lower_bound(right.begin(), right.end(), q - 0.05);
    const double gap = nx == right.end() ? 9 : nx == right.begin() ? 9 : *nx - *(nx - 1);
    const bool place = gap > 0.6 || std::fmod(double(q), bpb) < 0.5;
    if (!place || q - since < 4 * bpb) continue;
    double want = depth;
    if (depth == 0 && w > 0.6) want = said > 0 ? said : bpm < 85 && !leads ? 1.0 : 0.5;
    else if (depth > 0 && w < 0.35) want = 0;
    if (want == depth) continue;
    const DrumTempo x = tempoAtBeat(q);
    const double t = x.t + (q - x.beat) * x.len - 0.08;
    out.push_back({std::max(0.0, t), want});
    if (want > 0) { ++(want > 0.66 ? full : half); told += said > 0; }
    depth = want;
    since = q;
  }
  if (depth > 0) out.push_back({piano.back().t + 6, 0});
  if (summary && (full || half || declined)) {
    char buf[240];
    std::snprintf(buf, sizeof buf, "the pianist's soft pedal: pressed %d times full, %d half, down %.0f %% of the piece; %d of them the director's word (a mute's phrases), the rest the pianist's own%s", full, half, 100.0 * down / std::max(1L, beats), told,
                  declined ? "; kept up where playing out" : "");
    *summary = buf;
  }
  return out;
}

std::vector<Breath> planBreath(const std::vector<BassPlayed>& piano, std::string* summary) {
  std::vector<Breath> out;
  if (piano.size() < 16) return out;
  // A phrase: the right hand's line (from middle C up) to a rest of 0.45 s or more, or 1.6 times its usual gap.
  std::vector<BassPlayed> l;
  for (const BassPlayed& p : piano)
    if (p.key >= 60 && (l.empty() || p.t - l.back().t > 0.03)) l.push_back(p);
  if (l.size() < 8) return out;
  std::vector<double> gaps;
  for (size_t i = 1; i < l.size(); ++i) gaps.push_back(l[i].t - l[i - 1].t);
  std::vector<double> g = gaps;
  std::nth_element(g.begin(), g.begin() + g.size() / 2, g.end());
  const double far = std::max(0.45, 1.6 * g[g.size() / 2]);
  size_t a = 0;
  Rng rng(0xb3ea);
  double lastBreath = -9;
  int in = 0;
  for (size_t i = 1; i <= l.size(); ++i) {
    if (i < l.size() && (gaps[i - 1] <= far || l[i].t - l[a].t < 1.5)) continue;
    const double t0 = l[a].t, t1 = l[i - 1].t, free = a ? t0 - l[a - 1].t : 2.0;
    // In before it: as long as the rest allows, deeper before a long phrase; out from the phrase's end.
    const double need = std::clamp(0.25 + 0.06 * (t1 - t0), 0.3, 1.1), secs = std::min(need, 0.8 * free);
    if (t0 - secs - 0.06 > lastBreath + 0.15 && secs > 0.18) {
      out.push_back({t0 - 0.06 - secs, true, secs, std::clamp(0.5 + 0.1 * (t1 - t0), 0.5, 1.0) * (1 + 0.15 * rng.sym())});
      ++in;
    }
    if (i < l.size() && gaps[i - 1] > 0.9) {
      const double o = std::min(1.2, 0.5 * gaps[i - 1]);
      out.push_back({t1 + 0.1, false, o, 0.6 * (1 + 0.15 * rng.sym())});
      lastBreath = t1 + 0.1 + o;
    }
    a = i;
  }
  if (summary) {
    char buf[160];
    std::snprintf(buf, sizeof buf, "the pianist breathes with the phrases: %d in, %d out", in, int(out.size()) - in);
    *summary = buf;
  }
  return out;
}

BassManner chooseBassManner(const std::vector<PocketNote>& notes, const std::vector<DrumTempo>& tempo, double /*bpb*/,
                            const Grooves& grooves, bool latin) {
  BassManner x;
  static const int kWhich = int(knob("PJ_BASS_MANNER", 0));
  if (kWhich < 0 || (latin && kWhich == 0)) return x;
  auto tempoAt = [&](double t) { return tempoAtTimeSafe(tempo, t); };
  std::set<long> beats;
  std::vector<double> lens;
  double first = -1, last = 0;
  int n = 0;
  for (const PocketNote& p : notes) {
    if (p.who != PocketNote::kBass) continue;
    const DrumTempo y = tempoAt(p.t);
    const double b = drumBeatAt(tempo, p.t);
    if (!std::isfinite(b) || !(std::fabs(b) < kMaxPlanBeats)) return x;
    if (first < 0) first = b;
    last = b;
    ++n;
    lens.push_back(y.len);
    if (std::fabs(b - std::round(b)) < 0.15) beats.insert(std::lround(b));
  }
  if (n < 32) return x;
  std::nth_element(lens.begin(), lens.begin() + lens.size() / 2, lens.end());
  const double bpm = 60 / lens[lens.size() / 2], walk = beats.size() / std::max(1.0, last - first);
  std::set<char> kinds;
  int changes = 0;
  for (size_t k = 0; k < grooves.size(); ++k) {
    kinds.insert(grooves[k].kind);
    changes += k > 0 && grooves[k].kind != grooves[k - 1].kind;
  }
  int which = kWhich;
  if (which == 0)
    which = bpm < 95 ? 5 : walk < 0.55 ? 3 : bpm > 200 ? 2 : kinds.size() >= 3 || 3 * changes >= int(grooves.size()) ? 4 : 1;
  x.kind = BassManner::Kind(std::clamp(which, 1, 5));
  switch (x.kind) {
    case BassManner::kFront: x.lean = -3; x.front = x.back = 0.98; x.launch = 1; x.why = "the front edge (ahead, every quarter whole)"; break;
    case BassManner::kSpringy: x.lean = -2; x.four = -3; x.front = 0.97; x.back = 0.72; x.launch = 1.2; x.why = "springy (near the beat, 4 launching, 2 and 4 short)"; break;
    case BassManner::kFloating: x.front = x.back = 0.8; x.why = "floating (short notes, round the beat)"; break;
    case BassManner::kSculpting: x.lean = -0.5; x.follow = 5.5; x.front = 0.98; x.back = 0.9; x.launch = 0.6; x.why = "sculpting (ahead with the drive, behind without)"; break;
    default: x.lean = 7; x.front = x.back = 0.99; x.why = "deep (behind, ringing)"; break;
  }
  return x;
}

}  // namespace pajupilli
