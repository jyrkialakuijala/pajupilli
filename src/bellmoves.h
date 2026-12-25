// Bells moving in the room, each by itself (the owner, 2026-12-24: "let's see if we can make the church bells moving as well as
// whatever handbells we have"): the church bells of tubular-bells (below C4) and of tinkle-bell (below C5), and tinkle-bell's
// handbells (C5 up). The tubes hang still but for their own swing (src/bars.cc), a carillon's bells are fixed: these stay.
//   - A church bell swings on its yoke, PJ_BELL_SWING (50) degrees each way, at the pace its size gives it, its clapper striking at
//     the ends of the swing: between two strokes it goes over a whole number of times. Struck sooner than it can swing (a tolled
//     bell) it moves the less; after its last stroke it swings down in some 4 s. Its sound comes from the mouth, on a circle about
//     the yoke: metres a second, so it is heard to rise and fall in pitch by some 10 cents, as from a tower.
//   - A handbell goes from the ringer's shoulder out and up in an arc of PJ_HANDBELL_REACH (0.4 m), struck on its way out, then
//     round and back, ever slower (half the way left every 0.35 s). Quick strokes: a small arc.
// The strokes are the file's own, known ahead. PJ_BELL_MOVE=0: a point (tinkle-bell as one body, src/movers.h), as before; PJ_AIM
// scales it all (0: held still). The sizes are estimates.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <utility>
#include <vector>

#include "knob.h"
#include "lapsway.h"
#include "rng.h"
#include "songclock.h"

namespace pajupilli {

// Which place each sounding key's bell has (-1: none, it stays with the rest).
struct BellSeats {
  static constexpr int kMax = 12;
  int n = 0;
  signed char of[128];
  BellSeats() { std::fill(of, of + 128, static_cast<signed char>(-1)); }

  // keys: those that sound in the song. More of them than places share one, church bells and handbells never the same.
  static BellSeats deal(const std::vector<int>& church, const std::vector<int>& hand) {
    BellSeats s;
    const int c = int(church.size()), h = int(hand.size());
    int nc = c, nh = h;
    if (c + h > kMax) nc = std::min(c, std::max(kMax / 2, kMax - h)), nh = std::min(h, kMax - nc);
    for (int i = 0; i < c; ++i) s.of[church[size_t(i)] & 127] = static_cast<signed char>(i % nc);
    for (int i = 0; i < h; ++i) s.of[hand[size_t(i)] & 127] = static_cast<signed char>(nc + i % nh);
    s.n = nc + nh;
    return s;
  }
  // The places side by side (m, x to the listener's right), the last part the rest of the sound at the middle; each bell's lobe
  // straight up: half as loud again out of the mouth, half as loud behind it.
  void rest(std::vector<float>* place, std::vector<float>* lobe) const {
    place->clear(), lobe->clear();
    for (int j = 0; j < n; ++j) {
      place->insert(place->end(), {n > 1 ? float(j) / float(n - 1) - 0.5f : 0.0f, 0.0f, 0.0f});
      lobe->insert(lobe->end(), {0.0f, 0.0f, 1.0f, 0.5f});
    }
    place->insert(place->end(), {0.0f, 0.0f, 0.0f});
    lobe->insert(lobe->end(), {0.0f, 0.0f, 1.0f, 0.0f});
  }
};

class BellRinging : public Mover {
 public:
  struct Stroke { double t; int key; bool church; double hard; };  // (s; the sounding key; 0 .. 1)

  BellRinging(const BellSeats& seats, const std::vector<Stroke>& strokes, uint64_t seed) : seats_(seats), bells_(size_t(seats.n)) {
    const double aim = std::clamp(knob("PJ_AIM", 1), 0.0, 1.5);
    swing_ = std::clamp(knob("PJ_BELL_SWING", 50), 0.0, 80.0) * M_PI / 180 * aim;
    reach_ = std::clamp(knob("PJ_HANDBELL_REACH", 0.4), 0.0, 1.0) * aim;
    Rng r(seed);
    for (Bell& b : bells_) b.askew = 0.3 * r.sym(), b.own = 1 + 0.12 * r.sym();
    for (const Stroke& s : strokes)
      if (const int j = seats.of[s.key & 127]; j >= 0) bells_[size_t(j)].s.push_back({s, 0, 1, 1});
    for (Bell& b : bells_) plan(b);
    step(0, 0, false, false);
  }

  const LapPose& step(double, double, bool, bool) override {
    const double now = SongClock::get().now;
    bool went = false;
    for (Bell& b : bells_) {
      if (b.s.empty()) continue;
      const Pose p = b.s[0].s.church ? swung(b, now) : rung(b, now);
      if (std::fabs(p.x - b.set.x) + std::fabs(p.y - b.set.y) + std::fabs(p.z - b.set.z) + 0.2 * std::fabs(p.my - b.set.my) > 0.0005) b.set = p, went = true;
    }
    if (went) pose_.ahead = pose_.ahead > 0 ? 0 : 0.001;  // (only to say that something has moved: Ensemble::block)
    return pose_;
  }

  bool place(int j, int np, float* at, float* lobe) const override {
    if (j >= int(bells_.size()) || j >= np - 1) return true;  // (the rest: where it is)
    const Pose& p = bells_[size_t(j)].set;
    at[0] += float(p.x), at[1] += float(p.y), at[2] += float(p.z);
    if (lobe) lobe[0] = float(p.mx), lobe[1] = float(p.my), lobe[2] = float(p.mz);
    return true;
  }

  // (-out_mp4, src/belltile.cc: bell j as it is now: its key, where its mouth is from its rest (m) and which way it looks, the time
  // since its last stroke (s; < 0: none yet) and how hard that was)
  struct Seen { int key = 0; bool church = false; double x = 0, y = 0, z = 0, mx = 0, my = 0, mz = -1, since = -1, hard = 0; };
  int bells() const { return int(bells_.size()); }
  bool has(int key) const { return seats_.of[key & 127] >= 0; }  // (one of these bells sounds that key)
  bool seen(int j, Seen* s) const {
    const Bell& b = bells_[size_t(j)];
    if (b.s.empty()) return false;
    const Stroke& k = b.s[b.at > 0 ? b.at - 1 : 0].s;
    const Pose p = b.set;
    *s = {k.key, k.church, p.x, p.y, p.z, p.mx, p.my, p.mz, b.at > 0 ? SongClock::get().now - k.t : -1.0, k.hard};
    return true;
  }

  // Half a swing's time (s) and the way from the yoke to the mouth (m), by the bell's note: 1.5 m wide at C4 (2 t), as the notes'
  // wave length, 3 m at the most.
  static double halfSwing(int key) { return M_PI * std::sqrt(0.9 * width(key) / 9.81) * 1.05; }
  static double arm(int key) { return 0.7 * width(key); }

 private:
  static double width(int key) { return std::clamp(1.5 * std::exp2((60 - key) / 12.0), 0.2, 3.0); }
  struct Mark { Stroke s; int over; double side, size; };  // (over: swings to the next stroke; which end it is at; how wide)
  struct Pose { double x = 0, y = 0, z = 0, mx = 0, my = 0, mz = -1; };
  struct Bell {
    std::vector<Mark> s;
    double askew = 0, own = 1;
    size_t at = 0;
    Pose set;
  };

  static void plan(Bell& b) {
    std::stable_sort(b.s.begin(), b.s.end(), [](const Mark& a, const Mark& c) { return a.s.t < c.s.t; });
    // (a chord's doubled key is one stroke)
    b.s.erase(std::unique(b.s.begin(), b.s.end(), [](const Mark& a, const Mark& c) { return c.s.t - a.s.t < 0.02; }), b.s.end());
    for (size_t i = 0; i < b.s.size(); ++i) {
      Mark& m = b.s[i];
      m.size = m.s.church ? 1 : 0.6 + 0.4 * std::clamp(m.s.hard, 0.0, 1.0);
      m.over = 1;
    }
    for (size_t i = 0; i + 1 < b.s.size(); ++i) {
      Mark &m = b.s[i], &n = b.s[i + 1];
      const double gap = n.s.t - m.s.t;
      double can = 1;
      if (m.s.church) {
        const double half = halfSwing(m.s.key);
        m.over = std::max(1, int(std::lround(gap / half)));
        const double u = gap / m.over / half;
        can = u < 0.8 ? std::pow(u / 0.8, 2) : 1;
      } else {
        can = std::min(1.0, gap / 0.9);
      }
      m.size = std::min(m.size, can), n.size = std::min(n.size, can);
      n.side = m.over & 1 ? -m.side : m.side;
    }
  }
  static double ease(double u) { u = std::clamp(u, 0.0, 1.0); return u * u * (3 - 2 * u); }
  // The last stroke at or before `now` (-1: before the first).
  static long last(Bell& b, double now) {
    if (b.at > 0 && b.s[b.at - 1].s.t > now) b.at = 0;
    while (b.at < b.s.size() && b.s[b.at].s.t <= now) ++b.at;
    return long(b.at) - 1;
  }

  Pose swung(Bell& b, double now) const {
    const long i = last(b, now);
    const Mark& m = b.s[size_t(std::max(0L, i))];
    double a, len = arm(m.s.key);
    if (i >= 0 && size_t(i) + 1 < b.s.size()) {
      const Mark& n = b.s[size_t(i) + 1];
      const double u = (now - m.s.t) / (n.s.t - m.s.t), e = ease(u);
      a = m.side * (m.size + e * (n.size - m.size)) * std::cos(M_PI * m.over * u);
      len += e * (arm(n.s.key) - len);
    } else {
      const double t = now - m.s.t;  // (before the first stroke: rung up; after the last: let down)
      a = m.side * m.size * std::cos(M_PI * t / halfSwing(m.s.key)) * std::exp(-std::fabs(t) / 4.0);
    }
    a *= swing_ * b.own;
    // (the swing's plane: mostly to and from the listener, each bell a little askew)
    const double way = 0.5 + b.askew, s = std::sin(a), c = std::cos(a);
    return {len * s * std::sin(way), len * s * std::cos(way), len * (1 - c), s * std::sin(way), s * std::cos(way), -c};
  }

  Pose rung(Bell& b, double now) const {
    // (round the arc: 0 at the shoulder, struck at kStruck on the way out, 2 pi back at the shoulder)
    constexpr double kStruck = 1.2, kBack = 0.5, kOut = 0.25;
    const long i = last(b, now);
    double at = 0, size = b.s[0].size;
    if (i >= 0) {
      const Mark& m = b.s[size_t(i)];
      size = m.size;
      at = 2 * M_PI - (2 * M_PI - kStruck) * std::exp(-(now - m.s.t) / kBack);
    }
    if (size_t(i + 1) < b.s.size()) {
      const Mark& n = b.s[size_t(i + 1)];
      const double gap = i >= 0 ? n.s.t - b.s[size_t(i)].s.t : 1e9, take = std::min(kOut, 0.5 * gap), u = 1 - (n.s.t - now) / take;
      if (u > 0) {
        const double e = u * u * (2 - u);  // (from rest to a throw)
        const double from = i >= 0 ? at - 2 * M_PI : 0;
        at = from + e * (kStruck - from), size += ease(u) * (n.size - size);
      }
    }
    const double r = reach_ * size * b.own, out = 0.5 * (1 - std::cos(at)), up = 0.6 * std::sin(at);
    // (the mouth: up and a little back at the shoulder, thrown forwards as it goes out)
    const double tilt = (75 - 65 * out * std::min(1.0, reach_ > 0 ? size : 0.0)) * M_PI / 180;
    return {r * 0.4 * b.askew * out, r * out, r * up, std::cos(tilt) * std::sin(b.askew), std::cos(tilt) * std::cos(b.askew), std::sin(tilt)};
  }

  BellSeats seats_;
  std::vector<Bell> bells_;
  double swing_, reach_;
};

}  // namespace pajupilli
