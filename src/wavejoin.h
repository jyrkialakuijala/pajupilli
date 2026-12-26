// A wave carried on over a change made to what sounds in one sample: a felt that takes part of an old ring, a hand lifted, a
// tine given to another key. The change is right for what comes after, but the wave must not jump (the owner, 2026-12-26: no
// steps, no clicks): the first sample after it is put on the line through the two before, and what that took dies away as
// half a cosine. The new stroke itself is not touched.
#pragma once

#include <algorithm>
#include <cmath>

namespace pajupilli {

class WaveJoin {
 public:
  // The next sample is the first after such a change; the difference dies over n samples.
  void mark(int n) { n_ = len_ = std::max(1, n); }
  float operator()(float y) {
    if (n_ > 0) {
      if (n_ == len_) jump_ = 2 * a_ - b_ - y;
      y += jump_ * float(0.5 * (1 + std::cos(3.14159265358979 * (1 - double(n_) / len_))));
      --n_;
    }
    b_ = a_;
    a_ = y;
    return y;
  }
  void reset() { *this = WaveJoin(); }

 private:
  float a_ = 0, b_ = 0, jump_ = 0;  // the last two samples; what the change took
  int n_ = 0, len_ = 1;
};

}  // namespace pajupilli
