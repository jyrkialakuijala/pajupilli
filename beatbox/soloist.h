// A soloist over the beat: it makes its line up as it goes, in phrases of 8 beats (32 steps), and is easily bored with itself.
//
// Boredom is a leaky integrator of how much the last phrases were like ones it had played before. Bored, it looks for something new;
// not bored, it may go back to what it had 8, 16 or 32 beats ago. Now and then it plays a form instead, A A B A: the second and third A
// end otherwise, and B is A backwards in time, or upside down, or moved up or down, or something new altogether.
// A new phrase: the intervals follow Zipf's law over their sizes, a step the most frequent, then a third (the k-th in 1 / k); a leap is
// answered by a turn back; a bar's rhythm may come again under other notes. Of several it takes the one least like the past.
// It keeps in degrees of the scale; which of them the harmony of the moment bears is told as each note is played (Engine::soloKey).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace beatbox {

struct SoloNote { int step, len, degree; float v; bool slide; };
using Phrase = std::vector<SoloNote>;
enum SoloWay { kNew, kBack8, kBack16, kBack32, kHomeA, kBackwards, kMirrored, kMoved, kNovelB };

template <class Dice> class Soloist {  // Dice: next() 64 bits, unit() 0 .. 1 (src/rng.h's xoshiro256**)
 public:
  static constexpr int kLong = 32;
  Dice rng;
  Phrase now;
  int way = kNew;
  float bored = 0;
  void restart() { past_.clear(), now.clear(), form_ = -1, bored = 0, way = kNew; }

  // The next 8 beats. `octave`: degrees in one; `restless` 0 .. 1: how soon it is bored; `drive` 0 .. 1: how busy.
  const Phrase& next(int octave, float restless, float drive) {
    octave_ = octave, drive_ = drive;
    if (form_ < 0 && !past_.empty() && chance(0.22)) form_ = 0;
    if (form_ >= 0) now = inForm();
    else {
      static constexpr int kAgo[3] = {1, 2, 4};
      const int had = int(past_.size());
      const float back = std::clamp((1.15f - restless) * (1 - 1.4f * bored), 0.0f, 0.85f);
      int ago = 0;
      if (had && chance(back)) { ago = kAgo[std::min(2, int(3 * rng.unit()))]; if (ago > had) ago = 1; }
      if (ago) now = varied(past_[had - ago], 0.15f + 0.35f * restless), way = ago == 1 ? kBack8 : ago == 2 ? kBack16 : kBack32;
      else now = fresh(), way = kNew;
    }
    float like = 0;
    for (size_t k = 0; k < past_.size(); ++k) like = std::max(like, alike(now, past_[past_.size() - 1 - k]) * std::exp2(-float(k) / 6));
    bored += (0.35f + 0.5f * restless) * (like - bored);
    past_.push_back(now);
    if (past_.size() > 16) past_.erase(past_.begin());
    return now;
  }
  // How much of a is in b: notes at the same step, reached by the same interval.
  static float alike(const Phrase& a, const Phrase& b) {
    if (a.empty() || b.empty()) return 0;
    int same = 0;
    for (size_t i = 0; i < a.size(); ++i) for (size_t j = 0; j < b.size(); ++j)
      if (a[i].step == b[j].step) same += (i && j ? a[i].degree - a[i - 1].degree == b[j].degree - b[j - 1].degree : a[i].degree == b[j].degree) ? 1 : 0;
    return float(same) / float(std::max(a.size(), b.size()));
  }

 private:
  bool chance(double p) { return rng.unit() < p; }
  int pick(int n) { return std::min(n - 1, int(n * rng.unit())); }
  int interval() {  // by Zipf's law over the sizes, in this order
    static constexpr int kSize[8] = {1, 2, 0, 3, 4, 7, 5, 6};
    const double s = 1.25 - 0.45 * bored;  // (bored, the rare ones tempt it more)
    double sum = 0;
    for (int k = 0; k < 8; ++k) sum += std::pow(k + 1, -s);
    double x = rng.unit() * sum;
    int k = 0;
    while (k < 7 && (x -= std::pow(k + 1, -s)) > 0) ++k;
    return kSize[k];
  }
  int lowest() const { return -1; }
  int highest() const { return 2 * octave_ - octave_ / 3; }

  Phrase inForm() {
    const int at = form_++;
    if (form_ == 4) form_ = -1;
    if (at == 0) { a_ = fresh(), way = kNew; return a_; }
    if (at != 2) { way = kHomeA; return ending(a_); }
    way = kBackwards + pick(4);
    Phrase b = a_;
    if (way == kBackwards) {
      std::reverse(b.begin(), b.end());
      for (SoloNote& n : b) n.step = std::max(0, 30 - n.step - n.len);
      for (size_t i = 0; i + 1 < b.size(); ++i) b[i].slide = false;
    } else if (way == kMirrored) {
      const int about = a_.empty() ? 0 : a_[0].degree;
      for (SoloNote& n : b) n.degree = 2 * about - n.degree;
    } else if (way == kMoved) {
      static constexpr int kBy[5] = {3, 2, -3, 4, -2};
      const int by = kBy[pick(5)];
      for (SoloNote& n : b) n.degree += by;
    } else return fresh();
    return inReach(b);
  }
  Phrase inReach(Phrase p) const {  // whole octaves up or down until most of it is where the instrument is good; the rest folded in
    if (p.empty()) return p;
    int mean = 0;
    for (const SoloNote& n : p) mean += n.degree;
    mean = int(std::lround(double(mean) / double(p.size())));
    const int by = -octave_ * int(std::lround((mean - 0.7 * octave_) / octave_));
    for (SoloNote& n : p) { n.degree += by; while (n.degree < lowest()) n.degree += octave_; while (n.degree > highest()) n.degree -= octave_; }
    return p;
  }
  Phrase ending(Phrase p) {  // the last note or two otherwise
    const int n = int(p.size());
    for (int i = std::max(1, n - 1 - pick(2)); i < n; ++i) p[size_t(i)].degree = std::clamp(p[size_t(i) - 1].degree + (chance(0.5) ? 1 : -1) * std::max(1, interval()), lowest(), highest());
    return p;
  }
  Phrase varied(Phrase p, float much) {
    for (size_t i = 1; i < p.size(); ++i) if (chance(much * 0.4)) p[i].degree = std::clamp(p[i].degree + (chance(0.5) ? 1 : -1), lowest(), highest());
    return chance(0.6) ? ending(p) : p;
  }
  Phrase fresh() {
    Phrase best;
    float most = -1e9f;
    for (int k = 0; k < 8; ++k) {
      const Phrase p = made();
      float like = 0;
      for (const Phrase& q : past_) like = std::max(like, alike(p, q));
      const float worth = -2 * like + 0.3f * float(rng.unit());
      if (worth > most) most = worth, best = p;
    }
    return best;
  }
  void rhythm(std::vector<int>* on, int from, int to, float busy) {
    for (int s = from; s < to; ++s) {
      const float w = (s & 3) == 0 ? 0.62f : (s & 1) == 0 ? 0.55f : 0.20f;
      if (chance(w * busy)) on->push_back(s);
    }
  }
  Phrase made() {
    std::vector<int> on;
    const float busy = 0.45f + 0.75f * drive_ * float(rng.unit()) + 0.15f;
    const int begin = pick(3) * 2, end = 24 + pick(5);  // (it comes in after the beat, and breathes at the end)
    rhythm(&on, begin, 14, busy);
    if (chance(0.5)) { const size_t n = on.size(); for (size_t i = 0; i < n; ++i) if (on[i] + 16 < end) on.push_back(on[i] + 16); }  // (the same rhythm answers)
    else rhythm(&on, 16, end, busy);
    if (chance(0.3)) { const int at = 4 * pick(5), n = 4 + pick(3); on.erase(std::remove_if(on.begin(), on.end(), [&](int s) { return s >= at && s < at + n; }), on.end()); for (int s = at; s < at + n; ++s) on.push_back(s); std::sort(on.begin(), on.end()); }  // (a run)
    if (on.size() < 3) on = {begin, begin + 6, 16, 22};
    Phrase p;
    int d = now.empty() ? octave_ / 2 + pick(octave_) : now.back().degree, way1 = chance(0.5) ? 1 : -1;
    for (size_t i = 0; i < on.size(); ++i) {
      const int gap = (i + 1 < on.size() ? on[i + 1] : kLong - 2) - on[i], size = interval();
      if (i || !now.empty()) {
        if (chance(size > 2 ? 0.5 : 0.28)) way1 = -way1;
        const float high = float(d - 0.7 * octave_) / float(octave_);  // (drawn back to the middle)
        if (chance(std::fabs(high) * 0.5)) way1 = high > 0 ? -1 : 1;
        if (d + way1 * size > highest() || d + way1 * size < lowest()) way1 = -way1;
        d = std::clamp(d + way1 * size, lowest(), highest());
        if (size >= 3) way1 = -way1;  // (a leap is answered)
      }
      const int len = std::max(1, std::min(gap, i + 1 == on.size() ? 6 : gap > 3 && chance(0.4) ? 2 : 7));
      p.push_back({on[i], len, d, ((on[i] & 3) == 0 ? 0.78f : 0.62f) + 0.18f * float(rng.unit()), i > 0 && gap <= 6 && size > 0 && size < 4 && chance(0.22)});
    }
    return p;
  }

  std::vector<Phrase> past_;
  Phrase a_;
  int form_ = -1, octave_ = 7;
  float drive_ = 0.5f;
};

}  // namespace beatbox
