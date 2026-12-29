#include "tuneup.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>

#include "analysis.h"
#include "bassinst.h"
#include "calibrate.h"
#include "instrument.h"
#include "parallel.h"
#include "rng.h"
#include "room.h"
#include "vmath.h"
#include "voice.h"

namespace pajupilli {

namespace {

constexpr int kRate = 48000;

struct Seat { const char* inst; const char* family; int count; double x0, x1; int row; };
// The European layout with the basses at the right (OrchestraConfiguration.md): the woodwinds in the middle, the horns behind
// them at the left, the trumpets, trombones and tuba at the right.
const Seat kSeats[] = {
    {"violin", "strings", 8, -7.0, -3.0, 0},     {"violin", "strings", 7, -3.6, -0.6, 0},
    {"viola", "strings", 5, -0.2, 2.2, 0},       {"cello", "strings", 5, 2.4, 5.2, 0},
    {"contrabass", "strings", 4, 5.4, 7.4, 0},
    {"oboe", "woodwinds", 2, 0.5, 1.3, 1},       {"english-horn", "woodwinds", 1, 2.1, 2.1, 1},
    {"flute", "woodwinds", 2, -1.3, -0.5, 1},    {"piccolo", "woodwinds", 1, -2.1, -2.1, 1},
    {"clarinet", "woodwinds", 2, -1.5, -0.7, 1},  // (no bass clarinet: the model's A2 and A3 are 29 and 37 c sharp, 2026-12-28)
    {"bassoon", "woodwinds", 2, 0.7, 1.5, 1},    {"contrabassoon", "woodwinds", 1, 2.4, 2.4, 1},
    {"double-horn", "brass", 4, -5.0, -2.6, 2},  {"trumpet", "brass", 2, 0.6, 1.4, 2},
    {"trombone", "brass", 3, 2.4, 4.0, 2},       {"tuba", "brass", 1, 5.0, 5.0, 2},
};

// What a wind tries: its A, and the notes it checks it by (0: none more).
struct WindKeys { const char* inst; int a; int check[3]; int vel; };
const WindKeys kWinds[] = {
    {"oboe", 69, {62, 74, 0}, 52},          {"english-horn", 57, {62, 0, 0}, 50}, {"flute", 69, {74, 81, 62}, 56},
    {"piccolo", 81, {86, 0, 0}, 40},        {"clarinet", 69, {65, 58, 0}, 50},
    {"bassoon", 57, {50, 45, 53}, 52},      {"contrabassoon", 33, {38, 0, 0}, 52}, {"double-horn", 57, {53, 58, 0}, 48},
    {"trumpet", 69, {70, 65, 0}, 44},       {"trombone", 57, {58, 53, 0}, 46},    {"tuba", 45, {46, 41, 0}, 48},
};
const WindKeys* windKeys(const char* inst) {
  for (const WindKeys& w : kWinds)
    if (!std::strcmp(w.inst, inst)) return &w;
  return nullptr;
}

struct Strings4 { const char* inst; int open[4]; int a; int vel; };
const Strings4 kOpen[] = {{"violin", {55, 62, 69, 76}, 2, 42}, {"viola", {48, 55, 62, 69}, 3, 44},
                          {"cello", {36, 43, 50, 57}, 3, 44},  {"contrabass", {28, 33, 38, 43}, 1, 46}};
const Strings4* openStrings(const char* inst) {
  for (const Strings4& o : kOpen)
    if (!std::strcmp(o.inst, inst)) return &o;
  return nullptr;
}

struct Draw {
  Rng rng;
  explicit Draw(uint64_t s) : rng(s) {}
  double unit() { return rng.unit(); }
  double in(double a, double b) { return a + (b - a) * rng.unit(); }
  double normal() { return std::sqrt(-2 * std::log(1 - rng.unit())) * std::cos(2 * M_PI * rng.unit()); }
  double error(double sd) { return std::clamp(normal(), -3.0, 3.0) * sd; }
};

class Planner {
 public:
  explicit Planner(const TuneupSpec& s) : spec_(s) {}
  TuneupPlan plan() {
    seat();
    const double end = spec_.secs;
    if (spec_.way) spread(0.4, end);
    else if (spec_.together) {
      wave("woodwinds", 2.4, end - 1.0, 1.4);
      wave("brass", 3.4, end - 1.0, 1.6);
      bows(2.8, end);
      oboe(0.6, std::clamp(taken_ - 0.6, std::min(end * 0.55, 7.0), 10.0));  // (under them until the strings have their A)
    } else {
      // Shares of the time: the oboe alone and the woodwinds, the brass, the strings (a family left out gives its to the others).
      const double w = spec_.woodwinds ? 0.27 : 0, b = spec_.brass ? 0.20 : 0, s = spec_.strings ? 0.53 : 0, sum = std::max(0.1, w + b + s);
      double t = 0.8;
      const double all = end - t;
      if (w > 0) { const double l = all * w / sum; oboe(t, std::min(l * 0.8, 6.0)); wave("woodwinds", t + 2.6, t + l, 1.6); t += l; }
      if (b > 0) { const double l = all * b / sum; oboe(t, std::min(l * 0.6, 4.5)); wave("brass", t + 1.7, t + l, 1.4); t += l; }
      if (s > 0) {
        bows(t + 1.8, end);
        oboe(t, std::clamp(taken_ - t, 5.5, 10.0));  // (the strings take their A from it: held until they all have it)
        for (size_t i = 0; i < p_.players.size(); ++i)  // (some of the winds once more, softly, under the strings)
          if (int(i) != oboe_ && windKeys(p_.players[i].inst) && Draw(streamSeed(Stream::kTuneupStir, spec_.seed & 0xffff, i)).unit() < spec_.stir)
            again(int(i), t + 6, end - 3);
      }
    }
    std::stable_sort(p_.notes.begin(), p_.notes.end(), [](const TuneupNote& a, const TuneupNote& b) { return a.t < b.t; });
    double last = 0;
    for (const TuneupNote& n : p_.notes) last = std::max(last, n.t + n.len);
    p_.secs = last + 2.5;
    return p_;
  }

 private:
  void seat() {
    for (const Seat& s : kSeats) {
      const bool bow = s.row == 0, wood = s.row == 1;
      if (spec_.way ? !bow && std::strcmp(s.inst, "flute") : bow ? !spec_.strings : wood ? !spec_.woodwinds && std::strcmp(s.inst, "oboe") : !spec_.brass) continue;
      int n = bow ? std::max(1, int(std::lround(s.count * spec_.size))) : s.count;
      if (wood && (spec_.way || !spec_.woodwinds)) n = 1;
      for (int k = 0; k < n; ++k) {
        if (!std::strcmp(s.inst, spec_.way ? "flute" : "oboe") && oboe_ < 0) oboe_ = int(p_.players.size());
        p_.players.push_back({s.inst, s.family, n > 1 ? s.x0 + (s.x1 - s.x0) * k / (n - 1) : 0.5 * (s.x0 + s.x1), s.row});
      }
    }
    err_.resize(p_.players.size());
    for (size_t i = 0; i < p_.players.size(); ++i) {
      Draw d(streamSeed(Stream::kTuneupError, spec_.seed & 0xffff, i));
      const Strings4* o = openStrings(p_.players[i].inst);
      const bool tuba = !std::strcmp(p_.players[i].inst, "tuba");  // (its lips, asked for more than ~10 c, swing 30 c past it)
      for (int s = 0; s < 4; ++s) err_[i].c[s] = spec_.detune * d.error(!o ? (tuba ? 3 : 9) : s == o->a ? 8 : 12);
    }
    if (oboe_ >= 0) err_[size_t(oboe_)].c[0] = 0;
  }

  // Its error e turned towards the pitch while a note sounds: what is left, and the move written into the note.
  void turn(Draw& d, TuneupNote& n, double& e) {
    n.cents = e;
    // (small enough to be content with: left; else after having listened, most of the way, at times past it)
    if (std::fabs(e) > 1.5 && n.len > 1.0) {
      n.turn = d.in(0.45, 0.9);
      n.glide = std::min(d.in(0.5, 1.1), n.len - n.turn);
      e = e * d.in(-0.25, 0.2) + spec_.detune * 0.6 * d.normal();
    }
    n.to = e;
  }

  void oboe(double t, double len) {
    TuneupNote n{oboe_, t, len, 69, 60};
    p_.notes.push_back(n);
  }

  void wave(const char* family, double t0, double t1, double spread) {
    for (size_t i = 0; i < p_.players.size(); ++i) {
      if (int(i) == oboe_ || std::strcmp(p_.players[i].family, family)) continue;
      const WindKeys* w = windKeys(p_.players[i].inst);
      if (!w) continue;
      Draw d(streamSeed(Stream::kTuneupPlayer, spec_.seed & 0xffff, i, unsigned(p_.players[i].row)));
      double t = t0 + spread * std::pow(d.unit(), 1.3), &e = err_[i].c[0];
      const double stop = t1 - d.in(0.0, 0.3) * (t1 - t0);
      for (int k = 0; t < stop - 0.8; ++k) {
        TuneupNote n{int(i), t, std::min(d.in(1.6, 3.4), std::max(0.8, t1 - t)), w->a, w->vel + int(d.in(-5, 5))};
        turn(d, n, e);
        p_.notes.push_back(n);
        t += n.len;
        const bool content = std::fabs(e) < 2.5;
        // (in tune: two times of three another note to try it by, slurred or after the breath, and the A again)
        if (content && w->check[0] && d.unit() < 0.67 && t + 1.4 < t1) {
          int c = 0;
          while (c < 3 && w->check[c]) ++c;
          TuneupNote q{int(i), t + d.in(0.05, 0.25), d.in(0.7, 1.3), w->check[std::min(c - 1, int(d.unit() * c))], w->vel - 6};
          q.cents = q.to = e;
          p_.notes.push_back(q);
          t = q.t + q.len;
        }
        if (content && d.unit() < 0.6) break;
        t += d.in(0.35, 1.1);  // (a breath, the ear on the others)
      }
    }
  }

  // Widening: the A alone (a flute, the purest that holds it), then the strings round it, further and further out on both sides, in
  // the fifths and octaves of their open strings and natural harmonics, to E1 and E7. Narrowing is that process the other way
  // round (planned so, not played backwards): the outermost leave first, until the A is alone. A player takes at each bow what
  // lies within the reach of that moment, near its edge rather than inside; fewer play when it is narrow.
  void spread(double t0, double t1) {
    static constexpr double kReach = 41, kStill = 0.14, kFull = 0.16;  // semitones; shares of the time: the A alone, all of them
    auto open = [&](double t) {
      const double u = (t - t0) / (t1 - t0);
      return std::clamp(((spec_.way > 0 ? u : 1 - u) - kStill) / (1 - kStill - kFull), 0.0, 1.0);
    };
    Draw f(streamSeed(Stream::kTuneupPlayer, spec_.seed & 0xffff, unsigned(oboe_), 3));
    for (double t = t0; t < t1 - 0.5;) {  // (breath after breath)
      TuneupNote n{oboe_, t, std::min(f.in(3.2, 4.6), t1 - t), 69, 50};
      if (t1 - t - n.len < 1.5) n.len = t1 - t;
      p_.notes.push_back(n);
      t += n.len + 0.25;
    }
    const double pace = std::clamp((t1 - t0) / 14, 0.6, 1.0);
    for (size_t i = 0; i < p_.players.size(); ++i) {
      const Strings4* o = openStrings(p_.players[i].inst);
      if (!o) continue;
      Draw d(streamSeed(Stream::kTuneupPlayer, spec_.seed & 0xffff, i, 3));
      const double shy = 0.9 * d.unit();  // (from which width on it plays)
      for (double t = t0 + 1.5 * pace * d.unit(); t < t1 - 0.9;) {
        const double len = std::min(pace * d.in(1.5, 2.8), t1 - t), w = spec_.way > 0 ? open(t) : open(t + len);
        struct Choice { int s, harmonic; double weight; };
        std::vector<Choice> may;
        double all = 0;
        for (int s = 0; w > 0 && w >= shy && s < 4; ++s)
          for (int h : {0, 2, 3, 4}) {
            const double out = std::fabs(o->open[s] + (h == 2 ? 12 : h == 3 ? 19 : h == 4 ? 24 : 0) - 69.0);
            if (out > kReach * w + 0.5) continue;
            const double k = std::exp(-(kReach * w - out) / 9) * (h ? 0.6 : 1);
            may.push_back({s, h, k}), all += k;
          }
        if (may.empty()) { t += 0.3 * pace; continue; }
        double u = d.unit() * all;
        size_t k = 0;
        while (k + 1 < may.size() && (u -= may[k].weight) > 0) ++k;
        const Choice c = may[k];
        double* e = err_[i].c;
        TuneupNote n = bowed(int(i), *o, d, c.s, t, len);
        n.harmonic = c.harmonic;
        n.key += c.harmonic == 2 ? 12 : c.harmonic == 3 ? 19 : c.harmonic == 4 ? 24 : 0;
        if (c.harmonic > 2) n.vel += o->open[0] == 28 ? 26 : 12;
        turn(d, n, e[c.s]);
        p_.notes.push_back(n);
        // (an open string: now and then its neighbour comes under the bow, the one nearer to the A)
        const int s2 = o->open[c.s] < 69 ? c.s + 1 : c.s - 1;
        if (!c.harmonic && o->open[0] != 28 && s2 >= 0 && s2 < 4 && std::abs(o->open[s2] - 69) <= std::abs(o->open[c.s] - 69) && len > 1.2 && d.unit() < 0.5) {
          TuneupNote b = bowed(int(i), *o, d, s2, t + 0.25, len - 0.25);
          b.vel = n.vel, b.join = true, b.cents = b.to = e[s2];
          p_.notes.push_back(b);
        }
        t += len + pace * d.in(0.05, 0.5);
      }
    }
  }

  void again(int i, double t0, double t1) {
    const WindKeys* w = windKeys(p_.players[size_t(i)].inst);
    Draw d(streamSeed(Stream::kTuneupAgain, spec_.seed & 0xffff, unsigned(i)));
    if (t1 - t0 < 3) return;
    double t = d.in(t0, t1 - 2);
    const double e = err_[size_t(i)].c[0];
    for (int k = 0, m = 1 + int(d.unit() * 3); k < m && t < t1; ++k) {
      TuneupNote n{i, t, d.in(0.5, 1.5), k && w->check[0] ? w->check[0] : w->a, std::max(24, w->vel - 14)};
      n.cents = n.to = e;
      p_.notes.push_back(n);
      t += n.len + d.in(0.05, 0.4);
    }
  }

  void bows(double t0, double t1) {
    if (!spec_.strings) return;
    int leader = -1;
    for (size_t i = 0; i < p_.players.size(); ++i) {
      const Strings4* o = openStrings(p_.players[i].inst);
      if (!o) continue;
      Draw d(streamSeed(Stream::kTuneupPlayer, spec_.seed & 0xffff, i, 0));
      const bool low = o->open[0] < 48;
      double t = t0 + (leader < 0 ? 0 : low ? d.in(0.7, 1.7) : d.in(1.4, 2.8));
      leader = leader < 0 ? int(i) : leader;
      const double stop = t1 - 0.25 * (t1 - t0) * std::pow(d.unit(), 1.5);  // (most of them near the end: it thins out)
      if (o->open[0] == 28) bass(int(i), *o, d, t, stop);
      else if (leader == int(i)) give(int(i), *o, d, t, std::min(t0 + 6.2, t0 + 0.45 * (t1 - t0)), stop);
      else fifths(int(i), *o, d, t, stop);
    }
  }

  TuneupNote bowed(int i, const Strings4& o, Draw& d, int s, double t, double len) {
    TuneupNote n{i, t, len, o.open[s], o.vel + int(d.in(-6, 5))};
    n.string = s;
    return n;
  }

  // The concertmaster: the A taken from the oboe and held for the section, bow after bow, until the others have it; then as they.
  void give(int i, const Strings4& o, Draw& d, double t, double until, double stop) {
    double& e = err_[size_t(i)].c[o.a];
    while (t < until - 1) {
      TuneupNote n = bowed(i, o, d, o.a, t, std::min(d.in(2.4, 3.2), std::max(1.2, until - t)));
      turn(d, n, e);
      p_.notes.push_back(n);
      t += n.len + d.in(0.05, 0.15);
    }
    fifths(i, o, d, t, stop, true);
  }

  // The A alone, then pairs: the tuned string goes on and the next one comes under the bow.
  void fifths(int i, const Strings4& o, Draw& d, double t, double stop, bool has = false) {
    double* e = err_[size_t(i)].c;
    for (int k = has; k < 3 && (k == 0 || std::fabs(e[o.a]) > 2.5) && t < stop - 1; ++k) {
      TuneupNote n = bowed(i, o, d, o.a, t, std::min(d.in(1.8, 3.2), stop - t));
      turn(d, n, e[o.a]);
      p_.notes.push_back(n);
      t += n.len + d.in(0.05, 0.5);
    }
    taken_ = std::max(taken_, t);
    // (down from the A, the violin's E last or straight after the A)
    std::vector<int> order;
    for (int s = o.a - 1; s >= 0; --s) order.push_back(s);
    if (o.a < 3) order.insert(d.unit() < 0.35 ? order.begin() : order.end(), o.a + 1);
    for (int round = 0; t < stop - 1.5 && round < 4; ++round)
      for (int s : order) {
        const int from = s < o.a ? s + 1 : s - 1;  // (its tuned neighbour)
        for (int k = 0; k < 3 && t < stop - 1.2; ++k) {
          const double len = std::min(d.in(1.7, 3.3), stop - t), lead = d.in(0.15, 0.5);
          TuneupNote a = bowed(i, o, d, from, t, len), b = bowed(i, o, d, s, t + lead, len - lead);
          a.cents = a.to = e[from];
          b.join = true;
          b.vel = a.vel;
          turn(d, b, e[s]);
          p_.notes.push_back(a), p_.notes.push_back(b);
          t += len + d.in(0.05, 0.6);
          if (std::fabs(e[s]) < 2.5) break;
        }
        if (round && d.unit() < 0.4) break;
      }
  }

  // A double bass by its natural harmonics: the A string's octave with the oboe, then the same pitch on two strings, the
  // lower one's fourth harmonic and the upper one's third; now and then the open string itself.
  void bass(int i, const Strings4& o, Draw& d, double t, double stop) {
    double* e = err_[size_t(i)].c;
    auto play = [&](int s, int harmonic, double len, bool tune) {
      if (t > stop - 0.8) return;
      TuneupNote n = bowed(i, o, d, s, t, std::min(len, stop - t));
      n.harmonic = harmonic;
      if (harmonic > 2) n.vel += 26;  // (the higher ones answer a faster bow)
      n.key += harmonic == 2 ? 12 : harmonic == 3 ? 19 : harmonic == 4 ? 24 : 0;
      if (tune) turn(d, n, e[s]);
      else n.cents = n.to = e[s];
      p_.notes.push_back(n);
      t += n.len + d.in(0.1, 0.5);
    };
    play(1, 2, d.in(1.8, 3.0), true);
    if (std::fabs(e[1]) > 2.5) play(1, 2, d.in(1.5, 2.5), true);
    for (int round = 0; t < stop - 1.5 && round < 3; ++round) {
      if (d.unit() < 0.5) play(1, 0, d.in(1.2, 2.2), false);
      play(1, 4, d.in(0.9, 1.6), false), play(2, 3, d.in(1.4, 2.4), true);
      play(2, 4, d.in(0.9, 1.6), false), play(3, 3, d.in(1.4, 2.4), true);
      play(1, 3, d.in(0.9, 1.6), false), play(0, 4, d.in(1.4, 2.4), true);
      if (d.unit() < 0.6) play(0, 0, d.in(1.2, 2.2), false);
    }
  }

  struct Errors { double c[4] = {}; };  // (cents: a string each; a wind's the first)
  const TuneupSpec& spec_;
  TuneupPlan p_;
  std::vector<Errors> err_;
  int oboe_ = -1;
  double taken_ = 0;  // (when the last string player has the A)
};

// The balance, dB: a tuning orchestra is its strings and woodwinds, the low brass and the basses under them.
double balance(const char* inst) {
  struct { const char* inst; double db; } const kDb[] = {{"violin", 4}, {"viola", 1}, {"contrabass", -4}, {"trombone", -6}, {"double-horn", -3},
                                                         {"tuba", -3}, {"contrabassoon", -3}, {"bassoon", -2}, {"flute", 2}, {"english-horn", 1}};
  for (const auto& k : kDb)
    if (!std::strcmp(k.inst, inst)) return k.db;
  return 0;
}

// One player at work: its model, its notes, its sound as the room takes it.
struct Playing {
  std::unique_ptr<Voice> v;
  BowPlayer* bow = nullptr;
  std::vector<const TuneupNote*> notes;
  size_t next = 0;
  std::vector<const TuneupNote*> held;
  double from = 0, until = 0, lastOff = -1e9;
  double vg = 1, vgTo = 1, mix = 1;
  float outK = 1, listen = 1;
  int parts = 0;
  double top = 0, topAt = 0, sum = 0;  // (its loudest sample at the microphones' balance and when, its power: PJ_TUNEUP_LOG)
  std::vector<float> main, dip;  // (a chunk of it; the parts one after another)
  const TuneupNote* tuned = nullptr;
};

double centsAt(const TuneupNote& n, double t) {
  const double u = n.glide > 0 ? std::clamp((t - n.t - n.turn) / n.glide, 0.0, 1.0) : t > n.t + n.turn ? 1.0 : 0.0;
  return n.cents + (n.to - n.cents) * u * u * (3 - 2 * u);
}

// A bowed string's peg for a note: by ear, so a harmonic, which the string's stiffness and the bow make sharp of the open
// string's own multiple (measured on the double bass, the 2nd to the 4th: 10 .. 13 c), is brought down by as much.
double pegFor(const TuneupNote& n, double t) { return centsAt(n, t) - (n.harmonic ? 11 : 0); }

void control(Playing& p, double now) {
  for (size_t k = 0; k < p.held.size();)
    if (now >= p.held[k]->t + p.held[k]->len) {
      p.v->player().noteOff(p.held[k]->key);
      p.held.erase(p.held.begin() + long(k));
      p.lastOff = now;
    } else ++k;
  for (; p.next < p.notes.size() && p.notes[p.next]->t <= now; ++p.next) {
    const TuneupNote* n = p.notes[p.next];
    const Instrument& in = p.v->instrument();
    if (p.bow) {
      p.bow->setFlageolet(n->harmonic ? n->string : -1, std::max(2, n->harmonic));
      p.bow->planNext(n->string, n->join && !p.held.empty());
    }
    int vel = n->vel;
    const bool silent = p.held.empty() && !p.v->player().busy() && now - p.lastOff > 1.0;
    if (velocityAsGain(in)) p.vgTo = p.mix * fastPow(10.0, velocityGainDb(in, vel, n->key) / 20);
    else vel = velocityRemap(in, vel, n->key), p.vgTo = p.mix;
    if (silent) p.vg = p.vgTo;
    p.v->player().noteOn(n->key, vel);
    if (silent) p.v->model().startFresh();
    p.held.push_back(n);
    p.tuned = n;
    if (p.bow) p.bow->model().bass().setPeg(n->string, pegFor(*n, now));
  }
  if (p.bow) {
    for (const TuneupNote* n : p.held) p.bow->model().bass().setPeg(n->string, pegFor(*n, now));
  } else if (p.tuned) {
    p.v->player().setTuning(centsAt(*p.tuned, now));
  }
}

// The player made ready.
void ready(Playing& p, const Instrument& in, const Calibration& cal, const Cue& cue, const std::string& room, int i) {
  p.v.reset(new Voice(in));
  p.v->model().playedIn(room.c_str());
  p.v->seed(unsigned(i));
  p.v->player().setCalibration(cal);
  p.bow = dynamic_cast<BowPlayer*>(&p.v->player());
  if (p.bow) p.bow->vary(unsigned(i) + 1);
  p.v->player().direct(cue);
  p.next = 0, p.held.clear(), p.tuned = nullptr, p.lastOff = -1e9;
  p.mix = p.vg = p.vgTo = fastPow(10.0, balance(in.name) / 20);
}

}  // namespace

TuneupPlan planTuneup(const TuneupSpec& spec) { return Planner(spec).plan(); }

std::vector<float> renderTuneup(const TuneupPlan& plan, const TuneupSpec& spec) {
  const int np = int(plan.players.size()), total = int(plan.secs * kRate);
  std::map<std::string, std::unique_ptr<Calibration>> cals;
  std::vector<Playing> ps(static_cast<size_t>(np));
  Cue cue{};  // (as written, no vibrato, the bow towards the fingerboard)
  cue.v[kCueOnly] = cue.v[kCueLength] = cue.v[kCueVibRate] = 1;
  cue.v[kCueLevel] = cue.v[kCueLevelEnd] = 0.5f;
  static const double kTasto = knob("PJ_TUNEUP_TASTO", 1.3);
  cue.v[kCueColour] = float(-kTasto);
  static const int kOnly = int(knob("PJ_TUNEUP_ONLY", -1));  // (one player alone, by its number in the plan: tests)
  for (int i = 0; i < np; ++i) {
    Playing& p = ps[size_t(i)];
    for (const TuneupNote& n : plan.notes)
      if (n.player == i && (kOnly < 0 || kOnly == i)) p.notes.push_back(&n);
    if (p.notes.empty()) { p.from = 1e9; continue; }
    const Instrument* in = findInstrument(plan.players[size_t(i)].inst);
    if (!in) { std::fprintf(stderr, "tuneup: no instrument '%s'\n", plan.players[size_t(i)].inst); return {}; }
    std::unique_ptr<Calibration>& cal = cals[in->name];
    if (!cal) {  // (only the keys it may be given here: the outer ones take minutes to learn)
      const WindKeys* w = windKeys(in->name);
      int lo = w ? w->a : -1, hi = lo;
      for (int k = 0; w && k < 3 && w->check[k]; ++k) lo = std::min(lo, w->check[k]), hi = std::max(hi, w->check[k]);
      cal.reset(new Calibration(calibrate(*in, 440, nullptr, lo, hi)));
    }
    ready(p, *in, *cal, cue, spec.room, i);
    if (spec.way && !std::strcmp(in->name, "flute")) p.mix = p.vg = p.vgTo = p.mix * fastPow(10.0, 9 / 20.0);  // (it is heard alone, beside all the others)
    p.listen = float(p.v->outputGain());
    p.outK = float(p.v->model().outScale());
    p.parts = p.v->dipoleAxes() ? std::min(int(Room::kDirParts), p.v->dipoleParts()) : 0;
    p.from = p.notes.front()->t - 0.1;
    for (const TuneupNote* n : p.notes) p.until = std::max(p.until, n->t + n->len);
    p.until += p.bow ? 4.0 : 1.0;  // (an open string rings on after the bow)
  }
  // (the machine is shared: three threads at most, PJ_TUNEUP_THREADS)
  TaskPool pool(std::max(1, int(knob("PJ_TUNEUP_THREADS", 3))));
  static const bool kLog = knob("PJ_TUNEUP_LOG", 0) > 0;
  // The rooms, one a row, each further from the microphones than the one before it.
  const RoomSpec* base = findRoom(spec.room);
  if (!base) { std::fprintf(stderr, "tuneup: no room '%s'\n", spec.room.c_str()); return {}; }
  const double back[3] = {0, 3, 5.5};
  std::unique_ptr<Room> rooms[3];
  std::vector<int> who[3];
  for (int i = 0; i < np; ++i) who[plan.players[size_t(i)].row].push_back(i);
  if (base->volume > 0)
    for (int r = 0; r < 3; ++r) {
      if (who[r].empty()) continue;
      RoomSpec rs = *base;
      rs.back += back[r];
      std::vector<double> x;
      for (int i : who[r]) x.push_back(plan.players[size_t(i)].x);
      rooms[r].reset(new Room(rs, x));
      for (size_t k = 0; k < who[r].size(); ++k)
        if (const Voice* q = ps[size_t(who[r][k])].v.get(); q && q->dipoleAxes()) rooms[r]->setAxes(int(k), q->dipoleAxes(), q->dipoleParts(), q->dipoleBeam());
    }
  constexpr int kB = Room::kBlock, kChunk = 256 * kB, kDP = Room::kDirParts;
  std::vector<float> left(size_t(total) + kChunk, 0.0f), right(left.size(), 0.0f), sink(size_t(kB) * size_t(np));
  for (int at = 0; at < total; at += kChunk) {
    pool.run(np, [&](int i) {
      Playing& p = ps[size_t(i)];
      p.main.assign(kChunk, 0.0f);
      p.dip.assign(size_t(p.parts) * kChunk, 0.0f);
      for (int j = 0; j < kChunk; j += kB) {
        const double now = double(at + j) / kRate;
        if (now < p.from || now > p.until) continue;
        control(p, now);
        p.v->player().outputGain(p.vg);
        p.v->player().blockStart();
        p.v->render(&p.main[size_t(j)], kB);
        p.vg += (1 - std::exp(-kB / double(kRate) / 0.02)) * (p.vgTo - p.vg);
        const float g = float(p.vg) / (p.listen * p.outK), gd = float(p.vg) / p.outK;
        for (int k = 0; k < kB; ++k) {
          float& y = p.main[size_t(j + k)];
          y *= g;
          const double a = std::fabs(double(y) * p.listen);
          if (a > p.top) p.top = a, p.topAt = now;
          p.sum += a * a;
        }
        for (int d = 0; d < p.parts; ++d)
          if (const float* q = p.v->dipole(kB, d))
            for (int k = 0; k < kB; ++k) p.dip[size_t(d * kChunk + j + k)] = q[k] * gd;
      }
    });
    for (int r = 0; r < 3; ++r) {
      const size_t n = who[r].size();
      if (!n) continue;
      if (!rooms[r]) {  // (dry)
        for (int i : who[r])
          for (int k = 0; k < kChunk; ++k) {
            const float y = ps[size_t(i)].main[size_t(k)] * ps[size_t(i)].listen;
            left[size_t(at + k)] += y, right[size_t(at + k)] += y;
          }
        continue;
      }
      std::vector<const float*> src(n), dip(n * kDP);
      std::vector<float*> ears(n);
      std::vector<float> gains(n);
      for (int j = 0; j < kChunk && at + j < total; j += kB) {
        for (size_t k = 0; k < n; ++k) {
          const Playing& p = ps[size_t(who[r][k])];
          src[k] = &p.main[size_t(j)], ears[k] = &sink[k * kB], gains[k] = p.listen;
          for (int d = 0; d < kDP; ++d) dip[k * kDP + size_t(d)] = d < p.parts ? &p.dip[size_t(d * kChunk + j)] : nullptr;
        }
        rooms[r]->setDipoles(dip.data());
        rooms[r]->process(src.data(), kB, ears.data(), &left[size_t(at + j)], &right[size_t(at + j)], gains.data());
      }
    }
  }
  for (int i = 0; kLog && i < np; ++i)
    if (const Playing& p = ps[size_t(i)]; !p.notes.empty())
      std::fprintf(stderr, "tuneup: player %d %s peak %.1f dB at %.2f s, mean %.1f dB\n", i, plan.players[size_t(i)].inst, 20 * std::log10(p.top + 1e-9), p.topAt,
                   10 * std::log10(p.sum / std::max(1.0, (p.until - p.from) * kRate) + 1e-18));
  // The level: the loudest 3 s at -20 dB, no peak over -3 dB.
  double loud = 1e-12, peak = 1e-9;
  const int win = std::min(total, 3 * kRate);
  double sum = 0;
  auto power = [&](int k) { return 0.5 * (double(left[size_t(k)]) * left[size_t(k)] + double(right[size_t(k)]) * right[size_t(k)]); };
  for (int k = 0; k < total; ++k) {
    sum += power(k) - (k >= win ? power(k - win) : 0.0);
    if (k >= win - 1) loud = std::max(loud, sum / win);
    peak = std::max({peak, std::fabs(double(left[size_t(k)])), std::fabs(double(right[size_t(k)]))});
  }
  const float g = float(std::min(0.1 / std::sqrt(loud), 0.7079 / peak));
  std::vector<float> out(size_t(total) * 2);
  for (int k = 0; k < total; ++k) {
    const float fade = float(std::min(1.0, (total - k) / (0.5 * kRate)));
    out[size_t(2 * k)] = g * fade * left[size_t(k)], out[size_t(2 * k + 1)] = g * fade * right[size_t(k)];
  }
  return out;
}

int tuneupMain(const std::string& words, const char* out, const char* planFile) {
  TuneupSpec s;
  for (size_t b = 0; b < words.size() && words != "-";) {
    size_t e = words.find(',', b);
    if (e == std::string::npos) e = words.size();
    const std::string w = words.substr(b, e - b), key = w.substr(0, w.find('=')), val = w.find('=') == std::string::npos ? "" : w.substr(w.find('=') + 1);
    b = e + 1;
    char* rest = nullptr;
    const double x = std::strtod(val.c_str(), &rest);
    const bool number = !val.empty() && !*rest && std::isfinite(x);
    if (key == "form" && (val == "ritual" || val == "together" || val == "widen" || val == "narrow")) s.together = val == "together", s.way = val == "widen" ? 1 : val == "narrow" ? -1 : 0;
    else if (key == "secs" && number && x >= 8 && x <= 300) s.secs = x;
    else if (key == "size" && number && x > 0 && x <= 2.5) s.size = x;
    else if (key == "stir" && number && x >= 0 && x <= 1) s.stir = x;
    else if (key == "detune" && number && x >= 0 && x <= 3) s.detune = x;
    else if (key == "seed" && number && x >= 0 && x < 65536) s.seed = unsigned(x);
    else if (key == "room" && findRoom(val)) s.room = val;
    else if (key == "players") {
      s.woodwinds = val.find("woodwinds") != std::string::npos, s.brass = val.find("brass") != std::string::npos, s.strings = val.find("strings") != std::string::npos;
      if (!s.woodwinds && !s.brass && !s.strings) { std::fprintf(stderr, "-tuneup: players=woodwinds+brass+strings, some of them\n"); return 1; }
    } else {
      std::fprintf(stderr, "-tuneup: not '%s'; form=ritual|together|widen|narrow, secs=8..300, size=..2.5, stir=0..1, detune=0..3, seed=N, players=woodwinds+brass+strings, room=NAME\n", w.c_str());
      return 1;
    }
  }
  const TuneupPlan p = planTuneup(s);
  if (planFile) {
    FILE* f = std::fopen(planFile, "w");
    if (!f) { std::fprintf(stderr, "cannot write %s\n", planFile); return 1; }
    std::fprintf(f, "start_s\tlength_s\tplayer\tinstrument\tfamily\tx_m\tkey\tvelocity\tcents\tcents_after\tturn_s\tglide_s\tstring\tharmonic\tdouble_stop\n");
    for (const TuneupNote& n : p.notes) {
      const TuneupPlayer& q = p.players[size_t(n.player)];
      std::fprintf(f, "%.3f\t%.3f\t%d\t%s\t%s\t%.2f\t%d\t%d\t%.1f\t%.1f\t%.2f\t%.2f\t%d\t%d\t%d\n", n.t, n.len, n.player, q.inst, q.family, q.x, n.key, n.vel, n.cents, n.to,
                   n.turn, n.glide, n.string, n.harmonic, int(n.join));
    }
    std::fclose(f);
  }
  std::fprintf(stderr, "tuneup: %d players, %d notes, %.1f s\n", int(p.players.size()), int(p.notes.size()), p.secs);
  if (!out) return planFile ? 0 : (std::fprintf(stderr, "-tuneup: -o FILE.wav\n"), 1);
  const std::vector<float> y = renderTuneup(p, s);
  if (y.empty()) return 1;
  if (!writeWav(out, y, kRate, 2)) { std::fprintf(stderr, "cannot write %s\n", out); return 1; }
  return 0;
}

}  // namespace pajupilli
