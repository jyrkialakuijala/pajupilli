// A busy texture lightens its held notes: src/busylight.h.
#include "busylight.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>

#include "iqa.h"
#include "knob.h"

namespace pajupilli {

namespace {
double ramp(double x, double a, double b) { return std::clamp((x - a) / (b - a), 0.0, 1.0); }
double smooth(double x, double a, double b) {
  const double t = ramp(x, a, b);
  return t * t * (3 - 2 * t);
}
}  // namespace

int bellShape() {
  static const int k = int(std::lround(knob("PJ_BELL_SHAPE", 3)));
  return k;
}

bool bellProgram(int program) { return (program >= 68 && program <= 71) || (program >= 52 && program <= 54); }

int bellChoose(const BellGroup& g) {
  const int s = bellShape();
  if (s == 1 || s == 2) return s;
  if (s <= 0) return 0;
  static const double kLo = knob("PJ_BELL_SWELL_FROM", 0.5), kHi = knob("PJ_BELL_SWELL_UPTO", 0.6);
  static const double kBeats = knob("PJ_BELL_SWELL_BEATS", 1.5), kNote = knob("PJ_BELL_SWELL_NOTE", 0.25);
  // (time for a rise and a fall: a beat and a half, within 0.6 .. 0.8 s; a phrase's high point a little sooner)
  const double from = std::clamp(kBeats * g.beat, kLo, kHi) * (g.climax ? 0.75 : 1.0);
  if (std::getenv("PJ_BELL_LOG") && g.len > 0.5)
    std::fprintf(stderr, "  bell choice: %.2f s (from %.2f, beat %.3f), notes %.2f s, climax %d cadence %d repeated %d sigh %d choir %d\n", g.len, from, g.beat,
                 g.meanNote, g.climax, g.cadence, g.repeated, g.sigh, g.choir);
  if (g.len < 0.95 * from) return 1;
  if (g.meanNote < kNote) return 1;            // (a fast run slurred: its notes ring off as they go)
  if (g.repeated) return 1;                    // (a note struck again: its own ring)
  if (g.sigh) return 1;                        // (a sigh falls)
  if (g.cadence && !g.climax && g.len < 1.0) return 1;  // (a cadence's note under a second: it falls away)
  return 2;
}

double bellImpulse(int kind, bool choir, double strength) {
  static const double k = knob("PJ_BELL_IMPULSE", 0.04), kMax = knob("PJ_BELL_IMPULSE_MAX", 2.2);
  return kind == 1 && choir ? k * std::clamp(strength, 0.0, kMax) : 0.0;
}

double bellOnset(double db, int kind) {
  static const double k = knob("PJ_BELL_ONSET", 0.4);
  return kind == 1 ? 1 - k * std::clamp(-db / 1.25, 0.0, 1.0) : 1.0;
}

double bellDb(double db, double len, double u, int kind, double depthMul, double curve) {
  static const double kDepth0 = knob("PJ_BELL_DEPTH", 1.7), kCurve0 = knob("PJ_BELL_CURVE", 0.6), kMax = knob("PJ_BELL_MAX", 6);
  const double kDepth = kDepth0 * depthMul, kCurve = curve > 0 ? curve : kCurve0;
  static const double kLow = knob("PJ_BELL_SWELL_LOW", 1.8), kTop = knob("PJ_BELL_SWELL_TOP", 0.3), kAt = knob("PJ_BELL_SWELL_AT", 0.4);
  const double D = std::max(0.0, -db);
  u = std::clamp(u, 0.0, 1.0);
  if (kind == 2) {
    // (sin(pi u^q) peaks where u^q = 1/2)
    const double q = std::log(0.5) / std::log(std::clamp(kAt, 0.05, 0.95));
    return -D * (kLow - (kLow - kTop) * std::sin(M_PI * std::pow(u, q)));
  }
  const double E = std::min(kMax, kDepth * D * std::clamp(std::sqrt(len / 0.37), 0.8, 1.5));
  const double c = kCurve > 0 ? (1 - std::exp(-u / kCurve)) / (1 - std::exp(-1 / kCurve)) : u;
  return -E * c;
}

// --- The meter's and the roles' hierarchy (busylight.h MeterShape).

double meterWeightAt(uint64_t tick, int div, const std::vector<std::pair<uint64_t, long>>& meters, long barTicks, MeterPlace& mp);

bool meterOn() {
  static const bool k = knob("PJ_METER", 1) > 0;
  return k;
}

double meterWeight(uint64_t tick, int div, const std::vector<std::pair<uint64_t, long>>& meters, long barTicks, bool* upbeat, MeterPlace* place) {
  MeterPlace mp;
  const double w = meterWeightAt(tick, div, meters, barTicks, mp);
  mp.w = w;
  if (upbeat) *upbeat = mp.upbeat;
  if (place) *place = mp;
  return w;
}

double meterWeightAt(uint64_t tick, int div, const std::vector<std::pair<uint64_t, long>>& meters, long barTicks, MeterPlace& mp) {
  bool* upbeat = &mp.upbeat;
  if (div <= 0) return 0.5;
  // (the bar and its count from the time signatures, each from its own tick)
  uint64_t t0 = 0;
  long bar = barTicks > 0 ? barTicks : 4L * div, idx0 = 0;
  for (const auto& [mt, mb] : meters) {
    if (mt > tick || mb <= 0) break;
    if (mt > t0) idx0 += long((mt - t0 + uint64_t(bar) - 1) / uint64_t(bar));
    t0 = mt, bar = mb;
  }
  const long pos = long((tick - t0) % uint64_t(bar)), idx = idx0 + long((tick - t0) / uint64_t(bar));
  mp.barStart = tick - uint64_t(pos), mp.bar = bar, mp.pos = pos;
  // (a short bar, one beat in it (3/8, 2/8, 2/4 at most a dotted quarter): the bars are the beats, four to a group:
  // strong, light, the second anchor, the lightest leaning on)
  const bool hyper = bar <= 3L * div / 2;
  static const double kHyper[4] = {1.0, 0.45, 0.75, 0.5};
  const double H = hyper ? kHyper[idx % 4] : 1.0, Hnext = hyper ? kHyper[(idx + 1) % 4] : 1.0;
  const long beat = (bar == 3L * div / 2 || bar == div) ? div / 2 : div;
  mp.beat = beat;
  const int nb = int(std::max(1L, bar / std::max(1L, beat)));
  auto table = [&](int i) {
    static const double k2[] = {1, 0.45}, k3[] = {1, 0.4, 0.5}, k4[] = {1, 0.45, 0.75, 0.5}, k6[] = {1, 0.35, 0.4, 0.75, 0.35, 0.45};
    return nb == 2 ? k2[i] : nb == 3 ? k3[i] : nb == 4 ? k4[i] : nb == 6 ? k6[i] : (i == 0 ? 1.0 : 0.45);
  };
  if (const Iqa& q = iqaPiece(); q.metre) {  // (an additive bar: its groups' heads, not the quarters: iqa.h readMetre)
    if (upbeat) *upbeat = false;
    return 0.25 + 0.75 * q.weight(double(tick) / div);
  }
  if (pos % beat == 0) {
    const int bi = int(pos / beat);
    return bi == 0 ? H : table(std::min(bi, nb - 1)) * (hyper ? 0.75 + 0.25 * H : 1.0);
  }
  if (bar - pos <= beat / 2) {
    if (upbeat) *upbeat = true;
    return 0.5 * (hyper ? 0.8 + 0.2 * Hnext : 1.0);
  }  // (the upbeat into the next bar: crisp, leaning in)
  if (pos % beat == beat / 2) return 0.3;
  return 0.2;
}

std::vector<double> planRoles(const std::vector<LightNote>& notes) {
  static const double kStep = 0.5, kSpan = 1.0;
  std::vector<double> r(notes.size(), 1.0);
  if (!meterOn() || notes.empty()) return r;
  double end = 0;
  for (const LightNote& n : notes) end = std::max(end, n.on);
  const size_t T = size_t(end / kStep) + 2;
  // (each window: each part's onsets, its mean key, its melody's share; the parts' onsets for the doubling)
  struct P { double cnt = 0, nk = 0, keys = 0, mel = 0; std::vector<double> on; std::vector<int> key; };
  std::vector<std::vector<double>> score(T, std::vector<double>(16, -1e9));
  std::vector<std::vector<int>> byWin(T);
  for (size_t i = 0; i < notes.size(); ++i)
    if (notes[i].holds && !notes[i].drum) byWin[std::min(T - 1, size_t(notes[i].on / kStep))].push_back(int(i));
  // (each part's entries: a note after a second and more of its own silence, or its first: a new voice is heard)
  std::vector<double> lastOff(16, -1e9);
  std::vector<std::vector<double>> entries(16);
  {
    std::vector<size_t> by(notes.size());
    for (size_t i = 0; i < by.size(); ++i) by[i] = i;
    std::sort(by.begin(), by.end(), [&](size_t a, size_t b) { return notes[a].on < notes[b].on; });
    for (size_t i : by) {
      const LightNote& n = notes[i];
      if (!n.holds || n.drum) continue;
      if (n.on - lastOff[size_t(n.ch)] >= 1.0) entries[size_t(n.ch)].push_back(n.on);
      lastOff[size_t(n.ch)] = std::max(lastOff[size_t(n.ch)], n.off);
    }
  }
  for (size_t w = 0; w < T; ++w) {
    P p[16];
    const size_t a = w >= size_t(kSpan / kStep) ? w - size_t(kSpan / kStep) : 0, b = std::min(T - 1, w + size_t(kSpan / kStep));
    for (size_t v = a; v <= b; ++v)
      for (int i : byWin[v]) {
        const LightNote& n = notes[size_t(i)];
        P& q = p[n.ch];
        // (its onsets, a chord's notes one: two players on one channel are not twice as busy)
        const bool fresh = q.on.empty() || std::abs(n.on - q.on.back()) > 0.02;
        q.keys += n.key, q.key.push_back(n.key), q.on.push_back(n.on);
        if (fresh) q.cnt += 1, q.mel += n.melody;
        q.nk += 1;
      }
    double maxCnt = 0;
    std::vector<std::pair<double, int>> keyRank;
    for (int c = 0; c < 16; ++c)
      if (p[c].cnt > 0) maxCnt = std::max(maxCnt, p[c].cnt), keyRank.push_back({p[c].keys / p[c].nk, c});
    if (keyRank.empty()) continue;
    std::sort(keyRank.begin(), keyRank.end());
    double s[16];
    for (int c = 0; c < 16; ++c) s[c] = -1e9;
    for (size_t k = 0; k < keyRank.size(); ++k) {
      const int c = keyRank[k].second;
      const double top = keyRank.size() > 1 ? double(k) / double(keyRank.size() - 1) : 1.0;
      // (the melody's, the busiest (the figure goes there), a new entry's (heard for 2 s), the highest's a little)
      const double t = (double(w) + 0.5) * kStep;
      bool entered = false;
      for (double x : entries[size_t(c)]) entered |= x >= t - 1.5 && x <= t + 0.5;
      s[c] = 0.6 * p[c].mel / p[c].cnt + 0.5 * top + 1.0 * p[c].cnt / maxCnt + (entered ? 0.8 : 0.0);
    }
    // (a part doubling another, at its onsets and pitch classes, is its colour: the one heard carrying it leads,
    // a wind (a reed, a voice: the bell's) before a string, the lower channel on a tie)
    for (int c = 0; c < 16; ++c)
      for (int d = 0; d < 16; ++d) {
        if (c == d || p[c].cnt < 3 || p[d].cnt < 3) continue;
        int same = 0;
        for (size_t i = 0; i < p[c].on.size(); ++i)
          for (size_t j = 0; j < p[d].on.size(); ++j)
            if (std::abs(p[c].on[i] - p[d].on[j]) < 0.025 && (p[c].key[i] - p[d].key[j]) % 12 == 0) { ++same; break; }
        if (same < 0.7 * p[c].nk) continue;
        const bool cWeaker = s[c] < s[d] - 0.05 || (std::abs(s[c] - s[d]) <= 0.05 && c > d);
        if (cWeaker) s[c] -= 0.6;
      }
    for (int c = 0; c < 16; ++c) score[w][size_t(c)] = s[c];
  }
  for (size_t i = 0; i < notes.size(); ++i) {
    const LightNote& n = notes[i];
    if (!n.holds || n.drum) continue;
    const size_t w = std::min(T - 1, size_t(n.on / kStep));
    double mx = -1e9;
    for (int c = 0; c < 16; ++c) mx = std::max(mx, score[w][size_t(c)]);
    // (its window and the neighbours: roles pass on, not flicker)
    double acc = 0, wsum = 0;
    for (int dw = -1; dw <= 1; ++dw) {
      const long v = long(w) + dw;
      if (v < 0 || v >= long(T)) continue;
      double m = -1e9;
      for (int c = 0; c < 16; ++c) m = std::max(m, score[size_t(v)][size_t(c)]);
      const double sc = score[size_t(v)][size_t(n.ch)];
      if (sc < -1e8) continue;
      const double k = dw == 0 ? 2 : 1;
      acc += k * std::clamp(1 - (m - sc) / 0.8, 0.0, 1.0), wsum += k;
    }
    r[i] = wsum > 0 ? acc / wsum : 1.0;
  }
  return r;
}

MeterShape meterShape(double w, double role, bool rising, bool upbeat, int start) {
  MeterShape m;
  if (!meterOn()) return m;
  static const double kAcc = knob("PJ_METER_ACCENT", 2.4);
  const double r = std::clamp(role, 0.0, 1.0);
  m.keyDb = kAcc * (0.35 + 0.65 * r) * (w - 0.55);
  m.body = r * (1.25 - 0.5 * w) + (1 - r) * (1.45 - 0.2 * w);
  m.depth = r * (1.4 - 0.75 * w) + (1 - r) * 0.3;
  m.curve = r * (0.3 + 0.5 * w) + (1 - r) * 0.9;
  m.impulse = (0.8 + 0.5 * w) * (0.75 + 0.25 * r);
  if (rising) m.depth *= 0.7;
  if (upbeat) m.depth *= 0.4;
  // (an off-beat phrase beginning, by its case: busylight.h)
  switch (start) {
    case kPickup: m.keyDb = 0.2 * r - 1.0 * (1 - r), m.body *= 1.5, m.depth = 0.35, m.curve = 0.9; break;
    case kAnswer: m.keyDb = 0.5 * r - 1.0 * (1 - r), m.body *= 1.3, m.depth = 1.3, m.curve = 0.25; break;
    case kSyncope: m.keyDb = 0.4 * r - 1.0 * (1 - r), m.body *= 0.8, m.swell = true; break;
    case kRhetoric: m.keyDb = 0.9 * r - 0.6 * (1 - r), m.depth = 1.4, m.curve = 0.2; break;
    default: break;
  }
  return m;
}

std::vector<double> planBusyLight(const std::vector<LightNote>& notes, LightStats* st) {
  static const double kOn = knob("PJ_BUSY_LIGHTEN", 1), kDb = knob("PJ_BUSY_LIGHTEN_DB", 2.5);
  static const double kRate0 = knob("PJ_BUSY_LIGHTEN_RATE", 6), kRate1 = knob("PJ_BUSY_LIGHTEN_RATE1", 24);
  static const double kVoice0 = knob("PJ_BUSY_LIGHTEN_VOICES", 3), kVoice1 = knob("PJ_BUSY_LIGHTEN_VOICES1", 9);
  static const double kLong0 = knob("PJ_BUSY_LIGHTEN_LONG0", 0.8), kLong1 = knob("PJ_BUSY_LIGHTEN_LONG1", 1.6);
  static const double kSmooth = knob("PJ_BUSY_LIGHTEN_SMOOTH", 1.0);
  std::vector<double> db(notes.size(), 0.0);
  LightStats local;
  LightStats& s = st ? *st : local;
  s = LightStats{};
  if (kOn <= 0 || notes.empty()) return db;
  double end = 0;
  for (const LightNote& n : notes) end = std::max(end, n.off);
  const double dt = s.step;
  const size_t T = size_t(end / dt) + 2;
  // The onsets a second over a triangle of +-1 s (a drum stroke half), and the voices moving: the parts with an
  // onset within +-0.75 s (the drums not a voice).
  std::vector<double> rate(T, 0.0);
  std::vector<unsigned> moving(T, 0u);  // (bit per channel)
  const double W = 1.0, Wv = 0.75;
  for (const LightNote& n : notes) {
    const double w = n.drum ? 0.5 : 1.0;
    const long a = std::max(0L, long(std::ceil((n.on - W) / dt))), b = std::min(long(T) - 1, long(std::floor((n.on + W) / dt)));
    for (long k = a; k <= b; ++k) rate[size_t(k)] += w * (1 - std::fabs(k * dt - n.on) / W) / W;
    if (n.drum) continue;
    const long c = std::max(0L, long(std::ceil((n.on - Wv) / dt))), d = std::min(long(T) - 1, long(std::floor((n.on + Wv) / dt)));
    for (long k = c; k <= d; ++k) moving[size_t(k)] |= 1u << (n.ch & 15);
  }
  // (both needed: many notes of few parts is a run, many parts holding still a chord)
  std::vector<double> raw(T);
  for (size_t k = 0; k < T; ++k)
    raw[k] = std::sqrt(ramp(rate[k], kRate0, kRate1) * ramp(__builtin_popcount(moving[k]), kVoice0, kVoice1));
  // (smoothed both ways: the director knows what comes)
  const double a = 1 - std::exp(-dt / std::max(0.05, kSmooth));
  std::vector<double> fw(T), line(T);
  double y = raw[0];
  for (size_t k = 0; k < T; ++k) fw[k] = y += a * (raw[k] - y);
  y = fw[T - 1];
  for (size_t k = T; k-- > 0;) line[k] = y += a * (fw[k] - y);
  s.line.assign(line.begin(), line.end());
  size_t over = 0;
  for (double v : line) over += v > 0.5;
  s.busyShare = double(over) / double(T);
  if (std::getenv("PJ_BUSY_LIGHTEN_LOG"))  // (the line each second: the onsets a second, the voices moving, the line)
    for (size_t k = 0; k < T; k += size_t(std::lround(1 / dt)))
      std::fprintf(stderr, "  busy %5.0f s: %5.1f onsets/s, %2d voices, line %.2f\n", k * dt, rate[k], __builtin_popcount(moving[k]), line[k]);
  auto lineAt = [&](double t) {
    const double x = std::clamp(t / dt, 0.0, double(T - 1));
    const size_t i = size_t(x);
    const double f = x - double(i);
    return i + 1 < T ? line[i] * (1 - f) + line[i + 1] * f : line[i];
  };
  // The notes by their start, for each held note's crowd.
  std::vector<size_t> by(notes.size());
  for (size_t i = 0; i < by.size(); ++i) by[i] = i;
  std::sort(by.begin(), by.end(), [&](size_t x, size_t z) { return notes[x].on < notes[z].on; });
  std::vector<double> ons(by.size());
  double longest = 0;
  for (size_t i = 0; i < by.size(); ++i) ons[i] = notes[by[i]].on, longest = std::max(longest, std::min(20.0, notes[by[i]].off - notes[by[i]].on));
  // (PJ_VOICING_UNISON, 1: a part doubling the melody in unison or octaves over at least half of
  // its note takes the melody's role (0.5) instead of an accompanying part's (1.0), so unison
  // openings are not thinned against Violin I. 0: as before.)
  static const bool kUnison = knob("PJ_VOICING_UNISON", 1) > 0;
  for (size_t i = 0; i < notes.size(); ++i) {
    const LightNote& n = notes[i];
    if (!n.holds || n.drum) continue;
    ++s.notes;
    const double len = std::max(1e-3, n.off - n.on);
    // (the sustained notes inside the texture; the long ones keep the long-note shaping, src/longnote.h)
    const double lenW = 1 - smooth(len, kLong0, kLong1);
    if (lenW <= 0) continue;
    // (the busy line over the note's body: its middle)
    const double busy = lineAt(n.on + 0.5 * std::min(len, 2.0));
    if (busy <= 0.02) continue;
    // (its crowd: the other parts' notes sounding with it, by their share of its time and their nearness in pitch)
    double crowd = 0;
    bool doublesMelody = false;
    for (size_t j = size_t(std::lower_bound(ons.begin(), ons.end(), n.on - longest) - ons.begin()); j < by.size() && ons[j] < n.off; ++j) {
      const LightNote& m = notes[by[j]];
      if (m.ch == n.ch || m.drum) continue;
      const double ov = std::min(n.off, m.off) - std::max(n.on, m.on);
      if (ov <= 0) continue;
      if (kUnison && m.melody && (m.key % 12) == (n.key % 12) && ov >= 0.5 * len) doublesMelody = true;
      const double near = 1 - std::min(1.0, std::abs(m.key - n.key) / 12.0);
      crowd += near * ov / len;
    }
    const double crowdW = 0.4 + 0.6 * ramp(crowd, 0.5, 2.5);
    const double role = n.climax ? 0.3 : (n.melody || doublesMelody) ? 0.5 : 1.0;
    const double d = -kOn * kDb * busy * crowdW * lenW * role;
    if (d > -0.05) continue;
    db[i] = d;
    ++s.lightened;
    s.sumDb += d;
    s.most = std::min(s.most, d);
  }
  return db;
}

}  // namespace pajupilli
