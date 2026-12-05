// A roll (a tremolo) of two sticks or hammers on a held note (Phrasing.md 3.1 items 6-7): the steel pan's and the
// hammered dulcimer's. As the marimba's in src/barsinst.cc (BarsPlayer::rollStep): the hands in turn, each stroke a
// little lighter than the note's first, the right hand leading, each within +-6 % in strength and +-8 % in time (two
// hands, not a machine); the keys struck together (within 30 ms) rolled together, the lower half the left hand's.
// On a phrase's last note the roll slows out: from 40 % of the note on to 0.55 of its rate at the end (an eased
// curve), its last stroke by 85 % of the note, the note left to ring.
#pragma once

#include <algorithm>

#include "rng.h"

namespace pajupilli {

class MalletRoll {
 public:
  // A note struck at t (s) that is to sound len s: rolled at rate strokes a second (both hands); ends: a phrase's
  // last note. A key struck within 30 ms of the roll's start joins it (at most 4).
  void begin(double t, int key, double len, double rate, bool ends) {
    if (joins(t)) {
      keys_[n_++] = key;
      std::sort(keys_, keys_ + n_);
      until_ = std::max(until_, t + len);
      return;
    }
    n_ = 1;
    keys_[0] = key;
    start_ = t;
    until_ = t + len;
    rate_ = rate;
    ends_ = ends;
    hand_ = 0;
    next_ = t + 1 / rate;
  }
  // Would a key struck at t join the roll (struck with its first)?
  bool joins(double t) const { return n_ > 0 && t - start_ < 0.03 && n_ < 4; }
  void stop() { n_ = 0; }
  // A key let go: out of the roll.
  void release(int key) {
    int k = 0;
    for (int i = 0; i < n_; ++i)
      if (keys_[i] != key) keys_[k++] = keys_[i];
    n_ = k;
  }
  bool active() const { return n_ > 0; }
  // The next stroke due by t: its keys [*from, *to) of keys(), x scale of the first stroke's strength; false: none.
  bool due(double t, Rng& rng, int* from, int* to, double* scale) {
    if (n_ == 0 || t < next_) return false;
    double p = 0, slow = 1;
    if (ends_) {
      p = (next_ - start_) / std::max(0.1, until_ - start_);
      const double x = std::clamp((p - 0.4) / 0.6, 0.0, 1.0);
      slow = 1 - 0.45 * x * x * (3 - 2 * x);
    }
    if (next_ > until_ - 0.5 / (rate_ * slow) || (ends_ && p > 0.85)) {
      n_ = 0;
      return false;
    }
    const int half = n_ / 2;
    *from = n_ == 1 ? 0 : hand_ == 0 ? 0 : half;
    *to = n_ == 1 ? 1 : hand_ == 0 ? half : n_;
    *scale = (hand_ ? 1.0 : 0.92) * (1 + 0.06 * rng.sym());
    hand_ ^= 1;
    next_ += (1 + 0.08 * rng.sym()) / (rate_ * slow);
    return true;
  }
  const int* keys() const { return keys_; }

 private:
  int keys_[4] = {}, n_ = 0, hand_ = 0;
  double start_ = 0, until_ = 0, rate_ = 10, next_ = 0;
  bool ends_ = false;
};

}  // namespace pajupilli
