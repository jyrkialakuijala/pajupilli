#include "zahfa.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "knob.h"
#include "maqam.h"
#include "rng.h"

namespace pajupilli {

// (cents at the wheel's full turn, measured through -play)
SlideMeans slideMeans(const char* nm, bool wind, bool circuit) {
  SlideMeans m;
  auto is = [nm](const char* s) { return std::strcmp(nm, s) == 0; };
  if (is("violin") || is("viola") || is("classical-viola") || is("cello") || is("strings") || is("slow-strings") || is("fretless-bass")) m.up = m.down = 200;
  else if (is("choir") || is("voice-oohs")) m.up = m.down = 200;
  else if (is("koto")) { m.up = m.down = knob("PJ_KOTO_WHEEL_HOLD", 1) > 0 ? 200 : 100; }
  else if (is("shamisen") || is("banjo")) m.up = m.down = knob("PJ_MODAL_WHEEL200", 1) > 0 ? 200 : 100;
  else if (is("fiddle") || is("kontra")) m.up = m.down = 100;
  else if (is("sitar")) m.up = 500;        // (the meend: only pulled, only up)
  else if (is("steel-guitar")) m.up = 200;
  else if (circuit) m.up = m.down = 200;
  else m.wind = wind;
  return m;
}

double Slide::at(double t) const {
  if (t <= t0) return 0;
  if (t >= t1) return kind == kZahfa ? 1.0 : 0.0;
  const double u = (t - t0) / (t1 - t0);
  if (kind == kTawir) {
    const double s = std::sin(M_PI * u);
    return s * s;
  }
  const double v = cents > 0 ? std::pow(u, 2.0) : std::pow(u, 0.8);
  return v * v * (3 - 2 * v);
}

std::vector<Slide> planSlides(const std::vector<SlideNote>& line, int tonic, unsigned seed) {
  std::vector<Slide> out;
  static const double kMuch = knob("PJ_ZAHFA", 1.0);  // (how often, x; 0: none)
  if (kMuch <= 0 || tonic < 0) return out;
  Rng rng(streamSeed(Stream::kZahfa, seed));
  auto deg = [&](int key) { return ((key - tonic) % 12 + 12) % 12; };
  auto neutral = [](int key) { return std::fabs(keyCents(key)) >= 30; };
  double last = -1e9;
  bool lastSlid = false;
  for (int k = 0; k < int(line.size()); ++k) {
    const SlideNote& a = line[k];
    const double len = a.off - a.on;
    // Unconditional independent variates per note so zahfa vs ta'wir and ta'wir direction/depth/onset/duration are decoupled.
    const double drawZahfa = rng.unit(), drawZahfaDur = rng.unit();
    const double drawTawir = rng.unit(), drawTawirDir = rng.unit(), drawTawirDepth = rng.unit();
    const double drawTawirOn = rng.unit(), drawTawirDur = rng.unit();
    const bool hasNext = k + 1 < int(line.size());
    const SlideNote* b = hasNext ? &line[k + 1] : nullptr;
    bool slid = false;
    if (b && a.means.any() && len >= 0.16 && b->on - a.off < 0.08 && b->on - a.on >= 0.2 && b->off - b->on >= 0.12) {
      const int step = b->key - a.key, d = deg(b->key), from = deg(a.key);
      const double cents = 100 * step + keyCents(b->key) - keyCents(a.key);
      const bool up = step > 0;
      // A phrase's end: a rest after the next note, or the next note long.
      const bool rests = k + 2 >= int(line.size()) || line[k + 2].on - b->off > 0.2 || b->off - b->on > std::max(0.8, 2 * len);
      const bool starts = k == 0 || a.on - line[k - 1].off > 0.2;
      const bool cadence = !up && d == 0 && rests;
      const bool wide = (from == 1 && d == 4) || (from == 4 && d == 1);
      double p = 0;
      if (step != 0 && std::abs(step) <= (wide ? 3 : 2)) {
        p = up ? 0.08 : 0.18;
        if (up && (d == 7 || d == 5)) p = 0.3;
        if (wide) p = 0.4;
        if (neutral(a.key) || neutral(b->key)) p += 0.15;
        if (cadence) p = 0.65;
      } else if (step == 5 && from == 0 && starts) {
        p = 0.25;
      }
      // (the way its means go, far enough: a part of the way is no arrival)
      const double reach = a.means.wind ? 1e9 : up ? a.means.up : a.means.down;
      if (std::fabs(cents) > reach * 1.001) p = 0;
      if ((lastSlid || a.on - last < 1.0) && !cadence) p = 0;
      if (drawZahfa < std::min(0.9, kMuch * p)) {
        Slide s;
        s.note = k;
        s.cents = cents;
        s.cadence = cadence;
        if (a.means.wind) {  // (into the next note, from its start)
          s.t0 = b->on;
          s.t1 = b->on + std::min(0.4 * (b->off - b->on), (0.10 + 0.05 * std::abs(step)) * (cadence ? 1.6 : 1.0));
        } else {             // (the end of this one)
          const double dur = up ? std::min(0.45 * len, 0.35) : std::min((cadence ? 0.55 : 0.4) * len, cadence ? 0.55 : 0.35);
          s.t1 = std::min(a.off, b->on);
          s.t0 = s.t1 - dur * (0.85 + 0.3 * drawZahfaDur);
          s.t0 = std::max(s.t0, a.on + 0.06);
        }
        out.push_back(s);
        last = a.on;
        slid = true;
      }
    }
    if (!slid && !a.means.wind && a.means.any() && len >= 0.9 && drawTawir < std::min(1.0, 0.35 * kMuch)) {
      Slide s;
      s.kind = Slide::kTawir;
      s.note = k;
      const bool down = a.means.down > 0 && drawTawirDir < 0.6;
      s.cents = (down ? -1 : 1) * (20 + 25 * drawTawirDepth);
      if ((down ? a.means.down : a.means.up) >= std::fabs(s.cents)) {
        s.t0 = a.on + (0.35 + 0.2 * drawTawirOn) * len;
        s.t1 = std::min(s.t0 + 0.3 + 0.15 * drawTawirDur, a.off - 0.05);
        out.push_back(s);
      }
    }
    lastSlid = slid;
  }
  return out;
}

}  // namespace pajupilli
