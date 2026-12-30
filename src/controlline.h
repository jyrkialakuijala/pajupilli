// A file's controller (volume, expression, the wheel) as a line that moves as a hand does: without steps.
// A MIDI file draws a swell or a bend as points, some 10 to 100 ms apart, each held until the next. Played as written, the level
// or the pitch climbs a staircase, heard as a control system running at 20 ms. The whole file is known, so the line goes from
// point to point and arrives at each on its time, no lag; its corners pass a leaky integrator forwards and back (no lag either).
// A point far from the one before is a change, not a drawing: a small one is eased in over what the ear takes for a hand's move,
// a large one quickly. A break (a new value for a new note, none held through it) is taken at once: it is there with the attack.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstddef>
#include <vector>

class ControlLine {
 public:
  struct Manner {
    double drawn = 0.06;   // s: points nearer than this are one drawing: straight on from the one to the other
    double ease = 0.25;    // s: a small change's length at the most (small: `small` units or less)
    double small = 3;      // units (dB, cents)
    double quick = 0.01;   // s: a large change's length at the least
    double tau = 0.012;    // s: the leaky integrator, forwards and back
    double gate = 1e9;     // units: a change as large as this that the next (or the last) one takes back is a gate's edge, quick
  };
  // unit(a, b): how far from a to b, in the manner's units.
  template <class Unit>
  void build(double before, const Manner& m, Unit unit) {
    val_.clear(), at_ = 0, gates_ = 0;
    if (pts_.empty()) { flat_ = before; return; }
    t0_ = pts_.front().t - m.ease - 8 * m.tau;
    const size_t n = size_t((pts_.back().t + 8 * m.tau - t0_) / kGrid) + 2;
    val_.assign(n, 0.0f);
    cut_.clear();
    double v = before, tPrev = -1e9;
    size_t i = 0;
    for (size_t at = 0; at < pts_.size(); ++at) {
      const Pt& p = pts_[at];
      const double gap = p.t - tPrev, far = std::fabs(unit(v, p.v));
      double span = 0;
      if (!p.brk) {
        const double k = far > m.small ? m.small / far : 1.0;
        span = gap <= m.drawn ? gap : std::min(gap, std::max(m.quick, m.ease * k * k));
        const auto back = [&](double a, double b) { return (b - a) * (p.v - v) < 0 && std::fabs(unit(a, b)) >= m.gate; };
        if (far >= m.gate && ((at + 1 < pts_.size() && back(p.v, pts_[at + 1].v)) || (at > 0 && back(at > 1 ? pts_[at - 2].v : before, v))))
          span = std::min(gap, m.quick), ++gates_;
      }
      for (; i < n && t0_ + i * kGrid < p.t; ++i) {
        const double x = span > 0 ? std::clamp((t0_ + i * kGrid - (p.t - span)) / span, 0.0, 1.0) : 0.0;
        val_[i] = float(v + (p.v - v) * x);
      }
      if (p.brk && p.v != v && i > 0 && i < n) cut_.push_back({i, p.t});
      v = p.v, tPrev = p.t;
    }
    for (; i < n; ++i) val_[i] = float(v);
    flat_ = v, first_ = before;
    // The integrator, each stretch between breaks by itself.
    const double a = m.tau > 0 ? 1 - std::exp(-kGrid / m.tau) : 1.0;
    size_t from = 0;
    for (size_t c = 0; c <= cut_.size(); ++c) {
      const size_t to = c < cut_.size() ? cut_[c].i : n;
      if (to > from) {
        double y = val_[from];
        for (size_t j = from; j < to; ++j) y += a * (val_[j] - y), val_[j] = float(y);
        y = val_[to - 1];
        for (size_t j = to; j-- > from;) y += a * (val_[j] - y), val_[j] = float(y);
      }
      from = to;
    }
  }
  // The points in their order (one at the same time as the last replaces it).
  void add(double t, double v, bool brk = false) {
    if (!pts_.empty() && t <= pts_.back().t) { pts_.back().v = v, pts_.back().brk |= brk; return; }
    pts_.push_back({t, v, brk});
  }
  bool gated() const { return gates_ >= 8; }  // (a rhythmic gate is written in it)
  bool empty() const { return pts_.empty(); }
  double begins() const { return t0_; }
  double ends() const { return t0_ + val_.size() * kGrid; }
  // Its value at t (t never going back).
  double at(double t) {
    if (val_.empty()) return flat_;
    const double x = (t - t0_) / kGrid;
    if (x <= 0) return first_;
    const size_t i = size_t(x);
    if (i + 1 >= val_.size()) return flat_;
    while (at_ < cut_.size() && cut_[at_].i <= i) ++at_;
    if (at_ < cut_.size() && cut_[at_].i == i + 1) return t >= cut_[at_].t ? val_[i + 1] : val_[i];  // (across a break: no way between)
    return val_[i] + (val_[i + 1] - val_[i]) * (x - double(i));
  }

 private:
  static constexpr double kGrid = 0.002;  // s
  int gates_ = 0;
  struct Pt { double t, v; bool brk; };
  struct Cut { size_t i; double t; };
  std::vector<Pt> pts_;
  std::vector<float> val_;
  std::vector<Cut> cut_;
  size_t at_ = 0;
  double t0_ = 0, flat_ = 0, first_ = 0;
};

// A controller moved live: nothing ahead is known. A value that comes soon after the last is a hand moving: straight on to it over
// the time the last took to come, so a slow move has no steps, late by no more than that. A value by itself: a small change eased
// in, a large one quickly. Then a leaky integrator for the corners.
class LiveLine {
 public:
  void start(double v) { x_ = y_ = want_ = v, left_ = 0, set_ = true; }
  bool begun() const { return set_; }
  void to(double v, double small) {  // small: a change taken as small
    if (!set_) { start(v); return; }
    if (v == want_) return;
    if (since_ > 0) gap_ = since_;  // (several in one block: the last of them, in the same time)
    left_ = gap_ <= 0.06 ? std::max(1.2 * gap_, 0.004) : std::fabs(v - x_) <= small ? 0.04 : 0.01;
    since_ = 0, want_ = v;
  }
  // dt s on; true: it moved.
  bool step(double dt) {
    since_ += dt;
    if (y_ == want_) return false;
    if (left_ > dt) x_ += (want_ - x_) * dt / left_, left_ -= dt;
    else x_ = want_, left_ = 0;
    y_ += (1 - std::exp(-dt / 0.004)) * (x_ - y_);
    if (left_ <= 0 && std::fabs(y_ - want_) < 1e-5 * (1 + std::fabs(want_))) y_ = want_;
    return true;
  }
  double now() const { return y_; }

 private:
  double x_ = 0, y_ = 0, want_ = 0, left_ = 0, since_ = 1e9, gap_ = 1e9;
  bool set_ = false;
};
