#include "riffplan.h"
#include "gtrtune.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"
#include "rng.h"

namespace pajupilli {

namespace {
constexpr OpenStrings kOpen{};  // (the part's tuning and capo, src/gtrtune.h planTuning(); standard unless one is in force)

struct Group {
  double t, beat;
  std::vector<size_t> n;  // (into notes, low to high)
  double endBeat;         // the last of them let go
  double firstEnd;        // the first of them
};

// Where a double stop lies: the low note's string (the high one's is the next); false: nowhere.
bool place(int low, int high, int* string, int* fretLow, int* fretHigh) {
  static const double kPair[5] = {2.0, 1.0, 0.0, 1.5, 1.5};
  double best = 1e9;
  for (int s = 0; s < 5; ++s) {
    const int a = low - kOpen[s], b = high - kOpen[s + 1];
    if (a < 0 || b < 0 || a > 9 || b > 10 || std::abs(b - a) > 3) continue;
    if (a == 0 && b > 3) continue;                           // (an open string under a hand far up the neck)
    double c = kPair[s] + 0.25 * std::max(a, b);
    if (a != b) c += 0.5 * std::abs(b - a);
    if (c < best) { best = c; *string = s; *fretLow = a; *fretHigh = b; }
  }
  return best < 1e8;
}

// The chord the band sounds over a beat from t: its root (-1: too little to tell).
int chordRoot(const std::vector<RiffBand>& band, double t, double beat) {
  double w[12] = {}, total = 0, bassOff = -1;
  int bass = -1;
  // (Notes by onset: one begun more than 12 s ago is not looked for.)
  auto it = std::lower_bound(band.begin(), band.end(), t - 12, [](const RiffBand& a, double v) { return a.t < v; });
  for (; it != band.end() && it->t < t + beat; ++it) {
    const double over = std::min(it->off, t + beat) - std::max(it->t, t);
    if (over <= 0.02) continue;
    w[it->key % 12] += over / beat;
    total += over / beat;
    if (it->key < 52 && (bass < 0 || it->key < bass)) { bass = it->key; bassOff = over; }
  }
  if (total < 0.5) return -1;
  if (bass >= 0 && bassOff > 0.1 * beat) w[bass % 12] += 0.5;
  int best = -1;
  double score = 0;
  for (int r = 0; r < 12; ++r)
    for (int third = 3; third <= 4; ++third) {
      double in = w[r] * 1.1 + w[(r + third) % 12] + w[(r + 7) % 12], out = 0;
      for (int q = 0; q < 12; ++q)
        if (q != r && q != (r + third) % 12 && q != (r + 7) % 12) out += w[q];
      double s = in - 0.6 * out + (bass >= 0 && bass % 12 == r ? 0.4 : 0.0);
      if (w[r] > 0 && s > score) { score = s; best = r; }
    }
  return best;
}

// What the band gives the phrasing (bars of four quarters from the song's start, halves of them).
struct Context {
  std::vector<int> line;     // per half bar: the line's onsets (C4 up)
  std::vector<int> change;   // per bar: 1 a section that grows begins, -1 one that thins, 0 neither
  int half(double beat) const {
    const int h = int(std::floor((beat + 0.06) / 2));
    return h >= 0 && h < int(line.size()) ? line[h] : 0;
  }
  int at(int bar) const { return bar >= 0 && bar < int(change.size()) ? change[bar] : 0; }
};

Context hear(const std::vector<RiffBand>& band, const std::vector<RiffHit>& hits, const std::vector<RiffNote>& own, double quarter) {
  Context c;
  if (own.empty()) return c;
  // (Seconds to quarters by the part's own notes: straight lines between them.)
  auto beatOf = [&](double t) {
    auto it = std::lower_bound(own.begin(), own.end(), t, [](const RiffNote& a, double v) { return a.t < v; });
    if (it == own.begin()) return own.front().beat + (t - own.front().t) / quarter;
    if (it == own.end()) return own.back().beat + (t - own.back().t) / quarter;
    const RiffNote &a = *(it - 1), &b = *it;
    return b.t - a.t > 1e-6 ? a.beat + (t - a.t) * (b.beat - a.beat) / (b.t - a.t) : b.beat;
  };
  const int bars = std::max(0, int(own.back().offBeat / 4)) + 3;
  c.line.assign(size_t(bars) * 2, 0);
  std::vector<double> full(bars, 0.0);
  double last = -1;
  for (const RiffBand& n : band) {
    const double b = beatOf(n.t);
    const int bar = int(std::floor((b + 0.06) / 4));
    if (bar < 0 || bar >= bars) continue;
    full[bar] += 1;
    if (n.key >= 60 && n.t - last > 0.04) { ++c.line[size_t((b + 0.06) / 2)]; last = n.t; }
  }
  for (const RiffHit& h : hits) {
    const int bar = int(std::floor((beatOf(h.t) + 0.06) / 4));
    if (bar >= 0 && bar < bars) full[bar] += h.snare ? 1.0 : 0.5;
  }
  // (A section: two bars against the two before, at least four bars on from the last.)
  c.change.assign(bars, 0);
  int since = 4;
  for (int b = 2; b + 1 < bars; ++b) {
    ++since;
    const double before = full[b - 2] + full[b - 1], after = full[b] + full[b + 1];
    const int way = after > 1.5 * before + 4 ? 1 : before > 1.5 * after + 4 ? -1 : 0;
    if (way && since >= 4) { c.change[b] = way; since = 0; }
  }
  return c;
}

// How much a note asks to be decorated, by its place over a root: 0 (settled) .. 1.
double unsettled(int key, int root, int tonic) {
  //                                  R    b2   2    b3   3     4    b5   5    b6   6    b7   7
  static const double kChord[12] = {0.03, 0.4, 0.8, 1.0, 0.30, 0.25, 1.0, 0.06, 0.4, 0.35, 0.75, 0.85};
  const double c = root >= 0 ? kChord[((key - root) % 12 + 12) % 12] : 0.3;
  if (tonic < 0) return c;
  const int d = ((key - tonic) % 12 + 12) % 12;
  // (A blue note of the key that is the chord's own root or fifth is settled there: half.)
  const double blue = d == 3 ? 0.9 : d == 6 ? 0.9 : d == 10 ? 0.7 : 0.0;
  return std::max(c, c < 0.1 ? 0.35 * blue : blue);
}
}  // namespace

RiffPlan planRiff(const std::vector<RiffNote>& notes, const std::vector<RiffHit>& hits, double quarter, bool jazz, int tonic,
                  const std::vector<RiffBand>& band) {
  RiffPlan plan;
  static const int kMode = int(knob("PJ_RIFF", 1));
  static const double kGhost = knob("PJ_RIFF_GHOST", 1.0), kPull = knob("PJ_RIFF_PULL", 1.0), kCut = knob("PJ_RIFF_CUT", 1.0);
  if (notes.empty() || kMode <= 0) return plan;
  std::vector<Group> g;
  for (size_t i = 0; i < notes.size(); ++i) {
    if (g.empty() || notes[i].t - g.back().t > 0.025) g.push_back({notes[i].t, notes[i].beat, {}, 0, 1e18});
    g.back().n.push_back(i);
    g.back().endBeat = std::max(g.back().endBeat, notes[i].offBeat);
    g.back().firstEnd = std::min(g.back().firstEnd, notes[i].offBeat);
  }
  for (Group& x : g) std::sort(x.n.begin(), x.n.end(), [&](size_t a, size_t b) { return notes[a].key < notes[b].key; });
  // The verdict: a riff of fourths and fifths both, with single notes between (of 434 overdriven and
  // distortion parts in 250 files this one tune's; a part all double stops, or all fourths, is another player's).
  int dyads = 0, fourths = 0, fifths = 0, chords = 0;
  std::vector<int> low;
  std::vector<double> len;
  double v1 = 0, v2 = 0;
  for (const RiffNote& n : notes) {
    len.push_back(n.offBeat - n.beat);
    v1 += n.vel;
    v2 += double(n.vel) * n.vel;
  }
  v1 /= notes.size();
  const bool flat = std::sqrt(std::max(0.0, v2 / notes.size() - v1 * v1)) < 6;
  for (const Group& x : g) {
    if (x.n.size() > 2) { ++chords; continue; }
    if (x.n.size() < 2) continue;
    ++dyads;
    const int iv = notes[x.n[1]].key - notes[x.n[0]].key;
    fourths += iv == 5;
    fifths += iv == 7;
    low.push_back(notes[x.n[0]].key);
  }
  auto median = [](auto v) { std::nth_element(v.begin(), v.begin() + v.size() / 2, v.end()); return v[v.size() / 2]; };
  const double shareDyads = double(dyads) / g.size(), share45 = dyads ? double(fourths + fifths) / dyads : 0;
  const double share4 = dyads ? double(fourths) / dyads : 0, share5 = dyads ? double(fifths) / dyads : 0, shareChords = double(chords) / g.size();
  const int mid = low.empty() ? 0 : median(low);
  const double medLen = median(len), bpm = 60 / std::max(0.1, quarter);
  const bool yes = !jazz && g.size() >= 60 && shareDyads >= 0.45 && shareDyads <= 0.8 && share45 >= 0.75 && share4 >= 0.2 && share5 >= 0.25 && mid >= 48 && mid <= 64 &&
                   shareChords < 0.1 && medLen <= 0.75 && bpm >= 85 && bpm <= 150;
  char say[400];
  std::snprintf(say, sizeof say, "double stops %.0f %% of %zu strokes (%.0f %% fourths and fifths, %.0f %% fourths; lowest usually %d), chords %.0f %%, notes of %.2f beats, %.0f a minute%s",
                100 * shareDyads, g.size(), 100 * share45, 100 * share4, mid, 100 * shareChords, medLen, bpm, jazz ? ", jazz" : "");
  plan.riff = yes || kMode >= 2;
  if (!plan.riff) { plan.summary = std::string("the pick and the stack: ") + say; return plan; }

  static const double kPhrase = knob("PJ_RIFF_PHRASE", 1.0);
  const Context heard = hear(band, hits, notes, quarter);
  const Context ctx = kPhrase > 0 ? heard : Context{};
  // Where it is exposed, by half bars: no line (three onsets) over it; a line's gap shorter than two
  // bars is the singer's breath, a line shorter than a bar a fill.
  static const double kNear = knob("PJ_RIFF_NEAR", 3.0);
  static const bool kNearAll = knob("PJ_RIFF_NEAR_ALL", 0) > 0;
  double nearBeats = 0, aloneBeats = 0;
  if (kNear != 0) {
    std::vector<char> sung;
    const int n = int(std::floor(notes.back().beat / 2)) + 1;
    for (int h = 0; h < n; ++h) sung.push_back(!kNearAll && h < int(heard.line.size()) && heard.line[size_t(h)] >= 3);
    auto flip = [&](char what, int shorter) {
      for (int a = 0; a < n;) {
        int e = a;
        while (e < n && sung[size_t(e)] == sung[size_t(a)]) ++e;
        if (sung[size_t(a)] == what && e - a < shorter && (a > 0 || what)) std::fill(sung.begin() + a, sung.begin() + e, char(!what));
        a = e;
      }
    };
    flip(1, 2);
    flip(0, 4);
    auto timeOf = [&](double beat) {  // (by the part's own notes)
      auto it = std::lower_bound(notes.begin(), notes.end(), beat, [](const RiffNote& a, double v) { return a.beat < v; });
      if (it == notes.begin()) return -1e9;
      if (it == notes.end()) return notes.back().t + (beat - notes.back().beat) * quarter;
      const RiffNote &a = *(it - 1), &b = *it;
      return b.beat - a.beat > 1e-6 ? a.t + (beat - a.beat) * (b.t - a.t) / (b.beat - a.beat) : b.t;
    };
    const int from = std::max(0, int(std::floor(notes.front().beat / 2)));
    // (Alone: no low note of the band's sounding for two bars or more.)
    static const bool kLowAll = knob("PJ_RIFF_LOW_ALL", 0) > 0;
    std::vector<char> low(size_t(n), 0);
    for (const RiffBand& b : band) {
      if (b.key >= 48) continue;
      for (int h = from; h < n; ++h)
        if (b.t < timeOf(2.0 * h + 2) && b.off > std::max(0.0, timeOf(2.0 * h)) + 0.05) low[size_t(h)] = 1;
    }
    for (int a = 0; a < n;) {  // (a gap in the bass shorter than two bars is not being alone)
      int e = a;
      while (e < n && low[size_t(e)] == low[size_t(a)]) ++e;
      if (!low[size_t(a)] && e - a < 4 && a > from) std::fill(low.begin() + a, low.begin() + e, 1);
      a = e;
    }
    auto isAlone = [&](int h) { return !sung[size_t(h)] && (kLowAll || !low[size_t(h)]); };
    for (int h = from; h < n; ++h) {
      aloneBeats += isAlone(h) ? 2 : 0;
      nearBeats += sung[size_t(h)] ? 0 : 2;
      if (h == from || sung[size_t(h)] != sung[size_t(h - 1)] || isAlone(h) != isAlone(h - 1)) plan.nearer.push_back({h == from ? -1e9 : timeOf(2.0 * h), sung[size_t(h)] ? 0 : kNear, isAlone(h)});
    }
  }
  int under = 0, answers = 0, grows = 0, thins = 0;
  for (int c : ctx.change) { grows += c > 0; thins += c < 0; }
  // The strokes and the gaps between them. A choice is drawn by its place in two bars (and by what
  // is played there): the groove repeats itself.
  Rng draw(4107);
  int cuts = 0, pulls = 0;
  bool pulled = false;     // (the last double stop was)
  int kept = 0, byKey = 0, degree[12] = {};  // (releases left straight; chords by the key alone; the pulled notes' degrees)
  double sounding = -1e9;  // (the last beat anything so far sounds)
  for (size_t i = 0; i < g.size(); ++i) {
    const Group& x = g[i];
    const double gap = i + 1 < g.size() ? g[i + 1].beat - x.beat : 1e9;
    const int slot = int(std::lround(std::fmod(std::max(0.0, x.beat), 8.0) * 4));
    Rng here(streamSeed(Stream::kRiffHere, uint32_t(slot), uint32_t(notes[x.n[0]].key)));
    const bool dyad = x.n.size() == 2;
    const int iv = dyad ? notes[x.n[1]].key - notes[x.n[0]].key : 0;
    int s = -1, fa = 0, fb = 0;
    if (dyad && (iv == 5 || iv == 7) && !place(notes[x.n[0]].key, notes[x.n[1]].key, &s, &fa, &fb)) s = -1;
    const bool together = x.endBeat - x.firstEnd < 0.2;
    // The phrasing: the line sings, pauses after singing, or there is none; a section's edge.
    const int bar = int(std::floor((x.beat + 0.06) / 4));
    const bool first = i == 0 || int(std::floor((g[i - 1].beat + 0.06) / 4)) < bar;
    const bool sings = ctx.half(x.beat) >= 3, rests = ctx.half(x.beat) == 0 && ctx.half(x.beat - 2) >= 2;
    const int next = ctx.at(bar + 1), now = first ? ctx.at(bar) : 0;
    under += sings;
    answers += rests;
    const double in = std::clamp((x.beat - 4 * bar) / 4, 0.0, 1.0);
    double phVel = sings ? 0.93 : rests ? 1.03 : 1.0, phGhost = sings ? 0.5 : rests ? 1.3 : 1.0, phPull = sings ? 0.6 : rests ? 1.2 : 1.0;
    if (next > 0) { phVel *= 0.95 + 0.14 * in; phGhost *= 1.2; }
    if (next < 0) { phVel *= 1.0 - 0.1 * in; phGhost *= 0.6; }
    if (now) phVel *= 1.08;
    phVel = 1 + kPhrase * (phVel - 1);
    phGhost = 1 + kPhrase * (phGhost - 1);
    phPull = 1 + kPhrase * (phPull - 1);
    const bool ringOn = kPhrase > 0 && (now || (next < 0 && in >= 0.5 && i + 1 < g.size() && g[i + 1].beat >= 4 * (bar + 1) - 0.06));
    double end = x.endBeat, cut = 0;  // (cut: beats)
    if (kCut > 0 && dyad && together && x.endBeat - x.beat > 0.75 * gap && gap >= 0.7 && gap <= 4.5 && sounding < x.beat + 0.1) {
      cut = gap <= 1.3 ? 0.6 * gap : gap - std::min(0.4, 0.3 * gap);
      if (sings && gap <= 1.3) cut *= 1 - 0.12 * kPhrase;
      if (ringOn) cut = std::max(cut, gap - 0.15);
      cut += (1 - kCut) * (gap - cut);
      end = x.beat + cut;
      ++cuts;
    }
    // The pulls, string by string: what each note is in the harmony.
    double pull[2] = {0, 0};
    if (kPull > 0 && x.n.size() <= 2 && (end - x.beat) * quarter > 0.2) {
      int root = chordRoot(band, x.t, quarter);
      if (root < 0) { root = tonic; ++byKey; }
      double most = 0, want[2] = {0, 0};
      for (size_t k = 0; k < x.n.size(); ++k) {
        const bool open = dyad && s >= 0 && (k ? fb : fa) == 0;
        want[k] = open ? 0 : unsettled(notes[x.n[k]].key, root, tonic);
        most = std::max(most, want[k]);
      }
      if (here.unit() < most * phPull * (dyad ? 1.0 : 0.6)) {
        if (pulled || gap >= 1.4) {
          ++kept;  // (a release is left straight: the tension let go, not leaned on)
        } else {
          const double deep = kPull * (30 + 20 * here.unit());
          for (size_t k = 0; k < x.n.size(); ++k)
            if (want[k] >= 0.3) { pull[k] = deep * want[k]; ++degree[root >= 0 ? ((notes[x.n[k]].key - root) % 12 + 12) % 12 : 0]; }
          pulls += pull[0] > 0 || pull[1] > 0;
        }
      }
    }
    pulled = pull[0] > 0 || pull[1] > 0;
    const double frac = x.beat - std::floor(x.beat + 0.06);
    const bool onBeat = std::fabs(frac) < 0.06;
    double vel = 1;
    if (flat) {
      vel = dyad ? (onBeat ? 1.0 : 0.92) : onBeat ? 0.9 : 0.8;
      if (notes[x.n[0]].key <= 45) vel *= 1.12;  // (the thumb digs in on the low roots)
    }
    vel *= phVel * (1 + 0.03 * draw.sym());
    for (size_t k = 0; k < x.n.size(); ++k) {
      const RiffNote& n = notes[x.n[k]];
      RiffStroke r;
      r.t = n.t;
      r.key = n.key;
      r.vel = vel;
      r.cut = cut > 0 ? cut * (n.offBeat > n.beat ? (n.off - n.t) / (n.offBeat - n.beat) : quarter) : 0;
      r.pull = k < 2 ? pull[k] : 0;
      if (s >= 0) { r.string = s + int(k); r.fret = k ? fb : fa; }
      plan.strokes.push_back(r);
    }
    sounding = std::max(sounding, end);
    // The dead hits up to the next stroke (not in a rest: a phrase's end is left silent).
    if (kGhost > 0 && i + 1 < g.size() && gap <= 4.5) {
      const double next = g[i + 1].beat;
      for (double b = std::ceil((sounding + 0.08) * 4) / 4; b < next - 0.15; b += 0.25) {
        if (b < x.beat + 0.2 || next - b > 2.05) continue;
        const double t = x.t + (b - x.beat) * (g[i + 1].t - x.t) / (next - x.beat);
        auto h = std::lower_bound(hits.begin(), hits.end(), t - 0.02, [](const RiffHit& a, double v) { return a.t < v; });
        bool hat = false, snare = false;
        for (; h != hits.end() && h->t < t + 0.02; ++h) (h->snare ? snare : hat) = true;
        const int q = int(std::lround(b * 4)), sub = ((q % 4) + 4) % 4, place32 = ((q % 32) + 32) % 32;
        Rng at(streamSeed(Stream::kRiffAt, uint32_t(place32), uint32_t(notes[x.n[0]].key)));
        const double p = kGhost * phGhost * ((sub == 0 ? 0.4 : sub == 2 ? 0.75 : sub == 3 ? 0.6 : 0.2) + (snare ? 0.3 : hat ? 0.2 : 0.0));
        const double str = (snare ? 0.8 : sub == 2 ? 0.6 : sub == 0 ? 0.55 : 0.42) * (sings ? 1 - 0.12 * kPhrase : 1.0) + 0.06 * draw.sym();
        if (at.unit() < p) plan.chucks.push_back({t + 0.003 * draw.sym(), str});
      }
    }
  }
  static const char* const kName[12] = {"1", "b2", "2", "b3", "3", "4", "b5", "5", "b6", "6", "b7", "7"};
  std::string deg;
  for (int d = 0; d < 12; ++d)
    if (degree[d]) deg += (deg.empty() ? "" : " ") + std::string(kName[d]) + ":" + std::to_string(degree[d]);
  char tail[400];
  std::snprintf(tail, sizeof tail, "; %d let go early, %zu dead hits, %d pulls (%s; the key %d; %d releases left straight; %d chords by the key alone); phrasing: %d strokes under a line, %d in its pauses, sections %d growing %d thinning%s", cuts, plan.chucks.size(), pulls, deg.c_str(), tonic, kept, byKey, under, answers, grows, thins, flat ? ", its own accents" : "");
  plan.summary = std::string("a riff: bare fingers, the cocked wah: ") + say + tail;
  if (!plan.nearer.empty()) {
    std::snprintf(tail, sizeof tail, "; exposed %.0f of %.0f bars, %+.1f dB there; alone %.0f;", nearBeats / 4, (notes.back().beat - notes.front().beat) / 4, kNear, aloneBeats / 4);
    plan.summary += tail;
    for (const RiffNear& x : plan.nearer)
      if (x.t > 0) { std::snprintf(tail, sizeof tail, " %s%.0f s", x.alone ? "alone " : x.db ? "from " : "to ", x.t); plan.summary += tail; }
  }
  return plan;
}

std::vector<SettledNote> planSettled(const std::vector<RiffBand>& line, const std::vector<RiffBand>& band, double quarter, int tonic, std::string* say) {
  std::vector<SettledNote> out;
  static const double kNone = knob("PJ_SETTLED_NONE", 0.4), kLater = knob("PJ_SETTLED_LATER", 0.35), kTires = knob("PJ_LEAD_ECHO_TIRES", 0.5);
  int none = 0, later = 0, settled = 0;
  for (size_t i = 0; i < line.size(); ++i) {
    int root = chordRoot(band, line[i].t, quarter);
    if (root < 0) root = tonic;
    const int d = root < 0 ? -1 : ((line[i].key - root) % 12 + 12) % 12;
    SettledNote n{line[i].t, line[i].key, 0, line[i].vel, line[i].off, 0};
    Rng tire(streamSeed(Stream::kRiffTire, uint32_t(i), uint32_t(line[i].key)));
    const bool tires = tire.unit() < kTires;
    const double at = 10 + 2.5 * tire.sym();
    if (tires) n.tires = float(at);
    if (d == 0 || d == 7) {
      ++settled;
      const double u = Rng(streamSeed(Stream::kRiffRelease, uint32_t(i), uint32_t(line[i].key))).unit();
      n.vib = u < kNone ? 2 : u < kNone + kLater ? 1 : 0;
      none += n.vib == 2;
      later += n.vib == 1;
    }
    out.push_back(n);
  }
  if (say) *say = "roots and fifths " + std::to_string(settled) + " of " + std::to_string(line.size()) + " notes: " + std::to_string(none) + " without vibrato, " + std::to_string(later) + " with it later";
  return out;
}

}  // namespace pajupilli
