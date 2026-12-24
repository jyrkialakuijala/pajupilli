#include "jazzguitar.h"
#include "compass.h"
#include "heard.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "knob.h"
#include "songclock.h"
#include "vmath.h"

namespace pajupilli {

namespace {
// Where the song's beat is (0 .. 1 within the beat; -1: not known).
double beatFrac() {
  const SongClock& sc = SongClock::get();
  return sc.valid ? sc.beat - std::floor(sc.beat) : -1;
}
double beatLen() {
  const SongClock& sc = SongClock::get();
  return sc.valid ? sc.beatLen : 0.5;
}
}  // namespace

JazzGuitarPlayer::JazzGuitarPlayer(GuitarModel& m) : Performer(m), m_(m) {
  for (int s = 0; s < kS; ++s) open_[s] = m.tuning().nut(s);
  std::fill(strNote_, strNote_ + kS, -1);
  place_ = knob("PJ_JAZZ_PLACE", 0.165);
  move_ = knob("PJ_JAZZ_MOVE", 1.0);
  const double mm = std::clamp(knob("PJ_JAZZ_PICKMM", 1.5), 0.4, 3.0);
  stiff_ = std::clamp(6000 * fastPow(mm, 2.6), 1500.0, 50000.0);
  edge_ = std::clamp(knob("PJ_JAZZ_EDGE", 0.25), 0.05, 2.0) * 1e-3;
  tipW_ = std::clamp(knob("PJ_JAZZ_TIPW", 2.5), 0.5, 15.0) * 1e-3;
  thumb_ = int(std::lround(knob("PJ_JAZZ_THUMB", 1)));
  release_ = knob("PJ_JAZZ_RELEASE", 200);
  chk_ = knob("PJ_JAZZ_CHK", 1.0);
  letgo_ = knob("PJ_JAZZ_LETGO", 1.0);
  gather_ = knob("PJ_JAZZ_GATHER", 0.008);
  debug_ = knob("PJ_JAZZ_DEBUG", 0) > 0;
  stats_ = knob("PJ_JAZZ_STATS", 0) > 0;
}

void JazzGuitarPlayer::setTuning(const GuitarTuning& t) {
  m_.setTuning(t);
  for (int s = 0; s < kS; ++s) open_[s] = t.nut(s);
}

JazzGuitarPlayer::~JazzGuitarPlayer() {
  if (!stats_) return;
  std::fprintf(stderr, "jazz-guitar: %ld chords, %ld notes asked, %ld dropped (%.1f %%), %ld top notes dropped, %ld unplayable, "
               "%ld open strings in chords of 3+, the hand's mean move %.2f frets\n",
               nChords_, nNotes_, nDropped_, 100.0 * nDropped_ / std::max(1L, nNotes_), nTopDropped_, nFailed_, nOpen_,
               moveSum_ / std::max(1L, moves_));
}

double JazzGuitarPlayer::ur() {
  return rng_.unit();
}

void JazzGuitarPlayer::noteOn(int midi, int velocity) {
  articulate(midi, velocity, false);
  note_ = midi;
  blowing_ = true;
  if (asked_.empty()) { gapBefore_ = sinceNote_; askAge_ = 0; }
  asked_.push_back({midi, velocity, false, midi});
  sinceNote_ = 0;
}

void JazzGuitarPlayer::noteOff(int midi) {
  // (Let go before it sounded: a ghost stroke.)
  for (Asked& a : asked_)
    if (a.midi == midi && !a.ghost) { a.ghost = true; return; }
  // A chord's length, for four to the bar: when its first note is let go.
  for (int s = 0; s < kS; ++s)
    if (chordMidi_[s] == midi) {
      if (!chordLen_.empty() && chordLen_.back() < 0) chordLen_.back() = clock_ - chordOn_.back();
      std::fill(chordMidi_, chordMidi_ + kS, -1);
      break;
    }
  for (int s = 0; s < kS; ++s) {
    if (strNote_[s] != midi || !held_[s]) continue;
    held_[s] = false;
    if (hold_) continue;
    if (own_[s].joins) { own_[s].ring = 0.35; continue; }  // (it rings on into the slur or slide to come)
    if (own_[s].fall > 0 && !own_[s].fallen) {
      // (The finger slides off down the neck, easing as it goes.)
      own_[s].fallen = true;
      const double secs = 0.07 + 0.02 * own_[s].fall;
      glide(s, fret_[s], std::max(0.0, fret_[s] - own_[s].fall), secs);
      glide_[s].off = true;
      m_.guitar().damp(s, 12);
      due_.push_back({secs, kRelease, s, int(std::max(0.0, fret_[s] - own_[s].fall)), Touch{}, 0, release_});
      continue;
    }
    // The left hand eases off: the string leaves the fret and lies on the finger (5 ms), a soft
    // "chk" as it lifts, then dies in ~30 ms.
    Touch t{};
    t.depth = 0.03e-3 * chk_ * (0.5 + vel_[s] / 127.0);
    due_.push_back({0.005, kRelease, s, fret_[s], t, 0, release_});
    if (letgo_ > 0) due_.back().n = age_[s] > 0.8 && vel_[s] < 72 && ur() < 0.4 ? 2 : 1;  // (2: calm, the palm)
  }
}

// A string let go: the left hand's fingers (or, an open string, the right hand's) lying on it; a calm long note under the palm.
// A practised hand: a second finger off the first's node, most often; now and then (one in fifteen) only the one, lightly.
void JazzGuitarPlayer::letGo(int s, int, bool calm) {
  Guitar& g = m_.guitar();
  const double L = g.spec().scale;
  const auto at = [&](double fret) { return L * std::exp2(-fret / 12.0); };
  Let& l = let_[s];
  l = Let{};
  l.on = true;
  const bool poor = ur() < 1.0 / 15;
  const double firm = (poor ? 0.45 : 0.8 + 0.4 * ur()) / std::max(0.2, letgo_);
  const int f = int(std::lround(g.stopped(s)));
  double lay = poor ? 9 : 26 * firm;
  const auto put = [&](double fret, double where, double width, double rate) {
    l.fret[l.n] = fret;
    l.r[l.n++] = {where, width, rate * firm};
  };
  if (calm) {
    // (The palm's edge by the saddle: the highs first, the note darkening away in a fifth of a second.)
    put(-1, 0.012 + 0.006 * ur(), 0.02, 900);
    lay = 14 * firm;
  }
  if (f > 0) {
    l.left = true;
    const double y = f - 0.35 + 0.2 * ur();
    put(y, at(y), 0.014, calm ? 250 : 650);
    // (Low on the neck the finger lies near the string's end, where it moves little: the hand's others further up.)
    if (!poor && l.n < 3) { const double z = y + 1.4 + 1.6 * ur() + (f < 4 ? 1.5 : 0.0); put(z, at(z), 0.012, calm ? 150 : 420); }
    if (!poor && f < 4 && l.n < 3) { const double z = y + 4 + 2 * ur(); put(z, at(z), 0.012, 320); }
  } else {
    // (Open: the picking fingers back on it, or the side of the hand.)
    put(-1, 0.09 + 0.06 * ur(), 0.014, 600);
    if (!poor && l.n < 3) put(-1, 0.02 + 0.01 * ur(), 0.02, 900);
  }
  g.letGo(s, l.r, l.n, lay);
  if (debug_) say(stderr, "let go s%d f%d%s%s: %d on it, firm %.2f\n", 6 - s, f, calm ? " calm" : "", poor ? " lightly" : "", l.n, firm);
}

// The hand moves `frets` up the neck: fingers still lying on strings sweep along them (ghosts of harmonics as they cross nodes).
void JazzGuitarPlayer::shift(double frets) {
  if (letgo_ <= 0 || std::fabs(frets) < 2) return;
  for (Let& l : let_)
    if (l.on && l.left && l.age < 0.25) { l.move = frets; l.t = 0; l.secs = std::clamp(0.02 + 0.012 * std::fabs(frets), 0.04, 0.12); }
}

void JazzGuitarPlayer::setHold(bool h) {
  hold_ = h;
  if (!h)
    for (int s = 0; s < kS; ++s)
      if (!held_[s] && strNote_[s] >= 0) { if (letgo_ > 0 && !let_[s].on) letGo(s, strNote_[s], false); else if (letgo_ <= 0) m_.guitar().damp(s, release_); }
}

void JazzGuitarPlayer::setPlan(const JazzPlan& plan) {
  plan_ = plan.strokes;
  planAt_ = 0;
  light_ = plan.light;
  // (What the lighter pick loses, given back behind the amp: the player's level from velocity 70 to 110
  // rises 0.1 dB a step, through the strip.)
  static const double kGive = knob("PJ_JAZZ_LIGHTDB", 0.1);
  lightGain_ = float(std::exp2(plan.lightBy * kGive / 6.0206));
}

// The plan's stroke for a key now (within 40 ms; null: none).
const JazzStroke* JazzGuitarPlayer::planned(int midi) {
  if (plan_.empty() || !SongClock::get().playing) return nullptr;
  const double now = SongClock::get().now;
  if (planAt_ >= plan_.size() || plan_[planAt_].t > now + 0.05) planAt_ = 0;
  while (planAt_ < plan_.size() && plan_[planAt_].t < now - 0.05) ++planAt_;
  const JazzStroke* best = nullptr;
  for (size_t i = planAt_; i < plan_.size() && plan_[i].t <= now + 0.05; ++i)
    if (plan_[i].key == midi && (!best || std::fabs(plan_[i].t - now) < std::fabs(best->t - now))) best = &plan_[i];
  return best;
}

void JazzGuitarPlayer::take(int s, const JazzStroke* p) {
  Own& o = own_[s];
  o = Own{};
  if (!p) return;
  o.on = true;
  o.joins = p->joins;
  o.vib = p->vib;
  o.vibIn = p->vibIn;
  o.curl = p->curl;
  o.cut = p->cut;
  o.fall = p->fall;
  if (p->how == JazzStroke::kTrill) { o.trill = p->secs; o.trillTo = p->from; }
}

// The finger slides on string s, pressed, from one fret to another (after `wait` s).
void JazzGuitarPlayer::glide(int s, double from, double to, double secs, double wait, bool even) {
  glide_[s].even = even;
  glide_[s].hop = 1;
  glide_[s].on = true;
  glide_[s].off = false;
  glide_[s].from = from;
  glide_[s].to = to;
  glide_[s].secs = std::max(0.01, secs);
  glide_[s].t = -wait;
  glide_[s].last = -1e9;
}

// The touch for velocity v (0..1): where, how deep, how fast, the angle (12.1).
JazzGuitarPlayer::Touch JazzGuitarPlayer::touch(double v, bool up, int string, bool line) {
  Touch t;
  // The phrase's intensity: how loud it has been (the running mean), and this note against it
  // (an accent). Loud and accented: towards the bridge; soft and even: towards the neck.
  static const double kUp = std::clamp(knob("PJ_JAZZ_UP", 1.0), 0.0, 1.0);
  const double vel = v * 127;
  const double phrase = std::clamp((velMean_ - 30) / 70, 0.0, 1.0), accent = std::clamp((vel - velMean_) / 40, -0.5, 1.0);
  const double I = std::clamp(0.55 * phrase + 0.45 * (0.5 + accent) + 0.2 * (v - 0.5), 0.0, 1.0);
  t.from = std::clamp(place_ * std::exp2(1 - brightness_) * (1.15 - 0.54 * move_ * I) * (0.97 + 0.06 * ur()) * (1 - 0.12 * place1_), 0.06, 0.24);
  const double dyn = 0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0);
  t.depth = (0.1e-3 + 2.0e-3 * std::pow(v, 1.25)) * dyn * (0.93 + 0.14 * ur()) * (up ? 1.0 + 0.15 * (1 - kUp) : 1.0);
  // (The low strings are heavier: the same hand moves them a little less far.)
  t.depth *= 1.0 - 0.04 * (2.5 - string) / 2.5;
  t.push = (0.010 - 0.0075 * v) * (0.85 + 0.3 * ur());
  const double speed = std::max(t.depth, 1e-5) / t.push;
  t.slip = std::clamp(edge_ * std::sqrt(0.3 / speed), 0.00008, 0.002);
  // An up stroke's own tone: the string drawn outward, away from the body (a steeper line), by the pick's sharper edge (a shorter
  // slip, a narrower contact), nearer the bridge, about +2 dB at 1.5-5 kHz, never softer
  // (PJ_JAZZ_UPTONE: 0.7, by ear between 0 and 1; 0 a down stroke's; PJ_JAZZ_UPLIGHT: a lighter hand, 0: the stroke is colour, its level the velocity's; 0.29 lost single notes). In a quick run the hand evens the two out (the pick's slant held): a third of it at
  // 80 ms a note. (Not a quicker push: that beats with the string's own period, brighter on one note and duller on the next.)
  static const double kUpTone = knob("PJ_JAZZ_UPTONE", 0.7);
  const double ut = up ? std::clamp(kUpTone, 0.0, 1.3) * std::clamp(0.33 + 0.67 * (gapBefore_ - 0.08) / 0.12, 0.33, 1.0) : 0.0;
  // In a line (PJ_JAZZ_UPDARK: 1, as a practised hand's into a clean amp; 0: the colour above): the down stroke has the bite, the
  // up stroke more contact (the thumb's and index's flesh beside the pick, a wider edge let go more slowly): rounder, its fewer
  // partials made up by the depth. (Not by the place along the string: that scatters by the note.)
  static const double kUpDark = std::clamp(knob("PJ_JAZZ_UPDARK", 1.0), 0.0, 2.0);
  if (up && line && kUpDark > 0) {
    const double d = kUpDark * std::clamp(0.33 + 0.67 * (gapBefore_ - 0.08) / 0.12, 0.33, 1.0);
    t.slip = std::min(t.slip * (1 + d), 0.002);
    t.tip = 1 + 0.5 * d;
    t.depth *= 1 + 0.3 * d;
    t.angle = M_PI + (1 - kUp) * 0.12 + kUp * (0.88 + 0.17 * std::min(d, 1.0)) * (0.22 + 0.35 * v);
    return t;
  }
  t.slip *= 1 - 0.70 * ut;
  t.tip = 1 - 0.35 * ut;
  t.from *= 1 - 0.25 * ut;
  static const double kUpLight = knob("PJ_JAZZ_UPLIGHT", 0);
  t.depth *= 1 - kUpLight * ut;
  // (An up stroke throws the string the other way. PJ_JAZZ_UP 0: along the top (M_PI + 0.12), which the pickup hears
  // 5-11 dB less: the off-beats of a line sank.)
  t.angle = up ? M_PI + (1 - kUp) * 0.12 + kUp * (0.88 + 0.72 * ut) * (0.22 + 0.35 * v) : 0.22 + 0.35 * v;
  return t;
}

// The cheapest way a hand holds `notes` (low to high): each note its own string, the strings
// rising with the notes; the fretted notes within reach; costs as 6.3.
bool JazzGuitarPlayer::finger(const std::vector<int>& notes, Grip& best, bool comp) const {
  const Guitar& g = m_.guitar();
  const int n = int(notes.size());
  best.cost = 1e18;
  if (n == 0 || n > kS) return false;
  Grip cur{};
  // (Depth-first over strings, at most C(6, n) choices.)
  struct Rec {
    const JazzGuitarPlayer* p;
    const std::vector<int>& notes;
    int n, frets;
    bool comp;
    Grip& cur;
    Grip& best;
    void go(int i, int from) {
      if (i >= kS || i == n) {
        int lo = 99, hi = -1, open = 0, fretted = 0;
        double sum = 0;
        for (int k = 0; k < n; ++k) {
          const int f = cur.fret[k];
          if (f == 0) { ++open; continue; }
          lo = std::min(lo, f);
          hi = std::max(hi, f);
          sum += f;
          ++fretted;
        }
        if (fretted && hi - lo > (lo >= 5 ? 5 : 4)) return;
        if (comp && open) return;  // (comping: no open string, it cannot be choked)
        double c = 0;
        c += open * (comp ? 4.0 : -0.3);
        if (fretted) {
          const double mid = sum / fretted, mv = std::fabs(mid - 1 - p->hand_);
          c += 0.4 * mv + 1.0 * std::max(0.0, mv - 2);
          if (comp) c += 0.3 * (std::max(0.0, 3 - mid) + std::max(0.0, mid - 10));
          c += 0.1 * (hi - lo);
        }
        // Strings skipped inside the grip (muted by a finger): one each is a known grip's, two
        // in a row are awkward.
        int skipped = 0;
        for (int k = 1; k < n; ++k) {
          const int gap = cur.string[k] - cur.string[k - 1] - 1;
          skipped += gap;
          if (gap > 1) c += 1.5 * (gap - 1);
        }
        c += 0.3 * skipped;
        // Known grips (6.2): shell 6-4-3 / 5-4-3, drop 2 (four adjacent), drop 3 (6-4-3-2, 5-3-2-1).
        const int s0 = cur.string[0];
        if (n == 3 && cur.string[1] == s0 + 2 && cur.string[2] == s0 + 3 && s0 <= 1) c -= 0.8;
        if (n == 4 && cur.string[3] == s0 + 3) c -= 0.8;
        if (n == 4 && cur.string[1] == s0 + 2 && cur.string[2] == s0 + 3 && cur.string[3] == s0 + 4) c -= 0.6;
        if (c < best.cost) { best = cur; best.cost = c; }
        return;
      }
      for (int s = from; s <= kS - (n - i); ++s) {
        const int f = notes[i] - p->open_[s];
        if (f < 0 || f > frets) continue;
        cur.string[i] = s;
        cur.fret[i] = f;
        go(i + 1, s + 1);
      }
    }
  } rec{this, notes, n, g.frets(), comp, cur, best};
  rec.go(0, 0);
  return best.cost < 1e17;
}

// The voicing (6.3): fold the range, then reduce until a hand can hold it, never the top note.
bool JazzGuitarPlayer::voice(std::vector<Asked>& notes, Grip& grip) {
  const int top = open_[5] + m_.guitar().frets();
  std::sort(notes.begin(), notes.end(), [](const Asked& a, const Asked& b) { return a.midi < b.midi; });
  // (A chord over the top fret: the whole voicing an octave down if its bass allows, so that its
  // top note stays on top.)
  while (notes.size() > 1 && notes.back().midi > top && notes.front().midi - 12 >= open_[0])
    for (Asked& a : notes) a.midi -= 12;
  for (size_t i = 0; i < notes.size(); ++i) {
    while (notes[i].midi > top) notes[i].midi -= 12;
    if (notes[i].midi < open_[0]) {
      const int up = notes[i].midi + 12 * ((open_[0] - notes[i].midi + 11) / 12);
      // (Up an octave if that does not cross the next note; else the bassist has it.)
      if (i + 1 < notes.size() && up > notes[i + 1].midi && notes[i + 1].midi <= top) { notes.erase(notes.begin() + i); --i; ++nDropped_; continue; }
      notes[i].midi = up;
    }
  }
  std::sort(notes.begin(), notes.end(), [](const Asked& a, const Asked& b) { return a.midi < b.midi; });
  for (size_t i = 1; i < notes.size(); ++i)
    if (notes[i].midi == notes[i - 1].midi) { notes[i].velocity = std::max(notes[i].velocity, notes[i - 1].velocity); notes.erase(notes.begin() + i - 1); --i; ++nDropped_; }
  const bool comp = notes.size() >= 3;
  const auto mids = [&]() { std::vector<int> v; for (const Asked& a : notes) v.push_back(a.midi); return v; };
  const auto playable = [&]() { return finger(mids(), grip, comp); };
  // One note dropped by the first rule that applies (false: none does).
  const auto reduce = [&]() {
    const int n = int(notes.size());
    if (n <= 1) return false;
    const int bass = notes[0].midi, topN = n - 1;
    const auto drop = [&](int i) { notes.erase(notes.begin() + i); ++nDropped_; return true; };
    // (a) a doubled pitch class: an inner instance (the top and the bottom kept).
    for (int i = 1; i < topN; ++i)
      for (int j = 0; j < n; ++j)
        if (j != i && notes[j].midi % 12 == notes[i].midi % 12) return drop(i);
    // (b) the perfect fifth over the bass.
    for (int i = 1; i < topN; ++i)
      if ((notes[i].midi - bass) % 12 == 7) return drop(i);
    // (c) the bass, under a wide gap: the bassist plays it.
    if (n >= 3 && notes[1].midi - bass >= 7) return drop(0);
    // (e) inner notes from the bottom, sparing the 3rd and the 7th over the bass.
    for (int i = 1; i < topN; ++i) {
      const int iv = (notes[i].midi - bass) % 12;
      if (iv != 3 && iv != 4 && iv != 10 && iv != 11) return drop(i);
    }
    if (topN > 1) return drop(1);
    // (two notes: the lower one)
    return drop(0);
  };
  // More than four that will not fit (or more than six): to four first.
  if (notes.size() > size_t(kS) || (notes.size() >= 5 && !playable()))
    while (notes.size() > 4) reduce();
  while (!playable())
    if (!reduce()) break;
  return grip.cost < 1e17;
}

// A note now sounding on string s.
void JazzGuitarPlayer::sounding(int s, int midi, int fret, int vel, bool ghost) {
  if (pure_[s] != 0) { pure_[s] = 0; m_.guitar().bend(s, 0); }
  let_[s].on = false;
  strNote_[s] = ghost ? -1 : midi;
  held_[s] = !ghost;
  fret_[s] = fret;
  vel_[s] = vel;
  age_[s] = 0;
  vib_[s] = 0;
  own_[s] = Own{};
  glide_[s].on = false;
}

void JazzGuitarPlayer::chord(std::vector<Asked>& notes) {
  Guitar& g = m_.guitar();
  const size_t asked = notes.size();
  const int topAsked = notes.back().midi;
  Grip grip{};
  std::fill(chordMidi_, chordMidi_ + kS, -1);
  ++nChords_;
  nNotes_ += long(asked);
  const long droppedBefore = nDropped_;
  if (grip_) grip = *grip_;
  else if (!voice(notes, grip)) { ++nFailed_; return; }
  {
    // (Was the top note kept? Folded, it is the same pitch class at the top.)
    if (notes.back().midi % 12 != topAsked % 12) { ++nTopDropped_; if (debug_) say(stderr, "top dropped: asked top %d\n", topAsked); }
  }
  (void)droppedBefore;
  const int n = int(notes.size());
  if (n >= 3)
    for (int i = 0; i < n; ++i) nOpen_ += grip.fret[i] == 0;
  // (The wheel on a chord: its fretted strings pushed together, PJ_GUITAR_CHORDBEND; before 2026-12-05 the string of the last
  // single note was left as the one to bend, whether in the chord or not.)
  bendString_ = -1;
  bendSet_ = 0;
  for (int i = 0; i < n; ++i)
    if (grip.fret[i] > 0 && !notes[i].ghost) bendSet_ |= 1u << grip.string[i];
  double fsum = 0;
  int fn = 0;
  for (int i = 0; i < n; ++i)
    if (grip.fret[i] > 0) { fsum += grip.fret[i]; ++fn; }
  if (fn) {
    const double pos = fsum / fn - 1;
    shift(pos - hand_);
    if (nChords_ > 1) { moveSum_ += std::fabs(pos - hand_); ++moves_; }
    hand_ = std::clamp(pos, 1.0, 15.0);
  }
  double vmean = 0;
  bool allGhost = true;
  for (const Asked& a : notes) { vmean += a.velocity / double(n); allGhost = allGhost && a.ghost; }
  // Four to the bar (6.4): the last eight chords about a beat apart, each held under 0.6 beat.
  const double bl = beatLen();
  chordOn_.push_back(clock_);
  chordLen_.push_back(-1);
  if (chordOn_.size() > 9) { chordOn_.erase(chordOn_.begin()); chordLen_.erase(chordLen_.begin()); }
  fourBar_ = false;
  if (chordOn_.size() == 9 && SongClock::get().valid) {
    fourBar_ = true;
    for (size_t i = 1; i < chordOn_.size(); ++i) {
      const double d = (chordOn_[i] - chordOn_[i - 1]) / bl;
      if (d < 0.8 || d > 1.2 || (i + 1 < chordOn_.size() && (chordLen_[i] < 0 || chordLen_[i] > 0.6 * bl))) fourBar_ = false;
    }
  }
  const double frac = beatFrac();
  const bool onBeat = frac < 0 || frac < 0.15 || frac > 0.85;
  // The fingers: a soft chord after a long rest (a ballad's).
  bool flesh = false;  // (chosen by the plan)
  if (!plan_.empty())
    for (const Asked& a : notes)
      if (const JazzStroke* p = planned(a.key)) flesh = flesh || p->flesh;
  const bool fingers = pinch_ || pluck_ || (!fourBar_ && !allGhost && (flesh || (vmean < 50 && gapBefore_ >= 1.5 * bl)));
  // The rake's way: down on the beat and on anticipations; up on a quick off-beat.
  // (With the plan: a short off-beat chord by the up stroke, its treble strings first.)
  const bool up = !fourBar_ && !fingers && !onBeat && ((gapBefore_ < 0.45 && pickWay_ > 0) || (!plan_.empty() && frac > 0.4 && frac < 0.85));
  pickWay_ = up ? -1 : 1;
  if (fourBar_) {
    const SongClock& sc = SongClock::get();
    const int beatInBar = int(std::floor(std::fmod(sc.beat + 0.1, 4.0)));
    if (beatInBar == 1 || beatInBar == 3) vmean += 3;
  }
  // The strings outside the grip, not holding a note: the fretting hand's fingers lie on them
  // (every unfretted string is muted, 6.2): they do not ring along.
  for (int s = 0; s < kS; ++s) {
    bool in = false;
    for (int i = 0; i < n; ++i) in = in || grip.string[i] == s;
    if (!in && !held_[s] && !hold_) g.damp(s, 200);
  }
  // Strings: those of the grip, and the ones skipped inside it (dead).
  const int sLo = grip.string[0], sHi = grip.string[n - 1];
  std::vector<int> order;
  for (int s = sLo; s <= sHi; ++s) order.push_back(s);
  if (up) std::reverse(order.begin(), order.end());
  const double vv = std::clamp(vmean / 127, 0.0, 1.0);
  const double perString = (0.002 + 0.003 * (1 - vv)) * (fourBar_ ? 0.8 : 1.0);
  double at = 0;
  // (A chord slid into: the whole grip a fret below, moved up once all its strings sound.)
  bool scooped = true;
  for (int i = 0; i < n; ++i) scooped = scooped && grip.fret[i] >= 2;
  for (int s : order) {
    int idx = -1;
    for (int i = 0; i < n; ++i)
      if (grip.string[i] == s) idx = i;
    const double delay = fingers ? 0.003 * ur() : at;
    at += perString * (0.85 + 0.3 * ur());
    if (idx < 0) {
      if (held_[s] || !places_.empty()) continue;  // (it sounds another voice)
      // The skipped string: the fretting hand's finger lies on it; the pick crosses it: a click.
      Touch t = touch(0.6 * vv, up, s);
      due_.push_back({delay, kDead, s, std::max(0, fret_[s]), t, 0, 600});
      continue;
    }
    const Asked& a = notes[idx];
    const double v = std::clamp((fourBar_ ? vmean + 0.4 * (a.velocity - vmean) : a.velocity) / 127.0, 0.0, 1.0);
    Touch t = touch(v, up, s);
    if (pinch_ && idx > 0 && notes[idx - 1].key == a.key) t.depth *= 0.41;  // (the low key's twelfth: 60 % of its octave)
    Kind kind = fingers ? kFingers : kPick;
    double dampAfter = 0, rate = 0;
    if (a.ghost) {
      // A ghost: struck, then the hand that only touched the strings lets them die.
      if (a.velocity < 25) { kind = kDead; rate = 600; }
      else { dampAfter = 0.015 + 0.01 * ur(); rate = release_; }
    } else if (fourBar_ && s != 2 && n >= 3) {
      // Freddie Green: the outer voices of the shell damped, the 4th string's line sings.
      dampAfter = 0.03;
      rate = 80;
    }
    const JazzStroke* p = planned(a.key);
    const int back = p && p->how == JazzStroke::kScoop && !a.ghost && scooped ? 1 : 0;
    due_.push_back({delay, kind, s, grip.fret[idx] - back, t, dampAfter, rate});
    sounding(s, a.key, grip.fret[idx], a.velocity, a.ghost);
    if (back) glide(s, grip.fret[idx] - 1, grip.fret[idx], p->secs, order.size() * perString + t.push);
    if (pinch_ && idx > 0 && notes[idx - 1].key == a.key) { pure_[s] = kPureFifth; }
    if (!a.ghost) chordMidi_[s] = a.key;
  }
  if (debug_) {
    std::string d = strf("chord %s%s%s v%.0f:", fingers ? "fingers" : up ? "up" : "down", fourBar_ ? " (four to the bar)" : "", allGhost ? " ghost" : "", vmean);
    for (int i = 0; i < n; ++i) d += strf(" %d@s%d/f%d", notes[i].midi, 6 - grip.string[i], grip.fret[i]);
    say(stderr, "%s (asked %zu)\n", d.c_str(), asked);
  }
}

void JazzGuitarPlayer::octave(const Asked& lo, const Asked& hi) {
  // Strings s and s + 2, the middle one muted; the thumb sweeps all three (6.6).
  int best = -1, bf = 0, bh = 0;
  double cost = 1e9;
  for (int s = 0; s + 2 < kS; ++s) {
    const int f = lo.midi - open_[s], fh = hi.midi - open_[s + 2];
    if (f < 1 || fh < 1 || f > m_.guitar().frets() || fh > m_.guitar().frets()) continue;
    const double c = std::fabs((f + fh) * 0.5 - 1 - hand_) + (s == 0 ? 1.0 : 0.0) + (held_[s] || held_[s + 2] ? 4 : 0);
    if (c < cost) { cost = c; best = s; bf = f; bh = fh; }
  }
  if (best < 0) { single(lo); single(hi); return; }
  lastOctave_ = clock_;
  const bool thumb = thumb_ >= 1;
  const double frac = beatFrac();
  const bool up = thumb && frac >= 0 && frac > 0.3 && frac < 0.75 && gapBefore_ < 0.4 && pickWay_ > 0;
  pickWay_ = up ? -1 : 1;
  const double v = std::clamp(0.5 * (lo.velocity + hi.velocity) / 127.0, 0.0, 1.0);
  const int order[3] = {up ? best + 2 : best, best + 1, up ? best : best + 2};
  double at = 0;
  for (int k = 0; k < 3; ++k) {
    const int s = order[k];
    Touch t = touch(v, up, s);
    if (thumb) { t.from = std::clamp(0.18 * std::exp2(1 - brightness_), 0.08, 0.24); t.depth *= 1.25; }
    if (k == 1) {
      due_.push_back({at, kDead, s, std::max(1, fret_[s]), t, 0, 600});
    } else {
      const bool low = s == best;
      due_.push_back({at, thumb ? kThumb : kPick, s, low ? bf : bh, t, lo.ghost ? 0.015 : 0.0, lo.ghost ? release_ : 0.0});
      sounding(s, low ? lo.midi : hi.midi, low ? bf : bh, low ? lo.velocity : hi.velocity, lo.ghost);
    }
    at += (thumb ? 0.006 : 0.003) * (0.85 + 0.3 * ur());
  }
  hand_ += 0.6 * ((bf + bh) * 0.5 - 1 - hand_);
  bendString_ = best + 2;
  bendSet_ = (bf > 0 ? 1u << best : 0u) | (bh > 0 ? 1u << (best + 2) : 0u);  // (an octave bent: both fingers push)
  if (debug_) say(stderr, "octave %d/%d strings %d,%d frets %d,%d %s%s\n", lo.midi, hi.midi, 6 - best, 4 - best, bf, bh, thumb ? "thumb" : "pick", up ? " up" : "");
}

void JazzGuitarPlayer::single(const Asked& a) {
  Guitar& g = m_.guitar();
  const int top = open_[5] + g.frets();
  int midi = a.midi;
  if (midi < open_[0] || midi > top) compassNote(Compass::kFolded, midi, open_[0], top);
  while (midi > top) midi -= 12;
  while (midi < open_[0]) midi += 12;
  const JazzStroke* p = glideNow_ ? nullptr : planned(a.key);
  place1_ = p ? p->place : 0;
  // A slur: a step of 1-2 semitones from the note before, quickly, on the same string, onto the
  // beat (or anywhere when the beat is not known), about half the time.
  const double frac = beatFrac();
  const bool onBeat = frac < 0 || frac < 0.15 || frac > 0.85;
  const int step = lastMidi_ >= 0 ? midi - lastMidi_ : 99;
  bool slur = false;
  if (p) {
    // (Planned: where the string still sounds the note before.)
    const int b = p->string;
    slur = p->how == JazzStroke::kSlur && b >= 0 && b == lastString_ && strNote_[b] == lastMidi_ && (held_[b] || own_[b].ring > 0) && !a.ghost;
  } else if (!glideNow_ && lastString_ >= 0 && std::abs(step) >= 1 && std::abs(step) <= 2 && gapBefore_ < 0.3 && onBeat && strNote_[lastString_] == lastMidi_) {
    const int f = midi - open_[lastString_];
    slur = f >= 1 && f <= g.frets() && ur() < 0.5 && !a.ghost;
  }
  int best = -1;
  const bool slide = p && p->how == JazzStroke::kSlide && p->string >= 0 && p->string == lastString_ && strNote_[lastString_] == lastMidi_ &&
                     (held_[lastString_] || own_[lastString_].ring > 0) && !a.ghost && fret_[lastString_] > 0;
  if (slur) best = lastString_;
  else if (force_ >= 0 && !slide && midi >= open_[force_] && midi - open_[force_] <= g.frets()) best = force_;
  else if (p && p->string >= 0 && open_[p->string] + p->fret == midi && !(held_[p->string] && strNote_[p->string] != midi && strNote_[p->string] != lastMidi_)) best = p->string;
  else {
    double cost = 1e9;
    for (int s = 0; s < kS; ++s) {
      const int f = midi - open_[s];
      if (f < 0 || f > g.frets()) continue;
      double c = f == 0 ? 1.5 : std::fabs(f - 1 - hand_) * 0.5 + (std::fabs(f - 1 - hand_) > 4 ? 3 : 0);
      if (f > 0 && (f < 2 || f > 13)) c += 0.5;
      if (held_[s] && strNote_[s] != midi) c += 6;
      if (c < cost) { cost = c; best = s; }
    }
  }
  if (best < 0) return;
  const int fret = midi - open_[best];
  // A ghost note in a line: much softer than its neighbours.
  const bool ghost = a.ghost || (p ? p->how == JazzStroke::kGhost : a.velocity <= 0.6 * lastVel_ && gapBefore_ < 0.4);
  // The pick's way: down on the beat, up off it when quick; else down and up in turn.
  bool up;
  if (frac >= 0) up = !onBeat && gapBefore_ < 0.35 && pickWay_ > 0;
  else up = gapBefore_ < 0.3 && pickWay_ > 0;
  if (gapBefore_ < 0.3 && lastString_ >= 0 && best != lastString_) {
    // (Economy: crossing towards the next string, the pick goes on the way it was going.)
    up = best < lastString_ ? true : up;
  }
  // (A quick run: as planned.)
  if (p && p->way) up = p->way < 0;
  // (An accent off the beat, with time for the hand: by the down stroke, its bite.)
  static const bool kDownAccent = knob("PJ_JAZZ_UPDARK", 1.0) > 0;
  if (kDownAccent && up && a.velocity > velMean_ + 14 && gapBefore_ > 0.16) up = false;
  const bool thumb = thumb_ >= 2 || (thumb_ == 1 && a.velocity < 50 && clock_ - lastOctave_ < 3);
  const double v = std::clamp(a.velocity / 127.0, 0.0, 1.0);
  Touch t = touch(v, up && !thumb && !slur, best, true);
  if (thumb) { t.from = std::clamp(0.18 * std::exp2(1 - brightness_), 0.08, 0.24); t.depth *= 1.25; up = false; }
  if (!slur) pickWay_ = up ? -1 : 1;
  // (Already under its neighbours by its velocity: not softened again, only let die.)
  static const bool kTwice = knob("PJ_JAZZ_DOUBLE", 0) > 0;
  if (ghost && (a.ghost || kTwice || (p && !p->soft))) t.depth *= 0.6;
  const int was = fret_[best];
  // (The string that rang on for a join that did not come there: let go.)
  for (int s = 0; s < kS; ++s)
    if (s != best && own_[s].ring > 0) { own_[s].ring = -1; g.damp(s, release_); }
  const bool scoop = p && p->how == JazzStroke::kScoop && !a.ghost && fret + p->from >= 1;
  const Kind kind = slide ? kGlide : slur ? kHammer : thumb ? kThumb : kPick;
  if (slur) {
    // The finger comes down on the string (a pull-off: leaves it sideways): for 4 ms it takes some of
    // what the string sounded; then its own light blow, at the end where it was or lands.
    static const double kHam = knob("PJ_JAZZ_HAMMER", 1.0), kTake = knob("PJ_JAZZ_HAMMERTAKE", 1.0);
    const double len = g.spec().scale, d = std::fabs(len * (std::exp2(-was / 12.0) - std::exp2(-fret / 12.0)));
    t.from = std::clamp(d, 0.02, 0.06);
    t.depth *= kHam * (fret > was ? 0.19 : 0.23);  // (near the end the low modes take the depth alone, not the place)
    g.damp(best, 170 * kTake);
  }
  due_.push_back({slur ? 0.004 : 0.0, kind, best, scoop ? int(fret + p->from) : fret, t, ghost ? 0.015 + 0.01 * ur() : 0.0, ghost ? 150.0 : 0.0});
  sounding(best, a.key, fret, a.velocity, a.ghost);
  take(best, ghost ? nullptr : p);
  if (slide) glide(best, was, fret, p->secs, 0, p->even);
  if (scoop) glide(best, fret + p->from, fret, p->secs, t.push);
  if (fret > 0) { shift(fret - 1 - hand_); hand_ += 0.4 * (fret - 1 - hand_); }
  // (The other strings, not holding a note, under the hands: they do not ring along.)
  for (int s = 0; s < kS; ++s)
    if (s != best && !held_[s] && !hold_) g.damp(s, 40);
  hand_ = std::clamp(hand_, 1.0, 15.0);
  lastString_ = best;
  lastMidi_ = a.key;
  lastVel_ = a.velocity;
  bendString_ = fret > 0 ? best : -1;
  bendSet_ = fret > 0 ? 1u << best : 0u;
  if (debug_) say(stderr, "note %d s%d f%d %s%s%s v%d: %.0f mm from the saddle, %.2f mm, push %.1f ms, slip %.2f ms\n", a.midi, 6 - best, fret,
                           slide ? "slide" : scoop ? "scoop" : slur ? (step > 0 ? "hammer" : "pull") : thumb ? "thumb" : up ? "up" : "down", ghost ? " ghost" : "", "", a.velocity,
                           t.from * 1000, t.depth * 1000, t.push * 1000, t.slip * 1000);
}

// Under the low E: the octave and the twelfth, which are the missing note's second and third partials, thumb and finger closing
// on two strings together, the fifth pure: the ear puts the note itself under them.
bool JazzGuitarPlayer::pinch(const Asked& a) {
  Guitar& g = m_.guitar();
  const int lo = a.key + 12, hi = a.key + 19;
  int bs = -1, bt = -1;
  double cost = 1e9;
  for (int s = 0; s + 1 < kS; ++s)
    for (int u = s + 1; u <= std::min(kS - 1, s + 2); ++u) {
      const int f = lo - open_[s], h = hi - open_[u];
      if (f < 0 || h < 0 || f > g.frets() || h > g.frets() || (f > 0 && h > 0 && std::abs(f - h) > 4)) continue;
      double c = (u - s - 1) * 0.5 + 0.2 * std::abs(f - h);
      for (int x : {f, h}) c += x == 0 ? 0.3 : 0.4 * std::fabs(x - 1 - hand_);
      c += (held_[s] ? 4 : 0) + (held_[u] ? 4 : 0);
      if (c < cost) { cost = c; bs = s; bt = u; }
    }
  if (bs < 0) return false;
  const int f[2] = {lo - open_[bs], hi - open_[bt]}, str[2] = {bs, bt};
  for (int s = 0; s < kS; ++s)
    if (s != bs && s != bt && !held_[s] && !hold_) g.damp(s, 40);
  static const double kLow = knob("PJ_PINCH_LOW", 0.95), kHigh = knob("PJ_PINCH_HIGH", 0.39);
  const double v = std::clamp(a.velocity / 127.0, 0.0, 1.0);
  for (int k = 0; k < 2; ++k) {
    Touch t = touch(v, false, str[k]);
    t.depth *= k ? kHigh : kLow;
    due_.push_back({k ? 0.0004 * ur() : 0.0, kFingers, str[k], f[k], t, a.ghost ? 0.015 : 0.0, a.ghost ? release_ : 0.0});
    sounding(str[k], a.key, f[k], a.velocity, a.ghost);
    if (k) pure_[str[k]] = kPureFifth;
  }
  if (f[0] + f[1] > 0) hand_ = std::clamp(hand_ + 0.5 * (0.5 * (f[0] + f[1]) - 1 - hand_), 1.0, 15.0);
  lastString_ = lastMidi_ = bendString_ = -1;
  bendSet_ = 0;
  if (debug_) say(stderr, "pinch %d: %d@s%d/f%d %d@s%d/f%d\n", a.key, lo, 6 - bs, f[0], hi, 6 - bt, f[1]);
  return true;
}

// Over the top fret: a harmonic (harmonicSpot()).
bool JazzGuitarPlayer::harmonic(const Asked& a, const bool* avoid) {
  Guitar& g = m_.guitar();
  HarmonicSpot h;
  if (!harmonicSpot(g, a.key, avoid, hand_, &h)) return false;
  pluckHarmonic(a, h, 0.004);
  return true;
}

void JazzGuitarPlayer::pluckHarmonic(const Asked& a, const HarmonicSpot& h, double delay) {
  Guitar& g = m_.guitar();
  const double v = std::clamp(a.velocity / 127.0, 0.0, 1.0);
  Touch t{};
  t.depth = std::min(5e-3, (0.12e-3 + 2.4e-3 * std::pow(v, 1.5)) * h.dig * (0.7 + 0.6 * std::clamp(dyn_, 0.0, 1.0)) * (0.93 + 0.14 * ur()));
  t.from = h.where * (0.95 + 0.1 * ur());
  t.angle = 0.25 + 0.1 * ur();
  t.push = 0.0035 - 0.0015 * v;
  for (int s = 0; s < kS; ++s)
    if (s != h.string && !held_[s] && !hold_) g.damp(s, 40);
  if (strNote_[h.string] >= 0) g.damp(h.string, 1500);
  due_.push_back({delay, kHarm, h.string, h.fret, t, a.ghost ? 0.06 : 0.0, a.ghost ? release_ : 0.0, h.n});
  sounding(h.string, a.key, h.fret, a.velocity, a.ghost);
  if (h.fret > 0) hand_ = std::clamp(hand_ + 0.4 * (h.fret - 1 - hand_), 1.0, 15.0);
  lastString_ = lastMidi_ = bendString_ = -1;
  bendSet_ = 0;
  if (debug_) say(stderr, "harmonic %d: s%d f%d n%d %s, %.0f mm, %.2f mm\n", a.key, 6 - h.string, h.fret, h.n, h.fret ? "touched" : "natural", 1e3 * t.from, 1e3 * t.depth);
}

// A part laid out beforehand (src/guitarfit.h): each note where it was put; what was left out stays out. (false: a note unknown.)
bool JazzGuitarPlayer::placedPlay(std::vector<Asked>& notes) {
  struct On { Asked a; int string, fret; const FitPlace* p; };
  std::vector<On> on;
  std::vector<std::pair<Asked, HarmonicSpot>> high;
  bool pinch = false;
  for (const Asked& a : notes) {
    const FitPlace* p = placeNow(places_, &placeAt_, a.key);
    if (!p) return false;
    if (p->string < 0) continue;
    HarmonicSpot h;
    double c = 0;
    if (p->n > 0 && harmonicAt(m_.guitar().spec(), a.key, p->string, p->n, hand_, &h, &c)) { high.push_back({a, h}); continue; }
    if (p->n > 0) return false;
    Asked b = a;
    b.midi = p->string2 >= 0 ? p->midi + 12 : p->midi;
    on.push_back({b, p->string, p->fret, p});
    if (p->string2 >= 0) {
      b.midi = p->midi + 19;
      on.push_back({b, p->string2, p->fret2, p});
      pinch = true;
    }
  }
  std::sort(on.begin(), on.end(), [](const On& x, const On& y) { return x.string < y.string; });
  for (size_t i = 1; i < on.size(); ++i)
    if (on[i].string == on[i - 1].string) return false;
  if (on.size() == 1) {
    force_ = on[0].string;
    glideNow_ = on[0].p->glideSecs > 0;
    single(on[0].a);
    force_ = -1;
    glideNow_ = false;
  } else if (on.size() > 1) {
    Grip g{};
    std::vector<Asked> v;
    bool apart = !high.empty();
    for (size_t i = 0; i < on.size(); ++i) {
      g.string[i] = on[i].string;
      g.fret[i] = on[i].fret;
      apart = apart || (i > 0 && on[i].string - on[i - 1].string > 1) || (i > 0 && on[i].a.midi < on[i - 1].a.midi);
      v.push_back(on[i].a);
    }
    grip_ = &g;
    pinch_ = pinch;
    pluck_ = apart;  // (strings apart: the thumb and the fingers)
    chord(v);
    grip_ = nullptr;
    pinch_ = pluck_ = false;
  }
  // A glissando: the finger pressed on, down the neck; a long way: it lightens over the crowns (a fifth of a slide's loss).
  for (const On& o : on)
    if (o.p->glideSecs > 0 && o.p->string == o.string) {
      const double wait = 0.008;
      glide(o.string, o.fret, o.p->glideTo, std::max(0.03, o.p->glideSecs - gather_ - wait), wait);
      glide_[o.string].hop = 0.2;
    }
  double at = on.empty() ? 0.004 : 0.002;
  for (const auto& [a, h] : high) { pluckHarmonic(a, h, at); at += 0.003 + 0.002 * ur(); }
  return true;
}

// Keys off the fingerboard among these? Played so (false: as ever, folded by octaves).
bool JazzGuitarPlayer::beyond(std::vector<Asked>& notes) {
  const int top = open_[5] + m_.guitar().frets();
  int lows = 0, highs = 0;
  for (const Asked& a : notes) { lows += a.midi < open_[0]; highs += a.midi > top; }
  if (lows + highs == 0) return false;
  if (!beyond_ && lows) return false;  // (the low keys' pinch is -reinstrument's; the high ones' harmonic PJ_GUITAR_HIGHHARM's)
  if (notes.size() == 1) return lows ? pinch(notes[0]) : harmonic(notes[0], nullptr);
  if (highs == 1 && !lows) {
    const Asked h = notes.back();
    bool avoid[kS];
    std::vector<Asked> rest(notes.begin(), notes.end() - 1);
    HarmonicSpot spot;
    if (rest.size() == 1) single(rest[0]);
    else if (rest.size() == 2 && rest[1].midi - rest[0].midi == 12) octave(rest[0], rest[1]);
    else chord(rest);
    for (int s = 0; s < kS; ++s) avoid[s] = held_[s];
    if (harmonicSpot(m_.guitar(), h.key, avoid, hand_, &spot)) harmonic(h, avoid);
    return true;
  }
  if (lows == 1 && !highs && notes.size() <= 3) {
    std::vector<Asked> all(notes.begin() + 1, notes.end());
    Asked a = notes[0];
    for (int up : {12, 19}) {
      a.midi = a.key + up;
      bool there = false;
      for (const Asked& b : all) there = there || b.midi == a.midi;
      if (!there) all.push_back(a);
    }
    std::sort(all.begin(), all.end(), [](const Asked& x, const Asked& y) { return x.midi < y.midi; });
    std::vector<int> mids;
    for (const Asked& b : all) mids.push_back(b.midi);
    Grip grip{};
    if (all.size() <= 4 && finger(mids, grip, all.size() >= 3)) {
      pinch_ = true;
      chord(all);
      pinch_ = false;
      return true;
    }
  }
  return false;
}

void JazzGuitarPlayer::play() {
  std::vector<Asked> notes = asked_;
  asked_.clear();
  std::sort(notes.begin(), notes.end(), [](const Asked& a, const Asked& b) { return a.midi < b.midi; });
  if (!plan_.empty())
    for (Asked& a : notes) {
      const FitPlace* fp = places_.empty() ? nullptr : placeNow(places_, &placeAt_, a.midi);
      const JazzStroke* p = fp && fp->glideSecs > 0 ? nullptr : planned(a.midi);
      a.velocity = std::clamp(int(std::lround(a.velocity * light_ * (p ? p->vel : 1.0))), 1, 127);
    }
  place1_ = 0;
  double vm = 0;
  for (const Asked& a : notes) vm += a.velocity / double(notes.size());
  static const bool kHighHarm = knob("PJ_GUITAR_HIGHHARM", 1) > 0;  // (a key above the top fret: a harmonic at its pitch, guitarinst.cc)
  if (!places_.empty() && placedPlay(notes)) {}
  else if ((beyond_ || kHighHarm) && beyond(notes)) {}
  else if (notes.size() == 1) single(notes[0]);
  else if (notes.size() == 2 && notes[1].midi - notes[0].midi == 12) octave(notes[0], notes[1]);
  else chord(notes);
  velMean_ += 0.15 * (vm - velMean_);
  if (notes.size() > 1) { lastString_ = -1; lastMidi_ = -1; }
}

void JazzGuitarPlayer::render(float* out, int n) {
  constexpr int kBlock = 16;
  Guitar& g = m_.guitar();
  for (int i = 0; i < n; i += kBlock) {
    const int m = std::min(kBlock, n - i);
    const double dt = m / fs_;
    // (What comes within a few ms is one gesture: a chord whose keys were not struck quite together.)
    if (!asked_.empty() && askAge_ >= gather_) play();
    askAge_ += dt;
    tick(dt);
    clock_ += dt;
    sinceNote_ += dt;
    int heldNow = 0;
    for (int s = 0; s < kS; ++s) { age_[s] += dt; heldNow += held_[s]; }
    if (letgo_ > 0)
      for (int s = 0; s < kS; ++s) {
        Let& l = let_[s];
        if (!l.on) continue;
        if ((l.age += dt) > 1.5) { l.on = false; continue; }
        if (l.move == 0 || l.t >= l.secs) continue;
        l.t += dt;
        if ((l.tick += dt) < 0.002 && l.t < l.secs) continue;
        l.tick = 0;
        const double x = std::min(1.0, l.t / l.secs), go = l.move * x * x * (3 - 2 * x), L = g.spec().scale;
        for (int j = 0; j < l.n; ++j)
          if (l.fret[j] >= 0) l.r[j].at = L * std::exp2(-std::clamp(l.fret[j] + go, 0.3, double(g.frets())) / 12.0);
        g.rest(s, l.r, l.n);
      }
    // The left hand's vibrato: a single held note, nothing new for 0.7 s; shallow (6 cents),
    // in over 0.4 s. Pitch bend: the last single note's string.
    for (int s = 0; s < kS; ++s) {
      Own& o = own_[s];
      // (A breath before the next phrase; a string rung on for a join that did not come.)
      if (o.cut > 0 && held_[s] && age_[s] >= o.cut) { o.cut = 0; held_[s] = false; if (!hold_) { if (letgo_ > 0) letGo(s, strNote_[s], false); else g.damp(s, 0.6 * release_); } }
      if (o.ring > 0 && (o.ring -= dt) <= 0) { o.ring = -1; if (!hold_ && !held_[s]) { if (letgo_ > 0) letGo(s, strNote_[s], false); else g.damp(s, release_); } }
      // A glide: the finger over the frets, resting a little on each (the crowns), the string's swing kept.
      if (glide_[s].on) {
        Glide& gl = glide_[s];
        gl.t += dt;
        if (gl.t > 0) {
          const double x = std::min(1.0, gl.t / gl.secs), at = gl.from + (gl.to - gl.from) * (gl.hop < 1 ? x : x * x * (3 - 2 * x));
          // (The string hops over each fret's crown: it loses a little, its highs more.)
          static const double kCrown = knob("PJ_JAZZ_CROWN", 1.0);
          if (kCrown > 0 && !gl.even && gl.last > -1e8 && std::lround(at) != std::lround(gl.last)) g.crown(s, 0.07 * kCrown * gl.hop, 0.02 * kCrown * gl.hop);
          gl.last = at;
          static const bool kHop = knob("PJ_GLISS_FRETS", 1) > 0;
          if (kHop && gl.hop < 1) {
            // (A glissando: the frets. The string ends on the fret next to the finger until the finger is past it.)
            const int on = x >= 1 ? int(std::lround(gl.to)) : gl.to < gl.from ? int(std::ceil(at - 1e-6)) : int(std::floor(at + 1e-6));
            static const double kTick = knob("PJ_GLISS_TICK", 1);
            if (on != int(std::lround(g.stopped(s)))) {
              // (... and knocks on its crown, the harder the more it swings.)
              const double swing = std::min(1.5, g.modeAmp(s, 1) / 0.25);
              g.hop(s, on);
              if (kTick > 0 && swing > 0.02) g.pick(s, 0.016e-3 * kTick * swing * (0.6 + 0.8 * ur()), 0.015, 1.2, 0.0004, 0.004);
            }
            if (x >= 1) gl.on = false;
            continue;
          }
          const double f = std::floor(at), r = at - f, step = std::clamp((r - 0.25) / 0.5, 0.0, 1.0);
          g.stop(s, x >= 1 ? gl.to : f + step * step * (3 - 2 * step));
          if (x >= 1) gl.on = false;
        }
        continue;
      }
      // A trill: hammered and pulled, 6.5 turns a second, quickening to 8.
      if (o.trill > 0 && held_[s] && age_[s] > 0.06 && age_[s] < o.trill) {
        const double u = (age_[s] - 0.06) / std::max(0.05, o.trill - 0.06), turns = (o.trill - 0.06) * (6.5 + 1.5 * u);
        const bool up = std::fmod(u * turns, 1.0) < 0.5;
        const int want = fret_[s] + (up ? int(o.trillTo) : 0);
        if (std::fabs(g.stopped(s) - want) > 0.5) {
          g.fret(s, want);
          g.pick(s, 0.03e-3 + 0.12e-3 * vel_[s] / 127.0, 0.022, 1.4, 0.0012, 0.01);
        }
        continue;
      }
      if (o.trill > 0 && age_[s] >= o.trill) { o.trill = 0; if (held_[s]) g.fret(s, fret_[s]); }
      const bool on = o.on ? held_[s] && o.vib > 0 && age_[s] > o.vibIn : held_[s] && heldNow == 1 && fret_[s] > 0 && age_[s] > 0.7 && sinceNote_ > 0.7;
      vib_[s] = on ? std::min(1.0, vib_[s] + dt / (o.on ? 0.5 : 0.4)) : std::max(0.0, vib_[s] - dt / 0.05);
      // (A blue note leaned on: up over a fifth of a second, held there.)
      const double lean = o.curl > 0 && held_[s] ? std::clamp((age_[s] - 0.09) / 0.2, 0.0, 1.0) : 0.0;
      static const bool kChordBend = knob("PJ_GUITAR_CHORDBEND", 1) > 0;
      const bool bends = kChordBend ? (bendSet_ >> s & 1) != 0 : s == bendString_;
      const double pushed = (bends ? 200 * roll_ : 0.0) + o.curl * lean * lean * (3 - 2 * lean);
      // (A file's mod wheel, General MIDI's vibrato, on a held fretted string: up to PJ_JAZZ_WHEEL cents
      // at the full wheel (20: a jazz player's finger is shallow, the plan's own 6-12; 0: not read, as
      // before 2026-12-04), the deeper of it and the plan's.)
      static const double kWheel = knob("PJ_JAZZ_WHEEL", 20.0);
      wheelC_[s] += ((held_[s] && fret_[s] > 0 ? kWheel * std::max(modWheel_, flutter_) : 0.0) - wheelC_[s]) * std::min(1.0, dt / 0.06);
      if (vib_[s] <= 0 && std::fabs(pushed) < 0.5 && wheelC_[s] < 0.5) { if (vibW_[s].turns() != 0) { g.bend(s, 0); vibW_[s].setAngle(0); } continue; }
      vibW_[s].turn(dt, 5.2);  // (the finger's wheel, vibwheel.h: from the note upwards and back, a turn a push)
      g.bend(s, pushed + std::max(vib_[s] * (o.on ? o.vib : 6.0), wheelC_[s]) * (0.5 - 0.5 * vibW_[s].re()));
    }
    for (size_t j = 0; j < due_.size();) {
      if ((due_[j].in -= dt) > 0) { ++j; continue; }
      const Due d = due_[j];
      due_.erase(due_.begin() + j);
      const Touch& t = d.t;
      if (d.kind == kPick || d.kind == kDead || d.kind == kThumb || d.kind == kFingers || d.kind == kHarm || d.kind == kHammer)  // (-out_mp4)
        plucked(d.string, d.kind == kThumb ? PluckTouch::kThumb : d.kind == kFingers ? PluckTouch::kFingers : d.kind == kHammer ? PluckTouch::kLeft : PluckTouch::kPick,
                std::cos(t.angle) < 0 ? -1 : 1, d.kind == kDead ? PluckTouch::kDead : PluckTouch::kPlain);
      switch (d.kind) {
        case kPick:
          g.fret(d.string, d.fret);
          g.pickContact(d.string, t.depth, t.from, t.angle, t.push, t.slip, stiff_, 0, tipW_ * t.tip);
          break;
        case kThumb:
          // The thumb's pad (6.6): 14 mm of flesh, slow on and slow off.
          g.fret(d.string, d.fret);
          g.pluckPad(d.string, t.depth, t.from, 0.4, 0.014, 0.004, 0.0018);
          break;
        case kFingers:
          g.fret(d.string, d.fret);
          if (pure_[d.string] != 0) g.bend(d.string, pure_[d.string]);
          // (The thumb's broad pad on the wound strings; the fingertips narrower, quicker, drawn up and out: brighter.)
          if (d.string <= 2) g.pluckPad(d.string, t.depth * 1.1, t.from, 0.55, 0.012, 0.0035, 0.0014 - 0.0004 * std::min(1.0, t.depth / 2e-3));
          else g.pluckPad(d.string, t.depth * 1.1, 0.95 * t.from, 0.8, 0.007, 0.0024, 0.0009 - 0.0003 * std::min(1.0, t.depth / 2e-3));
          break;
        case kHammer:
          // The finger comes down on the fret (or pulls off it): the string, still sounding, now
          // this long; the finger's tap a light stroke at its end.
          g.fret(d.string, d.fret);
          g.pick(d.string, t.depth, t.from, 1.4, 0.0012, 0.01);
          break;
        case kHarm:
          g.fret(d.string, d.fret);
          harmonicGesture(g, d.string, d.fret, d.n, t.depth, t.from, t.angle, t.push, 1.0, d.fret == 0, rng_);
          break;
        case kGlide:
          g.damp(d.string, 0);  // (the finger stays down; what is heard is the string's own sound, moved: render())
          break;
        case kDead:
          g.fret(d.string, d.fret);
          g.pickContact(d.string, 0.5 * t.depth, t.from, t.angle, t.push, t.slip, stiff_, 0, tipW_);
          g.damp(d.string, d.dampRate);
          break;
        case kRelease:
          if (held_[d.string]) break;  // (struck again meanwhile)
          if (d.n > 0) {
            // (The finger lifting: the string that still swings hard ticks on the fret, a hard one twice.)
            const double swing = g.modeAmp(d.string, 1), k = std::clamp(swing / 0.25, 0.0, 1.6);
            const double tick = d.n == 2 ? 0.4 * k * t.depth : k * t.depth;
            if (tick > 1e-7) g.pick(d.string, tick, 0.02, 1.2, 0.0008, 0.008);
            letGo(d.string, 0, d.n == 2);
            if (k > 1 && d.n == 1 && ur() < 0.3) { Touch again = t; again.depth = 0.4 * tick; due_.push_back({0.006 + 0.004 * ur(), kTick, d.string, 0, again, 0, 26}); }
            break;
          }
          if (t.depth > 0) g.pick(d.string, t.depth, 0.02, 1.2, 0.0008, 0.008);
          g.damp(d.string, d.dampRate);
          break;
        case kTick:
          if (held_[d.string] || !let_[d.string].on) break;
          g.pick(d.string, t.depth, 0.02, 1.2, 0.0008, 0.008);
          g.damp(d.string, d.dampRate);
          break;
        case kDamp:
          if (age_[d.string] >= 0.8 * d.t.push) g.damp(d.string, d.dampRate);  // (unless struck again since)
          break;
      }
      if (d.dampAfter > 0 && d.kind != kDead && d.kind != kRelease) {
        // (A ghost: the damping comes after the stroke.)
        Touch t2{};
        t2.push = d.dampAfter;  // (its age by then)
        due_.push_back({d.dampAfter, kDamp, d.string, d.fret, t2, 0, d.dampRate});
      }
    }
    m_.process(out + i, m);
    if (lightGain_ != 1)
      for (int q = 0; q < m; ++q) out[i + q] *= lightGain_;
  }
  blowing_ = !g.asleep() || !due_.empty() || !asked_.empty();
}

}  // namespace pajupilli
