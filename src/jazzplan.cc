#include "director.h"
#include "jazzplan.h"
#include "gtrtune.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>

#include "knob.h"
#include "rng.h"

namespace pajupilli {

namespace {
constexpr OpenStrings kOpen{};  // (the part's tuning and capo, src/gtrtune.h planTuning(); standard unless one is in force)

struct Group { std::vector<size_t> n; double t, beat, off, offBeat; };
struct Phrase {
  size_t a, b;       // (groups a .. b - 1, all single notes)
  int told = 0;      // how many phrases before it said the same
  size_t like = 0;   // (the first of them)
};

// The beat's place: 0 on it, 1 off it (the swung or straight eighth), 2 elsewhere.
int placeOf(double beat) {
  const double f = beat - std::floor(beat + 0.14);
  return f < 0.14 ? 0 : f > 0.4 && f < 0.78 ? 1 : 2;
}

// Alike: the same rhythm and intervals, nearly (a transposition counts).
bool alike(const std::vector<Group>& g, const std::vector<JazzNote>& n, const Phrase& x, const Phrase& y) {
  const size_t len = x.b - x.a;
  if (len < 4 || y.b - y.a != len) return false;
  size_t miss = 0;
  for (size_t i = 1; i < len; ++i) {
    const double rx = g[x.a + i].beat - g[x.a].beat, ry = g[y.a + i].beat - g[y.a].beat;
    const int ix = n[g[x.a + i].n[0]].key - n[g[x.a].n[0]].key, iy = n[g[y.a + i].n[0]].key - n[g[y.a].n[0]].key;
    miss += std::fabs(rx - ry) > 0.2 || std::abs(ix - iy) > 1;
  }
  return miss * 6 <= len;
}

// What the band sounds over [t, t + d]: its pitch classes' weights, and its bass.
void harmony(const std::vector<RiffBand>& band, double t, double d, double (&w)[12], int& bass) {
  std::fill(w, w + 12, 0.0);
  bass = -1;
  auto it = std::lower_bound(band.begin(), band.end(), t - 12, [](const RiffBand& a, double v) { return a.t < v; });
  for (; it != band.end() && it->t < t + d; ++it) {
    const double over = std::min(it->off, t + d) - std::max(it->t, t);
    if (over <= 0.02) continue;
    w[it->key % 12] += over / d;
    if (it->key < 52 && (bass < 0 || it->key < bass)) bass = it->key;
  }
}

// The phrase's strings (a shortest path over string and note): the hand's motion, the far frets, the
// open strings, and a string kept where a slur or a slide would like it.
std::vector<int> fingering(const std::vector<int>& key, const std::vector<double>& ioi, const std::vector<char>& wants, int frets, double hand) {
  const size_t n = key.size();
  std::vector<std::array<double, 6>> cost(n);
  std::vector<std::array<int, 6>> back(n);
  for (size_t i = 0; i < n; ++i)
    for (int s = 0; s < 6; ++s) {
      cost[i][s] = 1e9;
      back[i][s] = -1;
      const int f = key[i] - kOpen[s];
      if (f < 0 || f > frets) continue;
      double c = f == 0 ? 1.6 : 0.0;
      c += 0.25 * std::max(0, 3 - f) * (f > 0) + 0.15 * std::max(0, f - 12);
      if (i == 0) { cost[i][s] = c + (f ? 0.25 * std::fabs(f - 1 - hand) : 0); continue; }
      for (int p = 0; p < 6; ++p) {
        if (cost[i - 1][p] > 1e8) continue;
        const int fp = key[i - 1] - kOpen[p], df = (f && fp) ? std::abs(f - fp) : 0;
        // (Four frets lie under the hand; beyond them it moves, dearer the less time there is.)
        double m = df <= 3 ? 0.08 * df : 0.25 + (df - 3) * 0.5 * std::clamp(0.25 / std::max(0.05, ioi[i]), 0.5, 2.5);
        m += 0.12 * std::max(0, std::abs(s - p) - 1) + (s != p ? 0.05 : 0.0);
        if (wants[i] && s == p && f > 0) m -= 1.0;
        if (key[i] == key[i - 1] && s != p) m += 1.5;
        const double all = cost[i - 1][p] + c + m;
        if (all < cost[i][s]) { cost[i][s] = all; back[i][s] = p; }
      }
    }
  std::vector<int> out(n, -1);
  int s = int(std::min_element(cost[n - 1].begin(), cost[n - 1].end()) - cost[n - 1].begin());
  if (cost[n - 1][s] > 1e8) return out;
  for (size_t i = n; i-- > 0;) {
    out[i] = s;
    s = back[i][s];
  }
  return out;
}
}  // namespace

JazzManner lineManner(const char* instrument) {
  const std::string in = instrument;
  JazzManner m;
  m.ghost = m.dyn = m.breath = m.vib = m.curl = m.chord = m.fall = m.lay = m.time = m.orn = m.root = m.flesh = m.light = 0;
  m.lines = true;
  // (How much by the player: a rock lead's left hand joins as much as a jazz player's or more; a folk or a clean picker less; a
  // classical hand's ligados seldom, its slides rarer; the muted guitar's palm takes a note that is not picked.)
  struct { const char* name; double slur, slide, scoop, half, gliss; int lowest; } const k[] = {
      {"nylon-guitar", 0.45, 0, 0.15, 0, 0, 0}, {"steel-guitar", 0.7, 0.5, 0.4, 0.6, 0.8, 0},       {"clean-guitar", 0.7, 0.6, 0.5, 0.8, 1, 0},
      {"muted-guitar", 0, 0, 0, 0, 0, 0},             {"overdriven-guitar", 1, 0.8, 0.7, 0.8, 1, 52},     {"distortion-guitar", 1, 0.8, 0.7, 0.8, 1, 52}};
  m.heldPicked = in == "steel-guitar";
  const double all = knob("PJ_GUITAR_JOINS", 1);
  m.slur = m.slide = m.scoop = m.half = m.gliss = 0;
  for (const auto& x : k)
    if (in == x.name) {
      m.slur = all * x.slur; m.slide = all * x.slide; m.scoop = x.scoop; m.half = all * x.half; m.gliss = all * x.gliss; m.lowest = x.lowest;
    }
  // Flamenco's picado (OrchestraReview, guitars 7): the runs every note struck, i-m rest strokes, "the opposite of slurring";
  // the ligados left to the falsetas' turns (a third of the classical hand's), no scoops. PJ_FLAMENCO_SLUR (x).
  if (in == "nylon-guitar" && flamencoPiece()) { m.slur *= knob("PJ_FLAMENCO_SLUR", 0.33); m.scoop = 0; }
  return m;
}

JazzPlan planJazzGuitar(const std::vector<JazzNote>& notes, const std::vector<RiffBand>& band, double quarter, double barBeats,
                        int tonic, bool jazz, int frets, const JazzTime& clock, const JazzManner& manner) {
  JazzPlan plan;
  static const int kMode = int(knob("PJ_JAZZ_PLAN", 1));
  const double kSlur = knob("PJ_JAZZ_SLUR", 1) * manner.slur, kSlide = knob("PJ_JAZZ_SLIDE", 1) * manner.slide, kGhost = knob("PJ_JAZZ_GHOST", 1) * manner.ghost, kDyn = knob("PJ_JAZZ_DYN", 1) * manner.dyn,
               kBreath = knob("PJ_JAZZ_BREATH", 1) * manner.breath, kVib = knob("PJ_JAZZ_VIB", 1) * manner.vib, kCurl = knob("PJ_JAZZ_CURL", 1) * manner.curl, kChord = knob("PJ_JAZZ_CHORDSLIDE", 1) * manner.chord,
               kLay = knob("PJ_JAZZ_LAY", 1) * manner.lay, kTime = knob("PJ_JAZZ_TIME", 1) * manner.time, kOrn = knob("PJ_JAZZ_ORN", 1) * manner.orn, kRoot = knob("PJ_JAZZ_ROOTLESS", 1) * manner.root,
               kFlesh = knob("PJ_JAZZ_FLESH", 1) * manner.flesh, kLight = knob("PJ_JAZZ_LIGHT", 1) * manner.light;
  static const bool kDebug = knob("PJ_JAZZ_PLANDEBUG", 0) > 0;
  if (notes.empty() || kMode <= 0 || (kMode < 2 && !jazz)) return plan;
  plan.on = true;
  const double q = std::max(0.1, quarter);
  // What the part is: on the grid or played; all of one velocity or not.
  double v1 = 0, v2 = 0;
  size_t onGrid = 0;
  std::vector<int> vels;
  for (const JazzNote& n : notes) {
    v1 += n.vel;
    v2 += double(n.vel) * n.vel;
    vels.push_back(n.vel);
    const double x = n.beat * 12;
    onGrid += std::fabs(x - std::round(x)) < 0.06;
  }
  v1 /= double(notes.size());
  const double spread = std::sqrt(std::max(0.0, v2 / double(notes.size()) - v1 * v1));
  const bool flat = spread < 6;
  // (How much of the dynamics is left for the plan to say: what the velocities say is not said again.)
  static const double kDouble = knob("PJ_JAZZ_DOUBLE", 0);
  const double unsaid = flat ? 1.0 : std::max(kDouble, std::clamp(1 - (spread - 6) / 4, 0.0, 1.0));
  plan.grid = double(onGrid) >= 0.9 * double(notes.size());
  std::nth_element(vels.begin(), vels.begin() + vels.size() / 2, vels.end());
  // (Picked towards p: the median stroke at 70, the rest of the hand's range kept for the accents.)
  const double med = std::max(1, vels[vels.size() / 2]);
  plan.light = std::clamp(1 - kLight * (1 - 70.0 / med), 0.5, 1.0);
  plan.lightBy = med * (1 - plan.light);
  std::vector<Group> g;
  for (size_t i = 0; i < notes.size(); ++i) {
    if (g.empty() || notes[i].t - g.back().t > 0.03) g.push_back({{}, notes[i].t, notes[i].beat, notes[i].off, notes[i].offBeat});
    g.back().n.push_back(i);
    g.back().off = std::max(g.back().off, notes[i].off);
    g.back().offBeat = std::max(g.back().offBeat, notes[i].offBeat);
  }
  // The phrases: single notes, cut at a rest, at a chord, after a long note.
  std::vector<Phrase> ph;
  // (Not a line: a note sounding on over the next one's middle, or that an earlier one sounds over.)
  std::vector<char> over(g.size(), 0);
  if (manner.lines)
    for (size_t i = 0; i < g.size(); ++i)
      for (size_t j = i + 1; j < g.size() && g[j].t < g[i].off; ++j) {
        const double next = j + 1 < g.size() ? g[j + 1].t : g[j].off;
        if (g[i].off > g[j].t + std::max(0.03, 0.4 * (std::min(next, g[j].off) - g[j].t))) over[i] = over[j] = 1;
      }
  for (size_t i = 0; i < g.size();) {
    if (g[i].n.size() != 1 || over[i]) { ++i; continue; }
    size_t e = i + 1;
    while (e < g.size() && g[e].n.size() == 1 && !over[e]) {
      const double rest = g[e].t - g[e - 1].off, ioi = g[e].beat - g[e - 1].beat;
      if ((rest > std::max(0.2, 0.45 * q)) || ioi >= 2.0) break;
      ++e;
    }
    ph.push_back({i, e, 0, 0});
    i = e;
  }
  for (size_t k = 0; k < ph.size(); ++k) {
    ph[k].like = k;
    for (size_t j = k; j-- > 0 && g[ph[k].a].beat - g[ph[j].a].beat < 8 * barBeats;)
      if (alike(g, notes, ph[j], ph[k])) { ph[k].told = ph[j].told + 1; ph[k].like = ph[j].like; break; }
  }
  std::vector<JazzStroke> st(notes.size());
  // The pick's way in a quick run: where every other note is the louder, the louder are the down strokes; else the beat is
  // down, and the notes after it up and down in turn. (The hand swings on through a slurred note.) By eight notes: a run
  // may turn over.
  static const double kWay = knob("PJ_JAZZ_WAY", 1), kWayVel = knob("PJ_JAZZ_WAYVEL", 4);
  int runs = 0, byVel = 0, turned = 0, glissandi = 0, halves = 0;
  if (kWay > 0)
    for (const Phrase& p : ph) {
      auto X = [&](size_t k) -> const JazzNote& { return notes[g[k].n[0]]; };
      for (size_t a = p.a; a < p.b;) {
        size_t z = a + 1;
        while (z < p.b && X(z).t - X(z - 1).t < 0.3) ++z;
        for (size_t b0 = a; z - a >= 4 && b0 < z;) {
          const size_t e = z - b0 < 14 ? z : b0 + 8;
          double m = 0, mm = 0;
          int cnt = 0;
          for (size_t k = std::max(b0, a + 1); k < e && k + 1 < z; ++k) {
            const double s = ((k - b0) % 2 ? -1 : 1) * (X(k).vel - 0.5 * (X(k - 1).vel + X(k + 1).vel));
            m += s; mm += s * s; ++cnt;
          }
          m /= std::max(cnt, 1);
          const double se = cnt > 1 ? std::sqrt(std::max(0.0, mm / cnt - m * m) / (cnt - 1)) : 1e9;
          const bool vel = cnt >= 4 && std::fabs(m) >= kWayVel && std::fabs(m) > 2 * se;
          std::vector<double> gaps;
          for (size_t k = b0 + 1; k < e; ++k) gaps.push_back(X(k).beat - X(k - 1).beat);
          if (gaps.empty()) gaps.push_back(0.5);
          std::nth_element(gaps.begin(), gaps.begin() + gaps.size() / 2, gaps.end());
          const bool sixteenths = gaps[gaps.size() / 2] < 0.29;
          int way = b0 > a ? st[g[b0 - 1].n[0]].way : 0;
          int agree = 0;
          for (size_t k = b0; k < e; ++k) {
            const double f = X(k).beat - std::floor(X(k).beat + 0.14);
            const int beatWay = placeOf(X(k).beat) == 0 ? 1 : way ? -way : sixteenths && std::lround(f * 4) % 2 == 0 ? 1 : -1;
            way = vel ? (((k - b0) % 2 ? -1 : 1) * m > 0 ? 1 : -1) : beatWay;
            if (placeOf(X(k).beat) == 0) agree += way;
            st[g[k].n[0]].way = way;
          }
          ++runs;
          byVel += vel;
          turned += vel && agree < 0;
          b0 = e;
        }
        a = z;
      }
    }
  std::vector<double> dt(notes.size(), 0.0), len(notes.size(), 0.0);
  for (size_t i = 0; i < notes.size(); ++i) { st[i].t = notes[i].t; st[i].key = notes[i].key; }
  int slurs = 0, slides = 0, scoops = 0, ghosts = 0, falls = 0, breaths = 0, vibs = 0, curls = 0, chordSlides = 0, trills = 0, octaves = 0, encl = 0, antic = 0, restated = 0, lineNotes = 0;
  // The time.
  const bool drums = clock.drums.size() >= 32, basses = clock.basses.size() >= 16;
  auto course = [&](const std::vector<double>& v, double b, double none) {
    if (v.size() < 2) return none;
    const double x = std::clamp(b, 0.0, double(v.size() - 1));
    const size_t k = std::min(v.size() - 2, size_t(x));
    return v[k] + (x - k) * (v[k + 1] - v[k]);
  };
  auto refAt = [&](double b) { return drums ? course(clock.ride, b, 0) : course(clock.bass, b, 0); };
  auto near = [&](const std::vector<JazzTime::Hit>& v, double a, double z, auto&& is) {  // (the last of a .. z that is so)
    const JazzTime::Hit* h = nullptr;
    for (auto it = std::lower_bound(v.begin(), v.end(), a, [](const JazzTime::Hit& x, double t) { return x.t < t; }); it != v.end() && it->t <= z; ++it)
      if (is(*it)) h = &*it;
    return h;
  };
  auto bassAround = [&](double beat) {  // (the bass's onsets a bar, over the two bars round it)
    int c = 0;
    for (const JazzTime::Hit& h : clock.basses) c += h.beat > beat - barBeats && h.beat <= beat + barBeats;
    return c / 2.0;
  };
  Rng trng(streamSeed(Stream::kJazzLine));
  double lineLo = 1, lineHi = -1, compLo = 1, compHi = -1;
  int pushed = 0, locked = 0, fours = 0, comped = 0, yielded = 0, answered = 0, clipped = 0, scratches = 0, rootless = 0, fleshed = 0;
  auto lineTime = [&](const Phrase& p, size_t top) {
    const size_t n = p.b - p.a;
    auto N = [&](size_t j) -> const JazzNote& { return notes[g[p.a + j].n[0]]; };
    // The quick runs: six notes or more, each under 0.18 s after the last.
    std::vector<char> run(n, 0);
    for (size_t a = 0; a < n;) {
      size_t z = a;
      while (z + 1 < n && N(z + 1).t - N(z).t < 0.18) ++z;
      if (z - a >= 5) for (size_t j = a; j <= z; ++j) run[j] = 1;
      a = z + 1;
    }
    double o = 0, was = 0;
    bool any = false;
    for (size_t j = 0; j < n; ++j) {
      const JazzNote& x = N(j);
      const double u = course(clock.drive, x.beat, 0), fr = course(clock.free, x.beat, 1) * clock.scale * kTime;
      const double to = n > 1 && top > 0 ? std::clamp(double(j) / double(top), 0.0, 1.0) : 0.5;
      double want = kLay * std::min(0.035, 0.075 * q) * std::clamp(0.65 - 0.35 * u, 0.15, 1.0) * (1 - to * to) * (n >= 3 ? 1.0 : 0.5);
      if (run[j]) {  // (behind where it begins when calm, ahead as it goes on when the band drives)
        const double pos = n > 1 ? double(j) / double(n - 1) : 0.5;
        want = (1 - pos) * 0.5 * want - std::min(0.015, 0.06 * q) * std::clamp(0.35 + 0.65 * u, 0.0, 1.0) * std::min(1.0, 2 * pos);
      }
      if (j == 0) o = want;
      else o += (want - o) * (1 - std::exp(-std::max(0.0, x.beat - N(j - 1).beat) / 0.75));
      const int a = placeOf(x.beat);
      // (Off the beat with the drummer's skip, or a hair after it: the pick coming up.)
      double v = o <= 0 ? o + (a == 1 ? 0.0015 : 0.0) : a == 0 ? o : a == 1 ? std::min(o, std::max(0.0, x.lag) + 0.002) : 0.5 * o;
      v += 0.003 * trng.sym();
      double all = fr * (refAt(x.beat) + v);
      if (basses && x.key < 60 && a == 0) all = std::max(all, fr * (course(clock.bass, x.beat, 0) + 0.005));  // (apart from the bass it is near)
      if (j && any) {  // (never bunched or torn)
        const double gap = x.t - N(j - 1).t;
        all = std::clamp(all, was - 0.25 * gap, was + 0.35 * gap);
      }
      was = all;
      any = true;
      dt[g[p.a + j].n[0]] += all;
      lineLo = std::min(lineLo, all);
      lineHi = std::max(lineHi, all);
      pushed += run[j] && v < -0.003;
    }
  };
  auto compTime = [&] {
    auto comp = [&](const Group& x) { return x.n.size() >= 3 || (x.n.size() == 2 && std::abs(notes[x.n[0]].key - notes[x.n[1]].key) != 12); };
    // Four to the bar, by the bar.
    std::vector<int> on, offs;
    for (const Group& x : g) {
      if (!comp(x)) continue;
      const size_t bar = size_t(std::max(0.0, (x.beat + 0.1) / barBeats));
      if (on.size() <= bar) { on.resize(bar + 1, 0); offs.resize(bar + 1, 0); }
      ++(placeOf(x.beat) == 0 ? on : offs)[bar];
    }
    auto four = [&](double beat) {
      const size_t b = size_t(std::max(0.0, (beat + 0.1) / barBeats));
      auto keeps = [&](size_t k) { return k < on.size() && on[k] >= 0.85 * barBeats && offs[k] <= 0.1 * on[k]; };
      return keeps(b) && (keeps(b + 1) || (b > 0 && keeps(b - 1)));
    };
    std::vector<int> sv;
    for (const JazzTime::Hit& h : clock.drums)
      if (h.key >= 37 && h.key <= 40) sv.push_back(h.vel);
    std::sort(sv.begin(), sv.end());
    const int snare = sv.empty() ? 127 : sv[sv.size() / 2];
    // The fingers or the pick, by four bars: the mean touch against the piece's, the drive, the tempo.
    std::vector<double> sv4, sn4;
    double all4 = 0, n4 = 0;
    for (const Group& x : g) {
      if (!comp(x)) continue;
      const size_t k = size_t(std::max(0.0, (x.beat + 0.1) / (4 * barBeats)));
      if (sv4.size() <= k) { sv4.resize(k + 1, 0); sn4.resize(k + 1, 0); }
      for (size_t j : x.n) { sv4[k] += notes[j].vel; ++sn4[k]; all4 += notes[j].vel; ++n4; }
    }
    auto flesh = [&](const Group& x) {
      const size_t k = size_t(std::max(0.0, (x.beat + 0.1) / (4 * barBeats)));
      if (kFlesh <= 0 || k >= sn4.size() || sn4[k] == 0) return false;
      const double m = sv4[k] / sn4[k], u = course(clock.drive, 4 * barBeats * (k + 0.5), 0);
      return (72 - m) / 20 + 0.5 * (all4 / n4 - m) / 12 - u + (0.46 - q > 0 ? -2.0 * (0.46 - q) / 0.1 : 0.0) > 0.5 / kFlesh;
    };
    double G = 0, last = -1;
    for (const Group& x : g) {
      if (x.n.size() < 2) continue;
      const double u = course(clock.drive, x.beat, 0), fr = course(clock.free, x.beat, 1) * clock.scale * kTime;
      double lo = 127, hi = 0, vel = 1;
      for (size_t j : x.n) { lo = std::min(lo, double(notes[j].key)); hi = std::max(hi, double(notes[j].key)); }
      const bool four4 = comp(x) && four(x.beat);
      const double T = four4 ? std::clamp(-0.004 - 0.005 * u, -0.010, 0.0)
                             : kLay * std::min(0.07 * q, std::clamp(0.017 - 0.008 * u, 0.010, 0.025)) * (comp(x) ? 1.0 : 0.7);
      // (The hands' lag: two bars' worth for a change of manner, at once at the start.)
      G = last < 0 ? T : T + (G - T) * std::exp(-std::max(0.0, x.beat - last) / (four4 ? 0.5 : 4));
      last = x.beat;
      const int a = placeOf(x.beat), in = int(std::floor(std::fmod(x.beat + 0.1, barBeats)));
      const bool back = a == 0 && barBeats == 4 && (in == 1 || in == 3), front = a == 0 && barBeats == 4 && (in == 0 || in == 2);
      const double feel = basses ? bassAround(x.beat) : 0;
      const bool two = feel > 0.5 && feel <= 2.6 && barBeats == 4, low = basses && lo < 50 && hi <= 64;
      double v = G;
      if (!four4 && a == 1) v += 0.004 + std::max(0.0, x.n.empty() ? 0.0 : notes[x.n[0]].lag);
      if (!four4 && two && back) v += 0.005;
      if (!drums && basses && front) v *= 0.3;
      if (low && v > 0) v *= 0.35;
      v = std::clamp(v, -0.010, 0.025 + (a == 1 ? std::max(0.0, notes[x.n[0]].lag) : 0.0));
      double all = fr * (refAt(x.beat) + v + 0.0025 * trng.sym());
      if (basses) all = std::max(all, fr * (course(clock.bass, x.beat, 0) - 0.007));
      const bool crash = near(clock.drums, x.t - 0.03, x.t + 0.03, [](const JazzTime::Hit& h) { return h.key == 49 || h.key == 57; });
      const JazzTime::Hit* foot = near(clock.drums, x.t - 0.04, x.t + 0.04, [](const JazzTime::Hit& h) { return h.key == 44; });
      if (crash) all = 0;  // (with the band's hit)
      else if (back && foot && (four4 || (!two && x.off - x.t < 0.4 * q))) { all = fr * std::max(foot->t + 0.002 - x.t, refAt(x.beat) - 0.010); ++locked; }
      if (!four4 && comp(x) && !crash) {
        auto hard = [&](const JazzTime::Hit& h) { return h.key >= 37 && h.key <= 40 && h.vel >= snare + 18; };
        if (a == 1 && near(clock.drums, x.t - 0.04, x.t + 0.04, hard)) { all += fr * 0.006; vel = 0.92; ++yielded; }
        else if (near(clock.drums, x.t - 1.6 * q, x.t - 0.3 * q, hard)) { vel = 1.06; ++answered; }
      }
      ++(four4 ? fours : comped);
      if (comp(x) && x.n.size() >= 3 && !four4 && flesh(x)) {
        for (size_t j : x.n) st[j].flesh = true;
        ++fleshed;
      }
      if (kRoot > 0 && basses && x.n.size() >= 4) {
        size_t low1 = x.n[0];
        for (size_t j : x.n)
          if (notes[j].key < notes[low1].key) low1 = j;
        const JazzTime::Hit* now = near(clock.basses, x.t - 1.1 * q, x.t + 0.05, [](const JazzTime::Hit&) { return true; });
        const JazzTime::Hit* one = near(clock.basses, x.t - 4 * q, x.t + 0.05, [&](const JazzTime::Hit& h) { return std::fmod(h.beat + 0.1, barBeats) < 0.25; });
        auto same = [&](const JazzTime::Hit* h) { return h && h->key < notes[low1].key + 1 && (notes[low1].key - h->key) % 12 == 0; };
        if (notes[low1].key < 50 && (same(now) || same(one))) { plan.drops.push_back({notes[low1].t, notes[low1].key}); ++rootless; }
      }
      compLo = std::min(compLo, all);
      compHi = std::max(compHi, all);
      const bool clip = low && !four4 && comp(x) && x.off - x.t > 0.3 * q && x.off - x.t < 1.3 * q;
      clipped += clip;
      for (size_t j : x.n) {
        dt[j] += all;
        st[j].vel = std::clamp(st[j].vel * vel, 0.7, 1.25);
        if (clip) len[j] = 0.65 * (x.off - x.t);
      }
    }
    // A duo: the bass and no drums: dead strokes where the hi-hat would be, in a comping part's gaps.
    if (!drums && basses && kOrn > 0 && barBeats == 4) {
      for (size_t i = 0; i + 1 < g.size(); ++i) {
        if (!comp(g[i]) || !comp(g[i + 1]) || g[i].n.size() < 3 || g[i + 1].beat - g[i].beat > 6 || four(g[i].beat)) continue;
        for (double b = std::ceil(g[i].offBeat + 0.2); b < g[i + 1].beat - 0.4; b += 1) {
          if (std::fmod(b, 2.0) != 1 || trng.unit() > 0.5 * kOrn) continue;
          const double t = g[i].t + (b - g[i].beat) * q + refAt(b);
          if (t > g[i + 1].t - 0.3 * q) continue;
          for (size_t j : g[i].n) plan.adds.push_back({t, t + 0.06, notes[j].key, 18});
          ++scratches;
        }
      }
    }
  };
  double hand = 5;
  for (size_t k = 0; k < ph.size(); ++k) {
    const Phrase& p = ph[k];
    const size_t n = p.b - p.a;
    lineNotes += int(n);
    auto id = [&](size_t j) { return g[p.a + j].n[0]; };
    auto N = [&](size_t j) -> const JazzNote& { return notes[id(j)]; };
    const double before = p.a ? N(0).t - g[p.a - 1].off : 10.0, after = p.b < g.size() ? g[p.b].t - N(n - 1).off : 10.0;
    const int told = p.told;
    restated += told > 0;
    // (The choices of a phrase drawn by its first telling, so the second is articulated alike; from the
    // third on it is told anew.)
    Rng rng(streamSeed(Stream::kJazzPhrase, uint32_t(int(p.like)), uint32_t(std::max(0, told - 1))));
    std::vector<int> key(n);
    std::vector<double> ioi(n, 1.0);
    for (size_t j = 0; j < n; ++j) {
      key[j] = std::clamp(N(j).key, 0, 127);
      while (key[j] > kOpen[5] + frets) key[j] -= 12;
      while (key[j] < kOpen[0]) key[j] += 12;
      if (j) ioi[j] = N(j).t - N(j - 1).t;
    }
    size_t top = 0;
    double vm = 0;
    for (size_t j = 0; j < n; ++j) {
      if (key[j] > key[top]) top = j;
      vm += N(j).vel / double(n);
    }
    // Wishes: where the line would be joined.
    std::vector<char> wants(n, 0);
    std::vector<double> u(n), u2(n);
    for (size_t j = 0; j < n; ++j) { u[j] = rng.unit(); u2[j] = rng.unit(); }
    for (size_t j = 1; j < n; ++j) {
      const int iv = key[j] - key[j - 1];
      const double gap = N(j).t - N(j - 1).off;
      if (iv == 0 || std::abs(iv) > 4 || gap > 0.5 * ioi[j] + 0.02) continue;
      const bool accent = N(j).vel > vm + 14;
      if (ioi[j] < 0.45) {
        const int a = placeOf(N(j).beat);
        double pr = a == 0 ? 0.7 : a == 1 ? 0.12 : 0.45;       // off the beat into it; within quick notes every other
        if (ioi[j] < 0.12) pr += 0.15;
        if (iv < 0) pr += 0.08;
        if (std::abs(iv) >= 3) pr *= 0.45;
        if (accent) pr *= 0.2;
        if (u[j] < kSlur * pr) wants[j] = 1;
      }
      // A slide: a step (a hand's move) into a note that stays.
      const double len = std::max(N(j).off - N(j).t, j + 1 < n ? ioi[j + 1] : 0.0);
      if (ioi[j] > 0.14 && len > 1.6 * std::min(ioi[j], 0.4) && u2[j] < kSlide * (std::abs(iv) <= 2 ? 0.3 : 0.2)) wants[j] = 2;
    }
    // Half steps and whole steps: with time for it (not a quick run), a joined half step is the same finger slid a fret, a joined
    // whole step another finger (hammered, pulled), the hand staying where it is; now and then a half step that would have
    // been picked is slid too. Quick: the fingers switch.
    const double kHalf = knob("PJ_JAZZ_HALFSTEP", 1) * manner.half;
    // A half step and a whole step one way (1-1-3 up, 3-3-1 down): picked once, slid, then the other finger, hammered or pulled
    // (an accent: picked): the hand moved a fret without a stretch. Slid down to eighths at 250 (0.12 s); past that only into the
    // phrase's last note.
    if (kHalf > 0)
      for (size_t j = 1; j + 1 < n; ++j) {
        const int a = key[j] - key[j - 1], b = key[j + 1] - key[j];
        if (std::abs(a) != 1 || b != 2 * a || ioi[j] < 0.12 || ioi[j] > 0.8 || ioi[j + 1] < 0.12) continue;
        if (N(j).t - N(j - 1).off > 0.5 * ioi[j] + 0.02 || N(j).vel > vm + 14) continue;
        Rng r(streamSeed(Stream::kJazzHalfStep, uint32_t(p.a + j)));  // (one draw a note of the part: its index, the purpose's tag)
        if (r.unit() > 0.7 * kHalf) continue;
        wants[j] = 3;
        wants[j + 1] = N(j + 1).vel <= vm + 14 && N(j + 1).t - N(j).off < 0.5 * ioi[j + 1] + 0.02 && r.unit() < 0.6 ? 1 : 0;
        ++j;
      }
    if (kHalf > 0 && n >= 3 && std::abs(key[n - 1] - key[n - 2]) == 1 && ioi[n - 1] >= 0.07 && ioi[n - 1] < 0.15 && !wants[n - 1] && N(n - 1).t - N(n - 2).off < 0.03 &&
        Rng(streamSeed(Stream::kJazzWholeStep, uint32_t(p.a + n - 1))).unit() < 0.5 * kHalf)
      wants[n - 1] = 3;
    if (kHalf > 0)
      for (size_t j = 1; j < n; ++j) {
        if (wants[j] == 3) continue;
        const int iv = std::abs(key[j] - key[j - 1]);
        if (iv < 1 || iv > 2 || ioi[j] < 0.15 || ioi[j] > 0.8 || N(j).t - N(j - 1).off > 0.5 * ioi[j] + 0.02) continue;
        Rng r(streamSeed(Stream::kJazzSlide, uint32_t(p.a + j)));
        const bool accent = N(j).vel > vm + 14;
        if (iv == 1) {
          if (wants[j] == 1 && !accent && r.unit() < 0.85 * kHalf) wants[j] = 3;
          else if (wants[j] == 2) wants[j] = 3;
          else if (!wants[j] && !accent && r.unit() < 0.22 * kHalf * (placeOf(N(j).beat) == 0 ? 1.0 : 0.5)) wants[j] = 3;
        } else if (wants[j] == 2 && r.unit() < 0.7 * kHalf) wants[j] = 1;
      }
    for (size_t j = 3; j < n; ++j)
      if (wants[j] && wants[j - 1] && wants[j - 2]) wants[j] = 0;
    for (size_t j = 1; j < n; ++j)
      if (std::min(key[j], key[j - 1]) < manner.lowest || !manner.free.at(N(j).beat)) wants[j] = 0;
    // (An acoustic string hardly carries a join: a held note the part leans on is picked.)
    if (manner.heldPicked)
      for (size_t j = 1; j < n; ++j)
        if (N(j).off - N(j).t > std::max(0.45, 1.6 * ioi[j]) && N(j).vel > vm + 3) wants[j] = 0;
    std::vector<int> str = fingering(key, ioi, wants, frets, hand);
    if (str.empty() || str[0] < 0) continue;
    // A chromatic run, quick and one way: one finger pressed firmly, gliding over the frets of one string (picked once; a long
    // one again on a beat).
    const double kGliss = knob("PJ_JAZZ_GLISS", 1) * manner.gliss;
    std::vector<char> gliss(n, 0);  // (1 glided into, 2 in it but picked)
    for (size_t j = 0; kGliss > 0 && j + 3 < n;) {
      size_t e = j;
      const int way = key[j + 1] - key[j];
      while (std::abs(way) == 1 && key[j] >= manner.lowest && e + 1 < n && key[e + 1] - key[e] == way && ioi[e + 1] <= 0.13 && N(e + 1).t - N(e).off < 0.06) ++e;
      if (e - j < 3) { ++j; continue; }
      if (!manner.free.at(N(j).beat) || !manner.free.at(N(e).beat)) { j = e; continue; }
      const int lo = std::min(key[j], key[e]), hi = std::max(key[j], key[e]);
      int best = -1;
      double bc = 1e9;
      for (int s = 0; s < 6; ++s) {
        if (lo - kOpen[s] < 1 || hi - kOpen[s] > frets) continue;
        const double c = std::fabs(key[j] - kOpen[s] - 1 - hand) + (s == str[j] ? -1.5 : 0.0);
        if (c < bc) { bc = c; best = s; }
      }
      if (best < 0) { j = e; continue; }
      size_t from = j;
      for (size_t k = j; k <= e; ++k) {
        str[k] = best;
        wants[k] = 0;
        gliss[k] = k == j || (k - from >= 6 && placeOf(N(k).beat) == 0) ? 2 : 1;
        if (gliss[k] == 2) from = k;
      }
      ++glissandi;
      j = e;
    }
    // The statement's way: said, said again inwardly, then firmer and otherwise.
    const double tell = told == 0 ? 0 : told == 1 ? -1 : told % 2 == 0 ? 0.9 : -0.6;
    for (size_t j = 0; j < n; ++j) {
      JazzStroke& s = st[id(j)];
      const JazzNote& x = N(j);
      s.string = manner.lines && n < 2 ? -1 : str[j];
      s.fret = key[j] - kOpen[str[j]];
      if (s.fret > 0) hand += 0.3 * (s.fret - 1 - hand);
      const double pos = n > 1 ? double(j) / double(n - 1) : 0.5, sound = x.off - x.t;
      const int a = placeOf(x.beat);
      const bool last = j + 1 == n;
      const double next = last ? after + sound : ioi[j + 1];
      // Dynamics (dB, then to velocity): the arc over the phrase, its top, where it turns, the off-beats, the telling.
      const bool peak = j > 0 && !last && key[j] > key[j - 1] && key[j] >= key[j + 1];
      const bool turn = j > 0 && !last && (key[j] - key[j - 1]) * (key[j + 1] - key[j]) < 0;
      const double full = flat ? 1.0 : 0.3 * unsaid;
      double db = full * (1.6 * std::sin(M_PI * std::clamp(0.15 + 0.8 * pos, 0.0, 1.0)) - 1.0);
      if (n >= 4 && j == top) db += full * 1.5;
      if (peak) db += full * (a == 1 ? 1.8 : 1.0);
      else if (turn) db -= full * 0.6;
      if (a == 1 && next < 0.5) db += full * 0.8;
      if (last && n > 2 && sound < 0.5 * q) db += full * (a == 1 ? 1.2 : 0.0);  // ("doo-DOT")
      db += 0.9 * tell * unsaid + 0.35 * full * rng.sym();
      s.vel = std::clamp(std::exp2(kDyn * db / 9), 0.7, 1.25);  // (9 dB a doubling of velocity)
      s.place = std::clamp(kDyn * (0.35 * tell + (j == top && n >= 4 ? 0.25 : 0.0)), -1.0, 1.0);
      // A swallowed note.
      const double nb = j > 0 && !last ? 0.5 * (N(j - 1).vel + N(j + 1).vel) : vm;
      if (j > 0 && !last && kGhost > 0 && next < 0.35) {
        const bool dips = key[j] < key[j - 1] && key[j] < key[j + 1] && a == 1;
        if (x.vel <= 0.62 * nb || (flat && dips && rng.unit() < 0.35 * kGhost)) { s.how = JazzStroke::kGhost; s.soft = x.vel <= 0.62 * nb && kDouble <= 0; if (flat) s.vel *= 0.6; ++ghosts; }
      }
      if (gliss[j] == 1) {
        s.how = JazzStroke::kSlide;
        s.from = key[j - 1] - key[j];
        s.secs = std::clamp(0.4 * ioi[j], 0.01, 0.035);
        st[id(j - 1)].joins = true;
      } else if (gliss[j] == 2) s.how = JazzStroke::kPick;
      // The joins.
      if (wants[j] && s.how == JazzStroke::kPick && j > 0 && str[j] == str[j - 1] && st[id(j - 1)].how != JazzStroke::kGhost) {
        JazzStroke& b = st[id(j - 1)];
        const int iv = key[j] - key[j - 1];
        if (wants[j] == 1 && s.fret > 0 && b.fret > 0) {
          s.how = JazzStroke::kSlur;
          b.joins = true;
          ++slurs;
        } else if (wants[j] == 3 && s.fret > 0 && b.fret > 0) {
          // (One fret, the finger pressed on: short, its arrival where the note was.)
          s.how = JazzStroke::kSlide;
          s.from = -iv;
          s.secs = std::clamp(0.028 + 0.022 * rng.unit() + 0.04 * std::clamp((ioi[j] - 0.3) / 0.5, 0.0, 1.0), 0.02, 0.25 * ioi[j]);
          s.even = true;
          dt[id(j)] -= 0.55 * s.secs;  // (it leans back by a few ms)
          b.joins = true;
          ++halves;
        } else if (wants[j] == 2 && s.fret > 0 && b.fret > 0) {
          s.how = JazzStroke::kSlide;
          s.from = -iv;
          s.secs = std::clamp(0.035 + 0.014 * std::abs(iv) + 0.015 * rng.unit(), 0.03, 0.4 * ioi[j]);
          dt[id(j)] -= 0.75 * s.secs;  // (it arrives where the note was)
          b.joins = true;
          ++slides;
        }
      }
      if (s.how == JazzStroke::kPick && s.fret >= 3 && kSlide > 0 && !gliss[j]) {
        const bool start = j == 0 && before > 0.25 * q && sound > 0.22;
        const bool longOne = j > 0 && sound > 0.9 * q && sound > 0.4;
        double pr = start ? 0.2 + 0.2 * std::clamp((sound - 0.3) / 0.6, 0.0, 1.0) : longOne ? 0.3 : 0.0;
        if (tell > 0) pr *= 1.4;
        if (rng.unit() < kSlide * manner.scoop * pr && manner.free.at(x.beat)) {
          s.how = JazzStroke::kScoop;
          s.from = rng.unit() < 0.72 ? -1 : -2;
          s.secs = (0.045 + 0.04 * rng.unit()) * (s.from < -1 ? 1.25 : 1.0);
          if (j == 0 || ioi[j] > 2.5 * s.secs) dt[id(j)] -= 0.6 * s.secs;
          ++scoops;
        }
      }
      // A long note: its vibrato by the harmony; a blue note's curl.
      if (sound > 0.45 && s.fret > 0) {
        double w[12];
        int bass;
        harmony(band, x.t, q, w, bass);
        const int root = bass >= 0 ? bass % 12 : tonic, d = root < 0 ? -1 : (x.key - root + 120) % 12;
        const bool settled = d == 0 || d == 7;
        const double size = std::clamp((sound - 0.45) / 0.8, 0.0, 1.0);
        if (!settled || rng.unit() < 0.4) {
          s.vib = kVib * (5 + 9 * size) * (last ? 1.15 : 1.0) * (settled ? 0.6 : 1.0) * (0.85 + 0.3 * rng.unit());
          s.vibIn = std::clamp(0.45 * sound, 0.22, 0.7) * (0.85 + 0.3 * rng.unit());
          vibs += s.vib > 0;
        }
        const int dk = tonic < 0 ? -1 : (x.key - tonic + 120) % 12;
        if ((dk == 3 || dk == 6 || dk == 10) && !settled && s.how != JazzStroke::kScoop && rng.unit() < 0.4 * kCurl) {
          s.curl = 18 + 16 * rng.unit();
          ++curls;
        }
      }
      // The end of a phrase: a fall, or a breath before the next.
      if (last) {
        if (n >= 4 && after > 0.9 * q && sound > 0.12 && sound < 1.2 * q && s.fret >= 6 && s.vib == 0 && rng.unit() < 0.12 * kSlide * manner.fall) { s.fall = 3 + int(2.99 * rng.unit()); ++falls; }
        if (kBreath > 0 && p.b < g.size() && after < 0.1 * q && after > -0.5 * q && sound > 0.5 * q) {
          s.cut = std::max(0.6 * sound, sound - kBreath * std::min(0.2 * q, 0.12));
          ++breaths;
        }
      }
    }
    if (!plan.grid) continue;
    // A part on the grid: its time, and what may be put in.
    const double depth = kLay * std::min(0.022, 0.05 * q);
    if (kTime > 0) lineTime(p, top);
    else for (size_t j = 0; j < n; ++j) {
      const double to = n > 1 && top > 0 ? std::clamp(double(j) / double(top), 0.0, 1.0) : 0.5;
      dt[id(j)] += depth * (1 - to * to) * (n >= 3 ? 1.0 : 0.5);  // (laid back, up to the beat by its top)
    }
    if (told == 1 && before > 0.8 * q && placeOf(N(0).beat) == 0 && kOrn > 0) {
      dt[id(0)] = -q / 3 + (kTime > 0 ? refAt(N(0).beat) : 0.0);  // (the restatement enters on the swung off-beat before)
      ++antic;
    } else if (told == 0 && before > 1.0 * q && placeOf(N(0).beat) == 0 && N(0).off - N(0).t > 0.45 * q && st[id(0)].fret >= 2 && rng.unit() < 0.3 * kOrn) {
      // An enclosure (above, below) or a chromatic pickup into the phrase's first note.
      const double e = std::min(0.16, q / 3), t0 = N(0).t + dt[id(0)];
      const int v = std::clamp(int(0.8 * N(0).vel), 1, 127);
      const bool both = rng.unit() < 0.5;
      double w[12];
      int bass;
      harmony(band, N(0).t, q, w, bass);
      const int above = w[(N(0).key + 1) % 12] > w[(N(0).key + 2) % 12] ? 1 : 2;
      if (both) plan.adds.push_back({t0 - 2 * e, t0 - e - 0.005, N(0).key + above, v});
      plan.adds.push_back({t0 - e, t0 - 0.005, N(0).key - 1, v});
      st[id(0)].how = JazzStroke::kPick;
      ++encl;
    }
    if (told >= 2 && told % 2 == 0 && n <= 24 && kOrn > 0) {
      // Told a third time: in octaves, the thumb's, where the hand reaches.
      bool fits = true;
      for (size_t j = 0; j < n; ++j) fits = fits && key[j] - 12 >= kOpen[0] + 1 && key[j] <= kOpen[5] + 15 && (j == 0 || ioi[j] > 0.12);
      if (fits) {
        for (size_t j = 0; j < n; ++j) {
          plan.adds.push_back({N(j).t + dt[id(j)], N(j).off, N(j).key - 12, N(j).vel});
          const double vel = st[id(j)].vel;
          st[id(j)] = JazzStroke{};
          st[id(j)].t = N(j).t;
          st[id(j)].key = N(j).key;
          st[id(j)].vel = vel;
        }
        ++octaves;
      }
    }
    // A trill on a phrase's last note, short of its end: the upper neighbour of the harmony.
    JazzStroke& end = st[id(n - 1)];
    const double sound = N(n - 1).off - N(n - 1).t;
    if (n >= 4 && end.how == JazzStroke::kPick && end.fret > 1 && sound > 0.9 * q && sound < 3 * q && end.fall == 0 && rng.unit() < 0.1 * kOrn) {
      double w[12];
      int bass;
      harmony(band, N(n - 1).t, q, w, bass);
      end.how = JazzStroke::kTrill;
      end.from = w[(N(n - 1).key + 1) % 12] > w[(N(n - 1).key + 2) % 12] ? 1 : 2;
      end.secs = std::min(0.45 * sound, 0.5);
      end.vib = 0;
      ++trills;
    }
  }
  // Chords: the top voice a little out, a held one now and then slid into from a fret below.
  Rng crng(streamSeed(Stream::kJazzChords));
  for (size_t i = 0; i < g.size(); ++i) {
    if (g[i].n.size() < 3) continue;
    size_t hi = g[i].n[0];
    for (size_t j : g[i].n)
      if (notes[j].key > notes[hi].key) hi = j;
    if (flat) st[hi].vel = std::exp2(kDyn * 1.2 / 9);
    const double before = i ? g[i].t - g[i - 1].off : 10;
    if (g[i].offBeat - g[i].beat >= 1.2 && before > 0.3 * q && crng.unit() < 0.14 * kChord) {
      const double secs = 0.06 + 0.03 * crng.unit();
      for (size_t j : g[i].n) {
        st[j].how = JazzStroke::kScoop;
        st[j].from = -1;
        st[j].secs = secs;
        dt[j] -= 0.6 * secs;
      }
      ++chordSlides;
    }
  }
  if (plan.grid && kTime > 0) compTime();
  for (size_t i = 0; i < notes.size(); ++i) {
    if (dt[i] != 0 || len[i] > 0) plan.moves.push_back({notes[i].t, notes[i].key, dt[i], len[i]});
    st[i].t += dt[i];
  }
  plan.strokes = st;
  std::stable_sort(plan.strokes.begin(), plan.strokes.end(), [](const JazzStroke& a, const JazzStroke& b) { return a.t < b.t; });
  // (counted as they stand in the plan: a phrase told again in octaves, a trill or an enclosure has taken some away)
  if (!manner.lines) {
    slurs = slides = scoops = ghosts = falls = breaths = vibs = curls = 0;
    halves = 0;
    for (const JazzStroke& s : st) {
      slurs += s.how == JazzStroke::kSlur;
      if (s.how == JazzStroke::kSlide) ++(s.even ? halves : slides);
      scoops += s.how == JazzStroke::kScoop;
      ghosts += s.how == JazzStroke::kGhost;
      falls += s.fall > 0;
      breaths += s.cut > 0;
      vibs += s.vib > 0;
      curls += s.curl > 0;
    }
  }
  if (kDebug) {
    for (const auto& a : plan.adds) std::fprintf(stderr, "    added %8.3f .. %8.3f %3d v%d\n", a.t, a.off, a.key, a.vel);
    for (const auto& d : plan.drops) std::fprintf(stderr, "    left out %8.3f %3d\n", d.t, d.key);
    for (size_t i = 0; i < notes.size(); ++i)
      std::fprintf(stderr, "    time %8.3f beat %7.2f %3d %+6.1f ms%s\n", notes[i].t, notes[i].beat, notes[i].key, 1e3 * dt[i], len[i] > 0 ? " clipped" : "");
    static const char* const kHow[] = {"pick", "slur", "slide", "scoop", "trill", "ghost"};
    for (const JazzStroke& s : plan.strokes)
      std::fprintf(stderr, "    plan %8.3f %3d %s %s%s x%.2f%s vib %.0f curl %.0f fall %.0f\n", s.t, s.key, s.string < 0 ? "free" : ("s" + std::to_string(6 - s.string) + " f" + std::to_string(s.fret)).c_str(), kHow[s.how], s.way > 0 ? " down" : s.way < 0 ? " up" : "", s.vel, s.joins ? " joins" : "", s.vib, s.curl, s.fall);
  }
  char say[900];
  std::snprintf(say, sizeof say, "%d notes of line in %zu phrases (%d told again)%s%s: %d slurs, %d slides, %d scoops, %d swallowed, %d falls, %d breaths, %d vibratos, %d curls, %d chords slid into; %d anticipated, %d enclosures, %d trills, %d in octaves; picked %.0f softer",
                lineNotes, ph.size(), restated, plan.grid ? ", on the grid" : ", as played", flat ? ", its own dynamics" : "", slurs, slides, scoops, ghosts, falls, breaths, vibs, curls, chordSlides, antic, encl, trills, octaves, plan.lightBy);
  if (manner.lines) std::snprintf(say, sizeof say, "%d notes of line in %zu phrases: %d slurs, %d slides, %d scoops", lineNotes, ph.size(), slurs, slides, scoops);
  plan.summary = say;
  if (halves) { std::snprintf(say, sizeof say, "; %d half steps slid by one finger", halves); plan.summary += say; }
  if (glissandi) { std::snprintf(say, sizeof say, "; %d chromatic runs glided", glissandi); plan.summary += say; }
  if (runs) {
    std::snprintf(say, sizeof say, "; the pick: %d quick runs, the louder notes down in %d (%d of them off the beat), else the beat down", runs, byVel, turned);
    plan.summary += say;
  }
  if (plan.grid && kTime > 0) {
    std::snprintf(say, sizeof say, "; the time, before any slide's lead or anticipation (%s): the line %+.0f .. %+.0f ms (%d notes pushed), %d chords comped and %d four to the bar %+.0f .. %+.0f ms, %d with the hi-hat's foot, %d behind the snare's accents, %d answering them, %d low ones clipped, %d without their root, %d by the fingers, %d dead strokes",
                  drums ? "by the ride" : basses ? "by the bass" : "alone", lineLo <= lineHi ? 1e3 * lineLo : 0.0, lineLo <= lineHi ? 1e3 * lineHi : 0.0, pushed, comped, fours,
                  compLo <= compHi ? 1e3 * compLo : 0.0, compLo <= compHi ? 1e3 * compHi : 0.0, locked, yielded, answered, clipped, rootless, fleshed, scratches);
    plan.summary += say;
  }
  return plan;
}

}  // namespace pajupilli
