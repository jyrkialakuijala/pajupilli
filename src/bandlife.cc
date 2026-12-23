#include "bandlife.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>

#include "instrument.h"
#include "knob.h"

namespace pajupilli {

namespace {

bool bassProgram(int p) { return p >= 32 && p <= 39; }
// The person of a program (0 the guitarist, 1 the bass player, 2 the banjo player, 3 the fiddler; -1: none of them), and its name called out.
int personOf(int p) { return p >= 24 && p <= 31 ? 0 : bassProgram(p) ? 1 : p == 105 ? 2 : p == 110 || p == 40 ? 3 : -1; }
bool nameOf(int p, CallWord* w) {
  if (p == 105) *w = CallWord::kBanjo;
  else if (p == 110 || p == 40) *w = CallWord::kFiddle;
  else if (p >= 24 && p <= 31) *w = CallWord::kGuitar;  // (all of personOf's guitars: 29 .. 31 led but were never named)
  else if (bassProgram(p)) *w = CallWord::kBass;
  else return false;
  return true;
}

// A word that tells the others something (who plays, where they are), not a cheer.
bool isCue(CallWord w) { return w != CallWord::kYeah && w != CallWord::kGoOn && w != CallWord::kPickIt; }

}  // namespace

LifePlan planBandLife(const std::vector<LifeNote>& notes, const std::vector<double>& beatTimes, const std::vector<double>& bars, double from,
                      const FreePlan& free) {
  LifePlan plan;
  if (notes.empty() || beatTimes.size() < 16 || bars.size() < 10) {
    plan.summary = "none: no notes, under 16 beats or under 10 bars";
    return plan;
  }
  const bool debug = knob("PJ_BAND_DEBUG", 0) > 0;
  auto at = [&](double b) {
    const double x = std::clamp(b, 0.0, double(beatTimes.size() - 1));
    const std::size_t i = std::min(std::size_t(x), beatTimes.size() - 2);
    return beatTimes[i] + (x - double(i)) * (beatTimes[i + 1] - beatTimes[i]);
  };
  Rng rng(streamSeed(Stream::kBandLife, notes.size()));
  auto gauss = [&] { return (rng.sym() + rng.sym() + rng.sym()) / 1.7; };
  const double calls = knob("PJ_BAND_CALLS", 1), space = knob("PJ_BAND_SPACE", 6);
  // The tune's bars.
  std::size_t first = 0;
  while (first + 1 < bars.size() && bars[first + 1] <= from + 1e-6) ++first;
  const int nBars = int(bars.size()) - 1 - int(first);  // (the last one the bar of the last onset)
  if (nBars < 8) {
    plan.summary = "none: under 8 bars of the tune";
    return plan;
  }
  auto barAt = [&](int b) { return bars[std::size_t(std::clamp(int(first) + b, 0, int(bars.size()) - 1))]; };
  auto barOf = [&](double beat) {
    int b = int(std::upper_bound(bars.begin(), bars.end(), beat + 1e-6) - bars.begin()) - 1 - int(first);
    return std::clamp(b, 0, nBars - 1);
  };
  // The bass's beat: its usual step (1 or 2 quarters), else every other quarter.
  std::vector<double> bb;
  for (const LifeNote& n : notes)
    if (bassProgram(n.program) && (bb.empty() || n.beat > bb.back() + 0.1)) bb.push_back(n.beat);
  double unit = 2, phase = from;
  if (bb.size() > 8) {
    std::vector<double> d;
    for (std::size_t i = 1; i < bb.size(); ++i) d.push_back(bb[i] - bb[i - 1]);
    std::nth_element(d.begin(), d.begin() + long(d.size() / 2), d.end());
    unit = d[d.size() / 2] < 1.5 ? 1 : 2;
    for (double b : bb) if (b >= from - 1e-6) { phase = b; break; }
    const double q = at(phase + 1) - at(phase);
    if (unit == 1 && q < 0.3) unit = 2;
  }
  // Who leads each bar: the loudest part of single notes.
  struct Cell { int notes = 0, onsets = 0; double loud = 0, last = -1e9; };
  std::vector<std::map<int, Cell>> cell{std::size_t(nBars)};
  std::vector<std::vector<std::pair<double, int>>> line{std::size_t(nBars)};  // (the leader's: place in the bar, pitch class)
  int program[16] = {};
  for (const LifeNote& n : notes) {
    if (n.beat < from - 1e-6 || n.ch < 0 || n.ch > 15 || n.ch == 9 || bassProgram(n.program)) continue;
    Cell& c = cell[std::size_t(barOf(n.beat))][n.ch];
    ++c.notes;
    c.loud += n.loud;
    if (n.beat - c.last > 0.06) { ++c.onsets; c.last = n.beat; }
    program[n.ch] = n.program;
  }
  std::vector<int> raw(std::size_t(nBars), -1), lead(std::size_t(nBars), -1);
  for (int b = 0; b < nBars; ++b) {
    double best = 0;
    for (const auto& [ch, c] : cell[std::size_t(b)]) {
      if (c.onsets < 2 || c.notes > 1.9 * c.onsets) continue;
      const double v = c.loud / c.notes;
      if (v > best) { best = v; raw[std::size_t(b)] = ch; }
    }
  }
  for (int b = 0, now = -1; b < nBars; ++b) {
    const int r = raw[std::size_t(b)];
    if (r >= 0 && r != now) {
      int agree = 0, seen = 0;
      for (int j = b; j < std::min(nBars, b + 4); ++j) { ++seen; agree += raw[std::size_t(j)] == r; }
      if (now < 0 || (seen == 4 && agree >= 3)) now = r;
    }
    lead[std::size_t(b)] = now;
  }
  struct Solo { int from, to, ch; };  // (bars)
  std::vector<Solo> solo;
  for (int b = 0; b < nBars; ++b) {
    if (solo.empty() || solo.back().ch != lead[std::size_t(b)]) solo.push_back({b, b, lead[std::size_t(b)]});
    solo.back().to = b + 1;
  }
  for (const LifeNote& n : notes)
    if (n.beat >= from - 1e-6 && n.ch == lead[std::size_t(barOf(n.beat))]) line[std::size_t(barOf(n.beat))].push_back({n.beat - barAt(barOf(n.beat)), n.key % 12});
  // How alike the leader's bars a.. and b.. are (the share of the notes that come back, n bars).
  auto alike = [&](int a, int b, int n) {
    int same = 0, all = 0;
    for (int j = 0; j < n; ++j) {
      if (a + j >= nBars || b + j >= nBars) return 0.0;
      for (const auto& [p, k] : line[std::size_t(a + j)]) {
        ++all;
        for (const auto& [q, m] : line[std::size_t(b + j)]) if (m == k && std::fabs(p - q) < 0.13) { ++same; break; }
      }
    }
    return all ? double(same) / all : 0.0;
  };
  if (debug)
    for (const Solo& s : solo) std::fprintf(stderr, "    (solo: channel %d program %d, bars %d to %d, from %.2f s)\n", s.ch + 1, s.ch >= 0 ? program[s.ch] : -1, s.from + 1, s.to, at(barAt(s.from)));
  // The voices. A place at the end of a solo (or of an eight of one) that ends at bar e: the last bar's first beat, or a beat of the one before.
  int words = 0, unisons = 0;
  double voiceFree[4] = {-1e9, -1e9, -1e9, -1e9};
  double lastCall = -1e9;
  std::uint64_t saying = 1;
  auto someone = [&](int notA, int notB) {
    for (;;) {
      const int w = int(4 * rng.unit()) & 3;
      if (w != notA && w != notB) return w;
    }
  };
  // Says a word with its last stress at this time, over by `until`; false if it cannot be.
  auto sayAt = [&](CallWord w, int who, double t, double notBefore, double until, double strength) {
    auto s = std::make_shared<SpokenCall>(speakCall(w, who, strength, streamSeed(Stream::kBandCall, uint32_t(saying++), uint32_t(notes.size() & 0xffff))));
    const double begin = t - s->beatAt, over = begin + double(s->x.size()) / 48000;
    if (begin < std::max(notBefore, voiceFree[who]) || over > until) return false;
    if (debug) std::fprintf(stderr, "    (%7.2f s  %d: \"%s\", the stress at %.2f, over %.2f s before the end of the solo)\n", begin, who, callWordText(w), t, until - over);
    LifeEvent e{begin, who, LifeEvent::kWord, strength};
    e.said = std::move(s);
    e.cue = isCue(w);
    plan.ev.push_back(std::move(e));
    voiceFree[who] = over;
    lastCall = t;
    ++words;
    return true;
  };
  // At the end of bar e (exclusive), the second-last bar first when `early`.
  auto callAtEnd = [&](CallWord w, int who, int e, int soloFrom, double strength, bool early) {
    const double until = at(barAt(e)) - 0.04, notBefore = at(barAt(std::max(soloFrom + 2, e - 3)));
    const double lastBar = barAt(e - 1), before = barAt(e - 2);
    const int beats = std::max(1, int(std::lround(lastBar - before)));
    if (!early && sayAt(w, who, at(lastBar) + 0.012 * gauss(), notBefore, until, strength)) return true;
    const int j = int(beats * rng.unit()) % beats;  // (any beat of the second-last bar, else its first)
    if (sayAt(w, who, at(before + j) + 0.015 * gauss(), notBefore, until, strength)) return true;
    return sayAt(w, who, at(before) + 0.012 * gauss(), notBefore, until, strength);
  };
  // (PJ_BAND_CALLS under 1: fewer of every voice, at 0 none; its draws are made only then, so 1 plays as it did)
  auto called = [&] { return calls >= 1 || rng.unit() < calls; };
  auto together = [&](double beat, double loud) {
    if (!called()) return;
    for (int w = 0; w < 4; ++w) {
      const double t = at(beat) + 0.012 + 0.016 * gauss();
      if (rng.unit() < 0.85 && t > voiceFree[w] + 0.05) {
        plan.ev.push_back({t, w, LifeEvent::kHey, loud + 0.15 * rng.unit()});
        voiceFree[w] = t + 0.45;
      }
    }
    if (debug) std::fprintf(stderr, "    (%7.2f s  all: \"hey\")\n", at(beat));
    ++unisons;
    lastCall = at(beat);
  };
  auto personOfCh = [&](int ch) { return ch >= 0 ? personOf(program[ch]) : -1; };
  const CallWord kHype[3] = {CallWord::kYeah, CallWord::kGoOn, CallWord::kPickIt};
  int hype = int(3 * rng.unit()) % 3, again = int(2 * rng.unit()) % 2;
  bool home = false;
  CallWord homeWord = rng.unit() < 0.5 ? CallWord::kTakeItHome : CallWord::kBringItHome;
  for (std::size_t k = 0; k < solo.size(); ++k) {
    const Solo& s = solo[k];
    const int now = personOfCh(s.ch);
    const bool plucked = s.ch >= 0 && program[s.ch] != 110 && program[s.ch] != 40;
    // Inside a long one, at the end of an eight (from its second on, not its last).
    const int lastInside = k + 1 < solo.size() ? s.to - 8 : s.to - 16;
    bool said = false;  // (one to a solo: the calls belong to its end)
    for (int e = s.from + 16; e <= lastInside && !said; e += 8) {
      const double t = at(barAt(e - 1));
      if (t - lastCall < space) continue;
      int rep = 0;
      for (int n : {16, 8}) if (!rep && e - n >= s.from && e + n <= s.to && alike(e - n, e, n) > 0.6) rep = n;
      const int who = someone(now, -1);
      if (rep == 16 && rng.unit() < 0.8 * calls) {
        said = callAtEnd(again++ % 2 ? CallWord::kTakeItAgain : CallWord::kOneMoreTime, who, e, s.from, 0.85, true);
      } else if (rng.unit() < 0.45 * calls) {
        CallWord w = kHype[hype++ % 3];
        if (w == CallWord::kPickIt && !plucked) w = kHype[hype++ % 3];
        said = callAtEnd(w, who, e, s.from, 0.75, rng.unit() < 0.5);
      }
    }
    if (k + 1 == solo.size()) break;
    // The end of it.
    const Solo& next = solo[k + 1];
    if (s.to - s.from < 4) continue;
    const double t = at(barAt(s.to - 1));
    if (t - lastCall < 0.5 * space) continue;
    const bool last = k + 2 == solo.size() && solo.size() > 2 && next.to - next.from <= 0.4 * nBars;
    const int nextWho = personOfCh(next.ch);
    const int caller = someone(nextWho, now);
    CallWord name;
    const double choice = rng.unit();
    // (a cue stands alone: no cheer beside it)
    if (last && called() && callAtEnd(CallWord::kLastTime, caller, s.to, s.from, 1.0, true)) {
    } else if (next.ch >= 0 && nameOf(program[next.ch], &name) && choice < 0.6 * calls && callAtEnd(name, caller, s.to, s.from, 0.95, false)) {
    } else if (!home && choice < 0.85 * calls && callAtEnd(homeWord, caller, s.to, s.from, 0.95, true)) {
      home = true;  // (it can end a solo too, the owner; once, and the tune's own end then says it the other way)
      homeWord = homeWord == CallWord::kTakeItHome ? CallWord::kBringItHome : CallWord::kTakeItHome;
    } else {
      together(barAt(s.to - 1), 0.8);
    }
  }
  const double tEnd = notes.back().t;
  // Home: it says that the song ends soon (the owner). Called in the two bars before its last four (eight if those are short, two if long),
  // with no more than 10 s to go and 4 s clear before the whoop after the last note.
  if (solo.size()) {
    const Solo& s = solo.back();
    for (int back : {4, 8, 2}) {
      const int e = nBars - back;
      if (tEnd + 0.4 - at(barAt(e)) < std::min(4.0, space) || tEnd - at(barAt(e - 1)) > 10) continue;
      if (e - 2 < s.from + 4 || at(barAt(e - 1)) - lastCall < 0.7 * space) continue;
      if (!called()) break;
      if (callAtEnd(homeWord, someone(personOfCh(s.ch), -1), e, s.from, 1.0, true)) break;
    }
  }
  // A cue has space around it: no cheer within `space` s of it, before or after.
  {
    auto over = [](const LifeEvent& e) { return e.t + (e.said ? double(e.said->x.size()) / 48000 : 0.45); };
    std::vector<std::pair<double, double>> cue;
    for (const LifeEvent& e : plan.ev) if (e.cue) cue.push_back({e.t, over(e)});
    auto crowded = [&](const LifeEvent& e) {
      if (e.cue || e.kind == LifeEvent::kStomp || e.kind == LifeEvent::kClap) return false;
      for (const auto& [a, b] : cue) if (e.t < b + space && over(e) > a - space) return true;
      return false;
    };
    for (const LifeEvent& e : plan.ev)
      if (debug && crowded(e)) std::fprintf(stderr, "    (%7.2f s  %d: a cheer left out, a cue is near)\n", e.t, e.who);
    plan.ev.erase(std::remove_if(plan.ev.begin(), plan.ev.end(), crowded), plan.ev.end());
    words = int(std::count_if(plan.ev.begin(), plan.ev.end(), [](const LifeEvent& e) { return e.kind == LifeEvent::kWord; }));
    unisons = 0;
    double hey = -1e9;
    for (const LifeEvent& e : plan.ev)
      if (e.kind == LifeEvent::kHey) { unisons += e.t - hey > 1; hey = e.t; }
  }
  // The end: a whoop and a "hey" after the last note.
  const bool atEnd = called();
  if (atEnd) {
    plan.ev.push_back({tEnd + 0.40 + 0.05 * rng.unit(), 2, LifeEvent::kWhoop, 0.9});
    plan.ev.push_back({tEnd + 0.62 + 0.1 * rng.unit(), 0, LifeEvent::kYeeHaw, 0.8});
  }
  // Feet, hands, fingers: variations of one thing (the owner), one at a time: each for 32 bars if there is room, at least 16 ("not to change too
  // fast"), with pauses of eight bars (none, or a single foot) between some. The edges lie a few bars into a solo where one is near.
  int stomps = 0, claps = 0, taps = 0, rests = 0, softRests = 0;
  {
    Rng tr(streamSeed(Stream::kBandTurns, notes.size()));  // (its own draws: the calls stay)
    auto tg = [&] { return (tr.sym() + tr.sym() + tr.sym()) / 1.7; };
    const double barLen = at(barAt(nBars / 2 + 1)) - at(barAt(nBars / 2));
    const bool slow = barLen >= 1.6, bars4 = std::lround(barAt(nBars / 2 + 1) - barAt(nBars / 2)) == 4;
    const int lead4 = slow ? 2 : 4, stop = nBars - (slow ? 2 : 4);
    const double back = unit == 2 ? phase + 1 : from + 1;  // (the 2 and the 4: between the bass's beats, or by the bars when it walks)
    const double restful = knob("PJ_BAND_REST", 1);
    // The stretches.
    struct Stretch { int b, e; bool rest; };
    std::vector<Stretch> stretch;
    {
      constexpr int kLeast = 16, kWanted = 32, kPause = 8;
      std::vector<int> edge;
      for (const Solo& q : solo) edge.push_back(q.from + lead4);
      auto snap = [&](int x, int lo, int hi) {
        int best = x, d = 7;
        for (int q : edge) if (q >= lo && q <= hi && std::abs(q - x) < d) { d = std::abs(q - x); best = q; }
        return best;
      };
      int x = lead4;
      // The last one's beginning (it leaves room for another before it, or takes all).
      int lastFrom = stop - x >= 2 * kLeast ? std::max(x + kLeast, stop - kWanted) : std::max(x, stop - kWanted + 1);
      if (stop - x >= 2 * kLeast) lastFrom = snap(lastFrom, x + kLeast, stop - kLeast);
      while (lastFrom > x) {
        const int room = lastFrom - x;
        if (room < kLeast) { stretch.push_back({x, lastFrom, true}); break; }
        const bool pause = tr.unit() < 0.5 * restful;
        int e = lastFrom;
        if (room >= kWanted + kPause + kLeast) e = snap(x + kWanted, x + kLeast + 8, lastFrom - kLeast);
        else if (room > kWanted + kPause) e = snap(x + room / 2, x + kLeast, lastFrom - kLeast);
        else if (room >= kLeast + 2 * kPause && pause) e = lastFrom - kPause;
        stretch.push_back({x, e, false});
        x = e;
        if (x < lastFrom && (lastFrom - x == kPause || (pause && lastFrom - x >= kPause + kLeast))) {
          stretch.push_back({x, x + kPause, true});
          x += kPause;
        }
      }
      if (stop > lastFrom) stretch.push_back({lastFrom, stop, false});
    }
    const int cells = int(stretch.size());
    // Who rests where: two bars or more after the last note of their part, a bar or more before the next one.
    std::map<int, std::vector<char>> idle;
    std::map<int, int> prog;
    for (const LifeNote& n : notes) {
      if (n.beat < from - 1e-6 || n.ch == 9 || personOf(n.program) < 0) continue;
      auto& f = idle[n.ch];
      f.resize(std::size_t(nBars), 1);
      prog[n.ch] = n.program;
      for (int j = -1; j <= 1; ++j) if (barOf(n.beat) + j >= 0 && barOf(n.beat) + j < nBars) f[std::size_t(barOf(n.beat) + j)] = 0;
    }
    // Who can drum on their instrument here: one who rests four bars on end in it (the owner: "even for a shorter time"), for half of it
    // when it is theirs alone.
    auto resting = [&](int b, int e, bool most) {
      std::vector<int> can;
      for (const auto& [ch, f] : idle) {
        int n = 0, run = 0, longest = 0;
        for (int j = b; j < e; ++j) { n += f[std::size_t(j)]; run = f[std::size_t(j)] ? run + 1 : 0; longest = std::max(longest, run); }
        if (longest >= 4 && (!most || 2 * n >= e - b)) can.push_back(ch);
      }
      return can;
    };
    // Their fingers on 2 and 4 where they rest four bars or more on end (and no more than `longest`), up to `until`.
    // groove: 1 the fist, 2 the fingers (or knuckles), 3 the palm, 4-and the fingers rolled (the owner); else fingers or knuckles on 2 and 4.
    auto fingers = [&](int ch, int b, int e, double until, double level, int longest = 1 << 20, bool groove = false) {
      const double habit = 0.005 * tg(), own = level * (1 + 0.1 * tg());
      const int box = personOf(prog[ch]);
      const bool big = box == 0 || box == 1, knuckles = tr.unit() < 0.35;
      const LifeEvent::Stroke two = knuckles ? LifeEvent::kKnuckles : LifeEvent::kFingers;
      auto hit = [&](double beat, LifeEvent::Stroke how, double s, double loose) {
        const bool fr = free.on.empty() || free.at(beat);
        LifeEvent t{at(beat) + 0.002 + habit + loose * tg(), personOf(prog[ch]), LifeEvent::kTap, own * s * (fr ? 1.0 : 0.85) * (1 + 0.1 * tg())};
        t.box = box;
        t.stroke = how;
        plan.ev.push_back(t);
        ++taps;
      };
      const std::vector<char>& f = idle[ch];
      for (int j = b; j < e;) {
        if (!f[std::size_t(j)]) { ++j; continue; }
        int k = j;
        while (k < e && f[std::size_t(k)]) ++k;
        int whole0 = j, whole1 = k;  // (the whole rest, beyond these bars too)
        while (whole0 > 0 && f[std::size_t(whole0 - 1)]) --whole0;
        while (whole1 < nBars && f[std::size_t(whole1)]) ++whole1;
        const bool fits = k - j >= 4 && whole1 - whole0 <= longest;
        if (fits && debug) std::fprintf(stderr, "      (the hands of channel %d on its body%s: bars %d to %d, from %.2f s)\n", ch + 1, groove && k - j >= 6 ? ", a groove" : "", j + 1, k, at(barAt(j)));
        if (fits && !(groove && k - j >= 6))
          for (double x = back; x < std::min(until, barAt(k)) - 1e-6; x += 2) {
            const int bar = barOf(x);
            if (bar < j || bar >= k) continue;
            hit(x, two, (std::lround(x - barAt(bar)) == 3 ? 1.1 : 1.0) * (bar == j ? 0.75 : 1.0), 0.005);
          }
        else if (fits)
          for (int bar = j, beat = 0; bar < k && barAt(bar) < until - 1e-6; ++bar) {
            const double one = barAt(bar), end = std::min(until, barAt(bar + 1));
            if (bar < j + 2) {  // (settling in: 2 and 4)
              for (double x : {one + 1, one + 3}) if (x < end - 1e-6) hit(x, two, bar == j ? 0.75 : 0.95, 0.005);
              continue;
            }
            // The beat: the groove, and at times for four bars (or eight) another (the owner: "palm-palm-palm-palm, or fist-palm-palm-palm, etc.
            // varying the beat"), back to the groove more often than not.
            if ((bar - j - 2) % 4 == 0) {
              const double v = tr.unit();
              beat = beat != 0 && v < 0.6 ? 0 : v < 0.5 ? 0 : 1 + int(tr.unit() * 4) % 4;
            }
            static const LifeEvent::Stroke F = LifeEvent::kFist, P = LifeEvent::kPalm, G = LifeEvent::kFingers, R = LifeEvent::kRoll;
            static const LifeEvent::Stroke kBeat[5][4] = {{F, G, P, R}, {P, P, P, P}, {F, P, P, P}, {F, G, F, G}, {F, P, G, R}};
            for (int q = 0; q < 4; ++q) {
              LifeEvent::Stroke how = kBeat[beat][q];
              const double x = one + q;
              if (x >= end - 1e-6) break;
              if (how == R) {
                // The roll: little finger to forefinger, from 4 to its "and" (six of them, from 3-and, at a phrase's last bar), louder to the last.
                const bool longRoll = (bar - j) % 4 == 3 && kBeat[beat][2] != R;
                const double from = longRoll ? x - 0.5 : x, to = x + 0.5;
                const int n = longRoll ? 6 : 4;
                for (int f = 0; f < n; ++f) {
                  const double y = from + (to - from) * f / (n - 1);
                  if (y < end - 1e-6) hit(y, R, 0.45 + 0.35 * f / (n - 1), 0.003);
                }
                continue;
              }
              if (how == G) how = two;
              // (the small bodies: no fist; a fiddle's palm is the knuckles)
              if (!big && how == F) how = box == 2 ? P : LifeEvent::kFingers;
              if (box == 3 && how == P) how = LifeEvent::kKnuckles;
              hit(x, how, (q == 0 ? 1.0 : q == 2 ? 0.95 : 0.9) * (how == LifeEvent::kFingers || how == LifeEvent::kKnuckles ? 0.8 : 1.0), 0.006);
            }
          }
        j = k;
      }
    };
    auto foot = [&](int who, double b0, double e0, double level) {
      const double habit = who == 1 ? 0.003 : 0.005, loose = who == 1 ? 0.0025 : 0.004;
      for (double b = phase; b < e0 - 1e-6; b += unit) {
        if (b < b0 - 1e-6) continue;
        const bool f = free.on.empty() || free.at(b), one = std::fabs(b - barAt(barOf(b))) < 0.1;
        plan.ev.push_back({at(b) + habit + loose * tg(), who, LifeEvent::kStomp, level * (f ? 1.0 : 0.6) * (one ? 1.0 : 0.73) * (1 + 0.11 * tg())});
        ++stomps;
      }
    };
    enum { kRest, kOneFoot, kFeet, kHands, kFingers };
    static const char* const kName[5] = {"nothing", "one foot", "feet", "hands", "fingers on a body"};
    int sounded = -1, lastCh = -1, heard[5] = {};
    for (int c = 0; c < cells; ++c) {
      const int b = stretch[std::size_t(c)].b, e = stretch[std::size_t(c)].e;
      const bool beforeLast = c + 2 >= cells || (c + 3 == cells && stretch[std::size_t(c) + 1].rest);
      const double b0 = barAt(b), e0 = barAt(e);
      const bool last = c + 1 == cells;
      std::vector<int> can, some;
      if (bars4) can = resting(b, e, true), some = resting(b, e, false);
      // What now: the hands last, up to the end's last bars; else what was not just done, the least heard first.
      int kind = kRest;
      const double oneDraw = tr.unit();
      const bool restNow = stretch[std::size_t(c)].rest;
      if (restNow) kind = kRest;
      else if (last && bars4) kind = kHands;
      else {
        double best = 1e9;
        for (int k : {int(kOneFoot), int(kFeet), int(kHands), int(kFingers)}) {
          if (k == sounded || (k <= kFeet && (sounded == kOneFoot || sounded == kFeet))) continue;
          if (k == kHands && (!bars4 || c == 0 || beforeLast)) continue;
          if (k == kFingers && can.empty()) continue;
          if (k == kFeet && c == 0) continue;  // (one begins)
          const double v = heard[k] + (k == kOneFoot || k == kFeet ? 0.5 * (heard[kOneFoot] + heard[kFeet]) - 0.5 * heard[k] : 0) + 0.9 * tr.unit();
          if (v < best) { best = v; kind = k; }
        }
      }
      if (debug) std::fprintf(stderr, "    (%s: bars %d to %d, from %.2f s)\n", kName[kind], b + 1, e, at(b0));
      rests += kind == kRest;
      if (kind == kRest) {
        const std::size_t before = plan.ev.size();
        // (someone alone, softly: one who rests a short while on their instrument (a long rest is a stretch of its own), or a foot)
        if (oneDraw < 0.5 && !some.empty()) fingers(lastCh = some[std::size_t(tr.unit() * double(some.size())) % some.size()], b, e, e0, 0.8, 12);
        else if (oneDraw < 0.35 && c > 0 && sounded > kFeet) foot(int(4 * tr.unit()) & 3, b0, e0, 0.4);
        softRests += plan.ev.size() > before;
        if (debug && plan.ev.size() > before) std::fprintf(stderr, "    (... but for one softly)\n");
        continue;
      }
      sounded = kind;
      ++heard[kind];
      // (each leaves a little before the next thing, not all at once)
      auto leaves = [&] { return last ? e0 : e0 - std::floor(5 * tr.unit()); };
      if (kind == kOneFoot || kind == kFeet) {
        const bool many = kind == kFeet;
        int first = tr.unit() < 0.5 ? 1 : int(4 * tr.unit()) & 3;
        const int count = many ? (tr.unit() < 0.5 ? 2 : 4) : 1;
        // (under a single foot, one who rests a while may drum on their instrument)
        if (!many && !some.empty() && tr.unit() < 0.5) fingers(lastCh = some[std::size_t(tr.unit() * double(some.size())) % some.size()], b, e, e0, 0.85, 12);
        for (int j = 0; j < count; ++j) {
          const int w = (first + j) & 3;
          foot(w, barAt(std::min(e, b + j * (slow ? 2 : 4))), leaves(), (w == 1 ? 0.8 : 0.55) * (j ? 0.85 : 1.0) * (count == 4 ? 0.65 : 1.0));  // (four together: no louder than two)
        }
      } else if (kind == kHands) {
        const bool all = last || tr.unit() < 0.6;
        const int first = int(4 * tr.unit()) & 3;
        for (int j = 0; j < (all ? 4 : 2); ++j) {
          const int w = (first + j) & 3, join = slow ? j : 2 * j;  // (bars later)
          const double habit = 0.009 * tg(), own = 1 + 0.12 * tg(), until = leaves();
          for (double x = back; x < until - 1e-6; x += 2) {
            const int bar = barOf(x);
            if (bar < b + join || tr.unit() < 0.03) continue;
            const bool f = free.on.empty() || free.at(x);
            const double grow = std::min(1.0, 0.65 + 0.35 * (bar - b - join) / 4.0), four = std::lround(x - barAt(bar)) == 3 ? 1.06 : 1.0;
            plan.ev.push_back({at(x) + 0.004 + habit + 0.007 * tg(), w, LifeEvent::kClap, own * grow * four * (f ? 1.0 : 0.9) * (1 + 0.08 * tg())});
            ++claps;
          }
        }
      } else {
        if (can.size() > 1) can.erase(std::remove(can.begin(), can.end(), lastCh), can.end());
        const int ch = lastCh = can[std::size_t(tr.unit() * double(can.size())) % can.size()];
        fingers(ch, b, e, leaves(), 1.0, 1 << 20, true);
      }
    }
  }
  std::stable_sort(plan.ev.begin(), plan.ev.end(), [](const LifeEvent& a, const LifeEvent& b) { return a.t < b.t; });
  char say[240];
  std::snprintf(say, sizeof say, "%zu solos; %d calls in words, %d \"hey\"s together, %s at the end; %d foot beats, %d claps, %d finger slaps on a body, %d pauses (%d of them one softly)", solo.size(), words, unisons, atEnd ? "a whoop and a yee-haw" : "nothing", stomps, claps, taps, rests, softRests);
  plan.summary = say;
  return plan;
}

BandPerson::BandPerson(int who, const std::vector<LifeEvent>& ev, double fs, double t0) : who_(who), fs_(fs), t_(t0), rng_(streamSeed(Stream::kBandPerson, uint32_t(who))), tapRng_(streamSeed(Stream::kBandTap, uint32_t(who))) {
  for (const LifeEvent& e : ev)
    if (e.who == who && e.t >= t0) ev_.push_back(e);
  // The floor: boards on joists (src/pianoinst.cc's stage floor), each place its own.
  static const double kF[kModes] = {62, 88, 128, 212, 365, 640, 1180}, kT[kModes] = {0.22, 0.20, 0.16, 0.11, 0.08, 0.05, 0.035};
  for (int k = 0; k < kModes; ++k) {
    const double f = kF[k] * (1 + 0.06 * rng_.sym()), g = std::exp(-6.9078 / (kT[k] * fs_));
    c_[k] = float(g * std::cos(2 * M_PI * f / fs_));
    s_[k] = float(g * std::sin(2 * M_PI * f / fs_));
  }
  v_.init(fs_, streamSeed(Stream::kBandSinger, uint32_t(who)), 5 + who);
  // (0 the guitarist, 1 the bass player, 2 the banjo player, 3 the fiddler: a woman)
  static const double kPitch[4] = {205, 150, 235, 330}, kNote[4] = {47, 41, 50, 70};
  f_ = kPitch[who & 3];
  note_ = kNote[who & 3];
  for (const LifeEvent& e : ev_)
    if (e.kind == LifeEvent::kClap) {
      if (const Instrument* c = findInstrument("hand-clap")) hands_.reset(new ClapModel(*c, streamSeed(Stream::kBandClap, uint32_t(who)), 1));
      break;
    }
}

void BandPerson::startStomp(double strength) {
  strength = std::clamp(strength, 0.0, 1.5);
  const double a = std::pow(strength, 1.2) * (1 + 0.06 * rng_.sym()), gap = 0.008 * (1 + 0.3 * rng_.sym());
  for (int k = 0; k < 2; ++k) {  // the heel, then the ball
    Contact& q = sole_[soleNext_];
    soleNext_ = (soleNext_ + 1) % 6;
    q = {0, k * gap, (k ? 0.005 : 0.0032) * (1 + 0.15 * rng_.sym()), a * (k ? 0.6 : 1.0), a * (k ? 0.35 : 1.0)};
  }
}

void BandPerson::startShout(LifeEvent::Kind k, double strength) {
  kind_ = k;
  vt_ = 0;
  ctl_ = 0;
  len_ = k == LifeEvent::kHey ? 0.36 : k == LifeEvent::kHup ? 0.24 : k == LifeEvent::kYeeHaw ? 1.0 : 0.62;
  lung_ = 1500 + 1200 * std::clamp(strength, 0.0, 1.0);
  gain_ = 0.7 + 0.3 * strength;
  wob_ = 1 + 0.05 * rng_.sym();
  v_.reset();
}

float BandPerson::stomp() {
  static const float kShare[kModes] = {0.10f, 0.15f, 0.25f, 1.0f, 2.0f, 2.2f, 1.6f};
  const double dt = 1 / fs_;
  float force = 0, out = 0;
  bool any = click_ > 1e-7f;
  for (Contact& q : sole_) {
    if (q.t > 1) continue;
    any = true;
    const double u = (q.t - q.at) / q.len;
    if (u >= 0 && u < 1) force += float(q.force * 0.5 * (1 - std::cos(2 * M_PI * u)) * dt / q.len);
    if (q.t <= q.at && q.t + dt > q.at) click_ += float(q.click);
    q.t += dt;
    if (u >= 1) q.t = 2;
  }
  for (int k = 0; k < kModes; ++k) {
    const float re = re_[k] + force;
    re_[k] = c_[k] * re - s_[k] * im_[k];
    im_[k] = s_[k] * re + c_[k] * im_[k];
    out += kShare[k] * im_[k];
  }
  if (any) {  // (the sole's slap: noise, 0.6 .. 3 kHz, gone in 6 ms)
    static const float a = float(1 - std::exp(-2 * M_PI * 3000 / 48000.0)), b = float(1 - std::exp(-2 * M_PI * 600 / 48000.0));
    const float w = click_ * rng_.uniform();
    click_ *= float(std::exp(-1 / (0.0025 * fs_)));
    lp_ += a * (w - lp_);
    hp_ += b * (lp_ - hp_);
    out += 0.15f * (lp_ - hp_);
  }
  return out;
}

// The body: where its air and its wood ring (Hz), how long with the hand near (T60), how much of each is heard under the fingers.
void BandPerson::setBox(int box) {
  if (box == box_) return;
  box_ = box;
  struct Box { double f[kBoxModes], q[kBoxModes]; float share[kBoxModes]; };
  static const Box kBox[4] = {
      // A steel-string's top: the air 100, the top 195 and 235, the long and the cross dipoles ...
      {{100, 195, 235, 372, 470, 620, 880, 1350, 2100}, {13, 17, 17, 18, 18, 18, 18, 18, 16}, {0.5f, 1.0f, 0.5f, 0.6f, 0.4f, 0.4f, 0.35f, 0.25f, 0.15f}},
      // The double bass's top, at the shoulder: the air 62, the wood 105 up.
      {{62, 105, 125, 168, 235, 330, 470, 720, 1150}, {12, 15, 15, 15, 15, 15, 15, 15, 14}, {0.5f, 1.0f, 0.6f, 0.6f, 0.6f, 0.5f, 0.4f, 0.3f, 0.2f}},
      // The banjo: the resonator's wooden back and the pot's air behind the head.
      {{205, 290, 385, 510, 690, 930, 1250, 1700, 2500}, {9, 11, 12, 14, 14, 14, 14, 14, 12}, {0.6f, 1.0f, 0.8f, 0.7f, 0.6f, 0.5f, 0.4f, 0.3f, 0.2f}},
      // The fiddle (as src/modalinst.cc's body, the strings damped).
      {{275, 420, 470, 540, 700, 1000, 1400, 2000, 2800}, {18, 22, 25, 25, 20, 18, 18, 16, 14}, {0.8f, 0.4f, 1.0f, 0.9f, 0.5f, 0.45f, 0.4f, 0.3f, 0.2f}}};
  const Box& b = kBox[box & 3];
  Rng own(streamSeed(Stream::kBandBox, uint32_t(who_), uint32_t(box)));
  for (int k = 0; k < kBoxModes; ++k) {
    const double f = b.f[k] * (1 + 0.03 * own.sym()), r = std::exp(-M_PI * f / (b.q[k] * fs_));
    bc_[k] = float(r * std::cos(2 * M_PI * f / fs_));
    bs_[k] = float(r * std::sin(2 * M_PI * f / fs_));
    bshare_[k] = b.share[k];
    bre_[k] = bim_[k] = 0;
  }
}

// A stroke on the body: its contacts (how long each touches: a harder or bonier one shorter), how wide the touch is (a wide one moves the low
// modes and hardly the higher ones, whose halves it covers), the skin's slap or the bone's click, and a palm or fist left a moment on the wood.
void BandPerson::startTap(double strength, LifeEvent::Stroke how) {
  strength = std::clamp(strength, 0.1, 1.5);
  struct Way { int n; double len, gap, force, wide, bright, skin, bone, mute, muteT60; };
  static const Way kWay[5] = {
      {3, 0.0015, 0.0013, 1.0, 0, 0, 1.0, 0.0, 0, 0},      // fingers: three tips nearly together
      {2, 0.0007, 0.0009, 0.8, 0, 0.6, 0.25, 1.0, 0, 0},   // knuckles: bone, short, the higher modes
      {1, 0.0040, 0, 2.2, 2.5, 0, 1.6, 0.0, 0.05, 0.06},   // palm: wide, its slap, it lies a moment on the wood
      {1, 0.0060, 0, 3.6, 1.8, 0, 0.2, 0.0, 0.03, 0.08},   // fist: its side, heavy and soft
      {1, 0.0013, 0, 0.55, 0, 0, 0.6, 0.0, 0, 0}};         // one finger of a roll
  const Way& w = kWay[how];
  float place[kBoxModes];
  for (int m = 0; m < kBoxModes; ++m) {
    const double wide = w.wide > 0 ? 1 / (1 + std::pow(m / w.wide, 2)) : 1, bright = 1 + w.bright * (m / double(kBoxModes - 1) - 0.3);
    place[m] = float(wide * bright * (1 + 0.25 * tapRng_.sym()));
  }
  double at = 0;
  for (int k = 0; k < w.n; ++k) {
    Finger& q = fing_[fingNext_];
    fingNext_ = (fingNext_ + 1) % 8;
    q.t = 0;
    q.at = at;
    q.len = w.len * std::pow(strength, -0.2) * (1 + 0.15 * tapRng_.sym());
    q.force = w.force * strength * (w.n == 3 && k != 1 ? 0.7 : 1.0) * (1 + 0.1 * tapRng_.sym()) / (w.n == 2 ? 1.4 : 1.0);
    q.skin = float(w.skin);
    q.bone = float(w.bone);
    for (int m = 0; m < kBoxModes; ++m) q.place[m] = place[m] * float(1 + 0.1 * tapRng_.sym());
    at += w.gap * (0.6 + 0.8 * tapRng_.unit());
  }
  if (w.mute > 0) {  // (from when it lands to when it lifts)
    muteLeft_ = int((w.len + w.mute * (1 + 0.3 * tapRng_.sym())) * fs_);
    mute_ = float(std::exp(-6.9078 / (w.muteT60 * fs_)));
  }
}

float BandPerson::tap() {
  const double dt = 1 / fs_;
  float in[kBoxModes] = {}, out = 0;
  for (Finger& q : fing_) {
    if (q.t > 1) continue;
    const double u = (q.t - q.at) / q.len;
    if (u >= 0 && u < 1) {
      const float f = float(q.force * 0.5 * (1 - std::cos(2 * M_PI * u)) * dt / q.len);
      for (int k = 0; k < kBoxModes; ++k) in[k] += f * q.place[k];
    }
    if (q.t <= q.at && q.t + dt > q.at) { skin_ += float(q.force) * q.skin; bone_ += float(q.force) * q.bone; }
    q.t += dt;
    if (u >= 1) q.t = 2;
  }
  for (int k = 0; k < kBoxModes; ++k) {
    const float re = bre_[k] + in[k];
    bre_[k] = bc_[k] * re - bs_[k] * bim_[k];
    bim_[k] = bs_[k] * re + bc_[k] * bim_[k];
    out += bshare_[k] * bim_[k];
  }
  if (muteLeft_ > 0) {
    --muteLeft_;
    for (int k = 0; k < kBoxModes; ++k) { bre_[k] *= mute_; bim_[k] *= mute_; }
  }
  if (bone_ > 1e-7f) {  // (the knuckles' click: noise, 2.5 .. 8 kHz, gone in 1 ms)
    static const float a = float(1 - std::exp(-2 * M_PI * 8000 / 48000.0)), b = float(1 - std::exp(-2 * M_PI * 2500 / 48000.0));
    const float w = bone_ * tapRng_.uniform();
    bone_ *= float(std::exp(-1 / (0.0007 * fs_)));
    boneLp_ += a * (w - boneLp_);
    boneHp_ += b * (boneLp_ - boneHp_);
    out += 0.3f * (boneLp_ - boneHp_);
  }
  if (skin_ > 1e-7f) {  // (the skin on the varnish: noise, 1.2 .. 4.5 kHz, gone in 4 ms)
    static const float a = float(1 - std::exp(-2 * M_PI * 4500 / 48000.0)), b = float(1 - std::exp(-2 * M_PI * 1200 / 48000.0));
    const float w = skin_ * tapRng_.uniform();
    skin_ *= float(std::exp(-1 / (0.0015 * fs_)));
    skinLp_ += a * (w - skinLp_);
    skinHp_ += b * (skinLp_ - skinHp_);
    out += 0.25f * (skinLp_ - skinHp_);
  }
  return out;
}

float BandPerson::shout() {
  if (vt_ >= len_ + 0.08) return 0;
  constexpr int kCtl = 32;
  if (ctl_++ % kCtl == 0) {
    const double t = vt_;
    double f0 = 1, vowel = 2, lung = 1, wh = 0, breath = 0.12;
    auto ramp = [](double x, double a, double b) { return std::clamp((x - a) / (b - a), 0.0, 1.0); };
    auto sm = [&](double x, double a, double b) { const double u = ramp(x, a, b); return u * u * (3 - 2 * u); };
    v_.setConstriction(1.0, 0);
    switch (kind_) {
      case LifeEvent::kHey:  // h, then e closing to i; up quickly, then falling
        wh = 1 - ramp(t, 0.035, 0.06);
        f0 = 1.0 + 0.32 * sm(t, 0.04, 0.13) - 0.45 * sm(t, 0.15, 0.36);
        vowel = 3 + sm(t, 0.17, 0.32);
        break;
      case LifeEvent::kHup:  // h, a short dark a, the lips shut
        wh = 1 - ramp(t, 0.03, 0.05);
        f0 = 1.15 - 0.3 * sm(t, 0.05, 0.2);
        vowel = 1.7;
        if (t > 0.18) v_.setConstriction(1.0, 0.002);
        break;
      case LifeEvent::kYeeHaw:  // yee, up into the head voice; haw, down from it
        if (t < 0.36) {
          vowel = 4 - 0.25 * (1 - sm(t, 0, 0.05));
          f0 = 1.0 + 0.95 * sm(t, 0.02, 0.30);
        } else {
          wh = t < 0.46 ? 1 - ramp(t, 0.425, 0.46) : 0;
          vowel = 2 - 0.5 * sm(t, 0.5, 0.95);
          f0 = 1.9 - 0.95 * sm(t, 0.50, 0.98);
        }
        if (t >= 0.33 && t < 0.45) lung = 0.55;
        break;
      default:  // a whoop: u to o, high and over
        wh = 1 - ramp(t, 0.02, 0.05);
        vowel = 0.4 + 0.8 * sm(t, 0.1, 0.4);
        f0 = 1.2 + 1.3 * sm(t, 0.05, 0.25) - 1.0 * sm(t, 0.33, 0.6);
        break;
    }
    lung *= ramp(t, 0.0, 0.025) * (1 - ramp(t, len_ - 0.11, len_));
    v_.setWhisper(wh);
    v_.control(f_ * wob_ * f0 * (kind_ == LifeEvent::kWhoop || kind_ == LifeEvent::kYeeHaw ? 1.1 : 1.0), vowel, lung * lung_, breath + 0.25 * wh, 0, 5, note_, kCtl / fs_);
  }
  vt_ += 1 / fs_;
  return float(v_.sample() * gain_);
}

void BandPerson::render(float* out, int n) {
  static const float kStomp = float(1.15 * std::pow(10.0, knob("PJ_BAND_STOMP", 0) / 20)), kShout = float(4e-3 * 7.1 * std::pow(10.0, knob("PJ_BAND_SHOUT", 0) / 20));
  static const float kWords = float(0.9 * std::pow(10.0, knob("PJ_BAND_WORDS", 0) / 20)), kClap = float(0.63 * std::pow(10.0, knob("PJ_BAND_CLAP", 0) / 20));
  static const float kTapGain = float(0.25 * std::pow(10.0, knob("PJ_BAND_TAP", 0) / 20));
  for (int i = 0; i < n; ++i) {
    while (next_ < ev_.size() && ev_[next_].t <= t_) {
      const LifeEvent& e = ev_[next_++];
      if (e.kind == LifeEvent::kStomp) startStomp(e.strength);
      else if (e.kind == LifeEvent::kClap) { if (hands_) hands_->clap(1.7 * std::clamp(e.strength, 0.2, 1.6)); }
      else if (e.kind == LifeEvent::kTap) { setBox(e.box); startTap(e.strength, e.stroke); }
      else if (e.kind == LifeEvent::kWord) { if (!say_) say_ = e.said, sayAt_ = 0; }
      else if (vt_ >= len_ + 0.08) startShout(e.kind, e.strength);
    }
    out[i] = kStomp * stomp() + kShout * shout();
    if (box_ >= 0) out[i] += kTapGain * tap();
    if (say_) {
      out[i] += kWords * say_->x[sayAt_++];
      if (sayAt_ >= say_->x.size()) say_.reset();
    }
    if (hands_) {
      float c = 0;
      hands_->process(&c, 1);
      out[i] += kClap * c;
    }
    t_ += 1 / fs_;
  }
}

}  // namespace pajupilli
