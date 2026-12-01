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
  else if (p >= 24 && p <= 28) *w = CallWord::kGuitar;
  else if (bassProgram(p)) *w = CallWord::kBass;
  else return false;
  return true;
}

}  // namespace

LifePlan planBandLife(const std::vector<LifeNote>& notes, const std::vector<double>& beatTimes, const std::vector<double>& bars, double from,
                      const FreePlan& free) {
  LifePlan plan;
  if (notes.empty() || beatTimes.size() < 16 || bars.size() < 10) return plan;
  const bool debug = knob("PJ_BAND_DEBUG", 0) > 0;
  const double endBeat = notes.back().beat;
  auto at = [&](double b) {
    const double x = std::clamp(b, 0.0, double(beatTimes.size() - 1));
    const std::size_t i = std::min(std::size_t(x), beatTimes.size() - 2);
    return beatTimes[i] + (x - double(i)) * (beatTimes[i + 1] - beatTimes[i]);
  };
  Rng rng(randomSeed(int(notes.size()), 4711));
  auto gauss = [&] { return (rng.sym() + rng.sym() + rng.sym()) / 1.7; };
  const double calls = knob("PJ_BAND_CALLS", 1), space = knob("PJ_BAND_SPACE", 6);
  // The tune's bars.
  std::size_t first = 0;
  while (first + 1 < bars.size() && bars[first + 1] <= from + 1e-6) ++first;
  const int nBars = int(bars.size()) - 1 - int(first);  // (the last one the bar of the last onset)
  if (nBars < 8) return plan;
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
    if (n.beat < from - 1e-6 || n.ch == 9 || bassProgram(n.program)) continue;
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
  // The feet.
  const double half = from + 0.45 * (endBeat - from);
  int stomps = 0;
  for (double b = phase; b <= endBeat + 1e-6; b += unit) {
    if (b < barAt(2)) continue;  // (the tune has begun)
    const bool f = free.on.empty() || free.at(b);
    const bool one = std::fabs(b - barAt(barOf(b))) < 0.1;
    plan.ev.push_back({at(b) + 0.003 + 0.0025 * gauss(), 1, LifeEvent::kStomp, (f ? 0.8 : 0.45) * (one ? 1.0 : 0.75) * (1 + 0.1 * gauss())});
    ++stomps;
    if (b > half && f && rng.unit() < 0.85) plan.ev.push_back({at(b) + 0.005 + 0.004 * gauss(), 0, LifeEvent::kStomp, 0.5 * (one ? 1.0 : 0.7) * (1 + 0.12 * gauss())});
  }
  for (std::size_t k = 1; k < solo.size(); ++k) {
    for (int w = 0; w < 4; ++w)
      if (w != 1) plan.ev.push_back({at(barAt(solo[k].from)) + 0.006 + 0.011 * gauss(), w, LifeEvent::kStomp, 0.5 * (1 + 0.15 * gauss())});
  }
  // The voices. A place at the end of a solo (or of an eight of one) that ends at bar e: the last bar's first beat, or a beat of the one before.
  int words = 0, unisons = 0;
  double voiceFree[4] = {-1e9, -1e9, -1e9, -1e9};
  double lastCall = -1e9, lastBegin = -1e9;
  std::uint64_t saying = 1;
  auto someone = [&](int notA, int notB) {
    for (;;) {
      const int w = int(4 * rng.unit()) & 3;
      if (w != notA && w != notB) return w;
    }
  };
  // Says a word with its last stress at this time, over by `until`; false if it cannot be.
  auto sayAt = [&](CallWord w, int who, double t, double notBefore, double until, double strength) {
    auto s = std::make_shared<SpokenCall>(speakCall(w, who, strength, randomSeed(int(saying++), int(notes.size()))));
    const double begin = t - s->beatAt, over = begin + double(s->x.size()) / 48000;
    if (begin < std::max(notBefore, voiceFree[who]) || over > until) return false;
    if (debug) std::fprintf(stderr, "    (%7.2f s  %d: \"%s\", the stress at %.2f, over %.2f s before the end of the solo)\n", begin, who, callWordText(w), t, until - over);
    LifeEvent e{begin, who, LifeEvent::kWord, strength};
    e.said = std::move(s);
    plan.ev.push_back(std::move(e));
    voiceFree[who] = over;
    lastCall = t;
    lastBegin = begin;
    ++words;
    return true;
  };
  // At the end of bar e (exclusive), the second-last bar first when `early`.
  auto callAtEnd = [&](CallWord w, int who, int e, int soloFrom, double strength, bool early, double before1 = 1e9) {
    const double until = std::min(before1, at(barAt(e)) - 0.04), notBefore = at(barAt(std::max(soloFrom + 2, e - 3)));
    const double lastBar = barAt(e - 1), before = barAt(e - 2);
    const int beats = std::max(1, int(std::lround(lastBar - before)));
    if (!early && sayAt(w, who, at(lastBar) + 0.012 * gauss(), notBefore, until, strength)) return true;
    const int j = int(beats * rng.unit()) % beats;  // (any beat of the second-last bar, else its first)
    if (sayAt(w, who, at(before + j) + 0.015 * gauss(), notBefore, until, strength)) return true;
    return sayAt(w, who, at(before) + 0.012 * gauss(), notBefore, until, strength);
  };
  auto together = [&](double beat, double loud) {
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
  bool yee = false;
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
    if (last && callAtEnd(CallWord::kLastTime, caller, s.to, s.from, 1.0, true)) {
      together(barAt(s.to - 1), 0.75);
    } else if (next.ch >= 0 && nameOf(program[next.ch], &name) && rng.unit() < 0.8 * calls && callAtEnd(name, caller, s.to, s.from, 0.95, false)) {
      // (and one glad of the one who played, in the second-last bar)
      const int other = someone(caller, now);
      const double nameAt = lastBegin;
      if (rng.unit() < 0.5 * calls) {
        const double v = at(barAt(s.to - 2)) + 0.02 * gauss();
        if (!yee && nextWho != other && nameAt - v > 0.7 && at(barAt(s.to)) - v > 1.15 && v > voiceFree[other]) {
          plan.ev.push_back({v, other, LifeEvent::kYeeHaw, 0.85});
          voiceFree[other] = v + 1.1;
          yee = true;
        } else {
          callAtEnd(CallWord::kYeah, other, s.to, s.from, 0.7, true, lastBegin);
        }
      }
    } else {
      together(barAt(s.to - 1), 0.8);
    }
  }
  // Home: the last eight of the tune (or its last four), called in the two bars before them.
  if (solo.size()) {
    const Solo& s = solo.back();
    for (int back : {8, 4}) {
      const int e = nBars - back;
      if (e - 2 < s.from + 4 || at(barAt(e - 1)) - lastCall < 0.7 * space) continue;
      if (callAtEnd(rng.unit() < 0.5 ? CallWord::kTakeItHome : CallWord::kBringItHome, someone(personOfCh(s.ch), -1), e, s.from, 1.0, true)) break;
    }
  }
  // The end: a whoop and a "hey" after the last note.
  const double tEnd = notes.back().t;
  plan.ev.push_back({tEnd + 0.40 + 0.05 * rng.unit(), 2, LifeEvent::kWhoop, 0.9});
  plan.ev.push_back({tEnd + 0.62 + 0.1 * rng.unit(), 0, LifeEvent::kYeeHaw, 0.8});
  // The hands: 2 and 4 (the beats the bass leaves), begun four bars into the solo that begins nearest the middle.
  int claps = 0;
  const double barLen = at(barAt(nBars / 2 + 1)) - at(barAt(nBars / 2));
  std::size_t from4 = 0;
  for (std::size_t k = 1; k < solo.size(); ++k)
    if (!from4 || std::fabs(solo[k].from - 0.5 * nBars) < std::fabs(solo[from4].from - 0.5 * nBars)) from4 = k;
  const int bars4 = std::lround(barAt(nBars / 2 + 1) - barAt(nBars / 2)) == 4;
  if (from4 && bars4) {
    const int begin = solo[from4].from + 4, stop = nBars - (barLen < 1.6 ? 4 : 2);
    static const int kJoin[4] = {2, 0, 4, 1};  // (bars later)
    double habit[4], own[4];
    for (int w = 0; w < 4; ++w) { habit[w] = 0.009 * gauss(); own[w] = 1 + 0.12 * gauss(); }
    // (the beats between the bass's, or by the bars when it walks)
    const double back = unit == 2 ? phase + 1 : from + 1;
    for (double b = back; b < barAt(stop) - 1e-6; b += 2) {
      const int bar = barOf(b);
      if (bar < begin || bar >= stop) continue;
      const bool f = free.on.empty() || free.at(b);
      for (int w = 0; w < 4; ++w) {
        if (bar < begin + kJoin[w] || rng.unit() < 0.03) continue;
        const double grow = std::min(1.0, 0.65 + 0.35 * (bar - begin - kJoin[w]) / 4.0);
        const double four = std::lround(b - barAt(bar)) == 3 ? 1.06 : 1.0;
        plan.ev.push_back({at(b) + 0.004 + habit[w] + 0.007 * gauss(), w, LifeEvent::kClap, own[w] * grow * four * (f ? 1.0 : 0.9) * (1 + 0.08 * gauss())});
        ++claps;
      }
    }
    if (debug) std::fprintf(stderr, "    (claps from bar %d, %.2f s, to bar %d, %.2f s)\n", begin + 1, at(barAt(begin)), stop, at(barAt(stop)));
  }
  std::stable_sort(plan.ev.begin(), plan.ev.end(), [](const LifeEvent& a, const LifeEvent& b) { return a.t < b.t; });
  char say[240];
  std::snprintf(say, sizeof say, "%d beats stamped, %zu solos; %d calls in words, %d \"hey\"s together, %sa whoop and a yee-haw at the end; %d claps", stomps, solo.size(), words, unisons,
                yee ? "a yee-haw, " : "", claps);
  plan.summary = say;
  return plan;
}

BandPerson::BandPerson(int who, const std::vector<LifeEvent>& ev, double fs, double t0) : who_(who), fs_(fs), t_(t0), rng_(randomSeed(who, 6101)) {
  for (const LifeEvent& e : ev)
    if (e.who == who && e.t >= t0) ev_.push_back(e);
  // The floor: boards on joists (src/pianoinst.cc's stage floor), each place its own.
  static const double kF[kModes] = {62, 88, 128, 212, 365, 640, 1180}, kT[kModes] = {0.22, 0.20, 0.16, 0.11, 0.08, 0.05, 0.035};
  for (int k = 0; k < kModes; ++k) {
    const double f = kF[k] * (1 + 0.06 * rng_.sym()), g = std::exp(-6.9078 / (kT[k] * fs_));
    c_[k] = float(g * std::cos(2 * M_PI * f / fs_));
    s_[k] = float(g * std::sin(2 * M_PI * f / fs_));
  }
  v_.init(fs_, unsigned(900 + who), 5 + who);
  // (0 the guitarist, 1 the bass player, 2 the banjo player, 3 the fiddler: a woman)
  static const double kPitch[4] = {205, 150, 235, 330}, kNote[4] = {47, 41, 50, 70};
  f_ = kPitch[who & 3];
  note_ = kNote[who & 3];
  for (const LifeEvent& e : ev_)
    if (e.kind == LifeEvent::kClap) {
      if (const Instrument* c = findInstrument("hand-clap")) hands_.reset(new ClapModel(*c, unsigned(randomSeed(who, 6203)), 1));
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
  static const float kWords = float(0.9 * std::pow(10.0, knob("PJ_BAND_WORDS", 0) / 20)), kClap = float(0.5 * std::pow(10.0, knob("PJ_BAND_CLAP", 0) / 20));
  for (int i = 0; i < n; ++i) {
    while (next_ < ev_.size() && ev_[next_].t <= t_) {
      const LifeEvent& e = ev_[next_++];
      if (e.kind == LifeEvent::kStomp) startStomp(e.strength);
      else if (e.kind == LifeEvent::kClap) { if (hands_) hands_->clap(1.7 * std::clamp(e.strength, 0.2, 1.6)); }
      else if (e.kind == LifeEvent::kWord) { if (!say_) say_ = e.said, sayAt_ = 0; }
      else if (vt_ >= len_ + 0.08) startShout(e.kind, e.strength);
    }
    out[i] = kStomp * stomp() + kShout * shout();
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
