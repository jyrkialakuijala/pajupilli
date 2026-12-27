// A soloist over the beat. It looks 32 bars ahead, works out the next 8 bars note by note, and does it all over again at every step, as
// everything may have changed meanwhile: a window sliding over the music, in phrases of 4 bars (64 steps): a form
// A A B A is 16 bars.
//
// What carries it is one difference equation, a phrase a step (Soloist::stepped):
//   y[n+1] = (1 - leak) y[n] + C y[n] + g arc[n+1] + push[n+1] + away(y[n], y as this material was last played)
// y is how a phrase is played, each -1 .. 1: late, loud, bright, touch (picked by the bridge .. slurred at the neck), grit, bend,
// climax, ending, tension, vibrato. C couples them (louder is also brighter and dirtier), arc is the 32 bars' rise and fall, away sees to it that
// what comes back never comes back played the same. Boredom and the weights of the rules are leaky integrators beside it: a rule that was
// badly kept weighs more in the next phrase. The pushes are the control: they and the plan are what is searched for.
//
// The plan, a kind a phrase: new; from 4, 8, 16 or 32 bars ago, as it was or as a dual (backwards, upside down, moved); a form A A B A
// with B a dual of A or new; a pause of 2 bars, then a new idea; a riser, after which it begins somewhere else. A plan is good (costOf) if what returns is played
// anew, the intensity follows the arc, boredom is neither too high nor too low, and nothing is pushed hard: pooled over the 32 bars by a
// 3-norm.
//
// The notes of the next 8 bars are improved by small changes, by six rules (Side), weighted and pooled by a 3-norm:
//   the notes' lengths, and the intervals between them, follow Zipf's law (Law), counted over the phrases before too;
//   harmony: strong and long notes rub against the chord as much as the tension there asks, which is nothing at a phrase's end;
//   the arch: a phrase has a centre, a long note on a beat near its middle; the line climbs to it by small steps and comes down to rest;
//   the plan: as like its model as it should be, and a new one unlike all of the past;
//   the line: leaps answered, one highest note, no note over and over, an end on a restful note.
// Every rule has its exceptions: now and then a phrase may break one of them.
// It keeps in degrees of the scale. Dice: next() 64 bits, unit() 0 .. 1 (src/rng.h's xoshiro256**).
#pragma once

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace beatbox {

struct SoloNote { int step, len, degree; float v; bool slide; };
using Phrase = std::vector<SoloNote>;
enum SoloKind { kNew, kAgo, kHomeA, kDualB, kPause, kRiser, kWild, kHeld, kSoloKinds };  // (kWild: clusters and glissandos, no melody; kHeld: one high note over them)
enum SoloDual { kAsItWas, kBackwards, kMirrored, kMoved };
struct SoloPlan { int kind = kNew, ago = 0, dual = kAsItWas, by = 0; };  // (ago: in phrases, for a form's too: how far back its A is; by: degrees moved)
enum Feel { kFeelLate, kFeelLoud, kFeelBright, kFeelTouch, kFeelGrit, kFeelBend, kFeelClimax, kFeelEnding, kFeelTension, kFeelVibrato, kFeels };
using Reading = std::array<float, kFeels>;
struct Gesture { int step, len; float from, to; int wide, wider; bool whites, upper; };  // an arm on the keys: from .. to along the manual (0 .. 1), its width in semitones at the start and the end
enum Pull { kUp, kUpAndBack, kLetDown, kCurl };  // how a string is pulled: into the note; into it and back; struck pulled and let down; a little, slowly, all through it
struct Touch { float late = 0, v = 0.7f, hold = 1, bend = 0, tension = 0, shake = 0, rate = 5.2f, wait = 0.25f, curl = 0; Pull pull = kUp; bool slur = false, climax = false; Reading feel{}; };  // how one note is played: s behind, its level, x its length, 0 .. 1 bent into, 0 .. 1 how much it should rub; the vibrato's depth 0 .. 1, its rate (Hz) and when it sets in (s); the curl in cents

template <class Dice> class Soloist {
 public:
  static constexpr int kLong = 64, kSizes = 8, kWindow = 8, kNear = 2, kRules = 6;  // (phrases: 32 bars planned, 8 worked out)
  struct Law { double usual = 2, lengths = 1.25, intervals = 1.25; };  // Zipf's, the k-th in 1 / k^s: the length that comes first, in steps; s of the lengths and of the intervals (0: all alike, 3: nearly always the first)
  using Side = std::array<float, kRules>;  // the rules' errors: lengths, intervals, harmony, plan, line, arch
  struct Frame { int centre = 36, up = 1; };  // the step a phrase leads to, and leaves; 1: from below, -1: from above (one upside down)
  struct Slot { SoloPlan plan; bool form = false, made = false, heard = false; int home = 0, breaks = -1; Reading push{}; std::array<float, kSoloKinds> taste{}; Phrase notes, model; std::vector<Gesture> arms; float like = 0.8f; Frame frame; float fits[kLong][18] = {}; };
  Dice rng;
  Law law;
  float restless = 0.5f, drive = 0.5f, vary = 0.5f;  // (vary: how differently what comes back is played, 0 .. 1)
  float strings = 0;  // (1: strings to pull, which is as usual as striking them)
  float linger = 0, wild = 0;  // (long notes from the beats on, over what the law has of them; how often it leaves melody alone: an organ's, 0 never)
  Phrase now;
  std::vector<Touch> touch;  // (the notes' of now)
  std::vector<Gesture> arms;
  SoloPlan way;
  Reading feel{};
  Side weight{};
  float bored = 0;

  Soloist() : slots_(kWindow) { restart(); }
  void restart() {
    past_.clear(), now.clear(), touch.clear(), arms.clear(), way = {}, feel = {}, bored = 0, count_ = 0, home_ = 0, begun_ = false;
    weight.fill(1), didLength_.fill(0), didInterval_.fill(0);
  }
  bool begun() const { return begun_; }
  // The window as it stands at the start: a plan for 32 bars. Then hear() for the first phrases, think(), and take().
  void begin(int octave) {
    octave_ = octave, begun_ = true;
    for (int j = 0; j < kWindow; ++j) append(j);
    search(600);
  }
  // Degrees in an octave: with another scale all that is worked out is worked out again.
  void setOctave(int octave) { if (octave != octave_) { octave_ = octave; for (Slot& s : slots_) s.made = false; } }
  // What the harmony will be in the j-th phrase from now (0: the next): fits(step, degree), 0 rubs .. 1 the chord's own.
  template <class Fits> void hear(int j, const Fits& fits) {
    for (int s = 0; s < kLong; ++s) for (int d = 0; d < kReach; ++d) slots_[j].fits[s][d] = fits(s, d + kLowest);
    slots_[j].heard = true;
  }
  void think(int notes, int plans) {
    wish(wantLength_, true), wish(wantInterval_, false);
    if (wild <= 0) for (Slot& s : slots_) if (s.plan.kind >= kWild) s.plan = {}, s.made = false;
    search(plans);
    for (int j = 0; j < kNear; ++j) if (!slots_[j].made && !work(j)) break;
    const double u = rng.unit();
    improve(u < 0.55 ? 0 : 1, notes);
  }
  // The next phrase becomes the one to play, and the window moves on.
  const Phrase& take() {
    if (!slots_[0].made) work(0);
    Slot& s = slots_[0];
    if (!s.made) s.plan = {kPause, 0, 0, 0}, s.notes.clear(), s.arms.clear();
    now = s.notes, arms = s.arms, way = s.plan;
    const float like = likeness(0);
    feel = stepped(feel, lastTime(0, nullptr), s.push, arc(0));
    if (free(way.kind) && now.size() > 1) {
      weight = weighed(weight, sides(0, now));
      for (int k = 0; k < kSizes; ++k) didLength_[k] *= kKeep, didInterval_[k] *= kKeep;
      count(now, didLength_, didInterval_);
    }
    bored = way.kind == kRiser ? 0 : bored + boredRate() * (like - bored);
    home_ = s.home, frame_ = s.frame;
    perform();
    past_.push_back({now, feel, free(way.kind), s.frame});
    if (past_.size() > kWindow) past_.erase(past_.begin());
    std::rotate(slots_.begin(), slots_.begin() + 1, slots_.end());
    ++count_, append(kWindow - 1);
    for (int j = 0; j < kNear; ++j) slots_[j].heard = false;  // (heard again before it is needed: hear())
    return now;
  }
  const SoloPlan& planned(int j) const { return slots_[j].plan; }
  // The equation, one phrase on. `last`: how this material was played the last time (nullptr: it is new).
  Reading stepped(const Reading& y, const Reading* last, const Reading& push, float arc) const {
    //                               late   loud  bright touch  grit  bend  climax ending tension vibrato
    static constexpr float kArc[] = {-0.08f, 0.22f, 0.12f, 0, 0.18f, 0.10f, 0.20f, 0.05f, 0.20f, 0.15f};
    Reading z;
    for (int k = 0; k < kFeels; ++k) z[k] = (1 - kLeak) * y[k] + kArc[k] * arc + push[k];
    z[kFeelLoud] -= 0.08f * y[kFeelLate], z[kFeelBright] += 0.10f * y[kFeelLoud] - 0.08f * y[kFeelTouch], z[kFeelGrit] += 0.10f * y[kFeelLoud] + 0.06f * y[kFeelTension];
    z[kFeelLate] += 0.06f * y[kFeelTouch], z[kFeelClimax] += 0.08f * y[kFeelBend], z[kFeelBend] += 0.08f * y[kFeelTension], z[kFeelVibrato] += 0.08f * y[kFeelTension] + 0.05f * y[kFeelClimax];
    if (last) {  // pushed off from the last time, the harder the nearer to it
      const float d = apart(z, *last), by = 1.6f * vary * std::exp(-d * d / 0.8f) / std::max(d, 0.05f);
      for (int k = 0; k < kFeels; ++k) z[k] += by * (z[k] - (*last)[k]);
    }
    for (float& x : z) x = std::clamp(x, -1.0f, 1.0f);
    return z;
  }
  static float apart(const Reading& a, const Reading& b) { float s = 0; for (int k = 0; k < kFeels; ++k) s += (a[k] - b[k]) * (a[k] - b[k]); return std::sqrt(s); }
  // How much of a is in b: notes at the same step, reached by the same interval.
  static float alike(const Phrase& a, const Phrase& b) {
    if (a.empty() || b.empty()) return 0;
    int same = 0;
    for (size_t i = 0, j = 0; i < a.size() && j < b.size();) {
      if (a[i].step < b[j].step) { ++i; continue; }
      if (a[i].step > b[j].step) { ++j; continue; }
      same += i && j ? a[i].degree - a[i - 1].degree == b[j].degree - b[j - 1].degree : a[i].degree == b[j].degree;
      ++i, ++j;
    }
    return float(same) / float(std::max(a.size(), b.size()));
  }
  float cost() const { return costOf(); }  // (of the 32 bars as planned)
  float lastApart = 0;                     // (how far from the last time the phrase now is played; 0: it is new)

 private:
  static constexpr int kLowest = -2, kReach = 18;
  static constexpr float kKeep = 0.5f, kLeak = 0.5f;  // (the counts of the phrases before, leaked; the equation's leak)
  static constexpr int kLengths[kSizes] = {1, 2, 3, 4, 6, 8, 12, 16};
  static constexpr int kIntervals[kSizes] = {1, 2, 0, 3, 4, 7, 5, 6};  // by rank
  using Counts = std::array<float, kSizes>;
  struct Played { Phrase notes; Reading feel; bool fine; Frame frame; };  // (fine: a melody, to go back to)
  bool chance(double p) { return rng.unit() < p; }
  int pick(int n) { return std::min(n - 1, int(n * rng.unit())); }
  float normal() { double s = 0; for (int k = 0; k < 6; ++k) s += rng.unit(); return float((s - 3) * 1.414); }
  int lowest() const { return -1; }
  int highest() const { return 2 * octave_ - octave_ / 3; }
  float middle(int j) const { return 0.7f * float(octave_) + float(slots_[j].home); }
  static bool free(int kind) { return kind <= kPause; }  // (a melody, to be worked on)
  float boredRate() const { return 0.5f + 0.4f * restless; }
  int phase(int j) const { return (count_ + j) & 3; }                 // (in its 16 bars)
  float arc(int j) const { const float p = float((count_ + j) & 7) / 8; return p < 0.78f ? -0.7f + 1.7f * p / 0.78f : 1 - 1.7f * (p - 0.78f) / 0.22f; }  // (low, highest in bar 25, low again)

  static int sizeOf(int len) { int k = 0; while (k < kSizes - 1 && kLengths[k] < len) ++k; return k; }
  void wish(Counts& want, bool lengths) const {  // what the law asks of each size
    int order[kSizes];
    for (int k = 0; k < kSizes; ++k) order[k] = k;
    if (lengths) {  // the usual one first, then by how far from it: an octave of length is one step away, a dotted one half a step more, a shorter one a little more: a line would rather linger than scribble
      auto away = [&](int k) { return std::fabs(std::log2(double(kLengths[k]) / law.usual)) + (kLengths[k] < law.usual ? 0.2 : 0) + (kLengths[k] % 3 == 0 ? 0.5 : 0); };
      std::stable_sort(order, order + kSizes, [&](int x, int y) { return away(x) < away(y); });
    }
    double sum = 0;
    for (int k = 0; k < kSizes; ++k) sum += std::pow(k + 1, -(lengths ? law.lengths : law.intervals));
    for (int k = 0; k < kSizes; ++k) want[size_t(lengths ? order[k] : kIntervals[k])] = float(std::pow(k + 1, -(lengths ? law.lengths : law.intervals)) / sum);
    if (lengths) for (size_t k = 0; k < kSizes; ++k) want[k] = (1 - 0.3f * linger) * want[k] + 0.3f * linger * (k == 5 ? 0.45f : k == 6 ? 0.2f : k == 7 ? 0.35f : 0);
  }
  static void count(const Phrase& p, Counts& len, Counts& step) {
    for (size_t i = 0; i < p.size(); ++i) { ++len[size_t(sizeOf(p[i].len))]; if (i) ++step[size_t(std::min(kSizes - 1, std::abs(p[i].degree - p[i - 1].degree)))]; }
  }
  static float off(const Counts& did, const Counts& want) {  // how far the counts are from the law: half the sum of the differences, 0 .. 1
    float n = 1e-6f, d = 0;
    for (float x : did) n += x;
    for (size_t k = 0; k < kSizes; ++k) d += std::fabs(did[k] / n - want[k]);
    return 0.5f * d;
  }
  int drawn(const Counts& want, int room) {  // a size by the law, of those that fit
    float sum = 0;
    for (int k = 0; k < kSizes; ++k) if (!room || kLengths[k] <= room) sum += want[size_t(k)];
    float x = float(rng.unit()) * sum;
    int got = 0;
    for (int k = 0; k < kSizes; ++k) if (!room || kLengths[k] <= room) { got = k; if ((x -= want[size_t(k)]) <= 0) break; }
    return got;
  }

  // ---- the plan: 32 bars
  static SoloPlan formPlan(int phase, int dual, int by) { return phase == 0 ? SoloPlan{} : phase == 2 ? SoloPlan{kDualB, dual ? 2 : 0, dual, by} : SoloPlan{kHomeA, phase, 0, 0}; }
  int moved() { static constexpr int kBy[5] = {3, 2, -3, 4, -2}; return kBy[pick(5)]; }
  SoloPlan somePlan(int j) {
    const double u = rng.unit();
    if (u < 0.05) return {kPause, 0, 0, 0};
    if (wild > 0 && u > 0.88) return {chance(0.5) ? kWild : kHeld, 0, 0, 0};
    if (u < 0.55 && phase(j) == 3) return {kRiser, 0, 0, 0};
    if (u < 0.6) return {kAgo, 1 << pick(4), chance(0.4) ? 1 + pick(3) : 0, moved()};  // (4, 8, 16, 32 bars)
    return {};
  }
  void append(int j) {
    Slot& s = slots_[size_t(j)];
    s = {};
    for (float& p : s.push) p = 0.30f * vary * normal();
    for (float& t : s.taste) t = 0.25f * float(rng.unit());
    s.frame = {4 * (8 + pick(4)), 1};
    if (chance(0.25)) s.breaks = pick(kRules);
    const int ph = phase(j);
    s.form = ph && j >= ph ? slots_[size_t(j - ph)].form : ph == 0 && chance(0.3);
    if (ph > j) s.form = false;
    s.plan = s.form ? formPlan(ph, ph == 2 ? pick(4) : 0, moved()) : somePlan(j);
  }
  bool sourceFine(int j) const {  // is there something to go back to
    const int from = j - slots_[size_t(j)].plan.ago;
    if (from >= 0) return free(slots_[size_t(from)].plan.kind);
    return -from <= int(past_.size()) && past_[past_.size() - size_t(-from)].fine && past_[past_.size() - size_t(-from)].notes.size() >= 3;
  }
  float likeness(int j) const { const SoloPlan& p = slots_[size_t(j)].plan; return !p.ago ? 0.15f : p.dual ? 0.5f : p.ago > 2 ? 0.7f : 0.9f; }
  const Reading* lastTime(int j, const Reading* ahead) const {
    const int ago = slots_[size_t(j)].plan.ago, from = j - ago;
    if (!ago) return nullptr;
    if (from >= 0) return ahead ? &ahead[from] : nullptr;
    return -from <= int(past_.size()) ? &past_[past_.size() - size_t(-from)].feel : nullptr;
  }
  float costOf() const {  // the equation run through the window
    Reading y = feel, all[kWindow];
    float b = bored, sum = 0;
    int was = 0;
    float share[6] = {};  // (of the new, what comes back, the forms, the pauses, the risers, the wild ones)
    const float likes = 0.62f - 0.4f * restless;
    for (int j = 0; j < kWindow; ++j) {
      const Slot& s = slots_[size_t(j)];
      const float up = arc(j);
      const Reading* last = lastTime(j, all);
      y = all[j] = stepped(y, last, s.push, up);
      float c = 0.3f + s.taste[size_t(s.plan.kind)];
      if (last) { const float miss = std::max(0.0f, 1.4f * vary - apart(y, *last)); c += 0.8f * miss * miss; }
      if (s.plan.ago && !sourceFine(j)) c += 3;
      if (s.plan.ago && s.plan.ago == was && !s.form) c += 0.2f;
      was = s.plan.ago;
      const float strength = (y[kFeelLoud] + y[kFeelGrit] + y[kFeelClimax] + y[kFeelTension]) / 4;
      c += 0.6f * (strength - 0.6f * up) * (strength - 0.6f * up);
      for (int k = 0; k < kFeels; ++k) { const float over = std::fabs(y[k]) - 0.85f; c += 0.25f * s.push[k] * s.push[k] + (over > 0 ? 4 * over * over : 0); }
      ++share[s.form ? 2 : s.plan.kind == kNew ? 0 : s.plan.kind == kAgo ? 1 : s.plan.kind == kPause ? 3 : s.plan.kind == kRiser ? 4 : 5];
      if (s.plan.kind >= kWild) c += std::max(0.0f, -0.4f * up);
      if (s.plan.kind == kPause) c += 0.12f + std::max(0.0f, 0.3f * up);
      if (s.plan.kind == kRiser) c += std::max(0.0f, 0.15f - 0.5f * b), b = 0;
      else b += boredRate() * (likeness(j) - b);
      c += 1.2f * (b - likes) * (b - likes);
      sum += c * c * c;
    }
    const float kShare[6] = {1.7f - 0.7f * wild, 1.5f - 0.7f * wild, 3.2f - 0.1f * wild, 0.8f, 0.8f, 1.5f * wild};  // (of the 8; the more restless, the more new)
    float miss = 0;
    for (int k = 0; k < 6; ++k) miss += std::fabs(share[k] - kShare[k] - (k == 0 ? 1 : k == 1 ? -1 : 0) * 2 * (restless - 0.5f));
    return std::cbrt(sum / kWindow) + 0.1f * miss;
  }
  void search(int tries) {  // the pushes anywhere in the window; the kinds only beyond the 8 bars worked out, or where nothing is yet
    float best = costOf();
    for (int t = 0; t < tries; ++t) {
      const int j = pick(kWindow), ph = phase(j);
      const bool open = j >= kNear || !slots_[size_t(j)].made;
      if (!open || chance(0.6)) {
        float& p = slots_[size_t(j)].push[size_t(pick(kFeels))];
        const float was = p;
        p += 0.25f * normal();
        const float c = costOf();
        if (c <= best) best = c; else p = was;
      } else if (ph == 0 && j + 3 < kWindow && chance(0.3)) {  // a form instead of four free ones, or the other way
        SoloPlan was[4];
        const bool form = slots_[size_t(j)].form;
        for (int k = 0; k < 4; ++k) {
          Slot& s = slots_[size_t(j + k)];
          was[k] = s.plan, s.form = !form, s.plan = form ? somePlan(j + k) : formPlan(k, pick(4), moved());
        }
        const float c = costOf() + (form ? 0.0f : 0.02f);
        if (c <= best) best = c; else for (int k = 0; k < 4; ++k) slots_[size_t(j + k)].plan = was[k], slots_[size_t(j + k)].form = form;
      } else if (!slots_[size_t(j)].form) {
        SoloPlan& p = slots_[size_t(j)].plan;
        const SoloPlan was = p;
        p = somePlan(j);
        const float c = costOf();
        if (c <= best) best = c; else p = was;
      }
    }
  }

  // ---- the notes: the next 8 bars
  const Phrase* source(int j) const {
    const int ago = slots_[size_t(j)].plan.ago, from = j - ago;
    if (!ago) return nullptr;
    if (from >= 0) return slots_[size_t(from)].made ? &slots_[size_t(from)].notes : nullptr;
    return -from <= int(past_.size()) && past_[past_.size() - size_t(-from)].fine ? &past_[past_.size() - size_t(-from)].notes : nullptr;
  }
  Frame framed(int j) const {  // the model's centre, where the dual has it
    const Slot& s = slots_[size_t(j)];
    const int from = j - s.plan.ago;
    const Phrase& b = *source(j);
    Frame f = from >= 0 ? slots_[size_t(from)].frame : past_[past_.size() - size_t(-from)].frame;
    if (s.plan.dual == kMirrored) f.up = -f.up;
    if (s.plan.dual == kBackwards) {
      int len = 0;
      for (const SoloNote& n : b) if (n.step <= f.centre) len = n.len;
      f.centre = std::clamp(std::max(kLong - 2, b.back().step + b.back().len) - f.centre - len, 8, kLong - 12);
    }
    return f;
  }
  float goal(int j, int step) const {  // where the line should be: up to the centre, slowly at first, and down to rest
    const Frame& f = slots_[size_t(j)].frame;
    const float o = float(octave_), x = step < f.centre ? float(step) / float(f.centre) : 1 - float(step - f.centre) / float(kLong - 6 - f.centre), a = std::clamp(x, 0.0f, 1.0f);
    return middle(j) + float(f.up) * o * (0.85f * (step < f.centre ? a * (0.5f + 0.5f * a) : a) - 0.32f);
  }
  bool work(int j) {  // the phrase as it comes, to be improved
    Slot& s = slots_[size_t(j)];
    if (!s.heard) return false;
    s.home = j ? slots_[size_t(j - 1)].home : home_;
    if (j ? slots_[size_t(j - 1)].plan.kind == kRiser : way.kind == kRiser && count_) s.home = (s.home == 0 ? (chance(0.5) ? 1 : -1) : 0) * (octave_ / 3);  // (somewhere else)
    s.notes.clear(), s.model.clear(), s.arms.clear();
    if (s.plan.ago) {
      const Phrase* p = source(j);
      if (!p || p->size() < 3) s.plan = {}, s.form = false;
      else s.frame = framed(j), s.model = s.notes = dual(*p, s.plan, j), s.like = s.plan.kind == kHomeA ? 0.8f : s.plan.kind == kDualB ? 0.85f : 0.9f - 0.3f * restless;
    }
    if (s.plan.kind == kRiser) riser(s.notes);
    else if (s.plan.kind >= kWild) storm(j);
    else if (s.plan.kind == kNew || s.plan.kind == kPause || (s.plan.kind == kDualB && !s.plan.ago)) invent(j);
    return s.made = true;
  }
  float tensionAt(int j, int step, int last) const {  // it builds up through a phrase and is gone at its last note
    const float most = 0.30f + 0.30f * slots_[size_t(j)].push[kFeelTension] + 0.25f * feel[kFeelTension];
    const int c = std::min(slots_[size_t(j)].frame.centre, last);
    return std::max(0.0f, most) * (step <= c ? float(step) / float(std::max(c, 1)) : float(last - step) / float(last - c));
  }
  Side sides(int j, const Phrase& p) const {
    const Slot& s = slots_[size_t(j)];
    Side e{};
    if (p.empty()) return e;
    Counts len = beforeLength_, step = beforeInterval_;
    if (j != before_) len = didLength_, step = didInterval_;
    count(p, len, step);
    e[0] = off(len, wantLength_), e[1] = off(step, wantInterval_);
    float rub = 0, all = 0;
    for (const SoloNote& n : p) { const float w = ((n.step & 3) == 0 ? 1 : (n.step & 1) ? 0.3f : 0.6f) * (n.len >= 4 ? 1.6f : 1) + (&n == &p.back() ? 1.5f : 0); all += w, rub += w * std::fabs(1 - s.fits[n.step][n.degree - kLowest] - tensionAt(j, n.step, p.back().step)); }
    e[2] = 1.6f * rub / all;
    if (s.model.empty()) {
      for (const Played& q : past_) e[3] = std::max(e[3], alike(p, q.notes));
      for (int k = 0; k < j; ++k) e[3] = std::max(e[3], alike(p, slots_[size_t(k)].notes));
    } else e[3] = 1.6f * std::fabs(alike(p, s.model) - s.like);
    int top = -99, tops = 0, leaps = 0, again = 0;
    for (size_t i = 0; i < p.size(); ++i) {
      if (p[i].degree > top) top = p[i].degree, tops = 1;
      else if (p[i].degree == top && p[i - 1].degree != top) ++tops;
      if (i && i + 1 < p.size()) {
        const int a = p[i].degree - p[i - 1].degree, b = p[i + 1].degree - p[i].degree;
        leaps += std::abs(a) >= 4 && (a > 0) == (b > 0) && b != 0, again += a == 0 && b == 0;
      }
    }
    const int last = ((p.back().degree % octave_) + octave_) % octave_;
    const float rest = last == 0 ? 0 : s.plan.kind == kDualB || last == 2 || last == (octave_ == 7 ? 4 : 3) ? 0.15f : 0.4f;  // (B may stay open)
    float mean = 0;
    for (const SoloNote& n : p) mean += float(n.degree) / float(p.size());
    float adrift = 0;  // (the long ones linger from a beat on)
    for (const SoloNote& n : p) adrift += n.len >= 6 && (n.step & 3) ? 1 : 0;
    e[4] = 4 * adrift / float(p.size()) + rest + 0.12f * float(std::min(tops - 1, 3)) + 1.5f * float(leaps + again) / float(p.size()) + 0.5f * std::max(0.0f, std::fabs(mean - middle(j)) / float(octave_) - 0.35f);
    // the arch: near the line's goal; the centre is there, long, and nothing goes beyond it; the line goes on where it is going
    const Frame& f = s.frame;
    float far = 0, beyond = 0;
    int turns = 0, dir = 0, centre = -1;
    for (size_t i = 0; i < p.size(); ++i) {
      far += std::max(0.0f, std::fabs(float(p[i].degree) - goal(j, p[i].step)) - 1) / float(p.size());
      if (p[i].step == f.centre) centre = int(i);
      if (i) if (const int d = p[i].degree - p[i - 1].degree; d) turns += dir * d < 0, dir = d > 0 ? 1 : -1;
    }
    if (centre >= 0) for (const SoloNote& n : p) beyond = std::max(beyond, float(f.up * (n.degree - p[size_t(centre)].degree)));
    e[5] = 1.4f * far / float(octave_) + (centre < 0 ? 0.5f : p[size_t(centre)].len < 6 ? 0.3f : 0) + 0.12f * std::min(beyond, 3.0f) + 1.2f * std::max(0.0f, float(turns) / float(p.size()) - 0.25f) + (p.back().len < 4 ? 0.15f : 0);
    return e;
  }
  static Side weighed(const Side& w, const Side& e) {  // the badly kept rules weigh more in the next phrase, leaking back to 1
    float mean = 1e-3f;
    for (float x : e) mean += x / kRules;
    Side z;
    for (size_t k = 0; k < kRules; ++k) z[k] = std::clamp(w[k] + 0.12f * (e[k] / mean - 1) - 0.25f * (w[k] - 1), 0.5f, 2.0f);
    return z;
  }
  float pooled(const Side& e, const Side& w, int breaks) const {
    static constexpr float kHow[kRules] = {1, 1, 1.1f, 1.2f, 0.8f, 1.1f};
    float s = 0;
    for (int k = 0; k < kRules; ++k) { const float x = kHow[k] * w[size_t(k)] * (k == breaks ? 0.3f : 1) * e[size_t(k)]; s += x * x * x; }
    return std::cbrt(s);
  }
  void improve(int j, int tries) {
    Slot& s = slots_[size_t(j)];
    if (!s.made || !s.heard || !free(s.plan.kind) || s.notes.size() < 2) return;
    // what comes before it in the window: the counts, the rules' weights, and its model, which may have changed
    Side w = weight;
    before_ = -1;
    Counts len = didLength_, step = didInterval_;
    for (int k = 0; k < j; ++k) if (slots_[size_t(k)].made && free(slots_[size_t(k)].plan.kind)) {
      for (size_t i = 0; i < kSizes; ++i) len[i] *= kKeep, step[i] *= kKeep;
      count(slots_[size_t(k)].notes, len, step);
    }
    for (size_t i = 0; i < kSizes; ++i) len[i] *= kKeep, step[i] *= kKeep;
    beforeLength_ = len, beforeInterval_ = step, before_ = j;
    if (s.plan.ago && s.plan.ago <= j) {
      if (const Phrase* p = source(j)) { s.frame = framed(j), s.model = dual(*p, s.plan, j); if (alike(s.notes, s.model) < s.like - 0.35f) s.notes = s.model; }
    }
    float best = pooled(sides(j, s.notes), w, s.breaks);
    for (int k = 0; k < tries; ++k) {
      trial_ = s.notes;
      if (!change(trial_)) continue;
      const float e = pooled(sides(j, trial_), w, s.breaks);
      if (e < best) best = e, std::swap(s.notes, trial_);
    }
    before_ = -1;
  }
  Phrase dual(Phrase b, const SoloPlan& p, int j) const {
    if (b.empty()) return b;
    if (p.dual == kBackwards) {
      const int end = std::max(kLong - 2, b.back().step + b.back().len);
      std::reverse(b.begin(), b.end());
      for (SoloNote& n : b) n.step = end - n.step - n.len, n.slide = false;
    } else if (p.dual == kMirrored) {
      const int about = b[0].degree;
      for (SoloNote& n : b) n.degree = 2 * about - n.degree;
    } else if (p.dual == kMoved) {
      for (SoloNote& n : b) n.degree += p.by;
    }
    float mean = 0;  // whole octaves up or down until it is where the instrument is good; what is still out, folded in
    for (const SoloNote& n : b) mean += float(n.degree) / float(b.size());
    const int by = -octave_ * int(std::lround((mean - middle(j)) / float(octave_)));
    for (SoloNote& n : b) { n.degree += by; while (n.degree < lowest()) n.degree += octave_; while (n.degree > highest()) n.degree -= octave_; }
    return b;
  }
  void riser(Phrase& p) const {  // up through the scale, ever quicker and louder, to the last step
    static constexpr int kIn[16] = {8, 8, 8, 8, 4, 4, 4, 4, 2, 2, 2, 2, 2, 2, 2, 2};
    int d = -1, s = 0;
    for (int k = 0; k < 16; ++k) p.push_back({s, kIn[k], std::min(highest(), d), 0.45f + 0.5f * float(s) / kLong, k > 0}), s += kIn[k], ++d;
  }
  void invent(int j) {  // its rhythm first, then the line along it
    Slot& z = slots_[size_t(j)];
    Phrase& p = z.notes;
    const Phrase& was = j ? slots_[size_t(j - 1)].notes : now;
    const bool rests = z.plan.kind == kPause;
    if (rests) z.frame = {44 + 4 * pick(2), 1};
    const int first = pick(3) * 2 + (rests ? kLong / 2 : 0), end = kLong - 6 + pick(5), c = z.frame.centre;  // (it comes in after the beat, and breathes at the end)
    bool half = rests;
    const double rest = 0.22 - 0.16 * drive;
    int len = 0;
    auto add = [&](int s, int n) { p.push_back({s, n, 0, ((s & 3) == 0 ? 0.74f : 0.62f) + 0.12f * float(rng.unit()), false}); };
    for (int s = first; s < end;) {
      if (!len || len > end - s || !chance(0.35)) len = kLengths[drawn(wantLength_, end - s)];  // (the same again now and then: runs, with the law as it is)
      if (len >= 8 && (s & 3)) len = 4 - (s & 3) == 3 ? 3 : 4 - (s & 3);  // (up to the beat first)
      add(s, len), s += len;
      if (chance(rest)) s += (s & 1) ? 1 : 2;  // (a breath, back on to the eighths)
      auto again = [&](int by, int upTo) {  // the same rhythm answers, so many steps later
        const size_t n = p.size();
        for (size_t i = 0; i < n; ++i) { const int at = p[i].step + by, l = p[i].len; if (at >= s && at + l <= upTo) add(at, l), s = at + l; }
      };
      if (!half && s >= 14 && s < 20 && p.back().step < 16 && chance(0.35)) again(16, kLong / 2 - 2);  // (a bar and its answer)
      if (!half && s >= kLong / 2 - 6) {  // two bars, a breath, and two that answer them
        half = true;
        if (chance(0.5)) s = std::max(s, kLong / 2 - 2 + 2 * pick(2));
        if (chance(0.5)) { again(kLong / 2, end); break; }
      }
    }
    // the centre, long, on its beat; and the last note, let ring
    const int hold = chance(0.6) ? 8 : chance(0.5) ? 6 : 12;
    p.erase(std::remove_if(p.begin(), p.end(), [&](const SoloNote& n) { return n.step >= c && n.step < c + hold; }), p.end());
    size_t at = 0;
    while (at < p.size() && p[at].step < c) ++at;
    if (at && p[at - 1].step + p[at - 1].len > c) p[at - 1].len = c - p[at - 1].step;
    p.insert(p.begin() + long(at), {c, hold, 0, 0.9f, false});
    if (p.back().len < 4) p.back().len = std::max(p.back().len, std::min(4 + 2 * pick(3), kLong - 2 - p.back().step));
    // the line: by the law's steps towards where it should be; near enough, on in the way it was going
    int d = std::clamp(was.empty() ? int(goal(j, first)) : was.back().degree, lowest(), highest()), to = 1;
    for (size_t i = 0; i < p.size(); ++i) {
      const float off = goal(j, p[i].step) - float(d);
      if (std::fabs(off) >= 1.5f) to = off > 0 ? 1 : -1; else if (chance(0.25)) to = -to;
      int size = drawn(wantInterval_, 0);
      if (i == at) size = std::max(1, std::min(4, int(std::lround(std::fabs(off))))), to = off > 0 ? 1 : -1;  // (into the centre)
      if (d + to * size > highest() || d + to * size < lowest()) to = -to;
      const int before = d;
      p[i].degree = d = std::clamp(d + to * size, lowest(), highest());
      if (i && p[i - 1].step + p[i - 1].len == p[i].step && d != before && std::abs(d - before) < 4 && chance(0.2)) p[i - 1].slide = true;
    }
  }
  void storm(int j) {  // forearms and palms; under a held note only the lower manual, else both
    Slot& s = slots_[size_t(j)];
    const bool held = s.plan.kind == kHeld;
    if (held) {
      int best = highest();
      float most = -1;
      for (int d = highest() - 4; d <= highest(); ++d) { const float f = s.fits[0][d - kLowest] + s.fits[kLong / 2][d - kLowest] + 0.2f * float(rng.unit()); if (f > most) most = f, best = d; }
      s.notes.push_back({0, kLong - 2, best, 0.9f, false});
    }
    for (int hand = held ? 1 : 0; hand < 2; ++hand) {
      const float low = hand ? 0.02f : 0.42f, room = hand ? 0.5f : 0.55f;
      float at = low + room * float(rng.unit());
      for (int step = held ? 4 : hand ? 0 : 4 * pick(3); step < kLong - 2;) {
        static constexpr int kLen[6] = {4, 8, 2, 6, 12, 3};
        const int len = std::min(kLong - 2 - step, kLen[pick(6)]), wide = 4 + pick(10);
        const float to = low + room * float(rng.unit());
        const double u = rng.unit();
        if (u < 0.28) s.arms.push_back({step, len, at, at, wide, wide, false, !hand});                      // a cluster, held
        else if (u < 0.45) s.arms.push_back({step, len, at, std::max(low, at - 0.12f), 1, 12 + pick(14), false, !hand}), at = std::max(low, at - 0.12f);  // one that opens
        else if (u < 0.85) s.arms.push_back({step, len, at, to, 2 + pick(4), 2 + pick(4), chance(0.7), !hand}), at = to;  // a stroke along the keys, mostly the white ones
        else for (int k = 0; k + 2 <= len; k += 2) s.arms.push_back({step + k, 1, at, at, wide, wide, chance(0.5), !hand}), at = std::clamp(at + 0.06f, low, low + room);  // stabs, climbing
        step += len;
        if (chance(0.35)) step += 2 + 2 * pick(3);
        step += step & 1;
      }
    }
  }
  bool change(Phrase& p) {  // one small change; false: it could not be made
    const size_t n = p.size(), i = size_t(pick(int(n)));
    switch (pick(8)) {
      case 0: case 1: case 2: case 3: {  // another height
        static constexpr int kBy[6] = {1, -1, 2, -2, 3, -3};
        const int d = p[i].degree + kBy[pick(6)];
        if (d < lowest() || d > highest()) return false;
        p[i].degree = d;
        return true;
      }
      case 4: {  // all from here on higher or lower
        const int by = chance(0.5) ? 1 : -1;
        for (size_t k = i; k < n; ++k) { p[k].degree += by; if (p[k].degree < lowest() || p[k].degree > highest()) return false; }
        return true;
      }
      case 5: {  // two notes in a row change lengths
        if (i + 1 >= n || p[i].step + p[i].len != p[i + 1].step || p[i].len == p[i + 1].len) return false;
        std::swap(p[i].len, p[i + 1].len), p[i + 1].step = p[i].step + p[i].len;
        return true;
      }
      case 6: {  // two become one, or one longer into its rest
        const int len = kLengths[pick(kSizes)];
        const bool take = i + 1 < n && p[i].step + len > p[i + 1].step;
        const int to = take ? (i + 2 < n ? p[i + 2].step : kLong - 2) : i + 1 < n ? p[i + 1].step : kLong - 2;
        if (p[i].step + len > to || (take && n < 7)) return false;
        p[i].len = len;
        if (take) p.erase(p.begin() + long(i) + 1);
        return true;
      }
      default: {  // one becomes two
        if (n > 48 || p[i].len < 2) return false;
        const int a = kLengths[pick(kSizes)];
        if (a >= p[i].len || kLengths[sizeOf(p[i].len - a)] != p[i].len - a) return false;
        SoloNote b = p[i];
        b.step += a, b.len -= a, b.slide = false, b.v = std::max(0.4f, b.v - 0.08f), p[i].len = a, b.degree = std::clamp(b.degree + (chance(0.5) ? 1 : -1), lowest(), highest());
        p.insert(p.begin() + long(i) + 1, b);
        return true;
      }
    }
  }

  // ---- how it is played: the phrase's reading, note by note; the swell towards the climax and the ending are leaky integrators over the steps
  void perform() {
    touch.assign(now.size(), {});
    lastApart = 0;
    if (const Reading* last = lastTime(0, nullptr)) lastApart = apart(feel, *last);
    if (now.empty()) return;
    const bool rise = way.kind == kRiser;
    auto half = [](float x) { return 0.5f + 0.5f * x; };  // 0 .. 1
    size_t peak = 0;  // the centre
    for (size_t i = 0; i < now.size(); ++i) if (std::abs(now[i].step - frame_.centre) < std::abs(now[peak].step - frame_.centre)) peak = i;
    const float last = float(std::max(now.back().step, 1)), mid = float(std::max(now[peak].step, 1));
    float swell = 0, done = 0;
    // this phrase's own hand: its vibrato's rate and patience, and the pull it is fond of
    const float shake = half(feel[kFeelVibrato]), rate = 4.5f + 1.5f * shake + 0.35f * normal(), wait = 0.34f - 0.26f * shake + 0.06f * float(rng.unit());
    const Pull fond = Pull(pick(4));
    size_t i = 0;
    for (int s = 0; s < kLong; ++s) {
      const float x = float(s) <= mid ? float(s) / mid : float(s) <= mid + float(now[peak].len) ? 1 : std::max(0.0f, (last - float(s)) / std::max(last - mid - float(now[peak].len), 1.0f));
      swell += 0.3f * (x * x - swell);  // (it builds up all the way to the centre, and lets go all the way to the end)
      done += 0.3f * ((s >= now.back().step - 3 ? 1.0f : 0.0f) - done);
      if (i >= now.size() || now[i].step != s) continue;
      Touch& t = touch[i];
      const SoloNote& n = now[i];
      t.feel = feel, t.climax = i == peak && !rise;
      const float up = (0.35f + 0.45f * half(feel[kFeelClimax])) * swell - 0.12f, end = 0.35f * feel[kFeelEnding] * done;
      t.v = std::clamp(n.v * std::exp2(0.35f * feel[kFeelLoud] + (rise ? 0 : up + end) - 0.15f), 0.15f, 1.0f);
      t.late = rise ? 0 : 0.002f + 0.030f * std::max(0.0f, 0.3f + 0.7f * feel[kFeelLate] - 0.3f * up) + 0.012f * done * std::max(0.0f, -feel[kFeelEnding]);
      t.hold = (feel[kFeelTouch] > 0 ? 1.0f : 1.0f + 0.35f * feel[kFeelTouch]) * (i + 1 == now.size() ? 1 + 0.5f * feel[kFeelEnding] : 1);
      t.slur = !rise && i + 1 < now.size() && now[i + 1].step == n.step + n.len && chance(0.3 + 0.55 * half(feel[kFeelTouch]));  // (into the next one)
      const float ask = (n.len >= 4 ? 0.3f : n.len >= 3 ? 0.15f : -0.2f) + (i == peak ? 0.35f : 0) + (i + 1 == now.size() ? 0.15f : 0) + 0.5f * feel[kFeelBend] + 0.5f * float(rng.unit()) + 0.18f * strings;
      t.bend = rise || ask < 0.55f ? 0 : std::min(1.0f, 0.5f + ask / 2);
      t.pull = chance(0.6) ? fond : Pull(pick(4));
      if (t.pull == kLetDown && i + 1 == now.size()) t.pull = kUp;  // (the last one stays where it belongs)
      if (t.pull == kUpAndBack && (n.len < 4 || i + 1 == now.size())) t.pull = kUp;
      if (strings > 0 && !rise && (t.pull == kCurl || (t.bend == 0 && n.len >= 2 && chance(0.4)))) t.bend = 0, t.pull = kCurl, t.curl = (15 + 35 * float(rng.unit())) * (0.6f + 0.6f * half(feel[kFeelBend]));
      else if (t.pull == kCurl) t.pull = kUp;
      t.shake = rise || chance(0.1) ? 0 : std::clamp(0.25f + 0.65f * shake + 0.3f * swell - 0.08f + 0.12f * normal(), 0.0f, 1.0f);
      t.rate = std::clamp(rate + 0.2f * normal(), 3.8f, 7.0f), t.wait = std::max(0.04f, wait * (0.7f + 0.6f * float(rng.unit())));
      const int left = now.back().step + now.back().len - s;  // tension: up to the climax, let go to the end
      t.tension = rise ? 0.6f * float(s) / kLong : half(feel[kFeelTension]) * (s <= now[peak].step ? 0.25f + 0.75f * float(s + 1) / float(now[peak].step + 1) : std::min(1.0f, float(left - n.len) / std::max(last - mid, 8.0f)));
      if (chance(0.07)) t.tension = float(rng.unit());  // (an exception)
      ++i;
    }
  }

  std::vector<Slot> slots_;  // the window: 0 the phrase after the one playing
  std::vector<Played> past_;
  Phrase trial_;
  Frame frame_;  // (now's)
  int octave_ = 7, count_ = 0, home_ = 0, before_ = -1;
  bool begun_ = false;
  Counts didLength_{}, didInterval_{}, wantLength_{}, wantInterval_{}, beforeLength_{}, beforeInterval_{};
};

}  // namespace beatbox
