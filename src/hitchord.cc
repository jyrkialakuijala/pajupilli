// The orchestra hit moving through chords: keys that make a chord are one orchestra's, not one tutti each. The players' notes
// come from src/hitvoicing.cc (the chord voiced by listening); here they get there: held, slurred into or struck again, each in
// tune with the chord's whole-number ratios, the timpani on the bass, the piano and harp rolling the chord; and at every change
// the piccolo, a flute doubling it an octave under, plays a quick solo over it. The owner, 2026-12-25 and 26: "the orchestra
// needs to be listening spectrally and matching harmonically", "a mix can be interesting", "faster and more flirty and
// chaotically fun, the highest note ... only 2x longer than the transitory notes".
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "ensemble.h"
#include "heard.h"
#include "hitvoicing.h"
#include "instrument.h"
#include "knob.h"
#include "rng.h"
#include "streams.h"

namespace pajupilli {

double noteLead(const Instrument& inst);
bool noteLeadsApplied();
extern const Instrument kOrchestraHit;

namespace {
bool bitOf(int set, int pc) { return (set >> (((pc % 12) + 12) % 12)) & 1; }

// The scale the solo runs along: the chord's own notes and what lies between them.
int scaleOf(const HitChord& c) {
  const auto in = [&](int iv) { return bitOf(c.pcs, c.root + iv); };
  int rel;
  if (in(3) && !in(4)) rel = in(6) && !in(7) ? 0b010101101101 : in(11) ? 0b101010101101 : 0b011010101101;  // locrian, melodic minor, dorian
  else if (in(10)) rel = 0b011010110101;                                                                    // mixolydian
  else rel = 0b101010110101;                                                                                // major
  // (an altered note of the chord takes its neighbour's place)
  for (int iv : {1, 3, 6, 8})
    if (in(iv) && !((rel >> iv) & 1)) rel = (rel & ~(1 << (iv + 1))) | 1 << iv;
  return (((rel << c.root) | (rel >> (12 - c.root))) & 0xfff) | c.pcs;
}

struct SoloNote { int pitch; double steps; bool cut, accent; int rest; };  // rest: steps of silence after it

// One solo, as a few bursts: up and over by the chord, the scale, chromatic, or all of it; the top only touched, then a wink.
class SoloLine {
 public:
  SoloLine(const HitChord& c, int lo, int hi) : c_(c), scale_(scaleOf(c)), lo_(lo), hi_(hi) {}
  std::vector<SoloNote> n;
  void put(int p, double steps = 1, bool cut = false, bool accent = false) {
    while (p > hi_) p -= 12;
    while (p < lo_) p += 12;
    n.push_back({p, steps, cut, accent, 0});
    at_ = p;
  }
  void rest(int k) { if (!n.empty()) n.back().rest += k; }
  int tone(int p, int dir, int set) const { do p += dir; while (!bitOf(set, p)); return p; }
  int chord(int p, int dir) const { return tone(p, dir, c_.pcs); }
  int scale(int p, int dir) const { return tone(p, dir, scale_); }
  void walk(int count, int dir, int kind) {  // kind: 0 the chord, 1 the scale, 2 chromatic
    for (int i = 0; i < count; ++i) {
      const int p = kind == 0 ? chord(at_, dir) : kind == 1 ? scale(at_, dir) : at_ + dir;
      if (p > hi_ || p < lo_) return;
      put(p);
    }
  }
  void top(int kind = 0) {  // over the top: twice as long as the way there, no more
    const int p = kind == 0 ? chord(at_, 1) : scale(at_, 1);
    put(p <= hi_ ? p : at_ == hi_ ? chord(at_, -1) : hi_ - (bitOf(scale_, hi_) ? 0 : hi_ - scale(hi_, -1)), 2, false, true);
  }
  void wink(int p, bool accent = true) { put(p, 1, true, accent); }
  int from(int p) const { return bitOf(c_.pcs, p) ? p : chord(p, 1); }
  int at() const { return at_; }

 private:
  const HitChord& c_;
  int scale_, lo_, hi_, at_ = 84;
};

void makeSolo(SoloLine& s, int kind, int base, Rng& rng) {
  const auto some = [&](int a, int b) { return a + int(rng.next() % uint64_t(b - a + 1)); };
  switch (kind) {
    case 0: {  // a dash up the chord, a tumble, a wink; the same dare again, higher
      s.put(s.from(base));
      s.walk(4, 1, 0);
      s.top();
      s.walk(3, -1, 0);
      s.walk(some(2, 4), -1, 2);
      s.rest(1);
      const int w = s.chord(s.at(), 1);
      s.wink(w);
      s.rest(1);
      s.wink(w, false);
      s.rest(3);
      s.put(s.from(base + 10) - 2);
      s.walk(1, 1, 2);
      s.put(s.at() + 1, 2, false, true);
      s.rest(1);
      s.put(s.from(base + 3));
      s.walk(2, 1, 0);
      s.top();
      s.wink(s.chord(s.at(), -1), false);
      s.rest(1);
      s.wink(s.from(base + 12));
      break;
    }
    case 1: {  // the scale in tripping threes, two steps up and one back, and off the top on a chromatic slide
      int p = s.from(base - 5);
      for (int i = some(4, 5); i > 0; --i) {
        s.put(p);
        s.put(s.scale(p, 1));
        s.put(s.scale(s.scale(p, 1), 1));
        p = s.scale(p, 1);
      }
      s.walk(4, 1, 1);
      s.top(1);
      s.walk(some(3, 5), -1, 2);
      s.rest(2);
      const int w = s.chord(s.at() + 3, 1);
      s.wink(w);
      s.rest(1);
      s.wink(w);
      s.rest(2);
      s.put(s.from(base + 9));
      s.walk(4, 1, 1);
      s.top(1);
      s.wink(s.scale(s.at(), -1), false);
      break;
    }
    case 2: {  // chromatic, like a slide whistle; a leap down, up again quicker, a teasing shake
      s.put(s.from(base));
      s.walk(some(9, 12), 1, 2);
      s.put(s.chord(s.at() + 2, 1), 2, false, true);
      s.rest(2);
      s.wink(s.from(base + 5));
      s.walk(some(9, 11), 1, 2);
      s.put(s.chord(s.at(), 1), 2, false, true);
      const int t = s.at(), u = s.scale(t, -1);
      for (int i = 0; i < 2; ++i) s.put(u), s.put(t);
      s.rest(1);
      s.wink(s.chord(t - 4, -1));
      s.rest(1);
      s.wink(s.from(base + 5));
      break;
    }
    default: {  // everything: the chord, the scale, a trill broken off, a chromatic fall, a dash that lands on a wink
      s.put(s.from(base + 3));
      s.walk(3, 1, 0);
      s.top();
      s.walk(3, -1, 0);
      s.walk(2, -1, 1);
      s.rest(2);
      const int t = s.from(base + 9), u = s.scale(t, 1);
      for (int i = some(3, 5); i > 0; --i) s.put(t), s.put(u);
      s.walk(4, 1, 2);
      s.put(s.chord(s.at(), 1), 2, false, true);
      s.walk(some(6, 8), -1, 2);
      s.rest(3);
      s.put(s.from(base));
      s.walk(5, 1, 0);
      s.top();
      s.rest(2);
      s.wink(s.chord(s.at(), -1));
      s.rest(1);
      s.wink(s.chord(s.at(), -1) - 12);
    }
  }
}
}  // namespace

int Ensemble::hitKid(const char* inst, int nth) const {
  for (size_t k = 0; k < kids_.size(); ++k)
    if (kids_[k].strings ? std::strcmp(inst, "strings") == 0 && nth-- == 0 : false) return int(k);  // (an ensemble of its own: no voices here)
    else if (!kids_[k].strings && !kids_[k].ens->f_.empty() && std::strcmp(kids_[k].ens->f_[0].v->instrument().name, inst) == 0 && nth-- == 0) return int(k);
  return -1;
}

void Ensemble::chordTune(const double* cents) {  // (each pitch class's place, cents from equal temperament; null: tuned as ever)
  if (!cents && !chordTuned_) return;
  chordTuned_ = cents != nullptr;
  if (cents) std::copy(cents, cents + 12, chordCents_);
  else {
    tuneSig_ = ~0ull;
    for (Slot& s : f_) s.v->player().setTuning(0);
  }
  for (Section& k : kids_) k.ens->chordTune(cents);
}

// The solo over a chord just landed: `until`, when the next one comes.
void Ensemble::hitSolo(Hit& h, const HitChord& c, double start, double until) {
  static const double kStep = std::max(0.03, knob("PJ_HIT_SOLO_STEP", 0.056));  // (s, a note; quickening to 0.9 of it)
  // (in a low hit the flute alone, an octave lower)
  const int top = h.keys.empty() ? h.key : *std::max_element(h.keys.begin(), h.keys.end());
  const bool high = hitKey(top) >= 58;
  const int fl = hitKid("flute", 0), pc = high ? hitKid("piccolo", 0) : -1, lead = pc >= 0 ? pc : fl;
  if (lead < 0) return;
  Rng rng(streamSeed(Stream::kHitSolo, uint64_t(solos_)));
  SoloLine line(c, high ? 79 : 72, high ? 103 : 93);
  makeSolo(line, solos_ & 3, high ? 84 : 72, rng);
  ++solos_;
  // (only as many bursts as there is time for: cut at a rest, never in a run)
  double len = 0, fits = -1;
  size_t count = 0;
  for (size_t i = 0; i < line.n.size(); ++i) {
    len += (line.n[i].steps + line.n[i].rest) * kStep;
    if ((line.n[i].rest > 0 || i + 1 == line.n.size()) && start + len <= until - 0.1) fits = len, count = i + 1;
  }
  if (fits < 0) return;
  struct Voice { int kid, down; bool on; };
  for (const Voice v : {Voice{lead, 0, true}, Voice{fl, 12, high && fl >= 0 && lead != fl}}) {
    if (!v.on) continue;
    double t = start;
    int last = -1;
    for (size_t i = 0; i < count; ++i) {
      const SoloNote& s = line.n[i];
      const double step = kStep * (1 - 0.1 * double(i) / double(line.n.size()));
      const int p = s.pitch - v.down;
      const double late = v.down ? 0.006 * rng.unit() : 0.0;  // (two players, not one)
      const bool on = !s.cut && s.rest == 0 && i + 1 < count && line.n[i + 1].pitch != s.pitch;  // (slurred into the next)
      const int vel = std::clamp(h.vel - 8 + (s.accent ? 18 : 0) + (i % 3 == 0 ? 4 : 0), 1, 122);
      HitEvent a{t + late, v.kid, p, vel, true};
      a.from = last;
      h.ev.push_back(a);
      HitEvent b{t + (on ? s.steps * step + 0.012 : s.steps * step * (s.cut ? 0.55 : 0.92)), v.kid, p, 0, false};
      b.force = true;
      h.ev.push_back(b);
      last = on ? p : -1;
      t += (s.steps + s.rest) * step;
    }
  }
}

// A key of a chord: the first of its group plans the whole orchestra's way there; the others are in it. false: no chord, the
// key is a hit of its own (hitOn).
bool Ensemble::chordOn(int key, int velocity) {
  static const bool kOn = knob("PJ_HIT_CHORDS", 1) > 0 && knob("PJ_HIT_OLD", 0) <= 0;
  static const double kLead = noteLead(kOrchestraHit);
  static const double kSoloMin = knob("PJ_HIT_SOLO", 0.8);  // (s: a chord shorter than this has no solo; 0: none has)
  static const bool kLog = std::getenv("PJ_HIT_LOG") != nullptr;
  const std::vector<int> keys = std::move(chordKeys_);
  chordKeys_.clear();
  HitTracker* const tr = hitTrack_.get();
  if (!kOn || !tr || keys.empty()) return false;
  const HitChord c = hitChord(keys.data(), int(keys.size()));
  const double land = now_ + (noteLeadsApplied() ? kLead : 0);
  for (Hit& h : hits_)
    if (h.chord && !h.linger && std::fabs(h.tuttiAt - land) < 0.04 && h.offAt < 0) {
      if (std::find(h.keys.begin(), h.keys.end(), key) == h.keys.end()) h.keys.push_back(key);
      return true;
    }
  if (!c.chord) {
    // (a hit of its own after a chord: the chord ends as it lands)
    for (Hit& h : hits_)
      if (h.chord && h.offAt < 0) h.offAt = std::max(now_, land - 0.05);
    centsAt_ = -1;
    chordTune(nullptr);
    return false;
  }
  // What sounds now, and is not ending: every section's notes, taken over from the hits before.
  std::vector<int> was[HitTracker::kMaxSec];
  Hit n;
  bool before = false;
  int velWas = velocity;
  for (size_t i = 0; i < hits_.size(); ++i) {
    Hit& h = hits_[i];
    if (h.offAt >= 0 && !h.linger) continue;
    before = true;
    velWas = h.vel;
    if (!h.chord) hitHomes(((h.key % 12) + 12) % 12, chordSeats_);
    for (const auto& sp : h.holding) {
      if (tr->held[sp.first][sp.second] > 0) --tr->held[sp.first][sp.second];
      const bool due = std::any_of(h.ev.begin() + long(h.next), h.ev.end(), [&](const HitEvent& e) {
        return e.on && !e.turn && e.section == sp.first && e.pitch == sp.second; });
      if (!due && std::find(was[sp.first].begin(), was[sp.first].end(), sp.second) == was[sp.first].end()) was[sp.first].push_back(sp.second);
    }
    for (const auto& sp : h.shares)
      if (tr->shared[sp.first][sp.second] > 0) --tr->shared[sp.first][sp.second];
    for (size_t e = h.next; e < h.ev.size(); ++e)  // (what a run or a solo has begun is still let go)
      if (!h.ev[e].on && h.ev[e].section >= 0) n.ev.push_back(h.ev[e]), n.ev.back().force = true;
    hits_.erase(hits_.begin() + long(i));
    --i;
  }
  const double gap = before ? chordGap_ : 1.0;
  if (kLog) std::fprintf(stderr, "hit: %.3f s key %d velocity %d (before %d), %s, gap %.3f s, the next in %.2f s, %zu hits ending\n", now_, key, velocity, velWas,
                         before ? "from the one before" : "out of silence", gap, chordSecs_, hits_.size());
  if (!before && now_ - chordAt_ > 4) hitHomes(c.bass, chordSeats_);
  int pos[kHitSeats];
  hitVoice(c, chordSeats_, pos);
  n.key = (key >= 0 && key <= 127) ? key : hitKey(key);
  n.keys = keys;
  if (std::find(keys.begin(), keys.end(), key) == keys.end()) n.keys.push_back(key);
  n.chord = true;
  n.vel = velocity;
  n.turned = true;  // (its decoration is the solo)
  n.tuttiAt = land;
  n.runEnd = now_ + kLead;
  lastHitAt_ = now_;
  const auto keep = [&](int k, int p) {
    n.holding.push_back({k, p});
    ++tr->held[k][p];
    tr->lastRun[k][p] = n.runEnd;
  };
  const auto let = [&](int k, int p, double t) {
    HitEvent e{std::max(now_, t), k, p, 0, false};
    e.force = true;
    n.ev.push_back(e);
  };
  const auto strike = [&](int k, int p, int vel, double t) {
    if (std::find(was[k].begin(), was[k].end(), p) != was[k].end()) {
      let(k, p, t - 0.05);
      was[k].erase(std::find(was[k].begin(), was[k].end(), p));
    }
    n.ev.push_back({std::max(now_, t), k, p, std::clamp(vel, 1, 127), true});
    keep(k, p);
  };
  // Each section's part of the seats.
  static const struct { const char* inst; int nth, seat, seats; } kOf[] = {
      {"flute", 1, 0, 1}, {"oboe", 0, 1, 2}, {"clarinet", 0, 3, 2}, {"bassoon", 0, 5, 1}, {"horn", 0, 6, 2},
      {"trumpet", 0, 8, 2}, {"trombone", 0, 10, 2}, {"tuba", 0, 12, 1}, {"strings", 0, 13, 5}};
  std::string log;
  for (const auto& o : kOf) {
    const int k = hitKid(o.inst, o.nth);
    if (k < 0 || k >= HitTracker::kMaxSec) continue;
    const double at = land - kids_[size_t(k)].lead;
    struct To { int pitch, seat; };
    std::vector<To> to;
    for (int s = o.seat; s < o.seat + o.seats; ++s) {
      if (std::none_of(to.begin(), to.end(), [&](const To& t) { return t.pitch == pos[s]; })) to.push_back({pos[s], s});
      if (std::strcmp(o.inst, "bassoon") == 0 && pos[s] - 12 >= 34) to.push_back({pos[s] - 12, s});  // (the second, an octave under)
    }
    const auto velOf = [&](const To& t) {
      double v = velocity;
      if (bitOf(c.added, t.pitch)) v *= 0.72;  // (the added notes 6 dB under the chord's core)
      if (std::strcmp(o.inst, "flute") == 0 && t.pitch >= 81) v *= bitOf(c.added, t.pitch) ? 0.85 : 0.7;  // (its high notes carry over all)
      return int(std::lround(v));
    };
    // first what stays
    for (size_t i = to.size(); i-- > 0;) {
      const auto it = std::find(was[k].begin(), was[k].end(), to[i].pitch);
      if (it == was[k].end() || hitMove(to[i].seat, to[i].pitch, to[i].pitch, gap, velocity - velWas, chordWas_, c) != HitMove::kHold) continue;
      n.shares.push_back({k, to[i].pitch});
      ++tr->shared[k][to[i].pitch];
      keep(k, to[i].pitch);
      if (kLog) log += strf(" %s:%d=", o.inst, to[i].pitch);
      was[k].erase(it);
      to.erase(to.begin() + long(i));
    }
    // then who slurs, from the nearest note left; the rest is struck
    for (const To& t : to) {
      int from = -1;
      if (std::find(was[k].begin(), was[k].end(), t.pitch) == was[k].end())
        for (int p : was[k])
          if (hitMove(t.seat, p, t.pitch, gap, velocity - velWas, chordWas_, c) == HitMove::kSlur && (from < 0 || std::abs(p - t.pitch) < std::abs(from - t.pitch))) from = p;
      if (from < 0) {
        strike(k, t.pitch, velOf(t), at);
        if (kLog) log += strf(" %s:%d!", o.inst, t.pitch);
        continue;
      }
      HitEvent e{std::max(now_, at), k, t.pitch, velOf(t), true};
      e.from = from;
      n.ev.push_back(e);
      keep(k, t.pitch);
      let(k, from, std::max(now_, at) + 0.03);
      was[k].erase(std::find(was[k].begin(), was[k].end(), from));
      if (kLog) log += strf(" %s:%d~%d", o.inst, from, t.pitch);
    }
    for (int p : was[k]) let(k, p, at - 0.03);
    was[k].clear();
  }
  if (kLog) std::fprintf(stderr, "hit: %.2f s %s, roughness %.2f:%s\n", land, c.name, hitRoughness(c, pos), log.c_str());
  // The timpani on the bass and the gran cassa, at every change; softer where the chord only grows over its bass.
  const bool turn = !before || gap > 0.12 || c.bass != chordWas_.bass || velocity - velWas > 10;
  if (const int k = hitKid("timpani", 0); k >= 0) strike(k, 43 + (c.bass + 5) % 12, turn ? velocity : int(velocity * 0.8), land - kids_[size_t(k)].lead);
  if (const int k = hitKid("concert-bass-drum", 0); k >= 0) strike(k, 36, turn ? velocity : int(velocity * 0.7), land - kids_[size_t(k)].lead);
  // The piano and the harp roll the chord up to the beat.
  for (const char* inst : {"grand-piano", "harp"}) {
    const int k = hitKid(inst, 0);
    if (k < 0) continue;
    const bool piano = inst[0] == 'g';
    std::vector<int> up;
    if (piano) up = {24 + c.bass, 36 + c.bass};
    for (int p = piano ? 60 : 64; int(up.size()) < (piano ? 6 : 5); ++p)
      if (bitOf(c.pcs, p)) up.push_back(p);
    for (size_t i = 0; i < up.size(); ++i)
      strike(k, up[i], bitOf(c.added, up[i]) ? int(velocity * 0.72) : velocity, now_ + 0.02 + (n.runEnd - now_ - 0.02) * double(i) / double(up.size() - 1));
  }
  // The piccolo and the first flute: out of silence they run up into the chord as ever; then their solo.
  const bool solo = kSoloMin > 0 && chordSecs_ >= kSoloMin;
  double start = land + 0.07;
  for (const int k : {hitKid("piccolo", 0), hitKid("flute", 0)}) {
    if (k < 0) continue;
    for (int p : was[k]) let(k, p, land - 0.03);
    was[k].clear();
    if (before && gap <= 0.12) continue;
    int p = kids_[size_t(k)].hi - 7;
    while (!bitOf(c.pcs & ~c.added, p)) --p;
    int prev = -1;
    for (int i = 0, q = p; i < 4; ++i) {  // (three grace notes, by the chord's scale)
      q = p;
      for (int j = i; j < 3; ++j) do --q; while (!bitOf(scaleOf(c), q));
      HitEvent e{now_ + (n.runEnd - now_) * i / 3, k, q, i < 3 ? std::max(1, velocity - 25) : velocity, true};
      e.from = prev;
      n.ev.push_back(e);
      if (prev >= 0) let(k, prev, e.t + 0.012);
      prev = q;
    }
    if (solo) let(k, p, n.runEnd + 0.1), start = n.runEnd + 0.13;
    else keep(k, p);
  }
  if (solo) hitSolo(n, c, start, land + chordSecs_);
  std::stable_sort(n.ev.begin(), n.ev.end(), [](const HitEvent& a, const HitEvent& b) { return a.t < b.t; });
  hits_.push_back(std::move(n));
  std::copy(pos, pos + kHitSeats, chordSeats_);
  chordWas_ = c;
  chordAt_ = now_;
  centsAt_ = land - 0.02;
  return true;
}

}  // namespace pajupilli
